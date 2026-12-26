#ifndef _MI_VIF_H_
#define _MI_VIF_H_

#include "mi_vif_datatype.h"

#define VIF_MAJOR_VERSION 3
#define VIF_SUB_VERSION 11
#define MACRO_TO_STR(macro) #macro
#define VIF_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_vif_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_vif_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_vif_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_VIF_API_VERSION VIF_VERSION_STR(VIF_MAJOR_VERSION, VIF_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_VIF_CreateDevGroup(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr);
MI_S32 MI_VIF_DestroyDevGroup(MI_VIF_GROUP GroupId);
MI_S32 MI_VIF_GetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr);
MI_S32 MI_VIF_SetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr);
MI_S32 MI_VIF_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);
MI_S32 MI_VIF_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);
MI_S32 MI_VIF_EnableDev(MI_VIF_DEV u32VifDev);
MI_S32 MI_VIF_DisableDev(MI_VIF_DEV u32VifDev);
MI_S32 MI_VIF_GetDevStatus(MI_VIF_DEV u32Vifdev, MI_VIF_DevStatus_t *pstVifDevStatus);
MI_S32 MI_VIF_SetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr);
MI_S32 MI_VIF_GetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr);
MI_S32 MI_VIF_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId);
MI_S32 MI_VIF_DisableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId);
MI_S32 MI_VIF_Query(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_DevPortStat_t *pstStat);
MI_S32 MI_VIF_CustFunction(MI_VIF_DEV u32VifDev, MI_VIF_CustCmd_e eCmdId, MI_U32 u32DataSize, void *pCustData);
MI_S32 MI_VIF_CallBackTask_Register(MI_VIF_DEV DevId, MI_VIF_CallBackParam_t *pCallBackParam);
MI_S32 MI_VIF_CallBackTask_UnRegister(MI_VIF_DEV DevId, MI_VIF_CallBackParam_t *pCallBackParam);

#ifdef __cplusplus
}
#endif

#endif
