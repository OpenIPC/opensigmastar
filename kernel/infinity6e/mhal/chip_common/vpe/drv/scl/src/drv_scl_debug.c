#include <linux/kernel.h>
#include <linux/module.h>
#include "../../../hal/common/inc/hal_scl_common_all.h"
#include "../inc/linux/drv_scl_os.h"
#include "../inc/scl_dbg.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../hal/infinity6e/scl/inc/hal_scl_st.h"
#include "../inc/drv_scl_ctx.h"
#include "../inc/drv_scl_debug.h"
#include "../inc/drv_scl_irq_st.h"
#include "../../../../../include/vpe/mhal_vpe.h"
#include "cam_os_wrapper.h"
#include "../inc/drv_scl_irq.h"
#include "../../../hal/common/inc/hal_scl_debug.h"

#define DRV_SCLDEBUG_INST_MAX      4
#define DRV_SCLDEBUG_INST_ALL      0xFF
#define DRV_SCLDEBUG_DBG_LEVEL_NUM 9

#define SCL_ERR(_fmt, _args...) CamOsPrintf(KERN_WARNING "\033[1;31m" _fmt "\033[m", ##_args)

#define PARSING_SCL_IRQ_TYPE(x) ((x) >= E_HAL_SCL_IRQ_TYPE ? "NOT SUPPORT IRQ" : (x) == E_HAL_SCL_IRQ_RT ? "RT" : "M2M")

#define PARSING_SCL_INST(x) \
    ((x) == 0 ? "MAIN" \
     : (x) == 1 ? "SUB" \
     : "UNKNOWN")

#define PARSING_SCL_INPUT_MODE(x) \
    ((x) == E_HAL_SCL_INPUT_MODE_REAL_TIME ? "INPUT_MODE_REAL_TIME" \
     : (x) == E_HAL_SCL_INPUT_MODE_RDMA ? "INPUT_MODE_RDMA " \
     : "UNKNOWN")

#define PARSING_SCL_TOP_INPUT_MODE(x) \
    ((x) == 0 ? "INVALID" \
     : (x) == 1 ? "FRAMEBUF_DVR" \
     : (x) == 2 ? "FRAMEBUF_CAM" \
     : (x) == 3 ? "REALTIME_CAM" \
     : "UNKNOWN")

#define PARSING_SCL_PORT(x)                       \
    ((x) >= E_HAL_DMA_PORT_MAX       ? "NOT SUPPORT PORT" \
     : (x) == E_HAL_SCL_OUTPUT_PORT0 ? "PORT0"            \
     : (x) == E_HAL_SCL_OUTPUT_PORT1 ? "PORT1"            \
     : (x) == E_HAL_SCL_OUTPUT_PORT2 ? "PORT2"            \
                                     : "INPUTPORT")

#define PARSING_SCL_IPMUX(x) \
    ((x) == E_HAL_SCL_IP_MUX_ISP ? "ISP" \
     : (x) == E_HAL_SCL_IP_MUX_HVSP ? "HVSP" \
     : (x) == E_HAL_SCL_IP_MUX_PAT_TGEN ? "PAT_TGEN" \
     : (x) == E_HAL_SCL_IP_MUX_RDMA ? "RDMA" \
     : "UNKNOWN")

#define PARSING_SCL_DMA_COLOR(x) \
    ((x) == 0 ? "DMA YUYV422" \
     : (x) == 1 ? "DMA YVYU422" \
     : (x) == 2 ? "DMA NV12" \
     : (x) == 3 ? "DMA NV21" \
     : (x) == 4 ? "DMA YCSep422" \
     : (x) == 5 ? "DMA YUVSep422" \
     : (x) == 6 ? "DMA YUVSep420" \
     : (x) == 7 ? "DMA ARGB" \
     : (x) == 8 ? "DMA ABGR" \
     : (x) == 9 ? "DMA RGBA" \
     : (x) == 10 ? "DMA BGRA" \
     : "UNKNOWN")

#define PARSING_SCL_WDMA_TYPE(x) \
    ((x) == 0 ? "NORMAL" \
     : (x) == 1 ? "DUAL" \
     : (x) == 2 ? "RING" \
     : (x) == 3 ? "IMI" \
     : (x) == 4 ? "EMI" \
     : (x) == 5 ? "REMI" \
     : (x) == 6 ? "LOW" \
     : "UNKNOWN")

