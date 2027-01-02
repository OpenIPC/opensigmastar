#include <linux/kernel.h>
#include <linux/module.h>
#include "../inc/scl_dbg.h"
#include "../../../hal/common/inc/hal_scl_enum.h"
#include "../../../../common/mhal_common.h"
#include "../../../hal/infinity6b0/scl/inc/hal_scl_st.h"
#include "../inc/drv_scl_ctx.h"
#include "../inc/drv_scl_debug.h"
#include "../inc/drv_scl_irq_st.h"
#include "../../../../../include/vpe/mhal_vpe.h"
#include "cam_os_wrapper.h"
#include "../inc/linux/drv_scl_os.h"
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
extern unsigned char gbForceUp[E_HAL_SCL_HVSP_SRAM_DUMP_NUM];

unsigned char DrvSclCtxSetUnlockConfig(DrvSclCtxIdType_e enCtxId);

static void _DrvSclDebugSetPatgenCfg(DrvSclCtxConfig_t *pstCtx, DrvSclDebugPatgen_t *pstPtGenCfg);
static void _DrvSclDebugRegShowInst(unsigned char u8Inst, long unsigned int u32RegAddr, unsigned char bAllBank);
static void _DrvSclDebugRegStoreInst(DrvSclDebugCmdReg_t *pstDebugCmdCfg);
static void _DrvSclDebugDumpInquireShowInst(unsigned char u8Inst);
static char *_DrvSclDebugInstStatisticShowInst(char *str, char *end, unsigned char u8Inst);
static long unsigned int _DrvSclDebugProcShowInst(char *buf, unsigned char u8Inst);
void DrvSclDebugDumpHvspSramData(unsigned char *pHvspMod, unsigned char *pHvspId);
void DrvSclDebugSetPatgen(DrvSclDebugPatgen_t *pstDebugPtgenCfg);
void DrvSclDebugSetPatgenEx(const char *buf);
long unsigned int DrvSclDebugRegShow(long unsigned int u32RegAddr, short unsigned int *pu16RegVal, unsigned char bAllbank);
void DrvSclDebugDumpInquireShow(void);
char *DrvSclDebugInstStatisticShow(char *str, char *end);
long unsigned int DrvSclDebugProcShow(char *buf);
long unsigned int DrvSclDebugStatisticShow(char *buf);
long unsigned int DrvSclDebugGetMsgDbgLevel(char *buf);
void DrvSclDebugSetMsgDbgLevel(char *ps8DbgType, long unsigned int u32Level);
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
        stInputCfg.enPortIPMux = (pstPtGenCfg->bEn != 0) ? E_HAL_SCL_IP_MUX_PAT_TGEN : E_HAL_SCL_IP_MUX_BT656;
        stInputCfg.enCompress = (pstPtGenCfg->enType == E_DRV_SCLDEBUG_PATGEN_DYNAMIC) ? E_HAL_COMPRESS_MODE_LINE : E_HAL_COMPRESS_MODE_NONE;
        if (pstPtGenCfg->enTgen == E_DRV_SCLDEBUG_PATGEN_Independ)
            stInputCfg.enCompress = stInputCfg.enCompress | E_HAL_COMPRESS_MODE_SEG;
        stInputCfg.stSrcSizeCfg.u16Height = *(u16 *)((int)pvVar1 + 0x246);
        stInputCfg.stSrcSizeCfg.u16Width = *(u16 *)((int)pvVar1 + 0x244);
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
    int bVar1;
    DrvSclCtxConfig_t *pDVar2;
    char *pcVar3;
    void *pvVar4;
    u32 *puVar5;
    int iVar6;

    pDVar2 = DrvSclCtxGetCtx((u16)u8Inst);
    if ((pDVar2 != NULL) && (pDVar2->bUsed != 0))
    {
        pvVar4 = (pDVar2->stCtx).pvSclHalHwCtx;
        bVar1 = CamOsSnprintf(str,(int)end - (int)str,"Inst                  [%hhu]\n",(u32)u8Inst);
        iVar6 = 0;
        pcVar3 = str + bVar1;
        pcVar3 += CamOsSnprintf(pcVar3,(int)end - (int)pcVar3,"Process Count         [%lu]\n", *(u32 *)((int)pvVar4 + 0x314));
        bVar1 = CamOsSnprintf(pcVar3,(int)end - (int)pcVar3,"Process Fence         [%lu]\n", *(u32 *)((int)pvVar4 + 0x318));
        str = pcVar3 + bVar1;
        puVar5 = (u32 *)((int)pvVar4 + 0x2d4);
        do
        {
            if (iVar6 == 0)
            {
                pcVar3 = "PORT0";
            }
            else if (iVar6 == 1)
            {
                pcVar3 = "PORT1";
            }
            else
            {
                pcVar3 = "PORT2";
            }
            bVar1 = CamOsSnprintf(str,(int)end - (int)str,"Port Type             [%s]\n",pcVar3);
            iVar6++;
            pcVar3 = str + bVar1;
            bVar1 = CamOsSnprintf(pcVar3,(int)end - (int)pcVar3,"Port Process Count    [%lu]\n",puVar5[1]) ;
            pcVar3 += bVar1;
            bVar1 = CamOsSnprintf(pcVar3,(int)end - (int)pcVar3,"Port Process TotalCnt [%lu]\n",puVar5[4]) ;
            pcVar3 += bVar1;
            bVar1 = CamOsSnprintf(pcVar3,(int)end - (int)pcVar3,"Port Process Fps      [%lu.%lu]\n", puVar5[0xd] / 10,puVar5[0xd] % 10);
            str = pcVar3 + bVar1;
            puVar5++;
        } while (iVar6 != 3);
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

void DrvSclDebugDumpHvspSramData(unsigned char *pHvspMod, unsigned char *pHvspId)
{
    int iVar1;
    u32 uVar2;

    iVar1 = DrvSclOsStrcmp((char *)pHvspMod,"up");
    if (iVar1 != 0)
    {
        DrvSclOsStrcmp((char *)pHvspMod,"down");
    }
    uVar2 = (u32)(iVar1 == 0);
    iVar1 = DrvSclOsStrcmp((char *)pHvspId,"hvsp0");
    if (iVar1 != 0)
    {
        iVar1 = DrvSclOsStrcmp((char *)pHvspId,"hvsp1");
        if (iVar1 == 0)
        {
            iVar1 = 1;
            goto LAB_00016948;
        }
        iVar1 = DrvSclOsStrcmp((char *)pHvspId,"hvsp2");
        if (iVar1 == 0)
        {
            iVar1 = 2;
            goto LAB_00016948;
        }
        iVar1 = DrvSclOsStrcmp((char *)pHvspId,"hvsp3");
        if (((iVar1 == 0) || (iVar1 = DrvSclOsStrcmp((char *)pHvspId,"hvsp4"), iVar1 == 0)) || (iVar1 = DrvSclOsStrcmp((char *)pHvspId,"hvsp5"), iVar1 == 0))
        {
            CamOsPrintf("\0014\x1b[1;31m[%s] [%s @ %d] Fail Hvsp Id\n\x1b[m","DRV_SCL_DBG", __FUNCTION__,0x105);
            return;
        }
    }
    iVar1 = 0;
LAB_00016948:
    gbSram[iVar1] = uVar2;
    gbSram[iVar1 + 3] = uVar2 | 0x10;
    gbForceSram[iVar1] = 1;
    gbForceSram[iVar1 + 3] = 1;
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
        SCL_ERR("[%s] [%s @ %d] ptgen all close, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 302, *str);
    }
    else if (*str == '1')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_ALL;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_STATIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen all static, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 311, *str);
    }
    else if (*str == '2')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_ALL;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen all dynamic, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 320, *str);
    }
    else if (*str == '3')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_INST;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_STATIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen inst static, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 329, *str);
    }
    else if (*str == '4')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_INST;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Depend;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen inst dynamic, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 338, *str);
    }
    else if (*str == '5')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_ALL;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Independ;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen all dynamic by sclself, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 347, *str);
    }
    else if (*str == '6')
    {
        stCfg.bEn     = 1;
        stCfg.enGroup = E_DRV_SCLDEBUG_PATGEN_INST;
        stCfg.enTgen  = E_DRV_SCLDEBUG_PATGEN_Independ;
        stCfg.enType  = E_DRV_SCLDEBUG_PATGEN_DYNAMIC;
        DrvSclDebugSetPatgen(&stCfg);
        SCL_ERR("[%s] [%s @ %d] ptgen inst dynamic by sclself, cmd [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 356, *str);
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
    unsigned int u8Inst;
    unsigned int u32Ret = 0;

    if (m_u8DebugInst == DRV_SCLDEBUG_INST_ALL)
    {
        for (u8Inst = 0; u8Inst < DRV_SCLDEBUG_INST_MAX; u8Inst++)
            u32Ret += _DrvSclDebugProcShowInst(buf, u8Inst);
    }
    else if (m_u8DebugInst < DRV_SCLDEBUG_INST_MAX)
    {
        u32Ret = _DrvSclDebugProcShowInst(buf, m_u8DebugInst);
    }

    return u32Ret;
}

long unsigned int DrvSclDebugStatisticShow(char *buf)
{
    int bVar1;
    u16 uVar2;
    DrvSclIrqStatistic_t *pDVar3;
    unsigned long uVar4;
    DrvSclIrqProcessHistType_e DVar5;
    char *a3;
    char *end;
    HalVpeDmaPort_e enPort;
    HalVpeDmaPort_e HVar6;
    char *pcVar7;
    DrvSclIrqProcessHistType_e DVar8;
    HalSclIrqEnableType_e enIsrType;
    u8 *pbVar9;
    unsigned long u32Fps;
    unsigned long local_2c[2];

    enIsrType = (HalSclIrqEnableType_e)m_u8DebugIrqType;
    end = buf + 0x1000;
    u32Fps = 0;
    local_2c[0] = 0;
    pDVar3 = DrvSclIrqGetSclInts(enIsrType);
    bVar1 = CamOsSnprintf(buf,0x1000,"======================== [%s] ========================\n", "DrvSclDebugStatisticShow");
    pbVar9 = (u8 *)((int)&pDVar3->u16FakeErrorCount + 1);
    pcVar7 = buf + bVar1;
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7, "---------------- ISR Statistic ----------------\n");
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Isr Type          [%lu]\n",enIsrType);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"AFF Count         [%lu]\n", pDVar3->u32AffCount);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Vsync Count       [%lu]\n", pDVar3->u32VsyncCount);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"ISP Done Count    [%lu]\n", pDVar3->u32ISPDoneCount);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Scl Done Count    [%lu]\n", pDVar3->u32SCLDoneCount);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"SCL Active Time   [%lu] (us)\n", pDVar3->u32ActiveTime);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"ISP Active Time   [%lu] (us)\n", pDVar3->u32ISPTime);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Blanking Time     [%lu] (us)\n", pDVar3->u32BlankingTime);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Process Diff Time [%lu] (us)\n", pDVar3->u32ProcessDiffTime);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Process Diff Done Time [%lu] (us)\n", pDVar3->u32ProcessDiffDoneTime);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"DMA Err Count     [%hu]\n", (u32)pDVar3->u16ErrorCount);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Fake Err Count    [%hu]\n", (u32)pDVar3->u16FakeErrorCount);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"In Process Count  [%hu]\n", (u32)pDVar3->u16InProcessCnt);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Process Fence     [%hu]\n", (u32)pDVar3->u16ProcessFence);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Process Late not Drop Count [%hhu]\n", (u32)pDVar3->u8ProcessLateCnt);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Process Late and Drop Count [%hhu]\n", (u32)pDVar3->u8ProcessDropCnt);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7, "---------------- Port Statistic -------------------\n");
    enPort = E_HAL_SCL_OUTPUT_PORT0;
    do
    {
        if (enPort == E_HAL_SCL_OUTPUT_PORT0)
        {
            a3 = "PORT0";
        }
        else
        {
            a3 = "PORT2";
            if (enPort == E_HAL_SCL_OUTPUT_PORT1)
            {
                a3 = "PORT1";
            }
        }
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Port Name     [%s]\n",a3);
        uVar2 = HalSclDebugGetCropH(enPort);
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"PreCropW      [%hd]\n",(u32)uVar2);
        uVar2 = HalSclDebugGetCropV(enPort);
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"PreCropH      [%hd]\n",(u32)uVar2);
        uVar2 = HalSclDebugGetDmaV(enPort);
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"DmaVCnt       [%hd]\n",(u32)uVar2);
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Line Done Cnt [%lu]\n", pDVar3->u32LineDoneCount[0]);
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Port Done Cnt [%lu]\n", pDVar3->u32PortDoneCount[0]);
        bVar1 = CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Active Addr   [%lx]\n", pDVar3->u32ActiveAddr[0]);
        pbVar9++;
        pcVar7 += bVar1;
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Active Status [%hhu]\n",(u32)*pbVar9);
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Queue R Cnt   [%lu]\n", pDVar3->u32QueueRCnt[0]);
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Queue W Cnt   [%lu]\n", pDVar3->u32QueueWCnt[0]);
        DrvSclIrqGetFps(enIsrType,enPort,1,&u32Fps,local_2c);
        bVar1 = CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Hw Fps        [%lu.%lu]\n",u32Fps, local_2c[0]);
        HVar6 = enPort + E_HAL_SCL_OUTPUT_PORT1;
        pcVar7 += bVar1;
        DrvSclIrqGetFps(enIsrType,enPort,0,&u32Fps,local_2c);
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,"Process Fps   [%lu.%lu]\n",u32Fps, local_2c[0]);
        pDVar3 = (DrvSclIrqStatistic_t *)&pDVar3->u32VsyncCount;
        enPort = HVar6;
    } while (HVar6 != E_HAL_DMA_PORT_MAX);
    bVar1 = CamOsSnprintf(pcVar7,(int)end - (int)pcVar7, "---------------- Inst Statistic -------------------\n");
    pcVar7 = DrvSclDebugInstStatisticShow(pcVar7 + bVar1,end);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7, "---------------- Process Diff Time ----------------\n");
    DVar5 = E_DRV_SCLIRQ_Process_Hist_10;
    do
    {
        DVar8 = DVar5 + E_DRV_SCLIRQ_Process_Hist_20;
        uVar4 = DrvSclIrqGetProcessHist(enIsrType,DVar5);
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,(char *)"%03ld ~ %03ld ms Count [%lu]\n",DVar5 * 10, DVar5 * 10 + 10,uVar4);
        DVar5 = DVar8;
    } while (DVar8 != E_DRV_SCLIRQ_Process_Hist_MAX);
    pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7, "---------------- Process Diff Done Time -----------\n");
    DVar5 = E_DRV_SCLIRQ_Process_Hist_10;
    do
    {
        DVar8 = DVar5 + E_DRV_SCLIRQ_Process_Hist_20;
        uVar4 = DrvSclIrqGetProcessDiffDoneHist(enIsrType,DVar5);
        pcVar7 += CamOsSnprintf(pcVar7,(int)end - (int)pcVar7,(char *)"%03ld ~ %03ld ms Count [%lu]\n",DVar5 * 10, DVar5 * 10 + 10,uVar4);
        DVar5 = DVar8;
    } while (DVar8 != E_DRV_SCLIRQ_Process_Hist_MAX);
    bVar1 = CamOsSnprintf(pcVar7,(int)end - (int)pcVar7, "======================== SCL INTS ========================\n");
    return (unsigned long)(pcVar7 + ((u32)bVar1 - (int)buf));
}

