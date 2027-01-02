#include <linux/fs.h>
#include <linux/module.h>
#include <linux/of.h>
#include "cam_sysfs.h"
#include "drv_jpe_dev.h"
#include "drv_jpe_module.h"
#include "drv_venc_sys.h"
#include "hal_jpe_ios.h"
#include "mhal_jpe.h"
#include "ms_platform.h"

struct class *msys_get_sysfs_class(void);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE;

#define JPE_UT_NOT_SUPPORT(name)                                                                   \
    VEN_ERR(name " not support please enable MACRO MHAL_VENC_UT_ENABLE in sdk/mhal/chip_common/venc/config.mk or venc/Makefile\n")

static int jpe_open(struct inode *inode, struct file *file)
{
    JPE_UT_NOT_SUPPORT("jpe_open");
    return -EFAULT;
}

static int jpe_release(struct inode *inode, struct file *file)
{
    JPE_UT_NOT_SUPPORT("jpe_release");
    return -EFAULT;
}

static long int jpe_ioctl(struct file *file, unsigned int cmd, long unsigned int arg)
{
    JPE_UT_NOT_SUPPORT("jpe_ioctl");
    return -EFAULT;
}

static const struct file_operations jpe_ops = {
    .owner = THIS_MODULE,
    .open = jpe_open,
    .release = jpe_release,
    .unlocked_ioctl = jpe_ioctl,
};

int jpe_dev_init(JpeDev_t *dev)
{
    return 0;
}

int jpe_dev_deinit(void)
{
    return 0;
}

int jpe_probe(struct platform_device *pdev)
{
    struct jpe_device *jpe_dev;
    JpeIosCB_t *mios;
    JpeRegIndex_t mregs;
    int err = -EINVAL;
    dev_t dev = 0;
    bool bCdev = false;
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

    if (MHAL_JPE_CreateDevice(0, (MHAL_VENC_DEV_HANDLE *)&jpe_dev->mjpe_dev))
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
    bCdev = true;
    err = -EINVAL;

    jpe_dev->dev = CamDeviceCreate(msys_get_sysfs_class(), &pdev->dev, dev, NULL, "jpe");
    if (IS_ERR_OR_NULL(jpe_dev->dev))
    {
        CamOsPrintf(KERN_ERR "jpe device get sysfs class failed\n");
        jpe_dev->dev = NULL;
        goto ERROR_2;
    }

    mios = jpe_dev->mjpe_dev->p_asicip;
    if (!mios)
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

    mregs.i_id = 0;
    mregs.base = (void *)IO_ADDRESS(pResource->start);
    mregs.size = pResource->end - pResource->start;
    err = mios->setBank(mios, &mregs);
    if (err)
    {
        CamOsPrintf(KERN_ERR "jpe_dev set source bank failed\n");
        err = -EINVAL;
        goto ERROR_2;
    }

    JpeDevGetResourceIrq(0, (int *)&jpe_dev->mjpe_dev->irq);

    if (JpeDevClkInit(jpe_dev->mjpe_dev, 0))
    {
        CamOsPrintf(KERN_ERR "jpe_dev get source clk failed\n");
        err = -EINVAL;
        goto ERROR_2;
    }

    jpe_sys_init(jpe_dev, "jpe");
    CamOsTsemInit(&jpe_dev->jpe_sem, 0);

    CamOsPrintf(KERN_ERR "jpe driver probed\n");

    return 0;

ERROR_2:
    if (jpe_dev->dev)
    {
        CamDeviceDestroy(jpe_dev->dev->class, jpe_dev->dev->devt);
    }

    if (bCdev)
    {
        cdev_del(&jpe_dev->char_dev);
    }

    if (dev)
    {
        unregister_chrdev_region(dev, 16);
    }

    if (jpe_dev->mjpe_dev)
    {
        JpeDevClkDeinit(jpe_dev->mjpe_dev);
        MHAL_JPE_DestroyDevice(jpe_dev->mjpe_dev);
    }
    platform_set_drvdata(pdev, NULL);

ERROR_1:
    CamOsPrintf(KERN_ERR "jpe driver probe failed\n");

    return err;
}

int jpe_remove(struct platform_device *pdev)
{
    struct jpe_device *jpe_dev = platform_get_drvdata(pdev);
    dev_t dev;

    if (jpe_dev)
    {
        jpe_sys_deinit(jpe_dev, "jpe");

        if (jpe_dev->dev)
        {
            dev = jpe_dev->dev->devt;
            CamDeviceDestroy(jpe_dev->dev->class, dev);
            cdev_del(&jpe_dev->char_dev);
            unregister_chrdev_region(dev, 16);
        }

        if (jpe_dev->mjpe_dev)
        {
            JpeDevClkDeinit(jpe_dev->mjpe_dev);
            MHAL_JPE_DestroyDevice(jpe_dev->mjpe_dev);
        }

        CamOsTsemDeinit(&jpe_dev->jpe_sem);
        CamDevmKfree(&pdev->dev, jpe_dev);
    }

    CamOsPrintf(KERN_INFO "jpe driver removed\n");

    return 0;
}
