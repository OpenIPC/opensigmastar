#include "mi_common_modparam.h"
#include "mi_print.h"
#include "mhal_cmdq.h"
#include "mi_venc_impl.h"
#include "hal_math.h"
#include "hal_vcodec_common.h"
#include "mhve_def.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_ios.h"
#include "cam_os_wrapper.h"
#include "drv_jpe_ctx.h"
#include "drv_jpe_dev.h"
#include "drv_jpe_clk.h"
#include "drv_jpe_proc.h"
#include "drv_clock.h"
#include "venc_init.h"
#include "mi_venc_drvcfg.h"
#include "mi_jpe_wrapper.h"
#include "ms_platform.h"
#include "venc_macros.h"

#define JPE_MAX_DEVICE_NUM  1
#define JPE_CMDQ_BUF_LEN    1024
#define JPE_INVALID_CTX_ID  0xFF
#define JPE_NS_PER_10US     10000
#define JPE_NS_PER_SEC      1000000000ULL

#define JPE_TIMESPEC_DIFF_NS(start, stop) \
    ((u64)((stop)->nSec - (start)->nSec) * JPE_NS_PER_SEC + ((stop)->nNanoSec - (start)->nNanoSec))

#define JPE_CMDQ_WRITE_MASK(base, reg, value, mask, cmdq, cnt) \
    (cmdq)[(cnt)++] = ((u64)(((u32)(mask) << 16) | (value)) << 32) | ((((u32)(base) + ((reg) << 2)) & 0xFFFFFF) >> 1)

static MHVE_DEF_PerformanceStatic_t g_stJpeDoneStart;
static HAL_VCODEC_COMMON_MMACB_t    g_stJpeMMACB[JPE_MAX_DEVICE_NUM];
static DRV_JPE_DEV_JpeDev_t *       g_pstJpeDev[JPE_MAX_DEVICE_NUM];
int                                 g_s32TimeOutIrqEnable = 1;
int                                 g_s32HwFrameCycleEnable;
int                                 g_s32JpeDpiWidth;
int                                 g_s32JpeDpiHeight;
int                                 g_s32JpeDpiDensityUnit;
int                                 g_s32JpeDpiValue;

static void _MI_JPE_WRAPPER_SetInternalDebugModParam(void)
{
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "JpeDpiWidth", E_MI_MODPARAMTYPE_MI_S32, &g_s32JpeDpiWidth);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "JpeDpiHeight", E_MI_MODPARAMTYPE_MI_S32, &g_s32JpeDpiHeight);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "JpeDpiDensityUnit", E_MI_MODPARAMTYPE_MI_S32, &g_s32JpeDpiDensityUnit);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "JpeDpiValue", E_MI_MODPARAMTYPE_MI_S32, &g_s32JpeDpiValue);
}

void MI_JPE_WRAPPER_SetModParam(void)
{
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "JpeTimeOutIrqEnable", E_MI_MODPARAMTYPE_MI_S32, &g_s32TimeOutIrqEnable);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "JpeHwFrameCycleEnable", E_MI_MODPARAMTYPE_MI_S32, &g_s32HwFrameCycleEnable);
    _MI_JPE_WRAPPER_SetInternalDebugModParam();
}

static u8 _MI_JPE_WRAPPER_SpecForceDisable(JpeCtx_t *pstJpeCtx)
{
    return 0;
}

static DRV_JPE_DEV_JpeDev_t *_MI_JPE_WRAPPER_GetDeviceHandle(uint32 u32DevId)
{
    if (u32DevId >= JPE_MAX_DEVICE_NUM)
    {
        HAL_VCODEC_COMMON_VenLogE("uDevId = %d, get jpe device error\n", u32DevId);
        return NULL;
    }
    return g_pstJpeDev[u32DevId];
}

