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
#include "../../../../common/mhal_common.h"
#include "../../pub/drv_isp_ioctls.h"
#include "../../../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../mload/hal/infinity6b0/inc/hal_mload.h"
#include "../../pub/drv_isp_shadow.h"
#include "../../pub/drv_isp.h"
#include "../../inc/isplog.h"
#include "cam_os_wrapper.h"
#include "ms_msys.h"
#include "cam_sysfs.h"
#include "cam_clkgen.h"

int DrvIsp_SetHistoAttr(ISP_DRV_HANDLE handle, u32 InWidth, u32 InHeight, ISP_HISTO_ATTR *pAttr, ISP_HISTO_WIN *pStaWin);
int DrvIsp_GetAfROIMode(ISP_DRV_HANDLE handle, volatile ISP_AF_ROI_MODE *pmode, u32 *pvertical_block_number);
int DrvIsp_GetAfYParam(ISP_DRV_HANDLE handle, u8 *r, u8 *g, u8 *b);
int DrvIsp_GetAfSource(ISP_DRV_HANDLE handle, u8 *select);
int DrvIsp_GetAfWin(ISP_DRV_HANDLE handle, ISP_AF_WIN *pAfWin, int idx);
int DrvIsp_GetAfFilterAttr(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTER_ATTR *paf_filter_attr);
int DrvIsp_GetAfFilterSq(ISP_DRV_HANDLE handle, volatile ISP_AF_FILTERSQ *paf_filtersq);
int DrvIsp_InitHw(ISP_DRV_HANDLE handle);
int DrvIsp_ReadWDRTbl(ISP_DRV_HANDLE handle, HalIspRegShadow_t *pIspShd, ISP_SHAD_ENUM BlkInd);
int DrvIsp_IMI_Enable(ISP_DRV_HANDLE handle, MS_BOOL bIMI_En);
int DrvIsp_IMI_ReservedSize(void);
int DrvIsp_DNRMIUSel(ISP_DRV_HANDLE handle, u32 dnr_engine, u16 dnr_miu_sel);
int DrvIsp_ROTSetFramePeriod(ISP_DRV_HANDLE handle, u32 frame_period_by_us, u16 u16InWidth, u16 u16InHeight);
void DrvIsp_WDRSetWdrGlobalSize(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height);
void DrvIsp_WDRSetWdrLocalSize(ISP_DRV_HANDLE handle, u16 u16Width, u16 u16Height);
int DrvIsp_WDRReadDefogStatic(ISP_DRV_HANDLE handle, u16 *pdefog_statis);
u32 DrvIsp_GetIspInputMask(ISP_DRV_HANDLE handle, u32 ch);
int DrvIsp_AWB_SourceSelect(ISP_DRV_HANDLE handle, ISP_AWB_SOURCE_SELECT eSource);
u32 DrvIsp_GetDbgRotBaseAddr(ISP_DRV_HANDLE handle);
u32 DrvIsp_GetDbgInputLineCnt(ISP_DRV_HANDLE handle);
void DrvIsp_Dump_Reg(u16 BankNo);
int DrvIsp_RawStorePipeTrigger(ISP_DRV_HANDLE handle, unsigned int nChannel);
int DrvIsp_DMA_FbcVsyncSelection(ISP_DRV_HANDLE handle, IspWdmaFbcVsyncSelection eSelection);
int DrvIsp_DMA_FbcInit(ISP_DRV_HANDLE handle, ISP_DATAPRECISION eDataPrecision);
void IspDriverThreadWqFlush(void);
int DrvIsp_IrqRotProcFramePeriod(ISP_DRV_HANDLE handle);

#define ISP_IOCTL_MAGIC             'I'
#define IOCTL_ISP_INOUT_CONFIG      _IO(ISP_IOCTL_MAGIC, 0x1)
#define IOCTL_ISP_POWER_OFF         _IO(ISP_IOCTL_MAGIC, 0x2)
#define IOCTL_ISP_RAW_STORE         _IO(ISP_IOCTL_MAGIC, 0x8)
#define IOCTL_ISP_RAW_FETCH         _IO(ISP_IOCTL_MAGIC, 0x9)

