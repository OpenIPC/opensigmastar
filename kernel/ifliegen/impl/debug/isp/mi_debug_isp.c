#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "hal_debug.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "mi_isp_datatype.h"
#include "mi_isp_impl_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

#define ISP_DEV_ID      0
#define ISP_CHN_NUM     ARRAY_SIZE(((MI_ISP_IMPL_DevRes_t *)0)->pstChnRes)
#define ISP_PORT_NUM    2
#define ISP_SUB_CHN_NUM ARRAY_SIZE(((MI_ISP_IMPL_ChnRes_t *)0)->stSubChnRes)
#define ISP_CHN_MAX     (ISP_CHN_NUM - 1)
#define ISP_PORT_MAX    (ISP_PORT_NUM - 1)
#define ISP_PASS_MAX    (E_MI_ISP_PASS_MAXNUM - 1)

MI_ISP_ModDbgParams_t **g_pstIspModDbgParam;

static MI_ISP_ProcfsOps_t *_MI_ISP_DEBUG_GetOps(void)
{
    return (*g_pstIspModDbgParam)->pstIspProcfsOps;
}

static MI_ISP_IMPL_DevRes_t *_MI_ISP_DEBUG_GetDev(void)
{
    return &(*g_pstIspModDbgParam)->pstIspModRes->stDevRes[ISP_DEV_ID];
}

static void _MI_ISP_DEBUG_UnlockChn(MI_U32 u32Chn)
{
    CamOsRwsemUpRead(_MI_ISP_DEBUG_GetDev()->pstIspChnnRwMutex[u32Chn]);
}

static MI_ISP_IMPL_ChnRes_t *_MI_ISP_DEBUG_LockChn(MI_U32 u32Chn)
{
    MI_ISP_IMPL_DevRes_t *pstDev = _MI_ISP_DEBUG_GetDev();
    MI_ISP_IMPL_ChnRes_t *pstChn;

    if (pstDev->bCreate != TRUE || !pstDev->pstIspChnnRwMutex[u32Chn])
    {
        return NULL;
    }
    CamOsRwsemDownRead(pstDev->pstIspChnnRwMutex[u32Chn]);
    pstChn = pstDev->pstChnRes[u32Chn];
    if (pstChn && pstChn->bCreate == TRUE)
    {
        return pstChn;
    }
    _MI_ISP_DEBUG_UnlockChn(u32Chn);
    return NULL;
}

static MI_ISP_IMPL_ChnRes_t *_MI_ISP_DEBUG_FindChn(mi_sys_DebugHandle_t handle, MI_U32 u32Chn)
{
    MI_ISP_IMPL_ChnRes_t *pstChn = _MI_ISP_DEBUG_LockChn(u32Chn);

    if (!pstChn)
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", u32Chn);
    }
    return pstChn;
}

static MI_BOOL _MI_ISP_DEBUG_CheckChn(mi_sys_DebugHandle_t handle, MI_U32 u32Chn)
{
    if (!_MI_ISP_DEBUG_FindChn(handle, u32Chn))
    {
        return FALSE;
    }
    _MI_ISP_DEBUG_UnlockChn(u32Chn);
    return TRUE;
}

static MI_ISP_IMPL_PassCommonRes_t *_MI_ISP_DEBUG_FindPass(mi_sys_DebugHandle_t handle, MI_U32 u32Chn, MI_U32 u32Pass)
{
    MI_ISP_IMPL_ChnRes_t *pstChn = _MI_ISP_DEBUG_FindChn(handle, u32Chn);

    return pstChn ? _MI_ISP_DEBUG_GetOps()->OnISP_PASS_GetPassCommonRes(pstChn, u32Pass) : NULL;
}

static MI_ISP_IMPL_PortDebugInfo_t *_MI_ISP_DEBUG_FindPort(mi_sys_DebugHandle_t handle, MI_U32 u32Chn, MI_U32 u32Port)
{
    MI_ISP_IMPL_ChnRes_t *pstChn = _MI_ISP_DEBUG_FindChn(handle, u32Chn);
    MI_ISP_IMPL_PassId_e ePass;

    if (!pstChn)
    {
        return NULL;
    }
    ePass = pstChn->stOutPortRes[u32Port].ePassId;
    if (ePass > ISP_PASS_MAX)
    {
        handle.OnPrintOut(handle, "port[%d] is not set up\n", u32Port);
        _MI_ISP_DEBUG_UnlockChn(u32Chn);
        return NULL;
    }
    return &_MI_ISP_DEBUG_GetOps()->OnISP_PASS_GetPassCommonRes(pstChn, ePass)->stOutputPortRes[u32Port].stPortDebugInfo;
}

static MI_S32 _MI_ISP_DEBUG_DumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pstModRes = (*g_pstIspModDbgParam)->pstIspModRes;
    MI_ISP_IMPL_DevRes_t *pstDev       = &pstModRes->stDevRes[ISP_DEV_ID];
    MI_ISP_IMPL_IsrAttr_t *pstIsr      = &pstDev->stIspIsrAttr;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP module info --------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%9s\n", "InitCnt", "chip", "version");
    handle.OnPrintOut(handle, "%9d%6d%9d\n", pstModRes->u32InitCnt, pstModRes->eCurrChipIdx, pstModRes->u32ChipRevision);
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP module info --------------------------------\n");
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP Dev info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%11s%9s%8s%4s%6s%5s%10s%14s%9s%12s%15s%15s%13s%8s\n", "DevId", "CreChnNum", "Devmask", "cmdq", "En",
                      "Mode", "num", "VsyncCnt", "FrameDoneCnt", "DropCnt", "CrcFailCnt", "RdmaVfcFailCnt", "3dnrVfcFailCnt",
                      "fifofullcnt", "rstcnt");
    if (pstDev->bCreate == TRUE)
    {
        handle.OnPrintOut(handle, "%7d%11d%9d%8s%4d%6d%5d", u8DevId, pstDev->u8CreateChnlNum, pstDev->stIspDevAttr.u32DevStitchMask,
                          pstDev->pstCmdQInf ? "yes" : "no", pstIsr->bEnIrq, pstIsr->u32IrqEnMode, pstIsr->u32IrqNum);
        handle.OnPrintOut(handle, "%10d%14d%9d%12d%15d%15d%13d%8d\n", pstIsr->u32VsyncCnt, pstIsr->u32FrameDoneCnt, pstIsr->u32FrameDropCnt,
                          pstIsr->u32CrcFailCnt, pstIsr->u32RDMAVFCFailCnt, pstIsr->u323DNRVFCFailCnt, pstIsr->u32FifoFullCnt,
                          pstModRes->pstModuleDbgAttr->stDevDbgAttr[ISP_DEV_ID].u32DevResetCnt);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP dev %d info --------------------------------\n", u8DevId);
    return MI_SUCCESS;
}

