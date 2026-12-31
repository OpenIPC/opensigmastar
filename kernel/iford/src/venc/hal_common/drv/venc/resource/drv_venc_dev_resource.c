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
    if (u8ClkIdx == 1)
        return (u32)(u32ClkRate == 144000000);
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
    int iVar1;
    int iVar2;

    iVar1 = _DrvVencClkOn(pstDrvVencEnv,s32On);
    iVar2 = 0;
    if (iVar1 != 0)
    {
        VenLogE("[%s %d] enable clk fail\n","drv_vcodec_dev_resource.c",0x86);
        iVar2 = -1;
    }
    return iVar2;
}

int DrvVencDevResourceClkSet(ST_DrvVencEnv *pstDrvVencEnv, uint32 u32ClkIdx, uint32 u32ClkRate)
{
    char *pu8Fmt;
    int iVar1;
    u32 uVar2;

    if (u32ClkIdx == 0)
    {
        if (pstDrvVencEnv->u32CurClockRate[1] < u32ClkRate)
        {
        LAB_6001d08a:
            uVar2 = 0x92;
            pu8Fmt = "[%s %d] clock_2nd must >= clock\n";
            goto LAB_6001d090;
        }
    }
    else if ((u32ClkIdx == 1) && (u32ClkRate < pstDrvVencEnv->u32CurClockRate[0]))
        goto LAB_6001d08a;
    iVar1 = _DrvVencClkSet(pstDrvVencEnv,u32ClkIdx,u32ClkRate);
    if (iVar1 == 0)
        return 0;
    uVar2 = 0x98;
    pu8Fmt = "[%s %d] set clk fail\n";
LAB_6001d090:
    VenLogE(pu8Fmt,"drv_vcodec_dev_resource.c",uVar2);
    return -1;
}

int DrvVencDevResourceInit(void *pstPlatformDevice, ST_DrvVencEnv *pstDrvVencEnv, u8 u8DevId)
{
    int iVar1;
    int iVar2;

    pstDrvVencEnv->u8MaxClockNum = 5;
    pstDrvVencEnv->u8PllSupport[0] = 0;
    pstDrvVencEnv->u8PllSupport[1] = 0;
    pstDrvVencEnv->u8PllSupport[2] = 0;
    pstDrvVencEnv->u8PllSupport[3] = 0;
    pstDrvVencEnv->u8PllSupport[4] = 0;
    pstDrvVencEnv->u8MaxBankNum = 5;
    CamOsMemcpy(pstDrvVencEnv->u8ClkName,"Venc",5);
    CamOsMemcpy(pstDrvVencEnv->u8ClkName + 1,"Riscv",6);
    CamOsMemcpy(pstDrvVencEnv->u8ClkName + 2,"Axi",4);
    CamOsMemcpy(pstDrvVencEnv->u8ClkName + 3,"Scdn",5);
    CamOsMemcpy(pstDrvVencEnv->u8ClkName + 4,"Scif",5);
    pstDrvVencEnv->u32MaxNodClkRate[4] = 108000000;
    pstDrvVencEnv->u32MaxOdClkRate[0] = 432000000;
    pstDrvVencEnv->u32MaxOdClkRate[3] = 432000000;
    pstDrvVencEnv->u32MaxOdClkRate[4] = 108000000;
    pstDrvVencEnv->u32CurClockRate[4] = 108000000;
    pstDrvVencEnv->u32DfsClockRateList[0][0] = 120000000;
    pstDrvVencEnv->u32DfsClockRateList[0][1] = 144000000;
    pstDrvVencEnv->u32MaxOdClkRate[1] = 480000000;
    pstDrvVencEnv->u32MaxOdClkRate[2] = 432000000;
    pstDrvVencEnv->u32DfsClockRateList[0][2] = 162000000;
    pstDrvVencEnv->u32DfsClockRateList[0][3] = 174000000;
    pstDrvVencEnv->u32DfsClockRateList[0][4] = 270000000;
    pstDrvVencEnv->u32CurClockRate[0] = 345000000;
    pstDrvVencEnv->u32CurClockRate[1] = 432000000;
    pstDrvVencEnv->u32MaxNodClkRate[0] = 345000000;
    pstDrvVencEnv->u32MaxNodClkRate[1] = 432000000;
    pstDrvVencEnv->u32DfsClockRateList[0][5] = 0x11fd1a40;
    pstDrvVencEnv->u32DfsClockRateList[0][6] = 0x1346b140;
    pstDrvVencEnv->u32CurClockRate[2] = 345000000;
    pstDrvVencEnv->u32CurClockRate[3] = 345000000;
    pstDrvVencEnv->u32MaxNodClkRate[2] = 345000000;
    pstDrvVencEnv->u32MaxNodClkRate[3] = 345000000;
    pstDrvVencEnv->u32DfsClockRateList[0][7] = 360000000;
    pstDrvVencEnv->u8DfsClockNum[0] = '\b';
    CamOsMemcpy(pstDrvVencEnv->u32DfsClockRateList + 2,pstDrvVencEnv->u32DfsClockRateList,0x40);
    pstDrvVencEnv->u8DfsClockNum[2] = '\b';
    CamOsMemcpy(pstDrvVencEnv->u32DfsClockRateList + 3,pstDrvVencEnv->u32DfsClockRateList,0x40);
    pstDrvVencEnv->u8DfsClockNum[3] = '\b';
    pstDrvVencEnv->u32DfsClockRateList[1][1] = 189000000;
    pstDrvVencEnv->u32DfsClockRateList[1][2] = 234000000;
    pstDrvVencEnv->u32DfsClockRateList[1][0] = 162000000;
    pstDrvVencEnv->u32DfsClockRateList[1][3] = 261000000;
    pstDrvVencEnv->u32DfsClockRateList[1][4] = 360000000;
    pstDrvVencEnv->u32DfsClockRateList[1][5] = 405000000;
    pstDrvVencEnv->u32DfsClockRateList[1][6] = 450000000;
    pstDrvVencEnv->u8DfsClockNum[1] = '\a';
    iVar1 = _DrvVencResourceInit(pstPlatformDevice,pstDrvVencEnv,u8DevId);
    iVar2 = 0;
    if (iVar1 != 0)
    {
        VenLogE("[%s %d] dev[%d] resource init fail\n","drv_vcodec_dev_resource.c",0x113,(u32)u8DevId);
        iVar2 = -1;
    }
    return iVar2;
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
