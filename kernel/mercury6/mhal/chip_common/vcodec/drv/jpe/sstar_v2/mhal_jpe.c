#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vcodec.h"
#include "../../pub/mhal_venc.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_defs.h"
#include "../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../hal/m6/jpe/sstar_v2/inc/jpe_rc_util.h"
#include "../../../hal/m6/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "inc/drv_jpe_ctx.h"
#include "../../sstar_v2/inc/drv_codec40_common.h"
#include "../../common/inc/drv_vcodec_common.h"
#include "inc/drv_jpe_dev.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../hal/common/inc/hal_math.h"
#include "../common/inc/drv_jpe_proc.h"
#include <linux/string.h>
#include <linux/moduleparam.h>

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_INFO(fmt, args...)                                                             \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 2)                                    \
            CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 3)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_CHECK_VERSION(ptr, type, ver)                                                                 \
    ({                                                                                                    \
        MS_U32 _rval = 0;                                                                                 \
        if ((ptr)->stVerCtl.u32Size != sizeof(type) || (ptr)->stVerCtl.u32Version != (ver))               \
        {                                                                                                 \
            VEN_ERR("The parameter size:(%u vs %u) version:(%u vs %u) does not match\n",                  \
                    (ptr)->stVerCtl.u32Size, sizeof(type), (ptr)->stVerCtl.u32Version, (ver));            \
            _rval = 1;                                                                                    \
        }                                                                                                 \
        _rval;                                                                                            \
    })

#define MEM_ALLC(s)                   \
    ({                                \
        ven_mem_allc_release_cnt++;   \
        CamOsMemAlloc(s);             \
    })

#define MEM_FREE(p)                   \
    do                                \
    {                                 \
        CamOsMemRelease(p);           \
        ven_mem_allc_release_cnt--;   \
    } while (0)

#define JPE_ALIGN_UP(x, a) (((x) + (a) - 1) & ~((a) - 1))

#define JPE_MIU1_ADDR_MASK 0x80000000

struct _performance_stati
{
    u64 total_time[2];
    u32 total_frame[2];
    u32 av_time[2];
    CamOsTimespec_t start[2];
};

typedef struct _performance_stati performance_stati;

extern u8 luminanceQTable[64];
extern u8 chrominanceQTable[64];

static inline u8 _JpeSpecForceDisable(JpeCtx_t *pJpeCtx);
u64 _JpeTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop);
inline MS_S32 _CheckDynamicSramConfig(MS_U32 u32Width, JpeRawFormat_e eRawFormat, MS_U32 u32InputYUVBuf1Size, MS_U32 u32InputYUVBuf2Size);
MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *pDev);
MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_JPE_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst);
MS_S32 MHAL_JPE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_JPE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);
MS_S32 MHAL_JPE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf);
MS_S32 MHAL_JPE_BarrierOneFrame(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_JPE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet);
MS_S32 MHAL_JPE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam);
MS_S32 MHAL_JPE_IsrProc(MHAL_VENC_DEV_HANDLE hDev);
MS_S32 MHAL_JPE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam);
MS_S32 MHAL_JPE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);
MS_S32 MHAL_JPE_EncodeCancel(MHAL_VENC_INST_HANDLE hInst);
MS_S32 MHAL_JPE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_ENC;

static performance_stati JpeDoneStart;
JpeDev_t *g_jpe_dev;
static JpeMMACB_t g_jpeMMACB;
ushort g_parallel_chn_inq = 1;
int g_perctx_fire_num = 2;

module_param(g_perctx_fire_num, int, 0644);
module_param(g_parallel_chn_inq, ushort, 0644);

static inline u8 _JpeSpecForceDisable(JpeCtx_t *pJpeCtx)
{
    JpeDev_t *pstJpeDev = (JpeDev_t *)pJpeCtx->pJpeDev;

    if (pstJpeDev->u8SpecCheckNeed == 1)
    {
        int32 u32frmCropW, u32frmCropH, u32FrmRateNum, u32FrmRateDen;
        JpeOpsCB_t *pJpeOpsCB = pJpeCtx->pJpeOpsCB;
        JpeOps_t *pJpeOps = (JpeOps_t *)pJpeOpsCB;

        u32frmCropW = pJpeOps->tRawDataCfg.uCropW;
        u32frmCropH = pJpeOps->tRawDataCfg.uCropH;
        u32FrmRateNum = pJpeOps->tRCCfg.uFrmRateNum;
        u32FrmRateDen = pJpeOps->tRCCfg.uFrmRateDen;

        if (CamOsMathDivU64((u64)u32frmCropW * u32frmCropH * u32FrmRateNum, u32FrmRateDen, &g_uiremainder) > 0x9F60000)
        {
            VEN_ERR(" Width:%d Height:%d Fps: %d not support\n", u32frmCropW, u32frmCropH, u32FrmRateNum / u32FrmRateDen);
            return 1;
        }
    }

    return 0;
}

u64 _JpeTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop)
{
    return (u64)(stop->nSec - start->nSec) * 1000000000 + ((u64)stop->nNanoSec - start->nNanoSec);
}

inline MS_S32 _CheckDynamicSramConfig(MS_U32 u32Width, JpeRawFormat_e eRawFormat, MS_U32 u32InputYUVBuf1Size, MS_U32 u32InputYUVBuf2Size)
{
    MS_U32 u32MaxJpegSramSize;

    if (eRawFormat == JPE_RAW_NV12 || eRawFormat == JPE_RAW_NV21)
    {
        u32MaxJpegSramSize = JPE_ALIGN_UP(u32Width, 8) * 16 * 3;
        if (u32InputYUVBuf1Size < JPE_ALIGN_UP(u32Width, 8) * 16 * 2 || u32InputYUVBuf2Size < JPE_ALIGN_UP(u32Width, 8) * 16)
        {
            VEN_ERR("%s:%d sram size is not enough, u32SramSize=%d, %d, u32MaxJpegSramSize=%d.\n", __FUNCTION__, 234, u32InputYUVBuf1Size,
                    u32InputYUVBuf2Size, u32MaxJpegSramSize);
            return E_MHAL_ERR_NOMEM;
        }
    }
    else if (eRawFormat == JPE_RAW_YUYV || eRawFormat == JPE_RAW_YVYU)
    {
        u32MaxJpegSramSize = JPE_ALIGN_UP(u32Width, 8) * 16 * 2;
        if (u32InputYUVBuf1Size < u32MaxJpegSramSize)
        {
            VEN_ERR("%s:%d sram size is not enough, u32SramSize=%d u32MaxJpegSramSize=%d.\n", __FUNCTION__, 241, u32InputYUVBuf1Size,
                    u32MaxJpegSramSize);
            return E_MHAL_ERR_NOMEM;
        }
    }
    else
    {
        VEN_ERR("%s:%d unknown width=%d eRawFormat=%d.\n", __FUNCTION__, 245, u32Width, eRawFormat);
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    return 0;
}

MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *pDev)
{
    JpeDev_t *pJpeDev;

    *pDev = NULL;

    if (g_jpe_dev)
    {
        *pDev = g_jpe_dev;
        g_jpe_dev->iDevUsers++;
        return 0;
    }

    pJpeDev = MEM_ALLC(sizeof(JpeDev_t));
    if (!pJpeDev)
    {
        VEN_ERR("MEM_ALLOC g_jpe_dev fail\n");
        goto RETURN_ERR;
    }

    memset(pJpeDev, 0, sizeof(JpeDev_t));

    pJpeDev->pJpeIosCB = JpeIosAcquire("jpe");
    if (!pJpeDev->pJpeIosCB)
    {
        goto RELEASE_DEV;
    }

    CamOsMutexInit(&pJpeDev->m_mutex);
    CamOsMutexInit(&pJpeDev->m_stream);

    jpe_dev_init(pJpeDev);
    JpeProcInit(pJpeDev);
    CamOsGetMonotonicTime(&JpeDoneStart.start[0]);
    CamOsGetMonotonicTime(&JpeDoneStart.start[1]);

    g_jpe_dev = *pDev = pJpeDev;
    pJpeDev->iDevUsers++;

    return 0;

RELEASE_DEV:
    {
        JpeIosCB_t *pJpeIosCB = pJpeDev->pJpeIosCB;

        if (pJpeIosCB)
        {
            pJpeIosCB->release(pJpeIosCB);
        }
    }
    MEM_FREE(pJpeDev);

RETURN_ERR:
    return E_MHAL_ERR_ILLEGAL_PARAM;
}

MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev)
{
    MHAL_ErrCode_e eError = 0;
    JpeDev_t *pJpeDev = (JpeDev_t *)hDev;
    JpeIosCB_t *pJpeIosCB;

    if (pJpeDev)
    {
        if (--pJpeDev->iDevUsers == 0)
        {
            CamOsMutexDestroy(&pJpeDev->m_mutex);
            CamOsMutexDestroy(&pJpeDev->m_stream);
            JpeProcDeInit(pJpeDev);
            jpe_dev_deinit(pJpeDev);
            pJpeIosCB = pJpeDev->pJpeIosCB;
            if (pJpeIosCB)
            {
                pJpeIosCB->release(pJpeIosCB);
                pJpeDev->pJpeIosCB = NULL;
            }
            MEM_FREE(pJpeDev);
            g_jpe_dev = NULL;
        }
    }
    else
    {
        eError = E_MHAL_ERR_NULL_PTR;
    }

    return eError;
}

