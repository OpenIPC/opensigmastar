#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../../../hal/mercury6/scl/inc/hal_scl_capability.h"
#include "../inc/linux/drv_scl_os.h"
#include "../inc/scl_dbg.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/mercury6/scl/inc/hal_scl_st.h"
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

#define DRV_SCL_SIZE_LIMIT(x) (((x) >= 0x2000) ? 0x2000 : (x))

#define DRV_SCLIF_SW_MSG_VENC_FRAMECNT_REG 0x1A29F6

#define DRV_SCLIF_GET_HAL_IRQ_TYPE(u32InputMode, u32Num)                                            \
    (((u32InputMode) == E_MHAL_SCL_INPUT_MODE_RDMA)                                                 \
         ? (((u32Num) == E_MHAL_SCL_INPUT_DEVICE_0)                                                 \
                ? E_HAL_SCL_IRQ_M2M                                                                 \
                : ((u32Num) == E_MHAL_SCL_INPUT_DEVICE_1) ? E_HAL_SCL_IRQ_DIP : E_HAL_SCL_IRQ_RT)   \
     : ((u32InputMode) == E_MHAL_SCL_INPUT_MODE_VIF) ? E_HAL_SCL_IRQ_VIF                            \
     : ((u32InputMode) == E_MHAL_SCL_INPUT_MODE_ROT) ? E_HAL_SCL_IRQ_ROT                            \
                                                     : E_HAL_SCL_IRQ_RT)

#define DRV_SCLIF_GET_IRQ_TOP(enIrqType)                                                            \
    (((enIrqType) == E_HAL_SCL_IRQ_M2M)   ? E_HAL_SCLIRQ_SCTOP_2                                    \
     : ((enIrqType) == E_HAL_SCL_IRQ_VIF) ? E_HAL_SCLIRQ_SCTOP_1                                    \
     : ((enIrqType) == E_HAL_SCL_IRQ_DIP || (enIrqType) == E_HAL_SCL_IRQ_ROT) ? E_HAL_SCLIRQ_SCTOP_3 \
                                                                              : E_HAL_SCLIRQ_SCTOP_0)

static inline MHalVpeDmaPort_e _DrvSclIfGetMhalPortId(HalVpeDmaPort_e enHalPortId);
static inline HalVpeDmaPort_e _DrvSclIfGetHalPortId(MHalVpeDmaPort_e enMhalPortId);
static inline HalSclDmaColorType_e _DrvSclIfGetHalDmaFormat(MHalPixelFormat_e enMhalPixelFmt);
static inline HalVpeDmaPort_e _DrvSclIfGetInputPort(MhalSclHandleConfig_t *pstMhalCtx);
static inline void _DrvSclIfProcessDbg(void *pstScHandler, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
static void _DrvSclIfSetFpsByPort(HalSclIrqScInts_t *pstSclHist, long long unsigned int u64Time, HalVpeDmaPort_e enHalPortId);
static void _DrvSclIfSetSclProcessHist(DrvSclIrqScIntsType_e enDrvIrqIntsType, long long unsigned int u64Time, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void _DrvSclIfSetProcessHist(HalSclHwCtxConfig_t *pstHalHwCtx, MhalSclHandleConfig_t *pstMhalCtx);
static inline void _DrvSclIfSetCmdqHandler(MhalSclHandleConfig_t *pstMhalCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
static inline void _DrvSclIfSetResetHandler(MhalSclHandleConfig_t *pstMhalCtx, unsigned char bTotalReset);
static inline unsigned char _DrvSclIfSetCropHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclCropConfig_t *pstCropCfg, const MHalVpeDmaPort_e enMhalPortId);
static inline unsigned char _DrvSclIfSetSizeHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclPortSizeConfig_t *pstSizeCfg);
static inline void _DrvSclIfSetRotHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclRotationConfig_t *pstRotCfg);
static inline void _DrvSclIfSetMirroFlipHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);
static inline unsigned char _DrvSclIfSetDmaHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg);
static inline void _DrvSclIfSetBufHandShakeHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVideoBufferInfo_t *pstVidBuffer, HalVpeDmaPort_e enHalPortId);
static inline void _DrvSclIfSetBufferHandler(MhalSclHandleConfig_t *pstMhalCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
static inline void _DrvSclIfSetMhalCtxInitVal(MhalSclHandleConfig_t *pstMhalCtx, MHalVpeSclWinSize_t *pstMaxWin);
static inline unsigned char _DrvSclIfFillMhalCtxSclInstance(MhalSclHandleConfig_t *pstMhalCtx, MHalVpeSclAttach_t *pstCreateCfg);
static void _DrvSclIfKeepAllocFunction(const MHalAllocPhyMem_t *pstAlloc);
static unsigned char _DrvSclIfExecQueryFunc(DrvSclCtxConfig_t *pstDrvCtx, HalQueryFuncConfig_t *pstQ);
static unsigned char _DrvSclIfExecSetSizeFunc(DrvSclCtxConfig_t *pstDrvCtx, MHalVpeDmaPort_e enMhalPortId);
static unsigned char _DrvSclIfExecSetBufferCfgFunc(DrvSclCtxConfig_t *pstDrvCtx);
inline unsigned char _DrvSclIfSwMessageCntCheck(MHalVpeSclMessageType_e enType, short unsigned int u16Cnt);
inline unsigned char _DrvSclIfSwGetMessageCnt(MHalVpeSclMessageType_e enType, short unsigned int *u16Cnt);
void DrvSclIfInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
void DrvSclIfDeInit(void);
unsigned char DrvSclIfCreateSclInstance(void **ppvScHandler);
unsigned char DrvSclIfDestroySclInstance(void *pvScHandler);
unsigned char DrvSclIfAttachSclInstance(const MHalVpeSclAttach_t *pstCreateCfg, void *ppvScHandler);
unsigned char DrvSclIfDetachSclInstance(void *pvScHandler);
unsigned char DrvSclIfSendSwMessage(void *pvScHandler, MHalVpeSclMessage_t *pCfg);
unsigned char DrvSclIfReceiveSwMessage(void *pvScHandler, MHalVpeSclMessage_t *pCfg);
unsigned char DrvSclIfReset(void *pvScHandler);
unsigned char DrvSclIfPreCropConfig(void *pvScHandler, const MHalVpeSclPreCropConfig_t *pstPreCropCfg);
unsigned char DrvSclIfPortSizeConfig(void *pvScHandler, const MHalVpeSclPortSizeConfig_t *pstSizeCfg);
unsigned char DrvSclIfRotationConfig(void *pvScHandler, const MHalVpeSclRotationConfig_t *pstRotCfg);
unsigned char DrvSclIfMirrorFlipConfig(void *pvScHandler, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);
unsigned char DrvSclIfDmaPortConfig(void *pvScHandler, const MHalVpeSclDmaConfig_t *pstDmaCfg);
unsigned char DrvSclIfProcess(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
unsigned char DrvSclIfSetWaitDone(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait);
void DrvSclIfSetbHist(unsigned char bEn);
inline unsigned char DrvSclIfGetbHist(void);
unsigned char DrvSclIfGetQpHistogram(void *pvScHandler, MHalVpeDmaPort_e enMhalPortId, unsigned int *pu32QpHistogram);
unsigned int DrvSclIfGetIrqNum(unsigned int u32InputMode, unsigned int u32Num);
unsigned char DrvSclIfEnableIrq(MHalVpeSclIrq_t *pCfg);
MHalVpeIrqStatus_e DrvSclIfCheckIrq(unsigned int u32InputMode, unsigned int u32Num);
unsigned char DrvSclIfGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);

static inline MHalVpeDmaPort_e _DrvSclIfGetMhalPortId(HalVpeDmaPort_e enHalPortId)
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
        case E_HAL_SCL_OUTPUT_PORT3:
            enMhalPortId = E_MHAL_SCL_OUTPUT_PORT3;
            break;
        case E_HAL_SCL_OUTPUT_PORT4:
            enMhalPortId = E_MHAL_SCL_OUTPUT_PORT4;
            break;
        case E_HAL_SCL_OUTPUT_PORT5:
            enMhalPortId = E_MHAL_SCL_OUTPUT_PORT5;
            break;
        case E_HAL_SCL_INPUT_PORT:
            enMhalPortId = E_MHAL_SCL_INPUT_PORT;
            break;
        case E_HAL_ROT_OUTPUT_PORT:
            enMhalPortId = E_MHAL_SCL_OUTPUT_PORTROT;
            break;
        default:
            enMhalPortId = E_MHAL_SCL_PORT_MAX;
            break;
    }
    return enMhalPortId;
}

