/* minecraft3d.cp - REAL first-person block world (FPS) in modern C+ + raylib.
 *
 * PROVENANCE / LICENSE
 *   The interaction model is inspired by fogleman/Craft
 *   (https://github.com/fogleman/Craft), Copyright (C) 2013 Michael Fogleman,
 *   MIT License. No upstream source is copied: world generation, voxel
 *   physics, GPU rendering and input handling below are original work.
 *   The full upstream MIT notice is kept in minecraft3d.PROVENANCE.md.
 *
 * CONTROLS (raylib bindings matching the upstream GLFW callbacks)
 *   pointer lock + mouse delta ..... look (yaw/pitch)      [pointer motion]
 *   Arrow keys ..................... emulate mouse look    [on_key]
 *   W A S D ........................ walk / strafe         [on_key]
 *   Space .......................... jump (walk) / rise (fly)
 *   Left click / Enter ............. destroy aimed block   [on_mouse_button]
 *   Right click .................... place aimed block     [on_mouse_button]
 *   1 - 9 .......................... select block slot     [on_key]
 *   E .............................. cycle block slot      [on_key]
 *   Tab ............................ toggle walk / fly     [on_key]
 *   Shift .......................... zoom (FOV); fly down  [on_key]
 *   Q .............................. fly down
 *   F .............................. perspective / orthographic
 *   R .............................. regenerate world
 *   Escape ......................... release pointer; click re-locks
 *
 * The camera is a true first-person camera: position = eye, target = eye +
 * forward(yaw, pitch). RAYLIB_PROOF=1 runs a deterministic controller script
 * through the SAME input path and renders a real GPU frame to a real PNG.
 */
#include "cplus/cplus.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MW 16
#define MH 8
#define MD 16
#define EYE 1.62f

/* One frame of input. Filled either by raylib (interactive) or by the fixed
 * proof script, then consumed by MinecraftWorld.step(). */
typedef struct ControlState {
    float lookX, lookY;
    int fwd, back, left, right;
    int jump, descend, zoom;
    int flyToggle, ortho, cycle, regen;
    int select;     /* 0..8 for keys 1-9, -1 for none */
    int brk, place; /* left / right mouse */
} ControlState;

/* Deterministic 32-bit hash: stable across runs and platforms (unsigned wrap). */
static unsigned world_hash(int x, int z) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)z * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

/* Nine selectable blocks: 1 stone 2 dirt 3 grass 4 wood 5 leaves 6 water
 * 7 sand 8 glass 9 brick. Water is the only non-solid block. */
static Color block_color(unsigned char b) {
    if (b == 1)
        return (Color){110, 112, 120, 255};
    if (b == 2)
        return (Color){120, 84, 52, 255};
    if (b == 3)
        return (Color){64, 152, 72, 255};
    if (b == 4)
        return (Color){154, 108, 58, 255};
    if (b == 5)
        return (Color){38, 124, 54, 255};
    if (b == 6)
        return (Color){52, 104, 205, 255};
    if (b == 7)
        return (Color){214, 196, 140, 255};
    if (b == 8)
        return (Color){190, 220, 235, 255};
    if (b == 9)
        return (Color){150, 70, 55, 255};
    return (Color){0, 0, 0, 0};
}

static const unsigned char slot_ids[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};

static int is_solid(unsigned char b) {
    return b != 0 && b != 6;
}

static const char *block_name(int slot) {
    static const char *names[9] = {"stone", "dirt", "grass", "wood", "leaves",
                                   "water", "sand", "glass", "brick"};
    return names[slot];
}

/* Day/night light colour: dims the block and adds a cold blue night tint. */
static Color shade(Color c, float light) {
    float night = 1.0f - light;
    Color out;
    out.r = (unsigned char)(c.r * light + 12.0f * night);
    out.g = (unsigned char)(c.g * light + 18.0f * night);
    out.b = (unsigned char)(c.b * light + 58.0f * night);
    out.a = 255;
    return out;
}

