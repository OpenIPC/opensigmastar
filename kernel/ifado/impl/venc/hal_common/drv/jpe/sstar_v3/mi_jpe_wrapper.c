#include "../../pub/mi_jpe_wrapper.h"
#include "../../../../../../interface/include/common/mi_common_modparam.h"
#include "../../../../../../interface/include/internal/kernel/mi_print.h"
#include "../../../../../../linux/init/venc/venc_init.h"
#include "../../../../../sys/hal_common/mhal_cmdq.h"
#include "../../../../mi_venc_impl.h"
#include "../../../hal/common/inc/hal_math.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/ifado/jpe/inc/hal_jpe_defs.h"
#include "../../../hal/ifado/jpe/inc/hal_jpe_ios.h"
#include "cam_os_wrapper.h"
#include "inc/drv_jpe_ctx.h"
#include "inc/drv_jpe_dev.h"
#include "ms_platform.h"

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc

#define JPE_MAX_DEVICE_NUM  1
#define JPE_CMDQ_BUF_LEN    2048
#define JPE_INVALID_CTX_ID  0xFFFF
#define JPE_NS_PER_10US     10000
#define JPE_NS_PER_SEC      1000000000ULL
#define JPE_BARRIER_RETRY   100

#define JPE_TIMESPEC_DIFF_NS(start, stop) \
    ((u64)((stop)->nSec - (start)->nSec) * JPE_NS_PER_SEC + ((stop)->nNanoSec - (start)->nNanoSec))

#define JPE_CMDQ_WRITE_MASK(base, reg, value, mask, cmdq, cnt) \
    (cmdq)[(cnt)++] = ((u64)(((u32)(mask) << 16) | (value)) << 32) | ((((u32)(base) + ((reg) << 2)) & 0xFFFFFF) >> 1)

int g_s32TimeOutIrqEnable = 1;

static ST_PerformanceStatic g_stJpeDoneStart;
int                         g_s32HwFrameCycleEnable;
static JpeDev_t *           g_pstJpeDev[JPE_MAX_DEVICE_NUM];
static EncMMACB             g_stJpeMMACB[JPE_MAX_DEVICE_NUM];

void MI_JPE_Wrapper_SetModParam(void)
{
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "JpeTimeOutIrqEnable", E_MI_MODPARAMTYPE_MI_S32, &g_s32TimeOutIrqEnable);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "JpeHwFrameCycleEnable", E_MI_MODPARAMTYPE_MI_S32, &g_s32HwFrameCycleEnable);
}

static s32 _JpeSpecForceDisable(JpeCtx_t *pstJpeCtx)
{
    return 0;
}

JpeDev_t *DrvJpeGetDeviceHandle(uint32 u32DevId)
{
    if (u32DevId >= JPE_MAX_DEVICE_NUM)
    {
        VenLogE("uDevId = %d, get jpe device error\n", u32DevId);
        return NULL;
    }
    return g_pstJpeDev[u32DevId];
}

static void DrvJpeIsrProcess(uint32 u32Irq, void *pPriv)
{
    JpeDev_t *           pstJpeDev = pPriv;
    ST_JpeEncTask *      pstTask;
    ST_JpeDevIsrInfo     stJpeIsrInfo = {0};
    MI_VENC_IMPL_Status_t stStatus;

    stStatus.phDev             = pPriv;
    stStatus.phyCurrInBuf      = 0;
    stStatus.phyCurrOutBuf     = 0;
    stStatus.u32CurrOutBufSize = 0;
    stStatus.u8PicQp           = 0;
    stStatus.pstTaskInfo       = NULL;
    stJpeIsrInfo.u32CtxId      = JPE_INVALID_CTX_ID;
    stJpeIsrInfo.eIrqSts       = CODEC_STATE_OTHERS;
    DrvJpeDevIsr(pstJpeDev, &stJpeIsrInfo);
    pstJpeDev->stJpeDevMonitor.u32IsrCnt++;
    switch (stJpeIsrInfo.eIrqSts)
    {
        case CODEC_STATE_DONE:
            CamOsGetMonotonicTime(&pstJpeDev->stJpeDevMonitor.stIsrEndTime);
            pstJpeDev->stJpeDevMonitor.u64EncodeTotalNs =
                JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime, &pstJpeDev->stJpeDevMonitor.stIsrEndTime);
            stStatus.eIrqSts = E_MI_VENC_IMPL_FRM_DONE;
            pstJpeDev->stJpeDevMonitor.u32IsrDoneCnt++;
            break;
        case CODEC_STATE_OUTBUF_FULL:
        case CODEC_STATE_SLICE_DONE:
            pstTask = DrvJpeDevGetHwTask(pstJpeDev, stJpeIsrInfo.u32CtxId);
            if (pstTask == NULL)
            {
                VenLogW("%s %d:get invalid CtxId 0x%x\n", __FUNCTION__, 147, stJpeIsrInfo.u32CtxId);
                stStatus.eIrqSts = E_MI_VENC_IMPL_OTHERS;
                break;
            }
            stStatus.u8PicQp           = pstTask->u8FrameQf;
            stStatus.phyCurrInBuf      = stJpeIsrInfo.u64PhyInAddr;
            stStatus.phyCurrOutBuf     = stJpeIsrInfo.u64OutputStartAddr;
            stStatus.u32CurrOutBufSize = stJpeIsrInfo.u32EncodeBufSize;
            stStatus.pstTaskInfo       = pstTask->pstTaskInfo;
            if (stJpeIsrInfo.eIrqSts == CODEC_STATE_OUTBUF_FULL)
            {
                stStatus.eIrqSts = E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN;
                pstJpeDev->stJpeDevMonitor.u32IsrBufFullCnt++;
            }
            else if (stJpeIsrInfo.eIrqSts == CODEC_STATE_SLICE_DONE)
            {
                stStatus.eIrqSts = E_MI_VENC_IMPL_SLICE_DONE;
            }
            break;
        case CODEC_STATE_RING_FULL:
            stStatus.eIrqSts = E_MI_VENC_IMPL_RING_FULL;
            pstJpeDev->stJpeDevMonitor.u32IsrRingFullCnt++;
            break;
        case CODEC_STATE_HW_TIMEOUT:
            stStatus.eIrqSts = E_MI_VENC_IMPL_HW_TIMEOUT;
            pstJpeDev->stJpeDevMonitor.u32IsrTimeoutCnt++;
            break;
        default:
            stStatus.eIrqSts = E_MI_VENC_IMPL_OTHERS;
            break;
    }
    if (pstJpeDev->funcIsrCb != NULL)
    {
        pstJpeDev->funcIsrCb(u32Irq, &stStatus);
    }
}

