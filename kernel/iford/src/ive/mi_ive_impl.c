#include <linux/string.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "MsTypes.h"
#include "hal_common/drv_ive_st.h"
#include "hal_common/iford/hal_ive_reg.h"
#include "hal_common/iford/hal_ive.h"
#include "hal_common/hal_ive_common.h"
#include "mi_common_datatype.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "hal_common/drv_ive_datatype.h"
#include "mi_sys_datatype.h"
#include "internal/kernel/mi_print.h"
#include "internal/kernel/mi_device.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_ive_datatype.h"
#include "mi_ive_impl.h"
#include "mi_ive_debug.h"
#include "hal_common/drv_ive_common.h"
#include "hal_common/drv_ive.h"
#include "hal_common/drv_ive_clk.h"
#include "hal_common/drv_ive_module.h"
#include "mi_ive_log.h"
void MI_IVE_MODPARAM_Init(void);
void *MI_IVE_MODPARAM_GetHandle(void);

static void _MI_IVE_IMPL_DriverProbe(void);
static void _MI_IVE_DestroyChnRes(MI_IVE_HANDLE hHandle);

MI_BOOL         IS_PRINT_MATCH_ive(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_ive(void);

#define IVE_CHN_NUM            256
#define IVE_WORK_QUEUE_DEPTH   16
#define IVE_SUSPEND_WAIT_TIMES 200
#define IVE_DONE_WAIT_TIMES    5000
#define IVE_POLL_TIMEOUT_MS    5000

ive_dev_data *dev_data;

ive_file_data *g_pstFileData[256];

static void _MI_IVE_IMPL_DriverProbe(void)
{
    u32 *puVar1;
    int iVar2;
    u32 uVar3;
    u32 u32InitClkRate;
    ss_phys_addr_t u64BankBase[3];

    memset(u64BankBase,0,0x18);
    puVar1 = MI_IVE_MODPARAM_GetHandle();
    dev_data = CamOsMemCalloc(1,0x1e8);
    if (dev_data == NULL)
    {
        CamOsPrintf("[%s, %s] can\'t alloc dev data buf\n","(3)","_MI_IVE_IMPL_DriverProbe");
    }
    else
    {
        iVar2 = drv_ive_module_get_resource(dev_data,u64BankBase);
        if (iVar2 == 0)
        {
            CamOsMutexInit(&dev_data->mutex);
            CamOsAtomicSet(&dev_data->stChnCnt,0);
            ive_drv_init(&dev_data->drv_handle,u64BankBase);
            u32InitClkRate = *puVar1;
            if (u32InitClkRate == 0)
                u32InitClkRate = 288000000;
            iVar2 = drv_ive_clock_init(dev_data,u32InitClkRate);
            if (iVar2 == 0)
            {
                uVar3 = CamOsIrqRequest(dev_data->irq,drv_ive_isr,"ive_isr",dev_data);
                if (uVar3 == 0)
                {
                    CamOsWorkQueueCreate(&dev_data->work_queue,"ive_queue",0x10);
                    return;
                }
                CamOsPrintf("[%s, %s] register ive isr failed(irq:%d)\n","(3)","_MI_IVE_IMPL_DriverProbe", dev_data->irq);
            }
        }
        drv_ive_clock_release(dev_data);
        CamOsMemRelease(dev_data);
    }
}

static void _MI_IVE_IMPL_DriverRemove(void)
{
    int v2;
    ive_file_data **ppiVar1;

    v2 = 0;
    ppiVar1 = g_pstFileData;
    do
    {
        if (*ppiVar1 != NULL)
        {
            CamOsPrintf("[%s, %s] chn %d is alive, force release\n","(3)","_MI_IVE_IMPL_DriverRemove",v2);
            CamOsMemRelease(*ppiVar1);
            *ppiVar1 = NULL;
        }
        v2 = v2 + 1;
        ppiVar1 = ppiVar1 + 1;
    } while (v2 != 0x100);
    drv_ive_clock_release(dev_data);
    CamOsIrqFree(dev_data->irq,dev_data);
    CamOsMutexDestroy(&dev_data->mutex);
    CamOsWorkQueueDestroy(dev_data->work_queue);
    ive_drv_release(&dev_data->drv_handle);
    CamOsMemRelease(dev_data);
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
        DBG_ERR(0xa8, "UnRegisterDev failed, err:%x\n", s32Ret);
    }
}

void MI_IVE_IMPL_Insmod(void)
{
    MI_IVE_MODPARAM_Init();
    _MI_IVE_IMPL_DriverProbe();
    MI_IVE_DEBUG_InitProcFs(dev_data);
}

void MI_IVE_IMPL_Rmmod(void)
{
    MI_IVE_DEBUG_DeinitProcFs();
    _MI_IVE_IMPL_DriverRemove();
}

MI_S32 MI_IVE_IMPL_Resume(void)
{
    CamOsMutexLock(&dev_data->mutex);
    if (CamOsAtomicRead(&dev_data->drv_handle.dev_state) != 3)
    {
        CamOsMutexUnlock(&dev_data->mutex);
        return -0x5fffdff7;
    }
    drv_ive_clock_enable(dev_data);
    CamOsAtomicSet(&dev_data->drv_handle.dev_state,0);
    CamOsWorkQueueAdd(dev_data->work_queue,drv_ive_isr_post_proc,dev_data,0);
    CamOsMutexUnlock(&dev_data->mutex);
    return 0;
}

MI_S32 MI_IVE_IMPL_Suspend(void)
{
    int iVar1;
    MI_S32 MVar2;
    short sVar3;

    CamOsMutexLock(&dev_data->mutex);
    iVar1 = CamOsAtomicRead(&dev_data->drv_handle.dev_state);
    if (iVar1 == 3)
    {
        CamOsMutexUnlock(&dev_data->mutex);
        MVar2 = MI_IVE_ERR_NOT_PERM;
    }
    else
    {
        iVar1 = CamOsAtomicRead(&dev_data->drv_handle.dev_state);
        if (iVar1 == 0)
        {
        LAB_6000139c:
            CamOsAtomicSet(&dev_data->drv_handle.dev_state,3);
            drv_ive_clock_disable(dev_data,1);
            CamOsMutexUnlock(&dev_data->mutex);
            MVar2 = 0;
        }
        else
        {
            sVar3 = 0;
            while ( 1 )
            {
                sVar3 = sVar3 + 1;
                if (sVar3 == 0xc9)
                    break;
                iVar1 = CamOsAtomicRead(&dev_data->drv_handle.dev_state);
                if (iVar1 == 0)
                {
                    if (sVar3 != 200)
                        goto LAB_6000139c;
                    break;
                }
                CamOsUsDelay(1000);
            }
            iVar1 = CamOsAtomicRead(&dev_data->drv_handle.dev_state);
            CamOsPrintf("[%s, %s] wait done timeout, state=%d\n","(3)","MI_IVE_IMPL_Suspend",iVar1);
            CamOsMutexUnlock(&dev_data->mutex);
            MVar2 = MI_IVE_ERR_SYS_TIMEOUT;
        }
    }
    return MVar2;
}

