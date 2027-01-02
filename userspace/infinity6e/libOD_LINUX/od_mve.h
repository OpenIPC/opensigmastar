#ifndef __OD_MVE_H__
#define __OD_MVE_H__

#include "mi_common_datatype.h"
#include "mi_ive.h"

struct mve_handle;

#define MVE_PADDING_ZERO 3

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
} od_image_t;

typedef struct
{
    MI_U32 phyPhyAddr;
    MI_U8 *pu8VirAddr;
    MI_U32 u32Size;
} od_memory_t;

_Static_assert(sizeof(od_image_t) == 40, "od_image_t");
_Static_assert(sizeof(od_memory_t) == 12, "od_memory_t");
#else
typedef MI_IVE_Image_t   od_image_t;
typedef MI_IVE_MemInfo_t od_memory_t;
#endif

enum mve_memory
{
    MVE_MEMORY_HEAP,
    MVE_MEMORY_CONTIGUOUS,
#ifdef MVE_API_2020
    OD_MEMORY = MVE_MEMORY_HEAP,
#else
    OD_MEMORY = MVE_MEMORY_CONTIGUOUS,
#endif
};

struct mve_handle *MI_MVE_Init(void);
MI_S32             MI_MVE_Uninit(struct mve_handle *mve);
MI_S32             MI_MVE_ConfigPadding(struct mve_handle *mve, int mode);
MI_S32 MI_MVE_AllocateImage(struct mve_handle *mve, od_image_t *image, MI_IVE_ImageType_e type, MI_U32 stride,
                            MI_U16 width, MI_U16 height, const char *name, int memory);
MI_S32 MI_MVE_FreeImage(struct mve_handle *mve, od_image_t *image);
MI_S32 MI_MVE_AllocateBuffer(struct mve_handle *mve, od_memory_t *buffer, MI_U32 size, const char *name,
                             int memory);
MI_S32 MI_MVE_FreeBuffer(struct mve_handle *mve, od_memory_t *buffer);

MI_S32 MI_MVE_Thresh(struct mve_handle *mve, od_image_t *src, od_image_t *dst, MI_IVE_ThreshCtrl_t *ctrl,
                     MI_BOOL instant);
MI_S32 MI_MVE_Sub(struct mve_handle *mve, od_image_t *src1, od_image_t *src2, od_image_t *dst,
                  MI_IVE_SubCtrl_t *ctrl, MI_BOOL instant);
MI_S32 MI_MVE_Add(struct mve_handle *mve, od_image_t *src1, od_image_t *src2, od_image_t *dst,
                  MI_IVE_AddCtrl_t *ctrl, MI_BOOL instant);
MI_S32 MI_MVE_And(struct mve_handle *mve, od_image_t *src1, od_image_t *src2, od_image_t *dst,
                  MI_BOOL instant);
MI_S32 MI_MVE_Or(struct mve_handle *mve, od_image_t *src1, od_image_t *src2, od_image_t *dst,
                 MI_BOOL instant);
MI_S32 MI_MVE_Map(struct mve_handle *mve, od_image_t *src, const MI_U8 *table, od_image_t *dst,
                  MI_BOOL instant);
MI_S32 MI_MVE_Hist(struct mve_handle *mve, od_image_t *src, od_memory_t *dst, MI_BOOL instant);
MI_S32 MI_MVE_OrdStatFilter(struct mve_handle *mve, od_image_t *src, od_image_t *dst,
                            MI_IVE_OrdStatFilter_t *ctrl, MI_BOOL instant);
MI_S32 MI_MVE_Dilate(struct mve_handle *mve, od_image_t *src, od_image_t *dst, MI_IVE_DilateCtrl_t *ctrl,
                     MI_BOOL instant);

MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Size);

#endif
