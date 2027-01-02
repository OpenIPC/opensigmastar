#include "math-sll.h"
#include "quat_cal.h"

#define HALF_PI_Q32 0x1921fb544LL
#define PI_Q32      0x3243f6a88LL
#define PI_Q18      0xc90fd

static long long quat_norm(quat_fixpt_t *q)
{
    return sllsqrt((q->w * q->w + q->x * q->x + q->y * q->y + q->z * q->z) >> 24) >> 4;
}

long long fixpt_multiply(long long a, long long b, int shift)
{
    return (a * b) >> shift;
}

long long fixpt_multiply_t(long long a, long long b, long long c, int shift)
{
    return fixpt_multiply(fixpt_multiply(a, b, shift), c, shift);
}

void rod2quat_fixpt(vec3_fixpt_t *rod, quat_fixpt_t *quat)
{
    long long theta = sllsqrt((rod->x * rod->x + rod->y * rod->y + rod->z * rod->z) >> 24) >> 4;
    long long half, x, y, z;

    if (theta == 0)
    {
        set_unit_quat_fixpt(quat);
        return;
    }
    x = (rod->x << 28) / theta;
    y = (rod->y << 28) / theta;
    z = (rod->z << 28) / theta;
    half = (theta << 4) >> 1;
    quat->w = sllcos(half) >> 4;
    quat->x = (x * (sllsin(half) >> 4)) >> 28;
    quat->y = (y * (sllsin(half) >> 4)) >> 28;
    quat->z = (z * (sllsin(half) >> 4)) >> 28;
}

void quat2rod_fixpt(quat_fixpt_t *quat, vec3_fixpt_t *rod)
{
    long long w = quat->w > QUAT_ONE ? QUAT_ONE : quat->w;
    long long half = (HALF_PI_Q32 - sllasin(w << 4)) >> 4;
    long long norm = sllsqrt((quat->x * quat->x + quat->y * quat->y + quat->z * quat->z) >> 24) >> 4;

    if (norm == 0)
    {
        rod->x = 0;
        rod->y = 0;
        rod->z = 0;
        return;
    }
    rod->x = (2 * half * quat->x / norm) >> 14;
    rod->y = (2 * half * quat->y / norm) >> 14;
    rod->z = (2 * half * quat->z / norm) >> 14;
}

void quat2rotm_fixpt(quat_fixpt_t *quat, int *rotm)
{
    long long w = quat->w, x = quat->x, y = quat->y, z = quat->z;
    long long xx = (x * x) >> 28, yy = (y * y) >> 28, zz = (z * z) >> 28;
    long long xy = (x * y) >> 28, xz = (x * z) >> 28, yz = (y * z) >> 28;
    long long wx = (w * x) >> 28, wy = (w * y) >> 28, wz = (w * z) >> 28;

    rotm[0] = (QUAT_ONE / 2 - yy - zz) >> 13;
    rotm[1] = (xy - wz) >> 13;
    rotm[2] = (xz + wy) >> 13;
    rotm[3] = (xy + wz) >> 13;
    rotm[4] = (QUAT_ONE / 2 - xx - zz) >> 13;
    rotm[5] = (yz - wx) >> 13;
    rotm[6] = (xz - wy) >> 13;
    rotm[7] = (yz + wx) >> 13;
    rotm[8] = (QUAT_ONE / 2 - xx - yy) >> 13;
}

void set_unit_quat_fixpt(quat_fixpt_t *quat)
{
    quat->w = QUAT_ONE;
    quat->x = 0;
    quat->y = 0;
    quat->z = 0;
}

quat_fixpt_t inv_quat_fixpt(quat_fixpt_t *quat)
{
    quat_fixpt_t inv;

    inv.w = quat->w;
    inv.x = -quat->x;
    inv.y = -quat->y;
    inv.z = -quat->z;
    return inv;
}

quat_fixpt_t quat_multiply_fixpt(quat_fixpt_t *a, quat_fixpt_t *b)
{
    quat_fixpt_t q;
    long long norm;

    q.w = ((a->w * b->w) >> 28) - ((a->x * b->x) >> 28) - ((a->y * b->y) >> 28) - ((a->z * b->z) >> 28);
    q.x = ((a->w * b->x) >> 28) + ((a->x * b->w) >> 28) + ((a->y * b->z) >> 28) - ((a->z * b->y) >> 28);
    q.y = ((a->w * b->y) >> 28) - ((a->x * b->z) >> 28) + ((a->y * b->w) >> 28) + ((a->z * b->x) >> 28);
    q.z = ((a->w * b->z) >> 28) + ((a->x * b->y) >> 28) - ((a->y * b->x) >> 28) + ((a->z * b->w) >> 28);
    norm = quat_norm(&q);
    q.w = (q.w << 28) / norm;
    q.x = (q.x << 28) / norm;
    q.y = (q.y << 28) / norm;
    q.z = (q.z << 28) / norm;
    return q;
}

