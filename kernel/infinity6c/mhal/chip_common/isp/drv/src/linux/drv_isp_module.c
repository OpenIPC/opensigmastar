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
#include "../../../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../hal/infinity6c/pub/hal_isp.h"
#include "../../../../mload/hal/infinity6c/inc/hal_mload.h"
#include "../../pub/drv_isp_shadow.h"
#include "../../pub/drv_isp.h"
#include "../../inc/isplog.h"
#include "../../inc/drv_isp_private.h"
#include "cam_os_wrapper.h"

#define ISP_IOCTL_MAGIC 'I'
#define MAX_ISP_DEV_NUM 1

#define ISP_MOD_LOG(level, fmt, ...)         \
    do                                       \
    {                                        \
        if (IspLogGetEn() & (level))         \
            CamOsPrintf(fmt, ##__VA_ARGS__); \
    } while (0)
#define ISP_LOG(fmt, ...)  ISP_MOD_LOG(0x1, fmt, ##__VA_ARGS__)
#define ISP_ERR(fmt, ...)  ISP_MOD_LOG(0x2, fmt, ##__VA_ARGS__)
#define ISP_INFO(fmt, ...) ISP_MOD_LOG(0x8, KERN_WARNING fmt, ##__VA_ARGS__)

struct IspDevData_s
{
    struct miscdevice isp_dev;
    struct device *sysfs_dev;
    u8 misc_ok;
};

typedef struct IspDevData_s IspDevData_t;

struct IspClk_s
{
    struct clk *pstClocks[8];
    int iClkRateHz[8];
    int iClkEnable;
    int iCurClkIdx;
    int iMaxClkIdx;
    int iCurClkRateHz;
};

typedef struct IspClk_s IspClk_t;

extern u32 g_u32IspHalLogFlag;
extern u32 g_u32IspHalTnrDscRingLines;
extern u32 g_u32IspHalIntDbgFlag;
extern u32 g_u32IspHalRotHblk;
extern u32 g_u32IspRstDelay;

void IspDriverEarlyInit(u32 nDevId);
void IspDriverFinalRelease(u32 nDevId);
int DrvIspISR(u32 nDevId, void *pParam, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);
int DrvIspInitSwIfWdma(ISP_DRV_HANDLE handle);
int DrvIspDeinitSwIfWdma(ISP_DRV_HANDLE handle);
int DrvIspForceIpReset(u32 nDevId, ISP_DRV_HANDLE handle, u32 u32ResetFlag);
int HalIspIrqResetIpByFlag(u32 nDevId, ISP_HAL_HANDLE hal, u32 *pResetFlag);
int DrvIspCreateAttrFile(u32 nDevId, struct device *dev);
void DrvIspRemoveBinFile(struct device *dev);


u32 IspSysRegV2R(void *virt);
void *IspSysGetRegBase(void);
int DrvIspGetIrqNum(u32 nDevId);
irqreturn_t TopIsp0Isr(int num, void *priv);
static int _Isp0Open(struct inode *inode, struct file *fp);
static int _Isp0Release(struct inode *inode, struct file *fp);
static ssize_t _Isp0Fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t _Isp0Fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static unsigned int _Isp0Poll(struct file *filp, poll_table *wait);
static long int _Isp0Ioctl(struct file *fp, unsigned int cmd, long unsigned int arg);
static int _Isp0Suspend(struct platform_device *pdev, pm_message_t state);
static int _Isp0Resume(struct platform_device *pdev);
inline void *DrvIspModuleGetOfNode(struct platform_device *pdev);
int DrvIspModuleInitClk(u32 nDevId, struct platform_device *pdev, u32 u32MaxClkIdx);
int DrvIspModuleDeInitClk(u32 nDevId, struct platform_device *pdev);
void DrvIspModuleSetClkRate(u32 nDevId, struct platform_device *pdev, u32 u32ClkRate);
inline void DrvIspModuleSetClkByIndex(u32 nDevId, struct platform_device *pdev, u32 u32ClkIdx);
void DrvIspModuleCloseClk(u32 nDevId, struct platform_device *pdev);
void DrvIspModuleClkInit(u32 nDevId, struct platform_device *pdev);
void DrvIspModuleClkDeInit(u32 nDevId, struct platform_device *pdev);
void DrvIspModulePreSetClkRate(u32 nDevId, u32 u32ClockRate);
inline void DrvIspModulePreSetClkIdx(u32 nDevId, s32 s32ClockIdx);
u32 DrvIspModuleGetClkRate(u32 nDevId);
s32 DrvIspModuleGetClkIndex(u32 nDevId);
inline void IspClkGenInit(u32 nDevId, struct platform_device *pdev, s32 s32ClkIdx);
inline void IspClkGenDeinit(u32 nDevId, struct platform_device *pdev);
inline int IspClockSuspend(u32 nDevId, struct platform_device *pdev);
inline int IspClockResume(u32 nDevId, struct platform_device *pdev);
static int _Isp0Probe(struct platform_device *pdev);
static int _Isp0Remove(struct platform_device *pdev);
int Isp_Driver_Init(void);
void Isp_Driver_Exit(void);

static long unsigned int g_uRegBase = 0;
static unsigned int g_u32IspClockResumeState[1];
static int g_as32Major[1] __maybe_unused;
static dev_t g_astDevNo[1];
static dev_t g_astDev[1];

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
ISP_DRV_HANDLE g_pIspDrvHandle[1];
static int g_s32IspIsrNum[1];

int DrvIspGetIrqNum(u32 nDevId)
{
    return g_s32IspIsrNum[nDevId];
}
EXPORT_SYMBOL(DrvIspGetIrqNum);

irqreturn_t TopIsp0Isr(int num, void *priv)
{
    IspIrqStatus_e eStatus = E_ISP_IRQ_NONE;

    if (g_pIspDrvHandle[0])
    {
        if (g_s32IspIsrNum[0] & 0x8000)
            return IRQ_NONE;

        if (DrvIspISR(0, g_pIspDrvHandle[0], 0, &eStatus) == 0)
            return IRQ_HANDLED;
    }

    return IRQ_NONE;
}

static struct of_device_id g_stIsp0DeviceTableIds[] = {
    {.compatible = "isp"},
    {}
};
static struct platform_device *g_pstIspDevice[1];

static struct platform_driver g_stIsp0Driver = {
    .probe = _Isp0Probe,
    .remove = _Isp0Remove,
    .suspend = _Isp0Suspend,
    .resume = _Isp0Resume,
    .driver = {
        .name = "isp",
        .of_match_table = of_match_ptr(g_stIsp0DeviceTableIds),
    },
};

struct file_operations g_stIsp0FileOps = {
    .owner = THIS_MODULE,
    .open = _Isp0Open,
    .release = _Isp0Release,
    .read = _Isp0Fread,
    .write = _Isp0Fwrite,
    .unlocked_ioctl = _Isp0Ioctl,
    .poll = _Isp0Poll,
};

static int _Isp0Open(struct inode *inode, struct file *fp)
{
    u32 nDevId = 0;

    fp->private_data = g_pstIspDevice[nDevId]->dev.platform_data;

    return 0;
}

static int _Isp0Release(struct inode *inode, struct file *fp)
{
    fp->private_data = NULL;

    return 0;
}

static ssize_t _Isp0Fread(struct file *fp, char *buf, size_t size, loff_t *ppos)
{
    return 0;
}

static ssize_t _Isp0Fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos)
{
    char cmd[32] = "";
    char *ps8Kbuf;
    int param[5];
    u32 nDevId = 0;

    memset(param, 0, sizeof(param));
    ps8Kbuf = vmalloc(size + 1);
    if (!ps8Kbuf)
        return -ENOMEM;

    if (copy_from_user(ps8Kbuf, buf, size))
    {
        ISP_ERR("[%s] copy user data failed!!!\n", __FUNCTION__);
        vfree(ps8Kbuf);
        return 0;
    }

    ps8Kbuf[size] = '\0';
    sscanf(ps8Kbuf, "%31s %d %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3], &param[4]);
    ISP_LOG("[%s] CMD:%s PARAM:%d,%d,%d,%d,%d\n", __FUNCTION__, cmd, param[0], param[1], param[2], param[3], param[4]);
    vfree(ps8Kbuf);

    if (strcmp(cmd, "log_hal_en") == 0)
    {
        g_u32IspHalLogFlag = param[0];
        ISP_LOG("IspHalLogFlag=0x%x\n", g_u32IspHalLogFlag);
        return size;
    }

    if (strcmp(cmd, "wdr_param") == 0)
    {
        ISP_LOG("[WDR: Bg1X=%d, Bg1Y=%d, Bg2Ly2S=%d, Bg2Ly3S=%d]\n", param[0], param[1], param[2], param[3]);
        IspHalDbgWdrSetParam(param[0], param[1], param[2], param[3]);
        return size;
    }

    if (strcmp(cmd, "dsc_ring") == 0)
    {
        if ((u32)param[0] <= 2048)
            g_u32IspHalTnrDscRingLines = param[0];
        ISP_LOG("[Ring:%d]\n", g_u32IspHalTnrDscRingLines);
        return size;
    }

    if (strcmp(cmd, "int_hal_en") == 0)
    {
        g_u32IspHalIntDbgFlag = param[0];
        ISP_LOG("IspHalIntDbgFlag=0x%x\n", g_u32IspHalIntDbgFlag);
        return size;
    }

    if (strcmp(cmd, "rot_hblk") == 0)
    {
        g_u32IspHalRotHblk = param[0];
        ISP_LOG("RotHblk=0x%x\n", g_u32IspHalRotHblk);
        return size;
    }

    if (strcmp(cmd, "rst_delay") == 0)
    {
        g_u32IspRstDelay = param[0];
        ISP_LOG("RstDelay=%d\n", g_u32IspRstDelay);
        return size;
    }

    if (strcmp(cmd, "isp_reset") == 0)
    {
        ISP_LOG("Rst=0x%x[%d]\n", param[1], param[2]);

        if ((u32)param[0] >= ARRAY_SIZE(g_pIspDrvHandle) || !g_pIspDrvHandle[param[0]])
        {
            ISP_ERR("[%s] invalid device %d\n", __FUNCTION__, param[0]);
            return size;
        }

        if (param[2])
        {
            DrvIspHandle_t *isp = (DrvIspHandle_t *)g_pIspDrvHandle[param[0]];
            ISP_HAL_HANDLE hal = isp->hal;
            u32 u32Flag = param[1];

            HalIspIrqResetIpByFlag(param[0], hal, &u32Flag);
        }
        else
        {
            DrvIspForceIpReset(param[0], g_pIspDrvHandle[param[0]], param[1]);
        }
        return size;
    }

    if (strcmp(cmd, "isp_irq_mask") == 0)
    {
        ISP_LOG("== [ISP] IRQ MASK ALL ==, Drv_Handler = 0x%x\n", (u32)g_pIspDrvHandle[nDevId]);
        if (g_pIspDrvHandle[nDevId])
            DrvIspIspMaskIntAll(g_pIspDrvHandle[nDevId]);
    }

    return size;
}

static unsigned int _Isp0Poll(struct file *filp, poll_table *wait)
{
    unsigned int mask = 0;

    return mask;
}

static long int _Isp0Ioctl(struct file *fp, unsigned int cmd, long unsigned int arg)
{
    int ret = 0;

    if (_IOC_TYPE(cmd) != ISP_IOCTL_MAGIC)
        return -ENOTTY;

    return ret;
}

static int _Isp0Suspend(struct platform_device *pdev, pm_message_t state)
{
    u32 nDevId = 0;

    if (!pdev)
        return -EINVAL;

    DrvIspDeinitSwIfWdma(g_pIspDrvHandle[nDevId]);
    IspClockSuspend(nDevId, pdev);

    return 0;
}

static int _Isp0Resume(struct platform_device *pdev)
{
    u32 nDevId = 0;

    if (!pdev)
        return -EINVAL;

    IspClockResume(nDevId, pdev);
    DrvIspInitSwIfWdma(g_pIspDrvHandle[nDevId]);

    return 0;
}

u32 g_u32PreSetClkRate[1];
s32 g_s32PreSetClkIdx[1] = {-1};
static IspClk_t g_stIspClkCfg[1];
static IspClk_t g_stSclClkCfg[1];
static IspClk_t g_stDscEncClkCfg[1];
static IspClk_t g_stDscDecClkCfg[1];

inline void *DrvIspModuleGetOfNode(struct platform_device *pdev)
{
    void *pvofnode;

    pvofnode = pdev->dev.of_node;
    return pvofnode;
}

int DrvIspModuleInitClk(u32 nDevId, struct platform_device *pdev, u32 u32MaxClkIdx)
{
    struct device_node *pstDevNode = NULL;
    struct clk *clock;
    int i;
    int s32NumOfParents;

    if (pdev)
        pstDevNode = DrvIspModuleGetOfNode(pdev);

    s32NumOfParents = CamOfClkGetParentCount(pstDevNode);

    g_stIspClkCfg[nDevId].iClkEnable = 0;
    g_stIspClkCfg[nDevId].iCurClkIdx = 0;
    g_stIspClkCfg[nDevId].iMaxClkIdx = u32MaxClkIdx;
    g_stIspClkCfg[nDevId].iCurClkRateHz = 0;

    for (i = 0; i < u32MaxClkIdx; i++)
    {
        if (i == 0)
        {
            clock = of_clk_get(pstDevNode, i);
            if (IS_ERR(clock))
            {
                ISP_ERR("[%s] of_clk_get [%d] wrong\n", __FUNCTION__, i);
                break;
            }
            g_stIspClkCfg[nDevId].pstClocks[i] = clock;

            clock = CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk;
            if (IS_ERR(clock))
            {
                ISP_ERR("[%s] CamClkGetParentByIndex [%d] wrong\n", __FUNCTION__, i);
                break;
            }
            g_stIspClkCfg[nDevId].iClkRateHz[i] = CamClkGetRate(clock);
        }
        else
        {
            clock = CamClkGetParentByIndex(__CamClkGetHw(g_stIspClkCfg[nDevId].pstClocks[0]), i)->clk;
            if (IS_ERR(clock))
            {
                ISP_ERR("[%s] CamClkGetParentByIndex [%d] wrong\n", __FUNCTION__, i);
                break;
            }
            g_stIspClkCfg[nDevId].pstClocks[i] = g_stIspClkCfg[nDevId].pstClocks[0];
            g_stIspClkCfg[nDevId].iClkRateHz[i] = CamClkGetRate(clock);
        }

        ISP_INFO("[%s] init clock [%d] ok [%d] Hz\n", __FUNCTION__, i, g_stIspClkCfg[nDevId].iClkRateHz[i]);
    }

    if (s32NumOfParents > 1)
    {
        clock = of_clk_get(pstDevNode, 1);
        if (IS_ERR(clock))
        {
            ISP_ERR("[%s] of_clk_get [1] wrong\n", __FUNCTION__);
            return -1;
        }
        g_stSclClkCfg[nDevId].pstClocks[0] = clock;
        if (clock)
        {
            ISP_INFO("enable scl clk\n");
            CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
            CamClkPrepareEnable(clock);
        }
    }

    if (s32NumOfParents > 2)
    {
        clock = of_clk_get(pstDevNode, 2);
        if (IS_ERR(clock))
        {
            ISP_ERR("[%s] of_clk_get [%d] wrong\n", __FUNCTION__, 2);
            return -1;
        }
        g_stDscEncClkCfg[nDevId].pstClocks[0] = clock;
        if (clock)
        {
            ISP_INFO("enable dsc enc clk\n");
            CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
            CamClkPrepareEnable(clock);
        }

        clock = of_clk_get(pstDevNode, 3);
        if (IS_ERR(clock))
        {
            ISP_ERR("[%s] of_clk_get [%d] wrong\n", __FUNCTION__, 3);
            return -1;
        }
        g_stDscDecClkCfg[nDevId].pstClocks[0] = clock;
        if (clock)
        {
            ISP_INFO("enable dsc dec clk\n");
            CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
            CamClkPrepareEnable(clock);
        }
    }

    return 0;
}

int DrvIspModuleDeInitClk(u32 nDevId, struct platform_device *pdev)
{
    struct clk *clock;
    int i;
    struct device_node *pstDevNode = NULL;
    int s32NumOfParents;

    for (i = 0; i < g_stIspClkCfg[nDevId].iMaxClkIdx; i++)
    {
        if (i == 0)
        {
            clock = g_stIspClkCfg[nDevId].pstClocks[i];
            if (clock)
            {
                clk_put(clock);
            }
        }
        g_stIspClkCfg[nDevId].pstClocks[i] = NULL;
        g_stIspClkCfg[nDevId].iClkRateHz[i] = 0;
    }

    g_stIspClkCfg[nDevId].iClkEnable = 0;
    g_stIspClkCfg[nDevId].iCurClkIdx = 0;
    g_stIspClkCfg[nDevId].iMaxClkIdx = 0;
    g_stIspClkCfg[nDevId].iCurClkRateHz = 0;

    if (pdev)
        pstDevNode = DrvIspModuleGetOfNode(pdev);

    s32NumOfParents = CamOfClkGetParentCount(pstDevNode);
    if (s32NumOfParents > 1)
    {
        clock = g_stSclClkCfg[nDevId].pstClocks[0];
        if (clock)
            clk_put(clock);
        g_stSclClkCfg[nDevId].pstClocks[0] = NULL;
    }

    if (pdev)
        pstDevNode = DrvIspModuleGetOfNode(pdev);

    s32NumOfParents = CamOfClkGetParentCount(pstDevNode);
    if (s32NumOfParents > 2)
    {
        clock = g_stDscEncClkCfg[nDevId].pstClocks[0];
        if (clock)
            clk_put(clock);
        g_stDscEncClkCfg[nDevId].pstClocks[0] = NULL;

        clock = g_stDscDecClkCfg[nDevId].pstClocks[0];
        if (clock)
            clk_put(clock);
        g_stDscDecClkCfg[nDevId].pstClocks[0] = NULL;
    }

    return 0;
}

void DrvIspModuleSetClkRate(u32 nDevId, struct platform_device *pdev, u32 u32ClkRate)
{
    struct device_node *pstDevNode = NULL;
    struct clk *clock;
    int i;

    if (pdev)
        pstDevNode = DrvIspModuleGetOfNode(pdev);

    for (i = 0; i < g_stIspClkCfg[nDevId].iMaxClkIdx; i++)
    {
        if (g_stIspClkCfg[nDevId].iClkRateHz[i] == u32ClkRate)
            break;
    }

    if (i >= g_stIspClkCfg[nDevId].iMaxClkIdx)
    {
        ISP_ERR("[%s] Can't find clock idx, desired rate [%ld] Hz\n", __FUNCTION__, u32ClkRate);
        return;
    }

    g_stIspClkCfg[nDevId].iCurClkIdx = i;
    g_stIspClkCfg[nDevId].iCurClkRateHz = u32ClkRate;
    g_stIspClkCfg[nDevId].iClkEnable = 1;

    if (pstDevNode)
    {
        clock = g_stIspClkCfg[nDevId].pstClocks[i];
        if (clock == NULL)
            return;

        ISP_INFO("[%s] set clock [%d] ok [%ld] Hz\n", __FUNCTION__, i, u32ClkRate);
        CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk);
        CamClkSetRate(clock, g_stIspClkCfg[nDevId].iCurClkRateHz);
        CamClkPrepareEnable(clock);
    }
    else
    {
        DrvIspSetClockRate(nDevId, u32ClkRate);
    }
}

