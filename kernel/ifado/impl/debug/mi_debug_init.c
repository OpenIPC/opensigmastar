#include <linux/module.h>

#include "mi_debug.h"
#include "mi_debug_sys_proc.h"

static mi_sys_ModuleDevProcfsOps_t g_stSysDbgOps = {
    .OnDumpDevAttr = MI_SYS_Cmd_DumpAllModuleInfo,
};

int mi_debug_init(void)
{
    MI_SYS_Proc_Debug_Init();
    MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_SYS, &g_stSysDbgOps, NULL);
    MI_DEBUG_Sensor_Init();
    MI_DEBUG_VIF_Init();
    MI_DEBUG_Isp_Init();
    MI_DEBUG_Scl_Init();
    MI_DEBUG_Rgn_Init();
    MI_DEBUG_Venc_Init();
    return 0;
}

void mi_debug_exit(void)
{
    MI_SYS_Proc_Debug_Deinit();
    MI_DEBUG_Venc_DeInit();
    MI_DEBUG_Rgn_DeInit();
    MI_DEBUG_Scl_DeInit();
    MI_DEBUG_Isp_DeInit();
    MI_DEBUG_VIF_DeInit();
    MI_DEBUG_Sensor_DeInit();
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SYS);
}

module_init(mi_debug_init);
module_exit(mi_debug_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Status files of the Ifado media driver");
