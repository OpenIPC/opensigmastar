#include <linux/device.h>
#include "../../inc/linux/drv_mipitx_csi_os.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "../../pub/mhal_mipitx_csi.h"

#define DRV_MIPITX_CSI_SYSFS_ARGV_NUM 100

extern unsigned char      gu8MipiTxCsiBufThd;
extern short unsigned int gu16MipiTxCsiBcSel;
extern short unsigned int gu16MipiTxCsiTransInterval_1;
extern short unsigned int gu16MipiTxCsiTransInterval_2;

static ssize_t check_dbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_dbgmg_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_thd_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_thd_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_interval_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_interval_show(struct device *dev, struct device_attribute *attr, char *buf);
void           DrvMipiTxCsiSysfsInit(void *device);

u32 gu32DbgMgLevel;

static ssize_t check_dbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DrvMipiTxCsiOsStrConfig_t stStrCfg;
        u8 **                     ppArgv = DrvMipiTxCsiOsMemalloc(sizeof(u8 *) * DRV_MIPITX_CSI_SYSFS_ARGV_NUM, 0);

        stStrCfg.argv = ppArgv;

        DrvMipiTxCsiOsSplitString((u8 *)buf, &stStrCfg);

        DrvMipiTxCsiOsStrToL(stStrCfg.argv[0], 16, &gu32DbgMgLevel);

        MhalMipiTxCsiSetDebugLevel((void *)&gu32DbgMgLevel);

        DrvMipiTxCsiOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_dbgmg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str,
                         "======================== MIPITX Debug Message Level ========================\n");
    str += CamOsSnprintf(str, end - str, "DbgLvl: 0x%08lx\n", gu32DbgMgLevel);
    str += CamOsSnprintf(str, end - str, "  NONE:   0x00000000\n");
    str += CamOsSnprintf(str, end - str, "   DRV:   0x00000001\n");
    str += CamOsSnprintf(str, end - str, "   HAL:   0x00000002\n");
    str += CamOsSnprintf(str, end - str, "MODULE:   0x00000004\n");
    str += CamOsSnprintf(str, end - str, "  MHAL:   0x00000008\n");
    str += CamOsSnprintf(str, end - str, "   IRQ:   0x00000010\n");

    return (str - buf);
}

static DEVICE_ATTR(dbgmg, 0644, check_dbgmg_show, check_dbgmg_store);

static ssize_t check_thd_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    u32 u32BcSel  = 0;
    u32 u32BufThd = 0;

    if (NULL != buf)
    {
        DrvMipiTxCsiOsStrConfig_t stStrCfg;
        u8 **                     ppArgv = DrvMipiTxCsiOsMemalloc(sizeof(u8 *) * DRV_MIPITX_CSI_SYSFS_ARGV_NUM, 0);

        stStrCfg.argv = ppArgv;

        DrvMipiTxCsiOsSplitString((u8 *)buf, &stStrCfg);

        DrvMipiTxCsiOsStrToL(stStrCfg.argv[0], 10, &u32BcSel);
        DrvMipiTxCsiOsStrToL(stStrCfg.argv[1], 16, &u32BufThd);

        gu16MipiTxCsiBcSel = u32BcSel;
        gu8MipiTxCsiBufThd = u32BufThd;

        DrvMipiTxCsiOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_thd_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "BC: %d, Thd: 0x%x\n", gu16MipiTxCsiBcSel, gu8MipiTxCsiBufThd);

    return (str - buf);
}

static DEVICE_ATTR(thd, 0644, check_thd_show, check_thd_store);

static ssize_t check_interval_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    u32 u32TransInterval_1 = 0;
    u32 u32TransInterval_2 = 0;

    if (NULL != buf)
    {
        DrvMipiTxCsiOsStrConfig_t stStrCfg;
        u8 **                     ppArgv = DrvMipiTxCsiOsMemalloc(sizeof(u8 *) * DRV_MIPITX_CSI_SYSFS_ARGV_NUM, 0);

        stStrCfg.argv = ppArgv;

        DrvMipiTxCsiOsSplitString((u8 *)buf, &stStrCfg);

        DrvMipiTxCsiOsStrToL(stStrCfg.argv[0], 16, &u32TransInterval_1);
        DrvMipiTxCsiOsStrToL(stStrCfg.argv[1], 16, &u32TransInterval_2);

        gu16MipiTxCsiTransInterval_1 = u32TransInterval_1;
        gu16MipiTxCsiTransInterval_2 = u32TransInterval_2;

        DrvMipiTxCsiOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_interval_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "Interval_1: 0x%x, Interval_2: 0x%x\n", gu16MipiTxCsiTransInterval_1,
                         gu16MipiTxCsiTransInterval_2);

    return (str - buf);
}

static DEVICE_ATTR(interval, 0644, check_interval_show, check_interval_store);

void DrvMipiTxCsiSysfsInit(void *device)
{
    CamDeviceCreateFile(device, &dev_attr_dbgmg);
    CamDeviceCreateFile(device, &dev_attr_thd);
    CamDeviceCreateFile(device, &dev_attr_interval);
}
