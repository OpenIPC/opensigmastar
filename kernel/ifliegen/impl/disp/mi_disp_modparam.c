#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_modparam.h"
#include "mi_disp_modparam.h"

MI_DISP_MODPARAM_ModeInfo_t g_stModuleParam;

MI_S32 MI_DISP_MODPARAM_Init(void)
{
    MI_U32 u32ParamNum = 0;

    g_stModuleParam.s32ThreadPriority = 98;
    g_stModuleParam.s32WbcThreadPriority = 98;
    g_stModuleParam.u64CpuMaskAffinity = 0;
    g_stModuleParam.s32InBufExtraSize = 0;
    CamOsMemset(g_stModuleParam.szDebugFilePath, 0, sizeof(g_stModuleParam.szDebugFilePath));
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_DISP", "threadPriority", E_MI_MODPARAMTYPE_MI_S32, &g_stModuleParam.s32ThreadPriority);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_DISP", "u64CpuMaskAffinity", E_MI_MODPARAMTYPE_MI_U64, &g_stModuleParam.u64CpuMaskAffinity);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_DISP", "s32InBufExtraSize", E_MI_MODPARAMTYPE_MI_S32, &g_stModuleParam.s32InBufExtraSize);
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_DISP", "debugFilePath", sizeof(g_stModuleParam.szDebugFilePath),
                                 g_stModuleParam.szDebugFilePath);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_DISP", "au32LayerTraceLevel", E_MI_MODPARAMTYPE_MI_U32, 16,
                                g_stModuleParam.au32LayerTraceLevel, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_DISP", "au32WbcTraceLevel", E_MI_MODPARAMTYPE_MI_U32, 1,
                                g_stModuleParam.au32WbcTraceLevel, &u32ParamNum);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_WBC", "threadPriority", E_MI_MODPARAMTYPE_MI_S32, &g_stModuleParam.s32WbcThreadPriority);
    return MI_SUCCESS;
}

MI_S32 MI_DISP_MODPARAM_DeInit(void)
{
    return MI_SUCCESS;
}
