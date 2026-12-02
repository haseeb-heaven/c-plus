/* A real-time first-person raycaster in modern C+.
 *
 * The wall caster, sprite pipeline, actors and campaign data are a safe C+
 * rewrite of the MIT-licensed upstream project credited in README.md.
 * Rendering targets a genuine RGBA framebuffer which raylib uploads to the
 * GPU; the HUD and tile-map minimap use raylib's 2D API. */
#include "cplus/cplus.h"
#include "stdlib/error.hp"
#include "stdlib/datastack.hp"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "level_data.hp"
#include "sprite_data.hp"

__thread stdlib_datastack stdlib_tls_datastack;

#define VIEW_W 640
#define VIEW_H 480
#define FB_W 320
#define FB_H 200
#define FB_SCALE 2.0f
#define HUD_TOP 400
#define PROOF_FRAMES 6
#define PNG_CAP (1024 * 1024)
#define MAX_ACTORS 16
#define MAX_DEPTH 12.0f
#define ROT_SPEED 0.05f
#define MOV_SPEED 0.10f
#define ENEMY_SPEED 0.04f
#define FIRE_SPEED 0.20f
#define MELEE_DIST 0.45f
#define ENEMY_VIEW 4.5f
#define ITEM_DIST 0.30f
#define FBALL_DIST 0.15f
#define GUN_TARGET 18
#define GUN_SHOT 26

/* Tile nibbles (same meanings as the upstream campaign). */
#define T_FLOOR 0
#define T_PLAYER 1
#define T_ENEMY 2
#define T_EXIT 7
#define T_MEDKIT 8
#define T_AMMO 9
#define T_DOOR3 10
#define T_DOOR2 11
#define T_COLL 12
#define T_DOOR 13
#define T_WALL 15

static const Color kHudInk = {240, 236, 210, 255};
static const Color kHudBlue = {120, 200, 255, 255};
static const Color kHudDim = {160, 172, 188, 255};
static const Color kCross = {245, 245, 225, 255};
static const Color kMapFloor = {38, 42, 52, 255};
static const Color kMapWall = {104, 96, 88, 255};
static const Color kMapFoe = {200, 72, 66, 255};
static const Color kMapMed = {230, 230, 220, 255};
static const Color kMapAmmo = {240, 200, 72, 255};
static const Color kMapOther = {70, 130, 160, 255};
static const Color kMapYou = {80, 240, 160, 255};
static const Color kMapLabel = {180, 190, 205, 255};
static const Color kHitFlash = {200, 60, 50, 40};
static const Color kImpSkin = {210, 86, 78, 255};
static const Color kFireBall = {255, 168, 64, 255};
static const Color kMedKit = {236, 232, 220, 255};
static const Color kAmmoBox = {244, 208, 80, 255};
static const Color kGunSteel = {222, 222, 210, 255};
static const Color kMuzzle = {255, 222, 110, 255};

static Color tint(Color c, float f) {
    if (f < 0.08f)
        f = 0.08f;
    if (f > 1.0f)
        f = 1.0f;
    return (Color){(unsigned char)((float)c.r * f), (unsigned char)((float)c.g * f),
                   (unsigned char)((float)c.b * f), 255};
}

static const unsigned char kBitMasks[8] = {128, 64, 32, 16, 8, 4, 2, 1};
#define ART_BIT(bits, index) (((bits)[(index) >> 3] & kBitMasks[(index) & 7]) != 0)

/* RAII owner of the real framebuffer and its GPU texture. */
class Framebuffer {
    int w;
    int h;
    unsigned char *px;
    Image img;
    Texture2D tex;

    Framebuffer(unsigned char *pixels, int width, int height) {
        this->w = width;
        this->h = height;
        this->px = pixels;
        this->img.data = (void *)this->px;
        this->img.width = width;
        this->img.height = height;
        this->img.mipmaps = 1;
        this->img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        this->tex = LoadTextureFromImage(this->img);
        SetTextureFilter(this->tex, TEXTURE_FILTER_POINT);
    }

    void plot(int x, int y, Color c) {
        if (x < 0 || x >= this->w || y < 0 || y >= this->h)
            return;
        size_t i = ((size_t)y * (size_t)this->w + (size_t)x) * 4u;
        this->px[i] = c.r;
        this->px[i + 1u] = c.g;
        this->px[i + 2u] = c.b;
        this->px[i + 3u] = 255;
    }

    void clearScene(void) {
        int x, y;
        for (y = 0; y < this->h; y++) {
            Color c = y < this->h / 2 ? (Color){20, 22, 34, 255} : (Color){44, 40, 36, 255};
            for (x = 0; x < this->w; x++)
                this->plot(x, y, c);
        }
    }

