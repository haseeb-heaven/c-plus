/* Inspired by the ray-tracing sample in the upstream Goose suite.
 * Original C+ code: a compact CPU tracer over fixed-size buffers, with no
 * OS, clock or file dependency, so the printed proof is byte-reproducible.
 */
#include "gs.hp"
#include <math.h>

#define RT_W 64
#define RT_H 40
#define RT_PIXELS (RT_W * RT_H)
#define RT_SPHERES 4
#define RT_ASCII_W 64
#define RT_ASCII_H 20
#define RT_PPM_BYTES (64 + RT_PIXELS * 3)
#define RT_PPM_BYTES (64 + RT_PIXELS * 3)

struct rt_vec {
    double x;
    double y;
    double z;
};

struct rt_hit {
    double t;
    struct rt_vec point;
    struct rt_vec normal;
    struct rt_vec color;
    double shine;
};

/* Struct of arrays: every subscript has a compile-time extent. */
static double rt_cx[RT_SPHERES] = {0.0, -2.2, 2.0, 0.6};
static double rt_cy[RT_SPHERES] = {0.0, -0.3, 0.2, -0.7};
static double rt_cz[RT_SPHERES] = {4.0, 5.0, 6.0, 2.6};
static double rt_rad[RT_SPHERES] = {1.0, 0.7, 1.2, 0.3};
static double rt_cr[RT_SPHERES] = {0.90, 0.20, 0.90, 0.30};
static double rt_cg[RT_SPHERES] = {0.20, 0.80, 0.85, 0.40};
static double rt_cb[RT_SPHERES] = {0.20, 0.30, 0.30, 0.95};
static double rt_sh[RT_SPHERES] = {0.40, 0.10, 0.70, 0.00};

static const struct rt_vec rt_light = {5.0, 8.0, -3.0};
static const struct rt_vec rt_sky = {0.55, 0.70, 0.95};
static unsigned char rt_rgb[RT_PIXELS * 3];
static unsigned char rt_ppm[RT_PPM_BYTES];

static struct rt_vec rt_add(struct rt_vec a, struct rt_vec b) {
    struct rt_vec r = {a.x + b.x, a.y + b.y, a.z + b.z};
    return r;
}

static struct rt_vec rt_sub(struct rt_vec a, struct rt_vec b) {
    struct rt_vec r = {a.x - b.x, a.y - b.y, a.z - b.z};
    return r;
}

static struct rt_vec rt_scale(struct rt_vec a, double k) {
    struct rt_vec r = {a.x * k, a.y * k, a.z * k};
    return r;
}

