#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFORD_VENC_SSTAR_V5_VENC_INC_HAL_VENC_IOS_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFORD_VENC_SSTAR_V5_VENC_INC_HAL_VENC_IOS_H_

#include "../../../../../common/inc/mhve_def.h"
#include "hal_venc_common.h"

typedef struct
{
    void *pVen0BankBase;
    void *pVen1BankBase;
    void *pAv1BankBase;
    void *pHevcBankBase;
    void *pAvcBankBase;
    void *pEncGpCtrlBase;
    void *pBrgSecA2mBase;
    void *pVenSadFbcdRingBase;
    void *pVenScndBase;
    void *pChipTopBase;
    void *pMiuNormalWayBase;
    uint8 u8WriteIdx;
    uint8 u8AbortFrameDone;
    uint8 u8VenBlockScl;
    uint8 u8VenBlockWithIfc;
    uint16 u16YPayloadSafetySize;
    uint16 u16YHeaderSafetySize;
    uint16 u16CHeaderSafetySize;
} ST_HalVencIos;

typedef struct
{
    codec_status_e eCodecStatus;
    uint32 u32InstId;
    uint32 u32CurrOutBufSize;
    uint64 u64CurrInBuf;
    uint64 u64CurrOutBuf;
} ST_HalVencIsrStatus;

E_CODEC_RET HalVencIosGetDefaultRegValue(ST_HalVencIos *pstVencIos, void *pstDefaultRegBuf);

E_CODEC_RET HalVencIosEncGpCtrlInit(ST_HalVencIos *pstVencIos);

E_CODEC_RET HalVencIosEncGpCtrlDeInit(ST_HalVencIos *pstVencIos);

E_CODEC_RET HalVencIosFirmWareInit(ST_HalVencIos *pstVencIos, ST_VencBuf *pstVencCtrlBuf, ST_VencBuf *pstRiskItcmBuf, ST_VencBuf *pstRiskDtcmBuf, ST_VencBuf *pstVencRamLogBuf, void *pstVencDefaultBuf, uint32 u32LoadVencCtrlLength);

E_CODEC_RET HalVencIosFirmWareDeInit(ST_HalVencIos *pstVencIos);

E_CODEC_RET HalVencIosFire(ST_HalVencIos *pstVencIos, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

E_CODEC_RET HalVencIosStreamOff(ST_HalVencIos *pstVencIos);

E_CODEC_RET HalVencIosRelease(ST_HalVencIos *pstVencIos);

E_CODEC_RET HalVencIosAcquire(ST_HalVencIos **ppstVencIos);

E_CODEC_RET HalVencIsrHandlerPartA(ST_HalVencIos *pstVencIos, ST_HalVencIsrStatus *pstStatus);

E_CODEC_RET HalVencIsrHandlerPartB(ST_HalVencIos *pstVencIos, ST_HalVencIsrStatus stStatus);

E_CODEC_RET HalVencIosResetMiu(ST_HalVencIos *pstVencIos);

E_CODEC_RET HalVencIosAddOutBuffer(ST_HalVencIos *pstVencIos, ST_VencBuf *pstBspBufferInfo);

E_CODEC_RET HalVencPreReset(ST_HalVencIos *pstVencIos);

E_CODEC_RET HalVencIosAbortFrame(ST_HalVencIos *pstVencIos, uint8 u8AbortFrameId, ST_HalFrameParam *pstFrameParam);

E_CODEC_RET HalVencIosEnableHskMode(ST_HalVencIos *pstVencIos, uint8 u8EnableHskMode);

E_CODEC_RET HalVencIosDebugDumpDbgWriteFile(char *u8FileName, uint32 u32DumpLen, ST_HalVencIos *pstVencIos, uint32 u32BaseValue);

E_CODEC_RET HalVencIosDebugDumpDebugReg(ST_HalVencIos *pstVencIos);

E_CODEC_RET HalVencIosDebugDumpRiscReg(ST_HalVencIos *pstVencIos);

E_CODEC_RET HalVencIosSetTraceDumpParams(ST_HalVencIos *pstVencIos, uint8 u8DumpBusEnable, uint64 u64Event, uint32 u32WrapEvent, ST_VencBuf *pstBusDumpBuf, ST_VencBuf *pstEventDumpBuf, void *pDefRegBuf);

E_CODEC_RET HalVencIosDumpBufToFile(ST_HalVencIos *pstVencIos, char *u8FileName, void *pStartVirAddr, uint32 u32Size);

E_CODEC_RET HalVencIosGetTraceDumpReg(ST_HalVencIos *pstVencIos, char *u8FileName);

#endif
