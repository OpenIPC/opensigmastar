#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../inc/linux/drv_scl_os.h"
#include "../inc/scl_dbg.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/infinity6b0/scl/inc/hal_scl_st.h"
#include "../inc/drv_scl_ctx.h"
#include "../inc/drv_scl_irq_st.h"
#include "../../../../../include/vpe/mhal_vpe_common.h"
#include "../../../../../include/vpe/mhal_vpe.h"
#include "../../../hal/infinity6b0/scl/inc/hal_scl_capability.h"
#include "../../../hal/common/inc/hal_scl_if.h"
#include "cam_os_wrapper.h"
#include "../inc/drv_scl_irq.h"
#include "../inc/drv_scl_interface.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define DRV_SCLIF_ERR(line, fmt, args...) \
    CamOsPrintf(KERN_WARNING "\033[1;31m[DRVSCLIF]%s@%d: " fmt "\033[m", __FUNCTION__, line, ##args)

#define DRV_SCL_DBG(mask, line, fmt, args...)                                                     \
    do                                                                                            \
    {                                                                                             \
        if (gbDbgMessageLv[2] & (mask))                                                           \
        {                                                                                         \
            CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING "[%s] [%s @ %d] " fmt                    \
                                          : KERN_DEBUG "[%s] [%s @ %d] " fmt,                     \
                        "DRV_SCL", __FUNCTION__, line, ##args);                                   \
        }                                                                                         \
    } while (0)

#define DRV_SCL_DBG_LV_PORT(port) (0x10 << ((port) & 0x3))

#define DRV_SCL_SIZE_LIMIT(x) (((x) >= 0xF00) ? 0xF00 : (x))

#define DRV_SCLIF_SW_MSG_VENC_FRAMECNT_REG 0x1A29F6

static MHalVpeDmaPort_e _DrvSclIfGetMhalPortId(HalVpeDmaPort_e enHalPortId);
static HalVpeDmaPort_e _DrvSclIfGetHalPortId(MHalVpeDmaPort_e enMhalPortId);
static HalSclDmaColorType_e _DrvSclIfGetHalDmaFormat(MHalPixelFormat_e enMhalPixelFmt);
static HalVpeDmaPort_e _DrvSclIfGetInputPort(MhalSclHandleConfig_t *pstMhalCtx);
static void _DrvSclIfProcessDbg(void *pstScHandler, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
static void _DrvSclIfSetFpsByPort(HalSclIrqScInts_t *pstSclHist, long long unsigned int u64Time, HalVpeDmaPort_e enHalPortId);
static inline void _DrvSclIfSetSclProcessHist(DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void _DrvSclIfSetProcessHist(HalSclHwCtxConfig_t *pstHalHwCtx, MhalSclHandleConfig_t *pstMhalCtx);
static inline void _DrvSclIfSetCmdqHandler(MhalSclHandleConfig_t *pstMhalCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
static inline unsigned char _DrvSclIfSetSizeHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclOutputSizeConfig_t *pstSizeCfg);
static inline void _DrvSclIfSetMirroFlipHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);
static inline void _DrvSclIfSetBufHandShakeHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVideoBufferInfo_t *pstVidBuffer, HalVpeDmaPort_e enHalPortId);
static inline void _DrvSclIfSetBufferHandler(MhalSclHandleConfig_t *pstMhalCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
static inline void _DrvSclIfFillMhalCtxSclInstance(MhalSclHandleConfig_t *pstMhalCtx, MHalVpeSclCreate_t *pstCreateCfg);
static void _DrvSclIfKeepAllocFunction(const MHalAllocPhyMem_t *pstAlloc);
static unsigned char _DrvSclIfExecQueryFunc(DrvSclCtxConfig_t *pstDrvCtx, HalQueryFuncConfig_t *pstQ);
static unsigned char _DrvSclIfExecSetSizeFunc(DrvSclCtxConfig_t *pstDrvCtx, MHalVpeDmaPort_e enMhalPortId);
static unsigned char _DrvSclIfExecSetBufferCfgFunc(DrvSclCtxConfig_t *pstDrvCtx);
void DrvSclIfInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
void DrvSclIfDeInit(void);
unsigned char DrvSclIfCreateSclInstance(const MHalAllocPhyMem_t *pstAlloc, const MHalVpeSclCreate_t *pstCreateCfg, void **ppvScHandler);
unsigned char DrvSclIfDestroySclInstance(void *pvScHandler);
unsigned char DrvSclIfInputConfig(void *pvScHandler, const MHalVpeSclInputSizeConfig_t *pstInputCfg);
unsigned char DrvSclIfCropConfig(void *pvScHandler, const MHalVpeSclCropConfig_t *pstCropCfg);
unsigned char DrvSclIfPreCropConfig(void *pvScHandler, const MHalVpeSclPreCropConfig_t *pstPreCropCfg);
unsigned char DrvSclIfPortSizeConfig(void *pvScHandler, const MHalVpeSclOutputSizeConfig_t *pstSizeCfg);
unsigned char DrvSclIfRotationConfig(void *pvScHandler, const MHalVpeSclRotationConfig_t *pstRotCfg);
unsigned char DrvSclIfMirrorFlipConfig(void *pvScHandler, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);
unsigned char DrvSclIfDmaPortConfig(void *pvScHandler, const MHalVpeSclDmaConfig_t *pstDmaCfg);
unsigned char DrvSclIfProcess(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
unsigned char DrvSclIfSetWaitDone(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait);
void DrvSclIfSetbHist(unsigned char bEn);
inline unsigned char DrvSclIfGetbHist(void);
unsigned char DrvSclIfGetQpHistogram(void *pvScHandler, MHalVpeDmaPort_e enMhalPortId, long unsigned int *pu32QpHistogram);
long unsigned int DrvSclIfGetIrqNum(long unsigned int u32MhalIrqMode);
unsigned char DrvSclIfEnableIrq(long unsigned int u32MhalIrqMode);
MHalVpeIrqStatus_e DrvSclIfCheckIrq(long unsigned int u32MhalIrqMode);
unsigned char DrvSclIfGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);

static MHalVpeDmaPort_e _DrvSclIfGetMhalPortId(HalVpeDmaPort_e enHalPortId)
{
    MHalVpeDmaPort_e enMhalPortId;

    switch (enHalPortId)
    {
        case E_HAL_SCL_OUTPUT_PORT0:
            enMhalPortId = E_MHAL_SCL_OUTPUT_PORT0;
            break;
        case E_HAL_SCL_OUTPUT_PORT1:
            enMhalPortId = E_MHAL_SCL_OUTPUT_PORT1;
            break;
        case E_HAL_SCL_OUTPUT_PORT2:
            enMhalPortId = E_MHAL_SCL_OUTPUT_PORT2;
            break;
        case E_HAL_SCL_INPUT_PORT:
            enMhalPortId = E_MHAL_M2M_INPUT_PORT;
            break;
        default:
            enMhalPortId = E_MHAL_DMA_PORT_MAX;
            break;
    }
    return enMhalPortId;
}

static HalVpeDmaPort_e _DrvSclIfGetHalPortId(MHalVpeDmaPort_e enMhalPortId)
{
    if ((((enMhalPortId != E_MHAL_SCL_OUTPUT_PORT0) && (enMhalPortId != E_MHAL_SCL_OUTPUT_PORT1)) && (enMhalPortId != E_MHAL_SCL_OUTPUT_PORT2)) && ((enMhalPortId != E_MHAL_SCL_OUTPUT_PORT3 && (enMhalPortId != E_MHAL_M2M_INPUT_PORT))))
    {
        if (enMhalPortId == E_MHAL_ROT_WDMA_PORT)
        {
            enMhalPortId = E_HAL_SCL_FRAMEBUFDMA_PORT;
        }
        else
        {
            enMhalPortId = E_HAL_DMA_PORT_MAX;
        }
    }
    return enMhalPortId;
}

static HalSclDmaColorType_e _DrvSclIfGetHalDmaFormat(MHalPixelFormat_e enMhalPixelFmt)
{
    HalSclDmaColorType_e enHalColorType;

    switch (enMhalPixelFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
            enHalColorType = E_HAL_SCLDMA_COLOR_YUYV422;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
            enHalColorType = E_HAL_SCLDMA_COLOR_YVYU422;
            break;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            enHalColorType = E_HAL_SCLDMA_COLOR_YCSep422;
            break;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            enHalColorType = E_HAL_SCLDMA_COLOR_NV12;
            break;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            enHalColorType = E_HAL_SCLDMA_COLOR_NV21;
            break;
        case E_MHAL_PIXEL_FRAME_YUV_MST_420:
            enHalColorType = E_HAL_SCLDMA_COLOR_NV12;
            break;
        case E_MHAL_PIXEL_FRAME_ABGR8888:
            enHalColorType = E_HAL_SCLDMA_COLOR_RGBA;
            break;
        case E_MHAL_PIXEL_FRAME_BGRA8888:
            enHalColorType = E_HAL_SCLDMA_COLOR_ARGB;
            break;
        case E_MHAL_PIXEL_FRAME_ARGB8888:
            enHalColorType = E_HAL_SCLDMA_COLOR_BGRA;
            break;
        default:
            enHalColorType = E_HAL_SCLDMA_COLOR_NUM;
            break;
    }
    return enHalColorType;
}

static HalVpeDmaPort_e _DrvSclIfGetInputPort(MhalSclHandleConfig_t *pstMhalCtx)
{
    HalVpeDmaPort_e HVar1;
    HalSclOutputMode_e HVar2;

    if ((pstMhalCtx != NULL) && (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA))
    {
        return E_HAL_SCL_INPUT_PORT;
    }
    HVar2 = pstMhalCtx->eOutMode;
    if ((int)(HVar2 << 0x1f) < 0)
    {
        return E_HAL_SCL_OUTPUT_PORT0;
    }
    if ((int)(HVar2 << 0x1e) < 0)
    {
        return E_HAL_SCL_OUTPUT_PORT1;
    }
    if ((HVar2 & E_HAL_SCL_OUTPUT_MODE_PORT2) == E_HAL_SCL_OUTPUT_MODE_INVALID)
    {
        HVar1 = E_HAL_DMA_PORT_MAX;
    }
    else
    {
        HVar1 = E_HAL_SCL_OUTPUT_PORT2;
    }
    return HVar1;
}

static void _DrvSclIfProcessDbg(void *pstScHandler, const MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    u16 uVar1;
    MHalVpeDmaPort_e MVar2;
    u8 *puVar3;
    HalVpeDmaPort_e enHalPortId;
    int iVar4;

    if (pstScHandler != NULL)
    {
        iVar4 = *(int *)((int)pstScHandler + 0x1c);
        uVar1 = *(u16 *)((int)pstScHandler + 2);
        if (iVar4 != 0)
        {
            enHalPortId = E_HAL_SCL_OUTPUT_PORT0;
            MVar2 = E_MHAL_SCL_OUTPUT_PORT0;
            while( true )
            {
                if ((*(char *)(enHalPortId * 0xf0 + iVar4 + 0xed) != 0) && ((0x10 << (MVar2 & 0xff) & (u32)gbDbgMessageLv[2]) != 0))
                {
                    if (gbDbgMessageLv[6] == 0)
                    {
                        puVar3 = "\0017[%s] [%s @ %d] Inst [%hu] Port [%ld] En [%hhd] PhyAddr {0x%llx,0x%llx,0x%llx} Stride:{0x%x,0x%x,0x%x}\n";
                    }
                    else
                    {
                        puVar3 = "\0014[%s] [%s @ %d] Inst [%hu] Port [%ld] En [%hhd] PhyAddr {0x%llx,0x%llx,0x%llx} Stride:{0x%x,0x%x,0x%x}\n";
                    }
                    CamOsPrintf(puVar3,"DRV_SCL",__FUNCTION__,0xa0,uVar1,MVar2, pstBuffer->stCfg[MVar2].bEn,
                                pstBuffer->stCfg[MVar2].stBufferInfo.u64PhyAddr[0], pstBuffer->stCfg[MVar2].stBufferInfo.u64PhyAddr[1],
                                pstBuffer->stCfg[MVar2].stBufferInfo.u64PhyAddr[2], pstBuffer->stCfg[MVar2].stBufferInfo.u32Stride[0],
                                pstBuffer->stCfg[MVar2].stBufferInfo.u32Stride[1], pstBuffer->stCfg[MVar2].stBufferInfo.u32Stride[2]);
                }
                enHalPortId = enHalPortId + E_HAL_SCL_OUTPUT_PORT1;
                if (enHalPortId == E_HAL_DMA_PORT_MAX) break;
                MVar2 = _DrvSclIfGetMhalPortId(enHalPortId);
            }
        }
    }
}

static void _DrvSclIfSetFpsByPort(HalSclIrqScInts_t *pstSclHist, long long unsigned int u64Time, HalVpeDmaPort_e enHalPortId)
{
    unsigned int u32Temp;

    if (pstSclHist->u32PortProcessCount[enHalPortId] >= 1000)
    {
        u32Temp = (unsigned int)(u64Time - pstSclHist->u64FPSTimestamp[enHalPortId]) / pstSclHist->u32PortProcessCount[enHalPortId];
        pstSclHist->u32PortProcessCount[enHalPortId] = 0;
        if (u32Temp)
        {
            pstSclHist->u32PortFps[enHalPortId] = 10000000 / u32Temp;
            pstSclHist->u64FPSTimestamp[enHalPortId] = u64Time;
        }
    }
    if (pstSclHist->u64FPSTimestamp[enHalPortId] == 0)
    {
        pstSclHist->u64FPSTimestamp[enHalPortId] = u64Time;
    }
}

static inline void _DrvSclIfSetSclProcessHist(DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclIrqSetSclInts(pstHalHwCtx->enIRQType, enDrvIrqIntsType, u64Time);
    switch (enDrvIrqIntsType)
    {
        case E_DRV_SCL_IRQ_PROCESSCNT:
            pstHalHwCtx->stSclInts.u32ProcessFence = (unsigned int)u64Time & 0xFFFF;
            pstHalHwCtx->stSclInts.u32ProcessCount++;
            break;
        case E_DRV_SCL_IRQ_ADDPORT0QUEUE:
            pstHalHwCtx->stSclInts.u32PortProcessCount[E_HAL_SCL_OUTPUT_PORT0]++;
            pstHalHwCtx->stSclInts.u32PortProcessTotalCount[E_HAL_SCL_OUTPUT_PORT0]++;
            _DrvSclIfSetFpsByPort(&pstHalHwCtx->stSclInts, u64Time, E_HAL_SCL_OUTPUT_PORT0);
            break;
        case E_DRV_SCL_IRQ_ADDPORT1QUEUE:
            pstHalHwCtx->stSclInts.u32PortProcessCount[E_HAL_SCL_OUTPUT_PORT1]++;
            pstHalHwCtx->stSclInts.u32PortProcessTotalCount[E_HAL_SCL_OUTPUT_PORT1]++;
            _DrvSclIfSetFpsByPort(&pstHalHwCtx->stSclInts, u64Time, E_HAL_SCL_OUTPUT_PORT1);
            break;
        case E_DRV_SCL_IRQ_ADDPORT2QUEUE:
            pstHalHwCtx->stSclInts.u32PortProcessCount[E_HAL_SCL_OUTPUT_PORT2]++;
            pstHalHwCtx->stSclInts.u32PortProcessTotalCount[E_HAL_SCL_OUTPUT_PORT2]++;
            _DrvSclIfSetFpsByPort(&pstHalHwCtx->stSclInts, u64Time, E_HAL_SCL_OUTPUT_PORT2);
            break;
        default:
            break;
    }
}

static inline void _DrvSclIfSetProcessHist(HalSclHwCtxConfig_t *pstHalHwCtx, MhalSclHandleConfig_t *pstMhalCtx)
{
    static long long unsigned int u64Cnt;
    long long unsigned int u64Time;
    HalVpeDmaPort_e enPortId;

    u64Time = DrvSclOsGetSystemTimeStamp();

    if (pstMhalCtx && pstMhalCtx->enTopIn == E_HAL_VPE_INPUT_MODE_REALTIME_CAM_MODE && pstMhalCtx->eInst == E_HAL_VPE_SCL_MAIN)
    {
        if (DrvSclIrqGetIsCMDQIdle())
        {
            DrvSclIrqSetCMDQIdle(FALSE);
            if (DrvSclIrqGetIsBlankingRegion(pstHalHwCtx->enIRQType))
            {
                _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_PROCESSLATE, u64Time, pstHalHwCtx);
            }
            else
            {
                _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_PROCESSDROP, u64Time, pstHalHwCtx);
            }
        }
    }

    if (DrvSclIfGetbHist())
    {
        if (pstMhalCtx && pstMhalCtx->enTopIn == E_HAL_VPE_INPUT_MODE_REALTIME_CAM_MODE && pstMhalCtx->eInst == E_HAL_VPE_SCL_MAIN)
        {
            u64Cnt++;
            u64Cnt = u64Cnt & 0xFFFF;
            _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_PROCESSDIFF, u64Time, pstHalHwCtx);
            pstMhalCtx->stCtx.u16FenceId = (short unsigned int)u64Cnt;
            _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_PROCESSCNT, u64Cnt, pstHalHwCtx);
        }
        for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enPortId++)
        {
            if (pstMhalCtx->stCtx.bEn[enPortId])
            {
                _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_ADDPORT0QUEUE << enPortId, u64Time, pstHalHwCtx);
            }
        }
    }
}

