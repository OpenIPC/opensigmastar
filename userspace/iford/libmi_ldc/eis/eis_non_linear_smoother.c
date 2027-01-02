#include <stdlib.h>
#include "eis_base_smoother.h"
#include "eis_debug.h"
#include "math-sll.h"

#define MAX(a, b)        ((a) > (b) ? (a) : (b))
#define MIN(a, b)        ((a) < (b) ? (a) : (b))
#define CLAMP(v, lo, hi) MAX(MIN(v, hi), lo)

/* 5 degrees in Q14 */
#define EIS_MAX_ROLL 0x14000

static long long cross_fixpt(point_fixpt_t *pt, point_fixpt_t *a, point_fixpt_t *b)
{
    return (((pt->y - a->y) * (b->x - a->x)) >> 14) - (((pt->x - a->x) * (b->y - a->y)) >> 14);
}

int check_In_Polygon(point_fixpt_t *pt, point_fixpt_t *polygon)
{
    long long c0 = cross_fixpt(pt, &polygon[0], &polygon[1]);
    long long c1 = cross_fixpt(pt, &polygon[1], &polygon[2]);
    long long c2 = cross_fixpt(pt, &polygon[2], &polygon[3]);
    long long c3 = cross_fixpt(pt, &polygon[3], &polygon[0]);

    if ((c0 > 0 && c1 > 0 && c2 > 0 && c3 > 0) || (c0 < 0 && c1 < 0 && c2 < 0 && c3 < 0))
        return 0;
    return 1;
}

static int line_dist(point_fixpt_t *a, point_fixpt_t *b, point_fixpt_t *pt)
{
    long long slope;
    int dist;

    if (b->x == a->x)
        return abs((int)(a->x - pt->x));
    slope = ((b->y - a->y) << 14) / (b->x - a->x);
    dist = abs((int)(slope * pt->x - pt->y + (a->y - ((slope * a->x) >> 14))));
    return dist / (sllsqrt((slope * slope + QUAT_ONE) << 4) >> 18);
}

int calculate_dist(point_fixpt_t *polygon, point_fixpt_t *pts)
{
    int min = 0x7fffffff;
    int i, prev, next, cur;

    for (i = 0; i < 4; i++)
    {
        prev = line_dist(&polygon[i], &polygon[i == 0 ? 3 : i - 1], &pts[i]);
        next = line_dist(&polygon[i], &polygon[i == 3 ? 0 : i + 1], &pts[i]);
        cur = MIN(prev, next);
        min = MIN(min, cur);
    }
    return min;
}

static int boundrary_project(eis_non_linear_smoother_t *smoother, quat_fixpt_t *top, quat_fixpt_t *bottom,
                             point_fixpt_t *polygon, point_fixpt_t *corner)
{
    eis_base_smoother_t *base = &smoother->base;
    int i, outside = 0;

    polygon[0].x = *base->left << 14;
    polygon[0].y = *base->top << 14;
    polygon[1].x = *base->right << 14;
    polygon[1].y = *base->top << 14;
    polygon[2].x = *base->right << 14;
    polygon[2].y = *base->bottom << 14;
    polygon[3].x = *base->left << 14;
    polygon[3].y = *base->bottom << 14;
    corner[0].x = smoother->output.x << 14;
    corner[0].y = smoother->output.y << 14;
    corner[1].x = corner[0].x + ((smoother->output.w - 1) << 14);
    corner[1].y = corner[0].y;
    corner[2].x = corner[1].x;
    corner[2].y = corner[0].y + ((smoother->output.h - 1) << 14);
    corner[3].x = corner[0].x;
    corner[3].y = corner[2].y;
    if (base->intrinsic[0] == 0 && base->intrinsic[4] == 0)
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Error: Null intrinsic, can't detect boundrary condition!!\n");
    for (i = 0; i < 4; i++)
        polygon[i] = coord_trans_project_pt(base->intrinsic, i < 2 ? top : bottom, &polygon[i]);
    for (i = 0; i < 4; i++)
        outside |= check_In_Polygon(&corner[i], polygon);
    return outside;
}

int boundrary_detect_without_dist(eis_non_linear_smoother_t *smoother, quat_fixpt_t *top, quat_fixpt_t *bottom)
{
    point_fixpt_t polygon[4], corner[4];

    return boundrary_project(smoother, top, bottom, polygon, corner);
}