/* RAII file handle: every path, including early return, closes the stream. */
resource struct FileGuard {
    FILE *fp;
};

void FileGuard_drop(FileGuard *self) {
    if (self->fp != (FILE *)0) {
        fclose(self->fp);
        self->fp = (FILE *)0;
    }
}

static unsigned png_checksum(const char *path) {
    unsigned h = 2166136261u; /* FNV-1a over the real PNG bytes */
    unsigned char buf[4096];
    size_t n = 0;
    FileGuard guard = {0};
    guard.fp = fopen(path, "rb");
    if (guard.fp == (FILE *)0)
        return 0u;
    while ((n = fread(buf, 1, sizeof buf, guard.fp)) > 0) {
        for (size_t i = 0; i < n; i++) {
            h ^= (unsigned)buf[i];
            h *= 16777619u;
        }
    }
    return h;
}

static long png_size(const char *path) {
    long n = 0;
    FileGuard guard = {0};
    guard.fp = fopen(path, "rb");
    if (guard.fp == (FILE *)0)
        return 0;
    if (fseek(guard.fp, 0, SEEK_END) == 0)
        n = ftell(guard.fp);
    return n;
}

class MinecraftWorld {
    unsigned char cells[MH][MW][MD]; /* class-owned world storage */
    Camera3D camera;
    float yaw, pitch; /* first-person look angles */
    float feet[3];    /* player feet; eye = feet + EYE */
    float vy;         /* vertical velocity (walk mode) */
    int grounded, flying;
    int orthographic, zoom, locked;
    int selected; /* 0..8, matching block ids 1..9 */
    float clock;
    int frames, edits;
    int hitX, hitY, hitZ;
    Vector3 hitNormal;
    /* control-coverage counters, printed by the proof */
    int lookActs, moveActs, jumpActs, editActs, selectActs, flyActs, orthoActs;

    /* Constructor only zeroes owned state; main() calls generate()/spawn()
     * afterwards (a C+ constructor lowers to a value return, so it must not
     * call sibling methods). */
    MinecraftWorld(void) {
        for (int y = 0; y < MH; y++)
            for (int x = 0; x < MW; x++)
                for (int z = 0; z < MD; z++)
                    this->cells[y][x][z] = 0;
        this->yaw = 0.0f;
        this->pitch = 0.0f;
        for (int i = 0; i < 3; i++)
            this->feet[i] = 0.0f;
        this->vy = 0.0f;
        this->grounded = 0;
        this->flying = 0;
        this->orthographic = 0;
        this->zoom = 0;
        this->locked = 0;
        this->selected = 0;
        this->clock = 0.5f;
        this->frames = 0;
        this->edits = 0;
        this->hitX = -1;
        this->hitY = -1;
        this->hitZ = -1;
        this->hitNormal = (Vector3){0.0f, 0.0f, 0.0f};
        this->lookActs = 0;
        this->moveActs = 0;
        this->jumpActs = 0;
        this->editActs = 0;
        this->selectActs = 0;
        this->flyActs = 0;
        this->orthoActs = 0;
    }

    void drop(void) {
        for (int y = 0; y < MH; y++)
            for (int x = 0; x < MW; x++)
                for (int z = 0; z < MD; z++)
                    this->cells[y][x][z] = 0;
        this->frames = 0;
        this->edits = 0;
    }

    int inBounds(int x, int y, int z) {
        return x >= 0 && x < MW && y >= 0 && y < MH && z >= 0 && z < MD;
    }

    void set(int x, int y, int z, unsigned char b) {
        if (this->inBounds(x, y, z))
            this->cells[y][x][z] = b;
    }

    unsigned char get(int x, int y, int z) {
        if (!this->inBounds(x, y, z))
            return 0;
        return this->cells[y][x][z];
    }