MI_S32 MI_IVE_IMPL_Create(MI_IVE_HANDLE hHandle, void **ppDebugMemUsrVa)
{
    ive_file_data *p0;
    u32 MVar2_4b;

    if (g_pstFileData[hHandle] != NULL)
    {
        CamOsPrintf("[%s, %s] chn %d file data exist %p\n", "(3)", __FUNCTION__, hHandle, g_pstFileData[hHandle]);
        return -0x5fffdffc;
    }
    p0 = CamOsMemCalloc(1,0x290);
    if (p0 == NULL)
    {
        CamOsPrintf("[%s, %s] can\'t alloc buf\n", "(3)", __FUNCTION__);
        MVar2_4b = -0x5fffdff4;
    }
    else
    {
        if (CamOsAtomicAddReturn(&dev_data->stChnCnt,1) == 1)
        {
            MI_IVE_IMPL_RegisterDev();
            if (drv_ive_clock_enable(dev_data))
            {
                CamOsAtomicSubReturn(&dev_data->stChnCnt,1);
                CamOsMemRelease(p0);
                return -0x5fffdfe1;
            }
        }
        MVar2_4b = MI_IVE_DEBUG_InitChnDbgInfo(hHandle,ppDebugMemUsrVa);
        if (MVar2_4b)
            CamOsPrintf("[%s, %s] %d can\'t init dbg info\n", "(3)", __FUNCTION__, hHandle);
        MVar2_4b = 0;
        p0->state = IVE_FILE_STATE_READY;
        p0->eTaskResult = E_IVE_TASK_INIT;
        p0->dev_data = dev_data;
        g_pstFileData[hHandle] = p0;
        p0->bUseMiPoll = 0;
        p0->ioc_config.pvFileData = p0;
        CamOsConditionInit(&p0->wait_queue);
    }
    return MVar2_4b;
}

static void _MI_IVE_DestroyChnRes(MI_IVE_HANDLE hHandle)
{
    int iVar1;
    ive_file_data *p0;

    p0 = g_pstFileData[hHandle];
    CamOsConditionDeinit(&p0->wait_queue);
    if ((p0->bUseMiPoll != 0) && (p0->pstPollFile != NULL))
        MI_COMMON_ReleasePollFd(&p0->pstPollFile);
    iVar1 = CamOsAtomicDecAndTest(&dev_data->stChnCnt);
    if (iVar1 != 0)
    {
        drv_ive_clock_disable(dev_data,0);
        MI_IVE_IMPL_UnregisterDev();
    }
    CamOsMemRelease(p0);
    g_pstFileData[hHandle] = NULL;
}

MI_S32 MI_IVE_IMPL_Destroy(MI_IVE_HANDLE hHandle)
{
    if (g_pstFileData[hHandle] == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n", "(3)", __FUNCTION__);
        return -0x5fffdffa;
    }
    if (g_pstFileData[hHandle]->state != IVE_FILE_STATE_READY)
    {
        CamOsPrintf("[%s, %s] chn %d file state is %d\n", "(3)", __FUNCTION__, hHandle, g_pstFileData[hHandle]->state);
        return -0x5fffdfee;
    }
    if (MI_IVE_DEBUG_DeinitChnDbgInfo(hHandle,0))
        CamOsPrintf("[%s, %s] %d can\'t deinit dbg info\n", "(3)", __FUNCTION__, hHandle);
    CamOsMutexLock(&dev_data->mutex);
    drv_ive_extract_request(&dev_data->drv_handle);
    CamOsMutexUnlock(&dev_data->mutex);
    _MI_IVE_DestroyChnRes(hHandle);
    return 0;
}

MI_S32 MI_IVE_IMPL_ForceDestroy(MI_IVE_HANDLE hHandle)
{
    MI_S32 MVar1;
    IVE_FILE_STATE IVar2;
    short sVar3;
    ive_file_data *file_data;
    MI_BOOL bVar4;

    file_data = g_pstFileData[hHandle];
    if (file_data != NULL)
    {
        MVar1 = MI_IVE_DEBUG_DeinitChnDbgInfo(hHandle,1);
        if (MVar1 != 0)
            CamOsPrintf("[%s, %s] %d can\'t deinit dbg info\n","(3)","MI_IVE_IMPL_ForceDestroy",hHandle);
        CamOsMutexLock(&dev_data->mutex);
        IVar2 = file_data->state;
        if ((IVar2 & ~IVE_FILE_STATE_DONE) == IVE_FILE_STATE_READY)
        {
            drv_ive_extract_request(&dev_data->drv_handle);
            bVar4 = 0;
        }
        else if (IVar2 == IVE_FILE_STATE_IN_QUEUE)
        {
            bVar4 = 0;
            drv_ive_extract_request_by_chn(&dev_data->drv_handle,file_data);
        }
        else
            bVar4 = IVar2 == IVE_FILE_STATE_PROCESSING;
        CamOsMutexUnlock(&dev_data->mutex);
        if (bVar4)
        {
            sVar3 = 0x1389;
            while ( 1 )
            {
                sVar3 = sVar3 + -1;
                IVar2 = file_data->state;
                if (sVar3 == 0)
                    break;
                if (IVar2 == IVE_FILE_STATE_DONE)
                    goto LAB_6000170e;
                CamOsUsSleep(1000);
            }
            if (IVar2 == IVE_FILE_STATE_DONE)
            {
            LAB_6000170e:
                CamOsMutexLock(&dev_data->mutex);
                drv_ive_extract_request(&dev_data->drv_handle);
                CamOsMutexUnlock(&dev_data->mutex);
            }
            else
            {
                CamOsPrintf("[%s, %s] wait done timeout, chn %d file state=%d\n","(3)", "MI_IVE_IMPL_ForceDestroy",hHandle,IVar2);
                MI_IVE_IMPL_Reset(hHandle);
            }
        }
        _MI_IVE_DestroyChnRes(hHandle);
    }
    return 0;
}

