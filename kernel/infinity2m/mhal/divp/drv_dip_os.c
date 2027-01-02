#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/err.h>
#include <linux/time.h>
#include <linux/clk.h>
#include <linux/platform_device.h>
#include <linux/of_platform.h>
#include <linux/of_irq.h>
#include "cam_clkgen.h"
#include "irqs.h"
#include "cam_sysfs.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mhal_divp_datatype.h"
#include "cam_os_wrapper.h"
#include "dip_dbg.h"
#include "mhal_dip.h"
#include "mhal_dip_common.h"
#include "mdrv_divp.h"
#include "divp_proc.h"

MS_S32 MHAL_DIVP_Init(MHAL_DIVP_DeviceId_e eDevId);
MS_S32 MHAL_DIVP_DeInit(MHAL_DIVP_DeviceId_e eDevId);
MS_S32 MHAL_DIVP_GetChipCapbility(MHAL_DIVP_DeviceId_e eDevId, MS_U32 *pu32Caps);
MS_S32 MHAL_DIVP_CreateInstance(MHAL_DIVP_DeviceId_e eDevId, MS_U16 u16MaxWidth, MS_U16 u16MaxHeight, PfnAlloc pfAlloc, PfnFree pfFree, MS_U8 u8ChannelId, void **ppCtx);
MS_S32 MHAL_DIVP_DestroyInstance(void *pCtx);
MS_S32 MHAL_DIVP_CaptureTiming(void *pCtx, MHAL_DIVP_CaptureInfo_t *pstCaptureInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_ProcessDramData(void *pCtx, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_SetAttr(void *pCtx, MHAL_DIVP_AttrType_e eAttrType, const void *pAttrParam, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_EnableFrameDoneIsr(MS_BOOL bEnable);
MS_S32 MHAL_DIVP_CleanFrameDoneIsr(void);
MS_S32 MHAL_DIVP_WaitCmdQFrameDone(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHAL_CMDQ_EventId_e eEventId);
MS_S32 MHAL_DIVP_GetIrqNum(MS_U32 *pu32IrqNum);

void DrvDipOsinit(void);
void DrvDipOsDeinit(void);
void *DrvDipOsMemcpy(void *pstCfg, const void *pstInformCfg, size_t size);
void *DrvDipOsMemset(void *pstCfg, int val, size_t size);
MS_U16 DrvDIPOsClkOn(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
MS_U16 DrvDIPOsClkOff(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
MS_U16 DrvDIPGetIrqNum(MS_U32 *pu32IrqNum);
MS_U32 DrvDIPGetCurTimeUs(void);

struct device_node *gdev_node;

struct platform_device *gpdev;

struct device *gdev;

bool gbDipInit;

int gu32irq;

long unsigned int gDipClk = 0x1312D000;

long unsigned int gDipReqNum;

long unsigned int gDipReqThd;


long unsigned int gDipDevReport = 2;

void DrvDipOsinit(void)
{
    if (gbDipInit)
        return;

    gdev_node = of_find_compatible_node(NULL, NULL, "sstar,dip");
    gpdev = of_find_device_by_node(gdev_node);
    gdev = &gpdev->dev;
    gu32irq = CamIrqOfParseAndMap(gpdev->dev.of_node, 0);
    gbDipInit = true;
}

void DrvDipOsDeinit(void)
{
    if (gbDipInit)
    {
        gdev_node = NULL;
        gpdev = NULL;
        gdev = NULL;
        gbDipInit = false;
    }
}

void *DrvDipOsMemcpy(void *pstCfg, const void *pstInformCfg, size_t size)
{
    void *pvVar1;

    pvVar1 = memcpy(pstCfg,pstInformCfg,size);
    return pvVar1;
}

void *DrvDipOsMemset(void *pstCfg, int val, size_t size)
{
    void *pvVar1;

    pvVar1 = memset(pstCfg,val,size);
    return pvVar1;
}

MS_U16 DrvDIPOsClkOn(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    int num_parents;
    struct clk **dip_clks;
    const char *clkori;

    DrvDipOsinit();
    if (gdev_node && gpdev)
    {
        if (gDipDbgLvl & 4)
            CamOsPrintf("\0017[DIP] gDipClk = %ld\n", gDipClk);

        num_parents = CamOfClkGetParentCount(gdev->of_node);
        if (num_parents > 0)
        {
            dip_clks = CamOsMemAlloc(sizeof(struct clk *) * num_parents);
            clkori = CamOfClkGetParentName(gdev->of_node, 0);
            if (!dip_clks)
            {
                CamOsPrintf("\x1b[1;31m[EMAC]kzalloc failed!\n\x1b[0m");
                return -1;
            }

            dip_clks[0] = of_clk_get(gdev->of_node, 0);
            if (IS_ERR(dip_clks[0]))
            {
                CamOsPrintf("\x1b[1;31mFail to get DIP clk!\n\x1b[0m");
                CamOsMemRelease(dip_clks);
                return -1;
            }

            CamClkSetRate(dip_clks[0], CamClkRoundRate(dip_clks[0], gDipClk + 1000000));
            if (gDipDbgLvl & 4)
                CamOsPrintf("\0017[DIP] num_parents:%d! %s %ld\n", num_parents, CamOfClkGetParentName(gdev->of_node, 0),
                            CamClkRoundRate(dip_clks[0], gDipClk + 1000000));
            CamClkPrepareEnable(dip_clks[0]);
            clk_put(dip_clks[0]);
            CamOsMemRelease(dip_clks);
        }
    }
    else
    {
        return -ENODEV;
    }

    return 0;
}

MS_U16 DrvDIPOsClkOff(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    int num_parents, i;
    struct clk **dip_clks;

    if (gdev_node && gpdev)
    {
        num_parents = CamOfClkGetParentCount(gdev->of_node);
        if (num_parents > 0)
        {
            dip_clks = CamOsMemAlloc(sizeof(struct clk *) * num_parents);
            if (!dip_clks)
            {
                CamOsPrintf("\x1b[1;31m[DIP]kzalloc failed!\n\x1b[0m");
                return -1;
            }

            for (i = 0; i < num_parents; i++)
            {
                dip_clks[i] = of_clk_get(gdev->of_node, i);
                if (IS_ERR(dip_clks[i]))
                {
                    CamOsPrintf("\x1b[1;31mFail to get DIP clk!\n\x1b[0m");
                    CamOsMemRelease(dip_clks);
                    return -1;
                }
                CamClkDisableUnprepare(dip_clks[i]);
                clk_put(dip_clks[i]);
            }
            CamOsMemRelease(dip_clks);
        }
    }
    else
    {
        return -ENODEV;
    }

    return 0;
}

MS_U16 DrvDIPGetIrqNum(MS_U32 *pu32IrqNum)
{
    DrvDipOsinit();
    CamOsPrintf("\x1b[1;31m[DIP] Virtual IRQ: %d\n\x1b[0m",gu32irq);
    *pu32IrqNum = gu32irq;
    return 0;
}

MS_U32 DrvDIPGetCurTimeUs(void)
{
    struct timespec ts;

    getnstimeofday(&ts);
    return ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}
EXPORT_SYMBOL(MHAL_DIVP_Init);
EXPORT_SYMBOL(MHAL_DIVP_DeInit);
EXPORT_SYMBOL(MHAL_DIVP_GetChipCapbility);
EXPORT_SYMBOL(MHAL_DIVP_CreateInstance);
EXPORT_SYMBOL(MHAL_DIVP_DestroyInstance);
EXPORT_SYMBOL(MHAL_DIVP_CaptureTiming);
EXPORT_SYMBOL(MHAL_DIVP_ProcessDramData);
EXPORT_SYMBOL(MHAL_DIVP_SetAttr);
EXPORT_SYMBOL(MHAL_DIVP_EnableFrameDoneIsr);
EXPORT_SYMBOL(MHAL_DIVP_CleanFrameDoneIsr);
EXPORT_SYMBOL(MHAL_DIVP_WaitCmdQFrameDone);
EXPORT_SYMBOL(MHAL_DIVP_GetIrqNum);

module_param(gDipClk, ulong, 0644);
module_param(gDipReqNum, ulong, 0644);
module_param(gDipReqThd, ulong, 0644);
module_param(gDipDevReport, ulong, 0644);
