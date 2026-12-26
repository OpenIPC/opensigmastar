#include "cam_os_wrapper.h"
#include "mi_debug.h"

int mi_debug_init(void)
{
    MI_SYS_Proc_Debug_Init();
    MI_DEBUG_Sys_Init();
    MI_DEBUG_Sensor_Init();
    MI_DEBUG_VIF_Init();
    MI_DEBUG_Rgn_Init();
    MI_DEBUG_Venc_Init();
    MI_DEBUG_Ive_Init();
    MI_DEBUG_Ai_Init();
    MI_DEBUG_Ao_Init();
    MI_DEBUG_Scl_Init();
    MI_DEBUG_Isp_Init();
    MI_IPU_Debug_Init();
    return 0;
}

void mi_debug_exit(void)
{
    MI_SYS_Proc_Debug_Deinit();
    MI_DEBUG_Sensor_DeInit();
    MI_DEBUG_VIF_DeInit();
    MI_DEBUG_Rgn_DeInit();
    MI_DEBUG_Venc_DeInit();
    MI_DEBUG_Ive_DeInit();
    MI_DEBUG_Ai_DeInit();
    MI_DEBUG_Ao_DeInit();
    MI_DEBUG_Scl_DeInit();
    MI_DEBUG_Isp_DeInit();
    MI_DEBUG_Sys_DeInit();
    MI_IPU_Debug_DeInit();
}
