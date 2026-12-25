#include "cam_os_wrapper.h"
#include "mi_mve_internal.h"

#ifndef MVE_CHIP_ID
#define MVE_CHIP_ID 0xF4
#endif

static int s_bChecked;
static int s_bPlatformOk;

int MVE_CheckPlatform(void)
{
    if (s_bChecked)
        return s_bPlatformOk;

    if (CamOsChipId() == MVE_CHIP_ID)
    {
        s_bPlatformOk = 1;
    }
    else
    {
        ALGO_PRINT(ALGO_MSG_ERR, "Unexpected IC version\n");
        s_bPlatformOk = 0;
    }
    s_bChecked = 1;

    return s_bPlatformOk;
}
