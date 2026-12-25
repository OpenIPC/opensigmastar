#ifndef _MVE_ENGINE_H_
#define _MVE_ENGINE_H_

#include <stdint.h>
#include <stdio.h>

#include "mve.h"

#define MVE_WORK_SIZE      4096
#define MVE_MAP_SIZE       256
#define MVE_HISTOGRAM_SIZE 1024
#define MVE_IMAGE_PLANES   3
#define MVE_CONTIGUOUS     1

#define MVE_LOG(fmt, ...) printf("[ALGO_MSG_ERR] " fmt "\n", ##__VA_ARGS__)

MI_S32 MI_SYS_MMA_Alloc(MI_U16 u16SocId, MI_U8 *pstMMAHeapName, MI_U32 u32BlkSize, MI_PHY *phyAddr);
MI_S32 MI_SYS_MMA_Free(MI_U16 u16SocId, MI_PHY phyAddr);
MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);
MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Size);

int mve_image_planes(const MI_IVE_Image_t *image);

static inline int mve_same_size(const MI_IVE_Image_t *a, const MI_IVE_Image_t *b)
{
    return a->u16Width == b->u16Width && a->u16Height == b->u16Height;
}

MI_S32 mve_engine_open(struct mve_handle *mve);
void mve_engine_close(struct mve_handle *mve);
MI_S32 mve_engine_filter(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_FilterCtrl_t *ctrl);
MI_S32 mve_engine_csc(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_CscCtrl_t *ctrl);
MI_S32 mve_engine_filter_and_csc(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                                 const MI_IVE_FilterAndCscCtrl_t *ctrl);
MI_S32 mve_engine_sobel(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *hor, MI_IVE_Image_t *ver,
                        const MI_IVE_SobelCtrl_t *ctrl);
MI_S32 mve_engine_mag_and_ang(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *mag, MI_IVE_Image_t *ang,
                              const MI_IVE_MagAndAngCtrl_t *ctrl);
MI_S32 mve_engine_ord_stat_filter(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                                  const MI_IVE_OrdStatFilter_t *ctrl);
MI_S32 mve_engine_bernsen(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                          const MVE_IVE_BernsenCtrl_t *ctrl);
MI_S32 mve_engine_dilate(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_DilateCtrl_t *ctrl);
MI_S32 mve_engine_erode(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_ErodeCtrl_t *ctrl);
MI_S32 mve_engine_thresh(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_ThreshCtrl_t *ctrl);
MI_S32 mve_engine_thresh_s16(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                             const MI_IVE_ThreshS16Ctrl_t *ctrl);
MI_S32 mve_engine_thresh_u16(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                             const MI_IVE_ThreshU16Ctrl_t *ctrl);
MI_S32 mve_engine_and(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst);
MI_S32 mve_engine_or(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst);
MI_S32 mve_engine_xor(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst);
MI_S32 mve_engine_add(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst,
                      const MI_IVE_AddCtrl_t *ctrl);
MI_S32 mve_engine_sub(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst,
                      const MI_IVE_SubCtrl_t *ctrl);
MI_S32 mve_engine_16bit_to_8bit(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst,
                                const MI_IVE_16bitTo8BitCtrl_t *ctrl);
MI_S32 mve_engine_map(struct mve_handle *mve, MI_IVE_Image_t *src, const MI_U8 *table, MI_IVE_Image_t *dst);
MI_S32 mve_engine_hist(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_MemInfo_t *dst);
MI_S32 mve_engine_integ(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *dst, const MI_IVE_IntegCtrl_t *ctrl);
MI_S32 mve_engine_sad(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *sad,
                      MI_IVE_Image_t *thresh, const MI_IVE_SadCtrl_t *ctrl);
MI_S32 mve_engine_ncc(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2,
                      MI_IVE_NccDstMem_t *result);
MI_S32 mve_engine_lbp(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst,
                      const MI_IVE_LbpCtrrl_t *ctrl);
MI_S32 mve_engine_bat(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_MemInfo_t *hor, MI_IVE_MemInfo_t *ver,
                      const MVE_IVE_BatCtrl_t *ctrl);
MI_S32 mve_engine_adp_thresh(struct mve_handle *mve, MI_IVE_Image_t *src, MI_IVE_Image_t *integ, MI_IVE_Image_t *dst,
                             const MVE_IVE_AdpThreshCtrl_t *ctrl);
MI_S32 mve_engine_matrix_transform(struct mve_handle *mve, MI_IVE_Image_t *const src[MVE_IMAGE_PLANES],
                                   MI_IVE_Image_t *const dst[MVE_IMAGE_PLANES], const MI_IVE_MatrTranfCtrl_t *ctrl);
MI_S32 mve_engine_image_dot(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2, MI_IVE_Image_t *dst);
MI_S32 mve_engine_alpha_blending(struct mve_handle *mve, MI_IVE_Image_t *src1, MI_IVE_Image_t *src2,
                                 MI_IVE_Image_t *alpha, MI_IVE_Image_t *dst);

#endif
