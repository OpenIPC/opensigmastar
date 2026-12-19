#ifndef _MI_VIF_IMPL_H_
#define _MI_VIF_IMPL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"

struct MI_VIF_IMPL_CallBackList_s
{
    struct CamOsListHead_t stCBListHead;
    CamOsSpinlock_t stCBSpinLock;
};

typedef struct MI_VIF_IMPL_CallBackList_s MI_VIF_IMPL_CallBackList_t;

struct MI_VIF_IMPL_CallBackParam_s
{
    MI_VIF_CallBackParam_t stCallBackParam;
    struct CamOsListHead_t stCallBackList;
};

typedef struct MI_VIF_IMPL_CallBackParam_s MI_VIF_IMPL_CallBackParam_t;

MI_S32 MI_VIF_IMPL_CreateDevGroup(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr);

MI_S32 MI_VIF_IMPL_CreateDevGroupExt(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GroupExtAttr_t *pstGroupOptionExtAttr);

MI_S32 MI_VIF_IMPL_DestroyDevGroup(MI_VIF_GROUP GroupId);

MI_S32 MI_VIF_IMPL_GetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr);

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

MI_S32 MI_VIF_IMPL_CallBackTaskRegister(MI_VIF_DEV DevId, MI_VIF_IMPL_CallBackParam_t *pstCallBackParam);

MI_S32 MI_VIF_IMPL_CallBackTaskUnRegister(MI_VIF_DEV DevId, MI_VIF_IMPL_CallBackParam_t *pCallBackParam);

MI_S32 MI_VIF_IMPL_Init(void);

MI_S32 MI_VIF_IMPL_DeInit(void);

MI_S32 MI_VIF_IMPL_Insmod(void);

#endif