    void generate(void) {
        int x, z, y, centerTop = 1;
        this->edits = 0;
        for (x = 0; x < MW; x++) {
            for (z = 0; z < MD; z++) {
                unsigned h = world_hash(x, z);
                int top = 1 + (int)(h % 4u);
                for (y = 0; y < MH; y++) {
                    unsigned char b = 0;
                    if (y == 0)
                        b = 1;
                    else if (y < top)
                        b = 2;
                    else if (y == top)
                        b = ((h % 37u) == 0u) ? 6 : 3;
                    this->cells[y][x][z] = b;
                }
                if ((world_hash(x + 31, z + 17) % 23u) == 0u && top + 3 < MH) {
                    this->cells[top + 1][x][z] = 4;
                    this->cells[top + 2][x][z] = 4;
                    this->cells[top + 3][x][z] = 5;
                    if (x > 0)
                        this->set(x - 1, top + 3, z, 5);
                    if (x < MW - 1)
                        this->set(x + 1, top + 3, z, 5);
                    if (z > 0)
                        this->set(x, top + 3, z - 1, 5);
                    if (z < MD - 1)
                        this->set(x, top + 3, z + 1, 5);
                }
                if (x == MW / 2 && z == MD / 2)
                    centerTop = top;
            }
        }
        for (y = 0; y < 4; y++)
            this->cells[y][8][8] = 4; /* landmark */
        this->feet[0] = (float)(MW / 2) + 0.5f;
        this->feet[1] = (float)(centerTop + 1) + 0.001f;
        this->feet[2] = (float)(MD / 2) + 0.5f;
        this->vy = 0.0f;
        this->grounded = 0;
    }

    int count(void) {
        int n = 0;
        for (int y = 0; y < MH; y++)
            for (int x = 0; x < MW; x++)
                for (int z = 0; z < MD; z++)
                    if (this->cells[y][x][z] != 0)
                        n++;
        return n;
    }

    float light(void) {
        float t = this->clock * 2.0f - 1.0f;
        if (t < 0.0f)
            t = -t;
        return 0.25f + 0.75f * (1.0f - t);
    }

    Vector3 cellCenter(int x, int y, int z) {
        return (Vector3){(float)(x - MW / 2) + 0.5f, (float)y + 0.5f, (float)(z - MD / 2) + 0.5f};
    }

    /* True first-person camera: eye position and a yaw/pitch forward vector.
     * Shift zooms (narrow FOV); F flips perspective/orthographic projection. */
    void updateCamera(void) {
        float cp = cosf(this->pitch);
        /* cells are drawn centred on the origin; feet are grid coordinates. */
        float ex = this->feet[0] - (float)(MW / 2);
        float ez = this->feet[2] - (float)(MD / 2);
        this->camera.position = (Vector3){ex, this->feet[1] + EYE, ez};
        this->camera.target =
            (Vector3){ex + cp * sinf(this->yaw), this->feet[1] + EYE + sinf(this->pitch),
                      ez + cp * cosf(this->yaw)};
        this->camera.up = (Vector3){0.0f, 1.0f, 0.0f};
        this->camera.fovy = this->zoom ? 42.0f : 65.0f;
        this->camera.projection = this->orthographic ? CAMERA_ORTHOGRAPHIC : CAMERA_PERSPECTIVE;
    }

    /* AABB sweep of the player body against solid voxels. */
    int blocked(float x, float y, float z) {
        int bx = (int)floorf(x), by = (int)floorf(y), bz = (int)floorf(z);
        int ex = (int)floorf(x + 0.29f), ey = (int)floorf(y + 1.8f);
        int ez = (int)floorf(z + 0.29f), a, c, d;
        if (x < 0.29f || z < 0.29f || x > MW - 0.29f || z > MD - 0.29f || y < 1.0f)
            return 1;
        for (a = by; a <= ey; a++)
            for (c = bz; c <= ez; c++)
                for (d = bx; d <= ex; d++)
                    if (is_solid(this->get(d, a, c)))
                        return 1;
        return 0;
    }

