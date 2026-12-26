#ifndef _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC_DEV_H_
#define _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC_DEV_H_

#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/ifado/venc/sstar_v5/venc/inc/hal_venc_common.h"
#include "../../../hal/ifado/venc/sstar_v5/venc/inc/hal_venc_ios.h"
#include "cam_os_wrapper.h"
#include "drv_venc_dev_resource.h"

extern uint32 g_u32ScdnMode;

extern uint8 g_u8VenParaCfgPath[128];

extern uint16 g_u16VenMiuPChn;

typedef enum
{
    E_VENC_CMDQ_OFF = 0,
    E_VENC_CMDQ_SAD = 1,
    E_VENC_CMDQ_SCDN = 2,
} E_VENC_CMDQ;

typedef struct
{
    CamOsMutex_t stDevUserMutex;
    CamOsMutex_t stDevHwMutex;
    uint8 u8UserCnt;
    uint8 u8ContextCnt;
    uint8 u8DevInited;
    int8 s8SliceDoneCtxId;
    uint16 u16IrqNum;
    uint32 u32DevId;
    void *pContext[64];
    void *pHwTimeoutInst;
    uint8 u8PreReset;
    ST_DrvVencEnv stDrvVencEnv;
    ST_HalVencIos *pstVencIos;
    EncMMACB stVencMmaCb;
    void (*pIsrCB)(int, void *);
    void (*pResetCB)(int, void *);
    ST_VencBuf stDevMixBuf;
    ST_VencBuf stRegBuf;
    ST_VencBuf stDumpRegBuf;
    ST_VencBuf stFrameDumpBuf;
    ST_VencBuf stVencCtrlBuf;
    ST_VencBuf stRiskItcmBuf;
    ST_VencBuf stRiskDtcmBuf;
    ST_VencBuf stRamLogBuf;
    ST_VencBuf stEntropyBuf1;
    ST_VencBuf stRdoCdfInitValBuf;
    ST_VencBuf stEntropyCdfInitValBuf;
    ST_VencBuf stTraceDumpEventBuf;
    ST_VencBuf stTraceDumpBusBuf;
    uint64 u64TraceDumpEvent;
    uint32 u32DumpWrapEvent;
    uint8 u8TraceDumpBusEnable;
    uint8 u8RiscvLogEnable;
    void *pstDefaultRegBuf;
    uint16 u16RegisterNum;
    uint16 u16MaxWidth[2];
    uint16 u16MaxHeight[2];
    uint32 u32DevIsrCnt;
    uint32 u32DevDoneIsrCnt;
    uint32 u32CmdqRegBase;
    int32 s32CmdqId;
    void *pCmdq;
    E_VENC_CMDQ enNeedCmdq;
    uint8 *pau8VencHvsdFilterTable[2][2];
    uint16 au16Ratio[2];
} ST_DrvVencDev;

ST_DrvVencDev *DrvVenc50GetDev(uint32 u32DevId);

ST_DrvVencDev *DrvVenc50AllocDev(uint32 u32DevId);

void DrvVenc50ReleaseDev(uint32 u32DevId);

E_CODEC_RET DrvVencDevFire(ST_DrvVencDev *pstDrvVencDev, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

E_CODEC_RET DrvVencDevDone(ST_DrvVencDev *pstDrvVencDev, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

E_CODEC_RET DrvVencDevStreamOff(ST_DrvVencDev *pstDrvVencDev);

E_CODEC_RET DrvVencDev50Init(ST_DrvVencDev *pstDrvVencDev);

E_CODEC_RET DrvVencDev50Release(ST_DrvVencDev *pstDrvVencDev);

E_CODEC_RET DrvVencDevInit(ST_DrvVencDev *pstDrvVencDev, uint32 u32DevId);

E_CODEC_RET DrvVencDevSuspend(ST_DrvVencDev *pstDrvVencDev);

E_CODEC_RET DrvVencDevResume(ST_DrvVencDev *pstDrvVencDev);

E_CODEC_RET DrvVencAddOutBuffer(ST_DrvVencDev *pstDrvVencDev, ST_VencBuf *pstBspBufferInfo);

E_CODEC_RET DrvVencPreReset(ST_DrvVencDev *pstDrvVencDev);

E_CODEC_RET DrvVencAbortFrame(ST_DrvVencDev *pstDrvVencDev, uint8 u8AbortFrameId, ST_HalFrameParam *pstFrameParam);

E_CODEC_RET DrvVencEnableHskMode(ST_DrvVencDev *pstDrvVencDev, uint8 u8EnableHskMode);

uint32 DrvVencDevHandle2DevId(void *pDev);

E_CODEC_RET DrvVencDebugWriteDumpDbg(char *u8FileName, uint32 u32DumpLen, ST_DrvVencDev *pstVencDev, uint32 u32BaseValue);

E_CODEC_RET DrvVencDebugWriteDumpRiscReg(ST_DrvVencDev *pstVencDev);

E_CODEC_RET DrvVencDebugWriteDumpDebugReg(ST_DrvVencDev *pstVencDev);

E_CODEC_RET DrvVencSetTraceEventDump(ST_DrvVencDev *pstVencDev, uint64 u64DumpEvent, uint32 u32DumpWrapEvent, uint64 u64DumpBufSize);

E_CODEC_RET DrvVencDumpTraceToFile(ST_DrvVencDev *pstVencDev, uint8 *pu8DumpPath);

#endif
