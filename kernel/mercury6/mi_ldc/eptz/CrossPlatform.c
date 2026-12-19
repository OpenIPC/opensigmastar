#include "cam_os_wrapper.h"

static int g_bPlatformChecked = 0;
static int g_bPlatformValid = 0;

int Platform_Check(void)
{
    if (g_bPlatformChecked)
        return g_bPlatformValid;

    if (CamOsChipId() == 0xF4)
    {
        g_bPlatformValid = 1;
    }
    else
    {
        CamOsPrintf("[%s] %sUnexpected IC version\n", "ALGO_MSG_ERR", "");
        g_bPlatformValid = 0;
    }
    g_bPlatformChecked = 1;

    return g_bPlatformValid;
}
