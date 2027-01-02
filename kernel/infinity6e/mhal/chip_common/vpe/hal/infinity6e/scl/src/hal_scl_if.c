#include "../../../common/inc/hal_scl_common_all.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"
#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_scl.h"
#include "../inc/hal_utility.h"
#include "../inc/hal_scl_irq.h"

unsigned char HalSclQuery(void *pCtx, void *pCfg);

#define HAL_SCL_IF_KERN_DEBUG   "\001" "7"

#define HAL_SCL_IF_KERN_WARNING "\001" "4"

#define SCL_DBG(dbglv, _fmt, _args...)                                  \
    do                                                                  \
    {                                                                   \
        if (dbglv)                                                      \
        {                                                               \
            if (gbDbgMessageLv[6])                                      \
                CamOsPrintf(HAL_SCL_IF_KERN_WARNING _fmt, ##_args);     \
            else                                                        \
                CamOsPrintf(HAL_SCL_IF_KERN_DEBUG _fmt, ##_args);       \
        }                                                               \
    } while (0)

#define SCL_ERR(_fmt, _args...) CamOsPrintf(HAL_SCL_IF_KERN_WARNING "\x1b[1;31m" _fmt "\x1b[m", ##_args)

#define HAL_SCL_IF_DBG_LV (gbDbgMessageLv[8])

#define PARSING_SCL_IF_COMPRESS(x)          \
    ((x) == E_HAL_COMPRESS_MODE_NONE    ? "NONE"  \
     : (x) == E_HAL_COMPRESS_MODE_SEG   ? "SEG"   \
     : (x) == E_HAL_COMPRESS_MODE_LINE  ? "LINE"  \
     : (x) == E_HAL_COMPRESS_MODE_FRAME ? "FRAME" \
     : (x) == E_HAL_COMPRESS_MODE_BUTT  ? "BUTT"  \
                                        : "UNKNOWN")

#define PARSING_SCL_IF_COLOR(x)                         \
    ((x) == E_HAL_SCLDMA_COLOR_YUYV422     ? "DMA YUYV422"   \
     : (x) == E_HAL_SCLDMA_COLOR_YVYU422   ? "DMA YVYU422"   \
     : (x) == E_HAL_SCLDMA_COLOR_NV12      ? "DMA NV12"      \
     : (x) == E_HAL_SCLDMA_COLOR_NV21      ? "DMA NV21"      \
     : (x) == E_HAL_SCLDMA_COLOR_YCSep422  ? "DMA YCSep422"  \
     : (x) == E_HAL_SCLDMA_COLOR_YUVSep422 ? "DMA YUVSep422" \
     : (x) == E_HAL_SCLDMA_COLOR_YUVSep420 ? "DMA YUVSep420" \
     : (x) == E_HAL_SCLDMA_COLOR_ARGB      ? "DMA ARGB"      \
     : (x) == E_HAL_SCLDMA_COLOR_ABGR      ? "DMA ABGR"      \
     : (x) == E_HAL_SCLDMA_COLOR_RGBA      ? "DMA RGBA"      \
     : (x) == E_HAL_SCLDMA_COLOR_BGRA      ? "DMA BGRA"      \
                                           : "UNKNOWN")
#define PARSING_SCL_IF_IPMUX(x)               \
    ((x) == E_HAL_SCL_IP_MUX_ISP        ? "ISP"      \
     : (x) == E_HAL_SCL_IP_MUX_HVSP     ? "HVSP"     \
     : (x) == E_HAL_SCL_IP_MUX_PAT_TGEN ? "PAT_TGEN" \
     : (x) == E_HAL_SCL_IP_MUX_RDMA     ? "RDMA"     \
                                        : "UNKNOWN")
#define PARSING_SCL_IF_SRCSEL(x)                                     \
    ((x) == E_HAL_SCL_SC01_SRC_ISP_SC0_SC1        ? "ISP_SC0_SC1"      \
     : (x) == E_HAL_SCL_SC01_SRC_RDMA_SC0_SC1     ? "RDMA_SC0_SC1"     \
     : (x) == E_HAL_SCL_SC01_SRC_ISP_SC0_RDMA_SC1 ? "ISP_SC0_RDMA_SC1" \
     : (x) == E_HAL_SCL_SC01_SRC_RDMA_SC0_ISP_SC1 ? "RDMA_SC0_ISP_SC1" \
                                                  : "UNKNOWN")
#define PARSING_SCL_IF_INPUTMODE(x)                               \
    ((x) == E_HAL_SCL_INPUT_MODE_REAL_TIME ? "INPUT_MODE_REAL_TIME" \
     : (x) == E_HAL_SCL_INPUT_MODE_RDMA    ? "INPUT_MODE_RDMA "     \
                                           : "UNKNOWN")

#define PARSING_SCL_IF_ROT(x)              \
    ((x) == E_HAL_SCL_ROTATION_Off   ? "OFF" \
     : (x) == E_HAL_SCL_ROTATION_90  ? "90"  \
     : (x) == E_HAL_SCL_ROTATION_180 ? "180" \
     : (x) == E_HAL_SCL_ROTATION_270 ? "270" \
                                     : "UNKNOWN")

#define PARSING_SCL_IF_WDMA(x)                             \
    ((x) == E_HAL_VPE_WDMA_TYPE_NORMAL               ? "NORMAL" \
     : (x) == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL     ? "DUAL"   \
     : (x) == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING     ? "RING"   \
     : (x) == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI      ? "IMI"    \
     : (x) == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI      ? "EMI"    \
     : (x) == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI ? "REMI"   \
     : (x) == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY        ? "LOW"    \
                                                     : "UNKNOWN")

#define PARSING_SCL_IF_QF(x)                          \
    ((x) == E_HAL_QUERY_SCL_ROTATION       ? "ROTATION"    \
     : (x) == E_HAL_QUERY_SCL_MIRRORFLIP   ? "MIRRORFLIP"  \
     : (x) == E_HAL_QUERY_SCL_DMACONFIG    ? "DMACONFIG"   \
     : (x) == E_HAL_QUERY_SCL_SIZECONFIG   ? "SIZECONFIG"  \
     : (x) == E_HAL_QUERY_SCL_INPUTCONFIG  ? "INPUTCONFIG" \
     : (x) == E_HAL_QUERY_SCL_PROCESS      ? "PROCESS"     \
     : (x) == E_HAL_QUERY_SCL_FLIPREG      ? "FLIPREG"     \
     : (x) == E_HAL_QUERY_SCL_QP_HISTOGRAM ? "QP_HIST"     \
     : (x) == E_HAL_QUERY_SCL_RESET        ? "RESET"       \
                                           : "UNKNOWN")

#define PARSING_SCL_IF_QRET(x)                     \
    ((x) == E_HAL_QUERY_SCL_CFGERR       ? "CFGERR"     \
     : (x) == E_HAL_QUERY_SCL_SIZEERR    ? "SIZEERR"    \
     : (x) == E_HAL_QUERY_SCL_NOTSUPPORT ? "NOTSUPPORT" \
                                         : "UNKNOWN")

#define HAL_SCL_IF_IS_PACK(fmt) ((fmt) == E_HAL_SCLDMA_COLOR_YUYV422 || (fmt) == E_HAL_SCLDMA_COLOR_YVYU422)
#define HAL_SCL_IF_IS_ARGB(fmt)                                                          \
    ((fmt) == E_HAL_SCLDMA_COLOR_ARGB || (fmt) == E_HAL_SCLDMA_COLOR_ABGR                  \
     || (fmt) == E_HAL_SCLDMA_COLOR_RGBA || (fmt) == E_HAL_SCLDMA_COLOR_BGRA)
#define HAL_SCL_IF_IS_YUVSEP(fmt) ((fmt) == E_HAL_SCLDMA_COLOR_YUVSep422 || (fmt) == E_HAL_SCLDMA_COLOR_YUVSep420)
#define HAL_SCL_IF_WAIT_IDLE_CNT  50

unsigned char gbDbgMessageLv[9];
static unsigned char gbSclHwInit;
MhalSclHandleConfig_t *m_pstJpeHkSclMhalCtx;
void (*gpfForSet[2][9])(void *, void *);
void (*gpfForPatch[2][9])(void *, void *);
HalSclQueryRet_e (*gpfForGetInfo[9])(void *, void *);
short unsigned int gu16PfCfgSize[9];

static void __HalSclGetPortSrcSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
{
    if (pstSize->enInBind == E_HAL_DMA_PORT_MAX)
    {
        DrvSclOsMemcpy(&pstSize->stSrcSizeCfg, &pstMhalCtx->stCtx.stInputCfg, sizeof(HalSclWindowConfig_t));
    }
    else
    {
        DrvSclOsMemcpy(&pstSize->stSrcSizeCfg, &pstMhalCtx->stCtx.stPortSizeCfg[pstSize->enInBind],
                       sizeof(HalSclWindowConfig_t));
    }
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF", __FUNCTION__, 0x3B,
            pstSize->pstInQ->enPortId, pstSize->stSrcSizeCfg.u16X, pstSize->stSrcSizeCfg.u16Y,
            pstSize->stSrcSizeCfg.u16Width, pstSize->stSrcSizeCfg.u16Height);
}

static void __HalSclGetPortPreCropSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
{
    DrvSclOsMemcpy(&pstSize->stPreCropCfg, &pstMhalCtx->stCtx.stPreCropCfg[pstSize->pstInQ->enPortId],
                   sizeof(HalVpeSclCropConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] En [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF",
            __FUNCTION__, 0x48, pstSize->pstInQ->enPortId, pstSize->stPreCropCfg.bCropEn,
            pstSize->stPreCropCfg.stCropWin.u16X, pstSize->stPreCropCfg.stCropWin.u16Y,
            pstSize->stPreCropCfg.stCropWin.u16Width, pstSize->stPreCropCfg.stCropWin.u16Height);
}

static void __HalSclGetPortHVSPOutSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
{
    DrvSclOsMemcpy(&pstSize->stHvspOutputSizeCfg, &pstMhalCtx->stCtx.stPortSizeCfg[pstSize->pstInQ->enPortId],
                   sizeof(HalSclWindowConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF", __FUNCTION__, 0x56,
            pstSize->pstInQ->enPortId, pstSize->stHvspOutputSizeCfg.u16X, pstSize->stHvspOutputSizeCfg.u16Y,
            pstSize->stHvspOutputSizeCfg.u16Width, pstSize->stHvspOutputSizeCfg.u16Height);
}

static void __HalSclGetPortPostCropSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstSize->stPostCropCfg.bCropEn              = 0;
    pstSize->stPostCropCfg.stCropWin.u16X       = 0;
    pstSize->stPostCropCfg.stCropWin.u16Y       = 0;
    pstSize->stPostCropCfg.stCropWin.u16Width   = pstMhalCtx->stCtx.stPortSizeCfg[pstSize->pstInQ->enPortId].u16Width;
    pstSize->stPostCropCfg.stCropWin.u16Height  = pstMhalCtx->stCtx.stPortSizeCfg[pstSize->pstInQ->enPortId].u16Height;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] En [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF",
            __FUNCTION__, 0x67, pstSize->pstInQ->enPortId, pstSize->stPostCropCfg.bCropEn,
            pstSize->stPostCropCfg.stCropWin.u16X, pstSize->stPostCropCfg.stCropWin.u16Y,
            pstSize->stPostCropCfg.stCropWin.u16Width, pstSize->stPostCropCfg.stCropWin.u16Height);
}

static void __HalSclSetPortSrcSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclOsMemcpy(&pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stSrcSizeCfg, &pstSize->stSrcSizeCfg,
                   sizeof(HalSclWindowConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF", __FUNCTION__, 0x75,
            pstSize->pstInQ->enPortId, pstSize->stSrcSizeCfg.u16X, pstSize->stSrcSizeCfg.u16Y,
            pstSize->stSrcSizeCfg.u16Width, pstSize->stSrcSizeCfg.u16Height);
}

static void __HalSclSetPortPreCropSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclOsMemcpy(&pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stPreCropCfg, &pstSize->stPreCropCfg,
                   sizeof(HalVpeSclCropConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] En [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF",
            __FUNCTION__, 0x82, pstSize->pstInQ->enPortId, pstSize->stPreCropCfg.bCropEn,
            pstSize->stPreCropCfg.stCropWin.u16X, pstSize->stPreCropCfg.stCropWin.u16Y,
            pstSize->stPreCropCfg.stCropWin.u16Width, pstSize->stPreCropCfg.stCropWin.u16Height);
}

static void __HalSclSetPortHVSPOutSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclOsMemcpy(&pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stHvspOutputSizeCfg,
                   &pstSize->stHvspOutputSizeCfg, sizeof(HalSclWindowConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF", __FUNCTION__, 0x90,
            pstSize->pstInQ->enPortId, pstSize->stHvspOutputSizeCfg.u16X, pstSize->stHvspOutputSizeCfg.u16Y,
            pstSize->stHvspOutputSizeCfg.u16Width, pstSize->stHvspOutputSizeCfg.u16Height);
}

static void __HalSclSetPortPostCropSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclOsMemcpy(&pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stPostCropCfg, &pstSize->stPostCropCfg,
                   sizeof(HalVpeSclCropConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] En [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF",
            __FUNCTION__, 0x9D, pstSize->pstInQ->enPortId, pstSize->stPostCropCfg.bCropEn,
            pstSize->stPostCropCfg.stCropWin.u16X, pstSize->stPostCropCfg.stCropWin.u16Y,
            pstSize->stPostCropCfg.stCropWin.u16Width, pstSize->stPostCropCfg.stCropWin.u16Height);
}

static void __HalSclCalPortSizeRatioInfo(long long unsigned int u64HvspIn, long long unsigned int u64HvspOut, long unsigned int *pu32Ratio)
{
    long long unsigned int u64Temp;

    long long unsigned int u64Temp2 = 0;
    if (u64HvspIn != u64HvspOut)
    {
        if (u64HvspOut > 1 && u64HvspIn > 1)
        {
            u64Temp    = u64HvspIn << 20;
            *pu32Ratio = CamOsMathDivU64(u64Temp, u64HvspOut, &u64Temp2);
        }
        else
        {
            SCL_ERR("[%s] [%s @ %d] Size Error In [%llu] Out [%llu]\n", "HAL_SCL_IF", __FUNCTION__, 0xB5, u64HvspIn, u64HvspOut);
            *pu32Ratio = 0;
        }
    }
    else
        *pu32Ratio = 0;
}

static void __HalSclGetInputInfoByMhalHandler(HalSetInputConfig_t *pstInput, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstInput->enCompress             = pstMhalCtx->stCtx.enInputCompress;
    pstInput->enPortFormat           = pstMhalCtx->stCtx.enInputFormat;
    pstInput->CmdqHandler            = pstMhalCtx->CmdqHandler;
    pstInput->stSrcSizeCfg.u16Height = pstMhalCtx->stCtx.stInputCfg.u16Height;
    pstInput->stSrcSizeCfg.u16Width  = pstMhalCtx->stCtx.stInputCfg.u16Width;
    if (pstInput->enPortFormat == E_HAL_SCLDMA_COLOR_ARGB)
    {
        pstInput->enPortIPMux = E_HAL_SCL_IP_MUX_PAT_TGEN;
    }
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Compress [%s] Fmt [%s] WH (%d, %d) IpMux [%s]\n", "HAL_SCL_IF",
            __FUNCTION__, 0xDC, PARSING_SCL_IF_COMPRESS(pstInput->enCompress),
            PARSING_SCL_IF_COLOR(pstInput->enPortFormat), pstInput->stSrcSizeCfg.u16Width,
            pstInput->stSrcSizeCfg.u16Height, PARSING_SCL_IF_IPMUX(pstInput->enPortIPMux));
}

