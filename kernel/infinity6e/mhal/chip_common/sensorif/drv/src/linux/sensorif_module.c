#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/slab.h>
#include <linux/of.h>
#include "../../../../../sensordriver/sensor_i2c_api.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/sensorif/mhal_sensorif_datatype.h"
#include "../../pub/drv_sensor_io.h"
#include "../../inc/sensorif_log.h"
#include "../../pub/drv_sensor_if.h"
#include "cam_os_wrapper.h"
#include "../../../hal/infinity6e/inc/hal_sensor_if.h"
#include "../../../../../include/sensorif/mhal_sensorif.h"
#include "../../inc/sensorif_ut.h"
#include "cam_sysfs.h"
#include "ms_msys.h"

#define IOCTL_SENSOR_MAGIC 'S'

#define IOCTL_SENSOR_GET_INFO         _IOW(IOCTL_SENSOR_MAGIC, 0x01, SensorIoCmd_u)
#define IOCTL_SENSOR_GET_PLANE_INFO   _IOW(IOCTL_SENSOR_MAGIC, 0x02, SensorIoCmd_u)
#define IOCTL_SENSOR_SET_PLANE_MODE   _IOW(IOCTL_SENSOR_MAGIC, 0x30, SensorIoCmd_u)
#define IOCTL_SENSOR_RUN_INIT_SNRID   _IOW(IOCTL_SENSOR_MAGIC, 0x60, SensorIoCmd_u)
#define IOCTL_SENSOR_SET_GAIN         _IOW(IOCTL_SENSOR_MAGIC, 0x70, SensorIoCmd_u)
#define IOCTL_SENSORT_NOTIFY          _IOW(IOCTL_SENSOR_MAGIC, 0x71, SensorIoCmd_u)
#define IOCTL_SENSOR_SET_FPS          _IOW(IOCTL_SENSOR_MAGIC, 0x72, SensorIoCmd_u)
#define IOCTL_SENSOR_GET_FPS          _IOW(IOCTL_SENSOR_MAGIC, 0x73, SensorIoCmd_u)
#define IOCTL_SENSOR_GET_SENSOR_ID    _IOW(IOCTL_SENSOR_MAGIC, 0x74, SensorIoCmd_u)
#define IOCTL_SENSOR_QUERY_RES_NUM    _IOW(IOCTL_SENSOR_MAGIC, 0x75, SensorIoCmd_u)
#define IOCTL_SENSOR_SET_RES          _IOW(IOCTL_SENSOR_MAGIC, 0x76, SensorIoCmd_u)
#define IOCTL_SENSOR_GET_RES          _IOW(IOCTL_SENSOR_MAGIC, 0x77, SensorIoCmd_u)
#define IOCTL_SENSOR_GET_CUR_RES      _IOW(IOCTL_SENSOR_MAGIC, 0x78, SensorIoCmd_u)
#define IOCTL_SENSOR_SET_MIRROR_FLIP  _IOW(IOCTL_SENSOR_MAGIC, 0x79, SensorIoCmd_u)
#define IOCTL_SENSOR_TEST             _IOW(IOCTL_SENSOR_MAGIC, 0x90, SensorIoCmd_u)
#define IOCTL_SENSOR_I2C_WRITE        _IOW(IOCTL_SENSOR_MAGIC, 0x91, SensorIoCmd_u)
#define IOCTL_SENSOR_I2C_READ         _IOW(IOCTL_SENSOR_MAGIC, 0x92, SensorIoCmd_u)

s32 WriteRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 value, ISP_I2C_FMT fmt);
s32 ReadRegisterPair(u16 nr, u16 slaveAddr, u16 reg, u16 *val, ISP_I2C_FMT fmt);

static int sensorif_open(struct inode *inode, struct file *fp);
static int sensorif_release(struct inode *inode, struct file *fp);
static ssize_t sensorif_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t sensorif_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long int sensorif_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg);
static ssize_t sensor_info_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
static ssize_t sensor_info_show(struct device *dev, struct device_attribute *attr, char *buf);
static int mstar_sensorif_probe(struct platform_device *pdev);
static int mstar_sensorif_remove(struct platform_device *pdev);
int mstar_sensorif_init_driver(void);
void mstar_sensorif_exit_driver(void);