static void _MI_JPE_WRAPPER_IsrProcess(uint32 u32Irq, void *pPriv)
{
    DRV_JPE_DEV_JpeDev_t *           pstJpeDev = pPriv;
    HAL_JPE_DEFS_EncTask_t *      pstTask;
    DRV_JPE_DEV_IsrInfo_t     stJpeIsrInfo;
    MI_VENC_IMPL_Status_t stStatus;

    stStatus.phDev             = pPriv;
    stStatus.phyCurrInBuf      = 0;
    stStatus.phyCurrOutBuf     = 0;
    stStatus.u32CurrOutBufSize = 0;
    stStatus.u8PicQp           = 0;
    stStatus.pstTaskInfo       = NULL;
    CamOsMemset(&stJpeIsrInfo, 0, sizeof(DRV_JPE_DEV_IsrInfo_t));
    stJpeIsrInfo.u32CtxId = JPE_INVALID_CTX_ID;
    DRV_JPE_DEV_Isr(pstJpeDev, &stJpeIsrInfo);
    pstJpeDev->stJpeDevMonitor.u32IsrCnt++;
    switch (stJpeIsrInfo.eIrqSts)
    {
        case E_CODEC_STATE_DONE:
            CamOsGetMonotonicTime(&pstJpeDev->stJpeDevMonitor.stIsrEndTime);
            pstJpeDev->stJpeDevMonitor.u64EncodeTotalNs =
                JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime, &pstJpeDev->stJpeDevMonitor.stIsrEndTime);
            stStatus.eIrqSts = E_MI_VENC_IMPL_FRM_DONE;
            pstJpeDev->stJpeDevMonitor.u32IsrDoneCnt++;
            break;
        case E_CODEC_STATE_BSBUF_EMPTY:
        case E_CODEC_STATE_SLICE_DONE:
        case E_CODEC_STATE_BSBUF_OVERFLOW:
            pstTask = DRV_JPE_DEV_GetHwTask(pstJpeDev, stJpeIsrInfo.u32CtxId);
            if (pstTask == NULL)
            {
                HAL_VCODEC_COMMON_VenLogW("%s %d:get invalid CtxId 0x%x\n", __FUNCTION__, 187, stJpeIsrInfo.u32CtxId);
                stStatus.eIrqSts = E_MI_VENC_IMPL_OTHERS;
                break;
            }
            stStatus.u8PicQp           = pstTask->u8FrameQf;
            stStatus.phyCurrInBuf      = stJpeIsrInfo.u64PhyInAddr;
            stStatus.phyCurrOutBuf     = stJpeIsrInfo.u64OutputStartAddr;
            stStatus.u32CurrOutBufSize = stJpeIsrInfo.u32EncodeBufSize;
            stStatus.pstTaskInfo       = pstTask->pstTaskInfo;
            if (stJpeIsrInfo.eIrqSts == E_CODEC_STATE_BSBUF_EMPTY)
            {
                stStatus.eIrqSts = E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN;
                pstJpeDev->stJpeDevMonitor.u32IsrBufFullCnt++;
            }
            else if (stJpeIsrInfo.eIrqSts == E_CODEC_STATE_SLICE_DONE)
            {
                stStatus.eIrqSts = E_MI_VENC_IMPL_SLICE_DONE;
            }
            else if (stJpeIsrInfo.eIrqSts == E_CODEC_STATE_BSBUF_OVERFLOW)
            {
                stStatus.eIrqSts = E_MI_VENC_IMPL_BSPOBUF_OVERFLOW;
                pstJpeDev->stJpeDevMonitor.u32IsrBspOverflowCnt++;
            }
            break;
        case E_CODEC_STATE_RING_FULL:
            stStatus.eIrqSts = E_MI_VENC_IMPL_RING_FULL;
            pstJpeDev->stJpeDevMonitor.u32IsrRingFullCnt++;
            break;
        case E_CODEC_STATE_HW_TIMEOUT:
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

static uint8 _MI_JPE_WRAPPER_CheckSpecDisable(void)
{
    uint8 ret = 0;

    return ret;
}

static int _MI_JPE_WRAPPER_CovertBuffer(HAL_JPE_DEFS_JpeBuffer_t *pstBuf, MI_VENC_IMPL_Buffer_t *pstMiBuf)
{
    pstBuf->pVirAddr = pstMiBuf->pVirtualAddress;
    pstBuf->uMiuAddr = pstMiBuf->u64phyAddress;
    pstBuf->uBufSize = pstMiBuf->u32Size;
    return 0;
}

MS_S32 MI_JPE_WRAPPER_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = _MI_JPE_WRAPPER_GetDeviceHandle(u32DevId);

    *ppstDevHandle = NULL;
    if (pstJpeDev != NULL)
    {
        *ppstDevHandle = (MHAL_VENC_DEV_HANDLE)pstJpeDev;
        pstJpeDev->iDevUsers++;
        pstJpeDev->u8LoadQns = 1;
        return 0;
    }

    pstJpeDev = DRV_JPE_DEV_Create(u32DevId);
    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    pstJpeDev->u32DevId        = u32DevId;
    pstJpeDev->u8SpecCheckNeed = _MI_JPE_WRAPPER_CheckSpecDisable();
    pstJpeDev->u8LoadQns       = 1;
    if (DRV_JPE_CLK_Init(pstJpeDev, u32DevId) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("jpe_dev get source clk failed!\n");
        DRV_JPE_DEV_Destroy(pstJpeDev);
        VEN_MEM_FREE(pstJpeDev, 306);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }

    pstJpeDev->pstJpeMMACB = &g_stJpeMMACB[u32DevId];
    CamOsGetMonotonicTime(&g_stJpeDoneStart.start[0]);
    CamOsGetMonotonicTime(&g_stJpeDoneStart.start[1]);
    g_pstJpeDev[u32DevId] = pstJpeDev;
    *ppstDevHandle        = (MHAL_VENC_DEV_HANDLE)pstJpeDev;
    return 0;
}

MS_S32 MI_JPE_WRAPPER_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = (DRV_JPE_DEV_JpeDev_t *)pstDevHandle;
    uint32    u32DevId;

    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    u32DevId = pstJpeDev->u32DevId;
    if (DRV_JPE_DEV_Destroy(pstJpeDev) != 0)
    {
        return 0;
    }
    DRV_JPE_CLK_Deinit(pstJpeDev);
    g_pstJpeDev[u32DevId] = NULL;
    if (pstJpeDev->u32DevId < JPE_MAX_DEVICE_NUM)
    {
        CamOsMemset(&g_stJpeMMACB[pstJpeDev->u32DevId], 0, sizeof(HAL_VCODEC_COMMON_MMACB_t));
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogW("destroy dev %d error\n", pstJpeDev->u32DevId);
    }
    VEN_MEM_FREE(pstJpeDev, 323);
    return 0;
}

MS_S32 MI_JPE_WRAPPER_Suspend(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = (DRV_JPE_DEV_JpeDev_t *)pstDevHandle;

    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    if (DRV_JPE_DEV_CheckTaskEmpty(pstJpeDev) == -1)
    {
        HAL_VCODEC_COMMON_VenLogW("%s suspend with enqued task\n", __FILE__);
        return E_MHAL_ERR_BUSY;
    }
    if (pstJpeDev->uClkEnabled)
    {
        HAL_VCODEC_COMMON_VenLogW("%s clk on with no tasks, need check\n", __FILE__);
    }
    return 0;
}

MS_S32 MI_JPE_WRAPPER_Resume(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = (DRV_JPE_DEV_JpeDev_t *)pstDevHandle;

    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    pstJpeDev->u8LoadQns = 1;
    return 0;
}

MS_S32 MI_JPE_WRAPPER_ForcePower(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_U8 u8On)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = (DRV_JPE_DEV_JpeDev_t *)pstDevHandle;

    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef++;
    if (u8On)
    {
        DRV_JPE_DEV_PowerOn(pstJpeDev, 1, 0);
    }
    else
    {
        DRV_JPE_DEV_PowerOn(pstJpeDev, 0, 0);
    }
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    pstJpeDev->s32StreamMutexRef--;
    return 0;
}

