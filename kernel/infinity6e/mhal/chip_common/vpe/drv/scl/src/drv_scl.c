#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../inc/linux/drv_scl_os.h"
#include "../inc/scl_dbg.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/infinity6e/scl/inc/hal_scl_st.h"
#include "../inc/drv_scl_ctx.h"
#include "../inc/drv_scl_irq_st.h"
#include "../../../../../include/vpe/mhal_vpe_common.h"
#include "../../../../../include/vpe/mhal_vpe.h"
#include "../inc/drv_scl_irq.h"
#include "../../../hal/common/inc/hal_scl_if.h"
#include "cam_os_wrapper.h"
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
static void _DrvSclIfSetProcessHist(HalSclHwCtxConfig_t *pstHalHwCtx, MhalSclHandleConfig_t *pstMhalCtx);
static void _DrvSclIfSetCmdqHandler(MhalSclHandleConfig_t *pstMhalCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
static void _DrvSclIfSetResetHandler(MhalSclHandleConfig_t *pstMhalCtx, unsigned char bTotalReset);
static unsigned char _DrvSclIfSetInputHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclInputSizeConfig_t *pstInputCfg);
static unsigned char _DrvSclIfSetCropHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclCropConfig_t *pstCropCfg, const MHalVpeDmaPort_e enMhalPortId);
static void _DrvSclIfSetMirroFlipHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);
static void _DrvSclIfSetDmaHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg);
static void _DrvSclIfSetBufHandShakeHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVideoBufferInfo_t *pstVidBuffer, HalVpeDmaPort_e enHalPortId);
static void _DrvSclIfSetBufferHandler(MhalSclHandleConfig_t *pstMhalCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
static void _DrvSclIfSetMhalCtxInitVal(MhalSclHandleConfig_t *pstMhalCtx, MHalVpeSclWinSize_t *pstMaxWin);
static void _DrvSclIfKeepAllocFunction(const MHalAllocPhyMem_t *pstAlloc);
static unsigned char _DrvSclIfExecQueryFunc(DrvSclCtxConfig_t *pstDrvCtx, HalQueryFuncConfig_t *pstQ);
static unsigned char _DrvSclIfExecSetSizeFunc(DrvSclCtxConfig_t *pstDrvCtx, MHalVpeDmaPort_e enMhalPortId);
static unsigned char _DrvSclIfExecSetBufferCfgFunc(DrvSclCtxConfig_t *pstDrvCtx);
void DrvSclIfInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
void DrvSclIfDeInit(void);
unsigned char DrvSclIfCreateSclInstance(const MHalAllocPhyMem_t *pstAlloc, const MHalVpeSclCreate_t *pstCreateCfg, void **ppvScHandler);
unsigned char DrvSclIfDestroySclInstance(void *pvScHandler);
unsigned char DrvSclIfReset(void *pvScHandler);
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
unsigned char DrvSclIfGetbHist(void);
unsigned char DrvSclIfGetQpHistogram(void *pvScHandler, MHalVpeDmaPort_e enMhalPortId, long unsigned int *pu32QpHistogram);
long unsigned int DrvSclIfGetIrqNum(long unsigned int u32MhalIrqMode);
unsigned char DrvSclIfEnableIrq(MHalVpeSclIrq_t *pCfg);
MHalVpeIrqStatus_e DrvSclIfCheckIrq(long unsigned int u32MhalIrqMode);
unsigned char DrvSclIfGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);

