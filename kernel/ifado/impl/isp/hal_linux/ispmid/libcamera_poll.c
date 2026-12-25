#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "../../hal_common/libcamera_module.h"

static CamOsMutex_t g_stIspmidFsLock[2];

void _LIBCAMERA_POLL_IspmidFeLockInit(u32 nDev)
{
    CamOsMutexInit(&g_stIspmidFsLock[nDev]);
}

void _LIBCAMERA_POLL_IspmidFeLockRelease(u32 nDev)
{
    CamOsMutexDestroy(&g_stIspmidFsLock[nDev]);
}

void _LIBCAMERA_POLL_IspmidFeLock(u32 nDev)
{
    CamOsMutexLock(&g_stIspmidFsLock[nDev]);
}

void _LIBCAMERA_POLL_IspmidFeUnlock(u32 nDev)
{
    CamOsMutexUnlock(&g_stIspmidFsLock[nDev]);
}
