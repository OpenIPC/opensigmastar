#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_debug.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../sys/hal_common/hashtable.h"
#include "../sys/hal_common/hal_cmdq_reg.h"
#include "../sys/hal_common/hal_cmdq_misc.h"
#include "../sys/hal_common/drvcmdq_stat.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../sys/mi_sys_inferGraph.h"
#include "../sys/mi_sys_buf_mgr.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "../sys/mi_sys_chunk.h"
#include "../sys/mi_sys_modparam.h"
#include "../sys/mi_sys_cmdq.h"
#include "../sys/mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "../sys/mi_sys_proc.h"
#include "../sys/mi_sys_mprotect.h"
#include "../sys/mi_sys_common_param.h"
#include "mi_vif_datatype.h"
#include "../vif/hal/chip/ifado/hal_vif_datatype.h"
#include "../vif/drv/pub/drv_vif_datatype.h"
#include "../vif/mi/mi_vif_impl_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "hal_debug.h"

extern MI_VIF_IMPL_ModDbgParams_t **g_pstVifModDbgParam;

static void _HAL_VIF_DEBUG_ClkShow(CamProcSeqFile_t *m, void *v);
static void _HAL_VIF_DEBUG_ClkStore(char *u8Buf, int nLen, void *v);
static void _HAL_VIF_DEBUG_IntsShow(CamProcSeqFile_t *m, void *v);
static void _HAL_VIF_DEBUG_InfoShow(CamProcSeqFile_t *m, void *v);
static void _HAL_VIF_DEBUG_FrameEventShow(CamProcSeqFile_t *m, void *v);

MI_U32 g_initHalVifProc;

CamProcEntry_t *g_pRootVifHalDir;

CamProcEntry_t *g_pRootVifCoreDir[1];

static void _HAL_VIF_DEBUG_IntsShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetInts != (void *)0)
    {
        (*(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetInts)(m, *(MI_U8 *)v);
        return;
    }
    return;
}

static void _HAL_VIF_DEBUG_InfoShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetInfo != (void *)0)
    {
        (*(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetInfo)(m, *(MI_U8 *)v);
        return;
    }
    return;
}

static void _HAL_VIF_DEBUG_FrameEventShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetWdmaInt != (void *)0)
    {
        (*(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetWdmaInt)(m, *(MI_U8 *)v);
        return;
    }
    return;
}