static void _DrvSclIfSetSclProcessHist(DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time, HalSclHwCtxConfig_t *pstHalHwCtx);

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
    HalVpeDmaPort_e enHalPortId;

    switch (enMhalPortId)
    {
        case E_MHAL_SCL_OUTPUT_PORT0:
            enHalPortId = E_HAL_SCL_OUTPUT_PORT0;
            break;
        case E_MHAL_SCL_OUTPUT_PORT1:
            enHalPortId = E_HAL_SCL_OUTPUT_PORT1;
            break;
        case E_MHAL_SCL_OUTPUT_PORT2:
            enHalPortId = E_HAL_SCL_OUTPUT_PORT2;
            break;
        case E_MHAL_SCL_OUTPUT_PORT3:
            enHalPortId = E_HAL_SCL_OUTPUT_PORT3;
            break;
        case E_MHAL_M2M_INPUT_PORT:
            enHalPortId = E_HAL_SCL_INPUT_PORT;
            break;
        case E_MHAL_ROT_WDMA_PORT:
            enHalPortId = E_HAL_SCL_OUTPUT_PORT3;
            break;
        default:
            enHalPortId = E_HAL_DMA_PORT_MAX;
            break;
    }
    return enHalPortId;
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
    u32 uVar2;

    if ((pstMhalCtx != NULL) && (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA))
        return E_HAL_SCL_INPUT_PORT;
    uVar2 = pstMhalCtx->eOutMode;
    if (uVar2 & 0x1)
        return E_HAL_SCL_OUTPUT_PORT0;
    if (uVar2 & 0x2)
        return E_HAL_SCL_OUTPUT_PORT1;
    if ((uVar2 & 4) == 0)
        return E_HAL_DMA_PORT_MAX;
    return E_HAL_SCL_OUTPUT_PORT2;
}

