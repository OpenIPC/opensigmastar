#include "../inc/drv_venc_sys.h"
#include "../../../hal/m6/common/inc/mhve_def.h"
#include "cam_os_wrapper.h"
#include <linux/fs.h>
#include <linux/module.h>

#define VEN_LOG_LEVEL ven_log_filters[ven_log_tag].log_level
#define VEN_LOG_TAG   ven_log_filters[ven_log_tag].tag_str

#define VEN_ERR(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

static inline int vcodec_open(struct inode *inode, struct file *file);
static inline int vcodec_release(struct inode *inode, struct file *file);
static inline long int vcodec_ioctl(struct file *file, unsigned int cmd, long unsigned int arg);

static const ven_tag_e ven_log_tag = VCODEC_LOG_TAG_UT;

extern uint8 mhal_mode;

static inline int vcodec_open(struct inode *inode, struct file *file)
{
    VEN_ERR("vcodec_open not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk  or venc/Makefile\n");
    return -EFAULT;
}

static inline int vcodec_release(struct inode *inode, struct file *file)
{
    VEN_ERR("vcodec_release not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk or venc/Makefile\n");
    return -EFAULT;
}

static inline long int vcodec_ioctl(struct file *file, unsigned int cmd, long unsigned int arg)
{
    VEN_ERR("vcodec_ioctl not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk or venc/Makefile\n");
    return -EFAULT;
}

const struct file_operations vcodec_ops = {
    .owner = THIS_MODULE,
    .open = vcodec_open,
    .release = vcodec_release,
    .unlocked_ioctl = vcodec_ioctl,
};
