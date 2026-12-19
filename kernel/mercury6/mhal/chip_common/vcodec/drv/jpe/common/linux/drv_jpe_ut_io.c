#include "cam_os_wrapper.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../../hal/m6/common/inc/mhve_def.h"
#include "../../../sstar_v2/inc/drv_codec40_common.h"
#include "../../../common/inc/drv_vcodec_common.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include <linux/fs.h>
#include <linux/module.h>

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

static inline int jpe_open(struct inode *inode, struct file *file);
static inline int jpe_release(struct inode *inode, struct file *file);
static inline long int jpe_ioctl(struct file *file, unsigned int cmd, long unsigned int arg);

static const ven_tag_e ven_log_tag = VCODEC_LOG_TAG_UT;

static inline int jpe_open(struct inode *inode, struct file *file)
{
    VEN_ERR("jpe_open not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk or venc/Makefile\n");
    return -EFAULT;
}

static inline int jpe_release(struct inode *inode, struct file *file)
{
    VEN_ERR("jpe_release not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk or venc/Makefile\n");
    return -EFAULT;
}

static inline long int jpe_ioctl(struct file *file, unsigned int cmd, long unsigned int arg)
{
    VEN_ERR("jpe_ioctl not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk or venc/Makefile\n");
    return -EFAULT;
}

const struct file_operations jpe_ops = {
    .owner          = THIS_MODULE,
    .open           = jpe_open,
    .release        = jpe_release,
    .unlocked_ioctl = jpe_ioctl,
};
