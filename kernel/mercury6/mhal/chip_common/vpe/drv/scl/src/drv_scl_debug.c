#include <linux/kernel.h>
#include <linux/module.h>
#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../inc/linux/drv_scl_os.h"
#include "../inc/scl_dbg.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/mercury6/scl/inc/hal_scl_st.h"
#include "../inc/drv_scl_ctx.h"
#include "../inc/drv_scl_debug.h"
#include "../inc/drv_scl_irq_st.h"
#include "../../../../../include/vpe/mhal_vpe.h"
#include "cam_os_wrapper.h"
#include "../../../hal/common/inc/hal_scl_debug.h"
#include "../inc/drv_scl_irq.h"

#define DRV_SCLDEBUG_INST_MAX      50
#define DRV_SCLDEBUG_INST_ALL      0xFF
#define DRV_SCLDEBUG_DBG_LEVEL_NUM 9

#define SCL_ERR(_fmt, _args...) CamOsPrintf(KERN_WARNING "\033[1;31m" _fmt "\033[m", ##_args)

#define PARSING_SCL_IRQ_TYPE(x)               \
    (x == E_HAL_SCL_IRQ_RT    ? "ISP"         \
     : x == E_HAL_SCL_IRQ_VIF ? "VIF"         \
     : x == E_HAL_SCL_IRQ_M2M ? "M2M"         \
     : x == E_HAL_SCL_IRQ_DIP ? "DIP"         \
     : x == E_HAL_SCL_IRQ_ROT ? "ROT"         \
                              : "UNKNOWN")

#define PARSING_SCL_INPUT_MODE(x)                    \
    (x == E_HAL_SCL_INPUT_MODE_ISP    ? "ISP"        \
     : x == E_HAL_SCL_INPUT_MODE_RDMA ? "RDMA "      \
     : x == E_HAL_SCL_INPUT_MODE_VIF  ? "VIF "       \
     : x == E_HAL_SCL_INPUT_MODE_DIP  ? "DIP "       \
     : x == E_HAL_SCL_INPUT_MODE_ROT  ? "ROT "       \
     : x == E_HAL_SCL_INPUT_MODE_MAP  ? "MAP "       \
                                      : "UNKNOWN")

#define PARSING_SCL_PORT(x)                       \
    (x == E_HAL_SCL_OUTPUT_PORT0   ? "PORT0"      \
     : x == E_HAL_SCL_OUTPUT_PORT1 ? "PORT1"      \
     : x == E_HAL_SCL_OUTPUT_PORT2 ? "PORT2"      \
     : x == E_HAL_SCL_OUTPUT_PORT3 ? "PORT3"      \
     : x == E_HAL_SCL_OUTPUT_PORT4 ? "PORT4"      \
     : x == E_HAL_SCL_OUTPUT_PORT5 ? "PORT5"      \
     : x == E_HAL_ROT_OUTPUT_PORT  ? "ROTOUT"     \
                                   : "INPUTPORT")

#define PARSING_SCL_DMA_COLOR(x)                         \
    (x == E_HAL_SCLDMA_COLOR_YUYV422       ? "YUYV"      \
     : x == E_HAL_SCLDMA_COLOR_YVYU422     ? "YVYU"      \
     : x == E_HAL_SCLDMA_COLOR_VYUY422     ? "VYUY"      \
     : x == E_HAL_SCLDMA_COLOR_SP420_TILE  ? "420TILE"   \
     : x == E_HAL_SCLDMA_COLOR_NV12        ? "NV12"      \
     : x == E_HAL_SCLDMA_COLOR_NV21        ? "NV21"      \
     : x == E_HAL_SCLDMA_COLOR_YCSep422    ? "YV12"      \
     : x == E_HAL_SCLDMA_COLOR_YUVSep422   ? "422P"      \
     : x == E_HAL_SCLDMA_COLOR_YUVSep420   ? "420P"      \
     : x == E_HAL_SCLDMA_COLOR_ARGB        ? "ARGB"      \
     : x == E_HAL_SCLDMA_COLOR_ABGR        ? "ABGR"      \
     : x == E_HAL_SCLDMA_COLOR_RGBA        ? "RGBA"      \
     : x == E_HAL_SCLDMA_COLOR_BGRA        ? "BGRA"      \
                                           : "UNKNOWN")

#define PARSING_SCL_WDMA_TYPE(x)                                \
    (x == E_HAL_VPE_WDMA_TYPE_NORMAL                ? "NORMAL"  \
     : x == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL     ? "DUAL"    \
     : x == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING     ? "RING"    \
     : x == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI      ? "IMI"     \
     : x == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI      ? "EMI"     \
     : x == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI ? "REMI"    \
     : x == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY        ? "LOW"     \
                                                   : "UNKNOWN")

#define PARSING_SCL_ROTATION(x)               \
    (x == E_HAL_SCL_ROTATION_Off   ? "OFF"    \
     : x == E_HAL_SCL_ROTATION_90  ? "90"     \
     : x == E_HAL_SCL_ROTATION_180 ? "180"    \
     : x == E_HAL_SCL_ROTATION_270 ? "270"    \
                                   : "UNKNOWN")