static const const struct of_device_id mstar_sensorif_of_match[2] = {{"", "", "sstar,sensorif"}};

static struct platform_driver mstar_sensorif_driver = {
    .probe = mstar_sensorif_probe,
    .remove = mstar_sensorif_remove,
    .driver =
        {
            .name = "sstar,sensorif",
            .of_match_table = of_match_ptr(mstar_sensorif_of_match),
        },
};

struct file_operations sensorif_fops = {
    .open = sensorif_open,
    .release = sensorif_release,
    .read = sensorif_fread,
    .write = sensorif_fwrite,
    .unlocked_ioctl = sensorif_ioctl,
};

static int sensorif_open(struct inode *inode, struct file *fp)
{
    return 0;
}

static int sensorif_release(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t sensorif_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t sensorif_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[32] = "";
    char *k_buf;

    k_buf = vzalloc(size + 1);
    if (!k_buf)
        return -ENOMEM;
    if (copy_from_user(k_buf, buf, size) != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_ERR, "[%s] copy user data failed!!!\n", __FUNCTION__);
    }
    else
    {
        sscanf(k_buf, "%31s", cmd);
        SNRIF_DMSG(SNRIF_LOG_ERR, "[%s] CMD : %s\n", __FUNCTION__, cmd);
        DrvSensorIfUt(k_buf);
    }
    if (k_buf)
        vfree(k_buf);
    return size;
}

