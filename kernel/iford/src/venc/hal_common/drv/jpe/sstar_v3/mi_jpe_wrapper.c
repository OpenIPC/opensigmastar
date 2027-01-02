#include "../../pub/mi_jpe_wrapper.h"
#include "common/mi_common_modparam.h"
#include "internal/kernel/mi_print.h"
#include "venc_init.h"
#include "mhal_cmdq.h"
#include "../../../../mi_venc_impl.h"
#include "../../../hal/common/inc/hal_math.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/iford/jpe/inc/hal_jpe_defs.h"
#include "../../../hal/iford/jpe/inc/hal_jpe_ios.h"
#include "cam_os_wrapper.h"
#include "inc/drv_jpe_ctx.h"
#include "inc/drv_jpe_dev.h"
#include "ms_platform.h"
#include "../../../../mi_venc_log.h"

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
static JpeDev_t *g_pstJpeDev[1];
static EncMMACB g_stJpeMMACB[1];

void MI_JPE_Wrapper_SetModParam(void)
{
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "JpeTimeOutIrqEnable", E_MI_MODPARAMTYPE_MI_S32, &g_s32TimeOutIrqEnable);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "JpeHwFrameCycleEnable", E_MI_MODPARAMTYPE_MI_S32, &g_s32HwFrameCycleEnable);
}

static u8 _JpeSpecForceDisable(void)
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
    JpeCtx_t *           pstJpeCtx;
    ST_JpeEncTask *      pstTask;
    ST_JpeDevIsrInfo     stJpeIsrInfo;
    MI_VENC_IMPL_Status_t stStatus;

    stStatus.phDev             = pPriv;
    stStatus.phyCurrInBuf      = 0;
    stStatus.phyCurrOutBuf     = 0;
    stStatus.u32CurrOutBufSize = 0;
    stStatus.u8PicQp           = 0;
    stStatus.pstTaskInfo       = NULL;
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
            if (stJpeIsrInfo.u32CtxId == JPE_INVALID_CTX_ID)
            {
                VenLogW("%s %d:get invalid CtxId 0x%x\n", __FUNCTION__, 0x8f, stJpeIsrInfo.u32CtxId);
                stStatus.eIrqSts = E_MI_VENC_IMPL_OTHERS;
                break;
            }
            pstJpeCtx = pstJpeDev->pJpeCtx[stJpeIsrInfo.u32CtxId];
            pstTask   = &pstJpeCtx->tEncTaskQueue[(JPE_IOS_READ(pstJpeDev->pstJpeIos->u64BaseAddr, 0x48) >> 8) & 0x3];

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
    MS_S32 MVar1;

    if (u32ClkRate == 0)
    {
        MVar1 = 3;
    }
    else
    {
        pstJpeDev = DrvJpeGetDeviceHandle(u32DevId);
        if (pstJpeDev == NULL)
        {
            VenLogE("invalid device Id %d\n",u32DevId);
            MVar1 = -1;
        }
        else
        {
            DrvJpeSetSStarClkRate(pstJpeDev,u32ClkRate);
            MVar1 = 0;
        }
    }
    return MVar1;
}

MS_S32 MI_JPE_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle)
{
    uint8 uVar1;
    JpeDev_t *pJVar2;
    int iVar3;
    MS_S32 MVar4;

    pJVar2 = DrvJpeGetDeviceHandle(u32DevId);
    MVar4 = 0;
    *ppstDevHandle = (MHAL_VENC_DEV_HANDLE)0x0;
    if (pJVar2 == NULL)
    {
        pJVar2 = DrvJpeDevCreate(u32DevId);
        if (pJVar2 != NULL)
        {
            pJVar2->u32DevId = u32DevId;
            uVar1 = _DrvJpeCheckSpecDisable();
            pJVar2->u8LoadQns = 1;
            pJVar2->u8SpecCheckNeed = uVar1;
            iVar3 = DrvJpeClkInit(pJVar2,u32DevId);
            if (iVar3 == 0)
            {
                pJVar2->pstJpeMMACB = g_stJpeMMACB + u32DevId;
                CamOsGetMonotonicTime(g_stJpeDoneStart.start);
                CamOsGetMonotonicTime(g_stJpeDoneStart.start + 1);
                g_pstJpeDev[u32DevId] = pJVar2;
                *ppstDevHandle = pJVar2;
                return 0;
            }
            VenLogE("jpe_dev get source clk failed!\n");
            DrvJpeDevDestroy(pJVar2);
            CamOsMemRelease(pJVar2);
            g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
        }
        MVar4 = 3;
    }
    else
    {
        *ppstDevHandle = pJVar2;
        pJVar2->iDevUsers = pJVar2->iDevUsers + 1;
    }
    return MVar4;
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
    if (pstDevHandle != (MHAL_VENC_DEV_HANDLE)0x0)
    {
        *(u8 *)((int)pstDevHandle + 0x2f0) = 1;
        return 0;
    }
    return 6;
}

