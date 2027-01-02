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
#include "../../inc/vif_common.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../../hal/infinity6e/pub/vif_datatype.h"
#include "../../inc/drv_vif.h"
#include "../../../hal/infinity6e/pub/hal_vif_reg.h"
#include "../../pub/mdrv_vif_io.h"
#include "../../../hal/infinity6e/pub/hal_dma.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "../../inc/vif_log.h"
#include "../../inc/drv_vif_isr.h"
#include "../../../hal/infinity6e/pub/hal_vif.h"
#include "cam_os_wrapper.h"
#include "../../inc/drv_vif_frame_handler.h"
#include "../../pub/drv_isp_vif.h"
#include "../../inc/vif_ut.h"
#include "ms_msys.h"
#include "cam_sysfs.h"

struct vif_dev_data
{
    struct work_struct isp_dma_wq;
    u8 line_cnt_status[3];
    u16 vif_frame_start_status;
    u8 isr_run_cb;
    spinlock_t lock;
    u8 inited;
    VifRingBufShm_t *ringbuf;
    int irq_vif;
    int irq_dma;
    struct vif_isr_para stVifIsrPara;
};

#define VIF_IOCTL_MAGIC     'V'
#define IOCTL_VIF_DEV_SET_CFG _IOW(VIF_IOCTL_MAGIC, 0x01, VIF_CMD_st)
#define IOCTL_VIF_DEV_ENABLE _IOW(VIF_IOCTL_MAGIC, 0x02, VIF_CMD_st)
#define IOCTL_VIF_DEV_DISABLE _IOW(VIF_IOCTL_MAGIC, 0x03, VIF_CMD_st)
#define IOCTL_VIF_CHN_SET_CFG _IOW(VIF_IOCTL_MAGIC, 0x04, VIF_CMD_st)
#define IOCTL_VIF_CHN_ENABLE _IOW(VIF_IOCTL_MAGIC, 0x05, VIF_CMD_st)
#define IOCTL_VIF_CHN_DISABLE _IOW(VIF_IOCTL_MAGIC, 0x06, VIF_CMD_st)
#define IOCTL_VIF_CHN_QUERY _IOW(VIF_IOCTL_MAGIC, 0x07, VIF_CMD_st)
#define IOCTL_VIF_SUBCHN_SET_CFG _IOW(VIF_IOCTL_MAGIC, 0x08, VIF_CMD_st)
#define IOCTL_VIF_SUBCHN_ENABLE _IOW(VIF_IOCTL_MAGIC, 0x09, VIF_CMD_st)
#define IOCTL_VIF_SUBCHN_DISABLE _IOW(VIF_IOCTL_MAGIC, 0x0A, VIF_CMD_st)
#define IOCTL_VIF_SUBCHN_QUERY _IOW(VIF_IOCTL_MAGIC, 0x0B, VIF_CMD_st)
#define IOCTL_VIF_QUEUE_FRAME _IOW(VIF_IOCTL_MAGIC, 0x0C, VIF_CMD_st)
#define IOCTL_VIF_QUERY_FRAME _IOR(VIF_IOCTL_MAGIC, 0x0D, VIF_CMD_st)
#define IOCTL_VIF_DEQUEUE_FRAME _IOR(VIF_IOCTL_MAGIC, 0x0E, VIF_CMD_st)
#define IOCTL_VIF_SET_DEV2SNRPAD _IOR(VIF_IOCTL_MAGIC, 0x0F, VIF_CMD_st)
#define IOCTL_VIF_PARALLEL_CFG _IOW(VIF_IOCTL_MAGIC, 0x40, VIF_CMD_st)
#define IOCTL_VIF_MIPI_CFG _IOW(VIF_IOCTL_MAGIC, 0x41, VIF_CMD_st)
#define IOCTL_VIF_RAW_DMA_ENABLE _IOW(VIF_IOCTL_MAGIC, 0x50, VIF_CMD_st)
#define IOCTL_VIF_RAW_STORE_CFG _IOW(VIF_IOCTL_MAGIC, 0x51, VIF_CMD_st)
#define IOCTL_VIF_RAW_STORE_TRIGGER _IOW(VIF_IOCTL_MAGIC, 0x52, VIF_CMD_st)
#define IOCTL_VIF_RAW_STORE_UPDATE_ADDR _IOW(VIF_IOCTL_MAGIC, 0x53, VIF_CMD_st)
#define IOCTL_VIF_RAW_STORE_DISABLE _IOW(VIF_IOCTL_MAGIC, 0x54, VIF_CMD_st)
#define IOCTL_VIF_TEST_FLOW _IOR(VIF_IOCTL_MAGIC, 0xFF, VIF_CMD_st)
#define IOCTL_VIF_HW_RESET  _IOR(VIF_IOCTL_MAGIC, 0x42, VIF_CMD_st)

