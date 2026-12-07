/* Modern C+ raylib demo: a real first-person 3D maze shooter.
 * GPU rendering only (BeginMode3D / DrawCube / DrawMesh / DrawSphere).
 * No external assets: floor and ceiling textures are generated in code. */
#include "cplus/cplus.h"
#include "stdlib/safe/safe_c.h"
#include "../raylib/include/raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define VIEW_W 800
#define VIEW_H 600
#define CELL 4.0f
#define WALL_H 4.0f
#define EYE_H 1.6f
#define ENEMY_COUNT 6
#define PROOF_FRAMES 5
#define PNG_CAP (1024 * 1024)
#define PNG_PATH "out/doom3d.png"
#define CHECK_PATH "out/doom3d.checksum"
#define D2R 0.017453292519943295f
#define MAZE_ROWS 11

/* 1 = solid wall, 0 = walkable corridor. */
static const char *MAZE[] = {"11111111111", "10000000001", "10111101101", "10010001001",
                             "11110001011", "10000001001", "10111111001", "10100000001",
                             "10101111101", "10000000001", "11111111111"};

typedef struct Enemy {
    Vector3 pos;
    int hp;
    int alive;
    float phase;
    float cooldown;
    float hitFlash;
    Color color;
} Enemy;

static void initEnemies(Enemy *enemies);

static int wallAt(float x, float z) {
    int cx = (int)(x / CELL);
    int cz = (int)(z / CELL);
    if (cx < 0 || cz < 0 || cx >= 11 || cz >= MAZE_ROWS)
        return 1;
    return MAZE[cz][cx] == '1';
}

static int lineBlocked(float ax, float az, float bx, float bz) {
    float dx = bx - ax;
    float dz = bz - az;
    float distance = sqrtf(dx * dx + dz * dz);
    int steps = (int)(distance / 0.2f) + 1;
    for (int i = 1; i < steps; i++) {
        float t = (float)i / (float)steps;
        if (wallAt(ax + dx * t, az + dz * t))
            return 1;
    }
    return 0;
}

/* GPU resources owned by one C+ class with a deterministic drop(). */
class Assets {
    Mesh floorMesh;
    Mesh ceilMesh;
    Mesh wallMesh;
    Material floorMat;
    Material ceilMat;
    Material wallMat;
    int ready;

    Assets(void) {
        this->ready = 0;
        Image floorImg =
            GenImageChecked(128, 128, 16, 16, (Color){52, 58, 72, 255}, (Color){78, 86, 104, 255});
        Image ceilImg =
            GenImageChecked(128, 128, 16, 16, (Color){26, 30, 42, 255}, (Color){40, 46, 62, 255});
        Image wallImg =
            GenImageChecked(64, 64, 8, 8, (Color){74, 76, 88, 255}, (Color){112, 106, 98, 255});
        Texture2D floorTex = LoadTextureFromImage(floorImg);
        Texture2D ceilTex = LoadTextureFromImage(ceilImg);
        Texture2D wallTex = LoadTextureFromImage(wallImg);
        UnloadImage(floorImg);
        UnloadImage(ceilImg);
        UnloadImage(wallImg);
        this->floorMesh = GenMeshPlane(11 * CELL, 11 * CELL, 1, 1);
        this->ceilMesh = GenMeshPlane(11 * CELL, 11 * CELL, 1, 1);
        this->wallMesh = GenMeshCube(1.0f, 1.0f, 1.0f);
        this->floorMat = LoadMaterialDefault();
        this->ceilMat = LoadMaterialDefault();
        this->wallMat = LoadMaterialDefault();
        SetMaterialTexture(&this->floorMat, MATERIAL_MAP_DIFFUSE, floorTex);
        SetMaterialTexture(&this->ceilMat, MATERIAL_MAP_DIFFUSE, ceilTex);
        SetMaterialTexture(&this->wallMat, MATERIAL_MAP_DIFFUSE, wallTex);
        this->ready = 1;
    }

    /* Column-major identity + translation, raylib/OpenGL convention. */
    void draw(float cx, float cz) {
        Matrix onFloor = {1, 0, 0, cx, 0, 1, 0, 0, 0, 0, 1, cz, 0, 0, 0, 1};
        Matrix onCeil = {1, 0, 0, cx, 0, -1, 0, WALL_H, 0, 0, -1, cz, 0, 0, 0, 1};
        DrawMesh(this->floorMesh, this->floorMat, onFloor);
        DrawMesh(this->ceilMesh, this->ceilMat, onCeil);
    }