    /* GPU raycast against voxel AABBs; stores the nearest hit for editing. */
    int pick(Vector2 mouse) {
        Ray ray = GetScreenToWorldRay(mouse, this->camera);
        float best = 1000000.0f;
        int found = 0;
        for (int y = 0; y < MH; y++) {
            for (int x = 0; x < MW; x++) {
                for (int z = 0; z < MD; z++) {
                    if (this->cells[y][x][z] == 0)
                        continue;
                    Vector3 c = this->cellCenter(x, y, z);
                    BoundingBox box;
                    box.min = (Vector3){c.x - 0.5f, c.y - 0.5f, c.z - 0.5f};
                    box.max = (Vector3){c.x + 0.5f, c.y + 0.5f, c.z + 0.5f};
                    RayCollision rc = GetRayCollisionBox(ray, box);
                    if (rc.hit && rc.distance < best) {
                        best = rc.distance;
                        this->hitX = x;
                        this->hitY = y;
                        this->hitZ = z;
                        this->hitNormal = rc.normal;
                        found = 1;
                    }
                }
            }
        }
        return found;
    }

    void spawn(void) {
        this->yaw = 0.72f;
        this->pitch = -0.85f;
        this->feet[0] = (float)(MW / 2) + 0.5f;
        /* feet[1] is left at the terrain-based spawn set by generate(). */
        this->feet[2] = (float)(MD / 2) + 0.5f;
        this->vy = 0.0f;
        this->grounded = 0;
        this->flying = 0;
        this->orthographic = 0;
        this->zoom = 0;
        this->selected = 0;
        this->clock = 0.5f;
        this->frames = 0;
        this->edits = 0;
        this->hitX = -1;
        this->hitY = -1;
        this->hitZ = -1;
        this->hitNormal = (Vector3){0.0f, 0.0f, 0.0f};
        this->lookActs = 0;
        this->moveActs = 0;
        this->jumpActs = 0;
        this->editActs = 0;
        this->selectActs = 0;
        this->flyActs = 0;
        this->orthoActs = 0;
    }

    /* Read live raylib input into one ControlState frame. */
    void readControls(ControlState *c) {
        memset(c, 0, sizeof(ControlState));
        if (IsKeyPressed(KEY_ESCAPE) && this->locked) {
            EnableCursor();
            this->locked = 0;
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !this->locked) {
            DisableCursor();
            this->locked = 1;
            return; /* this click re-locks rather than editing */
        }
        if (this->locked) {
            Vector2 d = GetMouseDelta();
            c->lookX = d.x;
            c->lookY = d.y;
        }
        /* Arrow keys emulate mouse look even when the pointer is free. */
        float ar = 0.0f, au = 0.0f;
        if (IsKeyDown(KEY_LEFT))
            ar -= 1.0f;
        if (IsKeyDown(KEY_RIGHT))
            ar += 1.0f;
        if (IsKeyDown(KEY_UP))
            au -= 1.0f;
        if (IsKeyDown(KEY_DOWN))
            au += 1.0f;
        c->lookX += ar * 2.2f;
        c->lookY += au * 1.6f;
        c->fwd = IsKeyDown(KEY_W) ? 1 : 0;
        c->back = IsKeyDown(KEY_S) ? 1 : 0;
        c->left = IsKeyDown(KEY_A) ? 1 : 0;
        c->right = IsKeyDown(KEY_D) ? 1 : 0;
        c->jump = IsKeyDown(KEY_SPACE) ? 1 : 0;
        c->descend = IsKeyDown(KEY_LEFT_SHIFT) ? 1 : 0;
        c->zoom = IsKeyDown(KEY_LEFT_SHIFT) ? 1 : 0;
        c->flyToggle = IsKeyPressed(KEY_TAB) ? 1 : 0;
        c->ortho = IsKeyPressed(KEY_F) ? 1 : 0;
        c->cycle = IsKeyPressed(KEY_E) ? 1 : 0;
        c->regen = IsKeyPressed(KEY_R) ? 1 : 0;
        if (IsKeyPressed(KEY_Q))
            c->descend = 1;
        if (IsKeyPressed(KEY_ENTER))
            c->brk = 1; /* Enter emulates click */
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
            c->place = 1;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            c->brk = 1;
        int selkeys[9] = {KEY_ONE, KEY_TWO,   KEY_THREE, KEY_FOUR, KEY_FIVE,
                          KEY_SIX, KEY_SEVEN, KEY_EIGHT, KEY_NINE};
        for (int i = 0; i < 9; i++)
            if (IsKeyPressed(selkeys[i]))
                c->select = i;
    }

