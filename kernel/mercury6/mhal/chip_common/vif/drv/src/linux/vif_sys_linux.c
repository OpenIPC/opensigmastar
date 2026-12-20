#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/interrupt.h>
#include <linux/cpumask.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/device.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "cam_os_wrapper.h"
#include "../../inc/vif_common.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../../hal/mercury6/pub/vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../../hal/mercury6/pub/hal_vif_reg.h"
#include "../../pub/mdrv_vif_io.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../../inc/vif_log.h"
#include "../../inc/drv_vif_isr.h"
#include "../../../hal/mercury6/pub/hal_vif.h"
#include "../../inc/drv_vif_frame_handler.h"
#include "../../pub/drv_isp_vif.h"
#include "../../inc/vif_ut.h"

#define VIF_IOCTL_MAGIC     'V'
#define IOCTL_VIF_HW_RESET  _IOR(VIF_IOCTL_MAGIC, 0x42, VIF_CMD_st)

extern volatile VifRingBufShm_t *SHM_Ring;

static int mstar_vif_probe(struct platform_device *pdev);
static int mstar_vif_remove(struct platform_device *pdev);
static ssize_t vif_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t vif_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static inline long vif_ioctl(struct file *fp, unsigned int cmd, unsigned long arg);
static inline int vif_open(struct inode *inode, struct file *fp);
static int vif_release(struct inode *inode, struct file *fp);
static inline int vif_create_attr_file(struct device *dev);
static inline void vif_remove_bin_file(struct device *dev);

static const struct of_device_id mstar_vif_of_match[] = {
    {.compatible = "sstar,vif"},
    {},
};

static struct platform_driver mstar_vif_driver = {
    .probe  = mstar_vif_probe,
    .remove = mstar_vif_remove,
    .driver =
        {
            .name           = "mstar-vif",
            .of_match_table = of_match_ptr(mstar_vif_of_match),
        },
};

struct miscdevice vif_dev;
struct device *sysfs_dev;

struct file_operations vif_fops = {
    .read           = vif_fread,
    .write          = vif_fwrite,
    .unlocked_ioctl = vif_ioctl,
    .open           = vif_open,
    .release        = vif_release,
};

struct vif_dev_data
{
    struct work_struct isp_dma_wq;
    u8 line_cnt_status[16];
    u16 vif_frame_start_status;
    u8 isr_run_cb;
    spinlock_t lock;
    u8 inited;
    VifRingBufShm_t *ringbuf;
    int irq_vif;
    struct vif_isr_para stVifIsrPara;
};

struct vif_dev_data vif_dev_ctx;

void DrvVif_dumpInfo(void)
{
    int idx, sub_idx;
    int bound = 8;

    VIFLOG(VIF_LOG_LV_DBG, "\n\n\n");
    for (idx = 0; idx < bound; idx++)
    {
        VIFLOG(VIF_LOG_LV_DBG, "  ");
        for (sub_idx = 0; sub_idx < 8; sub_idx++)
        {
            if (SHM_Ring[idx].nReadIdx == sub_idx)
                VIFLOG(VIF_LOG_LV_DBG, "R ");
            else if (SHM_Ring[idx].nWriteIdx == sub_idx)
                VIFLOG(VIF_LOG_LV_DBG, "W ");
            else
                VIFLOG(VIF_LOG_LV_DBG, "  ");
        }

        VIFLOG(VIF_LOG_LV_DBG, "   readIdx=%d writeidx=%d     ", SHM_Ring[idx].nReadIdx, SHM_Ring[idx].nWriteIdx);

        for (sub_idx = 0; sub_idx < 8; sub_idx++)
        {
            if (SHM_Ring[idx + bound].nReadIdx == sub_idx)
                VIFLOG(VIF_LOG_LV_DBG, "R ");
            else if (SHM_Ring[idx + bound].nWriteIdx == sub_idx)
                VIFLOG(VIF_LOG_LV_DBG, "W ");
            else
                VIFLOG(VIF_LOG_LV_DBG, "  ");
        }

        VIFLOG(VIF_LOG_LV_DBG, "   readIdx=%d writeidx=%d \n", SHM_Ring[idx + bound].nReadIdx, SHM_Ring[idx + bound].nWriteIdx);

        VIFLOG(VIF_LOG_LV_DBG, "< ");
        for (sub_idx = 0; sub_idx < 8; sub_idx++)
        {
            switch (SHM_Ring[idx].data[sub_idx].nStatus)
            {
                case 0:
                    VIFLOG(VIF_LOG_LV_DBG, "E ");
                    break;
                case 1:
                    VIFLOG(VIF_LOG_LV_DBG, "F ");
                    break;
                case 2:
                    VIFLOG(VIF_LOG_LV_DBG, "R ");
                    break;
                case 3:
                    VIFLOG(VIF_LOG_LV_DBG, "I ");
                    break;
            }
        }

        VIFLOG(VIF_LOG_LV_DBG, " >                        < ");
        for (sub_idx = 0; sub_idx < 8; sub_idx++)
        {
            switch (SHM_Ring[idx + bound].data[sub_idx].nStatus)
            {
                case 0:
                    VIFLOG(VIF_LOG_LV_DBG, "E ");
                    break;
                case 1:
                    VIFLOG(VIF_LOG_LV_DBG, "F ");
                    break;
                case 2:
                    VIFLOG(VIF_LOG_LV_DBG, "R ");
                    break;
                case 3:
                    VIFLOG(VIF_LOG_LV_DBG, "I ");
                    break;
            }
        }
        VIFLOG(VIF_LOG_LV_DBG, " >\n");
    }
}

