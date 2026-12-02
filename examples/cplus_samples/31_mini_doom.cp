#include "gs.hp"
#include <math.h>
#include "stdlib/error.hp"
#include "stdlib/datastack.hp"
/* Inspired by the small raycast-FPS sample in the upstream inspiration suite.
 * Original C+: a synthetic maze, DDA ray casting, weapons, enemy pursuit and
 * pickups simulated in fixed ticks. Strictly headless text proof, no GPU,
 * no WAD files and no copied source. */
__thread stdlib_datastack stdlib_tls_datastack;

#define N 16
#define FOV 1.2f
#define MAX_FOES 16

static const char *const MAP[N] = {
    "################", "#..............#", "#..###....###..#", "#..#........#..#",
    "#..#..####..#..#", "#.....#..#.....#", "#..#..#..#..#..#", "#..#..####..#..#",
    "#..#........#..#", "#..###....###..#", "#..............#", "#..E........E..#",
    "#.......P......#", "#..............#", "#..............#", "################"};

struct Foe {
    float x, y;
    int health, kind, alive, awake;
};

class MazeGame {
    unsigned char cells[N * N];
    unsigned int state;
    float px, py, ang;
    int health, armor, bullets, shells, weapon, cooldown, kills;
    struct Foe foes[MAX_FOES];
    int nfoes;

    MazeGame(unsigned int seed) {
        int i, x, y;
        for (i = 0; i < N * N; i++)
            self->cells[i] = 0u;
        for (y = 0; y < N; y++)
            for (x = 0; x < N; x++)
                self->cells[y * N + x] = MAP[y][x] == '#' ? 1u : 0u;
        self->state = seed;
        self->px = 8.5f;
        self->py = 12.5f;
        self->ang = -1.5708f;
        self->health = 100;
        self->armor = 0;
        self->bullets = 50;
        self->shells = 8;
        self->weapon = 2;
        self->cooldown = 0;
        self->kills = 0;
        self->nfoes = 0;
        for (i = 0; i < MAX_FOES; i++) {
            self->foes[i].x = 0.0f;
            self->foes[i].y = 0.0f;
            self->foes[i].health = 0;
            self->foes[i].kind = 0;
            self->foes[i].alive = 0;
            self->foes[i].awake = 0;
        }
    }

    int wall(int x, int y) {
        if (x < 0 || y < 0 || x >= N || y >= N)
            return 1;
        return self->cells[y * N + x];
    }

    int rnd(int limit) {
        self->state = self->state * 1664525u + 1013904223u;
        if (limit <= 0)
            return 0;
        return (int)(((uint64_t)(self->state >> 8) * (uint64_t)(unsigned int)limit) >> 32);
    }

    void spawn(void) {
        int x, y, kind;
        for (y = 0; y < N; y++)
            for (x = 0; x < N; x++) {
                if (MAP[y][x] != 'E' || self->nfoes >= MAX_FOES)
                    continue;
                kind = 1 + self->rnd(4);
                self->foes[self->nfoes].x = (float)x + 0.5f;
                self->foes[self->nfoes].y = (float)y + 0.5f;
                self->foes[self->nfoes].kind = kind;
                self->foes[self->nfoes].health = 10 + kind * 20;
                self->foes[self->nfoes].alive = 1;
                self->foes[self->nfoes].awake = 0;
                self->nfoes++;
            }
    }

    int cast(float ox, float oy, float a, float *dist, int *side) {
        float dx = cosf(a), dy = sinf(a);
        float mx = floorf(ox), my = floorf(oy);
        float ddx = fabsf(dx) < 1e-6f ? 1e8f : fabsf(1.0f / dx);
        float ddy = fabsf(dy) < 1e-6f ? 1e8f : fabsf(1.0f / dy);
        int sx = dx < 0.0f ? -1 : 1, sy = dy < 0.0f ? -1 : 1;
        float hitx = (dx < 0.0f ? ox - mx : mx + 1.0f - ox) * ddx;
        float hity = (dy < 0.0f ? oy - my : my + 1.0f - oy) * ddy;
        int i;
        for (i = 0; i < 64; i++) {
            if (hitx < hity) {
                hitx += ddx;
                mx += sx;
                *side = 0;
            } else {
                hity += ddy;
                my += sy;
                *side = 1;
            }
            if (self->wall((int)mx, (int)my)) {
                *dist = *side == 0 ? hitx - ddx : hity - ddy;
                return 1;
            }
        }
        *dist = 64.0f;
        return 0;
    }

