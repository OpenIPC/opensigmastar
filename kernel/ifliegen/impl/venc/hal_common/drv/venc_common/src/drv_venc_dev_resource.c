#include "hal_vcodec_common.h"
#include "drv_venc_dev_resource.h"
#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "venc_init.h"
#include "venc_macros.h"

#define VENC_FILE_NAME "drv_venc_dev_resource.c"

#define VENC_BANK_NUM  5
#define VENC_CLOCK_NUM 3

#define VENC_CLK_RATE_STEP 16000000

#define VENC_BANK_VEN0 0xfd34c800
#define VENC_BANK_VEN1 0xfd34cc00
#define VENC_BANK_AV1  0xfd34d000
#define VENC_BANK_AVC  0xfd34d200
#define VENC_BANK_HEVC 0xfd34e000

int DRV_VENC_DEV_ClkRate(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, uint32 u32ClockIdx, int s32TargateRate);
int DRV_VENC_DEV_ResourceClkSpecialDisable(uint8 u8ClkIdx, uint32 u32ClkRate);

static int _DRV_VENC_DEV_ClkMsDisable(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv)
{
    int   i;
    void *pstClocksSource;

    for (i = 0; i < pstDrvVencEnv->u8MaxClockNum; i++)
    {
        pstClocksSource = pstDrvVencEnv->pstClocksSource[i];
        if (pstClocksSource == NULL)
        {
            HAL_VCODEC_COMMON_VenLogE("invalid clk[%d] handle!\n", i);
            return -1;
        }
        drv_clk_disable_unprepare(pstClocksSource);
    }
    return 0;
}

static int _DRV_VENC_DEV_ClkMsEnable(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv)
{
    int   i;
    void *pstClocksSource;

    for (i = 0; i < pstDrvVencEnv->u8MaxClockNum; i++)
    {
        pstClocksSource = pstDrvVencEnv->pstClocksSource[i];
        if (pstClocksSource == NULL)
        {
            HAL_VCODEC_COMMON_VenLogE("invalid clk[%d] handle!\n", i);
            return -1;
        }
        drv_clk_prepare_enable(pstClocksSource);
    }
    return 0;
}

static void _DRV_VENC_DEV_AddClockRate(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, uint8 u8ClkIdx, uint32 u32ClkRate)
{
    int i;

    if (DRV_VENC_DEV_ResourceClkSpecialDisable(u8ClkIdx, u32ClkRate))
    {
        return;
    }
    if (u32ClkRate > pstDrvVencEnv->u32MaxClockRate[u8ClkIdx])
    {
        return;
    }
    if (pstDrvVencEnv->u8TotalClockNum[u8ClkIdx] == 0)
    {
        pstDrvVencEnv->u32TotalClockRateList[u8ClkIdx][0] = u32ClkRate;
        pstDrvVencEnv->u8TotalClockNum[u8ClkIdx]          = 1;
        return;
    }
    for (i = pstDrvVencEnv->u8TotalClockNum[u8ClkIdx] - 1; i >= 0; i--)
    {
        if (pstDrvVencEnv->u32TotalClockRateList[u8ClkIdx][i] >= u32ClkRate)
        {
            break;
        }
        pstDrvVencEnv->u32TotalClockRateList[u8ClkIdx][i + 1] = pstDrvVencEnv->u32TotalClockRateList[u8ClkIdx][i];
    }
    pstDrvVencEnv->u32TotalClockRateList[u8ClkIdx][i + 1] = u32ClkRate;
    pstDrvVencEnv->u8TotalClockNum[u8ClkIdx]++;
}

int DRV_VENC_DEV_ClkOn(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, int s32On)
{
    if (!s32On)
    {
        if (pstDrvVencEnv->u8ClkEanble)
        {
            _DRV_VENC_DEV_ClkMsDisable(pstDrvVencEnv);
            pstDrvVencEnv->u8ClkEanble = 0;
        }
    }
    else if (pstDrvVencEnv->u8ClkEanble != 1)
    {
        _DRV_VENC_DEV_ClkMsEnable(pstDrvVencEnv);
        pstDrvVencEnv->u8ClkEanble = 1;
    }
    return 0;
}

