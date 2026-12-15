/* mini_minecraft_policies.cp - playable first-person voxel game in C+.
 *
 * A first-person voxel game in Modern C+: walk, look, jump, break and
 * place blocks.
 *
 * Memory policies (see MEMORY_POLICIES.md):
 *   world   vector<int, arena>      one region, freed at once
 *   hotbar  vector<int, pool>       fixed slots recycled by selection
 *   hit     vector<int, datastack>  per-frame scratch from the raycast
 *
 * Controls: WASD move, mouse look, Space jump, LMB break, RMB place,
 *           1/2/3 select block, Esc close.
 *
 * Build & run (from repo root):
 *   sh examples/games/run.sh minecraft
 * Headless check:
 *   MINECRAFT_PROOF=1 ./examples/games/out/cplus_minecraft
 */
#include "cplus/cplus.h"
#include "stdlib/io.hp"
#include "stdlib/ctl/vector.hp"
#include <raylib.h>
#include <rlgl.h>
#include <math.h>
#include <stdint.h>

#define W 24
#define D 8

static unsigned mix32(unsigned x) {
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

static Texture2D make_block_texture(Color first, Color second) {
    Image image = GenImageChecked(16, 16, 4, 4, first, second);
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    return texture;
}

static int solid_at(vector<int, arena> world, int x, int y, int z) {
    if (x < 0 || x >= W || z < 0 || z >= W || y < 0)
        return 1;
    if (y >= D)
        return 0;
    int cell_index = (x * W + z) * D + y;
    return world[cell_index] != 0;
}

static int block_at(vector<int, arena> world, int x, int y, int z) {
    if (x < 0 || x >= W || z < 0 || z >= W || y < 0 || y >= D)
        return 0;
    int cell_index = (x * W + z) * D + y;
    return world[cell_index];
}

static void set_block(vector<int, arena> world, int x, int y, int z, int v) {
    if (x < 0 || x >= W || z < 0 || z >= W || y < 0 || y >= D)
        return;
    int cell_index = (x * W + z) * D + y;
    world[cell_index] = v;
}

/* Player AABB: 0.6 wide, 1.75 tall, feet at (x, y, z). */
static int collides(vector<int, arena> world, float x, float y, float z) {
    int x0 = (int)floorf(x - 0.3f), x1 = (int)floorf(x + 0.3f);
    int z0 = (int)floorf(z - 0.3f), z1 = (int)floorf(z + 0.3f);
    int y0 = (int)floorf(y + 0.05f), y1 = (int)floorf(y + 1.7f);
    int bx, by, bz;
    for (bx = x0; bx <= x1; ++bx)
        for (bz = z0; bz <= z1; ++bz)
            for (by = y0; by <= y1; ++by)
                if (solid_at(world, bx, by, bz))
                    return 1;
    return 0;
}

static int raycast_block(vector<int, arena> world, float x, float y, float z,
                         float direction_x, float direction_y, float direction_z, int *bx, int *by,
                         int *bz, int *px, int *player_y, int *pz) {
    float ray_distance;
    int lx = -999, ly = -999, lz = -999;
    for (ray_distance = 0.0f; ray_distance < 6.0f; ray_distance += 0.04f) {
        int cell_x = (int)floorf(x + direction_x * ray_distance);
        int cell_y = (int)floorf(y + direction_y * ray_distance);
        int cell_z = (int)floorf(z + direction_z * ray_distance);
        if (cell_x == lx && cell_y == ly && cell_z == lz)
            continue;
        if (solid_at(world, cell_x, cell_y, cell_z)) {
            *bx = cell_x; *by = cell_y; *bz = cell_z;
            *px = lx; *player_y = ly; *pz = lz;
            return 1;
        }
        lx = cell_x; ly = cell_y; lz = cell_z;
    }
    return 0;
}

int main(void) {
    vector<int, arena> world;
    vector<int, pool> hotbar;
    vector<int, datastack> hit;

    int x, z, y;
    size_t index, cell_index;
    int proof = getenv("MINECRAFT_PROOF") != (char *)0;
    int shot = getenv("MINECRAFT_SHOT") != (char *)0;

    for (index = 0; index < (size_t)(W * W * D); ++index)
        world.push(0);
    for (z = 0; z < W; ++z) {
        for (x = 0; x < W; ++x) {
            unsigned column_height = 2u + (mix32((unsigned)(x * 31 + z)) % 5u);
            for (y = 0; y < D; ++y) {
                cell_index = (size_t)((x * W + z) * D + y);
                world[cell_index] = (int)y < (int)column_height
                    ? (y == 0 ? 3 : (y == (int)column_height - 1 ? 1 : 2)) : 0;
            }
        }
    }
    /* trees: wood trunk + leaves canopy */
    for (z = 2; z < W - 2; ++z) {
        for (x = 2; x < W - 2; ++x) {
            int ground_y = -1;
            if (mix32((unsigned)(x * 97 + z * 57)) % 29u != 0u)
                continue;
            for (y = 0; y < D; ++y) {
                cell_index = (size_t)((x * W + z) * D + y);
                if (world[cell_index])
                    ground_y = y;
            }
            if (ground_y < 0 || ground_y + 3 >= D)
                continue;
            set_block(world, x, ground_y + 1, z, 4);
            set_block(world, x, ground_y + 2, z, 4);
            set_block(world, x, ground_y + 3, z, 5);
            set_block(world, x + 1, ground_y + 3, z, 5);
            set_block(world, x - 1, ground_y + 3, z, 5);
            set_block(world, x, ground_y + 3, z + 1, 5);
            set_block(world, x, ground_y + 3, z - 1, 5);
            set_block(world, x, ground_y + 4, z, 5);
        }
    }
    hotbar.push(1); /* grass */
    hotbar.push(2); /* dirt */
    hotbar.push(3); /* stone */
    int selected = 0;

    if (proof) {
        int blocks = 0;
        for (index = 0; index < (size_t)(W * W * D); ++index)
            blocks += world[index] != 0;
        int top_block = -1;
        for (y = D - 1; y >= 0; --y) {
            cell_index = (size_t)((12 * W + 12) * D + y);
            if (world[cell_index]) { top_block = y; break; }
        }
        set_block(world, 12, top_block, 12, 0);
        int blocks_after = 0;
        for (index = 0; index < (size_t)(W * W * D); ++index)
            blocks_after += world[index] != 0;
        set_block(world, 12, top_block, 12, hotbar[selected]);
        int placed = 0;
        for (index = 0; index < (size_t)(W * W * D); ++index)
            placed += world[index] != 0;
        println("mini minecraft: blocks={} mined={} placed={} hotbar={}",
                blocks, blocks_after == blocks - 1, placed == blocks, hotbar[0]);
        world.clear();
        hotbar.clear();
        hit.clear();
        return (blocks_after == blocks - 1 && placed == blocks) ? 0 : 1;
    }

    InitWindow(1000, 700, "C+ mini minecraft - WASD / mouse / LMB / RMB");
    SetTargetFPS(60);
    Texture2D block_textures[6];
    block_textures[1] = make_block_texture((Color){72, 160, 72, 255},
                                           (Color){56, 140, 60, 255});
    block_textures[2] = make_block_texture((Color){150, 105, 70, 255},
                                           (Color){130, 90, 60, 255});
    block_textures[3] = make_block_texture((Color){135, 135, 140, 255},
                                           (Color){115, 115, 120, 255});
    block_textures[4] = make_block_texture((Color){140, 100, 60, 255},
                                           (Color){120, 85, 50, 255});
    block_textures[5] = make_block_texture((Color){50, 130, 55, 255},
                                           (Color){40, 110, 45, 255});
    DisableCursor();

    float px = 12.0f, pz = 12.0f;
    float player_y = (float)D;
    float yaw = 0.0f, pitch = -0.15f;
    float velocity_y = 0.0f;
    int on_ground = 0;
    int drawn_frames = 0;
    while (!WindowShouldClose()) {
        float delta_time = GetFrameTime();
        if (delta_time > 0.05f) delta_time = 0.05f;

        Vector2 md = GetMouseDelta();
        yaw -= md.x * 0.0035f;
        pitch -= md.y * 0.0035f;
        if (pitch > 1.4f) pitch = 1.4f;
        if (pitch < -1.4f) pitch = -1.4f;

        float fx = sinf(yaw), fz = cosf(yaw);
        float rx = cosf(yaw), rz = -sinf(yaw);
        float speed = 6.0f * delta_time;
        float nx = px, nz = pz;
        if (IsKeyDown(KEY_W)) { nx += fx * speed; nz += fz * speed; }
        if (IsKeyDown(KEY_S)) { nx -= fx * speed; nz -= fz * speed; }
        if (IsKeyDown(KEY_D)) { nx += rx * speed; nz += rz * speed; }
        if (IsKeyDown(KEY_A)) { nx -= rx * speed; nz -= rz * speed; }
        if (!collides(world, nx, player_y, pz)) px = nx;
        if (!collides(world, px, player_y, nz)) pz = nz;

        if (IsKeyDown(KEY_SPACE) && on_ground) { velocity_y = 8.0f; on_ground = 0; }
        velocity_y -= 22.0f * delta_time;
        float ny = player_y + velocity_y * delta_time;
        if (!collides(world, px, ny, pz)) {
            player_y = ny;
            on_ground = 0;
        } else {
            if (velocity_y < 0.0f) on_ground = 1;
            velocity_y = 0.0f;
        }

        if (IsKeyPressed(KEY_ONE)) selected = 0;
        if (IsKeyPressed(KEY_TWO)) selected = 1;
        if (IsKeyPressed(KEY_THREE)) selected = 2;

        float eye_y = player_y + 1.6f;
        float cp = cosf(pitch);
        float direction_x = fx * cp, dyy = sinf(pitch), direction_z = fz * cp;
        int bx = 0, by = 0, bz = 0, ox = 0, oy = 0, oz = 0;
        int hit_any = raycast_block(world, px, eye_y, pz, direction_x, dyy, direction_z,
                                   &bx, &by, &bz, &ox, &oy, &oz);
        if (hit_any) {
            hit.push(bx); hit.push(by); hit.push(bz);
        }
        if (hit_any && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            set_block(world, bx, by, bz, 0);
        if (hit_any && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            if (!(ox == (int)floorf(px) && oz == (int)floorf(pz) &&
                  (oy == (int)floorf(player_y) || oy == (int)floorf(player_y + 1.0f))))
                set_block(world, ox, oy, oz, hotbar[selected]);
        }

        Camera3D cam = {0};
        cam.position = (Vector3){px, eye_y, pz};
        cam.target = (Vector3){px + direction_x, eye_y + dyy, pz + direction_z};
        cam.up = (Vector3){0.0f, 1.0f, 0.0f};
        cam.fovy = 70.0f;
        cam.projection = CAMERA_PERSPECTIVE;

        BeginDrawing();
        ClearBackground((Color){120, 170, 255, 255});
        BeginMode3D(cam);
        int block_type;
        for (block_type = 1; block_type <= 5; ++block_type) {
            rlSetTexture(block_textures[block_type].id);
            for (z = 0; z < W; ++z) {
                for (x = 0; x < W; ++x) {
                    for (y = 0; y < D; ++y) {
                        cell_index = (size_t)((x * W + z) * D + y);
                        if (world[cell_index] != block_type)
                            continue;
                        DrawCube((Vector3){(float)x + 0.5f, (float)y + 0.5f,
                                           (float)z + 0.5f}, 1.0f, 1.0f, 1.0f,
                                 (Color){255, 255, 255, 255});
                    }
                }
            }
            rlSetTexture(0);
        }
        if (hit_any)
            DrawCubeWires((Vector3){(float)bx + 0.5f, (float)by + 0.5f,
                                    (float)bz + 0.5f}, 1.02f, 1.02f, 1.02f,
                          (Color){255, 255, 255, 255});
        EndMode3D();

        DrawLine(500 - 8, 350, 500 + 8, 350, (Color){255, 255, 255, 220});
        DrawLine(500, 350 - 8, 500, 350 + 8, (Color){255, 255, 255, 220});
        DrawText("C+ mini minecraft", 12, 12, 24, (Color){245, 245, 247, 255});
        DrawText("WASD move  mouse look  Space jump", 12, 42, 18,
                 (Color){225, 225, 230, 255});
        DrawText("LMB break  RMB place  1/2/3 block", 12, 66, 18,
                 (Color){225, 225, 230, 255});
        DrawText(TextFormat("block %d  x %.1f y %.1f z %.1f  fps %d",
                            hotbar[selected], px, player_y, pz, GetFPS()),
                 12, 672, 18, (Color){225, 225, 230, 255});
        EndDrawing();
        hit.clear(); /* per-frame scratch is rewound every frame */
        drawn_frames++;
        if (shot && drawn_frames >= 3) {
            TakeScreenshot("mini_minecraft_ui.png");
            break;
        }
    }
    EnableCursor();
    for (index = 1; index < 6; ++index)
        UnloadTexture(block_textures[index]);
    CloseWindow();
    world.clear();
    hotbar.clear();
    hit.clear();
    return 0;
}