    void upload(void) {
        UpdateTexture(this->tex, this->img.data);
    }

    void present(int x, int y) {
        Vector2 p = {(float)x, (float)y};
        DrawTextureEx(this->tex, p, 0.0f, FB_SCALE, WHITE);
    }

    void drop(void) {
        if (this->tex.id != 0u)
            UnloadTexture(this->tex);
    }
};

struct Actor {
    int kind; /* 1 enemy, 2 fireball, 3 medkit, 4 ammo */
    float x;
    float y;
    float dist;
    float depth;
    int state; /* 0 stand 1 alert 2 firing 3 hit 4 melee 5 dead 6 hidden */
    int health;
    int timer;
    int frame;
    int drop;
    unsigned int uid;
};

/* The whole simulation owns its tables inline. Owned byte buffers are
 * created as managed locals in main and loaned in as plain pointers;
 * drop() releases GPU-related state. */
class Game {
    unsigned char tiles[TILE_BYTES];
    unsigned char impBits[640];
    unsigned char impMask[640];
    unsigned char ballBits[32];
    unsigned char ballMask[32];
    unsigned char itemBits[64];
    unsigned char itemMask[64];
    unsigned char gunBits[224];
    unsigned char gunMask[224];
    unsigned char flashBits[60];
    struct Actor actors[MAX_ACTORS];
    float zbuf[FB_W];
    int nactors;
    float px;
    float py;
    float dx;
    float dy;
    float planeX;
    float planeY;
    float velocity;
    float jog;
    float viewH;
    int jumpState;
    int jumpH;
    int hp;
    int ammo;
    int kills;
    int shots;
    int gunPos;
    int gunFired;
    int gunReload;
    int reloadState;
    int reloadAnim;
    int hudText;
    int flash;
    int secret;
    unsigned int rng;

    unsigned int next(void) {
        this->rng = this->rng * 1664525u + 1013904223u;
        return this->rng >> 8;
    }

    int cellAt(int x, int y) {
        unsigned char b;
        if (x < 0 || x >= TILE_COLS || y < 0 || y >= TILE_ROWS)
            return T_WALL;
        b = this->tiles[((TILE_ROWS - 1 - y) * TILE_COLS + x) / 2];
        b = (x & 1) ? b : (unsigned char)(b >> 4);
        return (int)(b & 0x0fu);
    }

    int solid(int x, int y) {
        int c = this->cellAt(x, y);
        return c == T_WALL || c == T_DOOR || c == T_DOOR2 || c == T_DOOR3 || c == T_COLL;
    }

    void spawn(int kind, float x, float y) {
        struct Actor *a;
        if (this->nactors >= MAX_ACTORS)
            return;
        a = &this->actors[this->nactors];
        a->kind = kind;
        a->x = x;
        a->y = y;
        a->dist = 0.0f;
        a->depth = 0.0f;
        a->state = 0;
        a->health = 100;
        a->timer = 0;
        a->frame = 0;
        a->drop = 1;
        a->uid = (unsigned int)(kind * 1000 + (int)x * 64 + (int)y);
        this->nactors++;
    }

    void remove(int i) {
        int j;
        for (j = i; j + 1 < this->nactors; j++)
            this->actors[j] = this->actors[j + 1];
        this->nactors--;
    }

    float distanceTo(float x, float y) {
        float ax = x - this->px;
        float ay = y - this->py;
        return sqrtf(ax * ax + ay * ay);
    }

    void translate(float x, float y, float *tx, float *ty) {
        float sx = x - this->px;
        float sy = y - this->py;
        float det = this->planeX * this->dy - this->dx * this->planeY;
        float inv = det == 0.0f ? 0.0f : 1.0f / det;
        *tx = inv * (this->dy * sx - this->dx * sy);
        *ty = inv * (-this->planeY * sx + this->planeX * sy);
    }

    void rotate(float a) {
        float c = cosf(a);
        float s = sinf(a);
        float odx = this->dx;
        float opx = this->planeX;
        this->dx = odx * c - this->dy * s;
        this->dy = odx * s + this->dy * c;
        this->planeX = opx * c - this->planeY * s;
        this->planeY = opx * s + this->planeY * c;
    }