#define PARSING_SCL_ROTATION(x) \
    ((x) == 0 ? "OFF" \
     : (x) == 1 ? "90" \
     : (x) == 2 ? "180" \
     : (x) == 3 ? "270" \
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
extern unsigned char gbFunc[E_HAL_SCL_FUNC_NUM];

unsigned char DrvSclCtxSetUnlockConfig(DrvSclCtxIdType_e enCtxId);

static void _DrvSclDebugSetPatgenCfg(DrvSclCtxConfig_t *pstCtx, DrvSclDebugPatgen_t *pstPtGenCfg);
static void _DrvSclDebugRegShowInst(unsigned char u8Inst, long unsigned int u32RegAddr, unsigned char bAllBank);
static void _DrvSclDebugRegStoreInst(DrvSclDebugCmdReg_t *pstDebugCmdCfg);
static void _DrvSclDebugDumpInquireShowInst(unsigned char u8Inst);
static char *_DrvSclDebugInstStatisticShowInst(char *str, char *end, unsigned char u8Inst);
static long unsigned int _DrvSclDebugProcShowInst(char *buf, unsigned char u8Inst);
void DrvSclDebugDumpHvspSramData(char *pHvspMod, char *pHvspId);
void DrvSclDebugSetPatgen(DrvSclDebugPatgen_t *pstDebugPtgenCfg);
void DrvSclDebugSetPatgenEx(const char *buf);
long unsigned int DrvSclDebugRegShow(long unsigned int u32RegAddr, short unsigned int *pu16RegVal, unsigned char bAllbank);
void DrvSclDebugDumpInquireShow(void);
char *DrvSclDebugInstStatisticShow(char *str, char *end);
long unsigned int DrvSclDebugProcShow(char *buf);
long unsigned int DrvSclDebugStatisticShow(char *buf);
long unsigned int DrvSclDebugGetMsgDbgLevel(char *buf);
void DrvSclDebugSetMsgDbgLevel(char *ps8DbgType, long unsigned int u32Level);
long unsigned int DrvSclDebugFuncShow(char *buf);
void DrvSclDebugFuncEnable(char *ps8FuncType, unsigned char bEnable);
void DrvSclDebugSetReg(DrvSclDebugCmdReg_t *pstDebugCmdCfg);
void DrvSclDebugSetFclk1ClockRate(long unsigned int u32SclFclk);
long unsigned int DrvSclDebugGetDefaultFclk1Clock(long unsigned int u32IsOD, long unsigned int *pu32DefClkIdx);
long unsigned int DrvSclDebugGetFclk1ClockRateByIdx(long unsigned int u32ClkIdx);
long unsigned int DrvSclDebugGetSupportFclk1ClockNum(void);
void DrvSclDebugShowAllFclk1Clock(void);
void DrvSclDebugInit(void);
void DrvSclDebugSetDbgInst(unsigned char u8Inst);
void DrvSclDebugSetDbgIrqType(unsigned char u8IrqType);

static unsigned char m_u8DebugInst;

static unsigned char m_u8DebugIrqType;

static void _DrvSclDebugSetPatgenCfg(DrvSclCtxConfig_t *pstCtx, DrvSclDebugPatgen_t *pstPtGenCfg)
{
    void *pvVar1;
    HalSetInputConfig_t stInputCfg;

    pvVar1 = (pstCtx->stCtx).pvSclMhalCtx;
    if (pvVar1 != NULL)
    {
        stInputCfg.enPortIPMux = (pstPtGenCfg->bEn != 0) ? E_HAL_SCL_IP_MUX_PAT_TGEN : E_HAL_SCL_IP_MUX_ISP;
        stInputCfg.enCompress = (pstPtGenCfg->enType == E_DRV_SCLDEBUG_PATGEN_DYNAMIC) ? E_HAL_COMPRESS_MODE_LINE : E_HAL_COMPRESS_MODE_NONE;
        if (pstPtGenCfg->enTgen == E_DRV_SCLDEBUG_PATGEN_Independ)
            stInputCfg.enCompress = stInputCfg.enCompress | E_HAL_COMPRESS_MODE_SEG;
        stInputCfg.stSrcSizeCfg.u16Height = *(u16 *)((int)pvVar1 + 0x300);
        stInputCfg.stSrcSizeCfg.u16Width = *(u16 *)((int)pvVar1 + 0x2fe);
        HalSclHwSetPatGenConfig(&pstCtx->stCtx,&stInputCfg);
    }
}

static void _DrvSclDebugRegShowInst(unsigned char u8Inst, long unsigned int u32RegAddr, unsigned char bAllBank)
{
    DrvSclCtxConfig_t *pDVar1;

    pDVar1 = DrvSclCtxGetCtx(u8Inst);
    if ((pDVar1 != NULL) && (pDVar1->bUsed != 0))
    {
        DrvSclCtxSetLockConfig(pDVar1->enCtxId);
        CamOsPrintf("\0017[%s] Inst [%hhx] Bank [%lx] Allbank [%hhx]\n", __FUNCTION__, u8Inst, (u32RegAddr & 0xffffff) >> 8, bAllBank);
        DrvSclCtxDumpRegSetting(u32RegAddr,bAllBank,&pDVar1->stCtx);
        DrvSclCtxSetUnlockConfig(pDVar1->enCtxId);
        return;
    }
}

static void _DrvSclDebugRegStoreInst(DrvSclDebugCmdReg_t *pstDebugCmdCfg)
{
    DrvSclCtxConfig_t *pDVar1;

    pDVar1 = DrvSclCtxGetCtx((u16)pstDebugCmdCfg->u8Inst);
    if ((pDVar1 != NULL) && (pDVar1->bUsed != 0))
    {
        DrvSclCtxSetLockConfig(pDVar1->enCtxId);
        CamOsPrintf("\0017[%s] Inst [%hhx] Bank [%lx] Data [%hx] Mask [%hx]\n",__FUNCTION__,pstDebugCmdCfg->u8Inst, pstDebugCmdCfg->u32Addr,pstDebugCmdCfg->u16Data,pstDebugCmdCfg->u16Mask);
        HalSclSetRegisterForceByInst (&pDVar1->stCtx,pstDebugCmdCfg->u32Addr,pstDebugCmdCfg->u16Data, pstDebugCmdCfg->u16Mask);
        DrvSclCtxSetUnlockConfig(pDVar1->enCtxId);
        return;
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

static char *_DrvSclDebugInstStatisticShowInst(char *str, char *end, unsigned char u8Inst)
{
    DrvSclCtxConfig_t *  pstCtx;
    HalSclHwCtxConfig_t *pstHalHwCtx;
    HalVpeDmaPort_e      enHalPortId;

    pstCtx = DrvSclCtxGetCtx(u8Inst);
    if (pstCtx && pstCtx->bUsed)
    {
        pstHalHwCtx = (HalSclHwCtxConfig_t *)pstCtx->stCtx.pvSclHalHwCtx;
        str += CamOsSnprintf(str, end - str, "Inst                  [%hhu]\n", u8Inst);
        str += CamOsSnprintf(str, end - str, "Process Count         [%lu]\n", pstHalHwCtx->stSclInts.u32ProcessCount);
        str += CamOsSnprintf(str, end - str, "Process Fence         [%lu]\n", pstHalHwCtx->stSclInts.u32ProcessFence);
        str += CamOsSnprintf(str, end - str, "Reset Count           [%lu]\n", pstHalHwCtx->stSclInts.u32ResetCount);
        for (enHalPortId = E_HAL_SCL_OUTPUT_PORT0; enHalPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enHalPortId++)
        {
            str += CamOsSnprintf(str, end - str, "Port Type             [%s]\n", PARSING_SCL_PORT(enHalPortId));
            str += CamOsSnprintf(str, end - str, "Port Process Count    [%lu]\n", pstHalHwCtx->stSclInts.u32PortProcessCount[enHalPortId]);
            str += CamOsSnprintf(str, end - str, "Port Process TotalCnt [%lu]\n", pstHalHwCtx->stSclInts.u32PortProcessTotalCount[enHalPortId]);
            str += CamOsSnprintf(str, end - str, "Port Process Fps      [%lu.%lu]\n", pstHalHwCtx->stSclInts.u32PortFps[enHalPortId] / 10, pstHalHwCtx->stSclInts.u32PortFps[enHalPortId] % 10);
        }
    }
    return str;
}

static long unsigned int _DrvSclDebugProcShowInst(char *buf, unsigned char u8Inst)
{
    char *                 str = buf;
    char *                 end = buf + PAGE_SIZE;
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

        str += CamOsSnprintf(str, end - str, "======================== SCL PROC ========================\n");
        str += CamOsSnprintf(str, end - str, "Inst          [%hhu]\n", u8Inst);
        str += CamOsSnprintf(str, end - str, "Debug Inst    [%hhu]\n", m_u8DebugInst);
        str += CamOsSnprintf(str, end - str, "IRQ Type      [%s]\n", PARSING_SCL_IRQ_TYPE(pstHalHwCtx->enIRQType));
        str += CamOsSnprintf(str, end - str, "Inst Type     [%s]\n", PARSING_SCL_INST(pstMhalCtx->eInst));
        str += CamOsSnprintf(str, end - str, "InputMode     [%s]\n", PARSING_SCL_INPUT_MODE(pstMhalCtx->eInMode));
        str += CamOsSnprintf(str, end - str, "TopInputMode  [%s]\n", PARSING_SCL_TOP_INPUT_MODE(pstMhalCtx->enTopIn));
        str += CamOsSnprintf(str, end - str, "OutMode       [0x%lx]\n", pstMhalCtx->eOutMode);
        for (enHalPortId = E_HAL_SCL_OUTPUT_PORT0; enHalPortId < E_HAL_SCL_OUTPUT_PORT_NUM; enHalPortId++)
        {
            if (!pstHalHwCtx->stPortCfg[enHalPortId].bBind)
            {
                continue;
            }
            str += CamOsSnprintf(str, end - str, "----------------- Port Type [%s] ----------\n", PARSING_SCL_PORT(enHalPortId));
            str += CamOsSnprintf(str, end - str, "InputMux  [%s]\n", PARSING_SCL_IPMUX(pstHalHwCtx->stPortCfg[enHalPortId].enPortIPMux));
            str += CamOsSnprintf(str, end - str, "Input W   [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stSrcSizeCfg.u16Width);
            str += CamOsSnprintf(str, end - str, "Input H   [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stSrcSizeCfg.u16Height);
            str += CamOsSnprintf(str, end - str, "Rot Type  [%s]\n", PARSING_SCL_ROTATION(pstHalHwCtx->stPortCfg[enHalPortId].enRot));
            str += CamOsSnprintf(str, end - str, "In Bind   [%s]\n", PARSING_SCL_PORT(pstHalHwCtx->stPortCfg[enHalPortId].enInBind));
            str += CamOsSnprintf(str, end - str, "----------------- PreCrop -----------------\n");
            str += CamOsSnprintf(str, end - str, "CropEn    [%hhd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stPreCropCfg.bCropEn);
            str += CamOsSnprintf(str, end - str, "CropX     [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stPreCropCfg.stCropWin.u16X);
            str += CamOsSnprintf(str, end - str, "CropY     [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stPreCropCfg.stCropWin.u16Y);
            str += CamOsSnprintf(str, end - str, "CropOutW  [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stPreCropCfg.stCropWin.u16Width);
            str += CamOsSnprintf(str, end - str, "CropOutH  [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stPreCropCfg.stCropWin.u16Height);
            str += CamOsSnprintf(str, end - str, "----------------- HVSP --------------------\n");
            str += CamOsSnprintf(str, end - str, "OutputW   [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stHvspOutputSizeCfg.u16Width);
            str += CamOsSnprintf(str, end - str, "OutputH   [%hd]\n", pstHalHwCtx->stPortCfg[enHalPortId].stHvspOutputSizeCfg.u16Height);
            str += CamOsSnprintf(str, end - str, "H Table   [%hhx]\n", pstHalHwCtx->stPortCfg[enHalPortId].u8HvspTbl & 0x1);
            str += CamOsSnprintf(str, end - str, "V Table   [%hhx]\n", (pstHalHwCtx->stPortCfg[enHalPortId].u8HvspTbl & 0x3) >> 1);
            str += CamOsSnprintf(str, end - str, "----------------- DMA ---------------------\n");
            str += CamOsSnprintf(str, end - str, "DMA En    [%hhd]\n", pstHalHwCtx->stPortCfg[enHalPortId].bDmaEn);
            str += CamOsSnprintf(str, end - str, "DMA Fmt   [%s]\n", PARSING_SCL_DMA_COLOR(pstHalHwCtx->stPortCfg[enHalPortId].enPortFormat));
            str += CamOsSnprintf(str, end - str, "DMA BufY Addr [%llx]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDmaBufCfg.u64PhyAddr[0]);
            str += CamOsSnprintf(str, end - str, "DMA BufC Addr [%llx]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDmaBufCfg.u64PhyAddr[1]);
            str += CamOsSnprintf(str, end - str, "DMA BufV Addr [%llx]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDmaBufCfg.u64PhyAddr[2]);
            str += CamOsSnprintf(str, end - str, "DMA StrideY   [%lu]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDmaBufCfg.u32Stride[0]);
            str += CamOsSnprintf(str, end - str, "DMA StrideC   [%lu]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDmaBufCfg.u32Stride[1]);
            str += CamOsSnprintf(str, end - str, "DMA StrideV   [%lu]\n", pstHalHwCtx->stPortCfg[enHalPortId].stDmaBufCfg.u32Stride[2]);
            str += CamOsSnprintf(str, end - str, "DMA Mirror    [%hhu]\n", pstHalHwCtx->stPortCfg[enHalPortId].bMirror);
            str += CamOsSnprintf(str, end - str, "DMA Flip      [%hhu]\n", pstHalHwCtx->stPortCfg[enHalPortId].bFlip);
            str += CamOsSnprintf(str, end - str, "DMA Type      [%s]\n", PARSING_SCL_WDMA_TYPE(pstHalHwCtx->stPortCfg[enHalPortId].enWdmaType));
        }
        str += CamOsSnprintf(str, end - str, "======================== SCL PROC END ========================\n");
        DrvSclCtxSetUnlockConfig(pstCtx->enCtxId);
    }
    return str - buf;
}

void DrvSclDebugDumpHvspSramData(char *pHvspMod, char *pHvspId)
{
    int iVar1;
    u32 uVar2;

    iVar1 = DrvSclOsStrcmp(pHvspMod,"up");
    if (iVar1 != 0)
        DrvSclOsStrcmp(pHvspMod,"down");
    uVar2 = (iVar1 == 0);
    iVar1 = DrvSclOsStrcmp(pHvspId,"hvsp0");
    if (iVar1 != 0)
    {
        iVar1 = DrvSclOsStrcmp(pHvspId,"hvsp1");
        if (iVar1 == 0)
        {
            iVar1 = 1;
            goto LAB_00017200;
        }
        iVar1 = DrvSclOsStrcmp(pHvspId,"hvsp2");
        if (iVar1 == 0)
        {
            iVar1 = 2;
            goto LAB_00017200;
        }
        iVar1 = DrvSclOsStrcmp(pHvspId,"hvsp3");
        if (((iVar1 == 0) || (iVar1 = DrvSclOsStrcmp(pHvspId,"hvsp4"), iVar1 == 0)) || (iVar1 = DrvSclOsStrcmp(pHvspId,"hvsp5"), iVar1 == 0))
        {
            CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] Fail Hvsp Id\n\033[m", "DRV_SCL_DBG", __FUNCTION__, 0x10c);
            return;
        }
    }
    iVar1 = 0;
LAB_00017200:
    gbSram[iVar1] = uVar2;
    gbSram[iVar1 + 3] = uVar2 | 0x10;
    gbForceSram[iVar1] = 1;
    gbForceSram[iVar1 + 3] = 1;
}

void DrvSclDebugSetPatgen(DrvSclDebugPatgen_t *pstDebugPtgenCfg)
{
    DrvSclCtxConfig_t *pstCtx;
    unsigned char      u8Inst;

    if (pstDebugPtgenCfg->enGroup != E_DRV_SCLDEBUG_PATGEN_ALL && m_u8DebugInst != DRV_SCLDEBUG_INST_ALL)
    {
        pstCtx = DrvSclCtxGetCtx(m_u8DebugInst);
        _DrvSclDebugSetPatgenCfg(pstCtx, pstDebugPtgenCfg);
    }
    else
    {
        for (u8Inst = 0; u8Inst < DRV_SCLDEBUG_INST_MAX; u8Inst++)
        {
            pstCtx = DrvSclCtxGetCtx(u8Inst);
            _DrvSclDebugSetPatgenCfg(pstCtx, pstDebugPtgenCfg);
        }
    }
}

void DrvSclDebugSetPatgenEx(const char *buf)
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
        SCL_ERR("[%s] [%s @ %d] ptgen all close, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 309, *str);
    }
    else if (*str == '1')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_ALL;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_STATIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen all static, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 318, *str);
    }
    else if (*str == '2')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_ALL;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen all dynamic, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 327, *str);
    }
    else if (*str == '3')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_INST;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_STATIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen inst static, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 336, *str);
    }
    else if (*str == '4')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_INST;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen inst dynamic, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 345, *str);
    }
    else if (*str == '5')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_ALL;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Independ;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen all dynamic by sclself, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 354, *str);
    }
    else if (*str == '6')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_INST;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Independ;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen inst dynamic by sclself, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 363, *str);
    }
}

long unsigned int DrvSclDebugRegShow(long unsigned int u32RegAddr, short unsigned int *pu16RegVal, unsigned char bAllbank)
{
    int iVar1;
    int iVar2;

    if (m_u8DebugInst == 0xff)
    {
        iVar1 = 0;
        do
        {
            iVar2 = iVar1 + 1;
            _DrvSclDebugRegShowInst((u8)iVar1,u32RegAddr,bAllbank);
            iVar1 = iVar2;
        } while (iVar2 != 4);
    }
    else if (m_u8DebugInst < 4)
    {
        _DrvSclDebugRegShowInst(m_u8DebugInst,u32RegAddr,bAllbank);
    }
    return 0;
}

void DrvSclDebugDumpInquireShow(void)
{
    unsigned char u8Inst;

    if (m_u8DebugInst == DRV_SCLDEBUG_INST_ALL)
    {
        for (u8Inst = 0; u8Inst < DRV_SCLDEBUG_INST_MAX; u8Inst++)
            _DrvSclDebugDumpInquireShowInst(u8Inst);
    }
    else if (m_u8DebugInst < DRV_SCLDEBUG_INST_MAX)
        _DrvSclDebugDumpInquireShowInst(m_u8DebugInst);
}

char *DrvSclDebugInstStatisticShow(char *str, char *end)
{
    int iVar2;

    if (m_u8DebugInst == 0xff)
    {
        for (iVar2 = 0; iVar2 < 4; iVar2++)
            str = _DrvSclDebugInstStatisticShowInst(str,end,iVar2);
    }
    else if (m_u8DebugInst < 4)
        return _DrvSclDebugInstStatisticShowInst(str,end,m_u8DebugInst);
    return str;
}

long unsigned int DrvSclDebugProcShow(char *buf)
{
    u8 u8Inst;
    DrvSclCtxConfig_t *pDVar1;
    int iVar2;
    unsigned long uVar3;
    u32 uVar4;
    int iVar5;
    char *pcVar6;
    char *pcVar7;
    int iVar8;
    unsigned long uVar9;
    u32 *puVar10;
    void *pvVar11;
    u32 uVar12;

    uVar4 = (u32)m_u8DebugInst;
    if (uVar4 == 0xff)
    {
        iVar8 = 0;
        uVar9 = 0;
        do
        {
            u8Inst = (u8)iVar8;
            iVar8 = iVar8 + 1;
            uVar3 = _DrvSclDebugProcShowInst(buf,u8Inst);
            uVar9 = uVar9 + uVar3;
        } while (iVar8 != 4);
    }
    else
    {
        if (uVar4 < 4)
        {
            pcVar6 = buf;
            uVar12 = uVar4;
            pDVar1 = DrvSclCtxGetCtx((u16)m_u8DebugInst);
            pcVar7 = buf;
            if ((pDVar1 != NULL) && (pDVar1->bUsed != 0))
            {
                DrvSclCtxSetLockConfig(pDVar1->enCtxId);
                pvVar11 = (pDVar1->stCtx).pvSclMhalCtx;
                puVar10 = (pDVar1->stCtx).pvSclHalHwCtx;
                iVar8 = CamOsSnprintf(buf,0x1000, "======================== SCL PROC ========================\n");
                iVar2 = CamOsSnprintf(buf + iVar8,0x1000 - iVar8,"Inst          [%hhu]\n",uVar4);
                pcVar7 = buf + iVar8 + iVar2;
                iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"Debug Inst    [%hhu]\n", m_u8DebugInst);
                pcVar7 = pcVar7 + iVar8;
                if ((u32)puVar10[0xf0] < 2)
                {
                    pcVar6 = "RT";
                    if (puVar10[0xf0] != 0)
                    {
                        pcVar6 = "M2M";
                    }
                }
                else
                {
                    pcVar6 = "NOT SUPPORT IRQ";
                }
                iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"IRQ Type      [%s]\n",pcVar6);
                pcVar7 = pcVar7 + iVar8;
                if (*(int *)((int)pvVar11 + 0x368) == 0)
                {
                    pcVar6 = "MAIN";
                }
                else
                {
                    pcVar6 = "SUB";
                    if (*(int *)((int)pvVar11 + 0x368) != 1)
                    {
                        pcVar6 = "UNKNOWN";
                    }
                }
                iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"Inst Type     [%s]\n",pcVar6);
                pcVar7 = pcVar7 + iVar8;
                if (*(int *)((int)pvVar11 + 0x370) == 0)
                {
                    pcVar6 = "INPUT_MODE_REAL_TIME";
                }
                else
                {
                    pcVar6 = "INPUT_MODE_RDMA ";
                    if (*(int *)((int)pvVar11 + 0x370) != 1)
                    {
                        pcVar6 = "UNKNOWN";
                    }
                }
                iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"InputMode     [%s]\n",pcVar6);
                iVar2 = *(int *)((int)pvVar11 + 0x36c);
                pcVar7 = pcVar7 + iVar8;
                if (iVar2 == 0)
                {
                    pcVar6 = "INVALID";
                }
                else if (iVar2 == 1)
                {
                    pcVar6 = "FRAMEBUF_DVR";
                }
                else if (iVar2 == 2)
                {
                    pcVar6 = "FRAMEBUF_CAM";
                }
                else
                {
                    pcVar6 = "REALTIME_CAM";
                    if (iVar2 != 3)
                    {
                        pcVar6 = "UNKNOWN";
                    }
                }
                iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"TopInputMode  [%s]\n",pcVar6);
                pcVar7 = pcVar7 + iVar8;
                iVar2 = 0;
                iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"OutMode       [0x%lx]\n", *(u32 *)((int)pvVar11 + 0x374));
                pcVar7 = pcVar7 + iVar8;
                do
                {
                    if (*(s8 *)((int)puVar10 + 0xe9) != 0)
                    {
                        if (iVar2 == 0)
                        {
                            pcVar6 = "PORT0";
                        }
                        else
                        {
                            pcVar6 = "PORT1";
                            if (iVar2 != 1)
                            {
                                pcVar6 = "PORT2";
                            }
                        }
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7), "----------------- Port Type [%s] ----------\n",pcVar6);
                        iVar5 = puVar10[0x35];
                        pcVar7 = pcVar7 + iVar8;
                        if (iVar5 == 0)
                        {
                            pcVar6 = "ISP";
                        }
                        else if (iVar5 == 1)
                        {
                            pcVar6 = "HVSP";
                        }
                        else if (iVar5 == 2)
                        {
                            pcVar6 = "PAT_TGEN";
                        }
                        else
                        {
                            pcVar6 = "RDMA";
                            if (iVar5 != 3)
                            {
                                pcVar6 = "UNKNOWN";
                            }
                        }
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"InputMux  [%s]\n",pcVar6);
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"Input W   [%hd]\n", *(u16 *)(puVar10 + 0x30));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"Input H   [%hd]\n", *(u16 *)((int)puVar10 + 0xc2));
                        iVar5 = puVar10[0x38];
                        pcVar7 = pcVar7 + iVar8;
                        if (iVar5 == 0)
                        {
                            pcVar6 = "OFF";
                        }
                        else if (iVar5 == 1)
                        {
                            pcVar6 = "90";
                        }
                        else if (iVar5 == 2)
                        {
                            pcVar6 = "180";
                        }
                        else
                        {
                            pcVar6 = "270";
                            if (iVar5 != 3)
                            {
                                pcVar6 = "UNKNOWN";
                            }
                        }
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"Rot Type  [%s]\n",pcVar6);
                        uVar4 = puVar10[0x36];
                        pcVar7 = pcVar7 + iVar8;
                        if (uVar4 < 4)
                        {
                            if (uVar4 == 0)
                            {
                                pcVar6 = "PORT0";
                            }
                            else if (uVar4 == 1)
                            {
                                pcVar6 = "PORT1";
                            }
                            else
                            {
                                pcVar6 = "PORT2";
                                if (uVar4 != 2)
                                {
                                    pcVar6 = "INPUTPORT";
                                }
                            }
                        }
                        else
                        {
                            pcVar6 = "NOT SUPPORT PORT";
                        }
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"In Bind   [%s]\n",pcVar6);
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7), "----------------- PreCrop -----------------\n");
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"CropEn    [%hhd]\n", *(u8 *)(puVar10 + 0x2a));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"CropX     [%hd]\n", *(u16 *)((int)puVar10 + 0xaa));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"CropY     [%hd]\n", *(u16 *)(puVar10 + 0x2b));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"CropOutW  [%hd]\n", *(u16 *)((int)puVar10 + 0xae));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"CropOutH  [%hd]\n", *(u16 *)(puVar10 + 0x2c));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7), "----------------- HVSP --------------------\n");
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"OutputW   [%hd]\n", *(u16 *)(puVar10 + 0x32));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"OutputH   [%hd]\n", *(u16 *)((int)puVar10 + 0xca));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"H Table   [%hhx]\n", *(u8 *)(puVar10 + 0x39) & 1);
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"V Table   [%hhx]\n", (*(u8 *)(puVar10 + 0x39) & 3) >> 1);
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7), "----------------- DMA ---------------------\n");
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA En    [%hhd]\n", *(u8 *)((int)puVar10 + 0xe7));
                        iVar5 = puVar10[0x33];
                        pcVar7 = pcVar7 + iVar8;
                        if (iVar5 == 0)
                        {
                            pcVar6 = "DMA YUYV422";
                        }
                        else if (iVar5 == 1)
                        {
                            pcVar6 = "DMA YVYU422";
                        }
                        else if (iVar5 == 2)
                        {
                            pcVar6 = "DMA NV12";
                        }
                        else if (iVar5 == 3)
                        {
                            pcVar6 = "DMA NV21";
                        }
                        else if (iVar5 == 4)
                        {
                            pcVar6 = "DMA YCSep422";
                        }
                        else if (iVar5 == 5)
                        {
                            pcVar6 = "DMA YUVSep422";
                        }
                        else if (iVar5 == 6)
                        {
                            pcVar6 = "DMA YUVSep420";
                        }
                        else if (iVar5 == 7)
                        {
                            pcVar6 = "DMA ARGB";
                        }
                        else if (iVar5 == 8)
                        {
                            pcVar6 = "DMA ABGR";
                        }
                        else if (iVar5 == 9)
                        {
                            pcVar6 = "DMA RGBA";
                        }
                        else
                        {
                            pcVar6 = "DMA BGRA";
                            if (iVar5 != 10)
                            {
                                pcVar6 = "UNKNOWN";
                            }
                        }
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA Fmt   [%s]\n",pcVar6);
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA BufY Addr [%llx]\n", *(u64 *)puVar10);
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA BufC Addr [%llx]\n", *(u64 *)(puVar10 + 2));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA BufV Addr [%llx]\n", *(u64 *)(puVar10 + 4));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA StrideY   [%lu]\n", puVar10[6]);
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA StrideC   [%lu]\n", puVar10[7]);
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA StrideV   [%lu]\n", puVar10[8]);
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA Mirror    [%hhu]\n", *(u8 *)((int)puVar10 + 0xe5));
                        pcVar7 = pcVar7 + iVar8;
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA Flip      [%hhu]\n", *(u8 *)((int)puVar10 + 0xe6));
                        iVar5 = puVar10[0x34];
                        pcVar7 = pcVar7 + iVar8;
                        if (iVar5 == 0)
                        {
                            pcVar6 = "NORMAL";
                        }
                        else if (iVar5 == 1)
                        {
                            pcVar6 = "DUAL";
                        }
                        else if (iVar5 == 2)
                        {
                            pcVar6 = "RING";
                        }
                        else if (iVar5 == 3)
                        {
                            pcVar6 = "IMI";
                        }
                        else if (iVar5 == 4)
                        {
                            pcVar6 = "EMI";
                        }
                        else if (iVar5 == 5)
                        {
                            pcVar6 = "REMI";
                        }
                        else
                        {
                            pcVar6 = "LOW";
                            if (iVar5 != 6)
                            {
                                pcVar6 = "UNKNOWN";
                            }
                        }
                        iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7),"DMA Type      [%s]\n",pcVar6) ;
                        pcVar7 = pcVar7 + iVar8;
                    }
                    iVar2 = iVar2 + 1;
                    puVar10 = puVar10 + 0x3c;
                } while (iVar2 != 3);
                iVar8 = CamOsSnprintf(pcVar7,buf + (0x1000 - (int)pcVar7), "======================== SCL PROC END ========================\n");
                DrvSclCtxSetUnlockConfig(pDVar1->enCtxId);
                pcVar7 = pcVar7 + iVar8;
            }
            return (int)pcVar7 - (int)buf;
        }
        uVar9 = 0;
    }
    return uVar9;
}