quat_fixpt_t coord_trans_quater_slerp_fixpt(quat_fixpt_t *from, quat_fixpt_t *to, int ratio)
{
    quat_fixpt_t q;
    long long dot, theta, a, b, norm;

    dot = ((from->w * to->w) >> 28) + ((from->x * to->x) >> 28) + ((from->y * to->y) >> 28)
          + ((from->z * to->z) >> 28);
    theta = (HALF_PI_Q32 - sllasin(dot << 4)) >> 4;
    if (theta == 0)
        return *from;
    a = (sllsin((theta * (0x4000 - ratio)) >> 10) >> 4) / (sllsin(theta << 4) >> 18);
    b = (sllsin(((theta * ratio) >> 14) << 4) >> 4) / (sllsin(theta << 4) >> 18);
    q.w = (a * from->w + b * to->w) >> 14;
    q.x = (a * from->x + b * to->x) >> 14;
    q.y = (a * from->y + b * to->y) >> 14;
    q.z = (a * from->z + b * to->z) >> 14;
    norm = quat_norm(&q);
    q.w = (q.w << 28) / norm;
    q.x = (q.x << 28) / norm;
    q.y = (q.y << 28) / norm;
    q.z = (q.z << 28) / norm;
    return q;
}

point_fixpt_t coord_trans_project_pt(int *intrinsic, quat_fixpt_t *quat, point_fixpt_t *pt)
{
    int rotm[9] = {0};
    int fx = intrinsic[0], cx = intrinsic[2], fy = intrinsic[4], cy = intrinsic[5];
    long long x, y, px, py, pz;
    point_fixpt_t out;

    x = -(long long)cx * QUAT_ONE / fx;
    y = -(long long)cy * QUAT_ONE / fy;
    quat2rotm_fixpt(quat, rotm);
    x += ((long long)QUAT_ONE / fx * pt->x) >> 14;
    y += ((long long)QUAT_ONE / fy * pt->y) >> 14;
    px = ((x * rotm[0]) >> 14) + ((y * rotm[1]) >> 14) + (rotm[2] << 14);
    py = ((x * rotm[3]) >> 14) + ((y * rotm[4]) >> 14) + (rotm[5] << 14);
    pz = ((x * rotm[6]) >> 14) + ((y * rotm[7]) >> 14) + (rotm[8] << 14);
    out.x = (pz * cx + px * fx) / (pz >> 14);
    out.y = (pz * cy + py * fy) / (pz >> 14);
    return out;
}

void quat2eular_fixpt(quat_fixpt_t *quat, vec3_fixpt_t *eular)
{
    long long w = quat->w, x = quat->x, y = quat->y, z = quat->z;
    long long rx, ry, rz;

    rx = sllatan2((2 * (w * x - y * z)) >> 24, (w * w - x * x - y * y + z * z) >> 24);
    ry = sllasin((2 * (w * y + x * z)) >> 24);
    rz = sllatan2((2 * (w * z - x * y)) >> 24, (w * w + x * x - y * y - z * z) >> 24);
    eular->x = rx * 180 / PI_Q18;
    eular->y = ry * 180 / PI_Q18;
    eular->z = rz * 180 / PI_Q18;
}

void eular2quat_fixpt(vec3_fixpt_t *eular, quat_fixpt_t *quat)
{
    long long hx = (eular->x * PI_Q32 / 180) >> 15;
    long long hy = (eular->y * PI_Q32 / 180) >> 15;
    long long hz = (eular->z * PI_Q32 / 180) >> 15;
    long long cx = sllcos(hx) >> 4, cy = sllcos(hy) >> 4, cz = sllcos(hz) >> 4;
    long long sx = sllsin(hx) >> 4, sy = sllsin(hy) >> 4, sz = sllsin(hz) >> 4;

    quat->w = fixpt_multiply_t(cz, cy, cx, 28) - fixpt_multiply_t(sz, sy, sx, 28);
    quat->x = fixpt_multiply_t(cz, cy, sx, 28) + fixpt_multiply_t(sz, cx, sy, 28);
    quat->y = fixpt_multiply_t(cz, cx, sy, 28) - fixpt_multiply_t(sz, cy, sx, 28);
    quat->z = fixpt_multiply_t(cz, sy, sx, 28) + fixpt_multiply_t(cy, cx, sz, 28);
}