    int los(float tx, float ty) {
        float dx = tx - self->px, dy = ty - self->py;
        float len = sqrtf(dx * dx + dy * dy);
        int steps = (int)(len / 0.2f), i;
        for (i = 1; i < steps; i++) {
            int cx = (int)(self->px + dx * i / steps);
            int cy = (int)(self->py + dy * i / steps);
            if (self->wall(cx, cy))
                return 0;
        }
        return 1;
    }

    void hurt(int damage) {
        int absorbed = self->armor < damage / 3 ? self->armor : damage / 3;
        self->armor -= absorbed;
        self->health -= damage - absorbed;
        if (self->health < 0)
            self->health = 0;
    }

    void fire(void) {
        int pellets, p, cooldown;
        if (self->cooldown > 0 || self->health <= 0)
            return;
        if ((self->weapon == 3 && self->shells == 0) ||
            (self->weapon != 1 && self->weapon != 3 && self->bullets == 0)) {
            self->weapon = 1;
            return;
        }
        if (self->weapon == 3)
            self->shells--;
        else if (self->weapon != 1)
            self->bullets--;
        cooldown = self->weapon == 1 ? 20 : self->weapon == 2 ? 10 : self->weapon == 3 ? 51 : 6;
        self->cooldown = cooldown;
        pellets = self->weapon == 3 ? 7 : 1;
        for (p = 0; p < pellets; p++) {
            float spread = self->weapon == 3   ? (self->rnd(101) - 50) * 0.0015f
                           : self->weapon == 4 ? (self->rnd(101) - 50) * 0.0005f
                                               : 0.0f;
            float a = self->ang + spread;
            float dx = cosf(a), dy = sinf(a), best = 12.0f;
            int target = -1, i;
            for (i = 0; i < self->nfoes; i++) {
                float fx = self->foes[i].x - self->px, fy = self->foes[i].y - self->py;
                float along = fx * dx + fy * dy;
                float across = fabsf(dx * fy - dy * fx);
                if (!self->foes[i].alive || along <= 0.0f || along >= best || across > 0.4f)
                    continue;
                if (!self->los(self->foes[i].x, self->foes[i].y))
                    continue;
                best = along;
                target = i;
            }
            if (target >= 0) {
                int damage = self->weapon == 1 ? 6 + self->rnd(6) : 5 * (1 + self->rnd(3));
                self->foes[target].health -= damage;
                self->foes[target].awake = 1;
                if (self->foes[target].health <= 0) {
                    self->foes[target].health = 0;
                    self->foes[target].alive = 0;
                    self->kills++;
                }
            }
        }
    }

    void move_foes(void) {
        int i;
        for (i = 0; i < self->nfoes; i++) {
            float dx, dy, dist;
            if (!self->foes[i].alive)
                continue;
            dx = self->px - self->foes[i].x;
            dy = self->py - self->foes[i].y;
            dist = sqrtf(dx * dx + dy * dy);
            if (dist < 8.0f && self->los(self->foes[i].x, self->foes[i].y))
                self->foes[i].awake = 1;
            if (!self->foes[i].awake || self->health <= 0)
                continue;
            if (dist > 1.2f) {
                float nx = self->foes[i].x + dx / dist * 0.07f;
                float ny = self->foes[i].y + dy / dist * 0.07f;
                if (!self->wall((int)nx, (int)ny)) {
                    self->foes[i].x = nx;
                    self->foes[i].y = ny;
                }
            } else if (self->rnd(100) < 3) {
                self->hurt(1 + self->rnd(3));
            }
        }
    }

    void pickup(void) {
        float dx = self->px - 3.5f, dy = self->py - 11.5f;
        float bx = self->px - 12.5f, by = self->py - 11.5f;
        if (dx * dx + dy * dy < 0.36f && self->health < 100) {
            self->health += 25;
            if (self->health > 100)
                self->health = 100;
        }
        if (bx * bx + by * by < 0.36f && self->bullets < 100)
            self->bullets += 10;
    }

