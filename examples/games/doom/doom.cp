/* mini_doom.cp - playable first-person raycaster in C+.
 *
 * A first-person shooter in Modern C+: move, strafe, look, shoot_pressed
 * enemies, take damage.
 *
 * Memory policies (see examples/cplus_stl/MEMORY_POLICIES.md):
 *   map      vector<int, arena>      level grid, one lifetime
 *   enemies  vector<int, pool>       fixed slots (x, z, health) recycled on death
 *   depths   vector<int, datastack>  per-column ray depths, rewound per frame
 *
 * Controls: WASD move/strafe, mouse or arrows look, Space/LMB shoot_pressed,
 *           Esc close.
 *
 * Build & run (from repo root):
 *   sh examples/games/run.sh doom
 * Headless check:
 *   DOOM_PROOF=1 ./examples/games/out/cplus_doom
 */
#include "cplus/cplus.h"
#include "stdlib/io.hp"
#include "stdlib/ctl/vector.hp"
#include <raylib.h>
#include <math.h>

#define MW 24
#define MH 24
#define SCREEN_W 1000
#define SCREEN_H 700
#define COL_W 2
#define RAYS (SCREEN_W / COL_W)
#define FOV 1.1f

static unsigned char b8(int v) {
    return (unsigned char)(v & 255);
}