static inline void _DrvSclIfSetCmdqHandler(MhalSclHandleConfig_t *pstMhalCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    pstMhalCtx->CmdqHandler = pstCmdQInf;
}

static inline void _DrvSclIfSetMirroFlipHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg)
{
    HalVpeDmaPort_e enHalPortId;

    enHalPortId = _DrvSclIfGetHalPortId(pstMFCfg->enOutPort);
    if (enHalPortId < E_HAL_DMA_PORT_MAX)
    {
        pstMhalCtx->stCtx.bFlip[enHalPortId] = pstMFCfg->bFlip;
        pstMhalCtx->stCtx.bMirror[enHalPortId] = pstMFCfg->bMirror;
    }
}

static inline void _DrvSclIfSetBufHandShakeHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVideoBufferInfo_t *pstVidBuffer, HalVpeDmaPort_e enHalPortId)
{
    HalSclDmaOutputJpeHandShakeConfig_t *pstJpeHkInfo = &pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpeHkInfo;
    HalSclDmaOutputVencHandShakeCofig_t *pstVencHkInfo = &pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stVencHkInfo;
    HalVpeWDMAType_e enWdmaType = pstMhalCtx->stCtx.enWdmaType[enHalPortId];

    pstJpeHkInfo->enPortId = enHalPortId;
    pstJpeHkInfo->bJpeHkEn = (enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI || enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
                              || enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? TRUE : FALSE;
    pstJpeHkInfo->bEmi = (enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI || enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? TRUE : FALSE;
    pstJpeHkInfo->bRingEn = (enWdmaType == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? TRUE : FALSE;
    pstJpeHkInfo->u16FrameIdx = pstVidBuffer->u16FrameIdx;
    pstJpeHkInfo->u16RingBufStartLine = pstVidBuffer->u16RingBufStartLine;
    pstJpeHkInfo->u16RingBufHeight = pstVidBuffer->u16RingBufHeight;
    DrvSclOsMemcpy(pstJpeHkInfo->u64PhyEndAddr, pstVidBuffer->u64PhyEndAddr, sizeof(pstVidBuffer->u64PhyEndAddr));
    DrvSclOsMemcpy(pstJpeHkInfo->u64PhyRingStartAddr, pstVidBuffer->u64PhyRingStartAddr, sizeof(pstVidBuffer->u64PhyRingStartAddr));

    pstVencHkInfo->enPortId = enHalPortId;
    pstVencHkInfo->bHkRing = (pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING) ? TRUE : FALSE;
    pstVencHkInfo->bHkDual = (pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL) ? TRUE : FALSE;
    pstVencHkInfo->u16FrameIdx = pstVidBuffer->u16FrameIdx;
    pstVencHkInfo->u16RingBufStartLine = pstVidBuffer->u16RingBufStartLine;
    pstVencHkInfo->u16RingBufHeight = pstVidBuffer->u16RingBufHeight;
    DrvSclOsMemcpy(pstVencHkInfo->u64PhyEndAddr, pstVidBuffer->u64PhyEndAddr, sizeof(pstVidBuffer->u64PhyEndAddr));
    DrvSclOsMemcpy(pstVencHkInfo->u64PhyRingStartAddr, pstVidBuffer->u64PhyRingStartAddr, sizeof(pstVidBuffer->u64PhyRingStartAddr));
}

static inline void _DrvSclIfSetBufferHandler(MhalSclHandleConfig_t *pstMhalCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    HalVpeDmaPort_e enHalPortId;
    MHalVpeDmaPort_e enMhalPortId;

    _DrvSclIfSetCmdqHandler(pstMhalCtx, pstCmdQInf);
    for (enHalPortId = 0; enHalPortId < E_HAL_DMA_PORT_MAX; enHalPortId++)
    {
        enMhalPortId = _DrvSclIfGetMhalPortId(enHalPortId);
        pstMhalCtx->stCtx.bEn[enHalPortId] = pstBuffer->stCfg[enMhalPortId].bEn;
        DrvSclOsMemcpy(pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].u32Stride, pstBuffer->stCfg[enMhalPortId].stBufferInfo.u32Stride,
                       sizeof(pstBuffer->stCfg[enMhalPortId].stBufferInfo.u32Stride));
        DrvSclOsMemcpy(pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].u64PhyAddr, pstBuffer->stCfg[enMhalPortId].stBufferInfo.u64PhyAddr,
                       sizeof(pstBuffer->stCfg[enMhalPortId].stBufferInfo.u64PhyAddr));
        _DrvSclIfSetBufHandShakeHandler(pstMhalCtx, &pstBuffer->stCfg[enMhalPortId].stBufferInfo, enHalPortId);
    }
}

static void _DrvSclIfKeepAllocFunction(const MHalAllocPhyMem_t *pstAlloc)
{
    DrvSclOsAllocPhyMem_t pfAlloc;

    DrvSclOsMemset(&pfAlloc, 0, sizeof(DrvSclOsAllocPhyMem_t));
    if (pstAlloc)
    {
        pfAlloc.SclOsAlloc = (int (*)(unsigned char *, unsigned int, long long unsigned int *))pstAlloc->alloc;
        pfAlloc.SclOsFree = (int (*)(long long unsigned int))pstAlloc->free;
        pfAlloc.SclOsmap = (void *(*)(long long unsigned int, unsigned int, unsigned char))pstAlloc->map;
        pfAlloc.SclOsunmap = pstAlloc->unmap;
        pfAlloc.SclOsflush_cache = (int (*)(void *, unsigned int))pstAlloc->flush_cache;
    }
    else
    {
        pfAlloc.SclOsAlloc = NULL;
        pfAlloc.SclOsFree = NULL;
        pfAlloc.SclOsmap = NULL;
        pfAlloc.SclOsunmap = NULL;
        pfAlloc.SclOsflush_cache = NULL;
    }
    DrvSclOsKeepAllocFunction(&pfAlloc);
}

static unsigned char _DrvSclIfExecQueryFunc(DrvSclCtxConfig_t *pstDrvCtx, HalQueryFuncConfig_t *pstQ)
{
    HalSclQuery(&pstDrvCtx->stCtx, pstQ);
    if (pstQ->stOutQ.enQueryRet == E_HAL_QUERY_SCL_OK)
    {
        if (pstQ->stOutQ.pfForSet)
        {
            pstQ->stOutQ.pfForSet(&pstDrvCtx->stCtx, pstQ->stInQ.pCfg);
        }
        if (pstQ->stOutQ.pfForPatch)
        {
            pstQ->stOutQ.pfForPatch(&pstDrvCtx->stCtx, pstQ->stOutQ.pPatch);
        }
    }
    return pstQ->stOutQ.enQueryRet;
}

static unsigned char _DrvSclIfExecSetSizeFunc(DrvSclCtxConfig_t *pstDrvCtx, MHalVpeDmaPort_e enMhalPortId)
{
    u8 uVar1;
    HalVpeDmaPort_e HVar2;
    HalVpeDmaPort_e HVar3;
    u8 uVar4;
    HalQueryFuncConfig_t stQ;
    HalSetSizeConfig_t stCfg;

    uVar4 = 1;
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_SIZECONFIG;
    stQ.stInQ.pCfg = &stCfg;
    HVar2 = _DrvSclIfGetHalPortId(enMhalPortId);
    stQ.stInQ.u32CfgSize = 0x48;
    stQ.stInQ.enCfgPortId = HVar2;
    for (HVar3 = E_HAL_SCL_OUTPUT_PORT0; HVar3 < E_HAL_DMA_PORT_MAX; HVar3 += E_HAL_SCL_OUTPUT_PORT1)
    {
        stQ.stInQ.enPortId = HVar3;
        uVar1 = _DrvSclIfExecQueryFunc(pstDrvCtx,&stQ);
        if (((HVar2 == HVar3) && (uVar1 != 0)) && (uVar1 != 5))
            uVar4 = 0;
    }
    return uVar4;
}

static unsigned char _DrvSclIfExecSetBufferCfgFunc(DrvSclCtxConfig_t *pstDrvCtx)
{
    u8 uVar2;
    HalVpeDmaPort_e HVar3;
    HalQueryFuncConfig_t stQ;
    HalSetProcessConfig_t stCfg;

    uVar2 = 1;
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_PROCESS;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.u32CfgSize = 200;
    for (HVar3 = E_HAL_SCL_OUTPUT_PORT0; HVar3 < E_HAL_DMA_PORT_MAX; HVar3 += E_HAL_SCL_OUTPUT_PORT1)
    {
        stQ.stInQ.enPortId = HVar3;
        if (_DrvSclIfExecQueryFunc(pstDrvCtx,&stQ) == 0)
            uVar2 = uVar2 + 1;
    }
    return uVar2;
}

void DrvSclIfInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    _DrvSclIfKeepAllocFunction(pstAlloc);
    DrvSclOsSetAccessRegMode(E_DRV_SCLOS_AccessReg_CPU);
    DrvSclIrqInit();
    DrvSclCtxInit();
    HalSclInit();
    DrvSclModuleClkInit();
    DrvSclOsSetAccessRegMode(E_DRV_SCLOS_AccessReg_CMDQ);
}