static void __HalSclGetPortImageInfoByMhalHandler(HalSetImageConfig_t *pstRot, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstRot->bFlip       = pstMhalCtx->stCtx.bFlip[pstRot->pstInQ->enPortId];
    pstRot->bMirror     = pstMhalCtx->stCtx.bMirror[pstRot->pstInQ->enPortId];
    pstRot->enRot       = pstMhalCtx->stCtx.enRot[pstRot->pstInQ->enPortId];
    pstRot->CmdqHandler = pstMhalCtx->CmdqHandler;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] Flip [%d] Mirror [%d] Rot [%s]\n", "HAL_SCL_IF",
            __FUNCTION__, 0x113, pstRot->pstInQ->enPortId, pstRot->bFlip, pstRot->bMirror,
            PARSING_SCL_IF_ROT(pstRot->enRot));
}

static void __HalSclSetPortImageConfigToHwHandler(HalSetImageConfig_t *pstRot, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclHwPortConfig_t *pstHwPortCfg = &pstHalHwCtx->stPortCfg[pstRot->pstInQ->enPortId];

    pstHwPortCfg->enRot   = pstRot->enRot;
    pstHwPortCfg->bFlip   = pstRot->bFlip;
    pstHwPortCfg->bMirror = pstRot->bMirror;
}

static void __HalSclGetPortDmaInfoByMhalHandler(HalSetDmaConfig_t *pstDma, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstDma->enCompress   = pstMhalCtx->stCtx.enCompress[pstDma->pstInQ->enPortId];
    pstDma->enPortFormat = pstMhalCtx->stCtx.enPortFormat[pstDma->pstInQ->enPortId];
    pstDma->enWdmaType   = pstMhalCtx->stCtx.enWdmaType[pstDma->pstInQ->enPortId];
    pstDma->u16MatchLine = pstMhalCtx->stCtx.u16MatchLine[pstDma->pstInQ->enPortId];
    pstDma->CmdqHandler  = pstMhalCtx->CmdqHandler;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
            "[%s][%s @ %d] Port [%d] En [%d] Compress [%s] Fmt [%s] WdmaType [%s] MatchV [%d]\n", "HAL_SCL_IF",
            __FUNCTION__, 0x130, pstDma->pstInQ->enPortId, pstDma->bDmaEn, PARSING_SCL_IF_COMPRESS(pstDma->enCompress),
            PARSING_SCL_IF_COLOR(pstDma->enPortFormat), PARSING_SCL_IF_WDMA(pstDma->enWdmaType),
            pstDma->u16MatchLine);
}

static void __HalSclSetPortDmaConfigToHwHandler(HalSetDmaConfig_t *pstDma, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclHwPortConfig_t *pstHwPortCfg = &pstHalHwCtx->stPortCfg[pstDma->pstInQ->enPortId];

    pstHwPortCfg->enCompress   = pstDma->enCompress;
    pstHwPortCfg->enPortFormat = pstDma->enPortFormat;
    pstHwPortCfg->enWdmaType   = pstDma->enWdmaType;
}