int DrvIsp_GetStatisBufInfo(ISP_DRV_HANDLE handle, IspAllStats_t *pInfo);
int DrvIsp_SetWdrClk(ISP_DRV_HANDLE handle, unsigned int OnOff);
int DrvIsp_SetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId, short unsigned int nFenceID);
short unsigned int DrvIsp_GetRdmaFenceID(ISP_DRV_HANDLE handle, IspDmaId_e eIspDmaId);
unsigned int DrvIsp_GetIrqsCnt(unsigned int nId);
unsigned int DrvIsp_GetFrameDoneIrqsCnt(unsigned int nCh);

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

unsigned int IspSysRegV2R(void *virt);
void *IspSysGetRegBase(void);
irqreturn_t isp_ISR(int num, void *priv);
int DrvIsp_GetIrqNum(void);
static int isp_open(struct inode *inode, struct file *fp);
static int isp_release(struct inode *inode, struct file *fp);
static ssize_t isp_fread(struct file *fp, char *buf, size_t size, loff_t *ppos);
static ssize_t isp_fwrite(struct file *fp, const char *buf, size_t size, loff_t *ppos);
static unsigned int isp_poll(struct file *filp, poll_table *wait);
static long int isp_ioctl(struct file *fp, unsigned int cmd, long unsigned int arg);
static int isp_suspend(struct platform_device *pdev, pm_message_t state);
static int isp_resume(struct platform_device *pdev);
inline void *DrvIspModuleGetOfNode(struct platform_device *pdev);
int DrvIspModuleInitClk(struct platform_device *pdev, unsigned int u32MaxClkIdx);
int DrvIspModuleDeInitClk(struct platform_device *pdev);
void DrvIspModuleSetClkRate(struct platform_device *pdev, unsigned int u32ClkRate);
void DrvIspModuleSetClkByIndex(struct platform_device *pdev, unsigned int u32ClkIdx);
void DrvIspModuleCloseClk(struct platform_device *pdev);
void DrvIspModuleClkInit(void);
void DrvIspModuleClkDeInit(void);
void DrvIspModulePreSetClkRate(unsigned int u32ClockRate);
inline void DrvIspModulePreSetClkIdx(int s32ClockIdx);
unsigned int DrvIspModuleGetClkRate(void);
int DrvIspModuleGetClkIndex(void);
inline void IspClkGenInit(struct platform_device *pdev, int s32ClkIdx);
inline void IspClkGenDeinit(struct platform_device *pdev);
int Isp_Clock_Suspend(void);
int Isp_Clock_Resume(void);
static int isp_probe(struct platform_device *pdev);
static int isp_remove(struct platform_device *pdev);
int Isp_Driver_Init(void);
inline void Isp_Driver_Exit(void);

static long unsigned int g_uRegBase;
static unsigned int gbIspClockResumeState;
static int Major;
static dev_t dev_no;
static dev_t dev;

ISP_DRV_HANDLE gIspDrvHandle;
static int g_IspIsrNum;
static bool g_bIspIsrRequested;
static struct of_device_id isp_dt_ids[2] = {{"", "", "isp"}};
static struct platform_device *isp_device;
static struct platform_driver isp_driver = {isp_probe, isp_remove, NULL, isp_suspend, isp_resume, {"isp", NULL, NULL, NULL, 0, PROBE_DEFAULT_STRATEGY, isp_dt_ids}};
struct file_operations isp_fops = {NULL, NULL, isp_fread, isp_fwrite, NULL, NULL, NULL, NULL, isp_poll, isp_ioctl, NULL, NULL, isp_open, NULL, isp_release};
unsigned int g_u32PreSetClkRate;
int g_s32PreSetClkIdx = -1;
static IspClk_t g_stIspClkCfg;

unsigned int IspSysRegV2R(void *virt)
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

irqreturn_t isp_ISR(int num, void *priv)
{
    if (!gIspDrvHandle)
        return IRQ_NONE;
    if (DrvIspISR(gIspDrvHandle) != 0)
        return IRQ_NONE;
    return IRQ_HANDLED;
}

