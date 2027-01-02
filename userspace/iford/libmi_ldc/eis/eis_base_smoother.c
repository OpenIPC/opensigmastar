#include "eis_base_smoother.h"
#include "eis_debug.h"

void eis_base_smoother_set_boundrary(eis_base_smoother_t *smoother, int *top, int *bottom, int *right, int *left)
{
    smoother->top = top;
    smoother->bottom = bottom;
    smoother->right = right;
    smoother->left = left;
}

int eis_base_smoother_get_plan_diff(eis_base_smoother_t *smoother, quat_fixpt_t *diff)
{
    quat_fixpt_t inv = inv_quat_fixpt(&smoother->virtual_pose);

    *diff = quat_multiply_fixpt(&inv, &smoother->physical_pose);
    return MI_EIS_ERR_NONE;
}

int check_In_Rect(point_fixpt_t *pt, eis_rect_t *rect)
{
    if (pt->x > (rect->x + rect->w - 1) << 14 || pt->x < rect->x << 14)
        return 1;
    if (pt->y > (rect->y + rect->h - 1) << 14 || pt->y < rect->y << 14)
        return 1;
    return 0;
}

int eis_base_smoother_boundrary_detect(eis_base_smoother_t *smoother, quat_fixpt_t *top, quat_fixpt_t *bottom,
                                       eis_rect_t *output, eis_rect_t *limit)
{
    point_fixpt_t corner[4];
    int i;

    corner[0].x = output->x << 14;
    corner[0].y = output->y << 14;
    corner[1].x = (output->x + output->w) << 14;
    corner[1].y = output->y << 14;
    corner[2].x = (output->x + output->w) << 14;
    corner[2].y = (output->y + output->h) << 14;
    corner[3].x = output->x << 14;
    corner[3].y = (output->y + output->h) << 14;
    if (smoother->intrinsic[0] == 0 && smoother->intrinsic[4] == 0)
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Error: Null intrinsic, can't detect boundrary condition!!\n");
    for (i = 0; i < 4; i++)
    {
        corner[i] = coord_trans_project_pt(smoother->intrinsic, i < 2 ? top : bottom, &corner[i]);
        if (check_In_Rect(&corner[i], limit) == 1)
            return 1;
    }
    return 0;
}

int eis_base_smoother_get_info(int type)
{
    if (type == EIS_SMOOTHER_NON_LINEAR)
        return eis_non_linear_smoother_get_info();
    return eis_no_smoother_get_info();
}

int eis_base_smoother_init(eis_base_smoother_t *smoother, MI_EIS_ALGO_INITPARAM_t *param,
                           unsigned char *boundrary_enable, int type)
{
    int i;

    for (i = 0; i < 9; i++)
        smoother->intrinsic[i] = 0;
    smoother->in_w = param->u16InputWidth;
    smoother->in_h = param->u16InputHeight;
    smoother->out_w = param->u16OutputWidth;
    smoother->out_h = param->u16OutputHeight;
    smoother->boundrary_enable = boundrary_enable;
    smoother->get_plan_diff = eis_base_smoother_get_plan_diff;
    smoother->set_boundrary = eis_base_smoother_set_boundrary;
    if (type == EIS_SMOOTHER_NON_LINEAR)
    {
        smoother->set_boundrary = eis_non_linear_smoother_set_boundrary;
        smoother->acc_pose = eis_non_linear_smoother_acc_pose;
        smoother->boundrary_control = eis_non_linear_smoother_boundrary_control;
        smoother->update = eis_non_linear_smoother_upate;
        return eis_non_linear_smoother_init(smoother);
    }
    smoother->acc_pose = eis_no_smoother_acc_pose;
    smoother->boundrary_control = eis_no_smoother_boundrary_control;
    smoother->update = eis_no_smoother_upate;
    return eis_no_smoother_init(smoother);
}
