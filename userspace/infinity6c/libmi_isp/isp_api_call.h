#ifndef _ISP_API_CALL_H_
#define _ISP_API_CALL_H_

#include "mi_isp_general.h"

#define MI_ISP_API_CALL(func, DevId, Channel, ApiFuncId, type, pData) \
    MI_ISP_IQApiHeader_t stIspApiHeader;                              \
                                                                      \
    stIspApiHeader.u32HeadSize = sizeof(MI_ISP_IQApiHeader_t);        \
    stIspApiHeader.u32DataLen = sizeof(type);                         \
    stIspApiHeader.u32CtrlID = ApiFuncId;                             \
    stIspApiHeader.u32DevId = DevId;                                  \
    stIspApiHeader.u32Channel = Channel;                              \
    stIspApiHeader.s32Ret = 0;                                        \
    return func(&stIspApiHeader, pData)

#undef MI_SETAPI
#undef MI_GETAPI
#define MI_SETAPI(DevId, Channel, ApiFuncId, type, pData) \
    MI_ISP_API_CALL(MI_ISP_GENERAL_SetIspApiData, DevId, Channel, ApiFuncId, type, pData)
#define MI_GETAPI(DevId, Channel, ApiFuncId, type, pData) \
    MI_ISP_API_CALL(MI_ISP_GENERAL_GetIspApiData, DevId, Channel, ApiFuncId, type, pData)

#endif