static irqreturn_t vif_isr(int irq, void *priv)
{
    struct vif_dev_data *data = (struct vif_dev_data *)priv;
    int ch = 0;

    DrvVif_ITU_TDM_ISR(ch, &data->stVifIsrPara);

    return IRQ_HANDLED;
}

static inline int vif_open(struct inode *inode, struct file *fp)
{
    return 0;
}

static int vif_release(struct inode *inode, struct file *fp)
{
    return 0;
}

static ssize_t vif_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t vif_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[32];
    char *k_buf;

    k_buf = vmalloc(size);

    if (copy_from_user(k_buf, buf, size) == 0)
    {
        sscanf(k_buf, "%s", cmd);
        VIFLOG(VIF_LOG_LV_DBG, "[%s] CMD : %s\n", __FUNCTION__, cmd);
    }
    else
    {
        VIFLOG(VIF_LOG_LV_DBG, "[%s] copy user data failed!!!\n", __FUNCTION__);
        goto VIF_FWRITE_EXIT;
    }

    DrvVifUt(k_buf);

VIF_FWRITE_EXIT:
    if (k_buf)
    {
        vfree(k_buf);
    }

    return size;
}

static inline long vif_ioctl(struct file *fp, unsigned int cmd, unsigned long arg)
{
    int ret = 0;
    VIF_CMD_st VifCmd;

    if (_IOC_TYPE(cmd) != VIF_IOCTL_MAGIC)
        return -ENOTTY;

    switch (cmd)
    {
        case IOCTL_VIF_HW_RESET:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;

            VIFLOG(VIF_LOG_LV_INFO, "Ch %d Reset Polarity=%d, mclk=%d\n", VifCmd.HWReset_t.u32VifChn,
                   VifCmd.HWReset_t.nRsePol, VifCmd.HWReset_t.nMclk);

            DrvVif_SensorReset(VifCmd.HWReset_t.u32VifChn, VifCmd.HWReset_t.nRsePol);
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "Invalid ioctl command\n");
            break;
    }

    return ret;
}

static dev_t g_dev_no;
static dev_t g_dev;

