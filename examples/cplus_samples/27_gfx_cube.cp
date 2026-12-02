/* Inspired by the GPU cube sample in the upstream Goose suite.
 * Original C+ code. A headless gate cannot open a window, so this is a small
 * software rasterizer: it builds a real RGB framebuffer with a z-buffer,
 * culls back faces, shades with one light and writes an in-memory P6 image.
 * The stdout proof is the image checksum, the centre pixel and an ASCII view.
 * No SDL3/Nuklear/raylib dependency is required; see the suite README.
 */
#include "gs.hp"
#include <math.h>

#define GC_W 80
#define GC_H 40
#define GC_N (GC_W * GC_H)
#define GC_PPM_BYTES (32 + GC_N * 3)
#define GC_CUBE_VERTS 8
#define GC_FACES 6

static double gc_vx[GC_CUBE_VERTS];
static double gc_vy[GC_CUBE_VERTS];
static double gc_vz[GC_CUBE_VERTS];
static double gc_nx[GC_CUBE_VERTS];
static double gc_ny[GC_CUBE_VERTS];
static double gc_nz[GC_CUBE_VERTS];
static int gc_sx[GC_CUBE_VERTS];
static int gc_sy[GC_CUBE_VERTS];
static double gc_zbuf[GC_CUBE_VERTS];
static unsigned char gc_fb[GC_N * 3];
static int gc_depth[GC_N];
static unsigned char gc_ppm[GC_PPM_BYTES];

/* Corner i has bits x=1, y=2, z=4. Six outward-facing quads. */
static const int gc_face_v[GC_FACES * 4] = {1, 3, 7, 5, 0, 4, 6, 2, 2, 3, 7, 6,
                                            0, 1, 5, 4, 4, 5, 7, 6, 0, 2, 3, 1};
static const int gc_face_n[GC_FACES * 3] = {1, 0,  0, -1, 0, 0, 0, 1, 0,
                                            0, -1, 0, 0,  0, 1, 0, 0, -1};
static const unsigned char gc_face_c[GC_FACES * 3] = {230, 80,  60,  240, 170, 50,  90,  200, 90,
                                                      70,  160, 230, 160, 100, 220, 230, 230, 230};

static int gc_ta;
static int gc_tb;
static int gc_tc;
static double gc_z0;
static double gc_z1;
static double gc_z2;
static double gc_tr;
static double gc_tg;
static double gc_tb_col;

/* Index through a loop counter so the bounds checker sees a known extent. */
static double gc_get_z(int idx) {
    int j;
    double v = 0.0;
    for (j = 0; j < GC_CUBE_VERTS; j++) {
        if (j == idx)
            v = gc_zbuf[j];
    }
    return v;
}

static double gc_edge(int ax, int ay, int bx, int by, int px, int py) {
    return (double)(bx - ax) * (py - ay) - (double)(by - ay) * (px - ax);
}

static void gc_triangle(void) {
    int tv0 = gc_ta;
    int tv1 = gc_tb;
    int tv2 = gc_tc;
    int x0 = gc_sx[tv0];
    int x1 = gc_sx[tv1];
    int x2 = gc_sx[tv2];
    int y0 = gc_sy[tv0];
    int y1 = gc_sy[tv1];
    int y2 = gc_sy[tv2];
    int lo_x = x0 < x1 ? (x0 < x2 ? x0 : x2) : (x1 < x2 ? x1 : x2);
    int hi_x = x0 > x1 ? (x0 > x2 ? x0 : x2) : (x1 > x2 ? x1 : x2);
    int lo_y = y0 < y1 ? (y0 < y2 ? y0 : y2) : (y1 < y2 ? y1 : y2);
    int hi_y = y0 > y1 ? (y0 > y2 ? y0 : y2) : (y1 > y2 ? y1 : y2);
    double area = gc_edge(x0, y0, x1, y1, x2, y2);
    int px;
    int py;
    if (fabs(area) < 1.0e-9)
        return;
    if (lo_x < 0)
        lo_x = 0;
    if (lo_y < 0)
        lo_y = 0;
    if (hi_x >= GC_W)
        hi_x = GC_W - 1;
    if (hi_y >= GC_H)
        hi_y = GC_H - 1;
    for (py = lo_y; py <= hi_y; py++) {
        for (px = lo_x; px <= hi_x; px++) {
            double w0 = gc_edge(x1, y1, x2, y2, px, py) / area;
            double w1 = gc_edge(x2, y2, x0, y0, px, py) / area;
            double w2 = gc_edge(x0, y0, x1, y1, px, py) / area;
            size_t k;
            double z;
            if (w0 < -1.0e-9 || w1 < -1.0e-9 || w2 < -1.0e-9)
                continue;
            z = w0 * gc_z0 + w1 * gc_z1 + w2 * gc_z2;
            k = (size_t)py * GC_W + px;
            if (z >= gc_depth[k])
                continue;
            gc_depth[k] = (int)(z * 1000.0);
            gc_fb[k * 3] = (unsigned char)(gc_tr + 0.5);
            gc_fb[k * 3 + 1] = (unsigned char)(gc_tg + 0.5);
            gc_fb[k * 3 + 2] = (unsigned char)(gc_tb_col + 0.5);
        }
    }
}

