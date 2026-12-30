#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_scl.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"
#include "../inc/hal_utility.h"
#include "../inc/hal_scl_irq.h"

void __HalSclGetPortSrcSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCfg);
void __HalSclGetPortPreCropSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCfg);
void __HalSclGetPortHVSPOutSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCfg);
void __HalSclGetPortPostCropSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCfg);
void __HalSclSetPortSrcSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg);
void __HalSclSetPortPreCropSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg);
void __HalSclSetPortHVSPOutSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg);
void __HalSclSetPortPostCropSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg);
HalSclQueryRet_e __HalSclCheckPortSrcSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg);
HalSclQueryRet_e __HalSclCheckPortPreCropSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg);
HalSclQueryRet_e __HalSclCheckPortHVSPOutSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg);
void __HalSclGetPortImageInfoByMhalHandler(HalSetImageConfig_t *pstRot, MhalSclHandleConfig_t *pstMhalCfg);
void __HalSclGetDmaPortInfoByMhalHandler(HalSetDmaConfig_t *pstDma, MhalSclHandleConfig_t *pstMhalCfg);
void __HalSclSetDmaConfigToHwHandler(HalSetDmaConfig_t *pstDma, HalSclHwCtxConfig_t *pstHwCfg);
void __HalSclCalPortSizeRatioInfo(long long unsigned int u64HvspIn, long long unsigned int u64HvspOut, long unsigned int *p32Ratio);
void __HalSclGetPortSizeRatioInfo(HalSetSizeConfig_t *pstSize);
void __HalSclGetPortSizeInfoByMhalHandler(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCfg);
void __HalSclSetSizeConfigToHwHandler(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg);
void __HalSclGetInputInfoByMhalHandler(HalSetInputConfig_t *pstInput, MhalSclHandleConfig_t *pstMhalCfg);
void __HalSclSetInputConfigToHwHandler(HalSetInputConfig_t *pstInput, HalSclHwCtxConfig_t *pstHwCfg);
void __HalSclGetHandShakeInfoByMhalhandler(HalSetProcessConfig_t *pstPro, MhalSclHandleConfig_t *pstMhalCfg);
void __HalSclGetProcessInfoByMhalHandler(HalSetProcessConfig_t *pstPro, MhalSclHandleConfig_t *pstMhalCfg);
void __HalSclSetBufferConfigToHwHandler(HalSetProcessConfig_t *pstPro, HalSclHwCtxConfig_t *pstHwCfg);
HalSclQueryRet_e __HalSclCheckImageRation(HalSetImageConfig_t *pstRot);
HalSclQueryRet_e __HalSclCheckDmaRation(HalSetDmaConfig_t *pstDma);
HalSclQueryRet_e __HalSclCheckSizeRation(HalSetSizeConfig_t *pstSize);
HalSclQueryRet_e __HalSclCheckSizeNeedChange(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg);
HalSclQueryRet_e __HalSclCheckInputRation(HalSetInputConfig_t *pstInput);
HalSclQueryRet_e __HalSclCheckProcessRation(HalSetProcessConfig_t *pstPro);
void _HalSclSetRotationCfg(void *pCtx, void *pCfg);
void _HalSclSetMirrorFlipCfg(void *pCtx, void *pCfg);
void _HalSclSetDmaCfg(void *pCtx, void *pCfg);
void _HalSclSetSizeCfg(void *pCtx, void *pCfg);
void _HalSclSetInputCfg(void *pCtx, void *pCfg);
void _HalSclSetProcessCfg(void *pCtx, void *pCfg);
void _HalSclFlipRegCfg(void *pCtx, void *pCfg);
static void _HalSclQpHistogramCfg(void *pCtx, void *pCfg);
HalSclQueryRet_e _HalSclGetImageCfg(void *pCtx, void *pCfg);
HalSclQueryRet_e _HalSclGetDmaCfg(void *pCtx, void *pCfg);
HalSclQueryRet_e _HalSclGetSizeCfg(void *pCtx, void *pCfg);
HalSclQueryRet_e _HalSclGetInputCfg(void *pCtx, void *pCfg);
HalSclQueryRet_e _HalSclGetProcessCfg(void *pCtx, void *pCfg);
HalSclQueryRet_e _HalSclGetFlipRegCfg(void *pCtx, void *pCfg);
static HalSclQueryRet_e _HalSclGetQpHistogramCfg(void *pCtx, void *pCfg);
static HalSclQueryRet_e _HalSclGetSwResetCfg(void *pCtx, void *pCfg);
void _HalSclInitCallbackFunc(void);
void _HalSclInitCallbackFuncCfgSize(void);
inline unsigned char _HalSclQueryPortIdSupport(HalVpeDmaPort_e enPortId);
void _HalSclQueryReturnSupport(HalQueryFuncConfig_t *pQFunc);
void _HalSclQueryGetCallback(HalQueryFuncConfig_t *pQFunc, HalVpeSclInstance_e enInst);
HalSclQueryRet_e _HalSclQueryGetStruct(HalQueryInputConfig_t *pInQFunc, HalSclHandlerConfig_t *pHandler);
void _HalSclCreateChannelInit(void *pCtx, void **pvCfg);
void _HalSclInitCreateStruct(void **pvCfg, void *pCfg, HalSclQueryFunction_e enQF);
unsigned char _HalSclGetCreateRation(HalSclHandlerConfig_t *pstHandler);
unsigned char _HalSclSetHvspSwap(HalSclHandlerConfig_t *pstHandler);
void _HalSclGetBindInfo(void *pCtx);
void _HalSclDestoryRealTimeModeOrLastChannel(void *pCtx);
unsigned char HalSclWaitDone(void *pCtx, HalSclWaitDoneType_e enWait);
unsigned char HalSclQuery(void *pCtx, void *pCfg);
unsigned char HalSclCloseHw(void *pCtx);
unsigned char HalSclCreateChannel(void *pCtx);
void HalSclInit(void);
void HalSclDeInit(void);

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
unsigned char gbSclHwInit;
void (*gpfForSet[2][9])(void *, void *);
void (*gpfForPatch[2][9])(void *, void *);
HalSclQueryRet_e (*gpfForGetInfo[9])(void *, void *);

void (*gpfForSet[2][9])(void *, void *);

void (*gpfForPatch[2][9])(void *, void *);

HalSclQueryRet_e (*gpfForGetInfo[9])(void *, void *);

short unsigned int gu16PfCfgSize[9];

void __HalSclGetPortSrcSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCfg)
{
    u8 *puVar1;
    HalSclWindowConfig_t *pstInformCfg;

    if (pstSize->enInBind == E_HAL_DMA_PORT_MAX)
    {
        pstInformCfg = &(pstMhalCfg->stCtx).stInputCfg;
    }
    else
    {
        pstInformCfg = (pstMhalCfg->stCtx).stPortSizeCfg + pstSize->enInBind;
    }
    DrvSclOsMemcpy(&pstSize->stSrcSizeCfg,pstInformCfg,8);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[HALSCL]%40s @:%d, Id:%d, (%d %d %d %d)\n";
        }
        else
        {
            puVar1 = "\0014[HALSCL]%40s @:%d, Id:%d, (%d %d %d %d)\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x3b,pstSize->pstInQ->enPortId, (pstSize->stSrcSizeCfg).u16X,(pstSize->stSrcSizeCfg).u16Y, (pstSize->stSrcSizeCfg).u16Width,(pstSize->stSrcSizeCfg).u16Height);
    }
}

void __HalSclGetPortPreCropSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCfg)
{
    u8 *puVar1;

    DrvSclOsMemcpy(&pstSize->stPreCropCfg,(pstMhalCfg->stCtx).stPreCropCfg + pstSize->pstInQ->enPortId ,10);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[HALSCL]%40s @:%d, Id:%d, En:%d, (%d %d %d %d)\n";
        }
        else
        {
            puVar1 = "\0014[HALSCL]%40s @:%d, Id:%d, En:%d, (%d %d %d %d)\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x47,pstSize->pstInQ->enPortId, (pstSize->stPreCropCfg).bCropEn,(pstSize->stPreCropCfg).stCropWin.u16X, (pstSize->stPreCropCfg).stCropWin.u16Y,(pstSize->stPreCropCfg).stCropWin.u16Width, (pstSize->stPreCropCfg).stCropWin.u16Height);
    }
}

void __HalSclGetPortHVSPOutSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCfg)
{
    u8 *puVar1;

    DrvSclOsMemcpy(&pstSize->stHvspOutputSizeCfg, (pstMhalCfg->stCtx).stPortSizeCfg + pstSize->pstInQ->enPortId,8);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[HALSCL]%40s @:%d, Id:%d, (%d %d %d %d)\n";
        }
        else
        {
            puVar1 = "\0014[HALSCL]%40s @:%d, Id:%d, (%d %d %d %d)\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x51,pstSize->pstInQ->enPortId, (pstSize->stHvspOutputSizeCfg).u16X,(pstSize->stHvspOutputSizeCfg).u16Y, (pstSize->stHvspOutputSizeCfg).u16Width,(pstSize->stHvspOutputSizeCfg).u16Height);
    }
}

void __HalSclGetPortPostCropSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCfg)
{
    u16 uVar1;
    u16 uVar2;
    u8 *puVar3;
    HalQueryInputConfig_t *pHVar4;

    pHVar4 = pstSize->pstInQ;
    (pstSize->stPostCropCfg).bCropEn = 0;
    (pstSize->stPostCropCfg).stCropWin.u16X = 0;
    (pstSize->stPostCropCfg).stCropWin.u16Y = 0;
    uVar1 = (pstMhalCfg->stCtx).stPortSizeCfg[pHVar4->enPortId].u16Width;
    (pstSize->stPostCropCfg).stCropWin.u16Width = uVar1;
    uVar2 = (pstMhalCfg->stCtx).stPortSizeCfg[pHVar4->enPortId].u16Height;
    (pstSize->stPostCropCfg).stCropWin.u16Height = uVar2;
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar3 = "\0017[HALSCL]%40s @:%d, Id:%d, En:%d, (%d %d %d %d)\n";
        }
        else
        {
            puVar3 = "\0014[HALSCL]%40s @:%d, Id:%d, En:%d, (%d %d %d %d)\n";
        }
        CamOsPrintf(puVar3,__FUNCTION__,0x60,pHVar4->enPortId,0,0,0,uVar1,uVar2);
    }
}

void __HalSclSetPortSrcSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg)
{
    u8 *puVar1;

    DrvSclOsMemcpy(&pstHwCfg->stPortCfg[pstSize->pstInQ->enPortId].stSrcSizeCfg,&pstSize->stSrcSizeCfg ,8);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1d) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[HALSCL]%40s @:%d, Id:%d, (%d %d %d %d)\n";
        }
        else
        {
            puVar1 = "\0014[HALSCL]%40s @:%d, Id:%d, (%d %d %d %d)\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x6b,pstSize->pstInQ->enPortId, (pstSize->stSrcSizeCfg).u16X,(pstSize->stSrcSizeCfg).u16Y, (pstSize->stSrcSizeCfg).u16Width,(pstSize->stSrcSizeCfg).u16Height);
    }
}

void __HalSclSetPortPreCropSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg)
{
    u8 *puVar1;

    DrvSclOsMemcpy(&pstHwCfg->stPortCfg[pstSize->pstInQ->enPortId].stPreCropCfg,&pstSize->stPreCropCfg ,10);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1d) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[HALSCL]%40s @:%d, Id:%d, En:%d, (%d %d %d %d)\n";
        }
        else
        {
            puVar1 = "\0014[HALSCL]%40s @:%d, Id:%d, En:%d, (%d %d %d %d)\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x77,pstSize->pstInQ->enPortId, (pstSize->stPreCropCfg).bCropEn,(pstSize->stPreCropCfg).stCropWin.u16X, (pstSize->stPreCropCfg).stCropWin.u16Y,(pstSize->stPreCropCfg).stCropWin.u16Width, (pstSize->stPreCropCfg).stCropWin.u16Height);
    }
}

void __HalSclSetPortHVSPOutSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg)
{
    u8 *puVar1;

    DrvSclOsMemcpy(&pstHwCfg->stPortCfg[pstSize->pstInQ->enPortId].stHvspOutputSizeCfg, &pstSize->stHvspOutputSizeCfg,8);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1d) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[HALSCL]%40s @:%d, Id:%d, (%d %d %d %d)\n";
        }
        else
        {
            puVar1 = "\0014[HALSCL]%40s @:%d, Id:%d, (%d %d %d %d)\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x81,pstSize->pstInQ->enPortId, (pstSize->stHvspOutputSizeCfg).u16X,(pstSize->stHvspOutputSizeCfg).u16Y, (pstSize->stHvspOutputSizeCfg).u16Width,(pstSize->stHvspOutputSizeCfg).u16Height);
    }
}

void __HalSclSetPortPostCropSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg)
{
    u8 *puVar1;
    u32 uVar2;

    pstHwCfg->stPortCfg[pstSize->pstInQ->enPortId].stPostCropCfg.bCropEn = (pstSize->stPostCropCfg).bCropEn;
    pstHwCfg->stPortCfg[pstSize->pstInQ->enPortId].stPostCropCfg.stCropWin.u16X = (pstSize->stPostCropCfg).stCropWin.u16X;
    pstHwCfg->stPortCfg[pstSize->pstInQ->enPortId].stPostCropCfg.stCropWin.u16Y = (pstSize->stPostCropCfg).stCropWin.u16Y;
    pstHwCfg->stPortCfg[pstSize->pstInQ->enPortId].stPostCropCfg.stCropWin.u16Width = (pstSize->stPostCropCfg).stCropWin.u16Width;
    uVar2 = (u32)gbDbgMessageLv[8];
    pstHwCfg->stPortCfg[pstSize->pstInQ->enPortId].stPostCropCfg.stCropWin.u16Height = (pstSize->stPostCropCfg).stCropWin.u16Height;
    if ((int)(uVar2 << 0x1d) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[HALSCL]%40s @:%d, Id:%d, En:%d, (%d %d %d %d)\n";
        }
        else
        {
            puVar1 = "\0014[HALSCL]%40s @:%d, Id:%d, En:%d, (%d %d %d %d)\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x91,pstSize->pstInQ->enPortId, (pstSize->stPostCropCfg).bCropEn,(pstSize->stPostCropCfg).stCropWin.u16X, (pstSize->stPostCropCfg).stCropWin.u16Y,(pstSize->stPostCropCfg).stCropWin.u16Width, (pstSize->stPostCropCfg).stCropWin.u16Height);
    }
}

