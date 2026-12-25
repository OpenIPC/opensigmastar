#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_common_datatype.h"
#include "../../../impl/isp/hal_common/drv_isp.h"
#include "../../../impl/isp/hal_common/drv_isp_clk.h"
#include "../../../impl/isp/hal_common/isp_mem_api.h"
#include "../common/mi_common_internal.h"
#include "isp_init.h"

extern int g_s32IspIsrNum[1];

int isp__module_init(void);
void isp__module_exit(void);

MS_S32 DRV_ISP_PROXY_TopIsp0Isr(int num, void *priv);
MS_S32 DRV_ISP_PROXY_Isp0Probe(MS_U32 u32DevId);
MS_S32 DRV_ISP_PROXY_Isp0Remove(MS_U32 u32DevId);
MS_S32 DRV_ISP_PROXY_DriverInit(MS_U32 u32DevId);
MS_S32 DRV_ISP_PROXY_DriverExit(MS_U32 u32DevId);

static unsigned int g_u32IspClockResumeState[1];
static struct platform_device *g_pstIspDevice[1];
static void *g_pRegBase;

u32 g_u32PreSetClkRate[1];
s32 g_s32PreSetClkIdx[1] = {-1};

u32 IspSysRegV2R(void *virt)
{
    return (u32)virt - (u32)g_pRegBase;
}

void *IspSysGetRegBase(void)
{
    if (!g_pRegBase)
    {
        g_pRegBase = ioremap(0x1F000000, 0x400000);
    }
    return g_pRegBase;
}

int DRV_ISP_MODULE_GetIrqNum(u32 nDevId)
{
    return g_s32IspIsrNum[nDevId];
}

irqreturn_t DRV_ISP_MODULE_TopIsp0Isr(int num, void *priv)
{
    if (g_s32IspIsrNum[0] & 0x8000)
    {
        return IRQ_HANDLED;
    }
    return DRV_ISP_PROXY_TopIsp0Isr(num, priv) < 0 ? IRQ_NONE : IRQ_HANDLED;
}

void DRV_ISP_MODULE_IspClkGenInit(u32 nDevId, struct platform_device *pdev, s32 s32ClkIdx)
{
    DRV_ISP_CLK_PreSetClkIdx(s32ClkIdx);
    DRV_ISP_CLK_Init(nDevId);
}

void DRV_ISP_MODULE_IspClkGenDeinit(u32 nDevId, struct platform_device *pdev)
{
    DRV_ISP_CLK_DeInit();
}

int DRV_ISP_MODULE_IspClockSuspend(u32 nDevId, struct platform_device *pdev)
{
    if (g_u32IspClockResumeState[nDevId] != 1)
    {
        CamOsPrintf("ISP clock suspend state already!!!\n");
        return 0;
    }
    DRV_ISP_MODULE_IspClkGenDeinit(nDevId, pdev);
    g_u32IspClockResumeState[nDevId] = 1;
    return 0;
}

int DRV_ISP_MODULE_IspClockResume(u32 nDevId, struct platform_device *pdev)
{
    if (g_u32IspClockResumeState[nDevId] != 1)
    {
        CamOsPrintf("ISP clock resume state already!!!\n");
        return 0;
    }
    DRV_ISP_MODULE_IspClkGenInit(nDevId, pdev, DRV_ISP_CLK_GetNodeIdx(nDevId, DRV_ISP_CLK_GetPreClkIdx()));
    g_u32IspClockResumeState[nDevId] = 1;
    return 0;
}

static int _DRV_ISP_MODULE_Isp0Probe(struct platform_device *pdev)
{
    s32 s32ClkIdx = 0;

    g_pstIspDevice[0] = pdev;
    if (CamofPropertyReadU32(pdev->dev.of_node, "clock-frequency-index", &s32ClkIdx))
    {
        s32ClkIdx = -1;
    }
    DRV_ISP_MODULE_IspClkGenInit(0, pdev, s32ClkIdx);
    g_u32IspClockResumeState[0] = 1;
    DRV_ISP_PROXY_Isp0Probe(0);
    g_s32IspIsrNum[0] = CamIrqOfParseAndMap(pdev->dev.of_node, 0);
    CamOsPrintf("[ISP] Request IRQ Num: %d\n", g_s32IspIsrNum[0]);
    return 0;
}

static int _DRV_ISP_MODULE_Isp0Remove(struct platform_device *pdev)
{
    void *pData = pdev->dev.platform_data;

    if (DRV_ISP_PROXY_Isp0Remove(0) < 0)
    {
        CamOsPrintf("isp0 never existed");
    }
    DRV_ISP_MODULE_IspClkGenDeinit(0, pdev);
    g_u32IspClockResumeState[0] = 1;
    kfree(pData);
    return 0;
}

static const struct of_device_id g_stIsp0DeviceTableIds[] = {
    {.compatible = "isp"},
    {},
};

static struct platform_driver g_stIsp0Driver = {
    .probe = _DRV_ISP_MODULE_Isp0Probe,
    .remove = _DRV_ISP_MODULE_Isp0Remove,
    .driver = {
        .name = "isp",
        .of_match_table = g_stIsp0DeviceTableIds,
    },
};

int DRV_ISP_MODULE_IspDriverInit(void)
{
    int s32Ret;

    CamOsPrintf("[ISP Driver init]\n");
    DRV_ISP_PROXY_DriverInit(0);
    s32Ret = CamPlatformDriverRegister(&g_stIsp0Driver);
    if (s32Ret)
    {
        CamOsPrintf("[%s] ISP0 Driver register fail !!!\n", __FUNCTION__);
    }
    return s32Ret;
}

void DRV_ISP_MODULE_IspDriverExit(void)
{
    CamPlatformDriverUnregister(&g_stIsp0Driver);
    DRV_ISP_PROXY_DriverExit(0);
    CamOsPrintf("[ISP Driver exit]\n");
}

void *DRV_ISP_MODULE_GetClkDev(u32 uDevId)
{
    if (!g_pstIspDevice[uDevId])
    {
        return NULL;
    }
    return g_pstIspDevice[uDevId]->dev.of_node;
}

MI_MODULE_DEFINE(isp, isp__module_init, isp__module_exit);