static inline HalVpeDmaPort_e _DrvSclIfGetHalPortId(MHalVpeDmaPort_e enMhalPortId)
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
        case E_MHAL_SCL_OUTPUT_PORT4:
            enHalPortId = E_HAL_SCL_OUTPUT_PORT4;
            break;
        case E_MHAL_SCL_OUTPUT_PORT5:
            enHalPortId = E_HAL_SCL_OUTPUT_PORT5;
            break;
        case E_MHAL_SCL_OUTPUT_PORT6:
            enHalPortId = E_HAL_SCL_OUTPUT_PORT6;
            break;
        case E_MHAL_SCL_OUTPUT_PORT7:
            enHalPortId = E_HAL_SCL_OUTPUT_PORT7;
            break;
        case E_MHAL_SCL_OUTPUT_PORT8:
            enHalPortId = E_HAL_SCL_OUTPUT_PORT8;
            break;
        case E_MHAL_SCL_OUTPUT_PORTROT:
            enHalPortId = E_HAL_ROT_OUTPUT_PORT;
            break;
        case E_MHAL_SCL_INPUT_PORT:
            enHalPortId = E_HAL_SCL_INPUT_PORT;
            break;
        default:
            enHalPortId = E_HAL_DMA_PORT_MAX;
            break;
    }
    return enHalPortId;
}

static inline HalSclDmaColorType_e _DrvSclIfGetHalDmaFormat(MHalPixelFormat_e enMhalPixelFmt)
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
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
            enHalColorType = E_HAL_SCLDMA_COLOR_UYVY422;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            enHalColorType = E_HAL_SCLDMA_COLOR_VYUY422;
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
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE:
            enHalColorType = E_HAL_SCLDMA_COLOR_SP420_TILE;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_PLANAR:
            enHalColorType = E_HAL_SCLDMA_COLOR_YUVSep422;
            break;
        case E_MHAL_PIXEL_FRAME_YUV420_PLANAR:
            enHalColorType = E_HAL_SCLDMA_COLOR_YUVSep420;
            break;
        case E_MHAL_PIXEL_FRAME_YUV_MST_420:
            enHalColorType = E_HAL_SCLDMA_COLOR_NV12;
            break;
        case E_MHAL_PIXEL_FRAME_RGB565:
            enHalColorType = E_HAL_SCLDMA_COLOR_RGB565;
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
            DRV_SCLIF_ERR(120, "Not Support This Color Format: %d\n", enMhalPixelFmt);
            enHalColorType = E_HAL_SCLDMA_COLOR_NUM;
            break;
    }
    return enHalColorType;
}

static inline HalVpeDmaPort_e _DrvSclIfGetInputPort(MhalSclHandleConfig_t *pstMhalCtx)
{
    HalVpeDmaPort_e enHalPortId;

    if (pstMhalCtx
        && (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP
            || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT))
    {
        enHalPortId = E_HAL_SCL_INPUT_PORT;
    }
    else
    {
        enHalPortId = (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT0)   ? E_HAL_SCL_OUTPUT_PORT0
                      : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT1) ? E_HAL_SCL_OUTPUT_PORT1
                      : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT2) ? E_HAL_SCL_OUTPUT_PORT2
                      : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT3) ? E_HAL_SCL_OUTPUT_PORT3
                      : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT4) ? E_HAL_SCL_OUTPUT_PORT4
                      : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT5) ? E_HAL_SCL_OUTPUT_PORT5
                      : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_ROT)   ? E_HAL_ROT_OUTPUT_PORT
                                                                             : E_HAL_DMA_PORT_MAX;
    }
    return enHalPortId;
}

