/* mini_doom.cp - playable first-person raycaster in C+.
 *
 * Ported from the Goose 3D sample workload (samples/31_mini_doom.goose) and
 * rebuilt as a real game: move, strafe, look, shoot enemies, take damage.
 *
 * Memory policies (see examples/cplus_stl/MEMORY_POLICIES.md):
 *   map      vector<int, arena>      level grid, one lifetime
 *   enemies  vector<int, pool>       fixed slots (x, z, hp) recycled on death
 *   depths   vector<int, datastack>  per-column ray depths, rewound per frame
 *
 * Controls: WASD move/strafe, mouse or arrows look, Space/LMB shoot,
 *           Esc close.
 *
 * Build & run (from repo root):
 *   sh examples/3d_games/run.sh doom
 * Headless check:
 *   DOOM_PROOF=1 ./examples/3d_games/out/mini_doom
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
#define WIN_KILLS 10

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
    int idx = x * MW + z;
    return map[idx];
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

static int cast_ray(vector<int, arena> map, float x, float z, float dx,
                    float dz, float *out_dist, int *out_side) {
    int mx = (int)floorf(x), mz = (int)floorf(z);
    float ddx = dx == 0.0f ? 1e30f : fabsf(1.0f / dx);
    float ddz = dz == 0.0f ? 1e30f : fabsf(1.0f / dz);
    int stepx = dx < 0.0f ? -1 : 1;
    int stepz = dz < 0.0f ? -1 : 1;
    float sdx = (dx < 0.0f ? (x - mx) : (mx + 1 - x)) * ddx;
    float sdz = (dz < 0.0f ? (z - mz) : (mz + 1 - z)) * ddz;
    int side = 0;
    float dist = 0.0f;
    int i;
    for (i = 0; i < 64; ++i) {
        if (sdx < sdz) { dist = sdx; sdx += ddx; mx += stepx; side = 0; }
        else           { dist = sdz; sdz += ddz; mz += stepz; side = 1; }
        if (mx < 0 || mx >= MW || mz < 0 || mz >= MH)
            break;
        int idx = mx * MW + mz;
        if (map[idx])
            break;
    }
    *out_dist = dist;
    *out_side = side;
    return i < 64 ? 1 : 0;
}

int main(void) {
    vector<int, arena> map;
    vector<int, pool> enemies;
    vector<int, pool> pickups;
    vector<int, datastack> depths;

    int x, z, i, idx;
    int proof = getenv("DOOM_PROOF") != (char *)0;
    int shot = getenv("DOOM_SHOT") != (char *)0;

    for (i = 0; i < MW * MH; ++i)
        map.push(0);
    for (z = 0; z < MH; ++z) {
        for (x = 0; x < MW; ++x) {
            int wall = 0;
            if (x == 0 || z == 0 || x == MW - 1 || z == MH - 1)
                wall = 1;
            else if ((mix32((unsigned)(x * 131 + z * 17)) % 100u) < 12u)
                wall = 1 + (int)(mix32((unsigned)(x + z)) % 3u);
            idx = x * MW + z;
            map[idx] = wall;
        }
    }
    /* open spawn area */
    for (z = 10; z <= 13; ++z)
        for (x = 10; x <= 13; ++x) {
            idx = x * MW + z;
            map[idx] = 0;
        }

    /* enemies: three pool slots each (x, z, hp) */
    for (i = 0; i < 6; ++i) {
        int ex = 3 + (int)(mix32((unsigned)(i * 7 + 3)) % 18u);
        int ez = 3 + (int)(mix32((unsigned)(i * 13 + 5)) % 18u);
        if (map_at(map, ex, ez)) { ex = 18; ez = 12; }
        enemies.push(ex);
        enemies.push(ez);
        enemies.push(3);
    }
    /* medkits: three pool slots each (x, z, active) */
    for (i = 0; i < 4; ++i) {
        int ex = 3 + (int)(mix32((unsigned)(i * 11 + 7)) % 18u);
        int ez = 3 + (int)(mix32((unsigned)(i * 19 + 2)) % 18u);
        if (map_at(map, ex, ez)) { ex = 5; ez = 5; }
        pickups.push(ex);
        pickups.push(ez);
        pickups.push(1);
    }

    float px = 12.0f, pz = 12.0f;
    float yaw = 0.0f;
    int hp = 100;
    int kills = 0;
    int frames = 0;

    if (proof) {
        int alive = 0;
        for (i = 0; i < (int)enemies.size(); i += 3)
            if (enemies[i + 2] > 0) alive++;
        float d = 0.0f;
        int side = 0;
        int hit = cast_ray(map, px, pz, sinf(yaw), cosf(yaw), &d, &side);
        println("mini doom: enemies={} ray_hit={} dist={} map={}",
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
    float hurt_timer = 0.0f;
    int drawn_frames = 0;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;

        Vector2 md = GetMouseDelta();
        yaw += md.x * 0.0035f;
        if (IsKeyDown(KEY_LEFT)) yaw -= 2.0f * dt;
        if (IsKeyDown(KEY_RIGHT)) yaw += 2.0f * dt;

        float fx = sinf(yaw), fz = cosf(yaw);
        float rx = cosf(yaw), rz = -sinf(yaw);
        float speed = 4.0f * dt;
        float nx = px, nz = pz;
        if (IsKeyDown(KEY_W)) { nx += fx * speed; nz += fz * speed; }
        if (IsKeyDown(KEY_S)) { nx -= fx * speed; nz -= fz * speed; }
        if (IsKeyDown(KEY_D)) { nx += rx * speed; nz += rz * speed; }
        if (IsKeyDown(KEY_A)) { nx -= rx * speed; nz -= rz * speed; }
        if (!blocked(map, nx, pz)) px = nx;
        if (!blocked(map, px, nz)) pz = nz;

        int shoot = IsKeyPressed(KEY_SPACE) ||
                    IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        if (shoot)
            muzzle_timer = 0.12f;
        if (muzzle_timer > 0.0f)
            muzzle_timer -= dt;
        if (shoot) {
            int best = -1;
            float best_d = 1e9f;
            for (i = 0; i < (int)enemies.size(); i += 3) {
                int s = enemies[i + 2];
                if (s <= 0) continue;
                float ex = (float)enemies[i] + 0.5f;
                float ez = (float)enemies[i + 1] + 0.5f;
                float dx = ex - px, dz = ez - pz;
                float dd = sqrtf(dx * dx + dz * dz);
                float dot = (dx * fx + dz * fz) / (dd + 1e-6f);
                if (dot > 0.92f && dd < best_d) { best_d = dd; best = i; }
            }
            if (best >= 0 && best_d < 14.0f) {
                int left = enemies[best + 2] - 1;
                enemies[best + 2] = left;
                if (left <= 0) {
                    kills++;
                    /* recycle the pool slot: respawn away from the player */
                    int spawn_x = 2 + (int)(mix32((unsigned)(frames + 3)) % 20u);
                    int spawn_z = 2 + (int)(mix32((unsigned)(frames + 17)) % 20u);
                    if (map_at(map, spawn_x, spawn_z)) {
                        spawn_x = 20; spawn_z = 20;
                    }
                    enemies[best] = spawn_x;
                    enemies[best + 1] = spawn_z;
                    enemies[best + 2] = 3;
                }
            }
        }

        /* enemies chase and hurt on contact */
        for (i = 0; i < (int)enemies.size(); i += 3) {
            int s = enemies[i + 2];
            if (s <= 0) continue;
            float ex = (float)enemies[i] + 0.5f;
            float ez = (float)enemies[i + 1] + 0.5f;
            float dx = px - ex, dz = pz - ez;
            float dd = sqrtf(dx * dx + dz * dz);
            if (dd > 0.8f && dd < 9.0f) {
                float step = 1.2f * dt;
                float mx = ex + dx / dd * step;
                float mz = ez + dz / dd * step;
                if (!blocked(map, mx, ez)) {
                    int vx = (int)floorf(mx);
                    enemies[i] = vx;
                }
                if (!blocked(map, ex, mz)) {
                    int vz = (int)floorf(mz);
                    enemies[i + 1] = vz;
                }
            } else if (dd <= 0.9f) {
                hp -= 1;
                hurt_timer = 0.18f;
            }
        }
        if (hp <= 0) {
            hp = 100;
        }

        /* medkit pickups: heal, then recycle the pool slot */
        for (i = 0; i < (int)pickups.size(); i += 3) {
            if (pickups[i + 2] == 0) continue;
            float ex = (float)pickups[i] + 0.5f;
            float ez = (float)pickups[i + 1] + 0.5f;
            float dx = px - ex, dz = pz - ez;
            float dd = sqrtf(dx * dx + dz * dz);
            if (dd < 0.8f) {
                if (hp < 100) hp += 25;
                if (hp > 100) hp = 100;
                int spawn_x = 2 + (int)(mix32((unsigned)(frames + i)) % 20u);
                int spawn_z = 2 + (int)(mix32((unsigned)(frames + i * 5)) % 20u);
                if (map_at(map, spawn_x, spawn_z)) { spawn_x = 18; spawn_z = 6; }
                pickups[i] = spawn_x;
                pickups[i + 1] = spawn_z;
                pickups[i + 2] = 1;
            }
        }

        BeginDrawing();
        ClearBackground((Color){30, 30, 34, 255});
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H / 2, (Color){46, 48, 56, 255});
        DrawRectangle(0, SCREEN_H / 2, SCREEN_W, SCREEN_H / 2,
                      (Color){62, 54, 44, 255});

        depths.clear();
        for (i = 0; i < RAYS; ++i) {
            float a = (float)i / (float)RAYS - 0.5f;
            float ang = yaw + a * FOV;
            float dx = sinf(ang), dz = cosf(ang);
            float dist = 0.0f;
            int side = 0;
            cast_ray(map, px, pz, dx, dz, &dist, &side);
            float corrected = dist * cosf(ang - yaw);
            if (corrected < 0.05f) corrected = 0.05f;
            depths.push((int)(corrected * 100.0f));

            int h = (int)(SCREEN_H * 0.75f / corrected);
            if (h > SCREEN_H * 2) h = SCREEN_H * 2;
            int shade = 150 - (int)(corrected * 8.0f);
            if (shade < 30) shade = 30;
            if (side) shade = shade * 2 / 3;
            Color tint = (Color){b8(shade + 60), b8(shade + 40),
                                 b8(shade + 30), 255};
            Rectangle source = {(float)((i * 5) % 64), 0.0f, 1.0f, 64.0f};
            Rectangle dest = {(float)(i * COL_W),
                              (float)(SCREEN_H / 2 - h / 2),
                              (float)COL_W, (float)h};
            DrawTexturePro(wall_texture, source, dest, (Vector2){0.0f, 0.0f},
                           0.0f, tint);
        }

        /* enemies as simple billboards, sorted by nothing (small counts) */
        for (i = 0; i < (int)enemies.size(); i += 3) {
            int s = enemies[i + 2];
            if (s <= 0) continue;
            float ex = (float)enemies[i] + 0.5f;
            float ez = (float)enemies[i + 1] + 0.5f;
            float dx = ex - px, dz = ez - pz;
            float dd = sqrtf(dx * dx + dz * dz);
            float dot = (dx * fx + dz * fz) / (dd + 1e-6f);
            if (dot <= 0.1f) continue;
            int sx = (int)(SCREEN_W / 2 + (dx * rz - dz * rx) / dot * 20.0f);
            int size = (int)(420.0f / (dd + 0.5f));
            if (size < 4) size = 4;
            int sy = SCREEN_H / 2;
            DrawRectangle(sx - size / 2, sy - size, size, size,
                          (Color){190, 60, 70, 255});
            DrawCircle(sx, sy - size - 4, (float)size / 5.0f,
                       (Color){240, 200, 180, 255});
            DrawText(TextFormat("%d", s), sx - 6, sy - size / 2, 18,
                     (Color){255, 230, 230, 255});
        }

        DrawLine(SCREEN_W / 2 - 10, SCREEN_H / 2, SCREEN_W / 2 + 10,
                 SCREEN_H / 2, (Color){255, 255, 255, 220});
        DrawLine(SCREEN_W / 2, SCREEN_H / 2 - 10, SCREEN_W / 2,
                 SCREEN_H / 2 + 10, (Color){255, 255, 255, 220});
        DrawText("C+ mini doom", 12, 12, 24, (Color){245, 245, 247, 255});
        DrawText("WASD move  mouse look  Space/LMB shoot", 12, 42, 18,
                 (Color){225, 225, 230, 255});
        DrawText(TextFormat("HP %d   KILLS %d/%d   enemies %d", hp, kills,
                            WIN_KILLS, (int)depths.size() / 100),
                 12, SCREEN_H - 30, 18, (Color){225, 225, 230, 255});
        DrawRectangle(12, SCREEN_H - 54, hp * 2, 14,
                      hp > 30 ? (Color){80, 200, 110, 255}
                              : (Color){220, 80, 80, 255});

        /* pistol + muzzle flash, with a walk bob */
        int bob = (int)(sinf((float)frames * 0.25f) * 5.0f);
        DrawRectangle(SCREEN_W / 2 - 34, SCREEN_H - 130 + bob, 68, 130,
                      (Color){38, 38, 44, 255});
        DrawRectangle(SCREEN_W / 2 - 20, SCREEN_H - 178 + bob, 40, 70,
                      (Color){58, 58, 66, 255});
        DrawRectangle(SCREEN_W / 2 - 8, SCREEN_H - 200 + bob, 16, 30,
                      (Color){30, 30, 36, 255});
        if (muzzle_timer > 0.0f) {
            DrawCircle(SCREEN_W / 2, SCREEN_H - 205 + bob, 26.0f,
                       (Color){255, 220, 90, 255});
            DrawCircle(SCREEN_W / 2, SCREEN_H - 205 + bob, 14.0f,
                       (Color){255, 255, 210, 255});
        }
        if (hurt_timer > 0.0f) {
            int alpha = (int)(hurt_timer * 700.0f);
            if (alpha > 120) alpha = 120;
            DrawRectangle(0, 0, SCREEN_W, SCREEN_H,
                          (Color){255, 0, 0, b8(alpha)});
            hurt_timer -= dt;
        }
        if (kills >= WIN_KILLS)
            DrawText("YOU WIN - Esc to quit", SCREEN_W / 2 - 150,
                     SCREEN_H / 2 + 160, 30, (Color){255, 230, 120, 255});
        EndDrawing();
        frames++;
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
