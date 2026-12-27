#include "cam_os_wrapper.h"
#include "drv_ive.h"
#include "drv_ive_clk.h"
#include "drv_ive_common.h"
#include "drv_ive_datatype.h"
#include "drv_ive_module.h"
#include "drv_ive_st.h"
#include "ive_macros.h"
#include "mi_common_datatype.h"
#include "mi_device.h"
#include "mi_ive_datatype.h"
#include "mi_ive_debug.h"
#include "mi_ive_impl.h"
#include "mi_ive_internal.h"
#include "mi_ive_modparam.h"
#include "mi_module_define.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_proc_fs_internal.h"

CamProcEntry_t *MI_DEVICE_GetSelfDir_ive(void);

#define IVE_CHN_NUM          256
#define IVE_CLK_RATE_DEFAULT 480000000
#define IVE_POLL_TIMEOUT_MS  5000

#define IVE_CHECK_HANDLE(hHandle)                          \
    do                                                     \
    {                                                      \
        if ((MI_U32)(hHandle) >= IVE_CHN_NUM)              \
        {                                                  \
            IVE_MSG(IVE_MSG_ERR, "err handle=%d.\n", hHandle); \
            return MI_IVE_ERR_INVALID_CHNID;               \
        }                                                  \
    } while (0)

#define IVE_CHECK_PTR(ptr)                        \
    do                                            \
    {                                             \
        if (!(ptr))                               \
        {                                         \
            IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n"); \
            return MI_IVE_ERR_NULL_PTR;           \
        }                                         \
    } while (0)

#define IVE_CHECK_IDLE(pstFileData)                                              \
    do                                                                           \
    {                                                                            \
        if ((pstFileData)->state != E_DRV_IVE_FILE_STATE_READY)                  \
        {                                                                        \
            IVE_MSG(IVE_MSG_ERR, "req is busy, state=%d\n", (pstFileData)->state); \
            return E_DRV_IVE_IOC_ERROR_BUSY;                                     \
        }                                                                        \
    } while (0)

DRV_IVE_DEV_DATA * gp_devData;
DRV_IVE_FILE_DATA *g_pstFileData[IVE_CHN_NUM];

static void _MI_IVE_IMPL_DriverProbe(void)
{
    ss_phys_addr_t              u64BankBase[2] = {0};
    MI_IVE_MODPARAM_ModParam_t *pstModParam    = MI_IVE_MODPARAM_GetHandle();
    u32                         u32InitClkRate;

    gp_devData = CamOsMemCalloc(1, sizeof(DRV_IVE_DEV_DATA));
    if (!gp_devData)
    {
        IVE_MSG(IVE_MSG_ERR, "can't alloc dev data buf\n");
        return;
    }

    if (DRV_IVE_MODULE_GetResource(gp_devData, u64BankBase))
    {
        goto RELEASE;
    }

    CamOsMutexInit(&gp_devData->mutex);
    CamOsAtomicSet(&gp_devData->stChnCnt, 0);
    DRV_IVE_Init(&gp_devData->drv_handle, u64BankBase);

    u32InitClkRate = pstModParam->u32IveClk ? pstModParam->u32IveClk : IVE_CLK_RATE_DEFAULT;
    if (DRV_IVE_CLK_Init(gp_devData, u32InitClkRate))
    {
        goto RELEASE;
    }

    CamOsWorkQueueCreate(&gp_devData->work_queue, "ive_queue", 2);
    if (CamOsIrqRequest(gp_devData->irq, DRV_IVE_COMMON_Isr, "ive_isr", gp_devData))
    {
        IVE_MSG(IVE_MSG_ERR, "register ive isr failed(irq:%d)\n", gp_devData->irq);
        CamOsWorkQueueDestroy(gp_devData->work_queue);
        goto RELEASE;
    }
    return;

RELEASE:
    DRV_IVE_CLK_Release(gp_devData);
    CamOsMemRelease(gp_devData);
    gp_devData = NULL;
}

static void _MI_IVE_IMPL_DriverRemove(void)
{
    MI_S32 i;

    for (i = 0; i < IVE_CHN_NUM; i++)
    {
        if (g_pstFileData[i])
        {
            IVE_MSG(IVE_MSG_ERR, "chn %d is alive, force release\n", i);
            CamOsMemRelease(g_pstFileData[i]);
            g_pstFileData[i] = NULL;
        }
    }

    CamOsIrqFree(gp_devData->irq, gp_devData);
    CamOsWorkQueueDestroy(gp_devData->work_queue);
    DRV_IVE_CLK_Release(gp_devData);
    CamOsMutexDestroy(&gp_devData->mutex);
    DRV_IVE_Release(&gp_devData->drv_handle);
    CamOsMemRelease(gp_devData);
    gp_devData = NULL;
}

static void _MI_IVE_IMPL_RegisterDev(void)
{
    mi_sys_ModuleDevInfo_t *pstModInfo = CamOsMemCalloc(1, sizeof(mi_sys_ModuleDevInfo_t));

    if (pstModInfo)
    {
        pstModInfo->eModuleId = E_MI_MODULE_ID_IVE;
        gp_devData->hMiDev =
            g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, gp_devData, MI_IVE_DEBUG_GetModDbgParam(), MI_DEVICE_GetSelfDir_ive());
        CamOsMemRelease(pstModInfo);
    }
    else
    {
        IVE_MSG(IVE_MSG_ERR, "Alloc dev info fail \n");
    }
}

static void _MI_IVE_IMPL_UnregisterDev(void)
{
    MI_S32 s32Ret = g_miSysInternalApis.mi_sys_UnRegisterDev(gp_devData->hMiDev);

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(169, "UnRegisterDev failed, err:%x\n", s32Ret);
    }
}

