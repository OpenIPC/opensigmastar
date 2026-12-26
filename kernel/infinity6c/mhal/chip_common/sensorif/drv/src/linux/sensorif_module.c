#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/slab.h>
#include <linux/of.h>

#include "../../../../../../driver/SensorDriver/drv/pub/drv_ms_cus_sensor.h"
#include "../../pub/drv_sensor_if.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "ms_msys.h"
#include "../../../hal/infinity6c/inc/hal_sensor_if.h"
#include "../../inc/sensorif_ut.h"

static inline int _SensorIfOpen(struct inode *inode, struct file *fp);
static int _SensorIfRelease(struct inode *inode, struct file *fp);
static ssize_t _SensorIfFRead(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t _SensorIfFWrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long int _SensorIfIoctl(struct file *fp, unsigned int cmd, long unsigned int arg);
static int _SstarSensorIfProbe(struct platform_device *pdev);
static int _SstarSensorIfRemove(struct platform_device *pdev);
int SstarSensorIfInitDriver(void);
void SstarSensorIfExitDriver(void);

static const struct of_device_id g_stSstarSensorIfMatch[] = {
    {.compatible = "sstar,sensorif"},
    {},
};

static struct platform_driver g_stSstarSensorIfDriver = {
    .probe = _SstarSensorIfProbe,
    .remove = _SstarSensorIfRemove,
    .driver =
        {
            .name = "sstar,sensorif",
            .of_match_table = of_match_ptr(g_stSstarSensorIfMatch),
        },
};

struct file_operations g_stSensorIfFOps = {
    .owner = THIS_MODULE,
    .open = _SensorIfOpen,
    .release = _SensorIfRelease,
    .read = _SensorIfFRead,
    .write = _SensorIfFWrite,
    .unlocked_ioctl = _SensorIfIoctl,
};

static inline int _SensorIfOpen(struct inode *inode, struct file *fp)
{
    return 0;
}

static int _SensorIfRelease(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t _SensorIfFRead(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t _SensorIfFWrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[128];
    char *pKBuf = vmalloc(size + 1);

    if (!pKBuf)
        return -ENOMEM;

    if (copy_from_user(pKBuf, buf, size) == 0)
    {
        pKBuf[size] = '\0';
        sscanf(pKBuf, "%127s", cmd);
        DrvSensorIfUt(pKBuf);
    }

    vfree(pKBuf);

    return size;
}

static long int _SensorIfIoctl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    int ret = 0;

    return ret;
}

static ssize_t _SensorInfoStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return count;
}

static ssize_t _SensorInfoShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;

    return str - buf;
}

DEVICE_ATTR(info, 0644, _SensorInfoShow, _SensorInfoStore);

typedef struct
{
    struct miscdevice stSensorIfDev;
    struct device *pstSysFsDev;
    dev_t g_stDevNo;
    dev_t dev;
} SensorIfData_t;

static int _SstarSensorIfProbe(struct platform_device *pdev)
{
    SensorIfData_t *pdata;
    struct miscdevice *pSensorIfDev;
    int proval;
    char aBufName[48];
    u32 nSnrCnt;
    char strBusType[6][8] = {"paral", "mipi", "bt601", "bt656", "bt1120", "lvds"};
    u32 uBusType;

    pdata = CamOsMemAlloc(sizeof(SensorIfData_t));
    memset(pdata, 0, sizeof(SensorIfData_t));
    pdev->dev.platform_data = pdata;

    pSensorIfDev = &pdata->stSensorIfDev;
    pSensorIfDev->minor = MISC_DYNAMIC_MINOR;
    pSensorIfDev->name = "sensorif";
    pSensorIfDev->fops = &g_stSensorIfFOps;
    pSensorIfDev->parent = &pdev->dev;
    misc_register(pSensorIfDev);

    for (uBusType = 0; uBusType < 6; uBusType++)
    {
        for (nSnrCnt = 0; nSnrCnt < 3; nSnrCnt++)
        {
            CamOsSnprintf(aBufName, sizeof(aBufName), "sensorif_%s_grp%d_i2c", strBusType[uBusType], nSnrCnt);
            if (CamofPropertyReadU32(pdev->dev.of_node, aBufName, &proval) == 0)
                HalSensorSetI2CMaster(nSnrCnt, uBusType, proval, 4);
        }
    }

    if (alloc_chrdev_region(&pdata->g_stDevNo, 0, 1, "sensorif0") == 0)
    {
        int s32Major = MAJOR(pdata->g_stDevNo);

        pdata->dev = MKDEV(s32Major, 0);
        pdata->pstSysFsDev = CamDeviceCreate(msys_get_sysfs_class(), NULL, pdata->dev, NULL, "sensorif0");
    }

    CamDeviceCreateFile(pdata->pstSysFsDev, &dev_attr_info);

    DrvSensorCtxInit();
    DrvSensorifInitCommon();
    DrvSensorSkipframeInit();

    return 0;
}

extern void WritePWMRelease(void);

static int _SstarSensorIfRemove(struct platform_device *pdev)
{
    SensorIfData_t *pdata = dev_get_platdata(&pdev->dev);
    struct miscdevice *pSensorIfDev = &pdata->stSensorIfDev;

    CamDeviceRemoveFile(pdata->pstSysFsDev, &dev_attr_info);
    CamDeviceDestroy(msys_get_sysfs_class(), pdata->dev);
    unregister_chrdev_region(pdata->g_stDevNo, 1);

    DrvSensorifDeinitCommon();
    WritePWMRelease();

    misc_deregister(pSensorIfDev);
    kfree(pdata);

    return 0;
}

int __init SstarSensorIfInitDriver(void)
{
    return CamPlatformDriverRegister(&g_stSstarSensorIfDriver);
}

void __exit SstarSensorIfExitDriver(void)
{
    CamPlatformDriverUnregister(&g_stSstarSensorIfDriver);
}
