#ifndef _HAL_CAM_AUTOFOCUS_H_
#define _HAL_CAM_AUTOFOCUS_H_

#include "isp_3a_if.h"
#include "sigma_isp_general.h"

void hal_AF_InitParameters_HWRoiMode(IQ_CusAFRoiMode_t *ptr);

void hal_AF_InitParameters_HWWin(IQ_CusAFWin_t *ptr);

void hal_AF_InitParameters_HWFilterAttr(ISP_AF_FILTER_ATTR *ptr);

void hal_AF_InitParameters_HWFilterSq(ISP_AF_FILTERSQ *ptr);

#endif
