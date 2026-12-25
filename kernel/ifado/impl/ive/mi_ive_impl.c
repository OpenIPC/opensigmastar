#include "cam_os_wrapper.h"
#include "MsTypes.h"
#include "hal_common/drv_ive_st.h"
#include "hal_common/ifado/hal_ive_reg.h"
#include "hal_common/ifado/hal_ive.h"
#include "hal_common/hal_ive_common.h"
#include "mi_common_datatype.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "hal_common/drv_ive_datatype.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/internal/kernel/mi_device.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_ive_datatype.h"
#include "mi_ive_impl.h"
#include "mi_ive_debug.h"
#include "hal_common/drv_ive_common.h"
#include "hal_common/drv_ive.h"
#include "hal_common/drv_ive_clk.h"
#include "hal_common/drv_ive_module.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_ive

MI_BOOL         IS_PRINT_MATCH_ive(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_ive(void);

#define IVE_CHN_NUM            256
#define IVE_WORK_QUEUE_DEPTH   16
#define IVE_SUSPEND_WAIT_TIMES 200
#define IVE_DONE_WAIT_TIMES    5000
#define IVE_POLL_TIMEOUT_MS    5000

ive_dev_data *dev_data;

ive_file_data *g_pstFileData[IVE_CHN_NUM];

static CamOsMutex_t g_stChnMutex;

static inline ive_file_data *_MI_IVE_IMPL_GetFileData(MI_IVE_HANDLE hHandle)
{
    if (hHandle < 0 || hHandle >= IVE_CHN_NUM)
    {
        return NULL;
    }
    return g_pstFileData[hHandle];
}

static void _MI_IVE_IMPL_DriverProbe(void)
{
    ss_phys_addr_t u64BankBase[2] = {0};
    int            ret;

    dev_data = CamOsMemCalloc(1, sizeof(ive_dev_data));
    if (!dev_data)
    {
        IVE_MSG(IVE_MSG_ERR, "can't allocate dev data buffer\n");
        return;
    }

    if (drv_ive_module_get_resource(dev_data, u64BankBase))
    {
        IVE_MSG(IVE_MSG_ERR, "can't get device resource\n");
        goto RELEASE;
    }

    CamOsMutexInit(&dev_data->mutex);
    CamOsAtomicSet(&dev_data->stChnCnt, 0);

    if (ive_drv_init(&dev_data->drv_handle, u64BankBase) < 0)
    {
        IVE_MSG(IVE_MSG_ERR, "can't init driver\n");
        goto RELEASE;
    }

    if (drv_ive_clock_init(dev_data))
    {
        IVE_MSG(IVE_MSG_ERR, "can't init clock\n");
        goto RELEASE;
    }

    CamOsWorkQueueCreate(&dev_data->work_queue, "ive_queue", IVE_WORK_QUEUE_DEPTH);
    ret = CamOsIrqRequest(dev_data->irq, drv_ive_isr, "ive_isr", dev_data);
    if (ret)
    {
        IVE_MSG(IVE_MSG_ERR, "register ive isr failed(irq:%d, errno:%d)\n", dev_data->irq, ret);
        goto RELEASE_CLK;
    }
    return;

RELEASE_CLK:
    CamOsWorkQueueDestroy(dev_data->work_queue);
    drv_ive_clock_release(dev_data);
RELEASE:
    CamOsMemRelease(dev_data);
    dev_data = NULL;
}

static inline void _MI_IVE_IMPL_DriverRemove(void)
{
    int i;

    for (i = 0; i < IVE_CHN_NUM; i++)
    {
        if (g_pstFileData[i])
        {
            IVE_MSG(IVE_MSG_WRN, "chn %d is alive, force release\n", i);
            CamOsMemRelease(g_pstFileData[i]);
            g_pstFileData[i] = NULL;
        }
    }

    CamOsIrqFree(dev_data->irq, dev_data);
    CamOsWorkQueueDestroy(dev_data->work_queue);
    drv_ive_clock_release(dev_data);
    CamOsMutexDestroy(&dev_data->mutex);
    ive_drv_release(&dev_data->drv_handle);
    CamOsMemRelease(dev_data);
    dev_data = NULL;
}

static void MI_IVE_IMPL_RegisterDev(void)
{
    mi_sys_ModuleDevInfo_t *pstDevInfo = CamOsMemCalloc(1, sizeof(mi_sys_ModuleDevInfo_t));

    if (!pstDevInfo)
    {
        IVE_MSG(IVE_MSG_ERR, "Alloc dev info fail \n");
        return;
    }

    pstDevInfo->eModuleId = E_MI_MODULE_ID_IVE;
    dev_data->hMiDev      = g_mi_sys_internal_apis.mi_sys_RegisterDev(pstDevInfo, dev_data, MI_IVE_DEBUG_GetModDbgParam(), MI_DEVICE_GetSelfDir_ive());
    CamOsMemRelease(pstDevInfo);
}

static void MI_IVE_IMPL_UnregisterDev(void)
{
    MI_S32 s32Ret = g_mi_sys_internal_apis.mi_sys_UnRegisterDev(dev_data->hMiDev);

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(173, "mi_sys_UnRegisterDev failed, err:%x\n", s32Ret);
    }
}

