#ifndef _MI_ISP_CUS3A_API_H_
#define _MI_ISP_CUS3A_API_H_

#include "mi_common_datatype.h"
#include "mi_isp_hw_dep_datatype.h"

MI_S32 MI_ISP_CUS3A_SetAFWindow(MI_U32 DevId, MI_U32 Channel, CusAFWin_t *data);
MI_S32 MI_ISP_CUS3A_SetAFFilter(MI_U32 DevId, MI_U32 Channel, CusAFFilter_t *data);
MI_S32 MI_ISP_CUS3A_SetAFFilterSq(MI_U32 DevId, MI_U32 Channel, CusAFFilterSq_t *data);
MI_S32 MI_ISP_CUS3A_SetAFBNR(MI_U32 DevId, MI_U32 Channel, CusAFBNR_t *data);
MI_S32 MI_ISP_CUS3A_SetAFYParam(MI_U32 DevId, MI_U32 Channel, CusAFYParam_t *data);
MI_S32 MI_ISP_CUS3A_SetAFSource(MI_U32 DevId, MI_U32 Channel, CusAFSource_e *data);
MI_S32 MI_ISP_CUS3A_SetAFPreFilter(MI_U32 DevId, MI_U32 Channel, CusAFPreFilter_t *data);
MI_S32 MI_ISP_CUS3A_SetAFYMap(MI_U32 DevId, MI_U32 Channel, CusAFYMap_t *data);
MI_S32 MI_ISP_CUS3A_SetAFLdg(MI_U32 DevId, MI_U32 Channel, CusAFLdg_t *data);
MI_S32 MI_ISP_CUS3A_SetAFPeakMode(MI_U32 DevId, MI_U32 Channel, CusAFPeakMode_t *data);

#endif