void __HalSclCalPortSizeRatioInfo(long long unsigned int u64HvspIn, long long unsigned int u64HvspOut, long unsigned int *p32Ratio)
{
    u64 uVar1;
    u64 u64Temp2;

    if (u64HvspIn == u64HvspOut)
    {
        *p32Ratio = 0;
    }
    else
    {
        u64Temp2 = u64HvspOut;
        if (((int)(u64HvspOut >> 0x20) == 0 && (u32)u64HvspOut < 2) || ((int)(u64HvspIn >> 0x20) == 0 && (u32)u64HvspIn < 2))
        {
            CamOsPrintf("\0014\x1b[1;31m[DRVHVSP] Ratio Size Error\n\x1b[m");
        }
        else
        {
            uVar1 = CamOsMathDivU64(u64HvspIn << 0x14,u64HvspOut,&u64Temp2);
            *p32Ratio = (unsigned long)uVar1;
        }
    }
}

void __HalSclGetPortSizeRatioInfo(HalSetSizeConfig_t *pstSize)
{
    u16 uVar1;

    if ((pstSize->stPreCropCfg).bCropEn == 0)
    {
        uVar1 = (pstSize->stSrcSizeCfg).u16Height;
    }
    else
    {
        uVar1 = (pstSize->stPreCropCfg).stCropWin.u16Height;
    }
    __HalSclCalPortSizeRatioInfo ((u64)uVar1,(u64)(pstSize->stHvspOutputSizeCfg).u16Height, &pstSize->u32VspRatio);
    if ((pstSize->stPreCropCfg).bCropEn == 0)
    {
        uVar1 = (pstSize->stSrcSizeCfg).u16Width;
    }
    else
    {
        uVar1 = (pstSize->stPreCropCfg).stCropWin.u16Width;
    }
    __HalSclCalPortSizeRatioInfo ((u64)uVar1,(u64)(pstSize->stHvspOutputSizeCfg).u16Width, &pstSize->u32HspRatio);
}

void __HalSclGetPortSizeInfoByMhalHandler(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCfg)
{
    pstSize->bCheckSizeRation = (pstMhalCfg->stCtx).bCheckSizeRation;
    pstSize->enPortFormat = (pstMhalCfg->stCtx).enPortFormat[pstSize->pstInQ->enPortId];
    pstSize->CmdqHandler = pstMhalCfg->CmdqHandler;
    __HalSclGetPortSrcSizeInfo(pstSize,pstMhalCfg);
    __HalSclGetPortPreCropSizeInfo(pstSize,pstMhalCfg);
    __HalSclGetPortHVSPOutSizeInfo(pstSize,pstMhalCfg);
    __HalSclGetPortPostCropSizeInfo(pstSize,pstMhalCfg);
    __HalSclGetPortSizeRatioInfo(pstSize);
}

void __HalSclSetSizeConfigToHwHandler(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg)
{
    u8 bVar1;
    HalVpeDmaPort_e HVar2;

    __HalSclSetPortSrcSizeHwInfo(pstSize,pstHwCfg);
    __HalSclSetPortPreCropSizeHwInfo(pstSize,pstHwCfg);
    __HalSclSetPortHVSPOutSizeHwInfo(pstSize,pstHwCfg);
    __HalSclSetPortPostCropSizeHwInfo(pstSize,pstHwCfg);
    pstHwCfg->stPortCfg[pstSize->pstInQ->enPortId].u8HvspTbl = pstSize->u32HspRatio != 0;
    HVar2 = pstSize->pstInQ->enPortId;
    if (pstSize->u32VspRatio == 0)
    {
        bVar1 = 0;
    }
    else
    {
        bVar1 = 2;
    }
    pstHwCfg->stPortCfg[HVar2].u8HvspTbl = pstHwCfg->stPortCfg[HVar2].u8HvspTbl | bVar1;
}

void __HalSclGetInputInfoByMhalHandler(HalSetInputConfig_t *pstInput, MhalSclHandleConfig_t *pstMhalCfg)
{
    u16 uVar1;
    u16 uVar2;
    u8 *puVar3;
    HalSclDmaColorType_e HVar4;
    char *pcVar5;
    char *pcVar6;
    HalPixelCompressMode_e HVar7;
    HalSclIpMuxType_e HVar8;
    char *pcVar9;

    HVar7 = (pstMhalCfg->stCtx).enInputCompress;
    pstInput->enCompress = HVar7;
    HVar4 = (pstMhalCfg->stCtx).enInputFormat;
    pstInput->enPortFormat = HVar4;
    pstInput->CmdqHandler = pstMhalCfg->CmdqHandler;
    uVar1 = (pstMhalCfg->stCtx).stInputCfg.u16Height;
    (pstInput->stSrcSizeCfg).u16Height = uVar1;
    uVar2 = (pstMhalCfg->stCtx).stInputCfg.u16Width;
    (pstInput->stSrcSizeCfg).u16Width = uVar2;
    if ((HVar4 == E_HAL_SCLDMA_COLOR_ARGB) && (pstInput->pstInQ->enPortId == E_HAL_SCL_OUTPUT_PORT0))
    {
        HVar8 = E_HAL_SCL_IP_MUX_PAT_TGEN;
    }
    else
    {
        HVar8 = pstInput->enPortIPMux;
    }
    pstInput->enPortIPMux = HVar8;
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            if (HVar7 == E_HAL_COMPRESS_MODE_NONE)
            {
                pcVar6 = "NONE";
            }
            else if (HVar7 == E_HAL_COMPRESS_MODE_SEG)
            {
                pcVar6 = "SEG";
            }
            else if (HVar7 == E_HAL_COMPRESS_MODE_LINE)
            {
                pcVar6 = "LINE";
            }
            else if (HVar7 == E_HAL_COMPRESS_MODE_FRAME)
            {
                pcVar6 = "FRAME";
            }
            else
            {
                pcVar6 = "BUTT";
                if (HVar7 != E_HAL_COMPRESS_MODE_BUTT)
                {
                    pcVar6 = "UNKNOWN";
                }
            }
            if (HVar4 == E_HAL_SCLDMA_COLOR_YUYV422)
            {
                pcVar5 = "DMA YUYV422";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_YVYU422)
            {
                pcVar5 = "DMA YVYU422";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_NV12)
            {
                pcVar5 = "DMA NV12";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_NV21)
            {
                pcVar5 = "DMA NV21";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_YCSep422)
            {
                pcVar5 = "DMA YCSep422";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_YUVSep422)
            {
                pcVar5 = "DMA YUVSep422";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_YUVSep420)
            {
                pcVar5 = "DMA YUVSep420";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_ARGB)
            {
                pcVar5 = "DMA ARGB";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_ABGR)
            {
                pcVar5 = "DMA ABGR";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_RGBA)
            {
                pcVar5 = "DMA RGBA";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_BGRA)
            {
                pcVar5 = "DMA BGRA";
            }
            else
            {
                pcVar5 = "UNKNOWN";
            }
            if (HVar8 == E_HAL_SCL_IP_MUX_ISP)
            {
                pcVar9 = "ISP";
            }
            else if (HVar8 == E_HAL_SCL_IP_MUX_HVSP)
            {
                pcVar9 = "HVSP";
            }
            else if (HVar8 == E_HAL_SCL_IP_MUX_PAT_TGEN)
            {
                pcVar9 = "PAT_TGEN";
            }
            else if (HVar8 == E_HAL_SCL_IP_MUX_RDMA)
            {
                pcVar9 = "RDMA";
            }
            else
            {
                pcVar9 = "UNKNOWN";
            }
            puVar3 = "\0017[HALSCL]%40s @:%d, Compress:%s, Fmt:%s, (%d %d), IpMux:%s\n";
        }
        else
        {
            if (HVar7 == E_HAL_COMPRESS_MODE_NONE)
            {
                pcVar6 = "NONE";
            }
            else if (HVar7 == E_HAL_COMPRESS_MODE_SEG)
            {
                pcVar6 = "SEG";
            }
            else if (HVar7 == E_HAL_COMPRESS_MODE_LINE)
            {
                pcVar6 = "LINE";
            }
            else if (HVar7 == E_HAL_COMPRESS_MODE_FRAME)
            {
                pcVar6 = "FRAME";
            }
            else
            {
                pcVar6 = "BUTT";
                if (HVar7 != E_HAL_COMPRESS_MODE_BUTT)
                {
                    pcVar6 = "UNKNOWN";
                }
            }
            if (HVar4 == E_HAL_SCLDMA_COLOR_YUYV422)
            {
                pcVar5 = "DMA YUYV422";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_YVYU422)
            {
                pcVar5 = "DMA YVYU422";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_NV12)
            {
                pcVar5 = "DMA NV12";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_NV21)
            {
                pcVar5 = "DMA NV21";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_YCSep422)
            {
                pcVar5 = "DMA YCSep422";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_YUVSep422)
            {
                pcVar5 = "DMA YUVSep422";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_YUVSep420)
            {
                pcVar5 = "DMA YUVSep420";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_ARGB)
            {
                pcVar5 = "DMA ARGB";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_ABGR)
            {
                pcVar5 = "DMA ABGR";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_RGBA)
            {
                pcVar5 = "DMA RGBA";
            }
            else if (HVar4 == E_HAL_SCLDMA_COLOR_BGRA)
            {
                pcVar5 = "DMA BGRA";
            }
            else
            {
                pcVar5 = "UNKNOWN";
            }
            if (HVar8 == E_HAL_SCL_IP_MUX_ISP)
            {
                pcVar9 = "ISP";
            }
            else if (HVar8 == E_HAL_SCL_IP_MUX_HVSP)
            {
                pcVar9 = "HVSP";
            }
            else if (HVar8 == E_HAL_SCL_IP_MUX_PAT_TGEN)
            {
                pcVar9 = "PAT_TGEN";
            }
            else if (HVar8 == E_HAL_SCL_IP_MUX_RDMA)
            {
                pcVar9 = "RDMA";
            }
            else
            {
                pcVar9 = "UNKNOWN";
            }
            puVar3 = "\0014[HALSCL]%40s @:%d, Compress:%s, Fmt:%s, (%d %d), IpMux:%s\n";
        }
        CamOsPrintf(puVar3,__FUNCTION__,0x121,pcVar6,pcVar5,uVar2,uVar1,pcVar9);
    }
}

void __HalSclSetInputConfigToHwHandler(HalSetInputConfig_t *pstInput, HalSclHwCtxConfig_t *pstHwCfg)
{
    HalVpeDmaPort_e HVar1;
    HalSclIpMuxType_e HVar2;

    HVar1 = pstInput->pstInQ->enPortId;
    if ((pstInput->enPortFormat == E_HAL_SCLDMA_COLOR_ARGB) && (HVar1 == E_HAL_SCL_OUTPUT_PORT0))
    {
        HVar2 = E_HAL_SCL_IP_MUX_PAT_TGEN;
    }
    else
    {
        HVar2 = pstInput->enPortIPMux;
    }
    pstHwCfg->stPortCfg[HVar1].enPortIPMux = HVar2;
    gbPtgen = HVar2 == E_HAL_SCL_IP_MUX_PAT_TGEN;
}

