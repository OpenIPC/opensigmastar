#ifndef __IVE_MI_H__
#define __IVE_MI_H__

#include "ive.h"
#include "mi_ive.h"

static inline MI_IVE_Image_t ive_mi_image(const struct ive_image *img)
{
    MI_IVE_Image_t mi = {
        .eType       = (MI_IVE_ImageType_e)img->type,
        .aphyPhyAddr = {img->phys[0]},
        .apu8VirAddr = {img->virt[0]},
        .azu16Stride = {img->stride[0]},
        .u16Width    = img->width,
        .u16Height   = img->height,
        .u16Reserved = img->owner,
    };

    return mi;
}

#endif
