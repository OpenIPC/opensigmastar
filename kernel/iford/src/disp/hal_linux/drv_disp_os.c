#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "drv_disp_os_header.h"
#include "../hal_common/disp_debug.h"
#include <linux/types.h>
#include "drv_gpio.h"
#include "drv_padmux.h"

#define DRV_DISP_OS_ARGV_MAX 128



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

    p8cur = (char *)str;
    p8token = CamOsStrsep(&p8cur, (const char *)del);
    while (p8token)
    {
        if (u32Cnt == DRV_DISP_OS_ARGV_MAX)
        {
            break;
        }
        arr[u32Cnt] = (MI_U8 *)p8token;
        p8token = CamOsStrsep(&p8cur, (const char *)del);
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

    ret = CamOsStrncmp((const char *)str, dstr, CamOsStrlen(dstr) + 1);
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
    }
    return bRet;
}

MI_U8 DRV_DISP_OS_ObtainMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg)
{
    if (CamOsMutexLock(&pstMutexCfg->stMutxCfg) != CAM_OS_OK)
    {
        return 0;
    }
    return 1;
}

MI_U8 DRV_DISP_OS_ReleaseMutex(DRV_DISP_OS_MutexConfig_t *pstMutexCfg)
{
    if (CamOsMutexUnlock(&pstMutexCfg->stMutxCfg) != CAM_OS_OK)
    {
        return 0;
    }
    return 1;
}

MI_U32 DRV_DISP_OS_StrToL(MI_U8 *str, MI_U16 u16Base, MI_U32 *pValue)
{
    *pValue = CamOsStrtol((const char *)str, NULL, u16Base);
    return 1;
}

MI_U32 DRV_DISP_OS_MathDivU64(MI_U64 nDividend, MI_U64 nDivisor, MI_U64 *pRemainder)
{
    return CamOsMathDivU64(nDividend, nDivisor, pRemainder);
}

MI_U8 DRV_DISP_OS_PadMuxGetMode(MI_U32 u32Interface, MI_U32 *pu32PadMode)
{
    int p0;
    MI_U32 MVar1;

    if (u32Interface == 0x10000)
    {
        p0 = 0x14001c;
    }
    else if (u32Interface == 0x20000)
    {
        p0 = 0xa0001;
    }
    else if (u32Interface == 0x10000000)
    {
        p0 = 0xa0003;
    }
    else if (u32Interface == 0x40000)
    {
        p0 = 0x180009;
    }
    else if (u32Interface == 0x80000)
    {
        p0 = 0x19000c;
    }
    else if ((u32Interface == 0x100000) || (u32Interface == 0x1000000))
    {
        p0 = 0x1a0011;
    }
    else if (u32Interface == 0x200000)
    {
        p0 = 0x15000d;
    }
    else if (u32Interface == 0x400000)
    {
        p0 = 0x1b000c;
    }
    else
        p0 = 0x1a0011;
    MVar1 = drv_padmux_getmode(p0);
    if (MVar1 != 0xffff)
        *pu32PadMode = MVar1;
    return MVar1 != 0xffff;
}

MI_U32 *DRV_DISP_OS_GpioPadModeToPadIndex(MI_U32 u32PadMode)
{
    MI_U32 *pMVar1;

    pMVar1 = (MI_U32 *)sstar_gpio_padmode_to_padindex(u32PadMode);
    return pMVar1;
}

MI_U8 DRV_DISP_OS_GpioDrvSet(MI_U8 u8GpioIdx, MI_U8 u8Level)
{
    u8 uVar1;

    uVar1 = sstar_gpio_drv_set(u8GpioIdx,u8Level);
    return uVar1;
}

MI_U8 DRV_DISP_OS_GpioDrvGet(MI_U8 u8GpioIdx, MI_U8 *pu8Level)
{
    u8 uVar1;

    uVar1 = sstar_gpio_drv_get(u8GpioIdx,pu8Level);
    return uVar1;
}