static inline void _DrvSclIfProcessDbg(void *pstScHandler, const MHalVpeSclOutputBufferConfig_t *pstBuffer)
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
            for (u32HalPortId = 0; u32HalPortId < E_HAL_DMA_PORT_MAX; u32HalPortId++)
            {
                u32MhalPortId = _DrvSclIfGetMhalPortId(u32HalPortId);
                if (pstHalHwCtx->stPortCfg[u32HalPortId].bBind)
                {
                    DRV_SCL_DBG(DRV_SCL_DBG_LV_PORT(u32MhalPortId), 171,
                                "Inst [%hu] Port [%d] En [%hhd] PhyAddr {0x%llx,0x%llx,0x%llx} Stride:{0x%x,0x%x,0x%x}\n",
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
        case E_DRV_SCL_IRQ_ADDPORT3QUEUE:
            pstHalHwCtx->stSclInts.u32PortProcessCount[E_HAL_SCL_OUTPUT_PORT3]++;
            pstHalHwCtx->stSclInts.u32PortProcessTotalCount[E_HAL_SCL_OUTPUT_PORT3]++;
            _DrvSclIfSetFpsByPort(&pstHalHwCtx->stSclInts, u64Time, E_HAL_SCL_OUTPUT_PORT3);
            break;
        case E_DRV_SCL_IRQ_ADDPORT4QUEUE:
            pstHalHwCtx->stSclInts.u32PortProcessCount[E_HAL_SCL_OUTPUT_PORT4]++;
            pstHalHwCtx->stSclInts.u32PortProcessTotalCount[E_HAL_SCL_OUTPUT_PORT4]++;
            _DrvSclIfSetFpsByPort(&pstHalHwCtx->stSclInts, u64Time, E_HAL_SCL_OUTPUT_PORT4);
            break;
        case E_DRV_SCL_IRQ_ADDPORT5QUEUE:
            pstHalHwCtx->stSclInts.u32PortProcessCount[E_HAL_SCL_OUTPUT_PORT5]++;
            pstHalHwCtx->stSclInts.u32PortProcessTotalCount[E_HAL_SCL_OUTPUT_PORT5]++;
            _DrvSclIfSetFpsByPort(&pstHalHwCtx->stSclInts, u64Time, E_HAL_SCL_OUTPUT_PORT5);
            break;
        case E_DRV_SCL_IRQ_ADDINPORTQUEUE:
            pstHalHwCtx->stSclInts.u32PortProcessCount[E_HAL_SCL_INPUT_PORT]++;
            pstHalHwCtx->stSclInts.u32PortProcessTotalCount[E_HAL_SCL_INPUT_PORT]++;
            _DrvSclIfSetFpsByPort(&pstHalHwCtx->stSclInts, u64Time, E_HAL_SCL_INPUT_PORT);
            break;
        case E_DRV_SCL_IRQ_ADDROTPORTQUEUE:
            pstHalHwCtx->stSclInts.u32PortProcessCount[E_HAL_ROT_OUTPUT_PORT]++;
            pstHalHwCtx->stSclInts.u32PortProcessTotalCount[E_HAL_ROT_OUTPUT_PORT]++;
            _DrvSclIfSetFpsByPort(&pstHalHwCtx->stSclInts, u64Time, E_HAL_ROT_OUTPUT_PORT);
            break;
        default:
            break;
    }
}

static inline void _DrvSclIfSetProcessHist(HalSclHwCtxConfig_t *pstHalHwCtx, MhalSclHandleConfig_t *pstMhalCtx)
{
    static long long unsigned int u64Cnt[6];
    long long unsigned int u64Time;
    HalVpeDmaPort_e enPortId;

    u64Time = DrvSclOsGetSystemTimeStamp();

    if (pstMhalCtx
        && (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ISP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF))
    {
        if (DrvSclIrqGetIsCMDQIdle(pstHalHwCtx->enIRQType))
        {
            DrvSclIrqSetCMDQIdle(pstHalHwCtx->enIRQType, FALSE);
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
        if (pstMhalCtx)
        {
            if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ISP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF)
            {
                u64Cnt[pstMhalCtx->eInMode]++;
                u64Cnt[pstMhalCtx->eInMode] = u64Cnt[pstMhalCtx->eInMode] & 0xFFFF;
                _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_PROCESSDIFF, u64Time, pstHalHwCtx);
                pstMhalCtx->stCtx.u16FenceId = (short unsigned int)u64Cnt[pstMhalCtx->eInMode];
                _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_PROCESSCNT, u64Cnt[pstMhalCtx->eInMode], pstHalHwCtx);
            }
            if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP
                || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
            {
                if (pstMhalCtx->stCtx.bEn[E_HAL_SCL_INPUT_PORT])
                {
                    u64Cnt[pstMhalCtx->eInMode]++;
                    u64Cnt[pstMhalCtx->eInMode] = u64Cnt[pstMhalCtx->eInMode] & 0xFFFF;
                    pstMhalCtx->stCtx.u16FenceId = (short unsigned int)u64Cnt[pstMhalCtx->eInMode];
                    _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_ADDINPORTQUEUE, u64Time, pstHalHwCtx);
                    _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_PROCESSCNT, u64Cnt[pstMhalCtx->eInMode], pstHalHwCtx);
                }
                if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT && pstMhalCtx->stCtx.bEn[E_HAL_ROT_OUTPUT_PORT])
                {
                    u64Cnt[E_HAL_SCL_INPUT_MODE_ROT]++;
                    u64Cnt[E_HAL_SCL_INPUT_MODE_ROT] = u64Cnt[E_HAL_SCL_INPUT_MODE_ROT] & 0xFFFF;
                    pstMhalCtx->stCtx.u16FenceId = (short unsigned int)u64Cnt[E_HAL_SCL_INPUT_MODE_ROT];
                    _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_ADDROTPORTQUEUE, u64Time, pstHalHwCtx);
                    _DrvSclIfSetSclProcessHist(E_DRV_SCL_IRQ_PROCESSCNT, u64Cnt[pstMhalCtx->eInMode], pstHalHwCtx);
                }
            }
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

static inline void _DrvSclIfSetResetHandler(MhalSclHandleConfig_t *pstMhalCtx, unsigned char bTotalReset)
{
    pstMhalCtx->stCtx.bTotalReset = bTotalReset;
}

static inline unsigned char _DrvSclIfSetCropHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclCropConfig_t *pstCropCfg, const MHalVpeDmaPort_e enMhalPortId)
{
    unsigned char bChange = FALSE;
    HalVpeDmaPort_e enHalPortId;

    if (enMhalPortId == E_MHAL_SCL_PORT_MAX)
    {
        if ((pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Height == pstCropCfg->stCropWin.u16Height || !pstCropCfg->stCropWin.u16Height)
            && (pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Width == pstCropCfg->stCropWin.u16Width || !pstCropCfg->stCropWin.u16Width)
            && pstCropCfg->stCropWin.u16X == pstMhalCtx->stCtx.stCropCfg.stCropWin.u16X
            && pstCropCfg->stCropWin.u16Y == pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Y
            && pstMhalCtx->stCtx.stCropCfg.bCropEn == pstCropCfg->bCropEn)
        {
            bChange = FALSE;
        }
        else
        {
            pstMhalCtx->stCtx.stCropCfg.bCropEn = pstCropCfg->bCropEn;
            pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Height = pstCropCfg->stCropWin.u16Height;
            pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Width = pstCropCfg->stCropWin.u16Width;
            pstMhalCtx->stCtx.stCropCfg.stCropWin.u16X = pstCropCfg->stCropWin.u16X;
            pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Y = pstCropCfg->stCropWin.u16Y;
            pstMhalCtx->stCtx.bCheckSizeRation = TRUE;
            bChange = TRUE;
        }
    }
    else
    {
        enHalPortId = _DrvSclIfGetHalPortId(enMhalPortId);
        if ((pstMhalCtx->stCtx.stPreCropCfg[enHalPortId].stCropWin.u16Height == pstCropCfg->stCropWin.u16Height
             || !pstCropCfg->stCropWin.u16Height)
            && (pstMhalCtx->stCtx.stPreCropCfg[enHalPortId].stCropWin.u16Width == pstCropCfg->stCropWin.u16Width
                || !pstCropCfg->stCropWin.u16Width)
            && pstCropCfg->stCropWin.u16X == pstMhalCtx->stCtx.stPreCropCfg[enHalPortId].stCropWin.u16X
            && pstCropCfg->stCropWin.u16Y == pstMhalCtx->stCtx.stPreCropCfg[enHalPortId].stCropWin.u16Y
            && pstMhalCtx->stCtx.stPreCropCfg[enHalPortId].bCropEn == pstCropCfg->bCropEn)
        {
            bChange = FALSE;
        }
        else
        {
            pstMhalCtx->stCtx.stPreCropCfg[enHalPortId].bCropEn = pstCropCfg->bCropEn;
            pstMhalCtx->stCtx.stPreCropCfg[enHalPortId].stCropWin.u16Height = pstCropCfg->stCropWin.u16Height;
            pstMhalCtx->stCtx.stPreCropCfg[enHalPortId].stCropWin.u16Width = pstCropCfg->stCropWin.u16Width;
            pstMhalCtx->stCtx.stPreCropCfg[enHalPortId].stCropWin.u16X = pstCropCfg->stCropWin.u16X;
            pstMhalCtx->stCtx.stPreCropCfg[enHalPortId].stCropWin.u16Y = pstCropCfg->stCropWin.u16Y;
            pstMhalCtx->stCtx.bCheckSizeRation = TRUE;
            bChange = TRUE;
            if (!pstMhalCtx->stCtx.bUserSetPortSize[enHalPortId])
            {
                pstMhalCtx->stCtx.stPortSizeCfg[enHalPortId].u16Width = pstCropCfg->stCropWin.u16Width;
                pstMhalCtx->stCtx.stPortSizeCfg[enHalPortId].u16Height = pstCropCfg->stCropWin.u16Height;
            }
        }
    }
    return bChange;
}

