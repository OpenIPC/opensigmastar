#ifndef _HAL_CAM_AUTOFOCUS_H_
#define _HAL_CAM_AUTOFOCUS_H_

#include "mi_isp_af_datatype.h"

void hal_AF_InitParameters_HWWin(MI_ISP_AF_HwWinType_t *ptr);

void hal_AF_InitParameters_HWFilterAttr(MI_ISP_AF_HwFilterAttrType_t *ptr);

void hal_AF_InitParameters_HWFilterSq(MI_ISP_AF_HwFilterSqType_t *ptr);

void hal_AF_InitParameters_HWBNR(MI_ISP_AF_HwBnrType_t *ptr);

void hal_AF_InitParameters_HWYParam(MI_ISP_AF_HwYParamType_t *ptr);

void hal_AF_InitParameters_HWSource(MI_ISP_AF_HwSourceType_e *ptr);

void hal_AF_InitParameters_HWPreFilter(MI_ISP_AF_HwPrefilterType_t *ptr);

void hal_AF_InitParameters_HWYMap(MI_ISP_AF_HwYMapType_t *ptr);

void hal_AF_InitParameters_HWLdg(MI_ISP_AF_HwLdgType_t *ptr);

void hal_AF_InitParameters_HWPeakMode(MI_ISP_AF_HwPeakModeType_t *ptr);

#endif
