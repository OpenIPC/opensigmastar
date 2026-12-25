#ifndef _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC_CTX_H_
#define _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC_CTX_H_

#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/ifado/venc/sstar_v5/venc/inc/hal_venc_common.h"
#include "drv_venc50_common.h"

typedef struct
{
    uint8 u8VenDevId;
    uint8 u8CtxId;
    E_VCODEC_TYPE eVencEngType;
    void *pDrvVencDev;
    codec_status_e eCodecStatus;
    E_DRV_INST_STATUS eInstStatus;
    void *pVencOps;
    E_CODEC_RET (*funcHalVencOpsEncBuf)(void *, void *);
    E_CODEC_RET (*funcHalVencOpsEncCfg)(void *);
    E_CODEC_RET (*funcHalVencOpsEncDone)(void *, ST_HalCurFrameDoneInfo *);
    E_CODEC_RET (*funcHalVencOpsRelease)(void *);
    E_CODEC_RET (*funcHalVencOpsStreamOn)(void *);
    E_CODEC_RET (*funcHalVencRcSeqInit)(ST_HalSeqParam *, ST_HalFrameParam *, void *, uint8, uint8 *);
    E_CODEC_RET (*funcHalVencRcFire)(ST_HalSeqParam *, ST_HalFrameParam *, void *);
    E_CODEC_RET (*funcHalVencRcDone)(ST_HalSeqParam *, ST_HalFrameParam *, void *, E_VCODEC_TYPE);
    E_CODEC_RET (*funcHalVencRcInit)(E_VCODEC_TYPE, ST_HalSeqParam *, void **, ST_HalFrameParam *, uint8 *);
    ST_HalSeqParam stSeqParam;
    ST_HalFrameParam stFrameParam;
    void *pstRcSeqParam;
    uchar u8UserMode;
    void *pstPrevCtx;
    void *pstNextCtx;
    VcodecCtxStatic_t stRcStat[2];
    ST_CtxLastIPRcParam stLastFrameRcParam[2];
    ST_CtxStartEndTime stVencStat;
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
    void *pstDefaultRegBuf;
    void *pstTaskInfo;
    VcodecCtxRecStatic_t stRecStat[3];
} ST_DrvVencCtx;

typedef struct
{
    uint8 u8AvcNoReorder;
} ST_DrvVencUserCfg;

void DrvVencDumpBuffer(ST_DrvVencCtx *pstCtx, const uint8 *pu8Path);

E_CODEC_RET _DrvVencCtxSetDefaultSeqParam(ST_HalSeqParam *pstSeqParam, E_VCODEC_TYPE eVencEngType, ST_DrvVencUserCfg *pstUserCfg);

E_CODEC_RET DrvVencCtxSetHwAdvanceConfig(ST_DrvVencCtx *pstCtx, uint8 u8RestFlag);

E_CODEC_RET DrvVencCtxInitRegMapBufAddr(ST_DrvVencCtx *pstCtx);

E_CODEC_RET DrvVencCtxForceIFrame(ST_DrvVencCtx *pstCtx);

E_CODEC_RET DrvVencCtxIntraRefresh(ST_DrvVencCtx *pstCtx);

E_CODEC_RET DrvVencCtxEncFire(ST_DrvVencCtx *pstCtx);

E_CODEC_RET DrvVencCtxEncRiscCfg(ST_DrvVencCtx *pstCtx);

E_CODEC_RET DrvVencCtxEncDone(ST_DrvVencCtx *pstCtx, ST_HalCurFrameDoneInfo *pstFrmDoneInfo);

E_CODEC_RET DrvVencCtxCheckStatus(ST_DrvVencCtx *pstCtx, codec_status_e *peCodecStatus);

E_CODEC_RET DrvVencCtxRelease(ST_DrvVencCtx *pstCtx);

E_CODEC_RET DrvVencCtxStreamOn(ST_DrvVencCtx *pstCtx);

E_CODEC_RET DrvVencCtxStreamOff(ST_DrvVencCtx *pstCtx);

E_CODEC_RET DrvVencCtxAcquire(void *pstDrvVencDev, ST_DrvVencCtx **ppstCtx, E_VCODEC_TYPE eVencEngType, uint32 u32InstId, ST_DrvVencUserCfg *pstUserCfg);

E_CODEC_RET DrvVencCtxSetVenParaCfgUpdatePath(ST_DrvVencCtx *pstCtx, uint8 *pu8Path);

E_CODEC_RET DrvVencCtxOutputVenParaCfg(ST_DrvVencCtx *pstCtx, uint8 *pu8Path);

#endif