static inline unsigned char _DrvSclIfSetSizeHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclPortSizeConfig_t *pstSizeCfg)
{
    HalVpeDmaPort_e enHalPortId;
    unsigned char bChange = FALSE;

    enHalPortId = _DrvSclIfGetHalPortId(pstSizeCfg->enPort);
    if (enHalPortId == E_HAL_SCL_INPUT_PORT)
    {
        if (pstMhalCtx->stCtx.stInputCfg.u16Width != pstSizeCfg->u16Width)
        {
            pstMhalCtx->stCtx.stInputCfg.u16Width = pstSizeCfg->u16Width;
            pstMhalCtx->stCtx.bCheckSizeRation = FALSE;
            bChange = TRUE;
        }
        if (pstMhalCtx->stCtx.stInputCfg.u16Height != pstSizeCfg->u16Height)
        {
            pstMhalCtx->stCtx.stInputCfg.u16Height = pstSizeCfg->u16Height;
            pstMhalCtx->stCtx.bCheckSizeRation = FALSE;
            bChange = TRUE;
        }
    }
    else if (enHalPortId >= E_HAL_DMA_PORT_MAX)
    {
        return bChange;
    }
    if (pstMhalCtx->stCtx.stPortSizeCfg[enHalPortId].u16Width != pstSizeCfg->u16Width)
    {
        pstMhalCtx->stCtx.stPortSizeCfg[enHalPortId].u16Width = pstSizeCfg->u16Width;
        pstMhalCtx->stCtx.bCheckSizeRation = FALSE;
        bChange = TRUE;
    }
    if (pstMhalCtx->stCtx.stPortSizeCfg[enHalPortId].u16Height != pstSizeCfg->u16Height)
    {
        pstMhalCtx->stCtx.stPortSizeCfg[enHalPortId].u16Height = pstSizeCfg->u16Height;
        pstMhalCtx->stCtx.bCheckSizeRation = FALSE;
        bChange = TRUE;
    }
    if (pstMhalCtx->stCtx.stFilterCfg[enHalPortId].enType
        != ((pstSizeCfg->stCfg.enType == E_MHAL_VPE_SCL_FILTER_BILINEAR)  ? E_HAL_SCL_FILTER_BILINEAR
            : (pstSizeCfg->stCfg.enType == E_MHAL_VPE_SCL_FILTER_BICUBIC) ? E_HAL_SCL_FILTER_BICUBIC
            : (pstSizeCfg->stCfg.enType == E_MHAL_VPE_SCL_FILTER_SELFDEFINED && pstSizeCfg->stCfg.pvCfg)
                ? E_HAL_SCL_FILTER_SELFDEFINED
                : E_HAL_SCL_FILTER_AUTO))
    {
        pstMhalCtx->stCtx.stFilterCfg[enHalPortId].enType =
            (pstSizeCfg->stCfg.enType == E_MHAL_VPE_SCL_FILTER_BILINEAR)  ? E_HAL_SCL_FILTER_BILINEAR
            : (pstSizeCfg->stCfg.enType == E_MHAL_VPE_SCL_FILTER_BICUBIC) ? E_HAL_SCL_FILTER_BICUBIC
            : (pstSizeCfg->stCfg.enType == E_MHAL_VPE_SCL_FILTER_SELFDEFINED && pstSizeCfg->stCfg.pvCfg)
                ? E_HAL_SCL_FILTER_SELFDEFINED
                : E_HAL_SCL_FILTER_AUTO;
        bChange = TRUE;
    }
    if (pstMhalCtx->stCtx.stFilterCfg[enHalPortId].enType == E_HAL_SCL_FILTER_SELFDEFINED)
    {
        if (pstMhalCtx->stCtx.stFilterCfg[enHalPortId].pvCfg != pstSizeCfg->stCfg.pvCfg)
        {
            pstMhalCtx->stCtx.stFilterCfg[enHalPortId].pvCfg = pstSizeCfg->stCfg.pvCfg;
            bChange = TRUE;
        }
    }
    else
    {
        pstMhalCtx->stCtx.stFilterCfg[enHalPortId].pvCfg = NULL;
    }
    pstMhalCtx->stCtx.bUserSetPortSize[enHalPortId] = TRUE;
    return bChange;
}

static inline void _DrvSclIfSetRotHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclRotationConfig_t *pstRotCfg)
{
    HalVpeDmaPort_e enHalPortId;

    enHalPortId = (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT0)   ? E_HAL_SCL_OUTPUT_PORT0
                  : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT1) ? E_HAL_SCL_OUTPUT_PORT1
                  : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT2) ? E_HAL_SCL_OUTPUT_PORT2
                  : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT3) ? E_HAL_SCL_OUTPUT_PORT3
                  : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT4) ? E_HAL_SCL_OUTPUT_PORT4
                  : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_PORT5) ? E_HAL_SCL_OUTPUT_PORT5
                  : (pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_ROT)   ? E_HAL_ROT_OUTPUT_PORT
                                                                         : E_HAL_DMA_PORT_MAX;
    if (enHalPortId < E_HAL_DMA_PORT_MAX)
        pstMhalCtx->stCtx.enRot[enHalPortId] = (HalVpeSclRotationType_e)pstRotCfg->enRotType;
    enHalPortId = _DrvSclIfGetInputPort(pstMhalCtx);
    if (enHalPortId < E_HAL_DMA_PORT_MAX)
        pstMhalCtx->stCtx.enRot[enHalPortId] = (HalVpeSclRotationType_e)pstRotCfg->enRotType;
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

