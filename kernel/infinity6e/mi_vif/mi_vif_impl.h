#ifndef _MI_VIF_IMPL_H_
#define _MI_VIF_IMPL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"

struct CamOsListHead_t;

struct MI_VIF_CallBackList_s
{
    struct CamOsListHead_t stCBListHead;
    CamOsSpinlock_t stCBSpinLock;
};

typedef struct MI_VIF_CallBackList_s MI_VIF_CallBackList_t;

struct MI_VIF_InternalCallBackParam_s
{
    MI_VIF_CallBackParam_t stCallBackParam;
    struct CamOsListHead_t stCallBackList;
};

typedef struct MI_VIF_InternalCallBackParam_s MI_VIF_InternalCallBackParam_t;

MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);

MI_S32 MI_VIF_IMPL_SetDevMclk(MI_VIF_DEV u32VifDev, MI_VIF_MclkSource_e eMclk);

MI_S32 MI_VIF_IMPL_GetDevMclk(MI_VIF_DEV u32VifDev, MI_VIF_MclkSource_e *peMclk);

MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV u32VifDev);

MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV u32VifDev);

MI_S32 MI_VIF_IMPL_SetChnAttr(MI_VIF_DEV u32VifDev, MI_VIF_CHN u32VifChn, MI_VIF_ChnAttr_t *pstChnAttr);

MI_S32 MI_VIF_IMPL_GetChnAttr(MI_VIF_DEV u32VifDev, MI_VIF_CHN u32VifChn, MI_VIF_ChnAttr_t *pstChnAttr);

MI_S32 MI_VIF_IMPL_SetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);

MI_S32 MI_VIF_IMPL_GetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);

MI_S32 MI_VIF_IMPL_EnableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort);

MI_S32 MI_VIF_IMPL_DisableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort);

MI_S32 MI_VIF_IMPL_Query(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortStat_t *pstStat);

MI_S32 MI_VIF_IMPL_SetDev2SnrPadMux(MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap, MI_U8 u8Length);

MI_S32 MI_VIF_IMPL_GetDevStatus(MI_VIF_DEV u32Vifdev, MI_VIF_DevStatus_t *pstVifDevStatus);

MI_S32 MI_VIF_IMPL_CallBackTask_Register(MI_VIF_CHN u32VifChn, MI_VIF_InternalCallBackParam_t *pCallBackParam);

MI_S32 MI_VIF_IMPL_CallBackTask_UnRegister(MI_VIF_CHN u32VifChn, MI_VIF_InternalCallBackParam_t *pCallBackParam);

MI_S32 MI_VIF_IMPL_SetChnPortCustInfo(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnCustInfo_t *pstCustInfo);

MI_S32 MI_VIF_IMPL_DeInit(void);

MI_S32 MI_VIF_IMPL_Init(void);

#endif