void DrvSclIfDeInit(void)
{
    HalSclDeInit();
    DrvSclCtxDeInit();
    DrvSclIrqExit();
    _DrvSclIfKeepAllocFunction(NULL);
    DrvSclOsSetAccessRegMode(E_DRV_SCLOS_AccessReg_CPU);
    DrvSclModuleClkDeInit();
}

unsigned char DrvSclIfCreateSclInstance(const MHalAllocPhyMem_t *pstAlloc, const MHalVpeSclCreate_t *pstCreateCfg, void **ppvScHandler)
{
    u8 uVar1;
    DrvSclCtxConfig_t *pstDrvCtx;
    u8 *puVar2;
    void *pvVar3;
    u32 uVar4;
    u32 uVar5;
    void *pvVar6;
    u32 uVar7;
    u16 uVar8;
    MHalVpeTopInputMode_e MVar9;
    MHalSclInputPortMode_e MVar10;
    void *pvVar11;
    void *pvVar12;
    int iVar13;
    u16 *puVar14;

    _DrvSclIfKeepAllocFunction(pstAlloc);
    pstDrvCtx = DrvSclCtxAllocate(E_DRV_SCL_CTX_ID_SC_ALL);
    if (pstDrvCtx == NULL)
    {
        puVar2 = "\0014\x1b[1;31m[DRVSCLIF]%s@%d: SclCtxAllocate Fail\n\x1b[m";
        uVar7 = 0x2fc;
    }
    else
    {
        *ppvScHandler = pstDrvCtx;
        pvVar11 = (pstDrvCtx->stCtx).pvSclMhalCtx;
        *(u32 *)((int)pvVar11 + 0x2a0) = (u32)(pstCreateCfg->enSclInstance == E_MHAL_VPE_SCL_SUB);
        MVar9 = pstCreateCfg->enTopIn;
        if ((MVar9 != E_MHAL_VPE_INPUT_MODE_FRAMEBUF_DVR_MODE) && (MVar9 != E_MHAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE))
        {
            if (MVar9 == E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE)
            {
                MVar9 = E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE;
            }
            else
            {
                MVar9 = E_MHAL_VPE_INPUT_MODE_INVALID;
            }
        }
        *(MHalVpeTopInputMode_e *)((int)pvVar11 + 0x2a4) = MVar9;
        MVar10 = pstCreateCfg->enInputPortMode;
        if ((((MVar10 != E_MHAL_SCL_INPUT_MODE_REAL_TIME) && (MVar10 != E_MHAL_SCL_INPUT_MODE_RDMA)) && (MVar10 != E_MHAL_SCL_INPUT_MODE_LDC)) && (MVar10 != E_MHAL_SCL_INPUT_MODE_ROTATION))
        {
            if (MVar10 == E_MHAL_SCL_INPUT_MODE_RSC)
            {
                MVar10 = E_MHAL_SCL_INPUT_MODE_RSC;
            }
            else
            {
                MVar10 = E_MHAL_SCL_INPUT_MODE_REAL_TIME;
            }
        }
        *(MHalSclInputPortMode_e *)((int)pvVar11 + 0x2a8) = MVar10;
        iVar13 = 0;
        *(u32 *)((int)pvVar11 + 0x2ac) = 0;
        uVar4 = pstCreateCfg->enOutmode & 1;
        *(u32 *)((int)pvVar11 + 0x2ac) = uVar4;
        uVar4 = pstCreateCfg->enOutmode & 2 | uVar4;
        *(u32 *)((int)pvVar11 + 0x2ac) = uVar4;
        uVar4 = uVar4 | pstCreateCfg->enOutmode & 4;
        *(u32 *)((int)pvVar11 + 0x2ac) = uVar4;
        uVar4 = uVar4 | pstCreateCfg->enOutmode & 8;
        *(u32 *)((int)pvVar11 + 0x2ac) = uVar4;
        uVar4 = uVar4 | pstCreateCfg->enOutmode & 0x100;
        *(u32 *)((int)pvVar11 + 0x2ac) = uVar4;
        uVar4 = uVar4 | pstCreateCfg->enOutmode & 0x200;
        *(u32 *)((int)pvVar11 + 0x2ac) = uVar4;
        if (pstCreateCfg->enInputPortMode - E_MHAL_SCL_INPUT_MODE_RDMA < 4)
        {
            uVar5 = 0x10;
        }
        else
        {
            uVar5 = 0;
        }
        *(u32 *)((int)pvVar11 + 0x2ac) = uVar4 | uVar5;
        uVar8 = (pstCreateCfg->stMaxWin).u16Width;
        if (0xa7f < uVar8)
        {
            uVar8 = 0xa80;
        }
        *(u16 *)((int)pvVar11 + 0x246) = uVar8;
        uVar8 = (pstCreateCfg->stMaxWin).u16Width;
        *(u32 *)((int)pvVar11 + 0x248) = 0;
        *(u32 *)((int)pvVar11 + 0x24c) = 0;
        if (0xa7f < uVar8)
        {
            uVar8 = 0xa80;
        }
        *(u8 *)((int)pvVar11 + 0x200) = 0;
        *(u16 *)((int)pvVar11 + 0x244) = uVar8;
        *(u16 *)((int)pvVar11 + 0x202) = 0;
        *(u16 *)((int)pvVar11 + 0x204) = 0;
        uVar8 = (pstCreateCfg->stMaxWin).u16Width;
        if (0xa7f < uVar8)
        {
            uVar8 = 0xa80;
        }
        *(u16 *)((int)pvVar11 + 0x208) = uVar8;
        uVar8 = (pstCreateCfg->stMaxWin).u16Width;
        *(u16 *)((int)pvVar11 + 0x296) = 0;
        if (0xa7f < uVar8)
        {
            uVar8 = 0xa80;
        }
        *(u16 *)((int)pvVar11 + 0x206) = uVar8;
        DrvSclOsMemset((void *)((int)pvVar11 + 8),0,0x1f8);
        puVar14 = (u16 *)((int)pvVar11 + 0x28e);
        pvVar3 = pvVar11;
        pvVar6 = pvVar11;
        pvVar12 = pvVar11;
        do
        {
            uVar8 = (pstCreateCfg->stMaxWin).u16Height;
            iVar13 = iVar13 + 1;
            if (0xa7f < uVar8)
            {
                uVar8 = 0xa80;
            }
            *(u16 *)((int)pvVar11 + 0x22e) = uVar8;
            uVar8 = (pstCreateCfg->stMaxWin).u16Width;
            if (0xa7f < uVar8)
            {
                uVar8 = 0xa80;
            }
            *(u16 *)((int)pvVar11 + 0x22c) = uVar8;
            *(u32 *)((int)pvVar3 + 0x250) = 2;
            *(u8 *)((int)pvVar12 + 0x25c) = 0;
            *(u8 *)((int)pvVar12 + 0x25f) = 0;
            *(u32 *)((int)pvVar3 + 0x264) = 0;
            *(u8 *)((int)pvVar12 + 0x270) = 0;
            *(u8 *)((int)pvVar12 + 0x273) = 0;
            *(u32 *)((int)pvVar3 + 0x278) = 0;
            *(u32 *)((int)pvVar3 + 0x284) = 0;
            puVar14 = puVar14 + 1;
            *puVar14 = 0;
            *(u8 *)((int)pvVar6 + 0x20a) = 0;
            *(u16 *)((int)pvVar6 + 0x20c) = 0;
            *(u16 *)((int)pvVar6 + 0x20e) = 0;
            uVar8 = (pstCreateCfg->stMaxWin).u16Height;
            if (0xa7f < uVar8)
            {
                uVar8 = 0xa80;
            }
            *(u16 *)((int)pvVar6 + 0x212) = uVar8;
            uVar8 = (pstCreateCfg->stMaxWin).u16Width;
            if (0xa7f < uVar8)
            {
                uVar8 = 0xa80;
            }
            *(u16 *)((int)pvVar6 + 0x210) = uVar8;
            pvVar11 = (void *)((int)pvVar11 + 8);
            pvVar3 = (void *)((int)pvVar3 + 4);
            pvVar6 = (void *)((int)pvVar6 + 10);
            pvVar12 = (void *)((int)pvVar12 + 1);
        } while (iVar13 != 3);
        uVar1 = HalSclCreateChannel(&pstDrvCtx->stCtx);
        if (uVar1 == 0)
        {
            return 1;
        }
        DrvSclCtxFree(pstDrvCtx);
        puVar2 = "\0014\x1b[1;31m[DRVSCLIF]%s@%d: Create Inst Fail\n\x1b[m";
        uVar7 = 0x2f6;
    }
    CamOsPrintf(puVar2,__FUNCTION__,uVar7);
    return 0;
}