    int move(float *x, float *y, float rx, float ry) {
        int hit = 0;
        int cell = this->cellAt((int)(*x + rx), (int)(*y));
        if (cell == T_DOOR || cell == T_DOOR2 || cell == T_DOOR3) {
            if (!this->secret) {
                this->secret = 1;
                this->hudText = 4;
            }
        }
        if (!this->solid((int)(*x + rx), (int)(*y)))
            *x += rx;
        else
            hit = 1;
        if (!this->solid((int)(*x), (int)(*y + ry)))
            *y += ry;
        else
            hit = 1;
        return hit;
    }

    void shoot(void) {
        int i;
        if (this->gunFired || this->gunPos != GUN_TARGET)
            return;
        this->gunPos = GUN_SHOT;
        this->gunFired = 1;
        if (this->ammo > 0) {
            this->ammo--;
            this->shots++;
            for (i = 0; i < this->nactors; i++) {
                struct Actor *a = &this->actors[i];
                float tx;
                float ty;
                if ((*a).kind != 1 || (*a).state == 5 || (*a).state == 6)
                    continue;
                this->translate((*a).x, (*a).y, &tx, &ty);
                if (fabsf(tx) < 20.0f && ty > 0.0f) {
                    int dmg = 80 - (int)((*a).dist * 4.0f + fabsf(tx));
                    if (dmg < 10)
                        dmg = 10;
                    if (dmg > 80)
                        dmg = 80;
                    (*a).health -= dmg;
                    if ((*a).health < 0)
                        (*a).health = 0;
                    (*a).state = 3;
                    (*a).timer = 2;
                }
            }
        }
        this->hudText = 0;
    }

    void cycleGun(int firing) {
        if (this->gunPos > GUN_TARGET)
            this->gunPos -= 2;
        else if (this->gunPos < GUN_TARGET)
            this->gunPos += 2;
        else if (firing && !this->gunFired)
            this->shoot();
        else if (!firing && this->gunFired) {
            this->gunFired = 0;
            this->gunReload = 1;
        }
        if (this->gunReload) {
            this->reloadState++;
            if (this->reloadState == 1)
                this->reloadAnim = 1;
            else if (this->reloadState == 3)
                this->reloadAnim = 2;
            else if (this->reloadState == 5)
                this->reloadAnim = 1;
            else if (this->reloadState >= 7) {
                this->reloadState = 0;
                this->reloadAnim = 0;
                this->gunReload = 0;
            }
        }
    }

    void updateActors(void) {
        int i = 0;
        while (i < this->nactors) {
            struct Actor *a = &this->actors[i];
            (*a).dist = this->distanceTo((*a).x, (*a).y);
            if ((*a).timer > 0)
                (*a).timer--;
            if ((*a).state == 6) {
                i++;
                continue;
            }

            if (a->kind == 1) {
                if (a->health == 0) {
                    if (a->state != 5) {
                        a->state = 5;
                        a->timer = 6;
                    }
                    if (a->drop) {
                        int roll = (int)(this->next() % 4u);
                        if (roll == 1 || roll == 2)
                            this->spawn(4, a->x, a->y);
                        else if (roll == 3)
                            this->spawn(3, a->x, a->y);
                        a->drop = 0;
                        this->kills++;
                    }
                } else if (a->state == 3 || a->state == 2) {
                    if (a->timer == 0) {
                        a->state = 1;
                        a->timer = 40;
                    }
                } else if (a->dist > MELEE_DIST && a->dist < ENEMY_VIEW) {
                    if (a->state != 1) {
                        a->state = 1;
                        a->timer = 20;
                    } else if (a->timer == 0) {
                        float ang = atan2f(this->py - a->y, this->px - a->x);
                        this->spawn(2, a->x, a->y);
                        if (this->nactors > 0) {
                            struct Actor *f = &this->actors[this->nactors - 1];
                            f->health = (int)(ang / 3.14159265f * 45.0f + 45.0f);
                        }
                        a->state = 2;
                        a->timer = 6;
                    } else {
                        float sx = (this->px > a->x ? 1.0f : -1.0f) * ENEMY_SPEED;
                        float sy = (this->py > a->y ? 1.0f : -1.0f) * ENEMY_SPEED;
                        this->move(&a->x, &a->y, sx, sy);
                    }
                } else if (a->dist <= MELEE_DIST) {
                    if (a->state != 4) {
                        a->state = 4;
                        a->timer = 10;
                    } else if (a->timer == 0) {
                        this->hp -= 30;
                        if (this->hp < 0)
                            this->hp = 0;
                        this->flash = 1;
                        a->timer = 14;
                    }
                } else
                    a->state = 0;
            } else if (a->kind == 2) {
                if (a->dist < FBALL_DIST) {
                    this->hp -= 40;
                    if (this->hp < 0)
                        this->hp = 0;
                    this->flash = 1;
                    this->remove(i);
                    continue;
                } else {
                    float ang = (float)a->health / 45.0f * 3.14159265f;
                    float rx = cosf(ang) * FIRE_SPEED;
                    float ry = sinf(ang) * FIRE_SPEED;
                    if (this->move(&a->x, &a->y, rx, ry)) {
                        this->remove(i);
                        continue;
                    }
                }
            } else if (a->kind == 3 || a->kind == 4) {
                if (a->dist < ITEM_DIST) {
                    if (a->kind == 3 && this->hp < 100) {
                        this->hp += 80;
                        if (this->hp > 100)
                            this->hp = 100;
                        this->hudText = 2;
                        this->flash = 1;
                        a->state = 6;
                    } else if (a->kind == 4 && this->ammo < 255) {
                        this->ammo += 10;
                        if (this->ammo > 255)
                            this->ammo = 255;
                        this->hudText = 1;
                        a->state = 6;
                    }
                }
            }
            i++;
        }
    }