void __HalSclGetHandShakeInfoByMhalhandler(HalSetProcessConfig_t *pstPro, MhalSclHandleConfig_t *pstMhalCfg)
{
    u64 uVar1;
    HalSclDmaOutputJpeHandShakeConfig_t *pstCfg;
    char *pcVar2;
    HalSclDmaOutputVencHandShakeCofig_t *pstCfg_00;
    HalVpeWDMAType_e *pHVar3;
    int iVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    HalVpeDmaPort_e HVar8;
    HalSclDmaColorType_e HVar9;
    u32 uVar10;
    int iVar11;
    HalVpeDmaPort_e HVar12;
    HalVpeDmaPort_e a3;
    u64 *puVar13;
    int iVar14;
    u64 *puVar15;
    HalQueryInputConfig_t *pHVar16;
    HalSclDmaOutputBufferConfig_t *pHVar17;

    HVar12 = E_HAL_DMA_PORT_MAX;
    pHVar3 = (HalVpeWDMAType_e *)((pstMhalCfg->stCtx).bFlip + 1);
    HVar8 = E_HAL_SCL_OUTPUT_PORT0;
    a3 = E_HAL_DMA_PORT_MAX;
    do
    {
        pHVar3 = pHVar3 + 1;
        if (*pHVar3 - E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL < 2)
        {
            a3 = HVar8;
        }
        if (*pHVar3 - E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI < 2)
        {
            HVar12 = HVar8;
        }
        HVar8 = HVar8 + E_HAL_SCL_OUTPUT_PORT1;
    } while (HVar8 != E_HAL_DMA_PORT_MAX);
    pstCfg = &(pstPro->stDmaBufCfg).stJpeHkInfo;
    if (HVar12 == E_HAL_DMA_PORT_MAX)
    {
        DrvSclOsMemset(pstCfg,0,0x40);
        (pstPro->stDmaBufCfg).stJpeHkInfo.enPortId = pstPro->pstInQ->enPortId;
        if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                pcVar2 = "\0017[HALSCL]%40s @:%d, No Jpe HandShake\n";
            }
            else
            {
                pcVar2 = "\0014[HALSCL]%40s @:%d, No Jpe HandShake\n";
            }
            CamOsPrintf(pcVar2,__FUNCTION__,0x165);
        }
    }
    else
    {
        DrvSclOsMemcpy(pstCfg,&(pstMhalCfg->stCtx).stDmaBufCfg[HVar12].stJpeHkInfo,0x40);
        if (((pstMhalCfg->stCtx).enWdmaType[HVar12] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI) && (pHVar16 = pstPro->pstInQ, HVar12 == pHVar16->enPortId))
        {
            if (((pstMhalCfg->stCtx).enPortFormat[a3] == E_HAL_SCLDMA_COLOR_YUYV422) || ((HVar9 = (pstMhalCfg->stCtx).enPortFormat[HVar12], E_HAL_SCLDMA_COLOR_YUVSep420 < HVar9 && (HVar9 != E_HAL_SCLDMA_COLOR_NUM))))
            {
                *(u32 *)(pstPro->stDmaBufCfg).u64PhyAddr = 0;
                *(u32 *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 4) = 0;
                uVar5 = 0x10;
            }
            else
            {
                *(u32 *)(pstPro->stDmaBufCfg).u64PhyAddr = 0;
                *(u32 *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 4) = 0;
                uVar5 = 0xe000;
            }
            *(u32 *)((pstPro->stDmaBufCfg).u64PhyAddr + 1) = uVar5;
            *(u32 *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 0xc) = 0;
            if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
            {
                if (gbDbgMessageLv[6] == 0)
                {
                    pcVar2 = "\0017[HALSCL]%40s @:%d, Id:%d, IMI Phy:(0x%llx, 0x%llx, 0x%llx), Stride:(%d, %d, %d)\n";
                }
                else
                {
                    pcVar2 = "\0014[HALSCL]%40s @:%d, Id:%d, IMI Phy:(0x%llx, 0x%llx, 0x%llx), Stride:(%d, %d, %d)\n";
                }
                CamOsPrintf(pcVar2,__FUNCTION__,0x15e,pHVar16->enPortId, (pstPro->stDmaBufCfg).u64PhyAddr[0],(pstPro->stDmaBufCfg).u64PhyAddr[1], (pstPro->stDmaBufCfg).u64PhyAddr[2],(pstPro->stDmaBufCfg).u32Stride[0], (pstPro->stDmaBufCfg).u32Stride[1],(pstPro->stDmaBufCfg).u32Stride[2]);
            }
        }
    }
    pstCfg_00 = &(pstPro->stDmaBufCfg).stVencHkInfo;
    if (a3 == E_HAL_DMA_PORT_MAX)
    {
        DrvSclOsMemset(pstCfg_00,0,0x40);
        (pstPro->stDmaBufCfg).stVencHkInfo.enPortId = pstPro->pstInQ->enPortId;
        if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                pcVar2 = "\0017[HALSCL]%40s @:%d, No Venc HandShake\n";
            }
            else
            {
                pcVar2 = "\0014[HALSCL]%40s @:%d, No Venc HandShake\n";
            }
            CamOsPrintf(pcVar2,__FUNCTION__,0x183);
        }
        if ((HVar12 != E_HAL_DMA_PORT_MAX) && (HVar12 == pstPro->pstInQ->enPortId))
        {
            (pstPro->stDmaBufCfg).stVencHkInfo.u16FrameIdx = (pstPro->stDmaBufCfg).stJpeHkInfo.u16FrameIdx ;
        }
    }
    else
    {
        DrvSclOsMemcpy(pstCfg_00,&(pstMhalCfg->stCtx).stDmaBufCfg[a3].stVencHkInfo,0x40);
        pHVar16 = pstPro->pstInQ;
        if (a3 == pHVar16->enPortId)
        {
            puVar13 = (pstPro->stDmaBufCfg).stVencHkInfo.u64PhyRingStartAddr;
            pHVar17 = (pstMhalCfg->stCtx).stDmaBufCfg + a3;
            puVar15 = (pstPro->stDmaBufCfg).stVencHkInfo.u64PhyEndAddr;
            uVar10 = (pstPro->stDmaBufCfg).u32Stride[0] - (u32)(pstPro->stOutputSizeCfg).u16Width;
            iVar14 = 0;
            do
            {
                uVar6 = (u32)pHVar17->u64PhyAddr[0];
                iVar4 = *(int *)((int)pHVar17->u64PhyAddr + 4);
                uVar1 = *puVar13;
                *(u32 *)puVar13 = (u32)uVar1 - uVar6;
                *(u32 *)((int)puVar13 + 4) = (*(int *)((int)puVar13 + 4) - iVar4) - (u32)((u32)uVar1 < uVar6);
                uVar6 = (u32)*puVar15 - uVar10;
                iVar4 = *(int *)((int)puVar15 + 4) - (u32)((u32)*puVar15 < uVar10);
                *(u32 *)puVar15 = uVar6;
                *(int *)((int)puVar15 + 4) = iVar4;
                uVar7 = (u32)pHVar17->u64PhyAddr[0];
                iVar11 = *(int *)((int)pHVar17->u64PhyAddr + 4);
                *(u32 *)puVar15 = uVar6 - uVar7;
                *(u32 *)((int)puVar15 + 4) = (iVar4 - iVar11) - (u32)(uVar6 < uVar7);
                if (((pstMhalCfg->stCtx).enPortFormat[a3] == E_HAL_SCLDMA_COLOR_YUYV422) && (iVar14 == 1))
                {
                    uVar5 = *(u32 *)((int)(pstPro->stDmaBufCfg).stVencHkInfo.u64PhyRingStartAddr + 4);
                    *(int *)((pstPro->stDmaBufCfg).stVencHkInfo.u64PhyRingStartAddr + 1) = (int)(pstPro->stDmaBufCfg).stVencHkInfo.u64PhyRingStartAddr[0];
                    *(u32 *)((int)(pstPro->stDmaBufCfg).stVencHkInfo.u64PhyRingStartAddr + 0xc) = uVar5 ;
                    uVar5 = *(u32 *)((int)(pstPro->stDmaBufCfg).stVencHkInfo.u64PhyEndAddr + 4);
                    *(int *)((pstPro->stDmaBufCfg).stVencHkInfo.u64PhyEndAddr + 1) = (int)(pstPro->stDmaBufCfg).stVencHkInfo.u64PhyEndAddr[0];
                    *(u32 *)((int)(pstPro->stDmaBufCfg).stVencHkInfo.u64PhyEndAddr + 0xc) = uVar5;
                }
                iVar14 = iVar14 + 1;
                puVar13 = puVar13 + 1;
                pHVar17 = (HalSclDmaOutputBufferConfig_t *)(pHVar17->u64PhyAddr + 1);
                puVar15 = puVar15 + 1;
            } while (iVar14 != 3);
        }
        if (a3 == HVar12)
        {
            CamOsPrintf("\0014\x1b[1;31m[HALSCL]%40s @:%d Venc / Jpe HK at same port, %d\n\x1b[m", __FUNCTION__,0x189,a3);
        }
        else if ((HVar12 == E_HAL_DMA_PORT_MAX) && (a3 == pHVar16->enPortId))
        {
            (pstPro->stDmaBufCfg).stJpeHkInfo.u16FrameIdx = (pstPro->stDmaBufCfg).stVencHkInfo.u16FrameIdx ;
        }
    }
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            pcVar2 = "\0017[HALSCL]%40s @:%d, Id=%d, Port:%d, bJpeHk:%d, bEmi:%d, FrameIdx:%d\n";
        }
        else
        {
            pcVar2 = "\0014[HALSCL]%40s @:%d, Id=%d, Port:%d, bJpeHk:%d, bEmi:%d, FrameIdx:%d\n";
        }
        CamOsPrintf(pcVar2,__FUNCTION__,0x19e,pstPro->pstInQ->enPortId, (pstPro->stDmaBufCfg).stJpeHkInfo.enPortId, (u32)(pstPro->stDmaBufCfg).stJpeHkInfo.bJpeHkEn, (u32)(pstPro->stDmaBufCfg).stJpeHkInfo.bEmi, (u32)(pstPro->stDmaBufCfg).stJpeHkInfo.u16FrameIdx);
    }
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            pcVar2 = "\0017[HALSCL]%40s @:%d, Id:%d, Port:%d, bRing:%d, bDual:%d, FrameIdx:%d, StarteLine:%d BufHeight:%d, StartAddr:(0x%llx, 0x%llx, 0x%llx), EndAddr:(0x%llx, 0x%llx, 0x%llx)\n" ;
        }
        else
        {
            pcVar2 = "\0014[HALSCL]%40s @:%d, Id:%d, Port:%d, bRing:%d, bDual:%d, FrameIdx:%d, StarteLine:%d BufHeight:%d, StartAddr:(0x%llx, 0x%llx, 0x%llx), EndAddr:(0x%llx, 0x%llx, 0x%llx)\n" ;
        }
        CamOsPrintf(pcVar2,__FUNCTION__,0x1ad,pstPro->pstInQ->enPortId, (pstPro->stDmaBufCfg).stVencHkInfo.enPortId, (u32)(pstPro->stDmaBufCfg).stVencHkInfo.bHkRing, (u32)(pstPro->stDmaBufCfg).stVencHkInfo.bHkDual, (u32)(pstPro->stDmaBufCfg).stVencHkInfo.u16FrameIdx, (u32)(pstPro->stDmaBufCfg).stVencHkInfo.u16RingBufStartLine, (u32)(pstPro->stDmaBufCfg).stVencHkInfo.u16RingBufHeight, (pstPro->stDmaBufCfg).stVencHkInfo.u64PhyRingStartAddr[0], (pstPro->stDmaBufCfg).stVencHkInfo.u64PhyRingStartAddr[1], (pstPro->stDmaBufCfg).stVencHkInfo.u64PhyRingStartAddr[2], (pstPro->stDmaBufCfg).stVencHkInfo.u64PhyEndAddr[0], (pstPro->stDmaBufCfg).stVencHkInfo.u64PhyEndAddr[1], (pstPro->stDmaBufCfg).stVencHkInfo.u64PhyEndAddr[2]);
    }
}

