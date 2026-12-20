#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/interrupt.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/spinlock.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../pub/drv_csi.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_csi2_mac_2lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_csi2_mac_4lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_ana_2lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_ana_4lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_dig_2lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_dig_4lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_csi2_mipi0.h"
#include "../../../hal/mercury6/pub/hal_csi.h"
#include "../../pub/mdrv_csi_io.h"
#include "../../inc/csi_log.h"
#include "cam_os_wrapper.h"
#include "../../inc/drv_csi_isr.h"

#define CSI_IOCTL_MAGIC                 'C'
#define IOCTL_CSI_SET_CLK               _IOW(CSI_IOCTL_MAGIC, 0x1, CSI_CMD_st)
#define IOCTL_CSI_SET_LANE              _IOW(CSI_IOCTL_MAGIC, 0x2, CSI_CMD_st)
#define IOCTL_CSI_SET_VC0HSMODE         _IOW(CSI_IOCTL_MAGIC, 0x3, CSI_CMD_st)
#define IOCTL_CSI_SET_LONG_PKT          _IOW(CSI_IOCTL_MAGIC, 0x4, CSI_CMD_st)
#define IOCTL_CSI_SET_CLK_DATA_SKIP     _IOW(CSI_IOCTL_MAGIC, 0x5, CSI_CMD_st)
#define IOCTL_CSI_SET_HDR_MODE          _IOW(CSI_IOCTL_MAGIC, 0x6, CSI_CMD_st)

static inline int csi_open(struct inode *inode, struct file *fp);
static int csi_release(struct inode *inode, struct file *fp);
static inline ssize_t csi_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t csi_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long csi_ioctl(struct file *fp, unsigned int cmd, unsigned long arg);
static int csi_remove(struct platform_device *pdev);
static int csi_suspend(struct platform_device *pdev, pm_message_t state);
static int csi_resume(struct platform_device *pdev);
static ssize_t csi_ints_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t csi_dbg_mask_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t csi_dbg_mask_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
int csi_create_bin_file(struct device *dev);
void csi_remove_bin_file(struct device *dev);
irqreturn_t csi_ISR(int num, void *priv);
static int csi_probe(struct platform_device *pdev);
int mstar_csi_init(void);
void mstar_csi_exit(void);

static int Major;
static dev_t dev_no;
static dev_t dev_node;

static struct of_device_id csi_dt_ids[] = {
    {.compatible = "sstar,csi"},
    {}
};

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
    struct device *sysfs_dev;
    struct miscdevice csi_dev;
    int irq[4];
} csi_dev_data;

static inline int csi_open(struct inode *inode, struct file *fp)
{
    return 0;
}

static int csi_release(struct inode *inode, struct file *fp)
{
    return 0;
}