static int _DRV_VENC_DEV_ClkSet(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, uint32 u32ClockIdx, uint32 u32ClkRate)
{
    uint32 u32TargetClkRate;
    void * pstClockSource = pstDrvVencEnv->pstClocksSource[u32ClockIdx];
    void * pstParent;

    if (pstClockSource == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("dts clk[%d] ptr == NULL\n", u32ClockIdx);
        return -1;
    }
    u32TargetClkRate = DRV_VENC_DEV_ClkRate(pstDrvVencEnv, u32ClockIdx, u32ClkRate);
    if (DRV_VENC_DEV_ResourceClkVenPll(pstDrvVencEnv, u32ClockIdx, u32TargetClkRate))
    {
        pstParent = drv_clk_get_parent_by_index(pstClockSource, 0);
        drv_clk_set_parent(pstClockSource, pstParent);
        drv_clk_set_rate(pstParent, u32TargetClkRate);
        pstDrvVencEnv->u32CurClockRate[u32ClockIdx] = u32TargetClkRate;
        pstDrvVencEnv->u8PllUsed[u32ClockIdx]       = 1;
    }
    else
    {
        drv_clk_set_rate(pstClockSource, u32TargetClkRate);
        pstDrvVencEnv->u32CurClockRate[u32ClockIdx] = u32TargetClkRate;
        pstDrvVencEnv->u8PllUsed[u32ClockIdx]       = 0;
    }
    return 0;
}

static int _DRV_VENC_DEV_ResourceInitImpl(DRV_VENC_PLATFORM_DEV *pstPlatformDevice, DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, uint8 u8DevId)
{
    int   i, j, k;
    void *pstParent;
    u32   u32ClockRateMax = E_DRV_VENC_CLKGEN_MAX;
    u32   u32PreClockRate = 0, u32ClockRate;

    pstDrvVencEnv->u8IrqNum = DrvVencCamOfIrqToResource(pstPlatformDevice, u8DevId, NULL);
    for (i = 0; i < pstDrvVencEnv->u8MaxClockNum; i++)
    {
        void *pClk = drv_clk_get(pstPlatformDevice, u8DevId * pstDrvVencEnv->u8MaxClockNum + i);

        pstDrvVencEnv->pstClocksSource[i] = pClk;
        if (pClk == NULL)
        {
            HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] get clk[%d] fail\n", VENC_FILE_NAME, 221, u8DevId, i);
            return -1;
        }
        pstDrvVencEnv->u32MaxClockRate[i] = pstDrvVencEnv->u32MaxOdClkRate[i];
        j                                 = 0;
        if (pstDrvVencEnv->u8PllSupport[i])
        {
            pstParent = drv_clk_get_parent_by_index(pClk, 0);
            if (pstParent == NULL)
            {
                HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] get clk[%d] fail\n", VENC_FILE_NAME, 237, u8DevId, i);
                return -1;
            }
            k = 0;
            do
            {
                u32ClockRate = drv_clk_round_rate(pstParent, u32ClockRateMax);
                if (u32PreClockRate != u32ClockRate)
                {
                    pstDrvVencEnv->u32PllClockRateList[i][k++] = u32ClockRate;
                    _DRV_VENC_DEV_AddClockRate(pstDrvVencEnv, i, u32ClockRate);
                    u32PreClockRate = u32ClockRate;
                }
                u32ClockRateMax -= VENC_CLK_RATE_STEP;
            } while (u32ClockRateMax != 0);
            pstDrvVencEnv->u8PllClockNum[i] = k;
            j                               = 1;
        }
        for (; j < drv_clk_get_num_parents(pstDrvVencEnv->pstClocksSource[i]) && j >= 0; j++)
        {
            _DRV_VENC_DEV_AddClockRate(pstDrvVencEnv, i, drv_clk_get_rate(drv_clk_get_parent_by_index(pstDrvVencEnv->pstClocksSource[i], j)));
        }
        for (k = 0; k < pstDrvVencEnv->u8DfsClockNum[i]; k++)
        {
            _DRV_VENC_DEV_AddClockRate(pstDrvVencEnv, i, pstDrvVencEnv->u32DfsClockRateList[i][k]);
        }
        drv_clk_set_max_rate(pstDrvVencEnv->pstClocksSource[i], pstDrvVencEnv->u32MaxClockRate[i]);
        if (DRV_VENC_DEV_ResourceClkSet(pstDrvVencEnv, i, pstDrvVencEnv->u32CurClockRate[i]) != 0)
        {
            HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] set clk[%d] fail\n", VENC_FILE_NAME, 274, u8DevId, i);
            break;
        }
    }
    pstDrvVencEnv->pRegBankAddr[0] = (void *)VENC_BANK_VEN0;
    pstDrvVencEnv->pRegBankAddr[1] = (void *)VENC_BANK_VEN1;
    pstDrvVencEnv->pRegBankAddr[2] = (void *)VENC_BANK_AV1;
    pstDrvVencEnv->pRegBankAddr[3] = (void *)VENC_BANK_AVC;
    pstDrvVencEnv->pRegBankAddr[4] = (void *)VENC_BANK_HEVC;
    return 0;
}