long unsigned int DrvSclDebugGetMsgDbgLevel(char *buf)
{
    int iVar1;
    char *pcVar3;

    iVar1 = CamOsSnprintf(buf, 0x1000, "======================== SCL Debug Message Level ========================\n");
    pcVar3 = buf + iVar1 + CamOsSnprintf(buf + iVar1, 0x1000 - iVar1, "CONFIG            ECHO        STATUS\n");
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "MODULE_CONFIG     (module)    [0x%x]\n", gbDbgMessageLv[0]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "CTX_CONFIG        (ctx)       [0x%x]\n", gbDbgMessageLv[1]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "VPESCL_CONFIG     (vpescl)    [0x%x]\n", gbDbgMessageLv[2]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "VPEIQ_CONFIG      (vpeiq)     [0x%x]\n", gbDbgMessageLv[3]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "VPEISP_CONFIG     (vpeisp)    [0x%x]\n", gbDbgMessageLv[4]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "DRVSCLIRQ_CONFIG  (irq)       [0x%x]\n", gbDbgMessageLv[5]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "PRIORITY_CONFIG   (prio)      [0x%x]\n", gbDbgMessageLv[6]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "UTILITY_CONFIG    (util)      [0x%x]\n", gbDbgMessageLv[7]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "HAL_IF_CONFIG     (halif)     [0x%x]\n", gbDbgMessageLv[8]);
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "DUMP_INQUIRE      (info)      ByInst\n");
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "ALL Reset         (reset)           \n");
    pcVar3 = pcVar3 + iVar1;
    iVar1 = CamOsSnprintf(pcVar3, 0x1000 - (pcVar3 - buf), "======================== SCL Debug Message Level ========================\n");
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
    SCL_ERR("[%s] [%s @ %d] Set Debug Inst [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 644, u8Inst);
    m_u8DebugInst = u8Inst;
}

void DrvSclDebugSetDbgIrqType(unsigned char u8IrqType)
{
    SCL_ERR("[%s] [%s @ %d] Set Debug Irq Type [%d]\n", "DRV_SCL_DBG", __FUNCTION__, 650, u8IrqType);
    m_u8DebugIrqType = u8IrqType;
}