int boundrary_detect_dist(eis_non_linear_smoother_t *smoother, quat_fixpt_t *top, quat_fixpt_t *bottom, int *dist)
{
    point_fixpt_t polygon[4], corner[4];
    int outside = boundrary_project(smoother, top, bottom, polygon, corner);

    *dist = calculate_dist(polygon, corner);
    return outside;
}

quat_fixpt_t boundrary_iter_slerp(eis_non_linear_smoother_t *smoother, quat_fixpt_t *from, quat_fixpt_t *to)
{
    quat_fixpt_t best = *from, cur;
    int low = 0, high = 0x4000, mid, i;

    for (i = 0; i < 4; i++)
    {
        mid = (low + high) >> 1;
        cur = coord_trans_quater_slerp_fixpt(from, to, mid);
        if (boundrary_detect_without_dist(smoother, &cur, &cur) == 1)
            high = mid;
        else
        {
            low = mid;
            best = cur;
        }
    }
    return best;
}

void cliping_zrot(eis_non_linear_smoother_t *smoother)
{
    eis_base_smoother_t *base = &smoother->base;
    quat_fixpt_t diff, inv;
    vec3_fixpt_t eular;

    base->get_plan_diff(base, &diff);
    quat2eular_fixpt(&diff, &eular);
    if (abs((int)eular.z) > EIS_MAX_ROLL)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "Z eular clipping\n");
        eular.z = eular.z > EIS_MAX_ROLL ? EIS_MAX_ROLL : -EIS_MAX_ROLL;
        eular2quat_fixpt(&eular, &diff);
        inv = inv_quat_fixpt(&diff);
        base->virtual_pose = quat_multiply_fixpt(&base->physical_pose, &inv);
    }
}

int eis_non_linear_smoother_get_info(void)
{
    return sizeof(eis_non_linear_smoother_t);
}

int eis_non_linear_smoother_init(eis_base_smoother_t *smoother)
{
    eis_non_linear_smoother_t *self = (eis_non_linear_smoother_t *)smoother;

    set_unit_quat_fixpt(&smoother->virtual_pose);
    set_unit_quat_fixpt(&smoother->physical_pose);
    set_unit_quat_fixpt(&smoother->last_physical_pose);
    set_unit_quat_fixpt(&self->last_virtual_pose);
    set_unit_quat_fixpt(&self->velocity);
    self->alpha = 0x3999;
    self->alpha_max = 0x3ae1;
    self->alpha_min = 0x2ccd;
    self->alpha_smooth = 0x3ccd;
    self->reserved0 = 0x4000;
    self->dist = 0;
    self->max_dist = (sllsqrt(int2sll(smoother->in_w * smoother->in_w + smoother->in_h * smoother->in_h))
                      - sllsqrt(int2sll(smoother->out_w * smoother->out_w + smoother->out_h * smoother->out_h)))
                     >> 32;
    self->output.x = (smoother->in_w - smoother->out_w) >> 1;
    self->output.y = (smoother->in_h - smoother->out_h) >> 1;
    self->output.w = smoother->out_w;
    self->output.h = smoother->out_h;
    return MI_EIS_ERR_NONE;
}

void eis_non_linear_smoother_set_boundrary(eis_base_smoother_t *smoother, int *top, int *bottom, int *right,
                                           int *left)
{
    eis_non_linear_smoother_t *self = (eis_non_linear_smoother_t *)smoother;
    int w = smoother->in_w, h = smoother->in_h;

    smoother->top = top;
    smoother->bottom = bottom;
    smoother->right = right;
    smoother->left = left;
    self->limit.x = *left;
    self->limit.y = *top;
    self->limit.w = *right - *left + 1;
    self->limit.h = *bottom - *top + 1;
    if (*left != 0 && *top != 0)
    {
        w = *right - *left + 1;
        h = *bottom - *top + 1;
    }
    self->inner_limit.w = ((long long)w * 0x3666) >> 14;
    self->inner_limit.h = ((long long)h * 0x3666) >> 14;
    self->inner_limit.x = (smoother->in_w - self->inner_limit.w) >> 1;
    self->inner_limit.y = (smoother->in_h - self->inner_limit.h) >> 1;
}

