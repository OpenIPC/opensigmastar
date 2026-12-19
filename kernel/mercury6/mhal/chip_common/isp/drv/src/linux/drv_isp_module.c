#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/uaccess.h>
#include <linux/interrupt.h>
#include <linux/poll.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "cam_clkgen.h"
#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../pub/drv_isp_ioctls.h"
#include "../../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../hal/mercury6/pub/hal_isp_af.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../mload/hal/mercury6/inc/hal_mload.h"
#include "../../pub/drv_isp_shadow.h"
#include "../../pub/drv_isp.h"
#include "../../inc/isplog.h"

#define ISP_IOCTL_MAGIC             'I'
#define IOCTL_ISP_INOUT_CONFIG      _IO(ISP_IOCTL_MAGIC, 0x1)
#define IOCTL_ISP_POWER_OFF         _IO(ISP_IOCTL_MAGIC, 0x2)
#define IOCTL_ISP_RAW_STORE         _IO(ISP_IOCTL_MAGIC, 0x8)
#define IOCTL_ISP_RAW_FETCH         _IO(ISP_IOCTL_MAGIC, 0x9)

struct _isp_dev_data
{
    struct miscdevice isp_dev;
    struct device *sysfs_dev;
};

typedef struct _isp_dev_data isp_dev_data;

struct _IspClk_t
{
    struct clk *pstClocks[8];
    int iClkRateHz[8];
    int iClkEnable;
    int iCurClkIdx;
    int iMaxClkIdx;
    int iCurClkRateHz;
};

typedef struct _IspClk_t IspClk_t;

void IspDriverEarlyInit(void);
void IspDriverFinalRelease(void);
int DrvIspISR(void *pParam);
int DrvIsp_InitSwIfWdma(ISP_DRV_HANDLE handle);
int DrvIsp_DeinitSwIfWdma(ISP_DRV_HANDLE handle);
int isp_create_attr_file(struct device *dev);
void isp_remove_bin_file(struct device *dev);

u32 IspSysRegV2R(void *virt);
void *IspSysGetRegBase(void);
int DrvIsp_GetIrqNum(void);
irqreturn_t isp_ISR(int num, void *priv);
static int isp_open(struct inode *inode, struct file *fp);
static int isp_release(struct inode *inode, struct file *fp);
static ssize_t isp_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t isp_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static unsigned int isp_poll(struct file *filp, poll_table *wait);
static long int isp_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg);
static int isp_suspend(struct platform_device *pdev, pm_message_t state);
static int isp_resume(struct platform_device *pdev);
inline void *DrvIspModuleGetOfNode(struct platform_device *pdev);
int DrvIspModuleInitClk(struct platform_device *pdev, u32 u32MaxClkIdx);
int DrvIspModuleDeInitClk(struct platform_device *pdev);
void DrvIspModuleSetClkRate(struct platform_device *pdev, u32 u32ClkRate);
inline void DrvIspModuleSetClkByIndex(struct platform_device *pdev, u32 u32ClkIdx);
inline void DrvIspModuleCloseClk(struct platform_device *pdev);
void DrvIspModuleClkInit(void);
void DrvIspModuleClkDeInit(void);
void DrvIspModulePreSetClkRate(u32 u32ClockRate);
inline void DrvIspModulePreSetClkIdx(s32 s32ClockIdx);
u32 DrvIspModuleGetClkRate(void);
s32 DrvIspModuleGetClkIndex(void);
inline void IspClkGenInit(struct platform_device *pdev, s32 s32ClkIdx);
inline void IspClkGenDeinit(struct platform_device *pdev);
inline int Isp_Clock_Suspend(void);
inline int Isp_Clock_Resume(void);
static int isp_probe(struct platform_device *pdev);
static int isp_remove(struct platform_device *pdev);
int Isp_Driver_Init(void);
void Isp_Driver_Exit(void);

static long unsigned int g_uRegBase = 0;
static unsigned int gbIspClockResumeState = 0;
static int Major;
static dev_t dev_no;
static dev_t dev;

