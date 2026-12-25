#include <linux/fs.h>
#include <linux/io.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "../../../impl/sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../../impl/sensor/drv/inc/sensorif/drv_sensor_os.h"
#include "../../../impl/sensor/drv/inc/sensorif/sensorif_ut.h"
#include "../../../interface/include/sensor/mi_sensor_internal.h"
#include "../common/mi_common_internal.h"

int sensor__module_init(void) __attribute__((weak));
void sensor__module_exit(void) __attribute__((weak));

static struct device_node *pstDevNode;

int SensorOfPropertyReadU32(const char *propname, u32 *out_value)
{
    if (!pstDevNode)
    {
        printk("[%s %d]ERROR: VIF pstDevNode is NULL!\n", __FUNCTION__, 57);
        return -1;
    }

    return CamofPropertyReadU32(pstDevNode, propname, out_value);
}

void *sensorif_module_get_dev(void)
{
    return pstDevNode;
}

static int _SENSORIF_MODULE_Open(struct inode *inode, struct file *fp)
{
    return 0;
}

static int _SENSORIF_MODULE_Release(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t _SENSORIF_MODULE_FRead(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t _SENSORIF_MODULE_FWrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[128];
    char *pKBuf;
    ssize_t ret = size;

    if (size >= PAGE_SIZE)
        return -EINVAL;

    pKBuf = vmalloc(size + 1);
    if (!pKBuf)
        return -ENOMEM;

    if (copy_from_user(pKBuf, buf, size) == 0)
    {
        pKBuf[size] = '\0';
        if (sscanf(pKBuf, "%127s", cmd) != 1)
            cmd[0] = '\0';
        CamOsPrintf("[%s] CMD : %s\n", __FUNCTION__, cmd);
        DrvSensorIfUt(pKBuf);
    }
    else
    {
        CamOsPrintf("[%s] copy user data failed!!!\n", __FUNCTION__);
        ret = -EFAULT;
    }

    vfree(pKBuf);

    return ret;
}

static long _SENSORIF_MODULE_Ioctl(struct file *fp, unsigned int cmd, unsigned long arg)
{
    return 0;
}

struct file_operations g_stSensorIfFOps = {
    .owner = THIS_MODULE,
    .open = _SENSORIF_MODULE_Open,
    .release = _SENSORIF_MODULE_Release,
    .read = _SENSORIF_MODULE_FRead,
    .write = _SENSORIF_MODULE_FWrite,
    .unlocked_ioctl = _SENSORIF_MODULE_Ioctl,
};

void SensorWARN_ON(void)
{
    WARN_ON(1);
}

void *SensorIoremap(u32 addr, u32 size)
{
    return ioremap(addr, size);
}

void SensorIoUnmap(void *addr)
{
    iounmap(addr);
}

typedef struct
{
    struct miscdevice stSensorIfDev;
    dev_t g_stDevNo;
    dev_t dev;
} SensorIfData_t;

int SENSORIF_MODULE_SstarSensorIfProbe(struct platform_device *pdev)
{
    SensorIfData_t *pdata;
    struct miscdevice *pSensorIfDev;
    int ret;

    pstDevNode = pdev->dev.of_node;

    DRV_SENSOR_IF_InitRxPadAttr();
    if (DRV_SENSOR_IF_RegBankAddrMap() != 0)
        return -ENOMEM;

    pdata = CamOsMemAlloc(sizeof(SensorIfData_t));
    if (!pdata)
    {
        ret = -ENOMEM;
        goto err_unmap;
    }

    CamOsMemset(pdata, 0, sizeof(SensorIfData_t));
    pdev->dev.platform_data = pdata;

    pSensorIfDev = &pdata->stSensorIfDev;
    pSensorIfDev->minor = MISC_DYNAMIC_MINOR;
    pSensorIfDev->name = "sensorif";
    pSensorIfDev->fops = &g_stSensorIfFOps;
    pSensorIfDev->parent = &pdev->dev;

    DRV_SENSOR_IF_CtxInit();
    DRV_SENSOR_IF_InitCommon();
    DRV_SENSOR_IF_Dev2SnrPadCtxInit();

    ret = misc_register(pSensorIfDev);
    if (ret)
        goto err_deinit;

    return 0;

err_deinit:
    DRV_SENSOR_IF_DeinitCommon();
    pdev->dev.platform_data = NULL;
    CamOsMemRelease(pdata);
err_unmap:
    DRV_SENSOR_IF_RegBankAddrUnmap();
    return ret;
}

int SENSORIF_MODULE_SstarSensorIfRemove(struct platform_device *pdev)
{
    SensorIfData_t *pdata = dev_get_platdata(&pdev->dev);
    struct miscdevice *pSensorIfDev = &pdata->stSensorIfDev;

    misc_deregister(pSensorIfDev);
    DRV_SENSOR_IF_DeinitCommon();
    DRV_SENSOR_IF_RegBankAddrUnmap();
    pdev->dev.platform_data = NULL;
    CamOsMemRelease(pdata);

    return 0;
}

int SENSORIF_MODULE_SstarSensorIfResume(struct platform_device *pdev)
{
    DRV_SENSOR_IF_RegBankAddrMap();

    return 0;
}

static const struct of_device_id G_ST_SSTAR_SENSOR_IF_MATCH[] = {
    {.compatible = "sstar,sensorif"},
    {},
};

static struct platform_driver g_stSstarSensorIfDriver = {
    .probe = SENSORIF_MODULE_SstarSensorIfProbe,
    .remove = SENSORIF_MODULE_SstarSensorIfRemove,
    .resume = SENSORIF_MODULE_SstarSensorIfResume,
    .driver =
        {
            .name = "sstar,sensorif",
            .of_match_table = G_ST_SSTAR_SENSOR_IF_MATCH,
        },
};

int DRV_SENSORIF_MODULE_Init(void)
{
    return CamPlatformDriverRegister(&g_stSstarSensorIfDriver);
}

void DRV_SENSORIF_MODULE_Deinit(void)
{
    CamPlatformDriverUnregister(&g_stSstarSensorIfDriver);
}

MI_MODULE_DEFINE(sensor, sensor__module_init, sensor__module_exit);
