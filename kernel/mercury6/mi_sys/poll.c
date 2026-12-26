#include <linux/module.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/poll.h>
#include <linux/slab.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_proc_fs_internal.h"

#define MI_ERR_SYS_FAILED MI_DEF_ERR(E_MI_MODULE_ID_SYS, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)

static dev_t devno;
static struct cdev m_cdev;

static CamOsSpinlock_t g_PollSpinlock;
static DEFINE_MUTEX(g_PollReleaseMutex);

static long MI_COMMON_Ioctl(struct file *filp, unsigned int cmd, unsigned long ptr)
{
    MI_COMMON_PollFileWrapper_t *f = filp ? filp->private_data : NULL;
    MI_COMMON_PollFile_t *pstPollFile = (MI_COMMON_PollFile_t *)ptr;

    if (!filp || !pstPollFile || !f)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    pstPollFile->private1 = f;
    f->pstPollFile = pstPollFile;
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return MI_SUCCESS;
}

MI_S32 MI_COMMON_WakeUpClient(MI_COMMON_PollFile_t *pstPollFile)
{
    MI_COMMON_PollFileWrapper_t *f;

    CamOsSpinLockIrqSave(&g_PollSpinlock);
    f = pstPollFile->private1;
    if (f)
        wake_up_interruptible(&f->stPollHead);
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return MI_SUCCESS;
}
EXPORT_SYMBOL(MI_COMMON_WakeUpClient);

static int MI_COMMON_Open(struct inode *inode, struct file *filp)
{
    MI_COMMON_PollFileWrapper_t *f = kzalloc(sizeof(*f), GFP_KERNEL);

    if (!f)
        return MI_ERR_SYS_FAILED;
    init_waitqueue_head(&f->stPollHead);
    filp->private_data = f;
    f->pstPollFile = NULL;
    return 0;
}

static unsigned int MI_COMMON_Poll(struct file *filp, poll_table *wait)
{
    MI_COMMON_PollFileWrapper_t *f = filp->private_data;
    unsigned int req_events = poll_requested_events(wait);
    unsigned int mask = 0;

    poll_wait(filp, &f->stPollHead, wait);
    CamOsSpinLockIrqSave(&g_PollSpinlock);
    if (f->pstPollFile) {
        MI_COMMON_PollFlag_e e = f->pstPollFile->fState(f->pstPollFile);

        if (e & E_MI_COMMON_FRAME_READY_FOR_READ)
            mask |= POLLIN;
        if (e & E_MI_COMMON_BUFFER_READY_FOR_WRITE)
            mask |= POLLOUT;
    }
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    return mask & req_events;
}

int MI_COMMON_Release(struct inode *inode, struct file *filp)
{
    MI_COMMON_PollFileWrapper_t *f = filp->private_data;
    MI_COMMON_PollFile_t *pstPollFile;

    mutex_lock(&g_PollReleaseMutex);
    CamOsSpinLockIrqSave(&g_PollSpinlock);
    pstPollFile = f->pstPollFile;
    if (pstPollFile)
        pstPollFile->private1 = NULL;
    f->pstPollFile = NULL;
    filp->private_data = NULL;
    CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
    if (pstPollFile)
        pstPollFile->fRelease(pstPollFile);
    mutex_unlock(&g_PollReleaseMutex);
    kfree(f);
    return 0;
}

int MI_COMMON_PollRelease(MI_COMMON_PollFile_t **ppstPollFile)
{
    MI_COMMON_PollFile_t *pstPollFile;
    MI_COMMON_PollFileWrapper_t *f;

    mutex_lock(&g_PollReleaseMutex);
    pstPollFile = *ppstPollFile;
    if (pstPollFile) {
        CamOsSpinLockIrqSave(&g_PollSpinlock);
        f = pstPollFile->private1;
        if (f && f->pstPollFile)
            f->pstPollFile = NULL;
        CamOsSpinUnlockIrqRestore(&g_PollSpinlock);
        pstPollFile->fRelease(pstPollFile);
        *ppstPollFile = NULL;
        kfree(pstPollFile);
    }
    mutex_unlock(&g_PollReleaseMutex);
    return 0;
}

MI_S32 MI_COMMON_CreatePoll(MI_COMMON_PollFile_t **ppstPollFile,
                            MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *),
                            void (*fRelease)(MI_COMMON_PollFile_t *))
{
    MI_COMMON_PollFile_t *pstPollFileTmp;

    if (!ppstPollFile)
        return MI_ERR_SYS_FAILED;
    if (*ppstPollFile)
        return MI_SUCCESS;
    pstPollFileTmp = kzalloc(sizeof(*pstPollFileTmp), GFP_KERNEL);
    if (!pstPollFileTmp)
        return MI_ERR_SYS_FAILED;
    pstPollFileTmp->fState = fState;
    pstPollFileTmp->fRelease = fRelease;
    pstPollFileTmp->private = NULL;
    pstPollFileTmp->private1 = NULL;
    *ppstPollFile = pstPollFileTmp;
    return MI_SUCCESS;
}
EXPORT_SYMBOL(MI_COMMON_CreatePoll);
EXPORT_SYMBOL(MI_COMMON_PollRelease);

static const struct file_operations _stPoll = {
    .owner = THIS_MODULE,
    .poll = MI_COMMON_Poll,
    .unlocked_ioctl = MI_COMMON_Ioctl,
    .open = MI_COMMON_Open,
    .release = MI_COMMON_Release,
};

int MI_COMMON_CreatePollDev(void)
{
    int err;

    err = alloc_chrdev_region(&devno, 0, 1, "mi_poll");
    if (err < 0)
        goto fail;
    cdev_init(&m_cdev, &_stPoll);
    CamOsSpinInit(&g_PollSpinlock);
    err = cdev_add(&m_cdev, devno, 1);
    if (err < 0) {
        unregister_chrdev_region(devno, 1);
        goto fail;
    }
    return 0;
fail:
    printk(KERN_ERR "unable to get mi device\n");
    return err;
}

void MI_COMMON_DestoryPollDev(void)
{
    cdev_del(&m_cdev);
    unregister_chrdev_region(devno, 1);
}