MS_S32 MI_JPE_Wrapper_ForcePower(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_U8 u8On)
{
    MS_S32 MVar1;
    JpeDev_t *pstJpeDev = (void *)pstDevHandle;

    if (pstJpeDev == NULL)
    {
        MVar1 = 6;
    }
    else
    {
        CamOsMutexLock(&pstJpeDev->stStreamMutex);
        pstJpeDev->s32StreamMutexRef = pstJpeDev->s32StreamMutexRef + 1;
        DrvJpeDevPowerOn(pstJpeDev,u8On != 0,0);
        CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
        MVar1 = 0;
        pstJpeDev->s32StreamMutexRef = pstJpeDev->s32StreamMutexRef + -1;
    }
    return MVar1;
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
    void *p0;
    int iVar1;
    u32 uVar2;
    int iVar3;
    MS_S32 MVar4;
    JpeDev_t *pstJpeDev;
    JpeRegIndex_t stRegIndex;

    pstJpeDev = NULL;
    p0 = DrvVencOfFindCompatibleNode(NULL,NULL,"sstar,cedric-jpe");
    iVar1 = DrvVencOfDeviceIsAvailable(p0);
    if (iVar1 == 0)
    {
        iVar1 = -0x13;
        VenLogE("jpe hw device is unavailable\n");
    }
    else
    {
        MVar4 = MI_JPE_Wrapper_CreateDevice(0,(void **)&pstJpeDev);
        if (MVar4 == 0)
        {
            stRegIndex.s32Id = MVar4;
            iVar1 = DrvVencCamOfAddressToResource(p0,0,&stRegIndex.base,&stRegIndex.size);
            if (iVar1 == 0)
            {
                stRegIndex.base = (void *)((int)stRegIndex.base + -0x22000000);
                uVar2 = DrvVencCamOfIrqToResource(p0,0,NULL);
                pstJpeDev->uIrqNum = uVar2;
                iVar3 = DrvJpeDevSetBank(pstJpeDev,&stRegIndex);
                if (iVar3 == 0)
                {
                    uVar2 = CamOsIrqRequest(pstJpeDev->uIrqNum,DrvJpeIsrProcess,"jpe_isr",pstJpeDev);
                    if (uVar2 == 0)
                    {
                        VenLogOut("mhal module [jpeg] init\n");
                        g_s32VenMemProbeAllcCnt = g_s32VenMemAllcReleaseCnt;
                        return 0;
                    }
                    VenLogE("func:%s line:%d dev[%d] request_irq FAIL irqNum:%d\n", "MI_JPE_WRAPPER_DriverProbe",0x1d6,0,pstJpeDev->uIrqNum);
                    iVar1 = 0;
                }
                else
                    VenLogE("pstJpeDeviceNode set source bank failed\n");
            }
            else
                VenLogE("%s:%d get regs bank err.\n","MI_JPE_WRAPPER_DriverProbe",0x1c0);
        }
        else
        {
            iVar1 = -0x16;
            VenLogE("create jpe device failed\n");
        }
        MI_JPE_WRAPPER_DriverRemove();
        VenLogE("jpe driver probe failed\n");
    }
    return iVar1;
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

MS_S32 MI_JPE_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MI_VENC_IMPL_Dev_e eCodecType, MI_U32 u32InstId)
{
    JpeDev_t *     pstJpeDev = (JpeDev_t *)pstDevHandle;
    JpeCtx_t *     pstJpeCtx;
    MHAL_ErrCode_e eError = 0;

    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    pstJpeCtx = DrvJpeCtxAcquire(pstJpeDev, u32InstId);
    if (pstJpeCtx == NULL)
    {
        VenLogE("%s:%d DrvJpeCtxAcquire Fail\n", __FUNCTION__, 0x225);
        eError = E_MHAL_ERR_BUSY;
        goto CREATE_FAIL;
    }
    pstJpeDev->nRefCount++;
    *ppstInstHandle = (MHAL_VENC_INST_HANDLE)pstJpeCtx;
    return 0;

CREATE_FAIL:
    DrvJpeCtxRelease(pstJpeCtx);
    VenLogE("%s:%d\n", __FUNCTION__, 0x231);
    return eError;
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
    u8 uVar1;
    JpeCtx_t *pstJpeCtx = (void *)pstInstHandle;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    CamOsMemcpy(&pstJpeCtx->stJpeEncParams.stJpeRcParams,&pstJpeUserParams->stJpeRcParams,0xa0);
    pstJpeCtx->stJpeEncParams.u32ParamsOperation = pstJpeCtx->stJpeEncParams.u32ParamsOperation | 4;
    uVar1 = _JpeSpecForceDisable();
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return -(u32)(uVar1 != 0);
}