static void __HalSclGetPortHandShakeInfoByMhalHandler(HalSetProcessConfig_t *pstPro, MhalSclHandleConfig_t *pstMhalCtx)
{
    unsigned int    u32Idx;
    HalVpeDmaPort_e enVencHkPort = E_HAL_DMA_PORT_MAX;
    HalVpeDmaPort_e enJpeHkPort  = E_HAL_DMA_PORT_MAX;

    for (u32Idx = 0; u32Idx < E_HAL_SCL_OUTPUT_PORT_NUM; u32Idx++)
    {
        if (pstMhalCtx->stCtx.enWdmaType[u32Idx] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL
            || pstMhalCtx->stCtx.enWdmaType[u32Idx] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
        {
            enVencHkPort = u32Idx;
        }
        else if (pstMhalCtx->stCtx.enWdmaType[u32Idx] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI
                 || pstMhalCtx->stCtx.enWdmaType[u32Idx] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
                 || pstMhalCtx->stCtx.enWdmaType[u32Idx] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
        {
            enJpeHkPort = u32Idx;
            if (!m_pstJpeHkSclMhalCtx)
            {
                m_pstJpeHkSclMhalCtx = pstMhalCtx;
            }
        }
    }
    if (enJpeHkPort != E_HAL_DMA_PORT_MAX)
    {
        DrvSclOsMemcpy(&pstPro->stDmaBufCfg.stJpeHkInfo, &pstMhalCtx->stCtx.stDmaBufCfg[enJpeHkPort].stJpeHkInfo,
                       sizeof(HalSclDmaOutputJpeHandShakeConfig_t));
        if (pstPro->pstInQ->enPortId == enJpeHkPort)
        {
            if (pstMhalCtx->stCtx.enWdmaType[enJpeHkPort] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
            {
                if (HAL_SCL_IF_IS_PACK(pstMhalCtx->stCtx.enPortFormat[enJpeHkPort])
                    || (pstMhalCtx->stCtx.enPortFormat[enJpeHkPort] > E_HAL_SCLDMA_COLOR_YUVSep420
                        && pstMhalCtx->stCtx.enPortFormat[enJpeHkPort] != E_HAL_SCLDMA_COLOR_NUM))
                {
                    pstPro->stDmaBufCfg.u64PhyAddr[0] = 0;
                    pstPro->stDmaBufCfg.u64PhyAddr[1] = 0x10;
                }
                else
                {
                    pstPro->stDmaBufCfg.u64PhyAddr[0] = 0;
                    pstPro->stDmaBufCfg.u64PhyAddr[1] = 0x14800;
                }
                SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
                        "[%s][%s @ %d] Port [%d] IMI Phy (0x%llx, 0x%llx, 0x%llx) Stride (%ld, %ld, %ld)\n",
                        "HAL_SCL_IF", __FUNCTION__, 0x17A, pstPro->pstInQ->enPortId, pstPro->stDmaBufCfg.u64PhyAddr[0],
                        pstPro->stDmaBufCfg.u64PhyAddr[1], pstPro->stDmaBufCfg.u64PhyAddr[2],
                        pstPro->stDmaBufCfg.u32Stride[0], pstPro->stDmaBufCfg.u32Stride[1],
                        pstPro->stDmaBufCfg.u32Stride[2]);
            }
            else if (pstMhalCtx->stCtx.enWdmaType[enJpeHkPort] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
            {
                for (u32Idx = 0; u32Idx < 3; u32Idx++)
                {
                    pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[u32Idx] -=
                        pstMhalCtx->stCtx.stDmaBufCfg[enJpeHkPort].u64PhyAddr[u32Idx];
                    pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[u32Idx] -=
                        (pstPro->stDmaBufCfg.u32Stride[0] - pstPro->stOutputSizeCfg.u16Width);
                    pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[u32Idx] -=
                        pstMhalCtx->stCtx.stDmaBufCfg[enJpeHkPort].u64PhyAddr[u32Idx];
                    if (HAL_SCL_IF_IS_PACK(pstMhalCtx->stCtx.enPortFormat[enJpeHkPort]) && u32Idx == 1)
                    {
                        pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[1] =
                            pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[0];
                        pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[1] =
                            pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[0];
                    }
                }
            }
        }
    }
    else
    {
        DrvSclOsMemset(&pstPro->stDmaBufCfg.stJpeHkInfo, 0, sizeof(HalSclDmaOutputJpeHandShakeConfig_t));
        pstPro->stDmaBufCfg.stJpeHkInfo.enPortId = pstPro->pstInQ->enPortId;
        SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] No Jpe HandShake\n", "HAL_SCL_IF", __FUNCTION__, 0x1A0);
    }
    if (enVencHkPort != E_HAL_DMA_PORT_MAX)
    {
        DrvSclOsMemcpy(&pstPro->stDmaBufCfg.stVencHkInfo, &pstMhalCtx->stCtx.stDmaBufCfg[enVencHkPort].stVencHkInfo,
                       sizeof(HalSclDmaOutputVencHandShakeCofig_t));
        if (pstPro->pstInQ->enPortId == enVencHkPort)
        {
            for (u32Idx = 0; u32Idx < 3; u32Idx++)
            {
                pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[u32Idx] -=
                    pstMhalCtx->stCtx.stDmaBufCfg[enVencHkPort].u64PhyAddr[u32Idx];
                pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[u32Idx] -=
                    (pstPro->stDmaBufCfg.u32Stride[0] - pstPro->stOutputSizeCfg.u16Width);
                pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[u32Idx] -=
                    pstMhalCtx->stCtx.stDmaBufCfg[enVencHkPort].u64PhyAddr[u32Idx];
                if (HAL_SCL_IF_IS_PACK(pstMhalCtx->stCtx.enPortFormat[enVencHkPort]) && u32Idx == 1)
                {
                    pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[1] =
                        pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[0];
                    pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[1] = pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[0];
                }
            }
        }
        if (enVencHkPort == enJpeHkPort)
        {
            SCL_ERR("[%s] [%s @ %d] Venc / Jpe HK at same port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 0x1C7, enVencHkPort);
        }
        else if (enJpeHkPort == E_HAL_DMA_PORT_MAX && pstPro->pstInQ->enPortId == enVencHkPort)
        {
            pstPro->stDmaBufCfg.stJpeHkInfo.u16FrameIdx = pstPro->stDmaBufCfg.stVencHkInfo.u16FrameIdx;
        }
    }
    else
    {
        DrvSclOsMemset(&pstPro->stDmaBufCfg.stVencHkInfo, 0, sizeof(HalSclDmaOutputVencHandShakeCofig_t));
        pstPro->stDmaBufCfg.stVencHkInfo.enPortId = pstPro->pstInQ->enPortId;
        SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] No Venc HandShake\n", "HAL_SCL_IF", __FUNCTION__, 0x1C2);
        if (enJpeHkPort != E_HAL_DMA_PORT_MAX && pstPro->pstInQ->enPortId == enJpeHkPort)
        {
            pstPro->stDmaBufCfg.stVencHkInfo.u16FrameIdx = pstPro->stDmaBufCfg.stJpeHkInfo.u16FrameIdx;
        }
    }
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
            "[%s][%s @ %d] InPort [%d] JPE_Port [%d] bJpeHk [%d] bEmi [%d] bRing [%d] FrameIdx [%d] StarteLine [%d] BufHeight[%d] StartAddr (0x%llx, 0x%llx, 0x%llx) EndAddr (0x%llx, 0x%llx, 0x%llx)\n",
            "HAL_SCL_IF", __FUNCTION__, 0x1D7, pstPro->pstInQ->enPortId, pstPro->stDmaBufCfg.stJpeHkInfo.enPortId,
            pstPro->stDmaBufCfg.stJpeHkInfo.bJpeHkEn, pstPro->stDmaBufCfg.stJpeHkInfo.bEmi,
            pstPro->stDmaBufCfg.stJpeHkInfo.bRingEn, pstPro->stDmaBufCfg.stJpeHkInfo.u16FrameIdx,
            pstPro->stDmaBufCfg.stJpeHkInfo.u16RingBufStartLine, pstPro->stDmaBufCfg.stJpeHkInfo.u16RingBufHeight,
            pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[0],
            pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[1],
            pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[2], pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[0],
            pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[1], pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[2]);
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
            "[%s][%s @ %d] InPort [%d] VEN_Port [%d] bRing [%d] bDual [%d] FrameIdx [%d] StarteLine [%d] BufHeight[%d] StartAddr (0x%llx, 0x%llx, 0x%llx) EndAddr (0x%llx, 0x%llx, 0x%llx)\n",
            "HAL_SCL_IF", __FUNCTION__, 0x1EA, pstPro->pstInQ->enPortId, pstPro->stDmaBufCfg.stVencHkInfo.enPortId,
            pstPro->stDmaBufCfg.stVencHkInfo.bHkRing, pstPro->stDmaBufCfg.stVencHkInfo.bHkDual,
            pstPro->stDmaBufCfg.stVencHkInfo.u16FrameIdx, pstPro->stDmaBufCfg.stVencHkInfo.u16RingBufStartLine,
            pstPro->stDmaBufCfg.stVencHkInfo.u16RingBufHeight, pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[0],
            pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[1],
            pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[2], pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[0],
            pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[1], pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[2]);
}

