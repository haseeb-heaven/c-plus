/* Voxel world: terrain, chunk storage, face-culled meshing with ambient
 * occlusion and column light.  All storage comes from checked C+ allocators;
 * mesh CPU buffers are allocated once at maximum capacity and re-uploaded. */
#include "voxel.hp"

static const int VOX_FU[6][3] = {{0, 0, 1}, {0, 0, -1}, {1, 0, 0},
                                 {1, 0, 0}, {1, 0, 0},  {-1, 0, 0}};
static const int VOX_FV[6][3] = {{0, 1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1}, {0, 1, 0}, {0, 1, 0}};
static const int VOX_FN[6][3] = {{-1, 0, 0}, {1, 0, 0},  {0, 1, 0},
                                 {0, -1, 0}, {0, 0, -1}, {0, 0, 1}};
static const int VOX_SU[4] = {-1, 1, 1, -1};
static const int VOX_SV[4] = {-1, -1, 1, 1};
static const int VOX_TRI[6] = {0, 1, 2, 0, 2, 3};

int vox_chunked(int x) {
    if (x >= 0) {
        return x / VOX_CHUNK;
    }
    return -((-x + VOX_CHUNK - 1) / VOX_CHUNK);
}

int vox_is_plant(int w) {
    return w >= VOX_TALL_GRASS && w <= VOX_BLUE_FLOWER;
}

int vox_is_obstacle(int w) {
    if (w < 0) {
        w = -w;
    }
    if (vox_is_plant(w) || w == VOX_AIR || w == VOX_CLOUD) {
        return 0;
    }
    return 1;
}

int vox_is_transparent(int w) {
    if (w == VOX_AIR) {
        return 1;
    }
    if (w < 0) {
        w = -w;
    }
    if (vox_is_plant(w) || w == VOX_GLASS || w == VOX_LEAVES) {
        return 1;
    }
    return 0;
}

int vox_is_destructable(int w) {
    return w != VOX_AIR && w != VOX_CLOUD;
}

void vox_block_color(int w, float *r, float *g, float *b) {
    switch (w) {
    case VOX_GRASS:
        *r = 0.32f;
        *g = 0.60f;
        *b = 0.26f;
        break;
    case VOX_SAND:
        *r = 0.86f;
        *g = 0.79f;
        *b = 0.54f;
        break;
    case VOX_STONE:
        *r = 0.53f;
        *g = 0.53f;
        *b = 0.55f;
        break;
    case VOX_BRICK:
        *r = 0.66f;
        *g = 0.34f;
        *b = 0.27f;
        break;
    case VOX_WOOD:
        *r = 0.48f;
        *g = 0.34f;
        *b = 0.19f;
        break;
    case VOX_CEMENT:
        *r = 0.62f;
        *g = 0.62f;
        *b = 0.62f;
        break;
    case VOX_DIRT:
        *r = 0.45f;
        *g = 0.32f;
        *b = 0.20f;
        break;
    case VOX_PLANK:
        *r = 0.72f;
        *g = 0.56f;
        *b = 0.32f;
        break;
    case VOX_SNOW:
        *r = 0.92f;
        *g = 0.94f;
        *b = 0.96f;
        break;
    case VOX_GLASS:
        *r = 0.60f;
        *g = 0.82f;
        *b = 0.88f;
        break;
    case VOX_COBBLE:
        *r = 0.42f;
        *g = 0.42f;
        *b = 0.44f;
        break;
    case VOX_LIGHT_STONE:
        *r = 0.78f;
        *g = 0.77f;
        *b = 0.70f;
        break;
    case VOX_DARK_STONE:
        *r = 0.27f;
        *g = 0.27f;
        *b = 0.30f;
        break;
    case VOX_CHEST:
        *r = 0.70f;
        *g = 0.48f;
        *b = 0.20f;
        break;
    case VOX_LEAVES:
        *r = 0.22f;
        *g = 0.48f;
        *b = 0.22f;
        break;
    case VOX_CLOUD:
        *r = 0.93f;
        *g = 0.95f;
        *b = 0.98f;
        break;
    case VOX_TALL_GRASS:
        *r = 0.30f;
        *g = 0.66f;
        *b = 0.26f;
        break;
    case VOX_YELLOW_FLOWER:
        *r = 0.96f;
        *g = 0.84f;
        *b = 0.20f;
        break;
    case VOX_RED_FLOWER:
        *r = 0.88f;
        *g = 0.24f;
        *b = 0.22f;
        break;
    case VOX_PURPLE_FLOWER:
        *r = 0.62f;
        *g = 0.34f;
        *b = 0.78f;
        break;
    case VOX_SUN_FLOWER:
        *r = 0.98f;
        *g = 0.72f;
        *b = 0.18f;
        break;
    case VOX_WHITE_FLOWER:
        *r = 0.96f;
        *g = 0.96f;
        *b = 0.94f;
        break;
    case VOX_BLUE_FLOWER:
        *r = 0.28f;
        *g = 0.48f;
        *b = 0.86f;
        break;
    default:
        *r = 0.55f;
        *g = 0.55f;
        *b = 0.55f;
        break;
    }
}

