#include <linux/module.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_device.h"
#include "mi_sys_init.h"
#include "mi_sys_local.h"
#include "sys_macros.h"

static dev_t g_devno;
static CamOsSpinlock_t gp_pollSpinlock;
static struct CamClass *gp_cDevClass;
struct CamOsListHead_t g_PollFileList = CAM_OS_LIST_HEAD_INIT(g_PollFileList);
static struct CamOsListHead_t g_PollOpenList = CAM_OS_LIST_HEAD_INIT(g_PollOpenList);

typedef struct
{
    mi_sys_PollFileWrapper_t stWrapper;
    void *                   handle;
    struct CamOsListHead_t   stListInOpen;
} MI_SYS_POLL_OpenFile_t;

static long int _MI_SYS_POLL_Ioctl(unsigned int cmd, long unsigned int ptr, void *handle)
{
    return 0;
}

MI_S32 MI_COMMON_WakeUpClient(mi_sys_PollFile_t **ppstPollFile)
{
    mi_sys_PollFileWrapper_t *f;

    CamOsSpinLockIrqSave(&gp_pollSpinlock);
    if (!ppstPollFile || !*ppstPollFile)
    {
        CamOsSpinUnlockIrqRestore(&gp_pollSpinlock);
        return MI_ERR_SYS_FAILED;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(f, &(*ppstPollFile)->stListOfFileWrapper, stListInPollfile)
    {
        CamOsWaitWakeup(&f->stPollWaitQueue);
    }
    CamOsSpinUnlockIrqRestore(&gp_pollSpinlock);
    return MI_SUCCESS;
}

static int _MI_SYS_POLL_Open(void *handle)
{
    MI_SYS_POLL_OpenFile_t *pstOpenFile;

    if (!try_module_get(THIS_MODULE))
    {
        return -ENODEV;
    }
    pstOpenFile = CamOsMemAlloc(sizeof(MI_SYS_POLL_OpenFile_t));
    if (!pstOpenFile)
    {
        module_put(THIS_MODULE);
        return -ENOMEM;
    }
    CamOsWaitInit(&pstOpenFile->stWrapper.stPollWaitQueue);
    CAM_OS_INIT_LIST_HEAD(&pstOpenFile->stWrapper.stListInPollfile);
    pstOpenFile->stWrapper.pstPollFile = NULL;
    pstOpenFile->handle                = handle;
    CamFileOpsSetPrivateDataByHandle(handle, pstOpenFile);
    CamOsSpinLockIrqSave(&gp_pollSpinlock);
    CAM_OS_LIST_ADD(&pstOpenFile->stListInOpen, &g_PollOpenList);
    CamOsSpinUnlockIrqRestore(&gp_pollSpinlock);
    return 0;
}

static unsigned int _MI_SYS_POLL_Poll(CamOsPoll_t *camOsPoll, void *handle)
{
    MI_SYS_POLL_OpenFile_t *  pstOpenFile = CamFileOpsGetPrivateDataByHandle(handle);
    mi_sys_PollFileWrapper_t *f           = &pstOpenFile->stWrapper;
    mi_sys_PollFile_t *       pstPollFile;
    mi_sys_PollFlag_e         e;
    unsigned int              mask = 0;

    CamOsPollWait(camOsPoll, &f->stPollWaitQueue);
    CamOsSpinLockIrqSave(&gp_pollSpinlock);
    pstPollFile = f->pstPollFile;
    if (pstPollFile && pstPollFile->fState)
    {
        e = pstPollFile->fState(pstPollFile);
        CamOsSpinUnlockIrqRestore(&gp_pollSpinlock);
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
        CamOsSpinUnlockIrqRestore(&gp_pollSpinlock);
        CamOsPrintf(KERN_ERR "get PollFile fail\n");
        mask = CAM_OS_POLLERR;
    }
    return mask;
}

int _MI_SYS_POLL_Release(void *handle)
{
    MI_SYS_POLL_OpenFile_t *  pstOpenFile = CamFileOpsGetPrivateDataByHandle(handle);
    mi_sys_PollFileWrapper_t *f           = &pstOpenFile->stWrapper;
    mi_sys_PollFile_t *       pstPollFile;

    CamOsSpinLockIrqSave(&gp_pollSpinlock);
    CAM_OS_LIST_DEL(&pstOpenFile->stListInOpen);
    CAM_OS_LIST_DEL_INIT(&f->stListInPollfile);
    pstPollFile = f->pstPollFile;
    if (pstPollFile && CAM_OS_LIST_EMPTY(&pstPollFile->stListOfFileWrapper))
    {
        if (pstPollFile->fRelease)
        {
            pstPollFile->fRelease(pstPollFile);
        }
        CAM_OS_LIST_DEL_INIT(&pstPollFile->stListInGlobal);
        CamOsMemRelease(pstPollFile);
    }
    CamOsSpinUnlockIrqRestore(&gp_pollSpinlock);
    CamOsWaitDestroy(&f->stPollWaitQueue);
    CamOsMemRelease(pstOpenFile);
    module_put(THIS_MODULE);
    return 0;
}

MI_S32 MI_SYS_POLL_ReleasePollFd(mi_sys_PollFile_t **ppstPollFile)
{
    mi_sys_PollFile_t *       pstPollFile;
    mi_sys_PollFileWrapper_t *f;
    mi_sys_PollFileWrapper_t *n;

    CamOsSpinLockIrqSave(&gp_pollSpinlock);
    if (ppstPollFile && *ppstPollFile)
    {
        pstPollFile = *ppstPollFile;
        if (pstPollFile->fRelease)
        {
            pstPollFile->fRelease(pstPollFile);
        }
        CAM_OS_LIST_DEL_INIT(&pstPollFile->stListInGlobal);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(f, n, &pstPollFile->stListOfFileWrapper, stListInPollfile)
        {
            f->pstPollFile = NULL;
            CAM_OS_LIST_DEL_INIT(&f->stListInPollfile);
            CamOsWaitWakeup(&f->stPollWaitQueue);
        }
        CamOsMemRelease(pstPollFile);
    }
    CamOsSpinUnlockIrqRestore(&gp_pollSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_POLL_GetPoll(mi_sys_PollFile_t **ppstPollFile, mi_sys_PollFlag_e (*fState)(mi_sys_PollFile_t *),
                         void (*fRelease)(mi_sys_PollFile_t *), void *private, MI_S32 s32Fd)
{
    MI_SYS_POLL_OpenFile_t *  pstOpenFile;
    mi_sys_PollFileWrapper_t *f = NULL;
    mi_sys_PollFile_t *       pstPollFile;
    mi_sys_PollFile_t *       pos;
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

    CamOsSpinLockIrqSave(&gp_pollSpinlock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstOpenFile, &g_PollOpenList, stListInOpen)
    {
        if (pstOpenFile->handle == MI_SYS_FilePrivGet(filp))
        {
            f = &pstOpenFile->stWrapper;
            break;
        }
    }
    if (!f)
    {
        CamOsSpinUnlockIrqRestore(&gp_pollSpinlock);
        s32Ret = MI_ERR_SYS_ILLEGAL_PARAM;
        goto exit;
    }
    pstPollFile = f->pstPollFile;
    if (!pstPollFile)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pos, &g_PollFileList, stListInGlobal)
        {
            if (pos->private == private && pos->fRelease == fRelease && pos->fState == fState)
            {
                pstPollFile = pos;
                goto found;
            }
        }
        pstPollFile = CamOsMemAllocAtomic(sizeof(mi_sys_PollFile_t));
        if (!pstPollFile)
        {
            CamOsSpinUnlockIrqRestore(&gp_pollSpinlock);
            s32Ret = MI_ERR_SYS_NOMEM;
            goto exit;
        }
        CAM_OS_INIT_LIST_HEAD(&pstPollFile->stListOfFileWrapper);
        pstPollFile->fState   = fState;
        pstPollFile->fRelease = fRelease;
        pstPollFile->private  = private;
        CAM_OS_LIST_ADD(&pstPollFile->stListInGlobal, &g_PollFileList);
found:
        f->pstPollFile = pstPollFile;
        CAM_OS_LIST_ADD(&f->stListInPollfile, &pstPollFile->stListOfFileWrapper);
    }
    CamOsSpinUnlockIrqRestore(&gp_pollSpinlock);
    *ppstPollFile = pstPollFile;
exit:
    MI_SYS_FilePut(filp);
    return s32Ret;
}

static CamFileops_t poll = {
    .open    = _MI_SYS_POLL_Open,
    .release = _MI_SYS_POLL_Release,
    .unlocked_ioctl  = _MI_SYS_POLL_Ioctl,
    .poll    = _MI_SYS_POLL_Poll,
};

int MI_SYS_POLL_CreatePollDev(void)
{
    int               major;
    int               ret;
    struct CamDevice *pstDevice;

    CamOsSpinInit(&gp_pollSpinlock);
    major = CamRegisterChrdev(0, 0, 1, "mi_poll", &poll);
    if (major <= 0)
    {
        ret = -1;
        goto register_fail;
    }
    g_devno      = CAM_DEVICE_MKDEV(major, 0);
    gp_cDevClass = MI_DEVICE_GetClass();
    if (CAM_OS_IS_ERR(gp_cDevClass))
    {
        ret = -2;
        goto class_fail;
    }
    pstDevice = CamDeviceCreate(gp_cDevClass, NULL, g_devno, NULL, "mi_poll");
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

void MI_SYS_POLL_DestoryPollDev(void)
{
    if (!CAM_OS_IS_ERR(gp_cDevClass))
    {
        CamDeviceDestroy(gp_cDevClass, g_devno);
    }
    CamOsSpinDeinit(&gp_pollSpinlock);
    CamUnRegisterChrdev(CAM_DEVICE_MAJOR(g_devno), "mi_poll");
}