static void _DrvSclIfProcessDbg(void *pstScHandler, const MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    short unsigned int u16Inst;
    unsigned int u32HalPortId;
    unsigned int u32MhalPortId;
    DrvSclCtxConfig_t *pstDrvCtx;
    HalSclHwCtxConfig_t *pstHalHwCtx;

    if (pstScHandler)
    {
        pstDrvCtx = (DrvSclCtxConfig_t *)pstScHandler;
        pstHalHwCtx = (HalSclHwCtxConfig_t *)pstDrvCtx->stCtx.pvSclHalHwCtx;
        u16Inst = pstDrvCtx->u16InstId;
        if (pstHalHwCtx)
        {
            for (u32HalPortId = 0; u32HalPortId < E_HAL_SCL_OUTPUT_PORT_NUM; u32HalPortId++)
            {
                u32MhalPortId = _DrvSclIfGetMhalPortId(u32HalPortId);
                if (pstHalHwCtx->stPortCfg[u32HalPortId].bBind)
                {
                    DRV_SCL_DBG(DRV_SCL_DBG_LV_PORT(u32MhalPortId), 147,
                                "Inst [%hu] Port [%ld] En [%hhd] PhyAddr {0x%llx,0x%llx,0x%llx} Stride:{0x%x,0x%x,0x%x}\n",
                                u16Inst, u32MhalPortId, pstBuffer->stCfg[u32MhalPortId].bEn,
                                pstBuffer->stCfg[u32MhalPortId].stBufferInfo.u64PhyAddr[0],
                                pstBuffer->stCfg[u32MhalPortId].stBufferInfo.u64PhyAddr[1],
                                pstBuffer->stCfg[u32MhalPortId].stBufferInfo.u64PhyAddr[2],
                                pstBuffer->stCfg[u32MhalPortId].stBufferInfo.u32Stride[0],
                                pstBuffer->stCfg[u32MhalPortId].stBufferInfo.u32Stride[1],
                                pstBuffer->stCfg[u32MhalPortId].stBufferInfo.u32Stride[2]);
                }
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

static void _DrvSclIfSetSclProcessHist(DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time, HalSclHwCtxConfig_t *pstHalHwCtx)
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

static void _DrvSclIfSetProcessHist(HalSclHwCtxConfig_t *pstHalHwCtx, MhalSclHandleConfig_t *pstMhalCtx)
{
    static long long unsigned int u64Cnt;
    long long unsigned int u64Time;
    HalVpeDmaPort_e enPortId;

    u64Time = DrvSclOsGetSystemTimeStamp();

    if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_REAL_TIME)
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
        if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_REAL_TIME)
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

static void _DrvSclIfSetCmdqHandler(MhalSclHandleConfig_t *pstMhalCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    pstMhalCtx->CmdqHandler = pstCmdQInf;
}

static void _DrvSclIfSetResetHandler(MhalSclHandleConfig_t *pstMhalCtx, unsigned char bTotalReset)
{
    pstMhalCtx->stCtx.bTotalReset = bTotalReset;
}

static unsigned char _DrvSclIfSetInputHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclInputSizeConfig_t *pstInputCfg)
{
    unsigned char bChange = FALSE;
    unsigned int u32PortId;

    if (pstMhalCtx->stCtx.stInputCfg.u16Width != pstInputCfg->u16Width)
    {
        pstMhalCtx->stCtx.stInputCfg.u16Width = pstInputCfg->u16Width;
        pstMhalCtx->stCtx.bCheckSizeRation = FALSE;
        bChange = TRUE;
    }
    if (pstMhalCtx->stCtx.stInputCfg.u16Height != pstInputCfg->u16Height)
    {
        pstMhalCtx->stCtx.stInputCfg.u16Height = pstInputCfg->u16Height;
        pstMhalCtx->stCtx.bCheckSizeRation = FALSE;
        bChange = TRUE;
    }
    pstMhalCtx->stCtx.enInputFormat = _DrvSclIfGetHalDmaFormat(pstInputCfg->ePixelFormat);
    pstMhalCtx->stCtx.enInputCompress = (HalPixelCompressMode_e)pstInputCfg->eCompressMode;
    for (u32PortId = 0; u32PortId < E_HAL_SCL_OUTPUT_PORT_NUM; u32PortId++)
    {
        if (!pstMhalCtx->stCtx.stPreCropCfg[u32PortId].bCropEn)
        {
            pstMhalCtx->stCtx.stPreCropCfg[u32PortId].stCropWin.u16Width = pstInputCfg->u16Width;
            pstMhalCtx->stCtx.stPreCropCfg[u32PortId].stCropWin.u16Height = pstInputCfg->u16Height;
        }
        if (!pstMhalCtx->stCtx.bUserSetPortSize[u32PortId])
        {
            pstMhalCtx->stCtx.stPortSizeCfg[u32PortId].u16Width = pstInputCfg->u16Width;
            pstMhalCtx->stCtx.stPortSizeCfg[u32PortId].u16Height = pstInputCfg->u16Height;
        }
    }
    if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        pstMhalCtx->stCtx.stPortSizeCfg[E_HAL_SCL_INPUT_PORT].u16Height = pstInputCfg->u16Height;
        pstMhalCtx->stCtx.stPortSizeCfg[E_HAL_SCL_INPUT_PORT].u16Width = pstInputCfg->u16Width;
        pstMhalCtx->stCtx.enPortFormat[E_HAL_SCL_INPUT_PORT] = _DrvSclIfGetHalDmaFormat(pstInputCfg->ePixelFormat);
        pstMhalCtx->stCtx.enCompress[E_HAL_SCL_INPUT_PORT] = (HalPixelCompressMode_e)pstInputCfg->eCompressMode;
    }
    return bChange;
}

static unsigned char _DrvSclIfSetCropHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclCropConfig_t *pstCropCfg, const MHalVpeDmaPort_e enMhalPortId)
{
    HalVpeSclCropConfig_t *pstCrop;
    HalVpeDmaPort_e enHalPortId;

    if (enMhalPortId == E_MHAL_DMA_PORT_MAX)
    {
        pstCrop = &pstMhalCtx->stCtx.stCropCfg;
        if ((pstCrop->stCropWin.u16Height == pstCropCfg->stCropWin.u16Height || pstCropCfg->stCropWin.u16Height == 0)
            && (pstCrop->stCropWin.u16Width == pstCropCfg->stCropWin.u16Width || pstCropCfg->stCropWin.u16Width == 0)
            && pstCrop->stCropWin.u16X == pstCropCfg->stCropWin.u16X && pstCrop->stCropWin.u16Y == pstCropCfg->stCropWin.u16Y
            && pstCrop->bCropEn == pstCropCfg->bCropEn)
        {
            return FALSE;
        }
        pstCrop->bCropEn = pstCropCfg->bCropEn;
        pstCrop->stCropWin.u16Height = pstCropCfg->stCropWin.u16Height;
        pstCrop->stCropWin.u16Width = pstCropCfg->stCropWin.u16Width;
        pstCrop->stCropWin.u16X = pstCropCfg->stCropWin.u16X;
        pstCrop->stCropWin.u16Y = pstCropCfg->stCropWin.u16Y;
        pstMhalCtx->stCtx.bCheckSizeRation = TRUE;
        return TRUE;
    }
    enHalPortId = _DrvSclIfGetHalPortId(enMhalPortId);
    if (enHalPortId > E_HAL_SCL_INPUT_PORT)
    {
        return FALSE;
    }
    pstCrop = &pstMhalCtx->stCtx.stPreCropCfg[enHalPortId];
    if ((pstCrop->stCropWin.u16Height == pstCropCfg->stCropWin.u16Height || pstCropCfg->stCropWin.u16Height == 0)
        && (pstCrop->stCropWin.u16Width == pstCropCfg->stCropWin.u16Width || pstCropCfg->stCropWin.u16Width == 0)
        && pstCrop->stCropWin.u16X == pstCropCfg->stCropWin.u16X && pstCrop->stCropWin.u16Y == pstCropCfg->stCropWin.u16Y
        && pstCrop->bCropEn == pstCropCfg->bCropEn)
    {
        return FALSE;
    }
    pstCrop->bCropEn = pstCropCfg->bCropEn;
    pstCrop->stCropWin.u16Height = pstCropCfg->stCropWin.u16Height;
    pstCrop->stCropWin.u16Width = pstCropCfg->stCropWin.u16Width;
    pstCrop->stCropWin.u16X = pstCropCfg->stCropWin.u16X;
    pstCrop->stCropWin.u16Y = pstCropCfg->stCropWin.u16Y;
    pstMhalCtx->stCtx.bCheckSizeRation = TRUE;
    if (!pstMhalCtx->stCtx.bUserSetPortSize[enHalPortId])
    {
        pstMhalCtx->stCtx.stPortSizeCfg[enHalPortId].u16Width = pstCropCfg->stCropWin.u16Width;
        pstMhalCtx->stCtx.stPortSizeCfg[enHalPortId].u16Height = pstCropCfg->stCropWin.u16Height;
    }
    return TRUE;
}

static void _DrvSclIfSetMirroFlipHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg)
{
    HalVpeDmaPort_e enHalPortId;

    enHalPortId = _DrvSclIfGetHalPortId(pstMFCfg->enOutPort);
    if (enHalPortId < E_HAL_DMA_PORT_MAX)
    {
        pstMhalCtx->stCtx.bFlip[enHalPortId] = pstMFCfg->bFlip;
        pstMhalCtx->stCtx.bMirror[enHalPortId] = pstMFCfg->bMirror;
    }
}

static void _DrvSclIfSetDmaHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg)
{
    HalVpeDmaPort_e enHalPortId;

    enHalPortId = _DrvSclIfGetHalPortId(pstDmaCfg->enPort);
    if (enHalPortId < E_HAL_DMA_PORT_MAX)
    {
        pstMhalCtx->stCtx.enCompress[enHalPortId] = (HalPixelCompressMode_e)pstDmaCfg->enCompress;
        pstMhalCtx->stCtx.enPortFormat[enHalPortId] = _DrvSclIfGetHalDmaFormat(pstDmaCfg->enFormat);
        pstMhalCtx->stCtx.enWdmaType[enHalPortId] = (HalVpeWDMAType_e)pstDmaCfg->enWdmaType;
        pstMhalCtx->stCtx.u16MatchLine[enHalPortId] = pstDmaCfg->u16MatchLine;
    }
}

static void _DrvSclIfSetBufHandShakeHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVideoBufferInfo_t *pstVidBuffer, HalVpeDmaPort_e enHalPortId)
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

static void _DrvSclIfSetBufferHandler(MhalSclHandleConfig_t *pstMhalCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer)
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