static inline unsigned char _DrvSclIfSetDmaHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg)
{
    HalVpeDmaPort_e enHalPortId;
    unsigned char bRet = FALSE;

    enHalPortId = _DrvSclIfGetHalPortId(pstDmaCfg->enPort);
    if (enHalPortId >= E_HAL_DMA_PORT_MAX)
    {
        return bRet;
    }
    pstMhalCtx->stCtx.enCompress[enHalPortId] = (HalPixelCompressMode_e)pstDmaCfg->enCompress;
    pstMhalCtx->stCtx.enPortFormat[enHalPortId] = _DrvSclIfGetHalDmaFormat(pstDmaCfg->enFormat);
    pstMhalCtx->stCtx.enWdmaType[enHalPortId] = (HalVpeWDMAType_e)pstDmaCfg->enWdmaType;
    pstMhalCtx->stCtx.u16MatchLine[enHalPortId] = pstDmaCfg->u16MatchLine;
    if (enHalPortId == E_HAL_SCL_INPUT_PORT)
    {
        pstMhalCtx->stCtx.enInputFormat = pstMhalCtx->stCtx.enPortFormat[enHalPortId];
        pstMhalCtx->stCtx.enInputCompress = pstMhalCtx->stCtx.enCompress[enHalPortId];
    }
    bRet = (pstMhalCtx->stCtx.enPortFormat[enHalPortId] == E_HAL_SCLDMA_COLOR_NUM) ? FALSE : TRUE;
    return bRet;
}