static void __HalSclGetPortProcessInfoByMhalHandler(HalSetProcessConfig_t *pstPro, MhalSclHandleConfig_t *pstMhalCtx)
{
    unsigned int u32Idx;

    pstPro->bFlip                    = pstMhalCtx->stCtx.bFlip[pstPro->pstInQ->enPortId];
    pstPro->bMirror                  = pstMhalCtx->stCtx.bMirror[pstPro->pstInQ->enPortId];
    pstPro->bSet                     = pstMhalCtx->stCtx.bEn[pstPro->pstInQ->enPortId];
    pstPro->enWdmaType               = pstMhalCtx->stCtx.enWdmaType[pstPro->pstInQ->enPortId];
    pstPro->CmdqHandler              = pstMhalCtx->CmdqHandler;
    pstPro->enPortFormat             = pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId];
    pstPro->stOutputSizeCfg.u16Width = pstMhalCtx->stCtx.stPortSizeCfg[pstPro->pstInQ->enPortId].u16Width;
    pstPro->stOutputSizeCfg.u16Height = pstMhalCtx->stCtx.stPortSizeCfg[pstPro->pstInQ->enPortId].u16Height;
    DrvSclOsMemcpy(pstPro->stDmaBufCfg.u64PhyAddr, pstMhalCtx->stCtx.stDmaBufCfg[pstPro->pstInQ->enPortId].u64PhyAddr,
                   sizeof(pstPro->stDmaBufCfg.u64PhyAddr));
    DrvSclOsMemcpy(pstPro->stDmaBufCfg.u32Stride, pstMhalCtx->stCtx.stDmaBufCfg[pstPro->pstInQ->enPortId].u32Stride,
                   sizeof(pstPro->stDmaBufCfg.u32Stride));
    if (pstPro->bFlip == 1)
    {
        if (HAL_SCL_IF_IS_YUVSEP(pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId]))
        {
            pstPro->stDmaBufCfg.u64PhyAddr[0] +=
                (pstPro->stOutputSizeCfg.u16Height - 1) * pstPro->stDmaBufCfg.u32Stride[0];
            pstPro->stDmaBufCfg.u64PhyAddr[1] +=
                ((pstPro->stOutputSizeCfg.u16Height >> 1) - 1) * pstPro->stDmaBufCfg.u32Stride[1];
            pstPro->stDmaBufCfg.u64PhyAddr[2] +=
                ((pstPro->stOutputSizeCfg.u16Height >> 1) - 1) * pstPro->stDmaBufCfg.u32Stride[2];
        }
        else if (pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId] == E_HAL_SCLDMA_COLOR_NV12
                 || pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId] == E_HAL_SCLDMA_COLOR_NV21)
        {
            pstPro->stDmaBufCfg.u64PhyAddr[0] +=
                (pstPro->stOutputSizeCfg.u16Height - 1) * pstPro->stDmaBufCfg.u32Stride[0];
            pstPro->stDmaBufCfg.u64PhyAddr[1] +=
                ((pstPro->stOutputSizeCfg.u16Height >> 1) - 1) * pstPro->stDmaBufCfg.u32Stride[1];
        }
        else if (pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId] == E_HAL_SCLDMA_COLOR_YCSep422)
        {
            pstPro->stDmaBufCfg.u64PhyAddr[0] +=
                (pstPro->stOutputSizeCfg.u16Height - 1) * pstPro->stDmaBufCfg.u32Stride[0];
            pstPro->stDmaBufCfg.u64PhyAddr[1] +=
                (pstPro->stOutputSizeCfg.u16Height - 1) * pstPro->stDmaBufCfg.u32Stride[1];
        }
        else
        {
            pstPro->stDmaBufCfg.u64PhyAddr[0] +=
                (pstPro->stOutputSizeCfg.u16Height - 1) * pstPro->stDmaBufCfg.u32Stride[0];
        }
    }
    if (pstPro->bMirror == 1)
    {
        for (u32Idx = 0; u32Idx < 3; u32Idx++)
        {
            unsigned int u32BaseShift;
            unsigned int u32Width;

            if (pstPro->stDmaBufCfg.u32Stride[u32Idx])
            {
                u32BaseShift = pstPro->stDmaBufCfg.u32Stride[u32Idx] - 1;
                u32Width     = pstMhalCtx->stCtx.stPortSizeCfg[pstPro->pstInQ->enPortId].u16Width;
                if (HAL_SCL_IF_IS_YUVSEP(pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId]) && u32Idx)
                {
                    u32Width = u32Width >> 1;
                }
                if (!HAL_SCL_IF_IS_PACK(pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId])
                    && !HAL_SCL_IF_IS_ARGB(pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId])
                    && !((pstPro->stDmaBufCfg.u32Stride[u32Idx] - u32Width) & 0xF))
                {
                    u32BaseShift = u32Width - 1;
                }
                pstPro->stDmaBufCfg.u64PhyAddr[u32Idx] += u32BaseShift;
            }
        }
    }
    for (u32Idx = 0; u32Idx < 3; u32Idx++)
    {
        if (HAL_SCL_IF_IS_PACK(pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId]))
        {
            pstPro->stDmaBufCfg.u32Stride[u32Idx] = pstPro->stDmaBufCfg.u32Stride[u32Idx] >> 1;
            if (u32Idx == 1)
            {
                pstPro->stDmaBufCfg.u64PhyAddr[1] = pstPro->stDmaBufCfg.u64PhyAddr[0] + 16;
            }
        }
        else if (pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId] > E_HAL_SCLDMA_COLOR_YUVSep420
                 && pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId] != E_HAL_SCLDMA_COLOR_NUM)
        {
            pstPro->stDmaBufCfg.u32Stride[u32Idx] = pstPro->stDmaBufCfg.u32Stride[u32Idx] >> 2;
            if (u32Idx == 1)
            {
                pstPro->stDmaBufCfg.u64PhyAddr[1] = pstPro->stDmaBufCfg.u64PhyAddr[0] + 16;
            }
        }
    }
    pstPro->bLineOffset =
        (pstMhalCtx->stCtx.stPortSizeCfg[pstPro->pstInQ->enPortId].u16Width != pstPro->stDmaBufCfg.u32Stride[0]) ? 1 : 0;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
            "[%s][%s @ %d] Port [%d] bLineOfst [%d] Flip [%d] Mir [%d] bSet [%d] WH (%d, %d) Wdma [%s] Phy (0x%llx, 0x%llx, 0x%llx) Stride (%ld, %ld, %ld)\n",
            "HAL_SCL_IF", __FUNCTION__, 0x27A, pstPro->pstInQ->enPortId, pstPro->bLineOffset, pstPro->bFlip,
            pstPro->bMirror, pstPro->bSet, pstPro->stOutputSizeCfg.u16Width, pstPro->stOutputSizeCfg.u16Height,
            PARSING_SCL_IF_WDMA(pstPro->enWdmaType), pstPro->stDmaBufCfg.u64PhyAddr[0],
            pstPro->stDmaBufCfg.u64PhyAddr[1], pstPro->stDmaBufCfg.u64PhyAddr[2], pstPro->stDmaBufCfg.u32Stride[0],
            pstPro->stDmaBufCfg.u32Stride[1], pstPro->stDmaBufCfg.u32Stride[2]);
}

static void __HalSclSetPortBufferConfigToHwHandler(HalSetProcessConfig_t *pstPro, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclHwPortConfig_t *pstHwPortCfg = &pstHalHwCtx->stPortCfg[pstPro->pstInQ->enPortId];

    pstHwPortCfg->bFlip       = pstPro->bFlip;
    pstHwPortCfg->bMirror     = pstPro->bMirror;
    pstHwPortCfg->bLineOffset = pstPro->bLineOffset;
    DrvSclOsMemcpy(&pstHwPortCfg->stDmaBufCfg, &pstPro->stDmaBufCfg, sizeof(HalSclDmaOutputBufferConfig_t));
}

static void __HalSclGetResetInfoByMhalHandler(HalSetSwResetConfig_t *pstReset, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstReset->bTotalReset = pstMhalCtx->stCtx.bTotalReset;
    pstReset->enInputMode = pstMhalCtx->eInMode;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x20, "[%s][%s @ %d] InputMode [%s] bTotalReset [%d]\n", "HAL_SCL_IF", __FUNCTION__,
            0x2A0, PARSING_SCL_IF_INPUTMODE(pstReset->enInputMode), pstReset->bTotalReset);
}

static void __HalSclSetResetConfigToHwHandler(HalSetSwResetConfig_t *pstReset, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    if (!pstReset->bTotalReset)
    {
        pstHalHwCtx->stSclInts.u32ResetCount++;
    }
}

static HalSclQueryRet_e __HalSclCheckPortSrcSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (pstSize->stSrcSizeCfg.u16Height == pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stSrcSizeCfg.u16Height
        && pstSize->stSrcSizeCfg.u16Width == pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stSrcSizeCfg.u16Width)
    {
        enRet = E_HAL_QUERY_SCL_NONEED;
    }
    return enRet;
}

static HalSclQueryRet_e __HalSclCheckPortPreCropSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclQueryRet_e      enRet        = E_HAL_QUERY_SCL_OK;
    HalSclHwPortConfig_t *pstHwPortCfg = &pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId];

    if (pstSize->stPreCropCfg.stCropWin.u16Height == pstHwPortCfg->stPreCropCfg.stCropWin.u16Height
        && pstSize->stPreCropCfg.stCropWin.u16Width == pstHwPortCfg->stPreCropCfg.stCropWin.u16Width
        && pstSize->stPreCropCfg.stCropWin.u16X == pstHwPortCfg->stPreCropCfg.stCropWin.u16X
        && pstSize->stPreCropCfg.stCropWin.u16Y == pstHwPortCfg->stPreCropCfg.stCropWin.u16Y
        && pstSize->stPreCropCfg.bCropEn == pstHwPortCfg->stPreCropCfg.bCropEn)
    {
        enRet = E_HAL_QUERY_SCL_NONEED;
    }
    return enRet;
}