u32 IspSysRegV2R(void *virt)
{
    return (u32)((long unsigned int)virt - g_uRegBase);
}

void *IspSysGetRegBase(void)
{
    if (g_uRegBase == 0)
    {
        g_uRegBase = (long unsigned int)ioremap(0x1F000000, 0x400000);
    }

    return (void *)g_uRegBase;
}

ISP_DRV_HANDLE gIspDrvHandle = NULL;

static int g_IspIsrNum = 0;
static int g_IspIsrRequested = -1;
int DrvIsp_GetIrqNum(void)
{
    return g_IspIsrNum;
}
EXPORT_SYMBOL(DrvIsp_GetIrqNum);

irqreturn_t isp_ISR(int num, void *priv)
{
    if (gIspDrvHandle)
    {
        if (g_IspIsrNum & 0x8000)
            return IRQ_NONE;

        if (DrvIspISR(gIspDrvHandle) == 0)
            return IRQ_HANDLED;
    }
    return IRQ_NONE;
}

static struct of_device_id isp_dt_ids[] = {
    {.compatible = "isp"},
    {}
};

static struct platform_device *isp_device = NULL;
static struct platform_driver isp_driver = {
    .probe = isp_probe,
    .remove = isp_remove,
    .suspend = isp_suspend,
    .resume = isp_resume,
    .driver = {
        .name = "isp",
        .of_match_table = of_match_ptr(isp_dt_ids),
    },
};

struct file_operations isp_fops = {
    .open = isp_open,
    .release = isp_release,
    .read = isp_fread,
    .write = isp_fwrite,
    .unlocked_ioctl = isp_ioctl,
    .poll = isp_poll,
};

static int isp_open(struct inode *inode, struct file *fp)
{
    fp->private_data = isp_device->dev.platform_data;
    return 0;
}

static int isp_release(struct inode *inode, struct file *fp)
{
    fp->private_data = NULL;
    return 0;
}

static ssize_t isp_fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t isp_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[32];
    int param[4];
    char *k_buf;

    memset(param, 0, sizeof(param));
    k_buf = vmalloc(size);
    if (copy_from_user(k_buf, buf, size))
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] copy user data failed!!!\n", __FUNCTION__);
        vfree(k_buf);
        return 0;
    }

    sscanf(k_buf, "%s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[%s] CMD:%s PARAM:%d,%d,%d %d\n", __FUNCTION__, cmd, param[0], param[1], param[2], param[3]);
    vfree(k_buf);

    if (strcmp(cmd, "log_en") == 0)
    {
        IspLogSetEn(param[0], param[1]);
        return size;
    }

    if (strcmp(cmd, "isp_isr") == 0)
    {
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("== [ISP] Register ISR ==\n");
        if (g_IspIsrRequested < 0)
        {
            if (request_irq(g_IspIsrNum, isp_ISR, 0, "isp interrupt", NULL))
            {
                if (IspLogGetEn() & 0x2)
                    CamOsPrintf("[ISP] isp interrupt failed\n");
            }
            else
            {
                g_IspIsrRequested = g_IspIsrNum;
                CamOsIrqSetAffinityHint(g_IspIsrNum, (const CamOsCpuMask_t *)cpu_online_mask);
            }
        }
    }

    if (strcmp(cmd, "isp_isr_toggle") == 0)
    {
        if (g_IspIsrNum & 0x8000)
        {
            if (IspLogGetEn() & 0x1)
                CamOsPrintf("== [ISP] g_IspIsrNum &= ~0x8000 ==\n");
            g_IspIsrNum &= ~0x8000;
        }
        else
        {
            if (IspLogGetEn() & 0x1)
                CamOsPrintf("== [ISP] g_IspIsrNum |= 0x8000 ==\n");
            g_IspIsrNum |= 0x8000;
        }
    }

    if (strcmp(cmd, "isp_irq_mask") == 0)
    {
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("== [ISP] IRQ MASK ALL ==, Drv_Handler = 0x%x\n", gIspDrvHandle);
        if (gIspDrvHandle)
            DrvIsp_IspMaskIntAll(gIspDrvHandle);
    }

    return size;
}