static uint8 _DrvJpeCheckSpecDisable(void)
{
    uint8 ret = 0;

    return ret;
}

static int _DrvJpeCovertBuffer(ST_JpeBuffer *pstBuf, MI_VENC_IMPL_Buffer_t *pstMiBuf)
{
    pstBuf->pVirAddr = pstMiBuf->pVirtualAddress;
    pstBuf->uMiuAddr = pstMiBuf->u64phyAddress;
    pstBuf->uBufSize = pstMiBuf->u32Size;
    return 0;
}

MS_S32 MI_JPE_Wrapper_SetDevClk(MS_U32 u32DevId, MS_U32 u32ClkRate, MS_U32 u32ClkIdx)
{
    JpeDev_t *pstJpeDev;
    void *    pClock;

    if (u32ClkRate == 0)
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    pstJpeDev = DrvJpeGetDeviceHandle(u32DevId);
    if (pstJpeDev == NULL)
    {
        VenLogE("invalid device Id %d\n", u32DevId);
        return -1;
    }
    pClock     = pstJpeDev->pClock;
    u32ClkRate = DrvJpeGetBestClkRate(pstJpeDev, u32ClkRate);
    if (DrvJpeSetSStarClkRate(pClock, u32ClkRate) != 0)
    {
        VenLogE("set clock rate %d failed\n", u32ClkRate);
        return -1;
    }
    pstJpeDev->u32ClockRate = u32ClkRate;
    DrvJpeClkSetClock(u32DevId, u32ClkRate);
    DrvJpeClkSetCycle(pstJpeDev, u32ClkRate);
    return 0;
}

MS_S32 MI_JPE_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle)
{
    JpeDev_t *pstJpeDev = DrvJpeGetDeviceHandle(u32DevId);

    *ppstDevHandle = NULL;
    if (pstJpeDev != NULL)
    {
        *ppstDevHandle = (MHAL_VENC_DEV_HANDLE)pstJpeDev;
        pstJpeDev->iDevUsers++;
        return 0;
    }

    DrvJpeDevClkForceSetBit(1);
    pstJpeDev = DrvJpeDevCreate(u32DevId);
    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    pstJpeDev->u32DevId        = u32DevId;
    pstJpeDev->u8SpecCheckNeed = _DrvJpeCheckSpecDisable();
    pstJpeDev->u8LoadQns       = 1;
    if (DrvJpeClkInit(pstJpeDev, u32DevId) != 0)
    {
        VenLogE("jpe_dev get source clk failed!\n");
        DrvJpeDevDestroy(pstJpeDev);
        VEN_MEM_FREE(pstJpeDev, 323);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstJpeDev->pstJpeMMACB = &g_stJpeMMACB[u32DevId];
    CamOsGetMonotonicTime(&g_stJpeDoneStart.start[0]);
    CamOsGetMonotonicTime(&g_stJpeDoneStart.start[1]);
    g_pstJpeDev[u32DevId] = pstJpeDev;
    *ppstDevHandle        = (MHAL_VENC_DEV_HANDLE)pstJpeDev;
    return 0;
}

MS_S32 MI_JPE_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    JpeDev_t *pstJpeDev = (JpeDev_t *)pstDevHandle;
    uint32    u32DevId;

    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    u32DevId = pstJpeDev->u32DevId;
    if (DrvJpeDevDestroy(pstJpeDev) != 0)
    {
        return 0;
    }
    DrvJpeClkDeinit(pstJpeDev);
    g_pstJpeDev[u32DevId] = NULL;
    if (pstJpeDev->u32DevId < JPE_MAX_DEVICE_NUM)
    {
        CamOsMemset(&g_stJpeMMACB[pstJpeDev->u32DevId], 0, sizeof(EncMMACB));
    }
    else
    {
        VenLogW("destroy dev %d error\n", pstJpeDev->u32DevId);
    }
    VEN_MEM_FREE(pstJpeDev, 323);
    return 0;
}