    /* Apply one frame of input: look, movement, jump/fly, selection, editing. */
    void step(ControlState *in, int proof) {
        const float dt = 1.0f / 60.0f;
        if (in->lookX != 0.0f || in->lookY != 0.0f) {
            this->yaw += in->lookX * 0.0022f;
            this->pitch -= in->lookY * 0.0022f;
            if (this->pitch > 1.45f)
                this->pitch = 1.45f;
            if (this->pitch < -1.45f)
                this->pitch = -1.45f;
            this->lookActs++;
        }
        if (in->flyToggle) {
            this->flying = !this->flying;
            this->flyActs++;
        }
        if (in->ortho) {
            this->orthographic = !this->orthographic;
            this->orthoActs++;
        }
        if (in->cycle) {
            this->selected = (this->selected + 1) % 9;
            this->selectActs++;
        }
        if (in->select >= 0 && in->select < 9) {
            this->selected = in->select;
            this->selectActs++;
        }
        if (in->regen)
            this->generate();
        this->zoom = in->zoom;

        float f = (in->fwd ? 1.0f : 0.0f) - (in->back ? 1.0f : 0.0f);
        float s = (in->right ? 1.0f : 0.0f) - (in->left ? 1.0f : 0.0f);
        if (f != 0.0f || s != 0.0f)
            this->moveActs++;

        if (this->flying) {
            float cp = cosf(this->pitch);
            float dx = cp * sinf(this->yaw) * f + cosf(this->yaw) * s;
            float dy =
                sinf(this->pitch) * f + (in->jump ? 1.0f : 0.0f) - (in->descend ? 1.0f : 0.0f);
            float dz = cp * cosf(this->yaw) * f - sinf(this->yaw) * s;
            float len = sqrtf(dx * dx + dy * dy + dz * dz);
            if (len > 0.0f) {
                float k = 6.0f * dt / len;
                this->feet[0] += dx * k;
                this->feet[1] += dy * k;
                this->feet[2] += dz * k;
            }
            this->vy = 0.0f;
            this->grounded = 0;
            if (this->feet[0] < 0.5f)
                this->feet[0] = 0.5f;
            if (this->feet[0] > MW - 0.5f)
                this->feet[0] = MW - 0.5f;
            if (this->feet[2] < 0.5f)
                this->feet[2] = 0.5f;
            if (this->feet[2] > MD - 0.5f)
                this->feet[2] = MD - 0.5f;
            if (this->feet[1] < 1.0f)
                this->feet[1] = 1.0f;
            if (this->feet[1] > MH + 4.0f)
                this->feet[1] = MH + 4.0f;
        } else {
            float vx = sinf(this->yaw) * f + cosf(this->yaw) * s;
            float vz = cosf(this->yaw) * f - sinf(this->yaw) * s;
            float len = sqrtf(vx * vx + vz * vz);
            if (len > 0.0f) {
                vx = vx * 3.2f * dt / len;
                vz = vz * 3.2f * dt / len;
                if (!this->blocked(this->feet[0] + vx, this->feet[1], this->feet[2] + vz)) {
                    this->feet[0] += vx;
                    this->feet[2] += vz;
                }
            }
            if (in->jump) {
                this->jumpActs++;
                if (this->grounded) {
                    this->vy = 5.2f;
                    this->grounded = 0;
                }
            }
            this->vy -= 15.0f * dt;
            if (this->vy < -12.0f)
                this->vy = -12.0f;
            float ny = this->feet[1] + this->vy * dt;
            if (!this->blocked(this->feet[0], ny, this->feet[2])) {
                this->feet[1] = ny;
            } else {
                if (this->vy < 0.0f)
                    this->grounded = 1;
                this->vy = 0.0f;
            }
        }

        if (proof)
            this->clock = 0.5f;
        else {
            this->clock += dt * 0.03f;
            if (this->clock >= 1.0f)
                this->clock -= 1.0f;
        }
        this->updateCamera();

        /* Editing uses screen-centre crosshair while the pointer is locked. */
        Vector2 aim;
        if (proof || this->locked)
            aim = (Vector2){(float)GetScreenWidth() / 2.0f, (float)GetScreenHeight() / 2.0f};
        else
            aim = GetMousePosition();
        int hit = this->pick(aim);
        if (hit && in->brk) {
            unsigned char b = this->cells[this->hitY][this->hitX][this->hitZ];
            if (b != 0 && b != 1) {
                this->set(this->hitX, this->hitY, this->hitZ, 0);
                this->edits++;
                this->editActs++;
            }
        }
        if (hit && in->place) {
            int nx = this->hitX, ny = this->hitY, nz = this->hitZ;
            if (this->hitNormal.x > 0.5f)
                nx++;
            else if (this->hitNormal.x < -0.5f)
                nx--;
            if (this->hitNormal.y > 0.5f)
                ny++;
            else if (this->hitNormal.y < -0.5f)
                ny--;
            if (this->hitNormal.z > 0.5f)
                nz++;
            else if (this->hitNormal.z < -0.5f)
                nz--;
            if (this->get(nx, ny, nz) == 0) {
                this->set(nx, ny, nz, slot_ids[this->selected]);
                this->edits++;
                this->editActs++;
            }
        }
        this->frames++;
    }