MS_S32 MI_JPE_WRAPPER_DriverRemove(void)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev;
    u32       u32DevId = 0;

    pstJpeDev = _MI_JPE_WRAPPER_GetDeviceHandle(u32DevId);
    if (pstJpeDev != NULL)
    {
        if (pstJpeDev->uIrqNum)
        {
            CamOsIrqDisable(pstJpeDev->uIrqNum);
            CamOsIrqFree(pstJpeDev->uIrqNum, pstJpeDev);
            pstJpeDev->uIrqNum = 0;
        }
        MI_JPE_WRAPPER_DestroyDevice((MHAL_VENC_DEV_HANDLE)pstJpeDev);
    }
    HAL_VCODEC_COMMON_VenLogOut("mhal module [jpeg] deinit\n");
    return 0;
}

MS_S32 MI_JPE_WRAPPER_DriverProbe(void)
{
    int           s32Err    = 0;
    DRV_JPE_DEV_JpeDev_t *    pstJpeDev = NULL;
    DRV_JPE_DEV_RegIndex_t stRegIndex;
    u32           u32DevId = 0;
    void *        pDevNode;

    pDevNode = DrvVencOfFindCompatibleNode(NULL, NULL, "sgs,cedric-jpe");
    if (!DrvVencOfDeviceIsAvailable(pDevNode))
    {
        HAL_VCODEC_COMMON_VenLogE("jpe hw device is unavailable\n");
        return -19;
    }

    if (MI_JPE_WRAPPER_CreateDevice(u32DevId, (MHAL_VENC_DEV_HANDLE *)&pstJpeDev) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("create jpe device failed\n");
        s32Err = -22;
        goto PROBE_FAIL;
    }

    stRegIndex.s32Id = u32DevId;
    s32Err           = DrvVencCamOfAddressToResource(pDevNode, u32DevId, &stRegIndex.base, &stRegIndex.size);
    if (s32Err != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("%s:%d get regs bank err.\n", __FUNCTION__, 469);
        goto PROBE_FAIL;
    }
    stRegIndex.base    = (void *)IO_ADDRESS((u32)stRegIndex.base);
    if (DRV_JPE_DEV_SetBank(pstJpeDev, &stRegIndex) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("pstJpeDeviceNode set source bank failed\n");
        s32Err = -22;
        goto PROBE_FAIL;
    }
    pstJpeDev->uIrqNum = DrvVencCamOfIrqToResource(pDevNode, u32DevId, NULL);
    if (pstJpeDev->uIrqNum == 0)
    {
        HAL_VCODEC_COMMON_VenLogE("jpe device[%d] get irq failed:%d\n", u32DevId, pstJpeDev->uIrqNum);
        s32Err = -22;
        goto PROBE_FAIL;
    }
    if (CamOsIrqRequest(pstJpeDev->uIrqNum, _MI_JPE_WRAPPER_IsrProcess, "jpe_isr", pstJpeDev) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("func:%s line:%d dev[%d] request_irq FAIL irqNum:%d\n", __FUNCTION__, 491, u32DevId, pstJpeDev->uIrqNum);
        pstJpeDev->uIrqNum = 0;
        s32Err             = -22;
        goto PROBE_FAIL;
    }
    HAL_VCODEC_COMMON_VenLogOut("mhal module [jpeg] init\n");
    g_s32VenMemProbeAllcCnt = g_s32VenMemAllcReleaseCnt;
    return s32Err;

PROBE_FAIL:
    MI_JPE_WRAPPER_DriverRemove();
    HAL_VCODEC_COMMON_VenLogE("jpe driver probe failed\n");
    return s32Err;
}

MS_S32 MI_JPE_WRAPPER_SetDevMmaCb(MS_U32 u32DevId, MI_VENC_DRVCFG_DevConfig_t *pstDevCfg)
{
    MHAL_COMMON_ErrCode_e eError   = 0;
    HAL_VCODEC_COMMON_MMACB_t *     pstMmaCb = &g_stJpeMMACB[u32DevId];

    if (pstMmaCb->Alloc != NULL && pstMmaCb->Free != NULL && pstMmaCb->Map != NULL && pstMmaCb->Unmap != NULL && pstMmaCb->Flush != NULL)
    {
        HAL_VCODEC_COMMON_VenLogW("jpe MMA callback function duplicate registration Force OverWrite!!\n");
    }
    if (pstDevCfg->Map == NULL || pstDevCfg->Unmap == NULL || pstDevCfg->AllocMma == NULL || pstDevCfg->FreeMma == NULL || pstDevCfg->Flush == NULL)
    {
        HAL_VCODEC_COMMON_VenLogW("jpe set MMACb function is NULL\n");
    }
    pstMmaCb->Alloc = NULL;
    pstMmaCb->Free  = NULL;
    pstMmaCb->Map   = NULL;
    pstMmaCb->Unmap = NULL;
    pstMmaCb->Flush = (void *)pstDevCfg->Flush;
    return eError;
}

MS_S32 MI_JPE_WRAPPER_SetDevIsrCb(MHAL_VENC_DEV_HANDLE pstDevHandle, void *funcIsrCb)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = (DRV_JPE_DEV_JpeDev_t *)pstDevHandle;

    pstJpeDev->funcIsrCb = funcIsrCb;
    return 0;
}

MS_S32 MI_JPE_WRAPPER_DevReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_Reset_t *pstReset)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = (DRV_JPE_DEV_JpeDev_t *)pstDevHandle;

    DRV_JPE_DEV_Reset(pstJpeDev);
    pstReset->eResetResult = E_MI_VENC_IMPL_RESET_SUCCEED;
    return 0;
}

MS_S32 MI_JPE_WRAPPER_GetDevCmdqBufLen(MS_U32 *pu32CmdqBufLen)
{
    *pu32CmdqBufLen = JPE_CMDQ_BUF_LEN;
    return 0;
}