    void drawWall(float x, float z, int shade) {
        Matrix at = {CELL, 0, 0, x, 0, WALL_H, 0, WALL_H / 2, 0, 0, CELL, z, 0, 0, 0, 1};
        Color seam = shade ? (Color){15, 15, 18, 190} : (Color){25, 24, 28, 150};
        DrawMesh(this->wallMesh, this->wallMat, at);
        DrawCubeWires((Vector3){x, WALL_H / 2, z}, CELL, WALL_H, CELL, seam);
    }

    void drop(void) {
        if (!this->ready)
            return;
        UnloadMesh(this->floorMesh);
        UnloadMesh(this->ceilMesh);
        UnloadMesh(this->wallMesh);
        /* UnloadMaterial also releases the bound diffuse textures. */
        UnloadMaterial(this->floorMat);
        UnloadMaterial(this->ceilMat);
        UnloadMaterial(this->wallMat);
        this->ready = 0;
    }
};

class Game {
    Camera3D camera;
    Vector3 pos;
    float yaw;
    float pitch;
    int hp;
    int ammo;
    int kills;
    int frames;
    float flash;
    float hurt;
    int over;

    void sync(void) {
        float cp = cosf(this->pitch * D2R);
        this->camera.position = this->pos;
        this->camera.target = (Vector3){this->pos.x + sinf(this->yaw * D2R) * cp,
                                        this->pos.y + sinf(this->pitch * D2R),
                                        this->pos.z + cosf(this->yaw * D2R) * cp};
        this->camera.up = (Vector3){0, 1, 0};
    }

    void reset(Enemy *enemies) {
        this->pos = (Vector3){6.0f, EYE_H, 22.0f};
        this->yaw = 90.0f;
        this->pitch = -2.0f;
        this->hp = 100;
        this->ammo = 36;
        this->kills = 0;
        this->frames = 0;
        this->flash = 0.0f;
        this->hurt = 0.0f;
        this->over = 0;
        if (enemies != (Enemy *)0)
            initEnemies(enemies);
        this->sync();
    }

    Game(void) {
        this->camera.up = (Vector3){0, 1, 0};
        this->camera.fovy = 70.0f;
        this->camera.projection = CAMERA_PERSPECTIVE;
        this->pos = (Vector3){6.0f, EYE_H, 22.0f};
        this->yaw = 90.0f;
        this->pitch = -2.0f;
        this->hp = 100;
        this->ammo = 36;
        this->kills = 0;
        this->frames = 0;
        this->flash = 0.0f;
        this->hurt = 0.0f;
        this->over = 0;
        float cp = cosf(this->pitch * D2R);
        this->camera.position = this->pos;
        this->camera.target = (Vector3){this->pos.x + sinf(this->yaw * D2R) * cp,
                                        this->pos.y + sinf(this->pitch * D2R),
                                        this->pos.z + cosf(this->yaw * D2R) * cp};
    }

    void turn(float dyaw, float dpitch) {
        this->yaw += dyaw;
        this->pitch += dpitch;
        if (this->pitch > 80.0f)
            this->pitch = 80.0f;
        if (this->pitch < -80.0f)
            this->pitch = -80.0f;
        this->sync();
    }

    void walk(float forward, float strafe) {
        float cy = cosf(this->yaw * D2R);
        float sy = sinf(this->yaw * D2R);
        float dx = (sy * forward + cy * strafe) * 3.2f;
        float dz = (cy * forward - sy * strafe) * 3.2f;
        if (!wallAt(this->pos.x + dx, this->pos.z))
            this->pos.x += dx;
        if (!wallAt(this->pos.x, this->pos.z + dz))
            this->pos.z += dz;
        this->sync();
    }

    void shoot(Enemy *enemies) {
        if (this->ammo <= 0)
            return;
        this->ammo--;
        this->flash = 1.0f;
        Vector2 center = (Vector2){VIEW_W / 2, VIEW_H / 2};
        Ray ray = GetScreenToWorldRay(center, this->camera);
        float best = 40.0f;
        int hitIndex = -1;
        for (int i = 0; i < ENEMY_COUNT; i++) {
            if (!enemies[i].alive)
                continue;
            RayCollision rc = GetRayCollisionSphere(ray, enemies[i].pos, 0.85f);
            if (rc.hit && rc.distance < best) {
                best = rc.distance;
                hitIndex = i;
            }
        }
        if (hitIndex >= 0) {
            enemies[hitIndex].hp--;
            if (enemies[hitIndex].hp <= 0) {
                enemies[hitIndex].alive = 0;
                this->kills++;
            }
        }
    }

