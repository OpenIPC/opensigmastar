#include "eis_base_smoother.h"
#include "eis_debug.h"

int eis_no_smoother_get_info(void)
{
    return sizeof(eis_base_smoother_t);
}

int eis_no_smoother_init(eis_base_smoother_t *smoother)
{
    set_unit_quat_fixpt(&smoother->virtual_pose);
    set_unit_quat_fixpt(&smoother->physical_pose);
    return MI_EIS_ERR_NONE;
}

int eis_no_smoother_acc_pose(eis_base_smoother_t *smoother, quat_fixpt_t *rotation)
{
    quat_fixpt_t *phy = &smoother->physical_pose, *vir = &smoother->virtual_pose;

    *phy = coord_trans_quater_slerp_fixpt(vir, phy, 0x3f5c);
    *phy = quat_multiply_fixpt(phy, rotation);
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "physical pose quat : %lld, %lld, %lld, %lld\n", phy->w, phy->x, phy->y,
            phy->z);
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "virtual pose quat : %lld, %lld, %lld, %lld\n", vir->w, vir->x, vir->y,
            vir->z);
    return MI_EIS_ERR_NONE;
}

int eis_no_smoother_boundrary_control(eis_base_smoother_t *smoother, quat_fixpt_t *quats, MI_EIS_ALGO_BLK_t *regions,
                                      int slice_cnt)
{
    eis_rect_t output, limit;
    quat_fixpt_t top, bottom, diff, inv;
    int outside, i;

    if (*smoother->boundrary_enable == 0)
        return 0;
    output.x = (smoother->in_w - smoother->out_w) >> 1;
    output.y = (smoother->in_h - smoother->out_h) >> 1;
    output.w = smoother->out_w;
    output.h = smoother->out_h;
    limit.x = *smoother->left;
    limit.y = *smoother->top;
    limit.w = *smoother->right - *smoother->left + 1;
    limit.h = *smoother->bottom - *smoother->top + 1;
    top = inv_quat_fixpt(&quats[0]);
    outside = eis_base_smoother_boundrary_detect(smoother, &top, &top, &output, &limit);
    for (i = 0; i < slice_cnt; i++)
    {
        output.x = regions[i].s32x + ((smoother->in_w - smoother->out_w) >> 1);
        output.y = regions[i].s32y + ((smoother->in_h - smoother->out_h) >> 1);
        output.w = regions[i].s32w;
        output.h = regions[i].s32h;
        top = inv_quat_fixpt(&quats[i]);
        bottom = inv_quat_fixpt(&quats[i + 1]);
        outside |= eis_base_smoother_boundrary_detect(smoother, &top, &bottom, &output, &limit);
    }
    if (outside == 1)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_SMOOTHER, "Boundrary control\n");
        inv = inv_quat_fixpt(&smoother->virtual_pose);
        diff = quat_multiply_fixpt(&inv, &smoother->last_physical_pose);
        inv = inv_quat_fixpt(&diff);
        smoother->virtual_pose = quat_multiply_fixpt(&smoother->physical_pose, &inv);
        for (i = 0; i <= slice_cnt; i++)
            quats[i] = diff;
    }
    smoother->last_physical_pose = smoother->physical_pose;
    return outside;
}

int eis_no_smoother_upate(eis_base_smoother_t *smoother, int *outside, quat_fixpt_t *quats, int slice_cnt)
{
    return MI_EIS_ERR_NONE;
}