MS_S32 MI_JPE_WRAPPER_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MI_VENC_IMPL_Dev_e eCodecType,
                                     MI_U32 u32InstId)
{
    DRV_JPE_DEV_JpeDev_t *     pstJpeDev = (DRV_JPE_DEV_JpeDev_t *)pstDevHandle;
    JpeCtx_t *     pstJpeCtx;

    if (pstJpeDev == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    pstJpeCtx = DRV_JPE_CTX_Acquire(pstJpeDev, u32InstId);
    if (pstJpeCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("%s:%d DRV_JPE_CTX_Acquire Fail\n", __FUNCTION__, 572);
        CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
        return E_MHAL_ERR_BUSY;
    }
    pstJpeDev->nRefCount++;
    *ppstInstHandle = (MHAL_VENC_INST_HANDLE)pstJpeCtx;
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    return 0;
}

MS_S32 MI_JPE_WRAPPER_DestroyInstance(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    JpeCtx_t *pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    DRV_JPE_DEV_JpeDev_t *pstJpeDev;
    MHAL_COMMON_ErrCode_e eError = 0;

    if (pstJpeCtx == NULL)
    {
        return -1;
    }
    pstJpeDev = pstJpeCtx->pJpeDev;
    if (pstJpeDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("%s:%d device null\n", __FUNCTION__, 601);
        return -1;
    }
    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    if (DRV_JPE_CTX_Release(pstJpeCtx) == 0)
    {
        pstJpeDev->nRefCount--;
    }
    else
    {
        eError = -1;
    }
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    return eError;
}

MI_S32 MI_JPE_WRAPPER_SetUserData(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_UserData_t *pstUserData)
{
    return -1;
}

MI_S32 MI_JPE_WRAPPER_SetRestartInterval(MHAL_VENC_INST_HANDLE pstInstHandle, HAL_JPE_DEFS_EncParams_t *pstJpeUserParams)
{
    JpeCtx_t *       pstJpeCtx          = (JpeCtx_t *)pstInstHandle;
    HAL_JPE_DEFS_EncParams_t *pstJpeEncodeParams = &pstJpeCtx->stJpeEncParams;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    CamOsMemcpy(&pstJpeEncodeParams->stJpeRstMarkerParams, &pstJpeUserParams->stJpeRstMarkerParams, sizeof(HAL_JPE_DEFS_RstMarkerParams_t));
    pstJpeEncodeParams->u32ParamsOperation |= JPE_PARAMS_RST_INTERVAL;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return 0;
}

MI_S32 MI_JPE_WRAPPER_SetParamRc(MHAL_VENC_INST_HANDLE pstInstHandle, HAL_JPE_DEFS_EncParams_t *pstJpeUserParams)
{
    JpeCtx_t *       pstJpeCtx          = (JpeCtx_t *)pstInstHandle;
    HAL_JPE_DEFS_EncParams_t *pstJpeEncodeParams = &pstJpeCtx->stJpeEncParams;
    HAL_JPE_DEFS_RcParams_t * pstRcParams        = &pstJpeEncodeParams->stJpeRcParams;
    HAL_JPE_DEFS_RcParams_t * pstUserRcParams    = &pstJpeUserParams->stJpeRcParams;
    s32              s32Ret;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    CamOsMemcpy(pstRcParams, pstUserRcParams, sizeof(HAL_JPE_DEFS_RcParams_t));
    pstJpeEncodeParams->u32ParamsOperation |= JPE_PARAMS_RC;
    s32Ret = _MI_JPE_WRAPPER_SpecForceDisable(pstJpeCtx);
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return s32Ret ? -1 : 0;
}

MS_S32 MI_JPE_WRAPPER_SetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32Width, MI_U32 u32Height, MI_SYS_PixelFormat_e eInputFormat)
{
    JpeCtx_t *              pstJpeCtx           = (JpeCtx_t *)pstInstHandle;
    HAL_JPE_DEFS_EncParams_t *       pstJpeEncodeParams  = &pstJpeCtx->stJpeEncParams;
    HAL_JPE_DEFS_ResolutionParams_t *pstResolutionParams = &pstJpeEncodeParams->stJpeResolutionParams;
    s32                     s32Ret;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    switch (eInputFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            pstResolutionParams->eRawFormat = E_JPE_RAW_N_V12;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            pstResolutionParams->eRawFormat = E_JPE_RAW_N_V21;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            pstResolutionParams->eRawFormat = E_JPE_RAW_YUYV;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            pstResolutionParams->eRawFormat = E_JPE_RAW_YVYU;
            break;
        default:
            DBG_ERR(700, "jpe error format:%d\n", eInputFormat);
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
    s32Ret = _MI_JPE_WRAPPER_SpecForceDisable(pstJpeCtx);
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return s32Ret ? -1 : 0;
}

MS_S32 MI_JPE_WRAPPER_SetCrop(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_Rect_t *pstCropRect)
{
    s32                     s32Ret;
    JpeCtx_t *              pstJpeCtx           = (JpeCtx_t *)pstInstHandle;
    HAL_JPE_DEFS_EncParams_t *       pstJpeEncodeParams  = &pstJpeCtx->stJpeEncParams;
    HAL_JPE_DEFS_ResolutionParams_t *pstResolutionParams = &pstJpeEncodeParams->stJpeResolutionParams;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    pstResolutionParams->u32CropW       = pstCropRect->u32Width;
    pstResolutionParams->u32CropH       = pstCropRect->u32Height;
    pstResolutionParams->u32CropOffsetX = pstCropRect->u32Left;
    pstResolutionParams->u32CropOffsetY = pstCropRect->u32Top;
    pstJpeEncodeParams->u32ParamsOperation |= JPE_PARAMS_RESOLUTION;
    s32Ret = _MI_JPE_WRAPPER_SpecForceDisable(pstJpeCtx);
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return s32Ret ? -1 : 0;
}

MS_S32 MI_JPE_WRAPPER_SetInputCompressMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_SYS_CompressMode_e eCompressMode)
{
    s32 s32Ret = 0;

    return s32Ret;
}