inline void DrvIspModuleSetClkByIndex(u32 nDevId, struct platform_device *pdev, u32 u32ClkIdx)
{
    struct device_node *pstDevNode = NULL;
    struct clk *clock;

    if (pdev)
        pstDevNode = DrvIspModuleGetOfNode(pdev);

    if (g_stIspClkCfg[nDevId].iMaxClkIdx == 0)
    {
        g_stIspClkCfg[nDevId].iMaxClkIdx = DrvIspGetSupportClockNum(nDevId);
    }

    if (u32ClkIdx >= g_stIspClkCfg[nDevId].iMaxClkIdx)
    {
        ISP_ERR("[%s] clock idx [%ld] over max [%d]\n", __FUNCTION__, u32ClkIdx, g_stIspClkCfg[nDevId].iMaxClkIdx);
        return;
    }

    g_stIspClkCfg[nDevId].iCurClkIdx = u32ClkIdx;
    g_stIspClkCfg[nDevId].iCurClkRateHz = g_stIspClkCfg[nDevId].iClkRateHz[u32ClkIdx];
    g_stIspClkCfg[nDevId].iClkEnable = 1;

    if (pstDevNode)
    {
        clock = g_stIspClkCfg[nDevId].pstClocks[u32ClkIdx];
        if (clock == NULL)
            return;

        ISP_INFO("[%s] set clock [%ld] ok [%d] Hz\n", __FUNCTION__, u32ClkIdx, g_stIspClkCfg[nDevId].iCurClkRateHz);
        CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), u32ClkIdx)->clk);
        CamClkSetRate(clock, g_stIspClkCfg[nDevId].iCurClkRateHz);
        CamClkPrepareEnable(clock);
    }
    else
    {
        DrvIspSetClockRate(nDevId, g_stIspClkCfg[nDevId].iCurClkRateHz);
    }
}