const char *vox_block_name(int w) {
    switch (w) {
    case VOX_GRASS:
        return "GRASS";
    case VOX_SAND:
        return "SAND";
    case VOX_STONE:
        return "STONE";
    case VOX_BRICK:
        return "BRICK";
    case VOX_WOOD:
        return "WOOD";
    case VOX_CEMENT:
        return "CEMENT";
    case VOX_DIRT:
        return "DIRT";
    case VOX_PLANK:
        return "PLANK";
    case VOX_SNOW:
        return "SNOW";
    case VOX_GLASS:
        return "GLASS";
    case VOX_COBBLE:
        return "COBBLE";
    case VOX_LIGHT_STONE:
        return "LIGHT STONE";
    case VOX_DARK_STONE:
        return "DARK STONE";
    case VOX_CHEST:
        return "CHEST";
    case VOX_LEAVES:
        return "LEAVES";
    case VOX_CLOUD:
        return "CLOUD";
    case VOX_TALL_GRASS:
        return "TALL GRASS";
    default:
        return "FLOWER";
    }
}

VoxChunk *vox_world_find(VoxWorld *w, int p, int q) {
    for (int i = 0; i < w->count; i++) {
        if (w->chunks[i].p == p && w->chunks[i].q == q) {
            return &w->chunks[i];
        }
    }
    return (VoxChunk *)0;
}

int vox_world_get(VoxWorld *w, int x, int y, int z) {
    if (y < 0 || y >= VOX_HEIGHT) {
        return VOX_AIR;
    }
    int p = vox_chunked(x);
    int q = vox_chunked(z);
    VoxChunk *c = vox_world_find(w, p, q);
    if (c == (VoxChunk *)0) {
        return VOX_AIR;
    }
    int lx = x - p * VOX_CHUNK;
    int lz = z - q * VOX_CHUNK;
    if (lx < 0 || lx >= VOX_CHUNK || lz < 0 || lz >= VOX_CHUNK) {
        return VOX_AIR;
    }
    return (int)c->blocks[y][lz * VOX_CHUNK + lx];
}

static void vox_mark_neighbor(VoxWorld *w, int p, int q) {
    VoxChunk *c = vox_world_find(w, p, q);
    if (c != (VoxChunk *)0) {
        c->dirty = 1;
    }
}

void vox_world_set(VoxWorld *w, int x, int y, int z, int b) {
    if (y < 0 || y >= VOX_HEIGHT) {
        return;
    }
    int p = vox_chunked(x);
    int q = vox_chunked(z);
    VoxChunk *c = vox_world_find(w, p, q);
    if (c == (VoxChunk *)0) {
        return;
    }
    int lx = x - p * VOX_CHUNK;
    int lz = z - q * VOX_CHUNK;
    int off = lz * VOX_CHUNK + lx;
    if ((int)c->blocks[y][off] == b) {
        return;
    }
    c->blocks[y][off] = (unsigned char)b;
    c->dirty = 1;
    if (lx == 0) {
        vox_mark_neighbor(w, p - 1, q);
    }
    if (lx == VOX_CHUNK - 1) {
        vox_mark_neighbor(w, p + 1, q);
    }
    if (lz == 0) {
        vox_mark_neighbor(w, p, q - 1);
    }
    if (lz == VOX_CHUNK - 1) {
        vox_mark_neighbor(w, p, q + 1);
    }
}