MS_S32 MI_JPE_Wrapper_Suspend(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    JpeDev_t *pstJpeDev = (JpeDev_t *)pstDevHandle;

    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    if (DrvJpeDevCheckTaskUsed(pstJpeDev) == -1)
    {
        VenLogW("%s suspend with enqued task\n", __FILE__);
        return E_MHAL_ERR_BUSY;
    }
    if (pstJpeDev->uClkEnabled)
    {
        VenLogW("%s clk on with no tasks, need check\n", __FILE__);
    }
    return 0;
}

MS_S32 MI_JPE_Wrapper_Resume(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    JpeDev_t *pstJpeDev = (JpeDev_t *)pstDevHandle;

    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    DrvJpeDevClkForceSetBit(1);
    pstJpeDev->u8LoadQns = 1;
    return 0;
}

MS_S32 MI_JPE_WRAPPER_DriverRemove(void)
{
    JpeDev_t *pstJpeDev;
    u32       u32DevId = 0;

    pstJpeDev = DrvJpeGetDeviceHandle(u32DevId);
    if (pstJpeDev != NULL)
    {
        if (pstJpeDev->uIrqNum)
        {
            CamOsIrqDisable(pstJpeDev->uIrqNum);
            CamOsIrqFree(pstJpeDev->uIrqNum, pstJpeDev);
            pstJpeDev->uIrqNum = 0;
        }
        MI_JPE_Wrapper_DestroyDevice((MHAL_VENC_DEV_HANDLE)pstJpeDev);
    }
    VenLogOut("mhal module [jpeg] deinit\n");
    return 0;
}

MS_S32 MI_JPE_WRAPPER_DriverProbe(void)
{
    int           s32Err    = 0;
    JpeDev_t *    pstJpeDev = NULL;
    JpeRegIndex_t stRegIndex;
    u32           u32DevId = 0;
    void *        pDevNode;

    pDevNode = DrvVencOfFindCompatibleNode(NULL, NULL, "sstar,cedric-jpe");
    if (!DrvVencOfDeviceIsAvailable(pDevNode))
    {
        VenLogE("jpe hw device is unavailable\n");
        return -19;
    }

    if (MI_JPE_Wrapper_CreateDevice(u32DevId, (MHAL_VENC_DEV_HANDLE *)&pstJpeDev) != 0)
    {
        VenLogE("create jpe device failed\n");
        s32Err = -22;
        goto PROBE_FAIL;
    }

    stRegIndex.s32Id = u32DevId;
    s32Err           = DrvVencCamOfAddressToResource(pDevNode, u32DevId, &stRegIndex.base, &stRegIndex.size);
    if (s32Err != 0)
    {
        VenLogE("%s:%d get regs bank err.\n", __FUNCTION__, 439);
        goto PROBE_FAIL;
    }
    stRegIndex.base    = (void *)IO_ADDRESS((u32)stRegIndex.base);
    if (DrvJpeDevSetBank(pstJpeDev, &stRegIndex) != 0)
    {
        VenLogE("pstJpeDeviceNode set source bank failed\n");
        s32Err = -22;
        goto PROBE_FAIL;
    }
    pstJpeDev->uIrqNum = DrvVencCamOfIrqToResource(pDevNode, u32DevId, NULL);
    if (CamOsIrqRequest(pstJpeDev->uIrqNum, DrvJpeIsrProcess, "jpe_isr", pstJpeDev) != 0)
    {
        VenLogE("func:%s line:%d dev[%d] request_irq FAIL irqNum:%d\n", __FUNCTION__, 461, u32DevId, pstJpeDev->uIrqNum);
        pstJpeDev->uIrqNum = 0;
        s32Err             = -22;
        goto PROBE_FAIL;
    }
    VenLogOut("mhal module [jpeg] init\n");
    g_s32VenMemProbeAllcCnt = g_s32VenMemAllcReleaseCnt;
    return s32Err;

PROBE_FAIL:
    MI_JPE_WRAPPER_DriverRemove();
    VenLogE("jpe driver probe failed\n");
    return s32Err;
}