MS_S32 MHAL_JPE_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_ErrCode_e eError = 0;
    MHAL_VENC_MMA_CB_t *pVEncMMACB;

    switch (eType)
    {
        case E_MHAL_VENC_MMA_CB:
            if (!pstParam)
            {
                return E_MHAL_ERR_NULL_PTR;
            }

            pVEncMMACB = (MHAL_VENC_MMA_CB_t *)pstParam;

            if (g_jpeMMACB.Alloc && g_jpeMMACB.Free && g_jpeMMACB.Map && g_jpeMMACB.Unmap && g_jpeMMACB.Flush)
            {
                VEN_WRN("venc MMA callback function duplicate registration Force OverWrite!!\n");
            }

            if (!pVEncMMACB->Map || !pVEncMMACB->Unmap || !pVEncMMACB->AllocMma || !pVEncMMACB->FreeMma || !pVEncMMACB->Flush)
            {
                VEN_ERR("venc MMA callback function is NULL!\n");
                return E_MHAL_ERR_NULL_PTR;
            }

            g_jpeMMACB.Alloc = (int32(*)(void *, uchar *, uchar *, uint32, uint64 *))pVEncMMACB->AllocMma;
            g_jpeMMACB.Free = (int32(*)(void *, uint64))pVEncMMACB->FreeMma;
            g_jpeMMACB.Map = (void *(*)(uint64, uint32, uchar))pVEncMMACB->Map;
            g_jpeMMACB.Unmap = pVEncMMACB->Unmap;
            g_jpeMMACB.Flush = (int32(*)(void *, uint32))pVEncMMACB->Flush;
            break;

        case E_MHAL_VENC_CLK:
            VEN_ERR("In %s E_MHAL_VENC_CLK is not support!\n", __func__);
            break;

        default:
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return eError;
}