void vox_world_generate(VoxWorld *w) {
    int r = w->radius;
    for (int dp = -r; dp <= r; dp++) {
        for (int dq = -r; dq <= r; dq++) {
            if (w->count >= VOX_MAX_CHUNKS) {
                return;
            }
            VoxChunk *c = &w->chunks[w->count];
            c->p = dp;
            c->q = dq;
            c->index = w->count;
            c->blocks = (unsigned char(*)[VOX_AREA])cplus_alloc_array(VOX_HEIGHT, VOX_AREA);
            c->face_count = 0;
            c->max_vertices = 0;
            c->mesh_ready = 0;
            c->dirty = 1;
            w->count++;
        }
    }

    for (int dp = -r; dp <= r; dp++) {
        for (int dq = -r; dq <= r; dq++) {
            for (int lz = 0; lz < VOX_CHUNK; lz++) {
                for (int lx = 0; lx < VOX_CHUNK; lx++) {
                    int x = dp * VOX_CHUNK + lx;
                    int z = dq * VOX_CHUNK + lz;
                    float fx = (float)x;
                    float fz = (float)z;
                    float f = vox_noise2(fx * 0.01f, fz * 0.01f, 4, 0.5f, 2.0f);
                    float g = vox_noise2(-fx * 0.01f, -fz * 0.01f, 2, 0.9f, 2.0f);
                    float mh = g * 32.0f + 16.0f;
                    float hf = f * mh;
                    int h = (int)hf;
                    int surface = VOX_GRASS;
                    if (h <= 12) {
                        h = 12;
                        surface = VOX_SAND;
                    }
                    if (h > VOX_HEIGHT - 12) {
                        h = VOX_HEIGHT - 12;
                    }
                    for (int y = 0; y < h; y++) {
                        vox_world_set(w, x, y, z, surface);
                    }

                    if (surface == VOX_GRASS) {
                        if (vox_noise2(-fx * 0.1f, fz * 0.1f, 4, 0.8f, 2.0f) > 0.16f) {
                            vox_world_set(w, x, h, z, VOX_TALL_GRASS);
                        }
                        float fn = vox_noise2(fx * 0.05f, -fz * 0.05f, 4, 0.8f, 2.0f);
                        if (fn > 0.22f) {
                            float pick = vox_noise2(fx * 0.1f, fz * 0.1f, 4, 0.8f, 2.0f);
                            int flower = VOX_YELLOW_FLOWER + (int)(pick * 6.0f);
                            if (flower > VOX_BLUE_FLOWER) {
                                flower = VOX_BLUE_FLOWER;
                            }
                            if (flower < VOX_YELLOW_FLOWER) {
                                flower = VOX_YELLOW_FLOWER;
                            }
                            vox_world_set(w, x, h, z, flower);
                        }
                        if (vox_noise2(fx, fz, 6, 0.5f, 2.0f) > 0.26f) {
                            for (int ty = h + 3; ty < h + 8; ty++) {
                                for (int ox = -3; ox <= 3; ox++) {
                                    for (int oz = -3; oz <= 3; oz++) {
                                        int dy = ty - (h + 4);
                                        int d = ox * ox + oz * oz + dy * dy;
                                        if (d < 11 && ty < VOX_HEIGHT) {
                                            int wx = x + ox;
                                            int wz = z + oz;
                                            if (vox_world_get(w, wx, ty, wz) == VOX_AIR) {
                                                vox_world_set(w, wx, ty, wz, VOX_LEAVES);
                                            }
                                        }
                                    }
                                }
                            }
                            for (int ty = h; ty < h + 7 && ty < VOX_HEIGHT; ty++) {
                                vox_world_set(w, x, ty, z, VOX_WOOD);
                            }
                        }
                    }

                    for (int y = 64; y < 72; y++) {
                        float cn =
                            vox_noise3(fx * 0.01f, (float)y * 0.1f, fz * 0.01f, 8, 0.5f, 2.0f);
                        if (cn > 0.30f) {
                            vox_world_set(w, x, y, z, VOX_CLOUD);
                        }
                    }
                }
            }
        }
    }
}

