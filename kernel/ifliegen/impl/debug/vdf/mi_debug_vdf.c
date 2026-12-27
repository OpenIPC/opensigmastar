#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "mi_debug_vdf.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_vdf_impl.h"
#include "mi_vdf_share_datatype.h"

#define VDF_PRINT_LEN 512

MI_VDF_IMPL_ModRefOpsParam_t **g_pstVdfModRefDbgParam;

static MI_S32 _MI_VDF_DEBUG_CallUser(MI_VDF_IMPL_DevInfo_t *pstDevInfo, MI_VDF_CALLBACK_EVENT_e eEvent, MI_U8 argc, MI_U8 **argv)
{
    MI_U32 i;

    if (argc > ARRAY_SIZE(((MI_VDF_DebugShareInfo_t *)0)->as8Cmd))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    for (i = 0; i < argc; i++)
    {
        if (strlen((char *)argv[i]) >= sizeof(((MI_VDF_DebugShareInfo_t *)0)->as8Cmd[0]))
        {
            CamOsPrintf("argument %u is longer than %zu characters\n", i, sizeof(((MI_VDF_DebugShareInfo_t *)0)->as8Cmd[0]) - 1);
            return MI_ERR_SYS_ILLEGAL_PARAM;
        }
    }
    return (*g_pstVdfModRefDbgParam)->pstVdfProcfsOps->MI_VDF_WaitDebugCallback(pstDevInfo, eEvent, argc, argv);
}

static void _MI_VDF_DEBUG_PrintUserText(mi_sys_DebugHandle_t handle, MI_VDF_IMPL_DevInfo_t *pstDevInfo)
{
    const char *szText = pstDevInfo->stDumpMma.pVirAddr;
    MI_U32      u32Len;
    MI_U32      i;

    if (szText == NULL)
    {
        return;
    }
    u32Len = strnlen(szText, pstDevInfo->stDumpMma.u32BufSize);
    for (i = 0; i < u32Len; i += VDF_PRINT_LEN)
    {
        handle.OnPrintOut(handle, "%.*s", min_t(MI_U32, u32Len - i, VDF_PRINT_LEN), &szText[i]);
    }
}

static MI_S32 _MI_VDF_DEBUG_CmdWorkModeEnable(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return _MI_VDF_DEBUG_CallUser(pUsrData, E_MI_VDF_CALLBACK_EVENT_CMDWORKMODEENABLE, argc, argv);
}

static MI_S32 _MI_VDF_DEBUG_CmdChnEnable(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return _MI_VDF_DEBUG_CallUser(pUsrData, E_MI_VDF_CALLBACK_EVENT_CMDCHNENABLE, argc, argv);
}

static MI_S32 _MI_VDF_DEBUG_CmdDumpImage(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return _MI_VDF_DEBUG_CallUser(pUsrData, E_MI_VDF_CALLBACK_EVENT_CMDDUMPIMAGE, argc, argv);
}

static MI_S32 _MI_VDF_DEBUG_OnHelp(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    MI_S32                 s32Ret     = _MI_VDF_DEBUG_CallUser(pstDevInfo, E_MI_VDF_CALLBACK_EVENT_ONHELP, 0, NULL);

    if (s32Ret == MI_SUCCESS)
    {
        _MI_VDF_DEBUG_PrintUserText(handle, pstDevInfo);
        (*g_pstVdfModRefDbgParam)->pstVdfProcfsOps->MI_VDF_ReleaseDebug(pstDevInfo);
    }
    return s32Ret;
}

static const MI_DEBUG_Cmd_t g_astVdfCmd[] = {
    {"en_workmode", "[md/od/vg] [0/1]", 1, _MI_VDF_DEBUG_CmdWorkModeEnable},
    {"en_chn", "[chn] [0/1]", 1, _MI_VDF_DEBUG_CmdChnEnable},
    {"dump_image", "[chn] [frame_num] [path]", 1, _MI_VDF_DEBUG_CmdDumpImage},
    {"help", "", 0, _MI_VDF_DEBUG_OnHelp},
};

static MI_S32 _MI_VDF_DEBUG_OnExecCmd(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astVdfCmd, ARRAY_SIZE(g_astVdfCmd), handle, u8DevId, argc, argv, pUsrData);
}

