#include <linux/fs.h>
#include <linux/err.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include "../../../hal/common/pub/hal_ldc_def_all.h"
#include "cam_os_wrapper.h"
#include "../../../hal/infinity6e/pub/hal_ldc.h"
#include "cam_sysfs.h"
#include "cam_clkgen.h"

typedef struct
{
    struct clk *pstClocks[10];
    uint32 u32ClkRateHz[10];
    uint32 u32ClkEnable;
    uint32 u32CurClkIdx;
    uint32 u32MaxClkIdx;
    uint32 u32CurClkRateHz;
} DrvLdcClk_t;

uint32 DRV_LDC_DevClkGetRate(void);
uint32 DRV_LDC_DevClkGetEnable(void);
uint32 DRV_LDC_DevClkSetByRate(uint32 u32ClkRateHz, uint32 bForceRIU);
uint32 DRV_LDC_DevClkSetByIndex(uint32 u32ClkIdx, uint32 bForceRIU);
uint32 DRV_LDC_DevCloseClk(uint32 bForceRIU);
uint32 DRV_LDC_DevClkInit(uint32 u32DevId);
uint32 DRV_LDC_DevClkDeInit(uint32 u32DevId);
uint32 DRV_LDC_DevGetResourceBank(uint32 u32DevId, void **ppvLdcBase, uint32 *pu32Size);
uint32 DRV_LDC_DevGetResourceIrq(uint32 u32DevId, uint32 *pu32IrqNum);
long unsigned int DRV_LDC_GetFileSize(void *pfp);

#define LDC_CLK_NUM_MAX         10
#define LDC_RIU_IO_OFFSET       0xDE000000

extern uint32 m_u32LdcOdLevel;

static DrvLdcClk_t m_stLdcClkCfg;

uint32 DRV_LDC_DevClkGetRate(void)
{
    return m_stLdcClkCfg.u32CurClkRateHz;
}

uint32 DRV_LDC_DevClkGetEnable(void)
{
    return m_stLdcClkCfg.u32ClkEnable;
}

uint32 DRV_LDC_DevClkSetByRate(uint32 u32ClkRateHz, uint32 bForceRIU)
{
    int iVar2;
    uint32 *puVar3;
    struct clk *pcVar4;
    uint32 uVar5;

    if (u32ClkRateHz != 0)
        m_stLdcClkCfg.u32CurClkRateHz = u32ClkRateHz;
    uVar5 = 0;
    puVar3 = m_stLdcClkCfg.u32ClkRateHz;
    while ( true )
    {
        if (m_stLdcClkCfg.u32MaxClkIdx == uVar5)
        {
            CamOsPrintf("\0014\033[1;31m[%s @ %d] Can't find clock index\n\033[m", __FUNCTION__, 0xb2);
            return 3;
        }
        if (m_stLdcClkCfg.u32CurClkRateHz == *puVar3)
            break;
        uVar5 = uVar5 + 1;
        puVar3 = puVar3 + 1;
    }
    m_stLdcClkCfg.u32ClkEnable = 1;
    m_stLdcClkCfg.u32CurClkIdx = uVar5;
    if (bForceRIU == 0)
    {
        pcVar4 = m_stLdcClkCfg.pstClocks[uVar5];
        if (pcVar4 != NULL)
        {
            iVar2 = CamClkGetParentByIndex(__CamClkGetHw(pcVar4),uVar5);
            CamClkSetParent(pcVar4,*(u32 *)(iVar2 + 4));
            CamClkSetRate(pcVar4,m_stLdcClkCfg.u32CurClkRateHz);
            iVar2 = CamClkPrepare(pcVar4);
            if (iVar2 != 0)
                return 0;
            iVar2 = CamClkEnable(pcVar4);
            if (iVar2 == 0)
                return 0;
            CamClkUnprepare(pcVar4);
            return 0;
        }
        m_stLdcClkCfg.u32ClkEnable = 1;
        return 0;
    }
    HAL_LDC_SetClockRate(m_stLdcClkCfg.u32CurClkRateHz);
    return 0;
}