void MI_IVE_IMPL_Insmod(void)
{
    CamOsMutexInit(&g_stChnMutex);
    _MI_IVE_IMPL_DriverProbe();
    if (dev_data)
    {
        MI_IVE_DEBUG_InitProcFs(dev_data);
    }
}

void MI_IVE_IMPL_Rmmod(void)
{
    if (dev_data)
    {
        MI_IVE_DEBUG_DeinitProcFs();
        _MI_IVE_IMPL_DriverRemove();
    }
    CamOsMutexDestroy(&g_stChnMutex);
}

MI_S32 MI_IVE_IMPL_Resume(void)
{
    if (!dev_data)
    {
        return MI_SUCCESS;
    }

    CamOsMutexLock(&dev_data->mutex);
    if (CamOsAtomicRead(&dev_data->drv_handle.dev_state) != IVE_DRV_STATE_SUSPEND)
    {
        CamOsMutexUnlock(&dev_data->mutex);
        return MI_IVE_ERR_NOT_PERM;
    }

    drv_ive_clock_enable(dev_data);
    CamOsAtomicSet(&dev_data->drv_handle.dev_state, IVE_DRV_STATE_READY);
    CamOsWorkQueueAdd(dev_data->work_queue, drv_ive_isr_post_proc, dev_data, 0);
    CamOsMutexUnlock(&dev_data->mutex);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_Suspend(void)
{
    u16 u16Times = 0;

    if (!dev_data)
    {
        return MI_SUCCESS;
    }

    CamOsMutexLock(&dev_data->mutex);
    if (CamOsAtomicRead(&dev_data->drv_handle.dev_state) == IVE_DRV_STATE_SUSPEND)
    {
        CamOsMutexUnlock(&dev_data->mutex);
        return MI_IVE_ERR_NOT_PERM;
    }

    if (CamOsAtomicRead(&dev_data->drv_handle.dev_state) != IVE_DRV_STATE_READY)
    {
        while (u16Times++ < IVE_SUSPEND_WAIT_TIMES)
        {
            if (CamOsAtomicRead(&dev_data->drv_handle.dev_state) == IVE_DRV_STATE_READY)
            {
                break;
            }
            CamOsUsDelay(1000);
        }

        if (CamOsAtomicRead(&dev_data->drv_handle.dev_state) != IVE_DRV_STATE_READY)
        {
            IVE_MSG(IVE_MSG_ERR, "wait done timeout, dev state=%d\n", CamOsAtomicRead(&dev_data->drv_handle.dev_state));
            CamOsMutexUnlock(&dev_data->mutex);
            return MI_IVE_ERR_SYS_TIMEOUT;
        }
    }

    CamOsAtomicSet(&dev_data->drv_handle.dev_state, IVE_DRV_STATE_SUSPEND);
    drv_ive_clock_disable(dev_data);
    CamOsMutexUnlock(&dev_data->mutex);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_Create(MI_IVE_HANDLE hHandle, void **ppDebugMemUsrVa)
{
    ive_file_data *file_data;

    if (hHandle < 0 || hHandle >= IVE_CHN_NUM)
    {
        IVE_MSG(IVE_MSG_ERR, "invalid chn %d\n", hHandle);
        return MI_IVE_ERR_INVALID_CHNID;
    }

    if (!dev_data)
    {
        return MI_IVE_ERR_FAILED;
    }

    CamOsMutexLock(&g_stChnMutex);
    if (g_pstFileData[hHandle])
    {
        IVE_MSG(IVE_MSG_ERR, "chn %d file data exist %p\n", hHandle, g_pstFileData[hHandle]);
        CamOsMutexUnlock(&g_stChnMutex);
        return MI_IVE_ERR_EXIST;
    }

    file_data = CamOsMemCalloc(1, sizeof(ive_file_data));
    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "error: can't allocate buffer\n");
        CamOsMutexUnlock(&g_stChnMutex);
        return MI_IVE_ERR_NOMEM;
    }

    if (CamOsAtomicAddReturn(&dev_data->stChnCnt, 1) == 1)
    {
        MI_IVE_IMPL_RegisterDev();
        if (drv_ive_clock_enable(dev_data))
        {
            MI_IVE_IMPL_UnregisterDev();
            CamOsAtomicSubReturn(&dev_data->stChnCnt, 1);
            CamOsMemRelease(file_data);
            CamOsMutexUnlock(&g_stChnMutex);
            return MI_IVE_ERR_FAILED;
        }
    }

    if (MI_IVE_DEBUG_InitChnDbgInfo(hHandle, ppDebugMemUsrVa) != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "error: %d can't init dbg info\n", hHandle);
    }

    file_data->dev_data              = dev_data;
    file_data->state                 = IVE_FILE_STATE_READY;
    file_data->eTaskResult           = E_IVE_TASK_INIT;
    file_data->bUseMiPoll            = 0;
    file_data->ioc_config.pvFileData = file_data;
    CamOsConditionInit(&file_data->wait_queue);
    g_pstFileData[hHandle] = file_data;
    CamOsMutexUnlock(&g_stChnMutex);
    return MI_SUCCESS;
}