#define PARSING_SCL_FUNC(x)                                         \
    (x == E_HAL_SCL_FUNC_RESET                  ? "reset"           \
     : x == E_HAL_SCL_FUNC_FORCE_ISP_ACK        ? "ispack"          \
     : x == E_HAL_SCL_FUNC_FORCE_VIF_ACK        ? "vifack"          \
     : x == E_HAL_SCL_FUNC_CROP_STATUS_FRAMESYNC ? "cropframesync"  \
     : x == E_HAL_SCL_FUNC_JPE2SC_RDY           ? "jpe2sc"          \
     : x == E_HAL_SCL_FUNC_VEN2SC_RDY           ? "ven2sc"          \
     : x == E_HAL_SCL_FUNC_HVSP_SC_DOWN_EN      ? "hvspscden"       \
     : x == E_HAL_SCL_FUNC_DDA_EN               ? "ddaen"           \
     : x == E_HAL_SCL_FUNC_DDA_HTH_DIV          ? "ddahthdiv"       \
     : x == E_HAL_SCL_FUNC_DDA_VTH_DIV          ? "ddavthdiv"       \
     : x == E_HAL_SCL_FUNC_DDA_HTH_MULT         ? "ddahthmult"      \
     : x == E_HAL_SCL_FUNC_DDA_VTH_MULT         ? "ddavthmult"      \
     : x == E_HAL_SCL_FUNC_DMA_REQ              ? "dmareq"          \
     : x == E_HAL_SCL_FUNC_DMA_TH               ? "dmath"           \
                                                : "UNKNOWN")

extern unsigned int  gbSram[E_HAL_SCL_HVSP_SRAM_DUMP_NUM];
extern unsigned char gbForceSram[E_HAL_SCL_HVSP_SRAM_DUMP_NUM];
extern unsigned char gbForceUp[E_HAL_SCL_HVSP_SRAM_DUMP_NUM];
extern unsigned char gbFunc[E_HAL_SCL_FUNC_NUM];

unsigned char DrvSclCtxSetUnlockConfig(DrvSclCtxIdType_e enCtxId);

HalSclPatGenType_e _DrvSclDebugGetPatType(DrvSclDebugPatgenTgen_e enTgen, DrvSclDebugPatgenType_e enType);
static void _DrvSclDebugSetPatgenCfg(DrvSclCtxConfig_t *pstCtx, DrvSclDebugPatgen_t *pstPtGenCfg);
static void _DrvSclDebugDumpInquireShowInst(unsigned char u8Inst);
static unsigned char *_DrvSclDebugInstStatisticShowInst(unsigned char *str, unsigned char *end, unsigned char u8Inst);
static unsigned int _DrvSclDebugProcShowInst(unsigned char *buf, unsigned char u8Inst);
void DrvSclDebugGetHvspSramDataBuffer(unsigned char *pHvspMod, unsigned char *pHvspId, void **ppvBuf, unsigned char u8bHtbl);
void DrvSclDebugDumpHvspSramData(unsigned char *pHvspMod, unsigned char *pHvspId);
void DrvSclDebugSetPatgen(DrvSclDebugPatgen_t *pstDebugPtgenCfg);
void DrvSclDebugSetPatgenEx(const unsigned char *buf);
inline void DrvSclDebugDumpInquireShow(void);
inline unsigned char *_DrvSclDebugInstStatisticShow(unsigned char *str, unsigned char *end);
unsigned int DrvSclDebugProcShow(unsigned char *buf);
unsigned int DrvSclDebugInstStatisticShow(unsigned char *buf);
unsigned int DrvSclDebugStatisticShow(unsigned char *buf);
unsigned int DrvSclDebugGetMsgDbgLevel(unsigned char *buf);
void DrvSclDebugSetMsgDbgLevel(unsigned char *ps8DbgType, unsigned int u32Level);
unsigned int DrvSclDebugFuncShow(unsigned char *buf);
void DrvSclDebugFuncEnable(unsigned char *ps8FuncType, unsigned char bEnable);
void DrvSclDebugSetFclk1ClockRate(unsigned int u32SclFclk);
unsigned int DrvSclDebugGetDefaultFclk1Clock(unsigned int u32IsOD, unsigned int *pu32DefClkIdx);
unsigned int DrvSclDebugGetFclk1ClockRateByIdx(unsigned int u32ClkIdx);
unsigned int DrvSclDebugGetSupportFclk1ClockNum(void);
void DrvSclDebugShowAllFclk1Clock(void);
void DrvSclDebugInit(void);
void DrvSclDebugSetDbgInst(unsigned char u8Inst);
void DrvSclDebugSetDbgIrqType(unsigned char u8IrqType);

static unsigned char m_u8DebugInst;

static unsigned char m_u8DebugIrqType;

HalSclPatGenType_e _DrvSclDebugGetPatType(DrvSclDebugPatgenTgen_e enTgen, DrvSclDebugPatgenType_e enType)
{
    HalSclPatGenType_e enPatType;

    if (enTgen == E_DRV_SCLDEBUG_PATGEN_Depend)
    {
        enPatType = (enType == E_DRV_SCLDEBUG_PATGEN_DYNAMIC) ? E_HAL_PATGEN_DYNAMIC : E_HAL_PATGEN_STATIC;
    }
    else
    {
        enPatType = (enType == E_DRV_SCLDEBUG_PATGEN_DYNAMIC) ? E_HAL_PATGEN_DYNAMIC_TIMEGEN : E_HAL_PATGEN_STATIC_TIMEGEN;
    }

    return enPatType;
}

