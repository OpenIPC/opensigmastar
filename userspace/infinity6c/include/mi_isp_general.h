#ifndef _MI_ISP_GENERAL_H_
#define _MI_ISP_GENERAL_H_

#include "isp/mi_isp_datatype.h"
#include "mi_isp_iq.h"

extern __attribute__((visibility("hidden"))) MI_ISP_IQ_ExcuteCmdArray_t g_ispCmdTbl[];

MI_S32 MI_ISP_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_GENERAL_SetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_GENERAL_GetIspApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);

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

#define MI_SETAPI(DevId, Channel, ApiFuncId, type, pData) \
    MI_ISP_API_CALL(MI_ISP_GENERAL_SetIspApiData, DevId, Channel, ApiFuncId, type, pData)
#define MI_GETAPI(DevId, Channel, ApiFuncId, type, pData) \
    MI_ISP_API_CALL(MI_ISP_GENERAL_GetIspApiData, DevId, Channel, ApiFuncId, type, pData)

#endif
