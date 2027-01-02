#include "cam_os_wrapper.h"
#include "drv_clock.h"
#include "drv_ive_st.h"
#include "iford/hal_ive_reg.h"
#include "iford/hal_ive.h"
#include "hal_ive_common.h"
#include "drv_ive_datatype.h"
#include "drv_ive_clk.h"
#include "drv_ive_sys.h"

#define IVE_CLK_OVERDRIVE_RATE 288000000

extern ive_dev_data *dev_data;


void DrvSysIveAxiGet(CamProcSeqFile_t *m, void *v)
{
    CamProcSeqPrintf(m, "r/w burst=0x%x/0x%x, r/w out=0x%x/0x%x\n", g_u32BurstOutstanding & 0xff, (g_u32BurstOutstanding >> 8) & 0xff,
                     (g_u32BurstOutstanding >> 16) & 0xff, g_u32BurstOutstanding >> 24);
}

void DrvSysIveAxiSet(char *u8Buf, int nLen, void *v)
{
    u32 u32RBurst;
    u32 u32WBurst;
    u32 u32ROut;
    u32 u32WOut;

    u32RBurst = 0;
    u32WBurst = 0;
    u32ROut = 0;
    u32WOut = 0;
    if ((CamOsSscanf(u8Buf,"%u %u %u %u",&u32RBurst,&u32WBurst,&u32ROut,&u32WOut) & 0xff) >= 4)
    {
        g_u32BurstOutstanding = (u32RBurst & 0xff) | (u32WBurst & 0xff) << 8 | (u32ROut & 0xff) << 0x10 | u32WOut << 0x18;
    }
    else
        CamOsPrintf("[%s, %s] usage: echo r_burst w_burst r_out w_out > ive_axi\n", "(3)", __FUNCTION__);
}

void DrvSysIveClkGet(CamProcSeqFile_t *m, void *v)
{
    MI_BOOL bVar1;
    u32 uVar2;
    void *pvVar3;
    char *pcVar4;
    u32 uVar5;
    u32 v1;
    u32 v2;
    int iVar6;
    u8 u8DfsNum;
    u8 u8DfsDen;

    if (dev_data->pvClk == NULL)
    {
        CamOsPrintf("[%s, %s] empty clk ptr\n","(3)","DrvSysIveClkGet");
    }
    else
    {
        uVar2 = sstar_clk_get_num_parents(dev_data->pvClk);
        if ((uVar2 & 0xff) == 0)
        {
            CamOsPrintf("[%s, %s] err clk num(%d).\n","(3)","DrvSysIveClkGet",0);
        }
        else
        {
            bVar1 = 0;
            u8DfsNum = 0;
            u8DfsDen = 0;
            CamProcSeqPrintf(m,"\n---------- IVE clock -----------\n");
            for (iVar6 = 0; iVar6 < (int)(uVar2 & 0xff); iVar6 = iVar6 + 1)
            {
                pvVar3 = sstar_clk_get_parent_by_index(dev_data->pvClk,(u16)iVar6);
                uVar5 = sstar_clk_get_rate(pvVar3);
                if (dev_data->u32ClkRate == uVar5)
                {
                    bVar1 = 1;
                    if (dev_data->u32ClkRate < 0x16e36001)
                    {
                        pcVar4 = "%9u <--\n";
                    }
                    else
                        pcVar4 = "%9u od <--\n";
                    CamProcSeqPrintf(m,pcVar4, uVar5);
                }
                else
                {
                    if (uVar5 < 0x16e36001)
                    {
                        pcVar4 = "%9u\n";
                    }
                    else
                        pcVar4 = "%9u od\n";
                    CamProcSeqPrintf(m,pcVar4,uVar5);
                }
            }
            if (!bVar1)
            {
                if (dev_data->u32ClkRate < 0x16e36001)
                {
                    pcVar4 = "%9u <-- *\n";
                }
                else
                    pcVar4 = "%9u od <-- *\n";
                CamProcSeqPrintf(m,pcVar4, dev_data->u32ClkRate);
            }
            sstar_clk_get_dfs_config(dev_data->pvClk,&u8DfsNum,&u8DfsDen);
            v2 = (u32)u8DfsDen;
            v1 = (u32)u8DfsNum;
            uVar5 = dev_data->u32ClkRate;
            pvVar3 = sstar_clk_get_parent(dev_data->pvClk);
            uVar2 = sstar_clk_get_rate(pvVar3);
            CamProcSeqPrintf(m,"Current CLK: %u dfs(%d/%d, src=%u)\n",uVar5,v1,v2,uVar2);
        }
    }
    return;
}

void DrvSysIveClkSet(char *u8Buf, int nLen, void *v)
{
    int iVar1;
    u32 v3;
    char *p0;
    u32 u32SetClkRate;

    u32SetClkRate = 0;
    if ((u8Buf == NULL) || (iVar1 = CamOsSscanf(u8Buf,"%u",(u32)&u32SetClkRate), iVar1 < 1))
    {
        CamOsPrintf("[%s, %s] usage: echo clk_rate > ive_clk\n","(3)","DrvSysIveClkSet");
        goto LAB_6000334a;
    }
    CamOsMutexLock(&dev_data->mutex);
    iVar1 = CamOsAtomicRead(&dev_data->bClkEnable);
    if (iVar1 == 1)
    {
        p0 = "[%s, %s] clk had been enabled, can\'t change rate.\n";
    LAB_600033ba:
        CamOsPrintf(p0,"(3)","DrvSysIveClkSet");
    }
    else
    {
        v3 = drv_ive_clock_round_rate(dev_data,u32SetClkRate);
        if (v3 == 0)
        {
            CamOsPrintf("[%s, %s] can\'t set clk rate=%d\n","(3)","DrvSysIveClkSet",u32SetClkRate);
        }
        else
        {
            dev_data->u32ClkRate = v3;
            CamOsPrintf("[%s, %s] set rate=%d, final round rate=%d\n","(4)","DrvSysIveClkSet", u32SetClkRate,v3);
            if (383999999 < v3)
                CamOsPrintf("[%s, %s] set od clk, be sure core voltage is correct.\n","(4)", "DrvSysIveClkSet");
            iVar1 = drv_ive_clock_set_rate(dev_data);
            if (iVar1 != 0)
            {
                p0 = "[%s, %s] can\'t set rate\n";
                goto LAB_600033ba;
            }
        }
    }
    CamOsMutexUnlock(&dev_data->mutex);
    LAB_6000334a:;
}