static void _DrvSclDebugSetPatgenCfg(DrvSclCtxConfig_t *pstCtx, DrvSclDebugPatgen_t *pstPtGenCfg)
{
    MhalSclHandleConfig_t *pstMhalCtx;
    HalSetInputConfig_t    stInputCfg;

    pstMhalCtx = (MhalSclHandleConfig_t *)pstCtx->stCtx.pvSclMhalCtx;

    if (pstMhalCtx)
    {
        stInputCfg.enPortIPMux = pstPtGenCfg->bEn ? E_HAL_SCL_IP_MUX_PAT_TGEN : E_HAL_SCL_IP_MUX_ISP;
        stInputCfg.enCompress  = ((pstPtGenCfg->enType == E_DRV_SCLDEBUG_PATGEN_DYNAMIC) ? E_HAL_COMPRESS_MODE_LINE : E_HAL_COMPRESS_MODE_NONE)
                                | ((pstPtGenCfg->enTgen == E_DRV_SCLDEBUG_PATGEN_Independ) ? E_HAL_COMPRESS_MODE_SEG : E_HAL_COMPRESS_MODE_NONE);
        stInputCfg.enPatType   = _DrvSclDebugGetPatType(pstPtGenCfg->enTgen, pstPtGenCfg->enType);
        stInputCfg.stSrcSizeCfg.u16Height = pstMhalCtx->stCtx.stInputCfg.u16Height;
        stInputCfg.stSrcSizeCfg.u16Width  = pstMhalCtx->stCtx.stInputCfg.u16Width;
        HalSclHwSetPatGenConfig(&pstCtx->stCtx, &stInputCfg);
    }
}

static void _DrvSclDebugDumpInquireShowInst(unsigned char u8Inst)
{
    DrvSclCtxConfig_t *pstCtx;

    pstCtx = DrvSclCtxGetCtx(u8Inst);

    if (pstCtx && pstCtx->bUsed)
    {
        DrvSclCtxSetLockConfig(pstCtx->enCtxId);
        CamOsPrintf(KERN_DEBUG "[%s] Inst [%hhx]\n", __FUNCTION__, u8Inst);
        DrvSclCtxDumpInquireBuf(&pstCtx->stCtx);
        DrvSclCtxSetUnlockConfig(pstCtx->enCtxId);
    }
}

static unsigned char *_DrvSclDebugInstStatisticShowInst(unsigned char *str, unsigned char *end, unsigned char u8Inst)
{
    HalVpeDmaPort_e      enHalPortId;
    DrvSclCtxConfig_t *  pstCtx;
    HalSclHwCtxConfig_t *pstHalHwCtx;

    pstCtx = DrvSclCtxGetCtx(u8Inst);

    if (pstCtx && pstCtx->bUsed)
    {
        pstHalHwCtx = (HalSclHwCtxConfig_t *)pstCtx->stCtx.pvSclHalHwCtx;

        str += CamOsSnprintf((char *)str, end - str, "Inst                  [%hhu]\n", u8Inst);
        str += CamOsSnprintf((char *)str, end - str, "Process Count         [%u]\n", pstHalHwCtx->stSclInts.u32ProcessCount);
        str += CamOsSnprintf((char *)str, end - str, "Process Fence         [%u]\n", pstHalHwCtx->stSclInts.u32ProcessFence);
        str += CamOsSnprintf((char *)str, end - str, "Reset Count           [%u]\n", pstHalHwCtx->stSclInts.u32ResetCount);

        for (enHalPortId = E_HAL_SCL_OUTPUT_PORT0; enHalPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enHalPortId++)
        {
            if (DrvSclIrqGetIsrType(enHalPortId) != m_u8DebugIrqType)
            {
                continue;
            }

            str += CamOsSnprintf((char *)str, end - str, "Port Type             [%s]\n", PARSING_SCL_PORT(enHalPortId));
            str += CamOsSnprintf((char *)str, end - str, "Port Process Count    [%u]\n",
                                 pstHalHwCtx->stSclInts.u32PortProcessCount[enHalPortId]);
            str += CamOsSnprintf((char *)str, end - str, "Port Process TotalCnt [%u]\n",
                                 pstHalHwCtx->stSclInts.u32PortProcessTotalCount[enHalPortId]);
            str += CamOsSnprintf((char *)str, end - str, "Port Process Fps      [%u.%u]\n",
                                 pstHalHwCtx->stSclInts.u32PortFps[enHalPortId] / 10,
                                 pstHalHwCtx->stSclInts.u32PortFps[enHalPortId] % 10);
        }
    }

    return str;
}