    /* Far-to-near sprite order, using one datastack scratch scope. */
    void castWalls(Framebuffer *fb) {
        int x;
        fb->clearScene();
        for (x = 0; x < FB_W; x++)
            this->zbuf[x] = MAX_DEPTH;
        for (x = 0; x < FB_W; x++) {
            float camX = 2.0f * (float)x / (float)FB_W - 1.0f;
            float rx = this->dx + this->planeX * camX;
            float ry = this->dy + this->planeY * camX;
            int mx = (int)this->px;
            int my = (int)this->py;
            float ddx = fabsf(rx) < 1.0e-6f ? 1.0e8f : fabsf(1.0f / rx);
            float ddy = fabsf(ry) < 1.0e-6f ? 1.0e8f : fabsf(1.0f / ry);
            int sx;
            int sy;
            float sideX;
            float sideY;
            int depth = 0;
            int hit = 0;
            int side = 0;
            int coll = 0;
            float perp;
            int lineH;
            int centre;
            int y;

            if (rx < 0.0f) {
                sx = -1;
                sideX = (this->px - (float)mx) * ddx;
            } else {
                sx = 1;
                sideX = ((float)mx + 1.0f - this->px) * ddx;
            }
            if (ry < 0.0f) {
                sy = -1;
                sideY = (this->py - (float)my) * ddy;
            } else {
                sy = 1;
                sideY = ((float)my + 1.0f - this->py) * ddy;
            }
            while (!hit && depth < (int)MAX_DEPTH) {
                int cell;
                if (sideX < sideY) {
                    sideX += ddx;
                    mx += sx;
                    side = 0;
                } else {
                    sideY += ddy;
                    my += sy;
                    side = 1;
                }
                cell = this->cellAt(mx, my);
                if (cell == T_WALL || cell == T_DOOR || cell == T_DOOR2 || cell == T_DOOR3 ||
                    cell == T_COLL) {
                    hit = 1;
                    if (cell == T_COLL)
                        coll = 1;
                }
                depth++;
            }
            if (!hit)
                continue;
            perp = side == 0 ? ((float)mx - this->px + (1.0f - (float)sx) * 0.5f) / rx
                             : ((float)my - this->py + (1.0f - (float)sy) * 0.5f) / ry;
            if (perp < 0.05f)
                perp = 0.05f;
            if (perp > MAX_DEPTH)
                perp = MAX_DEPTH;
            this->zbuf[x] = perp;
            lineH = (int)((float)FB_H / perp);
            centre = FB_H / 2 + (int)(this->viewH / perp);
            {
                Color base = coll   ? (Color){172, 82, 74, 255}
                             : side ? (Color){126, 112, 104, 255}
                                    : (Color){162, 148, 128, 255};
                float shade = 1.0f - perp / MAX_DEPTH;
                Color c = tint(base, shade);
                for (y = centre - lineH / 2; y <= centre + lineH / 2; y++)
                    fb->plot(x, y, c);
            }
        }
    }

    int artPixel(int sheet, int idx) {
        if (sheet == 0)
            return ART_BIT(this->impBits, idx);
        if (sheet == 1)
            return ART_BIT(this->ballBits, idx);
        if (sheet == 2)
            return ART_BIT(this->itemBits, idx);
        if (sheet == 3)
            return ART_BIT(this->gunBits, idx);
        return ART_BIT(this->flashBits, idx);
    }

    int artMask(int sheet, int idx) {
        if (sheet == 0)
            return ART_BIT(this->impMask, idx);
        if (sheet == 1)
            return ART_BIT(this->ballMask, idx);
        return ART_BIT(this->itemMask, idx);
    }

