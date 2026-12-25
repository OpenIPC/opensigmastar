#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/poll.h>
#include <linux/slab.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_mprotect.h"
#include "../../interface/include/internal/kernel/mi_device.h"
#include "mi_sys_common.h"

static dev_t           devno;
static struct cdev     m_cdev;
static CamOsSpinlock_t g_PollSpinlock;
static struct class *  cdev_class;
static LIST_HEAD(g_PollFileList);

static const struct file_operations _stPoll;

static MI_BOOL MI_COMMON_IsPollFileAlive(MI_COMMON_PollFile_t *pstPollFile)
{
    MI_COMMON_PollFile_t *pos;

    list_for_each_entry(pos, &g_PollFileList, list)
    {
        if (pos == pstPollFile)
        {
            return TRUE;
        }
    }
    return FALSE;
}

MI_BOOL MI_SYS_Poll_IsPollFd(struct file *filp)
{
    return filp->f_op == &_stPoll;
}

static long MI_COMMON_Ioctl(struct file *filp, unsigned int cmd, unsigned long ptr)
{
    MI_COMMON_PollFileWrapper_t *f           = filp->private_data;
    MI_COMMON_PollFile_t *       pstPollFile = (MI_COMMON_PollFile_t *)ptr;

    if (!pstPollFile || !f)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    if (!MI_COMMON_IsPollFileAlive(pstPollFile))
    {
        CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!MI_COMMON_IsPollFileAlive(f->pstPollFile))
    {
        pstPollFile->private1 = f;
        f->pstPollFile        = pstPollFile;
    }
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_COMMON_WakeUpClient(MI_COMMON_PollFile_t *pstPollFile)
{
    MI_COMMON_PollFileWrapper_t *f;

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    f = MI_COMMON_IsPollFileAlive(pstPollFile) ? (MI_COMMON_PollFileWrapper_t *)pstPollFile->private1 : NULL;
    if (f)
    {
        wake_up_interruptible(&f->stPollHead);
    }
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return MI_SUCCESS;
}

static int MI_COMMON_Open(struct inode *inode, struct file *filp)
{
    MI_COMMON_PollFileWrapper_t *f = kzalloc(sizeof(MI_COMMON_PollFileWrapper_t), GFP_KERNEL);

    if (!f)
    {
        return MI_ERR_SYS_FAILED;
    }
    init_waitqueue_head(&f->stPollHead);
    filp->private_data = f;
    f->pstPollFile     = NULL;
    return 0;
}

static unsigned int MI_COMMON_Poll(struct file *filp, poll_table *wait)
{
    unsigned int                 mask       = 0;
    MI_COMMON_PollFileWrapper_t *f          = filp->private_data;
    unsigned int                 req_events = poll_requested_events(wait);

    poll_wait(filp, &f->stPollHead, wait);
    CamOsSpinLockIrqSave(&g_PollSpinlock);
    if (MI_COMMON_IsPollFileAlive(f->pstPollFile))
    {
        MI_COMMON_PollFlag_e e = f->pstPollFile->fState(f->pstPollFile);

        if (e & 0x1)
        {
            mask |= POLLIN;
        }
        if (e & 0x2)
        {
            mask |= POLLOUT;
        }
    }
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return mask & req_events;
}

int MI_COMMON_Release(struct inode *inode, struct file *filp)
{
    MI_COMMON_PollFileWrapper_t *f = filp->private_data;

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    if (MI_COMMON_IsPollFileAlive(f->pstPollFile))
    {
        if (f->pstPollFile->fRelease)
        {
            f->pstPollFile->fRelease(f->pstPollFile);
        }
        list_del(&f->pstPollFile->list);
        kfree(f->pstPollFile);
    }
    filp->private_data = NULL;
    kfree(f);
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return 0;
}

int MI_SYS_Poll_PollRelease(MI_COMMON_PollFile_t **ppstPollFile)
{
    MI_COMMON_PollFile_t *       pstPollFile;
    MI_COMMON_PollFileWrapper_t *f;

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    pstPollFile = *ppstPollFile;
    if (MI_COMMON_IsPollFileAlive(pstPollFile))
    {
        f = (MI_COMMON_PollFileWrapper_t *)pstPollFile->private1;
        if (f && f->pstPollFile)
        {
            f->pstPollFile = NULL;
        }
        if (pstPollFile->fRelease)
        {
            pstPollFile->fRelease(pstPollFile);
        }
        list_del(&pstPollFile->list);
        kfree(pstPollFile);
    }
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return 0;
}

MI_S32 MI_SYS_Poll_CreatePoll(MI_COMMON_PollFile_t **ppstPollFile,
                              MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *),
                              void (*fRelease)(MI_COMMON_PollFile_t *))
{
    MI_COMMON_PollFile_t *pstPollFileTmp;

    if (!ppstPollFile)
    {
        return MI_ERR_SYS_FAILED;
    }
    if (*ppstPollFile)
    {
        return MI_SUCCESS;
    }

    pstPollFileTmp = kzalloc(sizeof(MI_COMMON_PollFile_t), GFP_KERNEL);
    if (!pstPollFileTmp)
    {
        return MI_ERR_SYS_FAILED;
    }
    pstPollFileTmp->fState   = fState;
    pstPollFileTmp->fRelease = fRelease;
    pstPollFileTmp->private  = NULL;
    pstPollFileTmp->private1 = NULL;
    CamOsSpinLockIrqSave(&g_PollSpinlock);
    list_add(&pstPollFileTmp->list, &g_PollFileList);
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    *ppstPollFile = pstPollFileTmp;
    return MI_SUCCESS;
}

static const struct file_operations _stPoll = {
    .owner          = THIS_MODULE,
    .poll           = (void *)MI_COMMON_Poll,
    .unlocked_ioctl = MI_COMMON_Ioctl,
    .open           = MI_COMMON_Open,
    .release        = MI_COMMON_Release,
};

int MI_SYS_Poll_CreatePollDev(void)
{
    int err;

    err = alloc_chrdev_region(&devno, 0, 1, "mi_poll");
    if (err < 0)
    {
        goto fail;
    }
    cdev_init(&m_cdev, &_stPoll);
    CamOsSpinInit(&g_PollSpinlock);
    err = cdev_add(&m_cdev, devno, 1);
    if (err < 0)
    {
        unregister_chrdev_region(devno, 1);
        goto fail;
    }
    cdev_class = MI_DEVICE_GetClass();
    if (!IS_ERR(cdev_class))
    {
        CamDeviceCreate(cdev_class, NULL, devno, NULL, "mi_poll");
    }
    return 0;

fail:
    printk(KERN_ERR "unable to get mi device\n");
    return err;
}

void MI_SYS_Poll_DestoryPollDev(void)
{
    if (!IS_ERR(cdev_class))
    {
        CamDeviceDestroy(cdev_class, devno);
    }
    CamOsSpinDeinit(&g_PollSpinlock);
    cdev_del(&m_cdev);
    unregister_chrdev_region(devno, 1);
}