static long int sensorif_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    int ret = 0;
    SensorIoCmd_u uSensorCmd;

    if (_IOC_TYPE(cmd) != IOCTL_SENSOR_MAGIC)
        return -ENOTTY;

    switch (cmd)
    {
    case IOCTL_SENSOR_GET_INFO:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_GET_INFO\n");

        ret = MHal_SNR_GetInfo(uSensorCmd.SensorIoInfo_t.nSNRPadID, &uSensorCmd.SensorIoInfo_t.tSensorInfo);
        if (ret == -1)
            return -EFAULT;

        if (copy_to_user((void __user *)arg, &uSensorCmd, sizeof(uSensorCmd)))
            return -EFAULT;
        break;
    case IOCTL_SENSOR_GET_PLANE_INFO:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_GET_PLANE_INFO\n");

        ret = MHal_SNR_GetPlaneInfo(uSensorCmd.SensorIoPlaneInfo_t.nSNRPadID, uSensorCmd.SensorIoPlaneInfo_t.nPlaneID,
                                    &uSensorCmd.SensorIoPlaneInfo_t.tSensorPlaneInfo);
        if (ret == -1)
            return -EFAULT;

        if (copy_to_user((void __user *)arg, &uSensorCmd, sizeof(uSensorCmd)))
            return -EFAULT;
        break;
    case IOCTL_SENSOR_SET_PLANE_MODE:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_SET_PLANE_MODE\n");

        ret = MHal_SNR_SetPlaneMode(uSensorCmd.SensorIoSetPlaneMode_t.nSNRPadID, uSensorCmd.SensorIoSetPlaneMode_t.nPlaneMode);
        if (ret == -1)
            return -EFAULT;
        break;
    case IOCTL_SENSOR_RUN_INIT_SNRID:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_RUN_INIT_SNRID\n");

        ret = MHal_SNR_SensorEnable(uSensorCmd.SensorIoSimple_t.nID);
        if (ret == -1)
            return -EFAULT;
        break;
    case IOCTL_SENSOR_TEST:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        ret = DrvSensorTest();
        break;
    case IOCTL_SENSOR_SET_GAIN:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        DrvSensorSetGain(uSensorCmd.SensorIoSetGain_t.nChn, uSensorCmd.SensorIoSetGain_t.nGain);
        ret = DrvSensorAeNotify(uSensorCmd.SensorIoSetGain_t.nChn, SENSOR_FRAME_ACTIVE);
        break;
    case IOCTL_SENSORT_NOTIFY:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSORT_NOTIFY\n");

        ret = DrvSensorAeNotify(uSensorCmd.SensorIoSimple_t.nID, uSensorCmd.SensorIoSimple_t.nValue);
        if (ret == -1)
            return -EFAULT;
        break;
    case IOCTL_SENSOR_SET_FPS:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_SET_FPS\n");

        ret = MHal_SNR_SetFPS(uSensorCmd.SensorIoSimple_t.nID, uSensorCmd.SensorIoSimple_t.nValue);
        if (ret == -1)
            return -EFAULT;
        break;
    case IOCTL_SENSOR_GET_FPS:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_GET_FPS\n");

        ret = MHal_SNR_GetFPS(uSensorCmd.SensorIoSimple_t.nID, &uSensorCmd.SensorIoSimple_t.nValue);
        if (ret == -1)
            return -EFAULT;

        if (copy_to_user((void __user *)arg, &uSensorCmd, sizeof(uSensorCmd)))
            return -EFAULT;
        break;
    case IOCTL_SENSOR_GET_SENSOR_ID:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_GET_SENSOR_ID\n");

        ret = DrvSensorGetID(uSensorCmd.SensorIoSimple_t.nID, &uSensorCmd.SensorIoSimple_t.nValue);
        if (ret == -1)
            return -EFAULT;

        if (copy_to_user((void __user *)arg, &uSensorCmd, sizeof(uSensorCmd)))
            return -EFAULT;
        break;
    case IOCTL_SENSOR_SET_RES:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_SET_RES\n");

        ret = MHal_SNR_SetRes(uSensorCmd.SensorIoSimple_t.nID, uSensorCmd.SensorIoSimple_t.nValue);
        if (ret == -1)
            return -EFAULT;
        break;
    case IOCTL_SENSOR_QUERY_RES_NUM:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_QUERY_RES_NUM\n");

        ret = MHal_SNR_QueryResCount(uSensorCmd.SensorIoSimple_t.nID, &uSensorCmd.SensorIoSimple_t.nValue);
        if (ret == -1)
            return -EFAULT;

        if (copy_to_user((void __user *)arg, &uSensorCmd, sizeof(uSensorCmd)))
            return -EFAULT;
        break;
    case IOCTL_SENSOR_GET_RES:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_GET_RES\n");

        ret = MHal_SNR_GetRes(uSensorCmd.SensorIoGetRes_t.nSNRPadID, uSensorCmd.SensorIoGetRes_t.nResIdx,
                              &uSensorCmd.SensorIoGetRes_t.tRes);
        if (ret == -1)
            return -EFAULT;

        if (copy_to_user((void __user *)arg, &uSensorCmd, sizeof(uSensorCmd)))
            return -EFAULT;
        break;
    case IOCTL_SENSOR_GET_CUR_RES:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_GET_CUR_RES\n");

        ret = MHal_SNR_GetCurRes(uSensorCmd.SensorIoGetRes_t.nSNRPadID, (MS_U8 *)&uSensorCmd.SensorIoGetRes_t.nResIdx,
                                 &uSensorCmd.SensorIoGetRes_t.tRes);
        if (ret == -1)
            return -EFAULT;

        if (copy_to_user((void __user *)arg, &uSensorCmd, sizeof(uSensorCmd)))
            return -EFAULT;
        break;
    case IOCTL_SENSOR_SET_MIRROR_FLIP:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        SNRIF_DMSG(SNRIF_LOG_WRN, "IOCTL_SENSOR_SET_MIRROR_FLIP\n");

        ret = MHal_SNR_SetOrien(uSensorCmd.SensorIoSimple_t.nID, uSensorCmd.SensorIoSimple_t.nValue,
                                uSensorCmd.SensorIoSimple_t.nValue1);
        if (ret == -1)
            return -EFAULT;
        break;
    case IOCTL_SENSOR_I2C_WRITE:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        ret = WriteRegisterPair(uSensorCmd.SensorIoI2CRW_t.nr, uSensorCmd.SensorIoI2CRW_t.slaveAddr,
                                uSensorCmd.SensorIoI2CRW_t.reg, uSensorCmd.SensorIoI2CRW_t.value,
                                uSensorCmd.SensorIoI2CRW_t.fmt);
        if (ret == -1)
            return -EFAULT;
        if (ret == -2)
            return -ENODEV;
        break;
    case IOCTL_SENSOR_I2C_READ:
        memset(&uSensorCmd, 0, sizeof(uSensorCmd));
        if (copy_from_user(&uSensorCmd, (void __user *)arg, sizeof(uSensorCmd)))
            return -EFAULT;

        ret = ReadRegisterPair(uSensorCmd.SensorIoI2CRW_t.nr, uSensorCmd.SensorIoI2CRW_t.slaveAddr,
                               uSensorCmd.SensorIoI2CRW_t.reg, &uSensorCmd.SensorIoI2CRW_t.value,
                               uSensorCmd.SensorIoI2CRW_t.fmt);
        if (ret == -1)
            return -EFAULT;
        if (ret == -2)
            return -ENODEV;

        if (copy_to_user((void __user *)arg, &uSensorCmd, sizeof(uSensorCmd)))
            return -EFAULT;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "Invalid ioctl command\n");
        break;
    }

    return ret;
}