static inline void _MI_IVE_DestroyChnRes(MI_IVE_HANDLE hHandle)
{
    ive_file_data *file_data = g_pstFileData[hHandle];

    CamOsMutexLock(&g_stChnMutex);
    g_pstFileData[hHandle] = NULL;
    CamOsConditionDeinit(&file_data->wait_queue);
    if (file_data->bUseMiPoll && file_data->pstPollFile)
    {
        MI_COMMON_ReleasePollFd(&file_data->pstPollFile);
    }

    if (CamOsAtomicDecAndTest(&dev_data->stChnCnt))
    {
        drv_ive_clock_disable(dev_data);
        MI_IVE_IMPL_UnregisterDev();
    }

    CamOsMemRelease(file_data);
    CamOsMutexUnlock(&g_stChnMutex);
}

MI_S32 MI_IVE_IMPL_Destroy(MI_IVE_HANDLE hHandle)
{
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    if (file_data->state != IVE_FILE_STATE_READY)
    {
        IVE_MSG(IVE_MSG_ERR, "chn %d file state is %d\n", hHandle, file_data->state);
        return MI_IVE_ERR_BUSY;
    }

    if (MI_IVE_DEBUG_DeinitChnDbgInfo(hHandle, FALSE) != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "error: %d can't deinit dbg info\n", hHandle);
    }

    CamOsMutexLock(&dev_data->mutex);
    drv_ive_extract_request_by_chn(&dev_data->drv_handle, file_data);
    CamOsMutexUnlock(&dev_data->mutex);

    _MI_IVE_DestroyChnRes(hHandle);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_ForceDestroy(MI_IVE_HANDLE hHandle)
{
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_BOOL        bWaitDone = FALSE;
    u16            u16Times  = IVE_DONE_WAIT_TIMES;

    if (!file_data)
    {
        return MI_SUCCESS;
    }

    if (MI_IVE_DEBUG_DeinitChnDbgInfo(hHandle, TRUE) != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "error: %d can't deinit dbg info\n", hHandle);
    }

    CamOsMutexLock(&dev_data->mutex);
    if (file_data->state == IVE_FILE_STATE_READY || file_data->state == IVE_FILE_STATE_DONE)
    {
        drv_ive_extract_request_by_chn(&dev_data->drv_handle, file_data);
    }
    else if (file_data->state == IVE_FILE_STATE_IN_QUEUE)
    {
        drv_ive_extract_request_by_chn(&dev_data->drv_handle, file_data);
    }
    else if (file_data->state == IVE_FILE_STATE_PROCESSING)
    {
        bWaitDone = TRUE;
    }
    CamOsMutexUnlock(&dev_data->mutex);

    if (bWaitDone)
    {
        while (u16Times-- && *(volatile IVE_FILE_STATE *)&file_data->state != IVE_FILE_STATE_DONE)
        {
            CamOsUsSleep(1000);
        }

        if (file_data->state == IVE_FILE_STATE_DONE)
        {
            CamOsMutexLock(&dev_data->mutex);
            drv_ive_extract_request_by_chn(&dev_data->drv_handle, file_data);
            CamOsMutexUnlock(&dev_data->mutex);
        }
        else
        {
            IVE_MSG(IVE_MSG_ERR, "wait done timeout, chn %d file state=%d\n", hHandle, file_data->state);
            MI_IVE_IMPL_Reset(hHandle);
        }
    }

    _MI_IVE_DestroyChnRes(hHandle);
    return MI_SUCCESS;
}

