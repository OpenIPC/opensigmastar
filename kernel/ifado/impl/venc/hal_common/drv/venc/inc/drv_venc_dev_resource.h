#ifndef _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC_DEV_RESOURCE_H_
#define _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC_DEV_RESOURCE_H_

#include "../../../hal/common/inc/mhve_def.h"
#include "ms_platform.h"

struct device_node;

typedef struct device_node ST_DrvVencPlatformDev;

enum DRV_VENC_CLK_e
{
    DRV_VENC_CLKGEN_NULL = 0,
    DRV_VENC_CLKGEN_27MHZ = 27000000,
    DRV_VENC_CLKGEN_72MHZ = 72000000,
    DRV_VENC_CLKGEN_108MHZ = 108000000,
    DRV_VENC_CLKGEN_120MHZ = 120000000,
    DRV_VENC_CLKGEN_123MHZ = 123000000,
    DRV_VENC_CLKGEN_123P4MHZ = 123400000,
    DRV_VENC_CLKGEN_144MHZ = 144000000,
    DRV_VENC_CLKGEN_160MHZ = 160000000,
    DRV_VENC_CLKGEN_162MHZ = 162000000,
    DRV_VENC_CLKGEN_172MHZ = 172000000,
    DRV_VENC_CLKGEN_172P8MHZ = 172800000,
    DRV_VENC_CLKGEN_174MHZ = 174000000,
    DRV_VENC_CLKGEN_189MHZ = 189000000,
    DRV_VENC_CLKGEN_192MHZ = 192000000,
    DRV_VENC_CLKGEN_216MHZ = 216000000,
    DRV_VENC_CLKGEN_234MHZ = 234000000,
    DRV_VENC_CLKGEN_240MHZ = 240000000,
    DRV_VENC_CLKGEN_261MHZ = 261000000,
    DRV_VENC_CLKGEN_270MHZ = 270000000,
    DRV_VENC_CLKGEN_288MHZ = 288000000,
    DRV_VENC_CLKGEN_301P8MH = 301800000,
    DRV_VENC_CLKGEN_312MHZ = 312000000,
    DRV_VENC_CLKGEN_320MHZ = 320000000,
    DRV_VENC_CLKGEN_323P4MHZ = 323400000,
    DRV_VENC_CLKGEN_324MHZ = 324000000,
    DRV_VENC_CLKGEN_336MHZ = 336000000,
    DRV_VENC_CLKGEN_345MHZ = 345000000,
    DRV_VENC_CLKGEN_348MHZ = 348000000,
    DRV_VENC_CLKGEN_360MHZ = 360000000,
    DRV_VENC_CLKGEN_380MHZ = 380000000,
    DRV_VENC_CLKGEN_384MHZ = 384000000,
    DRV_VENC_CLKGEN_405MHZ = 405000000,
    DRV_VENC_CLKGEN_420MHZ = 420000000,
    DRV_VENC_CLKGEN_432MHZ = 432000000,
    DRV_VENC_CLKGEN_450MHZ = 450000000,
    DRV_VENC_CLKGEN_466MHZ = 466000000,
    DRV_VENC_CLKGEN_468MHZ = 468000000,
    DRV_VENC_CLKGEN_480MHZ = 480000000,
    DRV_VENC_CLKGEN_504MHZ = 504000000,
    DRV_VENC_CLKGEN_510MHZ = 510000000,
    DRV_VENC_CLKGEN_516MHZ = 516000000,
    DRV_VENC_CLKGEN_528MHZ = 528000000,
    DRV_VENC_CLKGEN_533MHZ = 533000000,
    DRV_VENC_CLKGEN_534MHZ = 534000000,
    DRV_VENC_CLKGEN_540MHZ = 540000000,
    DRV_VENC_CLKGEN_552MHZ = 552000000,
    DRV_VENC_CLKGEN_576MHZ = 576000000,
    DRV_VENC_CLKGEN_600MHZ = 600000000,
    DRV_VENC_CLKGEN_606MHZ = 606000000,
    DRV_VENC_CLKGEN_608MHZ = 608000000,
    DRV_VENC_CLKGEN_612MHZ = 612000000,
    DRV_VENC_CLKGEN_636MHZ = 636000000,
    DRV_VENC_CLKGEN_654MHZ = 654000000,
    DRV_VENC_CLKGEN_672MHZ = 672000000,
    DRV_VENC_CLKGEN_700MHZ = 700000000,
    DRV_VENC_CLKGEN_708MHZ = 708000000,
    DRV_VENC_CLKGEN_720MHZ = 720000000,
    DRV_VENC_CLKGEN_730MHZ = 730000000,
    DRV_VENC_CLKGEN_776MHZ = 776000000,
    DRV_VENC_CLKGEN_805MHZ = 805000000,
    DRV_VENC_CLKGEN_852MHZ = 852000000,
    DRV_VENC_CLKGEN_864MHZ = 864000000,
    DRV_VENC_CLKGEN_MAX = 864000000,
};

