/* First person movement, AABB collision, sight-ray block selection and
 * block place/break.  The integration constants match the classic game. */
#include "voxel.hp"

void vox_sight(float rx, float ry, float *vx, float *vy, float *vz) {
    float m = cosf(ry);
    *vx = cosf(rx - VOX_PI / 2.0f) * m;
    *vy = sinf(ry);
    *vz = sinf(rx - VOX_PI / 2.0f) * m;
}

void vox_motion(int flying, int sz, int sx, float rx, float ry,
                float *vx, float *vy, float *vz) {
    *vx = 0.0f;
    *vy = 0.0f;
    *vz = 0.0f;
    if (sz == 0 && sx == 0) {
        return;
    }
    float strafe = atan2f((float)sz, (float)sx);
    if (flying) {
        float m = cosf(ry);
        float y = sinf(ry);
        if (sx != 0) {
            if (sz == 0) {
                y = 0.0f;
            }
            m = 1.0f;
        }
        if (sz > 0) {
            y = -y;
        }
        *vx = cosf(rx + strafe) * m;
        *vy = y;
        *vz = sinf(rx + strafe) * m;
    }
    else {
        *vx = cosf(rx + strafe);
        *vy = 0.0f;
        *vz = sinf(rx + strafe);
    }
}

void vox_player_spawn(VoxPlayer *p, VoxWorld *w) {
    int x = 16;
    int z = 16;
    int top = 0;
    for (int y = VOX_HEIGHT - 1; y >= 0; y--) {
        int b = vox_world_get(w, x, y, z);
        if (vox_is_obstacle(b)) {
            top = y;
            break;
        }
    }
    p->x = (float)x;
    p->y = (float)(top + 2);
    p->z = (float)z;
    p->rx = 0.0f;
    p->ry = 0.0f;
    p->vy = 0.0f;
    p->flying = 0;
}

static int vox_collide(VoxWorld *w, int height, float *x, float *y, float *z) {
    int result = 0;
    int nx = (int)roundf(*x);
    int ny = (int)roundf(*y);
    int nz = (int)roundf(*z);
    float px = *x - (float)nx;
    float py = *y - (float)ny;
    float pz = *z - (float)nz;
    float pad = 0.25f;
    for (int dy = 0; dy < height; dy++) {
        if (px < -pad && vox_is_obstacle(vox_world_get(w, nx - 1, ny - dy, nz))) {
            *x = (float)nx - pad;
        }
        if (px > pad && vox_is_obstacle(vox_world_get(w, nx + 1, ny - dy, nz))) {
            *x = (float)nx + pad;
        }
        if (py < -pad && vox_is_obstacle(vox_world_get(w, nx, ny - dy - 1, nz))) {
            *y = (float)ny - pad;
            result = 1;
        }
        if (py > pad && vox_is_obstacle(vox_world_get(w, nx, ny - dy + 1, nz))) {
            *y = (float)ny + pad;
            result = 1;
        }
        if (pz < -pad && vox_is_obstacle(vox_world_get(w, nx, ny - dy, nz - 1))) {
            *z = (float)nz - pad;
        }
        if (pz > pad && vox_is_obstacle(vox_world_get(w, nx, ny - dy, nz + 1))) {
            *z = (float)nz + pad;
        }
    }
    return result;
}

void vox_player_move(VoxPlayer *p, VoxWorld *w, float dt,
                     int sz, int sx, int jump) {
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
    vox_motion(p->flying, sz, sx, p->rx, p->ry, &vx, &vy, &vz);
    if (jump != 0) {
        if (p->flying) {
            vy = 1.0f;
        }
        else if (p->vy == 0.0f) {
            p->vy = 8.0f;
        }
    }
    float speed = p->flying ? 20.0f : 5.0f;
    float avy = p->vy;
    if (avy < 0.0f) {
        avy = -avy;
    }
    float magnitude = sqrtf(vx * vx * speed * speed +
                            (vy * speed + avy * 2.0f) *
                            (vy * speed + avy * 2.0f) +
                            vz * vz * speed * speed);
    int estimate = (int)(magnitude * dt * 8.0f);
    int step = estimate > 8 ? estimate : 8;
    if (step > 64) {
        step = 64;
    }
    float ut = dt / (float)step;
    vx = vx * ut * speed;
    vy = vy * ut * speed;
    vz = vz * ut * speed;

    float x = p->x;
    float y = p->y;
    float z = p->z;
    float dy = p->vy;
    for (int i = 0; i < step; i++) {
        if (p->flying) {
            dy = 0.0f;
        }
        else {
            dy -= ut * 25.0f;
            if (dy < -250.0f) {
                dy = -250.0f;
            }
        }
        x += vx;
        y += vy + dy * ut;
        z += vz;
        if (vox_collide(w, 2, &x, &y, &z)) {
            dy = 0.0f;
        }
    }
    if (y < 0.0f) {
        int top = 0;
        int cx = (int)roundf(x);
        int cz = (int)roundf(z);
        for (int ty = VOX_HEIGHT - 1; ty >= 0; ty--) {
            if (vox_is_obstacle(vox_world_get(w, cx, ty, cz))) {
                top = ty;
                break;
            }
        }
        y = (float)(top + 2);
    }
    p->x = x;
    p->y = y;
    p->z = z;
    p->vy = dy;
}