unsigned char DrvSclIfDestroySclInstance(void *pvScHandler)
{
    u8 uVar1;
    u8 *puVar2;
    DrvSclCtxLastCtxType_e DVar3;
    u32 uVar4;
    bool bVar5;
    HalQueryFuncConfig_t stQ;

    if (pvScHandler == NULL)
    {
        puVar2 = "\0014\x1b[1;31m[DRVSCLIF]%s@%d: Handler is Empty\n\x1b[m";
        uVar4 = 0x30b;
    }
    else
    {
        DVar3 = DrvSclCtxIsLastHandler(pvScHandler);
        if ((DVar3 & E_DRV_SCL_CTX_LAST_SC_ALL) != E_DRV_SCL_CTX_LAST_SC_NONE)
        {
            HalSclCloseHw((void *)((int)pvScHandler + 8));
        }
        if (DVar3 == E_DRV_SCL_CTX_LAST_SC_ALL)
        {
            __memzero(&stQ,0x24);
            stQ.stInQ.enQF = E_HAL_QUERY_SCL_RESET;
            stQ.stInQ.pCfg = NULL;
            stQ.stInQ.u32CfgSize = 0;
            uVar1 = _DrvSclIfExecQueryFunc(pvScHandler,&stQ);
            bVar5 = uVar1 == 0;
        }
        else
        {
            bVar5 = true;
        }
        uVar1 = DrvSclCtxFree(pvScHandler);
        if (uVar1 != 0)
        {
            return bVar5;
        }
        puVar2 = "\0014\x1b[1;31m[DRVSCLIF]%s@%d: SclCtx Free Fail\n\x1b[m";
        uVar4 = 0x328;
    }
    CamOsPrintf(puVar2,__FUNCTION__,uVar4);
    return 0;
}