static inline void _DrvSclIfSetBufHandShakeHandler(MhalSclHandleConfig_t *pstMhalCtx, const MHalVideoBufferInfo_t *pstVidBuffer, HalVpeDmaPort_e enHalPortId)
{
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpdHkInfo.enPortId = enHalPortId;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpdHkInfo.u16RingBufHeight = pstVidBuffer->u16RingBufHeight;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpdHkInfo.bJpeHkEn = (pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI || pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
                                          || pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? TRUE : FALSE;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpdHkInfo.bEmi = (pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
                                      || pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? TRUE : FALSE;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpdHkInfo.bRingEn = (pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? TRUE : FALSE;

    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpeHkInfo.enPortId = enHalPortId;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpeHkInfo.bJpeHkEn = (pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI || pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
                                          || pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? TRUE : FALSE;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpeHkInfo.bEmi = (pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
                                      || pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? TRUE : FALSE;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpeHkInfo.bRingEn = (pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI) ? TRUE : FALSE;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpeHkInfo.u16FrameIdx = pstVidBuffer->u16FrameIdx;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpeHkInfo.u16RingBufStartLine = pstVidBuffer->u16RingBufStartLine;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpeHkInfo.u16RingBufHeight = pstVidBuffer->u16RingBufHeight;
    DrvSclOsMemcpy(pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpeHkInfo.u64PhyEndAddr, pstVidBuffer->u64PhyEndAddr, sizeof(pstVidBuffer->u64PhyEndAddr));
    DrvSclOsMemcpy(pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stJpeHkInfo.u64PhyRingStartAddr, pstVidBuffer->u64PhyRingStartAddr, sizeof(pstVidBuffer->u64PhyRingStartAddr));

    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stVencHkInfo.enPortId = enHalPortId;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stVencHkInfo.bHkRing = (pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING) ? TRUE : FALSE;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stVencHkInfo.bHkDual = (pstMhalCtx->stCtx.enWdmaType[enHalPortId] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL) ? TRUE : FALSE;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stVencHkInfo.u16FrameIdx = pstVidBuffer->u16FrameIdx;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stVencHkInfo.u16RingBufStartLine = pstVidBuffer->u16RingBufStartLine;
    pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stVencHkInfo.u16RingBufHeight = pstVidBuffer->u16RingBufHeight;
    DrvSclOsMemcpy(pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stVencHkInfo.u64PhyEndAddr, pstVidBuffer->u64PhyEndAddr, sizeof(pstVidBuffer->u64PhyEndAddr));
    DrvSclOsMemcpy(pstMhalCtx->stCtx.stDmaBufCfg[enHalPortId].stVencHkInfo.u64PhyRingStartAddr, pstVidBuffer->u64PhyRingStartAddr, sizeof(pstVidBuffer->u64PhyRingStartAddr));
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

static inline void _DrvSclIfSetMhalCtxInitVal(MhalSclHandleConfig_t *pstMhalCtx, MHalVpeSclWinSize_t *pstMaxWin)
{
    unsigned int u32PortId;

    pstMhalCtx->stCtx.stInputCfg.u16Height = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Height);
    pstMhalCtx->stCtx.stInputCfg.u16Width = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Width);
    pstMhalCtx->stCtx.enInputFormat = E_HAL_SCLDMA_COLOR_YUYV422;
    pstMhalCtx->stCtx.enInputCompress = E_HAL_COMPRESS_MODE_NONE;
    pstMhalCtx->stCtx.stCropCfg.bCropEn = FALSE;
    pstMhalCtx->stCtx.stCropCfg.stCropWin.u16X = 0;
    pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Y = 0;
    pstMhalCtx->stCtx.stCropCfg.stCropWin.u16Height = DRV_SCL_SIZE_LIMIT(pstMaxWin->u16Height);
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

static inline unsigned char _DrvSclIfFillMhalCtxSclInstance(MhalSclHandleConfig_t *pstMhalCtx, MHalVpeSclAttach_t *pstCreateCfg)
{
    pstMhalCtx->eInst = (pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_ROT
                         || pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_MAP
                         || pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_RDMA)
                            ? E_HAL_VPE_SCL_SUB
                            : E_HAL_VPE_SCL_MAIN;
    pstMhalCtx->eInMode = (pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_ISP)    ? E_HAL_SCL_INPUT_MODE_ISP
                          : (pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_RDMA) ? E_HAL_SCL_INPUT_MODE_RDMA
                          : (pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_VIF)  ? E_HAL_SCL_INPUT_MODE_VIF
                          : (pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_MAP)  ? E_HAL_SCL_INPUT_MODE_MAP
                          : (pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_ROT)  ? E_HAL_SCL_INPUT_MODE_ROT
                                                                                           : E_HAL_SCL_INPUT_MODE_ISP;
    pstMhalCtx->eInDev = (pstCreateCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0)   ? E_HAL_SCL_INPUT_DEVICE_0
                         : (pstCreateCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_1) ? E_HAL_SCL_INPUT_DEVICE_1
                         : (pstCreateCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_2) ? E_HAL_SCL_INPUT_DEVICE_2
                         : (pstCreateCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_3) ? E_HAL_SCL_INPUT_DEVICE_3
                                                                                       : E_HAL_SCL_INPUT_DEVICE_0;
    pstMhalCtx->eInMode = (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA && pstMhalCtx->eInDev != E_HAL_SCL_INPUT_DEVICE_0)
                              ? ((pstMhalCtx->eInDev == E_HAL_SCL_INPUT_DEVICE_1) ? E_HAL_SCL_INPUT_MODE_DIP : pstMhalCtx->eInMode)
                              : pstMhalCtx->eInMode;
    if (pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_PAT)
    {
        pstMhalCtx->eInMode = (pstCreateCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0)   ? E_HAL_SCL_INPUT_MODE_ISP
                              : (pstCreateCfg->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_1) ? E_HAL_SCL_INPUT_MODE_VIF
                                                                                            : E_HAL_SCL_INPUT_MODE_NUM;
        pstMhalCtx->eInDev = E_HAL_SCL_INPUT_DEVICE_0;
        pstMhalCtx->stCtx.enPatType = E_HAL_PATGEN_STATIC_TIMEGEN;
    }
    else
    {
        pstMhalCtx->stCtx.enPatType = E_HAL_PATGEN_OFF;
    }
    if (!(((pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ISP
            || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT
            || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_MAP)
           && pstMhalCtx->eInDev == E_HAL_SCL_INPUT_DEVICE_0)
          || (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP && pstMhalCtx->eInDev == E_HAL_SCL_INPUT_DEVICE_1)))
    {
        DRV_SCLIF_ERR(672, "Not Support This Device Inputmode:%d Number:%d \n", pstMhalCtx->eInMode, pstMhalCtx->eInDev);
        return FALSE;
    }
    pstMhalCtx->eOutMode = 0;
    pstMhalCtx->eOutMode |= (pstCreateCfg->enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT0) ? E_HAL_SCL_OUTPUT_MODE_PORT0 : 0;
    pstMhalCtx->eOutMode |= (pstCreateCfg->enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT1) ? E_HAL_SCL_OUTPUT_MODE_PORT1 : 0;
    pstMhalCtx->eOutMode |= (pstCreateCfg->enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT2) ? E_HAL_SCL_OUTPUT_MODE_PORT2 : 0;
    pstMhalCtx->eOutMode |= (pstCreateCfg->enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT3) ? E_HAL_SCL_OUTPUT_MODE_PORT3 : 0;
    pstMhalCtx->eOutMode |= (pstCreateCfg->enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT4) ? E_HAL_SCL_OUTPUT_MODE_PORT4 : 0;
    pstMhalCtx->eOutMode |= (pstCreateCfg->enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT5) ? E_HAL_SCL_OUTPUT_MODE_PORT5 : 0;
    pstMhalCtx->eOutMode |= (pstCreateCfg->enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT6) ? E_HAL_SCL_OUTPUT_MODE_PORT6 : 0;
    pstMhalCtx->eOutMode |= (pstCreateCfg->enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT7) ? E_HAL_SCL_OUTPUT_MODE_PORT7 : 0;
    pstMhalCtx->eOutMode |= (pstCreateCfg->enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT8) ? E_HAL_SCL_OUTPUT_MODE_PORT8 : 0;
    pstMhalCtx->eOutMode |= (pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_RDMA
                             || pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_MAP)
                                ? E_HAL_SCL_OUTPUT_MODE_IN
                                : 0;
    pstMhalCtx->eOutMode = (pstCreateCfg->enInputPortMode == E_MHAL_SCL_INPUT_MODE_ROT)
                               ? (E_HAL_SCL_OUTPUT_MODE_IN | E_HAL_SCL_OUTPUT_MODE_ROT)
                               : pstMhalCtx->eOutMode;
    _DrvSclIfSetMhalCtxInitVal(pstMhalCtx, &pstCreateCfg->stDefaultSize);
    return TRUE;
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
    HalQueryFuncConfig_t stQ;
    HalSetSizeConfig_t stCfg;
    HalSclQueryRet_e enQueryRet;
    unsigned int u32HalPortId;
    unsigned char bRet = TRUE;

    stQ.stInQ.enQF = E_HAL_QUERY_SCL_SIZECONFIG;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.enCfgPortId = _DrvSclIfGetHalPortId(enMhalPortId);
    stQ.stInQ.u32CfgSize = sizeof(HalSetSizeConfig_t);
    for (u32HalPortId = 0; u32HalPortId < E_HAL_DMA_PORT_MAX; u32HalPortId++)
    {
        stQ.stInQ.enPortId = u32HalPortId;
        enQueryRet = _DrvSclIfExecQueryFunc(pstDrvCtx, &stQ);
        if (stQ.stInQ.enCfgPortId == u32HalPortId && enQueryRet != E_HAL_QUERY_SCL_OK)
        {
            if (enQueryRet != E_HAL_QUERY_SCL_NONEED)
            {
                bRet = FALSE;
            }
        }
    }
    return bRet;
}

static unsigned char _DrvSclIfExecSetBufferCfgFunc(DrvSclCtxConfig_t *pstDrvCtx)
{
    HalQueryFuncConfig_t stQ;
    HalSetProcessConfig_t stCfg;
    unsigned int u32HalPortId;
    HalSclQueryRet_e enQRet;
    unsigned char bRet = TRUE;

    stQ.stInQ.enQF = E_HAL_QUERY_SCL_PROCESS;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.u32CfgSize = sizeof(HalSetProcessConfig_t);
    for (u32HalPortId = 0; u32HalPortId < E_HAL_DMA_PORT_MAX; u32HalPortId++)
    {
        stQ.stInQ.enPortId = u32HalPortId;
        enQRet = _DrvSclIfExecQueryFunc(pstDrvCtx, &stQ);
        if (enQRet == E_HAL_QUERY_SCL_OK)
        {
            bRet++;
        }
        else if (enQRet == E_HAL_QUERY_SCL_CFGERR || enQRet == E_HAL_QUERY_SCL_SIZEERR)
        {
            bRet = FALSE;
            break;
        }
    }
    return bRet;
}

inline unsigned char _DrvSclIfSwMessageCntCheck(MHalVpeSclMessageType_e enType, short unsigned int u16Cnt)
{
    short unsigned int u16CheckCnt;

    switch (enType)
    {
        case E_MHAL_SCL_MESSAGE_VENC_FRAMECNT:
            u16CheckCnt = 1;
            break;
        default:
            u16CheckCnt = 0;
            break;
    }
    return (u16CheckCnt == u16Cnt) ? TRUE : FALSE;
}

inline unsigned char _DrvSclIfSwGetMessageCnt(MHalVpeSclMessageType_e enType, short unsigned int *u16Cnt)
{
    switch (enType)
    {
        case E_MHAL_SCL_MESSAGE_VENC_FRAMECNT:
            *u16Cnt = 1;
            break;
        default:
            *u16Cnt = 0;
            break;
    }
    return TRUE;
}

void DrvSclIfInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf)
{
    _DrvSclIfKeepAllocFunction(pstAlloc);
    DrvSclOsSetAccessRegMode(E_DRV_SCLOS_AccessReg_CPU);
    DrvSclIrqInit();
    DrvSclCtxInit();
    DrvSclModuleClkInit();
    HalSclInit();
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

unsigned char DrvSclIfCreateSclInstance(void **ppvScHandler)
{
    unsigned char bRet;
    DrvSclCtxConfig_t *pstDrvCtx;

    pstDrvCtx = DrvSclCtxAllocate(E_DRV_SCL_CTX_ID_SC_ALL);
    if (pstDrvCtx == NULL)
    {
        DRV_SCLIF_ERR(878, "SclCtxAllocate Fail\n");
        bRet = FALSE;
    }
    else
    {
        *ppvScHandler = pstDrvCtx;
        bRet = TRUE;
    }
    return bRet;
}

unsigned char DrvSclIfDestroySclInstance(void *pvScHandler)
{
    unsigned char bRet = TRUE;
    DrvSclCtxConfig_t *pstDrvCtx;

    if (pvScHandler == NULL)
    {
        DRV_SCLIF_ERR(891, "Handler is Empty\n");
        return FALSE;
    }
    pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    if (DrvSclCtxFree(pstDrvCtx) == FALSE)
    {
        DRV_SCLIF_ERR(899, "SclCtx Free Fail\n");
        return FALSE;
    }
    return bRet;
}

unsigned char DrvSclIfAttachSclInstance(const MHalVpeSclAttach_t *pstCreateCfg, void *ppvScHandler)
{
    unsigned char bRet = TRUE;
    DrvSclCtxConfig_t *pstDrvCtx;

    if (ppvScHandler)
    {
        pstDrvCtx = (DrvSclCtxConfig_t *)ppvScHandler;
        if (!_DrvSclIfFillMhalCtxSclInstance((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, (MHalVpeSclAttach_t *)pstCreateCfg))
        {
            bRet = FALSE;
        }
        else if (HalSclCreateChannel(&pstDrvCtx->stCtx))
        {
            DRV_SCLIF_ERR(917, "Attach Inst Fail\n");
            bRet = FALSE;
        }
    }
    else
    {
        DRV_SCLIF_ERR(923, "Handler is Empty\n");
        bRet = FALSE;
    }
    return bRet;
}

unsigned char DrvSclIfDetachSclInstance(void *pvScHandler)
{
    unsigned char bRet = TRUE;
    DrvSclCtxConfig_t *pstDrvCtx;
    DrvSclCtxLastCtxType_e enLastType;
    HalQueryFuncConfig_t stQ;
    HalSetSwResetConfig_t stCfg;

    memset(&stQ, 0, sizeof(HalQueryFuncConfig_t));
    if (pvScHandler == NULL)
    {
        bRet = FALSE;
        DRV_SCLIF_ERR(941, "Handler is Empty\n");
        return bRet;
    }
    pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    enLastType = DrvSclCtxIsLastHandler(pstDrvCtx);
    if (enLastType & E_DRV_SCL_CTX_LAST_SC_ALL)
    {
        HalSclCloseHw(&pstDrvCtx->stCtx);
    }
    if (enLastType == E_DRV_SCL_CTX_LAST_SC_ALL)
    {
        stQ.stInQ.enQF = E_HAL_QUERY_SCL_RESET;
        stQ.stInQ.pCfg = &stCfg;
        stQ.stInQ.u32CfgSize = sizeof(HalSetSwResetConfig_t);
        _DrvSclIfSetResetHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, TRUE);
        bRet = (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) == E_HAL_QUERY_SCL_OK) ? TRUE : FALSE;
    }
    DrvSclCtxClean(pstDrvCtx);
    return bRet;
}

unsigned char DrvSclIfSendSwMessage(void *pvScHandler, MHalVpeSclMessage_t *pCfg)
{
    unsigned char bRet = TRUE;
    short unsigned int u16Cnt;
    short unsigned int u16Idx;
    short unsigned int u16Val;
    short unsigned int u16Msk;
    unsigned int u32Reg;

    u16Cnt = pCfg->u16MessageCnt;
    if (_DrvSclIfSwMessageCntCheck(pCfg->enType, u16Cnt))
    {
        for (u16Idx = 0; u16Idx < u16Cnt; u16Idx++)
        {
            u16Val = pCfg->p16Val[u16Idx];
            u16Msk = pCfg->p16Msk ? pCfg->p16Msk[u16Idx] : 0;
            u16Msk = u16Msk ? u16Msk : 0xFFFF;
            if (pCfg->enType == E_MHAL_SCL_MESSAGE_VENC_FRAMECNT)
            {
                u32Reg = DRV_SCLIF_SW_MSG_VENC_FRAMECNT_REG;
                DrvSclIfRegWMsk(pCfg->pstCmdQInfo, u32Reg, u16Val, u16Msk);
            }
        }
    }
    else
    {
        DRV_SCLIF_ERR(1003, "Message Cnt not currect\n");
    }
    return bRet;
}

unsigned char DrvSclIfReceiveSwMessage(void *pvScHandler, MHalVpeSclMessage_t *pCfg)
{
    short unsigned int u16Idx;
    short unsigned int u16Val;
    unsigned int u32Reg;
    unsigned char bRet;

    bRet = _DrvSclIfSwGetMessageCnt(pCfg->enType, &pCfg->u16MessageCnt);
    for (u16Idx = 0; u16Idx < pCfg->u16MessageCnt; u16Idx++)
    {
        if (pCfg->enType == E_MHAL_SCL_MESSAGE_VENC_FRAMECNT && u16Idx == 0)
        {
            u32Reg = DRV_SCLIF_SW_MSG_VENC_FRAMECNT_REG;
            u16Val = DrvSclIfRegR(u32Reg);
            pCfg->p16Val[u16Idx] = u16Val;
        }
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

unsigned char DrvSclIfPreCropConfig(void *pvScHandler, const MHalVpeSclPreCropConfig_t *pstPreCropCfg)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet = TRUE;

    if (_DrvSclIfGetHalPortId(pstPreCropCfg->enPort) < E_HAL_SCL_OUTPUT_PORT_NUM)
    {
        if (_DrvSclIfSetCropHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, &pstPreCropCfg->stCropInfo,
                                    pstPreCropCfg->enPort))
        {
            DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
            _DrvSclIfExecSetSizeFunc(pstDrvCtx, pstPreCropCfg->enPort);
            DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
        }
    }
    else
    {
        bRet = FALSE;
    }
    return bRet;
}

unsigned char DrvSclIfPortSizeConfig(void *pvScHandler, const MHalVpeSclPortSizeConfig_t *pstSizeCfg)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet = TRUE;

    if (_DrvSclIfSetSizeHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, pstSizeCfg))
    {
        DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
        bRet = _DrvSclIfExecSetSizeFunc(pstDrvCtx, pstSizeCfg->enPort);
        DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
    }
    return bRet;
}

unsigned char DrvSclIfRotationConfig(void *pvScHandler, const MHalVpeSclRotationConfig_t *pstRotCfg)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet = FALSE;
    HalVpeDmaPort_e enHalPortId;
    HalQueryFuncConfig_t stQ;
    HalSetImageConfig_t stCfg;

    enHalPortId = _DrvSclIfGetInputPort((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx);
    stQ.stInQ.enPortId = enHalPortId;
    _DrvSclIfSetRotHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, pstRotCfg);
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_ROTATION;
    stQ.stInQ.pCfg = &stCfg;
    stQ.stInQ.u32CfgSize = sizeof(HalSetImageConfig_t);
    if (enHalPortId < E_HAL_DMA_PORT_MAX)
    {
        DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
        bRet = (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) == E_HAL_QUERY_SCL_OK) ? TRUE : FALSE;
        DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
    }
    return bRet;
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
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet;
    HalVpeDmaPort_e enHalPortId;
    HalQueryFuncConfig_t stQ;
    HalSetDmaConfig_t stCfg;

    bRet = _DrvSclIfSetDmaHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, pstDmaCfg);
    stQ.stInQ.enQF = E_HAL_QUERY_SCL_DMACONFIG;
    stQ.stInQ.pCfg = &stCfg;
    enHalPortId = _DrvSclIfGetHalPortId(pstDmaCfg->enPort);
    stQ.stInQ.enPortId = enHalPortId;
    stQ.stInQ.u32CfgSize = sizeof(HalSetDmaConfig_t);
    if (enHalPortId >= E_HAL_DMA_PORT_MAX || bRet == FALSE)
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