static int vox_column_light(VoxWorld *w, int x, int z, int y) {
    int top = 0;
    for (int ty = VOX_HEIGHT - 1; ty >= 0; ty--) {
        int b = vox_world_get(w, x, ty, z);
        if (b != VOX_AIR && !vox_is_transparent(b)) {
            top = ty;
            break;
        }
    }
    int depth = top - y;
    float light = 1.0f;
    if (depth > 0) {
        light = 1.0f - (float)depth * 0.09f;
        if (light < 0.35f) {
            light = 0.35f;
        }
    }
    return (int)(light * 255.0f);
}

static int vox_face_ao(VoxWorld *w, int x, int y, int z, int f, int corner) {
    int ax = x + VOX_FN[f][0];
    int ay = y + VOX_FN[f][1];
    int az = z + VOX_FN[f][2];
    int su = VOX_SU[corner];
    int sv = VOX_SV[corner];
    int s1 =
        vox_world_get(w, ax + su * VOX_FU[f][0], ay + su * VOX_FU[f][1], az + su * VOX_FU[f][2]);
    int s2 =
        vox_world_get(w, ax + sv * VOX_FV[f][0], ay + sv * VOX_FV[f][1], az + sv * VOX_FV[f][2]);
    int cr = vox_world_get(w, ax + su * VOX_FU[f][0] + sv * VOX_FV[f][0],
                           ay + su * VOX_FU[f][1] + sv * VOX_FV[f][1],
                           az + su * VOX_FU[f][2] + sv * VOX_FV[f][2]);
    int b1 = (s1 != VOX_AIR && !vox_is_transparent(s1)) ? 1 : 0;
    int b2 = (s2 != VOX_AIR && !vox_is_transparent(s2)) ? 1 : 0;
    int b3 = (cr != VOX_AIR && !vox_is_transparent(cr)) ? 1 : 0;
    int value = (b1 && b2) ? 3 : (b1 + b2 + b3);
    return 255 - value * 64;
}

/* Emission is a macro so the checked allocator extent is visible at each
 * call site: no helper takes an unbounded pointer parameter. */
#define VOX_EMIT(v, n, c, idx, vx, vy, vz, nx, ny, nz, cr, cg, cb)                                 \
    do {                                                                                           \
        int vo_o = (idx);                                                                          \
        (v)[vo_o * 3 + 0] = (vx);                                                                  \
        (v)[vo_o * 3 + 1] = (vy);                                                                  \
        (v)[vo_o * 3 + 2] = (vz);                                                                  \
        (n)[vo_o * 3 + 0] = (nx);                                                                  \
        (n)[vo_o * 3 + 1] = (ny);                                                                  \
        (n)[vo_o * 3 + 2] = (nz);                                                                  \
        int vo_r = (int)((cr) * 255.0f);                                                           \
        int vo_g = (int)((cg) * 255.0f);                                                           \
        int vo_b = (int)((cb) * 255.0f);                                                           \
        if (vo_r < 0)                                                                              \
            vo_r = 0;                                                                              \
        if (vo_r > 255)                                                                            \
            vo_r = 255;                                                                            \
        if (vo_g < 0)                                                                              \
            vo_g = 0;                                                                              \
        if (vo_g > 255)                                                                            \
            vo_g = 255;                                                                            \
        if (vo_b < 0)                                                                              \
            vo_b = 0;                                                                              \
        if (vo_b > 255)                                                                            \
            vo_b = 255;                                                                            \
        (c)[vo_o * 4 + 0] = (unsigned char)vo_r;                                                   \
        (c)[vo_o * 4 + 1] = (unsigned char)vo_g;                                                   \
        (c)[vo_o * 4 + 2] = (unsigned char)vo_b;                                                   \
        (c)[vo_o * 4 + 3] = 255;                                                                   \
        (idx) = vo_o + 1;                                                                          \
    } while (0)