MS_S32 MI_JPE_Wrapper_SetDevMmaCb(MS_U32 u32DevId, MI_VENC_DRVCFG_DevConfig_t *pstDevCfg)
{
    MHAL_ErrCode_e eError   = 0;
    EncMMACB *     pstMmaCb = &g_stJpeMMACB[u32DevId];

    if (pstMmaCb->Alloc != NULL && pstMmaCb->Free != NULL && pstMmaCb->Map != NULL && pstMmaCb->Unmap != NULL && pstMmaCb->Flush != NULL)
    {
        VenLogW("jpe MMA callback function duplicate registration Force OverWrite!!\n");
    }
    if (pstDevCfg->Map == NULL || pstDevCfg->Unmap == NULL || pstDevCfg->AllocMma == NULL || pstDevCfg->FreeMma == NULL || pstDevCfg->Flush == NULL)
    {
        VenLogW("jpe set MMACb function is NULL\n");
    }
    pstMmaCb->Alloc = NULL;
    pstMmaCb->Free  = NULL;
    pstMmaCb->Map   = NULL;
    pstMmaCb->Unmap = NULL;
    pstMmaCb->Flush = (void *)pstDevCfg->Flush;
    return eError;
}

MS_S32 MI_JPE_Wrapper_SetDevIsrCb(MHAL_VENC_DEV_HANDLE pstDevHandle, void *funcIsrCb)
{
    JpeDev_t *pstJpeDev = (JpeDev_t *)pstDevHandle;

    pstJpeDev->funcIsrCb = funcIsrCb;
    return 0;
}

MS_S32 MI_JPE_Wrapper_DevReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_ResetResult_e *peResetResult)
{
    JpeDev_t *pstJpeDev = (JpeDev_t *)pstDevHandle;

    DrvJpeDevReset(pstJpeDev);
    *peResetResult = E_MI_VENC_IMPL_RESET_SUCCEED;
    return 0;
}

MS_S32 MI_JPE_Wrapper_GetDevCmdqBufLen(MS_U32 *pu32CmdqBufLen)
{
    *pu32CmdqBufLen = JPE_CMDQ_BUF_LEN;
    return 0;
}

MS_S32 MI_JPE_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MI_VENC_IMPL_Dev_e eCodecType,
                                     MI_U32 u32InstId)
{
    JpeDev_t *     pstJpeDev = (JpeDev_t *)pstDevHandle;
    JpeCtx_t *     pstJpeCtx;

    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    pstJpeCtx = DrvJpeCtxAcquire(pstJpeDev, u32InstId);
    if (pstJpeCtx == NULL)
    {
        VenLogE("%s:%d DrvJpeCtxAcquire Fail\n", __FUNCTION__, 540);
        return E_MHAL_ERR_BUSY;
    }
    pstJpeDev->nRefCount++;
    *ppstInstHandle = (MHAL_VENC_INST_HANDLE)pstJpeCtx;
    return 0;
}

MS_S32 MI_JPE_Wrapper_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    JpeCtx_t *pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    JpeDev_t *pstJpeDev;

    if (pstJpeCtx == NULL)
    {
        return -1;
    }
    pstJpeDev = pstJpeCtx->pJpeDev;
    if (DrvJpeCtxRelease(pstJpeCtx) != 0)
    {
        return -1;
    }
    pstJpeDev->nRefCount--;
    return 0;
}

MI_S32 MI_JPE_Wrapper_SetUserData(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_UserData_t *pstUserData)
{
    return -1;
}

MI_S32 MI_JPE_Wrapper_SetRestartInterval(MHAL_VENC_INST_HANDLE pstInstHandle, ST_JpeEncParams *pstJpeUserParams)
{
    JpeCtx_t *       pstJpeCtx          = (JpeCtx_t *)pstInstHandle;
    ST_JpeEncParams *pstJpeEncodeParams = &pstJpeCtx->stJpeEncParams;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    CamOsMemcpy(&pstJpeEncodeParams->stJpeRstMarkerParams, &pstJpeUserParams->stJpeRstMarkerParams, sizeof(ST_JpeRstMarkerParams));
    pstJpeEncodeParams->u32ParamsOperation |= JPE_PARAMS_RST_INTERVAL;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return 0;
}

MI_S32 MI_JPE_Wrapper_SetParamRc(MHAL_VENC_INST_HANDLE pstInstHandle, ST_JpeEncParams *pstJpeUserParams)
{
    JpeCtx_t *       pstJpeCtx          = (JpeCtx_t *)pstInstHandle;
    ST_JpeEncParams *pstJpeEncodeParams = &pstJpeCtx->stJpeEncParams;
    ST_JpeRcParams * pstRcParams        = &pstJpeEncodeParams->stJpeRcParams;
    ST_JpeRcParams * pstUserRcParams    = &pstJpeUserParams->stJpeRcParams;
    s32              s32Ret;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    CamOsMemcpy(pstRcParams, pstUserRcParams, sizeof(ST_JpeRcParams));
    pstJpeEncodeParams->u32ParamsOperation |= JPE_PARAMS_RC;
    s32Ret = _JpeSpecForceDisable(pstJpeCtx);
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return s32Ret ? -1 : 0;
}