    void drawSheet(Framebuffer *fb, int sheet, int artW, int artH, int frame, float cx, float cy,
                   float ty, Color color) {
        int bw = (artW + 7) / 8;
        int off = frame * bw * artH;
        float scale = 2.5f / ty;
        int sx;
        int sy;
        if (scale > 12.0f)
            scale = 12.0f;
        for (sy = 0; sy < artH; sy++) {
            for (sx = 0; sx < artW; sx++) {
                int idx = off + sy * bw + sx;
                int dx0;
                int dy0;
                int dx1;
                int dy1;
                int xx;
                int yy;
                if (!this->artMask(sheet, idx) || !this->artPixel(sheet, idx))
                    continue;
                dx0 = (int)(cx + (float)(sx - artW / 2) * scale);
                dy0 = (int)(cy + (float)(sy - artH / 2) * scale);
                dx1 = (int)(cx + (float)(sx - artW / 2 + 1) * scale);
                dy1 = (int)(cy + (float)(sy - artH / 2 + 1) * scale);
                if (dx0 >= FB_W || dy0 >= FB_H || dx1 < 0 || dy1 < 0)
                    continue;
                for (yy = dy0; yy < dy1; yy++) {
                    for (xx = dx0; xx < dx1; xx++) {
                        if (xx < 0 || xx >= FB_W || yy < 0 || yy >= FB_H)
                            continue;
                        if (this->zbuf[xx] < ty)
                            continue;
                        fb->plot(xx, yy, color);
                    }
                }
            }
        }
    }

    void renderSprites(Framebuffer *fb, stdlib_datastack *ds, error *err) {
        int order[MAX_ACTORS];
        float dep[MAX_ACTORS];
        int n = 0;
        int i;
        int *scratch;
        int j;

        for (i = 0; i < this->nactors; i++) {
            struct Actor *a = &this->actors[i];
            float tx;
            float ty;
            if ((*a).state == 6)
                continue;
            this->translate((*a).x, (*a).y, &tx, &ty);
            if (ty <= 0.11f || ty > 8.0f)
                continue;
            dep[n] = ty;
            order[n] = i;
            n++;
        }
        scratch =
            (int *)stdlib_datastack_alloc(ds, (size_t)MAX_ACTORS * (size_t)sizeof(int), 16u, err);
        for (i = 0; i < n; i++)
            scratch[i] = order[i];
        for (i = 1; i < n; i++) {
            int key = scratch[i];
            float kd = dep[key];
            j = i - 1;
            while (j >= 0 && dep[scratch[j]] < kd) {
                scratch[j + 1] = scratch[j];
                j--;
            }
            scratch[j + 1] = key;
        }

        for (i = 0; i < n; i++) {
            struct Actor *a = &this->actors[scratch[i]];
            float tx;
            float ty;
            float cx;
            float cy;
            this->translate(a->x, a->y, &tx, &ty);
            cx = (float)FB_W * 0.5f * (1.0f + tx / ty);
            cy = (float)FB_H * 0.5f + this->viewH / ty;
            if (a->kind == 1) {
                int frame = 0;
                if (a->state == 1)
                    frame = ((int)(this->shots + i) % 2);
                else if (a->state == 2)
                    frame = 2;
                else if (a->state == 3)
                    frame = 3;
                else if (a->state == 4)
                    frame = a->timer > 10 ? 2 : 1;
                else if (a->state == 5)
                    frame = a->timer > 0 ? 3 : 4;
                this->drawSheet(fb, 0, IMP_W, IMP_H, frame, cx, cy + 8.0f / ty, ty, kImpSkin);
            } else if (a->kind == 2) {
                this->drawSheet(fb, 1, BALL_W, BALL_H, 0, cx, cy, ty, kFireBall);
            } else if (a->kind == 3) {
                this->drawSheet(fb, 2, ITEM_W, ITEM_H, 0, cx, cy, ty, kMedKit);
            } else if (a->kind == 4) {
                this->drawSheet(fb, 2, ITEM_W, ITEM_H, 1, cx, cy, ty, kAmmoBox);
            }
        }
    }

