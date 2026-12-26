#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../inc/drv_venc_dev_resource.h"
#include "cam_os_wrapper.h"

#define VENC_FILE_NAME "drv_venc_dev_resource.c"

#define VENC_BANK_NUM  5
#define VENC_CLOCK_NUM 2

int _DrvVencClkRate(ST_DrvVencEnv *pstDrvVencEnv, uint32 u32ClockIdx, int s32TargateRate)
{
    int     i, s32Best;
    uint32  u32MaxRate         = pstDrvVencEnv->u32MaxNodClkRate[u32ClockIdx];
    uint8   u8TotalNum         = pstDrvVencEnv->u8TotalClockNum[u32ClockIdx];
    uint32 *pu32TotalRateList = pstDrvVencEnv->u32TotalClockRateList[u32ClockIdx];

    if (s32TargateRate >= u32MaxRate)
    {
        for (i = 0; i < u8TotalNum; i++)
        {
            if (s32TargateRate == pu32TotalRateList[i])
            {
                return s32TargateRate;
            }
        }
    }
    s32Best = u32MaxRate;
    for (i = 0; i < u8TotalNum; i++)
    {
        if (u32MaxRate >= pu32TotalRateList[i] && s32TargateRate <= pu32TotalRateList[i])
        {
            s32Best = pu32TotalRateList[i];
        }
    }
    return s32Best;
}

int DrvVencDevResourceClkSpecialDisable(uint8 u8ClkIdx, uint32 u32ClkRate)
{
    return 0;
}

int DrvVencDevResourceClkVenPll(ST_DrvVencEnv *pstDrvVencEnv, uint32 u32ClockIdx, unsigned int u32ClkRate)
{
    int     i;
    uint8   u8PllClockNum           = pstDrvVencEnv->u8PllClockNum[u32ClockIdx];
    uint32 *pu32VenPllClockRateList = pstDrvVencEnv->u32PllClockRateList[u32ClockIdx];

    for (i = 0; i < u8PllClockNum; i++)
    {
        if (pu32VenPllClockRateList[i] == u32ClkRate)
        {
            return 1;
        }
    }
    return 0;
}

int DrvVencDevResourceClkOn(ST_DrvVencEnv *pstDrvVencEnv, int s32On)
{
    if (_DrvVencClkOn(pstDrvVencEnv, s32On) != 0)
    {
        VenLogE("[%s %d] enable clk fail\n", VENC_FILE_NAME, 135);
        return -1;
    }
    return 0;
}

int DrvVencDevResourceClkSet(ST_DrvVencEnv *pstDrvVencEnv, uint32 u32ClkIdx, uint32 u32ClkRate)
{
    if (_DrvVencClkSet(pstDrvVencEnv, u32ClkIdx, u32ClkRate) != 0)
    {
        VenLogE("[%s %d] set clk fail\n", VENC_FILE_NAME, 153);
        return -1;
    }
    return 0;
}

int DrvVencDevResourceInit(void *pstPlatformDevice, ST_DrvVencEnv *pstDrvVencEnv, u8 u8DevId)
{
    pstDrvVencEnv->u8MaxBankNum    = VENC_BANK_NUM;
    pstDrvVencEnv->u8MaxClockNum   = VENC_CLOCK_NUM;
    pstDrvVencEnv->u8PllSupport[0] = 1;
    pstDrvVencEnv->u8PllSupport[1] = 0;
    CamOsMemcpy(pstDrvVencEnv->u8ClkName[0], "Venc", 5);
    CamOsMemcpy(pstDrvVencEnv->u8ClkName[1], "Scif", 5);
    pstDrvVencEnv->u32CurClockRate[0]  = DRV_VENC_CLKGEN_534MHZ;
    pstDrvVencEnv->u32CurClockRate[1]  = DRV_VENC_CLKGEN_72MHZ;
    pstDrvVencEnv->u32MaxNodClkRate[0] = DRV_VENC_CLKGEN_534MHZ;
    pstDrvVencEnv->u32MaxNodClkRate[1] = DRV_VENC_CLKGEN_72MHZ;
    pstDrvVencEnv->u32MaxOdClkRate[0]  = DRV_VENC_CLKGEN_606MHZ;
    pstDrvVencEnv->u32MaxOdClkRate[1]  = DRV_VENC_CLKGEN_72MHZ;
    CamOsMemset(pstDrvVencEnv->u8DfsClockNum, 0, sizeof(pstDrvVencEnv->u8DfsClockNum));
    CamOsMemset(pstDrvVencEnv->u32DfsClockRateList, 0, sizeof(pstDrvVencEnv->u32DfsClockRateList));
    if (_DrvVencResourceInit(pstPlatformDevice, pstDrvVencEnv, u8DevId) != 0)
    {
        VenLogE("[%s %d] dev[%d] resource init fail\n", VENC_FILE_NAME, 285, u8DevId);
        return -1;
    }
    return 0;
}

int DrvVencDevResourceDeInit(ST_DrvVencEnv *pstDrvVencEnv)
{
    _DrvVencResourceDeInit(pstDrvVencEnv);
    return 0;
}

int DrvVencDevResourceRequestIrq(ST_DrvVencEnv *pstDrvVencEnv, void *pfuncIrq, void *pstDrvVencDev)
{
    return _DrvVencRequestIrq(pstDrvVencEnv, pfuncIrq, pstDrvVencDev);
}

int DrvVencDevResourceFreeIrq(ST_DrvVencEnv *pstDrvVencEnv, void *pstDrvVencDev)
{
    return _DrvVencFreeIrq(pstDrvVencEnv, pstDrvVencDev);
}