void DrvIspModuleCloseClk(u32 nDevId, struct platform_device *pdev)
{
    struct device_node *pstDevNode = NULL;
    struct clk *clock;
    int s32NumOfParents;

    if (pdev)
        pstDevNode = DrvIspModuleGetOfNode(pdev);

    g_stIspClkCfg[nDevId].iClkEnable = 0;

    if (pstDevNode)
    {
        clock = g_stIspClkCfg[nDevId].pstClocks[g_stIspClkCfg[nDevId].iCurClkIdx];
        if (clock)
        {
            ISP_INFO("[%s] close clock [%d] ok\n", __FUNCTION__, g_stIspClkCfg[nDevId].iCurClkIdx);
            CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
            CamClkDisableUnprepare(clock);
        }

        s32NumOfParents = CamOfClkGetParentCount(pstDevNode);
        if (s32NumOfParents > 1)
        {
            clock = g_stSclClkCfg[nDevId].pstClocks[0];
            if (clock)
            {
                ISP_INFO("disable scl clk\n");
                CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
                CamClkDisableUnprepare(clock);
            }
        }

        s32NumOfParents = CamOfClkGetParentCount(pstDevNode);
        if (s32NumOfParents > 2)
        {
            clock = g_stDscEncClkCfg[nDevId].pstClocks[0];
            if (clock)
            {
                ISP_INFO("disable dsc dnc clk\n");
                CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
                CamClkDisableUnprepare(clock);
            }

            clock = g_stDscDecClkCfg[nDevId].pstClocks[0];
            if (clock)
            {
                ISP_INFO("disable dsc dec clk\n");
                CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
                CamClkDisableUnprepare(clock);
            }
        }
    }
    else
    {
        DrvIspSetClockRate(nDevId, 0);
    }
}

