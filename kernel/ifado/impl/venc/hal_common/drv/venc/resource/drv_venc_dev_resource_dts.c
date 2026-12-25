#include "../../../../../../linux/init/venc/venc_init.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../inc/drv_venc_dev_resource.h"
#include "cam_os_wrapper.h"
#include "drv_clock.h"

#define VENC_FILE_NAME "drv_venc_dev_resource_dts.c"

#define VENC_CLK_RATE_STEP 16000000

#define VENC_BANK_VEN0 0xfd34c800
#define VENC_BANK_VEN1 0xfd34cc00
#define VENC_BANK_AV1  0xfd34d000
#define VENC_BANK_AVC  0xfd34d200
#define VENC_BANK_HEVC 0xfd34d300

static int _DrvVencClkMsDisable(ST_DrvVencEnv *pstDrvVencEnv)
{
    int   i;
    void *pstClocksSource;

    for (i = 0; i < pstDrvVencEnv->u8MaxClockNum; i++)
    {
        pstClocksSource = pstDrvVencEnv->pstClocksSource[i];
        if (pstClocksSource == NULL)
        {
            VenLogE("invalid clk[%d] handle!\n", i);
            return -1;
        }
        sstar_clk_disable_unprepare(pstClocksSource);
    }
    return 0;
}

static int _DrvVencClkMsEnable(ST_DrvVencEnv *pstDrvVencEnv)
{
    int   i;
    void *pstClocksSource;

    for (i = 0; i < pstDrvVencEnv->u8MaxClockNum; i++)
    {
        pstClocksSource = pstDrvVencEnv->pstClocksSource[i];
        if (pstClocksSource == NULL)
        {
            VenLogE("invalid clk[%d] handle!\n", i);
            return -1;
        }
        sstar_clk_prepare_enable(pstClocksSource);
    }
    return 0;
}

static int _DrvCheckCLkIsPll(ST_DrvVencEnv *pstDrvVencEnv)
{
    u16 i;

    for (i = 0; i < pstDrvVencEnv->u8MaxClockNum; i++)
    {
        if (pstDrvVencEnv->u8PllUsed[i])
        {
            VenLogW("pll CLK_TYPE:%d  = %d \n", i, pstDrvVencEnv->u32CurClockRate[i]);
        }
    }
    return 0;
}