void __HalSclGetProcessInfoByMhalHandler(HalSetProcessConfig_t *pstPro, MhalSclHandleConfig_t *pstMhalCfg)
{
    u8 bVar1;
    u8 bVar2;
    u16 uVar3;
    int iVar4;
    u32 uVar5;
    unsigned long *puVar6;
    char *a0;
    u32 uVar7;
    HalVpeWDMAType_e HVar8;
    char *a9;
    unsigned long a15;
    HalQueryInputConfig_t *pHVar9;
    int iVar10;
    HalSclDmaColorType_e HVar11;
    unsigned long *pstCfg;
    HalSclDmaOutputBufferConfig_t *pHVar12;
    unsigned long uVar13;
    u32 uVar14;
    bool bVar15;
    u32 uVar16;

    pHVar9 = pstPro->pstInQ;
    pstCfg = (pstPro->stDmaBufCfg).u32Stride;
    pstPro->bFlip = (pstMhalCfg->stCtx).bFlip[pHVar9->enPortId];
    pstPro->bMirror = (pstMhalCfg->stCtx).bMirror[pHVar9->enPortId];
    pstPro->bSet = (pstMhalCfg->stCtx).bEn[pHVar9->enPortId];
    pstPro->CmdqHandler = pstMhalCfg->CmdqHandler;
    (pstPro->stOutputSizeCfg).u16Width = (pstMhalCfg->stCtx).stPortSizeCfg[pHVar9->enPortId].u16Width;
    (pstPro->stOutputSizeCfg).u16Height = (pstMhalCfg->stCtx).stPortSizeCfg[pHVar9->enPortId].u16Height;
    pstPro->enWdmaType = (pstMhalCfg->stCtx).enWdmaType[pHVar9->enPortId];
    DrvSclOsMemcpy(&pstPro->stDmaBufCfg,(pstMhalCfg->stCtx).stDmaBufCfg + pHVar9->enPortId,0x18);
    DrvSclOsMemcpy(pstCfg,(pstMhalCfg->stCtx).stDmaBufCfg[pstPro->pstInQ->enPortId].u32Stride,0xc);
    bVar1 = pstPro->bFlip;
    if (bVar1 == 1)
    {
        uVar3 = (pstPro->stOutputSizeCfg).u16Height;
        uVar14 = (pstPro->stDmaBufCfg).u32Stride[0] * (uVar3 - 1);
        uVar5 = (u32)(pstPro->stDmaBufCfg).u64PhyAddr[0];
        iVar10 = *(int *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 4);
        iVar4 = (uVar3 >> 1) - 1;
        *(u32 *)(pstPro->stDmaBufCfg).u64PhyAddr = uVar5 + uVar14;
        *(u32 *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 4) = iVar10 + (u32)((u32)(uVar5) + (u32)(uVar14) < (u32)(uVar5));
        uVar14 = (pstPro->stDmaBufCfg).u32Stride[1] * iVar4;
        uVar5 = (u32)(pstPro->stDmaBufCfg).u64PhyAddr[1];
        iVar10 = *(int *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 0xc);
        *(u32 *)((pstPro->stDmaBufCfg).u64PhyAddr + 1) = uVar5 + uVar14;
        *(u32 *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 0xc) = iVar10 + (u32)((u32)(uVar5) + (u32)(uVar14) < (u32)(uVar5));
        uVar5 = (pstPro->stDmaBufCfg).u32Stride[2] * iVar4;
        uVar14 = (u32)(pstPro->stDmaBufCfg).u64PhyAddr[2];
        iVar4 = *(int *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 0x14);
        *(u32 *)((pstPro->stDmaBufCfg).u64PhyAddr + 2) = uVar14 + uVar5;
        *(u32 *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 0x14) = iVar4 + (u32)((u32)(uVar14) + (u32)(uVar5) < (u32)(uVar14));
    }
    bVar2 = pstPro->bMirror;
    if (bVar2 != 0)
    {
        iVar4 = 3;
        puVar6 = (unsigned long *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 0x14);
        pHVar9 = pstPro->pstInQ;
        pHVar12 = &pstPro->stDmaBufCfg;
        do
        {
            puVar6 = puVar6 + 1;
            uVar13 = *puVar6;
            uVar5 = (u32)(pstMhalCfg->stCtx).stPortSizeCfg[pHVar9->enPortId].u16Width;
            if ((uVar13 - uVar5 & 0xf) == 0)
            {
                uVar13 = uVar5;
            }
            uVar5 = (u32)pHVar12->u64PhyAddr[0];
            iVar10 = *(int *)((int)pHVar12->u64PhyAddr + 4);
            iVar4 = iVar4 + -1;
            *(u32 *)pHVar12->u64PhyAddr = uVar5 + (uVar13 - 1);
            *(u32 *)((int)pHVar12->u64PhyAddr + 4) = iVar10 + (u32)((u32)(uVar5) + (u32)(uVar13 - 1) < (u32)(uVar5));
            pHVar12 = (HalSclDmaOutputBufferConfig_t *)(pHVar12->u64PhyAddr + 1);
        } while (iVar4 != 0);
    }
    pHVar9 = pstPro->pstInQ;
    iVar4 = 0;
    do
    {
        HVar11 = (pstMhalCfg->stCtx).enPortFormat[pHVar9->enPortId];
        if (HVar11 == E_HAL_SCLDMA_COLOR_YUYV422)
        {
            uVar13 = *pstCfg >> 1;
LAB_0001d1e2:
            *pstCfg = uVar13;
            if (iVar4 == 1)
            {
                uVar5 = (u32)(pstPro->stDmaBufCfg).u64PhyAddr[0];
                iVar10 = *(int *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 4);
                *(u32 *)((pstPro->stDmaBufCfg).u64PhyAddr + 1) = uVar5 + 0x10;
                *(u32 *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 0xc) = iVar10 + (u32)(0xffffffef < uVar5) ;
            }
        }
        else if ((E_HAL_SCLDMA_COLOR_YUVSep420 < HVar11) && (HVar11 != E_HAL_SCLDMA_COLOR_NUM))
        {
            uVar13 = *pstCfg >> 2;
            goto LAB_0001d1e2;
        }
        iVar4 = iVar4 + 1;
        pstCfg = pstCfg + 1;
        if (iVar4 == 3)
        {
            uVar13 = (pstPro->stDmaBufCfg).u32Stride[0];
            uVar5 = (u32)gbDbgMessageLv[8];
            bVar15 = uVar13 != (pstMhalCfg->stCtx).stPortSizeCfg[pHVar9->enPortId].u16Width;
            pstPro->bLineOffset = bVar15;
            if ((int)(uVar5 << 0x1e) < 0)
            {
                HVar8 = pstPro->enWdmaType;
                if (gbDbgMessageLv[6] == 0)
                {
                    if (HVar8 == E_HAL_VPE_WDMA_TYPE_NORMAL)
                    {
                        a9 = "NORMAL";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL)
                    {
                        a9 = "DUAL";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
                    {
                        a9 = "RING";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
                    {
                        a9 = "IMI";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI)
                    {
                        a9 = "EMI";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
                    {
                        a9 = "REMI";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY)
                    {
                        a9 = "LOW";
                    }
                    else
                    {
                        a9 = "UNKNOWN";
                    }
                    uVar16 = (u32)(pstPro->stDmaBufCfg).u64PhyAddr[2];
                    uVar7 = *(u32 *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 0x14);
                    a15 = (pstPro->stDmaBufCfg).u32Stride[2];
                    a0 = "\0017[HALSCL]%40s @:%d, Id:%d, bLoffset:%d, Flip:%d, Mir:%d, bSet:%d, Height:%d, Wdma:%s, Phy:(0x%llx, 0x%llx, 0x%llx), Stride:(%d, %d, %d)\n" ;
                }
                else
                {
                    if (HVar8 == E_HAL_VPE_WDMA_TYPE_NORMAL)
                    {
                        a9 = "NORMAL";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL)
                    {
                        a9 = "DUAL";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
                    {
                        a9 = "RING";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
                    {
                        a9 = "IMI";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI)
                    {
                        a9 = "EMI";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
                    {
                        a9 = "REMI";
                    }
                    else if (HVar8 == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY)
                    {
                        a9 = "LOW";
                    }
                    else
                    {
                        a9 = "UNKNOWN";
                    }
                    uVar16 = (u32)(pstPro->stDmaBufCfg).u64PhyAddr[2];
                    uVar7 = *(u32 *)((int)(pstPro->stDmaBufCfg).u64PhyAddr + 0x14);
                    a15 = (pstPro->stDmaBufCfg).u32Stride[2];
                    a0 = "\0014[HALSCL]%40s @:%d, Id:%d, bLoffset:%d, Flip:%d, Mir:%d, bSet:%d, Height:%d, Wdma:%s, Phy:(0x%llx, 0x%llx, 0x%llx), Stride:(%d, %d, %d)\n" ;
                }
                CamOsPrintf(a0,__FUNCTION__,0x1f9,pHVar9->enPortId,(u32)bVar15, (u32)bVar1,(u32)bVar2,(u32)pstPro->bSet, (u32)(pstPro->stOutputSizeCfg).u16Height,a9,(pstPro->stDmaBufCfg).u64PhyAddr[0] ,(pstPro->stDmaBufCfg).u64PhyAddr[1],(((u64)(u32)(uVar7) << 32) | (u32)(uVar16)),uVar13, (pstPro->stDmaBufCfg).u32Stride[1],a15);
            }
            return;
        }
    } while( true );
}

void __HalSclSetBufferConfigToHwHandler(HalSetProcessConfig_t *pstPro, HalSclHwCtxConfig_t *pstHwCfg)
{
    HalSclHwPortConfig_t *pstCfg;

    pstCfg = pstHwCfg->stPortCfg + pstPro->pstInQ->enPortId;
    pstCfg->bFlip = pstPro->bFlip;
    pstCfg->bMirror = pstPro->bMirror;
    pstCfg->bLineOffset = pstPro->bLineOffset;
    DrvSclOsMemcpy(pstCfg,&pstPro->stDmaBufCfg,0xa8);
}

void __HalSclGetPortImageInfoByMhalHandler(HalSetImageConfig_t *pstRot, MhalSclHandleConfig_t *pstMhalCfg)
{
    u8 uVar1;
    u8 uVar2;
    u8 *puVar3;
    HalQueryInputConfig_t *pHVar4;
    HalVpeSclRotationType_e HVar5;
    char *pcVar6;

    pHVar4 = pstRot->pstInQ;
    uVar1 = (pstMhalCfg->stCtx).bFlip[pHVar4->enPortId];
    pstRot->bFlip = uVar1;
    uVar2 = (pstMhalCfg->stCtx).bMirror[pHVar4->enPortId];
    pstRot->bMirror = uVar2;
    HVar5 = (pstMhalCfg->stCtx).enRot[pHVar4->enPortId];
    pstRot->enRot = HVar5;
    pstRot->CmdqHandler = pstMhalCfg->CmdqHandler;
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            if (HVar5 == E_HAL_SCL_ROTATION_Off)
            {
                pcVar6 = "OFF";
            }
            else if (HVar5 == E_HAL_SCL_ROTATION_90)
            {
                pcVar6 = "90";
            }
            else if (HVar5 == E_HAL_SCL_ROTATION_180)
            {
                pcVar6 = "180";
            }
            else if (HVar5 == E_HAL_SCL_ROTATION_270)
            {
                pcVar6 = "270";
            }
            else
            {
                pcVar6 = "UNKNOWN";
            }
            puVar3 = "\0017[HALSCL]%40s @:%d, Flip:%d, Mir:%d, Rot=%s\n";
        }
        else
        {
            if (HVar5 == E_HAL_SCL_ROTATION_Off)
            {
                pcVar6 = "OFF";
            }
            else if (HVar5 == E_HAL_SCL_ROTATION_90)
            {
                pcVar6 = "90";
            }
            else if (HVar5 == E_HAL_SCL_ROTATION_180)
            {
                pcVar6 = "180";
            }
            else if (HVar5 == E_HAL_SCL_ROTATION_270)
            {
                pcVar6 = "270";
            }
            else
            {
                pcVar6 = "UNKNOWN";
            }
            puVar3 = "\0014[HALSCL]%40s @:%d, Flip:%d, Mir:%d, Rot=%s\n";
        }
        CamOsPrintf(puVar3,__FUNCTION__,0xbe,uVar1,uVar2,pcVar6);
    }
}

void __HalSclGetDmaPortInfoByMhalHandler(HalSetDmaConfig_t *pstDma, MhalSclHandleConfig_t *pstMhalCfg)
{
    HalQueryInputConfig_t *pHVar1;

    pHVar1 = pstDma->pstInQ;
    pstDma->enCompress = (pstMhalCfg->stCtx).enCompress[pHVar1->enPortId];
    pstDma->enPortFormat = (pstMhalCfg->stCtx).enPortFormat[pHVar1->enPortId];
    pstDma->enWdmaType = (pstMhalCfg->stCtx).enWdmaType[pHVar1->enPortId];
    pstDma->u16MatchLine = (pstMhalCfg->stCtx).u16MatchLine[pHVar1->enPortId];
    pstDma->CmdqHandler = pstMhalCfg->CmdqHandler;
}

void __HalSclSetDmaConfigToHwHandler(HalSetDmaConfig_t *pstDma, HalSclHwCtxConfig_t *pstHwCfg)
{
    HalPixelCompressMode_e HVar1;
    u8 *puVar2;
    HalSclDmaColorType_e HVar3;
    char *pcVar4;
    HalVpeWDMAType_e HVar5;
    char *pcVar6;
    u32 uVar7;
    char *pcVar8;
    HalVpeDmaPort_e HVar9;

    HVar9 = pstDma->pstInQ->enPortId;
    uVar7 = (u32)gbDbgMessageLv[8];
    pstHwCfg->stPortCfg[HVar9].enCompress = pstDma->enCompress;
    pstHwCfg->stPortCfg[HVar9].enPortFormat = pstDma->enPortFormat;
    HVar5 = pstDma->enWdmaType;
    pstHwCfg->stPortCfg[HVar9].enWdmaType = HVar5;
    if ((int)(uVar7 << 0x1d) < 0)
    {
        HVar1 = pstHwCfg->stPortCfg[HVar9].enCompress;
        if (gbDbgMessageLv[6] == 0)
        {
            if (HVar1 == E_HAL_COMPRESS_MODE_NONE)
            {
                pcVar8 = "NONE";
            }
            else if (HVar1 == E_HAL_COMPRESS_MODE_SEG)
            {
                pcVar8 = "SEG";
            }
            else if (HVar1 == E_HAL_COMPRESS_MODE_LINE)
            {
                pcVar8 = "LINE";
            }
            else if (HVar1 == E_HAL_COMPRESS_MODE_FRAME)
            {
                pcVar8 = "FRAME";
            }
            else
            {
                pcVar8 = "UNKNOWN";
                if (HVar1 == E_HAL_COMPRESS_MODE_BUTT)
                {
                    pcVar8 = "BUTT";
                }
            }
            HVar3 = pstHwCfg->stPortCfg[HVar9].enPortFormat;
            if (HVar3 == E_HAL_SCLDMA_COLOR_YUYV422)
            {
                pcVar4 = "DMA YUYV422";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_YVYU422)
            {
                pcVar4 = "DMA YVYU422";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_NV12)
            {
                pcVar4 = "DMA NV12";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_NV21)
            {
                pcVar4 = "DMA NV21";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_YCSep422)
            {
                pcVar4 = "DMA YCSep422";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_YUVSep422)
            {
                pcVar4 = "DMA YUVSep422";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_YUVSep420)
            {
                pcVar4 = "DMA YUVSep420";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_ARGB)
            {
                pcVar4 = "DMA ARGB";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_ABGR)
            {
                pcVar4 = "DMA ABGR";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_RGBA)
            {
                pcVar4 = "DMA RGBA";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_BGRA)
            {
                pcVar4 = "DMA BGRA";
            }
            else
            {
                pcVar4 = "UNKNOWN";
            }
            if (HVar5 == E_HAL_VPE_WDMA_TYPE_NORMAL)
            {
                pcVar6 = "NORMAL";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL)
            {
                pcVar6 = "DUAL";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
            {
                pcVar6 = "RING";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
            {
                pcVar6 = "IMI";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI)
            {
                pcVar6 = "EMI";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
            {
                pcVar6 = "REMI";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY)
            {
                pcVar6 = "LOW";
            }
            else
            {
                pcVar6 = "UNKNOWN";
            }
            puVar2 = "\0017[HALSCL]%40s @:%d, Id:%d Compress:%s, Fmt:%s, Wdma=%s \n";
        }
        else
        {
            if (HVar1 == E_HAL_COMPRESS_MODE_NONE)
            {
                pcVar8 = "NONE";
            }
            else if (HVar1 == E_HAL_COMPRESS_MODE_SEG)
            {
                pcVar8 = "SEG";
            }
            else if (HVar1 == E_HAL_COMPRESS_MODE_LINE)
            {
                pcVar8 = "LINE";
            }
            else if (HVar1 == E_HAL_COMPRESS_MODE_FRAME)
            {
                pcVar8 = "FRAME";
            }
            else
            {
                pcVar8 = "UNKNOWN";
                if (HVar1 == E_HAL_COMPRESS_MODE_BUTT)
                {
                    pcVar8 = "BUTT";
                }
            }
            HVar3 = pstHwCfg->stPortCfg[HVar9].enPortFormat;
            if (HVar3 == E_HAL_SCLDMA_COLOR_YUYV422)
            {
                pcVar4 = "DMA YUYV422";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_YVYU422)
            {
                pcVar4 = "DMA YVYU422";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_NV12)
            {
                pcVar4 = "DMA NV12";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_NV21)
            {
                pcVar4 = "DMA NV21";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_YCSep422)
            {
                pcVar4 = "DMA YCSep422";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_YUVSep422)
            {
                pcVar4 = "DMA YUVSep422";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_YUVSep420)
            {
                pcVar4 = "DMA YUVSep420";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_ARGB)
            {
                pcVar4 = "DMA ARGB";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_ABGR)
            {
                pcVar4 = "DMA ABGR";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_RGBA)
            {
                pcVar4 = "DMA RGBA";
            }
            else if (HVar3 == E_HAL_SCLDMA_COLOR_BGRA)
            {
                pcVar4 = "DMA BGRA";
            }
            else
            {
                pcVar4 = "UNKNOWN";
            }
            if (HVar5 == E_HAL_VPE_WDMA_TYPE_NORMAL)
            {
                pcVar6 = "NORMAL";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL)
            {
                pcVar6 = "DUAL";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
            {
                pcVar6 = "RING";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
            {
                pcVar6 = "IMI";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI)
            {
                pcVar6 = "EMI";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
            {
                pcVar6 = "REMI";
            }
            else if (HVar5 == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY)
            {
                pcVar6 = "LOW";
            }
            else
            {
                pcVar6 = "UNKNOWN";
            }
            puVar2 = "\0014[HALSCL]%40s @:%d, Id:%d Compress:%s, Fmt:%s, Wdma=%s \n";
        }
        CamOsPrintf(puVar2,__FUNCTION__,0xd7,pstDma->pstInQ->enPortId,pcVar8,pcVar4 ,pcVar6);
    }
}

HalSclQueryRet_e __HalSclCheckPortSrcSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg)
{
    HalSclQueryRet_e HVar1;
    HalVpeDmaPort_e HVar2;

    HVar2 = pstSize->pstInQ->enPortId;
    if ((pstSize->stSrcSizeCfg).u16Height != pstHwCfg->stPortCfg[HVar2].stSrcSizeCfg.u16Height)
    {
        return E_HAL_QUERY_SCL_OK;
    }
    if ((pstSize->stSrcSizeCfg).u16Width == pstHwCfg->stPortCfg[HVar2].stSrcSizeCfg.u16Width)
    {
        HVar1 = E_HAL_QUERY_SCL_NONEED;
    }
    else
    {
        HVar1 = E_HAL_QUERY_SCL_OK;
    }
    return HVar1;
}

HalSclQueryRet_e __HalSclCheckPortPreCropSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg)
{
    HalSclQueryRet_e HVar1;
    HalVpeDmaPort_e HVar2;

    HVar2 = pstSize->pstInQ->enPortId;
    if (((((pstSize->stPreCropCfg).stCropWin.u16Height == pstHwCfg->stPortCfg[HVar2].stPreCropCfg.stCropWin.u16Height) && ((pstSize->stPreCropCfg).stCropWin.u16Width == pstHwCfg->stPortCfg[HVar2].stPreCropCfg.stCropWin.u16Width)) && ((pstSize->stPreCropCfg).stCropWin.u16X == pstHwCfg->stPortCfg[HVar2].stPreCropCfg.stCropWin.u16X)) && ((pstSize->stPreCropCfg).stCropWin.u16Y == pstHwCfg->stPortCfg[HVar2].stPreCropCfg.stCropWin.u16Y))
    {
        if ((pstSize->stPreCropCfg).bCropEn == pstHwCfg->stPortCfg[HVar2].stPreCropCfg.bCropEn)
        {
            HVar1 = E_HAL_QUERY_SCL_NONEED;
        }
        else
        {
            HVar1 = E_HAL_QUERY_SCL_OK;
        }
        return HVar1;
    }
    return E_HAL_QUERY_SCL_OK;
}

HalSclQueryRet_e __HalSclCheckPortHVSPOutSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg)
{
    HalSclQueryRet_e HVar1;
    HalVpeDmaPort_e HVar2;

    HVar2 = pstSize->pstInQ->enPortId;
    if ((pstSize->stHvspOutputSizeCfg).u16Height != pstHwCfg->stPortCfg[HVar2].stHvspOutputSizeCfg.u16Height)
    {
        return E_HAL_QUERY_SCL_OK;
    }
    if ((pstSize->stHvspOutputSizeCfg).u16Width == pstHwCfg->stPortCfg[HVar2].stHvspOutputSizeCfg.u16Width)
    {
        HVar1 = E_HAL_QUERY_SCL_NONEED;
    }
    else
    {
        HVar1 = E_HAL_QUERY_SCL_OK;
    }
    return HVar1;
}

HalSclQueryRet_e __HalSclCheckInputRation(HalSetInputConfig_t *pstInput)
{
    HalSclQueryRet_e HVar1;

    if (pstInput->bBind == 0)
    {
        HVar1 = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        HVar1 = E_HAL_QUERY_SCL_OK;
    }
    if ((pstInput->enPortFormat != E_HAL_SCLDMA_COLOR_ARGB) && (gbPtgen == 0))
    {
        HVar1 = E_HAL_QUERY_SCL_NONEED;
    }
    return HVar1;
}

HalSclQueryRet_e __HalSclCheckSizeRation(HalSetSizeConfig_t *pstSize)
{
    HalSclQueryRet_e HVar1;
    char *a0;
    u32 uVar2;
    int a2;
    u32 a7;
    HalQueryInputConfig_t *pHVar3;
    u32 a5;
    u32 a4;

    uVar2 = (u32)(pstSize->stPostCropCfg).stCropWin.u16Width;
    if (pstSize->bBind == 0)
    {
        HVar1 = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        HVar1 = E_HAL_QUERY_SCL_OK;
    }
    if (((int)(uVar2 << 0x1f) < 0) || (0xa80 < uVar2))
    {
        pHVar3 = pstSize->pstInQ;
        a2 = 0x23f;
        a0 = "\0014\x1b[1;31m[HALSCL]%s @%d  Id:%d, CropWidth:%d Must be %d align or Small than %d\n\x1b[m";
    }
    else
    {
        uVar2 = (u32)(pstSize->stPostCropCfg).stCropWin.u16Height;
        if ((-1 < (int)(uVar2 << 0x1f)) && (uVar2 < 0xa81))
        {
            if ((pstSize->stPreCropCfg).bCropEn == 0)
            {
                return HVar1;
            }
            if (pstSize->bCheckSizeRation == 0)
            {
                return HVar1;
            }
            uVar2 = (u32)(pstSize->stSrcSizeCfg).u16Width;
            a4 = (u32)(pstSize->stPreCropCfg).stCropWin.u16Width;
            a7 = (u32)(pstSize->stSrcSizeCfg).u16Height;
            a5 = (u32)(pstSize->stPreCropCfg).stCropWin.u16Height;
            if ((a4 <= uVar2) && (a5 <= a7))
            {
                return HVar1;
            }
            CamOsPrintf("\0014\x1b[1;31m[HALSCL]%s @%d Id:%d, Corp(%d %d)is bigger Src(%d %d)\n\x1b[m", __FUNCTION__,0x255,pstSize->pstInQ->enPortId,a4,a5,uVar2,a7);
            return E_HAL_QUERY_SCL_SIZEERR;
        }
        a0 = "\0014\x1b[1;31m[HALSCL]%s @%d Id:%d, CropHeight:%d Must be %d align or Small than %d\n\x1b[m";
        pHVar3 = pstSize->pstInQ;
        a2 = 0x24a;
    }
    CamOsPrintf(a0,__FUNCTION__,a2,pHVar3->enPortId,uVar2,2,0xa80);
    return E_HAL_QUERY_SCL_SIZEERR;
}

HalSclQueryRet_e __HalSclCheckSizeNeedChange(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHwCfg)
{
    HalSclQueryRet_e HVar1;
    HalSclQueryRet_e HVar2;

    HVar1 = __HalSclCheckPortSrcSizeInfo(pstSize,pstHwCfg);
    HVar2 = E_HAL_QUERY_SCL_OK;
    if ((HVar1 != E_HAL_QUERY_SCL_OK) && (HVar1 = __HalSclCheckPortPreCropSizeInfo(pstSize,pstHwCfg), HVar2 = E_HAL_QUERY_SCL_OK, HVar1 != E_HAL_QUERY_SCL_OK))
    {
        HVar2 = __HalSclCheckPortHVSPOutSizeInfo(pstSize,pstHwCfg);
        if (HVar2 == E_HAL_QUERY_SCL_OK)
        {
            HVar2 = E_HAL_QUERY_SCL_OK;
        }
        else
        {
            HVar2 = E_HAL_QUERY_SCL_NONEED;
        }
    }
    return HVar2;
}

HalSclQueryRet_e __HalSclCheckImageRation(HalSetImageConfig_t *pstRot)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstRot->bBind)
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    if (pstRot->enRot == E_HAL_SCL_ROTATION_90 || pstRot->enRot == E_HAL_SCL_ROTATION_270)
    {
        SCL_ERR("[HALSCL]%s @%d Id:%d, enRot:%s HWSupport:%d, Not Support\n", __FUNCTION__, 0x215, pstRot->pstInQ->enPortId, PARSING_SCL_IF_ROT(pstRot->enRot), 0);
        enRet = E_HAL_QUERY_SCL_NOTSUPPORT;
    }
    return enRet;
}

HalSclQueryRet_e __HalSclCheckDmaRation(HalSetDmaConfig_t *pstDma)
{
    HalSclQueryRet_e HVar1;

    if (pstDma->bBind == 0)
    {
        HVar1 = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        HVar1 = E_HAL_QUERY_SCL_OK;
    }
    if (pstDma->enCompress != E_HAL_COMPRESS_MODE_NONE)
    {
        CamOsPrintf("\0014\x1b[1;31m[HALSCL]%s @%d Id:%d, Compress Not Support\n\x1b[m", __FUNCTION__,0x224,pstDma->pstInQ->enPortId);
        HVar1 = E_HAL_QUERY_SCL_NOTSUPPORT;
    }
    return HVar1;
}

HalSclQueryRet_e __HalSclCheckProcessRation(HalSetProcessConfig_t *pstPro)
{
    HalSclQueryRet_e HVar1;
    u32 a4;

    if (pstPro->bBind == 0)
    {
        HVar1 = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        HVar1 = E_HAL_QUERY_SCL_OK;
    }
    if ((pstPro->bLineOffset != 0) && (a4 = (pstPro->stDmaBufCfg).u32Stride[0], (a4 & 0xf) != 0))
    {
        CamOsPrintf("\0014\x1b[1;31m[HALSCL] %s @%d Id:%d, Stride:%lu, Must be %d align\n\x1b[m", __FUNCTION__,0x282,pstPro->pstInQ->enPortId,a4,0x10);
        HVar1 = E_HAL_QUERY_SCL_SIZEERR;
    }
    if (pstPro->bSet == 0)
    {
        HVar1 = E_HAL_QUERY_SCL_NONEED;
    }
    return HVar1;
}

void _HalSclSetInputCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler   = (HalSclHandlerConfig_t *)pCtx;
    HalSetInputConfig_t *  pstInput     = (HalSetInputConfig_t *)pCfg;
    HalSclHwCtxConfig_t *  pstHwHandler = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[HALSCL]%s @:%d, Id:%d, @:%llu\n", __FUNCTION__, 0x2ce, pstInput->pstInQ->enPortId, DrvSclOsGetSystemTimeStamp());
    HalSclHwSetInputConfig(pstHandler, pstInput);
    __HalSclSetInputConfigToHwHandler(pstInput, pstHwHandler);
}

void _HalSclSetSizeCfg(void *pCtx, void *pCfg)
{
    u8 *puVar1;
    HalSclHwCtxConfig_t *pstHwCfg;
    u32 uVar2;
    u64 uVar3;

    pstHwCfg = *(HalSclHwCtxConfig_t **)((int)pCtx + 0x14);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1d) < 0)
    {
        uVar2 = *(u32 *)(*(int *)pCfg + 4);
        if (gbDbgMessageLv[6] == 0)
        {
            uVar3 = DrvSclOsGetSystemTimeStamp();
            puVar1 = "\0017[HALSCL]%s @:%d, Id:%d, @:%llu\n";
        }
        else
        {
            uVar3 = DrvSclOsGetSystemTimeStamp();
            puVar1 = "\0014[HALSCL]%s @:%d, Id:%d, @:%llu\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x2c1,uVar2,uVar3);
    }
    HalSclHwSetSizeConfig(pCtx,pCfg);
    __HalSclSetSizeConfigToHwHandler(pCfg,pstHwCfg);
}

void _HalSclSetRotationCfg(void *pCtx, void *pCfg)
{
    int iVar1;

    iVar1 = *(int *)((int)pCtx + 0x14);
    HalSclDmaSetRot(pCtx,pCfg);
    HalSclDmaSetMirror(pCtx,pCfg);
    HalSclDmaSetFlip(pCtx,pCfg);
    *(u32 *)(*(int *)(*(int *)pCfg + 4) * 0xf0 + iVar1 + 0xe4) = *(u32 *)((int)pCfg + 8) ;
    *(u8 *)(*(int *)(*(int *)pCfg + 4) * 0xf0 + iVar1 + 0xea) = *(u8 *)((int)pCfg + 0xd);
    *(u8 *)(*(int *)(*(int *)pCfg + 4) * 0xf0 + iVar1 + 0xe9) = *(u8 *)((int)pCfg + 0xc);
}

void _HalSclSetMirrorFlipCfg(void *pCtx, void *pCfg)
{
    u8 uVar1;
    u8 uVar2;
    u8 *puVar3;
    int iVar4;
    u32 uVar5;
    u64 uVar6;

    iVar4 = *(int *)((int)pCtx + 0x14);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1d) < 0)
    {
        uVar2 = *(u8 *)((int)pCfg + 0xc);
        uVar1 = *(u8 *)((int)pCfg + 0xd);
        uVar5 = *(u32 *)(*(int *)pCfg + 4);
        if (gbDbgMessageLv[6] == 0)
        {
            uVar6 = DrvSclOsGetSystemTimeStamp();
            puVar3 = "\0017[HALSCL]%s @:%d, Id:%d, bMirro:%d, bFlip:%d @%llu\n";
        }
        else
        {
            uVar6 = DrvSclOsGetSystemTimeStamp();
            puVar3 = "\0014[HALSCL]%s @:%d, Id:%d, bMirro:%d, bFlip:%d @%llu\n";
        }
        CamOsPrintf(puVar3,__FUNCTION__,0x2a2,uVar5,uVar2,uVar1,uVar6);
    }
    HalSclDmaSetMirror(pCtx,pCfg);
    HalSclDmaSetFlip(pCtx,pCfg);
    *(u8 *)(*(int *)(*(int *)pCfg + 4) * 0xf0 + iVar4 + 0xea) = *(u8 *)((int)pCfg + 0xd);
    *(u8 *)(*(int *)(*(int *)pCfg + 4) * 0xf0 + iVar4 + 0xe9) = *(u8 *)((int)pCfg + 0xc);
}

void _HalSclSetDmaCfg(void *pCtx, void *pCfg)
{
    u8 *puVar1;
    HalSclHwCtxConfig_t *pstHwCfg;
    u32 uVar2;
    u64 uVar3;

    pstHwCfg = *(HalSclHwCtxConfig_t **)((int)pCtx + 0x14);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1d) < 0)
    {
        uVar2 = *(u32 *)(*(int *)pCfg + 4);
        if (gbDbgMessageLv[6] == 0)
        {
            uVar3 = DrvSclOsGetSystemTimeStamp();
            puVar1 = "\0017[HALSCL]%s @:%d, Id:%d, @:%llu\n";
        }
        else
        {
            uVar3 = DrvSclOsGetSystemTimeStamp();
            puVar1 = "\0014[HALSCL]%s @:%d, Id:%d, @:%llu\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x2b3,uVar2,uVar3);
    }
    HalSclDmaSetConfig(pCtx,pCfg);
    __HalSclSetDmaConfigToHwHandler(pCfg,pstHwCfg);
}

