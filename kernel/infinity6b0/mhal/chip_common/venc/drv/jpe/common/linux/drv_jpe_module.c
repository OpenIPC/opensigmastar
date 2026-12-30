#include <linux/fs.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/ioport.h>
#include "../../../../../../include/common/mhal_common.h"
#include "../../../pub/mhal_venc.h"
#include "cam_os_wrapper.h"
#include "../../../../hal/i6b0/common/inc/mhve_def.h"
#include "../../../common/inc/drv_codec_module.h"
#include "../../../../hal/i6b0/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../sstar_v2/inc/drv_jpe_ctx.h"
#include "../../sstar_v2/inc/drv_jpe_dev.h"
#include "../inc/drv_jpe_module.h"
#include "../../../pub/mhal_jpe.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../../hal/i6b0/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "cam_sysfs.h"
#include "ms_platform.h"

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

static inline int jpe_open(struct inode *inode, struct file *file);
static inline int jpe_release(struct inode *inode, struct file *file);
static inline long int jpe_ioctl(struct file *file, unsigned int cmd, long unsigned int arg);
int jpe_dev_init(JpeDev_t *dev);
int jpe_dev_deinit(JpeDev_t *dev);
int jpe_probe(struct platform_device *pdev);
int jpe_remove(struct platform_device *pdev);

struct class *msys_get_sysfs_class(void);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

unsigned int jpe_clock = 0x1C9C3800;

static const struct file_operations jpe_ops = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, jpe_ioctl, NULL, NULL, jpe_open, NULL, jpe_release};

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

int jpe_dev_init(JpeDev_t *dev)
{
    int iVar1;

    iVar1 = JpeDevClkInit(dev,0,jpe_clock);
    if ((iVar1 != 0) && (-1 < ven_log_filters[3].log_level))
    {
        CamOsPrintf("[ven-e][%s] jpe_dev get source clk failed!\n",ven_log_filters[3].tag_str);
    }
    return 0;
}

int jpe_dev_deinit(JpeDev_t *dev)
{
    JpeDevClkDeinit(dev);

    return 0;
}

int jpe_probe(struct platform_device *pdev)
{
    struct jpe_device *jpe_dev;
    JpeIosCB_t *pJpeIosCB;
    JpeRegIndex_t mregs;
    int err = -EINVAL;
    int ret;
    dev_t dev = 0;
    struct resource *pResource;

    if (!of_device_is_available(pdev->dev.of_node))
    {
        CamOsPrintf(KERN_ERR "jpe hardware device is unavailable\n");
        return -ENODEV;
    }

    jpe_dev = CamDevmKmalloc(&pdev->dev, sizeof(struct jpe_device), GFP_KERNEL | __GFP_ZERO);
    if (!jpe_dev)
    {
        CamOsPrintf(KERN_ERR "alloc mem for jpe device failed\n");
        err = -ENOMEM;
        goto ERROR_1;
    }

    memset(jpe_dev, 0, sizeof(struct jpe_device));

    ret = MHAL_JPE_CreateDevice(0, (MHAL_VENC_DEV_HANDLE *)&jpe_dev->pJpeDev);
    if (ret)
    {
        CamOsPrintf(KERN_ERR "create jpe device failed\n");
        goto ERROR_2;
    }

    platform_set_drvdata(pdev, jpe_dev);

    cdev_init(&jpe_dev->char_dev, &jpe_ops);
    jpe_dev->char_dev.owner = THIS_MODULE;
    jpe_dev->char_dev.kobj.parent = &pdev->dev.kobj;

    err = alloc_chrdev_region(&dev, 0, 16, "jpe");
    if (err < 0)
    {
        CamOsPrintf(KERN_ERR "jpe device alloc chrdev region failed\n");
        goto ERROR_2;
    }

    err = cdev_add(&jpe_dev->char_dev, dev, 1);
    if (err < 0)
    {
        CamOsPrintf(KERN_ERR "jpe device add chrdev failed\n");
        goto ERROR_2;
    }

    jpe_dev->dev = CamDeviceCreate(msys_get_sysfs_class(), &pdev->dev, dev, NULL, "jpe");
    if (!jpe_dev->dev)
    {
        CamOsPrintf(KERN_ERR "jpe device get sysfs class failed\n");
        goto ERROR_2;
    }

    pJpeIosCB = jpe_dev->pJpeDev->pJpeIosCB;
    if (!pJpeIosCB)
    {
        CamOsPrintf(KERN_ERR "no ios in jpe_dev\n");
        goto ERROR_2;
    }

    pResource = CamPlatformGetResource(pdev, IORESOURCE_MEM, 0);
    if (!pResource)
    {
        CamOsPrintf(KERN_ERR "jpe_dev get source bank failed\n");
        goto ERROR_2;
    }

    mregs.i_id = ret;
    mregs.base = (void *)IO_ADDRESS(pResource->start);
    mregs.size = pResource->end - pResource->start;
    err = pJpeIosCB->setBank(pJpeIosCB, &mregs);
    if (err)
    {
        CamOsPrintf(KERN_ERR "jpe_dev set source bank failed\n");
        goto ERROR_2;
    }

    JpeDevGetResourceIrq(0, &jpe_dev->pJpeDev->uIrqNum);

    jpe_sys_init(jpe_dev, "jpe");
    CamOsTsemInit(&jpe_dev->jpe_sem, 0);

    CamOsPrintf(KERN_ERR "jpe driver probed\n");

    return 0;

ERROR_2:
    if (jpe_dev->dev)
    {
        CamDeviceDestroy(jpe_dev->dev->class, jpe_dev->dev->devt);
    }

    cdev_del(&jpe_dev->char_dev);

    if (dev)
    {
        unregister_chrdev_region(dev, 16);
    }

    if (jpe_dev->pJpeDev)
    {
        MHAL_JPE_DestroyDevice(jpe_dev->pJpeDev);
    }

ERROR_1:
    CamOsPrintf(KERN_ERR "jpe driver probe failed\n");

    return err;
}

int jpe_remove(struct platform_device *pdev)
{
    struct jpe_device *jpe_dev = platform_get_drvdata(pdev);

    if (jpe_dev)
    {
        if (jpe_dev->dev)
        {
            CamDeviceDestroy(jpe_dev->dev->class, jpe_dev->dev->devt);
            if (jpe_dev->dev->devt)
            {
                unregister_chrdev_region(jpe_dev->dev->devt, 16);
            }
        }

        cdev_del(&jpe_dev->char_dev);

        if (jpe_dev->pJpeDev)
        {
            MHAL_JPE_DestroyDevice(jpe_dev->pJpeDev);
        }

        CamOsTsemDeinit(&jpe_dev->jpe_sem);
        jpe_sys_deinit(jpe_dev, "jpe");
        CamDevmKfree(&pdev->dev, jpe_dev);
    }

    CamOsPrintf(KERN_INFO "jpe driver removed\n");

    return 0;
}
