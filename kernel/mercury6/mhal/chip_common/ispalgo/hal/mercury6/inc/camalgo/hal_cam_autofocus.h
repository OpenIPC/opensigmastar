#ifndef _CHIP_COMMON_ISPALGO_HAL_MERCURY6_INC_CAMALGO_HAL_CAM_AUTOFOCUS_H_
#define _CHIP_COMMON_ISPALGO_HAL_MERCURY6_INC_CAMALGO_HAL_CAM_AUTOFOCUS_H_

#include "../../pub/mi_isp_iq_datatype.h"

void hal_AF_InitParameters_HWRoiMode(MI_ISP_AF_HW_ROI_MODE_TYPE_t *ptr);

void hal_AF_InitParameters_HWWin(MI_ISP_AF_HW_WIN_TYPE_t *ptr);

void hal_AF_InitParameters_HWFilterAttr(MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *ptr);

void hal_AF_InitParameters_HWFilterSq(MI_ISP_AF_HW_FILTERSQ_TYPE_t *ptr);

void hal_AF_InitParameters_HWYParam(MI_ISP_AF_HW_YPARAM_TYPE_t *ptr);

void hal_AF_InitParameters_HWSource(MI_ISP_AF_HW_SOURCE_TYPE_e *ptr);

void hal_AF_InitParameters_HWPreFilter(MI_ISP_AF_HW_PREFILTER_TYPE_t *ptr);

void hal_AF_InitParameters_HWYMap(MI_ISP_AF_HW_YMAP_TYPE_t *ptr);

void hal_AF_InitParameters_HWLdg(MI_ISP_AF_HW_LDG_TYPE_t *ptr);

#endif
