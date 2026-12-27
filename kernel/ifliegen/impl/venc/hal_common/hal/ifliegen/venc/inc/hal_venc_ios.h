#ifndef _HAL_VENC_IOS_H_
#define _HAL_VENC_IOS_H_


#include "cam_os_wrapper.h"
#include "hal_venc_common.h"
#include "mhve_def.h"

typedef struct
{
    char *pu8LogBufferAddr;
    uint64 u64PhyAddr;
    uint32 u32LogBufferSize;
    uint32 u32CurLogSize;
    uint8 u8StopLogFlag;
} ST_HAL_VENC_TOP_RISC_LOG_BUFFER2_ARM;

typedef struct
{
    void *pVen0BankBase;
    void *pVen1BankBase;
    void *pVen2_0BankBase;
    void *pVen2_1BankBase;
    void *pVen2_2BankBase;
    void *pPreloadWpBankBase;
    void *pRingWpBankBase;
    void *pEncGpCtrlBase;
    void *pMiuNormalWayBase;
    void *pVen2BankBaseNeedAddBuf;
    ST_HAL_VENC_TOP_RISC_LOG_BUFFER2_ARM stTopRiscProcDump2Arm;
    uint8 u8FwInited;
    uint8 u8OverFlowChn;
    uint8 u8VenBlockScl;
    uint8 u8VenBlockWithIfc;
    uint8 u8SelectEntry;
    uint8 u8RdmaInvalid;
    uint8 u8RegRoWdmaStatusWhenSelect;
    uint16 u16SclLineWhenSelect;
    uint16 u16YPayloadSafetySize;
    uint16 u16YHeaderSafetySize;
    uint16 u16CHeaderSafetySize;
    uint32 u32RingBufSize[4];
    uint32 u32RingBufEnd[4];
    E_FRAME_STATUS eFrameStatus;
    ST_HAL_SEQ_PARAM *ppstSeqParam[3];
    ST_HAL_FRAME_PARAM *ppstFrameParam[3];
    ST_DRV_TOP_RISC_PRIV_PARAM *ppstPrivParam[3];
    u8 u8FifoPos;
    u16 u8BlockFlg[64];
    u16 u16SclLineCnt[64];
    u16 u16Ven0BlkCnt[64];
    u16 u16Ven1BlkCnt[64];
    u16 u16Ven2BlkCnt[64];
    u32 u32Timer[64];
} __attribute__((aligned(64))) ST_HAL_VENC_IOS;

#endif