    void renderGun(Framebuffer *fb) {
        float jogX = sinf((float)this->shots * 1.7f) * 10.0f * this->jog;
        float jogY = fabsf(cosf((float)this->shots * 1.7f)) * 8.0f * this->jog;
        int gx = (int)((float)FB_W * 0.5f - 51.0f + jogX);
        int gy = (int)((float)FB_H - 64.0f + jogY - (float)this->gunPos * 0.5f);
        int x;
        int y;
        int bw = (GUN_W + 7) / 8;
        for (y = 0; y < GUN_H; y++) {
            for (x = 0; x < GUN_W; x++) {
                int idx = y * bw + x;
                if (!this->artMask(3, idx))
                    continue;
                if (this->artPixel(3, idx))
                    fb->plot(gx + x, gy + y, kGunSteel);
            }
        }
        if (this->gunPos > GUN_SHOT - 2 && this->ammo > 0 && this->gunFired) {
            int fbw = (FLASH_W + 7) / 8;
            for (y = 0; y < FLASH_H; y++) {
                for (x = 0; x < FLASH_W; x++) {
                    if (this->artPixel(4, y * fbw + x))
                        fb->plot(gx + 26 + x, gy - 12 + y, kMuzzle);
                }
            }
        }
    }

    void drawHud(void) {
        char line[128];
        int mx = VIEW_W - 168;
        int my = 24;
        int tx;
        int ty;

        snprintf(line, sizeof(line), "HP %d    AMMO %d    KILLS %d", this->hp, this->ammo,
                 this->kills);
        DrawText(line, 16, HUD_TOP + 16, 20, kHudInk);
        DrawText("E1M1  /  RAYCAST FPS", 16, HUD_TOP + 46, 16, kHudBlue);
        DrawText("WASD move  RMB look  F/LMB fire  SPACE jump", 16, HUD_TOP + 66, 14, kHudDim);

        DrawLine(VIEW_W / 2 - 10, HUD_TOP / 2, VIEW_W / 2 - 4, HUD_TOP / 2, kCross);
        DrawLine(VIEW_W / 2 + 4, HUD_TOP / 2, VIEW_W / 2 + 10, HUD_TOP / 2, kCross);
        DrawLine(VIEW_W / 2, HUD_TOP / 2 - 10, VIEW_W / 2, HUD_TOP / 2 - 4, kCross);
        DrawLine(VIEW_W / 2, HUD_TOP / 2 + 4, VIEW_W / 2, HUD_TOP / 2 + 10, kCross);

        /* Live tile-map minimap around the player. */
        for (ty = -8; ty <= 8; ty++) {
            for (tx = -12; tx <= 12; tx++) {
                int cx = (int)this->px + tx;
                int cy = (int)this->py + ty;
                int cell = this->cellAt(cx, cy);
                Color c;
                if (cell == T_FLOOR)
                    c = kMapFloor;
                else if (cell == T_WALL)
                    c = kMapWall;
                else if (cell == T_ENEMY)
                    c = kMapFoe;
                else if (cell == T_MEDKIT)
                    c = kMapMed;
                else if (cell == T_AMMO)
                    c = kMapAmmo;
                else
                    c = kMapOther;
                DrawRectangle(mx + (tx + 12) * 6, my + (ty + 8) * 6, 6, 6, c);
            }
        }
        DrawRectangle(mx + 12 * 6, my + 8 * 6, 6, 6, kMapYou);
        DrawLine(mx + 12 * 6 + 3, my + 8 * 6 + 3, mx + 12 * 6 + 3 + (int)(this->dx * 18.0f),
                 my + 8 * 6 + 3 + (int)(this->dy * 18.0f), kMapYou);
        DrawText("MAP", mx, my - 18, 14, kMapLabel);

        if (this->hudText == 1)
            DrawText("FOUND AMMO", 224, HUD_TOP + 16, 18, GOLD);
        else if (this->hudText == 2)
            DrawText("FOUND MEDKIT", 224, HUD_TOP + 16, 18, GOLD);
        else if (this->hudText == 4)
            DrawText("FOUND SECRET", 224, HUD_TOP + 16, 18, GOLD);
        if (this->flash > 0) {
            DrawRectangle(0, 0, VIEW_W, HUD_TOP, kHitFlash);
            this->flash = 0;
        }
    }

    void proofTick(int f) {
        if (f == 0) {
            this->px = 29.5f;
            this->py = 10.5f;
            this->dx = 1.0f;
            this->dy = 0.0f;
            this->planeX = 0.0f;
            this->planeY = -0.66f;
            this->gunPos = GUN_TARGET;
            this->gunFired = 0;
            this->ammo = 20;
            this->nactors = 2;
            this->actors[0].kind = 1;
            this->actors[0].x = 31.5f;
            this->actors[0].y = 10.5f;
            this->actors[0].health = 60;
            this->actors[0].state = 0;
            this->actors[0].dist = 0.0f;
            this->actors[0].timer = 0;
            this->actors[0].drop = 1;
            this->actors[0].uid = 9001u;
            this->actors[1].kind = 1;
            this->actors[1].x = 34.5f;
            this->actors[1].y = 10.5f;
            this->actors[1].health = 60;
            this->actors[1].state = 0;
            this->actors[1].dist = 0.0f;
            this->actors[1].timer = 0;
            this->actors[1].drop = 1;
            this->actors[1].uid = 9002u;
        }
        if (f >= 1 && f <= 5) {
            this->gunPos = GUN_TARGET;
            this->gunFired = 0;
            this->cycleGun(1);
            if (f >= 4)
                this->move(&this->px, &this->py, 0.08f, 0.0f);
        } else
            this->cycleGun(0);
        this->updateActors();
    }