static MI_S32 MI_IVE_IMPL_StartHw(ive_file_data *file_data)
{
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n", "(3)", __FUNCTION__);
        return -0x5fffdffa;
    }
    if (file_data->state == IVE_FILE_STATE_READY)
        return ive_drv_process(&file_data->dev_data->drv_handle,file_data);
    CamOsPrintf("[%s, %s] req is busy, state=%d\n", "(3)", __FUNCTION__);
    return 0x1003;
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
    ive_file_data *p3;

    p3 = g_pstFileData[hHandle];
    if ((pPrivate == NULL) || (p3 == NULL))
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n", "(3)", __FUNCTION__);
        return -0x5fffdffa;
    }
    if (MI_COMMON_GetPoll(&p3->pstPollFile,MI_IVE_IMPL_PollFdState,MI_IVE_IMPL_ReleaseFd,p3, s32Fd))
    {
        CamOsPrintf("[%s, %s] GetPoll failed\n", "(3)", __FUNCTION__);
        return -1;
    }
    p3->bUseMiPoll = 1;
    *pPrivate = p3->pstPollFile;
    return 0;
}

MI_S32 MI_IVE_IMPL_Reset(MI_IVE_HANDLE hHandle)
{
    MI_S32 MVar1;
    void *pvVar2;
    ive_file_data *pFileData;

    pFileData = g_pstFileData[hHandle];
    if (pFileData == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Reset");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        if (pFileData->state == IVE_FILE_STATE_IN_QUEUE)
        {
            CamOsPrintf("[%s, %s] req timeout without shedule\n","(3)","MI_IVE_IMPL_Reset");
        }
        else
        {
            CamOsPrintf("[%s, %s] Polling fail, task info: type=%d, w/h=%d/%d\n","(3)","MI_IVE_IMPL_Reset" ,pFileData->ioc_config.op_type,(u32)pFileData->ioc_config.input.width, (u32)pFileData->ioc_config.input.height);
            MI_IVE_DEBUG_UpdateTimeoutInfo(pFileData);
        }
        pvVar2 = MI_IVE_DEBUG_GetModDbgParam();
        if (pvVar2 != NULL)
            *(int *)((int)pvVar2 + 0x24) = *(int *)((int)pvVar2 + 0x24) + 1;
        drv_ive_reset_status(pFileData);
        MVar1 = 0;
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Poll(MI_IVE_HANDLE hHandle)
{
    MI_S32 MVar1;
    void *p0;
    int iVar2;
    u32 p1;
    ive_file_data *piVar3;
    u64 uVar4;
    u64 uVar5;

    piVar3 = g_pstFileData[hHandle];
    if (piVar3 == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Poll");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        MVar1 = 0;
        if (piVar3->state != IVE_FILE_STATE_READY)
        {
            uVar4 = CamOsGetTimeInMs();
            p1 = 5000;
            p0 = _CamOsConditionTokenAlloc(&piVar3->wait_queue);
            do
            {
                if (piVar3->state == IVE_FILE_STATE_DONE)
                    goto LAB_600017ba;
                iVar2 = _CamOsConditionTokenTimedWait(p0,p1);
                if (iVar2 != 0)
                    break;
                uVar5 = CamOsGetTimeInMs();
                p1 = ((int)uVar4 + 5000) - (int)uVar5;
            } while (p1 < 0x1389);
            p1 = (u32)(piVar3->state == IVE_FILE_STATE_DONE);
        LAB_600017ba:
            _CamOsConditionTokenFree(&piVar3->wait_queue,p0);
            if (p1 == 0)
            {
                iVar2 = -4;
            }
            else
                iVar2 = 0;
            if (piVar3->state == IVE_FILE_STATE_DONE)
            {
                MVar1 = 0;
                piVar3->state = IVE_FILE_STATE_READY;
            }
            else
            {
                MI_IVE_IMPL_Reset(hHandle);
                if (iVar2 != 0)
                    CamOsPrintf("[%s, %s] wait cond timeout, err:%d\n","(3)","MI_IVE_IMPL_Poll",iVar2);
                MVar1 = -1;
            }
        }
    }
    return MVar1;
}

static MI_S32 _MI_IVE_IMPL_TransformFmt(MI_IVE_ImageType_e eImageType, IVE_IOC_IMAGE_FORMAT *peIocImageType)
{
    static const struct
    {
        MI_IVE_ImageType_e eIveImgFmt;
        IVE_IOC_IMAGE_FORMAT eIocImgFmt;
    } stFmtMapTable[14] = {
        {0},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_S8C1},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_YUV420SP, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_420SP},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_YUV420SP_NV21, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_420SP},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_YUV422SP, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_422SP},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_S16C1, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_B16C1},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_U16C1, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_B16C1},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_B8C3_PACK},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_B8C3_PLAN},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_S32C1, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_B32C1},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_U32C1, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_B32C1},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_S64C1, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_B64C1},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_U64C1, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_B64C1},
        {.eIveImgFmt = E_MI_IVE_IMAGE_TYPE_YUV422_YUYV, .eIocImgFmt = IVE_IOC_IMAGE_FORMAT_422YUYV},
    };

    int iVar1;

    iVar1 = 0;
    do
    {
        if (stFmtMapTable[iVar1].eIveImgFmt == eImageType)
        {
            *peIocImageType = stFmtMapTable[iVar1].eIocImgFmt;
            return 0;
        }
        iVar1 = iVar1 + 1;
    } while (iVar1 != 0xe);
    CamOsPrintf("[%s, %s] err input type=%d\n","(3)","_MI_IVE_IMPL_TransformFmt",eImageType);
    return MI_IVE_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_IVE_IMPL_ConfigMultiPlanes(ive_ioc_image *pstIocImage, MI_IVE_Image_t *pstImage)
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

static MI_S32 _MI_IVE_IMPL_ConfigSinglePlane(ive_ioc_image *pstIocImage, MI_IVE_Image_t *pstImage0, MI_IVE_Image_t *pstImage1, MI_IVE_Image_t *pstImage2)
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

