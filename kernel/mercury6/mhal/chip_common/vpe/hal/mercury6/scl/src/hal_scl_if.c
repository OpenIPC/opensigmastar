#include "../../../common/inc/hal_scl_common_all.h"
#include "../../../../drv/scl/inc/linux/drv_scl_os.h"
#include "../../../../drv/scl/inc/scl_dbg.h"
#include "../../../common/inc/hal_scl_enum.h"
#include "../inc/hal_scl_st.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_scl.h"
#include "../inc/hal_scl_irq.h"

unsigned char gbDbgMessageLv[9];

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

#define HAL_SCL_IF_BUG()                                                                    \
    do                                                                                      \
    {                                                                                       \
        CamOsPrintf("BUG: failure at %s:%d/%s()!\n", __FILE__, __LINE__, __func__);       \
        CamOsPanic("BUG!");                                                                 \
    } while (0)

#define HAL_SCL_IF_DBG_LV (gbDbgMessageLv[8])

#define PARSING_SCL_IF_COMPRESS(x)          \
    ((x) == E_HAL_COMPRESS_MODE_NONE    ? "NONE"  \
     : (x) == E_HAL_COMPRESS_MODE_SEG   ? "SEG"   \
     : (x) == E_HAL_COMPRESS_MODE_LINE  ? "LINE"  \
     : (x) == E_HAL_COMPRESS_MODE_FRAME ? "FRAME" \
     : (x) == E_HAL_COMPRESS_MODE_BUTT  ? "BUTT"  \
                                        : "UNKNOWN")

#define PARSING_SCL_IF_COLOR(x)                  \
    ((x) == E_HAL_SCLDMA_COLOR_YUYV422       ? "YUYV"    \
     : (x) == E_HAL_SCLDMA_COLOR_YVYU422     ? "YVYU"    \
     : (x) == E_HAL_SCLDMA_COLOR_VYUY422     ? "VYUY"    \
     : (x) == E_HAL_SCLDMA_COLOR_SP420_TILE  ? "420TILE" \
     : (x) == E_HAL_SCLDMA_COLOR_NV12        ? "NV12"    \
     : (x) == E_HAL_SCLDMA_COLOR_NV21        ? "NV21"    \
     : (x) == E_HAL_SCLDMA_COLOR_YCSep422    ? "YV12"    \
     : (x) == E_HAL_SCLDMA_COLOR_YUVSep422   ? "422P"    \
     : (x) == E_HAL_SCLDMA_COLOR_YUVSep420   ? "420P"    \
     : (x) == E_HAL_SCLDMA_COLOR_ARGB        ? "ARGB"    \
     : (x) == E_HAL_SCLDMA_COLOR_ABGR        ? "ABGR"    \
     : (x) == E_HAL_SCLDMA_COLOR_RGBA        ? "RGBA"    \
     : (x) == E_HAL_SCLDMA_COLOR_BGRA        ? "BGRA"    \
                                             : "UNKNOWN")

#define PARSING_SCL_IF_IPMUX(x)               \
    ((x) == E_HAL_SCL_IP_MUX_ISP        ? "ISP"      \
     : (x) == E_HAL_SCL_IP_MUX_HVSP     ? "HVSP"     \
     : (x) == E_HAL_SCL_IP_MUX_PAT_TGEN ? "PAT_TGEN" \
     : (x) == E_HAL_SCL_IP_MUX_RDMA     ? "RDMA"     \
                                        : "OTHERS")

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