int DrvIsp_GetIrqNum(void)
{
    return g_IspIsrNum;
}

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
    char cmd[32] = "";
    int param[4];
    char *k_buf;

    memset(param, 0, sizeof(param));
    k_buf = vzalloc(size + 1);
    if (!k_buf)
        return -ENOMEM;
    if (copy_from_user(k_buf, buf, size))
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("[%s] copy user data failed!!!\n", __FUNCTION__);
        vfree(k_buf);
        return 0;
    }

    sscanf(k_buf, "%31s %d %d %d %d", cmd, &param[0], &param[1], &param[2], &param[3]);
    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[%s] CMD:%s PARAM:%d,%d,%d %d\n", __FUNCTION__, cmd, param[0], param[1], param[2], param[3]);
    vfree(k_buf);

    if (strcmp(cmd, "log_en") == 0)
    {
        IspLogSetEn(param[0], param[1]);
        return size;
    }

    if (strcmp(cmd, "isp_isr") == 0 && !g_bIspIsrRequested)
    {
        if (IspLogGetEn() & 0x1)
            CamOsPrintf("== [ISP] Register ISR ==\n");
        if (request_irq(g_IspIsrNum, isp_ISR, 0, "isp interrupt", NULL))
        {
            if (IspLogGetEn() & 0x2)
                CamOsPrintf("[ISP] isp interrupt failed\n");
        }
        else
        {
            g_bIspIsrRequested = true;
        }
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
            return -EFAULT;
        return 0;
    }
    case IOCTL_ISP_POWER_OFF:
        DrvIsp_PowerOff(gIspDrvHandle, 0);
        break;
    case IOCTL_ISP_RAW_STORE:
    {
        IspRawCaptureCfg_t tCfg;

        if (copy_from_user(&tCfg, (void __user *)arg, sizeof(tCfg)))
            return -EFAULT;
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("ISP output wdma: W=%u , H=%u, BufAddr=0x%X\n", tCfg.nW, tCfg.nH, tCfg.nBufMiuAddr);
        break;
    }
    case IOCTL_ISP_RAW_FETCH:
    {
        IspRawFetchCfg_t tCfg;

        if (copy_from_user(&tCfg, (void __user *)arg, sizeof(tCfg)))
            return -EFAULT;
        return 0;
    }
    default:
        break;
    }

    return ret;
}

static int isp_suspend(struct platform_device *pdev, pm_message_t state)
{
    if (pdev != NULL)
    {
        Isp_Clock_Suspend();
        return 0;
    }
    return -0x16;
}

static int isp_resume(struct platform_device *pdev)
{
    if (pdev != NULL)
    {
        Isp_Clock_Resume();
        return 0;
    }
    return -0x16;
}

inline void *DrvIspModuleGetOfNode(struct platform_device *pdev)
{
    void *pvofnode;

    pvofnode = pdev->dev.of_node;
    return pvofnode;
}

int DrvIspModuleInitClk(struct platform_device *pdev, unsigned int u32MaxClkIdx)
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

void DrvIspModuleSetClkRate(struct platform_device *pdev, unsigned int u32ClkRate)
{
    u32 uVar1;
    void *pvVar2;
    struct clk **ppcVar3;
    struct device_node *pdVar4;
    struct clk *p0;
    u32 uVar5;

    if (pdev == NULL)
    {
        pdVar4 = NULL;
    }
    else
    {
        pdVar4 = (pdev->dev).of_node;
    }
    uVar5 = 0;
    ppcVar3 = g_stIspClkCfg.pstClocks + 7;
    while( true )
    {
        if (g_stIspClkCfg.iMaxClkIdx <= (int)uVar5)
        {
            uVar5 = IspLogGetEn();
            if (-1 < (int)(uVar5 << 0x1e))
            {
                return;
            }
            CamOsPrintf("[%s] Can\'t find clock idx, desired rate [%ld] Hz\n",__FUNCTION__, u32ClkRate);
            return;
        }
        ppcVar3 = ppcVar3 + 1;
        if ((struct clk *)u32ClkRate == *ppcVar3) break;
        uVar5 = uVar5 + 1;
    }
    g_stIspClkCfg.iClkEnable = 1;
    g_stIspClkCfg.iCurClkIdx = uVar5;
    g_stIspClkCfg.iCurClkRateHz = u32ClkRate;
    if (pdVar4 == NULL)
    {
        DrvIsp_SetClockRate(u32ClkRate);
        return;
    }
    p0 = g_stIspClkCfg.pstClocks[uVar5];
    if (p0 == NULL)
    {
        g_stIspClkCfg.iClkEnable = 1;
        return;
    }
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1c) < 0)
    {
        CamOsPrintf("[%s] set clock [%d] ok [%ld] Hz\n",__FUNCTION__,uVar5,u32ClkRate);
    }
    pvVar2 = __CamClkGetHw(p0);
    pvVar2 = CamClkGetParentByIndex(pvVar2,uVar5);
    CamClkSetParent(p0,*(void **)((int)pvVar2 + 4));
    CamClkSetRate(p0,g_stIspClkCfg.iCurClkRateHz);
    uVar5 = CamClkPrepare(p0);
    if (uVar5 != 0)
    {
        return;
    }
    uVar5 = CamClkEnable(p0);
    if (uVar5 == 0)
    {
        return;
    }
    CamClkUnprepare(p0);
}