static ssize_t sensor_info_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    return count;
}

static ssize_t sensor_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += DrvSensorShowInfo(str, end - str);

    return (str - buf);
}

DEVICE_ATTR(info, 0644, sensor_info_show, sensor_info_store);

typedef struct
{
    struct miscdevice sensorif_dev;
    struct device *sysfs_dev;
    dev_t dev_no;
    dev_t dev;
} sensorif_data;

static int mstar_sensorif_probe(struct platform_device *pdev)
{
    u32 *__s;
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    u32 nGroup;
    u32 local_40;
    char BufName[32];

    __s = (u32 *)CamOsMemAlloc(0x34);
    if (__s == NULL)
        return -ENOMEM;
    memset(__s,0,0x34);
    (pdev->dev).platform_data = __s;
    uVar1 = SNRIFLogGetEn();
    if (uVar1 & 0x8)
    {
        CamOsPrintf("sensorif probe\n");
    }
    *__s = 0xff;
    nGroup = 0;
    __s[1] = "sensorif";
    __s[2] = &sensorif_fops;
    __s[5] = &pdev->dev;
    misc_register((struct miscdevice *)__s);
    do
    {
        sprintf(BufName,"sensorif_grp%d_i2c",nGroup);
        iVar2 = CamofPropertyReadU32((pdev->dev).of_node,BufName,&local_40);
        if (iVar2 == 0)
        {
            uVar1 = SNRIFLogGetEn();
            if (uVar1 & 0x8)
            {
                CamOsPrintf("%s:%d\n",BufName,local_40);
            }
            HalSensorSetI2CMaster(nGroup,local_40);
        }
        nGroup = nGroup + 1;
    } while (nGroup != 3);
    DrvSensorifInitCommon();
    iVar2 = alloc_chrdev_region(__s + 0xb,0,1,"sensorif0");
    if (iVar2 == 0)
    {
        __s[0xc] = __s[0xb] & 0xfff00000;
        uVar3 = msys_get_sysfs_class();
        uVar3 = CamDeviceCreate(uVar3,0,__s[0xc],0,"sensorif0");
        __s[10] = uVar3;
    }
    CamDeviceCreateFile(__s[10],&dev_attr_info);
    DrvSensorCtxInit();
    DrvSensorSkipframeInit();
    return 0;
}

static int mstar_sensorif_remove(struct platform_device *pdev)
{
    sensorif_data *pdata = dev_get_platdata(&pdev->dev);
    struct miscdevice *sensorif_dev = &pdata->sensorif_dev;

    CamDeviceRemoveFile(pdata->sysfs_dev, &dev_attr_info);
    CamDeviceDestroy(msys_get_sysfs_class(), pdata->dev);
    unregister_chrdev_region(pdata->dev_no, 1);
    DrvSensorifDeinitCommon();
    misc_deregister(sensorif_dev);
    kfree(pdata);
    return 0;
}

int mstar_sensorif_init_driver(void)
{
    return CamPlatformDriverRegister(&mstar_sensorif_driver);
}

void mstar_sensorif_exit_driver(void)
{
    CamPlatformDriverUnregister(&mstar_sensorif_driver);
}

module_init(mstar_sensorif_init_driver);
module_exit(mstar_sensorif_exit_driver);