int DRV_VENC_DEV_ClkRate(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, uint32 u32ClockIdx, int s32TargateRate)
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

int DRV_VENC_DEV_ResourceClkSpecialDisable(uint8 u8ClkIdx, uint32 u32ClkRate)
{
    return 0;
}

int DRV_VENC_DEV_ResourceClkVenPll(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, uint32 u32ClockIdx, unsigned int u32ClkRate)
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

int DRV_VENC_DEV_ResourceClkOn(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, int s32On)
{
    if (DRV_VENC_DEV_ClkOn(pstDrvVencEnv, s32On) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] enable clk fail\n", VENC_FILE_NAME, 355);
        return -1;
    }
    return 0;
}

int DRV_VENC_DEV_ResourceClkSet(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, uint32 u32ClkIdx, uint32 u32ClkRate)
{
    if (_DRV_VENC_DEV_ClkSet(pstDrvVencEnv, u32ClkIdx, u32ClkRate) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] set clk fail\n", VENC_FILE_NAME, 373);
        return -1;
    }
    return 0;
}

int DRV_VENC_DEV_ResourceInit(void *pstPlatformDevice, DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, u8 u8DevId)
{
    pstDrvVencEnv->u8MaxBankNum    = VENC_BANK_NUM;
    pstDrvVencEnv->u8MaxClockNum   = VENC_CLOCK_NUM;
    pstDrvVencEnv->u8PllSupport[0] = 1;
    pstDrvVencEnv->u8PllSupport[1] = 0;
    pstDrvVencEnv->u8PllSupport[2] = 0;
    CamOsMemcpy(pstDrvVencEnv->u8ClkName[0], "Venc", 5);
    CamOsMemcpy(pstDrvVencEnv->u8ClkName[1], "Scif", 5);
    CamOsMemcpy(pstDrvVencEnv->u8ClkName[2], "TopRisc", 8);
    pstDrvVencEnv->u32CurClockRate[0]  = E_DRV_VENC_CLKGEN_456MHZ;
    pstDrvVencEnv->u32CurClockRate[1]  = E_DRV_VENC_CLKGEN_108MHZ;
    pstDrvVencEnv->u32CurClockRate[2]  = E_DRV_VENC_CLKGEN_480MHZ;
    pstDrvVencEnv->u32MaxNodClkRate[0] = E_DRV_VENC_CLKGEN_456MHZ;
    pstDrvVencEnv->u32MaxNodClkRate[1] = E_DRV_VENC_CLKGEN_108MHZ;
    pstDrvVencEnv->u32MaxNodClkRate[2] = E_DRV_VENC_CLKGEN_480MHZ;
    pstDrvVencEnv->u32MaxOdClkRate[0]  = E_DRV_VENC_CLKGEN_528MHZ;
    pstDrvVencEnv->u32MaxOdClkRate[1]  = E_DRV_VENC_CLKGEN_108MHZ;
    pstDrvVencEnv->u32MaxOdClkRate[2]  = E_DRV_VENC_CLKGEN_480MHZ;
    if (_DRV_VENC_DEV_ResourceInitImpl(pstPlatformDevice, pstDrvVencEnv, u8DevId) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] resource init fail\n", VENC_FILE_NAME, 546, u8DevId);
        return -1;
    }
    return 0;
}

int DRV_VENC_DEV_ResourceDeInit(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv)
{
    int   i;
    void *pstClocksSource;

    for (i = 0; i < pstDrvVencEnv->u8MaxClockNum; i++)
    {
        pstClocksSource = pstDrvVencEnv->pstClocksSource[i];
        if (pstClocksSource == NULL)
        {
            HAL_VCODEC_COMMON_VenLogE("invalid clk[%d] handle!\n", i);
            return -1;
        }
        drv_clk_put(pstClocksSource);
    }
    CamOsMemset(pstDrvVencEnv, 0, sizeof(DRV_VENC_DEV_ResourceEnv_t));
    return 0;
}

int DRV_VENC_DEV_ResourceRequestIrq(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, void *pfuncIrq, void *pstDrvVencDev)
{
    if (CamOsIrqRequest(pstDrvVencEnv->u8IrqNum, pfuncIrq, "venc50_isr", pstDrvVencDev) != CAM_OS_OK)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] requst irq %d fail\n", VENC_FILE_NAME, 582, pstDrvVencEnv->u8IrqNum);
        return -1;
    }
    return 0;
}

int DRV_VENC_DEV_ResourceFreeIrq(DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv, void *pstDrvVencDev)
{
    if (pstDrvVencEnv->u8IrqNum)
    {
        CamOsIrqFree(pstDrvVencEnv->u8IrqNum, pstDrvVencDev);
    }
    return 0;
}