static void vox_build_mesh(VoxWorld *w, VoxChunk *c) {
    int faces = 0;
    int solid = 0;
    for (int y = 0; y < VOX_HEIGHT; y++) {
        for (int lz = 0; lz < VOX_CHUNK; lz++) {
            for (int lx = 0; lx < VOX_CHUNK; lx++) {
                int b = (int)c->blocks[y][lz * VOX_CHUNK + lx];
                if (b == VOX_AIR) {
                    continue;
                }
                solid++;
                if (vox_is_plant(b)) {
                    faces += 4;
                    continue;
                }
                int x = c->p * VOX_CHUNK + lx;
                int z = c->q * VOX_CHUNK + lz;
                for (int f = 0; f < 6; f++) {
                    int nb = vox_world_get(w, x + VOX_FN[f][0], y + VOX_FN[f][1], z + VOX_FN[f][2]);
                    if (!vox_is_transparent(nb)) {
                        continue;
                    }
                    if (f == 3 && y == 0) {
                        continue;
                    }
                    faces++;
                }
            }
        }
    }
    c->face_count = faces;
    c->dirty = 0;

    int capacity = solid * 36;
    if (capacity <= 0) {
        return;
    }
    if (!c->mesh_ready) {
        c->mv = (float *)cplus_alloc_array((size_t)capacity * 3u, sizeof(float));
        c->mn = (float *)cplus_alloc_array((size_t)capacity * 3u, sizeof(float));
        c->mc = (unsigned char *)cplus_alloc_array((size_t)capacity * 4u, (size_t)1);
        c->max_vertices = capacity;
    }

    int vi = 0;
    ScratchStack scratch = ScratchStack(256);
    for (int y = 0; y < VOX_HEIGHT; y++) {
        for (int lz = 0; lz < VOX_CHUNK; lz++) {
            for (int lx = 0; lx < VOX_CHUNK; lx++) {
                int b = (int)c->blocks[y][lz * VOX_CHUNK + lx];
                if (b == VOX_AIR) {
                    continue;
                }
                int x = c->p * VOX_CHUNK + lx;
                int z = c->q * VOX_CHUNK + lz;
                float br = 0.0f;
                float bg = 0.0f;
                float bb = 0.0f;
                vox_block_color(b, &br, &bg, &bb);
                int light = vox_column_light(w, x, z, y);
                float lf = (float)light / 255.0f;

                if (vox_is_plant(b)) {
                    int pu[2][3] = {{1, 0, 0}, {0, 0, 1}};
                    int pv[2][3] = {{0, 1, 0}, {0, 1, 0}};
                    for (int plane = 0; plane < 2; plane++) {
                        for (int winding = 0; winding < 2; winding++) {
                            for (int t = 0; t < 6; t++) {
                                int k = VOX_TRI[t];
                                if (winding == 1 && k > 0) {
                                    k = 3 - k;
                                }
                                float px =
                                    (float)x + 0.5f * ((float)VOX_SU[k] * (float)pu[plane][0] +
                                                       (float)VOX_SV[k] * (float)pv[plane][0]);
                                float py =
                                    (float)y + 0.5f * ((float)VOX_SU[k] * (float)pu[plane][1] +
                                                       (float)VOX_SV[k] * (float)pv[plane][1]);
                                float pz =
                                    (float)z + 0.5f * ((float)VOX_SU[k] * (float)pu[plane][2] +
                                                       (float)VOX_SV[k] * (float)pv[plane][2]);
                                VOX_EMIT(c->mv, c->mn, c->mc, vi, px, py, pz, 0.0f, 1.0f, 0.0f,
                                         br * lf, bg * lf, bb * lf);
                            }
                        }
                    }
                    continue;
                }

                for (int f = 0; f < 6; f++) {
                    int nb = vox_world_get(w, x + VOX_FN[f][0], y + VOX_FN[f][1], z + VOX_FN[f][2]);
                    if (!vox_is_transparent(nb)) {
                        continue;
                    }
                    if (f == 3 && y == 0) {
                        continue;
                    }
                    size_t mark = scratch.mark();
                    unsigned char *ao = (unsigned char *)scratch.take(8);
                    if (ao == (unsigned char *)0) {
                        continue;
                    }
                    for (int k = 0; k < 4; k++) {
                        ao[k] = (unsigned char)vox_face_ao(w, x, y, z, f, k);
                    }
                    for (int t = 0; t < 6; t++) {
                        int k = VOX_TRI[t];
                        float px = (float)x + 0.5f * ((float)VOX_SU[k] * (float)VOX_FU[f][0] +
                                                      (float)VOX_SV[k] * (float)VOX_FV[f][0]);
                        float py = (float)y + 0.5f * ((float)VOX_SU[k] * (float)VOX_FU[f][1] +
                                                      (float)VOX_SV[k] * (float)VOX_FV[f][1]);
                        float pz = (float)z + 0.5f * ((float)VOX_SU[k] * (float)VOX_FU[f][2] +
                                                      (float)VOX_SV[k] * (float)VOX_FV[f][2]);
                        float a = (float)ao[k] / 255.0f;
                        VOX_EMIT(c->mv, c->mn, c->mc, vi, px, py, pz, (float)VOX_FN[f][0],
                                 (float)VOX_FN[f][1], (float)VOX_FN[f][2], br * lf * a, bg * lf * a,
                                 bb * lf * a);
                    }
                    scratch.reset(mark);
                }
            }
        }
    }

    if (c->mesh_ready) {
        Mesh old = c->mesh;
        old.vertices = (float *)0;
        old.normals = (float *)0;
        old.colors = (unsigned char *)0;
        old.texcoords = (float *)0;
        old.texcoords2 = (float *)0;
        old.tangents = (float *)0;
        old.indices = (unsigned short *)0;
        UnloadMesh(old);
    }
    Mesh mesh = {0};
    mesh.vertexCount = vi;
    mesh.triangleCount = vi / 3;
    mesh.vertices = c->mv;
    mesh.normals = c->mn;
    mesh.colors = c->mc;
    UploadMesh(&mesh, false);
    c->mesh = mesh;
    c->mesh_ready = 1;
}

