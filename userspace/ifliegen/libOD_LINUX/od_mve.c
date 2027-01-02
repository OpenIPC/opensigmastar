#include <stdlib.h>
#include <string.h>

#include "mi_ive_internal.h"
#include "od_internal.h"

#pragma GCC visibility push(hidden)

enum ive_owner
{
    IVE_OWNER_CPU = 1,
    IVE_OWNER_HW  = 2,
};

#ifdef CHIP_IFORD
#define OD_PADDING MI_IVE_PADDING_MODE_INPUT_REPLICATE
#else
#define OD_PADDING MI_IVE_PADDING_MODE_NONE
#endif

struct mve_handle
{
    MI_IVE_HANDLE ive;
};

static MI_S32 finish(MI_IVE_DstImage_t *dst, MI_S32 ret)
{
    if (!ret && dst->u16Reserved == IVE_OWNER_HW)
        od_flush_image(dst);
    return ret;
}

struct mve_handle *MI_MVE_Init(void)
{
    MI_IVE_HANDLE      ive = MI_IVE_CreateEx(OD_PADDING);
    struct mve_handle *mve;

    if (ive < MI_IVE_HANDLE_MAX || ive >= 2 * MI_IVE_HANDLE_MAX)
        return NULL;
    mve = malloc(sizeof(*mve));
    if (!mve)
    {
        MI_IVE_DestroyEx(ive);
        return NULL;
    }
    mve->ive = ive;
    return mve;
}

MI_S32 MI_MVE_Uninit(struct mve_handle *mve)
{
    MI_S32 ret;

    if (!mve)
        return MI_SUCCESS;
    ret = MI_IVE_DestroyEx(mve->ive);
    free(mve);
    return ret;
}

MI_S32 MI_MVE_AllocateImage(struct mve_handle *mve, MI_IVE_Image_t *image, MI_IVE_ImageType_e type, MI_U32 stride,
                            MI_U16 width, MI_U16 height, const char *name, int memory)
{
    return MI_IVE_AllocateImage(image, type, stride, width, height, (char *)name);
}

MI_S32 MI_MVE_FreeImage(struct mve_handle *mve, MI_IVE_Image_t *image)
{
    return image->apu8VirAddr[0] ? MI_IVE_FreeImage(image) : MI_SUCCESS;
}

MI_S32 MI_MVE_AllocateBuffer(struct mve_handle *mve, MI_IVE_MemInfo_t *buffer, MI_U32 size, const char *name,
                             int memory)
{
    return MI_IVE_AllocateBuffer(buffer, size, (char *)name);
}

MI_S32 MI_MVE_FreeBuffer(struct mve_handle *mve, MI_IVE_MemInfo_t *buffer)
{
    return buffer->pu8VirAddr ? MI_IVE_FreeBuffer(buffer) : MI_SUCCESS;
}

MI_S32 MI_MVE_Thresh(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ThreshCtrl_t *ctrl,
                     MI_BOOL instant)
{
    dst->u16Reserved = IVE_OWNER_CPU;
    return finish(dst, MI_IVE_Thresh(mve->ive, src, dst, ctrl, instant));
}

MI_S32 MI_MVE_Sub(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_IVE_SubCtrl_t *ctrl, MI_BOOL instant)
{
    return finish(dst, MI_IVE_Sub(mve->ive, src1, src2, dst, ctrl, instant));
}

MI_S32 MI_MVE_Add(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_IVE_AddCtrl_t *ctrl, MI_BOOL instant)
{
    return finish(dst, MI_IVE_Add(mve->ive, src1, src2, dst, ctrl, instant));
}

MI_S32 MI_MVE_And(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_BOOL instant)
{
    return finish(dst, MI_IVE_And(mve->ive, src1, src2, dst, instant));
}

MI_S32 MI_MVE_Or(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                 MI_BOOL instant)
{
    return finish(dst, MI_IVE_Or(mve->ive, src1, src2, dst, instant));
}

MI_S32 MI_MVE_Map(struct mve_handle *mve, MI_IVE_SrcImage_t *src, const MI_U8 *table, MI_IVE_DstImage_t *dst,
                  MI_BOOL instant)
{
    MI_IVE_SrcMemInfo_t map = {.pu8VirAddr = (MI_U8 *)table, .u32Size = MI_IVE_MAP_NUM};

    return MI_IVE_Map(mve->ive, src, &map, dst, instant);
}

MI_S32 MI_MVE_Hist(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstMemInfo_t *dst, MI_BOOL instant)
{
    return MI_IVE_Hist(mve->ive, src, dst, instant);
}

MI_S32 MI_MVE_OrdStatFilter(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                            MI_IVE_OrdStatFilter_t *ctrl, MI_BOOL instant)
{
    MI_IVE_MedianFilterCtrl_t median = {E_MI_IVE_MEDIAN_FILTER_MODE_SQUARE, MI_IVE_MEDIAN_FILTER_KERNEL_SIZE_3X3};

    if (ctrl->eMode == E_MI_IVE_ORD_STAT_FILTER_MODE_MEDIAN)
        return MI_IVE_MedianFilter(mve->ive, src, dst, &median);
    return MI_IVE_OrdStatFilter(mve->ive, src, dst, ctrl, instant);
}

MI_S32 MI_MVE_Dilate(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_DilateCtrl_t *ctrl,
                     MI_BOOL instant)
{
    return MI_IVE_Dilate(mve->ive, src, dst, ctrl, instant);
}