static unsigned int _DrvSclDebugProcShowInst(unsigned char *buf, unsigned char u8Inst)
{
    unsigned char *        str = buf;
    unsigned char *        end = buf + PAGE_SIZE;
    DrvSclCtxConfig_t *    pstCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx;
    MhalSclHandleConfig_t *pstMhalCtx;
    HalVpeDmaPort_e        enHalPortId;

    pstCtx = DrvSclCtxGetCtx(u8Inst);

    if (pstCtx && pstCtx->bUsed)
    {
        DrvSclCtxSetLockConfig(pstCtx->enCtxId);

        pstMhalCtx  = (MhalSclHandleConfig_t *)pstCtx->stCtx.pvSclMhalCtx;
        pstHalHwCtx = (HalSclHwCtxConfig_t *)pstCtx->stCtx.pvSclHalHwCtx;

        str += CamOsSnprintf((char *)str, end - str, "=== SCL PROC ===\n");
        str += CamOsSnprintf((char *)str, end - str, "Inst          [%hhu]\n", u8Inst);
        str += CamOsSnprintf((char *)str, end - str, "Debug Inst    [%hhu]\n", m_u8DebugInst);
        str += CamOsSnprintf((char *)str, end - str, "IRQ Type      [%s]\n",
                             (pstHalHwCtx->enIRQType < E_HAL_SCL_IRQ_TYPE) ? PARSING_SCL_IRQ_TYPE(pstHalHwCtx->enIRQType) : "NOT SUPPORT IRQ");
        str += CamOsSnprintf((char *)str, end - str, "InputMode     [%s]\n", PARSING_SCL_INPUT_MODE(pstMhalCtx->eInMode));
        str += CamOsSnprintf((char *)str, end - str, "InputDevNum   [%d]\n", pstMhalCtx->eInDev);
        str += CamOsSnprintf((char *)str, end - str, "OutMode       [0x%x]\n", pstMhalCtx->eOutMode);

        for (enHalPortId = E_HAL_SCL_OUTPUT_PORT0; enHalPortId < E_HAL_DMA_PORT_MAX; enHalPortId++)
        {
            if (!pstHalHwCtx->stPortCfg[enHalPortId].bBind)
            {
                continue;
            }

            str += CamOsSnprintf((char *)str, end - str, "--- [%s] ---\n", PARSING_SCL_PORT(enHalPortId));
            str += CamOsSnprintf((char *)str, end - str, "InW   [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stSrcSizeCfg.u16Width);
            str += CamOsSnprintf((char *)str, end - str, "InH   [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stSrcSizeCfg.u16Height);
            if (enHalPortId < E_HAL_SCL_OUTPUT_PORT_NUM)
            {
                str += CamOsSnprintf((char *)str, end - str, "--- Crop ---\n");
                str += CamOsSnprintf((char *)str, end - str, "En    [%hhd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stPreCropCfg.bCropEn);
                str += CamOsSnprintf((char *)str, end - str, "X     [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stPreCropCfg.stCropWin.u16X);
                str += CamOsSnprintf((char *)str, end - str, "Y     [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stPreCropCfg.stCropWin.u16Y);
                str += CamOsSnprintf((char *)str, end - str, "OutW  [%hd]\n",
                                     pstHalHwCtx->stPortCfg[enHalPortId].stPreCropCfg.stCropWin.u16Width);
                str += CamOsSnprintf((char *)str, end - str, "OutH  [%hd]\n",
                                     pstHalHwCtx->stPortCfg[enHalPortId].stPreCropCfg.stCropWin.u16Height);

                str += CamOsSnprintf((char *)str, end - str, "--- DDA ---\n");
                str += CamOsSnprintf((char *)str, end - str, "OutW   [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDdaOutputSizeCfg.u16Width);
                str += CamOsSnprintf((char *)str, end - str, "OutH   [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDdaOutputSizeCfg.u16Height);

                str += CamOsSnprintf((char *)str, end - str, "--- HVSP ---\n");
                str += CamOsSnprintf((char *)str, end - str, "OutW   [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stHvspOutputSizeCfg.u16Width);
                str += CamOsSnprintf((char *)str, end - str, "OutH   [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stHvspOutputSizeCfg.u16Height);
                str += CamOsSnprintf((char *)str, end - str, "H Tbl   [%hhx]\n", pstHalHwCtx->stPortCfg[enHalPortId].u8HspTbl);
                str += CamOsSnprintf((char *)str, end - str, "V Tbl   [%hhx]\n", pstHalHwCtx->stPortCfg[enHalPortId].u8VspTbl);
            }
            str += CamOsSnprintf((char *)str, end - str, "--- DMA ---\n");
            str += CamOsSnprintf((char *)str, end - str, "En    [%hhd]\n", pstHalHwCtx->stPortCfg[enHalPortId].bDmaEn);
            str += CamOsSnprintf((char *)str, end - str, "Fmt   [%s]\n", PARSING_SCL_DMA_COLOR(pstHalHwCtx->stPortCfg[enHalPortId].enPortFormat));
            str += CamOsSnprintf((char *)str, end - str, "BufY Addr [%llx]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDmaBufCfg.u64PhyAddr[0]);
            str += CamOsSnprintf((char *)str, end - str, "BufC Addr [%llx]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDmaBufCfg.u64PhyAddr[1]);

            str += CamOsSnprintf((char *)str, end - str, "StrideY   [%u]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDmaBufCfg.u32Stride[0]);
            str += CamOsSnprintf((char *)str, end - str, "StrideC   [%u]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDmaBufCfg.u32Stride[1]);

            str += CamOsSnprintf((char *)str, end - str, "Mirror    [%hhu]\n", pstHalHwCtx->stPortCfg[enHalPortId].bMirror);
            str += CamOsSnprintf((char *)str, end - str, "Flip      [%hhu]\n", pstHalHwCtx->stPortCfg[enHalPortId].bFlip);
            str += CamOsSnprintf((char *)str, end - str, "Type      [%s]\n", PARSING_SCL_WDMA_TYPE(pstHalHwCtx->stPortCfg[enHalPortId].enWdmaType));
            if (enHalPortId == E_HAL_ROT_OUTPUT_PORT)
            {
                str += CamOsSnprintf((char *)str, end - str, "Rot       [%s]\n", PARSING_SCL_ROTATION(pstMhalCtx->stCtx.enRot[enHalPortId]));
            }
        }

        str += CamOsSnprintf((char *)str, end - str, "=== SCL PROC END ===\n");

        DrvSclCtxSetUnlockConfig(pstCtx->enCtxId);
    }

    return (str - buf);
}

void DrvSclDebugGetHvspSramDataBuffer(unsigned char *pHvspMod, unsigned char *pHvspId, void **ppvBuf, unsigned char u8bHtbl)
{
    unsigned char      u8bUp;
    short unsigned int u16off;

    u8bUp = (DrvSclOsStrcmp(pHvspMod, (const unsigned char *)"up") == 0) ? 1 : 0;

    if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp0") == 0)
    {
        u16off = 0;
    }
    else if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp1") == 0)
    {
        u16off = 1;
    }
    else if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp2") == 0)
    {
        u16off = 2;
    }
    else if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp3") == 0)
    {
        u16off = 3;
    }
    else if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp4") == 0)
    {
        u16off = 4;
    }
    else if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp5") == 0)
    {
        u16off = 5;
    }
    else
    {
        u16off = 0;
    }

    HalSclGetHvspSramDataBuffer(u8bUp, u16off, ppvBuf, u8bHtbl);
}

void DrvSclDebugDumpHvspSramData(unsigned char *pHvspMod, unsigned char *pHvspId)
{
    short unsigned int       u16Idx = 0;
    short unsigned int       u16off;
    HalSclHvspSramDumpType_e enTypeH, enTypeV;

    if (DrvSclOsStrcmp(pHvspMod, (const unsigned char *)"up") == 0)
    {
        u16Idx = 1;
    }
    else if (DrvSclOsStrcmp(pHvspMod, (const unsigned char *)"down") == 0)
    {
        u16Idx = 0;
    }

    if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp0") == 0)
    {
        u16off = 0;
    }
    else if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp1") == 0)
    {
        u16off = 1;
    }
    else if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp2") == 0)
    {
        u16off = 2;
    }
    else if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp3") == 0)
    {
        u16off = 3;
    }
    else if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp4") == 0)
    {
        u16off = 4;
    }
    else if (DrvSclOsStrcmp(pHvspId, (const unsigned char *)"hvsp5") == 0)
    {
        u16off = 5;
    }
    else
    {
        u16off = 0;
    }

    enTypeV = E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V + u16off;
    enTypeH = E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H + u16off;

    gbSram[enTypeV]      = u16Idx;
    gbSram[enTypeH]      = (u16Idx | 0x10);
    gbForceSram[enTypeV] = 1;
    gbForceSram[enTypeH] = 1;
    gbFunc[E_HAL_SCL_FUNC_DDA_EN] = 0;
    gbForceUp[enTypeV]   = u16Idx;
    gbForceUp[enTypeH]   = u16Idx;
}

void DrvSclDebugSetPatgen(DrvSclDebugPatgen_t *pstDebugPtgenCfg)
{
    DrvSclCtxConfig_t *pstCtx;
    unsigned char      u8Inst;

    if (pstDebugPtgenCfg->enGroup == E_DRV_SCLDEBUG_PATGEN_ALL || m_u8DebugInst == DRV_SCLDEBUG_INST_ALL)
    {
        for (u8Inst = 0; u8Inst < DRV_SCLDEBUG_INST_MAX; u8Inst++)
        {
            pstCtx = DrvSclCtxGetCtx(u8Inst);
            _DrvSclDebugSetPatgenCfg(pstCtx, pstDebugPtgenCfg);
        }
    }
    else
    {
        pstCtx = DrvSclCtxGetCtx(m_u8DebugInst);
        _DrvSclDebugSetPatgenCfg(pstCtx, pstDebugPtgenCfg);
    }
}

void DrvSclDebugSetPatgenEx(const unsigned char *buf)
{
    const unsigned char *str = buf;
    DrvSclDebugPatgen_t  stCfg;

    if (*str == '0')
    {
        stCfg.bEn     = 0;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_ALL;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_STATIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen all close, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 348, *str);
    }
    else if (*str == '1')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_ALL;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_STATIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen all static, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 357, *str);
    }
    else if (*str == '2')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_ALL;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen all dynamic, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 366, *str);
    }
    else if (*str == '3')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_INST;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_STATIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen inst static, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 375, *str);
    }
    else if (*str == '4')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_INST;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen inst dynamic, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 384, *str);
    }
    else if (*str == '5')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_ALL;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Independ;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen all dynamic by sclself, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 393, *str);
    }
    else if (*str == '6')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_INST;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Independ;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen inst dynamic by sclself, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 402, *str);
    }
}