void DrvIspModuleClkInit(u32 nDevId, struct platform_device *pdev)
{
    u32 u32DefClkIdx = 0;
    u32 u32DefClkRate = 0;

    DrvIspModuleInitClk(nDevId, pdev, DrvIspGetSupportClockNum(nDevId));

    if (g_u32PreSetClkRate[nDevId] == 0 && g_s32PreSetClkIdx[nDevId] == -1)
        u32DefClkRate = DrvIspGetDefaultClock(nDevId, &u32DefClkIdx);

    if (g_u32PreSetClkRate[nDevId])
    {
        ISP_INFO("[%s] Use Preset Rate [%ld]\n", __FUNCTION__, g_u32PreSetClkRate[nDevId]);
        DrvIspModuleSetClkRate(nDevId, pdev, g_u32PreSetClkRate[nDevId]);
    }
    else if (g_s32PreSetClkIdx[nDevId] != -1)
    {
        ISP_INFO("[%s] Use Preset Idx [%ld]\n", __FUNCTION__, g_s32PreSetClkIdx[nDevId]);
        DrvIspModuleSetClkByIndex(nDevId, pdev, g_s32PreSetClkIdx[nDevId]);
    }
    else
    {
        ISP_INFO("[%s] Use Default Clk [%ld]\n", __FUNCTION__, u32DefClkRate);
        DrvIspModuleSetClkRate(nDevId, pdev, u32DefClkRate);
    }
}