static unsigned int isp_poll(struct file *filp, poll_table *wait)
{
    unsigned int mask = 0;

    return mask;
}

static long int isp_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    int ret = 0;

    if (_IOC_TYPE(cmd) != ISP_IOCTL_MAGIC)
        return -ENOTTY;

    switch (cmd)
    {
    case IOCTL_ISP_INOUT_CONFIG:
    {
        IspInOutAttr_t attr;

        if (copy_from_user(&attr, (void __user *)arg, sizeof(attr)))
            BUG();
        return 0;
    }
    case IOCTL_ISP_POWER_OFF:
        DrvIsp_PowerOff(gIspDrvHandle, 0);
        break;
    case IOCTL_ISP_RAW_STORE:
    {
        IspRawCaptureCfg_t tCfg;

        if (copy_from_user(&tCfg, (void __user *)arg, sizeof(tCfg)))
            BUG();
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("ISP output wdma: W=%u , H=%u, BufAddr=0x%X\n", tCfg.nW, tCfg.nH, tCfg.nBufMiuAddr);
        break;
    }
    case IOCTL_ISP_RAW_FETCH:
    {
        IspRawFetchCfg_t tCfg;

        if (copy_from_user(&tCfg, (void __user *)arg, sizeof(tCfg)))
            BUG();
        return 0;
    }
    default:
        break;
    }

    return ret;
}

static int isp_suspend(struct platform_device *pdev, pm_message_t state)
{
    if (!pdev)
        return -EINVAL;

    DrvIsp_DeinitSwIfWdma(gIspDrvHandle);
    Isp_Clock_Suspend();

    return 0;
}

static int isp_resume(struct platform_device *pdev)
{
    if (!pdev)
        return -EINVAL;

    Isp_Clock_Resume();
    DrvIsp_InitSwIfWdma(gIspDrvHandle);

    return 0;
}

u32 g_u32PreSetClkRate = 0;
s32 g_s32PreSetClkIdx = -1;
module_param(g_u32PreSetClkRate, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
module_param(g_s32PreSetClkIdx, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);

static IspClk_t g_stIspClkCfg;

inline void *DrvIspModuleGetOfNode(struct platform_device *pdev)
{
    void *pvofnode;

    pvofnode = pdev->dev.of_node;
    return pvofnode;
}

int DrvIspModuleInitClk(struct platform_device *pdev, u32 u32MaxClkIdx)
{
    struct device_node *dev_node = NULL;
    struct clk *clock;
    int i;
    int num_parents;

    if (pdev)
        dev_node = DrvIspModuleGetOfNode(pdev);

    num_parents = CamOfClkGetParentCount(dev_node);

    g_stIspClkCfg.iClkEnable = 0;
    g_stIspClkCfg.iCurClkIdx = 0;
    g_stIspClkCfg.iMaxClkIdx = u32MaxClkIdx;
    g_stIspClkCfg.iCurClkRateHz = 0;

    for (i = 0; i < u32MaxClkIdx; i++)
    {
        if (i == 0)
        {
            clock = of_clk_get(dev_node, i);
            if (IS_ERR(clock))
            {
                if (IspLogGetEn() & 0x2)
                    CamOsPrintf("[%s] of_clk_get [%d] wrong\n", __FUNCTION__, i);
                break;
            }
            g_stIspClkCfg.pstClocks[i] = clock;

            clock = CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk;
            if (IS_ERR(clock))
            {
                if (IspLogGetEn() & 0x2)
                    CamOsPrintf("[%s] CamClkGetParentByIndex [%d] wrong\n", __FUNCTION__, i);
                break;
            }
            g_stIspClkCfg.iClkRateHz[i] = CamClkGetRate(clock);
        }
        else
        {
            clock = CamClkGetParentByIndex(__CamClkGetHw(g_stIspClkCfg.pstClocks[0]), i)->clk;
            if (IS_ERR(clock))
            {
                if (IspLogGetEn() & 0x2)
                    CamOsPrintf("[%s] CamClkGetParentByIndex [%d] wrong\n", __FUNCTION__, i);
                break;
            }
            g_stIspClkCfg.pstClocks[i] = g_stIspClkCfg.pstClocks[0];
            g_stIspClkCfg.iClkRateHz[i] = CamClkGetRate(clock);
        }

        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] init clock [%d] ok [%d] Hz\n", __FUNCTION__, i, g_stIspClkCfg.iClkRateHz[i]);
    }

    return 0;
}