MS_S32 MHAL_JPE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    JpeDev_t *pJpeDev = (JpeDev_t *)hDev;
    MHAL_ErrCode_e eError = 0;
    MHAL_VENC_ParamInt_t *pVEncInt;
    MHAL_VENC_ResolutionAlign_t *pVEncResolutionAlign;
    MHAL_VENC_ResolutionSpec_t *pVEncResolutionSpec;

    switch (eType)
    {
        case E_MHAL_VENC_CLK:
            VEN_ERR("In %s E_MHAL_VENC_CLK is not support!\n", __func__);
            break;

        case E_MHAL_VENC_HW_IRQ_NUM:
            if (!pstParam || !pJpeDev)
            {
                return E_MHAL_ERR_NULL_PTR;
            }
            pVEncInt = (MHAL_VENC_ParamInt_t *)pstParam;
            if (VEN_CHECK_VERSION(pVEncInt, MHAL_VENC_ParamInt_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            pVEncInt->u32Val = pJpeDev->uIrqNum;
            break;

        case E_MHAL_VENC_HW_CMDQ_BUF_LEN:
            if (!pstParam)
            {
                return E_MHAL_ERR_NULL_PTR;
            }
            pVEncInt = (MHAL_VENC_ParamInt_t *)pstParam;
            if (VEN_CHECK_VERSION(pVEncInt, MHAL_VENC_ParamInt_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            pVEncInt->u32Val = 0x1800;
            break;

        case E_MHAL_VENC_HW_RESOLUTION_ALIGN:
            if (!pstParam)
            {
                return E_MHAL_ERR_NULL_PTR;
            }
            pVEncResolutionAlign = (MHAL_VENC_ResolutionAlign_t *)pstParam;
            if (VEN_CHECK_VERSION(pVEncResolutionAlign, MHAL_VENC_ResolutionAlign_t, 2))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            memset(pVEncResolutionAlign, 0, sizeof(MHAL_VENC_ResolutionAlign_t));
            pVEncResolutionAlign->u32AlignW = 8;
            pVEncResolutionAlign->u32AlignH = 2;
            pVEncResolutionAlign->u32AlignCropX = 256;
            pVEncResolutionAlign->u32AlignCropY = 16;
            pVEncResolutionAlign->u32AlignCropW = 8;
            pVEncResolutionAlign->u32AlignCropH = 2;
            pVEncResolutionAlign->u32AlignBufW = 16;
            pVEncResolutionAlign->u32AlignBufH = 16;
            pVEncResolutionAlign->tInputNormal.u32AlignBufW = 16;
            pVEncResolutionAlign->tInputNormal.u32AlignBufH = 16;
            pVEncResolutionAlign->tInputRing.u32AlignBufW = 16;
            pVEncResolutionAlign->tInputRing.u32AlignBufH = 16;
            pVEncResolutionAlign->tInputRing.u16AlignRingBufHeight = 16;
            pVEncResolutionAlign->tInputRing422.u32AlignBufW = 16;
            pVEncResolutionAlign->tInputRing422.u32AlignBufH = 8;
            pVEncResolutionAlign->tInputRing422.u16AlignRingBufHeight = 8;
            pVEncResolutionAlign->tInputIMI.u32AlignBufW = 16;
            pVEncResolutionAlign->tInputIMI.u32AlignBufH = 16;
            pVEncResolutionAlign->tInputIMI.u16AlignRingBufHeight = 16;
            pVEncResolutionAlign->tInputIMI422.u32AlignBufW = 16;
            pVEncResolutionAlign->tInputIMI422.u32AlignBufH = 8;
            pVEncResolutionAlign->tInputIMI422.u16AlignRingBufHeight = 8;
            break;

        case E_MHAL_VENC_HW_RESOLUTION_SPEC:
            if (!pstParam)
            {
                return E_MHAL_ERR_NULL_PTR;
            }
            pVEncResolutionSpec = (MHAL_VENC_ResolutionSpec_t *)pstParam;
            if (VEN_CHECK_VERSION(pVEncResolutionSpec, MHAL_VENC_ResolutionSpec_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            memset(pVEncResolutionSpec, 0, sizeof(MHAL_VENC_ResolutionSpec_t));
            pVEncResolutionSpec->u32MinWidth = 16;
            pVEncResolutionSpec->u32MinHeight = 16;
            pVEncResolutionSpec->u32MaxWidth = 8192;
            pVEncResolutionSpec->u32MaxPixel = 0x4000000;
            break;

        case E_MHAL_VENC_EXTRA_CAPABILITY:
        {
            MHAL_VENC_EXTRA_CAPABILITY_t *pVEncExtraCapability;

            if (!pstParam)
            {
                return E_MHAL_ERR_NULL_PTR;
            }
            pVEncExtraCapability = (MHAL_VENC_EXTRA_CAPABILITY_t *)pstParam;
            if (VEN_CHECK_VERSION(pVEncExtraCapability, MHAL_VENC_EXTRA_CAPABILITY_t, 2))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            memset(pVEncExtraCapability, 0, sizeof(MHAL_VENC_EXTRA_CAPABILITY_t));
            pVEncExtraCapability->bExternalRingSupport = TRUE;
            pVEncExtraCapability->bNeedPadding = FALSE;
            pVEncExtraCapability->bImiSupport = TRUE;
            pVEncExtraCapability->u32ImiMaxWidth420 = 2624;
            pVEncExtraCapability->u32ImiMaxWidth422 = 4096;
            pVEncExtraCapability->u8MaxCountPerChn = g_perctx_fire_num;
            pVEncExtraCapability->bParallelChannelInqueue = g_parallel_chn_inq;
            break;
        }

        case E_MHAL_VENC_DEV_SUPPORT:
        {
            MHAL_VCODEC_DevSupport_t *pVEncDevSupport;

            if (!pstParam)
            {
                return E_MHAL_ERR_NULL_PTR;
            }
            pVEncDevSupport = (MHAL_VCODEC_DevSupport_t *)pstParam;
            if (VEN_CHECK_VERSION(pVEncDevSupport, MHAL_VCODEC_DevSupport_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            pVEncDevSupport->bDevSupport = TRUE;
            break;
        }

        default:
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return eError;
}

MS_S32 MHAL_JPE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst)
{
    JpeDev_t *pJpeDev = (JpeDev_t *)hDev;
    JpeCtx_t *pJpeCtx;
    MHAL_ErrCode_e eError;

    if (!pJpeDev)
    {
        return E_MHAL_ERR_NULL_PTR;
    }

    pJpeCtx = JpeCtxAcquire(pJpeDev);
    if (!pJpeCtx)
    {
        VEN_ERR("%s:%d JpeCtxAcquire Fail\n", __FUNCTION__, 582);
        eError = E_MHAL_ERR_BUSY;
        goto RETURN;
    }

    pJpeDev->nRefCount++;
    *phInst = pJpeCtx;

    return 0;

RETURN:
    VEN_ERR("%s:%d\n", __FUNCTION__, 595);
    return eError;
}

MS_S32 MHAL_JPE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst)
{
    MHAL_ErrCode_e eError = 0;
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeDev_t *pJpeDev;

    if (pJpeCtx)
    {
        pJpeDev = pJpeCtx->pJpeDev;
        pJpeDev->nRefCount--;
        pJpeCtx->pRelease(pJpeCtx);
    }
    else
    {
        eError = E_MHAL_ERR_NULL_PTR;
    }

    return eError;
}

static void _JpeCheckRestartInterval(JpeCtx_t *pJpeCtx, uint32 uWidth, uint32 uHeight)
{
    JpeCfg tJpeCfg;
    uint32 uMbW = (uWidth + 15) >> 4;
    uint32 uMbH = (uHeight + 15) >> 4;

    memset(&tJpeCfg, 0, sizeof(JpeCfg));
    tJpeCfg.type = JPE_CFG_RST;
    JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

    if (tJpeCfg.args.tRstCfg.uRestartInterval
        && (tJpeCfg.args.tRstCfg.uRestartInterval < uMbW || tJpeCfg.args.tRstCfg.uRestartInterval >= uMbW * uMbH))
    {
        VEN_WRN("picture size changed, restart interval is invalid\n");
        tJpeCfg.args.tRstCfg.uRestartInterval = 0;
        tJpeCfg.args.tRstCfg.bRstIrqEnable = 0;
        JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
    }
}

MS_S32 MHAL_JPE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_ErrCode_e eError = 0;
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeCfg tJpeCfg;
    int i;

    if (!pJpeCtx)
    {
        VEN_ERR("In %s parameter pJpeCtx is null! err = %x\n", __func__, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }

    memset(&tJpeCfg, 0, sizeof(JpeCfg));

    switch (eType)
    {
        case E_MHAL_VENC_IDX_STREAM_ON:
        {
            MHAL_VENC_InternalBuf_t *pVEncBuf = (MHAL_VENC_InternalBuf_t *)pstParam;
            JpeInternalBuf *pInternalBuf = &tJpeCfg.args.tInternalBufCfg;

            if (pVEncBuf)
            {
                if (VEN_CHECK_VERSION(pVEncBuf, MHAL_VENC_InternalBuf_t, 1))
                {
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                }

                if (_JpeSpecForceDisable(pJpeCtx))
                {
                    return E_MHAL_ERR_NOT_SUPPORT;
                }

                if (pVEncBuf->pu8IntrAlVirBuf)
                {
                    pInternalBuf->tTotalBuf.pVirAddr = pVEncBuf->pu8IntrAlVirBuf;
                    pInternalBuf->tTotalBuf.uMiuAddr = (uint32)pVEncBuf->phyIntrAlPhyBuf;
                    pInternalBuf->tTotalBuf.uBufSize = pVEncBuf->u32IntrAlBufSize;
                }
                else
                {
                    VEN_DBG("%s, stream on without AlBuf\n", __func__);
                }

                tJpeCfg.type = JPE_CFG_INTERNALBUF;
                JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
            }

            JpeCtxStreamOn(pJpeCtx, 1);
            break;
        }

        case E_MHAL_VENC_IDX_STREAM_OFF:
        {
            JpeRC_t *pRCCfg = &tJpeCfg.args.tRCCfg;

            tJpeCfg.type = JPE_CFG_RC;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);
            memcpy(pRCCfg->uYQTable, luminanceQTable, sizeof(pRCCfg->uYQTable));
            memcpy(pRCCfg->uCQTable, chrominanceQTable, sizeof(pRCCfg->uCQTable));
            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);

            memset(&tJpeCfg, 0, sizeof(JpeCfg));
            tJpeCfg.type = JPE_CFG_CMDQ;
            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);

            CamOsUsSleep(4000);

            JpeCtxStreamOn(pJpeCtx, 0);
            break;
        }

        case E_MHAL_VENC_PARTIAL_NOTIFY:
            VEN_WRN("not support E_MHAL_VENC_PARTIAL_NOTIFY\n");
            break;

        case E_MHAL_VENC_JPEG_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pVEncRes = (MHAL_VENC_Resoluton_t *)pstParam;
            JpeRawData_t *pJpeRawData = &tJpeCfg.args.tRawDataCfg;

            if (VEN_CHECK_VERSION(pVEncRes, MHAL_VENC_Resoluton_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if ((pVEncRes->u32Width & 0x7) || (pVEncRes->u32Height & 0x1))
            {
                VEN_ERR("width(%d) need %dx and height(%d) need %dx\n", pVEncRes->u32Width, 8, pVEncRes->u32Height, 2);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_RAWDATA;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            if (pJpeRawData->uWidth != pVEncRes->u32Width || pJpeRawData->uHeight != pVEncRes->u32Height
                || (!pJpeRawData->uCropW && !pJpeRawData->uCropH && !pJpeRawData->uCropOffsetX && !pJpeRawData->uCropOffsetY))
            {
                pJpeRawData->uCropW = pVEncRes->u32Width;
                pJpeRawData->uCropH = pVEncRes->u32Height;
                pJpeRawData->uCropOffsetX = 0;
                pJpeRawData->uCropOffsetY = 0;
            }

            pJpeRawData->uWidth = pVEncRes->u32Width;
            pJpeRawData->uHeight = pVEncRes->u32Height;

            if (pJpeRawData->uCropW < 16 || pJpeRawData->uCropW > 8192 || pJpeRawData->uCropH < 16
                || pJpeRawData->uCropW * pJpeRawData->uCropH > 0x4000000)
            {
                VEN_ERR("Res(%dx%d) not support min(%d, %d)max width:%d max_pixel:%d\n", pJpeRawData->uCropW, pJpeRawData->uCropH, 16, 16, 8192,
                        0x4000000);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            switch (pVEncRes->eFmt)
            {
                case E_MHAL_VENC_FMT_NV12:
                    pJpeRawData->eRawFormat = JPE_RAW_NV12;
                    break;
                case E_MHAL_VENC_FMT_NV21:
                    pJpeRawData->eRawFormat = JPE_RAW_NV21;
                    break;
                case E_MHAL_VENC_FMT_YUYV:
                    pJpeRawData->eRawFormat = JPE_RAW_YUYV;
                    break;
                case E_MHAL_VENC_FMT_YVYU:
                    pJpeRawData->eRawFormat = JPE_RAW_YVYU;
                    break;
                default:
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
            }

            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
            _JpeCheckRestartInterval(pJpeCtx, pJpeRawData->uCropW, pJpeRawData->uCropH);
            if (_JpeSpecForceDisable(pJpeCtx))
            {
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            break;
        }

        case E_MHAL_VENC_JPEG_CROP:
        {
            MHAL_VENC_CropCfg_t *pVEncCrop = (MHAL_VENC_CropCfg_t *)pstParam;
            JpeRawData_t *pJpeRawData = &tJpeCfg.args.tRawDataCfg;

            if (VEN_CHECK_VERSION(pVEncCrop, MHAL_VENC_CropCfg_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_RAWDATA;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            if (!pVEncCrop->stRect.u32W || !pVEncCrop->stRect.u32H || pVEncCrop->stRect.u32X + pVEncCrop->stRect.u32W > pJpeRawData->uWidth
                || pVEncCrop->stRect.u32Y + pVEncCrop->stRect.u32H > pJpeRawData->uHeight
                || (pVEncCrop->stRect.u32W & 0x7) || (pVEncCrop->stRect.u32H & 0x1) || (pVEncCrop->stRect.u32X & 0xFF)
                || (pVEncCrop->stRect.u32Y & 0xF))
            {
                VEN_ERR("Crop(w:%d,h:%d,x:%d,y:%d) not support, need w:%dx,h:%dx,x:%dx,y:%dx \n", pVEncCrop->stRect.u32W, pVEncCrop->stRect.u32H,
                        pVEncCrop->stRect.u32X, pVEncCrop->stRect.u32Y, 8, 2, 256, 16);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (pVEncCrop->stRect.u32W < 16 || pVEncCrop->stRect.u32W > 8192 || pVEncCrop->stRect.u32H < 16
                || pVEncCrop->stRect.u32W * pVEncCrop->stRect.u32H > 0x4000000)
            {
                VEN_ERR("Crop(%dx%d) not support min(%d, %d)max width:%d max_pixel:%d\n", pVEncCrop->stRect.u32W, pVEncCrop->stRect.u32H, 16, 16,
                        8192, 0x4000000);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            pJpeRawData->uCropW = pVEncCrop->stRect.u32W;
            pJpeRawData->uCropH = pVEncCrop->stRect.u32H;
            pJpeRawData->uCropOffsetX = pVEncCrop->stRect.u32X;
            pJpeRawData->uCropOffsetY = pVEncCrop->stRect.u32Y;

            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
            _JpeCheckRestartInterval(pJpeCtx, pJpeRawData->uCropW, pJpeRawData->uCropH);
            if (_JpeSpecForceDisable(pJpeCtx))
            {
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            break;
        }

        case E_MHAL_VENC_JPEG_RC:
        {
            MHAL_VENC_RcInfo_t *pVEncRcInfo = (MHAL_VENC_RcInfo_t *)pstParam;
            JpeRC_t *pRCCfg = &tJpeCfg.args.tRCCfg;

            if (VEN_CHECK_VERSION(pVEncRcInfo, MHAL_VENC_RcInfo_t, 2))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_RC;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_JPEGFIXQP)
            {
                if (pVEncRcInfo->stAttrMJPGFixQp.u32Qfactor > 90)
                {
                    VEN_ERR("Qf need [%d,%d], set user qtable with qf=0\n", 1, 90);
                }

                pRCCfg->eRCMod = JPE_RCMOD_CQP;
                pRCCfg->uQFactor = pVEncRcInfo->stAttrMJPGFixQp.u32Qfactor;
                for (i = 0; i < 64; i++)
                {
                    pRCCfg->uYQTable[i] = pVEncRcInfo->stAttrMJPGFixQp.u8YQt[i];
                }
                for (i = 0; i < 64; i++)
                {
                    pRCCfg->uCQTable[i] = pVEncRcInfo->stAttrMJPGFixQp.u8CbCrQt[i];
                }
                pRCCfg->uFrmRateNum = pVEncRcInfo->stAttrMJPGFixQp.u32SrcFrmRateNum;
                pRCCfg->uFrmRateDen = pVEncRcInfo->stAttrMJPGFixQp.u32SrcFrmRateDen;
            }
            else if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_JPEGCBR)
            {
                pRCCfg->eRCMod = JPE_RCMOD_CBR;
                pRCCfg->uMaxQFactor = pVEncRcInfo->stAttrMJPGCbr.u32MaxQfactor;
                if (pRCCfg->uMaxQFactor < 1 || pRCCfg->uMaxQFactor > 90)
                {
                    VEN_WRN("maxqp %u is invalid, set %d instead\n", pRCCfg->uMaxQFactor, 90);
                    pRCCfg->uMaxQFactor = 90;
                }

                pRCCfg->uMinQFactor = pVEncRcInfo->stAttrMJPGCbr.u32MinQfactor;
                if (pRCCfg->uMinQFactor < 1 || pRCCfg->uMinQFactor > 90)
                {
                    VEN_WRN("minqp %d is invalid, set %d instead\n", pRCCfg->uMinQFactor, 1);
                    pRCCfg->uMinQFactor = 1;
                }

                pRCCfg->uFrmRateNum = pVEncRcInfo->stAttrMJPGCbr.u32SrcFrmRateNum;
                pRCCfg->uFrmRateDen = pVEncRcInfo->stAttrMJPGCbr.u32SrcFrmRateDen;
                pRCCfg->uBitRate = pVEncRcInfo->stAttrMJPGCbr.u32BitRate;
                for (i = 0; i < 64; i++)
                {
                    pRCCfg->uYQTable[i] = pVEncRcInfo->stAttrMJPGCbr.u8YQt[i];
                }
                for (i = 0; i < 64; i++)
                {
                    pRCCfg->uCQTable[i] = pVEncRcInfo->stAttrMJPGCbr.u8CbCrQt[i];
                }
            }

            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
            if (_JpeSpecForceDisable(pJpeCtx))
            {
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            break;
        }

        case E_MHAL_VENC_FRAME_CFG:
        {
            MHAL_VENC_FrameCfg_t *pVEncFrameCfg = (MHAL_VENC_FrameCfg_t *)pstParam;
            JpeFrameCfg_t *pFrameCfg = &tJpeCfg.args.tFrameCfg;

            if (VEN_CHECK_VERSION(pVEncFrameCfg, MHAL_VENC_FrameCfg_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_FRAME;
            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);

            pFrameCfg->iQfOffset = pVEncFrameCfg->s8QpOffset;
            if (pVEncFrameCfg->u32IFrmSizeThr & 0xF)
            {
                pFrameCfg->uFrmSizeThr = 0;
                VEN_ERR("Buff size threshold need 16-byte unit");
            }
            else
            {
                pFrameCfg->uFrmSizeThr = pVEncFrameCfg->u32IFrmSizeThr;
            }

            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
            break;
        }

        case E_MHAL_VENC_JPEG_RESTART_INTERVAL:
        {
            MHAL_VENC_RestartInterval_t *pVEncRestartInterval = (MHAL_VENC_RestartInterval_t *)pstParam;
            uint32 uRestartInterval;
            JpeRawData_t *pJpeRawData = &tJpeCfg.args.tRawDataCfg;

            if (VEN_CHECK_VERSION(pVEncRestartInterval, MHAL_VENC_RestartInterval_t, 2))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_RAWDATA;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            uRestartInterval = pVEncRestartInterval->u32RestartIntervalRowCount * ((pJpeRawData->uCropW + 15) >> 4);
            if (((pJpeRawData->uCropW + 15) >> 4) * ((pJpeRawData->uCropH + 15) >> 4) <= uRestartInterval)
            {
                uRestartInterval = 0;
                VEN_ERR("Restart Interval out of range! encode without restart.\n");
            }

            tJpeCfg.type = JPE_CFG_RST;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            tJpeCfg.args.tRstCfg.uRestartInterval = uRestartInterval;
            tJpeCfg.args.tRstCfg.bRstIrqEnable = pVEncRestartInterval->bRstIrqEnable;

            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
            break;
        }

        case E_MHAL_VENC_JPEG_HEADER_REMOVE:
        {
            MHAL_VENC_JpeHeaderRemove_t *pVEncJpeHeader = (MHAL_VENC_JpeHeaderRemove_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncJpeHeader, MHAL_VENC_JpeHeaderRemove_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_HEAD;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            tJpeCfg.args.tHeadCfg.bHeaderRemove = pVEncJpeHeader->bEnable;

            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
            break;
        }

        case E_MHAL_VENC_FLUSH_FUNC:
        {
            MHAL_VENC_FlushCacheCfg_t *pVencFlushCacheCfg = (MHAL_VENC_FlushCacheCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pVencFlushCacheCfg, MHAL_VENC_FlushCacheCfg_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_FLUSH_CACHE;
            tJpeCfg.args.tFlushCfg.pJpeFlushFunc = pVencFlushCacheCfg->pFlushCacheCb;

            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
            break;
        }

        case E_MHAL_VENC_JPEG_USER_DATA:
        {
            MHAL_VENC_UserData_t *pVEncUserData = (MHAL_VENC_UserData_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncUserData, MHAL_VENC_UserData_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (pVEncUserData->u32Len < 1 || pVEncUserData->u32Len > 1024 || !pVEncUserData->pu8Data)
            {
                VEN_ERR("invalid input buffer:%p len:%d Range[1, 1024]\n", pVEncUserData->pu8Data, pVEncUserData->u32Len);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_USER_DATA;
            tJpeCfg.args.tUserData.pUserData = pVEncUserData->pu8Data;
            tJpeCfg.args.tUserData.uUserDataSize = pVEncUserData->u32Len;

            JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
            break;
        }

        default:
            if (eType > E_MHAL_VENC_IDX && eType < E_MHAL_VENC_IDX_MAX)
            {
                break;
            }
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            eError = E_MHAL_ERR_NOT_SUPPORT;
            break;
    }

    return eError;
}

MS_S32 MHAL_JPE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_ErrCode_e eError = 0;
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeCfg tJpeCfg;
    int i;

    if (!pJpeCtx || !pstParam)
    {
        return E_MHAL_ERR_NULL_PTR;
    }

    memset(&tJpeCfg, 0, sizeof(JpeCfg));

    switch (eType)
    {
        case E_MHAL_VENC_PARTIAL_NOTIFY:
            VEN_WRN("not support E_MHAL_VENC_PARTIAL_NOTIFY\n");
            break;

        case E_MHAL_VENC_JPEG_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pVEncRes = (MHAL_VENC_Resoluton_t *)pstParam;
            JpeRawData_t *pJpeRawData = &tJpeCfg.args.tRawDataCfg;

            if (VEN_CHECK_VERSION(pVEncRes, MHAL_VENC_Resoluton_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_RAWDATA;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            pVEncRes->u32Width = pJpeRawData->uWidth;
            pVEncRes->u32Height = pJpeRawData->uHeight;
            switch (pJpeRawData->eRawFormat)
            {
                case JPE_RAW_NV12:
                    pVEncRes->eFmt = E_MHAL_VENC_FMT_NV12;
                    break;
                case JPE_RAW_NV21:
                    pVEncRes->eFmt = E_MHAL_VENC_FMT_NV21;
                    break;
                case JPE_RAW_YUYV:
                    pVEncRes->eFmt = E_MHAL_VENC_FMT_YUYV;
                    break;
                case JPE_RAW_YVYU:
                    pVEncRes->eFmt = E_MHAL_VENC_FMT_YVYU;
                    break;
                default:
                    return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            break;
        }

        case E_MHAL_VENC_JPEG_CROP:
        {
            MHAL_VENC_CropCfg_t *pVEncCropCfg = (MHAL_VENC_CropCfg_t *)pstParam;
            JpeRawData_t *pJpeRawData = &tJpeCfg.args.tRawDataCfg;

            if (VEN_CHECK_VERSION(pVEncCropCfg, MHAL_VENC_CropCfg_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_RAWDATA;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            pVEncCropCfg->stRect.u32X = pJpeRawData->uCropOffsetX;
            pVEncCropCfg->stRect.u32Y = pJpeRawData->uCropOffsetY;
            pVEncCropCfg->stRect.u32W = pJpeRawData->uCropW;
            pVEncCropCfg->stRect.u32H = pJpeRawData->uCropH;
            break;
        }

        case E_MHAL_VENC_JPEG_RC:
        {
            MHAL_VENC_RcInfo_t *pVEncRcInfo = (MHAL_VENC_RcInfo_t *)pstParam;
            JpeRC_t *pRCCfg = &tJpeCfg.args.tRCCfg;

            if (VEN_CHECK_VERSION(pVEncRcInfo, MHAL_VENC_RcInfo_t, 2))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_RC;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            if (pRCCfg->eRCMod == JPE_RCMOD_CQP)
            {
                pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_JPEGFIXQP;
                pVEncRcInfo->stAttrMJPGFixQp.u32Qfactor = pRCCfg->uQFactor;
                for (i = 0; i < 64; i++)
                {
                    pVEncRcInfo->stAttrMJPGFixQp.u8YQt[i] = pRCCfg->uYQTable[i];
                }
                for (i = 0; i < 64; i++)
                {
                    pVEncRcInfo->stAttrMJPGFixQp.u8CbCrQt[i] = pRCCfg->uCQTable[i];
                }
                pVEncRcInfo->stAttrMJPGFixQp.u32SrcFrmRateNum = pRCCfg->uFrmRateNum;
                pVEncRcInfo->stAttrMJPGFixQp.u32SrcFrmRateDen = pRCCfg->uFrmRateDen;
            }
            else if (pRCCfg->eRCMod == JPE_RCMOD_CBR)
            {
                pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_JPEGCBR;
                pVEncRcInfo->stAttrMJPGCbr.u32MaxQfactor = pRCCfg->uMaxQFactor;
                pVEncRcInfo->stAttrMJPGCbr.u32MinQfactor = pRCCfg->uMinQFactor;
                pVEncRcInfo->stAttrMJPGCbr.u32SrcFrmRateNum = pRCCfg->uFrmRateNum;
                pVEncRcInfo->stAttrMJPGCbr.u32SrcFrmRateDen = pRCCfg->uFrmRateDen;
                pVEncRcInfo->stAttrMJPGCbr.u32BitRate = pRCCfg->uBitRate;
                for (i = 0; i < 64; i++)
                {
                    pVEncRcInfo->stAttrMJPGCbr.u8YQt[i] = pRCCfg->uYQTable[i];
                }
                for (i = 0; i < 64; i++)
                {
                    pVEncRcInfo->stAttrMJPGCbr.u8CbCrQt[i] = pRCCfg->uCQTable[i];
                }
            }
            break;
        }

        case E_MHAL_VENC_FRAME_CFG:
        {
            MHAL_VENC_FrameCfg_t *pVEncFrameCfg = (MHAL_VENC_FrameCfg_t *)pstParam;
            JpeFrameCfg_t *pFrameCfg = &tJpeCfg.args.tFrameCfg;

            if (VEN_CHECK_VERSION(pVEncFrameCfg, MHAL_VENC_FrameCfg_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_FRAME;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            pVEncFrameCfg->s8QpOffset = pFrameCfg->iQfOffset;
            pVEncFrameCfg->u32IFrmSizeThr = pFrameCfg->uFrmSizeThr;
            pVEncFrameCfg->u32PFrmSizeThr = 0;
            break;
        }

        case E_MHAL_VENC_JPEG_RESTART_INTERVAL:
        {
            MHAL_VENC_RestartInterval_t *pVEncRestartInterval = (MHAL_VENC_RestartInterval_t *)pstParam;
            uint32 uRestartInterval;

            if (VEN_CHECK_VERSION(pVEncRestartInterval, MHAL_VENC_RestartInterval_t, 2))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_RST;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);
            uRestartInterval = tJpeCfg.args.tRstCfg.uRestartInterval;

            tJpeCfg.type = JPE_CFG_RAWDATA;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);
            pVEncRestartInterval->u32RestartIntervalRowCount = uRestartInterval / ((tJpeCfg.args.tRawDataCfg.uWidth + 7) >> 3);
            break;
        }

        case E_MHAL_VENC_JPEG_HEADER_REMOVE:
        {
            MHAL_VENC_JpeHeaderRemove_t *pVEncJpeHeader = (MHAL_VENC_JpeHeaderRemove_t *)pstParam;

            if (VEN_CHECK_VERSION(pVEncJpeHeader, MHAL_VENC_JpeHeaderRemove_t, 1))
            {
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            tJpeCfg.type = JPE_CFG_HEAD;
            JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

            pVEncJpeHeader->bEnable = tJpeCfg.args.tHeadCfg.bHeaderRemove;
            break;
        }

        default:
            if (eType > E_MHAL_VENC_IDX && eType < E_MHAL_VENC_IDX_MAX)
            {
                break;
            }
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            return E_MHAL_ERR_NOT_SUPPORT;
    }

    return eError;
}

MS_S32 MHAL_JPE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeDev_t *pJpeDev;
    int nRet;
    input_mode_e eTempInBufMode;
    uint8 uTempMiuIdx = 0;
    JpeCfg tJpeCfg;
    JpeBuffer_t *pJpeCfgOutBuf = &tJpeCfg.args.tOutBufCfg.tOutBuf;
    JpeInBufCfg_t *pJpeCfgInBufCfg = &tJpeCfg.args.tInBufCfg;
    JpeRawData_t *pJpeCfgRawData = &tJpeCfg.args.tRawDataCfg;
    JpeInternalBuf *pJpeCfgInternalBuf = &tJpeCfg.args.tInternalBufCfg;
    JpeBuffer_t *pJpeInternalTotalBuf = &pJpeCfgInternalBuf->tTotalBuf;
    MS_BOOL bDynamicImiEnable = FALSE;
    CamOsTimespec_t timer;

    if (!pJpeCtx || !pstInOutBuf)
    {
        VEN_ERR("no ctx handle or no input ptr\n");
        return E_MHAL_ERR_NULL_PTR;
    }
    pJpeDev = pJpeCtx->pJpeDev;

    CamOsGetMonotonicTime(&pJpeDev->encode_start_time);
    JpeDoneStart.total_time[0] += _JpeTimespecDiffNs(&pJpeDev->utilization_calc_end, &pJpeDev->encode_start_time);
    JpeDoneStart.total_time[1] += _JpeTimespecDiffNs(&pJpeDev->utilization_calc_end, &pJpeDev->encode_start_time);

    if (_JpeSpecForceDisable(pJpeCtx))
    {
        return E_MHAL_ERR_NOT_SUPPORT;
    }

    memset(&tJpeCfg, 0, sizeof(JpeCfg));
    tJpeCfg.type = JPE_CFG_RAWDATA;
    JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

    switch (pstInOutBuf->eInputMode)
    {
        case E_MHAL_VENC_INPUT_NORMAL:
            if (!pstInOutBuf->phyInputYUVBuf1)
            {
                VEN_ERR("JPE normal mode Input buffer is not assigned\n");
                return E_MHAL_ERR_BADADDR;
            }
            eTempInBufMode = VENC_INPUT_NORMAL;
            break;

        case E_MHAL_VENC_INPUT_HANDSHAKE:
            if (!pstInOutBuf->pCmdQ)
            {
                VEN_ERR("IMI/EMI mode need with CMDQ!\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (!pstInOutBuf->phyInputYUVBuf1)
            {
                VEN_ERR("JPE RING mode Input buffer is not assigned\n");
                return E_MHAL_ERR_BADADDR;
            }

            if (pJpeCfgRawData->uWidth != pJpeCfgRawData->uCropW || pJpeCfgRawData->uHeight != pJpeCfgRawData->uCropH)
            {
                VEN_ERR("JPE input mod[%d] not support crop\n", E_MHAL_VENC_INPUT_HANDSHAKE);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            eTempInBufMode = VENC_INPUT_HANDSHAKE;
            break;

        case E_MHAL_VENC_INPUT_RING:
            if (!pstInOutBuf->pCmdQ)
            {
                VEN_ERR("IMI/EMI mode need with CMDQ!\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (!pstInOutBuf->phyInputYUVBuf1)
            {
                VEN_ERR("JPE RING mode Input buffer is not assigned\n");
                return E_MHAL_ERR_BADADDR;
            }

            if (pJpeCfgRawData->uWidth != pJpeCfgRawData->uCropW || pJpeCfgRawData->uHeight != pJpeCfgRawData->uCropH)
            {
                VEN_ERR("JPE input mod[%d] not support crop\n", E_MHAL_VENC_INPUT_RING);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            eTempInBufMode = VENC_INPUT_RING;
            break;

        case E_MHAL_VENC_INPUT_IMI:
            if (!pstInOutBuf->pCmdQ)
            {
                VEN_ERR("IMI/EMI mode need with CMDQ!\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (E_MHAL_VCODEC_IMI_MODE_DYNAMIC == pstInOutBuf->stImiInfo.eImiMode)
            {
                bDynamicImiEnable = TRUE;
            }
            else
            {
                VEN_ERR("%s:%d not support eImiMode=%d.\n", __FUNCTION__, 1390, pstInOutBuf->stImiInfo.eImiMode);
                return E_MHAL_ERR_NOT_SUPPORT;
            }

            if (bDynamicImiEnable)
            {
                if (_CheckDynamicSramConfig(pJpeCfgRawData->uWidth, pJpeCfgRawData->eRawFormat, pstInOutBuf->u32InputYUVBuf1Size,
                                            pstInOutBuf->u32InputYUVBuf2Size))
                {
                    VEN_ERR("%s:%d sram size is not enough, width=%d eRawFormat=%d sramsize=%d.\n", __FUNCTION__, 1402, pJpeCfgRawData->uWidth,
                            pJpeCfgRawData->eRawFormat, pstInOutBuf->u32InputYUVBuf1Size + pstInOutBuf->u32InputYUVBuf2Size);
                    return E_MHAL_ERR_NOMEM;
                }
            }

            if (pJpeCfgRawData->uWidth != pJpeCfgRawData->uCropW || pJpeCfgRawData->uHeight != pJpeCfgRawData->uCropH)
            {
                VEN_ERR("JPE input mod[%d] not support crop\n", pstInOutBuf->eInputMode);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            eTempInBufMode = VENC_INPUT_IMI;
            break;

        case E_MHAL_VENC_INPUT_EMI:
            if (!pstInOutBuf->pCmdQ)
            {
                VEN_ERR("IMI/EMI mode need with CMDQ!\n");
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            if (!pstInOutBuf->phyInputYUVBuf1)
            {
                VEN_ERR("JPE EMI mode Input buffer is not assigned\n");
                return E_MHAL_ERR_BADADDR;
            }

            if (pJpeCfgRawData->uWidth != pJpeCfgRawData->uCropW || pJpeCfgRawData->uHeight != pJpeCfgRawData->uCropH)
            {
                VEN_ERR("JPE input mod[%d] not support crop\n", E_MHAL_VENC_INPUT_EMI);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            eTempInBufMode = VENC_INPUT_EMI;
            break;

        default:
            VEN_ERR("invaild inputmod %x\n", pstInOutBuf->eInputMode);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (!(eTempInBufMode & (VENC_INPUT_NORMAL | VENC_INPUT_RING | VENC_INPUT_IMI | VENC_INPUT_EMI)))
    {
        VEN_ERR("input mode %x not support!\n", eTempInBufMode);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (!pstInOutBuf->phyOutputBuf || !pstInOutBuf->u32OutputBufSize)
    {
        VEN_ERR("Output buffer is not assigned\n");
        return E_MHAL_ERR_BADADDR;
    }

    if ((pstInOutBuf->phyOutputBuf & 0xF) || (pstInOutBuf->u32OutputBufSize & 0xF))
    {
        VEN_ERR("Jpe Output Addr:%llx Size:%d Need 16 Align\n", pstInOutBuf->phyOutputBuf, pstInOutBuf->u32OutputBufSize);
        return E_MHAL_ERR_BADADDR;
    }

    memset(&tJpeCfg, 0, sizeof(JpeCfg));
    tJpeCfg.type = JPE_CFG_INTERNALBUF;
    JpeCtxGetCfg(pJpeCtx, &tJpeCfg);
    if (pstInOutBuf->eInputMode == E_MHAL_VENC_INPUT_IMI)
    {
        if (pstInOutBuf->phyOutputBuf)
        {
            uTempMiuIdx = (pstInOutBuf->phyOutputBuf & JPE_MIU1_ADDR_MASK) ? 1 : 0;
        }

        if ((pJpeInternalTotalBuf->uMiuAddr && (pJpeInternalTotalBuf->uMiuAddr & JPE_MIU1_ADDR_MASK) && uTempMiuIdx == 0)
            || (pJpeInternalTotalBuf->uMiuAddr && !(pJpeInternalTotalBuf->uMiuAddr & JPE_MIU1_ADDR_MASK) && uTempMiuIdx == 1))
        {
            VEN_ERR("Jpe internalTotalBuf(0x%x) mismatch miu%d ref\n", pJpeInternalTotalBuf->uMiuAddr, uTempMiuIdx);
            return E_MHAL_ERR_BADADDR;
        }
    }
    else
    {
        if (pstInOutBuf->phyInputYUVBuf1 && !(pstInOutBuf->phyInputYUVBuf1 & JPE_MIU1_ADDR_MASK))
        {
            if ((pstInOutBuf->phyInputYUVBuf2 && (pstInOutBuf->phyInputYUVBuf2 & JPE_MIU1_ADDR_MASK))
                || (pstInOutBuf->phyInputYUVBuf3 && (pstInOutBuf->phyInputYUVBuf3 & JPE_MIU1_ADDR_MASK))
                || (pstInOutBuf->phyOutputBuf && (pstInOutBuf->phyOutputBuf & JPE_MIU1_ADDR_MASK))
                || (pJpeInternalTotalBuf->uMiuAddr && (pJpeInternalTotalBuf->uMiuAddr & JPE_MIU1_ADDR_MASK)))
            {
                VEN_ERR("Jpe Input Luma:%llx Cb:%llx Cr:%llx or Output:%llx mismatch miu0 Ref\n", pstInOutBuf->phyInputYUVBuf1,
                        pstInOutBuf->phyInputYUVBuf2, pstInOutBuf->phyInputYUVBuf3, pstInOutBuf->phyOutputBuf);
                return E_MHAL_ERR_BADADDR;
            }
            uTempMiuIdx = 0;
        }
        else if (pstInOutBuf->phyInputYUVBuf1 && (pstInOutBuf->phyInputYUVBuf1 & JPE_MIU1_ADDR_MASK))
        {
            if ((pstInOutBuf->phyInputYUVBuf2 && !(pstInOutBuf->phyInputYUVBuf2 & JPE_MIU1_ADDR_MASK))
                || (pstInOutBuf->phyInputYUVBuf3 && !(pstInOutBuf->phyInputYUVBuf3 & JPE_MIU1_ADDR_MASK))
                || (pstInOutBuf->phyOutputBuf && !(pstInOutBuf->phyOutputBuf & JPE_MIU1_ADDR_MASK))
                || (pJpeInternalTotalBuf->uMiuAddr && !(pJpeInternalTotalBuf->uMiuAddr & JPE_MIU1_ADDR_MASK)))
            {
                VEN_ERR("Jpe Input Luma:%llx Cb:%llx Cr:%llx or Output:%llx mismatch miu1 Ref\n", pstInOutBuf->phyInputYUVBuf1,
                        pstInOutBuf->phyInputYUVBuf2, pstInOutBuf->phyInputYUVBuf3, pstInOutBuf->phyOutputBuf);
                return E_MHAL_ERR_BADADDR;
            }
            uTempMiuIdx = 1;
        }
        else
        {
            VEN_ERR("Jpe phyInputYUVBuf1(0x%x) is invalid address\n", pstInOutBuf->phyInputYUVBuf1);
            return E_MHAL_ERR_BADADDR;
        }
    }

    memset(&tJpeCfg, 0, sizeof(JpeCfg));

    pJpeCfgInBufCfg->eInBufMode = eTempInBufMode;
    pJpeCfgInBufCfg->uMiuIdx = uTempMiuIdx;
    if (pstInOutBuf->u32InputYUVBuf1Stride & 0xF)
    {
        VEN_ERR("JPE input buf pitch need 16 aligned! YUVBufStride:%d\n", pstInOutBuf->u32InputYUVBuf1Stride);
    }
    pJpeCfgInBufCfg->uPitchWidth = pstInOutBuf->u32InputYUVBuf1Stride;

    pJpeCfgInBufCfg->tInBufY.pVirAddr = NULL;
    pJpeCfgInBufCfg->tInBufY.uMiuAddr = (uint32)pstInOutBuf->phyInputYUVBuf1;
    pJpeCfgInBufCfg->tInBufY.uBufSize = pstInOutBuf->u32InputYUVBuf1Size;

    pJpeCfgInBufCfg->tInBufC.pVirAddr = NULL;
    pJpeCfgInBufCfg->tInBufC.uMiuAddr = (uint32)pstInOutBuf->phyInputYUVBuf2;
    pJpeCfgInBufCfg->tInBufC.uBufSize = pstInOutBuf->u32InputYUVBuf2Size;

    pJpeCfgInBufCfg->uFrameIdx = uClip3(0, 15, pstInOutBuf->u16FrameIdx);
    if ((pstInOutBuf->u16RingBufStartline & 0xF) || (pstInOutBuf->u16RingBufHeight & 0xF))
    {
        VEN_ERR("JPE input buf height need 16 aligned! u16RingBufStartline:%d, u16RingBufHeight: %d. \n", pstInOutBuf->u16RingBufStartline,
                pstInOutBuf->u16RingBufHeight);
    }
    pJpeCfgInBufCfg->uRingBufStartline = pstInOutBuf->u16RingBufStartline;
    pJpeCfgInBufCfg->uRingBufHeight = pstInOutBuf->u16RingBufHeight;
    pJpeCfgInBufCfg->bDynamicImiEnable = bDynamicImiEnable;

    tJpeCfg.type = JPE_CFG_INBUF;
    JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
    memset(&tJpeCfg, 0, sizeof(JpeCfg));

    pJpeCfgOutBuf->pVirAddr = (uchar *)(uint32)pstInOutBuf->virtOutputBuf;
    pJpeCfgOutBuf->uMiuAddr = (uint32)pstInOutBuf->phyOutputBuf;
    pJpeCfgOutBuf->uBufSize = pstInOutBuf->u32OutputBufSize;
    tJpeCfg.type = JPE_CFG_OUTBUF;
    JpeCtxSetCfg(pJpeCtx, &tJpeCfg);

    memset(&tJpeCfg, 0, sizeof(JpeCfg));
    if (pstInOutBuf->pCmdQ)
    {
        tJpeCfg.args.tCmdqCfg.pCmdqHandle = pstInOutBuf->pCmdQ;
        tJpeCfg.args.tCmdqCfg.bCmdqEnable = 1;
    }
    tJpeCfg.type = JPE_CFG_CMDQ;
    JpeCtxSetCfg(pJpeCtx, &tJpeCfg);

    if (pstInOutBuf->pFlushCacheCb)
    {
        memset(&tJpeCfg, 0, sizeof(JpeCfg));
        tJpeCfg.type = JPE_CFG_FLUSH_CACHE;
        tJpeCfg.args.tFlushCfg.pJpeFlushFunc = pstInOutBuf->pFlushCacheCb;
        JpeCtxSetCfg(pJpeCtx, &tJpeCfg);
    }

    nRet = JpeCtxEncFireAndReturn(pJpeCtx);

    if (nRet)
    {
        VEN_ERR("JpeCtxEncFireAndReturn Fail , err %d\n", nRet);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pstInOutBuf->pCmdQ)
    {
        uint32 i, u32RegAddr;
        int nRetry;
        uint16 u16RegValue, u16PollMask;
        uint8 bPollEq;
        MHAL_CMDQ_CmdqInterface_t *stCmdQInf = pstInOutBuf->pCmdQ;
        uint32 nCmdqRet, u32RegCmdLen;
        uint32 u32RegMultiCmdLen, u32RegOneCmdLen;
        uint64 *u64CmdqBuf;

        memset(&tJpeCfg, 0, sizeof(JpeCfg));
        tJpeCfg.type = JPE_CFG_CMDQ;
        JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

        u32RegCmdLen = tJpeCfg.args.tCmdqCfg.uCount;
        u32RegMultiCmdLen = tJpeCfg.args.tCmdqCfg.uMutiCount;
        u32RegOneCmdLen = u32RegCmdLen - u32RegMultiCmdLen;
        u64CmdqBuf = tJpeCfg.args.tCmdqCfg.pCmdq;
        VEN_DBG("u32RegCmdLen %d, u32RegMultiCmdLen %d\n", u32RegCmdLen, u32RegMultiCmdLen);

        nRetry = 100;
        do
        {
            nCmdqRet = stCmdQInf->MHAL_CMDQ_CheckBufAvailable(stCmdQInf, u32RegCmdLen);
            if (nCmdqRet)
                break;
        } while (nRetry--);

        if (nRetry < 0)
        {
            VEN_ERR("MHAL_CMDQ_CheckBufAvailable fail\n");
            return E_MHAL_ERR_NOBUF;
        }

        for (i = 0; i < u32RegOneCmdLen; i++)
        {
            u32RegAddr = (uint32)(u64CmdqBuf[i] & 0xFFFFFFFF);
            u16RegValue = (uint16)((u64CmdqBuf[i] >> 32) & 0xFFFF);
            u16PollMask = (uint16)((u64CmdqBuf[i] >> 48) & 0xFFFF);
            VEN_DBG("WriteReg(no.%d)    0x%08X  0x%04X  0x%04X\n", i, u32RegAddr, u16RegValue, u16PollMask);

            if (!u16PollMask)
            {
                stCmdQInf->MHAL_CMDQ_WriteRegCmdq(stCmdQInf, (u32RegAddr & 0xFFFFFF) >> 1, u16RegValue);
            }
            else
            {
                bPollEq = TRUE;
                stCmdQInf->MHAL_CMDQ_CmdqPollRegBits(stCmdQInf, (u32RegAddr & 0xFFFFFF) >> 1, u16RegValue, u16PollMask, bPollEq);
            }
        }

        stCmdQInf->MHAL_CMDQ_WriteRegCmdqMulti(stCmdQInf, (MHAL_CMDQ_MultiCmdBuf_t *)&u64CmdqBuf[u32RegOneCmdLen], u32RegMultiCmdLen);
    }

    CamOsGetMonotonicTime(&timer);
    pJpeCtx->tRCStates[0].total_fire_time += _JpeTimespecDiffNs(&pJpeDev->encode_start_time, &timer);
    pJpeCtx->tRCStates[1].total_fire_time += _JpeTimespecDiffNs(&pJpeDev->encode_start_time, &timer);

    return nRet;
}

MS_S32 MHAL_JPE_BarrierOneFrame(MHAL_VENC_INST_HANDLE hInst)
{
    MHAL_ErrCode_e eError = 0;
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeCfg tJpeGetCfg;
    int i;

    memset(&tJpeGetCfg, 0, sizeof(JpeCfg));
    tJpeGetCfg.type = JPE_CFG_CMDQ;
    JpeCtxGetCfg(pJpeCtx, &tJpeGetCfg);

    if (tJpeGetCfg.args.tCmdqCfg.pCmdqHandle)
    {
        MHAL_CMDQ_CmdqInterface_t *stCmdQInf = tJpeGetCfg.args.tCmdqCfg.pCmdqHandle;

        i = 100;
        do
        {
            if (stCmdQInf->MHAL_CMDQ_CheckBufAvailable(stCmdQInf, 15))
                break;
        } while (i--);

        if (i <= 0)
        {
            VEN_ERR("MHAL_CMDQ_CheckBufAvailable fail\n");
            return E_MHAL_ERR_NOBUF;
        }

        stCmdQInf->MHAL_CMDQ_CmdqAddWaitEventCmd(stCmdQInf, E_MHAL_CMDQEVE_JPE_TRIG);
        stCmdQInf->MHAL_CMDQ_WriteRegCmdqMask(stCmdQInf, 0x1620FE, 0x0, 0x100);

        stCmdQInf->MHAL_CMDQ_WriteRegCmdq(stCmdQInf, 0x162040, 0x1);

        stCmdQInf->MHAL_CMDQ_WriteRegCmdqMask(stCmdQInf, 0x162000, 0xF0, 0xF0);

        stCmdQInf->MHAL_CMDQ_WriteRegCmdq(stCmdQInf, 0x16204C, 0x0);

        stCmdQInf->MHAL_CMDQ_WriteRegCmdq(stCmdQInf, 0x162046, 0x7FF);
    }

    return eError;
}

MS_S32 MHAL_JPE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet)
{
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeDev_t *pJpeDev;
    JpeBitstreamInfo_t tStreamInfo;
    MS_S32 nRet;
    CamOsTimespec_t timer;
    CamOsTimespec_t timer_start;
    u64 timer_ns_diff;
    performance_stati *pDoneStart = &JpeDoneStart;

    if (!pJpeCtx)
        return E_MHAL_ERR_NULL_PTR;
    pJpeDev = pJpeCtx->pJpeDev;

    CamOsGetMonotonicTime(&timer_start);
    if (pJpeCtx && pstEncRet)
    {
        nRet = JpeCtxEncPostProc(pJpeCtx, &tStreamInfo);
        memset(&pstEncRet->stFrameInfo, 0, sizeof(pstEncRet->stFrameInfo));

        if (nRet == 0)
        {
            pstEncRet->u32OutputBufUsed = tStreamInfo.uOutputSize;
            pstEncRet->stFrameInfo.u32HeaderSize = tStreamInfo.uHeaderLen;
        }
        else if (nRet == CODEC_STATE_DROP_FRAME)
        {
            pstEncRet->u32OutputBufUsed = 0;
            pstEncRet->eStatus = E_MHAL_VENC_Result_INPUT_RING_OVERFLOW;
            nRet = 0;
        }
        else
        {
            pstEncRet->u32OutputBufUsed = 0;
            VEN_WRN("JpeCtxEncPostProc Fail , %d\n", nRet);
            nRet = E_MHAL_ERR_ILLEGAL_PARAM;
        }

        CamOsGetMonotonicTime(&timer);
        pJpeCtx->tRCStates[0].total_byte += tStreamInfo.uOutputSize;
        pJpeCtx->tRCStates[0].total_frame++;
        pJpeCtx->tRCStates[1].total_byte += tStreamInfo.uOutputSize;
        pJpeCtx->tRCStates[1].total_frame++;
        pJpeCtx->tRCStates[2].total_byte += tStreamInfo.uOutputSize;
        pJpeCtx->tRCStates[2].total_frame++;
        pJpeCtx->tRCStates[3].total_byte += tStreamInfo.uOutputSize;
        pJpeCtx->tRCStates[3].total_frame++;
        pJpeCtx->tRCStates[4].total_byte += tStreamInfo.uOutputSize;
        pJpeCtx->tRCStates[4].total_frame++;
        pJpeCtx->tRCStates[0].total_time += _JpeTimespecDiffNs(&pJpeDev->encode_start_time, &timer);
        pJpeCtx->tRCStates[1].total_time += _JpeTimespecDiffNs(&pJpeDev->encode_start_time, &timer);
        pJpeCtx->tRCStates[0].total_isr_time += pJpeDev->encode_total_ns;
        pJpeCtx->tRCStates[1].total_isr_time += pJpeDev->encode_total_ns;

        pJpeCtx->tRCStates[0].total_isr_done_time += _JpeTimespecDiffNs(&pJpeDev->isr_end_time, &timer);
        pJpeCtx->tRCStates[1].total_isr_done_time += _JpeTimespecDiffNs(&pJpeDev->isr_end_time, &timer);

        pJpeCtx->tRCStates[0].total_done_time += _JpeTimespecDiffNs(&timer_start, &timer);
        pJpeCtx->tRCStates[1].total_done_time += _JpeTimespecDiffNs(&timer_start, &timer);

        pDoneStart->total_frame[0]++;
        pDoneStart->total_frame[1]++;

        pJpeDev->encode_total_ns = 0;

        CamOsGetMonotonicTime(&timer);
        if (_JpeTimespecDiffNs(&pDoneStart->start[0], &timer) > 1000000000 && pDoneStart->total_frame[0])
        {
            pDoneStart->start[0] = timer;
            pDoneStart->av_time[0] = CamOsMathDivU64(pDoneStart->total_time[0], pDoneStart->total_frame[0] * 10000, &g_uiremainder);
            pDoneStart->total_time[0] = 0;
            pDoneStart->total_frame[0] = 0;
        }

        if (_JpeTimespecDiffNs(&pDoneStart->start[1], &timer) > 3000000000ULL && pDoneStart->total_frame[1])
        {
            pDoneStart->start[1] = timer;
            pDoneStart->av_time[1] = CamOsMathDivU64(pDoneStart->total_time[1], pDoneStart->total_frame[1] * 10000, &g_uiremainder);
            pDoneStart->total_time[1] = 0;
            pDoneStart->total_frame[1] = 0;
        }

        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&pJpeCtx->tRCStates[0].rc_calc_start, &timer);
        if (timer_ns_diff > 1000000000 && pJpeCtx->tRCStates[0].total_frame)
        {
            u64 temp = pJpeCtx->tRCStates[0].total_byte * 8 * 1000000000;
            pJpeCtx->tRCStates[0].rc_calc_start = timer;
            pJpeCtx->tRCStates[0].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            pJpeCtx->tRCStates[0].total_byte = 0;
            temp = pJpeCtx->tRCStates[0].total_frame * 100 * 1000000000;
            pJpeCtx->tRCStates[0].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[0].total_time, pJpeCtx->tRCStates[0].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_fire_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[0].total_fire_time, pJpeCtx->tRCStates[0].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_isr_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[0].total_isr_time, pJpeCtx->tRCStates[0].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_done_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[0].total_done_time, pJpeCtx->tRCStates[0].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_isr_done_time_ms
                = CamOsMathDivU64(pJpeCtx->tRCStates[0].total_isr_done_time, pJpeCtx->tRCStates[0].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[0].av_done_start_time_ms = pDoneStart->av_time[0];
            pJpeCtx->tRCStates[0].total_frame = 0;
            pJpeCtx->tRCStates[0].total_time = 0;
            pJpeCtx->tRCStates[0].total_fire_time = 0;
            pJpeCtx->tRCStates[0].total_isr_time = 0;
            pJpeCtx->tRCStates[0].total_done_time = 0;
            pJpeCtx->tRCStates[0].total_isr_done_time = 0;
        }

        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&pJpeCtx->tRCStates[1].rc_calc_start, &timer);
        if (timer_ns_diff > 3000000000ULL && pJpeCtx->tRCStates[1].total_frame)
        {
            u64 temp = pJpeCtx->tRCStates[1].total_byte * 8 * 1000000000;
            pJpeCtx->tRCStates[1].rc_calc_start = timer;
            pJpeCtx->tRCStates[1].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            pJpeCtx->tRCStates[1].total_byte = 0;
            temp = pJpeCtx->tRCStates[1].total_frame * 100 * 1000000000;
            pJpeCtx->tRCStates[1].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[1].total_time, pJpeCtx->tRCStates[1].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_fire_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[1].total_fire_time, pJpeCtx->tRCStates[1].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_isr_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[1].total_isr_time, pJpeCtx->tRCStates[1].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_done_time_ms = CamOsMathDivU64(pJpeCtx->tRCStates[1].total_done_time, pJpeCtx->tRCStates[1].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_isr_done_time_ms
                = CamOsMathDivU64(pJpeCtx->tRCStates[1].total_isr_done_time, pJpeCtx->tRCStates[1].total_frame * 10000, &g_uiremainder);
            pJpeCtx->tRCStates[1].av_done_start_time_ms = pDoneStart->av_time[1];
            pJpeCtx->tRCStates[1].total_frame = 0;
            pJpeCtx->tRCStates[1].total_time = 0;
            pJpeCtx->tRCStates[1].total_fire_time = 0;
            pJpeCtx->tRCStates[1].total_isr_time = 0;
            pJpeCtx->tRCStates[1].total_done_time = 0;
            pJpeCtx->tRCStates[1].total_isr_done_time = 0;
        }

        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&pJpeCtx->tRCStates[2].rc_calc_start, &timer);
        if (timer_ns_diff > 5000000000ULL)
        {
            u64 temp = pJpeCtx->tRCStates[2].total_byte * 8 * 1000000000;
            pJpeCtx->tRCStates[2].rc_calc_start = timer;
            pJpeCtx->tRCStates[2].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            pJpeCtx->tRCStates[2].total_byte = 0;
            temp = pJpeCtx->tRCStates[2].total_frame * 100 * 1000000000;
            pJpeCtx->tRCStates[2].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            pJpeCtx->tRCStates[2].total_frame = 0;
        }

        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&pJpeCtx->tRCStates[3].rc_calc_start, &timer);
        if (timer_ns_diff > 10000000000ULL)
        {
            u64 temp = pJpeCtx->tRCStates[3].total_byte * 8 * 1000000000;
            pJpeCtx->tRCStates[3].rc_calc_start = timer;
            pJpeCtx->tRCStates[3].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            pJpeCtx->tRCStates[3].total_byte = 0;
            temp = pJpeCtx->tRCStates[3].total_frame * 100 * 1000000000;
            pJpeCtx->tRCStates[3].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            pJpeCtx->tRCStates[3].total_frame = 0;
        }

        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&pJpeCtx->tRCStates[4].rc_calc_start, &timer);
        if (timer_ns_diff > 60000000000ULL)
        {
            u64 temp = pJpeCtx->tRCStates[4].total_byte * 8 * 1000000000;
            pJpeCtx->tRCStates[4].rc_calc_start = timer;
            pJpeCtx->tRCStates[4].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            pJpeCtx->tRCStates[4].total_byte = 0;
            temp = pJpeCtx->tRCStates[4].total_frame * 100 * 1000000000;
            pJpeCtx->tRCStates[4].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            pJpeCtx->tRCStates[4].total_frame = 0;
        }
    }
    else
    {
        nRet = E_MHAL_ERR_NULL_PTR;
    }

    CamOsGetMonotonicTime(&pJpeDev->utilization_calc_end);

    return nRet;
}

MS_S32 MHAL_JPE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam)
{
    int idx;
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeCfg tJpeCfg;

    memset(&tJpeCfg, 0, sizeof(JpeCfg));
    if (pstParam)
    {
        pstParam->u32IntrAlBufSize = 0;

        tJpeCfg.type = JPE_CFG_QUERY_INTERNALBUF;
        JpeCtxGetCfg(pJpeCtx, &tJpeCfg);

        pstParam->u32IntrAlBufSize = JPE_ALIGN_UP(pstParam->u32IntrAlBufSize + tJpeCfg.args.tInternalBufCfg.tTotalBuf.uBufSize, 4096);

        pstParam->u32IntrRefBufSize = 0;
        pstParam->stMfcodec.u32Size = 0;
        pstParam->u32RefBufNum = 0;
        for (idx = 0; idx < 6; idx++)
            pstParam->stRefBuf[idx].u32Size = 0;
    }

    return 0;
}

MS_S32 MHAL_JPE_IsrProc(MHAL_VENC_DEV_HANDLE hDev)
{
    VEN_ERR("not support MHAL_JPE_IsrProc\n");

    return 0;
}

MS_S32 MHAL_JPE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam)
{
    MHAL_ErrCode_e eError;
    JpeDev_t *pJpeDev = (JpeDev_t *)hDev;
    codec_status_e irqSts;
    u32 phyInAddr = 0;
    u32 phyOutAddr = 0;
    u32 EncodeBufSize = 0;
    u32 u32CtxId = 0xFFFFFFFF;

    if (CAM_OS_OK != CamOsInInterrupt())
    {
        VEN_ERR("MHAL_JPE_GetEngStatus can't run in thread context \n");
        return E_MHAL_ERR_NOT_PERM;
    }

    pstParam->phInst = NULL;
    pstParam->phyCurrInBuf = 0;
    pstParam->phyCurrOutBuf = 0;
    pstParam->u32CurrOutBufSize = 0;

    if (pJpeDev)
    {
        eError = JpeDevGetEngStatus(pJpeDev, &irqSts, &phyInAddr, &phyOutAddr, &EncodeBufSize, &u32CtxId);
        pJpeDev->tIsrCnt.uIsrCnt++;
        switch (irqSts)
        {
            case CODEC_STATE_BUSY:
                pstParam->eEncSts = E_MHAL_VENC_BUF_RDY;
                break;

            case CODEC_STATE_DONE:
                pstParam->eEncSts = E_MHAL_VENC_FRM_DONE;
                CamOsGetMonotonicTime(&pJpeDev->isr_end_time);
                pJpeDev->encode_total_ns = _JpeTimespecDiffNs(&pJpeDev->encode_start_time, &pJpeDev->isr_end_time);
                pJpeDev->tIsrCnt.uIsrDoneCnt++;
                if (u32CtxId < 16)
                {
                    pstParam->phInst = pJpeDev->pJpeCtx[u32CtxId];
                }
                break;

            case CODEC_STATE_OUTBUF_FULL:
                pstParam->eEncSts = E_MHAL_VENC_BUF_RDY_UNDER_RUN;
                pstParam->phyCurrInBuf = phyInAddr;
                pstParam->phyCurrOutBuf = phyOutAddr;
                pstParam->u32CurrOutBufSize = EncodeBufSize;
                pJpeDev->tIsrCnt.uIsrBufFullCnt++;
                if (u32CtxId < 16)
                {
                    pstParam->phInst = pJpeDev->pJpeCtx[u32CtxId];
                }
                break;

            case CODEC_STATE_RING_FULL:
                pstParam->eEncSts = E_MHAL_VENC_RING_FULL;
                pJpeDev->tIsrCnt.uIsrRingFullCnt++;
                break;

            case CODEC_STATE_SLICE_DONE:
                pstParam->eEncSts = E_MHAL_VENC_SLICE_DONE;
                pstParam->phyCurrInBuf = phyInAddr;
                pstParam->phyCurrOutBuf = phyOutAddr;
                pstParam->u32CurrOutBufSize = EncodeBufSize;
                if (u32CtxId < 16)
                {
                    pstParam->phInst = pJpeDev->pJpeCtx[u32CtxId];
                }
                break;

            default:
                pstParam->eEncSts = E_MHAL_VENC_OTHERS;
                break;
        }
    }
    else
    {
        eError = E_MHAL_ERR_NULL_PTR;
    }

    return eError;
}

MS_S32 MHAL_JPE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    JpeDev_t *pJpeDev = (JpeDev_t *)hDev;
    int err;

    if (pJpeDev)
    {
        if ((pstAddOutBuf->phyOutBuff & 0xF) || (pstAddOutBuf->u32OutBuffSize & 0xF))
        {
            VEN_ERR("Jpe AddOutBuff addr:0x%llx and size:0x%x need 16 align!\n", pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize);
            return E_MHAL_ERR_BADADDR;
        }

        err = JpeDevAddOutBuff(pJpeDev, (u32)pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize);
        if (!err)
        {
            return 0;
        }
    }

    return E_MHAL_ERR_NULL_PTR;
}

MS_S32 MHAL_JPE_EncodeCancel(MHAL_VENC_INST_HANDLE hInst)
{
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    JpeDev_t *pJpeDev;
    int err;

    if (!pJpeCtx)
        return E_MHAL_ERR_NULL_PTR;
    pJpeDev = pJpeCtx->pJpeDev;

    pJpeCtx->tInfoCnt.uCancelIn++;
    if (pJpeDev)
    {
        err = JpeDevEncodeCancel(pJpeDev);
        pJpeCtx->tInfoCnt.uCancelOut++;
        if (err)
        {
            return E_MHAL_ERR_UNEXIST;
        }
        return 0;
    }

    return E_MHAL_ERR_NULL_PTR;
}

MS_S32 MHAL_JPE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus)
{
    JpeCtx_t *pJpeCtx = (JpeCtx_t *)hInst;
    codec_status_e status;

    if (!pJpeCtx || !penStatus)
        return E_MHAL_ERR_NULL_PTR;

    status = JpeCtxCheckInstanceStatus(pJpeCtx);
    switch (status)
    {
        default:
        case CODEC_STATE_IDLE:
            *penStatus = E_MHAL_VENC_TASK_IDLE;
            break;
        case CODEC_STATE_BUSY:
            *penStatus = E_MHAL_VENC_TASK_BUSY;
            break;
        case CODEC_STATE_DONE:
            *penStatus = E_MHAL_VENC_TASK_DONE;
            break;
        case CODEC_STATE_HW_TIMEOUT:
            *penStatus = E_MHAL_VENC_TASK_HW_TIMEOUT;
            break;
        case CODEC_STATE_DROP_FRAME:
            *penStatus = E_MHAL_VENC_TASK_DROP;
            break;
    }

    return 0;
}
