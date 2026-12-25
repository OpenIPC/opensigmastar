#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mi_venc_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../venc/mi_venc_debug.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "hal_debug.h"

#define VENC_LINE_LEN 128

extern MI_VENC_DEBUG_ModuleParam_t **g_ppstVencModuleParam;

static MI_VENC_DEBUG_ProcfsOps_t *_HAL_VENC_DEBUG_GetOps(void)
{
    if (!g_ppstVencModuleParam || !*g_ppstVencModuleParam || !(*g_ppstVencModuleParam)->pstVencProcfsOps)
    {
        DBG_ERR(51, "proc ops = NULL, need create dev\n");
        return NULL;
    }
    return (*g_ppstVencModuleParam)->pstVencProcfsOps;
}

static void _HAL_VENC_DEBUG_LogCtrlShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_VENC_DEBUG_ProcfsOps_t *pstOps = _HAL_VENC_DEBUG_GetOps();

    if (pstOps)
    {
        pstOps->VencProcShowLogCtrl((PROC_PRINT)CamProcSeqPrintf, m, pPrivData);
    }
}

static void _HAL_VENC_DEBUG_LogCtrlWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_VENC_DEBUG_ProcfsOps_t *pstOps = _HAL_VENC_DEBUG_GetOps();
    MI_U32 u32Level;

    if (pstOps && MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &u32Level))
    {
        pstOps->VencProcWriteLogCtrl(u32Level);
    }
}

static void _HAL_VENC_DEBUG_ExLogShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_VENC_DEBUG_ProcfsOps_t *pstOps = _HAL_VENC_DEBUG_GetOps();

    if (pstOps)
    {
        pstOps->VencProcShowExlog((PROC_PRINT)CamProcSeqPrintf, m, pPrivData);
    }
}

static void _HAL_VENC_DEBUG_ExLogWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_VENC_DEBUG_ProcfsOps_t *pstOps = _HAL_VENC_DEBUG_GetOps();
    char szLine[VENC_LINE_LEN];
    char *apcArg[3] = {NULL};
    MI_U32 u32Value;
    MI_U32 u32Ctx;
    int nArg;

    if (!pstOps)
    {
        return;
    }
    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    nArg = MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg));
    if (nArg >= 2 && !strcmp(apcArg[0], "ramlog") && MI_DEBUG_ParseNum(apcArg[1], 1, &u32Value))
    {
        pstOps->VencProcWriteRamlog((MI_U8 *)apcArg[0], u32Value, (MI_U8 *)apcArg[2]);
        return;
    }
    if (nArg == 3 && !strcmp(apcArg[0], "rclog") && MI_DEBUG_ParseNum(apcArg[1], U32_MAX, &u32Value)
        && MI_DEBUG_ParseNum(apcArg[2], U32_MAX, &u32Ctx))
    {
        pstOps->VencProcWriteRclog((MI_U8 *)apcArg[0], u32Value, u32Ctx);
        return;
    }
    DBG_ERR(105, "Wrong tag:please cat /proc/mi_modules/mi_venc/debug_hal/ex_log to see how to use\n");
}

static const MI_DEBUG_ProcFile_t g_astVencFile[] = {
    {"ex_log", _HAL_VENC_DEBUG_ExLogShow, _HAL_VENC_DEBUG_ExLogWrite},
    {"log_ctrl", _HAL_VENC_DEBUG_LogCtrlShow, _HAL_VENC_DEBUG_LogCtrlWrite},
};

static MI_DEBUG_ProcDir_t g_stVencDir = MI_DEBUG_PROC_DIR(g_astVencFile);

void HalVencProcInit(void)
{
    MI_DEBUG_CreateFiles(&g_stVencDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_VENC));
}

void HalVencProcDeInit(void)
{
    MI_DEBUG_RemoveFiles(&g_stVencDir);
}
