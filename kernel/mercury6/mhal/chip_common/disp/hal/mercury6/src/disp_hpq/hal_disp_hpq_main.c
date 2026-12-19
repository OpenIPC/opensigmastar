#define MHAL_PQ_C

#include "../../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../../../pub/disp_debug.h"
#include "../../inc/hal_disp_util.h"
#include "inc/pq/drv_scl_pq_define.h"

#ifndef KERN_WARNING
#define KERN_WARNING "\0014"
#endif

#define DispPqBinPrintf(_fmt, _args...) CamOsPrintf(KERN_WARNING _fmt, ##_args)

#define SC_FILTER_SRAM_ICC_CRD 0x0B
#define SC_FILTER_SRAM_IHC_CRD 0x0C

#define REG_VIP_ACE2_BASE  0x116900
#define REG_VIP_ACE2_78_L  (REG_VIP_ACE2_BASE + 0xF0)
#define REG_VIP_ACE2_79_L  (REG_VIP_ACE2_BASE + 0xF2)
#define REG_VIP_ACE2_7A_L  (REG_VIP_ACE2_BASE + 0xF4)
#define REG_VIP_ACE2_7C_L  (REG_VIP_ACE2_BASE + 0xF8)
#define REG_VIP_ACE2_7D_L  (REG_VIP_ACE2_BASE + 0xFA)
#define REG_VIP_ACE2_7E_L  (REG_VIP_ACE2_BASE + 0xFC)


#define MApi_XC_W2BYTEMSK(u32Reg, u16Val, u16mask) W2BYTEMSK(u32Reg, u16Val, u16mask)

long unsigned int PQ_RIU_BASE;

void Hal_PQ_init_riu_base(long unsigned int u32riu_base)
{
    PQ_RIU_BASE = u32riu_base;
}

void Hal_PQ_set_sourceidx(PQ_WIN ePQWin, short unsigned int u16Idx)
{
}

void Hal_PQ_set_yc_sram(unsigned char enID, unsigned char u8sramtype, void *pData)
{
}

void Hal_PQ_set_sram_color_index_table(PQ_WIN ePQWin, unsigned char u8sramtype, void *pData)
{
}

void Hal_PQ_set_sram_color_gain_snr_table(PQ_WIN ePQWin, unsigned char u8sramtype, void *pData)
{
}

void Hal_PQ_set_sram_color_gain_dnr_table(PQ_WIN ePQWin, unsigned char u8sramtype, void *pData)
{
}

#define ICC_H_SIZE 32
#define ICC_V_SIZE 32
void Hal_PQ_set_sram_icc_crd_table(PQ_WIN ePQWin, unsigned char u8sramtype, void *pData)
{
    short unsigned int i;
    short unsigned int u16Ramcode_L, u16Ramcode_H;
    short unsigned int u16Ramcode;
    long unsigned int u32Addr;
    long unsigned int u32BK18_78, u32BK18_79, u32BK18_7A;

    if (u8sramtype != SC_FILTER_SRAM_ICC_CRD)
    {
        DispPqBinPrintf("%s %d, Type(%d) is Not Correct\n", u8sramtype);
        return;
    }

    if (ePQWin == PQ_MAIN_WINDOW)
    {
        u32BK18_78 = REG_VIP_ACE2_78_L;
        u32BK18_79 = REG_VIP_ACE2_79_L;
        u32BK18_7A = REG_VIP_ACE2_7A_L;
    }
    else
    {
        DispPqBinPrintf("%s %d, PQWin(%d) is Not Correct\n", ePQWin);
        return;
    }

    u32Addr = (long unsigned int)pData;

    MApi_XC_W2BYTEMSK(u32BK18_78, BIT(0), BIT(0));

    for (i = 0; i < (ICC_H_SIZE * ICC_V_SIZE); i++)
    {
        u16Ramcode_L = *((unsigned char *)(u32Addr + (2 * i)));
        u16Ramcode_H = *((unsigned char *)(u32Addr + (2 * i + 1)));
        u16Ramcode   = ((u16Ramcode_H & 0x01) << 8) + u16Ramcode_L;

        MApi_XC_W2BYTEMSK(u32BK18_79, i, 0x03FF);
        MApi_XC_W2BYTEMSK(u32BK18_7A, (u16Ramcode & 0x1FF), 0x01FF);
        MApi_XC_W2BYTEMSK(u32BK18_7A, BIT(15), BIT(15));
    }

    MApi_XC_W2BYTEMSK(u32BK18_78, 0, BIT(0));
}

#define IHC_H_SIZE    33
#define IHC_V_SIZE    33
#define BUF_BYTE_SIZE (IHC_H_SIZE * IHC_V_SIZE)
#define MAX_SRAM_SIZE 0x124

