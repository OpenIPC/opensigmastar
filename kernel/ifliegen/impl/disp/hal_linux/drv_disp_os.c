#include <stdarg.h>
#include "drv_disp_os.h"
#include "disp_debug.h"
#include "disp_macros.h"
#include "drv_gpio.h"
#include "drv_padmux.h"
#include "../padmux/hal/ifliegen/pub/drv_puse.h"

#define DRV_DISP_OS_LOG_LEN  256
#define DRV_DISP_OS_ARGV_MAX 128

void DRV_DISP_OS_Printf(MI_U32 flag, const char *szFmt, ...)
{
    va_list tArgs;
    unsigned int u32MsgLen;
    char szLogStr[DRV_DISP_OS_LOG_LEN] = {"a"};

    if (g_u32DispDbgLevel & flag)
    {
        va_start(tArgs, szFmt);
        u32MsgLen = CamOsVsnprintf(szLogStr, DRV_DISP_OS_LOG_LEN, szFmt, tArgs);
        va_end(tArgs);
        CamOsPrintf(szLogStr, tArgs);
    }
}

MI_U64 DRV_DISP_OS_GetSystemTimeStamp(void)
{
    MI_U64 u64TimeStamp;
    CamOsTimespec_t stRes;

    CamOsGetMonotonicTime(&stRes);
    u64TimeStamp = stRes.nSec * 1000000 + stRes.nNanoSec / 1000;
    return u64TimeStamp;
}

MI_S32 DRV_DISP_OS_Split(MI_U8 **arr, MI_U8 *str, MI_U8 *del)
{
    char *p8cur = NULL;
    char *p8token = NULL;
    MI_U32 u32Cnt = 0;

    p8cur = str;
    p8token = CamOsStrsep(&p8cur, del);
    while (p8token)
    {
        if (u32Cnt == DRV_DISP_OS_ARGV_MAX)
        {
            DISP_ERR(96, ", Out of Size\n");
            break;
        }
        arr[u32Cnt] = p8token;
        p8token = CamOsStrsep(&p8cur, del);
        u32Cnt++;
    }
    return u32Cnt;
}

void DRV_DISP_OS_SplitByToken(DRV_DISP_OS_StrConfig_t *pstStrCfg, MI_U8 *pBuf, MI_U8 *token)
{
    pstStrCfg->argc = DRV_DISP_OS_Split(pstStrCfg->argv, pBuf, token);
}

MI_S32 DRV_DISP_OS_StrCmp(MI_U8 *str, const char *dstr)
{
    MI_S32 ret;

    ret = CamOsStrncmp(str, dstr, CamOsStrlen(dstr) + 1);
    return ret;
}

MI_U8 DRV_DISP_OS_CreateMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg)
{
    MI_U8 bRet = 1;

    if (CamOsMutexInit(&pstMutexCfg->stMutxCfg) == CAM_OS_OK)
    {
        bRet = 1;
        pstMutexCfg->s32Id = 1;
    }
    else
    {
        pstMutexCfg->s32Id = -1;
        bRet = 0;
        DISP_ERR(133, ", MutexCreate Fail\n");
    }
    return bRet;
}

MI_U8 DRV_DISP_OS_DestroyMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg)
{
    MI_U8 bRet = 1;

    if (CamOsMutexDestroy(&pstMutexCfg->stMutxCfg) == CAM_OS_OK)
    {
        bRet = 1;
        pstMutexCfg->s32Id = -1;
    }
    else
    {
        bRet = 0;
        DISP_ERR(149, ", Mutex Destroy Fail\n");
    }
    return bRet;
}

MI_U8 DRV_DISP_OS_ObtainMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg)
{
    if (CamOsMutexLock(&pstMutexCfg->stMutxCfg) != CAM_OS_OK)
    {
        DISP_ERR(159, ", Mutex Lock Fail\n");
        return 0;
    }
    return 1;
}

MI_U8 DRV_DISP_OS_ReleaseMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg)
{
    if (CamOsMutexUnlock(&pstMutexCfg->stMutxCfg) != CAM_OS_OK)
    {
        DISP_ERR(169, ", Mutex UnLock Fail\n");
        return 0;
    }
    return 1;
}

MI_U32 DRV_DISP_OS_StrToL(MI_U8 *str, MI_U16 u16Base, MI_U32 *pValue)
{
    *pValue = CamOsStrtol(str, NULL, u16Base);
    return 1;
}

MI_U32 DRV_DISP_OS_MathDivU64(MI_U64 nDividend, MI_U64 nDivisor, MI_U64 *pRemainder)
{
    return CamOsMathDivU64(nDividend, nDivisor, pRemainder);
}

MI_U8 DRV_DISP_OS_PadMuxGetMode(MI_U32 u32Interface, MI_U32 *pu32PadMode)
{
    MI_U32 u32PadMode;

    u32PadMode = drv_padmux_getmode(u32Interface == MHAL_DISP_INTF_TTL          ? MDRV_PUSE_TTL24_LCK
                                    : u32Interface == MHAL_DISP_INTF_MIPIDSI    ? MDRV_PUSE_TX_MIPI_P_CH0
                                    : u32Interface == MHAL_DISP_INTF_MIPIDSI1   ? MDRV_PUSE_TX_MIPI_P_CH1
                                    : u32Interface == MHAL_DISP_INTF_BT656      ? MDRV_PUSE_BT656_LCK
                                    : u32Interface == MHAL_DISP_INTF_BT601      ? MDRV_PUSE_BT601_LCK
                                    : u32Interface == MHAL_DISP_INTF_BT1120     ? MDRV_PUSE_BT1120_LCK
                                    : u32Interface == MHAL_DISP_INTF_BT1120_DDR ? MDRV_PUSE_BT1120_LCK
                                    : u32Interface == MHAL_DISP_INTF_MCU        ? MDRV_PUSE_MCU8_CS
                                    : u32Interface == MHAL_DISP_INTF_SRGB       ? MDRV_PUSE_RGB8_LCK
                                                                                : MDRV_PUSE_BT1120_LCK);
    if (u32PadMode == 0xFFFF)
    {
        DISP_ERR(192, ": Fail to get pad mod:%d\n", u32PadMode);
        return 0;
    }
    *pu32PadMode = u32PadMode;
    return 1;
}

MI_U32 *DRV_DISP_OS_GpioPadModeToPadIndex(MI_U32 u32PadMode)
{
    return (MI_U32 *)drv_gpio_padmode_to_padindex(u32PadMode);
}

MI_U8 DRV_DISP_OS_GpioDrvSet(MI_U8 u8GpioIdx, MI_U8 u8Level)
{
    return drv_gpio_drv_set(u8GpioIdx, u8Level);
}

MI_U8 DRV_DISP_OS_GpioDrvGet(MI_U8 u8GpioIdx, MI_U8 *pu8Level)
{
    return drv_gpio_drv_get(u8GpioIdx, pu8Level);
}

void DRV_DISP_OS_GpioPadSet(MI_U8 u8GpioIdx)
{
    drv_gpio_pad_set(u8GpioIdx);
}

MI_U8 DRV_DISP_OS_GpioSetHigh(MI_U8 u8GpioIdx)
{
    return drv_gpio_set_high(u8GpioIdx);
}

MI_U8 DRV_DISP_OS_GpioSetLow(MI_U8 u8GpioIdx)
{
    return drv_gpio_set_low(u8GpioIdx);
}