static HalSclQueryRet_e __HalSclCheckPortHVSPOutSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (pstSize->stHvspOutputSizeCfg.u16Height
            == pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stHvspOutputSizeCfg.u16Height
        && pstSize->stHvspOutputSizeCfg.u16Width
               == pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stHvspOutputSizeCfg.u16Width)
    {
        enRet = E_HAL_QUERY_SCL_NONEED;
    }
    return enRet;
}

static HalSclQueryRet_e __HalSclCheckInputRation(HalSetInputConfig_t *pstInput)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstInput->bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else if (pstInput->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN && pstInput->enPortFormat != E_HAL_SCLDMA_COLOR_ARGB
             && !gbPtgen)
    {
        enRet = E_HAL_QUERY_SCL_NONEED;
    }
    return enRet;
}

static HalSclQueryRet_e __HalSclCheckSizeRation(HalSetSizeConfig_t *pstSize)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstSize->bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else if ((pstSize->stPostCropCfg.stCropWin.u16Width % 8) || pstSize->stPostCropCfg.stCropWin.u16Width > 0xF00)
    {
        SCL_ERR("[%s] [%s @ %d] Port [%d] PostCropW [%d] must be [%d] align or small than [%d]\n", "HAL_SCL_IF",
                __FUNCTION__, 0x30A, pstSize->pstInQ->enPortId, pstSize->stPostCropCfg.stCropWin.u16Width, 8, 0xF00);
        enRet = E_HAL_QUERY_SCL_SIZEERR;
    }
    else if ((pstSize->stPostCropCfg.stCropWin.u16Height % 2) || pstSize->stPostCropCfg.stCropWin.u16Height > 0xF00)
    {
        SCL_ERR("[%s] [%s @ %d] Port [%d] PostCropH [%d] must be [%d] align or small than [%d]\n", "HAL_SCL_IF",
                __FUNCTION__, 0x317, pstSize->pstInQ->enPortId, pstSize->stPostCropCfg.stCropWin.u16Height, 2, 0xF00);
        enRet = E_HAL_QUERY_SCL_SIZEERR;
    }
    else if (pstSize->stPreCropCfg.bCropEn && pstSize->bCheckSizeRation
             && pstSize->pstInQ->enCfgPortId == pstSize->pstInQ->enPortId)
    {
        if (pstSize->stSrcSizeCfg.u16Width < pstSize->stPreCropCfg.stCropWin.u16Width
            || pstSize->stSrcSizeCfg.u16Height < pstSize->stPreCropCfg.stCropWin.u16Height)
        {
            SCL_ERR("[%s] [%s @ %d] Port [%d] PreCorp WH (%d, %d) is bigger than src WH (%d, %d)\n", "HAL_SCL_IF",
                    __FUNCTION__, 0x326, pstSize->pstInQ->enPortId, pstSize->stPreCropCfg.stCropWin.u16Width,
                    pstSize->stPreCropCfg.stCropWin.u16Height, pstSize->stSrcSizeCfg.u16Width,
                    pstSize->stSrcSizeCfg.u16Height);
            enRet = E_HAL_QUERY_SCL_SIZEERR;
        }
    }
    return enRet;
}

static HalSclQueryRet_e __HalSclCheckImageRation(HalSetImageConfig_t *pstRot)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstRot->bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else if (pstRot->enRot == E_HAL_SCL_ROTATION_90 || pstRot->enRot == E_HAL_SCL_ROTATION_270)
    {
        SCL_ERR("[%s] [%s @ %d] Port [%d] Rot [%s] HWSupport [%d] Not Support\n", "HAL_SCL_IF", __FUNCTION__, 0x340,
                pstRot->pstInQ->enPortId, PARSING_SCL_IF_ROT(pstRot->enRot), 0);
        enRet = E_HAL_QUERY_SCL_NOTSUPPORT;
    }
    return enRet;
}

static HalSclQueryRet_e __HalSclCheckDmaRation(HalSetDmaConfig_t *pstDma)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstDma->bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else if (pstDma->enCompress != E_HAL_COMPRESS_MODE_NONE)
    {
        SCL_ERR("[%s] [%s @ %d] Port [%d] Compress [%s] Not Support\n", "HAL_SCL_IF", __FUNCTION__, 0x358,
                pstDma->pstInQ->enPortId, PARSING_SCL_IF_COMPRESS(pstDma->enCompress));
        enRet = E_HAL_QUERY_SCL_NOTSUPPORT;
    }
    return enRet;
}

static HalSclQueryRet_e __HalSclCheckProcessRation(HalSetProcessConfig_t *pstPro)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstPro->bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        if (pstPro->bLineOffset && (pstPro->stDmaBufCfg.u32Stride[0] % 16))
        {
            SCL_ERR("[%s] [%s @ %d] Port [%d] Stride [%lu] must be [%d] align\n", "HAL_SCL_IF", __FUNCTION__, 0x379,
                    pstPro->pstInQ->enPortId, pstPro->stDmaBufCfg.u32Stride[0], 16);
            enRet = E_HAL_QUERY_SCL_SIZEERR;
        }
        if (!pstPro->bSet)
        {
            enRet = E_HAL_QUERY_SCL_NONEED;
        }
    }
    return enRet;
}

static HalSclQueryRet_e __HalSclCheckSwResetRation(HalSetSwResetConfig_t *pstReset)
{
    if (!pstReset->bTotalReset && pstReset->enInputMode != E_HAL_SCL_INPUT_MODE_REAL_TIME)
    {
        return E_HAL_QUERY_SCL_NOTSUPPORT;
    }
    return E_HAL_QUERY_SCL_OK;
}

static void _HalSclSetInputCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalSetInputConfig_t *  pstCfg      = (HalSetInputConfig_t *)pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 0x3A0,
            pstCfg->pstInQ->enPortId, DrvSclOsGetSystemTimeStamp());
    HalSclHwSetInputConfig(pstHandler, pstCfg);
    if (pstCfg->enPortFormat == E_HAL_SCLDMA_COLOR_ARGB && pstCfg->pstInQ->enPortId == E_HAL_SCL_OUTPUT_PORT0)
    {
        pstHalHwCtx->stPortCfg[pstCfg->pstInQ->enPortId].enPortIPMux = E_HAL_SCL_IP_MUX_PAT_TGEN;
    }
    else
    {
        pstHalHwCtx->stPortCfg[pstCfg->pstInQ->enPortId].enPortIPMux = pstCfg->enPortIPMux;
    }
    gbPtgen = pstHalHwCtx->stPortCfg[pstCfg->pstInQ->enPortId].enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN ? 1 : 0;
}

static void _HalSclSetSizeCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalSetSizeConfig_t *   pstCfg      = (HalSetSizeConfig_t *)pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 0x3B2,
            pstCfg->pstInQ->enPortId, DrvSclOsGetSystemTimeStamp());
    HalSclHwSetSizeConfig(pstHandler, pstCfg);
    __HalSclSetPortSrcSizeHwInfo(pstCfg, pstHalHwCtx);
    __HalSclSetPortPreCropSizeHwInfo(pstCfg, pstHalHwCtx);
    __HalSclSetPortHVSPOutSizeHwInfo(pstCfg, pstHalHwCtx);
    __HalSclSetPortPostCropSizeHwInfo(pstCfg, pstHalHwCtx);
    pstHalHwCtx->stPortCfg[pstCfg->pstInQ->enPortId].u8HvspTbl = pstCfg->u32HspRatio ? 1 : 0;
    pstHalHwCtx->stPortCfg[pstCfg->pstInQ->enPortId].u8HvspTbl |= pstCfg->u32VspRatio ? 2 : 0;
}

static void _HalSclSetRotationCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalSetImageConfig_t *  pstCfg      = (HalSetImageConfig_t *)pCfg;

    HalSclHwSetDmaMirror(pstHandler, pstCfg);
    HalSclHwSetDmaFlip(pstHandler, pstCfg);
    __HalSclSetPortImageConfigToHwHandler(pstCfg, pstHalHwCtx);
}

static void _HalSclSetMirrorFlipCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalSetImageConfig_t *  pstCfg      = (HalSetImageConfig_t *)pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] bMirror[%d] bFlip [%d] @%llu\n", "HAL_SCL_IF",
            __FUNCTION__, 0x3D0, pstCfg->pstInQ->enPortId, pstCfg->bMirror, pstCfg->bFlip,
            DrvSclOsGetSystemTimeStamp());
    HalSclHwSetDmaMirror(pstHandler, pstCfg);
    HalSclHwSetDmaFlip(pstHandler, pstCfg);
    pstHalHwCtx->stPortCfg[pstCfg->pstInQ->enPortId].bFlip   = pstCfg->bFlip;
    pstHalHwCtx->stPortCfg[pstCfg->pstInQ->enPortId].bMirror = pstCfg->bMirror;
}

static void _HalSclSetDmaCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalSetDmaConfig_t *    pstCfg      = (HalSetDmaConfig_t *)pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 0x3E6,
            pstCfg->pstInQ->enPortId, DrvSclOsGetSystemTimeStamp());
    HalSclHwSetDmaConfig(pstHandler, pstCfg);
    __HalSclSetPortDmaConfigToHwHandler(pstCfg, pstHalHwCtx);
}