static void _HAL_VIF_DEBUG_ClkStore(char *u8Buf, int nLen, void *v)
{
    s32 sts32;
    MI_U32 stU32;
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
    if (nLen > 0x7e)
    {
        nLen = 0x7f;
    }
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%u", &stU32);
    if (sts32 == 1)
    {
        if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_SetClk == (void *)0)
        {
            DBG_ERR(113, "DRV_VIF_MODULE_SetClkRate %p err\n", (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_SetClk);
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
    return;
}

static void _HAL_VIF_DEBUG_ClkShow(CamProcSeqFile_t *m, void *v)
{
    MS_BOOL bVal;
    MI_U32 stU32;
    MI_U32 stU322;
    u8 u8Val;
    u8 u8Val2;
    MI_U32 stU32s[2];

    stU32s[0] = 0;
    if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetClk == (void *)0)
    {
        DBG_ERR(62, "OnVIF_DEBUG_GetClk %p err \n", (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetClk);
    }
    bVal = true;
    stU322 = 0;
    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetClk(0, stU32s);
    while (stU32 = (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetClkRateByIdx(0, stU322), stU32 != 0)
    {
        if (stU32s[0] == stU32)
        {
            CamProcSeqPrintf(m, "[%d] %lu <--\n", stU322, stU32s[0]);
            bVal = false;
        }
        else
        {
            CamProcSeqPrintf(m, "[%d] %lu\n", stU322, stU32);
        }
        stU322++;
    }
    if (bVal)
    {
        stU322 = (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_GetClkDfs(0, &u8Val, &u8Val2);
        CamProcSeqPrintf(m, "Extend CLK %lu:%lu * %d / %d\n", stU32s[0], stU322, (u32)u8Val, (u32)u8Val2);
    }
    else
    {
        CamProcSeqPrintf(m, "Current CLK:%lu\n", stU32s[0]);
    }
    return;
}

void HalVifProcInit(void)
{
    CamProcEntry_t *pVal;
    u32 u32Val;
    u8 u8Val;
    char cVals[16];

    u8Val = 0;
    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    cVals[4] = 0;
    cVals[5] = 0;
    cVals[6] = 0;
    cVals[7] = 0;
    cVals[8] = 0;
    cVals[9] = 0;
    cVals[10] = 0;
    cVals[11] = 0;
    cVals[12] = 0;
    cVals[13] = 0;
    cVals[14] = 0;
    cVals[15] = 0;
    g_pRootVifHalDir = MI_DEVICE_GetProcHalDir_Tag(6);
    if ((g_initHalVifProc == 0) && (g_pRootVifHalDir != (CamProcEntry_t *)0))
    {
        pVal = CamProcCreate("vif_clk", g_pRootVifHalDir, _HAL_VIF_DEBUG_ClkShow, _HAL_VIF_DEBUG_ClkStore, (void *)0);
        if (pVal == (CamProcEntry_t *)0)
        {
            DBG_ERR(165, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0xa5);
            CamProcRemoveEntry("vif_clk", g_pRootVifHalDir);
            CamProcRemoveEntry(cVals, g_pRootVifHalDir);
            CamProcRemoveEntry("vif_ints", g_pRootVifCoreDir[u8Val]);
            CamProcRemoveEntry("vif_info", g_pRootVifCoreDir[u8Val]);
            CamProcRemoveEntry("frame_event", g_pRootVifCoreDir[u8Val]);
        }
        else
        {
            u8Val = 0;
            do
            {
                CamOsSprintf(cVals, "vif%d", 0);
                u32Val = (u32)u8Val;
                pVal = CamProcMkdir(cVals, g_pRootVifHalDir);
                g_pRootVifCoreDir[u32Val] = pVal;
                if (pVal == (CamProcEntry_t *)0)
                {
                    CamProcRemoveEntry(cVals, g_pRootVifHalDir);
                    CamProcRemoveEntry("vif_ints", g_pRootVifCoreDir[u8Val]);
                    CamProcRemoveEntry("vif_info", g_pRootVifCoreDir[u8Val]);
                    CamProcRemoveEntry("frame_event", g_pRootVifCoreDir[u8Val]);
                    return;
                }
                pVal = CamProcCreate("vif_ints", pVal, _HAL_VIF_DEBUG_IntsShow, (CamProcWriteCb)0, &u8Val);
                if (pVal == (CamProcEntry_t *)0)
                {
                    DBG_ERR(179, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0xb3);
                    CamProcRemoveEntry("vif_ints", g_pRootVifCoreDir[u8Val]);
                    CamProcRemoveEntry("vif_info", g_pRootVifCoreDir[u8Val]);
                    CamProcRemoveEntry("frame_event", g_pRootVifCoreDir[u8Val]);
                    return;
                }
                pVal = CamProcCreate("vif_info", g_pRootVifCoreDir[u8Val], _HAL_VIF_DEBUG_InfoShow, (CamProcWriteCb)0, &u8Val);
                if (pVal == (CamProcEntry_t *)0)
                {
                    DBG_ERR(185, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0xb9);
                    CamProcRemoveEntry("vif_info", g_pRootVifCoreDir[u8Val]);
                    CamProcRemoveEntry("frame_event", g_pRootVifCoreDir[u8Val]);
                    return;
                }
                pVal = CamProcCreate("frame_event", g_pRootVifCoreDir[u8Val], _HAL_VIF_DEBUG_FrameEventShow, (CamProcWriteCb)0, &u8Val);
                if (pVal == (CamProcEntry_t *)0)
                {
                    DBG_ERR(191, "%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0xbf);
                    CamProcRemoveEntry("frame_event", g_pRootVifCoreDir[u8Val]);
                    return;
                }
                u8Val++;
            } while (u8Val == 0);
            g_initHalVifProc = 1;
        }
    }
    else
    {
        DBG_ERR(159, "%s L:%d, g_initHalVifProc:%d, g_pRootVifHalDir:%d\n", __FUNCTION__, 0x9f, g_initHalVifProc, g_pRootVifHalDir);
    }
    return;
}

void HalVifProcDeInit(void)
{
    char cVals[16];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    cVals[4] = 0;
    cVals[5] = 0;
    cVals[6] = 0;
    cVals[7] = 0;
    cVals[8] = 0;
    cVals[9] = 0;
    cVals[10] = 0;
    cVals[11] = 0;
    cVals[12] = 0;
    cVals[13] = 0;
    cVals[14] = 0;
    cVals[15] = 0;
    if (g_initHalVifProc != 0)
    {
        CamProcRemoveEntry("vif_clk", g_pRootVifHalDir);
        CamOsSprintf(cVals, "vif%d", 0);
        CamProcRemoveEntry(cVals, g_pRootVifHalDir);
        CamProcRemoveEntry("vif_ints", g_pRootVifCoreDir[0]);
        CamProcRemoveEntry("vif_info", g_pRootVifCoreDir[0]);
        CamProcRemoveEntry("frame_event", g_pRootVifCoreDir[0]);
        g_initHalVifProc = 0;
    }
    return;
}