long unsigned int DrvSclDebugStatisticShow(char *buf)
{
    u16 uVar1;
    DrvSclIrqStatistic_t *pDVar2;
    int iVar3;
    unsigned long uVar5;
    char *pcVar6;
    char *end;
    u8 *puVar7;
    HalVpeDmaPort_e enPortId;
    DrvSclIrqProcessHistType_e DVar8;
    DrvSclIrqProcessHistType_e DVar9;
    char *pcVar10;
    unsigned long *puVar11;
    unsigned long local_30;
    unsigned long local_2c;

    end = buf + 0x1000;
    local_30 = 0;
    local_2c = 0;
    pDVar2 = DrvSclIrqGetSclInts(((HalSclIrqEnableType_e)m_u8DebugIrqType));
    iVar3 = CamOsSnprintf(buf, 0x1000, "======================== [%s] ========================\n", __FUNCTION__);
    pcVar10 = buf + iVar3 + CamOsSnprintf(buf + iVar3, 0x1000 - iVar3, "---------------- ISR Statistic ----------------\n");
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Isr Type          [%lu]\n", ((HalSclIrqEnableType_e)m_u8DebugIrqType));
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "AFF Count         [%lu]\n", pDVar2->u32AffCount);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Vsync Count       [%lu]\n", pDVar2->u32VsyncCount);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "ISP Done Count    [%lu]\n", pDVar2->u32ISPDoneCount);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Scl Done Count    [%lu]\n", pDVar2->u32SCLDoneCount);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "SCL Active Time   [%lu] (us)\n", pDVar2->u32ActiveTime);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "ISP Active Time   [%lu] (us)\n", pDVar2->u32ISPTime);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Blanking Time     [%lu] (us)\n", pDVar2->u32BlankingTime);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Process Diff Time [%lu] (us)\n", pDVar2->u32ProcessDiffTime);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Process Diff Done Time [%lu] (us)\n", pDVar2->u32ProcessDiffDoneTime);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "DMA Err Count     [%hu]\n", pDVar2->u16ErrorCount);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Fake Err Count    [%hu]\n", pDVar2->u16FakeErrorCount);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "In Process Count  [%hu]\n", pDVar2->u16InProcessCnt);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Process Fence     [%hu]\n", pDVar2->u16ProcessFence);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Process Late not Drop Count [%hhu]\n", pDVar2->u8ProcessLateCnt);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Process Late and Drop Count [%hhu]\n", pDVar2->u8ProcessDropCnt);
    pcVar10 = pcVar10 + iVar3;
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "---------------- Port Statistic -------------------\n");
    pcVar10 = pcVar10 + iVar3;
    puVar7 = pDVar2->u8Act;
    puVar11 = pDVar2->u32LineDoneCount;
    for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_SCL_INPUT_PORT; enPortId += E_HAL_SCL_OUTPUT_PORT1)
    {
        if (enPortId != E_HAL_SCL_OUTPUT_PORT0)
        {
            pcVar6 = "PORT1";
            if (enPortId != E_HAL_SCL_OUTPUT_PORT1)
                pcVar6 = "PORT2";
        }
        else
            pcVar6 = "PORT0";
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Port Name     [%s]\n", pcVar6);
        pcVar10 = pcVar10 + iVar3;
        uVar1 = HalSclDebugGetCropH(enPortId);
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "PreCropW      [%hd]\n", uVar1);
        pcVar10 = pcVar10 + iVar3;
        uVar1 = HalSclDebugGetCropV(enPortId);
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "PreCropH      [%hd]\n", uVar1);
        pcVar10 = pcVar10 + iVar3;
        uVar1 = HalSclDebugGetDmaV(enPortId);
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "DmaVCnt       [%hd]\n", uVar1);
        pcVar10 = pcVar10 + iVar3;
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Line Done Cnt [%lu]\n", *puVar11);
        pcVar10 = pcVar10 + iVar3;
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Port Done Cnt [%lu]\n", puVar11[4]);
        pcVar10 = pcVar10 + iVar3;
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Active Addr   [%lx]\n", puVar11[9]);
        pcVar10 = pcVar10 + iVar3;
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Active Status [%hhu]\n", *puVar7);
        pcVar10 = pcVar10 + iVar3;
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Queue R Cnt   [%lu]\n", puVar11[0x14]);
        pcVar10 = pcVar10 + iVar3;
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Queue W Cnt   [%lu]\n", puVar11[0x18]);
        pcVar10 = pcVar10 + iVar3;
        DrvSclIrqGetFps(((HalSclIrqEnableType_e)m_u8DebugIrqType),enPortId,1,&local_30,&local_2c);
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Hw Fps        [%lu.%lu]\n", local_30, local_2c);
        pcVar10 = pcVar10 + iVar3;
        DrvSclIrqGetFps(((HalSclIrqEnableType_e)m_u8DebugIrqType),enPortId,0,&local_30,&local_2c);
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "Process Fps   [%lu.%lu]\n", local_30, local_2c);
        pcVar10 = pcVar10 + iVar3;
        puVar7 = puVar7 + 1;
        puVar11 = puVar11 + 1;
    }
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "---------------- Inst Statistic -------------------\n");
    pcVar10 = DrvSclDebugInstStatisticShow(pcVar10 + iVar3,end);
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "---------------- Process Diff Time ----------------\n");
    pcVar10 = pcVar10 + iVar3;
    DVar9 = E_DRV_SCLIRQ_Process_Hist_10;
    do
    {
        DVar8 = DVar9 + E_DRV_SCLIRQ_Process_Hist_20;
        uVar5 = DrvSclIrqGetProcessHist(((HalSclIrqEnableType_e)m_u8DebugIrqType),DVar9);
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "%03ld ~ %03ld ms Count [%lu]\n", DVar9 * 10, DVar9 * 10 + 10, uVar5);
        pcVar10 = pcVar10 + iVar3;
        DVar9 = DVar8;
    } while (DVar8 != E_DRV_SCLIRQ_Process_Hist_MAX);
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "---------------- Process Diff Done Time -----------\n");
    pcVar10 = pcVar10 + iVar3;
    for (DVar9 = E_DRV_SCLIRQ_Process_Hist_10; DVar9 < E_DRV_SCLIRQ_Process_Hist_MAX; DVar9 += E_DRV_SCLIRQ_Process_Hist_20)
    {
        uVar5 = DrvSclIrqGetProcessDiffDoneHist(((HalSclIrqEnableType_e)m_u8DebugIrqType),DVar9);
        iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "%03ld ~ %03ld ms Count [%lu]\n", DVar9 * 10, DVar9 * 10 + 10, uVar5);
        pcVar10 = pcVar10 + iVar3;
    }
    iVar3 = CamOsSnprintf(pcVar10, (int)end - (int)pcVar10, "======================== SCL INTS ========================\n");
    return (unsigned long)(pcVar10 + (iVar3 - (int)buf));
}

