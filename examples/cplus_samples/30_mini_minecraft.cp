#include "gs.hp"
#include <math.h>
#include "stdlib/error.hp"
#include "stdlib/datastack.hp"
/* Inspired by the block-world sample in the upstream inspiration suite.
 * Original C+: headless terrain, lighting, ray casting, mining, crafting and
 * fixed-step physics. No renderer, no assets, no copied source. */
__thread stdlib_datastack stdlib_tls_datastack;

#define W 80
#define H 40
#define D 80
#define VOL (W * H * D)
#define SEA 12
#define DAY 600.0f
#define AIR 0
#define GRASS 1
#define DIRT 2
#define STONE 3
#define SAND 4
#define WOOD 5
#define LEAVES 6
#define PLANKS 7
#define COAL 9
#define WATER 10
#define BEDROCK 11
#define LAMP 12
#define SLOTS 8

static const int slot_block[SLOTS] = {DIRT, 1, WOOD, PLANKS, LEAVES, SAND, LAMP, AIR};

static uint32_t hash32(int x, int y, int z, uint32_t seed) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h += (uint32_t)z * 2246822519u + seed * 3266489917u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static float noise2(float x, float z, uint32_t seed) {
    int ix = (int)floorf(x), iz = (int)floorf(z);
    float fx = x - ix, fz = z - iz;
    float u = fx * fx * (3.0f - 2.0f * fx), v = fz * fz * (3.0f - 2.0f * fz);
    uint32_t a0 = hash32(ix, 0, iz, seed) & 65535u;
    uint32_t a1 = hash32(ix + 1, 0, iz, seed) & 65535u;
    uint32_t b0 = hash32(ix, 0, iz + 1, seed) & 65535u;
    uint32_t b1 = hash32(ix + 1, 0, iz + 1, seed) & 65535u;
    float top = ((float)a0 / 65535.0f) * (1.0f - u) + ((float)a1 / 65535.0f) * u;
    float bot = ((float)b0 / 65535.0f) * (1.0f - u) + ((float)b1 / 65535.0f) * u;
    return top * (1.0f - v) + bot * v;
}

static int ground_height(int x, int z, uint32_t seed) {
    float lake = 1.0f - sqrtf((float)(x - 23) * (x - 23) + (float)(z - 28) * (z - 28)) / 18.0f;
    float ridge = 1.0f - fabsf((float)(x - 58)) / 15.0f;
    float terrain, dist, clearing;
    int top;
    if (lake < 0.0f)
        lake = 0.0f;
    if (ridge < 0.0f)
        ridge = 0.0f;
    terrain = 13.0f + noise2((float)x / 24.0f, (float)z / 24.0f, seed) * 7.0f +
              noise2((float)x / 8.0f, (float)z / 8.0f, seed) * 3.0f - lake * 11.0f + ridge * 7.0f;
    dist = sqrtf((float)(x - 40) * (x - 40) + (float)(z - 40) * (z - 40));
    clearing = (dist - 8.0f) / 5.0f;
    if (clearing < 0.0f)
        clearing = 0.0f;
    if (clearing > 1.0f)
        clearing = 1.0f;
    top = (int)(19.0f * (1.0f - clearing) + terrain * clearing);
    return top < H - 1 ? top : H - 1;
}

class BlockWorld {
    unsigned char *cells;
    unsigned int seed;
    float day;
    int bag[SLOTS], tool, selected, lamps;
    float feet[3], vel;
    int grounded;

    BlockWorld(unsigned int s) {
        int i;
        this->cells = cplus_new_array(unsigned char, VOL);
        this->seed = s;
        this->day = 90.0f;
        this->tool = 0;
        this->selected = 0;
        this->lamps = 0;
        this->vel = 0.0f;
        this->grounded = 0;
        for (i = 0; i < SLOTS; i++)
            this->bag[i] = 0;
        for (i = 0; i < 3; i++)
            this->feet[i] = 0.0f;
    }

    unsigned char at(int x, int y, int z) {
        if (x < 0 || x >= W || y < 0 || y >= H || z < 0 || z >= D)
            return AIR;
        return self->cells[(y * D + z) * W + x];
    }

    void put(int x, int y, int z, int b) {
        if (x >= 0 && x < W && y >= 0 && y < H && z >= 0 && z < D)
            self->cells[(y * D + z) * W + x] = (unsigned char)b;
    }

    void tree(int x, int z) {
        int base = ground_height(x, z, self->seed) + 1;
        int tall = 4 + (int)(hash32(x, 1, z, self->seed) % 2u), y, dx, dz;
        if (base < 1 || self->at(x, base - 1, z) != GRASS)
            return;
        for (y = base + tall - 1; y <= base + tall + 1; y++)
            for (dz = -1; dz <= 1; dz++)
                for (dx = -1; dx <= 1; dx++)
                    if (self->at(x + dx, y, z + dz) == AIR)
                        self->put(x + dx, y, z + dz, LEAVES);
        for (y = base; y < base + tall; y++)
            self->put(x, y, z, WOOD);
    }

