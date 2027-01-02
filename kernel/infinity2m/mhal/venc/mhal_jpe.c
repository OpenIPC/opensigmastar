#include <linux/module.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "drv_jpe_ctx.h"
#include "drv_jpe_dev.h"
#include "drv_jpe_proc.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_ios.h"
#include "hal_math.h"
#include "mhal_jpe.h"
#include "mhal_venc.h"
#include "mhve_def.h"

#define VEN_CHECK_VERSION(ptr, type, ver)                                                      \
    ({                                                                                         \
        MS_U32 _rval = 0;                                                                      \
        if ((ptr)->stVerCtl.u32Size != sizeof(type) || (ptr)->stVerCtl.u32Version != (ver))    \
        {                                                                                      \
            VEN_ERR("The parameter size:(%u vs %u) version:(%u vs %u) does not match\n",       \
                    (ptr)->stVerCtl.u32Size, sizeof(type), (ptr)->stVerCtl.u32Version, (ver)); \
            _rval = 1;                                                                         \
        }                                                                                      \
        _rval;                                                                                 \
    })

#define JPE_MIU1_ADDR_MASK 0x80000000
#define JPE_MIN_WIDTH      16
#define JPE_MIN_HEIGHT     16
#define JPE_MAX_WIDTH      2688
#define JPE_MAX_PIXEL      (2688 * 2688)
#define JPE_DEFAULT_QF     70
#define JPE_MAX_QF         90
#define JPE_MIN_QF         20

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE;

struct _performance_stati
{
    u64 total_time[2];
    u32 total_frame[2];
    u32 av_time[2];
    CamOsTimespec_t start[2];
};

typedef struct _performance_stati performance_stati;

static performance_stati JpeDoneStart;

static JpeDev_t *g_jpe_dev;

extern u16 std_luminance_quant_tbl[64];
extern u16 std_chrominance_quant_tbl[64];

u64 _JpeTimespecDiffNs(CamOsTimespec_t *start, CamOsTimespec_t *stop)
{
    return (u64)(stop->nSec - start->nSec) * 1000000000 + ((u64)stop->nNanoSec - start->nNanoSec);
}

MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev)
{
    MHAL_ErrCode_e eError = MHAL_SUCCESS;
    JpeDev_t *mdev;

    *phDev = NULL;

    if (g_jpe_dev)
    {
        *phDev = g_jpe_dev;
        g_jpe_dev->i_users++;
        return eError;
    }

    mdev = MEM_ALLC(sizeof(JpeDev_t));
    if (mdev)
    {
        memset(mdev, 0, sizeof(JpeDev_t));
        CamOsMutexInit(&mdev->m_mutex);
        CamOsTsemInit(&mdev->tGetBitsSem, 1);
        mdev->p_asicip = JpeIosAcquire("jpe");
        if (mdev->p_asicip)
        {
            jpe_dev_init(mdev);
            JpeProcInit(mdev);
            CamOsGetMonotonicTime(&JpeDoneStart.start[0]);
            CamOsGetMonotonicTime(&JpeDoneStart.start[1]);
            CamOsAtomicSet(&mdev->tPendingFrmCnt, 0);
            *phDev = g_jpe_dev = mdev;
            mdev->i_users++;
            return eError;
        }
        MEM_FREE(mdev);
    }

    return E_MHAL_ERR_ILLEGAL_PARAM;
}

MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev)
{
    MHAL_ErrCode_e eError = MHAL_SUCCESS;
    JpeDev_t *mdev = hDev;
    JpeIosCB_t *mios;

    if (mdev)
    {
        JpeDevQuiet(mdev);
        if (--mdev->i_users == 0)
        {
            CamOsMutexDestroy(&mdev->m_mutex);
            CamOsTsemDeinit(&mdev->tGetBitsSem);
            JpeProcDeInit(mdev);
            jpe_dev_deinit();
            mios = mdev->p_asicip;
            if (mios)
            {
                mios->release(mios);
                mdev->p_asicip = NULL;
            }
            MEM_FREE(mdev);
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
    VEN_ERR("MHAL_JPE_SetDevConfig not support!\n");
    return E_MHAL_ERR_NOT_SUPPORT;
}

MS_S32 MHAL_JPE_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    JpeDev_t *mdev = hDev;
    MHAL_ErrCode_e eError = MHAL_SUCCESS;
    MHAL_VENC_ParamInt_t *pVEncInt;
    MHAL_VENC_ResolutionAlign_t *pVEncResolutionAlign;
    MHAL_VENC_ResolutionSpec_t *pVEncResolutionSpec;
    MHAL_VENC_EXTRA_CAPABILITY_t *pVEncExtraCapability;

    if (!mdev)
        return E_MHAL_ERR_NULL_PTR;

    switch (eType)
    {
        case E_MHAL_VENC_HW_IRQ_NUM:
            pVEncInt = pstParam;
            if (!pVEncInt)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pVEncInt, MHAL_VENC_ParamInt_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pVEncInt->u32Val = mdev->irq;
            break;

        case E_MHAL_VENC_HW_CMDQ_BUF_LEN:
            pVEncInt = pstParam;
            if (!pVEncInt)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pVEncInt, MHAL_VENC_ParamInt_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pVEncInt->u32Val = 0x4000;
            break;

        case E_MHAL_VENC_HW_RESOLUTION_ALIGN:
            pVEncResolutionAlign = pstParam;
            if (!pVEncResolutionAlign)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pVEncResolutionAlign, MHAL_VENC_ResolutionAlign_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pVEncResolutionAlign->u32AlignW = 8;
            pVEncResolutionAlign->u32AlignH = 2;
            pVEncResolutionAlign->u32AlignCropX = 256;
            pVEncResolutionAlign->u32AlignCropY = 16;
            pVEncResolutionAlign->u32AlignCropW = 8;
            pVEncResolutionAlign->u32AlignCropH = 2;
            pVEncResolutionAlign->u32AlignBufW = 16;
            pVEncResolutionAlign->u32AlignBufH = 16;
            break;

        case E_MHAL_VENC_HW_RESOLUTION_SPEC:
            pVEncResolutionSpec = pstParam;
            if (!pVEncResolutionSpec)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pVEncResolutionSpec, MHAL_VENC_ResolutionSpec_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pVEncResolutionSpec->u32MinWidth = JPE_MIN_WIDTH;
            pVEncResolutionSpec->u32MinHeight = JPE_MIN_HEIGHT;
            pVEncResolutionSpec->u32MaxWidth = JPE_MAX_WIDTH;
            pVEncResolutionSpec->u32MaxPixel = JPE_MAX_PIXEL;
            break;

        case E_MHAL_VENC_EXTRA_CAPABILITY:
            pVEncExtraCapability = pstParam;
            if (!pVEncExtraCapability)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pVEncExtraCapability, MHAL_VENC_EXTRA_CAPABILITY_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            memset(pVEncExtraCapability, 0, sizeof(MHAL_VENC_EXTRA_CAPABILITY_t));
            pVEncExtraCapability->bNeedPadding = 1;
            break;

        default:
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return eError;
}

MS_S32 MHAL_JPE_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst)
{
    JpeDev_t *mdev = hDev;
    JpeCtx_t *mctx = NULL;
    int nRet;
    MHAL_ErrCode_e eError = MHAL_SUCCESS;

    if (!mdev)
        return E_MHAL_ERR_NULL_PTR;

    mctx = JpeCtxAcquire(mdev);
    if (!mctx)
    {
        VEN_ERR("%s:%d JpeCtxAcquire Fail\n", __FUNCTION__, 361);
        goto ERROR;
    }

    nRet = JpeDevRegister(mdev, mctx);
    if (nRet < 0)
    {
        VEN_ERR("%s:%d JpeDevRegister Fail, ret=%d\n", __FUNCTION__, 367, nRet);
        goto ERROR;
    }

    mctx->tJpeCfg.nRestartInterval = 0;
    mctx->tJpeCfg.bHeaderRemove = 0;
    mctx->tJpeCfg.bHeaderEncodeFlag = 1;
    mctx->tJpeCfg.tRCCfg.eRCMod = JPE_RCMOD_CQP;
    mctx->tJpeCfg.tRCCfg.nQFactor = JPE_DEFAULT_QF;
    mctx->tJpeCfg.tRCCfg.nMaxQFactor = JPE_MAX_QF;
    mctx->tJpeCfg.tRCCfg.nMinQFactor = JPE_MIN_QF;
    mctx->tJpeCfg.tRCCfg.nBitRate = 20000000;
    mctx->tJpeCfg.tRCCfg.nFrmRateNum = 25;
    mctx->tJpeCfg.tRCCfg.nFrmRateDen = 1;
    memcpy(mctx->tJpeCfg.tRCCfg.YQTable, std_luminance_quant_tbl, sizeof(mctx->tJpeCfg.tRCCfg.YQTable));
    memcpy(mctx->tJpeCfg.tRCCfg.CQTable, std_chrominance_quant_tbl, sizeof(mctx->tJpeCfg.tRCCfg.CQTable));

    mdev->nRefCount++;
    *phInst = mctx;

    return eError;

ERROR:
    if (mctx)
        mctx->release(mctx);
    VEN_ERR("%s:%d\n", __FUNCTION__, 394);
    return E_MHAL_ERR_BUSY;
}

MS_S32 MHAL_JPE_DestroyInstance(MHAL_VENC_INST_HANDLE hInst)
{
    MHAL_ErrCode_e eError = MHAL_SUCCESS;
    JpeCtx_t *mctx = hInst;
    JpeDev_t *mdev;

    if (mctx)
    {
        mdev = mctx->p_device;
        JpeDevUnregister(mdev, mctx);
        mctx->release(mctx);
        mdev->nRefCount--;
    }
    else
    {
        eError = E_MHAL_ERR_NULL_PTR;
    }

    return eError;
}

MS_S32 MHAL_JPE_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_ErrCode_e eError = MHAL_SUCCESS;
    JpeCtx_t *mctx = hInst;
    int i;

    if (!mctx)
    {
        eError = E_MHAL_ERR_NULL_PTR;
        VEN_ERR("In %s parameter mctx is null! err = %x\n", __func__, eError);
        return eError;
    }

    switch (eType)
    {
        case E_MHAL_VENC_IDX_STREAM_ON:
            JpeCtxStreamOn(mctx, 1);
            break;

        case E_MHAL_VENC_IDX_STREAM_OFF:
            JpeCtxStreamOn(mctx, 0);
            break;

        case E_MHAL_VENC_PARTIAL_NOTIFY:
        {
            MHAL_VENC_PartialNotify_t *pVEncPartialNotify = pstParam;

            if (VEN_CHECK_VERSION(pVEncPartialNotify, MHAL_VENC_PartialNotify_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncPartialNotify->u32NotifySize & 0xF)
            {
                VEN_ERR("Notify size(%d) need 16x\n", pVEncPartialNotify->u32NotifySize);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }
            mctx->tJpeCfg.tOutBuf.nPartialNotifySize = pVEncPartialNotify->u32NotifySize;
            mctx->tJpeCfg.tOutBuf.notifyFunc = pVEncPartialNotify->notifyFunc;
            break;
        }

        case E_MHAL_VENC_JPEG_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pVEncRes = pstParam;
            MS_U32 u32MaxWidth = JPE_MAX_WIDTH, u32MaxPixel = JPE_MAX_PIXEL;

            if (VEN_CHECK_VERSION(pVEncRes, MHAL_VENC_Resoluton_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if ((pVEncRes->u32Width & 0x7) || (pVEncRes->u32Height & 0x1))
            {
                VEN_ERR("width(%d) need %dx and height(%d) need %dx\n", pVEncRes->u32Width, 8, pVEncRes->u32Height, 2);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }
            if (pVEncRes->u32Width != mctx->tJpeCfg.nWidth || pVEncRes->u32Height != mctx->tJpeCfg.nHeight
                || (mctx->tJpeCfg.nCropW == 0 && mctx->tJpeCfg.nCropH == 0
                    && mctx->tJpeCfg.nCropOffsetX == 0 && mctx->tJpeCfg.nCropOffsetY == 0))
            {
                mctx->tJpeCfg.nCropW = pVEncRes->u32Width;
                mctx->tJpeCfg.nCropH = pVEncRes->u32Height;
                mctx->tJpeCfg.nCropOffsetX = 0;
                mctx->tJpeCfg.nCropOffsetY = 0;
            }
            mctx->tJpeCfg.nWidth = pVEncRes->u32Width;
            mctx->tJpeCfg.nHeight = pVEncRes->u32Height;
            if (mctx->tJpeCfg.nCropW < JPE_MIN_WIDTH || mctx->tJpeCfg.nCropW > u32MaxWidth || mctx->tJpeCfg.nCropH < JPE_MIN_HEIGHT
                || mctx->tJpeCfg.nCropW * mctx->tJpeCfg.nCropH > u32MaxPixel)
            {
                VEN_ERR("Res(%dx%d) not support min(%d, %d)max width:%d max_pixel:%d\n", mctx->tJpeCfg.nCropW, mctx->tJpeCfg.nCropH,
                        JPE_MIN_WIDTH, JPE_MIN_HEIGHT, u32MaxWidth, u32MaxPixel);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }

            switch (pVEncRes->eFmt)
            {
                case E_MHAL_VENC_FMT_NV12:
                    mctx->tJpeCfg.eRawFormat = JPE_RAW_NV12;
                    break;
                case E_MHAL_VENC_FMT_NV21:
                    mctx->tJpeCfg.eRawFormat = JPE_RAW_NV21;
                    break;
                case E_MHAL_VENC_FMT_YUYV:
                    mctx->tJpeCfg.eRawFormat = JPE_RAW_YUYV;
                    break;
                case E_MHAL_VENC_FMT_YVYU:
                    mctx->tJpeCfg.eRawFormat = JPE_RAW_YVYU;
                    break;
                default:
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
            }
            mctx->tJpeCfg.bHeaderEncodeFlag = 1;
            break;
        }

        case E_MHAL_VENC_JPEG_CROP:
        {
            MHAL_VENC_CropCfg_t *pVEncCrop = pstParam;
            MS_U32 u32MaxWidth = JPE_MAX_WIDTH, u32MaxPixel = JPE_MAX_PIXEL;

            if (VEN_CHECK_VERSION(pVEncCrop, MHAL_VENC_CropCfg_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncCrop->stRect.u32W == 0 || pVEncCrop->stRect.u32H == 0
                || pVEncCrop->stRect.u32X + pVEncCrop->stRect.u32W > mctx->tJpeCfg.nWidth
                || pVEncCrop->stRect.u32Y + pVEncCrop->stRect.u32H > mctx->tJpeCfg.nHeight
                || (pVEncCrop->stRect.u32W & 0x7) || (pVEncCrop->stRect.u32H & 0x1)
                || (pVEncCrop->stRect.u32X & 0xFF) || (pVEncCrop->stRect.u32Y & 0xF))
            {
                VEN_ERR("Crop(w:%d,h:%d,x:%d,y:%d) not support, need w:%dx,h:%dx,x:%dx,y:%dx \n", pVEncCrop->stRect.u32W,
                        pVEncCrop->stRect.u32H, pVEncCrop->stRect.u32X, pVEncCrop->stRect.u32Y, 8, 2, 256, 16);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncCrop->stRect.u32W < JPE_MIN_WIDTH || pVEncCrop->stRect.u32W > u32MaxWidth || pVEncCrop->stRect.u32H < JPE_MIN_HEIGHT
                || pVEncCrop->stRect.u32W * pVEncCrop->stRect.u32H > u32MaxPixel)
            {
                VEN_ERR("Crop(%dx%d) not support min(%d, %d)max width:%d max_pixel:%d\n", mctx->tJpeCfg.nCropW, mctx->tJpeCfg.nCropH,
                        JPE_MIN_WIDTH, JPE_MIN_HEIGHT, u32MaxWidth, u32MaxPixel);
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            mctx->tJpeCfg.nCropW = pVEncCrop->stRect.u32W;
            mctx->tJpeCfg.nCropH = pVEncCrop->stRect.u32H;
            mctx->tJpeCfg.nCropOffsetX = pVEncCrop->stRect.u32X;
            mctx->tJpeCfg.nCropOffsetY = pVEncCrop->stRect.u32Y;
            mctx->tJpeCfg.bHeaderEncodeFlag = 1;
            break;
        }

        case E_MHAL_VENC_JPEG_RC:
        {
            MHAL_VENC_RcInfo_t *pVEncRcInfo = pstParam;

            if (VEN_CHECK_VERSION(pVEncRcInfo, MHAL_VENC_RcInfo_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_JPEGFIXQP)
            {
                if (pVEncRcInfo->stAttrMJPGFixQp.u32Qfactor > JPE_MAX_QF)
                    VEN_ERR("Qf need [20,90], set user qtable with qf=0\n");
                mctx->tJpeCfg.tRCCfg.eRCMod = JPE_RCMOD_CQP;
                mctx->tJpeCfg.tRCCfg.nQFactor = pVEncRcInfo->stAttrMJPGFixQp.u32Qfactor;
                for (i = 0; i < 64; i++)
                    mctx->tJpeCfg.tRCCfg.YQTable[i] = pVEncRcInfo->stAttrMJPGFixQp.u8YQt[i];
                for (i = 0; i < 64; i++)
                    mctx->tJpeCfg.tRCCfg.CQTable[i] = pVEncRcInfo->stAttrMJPGFixQp.u8CbCrQt[i];
            }
            else if (pVEncRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_JPEGCBR)
            {
                mctx->tJpeCfg.tRCCfg.eRCMod = JPE_RCMOD_CBR;
                mctx->tJpeCfg.tRCCfg.nMaxQFactor = pVEncRcInfo->stAttrMJPGCbr.u32MaxQfactor;
                mctx->tJpeCfg.tRCCfg.nMinQFactor = pVEncRcInfo->stAttrMJPGCbr.u32MinQfactor;
                mctx->tJpeCfg.tRCCfg.nFrmRateNum = pVEncRcInfo->stAttrMJPGCbr.u32SrcFrmRateNum;
                mctx->tJpeCfg.tRCCfg.nFrmRateDen = pVEncRcInfo->stAttrMJPGCbr.u32SrcFrmRateDen;
                mctx->tJpeCfg.tRCCfg.nBitRate = pVEncRcInfo->stAttrMJPGCbr.u32BitRate;
                for (i = 0; i < 64; i++)
                    mctx->tJpeCfg.tRCCfg.YQTable[i] = pVEncRcInfo->stAttrMJPGCbr.u8YQt[i];
                for (i = 0; i < 64; i++)
                    mctx->tJpeCfg.tRCCfg.CQTable[i] = pVEncRcInfo->stAttrMJPGCbr.u8CbCrQt[i];
            }
            mctx->tJpeCfg.bHeaderEncodeFlag = 1;
            break;
        }

        case E_MHAL_VENC_FRAME_CFG:
        {
            MHAL_VENC_FrameCfg_t *pVEncFrameCfg = pstParam;

            if (VEN_CHECK_VERSION(pVEncFrameCfg, MHAL_VENC_FrameCfg_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            mctx->tJpeCfg.tRCCfg.i_qfoffset = pVEncFrameCfg->s8QpOffset;
            if (pVEncFrameCfg->u32IFrmSizeThr & 0xF)
            {
                mctx->i_threshold = 0;
                VEN_ERR("Buff size threshold need 16-byte unit");
            }
            else
            {
                mctx->i_threshold = pVEncFrameCfg->u32IFrmSizeThr;
            }
            break;
        }

        case E_MHAL_VENC_JPEG_RESTART_INTERVAL:
        {
            MHAL_VENC_RestartInterval_t *pVEncRestartInterval = pstParam;

            if (VEN_CHECK_VERSION(pVEncRestartInterval, MHAL_VENC_RestartInterval_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            mctx->tJpeCfg.nRestartRowCount = pVEncRestartInterval->u32RestartIntervalRowCount;
            mctx->tJpeCfg.bHeaderEncodeFlag = 1;
            break;
        }

        case E_MHAL_VENC_JPEG_HEADER_REMOVE:
        {
            MHAL_VENC_JpeHeaderRemove_t *pVEncJpeHeader = pstParam;

            if (VEN_CHECK_VERSION(pVEncJpeHeader, MHAL_VENC_JpeHeaderRemove_t, 1))
            {
                eError = E_MHAL_ERR_ILLEGAL_PARAM;
                break;
            }

            mctx->tJpeCfg.bHeaderRemove = pVEncJpeHeader->bEnable;
            mctx->tJpeCfg.bHeaderEncodeFlag = 1;
            break;
        }

        default:
            if (eType > E_MHAL_VENC_IDX && eType < E_MHAL_VENC_IDX_MAX)
                break;
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            eError = E_MHAL_ERR_NOT_SUPPORT;
            break;
    }

    return eError;
}

MS_S32 MHAL_JPE_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_ErrCode_e eError = MHAL_SUCCESS;
    JpeCtx_t *mctx = hInst;
    int i;

    if (!mctx || !pstParam)
        return E_MHAL_ERR_NULL_PTR;

    switch (eType)
    {
        case E_MHAL_VENC_PARTIAL_NOTIFY:
        {
            MHAL_VENC_PartialNotify_t *pVEncPartialNotify = pstParam;

            if (VEN_CHECK_VERSION(pVEncPartialNotify, MHAL_VENC_PartialNotify_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            pVEncPartialNotify->u32NotifySize = mctx->tJpeCfg.tOutBuf.nPartialNotifySize;
            pVEncPartialNotify->notifyFunc = mctx->tJpeCfg.tOutBuf.notifyFunc;
            break;
        }

        case E_MHAL_VENC_JPEG_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pVEncRes = pstParam;

            if (VEN_CHECK_VERSION(pVEncRes, MHAL_VENC_Resoluton_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            pVEncRes->u32Width = mctx->tJpeCfg.nWidth;
            pVEncRes->u32Height = mctx->tJpeCfg.nHeight;
            switch (mctx->tJpeCfg.eRawFormat)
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
            MHAL_VENC_CropCfg_t *pVEncCropCfg = pstParam;

            if (VEN_CHECK_VERSION(pVEncCropCfg, MHAL_VENC_CropCfg_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            pVEncCropCfg->stRect.u32X = mctx->tJpeCfg.nCropOffsetX;
            pVEncCropCfg->stRect.u32Y = mctx->tJpeCfg.nCropOffsetY;
            pVEncCropCfg->stRect.u32W = mctx->tJpeCfg.nCropW;
            pVEncCropCfg->stRect.u32H = mctx->tJpeCfg.nCropH;
            break;
        }

        case E_MHAL_VENC_JPEG_RC:
        {
            MHAL_VENC_RcInfo_t *pVEncRcInfo = pstParam;

            if (VEN_CHECK_VERSION(pVEncRcInfo, MHAL_VENC_RcInfo_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            if (mctx->tJpeCfg.tRCCfg.eRCMod == JPE_RCMOD_CQP)
            {
                pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_JPEGFIXQP;
                pVEncRcInfo->stAttrMJPGFixQp.u32Qfactor = mctx->tJpeCfg.tRCCfg.nQFactor;
                for (i = 0; i < 64; i++)
                    pVEncRcInfo->stAttrMJPGFixQp.u8YQt[i] = mctx->tJpeCfg.tRCCfg.YQTable[i];
                for (i = 0; i < 64; i++)
                    pVEncRcInfo->stAttrMJPGFixQp.u8CbCrQt[i] = mctx->tJpeCfg.tRCCfg.CQTable[i];
            }
            else if (mctx->tJpeCfg.tRCCfg.eRCMod == JPE_RCMOD_CBR)
            {
                pVEncRcInfo->eRcMode = E_MHAL_VENC_RC_MODE_JPEGCBR;
                pVEncRcInfo->stAttrMJPGCbr.u32MaxQfactor = mctx->tJpeCfg.tRCCfg.nMaxQFactor;
                pVEncRcInfo->stAttrMJPGCbr.u32MinQfactor = mctx->tJpeCfg.tRCCfg.nMinQFactor;
                pVEncRcInfo->stAttrMJPGCbr.u32SrcFrmRateNum = mctx->tJpeCfg.tRCCfg.nFrmRateNum;
                pVEncRcInfo->stAttrMJPGCbr.u32SrcFrmRateDen = mctx->tJpeCfg.tRCCfg.nFrmRateDen;
                pVEncRcInfo->stAttrMJPGCbr.u32BitRate = mctx->tJpeCfg.tRCCfg.nBitRate;
                for (i = 0; i < 64; i++)
                    pVEncRcInfo->stAttrMJPGCbr.u8YQt[i] = mctx->tJpeCfg.tRCCfg.YQTable[i];
                for (i = 0; i < 64; i++)
                    pVEncRcInfo->stAttrMJPGCbr.u8CbCrQt[i] = mctx->tJpeCfg.tRCCfg.CQTable[i];
            }
            break;
        }

        case E_MHAL_VENC_FRAME_CFG:
        {
            MHAL_VENC_FrameCfg_t *pVEncFrameCfg = pstParam;

            if (VEN_CHECK_VERSION(pVEncFrameCfg, MHAL_VENC_FrameCfg_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            pVEncFrameCfg->s8QpOffset = 0;
            pVEncFrameCfg->u32IFrmSizeThr = mctx->i_threshold;
            pVEncFrameCfg->u32PFrmSizeThr = 0;
            break;
        }

        case E_MHAL_VENC_JPEG_RESTART_INTERVAL:
        {
            MHAL_VENC_RestartInterval_t *pVEncRestartInterval = pstParam;

            if (VEN_CHECK_VERSION(pVEncRestartInterval, MHAL_VENC_RestartInterval_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            pVEncRestartInterval->u32RestartIntervalRowCount = mctx->tJpeCfg.nRestartInterval / ((mctx->tJpeCfg.nWidth + 7) >> 3);
            break;
        }

        case E_MHAL_VENC_JPEG_HEADER_REMOVE:
        {
            MHAL_VENC_JpeHeaderRemove_t *pVEncJpeHeader = pstParam;

            if (VEN_CHECK_VERSION(pVEncJpeHeader, MHAL_VENC_JpeHeaderRemove_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;

            pVEncJpeHeader->bEnable = mctx->tJpeCfg.bHeaderRemove;
            break;
        }

        default:
            if (eType > E_MHAL_VENC_IDX && eType < E_MHAL_VENC_IDX_MAX)
                break;
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            return E_MHAL_ERR_NOT_SUPPORT;
    }

    return eError;
}

MS_S32 MHAL_JPE_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    MHAL_ErrCode_e eError = MHAL_SUCCESS;
    JpeCtx_t *mctx = hInst;
    JpeCfg_t tJpeCfg;
    JPE_IOC_RET_STATUS_e nRet;
    MS_U64 ybias, cbias;
    CamOsTimespec_t timer;

    mctx->p_device->u_fireincnt++;
    memset(&tJpeCfg, 0, sizeof(JpeCfg_t));

    if (mctx && pstInOutBuf)
    {
        CamOsGetMonotonicTime(&mctx->p_device->encode_start_time);
        JpeDoneStart.total_time[0] += _JpeTimespecDiffNs(&mctx->p_device->utilization_calc_end, &mctx->p_device->encode_start_time);
        JpeDoneStart.total_time[1] += _JpeTimespecDiffNs(&mctx->p_device->utilization_calc_end, &mctx->p_device->encode_start_time);

        if ((pstInOutBuf->phyOutputBuf & 0xF) || (pstInOutBuf->u32OutputBufSize & 0xF))
        {
            VEN_ERR("Jpe Output Addr:%llx Size:%d Need 16 Align\n", pstInOutBuf->phyOutputBuf, pstInOutBuf->u32OutputBufSize);
            return E_MHAL_ERR_BADADDR;
        }

        if (pstInOutBuf->eInputMode == E_MHAL_VENC_INPUT_IMI)
        {
            if (pstInOutBuf->phyOutputBuf & JPE_MIU1_ADDR_MASK)
                tJpeCfg.miuidx = 1;
            else
                tJpeCfg.miuidx = 0;
        }
        else
        {
            if (!(pstInOutBuf->phyInputYUVBuf1 & JPE_MIU1_ADDR_MASK))
            {
                if ((pstInOutBuf->phyInputYUVBuf2 & JPE_MIU1_ADDR_MASK) || (pstInOutBuf->phyInputYUVBuf3 & JPE_MIU1_ADDR_MASK)
                    || (pstInOutBuf->phyOutputBuf & JPE_MIU1_ADDR_MASK))
                {
                    VEN_ERR("Jpe Input Luma:%llx Cb:%llx Cr:%llx or Output:%llx mismatch miu0 Ref\n", pstInOutBuf->phyInputYUVBuf1,
                            pstInOutBuf->phyInputYUVBuf2, pstInOutBuf->phyInputYUVBuf3, pstInOutBuf->phyOutputBuf);
                    return E_MHAL_ERR_BADADDR;
                }
            }
            else
            {
                if ((pstInOutBuf->phyInputYUVBuf2 && !(pstInOutBuf->phyInputYUVBuf2 & JPE_MIU1_ADDR_MASK))
                    || (pstInOutBuf->phyInputYUVBuf3 && !(pstInOutBuf->phyInputYUVBuf3 & JPE_MIU1_ADDR_MASK))
                    || !(pstInOutBuf->phyOutputBuf & JPE_MIU1_ADDR_MASK))
                {
                    VEN_ERR("Jpe Input Luma:%llx Cb:%llx Cr:%llx or Output:%llx mismatch miu1 Ref\n", pstInOutBuf->phyInputYUVBuf1,
                            pstInOutBuf->phyInputYUVBuf2, pstInOutBuf->phyInputYUVBuf3, pstInOutBuf->phyOutputBuf);
                    return E_MHAL_ERR_BADADDR;
                }
                tJpeCfg.miuidx = 1;
            }
        }

        if (pstInOutBuf->eInputMode == E_MHAL_VENC_INPUT_IMI || pstInOutBuf->eInputMode == E_MHAL_VENC_INPUT_EMI)
        {
            VEN_ERR("IMI/EMI mode not support!\n");
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }

        if (pstInOutBuf->eInputMode == E_MHAL_VENC_INPUT_NORMAL)
        {
            tJpeCfg.eInBufMode = VENC_INPUT_NORMAL;
        }

        tJpeCfg.eRawFormat = mctx->tJpeCfg.eRawFormat;
        tJpeCfg.nWidth = mctx->tJpeCfg.nWidth;
        tJpeCfg.nHeight = mctx->tJpeCfg.nHeight;
        tJpeCfg.nCropOffsetX = mctx->tJpeCfg.nCropOffsetX;
        tJpeCfg.nCropOffsetY = mctx->tJpeCfg.nCropOffsetY;
        tJpeCfg.nCropW = mctx->tJpeCfg.nCropW;
        tJpeCfg.nCropH = mctx->tJpeCfg.nCropH;

        if (tJpeCfg.eRawFormat == JPE_RAW_YUYV || tJpeCfg.eRawFormat == JPE_RAW_YVYU)
        {
            tJpeCfg.nPitchWidth = max(pstInOutBuf->u32InputYUVBuf1Stride / 2, tJpeCfg.nWidth);
            ybias = (tJpeCfg.nPitchWidth * tJpeCfg.nCropOffsetY + tJpeCfg.nCropOffsetX) * 2;
            tJpeCfg.tInBuf.nInBufYAddr = pstInOutBuf->phyInputYUVBuf1 + ybias;
            tJpeCfg.tInBuf.nInBufYSize = tJpeCfg.nPitchWidth * tJpeCfg.nHeight * 2;
            tJpeCfg.tInBuf.nInBufCAddr = 0;
            tJpeCfg.tInBuf.nInBufCSize = 0;
        }
        else if (tJpeCfg.eRawFormat == JPE_RAW_NV12 || tJpeCfg.eRawFormat == JPE_RAW_NV21)
        {
            tJpeCfg.nPitchWidth = max(pstInOutBuf->u32InputYUVBuf1Stride, tJpeCfg.nWidth);
            ybias = tJpeCfg.nPitchWidth * tJpeCfg.nCropOffsetY + tJpeCfg.nCropOffsetX;
            cbias = tJpeCfg.nPitchWidth * tJpeCfg.nCropOffsetY / 2 + tJpeCfg.nCropOffsetX;
            tJpeCfg.tInBuf.nInBufYAddr = pstInOutBuf->phyInputYUVBuf1 + ybias;
            tJpeCfg.tInBuf.nInBufYSize = tJpeCfg.nPitchWidth * tJpeCfg.nHeight;
            tJpeCfg.tInBuf.nInBufCAddr = pstInOutBuf->phyInputYUVBuf2 + cbias;
            tJpeCfg.tInBuf.nInBufCSize = tJpeCfg.nPitchWidth * tJpeCfg.nHeight / 2;
        }

        if (tJpeCfg.nPitchWidth & 0xF)
        {
            VEN_ERR("JPE input buf pitch need 16 aligne! YUVBufStride:%d, EncWidth: %d. \n", pstInOutBuf->u32InputYUVBuf1Stride, tJpeCfg.nWidth);
        }

        tJpeCfg.nRestartRowCount = mctx->tJpeCfg.nRestartRowCount;
        mctx->tJpeCfg.nRestartInterval = tJpeCfg.nRestartRowCount * ((mctx->tJpeCfg.nCropW + 15) >> 4);
        if (mctx->tJpeCfg.nRestartInterval <= ((tJpeCfg.nCropH + 15) >> 4) * ((mctx->tJpeCfg.nCropW + 15) >> 4))
        {
            tJpeCfg.nRestartInterval = mctx->tJpeCfg.nRestartInterval;
        }
        else
        {
            tJpeCfg.nRestartInterval = 0;
            VEN_ERR("Restart Interval out of range! encode without restart.\n");
        }
        tJpeCfg.bHeaderRemove = mctx->tJpeCfg.bHeaderRemove;
        tJpeCfg.bHeaderEncodeFlag = mctx->tJpeCfg.bHeaderEncodeFlag;

        tJpeCfg.tRCCfg.eRCMod = mctx->tJpeCfg.tRCCfg.eRCMod;
        tJpeCfg.tRCCfg.nQScale = mctx->tJpeCfg.tRCCfg.nQScale;
        tJpeCfg.tRCCfg.nMaxQFactor = mctx->tJpeCfg.tRCCfg.nMaxQFactor;
        tJpeCfg.tRCCfg.nMinQFactor = mctx->tJpeCfg.tRCCfg.nMinQFactor;
        tJpeCfg.tRCCfg.nQFactor = mctx->tJpeCfg.tRCCfg.nQFactor;
        tJpeCfg.tRCCfg.nBitRate = mctx->tJpeCfg.tRCCfg.nBitRate;
        tJpeCfg.tRCCfg.nFrmRateNum = mctx->tJpeCfg.tRCCfg.nFrmRateNum;
        tJpeCfg.tRCCfg.nFrmRateDen = mctx->tJpeCfg.tRCCfg.nFrmRateDen;
        tJpeCfg.tRCCfg.i_qfoffset = mctx->tJpeCfg.tRCCfg.i_qfoffset;
        memcpy(tJpeCfg.tRCCfg.YQTable, mctx->tJpeCfg.tRCCfg.YQTable, sizeof(tJpeCfg.tRCCfg.YQTable));
        memcpy(tJpeCfg.tRCCfg.CQTable, mctx->tJpeCfg.tRCCfg.CQTable, sizeof(tJpeCfg.tRCCfg.CQTable));

        tJpeCfg.pFlushCache = (int32(*)(void *, u32))pstInOutBuf->pFlushCacheCb;
        tJpeCfg.tInBuf.uFrameIdx = pstInOutBuf->u16FrameIdx;

        tJpeCfg.tOutBuf.nOutBufVirAddr = pstInOutBuf->virtOutputBuf;
        tJpeCfg.tOutBuf.nOutBufPhyAddr = pstInOutBuf->phyOutputBuf;
        tJpeCfg.tOutBuf.nOutBufSize = pstInOutBuf->u32OutputBufSize;
        if (mctx->i_threshold)
            tJpeCfg.tOutBuf.nOutBufSize = min_t(u32, mctx->i_threshold, pstInOutBuf->u32OutputBufSize);

        tJpeCfg.tOutBuf.nPartialNotifySize = mctx->tJpeCfg.tOutBuf.nPartialNotifySize;
        tJpeCfg.tOutBuf.nJpeOutBitOffset = 0;
        tJpeCfg.tOutBuf.notifyFunc = mctx->tJpeCfg.tOutBuf.notifyFunc;
        VEN_DBG("%s:%d  %d %d %d\n", __FUNCTION__, 1190, tJpeCfg.eRawFormat, tJpeCfg.nWidth, tJpeCfg.nHeight);

        tJpeCfg.nCmdqEnable = 0;
        tJpeCfg.nCmdqCount = 0;
        tJpeCfg.nCmdqMultiCmdCount = 0;
        tJpeCfg.nCmdqBuf = NULL;

        nRet = _JpeCtxIoctlInit(mctx, &tJpeCfg);
        if (nRet != JPE_IOC_RET_SUCCESS)
        {
            VEN_ERR("_JpeCtxIoctlInit Fail , err %d\n", nRet);
            eError = E_MHAL_ERR_ILLEGAL_PARAM;
            goto EXIT;
        }

        nRet = JpeCtxEncFireAndReturn(mctx);
        if (nRet != JPE_IOC_RET_SUCCESS)
        {
            VEN_ERR("JpeCtxEncFireAndReturn Fail , err %d\n", nRet);
            eError = E_MHAL_ERR_ILLEGAL_PARAM;
            goto EXIT;
        }

        CamOsGetMonotonicTime(&timer);
        mctx->rc_stat[0].total_fire_time += _JpeTimespecDiffNs(&mctx->p_device->encode_start_time, &timer);
        mctx->rc_stat[1].total_fire_time += _JpeTimespecDiffNs(&mctx->p_device->encode_start_time, &timer);
    }
    else
        eError = E_MHAL_ERR_NULL_PTR;

EXIT:
    mctx->p_device->u_fireoutcnt++;

    return eError;
}

MS_S32 MHAL_JPE_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet)
{
    MHAL_ErrCode_e eError;
    JpeCtx_t *mctx = hInst;
    JpeBitstreamInfo_t tStreamInfo;
    JPE_IOC_RET_STATUS_e nRet;
    CamOsTimespec_t timer;
    CamOsTimespec_t timer_start;
    u64 timer_ns_diff;
    performance_stati *pDoneStart = &JpeDoneStart;
    JpeDev_t *mdev;

    CamOsGetMonotonicTime(&timer_start);
    mctx->p_device->u_doneincnt++;

    if (mctx && pstEncRet)
    {
        eError = MHAL_SUCCESS;
        mctx->tJpeCfg.nRestartRowCount = 0;
        mctx->tJpeCfg.nRestartInterval = 0;
        mctx->i_threshold = 0;
        mctx->tJpeCfg.bHeaderEncodeFlag = 0;
        mctx->tJpeCfg.tRCCfg.i_qfoffset = 0;
        nRet = JpeCtxEncPostProc(mctx, &tStreamInfo);
        memset(&pstEncRet->stFrameInfo, 0, sizeof(pstEncRet->stFrameInfo));
        if (nRet != JPE_IOC_RET_SUCCESS)
        {
            pstEncRet->u32OutputBufUsed = 0;
            pstEncRet->stFrameInfo.u32HeaderSize = 0;
            VEN_WRN("JpeCtxEncPostProc Fail , %d\n", nRet);
            eError = (mctx->tEncOutBuf.eState == CODEC_STATE_OUTBUF_FULL) ? E_MHAL_ERR_BUF_FULL : E_MHAL_ERR_ILLEGAL_PARAM;
            goto EXIT;
        }
        pstEncRet->u32OutputBufUsed = tStreamInfo.nOutputSize;
        pstEncRet->stFrameInfo.u32HeaderSize = tStreamInfo.nHeaderLen;

        CamOsGetMonotonicTime(&timer);
        mctx->rc_stat[0].total_byte += tStreamInfo.nOutputSize;
        mctx->rc_stat[0].total_frame++;
        mctx->rc_stat[1].total_byte += tStreamInfo.nOutputSize;
        mctx->rc_stat[1].total_frame++;
        mctx->rc_stat[2].total_byte += tStreamInfo.nOutputSize;
        mctx->rc_stat[2].total_frame++;
        mctx->rc_stat[3].total_byte += tStreamInfo.nOutputSize;
        mctx->rc_stat[3].total_frame++;
        mctx->rc_stat[4].total_byte += tStreamInfo.nOutputSize;
        mctx->rc_stat[4].total_frame++;
        mdev = mctx->p_device;
        mctx->rc_stat[0].total_time += _JpeTimespecDiffNs(&mdev->encode_start_time, &timer);
        mctx->rc_stat[1].total_time += _JpeTimespecDiffNs(&mdev->encode_start_time, &timer);
        mctx->rc_stat[0].total_isr_time += mdev->encode_total_ns;
        mctx->rc_stat[1].total_isr_time += mdev->encode_total_ns;
        mctx->rc_stat[0].total_isr_done_time += _JpeTimespecDiffNs(&mdev->isr_end_time, &timer);
        mctx->rc_stat[1].total_isr_done_time += _JpeTimespecDiffNs(&mdev->isr_end_time, &timer);
        mctx->rc_stat[0].total_done_time += _JpeTimespecDiffNs(&timer_start, &timer);
        mctx->rc_stat[1].total_done_time += _JpeTimespecDiffNs(&timer_start, &timer);
        pDoneStart->total_frame[0]++;
        pDoneStart->total_frame[1]++;
        mdev->encode_total_ns = 0;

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
        timer_ns_diff = _JpeTimespecDiffNs(&mctx->rc_stat[0].rc_calc_start, &timer);
        if (timer_ns_diff > 1000000000 && mctx->rc_stat[0].total_frame)
        {
            u64 temp = mctx->rc_stat[0].total_byte * 8 * 1000000000;
            memcpy(&mctx->rc_stat[0].rc_calc_start, &timer, sizeof(CamOsTimespec_t));
            mctx->rc_stat[0].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            mctx->rc_stat[0].total_byte = 0;
            temp = mctx->rc_stat[0].total_frame * 100 * 1000000000;
            mctx->rc_stat[0].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            mctx->rc_stat[0].av_time_ms = CamOsMathDivU64(mctx->rc_stat[0].total_time, mctx->rc_stat[0].total_frame * 10000, &g_uiremainder);
            mctx->rc_stat[0].av_fire_time_ms = CamOsMathDivU64(mctx->rc_stat[0].total_fire_time, mctx->rc_stat[0].total_frame * 10000, &g_uiremainder);
            mctx->rc_stat[0].av_isr_time_ms = CamOsMathDivU64(mctx->rc_stat[0].total_isr_time, mctx->rc_stat[0].total_frame * 10000, &g_uiremainder);
            mctx->rc_stat[0].av_done_time_ms = CamOsMathDivU64(mctx->rc_stat[0].total_done_time, mctx->rc_stat[0].total_frame * 10000, &g_uiremainder);
            mctx->rc_stat[0].av_isr_done_time_ms = CamOsMathDivU64(mctx->rc_stat[0].total_isr_done_time, mctx->rc_stat[0].total_frame * 10000, &g_uiremainder);
            mctx->rc_stat[0].av_done_start_time_ms = pDoneStart->av_time[0];
            mctx->rc_stat[0].total_frame = 0;
            mctx->rc_stat[0].total_time = 0;
            mctx->rc_stat[0].total_fire_time = 0;
            mctx->rc_stat[0].total_isr_time = 0;
            mctx->rc_stat[0].total_done_time = 0;
            mctx->rc_stat[0].total_isr_done_time = 0;
        }

        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&mctx->rc_stat[1].rc_calc_start, &timer);
        if (timer_ns_diff > 3000000000ULL && mctx->rc_stat[1].total_frame)
        {
            u64 temp = mctx->rc_stat[1].total_byte * 8 * 1000000000;
            memcpy(&mctx->rc_stat[1].rc_calc_start, &timer, sizeof(CamOsTimespec_t));
            mctx->rc_stat[1].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            mctx->rc_stat[1].total_byte = 0;
            temp = mctx->rc_stat[1].total_frame * 100 * 1000000000;
            mctx->rc_stat[1].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            mctx->rc_stat[1].av_time_ms = CamOsMathDivU64(mctx->rc_stat[1].total_time, mctx->rc_stat[1].total_frame * 10000, &g_uiremainder);
            mctx->rc_stat[1].av_fire_time_ms = CamOsMathDivU64(mctx->rc_stat[1].total_fire_time, mctx->rc_stat[1].total_frame * 10000, &g_uiremainder);
            mctx->rc_stat[1].av_isr_time_ms = CamOsMathDivU64(mctx->rc_stat[1].total_isr_time, mctx->rc_stat[1].total_frame * 10000, &g_uiremainder);
            mctx->rc_stat[1].av_done_time_ms = CamOsMathDivU64(mctx->rc_stat[1].total_done_time, mctx->rc_stat[1].total_frame * 10000, &g_uiremainder);
            mctx->rc_stat[1].av_isr_done_time_ms = CamOsMathDivU64(mctx->rc_stat[1].total_isr_done_time, mctx->rc_stat[1].total_frame * 10000, &g_uiremainder);
            mctx->rc_stat[1].av_done_start_time_ms = pDoneStart->av_time[1];
            mctx->rc_stat[1].total_frame = 0;
            mctx->rc_stat[1].total_time = 0;
            mctx->rc_stat[1].total_fire_time = 0;
            mctx->rc_stat[1].total_isr_time = 0;
            mctx->rc_stat[1].total_done_time = 0;
            mctx->rc_stat[1].total_isr_done_time = 0;
        }

        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&mctx->rc_stat[2].rc_calc_start, &timer);
        if (timer_ns_diff > 5000000000ULL)
        {
            u64 temp = mctx->rc_stat[2].total_byte * 8 * 1000000000;
            memcpy(&mctx->rc_stat[2].rc_calc_start, &timer, sizeof(CamOsTimespec_t));
            mctx->rc_stat[2].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            mctx->rc_stat[2].total_byte = 0;
            temp = mctx->rc_stat[2].total_frame * 100 * 1000000000;
            mctx->rc_stat[2].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            mctx->rc_stat[2].total_frame = 0;
        }

        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&mctx->rc_stat[3].rc_calc_start, &timer);
        if (timer_ns_diff > 10000000000ULL)
        {
            u64 temp = mctx->rc_stat[3].total_byte * 8 * 1000000000;
            memcpy(&mctx->rc_stat[3].rc_calc_start, &timer, sizeof(CamOsTimespec_t));
            mctx->rc_stat[3].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            mctx->rc_stat[3].total_byte = 0;
            temp = mctx->rc_stat[3].total_frame * 100 * 1000000000;
            mctx->rc_stat[3].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            mctx->rc_stat[3].total_frame = 0;
        }

        CamOsGetMonotonicTime(&timer);
        timer_ns_diff = _JpeTimespecDiffNs(&mctx->rc_stat[4].rc_calc_start, &timer);
        if (timer_ns_diff > 60000000000ULL)
        {
            u64 temp = mctx->rc_stat[4].total_byte * 8 * 1000000000;
            memcpy(&mctx->rc_stat[4].rc_calc_start, &timer, sizeof(CamOsTimespec_t));
            mctx->rc_stat[4].kbps = CamOsMathDivU64(temp, timer_ns_diff << 10, &g_uiremainder);
            mctx->rc_stat[4].total_byte = 0;
            temp = mctx->rc_stat[4].total_frame * 100 * 1000000000;
            mctx->rc_stat[4].fps_x100 = CamOsMathDivU64(temp, timer_ns_diff, &g_uiremainder);
            mctx->rc_stat[4].total_frame = 0;
        }
    }
    else
    {
        eError = E_MHAL_ERR_NULL_PTR;
    }

EXIT:
    CamOsGetMonotonicTime(&mctx->p_device->utilization_calc_end);
    mctx->p_device->u_doneoutcnt++;

    return eError;
}

MS_S32 MHAL_JPE_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam)
{
    int idx;

    if (pstParam)
    {
        pstParam->u32IntrAlBufSize = 0;
        pstParam->u32IntrRefBufSize = 0;
        pstParam->stMfcodec.u32Size = 0;
        pstParam->u32RefBufNum = 0;
        for (idx = 0; idx < 6; idx++)
            pstParam->stRefBuf[idx].u32Size = 0;
    }

    return MHAL_SUCCESS;
}

MS_S32 MHAL_JPE_IsrProc(MHAL_VENC_DEV_HANDLE hDev)
{
    JpeDev_t *mdev = hDev;

    if (mdev)
    {
        CamOsGetMonotonicTime(&mdev->isr_end_time);
        mdev->encode_total_ns = _JpeTimespecDiffNs(&mdev->encode_start_time, &mdev->isr_end_time);
        return JpeDevIsrFnx(mdev);
    }

    return MHAL_SUCCESS;
}

MS_S32 MHAL_JPE_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam)
{
    MHAL_ErrCode_e eError;
    JpeDev_t *mdev = hDev;
    int irqSts;
    u32 phyInAddr = 0;
    u32 phyOutAddr = 0;
    u32 EncodeBufSize = 0;

    if (CamOsInInterrupt())
    {
        VEN_ERR("MHAL_JPE_GetEngStatus can't run in thread context \n");
        return E_MHAL_ERR_NOT_PERM;
    }

    if (mdev)
    {
        eError = JpeDevGetEngStatus(mdev, &irqSts, &phyInAddr, &phyOutAddr, &EncodeBufSize);
        if (eError != MHAL_SUCCESS)
        {
            /* no picture runs, the interrupt is cleared */
            pstParam->eEncSts = E_MHAL_VENC_OTHERS;
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        if (irqSts == CODEC_STATE_BUSY)
            pstParam->eEncSts = E_MHAL_VENC_BUF_RDY;
        else if (irqSts == CODEC_STATE_DONE)
        {
            pstParam->eEncSts = E_MHAL_VENC_FRM_DONE;
            CamOsGetMonotonicTime(&mdev->isr_end_time);
            mdev->encode_total_ns = _JpeTimespecDiffNs(&mdev->encode_start_time, &mdev->isr_end_time);
        }
        else if (irqSts == CODEC_STATE_OUTBUF_FULL)
            pstParam->eEncSts = E_MHAL_VENC_BUF_RDY_UNDER_RUN;
        else if (irqSts == CODEC_STATE_RING_FULL)
            pstParam->eEncSts = E_MHAL_VENC_RING_FULL;
        else
            pstParam->eEncSts = E_MHAL_VENC_OTHERS;

        if (mdev->i_usersidx >= 0 && mdev->i_usersidx < 16)
            pstParam->phInst = mdev->user[mdev->i_usersidx].pCtx;
        else
            pstParam->phInst = NULL;

        pstParam->phyCurrInBuf = phyInAddr;
        pstParam->phyCurrOutBuf = phyOutAddr;
        pstParam->u32CurrOutBufSize = EncodeBufSize;

        return eError;
    }

    return E_MHAL_ERR_NULL_PTR;
}

MS_S32 MHAL_JPE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    JpeDev_t *mdev = hDev;

    if (mdev)
    {
        if (mdev->i_state == 1)
        {
            if ((pstAddOutBuf->phyOutBuff & 0xF) || (pstAddOutBuf->u32OutBuffSize & 0xF))
            {
                VEN_ERR("Jpe AddOutBuff addr:0x%llx and size:0x%x need 16 align!\n", pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize);
                return E_MHAL_ERR_BADADDR;
            }
            return JpeDevAddOutBuff(mdev, pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize);
        }
        else
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return E_MHAL_ERR_NULL_PTR;
}

MS_S32 MHAL_JPE_EncodeCancel(MHAL_VENC_INST_HANDLE hInst)
{
    JpeCtx_t *mctx = hInst;
    JpeDev_t *mdev = mctx->p_device;

    if (mdev)
    {
        mdev->u_cancelcnt++;
        if (mdev->i_state == 1)
            return JpeDevEncodeCancel(mdev);
        else
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return E_MHAL_ERR_NULL_PTR;
}

MS_S32 MHAL_JPE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus)
{
    JpeCtx_t *mctx = hInst;
    codec_status_e status;

    status = JpeCtxCheckInstanceStatus(mctx);
    switch (status)
    {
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
        default:
            *penStatus = E_MHAL_VENC_TASK_IDLE;
            break;
    }

    return MHAL_SUCCESS;
}