uint32 DRV_LDC_DevClkSetByIndex(uint32 u32ClkIdx, uint32 bForceRIU)
{
    struct clk *pcVar1;
    int iVar3;
    uint32 uVar4;

    if (m_stLdcClkCfg.u32MaxClkIdx == 0)
        m_stLdcClkCfg.u32MaxClkIdx = HAL_LDC_GetSupportClockNum();
    pcVar1 = m_stLdcClkCfg.pstClocks[0];
    if (u32ClkIdx >= m_stLdcClkCfg.u32MaxClkIdx)
    {
        uVar4 = 3;
        CamOsPrintf("\0014\033[1;31m[%s @ %d] Clock idx [%d] over max [%d]\n\033[m", __FUNCTION__, 0xe7, u32ClkIdx, m_stLdcClkCfg.u32MaxClkIdx);
    }
    else
    {
        m_stLdcClkCfg.u32CurClkRateHz = m_stLdcClkCfg.u32ClkRateHz[u32ClkIdx];
        m_stLdcClkCfg.u32ClkEnable = 1;
        m_stLdcClkCfg.u32CurClkIdx = u32ClkIdx;
        if (bForceRIU == 0)
        {
            uVar4 = 0;
            if (m_stLdcClkCfg.pstClocks[0] != NULL)
            {
                iVar3 = CamClkGetParentByIndex(__CamClkGetHw(m_stLdcClkCfg.pstClocks[0]),0);
                CamClkSetParent(pcVar1,*(u32 *)(iVar3 + 4));
                CamClkSetRate(pcVar1,m_stLdcClkCfg.u32CurClkRateHz);
                iVar3 = CamClkPrepare(pcVar1);
                if ((iVar3 == 0) && (iVar3 = CamClkEnable(pcVar1), iVar3 != 0))
                    CamClkUnprepare(pcVar1);
            }
        }
        else
        {
            uVar4 = 0;
            HAL_LDC_SetClockRate(m_stLdcClkCfg.u32CurClkRateHz);
        }
    }
    return uVar4;
}

uint32 DRV_LDC_DevCloseClk(uint32 bForceRIU)
{
    struct clk *clock;

    if (!bForceRIU)
    {
        clock = m_stLdcClkCfg.pstClocks[m_stLdcClkCfg.u32CurClkIdx];
        if (clock)
        {
            CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
            CamClkDisableUnprepare(clock);
        }
    }
    else
    {
        HAL_LDC_SetClockOnOff(0);
    }

    m_stLdcClkCfg.u32ClkEnable = 0;

    return LDC_ERR_NONE;
}

uint32 DRV_LDC_DevClkInit(uint32 u32DevId)
{
    void *p0;
    struct clk *p0_00;
    u8 *puVar1;
    void *pvVar2;
    u32 uVar4;
    u32 p1;
    DrvLdcClk_t *pDVar6;
    char compatible[16];

    if (u32DevId != 0)
    {
        CamOsSnprintf(compatible, 0x10, "sstar,ldc%d", u32DevId);
    }
    else
        CamOsSnprintf(compatible, 0x10, "sstar,ldc");
    p0 = of_find_compatible_node(NULL,NULL,compatible);
    if (p0 != NULL)
    {
        pDVar6 = &m_stLdcClkCfg;
        CamOfClkGetParentCount(p0);
        m_stLdcClkCfg.u32ClkEnable = 0;
        m_stLdcClkCfg.u32CurClkIdx = 0;
        m_stLdcClkCfg.u32MaxClkIdx = HAL_LDC_GetSupportClockNum();
        m_stLdcClkCfg.u32CurClkRateHz = HAL_LDC_GetDefaultClockRateHz(m_u32LdcOdLevel,&m_stLdcClkCfg.u32CurClkIdx);
        for (p1 = 0; p1 < m_stLdcClkCfg.u32MaxClkIdx; p1 = p1 + 1)
        {
            if (p1 == 0)
            {
                p0_00 = of_clk_get(p0,0);
                if ((struct clk *)0xfffff000 < p0_00)
                {
                    puVar1 = "\0014\033[1;31m[%s @ %d] of_clk_get [%d] wrong\n\033[m";
                    uVar4 = 0x15b;
                    CamOsPrintf(puVar1,"DRV_LDC_DevClkInit",uVar4,0);
                    return 0;
                }
                m_stLdcClkCfg.pstClocks[0] = p0_00;
                pvVar2 = __CamClkGetHw(p0_00);
                pvVar2 = CamClkGetParentByIndex(pvVar2,0);
                if ((void *)0xfffff000 < *(void **)((int)pvVar2 + 4))
                {
                    puVar1 = "\0014\033[1;31m[%s @ %d] CamClkGetParentByIndex [%d] wrong\n\033[m";
                    uVar4 = 0x162;
                    CamOsPrintf(puVar1,"DRV_LDC_DevClkInit",uVar4,0);
                    return 0;
                }
                m_stLdcClkCfg.u32ClkRateHz[0] = CamClkGetRate(*(void **)((int)pvVar2 + 4));
            }
            else
            {
                pvVar2 = __CamClkGetHw(m_stLdcClkCfg.pstClocks[0]);
                pvVar2 = CamClkGetParentByIndex(pvVar2,p1);
                pvVar2 = *(void **)((int)pvVar2 + 4);
                if ((void *)0xfffff000 < pvVar2)
                {
                    CamOsPrintf("\0014\033[1;31m[%s @ %d] CamClkGetParentByIndex [%d] wrong\n\033[m", __FUNCTION__, 0x16a, p1);
                    break;
                }
                pDVar6->pstClocks[0] = m_stLdcClkCfg.pstClocks[0];
                pDVar6->u32ClkRateHz[0] = CamClkGetRate(pvVar2);
            }
            pDVar6 = (DrvLdcClk_t *)(pDVar6->pstClocks + 1);
        }
        return 0;
    }
    return 3;
}