long unsigned int DrvSclDebugGetMsgDbgLevel(char *buf)
{
    int iVar1;
    char *pcVar3;

    iVar1 = CamOsSnprintf(buf, 0x1000, "======================== SCL Debug Message Level ========================\n");
    pcVar3 = buf + iVar1 + CamOsSnprintf(buf + iVar1, 0x1000 - iVar1, "CONFIG            ECHO        STATUS\n");
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "MODULE_CONFIG     (module)    [0x%x]\n", gbDbgMessageLv[0]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "CTX_CONFIG        (ctx)       [0x%x]\n", gbDbgMessageLv[1]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "VPESCL_CONFIG     (vpescl)    [0x%x]\n", gbDbgMessageLv[2]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "VPEIQ_CONFIG      (vpeiq)     [0x%x]\n", gbDbgMessageLv[3]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "VPEISP_CONFIG     (vpeisp)    [0x%x]\n", gbDbgMessageLv[4]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "DRVSCLIRQ_CONFIG  (irq)       [0x%x]\n", gbDbgMessageLv[5]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "PRIORITY_CONFIG   (prio)      [0x%x]\n", gbDbgMessageLv[6]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "UTILITY_CONFIG    (util)      [0x%x]\n", gbDbgMessageLv[7]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "HAL_IF_CONFIG     (halif)     [0x%x]\n", gbDbgMessageLv[8]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "DUMP_INQUIRE      (info)      ByInst\n");
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "ALL Reset         (reset)           \n");
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, buf + (0x1000 - (int)pcVar3), "======================== SCL Debug Message Level ========================\n");
    return (unsigned long)(pcVar3 + (iVar1 - (int)buf));
}