#define PARSING_SCL_IF_INPUTMODE(x)           \
    ((x) == E_HAL_SCL_INPUT_MODE_ISP    ? "ISP"   \
     : (x) == E_HAL_SCL_INPUT_MODE_RDMA ? "RDMA " \
     : (x) == E_HAL_SCL_INPUT_MODE_VIF  ? "VIF "  \
     : (x) == E_HAL_SCL_INPUT_MODE_DIP  ? "DIP "  \
     : (x) == E_HAL_SCL_INPUT_MODE_ROT  ? "ROT "  \
     : (x) == E_HAL_SCL_INPUT_MODE_MAP  ? "MAP "  \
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

#define HAL_SCL_IF_LB_WIDTH(port)                                                                     \
    (((port) == E_HAL_SCL_OUTPUT_PORT0 || (port) == E_HAL_SCL_OUTPUT_PORT1)                       ? 0x1000 \
     : ((port) == E_HAL_SCL_OUTPUT_PORT2 || (port) == E_HAL_SCL_OUTPUT_PORT3 || (port) == E_HAL_SCL_OUTPUT_PORT4) ? 0x780 \
     : ((port) == E_HAL_SCL_OUTPUT_PORT5)                                                         ? 0x800  \
                                                                                                  : 0)

#define HAL_SCL_IF_MAX_WIDTH(port) \
    (((port) == E_HAL_SCL_INPUT_PORT) ? 0x1080 : ((port) < E_HAL_SCL_OUTPUT_PORT2) ? 0x1200 : 0x1000)

#define HAL_SCL_IF_IS_420(fmt)                                                                 \
    ((fmt) == E_HAL_SCLDMA_COLOR_NV12 || (fmt) == E_HAL_SCLDMA_COLOR_NV21 || (fmt) == E_HAL_SCLDMA_COLOR_SP420_TILE \
     || (fmt) == E_HAL_SCLDMA_COLOR_YUVSep420)

#define HAL_SCL_IF_HEIGHT_ALIGN(fmt)                                                         \
    (((fmt) == E_HAL_SCLDMA_COLOR_SP420_TILE) ? 64                                           \
     : ((fmt) == E_HAL_SCLDMA_COLOR_NV12 || (fmt) == E_HAL_SCLDMA_COLOR_NV21 || (fmt) == E_HAL_SCLDMA_COLOR_YUVSep420) ? 2 \
                                                                                             : 1)

#define HAL_SCL_IF_IS_YUV422_PACK(fmt) ((fmt) <= E_HAL_SCLDMA_COLOR_VYUY422)
#define HAL_SCL_IF_IS_ARGB(fmt)        ((fmt) >= E_HAL_SCLDMA_COLOR_ARGB && (fmt) <= E_HAL_SCLDMA_COLOR_BGRA)
#define HAL_SCL_IF_IS_YUVSEP(fmt)      ((fmt) == E_HAL_SCLDMA_COLOR_YUVSep422 || (fmt) == E_HAL_SCLDMA_COLOR_YUVSep420)

#define HAL_SCL_IF_STRIDE_ALIGN(fmt)                                  \
    (((fmt) == E_HAL_SCLDMA_COLOR_SP420_TILE) ? 128                   \
     : HAL_SCL_IF_IS_YUVSEP(fmt)              ? 32                    \
     : HAL_SCL_IF_IS_YUV422_PACK(fmt)         ? 8                     \
     : HAL_SCL_IF_IS_ARGB(fmt)                ? 4                     \
     : ((fmt) == E_HAL_SCLDMA_COLOR_RGB565)   ? 8                     \
                                              : 16)

#define HAL_SCL_IF_FENCE_REG(p) \
    (((p) && (p)->eInMode == E_HAL_SCL_INPUT_MODE_VIF) ? 0x122080 : 0x121CB0)

#define HAL_SCL_IF_CMDQ_IDLE_REG(p)                                                                \
    (((p) && (p)->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)  ? 0x1214C2                               \
     : ((p) && (p)->eInMode == E_HAL_SCL_INPUT_MODE_VIF) ? 0x121DB0                               \
     : ((p) && ((p)->eInMode == E_HAL_SCL_INPUT_MODE_DIP || (p)->eInMode == E_HAL_SCL_INPUT_MODE_ROT)) ? 0x122480 \
                                                         : 0x121AB0)

#define HAL_SCL_IF_WAIT_IDLE_CNT 50

extern unsigned short gbHvspLpfSetting;
extern unsigned char gbFunc[14];

static inline void __HalSclGetPortSrcSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclGetPortPreCropSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclCalPortSizeRatioInfo(long long unsigned int u64HvspIn, long long unsigned int u64HvspOut, unsigned int *pu32Ratio);
static inline short unsigned int __HalSclReCheckDDAOutputRational(short unsigned int u16InSize, unsigned int u32OutSize);
static inline short unsigned int __HalSclFindDdaOutputSize(short unsigned int u16Size, long long unsigned int u64HvspOut);
static inline short unsigned int __HalSclCalDdaOutputWidthSize(HalVpeDmaPort_e enPortId, long long unsigned int u64HvspIn, long long unsigned int u64HvspOut);
static inline void __HalSclGetPortDDAOutSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclGetPortHVSPFilterInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclGetPortHVSPOutSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclGetPortPostCropSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclSetPortSrcSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclSetPortPreCropSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclSetPortDdaOutSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclSetPortHVSPFilterHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclSetPortHVSPOutSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclSetPortPostCropSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclGetPortSizeRatioInfo(HalSetSizeConfig_t *pstSize);
static inline void __HalSclGetInputInfoByMhalHandler(HalSetInputConfig_t *pstInput, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclSetInputConfigToHwHandler(HalSetInputConfig_t *pstInput, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclGetPortSizeInfoByMhalHandler(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclSetPortSizeConfigToHwHandler(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclGetPortImageInfoByMhalHandler(HalSetImageConfig_t *pstRot, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclSetPortImageConfigToHwHandler(HalSetImageConfig_t *pstRot, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclGetPortDmaInfoByMhalHandler(HalSetDmaConfig_t *pstDma, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclSetPortDmaConfigToHwHandler(HalSetDmaConfig_t *pstDma, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclGetPortHandShakeInfoByMhalHandler(HalSetProcessConfig_t *pstPro, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclGetPortProcessInfoByMhalHandler(HalSetProcessConfig_t *pstPro, MhalSclHandleConfig_t *pstMhalCtx);
static inline void __HalSclSetPortBufferConfigToHwHandler(HalSetProcessConfig_t *pstPro, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclSetResetConfigToHwHandler(HalSetSwResetConfig_t *pstReset, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline void __HalSclGetResetInfoByMhalHandler(HalSetSwResetConfig_t *pstReset, MhalSclHandleConfig_t *pstMhalCtx);
static inline HalSclQueryRet_e __HalSclCheckSwResetRation(HalSetSwResetConfig_t *pstReset);
static inline HalSclQueryRet_e __HalSclCheckPortSrcSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline HalSclQueryRet_e __HalSclCheckPortPreCropSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline HalSclQueryRet_e __HalSclCheckPortDdaSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline HalSclQueryRet_e __HalSclCheckPortHVSPFilterInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline HalSclQueryRet_e __HalSclCheckPortHVSPOutSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline HalSclQueryRet_e __HalSclCheckSizeNeedChange(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx);
static inline HalSclQueryRet_e __HalSclCheckInputRation(HalSetInputConfig_t *pstInput);
static inline HalSclQueryRet_e __HalSclCheckSizeRation(HalSetSizeConfig_t *pstSize);
static inline HalSclQueryRet_e __HalSclCheckImageRation(HalSetImageConfig_t *pstRot);
static inline HalSclQueryRet_e __HalSclCheckDmaRation(HalSetDmaConfig_t *pstDma);
static inline HalSclQueryRet_e __HalSclCheckProcessRation(HalSetProcessConfig_t *pstPro);
static void _HalSclSetInputCfg(void *pCtx, void *pCfg);
static void _HalSclSetSizeCfg(void *pCtx, void *pCfg);
static void _HalSclSetRotationCfg(void *pCtx, void *pCfg);
static void _HalSclSetMirrorFlipCfg(void *pCtx, void *pCfg);
static void _HalSclSetDmaCfg(void *pCtx, void *pCfg);
static void _HalSclSetProcessCfg(void *pCtx, void *pCfg);
static void _HalSclFlipRegCfg(void *pCtx, void *pCfg);
static void _HalSclQpHistogramCfg(void *pCtx, void *pCfg);
static void _HalSclSwResetCfg(void *pCtx, void *pCfg);
static HalSclQueryRet_e _HalSclGetSwResetCfg(void *pCtx, void *pCfg);
static HalSclQueryRet_e _HalSclGetInputCfg(void *pCtx, void *pCfg);
static HalSclQueryRet_e _HalSclGetSizeCfg(void *pCtx, void *pCfg);
static HalSclQueryRet_e _HalSclGetImageCfg(void *pCtx, void *pCfg);
static HalSclQueryRet_e _HalSclGetDmaCfg(void *pCtx, void *pCfg);
static HalSclQueryRet_e _HalSclGetProcessCfg(void *pCtx, void *pCfg);
static HalSclQueryRet_e _HalSclGetFlipRegCfg(void *pCtx, void *pCfg);
static HalSclQueryRet_e _HalSclGetQpHistogramCfg(void *pCtx, void *pCfg);
static inline void _HalSclInitCallbackFunc(void);
static inline void _HalSclInitCallbackFuncCfgSize(void);
static inline unsigned char _HalSclQueryPortIdSupport(HalVpeDmaPort_e enPortId);
static inline void _HalSclQueryReturnSupport(HalQueryFuncConfig_t *pstQFunc);
static inline void _HalSclQueryGetCallbackFunc(HalQueryFuncConfig_t *pstQFunc, HalVpeSclInstance_e enInst);
static inline HalSclQueryRet_e _HalSclQueryGetInfoStruct(HalQueryInputConfig_t *pInQFunc, HalSclHandlerConfig_t *pstHandler);
static inline unsigned char _HalSclCreateGetRation(HalSclHandlerConfig_t *pstHandler);
static inline void _HalSclCreateGetBindInfo(void *pCtx);
static void _HalSclCreateInfoStructInit(void **ppvCfg, void *pCfg, HalSclQueryFunction_e enQF);
static inline void _HalSclCreateChannelInit(void *pCtx, void **ppvCfg);
static inline void _HalSclWaitInputSrcIdle(void *pCtx);
unsigned char HalSclCreateChannel(void *pCtx);
unsigned char HalSclQuery(void *pCtx, void *pCfg);
unsigned char HalSclWaitDone(void *pCtx, HalSclWaitDoneType_e enWait);
unsigned char HalSclCloseHw(void *pCtx);
void HalSclGetHvspSramDataBuffer(unsigned char u8bUp, short unsigned int u16off, void **ppvBuf, unsigned char u8bHtbl);
void HalSclInit(void);
void HalSclDeInit(void);

static unsigned char gbSclHwInit;

void *gpvHvspFilterTbl[12];

void (*gpfForSet[2][9])(void *, void *);

void (*gpfForPatch[2][9])(void *, void *);

HalSclQueryRet_e (*gpfForGetInfo[9])(void *, void *);

short unsigned int gu16PfCfgSize[9];

HalSclOutputMode_e eAlreadyRealTimeBind[6];

HalSclDmaColorType_e genDmaFormat[8];

unsigned char gu8DmaProcess[8];

static inline void __HalSclGetPortSrcSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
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
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF", __FUNCTION__, 65,
            pstSize->pstInQ->enPortId, pstSize->stSrcSizeCfg.u16X, pstSize->stSrcSizeCfg.u16Y,
            pstSize->stSrcSizeCfg.u16Width, pstSize->stSrcSizeCfg.u16Height);
}

static inline void __HalSclGetPortPreCropSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
{
    DrvSclOsMemcpy(&pstSize->stPreCropCfg, &pstMhalCtx->stCtx.stPreCropCfg[pstSize->pstInQ->enPortId],
                   sizeof(HalVpeSclCropConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] En [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF",
            __FUNCTION__, 78, pstSize->pstInQ->enPortId, pstSize->stPreCropCfg.bCropEn,
            pstSize->stPreCropCfg.stCropWin.u16X, pstSize->stPreCropCfg.stCropWin.u16Y,
            pstSize->stPreCropCfg.stCropWin.u16Width, pstSize->stPreCropCfg.stCropWin.u16Height);
}

static inline void __HalSclCalPortSizeRatioInfo(long long unsigned int u64HvspIn, long long unsigned int u64HvspOut, unsigned int *pu32Ratio)
{
    long long unsigned int u64Temp;
    long long unsigned int u64Temp2 = 0;

    if (u64HvspIn == u64HvspOut)
    {
        *pu32Ratio = 0;
    }
    else if (u64HvspOut && u64HvspIn)
    {
        u64Temp    = u64HvspIn << 20;
        *pu32Ratio = CamOsMathDivU64(u64Temp, u64HvspOut, &u64Temp2);
    }
    else
    {
        SCL_ERR("[%s] [%s @ %d] Size Error In [%llu] Out [%llu]\n", "HAL_SCL_IF", __FUNCTION__, 101, u64HvspIn,
                u64HvspOut);
        *pu32Ratio = 0;
    }
}

static inline short unsigned int __HalSclReCheckDDAOutputRational(short unsigned int u16InSize, unsigned int u32OutSize)
{
    unsigned int       u32Ratio;
    unsigned int       u32Ratio2;
    short unsigned int u16NewOutSize = u32OutSize;

    if (CamOsChipRevision() == 1)
    {
        while (1)
        {
            u32Ratio      = ((u32OutSize << 12) + u16InSize - 1) / u16InSize;
            u32Ratio2     = ((u32OutSize << 12) + u16InSize - 2) / (u16InSize - 1);
            u16NewOutSize = u32OutSize;
            u32OutSize--;
            if (u32Ratio != u32Ratio2 || u32Ratio > u16InSize)
            {
                break;
            }
        }
    }
    return u16NewOutSize;
}

static inline short unsigned int __HalSclFindDdaOutputSize(short unsigned int u16Size, long long unsigned int u64HvspOut)
{
    unsigned int u32Ratio;

    if (gbFunc[13])
    {
        if (u16Size / u64HvspOut >= 4)
        {
            u16Size = u64HvspOut * 4;
        }
        else if (u16Size / u64HvspOut == 3)
        {
            u16Size = u64HvspOut * 3;
        }
        else if (u16Size / u64HvspOut == 2)
        {
            u16Size = u64HvspOut * 2;
        }
        while (1)
        {
            __HalSclCalPortSizeRatioInfo(u16Size, u64HvspOut, &u32Ratio);
            if (u32Ratio < 0x400000 || u16Size < 0x80)
            {
                break;
            }
            u16Size = u16Size - 16;
            u16Size = u16Size & 0xFFF0;
        }
    }
    else
    {
        u16Size = u64HvspOut;
    }
    return u16Size;
}

static inline short unsigned int __HalSclCalDdaOutputWidthSize(HalVpeDmaPort_e enPortId, long long unsigned int u64HvspIn, long long unsigned int u64HvspOut)
{
    short unsigned int u16Size;
    short unsigned int u16BSize;
    unsigned int       u32Ratio;

    u16BSize = HAL_SCL_IF_LB_WIDTH(enPortId) / 2;
    if (u64HvspIn <= u16BSize)
    {
        u16Size = u64HvspIn;
        __HalSclCalPortSizeRatioInfo(u64HvspIn, u64HvspOut, &u32Ratio);
        if (gbFunc[6])
        {
            if (u32Ratio > (gbFunc[7] << 20) / gbFunc[8])
            {
                u16Size = __HalSclFindDdaOutputSize(u64HvspIn, u64HvspOut);
            }
        }
    }
    else
    {
        u16Size = u16BSize;
        if (u64HvspOut < u16BSize)
        {
            u16Size = __HalSclFindDdaOutputSize(u16BSize, u64HvspOut);
        }
    }
    return u16Size;
}

static inline short unsigned int __HalSclCalWideDdaOutputWidthSize(unsigned int u32LbWidth, long long unsigned int u64HvspIn, long long unsigned int u64HvspOut, unsigned char bVerFilter)
{
    short unsigned int u16Size;
    unsigned int       u32Ratio;
    unsigned int       u32MaxWidth = bVerFilter ? u32LbWidth : u32LbWidth * 2;

    __HalSclCalPortSizeRatioInfo(u64HvspIn, u64HvspOut, &u32Ratio);
    u16Size = __HalSclFindDdaOutputSize(u32MaxWidth, u64HvspOut);
    if (u32Ratio <= (gbFunc[7] << 20) / gbFunc[8])
    {
        u16Size = u64HvspIn;
    }
    if (u16Size > u32MaxWidth)
    {
        u16Size = u32MaxWidth;
        __HalSclCalPortSizeRatioInfo(u16Size, u64HvspOut, &u32Ratio);
        if (u32Ratio > 0x155555 && u64HvspOut < u32LbWidth)
        {
            u16Size = u32LbWidth;
        }
    }
    else if (u16Size > u32LbWidth && u32Ratio > 0x12D2D2)
    {
        u16Size = u32LbWidth;
    }
    return u16Size;
}

static inline void __HalSclGetPortDDAOutSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
{
    long long unsigned int u64HvspIn;
    long long unsigned int u64HvspOut;
    unsigned int           u32Ratio;
    unsigned char          u8EnDda      = 0;
    unsigned char          u8EnVScaling = 0;

    pstSize->bUseHLpf = 0;
    pstSize->bUseVLpf = 0;
    if (pstSize->pstInQ->enPortId == E_HAL_SCL_INPUT_PORT || pstSize->pstInQ->enPortId == E_HAL_ROT_OUTPUT_PORT)
    {
        pstSize->stDdaOutputSizeCfg.u16Height = pstMhalCtx->stCtx.stPortSizeCfg[pstSize->pstInQ->enPortId].u16Height;
        pstSize->stDdaOutputSizeCfg.u16Width  = pstMhalCtx->stCtx.stPortSizeCfg[pstSize->pstInQ->enPortId].u16Width;
        pstSize->u32DdaHspRatio               = 0;
        pstSize->u32DdaVspRatio               = 0;
    }
    else
    {
        u64HvspIn  = pstSize->stPreCropCfg.bCropEn ? pstSize->stPreCropCfg.stCropWin.u16Height : pstSize->stSrcSizeCfg.u16Height;
        u64HvspOut = pstMhalCtx->stCtx.stPortSizeCfg[pstSize->pstInQ->enPortId].u16Height;
        pstSize->stDdaOutputSizeCfg.u16Height = u64HvspIn;
        if (u64HvspIn > u64HvspOut)
        {
            __HalSclCalPortSizeRatioInfo(u64HvspIn, u64HvspOut, &u32Ratio);
            if (gbFunc[6] && u32Ratio > (gbFunc[9] << 20) / gbFunc[10])
            {
                pstSize->stDdaOutputSizeCfg.u16Height = __HalSclFindDdaOutputSize(u64HvspIn, u64HvspOut);
                if (u64HvspIn != pstSize->stDdaOutputSizeCfg.u16Height)
                {
                    pstSize->stDdaOutputSizeCfg.u16Height =
                        __HalSclReCheckDDAOutputRational(u64HvspIn, pstSize->stDdaOutputSizeCfg.u16Height);
                    u8EnDda = 1;
                }
            }
        }
        if (u64HvspIn != u64HvspOut)
        {
            if (pstSize->stDdaOutputSizeCfg.u16Height > u64HvspOut)
            {
                u8EnVScaling = pstSize->stDdaOutputSizeCfg.u16Height / u64HvspOut;
            }
            else
            {
                u8EnVScaling = u64HvspOut / pstSize->stDdaOutputSizeCfg.u16Height;
            }
        }
        u32Ratio = pstSize->stDdaOutputSizeCfg.u16Height << 12;
        pstSize->u32DdaVspRatio =
            (u64HvspIn == pstSize->stDdaOutputSizeCfg.u16Height)
                ? 0
                : (((pstSize->stDdaOutputSizeCfg.u16Height << 12) - 1) + u64HvspIn) / u64HvspIn;

        u64HvspIn  = pstSize->stPreCropCfg.bCropEn ? pstSize->stPreCropCfg.stCropWin.u16Width : pstSize->stSrcSizeCfg.u16Width;
        u64HvspOut = pstMhalCtx->stCtx.stPortSizeCfg[pstSize->pstInQ->enPortId].u16Width;
        pstSize->stDdaOutputSizeCfg.u16Width = u64HvspIn;
        if (u8EnDda)
        {
            pstSize->stDdaOutputSizeCfg.u16Width =
                __HalSclCalDdaOutputWidthSize(pstSize->pstInQ->enPortId, u64HvspIn, u64HvspOut);
        }
        else if (u64HvspIn > HAL_SCL_IF_LB_WIDTH(pstSize->pstInQ->enPortId))
        {
            if (u64HvspIn != u64HvspOut || u8EnVScaling)
            {
                pstSize->stDdaOutputSizeCfg.u16Width = __HalSclCalWideDdaOutputWidthSize(
                    HAL_SCL_IF_LB_WIDTH(pstSize->pstInQ->enPortId), u64HvspIn, u64HvspOut, u8EnVScaling > 1);
            }
        }
        else if (u64HvspIn > u64HvspOut)
        {
            __HalSclCalPortSizeRatioInfo(u64HvspIn, u64HvspOut, &u32Ratio);
            if (gbFunc[6] && u32Ratio > (gbFunc[7] << 20) / gbFunc[8])
            {
                pstSize->stDdaOutputSizeCfg.u16Width = __HalSclFindDdaOutputSize(u64HvspIn, u64HvspOut);
            }
        }
        if (pstSize->stDdaOutputSizeCfg.u16Width > u64HvspIn)
        {
            pstSize->stDdaOutputSizeCfg.u16Width = u64HvspIn;
        }
        u32Ratio = pstSize->stDdaOutputSizeCfg.u16Width << 12;
        pstSize->u32DdaHspRatio =
            (u64HvspIn == pstSize->stDdaOutputSizeCfg.u16Width)
                ? 0
                : (((pstSize->stDdaOutputSizeCfg.u16Width << 12) - 2) + u64HvspIn) / (u64HvspIn - 1);
        if (gbHvspLpfSetting >= 1 && gbHvspLpfSetting <= 4)
        {
            pstSize->bUseVLpf = pstSize->u32DdaVspRatio ? 1 : 0;
            pstSize->bUseHLpf = (pstSize->u32DdaHspRatio && pstSize->u32DdaHspRatio <= 0x52C) ? 1 : 0;
        }
    }
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] WH ( %d, %d)\n", "HAL_SCL_IF", __FUNCTION__, 306,
            pstSize->pstInQ->enPortId, pstSize->stDdaOutputSizeCfg.u16Width, pstSize->stDdaOutputSizeCfg.u16Height);
}

static inline void __HalSclGetPortHVSPFilterInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
{
    DrvSclOsMemcpy(&pstSize->stFilterCfg, &pstMhalCtx->stCtx.stFilterCfg[pstSize->pstInQ->enPortId],
                   sizeof(HalSclFilterConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x40, "[%s][%s @ %d] Port [%d] (Type, buf) = (%d, %p)\n", "HAL_SCL_IF", __FUNCTION__,
            317, pstSize->pstInQ->enPortId, pstSize->stFilterCfg.enType, pstSize->stFilterCfg.pvCfg);
}

static inline void __HalSclGetPortHVSPOutSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
{
    DrvSclOsMemcpy(&pstSize->stHvspOutputSizeCfg, &pstMhalCtx->stCtx.stPortSizeCfg[pstSize->pstInQ->enPortId],
                   sizeof(HalSclWindowConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF", __FUNCTION__, 329,
            pstSize->pstInQ->enPortId, pstSize->stHvspOutputSizeCfg.u16X, pstSize->stHvspOutputSizeCfg.u16Y,
            pstSize->stHvspOutputSizeCfg.u16Width, pstSize->stHvspOutputSizeCfg.u16Height);
}

static inline void __HalSclGetPortPostCropSizeInfo(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstSize->stPostCropCfg.bCropEn              = 0;
    pstSize->stPostCropCfg.stCropWin.u16X       = 0;
    pstSize->stPostCropCfg.stCropWin.u16Y       = 0;
    pstSize->stPostCropCfg.stCropWin.u16Width   = pstMhalCtx->stCtx.stPortSizeCfg[pstSize->pstInQ->enPortId].u16Width;
    pstSize->stPostCropCfg.stCropWin.u16Height  = pstMhalCtx->stCtx.stPortSizeCfg[pstSize->pstInQ->enPortId].u16Height;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x40, "[%s][%s @ %d] Port [%d] En [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF",
            __FUNCTION__, 346, pstSize->pstInQ->enPortId, pstSize->stPostCropCfg.bCropEn,
            pstSize->stPostCropCfg.stCropWin.u16X, pstSize->stPostCropCfg.stCropWin.u16Y,
            pstSize->stPostCropCfg.stCropWin.u16Width, pstSize->stPostCropCfg.stCropWin.u16Height);
}

static inline void __HalSclSetPortSrcSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclOsMemcpy(&pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stSrcSizeCfg, &pstSize->stSrcSizeCfg,
                   sizeof(HalSclWindowConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x80, "[%s][%s @ %d] Port [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF", __FUNCTION__, 360,
            pstSize->pstInQ->enPortId, pstSize->stSrcSizeCfg.u16X, pstSize->stSrcSizeCfg.u16Y,
            pstSize->stSrcSizeCfg.u16Width, pstSize->stSrcSizeCfg.u16Height);
}

static inline void __HalSclSetPortPreCropSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclOsMemcpy(&pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stPreCropCfg, &pstSize->stPreCropCfg,
                   sizeof(HalVpeSclCropConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x80, "[%s][%s @ %d] Port [%d] En [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF",
            __FUNCTION__, 373, pstSize->pstInQ->enPortId, pstSize->stPreCropCfg.bCropEn,
            pstSize->stPreCropCfg.stCropWin.u16X, pstSize->stPreCropCfg.stCropWin.u16Y,
            pstSize->stPreCropCfg.stCropWin.u16Width, pstSize->stPreCropCfg.stCropWin.u16Height);
}

static inline void __HalSclSetPortDdaOutSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclOsMemcpy(&pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stDdaOutputSizeCfg, &pstSize->stDdaOutputSizeCfg,
                   sizeof(HalSclWindowConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x80, "[%s][%s @ %d] Port [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF", __FUNCTION__, 386,
            pstSize->pstInQ->enPortId, pstSize->stDdaOutputSizeCfg.u16X, pstSize->stDdaOutputSizeCfg.u16Y,
            pstSize->stDdaOutputSizeCfg.u16Width, pstSize->stDdaOutputSizeCfg.u16Height);
}

static inline void __HalSclSetPortHVSPFilterHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclOsMemcpy(&pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stFilterCfg, &pstSize->stFilterCfg,
                   sizeof(HalSclFilterConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x80, "[%s][%s @ %d] Port [%d] (Type, buf) = (%d, %p)\n", "HAL_SCL_IF", __FUNCTION__,
            399, pstSize->pstInQ->enPortId, pstSize->stFilterCfg.enType, pstSize->stFilterCfg.pvCfg);
}

static inline void __HalSclSetPortHVSPOutSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclOsMemcpy(&pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stHvspOutputSizeCfg,
                   &pstSize->stHvspOutputSizeCfg, sizeof(HalSclWindowConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x80, "[%s][%s @ %d] Port [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF", __FUNCTION__, 411,
            pstSize->pstInQ->enPortId, pstSize->stHvspOutputSizeCfg.u16X, pstSize->stHvspOutputSizeCfg.u16Y,
            pstSize->stHvspOutputSizeCfg.u16Width, pstSize->stHvspOutputSizeCfg.u16Height);
}

static inline void __HalSclSetPortPostCropSizeHwInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    DrvSclOsMemcpy(&pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stPostCropCfg, &pstSize->stPostCropCfg,
                   sizeof(HalVpeSclCropConfig_t));
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x80, "[%s][%s @ %d] Port [%d] En [%d] XYWH (%d, %d, %d, %d)\n", "HAL_SCL_IF",
            __FUNCTION__, 424, pstSize->pstInQ->enPortId, pstSize->stPostCropCfg.bCropEn,
            pstSize->stPostCropCfg.stCropWin.u16X, pstSize->stPostCropCfg.stCropWin.u16Y,
            pstSize->stPostCropCfg.stCropWin.u16Width, pstSize->stPostCropCfg.stCropWin.u16Height);
}

static inline void __HalSclGetPortSizeRatioInfo(HalSetSizeConfig_t *pstSize)
{
    long long unsigned int u64HvspIn;
    long long unsigned int u64HvspOut;

    u64HvspIn  = pstSize->stDdaOutputSizeCfg.u16Height;
    u64HvspOut = pstSize->stHvspOutputSizeCfg.u16Height;
    __HalSclCalPortSizeRatioInfo(u64HvspIn, u64HvspOut, &pstSize->u32VspRatio);
    u64HvspIn  = pstSize->stDdaOutputSizeCfg.u16Width;
    u64HvspOut = pstSize->stHvspOutputSizeCfg.u16Width;
    __HalSclCalPortSizeRatioInfo(u64HvspIn, u64HvspOut, &pstSize->u32HspRatio);
}

static inline void __HalSclGetInputInfoByMhalHandler(HalSetInputConfig_t *pstInput, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstInput->enCompress             = pstMhalCtx->stCtx.enInputCompress;
    pstInput->enPortFormat           = pstMhalCtx->stCtx.enInputFormat;
    pstInput->CmdqHandler            = pstMhalCtx->CmdqHandler;
    pstInput->stSrcSizeCfg.u16Height = pstMhalCtx->stCtx.stInputCfg.u16Height;
    pstInput->stSrcSizeCfg.u16Width  = pstMhalCtx->stCtx.stInputCfg.u16Width;
    pstInput->enPatType              = pstMhalCtx->stCtx.enPatType;
    if (pstInput->enPatType)
    {
        pstInput->enPortIPMux = E_HAL_SCL_IP_MUX_PAT_TGEN;
    }
    if (pstInput->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN && pstMhalCtx
        && pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF)
    {
        pstInput->enPortIPMux = E_HAL_SCL_IP_MUX_PAT_TGEN_YUV;
    }
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] Compress [%s] Fmt [%s] WH (%d, %d) IpMux [%s]\n",
            "HAL_SCL_IF", __FUNCTION__, 467, pstInput->pstInQ->enPortId, PARSING_SCL_IF_COMPRESS(pstInput->enCompress),
            PARSING_SCL_IF_COLOR(pstInput->enPortFormat), pstInput->stSrcSizeCfg.u16Width,
            pstInput->stSrcSizeCfg.u16Height, PARSING_SCL_IF_IPMUX(pstInput->enPortIPMux));
}

static inline void __HalSclSetInputConfigToHwHandler(HalSetInputConfig_t *pstInput, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclHwPortConfig_t *pstHwPortCfg = &pstHalHwCtx->stPortCfg[pstInput->pstInQ->enPortId];

    pstHwPortCfg->enPortIPMux = pstInput->enPortIPMux;
    gbPtgen = (pstInput->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN
               || pstInput->enPortIPMux == E_HAL_SCL_IP_MUX_PAT_TGEN_YUV) ? 1 : 0;
}

static inline void __HalSclGetPortSizeInfoByMhalHandler(HalSetSizeConfig_t *pstSize, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstSize->bCheckSizeRation = pstMhalCtx->stCtx.bCheckSizeRation;
    pstSize->enPortFormat     = pstMhalCtx->stCtx.enPortFormat[pstSize->pstInQ->enPortId];
    pstSize->CmdqHandler      = pstMhalCtx->CmdqHandler;
    __HalSclGetPortSrcSizeInfo(pstSize, pstMhalCtx);
    __HalSclGetPortPreCropSizeInfo(pstSize, pstMhalCtx);
    __HalSclGetPortDDAOutSizeInfo(pstSize, pstMhalCtx);
    __HalSclGetPortHVSPOutSizeInfo(pstSize, pstMhalCtx);
    __HalSclGetPortHVSPFilterInfo(pstSize, pstMhalCtx);
    __HalSclGetPortPostCropSizeInfo(pstSize, pstMhalCtx);
    __HalSclGetPortSizeRatioInfo(pstSize);
}

static inline void __HalSclSetPortSizeConfigToHwHandler(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    __HalSclSetPortSrcSizeHwInfo(pstSize, pstHalHwCtx);
    __HalSclSetPortPreCropSizeHwInfo(pstSize, pstHalHwCtx);
    __HalSclSetPortDdaOutSizeHwInfo(pstSize, pstHalHwCtx);
    __HalSclSetPortHVSPOutSizeHwInfo(pstSize, pstHalHwCtx);
    __HalSclSetPortHVSPFilterHwInfo(pstSize, pstHalHwCtx);
    __HalSclSetPortPostCropSizeHwInfo(pstSize, pstHalHwCtx);
}

static inline void __HalSclGetPortImageInfoByMhalHandler(HalSetImageConfig_t *pstRot, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstRot->bFlip       = pstMhalCtx->stCtx.bFlip[pstRot->pstInQ->enPortId];
    pstRot->bMirror     = pstMhalCtx->stCtx.bMirror[pstRot->pstInQ->enPortId];
    pstRot->enRot       = pstMhalCtx->stCtx.enRot[pstRot->pstInQ->enPortId];
    pstRot->CmdqHandler = pstMhalCtx->CmdqHandler;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02, "[%s][%s @ %d] Port [%d] Flip [%d] Mirror [%d] Rot [%s]\n", "HAL_SCL_IF",
            __FUNCTION__, 523, pstRot->pstInQ->enPortId, pstRot->bFlip, pstRot->bMirror,
            PARSING_SCL_IF_ROT(pstRot->enRot));
}

static inline void __HalSclSetPortImageConfigToHwHandler(HalSetImageConfig_t *pstRot, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclHwPortConfig_t *pstHwPortCfg = &pstHalHwCtx->stPortCfg[pstRot->pstInQ->enPortId];

    pstHwPortCfg->enRot   = pstRot->enRot;
    pstHwPortCfg->bFlip   = pstRot->bFlip;
    pstHwPortCfg->bMirror = pstRot->bMirror;
}

static inline void __HalSclGetPortDmaInfoByMhalHandler(HalSetDmaConfig_t *pstDma, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstDma->enCompress   = pstMhalCtx->stCtx.enCompress[pstDma->pstInQ->enPortId];
    pstDma->enPortFormat = pstMhalCtx->stCtx.enPortFormat[pstDma->pstInQ->enPortId];
    pstDma->enWdmaType   = pstMhalCtx->stCtx.enWdmaType[pstDma->pstInQ->enPortId];
    pstDma->u16MatchLine = pstMhalCtx->stCtx.u16MatchLine[pstDma->pstInQ->enPortId];
    pstDma->CmdqHandler  = pstMhalCtx->CmdqHandler;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
            "[%s][%s @ %d] Port [%d] En [%d] Compress [%s] Fmt [%s] WdmaType [%s] MatchV [%d]\n", "HAL_SCL_IF",
            __FUNCTION__, 552, pstDma->pstInQ->enPortId, pstDma->bDmaEn, PARSING_SCL_IF_COMPRESS(pstDma->enCompress),
            PARSING_SCL_IF_COLOR(pstDma->enPortFormat), PARSING_SCL_IF_WDMA(pstDma->enWdmaType),
            pstDma->u16MatchLine);
}

static inline void __HalSclSetPortDmaConfigToHwHandler(HalSetDmaConfig_t *pstDma, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclHwPortConfig_t *pstHwPortCfg = &pstHalHwCtx->stPortCfg[pstDma->pstInQ->enPortId];

    pstHwPortCfg->enCompress   = pstDma->enCompress;
    pstHwPortCfg->enPortFormat = pstDma->enPortFormat;
    pstHwPortCfg->enWdmaType   = pstDma->enWdmaType;
}

static inline void __HalSclGetPortHandShakeInfoByMhalHandler(HalSetProcessConfig_t *pstPro, MhalSclHandleConfig_t *pstMhalCtx)
{
    unsigned int    u32Idx;
    HalVpeDmaPort_e enVencHkPort = E_HAL_DMA_PORT_MAX;
    HalVpeDmaPort_e enJpeHkPort  = E_HAL_DMA_PORT_MAX;

    pstPro->bBindVenFail = 0;
    pstPro->bBindJpdFail = 0;
    pstPro->bBindJpeFail = 0;
    for (u32Idx = 0; u32Idx < E_HAL_SCL_OUTPUT_PORT_NUM; u32Idx++)
    {
        if (pstMhalCtx->stCtx.enWdmaType[u32Idx] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL
            || pstMhalCtx->stCtx.enWdmaType[u32Idx] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
        {
            if (enVencHkPort == E_HAL_DMA_PORT_MAX)
            {
                enVencHkPort = u32Idx;
            }
            else if (u32Idx == pstPro->pstInQ->enPortId)
            {
                SCL_ERR("[%s] [%s @ %d] venc bind multi-port\n", "HAL_SCL", __FUNCTION__, 598);
                pstPro->bBindVenFail = 1;
            }
        }
        if (pstMhalCtx->stCtx.enWdmaType[u32Idx] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI
            || pstMhalCtx->stCtx.enWdmaType[u32Idx] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
            || pstMhalCtx->stCtx.enWdmaType[u32Idx] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
        {
            if (enJpeHkPort == E_HAL_DMA_PORT_MAX)
            {
                enJpeHkPort = u32Idx;
            }
            else if (u32Idx == pstPro->pstInQ->enPortId)
            {
                SCL_ERR("[%s] [%s @ %d] jpe bind multi-port\n", "HAL_SCL", __FUNCTION__, 616);
                pstPro->bBindJpeFail = 1;
            }
        }
    }
    if (pstPro->pstInQ->enPortId == E_HAL_SCL_INPUT_PORT
        && (pstMhalCtx->stCtx.enWdmaType[E_HAL_SCL_INPUT_PORT] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI
            || pstMhalCtx->stCtx.enWdmaType[E_HAL_SCL_INPUT_PORT] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
            || pstMhalCtx->stCtx.enWdmaType[E_HAL_SCL_INPUT_PORT] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI))
    {
        if (HAL_SCL_IF_IS_YUV422_PACK(pstMhalCtx->stCtx.enPortFormat[E_HAL_SCL_INPUT_PORT]))
        {
            DrvSclOsMemcpy(&pstPro->stDmaBufCfg.stJpdHkInfo,
                           &pstMhalCtx->stCtx.stDmaBufCfg[E_HAL_SCL_INPUT_PORT].stJpdHkInfo,
                           sizeof(HalSclDmaOutputJpdHandShakeConfig_t));
        }
        else
        {
            SCL_ERR("[%s] [%s @ %d] Jpd HK only support YUYV\n", "HAL_SCL_IF", __FUNCTION__, 637);
            DrvSclOsMemset(&pstPro->stDmaBufCfg.stJpdHkInfo, 0, sizeof(HalSclDmaOutputJpdHandShakeConfig_t));
            pstPro->bBindJpdFail = 1;
        }
    }
    else
    {
        DrvSclOsMemset(&pstPro->stDmaBufCfg.stJpdHkInfo, 0, sizeof(HalSclDmaOutputJpdHandShakeConfig_t));
        pstPro->stDmaBufCfg.stJpdHkInfo.enPortId = pstPro->pstInQ->enPortId;
        SCL_DBG(HAL_SCL_IF_DBG_LV & 0x40, "[%s][%s @ %d] No JPD HandShake\n", "HAL_SCL_IF", __FUNCTION__, 646);
    }
    if (enJpeHkPort != E_HAL_DMA_PORT_MAX)
    {
        DrvSclOsMemcpy(&pstPro->stDmaBufCfg.stJpeHkInfo, &pstMhalCtx->stCtx.stDmaBufCfg[enJpeHkPort].stJpeHkInfo,
                       sizeof(HalSclDmaOutputJpeHandShakeConfig_t));
        if (pstPro->pstInQ->enPortId == enJpeHkPort)
        {
            if (pstMhalCtx->stCtx.enWdmaType[enJpeHkPort] == E_HAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
            {
                SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
                        "[%s][%s @ %d] Port [%d] IMI Phy (0x%llx, 0x%llx, 0x%llx) Stride (%d, %d, %d)\n",
                        "HAL_SCL_IF", __FUNCTION__, 660, enJpeHkPort, pstPro->stDmaBufCfg.u64PhyAddr[0],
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
                    if (HAL_SCL_IF_IS_YUV422_PACK(pstMhalCtx->stCtx.enPortFormat[enJpeHkPort]) && u32Idx == 1)
                    {
                        pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[1] =
                            pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[0];
                        pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[1] =
                            pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[0];
                    }
                }
            }
        }
        SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
                "[%s][%s @ %d] InPort [%d] JPE_Port [%d] bJpeHk [%d] bEmi [%d] bRing [%d] FrameIdx [%d] StarteLine [%d] BufHeight[%d] StartAddr (0x%llx, 0x%llx, 0x%llx) EndAddr (0x%llx, 0x%llx, 0x%llx)\n",
                "HAL_SCL_IF", __FUNCTION__, 692, pstPro->pstInQ->enPortId, pstPro->stDmaBufCfg.stJpeHkInfo.enPortId,
                pstPro->stDmaBufCfg.stJpeHkInfo.bJpeHkEn, pstPro->stDmaBufCfg.stJpeHkInfo.bEmi,
                pstPro->stDmaBufCfg.stJpeHkInfo.bRingEn, pstPro->stDmaBufCfg.stJpeHkInfo.u16FrameIdx,
                pstPro->stDmaBufCfg.stJpeHkInfo.u16RingBufStartLine, pstPro->stDmaBufCfg.stJpeHkInfo.u16RingBufHeight,
                pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[0],
                pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[1],
                pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyRingStartAddr[2], pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[0],
                pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[1], pstPro->stDmaBufCfg.stJpeHkInfo.u64PhyEndAddr[2]);
    }
    else
    {
        DrvSclOsMemset(&pstPro->stDmaBufCfg.stJpeHkInfo, 0, sizeof(HalSclDmaOutputJpeHandShakeConfig_t));
        pstPro->stDmaBufCfg.stJpeHkInfo.enPortId = pstPro->pstInQ->enPortId;
        SCL_DBG(HAL_SCL_IF_DBG_LV & 0x40, "[%s][%s @ %d] No Jpe HandShake\n", "HAL_SCL_IF", __FUNCTION__, 715);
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
                if (HAL_SCL_IF_IS_YUV422_PACK(pstMhalCtx->stCtx.enPortFormat[enVencHkPort]) && u32Idx == 1)
                {
                    pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[1] =
                        pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[0];
                    pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[1] = pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[0];
                }
            }
        }
        SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
                "[%s][%s @ %d] InPort [%d] VEN_Port [%d] bRing [%d] bDual [%d] FrameIdx [%d] StarteLine [%d] BufHeight[%d] StartAddr (0x%llx, 0x%llx, 0x%llx) EndAddr (0x%llx, 0x%llx, 0x%llx)\n",
                "HAL_SCL_IF", __FUNCTION__, 743, pstPro->pstInQ->enPortId, pstPro->stDmaBufCfg.stVencHkInfo.enPortId,
                pstPro->stDmaBufCfg.stVencHkInfo.bHkRing, pstPro->stDmaBufCfg.stVencHkInfo.bHkDual,
                pstPro->stDmaBufCfg.stVencHkInfo.u16FrameIdx, pstPro->stDmaBufCfg.stVencHkInfo.u16RingBufStartLine,
                pstPro->stDmaBufCfg.stVencHkInfo.u16RingBufHeight, pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[0],
                pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[1],
                pstPro->stDmaBufCfg.stVencHkInfo.u64PhyRingStartAddr[2], pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[0],
                pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[1], pstPro->stDmaBufCfg.stVencHkInfo.u64PhyEndAddr[2]);
        if (enVencHkPort == enJpeHkPort)
        {
            SCL_ERR("[%s] [%s @ %d] Venc / Jpe HK at same port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 770, enVencHkPort);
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
        SCL_DBG(HAL_SCL_IF_DBG_LV & 0x40, "[%s][%s @ %d] No Venc HandShake\n", "HAL_SCL_IF", __FUNCTION__, 765);
        if (enJpeHkPort != E_HAL_DMA_PORT_MAX && pstPro->pstInQ->enPortId == enJpeHkPort)
        {
            pstPro->stDmaBufCfg.stVencHkInfo.u16FrameIdx = pstPro->stDmaBufCfg.stJpeHkInfo.u16FrameIdx;
        }
    }
}

static inline void __HalSclGetPortProcessInfoByMhalHandler(HalSetProcessConfig_t *pstPro, MhalSclHandleConfig_t *pstMhalCtx)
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
    pstPro->stPreCropCfg.bCropEn = pstMhalCtx->stCtx.stPreCropCfg[pstPro->pstInQ->enPortId].bCropEn;
    pstPro->stPreCropCfg.stCropWin.u16Width = pstMhalCtx->stCtx.stPreCropCfg[pstPro->pstInQ->enPortId].stCropWin.u16Width;
    pstPro->stPreCropCfg.stCropWin.u16Height = pstMhalCtx->stCtx.stPreCropCfg[pstPro->pstInQ->enPortId].stCropWin.u16Height;
    pstPro->stSrcSizeCfg.u16Width  = pstMhalCtx->stCtx.stInputCfg.u16Width;
    pstPro->stSrcSizeCfg.u16Height = pstMhalCtx->stCtx.stInputCfg.u16Height;
    DrvSclOsMemcpy(pstPro->stDmaBufCfg.u64PhyAddr, pstMhalCtx->stCtx.stDmaBufCfg[pstPro->pstInQ->enPortId].u64PhyAddr,
                   sizeof(pstPro->stDmaBufCfg.u64PhyAddr));
    DrvSclOsMemcpy(pstPro->stDmaBufCfg.u32Stride, pstMhalCtx->stCtx.stDmaBufCfg[pstPro->pstInQ->enPortId].u32Stride,
                   sizeof(pstPro->stDmaBufCfg.u32Stride));
    pstPro->u32Area = pstPro->stDmaBufCfg.u32Stride[0] * pstPro->stOutputSizeCfg.u16Height;
    if (pstPro->bFlip == 1)
    {
        if (pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId] == E_HAL_SCLDMA_COLOR_YUVSep422)
        {
            pstPro->stDmaBufCfg.u64PhyAddr[0] +=
                (pstPro->stOutputSizeCfg.u16Height - 1) * pstPro->stDmaBufCfg.u32Stride[0];
            pstPro->stDmaBufCfg.u64PhyAddr[1] +=
                (pstPro->stOutputSizeCfg.u16Height - 1) * pstPro->stDmaBufCfg.u32Stride[1];
            pstPro->stDmaBufCfg.u64PhyAddr[2] +=
                (pstPro->stOutputSizeCfg.u16Height - 1) * pstPro->stDmaBufCfg.u32Stride[2];
        }
        else if (pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId] == E_HAL_SCLDMA_COLOR_YUVSep420)
        {
            pstPro->stDmaBufCfg.u64PhyAddr[0] +=
                (pstPro->stOutputSizeCfg.u16Height - 1) * pstPro->stDmaBufCfg.u32Stride[0];
            pstPro->stDmaBufCfg.u64PhyAddr[1] +=
                ((pstPro->stOutputSizeCfg.u16Height >> 1) - 1) * pstPro->stDmaBufCfg.u32Stride[1];
            pstPro->stDmaBufCfg.u64PhyAddr[2] +=
                ((pstPro->stOutputSizeCfg.u16Height >> 1) - 1) * pstPro->stDmaBufCfg.u32Stride[2];
        }
        else if (pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId] == E_HAL_SCLDMA_COLOR_NV12
                 || pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId] == E_HAL_SCLDMA_COLOR_NV21
                 || pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId] == E_HAL_SCLDMA_COLOR_SP420_TILE)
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

            if (pstPro->stDmaBufCfg.u32Stride[u32Idx])
            {
                u32BaseShift = pstMhalCtx->stCtx.stPortSizeCfg[pstPro->pstInQ->enPortId].u16Width;
                if (HAL_SCL_IF_IS_YUV422_PACK(pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId]))
                {
                    u32BaseShift = u32BaseShift * 2 - 1;
                }
                else if (HAL_SCL_IF_IS_ARGB(pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId]))
                {
                    u32BaseShift = u32BaseShift * 4 - 1;
                }
                else if (HAL_SCL_IF_IS_YUVSEP(pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId]))
                {
                    if (u32BaseShift & 0x1F)
                    {
                        u32BaseShift = (u32BaseShift + 0x1E) & 0xFFE0;
                    }
                    u32BaseShift = u32BaseShift - 1;
                    if (u32Idx)
                    {
                        u32BaseShift = u32BaseShift >> 1;
                    }
                }
                else
                {
                    if ((pstPro->stDmaBufCfg.u32Stride[u32Idx] - u32BaseShift) & 0xF)
                    {
                        u32BaseShift = (u32BaseShift + 0xE) & 0xFFF0;
                    }
                    u32BaseShift = u32BaseShift - 1;
                }
                pstPro->stDmaBufCfg.u64PhyAddr[u32Idx] += u32BaseShift;
            }
        }
    }
    for (u32Idx = 0; u32Idx < 3; u32Idx++)
    {
        if (HAL_SCL_IF_IS_YUV422_PACK(pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId]))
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
        if (pstMhalCtx->eInMode != E_HAL_SCL_INPUT_MODE_ROT && pstPro->pstInQ->enPortId != E_HAL_SCL_INPUT_PORT
            && HAL_SCL_IF_IS_YUVSEP(pstMhalCtx->stCtx.enPortFormat[pstPro->pstInQ->enPortId]) && u32Idx)
        {
            pstPro->stDmaBufCfg.u32Stride[u32Idx] = pstPro->stDmaBufCfg.u32Stride[u32Idx] << 1;
        }
    }
    pstPro->bLineOffset =
        (pstMhalCtx->stCtx.stPortSizeCfg[pstPro->pstInQ->enPortId].u16Width != pstPro->stDmaBufCfg.u32Stride[0]) ? 1 : 0;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
            "[%s][%s @ %d] Port [%d] bLineOfst [%d] Flip [%d] Mir [%d] bSet [%d] WH (%d, %d) Wdma [%s] Phy (0x%llx, 0x%llx, 0x%llx) Stride (%d, %d, %d)\n",
            "HAL_SCL_IF", __FUNCTION__, 915, pstPro->pstInQ->enPortId, pstPro->bLineOffset, pstPro->bFlip,
            pstPro->bMirror, pstPro->bSet, pstPro->stOutputSizeCfg.u16Width, pstPro->stOutputSizeCfg.u16Height,
            PARSING_SCL_IF_WDMA(pstPro->enWdmaType), pstPro->stDmaBufCfg.u64PhyAddr[0],
            pstPro->stDmaBufCfg.u64PhyAddr[1], pstPro->stDmaBufCfg.u64PhyAddr[2], pstPro->stDmaBufCfg.u32Stride[0],
            pstPro->stDmaBufCfg.u32Stride[1], pstPro->stDmaBufCfg.u32Stride[2]);
}

