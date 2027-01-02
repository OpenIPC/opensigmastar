#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_condition.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "cam_proc_wrapper.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "cam_device_wrapper.h"
#include "mi_disp_datatype.h"
#include "disp/mi_disp_impl_datatype.h"
#include "../disp/mi_disp_modparam.h"
#include "../disp/hal_common/disp_debug.h"
#include "../disp/mi_disp_common.h"
#include "mi_wbc_impl.h"
#include "mi_debug.h"

#define WBC_AT_LEAST_ONE(x) ((x) < 2 ? 1 : (x))

MI_S32 MI_WBC_DEBUG_TraceOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_WBC_DEBUG_SetStatDuration(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_WBC_DEBUG_SetCrcType(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_WBC_DEBUG_SetCompressMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_WBC_DEBUG_DumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_WBC_IMPL_ModRefOpsParam_t **gp_stWbcModRefOpsParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astWbcDbgFsCmds[5] = {
    {.pu8Cmd = "dumpframe", .fpExecCmd = MI_WBC_DEBUG_DumpFrame},
    {.pu8Cmd = "setcompress", .fpExecCmd = MI_WBC_DEBUG_SetCompressMode},
    {.pu8Cmd = "setcrctype", .fpExecCmd = MI_WBC_DEBUG_SetCrcType},
    {.pu8Cmd = "setstatdut", .fpExecCmd = MI_WBC_DEBUG_SetStatDuration},
    {.pu8Cmd = "trace", .fpExecCmd = MI_WBC_DEBUG_TraceOnOff},
};

void MI_WBC_DEBUG_DumpFrameFromDevRes(MI_DISP_IMPL_WbcRes_t *pstWbcRes, MI_SYS_BufInfo_t *pstBufInfo)
{
    u16 u16Val;
    u32 u32Val;
    char *pcVal;
    MI_SYS_PixelFormat_e ePixelFormat;
    u32 u32Val2;
    MI_S8 s8FilePath[256];

    ePixelFormat = pstBufInfo->stFrameData.ePixelFormat;
    u32Val2 = pstBufInfo->stFrameData.u32Stride[0];
    u16Val = pstBufInfo->stFrameData.u16Height;
    switch (ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            pcVal = "yuv422yuyv";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            pcVal = "yuv422yvyu";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            pcVal = "yuv422uyvy";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            pcVal = "yuv422vyuy";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            pcVal = "argb8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            pcVal = "abgr8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            pcVal = "bgra8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            pcVal = "rgb565";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            pcVal = "argb1555";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            pcVal = "yuv422sp";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            pcVal = "yuv420sp";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            pcVal = "yuv420nv21";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            pcVal = "yuv422p";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            pcVal = "yuv420p";
            break;
        default:
            pcVal = "UNKNOWN";
            break;
    }
    u32Val = pstWbcRes->u32DumpFrameSeq;
    pstWbcRes->u32DumpFrameSeq = u32Val + 1;
    CamOsSprintf((char *)s8FilePath, "%s/dump_disp_wbc%d_size%u_%hu_%s_frame%u.yuv", (char *)pstWbcRes->pu8DumpFramePath, pstWbcRes->u32WbcId, u32Val2, u16Val, pcVal, u32Val);
    (*gp_stWbcModRefOpsParam)->stWbcProcfsOps.DumpFrame(pstBufInfo, s8FilePath);
}

MI_S32 MI_WBC_DEBUG_DumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_WbcRes_t *pstWbcRes;

    MI_BUG_ON(42, u8DevId >= (*gp_stWbcModRefOpsParam)->pstModRes->stCapabilityCfg.u32WbcDeviceCnt);
    MI_BUG_ON(43, !handle.OnPrintOut);
    if (argc != 2)
    {
        return MI_ERR_DISP_FAILED;
    }
    pstWbcRes = (*gp_stWbcModRefOpsParam)->stWbcProcfsOps.GetDevRes(u8DevId);
    MI_BUG_ON(51, !pstWbcRes);
    CamOsTsemDown(&pstWbcRes->stWbcResSem);
    if (!pstWbcRes->pstOnScreenOutputTask)
    {
        CamOsTsemUp(&pstWbcRes->stWbcResSem);
        return MI_ERR_DISP_FAILED;
    }
    CamOsStrncpy((char *)pstWbcRes->pu8DumpFramePath, (char *)argv[1], CamOsStrlen((char *)argv[1]) + 1);
    MI_WBC_DEBUG_DumpFrameFromDevRes(pstWbcRes, pstWbcRes->pstOnScreenOutputTask->pastOutputPortBufInfo[0]);
    CamOsTsemUp(&pstWbcRes->stWbcResSem);
    return MI_SUCCESS;
}

MI_S32 MI_WBC_DEBUG_SetCompressMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_WBC_IMPL_ModRefOpsParam_t **ppstModRefOpsParam;
    MI_DISP_IMPL_WbcRes_t *pstWbcRes;
    MI_SYS_CompressMode_e eCompressMode;
    MI_DISP_IMPL_ModRes_t *pstModRes;
    MI_SYS_FrameBufExtraConfig_t stOutputAlignment;

    pstModRes = (*gp_stWbcModRefOpsParam)->pstModRes;
    CamOsMemset(&stOutputAlignment, 0, sizeof(stOutputAlignment));
    MI_BUG_ON(80, pstModRes->stCapabilityCfg.u32WbcDeviceCnt <= u8DevId);
    MI_BUG_ON(81, !handle.OnPrintOut);
    pstWbcRes = (*gp_stWbcModRefOpsParam)->stWbcProcfsOps.GetDevRes(u8DevId);
    MI_BUG_ON(83, !pstWbcRes);
    if (argc < 2)
    {
        return MI_ERR_DISP_FAILED;
    }
    eCompressMode = CamOsStrtoul((char *)argv[1], NULL, 0);
    ppstModRefOpsParam = gp_stWbcModRefOpsParam;
    if ((eCompressMode & 0xff) < E_MI_SYS_COMPRESS_MODE_BUTT)
    {
        pstWbcRes->stWbcAttr.eCompressMode = eCompressMode & 0xff;
        (*ppstModRefOpsParam)->stWbcProcfsOps.GetOnputPortBufConfig(u8DevId, &stOutputAlignment);
        g_mi_sys_internal_apis.mi_sys_SetOutputPortBufExtConf(pstWbcRes->hDevSysHandle, 0, 0, 0, &stOutputAlignment);
        pstWbcRes->bAttrChange = 1;
    }
    return 0;
}