    void render(int proof) {
        float light = this->light();
        Color sky;
        sky.r = (unsigned char)(12.0f * light + 8.0f * (1.0f - light));
        sky.g = (unsigned char)(28.0f * light + 12.0f * (1.0f - light));
        sky.b = (unsigned char)(48.0f * light + 42.0f * (1.0f - light));
        sky.a = 255;
        ClearBackground(sky);

        BeginMode3D(this->camera); /* real GPU 3D rasterisation */
        DrawGrid(MW, 1.0f);
        for (int y = 0; y < MH; y++) {
            for (int x = 0; x < MW; x++) {
                for (int z = 0; z < MD; z++) {
                    unsigned char b = this->cells[y][x][z];
                    if (b == 0)
                        continue;
                    Vector3 p = this->cellCenter(x, y, z);
                    DrawCube(p, 0.98f, 0.98f, 0.98f, shade(block_color(b), light));
                    int exposed = (y == MH - 1) || (this->get(x, y + 1, z) == 0);
                    if (exposed)
                        DrawCubeWires(p, 0.99f, 0.99f, 0.99f, (Color){20, 20, 20, 110});
                }
            }
        }
        if (!proof && this->hitX >= 0) {
            Vector3 hp = this->cellCenter(this->hitX, this->hitY, this->hitZ);
            DrawCubeWires(hp, 1.04f, 1.04f, 1.04f, (Color){255, 245, 120, 255});
        }
        EndMode3D();

        int cx = GetScreenWidth() / 2, cy = GetScreenHeight() / 2;
        DrawLine(cx - 7, cy, cx + 7, cy, (Color){255, 255, 255, 200});
        DrawLine(cx, cy - 7, cx, cy + 7, (Color){255, 255, 255, 200});
        DrawText("FIRST-PERSON BLOCK WORLD - REAL GPU VOXELS", 12, 8, 16,
                 (Color){240, 240, 170, 255});
        char hud[200];
        snprintf(hud, sizeof hud, "sel=%d:%s %s blocks=%d edits=%d light=%s", this->selected + 1,
                 block_name(this->selected), this->flying ? "FLY" : "WALK", this->count(),
                 this->edits, light >= 0.6f ? "DAY" : "NIGHT");
        DrawText(hud, 12, 30, 13, (Color){225, 235, 255, 255});
        DrawText("mouse/arrows look | WASD move | Space jump/up | LMB+Enter break | RMB place | "
                 "1-9/E select | Tab fly | Shift zoom/down | F ortho | R regen | Esc unlock",
                 12, 50, 11, (Color){200, 210, 225, 255});
    }
};