extern volatile VifRingBufShm_t *SHM_Ring;
extern VifPadConfig_t g_VifSnrPadMode[18];
extern u32 g_snr_gpio_puse[1];

void isp_dma_do_work(struct work_struct *work);
void DrvVif_dumpInfo(void);
static irqreturn_t vif_isr(int irq, void *priv);
static int vif_open(struct inode *inode, struct file *fp);
static int vif_release(struct inode *inode, struct file *fp);
static ssize_t vif_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t vif_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static long int vif_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg);
static int DrvVif_Init_Common(struct platform_device *pdev);
static int mstar_vif_probe(struct platform_device *pdev);
s32 DrvVif_Init(void);
static int DrvVif_Deinit_Common(struct platform_device *pdev);
static int mstar_vif_remove(struct platform_device *pdev);
s32 DrvVif_Deinit(void);
static ssize_t vif_ints_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t vif_info_show(struct device *dev, struct device_attribute *attr, char *buf);
static int vif_create_attr_file(struct device *dev);
static void vif_remove_bin_file(struct device *dev);
static int mstar_vif_init_driver(void);
static void mstar_vif_exit_driver(void);

static const struct of_device_id mstar_vif_of_match[2] = {{"", "", "sstar,vif"}};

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

struct vif_dev_data vif_dev_ctx;

void isp_dma_do_work(struct work_struct *work)
{
    struct vif_dev_data *ctx = container_of(work, struct vif_dev_data, isp_dma_wq);
    unsigned long flags;
    int ch;

    spin_lock_irqsave(&ctx->lock, flags);
    for (ch = 0; ch < VIF_CHANNEL_NUM; ch++)
    {
        if (ctx->vif_frame_start_status & (1 << ch))
            DrvVif_DoVifFrameStartCb(ch);
        if (ctx->line_cnt_status[ch] & 0x1)
            DrvVif_DoDmaLineCntCb(ch);
        ctx->line_cnt_status[ch] = 0;
    }
    ctx->vif_frame_start_status = 0;
    spin_unlock_irqrestore(&ctx->lock, flags);
}