void _HalSclSetProcessCfg(void *pCtx, void *pCfg)
{
    u8 *puVar1;
    HalSclHwCtxConfig_t *pstHwCfg;
    u32 uVar2;
    u64 uVar3;

    pstHwCfg = *(HalSclHwCtxConfig_t **)((int)pCtx + 0x14);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1d) < 0)
    {
        uVar2 = *(u32 *)(*(int *)pCfg + 4);
        if (gbDbgMessageLv[6] == 0)
        {
            uVar3 = DrvSclOsGetSystemTimeStamp();
            puVar1 = "\0017[HALSCL]%s @:%d, Id:%d,@:%llu \n";
        }
        else
        {
            uVar3 = DrvSclOsGetSystemTimeStamp();
            puVar1 = "\0014[HALSCL]%s @:%d, Id:%d,@:%llu \n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x2db,uVar2,uVar3);
    }
    HalSclDmaSetBufferConfig(pCtx,pCfg);
    __HalSclSetBufferConfigToHwHandler(pCfg,pstHwCfg);
}

void _HalSclFlipRegCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSetRegFilpConfig_t * pstCfg      = (HalSetRegFilpConfig_t *)pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[HALSCL]%s @:%d, Id:%d,@:%llu \n", __FUNCTION__, 743, pstCfg->pstInQ->enPortId,
            DrvSclOsGetSystemTimeStamp());
    HalSclHwRegFlip(pstHandler, pstCfg);
}