MS_S32 MI_JPE_WRAPPER_StreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam)
{
    HAL_JPE_DEFS_JpeBuffer_t stInternalBuf;
    HAL_JPE_DEFS_JpeBuffer_t stBspRingBuf;
    JpeCtx_t *   pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    HAL_JPE_DEFS_JpeBuffer_t stTmpBspRingBuf;

    if (_MI_JPE_WRAPPER_SpecForceDisable(pstJpeCtx) != 0)
    {
        return E_MHAL_ERR_NOT_SUPPORT;
    }
    CamOsMemset(&stInternalBuf, 0, sizeof(HAL_JPE_DEFS_JpeBuffer_t));
    CamOsMemset(&stBspRingBuf, 0, sizeof(HAL_JPE_DEFS_JpeBuffer_t));
    CamOsMemset(&stTmpBspRingBuf, 0, sizeof(HAL_JPE_DEFS_JpeBuffer_t));
    if (pstParam->stOutputEsRringBuf.pVirtualAddress != NULL)
    {
        _MI_JPE_WRAPPER_CovertBuffer(&stBspRingBuf, &pstParam->stOutputEsRringBuf);
    }
    if (pstParam->stChannelBuf.pVirtualAddress != NULL)
    {
        _MI_JPE_WRAPPER_CovertBuffer(&stInternalBuf, &pstParam->stChannelBuf);
    }
    if (pstParam->stTmpOutputEsRringBuf.pVirtualAddress != NULL)
    {
        _MI_JPE_WRAPPER_CovertBuffer(&stTmpBspRingBuf, &pstParam->stTmpOutputEsRringBuf);
    }
    if (DRV_JPE_CTX_StreamOn(pstJpeCtx, 1, &stInternalBuf, &stBspRingBuf, &stTmpBspRingBuf) == -1)
    {
        return E_MHAL_ERR_BUSY;
    }
    return 0;
}

MS_S32 MI_JPE_WRAPPER_StreamOff(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    MHAL_COMMON_ErrCode_e eError    = 0;
    JpeCtx_t *     pstJpeCtx = (JpeCtx_t *)pstInstHandle;

    if (DRV_JPE_CTX_StreamOn(pstJpeCtx, 0, NULL, NULL, NULL) == -1)
    {
        eError = E_MHAL_ERR_BUSY;
    }
    return eError;
}

MI_S32 MI_JPE_WRAPPER_SetFrameConfig(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_FrameCfg_t *pstFrameCfg)
{
    JpeCtx_t *       pstJpeCtx    = (JpeCtx_t *)pstInstHandle;
    HAL_JPE_DEFS_EncParams_t *pstJpeParams = &pstJpeCtx->stJpeEncParams;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    pstJpeParams->stJpeFrameCfgParams.uFrmSizeThr = pstFrameCfg->u32IFrmSizeThr;
    pstJpeParams->u32ParamsOperation |= JPE_PARAMS_FRAME_CFG;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return 0;
}

MI_S32 MI_JPE_WRAPPER_SetJpeIfbc(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U8 u8Enable, MI_U32 u32TargetSize)
{
    JpeCtx_t *                 pstJpeCtx    = (JpeCtx_t *)pstInstHandle;
    HAL_JPE_DEFS_IfbcParams_t *pstJpeParams = &pstJpeCtx->stJpeEncParams.stJpeIfbcParams;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    if (pstJpeCtx->stJpeEncParams.stJpeRoiParams.u16RoiEnableBitMask)
    {
        HAL_VCODEC_COMMON_VenLogE("set roi, need close ifbc\n");
        pstJpeParams->u8Enable = 0;
    }
    else
    {
        pstJpeParams->u8Enable      = u8Enable;
        pstJpeParams->u32TargetSize = u32TargetSize;
    }
    pstJpeCtx->stJpeEncParams.u32ParamsOperation |= JPE_PARAMS_IFBC;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return 0;
}

MI_S32 MI_JPE_WRAPPER_SetJpeRoi(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_RoiMode_e eRoiMode, void *pCfg)
{
    JpeCtx_t *                       pstJpeCtx           = (JpeCtx_t *)pstInstHandle;
    HAL_JPE_DEFS_EncParams_t *       pstJpeParams        = &pstJpeCtx->stJpeEncParams;
    HAL_JPE_DEFS_ResolutionParams_t *pstResolutionParams = &pstJpeParams->stJpeResolutionParams;
    HAL_JPE_DEFS_RoiParams_t *       pJpeRoiParams       = &pstJpeParams->stJpeRoiParams;
    uint32                           u32WAlignMcuUnit;
    uint32                           u32HAlignMcuUnit;
    uint32                           u32Idx;
    MI_VENC_JpegRoiCfg_t *           pstParam = (MI_VENC_JpegRoiCfg_t *)pCfg;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    if (pstParam == NULL)
    {
        CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
        return -1;
    }
    u32Idx = pstParam->u32Index;
    if (pstParam->bEnable)
    {
        pJpeRoiParams->u16RoiEnableBitMask |= 1 << u32Idx;
        pJpeRoiParams->u32RoiLevel &= ~(3 << (u32Idx * 2));
        pJpeRoiParams->u32RoiLevel |= (pstParam->u8Level & 3) << (u32Idx * 2);
        u32WAlignMcuUnit = 4;
        if (pstResolutionParams->eRawFormat == E_JPE_RAW_YUYV || pstResolutionParams->eRawFormat == E_JPE_RAW_YVYU)
        {
            u32HAlignMcuUnit = 3;
        }
        else
        {
            u32HAlignMcuUnit = 4;
        }
        pJpeRoiParams->stJpeRoiData[u32Idx].u16McuLeftTopX     = pstParam->stRect.u32Left >> u32WAlignMcuUnit;
        pJpeRoiParams->stJpeRoiData[u32Idx].u16McuLeftTopY     = pstParam->stRect.u32Top >> u32HAlignMcuUnit;
        pJpeRoiParams->stJpeRoiData[u32Idx].u16McuRightBottomX = ((pstParam->stRect.u32Left + pstParam->stRect.u32Width) >> u32WAlignMcuUnit) - 1;
        pJpeRoiParams->stJpeRoiData[u32Idx].u16McuRightBottomY = ((pstParam->stRect.u32Top + pstParam->stRect.u32Height) >> u32HAlignMcuUnit) - 1;
    }
    else
    {
        pJpeRoiParams->u16RoiEnableBitMask &= ~(1 << u32Idx);
        pJpeRoiParams->u32RoiLevel &= ~(3 << (u32Idx * 2));
    }
    if (pJpeRoiParams->u16RoiEnableBitMask && pstJpeParams->stJpeIfbcParams.u8Enable)
    {
        pstJpeParams->stJpeIfbcParams.u8Enable = 0;
        pstJpeParams->u32ParamsOperation |= JPE_PARAMS_IFBC;
        HAL_VCODEC_COMMON_VenLogW(" roi enable, close ifbc \n");
    }
    pstJpeParams->u32ParamsOperation |= JPE_PARAMS_ROI;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return 0;
}

