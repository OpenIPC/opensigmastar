#include <stddef.h>

#include "ive_mi.h"
#include "mi_ive_internal.h"

_Static_assert(IVE_IMAGE_U8C1 == (int)E_MI_IVE_IMAGE_TYPE_U8C1 && IVE_IMAGE_U16C1 == (int)E_MI_IVE_IMAGE_TYPE_U16C1,
               "image types");
_Static_assert(sizeof(struct ive_ccl_result) == sizeof(MI_IVE_CcBlob_t)
                   && offsetof(struct ive_ccl_result, count) == offsetof(MI_IVE_CcBlob_t, u8RegionNum)
                   && offsetof(struct ive_ccl_result, blob) == offsetof(MI_IVE_CcBlob_t, astRegion),
               "ive_ccl_result");

int ive_thresh(struct ive_handle *ive, struct ive_image *src, struct ive_image *dst, const struct ive_thresh_ctrl *ctrl)
{
    MI_IVE_ThreshCtrl_t thresh = {(MI_IVE_ThreshMode_e)ctrl->mode, ctrl->low, ctrl->high, ctrl->min, ctrl->mid,
                                  ctrl->max};
    MI_IVE_Image_t      in = ive_mi_image(src), out = ive_mi_image(dst);
    int                 ret = MI_IVE_Thresh(ive->fd, &in, &out, &thresh, TRUE);

    dst->owner = out.u16Reserved;
    return ret;
}

int ive_add(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst,
            const struct ive_add_ctrl *ctrl)
{
    MI_IVE_Image_t a = ive_mi_image(src1), b = ive_mi_image(src2), out = ive_mi_image(dst);
    int            ret;

    if (ctrl->mode == IVE_ADD_TRUNCATING_UP)
    {
        MI_IVE_AddExCtrl_t add = {E_MI_IVE_ADD_EX_MODE_CONDITION, ctrl->x, ctrl->y};

        ret = MI_IVE_AddEx(ive->fd, &a, &b, &out, &add, TRUE);
    }
    else
    {
        MI_IVE_AddCtrl_t add = {ctrl->mode == IVE_ADD_ROUNDING ? E_MI_IVE_ADD_MODE_ROUNDING : E_MI_IVE_ADD_MOD_CLIPPING,
                                ctrl->x, ctrl->y};

        ret = MI_IVE_Add(ive->fd, &a, &b, &out, &add, TRUE);
    }
    dst->owner = out.u16Reserved;
    return ret;
}

int ive_sub(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst,
            const struct ive_sub_ctrl *ctrl)
{
    MI_IVE_SubCtrl_t sub = {(MI_IVE_SubMode_e)ctrl->mode};
    MI_IVE_Image_t   a = ive_mi_image(src1), b = ive_mi_image(src2), out = ive_mi_image(dst);
    int              ret = MI_IVE_Sub(ive->fd, &a, &b, &out, &sub, TRUE);

    dst->owner = out.u16Reserved;
    return ret;
}

int ive_and(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst)
{
    MI_IVE_Image_t a = ive_mi_image(src1), b = ive_mi_image(src2), out = ive_mi_image(dst);
    int            ret = MI_IVE_And(ive->fd, &a, &b, &out, TRUE);

    dst->owner = out.u16Reserved;
    return ret;
}

int ive_or(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst)
{
    MI_IVE_Image_t a = ive_mi_image(src1), b = ive_mi_image(src2), out = ive_mi_image(dst);
    int            ret = MI_IVE_Or(ive->fd, &a, &b, &out, TRUE);

    dst->owner = out.u16Reserved;
    return ret;
}

int ive_sad(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *sad,
            struct ive_image *thresh, const struct ive_sad_ctrl *ctrl)
{
    static const MI_IVE_SadOutCtrl_e out_ctrl[] = {
        [IVE_SAD_OUT_16BIT_BOTH] = E_MI_IVE_SAD_OUT_CTRL_16BIT_BOTH,
        [IVE_SAD_OUT_8BIT_BOTH]  = E_MI_IVE_SAD_OUT_CTRL_8BIT_BOTH,
        [IVE_SAD_OUT_16BIT_SAD]  = E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD,
        [IVE_SAD_OUT_8BIT_SAD]   = E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD,
    };
    MI_IVE_SadCtrl_t mi = {(MI_IVE_SadMode_e)ctrl->block, out_ctrl[ctrl->out], ctrl->thresh, ctrl->min, ctrl->max};
    MI_IVE_Image_t   a = ive_mi_image(src1), b = ive_mi_image(src2);
    MI_IVE_Image_t   sums = ive_mi_image(sad), levels = ive_mi_image(thresh);
    int              ret;

    a.u16Width = b.u16Width = sad->width << (ctrl->block + 2);
    a.u16Height = b.u16Height = sad->height << (ctrl->block + 2);
    ret                       = MI_IVE_Sad(ive->fd, &a, &b, &sums, &levels, &mi, TRUE);
    sad->owner                = sums.u16Reserved;
    thresh->owner             = levels.u16Reserved;
    return ret;
}

int ive_ccl(struct ive_handle *ive, struct ive_image *img, struct ive_ccl_result *result,
            const struct ive_ccl_ctrl *ctrl)
{
    MI_IVE_CclCtrl_t    ccl  = {ctrl->init_area, ctrl->area_step, E_MI_IVE_CCL_MODE_8C};
    MI_IVE_DstMemInfo_t blob = {.pu8VirAddr = (MI_U8 *)result, .u32Size = sizeof(*result)};
    MI_IVE_Image_t      map  = ive_mi_image(img);
    int                 ret  = MI_IVE_Ccl(ive->fd, &map, &blob, &ccl, TRUE);

    img->owner = map.u16Reserved;
    return ret;
}