MS_S32 MI_JPE_Wrapper_SetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32Width, MI_U32 u32Height, MI_SYS_PixelFormat_e eInputFormat)
{
    u8 uVar1;
    E_JPE_RAW_FORMAT EVar2;
    JpeCtx_t *pstJpeCtx = (void *)pstInstHandle;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32CropW = u32Width;
    pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32CropH = u32Height;
    pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32CropOffsetX = 0;
    pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32CropOffsetY = 0;
    pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32Width = u32Width;
    pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32Height = u32Height;
    if (eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
    {
        EVar2 = JPE_RAW_NV21;
    LAB_6002f18c:
        pstJpeCtx->stJpeEncParams.stJpeResolutionParams.eRawFormat = EVar2;
    }
    else
    {
        if (eInputFormat < E_MI_SYS_PIXEL_FRAME_YUV_TILE_420)
        {
            if (eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
                pstJpeCtx->stJpeEncParams.stJpeResolutionParams.eRawFormat = JPE_RAW_YUYV;
                goto LAB_6002f190;
            }
            if (eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                EVar2 = JPE_RAW_NV12;
                goto LAB_6002f18c;
            }
        }
        else if (eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
        {
            EVar2 = JPE_RAW_YVYU;
            goto LAB_6002f18c;
        }
        DBG_ERR(665, "jpe error format:%d\n", eInputFormat);
    }
LAB_6002f190:
    pstJpeCtx->stJpeEncParams.u32ParamsOperation = pstJpeCtx->stJpeEncParams.u32ParamsOperation | 2;
    uVar1 = _JpeSpecForceDisable();
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return -(u32)(uVar1 != 0);
}

MS_S32 MI_JPE_Wrapper_SetCrop(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_Rect_t *pstCropRect)
{
    u8 uVar1;
    JpeCtx_t *pstJpeCtx = (void *)pstInstHandle;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32CropW = pstCropRect->u32Width;
    pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32CropH = pstCropRect->u32Height;
    pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32CropOffsetX = pstCropRect->u32Left;
    pstJpeCtx->stJpeEncParams.stJpeResolutionParams.u32CropOffsetY = pstCropRect->u32Top;
    pstJpeCtx->stJpeEncParams.u32ParamsOperation = pstJpeCtx->stJpeEncParams.u32ParamsOperation | 2;
    uVar1 = _JpeSpecForceDisable();
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return -(u32)(uVar1 != 0);
}

MS_S32 MI_JPE_Wrapper_SetInputCompressMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_SYS_CompressMode_e eCompressMode)
{
    s32 s32Ret = 0;

    return s32Ret;
}

MS_S32 MI_JPE_Wrapper_StreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam)
{
    u8 uVar1;
    int iVar2;
    MS_S32 MVar3;
    ST_JpeBuffer stInternalBuf;
    ST_JpeBuffer stBspRingBuf;
    ST_JpeBuffer stTmpBspRingBuf;
    JpeCtx_t *pstJpeCtx = (void *)pstInstHandle;

    uVar1 = _JpeSpecForceDisable();
    if (uVar1 == 0)
    {
        CamOsMemset(&stInternalBuf,0,0x18);
        CamOsMemset(&stBspRingBuf,0,0x18);
        CamOsMemset(&stTmpBspRingBuf,0,0x18);
        if (pstParam->stOutputEsRringBuf.pVirtualAddress != NULL)
            _DrvJpeCovertBuffer(&stBspRingBuf,&pstParam->stOutputEsRringBuf);
        if (pstParam->stChannelBuf.pVirtualAddress != NULL)
            _DrvJpeCovertBuffer(&stInternalBuf,&pstParam->stChannelBuf);
        if (pstParam->stTmpOutputEsRringBuf.pVirtualAddress != NULL)
            _DrvJpeCovertBuffer(&stTmpBspRingBuf,&pstParam->stTmpOutputEsRringBuf);
        iVar2 = DrvJpeCtxStreamOn(pstJpeCtx,1,&stInternalBuf,&stBspRingBuf,&stTmpBspRingBuf);
        if (iVar2 == -1)
        {
            MVar3 = 0x12;
        }
        else
            MVar3 = 0;
    }
    else
        MVar3 = 8;
    return MVar3;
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
    uint32 uVar1;
    MI_VENC_IMPL_InputMode_e MVar2;
    input_mode_e iVar3;
    u32 uVar4;

    MVar2 = pstInOutBuf->eInputMode;
    if (MVar2 == E_MI_VENC_IMPL_INPUT_RING)
    {
        iVar3 = VENC_INPUT_RING;
    }
    else if (MVar2 == E_MI_VENC_IMPL_INPUT_IMI)
    {
        iVar3 = VENC_INPUT_IMI;
    }
    else
    {
        if (MVar2 != E_MI_VENC_IMPL_INPUT_NORMAL)
            goto LAB_6002e82c;
        iVar3 = VENC_INPUT_NORMAL;
    }
    pstJpexInOutBufParams->eInputMode = iVar3;
LAB_6002e82c:
    pstJpexInOutBufParams->u32Pitch = pstInOutBuf->u32InputYUVBuf1Stride;
    uVar4 = *(u32 *)((int)&pstInOutBuf->phyInputYUVBuf1 + 4);
    *(int *)&pstJpexInOutBufParams->u64miuYInputAddr = (int)pstInOutBuf->phyInputYUVBuf1;
    *(u32 *)((int)&pstJpexInOutBufParams->u64miuYInputAddr + 4) = uVar4;
    uVar4 = *(u32 *)((int)&pstInOutBuf->phyInputYUVBuf2 + 4);
    *(int *)&pstJpexInOutBufParams->u64miuCInputAddr = (int)pstInOutBuf->phyInputYUVBuf2;
    *(u32 *)((int)&pstJpexInOutBufParams->u64miuCInputAddr + 4) = uVar4;
    pstJpexInOutBufParams->pCmdq = pstInOutBuf->pCmdQ;
    uVar1 = HalVcodecMathUintClip3(0,0xf,(u32)pstInOutBuf->u16FrameIdx);
    pstJpexInOutBufParams->u16FrameIndex = (u16)uVar1;
    pstJpexInOutBufParams->u16RingStartLine = pstInOutBuf->u16RingBufStartline;
    pstJpexInOutBufParams->u8HskEnable = pstInOutBuf->u8HskMode;
    pstJpexInOutBufParams->u16RingHeight = pstInOutBuf->u16RingBufHeight;
    pstJpexInOutBufParams->stJpeOutBuffer.pVirAddr = pstInOutBuf->pVirtOutputBuf;
    uVar4 = *(u32 *)((int)&pstInOutBuf->phyOutputBuf + 4);
    *(int *)&pstJpexInOutBufParams->stJpeOutBuffer.uMiuAddr = (int)pstInOutBuf->phyOutputBuf;
    *(u32 *)((int)&pstJpexInOutBufParams->stJpeOutBuffer.uMiuAddr + 4) = uVar4;
    pstJpexInOutBufParams->stJpeOutBuffer.uBufSize = pstInOutBuf->u32OutputBufSize;
    pstJpexInOutBufParams->u8RgnAttached = pstInOutBuf->u8RgnAttached;
    pJpeCtx->stJpeEncParams.stJpeFrameCfgParams.iQfOffset = (int)pstInOutBuf->s8QpOffset;
    pstJpexInOutBufParams->u32Gradient = pstInOutBuf->u32Gradient;
}