static void _DrvSclIfSetMhalCtxInitVal(MhalSclHandleConfig_t *pstMhalCtx, MHalVpeSclWinSize_t *pstMaxWin)
{
    unsigned int u32PortId;

    pstMhalCtx->stCtx.stInputCfg.u16Height = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Width);
    pstMhalCtx->stCtx.stInputCfg.u16Width = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Width);
    pstMhalCtx->stCtx.enInputFormat = E_HAL_SCLDMA_COLOR_YUYV422;
    pstMhalCtx->stCtx.enInputCompress = E_HAL_COMPRESS_MODE_NONE;
    pstMhalCtx->stCtx.stCropCfg.bCropEn = FALSE;
    pstMhalCtx->stCtx.stCropCfg.stCropWin.u16X = 0;
    pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Y = 0;
    pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Height = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Width);
    pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Width = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Width);
    pstMhalCtx->stCtx.u16FenceId = 0;
    DrvSclOsMemset(pstMhalCtx->stCtx.stDmaBufCfg, 0, sizeof(pstMhalCtx->stCtx.stDmaBufCfg));
    for (u32PortId = 0; u32PortId < E_HAL_DMA_PORT_MAX; u32PortId++)
    {
        pstMhalCtx->stCtx.stPortSizeCfg[u32PortId].u16Height = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Height);
        pstMhalCtx->stCtx.stPortSizeCfg[u32PortId].u16Width = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Width);
        pstMhalCtx->stCtx.enPortFormat[u32PortId] = E_HAL_SCLDMA_COLOR_NV12;
        pstMhalCtx->stCtx.bUserSetPortSize[u32PortId] = FALSE;
        pstMhalCtx->stCtx.bEn[u32PortId] = FALSE;
        pstMhalCtx->stCtx.enRot[u32PortId] = E_HAL_SCL_ROTATION_Off;
        pstMhalCtx->stCtx.bMirror[u32PortId] = FALSE;
        pstMhalCtx->stCtx.bFlip[u32PortId] = FALSE;
        pstMhalCtx->stCtx.enWdmaType[u32PortId] = E_HAL_VPE_WDMA_TYPE_NORMAL;
        pstMhalCtx->stCtx.enCompress[u32PortId] = E_HAL_COMPRESS_MODE_NONE;
        pstMhalCtx->stCtx.u16MatchLine[u32PortId] = 0;
        pstMhalCtx->stCtx.stPreCropCfg[u32PortId].bCropEn = FALSE;
        pstMhalCtx->stCtx.stPreCropCfg[u32PortId].stCropWin.u16X = 0;
        pstMhalCtx->stCtx.stPreCropCfg[u32PortId].stCropWin.u16Y = 0;
        pstMhalCtx->stCtx.stPreCropCfg[u32PortId].stCropWin.u16Height = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Height);
        pstMhalCtx->stCtx.stPreCropCfg[u32PortId].stCropWin.u16Width = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Width);
    }
}

