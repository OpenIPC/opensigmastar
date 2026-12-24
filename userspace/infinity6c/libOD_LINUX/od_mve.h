#ifndef __OD_MVE_H__
#define __OD_MVE_H__

#include "mi_common_datatype.h"
#include "mi_ive.h"

struct mve_handle;

enum mve_memory
{
    MVE_MEMORY_HEAP,
    MVE_MEMORY_CONTIGUOUS,
};

struct mve_handle *MI_MVE_Init(void);
MI_S32             MI_MVE_Uninit(struct mve_handle *mve);
MI_S32 MI_MVE_AllocateImage(struct mve_handle *mve, MI_IVE_Image_t *image, MI_IVE_ImageType_e type, MI_U32 stride,
                            MI_U16 width, MI_U16 height, const char *name, int memory);
MI_S32 MI_MVE_FreeImage(struct mve_handle *mve, MI_IVE_Image_t *image);
MI_S32 MI_MVE_AllocateBuffer(struct mve_handle *mve, MI_IVE_MemInfo_t *buffer, MI_U32 size, const char *name,
                             int memory);
MI_S32 MI_MVE_FreeBuffer(struct mve_handle *mve, MI_IVE_MemInfo_t *buffer);

MI_S32 MI_MVE_Thresh(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ThreshCtrl_t *ctrl,
                     MI_BOOL instant);
MI_S32 MI_MVE_Sub(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_IVE_SubCtrl_t *ctrl, MI_BOOL instant);
MI_S32 MI_MVE_Add(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_IVE_AddCtrl_t *ctrl, MI_BOOL instant);
MI_S32 MI_MVE_And(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                  MI_BOOL instant);
MI_S32 MI_MVE_Or(struct mve_handle *mve, MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                 MI_BOOL instant);
MI_S32 MI_MVE_Map(struct mve_handle *mve, MI_IVE_SrcImage_t *src, const MI_U8 *table, MI_IVE_DstImage_t *dst,
                  MI_BOOL instant);
MI_S32 MI_MVE_Hist(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstMemInfo_t *dst, MI_BOOL instant);
MI_S32 MI_MVE_OrdStatFilter(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst,
                            MI_IVE_OrdStatFilter_t *ctrl, MI_BOOL instant);
MI_S32 MI_MVE_Dilate(struct mve_handle *mve, MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_DilateCtrl_t *ctrl,
                     MI_BOOL instant);

MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Size);

#endif