void MI_IVE_IMPL_Insmod(void)
{
    MI_IVE_MODPARAM_Init();
    _MI_IVE_IMPL_DriverProbe();
    if (gp_devData)
    {
        MI_IVE_DEBUG_InitProcFs(gp_devData);
    }
}

void MI_IVE_IMPL_Rmmod(void)
{
    if (gp_devData)
    {
        MI_IVE_DEBUG_DeinitProcFs();
        _MI_IVE_IMPL_DriverRemove();
    }
}

MI_S32 MI_IVE_IMPL_Resume(void)
{
    if (!gp_devData || !CamOsAtomicRead(&gp_devData->stChnCnt))
    {
        return MI_SUCCESS;
    }

    CamOsMutexLock(&gp_devData->mutex);
    if (CamOsAtomicRead(&gp_devData->drv_handle.dev_state) != E_DRV_IVE_STATE_SUSPEND)
    {
        CamOsMutexUnlock(&gp_devData->mutex);
        return MI_IVE_ERR_NOT_PERM;
    }

    DRV_IVE_CLK_Enable(gp_devData);
    CamOsAtomicSet(&gp_devData->drv_handle.dev_state, E_DRV_IVE_STATE_READY);
    DRV_IVE_COMMON_TryAddWork(gp_devData);
    CamOsMutexUnlock(&gp_devData->mutex);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_Suspend(void)
{
    if (!gp_devData || !CamOsAtomicRead(&gp_devData->stChnCnt))
    {
        return MI_SUCCESS;
    }

    CamOsMutexLock(&gp_devData->mutex);
    if (CamOsAtomicRead(&gp_devData->drv_handle.dev_state) == E_DRV_IVE_STATE_SUSPEND)
    {
        CamOsMutexUnlock(&gp_devData->mutex);
        return MI_IVE_ERR_NOT_PERM;
    }

    if (CamOsAtomicRead(&gp_devData->drv_handle.dev_state) != E_DRV_IVE_STATE_READY)
    {
        const MI_U16 u16MaxRetryCount = 200;
        MI_U16       u16RetryCount    = 0;

        while (u16RetryCount++ < u16MaxRetryCount && CamOsAtomicRead(&gp_devData->drv_handle.dev_state) != E_DRV_IVE_STATE_READY)
        {
            CamOsUsDelay(1000);
        }

        if (CamOsAtomicRead(&gp_devData->drv_handle.dev_state) != E_DRV_IVE_STATE_READY)
        {
            IVE_MSG(IVE_MSG_ERR, "wait done timeout, state=%d\n", CamOsAtomicRead(&gp_devData->drv_handle.dev_state));
            CamOsMutexUnlock(&gp_devData->mutex);
            return MI_IVE_ERR_SYS_TIMEOUT;
        }
    }

    CamOsAtomicSet(&gp_devData->drv_handle.dev_state, E_DRV_IVE_STATE_SUSPEND);
    DRV_IVE_CLK_Disable(gp_devData, 1);
    CamOsMutexUnlock(&gp_devData->mutex);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_Create(MI_IVE_HANDLE hHandle, void **ppDebugMemUsrVa)
{
    DRV_IVE_FILE_DATA *pstFileData;

    IVE_CHECK_HANDLE(hHandle);

    if (!gp_devData)
    {
        IVE_MSG(IVE_MSG_ERR, "ive HW dev is unavailable\n");
        return MI_IVE_ERR_SYS_NOTREADY;
    }

    if (g_pstFileData[hHandle])
    {
        IVE_MSG(IVE_MSG_ERR, "chn %d file data exist %p\n", hHandle, g_pstFileData[hHandle]);
        return MI_IVE_ERR_EXIST;
    }

    pstFileData = CamOsMemCalloc(1, sizeof(DRV_IVE_FILE_DATA));
    if (!pstFileData)
    {
        IVE_MSG(IVE_MSG_ERR, "can't alloc buf\n");
        return MI_IVE_ERR_NOMEM;
    }

    if (CamOsAtomicAddReturn(&gp_devData->stChnCnt, 1) == 1)
    {
        _MI_IVE_IMPL_RegisterDev();
        if (DRV_IVE_CLK_Enable(gp_devData))
        {
            _MI_IVE_IMPL_UnregisterDev();
            CamOsAtomicSubReturn(&gp_devData->stChnCnt, 1);
            CamOsMemRelease(pstFileData);
            return MI_IVE_ERR_FAILED;
        }
    }

    if (MI_IVE_DEBUG_InitChnDbgInfo(hHandle, ppDebugMemUsrVa) != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "%d can't init dbg info\n", hHandle);
    }

    pstFileData->state                 = E_DRV_IVE_FILE_STATE_READY;
    pstFileData->eTaskResult           = E_DRV_IVE_TASK_INIT;
    pstFileData->dev_data              = gp_devData;
    pstFileData->bUseMiPoll            = 0;
    pstFileData->ioc_config.pvFileData = pstFileData;
    pstFileData->ive_handle            = hHandle;
    CamOsConditionInit(&pstFileData->wait_queue);
    g_pstFileData[hHandle] = pstFileData;
    return MI_SUCCESS;
}

static void _MI_IVE_IMPL_DestroyChnRes(MI_IVE_HANDLE hHandle)
{
    DRV_IVE_FILE_DATA *pstFileData;

    if ((MI_U32)hHandle >= IVE_CHN_NUM)
    {
        IVE_MSG(IVE_MSG_ERR, "err handle=%d.\n", hHandle);
        return;
    }

    pstFileData = g_pstFileData[hHandle];
    CamOsConditionDeinit(&pstFileData->wait_queue);
    if (pstFileData->bUseMiPoll && pstFileData->pstPollFile)
    {
        MI_SYS_POLL_ReleasePollFd(&pstFileData->pstPollFile);
    }

    if (CamOsAtomicDecAndTest(&gp_devData->stChnCnt))
    {
        DRV_IVE_CLK_Disable(gp_devData, 0);
        _MI_IVE_IMPL_UnregisterDev();
    }

    CamOsMemRelease(pstFileData);
    g_pstFileData[hHandle] = NULL;
}

MI_S32 MI_IVE_IMPL_Destroy(MI_IVE_HANDLE hHandle)
{
    DRV_IVE_FILE_DATA *pstFileData;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);

    if (pstFileData->state != E_DRV_IVE_FILE_STATE_READY)
    {
        IVE_MSG(IVE_MSG_ERR, "chn %d file state is %d\n", hHandle, pstFileData->state);
        return MI_IVE_ERR_BUSY;
    }

    if (MI_IVE_DEBUG_DeinitChnDbgInfo(hHandle, FALSE) != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "%d can't deinit dbg info\n", hHandle);
    }

    CamOsMutexLock(&gp_devData->mutex);
    DRV_IVE_ExtractRequestByChn(&gp_devData->drv_handle, pstFileData);
    CamOsMutexUnlock(&gp_devData->mutex);

    _MI_IVE_IMPL_DestroyChnRes(hHandle);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_ForceDestroy(MI_IVE_HANDLE hHandle)
{
    DRV_IVE_FILE_DATA *pstChnFileData;
    MI_U8              bNeedWait = FALSE;

    IVE_CHECK_HANDLE(hHandle);

    pstChnFileData = g_pstFileData[hHandle];
    if (!pstChnFileData)
    {
        return MI_SUCCESS;
    }

    if (MI_IVE_DEBUG_DeinitChnDbgInfo(hHandle, TRUE) != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "%d can't deinit dbg info\n", hHandle);
    }

    CamOsMutexLock(&gp_devData->mutex);
    if (pstChnFileData->state == E_DRV_IVE_FILE_STATE_PROCESSING)
    {
        bNeedWait = TRUE;
    }
    else
    {
        DRV_IVE_ExtractRequestByChn(&gp_devData->drv_handle, pstChnFileData);
    }
    CamOsMutexUnlock(&gp_devData->mutex);

    if (bNeedWait)
    {
        const MI_U16 u16MaxRetryCount = 5000;
        MI_U16       u16RetryCount    = 0;

        while (u16RetryCount++ < u16MaxRetryCount && pstChnFileData->state != E_DRV_IVE_FILE_STATE_DONE)
        {
            CamOsUsSleep(1000);
        }

        if (pstChnFileData->state == E_DRV_IVE_FILE_STATE_DONE)
        {
            CamOsMutexLock(&gp_devData->mutex);
            DRV_IVE_ExtractRequestByChn(&gp_devData->drv_handle, pstChnFileData);
            CamOsMutexUnlock(&gp_devData->mutex);
        }
        else
        {
            IVE_MSG(IVE_MSG_ERR, "wait done timeout, chn %d file state=%d\n", hHandle, pstChnFileData->state);
            MI_IVE_IMPL_Reset(hHandle);
        }
    }

    _MI_IVE_IMPL_DestroyChnRes(hHandle);
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_IMPL_StartHw(DRV_IVE_FILE_DATA *file_data)
{
    MI_S32 s32Ret;

    IVE_CHECK_PTR(file_data);

    if (file_data->state == E_DRV_IVE_FILE_STATE_READY)
    {
        s32Ret = DRV_IVE_Process(&file_data->dev_data->drv_handle, file_data);
    }
    else
    {
        IVE_MSG(IVE_MSG_ERR, "req is busy, state=%d\n", file_data->state);
        s32Ret = E_DRV_IVE_IOC_ERROR_BUSY;
    }
    return s32Ret;
}

