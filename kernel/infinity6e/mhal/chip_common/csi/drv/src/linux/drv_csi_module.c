#include <linux/slab.h>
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
#include "../../pub/drv_csi.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_csi2_mac_2lane.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_csi2_mac_4lane.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_dphy_ana_2lane.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_dphy_ana_4lane.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_dphy_dig_2lane.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_dphy_dig_4lane.h"
#include "../../../hal/infinity6e/pub/hal_csi.h"
#include "../../pub/mdrv_csi_io.h"
#include "../../inc/csi_log.h"
#include "cam_os_wrapper.h"
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_csi2_mipi0.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_csi2_mac_2lane.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_csi2_mac_4lane.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_dphy_ana_2lane.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_dphy_ana_4lane.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_dphy_dig_2lane.h"
#include "../../../hal/infinity6e/inc/infinity6e_reg_dphy_dig_4lane.h"

u32 HalCsiMac_ErrIntMaskGet(u32 id);
u32 HalCsiMac_ErrIntMaskSet(u32 id, u32 mask);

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
    u32 csi_err_int_count[15];
    struct device *sysfs_dev;
    struct miscdevice csi_dev;
    int irq[3];
} csi_dev_data;

#define CSI_IOCTL_MAGIC                 'C'
#define IOCTL_CSI_SET_CLK               _IOW(CSI_IOCTL_MAGIC, 0x1, CSI_CMD_st)
#define IOCTL_CSI_SET_LANE              _IOW(CSI_IOCTL_MAGIC, 0x2, CSI_CMD_st)
#define IOCTL_CSI_SET_VC0HSMODE         _IOW(CSI_IOCTL_MAGIC, 0x3, CSI_CMD_st)
#define IOCTL_CSI_SET_LONG_PKT          _IOW(CSI_IOCTL_MAGIC, 0x4, CSI_CMD_st)
#define IOCTL_CSI_SET_CLK_DATA_SKIP     _IOW(CSI_IOCTL_MAGIC, 0x5, CSI_CMD_st)
#define IOCTL_CSI_SET_HDR_MODE          _IOW(CSI_IOCTL_MAGIC, 0x6, CSI_CMD_st)

static int csi_open(struct inode *inode, struct file *fp);
static int csi_release(struct inode *inode, struct file *fp);
static ssize_t csi_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t csi_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long int csi_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg);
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

static int csi_open(struct inode *inode, struct file *fp)
{
    return 0;
}