unsigned char DrvSclIfInputConfig(void *pvScHandler, const MHalVpeSclInputSizeConfig_t *pstInputCfg)
{
    MS_U16 MVar1;
    u8 uVar2;
    HalSclDmaColorType_e HVar3;
    int iVar4;
    char *pcVar5;
    int iVar6;
    int iVar7;
    bool bVar8;
    bool bVar9;
    HalQueryFuncConfig_t stQ;
    HalSetInputConfig_t stCfg;

    iVar6 = *(int *)((int)pvScHandler + 0x18);
    MVar1 = pstInputCfg->u16Width;
    bVar8 = *(MS_U16 *)(iVar6 + 0x244) != MVar1;
    if (bVar8)
    {
        *(u8 *)(iVar6 + 0x298) = 0;
        *(MS_U16 *)(iVar6 + 0x244) = MVar1;
    }
    MVar1 = pstInputCfg->u16Height;
    bVar9 = *(MS_U16 *)(iVar6 + 0x246) != MVar1;
    if (bVar9)
    {
        *(MS_U16 *)(iVar6 + 0x246) = MVar1;
        *(u8 *)(iVar6 + 0x298) = 0;
    }
    HVar3 = E_HAL_SCLDMA_COLOR_YUYV422;
    if (pstInputCfg->ePixelFormat != E_MHAL_PIXEL_FRAME_YUV422_YUYV)
    {
        HVar3 = _DrvSclIfGetHalDmaFormat(pstInputCfg->ePixelFormat);
    }
    *(HalSclDmaColorType_e *)(iVar6 + 0x248) = HVar3;
    pcVar5 = (char *)(iVar6 + 0x25b);
    iVar4 = iVar6 + 0x1e;
    *(MHalPixelCompressMode_e *)(iVar6 + 0x24c) = pstInputCfg->eCompressMode;
    iVar7 = iVar6;
    do
    {
        if (*(char *)(iVar7 + 0x20a) == 0)
        {
            *(MS_U16 *)(iVar7 + 0x210) = pstInputCfg->u16Width;
            *(MS_U16 *)(iVar7 + 0x212) = pstInputCfg->u16Height;
        }
        pcVar5 = pcVar5 + 1;
        if (*pcVar5 == 0)
        {
            *(MS_U16 *)(iVar6 + 0x22c) = pstInputCfg->u16Width;
            *(MS_U16 *)(iVar6 + 0x22e) = pstInputCfg->u16Height;
        }
        iVar7 = iVar7 + 10;
        iVar6 = iVar6 + 8;
    } while (iVar7 != iVar4);
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_INPUTCONFIG;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.enPortId = _DrvSclIfGetInputPort(*(MhalSclHandleConfig_t **)((int)pvScHandler + 0x18));
    stQ.stInQ.u32CfgSize = 0x24;
    DrvSclCtxSetLockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
    uVar2 = _DrvSclIfExecQueryFunc(pvScHandler,&stQ);
    if (bVar9 || bVar8)
    {
        _DrvSclIfExecSetSizeFunc(pvScHandler,E_MHAL_DMA_PORT_MAX);
    }
    DrvSclCtxSetUnlockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
    return uVar2 == 0;
}