MS_S32 MI_JPE_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf)
{
    s64 lVar1;
    u32 uVar2;
    u32 uVar3;
    s32 sVar4;
    void *pvVar5;
    u32 uVar6;
    void *pvVar7;
    int iVar8;
    u32 uVar9;
    u32 uVar10;
    u32 uVar11;
    int iVar12;
    int iVar13;
    MS_S32 MVar14;
    MI_BOOL bVar15;
    CamOsTimespec_t stTimer;
    JpeCtx_t *pstJpeCtx = (void *)pstInstHandle;

    if ((pstJpeCtx == NULL) || (pstInOutBuf == NULL))
    {
        MVar14 = 6;
        VenLogE("no ctx handle or no input ptr\n");
    }
    else
    {
        pvVar7 = pstJpeCtx->pJpeDev;
        CamOsGetMonotonicTime((void *)((int)pvVar7 + 0x2b8));
        lVar1 = (u64)(*(u32 *)((int)pvVar7 + 0x2b8) - *(u32 *)((int)pvVar7 + 0x2a8)) * 1000000000;
        uVar6 = (u32)lVar1;
        uVar2 = *(u32 *)((int)pvVar7 + 0x2c0) - *(u32 *)((int)pvVar7 + 0x2b0);
        uVar3 = uVar6 + uVar2;
        iVar8 = ((*(int *)((int)pvVar7 + 700) - *(int *)((int)pvVar7 + 0x2ac)) - (u32)(*(u32 *)((int)pvVar7 + 0x2b8) < *(u32 *)((int)pvVar7 + 0x2a8))) * 1000000000 + (int)((u64)lVar1 >> 0x20) + ((*(int *)((int)pvVar7 + 0x2c4) - *(int *)((int)pvVar7 + 0x2b4)) - (u32)(*(u32 *)((int)pvVar7 + 0x2c0) < *(u32 *)((int)pvVar7 + 0x2b0))) + (u32)((u32)(uVar6) + (u32)(uVar2) < (u32)(uVar6));
        bVar15 = ((u32)((u32)g_stJpeDoneStart.u64TotalTime[0]) + (u32)(uVar3) < (u32)((u32)g_stJpeDoneStart.u64TotalTime[0]));
        *(u32 *)&g_stJpeDoneStart.u64TotalTime[0] = (u32)g_stJpeDoneStart.u64TotalTime[0] + uVar3;
        *(u32 *)((char *)&g_stJpeDoneStart.u64TotalTime[0] + 4) = iVar8 + *(u32 *)((char *)&g_stJpeDoneStart.u64TotalTime[0] + 4) + (u32)bVar15;
        bVar15 = ((u32)((u32)g_stJpeDoneStart.u64TotalTime[1]) + (u32)(uVar3) < (u32)((u32)g_stJpeDoneStart.u64TotalTime[1]));
        *(u32 *)&g_stJpeDoneStart.u64TotalTime[1] = (u32)g_stJpeDoneStart.u64TotalTime[1] + uVar3;
        *(u32 *)((char *)&g_stJpeDoneStart.u64TotalTime[1] + 4) = *(u32 *)((char *)&g_stJpeDoneStart.u64TotalTime[1] + 4) + iVar8 + (u32)bVar15;
        *(s8 *)((int)pvVar7 + 0x2f1) = (s8)g_s32TimeOutIrqEnable;
        *(s8 *)((int)pvVar7 + 0x2f2) = (s8)g_s32HwFrameCycleEnable;
        CamOsMutexLock(&pstJpeCtx->stParamsMutex);
        _JpeSetInOutParams(pstJpeCtx,pstInOutBuf,&pstJpeCtx->stJpeCtxInOutBufParams);
        CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
        sVar4 = DrvJpeCtxEncodeFrame(pstJpeCtx,pstInOutBuf->pstTaskInfo);
        if (sVar4 == 0)
        {
            CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
            pvVar5 = pstJpeCtx->pCmdqInst;
            if (pvVar5 != NULL)
                (*(MI_S32 (**)(void *, void *, MI_U16))((u8 *)pvVar5 + 0x2c))(pvVar5,pstJpeCtx->pCmdqBuf,(short)pstJpeCtx->u32CmdqCmdCount);
            CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
            CamOsGetMonotonicTime(&stTimer);
            uVar2 = (u32)pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[0].u64TotalFireTime;
            iVar8 = *(int *)((int)&pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[0].u64TotalFireTime + 4 );
            uVar9 = *(u32 *)((int)pvVar7 + 0x2c0);
            iVar12 = *(int *)((int)pvVar7 + 0x2c4);
            uVar3 = (u32)stTimer.nNanoSec + uVar2;
            uVar6 = uVar3 - uVar9;
            uVar10 = *(u32 *)((int)pvVar7 + 0x2b8);
            iVar13 = *(int *)((int)pvVar7 + 700);
            lVar1 = (u64)((u32)stTimer.nSec - uVar10) * 1000000000;
            uVar11 = (u32)lVar1;
            *(u32 *)&pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[0].u64TotalFireTime = uVar6 + uVar11 ;
            *(u32 *)((int)&pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[0].u64TotalFireTime + 4) = ((*(u32 *)((char *)&stTimer.nSec + 4) - iVar13) - (u32)((u32)stTimer.nSec < uVar10)) * 1000000000 + (int)((u64)lVar1 >> 0x20) + (((*(u32 *)((char *)&stTimer.nNanoSec + 4) + iVar8 + (u32)((u32)((u32)stTimer.nNanoSec) + (u32)(uVar2) < (u32)((u32)stTimer.nNanoSec))) - iVar12) - (u32)(uVar3 < uVar9)) + (u32)((u32)(uVar6) + (u32)(uVar11) < (u32)(uVar6));
            uVar2 = (u32)pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[1].u64TotalFireTime;
            iVar8 = *(int *)((int)&pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[1].u64TotalFireTime + 4 );
            uVar11 = *(u32 *)((int)pvVar7 + 0x2c0);
            iVar13 = *(int *)((int)pvVar7 + 0x2c4);
            uVar6 = (u32)stTimer.nNanoSec + uVar2;
            uVar3 = *(u32 *)((int)pvVar7 + 0x2b8);
            iVar12 = *(int *)((int)pvVar7 + 700);
            uVar9 = uVar6 - uVar11;
            lVar1 = (u64)((u32)stTimer.nSec - uVar3) * 1000000000;
            uVar10 = (u32)lVar1;
            *(u32 *)&pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[1].u64TotalFireTime = uVar9 + uVar10 ;
            *(u32 *)((int)&pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[1].u64TotalFireTime + 4) = ((*(u32 *)((char *)&stTimer.nSec + 4) - iVar12) - (u32)((u32)stTimer.nSec < uVar3)) * 1000000000 + (int)((u64)lVar1 >> 0x20) + (((iVar8 + *(u32 *)((char *)&stTimer.nNanoSec + 4) + (u32)((u32)((u32)stTimer.nNanoSec) + (u32)(uVar2) < (u32)((u32)stTimer.nNanoSec))) - iVar13) - (u32)(uVar6 < uVar11)) + (u32)((u32)(uVar9) + (u32)(uVar10) < (u32)(uVar9));
            MVar14 = 0;
        }
        else
            MVar14 = -1;
    }
    return MVar14;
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
    ST_JpeBitStreamInfo stStreamInfo;
    CamOsTimespec_t     stTimerStart;

    if (pstEncRet == NULL)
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