static int csi_release(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t csi_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t csi_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static long int csi_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    CSI_CMD_st CsiCmd;

    printk(KERN_INFO "csi_ioctl\n");

    if (_IOC_TYPE(cmd) != CSI_IOCTL_MAGIC)
        return -ENOTTY;

    switch (cmd)
    {
    case IOCTL_CSI_SET_CLK:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        printk(KERN_INFO "IOCTL_CSI_SET_CLK: %d\n", CsiCmd.CSI_SetClk.clk);
        Drv_CSISetClk(CsiCmd.CSI_SetClk.usmipi_pad, CsiCmd.CSI_SetClk.clk);
        break;
    case IOCTL_CSI_SET_LANE:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        printk(KERN_INFO "IOCTL_CSI_SET_LANE: %d, %d, %d\n", CsiCmd.CSI_SetLane.usmipi_pad, CsiCmd.CSI_SetLane.lane, CsiCmd.CSI_SetLane.bon_off);
        Drv_CSISetLane(CsiCmd.CSI_SetLane.usmipi_pad, CsiCmd.CSI_SetLane.lane, CsiCmd.CSI_SetLane.bon_off);
        break;
    case IOCTL_CSI_SET_VC0HSMODE:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        printk(KERN_INFO "IOCTL_CSI_SET_VC0HSMODE: %d, %d, %d\n", CsiCmd.CSI_SetVC0HSMode.usmipi_pad, CsiCmd.CSI_SetVC0HSMode.vc, CsiCmd.CSI_SetVC0HSMode.hs_mode);
        Drv_CSISetVC0HSMode(CsiCmd.CSI_SetVC0HSMode.usmipi_pad, CsiCmd.CSI_SetVC0HSMode.vc, CsiCmd.CSI_SetVC0HSMode.hs_mode);
        break;
    case IOCTL_CSI_SET_LONG_PKT:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        printk(KERN_INFO "IOCTL_CSI_SET_LONG_PKT: %d, %d, %d, %d\n", CsiCmd.CSI_SetLongPacket.usmipi_pad, CsiCmd.CSI_SetLongPacket.ctl_cfg0_15,
                CsiCmd.CSI_SetLongPacket.ctl_cfg16_31, CsiCmd.CSI_SetLongPacket.ctl_cfg32_47);
        Drv_CSISetLongPacket(CsiCmd.CSI_SetLongPacket.usmipi_pad, CsiCmd.CSI_SetLongPacket.ctl_cfg0_15, CsiCmd.CSI_SetLongPacket.ctl_cfg16_31,
                             CsiCmd.CSI_SetLongPacket.ctl_cfg32_47);
        break;
    case IOCTL_CSI_SET_CLK_DATA_SKIP:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        printk(KERN_INFO "IOCTL_CSI_SET_CLK_DATA_SKIP: %d, %d, %d\n", CsiCmd.CSI_SetClkDataSkip.usmipi_pad, CsiCmd.CSI_SetClkDataSkip.rx_clk_skip_ns,
                CsiCmd.CSI_SetClkDataSkip.rx_data_skip_ns);
        Drv_CSISetClkDataSkip(CsiCmd.CSI_SetClkDataSkip.usmipi_pad, CsiCmd.CSI_SetClkDataSkip.rx_clk_skip_ns, CsiCmd.CSI_SetClkDataSkip.rx_data_skip_ns);
        break;
    case IOCTL_CSI_SET_HDR_MODE:
        memset(&CsiCmd, 0, sizeof(CSI_CMD_st));
        if (copy_from_user(&CsiCmd, (void __user *)arg, sizeof(CSI_CMD_st)))
            return -EFAULT;
        printk(KERN_INFO "IOCTL_CSI_SET_HDR_MODE: %d, %d, %d\n", CsiCmd.CSI_SetHDRMode.usmipi_pad, CsiCmd.CSI_SetHDRMode.csi_hdr_mode, CsiCmd.CSI_SetHDRMode.bon_off);
        Drv_CSISetHDRMode(CsiCmd.CSI_SetHDRMode.usmipi_pad, CsiCmd.CSI_SetHDRMode.csi_hdr_mode, CsiCmd.CSI_SetHDRMode.bon_off);
        break;
    default:
        printk(KERN_ERR "Invalid ioctl command\n");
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
    int iloop;

    Drv_CSIUinit(0);
    for (iloop = 0; iloop < 3; iloop++)
    {
        if (data->irq[iloop] == 0)
            break;
        free_irq(data->irq[iloop], data);
    }
    iounmap(g_ptDPHYAna[0]);
    iounmap(g_ptDPHYdig[0]);
    iounmap(g_ptCSI[0]);
    for (iloop = 0; iloop < 2; iloop++)
    {
        iounmap(g_ptDPHYAna4Lane[iloop]);
        iounmap(g_ptDPHYdig4Lane[iloop]);
        iounmap(g_ptCSI4Lane[iloop]);
    }
    iounmap(g_ptClkGen);
    iounmap(g_ptMipi0);
    misc_deregister(&data->csi_dev);
    csi_remove_bin_file(&pdev->dev);
    CamDeviceDestroy(msys_get_sysfs_class(), dev_node);
    kfree(data);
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
    csi_dev_data *data = dev->platform_data;
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += scnprintf(str, end - str, "%s            : %d\n", "FS_INTS", data->fs_int_count);
    str += scnprintf(str, end - str, "%s            : %d\n", "VC0_INTS", data->vc0_int_count);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_DT", data->csi_err_int_count[0]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_PA_LENS", data->csi_err_int_count[1]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_PH_LENS", data->csi_err_int_count[2]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_ECC_ONEBIT", data->csi_err_int_count[3]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_FRAME_START", data->csi_err_int_count[4]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_FRAME_END", data->csi_err_int_count[5]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_ECC_TWOBIT", data->csi_err_int_count[6]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_CRC", data->csi_err_int_count[7]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_PA_WC_EQ0", data->csi_err_int_count[8]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_RAW10_LENS", data->csi_err_int_count[9]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_CON_FE", data->csi_err_int_count[10]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_CON_FS", data->csi_err_int_count[11]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_LE", data->csi_err_int_count[12]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_LS", data->csi_err_int_count[13]);
    str += scnprintf(str, end - str, "%s            : %d\n", "ERR_INT_OVERRUN", data->csi_err_int_count[14]);
    str += scnprintf(str, end - str, "\n");

    return (str - buf);
}

