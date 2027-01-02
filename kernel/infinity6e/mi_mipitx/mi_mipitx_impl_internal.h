#ifndef _MI_MIPITX_IMPL_INTERNAL_H_
#define _MI_MIPITX_IMPL_INTERNAL_H_

#include "cam_os_wrapper.h"
#include "mhal_mipitx_csi.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

typedef enum
{
    E_MI_MIPITX_CHANNEL_STATUS_INITED = 0,
    E_MI_MIPITX_CHANNEL_STATUS_START = 1,
    E_MI_MIPITX_CHANNEL_STATUS_STOP = 2,
    E_MI_MIPITX_CHANNEL_STATUS_DESTROYED = 3,
    E_MI_MIPITX_CHANNEL_STATUS_NUM = 4,
} mi_MipiTx_ChannelStatus_e;

struct MI_MipiTx_ChnRes_s
{
    MI_BOOL bCreated;
    void *pMipiTxCtx;
    MI_U32 u32ChnId;
    mi_MipiTx_ChannelStatus_e eChnStatus;
    MhalMipiTxCsiParamConfig_t stChnParamCfg;
    MI_BOOL bClearBuf;
};

typedef struct MI_MipiTx_ChnRes_s MI_MipiTx_ChnRes_t;

struct MI_MipiTx_DevRes_s
{
    MI_MipiTx_ChnRes_t stChnRes[1];
    MI_SYS_DRV_HANDLE hMiDev;
    MI_U8 u8InitCnt;
    MI_U16 u16CreatedChnNum;
    CamOsAtomic_t stAtomTask;
    MI_U32 u32RewindCnt;
    MI_U32 u32IrqNum;
    MI_U32 u32IsrCnt;
    MI_U32 u32SendBufCnt;
    MI_U64 u64ProcessTime;
    MI_U64 u64LastIsrDoneTime;
    MI_U64 u64IsrIntervalTime;
    MI_U64 u64ProToIsrTime;
    MI_U64 u64IsrToProTime;
    MI_U64 u64LastTaskDoneTime;
    MI_U64 u64FinishCnt;
};

typedef struct MI_MipiTx_DevRes_s MI_MipiTx_DevRes_t;

#endif
