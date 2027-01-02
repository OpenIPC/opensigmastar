#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "cam_os_condition.h"
#include "cam_os_wrapper.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "cam_proc_wrapper.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "cam_device_wrapper.h"
#include "mi_shadow_datatype.h"
#include "../shadow/mi_shadow_impl.h"
#include "mi_debug.h"

static MI_S32 _MI_SHADOW_Debug_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 MI_SHADOW_IMPL_CmdDumpImage(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 MI_SHADOW_IMPL_CmdDumpAllEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 MI_SHADOW_IMPL_CmdChnEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 MI_SHADOW_IMPL_CmdWorkModeEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 MI_SHADOW_IMPL_CmdSelfChecking(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 MI_SHADOW_IMPL_CmdCheckPoint(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 MI_SHADOW_IMPL_CmdDebugLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 MI_SHADOW_IMPL_SetTraceLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_SHADOW_ModRefOpsParam_t **g_pstShadowModRefDbgParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astShadowDbgFsCmds[9] = {
    {.pu8Cmd = "trace", .fpExecCmd = MI_SHADOW_IMPL_SetTraceLevel},
    {.pu8Cmd = "log_level", .fpExecCmd = MI_SHADOW_IMPL_CmdDebugLevel},
    {.pu8Cmd = "sem_check", .fpExecCmd = MI_SHADOW_IMPL_CmdCheckPoint},
    {.pu8Cmd = "auto_check", .fpExecCmd = MI_SHADOW_IMPL_CmdSelfChecking},
    {.pu8Cmd = "en_workmode", .fpExecCmd = MI_SHADOW_IMPL_CmdWorkModeEnable},
    {.pu8Cmd = "en_chn", .fpExecCmd = MI_SHADOW_IMPL_CmdChnEnable},
    {.pu8Cmd = "dump_all", .fpExecCmd = MI_SHADOW_IMPL_CmdDumpAllEnable},
    {.pu8Cmd = "dump_image", .fpExecCmd = MI_SHADOW_IMPL_CmdDumpImage},
    {.pu8Cmd = "help", .fpExecCmd = _MI_SHADOW_Debug_OnHelp},
};

static __always_inline void _MI_SHADOW_IMPL_ShowQueue(MI_SHADOW_IMPL_PortBufResQueue_t *q, const char *szName, MI_U32 u32ChnId)
{
    MI_U32 j;

    for (j = 0; j < q->total_buf_cout; j++)
    {
        CamOsPrintf(" %6s %5d %5d %8s %8p %6s\n", szName, u32ChnId, j, (*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_ParaseShadowBufStatus(q->stl_list[j].status),
                    q->stl_list[j].pCurrBufInfo, CAM_OS_LIST_EMPTY(&q->stl_list[j].list) ? "no" : "yes");
    }
}

static MI_S32 _MI_SHADOW_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = pUsrData;

    DBG_INFO(29, "pstDevInfo:%px\n", pstDevInfo);
    (*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ON_DUMP_DEVATTR, NULL, NULL, 0, NULL);
    MI_BUG_ON(34, !pstDevInfo->pDumpBuf);
    handle.OnPrintOut(handle, (char *)pstDevInfo->pDumpBuf);
    return MI_SUCCESS;
}

static MI_S32 _MI_SHADOW_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo_0 = pUsrData;

    DBG_INFO(42, "pstDevInfo:%px\n", pstDevInfo_0);
    (*(*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback) (pstDevInfo_0,E_MI_SHADOW_CALLBACK_EVENT_ON_DUMP_CHANNELATTR,NULL, NULL,0,NULL);
    return 0;
}

static MI_S32 _MI_SHADOW_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo_0 = pUsrData;

    DBG_INFO(55, "pstDevInfo:%px\n", pstDevInfo_0);
    (*(*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback) (pstDevInfo_0,E_MI_SHADOW_CALLBACK_EVENT_ON_DUMP_INPUTPORTATTR,NULL, NULL,0,NULL);
    return 0;
}

static MI_S32 _MI_SHADOW_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo_0 = pUsrData;

    DBG_INFO(68, "pstDevInfo:%px\n", pstDevInfo_0);
    (*(*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback) (pstDevInfo_0,E_MI_SHADOW_CALLBACK_EVENT_ON_DUMP_OUTPUTPORTATTR,NULL, NULL,0,NULL);
    return 0;
}

static int _MI_SHADOW_IMPL_ShowBufStl(MI_SHADOW_IMPL_DevInfo_t *pstDevInfo)
{
    MI_SHADOW_IMPL_PortBufResQueue_t *q;
    MI_SHADOW_IMPL_ChnRes_t *pstChnRes;
    MI_U32 u32DevChnNum;
    MI_U32 i;

    MI_BUG_ON(87, !pstDevInfo);
    u32DevChnNum = pstDevInfo->u16DevChnNum;
    CamOsPrintf("--------------------- %s %d dump stl -----------------------\n", __func__, 90);
    for (i = 0; i < u32DevChnNum; i++)
    {
        pstChnRes = &pstDevInfo->pstChnRes[i];
        if (!pstChnRes->bChnEnable)
        {
            continue;
        }
        CamOsPrintf("\nChannel[%d] Queue List >>>>\n", i);
        q = &pstChnRes->InputBufQ;
        MI_BUG_ON(98, !q);
        CamOsTsemDown(&q->semLock);
        CamOsPrintf(" %6s %5s %5s %8s %8s %6s\n", "Queue", "ChnId", "index", "status", "bufinfo", "inlist");
        _MI_SHADOW_IMPL_ShowQueue(q, "Input", i);
        MI_BUG_ON(106, !q);
        CamOsTsemUp(&q->semLock);
        q = &pstChnRes->OutputBufQ;
        MI_BUG_ON(109, !q);
        CamOsTsemDown(&q->semLock);
        _MI_SHADOW_IMPL_ShowQueue(q, "Output", i);
        MI_BUG_ON(116, !q);
        CamOsTsemUp(&q->semLock);
    }
    CamOsPrintf("--------------------- %s %d dump end -----------------------\n", __func__, 119);
    return 0;
}

static MI_S32 MI_SHADOW_IMPL_SetTraceLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    MI_S32 trace, mode;

    CamOsPrintf(" MI_SHADOW_IMPL_SetTraceLevel pstDevInfo:[0x%px]\n", pstDevInfo);
    if (argc >= 2)
    {
        trace = CamOsStrtol((char *)argv[1], NULL, 10);
        if (trace >= 0 && trace <= 7)
        {
            pstDevInfo->trace_level = trace;
        }
        if (argc != 2)
        {
            mode = CamOsStrtol((char *)argv[2], NULL, 10);
            if (mode >= 0 && mode <= 1)
            {
                pstDevInfo->trace_mode = mode;
            }
        }
    }
    if (pstDevInfo->trace_level == 7)
    {
        _MI_SHADOW_IMPL_ShowBufStl(pstDevInfo);
    }
    CamOsPrintf("MI_SHADOW_IMPL_SetTraceLevel Dev[%d] level[%d] mode[%d]\n", pstDevInfo->u8DevId, pstDevInfo->trace_level, pstDevInfo->trace_mode);
    return 0;
}

static MI_S32 MI_SHADOW_IMPL_CmdDebugLevel(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Val;

    DBG_INFO(168, "pstDevInfo:%px\n", pUsrData);
    s32Val = (*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback(pUsrData, E_MI_SHADOW_CALLBACK_EVENT_CMDDEBUGLEVEL, NULL, NULL, argc, argv);
    return s32Val;
}

static MI_S32 MI_SHADOW_IMPL_CmdCheckPoint(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Val;

    DBG_INFO(181, "pstDevInfo:%px\n", pUsrData);
    s32Val = (*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback(pUsrData, E_MI_SHADOW_CALLBACK_EVENT_CMDCHECKPOINT, NULL, NULL, argc, argv);
    return s32Val;
}

static MI_S32 MI_SHADOW_IMPL_CmdSelfChecking(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Val;

    DBG_INFO(194, "pstDevInfo:%px\n", pUsrData);
    s32Val = (*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback(pUsrData, E_MI_SHADOW_CALLBACK_EVENT_CMDSELFCHECKING, NULL, NULL, argc, argv);
    return s32Val;
}

static MI_S32 MI_SHADOW_IMPL_CmdWorkModeEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Val;

    DBG_INFO(207, "pstDevInfo:%px\n", pUsrData);
    s32Val = (*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback(pUsrData, E_MI_SHADOW_CALLBACK_EVENT_CMDWORKMODEENABLE, NULL, NULL, argc, argv);
    return s32Val;
}

static MI_S32 MI_SHADOW_IMPL_CmdChnEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Val;

    DBG_INFO(220, "pstDevInfo:%px\n", pUsrData);
    s32Val = (*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback(pUsrData, E_MI_SHADOW_CALLBACK_EVENT_CMDCHNENABLE, NULL, NULL, argc, argv);
    return s32Val;
}

static MI_S32 MI_SHADOW_IMPL_CmdDumpAllEnable(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Val;

    DBG_INFO(233, "pstDevInfo:%px\n", pUsrData);
    s32Val = (*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback(pUsrData, E_MI_SHADOW_CALLBACK_EVENT_CMDDUMPALLENABLE, NULL, NULL, argc, argv);
    return s32Val;
}

static MI_S32 MI_SHADOW_IMPL_CmdDumpImage(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Val;

    DBG_INFO(246, "pstDevInfo:%px\n", pUsrData);
    s32Val = (*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback(pUsrData, E_MI_SHADOW_CALLBACK_EVENT_CMDDUMPIMAGE, NULL, NULL, argc, argv);
    return s32Val;
}

static MI_S32 MI_SHADOW_IMPL_StrReadLine(MI_U8 *str, MI_U8 *subStr)
{
    MI_BOOL bVal;
    int s32Val;
    u32 u32Val;
    u32 u32Val2;

    MI_BUG_ON(260, !str);
    s32Val = CamOsStrlen((char *)str);
    u32Val2 = 0;
    if (s32Val != 0)
    {
        u32Val = 0;
        do
        {
            u32Val2 = u32Val + 1;
            if ((str[u32Val] == 0xff) || (str[u32Val] == '\n'))
            {
                break;
            }
            bVal = (int)u32Val < s32Val;
            u32Val = u32Val2;
        } while (bVal);
        if (0xfe < (int)u32Val2)
        {
            u32Val2 = 0xff;
        }
        CamOsMemcpy(subStr, str, u32Val2);
        subStr[u32Val2] = 0;
    }
    return u32Val2;
}

static MI_S32 _MI_SHADOW_Debug_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SHADOW_IMPL_DevInfo_t *pstDevInfo = pUsrData;
    MI_U8 subStr[256];
    MI_U8 *str;
    MI_U32 rLen;

    CamOsMemset(subStr, 0, sizeof(subStr));
    DBG_INFO(292, "pstDevInfo:%px\n", pstDevInfo);
    (*g_pstShadowModRefDbgParam)->pstShadowProcfsOps->MI_SHADOW_SetWakeUpDevCallback(pstDevInfo, E_MI_SHADOW_CALLBACK_EVENT_ONHELP, NULL, NULL, 0, NULL);
    MI_BUG_ON(295, !pstDevInfo->pDumpBuf);
    str = pstDevInfo->pDumpBuf;
    while ((rLen = MI_SHADOW_IMPL_StrReadLine(str, subStr)))
    {
        str += rLen;
        CamOsPrintString((char *)subStr);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_SHADOW_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    int s32Val;
    char *pcVal;
    mi_sys_ModuleDevProcDbgFsCmd_t *pstModuleDevProcDbgFsCmd;
    int s32Val2;
    MI_U8 *pu8Val;
    MI_S32 (*fpCb)(MI_SYS_DEBUG_HANDLE_t, MI_U8, MI_U8, MI_U8 **, void *);

    pstModuleDevProcDbgFsCmd = g_astShadowDbgFsCmds;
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
    } while (s32Val2 != 9);
    DBG_ERR(334, "no parsed cmd\n");
    _MI_SHADOW_Debug_OnHelp(handle, u8DevId, argc, argv, pUsrData);
    return 0;
}

void MI_DEBUG_Shadow_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;

    pRegFunc = CamOsMemAlloc(sizeof(mi_sys_ModuleDevProcfsOps_t));
    if (!pRegFunc)
    {
        DBG_ERR(348, "fail to alloc mem\n");
        return;
    }
    CamOsMemset(pRegFunc, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pRegFunc->OnDumpDevAttr       = _MI_SHADOW_DEBUG_OnDumpDevAttr;
    pRegFunc->OnDumpChannelAttr   = _MI_SHADOW_DEBUG_OnDumpChannelAttr;
    pRegFunc->OnDumpInputPortAttr = _MI_SHADOW_DEBUG_OnDumpInputPortAttr;
    pRegFunc->OnDumpOutPortAttr   = _MI_SHADOW_DEBUG_OnDumpOutPortAttr;
    pRegFunc->OnExecCmd           = _MI_SHADOW_Debug_OnExecCmd;
    if (MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_VDF, pRegFunc, (void ***)&g_pstShadowModRefDbgParam) != MI_SUCCESS)
    {
        CamOsMemRelease(pRegFunc);
        DBG_ERR(373, "shadow debug ops register fail\n");
        return;
    }
    CamOsMemRelease(pRegFunc);
    CamOsPrintf("mi shadow debug init success\n");
}

void MI_DEBUG_Shadow_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VDF);
    CamOsPrintf("mi shadow debug deinit success\n");
}
