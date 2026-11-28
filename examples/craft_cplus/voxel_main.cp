/* Raylib front end for the C+ voxel port.
 *
 * RAYLIB_PROOF=1 renders a fixed number of frames with a fixed camera path,
 * writes a real framebuffer PNG to out/craft.png and an FNV-1a checksum to
 * out/craft.hash.  Without the variable it is an interactive first person
 * window: WASD move, mouse look, LMB break, RMB place, E/R select, Tab fly. */
#include "voxel.hp"
#include <stdio.h>

static void vox_make_camera(VoxPlayer *p, Camera3D *cam) {
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
    vox_sight(p->rx, p->ry, &vx, &vy, &vz);
    cam->position = (Vector3){p->x, p->y, p->z};
    cam->target = (Vector3){p->x + vx, p->y + vy, p->z + vz};
    cam->up = (Vector3){0.0f, 1.0f, 0.0f};
    cam->fovy = 65.0f;
    cam->projection = CAMERA_PERSPECTIVE;
}

static Matrix vox_identity(void) {
    Matrix m = {0};
    m.m0 = 1.0f;
    m.m5 = 1.0f;
    m.m10 = 1.0f;
    m.m15 = 1.0f;
    return m;
}

static void vox_draw_scene(VoxWorld *w, VoxPlayer *p, Material material) {
    Camera3D cam = {0};
    vox_make_camera(p, &cam);
    BeginMode3D(cam);
    for (int i = 0; i < w->count; i++) {
        VoxChunk *c = &w->chunks[i];
        if (c->mesh_ready) {
            DrawMesh(c->mesh, material, vox_identity());
        }
    }
    EndMode3D();

    /* crosshair */
    int cx = GetScreenWidth() / 2;
    int cy = GetScreenHeight() / 2;
    DrawLine(cx - 8, cy, cx - 2, cy, (Color){255, 255, 255, 200});
    DrawLine(cx + 2, cy, cx + 8, cy, (Color){255, 255, 255, 200});
    DrawLine(cx, cy - 8, cx, cy - 2, (Color){255, 255, 255, 200});
    DrawLine(cx, cy + 2, cx, cy + 8, (Color){255, 255, 255, 200});

    DrawText("C+ VOXEL SANDBOX", 12, 10, 18, (Color){245, 245, 255, 255});
    DrawText("WASD move  mouse look  LMB break  RMB place  E/R item  TAB fly",
             12, 32, 13, (Color){210, 225, 240, 255});
    char buffer[128];
    snprintf(buffer, sizeof(buffer), "BLOCK %s   POS %d %d %d   BREAK %d PLACE %d",
             vox_block_name(p->selected),
             (int)p->x, (int)p->y, (int)p->z, p->breaks, p->places);
    DrawText(buffer, 12, 50, 13, (Color){200, 235, 200, 255});
    snprintf(buffer, sizeof(buffer), "CHUNKS %d  FACES %d  FLY %s",
             w->count, vox_world_faces(w), p->flying ? "ON" : "OFF");
    DrawText(buffer, 12, 68, 13, (Color){200, 220, 250, 255});
}

static void vox_write_hash(const char *path, unsigned int h) {
    FILE *f = fopen(path, "w");
    if (f != (FILE *)0) {
        fprintf(f, "%08x\n", h);
        fclose(f);
    }
}

int main(void) {
    const char *proof_env = getenv("RAYLIB_PROOF");
    int proof = proof_env != (char *)0;
    InitWindow(800, 600, "C+ voxel sandbox");
    SetTargetFPS(60);
    Material material = LoadMaterialDefault();

    VoxWorld world = VoxWorld(1);
    VoxPlayer player = VoxPlayer();
    player.spawn(&world);

    int hits = 0;
    if (proof) {
        player.ry = -0.35f;
        VoxBlockHit hit = {0, 0, 0, 0};
        hits = player.raycast(&world, 0, &hit);
        player.break_block(&world);
        player.place_block(&world);
        world.remesh();
    }

    int frames = 0;
    while (!WindowShouldClose()) {
        if (proof && frames >= VOX_PROOF_FRAMES) {
            break;
        }
        if (proof) {
            player.rx = 0.0f + (float)frames * 0.06f;
            player.ry = -0.35f;
        }
        else {
            Vector2 delta = GetMouseDelta();
            player.look(delta.x, delta.y);
            int sz = 0;
            int sx = 0;
            if (IsKeyDown(KEY_W)) sz--;
            if (IsKeyDown(KEY_S)) sz++;
            if (IsKeyDown(KEY_A)) sx--;
            if (IsKeyDown(KEY_D)) sx++;
            int jump = IsKeyDown(KEY_SPACE) ? 1 : 0;
            if (IsKeyPressed(KEY_TAB)) {
                player.flying = player.flying ? 0 : 1;
            }
            if (IsKeyPressed(KEY_E)) player.cycle_item(1);
            if (IsKeyPressed(KEY_R)) player.cycle_item(-1);
            float dt = GetFrameTime();
            if (dt > 0.05f) {
                dt = 0.05f;
            }
            player.move(&world, dt, sz, sx, jump);
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                player.break_block(&world);
                world.remesh();
            }
            if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
                player.place_block(&world);
                world.remesh();
            }
        }

        BeginDrawing();
        ClearBackground((Color){120, 185, 230, 255});
        vox_draw_scene(&world, &player, material);
        EndDrawing();

        frames++;
        if (proof && frames == 3) {
            TakeScreenshot("out/craft.png");
        }
    }

    unsigned int digest = world.digest() ^ player.digest();
    char hex[16];
    snprintf(hex, sizeof(hex), "%08x", digest);
    if (proof) {
        vox_write_hash("out/craft.hash", digest);
    }
    print("CRAFT_PROOF frames=", frames,
          " blocks=", world.blocks(),
          " faces=", world.faces(),
          " hits=", hits,
          " breaks=", player.breaks,
          " places=", player.places,
          " hash=", hex);
    CloseWindow();
    return frames >= (proof ? VOX_PROOF_FRAMES : 1) ? 0 : 1;
}