DEVICE_ATTR(csi_ints, 0444, csi_ints_show, NULL);

static ssize_t csi_dbg_mask_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += scnprintf(str, end - str, "csi dbg mask = 0x%x", HalCsiMac4Lane_ErrIntMaskGet(0));
    str += scnprintf(str, end - str, "\n");

    return (str - buf);
}

static ssize_t csi_dbg_mask_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)
{
    if (NULL != buf && count)
    {
        long mask = 0;

        if (0 == kstrtol(buf, 0, &mask))
            HalCsiMac4Lane_ErrIntMaskSet(0, mask);
        else
            printk(KERN_ERR "wrong format!\n");
    }

    return count;
}

DEVICE_ATTR(csi_dbg_mask, 0644, csi_dbg_mask_show, csi_dbg_mask_store);

int csi_create_bin_file(struct device *dev)
{
    int error = -EINVAL;

    if (dev == NULL)
        return error;
    error = CamDeviceCreateFile(dev, &dev_attr_csi_dbg_mask);
    return CamDeviceCreateFile(dev, &dev_attr_csi_ints);
}

void csi_remove_bin_file(struct device *dev)
{
    CamDeviceRemoveFile(dev, &dev_attr_csi_dbg_mask);
    CamDeviceRemoveFile(dev, &dev_attr_csi_ints);
}

