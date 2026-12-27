#ifndef _DRV_VENC_DEV_H_
#define _DRV_VENC_DEV_H_

typedef struct DRV_VENC_DEV_ResourceEnv_s DRV_VENC_DEV_ResourceEnv_t;
typedef struct DRV_VENC_DEV_S_s DRV_VENC_DEV_S_t;
typedef struct HAL_VCODEC_COMMON_MMACB_s HAL_VCODEC_COMMON_MMACB_t;

#include "cam_os_wrapper.h"
#include "drv_venc_dev_resource.h"
#include "hal_vcodec_common.h"
#include "hal_venc_common.h"
#include "mhve_def.h"
#include "top_risc_if.h"

extern uint32 g_u32ScdnMode;

#define VENC_CTX_MAX 16

struct DRV_VENC_DEV_S_s
{
    CamOsMutex_t stDevUserMutex;
    CamOsWorkQueue stWorkQueue;
    ST_VENC_BUF stVencDevBufList[3];
    ST_VENC_BUF stVencChnBufList[VENC_CTX_MAX][8];
    uint8 u8VencDevBufCount;
    uint8 u8VencChnBufCount[VENC_CTX_MAX];
    uint8 u8TopRiscWrPtr;
    uint8 u8UserCnt;
    uint8 u8ContextCnt;
    uint8 u8DevInited;
    uint8 u8DevId;
    uint8 u8ResetFlag;
    void *pContext[VENC_CTX_MAX];
    void *pHwTimeoutInst;
    DRV_VENC_DEV_ResourceEnv_t stDrvVencEnv;
    void (*pIsrCB)(int, void *);
    ST_VENC_BUF stCommonBuf;
    uint16 u16MaxWidth[2];
    uint16 u16MaxHeight[2];
    uint32 u32DevIsrCnt;
    uint32 u32DevDoneIsrCnt;
    HAL_VCODEC_COMMON_MMACB_t stVencMmaCb;
    ST_TOP_RISC_INIT_PARAM stInitParam;
    uint32 u32SmallResetFromCmdqPassCnt;
};

typedef struct DRV_VENC_DEV_S_s DRV_VENC_DEV_S_t;

DRV_VENC_DEV_S_t *DRV_VENC_DEV_GetDev(uint32 u32DevId);

DRV_VENC_DEV_S_t *DRV_VENC_DEV_AllocDev(uint32 u32DevId);

void DRV_VENC_DEV_ReleaseDev(uint32 u32DevId);

int DRV_VENC_DEV_TriggerIsr(void);

int DRV_VENC_DEV_CheckCmdNextWrPtrValid(DRV_VENC_DEV_S_t *pstDrvVencDev);

int DRV_VENC_DEV_UpdateCmdWrPtr(DRV_VENC_DEV_S_t *pstDrvVencDev);

E_CODEC_RET DRV_VENC_DEV_Init(DRV_VENC_DEV_S_t *pstDrvVencDev);

E_CODEC_RET DRV_VENC_DEV_Release(DRV_VENC_DEV_S_t *pstDrvVencDev);

E_CODEC_RET DRV_VENC_DEV_DevInit(DRV_VENC_DEV_S_t *pstDrvVencDev, uint32 u32DevId, int32 s32VenMiuPChn);

E_CODEC_RET DRV_VENC_DEV_EnableHskMode(DRV_VENC_DEV_S_t *pstDrvVencDev, uint8 u8EnableHskMode);

E_CODEC_RET DRV_VENC_DEV_TrigHwTimeOut(DRV_VENC_DEV_S_t *pstDrvVencDev);

E_CODEC_RET DRV_VENC_DEV_FlushAllTask(DRV_VENC_DEV_S_t *pstDrvVencDev);

E_CODEC_RET DRV_VENC_DEV_GpCtrlInit(DRV_VENC_DEV_S_t *pstDrvVencDev);

E_CODEC_RET DRV_VENC_DEV_GpCtrlDeInit(DRV_VENC_DEV_S_t *pstDrvVencDev);

#endif