static double rt_dot(struct rt_vec a, struct rt_vec b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static struct rt_vec rt_norm(struct rt_vec a) {
    double n = sqrt(rt_dot(a, a));
    struct rt_vec z = {0.0, 0.0, 0.0};
    if (n < 1.0e-12)
        return z;
    return rt_scale(a, 1.0 / n);
}

/* Nearest intersection along the ray; returns 1 when something was hit. */
static int rt_trace(struct rt_vec origin, struct rt_vec dir, struct rt_hit *best) {
    int i;
    int found = 0;
    struct rt_vec up = {0.0, 1.0, 0.0};
    best->t = 1.0e30;
    for (i = 0; i < RT_SPHERES; i++) {
        struct rt_vec center = {rt_cx[i], rt_cy[i], rt_cz[i]};
        struct rt_vec oc = rt_sub(origin, center);
        double b = rt_dot(oc, dir);
        double rad = rt_rad[i];
        double c = rt_dot(oc, oc) - rad * rad;
        double disc = b * b - c;
        double t;
        if (disc < 0.0)
            continue;
        t = -b - sqrt(disc);
        if (t > 0.001 && t < best->t) {
            struct rt_vec p = rt_add(origin, rt_scale(dir, t));
            best->t = t;
            best->point = p;
            best->normal = rt_norm(rt_sub(p, center));
            best->color = (struct rt_vec){rt_cr[i], rt_cg[i], rt_cb[i]};
            best->shine = rt_sh[i];
            found = 1;
        }
    }
    /* The floor: y = -1, checkered in world space. */
    if (dir.y < 0.0) {
        double t = (-1.0 - origin.y) / dir.y;
        if (t > 0.001 && t < best->t) {
            struct rt_vec p = rt_add(origin, rt_scale(dir, t));
            int xi = (int)floor(p.x);
            int zi = (int)floor(p.z);
            struct rt_vec c = ((xi + zi) & 1) == 0 ? (struct rt_vec){0.90, 0.90, 0.90}
                                                   : (struct rt_vec){0.20, 0.25, 0.30};
            best->t = t;
            best->point = p;
            best->normal = up;
            best->color = c;
            best->shine = 0.15;
            found = 1;
        }
    }
    return found;
}

static int rt_shadowed(struct rt_vec p, struct rt_vec n) {
    struct rt_hit h;
    struct rt_vec start = rt_add(p, rt_scale(n, 0.002));
    return rt_trace(start, rt_norm(rt_sub(rt_light, p)), &h);
}

static struct rt_vec rt_shade(struct rt_vec origin, struct rt_vec dir, int depth) {
    struct rt_hit h;
    struct rt_vec to_light;
    struct rt_vec color;
    double diffuse;
    if (!rt_trace(origin, dir, &h))
        return rt_sky;
    to_light = rt_norm(rt_sub(rt_light, h.point));
    diffuse = rt_dot(h.normal, to_light);
    if (diffuse < 0.0)
        diffuse = 0.0;
    if (rt_shadowed(h.point, h.normal))
        diffuse *= 0.2;
    color = rt_scale(h.color, 0.15 + 0.85 * diffuse);
    if (h.shine > 0.0 && depth > 0) {
        struct rt_vec reflected = rt_sub(dir, rt_scale(h.normal, 2.0 * rt_dot(dir, h.normal)));
        struct rt_vec start = rt_add(h.point, rt_scale(h.normal, 0.002));
        struct rt_vec bounce = rt_shade(start, reflected, depth - 1);
        color = rt_add(color, rt_scale(rt_sub(bounce, color), h.shine));
    }
    return color;
}

static unsigned char rt_byte(double x) {
    if (x < 0.0)
        x = 0.0;
    if (x > 1.0)
        x = 1.0;
    return (unsigned char)(x * 255.0 + 0.5);
}

int main(void) {
    static const char ramp[] = " .:-=+*#%@";
    struct rt_vec eye = {0.0, 0.5, 0.0};
    int header;
    int x;
    int y;
    size_t i;
    uint32_t rgb_sum = 0;
    uint32_t ppm_sum = 0;
    int hits = 0;

    header = snprintf((char *)rt_ppm, 64, "P6\n%d %d\n255\n", RT_W, RT_H);
    if (header < 0 || header > 63)
        return 2;
    for (y = 0; y < RT_H; y++) {
        for (x = 0; x < RT_W; x++) {
            double px = ((double)x + 0.5) / RT_W * 2.0 - 1.0;
            double py = 1.0 - ((double)y + 0.5) / RT_H * 2.0;
            struct rt_vec dir = rt_norm((struct rt_vec){px * 1.6, py, 1.0});
            struct rt_vec c = rt_shade(eye, dir, 2);
            size_t k = ((size_t)y * RT_W + x) * 3;
            rt_rgb[k] = rt_byte(c.x);
            rt_rgb[k + 1] = rt_byte(c.y);
            rt_rgb[k + 2] = rt_byte(c.z);
            if (c.x != rt_sky.x || c.y != rt_sky.y || c.z != rt_sky.z)
                hits++;
        }
    }
    for (i = 0; i < RT_PIXELS * 3; i++)
        rt_ppm[(size_t)header + i] = rt_rgb[i];
    rgb_sum = 2166136261u;
    for (i = 0; i < RT_PIXELS * 3; i++) {
        rgb_sum ^= (uint32_t)rt_rgb[i];
        rgb_sum *= 16777619u;
    }
    ppm_sum = 2166136261u;
    for (i = 0; i < (size_t)header + RT_PIXELS * 3; i++) {
        ppm_sum ^= (uint32_t)rt_ppm[i];
        ppm_sum *= 16777619u;
    }

    printf("raytrace image %dx%d spheres %d ppm-header %d bytes %d non-sky %d\n", RT_W, RT_H,
           RT_SPHERES, header, header + RT_PIXELS * 3, hits);
    printf("raytrace rgb-fnv1a %08x ppm-fnv1a %08x\n", (unsigned int)rgb_sum,
           (unsigned int)ppm_sum);
    for (y = 0; y < RT_ASCII_H; y++) {
        printf("raytrace ");
        for (x = 0; x < RT_ASCII_W; x++) {
            size_t sx = (size_t)x * RT_W / RT_ASCII_W;
            size_t sy = (size_t)y * RT_H / RT_ASCII_H;
            size_t k = (sy * RT_W + sx) * 3;
            int lum = ((int)rt_rgb[k] * 3 + (int)rt_rgb[k + 1] * 6 + (int)rt_rgb[k + 2]) / 10;
            int q = lum * (int)(sizeof(ramp) - 1) / 256;
            if (q > (int)(sizeof(ramp) - 2))
                q = (int)(sizeof(ramp) - 2);
            putchar(ramp[q]);
        }
        putchar('\n');
    }
    return 0;
}