static inline void __HalSclSetPortBufferConfigToHwHandler(HalSetProcessConfig_t *pstPro, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclHwPortConfig_t *pstHwPortCfg = &pstHalHwCtx->stPortCfg[pstPro->pstInQ->enPortId];

    pstHwPortCfg->bFlip       = pstPro->bFlip;
    pstHwPortCfg->bMirror     = pstPro->bMirror;
    pstHwPortCfg->bLineOffset = pstPro->bLineOffset;
    DrvSclOsMemcpy(&pstHwPortCfg->stDmaBufCfg, &pstPro->stDmaBufCfg, sizeof(HalSclDmaOutputBufferConfig_t));
}

static inline void __HalSclSetResetConfigToHwHandler(HalSetSwResetConfig_t *pstReset, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    if (!pstReset->bTotalReset)
    {
        pstHalHwCtx->stSclInts.u32ResetCount++;
    }
}

static inline void __HalSclGetResetInfoByMhalHandler(HalSetSwResetConfig_t *pstReset, MhalSclHandleConfig_t *pstMhalCtx)
{
    pstReset->bTotalReset = pstMhalCtx->stCtx.bTotalReset;
    pstReset->enInputMode = pstMhalCtx->eInMode;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x20, "[%s][%s @ %d] InputMode [%s] bTotalReset [%d]\n", "HAL_SCL_IF", __FUNCTION__,
            958, PARSING_SCL_IF_INPUTMODE(pstReset->enInputMode), pstReset->bTotalReset);
}