MI_S32 MI_WBC_DEBUG_SetCrcType(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_WbcRes_t *pstWbcRes;
    u32 u32Val;

    MI_BUG_ON(116, ((*gp_stWbcModRefOpsParam)->pstModRes->stCapabilityCfg).u32WbcDeviceCnt <= u8DevId);
    MI_BUG_ON(117, !handle.OnPrintOut);
    pstWbcRes = (*gp_stWbcModRefOpsParam)->stWbcProcfsOps.GetDevRes(u8DevId);
    MI_BUG_ON(119, !pstWbcRes);
    if ((argc < 2) || (u32Val = CamOsStrtoul((char *)argv[1], NULL, 0), 2 < u32Val))
    {
        return MI_ERR_DISP_FAILED;
    }
    pstWbcRes->s32CrcType = u32Val;
    return 0;
}

MI_S32 MI_WBC_DEBUG_SetStatDuration(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_PerfStatInfo_t *pstPerfStatInfo;
    MI_DISP_IMPL_WbcRes_t *pstWbcRes;
    MI_U32 u32StatDurationSec;

    MI_BUG_ON(152, !handle.OnPrintOut);
    if (argc < 2)
    {
        return MI_ERR_DISP_FAILED;
    }
    pstWbcRes = (*gp_stWbcModRefOpsParam)->stWbcProcfsOps.GetDevRes(u8DevId);
    MI_BUG_ON(160, !pstWbcRes);
    pstPerfStatInfo = &pstWbcRes->stPerfStatInfo;
    u32StatDurationSec = CamOsStrtoul((char *)argv[1], NULL, 0);
    CamOsMemset(pstPerfStatInfo, 0, sizeof(*pstPerfStatInfo));
    pstPerfStatInfo->u64StatDurationSec = u32StatDurationSec;
    return MI_SUCCESS;
}