static MI_S32 MI_IVE_IMPL_StartHw(ive_file_data *file_data)
{
    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    if (file_data->state != IVE_FILE_STATE_READY)
    {
        IVE_MSG(IVE_MSG_ERR, "One file can request once at the same time only\n");
        return IVE_IOC_ERROR_BUSY;
    }
    return ive_drv_process(&file_data->dev_data->drv_handle, file_data);
}

static void MI_IVE_IMPL_ReleaseFd(MI_COMMON_PollFile_t *c)
{
    ive_file_data *file_data = (ive_file_data *)c->private;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return;
    }
    file_data->pstPollFile = NULL;
}

static MI_COMMON_PollFlag_e MI_IVE_IMPL_PollFdState(MI_COMMON_PollFile_t *c)
{
    ive_file_data *file_data = (ive_file_data *)c->private;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    if (file_data->state == IVE_FILE_STATE_READY || file_data->state == IVE_FILE_STATE_DONE)
    {
        file_data->state = IVE_FILE_STATE_READY;
        return E_MI_COMMON_FRAME_READY_FOR_READ;
    }
    return E_MI_COMMON_POLL_NOT_READY;
}

MI_S32 MI_IVE_IMPL_GetPollData(MI_IVE_HANDLE hHandle, void **pPrivate, MI_S32 s32Fd)
{
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);

    if (!file_data || !pPrivate)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    if (MI_COMMON_GetPoll(&file_data->pstPollFile, MI_IVE_IMPL_PollFdState, MI_IVE_IMPL_ReleaseFd, file_data, s32Fd) != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "MI_COMMON_GetPoll failed\n");
        return -1;
    }

    file_data->bUseMiPoll = 1;
    *pPrivate             = file_data->pstPollFile;
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_Reset(MI_IVE_HANDLE hHandle)
{
    MI_IVE_DEBUG_ModDbgParam_t *pstDbgParam;
    ive_file_data *             file_data = _MI_IVE_IMPL_GetFileData(hHandle);

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    if (file_data->state == IVE_FILE_STATE_IN_QUEUE)
    {
        IVE_MSG(IVE_MSG_ERR, "Current request timeout without shedule\n");
    }
    else
    {
        IVE_MSG(IVE_MSG_ERR, "Polling fail, task info: type=%d, w/h=%d/%d\n", file_data->ioc_config.op_type, file_data->ioc_config.input.width,
                file_data->ioc_config.input.height);
        MI_IVE_DEBUG_UpdateTimeoutInfo(file_data);
    }

    pstDbgParam = MI_IVE_DEBUG_GetModDbgParam();
    if (pstDbgParam)
    {
        pstDbgParam->stDbgStat.u32ResetCnt++;
    }

    drv_ive_reset_status(file_data);
    return MI_SUCCESS;
}

MI_S32 MI_IVE_IMPL_Poll(MI_IVE_HANDLE hHandle)
{
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_S32         s32Ret;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    if (file_data->state == IVE_FILE_STATE_READY)
    {
        return MI_SUCCESS;
    }

    s32Ret = CamOsConditionTimedWait(&file_data->wait_queue, file_data->state == IVE_FILE_STATE_DONE, IVE_POLL_TIMEOUT_MS);
    if (file_data->state == IVE_FILE_STATE_DONE)
    {
        file_data->state = IVE_FILE_STATE_READY;
        return MI_SUCCESS;
    }

    MI_IVE_IMPL_Reset(hHandle);
    if (s32Ret)
    {
        IVE_MSG(IVE_MSG_ERR, "CamOsConditionTimedWait timeout, err:%d.\n", s32Ret);
    }
    return -1;
}

