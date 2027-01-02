#ifndef __VG_MVE_H__
#define __VG_MVE_H__

#include "mi_common_datatype.h"
#include "mi_ive.h"

struct mve_handle;

#ifdef MVE_API_2020
typedef struct
{
    MI_IVE_ImageType_e eType;
    MI_U32             aphyPhyAddr[3];
    MI_U8 *            apu8VirAddr[3];
    MI_U16             azu16Stride[3];
    MI_U16             u16Width;
    MI_U16             u16Height;
    MI_U16             u16Reserved;
} vg_image_t;

_Static_assert(sizeof(vg_image_t) == 40, "vg_image_t");
#else
typedef MI_IVE_Image_t vg_image_t;
#endif

enum mve_memory
{
    MVE_MEMORY_HEAP,
    MVE_MEMORY_CONTIGUOUS,
};

struct mve_handle *MI_MVE_Init(void);
MI_S32             MI_MVE_Uninit(struct mve_handle *mve);
MI_S32 MI_MVE_AllocateImage(struct mve_handle *mve, vg_image_t *image, MI_IVE_ImageType_e type, MI_U32 stride,
                            MI_U16 width, MI_U16 height, const char *name, int memory);
MI_S32 MI_MVE_FreeImage(struct mve_handle *mve, vg_image_t *image);
MI_S32 MI_MVE_Integ(struct mve_handle *mve, vg_image_t *src, vg_image_t *dst, MI_IVE_IntegCtrl_t *ctrl,
                    MI_BOOL instant);
MI_S32 MI_MVE_OrdStatFilter(struct mve_handle *mve, vg_image_t *src, vg_image_t *dst,
                            MI_IVE_OrdStatFilter_t *ctrl, MI_BOOL instant);

MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Size);

#endif
