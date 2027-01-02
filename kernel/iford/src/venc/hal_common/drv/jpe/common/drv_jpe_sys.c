#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../sstar_v3/inc/drv_jpe_dev.h"
#include "cam_os_wrapper.h"
#include "drv_clock.h"

void MI_VENC_Wrapper_ShowJpeClock(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    JpeDev_t *pJVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    void *pvVar5;
    u32 *puVar6;
    u32 uVar7;
    u8 u8DfsNum;
    u8 u8DfsDen;

    uVar3 = 0;
    u8DfsNum = 0;
    u8DfsDen = 0;
    pJVar1 = DrvJpeGetDeviceHandle(0);
    if (pJVar1 == NULL)
    {
        VenLogE("invalid device Id %d\n",0);
    }
    else
    {
        pvVar5 = pJVar1->pClock;
        if (pvVar5 == NULL)
        {
            VenLogE("venclk= NULL\n");
        }
        else
        {
            (*pFunc)(pHandle,"-------Device %d---------\n",0);
            CamOsMutexLock(&pJVar1->stStreamMutex);
            puVar6 = pJVar1->u32TotalClock;
            for (; uVar3 < pJVar1->u32TotalClockNum; uVar3 = uVar3 + 1)
            {
                uVar2 = *puVar6;
                if (1 < uVar2)
                {
                    if (pJVar1->u32ClockRate == uVar2)
                    {
                        (*pFunc)(pHandle," %d%s\n",pJVar1->u32ClockRate," <--");
                    }
                    else
                        (*pFunc)(pHandle," %d\n",uVar2);
                }
                puVar6 = puVar6 + 1;
            }
            sstar_clk_get_dfs_config(pvVar5,&u8DfsNum,&u8DfsDen);
            uVar3 = sstar_clk_get_rate(pvVar5);
            uVar4 = (u32)u8DfsNum;
            uVar7 = (u32)u8DfsDen;
            pvVar5 = sstar_clk_get_parent(pvVar5);
            uVar2 = sstar_clk_get_rate(pvVar5);
            (*pFunc)(pHandle,"Current CLK: %d  (dfs=%u/%u, source=%d)\n",uVar3,uVar4,uVar7,uVar2);
            CamOsMutexUnlock(&pJVar1->stStreamMutex);
        }
    }
}

void MI_VENC_Wrapper_SetJpeClock(uint32 u32DevId, uint32 u32Rate)
{
    JpeDev_t *pstJpeDev;

    pstJpeDev = DrvJpeGetDeviceHandle(u32DevId);
    if (pstJpeDev == NULL)
    {
        VenLogE("invalid device Id %d\n",u32DevId);
        return;
    }
    if (pstJpeDev->pClock == NULL)
    {
        VenLogE("venclk= NULL\n");
        return;
    }
    CamOsMutexLock(&pstJpeDev->stStreamMutex);
    if (u32Rate == 0)
        u32Rate = 1;
    DrvJpeSetSStarClkRate(pstJpeDev,u32Rate);
    CamOsMutexUnlock(&pstJpeDev->stStreamMutex);
}