void DrvIspModuleClkDeInit(u32 nDevId, struct platform_device *pdev)
{
    DrvIspModuleCloseClk(nDevId, pdev);
    DrvIspModuleDeInitClk(nDevId, pdev);
}

void DrvIspModulePreSetClkRate(u32 nDevId, u32 u32ClockRate)
{
    g_u32PreSetClkRate[nDevId] = u32ClockRate;
}

inline void DrvIspModulePreSetClkIdx(u32 nDevId, s32 s32ClockIdx)
{
    g_s32PreSetClkIdx[nDevId] = s32ClockIdx;
}

u32 DrvIspModuleGetClkRate(u32 nDevId)
{
    u32 u32DefClkIdx = 0;

    if (g_u32PreSetClkRate[nDevId] == 0 && g_s32PreSetClkIdx[nDevId] == -1)
        return DrvIspGetDefaultClock(nDevId, &u32DefClkIdx);

    return g_stIspClkCfg[nDevId].iCurClkRateHz;
}

s32 DrvIspModuleGetClkIndex(u32 nDevId)
{
    u32 u32DefClkIdx = 0;

    if (g_u32PreSetClkRate[nDevId] == 0 && g_s32PreSetClkIdx[nDevId] == -1)
    {
        DrvIspGetDefaultClock(nDevId, &u32DefClkIdx);
        return u32DefClkIdx;
    }
    else if (g_s32PreSetClkIdx[nDevId] == -1)
    {
        return g_stIspClkCfg[nDevId].iCurClkIdx;
    }

    return g_s32PreSetClkIdx[nDevId];
}

