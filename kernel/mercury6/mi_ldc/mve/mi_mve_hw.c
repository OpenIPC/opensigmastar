#include "cam_os_wrapper.h"
#include "mi_mve_internal.h"

void MVE_HwReset(void)
{
}

void MVE_HwReport(MVE_HANDLE pMveHandle, const char *pszFunc, MI_MVE_RET ret)
{
}

int MVE_HwCheckHandle(MVE_HANDLE pMveHandle)
{
    if (pMveHandle == NULL)
    {
        ALGO_PRINT(ALGO_MSG_ERR, "MVE handle is NULL\n");
        return 1;
    }

    return 0;
}

MI_MVE_RET MVE_HwInit(MVE_HANDLE pMveHandle, const char *pszFunc)
{
    return MI_MVE_RET_SUCCESS;
}

MI_MVE_RET MVE_HwDeinit(MVE_HANDLE pMveHandle)
{
    return MI_MVE_RET_SUCCESS;
}