static void _MI_ISP_DEBUG_PrintInterval(mi_sys_DebugHandle_t handle, char *szFmt, const MI_ISP_IMPL_DbgCBFunc_t *pstDbg)
{
    handle.OnPrintOut(handle, szFmt, pstDbg->u64Cnt, pstDbg->u64MaxIntervalEnterTime[0], pstDbg->u64MinIntervalEnterTime[0]);
}

static void _MI_ISP_DEBUG_DumpPassInput(mi_sys_DebugHandle_t handle, MI_ISP_IMPL_ChnRes_t *pstChn, MI_U32 u32Chn, MI_U32 u32Pass)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPass = _MI_ISP_DEBUG_GetOps()->OnISP_PASS_GetPassCommonRes(pstChn, u32Pass);
    MI_ISP_IMPL_PassInputRes_t *pstIn    = &pstPass->stInputPortRes[0];
    MI_SYS_WindowRect_t *pstRect         = &pstIn->stInputRect;
    char szPixel[MI_DEBUG_PIXEL_NAME_LEN];

    MI_DEBUG_PixelName(pstIn->eInputPixel, szPixel);
    handle.OnPrintOut(handle, "%7d%7d%9d%7d%7d%8d%8d", ISP_DEV_ID, u32Chn, u32Pass, pstChn->bStart, pstChn->stIspChnAttr.u32SensorBindId,
                      pstChn->stIspChnAttr.u32Sync3AType, pstChn->u32TotalMultiChnNum);
    handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)(%4d,%4d)", pstRect->u16X, pstRect->u16Y, pstRect->u16Width, pstRect->u16Height,
                      pstChn->stSubChnRes[0].ispCfg.inCfg.rect.w, pstChn->stSubChnRes[0].ispCfg.inCfg.rect.h);
    handle.OnPrintOut(handle, "%10s%10d%8d%6d%7d\n", szPixel, pstIn->stInputBuffInfo.eCompressMode,
                      pstIn->stInputBuffInfo.stPlaneBuffInfo[0].u32Stride[0], CamOsAtomicRead(&pstPass->stAtomTask),
                      pstPass->stPassDbgInfo.u32Atom0Cnt);
}

static void _MI_ISP_DEBUG_DumpPassTime(mi_sys_DebugHandle_t handle, MI_ISP_IMPL_ChnRes_t *pstChn, MI_U32 u32Chn, MI_U32 u32Pass)
{
    MI_ISP_IMPL_PassDbgInfo_t *pstDbg = &_MI_ISP_DEBUG_GetOps()->OnISP_PASS_GetPassCommonRes(pstChn, u32Pass)->stPassDbgInfo;

    handle.OnPrintOut(handle, "%7d%7d%9d", ISP_DEV_ID, u32Chn, u32Pass);
    handle.OnPrintOut(handle, "%5llu/%4llu", pstDbg->u64IspProcessMaxTime, pstDbg->u64IspProcessCurTime);
    _MI_ISP_DEBUG_PrintInterval(handle, "%6llu/%6llu/%6llu", &pstDbg->stPrePareFuncDbg);
    _MI_ISP_DEBUG_PrintInterval(handle, "%6llu/%6llu/%6llu", &pstDbg->stEnqueFuncDbg);
    _MI_ISP_DEBUG_PrintInterval(handle, "%6llu/%6llu/%6llu", &pstDbg->stBarierFuncDbg);
    _MI_ISP_DEBUG_PrintInterval(handle, "%7llu/%6llu/%6llu", &pstDbg->stCheckInFuncDbg);
    _MI_ISP_DEBUG_PrintInterval(handle, "%8llu/%6llu/%6llu", &pstDbg->stCheckOutFuncDbg);
    _MI_ISP_DEBUG_PrintInterval(handle, "%6llu/%6llu/%6llu", &pstDbg->stDequeFuncDbg);
    handle.OnPrintOut(handle, "%9llu%11d\n", pstDbg->u64DropTaskCnt, pstDbg->u32EnqueOutTaskNullCnt);
}

static void _MI_ISP_DEBUG_DumpChnParam(mi_sys_DebugHandle_t handle, MI_ISP_IMPL_ChnRes_t *pstChn, MI_U32 u32Chn)
{
    MI_ISP_ChnParam_t *pstParam = &pstChn->stSubChnRes[0].stIspChnParam;
    ISP_ChnConfig_t *pstCfg     = &pstChn->stSubChnRes[0].ispCfg;

    handle.OnPrintOut(handle, "%7d%7d%5d(%4d,%5d)%11d", ISP_DEV_ID, u32Chn, pstParam->eRot, pstParam->bMirror, pstParam->bFlip,
                      pstParam->e3DNRLevel);
    handle.OnPrintOut(handle, "%9d%11d%13d%5d%5d%7d%7d\n", pstParam->eHDRType, pstParam->eHDRFusionType, pstParam->u16HDRExposureMask,
                      pstParam->bY2bEnable, pstParam->bLdcEnable, pstCfg->aiCfg.aiBnrType, pstCfg->aiCfg.aiWdrType);
}