void DrvIspModuleSetClkByIndex(struct platform_device *pdev, unsigned int u32ClkIdx)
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

void DrvIspModuleCloseClk(struct platform_device *pdev)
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

void DrvIspModulePreSetClkRate(unsigned int u32ClockRate)
{
    g_u32PreSetClkRate = u32ClockRate;
}

inline void DrvIspModulePreSetClkIdx(int s32ClockIdx)
{
    g_s32PreSetClkIdx = s32ClockIdx;
}

unsigned int DrvIspModuleGetClkRate(void)
{
    u32 u32DefClkIdx = 0;

    if (g_u32PreSetClkRate == 0 && g_s32PreSetClkIdx == -1)
        return DrvIsp_GetDefaultClock(&u32DefClkIdx);

    return g_stIspClkCfg.iCurClkRateHz;
}

int DrvIspModuleGetClkIndex(void)
{
    u32 local_c;

    local_c = 0;
    if (g_u32PreSetClkRate == 0 && g_s32PreSetClkIdx == -1)
    {
        DrvIsp_GetDefaultClock(&local_c);
        return local_c;
    }
    return g_stIspClkCfg.iCurClkIdx;
}

inline void IspClkGenInit(struct platform_device *pdev, int s32ClkIdx)
{
    DrvIspModulePreSetClkIdx(s32ClkIdx);
    DrvIspModuleClkInit();
}

inline void IspClkGenDeinit(struct platform_device *pdev)
{
    DrvIspModuleClkDeInit();
}

int Isp_Clock_Suspend(void)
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

int Isp_Clock_Resume(void)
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
    isp_dev_data *data;
    u32 u32PreClkIdx = 0;
    s32 s32CurClkIdx = -1;

    data = kzalloc(sizeof(isp_dev_data), GFP_KERNEL);
    if (data == NULL)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("%s, line:%d error!\n", __FUNCTION__, 0x31a);
        return -ENOENT;
    }
    isp_device = pdev;
    if (CamofPropertyReadU32(pdev->dev.of_node, "clock-frequency-index", &u32PreClkIdx) == 0)
        s32CurClkIdx = u32PreClkIdx;
    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[s32CurClkIdx] = %d\n", s32CurClkIdx);
    IspClkGenInit(pdev, s32CurClkIdx);
    gbIspClockResumeState = 1;
    data->isp_dev.minor = MISC_DYNAMIC_MINOR;
    data->isp_dev.name = "isp";
    data->isp_dev.fops = &isp_fops;
    data->isp_dev.parent = &pdev->dev;
    misc_register(&data->isp_dev);
    if (alloc_chrdev_region(&dev_no, 0, 1, "isp0") < 0)
    {
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("isp major number allocation is failed\n");
    }
    Major = MAJOR(dev_no);
    dev = MKDEV(Major, 0);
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
    void *p0_00;

    p0_00 = (pdev->dev).platform_data;
    if (g_bIspIsrRequested)
    {
        free_irq(g_IspIsrNum, NULL);
        g_bIspIsrRequested = false;
    }
    if (gIspDrvHandle != (ISP_DRV_HANDLE)0x0)
    {
        DrvIsp_Close(gIspDrvHandle);
        gIspDrvHandle = (ISP_DRV_HANDLE)0x0;
    }
    DrvIspModuleClkDeInit();
    gbIspClockResumeState = 0;
    isp_remove_bin_file(*(struct device **)((int)p0_00 + 0x28));
    misc_deregister(p0_00);
    CamDeviceDestroy(msys_get_sysfs_class(),dev);
    unregister_chrdev_region(dev,1);
    kfree(p0_00);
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