MS_S32 MI_JPE_WRAPPER_ReleaseFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_Buffer_t *pstBuffer)
{
    JpeCtx_t *pstJpeCtx = (JpeCtx_t *)pstInstHandle;

    if (pstJpeCtx == NULL || pstBuffer == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    return DRV_JPE_CTX_UpdateBspRingReadPtr(pstJpeCtx, pstBuffer->u64phyAddress, pstBuffer->u32Size) ? -1 : 0;
}

MS_S32 MI_JPE_WRAPPER_GetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    JpeCtx_t *       pstJpeCtx    = (JpeCtx_t *)pstInstHandle;
    HAL_JPE_DEFS_EncParams_t *pstJpeParams = &pstJpeCtx->stJpeEncParams;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    *pu32PicWidth  = pstJpeParams->stJpeResolutionParams.u32Width;
    *pu32PicHeight = pstJpeParams->stJpeResolutionParams.u32Height;
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);
    return 0;
}

static void _MI_JPE_WRAPPER_SetInOutParams(JpeCtx_t *pJpeCtx, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf, DRV_JPE_CTX_InOutBufParams_t *pstJpexInOutBufParams)
{
    HAL_JPE_DEFS_EncParams_t *pstJpeParams = &pJpeCtx->stJpeEncParams;

    switch (pstInOutBuf->eInputMode)
    {
        case E_MI_VENC_IMPL_INPUT_RING:
            pstJpexInOutBufParams->eInputMode  = E_VENC_INPUT_RING;
            pstJpexInOutBufParams->u8HskEnable = pstInOutBuf->u8HskMode;
            break;
        case E_MI_VENC_IMPL_INPUT_IMI:
            pstJpexInOutBufParams->eInputMode  = E_VENC_INPUT_IMI;
            pstJpexInOutBufParams->u8HskEnable = pstInOutBuf->u8HskMode;
            break;
        default:
            pstJpexInOutBufParams->eInputMode  = E_VENC_INPUT_NORMAL;
            pstJpexInOutBufParams->u8HskEnable = 0;
            break;
    }
    pstJpexInOutBufParams->u32Pitch                = pstInOutBuf->u32InputYUVBuf1Stride;
    pstJpexInOutBufParams->u64miuYInputAddr        = pstInOutBuf->phyInputYUVBuf1;
    pstJpexInOutBufParams->u64miuCInputAddr        = pstInOutBuf->phyInputYUVBuf2;
    pstJpexInOutBufParams->pCmdq                   = pstInOutBuf->pCmdQ;
    pstJpexInOutBufParams->u16FrameIndex           = HAL_MATH_UintClip3(0, 15, pstInOutBuf->u16FrameIdx);
    pstJpexInOutBufParams->u16RingStartLine        = 0;
    pstJpexInOutBufParams->u16RingHeight           = pstInOutBuf->u16RingBufHeight;
    pstJpexInOutBufParams->stJpeOutBuffer.pVirAddr = pstInOutBuf->pVirtOutputBuf;
    pstJpexInOutBufParams->stJpeOutBuffer.uMiuAddr = pstInOutBuf->phyOutputBuf;
    pstJpexInOutBufParams->stJpeOutBuffer.uBufSize = pstInOutBuf->u32OutputBufSize;
    pstJpexInOutBufParams->u8RgnAttached           = pstInOutBuf->u8RgnAttached;
    pstJpeParams->stJpeFrameCfgParams.iQfOffset    = pstInOutBuf->s8QpOffset;
    pstJpexInOutBufParams->u32Gradient = (pstInOutBuf->u32Gradient > 0 && pstInOutBuf->u32Gradient < 0x40000) ? pstInOutBuf->u32Gradient : 0x40000;
}