inline void IspClkGenInit(u32 nDevId, struct platform_device *pdev, s32 s32ClkIdx)
{
    DrvIspModulePreSetClkIdx(nDevId, s32ClkIdx);
    DrvIspModuleClkInit(nDevId, pdev);
}

inline void IspClkGenDeinit(u32 nDevId, struct platform_device *pdev)
{
    DrvIspModuleClkDeInit(nDevId, pdev);
}

inline int IspClockSuspend(u32 nDevId, struct platform_device *pdev)
{
    if (g_u32IspClockResumeState[nDevId] == 1)
    {
        IspClkGenDeinit(nDevId, pdev);
        g_u32IspClockResumeState[nDevId] = 0;
    }
    else
    {
        ISP_LOG("ISP clock suspend state already!!!\n");
    }

    return 0;
}

inline int IspClockResume(u32 nDevId, struct platform_device *pdev)
{
    if (g_u32IspClockResumeState[nDevId] == 0)
    {
        IspClkGenInit(nDevId, pdev, DrvIspModuleGetClkIndex(nDevId));
        g_u32IspClockResumeState[nDevId] = 1;
    }
    else
    {
        ISP_LOG("ISP clock resume state already!!!\n");
    }

    return 0;
}

static int _Isp0Probe(struct platform_device *pdev)
{
    int err;
    int ret;
    IspDevData_t *data;
    u32 u32PreClkIdx = 0;
    s32 s32CurClkIdx;
    u32 nDevId = 0;
    char s8DevName[16];

    data = kzalloc(sizeof(IspDevData_t), GFP_KERNEL);
    if (data == NULL)
    {
        ISP_ERR("%s, line:%d error!\n", __FUNCTION__, 1259);
        return -ENOENT;
    }

    g_pstIspDevice[nDevId] = pdev;

    err = CamofPropertyReadU32(pdev->dev.of_node, "clock-frequency-index", &u32PreClkIdx);
    if (err)
        s32CurClkIdx = -1;
    else
        s32CurClkIdx = u32PreClkIdx;

    ISP_INFO("[_Isp0Probe][s32CurClkIdx] = %d\n", s32CurClkIdx);

    IspClkGenInit(nDevId, pdev, s32CurClkIdx);
    g_u32IspClockResumeState[nDevId] = 1;

    data->isp_dev.minor = MISC_DYNAMIC_MINOR;
    data->isp_dev.name = "isp";
    data->isp_dev.fops = &g_stIsp0FileOps;
    data->isp_dev.parent = &pdev->dev;
    data->misc_ok = misc_register(&data->isp_dev) == 0;
    if (!data->misc_ok)
        ISP_ERR("isp misc register failed\n");

    ret = alloc_chrdev_region(&g_astDevNo[nDevId], 0, 1, "isp0");
    if (ret < 0)
        ISP_ERR("isp major number allocation is failed\n");

    g_astDev[nDevId] = MKDEV(MAJOR(g_astDevNo[nDevId]), 0);

    strcpy(s8DevName, "isp0");
    data->sysfs_dev = CamDeviceCreate(msys_get_sysfs_class(), NULL, g_astDev[nDevId], NULL, s8DevName);
    if (IS_ERR(data->sysfs_dev))
    {
        ISP_ERR("isp sysfs device create failed\n");
        data->sysfs_dev = NULL;
    }

    pdev->dev.platform_data = data;
    if (data->sysfs_dev)
    {
        CamSysfsCreateLink(&pdev->dev.parent->kobj, &data->sysfs_dev->kobj, "isp0");
        data->sysfs_dev->platform_data = data;
    }

    g_pIspDrvHandle[nDevId] = DrvIspOpen(nDevId);
    g_s32IspIsrNum[nDevId] = CamIrqOfParseAndMap(pdev->dev.of_node, 0);
    ISP_INFO("[ISP] Request IRQ: %d\n", g_s32IspIsrNum[nDevId]);

    ret = DrvIspCreateAttrFile(nDevId, data->sysfs_dev);
    if (ret == -EINVAL)
        ISP_ERR("[ISP] Create isp attr file fail!!!\n");

    return 0;
}

