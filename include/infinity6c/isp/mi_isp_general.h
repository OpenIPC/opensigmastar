#ifndef _MI_ISP_GENERAL_H_
#define _MI_ISP_GENERAL_H_

#include "mi_isp_datatype.h"

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_ISP_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_GENERAL_SetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_GENERAL_GetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);

#ifdef __cplusplus
}
#endif

#endif