int DrvIspModuleDeInitClk(struct platform_device *pdev)
{
    struct clk *clock;
    int i;

    for (i = 0; i < g_stIspClkCfg.iMaxClkIdx; i++)
    {
        if (i == 0)
        {
            clock = g_stIspClkCfg.pstClocks[i];
            if (clock)
            {
                clk_put(clock);
            }
        }
        g_stIspClkCfg.pstClocks[i] = NULL;
        g_stIspClkCfg.iClkRateHz[i] = 0;
    }

    g_stIspClkCfg.iClkEnable = 0;
    g_stIspClkCfg.iCurClkIdx = 0;
    g_stIspClkCfg.iMaxClkIdx = 0;
    g_stIspClkCfg.iCurClkRateHz = 0;

    return 0;
}

void DrvIspModuleSetClkRate(struct platform_device *pdev, u32 u32ClkRate)
{
    struct device_node *dev_node = NULL;
    struct clk *clock;
    int i;
    int ret;

    if (pdev)
        dev_node = DrvIspModuleGetOfNode(pdev);

    for (i = 0; i < g_stIspClkCfg.iMaxClkIdx; i++)
    {
        if (g_stIspClkCfg.iClkRateHz[i] == u32ClkRate)
            break;
    }

    if (i >= g_stIspClkCfg.iMaxClkIdx)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] Can't find clock idx, desired rate [%ld] Hz\n", __FUNCTION__, u32ClkRate);
        return;
    }

    g_stIspClkCfg.iCurClkIdx = i;
    g_stIspClkCfg.iCurClkRateHz = u32ClkRate;
    g_stIspClkCfg.iClkEnable = 1;

    if (dev_node)
    {
        clock = g_stIspClkCfg.pstClocks[i];
        if (clock == NULL)
            return;

        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] set clock [%d] ok [%ld] Hz\n", __FUNCTION__, i, u32ClkRate);
        CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk);
        CamClkSetRate(clock, g_stIspClkCfg.iCurClkRateHz);
        ret = CamClkPrepareEnable(clock);
    }
    else
    {
        DrvIsp_SetClockRate(u32ClkRate);
    }
}

inline void DrvIspModuleSetClkByIndex(struct platform_device *pdev, u32 u32ClkIdx)
{
    struct device_node *dev_node = NULL;
    struct clk *clock;
    int ret;

    if (pdev)
        dev_node = DrvIspModuleGetOfNode(pdev);

    if (g_stIspClkCfg.iMaxClkIdx == 0)
    {
        g_stIspClkCfg.iMaxClkIdx = DrvIsp_GetSupportClockNum();
    }

    if (u32ClkIdx >= g_stIspClkCfg.iMaxClkIdx)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] clock idx [%ld] over max [%d]\n", __FUNCTION__, u32ClkIdx, g_stIspClkCfg.iMaxClkIdx);
        return;
    }

    g_stIspClkCfg.iCurClkIdx = u32ClkIdx;
    g_stIspClkCfg.iCurClkRateHz = g_stIspClkCfg.iClkRateHz[u32ClkIdx];
    g_stIspClkCfg.iClkEnable = 1;

    if (dev_node)
    {
        clock = g_stIspClkCfg.pstClocks[u32ClkIdx];
        if (clock == NULL)
            return;

        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] set clock [%ld] ok [%d] Hz\n", __FUNCTION__, u32ClkIdx, g_stIspClkCfg.iCurClkRateHz);
        CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), u32ClkIdx)->clk);
        CamClkSetRate(clock, g_stIspClkCfg.iCurClkRateHz);
        ret = CamClkPrepareEnable(clock);
    }
    else
    {
        DrvIsp_SetClockRate(g_stIspClkCfg.iCurClkRateHz);
    }
}