static unsigned mix32(unsigned x) {
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

static int map_at(vector<int, arena> map, int x, int z) {
    if (x < 0 || x >= MW || z < 0 || z >= MH)
        return 1;
    int cell_index = x * MW + z;
    return map[cell_index];
}

static int blocked(vector<int, arena> map, float x, float z) {
    int cx = (int)floorf(x), cz = (int)floorf(z);
    if (map_at(map, cx, cz))
        return 1;
    if (map_at(map, (int)floorf(x + 0.2f), cz))
        return 1;
    if (map_at(map, (int)floorf(x - 0.2f), cz))
        return 1;
    if (map_at(map, cx, (int)floorf(z + 0.2f)))
        return 1;
    if (map_at(map, cx, (int)floorf(z - 0.2f)))
        return 1;
    return 0;
}

static int cast_ray(vector<int, arena> map, float x, float z, float delta_x,
                    float delta_z, float *out_dist, int *out_side) {
    int chase_x = (int)floorf(x), chase_z = (int)floorf(z);
    float ddx = delta_x == 0.0f ? 1e30f : fabsf(1.0f / delta_x);
    float ddz = delta_z == 0.0f ? 1e30f : fabsf(1.0f / delta_z);
    int stepx = delta_x < 0.0f ? -1 : 1;
    int stepz = delta_z < 0.0f ? -1 : 1;
    float sdx = (delta_x < 0.0f ? (x - chase_x) : (chase_x + 1 - x)) * ddx;
    float sdz = (delta_z < 0.0f ? (z - chase_z) : (chase_z + 1 - z)) * ddz;
    int wall_side = 0;
    float ray_distance = 0.0f;
    int index;
    for (index = 0; index < 64; ++index) {
        if (sdx < sdz) { ray_distance = sdx; sdx += ddx; chase_x += stepx; wall_side = 0; }
        else           { ray_distance = sdz; sdz += ddz; chase_z += stepz; wall_side = 1; }
        if (chase_x < 0 || chase_x >= MW || chase_z < 0 || chase_z >= MH)
            break;
        int cell_index = chase_x * MW + chase_z;
        if (map[cell_index])
            break;
    }
    *out_dist = ray_distance;
    *out_side = wall_side;
    return index < 64 ? 1 : 0;
}

int main(void) {
    vector<int, arena> map;
    vector<int, pool> enemies;
    vector<int, datastack> depths;

    int x, z, index, cell_index;
    int proof = getenv("DOOM_PROOF") != (char *)0;
    int shot = getenv("DOOM_SHOT") != (char *)0;

    for (index = 0; index < MW * MH; ++index)
        map.push(0);
    for (z = 0; z < MH; ++z) {
        for (x = 0; x < MW; ++x) {
            int wall = 0;
            if (x == 0 || z == 0 || x == MW - 1 || z == MH - 1)
                wall = 1;
            else if ((mix32((unsigned)(x * 131 + z * 17)) % 100u) < 12u)
                wall = 1 + (int)(mix32((unsigned)(x + z)) % 3u);
            cell_index = x * MW + z;
            map[cell_index] = wall;
        }
    }
    /* open spawn area */
    for (z = 10; z <= 13; ++z)
        for (x = 10; x <= 13; ++x) {
            cell_index = x * MW + z;
            map[cell_index] = 0;
        }

    /* enemies: three pool slots each (x, z, health) */
    for (index = 0; index < 6; ++index) {
        int enemy_x = 3 + (int)(mix32((unsigned)(index * 7 + 3)) % 18u);
        int enemy_z = 3 + (int)(mix32((unsigned)(index * 13 + 5)) % 18u);
        if (map_at(map, enemy_x, enemy_z)) { enemy_x = 18; enemy_z = 12; }
        enemies.push(enemy_x);
        enemies.push(enemy_z);
        enemies.push(3);
    }

    float player_x = 12.0f, player_z = 12.0f;
    float view_angle = 0.0f;
    int health = 100;
    int kill_count = 0;
    int frame_count = 0;

    if (proof) {
        int alive = 0;
        for (index = 0; index < (int)enemies.size(); index += 3)
            if (enemies[index + 2] > 0) alive++;
        float d = 0.0f;
        int wall_side = 0;
        int hit = cast_ray(map, player_x, player_z, sinf(view_angle), cosf(view_angle), &d, &wall_side);
        println("mini doom: enemies={} ray_hit={} ray_distance={} map={}",
                alive, hit, (int)(d * 10.0f), map_at(map, 0, 0));
        map.clear();
        enemies.clear();
        depths.clear();
        return (alive == 6 && hit) ? 0 : 1;
    }

    InitWindow(SCREEN_W, SCREEN_H, "C+ mini doom - WASD / mouse / Space");
    SetTargetFPS(60);
    DisableCursor();

    /* procedural brick wall texture (no external assets) */
    Image wall_image = GenImageColor(64, 64, (Color){70, 45, 38, 255});
    int brick_row, brick_col;
    for (brick_row = 0; brick_row < 64; brick_row += 16) {
        int offset = (brick_row / 16) % 2 ? 8 : 0;
        for (brick_col = -16; brick_col < 64; brick_col += 16) {
            ImageDrawRectangle(&wall_image, brick_col + offset, brick_row,
                               14, 14, (Color){120, 70, 55, 255});
            ImageDrawRectangle(&wall_image, brick_col + offset, brick_row,
                               14, 2, (Color){150, 95, 75, 255});
        }
    }
    Texture2D wall_texture = LoadTextureFromImage(wall_image);
    UnloadImage(wall_image);
    float muzzle_timer = 0.0f;
    int drawn_frames = 0;

    while (!WindowShouldClose()) {
        float delta_time = GetFrameTime();
        if (delta_time > 0.05f) delta_time = 0.05f;

        Vector2 md = GetMouseDelta();
        view_angle += md.x * 0.0035f;
        if (IsKeyDown(KEY_LEFT)) view_angle -= 2.0f * delta_time;
        if (IsKeyDown(KEY_RIGHT)) view_angle += 2.0f * delta_time;

        float forward_x = sinf(view_angle), forward_z = cosf(view_angle);
        float right_x = cosf(view_angle), right_z = -sinf(view_angle);
        float move_speed = 4.0f * delta_time;
        float next_x = player_x, next_z = player_z;
        if (IsKeyDown(KEY_W)) { next_x += forward_x * move_speed; next_z += forward_z * move_speed; }
        if (IsKeyDown(KEY_S)) { next_x -= forward_x * move_speed; next_z -= forward_z * move_speed; }
        if (IsKeyDown(KEY_D)) { next_x += right_x * move_speed; next_z += right_z * move_speed; }
        if (IsKeyDown(KEY_A)) { next_x -= right_x * move_speed; next_z -= right_z * move_speed; }
        if (!blocked(map, next_x, player_z)) player_x = next_x;
        if (!blocked(map, player_x, next_z)) player_z = next_z;

        int shoot_pressed = IsKeyPressed(KEY_SPACE) ||
                    IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (shoot_pressed)
            muzzle_timer = 0.12f;
        if (muzzle_timer > 0.0f)
            muzzle_timer -= delta_time;
        if (shoot_pressed) {
            int best_enemy = -1;
            float best_distance = 1e9f;
            for (index = 0; index < (int)enemies.size(); index += 3) {
                int enemy_health = enemies[index + 2];
                if (enemy_health <= 0) continue;
                float enemy_x = (float)enemies[index] + 0.5f;
                float enemy_z = (float)enemies[index + 1] + 0.5f;
                float delta_x = enemy_x - player_x, delta_z = enemy_z - player_z;
                float distance = sqrtf(delta_x * delta_x + delta_z * delta_z);
                float dot = (delta_x * forward_x + delta_z * forward_z) / (distance + 1e-6f);
                if (dot > 0.92f && distance < best_distance) { best_distance = distance; best_enemy = index; }
            }
            if (best_enemy >= 0 && best_distance < 14.0f) {
                int remaining_health = enemies[best_enemy + 2] - 1;
                enemies[best_enemy + 2] = remaining_health;
                if (remaining_health <= 0) kill_count++;
            }
        }

        /* enemies chase and hurt on contact */
        for (index = 0; index < (int)enemies.size(); index += 3) {
            int enemy_health = enemies[index + 2];
            if (enemy_health <= 0) continue;
            float enemy_x = (float)enemies[index] + 0.5f;
            float enemy_z = (float)enemies[index + 1] + 0.5f;
            float delta_x = player_x - enemy_x, delta_z = player_z - enemy_z;
            float distance = sqrtf(delta_x * delta_x + delta_z * delta_z);
            if (distance > 0.8f && distance < 9.0f) {
                float chase_step = 1.2f * delta_time;
                float chase_x = enemy_x + delta_x / distance * chase_step;
                float chase_z = enemy_z + delta_z / distance * chase_step;
                if (!blocked(map, chase_x, enemy_z)) {
                    int enemy_cell_x = (int)floorf(chase_x);
                    enemies[index] = enemy_cell_x;
                }
                if (!blocked(map, enemy_x, chase_z)) {
                    int enemy_cell_z = (int)floorf(chase_z);
                    enemies[index + 1] = enemy_cell_z;
                }
            } else if (distance <= 0.9f) {
                health -= 1;
            }
        }
        if (health <= 0) health = 0;

        BeginDrawing();
        ClearBackground((Color){30, 30, 34, 255});
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H / 2, (Color){46, 48, 56, 255});
        DrawRectangle(0, SCREEN_H / 2, SCREEN_W, SCREEN_H / 2,
                      (Color){62, 54, 44, 255});

        depths.clear();
        for (index = 0; index < RAYS; ++index) {
            float angle_offset = (float)index / (float)RAYS - 0.5f;
            float ray_angle = view_angle + angle_offset * FOV;
            float delta_x = sinf(ray_angle), delta_z = cosf(ray_angle);
            float ray_distance = 0.0f;
            int wall_side = 0;
            cast_ray(map, player_x, player_z, delta_x, delta_z, &ray_distance, &wall_side);
            float corrected_distance = ray_distance * cosf(ray_angle - view_angle);
            if (corrected_distance < 0.05f) corrected_distance = 0.05f;
            depths.push((int)(corrected_distance * 100.0f));

            int wall_height = (int)(SCREEN_H * 0.75f / corrected_distance);
            if (wall_height > SCREEN_H * 2) wall_height = SCREEN_H * 2;
            int shade_level = 150 - (int)(corrected_distance * 8.0f);
            if (shade_level < 30) shade_level = 30;
            if (wall_side) shade_level = shade_level * 2 / 3;
            Color wall_tint = (Color){b8(shade_level + 60), b8(shade_level + 40),
                                 b8(shade_level + 30), 255};
            Rectangle source = {(float)((index * 5) % 64), 0.0f, 1.0f, 64.0f};
            Rectangle dest = {(float)(index * COL_W),
                              (float)(SCREEN_H / 2 - wall_height / 2),
                              (float)COL_W, (float)wall_height};
            DrawTexturePro(wall_texture, source, dest, (Vector2){0.0f, 0.0f},
                           0.0f, wall_tint);
        }

        /* enemies as simple billboards, sorted by nothing (small counts) */
        for (index = 0; index < (int)enemies.size(); index += 3) {
            int enemy_health = enemies[index + 2];
            if (enemy_health <= 0) continue;
            float enemy_x = (float)enemies[index] + 0.5f;
            float enemy_z = (float)enemies[index + 1] + 0.5f;
            float delta_x = enemy_x - player_x, delta_z = enemy_z - player_z;
            float distance = sqrtf(delta_x * delta_x + delta_z * delta_z);
            float dot = (delta_x * forward_x + delta_z * forward_z) / (distance + 1e-6f);
            if (dot <= 0.1f) continue;
            int sx = (int)(SCREEN_W / 2 + (delta_x * right_z - delta_z * right_x) / dot * 20.0f);
            int size = (int)(420.0f / (distance + 0.5f));
            if (size < 4) size = 4;
            int sy = SCREEN_H / 2;
            DrawRectangle(sx - size / 2, sy - size, size, size,
                          (Color){190, 60, 70, 255});
            DrawCircle(sx, sy - size - 4, (float)size / 5.0f,
                       (Color){240, 200, 180, 255});
            DrawText(TextFormat("%d", enemy_health), sx - 6, sy - size / 2, 18,
                     (Color){255, 230, 230, 255});
        }

        DrawLine(SCREEN_W / 2 - 10, SCREEN_H / 2, SCREEN_W / 2 + 10,
                 SCREEN_H / 2, (Color){255, 255, 255, 220});
        DrawLine(SCREEN_W / 2, SCREEN_H / 2 - 10, SCREEN_W / 2,
                 SCREEN_H / 2 + 10, (Color){255, 255, 255, 220});
        DrawText("C+ mini doom", 12, 12, 24, (Color){245, 245, 247, 255});
        DrawText("WASD move  mouse look  Space/LMB shoot_pressed", 12, 42, 18,
                 (Color){225, 225, 230, 255});
        DrawText(TextFormat("HP %d   KILLS %d   enemies %d", health, kill_count,
                            (int)depths.size() / 100),
                 12, SCREEN_H - 30, 18, (Color){225, 225, 230, 255});
        DrawRectangle(12, SCREEN_H - 54, health * 2, 14,
                      health > 30 ? (Color){80, 200, 110, 255}
                              : (Color){220, 80, 80, 255});

        /* pistol + muzzle flash */
        DrawRectangle(SCREEN_W / 2 - 34, SCREEN_H - 130, 68, 130,
                      (Color){38, 38, 44, 255});
        DrawRectangle(SCREEN_W / 2 - 20, SCREEN_H - 178, 40, 70,
                      (Color){58, 58, 66, 255});
        DrawRectangle(SCREEN_W / 2 - 8, SCREEN_H - 200, 16, 30,
                      (Color){30, 30, 36, 255});
        if (muzzle_timer > 0.0f) {
            DrawCircle(SCREEN_W / 2, SCREEN_H - 205, 26.0f,
                       (Color){255, 220, 90, 255});
            DrawCircle(SCREEN_W / 2, SCREEN_H - 205, 14.0f,
                       (Color){255, 255, 210, 255});
        }
        EndDrawing();
        frame_count++;
        drawn_frames++;
        if (shot && drawn_frames >= 3) {
            TakeScreenshot("mini_doom_ui.png");
            break;
        }
    }
    EnableCursor();
    UnloadTexture(wall_texture);
    CloseWindow();
    map.clear();
    enemies.clear();
    depths.clear();
    return 0;
}