static void _HalSclSetProcessCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalSetProcessConfig_t * pstCfg      = (HalSetProcessConfig_t *)pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 0x3F8,
            pstCfg->pstInQ->enPortId, DrvSclOsGetSystemTimeStamp());
    HalSclHwSetDmaBufConfig(pstHandler, pstCfg);
    __HalSclSetPortBufferConfigToHwHandler(pstCfg, pstHalHwCtx);
}

static void _HalSclFlipRegCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSetRegFilpConfig_t * pstCfg      = (HalSetRegFilpConfig_t *)pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 0x409,
            pstCfg->pstInQ->enPortId, DrvSclOsGetSystemTimeStamp());
    HalSclHwRegFlip(pstHandler, pstCfg);
}

static void _HalSclQpHistogramCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSetQpHistogramConfig_t * pstCfg      = (HalSetQpHistogramConfig_t *)pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x10, "[%s][%s @ %d] Port [%d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 0x418,
            pstCfg->pstInQ->enPortId, DrvSclOsGetSystemTimeStamp());
    HalSclHwGetQpHistogram(pstHandler, pstCfg);
}

static void _HalSclSwResetCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalSetSwResetConfig_t * pstCfg      = (HalSetSwResetConfig_t *)pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x20, "[%s][%s @ %d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 0x428,
            DrvSclOsGetSystemTimeStamp());
    HalSclHwSwReset(pstCfg);
    __HalSclSetResetConfigToHwHandler(pstCfg, pstHalHwCtx);
}

static HalSclQueryRet_e _HalSclGetInputCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet       = E_HAL_QUERY_SCL_NOTBIND;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetInputConfig_t *  pstCfg      = (HalSetInputConfig_t *)pstInQ->pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 0x43C,
            pstInQ->enPortId);
    if (pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind)
    {
        pstCfg->pstInQ = pstInQ;
        pstCfg->bBind  = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind;
        pstCfg->enInBind    = pstHalHwCtx->stPortCfg[pstInQ->enPortId].enInBind;
        pstCfg->enPortIPMux = pstHalHwCtx->stPortCfg[pstInQ->enPortId].enPortIPMux;
        __HalSclGetInputInfoByMhalHandler(pstCfg, pstMhalCtx);
        enRet = __HalSclCheckInputRation(pstCfg);
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetSizeCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet       = E_HAL_QUERY_SCL_NOTBIND;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetSizeConfig_t *   pstCfg      = (HalSetSizeConfig_t *)pstInQ->pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 0x45C,
            pstInQ->enPortId);
    if (pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind)
    {
        pstCfg->pstInQ = pstInQ;
        pstCfg->bBind  = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind;
        pstCfg->enInBind         = pstHalHwCtx->stPortCfg[pstInQ->enPortId].enInBind;
        pstCfg->enPortIPMux      = pstHalHwCtx->stPortCfg[pstInQ->enPortId].enPortIPMux;
        pstCfg->bCheckSizeRation = pstMhalCtx->stCtx.bCheckSizeRation;
        pstCfg->enPortFormat     = pstMhalCtx->stCtx.enPortFormat[pstInQ->enPortId];
        pstCfg->CmdqHandler      = pstMhalCtx->CmdqHandler;
        __HalSclGetPortSrcSizeInfo(pstCfg, pstMhalCtx);
        __HalSclGetPortPreCropSizeInfo(pstCfg, pstMhalCtx);
        __HalSclGetPortHVSPOutSizeInfo(pstCfg, pstMhalCtx);
        __HalSclGetPortPostCropSizeInfo(pstCfg, pstMhalCtx);
        __HalSclCalPortSizeRatioInfo(pstCfg->stPreCropCfg.bCropEn ? pstCfg->stPreCropCfg.stCropWin.u16Height
                                                                  : pstCfg->stSrcSizeCfg.u16Height,
                                     pstCfg->stHvspOutputSizeCfg.u16Height, &pstCfg->u32VspRatio);
        __HalSclCalPortSizeRatioInfo(pstCfg->stPreCropCfg.bCropEn ? pstCfg->stPreCropCfg.stCropWin.u16Width
                                                                  : pstCfg->stSrcSizeCfg.u16Width,
                                     pstCfg->stHvspOutputSizeCfg.u16Width, &pstCfg->u32HspRatio);
        enRet = __HalSclCheckSizeRation(pstCfg);
        if (enRet == E_HAL_QUERY_SCL_OK
            && __HalSclCheckPortSrcSizeInfo(pstCfg, pstHalHwCtx) == E_HAL_QUERY_SCL_NONEED
            && __HalSclCheckPortPreCropSizeInfo(pstCfg, pstHalHwCtx) == E_HAL_QUERY_SCL_NONEED
            && __HalSclCheckPortHVSPOutSizeInfo(pstCfg, pstHalHwCtx) == E_HAL_QUERY_SCL_NONEED)
        {
            enRet = E_HAL_QUERY_SCL_NONEED;
        }
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetImageCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet       = E_HAL_QUERY_SCL_NOTBIND;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetImageConfig_t *  pstCfg      = (HalSetImageConfig_t *)pstInQ->pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 0x480,
            pstInQ->enPortId);
    if (pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind)
    {
        pstCfg->pstInQ = pstInQ;
        pstCfg->bBind  = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind;
        __HalSclGetPortImageInfoByMhalHandler(pstCfg, pstMhalCtx);
        enRet = __HalSclCheckImageRation(pstCfg);
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetDmaCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet       = E_HAL_QUERY_SCL_NOTBIND;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetDmaConfig_t *    pstCfg      = (HalSetDmaConfig_t *)pstInQ->pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 0x49E,
            pstInQ->enPortId);
    if (pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind)
    {
        pstCfg->pstInQ = pstInQ;
        pstCfg->bBind  = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind;
        pstCfg->bDmaEn = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bDmaEn;
        __HalSclGetPortDmaInfoByMhalHandler(pstCfg, pstMhalCtx);
        enRet = __HalSclCheckDmaRation(pstCfg);
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetProcessCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet       = E_HAL_QUERY_SCL_NOTBIND;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetProcessConfig_t * pstCfg      = (HalSetProcessConfig_t *)pstInQ->pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 0x4BD,
            pstInQ->enPortId);
    if (pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind)
    {
        pstCfg->pstInQ = pstInQ;
        pstCfg->bBind  = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind;
        __HalSclGetPortProcessInfoByMhalHandler(pstCfg, pstMhalCtx);
        __HalSclGetPortHandShakeInfoByMhalHandler(pstCfg, pstMhalCtx);
        enRet = __HalSclCheckProcessRation(pstCfg);
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetFlipRegCfg(void *pCtx, void *pCfg)
{
    HalVpeDmaPort_e        enPortId;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetRegFilpConfig_t * pstCfg      = (HalSetRegFilpConfig_t *)pstInQ->pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 0x4DD,
            pstInQ->enPortId);
    pstCfg->pstInQ      = pstInQ;
    pstCfg->CmdqHandler = pstMhalCtx->CmdqHandler;
    for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_DMA_PORT_MAX; enPortId++)
    {
        if (pstHalHwCtx->stPortCfg[enPortId].bBind)
        {
            pstCfg->bTrigEn[enPortId] = pstMhalCtx->stCtx.bEn[enPortId];
        }
    }
    return E_HAL_QUERY_SCL_OK;
}

static HalSclQueryRet_e _HalSclGetQpHistogramCfg(void *pCtx, void *pCfg)
{
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetQpHistogramConfig_t * pstCfg      = (HalSetQpHistogramConfig_t *)pstInQ->pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x10, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 0x4F6,
            pstInQ->enPortId);
    pstCfg->pstInQ = pstInQ;
    return E_HAL_QUERY_SCL_OK;
}

static HalSclQueryRet_e _HalSclGetSwResetCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetSwResetConfig_t * pstCfg      = (HalSetSwResetConfig_t *)pstInQ->pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x20, "[%s][%s @ %d]\n", "HAL_SCL_IF", __FUNCTION__, 0x509);
    pstCfg->pstInQ = pstInQ;
    __HalSclGetResetInfoByMhalHandler(pstCfg, pstMhalCtx);
    return __HalSclCheckSwResetRation(pstCfg);
}

static void _HalSclInitCallbackFunc(void)
{
    HalVpeSclInstance_e enInst;

    DrvSclOsMemset(gpfForSet, 0, sizeof(gpfForSet));
    DrvSclOsMemset(gpfForPatch, 0, sizeof(gpfForPatch));
    for (enInst = 0; enInst < 2; enInst++)
    {
        gpfForSet[enInst][E_HAL_QUERY_SCL_ROTATION]     = _HalSclSetRotationCfg;
        gpfForSet[enInst][E_HAL_QUERY_SCL_MIRRORFLIP]   = _HalSclSetMirrorFlipCfg;
        gpfForSet[enInst][E_HAL_QUERY_SCL_DMACONFIG]    = _HalSclSetDmaCfg;
        gpfForSet[enInst][E_HAL_QUERY_SCL_SIZECONFIG]   = _HalSclSetSizeCfg;
        gpfForSet[enInst][E_HAL_QUERY_SCL_INPUTCONFIG]  = _HalSclSetInputCfg;
        gpfForSet[enInst][E_HAL_QUERY_SCL_PROCESS]      = _HalSclSetProcessCfg;
        gpfForSet[enInst][E_HAL_QUERY_SCL_FLIPREG]      = _HalSclFlipRegCfg;
        gpfForSet[enInst][E_HAL_QUERY_SCL_QP_HISTOGRAM] = _HalSclQpHistogramCfg;
        gpfForSet[enInst][E_HAL_QUERY_SCL_RESET]        = _HalSclSwResetCfg;
    }
    gpfForGetInfo[E_HAL_QUERY_SCL_ROTATION]     = _HalSclGetImageCfg;
    gpfForGetInfo[E_HAL_QUERY_SCL_MIRRORFLIP]   = _HalSclGetImageCfg;
    gpfForGetInfo[E_HAL_QUERY_SCL_DMACONFIG]    = _HalSclGetDmaCfg;
    gpfForGetInfo[E_HAL_QUERY_SCL_SIZECONFIG]   = _HalSclGetSizeCfg;
    gpfForGetInfo[E_HAL_QUERY_SCL_INPUTCONFIG]  = _HalSclGetInputCfg;
    gpfForGetInfo[E_HAL_QUERY_SCL_PROCESS]      = _HalSclGetProcessCfg;
    gpfForGetInfo[E_HAL_QUERY_SCL_FLIPREG]      = _HalSclGetFlipRegCfg;
    gpfForGetInfo[E_HAL_QUERY_SCL_QP_HISTOGRAM] = _HalSclGetQpHistogramCfg;
    gpfForGetInfo[E_HAL_QUERY_SCL_RESET]        = _HalSclGetSwResetCfg;
}

