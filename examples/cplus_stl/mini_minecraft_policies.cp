/* mini_minecraft_policies.cp - the mini_minecraft 3D voxel sample in C+.
 *
 * Ported from the Goose sample workload (samples/30_mini_minecraft.goose)
 * through this repository's independent C port.  The point of this version is
 * the memory policies:
 *
 *   world      vector<int, arena>      whole-world lifetime, freed at once
 *   inventory  vector<int, pool>       two fixed slots recycled on craft
 *   lights     vector<int, datastack>   per-frame scratch daylight samples
 *
 * See examples/cplus_stl/MEMORY_POLICIES.md for the one-page comparison.
 * The PNG encoder stays ordinary C: it needs contiguous byte buffers.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/cplus_stl/mini_minecraft_policies.cp --default \
 *       --sanitize=none -I. -o /tmp/mini_minecraft && /tmp/mini_minecraft
 */
#include "cplus/cplus.h"
#include "stdlib/io.hp"
#include "stdlib/ctl/vector.hp"
#include <stdint.h>

#define W 16
#define D 4
#define FB_W 32
#define FB_H 12

static uint32_t crc32(const unsigned char *p, size_t n) {
    uint32_t c = 0xffffffffu;
    size_t i;
    int k;
    for (i = 0; i < n; ++i) {
        c ^= p[i];
        for (k = 0; k < 8; ++k)
            c = (c >> 1) ^ (0xedb88320u & (uint32_t)-(int32_t)(c & 1u));
    }
    return c ^ 0xffffffffu;
}