static inline HalSclQueryRet_e __HalSclCheckSwResetRation(HalSetSwResetConfig_t *pstReset)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    return enRet;
}

static inline HalSclQueryRet_e __HalSclCheckPortSrcSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (pstSize->stSrcSizeCfg.u16Height == pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stSrcSizeCfg.u16Height
        && pstSize->stSrcSizeCfg.u16Width == pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stSrcSizeCfg.u16Width)
    {
        enRet = E_HAL_QUERY_SCL_NONEED;
    }
    return enRet;
}

static inline HalSclQueryRet_e __HalSclCheckPortPreCropSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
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

static inline HalSclQueryRet_e __HalSclCheckPortDdaSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (pstSize->stDdaOutputSizeCfg.u16Height
            == pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stDdaOutputSizeCfg.u16Height
        && pstSize->stDdaOutputSizeCfg.u16Width
               == pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stDdaOutputSizeCfg.u16Width)
    {
        enRet = E_HAL_QUERY_SCL_NONEED;
    }
    return enRet;
}

static inline HalSclQueryRet_e __HalSclCheckPortHVSPFilterInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (pstSize->stFilterCfg.enType == pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stFilterCfg.enType
        && pstSize->stFilterCfg.pvCfg == pstHalHwCtx->stPortCfg[pstSize->pstInQ->enPortId].stFilterCfg.pvCfg)
    {
        enRet = E_HAL_QUERY_SCL_NONEED;
    }
    return enRet;
}