inline void DrvIspModuleCloseClk(struct platform_device *pdev)
{
    struct device_node *dev_node = NULL;
    struct clk *clock;

    if (pdev)
        dev_node = DrvIspModuleGetOfNode(pdev);

    g_stIspClkCfg.iClkEnable = 0;

    if (dev_node)
    {
        clock = g_stIspClkCfg.pstClocks[g_stIspClkCfg.iCurClkIdx];
        if (clock == NULL)
            return;

        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] close clock [%d] ok\n", __FUNCTION__, g_stIspClkCfg.iCurClkIdx);
        CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
        CamClkDisableUnprepare(clock);
    }
    else
    {
        DrvIsp_SetClockRate(0);
    }
}

void DrvIspModuleClkInit(void)
{
    u32 u32DefClkIdx = 0;
    u32 u32DefClkRate = 0;

    DrvIspModuleInitClk(isp_device, DrvIsp_GetSupportClockNum());

    if (g_u32PreSetClkRate == 0 && g_s32PreSetClkIdx == -1)
        u32DefClkRate = DrvIsp_GetDefaultClock(&u32DefClkIdx);

    if (g_u32PreSetClkRate)
    {
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] Use Preset Rate [%ld]\n", __FUNCTION__, g_u32PreSetClkRate);
        DrvIspModuleSetClkRate(isp_device, g_u32PreSetClkRate);
    }
    else if (g_s32PreSetClkIdx != -1)
    {
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] Use Preset Idx [%ld]\n", __FUNCTION__, g_s32PreSetClkIdx);
        DrvIspModuleSetClkByIndex(isp_device, g_s32PreSetClkIdx);
    }
    else
    {
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("[%s] Use Default Clk [%ld]\n", __FUNCTION__, u32DefClkRate);
        DrvIspModuleSetClkRate(isp_device, u32DefClkRate);
    }
}

void DrvIspModuleClkDeInit(void)
{
    DrvIspModuleCloseClk(isp_device);
    DrvIspModuleDeInitClk(isp_device);
}

void DrvIspModulePreSetClkRate(u32 u32ClockRate)
{
    g_u32PreSetClkRate = u32ClockRate;
}

inline void DrvIspModulePreSetClkIdx(s32 s32ClockIdx)
{
    g_s32PreSetClkIdx = s32ClockIdx;
}

u32 DrvIspModuleGetClkRate(void)
{
    u32 u32DefClkIdx = 0;

    if (g_u32PreSetClkRate == 0 && g_s32PreSetClkIdx == -1)
        return DrvIsp_GetDefaultClock(&u32DefClkIdx);

    return g_stIspClkCfg.iCurClkRateHz;
}

s32 DrvIspModuleGetClkIndex(void)
{
    u32 u32DefClkIdx = 0;

    if (g_u32PreSetClkRate == 0 && g_s32PreSetClkIdx == -1)
    {
        DrvIsp_GetDefaultClock(&u32DefClkIdx);
        return u32DefClkIdx;
    }
    else if (g_s32PreSetClkIdx == -1)
    {
        return g_stIspClkCfg.iCurClkIdx;
    }

    return g_s32PreSetClkIdx;
}

inline void IspClkGenInit(struct platform_device *pdev, s32 s32ClkIdx)
{
    DrvIspModulePreSetClkIdx(s32ClkIdx);
    DrvIspModuleClkInit();
}

inline void IspClkGenDeinit(struct platform_device *pdev)
{
    DrvIspModuleClkDeInit();
}

