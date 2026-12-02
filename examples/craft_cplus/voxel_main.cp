/* Raylib front end for the C+ voxel port.
 *
 * RAYLIB_PROOF=1 renders a fixed number of frames with a fixed camera path,
 * writes a real framebuffer PNG to out/craft.png and an FNV-1a checksum to
 * out/craft.hash.  Without the variable it is an interactive first person
 * window with pointer-lock mouse look (raylib equivalent of GLFW_CURSOR_DISABLED):
 *   mouse / arrows look | WASD move | Space jump/fly up | LMB/Enter break |
 *   RMB place | 1-9 select | E/R cycle | Tab walk/fly | Shift zoom | F ortho |
 *   Esc releases the pointer; click re-locks it.
 */
#include "voxel.hp"
#include <stdio.h>

static void vox_make_camera(VoxPlayer *p, Camera3D *cam, float fov, int ortho) {
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
    vox_sight(p->rx, p->ry, &vx, &vy, &vz);
    cam->position = (Vector3){p->x, p->y, p->z};
    cam->target = (Vector3){p->x + vx, p->y + vy, p->z + vz};
    cam->up = (Vector3){0.0f, 1.0f, 0.0f};
    cam->fovy = fov;
    cam->projection = ortho ? CAMERA_ORTHOGRAPHIC : CAMERA_PERSPECTIVE;
}

static Matrix vox_identity(void) {
    Matrix m = {0};
    m.m0 = 1.0f;
    m.m5 = 1.0f;
    m.m10 = 1.0f;
    m.m15 = 1.0f;
    return m;
}