    void tick(int forward, int firing) {
        float nx, ny;
        if (self->cooldown > 0)
            self->cooldown--;
        if (firing) {
            int i, target = -1;
            float best = 12.0f;
            for (i = 0; i < self->nfoes; i++) {
                float dx = self->foes[i].x - self->px, dy = self->foes[i].y - self->py;
                float d = sqrtf(dx * dx + dy * dy);
                if (self->foes[i].alive && d < best &&
                    self->los(self->foes[i].x, self->foes[i].y)) {
                    best = d;
                    target = i;
                }
            }
            if (target >= 0)
                self->ang =
                    atan2f(self->foes[target].y - self->py, self->foes[target].x - self->px);
            self->fire();
        }
        if (forward) {
            nx = self->px + cosf(self->ang) * 0.08f;
            ny = self->py + sinf(self->ang) * 0.08f;
            if (!self->wall((int)nx, (int)self->py))
                self->px = nx;
            if (!self->wall((int)self->px, (int)ny))
                self->py = ny;
        }
        self->move_foes();
        self->pickup();
    }

    uint32_t checksum(void) {
        uint32_t h = 2166136261u;
        int i;
        for (i = 0; i < N * N; i++)
            h = (h ^ self->cells[i]) * 16777619u;
        for (i = 0; i < self->nfoes; i++) {
            h = (h ^ (uint32_t)self->foes[i].health) * 16777619u;
            h = (h ^ (uint32_t)self->foes[i].alive) * 16777619u;
        }
        h = (h ^ (uint32_t)self->health) * 16777619u;
        return (h ^ (uint32_t)self->kills) * 16777619u;
    }

    void render(char *out, int cols) {
        int c, i;
        for (c = 0; c < cols; c++) {
            float a = self->ang + ((float)c / (float)cols - 0.5f) * FOV;
            float dist = 64.0f;
            int side = 0;
            self->cast(self->px, self->py, a, &dist, &side);
            out[c] = dist < 1.5f   ? '#'
                     : dist < 3.0f ? '%'
                     : dist < 5.0f ? '+'
                     : dist < 8.0f ? '-'
                                   : '.';
            for (i = 0; i < self->nfoes; i++) {
                float dx = self->foes[i].x - self->px, dy = self->foes[i].y - self->py;
                float d = sqrtf(dx * dx + dy * dy);
                float rel = atan2f(dy, dx) - self->ang;
                int col;
                if (!self->foes[i].alive)
                    continue;
                while (rel > 3.14159f)
                    rel -= 6.28318f;
                while (rel < -3.14159f)
                    rel += 6.28318f;
                col = (int)((rel / FOV + 0.5f) * (float)cols);
                if (col >= 0 && col < cols && d < dist)
                    out[col] = 'E';
            }
        }
        out[cols] = 0;
    }

    void drop(void) {
        self->state = 0u;
    }
};

int main(void) {
    error err = error();
    stdlib_datastack *ds = stdlib_thread_datastack(&err);
    MazeGame game = MazeGame(12345u);
    char strip[41], line[128];
    int i, walls = 0;
    for (i = 0; i < N * N; i++)
        if (game.cells[i])
            walls++;
    game.spawn();
    printf("maze seed=12345 walls=%d foes=%d checksum=%u\n", walls, game.nfoes, game.checksum());
    for (i = 1; i <= 240; i++) {
        game.tick(i % 4 == 0, 1);
        if (i == 1 || i == 120 || i == 240) {
            game.render(strip, 40);
            printf("maze strip t=%d %s\n", i, strip);
            printf("maze state t=%d x=%.2f y=%.2f hp=%d ammo=%d shells=%d kills=%d sum=%u\n", i,
                   game.px, game.py, game.health, game.bullets, game.shells, game.kills,
                   game.checksum());
        }
    }
    if (ds != (stdlib_datastack *)0) {
        stdlib_scratch_scope guard = stdlib_scratch_scope(ds);
        char *scratch = (char *)stdlib_datastack_alloc(ds, 128u, 16u, &err);
        if (scratch != (char *)0) {
            snprintf(scratch, 128u, "maze proof ticks=240 kills=%d health=%d sum=%u", game.kills,
                     game.health, game.checksum());
            snprintf(line, sizeof(line), "%s", scratch);
        } else
            snprintf(line, sizeof(line), "maze proof scratch unavailable");
        printf("%s\n", line);
        guard.drop();
    }
    return 0;
}
