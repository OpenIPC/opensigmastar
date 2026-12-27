#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_debug.h"
#include "mi_debug_sys_proc.h"
#include "mi_device.h"
#include "mi_module_define.h"

static CamOsRwsem_t mi_debugApiCallRwsem;

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {};

static void mi_debug_insmod(const char *name)
{
    MI_SYS_Proc_Debug_Init();
    MI_DEBUG_Sys_Init();
    MI_DEBUG_Vdf_Init();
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
    MI_DEBUG_Fb_Init();
    MI_DEBUG_VDISP_Init();
    MI_IPU_Debug_Init();
    CamOsPrintf("module [%s] init\n", name);
}

static void mi_debug_rmmod(const char *name)
{
    MI_SYS_Proc_Debug_Deinit();
    MI_DEBUG_Vdf_DeInit();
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
    MI_DEBUG_Fb_DeInit();
    MI_DEBUG_VDISP_DeInit();
    MI_DEBUG_Sys_DeInit();
    MI_IPU_Debug_DeInit();
    CamOsPrintf("module [%s] deinit\n", name);
}

MI_MODULE_IOCTL_DEFINE(debug, E_MI_MODULE_ID_DEBUG, mi_debugApiCallRwsem, g_ioctlTable, NULL, NULL, mi_debug_insmod, mi_debug_rmmod, NULL, NULL,
                       NULL, NULL)
