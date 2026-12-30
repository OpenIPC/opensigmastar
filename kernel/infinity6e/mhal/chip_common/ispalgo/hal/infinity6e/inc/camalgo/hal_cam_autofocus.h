#ifndef _CHIP_COMMON_ISPALGO_HAL_INFINITY6E_INC_CAMALGO_HAL_CAM_AUTOFOCUS_H_
#define _CHIP_COMMON_ISPALGO_HAL_INFINITY6E_INC_CAMALGO_HAL_CAM_AUTOFOCUS_H_

#include "../../../../../isp/hal/infinity6e/pub/hal_isp_af.h"
#include "../../../../drv/pub/isp_3a_if.h"

void hal_AF_InitParameters_HWRoiMode(IQ_CusAFRoiMode_t *ptr);

void hal_AF_InitParameters_HWWin(IQ_CusAFWin_t *ptr);

void hal_AF_InitParameters_HWFilterAttr(ISP_AF_FILTER_ATTR *ptr);

void hal_AF_InitParameters_HWFilterSq(ISP_AF_FILTERSQ *ptr);

#endif
