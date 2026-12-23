#include <linux/kernel.h>
#include <linux/string.h>
#include "mi_common_datatype.h"
#include "../pub/mhal_vpe.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_scl_debug.h"

void HAL_SCL_DEBUG_Print(MI_BOOL bEn, const char *fmt, ...);
MI_U64 HAL_SCL_DEBUG_GetSystemTimeStamp(void);

MI_U32 g_u32DbgMsgLv = 0;

void HAL_SCL_DEBUG_Print(MI_BOOL bEn, const char *fmt, ...)
{
    va_list args;
    MI_U8 u8LogStr[256];

    if (bEn == true)
    {
        memset(u8LogStr, 0, sizeof(u8LogStr));
        va_start(args, fmt);
        vsnprintf((char *)u8LogStr, sizeof(u8LogStr), fmt, args);
        CamOsPrintf((char *)u8LogStr, args);
        va_end(args);
    }
}

MI_U64 HAL_SCL_DEBUG_GetSystemTimeStamp(void)
{
    CamOsTimespec_t stRes;

    CamOsGetMonotonicTime(&stRes);

    return stRes.nSec * 1000000 + stRes.nNanoSec / 1000;
}
