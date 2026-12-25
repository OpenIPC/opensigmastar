#ifndef _IMPL_VIF_MI_MI_VIF_IMPL_H_
#define _IMPL_VIF_MI_MI_VIF_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_vif_impl_datatype.h"

MI_S32 MI_VIF_IMPL_CreateDevGroup(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr);

MI_S32 MI_VIF_IMPL_DestroyDevGroup(MI_VIF_GROUP GroupId, MI_BOOL bForce);

MI_S32 MI_VIF_IMPL_GetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr);

MI_S32 MI_VIF_IMPL_SetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr);

MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV DevId);

MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV DevId);

MI_S32 MI_VIF_IMPL_GetDevStatus(MI_VIF_DEV DevId, MI_VIF_DevStatus_t *pstVifDevStatus);

MI_S32 MI_VIF_IMPL_SetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr);

MI_S32 MI_VIF_IMPL_GetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr);

MI_S32 MI_VIF_IMPL_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId);

MI_S32 MI_VIF_IMPL_DisableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId);

MI_S32 MI_VIF_IMPL_Query(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_DevPortStat_t *pstStat);

MI_S32 MI_VIF_IMPL_CallBackTaskRegister(MI_VIF_DEV DevId, MI_VIF_IMPL_InternalCallBackParam_t *pstCallBackParam);

MI_S32 MI_VIF_IMPL_CallBackTaskUnRegister(MI_VIF_DEV DevId, MI_VIF_IMPL_InternalCallBackParam_t *pCallBackParam);

MI_S32 MI_VIF_IMPL_CustFunction(MI_VIF_DEV DevId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData);

MI_S32 MI_VIF_IMPL_Init(void);

MI_S32 MI_VIF_IMPL_DeInit(void);

MI_S32 MI_VIF_IMPL_Insmod(void);
MI_S32 MI_VIF_IMPL_Rmmod(void);

#endif
