#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../pub/mhal_vcodec.h"
#include "../../pub/mhal_venc.h"
#include "../../pub/mhal_jpe.h"
#include "cam_os_wrapper.h"
#include "../../../hal/common/inc/hal_math.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/i6c/jpe/inc/hal_jpe_defs.h"
#include "../../../hal/i6c/jpe/inc/hal_jpe_ios.h"
#include "../common/inc/drv_jpe_module.h"
#include "../common/inc/drv_jpe_proc.h"
#include "inc/drv_jpe_ctx.h"
#include "inc/drv_jpe_dev.h"
#include <linux/moduleparam.h>
#include <linux/string.h>

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_KERN(fmt, args...) CamOsPrintf("\0017[ven-k][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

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

#define VEN_MEM_ALLOC(ptr, size)     \
    do                               \
    {                                \
        g_s32VenMemAllcReleaseCnt++; \
        ptr = CamOsMemAlloc(size);   \
        if (ptr)                     \
            memset(ptr, 0, size);    \
    } while (0)

#define VEN_MEM_FREE(ptr)            \
    do                               \
    {                                \
        CamOsMemRelease(ptr);        \
        g_s32VenMemAllcReleaseCnt--; \
    } while (0)

#define JPE_CMDQ_WRITE_MASK(base, reg, value, mask, cmdq, cnt) \
    (cmdq)[(cnt)++] =                                          \
        ((u64)(((u32)(mask) << 16) | (value)) << 32) | ((((u32)(base) + ((reg) << 2)) & 0xFFFFFF) >> 1)

#define JPE_ALIGN_UP(x, a) (((x) + (a)-1) & ~((a)-1))

#define JPE_MAX_DEVICE_NUM     1
#define JPE_ALIGN_WIDTH        8
#define JPE_ALIGN_HEIGHT       2
#define JPE_ALIGN_CROP_X       16
#define JPE_ALIGN_CROP_Y       2
#define JPE_ALIGN_BUF_WIDTH    16
#define JPE_ALIGN_BUF_HEIGHT   8
#define JPE_MIN_WIDTH          16
#define JPE_MIN_HEIGHT         16
#define JPE_MAX_WIDTH          8192
#define JPE_MAX_PIXEL          (8192 * 8192)
#define JPE_IMI_MAX_WIDTH      3840
#define JPE_CMDQ_BUF_LEN       2048
#define JPE_COMPRESS_ALIGN     64
#define JPE_USER_DATA_MAX_LEN  1024
#define JPE_USER_DATA_BUF_SIZE 2052
#define JPE_ES_RING_MIN_SIZE   640
#define JPE_BASE_ADDR_MAX      0xFFFF00000ULL
#define JPE_INVALID_CTX_ID     0xFFFF
#define JPE_NS_PER_10US        10000
#define JPE_NS_PER_SEC         1000000000ULL

#define JPE_TIMESPEC_DIFF_NS(start, stop) \
    (((u64)(stop)->nSec - (start)->nSec) * JPE_NS_PER_SEC + ((u64)(stop)->nNanoSec - (start)->nNanoSec))

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_ENC;

static ST_PerformanceStatic g_stJpeDoneStart;
static EncMMACB g_stJpeMMACB[JPE_MAX_DEVICE_NUM];

ushort g_u16ParallelChnInq     = 1;
int    g_s32PerCtxFireNum      = 2;
int    g_s32PerDevFireNum      = 2;
int    g_s32TimeOutIrqEnable   = 1;
int    g_s32HandshakeEnable    = -1;
int    g_s32HwFrameCycleEnable = 0;

module_param(g_u16ParallelChnInq, ushort, 0644);
module_param(g_s32PerCtxFireNum, int, 0644);
module_param(g_s32PerDevFireNum, int, 0644);
module_param(g_s32TimeOutIrqEnable, int, 0644);
module_param(g_s32HandshakeEnable, int, 0644);
module_param(g_s32HwFrameCycleEnable, int, 0644);

static inline MS_S32 _JpeCheckDynamicSramConfig(MS_U32 u32Width, E_JPE_RAW_FORMAT eRawFormat, MS_U32 u32InputYUVBuf1Size,
                                                MS_U32 u32InputYUVBuf2Size)
{
    MS_U32 u32MaxJpegSramSize;

    if (eRawFormat == JPE_RAW_NV12 || eRawFormat == JPE_RAW_NV21)
    {
        u32MaxJpegSramSize = JPE_ALIGN_UP(u32Width, 8) * 8 * 3;
        if (u32InputYUVBuf1Size < JPE_ALIGN_UP(u32Width, 8) * 16 || u32InputYUVBuf2Size < JPE_ALIGN_UP(u32Width, 8) * 8)
        {
            VEN_ERR("%s:%d sram size is not enough, u32SramSize=%d, %d, u32MaxJpegSramSize=%d.\n", __FUNCTION__, 233,
                    u32InputYUVBuf1Size, u32InputYUVBuf2Size, u32MaxJpegSramSize);
            return E_MHAL_ERR_NOMEM;
        }
    }
    else if (eRawFormat == JPE_RAW_YUYV || eRawFormat == JPE_RAW_YVYU)
    {
        u32MaxJpegSramSize = JPE_ALIGN_UP(u32Width, 8) * 16 * 2;
        if (u32InputYUVBuf1Size < u32MaxJpegSramSize)
        {
            VEN_ERR("%s:%d sram size is not enough, u32SramSize=%d u32MaxJpegSramSize=%d.\n", __FUNCTION__, 243,
                    u32InputYUVBuf1Size, u32MaxJpegSramSize);
            return E_MHAL_ERR_NOMEM;
        }
    }
    else
    {
        VEN_ERR("%s:%d unknown width=%d eRawFormat=%d.\n", __FUNCTION__, 249, u32Width, eRawFormat);
        return E_MHAL_ERR_NOMEM;
    }

    return 0;
}

static inline void _JpeHandle2Dev(MHAL_VENC_DEV_HANDLE pstDevHandle, JpeDev_t **ppstJpeDev, u32 *pu32DevId)
{
    if (pstDevHandle == NULL)
    {
        *ppstJpeDev = DrvJpeGetGlobalDeviceNode() ? DrvJpeGetGlobalDeviceNode()->pstJpeDev[0] : NULL;
        *pu32DevId  = 0;
    }
    else if (*(u32 *)pstDevHandle < JPE_MAX_DEVICE_NUM)
    {
        *pu32DevId  = *(u32 *)pstDevHandle;
        *ppstJpeDev = DrvJpeGetDeviceHandle(*pu32DevId);
    }
    else
    {
        *pu32DevId  = ((JpeDev_t *)pstDevHandle)->u32DevId;
        *ppstJpeDev = (JpeDev_t *)pstDevHandle;
    }
}

static inline u8 _JpeCheckRstInterval(u32 u32RestartIntervalRowCnt, u32 u32CropHeight)
{
    return u32RestartIntervalRowCnt == 0 || u32RestartIntervalRowCnt < ((u32CropHeight + 15) >> 4);
}

MS_S32 MHAL_JPE_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle)
{
    JpeDev_t *pstJpeDev = DrvJpeGetDeviceHandle(u32DevId);

    *ppstDevHandle = NULL;
    if (pstJpeDev)
    {
        *ppstDevHandle = (MHAL_VENC_DEV_HANDLE)pstJpeDev;
        pstJpeDev->iDevUsers++;
        return 0;
    }

    pstJpeDev = DrvJpeDevCreate(u32DevId);
    if (pstJpeDev == NULL)
        return E_MHAL_ERR_ILLEGAL_PARAM;
    if (DrvJpeClkInit(pstJpeDev, u32DevId))
    {
        VEN_ERR("jpe_dev get source clk failed!\n");
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    pstJpeDev->pstJpeMMACB = &g_stJpeMMACB[u32DevId];
    DrvJpeProcInit(pstJpeDev);
    CamOsGetMonotonicTime(&g_stJpeDoneStart.start[0]);
    CamOsGetMonotonicTime(&g_stJpeDoneStart.start[1]);
    DrvJpeSetDeviceHandle(u32DevId, pstJpeDev);
    *ppstDevHandle = (MHAL_VENC_DEV_HANDLE)pstJpeDev;

    return 0;
}

MS_S32 MHAL_JPE_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    JpeDev_t *pstJpeDev = (JpeDev_t *)pstDevHandle;

    if (pstJpeDev == NULL)
        return E_MHAL_ERR_NULL_PTR;
    if (DrvJpeDevDestroy(pstJpeDev))
        return 0;

    DrvJpeProcDeInit(pstJpeDev);
    DrvJpeClkDeinit(pstJpeDev);
    DrvJpeSetDeviceHandle(pstJpeDev->u32DevId, NULL);
    if (pstJpeDev->u32DevId < JPE_MAX_DEVICE_NUM)
        memset(&g_stJpeMMACB[pstJpeDev->u32DevId], 0, sizeof(EncMMACB));
    VEN_MEM_FREE(pstJpeDev);

    return 0;
}