inline int Isp_Clock_Suspend(void)
{
    if (gbIspClockResumeState == 1)
    {
        IspClkGenDeinit(isp_device);
        gbIspClockResumeState = 0;
    }
    else
    {
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("ISP clock suspend state already!!!\n");
    }

    return 0;
}

inline int Isp_Clock_Resume(void)
{
    if (gbIspClockResumeState == 0)
    {
        IspClkGenInit(isp_device, DrvIspModuleGetClkIndex());
        gbIspClockResumeState = 1;
    }
    else
    {
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("ISP clock resume state already!!!\n");
    }

    return 0;
}

static int isp_probe(struct platform_device *pdev)
{
    int err;
    int ret;
    isp_dev_data *data;
    u32 u32PreClkIdx = 0;
    s32 s32CurClkIdx;

    data = kzalloc(sizeof(isp_dev_data), GFP_KERNEL);
    if (data == NULL)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, 820);
        return -ENOENT;
    }

    isp_device = pdev;

    CamofPropertyReadU32(pdev->dev.of_node, "clock-frequency-index", &u32PreClkIdx);
    s32CurClkIdx = 3;
    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[s32CurClkIdx] = %d\n", s32CurClkIdx);
    IspClkGenInit(pdev, s32CurClkIdx);
    gbIspClockResumeState = 1;

    data->isp_dev.minor = MISC_DYNAMIC_MINOR;
    data->isp_dev.name = "isp";
    data->isp_dev.fops = &isp_fops;
    data->isp_dev.parent = &pdev->dev;
    misc_register(&data->isp_dev);

    ret = alloc_chrdev_region(&dev_no, 0, 1, "isp0");
    if (ret < 0)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("isp major number allocation is failed\n");
    }

    dev = MKDEV(MAJOR(dev_no), 0);
    data->sysfs_dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, dev, NULL, "isp0");
    CamSysfsCreateLink(&pdev->dev.parent->kobj, &data->sysfs_dev->kobj, "isp0");
    pdev->dev.platform_data = data;
    data->sysfs_dev->platform_data = data;

    gIspDrvHandle = DrvIsp_Open();

    g_IspIsrNum = CamIrqOfParseAndMap(pdev->dev.of_node, 0);
    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[ISP] Request IRQ: %d, %d\n", g_IspIsrNum, 57);

    isp_create_attr_file(data->sysfs_dev);

    return 0;
}

static int isp_remove(struct platform_device *pdev)
{
    isp_dev_data *data = pdev->dev.platform_data;
    struct attribute link = {.name = "isp0"};

    if (g_IspIsrRequested >= 0)
    {
        CamOsIrqSetAffinityHint(g_IspIsrRequested, NULL);
        free_irq(g_IspIsrRequested, NULL);
        g_IspIsrRequested = -1;
    }

    if (gIspDrvHandle)
    {
        DrvIsp_Close(gIspDrvHandle);
        gIspDrvHandle = NULL;
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("[%s], DrvIsp_Closed\n", __FUNCTION__);
    }

    IspClkGenDeinit(pdev);
    gbIspClockResumeState = 0;

    isp_remove_bin_file(data->sysfs_dev);
    CamSysfsRemoveFile(&pdev->dev.parent->kobj, &link);
    misc_deregister(&data->isp_dev);
    CamDeviceDestroy(msys_get_sysfs_class(), dev);
    unregister_chrdev_region(dev, 1);
    kfree(data);

    return 0;
}

int Isp_Driver_Init(void)
{
    int ret;

    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[%s]\n", __FUNCTION__);
    IspDriverEarlyInit();
    ret = CamPlatformDriverRegister(&isp_driver);
    if (ret)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] Driver register fail !!!\n", __FUNCTION__);
    }

    return ret;
}

void Isp_Driver_Exit(void)
{
    CamPlatformDriverUnregister(&isp_driver);
    IspDriverFinalRelease();
    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[%s]\n", __FUNCTION__);
}

module_init(Isp_Driver_Init);
module_exit(Isp_Driver_Exit);