static void _MI_ISP_DEBUG_ForEachPass(mi_sys_DebugHandle_t handle,
                                      void (*pfnDump)(mi_sys_DebugHandle_t, MI_ISP_IMPL_ChnRes_t *, MI_U32, MI_U32))
{
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_U32 u32Pass;
    MI_U32 i;

    for (i = 0; i < ISP_CHN_NUM; i++)
    {
        pstChn = _MI_ISP_DEBUG_LockChn(i);
        if (!pstChn)
        {
            continue;
        }
        for (u32Pass = 0; u32Pass <= ISP_PASS_MAX; u32Pass++)
        {
            if (!_MI_ISP_DEBUG_GetOps()->OnISP_PASS_IsSkip(pstChn, u32Pass))
            {
                pfnDump(handle, pstChn, i, u32Pass);
            }
        }
        _MI_ISP_DEBUG_UnlockChn(i);
    }
}

static MI_S32 _MI_ISP_DEBUG_DumpChannelAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_U32 i;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%9s%7s%7s%8s%8s%21s%11s%10s%10s%8s%6s%7s\n", "DevId", "ChnId", "PassId", "start", "SnrId", "sync3A",
                      "chnNum", "Crop", "InSize", "pixel", "Compress", "Stride", "Atom", "Atom0");
    _MI_ISP_DEBUG_ForEachPass(handle, _MI_ISP_DEBUG_DumpPassInput);
    handle.OnPrintOut(handle, "\r\n%7s%7s%5s%12s%11s%9s%11s%13s%5s%5s%7s%7s\n", "DevId", "ChnId", "Rot", "bMirr/flip", "3DNRLevel",
                      "HdrMode", "HdrFusion", "HdrExposure", "Y2B", "Ldc", "AiBnr", "AiWdr");
    for (i = 0; i < ISP_CHN_NUM; i++)
    {
        pstChn = _MI_ISP_DEBUG_LockChn(i);
        if (pstChn)
        {
            _MI_ISP_DEBUG_DumpChnParam(handle, pstChn, i);
            _MI_ISP_DEBUG_UnlockChn(i);
        }
    }
    handle.OnPrintOut(handle, "\r\n %7s%7s%9s%10s%20s%20s%20s%21s%22s%20s%9s%11s\n", "DevId", "ChnId", "PassId", "PTMax/Cur",
                      "PreCnt/MaxIv/MinIv", "EnqCnt/MaxIv/MinIv", "BarCnt/MaxIv/MinIv", "checkin/MaxIv/MinIv", "checkout/MaxIv/MinIv",
                      "DeqCnt/MaxIv/MinIv", "DropCnt", "EnqOTNull");
    _MI_ISP_DEBUG_ForEachPass(handle, _MI_ISP_DEBUG_DumpPassTime);
    handle.OnPrintOut(handle, "-------------------------- End dump ISP CHN info -------------------------------\n");
    return MI_SUCCESS;
}

static void _MI_ISP_DEBUG_DumpOutPixel(mi_sys_DebugHandle_t handle, MI_ISP_IMPL_PassOutputRes_t *pstPort, MI_ISP_IMPL_ChnRes_t *pstChn)
{
    char szAll[ARRAY_SIZE(pstPort->stOutputBuffInfo.stPlaneBuffInfo) * MI_DEBUG_PIXEL_NAME_LEN] = "";
    char szPixel[MI_DEBUG_PIXEL_NAME_LEN];
    MI_U32 u32Len = 0;
    MI_U32 i;

    for (i = 0; i < pstChn->u32TotalMultiChnNum && i < ARRAY_SIZE(pstPort->stOutputBuffInfo.stPlaneBuffInfo); i++)
    {
        MI_DEBUG_PixelName(pstPort->stOutputBuffInfo.stPlaneBuffInfo[i].ePixelFormat, szPixel);
        u32Len += CamOsSnprintf(&szAll[u32Len], sizeof(szAll) - u32Len, "%s ", szPixel);
    }
    handle.OnPrintOut(handle, "%15s\n", pstPort->bEnable == TRUE ? szAll : "NULL");
}

static void _MI_ISP_DEBUG_DumpPassOutput(mi_sys_DebugHandle_t handle, MI_ISP_IMPL_ChnRes_t *pstChn, MI_U32 u32Chn, MI_U32 u32Pass)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPass = _MI_ISP_DEBUG_GetOps()->OnISP_PASS_GetPassCommonRes(pstChn, u32Pass);
    MI_ISP_IMPL_PassOutputRes_t *pstPort;
    MI_ISP_IMPL_PortDebugInfo_t *pstDbg;
    MI_SYS_WindowRect_t *pstCrop;
    MI_U32 i;

    for (i = 0; i < ISP_PORT_NUM; i++)
    {
        pstPort = &pstPass->stOutputPortRes[i];
        pstDbg  = &pstPort->stPortDebugInfo;
        pstCrop = &pstPort->stOutPutParam.stCropRect;
        handle.OnPrintOut(handle, "%7d%7d%9d%8d%10s%8d%10d", ISP_DEV_ID, u32Chn, u32Pass, i,
                          MI_DEBUG_BindTypeName(pstPort->stBindSetting.u16BindMode), pstPort->bEnable, pstPort->stOutPutParam.eCompressMode);
        handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)%8d", pstCrop->u16X, pstCrop->u16Y, pstCrop->u16Width, pstCrop->u16Height,
                          pstPort->stOutputBuffInfo.stPlaneBuffInfo[0].u32Stride[0]);
        handle.OnPrintOut(handle, "%8llu%9llu%11llu%6d.%02d", pstDbg->u64GetOutputBufferCnt, pstDbg->u64GetOutputBuffFailCnt,
                          pstDbg->u64FinishOutputBufferCnt, pstDbg->u16PortFps, pstDbg->u16FloatFps);
        _MI_ISP_DEBUG_DumpOutPixel(handle, pstPort, pstChn);
    }
}