    void liveTick(void) {
        float dt = GetFrameTime();
        float speed;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
            this->velocity += (MOV_SPEED - this->velocity) * 0.4f;
        else if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
            this->velocity += (-MOV_SPEED - this->velocity) * 0.4f;
        else
            this->velocity *= 0.5f;
        speed = this->velocity * 60.0f * dt;
        this->jog = fabsf(this->velocity) * 5.0f;

        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
            this->rotate(ROT_SPEED);
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
            this->rotate(-ROT_SPEED);
        if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) {
            Vector2 look = GetMouseDelta();
            this->rotate(look.x * 0.01f);
        }
        this->move(&this->px, &this->py, this->dx * speed, this->dy * speed);

        if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_LEFT_SHIFT))
            this->jumpState = 1;
        if (this->jumpState) {
            if (this->jumpH > 0 && this->jumpState == 2) {
                this->viewH -= 4.0f;
                this->jumpH -= 4;
            } else if (this->jumpH < 20 && this->jumpState == 1) {
                this->viewH += 4.0f;
                this->jumpH += 4;
            } else if (this->jumpH == 20)
                this->jumpState = 2;
            else if (this->jumpH == 0)
                this->jumpState = 0;
        } else
            this->viewH = fabsf(sinf((float)GetTime() * 0.005f)) * 6.0f * this->jog;

        this->cycleGun(IsKeyPressed(KEY_F) || IsMouseButtonPressed(0));
        this->updateActors();
    }

    unsigned int checksum(void) {
        unsigned int h = 2166136261u;
        int i;
        for (i = 0; i < TILE_BYTES; i++)
            h = (h ^ (unsigned int)this->tiles[i]) * 16777619u;
        for (i = 0; i < this->nactors; i++)
            h = (h ^ (unsigned int)this->actors[i].health) * 16777619u;
        h = (h ^ (unsigned int)this->hp) * 16777619u;
        h = (h ^ (unsigned int)this->kills) * 16777619u;
        return (h ^ (unsigned int)this->shots) * 16777619u;
    }

    void drop(void) {
        this->nactors = 0;
        this->hp = 0;
    }

    Game(void) {
        int i;
        int y;
        int x;
        const unsigned char *src = kTilesE1M1;
        for (i = 0; i < TILE_BYTES; i++)
            this->tiles[i] = src[i];
        {
            const unsigned char *p;
            p = kArtImpBits;
            for (i = 0; i < 640; i++)
                this->impBits[i] = p[i];
            p = kArtImpMask;
            for (i = 0; i < 640; i++)
                this->impMask[i] = p[i];
            p = kArtBallBits;
            for (i = 0; i < 32; i++)
                this->ballBits[i] = p[i];
            p = kArtBallMask;
            for (i = 0; i < 32; i++)
                this->ballMask[i] = p[i];
            p = kArtItemBits;
            for (i = 0; i < 64; i++)
                this->itemBits[i] = p[i];
            p = kArtItemMask;
            for (i = 0; i < 64; i++)
                this->itemMask[i] = p[i];
            p = kArtGunBits;
            for (i = 0; i < 224; i++)
                this->gunBits[i] = p[i];
            p = kArtGunMask;
            for (i = 0; i < 224; i++)
                this->gunMask[i] = p[i];
            p = kArtFlashBits;
            for (i = 0; i < 60; i++)
                this->flashBits[i] = p[i];
        }
        for (i = 0; i < MAX_ACTORS; i++) {
            struct Actor *a = &this->actors[i];
            (*a).kind = 0;
            (*a).x = 0.0f;
            (*a).y = 0.0f;
            (*a).dist = 0.0f;
            (*a).depth = 0.0f;
            (*a).state = 0;
            (*a).health = 0;
            (*a).timer = 0;
            (*a).frame = 0;
            (*a).drop = 0;
            (*a).uid = 0u;
        }
        for (i = 0; i < FB_W; i++)
            this->zbuf[i] = MAX_DEPTH;
        this->nactors = 0;
        this->px = 29.5f;
        this->py = 10.5f;
        this->dx = 1.0f;
        this->dy = 0.0f;
        this->planeX = 0.0f;
        this->planeY = -0.66f;
        this->velocity = 0.0f;
        this->jog = 0.0f;
        this->viewH = 0.0f;
        this->jumpState = 0;
        this->jumpH = 0;
        this->hp = 100;
        this->ammo = 10;
        this->kills = 0;
        this->shots = 0;
        this->gunPos = 0;
        this->gunFired = 0;
        this->gunReload = 0;
        this->reloadState = 0;
        this->reloadAnim = 0;
        this->hudText = 0;
        this->flash = 0;
        this->secret = 0;
        this->rng = 12345u;

        /* Scan the packed map exactly as the original game does. */
        for (y = 0; y < TILE_ROWS; y++) {
            for (x = 0; x < TILE_COLS; x++) {
                unsigned char raw = src[((TILE_ROWS - 1 - y) * TILE_COLS + x) / 2];
                int cell;
                raw = (x & 1) ? raw : (unsigned char)(raw >> 4);
                cell = (int)(raw & 0x0fu);
                if (cell == T_PLAYER) {
                    this->px = (float)x + 0.5f;
                    this->py = (float)y + 0.5f;
                } else if ((cell == T_ENEMY || cell == T_MEDKIT || cell == T_AMMO) &&
                           this->nactors < MAX_ACTORS) {
                    struct Actor *a = &this->actors[this->nactors];
                    (*a).kind = cell - 1;
                    (*a).x = (float)x + 0.5f;
                    (*a).y = (float)y + 0.5f;
                    (*a).dist = 0.0f;
                    (*a).depth = 0.0f;
                    (*a).state = 0;
                    (*a).health = 100;
                    (*a).timer = 0;
                    (*a).frame = 0;
                    (*a).drop = 1;
                    (*a).uid = (unsigned int)((cell - 1) * 1000 + x * 64 + y);
                    this->nactors++;
                }
            }
        }
    }
};

