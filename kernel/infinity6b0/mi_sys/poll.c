#include <linux/cdev.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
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
    MI_COMMON_PollFlag_e (*fState)(MI_COMMON_PollFile_t *);
    void (*fRelease)(MI_COMMON_PollFile_t *);
    struct list_head list;
    struct mutex lock;  /* the channel stays while a file asks for its state */
    int given;  /* references of the module, 0: its channel is gone */
    int files;  /* open files that use it */
} MI_COMMON_PollFileWrapper_t;

static dev_t devno;
static struct cdev m_cdev;

/* what a program hands in is looked up here before it is used */
static LIST_HEAD(poll_list);
static DEFINE_SPINLOCK(poll_lock);

static const struct file_operations _stPoll;

/* the handle in a file's private_data; bit 0: the program gave back the reference of this file */
#define POLL_GIVEN_BACK 1ul

static MI_COMMON_PollFileWrapper_t *poll_of(struct file *filp)
{
    return (MI_COMMON_PollFileWrapper_t *)((unsigned long)filp->private_data & ~POLL_GIVEN_BACK);
}

/* with poll_lock held; the caller frees the result */
static MI_COMMON_PollFileWrapper_t *poll_unused(MI_COMMON_PollFileWrapper_t *f)
{
    if (f->given || f->files)
        return NULL;
    list_del(&f->list);
    return f;
}

/* poll_hold keeps the handle while it is used, poll_drop frees it with its last user */
static void poll_drop(MI_COMMON_PollFileWrapper_t *f)
{
    spin_lock(&poll_lock);
    f->files--;
    f = poll_unused(f);
    spin_unlock(&poll_lock);
    kfree(f);
}