MS_S32 MI_JPE_Wrapper_SetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32Width, MI_U32 u32Height, MI_SYS_PixelFormat_e eInputFormat)
{
    JpeCtx_t *              pstJpeCtx           = (JpeCtx_t *)pstInstHandle;
    ST_JpeEncParams *       pstJpeEncodeParams  = &pstJpeCtx->stJpeEncParams;
    ST_JpeResolutionParams *pstResolutionParams = &pstJpeEncodeParams->stJpeResolutionParams;
    s32                     s32Ret;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    switch (eInputFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            pstResolutionParams->eRawFormat = JPE_RAW_NV12;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            pstResolutionParams->eRawFormat = JPE_RAW_NV21;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            pstResolutionParams->eRawFormat = JPE_RAW_YUYV;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            pstResolutionParams->eRawFormat = JPE_RAW_YVYU;
            break;
        default:
            DBG_ERR(656, "jpe error format:%d\n", eInputFormat);
            CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    pstResolutionParams->u32CropW       = u32Width;
    pstResolutionParams->u32CropH       = u32Height;
    pstResolutionParams->u32CropOffsetX = 0;
    pstResolutionParams->u32CropOffsetY = 0;
    pstResolutionParams->u32Width       = u32Width;
    pstResolutionParams->u32Height      = u32Height;
    pstJpeEncodeParams->u32ParamsOperation |= JPE_PARAMS_RESOLUTION;
    s32Ret = _JpeSpecForceDisable(pstJpeCtx);
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return s32Ret ? -1 : 0;
}

MS_S32 MI_JPE_Wrapper_SetCrop(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_Rect_t *pstCropRect)
{
    s32                     s32Ret;
    JpeCtx_t *              pstJpeCtx           = (JpeCtx_t *)pstInstHandle;
    ST_JpeEncParams *       pstJpeEncodeParams  = &pstJpeCtx->stJpeEncParams;
    ST_JpeResolutionParams *pstResolutionParams = &pstJpeEncodeParams->stJpeResolutionParams;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    pstResolutionParams->u32CropW       = pstCropRect->u32Width;
    pstResolutionParams->u32CropH       = pstCropRect->u32Height;
    pstResolutionParams->u32CropOffsetX = pstCropRect->u32Left;
    pstResolutionParams->u32CropOffsetY = pstCropRect->u32Top;
    pstJpeEncodeParams->u32ParamsOperation |= JPE_PARAMS_RESOLUTION;
    s32Ret = _JpeSpecForceDisable(pstJpeCtx);
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return s32Ret ? -1 : 0;
}

MS_S32 MI_JPE_Wrapper_SetInputCompressMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_SYS_CompressMode_e eCompressMode)
{
    s32 s32Ret = 0;

    return s32Ret;
}

MS_S32 MI_JPE_Wrapper_StreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam)
{
    ST_JpeBuffer stInternalBuf;
    ST_JpeBuffer stBspRingBuf;
    JpeCtx_t *   pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    ST_JpeBuffer stTmpBspRingBuf;

    if (_JpeSpecForceDisable(pstJpeCtx) != 0)
    {
        return E_MHAL_ERR_NOT_SUPPORT;
    }
    CamOsMemset(&stInternalBuf, 0, sizeof(ST_JpeBuffer));
    CamOsMemset(&stBspRingBuf, 0, sizeof(ST_JpeBuffer));
    CamOsMemset(&stTmpBspRingBuf, 0, sizeof(ST_JpeBuffer));
    if (pstParam->stOutputEsRringBuf.pVirtualAddress != NULL)
    {
        _DrvJpeCovertBuffer(&stBspRingBuf, &pstParam->stOutputEsRringBuf);
    }
    if (pstParam->stChannelBuf.pVirtualAddress != NULL)
    {
        _DrvJpeCovertBuffer(&stInternalBuf, &pstParam->stChannelBuf);
    }
    if (pstParam->stTmpOutputEsRringBuf.pVirtualAddress != NULL)
    {
        _DrvJpeCovertBuffer(&stTmpBspRingBuf, &pstParam->stTmpOutputEsRringBuf);
    }
    if (DrvJpeCtxStreamOn(pstJpeCtx, 1, &stInternalBuf, &stBspRingBuf, &stTmpBspRingBuf) == -1)
    {
        return E_MHAL_ERR_BUSY;
    }
    return 0;
}