static void _DrvSclIfKeepAllocFunction(const MHalAllocPhyMem_t *pstAlloc)
{
    DrvSclOsAllocPhyMem_t pfAlloc;

    DrvSclOsMemset(&pfAlloc, 0, sizeof(DrvSclOsAllocPhyMem_t));
    if (pstAlloc)
    {
        pfAlloc.SclOsAlloc = (long int (*)(unsigned char *, long unsigned int, long long unsigned int *))pstAlloc->alloc;
        pfAlloc.SclOsFree = (long int (*)(long long unsigned int))pstAlloc->free;
        pfAlloc.SclOsmap = (void *(*)(long long unsigned int, long unsigned int, unsigned char))pstAlloc->map;
        pfAlloc.SclOsunmap = pstAlloc->unmap;
        pfAlloc.SclOsflush_cache = (long int (*)(void *, long unsigned int))pstAlloc->flush_cache;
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
    stQ.stInQ.u32CfgSize = 0x44;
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
    DrvSclCtxConfig_t *pstDrvCtx;
    MhalSclHandleConfig_t *pstMhalCtx;

    _DrvSclIfKeepAllocFunction(pstAlloc);
    pstDrvCtx = DrvSclCtxAllocate(E_DRV_SCL_CTX_ID_SC_ALL);
    if (pstDrvCtx)
    {
        *ppvScHandler = pstDrvCtx;
        pstMhalCtx = (MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx;
        pstMhalCtx->eInst = (pstCreateCfg->enSclInstance == E_MHAL_VPE_SCL_FRAMEMODE) ? E_HAL_VPE_SCL_SUB : E_HAL_VPE_SCL_MAIN;
        switch (pstCreateCfg->enTopIn)
        {
            case E_MHAL_VPE_INPUT_MODE_FRAMEBUF_DVR_MODE:
            case E_MHAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE:
            case E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE:
                pstMhalCtx->enTopIn = (HalVpeTopInputMode_e)pstCreateCfg->enTopIn;
                break;
            default:
                pstMhalCtx->enTopIn = E_HAL_VPE_INPUT_MODE_INVALID;
                break;
        }
        switch (pstCreateCfg->enInputPortMode)
        {
            case E_MHAL_SCL_INPUT_MODE_RDMA:
            case E_MHAL_SCL_INPUT_MODE_LDC:
            case E_MHAL_SCL_INPUT_MODE_ROTATION:
            case E_MHAL_SCL_INPUT_MODE_RSC:
                pstMhalCtx->eInMode = (HalSclInputPortMode_e)pstCreateCfg->enInputPortMode;
                break;
            default:
                pstMhalCtx->eInMode = E_HAL_SCL_INPUT_MODE_REAL_TIME;
                break;
        }
        pstMhalCtx->eOutMode = 0;
        pstMhalCtx->eOutMode |= pstCreateCfg->enOutmode & 0x1;
        pstMhalCtx->eOutMode |= pstCreateCfg->enOutmode & 0x2;
        pstMhalCtx->eOutMode |= pstCreateCfg->enOutmode & 0x4;
        pstMhalCtx->eOutMode |= pstCreateCfg->enOutmode & 0x8;
        pstMhalCtx->eOutMode |= pstCreateCfg->enOutmode & 0x100;
        pstMhalCtx->eOutMode |= pstCreateCfg->enOutmode & 0x200;
        pstMhalCtx->eOutMode |= (pstCreateCfg->enInputPortMode >= E_MHAL_SCL_INPUT_MODE_RDMA && pstCreateCfg->enInputPortMode <= E_MHAL_SCL_INPUT_MODE_RSC) ? 0x10 : 0;
        _DrvSclIfSetMhalCtxInitVal(pstMhalCtx, (MHalVpeSclWinSize_t *)&pstCreateCfg->stMaxWin);
        if (!HalSclCreateChannel(&pstDrvCtx->stCtx))
            return TRUE;
        DrvSclCtxFree(pstDrvCtx);
        DRV_SCLIF_ERR(763, "Create Inst Fail\n");
        return FALSE;
    }
    DRV_SCLIF_ERR(769, "SclCtxAllocate Fail\n");
    return FALSE;
}

unsigned char DrvSclIfDestroySclInstance(void *pvScHandler)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet = TRUE;
    DrvSclCtxLastCtxType_e enLast;
    HalSetSwResetConfig_t stCfg;
    HalQueryFuncConfig_t stQ;

    memset(&stQ, 0, sizeof(HalQueryFuncConfig_t));
    if (pvScHandler == NULL)
    {
        DRV_SCLIF_ERR(787, "Handler is Empty\n");
        return FALSE;
    }
    enLast = DrvSclCtxIsLastHandler(pstDrvCtx);
    if (enLast & E_DRV_SCL_CTX_LAST_SC_ALL)
    {
        HalSclCloseHw(&pstDrvCtx->stCtx);
    }
    if (enLast == E_DRV_SCL_CTX_LAST_SC_ALL)
    {
        stQ.stInQ.enQF = E_HAL_QUERY_SCL_RESET;
        stQ.stInQ.pCfg = &stCfg;
        stQ.stInQ.u32CfgSize = sizeof(HalSetSwResetConfig_t);
        _DrvSclIfSetResetHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, TRUE);
        bRet = (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) == E_HAL_QUERY_SCL_OK) ? TRUE : FALSE;
    }
    if (DrvSclCtxFree(pstDrvCtx) == FALSE)
    {
        DRV_SCLIF_ERR(817, "SclCtx Free Fail\n");
        return FALSE;
    }
    return bRet;
}

unsigned char DrvSclIfReset(void *pvScHandler)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet;
    HalQueryFuncConfig_t stQ;
    HalSetSwResetConfig_t stCfg;

    memset(&stQ, 0, sizeof(HalQueryFuncConfig_t));
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_RESET;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.u32CfgSize = sizeof(HalSetSwResetConfig_t);
    DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
    _DrvSclIfSetResetHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, FALSE);
    bRet = (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) == E_HAL_QUERY_SCL_OK) ? TRUE : FALSE;
    DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
    return bRet;
}