    void generate(unsigned int s) {
        int x, y, z, top;
        self->seed = s;
        self->day = 90.0f;
        self->lamps = 0;
        memset(self->cells, 0, VOL);
        for (z = 0; z < D; z++)
            for (x = 0; x < W; x++) {
                top = ground_height(x, z, s);
                for (y = 0; y <= top || y <= SEA; y++) {
                    int b = STONE;
                    float cave;
                    if (y == 0)
                        b = BEDROCK;
                    else if (y > top)
                        b = WATER;
                    else if (y == top)
                        b = top <= SEA + 1 ? SAND : GRASS;
                    else if (y >= top - 3)
                        b = top <= SEA + 1 ? SAND : DIRT;
                    else {
                        int vein = (int)(hash32(x / 3, y / 3, z / 3, s) % 13u) == 0;
                        if (vein && hash32(x, y, z, s) % 4u != 0u)
                            b = COAL;
                        cave = sinf((float)x * 0.24f) + cosf((float)z * 0.21f) +
                               sinf((float)y * 0.55f + (float)x * 0.11f);
                        if (y > 2 && y < top - 4 && cave > 2.25f)
                            b = AIR;
                    }
                    self->put(x, y, z, b);
                }
            }
        for (z = 4; z < D - 4; z += 4)
            for (x = 4; x < W - 4; x += 4) {
                if (abs(x - 40) < 11 && abs(z - 40) < 11)
                    continue;
                if (hash32(x, 5, z, s) % 3u == 0u)
                    self->tree(x, z);
            }
        self->feet[0] = 40.5f;
        self->feet[1] = (float)(ground_height(40, 40, s) + 1) + 0.001f;
        self->feet[2] = 40.5f;
        self->vel = 0.0f;
        self->grounded = 0;
    }

    uint32_t checksum(void) {
        uint32_t h = 2166136261u;
        int i;
        for (i = 0; i < VOL; i++)
            h = (h ^ self->cells[i]) * 16777619u;
        return h;
    }

    void counts(int out[13]) {
        int i;
        for (i = 0; i < 13; i++)
            out[i] = 0;
        for (i = 0; i < VOL; i++)
            out[self->cells[i]]++;
    }

    float daylight_at(float t) {
        float d = sinf(t / DAY * 6.2831853f) * 3.0f + 0.35f;
        return d < 0.0f ? 0.0f : (d > 1.0f ? 1.0f : d);
    }

    void advance(float dt) {
        self->day = fmodf(self->day + dt, DAY);
    }

    int ray(float ox, float oy, float oz, float dx, float dy, float dz, int *hx, int *hy, int *hz) {
        float t = 0.0f;
        while (t <= 6.0f) {
            int cx = (int)floorf(ox + dx * t), cy = (int)floorf(oy + dy * t);
            int cz = (int)floorf(oz + dz * t);
            unsigned char b = self->at(cx, cy, cz);
            if (b != AIR && b != WATER) {
                *hx = cx;
                *hy = cy;
                *hz = cz;
                return 1;
            }
            t += 0.05f;
        }
        return 0;
    }

    int mine(int x, int y, int z) {
        int b = self->at(x, y, z), slot = -1, i;
        if (b == GRASS || b == DIRT)
            slot = 0;
        else if (b == STONE)
            slot = 1;
        else if (b == COAL)
            slot = 7;
        else
            for (i = 0; i < SLOTS; i++)
                if (slot_block[i] == b) {
                    slot = i;
                    break;
                }
        if (slot < 0 || b == BEDROCK || self->bag[slot] >= 999)
            return 0;
        self->bag[slot]++;
        self->put(x, y, z, AIR);
        return 1;
    }

    int craft(int recipe) {
        if (recipe == 0 && self->bag[2] >= 1 && self->bag[3] <= 995) {
            self->bag[2]--;
            self->bag[3] += 4;
            return 1;
        }
        if (recipe == 1 && self->tool == 0 && self->bag[3] >= 5) {
            self->bag[3] -= 5;
            self->tool = 1;
            return 1;
        }
        if (recipe == 2 && self->tool == 1 && self->bag[1] >= 3 && self->bag[3] >= 2) {
            self->bag[1] -= 3;
            self->bag[3] -= 2;
            self->tool = 2;
            return 1;
        }
        if (recipe == 3 && self->bag[7] >= 1 && self->bag[3] >= 1 && self->bag[6] <= 995) {
            self->bag[7]--;
            self->bag[3]--;
            self->bag[6] += 4;
            return 1;
        }
        return 0;
    }

    int place(int x, int y, int z) {
        int b = slot_block[self->selected];
        if (b == AIR || self->bag[self->selected] == 0 || self->at(x, y, z) != AIR)
            return 0;
        if (b == LAMP && self->lamps >= 16)
            return 0;
        self->put(x, y, z, b);
        self->bag[self->selected]--;
        if (b == LAMP)
            self->lamps++;
        return 1;
    }