static int _Isp0Remove(struct platform_device *pdev)
{
    IspDevData_t *data = pdev->dev.platform_data;
    u32 nDevId = 0;

    if (g_pIspDrvHandle[nDevId])
    {
        DrvIspClose(nDevId, g_pIspDrvHandle[nDevId]);
        g_pIspDrvHandle[nDevId] = NULL;
        ISP_LOG("[%s], DrvIsp_Closed\n", __FUNCTION__);
    }

    IspClkGenDeinit(nDevId, pdev);
    g_u32IspClockResumeState[nDevId] = 0;

    if (data->sysfs_dev)
        DrvIspRemoveBinFile(data->sysfs_dev);
    if (data->misc_ok)
        misc_deregister(&data->isp_dev);
    if (data->sysfs_dev)
    {
        CamSysfsDeleteLink(&pdev->dev.parent->kobj, &data->sysfs_dev->kobj, "isp0");
        CamDeviceDestroy(msys_get_sysfs_class(), g_astDev[nDevId]);
    }
    unregister_chrdev_region(g_astDev[nDevId], 1);
    kfree(data);

    return 0;
}

int Isp_Driver_Init(void)
{
    int ret;

    ISP_INFO("[%s]\n", __FUNCTION__);

    IspDriverEarlyInit(0);

    ret = CamPlatformDriverRegister(&g_stIsp0Driver);
    if (ret)
        ISP_ERR("[%s] ISP0 Driver register fail !!!\n", __FUNCTION__);

    return ret;
}

void Isp_Driver_Exit(void)
{
    CamPlatformDriverUnregister(&g_stIsp0Driver);
    IspDriverFinalRelease(0);
    ISP_INFO("[%s]\n", __FUNCTION__);
}