static inline ssize_t csi_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t csi_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static long csi_ioctl(struct file *fp, unsigned int cmd, unsigned long arg)
{
    CSI_CMD_st CsiCmd;

    CSI_DBG("csi_ioctl\n");

    if (_IOC_TYPE(cmd) != CSI_IOCTL_MAGIC)
        return -ENOTTY;

    switch (cmd)
    {
    case IOCTL_CSI_SET_CLK:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        CSI_DBG("IOCTL_CSI_SET_CLK: %d\n", CsiCmd.CSI_SetClk.clk);
        Drv_CSISetClk(CsiCmd.CSI_SetClk.usmipi_pad, CsiCmd.CSI_SetClk.clk);
        break;
    case IOCTL_CSI_SET_LANE:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        CSI_DBG("IOCTL_CSI_SET_LANE: %d, %d, %d\n", CsiCmd.CSI_SetLane.usmipi_pad, CsiCmd.CSI_SetLane.lane, CsiCmd.CSI_SetLane.bon_off);
        Drv_CSISetLane(CsiCmd.CSI_SetLane.usmipi_pad, CsiCmd.CSI_SetLane.lane, CsiCmd.CSI_SetLane.bon_off);
        break;
    case IOCTL_CSI_SET_VC0HSMODE:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        CSI_DBG("IOCTL_CSI_SET_VC0HSMODE: %d, %d, %d\n", CsiCmd.CSI_SetVC0HSMode.usmipi_pad, CsiCmd.CSI_SetVC0HSMode.vc, CsiCmd.CSI_SetVC0HSMode.hs_mode);
        Drv_CSISetVC0HSMode(CsiCmd.CSI_SetVC0HSMode.usmipi_pad, CsiCmd.CSI_SetVC0HSMode.vc, CsiCmd.CSI_SetVC0HSMode.hs_mode);
        break;
    case IOCTL_CSI_SET_LONG_PKT:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        CSI_DBG("IOCTL_CSI_SET_LONG_PKT: %d, %d, %d, %d\n", CsiCmd.CSI_SetLongPacket.usmipi_pad, CsiCmd.CSI_SetLongPacket.ctl_cfg0_15,
                CsiCmd.CSI_SetLongPacket.ctl_cfg16_31, CsiCmd.CSI_SetLongPacket.ctl_cfg32_47);
        Drv_CSISetLongPacket(CsiCmd.CSI_SetLongPacket.usmipi_pad, CsiCmd.CSI_SetLongPacket.ctl_cfg0_15, CsiCmd.CSI_SetLongPacket.ctl_cfg16_31,
                             CsiCmd.CSI_SetLongPacket.ctl_cfg32_47);
        break;
    case IOCTL_CSI_SET_CLK_DATA_SKIP:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        CSI_DBG("IOCTL_CSI_SET_CLK_DATA_SKIP: %d, %d, %d\n", CsiCmd.CSI_SetClkDataSkip.usmipi_pad, CsiCmd.CSI_SetClkDataSkip.rx_clk_skip_ns,
                CsiCmd.CSI_SetClkDataSkip.rx_data_skip_ns);
        Drv_CSISetClkDataSkip(CsiCmd.CSI_SetClkDataSkip.usmipi_pad, CsiCmd.CSI_SetClkDataSkip.rx_clk_skip_ns, CsiCmd.CSI_SetClkDataSkip.rx_data_skip_ns);
        break;
    case IOCTL_CSI_SET_HDR_MODE:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        CSI_DBG("IOCTL_CSI_SET_HDR_MODE: %d, %d, %d\n", CsiCmd.CSI_SetHDRMode.usmipi_pad, CsiCmd.CSI_SetHDRMode.csi_hdr_mode, CsiCmd.CSI_SetHDRMode.bon_off);
        Drv_CSISetHDRMode(CsiCmd.CSI_SetHDRMode.usmipi_pad, CsiCmd.CSI_SetHDRMode.csi_hdr_mode, CsiCmd.CSI_SetHDRMode.bon_off);
        break;
    default:
        CSI_ERR("Invalid ioctl command\n");
        break;
    }

    return 0;
}

struct file_operations csi_fops = {
    .open = csi_open,
    .release = csi_release,
    .read = csi_fread,
    .write = csi_fwrite,
    .unlocked_ioctl = csi_ioctl,
};

static int csi_remove(struct platform_device *pdev)
{
    csi_dev_data *data = pdev->dev.platform_data;
    u32 iloop;

    Drv_CSIUinit(0);

    for (iloop = 0; iloop < 2 && data->irq[iloop]; iloop++)
    {
        CSI_INFO("free 2 lane IRQ#%d\n", data->irq[iloop]);
        CamOsIrqFree(data->irq[iloop], data);
    }

    for (iloop = 2; iloop < 4 && data->irq[iloop]; iloop++)
    {
        CSI_INFO("free 4 lane IRQ#%d\n", data->irq[iloop]);
        CamOsIrqFree(data->irq[iloop], data);
    }

    for (iloop = 0; iloop < 2; iloop++)
    {
        iounmap(g_ptDPHYAna[iloop]);
        iounmap(g_ptDPHYdig[iloop]);
        iounmap(g_ptCSI[iloop]);
    }

    for (iloop = 0; iloop < 2; iloop++)
    {
        iounmap(g_ptDPHYAna4Lane[iloop]);
        iounmap(g_ptDPHYdig4Lane[iloop]);
        iounmap(g_ptCSI4Lane[iloop]);
    }

    iounmap(g_ptClkGen);
    iounmap(g_ptMipi[0]);
    iounmap(g_ptMipi[1]);

    misc_deregister(&data->csi_dev);
    csi_remove_bin_file(&pdev->dev);

    CamDeviceUnregister(data->sysfs_dev);
    CamOsMemRelease(data);

    return 0;
}

static int csi_suspend(struct platform_device *pdev, pm_message_t state)
{
    return 0;
}

static int csi_resume(struct platform_device *pdev)
{
    return 0;
}

static ssize_t csi_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    u32 nSnrPad;
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    for (nSnrPad = 0; nSnrPad < 4; nSnrPad++)
    {
        str += CamOsSnprintf(str, end - str, "== MIPI Sensor-%d ==\n", nSnrPad);
        str += Drv_CSIIntShow(nSnrPad, str, end - str);
        str += CamOsSnprintf(str, end - str, "\n");
    }

    return (str - buf);
}

DEVICE_ATTR(csi_ints, 0444, csi_ints_show, NULL);