int eis_non_linear_smoother_acc_pose(eis_base_smoother_t *smoother, quat_fixpt_t *rotation)
{
    eis_non_linear_smoother_t *self = (eis_non_linear_smoother_t *)smoother;
    quat_fixpt_t *phy = &smoother->physical_pose, *vir = &smoother->virtual_pose, *vel = &self->last_virtual_pose;

    *phy = coord_trans_quater_slerp_fixpt(vir, phy, 0x3f5c);
    *phy = quat_multiply_fixpt(phy, rotation);
    *vir = quat_multiply_fixpt(&self->last_virtual_pose, &self->velocity);
    cliping_zrot(self);
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "physical pose quat : %lld, %lld, %lld, %lld\n", phy->w, phy->x, phy->y,
            phy->z);
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "virtual pose quat : %lld, %lld, %lld, %lld\n", vir->w, vir->x, vir->y,
            vir->z);
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "virtual velocity quat : %lld, %lld, %lld, %lld\n", vel->w, vel->x, vel->y,
            vel->z);
    return MI_EIS_ERR_NONE;
}

int eis_non_linear_smoother_boundrary_control(eis_base_smoother_t *smoother, quat_fixpt_t *quats,
                                              MI_EIS_ALGO_BLK_t *regions, int slice_cnt)
{
    eis_non_linear_smoother_t *self = (eis_non_linear_smoother_t *)smoother;
    quat_fixpt_t top = quats[0], bottom = quats[slice_cnt];
    quat_fixpt_t inv, diff, prev, step;
    int outside, dist, i;

    boundrary_detect_dist(self, &top, &bottom, &dist);
    self->dist = dist;
    if (*smoother->boundrary_enable == 0)
        return 0;

    inv = inv_quat_fixpt(&self->last_virtual_pose);
    diff = quat_multiply_fixpt(&inv, &smoother->last_physical_pose);
    outside = boundrary_detect_without_dist(self, &top, &top);
    if (outside == 1)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "Boundrary control\n");
        diff = boundrary_iter_slerp(self, &diff, &top);
        inv = inv_quat_fixpt(&diff);
        smoother->virtual_pose = quat_multiply_fixpt(&smoother->physical_pose, &inv);
        quats[0] = diff;
        prev = top;
        for (i = 1; i <= slice_cnt; i++)
        {
            step = inv_quat_fixpt(&prev);
            step = quat_multiply_fixpt(&step, &quats[i]);
            prev = quats[i];
            quats[i] = quat_multiply_fixpt(&quats[i - 1], &step);
        }
    }

    top = inv_quat_fixpt(&quats[0]);
    for (i = slice_cnt; i >= 0; i--)
    {
        bottom = inv_quat_fixpt(&quats[i]);
        if (eis_base_smoother_boundrary_detect(smoother, &top, &bottom, &self->output, &self->limit) == 0)
            break;
    }
    i = MAX(i, 0);
    if (i != slice_cnt)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "Average slerp occur in slice: %d\n", i);
        prev = quats[i];
        for (i = 0; i <= slice_cnt; i++)
            quats[i] = coord_trans_quater_slerp_fixpt(&quats[0], &prev, (i << 14) / (slice_cnt + 1));
    }
    return outside;
}

int eis_non_linear_smoother_upate(eis_base_smoother_t *smoother, int *outside, quat_fixpt_t *quats, int slice_cnt)
{
    eis_non_linear_smoother_t *self = (eis_non_linear_smoother_t *)smoother;
    quat_fixpt_t unit, diff, inv, rotation, velocity;
    int ratio;

    set_unit_quat_fixpt(&unit);
    diff = quats[0];
    if (*outside == 1)
        smoother->get_plan_diff(smoother, &diff);
    inv = inv_quat_fixpt(&diff);
    if (eis_base_smoother_boundrary_detect(smoother, &inv, &inv, &self->output, &self->inner_limit) == 0)
        velocity = coord_trans_quater_slerp_fixpt(&unit, &self->velocity, 0x666);
    else
    {
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "Outter condition !\n");
        inv = inv_quat_fixpt(&smoother->last_physical_pose);
        rotation = quat_multiply_fixpt(&inv, &smoother->physical_pose);
        velocity = coord_trans_quater_slerp_fixpt(&rotation, &self->velocity, self->alpha);
        ratio = self->dist / self->max_dist;
        ratio = CLAMP(ratio, 0, 0x4000);
        self->alpha = ((self->alpha * self->alpha_smooth) >> 14)
                      + (((0x4000 - self->alpha_smooth)
                          * (((self->alpha_max * ratio) >> 14) + ((self->alpha_min * (0x4000 - ratio)) >> 14)))
                         >> 14);
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "Alpha ratio: %d, alpha: %d\n", ratio, self->alpha);
    }
    smoother->last_physical_pose = smoother->physical_pose;
    self->last_virtual_pose = smoother->virtual_pose;
    self->velocity = velocity;
    return MI_EIS_ERR_NONE;
}
