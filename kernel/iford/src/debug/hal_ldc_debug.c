#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_condition.h"
#include "cam_proc_wrapper.h"
#include "common/mi_common_rgnsub.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "cam_device_wrapper.h"
#include "mi_ldc_datatype.h"
#include "../ldc/include/mi_ldc_dbgbin.h"
#include "../ldc/include/iford/mi_eptz_linux.h"
#include "../ldc/include/mi_ldc_share_datatype.h"
#include "../ldc/mi_ldc_pass.h"
#include "../ldc/mi_ldc_modparam.h"
#include "../ldc/hal/ldc/hal_common/drv_ldc.h"
#include "../ldc/hal/dis/hal_common/drv_dis_datatype.h"
#include "../ldc/mi_ldc_impl_datatype.h"
#include "../ldc/mi_ldc_debug.h"
#include "../ldc/hal/ldc/hal_common/hal_ldc_def_all.h"
#include "internal/kernel/mi_common_internal.h"
#include "drv_clock.h"

extern MI_LDC_IMPL_DbgRes_t **gp_stLdcDbgRes;

MI_U32 g_initHalLdcProc;

CamProcEntry_t *g_pRootHalLdcDir;

static void *_HalLdcGetClockHandle(void)
{
    DRV_LDC_PARAM_INIT_T stLdcParam;
    LdcDev_t             stLdcDev;

    stLdcDev.u8DevId = 0;
    (*gp_stLdcDbgRes)->pstLdcDbgOps->DRV_LDC_GetDevConfig(&stLdcDev, 9, &stLdcParam);
    return sstar_clk_get(stLdcParam.pVal, 0);
}

static void _HalLdcClockProcShow(CamProcSeqFile_t *m, void *v)
{
    void * hClk;
    void * hParent;
    MI_U32 u32ParentRate, u32Rate, u32Num;
    MI_U32 i;
    MI_U8  u8DfsNum = 0;
    MI_U8  u8DfsDen = 0;

    CamProcSeqPrintf(m, "--------- device[0] ---------\n");
    hClk = _HalLdcGetClockHandle();
    if (!hClk)
    {
        CamProcSeqPrintf(m, "show clock fail\n");
        return;
    }
    hParent = sstar_clk_get_parent(hClk);
    if (!hParent)
    {
        CamProcSeqPrintf(m, "show clock fail\n");
        goto exit;
    }
    u32ParentRate = sstar_clk_get_rate(hParent);
    u32Num        = sstar_clk_get_num_parents(hClk);
    for (i = 0; i != u32Num && i != 5; i++)
    {
        u32Rate = sstar_clk_get_rate(sstar_clk_get_parent_by_index(hClk, i));
        CamProcSeqPrintf(m, "[%u] %u", i, u32Rate);
        if (u32Rate == u32ParentRate)
        {
            CamProcSeqPrintf(m, " <----");
        }
        CamProcSeqPrintf(m, "\n");
    }
    u32Rate = sstar_clk_get_rate(hClk);
    if (u32Rate == u32ParentRate)
    {
        CamProcSeqPrintf(m, "Current CLK: %u \n", u32Rate);
    }
    else
    {
        sstar_clk_get_dfs_config(hClk, &u8DfsNum, &u8DfsDen);
        CamProcSeqPrintf(m, "Current CLK: %d (dfs=%u/%u, source=%d) \n", u32Rate, u8DfsNum, u8DfsDen, u32ParentRate);
    }

exit:
    sstar_clk_put(hClk);
}

static void _HalLdcClockProcWrite(char *pBuf, int nLen, void *v)
{
    char   au8Buf[12] = {0};
    MI_U32 u32Val     = 0;
    void * hClk;

    if (nLen > (int)sizeof(au8Buf) - 1)
    {
        nLen = sizeof(au8Buf) - 1;
    }
    CamOsMemcpy(au8Buf, pBuf, nLen);
    au8Buf[nLen] = 0;
    if (CamOsSscanf(au8Buf, "%u", &u32Val) != 1)
    {
        CamOsPrintf("%s is not in hex or integer form.\n", au8Buf);
        return;
    }
    hClk = _HalLdcGetClockHandle();
    if (!hClk)
    {
        CamOsPrintf("show clock fail\n");
        return;
    }
    sstar_clk_set_max_rate(hClk, 432000000);
    sstar_clk_set_rate(hClk, u32Val);
    ((MI_LDC_ModParam_t *)(*gp_stLdcDbgRes)->pModParam)->ldc_clock = sstar_clk_get_rate(hClk);
    CamOsPrintf("dev[0] set clk -->%u\n", ((MI_LDC_ModParam_t *)(*gp_stLdcDbgRes)->pModParam)->ldc_clock);
    sstar_clk_put(hClk);
}

void HalLdcProcInit(void)
{
    g_pRootHalLdcDir = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_LDC);
    if (g_initHalLdcProc || !g_pRootHalLdcDir)
    {
        return;
    }
    g_initHalLdcProc = 1;
    if (!CamProcCreate("ldc_clock", g_pRootHalLdcDir, _HalLdcClockProcShow, _HalLdcClockProcWrite, NULL))
    {
        CamOsPrintf("debug hal init fail \n");
    }
}

void HalLdcProcDeInit(void)
{
    if (g_initHalLdcProc != 0)
    {
        g_initHalLdcProc = 0;
        CamProcRemoveEntry("ldc_clock",g_pRootHalLdcDir);
    }
}