static MI_S32 _MI_IVE_IMPL_CongigBuffer(ive_ioc_image *pstIocImage, MI_IVE_MemInfo_t *pstBuf0, MI_IVE_MemInfo_t *pstBuf1)
{
    u32 uVar1;

    if (pstBuf1 == NULL)
    {
        if (pstBuf0 == NULL)
        {
            CamOsPrintf("[%s, %s] NULL buf ptr when config buf.\n","(3)","_MI_IVE_IMPL_CongigBuffer");
            return MI_IVE_ERR_ILLEGAL_PARAM;
        }
    }
    else
    {
        uVar1 = *(u32 *)((int)&pstBuf1->phyPhyAddr + 4);
        *(int *)(pstIocImage->address + 1) = (int)pstBuf1->phyPhyAddr;
        *(u32 *)((int)pstIocImage->address + 0xc) = uVar1;
        pstIocImage->stride[1] = (u16)pstBuf1->u32Size;
        if (pstBuf0 == NULL)
            goto LAB_600012ba;
    }
    uVar1 = *(u32 *)((int)&pstBuf0->phyPhyAddr + 4);
    *(int *)pstIocImage->address = (int)pstBuf0->phyPhyAddr;
    *(u32 *)((int)pstIocImage->address + 4) = uVar1;
    pstIocImage->stride[0] = (u16)pstBuf0->u32Size;
LAB_600012ba:
    pstIocImage->format = IVE_IOC_IMAGE_FORMAT_B8C1;
    pstIocImage->width = 1;
    pstIocImage->height = 1;
    return 0;
}