    int blocked(float x, float y, float z) {
        int bx = (int)floorf(x), by = (int)floorf(y), bz = (int)floorf(z);
        int ex = (int)floorf(x + 0.29f), ey = (int)floorf(y + 1.8f);
        int ez = (int)floorf(z + 0.29f), a, c, d, b;
        if (x < 0.29f || z < 0.29f || x > W - 0.29f || z > D - 0.29f || y < 1.0f)
            return 1;
        for (a = by; a <= ey; a++)
            for (c = bz; c <= ez; c++)
                for (d = bx; d <= ex; d++) {
                    b = self->at(d, a, c);
                    if (b != AIR && b != WATER)
                        return 1;
                }
        return 0;
    }

    void step(float dx, float dz, int jump) {
        float ny;
        if (jump && self->grounded) {
            self->vel = 8.0f;
            self->grounded = 0;
        }
        self->vel -= 23.0f / 120.0f;
        if (self->vel < -30.0f)
            self->vel = -30.0f;
        ny = self->feet[1] + self->vel / 120.0f;
        if (!self->blocked(self->feet[0] + dx, self->feet[1], self->feet[2] + dz)) {
            self->feet[0] += dx;
            self->feet[2] += dz;
        }
        if (!self->blocked(self->feet[0], ny, self->feet[2]))
            self->feet[1] = ny;
        else {
            if (self->vel < 0.0f)
                self->grounded = 1;
            self->vel = 0.0f;
        }
    }

    void drop(void) {
        if (self->cells != (unsigned char *)0) {
            cplus_release(self->cells);
            self->cells = (unsigned char *)0;
        }
    }
};

int main(void) {
    error err = error();
    stdlib_datastack *ds = stdlib_thread_datastack(&err);
    BlockWorld world = BlockWorld(123u);
    int cnt[13], x, y, z, i;
    float peak = 0.0f;
    uint32_t a, b;
    char line[128];
    world.generate(123u);
    a = world.checksum();
    world.counts(cnt);
    printf("world seed123 checksum %u grass=%d stone=%d coal=%d water=%d wood=%d leaves=%d\n", a,
           cnt[GRASS], cnt[STONE], cnt[COAL], cnt[WATER], cnt[WOOD], cnt[LEAVES]);
    printf("world daylight morning=%.2f night=%.2f\n", world.daylight_at(90.0f),
           world.daylight_at(450.0f));
    world.advance(DAY - 0.25f);
    printf("world clock wrap %.2f\n", world.daylight_at(world.day));
    world.generate(321u);
    b = world.checksum();
    printf("world seed321 checksum %u differs=%d\n", b, a != b);
    world.generate(123u);
    memset(world.cells, 0, VOL);
    for (x = 0; x < W; x++)
        for (z = 0; z < D; z++)
            world.put(x, 0, z, BEDROCK);
    world.put(10, 2, 7, WOOD);
    world.feet[0] = 10.5f;
    world.feet[1] = 1.001f;
    world.feet[2] = 10.5f;
    x = 0;
    y = 0;
    z = 0;
    i = world.ray(10.5f, 2.62f, 10.5f, 0.0f, 0.0f, -1.0f, &x, &y, &z);
    printf("world ray found=%d at=%d,%d,%d\n", i, x, y, z);
    printf("world mine=%d wood_bag=%d\n", world.mine(x, y, z), world.bag[2]);
    world.bag[2] = 3;
    world.bag[1] = 3;
    world.bag[3] = 5;
    world.bag[7] = 1;
    printf("world craft planks=%d pick=%d stone_pick=%d lamps=%d\n", world.craft(0), world.craft(1),
           world.craft(2), world.craft(3));
    world.selected = 6;
    printf("world place lamp=%d count=%d bag=%d\n", world.place(10, 2, 7), world.lamps,
           world.bag[6]);
    printf("world arena checksum %u\n", world.checksum());
    world.feet[0] = 10.5f;
    world.feet[1] = 1.001f;
    world.feet[2] = 10.5f;
    world.vel = 0.0f;
    world.grounded = 0;
    for (i = 0; i < 160; i++)
        world.step(0.0f, 0.0f, 0);
    printf("world settle y=%.3f grounded=%d\n", world.feet[1], world.grounded);
    for (i = 0; i < 180; i++) {
        world.step(0.0f, 0.0f, i == 0);
        if (world.feet[1] > peak)
            peak = world.feet[1];
    }
    printf("world jump peak=%.3f grounded=%d\n", peak, world.grounded);
    if (ds != (stdlib_datastack *)0) {
        stdlib_scratch_scope guard = stdlib_scratch_scope(ds);
        char *scratch = (char *)stdlib_datastack_alloc(ds, 128u, 16u, &err);
        if (scratch != (char *)0) {
            snprintf(scratch, 128u, "world proof seed=123 checksum=%u ticks=340", a);
            snprintf(line, sizeof(line), "%s", scratch);
        } else
            snprintf(line, sizeof(line), "world proof scratch unavailable");
        printf("%s\n", line);
        guard.drop();
    }
    return 0;
}
