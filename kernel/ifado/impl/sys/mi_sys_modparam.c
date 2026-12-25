#include "mi_common_datatype.h"
#include "mi_sys_modparam.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/common/mi_common_modparam.h"

MI_SYS_ModParam_t gstMiSysModParam = {
    .config_ini_path       = "/misc/config.ini",
    .cmdQBufSize           = 1024,
    .bEnableCmdqReset      = TRUE,
    .default_config_path   = "ABABABABABABABABABAB",
    .g_bEnableMiuProtect   = TRUE,
    .g_bEnableRtpm         = FALSE,
    .g_PowerDomainJsonPath = "/config/PowerDomain.json",
    .g_memAllocAlignSize   = 64,
    .g_bEnableMiuPanic     = FALSE,
    .u32CmdqTimeout        = 1000000000,
};

void MI_SYS_ModParam_Init(void)
{
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_SYS", "config_ini_path", sizeof(gstMiSysModParam.config_ini_path), gstMiSysModParam.config_ini_path);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "cmdQBufSize", E_MI_MODPARAMTYPE_MI_S32, &gstMiSysModParam.cmdQBufSize);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "bEnableCmdqReset", E_MI_MODPARAMTYPE_MI_BOOL, &gstMiSysModParam.bEnableCmdqReset);
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_SYS", "default_config_path", sizeof(gstMiSysModParam.default_config_path), gstMiSysModParam.default_config_path);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "g_bEnableMiuProtect", E_MI_MODPARAMTYPE_MI_BOOL, &gstMiSysModParam.g_bEnableMiuProtect);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "g_bEnableRtpm", E_MI_MODPARAMTYPE_MI_BOOL, &gstMiSysModParam.g_bEnableRtpm);
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_SYS", "g_PowerDomainJsonPath", sizeof(gstMiSysModParam.g_PowerDomainJsonPath), gstMiSysModParam.g_PowerDomainJsonPath);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "memAllocAlignSize", E_MI_MODPARAMTYPE_MI_S32, &gstMiSysModParam.g_memAllocAlignSize);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "g_bEnableMiuPanic", E_MI_MODPARAMTYPE_MI_BOOL, &gstMiSysModParam.g_bEnableMiuPanic);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SYS", "u32CmdqTimeout", E_MI_MODPARAMTYPE_MI_U32, &gstMiSysModParam.u32CmdqTimeout);
}