MS_S32 MI_JPE_Wrapper_StreamOff(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    MHAL_ErrCode_e eError    = 0;
    JpeCtx_t *     pstJpeCtx = (JpeCtx_t *)pstInstHandle;

    if (DrvJpeCtxStreamOn(pstJpeCtx, 0, NULL, NULL, NULL) == -1)
    {
        eError = E_MHAL_ERR_BUSY;
    }
    return eError;
}

MS_S32 MI_JPE_Wrapper_SetFrameConfig(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_FrameCfg_t *pstFrameCfg)
{
    JpeCtx_t *       pstJpeCtx    = (JpeCtx_t *)pstInstHandle;
    ST_JpeEncParams *pstJpeParams = &pstJpeCtx->stJpeEncParams;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    pstJpeParams->stJpeFrameCfgParams.uFrmSizeThr = pstFrameCfg->u32IFrmSizeThr;
    pstJpeParams->u32ParamsOperation |= JPE_PARAMS_FRAME_CFG;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return 0;
}

MS_S32 MI_JPE_Wrapper_ReleaseFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_Buffer_t *pstBuffer)
{
    JpeCtx_t *pstJpeCtx = (JpeCtx_t *)pstInstHandle;

    if (pstJpeCtx == NULL || pstBuffer == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    return DrvJpeCtxUpdateBspRingReadPtr(pstJpeCtx, pstBuffer->u64phyAddress, pstBuffer->u32Size) ? -1 : 0;
}

MS_S32 MI_JPE_Wrapper_GetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    JpeCtx_t *       pstJpeCtx    = (JpeCtx_t *)pstInstHandle;
    ST_JpeEncParams *pstJpeParams = &pstJpeCtx->stJpeEncParams;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    *pu32PicWidth  = pstJpeParams->stJpeResolutionParams.u32Width;
    *pu32PicHeight = pstJpeParams->stJpeResolutionParams.u32Height;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return 0;
}

static void _JpeSetInOutParams(JpeCtx_t *pJpeCtx, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf, ST_JpeCtxInOutBufParams *pstJpexInOutBufParams)
{
    ST_JpeEncParams *pstJpeParams = &pJpeCtx->stJpeEncParams;

    switch (pstInOutBuf->eInputMode)
    {
        case 0:
            pstJpexInOutBufParams->eInputMode  = VENC_INPUT_NORMAL;
            pstJpexInOutBufParams->u8HskEnable = 0;
            break;
        case 1:
            pstJpexInOutBufParams->eInputMode  = VENC_INPUT_RING;
            pstJpexInOutBufParams->u8HskEnable = pstInOutBuf->u8HskMode;
            break;
        case 2:
            pstJpexInOutBufParams->eInputMode  = VENC_INPUT_IMI;
            pstJpexInOutBufParams->u8HskEnable = pstInOutBuf->u8HskMode;
            break;
        default:
            break;
    }
    pstJpexInOutBufParams->u32Pitch                = pstInOutBuf->u32InputYUVBuf1Stride;
    pstJpexInOutBufParams->u64miuYInputAddr        = pstInOutBuf->phyInputYUVBuf1;
    pstJpexInOutBufParams->u64miuCInputAddr        = pstInOutBuf->phyInputYUVBuf2;
    pstJpexInOutBufParams->pCmdq                   = pstInOutBuf->pCmdQ;
    pstJpexInOutBufParams->u16FrameIndex           = HalVcodecMathUintClip3(0, 15, pstInOutBuf->u16FrameIdx);
    pstJpexInOutBufParams->u16RingStartLine        = 0;
    pstJpexInOutBufParams->u16RingHeight           = pstInOutBuf->u16RingBufHeight;
    pstJpexInOutBufParams->stJpeOutBuffer.pVirAddr = pstInOutBuf->pVirtOutputBuf;
    pstJpexInOutBufParams->stJpeOutBuffer.uMiuAddr = pstInOutBuf->phyOutputBuf;
    pstJpexInOutBufParams->stJpeOutBuffer.uBufSize = pstInOutBuf->u32OutputBufSize;
    pstJpeParams->stJpeFrameCfgParams.iQfOffset    = pstInOutBuf->s8QpOffset;
    pstJpexInOutBufParams->u32Gradient             = pstInOutBuf->u32Gradient;
}