unsigned char DrvSclIfCropConfig(void *pvScHandler, const MHalVpeSclCropConfig_t *pstCropCfg)
{
    return 0;
}

unsigned char DrvSclIfPreCropConfig(void *pvScHandler, const MHalVpeSclPreCropConfig_t *pstPreCropCfg)
{
    MS_BOOL MVar1;
    MS_U16 MVar2;
    HalVpeDmaPort_e HVar3;
    int iVar4;
    int iVar5;
    MHalVpeDmaPort_e enMhalPortId;

    enMhalPortId = pstPreCropCfg->enPort;
    iVar5 = *(int *)((int)pvScHandler + 0x18);
    HVar3 = _DrvSclIfGetHalPortId(enMhalPortId);
    if (enMhalPortId == E_MHAL_DMA_PORT_MAX)
    {
        MVar2 = (pstPreCropCfg->stCropInfo).stCropWin.u16Height;
        MVar1 = (pstPreCropCfg->stCropInfo).bCropEn;
        if ((((*(MS_U16 *)(iVar5 + 0x208) == MVar2) || (MVar2 == 0)) && ((MVar2 = (pstPreCropCfg->stCropInfo).stCropWin.u16Width, *(MS_U16 *)(iVar5 + 0x206) == MVar2 || (MVar2 == 0)))) && ((((pstPreCropCfg->stCropInfo).stCropWin.u16X == *(MS_U16 *)(iVar5 + 0x202) && ((pstPreCropCfg->stCropInfo).stCropWin.u16Y == *(MS_U16 *)(iVar5 + 0x204))) && (MVar1 == *(MS_BOOL *)(iVar5 + 0x200)))))
        {
            return 1;
        }
        *(MS_BOOL *)(iVar5 + 0x200) = MVar1;
        *(MS_U16 *)(iVar5 + 0x208) = (pstPreCropCfg->stCropInfo).stCropWin.u16Height;
        *(MS_U16 *)(iVar5 + 0x206) = (pstPreCropCfg->stCropInfo).stCropWin.u16Width;
        *(MS_U16 *)(iVar5 + 0x202) = (pstPreCropCfg->stCropInfo).stCropWin.u16X;
        *(MS_U16 *)(iVar5 + 0x204) = (pstPreCropCfg->stCropInfo).stCropWin.u16Y;
        *(u8 *)(iVar5 + 0x298) = 1;
    }
    else
    {
        if (E_HAL_SCL_OUTPUT_PORT2 < HVar3)
        {
            return 1;
        }
        MVar2 = (pstPreCropCfg->stCropInfo).stCropWin.u16Height;
        MVar1 = (pstPreCropCfg->stCropInfo).bCropEn;
        if ((((*(MS_U16 *)(HVar3 * 10 + iVar5 + 0x212) == MVar2) || (MVar2 == 0)) && ((MVar2 = (pstPreCropCfg->stCropInfo).stCropWin.u16Width, *(MS_U16 *)(HVar3 * 10 + iVar5 + 0x210) == MVar2 || (MVar2 == 0)))) && (((iVar4 = HVar3 * 10 + iVar5, (pstPreCropCfg->stCropInfo).stCropWin.u16X == *(MS_U16 *)(iVar4 + 0x20c) && ((pstPreCropCfg->stCropInfo).stCropWin.u16Y == *(MS_U16 *)(iVar4 + 0x20e))) && (MVar1 == *(MS_BOOL *)(iVar4 + 0x20a)))))
        {
            return 1;
        }
        iVar4 = HVar3 * 10 + iVar5;
        *(MS_BOOL *)(iVar4 + 0x20a) = MVar1;
        *(MS_U16 *)(iVar4 + 0x212) = (pstPreCropCfg->stCropInfo).stCropWin.u16Height;
        *(MS_U16 *)(iVar4 + 0x210) = (pstPreCropCfg->stCropInfo).stCropWin.u16Width;
        *(MS_U16 *)(iVar4 + 0x20c) = (pstPreCropCfg->stCropInfo).stCropWin.u16X;
        *(MS_U16 *)(iVar4 + 0x20e) = (pstPreCropCfg->stCropInfo).stCropWin.u16Y;
        *(u8 *)(iVar5 + 0x298) = 1;
        if (*(char *)(iVar5 + HVar3 + 0x25c) == 0)
        {
            iVar5 = iVar5 + HVar3 * 8;
            *(MS_U16 *)(iVar5 + 0x22c) = (pstPreCropCfg->stCropInfo).stCropWin.u16Width;
            *(MS_U16 *)(iVar5 + 0x22e) = (pstPreCropCfg->stCropInfo).stCropWin.u16Height;
        }
    }
    DrvSclCtxSetLockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
    _DrvSclIfExecSetSizeFunc(pvScHandler,pstPreCropCfg->enPort);
    DrvSclCtxSetUnlockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
    return 1;
}