irqreturn_t csi_ISR(int num, void *priv)
{
    u32 mask;
    u32 clear;

    mask = HalCsiMac4Lane_GetErrorIntStatus(0);
    HalCsiMac4Lane_MaskErrorInt(0,mask);
    if (mask == 0)
    {
        clear = 0;
    }
    else
    {
        clear = mask & 1;
        if (clear != 0)
        {
            *(int *)((int)priv + 0x34) = *(int *)((int)priv + 0x34) + 1;
        }
        if (mask & 0x2)
        {
            clear = clear | 2;
            *(int *)((int)priv + 0x38) = *(int *)((int)priv + 0x38) + 1;
        }
        if (mask & 0x4)
        {
            clear = clear | 4;
            *(int *)((int)priv + 0x3c) = *(int *)((int)priv + 0x3c) + 1;
        }
        if (mask & 0x8)
        {
            clear = clear | 8;
            *(int *)((int)priv + 0x40) = *(int *)((int)priv + 0x40) + 1;
        }
        if (mask & 0x10)
        {
            clear = clear | 0x10;
            *(int *)((int)priv + 0x44) = *(int *)((int)priv + 0x44) + 1;
        }
        if (mask & 0x20)
        {
            clear = clear | 0x20;
            *(int *)((int)priv + 0x48) = *(int *)((int)priv + 0x48) + 1;
        }
        if (mask & 0x40)
        {
            clear = clear | 0x40;
            *(int *)((int)priv + 0x4c) = *(int *)((int)priv + 0x4c) + 1;
        }
        if (mask & 0x80)
        {
            clear = clear | 0x80;
            *(int *)((int)priv + 0x50) = *(int *)((int)priv + 0x50) + 1;
        }
        if (mask & 0x100)
        {
            clear = clear | 0x100;
            *(int *)((int)priv + 0x54) = *(int *)((int)priv + 0x54) + 1;
        }
        if (mask & 0x200)
        {
            clear = clear | 0x200;
            *(int *)((int)priv + 0x58) = *(int *)((int)priv + 0x58) + 1;
        }
        if (mask & 0x400)
        {
            clear = clear | 0x400;
            *(int *)((int)priv + 0x5c) = *(int *)((int)priv + 0x5c) + 1;
        }
        if (mask & 0x800)
        {
            clear = clear | 0x800;
            *(int *)((int)priv + 0x60) = *(int *)((int)priv + 0x60) + 1;
        }
        if (mask & 0x1000)
        {
            clear = clear | 0x1000;
            *(int *)((int)priv + 100) = *(int *)((int)priv + 100) + 1;
        }
        if (mask & 0x2000)
        {
            clear = clear | 0x2000;
            *(int *)((int)priv + 0x68) = *(int *)((int)priv + 0x68) + 1;
        }
        if (mask & 0x4000)
        {
            clear = clear | 0x4000;
            *(int *)((int)priv + 0x6c) = *(int *)((int)priv + 0x6c) + 1;
        }
    }
    HalCsiMac4Lane_ClearErrorInt(0,clear);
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

    data = kzalloc(sizeof(csi_dev_data), GFP_KERNEL);
    if (data != NULL)
    {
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
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 0, &u4Bank))
        {
            CSI_INFO("[CSI] 2lane_group_bank:0x%x\n", u4Bank);
            g_ptDPHYAna[0] = (volatile DPHYAna_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 1, &u4Bank))
        {
            CSI_INFO("[CSI] 2lane_group_bank:0x%x\n", u4Bank);
            g_ptDPHYdig[0] = (volatile DPHYdig_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 2, &u4Bank))
        {
            CSI_INFO("[CSI] 2lane_group_bank:0x%x\n", u4Bank);
            g_ptCSI[0] = (volatile CSImac_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
        for (iloop = 0; iloop < 2; iloop++)
        {
            if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 3 + iloop * 3, &u4Bank))
            {
                CSI_INFO("[CSI] 4lane_group_bank:0x%x\n", u4Bank);
                g_ptDPHYAna4Lane[iloop] = (volatile DPHYAna4Lane_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
            }
            if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 3 + iloop * 3 + 1, &u4Bank))
            {
                CSI_INFO("[CSI] 4lane_group_bank:0x%x\n", u4Bank);
                g_ptDPHYdig4Lane[iloop] = (volatile DPHYdig4Lane_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
            }
            if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 3 + iloop * 3 + 2, &u4Bank))
            {
                CSI_INFO("[CSI] 4lane_group_bank:0x%x\n", u4Bank);
                g_ptCSI4Lane[iloop] = (volatile CSImac4Lane_t *)ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
            }
        }
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 9, &u4Bank))
        {
            CSI_INFO("[CSI] ClkGen_bank:0x%x\n", u4Bank);
            g_ptClkGen = ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
        if (!CamOfPropertyReadU32Index(pdev->dev.of_node, "banks", 10, &u4Bank))
        {
            CSI_INFO("[CSI] MIPI0 bank:0x%x\n", u4Bank);
            g_ptMipi0 = ioremap(u4IO_PHY_BASE + u4Bank * 0x200, 0x200);
        }
        for (nSnrCnt = 0; nSnrCnt < 3; nSnrCnt++)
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
        for (iloop = 0; iloop < 3; iloop++)
        {
            data->irq[iloop] = CamIrqOfParseAndMap(pdev->dev.of_node, iloop);
            if (data->irq[iloop] == 0)
                break;
            CSI_DBG("Request CSI IRQ[%d]#%d\n", iloop, data->irq[iloop]);
            if (request_irq(data->irq[iloop], csi_ISR, 0, "CSI interrupt", data) == 0)
            {
                CSI_DBG("CSI interrupt registered\n");
            }
            else
                CSI_ERR("Failed to request IRQ[%d]#%d\n", iloop, data->irq[iloop]);
        }
        Drv_CSIInit(0);
        return 0;
    }
    return -ENOENT;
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

int mstar_csi_init(void)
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

void mstar_csi_exit(void)
{
    CamPlatformDriverUnregister(&csi_driver);
    CSI_INFO("[CSI] exit\n");
}

module_init(mstar_csi_init);
module_exit(mstar_csi_exit);
