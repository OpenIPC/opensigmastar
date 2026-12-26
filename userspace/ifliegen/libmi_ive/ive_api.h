#ifndef _IVE_API_H_
#define _IVE_API_H_

#define MI_MODULE_NAME "ive"

#include "mve.h"
#include "ive_ioctl.h"
#include "mi_ive_debug_interspace.h"
#include "mi_syscall.h"
#include "mi_print.h"

#define IVE_HANDLE_COUNT 256
#define IVE_PLANE_COUNT  3

#define IVE_CMD_CREATE        _IOWR('i', 0x00, MI_IVE_CreateData_t)
#define IVE_CMD_DESTROY       _IOW('i', 0x01, MI_IVE_HANDLE)
#define IVE_CMD_GET_POLL_DATA _IOWR('i', 0x02, MI_IVE_GetPollData_t)
#define IVE_CMD_RESET         _IOW('i', 0x03, MI_IVE_HANDLE)
#define IVE_CMD_DUMP_REGS     _IOW('i', 0x05, MI_IVE_HANDLE)
#define IVE_CMD_THRESH        _IOW('i', 0x0d, MI_IVE_WpThresh_t)
#define IVE_CMD_AND           _IOW('i', 0x0e, MI_IVE_WpAnd_t)
#define IVE_CMD_SUB           _IOW('i', 0x0f, MI_IVE_WpSub_t)
#define IVE_CMD_OR            _IOW('i', 0x10, MI_IVE_WpOr_t)
#define IVE_CMD_THRESH_S16    _IOW('i', 0x13, MI_IVE_WpThreshS16_t)
#define IVE_CMD_THRESH_U16    _IOW('i', 0x14, MI_IVE_WpThreshU16_t)
#define IVE_CMD_ADD           _IOW('i', 0x18, MI_IVE_WpAdd_t)
#define IVE_CMD_XOR           _IOW('i', 0x19, MI_IVE_WpXor_t)
#define IVE_CMD_SAD           _IOW('i', 0x1e, MI_IVE_WpSad_t)

struct ive_call
{
    MI_IVE_HANDLE      handle;
    MI_IVE_DEBUG_Op_e  op;
    struct mve_handle *mve;
};

MI_S32 ive_check_handle(MI_IVE_HANDLE handle);
MI_S32 ive_begin(struct ive_call *call, MI_IVE_HANDLE handle, MI_IVE_DEBUG_Op_e op, const MI_IVE_Image_t *image);
MI_S32 ive_end(struct ive_call *call, MI_S32 ret);

void   ive_use_cpu(struct ive_call *call, int instead_of_hw);
MI_S32 ive_cpu_result(MI_S32 mve_ret);
void   ive_use_hw(struct ive_call *call);
MI_S32 ive_hw_result(struct ive_call *call, int request_ret);

int    ive_plane_sizes(const MI_IVE_Image_t *image, MI_U32 sizes[IVE_PLANE_COUNT]);
MI_S32 ive_flush(void *address, MI_U32 size);
MI_S32 ive_sync(const MI_IVE_Image_t *image, int for_hw);
void   ive_set_owner(MI_IVE_Image_t *image, int by_hw);
int    ive_fits_hw(const MI_IVE_Image_t *image);
int    ive_output_fits_hw(const MI_IVE_Image_t *image);

MI_S32 ive_check_filter(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_FilterCtrl_t *ctrl);
MI_S32 ive_check_csc(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_CscCtrl_t *ctrl);
MI_S32 ive_check_filter_and_csc(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_FilterAndCscCtrl_t *ctrl);
MI_S32 ive_check_sobel(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *hor, MI_IVE_DstImage_t *ver, MI_IVE_SobelCtrl_t *ctrl);
MI_S32 ive_check_mag_and_ang(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *mag, MI_IVE_DstImage_t *ang,
                             MI_IVE_MagAndAngCtrl_t *ctrl);
MI_S32 ive_check_dilate(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_DilateCtrl_t *ctrl);
MI_S32 ive_check_erode(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ErodeCtrl_t *ctrl);
MI_S32 ive_check_thresh(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ThreshCtrl_t *ctrl);
MI_S32 ive_check_logic(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst);
MI_S32 ive_check_sub(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst, MI_IVE_SubCtrl_t *ctrl);
MI_S32 ive_check_integ(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_IntegCtrl_t *ctrl);
MI_S32 ive_check_hist(MI_IVE_SrcImage_t *src, MI_IVE_DstMemInfo_t *dst);
MI_S32 ive_check_thresh_s16(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ThreshS16Ctrl_t *ctrl);
MI_S32 ive_check_thresh_u16(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_ThreshU16Ctrl_t *ctrl);
MI_S32 ive_check_16bit_to_8bit(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_16bitTo8BitCtrl_t *ctrl);
MI_S32 ive_check_ord_stat_filter(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_OrdStatFilter_t *ctrl);
MI_S32 ive_check_map(MI_IVE_SrcImage_t *src, MI_IVE_SrcMemInfo_t *map, MI_IVE_DstImage_t *dst);
MI_S32 ive_check_equalize_hist(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_EqualizeHistCtrl_t *ctrl);
MI_S32 ive_check_add(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst, MI_IVE_AddCtrl_t *ctrl);
MI_S32 ive_check_add_ex(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst,
                        MI_IVE_AddExCtrl_t *ctrl);
