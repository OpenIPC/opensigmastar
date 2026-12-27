#ifndef _DRV_TOP_RISC_CTX_H_
#define _DRV_TOP_RISC_CTX_H_


#include "hal_vcodec_common.h"
#include "mhve_def.h"
#include "top_risc_if.h"

typedef struct
{
    uint8 u8CtxId;
    uint8 u8IsCreated;
    uint8 u8IsEnqueued;
    uint8 u8IsKickOff;
    uint32 u32BuffulIsrCnt;
    uint32 u32TimeoutIsrCnt;
    uint32 u32ReencodeIsrCnt;
    codec_status_e eCodecStatus;
    E_VCODEC_TYPE eVencEngType;
    ST_DRV_TOP_RISC_DEV *pstTopRiscDev;
    ST_HAL_FRAME_PARAM stFrameParam __attribute__((aligned(64)));
    ST_HAL_SEQ_PARAM stSeqParam __attribute__((aligned(64)));
    ST_DRV_TOP_RISC_PRIV_PARAM stPrivParam __attribute__((aligned(64)));
    ST_BSP_RING_ENTRY stBspEntry;
    void *pstDefaultRegBuf;
    void *pstRcParam;
    void *pstVencOps;
    E_CODEC_RET (*funcHalVencOpsEncBuf)(void *, void *);
    E_CODEC_RET (*funcHalVencOpsEncCfg)(void *);
    E_CODEC_RET (*funcHAL_VENC_OPS_EncDone)(void *, ST_HAL_CUR_FRAME_DONE_INFO *);
} __attribute__((aligned(64))) ST_DRV_TOP_RISC_CTX;

#endif