void vox_world_remesh(VoxWorld *w) {
    for (int i = 0; i < w->count; i++) {
        if (w->chunks[i].dirty || !w->chunks[i].mesh_ready) {
            vox_build_mesh(w, &w->chunks[i]);
        }
    }
}

void vox_world_release(VoxWorld *w) {
    for (int i = 0; i < w->count; i++) {
        VoxChunk *c = &w->chunks[i];
        if (c->mesh_ready) {
            Mesh m = c->mesh;
            m.vertices = (float *)0;
            m.normals = (float *)0;
            m.colors = (unsigned char *)0;
            m.texcoords = (float *)0;
            m.texcoords2 = (float *)0;
            m.tangents = (float *)0;
            m.indices = (unsigned short *)0;
            UnloadMesh(m);
            c->mesh_ready = 0;
        }
        float *v = c->mv;
        float *n = c->mn;
        unsigned char *col = c->mc;
        unsigned char(*b)[VOX_AREA] = c->blocks;
        c->mv = (float *)0;
        c->mn = (float *)0;
        c->mc = (unsigned char *)0;
        c->blocks = (unsigned char(*)[VOX_AREA])0;
        if (v != (float *)0)
            cplus_release(v);
        if (n != (float *)0)
            cplus_release(n);
        if (col != (unsigned char *)0)
            cplus_release(col);
        if (b != (unsigned char(*)[VOX_AREA])0)
            cplus_release(b);
    }
    w->count = 0;
}

unsigned int vox_world_digest(VoxWorld *w) {
    unsigned int h = 2166136261u;
    for (int i = 0; i < w->count; i++) {
        VoxChunk *c = &w->chunks[i];
        for (int y = 0; y < VOX_HEIGHT; y++) {
            for (int off = 0; off < VOX_AREA; off++) {
                h = (h ^ (unsigned int)c->blocks[y][off]) * 16777619u;
            }
        }
    }
    h = (h ^ (unsigned int)w->count) * 16777619u;
    return h;
}

int vox_world_blocks(VoxWorld *w) {
    int total = 0;
    for (int i = 0; i < w->count; i++) {
        VoxChunk *c = &w->chunks[i];
        for (int y = 0; y < VOX_HEIGHT; y++) {
            for (int off = 0; off < VOX_AREA; off++) {
                if (c->blocks[y][off] != VOX_AIR) {
                    total++;
                }
            }
        }
    }
    return total;
}

int vox_world_faces(VoxWorld *w) {
    int total = 0;
    for (int i = 0; i < w->count; i++) {
        total += w->chunks[i].face_count;
    }
    return total;
}
