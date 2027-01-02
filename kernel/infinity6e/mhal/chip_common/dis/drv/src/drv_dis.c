#include "../pub/drv_dis.h"

int DRV_DIS_DevInitModule(DrvDisDevice_t *pstDev)
{
    if (pstDev == NULL)
    {
        DIS_ERR(41, "NULL Pointer\r\n");
        return 3;
    }

    CamOsMutexLock(&pstDev->tLock);
    DRV_DIS_Init_KernelModule();
    CamOsMutexUnlock(&pstDev->tLock);

    return 0;
}

int DRV_DIS_DevDeInitModule(DrvDisDevice_t *pstDev)
{
    if (pstDev == NULL)
    {
        DIS_ERR(63, "NULL Pointer\r\n");
        return 3;
    }

    CamOsMutexLock(&pstDev->tLock);
    DRV_DIS_DeInit_KernelModule();
    CamOsMutexUnlock(&pstDev->tLock);

    return 0;
}
