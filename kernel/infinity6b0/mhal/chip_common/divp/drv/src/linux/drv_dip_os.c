#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/err.h>
#include <linux/time.h>
#include <linux/clk.h>
#include <linux/platform_device.h>
#include <linux/of_platform.h>
#include <linux/of_irq.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../inc/linux/dip_dbg.h"
#include "../../../hal/infinity6b0/pub/mhal_dip.h"
#include "../../inc/mdrv_divp.h"
#include "cam_os_wrapper.h"
#include "cam_clkgen.h"
#include "irqs.h"
#include "cam_sysfs.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../pub/mhal_divp_datatype.h"
#include "../../../hal/common/mhal_dip_common.h"
#include "../../inc/divp_proc.h"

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
    u32 uVar1;
    u32 *p0;
    void *pvVar2;
    u32 uVar3;
    char *a2;

    DrvDipOsinit();
    if ((gdev_node == NULL) || (gpdev == NULL))
    {
        return 0xffed;
    }
    if ((gDipDbgLvl & 4) != 0)
    {
        CamOsPrintf("\0017[DIP] gDipClk = %ld\n",gDipClk);
    }
    uVar1 = CamOfClkGetParentCount(gdev->of_node);
    if ((int)uVar1 < 1)
    {
        return 0;
    }
    p0 = CamOsMemAlloc(uVar1 * 4);
    CamOfClkGetParentName(gdev->of_node,0);
    if (p0 == NULL)
    {
        CamOsPrintf("\x1b[1;31m[EMAC]kzalloc failed!\n\x1b[0m");
    }
    else
    {
        pvVar2 = of_clk_get(gdev->of_node,0);
        *p0 = pvVar2;
        if (pvVar2 < (void *)0xfffff001)
        {
            uVar3 = CamClkRoundRate(pvVar2,(u32)(0xf4240 + gDipClk));
            CamClkSetRate(pvVar2,uVar3);
            if ((int)(gDipDbgLvl << 0x1d) < 0)
            {
                a2 = CamOfClkGetParentName(gdev->of_node,0);
                uVar3 = CamClkRoundRate((void *)*p0,(u32)(0xf4240 + gDipClk));
                CamOsPrintf("\0017[DIP] num_parents:%d! %s %ld\n",uVar1,a2,uVar3);
            }
            pvVar2 = (void *)*p0;
            uVar1 = CamClkPrepare(pvVar2);
            if ((uVar1 == 0) && (uVar1 = CamClkEnable(pvVar2), uVar1 != 0))
            {
                CamClkUnprepare(pvVar2);
            }
            clk_put((void *)*p0);
            CamOsMemRelease(p0);
            return 0;
        }
        CamOsPrintf("\x1b[1;31mFail to get DIP clk!\n\x1b[0m");
        CamOsMemRelease(p0);
    }
    return 0xffff;
}

MS_U16 DrvDIPOsClkOff(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    u32 uVar1;
    void *p0;
    void *p0_00;
    u32 p1;
    u32 *puVar2;

    if ((gdev_node != NULL) && (gpdev != NULL))
    {
        uVar1 = CamOfClkGetParentCount(gdev->of_node);
        if (0 < (int)uVar1)
        {
            p0 = CamOsMemAlloc(uVar1 * 4);
            if (p0 == NULL)
            {
                CamOsPrintf("\x1b[1;31m[DIP]kzalloc failed!\n\x1b[0m");
                return 0xffff;
            }
            puVar2 = (u32 *)((int)p0 + -4);
            p1 = 0;
            do
            {
                p0_00 = of_clk_get(gdev->of_node,p1);
                puVar2 = puVar2 + 1;
                *puVar2 = p0_00;
                if ((void *)0xfffff000 < p0_00)
                {
                    CamOsPrintf("\x1b[1;31mFail to get DIP clk!\n\x1b[0m");
                    CamOsMemRelease(p0);
                    return 0xffff;
                }
                CamClkDisable(p0_00);
                CamClkUnprepare(p0_00);
                p1 = p1 + 1;
                clk_put((void *)*puVar2);
            } while (p1 != uVar1);
            CamOsMemRelease(p0);
        }
        return 0;
    }
    return 0xffed;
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