static void _HalSclInitCallbackFuncCfgSize(void)
{
    DrvSclOsMemset(gu16PfCfgSize, 0, sizeof(gu16PfCfgSize));
    gu16PfCfgSize[E_HAL_QUERY_SCL_ROTATION]     = sizeof(HalSetImageConfig_t);
    gu16PfCfgSize[E_HAL_QUERY_SCL_MIRRORFLIP]   = sizeof(HalSetImageConfig_t);
    gu16PfCfgSize[E_HAL_QUERY_SCL_DMACONFIG]    = sizeof(HalSetDmaConfig_t);
    gu16PfCfgSize[E_HAL_QUERY_SCL_SIZECONFIG]   = sizeof(HalSetSizeConfig_t);
    gu16PfCfgSize[E_HAL_QUERY_SCL_INPUTCONFIG]  = sizeof(HalSetInputConfig_t);
    gu16PfCfgSize[E_HAL_QUERY_SCL_PROCESS]      = sizeof(HalSetProcessConfig_t);
    gu16PfCfgSize[E_HAL_QUERY_SCL_FLIPREG]      = sizeof(HalSetRegFilpConfig_t);
    gu16PfCfgSize[E_HAL_QUERY_SCL_QP_HISTOGRAM] = sizeof(HalSetQpHistogramConfig_t);
    gu16PfCfgSize[E_HAL_QUERY_SCL_RESET]        = sizeof(HalSetSwResetConfig_t);
}

static unsigned char _HalSclQueryPortIdSupport(HalVpeDmaPort_e enPortId)
{
    unsigned char bRet = 0;

    if (enPortId < E_HAL_DMA_PORT_MAX)
    {
        bRet = 1;
    }
    return bRet;
}

static void _HalSclQueryReturnSupport(HalQueryFuncConfig_t *pstQFunc)
{
    if (pstQFunc->stInQ.u32CfgSize != gu16PfCfgSize[pstQFunc->stInQ.enQF])
    {
        pstQFunc->stOutQ.enQueryRet = E_HAL_QUERY_SCL_CFGERR;
        SCL_ERR("[%s] [%s @ %d] QFunc [%s] config size err [%ld][%d]\n", "HAL_SCL_IF", __FUNCTION__, 0x55B,
                PARSING_SCL_IF_QF(pstQFunc->stInQ.enQF), pstQFunc->stInQ.u32CfgSize,
                gu16PfCfgSize[pstQFunc->stInQ.enQF]);
    }
    else if (pstQFunc->stInQ.enQF == E_HAL_QUERY_SCL_RESET)
    {
        pstQFunc->stOutQ.enQueryRet = E_HAL_QUERY_SCL_OK;
    }
    else if (pstQFunc->stOutQ.pfForSet)
    {
        pstQFunc->stOutQ.enQueryRet = E_HAL_QUERY_SCL_OK;
    }
    else
    {
        pstQFunc->stOutQ.enQueryRet = E_HAL_QUERY_SCL_NOTSUPPORT;
        SCL_ERR("[%s] [%s @ %d] not support func\n", "HAL_SCL_IF", __FUNCTION__, 0x56E);
    }
}

static void _HalSclQueryGetCallbackFunc(HalQueryFuncConfig_t *pstQFunc, HalVpeSclInstance_e enInst)
{
    if (_HalSclQueryPortIdSupport(pstQFunc->stInQ.enPortId))
    {
        pstQFunc->stOutQ.pfForSet   = gpfForSet[enInst][pstQFunc->stInQ.enQF];
        pstQFunc->stOutQ.pfForPatch = gpfForPatch[enInst][pstQFunc->stInQ.enQF];
    }
    else
    {
        SCL_ERR("[%s] [%s @ %d] QFunc [%s] Port [%d] Not Support\n", "HAL_SCL_IF", __FUNCTION__, 0x57B,
                PARSING_SCL_IF_QF(pstQFunc->stInQ.enQF), pstQFunc->stInQ.enPortId);
    }
}

static HalSclQueryRet_e _HalSclQueryGetInfoStruct(HalQueryInputConfig_t *pInQFunc, HalSclHandlerConfig_t *pstHandler)
{
    if (gpfForGetInfo[pInQFunc->enQF])
    {
        return gpfForGetInfo[pInQFunc->enQF](pstHandler, pInQFunc);
    }
    else
    {
        CamOsPrintf("BUG: failure at %s:%d/%s()!\n", __FILE__, 0x58C, __FUNCTION__);
        CamOsPanic("BUG!");
    }
    return E_HAL_QUERY_SCL_NOTSUPPORT;
}

static unsigned char _HalSclCreateGetRation(HalSclHandlerConfig_t *pstHandler)
{
    MhalSclHandleConfig_t *pstMhalCtx = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;

    return (pstMhalCtx->eOutMode & 0x8) ? 0 : 1;
}

static HalSclSc01SrcSel_e _HalSclCreateGetSrcSel(MhalSclHandleConfig_t *pstMhalCtx)
{
    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_REAL_TIME)
    {
        if ((pstMhalCtx->eOutMode & 0x7) == 0x7)
        {
            return E_HAL_SCL_SC01_SRC_ISP_SC0_SC1;
        }
        if (pstMhalCtx->eOutMode & 0x1)
        {
            return E_HAL_SCL_SC01_SRC_ISP_SC0_RDMA_SC1;
        }
        if ((pstMhalCtx->eOutMode & 0x6) == 0x6)
        {
            return E_HAL_SCL_SC01_SRC_RDMA_SC0_ISP_SC1;
        }
    }
    else if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)
    {
        if ((pstMhalCtx->eOutMode & 0x7) == 0x7)
        {
            return E_HAL_SCL_SC01_SRC_RDMA_SC0_SC1;
        }
        if ((pstMhalCtx->eOutMode & 0x6) == 0x6)
        {
            return E_HAL_SCL_SC01_SRC_ISP_SC0_RDMA_SC1;
        }
        if (pstMhalCtx->eOutMode & 0x1)
        {
            return E_HAL_SCL_SC01_SRC_RDMA_SC0_ISP_SC1;
        }
    }
    return E_HAL_SCL_SC01_SRC_ISP_SC0_SC1;
}

static void _HalSclCreateGetBindInfo(void *pCtx)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalVpeDmaPort_e        enPortId;

    if (pstHalHwCtx && pstMhalCtx)
    {
        pstHalHwCtx->enIRQType    = (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA) ? E_HAL_SCL_IRQ_M2M : E_HAL_SCL_IRQ_RT;
        pstHalHwCtx->enSc01SrcSel = _HalSclCreateGetSrcSel(pstMhalCtx);
        HalSclIrqSetSrcSelCtxByIsrType(pstHalHwCtx->enIRQType, pstHalHwCtx->enSc01SrcSel);
        pstHalHwCtx->bHvsp1Swap = (pstMhalCtx->eOutMode & 0x4) ? ((pstMhalCtx->eOutMode & 0x100) ? 0 : 1) : 0;
        for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_DMA_PORT_MAX; enPortId++)
        {
            pstHalHwCtx->stPortCfg[enPortId].bBind = (enPortId == 3 && (pstMhalCtx->eOutMode & 0x10)) ? 1
                                                     : (pstMhalCtx->eOutMode & (1 << enPortId))       ? 1
                                                                                                      : 0;
            pstHalHwCtx->stPortCfg[enPortId].bDmaEn = pstHalHwCtx->stPortCfg[enPortId].bBind;
            pstHalHwCtx->stPortCfg[enPortId].enInBind =
                (enPortId == E_HAL_SCL_OUTPUT_PORT2 && (pstMhalCtx->eOutMode & 0x102) == 0x102) ? E_HAL_SCL_OUTPUT_PORT1
                                                                                                : E_HAL_DMA_PORT_MAX;
            pstHalHwCtx->stPortCfg[enPortId].enPortIPMux =
                (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA) ? E_HAL_SCL_IP_MUX_RDMA : E_HAL_SCL_IP_MUX_ISP;
            SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
                    "[%s][%s @ %d] Port [%d] bBind [%d] DamEn [%d] InBind [%d] Hvsp1Swap [%d] SrcSel [%s] IpMux [%s]\n",
                    "HAL_SCL_IF", __FUNCTION__, 0x5CA, enPortId, pstHalHwCtx->stPortCfg[enPortId].bBind,
                    pstHalHwCtx->stPortCfg[enPortId].bDmaEn, pstHalHwCtx->stPortCfg[enPortId].enInBind,
                    pstHalHwCtx->bHvsp1Swap, PARSING_SCL_IF_SRCSEL(pstHalHwCtx->enSc01SrcSel),
                    PARSING_SCL_IF_IPMUX(pstHalHwCtx->stPortCfg[enPortId].enPortIPMux));
        }
    }
}