int vox_raycast(VoxWorld *w, float x, float y, float z, float rx, float ry,
                int previous, VoxBlockHit *out) {
    float vx = 0.0f;
    float vy = 0.0f;
    float vz = 0.0f;
    vox_sight(rx, ry, &vx, &vy, &vz);
    int m = 32;
    int px = 0;
    int py = 0;
    int pz = 0;
    for (int i = 0; i < 8 * m; i++) {
        int nx = (int)roundf(x);
        int ny = (int)roundf(y);
        int nz = (int)roundf(z);
        if (nx != px || ny != py || nz != pz) {
            int b = vox_world_get(w, nx, ny, nz);
            if (b > 0) {
                out->x = previous ? px : nx;
                out->y = previous ? py : ny;
                out->z = previous ? pz : nz;
                out->w = b;
                return b;
            }
            px = nx;
            py = ny;
            pz = nz;
        }
        x += vx / (float)m;
        y += vy / (float)m;
        z += vz / (float)m;
    }
    out->x = 0;
    out->y = 0;
    out->z = 0;
    out->w = 0;
    return 0;
}

int vox_player_intersects(VoxPlayer *p, int hx, int hy, int hz) {
    int nx = (int)roundf(p->x);
    int ny = (int)roundf(p->y);
    int nz = (int)roundf(p->z);
    for (int i = 0; i < 2; i++) {
        if (nx == hx && ny - i == hy && nz == hz) {
            return 1;
        }
    }
    return 0;
}

void vox_break(VoxWorld *w, VoxPlayer *p) {
    VoxBlockHit hit = {0, 0, 0, 0};
    int b = vox_raycast(w, p->x, p->y, p->z, p->rx, p->ry, 0, &hit);
    if (hit.y > 0 && hit.y < VOX_HEIGHT && vox_is_destructable(b)) {
        vox_world_set(w, hit.x, hit.y, hit.z, VOX_AIR);
        p->breaks++;
        if (vox_is_plant(vox_world_get(w, hit.x, hit.y + 1, hit.z))) {
            vox_world_set(w, hit.x, hit.y + 1, hit.z, VOX_AIR);
        }
    }
}

void vox_place(VoxWorld *w, VoxPlayer *p) {
    VoxBlockHit hit = {0, 0, 0, 0};
    int b = vox_raycast(w, p->x, p->y, p->z, p->rx, p->ry, 1, &hit);
    if (hit.y > 0 && hit.y < VOX_HEIGHT && vox_is_obstacle(b)) {
        if (!vox_player_intersects(p, hit.x, hit.y, hit.z)) {
            vox_world_set(w, hit.x, hit.y, hit.z, p->selected);
            p->places++;
        }
    }
}

unsigned int vox_player_digest(VoxPlayer *p) {
    unsigned int h = 2166136261u;
    int vals[6];
    vals[0] = (int)(p->x * 16.0f);
    vals[1] = (int)(p->y * 16.0f);
    vals[2] = (int)(p->z * 16.0f);
    vals[3] = (int)(p->rx * 1024.0f);
    vals[4] = (int)(p->ry * 1024.0f);
    vals[5] = p->selected;
    for (int i = 0; i < 6; i++) {
        h = (h ^ (unsigned int)vals[i]) * 16777619u;
    }
    h = (h ^ (unsigned int)p->breaks) * 16777619u;
    h = (h ^ (unsigned int)p->places) * 16777619u;
    return h;
}