static void _HalSclQpHistogramCfg(void *pCtx, void *pCfg)
{
    u8 *puVar1;
    u32 uVar2;
    u64 uVar3;
    void *pvVar4;

    if ((int)((u32)gbDbgMessageLv[8] << 0x1d) < 0)
    {
        uVar2 = *(u32 *)(*(int *)pCfg + 4);
        pvVar4 = pCfg;
        if (gbDbgMessageLv[6] == 0)
        {
            uVar3 = DrvSclOsGetSystemTimeStamp();
            puVar1 = "\0017[%s][%s @ %d] Port [%d] @%llu\n";
        }
        else
        {
            uVar3 = DrvSclOsGetSystemTimeStamp();
            puVar1 = "\0014[%s][%s @ %d] Port [%d] @%llu\n";
        }
        CamOsPrintf(puVar1,"HAL_SCL_IF",__FUNCTION__,0x2f6,uVar2,pvVar4,uVar3);
    }
    HalSclHwGetQpHistogram(pCtx,pCfg);
}

HalSclQueryRet_e _HalSclGetInputCfg(void *pCtx, void *pCfg)
{
    char *a0;
    HalSclQueryRet_e HVar1;
    HalSetInputConfig_t *pstInput;
    int iVar2;
    MhalSclHandleConfig_t *pstMhalCfg;

    pstInput = *(HalSetInputConfig_t **)((int)pCfg + 0xc);
    pstMhalCfg = *(MhalSclHandleConfig_t **)((int)pCtx + 0x10);
    iVar2 = *(int *)((int)pCtx + 0x14);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            a0 = "\0017[HALSCL]%s @:%d, Id:%d\n";
        }
        else
        {
            a0 = "\0014[HALSCL]%s @:%d, Id:%d\n";
        }
        CamOsPrintf(a0,__FUNCTION__,0x34b,*(int *)((int)pCfg + 4));
    }
    pstInput->pstInQ = pCfg;
    pstInput->bBind = *(u8 *)(*(int *)((int)pCfg + 4) * 0xf0 + iVar2 + 0xed);
    pstInput->enInBind = *(HalVpeDmaPort_e *)(*(int *)((int)pCfg + 4) * 0xf0 + iVar2 + 0xdc);
    pstInput->enPortIPMux = *(HalSclIpMuxType_e *)(*(int *)((int)pCfg + 4) * 0xf0 + iVar2 + 0xd4);
    __HalSclGetInputInfoByMhalHandler(pstInput,pstMhalCfg);
    HVar1 = __HalSclCheckInputRation(pstInput);
    return HVar1;
}

HalSclQueryRet_e _HalSclGetSizeCfg(void *pCtx, void *pCfg)
{
    u8 *puVar1;
    HalSclQueryRet_e HVar2;
    HalSclQueryRet_e HVar3;
    HalSetSizeConfig_t *pstSize;
    HalSclHwCtxConfig_t *pstHwCfg;
    MhalSclHandleConfig_t *pstMhalCfg;

    pstSize = *(HalSetSizeConfig_t **)((int)pCfg + 0xc);
    pstMhalCfg = *(MhalSclHandleConfig_t **)((int)pCtx + 0x10);
    pstHwCfg = *(HalSclHwCtxConfig_t **)((int)pCtx + 0x14);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[HALSCL]%s @:%d, Id:%d\n";
        }
        else
        {
            puVar1 = "\0014[HALSCL]%s @:%d, Id:%d\n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x330,*(u32 *)((int)pCfg + 4));
    }
    pstSize->pstInQ = pCfg;
    pstSize->bBind = pstHwCfg->stPortCfg[*(int *)((int)pCfg + 4)].bBind;
    pstSize->enInBind = pstHwCfg->stPortCfg[*(int *)((int)pCfg + 4)].enInBind;
    pstSize->enOutBind = pstHwCfg->stPortCfg[*(int *)((int)pCfg + 4)].enOutBind;
    pstSize->enPortIPMux = pstHwCfg->stPortCfg[*(int *)((int)pCfg + 4)].enPortIPMux;
    __HalSclGetPortSizeInfoByMhalHandler(pstSize,pstMhalCfg);
    HVar2 = __HalSclCheckSizeRation(pstSize);
    if ((HVar2 == E_HAL_QUERY_SCL_OK) && (HVar3 = __HalSclCheckSizeNeedChange(pstSize,pstHwCfg), HVar3 == E_HAL_QUERY_SCL_NONEED))
    {
        HVar2 = E_HAL_QUERY_SCL_NONEED;
    }
    return HVar2;
}

HalSclQueryRet_e _HalSclGetImageCfg(void *pCtx, void *pCfg)
{
    char *a0;
    HalSclQueryRet_e HVar1;
    HalSetImageConfig_t *pstRot;
    MhalSclHandleConfig_t *pstMhalCfg;
    int iVar2;

    pstRot = *(HalSetImageConfig_t **)((int)pCfg + 0xc);
    pstMhalCfg = *(MhalSclHandleConfig_t **)((int)pCtx + 0x10);
    iVar2 = *(int *)((int)pCtx + 0x14);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            a0 = "\0017[HALSCL]%s @:%d\n";
        }
        else
        {
            a0 = "\0014[HALSCL]%s @:%d\n";
        }
        CamOsPrintf(a0,__FUNCTION__,0x304);
    }
    pstRot->pstInQ = pCfg;
    pstRot->bBind = *(u8 *)(*(int *)((int)pCfg + 4) * 0xf0 + iVar2 + 0xed);
    __HalSclGetPortImageInfoByMhalHandler(pstRot,pstMhalCfg);
    HVar1 = __HalSclCheckImageRation(pstRot);
    return HVar1;
}