inline void DrvSclDebugDumpInquireShow(void)
{
    unsigned char u8Inst;

    if (m_u8DebugInst == DRV_SCLDEBUG_INST_ALL)
    {
        for (u8Inst = 0; u8Inst < DRV_SCLDEBUG_INST_MAX; u8Inst++)
        {
            _DrvSclDebugDumpInquireShowInst(u8Inst);
        }
    }
    else if (m_u8DebugInst < DRV_SCLDEBUG_INST_MAX)
    {
        _DrvSclDebugDumpInquireShowInst(m_u8DebugInst);
    }
}

inline unsigned char *_DrvSclDebugInstStatisticShow(unsigned char *str, unsigned char *end)
{
    unsigned char u8Inst;

    if (m_u8DebugInst == DRV_SCLDEBUG_INST_ALL)
    {
        for (u8Inst = 0; u8Inst < DRV_SCLDEBUG_INST_MAX; u8Inst++)
        {
            str = _DrvSclDebugInstStatisticShowInst(str, end, u8Inst);
        }
    }
    else if (m_u8DebugInst < DRV_SCLDEBUG_INST_MAX)
    {
        str = _DrvSclDebugInstStatisticShowInst(str, end, m_u8DebugInst);
    }

    return str;
}

unsigned int DrvSclDebugProcShow(unsigned char *buf)
{
    static unsigned char u8Inst = 0;
    unsigned int         u32Ret = 0;

    if (m_u8DebugInst == DRV_SCLDEBUG_INST_ALL)
    {
        for (; u8Inst < DRV_SCLDEBUG_INST_MAX; u8Inst++)
        {
            if (u32Ret)
            {
                break;
            }

            u32Ret = _DrvSclDebugProcShowInst(buf, u8Inst);
        }
        if (u8Inst == DRV_SCLDEBUG_INST_MAX)
        {
            u32Ret += _DrvSclDebugProcShowInst(buf, 0);
            u8Inst = 1;
        }
    }
    else if (m_u8DebugInst < DRV_SCLDEBUG_INST_MAX)
    {
        u32Ret = _DrvSclDebugProcShowInst(buf, m_u8DebugInst);
    }

    return u32Ret;
}