static void _MI_IVE_IMPL_ReleaseFd(mi_sys_PollFile_t *c)
{
    DRV_IVE_FILE_DATA *pstFileData = c->private;

    if (!pstFileData)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return;
    }
    pstFileData->pstPollFile = NULL;
}

static mi_sys_PollFlag_e _MI_IVE_IMPL_PollFdState(mi_sys_PollFile_t *c)
{
    mi_sys_PollFlag_e  ePollFlag   = E_MI_COMMON_POLL_NOT_READY;
    DRV_IVE_FILE_DATA *pstFileData = c->private;

    IVE_CHECK_PTR(pstFileData);

    if (pstFileData->state == E_DRV_IVE_FILE_STATE_READY || pstFileData->state == E_DRV_IVE_FILE_STATE_DONE)
    {
        ePollFlag          = E_MI_COMMON_FRAME_READY_FOR_READ;
        pstFileData->state = E_DRV_IVE_FILE_STATE_READY;
    }
    return ePollFlag;
}

MI_S32 MI_IVE_IMPL_GetPollData(MI_IVE_HANDLE hHandle, void **pPrivate, MI_S32 s32Fd)
{
    DRV_IVE_FILE_DATA *pstFileData;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pPrivate);
    IVE_CHECK_PTR(pstFileData);

    if (MI_SYS_POLL_GetPoll(&pstFileData->pstPollFile, _MI_IVE_IMPL_PollFdState, _MI_IVE_IMPL_ReleaseFd, pstFileData, s32Fd) != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "GetPoll failed\n");
        return -1;
    }

    pstFileData->bUseMiPoll = 1;
    *pPrivate               = pstFileData->pstPollFile;
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_Reset(MI_IVE_HANDLE hHandle)
{
    DRV_IVE_FILE_DATA *         pstFileData;
    MI_IVE_DEBUG_ModDbgParam_t *pstPtr;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);

    if (pstFileData->state == E_DRV_IVE_FILE_STATE_IN_QUEUE)
    {
        IVE_MSG(IVE_MSG_ERR, "req timeout without shedule\n");
    }
    else
    {
        IVE_MSG(IVE_MSG_ERR, "Polling fail, task info: type=%d, w/h=%d/%d\n", pstFileData->ioc_config.op_type,
                pstFileData->ioc_config.input.width, pstFileData->ioc_config.input.height);
        MI_IVE_DEBUG_UpdateTimeoutInfo(pstFileData);
    }

    pstPtr = MI_IVE_DEBUG_GetModDbgParam();
    if (pstPtr)
    {
        pstPtr->stDbgStat.u32ResetCnt++;
    }

    DRV_IVE_COMMON_DrvIveResetStatus(pstFileData);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_Poll(MI_IVE_HANDLE hHandle)
{
    DRV_IVE_FILE_DATA *pstFileData;
    MI_S32             err;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);

    if (pstFileData->state == E_DRV_IVE_FILE_STATE_READY)
    {
        return MI_SUCCESS;
    }

    err = CamOsConditionTimedWait(&pstFileData->wait_queue, pstFileData->state == E_DRV_IVE_FILE_STATE_DONE, IVE_POLL_TIMEOUT_MS);
    if (pstFileData->state == E_DRV_IVE_FILE_STATE_DONE)
    {
        pstFileData->state = E_DRV_IVE_FILE_STATE_READY;
        return MI_SUCCESS;
    }

    DRV_IVE_DebugRegDump(pstFileData);
    MI_IVE_IMPL_Reset(hHandle);
    if (err)
    {
        IVE_MSG(IVE_MSG_ERR, "wait cond timeout, err:%d\n", err);
    }
    return -1;
}

