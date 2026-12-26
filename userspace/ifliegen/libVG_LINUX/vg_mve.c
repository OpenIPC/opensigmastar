#include <stdlib.h>
#include <string.h>

#include "mi_ive_internal.h"
#include "vg_internal.h"

#pragma GCC visibility push(hidden)

struct mve_handle
{
    MI_IVE_HANDLE ive;
};

struct mve_handle *MI_MVE_Init(void)
{
    MI_IVE_HANDLE      ive = MI_IVE_CreateEx(MI_IVE_PADDING_MODE_NONE);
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

static int pixel_bytes(MI_IVE_ImageType_e type)
{
    switch (type)
    {
        case E_MI_IVE_IMAGE_TYPE_U16C1:
            return 2;
        case E_MI_IVE_IMAGE_TYPE_U32C1:
            return 4;
        case E_MI_IVE_IMAGE_TYPE_U64C1:
            return 8;
        default:
            return 1;
    }
}

MI_S32 MI_MVE_AllocateImage(struct mve_handle *mve, MI_IVE_Image_t *image, MI_IVE_ImageType_e type, MI_U32 stride,
                            MI_U16 width, MI_U16 height, const char *name, int memory)
{
    if (memory == MVE_MEMORY_CONTIGUOUS)
        return MI_IVE_AllocateImage(image, type, stride, width, height, (char *)name);

    memset(image, 0, sizeof(*image));
    image->eType          = type;
    image->azu16Stride[0] = stride;
    image->u16Width       = width;
    image->u16Height      = height;
    image->apu8VirAddr[0] = malloc(stride * height * pixel_bytes(type));
    return image->apu8VirAddr[0] ? MI_SUCCESS : MI_IVE_ERR_NOMEM;
}

MI_S32 MI_MVE_FreeImage(struct mve_handle *mve, MI_IVE_Image_t *image)
{
    if (image->aphyPhyAddr[0])
        return MI_IVE_FreeImage(image);
    free(image->apu8VirAddr[0]);
    memset(image, 0, sizeof(*image));
    return MI_SUCCESS;
}

MI_S32 MI_MVE_Integ(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_IntegCtrl_t *ctrl,
                    MI_BOOL instant)
{
    return MI_IVE_Integ(mve->ive, src, dst, ctrl, instant);
}

MI_S32 MI_MVE_OrdStatFilter(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                            MI_IVE_OrdStatFilter_t *ctrl, MI_BOOL instant)
{
    return MI_IVE_OrdStatFilter(mve->ive, src, dst, ctrl, instant);
}
