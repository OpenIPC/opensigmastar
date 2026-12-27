#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "hal_debug.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "mi_debug_vif.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_vif_datatype.h"
#include "mi_vif_impl_datatype.h"

#define VIF_CORE_ID 0

static MI_VIF_IMPL_ProcfsOps_t *_HAL_VIF_DEBUG_GetOps(void)
{
    if (!g_pstVifModDbgParam || !*g_pstVifModDbgParam || !(*g_pstVifModDbgParam)->pstVifProcfsOps)
    {
        CamOsPrintf("[VIF] the driver has no debug functions\n");
        return NULL;
    }
    return (*g_pstVifModDbgParam)->pstVifProcfsOps;
}

static void _HAL_VIF_DEBUG_Show(CamProcSeqFile_t *m, MI_S32 (*pfnShow)(void *, MI_U8))
{
    CamOsMutexLock(&(*g_pstVifModDbgParam)->tLock);
    if ((*g_pstVifModDbgParam)->pstVifModRes && pfnShow)
        pfnShow(m, VIF_CORE_ID);
    CamOsMutexUnlock(&(*g_pstVifModDbgParam)->tLock);
}

static void _HAL_VIF_DEBUG_IntsShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_VIF_IMPL_ProcfsOps_t *pstOps = _HAL_VIF_DEBUG_GetOps();

    if (pstOps)
        _HAL_VIF_DEBUG_Show(m, pstOps->OnVIF_DEBUG_GetInts);
}

static void _HAL_VIF_DEBUG_InfoShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_VIF_IMPL_ProcfsOps_t *pstOps = _HAL_VIF_DEBUG_GetOps();

    if (pstOps)
        _HAL_VIF_DEBUG_Show(m, pstOps->OnVIF_DEBUG_GetInfo);
}

static void _HAL_VIF_DEBUG_FrameEventShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_VIF_IMPL_ProcfsOps_t *pstOps = _HAL_VIF_DEBUG_GetOps();

    if (pstOps)
        _HAL_VIF_DEBUG_Show(m, pstOps->OnVIF_DEBUG_GetWdmaInt);
}

static void _HAL_VIF_DEBUG_ClkShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_VIF_IMPL_ProcfsOps_t *pstOps = _HAL_VIF_DEBUG_GetOps();
    MI_BOOL bExtend                 = TRUE;
    MI_U32 u32CurClk                = 0;
    MI_U8 u8Mul                     = 0;
    MI_U8 u8Div                     = 0;
    MI_U32 u32Clk;
    MI_U32 i;

    if (!pstOps || !pstOps->OnVIF_DEBUG_GetClk || !pstOps->OnVIF_DEBUG_GetClkRateByIdx || !pstOps->OnVIF_DEBUG_GetClkDfs)
    {
        return;
    }
    pstOps->OnVIF_DEBUG_GetClk(VIF_CORE_ID, &u32CurClk);
    for (i = 0; (u32Clk = pstOps->OnVIF_DEBUG_GetClkRateByIdx(VIF_CORE_ID, i)) != 0; i++)
    {
        CamProcSeqPrintf(m, "[%d] %u%s\n", i, u32Clk, u32Clk == u32CurClk ? " <--" : "");
        if (u32Clk == u32CurClk)
        {
            bExtend = FALSE;
        }
    }
    if (bExtend)
    {
        u32Clk = pstOps->OnVIF_DEBUG_GetClkDfs(VIF_CORE_ID, &u8Mul, &u8Div);
        CamProcSeqPrintf(m, "Extend CLK %u:%u * %d / %d\n", u32CurClk, u32Clk, u8Mul, u8Div);
        return;
    }
    CamProcSeqPrintf(m, "Current CLK:%u\n", u32CurClk);
}

static void _HAL_VIF_DEBUG_ClkWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_VIF_IMPL_ProcfsOps_t *pstOps = _HAL_VIF_DEBUG_GetOps();
    MI_U32 u32Clk;

    if (pstOps && pstOps->OnVIF_DEBUG_SetClk && MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &u32Clk))
    {
        pstOps->OnVIF_DEBUG_SetClk(VIF_CORE_ID, u32Clk);
    }
}

static const MI_DEBUG_ProcFile_t g_astVifFile[] = {
    {"vif_clk", _HAL_VIF_DEBUG_ClkShow, _HAL_VIF_DEBUG_ClkWrite},
};

static const MI_DEBUG_ProcFile_t g_astVifCoreFile[] = {
    {"vif_ints", _HAL_VIF_DEBUG_IntsShow, NULL},
    {"vif_info", _HAL_VIF_DEBUG_InfoShow, NULL},
    {"frame_event", _HAL_VIF_DEBUG_FrameEventShow, NULL},
};

static MI_DEBUG_ProcDir_t g_stVifDir     = MI_DEBUG_PROC_DIR(g_astVifFile);
static MI_DEBUG_ProcDir_t g_stVifCoreDir = MI_DEBUG_PROC_DIR(g_astVifCoreFile);

static CamProcEntry_t *g_pstVifCoreEntry;

void HalVifProcInit(void)
{
    MI_DEBUG_CreateFiles(&g_stVifDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_VIF));
    if (!g_stVifDir.pstDir || g_pstVifCoreEntry)
    {
        return;
    }
    g_pstVifCoreEntry = CamProcMkdir("vif0", g_stVifDir.pstDir);
    MI_DEBUG_CreateFiles(&g_stVifCoreDir, g_pstVifCoreEntry);
}

void HalVifProcDeInit(void)
{
    MI_DEBUG_RemoveFiles(&g_stVifCoreDir);
    if (g_pstVifCoreEntry)
    {
        CamProcRemoveEntry("vif0", g_stVifDir.pstDir);
        g_pstVifCoreEntry = NULL;
    }
    MI_DEBUG_RemoveFiles(&g_stVifDir);
}
