/* Inspired by the instanced-box physics sample in the upstream Goose suite.
 * Original C+ code. The headless gate cannot run a multithreaded rigid-body
 * engine, so this is a deliberately simple deterministic CPU model: gravity,
 * floor/wall contacts, vertical box separation and a sweeping kinematic arm.
 * It is a proof of the port's own simulation, not of Box3D parity; see the
 * suite README for that caveat.
 */
#include "gs.hp"
#include <math.h>

#define PB_N 24
#define PB_STEPS 90
#define PB_DT (1.0 / 60.0)
#define PB_ARENA 9.0
#define PB_GW 40
#define PB_GH 20

static double pb_x[PB_N];
static double pb_y[PB_N];
static double pb_z[PB_N];
static double pb_hx[PB_N];
static double pb_hy[PB_N];
static double pb_hz[PB_N];
static double pb_vx[PB_N];
static double pb_vy[PB_N];
static double pb_vz[PB_N];
static char pb_grid[PB_GW * PB_GH];

static void pb_init(void) {
    uint32_t seed = 2026u;
    int i;
    for (i = 0; i < PB_N; i++) {
        pb_x[i] = (double)gs_rand_below(&seed, 1200) / 100.0 - 6.0;
        pb_z[i] = (double)gs_rand_below(&seed, 1200) / 100.0 - 6.0;
        pb_y[i] = 3.0 + (double)gs_rand_below(&seed, 500) / 100.0;
        pb_hx[i] = 0.20 + (double)gs_rand_below(&seed, 30) / 100.0;
        pb_hy[i] = pb_hx[i];
        pb_hz[i] = pb_hx[i];
        pb_vx[i] = (double)gs_rand_below(&seed, 60) / 100.0 - 0.3;
        pb_vy[i] = -1.0 - (double)gs_rand_below(&seed, 200) / 100.0;
        pb_vz[i] = (double)gs_rand_below(&seed, 60) / 100.0 - 0.3;
    }
}

static void pb_step(double *angle) {
    int i;
    int j;
    double ca = cos(*angle);
    double sa = sin(*angle);
    for (i = 0; i < PB_N; i++) {
        /* Arm's tangent impulse when a box is near the turning bar. */
        double along = pb_x[i] * ca + pb_z[i] * sa;
        double across = -pb_x[i] * sa + pb_z[i] * ca;
        if (along < PB_ARENA && across < 0.7 && across > -0.7) {
            pb_vx[i] += -sa * 0.35;
            pb_vz[i] += ca * 0.35;
            pb_vy[i] += 0.04;
        }
        pb_vy[i] -= 9.8 * PB_DT;
        pb_x[i] += pb_vx[i] * PB_DT;
        pb_y[i] += pb_vy[i] * PB_DT;
        pb_z[i] += pb_vz[i] * PB_DT;
        if (pb_y[i] - pb_hy[i] < 0.0) {
            pb_y[i] = pb_hy[i];
            pb_vy[i] = -pb_vy[i] * 0.25;
            pb_vx[i] *= 0.98;
            pb_vz[i] *= 0.98;
        }
        if (pb_x[i] < -PB_ARENA + pb_hx[i]) {
            pb_x[i] = -PB_ARENA + pb_hx[i];
            pb_vx[i] = -pb_vx[i] * 0.5;
        }
        if (pb_x[i] > PB_ARENA - pb_hx[i]) {
            pb_x[i] = PB_ARENA - pb_hx[i];
            pb_vx[i] = -pb_vx[i] * 0.5;
        }
        if (pb_z[i] < -PB_ARENA + pb_hz[i]) {
            pb_z[i] = -PB_ARENA + pb_hz[i];
            pb_vz[i] = -pb_vz[i] * 0.5;
        }
        if (pb_z[i] > PB_ARENA - pb_hz[i]) {
            pb_z[i] = PB_ARENA - pb_hz[i];
            pb_vz[i] = -pb_vz[i] * 0.5;
        }
    }
    /* Vertical-only separation: cheap, symmetric and order-independent. */
    for (i = 0; i < PB_N; i++) {
        for (j = i + 1; j < PB_N; j++) {
            double dx = pb_x[i] - pb_x[j];
            double dz = pb_z[i] - pb_z[j];
            double dy = pb_y[i] - pb_y[j];
            double sx = pb_hx[i] + pb_hx[j];
            double sz = pb_hz[i] + pb_hz[j];
            double sy = pb_hy[i] + pb_hy[j];
            double push;
            if (dx < 0.0)
                dx = -dx;
            if (dz < 0.0)
                dz = -dz;
            if (dy < 0.0)
                dy = -dy;
            if (dx >= sx || dz >= sz || dy >= sy)
                continue;
            push = (sy - dy) * 0.5;
            if (pb_y[i] >= pb_y[j]) {
                pb_y[i] += push;
                pb_y[j] -= push;
                pb_vy[i] = pb_vy[i] * 0.5 + 0.02;
                pb_vy[j] = pb_vy[j] * 0.5 - 0.02;
            } else {
                pb_y[j] += push;
                pb_y[i] -= push;
                pb_vy[j] = pb_vy[j] * 0.5 + 0.02;
                pb_vy[i] = pb_vy[i] * 0.5 - 0.02;
            }
        }
    }
    *angle += 0.5 * PB_DT;
}

int main(void) {
    double angle = 0.0;
    uint32_t sum = 2166136261u;
    int inside = 0;
    int awake = 0;
    int i;
    int step;
    int gx;
    int gy;

    pb_init();
    for (step = 0; step < PB_STEPS; step++)
        pb_step(&angle);
    for (i = 0; i < PB_N; i++) {
        int q;
        if (fabs(pb_x[i]) <= PB_ARENA && fabs(pb_z[i]) <= PB_ARENA && pb_y[i] > -0.1)
            inside++;
        if (fabs(pb_vx[i]) + fabs(pb_vy[i]) + fabs(pb_vz[i]) > 0.1)
            awake++;
        q = (int)(pb_x[i] * 100.0);
        sum ^= (uint32_t)q;
        sum *= 16777619u;
        q = (int)(pb_y[i] * 100.0);
        sum ^= (uint32_t)q;
        sum *= 16777619u;
        q = (int)(pb_z[i] * 100.0);
        sum ^= (uint32_t)q;
        sum *= 16777619u;
    }
    for (gy = 0; gy < PB_GH * PB_GW; gy++)
        pb_grid[gy] = '.';
    for (i = 0; i < PB_N; i++) {
        gx = (int)((pb_x[i] + PB_ARENA) / (2.0 * PB_ARENA) * PB_GW);
        gy = (int)((pb_z[i] + PB_ARENA) / (2.0 * PB_ARENA) * PB_GH);
        if (gx < 0)
            gx = 0;
        if (gx >= PB_GW)
            gx = PB_GW - 1;
        if (gy < 0)
            gy = 0;
        if (gy >= PB_GH)
            gy = PB_GH - 1;
        pb_grid[gy * PB_GW + gx] = '#';
    }
    printf("physics_boxes boxes %d steps %d arena %g arm-degrees %d inside %d awake %d\n", PB_N,
           PB_STEPS, PB_ARENA, (int)(angle * 57.2957795 + 0.5), inside, awake);
    printf("physics_boxes top-view %dx%d pos-fnv1a %08x\n", PB_GW, PB_GH, (unsigned int)sum);
    for (gy = 0; gy < PB_GH; gy++) {
        printf("boxes ");
        for (gx = 0; gx < PB_GW; gx++)
            putchar(pb_grid[gy * PB_GW + gx]);
        putchar('\n');
    }
    return 0;
}
