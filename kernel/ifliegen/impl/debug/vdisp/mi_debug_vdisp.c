#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "mi_debug_vdisp.h"
#include "mi_sys_internal.h"
#include "mi_vdisp_datatype.h"
#include "mi_vdisp_impl.h"

#define VDISP_DUMP_FILE_NAME_LEN 30
#define VDISP_DUMP_CNT_MAX       65534

#define VDISP_DEV_NUM ARRAY_SIZE(((MI_VDISP_IMPL_ModRes_t *)0)->astDevInfo)
#define VDISP_CHN_NUM ARRAY_SIZE(((MI_VDISP_IMPL_DevInfo_t *)0)->astChnInfo)

MI_VDISP_IMPL_ModDbgParams_t **g_pstVdispModDbgParam;

static const MI_VDISP_IMPL_ProcfsOps_t *_MI_VDISP_DEBUG_Ops(void)
{
    return (*g_pstVdispModDbgParam)->pstVdispProcfsOps;
}

static MI_S32 _MI_VDISP_DEBUG_SetChnStatus(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Chn;
    MI_BOOL bEnable;

    if (!MI_DEBUG_ParseNum((char *)argv[1], VDISP_CHN_NUM - 1, &u32Chn) || !MI_DEBUG_ParseOnOff((char *)argv[2], &bEnable))
    {
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    handle.OnPrintOut(handle, "chn= %d, status= %d\n", u32Chn, bEnable);
    return bEnable ? _MI_VDISP_DEBUG_Ops()->MI_VDISP_IMPL_EnableInputChannel(u8DevId, u32Chn)
                   : _MI_VDISP_DEBUG_Ops()->MI_VDISP_IMPL_DisableInputChannel(u8DevId, u32Chn);
}

static MI_S32 _MI_VDISP_DEBUG_SetChnPause(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Chn;
    MI_BOOL bPause;

    if (!MI_DEBUG_ParseNum((char *)argv[1], VDISP_CHN_NUM - 1, &u32Chn) || !MI_DEBUG_ParseOnOff((char *)argv[2], &bPause))
    {
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    handle.OnPrintOut(handle, "chn= %d, status= %d\n", u32Chn, bPause);
    return bPause ? _MI_VDISP_DEBUG_Ops()->MI_VDISP_IMPL_PauseInputChannel(u8DevId, u32Chn)
                  : _MI_VDISP_DEBUG_Ops()->MI_VDISP_IMPL_ResumeInputChannel(u8DevId, u32Chn);
}

static MI_S32 _MI_VDISP_DEBUG_SetChnToTop(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Chn;

    if (!MI_DEBUG_ParseNum((char *)argv[1], VDISP_CHN_NUM - 1, &u32Chn))
    {
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    handle.OnPrintOut(handle, "chn= %d\n", u32Chn);
    return _MI_VDISP_DEBUG_Ops()->MI_VDISP_IMPL_MoveToTop(u8DevId, u32Chn);
}

static MI_S32 _MI_VDISP_DEBUG_StartDev(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL bStart;

    if (!MI_DEBUG_ParseOnOff((char *)argv[1], &bStart))
    {
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    handle.OnPrintOut(handle, "u32DevId(%d), Start(%d)\n", u8DevId, bStart);
    return bStart ? _MI_VDISP_DEBUG_Ops()->MI_VDISP_IMPL_StartDev(u8DevId) : _MI_VDISP_DEBUG_Ops()->MI_VDISP_IMPL_StopDev(u8DevId);
}

static MI_S32 _MI_VDISP_DEBUG_SetDump(mi_sys_DebugHandle_t handle, MI_U32 u32DevId, MI_VDISP_IMPL_DebugInfo_t *pstDebug, const char *szPath,
                                      const char *szCnt, const char *szDirection)
{
    MI_VDISP_IMPL_ModRes_t *pstModRes = (*g_pstVdispModDbgParam)->pstVdispModRes;
    MI_U32 u32Cnt;
    MI_BOOL bDone;

    if (!MI_DEBUG_ParseNum(szCnt, VDISP_DUMP_CNT_MAX, &u32Cnt))
    {
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    if (!pstModRes->bInit)
    {
        return MI_VDISP_ERR_MOD_NOT_INIT;
    }

    CamOsRwsemDownWrite(&pstModRes->stDevLock[u32DevId]);
    bDone = MI_DEBUG_CopyPath((char *)pstDebug->u8Path, sizeof(pstDebug->u8Path) - VDISP_DUMP_FILE_NAME_LEN, szPath);
    if (bDone)
    {
        pstDebug->u32Cnt = u32Cnt;
    }
    CamOsRwsemUpWrite(&pstModRes->stDevLock[u32DevId]);

    if (!bDone)
    {
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    handle.OnPrintOut(handle, "dev= %d, filepath= %s \n", u32DevId, szPath);
    handle.OnPrintOut(handle, "dump %s cnt= %d \n", szDirection, u32Cnt);
    return MI_SUCCESS;
}

static MI_S32 _MI_VDISP_DEBUG_DumpIn(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *pastDevInfo = (*g_pstVdispModDbgParam)->pstVdispModRes->astDevInfo;
    MI_U32 u32Dev, u32Chn;

    if (!MI_DEBUG_ParseNum((char *)argv[1], VDISP_DEV_NUM - 1, &u32Dev) || !MI_DEBUG_ParseNum((char *)argv[2], VDISP_CHN_NUM - 1, &u32Chn))
    {
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    return _MI_VDISP_DEBUG_SetDump(handle, u32Dev, &pastDevInfo[u32Dev].astChnInfo[u32Chn].stInDebug, (char *)argv[3], (char *)argv[4], "in");
}

static MI_S32 _MI_VDISP_DEBUG_DumpOut(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *pastDevInfo = (*g_pstVdispModDbgParam)->pstVdispModRes->astDevInfo;
    MI_U32 u32Dev;

    if (!MI_DEBUG_ParseNum((char *)argv[1], VDISP_DEV_NUM - 1, &u32Dev))
    {
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    return _MI_VDISP_DEBUG_SetDump(handle, u32Dev, &pastDevInfo[u32Dev].stOutDebug, (char *)argv[2], (char *)argv[3], "out");
}

static MI_S32 _MI_VDISP_DEBUG_OnExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_DEBUG_Cmd_t astCmd[] = {
        {"enablechn", "[chnid, status(0: disable, 1: enable)]", 2, _MI_VDISP_DEBUG_SetChnStatus},
        {"pausechn", "[chnid, status(0: resume, 1: pause)]", 2, _MI_VDISP_DEBUG_SetChnPause},
        {"movetotop", "[chnid]", 1, _MI_VDISP_DEBUG_SetChnToTop},
        {"startdev", "[status(0: stop, 1: start)]", 1, _MI_VDISP_DEBUG_StartDev},
        {"dumpin", "[devid, chnid, path, cnt]", 4, _MI_VDISP_DEBUG_DumpIn},
        {"dumpout", "[devid, path, cnt]", 3, _MI_VDISP_DEBUG_DumpOut},
    };

    return MI_DEBUG_RunCmd(astCmd, ARRAY_SIZE(astCmd), handle, u8DevId, argc, argv, pUsrData);
}

static MI_BOOL _MI_VDISP_DEBUG_LockDev(MI_U8 u8DevId)
{
    MI_VDISP_IMPL_ModRes_t *pstModRes = (*g_pstVdispModDbgParam)->pstVdispModRes;

    if (!pstModRes->bInit || u8DevId >= VDISP_DEV_NUM)
    {
        return FALSE;
    }
    CamOsRwsemDownRead(&pstModRes->stDevLock[u8DevId]);
    return TRUE;
}

static void _MI_VDISP_DEBUG_UnlockDev(MI_U8 u8DevId)
{
    CamOsRwsemUpRead(&(*g_pstVdispModDbgParam)->pstVdispModRes->stDevLock[u8DevId]);
}

static MI_S32 _MI_VDISP_DEBUG_OnDumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    static const char *const aszStatus[] = {"UnInit", "Created", "Start", "Stop"};
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo = pUsrData;

    if (!_MI_VDISP_DEBUG_LockDev(u8DevId))
    {
        return MI_VDISP_ERR_MOD_NOT_INIT;
    }
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump VDISP DEV info ------------------------------\n");
    handle.OnPrintOut(handle, "%8s%12s%15s\n", "DevId", "DevStatus", "AllocatorCnt");
    handle.OnPrintOut(handle, "%8d%11s", u8DevId, pstDevInfo->eDevStatus < ARRAY_SIZE(aszStatus) ? aszStatus[pstDevInfo->eDevStatus] : "Unkown");
    handle.OnPrintOut(handle, "%12d", CamOsAtomicRead(&pstDevInfo->stAllocatorCnt));
    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "\r\n-------------------------- End dump VDISP DEV info --------------------------------\n");
    _MI_VDISP_DEBUG_UnlockDev(u8DevId);
    return MI_SUCCESS;
}

static MI_S32 _MI_VDISP_DEBUG_OnDumpInputPortAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    static const char *const aszStatus[] = {"UnInit", "Init", "Enabled", "Disabled", "Paused"};
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo;
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_U32 i;

    if (!_MI_VDISP_DEBUG_LockDev(u8DevId))
    {
        return MI_VDISP_ERR_MOD_NOT_INIT;
    }
    pstDevInfo = &(*g_pstVdispModDbgParam)->pstVdispModRes->astDevInfo[u8DevId];
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump VDISP INPUT CHN info (except for uninit chn)---------\n");
    handle.OnPrintOut(handle, "%8s%12s%8s%8s%8s%8s%12s%12s%12s%12s%13s%10s\n", "ChnId", "ChnStatus", "ChnX", "ChnY", "ChnW", "ChnH", "IsFreeRun",
                      "DoneCnt", "DropCnt", "NullCnt", "RunningCnt", "w/r/d");
    for (i = 0; i < VDISP_CHN_NUM; i++)
    {
        pstChnInfo = &pstDevInfo->astChnInfo[i];
        if (pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_UNINIT)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%8d", i);
        handle.OnPrintOut(handle, "%12s", pstChnInfo->eChnStatus < ARRAY_SIZE(aszStatus) ? aszStatus[pstChnInfo->eChnStatus] : "Unkown");
        handle.OnPrintOut(handle, "%8d", pstChnInfo->stChnAttr.u32OutX);
        handle.OnPrintOut(handle, "%8d", pstChnInfo->stChnAttr.u32OutY);
        handle.OnPrintOut(handle, "%8d", pstChnInfo->stChnAttr.u32OutWidth);
        handle.OnPrintOut(handle, "%8d", pstChnInfo->stChnAttr.u32OutHeight);
        handle.OnPrintOut(handle, "%10d", pstChnInfo->stChnAttr.s32IsFreeRun);
        handle.OnPrintOut(handle, "%13d", pstChnInfo->u32DoneCnt);
        handle.OnPrintOut(handle, "%12d", pstChnInfo->u32DropCnt);
        handle.OnPrintOut(handle, "%12d", pstChnInfo->u32NullCnt);
        handle.OnPrintOut(handle, "%10d", CamOsAtomicRead(&pstChnInfo->stAtomSubTask));
        handle.OnPrintOut(handle, "%10d %d %d\n", pstDevInfo->stOutBufQueue.u32Write, pstDevInfo->stOutBufQueue.au32Read[i],
                          pstDevInfo->stOutBufQueue.u32Done);
    }
    handle.OnPrintOut(handle, "\r\n-------------------------- End dump VDISP  INPUT CHN info ---------------------------------\n");
    _MI_VDISP_DEBUG_UnlockDev(u8DevId);
    return MI_SUCCESS;
}

static MI_S32 _MI_VDISP_DEBUG_OnDumpOutPortAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    const MI_VDISP_OutputPortAttr_t *pstAttr = &pstDevInfo->stOutPortAttr;
    const MI_VDISP_IMPL_RectangleOverlay_t *pstOverlay = &pstDevInfo->stRectangleOverlay;
    const MI_VDISP_IMPL_Rectangle_t *pstRect;
    MI_U32 i;

    if (!_MI_VDISP_DEBUG_LockDev(u8DevId))
    {
        return MI_VDISP_ERR_MOD_NOT_INIT;
    }
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump VDISP OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%9s%10s%9s%9s%9s%15s\n", "BgColor", "PixelFmt", "FrmRate", "Width", "Height", "DoneCnt");
    handle.OnPrintOut(handle, "%9x", pstAttr->u32BgColor);
    handle.OnPrintOut(handle, "%9d", pstAttr->ePixelFormat);
    handle.OnPrintOut(handle, "%9d", pstAttr->u32FrmRate);
    handle.OnPrintOut(handle, "%9d", pstAttr->u32Width);
    handle.OnPrintOut(handle, "%8d", pstAttr->u32Height);
    handle.OnPrintOut(handle, "%15d\n", pstDevInfo->u32OutDoneCnt);
    handle.OnPrintOut(handle, "\r\n-------------------------- End dump VDISP OUTPUT PORT info -------------------------\n");
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump overlay rectangle info -----------------------\n");
    handle.OnPrintOut(handle, "%9s%10s%9s%9s%9s\n", "ChnId", "X", "Y", "Width", "Height");
    for (i = 0; i < pstOverlay->u32RectangleCnt && i < ARRAY_SIZE(pstOverlay->stRect); i++)
    {
        pstRect = &pstOverlay->stRect[i];
        handle.OnPrintOut(handle, "%9d", pstRect->u32ChnId);
        handle.OnPrintOut(handle, "%9d", pstRect->u32X);
        handle.OnPrintOut(handle, "%9d", pstRect->u32Y);
        handle.OnPrintOut(handle, "%9d", pstRect->u32Width);
        handle.OnPrintOut(handle, "%8d\n", pstRect->u32Height);
    }
    handle.OnPrintOut(handle, "\r\n-------------------------- End dump overlay rectangle info -----------------------\n");
    _MI_VDISP_DEBUG_UnlockDev(u8DevId);
    return MI_SUCCESS;
}

static const mi_sys_ModuleDevProcfsOps_t g_stVdispOps = {
    .OnDumpDevAttr       = _MI_VDISP_DEBUG_OnDumpDevAttr,
    .OnDumpInputPortAttr = _MI_VDISP_DEBUG_OnDumpInputPortAttr,
    .OnDumpOutPortAttr   = _MI_VDISP_DEBUG_OnDumpOutPortAttr,
    .OnExecCmd           = _MI_VDISP_DEBUG_OnExecCmd,
};

void MI_DEBUG_VDISP_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_VDISP, "vdisp", &g_stVdispOps, (void ***)&g_pstVdispModDbgParam);
}

void MI_DEBUG_VDISP_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VDISP);
    CamOsPrintf("mi vdisp debug deinit success\n");
}