MI_S32 MI_IVE_IMPL_DumpDbgReg(MI_IVE_HANDLE hHandle)
{
    DRV_IVE_FILE_DATA *pstFileData;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);

    DRV_IVE_DebugRegDump(pstFileData);
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_IMPL_TransformFmt(MI_IVE_ImageType_e eImageType, DRV_IVE_IOC_IMAGE_FORMAT_e *peIocImageType)
{
    static const struct
    {
        MI_IVE_ImageType_e         eImageType;
        DRV_IVE_IOC_IMAGE_FORMAT_e eIocImageType;
    } s_stFmtMapTable[] = {
        {E_MI_IVE_IMAGE_TYPE_U8C1, E_DRV_IVE_IOC_IMAGE_FORMAT_B8C1},
        {E_MI_IVE_IMAGE_TYPE_S8C1, E_DRV_IVE_IOC_IMAGE_FORMAT_B8C1},
        {E_MI_IVE_IMAGE_TYPE_YUV420SP, E_DRV_IVE_IOC_IMAGE_FORMAT_420SP},
        {E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21, E_DRV_IVE_IOC_IMAGE_FORMAT_420SP},
        {E_MI_IVE_IMAGE_TYPE_YUV422SP, E_DRV_IVE_IOC_IMAGE_FORMAT_422SP},
        {E_MI_IVE_IMAGE_TYPE_S16C1, E_DRV_IVE_IOC_IMAGE_FORMAT_B16C1},
        {E_MI_IVE_IMAGE_TYPE_U16C1, E_DRV_IVE_IOC_IMAGE_FORMAT_B16C1},
        {E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE, E_DRV_IVE_IOC_IMAGE_FORMAT_B8C3_PACK},
        {E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR, E_DRV_IVE_IOC_IMAGE_FORMAT_B8C3_PLAN},
        {E_MI_IVE_IMAGE_TYPE_S32C1, E_DRV_IVE_IOC_IMAGE_FORMAT_B32C1},
        {E_MI_IVE_IMAGE_TYPE_U32C1, E_DRV_IVE_IOC_IMAGE_FORMAT_B32C1},
        {E_MI_IVE_IMAGE_TYPE_S64C1, E_DRV_IVE_IOC_IMAGE_FORMAT_B64C1},
        {E_MI_IVE_IMAGE_TYPE_U64C1, E_DRV_IVE_IOC_IMAGE_FORMAT_B64C1},
        {E_MI_IVE_IMAGE_TYPE_YUV422_YUYV, E_DRV_IVE_IOC_IMAGE_FORMAT_422YUYV},
        {E_MI_IVE_IMAGE_TYPE_FP16, E_DRV_IVE_IOC_IMAGE_FORMAT_FP16},
        {E_MI_IVE_IMAGE_TYPE_FP32, E_DRV_IVE_IOC_IMAGE_FORMAT_FP32},
    };
    MI_S32       i;
    const MI_U32 u32TableSize = sizeof(s_stFmtMapTable) / sizeof(s_stFmtMapTable[0]);

    for (i = 0; i < u32TableSize; i++)
    {
        if (s_stFmtMapTable[i].eImageType == eImageType)
        {
            *peIocImageType = s_stFmtMapTable[i].eIocImageType;
            return MI_SUCCESS;
        }
    }

    IVE_MSG(IVE_MSG_ERR, "err input type=%d\n", eImageType);
    return MI_IVE_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_IVE_IMPL_ConfigMultiPlanes(DRV_IVE_IOC_IMAGE *pstIocImage, MI_IVE_Image_t *pstImage)
{
    MI_S32 s32Ret;
    MI_S32 i;

    s32Ret = _MI_IVE_IMPL_TransformFmt(pstImage->eType, &pstIocImage->format);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstIocImage->width  = pstImage->u16Width;
    pstIocImage->height = pstImage->u16Height;
    for (i = 0; i < 3; i++)
    {
        pstIocImage->address[i] = pstImage->aphyPhyAddr[i];
        pstIocImage->stride[i]  = pstImage->azu16Stride[i];
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_IVE_IMPL_ConfigSinglePlane(DRV_IVE_IOC_IMAGE *pstIocImage, MI_IVE_Image_t *pstImage0, MI_IVE_Image_t *pstImage1,
                                             MI_IVE_Image_t *pstImage2)
{
    MI_S32          s32Ret;
    MI_IVE_Image_t *pstImage = NULL;

    if (pstImage2)
    {
        pstIocImage->address[2] = pstImage2->aphyPhyAddr[0];
        pstIocImage->stride[2]  = pstImage2->azu16Stride[0];
        pstImage                = pstImage2;
    }
    if (pstImage1)
    {
        pstIocImage->address[1] = pstImage1->aphyPhyAddr[0];
        pstIocImage->stride[1]  = pstImage1->azu16Stride[0];
        pstImage                = pstImage1;
    }
    if (pstImage0)
    {
        pstIocImage->address[0] = pstImage0->aphyPhyAddr[0];
        pstIocImage->stride[0]  = pstImage0->azu16Stride[0];
        pstImage                = pstImage0;
    }
    if (!pstImage)
    {
        IVE_MSG(IVE_MSG_ERR, "NULL image ptr when config image.\n");
        return MI_IVE_ERR_ILLEGAL_PARAM;
    }

    s32Ret = _MI_IVE_IMPL_TransformFmt(pstImage->eType, &pstIocImage->format);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstIocImage->width  = pstImage->u16Width;
    pstIocImage->height = pstImage->u16Height;
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_Filter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_CSC(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_CscCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_FilterAndCSC(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterAndCscCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Sobel(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH, MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_MagAndAng(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag, MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Dilate(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DilateCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Erode(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ErodeCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Thresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_THRESH;
    pstConfig->eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->input, pstSrc, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstDst, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstConfig->coeff_thresh.low  = pstCtrl->u8LowThr;
    pstConfig->coeff_thresh.high = pstCtrl->u8HighThr;
    pstConfig->coeff_thresh.min  = pstCtrl->u8MinVal;
    pstConfig->coeff_thresh.mid  = pstCtrl->u8MidVal;
    pstConfig->coeff_thresh.max  = pstCtrl->u8MaxVal;
    pstConfig->coeff_thresh.mode = pstCtrl->eMode;

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_And(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_AND;
    pstConfig->eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->input, pstSrc1, pstSrc2, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstDst, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_Sub(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_SUB;
    pstConfig->eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->input, pstSrc1, pstSrc2, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstDst, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstConfig->coeff_sub.mode = pstCtrl->eMode;

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_Or(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_OR;
    pstConfig->eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->input, pstSrc1, pstSrc2, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstDst, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_Integ(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_IntegCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Hist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_ThreshS16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshS16Ctrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_THRESH_S16;
    pstConfig->eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->input, pstSrc, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstDst, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstConfig->coeff_thresh_s16.low  = pstCtrl->s16LowThr;
    pstConfig->coeff_thresh_s16.high = pstCtrl->s16HighThr;
    pstConfig->coeff_thresh_s16.min  = pstCtrl->un8MinVal.u8Val;
    pstConfig->coeff_thresh_s16.mid  = pstCtrl->un8MidVal.u8Val;
    pstConfig->coeff_thresh_s16.max  = pstCtrl->un8MaxVal.u8Val;
    pstConfig->coeff_thresh_s16.mode = pstCtrl->eMode;

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_ThreshU16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshU16Ctrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_THRESH_U16;
    pstConfig->eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->input, pstSrc, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstDst, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstConfig->coeff_thresh_u16.low  = pstCtrl->u16LowThr;
    pstConfig->coeff_thresh_u16.high = pstCtrl->u16HighThr;
    pstConfig->coeff_thresh_u16.min  = pstCtrl->u8MinVal;
    pstConfig->coeff_thresh_u16.mid  = pstCtrl->u8MidVal;
    pstConfig->coeff_thresh_u16.max  = pstCtrl->u8MaxVal;
    pstConfig->coeff_thresh_u16.mode = pstCtrl->eMode;

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_16To8Bit(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_16bitTo8BitCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_OrdStatFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_OrdStatFilter_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Map(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcMemInfo_t *pstMap, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Add(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_ADD;
    pstConfig->eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->input, pstSrc1, pstSrc2, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstDst, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstConfig->coeff_add.mode     = pstCtrl->eMode;
    pstConfig->coeff_add.weight_x = pstCtrl->u0q16X;
    pstConfig->coeff_add.weight_y = pstCtrl->u0q16Y;

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_Xor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_XOR;
    pstConfig->eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->input, pstSrc1, pstSrc2, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstDst, NULL, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_Ncc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstMemInfo_t *pstDst, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Ccl(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_CclCtrl_t *pstCtrl, MI_PHY u64PhyMidMem, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Gmm(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg, MI_IVE_DstImage_t *pstBg, MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstCtrl, MI_U8 bRestartLearning, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Lbp(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Sad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    if ((MI_U32)pstCtrl->eMode > E_MI_IVE_SAD_MODE_MB_16X16)
    {
        IVE_MSG(IVE_MSG_ERR, "err sad mode=%d\n", pstCtrl->eMode);
        return MI_IVE_ERR_ILLEGAL_PARAM;
    }

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_SAD;
    pstConfig->eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->input, pstSrc1, pstSrc2, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    if (pstCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_THRESH)
    {
        s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstThr, NULL, NULL);
    }
    else if (pstCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD || pstCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD)
    {
        s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstSad, NULL, NULL);
    }
    else
    {
        s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstSad, pstThr, NULL);
    }
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstConfig->coeff_sad.thresh     = pstCtrl->u16Thr;
    pstConfig->coeff_sad.min        = pstCtrl->u8MinVal;
    pstConfig->coeff_sad.max        = pstCtrl->u8MaxVal;
    pstConfig->coeff_sad.block_mode = pstCtrl->eMode;
    pstConfig->coeff_sad.out_mode   = pstCtrl->eOutCtrl;

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_Resize(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_ResizeCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Bernsen(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_BernsenCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_AdpThresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg, MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Bat(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH, MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_MatrixTransform(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2, MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_ImageDot(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_AlphaBlending(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_Bgblur(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcUvMask, MI_IVE_SrcImage_t *pstSrcOri, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_DstImage_t *pstDst, MI_IVE_BgBlurCtrl_t *pstCtrl, MI_PHY u64PhyMidMem, MI_U8 u8TaskPriority)
{
    return MI_IVE_ERR_NOT_SUPPORT;
}

MI_S32 MI_IVE_IMPL_MAU(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstLeftMat, MI_IVE_SrcImage_t *pstRightMat, MI_IVE_SrcImage_t *pstLeftIdxMat, MI_IVE_SrcImage_t *pstRightIdxMat, MI_IVE_DstImage_t *pstDst, MI_IVE_DstImage_t *pstSortMat, MI_IVE_DstImage_t *pstSortIdxMat, MI_IVE_MAUCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;
    DRV_IVE_IOC_COEFF_MAU *pstCoeff;
    MI_IVE_DstImage_t *    pstTempDst;
    MI_IVE_DstImage_t *    pstTempSortMat;
    MI_IVE_DstImage_t *    pstTempSortIdxMat;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_MAU;
    pstConfig->eTaskPriority = u8TaskPriority;

    pstCoeff                = &pstConfig->coeff_mau;
    pstCoeff->eMode         = pstCtrl->eMode;
    pstCoeff->eOutMode      = pstCtrl->eOutMode;
    pstCoeff->bInFp32ToFp16 = pstCtrl->bInFp32ToFp16;

    s32Ret = _MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stInMat[0], pstLeftMat);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stInMat[1], pstRightMat);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstTempDst        = pstDst;
    pstTempSortMat    = pstSortMat;
    pstTempSortIdxMat = pstSortIdxMat;
    if (pstCtrl->eOutMode == E_MI_IVE_MAU_OUT_MODE_RESULT_ONLY)
    {
        pstTempSortMat    = NULL;
        pstTempSortIdxMat = NULL;
    }
    else if (pstCtrl->eOutMode == E_MI_IVE_MAU_OUT_MODE_SORT_ONLY)
    {
        pstTempDst = NULL;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&pstConfig->output, pstTempDst, pstTempSortMat, pstTempSortIdxMat);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    if (pstCtrl->bUseLeftIdxMat)
    {
        s32Ret = _MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stInIdxMat[0], pstLeftIdxMat);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
    }
    else
    {
        pstCoeff->stInIdxMat[0].width  = 0;
        pstCoeff->stInIdxMat[0].height = 0;
    }

    if (pstCtrl->bUseRightIdxMat)
    {
        s32Ret = _MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stInIdxMat[1], pstRightIdxMat);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
    }
    else
    {
        pstCoeff->stInIdxMat[1].width  = 0;
        pstCoeff->stInIdxMat[1].height = 0;
    }

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_OPF(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstPrePyr, MI_IVE_SrcImage_t *pstCurPyr, MI_IVE_SrcMemInfo_t *pstCornerDataPre, MI_IVE_DstMemInfo_t *pstCornerDataCur, MI_IVE_DstMemInfo_t *pstStatus, MI_IVE_DstMemInfo_t *pstErr, MI_IVE_LkOPFPyrCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;
    DRV_IVE_IOC_COEFF_OPF *pstCoeff;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_OPF;
    pstConfig->eTaskPriority = u8TaskPriority;

    pstCoeff               = &pstConfig->coeff_opf;
    pstCoeff->u16CornerNum = pstCtrl->u16CornerNum;
    pstCoeff->u8MinEigThr  = pstCtrl->u0q8MinEigThr;
    pstCoeff->u8IterCount  = pstCtrl->u8IterCount;
    pstCoeff->u8Epsilon    = pstCtrl->u0q8Epsilon;
    pstCoeff->u8PyramidLv  = pstCtrl->u8PyramidLv;
    pstCoeff->eOutMode     = pstCtrl->eOutMode;
    pstCoeff->bUseInitFlow = pstCtrl->bUseInitFlow;

    switch (pstCtrl->u8PyramidLv)
    {
        case 4:
            if (_MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stPrePyrImg[3], &pstPrePyr[3]) != MI_SUCCESS
                || _MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stCurPyrImg[3], &pstCurPyr[3]) != MI_SUCCESS)
            {
                return MI_IVE_ERR_ILLEGAL_PARAM;
            }
        case 3:
            if (_MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stPrePyrImg[2], &pstPrePyr[2]) != MI_SUCCESS
                || _MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stCurPyrImg[2], &pstCurPyr[2]) != MI_SUCCESS)
            {
                return MI_IVE_ERR_ILLEGAL_PARAM;
            }
        case 2:
            if (_MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stPrePyrImg[1], &pstPrePyr[1]) != MI_SUCCESS
                || _MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stCurPyrImg[1], &pstCurPyr[1]) != MI_SUCCESS)
            {
                return MI_IVE_ERR_ILLEGAL_PARAM;
            }
        case 1:
            if (_MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stPrePyrImg[0], &pstPrePyr[0]) != MI_SUCCESS
                || _MI_IVE_IMPL_ConfigMultiPlanes(&pstCoeff->stCurPyrImg[0], &pstCurPyr[0]) != MI_SUCCESS)
            {
                return MI_IVE_ERR_ILLEGAL_PARAM;
            }
            break;
        default:
            IVE_MSG(IVE_MSG_ERR, "u8PyramidLv=%d\n", pstCtrl->u8PyramidLv);
            return MI_IVE_ERR_ILLEGAL_PARAM;
    }

    pstConfig->input.address[0]  = pstCornerDataPre->phyPhyAddr;
    pstConfig->input.address[1]  = pstCornerDataCur->phyPhyAddr;
    pstConfig->input.width       = pstPrePyr->u16Width;
    pstConfig->input.height      = pstPrePyr->u16Height;
    pstConfig->output.address[0] = pstCornerDataCur->phyPhyAddr;
    pstConfig->output.address[1] = pstStatus->phyPhyAddr;
    pstConfig->output.address[2] = pstErr->phyPhyAddr;

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_FAST(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_MemInfo_t *pstCornerData, MI_IVE_MemInfo_t *pstScore, MI_IVE_FASTCtrl_t *pstCtrl, MI_PHY u64PhyMidMem, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;
    DRV_IVE_IOC_COEFF_FAST *pstCoeff;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_FAST;
    pstConfig->eTaskPriority = u8TaskPriority;

    pstCoeff                      = &pstConfig->coeff_fast;
    pstCoeff->eOutMode            = pstCtrl->eOutMode;
    pstCoeff->u8FastThr           = pstCtrl->u8FastThr;
    pstCoeff->u16MaxSortCornerNum = pstCtrl->u16MaxSortCornerNum;
    pstCoeff->eMode               = E_DRV_IVE_IOC_FAST_FAS_T16_BASE;
    if (pstCtrl->bUseNonMaxSuppress)
    {
        pstCoeff->eMode += E_DRV_IVE_IOC_FAST_FAS_T16_WITH_SUPRRESS;
    }
    if (pstCtrl->bSortCornerData)
    {
        pstCoeff->eMode += E_DRV_IVE_IOC_FAST_FAS_T16_WITH_SORT;
    }
    if (pstCtrl->eMode == E_MI_IVE_FAST_MODE_FAST8)
    {
        pstCoeff->eMode += E_DRV_IVE_IOC_FAST_FAS_T8_BASE;
    }
    else if (pstCtrl->eMode == E_MI_IVE_FAST_MODE_FAST12)
    {
        pstCoeff->eMode += E_DRV_IVE_IOC_FAST_FAS_T12_BASE;
    }

    s32Ret = _MI_IVE_IMPL_ConfigMultiPlanes(&pstConfig->input, pstSrc);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstConfig->output.address[0] = pstCornerData->phyPhyAddr;
    pstConfig->output.address[1] = pstScore->phyPhyAddr;
    pstConfig->output.address[2] = u64PhyMidMem;

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_DMA(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DMACtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32              s32Ret;
    DRV_IVE_FILE_DATA * pstFileData;
    DRV_IVE_IOC_CONFIG *pstConfig;
    DRV_IVE_IOC_COEFF_DMA *pstCoeff;

    IVE_CHECK_HANDLE(hHandle);

    pstFileData = g_pstFileData[hHandle];
    IVE_CHECK_PTR(pstFileData);
    IVE_CHECK_IDLE(pstFileData);

    pstConfig                = &pstFileData->ioc_config;
    pstConfig->op_type       = E_DRV_IVE_IOC_OP_TYPE_DMA;
    pstConfig->eTaskPriority = u8TaskPriority;

    pstCoeff                = &pstConfig->coeff_dma;
    pstCoeff->ePaddingMode  = pstCtrl->ePaddingMode;
    pstCoeff->u8WidthIntval = pstCtrl->u8WidthIntval;
    pstCoeff->u8CopyLen     = pstCtrl->u8CopyLen;
    pstCoeff->u8AlignVal    = pstCtrl->u8PaddingVal;
    pstCoeff->bCopyFromTail = pstCtrl->bCopyFromTail;

    s32Ret = _MI_IVE_IMPL_ConfigMultiPlanes(&pstConfig->input, pstSrc);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigMultiPlanes(&pstConfig->output, pstDst);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    if (pstCtrl->u8HeightIntval > 1)
    {
        pstConfig->input.stride[0] *= pstCtrl->u8HeightIntval;
    }

    s32Ret = _MI_IVE_IMPL_StartHw(pstFileData);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
    return s32Ret;
}