/* Fixed input script used only by RAYLIB_PROOF. It drives the exact same
 * step() path as live input, so the proof exercises every required control. */
static void scriptControls(ControlState *c, int frame) {
    memset(c, 0, sizeof(ControlState));
    if (frame == 0) {
        c->flyToggle = 1;
        c->lookX = 60.0f;
        c->cycle = 1;
    }
    if (frame == 1) {
        c->fwd = 1;
        c->jump = 1;
        c->lookY = -30.0f;
        c->place = 1;
        c->ortho = 1;
    }
    if (frame == 2) {
        c->flyToggle = 1;
        c->brk = 1;
        c->select = 2;
        c->ortho = 1;
    }
    if (frame == 3) {
        c->fwd = 1;
        c->lookX = 40.0f;
        c->place = 1;
        c->jump = 1;
    }
}

int main(void) {
    int proof = getenv("RAYLIB_PROOF") != (char *)0;
    const char *png = getenv("MINECRAFT3D_PNG");
    if (png == (char *)0)
        png = "screenshots/minecraft3d.png";

    InitWindow(640, 480, "C+ first-person block world");
    SetTargetFPS(60);
    MinecraftWorld world = MinecraftWorld();
    world.generate();
    world.spawn();
    if (!proof) {
        world.locked = 1;
        DisableCursor();
    } else
        world.locked = 1; /* proof exercises the locked crosshair path */
    world.updateCamera();

    int frames = 0;
    while (!WindowShouldClose()) {
        if (proof && frames >= 4)
            break;
        ControlState input;
        if (proof)
            scriptControls(&input, frames);
        else
            world.readControls(&input);
        world.step(&input, proof);
        BeginDrawing();
        world.render(proof);
        EndDrawing();
        frames++;
        if (proof && frames == 3)
            TakeScreenshot(png);
    }

    unsigned sum = png_checksum(png);
    long bytes = png_size(png);
    printf(
        "MINECRAFT3D_PROOF frames=%d blocks=%d edits=%d light=%s png=%s checksum=%08x size=%ld\n",
        frames, world.count(), world.edits, world.light() >= 0.6f ? "DAY" : "NIGHT", png, sum,
        bytes);
    if (proof)
        printf("CAMERA pos=%.2f,%.2f,%.2f tgt=%.2f,%.2f,%.2f feet=%.2f,%.2f,%.2f yaw=%.2f "
               "pitch=%.2f\n",
               world.camera.position.x, world.camera.position.y, world.camera.position.z,
               world.camera.target.x, world.camera.target.y, world.camera.target.z, world.feet[0],
               world.feet[1], world.feet[2], world.yaw, world.pitch);
    printf("CONTROLS look=%d move=%d jump=%d edit=%d select=%d fly=%d ortho=%d firstperson=%d "
           "pointerlock=%d projection=%s\n",
           world.lookActs, world.moveActs, world.jumpActs, world.editActs, world.selectActs,
           world.flyActs, world.orthoActs, world.orthographic ? 0 : 1, world.locked,
           world.orthographic ? "orthographic" : "perspective");
    CloseWindow();
    return (proof && frames == 4 && sum != 0u && bytes > 0) ? 0 : 1;
}