uint32 DRV_LDC_DevClkDeInit(uint32 u32DevId)
{
    u32 uVar1;
    DrvLdcClk_t *pDVar2;

    pDVar2 = &m_stLdcClkCfg;
    for (uVar1 = 0; uVar1 < m_stLdcClkCfg.u32MaxClkIdx; uVar1 = uVar1 + 1)
    {
        if ((uVar1 == 0) && (m_stLdcClkCfg.pstClocks[0] != NULL))
        {
            clk_put(m_stLdcClkCfg.pstClocks[0]);
        }
        pDVar2->pstClocks[0] = NULL;
        pDVar2->u32ClkRateHz[0] = 0;
        pDVar2 = (DrvLdcClk_t *)(pDVar2->pstClocks + 1);
    }
    m_stLdcClkCfg.u32ClkEnable = 0;
    m_stLdcClkCfg.u32CurClkIdx = 0;
    m_stLdcClkCfg.u32MaxClkIdx = 0;
    m_stLdcClkCfg.u32CurClkRateHz = 0;
    return 0;
}

uint32 DRV_LDC_DevGetResourceBank(uint32 u32DevId, void **ppvLdcBase, uint32 *pu32Size)
{
    struct device_node *dev_node;
    struct resource res;
    char compatible[16];

    if (!ppvLdcBase || !pu32Size)
        return LDC_ERR_GET_BANK_ADDR_FAIL;

    if (u32DevId)
        CamOsSnprintf(compatible, sizeof(compatible), "sstar,ldc%d", u32DevId);
    else
        CamOsSnprintf(compatible, sizeof(compatible), "sstar,ldc");

    dev_node = of_find_compatible_node(NULL, NULL, compatible);

    if (!dev_node || CamOfAddressToResource(dev_node, 0, &res))
        return LDC_ERR_GET_BANK_ADDR_FAIL;

    *ppvLdcBase = (void *)(uint32)(res.start + LDC_RIU_IO_OFFSET);
    *pu32Size = res.end - res.start;

    return LDC_ERR_NONE;
}

uint32 DRV_LDC_DevGetResourceIrq(uint32 u32DevId, uint32 *pu32IrqNum)
{
    struct device_node *dev_node;
    char compatible[16];

    if (!pu32IrqNum)
        return LDC_ERR_GET_IRQ_NUM_FAIL;

    if (u32DevId)
        CamOsSnprintf(compatible, sizeof(compatible), "sstar,ldc%d", u32DevId);
    else
        CamOsSnprintf(compatible, sizeof(compatible), "sstar,ldc");

    dev_node = of_find_compatible_node(NULL, NULL, compatible);
    if (!dev_node)
        return LDC_ERR_GET_IRQ_NUM_FAIL;

    *pu32IrqNum = CamIrqOfParseAndMap(dev_node, 0);

    return LDC_ERR_NONE;
}

long unsigned int DRV_LDC_GetFileSize(void *pfp)
{
    struct file *fp = (struct file *)pfp;
    off_t retval;
    loff_t res_cur, res_end;

    if (IS_ERR(fp))
        return 0;

    res_cur = vfs_llseek(fp, 0, SEEK_CUR);
    retval = res_cur;
    if (retval != res_cur)
        return 0;

    res_end = vfs_llseek(fp, 0, SEEK_END);

    vfs_llseek(fp, res_cur, SEEK_SET);

    retval = res_end;
    if (retval != res_end)
        return 0;

    return retval - (off_t)res_cur;
}