static ssize_t csi_dbg_mask_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "sensor 0 csi dbg mask = 0x%x\n", HalCsiMac4Lane_ErrIntMaskGet(0));
    str += CamOsSnprintf(str, end - str, "sensor 1 csi dbg mask = 0x%x\n", HalCsiMac4Lane_ErrIntMaskGet(1));
    str += CamOsSnprintf(str, end - str, "sensor 2 csi dbg mask = 0x%x\n", HalCsiMac_ErrIntMaskGet(0));
    str += CamOsSnprintf(str, end - str, "sensor 3 csi dbg mask = 0x%x\n", HalCsiMac_ErrIntMaskGet(1));
    str += CamOsSnprintf(str, end - str, "\n");

    return (str - buf);
}

static ssize_t csi_dbg_mask_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    u32 nSnrPad = 0;
    u32 nMask = 0xFFFF;

    sscanf(buf, "%d %x", &nSnrPad, &nMask);
    CamOsPrintf("Sensor Pad %d new mask 0x%X\n", nSnrPad, nMask);

    switch (nSnrPad)
    {
    case 0:
        HalCsiMac4Lane_ErrIntMaskSet(0, nMask);
        break;
    case 1:
        HalCsiMac4Lane_ErrIntMaskSet(1, nMask);
        break;
    case 2:
        HalCsiMac_ErrIntMaskSet(0, nMask);
        break;
    case 3:
        HalCsiMac_ErrIntMaskSet(1, nMask);
        break;
    default:
        break;
    }

    return count;
}

DEVICE_ATTR(csi_dbg_mask, 0644, csi_dbg_mask_show, csi_dbg_mask_store);

int csi_create_bin_file(struct device *dev)
{
    int error = -EINVAL;

    if (dev != NULL)
    {
        error = CamDeviceCreateFile(dev, &dev_attr_csi_dbg_mask);
        error = CamDeviceCreateFile(dev, &dev_attr_csi_ints);
    }

    return error;
}

void csi_remove_bin_file(struct device *dev)
{
    CamDeviceRemoveFile(dev, &dev_attr_csi_dbg_mask);
    CamDeviceRemoveFile(dev, &dev_attr_csi_ints);
}

irqreturn_t csi_ISR(int num, void *priv)
{
    u32 nSnrPad;

    for (nSnrPad = 0; nSnrPad < 4; nSnrPad++)
        Drv_CSIISR(nSnrPad, NULL);

    return IRQ_HANDLED;
}

