#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "drv_ive_st.h"
#include "ifado/hal_ive_reg.h"
#include "ifado/hal_ive.h"
#include "hal_ive_common.h"
#include "drv_ive_datatype.h"
#include "drv_ive_clk.h"
#include "drv_ive_sys.h"

#define IVE_CLK_OVERDRIVE_RATE 288000000

extern ive_dev_data *dev_data;

u32 g_u32BurstOutstanding;

void DrvSysIveAxiGet(CamProcSeqFile_t *m, void *v)
{
    CamProcSeqPrintf(m, "r_burst=0x%x, w_burst=0x%x, r_out=0x%x, w_out=0x%x\n", g_u32BurstOutstanding & 0xff, (g_u32BurstOutstanding >> 8) & 0xff,
                     (g_u32BurstOutstanding >> 16) & 0xff, g_u32BurstOutstanding >> 24);
}

void DrvSysIveAxiSet(char *u8Buf, int nLen, void *v)
{
    u32 u32RBurst = 0;
    u32 u32WBurst = 0;
    u32 u32ROut   = 0;
    u32 u32WOut   = 0;
    u8  u8Num;

    u8Num = CamOsSscanf(u8Buf, "%u %u %u %u", &u32RBurst, &u32WBurst, &u32ROut, &u32WOut);
    if (u8Num < 4)
    {
        IVE_MSG(IVE_MSG_ERR, "usage: echo r_burst w_burst r_out w_out > ive_axi\n");
        return;
    }
    g_u32BurstOutstanding = (u32RBurst & 0xff) | ((u32WBurst & 0xff) << 8) | ((u32ROut & 0xff) << 16) | (u32WOut << 24);
}

void DrvSysIveClkGet(CamProcSeqFile_t *m, void *v)
{
    void *pvParent;
    u32   u32Rate;
    int   i;
    u8    u8ParentNum;

    if (!dev_data->pvClk)
    {
        IVE_MSG(IVE_MSG_ERR, "empty clk in device data\n");
        return;
    }

    u8ParentNum = sstar_clk_get_num_parents(dev_data->pvClk);
    if (!u8ParentNum)
    {
        IVE_MSG(IVE_MSG_ERR, "err clk number(%d).\n", u8ParentNum);
        return;
    }

    CamProcSeqPrintf(m, "\n---------- IVE clock -----------\n");
    for (i = 0; i < u8ParentNum; i++)
    {
        pvParent = sstar_clk_get_parent_by_index(dev_data->pvClk, i);
        u32Rate  = sstar_clk_get_rate(pvParent);
        if (dev_data->u32ClkRate == u32Rate)
        {
            if (u32Rate > IVE_CLK_OVERDRIVE_RATE)
            {
                CamProcSeqPrintf(m, "%u od <--\n", u32Rate);
            }
            else
            {
                CamProcSeqPrintf(m, "%u <--\n", u32Rate);
            }
        }
        else
        {
            if (u32Rate > IVE_CLK_OVERDRIVE_RATE)
            {
                CamProcSeqPrintf(m, "%u od\n", u32Rate);
            }
            else
            {
                CamProcSeqPrintf(m, "%u\n", u32Rate);
            }
        }
    }
}

void DrvSysIveClkSet(char *u8Buf, int nLen, void *v)
{
    void *pvParent;
    u32   u32TargetRate = 0;
    u32   u32Rate;
    int   i;
    u8    u8Num = 0;

    if (!u8Buf || !(u8Num = CamOsSscanf(u8Buf, "%u", &u32TargetRate)))
    {
        IVE_MSG(IVE_MSG_ERR, "usage: echo clk_rate > ive_clk. %p, %d, %d\n", u8Buf, u8Num, u32TargetRate);
        return;
    }

    CamOsMutexLock(&dev_data->mutex);
    if (CamOsAtomicRead(&dev_data->bClkEnable) == 1)
    {
        IVE_MSG(IVE_MSG_ERR, "clock had been enabled, can't change rate.\n");
        goto EXIT;
    }

    u8Num = sstar_clk_get_num_parents(dev_data->pvClk);
    if (!u8Num)
    {
        IVE_MSG(IVE_MSG_ERR, "err clk number(%d).\n", u8Num);
        goto EXIT;
    }

    for (i = 0; i < u8Num; i++)
    {
        pvParent = sstar_clk_get_parent_by_index(dev_data->pvClk, i);
        u32Rate  = sstar_clk_get_rate(pvParent);
        if (u32Rate == u32TargetRate)
        {
            if (u32Rate > IVE_CLK_OVERDRIVE_RATE)
            {
                IVE_MSG(IVE_MSG_WRN, "set od clk(%u), be sure core voltage is correct.\n", u32Rate);
            }
            dev_data->u32ClkRate = u32TargetRate;
            break;
        }
    }

    if (i == u8Num)
    {
        IVE_MSG(IVE_MSG_ERR, "err clk_rete(%u).\n", u32TargetRate);
    }

EXIT:
    CamOsMutexUnlock(&dev_data->mutex);
}
