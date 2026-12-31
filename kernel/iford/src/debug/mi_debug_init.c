#include "cam_os_wrapper.h"
#include "mi_debug.h"

int mi_debug_init(void)
{
    MI_SYS_Proc_Debug_Init();
    MI_DEBUG_Sys_Init();
    MI_SYS_Dump_Common_Info_Init();
    MI_DEBUG_Shadow_Init();
    MI_DEBUG_Sensor_Init();
    MI_DEBUG_VIF_Init();
    MI_DEBUG_Rgn_Init();
    MI_DEBUG_Disp_Init();
    MI_DEBUG_Wbc_Init();
    MI_DEBUG_Venc_Init();
    MI_DEBUG_Ive_Init();
    MI_DEBUG_Ai_Init();
    MI_DEBUG_Ao_Init();
    MI_DEBUG_Scl_Init();
    MI_DEBUG_Isp_Init();
    MI_DEBUG_Ldc_Init();
    MI_DEBUG_Fb_Init();
    MI_DEBUG_VDISP_Init();
    MI_IPU_Debug_Init();
    return 0;
}

void mi_debug_exit(void)
{
    MI_SYS_Proc_Debug_Deinit();
    MI_SYS_Dump_Common_Info_DeInit();
    MI_DEBUG_Shadow_DeInit();
    MI_DEBUG_Sensor_DeInit();
    MI_DEBUG_VIF_DeInit();
    MI_DEBUG_Rgn_DeInit();
    MI_DEBUG_Disp_DeInit();
    MI_DEBUG_Wbc_DeInit();
    MI_DEBUG_Venc_DeInit();
    MI_DEBUG_Ive_DeInit();
    MI_DEBUG_Ai_DeInit();
    MI_DEBUG_Ao_DeInit();
    MI_DEBUG_Scl_DeInit();
    MI_DEBUG_Isp_DeInit();
    MI_DEBUG_Ldc_DeInit();
    MI_DEBUG_Fb_DeInit();
    MI_DEBUG_VDISP_DeInit();
    MI_DEBUG_Sys_DeInit();
    MI_IPU_Debug_DeInit();
}