static MI_S32 _MI_ISP_DEBUG_DumpOutPortAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%9s%8s%10s%8s%10s%21s%8s%8s%9s%11s%9s%15s\n", "DevId", "ChnId", "PassId", "PortId", "bindtype",
                      "Enable", "Compress", "PortCrop", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps", "Pixel");
    _MI_ISP_DEBUG_ForEachPass(handle, _MI_ISP_DEBUG_DumpPassOutput);
    handle.OnPrintOut(handle, "-------------------------- End dump ISP OUTPUT PORT info -------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdStopChn(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL bOff = !strcmp((char *)argv[2], "OFF");
    MI_U32 u32Chn;

    if (!MI_DEBUG_ParseNum((char *)argv[1], ISP_CHN_MAX, &u32Chn) || (!bOff && strcmp((char *)argv[2], "ON")))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!_MI_ISP_DEBUG_CheckChn(handle, u32Chn))
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    handle.OnPrintOut(handle, "Chn %d set stop %s \r\n", u32Chn, argv[2]);
    return bOff ? _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_StartChannel(ISP_DEV_ID, u32Chn)
                : _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_StopChannel(ISP_DEV_ID, u32Chn);
}

static MI_S32 _MI_ISP_DEBUG_CmdDumpTaskFile(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[]    = {ISP_CHN_MAX, U16_MAX - 1, U16_MAX - 1};
    static const MI_U32 au32OptMax[] = {1, ISP_PASS_MAX, 1, S32_MAX};
    MI_U32 au32Opt[]                 = {0, E_MI_ISP_POST_PASSID, 0, 0};
    MI_ISP_IMPL_PassCommonRes_t *pstPass;
    MI_ISP_IMPL_PassDbgInfo_t *pstDbg;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_BOOL bOk;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val)
        || !MI_DEBUG_ParseNums(&argv[5], min_t(MI_U32, argc - 5, ARRAY_SIZE(au32OptMax)), au32OptMax, au32Opt))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstPass = _MI_ISP_DEBUG_FindPass(handle, au32Val[0], au32Opt[1]);
    if (!pstPass)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstDbg = &pstPass->stPassDbgInfo;
    bOk    = MI_DEBUG_CopyPath((char *)pstDbg->s8DumpFilePath, sizeof(pstDbg->s8DumpFilePath), (char *)argv[4]);
    if (bOk)
    {
        pstDbg->bExtInfoEN = au32Opt[0];
        if (argc > 7)
        {
            pstDbg->bOnlyDumpResChange = au32Opt[2];
            handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", pstDbg->bOnlyDumpResChange);
        }
        if (argc > 8)
        {
            pstDbg->bDumpPort = au32Opt[3];
            handle.OnPrintOut(handle, "bDumpPort = %d\n", pstDbg->bDumpPort);
        }
        pstDbg->u16DumpInTaskFileNum  = au32Val[1];
        pstDbg->u16DumpOutTaskFileNum = au32Val[2];
        handle.OnPrintOut(handle, "ChanID %d u16DumpInTaskFileNum %d u16DumpOutTaskFileNum %d filepath %s \r\n", au32Val[0], au32Val[1],
                          au32Val[2], pstDbg->s8DumpFilePath);
    }
    _MI_ISP_DEBUG_UnlockChn(au32Val[0]);
    return bOk ? MI_SUCCESS : MI_ERR_SYS_ILLEGAL_PARAM;
}