MI_S32 MI_WBC_DEBUG_TraceOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    (*gp_stWbcModRefOpsParam)->pstModuleParam->au32WbcTraceLevel[u8DevId] = (u32)((*gp_stWbcModRefOpsParam)->pstModuleParam->au32WbcTraceLevel[u8DevId] == 0);
    return 0;
}

MI_S32 MI_WBC_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    DBG_INFO(194, "Dumpframe: echo dumpframe [path] > /proc/mi_modules/mi_disp/mi_wbc%d\n", (u32)u8DevId);
    DBG_INFO(195, "SetCompressMode: echo setcompress [mode] > /proc/mi_modules/mi_disp/mi_wbc%d\n", (u32)u8DevId);
    return 0;
}

static MI_S32 _MI_WBC_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    int s32Val;
    char *pcVal;
    mi_sys_ModuleDevProcDbgFsCmd_t *pstModuleDevProcDbgFsCmd;
    int s32Val2;
    MI_U8 *pu8Val;
    MI_S32 (*fpCb)(MI_SYS_DEBUG_HANDLE_t, MI_U8, MI_U8, MI_U8 **, void *);

    pstModuleDevProcDbgFsCmd = g_astWbcDbgFsCmds;
    s32Val2 = 0;
    do
    {
        fpCb = pstModuleDevProcDbgFsCmd->fpExecCmd;
        if (fpCb)
        {
            pcVal = pstModuleDevProcDbgFsCmd->pu8Cmd;
            pu8Val = *argv;
            s32Val = CamOsStrlen(pcVal);
            s32Val = CamOsStrncmp((char *)pu8Val, pcVal, s32Val + 1);
            if (s32Val == 0)
            {
                (*fpCb)(handle, u8DevId, argc, argv, pUsrData);
                return 0;
            }
        }
        s32Val2++;
        pstModuleDevProcDbgFsCmd++;
    } while (s32Val2 != 5);
    DBG_ERR(217, "no parsed cmd[%s]\n", (char *)*argv);
    MI_WBC_DEBUG_OnHelp(handle, u8DevId, pUsrData);
    return 0;
}

