#ifndef MVE_H
#define MVE_H

#include "mi_mve.h"
#include "mte_common.h"
#include "mdrv_ive_io_st.h"

#pragma GCC visibility push(hidden)

#define MVE_MASK_WIDTH 5
#define MVE_MASK_SIZE (MVE_MASK_WIDTH * MVE_MASK_WIDTH)
#define MVE_ALIGN4(size) (((size) + 3) & ~3u)

struct buffer_link
{
    struct buffer_link *next;
    struct buffer_link *prev;
};

struct mve
{
    int width;
    int height;
    U32 work_size;
    U8 *work;
    U32 gmm_size;
    struct gmm *gmm;
    int cores;
    struct klt *klt;
    int ive_fd;
    int msys_fd;
    int mem_fd;
    int busy;
    struct buffer_link buffers;
    struct profile profile;
};

int mve_enter(struct mve *mve, const char *function);
MI_RET mve_fail(struct mve *mve, const char *function, MI_RET ret);
int mve_work_buffer(struct mve *mve, U32 size);
int mve_same_size(const MVE_IMAGE_S *a, const MVE_IMAGE_S *b);
U32 mve_stride_bytes(const MVE_IMAGE_S *image);
int mve_row_gap(const MVE_IMAGE_S *image);

void mve_klt_free(struct mve *mve);

MI_RET mve_border(MVE_IMAGE_S *image, int size);

int mve_ive_can_use(const MVE_IMAGE_S *image);
MI_RET mve_ive_wait(struct mve *mve, int timeout);

MI_RET mve_ive_filter(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_FILTER_CTRL_S *ctrl);
MI_RET mve_ive_filter_csc(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_FILTER_AND_CSC_CTRL_S *ctrl);
MI_RET mve_ive_csc(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_CSC_CTRL_S *ctrl);
MI_RET mve_ive_sobel(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *hor, MVE_DST_IMAGE_S *ver, MVE_SOBEL_CTRL_S *ctrl);
MI_RET mve_ive_mag_and_ang(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *mag, MVE_DST_IMAGE_S *ang, MVE_MAG_AND_ANG_CTRL_S *ctrl);
MI_RET mve_ive_ord_stat(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_ORD_STAT_FILTER_CTRL_S *ctrl);
MI_RET mve_ive_bernsen(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_BERNSEN_CTRL_S *ctrl);
MI_RET mve_ive_dilate(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_DILATE_CTRL_S *ctrl);
MI_RET mve_ive_erode(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_ERODE_CTRL_S *ctrl);
MI_RET mve_ive_thresh(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_THRESH_CTRL_S *ctrl);
MI_RET mve_ive_thresh_s16(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_THRESH_S16_CTRL_S *ctrl);
MI_RET mve_ive_thresh_u16(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_THRESH_U16_CTRL_S *ctrl);
MI_RET mve_ive_and(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *dst);
MI_RET mve_ive_or(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *dst);
MI_RET mve_ive_xor(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *dst);
MI_RET mve_ive_add(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *dst, MVE_ADD_CTRL_S *ctrl);
MI_RET mve_ive_sub(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *dst, MVE_SUB_CTRL_S *ctrl);
MI_RET mve_ive_16to8(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_16BIT_TO_8BIT_CTRL_S *ctrl);
MI_RET mve_ive_map(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_MAP_LUT_MEM_S *map, MVE_DST_IMAGE_S *dst);
MI_RET mve_ive_hist(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_MEM_INFO_S *dst);
MI_RET mve_ive_integ(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_INTEG_CTRL_S *ctrl);
MI_RET mve_ive_sad(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_DST_IMAGE_S *sad, MVE_DST_IMAGE_S *thresh, MVE_SAD_CTRL_S *ctrl);
MI_RET mve_ive_ncc(struct mve *mve, MVE_SRC_IMAGE_S *src1, MVE_SRC_IMAGE_S *src2, MVE_NCC_DST_MEM_S *dst);
MI_RET mve_ive_lbp(struct mve *mve, MVE_SRC_IMAGE_S *src, MVE_DST_IMAGE_S *dst, MVE_LBP_CTRL_S *ctrl);

#pragma GCC visibility pop

#endif