static MI_S32 _MI_ISP_DEBUG_CmdSetAtom(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, U8_MAX, ISP_PASS_MAX};
    MI_U32 au32Val[]              = {0, 0, E_MI_ISP_POST_PASSID};
    MI_ISP_IMPL_PassCommonRes_t *pstPass;

    if (!MI_DEBUG_ParseNums(&argv[1], argc > 3 ? 3 : 2, au32Max, au32Val) || !au32Val[1])
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstPass = _MI_ISP_DEBUG_FindPass(handle, au32Val[0], au32Val[2]);
    if (!pstPass)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstPass->u8InitAtomValue = au32Val[1];
    _MI_ISP_DEBUG_UnlockChn(au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdClearBuf(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, ISP_PORT_MAX, 1, 1, 1, ISP_PASS_MAX};
    MI_U32 au32Val[]              = {0, 0, 0, 0, 0, E_MI_ISP_PRE_PASSID};
    MI_ISP_IMPL_PassCommonRes_t *pstPass;

    if (!MI_DEBUG_ParseNums(&argv[1], argc > 6 ? 6 : 5, au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstPass = _MI_ISP_DEBUG_FindPass(handle, au32Val[0], au32Val[5]);
    if (!pstPass)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstPass->stPassDbgInfo.bClearInputBuffer = au32Val[2];
    pstPass->stPassDbgInfo.bClearDoneBuffer  = au32Val[4];
    _MI_ISP_DEBUG_UnlockChn(au32Val[0]);
    return g_miSysInternalApis.mi_sys_SetOutputPortBufClearConf(_MI_ISP_DEBUG_GetDev()->hMiDev, au32Val[0], au32Val[5], au32Val[1],
                                                                au32Val[3]);
}

static MI_S32 _MI_ISP_DEBUG_CmdDebugLv(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_U32 u32Level;
    MI_U32 u32Chn;
    MI_U32 i;

    if (argc == 2)
    {
        if (!MI_DEBUG_ParseNum((char *)argv[1], U32_MAX, &u32Level))
        {
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr->stDevDbgAttr[ISP_DEV_ID].u32Dbglev = u32Level;
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", u32Level);
        return MI_SUCCESS;
    }
    if (!MI_DEBUG_ParseNum((char *)argv[1], ISP_CHN_MAX, &u32Chn) || !MI_DEBUG_ParseNum((char *)argv[2], U32_MAX, &u32Level))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChn = _MI_ISP_DEBUG_FindChn(handle, u32Chn);
    if (!pstChn)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    for (i = 0; i <= ISP_PASS_MAX; i++)
    {
        _MI_ISP_DEBUG_GetOps()->OnISP_PASS_GetPassCommonRes(pstChn, i)->stPassDbgInfo.u32Dbglev = u32Level;
    }
    _MI_ISP_DEBUG_UnlockChn(u32Chn);
    handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %u \r\n", u32Chn, u32Level);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdSkipFrame(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, U8_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!_MI_ISP_DEBUG_CheckChn(handle, au32Val[0]))
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    handle.OnPrintOut(handle, "ChanID %d skip Frame %d \r\n", au32Val[0], au32Val[1]);
    return _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_SkipFrame(ISP_DEV_ID, au32Val[0], au32Val[1]);
}

static MI_S32 _MI_ISP_DEBUG_CmdClearBindQ(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, 1, ISP_PASS_MAX};
    MI_U32 au32Val[]              = {0, 0, E_MI_ISP_PRE_PASSID};
    MI_ISP_IMPL_PassCommonRes_t *pstPass;

    if (!MI_DEBUG_ParseNums(&argv[1], argc > 3 ? 3 : 2, au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstPass = _MI_ISP_DEBUG_FindPass(handle, au32Val[0], au32Val[2]);
    if (!pstPass)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstPass->stPassDbgInfo.bClearBindQ = au32Val[1];
    _MI_ISP_DEBUG_UnlockChn(au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdFpsTh(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, ISP_PORT_MAX, U16_MAX, U16_MAX};
    MI_ISP_IMPL_PortDebugInfo_t *pstPort;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstPort = _MI_ISP_DEBUG_FindPort(handle, au32Val[0], au32Val[1]);
    if (!pstPort)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstPort->u16FpsTh      = au32Val[2];
    pstPort->u16FpsFloatTh = au32Val[3];
    _MI_ISP_DEBUG_UnlockChn(au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdPtsTh(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, ISP_PORT_MAX, U32_MAX, U32_MAX};
    MI_ISP_IMPL_PortDebugInfo_t *pstPort;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstPort = _MI_ISP_DEBUG_FindPort(handle, au32Val[0], au32Val[1]);
    if (!pstPort)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstPort->u64PtsIntervalMinUs = au32Val[2];
    pstPort->u64PtsIntervalMaxUs = au32Val[3];
    _MI_ISP_DEBUG_UnlockChn(au32Val[0]);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdEnablePort(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, ISP_PORT_MAX, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!_MI_ISP_DEBUG_CheckChn(handle, au32Val[0]))
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", au32Val[0], au32Val[1], au32Val[2]);
    return au32Val[2] ? _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_EnableOutputPort(ISP_DEV_ID, au32Val[0], au32Val[1])
                      : _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_DisableOutputPort(ISP_DEV_ID, au32Val[0], au32Val[1]);
}

static MI_S32 _MI_ISP_DEBUG_CmdSendOneFrame(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, 1};
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_U32 i;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChn = _MI_ISP_DEBUG_FindChn(handle, au32Val[0]);
    if (!pstChn)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    for (i = 0; i <= ISP_PASS_MAX; i++)
    {
        _MI_ISP_DEBUG_GetOps()->OnISP_PASS_GetPassCommonRes(pstChn, i)->stPassDbgInfo.bSendOneFrame = au32Val[1];
    }
    _MI_ISP_DEBUG_UnlockChn(au32Val[0]);
    handle.OnPrintOut(handle, "ChanID %d, bSendOneFrame %d \r\n", au32Val[0], au32Val[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_ApplyChnParam(mi_sys_DebugHandle_t handle, MI_U32 u32Chn, MI_ISP_ChnParam_t *pstParam)
{
    MI_ISP_ProcfsOps_t *pstOps = _MI_ISP_DEBUG_GetOps();
    MI_S32 s32Ret;

    handle.OnPrintOut(handle,
                      "chn %d, 3dnrlevel %d, hdr %d, rot %d, bmirror %d, bflip %d, by2bEn %d, HDRFusionType %d, HDRExposureMask %d\n", u32Chn,
                      pstParam->e3DNRLevel, pstParam->eHDRType, pstParam->eRot, pstParam->bMirror, pstParam->bFlip, pstParam->bY2bEnable,
                      pstParam->eHDRFusionType, pstParam->u16HDRExposureMask);
    pstOps->OnISP_IMPL_StopChannel(ISP_DEV_ID, u32Chn);
    s32Ret = pstOps->OnISP_IMPL_SetChnParam(ISP_DEV_ID, u32Chn, pstParam);
    pstOps->OnISP_IMPL_StartChannel(ISP_DEV_ID, u32Chn);
    return s32Ret;
}

static MI_S32 _MI_ISP_DEBUG_GetChnParam(mi_sys_DebugHandle_t handle, MI_U32 u32Chn, MI_ISP_ChnParam_t *pstParam)
{
    if (!_MI_ISP_DEBUG_CheckChn(handle, u32Chn))
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    CamOsMemset(pstParam, 0, sizeof(*pstParam));
    return _MI_ISP_DEBUG_GetOps()->OnISP_IMPL_GetChnParam(ISP_DEV_ID, u32Chn, pstParam);
}

static MI_S32 _MI_ISP_DEBUG_CmdDnrLevel(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, U8_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_ISP_ChnParam_t stParam;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (_MI_ISP_DEBUG_GetChnParam(handle, au32Val[0], &stParam) != MI_SUCCESS)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    stParam.e3DNRLevel = au32Val[1];
    return _MI_ISP_DEBUG_ApplyChnParam(handle, au32Val[0], &stParam);
}

static MI_S32 _MI_ISP_DEBUG_CmdChnParam(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32HdrMax[] = {E_MI_ISP_HDR_TYPE_MAX - 1, E_MI_ISP_HDR_FUSION_TYPE_MAX - 1, U16_MAX};
    static const MI_U32 au32RotMax[] = {E_MI_SYS_ROTATE_NUM - 1, 1, 1};
    static const MI_U32 au32AllMax[] = {
        U8_MAX, E_MI_ISP_HDR_TYPE_MAX - 1, E_MI_SYS_ROTATE_NUM - 1, 1, 1, 1, E_MI_ISP_HDR_FUSION_TYPE_MAX - 1, U16_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32AllMax)];
    const char *szWhat = (char *)argv[1];
    MI_ISP_ChnParam_t stParam;
    MI_U32 u32Chn;

    if (!MI_DEBUG_ParseNum((char *)argv[2], ISP_CHN_MAX, &u32Chn))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (_MI_ISP_DEBUG_GetChnParam(handle, u32Chn, &stParam) != MI_SUCCESS)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    if (!strcmp(szWhat, "3dnr") && MI_DEBUG_ParseNum((char *)argv[3], U8_MAX, &au32Val[0]))
    {
        stParam.e3DNRLevel = au32Val[0];
    }
    else if (!strcmp(szWhat, "y2b") && MI_DEBUG_ParseNum((char *)argv[3], 1, &au32Val[0]))
    {
        stParam.bY2bEnable = au32Val[0];
    }
    else if (!strcmp(szWhat, "hdr") && argc > 5 && MI_DEBUG_ParseNums(&argv[3], ARRAY_SIZE(au32HdrMax), au32HdrMax, au32Val))
    {
        stParam.eHDRType           = au32Val[0];
        stParam.eHDRFusionType     = au32Val[1];
        stParam.u16HDRExposureMask = au32Val[2];
    }
    else if (!strcmp(szWhat, "rot") && argc > 5 && MI_DEBUG_ParseNums(&argv[3], ARRAY_SIZE(au32RotMax), au32RotMax, au32Val))
    {
        stParam.eRot    = au32Val[0];
        stParam.bMirror = au32Val[1];
        stParam.bFlip   = au32Val[2];
    }
    else if (!strcmp(szWhat, "all") && argc > 10 && MI_DEBUG_ParseNums(&argv[3], ARRAY_SIZE(au32AllMax), au32AllMax, au32Val))
    {
        stParam.e3DNRLevel         = au32Val[0];
        stParam.eHDRType           = au32Val[1];
        stParam.eRot               = au32Val[2];
        stParam.bMirror            = au32Val[3];
        stParam.bFlip              = au32Val[4];
        stParam.bY2bEnable         = au32Val[5];
        stParam.eHDRFusionType     = au32Val[6];
        stParam.u16HDRExposureMask = au32Val[7];
    }
    else
    {
        handle.OnPrintOut(handle, "cmd count: %d,function cmd : %s,unsupprot,only support 3dnr/hdr/rot/y2b/all.\n", argc, szWhat);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    return _MI_ISP_DEBUG_ApplyChnParam(handle, u32Chn, &stParam);
}

static MI_S32 _MI_ISP_DEBUG_CmdResetHw(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDev = _MI_ISP_DEBUG_GetDev();
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_ISP_IMPL_SubChnRes_t *pstSub;
    MI_U32 u32Chn;
    MI_U32 i;

    handle.OnPrintOut(handle, "isp dev %d resethw.\n", ISP_DEV_ID);
    for (u32Chn = 0; u32Chn < ISP_CHN_NUM; u32Chn++)
    {
        if (pstDev->bCreate != TRUE || !pstDev->pstIspChnnRwMutex[u32Chn])
        {
            continue;
        }
        CamOsRwsemDownWrite(pstDev->pstIspChnnRwMutex[u32Chn]);
        pstChn = pstDev->pstChnRes[u32Chn];
        for (i = 0; pstChn && pstChn->bCreate == TRUE && i < pstChn->u32TotalMultiChnNum && i < ISP_SUB_CHN_NUM; i++)
        {
            pstSub = &pstChn->stSubChnRes[i];
            _MI_ISP_DEBUG_GetOps()->OnDRV_ISP_ResetChannel(pstSub->u32MhalDevId, pstSub->u32MhalChnId);
            pstSub->ispCfg.needUpdate = TRUE;
            pstSub->bHwReset          = TRUE;
        }
        CamOsRwsemUpWrite(pstDev->pstIspChnnRwMutex[u32Chn]);
    }
    (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr->stDevDbgAttr[ISP_DEV_ID].u32DevResetCnt++;
    return MI_SUCCESS;
}

static MI_BOOL _MI_ISP_DEBUG_ParseCrop(MI_U8 **argv, MI_SYS_WindowRect_t *pstCrop)
{
    static const MI_U32 au32Max[] = {U16_MAX, U16_MAX, U16_MAX, U16_MAX};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(argv, ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return FALSE;
    }
    pstCrop->u16X      = au32Val[0];
    pstCrop->u16Y      = au32Val[1];
    pstCrop->u16Width  = au32Val[2];
    pstCrop->u16Height = au32Val[3];
    return TRUE;
}

static MI_S32 _MI_ISP_DEBUG_CmdOutputParam(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32IdMax[]  = {ISP_CHN_MAX, ISP_PORT_MAX};
    static const MI_U32 au32FmtMax[] = {E_MI_SYS_PIXEL_FRAME_FORMAT_MAX - 1, E_MI_SYS_COMPRESS_MODE_BUTT - 1};
    MI_ISP_ProcfsOps_t *pstOps       = _MI_ISP_DEBUG_GetOps();
    const char *szWhat               = (char *)argv[1];
    MI_ISP_OutPortParam_t stParam;
    MI_U32 au32Id[ARRAY_SIZE(au32IdMax)];
    MI_U32 au32Val[ARRAY_SIZE(au32FmtMax)];
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNums(&argv[2], ARRAY_SIZE(au32IdMax), au32IdMax, au32Id))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    if (!_MI_ISP_DEBUG_CheckChn(handle, au32Id[0]))
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    CamOsMemset(&stParam, 0, sizeof(stParam));
    s32Ret = pstOps->OnISP_IMPL_GetOutputPortParam(ISP_DEV_ID, au32Id[0], au32Id[1], &stParam);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (!strcmp(szWhat, "pixel") && MI_DEBUG_ParseNum((char *)argv[4], au32FmtMax[0], &au32Val[0]))
    {
        stParam.ePixelFormat = au32Val[0];
    }
    else if (!strcmp(szWhat, "compress") && MI_DEBUG_ParseNum((char *)argv[4], au32FmtMax[1], &au32Val[1]))
    {
        stParam.eCompressMode = au32Val[1];
    }
    else if (!strcmp(szWhat, "all") && argc > 9 && MI_DEBUG_ParseNums(&argv[4], ARRAY_SIZE(au32FmtMax), au32FmtMax, au32Val)
             && _MI_ISP_DEBUG_ParseCrop(&argv[6], &stParam.stCropRect))
    {
        stParam.ePixelFormat  = au32Val[0];
        stParam.eCompressMode = au32Val[1];
    }
    else if (strcmp(szWhat, "crop") || argc < 8 || !_MI_ISP_DEBUG_ParseCrop(&argv[4], &stParam.stCropRect))
    {
        handle.OnPrintOut(handle, "cmd count: %d,function cmd : %s,unsupprot,only support pixel/compress/crop/all.\n", argc, szWhat);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstOps->OnISP_IMPL_DisableOutputPort(ISP_DEV_ID, au32Id[0], au32Id[1]);
    s32Ret = pstOps->OnISP_IMPL_SetOutputPortParam(ISP_DEV_ID, au32Id[0], au32Id[1], &stParam);
    pstOps->OnISP_IMPL_EnableOutputPort(ISP_DEV_ID, au32Id[0], au32Id[1]);
    return s32Ret;
}

static MI_S32 _MI_ISP_DEBUG_CmdCrcMode(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, 1};
    MI_ISP_ProcfsOps_t *pstOps    = _MI_ISP_DEBUG_GetOps();
    MI_ISP_IMPL_PassId_e ePass    = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChn = _MI_ISP_DEBUG_FindChn(handle, au32Val[0]);
    if (!pstChn)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    pstOps->OnISP_TRANS_FuncToPassId(0, pstChn, &ePass);
    pstOps->OnISP_PASS_GetPassCommonRes(pstChn, ePass)->stOutputPortRes[ISP_PORT_MAX].stPortDebugInfo.bCrcCheck = au32Val[1];
    _MI_ISP_DEBUG_UnlockChn(au32Val[0]);
    handle.OnPrintOut(handle, "set chn %d,port %d,crcmode %d\n", au32Val[0], ISP_PORT_MAX, au32Val[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdDataGen(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {ISP_CHN_MAX, 1};
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_U32 i;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstChn = _MI_ISP_DEBUG_FindChn(handle, au32Val[0]);
    if (!pstChn)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    for (i = 0; i < pstChn->u32TotalMultiChnNum && i < ISP_SUB_CHN_NUM; i++)
    {
        _MI_ISP_DEBUG_GetOps()->OnDRV_ISP_ConfigDataGen(pstChn->stSubChnRes[i].u32MhalDevId, pstChn->stSubChnRes[i].u32MhalChnId,
                                                        au32Val[1]);
    }
    _MI_ISP_DEBUG_UnlockChn(au32Val[0]);
    handle.OnPrintOut(handle, "Dev %d ChanID %d DataGen Set %d \r\n", ISP_DEV_ID, au32Val[0], au32Val[1]);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdCmdqTimeout(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pstModRes     = (*g_pstIspModDbgParam)->pstIspModRes;
    MI_ISP_IMPL_CallusermodeCfg_t *pstCfg = &pstModRes->pstModuleDbgAttr->stDevDbgAttr[ISP_DEV_ID].stCmdqTimeoutDbgCfg[0];
    MI_U32 u32Enable;

    if (!MI_DEBUG_ParseNum((char *)argv[1], 1, &u32Enable) || pstModRes->stDevRes[ISP_DEV_ID].bCreate != TRUE)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstCfg->bEnable = FALSE;
    CamOsSnprintf(pstCfg->s8KeyWord, sizeof(pstCfg->s8KeyWord), "%s", argv[2]);
    CamOsSnprintf(pstCfg->s8CmdLine, sizeof(pstCfg->s8CmdLine), "%s", argv[3]);
    CamOsSnprintf(pstCfg->s8DumpInfoPath, sizeof(pstCfg->s8DumpInfoPath), "%s", argv[4]);
    pstCfg->bEnable = u32Enable;
    handle.OnPrintOut(handle, "dev[%d] cmdqtimeout debug enable [%d], cmd([%s]\t[%s]\t[%s]). \n", ISP_DEV_ID, pstCfg->bEnable,
                      pstCfg->s8KeyWord, pstCfg->s8CmdLine, pstCfg->s8DumpInfoPath);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdPlaneNum(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Num;

    if (!MI_DEBUG_ParseInt((char *)argv[1], -1, ISP_SUB_CHN_NUM, &s32Num))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    (*g_pstIspModDbgParam)->pstIspModRes->pstModuleDbgAttr->s32ModuleTotalPlanenum = s32Num;
    handle.OnPrintOut(handle, "ModuleTotalPlanenum %d \r\n", s32Num);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DEBUG_CmdSetSnrPadSort(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_U8 au8Map[sizeof(pstChn->u8SensorPadMap)] = {0};
    MI_U32 u32Chn;
    MI_U32 u32Pad;
    MI_U32 i;

    if (argc > 2 + sizeof(au8Map) || !MI_DEBUG_ParseNum((char *)argv[1], ISP_CHN_MAX, &u32Chn))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    for (i = 0; i < argc - 2; i++)
    {
        if (!MI_DEBUG_ParseNum((char *)argv[i + 2], ISP_SUB_CHN_NUM - 1, &u32Pad))
        {
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
        au8Map[i] = u32Pad;
        handle.OnPrintOut(handle, "%d : sensorpad_%d \r\n", i, u32Pad);
    }
    pstChn = _MI_ISP_DEBUG_FindChn(handle, u32Chn);
    if (!pstChn)
    {
        return MI_ERR_SYS_INVALID_CHNID;
    }
    CamOsMemcpy(pstChn->u8SensorPadMap, au8Map, sizeof(au8Map));
    _MI_ISP_DEBUG_UnlockChn(u32Chn);
    return MI_SUCCESS;
}

static const MI_DEBUG_Cmd_t g_astIspCmd[] = {
    {"stopchnl", "[chnid ON/OFF]", 2, _MI_ISP_DEBUG_CmdStopChn},
    {"dumptaskfile", "[chnid InputCnt OutputCnt /path/ ExtInfoEn passid bOnlyDumpResChange bdumpport]", 4, _MI_ISP_DEBUG_CmdDumpTaskFile},
    {"setatom", "[chnid AtomValue(1 or more) passid]", 2, _MI_ISP_DEBUG_CmdSetAtom},
    {"clearbuf", "[chnid portid bClearInput bclearoutput bcleardonebuff passid]", 5, _MI_ISP_DEBUG_CmdClearBuf},
    {"debuglv",
     "[level](1:isp api,2:flow,4:check irq done) or [chnid level](1:check buffer,2:check loop,4:check frame pts,8:check fence done,16:check "
     "func time,32:check sidebandmsg)",
     1, _MI_ISP_DEBUG_CmdDebugLv},
    {"skipframe", "[chnid skipnum]", 2, _MI_ISP_DEBUG_CmdSkipFrame},
    {"clearbindq", "[chnid bclear passid]", 2, _MI_ISP_DEBUG_CmdClearBindQ},
    {"fpsth", "[chnid portid fpsint fpsfloat passid]", 4, _MI_ISP_DEBUG_CmdFpsTh},
    {"ptsth", "[chnid portid minptsinv maxptsinv passid]", 4, _MI_ISP_DEBUG_CmdPtsTh},
    {"enableport", "[chnid portid bEn]", 3, _MI_ISP_DEBUG_CmdEnablePort},
    {"sendoneframe", "[chnid bEn]", 2, _MI_ISP_DEBUG_CmdSendOneFrame},
    {"dnrlevel", "[chnid e3DNRLevel]", 2, _MI_ISP_DEBUG_CmdDnrLevel},
    {"resethw", "", 0, _MI_ISP_DEBUG_CmdResetHw},
    {"outputparam",
     "[pixel chnid portid pixelmode] or [compress chnid portid compressmode] or [crop chnid portid cropX cropY cropW cropH] or [all chnid "
     "portid pixelmode compressmode cropX cropY cropW cropH]",
     4, _MI_ISP_DEBUG_CmdOutputParam},
    {"crcmode", "[chnid crcmode](0:not used, 1: used)", 2, _MI_ISP_DEBUG_CmdCrcMode},
    {"datagen", "[chnid bEn]", 2, _MI_ISP_DEBUG_CmdDataGen},
    {"cmdqtimeout", "[bEn keyword cmdline dumppath]", 4, _MI_ISP_DEBUG_CmdCmdqTimeout},
    {"chnparam",
     "[3dnr chnid 3dnrlevel] or [hdr chnid hdrmode HDRFusionType HDRExposureMask] or [rot chnid rot mirror flip] or [y2b chnid y2bEn] or "
     "[all chnid 3dnrlevel hdrmode rot mirror flip y2bEn HDRFusionType HDRExposureMask]",
     3, _MI_ISP_DEBUG_CmdChnParam},
    {"planenum", "[module total plane num, -1 for default]", 1, _MI_ISP_DEBUG_CmdPlaneNum},
    {"setsnrpadsort", "[chnid firstShowSnrPadId SecondShowSnrPadId ...]", 2, _MI_ISP_DEBUG_CmdSetSnrPadSort},
};

static MI_S32 _MI_ISP_DEBUG_ExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astIspCmd, ARRAY_SIZE(g_astIspCmd), handle, u8DevId, argc, argv, pUsrData);
}

static const mi_sys_ModuleDevProcfsOps_t g_stIspOps = {
    .OnDumpDevAttr     = _MI_ISP_DEBUG_DumpDevAttr,
    .OnDumpChannelAttr = _MI_ISP_DEBUG_DumpChannelAttr,
    .OnDumpOutPortAttr = _MI_ISP_DEBUG_DumpOutPortAttr,
    .OnExecCmd         = _MI_ISP_DEBUG_ExecCmd,
    .OnDbgHalInit      = HalIspProcInit,
    .OnDbgHalDeInit    = HalIspProcDeInit,
};

void MI_DEBUG_Isp_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_ISP, "isp", &g_stIspOps, (void ***)&g_pstIspModDbgParam);
}

void MI_DEBUG_Isp_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_ISP);
}