static int DrvVif_Init_Common(struct platform_device *pdev)
{
    int proval = 0;
    int mcu_enable = 1;
    int ch;
    static u8 inited = 0;
    void *pHandle;
    u32 nHandleID, nPadModeID;
    extern VifPadConfig_t g_VifSnrPadMode[34];
    extern u32 g_snr_gpio_puse[1];
    char BufName[32];
    u32 nSnrCnt;
    u32 nGPIOCnt;
    struct cpumask _2nd_cpu_mask;

    if (vif_dev_ctx.inited)
        return 0;

    VIFLOG(VIF_LOG_LV_DBG, "vif driver probe\n");

    DrvVif_ResetIntStats();

    for (nHandleID = 0; nHandleID < VIF_HANDLE_ID_MAX; nHandleID++)
    {
        if (HalVifGetHandleBasePA(nHandleID))
        {
            VIFLOG(VIF_LOG_LV_INFO, "VIF map PA: %p ", (void *)HalVifGetHandleBasePA(nHandleID));
            pHandle = ioremap(HalVifGetHandleBasePA(nHandleID), HalVifGetHandleSize(nHandleID));
            if (pHandle)
            {
                HalVifSetHandle(nHandleID, (u32)pHandle);
                VIFLOG(VIF_LOG_LV_INFO, "to VA: %p\n", pHandle);
            }
            else
            {
                VIFLOG(VIF_LOG_LV_INFO, "fail !!\n");
            }
        }
    }

    if (!inited)
    {
        DrvVif_Dev2SNRPadCtxInit();
    }

    DrvVifSetChnBaseAddr();

    for (nPadModeID = 0; nPadModeID < 34; nPadModeID++)
    {
        if (CamofPropertyReadU32(pdev->dev.of_node, g_VifSnrPadMode[nPadModeID].nPadConfigName, &proval) == 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "%s:%d\n", g_VifSnrPadMode[nPadModeID].nPadConfigName, proval);
            HalVifSetVifSnrPadMode(nPadModeID, proval);
        }
        else
        {
            VIFLOG(VIF_LOG_LV_INFO, "%s: no value!!\n", g_VifSnrPadMode[nPadModeID].nPadConfigName);
        }
    }

    for (nSnrCnt = 0; nSnrCnt < 4; nSnrCnt++)
    {
        sprintf(BufName, "vif_sr%d_mclk_37p125", nSnrCnt);
        if (CamofPropertyReadU32(pdev->dev.of_node, BufName, &proval) == 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "%s:%d\n", BufName, proval);
            HalVifSetMCLKSupport(nSnrCnt, 37125, proval);
        }
    }

    for (nGPIOCnt = 0; nGPIOCnt < 1; nGPIOCnt++)
    {
        sprintf(BufName, "vif_sr_gpio_puse_%d", nGPIOCnt);
        if (CamofPropertyReadU32(pdev->dev.of_node, BufName, &proval) == 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "%s:%x\n", BufName, proval);
            g_snr_gpio_puse[nGPIOCnt] = proval;
        }
    }

    vif_dev_ctx.irq_vif = CamIrqOfParseAndMap(pdev->dev.of_node, 0);

    if (request_irq(vif_dev_ctx.irq_vif, vif_isr, 0, "vif interrupt", &vif_dev_ctx) == 0)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[VIF] vif irq interrupt registered #%d\n", vif_dev_ctx.irq_vif);
    }
    else
    {
        VIFLOG(VIF_LOG_LV_INFO, "[VIF] failed to request vif irq #%d\n", vif_dev_ctx.irq_vif);
    }

    cpumask_clear(&_2nd_cpu_mask);
    cpumask_set_cpu(1, &_2nd_cpu_mask);
    CamOsIrqSetAffinityHint(vif_dev_ctx.irq_vif, (CamOsCpuMask_t *)&_2nd_cpu_mask);

    vif_dev.minor  = MISC_DYNAMIC_MINOR;
    vif_dev.name   = "vif";
    vif_dev.fops   = &vif_fops;
    vif_dev.parent = &pdev->dev;
    if (misc_register(&vif_dev))
    {
        VIFLOG(VIF_LOG_LV_INFO, "regist NG: %x\n", vif_dev.minor);
    }
    else
    {
        VIFLOG(VIF_LOG_LV_INFO, "regist ok: %x\n", vif_dev.minor);
    }

    if (alloc_chrdev_region(&g_dev_no, 0, 1, "vif0") == 0)
    {
        int Major = MAJOR(g_dev_no);
        g_dev     = MKDEV(Major, 0);
        sysfs_dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, g_dev, NULL, "vif0");
    }
    else
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s]Failed to allocate device number\n", __FUNCTION__);
    }

    vif_create_attr_file(sysfs_dev);

    CamofPropertyReadU32(pdev->dev.of_node, "mcu", &mcu_enable);

    if (initialSHMRing(&vif_dev_ctx.stVifIsrPara.ringbuf))
        VIFLOG(VIF_LOG_LV_INFO, "RingBuffer Allocation Fail!\n");

    DrvVifFrameHandlerInit();

    DrvVif_CLK();

    DrvVif_SetDefaultIntsMask();

    DrvVif_CtxInit();

    DrvVifIsp_Open();

    DrvVif_SharedInputMaskInit();

    for (ch = 0; ch < 16; ch++)
    {
        DrvVif_InputMask(ch, 1, VifInputMaskClientMI);
    }

    inited             = 1;
    vif_dev_ctx.inited = 1;

    return 0;
}

static int mstar_vif_probe(struct platform_device *pdev)
{
    return DrvVif_Init_Common(pdev);
}

s32 DrvVif_Init(void)
{
    int ret;
    struct device_node *dev_node;
    struct platform_device *pdev;

    dev_node = of_find_compatible_node(NULL, NULL, "sstar,vif");
    if (!dev_node)
    {
        return -ENODEV;
    }

    pdev = of_find_device_by_node(dev_node);
    if (!pdev)
    {
        return -ENODEV;
    }

    ret = DrvVif_Init_Common(pdev);
    if (ret)
        return -1;

    return 0;
}
EXPORT_SYMBOL(DrvVif_Init);

