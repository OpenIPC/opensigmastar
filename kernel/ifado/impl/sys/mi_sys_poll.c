#include <linux/module.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/internal/kernel/mi_device.h"

static dev_t devno;
static CamOsSpinlock_t g_PollSpinlock;
static struct CamClass *cdev_class;
struct CamOsListHead_t g_PollFileList = CAM_OS_LIST_HEAD_INIT(g_PollFileList);
static CAM_OS_LIST_HEAD(g_PollOpenList);

static long int MI_COMMON_Ioctl(unsigned int cmd, long unsigned int ptr, void *handle)
{
    return 0;
}

MI_S32 MI_COMMON_WakeUpClient(MI_COMMON_PollFile_t **ppstPollFile)
{
    MI_COMMON_PollFileWrapper_t *f;

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    if (!ppstPollFile || !*ppstPollFile)
    {
        CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
        return MI_ERR_SYS_FAILED;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(f, &(*ppstPollFile)->list_of_filewrapper, list_in_pollfile)
    {
        CamOsWaitWakeup(&f->stPollWaitQueue);
    }
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return MI_SUCCESS;
}

static int MI_COMMON_Open(void *handle)
{
    MI_COMMON_PollFileWrapper_t *f;

    if (!try_module_get(THIS_MODULE))
    {
        return MI_ERR_SYS_FAILED;
    }
    f = CamOsMemAlloc(sizeof(MI_COMMON_PollFileWrapper_t));
    if (!f)
    {
        module_put(THIS_MODULE);
        return MI_ERR_SYS_FAILED;
    }
    CamOsWaitInit(&f->stPollWaitQueue);
    CAM_OS_INIT_LIST_HEAD(&f->list_in_pollfile);
    f->pstPollFile = NULL;
    f->handle      = handle;
    CamFileOpsSetPrivateDataByHandle(handle, f);
    CamOsSpinLockIrqSave(&g_PollSpinlock);
    CAM_OS_LIST_ADD(&f->list_in_open, &g_PollOpenList);
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return 0;
}

static unsigned int MI_COMMON_Poll(CamOsPoll_t *camOsPoll, void *handle)
{
    MI_COMMON_PollFileWrapper_t *f = CamFileOpsGetPrivateDataByHandle(handle);
    MI_COMMON_PollFile_t *       pstPollFile;
    MI_COMMON_PollFlag_e         e;
    unsigned int                 mask = 0;

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    pstPollFile = f->pstPollFile;
    if (pstPollFile && pstPollFile->fState)
    {
        CamOsPollWait(camOsPoll, &f->stPollWaitQueue);
        e = pstPollFile->fState(pstPollFile);
        CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
        if (e & E_MI_COMMON_FRAME_READY_FOR_READ)
        {
            mask |= CAM_OS_POLLIN;
        }
        if (e & E_MI_COMMON_BUFFER_READY_FOR_WRITE)
        {
            mask |= CAM_OS_POLLOUT;
        }
    }
    else
    {
        CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
        CamOsPrintf(KERN_ERR "get PollFile fail\n");
        mask = CAM_OS_POLLERR;
    }
    return mask;
}

int MI_COMMON_Release(void *handle)
{
    MI_COMMON_PollFileWrapper_t *f = CamFileOpsGetPrivateDataByHandle(handle);
    MI_COMMON_PollFile_t *       pstPollFile;

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    CAM_OS_LIST_DEL(&f->list_in_open);
    CAM_OS_LIST_DEL_INIT(&f->list_in_pollfile);
    pstPollFile = f->pstPollFile;
    if (pstPollFile && CAM_OS_LIST_EMPTY(&pstPollFile->list_of_filewrapper))
    {
        if (pstPollFile->fRelease)
        {
            pstPollFile->fRelease(pstPollFile);
        }
        CAM_OS_LIST_DEL_INIT(&pstPollFile->list_in_global);
        CamOsMemRelease(pstPollFile);
    }
    CamOsWaitDestroy(&f->stPollWaitQueue);
    CamOsMemRelease(f);
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    module_put(THIS_MODULE);
    return 0;
}

MI_S32 MI_COMMON_ReleasePollFd(MI_COMMON_PollFile_t **ppstPollFile)
{
    MI_COMMON_PollFile_t *       pstPollFile;
    MI_COMMON_PollFileWrapper_t *f;
    MI_COMMON_PollFileWrapper_t *n;

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    if (ppstPollFile && *ppstPollFile)
    {
        pstPollFile = *ppstPollFile;
        if (pstPollFile->fRelease)
        {
            pstPollFile->fRelease(pstPollFile);
        }
        CAM_OS_LIST_DEL_INIT(&pstPollFile->list_in_global);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(f, n, &pstPollFile->list_of_filewrapper, list_in_pollfile)
        {
            f->pstPollFile = NULL;
            CAM_OS_LIST_DEL_INIT(&f->list_in_pollfile);
            CamOsWaitWakeup(&f->stPollWaitQueue);
        }
        CamOsMemRelease(pstPollFile);
    }
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_COMMON_GetPoll(MI_COMMON_PollFile_t **ppstPollFile, MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *),
                         void (*fRelease)(MI_COMMON_PollFile_t *), void *private, MI_S32 s32Fd)
{
    MI_COMMON_PollFileWrapper_t *f = NULL;
    MI_COMMON_PollFileWrapper_t *pstOpen;
    MI_COMMON_PollFile_t *       pstPollFile;
    MI_COMMON_PollFile_t *       pos;
    void *                       filp;
    MI_S32                       s32Ret = MI_SUCCESS;

    if (!ppstPollFile)
    {
        return MI_ERR_SYS_NULL_PTR;
    }
    filp = MI_SYS_FileGet(s32Fd);
    if (!filp)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstOpen, &g_PollOpenList, list_in_open)
    {
        if (pstOpen->handle == MI_SYS_FilePrivGet(filp))
        {
            f = pstOpen;
            break;
        }
    }
    if (!f)
    {
        CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
        s32Ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto exit;
    }
    pstPollFile = f->pstPollFile;
    if (!pstPollFile)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pos, &g_PollFileList, list_in_global)
        {
            if (pos->private == private && pos->fRelease == fRelease && pos->fState == fState)
            {
                pstPollFile = pos;
                goto found;
            }
        }
        pstPollFile = CamOsMemAllocAtomic(sizeof(MI_COMMON_PollFile_t));
        if (!pstPollFile)
        {
            CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
            s32Ret = MI_ERR_SYS_NOMEM;
            goto exit;
        }
        CAM_OS_INIT_LIST_HEAD(&pstPollFile->list_of_filewrapper);
        pstPollFile->fState   = fState;
        pstPollFile->fRelease = fRelease;
        pstPollFile->private  = private;
        CAM_OS_LIST_ADD(&pstPollFile->list_in_global, &g_PollFileList);