unsigned int DrvSclDebugInstStatisticShow(unsigned char *buf)
{
    unsigned char *str = buf;
    unsigned char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf((char *)str, end - str, "---------------- Inst Statistic -------------------\n");
    str = _DrvSclDebugInstStatisticShow(str, end);
    str += CamOsSnprintf((char *)str, end - str, "---------------- Inst Statistic -------------------\n");

    return (str - buf);
}

unsigned int DrvSclDebugStatisticShow(unsigned char *buf)
{
    unsigned char *        str = buf;
    unsigned char *        end = buf + PAGE_SIZE;
    DrvSclIrqStatistic_t * pstInts;
    unsigned int           u32Fps      = 0;
    unsigned int           u32FpsFloat = 0;
    unsigned int           u32Idx;
    HalVpeDmaPort_e        enHalPortId;
    HalSclIrqEnableType_e  enIsrType = m_u8DebugIrqType;
    unsigned int           u32Mode;

    pstInts = DrvSclIrqGetSclInts(enIsrType);
    u32Mode = DrvSclIrqGetSclIsrOpenMode(enIsrType);
    str += CamOsSnprintf((char *)str, end - str, "======================== [%s] ========================\n", __FUNCTION__);
    str += CamOsSnprintf((char *)str, end - str, "---------------- ISR Statistic ----------------\n");
    str += CamOsSnprintf((char *)str, end - str, "Isr Type           [%u]\n", enIsrType);
    str += CamOsSnprintf((char *)str, end - str, "Isr Mode           [0x%x]\n", _geIrqEnableMode[enIsrType]);
    str += CamOsSnprintf((char *)str, end - str, "Vsync Count       [%u]\n", pstInts->u32VsyncCount);
    str += CamOsSnprintf((char *)str, end - str, "Scl Done Count    [%u]\n", pstInts->u32SCLDoneCount);
    str += CamOsSnprintf((char *)str, end - str, "SCL Active Time   [%u] (us)\n", pstInts->u32ActiveTime);
    str += CamOsSnprintf((char *)str, end - str, "Blanking Time     [%u] (us)\n", pstInts->u32BlankingTime);
    str += CamOsSnprintf((char *)str, end - str, "Process Diff Time [%u] (us)\n", pstInts->u32ProcessDiffTime);
    str += CamOsSnprintf((char *)str, end - str, "Process Diff Done Time [%u] (us)\n", pstInts->u32ProcessDiffDoneTime);
    str += CamOsSnprintf((char *)str, end - str, "DMA Err Count     [%hu]\n", pstInts->u16ErrorCount);
    str += CamOsSnprintf((char *)str, end - str, "Fake Err Count    [%hu]\n", pstInts->u16FakeErrorCount);
    str += CamOsSnprintf((char *)str, end - str, "In Process Count  [%hu]\n", pstInts->u16InProcessCnt);
    str += CamOsSnprintf((char *)str, end - str, "Process Fence     [%hu]\n", pstInts->u16ProcessFence);
    str += CamOsSnprintf((char *)str, end - str, "Process Late not Drop Count [%hhu]\n", pstInts->u8ProcessLateCnt);
    str += CamOsSnprintf((char *)str, end - str, "Process Late and Drop Count [%hhu]\n", pstInts->u8ProcessDropCnt);
    str += CamOsSnprintf((char *)str, end - str, "---------------- Port Statistic -------------------\n");

    for (enHalPortId = E_HAL_SCL_OUTPUT_PORT0; enHalPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enHalPortId++)
    {
        if (DrvSclIrqGetIsrType(enHalPortId) != enIsrType)
        {
            continue;
        }

        str += CamOsSnprintf((char *)str, end - str, "Port Name     [%s]\n", PARSING_SCL_PORT(enHalPortId));
        str += CamOsSnprintf((char *)str, end - str, "DmaVCnt       [%hd]\n", HalSclDebugGetDmaV(enHalPortId));
        str += CamOsSnprintf((char *)str, end - str, "Port Done Cnt [%u]\n", pstInts->u32PortDoneCount[enHalPortId]);
        str += CamOsSnprintf((char *)str, end - str, "Line Done Cnt [%u]\n", pstInts->u32LineDoneCount[enHalPortId]);
        str += CamOsSnprintf((char *)str, end - str, "PreCropW      [%hd]\n", HalSclDebugGetCropH(enHalPortId));
        str += CamOsSnprintf((char *)str, end - str, "PreCropH      [%hd]\n", HalSclDebugGetCropV(enHalPortId));
        str += CamOsSnprintf((char *)str, end - str, "Active Addr   [%x]\n", pstInts->u32ActiveAddr[enHalPortId]);
        str += CamOsSnprintf((char *)str, end - str, "Active Status [%hhu]\n", pstInts->u8Act[enHalPortId]);
        DrvSclIrqGetFps(enIsrType, enHalPortId, 1, &u32Fps, &u32FpsFloat);
        str += CamOsSnprintf((char *)str, end - str, "Hw Fps        [%u.%u]\n", u32Fps, u32FpsFloat);
        DrvSclIrqGetFps(enIsrType, enHalPortId, 0, &u32Fps, &u32FpsFloat);
        str += CamOsSnprintf((char *)str, end - str, "Process Fps   [%u.%u]\n", u32Fps, u32FpsFloat);
    }

    if (u32Mode & E_HAL_SCL_IRQ_FRAME_MODE)
    {
        str += CamOsSnprintf((char *)str, end - str, "Port Name     [%s]\n", "INPUTPORT");
        DrvSclIrqGetFps(enIsrType, E_HAL_SCL_INPUT_PORT, 0, &u32Fps, &u32FpsFloat);
        str += CamOsSnprintf((char *)str, end - str, "Process Fps   [%u.%u]\n", u32Fps, u32FpsFloat);
    }
    else
    {
        str += CamOsSnprintf((char *)str, end - str, "---------------- Process Diff Time ----------------\n");
        for (u32Idx = E_DRV_SCLIRQ_Process_Hist_10; u32Idx < E_DRV_SCLIRQ_Process_Hist_MAX; u32Idx++)
        {
            str += CamOsSnprintf((char *)str, end - str, "%03ld ~ %03ld ms Count [%u]\n", u32Idx * 10, (u32Idx * 10) + 10,
                                 DrvSclIrqGetProcessHist(enIsrType, u32Idx));
        }
        str += CamOsSnprintf((char *)str, end - str, "---------------- Process Diff Done Time -----------\n");
        for (u32Idx = E_DRV_SCLIRQ_Process_Hist_10; u32Idx < E_DRV_SCLIRQ_Process_Hist_MAX; u32Idx++)
        {
            str += CamOsSnprintf((char *)str, end - str, "%03ld ~ %03ld ms Count [%u]\n", u32Idx * 10, (u32Idx * 10) + 10,
                                 DrvSclIrqGetProcessDiffDoneHist(enIsrType, u32Idx));
        }
    }

    str += CamOsSnprintf((char *)str, end - str, "======================== SCL INTS ========================\n");

    return (str - buf);
}