    void step(float dt, Enemy *enemies) {
        if (IsKeyDown(KEY_W))
            this->walk(1.0f, 0.0f);
        if (IsKeyDown(KEY_S))
            this->walk(-1.0f, 0.0f);
        if (IsKeyDown(KEY_A))
            this->walk(0.0f, -1.0f);
        if (IsKeyDown(KEY_D))
            this->walk(0.0f, 1.0f);
        if (IsKeyDown(KEY_LEFT))
            this->turn(-110.0f * dt, 0.0f);
        if (IsKeyDown(KEY_RIGHT))
            this->turn(110.0f * dt, 0.0f);
        if (IsKeyDown(KEY_UP))
            this->turn(0.0f, 70.0f * dt);
        if (IsKeyDown(KEY_DOWN))
            this->turn(0.0f, -70.0f * dt);
        if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
            Vector2 d = GetMouseDelta();
            this->turn(-d.x * 0.12f, -d.y * 0.12f);
        }
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || IsKeyPressed(KEY_F))
            this->shoot(enemies);
        this->sync();
        if (this->flash > 0.0f) {
            this->flash -= dt * 5.0f;
            if (this->flash < 0.0f)
                this->flash = 0.0f;
        }
        this->frames++;
    }

    /* Fixed, seed-free script: identical framebuffer on every run. */
    void proofStep(int f, Enemy *enemies) {
        this->pos = (Vector3){6.0f, EYE_H, 6.0f};
        if (f == 1) {
            Vector3 t = enemies[0].pos;
            float dx = t.x - this->pos.x;
            float dz = t.z - this->pos.z;
            this->yaw = atan2f(dx, dz) / D2R;
            this->pitch = atan2f(t.y - this->pos.y, sqrtf(dx * dx + dz * dz)) / D2R;
            this->sync();
            for (int shot = 0; shot < 3; shot++)
                this->shoot(enemies);
        }
        this->yaw = 90.0f;
        this->pitch = -1.0f;
        this->sync();
        if (this->flash > 0.0f)
            this->flash -= 0.25f;
        this->frames = f + 1;
    }

    void draw(Assets *assets, Enemy *enemies) {
        ClearBackground((Color){10, 12, 18, 255});
        BeginMode3D(this->camera);
        assets->draw(this->pos.x, this->pos.z);
        for (int cz = 0; cz < MAZE_ROWS; cz++) {
            for (int cx = 0; cx < 11; cx++) {
                if (MAZE[cz][cx] != '1')
                    continue;
                Vector3 at = (Vector3){cx * CELL + CELL / 2, WALL_H / 2, cz * CELL + CELL / 2};
                Color stone =
                    ((cx + cz) % 2) ? (Color){92, 98, 116, 255} : (Color){116, 104, 96, 255};
                DrawCube(at, CELL, WALL_H, CELL, stone);
                DrawCubeWires(at, CELL, WALL_H, CELL, (Color){28, 30, 40, 255});
            }
        }
        for (int i = 0; i < ENEMY_COUNT; i++) {
            if (!enemies[i].alive)
                continue;
            float bob = sinf((float)this->frames * 0.09f + enemies[i].phase) * 0.12f;
            Vector3 at = (Vector3){enemies[i].pos.x, enemies[i].pos.y + bob, enemies[i].pos.z};
            Color skin = enemies[i].hp >= 3   ? enemies[i].color
                         : enemies[i].hp == 2 ? (Color){230, 150, 60, 255}
                                              : (Color){220, 80, 60, 255};
            DrawSphere(at, 0.85f, skin);
            DrawSphereWires(at, 0.85f, 8, 12, (Color){30, 20, 24, 255});
            DrawCube((Vector3){at.x - 0.3f, at.y + 0.15f, at.z + 0.7f}, 0.18f, 0.18f, 0.12f,
                     (Color){255, 235, 90, 255});
            DrawCube((Vector3){at.x + 0.3f, at.y + 0.15f, at.z + 0.7f}, 0.18f, 0.18f, 0.12f,
                     (Color){255, 235, 90, 255});
        }
        EndMode3D();

        char line[96];
        snprintf(line, sizeof(line), "HP %d    AMMO %d    KILLS %d", this->hp, this->ammo,
                 this->kills);
        DrawText(line, 16, 14, 20, (Color){240, 238, 210, 255});
        DrawText("MAZE SHOOTER", 16, 42, 16, (Color){120, 200, 255, 255});
        DrawText("WASD move  ARROWS turn  RMB look  LMB/F fire", 16, VIEW_H - 28, 15,
                 (Color){170, 180, 195, 255});
        DrawLine(VIEW_W / 2 - 9, VIEW_H / 2, VIEW_W / 2 - 3, VIEW_H / 2,
                 (Color){245, 245, 225, 255});
        DrawLine(VIEW_W / 2 + 3, VIEW_H / 2, VIEW_W / 2 + 9, VIEW_H / 2,
                 (Color){245, 245, 225, 255});
        DrawLine(VIEW_W / 2, VIEW_H / 2 - 9, VIEW_W / 2, VIEW_H / 2 - 3,
                 (Color){245, 245, 225, 255});
        DrawLine(VIEW_W / 2, VIEW_H / 2 + 3, VIEW_W / 2, VIEW_H / 2 + 9,
                 (Color){245, 245, 225, 255});
        if (this->flash > 0.01f)
            DrawCircle(VIEW_W / 2, VIEW_H / 2 + 46, 16.0f * this->flash,
                       (Color){255, 215, 90, 200});
    }
};