struct ST_DrvVencEnv
{
    uint8 u8IrqNum;
    uint8 u8MaxBankNum;
    void *pRegBankAddr[5];
    uint8 u8ClkEanble;
    uint8 u8ClkIsOd;
    uint8 u8MaxClockNum;
    uint32 u32CurClockRate[2];
    uint32 u32MaxClockRate[2];
    uint32 u32MaxNodClkRate[2];
    uint32 u32MaxOdClkRate[2];
    uint8 u8PllSupport[2];
    uint8 u8PllUsed[2];
    uint8 u8ClkName[2][15];
    uint32 u32CurVenPllClockRate;
    uint8 u8PllClockNum[2];
    uint32 u32PllClockRateList[2][8];
    uint8 u8DfsClockNum[2];
    uint32 u32DfsClockRateList[2][16];
    uint8 u8TotalClockNum[2];
    uint32 u32TotalClockRateList[2][32];
    void *pstClocksSource[2];
};

typedef struct ST_DrvVencEnv ST_DrvVencEnv;

int _DrvVencClkOn(ST_DrvVencEnv *pstDrvVencEnv, int s32On);

int _DrvVencClkSet(ST_DrvVencEnv *pstDrvVencEnv, uint32 u32ClockIdx, uint32 u32ClkRate);

int _DrvVencClkRate(ST_DrvVencEnv *pstDrvVencEnv, uint32 u32ClockIdx, int s32TargateRate);

int _DrvVencResourceInit(ST_DrvVencPlatformDev *pstPlatformDevice, ST_DrvVencEnv *pstDrvVencEnv, uint8 u8DevId);

int _DrvVencResourceDeInit(ST_DrvVencEnv *pstDrvVencEnv);

int _DrvVencRequestIrq(ST_DrvVencEnv *pstDrvVencEnv, void *pfuncIrq, void *pstDrvVencDev);

int _DrvVencFreeIrq(ST_DrvVencEnv *pstDrvVencEnv, void *pstDrvVencDev);

int DrvVencDevResourceClkSpecialDisable(uint8 u8ClkIdx, uint32 u32ClkRate);

int DrvVencDevResourceClkVenPll(ST_DrvVencEnv *pstDrvVencEnv, uint32 u32ClockIdx, unsigned int u32ClkRate);

int DrvVencDevResourceClkOn(ST_DrvVencEnv *pstDrvVencEnv, int s32On);

int DrvVencDevResourceClkSet(ST_DrvVencEnv *pstDrvVencEnv, uint32 u32ClkIdx, uint32 u32ClkRate);

int DrvVencDevResourceInit(void *pstPlatformDevice, ST_DrvVencEnv *pstDrvVencEnv, u8 u8DevId);

int DrvVencDevResourceDeInit(ST_DrvVencEnv *pstDrvVencEnv);

int DrvVencDevResourceRequestIrq(ST_DrvVencEnv *pstDrvVencEnv, void *pfuncIrq, void *pstDrvVencDev);

int DrvVencDevResourceFreeIrq(ST_DrvVencEnv *pstDrvVencEnv, void *pstDrvVencDev);

#endif
