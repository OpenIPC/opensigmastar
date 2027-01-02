#include "drv_clock.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../../../mi_ldc_pass.h"
#include "../../../mi_ldc_modparam.h"
#include "../hal_common/drv_ldc.h"
#include "../../../mi_ldc_debug.h"
#include "../hal_common/hal_ldc_def_all.h"
#include "../../../mi_ldc_log.h"

void *DRV_LDC_OfFindCompatibleNode(MI_U8 u8DevId);



void DRV_LDC_GetDeviceClkNode(MI_U8 u8DevId, DRV_LDC_PARAM_INIT_T *pstLdcParam)
{
    void *pvVar1;

    pvVar1 = (void *)DRV_LDC_OfFindCompatibleNode(u8DevId);
    pstLdcParam->pVal = pvVar1;
}

MI_U32 DRV_LDC_InitClk(LdcDev_t *pstDev)
{
    void *pvVar2;
    int iVar3;
    u32 uVar5;

    if (pstDev->pClkHandle != NULL)
        DBG_WRN(61, "dev %d may have already been initialized \n", (u32)pstDev->u8DevId);
    pvVar2 = (void *)DRV_LDC_OfFindCompatibleNode(pstDev->u8DevId);
    if (pvVar2 == NULL)
    {
        DBG_ERR(67, "device node isn\'t exist\n");
    }
    else
    {
        pvVar2 = sstar_clk_get(pvVar2,0);
        if (pvVar2 != NULL)
        {
            sstar_clk_set_max_rate(pvVar2,432000000);
            iVar3 = sstar_clk_set_rate(pvVar2,pstDev->u32ClkRate);
            if (iVar3 == 0)
            {
                uVar5 = sstar_clk_get_num_parents(pvVar2);
                if (uVar5 < 5)
                    DBG_WRN(90, "clock num may be incorrect\n");
                iVar3 = sstar_clk_prepare_enable(pvVar2);
                if (iVar3 == 0)
                {
                    pstDev->pClkHandle = pvVar2;
                    g_stModParam.ldc_clock = sstar_clk_get_rate(pvVar2);
                    pstDev->u32ClkRate = g_stModParam.ldc_clock;
                    return 0;
                }
                DBG_ERR(95, "enable clock fail \n");
            }
            else
                DBG_ERR(82, "set clcok rate fail\n");
            sstar_clk_put(pvVar2);
            return 0x1f;
        }
        DBG_ERR(75, "don\'t get clock node \n");
    }
    return 5;
}

MI_U32 DRV_LDC_DeInitClk(LdcDev_t *pstDev)
{
    if (pstDev->pClkHandle == NULL)
        DBG_WRN(123, "dev %d may have already been destroyed \n", (u32)pstDev->u8DevId);
    if (pstDev->pClkHandle != NULL)
    {
        sstar_clk_disable_unprepare(pstDev->pClkHandle);
        sstar_clk_put(pstDev->pClkHandle);
        pstDev->pClkHandle = NULL;
    }
    return 0;
}
