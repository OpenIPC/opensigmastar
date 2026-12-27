#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "drv_ive_clk.h"
#include "drv_ive_datatype.h"
#include "drv_ive_sys.h"
#include "hal_ive_common.h"
#include "ive_macros.h"

#define IVE_CLK_RATE_OVERDRIVE 480000000

extern DRV_IVE_DEV_DATA *gp_devData;

void DRV_IVE_SYS_AxiGet(CamProcSeqFile_t *m, void *v)
{
    CamProcSeqPrintf(m, "r/w burst=0x%x/0x%x, r/w out=0x%x/0x%x\n", g_u32BurstOutstanding & 0xff, (g_u32BurstOutstanding >> 8) & 0xff,
                     (g_u32BurstOutstanding >> 16) & 0xff, (g_u32BurstOutstanding >> 24) & 0xff);
}

void DRV_IVE_SYS_AxiSet(char *u8Buf, int nLen, void *v)
{
    u8  u8ScanRet;
    u32 u32RBurst = 0, u32WBurst = 0, u32ROut = 0, u32WOut = 0;

    u8ScanRet = CamOsSscanf(u8Buf, "%u %u %u %u", &u32RBurst, &u32WBurst, &u32ROut, &u32WOut);
    if (u8ScanRet >= 4)
    {
        g_u32BurstOutstanding = (u32RBurst & 0xff) | ((u32WBurst & 0xff) << 8) | ((u32ROut & 0xff) << 16) | ((u32WOut & 0xff) << 24);
    }
    else
    {
        IVE_MSG(IVE_MSG_ERR, "usage: echo r_burst w_burst r_out w_out > ive_axi\n");
    }
}

void DRV_IVE_SYS_ClkGet(CamProcSeqFile_t *m, void *v)
{
    if (gp_devData->pvClk)
    {
        int i;
        u8  u8ParentNum;

        u8ParentNum = drv_clk_get_num_parents(gp_devData->pvClk);
        if (u8ParentNum)
        {
            void *pstClkParent;
            u32   u32TempClkRate;
            u8    bIsParentClk = FALSE;
            u8    u8DfsNum = 0, u8DfsDen = 0;

            CamProcSeqPrintf(m, "\n---------- IVE clock -----------\n");
            for (i = 0; i < u8ParentNum; i++)
            {
                pstClkParent   = drv_clk_get_parent_by_index(gp_devData->pvClk, i);
                u32TempClkRate = drv_clk_get_rate(pstClkParent);
                if (u32TempClkRate <= 1)
                {
                    continue;
                }

                if (gp_devData->u32ClkRate == u32TempClkRate)
                {
                    if (gp_devData->u32ClkRate > IVE_CLK_RATE_OVERDRIVE)
                    {
                        CamProcSeqPrintf(m, "%9u od <--\n", gp_devData->u32ClkRate);
                    }
                    else
                    {
                        CamProcSeqPrintf(m, "%9u <--\n", gp_devData->u32ClkRate);
                    }
                    bIsParentClk = TRUE;
                }
                else
                {
                    if (u32TempClkRate > IVE_CLK_RATE_OVERDRIVE)
                    {
                        CamProcSeqPrintf(m, "%9u od\n", u32TempClkRate);
                    }
                    else
                    {
                        CamProcSeqPrintf(m, "%9u\n", u32TempClkRate);
                    }
                }
            }

            if (!bIsParentClk)
            {
                if (gp_devData->u32ClkRate > IVE_CLK_RATE_OVERDRIVE)
                {
                    CamProcSeqPrintf(m, "%9u od <-- *\n", gp_devData->u32ClkRate);
                }
                else
                {
                    CamProcSeqPrintf(m, "%9u <-- *\n", gp_devData->u32ClkRate);
                }
            }

            drv_clk_get_dfs_config(gp_devData->pvClk, &u8DfsNum, &u8DfsDen);
            CamProcSeqPrintf(m, "Current CLK: %u dfs(%d/%d, src=%u)\n", gp_devData->u32ClkRate, u8DfsNum, u8DfsDen,
                             drv_clk_get_rate(drv_clk_get_parent(gp_devData->pvClk)));
        }
        else
        {
            IVE_MSG(IVE_MSG_ERR, "err clk num(%d).\n", u8ParentNum);
        }
    }
    else
    {
        IVE_MSG(IVE_MSG_ERR, "empty clk ptr\n");
    }
}

void DRV_IVE_SYS_ClkSet(char *u8Buf, int nLen, void *v)
{
    u32 u32SetClkRate = 0;

    if (!u8Buf || CamOsSscanf(u8Buf, "%u", &u32SetClkRate) <= 0)
    {
        IVE_MSG(IVE_MSG_ERR, "usage: echo clk_rate > ive_clk\n");
        return;
    }

    CamOsMutexLock(&gp_devData->mutex);
    if (CamOsAtomicRead(&gp_devData->bClkEnable) != 1)
    {
        u32 u32RoundClkRate = DRV_IVE_CLK_RoundRate(gp_devData, u32SetClkRate);

        if (u32RoundClkRate)
        {
            gp_devData->u32ClkRate = u32RoundClkRate;
            IVE_MSG(IVE_MSG_WRN, "set rate=%d, final round rate=%d\n", u32SetClkRate, u32RoundClkRate);
            if (u32RoundClkRate >= IVE_CLK_RATE_OVERDRIVE)
            {
                IVE_MSG(IVE_MSG_WRN, "set od clk rate=%d, be sure core voltage is correct.\n", u32SetClkRate);
            }

            if (DRV_IVE_CLK_SetRate(gp_devData))
            {
                IVE_MSG(IVE_MSG_ERR, "can't set rate\n");
            }
        }
        else
        {
            IVE_MSG(IVE_MSG_ERR, "can't set clk rate=%d\n", u32SetClkRate);
        }
    }
    else
    {
        IVE_MSG(IVE_MSG_ERR, "clk had been enabled, can't change rate.\n");
    }
    CamOsMutexUnlock(&gp_devData->mutex);
}