found:
        f->pstPollFile = pstPollFile;
        CAM_OS_LIST_ADD(&f->list_in_pollfile, &pstPollFile->list_of_filewrapper);
    }
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    *ppstPollFile = pstPollFile;
exit:
    MI_SYS_FilePut(filp);
    return s32Ret;
}

static CamFileops_t stPoll = {
    .open    = MI_COMMON_Open,
    .release = MI_COMMON_Release,
    .unlocked_ioctl  = MI_COMMON_Ioctl,
    .poll    = MI_COMMON_Poll,
};

int MI_SYS_Poll_CreatePollDev(void)
{
    int               major;
    int               ret;
    struct CamDevice *pstDevice;

    CamOsSpinInit(&g_PollSpinlock);
    major = CamRegisterChrdev(0, 0, 1, "mi_poll", &stPoll);
    if (major <= 0)
    {
        ret = -1;
        goto register_fail;
    }
    devno      = CAM_DEVICE_MKDEV(major, 0);
    cdev_class = MI_DEVICE_GetClass();
    if (CAM_OS_IS_ERR(cdev_class))
    {
        ret = -2;
        goto class_fail;
    }
    pstDevice = CamDeviceCreate(cdev_class, NULL, devno, NULL, "mi_poll");
    if (CAM_OS_IS_ERR(pstDevice))
    {
        ret = CAM_OS_PTR_ERR(pstDevice);
        goto device_fail;
    }
    CAM_OS_INIT_LIST_HEAD(&g_PollFileList);
    return 0;

device_fail:
    CamOsPrintf(KERN_ERR "unable to create device\n");
class_fail:
    CamOsPrintf(KERN_ERR "unable to Get Class\n");
    CamUnRegisterChrdev(major, "mi_poll");
register_fail:
    CamOsPrintf(KERN_ERR "unable to Create Poll Dev\n");
    return ret;
}

void MI_SYS_Poll_DestoryPollDev(void)
{
    if (!CAM_OS_IS_ERR(cdev_class))
    {
        CamDeviceDestroy(cdev_class, devno);
    }
    CamOsSpinDeinit(&g_PollSpinlock);
    CamUnRegisterChrdev(CAM_DEVICE_MAJOR(devno), "mi_poll");
}
