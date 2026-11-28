/* Deterministic value noise used by the voxel terrain generator.
 * No global PRNG state: results depend only on the integer lattice, so proof
 * runs are bit-for-bit reproducible without seeding time(). */
#include "voxel.hp"

static unsigned int vox_hash_mix(unsigned int v) {
    v ^= v >> 16;
    v *= 0x7feb352du;
    v ^= v >> 15;
    v *= 0x846ca68bu;
    v ^= v >> 16;
    return v;
}

static unsigned int vox_hash3(int x, int y, int z) {
    unsigned int h = (unsigned int)x * 0x27d4eb2du;
    h ^= (unsigned int)y * 0x165667b1u;
    h ^= (unsigned int)z * 0x9e3779b1u;
    return vox_hash_mix(h);
}

static float vox_unit(unsigned int h) {
    return (float)(h & 0xffffu) / 32767.5f - 1.0f;
}

static float vox_smooth(float t) {
    return t * t * (3.0f - 2.0f * t);
}

static float vox_value2(float x, float z) {
    int xi = (int)floorf(x);
    int zi = (int)floorf(z);
    float tx = vox_smooth(x - (float)xi);
    float tz = vox_smooth(z - (float)zi);
    float a = vox_unit(vox_hash3(xi, 0, zi));
    float b = vox_unit(vox_hash3(xi + 1, 0, zi));
    float c = vox_unit(vox_hash3(xi, 0, zi + 1));
    float d = vox_unit(vox_hash3(xi + 1, 0, zi + 1));
    float top = a + (b - a) * tx;
    float bottom = c + (d - c) * tx;
    return top + (bottom - top) * tz;
}

static float vox_value3(float x, float y, float z) {
    int xi = (int)floorf(x);
    int yi = (int)floorf(y);
    int zi = (int)floorf(z);
    float tx = vox_smooth(x - (float)xi);
    float ty = vox_smooth(y - (float)yi);
    float tz = vox_smooth(z - (float)zi);
    float c000 = vox_unit(vox_hash3(xi, yi, zi));
    float c100 = vox_unit(vox_hash3(xi + 1, yi, zi));
    float c010 = vox_unit(vox_hash3(xi, yi + 1, zi));
    float c110 = vox_unit(vox_hash3(xi + 1, yi + 1, zi));
    float c001 = vox_unit(vox_hash3(xi, yi, zi + 1));
    float c101 = vox_unit(vox_hash3(xi + 1, yi, zi + 1));
    float c011 = vox_unit(vox_hash3(xi, yi + 1, zi + 1));
    float c111 = vox_unit(vox_hash3(xi + 1, yi + 1, zi + 1));
    float x00 = c000 + (c100 - c000) * tx;
    float x10 = c010 + (c110 - c010) * tx;
    float x01 = c001 + (c101 - c001) * tx;
    float x11 = c011 + (c111 - c011) * tx;
    float y0 = x00 + (x10 - x00) * ty;
    float y1 = x01 + (x11 - x01) * ty;
    return y0 + (y1 - y0) * tz;
}

float vox_noise2(float x, float z, int octaves, float persistence, float scale) {
    if (octaves <= 0) {
        return 0.0f;
    }
    float total = 0.0f;
    float amplitude = 1.0f;
    float frequency = scale;
    float maximum = 0.0f;
    for (int i = 0; i < octaves; i++) {
        total += vox_value2(x * frequency, z * frequency) * amplitude;
        maximum += amplitude;
        amplitude *= persistence;
        frequency *= 2.0f;
    }
    if (maximum <= 0.0f) {
        return 0.0f;
    }
    return total / maximum;
}

float vox_noise3(float x, float y, float z, int octaves, float persistence,
                 float scale) {
    if (octaves <= 0) {
        return 0.0f;
    }
    float total = 0.0f;
    float amplitude = 1.0f;
    float frequency = scale;
    float maximum = 0.0f;
    for (int i = 0; i < octaves; i++) {
        total += vox_value3(x * frequency, y * frequency, z * frequency) * amplitude;
        maximum += amplitude;
        amplitude *= persistence;
        frequency *= 2.0f;
    }
    if (maximum <= 0.0f) {
        return 0.0f;
    }
    return total / maximum;
}