static MI_S32 _MI_IVE_IMPL_TransformFmt(MI_IVE_ImageType_e eImageType, IVE_IOC_IMAGE_FORMAT *peIocImageType)
{
    static const struct
    {
        MI_IVE_ImageType_e   eImageType;
        IVE_IOC_IMAGE_FORMAT eIocImageType;
    } astFmtTable[] = {
        {E_MI_IVE_IMAGE_TYPE_U8C1, IVE_IOC_IMAGE_FORMAT_B8C1},
        {E_MI_IVE_IMAGE_TYPE_S8C1, IVE_IOC_IMAGE_FORMAT_B8C1},
        {E_MI_IVE_IMAGE_TYPE_YUV420SP, IVE_IOC_IMAGE_FORMAT_420SP},
        {E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21, IVE_IOC_IMAGE_FORMAT_420SP},
        {E_MI_IVE_IMAGE_TYPE_YUV422SP, IVE_IOC_IMAGE_FORMAT_422SP},
        {E_MI_IVE_IMAGE_TYPE_S16C1, IVE_IOC_IMAGE_FORMAT_B16C1},
        {E_MI_IVE_IMAGE_TYPE_U16C1, IVE_IOC_IMAGE_FORMAT_B16C1},
        {E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE, IVE_IOC_IMAGE_FORMAT_B8C3_PACK},
        {E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR, IVE_IOC_IMAGE_FORMAT_B8C3_PLAN},
        {E_MI_IVE_IMAGE_TYPE_S32C1, IVE_IOC_IMAGE_FORMAT_B32C1},
        {E_MI_IVE_IMAGE_TYPE_U32C1, IVE_IOC_IMAGE_FORMAT_B32C1},
        {E_MI_IVE_IMAGE_TYPE_S64C1, IVE_IOC_IMAGE_FORMAT_B64C1},
        {E_MI_IVE_IMAGE_TYPE_U64C1, IVE_IOC_IMAGE_FORMAT_B64C1},
        {E_MI_IVE_IMAGE_TYPE_YUV422_YUYV, IVE_IOC_IMAGE_FORMAT_422YUYV},
    };
    MI_S32 i;

    for (i = 0; i < sizeof(astFmtTable) / sizeof(astFmtTable[0]); i++)
    {
        if (astFmtTable[i].eImageType == eImageType)
        {
            *peIocImageType = astFmtTable[i].eIocImageType;
            return MI_SUCCESS;
        }
    }
    return MI_IVE_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_IVE_IMPL_ConfigSinglePlane(ive_ioc_image *pstIocImage, MI_IVE_Image_t *pstImage0, MI_IVE_Image_t *pstImage1)
{
    MI_IVE_Image_t *pstImage = NULL;
    MI_S32          s32Ret;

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
        IVE_MSG(IVE_MSG_ERR, "can't transform input type=%d\n", pstImage->eType);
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
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_S32         s32Ret;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    file_data->ioc_config.op_type       = IVE_IOC_OP_TYPE_THRESH;
    file_data->ioc_config.eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input, pstSrc, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output, pstDst, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    file_data->ioc_config.coeff_thresh.low  = pstCtrl->u8LowThr;
    file_data->ioc_config.coeff_thresh.high = pstCtrl->u8HighThr;
    file_data->ioc_config.coeff_thresh.min  = pstCtrl->u8MinVal;
    file_data->ioc_config.coeff_thresh.mid  = pstCtrl->u8MidVal;
    file_data->ioc_config.coeff_thresh.max  = pstCtrl->u8MaxVal;
    file_data->ioc_config.coeff_thresh.mode = pstCtrl->eMode;

    s32Ret = MI_IVE_IMPL_StartHw(file_data);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_And(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_S32         s32Ret;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    file_data->ioc_config.op_type       = IVE_IOC_OP_TYPE_AND;
    file_data->ioc_config.eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input, pstSrc1, pstSrc2);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output, pstDst, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = MI_IVE_IMPL_StartHw(file_data);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_Sub(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_S32         s32Ret;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    file_data->ioc_config.op_type       = IVE_IOC_OP_TYPE_SUB;
    file_data->ioc_config.eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input, pstSrc1, pstSrc2);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output, pstDst, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    file_data->ioc_config.coeff_sub.mode = pstCtrl->eMode;

    s32Ret = MI_IVE_IMPL_StartHw(file_data);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_Or(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_S32         s32Ret;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    file_data->ioc_config.op_type       = IVE_IOC_OP_TYPE_OR;
    file_data->ioc_config.eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input, pstSrc1, pstSrc2);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output, pstDst, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = MI_IVE_IMPL_StartHw(file_data);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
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
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_S32         s32Ret;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    file_data->ioc_config.op_type       = IVE_IOC_OP_TYPE_THRESH_S16;
    file_data->ioc_config.eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input, pstSrc, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output, pstDst, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    file_data->ioc_config.coeff_thresh_s16.low  = pstCtrl->s16LowThr;
    file_data->ioc_config.coeff_thresh_s16.high = pstCtrl->s16HighThr;
    file_data->ioc_config.coeff_thresh_s16.min  = pstCtrl->un8MinVal.u8Val;
    file_data->ioc_config.coeff_thresh_s16.mid  = pstCtrl->un8MidVal.u8Val;
    file_data->ioc_config.coeff_thresh_s16.max  = pstCtrl->un8MaxVal.u8Val;
    file_data->ioc_config.coeff_thresh_s16.mode = pstCtrl->eMode;

    s32Ret = MI_IVE_IMPL_StartHw(file_data);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_ThreshU16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshU16Ctrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_S32         s32Ret;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    file_data->ioc_config.op_type       = IVE_IOC_OP_TYPE_THRESH_U16;
    file_data->ioc_config.eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input, pstSrc, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output, pstDst, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    file_data->ioc_config.coeff_thresh_u16.low  = pstCtrl->u16LowThr;
    file_data->ioc_config.coeff_thresh_u16.high = pstCtrl->u16HighThr;
    file_data->ioc_config.coeff_thresh_u16.min  = pstCtrl->u8MinVal;
    file_data->ioc_config.coeff_thresh_u16.mid  = pstCtrl->u8MidVal;
    file_data->ioc_config.coeff_thresh_u16.max  = pstCtrl->u8MaxVal;
    file_data->ioc_config.coeff_thresh_u16.mode = pstCtrl->eMode;

    s32Ret = MI_IVE_IMPL_StartHw(file_data);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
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
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_S32         s32Ret;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    file_data->ioc_config.op_type       = IVE_IOC_OP_TYPE_ADD;
    file_data->ioc_config.eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input, pstSrc1, pstSrc2);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output, pstDst, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    file_data->ioc_config.coeff_add.mode     = pstCtrl->eMode;
    file_data->ioc_config.coeff_add.weight_x = pstCtrl->u0q16X;
    file_data->ioc_config.coeff_add.weight_y = pstCtrl->u0q16Y;

    s32Ret = MI_IVE_IMPL_StartHw(file_data);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_IVE_IMPL_Xor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    ive_file_data *file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_S32         s32Ret;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    file_data->ioc_config.op_type       = IVE_IOC_OP_TYPE_XOR;
    file_data->ioc_config.eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input, pstSrc1, pstSrc2);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output, pstDst, NULL);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    s32Ret = MI_IVE_IMPL_StartHw(file_data);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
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
    ive_file_data * file_data = _MI_IVE_IMPL_GetFileData(hHandle);
    MI_IVE_Image_t *pstOut0   = pstSad;
    MI_IVE_Image_t *pstOut1   = pstThr;
    MI_S32          s32Ret;

    if (!file_data)
    {
        IVE_MSG(IVE_MSG_ERR, "get NULL ptr\n");
        return MI_IVE_ERR_NULL_PTR;
    }

    file_data->ioc_config.op_type       = IVE_IOC_OP_TYPE_SAD;
    file_data->ioc_config.eTaskPriority = u8TaskPriority;

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input, pstSrc1, pstSrc2);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    if (pstCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_THRESH)
    {
        pstOut0 = pstThr;
        pstOut1 = NULL;
    }
    else if (pstCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD || pstCtrl->eOutCtrl == E_MI_IVE_SAD_OUT_CTRL_8BIT_SAD)
    {
        pstOut1 = NULL;
    }

    s32Ret = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output, pstOut0, pstOut1);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    file_data->ioc_config.coeff_sad.thresh     = pstCtrl->u16Thr;
    file_data->ioc_config.coeff_sad.min        = pstCtrl->u8MinVal;
    file_data->ioc_config.coeff_sad.max        = pstCtrl->u8MaxVal;
    file_data->ioc_config.coeff_sad.block_mode = pstCtrl->eMode;
    file_data->ioc_config.coeff_sad.out_mode   = pstCtrl->eOutCtrl;

    s32Ret = MI_IVE_IMPL_StartHw(file_data);
    if (s32Ret != MI_SUCCESS)
    {
        IVE_MSG(IVE_MSG_ERR, "start hw failed, ret=%d\n", s32Ret);
    }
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
