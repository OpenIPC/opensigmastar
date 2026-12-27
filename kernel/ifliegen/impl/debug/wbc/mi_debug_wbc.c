#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_disp.h"
#include "mi_debug_util.h"
#include "mi_debug_wbc.h"
#include "mi_disp_datatype.h"
#include "mi_disp_impl_datatype.h"
#include "mi_disp_modparam.h"
#include "mi_sys_internal.h"
#include "mi_wbc_impl.h"

#define WBC_FILE_NAME_LEN 256
#define WBC_CRC_TYPE_MAX  2

MI_WBC_IMPL_ModRefOpsParam_t **gp_stWbcModRefOpsParam;

static MI_S32 _MI_WBC_DEBUG_DumpFrame(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_WbcRes_t *pstWbcRes = pUsrData;
    const MI_SYS_FrameData_t *pstFrame;
    MI_SYS_BufInfo_t *pstBuf;
    MI_S32 s32Ret = MI_ERR_DISP_ILLEGAL_PARAM;
    char szFile[WBC_FILE_NAME_LEN];

    CamOsTsemDown(&pstWbcRes->stWbcResSem);
    if (!pstWbcRes->pstOnScreenOutputTask)
    {
        handle.OnPrintOut(handle, "wbc%u writes no frame\n", u8DevId);
        s32Ret = MI_SUCCESS;
        goto out;
    }
    pstBuf = pstWbcRes->pstOnScreenOutputTask->pastOutputPortBufInfo[0];
    if (!pstBuf || pstBuf->eBufType != E_MI_SYS_BUFDATA_FRAME
        || !MI_DEBUG_CopyPath((char *)pstWbcRes->pu8DumpFramePath, sizeof(pstWbcRes->pu8DumpFramePath), (char *)argv[1]))
    {
        goto out;
    }
    pstFrame = &pstBuf->stFrameData;
    CamOsSnprintf(szFile, sizeof(szFile), "%s/dump_disp_wbc%d_size%u_%hu_%s_frame%u.yuv", pstWbcRes->pu8DumpFramePath, pstWbcRes->u32WbcId,
                  pstFrame->u32Stride[0], pstFrame->u16Height, MI_DISP_DEBUG_PixelName(pstFrame->ePixelFormat), pstWbcRes->u32DumpFrameSeq++);
    (*gp_stWbcModRefOpsParam)->stWbcProcfsOps.DumpFrame(pstBuf, (MI_S8 *)szFile);
    s32Ret = MI_SUCCESS;

out:
    CamOsTsemUp(&pstWbcRes->stWbcResSem);
    return s32Ret;
}

static MI_S32 _MI_WBC_DEBUG_SetCompressMode(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_WbcRes_t *pstWbcRes      = pUsrData;
    MI_SYS_FrameBufExtraConfig_t stBufCfg = {0};
    MI_U32 u32Mode;
    MI_S32 s32Ret;

    if (!MI_DEBUG_ParseNum((char *)argv[1], E_MI_SYS_COMPRESS_MODE_BUTT - 1, &u32Mode))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    pstWbcRes->stWbcAttr.eCompressMode = u32Mode;
    (*gp_stWbcModRefOpsParam)->stWbcProcfsOps.GetOnputPortBufConfig(u8DevId, &stBufCfg);
    s32Ret = g_miSysInternalApis.mi_sys_SetOutputPortBufExtConf(pstWbcRes->hDevSysHandle, 0, 0, 0, &stBufCfg);
    pstWbcRes->bAttrChange = TRUE;
    return s32Ret;
}

static MI_S32 _MI_WBC_DEBUG_SetCrcType(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_WbcRes_t *pstWbcRes = pUsrData;
    MI_U32 u32Type;

    if (!MI_DEBUG_ParseNum((char *)argv[1], WBC_CRC_TYPE_MAX, &u32Type))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    pstWbcRes->s32CrcType = u32Type;
    return MI_SUCCESS;
}

static MI_S32 _MI_WBC_DEBUG_SetStatDuration(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_WbcRes_t *pstWbcRes = pUsrData;
    MI_U32 u32Sec;

    if (!MI_DEBUG_ParseNum((char *)argv[1], U32_MAX, &u32Sec))
    {
        return MI_ERR_DISP_ILLEGAL_PARAM;
    }
    CamOsMemset(&pstWbcRes->stPerfStatInfo, 0, sizeof(pstWbcRes->stPerfStatInfo));
    pstWbcRes->stPerfStatInfo.u64StatDurationSec = u32Sec;
    return MI_SUCCESS;
}

