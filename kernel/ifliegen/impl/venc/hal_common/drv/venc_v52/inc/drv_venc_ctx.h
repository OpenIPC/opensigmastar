#ifndef _DRV_VENC_CTX_H_
#define _DRV_VENC_CTX_H_

typedef struct DRV_VENC_CTX_S_s DRV_VENC_CTX_S_t;
typedef struct DRV_VENC_CTX_Task_s DRV_VENC_CTX_Task_t;

#include "drv_types.h"
#include "drv_venc50_common.h"
#include "hal_vcodec_common.h"
#include "hal_venc_common.h"
#include "mhve_def.h"
#include "ms_platform.h"
#include "top_risc_if.h"

typedef struct
{
    uint8 u8CustAvcSps;
} ST_DRV_VENC_MODULE_PARAM;

struct DRV_VENC_CTX_Task_s
{
    u8 u8Used;
    uint8 u8FlushCmd;
    u8 u8GetSliceCnt;
    u32 u32TaskIdx;
    u32 u32GlobalSequeenceNum;
    u64 u64FrmNum;
    void *pstTaskInfo;
    ST_VENC_BUF stRgnBuf;
};

typedef struct DRV_VENC_CTX_Task_s DRV_VENC_CTX_Task_t;

struct DRV_VENC_CTX_S_s
{
    uint8 u8CtxId;
    uint8 u8VenDevId;
    uint8 u8FirstFrameReportRingDropCnt;
    E_VCODEC_TYPE eVencEngType;
    void *pDrvVencDev;
    E_DRV_INST_STATUS eInstStatus;
    ST_HAL_SEQ_PARAM stSeqParam __attribute__((aligned(64)));
    ST_HAL_FRAME_PARAM stFrameParam __attribute__((aligned(64)));
    ST_HAL_CUR_FRAME_DONE_INFO stCurFrameDoneInfo __attribute__((aligned(64)));
    void *pstPrevCtx;
    void *pstNextCtx;
    VcodecCtxStatic_t stRcStat[2];
    ST_CTX_LAST_IP_RC_PARAM stLastFrameRcParam[2];
    ST_CTX_START_END_TIME stVencStat;
    uint32 u32FireinCnt;
    uint32 u32DoneinCnt;
    uint32 u32FireCnt;
    uint32 u32DoneCnt;
    uint32 u32BuffulIsrCnt;
    uint32 u32TimeoutIsrCnt;
    uint32 u32ReencodeIsrCnt;
    uint32 u32DoneIsrCnt;
    uint32 u32DoneoutCnt;
    uint32 u32FireoutCnt;
    u64 u64FrmNum;
    ST_CTX_COMP_BUFF_INFO stCompInfo[3];
    uint8 u8TopRiscImmCmdDone;
    u8 u8OneEsRingEnable;
    u8 u8UseTmpBspRing;
    u8 u8IsTmpBspRingEmpty;
    ST_BSP_RING_ENTRY stBspEntry[2];
    DRV_VENC_CTX_Task_t stTaskQueue[2];
} __attribute__((aligned(64)));

typedef struct DRV_VENC_CTX_S_s DRV_VENC_CTX_S_t;

int DRV_VENC_CTX_TriggerTopRiscCmd(DRV_VENC_CTX_S_t *pstCtx, E_TOP_RISC_CMD eCmd);

E_CODEC_RET DRV_VENC_CTX_AllocInstMixBuf(DRV_VENC_CTX_S_t *pstCtx, ST_HAL_SEQ_PARAM *pstSeqParam, ST_HAL_FRAME_PARAM *pstFrameParam);

E_CODEC_RET DRV_VENC_CTX_SetScdnConfig(DRV_VENC_CTX_S_t *pstCtx, ST_HAL_SEQ_PARAM *pstSeqParam, ST_HAL_FRAME_PARAM *pstFrameParam);

E_CODEC_RET DRV_VENC_CTX_CheckStatus(DRV_VENC_CTX_S_t *pstCtx, codec_status_e *peCodecStatus);

E_CODEC_RET DRV_VENC_CTX_Release(DRV_VENC_CTX_S_t *pstCtx);

E_CODEC_RET DRV_VENC_CTX_StreamOn(DRV_VENC_CTX_S_t *pstCtx);

E_CODEC_RET DRV_VENC_CTX_StreamOff(DRV_VENC_CTX_S_t *pstCtx, uint8 u8ResetFlag);

E_CODEC_RET DRV_VENC_CTX_Acquire(DRV_VENC_CTX_S_t **ppstCtx, E_VCODEC_TYPE eVencEngType, ST_DRV_VENC_MODULE_PARAM *pstCtxModuleParam);

E_CODEC_RET DRV_VENC_CTX_UpdateBspRingReadPtr(DRV_VENC_CTX_S_t *pstCtx, u64 u64PhyAddr, u32 u32Size);

E_CODEC_RET DRV_VENC_CTX_UpdateBspRingWritePtr(DRV_VENC_CTX_S_t *pstCtx, u64 u64PhyAddr);

DRV_VENC_CTX_Task_t *DRV_VENC_CTX_GetCurrEncTask(DRV_VENC_CTX_S_t *pstCtx);

DRV_VENC_CTX_Task_t *DRV_VENC_CTX_QueryUnusedEncTask(DRV_VENC_CTX_S_t *pstCtx);

void DRV_VENC_CTX_SetEncTaskUnused(DRV_VENC_CTX_Task_t *pstTask);

void DRV_VENC_CTX_InitEncTask(DRV_VENC_CTX_S_t *pstCtx, DRV_VENC_CTX_Task_t *pstTask, void *pstTaskInfo);

E_CODEC_RET DRV_VENC_CTX_SetVenParaCfgUpdatePath(DRV_VENC_CTX_S_t *pstCtx, uint8 *u8CfgPath);

E_CODEC_RET DRV_VENC_CTX_ReadRcCfg(void *pDrvVencDev, uint32 u32CtxId, ST_VENC_BUF *pstRcCfgBuf, uint8 *pu8CfgPath);

E_CODEC_RET DRV_VENC_CTX_DumpVenParaCfg(DRV_VENC_CTX_S_t *pstCtx, uint8 *u8CfgPath);

void DRV_VENC_CTX_SetWatchDogParam(DRV_VENC_CTX_S_t *pstCtx, int s32WatchdogDebugMode);

#endif