MS_S32 MI_JPE_WRAPPER_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf)
{
    JpeCtx_t *                 pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    DRV_JPE_DEV_JpeDev_t *                 pstJpeDev;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInst;
    CamOsTimespec_t            stTimer;

    if (pstJpeCtx == NULL || pstInOutBuf == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("no ctx handle or no input ptr\n");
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

    pstJpeCtx->stJpeHeaderMarker.JpeDpiWidth       = g_s32JpeDpiWidth;
    pstJpeCtx->stJpeHeaderMarker.JpeDpiHeight      = g_s32JpeDpiHeight;
    pstJpeCtx->stJpeHeaderMarker.JpeDpiDensityUnit = g_s32JpeDpiDensityUnit;
    pstJpeCtx->stJpeHeaderMarker.JpeDpiValue       = g_s32JpeDpiValue;

    CamOsMutexLock(&pstJpeCtx->stParamsMutex);
    if (!pstJpeCtx->u8UseTmpBspRing && pstInOutBuf->pVirtOutputBuf != NULL && pstInOutBuf->pVirtOutputBuf == pstJpeCtx->stBspOutputRing[1].pVirBaseAddr)
    {
        DRV_JPE_CTX_BspOutputRing_t stBspOutputRing;

        stBspOutputRing               = pstJpeCtx->stBspOutputRing[0];
        pstJpeCtx->stBspOutputRing[0] = pstJpeCtx->stBspOutputRing[1];
        pstJpeCtx->stBspOutputRing[1] = stBspOutputRing;
        pstJpeCtx->u8UseTmpBspRing    = 1;
    }
    _MI_JPE_WRAPPER_SetInOutParams(pstJpeCtx, pstInOutBuf, &pstJpeCtx->stJpeCtxInOutBufParams);
    CamOsMutexUnlock(&pstJpeCtx->stParamsMutex);

    if (DRV_JPE_CTX_EncodeFrame(pstJpeCtx, pstInOutBuf->pstTaskInfo) != 0)
    {
        return -1;
    }

    CamOsMutexLock(&pstJpeCtx->stJpeCtxMutex);
    pstCmdQInst = pstJpeCtx->pCmdqInst;
    if (pstCmdQInst != NULL)
    {
        if (!pstCmdQInst->MHAL_CMDQ_CheckBufAvailable(pstCmdQInst, pstJpeCtx->u32CmdqCmdCount))
        {
            HAL_VCODEC_COMMON_VenLogE("MHAL_CMDQ_CheckBufAvailable fail\n");
            DRV_JPE_CTX_EncodeAbort(pstJpeCtx);
            CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
            return E_MHAL_ERR_NOBUF;
        }
        if (pstCmdQInst->MHAL_CMDQ_WriteRegCmdqMulti(pstCmdQInst, pstJpeCtx->pCmdqBuf, pstJpeCtx->u32CmdqCmdCount) != pstJpeCtx->u32CmdqCmdCount)
        {
            HAL_VCODEC_COMMON_VenLogE("CmdqWriteRegCmdqMulti fail\n");
            DRV_JPE_CTX_EncodeAbort(pstJpeCtx);
            CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);
            return E_MHAL_ERR_NOBUF;
        }
    }
    CamOsMutexUnlock(&pstJpeCtx->stJpeCtxMutex);

    CamOsGetMonotonicTime(&stTimer);
    pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[0].u64TotalFireTime += JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime, &stTimer);
    pstJpeCtx->stJpeCtxMonitor.stTimeRecorder[1].u64TotalFireTime += JPE_TIMESPEC_DIFF_NS(&pstJpeDev->stJpeDevMonitor.stEncodeStartTime, &stTimer);
    return 0;
}