static void _MI_VDF_DEBUG_DumpBuf(mi_sys_DebugHandle_t handle, const char *szPort, MI_U32 u32SeqNum, const MI_VDF_BufInfo_t *pstBuf,
                                  MI_VDF_TimeTrace_t *pstGetTime, MI_VDF_TimeTrace_t *pstProcessTime)
{
    handle.OnPrintOut(handle, "%6s %7d %11s %12s %8lld %8lld\n", szPort, u32SeqNum,
                      (*g_pstVdfModRefDbgParam)->pstVdfProcfsOps->MI_VDF_ParamVdfBufStatus(pstBuf->eBufStatus),
                      pstBuf->pstSysBufInfo ? "yes" : "no",
                      CamOsTimeDiff(&pstGetTime->stTraceStart, &pstGetTime->stTraceEnd, CAM_OS_TIME_DIFF_US),
                      CamOsTimeDiff(&pstProcessTime->stTraceStart, &pstProcessTime->stTraceEnd, CAM_OS_TIME_DIFF_US));
}

static void _MI_VDF_DEBUG_DumpChnBuf(mi_sys_DebugHandle_t handle, MI_VDF_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_VDF_PortBufRes_t *pstRes;
    MI_VDF_PortBufRes_t *pstNext;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRes, pstNext, &pstChnInfo->stBufList, nod)
    {
        _MI_VDF_DEBUG_DumpBuf(handle, "Input", pstRes->u32SequenceNumber, &pstRes->stInBufInfo, &pstRes->stDebugTraceTime.stGetBufDoneTime,
                              &pstRes->stDebugTraceTime.stProcessInTime);
        _MI_VDF_DEBUG_DumpBuf(handle, "Output", pstRes->u32SequenceNumber, &pstRes->stOutBufInfo, &pstRes->stDebugTraceTime.stGetBufDoneTime,
                              &pstRes->stDebugTraceTime.stProcessOutTime);
    }
}

static MI_S32 _MI_VDF_DEBUG_OnDumpDevAttr(mi_sys_DebugHandle_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VDF_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    MI_U32                 i;

    if (_MI_VDF_DEBUG_CallUser(pstDevInfo, E_MI_VDF_CALLBACK_EVENT_ON_DUMP_DEVATTR, 0, NULL) == MI_SUCCESS)
    {
        _MI_VDF_DEBUG_PrintUserText(handle, pstDevInfo);
        (*g_pstVdfModRefDbgParam)->pstVdfProcfsOps->MI_VDF_ReleaseDebug(pstDevInfo);
    }

    handle.OnPrintOut(handle, "--------------------------------- dump buf status ---------------------------\n");
    for (i = 0; i < pstDevInfo->u32DevChnNum; i++)
    {
        CamOsRwsemDownRead(&pstDevInfo->astChnLock[i]);
        if (pstDevInfo->pstChnInfo[i].bChnEnable)
        {
            handle.OnPrintOut(handle, "\nChannel[%d] bufferinfo status >>>>\n", i);
            handle.OnPrintOut(handle, "%20s %8s %8s %12s %8s\n", "sequenceNum", "status", "bufinfo", "getTime", "processTime");
            _MI_VDF_DEBUG_DumpChnBuf(handle, &pstDevInfo->pstChnInfo[i]);
        }
        CamOsRwsemUpRead(&pstDevInfo->astChnLock[i]);
    }
    handle.OnPrintOut(handle, "------------------------------------- dump buf status --------------------------------\n");
    return MI_SUCCESS;
}

static const mi_sys_ModuleDevProcfsOps_t g_stVdfOps = {
    .OnDumpDevAttr = _MI_VDF_DEBUG_OnDumpDevAttr,
    .OnExecCmd     = _MI_VDF_DEBUG_OnExecCmd,
};

void MI_DEBUG_Vdf_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_VDF, "vdf", &g_stVdfOps, (void ***)&g_pstVdfModRefDbgParam);
}

void MI_DEBUG_Vdf_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VDF);
    CamOsPrintf("mi vdf debug deinit success\n");
}
