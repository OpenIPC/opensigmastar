#ifndef _HAL_CAM_AUTOFOCUS_H_
#define _HAL_CAM_AUTOFOCUS_H_

#include "mi_isp_cus3a_api.h"

void HAL_CAM_AfInitParametersHWWin(CusAFWin_t *ptr);
void HAL_CAM_AfInitParametersHWFilterAttr(CusAFFilter_t *ptr);
void HAL_CAM_AfInitParametersHWFilterSq(CusAFFilterSq_t *ptr);
void HAL_CAM_AfInitParametersHWBNR(CusAFBNR_t *ptr);
void HAL_CAM_AfInitParametersHWYParam(CusAFYParam_t *ptr);
void HAL_CAM_AfInitParametersHWSource(CusAFSource_e *ptr);
void HAL_CAM_AfInitParametersHWPreFilter(CusAFPreFilter_t *ptr);
void HAL_CAM_AfInitParametersHWYMap(CusAFYMap_t *ptr);
void HAL_CAM_AfInitParametersHWLdg(CusAFLdg_t *ptr);
void HAL_CAM_AfInitParametersHWPeakMode(CusAFPeakMode_t *ptr);

#endif