void DrvSclDebugSetMsgDbgLevel(char *ps8DbgType, long unsigned int u32Level)
{
    if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"reset") == 0)
    {
        unsigned char i;

        for (i = 0; i < DRV_SCLDEBUG_DBG_LEVEL_NUM; i++)
        {
            gbDbgMessageLv[i] = 0;
        }
        MHalVpeIqDbgLevel(&gbDbgMessageLv[3]);
        MHalVpeSclDbgLevel(&gbDbgMessageLv[2]);
        CamOsPrintf(KERN_DEBUG "Reset All Debug Level\n");
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"module") == 0)
    {
        gbDbgMessageLv[0] = u32Level;
        CamOsPrintf(KERN_DEBUG "MODULE Level [0x%lx]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"ctx") == 0)
    {
        gbDbgMessageLv[1] = u32Level;
        CamOsPrintf(KERN_DEBUG "CTX Level [0x%lx]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"vpescl") == 0)
    {
        gbDbgMessageLv[2] = u32Level;
        MHalVpeSclDbgLevel(&gbDbgMessageLv[2]);
        CamOsPrintf(KERN_DEBUG "VPESCL Level [0x%lx]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"vpeiq") == 0)
    {
        gbDbgMessageLv[3] = u32Level;
        MHalVpeIqDbgLevel(&gbDbgMessageLv[3]);
        CamOsPrintf(KERN_DEBUG "VPEIQ Level [0x%lx]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"vpeisp") == 0)
    {
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"irq") == 0)
    {
        gbDbgMessageLv[5] = u32Level;
        CamOsPrintf(KERN_DEBUG "IRQ Level [0x%lx]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"prio") == 0)
    {
        gbDbgMessageLv[6] = u32Level;
        CamOsPrintf(KERN_DEBUG "PRIORITY Level [0x%lx]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"util") == 0)
    {
        gbDbgMessageLv[7] = u32Level;
        CamOsPrintf(KERN_DEBUG "UTILITY Level [0x%lx]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"halif") == 0)
    {
        gbDbgMessageLv[8] = u32Level;
        CamOsPrintf(KERN_DEBUG "HAL_IF Level [0x%lx]\n", u32Level);
    }
    else if (DrvSclOsStrcmp(ps8DbgType, (const unsigned char *)"info") == 0)
    {
        DrvSclDebugSetDbgInst(u32Level);
        DrvSclDebugDumpInquireShow();
    }
}

long unsigned int DrvSclDebugFuncShow(char *buf)
{
    int iVar1;
    char *pcVar3;
    char *pcVar4;
    u32 uVar5;
    u8 *puVar6;

    iVar1 = CamOsSnprintf(buf, 0x1000, "== SCL FUNC SHOW ==\n");
    pcVar4 = buf + iVar1 + CamOsSnprintf(buf + iVar1, 0x1000 - iVar1, "ECHO        EN/DIS\n");
    puVar6 = gbFunc;
    for (uVar5 = 0; uVar5 < 4; uVar5++)
    {
        if (uVar5 != 0)
        {
            pcVar3 = "dither";
            if (((uVar5 & 0xff) != 1) && (pcVar3 = "ven2sc", (uVar5 & 0xff) == 2))
                pcVar3 = "jpe2sc";
        }
        else
            pcVar3 = "reset";
        iVar1 = CamOsSnprintf(pcVar4, buf + (0x1000 - (int)pcVar4), "(%6s)    [%d]\n", pcVar3, *puVar6);
        pcVar4 = pcVar4 + iVar1;
        puVar6 = puVar6 + 1;
    }
    return (int)pcVar4 - (int)buf;
}

void DrvSclDebugFuncEnable(char *ps8FuncType, unsigned char bEnable)
{
    int iVar1;
    int iVar2;

    iVar1 = DrvSclOsStrcmp(ps8FuncType,"reset");
    iVar2 = 0;
    if (iVar1 != 0)
    {
        iVar2 = DrvSclOsStrcmp(ps8FuncType,"dither");
        if (iVar2 == 0)
        {
            iVar2 = 1;
        }
        else
        {
            iVar2 = DrvSclOsStrcmp(ps8FuncType,"jpe2sc");
            if (iVar2 == 0)
            {
                iVar2 = 2;
            }
            else
            {
                iVar2 = DrvSclOsStrcmp(ps8FuncType,"ven2sc");
                if (iVar2 != 0)
                {
                    CamOsPrintf("\0014\033[1;31m[%s] [%s @ %d] No this type\n\033[m","DRV_SCL_DBG",__FUNCTION__,0x27e);
                    return;
                }
                iVar2 = 3;
            }
        }
    }
    gbFunc[iVar2] = bEnable;
}

void DrvSclDebugSetReg(DrvSclDebugCmdReg_t *pstDebugCmdCfg)
{
    int iVar1;

    if ((pstDebugCmdCfg->u8Inst != 0xff) && (m_u8DebugInst != 0xff))
    {
        if (3 < m_u8DebugInst)
            return;
        pstDebugCmdCfg->u8Inst = m_u8DebugInst;
        _DrvSclDebugRegStoreInst(pstDebugCmdCfg);
        return;
    }
    for (iVar1 = 0; iVar1 < 4; iVar1++)
    {
        pstDebugCmdCfg->u8Inst = iVar1;
        _DrvSclDebugRegStoreInst(pstDebugCmdCfg);
    }
}

void DrvSclDebugSetFclk1ClockRate(long unsigned int u32SclFclk)
{
    HalSclHwSetFclk1Clock(u32SclFclk);
}

long unsigned int DrvSclDebugGetDefaultFclk1Clock(long unsigned int u32IsOD, long unsigned int *pu32DefClkIdx)
{
    return HalSclHwGetDefaultFclk1Clock(u32IsOD, pu32DefClkIdx);
}

long unsigned int DrvSclDebugGetFclk1ClockRateByIdx(long unsigned int u32ClkIdx)
{
    return HalSclHwGetFclk1ClockRateByIdx(u32ClkIdx);
}

long unsigned int DrvSclDebugGetSupportFclk1ClockNum(void)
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
    SCL_ERR("[%s] [%s @ %d] Set Debug Inst [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 696, u8Inst);
    m_u8DebugInst = u8Inst;
}

void DrvSclDebugSetDbgIrqType(unsigned char u8IrqType)
{
    SCL_ERR("[%s] [%s @ %d] Set Debug Irq Type [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 702, u8IrqType);
    m_u8DebugIrqType = u8IrqType;
}