#define SRAM1_IHC_COUNT 289
#define SRAM2_IHC_COUNT 272
#define SRAM3_IHC_COUNT 272
#define SRAM4_IHC_COUNT 256

#define SRAM1_IHC_OFFSET 0
#define SRAM2_IHC_OFFSET SRAM1_IHC_COUNT
#define SRAM3_IHC_OFFSET (SRAM2_IHC_OFFSET + SRAM2_IHC_COUNT)
#define SRAM4_IHC_OFFSET (SRAM3_IHC_OFFSET + SRAM3_IHC_COUNT)

#define SRAM_IHC_TOTAL_COUNT SRAM1_IHC_COUNT + SRAM2_IHC_COUNT + SRAM3_IHC_COUNT + SRAM4_IHC_COUNT

void _Hal_PQ_set_sram_ihc_crd_table(PQ_WIN ePQWin, short unsigned int *pBuf, unsigned char u8SRAM_Idx,
                                    short unsigned int u16Cnt)
{
    short unsigned int i;
    long unsigned int u32BK18_7C, u32BK18_7D, u32BK18_7E;

    if (u8SRAM_Idx > 3)
    {
        u8SRAM_Idx = 0;
    }

    if (ePQWin == PQ_MAIN_WINDOW)
    {
        u32BK18_7C = REG_VIP_ACE2_7C_L;
        u32BK18_7D = REG_VIP_ACE2_7D_L;
        u32BK18_7E = REG_VIP_ACE2_7E_L;
    }
    else
    {
        DispPqBinPrintf("%s %d, PQWin:%d is not correct\n", __FUNCTION__, 397, ePQWin);
        return;
    }

    MApi_XC_W2BYTEMSK(u32BK18_7C, BIT(0), BIT(0));
    MApi_XC_W2BYTEMSK(u32BK18_7C, u8SRAM_Idx << 1, BIT(2) | BIT(1));

    for (i = 0; i < u16Cnt; i++)
    {
        MApi_XC_W2BYTEMSK(u32BK18_7D, i, 0x01FF);
        MApi_XC_W2BYTEMSK(u32BK18_7E, pBuf[i], 0x01FF);

        MApi_XC_W2BYTEMSK(u32BK18_7E, BIT(15), BIT(15));
    }

    MApi_XC_W2BYTEMSK(u32BK18_7C, 0, BIT(0));
}

short unsigned int PQ_SRAM1_IHC[MAX_SRAM_SIZE];
short unsigned int PQ_SRAM2_IHC[MAX_SRAM_SIZE];
short unsigned int PQ_SRAM3_IHC[MAX_SRAM_SIZE];
short unsigned int PQ_SRAM4_IHC[MAX_SRAM_SIZE];

void Hal_PQ_set_sram_ihc_crd_table(PQ_WIN ePQWin, unsigned char u8sramtype, void *pData)
{
    short unsigned int *u32Addr = (short unsigned int *)pData;
    short unsigned int u16Index = 0;
    short unsigned int cont1 = 0, cont2 = 0, cont3 = 0, cont4 = 0;

    if (u8sramtype != SC_FILTER_SRAM_IHC_CRD)
    {
        DispPqBinPrintf("%s %d, Type(%d) is not correct\n", __FUNCTION__, 430, u8sramtype);
        return;
    }

    for (; u16Index < SRAM_IHC_TOTAL_COUNT; u16Index++)
    {
        if (u16Index < SRAM2_IHC_OFFSET)
        {
            PQ_SRAM1_IHC[cont1++] = u32Addr[u16Index];
        }
        else if (u16Index < SRAM3_IHC_OFFSET)
        {
            PQ_SRAM2_IHC[cont2++] = u32Addr[u16Index];
        }
        else if (u16Index < SRAM4_IHC_OFFSET)
        {
            PQ_SRAM3_IHC[cont3++] = u32Addr[u16Index];
        }
        else
        {
            PQ_SRAM4_IHC[cont4++] = u32Addr[u16Index];
        }
    }

    _Hal_PQ_set_sram_ihc_crd_table(ePQWin, &PQ_SRAM1_IHC[0], 0, SRAM1_IHC_COUNT);
    _Hal_PQ_set_sram_ihc_crd_table(ePQWin, &PQ_SRAM2_IHC[0], 1, SRAM2_IHC_COUNT);
    _Hal_PQ_set_sram_ihc_crd_table(ePQWin, &PQ_SRAM3_IHC[0], 2, SRAM3_IHC_COUNT);
    _Hal_PQ_set_sram_ihc_crd_table(ePQWin, &PQ_SRAM4_IHC[0], 3, SRAM4_IHC_COUNT);
}

short unsigned int Hal_PQ_get_sram_size(short unsigned int u16sramtype)
{
    short unsigned int u16ret = 0;
    return u16ret;
}