void DrvVif_dumpInfo(void)
{
    int idx, sub_idx;
    int bound = 3;

    VIFLOG(VIF_LOG_LV_DBG, "\n\n\n");
    for (idx = 0; idx < bound; idx++)
    {
        VIFLOG(VIF_LOG_LV_DBG, "  ");
        for (sub_idx = 0; sub_idx < 8; sub_idx++)
        {
            if (SHM_Ring[idx].nReadIdx == sub_idx)
            {
                VIFLOG(VIF_LOG_LV_DBG, "R ");
            }
            else if (SHM_Ring[idx].nWriteIdx == sub_idx)
            {
                VIFLOG(VIF_LOG_LV_DBG, "W ");
            }
            else
                VIFLOG(VIF_LOG_LV_DBG, "  ");
        }
        VIFLOG(VIF_LOG_LV_DBG, "   readIdx=%d writeidx=%d     ", SHM_Ring[idx].nReadIdx, SHM_Ring[idx].nWriteIdx);
        for (sub_idx = 0; sub_idx < 8; sub_idx++)
        {
            if (SHM_Ring[idx + bound].nReadIdx == sub_idx)
            {
                VIFLOG(VIF_LOG_LV_DBG, "R ");
            }
            else if (SHM_Ring[idx + bound].nWriteIdx == sub_idx)
            {
                VIFLOG(VIF_LOG_LV_DBG, "W ");
            }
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
    void *para;

    para = (void *)((int)priv + 0x38);
    DrvVif_ISR(VIF_CHANNEL_0,para);
    DrvVif_ISR(VIF_CHANNEL_1,para);
    DrvVif_ISR(VIF_CHANNEL_2,para);
    return IRQ_HANDLED;
}

static int vif_open(struct inode *inode, struct file *fp)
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
    char cmd[32] = "";
    char *k_buf;
    u32 nVifChn = 0;
    u32 nPhyChn;
    u32 nEn = 0;
    u32 nWidth = 0;
    u32 nHeight = 0;

    k_buf = vzalloc(size + 1);
    if (!k_buf)
        return -ENOMEM;
    if (copy_from_user(k_buf, buf, size) != 0)
    {
        VIFLOG(VIF_LOG_LV_DBG, "[%s] copy user data failed!!!\n", __FUNCTION__);
        if (k_buf)
            vfree(k_buf);
        return size;
    }
    sscanf(k_buf, "%31s", cmd);
    VIFLOG(VIF_LOG_LV_INFO, "[%s] CMD : %s\n", __FUNCTION__, cmd);
    if (strcmp(cmd, "pdbg") == 0)
    {
        sscanf(k_buf, "%31s %u %u", cmd, &nWidth, &nHeight);
        CamOsPrintf("Pipe=%u, En=%u\n", nWidth, nHeight);
        VIFPipeDbgSetEn(nWidth, nHeight);
    }
    else if (strcmp(cmd, "total_pixel_dbg") == 0)
    {
        sscanf(k_buf, "%31s %u %u %u %u", cmd, &nVifChn, &nEn, &nWidth, &nHeight);
        CamOsPrintf("VifChn=%u, Enable=%u, Width=%u, Height=%u\n", nVifChn, nEn, nWidth, nHeight);
        if (HalVif_ChnID2PhyChn(nVifChn, &nPhyChn) == 0)
        {
            if (nEn)
            {
                HalVif_Vif2IspLineCnt1(nPhyChn, nHeight - 1);
                HalVif_TotalPixelCount(nPhyChn, nWidth * nHeight);
                HalVif_IrqClr(nPhyChn, 0x140);
                HalVif_IrqUnMask(nPhyChn, 0x140);
            }
            else
                HalVif_IrqMask(nPhyChn, 0x140);
        }
    }
    else
        DrvVifUt(k_buf);
    if (k_buf)
        vfree(k_buf);
    return size;
}

static long vif_ioctl(struct file *fp, unsigned int cmd, unsigned long arg)
{
    int ret = 0;
    VIF_CMD_st VifCmd;

    if (_IOC_TYPE(cmd) != VIF_IOCTL_MAGIC)
        return -ENOTTY;

    switch (cmd)
    {
        case IOCTL_VIF_DEV_SET_CFG:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_SET_CFG\n");
            ret = DrvVif_DevSetConfig(VifCmd.MCU_DevSetConfig.u32VifDev, &VifCmd.MCU_DevSetConfig.pstDevAttr, NULL);
            break;
        case IOCTL_VIF_DEV_ENABLE:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_DEV_ENABLE\n");
            ret = DrvVif_DevEnable(VifCmd.MCU_DevEnable.u32VifDev);
            break;
        case IOCTL_VIF_DEV_DISABLE:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_DEV_DISABLE\n");
            ret = DrvVif_DevDisable(VifCmd.MCU_DevDisable.u32VifDev);
            break;
        case IOCTL_VIF_CHN_SET_CFG:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_CHN_SET_CFG :%d\n", VifCmd.MCU_ChnSetConfig.pstAttr.stCapRect.u16Width);
            ret = DrvVif_ChnSetConfig(VifCmd.MCU_ChnSetConfig.u32VifChn, &VifCmd.MCU_ChnSetConfig.pstAttr);
            break;
        case IOCTL_VIF_CHN_ENABLE:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_CHN_ENABLE\n");
            ret = DrvVif_ChnEnable(VifCmd.MCU_ChnEnable.u32VifChn);
            break;
        case IOCTL_VIF_CHN_DISABLE:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_CHN_DISABLE\n");
            ret = DrvVif_ChnDisable(VifCmd.MCU_ChnDisable.u32VifChn);
            break;
        case IOCTL_VIF_CHN_QUERY:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_QUERY\n");
            ret = DrvVif_ChnQuery(VifCmd.MCU_ChnQuery.u32VifChn, &VifCmd.MCU_ChnQuery.pstStat);
            break;
        case IOCTL_VIF_SUBCHN_SET_CFG:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_SUB_MCU_CHN_SET_CFG\n");
            ret = DrvVif_SubChnSetConfig(VifCmd.MCU_SubChnSetConfig.u32VifChn, &VifCmd.MCU_SubChnSetConfig.pstAttr);
            break;
        case IOCTL_VIF_SUBCHN_ENABLE:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_CHN_ENABLE\n");
            ret = DrvVif_SubChnEnable(VifCmd.MCU_SubChnEnable.u32VifChn);
            break;
        case IOCTL_VIF_SUBCHN_DISABLE:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_CHN_DISABLE\n");
            ret = DrvVif_SubChnDisable(VifCmd.MCU_SubChnDisable.u32VifChn);
            break;
        case IOCTL_VIF_SUBCHN_QUERY:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_CHN_QUERY\n");
            ret = DrvVif_SubChnQuery(VifCmd.MCU_SubChnQuery.u32VifChn, &VifCmd.MCU_SubChnQuery.pstStat);
            break;
        case IOCTL_VIF_QUEUE_FRAME:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_QUEUE_FRAME\n");
            ret = DrvVif_QueueFrameBuffer(VifCmd.MCU_Queue_Frame.u32VifChn, VifCmd.MCU_Queue_Frame.u32ChnPort, &VifCmd.MCU_Queue_Frame.ptFbInfo);
            break;
        case IOCTL_VIF_QUERY_FRAME:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_QUERY_FRAME\n");
            ret = DrvVif_QueryFrames(VifCmd.MCU_Query_Frame.u32VifChn, VifCmd.MCU_Query_Frame.u32ChnPort, &VifCmd.MCU_Query_Frame.pNumBuf);
            VIFLOG(VIF_LOG_LV_INFO, "ready frame num:%d\n", VifCmd.MCU_Query_Frame.pNumBuf);
            if (copy_to_user((void __user *)arg, &VifCmd.MCU_Query_Frame, sizeof(VifCmd.MCU_Query_Frame)))
                return -EFAULT;
            break;
        case IOCTL_VIF_DEQUEUE_FRAME:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_DEQUEUE_FRAME\n");
            ret = DrvVif_DequeueFrameBuffer(VifCmd.MCU_DeQueue_Frame.u32VifChn, VifCmd.MCU_DeQueue_Frame.u32ChnPort, &VifCmd.MCU_DeQueue_Frame.ptFbInfo);
            VIFLOG(VIF_LOG_LV_INFO, "ImgW=%d, ImgH=%d\n", VifCmd.MCU_DeQueue_Frame.ptFbInfo.nCropW, VifCmd.MCU_DeQueue_Frame.ptFbInfo.nCropH);
            if (copy_to_user((void __user *)arg, &VifCmd.MCU_DeQueue_Frame, sizeof(VifCmd.MCU_DeQueue_Frame)))
                return -EFAULT;
            break;
        case IOCTL_VIF_SET_DEV2SNRPAD:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            DrvVif_SetDev2SNRPadMap(0, VifCmd.Dev2SNRPadMux_t.snrpad_id[0], VifCmd.Dev2SNRPadMux_t.plane_id[0]);
            DrvVif_SetDev2SNRPadMap(1, VifCmd.Dev2SNRPadMux_t.snrpad_id[1], VifCmd.Dev2SNRPadMux_t.plane_id[1]);
            DrvVif_SetDev2SNRPadMap(2, VifCmd.Dev2SNRPadMux_t.snrpad_id[2], VifCmd.Dev2SNRPadMux_t.plane_id[2]);
            DrvVif_SetDev2SNRPadMap(3, VifCmd.Dev2SNRPadMux_t.snrpad_id[3], VifCmd.Dev2SNRPadMux_t.plane_id[3]);
            break;
        case IOCTL_VIF_PARALLEL_CFG:
        case IOCTL_VIF_MIPI_CFG:
            break;
        case IOCTL_VIF_HW_RESET:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "Ch %d Reset Polarity=%d, mclk=%d\n", VifCmd.HWReset_t.u32VifChn,
                   VifCmd.HWReset_t.nRsePol, VifCmd.HWReset_t.nMclk);
            DrvVif_SensorReset(VifCmd.HWReset_t.u32VifChn, VifCmd.HWReset_t.nRsePol);
            break;
        case IOCTL_VIF_RAW_DMA_ENABLE:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            break;
        case IOCTL_VIF_RAW_STORE_CFG:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            DrvVifIsp_PreviewRAWStoreMode(DrvVifIsp_GetHandle(), VifCmd.RawStoreCfg_t.u32VifChn, VifCmd.RawStoreCfg_t.ImgW, VifCmd.RawStoreCfg_t.ImgH,
                                          ISP_COLOR_SPACE_BAYER, ISP_DATAPRECISION_10, VifCmd.RawStoreCfg_t.BufMiuAddr);
            break;
        case IOCTL_VIF_RAW_STORE_TRIGGER:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            DrvVifIsp_RawStorePipeTrigger(DrvVifIsp_GetHandle(), VifCmd.RawStoreCfg_t.u32VifChn);
            break;
        case IOCTL_VIF_RAW_STORE_UPDATE_ADDR:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            DrvVifIsp_RawStorePipeUpdateAddr(DrvVifIsp_GetHandle(), VifCmd.RawStoreCfg_t.u32VifChn, VifCmd.RawStoreCfg_t.BufMiuAddr);
            break;
        case IOCTL_VIF_RAW_STORE_DISABLE:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            DrvVifIsp_PreviewRAWStoreModeDisable(DrvVifIsp_GetHandle(), VifCmd.RawStoreCfg_t.u32VifChn);
            break;
        case IOCTL_VIF_TEST_FLOW:
            memset(&VifCmd, 0, sizeof(VIF_CMD_st));
            if (copy_from_user(&VifCmd, (void __user *)arg, sizeof(VIF_CMD_st)))
                return -EFAULT;
            VIFLOG(VIF_LOG_LV_INFO, "IOCTL_VIF_MCU_TEST_FLOW\n");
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
    static u8 inited = 0;
    int idx;
    int ret;
    void *va;
    u32 u32Val = 0;
    u32 u32Mcu = 1;
    char BufName[32];

    if (vif_dev_ctx.inited)
        return 0;

    VIFLOG(VIF_LOG_LV_DBG, "vif driver probe\n");
    DrvVif_ResetIntStats();
    for (idx = 0; idx < VIF_HANDLE_ID_MAX; idx++)
    {
        if (HalVifGetHandleBasePA(idx) == 0)
            continue;
        VIFLOG(VIF_LOG_LV_INFO, "VIF map PA: %p ", (void *)HalVifGetHandleBasePA(idx));
        va = ioremap(HalVifGetHandleBasePA(idx), HalVifGetHandleSize(idx));
        if (va)
        {
            HalVifSetHandle(idx, (u32)va);
            VIFLOG(VIF_LOG_LV_INFO, "to VA: %p\n", va);
        }
        else
        {
            VIFLOG(VIF_LOG_LV_INFO, "fail !!\n");
        }
    }

    if (!inited)
        DrvVif_Dev2SNRPadCtxInit();
    DrvVifSetChnBaseAddr();

    for (idx = 0; idx < ARRAY_SIZE(g_VifSnrPadMode); idx++)
    {
        if (CamofPropertyReadU32(pdev->dev.of_node, g_VifSnrPadMode[idx].nPadConfigName, &u32Val) == 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "%s:%d\n", g_VifSnrPadMode[idx].nPadConfigName, u32Val);
            HalVifSetVifSnrPadMode(idx, u32Val);
        }
        else
        {
            VIFLOG(VIF_LOG_LV_INFO, "%s: no value!!\n", g_VifSnrPadMode[idx].nPadConfigName);
        }
    }

    for (idx = 0; idx < 3; idx++)
    {
        sprintf(BufName, "vif_sr%d_mclk_37p125", idx);
        if (CamofPropertyReadU32(pdev->dev.of_node, BufName, &u32Val) == 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "%s:%d\n", BufName, u32Val);
            HalVifSetMCLKSupport(idx, 37125, u32Val);
        }
    }

    for (idx = 0; idx < 1; idx++)
    {
        sprintf(BufName, "vif_sr_gpio_puse_%d", idx);
        if (CamofPropertyReadU32(pdev->dev.of_node, BufName, &u32Val) == 0)
        {
            VIFLOG(VIF_LOG_LV_INFO, "%s:%x\n", BufName, u32Val);
            g_snr_gpio_puse[idx] = u32Val;
        }
    }

    vif_dev_ctx.irq_vif = CamIrqOfParseAndMap(pdev->dev.of_node, 0);
    ret = request_irq(vif_dev_ctx.irq_vif, vif_isr, 0, "vif interrupt", &vif_dev_ctx);
    if (ret == 0)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[VIF] vif irq interrupt registered #%d\n", vif_dev_ctx.irq_vif);
    }
    else
    {
        VIFLOG(VIF_LOG_LV_INFO, "[VIF] failed to request vif irq #%d\n", vif_dev_ctx.irq_vif);
    }

    INIT_WORK(&vif_dev_ctx.isp_dma_wq, isp_dma_do_work);

    vif_dev.minor = MISC_DYNAMIC_MINOR;
    vif_dev.name = "vif";
    vif_dev.fops = &vif_fops;
    vif_dev.parent = &pdev->dev;
    ret = misc_register(&vif_dev);
    if (ret)
    {
        VIFLOG(VIF_LOG_LV_INFO, "regist NG: %x\n", vif_dev.minor);
    }
    else
    {
        VIFLOG(VIF_LOG_LV_INFO, "regist ok: %x\n", vif_dev.minor);
    }

    if (alloc_chrdev_region(&g_dev_no, 0, 1, "vif0") == 0)
    {
        g_dev = MKDEV(MAJOR(g_dev_no), 0);
        sysfs_dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, g_dev, NULL, "vif0");
    }
    else
    {
        VIFLOG(VIF_LOG_LV_ERR, "[%s]Failed to allocate device number\n", __FUNCTION__);
    }
    if (sysfs_dev)
        vif_create_attr_file(sysfs_dev);

    CamofPropertyReadU32(pdev->dev.of_node, "mcu", &u32Mcu);
    if (initialSHMRing(&vif_dev_ctx.stVifIsrPara.ringbuf))
    {
        VIFLOG(VIF_LOG_LV_INFO, "RingBuffer Allocation Fail!\n");
    }

    DrvVifFrameHandlerInit();
    DrvVif_CLK();
    DrvVif_SetDefaultIntsMask();
    DrvVif_CtxInit();
    DrvVifIsp_Open();
    DrvVif_SharedInputMaskInit();
    for (idx = 0; idx < 3; idx++)
        DrvVif_InputMask(idx, 1, VifInputMaskClientMI);

    inited = 1;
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