HalSclQueryRet_e _HalSclGetDmaCfg(void *pCtx, void *pCfg)
{
    u16 uVar1;
    int iVar2;
    HalPixelCompressMode_e HVar3;
    char *pcVar4;
    u8 *puVar5;
    HalSclQueryRet_e HVar6;
    MhalSclHandleConfig_t *pstMhalCfg;
    HalVpeWDMAType_e HVar7;
    char *pcVar8;
    HalSclDmaColorType_e HVar9;
    char *pcVar10;
    HalSetDmaConfig_t *pstDma;

    pstDma = *(HalSetDmaConfig_t **)((int)pCfg + 0xc);
    pstMhalCfg = *(MhalSclHandleConfig_t **)((int)pCtx + 0x10);
    iVar2 = *(int *)((int)pCtx + 0x14);
    pstDma->pstInQ = pCfg;
    pstDma->bBind = *(u8 *)(*(int *)((int)pCfg + 4) * 0xf0 + iVar2 + 0xed);
    pstDma->bDmaEn = *(u8 *)(*(int *)((int)pCfg + 4) * 0xf0 + iVar2 + 0xeb);
    __HalSclGetDmaPortInfoByMhalHandler(pstDma,pstMhalCfg);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        HVar3 = pstDma->enCompress;
        HVar9 = pstDma->enPortFormat;
        HVar7 = pstDma->enWdmaType;
        if (gbDbgMessageLv[6] == 0)
        {
            if (HVar3 == E_HAL_COMPRESS_MODE_NONE)
            {
                pcVar4 = "NONE";
            }
            else if (HVar3 == E_HAL_COMPRESS_MODE_SEG)
            {
                pcVar4 = "SEG";
            }
            else if (HVar3 == E_HAL_COMPRESS_MODE_LINE)
            {
                pcVar4 = "LINE";
            }
            else if (HVar3 == E_HAL_COMPRESS_MODE_FRAME)
            {
                pcVar4 = "FRAME";
            }
            else if (HVar3 == E_HAL_COMPRESS_MODE_BUTT)
            {
                pcVar4 = "BUTT";
            }
            else
            {
                pcVar4 = "UNKNOWN";
            }
            if (HVar9 == E_HAL_SCLDMA_COLOR_YUYV422)
            {
                pcVar10 = "DMA YUYV422";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_YVYU422)
            {
                pcVar10 = "DMA YVYU422";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_NV12)
            {
                pcVar10 = "DMA NV12";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_NV21)
            {
                pcVar10 = "DMA NV21";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_YCSep422)
            {
                pcVar10 = "DMA YCSep422";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_YUVSep422)
            {
                pcVar10 = "DMA YUVSep422";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_YUVSep420)
            {
                pcVar10 = "DMA YUVSep420";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_ARGB)
            {
                pcVar10 = "DMA ARGB";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_ABGR)
            {
                pcVar10 = "DMA ABGR";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_RGBA)
            {
                pcVar10 = "DMA RGBA";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_BGRA)
            {
                pcVar10 = "DMA BGRA";
            }
            else
            {
                pcVar10 = "UNKNOWN";
            }
            if (HVar7 == E_HAL_VPE_WDMA_TYPE_NORMAL)
            {
                pcVar8 = "NORMAL";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL)
            {
                pcVar8 = "DUAL";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
            {
                pcVar8 = "RING";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
            {
                pcVar8 = "IMI";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI)
            {
                pcVar8 = "EMI";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
            {
                pcVar8 = "REMI";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY)
            {
                pcVar8 = "LOW";
            }
            else
            {
                pcVar8 = "UNKNOWN";
            }
            puVar5 = "\0017[HALSCL]%s @:%d, Id:%d, En:%d, Comp:%s, Fmt:%s, Wdma:%s, MatchV:%d\n";
            uVar1 = pstDma->u16MatchLine;
        }
        else
        {
            if (HVar3 == E_HAL_COMPRESS_MODE_NONE)
            {
                pcVar4 = "NONE";
            }
            else if (HVar3 == E_HAL_COMPRESS_MODE_SEG)
            {
                pcVar4 = "SEG";
            }
            else if (HVar3 == E_HAL_COMPRESS_MODE_LINE)
            {
                pcVar4 = "LINE";
            }
            else if (HVar3 == E_HAL_COMPRESS_MODE_FRAME)
            {
                pcVar4 = "FRAME";
            }
            else if (HVar3 == E_HAL_COMPRESS_MODE_BUTT)
            {
                pcVar4 = "BUTT";
            }
            else
            {
                pcVar4 = "UNKNOWN";
            }
            if (HVar9 == E_HAL_SCLDMA_COLOR_YUYV422)
            {
                pcVar10 = "DMA YUYV422";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_YVYU422)
            {
                pcVar10 = "DMA YVYU422";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_NV12)
            {
                pcVar10 = "DMA NV12";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_NV21)
            {
                pcVar10 = "DMA NV21";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_YCSep422)
            {
                pcVar10 = "DMA YCSep422";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_YUVSep422)
            {
                pcVar10 = "DMA YUVSep422";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_YUVSep420)
            {
                pcVar10 = "DMA YUVSep420";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_ARGB)
            {
                pcVar10 = "DMA ARGB";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_ABGR)
            {
                pcVar10 = "DMA ABGR";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_RGBA)
            {
                pcVar10 = "DMA RGBA";
            }
            else if (HVar9 == E_HAL_SCLDMA_COLOR_BGRA)
            {
                pcVar10 = "DMA BGRA";
            }
            else
            {
                pcVar10 = "UNKNOWN";
            }
            if (HVar7 == E_HAL_VPE_WDMA_TYPE_NORMAL)
            {
                pcVar8 = "NORMAL";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL)
            {
                pcVar8 = "DUAL";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
            {
                pcVar8 = "RING";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
            {
                pcVar8 = "IMI";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI)
            {
                pcVar8 = "EMI";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
            {
                pcVar8 = "REMI";
            }
            else if (HVar7 == E_HAL_VPE_WDMA_TYPE_LOW_LATENCY)
            {
                pcVar8 = "LOW";
            }
            else
            {
                pcVar8 = "UNKNOWN";
            }
            uVar1 = pstDma->u16MatchLine;
            puVar5 = "\0014[HALSCL]%s @:%d, Id:%d, En:%d, Comp:%s, Fmt:%s, Wdma:%s, MatchV:%d\n";
        }
        CamOsPrintf(puVar5,__FUNCTION__,0x322,*(u32 *)((int)pCfg + 4),pstDma->bDmaEn,pcVar4 ,pcVar10,pcVar8,uVar1);
    }
    HVar6 = __HalSclCheckDmaRation(pstDma);
    return HVar6;
}

HalSclQueryRet_e _HalSclGetProcessCfg(void *pCtx, void *pCfg)
{
    u8 *puVar1;
    HalSclQueryRet_e HVar2;
    HalSetProcessConfig_t *pstPro;
    MhalSclHandleConfig_t *pstMhalCfg;
    int iVar3;

    pstPro = *(HalSetProcessConfig_t **)((int)pCfg + 0xc);
    pstMhalCfg = *(MhalSclHandleConfig_t **)((int)pCtx + 0x10);
    iVar3 = *(int *)((int)pCtx + 0x14);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[HALSCL]%s @:%d, Id:%d, \n";
        }
        else
        {
            puVar1 = "\0014[HALSCL]%s @:%d, Id:%d, \n";
        }
        CamOsPrintf(puVar1,__FUNCTION__,0x360,*(u32 *)((int)pCfg + 4));
    }
    pstPro->pstInQ = pCfg;
    pstPro->bBind = *(u8 *)(*(int *)((int)pCfg + 4) * 0xf0 + iVar3 + 0xed);
    __HalSclGetProcessInfoByMhalHandler(pstPro,pstMhalCfg);
    __HalSclGetHandShakeInfoByMhalhandler(pstPro,pstMhalCfg);
    HVar2 = __HalSclCheckProcessRation(pstPro);
    return HVar2;
}

HalSclQueryRet_e _HalSclGetFlipRegCfg(void *pCtx, void *pCfg)
{
    char *a0;
    int iVar1;
    u32 *puVar2;
    u32 *puVar3;
    int iVar4;

    puVar2 = *(u32 **)((int)pCfg + 0xc);
    puVar3 = *(u32 **)((int)pCtx + 0x10);
    iVar4 = *(int *)((int)pCtx + 0x14);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            a0 = "\0017[HALSCL]%s @:%d, Id:%d\n";
        }
        else
        {
            a0 = "\0014[HALSCL]%s @:%d, Id:%d\n";
        }
        CamOsPrintf(a0,__FUNCTION__,0x375,*(int *)((int)pCfg + 4));
    }
    *puVar2 = pCfg;
    puVar2[1] = *puVar3;
    iVar1 = 0;
    do
    {
        if (*(char *)(iVar1 * 0xf0 + iVar4 + 0xed) != 0)
        {
            *(u8 *)((int)puVar2 + iVar1 + 8) = *(u8 *)((int)puVar3 + iVar1 + 0x25f);
        }
        iVar1 = iVar1 + 1;
    } while (iVar1 != 3);
    return E_HAL_QUERY_SCL_OK;
}

static HalSclQueryRet_e _HalSclGetQpHistogramCfg(void *pCtx, void *pCfg)
{
    u8 *puVar1;
    u32 *puVar2;

    puVar2 = *(u32 **)((int)pCfg + 0xc);
    if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
    {
        if (gbDbgMessageLv[6] == 0)
        {
            puVar1 = "\0017[%s][%s @ %d] Port [%d]\n";
        }
        else
        {
            puVar1 = "\0014[%s][%s @ %d] Port [%d]\n";
        }
        CamOsPrintf(puVar1,"HAL_SCL_IF",__FUNCTION__,0x38d,*(u32 *)((int)pCfg + 4), pCfg);
    }
    *puVar2 = pCfg;
    return E_HAL_QUERY_SCL_OK;
}

static HalSclQueryRet_e _HalSclGetSwResetCfg(void *pCtx, void *pCfg)
{
    return E_HAL_QUERY_SCL_NONEED;
}

void _HalSclInitCallbackFunc(void)
{
    DrvSclOsMemset(gpfForSet,0,0x48);
    DrvSclOsMemset(gpfForPatch,0,0x48);
    gpfForSet[0][0] = _HalSclSetRotationCfg;
    gpfForSet[0][1] = _HalSclSetMirrorFlipCfg;
    gpfForSet[0][2] = _HalSclSetDmaCfg;
    gpfForSet[0][3] = _HalSclSetSizeCfg;
    gpfForSet[0][4] = _HalSclSetInputCfg;
    gpfForSet[0][5] = _HalSclSetProcessCfg;
    gpfForSet[0][6] = _HalSclFlipRegCfg;
    gpfForSet[0][7] = _HalSclQpHistogramCfg;
    gpfForSet[0][8] = NULL;
    gpfForGetInfo[0] = _HalSclGetImageCfg;
    gpfForGetInfo[1] = _HalSclGetImageCfg;
    gpfForGetInfo[2] = _HalSclGetDmaCfg;
    gpfForGetInfo[3] = _HalSclGetSizeCfg;
    gpfForGetInfo[4] = _HalSclGetInputCfg;
    gpfForGetInfo[5] = _HalSclGetProcessCfg;
    gpfForGetInfo[6] = _HalSclGetFlipRegCfg;
    gpfForGetInfo[7] = _HalSclGetQpHistogramCfg;
    gpfForGetInfo[8] = _HalSclGetSwResetCfg;
}

void _HalSclInitCallbackFuncCfgSize(void)
{
    DrvSclOsMemset(gu16PfCfgSize,0,0x12);
    gu16PfCfgSize[0] = 0x10;
    gu16PfCfgSize[1] = 0x10;
    gu16PfCfgSize[2] = 0x18;
    gu16PfCfgSize[3] = 0x48;
    gu16PfCfgSize[4] = 0x24;
    gu16PfCfgSize[5] = 200;
    gu16PfCfgSize[6] = 0xc;
    gu16PfCfgSize[7] = 8;
    gu16PfCfgSize[8] = 0;
}

inline unsigned char _HalSclQueryPortIdSupport(HalVpeDmaPort_e enPortId)
{
    unsigned char bRet = 0;

    if (enPortId < E_HAL_DMA_PORT_MAX)
    {
        bRet = 1;
    }
    return bRet;
}

void _HalSclQueryReturnSupport(HalQueryFuncConfig_t *pQFunc)
{
    u8 *puVar1;
    HalSclQueryFunction_e HVar2;
    u32 uVar3;

    HVar2 = (pQFunc->stInQ).enQF;
    if ((pQFunc->stInQ).u32CfgSize == (u32)gu16PfCfgSize[HVar2])
    {
        if ((HVar2 == E_HAL_QUERY_SCL_RESET) || ((pQFunc->stOutQ).pfForSet != NULL))
        {
            (pQFunc->stOutQ).enQueryRet = E_HAL_QUERY_SCL_OK;
            return;
        }
        (pQFunc->stOutQ).enQueryRet = E_HAL_QUERY_SCL_NOTSUPPORT;
        uVar3 = 0x3db;
        puVar1 = "\0014\x1b[1;31m[%s]%d NOTSUPPORT \n\x1b[m";
    }
    else
    {
        (pQFunc->stOutQ).enQueryRet = E_HAL_QUERY_SCL_CFGERR;
        uVar3 = 0x3ce;
        puVar1 = "\0014\x1b[1;31m[%s]%d Cfg size err \n\x1b[m";
    }
    CamOsPrintf(puVar1,__FUNCTION__,uVar3);
}

void _HalSclQueryGetCallback(HalQueryFuncConfig_t *pQFunc, HalVpeSclInstance_e enInst)
{
    HalSclQueryFunction_e HVar1;
    char *a3;
    HalVpeDmaPort_e a4;

    a4 = (pQFunc->stInQ).enPortId;
    HVar1 = (pQFunc->stInQ).enQF;
    if (a4 < E_HAL_DMA_PORT_MAX)
    {
        (pQFunc->stOutQ).pfForSet = gpfForSet[enInst][HVar1];
        (pQFunc->stOutQ).pfForPatch = gpfForPatch[enInst][HVar1];
    }
    else
    {
        if (HVar1 == E_HAL_QUERY_SCL_ROTATION)
        {
            a3 = "ROTATION";
        }
        else if (HVar1 == E_HAL_QUERY_SCL_MIRRORFLIP)
        {
            a3 = "MIRRORFLIP";
        }
        else if (HVar1 == E_HAL_QUERY_SCL_DMACONFIG)
        {
            a3 = "DMACONFIG";
        }
        else if (HVar1 == E_HAL_QUERY_SCL_SIZECONFIG)
        {
            a3 = "SIZECONFIG";
        }
        else if (HVar1 == E_HAL_QUERY_SCL_INPUTCONFIG)
        {
            a3 = "INPUTCONFIG";
        }
        else if (HVar1 == E_HAL_QUERY_SCL_PROCESS)
        {
            a3 = "PROCESS";
        }
        else if (HVar1 == E_HAL_QUERY_SCL_FLIPREG)
        {
            a3 = "FLIPREG";
        }
        else if (HVar1 == E_HAL_QUERY_SCL_QP_HISTOGRAM)
        {
            a3 = "QP_HIST";
        }
        else
        {
            a3 = "RESET";
            if (HVar1 != E_HAL_QUERY_SCL_RESET)
            {
                a3 = "UNKNOWN";
            }
        }
        CamOsPrintf("\0014\x1b[1;31m[%s]%d QFnc=%s, PortId=%d Not Suport \n\x1b[m", __FUNCTION__,0x3ea,a3,a4);
    }
}

HalSclQueryRet_e _HalSclQueryGetStruct(HalQueryInputConfig_t *pInQFunc, HalSclHandlerConfig_t *pHandler)
{
    HalSclQueryRet_e HVar1;

    if (gpfForGetInfo[pInQFunc->enQF] != NULL)
    {
        HVar1 = (*gpfForGetInfo[pInQFunc->enQF])(pHandler,pInQFunc);
        return HVar1;
    }
    CamOsPrintf("BUG: failure at %s:%d/%s()!\n", "/home/causer/swnas/workspace/ALL--ALKAID--ReleaseBuild/alkaid/sdk/mhal/chip_common/vpe/hal/infinity6b0/scl/src/hal_scl_if.c" ,0x3f5,__func__);
    CamOsPanic("BUG!");
    return E_HAL_QUERY_SCL_NOTSUPPORT;
}

void _HalSclCreateChannelInit(void *pCtx, void **pvCfg)
{
    HalSclQueryFunction_e HVar1;
    HalVpeDmaPort_e HVar2;
    int iVar3;
    HalQueryFuncConfig_t stQ;

    iVar3 = *(int *)((int)pCtx + 0x14);
    if (iVar3 != 0)
    {
        DrvSclOsMemset(&stQ,0,0x24);
        HVar2 = E_HAL_SCL_OUTPUT_PORT0;
        do
        {
            if (*(char *)(HVar2 * 0xf0 + iVar3 + 0xed) != 0)
            {
                HVar1 = E_HAL_QUERY_SCL_ROTATION;
                stQ.stInQ.enPortId = HVar2;
                do
                {
                    if (HVar1 != E_HAL_QUERY_SCL_MIRRORFLIP)
                    {
                        stQ.stInQ.u32CfgSize = (unsigned long)gu16PfCfgSize[HVar1];
                        stQ.stInQ.pCfg = pvCfg[HVar1];
                        stQ.stInQ.enQF = HVar1;
                        HalSclQuery(pCtx,&stQ);
                        if ((stQ.stOutQ.enQueryRet == E_HAL_QUERY_SCL_OK) && (stQ.stOutQ.pfForSet != NULL))
                        {
                            (*stQ.stOutQ.pfForSet)(pCtx,stQ.stInQ.pCfg);
                        }
                    }
                    HVar1 = HVar1 + E_HAL_QUERY_SCL_MIRRORFLIP;
                } while (HVar1 != E_HAL_QUERY_SCL_FLIPREG);
            }
            HVar2 = HVar2 + E_HAL_SCL_OUTPUT_PORT1;
        } while (HVar2 != E_HAL_DMA_PORT_MAX);
    }
}

void _HalSclInitCreateStruct(void **pvCfg, void *pCfg, HalSclQueryFunction_e enQF)
{
    pvCfg[enQF] = pCfg;
    DrvSclOsMemset(pCfg,0,(u32)gu16PfCfgSize[enQF]);
}

unsigned char _HalSclGetCreateRation(HalSclHandlerConfig_t *pstHandler)
{
    void *pvVar1;

    pvVar1 = pstHandler->pvSclMhalCtx;
    if ((*(int *)((int)pvVar1 + 0x2a0) == 0) && (*(int *)((int)pvVar1 + 0x2a8) == 0))
    {
        return (*(u32 *)((int)pvVar1 + 0x2ac) & 0x18) != 0;
    }
    return 1;
}

unsigned char _HalSclSetHvspSwap(HalSclHandlerConfig_t *pstHandler)
{
    if ((*(u32 *)((int)pstHandler->pvSclMhalCtx + 0x2ac) & 0x300) != 0)
    {
        HalSclSetHvsp1Swap(pstHandler,1);
    }
    HalSclSetHvsp2Swap(pstHandler,1);
    return 0;
}

void _HalSclGetBindInfo(void *pCtx)
{
    u8 *puVar1;
    u32 uVar2;
    int iVar3;
    u8 *puVar4;
    u32 uVar5;
    int iVar6;
    int iVar7;
    int iVar8;
    bool bVar9;

    iVar7 = *(int *)((int)pCtx + 0x14);
    iVar8 = *(int *)((int)pCtx + 0x10);
    if (iVar7 != 0)
    {
        uVar5 = 0;
        iVar6 = iVar7;
        do
        {
            *(u32 *)(iVar7 + 0x2d0) = 0;
            bVar9 = (1 << (uVar5 & 0xff) & *(u32 *)(iVar8 + 0x2ac)) != 0;
            *(bool *)(iVar6 + 0xed) = bVar9;
            *(bool *)(iVar6 + 0xeb) = bVar9;
            if (uVar5 == 2)
            {
                if ((*(u32 *)(iVar8 + 0x2ac) & 0x400) == 0)
                {
                    uVar2 = 3;
                }
                else
                {
                    uVar2 = 1;
                }
            }
            else
            {
                uVar2 = 3;
            }
            *(u32 *)(iVar6 + 0xdc) = uVar2;
            if (uVar5 == 0)
            {
                uVar2 = 2;
            }
            else if (uVar5 == 1)
            {
                uVar2 = 4;
            }
            else
            {
                uVar2 = 0;
            }
            *(u32 *)(iVar6 + 0xd8) = uVar2;
            if (uVar5 == 0)
            {
                iVar3 = 1;
            }
            else
            {
                iVar3 = 2;
            }
            *(int *)(iVar6 + 0xd4) = iVar3;
            if ((int)((u32)gbDbgMessageLv[8] << 0x1e) < 0)
            {
                if (iVar3 == 1)
                {
                    puVar4 = "ISP";
                }
                else
                {
                    puVar4 = "HVSP";
                }
                if (gbDbgMessageLv[6] == 0)
                {
                    puVar1 = "\0017[HALSCL]%s @:%d Id:%d, bBind=%d, bDamEn=%d, InBind:%d, OutBind:%d, IpMux=%s\n";
                }
                else
                {
                    puVar1 = "\0014[HALSCL]%s @:%d Id:%d, bBind=%d, bDamEn=%d, InBind:%d, OutBind:%d, IpMux=%s\n";
                }
                CamOsPrintf(puVar1,__FUNCTION__,0x461,uVar5,*(u8 *)(iVar6 + 0xed), *(u8 *)(iVar6 + 0xeb),*(u32 *)(iVar6 + 0xdc),uVar2,puVar4);
            }
            uVar5 = uVar5 + 1;
            iVar6 = iVar6 + 0xf0;
        } while (uVar5 != 3);
    }
}

void _HalSclDestoryRealTimeModeOrLastChannel(void *pCtx)
{
    u16 uVar1;
    short sVar2;

    sVar2 = 1;
    uVar1 = HalSclGetRegVal(0x1210ba);
    CamOsPrintf("\0014\x1b[1;31m[HALSCL]%s Destroy process fence %hx \n\x1b[m",__FUNCTION__,uVar1);
    HalSclForceCmdqIrq(pCtx,1);
    do
    {
        uVar1 = HalSclGetRegVal(0x1210b0);
        if (uVar1 == 0)
        {
            DrvSclOsDelayTask(2);
        }
        else
        {
            DrvSclOsDelayTask(2);
            uVar1 = HalSclGetRegVal(0x1210b0);
            if (uVar1 != 0) break;
        }
        sVar2 = sVar2 + 1;
    } while (sVar2 != 0x34);
    HalSclForceCmdqIrq(pCtx,0);
}

unsigned char HalSclCreateChannel(void *pCtx)
{
    u8 uVar1;
    char *a0;
    u64 a3;
    HalSetImageConfig_t stImg;
    HalSetDmaConfig_t stDma;
    HalSetInputConfig_t stInput;
    void *pvCfg[9];
    HalSetSizeConfig_t stSize;
    HalSetProcessConfig_t stPro;

    if (pCtx == NULL)
    {
        uVar1 = 1;
        CamOsPrintf("\0014\x1b[1;31m[HALSCL]%s @:%d Ctx is NULL\n\x1b[m",__FUNCTION__,0x4e0);
    }
    else
    {
        if ((int)((u32)gbDbgMessageLv[8] << 0x1d) < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                a3 = DrvSclOsGetSystemTimeStamp();
                a0 = "\0017[HALSCL]%s @:%d @:%llu\n";
            }
            else
            {
                a3 = DrvSclOsGetSystemTimeStamp();
                a0 = "\0014[HALSCL]%s @:%d @:%llu\n";
            }
            CamOsPrintf(a0,__FUNCTION__,0x4e4,a3);
        }
        uVar1 = _HalSclGetCreateRation(pCtx);
        if (uVar1 == 1)
        {
            CamOsPrintf("\0014\x1b[1;31m[HALSCL]%s @:%d Create is Fail\n\x1b[m",__FUNCTION__, 0x4e8);
            uVar1 = 1;
        }
        else
        {
            uVar1 = 0;
            _HalSclSetHvspSwap(pCtx);
            _HalSclGetBindInfo(pCtx);
            HalSclHwChanOpen(pCtx);
            _HalSclInitCreateStruct(pvCfg,&stImg,E_HAL_QUERY_SCL_ROTATION);
            _HalSclInitCreateStruct(pvCfg,&stDma,E_HAL_QUERY_SCL_DMACONFIG);
            _HalSclInitCreateStruct(pvCfg,&stSize,E_HAL_QUERY_SCL_SIZECONFIG);
            _HalSclInitCreateStruct(pvCfg,&stInput,E_HAL_QUERY_SCL_INPUTCONFIG);
            _HalSclInitCreateStruct(pvCfg,&stPro,E_HAL_QUERY_SCL_PROCESS);
            _HalSclCreateChannelInit(pCtx,pvCfg);
        }
    }
    return uVar1;
}