static inline int DrvVif_Deinit_Common(struct platform_device *pdev)
{
    u32 nHandleID;

    for (nHandleID = 0; nHandleID < VIF_HANDLE_ID_MAX; nHandleID++)
    {
        if (HalVifGetHandle(nHandleID))
        {
            VIFLOG(VIF_LOG_LV_INFO, "[VIF]Unmap handle: %p ", (void *)HalVifGetHandle(nHandleID));
            iounmap((void *)HalVifGetHandle(nHandleID));
        }
    }

    DrvVif_CtxDeInit();

    CamOsIrqSetAffinityHint(vif_dev_ctx.irq_vif, NULL);

    free_irq(vif_dev_ctx.irq_vif, &vif_dev_ctx);

    vif_remove_bin_file(sysfs_dev);
    misc_deregister(&vif_dev);

    CamDeviceDestroy(msys_get_sysfs_class(), g_dev);
    unregister_chrdev_region(g_dev_no, 1);

    DrvVifIsp_Close(DrvVifIsp_GetHandle());
    DrvVif_SharedInputMaskRelease();
    vif_dev_ctx.inited = 0;

    return 0;
}

static int mstar_vif_remove(struct platform_device *pdev)
{
    return DrvVif_Deinit_Common(pdev);
}

s32 DrvVif_Deinit(void)
{
    int ret;
    struct device_node *dev_node;
    struct platform_device *pdev;

    dev_node = of_find_compatible_node(NULL, NULL, "sstar,vif");
    if (!dev_node)
    {
        return -ENODEV;
    }

    pdev = of_find_device_by_node(dev_node);
    if (!pdev)
    {
        return -ENODEV;
    }

    ret = DrvVif_Deinit_Common(pdev);
    if (ret)
        return -1;

    return 0;
}
EXPORT_SYMBOL(DrvVif_Deinit);

static ssize_t vif_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    int ch;
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    for (ch = 0; ch < VIF_CHANNEL_NUM; ch++)
    {
        if (DrvVif_GetPhyChnStatus(ch))
        {
            str += scnprintf(str, end - str, "== VIF CH-%d ==\n", ch);
            str += DrvVif_IntShow(ch, str, end - str);
            str += CamOsSnprintf(str, end - str, "\n");
        }
    }

    return (str - buf);
}
DEVICE_ATTR(vif_ints, 0444, vif_ints_show, NULL);

static ssize_t vif_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    int ch;
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    for (ch = 0; ch < VIF_CHANNEL_NUM; ch++)
    {
        if (DrvVif_GetPhyChnStatus(ch))
        {
            str += scnprintf(str, end - str, "== VIF CH-%d ==\n", ch);
            str += DrvVif_ShowInfo(ch, str, end - str);
            str += HalVif_ShowInfo(ch, str, end - str);
            str += CamOsSnprintf(str, end - str, "\n");
        }
    }

    return (str - buf);
}
DEVICE_ATTR(vif_info, 0444, vif_info_show, NULL);

static inline int vif_create_attr_file(struct device *dev)
{
    int error = 0;

    if (dev)
    {
        error = CamDeviceCreateFile(dev, &dev_attr_vif_ints);
        error = CamDeviceCreateFile(dev, &dev_attr_vif_info);
        VIFLOG(VIF_LOG_LV_DBG, "Create device file. %s,%d\n", "vif_ints", error);
    }

    return error;
}

static inline void vif_remove_bin_file(struct device *dev)
{
    CamDeviceRemoveFile(dev, &dev_attr_vif_ints);
    CamDeviceRemoveFile(dev, &dev_attr_vif_info);
}

static int __init mstar_vif_init_driver(void)
{
    return CamPlatformDriverRegister(&mstar_vif_driver);
}

static void __exit mstar_vif_exit_driver(void)
{
    CamPlatformDriverUnregister(&mstar_vif_driver);
}

#ifndef MODULE
subsys_initcall(mstar_vif_init_driver);
module_exit(mstar_vif_exit_driver);
#else
static initcall_t __initcall_mstar_vif_init_driver4 __used __attribute__((__section__(".initcall4.init"))) = mstar_vif_init_driver;
static exitcall_t __exitcall_mstar_vif_exit_driver __used __attribute__((__section__(".exitcall.exit"))) = mstar_vif_exit_driver;
#endif