unsigned char DrvSclIfInputConfig(void *pvScHandler, const MHalVpeSclInputSizeConfig_t *pstInputCfg)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet;
    unsigned char bChange;
    HalQueryFuncConfig_t stQ;
    HalSetInputConfig_t stCfg;

    bChange = _DrvSclIfSetInputHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, pstInputCfg);
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_INPUTCONFIG;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.enPortId = _DrvSclIfGetInputPort((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx);
    stQ.stInQ.u32CfgSize = sizeof(HalSetInputConfig_t);
    DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
    bRet = (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) == E_HAL_QUERY_SCL_OK) ? TRUE : FALSE;
    if (bChange)
        _DrvSclIfExecSetSizeFunc(pstDrvCtx, E_MHAL_DMA_PORT_MAX);
    DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
    return bRet;
}

unsigned char DrvSclIfCropConfig(void *pvScHandler, const MHalVpeSclCropConfig_t *pstCropCfg)
{
    return 0;
}

unsigned char DrvSclIfPreCropConfig(void *pvScHandler, const MHalVpeSclPreCropConfig_t *pstPreCropCfg)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;

    if (_DrvSclIfSetCropHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, &pstPreCropCfg->stCropInfo, pstPreCropCfg->enPort))
    {
        DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
        _DrvSclIfExecSetSizeFunc(pstDrvCtx, pstPreCropCfg->enPort);
        DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
        return TRUE;
    }
    return TRUE;
}

unsigned char DrvSclIfPortSizeConfig(void *pvScHandler, const MHalVpeSclOutputSizeConfig_t *pstSizeCfg)
{
    u8 uVar2;
    HalVpeDmaPort_e HVar3;
    int iVar4;
    int iVar5;
    bool bVar6;

    HVar3 = _DrvSclIfGetHalPortId(pstSizeCfg->enOutPort);
    if (HVar3 < E_HAL_DMA_PORT_MAX)
    {
        iVar4 = *(int *)((int)pvScHandler + 0x18);
        iVar5 = iVar4 + HVar3 * 8;
        bVar6 = *(MS_U16 *)(iVar5 + 0x2de) == pstSizeCfg->u16Width;
        if (!bVar6)
        {
            *(MS_U16 *)(iVar5 + 0x2de) = pstSizeCfg->u16Width;
            *(u8 *)(iVar4 + 0x366) = 0;
        }
        if (*(MS_U16 *)(iVar5 + 0x2e0) == pstSizeCfg->u16Height)
        {
            *(u8 *)(iVar4 + HVar3 + 0x31c) = 1;
            if (bVar6)
                return 1;
        }
        else
        {
            *(MS_U16 *)(iVar5 + 0x2e0) = pstSizeCfg->u16Height;
            *(u8 *)(iVar4 + 0x366) = 0;
            *(u8 *)(iVar4 + HVar3 + 0x31c) = 1;
        }
        DrvSclCtxSetLockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
        uVar2 = _DrvSclIfExecSetSizeFunc(pvScHandler,pstSizeCfg->enOutPort);
        DrvSclCtxSetUnlockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
        return uVar2;
    }
    return 1;
}

unsigned char DrvSclIfRotationConfig(void *pvScHandler, const MHalVpeSclRotationConfig_t *pstRotCfg)
{
    int iVar2;
    MHalVpeSclRotationType_e MVar3;
    u8 *pbVar4;
    u8 *pbVar5;
    bool bVar6;
    MHalVpeSclRotationType_e *pMVar7;
    HalSetImageConfig_t stCfg;
    HalQueryFuncConfig_t stQ;

    iVar2 = *(int *)((int)pvScHandler + 0x18);
    pbVar4 = (u8 *)(iVar2 + 0x334);
    pMVar7 = (MHalVpeSclRotationType_e *)(iVar2 + 0x324);
    do
    {
        MVar3 = *pMVar7;
        pbVar4[4] = pbVar4[4] ^ MVar3 == E_MHAL_SCL_ROTATION_180;
        pbVar5 = pbVar4 + 1;
        *pbVar4 = MVar3 == E_MHAL_SCL_ROTATION_180 ^ *pbVar4;
        *pMVar7 = pstRotCfg->enRotType;
        pbVar4 = pbVar5;
        pMVar7 = pMVar7 + 1;
    } while (pbVar5 != (u8 *)(iVar2 + 0x337));
    bVar6 = false;
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_ROTATION;
    stQ.stInQ.enPortId = _DrvSclIfGetInputPort(*(MhalSclHandleConfig_t **)((int)pvScHandler + 0x18));
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.u32CfgSize = 0x10;
    if (stQ.stInQ.enPortId >= E_HAL_DMA_PORT_MAX)
        return bVar6;
    DrvSclCtxSetLockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
    bVar6 = _DrvSclIfExecQueryFunc(pvScHandler,&stQ) == 0;
    DrvSclCtxSetUnlockConfig(*(DrvSclCtxIdType_e *)((int)pvScHandler + 4));
    return bVar6;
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
        return FALSE;
    DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
    bRet = (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) == E_HAL_QUERY_SCL_OK) ? TRUE : FALSE;
    DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
    return bRet;
}