static int DrvVif_Deinit_Common(struct platform_device *pdev)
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
    char *p = buf;
    char *end = buf + PAGE_SIZE;

    for (ch = 0; ch < VIF_CHANNEL_NUM; ch++)
    {
        p += scnprintf(p, end - p, "== VIF CH-%d ==\n", ch);
        p += DrvVif_IntShow(ch, p, end - p);
        p += CamOsSnprintf(p, end - p, "\n");
    }

    return p - buf;
}
DEVICE_ATTR(vif_ints, 0444, vif_ints_show, NULL);

static ssize_t vif_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    int ch;
    char *p = buf;
    char *end = buf + PAGE_SIZE;

    for (ch = 0; ch < VIF_CHANNEL_NUM; ch++)
    {
        p += scnprintf(p, end - p, "== VIF CH-%d ==\n", ch);
        p += DrvVif_ShowInfo(ch, p, end - p);
        p += HalVif_ShowInfo(ch, p, end - p);
        p += CamOsSnprintf(p, end - p, "\n");
    }

    return p - buf;
}
DEVICE_ATTR(vif_info, 0444, vif_info_show, NULL);

static int vif_create_attr_file(struct device *dev)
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

static void vif_remove_bin_file(struct device *dev)
{
    CamDeviceRemoveFile(dev, &dev_attr_vif_ints);
    CamDeviceRemoveFile(dev, &dev_attr_vif_info);
}

static int mstar_vif_init_driver(void)
{
    return CamPlatformDriverRegister(&mstar_vif_driver);
}

static void mstar_vif_exit_driver(void)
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