static MI_S32 _MI_WBC_DEBUG_TraceOnOff(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_MODPARAM_ModeInfo_t *pstParam = (*gp_stWbcModRefOpsParam)->pstModuleParam;

    if (u8DevId >= ARRAY_SIZE(pstParam->au32WbcTraceLevel))
    {
        return MI_ERR_DISP_INVALID_DEVID;
    }
    pstParam->au32WbcTraceLevel[u8DevId] = !pstParam->au32WbcTraceLevel[u8DevId];
    return MI_SUCCESS;
}

static MI_S32 _MI_WBC_DEBUG_OnExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_DEBUG_Cmd_t astCmd[] = {
        {"dumpframe", "[path]", 1, _MI_WBC_DEBUG_DumpFrame},
        {"setcompress", "[mode]", 1, _MI_WBC_DEBUG_SetCompressMode},
        {"setcrctype", "[0/1/2]", 1, _MI_WBC_DEBUG_SetCrcType},
        {"setstatdut", "[seconds]", 1, _MI_WBC_DEBUG_SetStatDuration},
        {"trace", "", 0, _MI_WBC_DEBUG_TraceOnOff},
    };

    return MI_DEBUG_RunCmd(astCmd, ARRAY_SIZE(astCmd), handle, u8DevId, argc, argv, pUsrData);
}

static MI_S32 _MI_WBC_DEBUG_OnDumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    const MI_DISP_IMPL_WbcRes_t *pstWbcRes = pUsrData;
    const MI_DISP_WBC_Attr_t *pstAttr      = &pstWbcRes->stWbcAttr;

    handle.OnPrintOut(handle, "----------------------------------------wbc%d----------------------------------------\n", u8DevId);
    handle.OnPrintOut(handle, "%15s%15s%15s\n", "irqnum", "isrcnt", "irq enable");
    handle.OnPrintOut(handle, "%15d%15lld%15d\n", pstWbcRes->stDmaIrqInfo.u32IrqNum, pstWbcRes->stDmaIrqInfo.u64IrqCnt,
                      pstWbcRes->stDmaIrqInfo.bEnabled);
    handle.OnPrintOut(handle, "%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "src dev", "srcw", "srch", "src type", "targetW", "targetH", "PixFmt",
                      "Compress", "CrcType");
    handle.OnPrintOut(handle, "%15d%15d%15d%15d%15d%15d%15s%15s%15d\n", pstWbcRes->stWbcSource.u32SourceId, pstWbcRes->u32InputWidth,
                      pstWbcRes->u32InputHeight, pstWbcRes->stWbcSource.eSourceType, pstAttr->stTargetSize.u32Width,
                      pstAttr->stTargetSize.u32Height, MI_DISP_DEBUG_PixelName(pstAttr->ePixFormat),
                      MI_DISP_DEBUG_CompressName(pstAttr->eCompressMode), pstWbcRes->s32CrcType);
    handle.OnPrintOut(handle, "%20s%20s%17s%7s%15s\n", "OnScreenTask", "FiredTask", "FinishCnt/Ms", "fps", "MaxIv/MinIv");
    handle.OnPrintOut(handle, "%20s%20s", pstWbcRes->pstOnScreenOutputTask ? "yes" : "no", pstWbcRes->pstFiredOutputTask ? "yes" : "no");
    MI_DISP_DEBUG_PrintPerf(handle, &pstWbcRes->stPerfStatInfo);
    handle.OnPrintOut(handle, "\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_WBC_DEBUG_OnDumpNothing(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static const mi_sys_ModuleDevProcfsOps_t g_stWbcOps = {
    .OnDumpDevAttr       = _MI_WBC_DEBUG_OnDumpDevAttr,
    .OnDumpChannelAttr   = _MI_WBC_DEBUG_OnDumpNothing,
    .OnDumpInputPortAttr = _MI_WBC_DEBUG_OnDumpNothing,
    .OnDumpOutPortAttr   = _MI_WBC_DEBUG_OnDumpNothing,
    .OnExecCmd           = _MI_WBC_DEBUG_OnExecCmd,
};

void MI_DEBUG_Wbc_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_WBC, "wbc", &g_stWbcOps, (void ***)&gp_stWbcModRefOpsParam);
}

void MI_DEBUG_Wbc_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_WBC);
    CamOsPrintf("mi wbc debug deinit success\n");
}