static void initEnemies(Enemy *enemies) {
    static const float coords[ENEMY_COUNT * 2] = {22.0f, 6.0f,  34.0f, 6.0f,  22.0f, 22.0f,
                                                  34.0f, 22.0f, 22.0f, 30.0f, 34.0f, 38.0f};
    static const Color skins[4] = {(Color){190, 70, 90, 255}, (Color){110, 90, 190, 255},
                                   (Color){70, 150, 170, 255}, (Color){170, 120, 70, 255}};
    for (int i = 0; i < ENEMY_COUNT; i++) {
        enemies[i].pos = (Vector3){coords[i * 2], 1.0f, coords[i * 2 + 1]};
        enemies[i].hp = 3;
        enemies[i].alive = 1;
        enemies[i].phase = (float)i * 0.7f;
        enemies[i].color = skins[i % 4];
    }
}

int main(void) {
    /* Interactive play is the default. Only an explicit proof variable
     * switches to the deterministic five-frame gate capture. */
    const char *proofVar = getenv("DOOM3D_PROOF");
    if (proofVar == (char *)0)
        proofVar = getenv("RAYLIB_PROOF");
    const int proof = proofVar != (char *)0;
    InitWindow(VIEW_W, VIEW_H, "C+ first-person maze shooter");
    SetTargetFPS(60);

    Assets assets = Assets();
    Enemy *enemies = (Enemy *)calloc_s((size_t)ENEMY_COUNT, sizeof(Enemy));
    if (enemies == (Enemy *)0) {
        CloseWindow();
        return 1;
    }
    initEnemies(enemies);
    Game game = Game();

    int frames = 0;
    if (!proof) {
        print("DOOM3D_PLAY ready (WASD move, arrows/RMB look, F fire, Esc quit)");
        fflush(stdout);
    }
    /* Esc quits explicitly; raylib also reports a real window close here.
     * Proof mode never polls input, so its framebuffer stays deterministic. */
    while (!WindowShouldClose() && (proof || !IsKeyPressed(KEY_ESCAPE))) {
        if (proof) {
            if (frames >= PROOF_FRAMES)
                break;
            game.proofStep(frames, enemies);
        } else {
            game.step(GetFrameTime(), enemies);
        }
        BeginDrawing();
        game.draw(&assets, enemies);
        EndDrawing();
        frames++;
        if (proof && frames == 3)
            TakeScreenshot(PNG_PATH);
    }
    CloseWindow();

    if (proof) {
        unsigned char *png = (unsigned char *)malloc_s((size_t)PNG_CAP);
        if (png == (unsigned char *)0) {
            free_s(enemies);
            return 1;
        }
        FILE *fp = fopen(PNG_PATH, "rb");
        size_t bytes = 0;
        if (fp != (FILE *)0) {
            bytes = fread(png, 1, PNG_CAP, fp);
            fclose(fp);
        }
        if (bytes == 0) {
            print("DOOM3D_PROOF missing png");
            free_s(png);
            free_s(enemies);
            return 1;
        }
        unsigned int crc = ComputeCRC32(png, (int)bytes);
        char hex[16];
        snprintf(hex, sizeof(hex), "%08x", crc);
        FILE *cf = fopen(CHECK_PATH, "w");
        if (cf != (FILE *)0) {
            fprintf(cf, "%08x %d\n", crc, (int)bytes);
            fclose(cf);
        }
        char proofLine[128];
        snprintf(proofLine, sizeof(proofLine), "DOOM3D_PROOF crc32=%s bytes=%d kills=%d frames=%d",
                 hex, (int)bytes, game.kills, frames);
        print(proofLine);
        int ok = (bytes > 10000 && game.kills > 0) ? 0 : 1;
        free_s(png);
        free_s(enemies);
        return ok;
    }

    print("DOOM3D_INTERACTIVE frames=", frames, " hp=", game.hp, " ammo=", game.ammo,
          " kills=", game.kills);
    free_s(enemies);
    return 0;
}
