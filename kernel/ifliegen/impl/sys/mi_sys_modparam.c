#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_modparam.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mi_common_modparam.h"
#include "sys_macros.h"

MI_SYS_MODPARAM_Attr_t g_stMiSysModParam = {
    .s32CmdQBufSize         = 1024,
    .au8DefaultConfigPath   = "ABABABABABABABABABAB",
    .bEnableMiuProtect      = TRUE,
    .bEnableRtpm            = FALSE,
    .au8PowerDomainJsonPath = "/config/PowerDomain.json",
    .u32MemAllocAlignSize   = 64,
    .u32CmdqTimeout         = 1000000000,
};
void MI_SYS_MODPARAM_Init(void)
{
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "cmdQBufSize", E_MI_MODPARAMTYPE_MI_S32, &g_stMiSysModParam.s32CmdQBufSize);
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_SYS", "default_config_path", sizeof(g_stMiSysModParam.au8DefaultConfigPath), g_stMiSysModParam.au8DefaultConfigPath);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "g_bEnableMiuProtect", E_MI_MODPARAMTYPE_MI_BOOL, &g_stMiSysModParam.bEnableMiuProtect);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "g_bEnableRtpm", E_MI_MODPARAMTYPE_MI_BOOL, &g_stMiSysModParam.bEnableRtpm);
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_SYS", "g_PowerDomainJsonPath", sizeof(g_stMiSysModParam.au8PowerDomainJsonPath), g_stMiSysModParam.au8PowerDomainJsonPath);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "memAllocAlignSize", E_MI_MODPARAMTYPE_MI_U32, &g_stMiSysModParam.u32MemAllocAlignSize);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "u32CmdqTimeout", E_MI_MODPARAMTYPE_MI_U32, &g_stMiSysModParam.u32CmdqTimeout);
}