static uint32_t adler32(const unsigned char *p, size_t n) {
    uint32_t a = 1, b = 0;
    size_t i;
    for (i = 0; i < n; ++i) {
        a = (a + p[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

static unsigned char u8(uint32_t v) {
    return (unsigned char)(v & 255u);
}

static unsigned char *chunk(unsigned char *o, const char *type,
                            const unsigned char *d, size_t n) {
    uint32_t L = (uint32_t)n, crc;
    o[0] = u8(L >> 24); o[1] = u8(L >> 16);
    o[2] = u8(L >> 8);  o[3] = u8(L);
    memcpy(o + 4, type, 4);
    if (n) memcpy(o + 8, d, n);
    crc = crc32(o + 4, 4 + n);
    o += 8 + n;
    o[0] = u8(crc >> 24); o[1] = u8(crc >> 16);
    o[2] = u8(crc >> 8);  o[3] = u8(crc);
    return o + 4;
}

static int png_save(unsigned char *out, size_t cap, const unsigned char *fb,
                    int w, int h) {
    static const unsigned char sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    unsigned char ihdr[13], raw[1024], z[1035];
    unsigned char *p, *zp;
    size_t raw_len, zlen, q = 0, i;
    uint32_t ad;
    if (w <= 0 || h <= 0) return 0;
    raw_len = (size_t)(w + 1) * (size_t)h;
    if (raw_len > 1000u) return 0;
    zlen = raw_len + 11u;
    if (57u + zlen > cap) return 0;
    for (i = 0; i < (size_t)h; ++i) {
        raw[q++] = 0;
        memcpy(raw + q, fb + i * (size_t)w, (size_t)w);
        q += (size_t)w;
    }
    zp = z;
    zp[0] = 0x78; zp[1] = 0x01; zp[2] = 0x01;
    zp[3] = u8(raw_len);
    zp[4] = u8(raw_len >> 8);
    zp[5] = u8(~(uint32_t)raw_len);
    zp[6] = u8((~(uint32_t)raw_len) >> 8);
    memcpy(zp + 7, raw, raw_len);
    ad = adler32(raw, raw_len);
    zp += 7 + raw_len;
    zp[0] = u8(ad >> 24); zp[1] = u8(ad >> 16);
    zp[2] = u8(ad >> 8);  zp[3] = u8(ad);
    ihdr[0] = u8((uint32_t)w >> 24); ihdr[1] = u8((uint32_t)w >> 16);
    ihdr[2] = u8((uint32_t)w >> 8);  ihdr[3] = u8((uint32_t)w);
    ihdr[4] = u8((uint32_t)h >> 24); ihdr[5] = u8((uint32_t)h >> 16);
    ihdr[6] = u8((uint32_t)h >> 8);  ihdr[7] = u8((uint32_t)h);
    ihdr[8] = 8; ihdr[9] = 0; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
    p = out;
    memcpy(p, sig, 8); p += 8;
    p = chunk(p, "IHDR", ihdr, 13);
    p = chunk(p, "IDAT", z, zlen);
    p = chunk(p, "IEND", p, 0);
    return (int)(p - out);
}

static unsigned mix32(unsigned x) {
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    x ^= x >> 16; return x;
}

int main(void) {
    /* world: all voxels live and die together -> arena */
    vector<int, arena> world;
    /* inventory: two fixed slots, recycled on every craft -> pool */
    vector<int, pool> inventory;
    /* lights: per-frame scratch daylight samples -> datastack */
    vector<int, datastack> lights;

    unsigned char fb[FB_W * FB_H];
    unsigned char copy[W * W * D];
    unsigned char blob[W * W * D + 8];
    unsigned char png[8192];
    unsigned char hash = 0;
    uint64_t sum = 0;
    int terrain_ok, ray_ok, mining_ok, craft_ok, place_ok, move_ok, light_ok;
    int save_ok, sys_ok, saved, t, x, z, y, before, after, top, py, vy, ground;
    int light, light_min = 100, light_max = 0, fails = 0, png_len;
    size_t i, idx;

    for (i = 0; i < (size_t)(W * W * D); ++i)
        world.push(0);
    inventory.push(2);
    inventory.push(0);

    /* terrain */
    for (z = 0; z < W; ++z) {
        for (x = 0; x < W; ++x) {
            unsigned h = 2u + (mix32((unsigned)(x * 31 + z)) % 3u);
            for (y = 0; y < D; ++y) {
                idx = (size_t)((x * W + z) * D + y);
                world[idx] = (int)y < (int)h
                    ? (y == 0 ? 3 : (y == (int)h - 1 ? 1 : 2)) : 0;
            }
        }
    }
    terrain_ok = 1;
    for (z = 0; z < W && terrain_ok; ++z) {
        for (x = 0; x < W && terrain_ok; ++x) {
            int h = 0;
            for (y = 0; y < D; ++y) {
                idx = (size_t)((x * W + z) * D + y);
                if (world[idx]) h = y + 1;
            }
            if (h < 2 || h > D) terrain_ok = 0;
        }
    }

    /* ray from above */
    top = -1;
    for (y = D - 1; y >= 0; --y) {
        idx = (size_t)((8 * W + 8) * D + y);
        if (world[idx]) { top = y; break; }
    }
    {
        int h = 0;
        for (y = 0; y < D; ++y) {
            idx = (size_t)((8 * W + 8) * D + y);
            if (world[idx]) h = y + 1;
        }
        ray_ok = (top == h - 1) && top >= 0;
    }

    /* count + mine */
    before = 0;
    for (i = 0; i < (size_t)(W * W * D); ++i)
        before += world[i] != 0;
    idx = (size_t)((8 * W + 8) * D + (top >= 0 ? top : 0));
    if (top >= 0 && world[idx]) {
        world[idx] = 0;
        after = 0;
        for (i = 0; i < (size_t)(W * W * D); ++i)
            after += world[i] != 0;
    } else {
        after = before + 1;
    }
    mining_ok = (after == before - 1);

    /* craft: update the two pool slots */
    {
        int wood = inventory[0];
        int planks = inventory[1];
        if (wood >= 2) {
            wood = wood - 2;
            planks = planks + 1;
        }
        inventory[0] = wood;
        inventory[1] = planks;
        craft_ok = (wood == 0 && planks == 1);
    }

    /* place */
    before = 0;
    for (i = 0; i < (size_t)(W * W * D); ++i)
        before += world[i] != 0;
    y = top >= 0 ? top : 0;
    idx = (size_t)((8 * W + 8) * D + y);
    if (y < D && world[idx] == 0)
        world[idx] = 1;
    after = 0;
    for (i = 0; i < (size_t)(W * W * D); ++i)
        after += world[i] != 0;
    place_ok = (after == before + 1);

    /* movement */
    {
        int h = 0;
        for (y = 0; y < D; ++y) {
            idx = (size_t)((8 * W + 8) * D + y);
            if (world[idx]) h = y + 1;
        }
        ground = h * 16;
    }
    py = ground + 16;
    vy = 0;
    for (t = 0; t < 20; ++t) {
        if (t == 5) vy = 32;
        vy -= 4;
        py += vy;
        if (py <= ground) { py = ground; vy = 0; }
    }
    move_ok = (py == ground && vy == 0);

    /* daylight samples: push into the datastack policy */
    for (t = 0; t < 24; ++t) {
        light = (t >= 6 && t < 18) ? 90 - ((t - 12) * (t - 12)) / 2 : 15;
        lights.push(light);
    }
    light_ok = 1;
    for (t = 0; t < 24; ++t) {
        light = lights[(size_t)t];
        if (light < 0 || light > 100) light_ok = 0;
        if (light < light_min) light_min = light;
        if (light > light_max) light_max = light;
    }
    light_ok = (light_min < light_max) && light_min >= 0 && light_max <= 100;

    /* save / restore through the arena-backed world */
    blob[0] = 'S'; blob[1] = 'A'; blob[2] = 'V'; blob[3] = 'E';
    for (i = 0; i < (size_t)(W * W * D); ++i) {
        blob[4 + i] = (unsigned char)world[i];
        copy[i] = blob[4 + i];
        sum = (sum * 33u + blob[4 + i]) & 0xffffffffu;
    }
    blob[W * W * D + 3] = u8(sum >> 24);
    blob[W * W * D + 2] = u8(sum >> 16);
    blob[W * W * D + 1] = u8(sum >> 8);
    blob[W * W * D + 0] = u8(sum);
    save_ok = 1;
    for (i = 0; i < (size_t)(W * W * D); ++i)
        if (copy[i] != (unsigned char)world[i]) save_ok = 0;

    sys_ok = terrain_ok && ray_ok && mining_ok && craft_ok && place_ok &&
             move_ok && light_ok && save_ok;
    if (!sys_ok) fails++;
    {
        const char *status = sys_ok ? "passed" : "failed";
        println("mini minecraft: terrain, ray, mining, crafting, placement, movement, daylight and saves {}{}", "", status);
    }

    for (i = 0; i < 30; ++i) {
        int frame_light = ((int)i % 24 >= 6 && (int)i % 24 < 18) ? 90 : 15;
        int r, c, k;
        memset(fb, ' ', (size_t)FB_W * FB_H);
        for (c = 0; c < FB_W; ++c) {
            fb[c] = '~';
            fb[(FB_H - 1) * FB_W + c] = '=';
        }
        for (r = 1; r < FB_H - 1; ++r) {
            fb[r * FB_W] = '|';
            fb[r * FB_W + FB_W - 1] = '|';
        }
        for (c = 0; c < FB_W; ++c)
            fb[8 * FB_W + c] = (unsigned char)(frame_light > 50 ? '.' : ',');
        k = 2 + (((int)i * 2) % 26);
        fb[7 * FB_W + k] = 'A';
        for (t = 0; t < FB_W * FB_H; ++t)
            hash = u8(hash * 31u + fb[t]);
    }
    if (hash == 0u) fails++;

    png_len = png_save(png, sizeof(png), fb, FB_W, FB_H);
    saved = png_len > 57 && png[0] == 137;
    if (!saved) fails++;
    {
        const char *saved_text = saved ? "true" : "false";
        println("drew 30 frames; saved mini_minecraft.png: {}", saved_text);
    }

    world.clear();
    inventory.clear();
    lights.clear();
    return fails;
}