MS_S32 MI_JPE_WRAPPER_BarrierOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    const u32                  u32BarrierCmdCnt = 15;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInst;
    JpeCtx_t *                 pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    DRV_JPE_DEV_JpeDev_t *                 pstJpeDev;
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

    if (!pstCmdQInst->MHAL_CMDQ_CheckBufAvailable(pstCmdQInst, u32BarrierCmdCnt))
    {
        HAL_VCODEC_COMMON_VenLogE("MHAL_CMDQ_CheckBufAvailable fail\n");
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

static void _MI_JPE_WRAPPER_StatisticsTime(JpeCtx_t *pstJpeCtx, u64 u64FrameSize, CamOsTimespec_t *pstTimerStart)
{
    CamOsTimespec_t       stTimer;
    u64                   u64TimerNsDiff;
    DRV_JPE_DEV_JpeDev_t *            pstJpeDev    = pstJpeCtx->pJpeDev;
    DRV_JPE_CTX_Monitor_t *    pstMonitor   = &pstJpeCtx->stJpeCtxMonitor;
    MHVE_DEF_PerformanceStatic_t *pstDoneStart = &g_stJpeDoneStart;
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
        DRV_JPE_CTX_TimeRecorder_t *pstRecorder = &pstMonitor->stTimeRecorder[i];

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

MS_S32 MI_JPE_WRAPPER_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_EncResult_t *pstEncRet)
{
    JpeCtx_t *          pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    MS_S32              s32Ret;
    DRV_JPE_CTX_BitStreamInfo_t stStreamInfo;
    CamOsTimespec_t     stTimerStart;

    if (pstJpeCtx == NULL || pstEncRet == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("no ctx handle or no input ptr\n");
        return E_MHAL_ERR_NULL_PTR;
    }
    CamOsGetMonotonicTime(&stTimerStart);
    CamOsMemset(&stStreamInfo, 0, sizeof(DRV_JPE_CTX_BitStreamInfo_t));
    s32Ret = DRV_JPE_CTX_EncodeDone(pstJpeCtx, &stStreamInfo);
    if (s32Ret == E_CODEC_STATE_DONE)
    {
        pstEncRet->u32OutputBufUsed          = stStreamInfo.u32OutputSize;
        pstEncRet->stFrameInfo.u32HeaderSize = stStreamInfo.u32HeaderLen;
        pstEncRet->phyOutputBuf              = stStreamInfo.u64OutMiuAddrFrameStart;
        pstEncRet->stFrameInfo.u8PicQp       = stStreamInfo.u8Qfactor;
        pstEncRet->stFrameInfo.u32Gradient   = 0x40000;
        pstEncRet->stFrameInfo.u8MdInfoSadRangeNum = 0;
        pstEncRet->stFrameInfo.u32SkipCount  = 0;
        pstEncRet->stFrameInfo.u32MseMul16   = 0;
        s32Ret                               = 0;
    }
    else if (s32Ret == E_CODEC_STATE_DROP_FRAME)
    {
        pstEncRet->u32OutputBufUsed          = 0;
        pstEncRet->stFrameInfo.u32HeaderSize = 0;
        pstEncRet->eStatus                   = E_MI_VENC_IMPL_RESULT_INPUT_RING_OVERFLOW;
        s32Ret                               = 0;
    }
    else
    {
        pstEncRet->u32OutputBufUsed          = 0;
        pstEncRet->stFrameInfo.u32HeaderSize = 0;
        HAL_VCODEC_COMMON_VenLogW("DRV_JPE_CTX_EncodeDone Fail , %d\n", s32Ret);
        s32Ret = E_MHAL_ERR_ILLEGAL_PARAM;
    }
    _MI_JPE_WRAPPER_StatisticsTime(pstJpeCtx, stStreamInfo.u32OutputSize, &stTimerStart);
    return s32Ret;
}

MS_S32 MI_JPE_WRAPPER_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev = (DRV_JPE_DEV_JpeDev_t *)pstDevHandle;
    uint32    u32CtxId  = 0xFFFF;
    int       s32Err;

    if (pstJpeDev == NULL || pstAddOutBuf == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    s32Err = DRV_JPE_DEV_AddOutBuff(pstJpeDev, pstAddOutBuf->phyOutBuff, pstAddOutBuf->u32OutBuffSize, &u32CtxId);
    if (s32Err != 0)
    {
        return E_MHAL_ERR_UNEXIST;
    }
    return 0;
}

MS_S32 MI_JPE_WRAPPER_EncodeCancel(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    JpeCtx_t *pstJpeCtx = (JpeCtx_t *)pstInstHandle;

    return DRV_JPE_CTX_EncodeCancel(pstJpeCtx) ? -1 : 0;
}

MS_S32 MI_JPE_WRAPPER_QueryBufSize(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam)
{
    if (pstParam == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    pstParam->stChannelBuf.u32Size = DRV_JPE_CTX_QueryInternalBufferSize();
    return 0;
}

MS_S32 MI_JPE_WRAPPER_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_CheckStatus_t *pstCheckStatus)
{
    JpeCtx_t *     pstJpeCtx = (JpeCtx_t *)pstInstHandle;
    codec_status_e eStatus;

    eStatus = DRV_JPE_CTX_CheckInstanceStatus(pstJpeCtx);
    switch (eStatus)
    {
        default:
            pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_IDLE;
            break;
        case E_CODEC_STATE_BUSY:
        case E_CODEC_STATE_BSBUF_EMPTY:
        case E_CODEC_STATE_SLICE_DONE:
            pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_BUSY;
            break;
        case E_CODEC_STATE_DONE:
            pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_DONE;
            break;
        case E_CODEC_STATE_HW_TIMEOUT:
            pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_HW_TIMEOUT;
            break;
        case E_CODEC_STATE_RING_FULL:
        case E_CODEC_STATE_DROP_FRAME:
            pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_DROP;
            break;
    }
    return 0;
}

void MI_JPE_WRAPPER_ShowDevClock(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    int                   i, j;
    u32                   u32DevId = 0;
    u32                   u32ClkRate;
    DRV_JPE_DEV_JpeDev_t *pstJpeDev;
    void *                pstClock;
    u8                    u8DfsNum = 0, u8DfsDen = 0;

    pstJpeDev = _MI_JPE_WRAPPER_GetDeviceHandle(u32DevId);
    if (pstJpeDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("invalid device Id %d\n", u32DevId);
        return;
    }
    pstClock = pstJpeDev->pClock;
    if (pstClock == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("venclk= NULL\n");
        return;
    }
    pFunc(pHandle, "-------Device %d---------\n", u32DevId);
    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    for (i = 0; i < pstJpeDev->u32TotalClockNum; i++)
    {
        const char *u8DfsMark[2] = {"", " dfs"};
        const char *u8SelMark[2] = {"", " <--"};
        uint8       u8DfsIdx = 0, u8SelIdx = 0;

        u32ClkRate = pstJpeDev->u32TotalClock[i];
        if (u32ClkRate <= 1 || u32ClkRate > 320000000)
        {
            continue;
        }
        for (j = 0; j < pstJpeDev->u32DfsClockNum; j++)
        {
            if (pstJpeDev->u32DfsClock[j] == u32ClkRate)
            {
                u8DfsIdx = 1;
                break;
            }
        }
        u8SelIdx = pstJpeDev->u32ClockRate == u32ClkRate;
        pFunc(pHandle, " %d%s%s\n", u32ClkRate, u8DfsMark[u8DfsIdx], u8SelMark[u8SelIdx]);
    }
    drv_clk_get_dfs_config(pstClock, &u8DfsNum, &u8DfsDen);
    pFunc(pHandle, "Current CLK: %d  (dfs=%u/%u, source=%d)\n", drv_clk_get_rate(pstClock), u8DfsNum, u8DfsDen, drv_clk_get_rate(drv_clk_get_parent(pstClock)));
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
}

MS_S32 MI_JPE_WRAPPER_SetDevClk(MS_U32 u32DevId, MS_U32 u32Rate, MS_U32 u32ClkIdx)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev;
    void *                pstClock;
    MS_S32                s32Ret = 0;

    pstJpeDev = _MI_JPE_WRAPPER_GetDeviceHandle(u32DevId);
    if (pstJpeDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("invalid device Id %d\n", u32DevId);
        return -1;
    }
    pstClock = pstJpeDev->pClock;
    if (pstClock == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("venclk= NULL\n");
        return -1;
    }
    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    if (pstJpeDev->nRefCount == 0)
    {
        if (u32Rate == 0)
        {
            u32Rate = 1;
        }
        s32Ret = DRV_JPE_CLK_SetRate(pstJpeDev, u32Rate);
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogW("jpe set clk after chn created ingore cnt:%d\n", pstJpeDev->nRefCount);
    }
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
    return s32Ret;
}

int MI_JPE_WRAPPER_ProcShowDevInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev;
    uint32                u32DevId = 0;

    pFunc(pHandle, "mem_cnt:%d\n", g_s32VenMemAllcReleaseCnt);
    pstJpeDev = _MI_JPE_WRAPPER_GetDeviceHandle(u32DevId);
    if (pstJpeDev != NULL)
    {
        CamOsMutexLock(&pstJpeDev->stJpeDevMutex);
        DRV_JPE_PROC_CoreDumpDevInfo(pFunc, pHandle, pstJpeDev);
        CamOsMutexUnlock(&pstJpeDev->stJpeDevMutex);
    }
    return 0;
}

int MI_JPE_WRAPPER_ProcShowCtxInfo(PROC_PRINT pFunc, void *pHandle, void *pUsrData, uint32 u32ChannelBitMask)
{
    DRV_JPE_DEV_JpeDev_t *pstJpeDev;
    uint32                u32DevId = 0;

    pstJpeDev = _MI_JPE_WRAPPER_GetDeviceHandle(u32DevId);
    if (pstJpeDev != NULL)
    {
        CamOsMutexLock(&pstJpeDev->stJpeDevMutex);
        DRV_JPE_PROC_CoreDumpCtxInfo(pFunc, pHandle, pstJpeDev, u32ChannelBitMask);
        CamOsMutexUnlock(&pstJpeDev->stJpeDevMutex);
    }
    return 0;
}