unsigned int DrvSclDebugGetMsgDbgLevel(unsigned char *buf)
{
    unsigned char *str = buf;
    unsigned char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf((char *)str, end - str, "======================== SCL Debug Message Level ========================\n");
    str += CamOsSnprintf((char *)str, end - str, "CONFIG            ECHO        STATUS\n");
    str += CamOsSnprintf((char *)str, end - str, "MODULE_CONFIG     (module)    [0x%x]\n", gbDbgMessageLv[0]);
    str += CamOsSnprintf((char *)str, end - str, "CTX_CONFIG        (ctx)       [0x%x]\n", gbDbgMessageLv[1]);
    str += CamOsSnprintf((char *)str, end - str, "VPESCL_CONFIG     (vpescl)    [0x%x]\n", gbDbgMessageLv[2]);
    str += CamOsSnprintf((char *)str, end - str, "VPEIQ_CONFIG      (vpeiq)     [0x%x]\n", gbDbgMessageLv[3]);
    str += CamOsSnprintf((char *)str, end - str, "VPEISP_CONFIG     (vpeisp)    [0x%x]\n", gbDbgMessageLv[4]);
    str += CamOsSnprintf((char *)str, end - str, "DRVSCLIRQ_CONFIG  (irq)       [0x%x]\n", gbDbgMessageLv[5]);
    str += CamOsSnprintf((char *)str, end - str, "PRIORITY_CONFIG   (prio)      [0x%x]\n", gbDbgMessageLv[6]);
    str += CamOsSnprintf((char *)str, end - str, "UTILITY_CONFIG    (util)      [0x%x]\n", gbDbgMessageLv[7]);
    str += CamOsSnprintf((char *)str, end - str, "HAL_IF_CONFIG     (halif)     [0x%x]\n", gbDbgMessageLv[8]);
    str += CamOsSnprintf((char *)str, end - str, "DUMP_INQUIRE      (info)      ByInst\n");
    str += CamOsSnprintf((char *)str, end - str, "ALL Reset         (reset)           \n");
    str += CamOsSnprintf((char *)str, end - str, "======================== SCL Debug Message Level ========================\n");

    return (str - buf);
}