MS_S32 MHAL_JPE_SetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_VENC_MMA_CB_t *pstVencMmaCb;
    EncMMACB           *pstMmaCb;
    JpeDev_t           *pstJpeDev = NULL;
    u32                 u32DevId  = 0;

    _JpeHandle2Dev(pstDevHandle, &pstJpeDev, &u32DevId);
    switch (eType)
    {
        case E_MHAL_VENC_CLK:
            VEN_ERR("In %s E_MHAL_VENC_CLK is not support!\n", __func__);
            break;
        case E_MHAL_VENC_MMA_CB:
            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            pstVencMmaCb    = (MHAL_VENC_MMA_CB_t *)pstParam;
            pstMmaCb        = &g_stJpeMMACB[u32DevId];
            pstMmaCb->Alloc = (void *)pstVencMmaCb->AllocMma;
            pstMmaCb->Free  = (void *)pstVencMmaCb->FreeMma;
            pstMmaCb->Map   = (void *)pstVencMmaCb->Map;
            pstMmaCb->Unmap = (void *)pstVencMmaCb->Unmap;
            pstMmaCb->Flush = (void *)pstVencMmaCb->Flush;
            break;
        case E_MHAL_VENC_HW_RESET:
        {
            MHAL_VENC_DevReset_t *pstResetPara = (MHAL_VENC_DevReset_t *)pstParam;

            if (VEN_CHECK_VERSION(pstResetPara, MHAL_VENC_DevReset_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            DrvJpeDevReset(pstJpeDev);
            pstResetPara->eResetResult = E_MHAL_VENC_RESET_SUCCEED;
            break;
        }
        case E_MHAL_VENC_DEV_BASE_ADDR:
        {
            MHAL_VENC_BaseAddr_t *pstVencBaseAddr = (MHAL_VENC_BaseAddr_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstVencBaseAddr, MHAL_VENC_BaseAddr_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstJpeDev && pstJpeDev->nRefCount)
            {
                VEN_ERR("E_MHAL_VENC_DEV_BASE_ADDR must before instance create\n");
                break;
            }
            if (pstVencBaseAddr->u64BaseAddr > JPE_BASE_ADDR_MAX)
            {
                VEN_ERR("E_MHAL_VENC_DEV_BASE_ADDR BaseAddr > 0xFFFF00000\n");
                break;
            }
            if (pstVencBaseAddr->u64BaseAddr & 0xFFFFF)
                pstVencBaseAddr->u64BaseAddr &= JPE_BASE_ADDR_MAX;
            break;
        }
        default:
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

MS_S32 MHAL_JPE_GetDevConfig(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_VENC_ParamInt_t        *pstVencInt;
    MHAL_VENC_ResolutionAlign_t *pstVencResolutionAlign;
    MHAL_VENC_ResolutionSpec_t  *pstVencResolutionSpec;
    JpeDev_t                    *pstJpeDev = NULL;
    u32                          u32DevId  = 0;

    _JpeHandle2Dev(pstDevHandle, &pstJpeDev, &u32DevId);
    switch (eType)
    {
        case E_MHAL_VENC_HW_IRQ_NUM:
            if (pstParam == NULL || pstJpeDev == NULL)
                return E_MHAL_ERR_NULL_PTR;
            pstVencInt = (MHAL_VENC_ParamInt_t *)pstParam;
            if (VEN_CHECK_VERSION(pstVencInt, MHAL_VENC_ParamInt_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstVencInt->u32Val = pstJpeDev->uIrqNum;
            break;
        case E_MHAL_VENC_HW_CMDQ_BUF_LEN:
            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            pstVencInt = (MHAL_VENC_ParamInt_t *)pstParam;
            if (VEN_CHECK_VERSION(pstVencInt, MHAL_VENC_ParamInt_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstVencInt->u32Val = JPE_CMDQ_BUF_LEN;
            break;
        case E_MHAL_VENC_HW_RESOLUTION_ALIGN:
            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            pstVencResolutionAlign = (MHAL_VENC_ResolutionAlign_t *)pstParam;
            if (VEN_CHECK_VERSION(pstVencResolutionAlign, MHAL_VENC_ResolutionAlign_t, 2))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            memset(pstVencResolutionAlign, 0, sizeof(MHAL_VENC_ResolutionAlign_t));
            pstVencResolutionAlign->u32AlignW     = JPE_ALIGN_WIDTH;
            pstVencResolutionAlign->u32AlignH     = JPE_ALIGN_HEIGHT;
            pstVencResolutionAlign->u32AlignCropX = JPE_ALIGN_CROP_X;
            pstVencResolutionAlign->u32AlignCropY = JPE_ALIGN_CROP_Y;
            pstVencResolutionAlign->u32AlignCropW = JPE_ALIGN_WIDTH;
            pstVencResolutionAlign->u32AlignCropH = JPE_ALIGN_HEIGHT;
            pstVencResolutionAlign->u32AlignBufW  = JPE_ALIGN_BUF_WIDTH;
            pstVencResolutionAlign->u32AlignBufH  = JPE_ALIGN_BUF_HEIGHT;
            pstVencResolutionAlign->tInputNormal.u32AlignBufW           = JPE_ALIGN_BUF_WIDTH;
            pstVencResolutionAlign->tInputNormal.u32AlignBufH           = JPE_ALIGN_BUF_HEIGHT;
            pstVencResolutionAlign->tInputNormal422.u32AlignBufW        = JPE_ALIGN_BUF_WIDTH;
            pstVencResolutionAlign->tInputNormal422.u32AlignBufH        = JPE_ALIGN_BUF_HEIGHT;
            pstVencResolutionAlign->tInputRing.u32AlignBufW             = JPE_ALIGN_BUF_WIDTH;
            pstVencResolutionAlign->tInputRing.u32AlignBufH             = JPE_ALIGN_BUF_HEIGHT;
            pstVencResolutionAlign->tInputRing.u16AlignRingBufHeight    = JPE_ALIGN_BUF_HEIGHT;
            pstVencResolutionAlign->tInputIMI.u32AlignBufW              = JPE_ALIGN_BUF_WIDTH;
            pstVencResolutionAlign->tInputIMI.u32AlignBufH              = JPE_ALIGN_BUF_HEIGHT;
            pstVencResolutionAlign->tInputIMI.u16AlignRingBufHeight     = JPE_ALIGN_BUF_HEIGHT;
            pstVencResolutionAlign->tInputRing422.u32AlignBufW          = JPE_ALIGN_BUF_WIDTH;
            pstVencResolutionAlign->tInputRing422.u32AlignBufH          = JPE_ALIGN_BUF_HEIGHT;
            pstVencResolutionAlign->tInputRing422.u16AlignRingBufHeight = JPE_ALIGN_BUF_HEIGHT;
            pstVencResolutionAlign->tInputIMI422.u32AlignBufW           = JPE_ALIGN_BUF_WIDTH;
            pstVencResolutionAlign->tInputIMI422.u32AlignBufH           = JPE_ALIGN_BUF_HEIGHT;
            pstVencResolutionAlign->tInputIMI422.u16AlignRingBufHeight  = JPE_ALIGN_BUF_HEIGHT;
            break;
        case E_MHAL_VENC_HW_RESOLUTION_SPEC:
            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            pstVencResolutionSpec = (MHAL_VENC_ResolutionSpec_t *)pstParam;
            if (VEN_CHECK_VERSION(pstVencResolutionSpec, MHAL_VENC_ResolutionSpec_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            memset(pstVencResolutionSpec, 0, sizeof(MHAL_VENC_ResolutionSpec_t));
            pstVencResolutionSpec->u32MinWidth  = JPE_MIN_WIDTH;
            pstVencResolutionSpec->u32MinHeight = JPE_MIN_HEIGHT;
            pstVencResolutionSpec->u32MaxWidth  = JPE_MAX_WIDTH;
            pstVencResolutionSpec->u32MaxPixel  = JPE_MAX_PIXEL;
            break;
        case E_MHAL_VENC_CLK:
            VEN_ERR("In %s E_MHAL_VENC_CLK is not support!\n", __func__);
            break;
        case E_MHAL_VENC_EXTRA_CAPABILITY:
        {
            MHAL_VENC_EXTRA_CAPABILITY_t *pstVencExtraCapability = (MHAL_VENC_EXTRA_CAPABILITY_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstVencExtraCapability, MHAL_VENC_EXTRA_CAPABILITY_t, 7))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            memset(pstVencExtraCapability, 0, sizeof(MHAL_VENC_EXTRA_CAPABILITY_t));
            pstVencExtraCapability->bExternalRingSupport    = 1;
            pstVencExtraCapability->bImiSupport             = 1;
            pstVencExtraCapability->u32ImiMaxWidth420       = JPE_IMI_MAX_WIDTH;
            pstVencExtraCapability->u32ImiMaxWidth422       = JPE_IMI_MAX_WIDTH;
            pstVencExtraCapability->u8MaxCountPerChn        = g_s32PerCtxFireNum;
            pstVencExtraCapability->u8MaxCountPerDev        = g_s32PerDevFireNum;
            pstVencExtraCapability->u8MaxChannelNumPerDev   = 64;
            pstVencExtraCapability->bParallelChannelInqueue = g_u16ParallelChnInq;
            pstVencExtraCapability->u32MaxDeviceNum         = JPE_MAX_DEVICE_NUM;
            pstVencExtraCapability->bInputCompressSupport   = 1;
            pstVencExtraCapability->bGopSupport             = 1;
            pstVencExtraCapability->eGopFmt                 = E_MHAL_VENC_GOP_FMT_FORCE_422;
            pstVencExtraCapability->bBspRingSupport         = 1;
            break;
        }
        case E_MHAL_VENC_DEV_SUPPORT:
        {
            MHAL_VENC_DevSupport_t *pstVencDevSupport = (MHAL_VENC_DevSupport_t *)pstParam;

            if (pstParam == NULL)
                return E_MHAL_ERR_NULL_PTR;
            if (VEN_CHECK_VERSION(pstVencDevSupport, MHAL_VENC_DevSupport_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            pstVencDevSupport->bDevSupport = 1;
            break;
        }
        default:
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    return 0;
}

MS_S32 MHAL_JPE_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle)
{
    JpeDev_t *pstJpeDev = (JpeDev_t *)pstDevHandle;
    JpeCtx_t *pstJpeCtx;

    if (pstJpeDev == NULL)
        return E_MHAL_ERR_NULL_PTR;

    pstJpeCtx = DrvJpeCtxAcquire(pstJpeDev);
    if (pstJpeCtx == NULL)
    {
        VEN_ERR("%s:%d DrvJpeCtxAcquire Fail\n", __FUNCTION__, 674);
        goto ERROR;
    }
    pstJpeDev->nRefCount++;
    *ppstInstHandle = (MHAL_VENC_INST_HANDLE)pstJpeCtx;

    return 0;

ERROR:
    DrvJpeCtxRelease(pstJpeCtx);
    VEN_ERR("%s:%d\n", __FUNCTION__, 686);
    return E_MHAL_ERR_BUSY;
}

MS_S32 MHAL_JPE_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    JpeCtx_t *pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    JpeDev_t *pstJpeDev;

    if (pstJpeCtx == NULL)
        return -1;
    pstJpeDev = pstJpeCtx->pJpeDev;
    if (DrvJpeCtxRelease(pstJpeCtx))
        return -1;
    pstJpeDev->nRefCount--;

    return 0;
}

static inline void _JpeSetUserData(JpeCtx_t *pstJpeCtx, MHAL_VENC_UserData_t *pstVencUserData)
{
    ST_JpeEncParams *pstJpeUserParams = &pstJpeCtx->stJpeEncParams[0];
    ST_JpeEncParams *pstJpeEncParams  = &pstJpeCtx->stJpeEncParams[1];

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    if (pstJpeUserParams->stUserDataParams.pUserData == NULL)
        VEN_MEM_ALLOC(pstJpeUserParams->stUserDataParams.pUserData, JPE_USER_DATA_BUF_SIZE);
    if (pstJpeEncParams->stUserDataParams.pUserData == NULL)
        VEN_MEM_ALLOC(pstJpeEncParams->stUserDataParams.pUserData, JPE_USER_DATA_BUF_SIZE);
    pstJpeUserParams->stUserDataParams.uUserDataSize = pstVencUserData->u32Len;
    memcpy(pstJpeUserParams->stUserDataParams.pUserData, pstVencUserData->pu8Data, pstVencUserData->u32Len);
    pstJpeUserParams->u32ParamsOperation |= JPE_PARAMS_USER_DATA;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
}

static inline void _JpeSetRstInterval(JpeCtx_t *pstJpeCtx, MHAL_VENC_RestartInterval_t *pstRstInterval)
{
    ST_JpeEncParams *pstJpeUserParams = &pstJpeCtx->stJpeEncParams[0];

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    pstJpeUserParams->u32RestartInterval         = 0;
    pstJpeUserParams->u32RestartIntervalRowCount = pstRstInterval->u32RestartIntervalRowCount;
    pstJpeUserParams->u8RstIrqEnable             = pstRstInterval->bRstIrqEnable;
    pstJpeUserParams->u32ParamsOperation |= JPE_PARAMS_RST_INTERVAL;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
}

static inline s32 _JpeSetRc(JpeCtx_t *pstJpeCtx, MHAL_VENC_RcInfo_t *pstRcInfo)
{
    ST_JpeEncParams *pstJpeUserParams = &pstJpeCtx->stJpeEncParams[0];
    ST_JpeRcParams  *pstRcParams      = &pstJpeUserParams->stJpeRcParams;
    int              i;
    s32              s32Ret = 0;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_JPEGFIXQP)
    {
        pstRcParams->eRCMod = JPE_RCMOD_CQP;
        if (pstRcInfo->stAttrMJPGFixQp.u32Qfactor > 100)
        {
            VEN_ERR("Qf need [%d,%d], set qfactor 75 as default\n", 1, 100);
            pstRcParams->u8QFactor = 75;
        }
        else
        {
            pstRcParams->u8QFactor = pstRcInfo->stAttrMJPGFixQp.u32Qfactor;
        }
        for (i = 0; i < 64; i++)
            pstRcParams->u8YQTable[i] = pstRcInfo->stAttrMJPGFixQp.u8YQt[i];
        for (i = 0; i < 64; i++)
            pstRcParams->u8CQTable[i] = pstRcInfo->stAttrMJPGFixQp.u8CbCrQt[i];
        pstRcParams->u32FrmRateNum = pstRcInfo->stAttrMJPGFixQp.u32SrcFrmRateNum;
        pstRcParams->u32FrmRateDen = pstRcInfo->stAttrMJPGFixQp.u32SrcFrmRateDen;
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_JPEGCBR)
    {
        pstRcParams->eRCMod       = JPE_RCMOD_CBR;
        pstRcParams->u8MaxQFactor = pstRcInfo->stAttrMJPGCbr.u32MaxQfactor;
        if (pstRcParams->u8MaxQFactor == 0 || pstRcParams->u8MaxQFactor > 100
            || pstRcParams->u8MaxQFactor < pstRcParams->u8MinQFactor)
            pstRcParams->u8MaxQFactor = 100;
        pstRcParams->u8MinQFactor = pstRcInfo->stAttrMJPGCbr.u32MinQfactor;
        if (pstRcParams->u8MinQFactor == 0 || pstRcParams->u8MinQFactor > 100
            || pstRcParams->u8MaxQFactor < pstRcParams->u8MinQFactor)
            pstRcParams->u8MinQFactor = 1;
        pstRcParams->u32FrmRateNum = pstRcInfo->stAttrMJPGCbr.u32SrcFrmRateNum;
        pstRcParams->u32FrmRateDen = pstRcInfo->stAttrMJPGCbr.u32SrcFrmRateDen;
        pstRcParams->u32BitRate    = pstRcInfo->stAttrMJPGCbr.u32BitRate;
        for (i = 0; i < 64; i++)
            pstRcParams->u8YQTable[i] = pstRcInfo->stAttrMJPGCbr.u8YQt[i];
        for (i = 0; i < 64; i++)
            pstRcParams->u8CQTable[i] = pstRcInfo->stAttrMJPGCbr.u8CbCrQt[i];
    }
    else if (pstRcInfo->eRcMode == E_MHAL_VENC_RC_MODE_JPEGVBR)
    {
        pstRcParams->eRCMod       = JPE_RCMOD_VBR;
        pstRcParams->u8MaxQFactor = pstRcInfo->stAttrMJPGVbr.u32MaxQfactor;
        if (pstRcParams->u8MaxQFactor == 0 || pstRcParams->u8MaxQFactor > 100
            || pstRcParams->u8MaxQFactor < pstRcParams->u8MinQFactor)
            pstRcParams->u8MaxQFactor = 100;
        pstRcParams->u8MinQFactor = pstRcInfo->stAttrMJPGVbr.u32MinQfactor;
        if (pstRcParams->u8MinQFactor == 0 || pstRcParams->u8MinQFactor > 100
            || pstRcParams->u8MaxQFactor < pstRcParams->u8MinQFactor)
            pstRcParams->u8MinQFactor = 1;
        pstRcParams->u32BitRate  = pstRcInfo->stAttrMJPGVbr.u32MaxBitRate ? pstRcInfo->stAttrMJPGVbr.u32MaxBitRate : 1000000;
        pstRcParams->s32ChangPos = (pstRcInfo->stAttrMJPGVbr.s32ChangePos <= 0 || pstRcInfo->stAttrMJPGVbr.s32ChangePos >= 100)
                                       ? 80
                                       : pstRcInfo->stAttrMJPGVbr.s32ChangePos;
        pstRcParams->u32FrmRateNum = pstRcInfo->stAttrMJPGVbr.u32SrcFrmRateNum;
        pstRcParams->u32FrmRateDen = pstRcInfo->stAttrMJPGVbr.u32SrcFrmRateDen;
        for (i = 0; i < 64; i++)
            pstRcParams->u8YQTable[i] = pstRcInfo->stAttrMJPGVbr.u8YQt[i];
        for (i = 0; i < 64; i++)
            pstRcParams->u8CQTable[i] = pstRcInfo->stAttrMJPGVbr.u8CbCrQt[i];
    }
    pstJpeUserParams->u32ParamsOperation |= JPE_PARAMS_RC;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);

    return s32Ret;
}

static inline void _JpeGetRc(JpeCtx_t *pstJpeCtx, MHAL_VENC_RcInfo_t *pstJpeRcInfo)
{
    ST_JpeEncParams *pstJpeUserParams = &pstJpeCtx->stJpeEncParams[0];
    int              i;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    if (pstJpeUserParams->stJpeRcParams.eRCMod == JPE_RCMOD_CQP)
    {
        pstJpeRcInfo->eRcMode                    = E_MHAL_VENC_RC_MODE_JPEGFIXQP;
        pstJpeRcInfo->stAttrMJPGFixQp.u32Qfactor = pstJpeUserParams->stJpeRcParams.u8QFactor;
        for (i = 0; i < 64; i++)
            pstJpeRcInfo->stAttrMJPGFixQp.u8YQt[i] = pstJpeUserParams->stJpeRcParams.u8YQTable[i];
        for (i = 0; i < 64; i++)
            pstJpeRcInfo->stAttrMJPGFixQp.u8CbCrQt[i] = pstJpeUserParams->stJpeRcParams.u8CQTable[i];
        pstJpeRcInfo->stAttrMJPGFixQp.u32SrcFrmRateNum = pstJpeUserParams->stJpeRcParams.u32FrmRateNum;
        pstJpeRcInfo->stAttrMJPGFixQp.u32SrcFrmRateDen = pstJpeUserParams->stJpeRcParams.u32FrmRateDen;
    }
    else if (pstJpeUserParams->stJpeRcParams.eRCMod == JPE_RCMOD_CBR)
    {
        pstJpeRcInfo->eRcMode                        = E_MHAL_VENC_RC_MODE_JPEGCBR;
        pstJpeRcInfo->stAttrMJPGCbr.u32MaxQfactor    = pstJpeUserParams->stJpeRcParams.u8MaxQFactor;
        pstJpeRcInfo->stAttrMJPGCbr.u32MinQfactor    = pstJpeUserParams->stJpeRcParams.u8MinQFactor;
        pstJpeRcInfo->stAttrMJPGCbr.u32SrcFrmRateNum = pstJpeUserParams->stJpeRcParams.u32FrmRateNum;
        pstJpeRcInfo->stAttrMJPGCbr.u32SrcFrmRateDen = pstJpeUserParams->stJpeRcParams.u32FrmRateDen;
        pstJpeRcInfo->stAttrMJPGCbr.u32BitRate       = pstJpeUserParams->stJpeRcParams.u32BitRate;
        for (i = 0; i < 64; i++)
            pstJpeRcInfo->stAttrMJPGCbr.u8YQt[i] = pstJpeUserParams->stJpeRcParams.u8YQTable[i];
        for (i = 0; i < 64; i++)
            pstJpeRcInfo->stAttrMJPGCbr.u8CbCrQt[i] = pstJpeUserParams->stJpeRcParams.u8CQTable[i];
    }
    else if (pstJpeUserParams->stJpeRcParams.eRCMod == JPE_RCMOD_VBR)
    {
        pstJpeRcInfo->eRcMode                        = E_MHAL_VENC_RC_MODE_JPEGVBR;
        pstJpeRcInfo->stAttrMJPGVbr.u32MaxQfactor    = pstJpeUserParams->stJpeRcParams.u8MaxQFactor;
        pstJpeRcInfo->stAttrMJPGVbr.u32MinQfactor    = pstJpeUserParams->stJpeRcParams.u8MinQFactor;
        pstJpeRcInfo->stAttrMJPGVbr.u32SrcFrmRateNum = pstJpeUserParams->stJpeRcParams.u32FrmRateNum;
        pstJpeRcInfo->stAttrMJPGVbr.u32SrcFrmRateDen = pstJpeUserParams->stJpeRcParams.u32FrmRateDen;
        pstJpeRcInfo->stAttrMJPGVbr.u32MaxBitRate    = pstJpeUserParams->stJpeRcParams.u32BitRate;
        pstJpeRcInfo->stAttrMJPGVbr.s32ChangePos     = pstJpeUserParams->stJpeRcParams.s32ChangPos;
        for (i = 0; i < 64; i++)
            pstJpeRcInfo->stAttrMJPGVbr.u8YQt[i] = pstJpeUserParams->stJpeRcParams.u8YQTable[i];
        for (i = 0; i < 64; i++)
            pstJpeRcInfo->stAttrMJPGVbr.u8CbCrQt[i] = pstJpeUserParams->stJpeRcParams.u8CQTable[i];
    }
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
}

static inline s32 _JpeSetResolution(JpeCtx_t *pstJpeCtx, MHAL_VENC_Resoluton_t *pstVEncRes)
{
    ST_JpeEncParams        *pstJpeUserParams    = &pstJpeCtx->stJpeEncParams[0];
    ST_JpeResolutionParams *pstResolutionParams = &pstJpeUserParams->stJpeResolutionParams;
    s32                     s32Ret              = 0;

    if (pstVEncRes->u32Width % JPE_ALIGN_WIDTH || pstVEncRes->u32Height % JPE_ALIGN_HEIGHT)
    {
        VEN_ERR("width(%d) need %dx and height(%d) need %dx\n", pstVEncRes->u32Width, JPE_ALIGN_WIDTH, pstVEncRes->u32Height,
                JPE_ALIGN_HEIGHT);
        return -1;
    }
    if (pstVEncRes->u32Width < JPE_MIN_WIDTH || pstVEncRes->u32Width > JPE_MAX_WIDTH || pstVEncRes->u32Height < JPE_MIN_HEIGHT
        || pstVEncRes->u32Width * pstVEncRes->u32Height > JPE_MAX_PIXEL)
    {
        VEN_ERR("Res(%dx%d) not support min(%d, %d)max width:%d max_pixel:%d\n", pstVEncRes->u32Width, pstVEncRes->u32Height,
                JPE_MIN_WIDTH, JPE_MIN_HEIGHT, JPE_MAX_WIDTH, JPE_MAX_PIXEL);
        return -1;
    }

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    if (pstResolutionParams->u32Width != pstVEncRes->u32Width || pstResolutionParams->u32Height != pstVEncRes->u32Height
        || (pstResolutionParams->u32CropW == 0 && pstResolutionParams->u32CropH == 0 && pstResolutionParams->u32CropOffsetX == 0
            && pstResolutionParams->u32CropOffsetY == 0))
    {
        pstResolutionParams->u32CropW       = pstVEncRes->u32Width;
        pstResolutionParams->u32CropH       = pstVEncRes->u32Height;
        pstResolutionParams->u32CropOffsetX = 0;
        pstResolutionParams->u32CropOffsetY = 0;
    }
    pstResolutionParams->u32Width  = pstVEncRes->u32Width;
    pstResolutionParams->u32Height = pstVEncRes->u32Height;
    switch (pstVEncRes->eFmt)
    {
        case E_MHAL_VENC_FMT_NV12:
            pstResolutionParams->eRawFormat = JPE_RAW_NV12;
            break;
        case E_MHAL_VENC_FMT_NV21:
            pstResolutionParams->eRawFormat = JPE_RAW_NV21;
            break;
        case E_MHAL_VENC_FMT_YUYV:
            pstResolutionParams->eRawFormat = JPE_RAW_YUYV;
            break;
        case E_MHAL_VENC_FMT_YVYU:
            pstResolutionParams->eRawFormat = JPE_RAW_YVYU;
            break;
        default:
            s32Ret = -1;
            break;
    }
    pstJpeUserParams->u32ParamsOperation |= JPE_PARAMS_RESOLUTION;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);

    return s32Ret;
}

static inline s32 _JpeSetCrop(JpeCtx_t *pstJpeCtx, MHAL_VENC_CropCfg_t *pstVencCrop)
{
    s32                     s32Ret              = 0;
    ST_JpeEncParams        *pstJpeUserParams    = &pstJpeCtx->stJpeEncParams[0];
    ST_JpeResolutionParams *pstResolutionParams = &pstJpeUserParams->stJpeResolutionParams;

    if (pstVencCrop->stRect.u32W == 0 || pstVencCrop->stRect.u32H == 0
        || pstVencCrop->stRect.u32X + pstVencCrop->stRect.u32W > pstResolutionParams->u32Width
        || pstVencCrop->stRect.u32Y + pstVencCrop->stRect.u32H > pstResolutionParams->u32Height
        || pstVencCrop->stRect.u32W % JPE_ALIGN_WIDTH || pstVencCrop->stRect.u32H % JPE_ALIGN_HEIGHT
        || pstVencCrop->stRect.u32X % JPE_ALIGN_CROP_X || pstVencCrop->stRect.u32Y % JPE_ALIGN_CROP_Y)
    {
        VEN_ERR("Crop(w:%d,h:%d,x:%d,y:%d) not support, need w:%dx,h:%dx,x:%dx,y:%dx \n", pstVencCrop->stRect.u32W,
                pstVencCrop->stRect.u32H, pstVencCrop->stRect.u32X, pstVencCrop->stRect.u32Y, JPE_ALIGN_WIDTH, JPE_ALIGN_HEIGHT,
                JPE_ALIGN_CROP_X, JPE_ALIGN_CROP_Y);
        return -1;
    }
    if (pstVencCrop->stRect.u32W < JPE_MIN_WIDTH || pstVencCrop->stRect.u32W > JPE_MAX_WIDTH
        || pstVencCrop->stRect.u32H < JPE_MIN_HEIGHT || pstVencCrop->stRect.u32W * pstVencCrop->stRect.u32H > JPE_MAX_PIXEL)
    {
        VEN_ERR("Crop(%dx%d) not support min(%d, %d)max width:%d max_pixel:%d\n", pstVencCrop->stRect.u32W,
                pstVencCrop->stRect.u32H, JPE_MIN_WIDTH, JPE_MIN_HEIGHT, JPE_MAX_WIDTH, JPE_MAX_PIXEL);
        return -1;
    }
    if (pstJpeUserParams->u8CompressEnable == 1
        && (pstVencCrop->stRect.u32W % JPE_COMPRESS_ALIGN || pstVencCrop->stRect.u32H % JPE_COMPRESS_ALIGN
            || pstVencCrop->stRect.u32X % JPE_COMPRESS_ALIGN || pstVencCrop->stRect.u32Y % JPE_COMPRESS_ALIGN))
        return s32Ret;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    pstResolutionParams->u32CropW       = pstVencCrop->stRect.u32W;
    pstResolutionParams->u32CropH       = pstVencCrop->stRect.u32H;
    pstResolutionParams->u32CropOffsetX = pstVencCrop->stRect.u32X;
    pstResolutionParams->u32CropOffsetY = pstVencCrop->stRect.u32Y;
    pstJpeUserParams->u32ParamsOperation |= JPE_PARAMS_RESOLUTION;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);

    return s32Ret;
}

static inline s32 _JpeSetInputCompress(JpeCtx_t *pstJpeCtx, MHAL_VENC_CompressMode_t *pstCompressMode)
{
    s32                     s32Ret              = 0;
    ST_JpeEncParams        *pstJpeUserParams    = &pstJpeCtx->stJpeEncParams[0];
    ST_JpeResolutionParams *pstResolutionParams = &pstJpeUserParams->stJpeResolutionParams;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    if (pstJpeCtx->u8StreamOn)
    {
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return -1;
    }
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    if (pstCompressMode->eCompressMode == E_MHAL_COMPRESS_MODE_NONE)
    {
        pstJpeUserParams->u8CompressEnable = 0;
    }
    else if (pstCompressMode->eCompressMode == E_MHAL_COMPRESS_MODE_TO_6BIT)
    {
        pstJpeUserParams->u8CompressEnable = 1;
        if ((pstResolutionParams->u32Width != pstResolutionParams->u32CropW
             || pstResolutionParams->u32Height != pstResolutionParams->u32CropH)
            && (pstResolutionParams->u32CropW % JPE_COMPRESS_ALIGN || pstResolutionParams->u32CropH % JPE_COMPRESS_ALIGN
                || pstResolutionParams->u32CropOffsetX % JPE_COMPRESS_ALIGN
                || pstResolutionParams->u32CropOffsetY % JPE_COMPRESS_ALIGN))
        {
            pstResolutionParams->u32CropW       = pstResolutionParams->u32Width;
            pstResolutionParams->u32CropH       = pstResolutionParams->u32Height;
            pstResolutionParams->u32CropOffsetX = 0;
            pstResolutionParams->u32CropOffsetY = 0;
            pstJpeUserParams->u32ParamsOperation |= JPE_PARAMS_RESOLUTION;
        }
    }
    pstJpeUserParams->u32ParamsOperation |= JPE_PARAMS_COMPRESS;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);

    return s32Ret;
}

MS_S32 MHAL_JPE_SetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    JpeCtx_t        *pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    ST_JpeEncParams *pstJpeParams;

    if (pstJpeCtx == NULL)
    {
        VEN_ERR("In %s parameter pJpeCtx is null! err = %x\n", __func__, E_MHAL_ERR_NULL_PTR);
        return E_MHAL_ERR_NULL_PTR;
    }
    pstJpeParams = &pstJpeCtx->stJpeEncParams[0];

    switch (eType)
    {
        case E_MHAL_VENC_IDX_STREAM_ON:
        {
            ST_JpeBuffer             stInternalBuf;
            ST_JpeBuffer             stOutputEsRingBuf;
            MHAL_VENC_InternalBuf_t *pstVEncBuf = (MHAL_VENC_InternalBuf_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVEncBuf, MHAL_VENC_InternalBuf_t, 2))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            memset(&stInternalBuf, 0, sizeof(ST_JpeBuffer));
            memset(&stOutputEsRingBuf, 0, sizeof(ST_JpeBuffer));
            if (pstVEncBuf->pIntrAlVirBuf == NULL)
            {
                VEN_ERR("%s, stream on without AlBuf\n", __func__);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            stInternalBuf.pVirAddr = pstVEncBuf->pIntrAlVirBuf;
            stInternalBuf.uMiuAddr = pstVEncBuf->phyIntrAlPhyBuf;
            stInternalBuf.uBufSize = pstVEncBuf->u32IntrAlBufSize;
            if (pstVEncBuf->stOutputEsRringBuf.u64phyAddress)
            {
                if (pstVEncBuf->stOutputEsRringBuf.u32Size <= JPE_ES_RING_MIN_SIZE)
                {
                    VEN_ERR("%s, stream on  output bsp ring buf size=0x%x isn't enough\n", __func__,
                            pstVEncBuf->stOutputEsRringBuf.u32Size);
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                }
                stOutputEsRingBuf.pVirAddr = pstVEncBuf->stOutputEsRringBuf.pVirtualAddress;
                stOutputEsRingBuf.uMiuAddr = pstVEncBuf->stOutputEsRringBuf.u64phyAddress;
                stOutputEsRingBuf.uBufSize = pstVEncBuf->stOutputEsRringBuf.u32Size;
            }
            if (DrvJpeCtxStreamOn(pstJpeCtx, 1, &stInternalBuf, &stOutputEsRingBuf) == -1)
                return E_MHAL_ERR_BUSY;
            break;
        }
        case E_MHAL_VENC_IDX_STREAM_OFF:
            if (DrvJpeCtxStreamOn(pstJpeCtx, 0, NULL, NULL) == -1)
                return E_MHAL_ERR_BUSY;
            break;
        case E_MHAL_VENC_PARTIAL_NOTIFY:
            break;
        case E_MHAL_VENC_JPEG_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pstVEncRes = (MHAL_VENC_Resoluton_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVEncRes, MHAL_VENC_Resoluton_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (_JpeSetResolution(pstJpeCtx, pstVEncRes))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            break;
        }
        case E_MHAL_VENC_JPEG_CROP:
        {
            MHAL_VENC_CropCfg_t *pstVencCrop = (MHAL_VENC_CropCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencCrop, MHAL_VENC_CropCfg_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (_JpeSetCrop(pstJpeCtx, pstVencCrop))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            break;
        }
        case E_MHAL_VENC_JPEG_RC:
        {
            MHAL_VENC_RcInfo_t *pVencRcInfo = (MHAL_VENC_RcInfo_t *)pstParam;

            if (VEN_CHECK_VERSION(pVencRcInfo, MHAL_VENC_RcInfo_t, 3))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (_JpeSetRc(pstJpeCtx, pVencRcInfo))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            break;
        }
        case E_MHAL_VENC_JPEG_RESTART_INTERVAL:
        {
            MHAL_VENC_RestartInterval_t *pstVencRestartInterval = (MHAL_VENC_RestartInterval_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencRestartInterval, MHAL_VENC_RestartInterval_t, 2))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            _JpeSetRstInterval(pstJpeCtx, pstVencRestartInterval);
            break;
        }
        case E_MHAL_VENC_FRAME_CFG:
        {
            MHAL_VENC_FrameCfg_t *pstVencFrameCfg = (MHAL_VENC_FrameCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencFrameCfg, MHAL_VENC_FrameCfg_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            CamOsMutexLock(&pstJpeCtx->stParamsMutex);
            pstJpeParams->stJpeFrameCfgParams.iQfOffset   = pstVencFrameCfg->s8QpOffset;
            pstJpeParams->stJpeFrameCfgParams.uFrmSizeThr = (pstVencFrameCfg->u32IFrmSizeThr % 16) ? 0 : pstVencFrameCfg->u32IFrmSizeThr;
            pstJpeParams->u32ParamsOperation |= JPE_PARAMS_FRAME_CFG;
            CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
            break;
        }
        case E_MHAL_VENC_JPEG_HEADER_REMOVE:
        {
            MHAL_VENC_JpeHeaderRemove_t *pstHeaderRemove = (MHAL_VENC_JpeHeaderRemove_t *)pstParam;

            if (VEN_CHECK_VERSION(pstHeaderRemove, MHAL_VENC_JpeHeaderRemove_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            CamOsMutexLock(&pstJpeCtx->stParamsMutex);
            pstJpeParams->u8HeaderRemove = pstHeaderRemove->bEnable;
            pstJpeParams->u32ParamsOperation |= JPE_PARAMS_HEADER_REMOVE;
            CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
            break;
        }
        case E_MHAL_VENC_FLUSH_FUNC:
        {
            MHAL_VENC_FlushCacheCfg_t *pstVencFlushCacheCfg = (MHAL_VENC_FlushCacheCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencFlushCacheCfg, MHAL_VENC_FlushCacheCfg_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            CamOsMutexLock(&pstJpeCtx->stParamsMutex);
            pstJpeParams->pJpeFlushFunc = (void *)pstVencFlushCacheCfg->pFlushCacheCb;
            pstJpeParams->u32ParamsOperation |= JPE_PARAMS_FLUSH_FUNC;
            CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
            break;
        }
        case E_MHAL_VENC_JPEG_USER_DATA:
        {
            MHAL_VENC_UserData_t *pstVencUserData = (MHAL_VENC_UserData_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencUserData, MHAL_VENC_UserData_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (pstVencUserData->u32Len == 0 || pstVencUserData->u32Len > JPE_USER_DATA_MAX_LEN || pstVencUserData->pu8Data == NULL)
            {
                VEN_ERR("invalid input buffer:%p len:%d Range[1, 1024]\n", pstVencUserData->pu8Data, pstVencUserData->u32Len);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            _JpeSetUserData(pstJpeCtx, pstVencUserData);
            break;
        }
        case E_MHAL_VENC_INPUT_COMPRESS:
        {
            MHAL_VENC_CompressMode_t *pstCompressMode = (MHAL_VENC_CompressMode_t *)pstParam;

            if (VEN_CHECK_VERSION(pstCompressMode, MHAL_VENC_CompressMode_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            if (_JpeSetInputCompress(pstJpeCtx, pstCompressMode))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            break;
        }
        default:
            if (eType > E_MHAL_VENC_IDX && eType < E_MHAL_VENC_IDX_MAX)
                break;
            VEN_ERR("In %s command 0x%x is not support!\n", __func__, eType);
            return E_MHAL_ERR_NOT_SUPPORT;
    }

    return 0;
}

MS_S32 MHAL_JPE_ReleaseFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_Buffer_t *pstBuffer)
{
    JpeCtx_t *pstJpeCtx = (JpeCtx_t *)pstInstHandle;

    if (pstJpeCtx == NULL || pstBuffer == NULL)
        return E_MHAL_ERR_NULL_PTR;

    return DrvJpeCtxUpdateBspRingReadPtr(pstJpeCtx, pstBuffer->u64phyAddress, pstBuffer->u32Size) ? -1 : 0;
}

MS_S32 MHAL_JPE_GetParam(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MHAL_ErrCode_e   eError    = 0;
    JpeCtx_t        *pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    ST_JpeEncParams *pstJpeParams;

    if (pstJpeCtx == NULL)
        return E_MHAL_ERR_NULL_PTR;
    pstJpeParams = &pstJpeCtx->stJpeEncParams[0];

    switch (eType)
    {
        case E_MHAL_VENC_PARTIAL_NOTIFY:
            break;
        case E_MHAL_VENC_JPEG_RESOLUTION:
        {
            MHAL_VENC_Resoluton_t *pstVencRes = (MHAL_VENC_Resoluton_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencRes, MHAL_VENC_Resoluton_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            CamOsMutexLock(&pstJpeCtx->stParamsMutex);
            pstVencRes->u32Width  = pstJpeParams->stJpeResolutionParams.u32Width;
            pstVencRes->u32Height = pstJpeParams->stJpeResolutionParams.u32Height;
            switch (pstJpeParams->stJpeResolutionParams.eRawFormat)
            {
                case JPE_RAW_NV12:
                    pstVencRes->eFmt = E_MHAL_VENC_FMT_NV12;
                    break;
                case JPE_RAW_NV21:
                    pstVencRes->eFmt = E_MHAL_VENC_FMT_NV21;
                    break;
                case JPE_RAW_YUYV:
                    pstVencRes->eFmt = E_MHAL_VENC_FMT_YUYV;
                    break;
                case JPE_RAW_YVYU:
                    pstVencRes->eFmt = E_MHAL_VENC_FMT_YVYU;
                    break;
                default:
                    eError = E_MHAL_ERR_ILLEGAL_PARAM;
                    break;
            }
            CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
            break;
        }
        case E_MHAL_VENC_JPEG_CROP:
        {
            MHAL_VENC_CropCfg_t *pstVencCropCfg = (MHAL_VENC_CropCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencCropCfg, MHAL_VENC_CropCfg_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            CamOsMutexLock(&pstJpeCtx->stParamsMutex);
            pstVencCropCfg->stRect.u32X = pstJpeParams->stJpeResolutionParams.u32CropOffsetX;
            pstVencCropCfg->stRect.u32Y = pstJpeParams->stJpeResolutionParams.u32CropOffsetY;
            pstVencCropCfg->stRect.u32W = pstJpeParams->stJpeResolutionParams.u32CropW;
            pstVencCropCfg->stRect.u32H = pstJpeParams->stJpeResolutionParams.u32CropH;
            CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
            break;
        }
        case E_MHAL_VENC_JPEG_RC:
        {
            MHAL_VENC_RcInfo_t *pstJpeRcInfo = (MHAL_VENC_RcInfo_t *)pstParam;

            if (VEN_CHECK_VERSION(pstJpeRcInfo, MHAL_VENC_RcInfo_t, 3))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            _JpeGetRc(pstJpeCtx, pstJpeRcInfo);
            break;
        }
        case E_MHAL_VENC_FRAME_CFG:
        {
            MHAL_VENC_FrameCfg_t *pstVencFrameCfg = (MHAL_VENC_FrameCfg_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencFrameCfg, MHAL_VENC_FrameCfg_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            CamOsMutexLock(&pstJpeCtx->stParamsMutex);
            pstVencFrameCfg->s8QpOffset     = pstJpeParams->stJpeFrameCfgParams.iQfOffset;
            pstVencFrameCfg->u32IFrmSizeThr = pstJpeParams->stJpeFrameCfgParams.uFrmSizeThr;
            pstVencFrameCfg->u32PFrmSizeThr = 0;
            CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
            break;
        }
        case E_MHAL_VENC_JPEG_RESTART_INTERVAL:
        {
            MHAL_VENC_RestartInterval_t *pstVencRestartInterval = (MHAL_VENC_RestartInterval_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencRestartInterval, MHAL_VENC_RestartInterval_t, 2))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            CamOsMutexLock(&pstJpeCtx->stParamsMutex);
            pstVencRestartInterval->u32RestartIntervalRowCount = pstJpeParams->u32RestartIntervalRowCount;
            pstVencRestartInterval->bRstIrqEnable              = pstJpeParams->u8RstIrqEnable;
            CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
            break;
        }
        case E_MHAL_VENC_JPEG_HEADER_REMOVE:
        {
            MHAL_VENC_JpeHeaderRemove_t *pstVencJpeHeader = (MHAL_VENC_JpeHeaderRemove_t *)pstParam;

            if (VEN_CHECK_VERSION(pstVencJpeHeader, MHAL_VENC_JpeHeaderRemove_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            CamOsMutexLock(&pstJpeCtx->stParamsMutex);
            pstVencJpeHeader->bEnable = pstJpeParams->u8HeaderRemove;
            CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
            break;
        }
        case E_MHAL_VENC_INPUT_COMPRESS:
        {
            MHAL_VENC_Enable_t *pstDeCompresCfg = (MHAL_VENC_Enable_t *)pstParam;

            if (VEN_CHECK_VERSION(pstDeCompresCfg, MHAL_VENC_Enable_t, 1))
                return E_MHAL_ERR_ILLEGAL_PARAM;
            CamOsMutexLock(&pstJpeCtx->stParamsMutex);
            pstDeCompresCfg->bEnable = pstJpeParams->u8CompressEnable;
            CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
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

static inline int _JpeCheckEncParams(JpeCtx_t *pstJpeCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    ST_JpeEncParams *pstParams = &pstJpeCtx->stJpeEncParams[0];
    int              s32Ret;
    u32              u32Width  = pstParams->stJpeResolutionParams.u32Width;
    u32              u32Height = pstParams->stJpeResolutionParams.u32Height;
    u32              u32Format = pstParams->stJpeResolutionParams.eRawFormat;
    u32              u32CropW  = pstParams->stJpeResolutionParams.u32CropW;
    u32              u32CropH  = pstParams->stJpeResolutionParams.u32CropH;

    switch (pstInOutBuf->eInputMode)
    {
        case E_MHAL_VENC_INPUT_NORMAL:
            if (pstInOutBuf->phyInputYUVBuf1 == 0)
            {
                VEN_ERR("JPE normal mode Input buffer is not assigned\n");
                return E_MHAL_ERR_BADADDR;
            }
            break;
        case E_MHAL_VENC_INPUT_RING:
            if (pstInOutBuf->pCmdQ == NULL)
                VEN_ERR("**********IMI/EMI mode need with CMDQ!**********\n");
            if (pstInOutBuf->phyInputYUVBuf1 == 0)
            {
                VEN_ERR("JPE RING mode Input buffer is not assigned\n");
                return E_MHAL_ERR_BADADDR;
            }
            if (u32Width != u32CropW || u32Height != u32CropH)
            {
                VEN_ERR("JPE input mod[%d] not support crop\n", pstInOutBuf->eInputMode);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            break;
        case E_MHAL_VENC_INPUT_IMI:
            if (pstInOutBuf->pCmdQ == NULL)
                VEN_ERR("**********IMI/EMI mode need with CMDQ!**********\n");
            if (u32Width != u32CropW || u32Height != u32CropH)
            {
                VEN_ERR("JPE input mod[%d] not support crop\n", pstInOutBuf->eInputMode);
                return E_MHAL_ERR_ILLEGAL_PARAM;
            }
            s32Ret = _JpeCheckDynamicSramConfig(u32Width, u32Format, pstInOutBuf->u32InputYUVBuf1Size, pstInOutBuf->u32InputYUVBuf2Size);
            if (s32Ret)
            {
                VEN_ERR("%s:%d sram size is not enough, width=%d u32Format=%d sramsize=%d.\n", __FUNCTION__, 1637, u32Width, u32Format,
                        pstInOutBuf->u32InputYUVBuf1Size + pstInOutBuf->u32InputYUVBuf2Size);
                return s32Ret;
            }
            break;
        default:
            VEN_ERR("invaild inputmod %x\n", pstInOutBuf->eInputMode);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    if (pstInOutBuf->phyOutputBuf == 0 || pstInOutBuf->u32OutputBufSize == 0 || (pstInOutBuf->phyOutputBuf & 15)
        || (pstInOutBuf->u32OutputBufSize & 15))
    {
        VEN_ERR("Invalid Jpe Output, Addr:%llx Size:%d Need 16 Align\n", pstInOutBuf->phyOutputBuf, pstInOutBuf->u32OutputBufSize);
        return E_MHAL_ERR_BADADDR;
    }

    return 0;
}

static inline void _JpeSetInOutParams(JpeCtx_t *pJpeCtx, MHAL_VENC_InOutBuf_t *pstInOutBuf,
                                      ST_JpeCtxInOutBufParams *pstJpexInOutBufParams)
{
    const u32 u32HeightAlign = 8;

    switch (pstInOutBuf->eInputMode)
    {
        case E_MHAL_VENC_INPUT_NORMAL:
            pstJpexInOutBufParams->eInputMode = VENC_INPUT_NORMAL;
            break;
        case E_MHAL_VENC_INPUT_HANDSHAKE:
            pstJpexInOutBufParams->eInputMode = VENC_INPUT_HANDSHAKE;
            break;
        case E_MHAL_VENC_INPUT_RING:
            pstJpexInOutBufParams->eInputMode = VENC_INPUT_RING;
            break;
        case E_MHAL_VENC_INPUT_IMI:
            pstJpexInOutBufParams->eInputMode = VENC_INPUT_IMI;
            break;
        case E_MHAL_VENC_INPUT_EMI:
            pstJpexInOutBufParams->eInputMode = VENC_INPUT_EMI;
            break;
    }
    pstJpexInOutBufParams->u32Pitch         = pstInOutBuf->u32InputYUVBuf1Stride;
    pstJpexInOutBufParams->u64miuYInputAddr = pstInOutBuf->phyInputYUVBuf1;
    pstJpexInOutBufParams->u64miuCInputAddr = pstInOutBuf->phyInputYUVBuf2;
    pstJpexInOutBufParams->pCmdq            = pstInOutBuf->pCmdQ;
    pstJpexInOutBufParams->u16FrameIndex    = HalVcodecMathUintClip3(0, 15, pstInOutBuf->u16FrameIdx);
    if (pstInOutBuf->u16RingBufStartline % u32HeightAlign || pstInOutBuf->u16RingBufHeight % u32HeightAlign)
        VEN_ERR("JPE input buf height need %d aligned! u16RingBufStartline:%d, u16RingBufHeight: %d. \n", u32HeightAlign,
                pstInOutBuf->u16RingBufStartline, pstInOutBuf->u16RingBufHeight);
    pstJpexInOutBufParams->u16RingStartLine        = pstInOutBuf->u16RingBufStartline;
    pstJpexInOutBufParams->u8HskEnable             = (g_s32HandshakeEnable == -1) ? pstInOutBuf->u8HskMode : g_s32HandshakeEnable;
    pstJpexInOutBufParams->u16RingHeight           = pstInOutBuf->u16RingBufHeight;
    pstJpexInOutBufParams->stJpeOutBuffer.pVirAddr = pstInOutBuf->pVirtOutputBuf;
    pstJpexInOutBufParams->stJpeOutBuffer.uMiuAddr = pstInOutBuf->phyOutputBuf;
    pstJpexInOutBufParams->stJpeOutBuffer.uBufSize = pstInOutBuf->u32OutputBufSize;
    pstJpexInOutBufParams->u32Gradient             = pstInOutBuf->u32Gradient;
}

static inline void _JpeSetEncParams(ST_JpeEncParams *pstSrcParams, ST_JpeEncParams *pstDestParams)
{
    u32 u32Operation;

    if (pstSrcParams == NULL || pstDestParams == NULL)
    {
        VEN_ERR("pstSrcParams or pstDestParams is NULL");
        return;
    }

    u32Operation = pstSrcParams->u32ParamsOperation;
    if (u32Operation & JPE_PARAMS_RESOLUTION)
        pstDestParams->stJpeResolutionParams = pstSrcParams->stJpeResolutionParams;
    if (u32Operation & JPE_PARAMS_FRAME_CFG)
        pstDestParams->stJpeFrameCfgParams = pstSrcParams->stJpeFrameCfgParams;
    if (u32Operation & JPE_PARAMS_RST_INTERVAL)
    {
        if (_JpeCheckRstInterval(pstSrcParams->u32RestartIntervalRowCount, pstDestParams->stJpeResolutionParams.u32CropH))
        {
            pstDestParams->u32RestartInterval =
                pstSrcParams->u32RestartIntervalRowCount * ((pstDestParams->stJpeResolutionParams.u32CropW + 15) >> 4);
            pstDestParams->u8RstIrqEnable = pstSrcParams->u8RstIrqEnable;
        }
        else
        {
            pstDestParams->u32RestartInterval         = 0;
            pstDestParams->u32RestartIntervalRowCount = 0;
            pstDestParams->u8RstIrqEnable             = 0;
            VEN_KERN("Restart Interval Invalid Force disbale rowCount %d %dx%d\n", pstSrcParams->u32RestartIntervalRowCount,
                     pstDestParams->stJpeResolutionParams.u32CropW, pstDestParams->stJpeResolutionParams.u32CropH);
        }
    }
    if (u32Operation & JPE_PARAMS_FLUSH_FUNC)
        pstDestParams->pJpeFlushFunc = pstSrcParams->pJpeFlushFunc;
    if (u32Operation & JPE_PARAMS_HEADER_REMOVE)
        pstDestParams->u8HeaderRemove = pstSrcParams->u8HeaderRemove;
    if (u32Operation & JPE_PARAMS_RC)
        memcpy(&pstDestParams->stJpeRcParams, &pstSrcParams->stJpeRcParams, sizeof(ST_JpeRcParams));
    if (u32Operation & JPE_PARAMS_COMPRESS)
        pstDestParams->u8CompressEnable = pstSrcParams->u8CompressEnable;
    if (u32Operation & JPE_PARAMS_USER_DATA)
    {
        if (pstSrcParams->stUserDataParams.pUserData && pstSrcParams->stUserDataParams.uUserDataSize)
        {
            if (pstDestParams->stUserDataParams.pUserData == NULL)
            {
                VEN_ERR("dest user data isn't alloc in setparams\n");
                return;
            }
            memcpy(pstDestParams->stUserDataParams.pUserData, pstSrcParams->stUserDataParams.pUserData,
                   pstSrcParams->stUserDataParams.uUserDataSize);
            pstDestParams->stUserDataParams.uUserDataSize = pstSrcParams->stUserDataParams.uUserDataSize;
        }
        else
        {
            pstDestParams->stUserDataParams.uUserDataSize = 0;
        }
    }
    pstDestParams->u32ParamsOperation = pstSrcParams->u32ParamsOperation;
    pstSrcParams->u32ParamsOperation  = 0;
}

MS_S32 MHAL_JPE_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InOutBuf_t *pstInOutBuf)
{
    JpeCtx_t                  *pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    int                        s32Ret;
    JpeDev_t                  *pstJpeDev;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInst;
    CamOsTimespec_t            stTimer;
    u64                        u64TimerNsDiff;
    int                        i;

    if (pstJpeCtx == NULL || pstInOutBuf == NULL)
    {
        VEN_ERR("no ctx handle or no input ptr\n");
        return E_MHAL_ERR_NULL_PTR;
    }
    if (VEN_CHECK_VERSION(pstInOutBuf, MHAL_VENC_InOutBuf_t, 10))
        return E_MHAL_ERR_ILLEGAL_PARAM;

    pstJpeDev = pstJpeCtx->pJpeDev;
    CamOsGetMonotonicTime(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime);
    u64TimerNsDiff = JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stUtilizationCalcEnd, &pstJpeDev->stJpeDevMonitor.stEncodeStartTime);
    for (i = 0; i < 2; i++)
        g_stJpeDoneStart.u64TotalTime[i] += u64TimerNsDiff;
    pstJpeDev->u8JpeTimeOutIrqEnable = g_s32TimeOutIrqEnable;
    pstJpeDev->u8JpeHwCycleEnable    = g_s32HwFrameCycleEnable;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    s32Ret = _JpeCheckEncParams(pstJpeCtx, pstInOutBuf);
    if (s32Ret)
    {
        CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
        return s32Ret;
    }
    _JpeSetInOutParams(pstJpeCtx, pstInOutBuf, &pstJpeCtx->stJpeCtxInOutBufParams);
    _JpeSetEncParams(&pstJpeCtx->stJpeEncParams[0], &pstJpeCtx->stJpeEncParams[1]);
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);

    if (DrvJpeCtxEncodeFrame(pstJpeCtx))
        return -1;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstCmdQInst = pstJpeCtx->pCmdqInst;
    if (pstCmdQInst)
        pstCmdQInst->MHAL_CMDQ_WriteRegCmdqMulti(pstCmdQInst, pstJpeCtx->pCmdqBuf, pstJpeCtx->u32CmdqCmdCount);
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);

    CamOsGetMonotonicTime(&stTimer);
    for (i = 0; i < 2; i++)
        pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[i].u64TotalFireTime +=
            JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime, &stTimer);

    return 0;
}

MS_S32 MHAL_JPE_BarrierOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    const u32                  u32BarrierCmdCnt = 15;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInst;
    int                        i;
    JpeCtx_t                  *pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    JpeDev_t                  *pstJpeDev;
    u32                        u32CmdCnt;

    if (pstJpeCtx == NULL)
        return E_MHAL_ERR_NULL_PTR;
    pstJpeDev = pstJpeCtx->pJpeDev;
    pstJpeCtx->stJpeCtxMonitor.u32BarrierIn++;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstCmdQInst = pstJpeCtx->pCmdqInst;
    if (pstCmdQInst == NULL)
    {
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return 0;
    }

    i = 100;
    do
    {
        if (pstCmdQInst->MHAL_CMDQ_CheckBufAvailable(pstCmdQInst, u32BarrierCmdCnt))
            break;
    } while (i--);
    if (i <= 0)
    {
        VEN_ERR("MHAL_CMDQ_CheckBufAvailable fail\n");
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return E_MHAL_ERR_NOBUF;
    }

    if (pstJpeCtx->u32DevId == 0)
        pstCmdQInst->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdQInst, E_MHAL_CMDQEVE_JPE0_TRIG);
    else
        pstCmdQInst->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdQInst, E_MHAL_CMDQEVE_JPE1_TRIG);

    u32CmdCnt = pstJpeCtx->u32CmdqCmdCount;
    JPE_CMDQ_WRITE_MASK(pstJpeDev->pstJpeIos->u64BaseAddr, 0x23, 0x1, 0, pstJpeDev->pu64CmdqBuf, pstJpeCtx->u32CmdqCmdCount);
    JPE_CMDQ_WRITE_MASK(pstJpeDev->pstJpeIos->u64BaseAddr, 0x0, 0xF0, 0xF0, pstJpeDev->pu64CmdqBuf, pstJpeCtx->u32CmdqCmdCount);
    JPE_CMDQ_WRITE_MASK(pstJpeDev->pstJpeIos->u64BaseAddr, 0x2B, 0x0, 0, pstJpeDev->pu64CmdqBuf, pstJpeCtx->u32CmdqCmdCount);
    JPE_CMDQ_WRITE_MASK(pstJpeDev->pstJpeIos->u64BaseAddr, 0x29, 0x7FF, 0, pstJpeDev->pu64CmdqBuf, pstJpeCtx->u32CmdqCmdCount);
    pstCmdQInst->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdQInst, (MHAL_CMDQ_MultiCmdBufMask_t *)&pstJpeDev->pu64CmdqBuf[u32CmdCnt],
                                                 pstJpeCtx->u32CmdqCmdCount - u32CmdCnt);
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32BarrierOut++;

    return 0;
}

static inline void _JpeStatisticsTime(JpeCtx_t *pstJpeCtx, u64 u64FrameSize, CamOsTimespec_t *pstTimerStart)
{
    CamOsTimespec_t       stTimer;
    u64                   u64TimerNsDiff;
    JpeDev_t             *pstJpeDev    = pstJpeCtx->pJpeDev;
    ST_JpeCtxMonitor     *pstMonitor   = &pstJpeCtx->stJpeCtxMonitor;
    ST_PerformanceStatic *pstDoneStart = &g_stJpeDoneStart;
    int                   i;
    u64                   u64DiffNs[5] = {1000000000ULL, 3000000000ULL, 5000000000ULL, 10000000000ULL, 60000000000ULL};

    CamOsGetMonotonicTime(&stTimer);
    for (i = 0; i < 5; i++)
    {
        pstMonitor->stTimeRecorder[i].u64TotalByte += u64FrameSize;
        pstMonitor->stTimeRecorder[i].u32TotalFrame++;
    }

    for (i = 0; i < 2; i++)
    {
        pstMonitor->stTimeRecorder[i].u64TotalTime +=
            JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime, &stTimer);
        pstMonitor->stTimeRecorder[i].u64TotalIsrTime += pstJpeDev->stJpeDevMonitor.u64EncodeTotalNs;
        pstMonitor->stTimeRecorder[i].u64TotalIsrDoneTime +=
            JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stIsrEndTime, &stTimer);
        pstMonitor->stTimeRecorder[i].u64TotalDoneTime += JPE_TIMESPEC_DIFF_NS(pstTimerStart, &stTimer);
    }
    pstJpeDev->stJpeDevMonitor.u64EncodeTotalNs = 0;

    CamOsGetMonotonicTime(&stTimer);
    for (i = 0; i < 2; i++)
    {
        pstDoneStart->u32TotalFrame[i]++;
        u64TimerNsDiff = JPE_TIMESPEC_DIFF_NS(&pstDoneStart->start[i], &stTimer);
        if (u64TimerNsDiff > u64DiffNs[i] && pstDoneStart->u32TotalFrame[i])
        {
            pstDoneStart->start[i]     = stTimer;
            pstDoneStart->u32AvTime[i] = CamOsMathDivU64(pstDoneStart->u64TotalTime[i],
                                                         pstDoneStart->u32TotalFrame[i] * JPE_NS_PER_10US, &g_u64Remainder);
            pstDoneStart->u64TotalTime[i]  = 0;
            pstDoneStart->u32TotalFrame[i] = 0;
        }
    }

    CamOsGetMonotonicTime(&stTimer);
    for (i = 0; i < 2; i++)
    {
        ST_JpeCtxTimeRecorder *pstRecorder = &pstMonitor->stTimeRecorder[i];

        u64TimerNsDiff = JPE_TIMESPEC_DIFF_NS(&pstRecorder->stRcCalcStart, &stTimer);
        if (u64TimerNsDiff > u64DiffNs[i] && pstRecorder->u32TotalFrame)
        {
            u64 u64Temp = pstRecorder->u64TotalByte * 8 * JPE_NS_PER_SEC;

            pstRecorder->stRcCalcStart = stTimer;
            pstRecorder->u32Kbps       = CamOsMathDivU64(u64Temp, u64TimerNsDiff << 10, &g_u64Remainder);
            pstRecorder->u64TotalByte  = 0;
            u64Temp                    = pstRecorder->u32TotalFrame * 100 * JPE_NS_PER_SEC;
            pstRecorder->u32FpsX100    = CamOsMathDivU64(u64Temp, u64TimerNsDiff, &g_u64Remainder);
            pstRecorder->u32AvTimeMs =
                CamOsMathDivU64(pstRecorder->u64TotalTime, pstRecorder->u32TotalFrame * JPE_NS_PER_10US, &g_u64Remainder);
            pstRecorder->u32AvFireTimeMs =
                CamOsMathDivU64(pstRecorder->u64TotalFireTime, pstRecorder->u32TotalFrame * JPE_NS_PER_10US, &g_u64Remainder);
            pstRecorder->u32AvIsrTimeMs =
                CamOsMathDivU64(pstRecorder->u64TotalIsrTime, pstRecorder->u32TotalFrame * JPE_NS_PER_10US, &g_u64Remainder);
            pstRecorder->u32AvDoneTime =
                CamOsMathDivU64(pstRecorder->u64TotalDoneTime, pstRecorder->u32TotalFrame * JPE_NS_PER_10US, &g_u64Remainder);
            pstRecorder->u64AvIsrDoneTime =
                CamOsMathDivU64(pstRecorder->u64TotalIsrDoneTime, pstRecorder->u32TotalFrame * JPE_NS_PER_10US, &g_u64Remainder);
            pstRecorder->u64AvDoneStartTime  = pstDoneStart->u32AvTime[i];
            pstRecorder->u32TotalFrame       = 0;
            pstRecorder->u64TotalTime        = 0;
            pstRecorder->u64TotalFireTime    = 0;
            pstRecorder->u64TotalIsrTime     = 0;
            pstRecorder->u64TotalDoneTime    = 0;
            pstRecorder->u64TotalIsrDoneTime = 0;
        }
    }

    CamOsGetMonotonicTime(&stTimer);
    for (i = 2; i < 5; i++)
    {
        ST_JpeCtxTimeRecorder *pstRecorder = &pstMonitor->stTimeRecorder[i];

        u64TimerNsDiff = JPE_TIMESPEC_DIFF_NS(&pstRecorder->stRcCalcStart, &stTimer);
        if (u64TimerNsDiff > u64DiffNs[i])
        {
            u64 u64Temp = pstRecorder->u64TotalByte * 8 * JPE_NS_PER_SEC;

            pstRecorder->stRcCalcStart = stTimer;
            pstRecorder->u32Kbps       = CamOsMathDivU64(u64Temp, u64TimerNsDiff << 10, &g_u64Remainder);
            pstRecorder->u64TotalByte  = 0;
            u64Temp                    = pstRecorder->u32TotalFrame * 100 * JPE_NS_PER_SEC;
            pstRecorder->u32FpsX100    = CamOsMathDivU64(u64Temp, u64TimerNsDiff, &g_u64Remainder);
            pstRecorder->u32TotalFrame = 0;
        }
    }
    CamOsGetMonotonicTime(&pstJpeDev->stJpeDevMonitor.stUtilizationCalcEnd);
}

MS_S32 MHAL_JPE_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_EncResult_t *pstEncRet)
{
    JpeCtx_t           *pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    MS_S32              s32Ret;
    ST_JpeBitStreamInfo stStreamInfo;
    CamOsTimespec_t     stTimerStart;

    if (pstEncRet == NULL)
    {
        VEN_ERR("no ctx handle or no input ptr\n");
        return E_MHAL_ERR_NULL_PTR;
    }

    CamOsGetMonotonicTime(&stTimerStart);
    s32Ret = DrvJpeCtxEncodeDone(pstJpeCtx, &stStreamInfo);
    if (s32Ret == CODEC_STATE_DONE)
    {
        pstEncRet->u32OutputBufUsed          = stStreamInfo.u32OutputSize;
        pstEncRet->stFrameInfo.u32HeaderSize = stStreamInfo.u32HeaderLen;
        pstEncRet->phyOutputBuf              = stStreamInfo.u64OutMiuAddrFrameStart;
        pstEncRet->stFrameInfo.u8PicQp       = stStreamInfo.u8Qfactor;
        s32Ret                               = 0;
    }
    else if (s32Ret == CODEC_STATE_DROP_FRAME)
    {
        pstEncRet->u32OutputBufUsed          = 0;
        pstEncRet->stFrameInfo.u32HeaderSize = 0;
        pstEncRet->eStatus                   = E_MHAL_VENC_Result_INPUT_RING_OVERFLOW;
        s32Ret                               = 0;
    }
    else
    {
        pstEncRet->u32OutputBufUsed          = 0;
        pstEncRet->stFrameInfo.u32HeaderSize = 0;
        s32Ret                               = E_MHAL_ERR_ILLEGAL_PARAM;
    }
    _JpeStatisticsTime(pstJpeCtx, stStreamInfo.u32OutputSize, &stTimerStart);

    return s32Ret;
}

MS_S32 MHAL_JPE_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InternalBuf_t *pstParam)
{
    int i;

    if (pstParam == NULL)
        return E_MHAL_ERR_NULL_PTR;

    pstParam->u32IntrAlBufSize   = DrvJpeCtxQueryInternalBufferSize();
    pstParam->stMfcodec.u32Size = 0;
    pstParam->u32RefBufNum       = 0;
    for (i = 0; i < 6; i++)
        pstParam->stRefBuf[i].u32Size = 0;

    return 0;
}

MS_S32 MHAL_JPE_GetEngStatus(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_EncStatus_t *pstParam)
{
    MHAL_ErrCode_e   eError;
    JpeDev_t        *pstJpeDev = (JpeDev_t *)pstDevHandle;
    JpeCtx_t        *pstJpeCtx;
    ST_JpeEncTask   *pstTask;
    ST_JpeDevIsrInfo stJpeIsrInfo;

    if (CamOsInInterrupt())
    {
        VEN_ERR("MHAL_JPE_GetEngStatus can't run in thread context \n");
        return E_MHAL_ERR_NOT_PERM;
    }
    if (pstJpeDev == NULL)
        return E_MHAL_ERR_NULL_PTR;

    pstParam->phInst            = NULL;
    pstParam->phyCurrInBuf      = 0;
    pstParam->phyCurrOutBuf     = 0;
    pstParam->u32CurrOutBufSize = 0;
    pstParam->u8PicQp           = 0;
    eError                      = DrvJpeDevIsr(pstJpeDev, &stJpeIsrInfo);
    pstJpeDev->stJpeDevMonitor.u32IsrCnt++;

    switch (stJpeIsrInfo.eIrqSts)
    {
        case CODEC_STATE_DONE:
            CamOsGetMonotonicTime(&pstJpeDev->stJpeDevMonitor.stIsrEndTime);
            pstJpeDev->stJpeDevMonitor.u64EncodeTotalNs =
                JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime, &pstJpeDev->stJpeDevMonitor.stIsrEndTime);
            pstParam->eEncSts = E_MHAL_VENC_FRM_DONE;
            pstJpeDev->stJpeDevMonitor.u32IsrDoneCnt++;
            break;
        case CODEC_STATE_HW_TIMEOUT:
            pstParam->eEncSts = E_MHAL_VENC_HW_TIMEOUT;
            pstJpeDev->stJpeDevMonitor.u32IsrTimeoutCnt++;
            break;
        case CODEC_STATE_BSBUF_EMPTY:
        case CODEC_STATE_SLICE_DONE:
            if (stJpeIsrInfo.u32CtxId == JPE_INVALID_CTX_ID)
            {
                pstParam->eEncSts = E_MHAL_VENC_OTHERS;
                break;
            }
            pstJpeCtx                   = pstJpeDev->pJpeCtx[stJpeIsrInfo.u32CtxId];
            pstTask                     = DrvJpeCtxGetCurrEncTask(pstJpeCtx);
            pstParam->phInst            = (MHAL_VENC_INST_HANDLE)pstJpeCtx;
            pstParam->u8PicQp           = pstTask->u8FrameQf;
            pstParam->phyCurrInBuf      = stJpeIsrInfo.u64PhyInAddr;
            pstParam->phyCurrOutBuf     = stJpeIsrInfo.u64OutputStartAddr;
            pstParam->u32CurrOutBufSize = stJpeIsrInfo.u32EncodeBufSize;
            if (stJpeIsrInfo.eIrqSts == CODEC_STATE_BSBUF_EMPTY)
            {
                pstParam->eEncSts = E_MHAL_VENC_BUF_RDY_UNDER_RUN;
                pstJpeDev->stJpeDevMonitor.u32IsrBufFullCnt++;
            }
            else if (stJpeIsrInfo.eIrqSts == CODEC_STATE_SLICE_DONE)
            {
                pstParam->eEncSts = E_MHAL_VENC_SLICE_DONE;
            }
            break;
        case CODEC_STATE_RING_FULL:
            pstParam->eEncSts = E_MHAL_VENC_RING_FULL;
            pstJpeDev->stJpeDevMonitor.u32IsrRingFullCnt++;
            break;
        default:
            pstParam->eEncSts = E_MHAL_VENC_OTHERS;
            break;
    }

    return eError;
}

MS_S32 MHAL_JPE_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    JpeDev_t *pstJpeDev = (JpeDev_t *)pstDevHandle;
    uint32    u32CtxId  = JPE_INVALID_CTX_ID;

    if (pstJpeDev == NULL || pstAddOutBuf == NULL)
        return E_MHAL_ERR_NULL_PTR;
    if (DrvJpeDevAddOutBuff(pstJpeDev, pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize, &u32CtxId))
        return E_MHAL_ERR_UNEXIST;

    return 0;
}

MS_S32 MHAL_JPE_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    JpeCtx_t *pstJpeCtx = (JpeCtx_t *)pstInstHandle;

    return DrvJpeCtxEncodeCancel(pstJpeCtx) ? -1 : 0;
}

MS_S32 MHAL_JPE_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_InstanceStatus_e *peEnStatus)
{
    JpeCtx_t *pstJpeCtx = (JpeCtx_t *)pstInstHandle;

    switch (DrvJpeCtxCheckInstanceStatus(pstJpeCtx))
    {
        case CODEC_STATE_BUSY:
        case CODEC_STATE_BSBUF_EMPTY:
        case CODEC_STATE_SLICE_DONE:
            *peEnStatus = E_MHAL_VENC_TASK_BUSY;
            break;
        case CODEC_STATE_DONE:
            *peEnStatus = E_MHAL_VENC_TASK_DONE;
            break;
        case CODEC_STATE_HW_TIMEOUT:
            *peEnStatus = E_MHAL_VENC_TASK_HW_TIMEOUT;
            break;
        case CODEC_STATE_RING_FULL:
        case CODEC_STATE_DROP_FRAME:
            *peEnStatus = E_MHAL_VENC_TASK_DROP;
            break;
        default:
            *peEnStatus = E_MHAL_VENC_TASK_IDLE;
            break;
    }

    return 0;
}