MS_S32 MI_JPE_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf)
{
    JpeCtx_t *                 pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    JpeDev_t *                 pstJpeDev;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInst;
    CamOsTimespec_t            stTimer;

    if (pstJpeCtx == NULL || pstInOutBuf == NULL)
    {
        VenLogE("no ctx handle or no input ptr\n");
        return E_MHAL_ERR_NULL_PTR;
    }
    pstJpeDev = pstJpeCtx->pJpeDev;
    CamOsGetMonotonicTime(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime);
    g_stJpeDoneStart.u64TotalTime[0] +=
        JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stUtilizationCalcEnd, &pstJpeDev->stJpeDevMonitor.stEncodeStartTime);
    g_stJpeDoneStart.u64TotalTime[1] +=
        JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stUtilizationCalcEnd, &pstJpeDev->stJpeDevMonitor.stEncodeStartTime);
    pstJpeDev->u8JpeTimeOutIrqEnable = g_s32TimeOutIrqEnable;
    pstJpeDev->u8JpeHwCycleEnable    = g_s32HwFrameCycleEnable;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    _JpeSetInOutParams(pstJpeCtx, pstInOutBuf, &pstJpeCtx->stJpeCtxInOutBufParams);
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);

    if (DrvJpeCtxEncodeFrame(pstJpeCtx, pstInOutBuf->pstTaskInfo) != 0)
    {
        return -1;
    }

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstCmdQInst = pstJpeCtx->pCmdqInst;
    if (pstCmdQInst != NULL)
    {
        pstCmdQInst->MHAL_CMDQ_WriteRegCmdqMulti(pstCmdQInst, pstJpeCtx->pCmdqBuf, pstJpeCtx->u32CmdqCmdCount);
    }
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);

    CamOsGetMonotonicTime(&stTimer);
    pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[0].u64TotalFireTime += JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime, &stTimer);
    pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[1].u64TotalFireTime += JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime, &stTimer);
    return 0;
}

MS_S32 MI_JPE_Wrapper_BarrierOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    const u32                  u32BarrierCmdCnt = 15;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInst;
    int                        i         = JPE_BARRIER_RETRY;
    JpeCtx_t *                 pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    JpeDev_t *                 pstJpeDev;
    u32                        u32CmdCnt;

    if (pstJpeCtx == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    pstJpeDev = pstJpeCtx->pJpeDev;
    pstJpeCtx->stJpeCtxMonitor.u32BarrierIn++;

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstCmdQInst = pstJpeCtx->pCmdqInst;
    if (pstCmdQInst == NULL)
    {
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return 0;
    }

    do
    {
        if (pstCmdQInst->MHAL_CMDQ_CheckBufAvailable(pstCmdQInst, u32BarrierCmdCnt))
        {
            break;
        }
    } while (i--);
    if (i <= 0)
    {
        VenLogE("MHAL_CMDQ_CheckBufAvailable fail\n");
        CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
        return E_MHAL_ERR_NOBUF;
    }

    if (pstJpeCtx->u32DevId == 0)
    {
        pstCmdQInst->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdQInst, E_MHAL_CMDQEVE_JPE0_TRIG);
    }
    else
    {
        pstCmdQInst->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdQInst, E_MHAL_CMDQEVE_JPE1_TRIG);
    }

    u32CmdCnt = pstJpeCtx->u32CmdqCmdCount;
    JPE_CMDQ_WRITE_MASK(pstJpeDev->pstJpeIos->u64BaseAddr, 0x23, 0x1, 0, pstJpeDev->pu64CmdqBuf, pstJpeCtx->u32CmdqCmdCount);
    JPE_CMDQ_WRITE_MASK(pstJpeDev->pstJpeIos->u64BaseAddr, 0x00, 0xF0, 0xF0, pstJpeDev->pu64CmdqBuf, pstJpeCtx->u32CmdqCmdCount);
    JPE_CMDQ_WRITE_MASK(pstJpeDev->pstJpeIos->u64BaseAddr, 0x2B, 0x0, 0, pstJpeDev->pu64CmdqBuf, pstJpeCtx->u32CmdqCmdCount);
    JPE_CMDQ_WRITE_MASK(pstJpeDev->pstJpeIos->u64BaseAddr, 0x29, 0x7FF, 0, pstJpeDev->pu64CmdqBuf, pstJpeCtx->u32CmdqCmdCount);
    pstCmdQInst->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdQInst, (MHAL_CMDQ_MultiCmdBufMask_t *)&pstJpeDev->pu64CmdqBuf[u32CmdCnt],
                                                 pstJpeCtx->u32CmdqCmdCount - u32CmdCnt);
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
    pstJpeCtx->stJpeCtxMonitor.u32BarrierOut++;
    return 0;
}

