#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_debug.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../sys/mi_sys_inferGraph.h"
#include "../sys/mi_sys_buf_mgr.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "../sys/mi_sys_chunk.h"
#include "../sys/mi_sys_modparam.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_frc.h"
#include "sys/mi_sys_impl.h"
#include "../sys/mi_sys_proc.h"
#include "../sys/mi_sys_mprotect.h"
#include "../sys/mi_sys_common_param.h"
#include "mi_vif_datatype.h"
#include "../vif/hal/chip/iford/hal_vif_datatype.h"
#include "../vif/drv/pub/drv_vif_datatype.h"
#include "../vif/mi/mi_vif_impl_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "hal_debug.h"

extern MI_VIF_IMPL_ModDbgParams_t **g_pstVifModDbgParam;

#define VIF_CORE_NUM 1

MI_U32 g_initHalVifProc;

CamProcEntry_t *g_pRootVifHalDir;

CamProcEntry_t *g_pRootVifCoreDir[VIF_CORE_NUM];

static void _HAL_VIF_DEBUG_IntsShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetInts != NULL)
    {
        (*(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetInts)(m, *(MI_U8 *)v);
    }
}

static void _HAL_VIF_DEBUG_InfoShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetInfo != NULL)
    {
        (*(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetInfo)(m, *(MI_U8 *)v);
    }
}

static void _HAL_VIF_DEBUG_FrameEventShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetWdmaInt != NULL)
    {
        (*(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetWdmaInt)(m, *(MI_U8 *)v);
    }
}

static void _HAL_VIF_DEBUG_ClkStore(char *u8Buf, int nLen, void *v)
{
    s32 s32Ret;
    MI_U32 stU32;
    char cVals[128] = {0};

    if (nLen > 0x7e)
    {
        nLen = 0x7f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    s32Ret = CamOsSscanf(cVals, "%u", &stU32);
    if (s32Ret == 1)
    {
        if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_SetClk == NULL)
        {
            DBG_ERR(114, "DRV_VIF_MODULE_SetClkRate %p err\n", (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_SetClk);
        }
        else
        {
            (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_SetClk(0, stU32);
        }
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
}

static void _HAL_VIF_DEBUG_ClkShow(CamProcSeqFile_t *m, void *v)
{
    MI_U32  u32CurClkRate = 0;
    MI_U32  u32Rate;
    MI_U32  i;
    MI_BOOL bExtClk = TRUE;
    MI_U8   u8ExtClkNumerator, u8ExtClkDenominator;

    if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetClk)
    {
        DBG_ERR(62, "DRV_SENSOR_MODULE_GetCsiClkRate %p err \n", (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetClk);
    }
    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetClk(0, &u32CurClkRate);
    for (i = 0; (u32Rate = (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetClkRateByIdx(0, i)) != 0; i++)
    {
        if (u32Rate == u32CurClkRate)
        {
            CamProcSeqPrintf(m, "[%d] %lu <--\n", i, u32Rate);
            bExtClk = FALSE;
        }
        else
        {
            CamProcSeqPrintf(m, "[%d] %lu\n", i, u32Rate);
        }
    }
    if (bExtClk)
    {
        u32Rate = (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetClkDfs(0, &u8ExtClkNumerator, &u8ExtClkDenominator);
        CamProcSeqPrintf(m, "Extend CLK %lu:%lu * %d / %d\n", u32CurClkRate, u32Rate, u8ExtClkNumerator, u8ExtClkDenominator);
    }
    else
    {
        CamProcSeqPrintf(m, "Current CLK:%lu\n", u32CurClkRate);
    }
}

void HalVifProcInit(void)
{
    char  szName[16] = {0};
    MI_U8 u8CoreId   = 0;

    g_pRootVifHalDir = MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_VIF);
    if (g_initHalVifProc || !g_pRootVifHalDir)
    {
        DBG_ERR(160, "%s L:%d, g_initHalVifProc:%d, g_pRootVifHalDir:%d\n", __FUNCTION__, 160, g_initHalVifProc, g_pRootVifHalDir);
        return;
    }
    if (!CamProcCreate("vif_clk", g_pRootVifHalDir, _HAL_VIF_DEBUG_ClkShow, _HAL_VIF_DEBUG_ClkStore, NULL))
    {
        DBG_ERR(166, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 166);
        goto fail_clk;
    }
    for (u8CoreId = 0; u8CoreId < VIF_CORE_NUM; u8CoreId++)
    {
        CamOsSprintf(szName, "vif%d", u8CoreId);
        g_pRootVifCoreDir[u8CoreId] = CamProcMkdir(szName, g_pRootVifHalDir);
        if (!g_pRootVifCoreDir[u8CoreId])
        {
            goto fail_dir;
        }
        if (!CamProcCreate("vif_ints", g_pRootVifCoreDir[u8CoreId], _HAL_VIF_DEBUG_IntsShow, NULL, &u8CoreId))
        {
            DBG_ERR(180, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 180);
            goto fail_ints;
        }
        if (!CamProcCreate("vif_info", g_pRootVifCoreDir[u8CoreId], _HAL_VIF_DEBUG_InfoShow, NULL, &u8CoreId))
        {
            DBG_ERR(186, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 186);
            goto fail_info;
        }
        if (!CamProcCreate("frame_event", g_pRootVifCoreDir[u8CoreId], _HAL_VIF_DEBUG_FrameEventShow, NULL, &u8CoreId))
        {
            DBG_ERR(192, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 192);
            goto fail_event;
        }
    }
    g_initHalVifProc = 1;
    return;

fail_clk:
    CamProcRemoveEntry("vif_clk", g_pRootVifHalDir);
fail_dir:
    CamProcRemoveEntry(szName, g_pRootVifHalDir);
fail_ints:
    CamProcRemoveEntry("vif_ints", g_pRootVifCoreDir[u8CoreId]);
fail_info:
    CamProcRemoveEntry("vif_info", g_pRootVifCoreDir[u8CoreId]);
fail_event:
    CamProcRemoveEntry("frame_event", g_pRootVifCoreDir[u8CoreId]);
}

void HalVifProcDeInit(void)
{
    char  szName[16] = {0};
    MI_U8 u8CoreId;

    if (!g_initHalVifProc)
    {
        return;
    }
    CamProcRemoveEntry("vif_clk", g_pRootVifHalDir);
    for (u8CoreId = 0; u8CoreId < VIF_CORE_NUM; u8CoreId++)
    {
        CamOsSprintf(szName, "vif%d", u8CoreId);
        CamProcRemoveEntry(szName, g_pRootVifHalDir);
        CamProcRemoveEntry("vif_ints", g_pRootVifCoreDir[u8CoreId]);
        CamProcRemoveEntry("vif_info", g_pRootVifCoreDir[u8CoreId]);
        CamProcRemoveEntry("frame_event", g_pRootVifCoreDir[u8CoreId]);
    }
    g_initHalVifProc = 0;
}
