/* C+ Doom - a playable first-person raycaster in Modern C+.
 *
 * Memory policies (see examples/cplus_stl/MEMORY_POLICIES.md):
 *   map      vector<int, arena>      level grid, one lifetime
 *   enemies  vector<int, pool>       fixed slots (column, row, health)
 *   depths   vector<int, datastack>  per-column ray depths, rewound per frame
 *
 * Controls: WASD move/strafe, mouse or arrows look, Space/LMB shoot,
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

#define MAP_WIDTH 24
#define MAP_HEIGHT 24
#define SCREEN_WIDTH 1000
#define SCREEN_HEIGHT 700
#define COLUMN_WIDTH 2
#define RAY_COUNT (SCREEN_WIDTH / COLUMN_WIDTH)
#define FIELD_OF_VIEW 1.1f

static unsigned char clamp_byte(int value) {
    return (unsigned char)(value & 255);
}

static unsigned mix_hash(unsigned value) {
    value ^= value >> 16; value *= 0x7feb352du;
    value ^= value >> 15; value *= 0x846ca68bu;
    value ^= value >> 16;
    return value;
}

class DoomGame {
public:
    DoomGame();
    int run();
    int prove();

private:
    vector<int, arena> map;
    vector<int, pool> enemies;
    vector<int, datastack> depths;

    float player_x;
    float player_z;
    float view_angle;
    int health;
    int kill_count;
    int frame_count;
    float muzzle_timer;

    int map_at(int column, int row);
    int blocked(float x, float z);
    int cast_ray(float x, float z, float direction_x, float direction_z,
                 float *out_distance, int *out_side);
    void build_level();
    void spawn_enemies();
    void update(float delta_time, int shoot_pressed);
    void draw_world(Texture2D wall_texture);
    void draw_hud(void);
};

DoomGame::DoomGame() {
    this->player_x = 12.0f;
    this->player_z = 12.0f;
    this->view_angle = 0.0f;
    this->health = 100;
    this->kill_count = 0;
    this->frame_count = 0;
    this->muzzle_timer = 0.0f;
    this->build_level();
    this->spawn_enemies();
}

int DoomGame::map_at(int column, int row) {
    if (column < 0 || column >= MAP_WIDTH || row < 0 || row >= MAP_HEIGHT)
        return 1;
    int cell_index = column * MAP_WIDTH + row;
    return this->map[cell_index];
}

int DoomGame::blocked(float x, float z) {
    int cell_x = (int)floorf(x);
    int cell_z = (int)floorf(z);
    if (this->map_at(cell_x, cell_z))
        return 1;
    if (this->map_at((int)floorf(x + 0.2f), cell_z))
        return 1;
    if (this->map_at((int)floorf(x - 0.2f), cell_z))
        return 1;
    if (this->map_at(cell_x, (int)floorf(z + 0.2f)))
        return 1;
    if (this->map_at(cell_x, (int)floorf(z - 0.2f)))
        return 1;
    return 0;
}

int DoomGame::cast_ray(float x, float z, float direction_x,
                       float direction_z, float *out_distance, int *out_side) {
    int chase_x = (int)floorf(x);
    int chase_z = (int)floorf(z);
    float delta_distance_x = direction_x == 0.0f ? 1e30f : fabsf(1.0f / direction_x);
    float delta_distance_z = direction_z == 0.0f ? 1e30f : fabsf(1.0f / direction_z);
    int step_x = direction_x < 0.0f ? -1 : 1;
    int step_z = direction_z < 0.0f ? -1 : 1;
    float side_distance_x =
        (direction_x < 0.0f ? (x - chase_x) : (chase_x + 1 - x)) * delta_distance_x;
    float side_distance_z =
        (direction_z < 0.0f ? (z - chase_z) : (chase_z + 1 - z)) * delta_distance_z;
    int wall_side = 0;
    float ray_distance = 0.0f;
    int index;
    for (index = 0; index < 64; ++index) {
        if (side_distance_x < side_distance_z) {
            ray_distance = side_distance_x;
            side_distance_x += delta_distance_x;
            chase_x += step_x;
            wall_side = 0;
        } else {
            ray_distance = side_distance_z;
            side_distance_z += delta_distance_z;
            chase_z += step_z;
            wall_side = 1;
        }
        if (chase_x < 0 || chase_x >= MAP_WIDTH ||
            chase_z < 0 || chase_z >= MAP_HEIGHT)
            break;
        int cell_index = chase_x * MAP_WIDTH + chase_z;
        if (this->map[cell_index])
            break;
    }
    *out_distance = ray_distance;
    *out_side = wall_side;
    return index < 64 ? 1 : 0;
}

void DoomGame::build_level() {
    int column, row, index, cell_index;
    for (index = 0; index < MAP_WIDTH * MAP_HEIGHT; ++index)
        this->map.push(0);
    for (row = 0; row < MAP_HEIGHT; ++row) {
        for (column = 0; column < MAP_WIDTH; ++column) {
            int wall = 0;
            if (column == 0 || row == 0 ||
                column == MAP_WIDTH - 1 || row == MAP_HEIGHT - 1)
                wall = 1;
            else if ((mix_hash((unsigned)(column * 131 + row * 17)) % 100u) < 12u)
                wall = 1 + (int)(mix_hash((unsigned)(column + row)) % 3u);
            cell_index = column * MAP_WIDTH + row;
            this->map[cell_index] = wall;
        }
    }
    for (row = 10; row <= 13; ++row)
        for (column = 10; column <= 13; ++column) {
            cell_index = column * MAP_WIDTH + row;
            this->map[cell_index] = 0;
        }
}

void DoomGame::spawn_enemies() {
    int index;
    for (index = 0; index < 6; ++index) {
        int enemy_x = 3 + (int)(mix_hash((unsigned)(index * 7 + 3)) % 18u);
        int enemy_z = 3 + (int)(mix_hash((unsigned)(index * 13 + 5)) % 18u);
        if (this->map_at(enemy_x, enemy_z)) { enemy_x = 18; enemy_z = 12; }
        this->enemies.push(enemy_x);
        this->enemies.push(enemy_z);
        this->enemies.push(3);
    }
}

int DoomGame::prove() {
    int index, alive = 0;
    for (index = 0; index < (int)this->enemies.size(); index += 3)
        if (this->enemies[index + 2] > 0)
            alive++;
    float distance = 0.0f;
    int wall_side = 0;
    int hit = this->cast_ray(this->player_x, this->player_z,
                            sinf(this->view_angle), cosf(this->view_angle),
                            &distance, &wall_side);
    println("mini doom: enemies={} ray_hit={} ray_distance={} map={}",
            alive, hit, (int)(distance * 10.0f), this->map_at(0, 0));
    return (alive == 6 && hit) ? 0 : 1;
}

void DoomGame::update(float delta_time, int shoot_pressed) {
    int index;
    Vector2 mouse_delta = GetMouseDelta();
    this->view_angle += mouse_delta.x * 0.0035f;
    if (IsKeyDown(KEY_LEFT)) this->view_angle -= 2.0f * delta_time;
    if (IsKeyDown(KEY_RIGHT)) this->view_angle += 2.0f * delta_time;

    float forward_x = sinf(this->view_angle);
    float forward_z = cosf(this->view_angle);
    float right_x = cosf(this->view_angle);
    float right_z = -sinf(this->view_angle);
    float move_speed = 4.0f * delta_time;
    float next_x = this->player_x;
    float next_z = this->player_z;
    if (IsKeyDown(KEY_W)) { next_x += forward_x * move_speed; next_z += forward_z * move_speed; }
    if (IsKeyDown(KEY_S)) { next_x -= forward_x * move_speed; next_z -= forward_z * move_speed; }
    if (IsKeyDown(KEY_D)) { next_x += right_x * move_speed; next_z += right_z * move_speed; }
    if (IsKeyDown(KEY_A)) { next_x -= right_x * move_speed; next_z -= right_z * move_speed; }
    if (!this->blocked(next_x, this->player_z)) this->player_x = next_x;
    if (!this->blocked(this->player_x, next_z)) this->player_z = next_z;

    if (shoot_pressed)
        this->muzzle_timer = 0.12f;
    if (this->muzzle_timer > 0.0f)
        this->muzzle_timer -= delta_time;
    if (shoot_pressed) {
        int best_enemy = -1;
        float best_distance = 1e9f;
        for (index = 0; index < (int)this->enemies.size(); index += 3) {
            int enemy_health = this->enemies[index + 2];
            if (enemy_health <= 0)
                continue;
            float enemy_x = (float)this->enemies[index] + 0.5f;
            float enemy_z = (float)this->enemies[index + 1] + 0.5f;
            float delta_x = enemy_x - this->player_x;
            float delta_z = enemy_z - this->player_z;
            float distance = sqrtf(delta_x * delta_x + delta_z * delta_z);
            float dot = (delta_x * forward_x + delta_z * forward_z) /
                        (distance + 1e-6f);
            if (dot > 0.92f && distance < best_distance) {
                best_distance = distance;
                best_enemy = index;
            }
        }
        if (best_enemy >= 0 && best_distance < 14.0f) {
            int remaining_health = this->enemies[best_enemy + 2] - 1;
            this->enemies[best_enemy + 2] = remaining_health;
            if (remaining_health <= 0)
                this->kill_count++;
        }
    }

    for (index = 0; index < (int)this->enemies.size(); index += 3) {
        int enemy_health = this->enemies[index + 2];
        if (enemy_health <= 0)
            continue;
        float enemy_x = (float)this->enemies[index] + 0.5f;
        float enemy_z = (float)this->enemies[index + 1] + 0.5f;
        float delta_x = this->player_x - enemy_x;
        float delta_z = this->player_z - enemy_z;
        float distance = sqrtf(delta_x * delta_x + delta_z * delta_z);
        if (distance > 0.8f && distance < 9.0f) {
            float chase_step = 1.2f * delta_time;
            float chase_x = enemy_x + delta_x / distance * chase_step;
            float chase_z = enemy_z + delta_z / distance * chase_step;
            if (!this->blocked(chase_x, enemy_z))
                this->enemies[index] = (int)floorf(chase_x);
            if (!this->blocked(enemy_x, chase_z))
                this->enemies[index + 1] = (int)floorf(chase_z);
        } else if (distance <= 0.9f) {
            this->health -= 1;
        }
    }
    if (this->health <= 0)
        this->health = 0;
}

void DoomGame::draw_world(Texture2D wall_texture) {
    int index;
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT / 2,
                  (Color){46, 48, 56, 255});
    DrawRectangle(0, SCREEN_HEIGHT / 2, SCREEN_WIDTH, SCREEN_HEIGHT / 2,
                  (Color){62, 54, 44, 255});

    this->depths.clear();
    for (index = 0; index < RAY_COUNT; ++index) {
        float angle_offset = (float)index / (float)RAY_COUNT - 0.5f;
        float ray_angle = this->view_angle + angle_offset * FIELD_OF_VIEW;
        float direction_x = sinf(ray_angle);
        float direction_z = cosf(ray_angle);
        float ray_distance = 0.0f;
        int wall_side = 0;
        this->cast_ray(this->player_x, this->player_z, direction_x,
                       direction_z, &ray_distance, &wall_side);
        float corrected_distance =
            ray_distance * cosf(ray_angle - this->view_angle);
        if (corrected_distance < 0.05f)
            corrected_distance = 0.05f;
        this->depths.push((int)(corrected_distance * 100.0f));

        int wall_height = (int)(SCREEN_HEIGHT * 0.75f / corrected_distance);
        if (wall_height > SCREEN_HEIGHT * 2)
            wall_height = SCREEN_HEIGHT * 2;
        int shade_level = 150 - (int)(corrected_distance * 8.0f);
        if (shade_level < 30)
            shade_level = 30;
        if (wall_side)
            shade_level = shade_level * 2 / 3;
        Color wall_tint = (Color){clamp_byte(shade_level + 60),
                                  clamp_byte(shade_level + 40),
                                  clamp_byte(shade_level + 30), 255};
        Rectangle source = {(float)((index * 5) % 64), 0.0f, 1.0f, 64.0f};
        Rectangle dest = {(float)(index * COLUMN_WIDTH),
                          (float)(SCREEN_HEIGHT / 2 - wall_height / 2),
                          (float)COLUMN_WIDTH, (float)wall_height};
        DrawTexturePro(wall_texture, source, dest, (Vector2){0.0f, 0.0f},
                       0.0f, wall_tint);
    }

    for (index = 0; index < (int)this->enemies.size(); index += 3) {
        int enemy_health = this->enemies[index + 2];
        if (enemy_health <= 0)
            continue;
        float enemy_x = (float)this->enemies[index] + 0.5f;
        float enemy_z = (float)this->enemies[index + 1] + 0.5f;
        float delta_x = enemy_x - this->player_x;
        float delta_z = enemy_z - this->player_z;
        float distance = sqrtf(delta_x * delta_x + delta_z * delta_z);
        float forward_x = sinf(this->view_angle);
        float forward_z = cosf(this->view_angle);
        float right_x = cosf(this->view_angle);
        float right_z = -sinf(this->view_angle);
        float dot = (delta_x * forward_x + delta_z * forward_z) /
                    (distance + 1e-6f);
        if (dot <= 0.1f)
            continue;
        int screen_x = (int)(SCREEN_WIDTH / 2 +
                             (delta_x * right_z - delta_z * right_x) / dot * 20.0f);
        int size = (int)(420.0f / (distance + 0.5f));
        if (size < 4)
            size = 4;
        int screen_y = SCREEN_HEIGHT / 2;
        DrawRectangle(screen_x - size / 2, screen_y - size, size, size,
                      (Color){190, 60, 70, 255});
        DrawCircle(screen_x, screen_y - size - 4, (float)size / 5.0f,
                   (Color){240, 200, 180, 255});
        DrawText(TextFormat("%d", enemy_health), screen_x - 6,
                 screen_y - size / 2, 18, (Color){255, 230, 230, 255});
    }
}

void DoomGame::draw_hud(void) {
    DrawLine(SCREEN_WIDTH / 2 - 10, SCREEN_HEIGHT / 2, SCREEN_WIDTH / 2 + 10,
             SCREEN_HEIGHT / 2, (Color){255, 255, 255, 220});
    DrawLine(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 10, SCREEN_WIDTH / 2,
             SCREEN_HEIGHT / 2 + 10, (Color){255, 255, 255, 220});
    DrawText("C+ Doom", 12, 12, 24, (Color){245, 245, 247, 255});
    DrawText("WASD move  mouse look  Space/LMB shoot", 12, 42, 18,
             (Color){225, 225, 230, 255});
    DrawText(TextFormat("HP %d   KILLS %d   enemies %d", this->health,
                        this->kill_count, (int)this->depths.size() / 100),
             12, SCREEN_HEIGHT - 30, 18, (Color){225, 225, 230, 255});
    DrawRectangle(12, SCREEN_HEIGHT - 54, this->health * 2, 14,
                  this->health > 30 ? (Color){80, 200, 110, 255}
                                    : (Color){220, 80, 80, 255});

    int walk_bob = (int)(sinf((float)this->frame_count * 0.25f) * 5.0f);
    DrawRectangle(SCREEN_WIDTH / 2 - 34, SCREEN_HEIGHT - 130 + walk_bob, 68,
                  130, (Color){38, 38, 44, 255});
    DrawRectangle(SCREEN_WIDTH / 2 - 20, SCREEN_HEIGHT - 178 + walk_bob, 40,
                  70, (Color){58, 58, 66, 255});
    DrawRectangle(SCREEN_WIDTH / 2 - 8, SCREEN_HEIGHT - 200 + walk_bob, 16,
                  30, (Color){30, 30, 36, 255});
    if (this->muzzle_timer > 0.0f) {
        DrawCircle(SCREEN_WIDTH / 2, SCREEN_HEIGHT - 205 + walk_bob, 26.0f,
                   (Color){255, 220, 90, 255});
        DrawCircle(SCREEN_WIDTH / 2, SCREEN_HEIGHT - 205 + walk_bob, 14.0f,
                   (Color){255, 255, 210, 255});
    }
}

int DoomGame::run() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "C+ Doom - WASD / mouse / Space");
    SetTargetFPS(60);
    DisableCursor();

    Image wall_image = GenImageColor(64, 64, (Color){70, 45, 38, 255});
    int brick_row, brick_column;
    for (brick_row = 0; brick_row < 64; brick_row += 16) {
        int offset = (brick_row / 16) % 2 ? 8 : 0;
        for (brick_column = -16; brick_column < 64; brick_column += 16) {
            ImageDrawRectangle(&wall_image, brick_column + offset, brick_row,
                               14, 14, (Color){120, 70, 55, 255});
            ImageDrawRectangle(&wall_image, brick_column + offset, brick_row,
                               14, 2, (Color){150, 95, 75, 255});
        }
    }
    Texture2D wall_texture = LoadTextureFromImage(wall_image);
    UnloadImage(wall_image);

    while (!WindowShouldClose()) {
        float delta_time = GetFrameTime();
        if (delta_time > 0.05f)
            delta_time = 0.05f;
        int shoot_pressed = IsKeyPressed(KEY_SPACE) ||
                            IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        this->update(delta_time, shoot_pressed);

        BeginDrawing();
        ClearBackground((Color){30, 30, 34, 255});
        this->draw_world(wall_texture);
        this->draw_hud();
        EndDrawing();
        this->frame_count++;
    }
    EnableCursor();
    UnloadTexture(wall_texture);
    CloseWindow();
    return 0;
}

int main(void) {
    try {
        DoomGame game = DoomGame();
        if (getenv("DOOM_PROOF") != (char *)0)
            return game.prove();
        return game.run();
    } catch (Exception error) {
        println("C+ Doom error ({}): {}", error.code, error.message);
        return 1;
    }
}