MI_S32 MI_WBC_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_DISP_IMPL_WbcRes_t *pstWbcRes             = pUsrData;
    MI_DISP_IMPL_PerfStatInfo_t *pstPerfStatInfo = &pstWbcRes->stPerfStatInfo;
    const char *szPixFmt;
    const char *szCompress;
    MI_U32 u32Fps;
    MI_U32 u32FpsFrac;

    handle.OnPrintOut(handle, "----------------------------------------wbc%d----------------------------------------\n", u8DevId);
    handle.OnPrintOut(handle, "%15s%15s%15s\n", "irqnum", "isrcnt", "irq enable");
    handle.OnPrintOut(handle, "%15d%15d%15d\n", pstWbcRes->stDmaIrqInfo.u32IrqNum, pstWbcRes->stDmaIrqInfo.u64IrqCnt, pstWbcRes->stDmaIrqInfo.bEnabled);
    handle.OnPrintOut(handle, "%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "src dev", "srcw", "srch", "src type", "targetW", "targetH", "PixFmt", "Compress",
                      "CrcType");
    switch (pstWbcRes->stWbcAttr.ePixFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            szPixFmt = "yuv422yuyv";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            szPixFmt = "yuv422yvyu";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            szPixFmt = "yuv422uyvy";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            szPixFmt = "yuv422vyuy";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            szPixFmt = "argb8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            szPixFmt = "abgr8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            szPixFmt = "bgra8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            szPixFmt = "rgb565";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            szPixFmt = "argb1555";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            szPixFmt = "yuv422sp";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            szPixFmt = "yuv420sp";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            szPixFmt = "yuv420nv21";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            szPixFmt = "yuv422p";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            szPixFmt = "yuv420p";
            break;
        default:
            szPixFmt = "UNKNOWN";
            break;
    }
    switch (pstWbcRes->stWbcAttr.eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            szCompress = "none";
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
            szCompress = "to6bit";
            break;
        default:
            szCompress = "UNKNOWN";
            break;
    }
    handle.OnPrintOut(handle, "%15d%15d%15d%15d%15d%15d%15s%15s%15d\n", pstWbcRes->stWbcSource.u32SourceId, pstWbcRes->u32InputWidth,
                      pstWbcRes->u32InputHeight, pstWbcRes->stWbcSource.eSourceType, pstWbcRes->stWbcAttr.stTargetSize.u32Width,
                      pstWbcRes->stWbcAttr.stTargetSize.u32Height, szPixFmt, szCompress, pstWbcRes->s32CrcType);
    handle.OnPrintOut(handle, "%20s%20s%17s%7s%15s\n", "OnScreenTask", "FiredTask", "FinishCnt/Ms", "fps", "MaxIv/MinIv");
    handle.OnPrintOut(handle, "%20px", pstWbcRes->pstOnScreenOutputTask);
    handle.OnPrintOut(handle, "%20px", pstWbcRes->pstFiredOutputTask);
    handle.OnPrintOut(handle, "%10d/%lld", pstPerfStatInfo->u64CntDiff, CamOsJiffiesToMs(pstPerfStatInfo->u64CntJiffiesDiff));
    u32Fps = pstPerfStatInfo->u64CntDiff * 1000 / WBC_AT_LEAST_ONE(CamOsJiffiesToMs(pstPerfStatInfo->u64CntJiffiesDiff));
    u32FpsFrac = (MI_U32)(pstPerfStatInfo->u64CntDiff * 100000 / WBC_AT_LEAST_ONE(CamOsJiffiesToMs(pstPerfStatInfo->u64CntJiffiesDiff))) % 100;
    handle.OnPrintOut(handle, "%8d.%02d", u32Fps, u32FpsFrac);
    handle.OnPrintOut(handle, "%7d/%7d", pstPerfStatInfo->au32MaxIntervalUs[0], pstPerfStatInfo->au32MinIntervalUs[0]);
    handle.OnPrintOut(handle, "\n");
    return MI_SUCCESS;
}

MI_S32 MI_WBC_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return 0;
}

MI_S32 MI_WBC_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_WBC_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

void MI_DEBUG_Wbc_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;

    pRegFunc = CamOsMemAlloc(sizeof(mi_sys_ModuleDevProcfsOps_t));
    if (!pRegFunc)
    {
        DBG_ERR(289, "fail to alloc mem\n");
        return;
    }
    CamOsMemset(pRegFunc, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pRegFunc->OnDumpDevAttr       = MI_WBC_DEBUG_OnDumpDevAttr;
    pRegFunc->OnDumpChannelAttr   = MI_WBC_DEBUG_OnDumpChannelAttr;
    pRegFunc->OnDumpInputPortAttr = MI_WBC_DEBUG_OnDumpInputPortAttr;
    pRegFunc->OnDumpOutPortAttr   = MI_WBC_DEBUG_OnDumpOutPortAttr;
    pRegFunc->OnExecCmd           = _MI_WBC_Debug_OnExecCmd;
    if (MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_WBC, pRegFunc, (void ***)&gp_stWbcModRefOpsParam) != MI_SUCCESS)
    {
        CamOsMemRelease(pRegFunc);
        DBG_ERR(313, "wbc debug ops register fail\n");
        return;
    }
    CamOsMemRelease(pRegFunc);
    CamOsPrintf("mi wbc debug init success\n");
}

void MI_DEBUG_Wbc_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_WBC);
    CamOsPrintf("mi wbc debug deinit success\n");
}