static void _JpeStatisticsTime(JpeCtx_t *pstJpeCtx, u64 u64FrameSize, CamOsTimespec_t *pstTimerStart)
{
    CamOsTimespec_t       stTimer;
    u64                   u64TimerNsDiff;
    JpeDev_t *            pstJpeDev    = pstJpeCtx->pJpeDev;
    ST_JpeCtxMonitor *    pstMonitor   = &pstJpeCtx->stJpeCtxMonitor;
    ST_PerformanceStatic *pstDoneStart = &g_stJpeDoneStart;
    int                   i;
    u64                   u64DiffNs[2] = {2000000000ULL, 6000000000ULL};

    CamOsGetMonotonicTime(&stTimer);
    for (i = 0; i < 2; i++)
    {
        pstMonitor->stTimeRecorder[i].u64TotalByte += u64FrameSize;
        pstMonitor->stTimeRecorder[i].u32TotalFrame++;
        pstMonitor->stTimeRecorder[i].u64TotalTime += JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime, &stTimer);
        pstMonitor->stTimeRecorder[i].u64TotalIsrTime += pstJpeDev->stJpeDevMonitor.u64EncodeTotalNs;
        pstMonitor->stTimeRecorder[i].u64TotalIsrDoneTime += JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stIsrEndTime, &stTimer);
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
            CamOsMemcpy(&pstDoneStart->start[i], &stTimer, sizeof(CamOsTimespec_t));
            pstDoneStart->u32AvTime[i] =
                CamOsMathDivU64(pstDoneStart->u64TotalTime[i], pstDoneStart->u32TotalFrame[i] * JPE_NS_PER_10US, &g_u64Remainder);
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

            CamOsMemcpy(&pstRecorder->stRcCalcStart, &stTimer, sizeof(CamOsTimespec_t));
            pstRecorder->u32Kbps      = CamOsMathDivU64(u64Temp, u64TimerNsDiff << 10, &g_u64Remainder);
            pstRecorder->u64TotalByte = 0;
            u64Temp                   = pstRecorder->u32TotalFrame * 100 * JPE_NS_PER_SEC;
            pstRecorder->u32FpsX100   = CamOsMathDivU64(u64Temp, u64TimerNsDiff, &g_u64Remainder);
            pstRecorder->u32AvTimeMs  = CamOsMathDivU64(pstRecorder->u64TotalTime, pstRecorder->u32TotalFrame * JPE_NS_PER_10US, &g_u64Remainder);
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
    CamOsGetMonotonicTime(&pstJpeDev->stJpeDevMonitor.stUtilizationCalcEnd);
}

MS_S32 MI_JPE_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_EncResult_t *pstEncRet)
{
    JpeCtx_t *          pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    MS_S32              s32Ret;
    ST_JpeBitStreamInfo stStreamInfo = {0};
    CamOsTimespec_t     stTimerStart;

    if (pstJpeCtx == NULL || pstEncRet == NULL)
    {
        VenLogE("no ctx handle or no input ptr\n");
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
        pstEncRet->eStatus                   = 0x800000;
        s32Ret                               = 0;
    }
    else
    {
        pstEncRet->u32OutputBufUsed          = 0;
        pstEncRet->stFrameInfo.u32HeaderSize = 0;
        VenLogW("DrvJpeCtxEncodeDone Fail , %d\n", s32Ret);
        s32Ret = E_MHAL_ERR_ILLEGAL_PARAM;
    }
    _JpeStatisticsTime(pstJpeCtx, stStreamInfo.u32OutputSize, &stTimerStart);
    return s32Ret;
}

MS_S32 MI_JPE_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf)
{
    JpeDev_t *pstJpeDev = (JpeDev_t *)pstDevHandle;
    uint32    u32CtxId  = JPE_INVALID_CTX_ID;
    int       s32Err;

    if (pstJpeDev == NULL || pstAddOutBuf == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    s32Err = DrvJpeDevAddOutBuff(pstJpeDev, pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize, &u32CtxId);
    if (s32Err != 0)
    {
        return E_MHAL_ERR_UNEXIST;
    }
    return 0;
}

MS_S32 MI_JPE_Wrapper_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    JpeCtx_t *pstJpeCtx = (JpeCtx_t *)pstInstHandle;

    return DrvJpeCtxEncodeCancel(pstJpeCtx) ? -1 : 0;
}

MS_S32 MI_JPE_Wrapper_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam)
{
    if (pstParam == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    pstParam->stChannelBuf.u32Size = DrvJpeCtxQueryInternalBufferSize();
    return 0;
}

MS_S32 MI_JPE_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InstanceStatus_e *peEnStatus)
{
    JpeCtx_t *     pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    codec_status_e eStatus;

    eStatus = DrvJpeCtxCheckInstanceStatus(pstJpeCtx);
    switch (eStatus)
    {
        case CODEC_STATE_BUSY:
        case CODEC_STATE_OUTBUF_FULL:
        case CODEC_STATE_SLICE_DONE:
            *peEnStatus = E_MI_VENC_IMPL_TASK_BUSY;
            break;
        case CODEC_STATE_DONE:
            *peEnStatus = E_MI_VENC_IMPL_TASK_DONE;
            break;
        case CODEC_STATE_HW_TIMEOUT:
            *peEnStatus = E_MI_VENC_IMPL_TASK_HW_TIMEOUT;
            break;
        case CODEC_STATE_RING_FULL:
        case CODEC_STATE_DROP_FRAME:
            *peEnStatus = E_MI_VENC_IMPL_TASK_DROP;
            break;
        default:
            *peEnStatus = E_MI_VENC_IMPL_TASK_IDLE;
            break;
    }
    return 0;
}