static inline HalSclQueryRet_e __HalSclCheckPortHVSPOutSizeInfo(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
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

static inline HalSclQueryRet_e __HalSclCheckSizeNeedChange(HalSetSizeConfig_t *pstSize, HalSclHwCtxConfig_t *pstHalHwCtx)
{
    HalSclQueryRet_e enRet;

    if (__HalSclCheckPortSrcSizeInfo(pstSize, pstHalHwCtx) == E_HAL_QUERY_SCL_NONEED
        && __HalSclCheckPortPreCropSizeInfo(pstSize, pstHalHwCtx) == E_HAL_QUERY_SCL_NONEED
        && __HalSclCheckPortDdaSizeInfo(pstSize, pstHalHwCtx) == E_HAL_QUERY_SCL_NONEED
        && __HalSclCheckPortHVSPOutSizeInfo(pstSize, pstHalHwCtx) == E_HAL_QUERY_SCL_NONEED
        && __HalSclCheckPortHVSPFilterInfo(pstSize, pstHalHwCtx) == E_HAL_QUERY_SCL_NONEED)
    {
        enRet = E_HAL_QUERY_SCL_NONEED;
    }
    else
    {
        enRet = E_HAL_QUERY_SCL_OK;
    }
    return enRet;
}

static inline HalSclQueryRet_e __HalSclCheckInputRation(HalSetInputConfig_t *pstInput)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstInput->bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    return enRet;
}

static inline HalSclQueryRet_e __HalSclCheckSizeRation(HalSetSizeConfig_t *pstSize)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstSize->bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else if ((pstSize->stPostCropCfg.stCropWin.u16Width % 2)
             || pstSize->stPostCropCfg.stCropWin.u16Width
                    > (HAL_SCL_IF_IS_420(pstSize->enPortFormat) ? HAL_SCL_IF_MAX_WIDTH(pstSize->pstInQ->enPortId) : 0x2000))
    {
        SCL_ERR("[%s] [%s @ %d] Port [%d] PostCropW [%d] must be [%d] align or small than [%d]\n", "HAL_SCL_IF",
                __FUNCTION__, 1075, pstSize->pstInQ->enPortId, pstSize->stPostCropCfg.stCropWin.u16Width, 2,
                HAL_SCL_IF_IS_420(pstSize->enPortFormat) ? HAL_SCL_IF_MAX_WIDTH(pstSize->pstInQ->enPortId) : 0x2000);
        enRet = E_HAL_QUERY_SCL_SIZEERR;
    }
    else if ((pstSize->stPostCropCfg.stCropWin.u16Height % HAL_SCL_IF_HEIGHT_ALIGN(pstSize->enPortFormat))
             || pstSize->stPostCropCfg.stCropWin.u16Height > 0x2000)
    {
        enRet = E_HAL_QUERY_SCL_SIZEERR;
        SCL_ERR("[%s] [%s @ %d] Port [%d] PostCropH [%d] must be [%d] align or small than [%d]\n", "HAL_SCL_IF",
                __FUNCTION__, 1088, pstSize->pstInQ->enPortId, pstSize->stPostCropCfg.stCropWin.u16Height,
                HAL_SCL_IF_HEIGHT_ALIGN(pstSize->enPortFormat), 0x2000);
    }
    else if (pstSize->stPreCropCfg.bCropEn && pstSize->bCheckSizeRation)
    {
        if (pstSize->stSrcSizeCfg.u16Width < pstSize->stPreCropCfg.stCropWin.u16Width
            || pstSize->stSrcSizeCfg.u16Height < pstSize->stPreCropCfg.stCropWin.u16Height)
        {
            enRet = E_HAL_QUERY_SCL_NONEED;
            SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
                    "[%s] [%s @ %d] Port [%d] PreCorp WH (%d, %d) is bigger than src WH (%d, %d)\n", "HAL_SCL_IF",
                    __FUNCTION__, 1102, pstSize->pstInQ->enPortId, pstSize->stPreCropCfg.stCropWin.u16Width,
                    pstSize->stPreCropCfg.stCropWin.u16Height, pstSize->stSrcSizeCfg.u16Width,
                    pstSize->stSrcSizeCfg.u16Height);
        }
    }
    return enRet;
}

