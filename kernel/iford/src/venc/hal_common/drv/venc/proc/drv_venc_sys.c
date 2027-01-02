#include "../../pub/mi_venc_wrapper.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../inc/drv_venc_dev.h"
#include "cam_os_wrapper.h"
#include "drv_clock.h"

#define VENC_FILE_NAME "drv_venc_sys.c"

#define VENC_DEV_NUM 1

static int32 _DrvVcodecSysClockGet(PROC_PRINT pFunc, void *pHandle, uint32 u32ClkIdx)
{
    uint32         u32DevId      = 0;
    ST_DrvVencDev *pstDrvVencDev = DrvVenc50GetDev(u32DevId);
    ST_DrvVencEnv *pstDrvVencEnv = &pstDrvVencDev->stDrvVencEnv;
    int            s32Rate, s32DevClkRate;
    uint8          u8ClkNum, u8TotalNum;
    uint8          u8DfsNum = 0, u8DfsDen = 0;
    uint32 *       pu32TotalRateList;
    void *         pstClock;
    pFunc(pHandle, "\n-------VENC Device [0]---------\n");
    s32DevClkRate     = pstDrvVencEnv->u32CurClockRate[u32ClkIdx];
    u8TotalNum        = pstDrvVencEnv->u8TotalClockNum[u32ClkIdx];
    pu32TotalRateList = pstDrvVencEnv->u32TotalClockRateList[u32ClkIdx];
    pstClock          = pstDrvVencEnv->pstClocksSource[u32ClkIdx];
    for (u8ClkNum = 0; u8ClkNum < u8TotalNum; u8ClkNum++)
    {
        const char *u8PllMark[2] = {"", " pll"};
        const char *u8OdMark[2]  = {"", " od"};
        const char *u8SelMark[2] = {"", " <--"};
        uint8       u8PllIdx, u8OdIdx, u8SelIdx;
        s32Rate = pu32TotalRateList[u8ClkNum];
        if (s32Rate <= 1)
            continue;
        u8PllIdx = DrvVencDevResourceClkVenPll(pstDrvVencEnv, u32ClkIdx, s32Rate) ? 1 : 0;
        if (s32Rate > pstDrvVencEnv->u32MaxNodClkRate[u32ClkIdx])
            continue;
        u8OdIdx  = 0;
        u8SelIdx = s32DevClkRate == s32Rate ? 1 : 0;
        pFunc(pHandle, " %d%s%s%s\n", s32Rate, u8PllMark[u8PllIdx], u8OdMark[u8OdIdx], u8SelMark[u8SelIdx]);
    }
    sstar_clk_get_dfs_config(pstClock, &u8DfsNum, &u8DfsDen);
    pFunc(pHandle, "Current CLK: %d  (dfs=%u/%u, source=%d)\n", sstar_clk_get_rate(pstClock) / 100000 * 100000, u8DfsNum, u8DfsDen, sstar_clk_get_rate(sstar_clk_get_parent(pstClock)));
    return 0;
}

static int32 _DrvVcodecSysClockSet(uint32 u32DevId, uint32 u32ClkRate, uint32 u32ClkIdx)
{
    ST_DrvVencDev *pstDrvVencDev = DrvVenc50GetDev(u32DevId);
    ST_DrvVencEnv *pstDrvVencEnv = &pstDrvVencDev->stDrvVencEnv;

    if (pstDrvVencDev->u8UserCnt)
    {
        VenLogE("%s %d. clock is in use!\n", VENC_FILE_NAME, 0x59);
        return -1;
    }
    if (u32DevId >= VENC_DEV_NUM)
    {
        VenLogE("[%s:%d]u32DevId=%d is over max num(0x%x).\n", VENC_FILE_NAME, 0x5f, u32DevId, VENC_DEV_NUM);
        return -1;
    }
    if (u32ClkRate < 1)
    {
        u32ClkRate = 1;
    }
    if (DrvVencDevResourceClkSet(pstDrvVencEnv, u32ClkIdx, u32ClkRate) != 0)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 0x68, u32DevId);
        return u32DevId;
    }
    return 0;
}

void MI_VENC_Wrapper_Venc50ProcShowVcoreClk(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    _DrvVcodecSysClockGet(pFunc, pHandle, 0);
}

void MI_VENC_Wrapper_Venc50ProcWriteVcoreClk(uint32 u32DevId, uint32 u32ClkRate)
{
    _DrvVcodecSysClockSet(u32DevId,u32ClkRate,0);
    _DrvVcodecSysClockSet(u32DevId,u32ClkRate,2);
    _DrvVcodecSysClockSet(u32DevId,u32ClkRate,3);
}

void MI_VENC_Wrapper_Venc50ProcShowRiscvClk(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    _DrvVcodecSysClockGet(pFunc,pHandle,1);
}

void MI_VENC_Wrapper_Venc50ProcWriteRiscvClk(uint32 u32DevId, uint32 u32ClkRate)
{
    _DrvVcodecSysClockSet(u32DevId,u32ClkRate,1);
}