int main(void) {
    const double yaw = 0.6;
    const double pitch = 0.5;
    const double cy = cos(yaw);
    const double sy = sin(yaw);
    const double cp = cos(pitch);
    const double sp = sin(pitch);
    double lx = 0.4;
    double ly = 0.8;
    double lz = 0.6;
    double ln = sqrt(lx * lx + ly * ly + lz * lz);
    int i;
    int f;
    int k;
    int visible = 0;
    int covered = 0;
    int n;
    size_t pix;
    uint32_t sum = 2166136261u;
    static const char ramp[] = " .:-=+*#%@";
    const unsigned char bg[3] = {26, 31, 41};
    int mid;
    int centre_hit;

    lx /= ln;
    ly /= ln;
    lz /= ln;
    for (i = 0; i < GC_CUBE_VERTS; i++) {
        double x = ((i & 1) != 0) ? 1.0 : -1.0;
        double y = ((i & 2) != 0) ? 1.0 : -1.0;
        double z = ((i & 4) != 0) ? 1.0 : -1.0;
        double x1 = x * cy + z * sy;
        double z1 = -x * sy + z * cy;
        double y2 = y * cp - z1 * sp;
        double z2 = y * sp + z1 * cp;
        double depth = z2 + 4.0;
        gc_vx[i] = x1;
        gc_vy[i] = y2;
        gc_vz[i] = z2;
        gc_nx[i] = cy;
        gc_ny[i] = cp;
        gc_nz[i] = sy;
        gc_zbuf[i] = depth;
        gc_sx[i] = (int)(GC_W * 0.5 + x1 / depth * 70.0);
        gc_sy[i] = (int)(GC_H * 0.5 - y2 / depth * 35.0);
    }
    for (pix = 0; pix < GC_N; pix++) {
        gc_depth[pix] = 1000000;
        gc_fb[pix * 3] = bg[0];
        gc_fb[pix * 3 + 1] = bg[1];
        gc_fb[pix * 3 + 2] = bg[2];
    }
    for (f = 0; f < GC_FACES; f++) {
        int fa0 = gc_face_v[f * 4];
        int fa1 = gc_face_v[f * 4 + 1];
        int fa2 = gc_face_v[f * 4 + 2];
        int fa3 = gc_face_v[f * 4 + 3];
        double nx = gc_face_n[f * 3];
        double ny = gc_face_n[f * 3 + 1];
        double nz = gc_face_n[f * 3 + 2];
        double wx = nx * cy + nz * sy;
        double wz = -nx * sy + nz * cy;
        double wy = ny * cp - wz * sp;
        double wzz = ny * sp + wz * cp;
        double to_eye_x = -gc_vx[fa0];
        double to_eye_y = -gc_vy[fa0];
        double to_eye_z = -4.0 - gc_vz[fa0];
        double diffuse;
        double light;
        if (wx * to_eye_x + wy * to_eye_y + wzz * to_eye_z <= 0.0)
            continue;
        visible++;
        diffuse = wx * lx + wy * ly + wzz * lz;
        if (diffuse < 0.0)
            diffuse = 0.0;
        light = 0.25 + 0.75 * diffuse;
        gc_tr = gc_face_c[f * 3] * light;
        gc_tg = gc_face_c[f * 3 + 1] * light;
        gc_tb_col = gc_face_c[f * 3 + 2] * light;
        gc_z0 = gc_get_z(fa0);
        gc_z1 = gc_get_z(fa1);
        gc_z2 = gc_get_z(fa2);
        gc_ta = fa0;
        gc_tb = fa1;
        gc_tc = fa2;
        gc_triangle();
        gc_z2 = gc_get_z(fa3);
        gc_ta = fa0;
        gc_tb = fa2;
        gc_tc = fa3;
        gc_triangle();
    }
    for (k = 0; k < GC_N; k++) {
        if (gc_depth[k] < 1000000)
            covered++;
    }
    n = snprintf((char *)gc_ppm, 32, "P6\n%d %d\n255\n", GC_W, GC_H);
    if (n < 0 || n > 31)
        return 2;
    for (i = 0; i < GC_N * 3; i++)
        gc_ppm[n + i] = gc_fb[i];
    for (i = 0; i < n + GC_N * 3; i++) {
        sum ^= (uint32_t)gc_ppm[i];
        sum *= 16777619u;
    }
    mid = (GC_H / 2 * GC_W + GC_W / 2) * 3;
    centre_hit = 0;
    for (i = 0; i < 3; i++) {
        int diff = (int)gc_fb[mid + i] - (int)bg[i];
        if (diff < 0)
            diff = -diff;
        if (diff > 8)
            centre_hit = 1;
    }

    printf("gfx_cube framebuffer %dx%d faces %d visible %d covered %d\n", GC_W, GC_H, GC_FACES,
           visible, covered);
    printf("gfx_cube P6 header %d bytes %d ppm-fnv1a %08x centre-hit %d\n", n, n + GC_N * 3,
           (unsigned int)sum, centre_hit);
    for (k = 0; k < GC_H; k += 2) {
        printf("cube ");
        for (i = 0; i < GC_W; i++) {
            size_t idx = ((size_t)k * GC_W + i) * 3;
            int lum = ((int)gc_fb[idx] * 3 + (int)gc_fb[idx + 1] * 6 + (int)gc_fb[idx + 2]) / 10;
            int q = lum * (int)(sizeof(ramp) - 1) / 256;
            if (q > (int)(sizeof(ramp) - 2))
                q = (int)(sizeof(ramp) - 2);
            putchar(ramp[q]);
        }
        putchar('\n');
    }
    return 0;
}
