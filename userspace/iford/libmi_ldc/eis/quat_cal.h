#ifndef _QUAT_CAL_H_
#define _QUAT_CAL_H_

/* quaternions in Q28, rotation vectors and matrices in Q14 */

#define QUAT_ONE 0x10000000

typedef struct
{
    long long w;
    long long x;
    long long y;
    long long z;
} quat_fixpt_t;

typedef struct
{
    long long x;
    long long y;
    long long z;
} vec3_fixpt_t;

typedef struct
{
    long long x;
    long long y;
} point_fixpt_t;

long long fixpt_multiply(long long a, long long b, int shift);

long long fixpt_multiply_t(long long a, long long b, long long c, int shift);

void rod2quat_fixpt(vec3_fixpt_t *rod, quat_fixpt_t *quat);

void quat2rod_fixpt(quat_fixpt_t *quat, vec3_fixpt_t *rod);

void quat2rotm_fixpt(quat_fixpt_t *quat, int *rotm);

void set_unit_quat_fixpt(quat_fixpt_t *quat);

quat_fixpt_t inv_quat_fixpt(quat_fixpt_t *quat);

quat_fixpt_t quat_multiply_fixpt(quat_fixpt_t *a, quat_fixpt_t *b);

quat_fixpt_t coord_trans_quater_slerp_fixpt(quat_fixpt_t *from, quat_fixpt_t *to, int ratio);

point_fixpt_t coord_trans_project_pt(int *intrinsic, quat_fixpt_t *quat, point_fixpt_t *pt);

void quat2eular_fixpt(quat_fixpt_t *quat, vec3_fixpt_t *eular);

void eular2quat_fixpt(vec3_fixpt_t *eular, quat_fixpt_t *quat);

#endif
