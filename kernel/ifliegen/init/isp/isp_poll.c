#include <linux/poll.h>
#include <linux/wait.h>
#include "cam_os_wrapper.h"
#include "isp_poll.h"
#include "mi_miscdev.h"

#define ISP_POLL_DEVS     1
#define ISP_POLL_CHANNELS 16

enum
{
    ISP_ALGO_AE,
    ISP_ALGO_AWB,
    ISP_ALGO_AF,
    ISP_ALGO_AE_USER,
    ISP_ALGO_MAX,
};

typedef struct
{
    u32 status;
    u32 aeEn;
    u32 awbEn;
    u32 afEn;
    u32 reOpen;
    u32 resume;
    u64 dbgCmd;
    u32 mask3a[ISP_ALGO_MAX];
} ISP_PollCus3aData_t;

typedef struct
{
    u16 chn;
    u16 ctrl;
    u32 param;
} ISP_PollDbgParam_t;

static ISP_PollCus3aData_t poll_data;
static CamOsMutex_t        poll_lock;
static DECLARE_WAIT_QUEUE_HEAD(poll_queue);
static bool                poll_pending;
static bool                poll_open;

static int isp_poll_open(struct inode *inode, struct file *file)
{
    poll_open = true;
    return 0;
}

static int isp_poll_release(struct inode *inode, struct file *file)
{
    poll_open = false;
    return 0;
}

static ssize_t isp_poll_read(struct file *file, char __user *buf, size_t size, loff_t *pos)
{
    CamOsMutexLock(&poll_lock);
    size = min(size, sizeof(poll_data));
    if (copy_to_user(buf, &poll_data, size))
        size = 0;
    poll_data.status = 0;
    poll_data.reOpen = 0;
    poll_data.resume = 0;
    poll_data.dbgCmd = 0;
    memset(poll_data.mask3a, 0, sizeof(poll_data.mask3a));
    CamOsMutexUnlock(&poll_lock);
    return size;
}

static unsigned int isp_poll_wait(struct file *file, poll_table *wait)
{
    unsigned int mask = 0;

    poll_wait(file, &poll_queue, wait);
    CamOsMutexLock(&poll_lock);
    if (poll_pending)
        mask = POLLIN | POLLRDNORM;
    poll_pending = false;
    CamOsMutexUnlock(&poll_lock);
    return mask;
}

static const struct file_operations isp_poll_fops = {
    .owner   = THIS_MODULE,
    .open    = isp_poll_open,
    .release = isp_poll_release,
    .read    = isp_poll_read,
    .poll    = isp_poll_wait,
};

static struct miscdevice isp_poll_misc;

int DRV_ISP_PollInit(u32 dev)
{
    int ret;

    memset(&poll_data, 0, sizeof(poll_data));
    poll_pending = false;
    CamOsMutexInit(&poll_lock);
    ret = mi_miscdev_register(&isp_poll_misc, "isp_fe", &isp_poll_fops, NULL);
    if (ret)
        CamOsMutexDestroy(&poll_lock);
    return ret;
}

int DRV_ISP_PollDeinit(u32 dev)
{
    misc_deregister(&isp_poll_misc);
    CamOsMutexDestroy(&poll_lock);
    return 0;
}

static void isp_poll_set(u32 *mask, u32 channel, bool on)
{
    if (on)
        *mask |= channel;
    else
        *mask &= ~channel;
}

int DRV_ISP_PollTriggerEvent(u32 dev, u32 chn, u32 eventType, u32 data, u8 enable)
{
    ISP_PollDbgParam_t debug;
    u32                channel = 1U << chn;
    int                i;

    if (dev >= ISP_POLL_DEVS || chn >= ISP_POLL_CHANNELS || !poll_open)
        return -1;
    CamOsMutexLock(&poll_lock);
    switch (eventType)
    {
        case E_ISP_POLL_EVENT_FRAME:
            poll_data.status |= channel;
            for (i = 0; i < ISP_ALGO_MAX; i++)
            {
                if (data & (1U << i))
                    poll_data.mask3a[i] |= channel;
            }
            break;
        case E_ISP_POLL_EVENT_REOPEN:
            poll_data.reOpen |= channel;
            break;
        case E_ISP_POLL_EVENT_RESUME:
            poll_data.resume |= channel;
            break;
        case E_ISP_POLL_EVENT_ALGO:
            if (data & (1U << ISP_ALGO_AE))
                isp_poll_set(&poll_data.aeEn, channel, enable);
            if (data & (1U << ISP_ALGO_AWB))
                isp_poll_set(&poll_data.awbEn, channel, enable);
            if (data & (1U << ISP_ALGO_AF))
                isp_poll_set(&poll_data.afEn, channel, enable);
            break;
        case E_ISP_POLL_EVENT_DBG:
            debug.chn   = chn;
            debug.ctrl  = data >> 16;
            debug.param = data & 0xffff;
            memcpy(&poll_data.dbgCmd, &debug, sizeof(poll_data.dbgCmd));
            break;
    }
    poll_pending = true;
    wake_up_interruptible_all(&poll_queue);
    CamOsMutexUnlock(&poll_lock);
    return 0;
}