inline void Isp_Driver_Exit(void)
{
    CamPlatformDriverUnregister(&isp_driver);
    IspDriverFinalRelease();
    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[%s]\n", __FUNCTION__);
}

EXPORT_SYMBOL(DrvIsp_GetIrqNum);
module_param(g_u32PreSetClkRate, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
module_param(g_s32PreSetClkIdx, int, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
module_init(Isp_Driver_Init);
module_exit(Isp_Driver_Exit);
EXPORT_SYMBOL(DrvIsp_Suspend);
EXPORT_SYMBOL(DrvIsp_Resume);
EXPORT_SYMBOL(DrvIsp_ChangeCmdqIF);
EXPORT_SYMBOL(DrvIsp_ClrCmdqIrq);
EXPORT_SYMBOL(DrvIsp_MaskCmdqIrq);
EXPORT_SYMBOL(DrvIsp_ForceCmdqIrq);
EXPORT_SYMBOL(DrvIsp_PollCmdqIrq);
EXPORT_SYMBOL(DrvIsp_GetCmdqBuffSizePerFrame);
EXPORT_SYMBOL(DrvIsp_GetIspCmdqTrigBusId);
EXPORT_SYMBOL(DrvIsp_GetHandle);
EXPORT_SYMBOL(DrvIsp_RegisterCallback);
EXPORT_SYMBOL(DrvIsp_SetAeWin);
EXPORT_SYMBOL(DrvIsp_SetAwbWin);
EXPORT_SYMBOL(DrvIsp_SetHistoAttr);
EXPORT_SYMBOL(DrvIsp_SetHistoWins);
EXPORT_SYMBOL(DrvIsp_GetHistoWins);
EXPORT_SYMBOL(DrvIsp_SetAfROIMode);
EXPORT_SYMBOL(DrvIsp_GetAfROIMode);
EXPORT_SYMBOL(DrvIsp_SetAfWin);
EXPORT_SYMBOL(DrvIsp_GetAfWin);
EXPORT_SYMBOL(DrvIsp_SetAfFilterAttr);
EXPORT_SYMBOL(DrvIsp_GetAfFilterAttr);
EXPORT_SYMBOL(DrvIsp_SetAfFilterSq);
EXPORT_SYMBOL(DrvIsp_GetAfFilterSq);
EXPORT_SYMBOL(DrvIsp_InOutModeConfig);
EXPORT_SYMBOL(DrvIsp_ConfigIspPipeSrcMux);
EXPORT_SYMBOL(DrvIsp_PowerOn);
EXPORT_SYMBOL(DrvIsp_PowerOff);
EXPORT_SYMBOL(DrvIsp_ResetIp);
EXPORT_SYMBOL(DrvIsp_InitHw);
EXPORT_SYMBOL(DrvIsp_InitSwIfWdma);
EXPORT_SYMBOL(DrvIsp_DeinitSwIfWdma);
EXPORT_SYMBOL(DrvIsp_ApplyShadow);
EXPORT_SYMBOL(DrvIsp_ApplyDGain);
EXPORT_SYMBOL(DrvIsp_ApplyIspBypassMode);
EXPORT_SYMBOL(DrvIsp_3A_StatisticConfig);
EXPORT_SYMBOL(DrvIsp_3A_StatisticDisable);
EXPORT_SYMBOL(DrvIsp_ReadWDRTbl);
EXPORT_SYMBOL(DrvIsp_HWBufferAssign);
EXPORT_SYMBOL(DrvIsp_AWB_SwitchHwBuffForHdrPipe);
EXPORT_SYMBOL(DrvIsp_HWBufferAllocSize);
EXPORT_SYMBOL(DrvIsp_GetStatisBufInfo);
EXPORT_SYMBOL(DrvIsp_BufferPtrAssign);
EXPORT_SYMBOL(DrvIsp_CopyStatisBufInfo);
EXPORT_SYMBOL(DrvIsp_CopyAeStatisBufInfo);
EXPORT_SYMBOL(DrvIsp_StatisticsMloadMiuSel);
EXPORT_SYMBOL(DrvIsp_Statistics1MiuSel);
EXPORT_SYMBOL(DrvIsp_IMI_Enable);
EXPORT_SYMBOL(DrvIsp_IMI_ReservedSize);
EXPORT_SYMBOL(DrvIsp_DNREngineParallelMode);
EXPORT_SYMBOL(DrvIsp_DNREngineClockEnable);
EXPORT_SYMBOL(DrvIsp_DNREngineSoftwareResetFor1stFrame);
EXPORT_SYMBOL(DrvIsp_DNREngineEnable);
EXPORT_SYMBOL(DrvIsp_DNREngineInit);
EXPORT_SYMBOL(DrvIsp_DNREngineDeInit);
EXPORT_SYMBOL(DrvIsp_DNRReadIQNoiseEst);
EXPORT_SYMBOL(DrvIsp_DNRMIUSel);
EXPORT_SYMBOL(DrvIsp_ROTSetFramePeriod);
EXPORT_SYMBOL(DrvIsp_RotEngineIsEnable);
EXPORT_SYMBOL(DrvIsp_ROTEngineInit);
EXPORT_SYMBOL(DrvIsp_ROTEngineDeInit);
EXPORT_SYMBOL(DrvIsp_MotionCalBufSize);
EXPORT_SYMBOL(DrvIsp_MotionEngineInit);
EXPORT_SYMBOL(DrvIsp_MotionEngineDeInit);
EXPORT_SYMBOL(DrvIsp_NE_IsSupported);
EXPORT_SYMBOL(DrvIsp_NE_CalBufSize);
EXPORT_SYMBOL(DrvIsp_NE_EngineInit);
EXPORT_SYMBOL(DrvIsp_NE_EngineDeInit);
EXPORT_SYMBOL(DrvIsp_HDRReadDynamicAlign);
EXPORT_SYMBOL(DrvIsp_WDRSetWdrMloadBuffer);
EXPORT_SYMBOL(DrvIsp_WDRSetWdrGlobalSize);
EXPORT_SYMBOL(DrvIsp_WDRSetWdrLocalSize);
EXPORT_SYMBOL(DrvIsp_WDRSetWdrLocalSizeEX);
EXPORT_SYMBOL(DrvIsp_WDRReadDefogStatic);
EXPORT_SYMBOL(DrvIsp_WDRMultipleFrameEnable);
EXPORT_SYMBOL(DrvIsp_SaveDebugValue);
EXPORT_SYMBOL(DrvIsp_GetYuvPipeId);
EXPORT_SYMBOL(DrvIsp_Vif_GetHdrChOffset);
EXPORT_SYMBOL(DrvIsp_Vif_GetInputMask);
EXPORT_SYMBOL(DrvIsp_Vif_InputMask);
EXPORT_SYMBOL(DrvIsp_GetIspInputMask);
EXPORT_SYMBOL(DrvIsp_SetIspInputMask);
EXPORT_SYMBOL(DrvIsp_SetWdrClk);
EXPORT_SYMBOL(DrvIspEnableHwRegShadow);
EXPORT_SYMBOL(DrvIsp_HDREnable);
EXPORT_SYMBOL(DrvIsp_AWB_StatsEnable);
EXPORT_SYMBOL(DrvIsp_AWB_GetStatsEnable);
EXPORT_SYMBOL(DrvIsp_AWB_SourceSelect);
EXPORT_SYMBOL(DrvIsp_AWB_GetSourceSelect);
EXPORT_SYMBOL(DrvIsp_AWB_StatisticConfigHDR);
EXPORT_SYMBOL(DrvIsp_Init_Cfg_CameraOpen);
EXPORT_SYMBOL(DrvIsp_GetDbgRotBaseAddr);
EXPORT_SYMBOL(DrvIsp_GetDbgInputLineCnt);
EXPORT_SYMBOL(DrvIsp_Dump_Reg);
EXPORT_SYMBOL(DrvIsp_GetSensorFrameCount);
EXPORT_SYMBOL(DrvIsp_IsHwPost3DNR);
EXPORT_SYMBOL(DrvIsp_3DNR_CalRefBufSize);
EXPORT_SYMBOL(DrvIsp_3DNR_CalHistBufSize);
EXPORT_SYMBOL(DrvIsp_ReadDramId);
EXPORT_SYMBOL(DrvIsp_ReadResolutionId);
EXPORT_SYMBOL(DrvIsp_CheckChipCapability);
EXPORT_SYMBOL(DrvIsp_CheckHdrCapability);
EXPORT_SYMBOL(DrvIsp_CheckRotationCapability);
EXPORT_SYMBOL(DrvIsp_CheckLineBufferCapability);
EXPORT_SYMBOL(DrvIsp_GetVpeCmdqFenceId);
EXPORT_SYMBOL(DrvIsp_ROT_GetMiuReqNum);
EXPORT_SYMBOL(DrvIsp_RDMA_GetMiuReqParam);
EXPORT_SYMBOL(DrvIsp_WDMA_GetMiuReqParam);
EXPORT_SYMBOL(DrvIsp_RawStorePipeConfig);
EXPORT_SYMBOL(DrvIsp_RawStorePipeDisable);
EXPORT_SYMBOL(DrvIsp_RawFetchPipeConfig);
EXPORT_SYMBOL(DrvIsp_RawFetchPipeDisable);
EXPORT_SYMBOL(DrvIsp_RawStorePipeUpdateAddr);
EXPORT_SYMBOL(DrvIsp_RawFetchPipeUpdateAddr);
EXPORT_SYMBOL(DrvIsp_RawStorePipeTrigger);
EXPORT_SYMBOL(DrvIsp_RawFetchPipeTrigger);
EXPORT_SYMBOL(DrvIsp_SetRdmaFenceID);
EXPORT_SYMBOL(DrvIsp_GetRdmaFenceID);
EXPORT_SYMBOL(DrvIsp_SetDebugFenceID);
EXPORT_SYMBOL(DrvIsp_GetDebugFenceID);
EXPORT_SYMBOL(DrvIsp_RdmaMiuSel);
EXPORT_SYMBOL(DrvIsp_RdmaUpdateBaseAddrEx);
EXPORT_SYMBOL(DrvIsp_RdmaSetFrameIndexMode);
EXPORT_SYMBOL(DrvIsp_WdmaMiuSel);
EXPORT_SYMBOL(DrvIsp_WdmaUpdateBaseAddrEx);
EXPORT_SYMBOL(DrvIsp_WdmaSetFrameIndexMode);
EXPORT_SYMBOL(DrvIsp_IsExtWdma420);
EXPORT_SYMBOL(DrvIsp_IsExtWdma2);
EXPORT_SYMBOL(DrvIsp_ExtWdmaActConfig);
EXPORT_SYMBOL(DrvIsp_ExtWdmaActDisable);
EXPORT_SYMBOL(DrvIsp_IsExtWdmaActEnable);
EXPORT_SYMBOL(DrvIsp_DMA_RingBufferEnable);
EXPORT_SYMBOL(DrvIsp_DMA_RingBufferSetSize);
EXPORT_SYMBOL(DrvIsp_DMA_CompressEnable);
EXPORT_SYMBOL(DrvIsp_DMA_FbcEnable);
EXPORT_SYMBOL(DrvIsp_DMA_FbdEnable);
EXPORT_SYMBOL(DrvIsp_DMA_WdmaFifoConfig);
EXPORT_SYMBOL(DrvIsp_DMA_FbcVsyncSelection);
EXPORT_SYMBOL(DrvIsp_DMA_FbdFrameWidth);
EXPORT_SYMBOL(DrvIsp_DMA_FbcInit);
EXPORT_SYMBOL(DrvIsp_RawStorePitchAddrConfig);
EXPORT_SYMBOL(DrvIsp_RawFetchPitchAddrConfig);
EXPORT_SYMBOL(IspDriverThreadWqFlush);
EXPORT_SYMBOL(IspDriverEarlyInit);
EXPORT_SYMBOL(IspDriverFinalRelease);
EXPORT_SYMBOL(DrvIsp_IrqRotProcFramePeriod);
EXPORT_SYMBOL(DrvIsp_EnableIrq);
EXPORT_SYMBOL(DrvIsp_CheckIrq);
EXPORT_SYMBOL(DrvIsp_GetIrqsCnt);
EXPORT_SYMBOL(DrvIsp_GetFrameDoneIrqsCnt);