unsigned char DrvSclIfDmaPortConfig(void *pvScHandler, const MHalVpeSclDmaConfig_t *pstDmaCfg)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet;
    HalQueryFuncConfig_t stQ;
    HalSetDmaConfig_t stCfg;

    _DrvSclIfSetDmaHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, pstDmaCfg);
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_DMACONFIG;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.enPortId = _DrvSclIfGetHalPortId(pstDmaCfg->enPort);
    stQ.stInQ.u32CfgSize = sizeof(HalSetDmaConfig_t);
    if (stQ.stInQ.enPortId < E_HAL_DMA_PORT_MAX)
    {
        DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
        bRet = (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) == E_HAL_QUERY_SCL_OK) ? TRUE : FALSE;
        DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
        return bRet;
    }
    return FALSE;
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

unsigned char DrvSclIfGetbHist(void)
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

unsigned char DrvSclIfEnableIrq(MHalVpeSclIrq_t *pCfg)
{
    u8 uVar1;
    MHalSclOutputMode_e MVar2;
    HalSclIrqEnableType_e enIsrType;

    MVar2 = pCfg->enIrqMode;
    uVar1 = pCfg->u8En;
    if (MVar2 == 0x1000)
        enIsrType = E_HAL_SCL_IRQ_M2M;
    else
        enIsrType = (MVar2 & 0x1ff) >> 8;
    DrvSclIrqSetSclIsrOpenMode (enIsrType,pCfg->enMatchlinePort & (E_MHAL_SCL_OUTPUT_MODE_PORT3|E_MHAL_SCL_OUTPUT_MODE_PORT2| E_MHAL_SCL_OUTPUT_MODE_PORT1|E_MHAL_SCL_OUTPUT_MODE_PORT0) | MVar2 & 0x3fff | (pCfg->enOutputPort & (E_MHAL_SCL_OUTPUT_MODE_PORT3|E_MHAL_SCL_OUTPUT_MODE_PORT2| E_MHAL_SCL_OUTPUT_MODE_PORT1|E_MHAL_SCL_OUTPUT_MODE_PORT0)) << 8);
    if (uVar1 != 0)
    {
        DrvSclIrqEnableIrq(enIsrType);
    }
    else
        DrvSclIrqDisableIrq(enIsrType);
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
    MVar2 = E_MHAL_SCL_IRQ_NONE;
    if ((DVar1 & E_DRV_SCL_IRQ_SCDONE) != E_DRV_SCL_IRQ_NONE)
    {
        MVar2 = E_MHAL_SCL_IRQ_FRAMEDONE;
    }
    if (DVar1 & 0x2)
    {
        MVar2 = MVar2 | E_MHAL_SCL_IRQ_VSYNC;
    }
    if (DVar1 & 0x10)
    {
        MVar2 = MVar2 | E_MHAL_SCL_IRQ_VENCFRMST;
    }
    if (DVar1 & 0x1000000)
    {
        MVar2 = MVar2 | E_MHAL_SCL_IRQ_MATCHLINE_0;
    }
    if (DVar1 & 0x2000000)
    {
        MVar2 = MVar2 | E_MHAL_SCL_IRQ_MATCHLINE_1;
    }
    if (DVar1 & 0x4000000)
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
    return 1;
}
