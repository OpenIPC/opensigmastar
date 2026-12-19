#include <linux/fs.h>
#include <linux/err.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include "cam_sysfs.h"
#include "cam_clkgen.h"
#include "../../../hal/common/pub/hal_ldc_def_all.h"
#include "cam_os_wrapper.h"
#include "../../../hal/mercury6/pub/hal_ldc.h"

#define LDC_CLK_NUM_MAX         10
#define LDC_RIU_IO_OFFSET       0xDE000000

typedef struct
{
    struct clk *pstClocks[LDC_CLK_NUM_MAX];
    uint32 u32ClkRateHz[LDC_CLK_NUM_MAX];
    uint32 u32ClkEnable;
    uint32 u32CurClkIdx;
    uint32 u32MaxClkIdx;
    uint32 u32CurClkRateHz;
    uint32 u32ClkInited;
} DrvLdcClk_t;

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
    uint32 i;
    struct clk *clock;

    if (!m_stLdcClkCfg.u32ClkInited)
    {
        LDC_ERR(170, "Clock structure not init\n");
        return LDC_ERR_INIT_CLK_FAIL;
    }

    if (u32ClkRateHz)
        m_stLdcClkCfg.u32CurClkRateHz = u32ClkRateHz;

    for (i = 0; i < m_stLdcClkCfg.u32MaxClkIdx; i++)
    {
        if (m_stLdcClkCfg.u32CurClkRateHz == m_stLdcClkCfg.u32ClkRateHz[i])
            break;
    }

    if (i == m_stLdcClkCfg.u32MaxClkIdx)
    {
        LDC_ERR(185, "Can't find clock index\n");
        return LDC_ERR_INIT_CLK_FAIL;
    }

    m_stLdcClkCfg.u32CurClkIdx = i;
    m_stLdcClkCfg.u32ClkEnable = 1;

    if (bForceRIU)
    {
        HAL_LDC_SetClockRate(m_stLdcClkCfg.u32CurClkRateHz);
    }
    else
    {
        clock = m_stLdcClkCfg.pstClocks[i];
        if (clock)
        {
            CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk);
            CamClkSetRate(clock, m_stLdcClkCfg.u32CurClkRateHz);
            CamClkPrepareEnable(clock);
        }
    }

    return LDC_ERR_NONE;
}

uint32 DRV_LDC_DevClkSetByIndex(uint32 u32ClkIdx, uint32 bForceRIU)
{
    struct clk *clock;

    if (!m_stLdcClkCfg.u32ClkInited)
    {
        LDC_ERR(234, "Clock structure not init\n");
        return LDC_ERR_INIT_CLK_FAIL;
    }

    if (m_stLdcClkCfg.u32MaxClkIdx == 0)
        m_stLdcClkCfg.u32MaxClkIdx = HAL_LDC_GetSupportClockNum();

    if (u32ClkIdx >= m_stLdcClkCfg.u32MaxClkIdx)
    {
        LDC_ERR(243, "Clock idx [%d] over max [%d]\n", u32ClkIdx, m_stLdcClkCfg.u32MaxClkIdx);
        return LDC_ERR_INIT_CLK_FAIL;
    }

    m_stLdcClkCfg.u32CurClkIdx = u32ClkIdx;
    m_stLdcClkCfg.u32CurClkRateHz = m_stLdcClkCfg.u32ClkRateHz[u32ClkIdx];
    m_stLdcClkCfg.u32ClkEnable = 1;

    if (bForceRIU)
    {
        HAL_LDC_SetClockRate(m_stLdcClkCfg.u32CurClkRateHz);
    }
    else
    {
        clock = m_stLdcClkCfg.pstClocks[0];
        if (clock)
        {
            CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
            CamClkSetRate(clock, m_stLdcClkCfg.u32CurClkRateHz);
            CamClkPrepareEnable(clock);
        }
    }

    return LDC_ERR_NONE;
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
    struct device_node *dev_node;
    struct clk *clock;
    uint32 i;
    uint32 u32NumParents;
    char compatible[16];

    if (u32DevId)
        CamOsSnprintf(compatible, sizeof(compatible), "sstar,ldc%d", u32DevId);
    else
        CamOsSnprintf(compatible, sizeof(compatible), "sstar,ldc");

    dev_node = of_find_compatible_node(NULL, NULL, compatible);
    if (!dev_node)
    {
        return LDC_ERR_INIT_CLK_FAIL;
    }

    u32NumParents = CamOfClkGetParentCount(dev_node);

    m_stLdcClkCfg.u32ClkEnable = 0;
    m_stLdcClkCfg.u32CurClkIdx = 0;
    m_stLdcClkCfg.u32MaxClkIdx = HAL_LDC_GetSupportClockNum();
    m_stLdcClkCfg.u32CurClkRateHz = HAL_LDC_GetDefaultClockRateHz(m_u32LdcOdLevel, &m_stLdcClkCfg.u32CurClkIdx);

    for (i = 0; i < m_stLdcClkCfg.u32MaxClkIdx; i++)
    {
        if (i == 0)
        {
            clock = of_clk_get(dev_node, i);
            if (IS_ERR(clock))
            {
                LDC_ERR(359, "of_clk_get [%d] wrong\n", i);
                break;
            }

            m_stLdcClkCfg.pstClocks[i] = clock;

            clock = CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk;
            if (IS_ERR(clock))
            {
                LDC_ERR(366, "CamClkGetParentByIndex [%d] wrong\n", i);
                break;
            }

            m_stLdcClkCfg.u32ClkRateHz[i] = CamClkGetRate(clock);
        }
        else
        {
            clock = CamClkGetParentByIndex(__CamClkGetHw(m_stLdcClkCfg.pstClocks[0]), i)->clk;
            if (IS_ERR(clock))
            {
                LDC_ERR(374, "CamClkGetParentByIndex [%d] wrong\n", i);
                break;
            }

            m_stLdcClkCfg.pstClocks[i] = m_stLdcClkCfg.pstClocks[0];
            m_stLdcClkCfg.u32ClkRateHz[i] = CamClkGetRate(clock);
        }
    }

    m_stLdcClkCfg.u32ClkInited = 1;

    return LDC_ERR_NONE;
}

uint32 DRV_LDC_DevClkDeInit(uint32 u32DevId)
{
    uint32 i;
    struct clk *clock;

    for (i = 0; i < m_stLdcClkCfg.u32MaxClkIdx; i++)
    {
        if (i == 0)
        {
            clock = m_stLdcClkCfg.pstClocks[i];
            if (clock)
                clk_put(clock);
        }

        m_stLdcClkCfg.pstClocks[i] = NULL;
        m_stLdcClkCfg.u32ClkRateHz[i] = 0;
    }

    m_stLdcClkCfg.u32ClkEnable = 0;
    m_stLdcClkCfg.u32CurClkIdx = 0;
    m_stLdcClkCfg.u32MaxClkIdx = 0;
    m_stLdcClkCfg.u32CurClkRateHz = 0;
    m_stLdcClkCfg.u32ClkInited = 0;

    return LDC_ERR_NONE;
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
