#ifndef _EIS_BASE_SMOOTHER_H_
#define _EIS_BASE_SMOOTHER_H_

#include "mi_eis_algo.h"
#include "quat_cal.h"

enum
{
    EIS_SMOOTHER_NONE = 0,
    EIS_SMOOTHER_NON_LINEAR = 1,
};

typedef struct
{
    int x;
    int y;
    int w;
    int h;
} eis_rect_t;

typedef struct eis_base_smoother_s
{
    int (*acc_pose)(struct eis_base_smoother_s *smoother, quat_fixpt_t *rotation);
    int (*get_plan_diff)(struct eis_base_smoother_s *smoother, quat_fixpt_t *diff);
    int (*update)(struct eis_base_smoother_s *smoother, int *outside, quat_fixpt_t *quats, int slice_cnt);
    int (*boundrary_control)(struct eis_base_smoother_s *smoother, quat_fixpt_t *quats, MI_EIS_ALGO_BLK_t *regions,
                             int slice_cnt);
    void (*set_boundrary)(struct eis_base_smoother_s *smoother, int *top, int *bottom, int *right, int *left);
    int intrinsic[9];
    int in_w;
    int in_h;
    int out_w;
    int out_h;
    int *top;
    int *bottom;
    int *right;
    int *left;
    unsigned char *boundrary_enable;
    int reserved;
    quat_fixpt_t virtual_pose;
    quat_fixpt_t physical_pose;
    quat_fixpt_t last_physical_pose;
} eis_base_smoother_t;

typedef struct
{
    eis_base_smoother_t base;
    quat_fixpt_t last_virtual_pose;
    quat_fixpt_t velocity;
    eis_rect_t limit;
    eis_rect_t inner_limit;
    eis_rect_t output;
    int dist;
    int max_dist;
    int alpha;
    int alpha_max;
    int alpha_min;
    int alpha_smooth;
    int reserved0;
    int reserved1;
} eis_non_linear_smoother_t;

void eis_base_smoother_set_boundrary(eis_base_smoother_t *smoother, int *top, int *bottom, int *right, int *left);

int eis_base_smoother_get_plan_diff(eis_base_smoother_t *smoother, quat_fixpt_t *diff);

int check_In_Rect(point_fixpt_t *pt, eis_rect_t *rect);

int eis_base_smoother_boundrary_detect(eis_base_smoother_t *smoother, quat_fixpt_t *top, quat_fixpt_t *bottom,
                                       eis_rect_t *output, eis_rect_t *limit);

int eis_base_smoother_get_info(int type);

int eis_base_smoother_init(eis_base_smoother_t *smoother, MI_EIS_ALGO_INITPARAM_t *param,
                           unsigned char *boundrary_enable, int type);

int eis_no_smoother_get_info(void);

int eis_no_smoother_init(eis_base_smoother_t *smoother);

int eis_no_smoother_acc_pose(eis_base_smoother_t *smoother, quat_fixpt_t *rotation);

int eis_no_smoother_boundrary_control(eis_base_smoother_t *smoother, quat_fixpt_t *quats, MI_EIS_ALGO_BLK_t *regions,
                                      int slice_cnt);

int eis_no_smoother_upate(eis_base_smoother_t *smoother, int *outside, quat_fixpt_t *quats, int slice_cnt);

int eis_non_linear_smoother_get_info(void);

int eis_non_linear_smoother_init(eis_base_smoother_t *smoother);

void eis_non_linear_smoother_set_boundrary(eis_base_smoother_t *smoother, int *top, int *bottom, int *right,
                                           int *left);

int eis_non_linear_smoother_acc_pose(eis_base_smoother_t *smoother, quat_fixpt_t *rotation);

int eis_non_linear_smoother_boundrary_control(eis_base_smoother_t *smoother, quat_fixpt_t *quats,
                                              MI_EIS_ALGO_BLK_t *regions, int slice_cnt);

int eis_non_linear_smoother_upate(eis_base_smoother_t *smoother, int *outside, quat_fixpt_t *quats, int slice_cnt);

int check_In_Polygon(point_fixpt_t *pt, point_fixpt_t *polygon);

int calculate_dist(point_fixpt_t *polygon, point_fixpt_t *pts);

int boundrary_detect_without_dist(eis_non_linear_smoother_t *smoother, quat_fixpt_t *top, quat_fixpt_t *bottom);

int boundrary_detect_dist(eis_non_linear_smoother_t *smoother, quat_fixpt_t *top, quat_fixpt_t *bottom, int *dist);

quat_fixpt_t boundrary_iter_slerp(eis_non_linear_smoother_t *smoother, quat_fixpt_t *from, quat_fixpt_t *to);

void cliping_zrot(eis_non_linear_smoother_t *smoother);

#endif