int main(void) {
    int proof = getenv("RAYLIB_PROOF") != (char *)0;
    const char *png = getenv("DOOM_PICO_PNG");
    error err = error();
    stdlib_datastack *ds;
    managed unsigned char *pixels = cplus_new_array(unsigned char, (size_t)FB_W *(size_t)FB_H * 4u);
    InitWindow(VIEW_W, VIEW_H, "C+ raycast FPS");
    SetTargetFPS(60);
    Framebuffer fb = Framebuffer(pixels, FB_W, FB_H);
    Game game = Game();
    int frames = 0;
    managed unsigned char *bytes = cplus_new_array(unsigned char, PNG_CAP);
    unsigned int crc = 0u;
    size_t nread = 0u;
    FILE *fp;
    char line[160];

    if (png == (char *)0)
        png = "screenshots/doom_pico.png";
    ds = stdlib_thread_datastack(&err);

    while (!WindowShouldClose()) {
        if (proof && frames >= PROOF_FRAMES)
            break;
        if (proof)
            game.proofTick(frames);
        else
            game.liveTick();

        BeginDrawing();
        ClearBackground(BLACK);
        fb.upload();
        fb.present(0, 0);
        if (ds != (stdlib_datastack *)0) {
            stdlib_scratch_scope guard = stdlib_scratch_scope(ds);
            game.castWalls(&fb);
            game.renderSprites(&fb, ds, &err);
            guard.drop();
        } else {
            game.castWalls(&fb);
            game.renderSprites(&fb, ds, &err);
        }
        game.renderGun(&fb);
        fb.upload();
        fb.present(0, 0);
        game.drawHud();
        EndDrawing();
        frames++;
        if (proof && frames == PROOF_FRAMES)
            TakeScreenshot(png);
    }
    CloseWindow();

    fp = fopen(png, "rb");
    if (fp != (FILE *)0) {
        nread = fread(bytes, 1u, PNG_CAP, fp);
        fclose(fp);
    }
    if (nread > 0u)
        crc = ComputeCRC32(bytes, (int)nread);

    snprintf(line, sizeof(line),
             "DOOM_PICO_PROOF frames=%d kills=%d hp=%d ammo=%d "
             "shots=%d sum=%08x crc32=%08x bytes=%zu",
             frames, game.kills, game.hp, game.ammo, game.shots, game.checksum(), crc, nread);
    print(line);
    return (proof && frames == PROOF_FRAMES && nread > 1000u && crc != 0u) ? 0 : 1;
}