MI_S32 ive_check_ncc(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstMemInfo_t *dst);
MI_S32 ive_check_ccl(MI_IVE_SrcImage_t *image, MI_IVE_DstMemInfo_t *blob, MI_IVE_CclCtrl_t *ctrl);
MI_S32 ive_check_gmm(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *fg, MI_IVE_DstImage_t *bg, MI_IVE_MemInfo_t *model,
                     MI_IVE_GmmCtrl_t *ctrl);
MI_S32 ive_check_canny_hys_edge(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *edge, MI_IVE_DstMemInfo_t *stack,
                                MI_IVE_CannyHysEdgeCtrl_t *ctrl);
MI_S32 ive_check_canny_edge(MI_IVE_SrcImage_t *edge, MI_IVE_MemInfo_t *stack);
MI_S32 ive_check_lbp(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst, MI_IVE_LbpCtrrl_t *ctrl);
MI_S32 ive_check_norm_grad(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *hor, MI_IVE_DstImage_t *ver, MI_IVE_DstImage_t *both,
                           MI_IVE_NormGradCtrl_t *ctrl);
MI_S32 ive_check_lk_optical_flow(MI_IVE_SrcImage_t *pre, MI_IVE_SrcImage_t *cur, MI_IVE_SrcMemInfo_t *points,
                                 MI_IVE_MemInfo_t *mv, MI_IVE_LkOpticalFlowCtrl_t *ctrl);
MI_S32 ive_check_sad(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *sad, MI_IVE_DstImage_t *thr,
                     MI_IVE_SadCtrl_t *ctrl);
MI_S32 ive_check_resize(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MVE_IVE_ResizeCtrl_t *ctrl);
MI_S32 ive_check_bernsen(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MVE_IVE_BernsenCtrl_t *ctrl);
MI_S32 ive_check_adp_thresh(MI_IVE_SrcImage_t *src, MI_IVE_SrcImage_t *integ, MI_IVE_DstImage_t *dst,
                            MVE_IVE_AdpThreshCtrl_t *ctrl);
MI_S32 ive_check_line_filter_hor(MI_IVE_SrcImage_t *image, MVE_IVE_LineFilterHorCtrl_t *ctrl);
MI_S32 ive_check_line_filter_ver(MI_IVE_SrcImage_t *image, MVE_IVE_LineFilterVerCtrl_t *ctrl);
MI_S32 ive_check_noise_remove_hor(MI_IVE_SrcImage_t *image, MVE_IVE_NoiseRemoveHorCtrl_t *ctrl);
MI_S32 ive_check_noise_remove_ver(MI_IVE_SrcImage_t *image, MVE_IVE_NoiseRemoveVerCtrl_t *ctrl);
MI_S32 ive_check_acc(MI_IVE_SrcImage_t *src0, MI_IVE_SrcImage_t *src1, MI_IVE_DstImage_t *dst, MVE_IVE_AccCtrl_t *ctrl);
MI_S32 ive_check_bat(MI_IVE_SrcImage_t *src, MI_IVE_DstMemInfo_t *hor, MI_IVE_DstMemInfo_t *ver, MVE_IVE_BatCtrl_t *ctrl);
MI_S32 ive_check_matrix_transform(MI_IVE_SrcImage_t *const src[], MI_IVE_DstImage_t *const dst[],
                                  MI_IVE_MatrTranfCtrl_t *ctrl);
MI_S32 ive_check_image_dot(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *dst);
MI_S32 ive_check_alpha_blending(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_SrcImage_t *alpha,
                                MI_IVE_DstImage_t *dst);
MI_S32 ive_check_shift_detector(MI_IVE_SrcImage_t *src1, MI_IVE_SrcImage_t *src2, MI_IVE_DstImage_t *x,
                                MI_IVE_DstImage_t *y, MI_IVE_SHIFT_DETECT_CTRL_t *ctrl);
MI_S32 ive_check_median_filter(MI_IVE_SrcImage_t *src, MI_IVE_DstImage_t *dst, MI_IVE_MedianFilterCtrl_t *ctrl);

#endif