unsigned char HalSclQuery(void *pCtx, void *pCfg)
{
    u8 uVar1;
    char *pcVar2;
    HalSclQueryRet_e HVar3;
    int iVar4;
    char *pcVar5;
    int a3;
    int iVar6;
    u64 a5;

    if ((pCtx == NULL) || (pCfg == NULL))
    {
        CamOsPrintf("\0014\x1b[1;31m[HALSCL]%s @:%d Ctx or Cfg is NULL\n\x1b[m",__FUNCTION__,0x499);
        uVar1 = 1;
    }
    else
    {
        iVar6 = *(int *)((int)pCtx + 0x10);
        if ((int)((u32)gbDbgMessageLv[8] << 0x1f) < 0)
        {
            iVar4 = *(int *)pCfg;
            a3 = *(int *)((int)pCfg + 4);
            if (gbDbgMessageLv[6] == 0)
            {
                if (iVar4 == 0)
                {
                    pcVar5 = "ROTATION";
                }
                else if (iVar4 == 1)
                {
                    pcVar5 = "MIRRORFLIP";
                }
                else if (iVar4 == 2)
                {
                    pcVar5 = "DMACONFIG";
                }
                else if (iVar4 == 3)
                {
                    pcVar5 = "SIZECONFIG";
                }
                else if (iVar4 == 4)
                {
                    pcVar5 = "INPUTCONFIG";
                }
                else if (iVar4 == 5)
                {
                    pcVar5 = "PROCESS";
                }
                else if (iVar4 == 6)
                {
                    pcVar5 = "FLIPREG";
                }
                else if (iVar4 == 7)
                {
                    pcVar5 = "QP_HIST";
                }
                else
                {
                    pcVar5 = "RESET";
                    if (iVar4 != 8)
                    {
                        pcVar5 = "UNKNOWN";
                    }
                }
                a5 = DrvSclOsGetSystemTimeStamp();
                pcVar2 = "\0017[HALSCL]%s @:%d Id:%d, Query:%s @:%llu\n";
            }
            else
            {
                if (iVar4 == 0)
                {
                    pcVar5 = "ROTATION";
                }
                else if (iVar4 == 1)
                {
                    pcVar5 = "MIRRORFLIP";
                }
                else if (iVar4 == 2)
                {
                    pcVar5 = "DMACONFIG";
                }
                else if (iVar4 == 3)
                {
                    pcVar5 = "SIZECONFIG";
                }
                else if (iVar4 == 4)
                {
                    pcVar5 = "INPUTCONFIG";
                }
                else if (iVar4 == 5)
                {
                    pcVar5 = "PROCESS";
                }
                else if (iVar4 == 6)
                {
                    pcVar5 = "FLIPREG";
                }
                else if (iVar4 == 7)
                {
                    pcVar5 = "QP_HIST";
                }
                else
                {
                    pcVar5 = "UNKNOWN";
                    if (iVar4 == 8)
                    {
                        pcVar5 = "RESET";
                    }
                }
                a5 = DrvSclOsGetSystemTimeStamp();
                pcVar2 = "\0014[HALSCL]%s @:%d Id:%d, Query:%s @:%llu\n";
            }
            CamOsPrintf(pcVar2,__FUNCTION__,0x4a4,a3,pcVar5,a5);
        }
        DrvSclOsMemset((void *)((int)pCfg + 0x14),0,0x10);
        _HalSclQueryGetCallback(pCfg,*(HalVpeSclInstance_e *)(iVar6 + 0x2a0));
        _HalSclQueryReturnSupport(pCfg);
        if (*(int *)((int)pCfg + 0x14) == 0)
        {
            HVar3 = _HalSclQueryGetStruct(pCfg,pCtx);
            *(HalSclQueryRet_e *)((int)pCfg + 0x14) = HVar3;
        }
        iVar6 = *(int *)((int)pCfg + 0x14);
        if ((iVar6 != 0) && (iVar6 != 5))
        {
            if (iVar6 == 1)
            {
                pcVar5 = "CFGERR";
            }
            else if (iVar6 == 2)
            {
                pcVar5 = "SIZEERR";
            }
            else if (iVar6 == 3)
            {
                pcVar5 = "NOTSUPPORT";
            }
            else
            {
                pcVar5 = "UNKNOWN";
                if (iVar6 == 4)
                {
                    pcVar5 = "NOTBIND";
                }
            }
            iVar6 = *(int *)pCfg;
            if (iVar6 == 0)
            {
                pcVar2 = "ROTATION";
            }
            else if (iVar6 == 1)
            {
                pcVar2 = "MIRRORFLIP";
            }
            else if (iVar6 == 2)
            {
                pcVar2 = "DMACONFIG";
            }
            else if (iVar6 == 3)
            {
                pcVar2 = "SIZECONFIG";
            }
            else if (iVar6 == 4)
            {
                pcVar2 = "INPUTCONFIG";
            }
            else if (iVar6 == 5)
            {
                pcVar2 = "PROCESS";
            }
            else if (iVar6 == 6)
            {
                pcVar2 = "FLIPREG";
            }
            else if (iVar6 == 7)
            {
                pcVar2 = "QP_HIST";
            }
            else if (iVar6 == 8)
            {
                pcVar2 = "RESET";
            }
            else
            {
                pcVar2 = "UNKNOWN";
            }
            CamOsPrintf("\0014\x1b[1;31m[HALSCL]%s @:%d Id:%d, enQueryRet:%s enQF:%s\n\x1b[m", __FUNCTION__,0x4b5,*(int *)((int)pCfg + 4),pcVar5,pcVar2);
        }
        uVar1 = 0;
        if (*(int *)((int)pCfg + 0x14) == 5)
        {
            *(u32 *)((int)pCfg + 0x14) = 0;
            *(u32 *)((int)pCfg + 0x18) = 0;
            *(u32 *)((int)pCfg + 0x20) = 0;
        }
    }
    return uVar1;
}

unsigned char HalSclWaitDone(void *pCtx, HalSclWaitDoneType_e enWait)
{
    HalSclHwWaitDone((HalSclHandlerConfig_t *)pCtx, enWait);
    return 0;
}

unsigned char HalSclCloseHw(void *pCtx)
{
    u8 uVar1;
    char *a0;
    u64 a3;

    if (pCtx == NULL)
    {
        CamOsPrintf("\0014\x1b[1;31m[HALSCL]%s @:%d Ctx is NULL\n\x1b[m",__FUNCTION__,0x4c6);
        uVar1 = 1;
    }
    else
    {
        if ((int)((u32)gbDbgMessageLv[8] << 0x1d) < 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                a3 = DrvSclOsGetSystemTimeStamp();
                a0 = "\0017[HALSCL]%s @:%d @%llu\n";
            }
            else
            {
                a3 = DrvSclOsGetSystemTimeStamp();
                a0 = "\0014[HALSCL]%s @:%d @%llu\n";
            }
            CamOsPrintf(a0,__FUNCTION__,0x4c9,a3);
        }
        if (*(int *)(*(int *)((int)pCtx + 0x10) + 0x2a0) == 0)
        {
            _HalSclDestoryRealTimeModeOrLastChannel(pCtx);
            HalSclHwClose(pCtx);
        }
        uVar1 = 0;
    }
    return uVar1;
}

void HalSclInit(void)
{
    char *a0;
    u64 a3;

    if (gbSclHwInit == 0)
    {
        if (gbDbgMessageLv[0] != 0)
        {
            if (gbDbgMessageLv[6] == 0)
            {
                a3 = DrvSclOsGetSystemTimeStamp();
                a0 = "\0017[HALSCL]%s @:%d @%llu\n";
            }
            else
            {
                a3 = DrvSclOsGetSystemTimeStamp();
                a0 = "\0014[HALSCL]%s @:%d @%llu\n";
            }
            CamOsPrintf(a0,__FUNCTION__,0x502,a3);
        }
        gbSclHwInit = 1;
        _HalSclInitCallbackFunc();
        _HalSclInitCallbackFuncCfgSize();
        HalSclHwInit();
        return;
    }
}

void HalSclDeInit(void)
{
    if (gbSclHwInit)
    {
        SCL_DBG(gbDbgMessageLv[0], "[HALSCL]%s @:%d @%llu\n", __FUNCTION__, 0x50e, DrvSclOsGetSystemTimeStamp());
        HalSclHwDeInit();
        gbSclHwInit = 0;
    }
}
