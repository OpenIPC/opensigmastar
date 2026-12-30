#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/wait.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_impl.h"

#define MI_ERR_SYS_FAILED MI_DEF_ERR(E_MI_MODULE_ID_SYS, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_FAILED)
#define MI_ERR_SYS_ILLEGAL_PARAM MI_DEF_ERR(E_MI_MODULE_ID_SYS, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_ILLEGAL_PARAM)

typedef struct
{
    MI_COMMON_PollFile_t stPollFile;
    wait_queue_head_t stPollHead;
    struct file *filp;
    MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *);
    void (*fRelease)(MI_COMMON_PollFile_t *);
    atomic_t ref_cnt;
} MI_COMMON_PollFileWrapper_t;

static dev_t devno;
static struct cdev m_cdev;

static long MI_COMMON_Ioctl(struct file *filp, unsigned int cmd, unsigned long ptr)
{
    if (!filp || !ptr)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    filp->private_data = (void *)ptr;
    return 0;
}

MI_S32 MI_COMMON_WakeUpClient(MI_COMMON_PollFile_t *pstPollFile)
{
    MI_COMMON_PollFileWrapper_t *f = container_of(pstPollFile, MI_COMMON_PollFileWrapper_t, stPollFile);

    wake_up_interruptible(&f->stPollHead);
    return MI_SUCCESS;
}

static int MI_COMMON_Open(struct inode *inode, struct file *filp)
{
    return 0;
}

static unsigned int MI_COMMON_Poll(struct file *filp, poll_table *wait)
{
    MI_COMMON_PollFileWrapper_t *f = filp->private_data;
    unsigned int req_events = poll_requested_events(wait);

    poll_wait(filp, &f->stPollHead, wait);
    if (f->fState)
    {
        unsigned int mask = 0;
        MI_COMMON_PollFlag_e e = f->fState(&f->stPollFile);

        if (e & 1)
            mask |= POLLIN;
        if (e & 2)
            mask |= POLLOUT;
        return mask & req_events;
    }
    return POLLERR;
}

int MI_COMMON_PollRelease(MI_COMMON_PollFile_t **ppstPollFile)
{
    MI_COMMON_PollFileWrapper_t *f;
    int value;

    if (!ppstPollFile)
        return MI_ERR_SYS_FAILED;
    if (*ppstPollFile)
    {
        f = container_of(*ppstPollFile, MI_COMMON_PollFileWrapper_t, stPollFile);
        value = atomic_dec_return(&f->ref_cnt);
        if (value == 0)
        {
            if (f->fRelease)
                f->fRelease(&f->stPollFile);
            kfree(f);
        }
    }
    return 0;
}

MI_S32 MI_COMMON_CreatePoll(MI_COMMON_PollFile_t **ppstPollFile,
                            MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *),
                            void (*fRelease)(MI_COMMON_PollFile_t *))
{
    MI_COMMON_PollFileWrapper_t *f;

    if (!ppstPollFile)
        return MI_ERR_SYS_FAILED;
    if (*ppstPollFile == NULL)
    {
        f = kzalloc(sizeof(MI_COMMON_PollFileWrapper_t), GFP_KERNEL);
        if (!f)
            return MI_ERR_SYS_FAILED;
        atomic_set(&f->ref_cnt, 0);
        init_waitqueue_head(&f->stPollHead);
        f->fState = fState;
        f->fRelease = fRelease;
        *ppstPollFile = &f->stPollFile;
        atomic_inc(&f->ref_cnt);
    }
    else
    {
        f = container_of(*ppstPollFile, MI_COMMON_PollFileWrapper_t, stPollFile);
        atomic_inc(&f->ref_cnt);
    }
    return MI_SUCCESS;
}
EXPORT_SYMBOL(MI_COMMON_CreatePoll);
EXPORT_SYMBOL(MI_COMMON_PollRelease);
EXPORT_SYMBOL(MI_COMMON_WakeUpClient);

static const struct file_operations _stPoll = {
    .poll = MI_COMMON_Poll,
    .unlocked_ioctl = MI_COMMON_Ioctl,
    .open = MI_COMMON_Open,
};

int MI_COMMON_CreatePollDev(void)
{
    int err;

    err = alloc_chrdev_region(&devno, 0, 1, "mi_poll");
    if (err < 0)
        goto fail;
    cdev_init(&m_cdev, &_stPoll);
    err = cdev_add(&m_cdev, devno, 1);
    if (err < 0)
    {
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