unsigned char DrvSclIfPortSizeConfig(void *pvScHandler, const MHalVpeSclOutputSizeConfig_t *pstSizeCfg)
{
    u8 uVar1;
    HalVpeDmaPort_e HVar2;
    int iVar3;
    int iVar4;
    bool bVar5;
    bool bVar6;

    iVar4 = *(int *)((int)pvScHandler + 0x18);
    HVar2 = _DrvSclIfGetHalPortId(pstSizeCfg->enOutPort);
    if (HVar2 < E_HAL_DMA_PORT_MAX)
    {
        iVar3 = iVar4 + HVar2 * 8;
        bVar5 = *(MS_U16 *)(iVar3 + 0x22c) != pstSizeCfg->u16Width;
        if (bVar5)
        {
            *(MS_U16 *)(iVar3 + 0x22c) = pstSizeCfg->u16Width;
            *(u8 *)(iVar4 + 0x298) = 0;
        }
        bVar6 = *(MS_U16 *)(iVar3 + 0x22e) == pstSizeCfg->u16Height;
        if (!bVar6)
        {
            *(MS_U16 *)(iVar3 + 0x22e) = pstSizeCfg->u16Height;
            *(bool *)(iVar4 + 0x298) = bVar6 && bVar5;
        }
        *(u8 *)(HVar2 + iVar4 + 0x25c) = 1;
        if (!bVar6 || bVar6 && bVar5)
        {
            DrvSclCtxSetLockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
            uVar1 = _DrvSclIfExecSetSizeFunc(pvScHandler,pstSizeCfg->enOutPort);
            DrvSclCtxSetUnlockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
            return uVar1;
        }
    }
    return 1;
}

unsigned char DrvSclIfRotationConfig(void *pvScHandler, const MHalVpeSclRotationConfig_t *pstRotCfg)
{
    u8 uVar1;
    int iVar2;
    MHalVpeSclRotationType_e MVar3;
    int iVar4;
    bool bVar5;
    MHalVpeSclRotationType_e *pMVar6;
    HalSetImageConfig_t stCfg;
    HalQueryFuncConfig_t stQ;

    iVar2 = 0;
    iVar4 = *(int *)((int)pvScHandler + 0x18);
    pMVar6 = (MHalVpeSclRotationType_e *)(*(int *)((int)pvScHandler + 0x18) + 0x264);
    do
    {
        MVar3 = *pMVar6;
        iVar2 = iVar2 + 1;
        *(u8 *)(iVar4 + 0x273) = *(u8 *)(iVar4 + 0x273) ^ MVar3 == E_MHAL_SCL_ROTATION_180;
        *(u8 *)(iVar4 + 0x270) = MVar3 == E_MHAL_SCL_ROTATION_180 ^ *(u8 *)(iVar4 + 0x270);
        *pMVar6 = pstRotCfg->enRotType;
        iVar4 = iVar4 + 1;
        pMVar6 = pMVar6 + 1;
    } while (iVar2 != 3);
    bVar5 = false;
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_ROTATION;
    stQ.stInQ.enPortId = _DrvSclIfGetInputPort(*(MhalSclHandleConfig_t **)((int)pvScHandler + 0x18));
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.u32CfgSize = 0x10;
    if (stQ.stInQ.enPortId < E_HAL_DMA_PORT_MAX)
    {
        DrvSclCtxSetLockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
        uVar1 = _DrvSclIfExecQueryFunc(pvScHandler,&stQ);
        bVar5 = uVar1 == 0;
        DrvSclCtxSetUnlockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
    }
    return bVar5;
}

unsigned char DrvSclIfMirrorFlipConfig(void *pvScHandler, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet;
    HalVpeDmaPort_e enHalPortId;
    HalQueryFuncConfig_t stQ;
    HalSetImageConfig_t stCfg;

    _DrvSclIfSetMirroFlipHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, pstMFCfg);
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_MIRRORFLIP;
    enHalPortId = _DrvSclIfGetHalPortId(pstMFCfg->enOutPort);
    stQ.stInQ.enPortId = enHalPortId;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.u32CfgSize = sizeof(HalSetImageConfig_t);
    if (enHalPortId >= E_HAL_DMA_PORT_MAX)
    {
        bRet = FALSE;
    }
    else
    {
        DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
        bRet = (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) == E_HAL_QUERY_SCL_OK) ? TRUE : FALSE;
        DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
    }
    return bRet;
}

unsigned char DrvSclIfDmaPortConfig(void *pvScHandler, const MHalVpeSclDmaConfig_t *pstDmaCfg)
{
    u8 uVar1;
    HalVpeDmaPort_e HVar2;
    HalSclDmaColorType_e HVar3;
    bool bVar4;
    int iVar5;
    int iVar6;
    HalSetDmaConfig_t stCfg;
    HalQueryFuncConfig_t stQ;

    iVar6 = *(int *)((int)pvScHandler + 0x18);
    HVar2 = _DrvSclIfGetHalPortId(pstDmaCfg->enPort);
    if (HVar2 < E_HAL_DMA_PORT_MAX)
    {
        iVar5 = iVar6 + HVar2 * 4;
        *(MHalPixelCompressMode_e *)(iVar5 + 0x284) = pstDmaCfg->enCompress;
        HVar3 = E_HAL_SCLDMA_COLOR_YUYV422;
        if (pstDmaCfg->enFormat != E_MHAL_PIXEL_FRAME_YUV422_YUYV)
        {
            HVar3 = _DrvSclIfGetHalDmaFormat(pstDmaCfg->enFormat);
        }
        *(HalSclDmaColorType_e *)(iVar5 + 0x250) = HVar3;
        *(MHalVpeWDMAType_e *)(iVar5 + 0x278) = pstDmaCfg->enWdmaType;
        *(MS_U16 *)(iVar6 + (HVar2 + 0x148) * 2) = pstDmaCfg->u16MatchLine;
    }
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_DMACONFIG;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.enPortId = _DrvSclIfGetHalPortId(pstDmaCfg->enPort);
    stQ.stInQ.u32CfgSize = 0x18;
    if (stQ.stInQ.enPortId < E_HAL_DMA_PORT_MAX)
    {
        DrvSclCtxSetLockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
        uVar1 = _DrvSclIfExecQueryFunc(pvScHandler,&stQ);
        bVar4 = uVar1 == 0;
        DrvSclCtxSetUnlockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
    }
    else
    {
        bVar4 = false;
    }
    return bVar4;
}

