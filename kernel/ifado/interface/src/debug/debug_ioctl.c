#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../include/internal/kernel/mi_common_internal.h"
#include "../../include/internal/kernel/mi_device.h"
#include "../../include/internal/kernel/mi_module_ioctl.h"
#include "../../../impl/debug/mi_debug.h"

static CamOsRwsem_t mi_debugApiCallRwsem;

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[0];

static void mi_debug_insmod(const char *name)
{
    mi_debug_init();
    CamOsPrintf("module [%s] init\n", name);
}

static void mi_debug_rmmod(const char *name)
{
    mi_debug_exit();
    CamOsPrintf("module [%s] deinit\n", name);
}

MI_MODULE_IOCTL_DEFINE(debug, E_MI_MODULE_ID_DEBUG, mi_debugApiCallRwsem, g_ioctlTable, NULL, NULL, mi_debug_insmod,
                       mi_debug_rmmod, NULL, NULL, NULL, NULL);