static inline HalSclQueryRet_e __HalSclCheckImageRation(HalSetImageConfig_t *pstRot)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstRot->bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    return enRet;
}

static inline HalSclQueryRet_e __HalSclCheckDmaRation(HalSetDmaConfig_t *pstDma)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstDma->bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else if (pstDma->enCompress != E_HAL_COMPRESS_MODE_NONE)
    {
        SCL_ERR("[%s] [%s @ %d] Port [%d] Compress [%s] Not Support\n", "HAL_SCL_IF", __FUNCTION__, 1153,
                pstDma->pstInQ->enPortId, PARSING_SCL_IF_COMPRESS(pstDma->enCompress));
        enRet = E_HAL_QUERY_SCL_NOTSUPPORT;
    }
    else if (pstDma->pstInQ->enPortId != E_HAL_SCL_OUTPUT_PORT5 && pstDma->enPortFormat == E_HAL_SCLDMA_COLOR_SP420_TILE)
    {
        enRet = E_HAL_QUERY_SCL_NOTSUPPORT;
        SCL_ERR("[%s] [%s @ %d] Port [%d] Format [%s] Not Support\n", "HAL_SCL_IF", __FUNCTION__, 1163,
                pstDma->pstInQ->enPortId, PARSING_SCL_IF_COLOR(pstDma->enPortFormat));
    }
    return enRet;
}

static inline HalSclQueryRet_e __HalSclCheckProcessRation(HalSetProcessConfig_t *pstPro)
{
    HalSclQueryRet_e enRet = E_HAL_QUERY_SCL_OK;

    if (!pstPro->bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        if (pstPro->stDmaBufCfg.u32Stride[0] % HAL_SCL_IF_STRIDE_ALIGN(pstPro->enPortFormat))
        {
            enRet = E_HAL_QUERY_SCL_SIZEERR;
            SCL_ERR("[%s] [%s @ %d] Port [%d] Stride [%u] must be [%d] align\n", "HAL_SCL_IF", __FUNCTION__, 1241,
                    pstPro->pstInQ->enPortId, pstPro->stDmaBufCfg.u32Stride[0], HAL_SCL_IF_STRIDE_ALIGN(pstPro->enPortFormat));
        }
        if (pstPro->bSet && pstPro->stPreCropCfg.bCropEn
            && (pstPro->stSrcSizeCfg.u16Width < pstPro->stPreCropCfg.stCropWin.u16Width
                || pstPro->stSrcSizeCfg.u16Height < pstPro->stPreCropCfg.stCropWin.u16Height))
        {
            enRet = E_HAL_QUERY_SCL_SIZEERR;
            SCL_ERR("[%s] [%s @ %d] Port [%d] PreCrop WH (%d, %d) is bigger than src WH (%d, %d)\n", "HAL_SCL_IF",
                    __FUNCTION__, 1254, pstPro->pstInQ->enPortId, pstPro->stPreCropCfg.stCropWin.u16Width,
                    pstPro->stPreCropCfg.stCropWin.u16Height, pstPro->stSrcSizeCfg.u16Width, pstPro->stSrcSizeCfg.u16Height);
        }
        if (!pstPro->bSet)
        {
            enRet = E_HAL_QUERY_SCL_NONEED;
        }
        if (pstPro->bBindJpeFail)
        {
            enRet = E_HAL_QUERY_SCL_CFGERR;
        }
        if (pstPro->bBindJpdFail)
        {
            enRet = E_HAL_QUERY_SCL_CFGERR;
        }
        if (pstPro->bBindVenFail)
        {
            enRet = E_HAL_QUERY_SCL_CFGERR;
        }
    }
    return enRet;
}

static void _HalSclSetInputCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSetInputConfig_t *  pstInput    = (HalSetInputConfig_t *)pCfg;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] Ctx:0x%p @%llu\n", "HAL_SCL_IF", __FUNCTION__, 1225,
            pstInput->pstInQ->enPortId, pCtx, DrvSclOsGetSystemTimeStamp());
    HalSclHwSetInputConfig(pstHandler, pstInput);
    __HalSclSetInputConfigToHwHandler(pstInput, pstHalHwCtx);
}

static void _HalSclSetSizeCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSetSizeConfig_t *   pstSize     = (HalSetSizeConfig_t *)pCfg;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] Ctx:0x%p @%llu\n", "HAL_SCL_IF", __FUNCTION__, 1243,
            pstSize->pstInQ->enPortId, pCtx, DrvSclOsGetSystemTimeStamp());
    HalSclHwSetSizeConfig(pstHandler, pstSize);
    __HalSclSetPortSizeConfigToHwHandler(pstSize, pstHalHwCtx);
}

static void _HalSclSetRotationCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSetImageConfig_t *  pstImage    = (HalSetImageConfig_t *)pCfg;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;

    if (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT)
    {
        SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] Rot[%d]  Ctx:0x%p @%llu\n", "HAL_SCL_IF",
                __FUNCTION__, 1264, pstImage->pstInQ->enPortId, PARSING_SCL_IF_ROT(pstImage->enRot), pCtx,
                DrvSclOsGetSystemTimeStamp());
        HalSclHwSetDmaRot(pstHandler, pstImage);
    }
    else if (pstImage->enRot)
    {
        SCL_ERR("[%s] [%s @ %d] Ctx:[%p] Not Support Rot\n", "HAL_SCL_IF", __FUNCTION__, 1275, pCtx);
    }
    __HalSclSetPortImageConfigToHwHandler(pstImage, pstHalHwCtx);
}

static void _HalSclSetMirrorFlipCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSetImageConfig_t *  pstImage    = (HalSetImageConfig_t *)pCfg;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] bMirror[%d] bFlip [%d] Ctx:0x%p @%llu\n",
            "HAL_SCL_IF", __FUNCTION__, 1290, pstImage->pstInQ->enPortId, pstImage->bMirror, pstImage->bFlip, pCtx,
            DrvSclOsGetSystemTimeStamp());
    HalSclHwSetDmaMirror(pstHandler, pstImage);
    HalSclHwSetDmaFlip(pstHandler, pstImage);
    pstHalHwCtx->stPortCfg[pstImage->pstInQ->enPortId].bFlip   = pstImage->bFlip;
    pstHalHwCtx->stPortCfg[pstImage->pstInQ->enPortId].bMirror = pstImage->bMirror;
}

static void _HalSclSetDmaCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSetDmaConfig_t *    pstDma      = (HalSetDmaConfig_t *)pCfg;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] Ctx:0x%p @%llu\n", "HAL_SCL_IF", __FUNCTION__, 1312,
            pstDma->pstInQ->enPortId, pCtx, DrvSclOsGetSystemTimeStamp());
    HalSclHwSetDmaConfig(pstHandler, pstDma);
    __HalSclSetPortDmaConfigToHwHandler(pstDma, pstHalHwCtx);
}

static void _HalSclSetProcessCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSetProcessConfig_t *pstProcess  = (HalSetProcessConfig_t *)pCfg;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] Port [%d] Ctx:0x%p @%llu\n", "HAL_SCL_IF", __FUNCTION__, 1330,
            pstProcess->pstInQ->enPortId, pCtx, DrvSclOsGetSystemTimeStamp());
    HalSclHwSetDmaBufConfig(pstHandler, pstProcess);
    __HalSclSetPortBufferConfigToHwHandler(pstProcess, pstHalHwCtx);
}

static void _HalSclFlipRegCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler = (HalSclHandlerConfig_t *)pCtx;
    HalSetRegFilpConfig_t *pstFlip    = (HalSetRegFilpConfig_t *)pCfg;

    HalSclHwRegFlip(pstHandler, pstFlip);
}

static void _HalSclQpHistogramCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *    pstHandler = (HalSclHandlerConfig_t *)pCtx;
    HalSetQpHistogramConfig_t *pstQp      = (HalSetQpHistogramConfig_t *)pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x10, "[%s][%s @ %d] Port [%d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 1355,
            pstQp->pstInQ->enPortId, DrvSclOsGetSystemTimeStamp());
    HalSclHwGetQpHistogram(pstHandler, pstQp);
}

static void _HalSclSwResetCfg(void *pCtx, void *pCfg)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalSetSwResetConfig_t *pstReset    = (HalSetSwResetConfig_t *)pCfg;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x20, "[%s][%s @ %d]  Input:%d Ctx:0x%p @%llu\n", "HAL_SCL_IF", __FUNCTION__, 1370,
            pstReset->enInputMode, pCtx, DrvSclOsGetSystemTimeStamp());
    HalSclHwSwReset(pstReset);
    __HalSclSetResetConfigToHwHandler(pstReset, pstHalHwCtx);
}

static HalSclQueryRet_e _HalSclGetSwResetCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet;
    HalSclHandlerConfig_t *pstHandler = (HalSclHandlerConfig_t *)pCtx;
    HalQueryInputConfig_t *pstInQ     = (HalQueryInputConfig_t *)pCfg;
    HalSetSwResetConfig_t *pstReset   = (HalSetSwResetConfig_t *)pstInQ->pCfg;
    MhalSclHandleConfig_t *pstMhalCtx = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x20, "[%s][%s @ %d]\n", "HAL_SCL_IF", __FUNCTION__, 1389);
    pstReset->pstInQ = pstInQ;
    __HalSclGetResetInfoByMhalHandler(pstReset, pstMhalCtx);
    enRet = __HalSclCheckSwResetRation(pstReset);
    return enRet;
}