static int csi_probe(struct platform_device *pdev)
{
    int u4IO_PHY_BASE, iloop;
    int uMipiMode;
    int proval = 0;
    unsigned int u4Bank;
    csi_dev_data *data;
    char BufName[32];
    u32 nSnrCnt;

    data = CamOsMemAlloc(sizeof(csi_dev_data));
    if (data == NULL)
        return -ENOENT;
    memset(data, 0, sizeof(csi_dev_data));

    CSI_DBG("[CSI] probe\n");

    if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "io_phy_addr", 0, &u4IO_PHY_BASE))
        CSI_INFO("[CSI] io_phy_addr:0x%x\n", u4IO_PHY_BASE);

    if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "sr0_mipi_mode", 0, &uMipiMode))
    {
        CSI_INFO("[CSI] read node sr0_mipi_mode:%d\n", uMipiMode);
    }
    else
    {
        CSI_INFO("[CSI] read node sr0_mipi_mode:%d\n", 0);
        uMipiMode = 0;
    }
    g_MipiMode = uMipiMode;

    for (iloop = 0; iloop < 2; iloop++)
    {
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", iloop * 3, &u4Bank))
        {
            CSI_INFO("[CSI] 2lane_group_bank:0x%x\n", u4Bank);
            g_ptDPHYAna[iloop] = (volatile DPHYAna_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", iloop * 3 + 1, &u4Bank))
        {
            CSI_INFO("[CSI] 2lane_group_bank:0x%x\n", u4Bank);
            g_ptDPHYdig[iloop] = (volatile DPHYdig_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", iloop * 3 + 2, &u4Bank))
        {
            CSI_INFO("[CSI] 2lane_group_bank:0x%x\n", u4Bank);
            g_ptCSI[iloop] = (volatile CSImac_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
    }

    for (iloop = 0; iloop < 2; iloop++)
    {
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 6 + iloop * 3, &u4Bank))
        {
            CSI_INFO("[CSI] 4lane_group_bank:0x%x\n", u4Bank);
            g_ptDPHYAna4Lane[iloop] = (volatile DPHYAna4Lane_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 6 + iloop * 3 + 1, &u4Bank))
        {
            CSI_INFO("[CSI] 4lane_group_bank:0x%x\n", u4Bank);
            g_ptDPHYdig4Lane[iloop] = (volatile DPHYdig4Lane_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 6 + iloop * 3 + 2, &u4Bank))
        {
            CSI_INFO("[CSI] 4lane_group_bank:0x%x\n", u4Bank);
            g_ptCSI4Lane[iloop] = (volatile CSImac4Lane_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
    }

    if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 12, &u4Bank))
    {
        CSI_INFO("[CSI] ClkGen_bank:0x%x\n", u4Bank);
        g_ptClkGen = ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
    }

    if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 13, &u4Bank))
    {
        CSI_INFO("[CSI] MIPI0 bank:0x%x\n", u4Bank);
        g_ptMipi[0] = (volatile MIPIGroup_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
    }

    if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 14, &u4Bank))
    {
        CSI_INFO("[CSI] MIPI1 bank:0x%x\n", u4Bank);
        g_ptMipi[1] = (volatile MIPIGroup_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
    }

    for (nSnrCnt = 0; nSnrCnt < 4; nSnrCnt++)
    {
        sprintf(BufName, "csi_sr%d_lane_num", nSnrCnt);
        if (!CamofPropertyReadU32(pdev->dev.of_node, BufName, &proval))
        {
            CSI_INFO("%s:%d\n", BufName, proval);
            HalCsiSetLaneNum(nSnrCnt, proval);

            sprintf(BufName, "csi_sr%d_lane_select", nSnrCnt);
            if (!CamOfPropertyReadU32Array(pdev->dev.of_node, BufName, g_CSILaneSelect[nSnrCnt], proval + 1))
            {
                for (iloop = 0; iloop < proval + 1; iloop++)
                    CSI_INFO("%s:%d\n", BufName, g_CSILaneSelect[nSnrCnt][iloop]);
            }

            sprintf(BufName, "csi_sr%d_lane_pn_swap", nSnrCnt);
            if (!CamOfPropertyReadU32Array(pdev->dev.of_node, BufName, g_CSILanePNSwap[nSnrCnt], proval + 1))
            {
                for (iloop = 0; iloop < proval + 1; iloop++)
                    CSI_INFO("%s:%d\n", BufName, g_CSILanePNSwap[nSnrCnt][iloop]);
            }
        }
    }

    data->csi_dev.minor = MISC_DYNAMIC_MINOR;
    data->csi_dev.name = "csi";
    data->csi_dev.fops = &csi_fops;
    data->csi_dev.parent = &pdev->dev;
    misc_register(&data->csi_dev);

    dev_node = MKDEV(MAJOR(dev_no), 0);
    data->sysfs_dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, dev_node, NULL, "csi0");
    csi_create_bin_file(data->sysfs_dev);
    data->sysfs_dev->platform_data = data;
    pdev->dev.platform_data = data;

    for (iloop = 0; iloop < 4; iloop++)
    {
        data->irq[iloop] = CamIrqOfParseAndMap(pdev->dev.of_node, iloop);
        if (data->irq[iloop] == 0)
            break;

        CSI_DBG("Request CSI IRQ[%d]#%d\n", iloop, data->irq[iloop]);
        if (request_irq(data->irq[iloop], csi_ISR, 0, "CSI interrupt", data) == 0)
            CSI_DBG("CSI interrupt registered\n");
        else
            CSI_ERR("Failed to request IRQ[%d]#%d\n", iloop, data->irq[iloop]);
    }

    Drv_CSIInit(0);

    return 0;
}

static struct platform_driver csi_driver = {
    .probe = csi_probe,
    .remove = csi_remove,
    .suspend = csi_suspend,
    .resume = csi_resume,
    .driver = {
        .name = "sstar,csi",
        .of_match_table = of_match_ptr(csi_dt_ids),
    },
};

int __init mstar_csi_init(void)
{
    int ret;

    ret = CamPlatformDriverRegister(&csi_driver);
    if (!ret)
    {
        CSI_INFO(KERN_INFO "[CSI] register driver success");
    }
    else
    {
        CSI_ERR("[CSI] register driver fail");
        ret = alloc_chrdev_region(&dev_no, 0, 1, "csi");
        if (ret < 0)
        {
            CSI_ERR("Major number allocation is failed\n");
            return ret;
        }
        CamPlatformDriverUnregister(&csi_driver);
    }

    return ret;
}

void __exit mstar_csi_exit(void)
{
    CamPlatformDriverUnregister(&csi_driver);
    CSI_INFO("[CSI] exit\n");
}

module_init(mstar_csi_init);
module_exit(mstar_csi_exit);