static void _HalSclCreateInfoStructInit(void **ppvCfg, void *pCfg, HalSclQueryFunction_e enQF)
{
    ppvCfg[enQF] = pCfg;
    DrvSclOsMemset(pCfg, 0, gu16PfCfgSize[enQF]);
}

static void _HalSclCreateChannelInit(void *pCtx, void **ppvCfg)
{
    HalVpeDmaPort_e        enPortId;
    HalSclQueryFunction_e  enQF;
    HalQueryFuncConfig_t   stQ;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    if (pstHalHwCtx)
    {
        DrvSclOsMemset(&stQ, 0, sizeof(HalQueryFuncConfig_t));
        for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_DMA_PORT_MAX; enPortId++)
        {
            if (pstHalHwCtx->stPortCfg[enPortId].bBind)
            {
                stQ.stInQ.enPortId = enPortId;
                for (enQF = E_HAL_QUERY_SCL_ROTATION; enQF < E_HAL_QUERY_SCL_FLIPREG; enQF++)
                {
                    if (enQF == E_HAL_QUERY_SCL_MIRRORFLIP)
                    {
                        continue;
                    }
                    stQ.stInQ.enQF       = enQF;
                    stQ.stInQ.u32CfgSize = gu16PfCfgSize[enQF];
                    stQ.stInQ.pCfg       = ppvCfg[enQF];
                    HalSclQuery(pCtx, &stQ);
                    if (stQ.stOutQ.enQueryRet == E_HAL_QUERY_SCL_OK && stQ.stOutQ.pfForSet)
                    {
                        stQ.stOutQ.pfForSet(pCtx, stQ.stInQ.pCfg);
                    }
                }
            }
        }
    }
}

static void _HalSclDestoryRealTimeChannel(void *pCtx)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    unsigned short         u16Idle;
    unsigned short         u16Cnt = 0;

    if (pstMhalCtx && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_REAL_TIME)
    {
        CamOsPrintf(HAL_SCL_IF_KERN_DEBUG "[%s] [%s @ %d] Fence [0x%hx] Cmdq Idle [0x%hx]\n", "HAL_SCL_IF", __FUNCTION__,
                    0x615, HalUtilityR2BYTEDirect(0x1210BA), HalUtilityR2BYTEDirect(0x1210B0));
        HalSclForceCmdqIrq(pstHandler, 1);
        do
        {
            u16Cnt++;
            u16Idle = HalUtilityR2BYTEDirect(0x1210B0);
            DrvSclOsDelayTask(2);
            if (u16Idle && HalUtilityR2BYTEDirect(0x1210B0))
            {
                break;
            }
            if (u16Cnt == HAL_SCL_IF_WAIT_IDLE_CNT)
            {
                SCL_ERR("[%s] [%s @ %d] Wait cmdq idle timeout [%d]\n", "HAL_SCL_IF", __FUNCTION__, 0x631, u16Cnt);
            }
        } while (u16Cnt < HAL_SCL_IF_WAIT_IDLE_CNT);
        HalSclForceCmdqIrq(pstHandler, 0);
    }
}

unsigned char HalSclCreateChannel(void *pCtx)
{
    unsigned char         bRet = 0;
    HalSetImageConfig_t   stImg;
    HalSetDmaConfig_t     stDma;
    HalSetSizeConfig_t    stSize;
    HalSetInputConfig_t   stInput;
    HalSetProcessConfig_t stPro;
    void *                pvCfg[9];

    if (pCtx == NULL)
    {
        SCL_ERR("[%s] [%s @ %d] Ctx is NULL\n", "HAL_SCL_IF", __FUNCTION__, 0x64D);
        bRet = 1;
        return bRet;
    }
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s] [%s @ %d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 0x651,
            DrvSclOsGetSystemTimeStamp());
    if (!_HalSclCreateGetRation((HalSclHandlerConfig_t *)pCtx))
    {
        SCL_ERR("[%s] [%s @ %d] Create check fail\n", "HAL_SCL_IF", __FUNCTION__, 0x655);
        bRet = 1;
        return bRet;
    }
    _HalSclCreateGetBindInfo(pCtx);
    HalSclHwChanOpen((HalSclHandlerConfig_t *)pCtx);
    _HalSclCreateInfoStructInit(pvCfg, &stImg, E_HAL_QUERY_SCL_ROTATION);
    _HalSclCreateInfoStructInit(pvCfg, &stDma, E_HAL_QUERY_SCL_DMACONFIG);
    _HalSclCreateInfoStructInit(pvCfg, &stSize, E_HAL_QUERY_SCL_SIZECONFIG);
    _HalSclCreateInfoStructInit(pvCfg, &stInput, E_HAL_QUERY_SCL_INPUTCONFIG);
    _HalSclCreateInfoStructInit(pvCfg, &stPro, E_HAL_QUERY_SCL_PROCESS);
    _HalSclCreateChannelInit(pCtx, pvCfg);
    return bRet;
}

unsigned char HalSclQuery(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalQueryFuncConfig_t * pstQFunc    = (HalQueryFuncConfig_t *)pCfg;
    MhalSclHandleConfig_t *pstMhalCtx;

    if (!pCtx || !pCfg)
    {
        SCL_ERR("[%s] [%s @ %d] Ctx or Cfg is NULL\n", "HAL_SCL_IF", __FUNCTION__, 0x671);
        return 1;
    }
    pstMhalCtx = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x01, "[%s][%s @ %d] Port [%d] QueryFunc [%s] @%llu\n", "HAL_SCL_IF", __FUNCTION__,
            0x679, pstQFunc->stInQ.enPortId, PARSING_SCL_IF_QF(pstQFunc->stInQ.enQF), DrvSclOsGetSystemTimeStamp());
    DrvSclOsMemset(&pstQFunc->stOutQ, 0, sizeof(HalQueryOutputConfig_t));
    _HalSclQueryGetCallbackFunc(pstQFunc, pstMhalCtx->eInst);
    _HalSclQueryReturnSupport(pstQFunc);
    if (pstQFunc->stOutQ.enQueryRet == E_HAL_QUERY_SCL_OK)
    {
        pstQFunc->stOutQ.enQueryRet = _HalSclQueryGetInfoStruct(&pstQFunc->stInQ, pstHandler);
    }
    if (pstQFunc->stOutQ.enQueryRet != E_HAL_QUERY_SCL_OK)
    {
        if (pstQFunc->stOutQ.enQueryRet == E_HAL_QUERY_SCL_NONEED || pstQFunc->stOutQ.enQueryRet == E_HAL_QUERY_SCL_NOTBIND)
        {
            pstQFunc->stOutQ.enQueryRet = E_HAL_QUERY_SCL_OK;
            pstQFunc->stOutQ.pfForSet   = NULL;
            pstQFunc->stOutQ.pfForPatch = NULL;
        }
        else
        {
            SCL_ERR("[%s] [%s @ %d] Port [%d] QueryFunc [%s] QueryRet [%s]\n", "HAL_SCL_IF", __FUNCTION__, 0x68F,
                    pstQFunc->stInQ.enPortId, PARSING_SCL_IF_QF(pstQFunc->stInQ.enQF),
                    PARSING_SCL_IF_QRET(pstQFunc->stOutQ.enQueryRet));
        }
    }
    return 0;
}

unsigned char HalSclWaitDone(void *pCtx, HalSclWaitDoneType_e enWait)
{
    HalSclHwWaitDone((HalSclHandlerConfig_t *)pCtx, enWait);
    return 0;
}

unsigned char HalSclCloseHw(void *pCtx)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;

    if (!pCtx)
    {
        SCL_ERR("[%s] [%s @ %d] Ctx is NULL\n", "HAL_SCL_IF", __FUNCTION__, 0x6B1);
        return 1;
    }
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 0x6B4,
            DrvSclOsGetSystemTimeStamp());
    _HalSclDestoryRealTimeChannel(pCtx);
    if (m_pstJpeHkSclMhalCtx == (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx)
    {
        m_pstJpeHkSclMhalCtx = NULL;
    }
    HalSclHwClose(pstHandler);
    return 0;
}

void HalSclInit(void)
{
    if (!gbSclHwInit)
    {
        SCL_DBG(gbDbgMessageLv[0], "[%s][%s @ %d] Time [%llu]\n", "HAL_SCL_IF", __FUNCTION__, 0x6D0,
                DrvSclOsGetSystemTimeStamp());
        gbSclHwInit          = 1;
        m_pstJpeHkSclMhalCtx = NULL;
        _HalSclInitCallbackFunc();
        _HalSclInitCallbackFuncCfgSize();
        HalSclHwInit();
    }
}

void HalSclDeInit(void)
{
    if (gbSclHwInit)
    {
        SCL_DBG(gbDbgMessageLv[0], "[%s][%s @ %d] Time [%llu]\n", "HAL_SCL_IF", __FUNCTION__, 0x6E2,
                DrvSclOsGetSystemTimeStamp());
        HalSclHwDeInit();
        gbSclHwInit = 0;
    }
}