static HalSclQueryRet_e _HalSclGetInputCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetInputConfig_t *  pstInput    = (HalSetInputConfig_t *)pstInQ->pCfg;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    if (!pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        pstInput->pstInQ      = pstInQ;
        pstInput->bBind       = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind;
        pstInput->enInBind    = pstHalHwCtx->stPortCfg[pstInQ->enPortId].enInBind;
        pstInput->enPortIPMux = pstHalHwCtx->stPortCfg[pstInQ->enPortId].enPortIPMux;
        __HalSclGetInputInfoByMhalHandler(pstInput, pstMhalCtx);
        enRet = __HalSclCheckInputRation(pstInput);
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetSizeCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetSizeConfig_t *   pstSize     = (HalSetSizeConfig_t *)pstInQ->pCfg;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x40, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 1438,
            pstInQ->enPortId);
    if (!pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        pstSize->pstInQ      = pstInQ;
        pstSize->bBind       = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind;
        pstSize->enInBind    = pstHalHwCtx->stPortCfg[pstInQ->enPortId].enInBind;
        pstSize->enPortIPMux = pstHalHwCtx->stPortCfg[pstInQ->enPortId].enPortIPMux;
        __HalSclGetPortSizeInfoByMhalHandler(pstSize, pstMhalCtx);
        enRet = __HalSclCheckSizeRation(pstSize);
        if (enRet == E_HAL_QUERY_SCL_OK)
        {
            enRet = __HalSclCheckSizeNeedChange(pstSize, pstHalHwCtx);
        }
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetImageCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetImageConfig_t *  pstRot      = (HalSetImageConfig_t *)pstInQ->pCfg;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x40, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 1474,
            pstInQ->enPortId);
    if (!pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        pstRot->pstInQ = pstInQ;
        pstRot->bBind  = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind;
        __HalSclGetPortImageInfoByMhalHandler(pstRot, pstMhalCtx);
        enRet = __HalSclCheckImageRation(pstRot);
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetDmaCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetDmaConfig_t *    pstDma      = (HalSetDmaConfig_t *)pstInQ->pCfg;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x40, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 1504,
            pstInQ->enPortId);
    if (!pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        pstDma->pstInQ = pstInQ;
        pstDma->bBind  = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind;
        pstDma->bDmaEn = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bDmaEn;
        __HalSclGetPortDmaInfoByMhalHandler(pstDma, pstMhalCtx);
        enRet = __HalSclCheckDmaRation(pstDma);
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetProcessCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetProcessConfig_t *pstProcess  = (HalSetProcessConfig_t *)pstInQ->pCfg;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x40, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 1534,
            pstInQ->enPortId);
    if (!pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind)
    {
        enRet = E_HAL_QUERY_SCL_NOTBIND;
    }
    else
    {
        pstProcess->pstInQ = pstInQ;
        pstProcess->bBind  = pstHalHwCtx->stPortCfg[pstInQ->enPortId].bBind;
        __HalSclGetPortProcessInfoByMhalHandler(pstProcess, pstMhalCtx);
        __HalSclGetPortHandShakeInfoByMhalHandler(pstProcess, pstMhalCtx);
        enRet = __HalSclCheckProcessRation(pstProcess);
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetFlipRegCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e       enRet       = E_HAL_QUERY_SCL_OK;
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    HalQueryInputConfig_t *pstInQ      = (HalQueryInputConfig_t *)pCfg;
    HalSetRegFilpConfig_t *pstFlip     = (HalSetRegFilpConfig_t *)pstInQ->pCfg;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    short unsigned int     u16PortId;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x40, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 1566,
            pstInQ->enPortId);
    pstFlip->pstInQ      = pstInQ;
    pstFlip->CmdqHandler = pstMhalCtx->CmdqHandler;
    for (u16PortId = 0; u16PortId < E_HAL_DMA_PORT_MAX; u16PortId++)
    {
        if (pstHalHwCtx->stPortCfg[u16PortId].bBind)
        {
            pstFlip->bTrigEn[u16PortId] = pstMhalCtx->stCtx.bEn[u16PortId];
            if (gu8DmaProcess[u16PortId] && genDmaFormat[u16PortId] != pstHalHwCtx->stPortCfg[u16PortId].enPortFormat)
            {
                pstHalHwCtx->stPortCfg[u16PortId].bFormatChange = 1;
            }
            else
            {
                pstHalHwCtx->stPortCfg[u16PortId].bFormatChange = 0;
            }
            genDmaFormat[u16PortId]  = pstHalHwCtx->stPortCfg[u16PortId].enPortFormat;
            gu8DmaProcess[u16PortId] = 1;
        }
    }
    return enRet;
}

static HalSclQueryRet_e _HalSclGetQpHistogramCfg(void *pCtx, void *pCfg)
{
    HalSclQueryRet_e           enRet  = E_HAL_QUERY_SCL_OK;
    HalQueryInputConfig_t *    pstInQ = (HalQueryInputConfig_t *)pCfg;
    HalSetQpHistogramConfig_t *pstQp  = (HalSetQpHistogramConfig_t *)pstInQ->pCfg;

    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x10, "[%s][%s @ %d] Port [%d]\n", "HAL_SCL_IF", __FUNCTION__, 1601,
            pstInQ->enPortId);
    pstQp->pstInQ = pstInQ;
    return enRet;
}

static inline void _HalSclInitCallbackFunc(void)
{
    DrvSclOsMemset(gpfForSet, 0, sizeof(gpfForSet));
    DrvSclOsMemset(gpfForPatch, 0, sizeof(gpfForPatch));

    gpfForSet[E_HAL_VPE_SCL_MAIN][E_HAL_QUERY_SCL_ROTATION]     = _HalSclSetRotationCfg;
    gpfForSet[E_HAL_VPE_SCL_MAIN][E_HAL_QUERY_SCL_MIRRORFLIP]   = _HalSclSetMirrorFlipCfg;
    gpfForSet[E_HAL_VPE_SCL_MAIN][E_HAL_QUERY_SCL_DMACONFIG]    = _HalSclSetDmaCfg;
    gpfForSet[E_HAL_VPE_SCL_MAIN][E_HAL_QUERY_SCL_SIZECONFIG]   = _HalSclSetSizeCfg;
    gpfForSet[E_HAL_VPE_SCL_MAIN][E_HAL_QUERY_SCL_INPUTCONFIG]  = _HalSclSetInputCfg;
    gpfForSet[E_HAL_VPE_SCL_MAIN][E_HAL_QUERY_SCL_PROCESS]      = _HalSclSetProcessCfg;
    gpfForSet[E_HAL_VPE_SCL_MAIN][E_HAL_QUERY_SCL_FLIPREG]      = _HalSclFlipRegCfg;
    gpfForSet[E_HAL_VPE_SCL_MAIN][E_HAL_QUERY_SCL_QP_HISTOGRAM] = _HalSclQpHistogramCfg;
    gpfForSet[E_HAL_VPE_SCL_MAIN][E_HAL_QUERY_SCL_RESET]        = _HalSclSwResetCfg;

    gpfForSet[E_HAL_VPE_SCL_SUB][E_HAL_QUERY_SCL_ROTATION]     = _HalSclSetRotationCfg;
    gpfForSet[E_HAL_VPE_SCL_SUB][E_HAL_QUERY_SCL_MIRRORFLIP]   = _HalSclSetMirrorFlipCfg;
    gpfForSet[E_HAL_VPE_SCL_SUB][E_HAL_QUERY_SCL_DMACONFIG]    = _HalSclSetDmaCfg;
    gpfForSet[E_HAL_VPE_SCL_SUB][E_HAL_QUERY_SCL_SIZECONFIG]   = _HalSclSetSizeCfg;
    gpfForSet[E_HAL_VPE_SCL_SUB][E_HAL_QUERY_SCL_INPUTCONFIG]  = _HalSclSetInputCfg;
    gpfForSet[E_HAL_VPE_SCL_SUB][E_HAL_QUERY_SCL_PROCESS]      = _HalSclSetProcessCfg;
    gpfForSet[E_HAL_VPE_SCL_SUB][E_HAL_QUERY_SCL_FLIPREG]      = _HalSclFlipRegCfg;
    gpfForSet[E_HAL_VPE_SCL_SUB][E_HAL_QUERY_SCL_QP_HISTOGRAM] = _HalSclQpHistogramCfg;
    gpfForSet[E_HAL_VPE_SCL_SUB][E_HAL_QUERY_SCL_RESET]        = _HalSclSwResetCfg;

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

static inline void _HalSclInitCallbackFuncCfgSize(void)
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

static inline unsigned char _HalSclQueryPortIdSupport(HalVpeDmaPort_e enPortId)
{
    unsigned char bRet = 0;

    if (enPortId < E_HAL_DMA_PORT_MAX)
    {
        bRet = 1;
    }
    return bRet;
}

static inline void _HalSclQueryReturnSupport(HalQueryFuncConfig_t *pstQFunc)
{
    if (pstQFunc->stInQ.u32CfgSize != gu16PfCfgSize[pstQFunc->stInQ.enQF])
    {
        pstQFunc->stOutQ.enQueryRet = E_HAL_QUERY_SCL_CFGERR;
        SCL_ERR("[%s] [%s @ %d] QFunc [%s] config size err [%d][%d]\n", "HAL_SCL_IF", __FUNCTION__, 1680,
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
        SCL_ERR("[%s] [%s @ %d] not support func\n", "HAL_SCL_IF", __FUNCTION__, 1699);
    }
}

static inline void _HalSclQueryGetCallbackFunc(HalQueryFuncConfig_t *pstQFunc, HalVpeSclInstance_e enInst)
{
    if (_HalSclQueryPortIdSupport(pstQFunc->stInQ.enPortId))
    {
        pstQFunc->stOutQ.pfForSet   = gpfForSet[enInst][pstQFunc->stInQ.enQF];
        pstQFunc->stOutQ.pfForPatch = gpfForPatch[enInst][pstQFunc->stInQ.enQF];
    }
    else
    {
        SCL_ERR("[%s] [%s @ %d] QFunc [%s] Port [%d] Not Support\n", "HAL_SCL_IF", __FUNCTION__, 1712,
                PARSING_SCL_IF_QF(pstQFunc->stInQ.enQF), pstQFunc->stInQ.enPortId);
    }
}

static inline HalSclQueryRet_e _HalSclQueryGetInfoStruct(HalQueryInputConfig_t *pInQFunc, HalSclHandlerConfig_t *pstHandler)
{
    if (gpfForGetInfo[pInQFunc->enQF])
    {
        return gpfForGetInfo[pInQFunc->enQF](pstHandler, pInQFunc);
    }
    else
    {
        HAL_SCL_IF_BUG();
    }
    return E_HAL_QUERY_SCL_NOTSUPPORT;
}

static inline unsigned char _HalSclCreateGetRation(HalSclHandlerConfig_t *pstHandler)
{
    MhalSclHandleConfig_t *pstMhalCtx = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;

    if ((eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_ISP] | eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_VIF])
        & pstMhalCtx->eOutMode)
    {
        if ((pstMhalCtx->eOutMode ^ eAlreadyRealTimeBind[pstMhalCtx->eInMode]) & 0xFF)
        {
            SCL_ERR("[%s] [%s @ %d] [AlreadyBind WantBind] =  [%x %x]\n", "HAL_SCL_IF", __FUNCTION__, 1742,
                    eAlreadyRealTimeBind[pstMhalCtx->eInMode], pstMhalCtx->eOutMode);
            return 0;
        }
    }
    return 1;
}

static inline void _HalSclCreateGetBindInfo(void *pCtx)
{
    HalSclHandlerConfig_t *pstHandler  = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx  = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    HalSclHwCtxConfig_t *  pstHalHwCtx = (HalSclHwCtxConfig_t *)pstHandler->pvSclHalHwCtx;
    HalVpeDmaPort_e        enPortId;

    if (pstHalHwCtx && pstMhalCtx)
    {
        pstHalHwCtx->enIRQType = (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)  ? E_HAL_SCL_IRQ_M2M
                                 : (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF) ? E_HAL_SCL_IRQ_VIF
                                 : (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP) ? E_HAL_SCL_IRQ_DIP
                                 : (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT) ? E_HAL_SCL_IRQ_ROT
                                                                                     : E_HAL_SCL_IRQ_RT;
        for (enPortId = E_HAL_SCL_OUTPUT_PORT0; enPortId < E_HAL_DMA_PORT_MAX; enPortId++)
        {
            pstHalHwCtx->stPortCfg[enPortId].bBind =
                (enPortId < E_HAL_SCL_OUTPUT_PORT_NUM) ? ((pstMhalCtx->eOutMode & (1 << enPortId)) ? 1 : 0)
                : (enPortId == E_HAL_ROT_OUTPUT_PORT)  ? ((pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_ROT) ? 1 : 0)
                                                       : ((pstMhalCtx->eOutMode & E_HAL_SCL_OUTPUT_MODE_IN) ? 1 : 0);
            if ((pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ISP || pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF)
                && pstHalHwCtx->stPortCfg[enPortId].bBind)
            {
                eAlreadyRealTimeBind[pstMhalCtx->eInMode] |= (1 << enPortId);
            }
            pstHalHwCtx->stPortCfg[enPortId].bDmaEn   = pstHalHwCtx->stPortCfg[enPortId].bBind;
            pstHalHwCtx->stPortCfg[enPortId].enInBind = E_HAL_DMA_PORT_MAX;
            pstHalHwCtx->stPortCfg[enPortId].enPortIPMux =
                (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_RDMA)  ? E_HAL_SCL_IP_MUX_RDMA
                : (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_DIP) ? E_HAL_SCL_IP_MUX_DIP
                : (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_VIF) ? E_HAL_SCL_IP_MUX_VIF
                : (pstMhalCtx->eInMode == E_HAL_SCL_INPUT_MODE_ROT) ? E_HAL_SCL_IP_MUX_ROT
                                                                    : E_HAL_SCL_IP_MUX_ISP;
            if (pstMhalCtx->stCtx.stPortSizeCfg[enPortId].u16Width > HAL_SCL_IF_MAX_WIDTH(enPortId))
            {
                pstMhalCtx->stCtx.enPortFormat[enPortId] = E_HAL_SCLDMA_COLOR_YUYV422;
            }
            SCL_DBG(HAL_SCL_IF_DBG_LV & 0x02,
                    "[%s][%s @ %d] Port [%d] bBind [%d] DamEn [%d] InBind [%d] IpMux [%s] Ctx:0x%p\n", "HAL_SCL_IF",
                    __FUNCTION__, 1789, enPortId, pstHalHwCtx->stPortCfg[enPortId].bBind,
                    pstHalHwCtx->stPortCfg[enPortId].bDmaEn, pstHalHwCtx->stPortCfg[enPortId].enInBind,
                    PARSING_SCL_IF_IPMUX(pstHalHwCtx->stPortCfg[enPortId].enPortIPMux), pCtx);
        }
    }
}

