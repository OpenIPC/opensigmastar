#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"
#include "internal/kernel/mi_common_internal.h"
#include "mi_disp_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "disp/mi_disp_impl_datatype.h"
#include "mi_disp_modparam.h"
#include "common/mi_common_modparam.h"




MI_DISP_MODPARAM_ModeInfo_t g_stModuleParam;

MI_S32 MI_DISP_MODPARAM_Init(void)
{
    int iVar1;
    MI_U32 u32ParamNum;
    char str[64];

    g_stModuleParam.s32ThreadPriority = 0x62;
    g_stModuleParam.u64CpuMaskAffinity = 0;
    u32ParamNum = 0;
    g_stModuleParam.s32InBufExtraSize = 0;
    CamOsMemset(str,0,0x40);
    CamOsMemset(g_stModuleParam.szDebugFilePath,0,0x80);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_DISP","threadPriority",6,&g_stModuleParam);
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_DISP","u64CpuMaskAffinity",0x40,str);
    iVar1 = CamOsStrlen(str);
    if (0 < iVar1)
        g_stModuleParam.u64CpuMaskAffinity = CamOsStrtoull(str,NULL,0);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_DISP","s32InBufExtraSize",6,&g_stModuleParam.s32InBufExtraSize);
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_DISP","debugFilePath",0x80,g_stModuleParam.szDebugFilePath);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_DISP","au32LayerTraceLevel",6,0x10,g_stModuleParam.au32LayerTraceLevel, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_DISP","au32WbcTraceLevel",6,1,g_stModuleParam.au32WbcTraceLevel, &u32ParamNum);
    return 0;
}

MI_S32 MI_DISP_MODPARAM_DeInit(void)
{
    return 0;
}