unsigned char DrvSclIfProcess(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet = TRUE;
    HalQueryFuncConfig_t stQ;
    HalSetRegFilpConfig_t stCfg;

    _DrvSclIfProcessDbg(pvScHandler, pstBuffer);
    _DrvSclIfSetBufferHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, pstCmdQInf, pstBuffer);
    DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
    _DrvSclIfSetProcessHist((HalSclHwCtxConfig_t *)pstDrvCtx->stCtx.pvSclHalHwCtx, (MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx);
    if (!_DrvSclIfExecSetBufferCfgFunc(pstDrvCtx))
    {
        DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
        return bRet;
    }
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_FLIPREG;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.enPortId = _DrvSclIfGetInputPort((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx);
    stQ.stInQ.u32CfgSize = sizeof(HalSetRegFilpConfig_t);
    bRet = (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) == E_HAL_QUERY_SCL_OK) ? TRUE : FALSE;
    DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
    return bRet;
}

unsigned char DrvSclIfSetWaitDone(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet = TRUE;

    _DrvSclIfSetCmdqHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, pstCmdQInf);
    DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
    HalSclWaitDone(&pstDrvCtx->stCtx, (HalSclWaitDoneType_e)enWait);
    DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
    return bRet;
}

void DrvSclIfSetbHist(unsigned char bEn)
{
    gbHistints = bEn;
}

inline unsigned char DrvSclIfGetbHist(void)
{
    return gbHistints;
}

unsigned char DrvSclIfGetQpHistogram(void *pvScHandler, MHalVpeDmaPort_e enMhalPortId, long unsigned int *pu32QpHistogram)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet = TRUE;
    HalQueryFuncConfig_t stQ;
    HalSetQpHistogramConfig_t stCfg;

    stQ.stInQ.enQF = E_HAL_QUERY_SCL_QP_HISTOGRAM;
    stQ.stInQ.enPortId = _DrvSclIfGetHalPortId(enMhalPortId);
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.u32CfgSize = sizeof(HalSetQpHistogramConfig_t);
    if (stQ.stInQ.enPortId >= E_HAL_DMA_PORT_MAX || stQ.stInQ.enPortId == E_HAL_SCL_INPUT_PORT)
        return FALSE;
    DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
    if (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) != E_HAL_QUERY_SCL_OK)
    {
        bRet = FALSE;
    }
    else
        *pu32QpHistogram = stCfg.u32QpHistogram;
    DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
    return bRet;
}

long unsigned int DrvSclIfGetIrqNum(long unsigned int u32MhalIrqMode)
{
    E_DRV_SCLOS_SCLIRQ_TYPE enIrqType;
    unsigned long uVar1;

    if (u32MhalIrqMode == 0x1000)
    {
        enIrqType = E_DRV_SCLOS_SCLIRQ_SC1;
    }
    else
    {
        enIrqType = (u32MhalIrqMode & 0x1ff) >> 8;
    }
    uVar1 = DrvSclOsGetSclIrqID(enIrqType);
    return uVar1;
}

unsigned char DrvSclIfEnableIrq(long unsigned int u32MhalIrqMode)
{
    HalSclIrqEnableType_e enIsrType;
    bool bVar1;

    if (u32MhalIrqMode == 0)
    {
        bVar1 = false;
    }
    else
    {
        if (u32MhalIrqMode == 0x1000)
        {
            bVar1 = false;
            enIsrType = E_HAL_SCL_IRQ_M2M;
            goto LAB_00015a8e;
        }
        bVar1 = u32MhalIrqMode != 0x2000;
    }
    enIsrType = (u32MhalIrqMode & 0x1ff) >> 8;
LAB_00015a8e:
    DrvSclIrqSetSclIsrOpenMode (enIsrType, u32MhalIrqMode & (E_HAL_SCL_IRQ_OFFROT|E_HAL_SCL_IRQ_OFFM2M|E_HAL_SCL_IRQ_PORT_ROTWDMA| E_HAL_SCL_IRQ_ROT_MODE|E_HAL_SCL_IRQ_LDC_MODE|E_HAL_SCL_IRQ_M2M_MODE| E_HAL_SCL_IRQ_REALTIME_MODE|E_HAL_SCL_IRQ_FRAME_MODE|E_HAL_SCL_IRQ_MULTIINT_MODE| E_HAL_SCL_IRQ_ONLYDONEINT_MODE|E_HAL_SCL_IRQ_MATCHLINE_PORT3| E_HAL_SCL_IRQ_MATCHLINE_PORT2|E_HAL_SCL_IRQ_MATCHLINE_PORT1| E_HAL_SCL_IRQ_MATCHLINE_PORT0));
    if (bVar1)
    {
        DrvSclIrqEnableIrq(enIsrType);
    }
    else
    {
        DrvSclIrqDisableIrq(enIsrType);
    }
    return 1;
}

MHalVpeIrqStatus_e DrvSclIfCheckIrq(long unsigned int u32MhalIrqMode)
{
    DrvSclIrqScIntsType_e DVar1;
    MHalVpeIrqStatus_e MVar2;
    HalSclIrqEnableType_e enIsrType;
    u64 u64Time;

    if (u32MhalIrqMode == 0x1000)
    {
        enIsrType = E_HAL_SCL_IRQ_M2M;
    }
    else
    {
        enIsrType = (u32MhalIrqMode & 0x1ff) >> 8;
    }
    u64Time = DrvSclOsGetSystemTimeStamp();
    DVar1 = DrvSclIrqIsrHandler(enIsrType,u64Time);
    if ((DVar1 & E_DRV_SCL_IRQ_SCDONE) == E_DRV_SCL_IRQ_NONE)
    {
        MVar2 = E_MHAL_SCL_IRQ_NONE;
    }
    else
    {
        MVar2 = E_MHAL_SCL_IRQ_FRAMEDONE;
    }
    if ((int)(DVar1 << 0x1e) < 0)
    {
        MVar2 = MVar2 | E_MHAL_SCL_IRQ_VSYNC;
    }
    if ((int)(DVar1 << 0x10) < 0)
    {
        MVar2 = MVar2 | E_MHAL_SCL_IRQ_VENCFRMST;
    }
    if ((int)(DVar1 << 0x13) < 0)
    {
        MVar2 = MVar2 | E_MHAL_SCL_IRQ_MATCHLINE_0;
    }
    if ((int)(DVar1 << 0x12) < 0)
    {
        MVar2 = MVar2 | E_MHAL_SCL_IRQ_MATCHLINE_1;
    }
    if ((int)(DVar1 << 0x11) < 0)
    {
        MVar2 = MVar2 | E_MHAL_SCL_IRQ_MATCHLINE_2;
    }
    return MVar2;
}

unsigned char DrvSclIfGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    MHalVpeDmaPort_e MVar2;
    HalVpeDmaPort_e enHalPortId;

    for (enHalPortId = E_HAL_SCL_OUTPUT_PORT0; enHalPortId < E_HAL_DMA_PORT_MAX; enHalPortId += E_HAL_SCL_OUTPUT_PORT1)
    {
        MVar2 = _DrvSclIfGetMhalPortId(enHalPortId);
        DrvSclIrqGetActiveBuf(enHalPortId,(u64 *)(pstBuffer->stCfg + MVar2));
        pstBuffer->stCfg[MVar2].bEn = DrvSclIrqGetPortActive(E_HAL_SCL_IRQ_RT,enHalPortId);
    }
    if ((gbDbgMessageLv[2] & 0xf0) != 0)
        _DrvSclIfProcessDbg(NULL, pstBuffer);
    return 1;
}
