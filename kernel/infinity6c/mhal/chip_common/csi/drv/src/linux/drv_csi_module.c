#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/wait.h>
#include <linux/spinlock.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../pub/drv_csi.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_csi2_mac_2lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_csi2_mac_4lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_ana_2lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_ana_4lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_dig_2lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_dig_4lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_csi2_mipi0.h"
#include "../../../hal/infinity6c/pub/hal_csi.h"
#include "../../pub/mdrv_csi_io.h"
#include "../../inc/csi_log.h"
#include "cam_os_wrapper.h"
#include "../../inc/drv_csi_isr.h"

#define CSI_LOG_ERR (0x2)
#define CSI_ERR(fmt, args...)             \
    do                                    \
    {                                     \
        if (CsiLogGetEn() & CSI_LOG_ERR)  \
            CamOsPrintf(fmt, ##args);     \
    } while (0)

#define CSI_IOCTL_MAGIC             'C'
#define IOCTL_CSI_SET_CLK           _IOW(CSI_IOCTL_MAGIC, 0x1, CSI_CMD_st)
#define IOCTL_CSI_SET_LANE          _IOW(CSI_IOCTL_MAGIC, 0x2, CSI_CMD_st)
#define IOCTL_CSI_SET_VC0HSMODE     _IOW(CSI_IOCTL_MAGIC, 0x3, CSI_CMD_st)
#define IOCTL_CSI_SET_LONG_PKT      _IOW(CSI_IOCTL_MAGIC, 0x4, CSI_CMD_st)
#define IOCTL_CSI_SET_CLK_DATA_SKIP _IOW(CSI_IOCTL_MAGIC, 0x5, CSI_CMD_st)
#define IOCTL_CSI_SET_HDR_MODE      _IOW(CSI_IOCTL_MAGIC, 0x6, CSI_CMD_st)

extern void DrvCsiUt(const char *pCmdStr);

typedef struct
{
    u64 count;
    spinlock_t lock;
    u8 frame_end;
    u8 frame_start;
    u32 fs_int_count;
    u32 vc0_int_count;
    wait_queue_head_t *p_wq_fe;
    wait_queue_head_t *p_wq_fs;
    void *reg_base;
    void *hal_handle;
    struct device *pstSysFsDev;
    struct miscdevice csi_dev;
    int irq[3];
} CsiDevData_t;

static inline int _CsiOpen(struct inode *inode, struct file *fp);
static int _CsiRelease(struct inode *inode, struct file *fp);
static ssize_t _CsiFRread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t _CsiFWrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long int _CsiIoCtl(struct file *fp, unsigned int cmd, long unsigned int arg);
static int _CsiRemove(struct platform_device *pdev);
static int _CsiSuspend(struct platform_device *pdev, pm_message_t state);
static int _CsiResume(struct platform_device *pdev);
static ssize_t _CsiIntsStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
static ssize_t _CsiIntsShow(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t _CsiInfoStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
static ssize_t _CsiInfoShow(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t _CsiDbgMaskShow(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t _CsiDbgMaskStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
static ssize_t _CsiRptMaskShow(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t _CsiRptMaskStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
int CsiCreateBinFile(struct device *dev);
void CsiRemoveBinFile(struct device *dev);
void CsiIsr(unsigned int num, void *priv);
static int _CsiProbe(struct platform_device *pdev);
int SstarCsiInit(void);
void SstarCsiExit(void);

static dev_t g_stDevNo;

static dev_t g_stDevNode;

static struct of_device_id g_stCsiDtIds[] = {
    {.compatible = "sstar,csi"},
    {},
};

static inline int _CsiOpen(struct inode *inode, struct file *fp)
{
    return 0;
}

static int _CsiRelease(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t _CsiFRread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t _CsiFWrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[64];
    char *pcKBuf = vzalloc(size + 1);

    if (!pcKBuf)
        return -ENOMEM;

    if (copy_from_user(pcKBuf, buf, size) == 0)
    {
        sscanf(pcKBuf, "%63s", cmd);
        DrvCsiUt(pcKBuf);
    }

    vfree(pcKBuf);

    return size;
}

static long int _CsiIoCtl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    CSI_CMD_st stCsiCmd;

    if (_IOC_TYPE(cmd) != CSI_IOCTL_MAGIC)
        return -ENOTTY;

    switch (cmd)
    {
    case IOCTL_CSI_SET_CLK:
        memset(&stCsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&stCsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        DrvCsiSetClk(stCsiCmd.CSI_SetClk.usmipi_pad, stCsiCmd.CSI_SetClk.clk);
        break;
    case IOCTL_CSI_SET_LANE:
        memset(&stCsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&stCsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        DrvCsiSetLane(stCsiCmd.CSI_SetLane.usmipi_pad, stCsiCmd.CSI_SetLane.lane, stCsiCmd.CSI_SetLane.bon_off);
        break;
    case IOCTL_CSI_SET_VC0HSMODE:
        memset(&stCsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&stCsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        DrvCsiSetVc0HsMode(stCsiCmd.CSI_SetVC0HSMode.usmipi_pad, stCsiCmd.CSI_SetVC0HSMode.vc, stCsiCmd.CSI_SetVC0HSMode.hs_mode);
        break;
    case IOCTL_CSI_SET_LONG_PKT:
        memset(&stCsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&stCsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        DrvCsiSetLongPacket(stCsiCmd.CSI_SetLongPacket.usmipi_pad, stCsiCmd.CSI_SetLongPacket.ctl_cfg0_15, stCsiCmd.CSI_SetLongPacket.ctl_cfg16_31, stCsiCmd.CSI_SetLongPacket.ctl_cfg32_47);
        break;
    case IOCTL_CSI_SET_CLK_DATA_SKIP:
        memset(&stCsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&stCsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        DrvCsiSetClkDataSkip(stCsiCmd.CSI_SetClkDataSkip.usmipi_pad, stCsiCmd.CSI_SetClkDataSkip.rx_clk_skip_ns, stCsiCmd.CSI_SetClkDataSkip.rx_data_skip_ns);
        break;
    case IOCTL_CSI_SET_HDR_MODE:
        memset(&stCsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&stCsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        DrvCsiSetHdrMode(stCsiCmd.CSI_SetHDRMode.usmipi_pad, stCsiCmd.CSI_SetHDRMode.csi_hdr_mode, stCsiCmd.CSI_SetHDRMode.bon_off);
        break;
    default:
        break;
    }

    return 0;
}

struct file_operations g_stCsiFOps = {
    .owner = THIS_MODULE,
    .open = _CsiOpen,
    .release = _CsiRelease,
    .read = _CsiFRread,
    .write = _CsiFWrite,
    .unlocked_ioctl = _CsiIoCtl,
};

static int _CsiRemove(struct platform_device *pdev)
{
    CsiDevData_t *data = pdev->dev.platform_data;
    u32 iloop;

    DrvCsiUninit(0);

    for (iloop = 0; iloop < 2; iloop++)
    {
        if (data->irq[iloop])
            CamOsIrqFree(data->irq[iloop], data);
    }

    iounmap(g_ptAna2Lane[0]);
    iounmap(g_ptDig2Lane[0]);
    iounmap(g_ptMac2Lane[0]);
    iounmap(g_ptAna4Lane[0]);
    iounmap(g_ptDig4Lane[0]);
    iounmap(g_ptMac4Lane[0]);
    iounmap(g_ptMipiAtop[0]);
    iounmap(g_ptClkGen[0]);
    iounmap(g_ptOtp[0]);

    misc_deregister(&data->csi_dev);
    CsiRemoveBinFile(&pdev->dev);
    CamDeviceDestroy(msys_get_sysfs_class(), g_stDevNode);
    CamOsMemRelease(data);

    return 0;
}

static int _CsiSuspend(struct platform_device *pdev, pm_message_t state)
{
    return 0;
}

static int _CsiResume(struct platform_device *pdev)
{
    return 0;
}

u32 g_CsiIntEn = 0xFF;

static ssize_t _CsiIntsStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    sscanf(buf, "%x", &g_CsiIntEn);
    return count;
}

static ssize_t _CsiIntsShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    u32 nSnrPad;
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    for (nSnrPad = 0; nSnrPad < 3; nSnrPad++)
    {
        if (g_CsiIntEn & (1 << nSnrPad))
        {
            str += CamOsSnprintf(str, end - str, "== MIPI%d err ints==\n", nSnrPad);
            str += DrvCsiIntShow(nSnrPad, str, end - str);
            str += CamOsSnprintf(str, end - str, "== MIPI%d rtp ints==\n", nSnrPad);
            str += DrvCsiDbgShowRecvSize(nSnrPad, str, end - str);
            str += CamOsSnprintf(str, end - str, "\n");
        }
    }

    return (str - buf);
}

DEVICE_ATTR(csi_ints, 0644, _CsiIntsShow, _CsiIntsStore);

u32 g_CsiInfoEn = 0xFF;

static ssize_t _CsiInfoStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    sscanf(buf, "%x", &g_CsiInfoEn);
    return count;
}

static ssize_t _CsiInfoShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    u32 nSnrPad;
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    for (nSnrPad = 0; nSnrPad < 3; nSnrPad++)
    {
        if (g_CsiInfoEn & (1 << nSnrPad))
        {
            str += CamOsSnprintf(str, end - str, "== MIPI%d info==\n", nSnrPad);
            str += DrvCsiDbgShowRecvSize(nSnrPad, str, end - str);
            str += CamOsSnprintf(str, end - str, "\n");
        }
    }

    return (str - buf);
}

DEVICE_ATTR(csi_info, 0644, _CsiInfoShow, _CsiInfoStore);

static ssize_t _CsiDbgMaskShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "sensor 0 csi dbg mask = 0x%x\n", HalCsiMac4LaneErrIntMaskGet(0));
    str += CamOsSnprintf(str, end - str, "sensor 2 csi dbg mask = 0x%x\n", HalCsiMacErrIntMaskGet(0));
    str += CamOsSnprintf(str, end - str, "\n");

    return (str - buf);
}

static ssize_t _CsiDbgMaskStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    u32 nSnrPad = 0;
    u32 nMask = 0xFFFF;

    sscanf(buf, "%d %x", &nSnrPad, &nMask);

    switch (nSnrPad)
    {
    case 0:
        HalCsiMac4LaneErrIntMaskSet(0, nMask);
        break;
    case 2:
        HalCsiMacErrIntMaskSet(0, nMask);
        break;
    default:
        break;
    }

    return count;
}

DEVICE_ATTR(csi_dbg_mask, 0644, _CsiDbgMaskShow, _CsiDbgMaskStore);

static ssize_t _CsiRptMaskShow(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "sensor 0 csi rpt mask = 0x%x\n", HalCsiMac4LaneRptIntMaskGet(0));
    str += CamOsSnprintf(str, end - str, "sensor 2 csi rpt mask = 0x%x\n", HalCsiMacRptIntMaskGet(0));
    str += CamOsSnprintf(str, end - str, "\n");

    return (str - buf);
}

static ssize_t _CsiRptMaskStore(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    u32 nSnrPad = 0;
    u32 nMask = 0xFFFF;

    sscanf(buf, "%d %x", &nSnrPad, &nMask);

    switch (nSnrPad)
    {
    case 0:
        HalCsiMac4LaneRptIntMaskSet(0, nMask);
        break;
    case 2:
        HalCsiMacRptIntMaskSet(0, nMask);
        break;
    default:
        break;
    }

    return count;
}

DEVICE_ATTR(csi_rpt_mask, 0644, _CsiRptMaskShow, _CsiRptMaskStore);

int CsiCreateBinFile(struct device *dev)
{
    int error = -EINVAL;

    if (dev != NULL)
    {
        error = CamDeviceCreateFile(dev, &dev_attr_csi_dbg_mask);
        error = CamDeviceCreateFile(dev, &dev_attr_csi_rpt_mask);
        error = CamDeviceCreateFile(dev, &dev_attr_csi_ints);
        error = CamDeviceCreateFile(dev, &dev_attr_csi_info);
    }

    return error;
}

void CsiRemoveBinFile(struct device *dev)
{
    CamDeviceRemoveFile(dev, &dev_attr_csi_dbg_mask);
    CamDeviceRemoveFile(dev, &dev_attr_csi_ints);
    CamDeviceRemoveFile(dev, &dev_attr_csi_rpt_mask);
    CamDeviceRemoveFile(dev, &dev_attr_csi_info);
}

void CsiIsr(unsigned int num, void *priv)
{
    u32 nSnrPad;

    for (nSnrPad = 0; nSnrPad < 3; nSnrPad++)
        DrvCsiIsrHandler(nSnrPad, NULL);
}

static int _CsiProbe(struct platform_device *pdev)
{
    s32 s32IoPhyBase, iloop;
    int uMipiMode;
    int proval = 0;
    CsiDevData_t *data;
    char cBufName[32];
    u32 nSnrCnt;

    data = CamOsMemAlloc(sizeof(CsiDevData_t));
    if (data == NULL)
        return -ENOENT;
    memset(data, 0, sizeof(CsiDevData_t));

    CamOfPropertyReadU32Index(pdev->dev.of_node, "io_phy_addr", 0, &s32IoPhyBase);

    if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "sr0_mipi_mode", 0, &uMipiMode))
        g_u32MipiMode = uMipiMode;
    else
        g_u32MipiMode = 0;

    g_ptAna2Lane[0] = (volatile DPHYAna_t *)ioremap(s32IoPhyBase + g_au32CsiBanks[0] * 0x200, 0x200);
    g_ptDig2Lane[0] = (volatile DPHYdig_t *)ioremap(s32IoPhyBase + g_au32CsiBanks[1] * 0x200, 0x200);
    g_ptMac2Lane[0] = (volatile CSImac_t *)ioremap(s32IoPhyBase + g_au32CsiBanks[2] * 0x200, 0x200);
    g_ptAna4Lane[0] = (volatile DPHYAna4Lane_t *)ioremap(s32IoPhyBase + g_au32CsiBanks[3] * 0x200, 0x200);
    g_ptDig4Lane[0] = (volatile DPHYdig4Lane_t *)ioremap(s32IoPhyBase + g_au32CsiBanks[4] * 0x200, 0x200);
    g_ptMac4Lane[0] = (volatile CSImac4Lane_t *)ioremap(s32IoPhyBase + g_au32CsiBanks[5] * 0x200, 0x200);
    g_ptMipiAtop[0] = (volatile MIPIGroup_t *)ioremap(s32IoPhyBase + g_au32CsiAtopBanks[0] * 0x200, 0x200);
    g_ptClkGen[0] = ioremap(s32IoPhyBase + g_au32CsiClkGenBanks[0] * 0x200, 0x200);

    for (nSnrCnt = 0; nSnrCnt < 3; nSnrCnt++)
    {
        sprintf(cBufName, "csi_sr%d_lane_num", nSnrCnt);
        if (!CamofPropertyReadU32(pdev->dev.of_node, cBufName, &proval))
        {
            HalCsiSetLaneNum(nSnrCnt, proval);

            sprintf(cBufName, "csi_sr%d_lane_select", nSnrCnt);
            CamOfPropertyReadU32Array(pdev->dev.of_node, cBufName, g_au32CsiAnaLaneSelect[nSnrCnt], proval + 1);

            sprintf(cBufName, "csi_sr%d_lane_pn_swap", nSnrCnt);
            CamOfPropertyReadU32Array(pdev->dev.of_node, cBufName, g_au32CsiAnaLanePnSwap[nSnrCnt], proval + 1);
        }
    }

    g_ptOtp[0] = (volatile u16 *)ioremap(s32IoPhyBase + g_au32OtpBanks[0] * 0x200, 0x200);

    data->csi_dev.minor = MISC_DYNAMIC_MINOR;
    data->csi_dev.name = "csi";
    data->csi_dev.fops = &g_stCsiFOps;
    data->csi_dev.parent = &pdev->dev;
    misc_register(&data->csi_dev);

    g_stDevNode = MKDEV(MAJOR(g_stDevNo), 0);
    data->pstSysFsDev = CamDeviceCreate(msys_get_sysfs_class(), NULL, g_stDevNode, NULL, "%s", "csi0");
    CsiCreateBinFile(data->pstSysFsDev);
    data->pstSysFsDev->platform_data = data;
    pdev->dev.platform_data = data;

    for (iloop = 0; iloop < 2; iloop++)
    {
        data->irq[iloop] = CamIrqOfParseAndMap(pdev->dev.of_node, iloop);
        if (data->irq[iloop] == 0)
            break;

        if (CamOsIrqRequest(data->irq[iloop], CsiIsr, "CSI interrupt", data) != 0)
        {
            CSI_ERR("Failed to request IRQ[%d]#%d\n", iloop, data->irq[iloop]);
            data->irq[iloop] = 0;
        }
    }

    DrvCsiInit(0);

    return 0;
}

static struct platform_driver g_stCsiDriver = {
    .probe = _CsiProbe,
    .remove = _CsiRemove,
    .suspend = _CsiSuspend,
    .resume = _CsiResume,
    .driver =
        {
            .name = "sstar,csi",
            .of_match_table = of_match_ptr(g_stCsiDtIds),
        },
};

int __init SstarCsiInit(void)
{
    int ret;

    ret = alloc_chrdev_region(&g_stDevNo, 0, 1, "csi");
    if (ret < 0)
    {
        CSI_ERR("g_s32Major number allocation is failed\n");
        return ret;
    }

    ret = CamPlatformDriverRegister(&g_stCsiDriver);
    if (ret)
    {
        CSI_ERR("[CSI] register driver fail");
        unregister_chrdev_region(g_stDevNo, 1);
    }

    return ret;
}

void __exit SstarCsiExit(void)
{
    CamPlatformDriverUnregister(&g_stCsiDriver);
    unregister_chrdev_region(g_stDevNo, 1);
}