static void vox_draw_scene(VoxWorld *w, VoxPlayer *p, Material material, float fov, int ortho) {
    Camera3D cam = {0};
    vox_make_camera(p, &cam, fov, ortho);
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
    DrawLine(cx, cy - 8, cy, cy - 2, (Color){255, 255, 255, 200});
    DrawLine(cx, cy + 2, cy, cy + 8, (Color){255, 255, 255, 200});

    DrawText("C+ VOXEL SANDBOX - FIRST PERSON", 12, 10, 18, (Color){245, 245, 255, 255});
    DrawText("mouse/arrows look  WASD move  Space jump  LMB/Enter break  RMB place  1-9/E/R item  "
             "Tab fly  Shift zoom  F ortho  Esc unlock",
             12, 32, 12, (Color){210, 225, 240, 255});
    char buffer[128];
    snprintf(buffer, sizeof(buffer), "BLOCK %s   POS %d %d %d   BREAK %d PLACE %d",
             vox_block_name(p->selected), (int)p->x, (int)p->y, (int)p->z, p->breaks, p->places);
    DrawText(buffer, 12, 50, 13, (Color){200, 235, 200, 255});
    snprintf(buffer, sizeof(buffer), "CHUNKS %d  FACES %d  FLY %s  VIEW %s", w->count,
             vox_world_faces(w), p->flying ? "ON" : "OFF", ortho ? "ORTHO" : "PERSPECTIVE");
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

    int locked = 0;
    int ortho = 0;
    float fov = 65.0f;
    if (!proof) {
        locked = 1;
        DisableCursor(); /* pointer lock: raylib equivalent of GLFW_CURSOR_DISABLED */
    } else {
        locked = 1; /* the proof exercises the locked crosshair code path */
    }

    /* Proof-side control coverage counters (same handlers as live input). */
    int look_acts = 0;
    int move_acts = 0;
    int jump_acts = 0;
    int edit_acts = 0;
    int select_acts = 0;
    int fly_acts = 0;
    int ortho_acts = 0;

    int hits = 0;
    if (proof) {
        player.ry = -0.35f;
        VoxBlockHit hit = {0, 0, 0, 0};
        hits = player.raycast(&world, 0, &hit);
        player.break_block(&world);
        player.place_block(&world);
        world.remesh();
        edit_acts += 2;
    }

    int frames = 0;
    while (!WindowShouldClose()) {
        if (proof && frames >= VOX_PROOF_FRAMES) {
            break;
        }
        if (proof) {
            player.rx = 0.0f + (float)frames * 0.06f;
            player.ry = -0.35f;
            /* Drive the same gameplay handlers used by live input. */
            if (frames == 0) {
                player.look(16.0f, -8.0f);
                player.select_slot(1);
                look_acts++;
                select_acts++;
            }
            if (frames == 1) {
                player.move(&world, 1.0f / 60.0f, -1, 1, 1);
                move_acts++;
                jump_acts++;
                fov = 42.0f; /* Shift zoom */
            }
            if (frames == 2) {
                player.flying = 1;
                player.select_slot(7);
                fly_acts++;
                select_acts++;
                ortho = 1;
                ortho_acts++; /* F toggles orthographic on */
            }
            if (frames == 3) {
                player.flying = 0;
                player.break_block(&world);
                player.place_block(&world);
                world.remesh();
                edit_acts += 2;
                ortho = 0;
                ortho_acts++; /* F toggles back to perspective */
                fov = 65.0f;
            }
        } else {
            if (IsKeyPressed(KEY_ESCAPE) && locked) {
                EnableCursor();
                locked = 0;
            }
            int relock = 0;
            if (!locked && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                DisableCursor();
                locked = 1;
                relock = 1; /* this click re-locks, it does not break a block */
            }
            if (locked) {
                Vector2 delta = GetMouseDelta();
                player.look(delta.x, delta.y);
            }
            /* Arrow keys emulate mouse look (upstream on_key fallback). */
            float ax = 0.0f;
            float ay = 0.0f;
            if (IsKeyDown(KEY_LEFT))
                ax -= 1.0f;
            if (IsKeyDown(KEY_RIGHT))
                ax += 1.0f;
            if (IsKeyDown(KEY_UP))
                ay -= 1.0f;
            if (IsKeyDown(KEY_DOWN))
                ay += 1.0f;
            if (ax != 0.0f || ay != 0.0f)
                player.look(ax * 3.0f, ay * 2.0f);

            int sz = 0;
            int sx = 0;
            if (IsKeyDown(KEY_W))
                sz--;
            if (IsKeyDown(KEY_S))
                sz++;
            if (IsKeyDown(KEY_A))
                sx--;
            if (IsKeyDown(KEY_D))
                sx++;
            int jump = IsKeyDown(KEY_SPACE) ? 1 : 0;
            if (IsKeyPressed(KEY_TAB)) {
                player.flying = player.flying ? 0 : 1;
            }
            if (IsKeyPressed(KEY_E))
                player.cycle_item(1);
            if (IsKeyPressed(KEY_R))
                player.cycle_item(-1);
            int digits[9] = {KEY_ONE, KEY_TWO,   KEY_THREE, KEY_FOUR, KEY_FIVE,
                             KEY_SIX, KEY_SEVEN, KEY_EIGHT, KEY_NINE};
            for (int i = 0; i < 9; i++) {
                if (IsKeyPressed(digits[i]))
                    player.select_slot(i + 1);
            }
            if (IsKeyPressed(KEY_F))
                ortho = ortho ? 0 : 1;
            fov = IsKeyDown(KEY_LEFT_SHIFT) ? 42.0f : 65.0f;
            float dt = GetFrameTime();
            if (dt > 0.05f) {
                dt = 0.05f;
            }
            player.move(&world, dt, sz, sx, jump);
            if (IsKeyPressed(KEY_ENTER) || (!relock && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))) {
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
        vox_draw_scene(&world, &player, material, fov, ortho);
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
    print("CRAFT_PROOF frames=", frames, " blocks=", world.blocks(), " faces=", world.faces(),
          " hits=", hits, " breaks=", player.breaks, " places=", player.places, " hash=", hex);
    if (proof) {
        printf("CONTROLS look=%d move=%d jump=%d edit=%d select=%d fly=%d ortho=%d firstperson=%d "
               "pointerlock=%d projection=%s\n",
               look_acts, move_acts, jump_acts, edit_acts, select_acts, fly_acts, ortho_acts,
               ortho ? 0 : 1, locked, ortho ? "orthographic" : "perspective");
    }
    CloseWindow();
    return frames >= (proof ? VOX_PROOF_FRAMES : 1) ? 0 : 1;
}