static void _HalSclCreateInfoStructInit(void **ppvCfg, void *pCfg, HalSclQueryFunction_e enQF)
{
    ppvCfg[enQF] = pCfg;
    DrvSclOsMemset(pCfg, 0, gu16PfCfgSize[enQF]);
}

static inline void _HalSclCreateChannelInit(void *pCtx, void **ppvCfg)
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

static inline void _HalSclWaitInputSrcIdle(void *pCtx)
{
    short unsigned int     u16Cnt;
    HalSclHandlerConfig_t *pstHandler = (HalSclHandlerConfig_t *)pCtx;
    MhalSclHandleConfig_t *pstMhalCtx = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;

    CamOsPrintf(HAL_SCL_IF_KERN_DEBUG "[%s] [%s @ %d] %s Fence [0x%hx] Cmdq Idle [0x%hx]\n", "HAL_SCL_IF",
                __FUNCTION__, 1859, PARSING_SCL_IF_INPUTMODE(pstMhalCtx->eInMode),
                HalSclIrqGetRegVal(HAL_SCL_IF_FENCE_REG(pstMhalCtx)),
                HalSclIrqGetRegVal(HAL_SCL_IF_CMDQ_IDLE_REG(pstMhalCtx)) & 0x1);
    HalSclForceCmdqIrq(pstHandler, E_HAL_SCL_CMDQ_FORCE_OPEN);
    for (u16Cnt = 1; u16Cnt <= HAL_SCL_IF_WAIT_IDLE_CNT; u16Cnt++)
    {
        if (!(HalSclIrqGetRegVal(HAL_SCL_IF_CMDQ_IDLE_REG(pstMhalCtx)) & 0x1))
        {
            DrvSclOsDelayTask(2);
        }
        else
        {
            DrvSclOsDelayTask(2);
            if (HalSclIrqGetRegVal(HAL_SCL_IF_CMDQ_IDLE_REG(pstMhalCtx)) & 0x1)
            {
                break;
            }
        }
    }
    if (u16Cnt > HAL_SCL_IF_WAIT_IDLE_CNT)
    {
        SCL_ERR("[%s] [%s @ %d] Wait cmdq idle timeout [%d]\n", "HAL_SCL_IF", __FUNCTION__, 1889,
                HAL_SCL_IF_WAIT_IDLE_CNT);
    }
    HalSclForceCmdqIrq(pstHandler, E_HAL_SCL_CMDQ_FORCE_CLOSE);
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
        SCL_ERR("[%s] [%s @ %d] Ctx is NULL\n", "HAL_SCL_IF", __FUNCTION__, 1917);
        bRet = 1;
        return bRet;
    }
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s] [%s @ %d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 1921,
            DrvSclOsGetSystemTimeStamp());
    if (!_HalSclCreateGetRation((HalSclHandlerConfig_t *)pCtx))
    {
        SCL_ERR("[%s] [%s @ %d] Create check fail\n", "HAL_SCL_IF", __FUNCTION__, 1925);
        bRet = 1;
        return bRet;
    }
    _HalSclCreateGetBindInfo(pCtx);
    HalSclHwChanOpen((HalSclHandlerConfig_t *)pCtx);
    _HalSclCreateInfoStructInit(pvCfg, &stImg, E_HAL_QUERY_SCL_ROTATION);
    _HalSclCreateInfoStructInit(pvCfg, &stImg, E_HAL_QUERY_SCL_MIRRORFLIP);
    _HalSclCreateInfoStructInit(pvCfg, &stDma, E_HAL_QUERY_SCL_DMACONFIG);
    _HalSclCreateInfoStructInit(pvCfg, &stSize, E_HAL_QUERY_SCL_SIZECONFIG);
    _HalSclCreateInfoStructInit(pvCfg, &stInput, E_HAL_QUERY_SCL_INPUTCONFIG);
    _HalSclCreateInfoStructInit(pvCfg, &stPro, E_HAL_QUERY_SCL_PROCESS);
    _HalSclCreateChannelInit(pCtx, pvCfg);
    return bRet;
}

unsigned char HalSclQuery(void *pCtx, void *pCfg)
{
    unsigned char          bRet = 0;
    HalQueryFuncConfig_t * pQFunc;
    HalSclHandlerConfig_t *pstHandler;
    MhalSclHandleConfig_t *pstMhalCtx;

    if (pCtx == NULL || pCfg == NULL)
    {
        SCL_ERR("[%s] [%s @ %d] Ctx or Cfg is NULL\n", "HAL_SCL_IF", __FUNCTION__, 1954);
        bRet = 1;
        return bRet;
    }
    pQFunc     = (HalQueryFuncConfig_t *)pCfg;
    pstHandler = (HalSclHandlerConfig_t *)pCtx;
    pstMhalCtx = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x01, "[%s][%s @ %d] Port [%d] QueryFunc [%s] @%llu\n", "HAL_SCL_IF", __FUNCTION__,
            1962, pQFunc->stInQ.enPortId, PARSING_SCL_IF_QF(pQFunc->stInQ.enQF), DrvSclOsGetSystemTimeStamp());
    DrvSclOsMemset(&pQFunc->stOutQ, 0, sizeof(HalQueryOutputConfig_t));
    _HalSclQueryGetCallbackFunc(pQFunc, pstMhalCtx->eInst);
    _HalSclQueryReturnSupport(pQFunc);
    if (pQFunc->stOutQ.enQueryRet == E_HAL_QUERY_SCL_OK)
    {
        pQFunc->stOutQ.enQueryRet = _HalSclQueryGetInfoStruct(&pQFunc->stInQ, pstHandler);
    }
    if (pQFunc->stOutQ.enQueryRet != E_HAL_QUERY_SCL_OK)
    {
        if (pQFunc->stOutQ.enQueryRet == E_HAL_QUERY_SCL_NOTBIND || pQFunc->stOutQ.enQueryRet == E_HAL_QUERY_SCL_NONEED)
        {
            pQFunc->stOutQ.enQueryRet = E_HAL_QUERY_SCL_OK;
            pQFunc->stOutQ.pfForSet   = NULL;
            pQFunc->stOutQ.pfForPatch = NULL;
        }
        else
        {
            SCL_ERR("[%s] [%s @ %d] Port [%d] QueryFunc [%s] QueryRet [%s]\n", "HAL_SCL_IF", __FUNCTION__, 1984,
                    pQFunc->stInQ.enPortId, PARSING_SCL_IF_QF(pQFunc->stInQ.enQF),
                    PARSING_SCL_IF_QRET(pQFunc->stOutQ.enQueryRet));
        }
    }
    return bRet;
}

unsigned char HalSclWaitDone(void *pCtx, HalSclWaitDoneType_e enWait)
{
    HalSclHwWaitDone((HalSclHandlerConfig_t *)pCtx, enWait);
    return 0;
}

unsigned char HalSclCloseHw(void *pCtx)
{
    unsigned char          bRet = 0;
    HalSclHandlerConfig_t *pstHandler;
    MhalSclHandleConfig_t *pstMhalCtx;

    if (pCtx == NULL)
    {
        SCL_ERR("[%s] [%s @ %d] Ctx is NULL\n", "HAL_SCL_IF", __FUNCTION__, 2018);
        bRet = 1;
        return bRet;
    }
    SCL_DBG(HAL_SCL_IF_DBG_LV & 0x04, "[%s][%s @ %d] @%llu\n", "HAL_SCL_IF", __FUNCTION__, 2021,
            DrvSclOsGetSystemTimeStamp());
    pstHandler = (HalSclHandlerConfig_t *)pCtx;
    pstMhalCtx = (MhalSclHandleConfig_t *)pstHandler->pvSclMhalCtx;
    eAlreadyRealTimeBind[pstMhalCtx->eInMode] &= ~pstMhalCtx->eOutMode;
    _HalSclWaitInputSrcIdle(pCtx);
    HalSclHwClose(pstHandler);
    return bRet;
}

void HalSclGetHvspSramDataBuffer(unsigned char u8bUp, short unsigned int u16off, void **ppvBuf, unsigned char u8bHtbl)
{
    HalSclHvspSramDumpType_e enType;

    enType = u16off + (u8bHtbl ? E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_H : E_HAL_SCL_HVSP_SRAM_DUMP_HVSP0_V);
    if (enType < E_HAL_SCL_HVSP_SRAM_DUMP_NUM)
    {
        if (gpvHvspFilterTbl[enType] == NULL)
        {
            gpvHvspFilterTbl[enType] = DrvSclOsVirMemalloc(sizeof(MST_SRAM1_Main[0]));
        }
        *ppvBuf = gpvHvspFilterTbl[enType];
    }
}

void HalSclInit(void)
{
    if (gbSclHwInit)
    {
        return;
    }
    SCL_DBG(gbDbgMessageLv[0], "[%s][%s @ %d] Time [%llu]\n", "HAL_SCL_IF", __FUNCTION__, 2056,
            DrvSclOsGetSystemTimeStamp());
    eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_ISP]  = E_HAL_SCL_OUTPUT_MODE_INVALID;
    eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_RDMA] = E_HAL_SCL_OUTPUT_MODE_INVALID;
    eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_VIF]  = E_HAL_SCL_OUTPUT_MODE_INVALID;
    eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_DIP]  = E_HAL_SCL_OUTPUT_MODE_INVALID;
    eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_ROT]  = E_HAL_SCL_OUTPUT_MODE_INVALID;
    memset(genDmaFormat, 0, sizeof(genDmaFormat));
    memset(gu8DmaProcess, 0, sizeof(gu8DmaProcess));
    _HalSclInitCallbackFunc();
    _HalSclInitCallbackFuncCfgSize();
    HalSclHwInit();
    HalSclLpfFilterInit();
    gbSclHwInit = 1;
    DrvSclOsSetAccessRegMode(E_DRV_SCLOS_AccessReg_CMDQ);
    HalSclHwSetHvspSRAMTbl(0x00, NULL);
    HalSclHwSetHvspSRAMTbl(0x10, NULL);
    HalSclHwSetHvspSRAMTbl(0x01, NULL);
    HalSclHwSetHvspSRAMTbl(0x11, NULL);
    DrvSclOsSetAccessRegMode(E_DRV_SCLOS_AccessReg_CPU);
}

void HalSclDeInit(void)
{
    if (!gbSclHwInit)
    {
        return;
    }
    SCL_DBG(gbDbgMessageLv[0], "[%s][%s @ %d] Time [%llu]\n", "HAL_SCL_IF", __FUNCTION__, 2086,
            DrvSclOsGetSystemTimeStamp());
    HalSclHwDeInit();
    gbSclHwInit                                     = 0;
    eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_ISP]  = E_HAL_SCL_OUTPUT_MODE_INVALID;
    eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_RDMA] = E_HAL_SCL_OUTPUT_MODE_INVALID;
    eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_VIF]  = E_HAL_SCL_OUTPUT_MODE_INVALID;
    eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_DIP]  = E_HAL_SCL_OUTPUT_MODE_INVALID;
    eAlreadyRealTimeBind[E_HAL_SCL_INPUT_MODE_ROT]  = E_HAL_SCL_OUTPUT_MODE_INVALID;
}