MI_S32 MI_IVE_IMPL_Filter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Filter");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_FILTER;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.input,pstSrc);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.output,pstDst), MVar1 == 0))
        {
            CamOsMemcpy(&file_data->ioc_config.coeff_filter,pstCtrl,0x19);
            file_data->ioc_config.coeff_filter.shift = pstCtrl->u8Norm;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

static MI_S32 _MI_IVE_IMPL_ConfigCscCoeff(MI_IVE_CscMode_e eCscMode, MI_IVE_ImageType_e eSrcType, MI_IVE_ImageType_e eDstType, ive_ioc_coeff_csc *coeff)
{
    static const ive_ioc_coeff_csc g_u16Rgb2YuvCoeff = { .coeff = {29, 150, 77, 4075, 3989, 128, 128, 4011, 4053}, .offset = {0, 128, 128}, .clamp = {{.clamp_high = 255}, {.clamp_high = 255}, {.clamp_high = 255}}, };
    static const ive_ioc_coeff_csc g_u16Yuv2RgbCoeff = { .coeff = {256, 0, 453, 256, 3913, 4008, 256, 359}, .offset = {3869, 135, 3917}, .clamp = {{.clamp_high = 255}, {.clamp_high = 255}, {.clamp_high = 255}}, };
    MI_BOOL bVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    MI_BOOL bVar5;
    MI_BOOL bVar6;
    u16 uVar7;
    switch (eCscMode)
    {
        case E_MI_IVE_CSC_MODE_PIC_BT601_YUV2RGB:
            bVar6 = 0;
            break;
        case E_MI_IVE_CSC_MODE_PIC_BT601_YUV2BGR:
            bVar6 = 0;
            goto LAB_60001144;
        case E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV:
            bVar6 = 0;
            goto LAB_6000115a;
        case E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV:
            bVar6 = 0;
            goto LAB_600011c6;
        case E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2RGB:
            bVar6 = 1;
            break;
        case E_MI_IVE_CSC_MODE_PIC_BT601_NV21_YUV2BGR:
            bVar6 = 1;
        LAB_60001144:
            bVar5 = 1;
            bVar1 = eSrcType - E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE < 2;
            goto LAB_600010ea;
        case E_MI_IVE_CSC_MODE_PIC_BT601_RGB2YUV_NV21:
            bVar6 = 1;
        LAB_6000115a:
            bVar5 = 0;
            if (eDstType - E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE < 2)
            {
                bVar1 = 1;
            }
            else
                bVar1 = 0;
        LAB_60001168:
            CamOsMemcpy(coeff,&g_u16Rgb2YuvCoeff,0x1e);
            if (bVar5)
            {
                uVar7 = coeff->coeff[2];
                coeff->coeff[2] = coeff->coeff[0];
                coeff->coeff[0] = uVar7;
                uVar7 = coeff->coeff[5];
                coeff->coeff[5] = coeff->coeff[3];
                coeff->coeff[3] = uVar7;
                uVar7 = coeff->coeff[8];
                coeff->coeff[8] = coeff->coeff[6];
                coeff->coeff[6] = uVar7;
            }
            if (bVar1)
            {
                uVar7 = coeff->coeff[6];
                uVar2 = coeff->coeff[7];
                coeff->coeff[6] = coeff->coeff[0];
                coeff->coeff[7] = coeff->coeff[1];
                uVar3 = coeff->coeff[8];
                coeff->coeff[8] = coeff->coeff[2];
                uVar4 = coeff->coeff[3];
                coeff->coeff[3] = uVar7;
                uVar7 = coeff->coeff[4];
                coeff->coeff[4] = uVar2;
                uVar2 = coeff->coeff[5];
                coeff->coeff[5] = uVar3;
                uVar3 = coeff->offset[0];
                coeff->coeff[2] = uVar2;
                uVar2 = coeff->offset[2];
                coeff->coeff[0] = uVar4;
                coeff->coeff[1] = uVar7;
                coeff->offset[0] = uVar2;
                coeff->offset[2] = uVar3;
                return 0;
            }
            if (!bVar6)
                return 0;
            uVar7 = coeff->coeff[3];
            coeff->coeff[3] = coeff->coeff[6];
            coeff->coeff[6] = uVar7;
            uVar7 = coeff->coeff[4];
            coeff->coeff[4] = coeff->coeff[7];
            coeff->coeff[7] = uVar7;
            uVar7 = coeff->coeff[5];
            coeff->coeff[5] = coeff->coeff[8];
            goto LAB_6000120a;
        case E_MI_IVE_CSC_MODE_PIC_BT601_BGR2YUV_NV21:
            bVar6 = 1;
        LAB_600011c6:
            bVar5 = 1;
            bVar1 = eDstType - E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE < 2;
            goto LAB_60001168;
        default:
            CamOsPrintf("[%s, %s] mode=%d, src/dst type=%d/%d\n","(3)","_MI_IVE_IMPL_ConfigCscCoeff", eCscMode,eSrcType,eDstType);
            return MI_IVE_ERR_ILLEGAL_PARAM;
    }
    bVar5 = 0;
    if (eSrcType - E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE < 2)
    {
        bVar1 = 1;
    }
    else
        bVar1 = 0;
LAB_600010ea:
    CamOsMemcpy(coeff,&g_u16Yuv2RgbCoeff,0x1e);
    if (bVar5)
    {
        uVar7 = coeff->coeff[6];
        coeff->coeff[6] = coeff->coeff[0];
        coeff->coeff[0] = uVar7;
        uVar7 = coeff->coeff[7];
        coeff->coeff[7] = coeff->coeff[1];
        coeff->coeff[1] = uVar7;
        uVar7 = coeff->coeff[8];
        coeff->coeff[8] = coeff->coeff[2];
        coeff->coeff[2] = uVar7;
        uVar7 = coeff->offset[2];
        coeff->offset[2] = coeff->offset[0];
        coeff->offset[0] = uVar7;
    }
    if (bVar1)
    {
        uVar2 = coeff->coeff[0];
        uVar3 = coeff->coeff[7];
        coeff->coeff[0] = coeff->coeff[1];
        uVar4 = coeff->coeff[3];
        coeff->coeff[3] = coeff->coeff[4];
        uVar7 = coeff->coeff[6];
        coeff->coeff[6] = uVar3;
        uVar3 = coeff->coeff[2];
        coeff->coeff[2] = uVar2;
        uVar2 = coeff->coeff[5];
        coeff->coeff[1] = uVar3;
        coeff->coeff[5] = uVar4;
        coeff->coeff[4] = uVar2;
    }
    else
    {
        if (!bVar6)
            return 0;
        uVar7 = coeff->coeff[2];
        coeff->coeff[2] = coeff->coeff[1];
        coeff->coeff[1] = uVar7;
        uVar7 = coeff->coeff[5];
        coeff->coeff[5] = coeff->coeff[4];
        coeff->coeff[4] = uVar7;
        uVar7 = coeff->coeff[7];
    }
    coeff->coeff[7] = coeff->coeff[8];
LAB_6000120a:
    coeff->coeff[8] = uVar7;
    return 0;
}

MI_S32 MI_IVE_IMPL_CSC(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_CscCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_CSC");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_CSC;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.input,pstSrc);
        if (((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.output,pstDst), MVar1 == 0) ) && (MVar1 = _MI_IVE_IMPL_ConfigCscCoeff (pstCtrl->eMode,pstSrc->eType,pstDst->eType, &file_data->ioc_config.coeff_csc), MVar1 == 0))
        {
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_FilterAndCSC(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterAndCscCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_FilterAndCSC");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_FILTER_AND_CSC;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.input,pstSrc);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.output,pstDst), MVar1 == 0))
        {
            CamOsMemcpy(&file_data->ioc_config.coeff_filter,pstCtrl->as8Mask,0x19);
            file_data->ioc_config.coeff_filter.shift = pstCtrl->u8Norm;
            MVar1 = _MI_IVE_IMPL_ConfigCscCoeff(pstCtrl->eMode,pstSrc->eType,pstDst->eType, &file_data->ioc_config.coeff_filter_csc.csc);
            if (MVar1 == 0)
            {
                MVar1 = MI_IVE_IMPL_StartHw(file_data);
                return MVar1;
            }
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Sobel(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH, MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_IVE_DstImage_t *pstImage0;
    MI_IVE_Image_t *pstImage1;
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Sobel");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_SOBEL;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if (MVar1 == 0)
        {
            pstImage1 = NULL;
            pstImage0 = pstDstV;
            if ((pstCtrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_VER) && (pstImage0 = pstDstH, pstCtrl->eOutCtrl != E_MI_IVE_SOBEL_OUT_CTRL_HOR))
                pstImage1 = pstDstV;
            MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output,pstImage0,pstImage1,NULL);
            if (MVar1 == 0)
            {
                CamOsMemcpy((void *)((int)&file_data->ioc_config.coeff_filter + 4),pstCtrl->as8Mask,0x19);
                file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eOutCtrl;
                MVar1 = MI_IVE_IMPL_StartHw(file_data);
                return MVar1;
            }
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_MagAndAng(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag, MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_MagAndAng");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_MAG_AND_ANG;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if (MVar1 == 0)
        {
            if (pstCtrl->eOutCtrl != E_MI_IVE_MAG_AND_ANG_OUT_CTRL_MAG_AND_ANG)
                pstDstAng = NULL;
            MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output,pstDstMag,pstDstAng,NULL);
            if (MVar1 == 0)
            {
                CamOsMemcpy((void *)((int)&file_data->ioc_config.coeff_filter + 4),pstCtrl->as8Mask,0x19);
                file_data->ioc_config.coeff_filter_csc.csc.coeff[2] = pstCtrl->u16Thr;
                file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eOutCtrl;
                MVar1 = MI_IVE_IMPL_StartHw(file_data);
                return MVar1;
            }
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Dilate(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DilateCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Dilate");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_DILATE;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            CamOsMemcpy(&file_data->ioc_config.coeff_filter,pstCtrl,0x19);
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Erode(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ErodeCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Erode");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_ERODE;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            CamOsMemcpy(&file_data->ioc_config.coeff_filter,pstCtrl,0x19);
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Thresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Thresh");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_THRESH;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            *(u16 *)((int)&file_data->ioc_config.coeff_filter + 4) = (u16)pstCtrl->u8LowThr;
            *(u16 *)((int)&file_data->ioc_config.coeff_filter + 6) = (u16)pstCtrl->u8HighThr;
            file_data->ioc_config.coeff_filter.mask[8] = pstCtrl->u8MinVal;
            file_data->ioc_config.coeff_filter.mask[9] = pstCtrl->u8MidVal;
            file_data->ioc_config.coeff_filter.mask[10] = pstCtrl->u8MaxVal;
            file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eMode;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_And(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_And");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_AND;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Sub(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Sub");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_SUB;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eMode;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Or(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Or");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_OR;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Integ(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_IntegCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Integ");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_INTEGRAL;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eOutCtrl;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Hist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Hist");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_HISTOGRAM;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_CongigBuffer (&file_data->ioc_config.output,pstDst,NULL), MVar1 == 0))
        {
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_ThreshS16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshS16Ctrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_ThreshS16");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_THRESH_S16;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            file_data->ioc_config.coeff_csc.coeff[2] = pstCtrl->s16LowThr;
            file_data->ioc_config.coeff_csc.coeff[3] = pstCtrl->s16HighThr;
            *(MI_IVE_Length8bit_u *)(file_data->ioc_config.coeff_filter.mask + 8) = pstCtrl->un8MinVal;
            *(MI_IVE_Length8bit_u *)(file_data->ioc_config.coeff_filter.mask + 9) = pstCtrl->un8MidVal;
            *(MI_IVE_Length8bit_u *)(file_data->ioc_config.coeff_filter.mask + 10) = pstCtrl->un8MaxVal;
            file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eMode;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_ThreshU16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshU16Ctrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_ThreshU16");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_THRESH_U16;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            file_data->ioc_config.coeff_csc.coeff[2] = pstCtrl->u16LowThr;
            file_data->ioc_config.coeff_csc.coeff[3] = pstCtrl->u16HighThr;
            file_data->ioc_config.coeff_filter.mask[8] = pstCtrl->u8MinVal;
            file_data->ioc_config.coeff_filter.mask[9] = pstCtrl->u8MidVal;
            file_data->ioc_config.coeff_filter.mask[10] = pstCtrl->u8MaxVal;
            file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eMode;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_16To8Bit(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_16bitTo8BitCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_16To8Bit");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_16BIT_TO_8BIT;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            file_data->ioc_config.coeff_csc.coeff[2] = pstCtrl->u16Denominator;
            file_data->ioc_config.coeff_filter.mask[6] = pstCtrl->u8Numerator;
            file_data->ioc_config.coeff_filter.mask[7] = pstCtrl->s8Bias;
            file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eMode;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_OrdStatFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_OrdStatFilter_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_OrdStatFilter");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_ORD_STA_FILTER;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.input,pstSrc);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.output,pstDst), MVar1 == 0))
        {
            file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eMode;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Map(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcMemInfo_t *pstMap, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    IVE_IOC_MODE_SAD_OUT IVar2;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Map");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_MAP;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,NULL,pstSrc, NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            IVar2 = *(IVE_IOC_MODE_SAD_OUT *)((int)&pstMap->phyPhyAddr + 4);
            file_data->ioc_config.coeff_ord_stat_filter.mode = (IVE_IOC_MODE_ORD_STAT_FILTER)pstMap->phyPhyAddr;
            file_data->ioc_config.coeff_sad.out_mode = IVar2;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Add(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Add");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_ADD;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eMode;
            file_data->ioc_config.coeff_csc.coeff[2] = pstCtrl->u0q16X;
            file_data->ioc_config.coeff_csc.coeff[3] = pstCtrl->u0q16Y;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Xor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Xor");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_XOR;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Ncc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstMemInfo_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    IVE_IOC_MODE_SAD_OUT IVar2;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Ncc");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_NCC;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstSrc1,NULL, NULL), MVar1 == 0))
        {
            IVar2 = *(IVE_IOC_MODE_SAD_OUT *)((int)&pstDst->phyPhyAddr + 4);
            file_data->ioc_config.coeff_ord_stat_filter.mode = (IVE_IOC_MODE_ORD_STAT_FILTER)pstDst->phyPhyAddr;
            file_data->ioc_config.coeff_sad.out_mode = IVar2;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Ccl(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_CclCtrl_t *pstCtrl, MI_PHY u64PhyMidMem, MI_U8 u8TaskPriority)
{
    return 0;
}

MI_S32 MI_IVE_IMPL_Gmm(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg, MI_IVE_DstImage_t *pstBg, MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstCtrl, MI_U8 bRestartLearning, MI_U8 u8TaskPriority)
{
    return 0;
}

MI_S32 MI_IVE_IMPL_Lbp(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    u16 uVar2;
    MI_IVE_LbpCmpMode_e MVar3;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Lbp");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_LBP;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        if (pstCtrl->chMode != E_MI_IVE_LBP_CHAL_MODE_U8C2)
            pstSrc2 = NULL;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eMode;
            file_data->ioc_config.coeff_sad.out_mode = pstCtrl->chMode;
            MVar3 = pstCtrl->eMode;
            if (MVar3 == E_MI_IVE_LBP_CMP_MODE_ABS)
            {
                uVar2 = (u16)pstCtrl->un8BitThr.u8Val;
            }
            else if (MVar3 == E_MI_IVE_LBP_CMP_MODE_ABS_MUL)
            {
                uVar2 = (u16)pstCtrl->un8BitThr.u8Val;
                if (6 < pstCtrl->un8BitThr.u8Val)
                    uVar2 = 7;
                pstCtrl->un8BitThr.s8Val = (MI_S8)uVar2;
                uVar2 = uVar2 + 1;
            }
            else
            {
                if (MVar3 != E_MI_IVE_LBP_CMP_MODE_NORMAL)
                    return MI_IVE_ERR_ILLEGAL_PARAM;
                uVar2 = (u16)pstCtrl->un8BitThr.s8Val;
            }
            *(u16 *)((int)&file_data->ioc_config.coeff_filter + 8) = uVar2;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Sad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_IVE_DstImage_t *pstImage0;
    MI_IVE_Image_t *pstImage1;
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Sad");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_SAD;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,NULL);
        if (MVar1 == 0)
        {
            pstImage1 = NULL;
            pstImage0 = pstThr;
            if ((pstCtrl->eOutCtrl != E_MI_IVE_SAD_OUT_CTRL_THRESH) && (pstImage0 = pstSad, 1 < pstCtrl->eOutCtrl - E_MI_IVE_SAD_OUT_CTRL_16BIT_SAD))
                pstImage1 = pstThr;
            MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.output,pstImage0,pstImage1,NULL);
            if (MVar1 == 0)
            {
                file_data->ioc_config.coeff_csc.coeff[4] = pstCtrl->u16Thr;
                file_data->ioc_config.coeff_filter.mask[10] = pstCtrl->u8MinVal;
                file_data->ioc_config.coeff_filter.mask[0xb] = pstCtrl->u8MaxVal;
                file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->eMode;
                file_data->ioc_config.coeff_sad.out_mode = pstCtrl->eOutCtrl;
                MVar1 = MI_IVE_IMPL_StartHw(file_data);
                return MVar1;
            }
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Resize(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_ResizeCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    return 0;
}

MI_S32 MI_IVE_IMPL_Bernsen(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_BernsenCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    IVE_IOC_MODE_SOBEL IVar2;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Bernsen");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_BERNSEN;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.input,pstSrc);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.output,pstDst), MVar1 == 0))
        {
            *(u16 *)((int)&file_data->ioc_config.coeff_filter + 4) = (u16)pstCtrl->u8Thr;
            if (pstCtrl->enMode == E_MI_IVE_BERNSEN_MODE_NORMAL)
            {
                IVar2 = IVE_IOC_MODE_SOBEL_BOTH;
                if (pstCtrl->u8WinSize != 3)
                    IVar2 = IVE_IOC_MODE_SOBEL_HORIZONTAL;
            }
            else if (pstCtrl->u8WinSize == 3)
            {
                IVar2 = IVE_IOC_MODE_SOBEL_VERTICAL;
            }
            else
                IVar2 = IVE_IOC_MODE_SOBEL_VERTICAL|IVE_IOC_MODE_SOBEL_HORIZONTAL;
            file_data->ioc_config.coeff_sobel.mode = IVar2;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_AdpThresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg, MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    u32 uVar2;
    u32 uVar3;
    ive_file_data *file_data;
    MI_IVE_SrcImage_t stInteg2;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_AdpThresh");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        memset(&stInteg2,0,0x38);
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_ADP_THRESH;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        stInteg2.azu16Stride[0] = pstInteg->azu16Stride[0];
        uVar3 = (u32)pstInteg->aphyPhyAddr[0];
        uVar2 = (u32)pstCtrl->u8HalfMasky * (u32)stInteg2.azu16Stride[0] * 4;
        *(u32 *)&stInteg2.aphyPhyAddr[0] = uVar3 + uVar2;
        *(u32 *)((char *)&stInteg2.aphyPhyAddr[0] + 4) = *(int *)((int)pstInteg->aphyPhyAddr + 4) + (u32)((u32)(uVar3) + (u32)(uVar2) < (u32)(uVar3));
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstInteg,&stInteg2,pstSrc) ;
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            file_data->ioc_config.coeff_filter.mask[0] = pstCtrl->u8RateThr;
            file_data->ioc_config.coeff_filter.mask[1] = pstCtrl->u8HalfMaskx;
            file_data->ioc_config.coeff_filter.mask[2] = pstCtrl->u8HalfMasky;
            file_data->ioc_config.coeff_filter.mask[3] = pstCtrl->s8Offset;
            file_data->ioc_config.coeff_filter.mask[4] = pstCtrl->u8ValueThr;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_Bat(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH, MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Bat");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_BAT;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc,NULL, NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_CongigBuffer(&file_data->ioc_config.output,pstDstH,pstDstV), MVar1 == 0))
        {
            file_data->ioc_config.coeff_csc.coeff[0] = pstCtrl->u16HorTimes;
            file_data->ioc_config.coeff_csc.coeff[1] = pstCtrl->u16VerTimes;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_MatrixTransform(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2, MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstCtrl, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_MatrixTransform");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_MATRIX_TRANSFORM;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,pstSrc3);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst1,pstDst2,pstDst3), MVar1 == 0))
        {
            file_data->ioc_config.coeff_ord_stat_filter.mode = pstCtrl->enMode;
            file_data->ioc_config.coeff_sad.out_mode = pstCtrl->enCtrlMode;
            CamOsMemcpy((void *)((int)&file_data->ioc_config.coeff_filter + 8),pstCtrl->s32MatrixArray,0x24);
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_ImageDot(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_ImageDot");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_IMAGE_DOT;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,NULL);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            file_data->ioc_config.coeff_sobel.mode = IVE_IOC_MODE_SOBEL_BOTH;
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

MI_S32 MI_IVE_IMPL_AlphaBlending(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst, MI_U8 u8TaskPriority)
{
    MI_S32 MVar1;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_AlphaBlending");
        MVar1 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_ALPHA_BLENDING;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        MVar1 = _MI_IVE_IMPL_ConfigSinglePlane(&file_data->ioc_config.input,pstSrc1,pstSrc2,pstAlpha);
        if ((MVar1 == 0) && (MVar1 = _MI_IVE_IMPL_ConfigSinglePlane (&file_data->ioc_config.output,pstDst,NULL, NULL), MVar1 == 0))
        {
            MVar1 = MI_IVE_IMPL_StartHw(file_data);
            return MVar1;
        }
    }
    return MVar1;
}

static void _MI_IVE_IMPL_SetBgblurConfig(ive_ioc_coeff_bgblur *pstCoeff, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_BgBlurCtrl_t *pstCtrl, MI_PHY u64PhyMidMem)
{
    static const u32 s_au32Init[] = {0x1400280, 0xa000d6, 0x6a0080, 0x50005a, 0x400046, 0x36003a, 0x2c0032, 0x100028, 0x280010, 0x580040, 0x880070, 0xb800a0, 0xe800d0, 0x1180100, 0x1400130};

    u8 bVar1;
    u16 uVar2;
    MI_U16 *pMVar3;
    u32 *puVar4;
    int iVar5;
    u32 uVar6;
    u32 *puVar7;
    u16 uVar8;
    u32 *puVar9;
    u32 uVar10;
    u16 uStack_4a;
    MI_U16 u16ArrMidImgWidth[15];
    u8 u8MosaicStep[5];

    pstCoeff->eBgBlurMode = pstCtrl->eBgBlurMode;
    pstCoeff->u8MaskThr = pstCtrl->u8MaskThr;
    pstCoeff->u8SaturationLv = pstCtrl->u8SaturationLv;
    pstCoeff->u8MosaicSize = pstCtrl->u8MosaicSize;
    bVar1 = pstCtrl->u8ScalingStage;
    if (bVar1 == 1)
    {
        pstCoeff->u16DownWidth = pstSrcRepBg->u16Width;
        pstCoeff->u16DownHeight = pstSrcRepBg->u16Height;
    }
    else
    {
        pMVar3 = u16ArrMidImgWidth;
        puVar4 = (void *)s_au32Init;
        do
        {
            puVar9 = puVar4;
            puVar7 = (u32 *)pMVar3;
            uVar6 = puVar9[1];
            *puVar7 = *puVar9;
            puVar7[1] = uVar6;
            pMVar3 = (MI_U16 *)(puVar7 + 2);
            puVar4 = puVar9 + 2;
        } while (puVar9 + 2 != (u32 *)(void *)((u8 *)s_au32Init + 24));
        uVar2 = *(u16 *)(puVar9 + 3);
        puVar7[2] = 0x2c0032;
        *(u16 *)(puVar7 + 3) = uVar2;
        uVar8 = (&uStack_4a)[bVar1];
        pstCoeff->u16DownWidth = uVar8;
        iVar5 = ((int)((u32)uVar8 * (u32)pstSrcRepBg->u16Height) / (int)((u32)pstSrcRepBg->u16Width));
        pstCoeff->u16DownHeight = ((short)iVar5 - (short)(iVar5 >> 0x1f)) & 0xfffe;
    }
    pstCoeff->stSmallImg.format = IVE_IOC_IMAGE_FORMAT_B8C1;
    if ((pstCtrl->eBgBlurMode == E_MI_IVE_BGBLUR_MODE_BLUR) || (pstCtrl->eBgBlurMode == E_MI_IVE_BGBLUR_MODE_BLUR_AND_MOSAIC))
    {
        pMVar3 = u16ArrMidImgWidth;
        puVar4 = (void *)((u8 *)s_au32Init + 30);
        do
        {
            puVar9 = puVar4;
            puVar7 = (u32 *)pMVar3;
            uVar6 = puVar9[1];
            *puVar7 = *puVar9;
            puVar7[1] = uVar6;
            pMVar3 = (MI_U16 *)(puVar7 + 2);
            puVar4 = puVar9 + 2;
        } while (puVar9 + 2 != (u32 *)(void *)((u8 *)s_au32Init + 54));
        uVar2 = *(u16 *)(puVar9 + 3);
        puVar7[2] = 0x1300118;
        *(u16 *)(puVar7 + 3) = uVar2;
        pstCoeff->u16FgFillSize = (&uStack_4a)[pstCtrl->u8ScalingStage];
    }
    if (pstCtrl->eBgBlurMode - E_MI_IVE_BGBLUR_MODE_MOSAIC < 2)
    {
        memcpy(u8MosaicStep,"\x10\x1c(4@",5); if (pstCoeff->u16FgFillSize < (u16)u8MosaicStep[(int)(pstCtrl->u8MosaicSize - 2) >> 1]) { *(u16 *)((int)&pstCoeff->stMarkFillImg + 6) = (u16)u8MosaicStep[(int)(pstCtrl->u8MosaicSize - 2) >> 1]; } } *(MI_PHY *)((int)&pstCoeff->stMarkFillImg + 0x38) = u64PhyMidMem; uVar10 = ((int)(pstSrcRepBg->u16Width + 0xf) >> 4) * (u32)pstSrcRepBg->u16Height * 0x10; *(u32 *)(pstCoeff->stSmallImg.address + 2) = (u32)u64PhyMidMem + uVar10; *(u32 *)((int)pstCoeff->stSmallImg.address + 0x14) = *(u32 *)((char *)&u64PhyMidMem + 4) + ((int)uVar10 >> 0x1f) + (u32)((u32)((u32)u64PhyMidMem) + (u32)(uVar10) < (u32)((u32)u64PhyMidMem)); uVar8 = (pstSrcRepBg->u16Width + 0xf) & 0xfff0; *(u16 *)((int)&pstCoeff->stMarkFillImg + 0x52) = uVar8; *(u16 *)((int)&pstCoeff->stMarkFillImg + 0x50) = uVar8; *(u32 *)pstCoeff->stSmallImg.address = 5; *(MI_U16 *)((int)&pstCoeff->stMarkFillImg + 0x34) = pstSrcRepBg->u16Width; *(MI_U16 *)((int)&pstCoeff->stMarkFillImg + 0x36) = pstSrcRepBg->u16Height; return;
}

MI_S32 MI_IVE_IMPL_Bgblur(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcUvMask, MI_IVE_SrcImage_t *pstSrcOri, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_DstImage_t *pstDst, MI_IVE_BgBlurCtrl_t *pstCtrl, MI_PHY u64PhyMidMem, MI_U8 u8TaskPriority)
{
    u16 uVar1;
    MI_S32 MVar2;
    ive_file_data *file_data;

    file_data = g_pstFileData[hHandle];
    if (file_data == NULL)
    {
        CamOsPrintf("[%s, %s] get NULL ptr\n","(3)","MI_IVE_IMPL_Bgblur");
        MVar2 = MI_IVE_ERR_NULL_PTR;
    }
    else
    {
        file_data->ioc_config.op_type = IVE_IOC_OP_TYPE_BGBLUR;
        file_data->ioc_config.eTaskPriority = (u32)u8TaskPriority;
        _MI_IVE_IMPL_SetBgblurConfig(&file_data->ioc_config.coeff_bgblur,pstSrcRepBg,pstCtrl,u64PhyMidMem);
        MVar2 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.coeff_bgblur.stSrcYMask,pstSrcYMask);
        if ((((MVar2 == 0) && (MVar2 = _MI_IVE_IMPL_ConfigMultiPlanes (file_data->ioc_config.coeff_gmm.stSrc,pstSrcUvMask), MVar2 == 0)) && (MVar2 = _MI_IVE_IMPL_ConfigMultiPlanes (file_data->ioc_config.coeff_gmm.stSrc + 1,pstSrcRepBg), MVar2 == 0)) && ((MVar2 = _MI_IVE_IMPL_ConfigMultiPlanes (file_data->ioc_config.coeff_gmm.stSrc + 2,pstSrcOri), MVar2 == 0 && (MVar2 = _MI_IVE_IMPL_ConfigMultiPlanes(&file_data->ioc_config.output,pstDst), MVar2 == 0) )))
        {
            uVar1 = pstDst->u16Width;
            file_data->ioc_config.output.width = uVar1;
            file_data->ioc_config.input.width = uVar1;
            uVar1 = pstDst->u16Height;
            file_data->ioc_config.output.height = uVar1;
            file_data->ioc_config.input.height = uVar1;
            MVar2 = MI_IVE_IMPL_StartHw(file_data);
            return MVar2;
        }
    }
    return MVar2;
}