static void _DrvVencAddClockRate(ST_DrvVencEnv *pstDrvVencEnv, uint8 u8ClkIdx, uint32 u32ClkRate)
{
    int i;

    if (DrvVencDevResourceClkSpecialDisable(u8ClkIdx, u32ClkRate))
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

int _DrvVencClkOn(ST_DrvVencEnv *pstDrvVencEnv, int s32On)
{
    if (!s32On)
    {
        if (pstDrvVencEnv->u8ClkEanble)
        {
            _DrvVencClkMsDisable(pstDrvVencEnv);
            pstDrvVencEnv->u8ClkEanble = 0;
        }
    }
    else if (pstDrvVencEnv->u8ClkEanble != 1)
    {
        _DrvVencClkMsEnable(pstDrvVencEnv);
        _DrvCheckCLkIsPll(pstDrvVencEnv);
        pstDrvVencEnv->u8ClkEanble = 1;
    }
    return 0;
}

int _DrvVencClkSet(ST_DrvVencEnv *pstDrvVencEnv, uint32 u32ClockIdx, uint32 u32ClkRate)
{
    uint32 u32TargetClkRate;
    void * pstClockSource = pstDrvVencEnv->pstClocksSource[u32ClockIdx];
    void * pstParent;

    if (pstClockSource == NULL)
    {
        VenLogE("dts clk[%d] ptr == NULL\n", u32ClockIdx);
        return -1;
    }
    u32TargetClkRate = _DrvVencClkRate(pstDrvVencEnv, u32ClockIdx, u32ClkRate);
    if (DrvVencDevResourceClkVenPll(pstDrvVencEnv, u32ClockIdx, u32TargetClkRate))
    {
        pstParent = sstar_clk_get_parent_by_index(pstClockSource, 0);
        sstar_clk_set_parent(pstClockSource, pstParent);
        sstar_clk_set_rate(pstParent, u32TargetClkRate);
        pstDrvVencEnv->u32CurClockRate[u32ClockIdx] = u32TargetClkRate;
        pstDrvVencEnv->u8PllUsed[u32ClockIdx]       = 1;
    }
    else
    {
        sstar_clk_set_rate(pstClockSource, u32TargetClkRate);
        pstDrvVencEnv->u32CurClockRate[u32ClockIdx] = u32TargetClkRate;
        pstDrvVencEnv->u8PllUsed[u32ClockIdx]       = 0;
    }
    return 0;
}

int _DrvVencResourceInit(ST_DrvVencPlatformDev *pstPlatformDevice, ST_DrvVencEnv *pstDrvVencEnv, uint8 u8DevId)
{
    int   i, j, k;
    void *pstParent;
    u32   u32ClockRateMax = DRV_VENC_CLKGEN_MAX;
    u32   u32PreClockRate = 0, u32ClockRate;

    pstDrvVencEnv->u8IrqNum = DrvVencCamOfIrqToResource(pstPlatformDevice, u8DevId, NULL);
    for (i = 0; i < pstDrvVencEnv->u8MaxClockNum; i++)
    {
        void *pClk = sstar_clk_get(pstPlatformDevice, i);

        pstDrvVencEnv->pstClocksSource[i] = pClk;
        if (pClk == NULL)
        {
            VenLogE("[%s %d] dev[%d] get clk[%d] fail\n", VENC_FILE_NAME, 180, u8DevId, i);
            return -1;
        }
        pstDrvVencEnv->u32MaxClockRate[i] = pstDrvVencEnv->u32MaxOdClkRate[i];
        j                                 = 0;
        if (pstDrvVencEnv->u8PllSupport[i])
        {
            pstParent = sstar_clk_get_parent_by_index(pClk, 0);
            if (pstParent == NULL)
            {
                VenLogE("[%s %d] dev[%d] get clk[%d] fail\n", VENC_FILE_NAME, 194, u8DevId, i);
                return -1;
            }
            k = 0;
            do
            {
                u32ClockRate = sstar_clk_round_rate(pstParent, u32ClockRateMax);
                if (u32PreClockRate != u32ClockRate)
                {
                    pstDrvVencEnv->u32PllClockRateList[i][k++] = u32ClockRate;
                    _DrvVencAddClockRate(pstDrvVencEnv, i, u32ClockRate);
                    u32PreClockRate = u32ClockRate;
                }
                u32ClockRateMax -= VENC_CLK_RATE_STEP;
            } while (u32ClockRateMax != 0);
            pstDrvVencEnv->u8PllClockNum[i] = k;
            j                               = 1;
        }
        for (; j < sstar_clk_get_num_parents(pstDrvVencEnv->pstClocksSource[i]); j++)
        {
            _DrvVencAddClockRate(pstDrvVencEnv, i, sstar_clk_get_rate(sstar_clk_get_parent_by_index(pstDrvVencEnv->pstClocksSource[i], j)));
        }
        for (k = 0; k < pstDrvVencEnv->u8DfsClockNum[i]; k++)
        {
            _DrvVencAddClockRate(pstDrvVencEnv, i, pstDrvVencEnv->u32DfsClockRateList[i][k]);
        }
        sstar_clk_set_max_rate(pstDrvVencEnv->pstClocksSource[i], pstDrvVencEnv->u32MaxClockRate[i]);
        DrvVencDevResourceClkSet(pstDrvVencEnv, i, pstDrvVencEnv->u32CurClockRate[i]);
    }
    pstDrvVencEnv->pRegBankAddr[0] = (void *)VENC_BANK_VEN0;
    pstDrvVencEnv->pRegBankAddr[1] = (void *)VENC_BANK_VEN1;
    pstDrvVencEnv->pRegBankAddr[2] = (void *)VENC_BANK_AV1;
    pstDrvVencEnv->pRegBankAddr[3] = (void *)VENC_BANK_AVC;
    pstDrvVencEnv->pRegBankAddr[4] = (void *)VENC_BANK_HEVC;
    return 0;
}

int _DrvVencResourceDeInit(ST_DrvVencEnv *pstDrvVencEnv)
{
    int   i;
    void *pstClocksSource;

    for (i = 0; i < pstDrvVencEnv->u8MaxClockNum; i++)
    {
        pstClocksSource = pstDrvVencEnv->pstClocksSource[i];
        if (pstClocksSource == NULL)
        {
            VenLogE("invalid clk[%d] handle!\n", i);
            return -1;
        }
        sstar_clk_put(pstClocksSource);
    }
    CamOsMemset(pstDrvVencEnv, 0, sizeof(ST_DrvVencEnv));
    return 0;
}

int _DrvVencRequestIrq(ST_DrvVencEnv *pstDrvVencEnv, void *pfuncIrq, void *pstDrvVencDev)
{
    if (CamOsIrqRequest(pstDrvVencEnv->u8IrqNum, pfuncIrq, "venc50_isr", pstDrvVencDev) != CAM_OS_OK)
    {
        VenLogE("[%s %d] requst irq %d fail\n", VENC_FILE_NAME, 278, pstDrvVencEnv->u8IrqNum);
        return -1;
    }
    return 0;
}

int _DrvVencFreeIrq(ST_DrvVencEnv *pstDrvVencEnv, void *pstDrvVencDev)
{
    if (pstDrvVencEnv->u8IrqNum)
    {
        CamOsIrqFree(pstDrvVencEnv->u8IrqNum, pstDrvVencDev);
    }
    return 0;
}