void DrvSclDebugSetMsgDbgLevel(unsigned char *ps8DbgType, unsigned int u32Level)
{
    if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"reset") == 0)
    {
        unsigned char i;

        for (i = 0; i < DRV_SCLDEBUG_DBG_LEVEL_NUM; i++)
        {
            gbDbgMessageLv[i] = 0;
        }
        MHalVpeSclDbgLevel(&gbDbgMessageLv[2]);
        CamOsPrintf(KERN_DEBUG "Reset All Debug Level\n");
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"module") == 0)
    {
        gbDbgMessageLv[0] = u32Level;
        CamOsPrintf(KERN_DEBUG "MODULE Level [0x%x]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"ctx") == 0)
    {
        gbDbgMessageLv[1] = u32Level;
        CamOsPrintf(KERN_DEBUG "CTX Level [0x%x]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"vpescl") == 0)
    {
        gbDbgMessageLv[2] = u32Level;
        MHalVpeSclDbgLevel(&gbDbgMessageLv[2]);
        CamOsPrintf(KERN_DEBUG "VPESCL Level [0x%x]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"vpeisp") == 0)
    {
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"irq") == 0)
    {
        gbDbgMessageLv[5] = u32Level;
        CamOsPrintf(KERN_DEBUG "IRQ Level [0x%x]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"prio") == 0)
    {
        gbDbgMessageLv[6] = u32Level;
        CamOsPrintf(KERN_DEBUG "PRIORITY Level [0x%x]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"util") == 0)
    {
        gbDbgMessageLv[7] = u32Level;
        CamOsPrintf(KERN_DEBUG "UTILITY Level [0x%x]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"halif") == 0)
    {
        gbDbgMessageLv[8] = u32Level;
        CamOsPrintf(KERN_DEBUG "HAL_IF Level [0x%x]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"info") == 0)
    {
        DrvSclDebugSetDbgInst(u32Level);
        DrvSclDebugDumpInquireShow();
    }
}

unsigned int DrvSclDebugFuncShow(unsigned char *buf)
{
    unsigned char  u8Func;
    unsigned char *str = buf;
    unsigned char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf((char *)str, end - str, "== SCL FUNC SHOW ==\n");
    str += CamOsSnprintf((char *)str, end - str, "ECHO        EN/DIS\n");
    for (u8Func = 0; u8Func < E_HAL_SCL_FUNC_NUM; u8Func++)
    {
        str += CamOsSnprintf((char *)str, end - str, "(%13s)    [%hhd]\n", PARSING_SCL_FUNC(u8Func), gbFunc[u8Func]);
    }

    return (str - buf);
}

void DrvSclDebugFuncEnable(unsigned char *ps8FuncType, unsigned char bEnable)
{
    HalSclFuncType_e enFuncType;

    enFuncType = HalSclDebugFuncParser(ps8FuncType);

    if (enFuncType >= E_HAL_SCL_FUNC_NUM)
    {
        SCL_ERR("[%s] [%s @ %d] No this type\n", "DRV_SCL_DBG", __FUNCTION__, 660);
    }
    else
    {
        gbFunc[enFuncType] = bEnable;
        HalSclDebugFuncExec(enFuncType, bEnable);
    }
}

void DrvSclDebugSetFclk1ClockRate(unsigned int u32SclFclk)
{
    HalSclHwSetFclk1Clock(u32SclFclk);
}

unsigned int DrvSclDebugGetDefaultFclk1Clock(unsigned int u32IsOD, unsigned int *pu32DefClkIdx)
{
    return HalSclHwGetDefaultFclk1Clock(u32IsOD, pu32DefClkIdx);
}

unsigned int DrvSclDebugGetFclk1ClockRateByIdx(unsigned int u32ClkIdx)
{
    return HalSclHwGetFclk1ClockRateByIdx(u32ClkIdx);
}

unsigned int DrvSclDebugGetSupportFclk1ClockNum(void)
{
    return HalSclHwGetSupportFclk1ClockNum();
}

void DrvSclDebugShowAllFclk1Clock(void)
{
    HalSclHwShowAllFclk1Clock();
}

void DrvSclDebugInit(void)
{
    m_u8DebugInst    = DRV_SCLDEBUG_INST_ALL;
    m_u8DebugIrqType = 0;
}

void DrvSclDebugSetDbgInst(unsigned char u8Inst)
{
    SCL_ERR("[%s] [%s @ %d] Set Debug Inst [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 700, u8Inst);
    m_u8DebugInst = u8Inst;
}

void DrvSclDebugSetDbgIrqType(unsigned char u8IrqType)
{
    SCL_ERR("[%s] [%s @ %d] Set Debug Irq Type [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 706, u8IrqType);
    m_u8DebugIrqType = u8IrqType;
}