static long MI_COMMON_Ioctl(struct file *filp, unsigned int cmd, unsigned long ptr)
{
    MI_COMMON_PollFileWrapper_t *f;
    long ret = MI_ERR_SYS_ILLEGAL_PARAM;

    if (!filp || !ptr)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    spin_lock(&poll_lock);
    list_for_each_entry(f, &poll_list, list)
    {
        if ((unsigned long)&f->stPollFile != ptr || !f->given)
            continue;
        if (!filp->private_data)
        {
            f->files++;
            filp->private_data = f;
        }
        if (poll_of(filp) == f)
            ret = 0;
        break;
    }
    spin_unlock(&poll_lock);
    return ret;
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

static int MI_COMMON_Close(struct inode *inode, struct file *filp)
{
    MI_COMMON_PollFileWrapper_t *f = poll_of(filp);

    if (!f)
        return 0;
    poll_drop(f);
    return 0;
}

static unsigned int MI_COMMON_Poll(struct file *filp, poll_table *wait)
{
    MI_COMMON_PollFileWrapper_t *f = poll_of(filp);
    unsigned int req_events = poll_requested_events(wait);
    unsigned int mask = POLLERR;

    if (!f)
        return POLLERR;
    poll_wait(filp, &f->stPollHead, wait);
    mutex_lock(&f->lock);
    if (f->given && f->fState)
    {
        MI_COMMON_PollFlag_e e = f->fState(&f->stPollFile);

        mask = 0;
        if (e & 1)
            mask |= POLLIN;
        if (e & 2)
            mask |= POLLOUT;
        mask &= req_events;
    }
    mutex_unlock(&f->lock);
    return mask;
}

/* Gives back one reference of the module, or all of them. Waits for a poll in progress. */
static void poll_give_back(MI_COMMON_PollFileWrapper_t *f, bool all)
{
    bool last;

    mutex_lock(&f->lock);
    spin_lock(&poll_lock);
    last = f->given && (all || f->given == 1);
    if (last)
        f->given = 0;
    else if (f->given)
        f->given--;
    spin_unlock(&poll_lock);
    if (last)
    {
        if (f->fRelease && f->stPollFile.private)
            f->fRelease(&f->stPollFile);
        f->stPollFile.private = NULL;
    }
    mutex_unlock(&f->lock);
    if (last)
        wake_up_interruptible(&f->stPollHead);
}

static MI_COMMON_PollFileWrapper_t *poll_hold(MI_COMMON_PollFile_t **ppstPollFile)
{
    MI_COMMON_PollFileWrapper_t *f = NULL;

    /* fRelease clears the pointer before the handle can go, so what is read here exists */
    spin_lock(&poll_lock);
    if (*ppstPollFile)
    {
        f = container_of(*ppstPollFile, MI_COMMON_PollFileWrapper_t, stPollFile);
        f->files++;
    }
    spin_unlock(&poll_lock);
    return f;
}

/* Not to be called with a lock that fState or fRelease takes. */
int MI_COMMON_PollRelease(MI_COMMON_PollFile_t **ppstPollFile)
{
    MI_COMMON_PollFileWrapper_t *f;

    if (!ppstPollFile)
        return MI_ERR_SYS_FAILED;
    f = poll_hold(ppstPollFile);
    if (f)
    {
        poll_give_back(f, false);
        poll_drop(f);
    }
    return 0;
}

/* the program gives back what it got for this file, the file itself stays open */
int MI_COMMON_PollPut(struct file *filp)
{
    MI_COMMON_PollFileWrapper_t *f = poll_of(filp);
    bool again;

    if (filp->f_op != &_stPoll)
        return MI_ERR_SYS_ILLEGAL_PARAM;
    if (!f)
        return MI_SUCCESS;
    spin_lock(&poll_lock);
    again = (unsigned long)filp->private_data & POLL_GIVEN_BACK;
    filp->private_data = (void *)((unsigned long)f | POLL_GIVEN_BACK);
    spin_unlock(&poll_lock);
    if (!again)
        poll_give_back(f, false);
    return MI_SUCCESS;
}

/* The channel goes: whoever still has a file open gets POLLERR. */
void MI_COMMON_PollDetach(MI_COMMON_PollFile_t **ppstPollFile)
{
    MI_COMMON_PollFileWrapper_t *f = poll_hold(ppstPollFile);

    if (f)
    {
        poll_give_back(f, true);
        poll_drop(f);
    }
}

/* whether this number is a file of the calling program that waits for this handle */
MI_BOOL MI_COMMON_PollIsFile(MI_COMMON_PollFile_t *pstPollFile, MI_S32 s32Fd)
{
    struct file *filp = fget(s32Fd);
    MI_BOOL bRet;

    if (!filp)
        return FALSE;
    bRet = filp->f_op == &_stPoll && poll_of(filp) && pstPollFile
           && &poll_of(filp)->stPollFile == pstPollFile;
    fput(filp);
    return bRet;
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
        init_waitqueue_head(&f->stPollHead);
        mutex_init(&f->lock);
        f->fState = fState;
        f->fRelease = fRelease;
        f->given = 1;
        spin_lock(&poll_lock);
        list_add(&f->list, &poll_list);
        spin_unlock(&poll_lock);
        *ppstPollFile = &f->stPollFile;
    }
    else
    {
        f = container_of(*ppstPollFile, MI_COMMON_PollFileWrapper_t, stPollFile);
        spin_lock(&poll_lock);
        if (f->given)
            f->given++;
        else
            f = NULL;
        spin_unlock(&poll_lock);
        if (!f)
            return MI_ERR_SYS_FAILED;
    }
    return MI_SUCCESS;
}
EXPORT_SYMBOL(MI_COMMON_CreatePoll);
EXPORT_SYMBOL(MI_COMMON_PollRelease);
EXPORT_SYMBOL(MI_COMMON_WakeUpClient);

static const struct file_operations _stPoll = {
    .owner = THIS_MODULE,
    .poll = MI_COMMON_Poll,
    .unlocked_ioctl = MI_COMMON_Ioctl,
    .open = MI_COMMON_Open,
    .release = MI_COMMON_Close,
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
        devno = 0;
        goto fail;
    }
    return 0;

fail:
    printk(KERN_ERR "unable to get mi device\n");
    return err;
}

void MI_COMMON_DestoryPollDev(void)
{
    if (!devno)
        return;
    cdev_del(&m_cdev);
    unregister_chrdev_region(devno, 1);
}