unsigned char DrvSclIfProcess(void *pvScHandler, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    DrvSclCtxConfig_t *pstDrvCtx = (DrvSclCtxConfig_t *)pvScHandler;
    unsigned char bRet = FALSE;
    HalQueryFuncConfig_t stQ;
    HalSetRegFilpConfig_t stCfg;

    _DrvSclIfProcessDbg(pvScHandler, pstBuffer);
    DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
    _DrvSclIfSetBufferHandler((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx, pstCmdQInf, pstBuffer);
    _DrvSclIfSetProcessHist((HalSclHwCtxConfig_t *)pstDrvCtx->stCtx.pvSclHalHwCtx, (MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx);
    if (_DrvSclIfExecSetBufferCfgFunc(pstDrvCtx))
    {
        stQ.stInQ.enQF = E_HAL_QUERY_SCL_FLIPREG;
        stQ.stInQ.pCfg = &stCfg;
        stQ.stInQ.enPortId = _DrvSclIfGetInputPort((MhalSclHandleConfig_t *)pstDrvCtx->stCtx.pvSclMhalCtx);
        stQ.stInQ.u32CfgSize = sizeof(HalSetRegFilpConfig_t);
        bRet = (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) == E_HAL_QUERY_SCL_OK) ? TRUE : FALSE;
    }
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

unsigned char DrvSclIfGetQpHistogram(void *pvScHandler, MHalVpeDmaPort_e enMhalPortId, unsigned int *pu32QpHistogram)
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
    {
        bRet = FALSE;
    }
    else
    {
        DrvSclCtxSetLockConfig(pstDrvCtx->enCtxId);
        if (_DrvSclIfExecQueryFunc(pstDrvCtx, &stQ) != E_HAL_QUERY_SCL_OK)
        {
            bRet = FALSE;
        }
        else
        {
            *pu32QpHistogram = stCfg.u32QpHistogram;
        }
        DrvSclCtxSetUnlockConfig(pstDrvCtx->enCtxId);
    }
    return bRet;
}

unsigned int DrvSclIfGetIrqNum(unsigned int u32InputMode, unsigned int u32Num)
{
    unsigned int u32IrqNum;
    HalSclIrqScTopType_e enIrqTop;
    HalSclIrqEnableType_e enIrqType;

    enIrqType = DRV_SCLIF_GET_HAL_IRQ_TYPE(u32InputMode, u32Num);
    enIrqTop = DRV_SCLIF_GET_IRQ_TOP(enIrqType);
    u32IrqNum = DrvSclOsGetSclIrqID(enIrqTop);
    return u32IrqNum;
}

unsigned char DrvSclIfEnableIrq(MHalVpeSclIrq_t *pCfg)
{
    unsigned char bEn;
    HalSclIrqEnableType_e enHalIrqType;
    HalSclIrqEnableMode_e enHalIrqMode;
    unsigned char bRet = TRUE;

    bEn = pCfg->u8En;
    enHalIrqType = DRV_SCLIF_GET_HAL_IRQ_TYPE(pCfg->enInputMode, pCfg->enInputDevNum);
    enHalIrqMode = bEn ? ((pCfg->enIrqMode & (E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_ONLYDONEINT_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE))
                          | ((pCfg->enOutputPort & 0x3F) << 16)
                          | ((pCfg->enMatchlinePort & 0x3F) << 8))
                       : 0;
    DrvSclIrqSetSclIsrOpenMode(enHalIrqType, enHalIrqMode);
    if (bEn)
    {
        bRet = DrvSclIrqEnableIrq(enHalIrqType);
    }
    else
    {
        DrvSclIrqDisableIrq(enHalIrqType);
    }
    return bRet;
}

MHalVpeIrqStatus_e DrvSclIfCheckIrq(unsigned int u32InputMode, unsigned int u32Num)
{
    MHalVpeIrqStatus_e eMhalIrqStat = E_MHAL_SCL_IRQ_NONE;
    DrvSclIrqScIntsType_e enDrvIsrRet;
    HalSclIrqEnableType_e enHalIrqType;
    long long unsigned int u64Time;

    enHalIrqType = DRV_SCLIF_GET_HAL_IRQ_TYPE(u32InputMode, u32Num);
    u64Time = DrvSclOsGetSystemTimeStamp();
    enDrvIsrRet = DrvSclIrqIsrHandler(enHalIrqType, u64Time);
    if (enDrvIsrRet & E_DRV_SCL_IRQ_SCDONE)
    {
        eMhalIrqStat |= E_MHAL_SCL_IRQ_FRAMEDONE;
    }
    if (enDrvIsrRet & E_DRV_SCL_IRQ_VSYNC)
    {
        eMhalIrqStat |= E_MHAL_SCL_IRQ_VSYNC;
    }
    if (enDrvIsrRet & E_DRV_SCL_IRQ_AFF)
    {
        eMhalIrqStat |= E_MHAL_SCL_IRQ_FRAMEDROP;
    }
    if (enDrvIsrRet & E_DRV_SCL_IRQ_VENCFRMST)
    {
        eMhalIrqStat |= E_MHAL_SCL_IRQ_VENCFRMST;
    }
    if (enDrvIsrRet & E_DRV_SCL_IRQ_MATCHLINE_0)
    {
        eMhalIrqStat |= E_MHAL_SCL_IRQ_MATCHLINE_0;
    }
    if (enDrvIsrRet & E_DRV_SCL_IRQ_MATCHLINE_1)
    {
        eMhalIrqStat |= E_MHAL_SCL_IRQ_MATCHLINE_1;
    }
    if (enDrvIsrRet & E_DRV_SCL_IRQ_MATCHLINE_2)
    {
        eMhalIrqStat |= E_MHAL_SCL_IRQ_MATCHLINE_2;
    }
    return eMhalIrqStat;
}

unsigned char DrvSclIfGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer)
{
    unsigned int u32HalPortId;
    unsigned int u32MhalPortId;
    HalSclIrqEnableType_e enType;

    for (u32HalPortId = 0; u32HalPortId < E_HAL_DMA_PORT_MAX; u32HalPortId++)
    {
        u32MhalPortId = _DrvSclIfGetMhalPortId(u32HalPortId);
        DrvSclIrqGetActiveBuf(u32HalPortId, pstBuffer->stCfg[u32MhalPortId].stBufferInfo.u64PhyAddr);
        enType = DrvSclIrqGetIsrType(u32HalPortId);
        if (enType != E_HAL_SCL_IRQ_TYPE)
        {
            pstBuffer->stCfg[u32MhalPortId].bEn = DrvSclIrqGetPortActive(enType, u32HalPortId);
        }
        else
        {
            pstBuffer->stCfg[u32MhalPortId].bEn = FALSE;
        }
    }
    return TRUE;
}
