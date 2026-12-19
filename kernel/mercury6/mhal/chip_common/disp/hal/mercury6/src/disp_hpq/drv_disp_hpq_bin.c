#define _DRV_PQ_BIN_C

#include "../../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../../../pub/disp_debug.h"
#include "../../inc/hal_disp_util.h"
#include "inc/pq/drv_scl_pq_define.h"
#include "inc/pq/drv_scl_pq.h"
#include "inc/pq/drv_disp_pq_bin.h"

#ifndef UNUSED
#define UNUSED(var) (void)((var) = (var))
#endif

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

#define DispPqBinPrintf(_fmt, _args...) CamOsPrintf(KERN_WARNING _fmt, ##_args)

#define PQ_BIN_DBG(x)
#define PQ_BIN_DBG_HEADER(x)
#define PQ_BIN_DUMP_DBG(x)
#define PQ_BIN_DUMP_FILTER_DBG(x)
#define PQ_BIN_XRULE_DBG(x)
#define PQ_BIN_GRULE_DBG(x)
#define PQ_TEXT_BIN_DBG_HEADER(x)
#define PQ_TEXT_BIN_DBG(x)
#define PQ_BIN_DBG_SRAMERROR(x)
#define PQ_BIN_PICTURE(x)

#define SCL_ASSERT(x)

#define BK_SCALER_BASE 0x110000

#define PQ_BIN_STD_MAIN 0
#define PQ_BIN_EXT_MAIN 5

#define PQ_TABTYPE_GENERAL             50
#define PQ_TABTYPE_COMB                51
#define PQ_TABTYPE_SCALER              52
#define PQ_TABTYPE_SRAM1               53
#define PQ_TABTYPE_SRAM2               54
#define PQ_TABTYPE_SRAM3               55
#define PQ_TABTYPE_SRAM4               56
#define PQ_TABTYPE_C_SRAM1             57
#define PQ_TABTYPE_C_SRAM2             58
#define PQ_TABTYPE_C_SRAM3             59
#define PQ_TABTYPE_C_SRAM4             60
#define PQ_TABTYPE_SRAM_COLOR_INDEX    61
#define PQ_TABTYPE_SRAM_COLOR_GAIN_SNR 62
#define PQ_TABTYPE_SRAM_COLOR_GAIN_DNR 63
#define PQ_TABTYPE_VIP_IHC_CRD_SRAM    64
#define PQ_TABTYPE_VIP_ICC_CRD_SRAM    65
#define PQ_TABTYPE_PICTURE_1           69
#define PQ_TABTYPE_PICTURE_2           70

#define FILTER_SRAM_SC1 0

#define SC_FILTER_Y_SRAM1               0x00
#define SC_FILTER_Y_SRAM2               0x01
#define SC_FILTER_Y_SRAM3               0x02
#define SC_FILTER_Y_SRAM4               0x03
#define SC_FILTER_C_SRAM1               0x04
#define SC_FILTER_C_SRAM2               0x05
#define SC_FILTER_C_SRAM3               0x06
#define SC_FILTER_C_SRAM4               0x07
#define SC_FILTER_SRAM_COLOR_INDEX      0x08
#define SC_FILTER_SRAM_COLOR_GAIN_SNR   0x09
#define SC_FILTER_SRAM_COLOR_GAIN_DNR   0x0A
#define SC_FILTER_SRAM_ICC_CRD          0x0B
#define SC_FILTER_SRAM_IHC_CRD          0x0C

#define PQ_REG_FUNC(u32Reg, u8Value, u8Mask) WBYTEMSK(u32Reg, u8Value, u8Mask)
#define PQ_REG_MLOAD_WRITE_CMD(u32Reg, u8Value, u8Mask)

#define MLOAD_MAX_CMD 30

extern void *pHpqCtx;

void Hal_PQ_set_yc_sram(unsigned char enID, unsigned char u8sramtype, void *pData);
void Hal_PQ_set_sram_color_index_table(PQ_WIN ePQWin, unsigned char u8sramtype, void *pData);
void Hal_PQ_set_sram_color_gain_snr_table(PQ_WIN ePQWin, unsigned char u8sramtype, void *pData);
void Hal_PQ_set_sram_color_gain_dnr_table(PQ_WIN ePQWin, unsigned char u8sramtype, void *pData);
void Hal_PQ_set_sram_icc_crd_table(PQ_WIN ePQWin, unsigned char u8sramtype, void *pData);
void Hal_PQ_set_sram_ihc_crd_table(PQ_WIN ePQWin, unsigned char u8sramtype, void *pData);

static short unsigned int _u16PQTabIdx[PQ_MAX_WINDOW][PQ_BIN_MAX_PNL][PQ_BIN_MAX_IP];
static unsigned char _gPQBinDisplayType[PQ_MAX_WINDOW];
static unsigned char _gPQBinPnlIdx[PQ_MAX_WINDOW];
static unsigned char _bMLoadEn = FALSE;

static long unsigned int _u32MLoadCmd[MLOAD_MAX_CMD];
static short unsigned int _u16MLoadMsk[MLOAD_MAX_CMD];
static short unsigned int _u16MLoadVal[MLOAD_MAX_CMD];
static short unsigned int _u16MLoadCmdCnt = 0;

static short unsigned int u16ICC_CRD_Table[PQ_MAX_WINDOW];
static short unsigned int u16IHC_CRD_Table[PQ_MAX_WINDOW];

static short unsigned int u16SRAM1Table[PQ_MAX_WINDOW];
static short unsigned int u16SRAM2Table[PQ_MAX_WINDOW];
static short unsigned int u16SRAM3Table[PQ_MAX_WINDOW];
static short unsigned int u16SRAM4Table[PQ_MAX_WINDOW];
static short unsigned int u16CSRAM1Table[PQ_MAX_WINDOW];
static short unsigned int u16CSRAM2Table[PQ_MAX_WINDOW];
static short unsigned int u16CSRAM3Table[PQ_MAX_WINDOW];
static short unsigned int u16CSRAM4Table[PQ_MAX_WINDOW];

void MDrv_PQBin_Clear_SRAM_Table_Index(void)
{
    unsigned char i;

    for (i = 0; i < PQ_MAX_WINDOW; i++)
    {
        u16ICC_CRD_Table[i] = 0xFFFF;
        u16IHC_CRD_Table[i] = 0xFFFF;
        u16SRAM1Table[i]    = 0xFFFF;
        u16SRAM2Table[i]    = 0xFFFF;
        u16SRAM3Table[i]    = 0xFFFF;
        u16SRAM4Table[i]    = 0xFFFF;
        u16CSRAM1Table[i]   = 0xFFFF;
        u16CSRAM2Table[i]   = 0xFFFF;
        u16CSRAM3Table[i]   = 0xFFFF;
        u16CSRAM4Table[i]   = 0xFFFF;
    }
}

PQ_WIN MDrv_PQBin_TransToPQWin(unsigned char u8BinID)
{
    PQ_WIN ePQWin;

    if (u8BinID == PQ_BIN_STD_MAIN || u8BinID == PQ_BIN_EXT_MAIN)
    {
        ePQWin = PQ_MAIN_WINDOW;
    }
    else
    {
        ePQWin = PQ_MAIN_WINDOW;
        DispPqBinPrintf("MDrv_PQBin_TransToPQWin: Error ID %d \n", u8BinID);
    }

    return ePQWin;
}

unsigned char MDrv_PQBin_GetByteData(void *pAddrVirt, long unsigned int *u32Offset)
{
    unsigned char u8ret = *((unsigned char *)pAddrVirt);
    *u32Offset = *u32Offset + 1;

    return u8ret;
}

short unsigned int MDrv_PQBin_Get2ByteData(void *pAddrVirt, long unsigned int *u32Offset)
{
    short unsigned int u16ret = (((short unsigned int) * ((unsigned char *)pAddrVirt + 0)) << 0)
                                | (((short unsigned int) * ((unsigned char *)pAddrVirt + 1)) << 8);

    *u32Offset = *u32Offset + 2;

    return u16ret;
}

long unsigned int MDrv_PQBin_Get4ByteData(void *pAddrVirt, long unsigned int *u32Offset)
{
    long unsigned int u32ret = (((long unsigned int) * ((unsigned char *)pAddrVirt + 0)) << 0)
                               | (((long unsigned int) * ((unsigned char *)pAddrVirt + 1)) << 8)
                               | (((long unsigned int) * ((unsigned char *)pAddrVirt + 2)) << 16)
                               | (((long unsigned int) * ((unsigned char *)pAddrVirt + 3)) << 24);

    *u32Offset = *u32Offset + 4;

    return u32ret;
}

void MDrv_PQBin_DumpGeneralRegTable(const MS_PQBin_IP_Table_Info *const pTabInfo)
{
    unsigned char u8Bank;
    unsigned char u8Addr;
    unsigned char u8Mask;
    unsigned char u8Value;
    short unsigned int i;
    long unsigned int u32Addr, u32Offset, u32RegAddr;

    PQ_BIN_DUMP_DBG(DispPqBinPrintf("tab: general\n"));
    if (pTabInfo->u16GroupIdx >= pTabInfo->u16GroupNum)
    {
        PQ_BIN_DUMP_DBG(DispPqBinPrintf("[PQBin]IP_Info error: General Reg Table\n"));
        return;
    }

    u32Addr = pTabInfo->u32TabOffset;
    for (i = 0; i < pTabInfo->u16RegNum; i++)
    {
        u32Offset = (PQ_BIN_BANK_SIZE + PQ_BIN_ADDR_SIZE + PQ_BIN_MASK_SIZE + (long unsigned int)pTabInfo->u16GroupNum)
                    * (long unsigned int)i;
        u8Bank = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
        u8Addr = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
        u8Mask = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

        u32Offset += pTabInfo->u16GroupIdx;
        u8Value = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

        u32RegAddr = BK_SCALER_BASE | (((short unsigned int)u8Bank) << 8) | (short unsigned int)u8Addr;

        PQ_BIN_DUMP_DBG(DispPqBinPrintf("[addr=%04lx, msk=%02x, val=%02x]\n", u32RegAddr, u8Mask, u8Value));

        PQ_REG_FUNC(u32RegAddr, u8Value, u8Mask);
    }
}

void MDrv_PQBin_DumpCombRegTable(const MS_PQBin_IP_Table_Info *const pTabInfo)
{
}

void MDrv_PQBin_DumpScalerRegTable(const MS_PQBin_IP_Table_Info *const pTabInfo)
{
    long unsigned int u32RegAddr;
    unsigned char u8Mask;
    unsigned char u8Addr;
    unsigned char u8Value;
    unsigned char u8CurBank = 0xff;
    long unsigned int u32Addr, u32Offset;
    short unsigned int i;

    if (pTabInfo->u16GroupIdx >= pTabInfo->u16GroupNum)
    {
        DispPqBinPrintf("[PQBin]IP_Info error: Scaler Reg Table\n");
        return;
    }

    u32Addr = pTabInfo->u32TabOffset;
    for (i = 0; i < pTabInfo->u16RegNum; i++)
    {
        u32Offset = (PQ_BIN_BANK_SIZE + PQ_BIN_ADDR_SIZE + PQ_BIN_MASK_SIZE + (long unsigned int)pTabInfo->u16GroupNum)
                    * (long unsigned int)i;
        u8CurBank = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
        u8Addr    = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
        u8Mask    = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

        u32Offset += (long unsigned int)pTabInfo->u16GroupIdx;
        u8Value = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

        if (_bMLoadEn)
        {
            u32RegAddr = (((long unsigned int)u8CurBank) << 8) | (long unsigned int)u8Addr;
            PQ_REG_MLOAD_WRITE_CMD(u32RegAddr, u8Value, u8Mask);
        }
        else
        {
            u32RegAddr = BK_SCALER_BASE | (((long unsigned int)u8CurBank) << 8) | (long unsigned int)u8Addr;
            PQ_REG_FUNC(u32RegAddr, u8Value, u8Mask);
        }
        PQ_BIN_DUMP_DBG(DispPqBinPrintf("[addr=%04lx, msk=%02x, val=%02x]\n", u32RegAddr, u8Mask, u8Value));
    }
}

void MDrv_PQBin_DumpFilterTable(MS_PQBin_IP_Table_Info *pTabInfo)
{
    long unsigned int u32Addr;

    PQ_BIN_DBG(DispPqBinPrintf("tab: sram\n"));

    if (pTabInfo->u16GroupIdx >= pTabInfo->u16GroupNum)
    {
        PQ_BIN_DUMP_FILTER_DBG(DispPqBinPrintf("[PQBin]IP_Info error: SRAM Table\n"));
        return;
    }

    u32Addr = pTabInfo->u32TabOffset + pTabInfo->u16GroupIdx * pTabInfo->u16RegNum;

    switch (pTabInfo->u16TableType)
    {
        case PQ_TABTYPE_SRAM1:
            Hal_PQ_set_yc_sram(FILTER_SRAM_SC1, SC_FILTER_Y_SRAM1, (void *)u32Addr);
            break;
        case PQ_TABTYPE_SRAM2:
            Hal_PQ_set_yc_sram(FILTER_SRAM_SC1, SC_FILTER_Y_SRAM2, (void *)u32Addr);
            break;
        case PQ_TABTYPE_SRAM3:
            Hal_PQ_set_yc_sram(FILTER_SRAM_SC1, SC_FILTER_Y_SRAM3, (void *)u32Addr);
            break;
        case PQ_TABTYPE_SRAM4:
            Hal_PQ_set_yc_sram(FILTER_SRAM_SC1, SC_FILTER_Y_SRAM4, (void *)u32Addr);
            break;
        case PQ_TABTYPE_C_SRAM1:
            Hal_PQ_set_yc_sram(FILTER_SRAM_SC1, SC_FILTER_C_SRAM1, (void *)u32Addr);
            break;
        case PQ_TABTYPE_C_SRAM2:
            Hal_PQ_set_yc_sram(FILTER_SRAM_SC1, SC_FILTER_C_SRAM2, (void *)u32Addr);
            break;
        case PQ_TABTYPE_C_SRAM3:
            Hal_PQ_set_yc_sram(FILTER_SRAM_SC1, SC_FILTER_C_SRAM3, (void *)u32Addr);
            break;
        case PQ_TABTYPE_C_SRAM4:
            Hal_PQ_set_yc_sram(FILTER_SRAM_SC1, SC_FILTER_C_SRAM4, (void *)u32Addr);
            break;
        case PQ_TABTYPE_SRAM_COLOR_INDEX:
            Hal_PQ_set_sram_color_index_table(pTabInfo->ePQWin, SC_FILTER_SRAM_COLOR_INDEX, (void *)u32Addr);
            break;
        case PQ_TABTYPE_SRAM_COLOR_GAIN_SNR:
            Hal_PQ_set_sram_color_gain_snr_table(pTabInfo->ePQWin, SC_FILTER_SRAM_COLOR_GAIN_SNR, (void *)u32Addr);
            break;
        case PQ_TABTYPE_SRAM_COLOR_GAIN_DNR:
            Hal_PQ_set_sram_color_gain_dnr_table(pTabInfo->ePQWin, SC_FILTER_SRAM_COLOR_GAIN_DNR, (void *)u32Addr);
            break;
        case PQ_TABTYPE_VIP_ICC_CRD_SRAM:
            Hal_PQ_set_sram_icc_crd_table(pTabInfo->ePQWin, SC_FILTER_SRAM_ICC_CRD, (void *)u32Addr);
            break;
        case PQ_TABTYPE_VIP_IHC_CRD_SRAM:
            Hal_PQ_set_sram_ihc_crd_table(pTabInfo->ePQWin, SC_FILTER_SRAM_IHC_CRD, (void *)u32Addr);
            break;

        default:
            DispPqBinPrintf("[PQBin] Unknown sram type %u\n", pTabInfo->u16TableType);
            break;
    }
}

void MDrv_PQBin_DumpTable(MS_PQBin_IP_Table_Info *pTabInfo)
{
    if ((pTabInfo->u16RegNum == 0) || (pTabInfo->u32TabOffset == PQ_BIN_ADDR_NULL))
    {
        PQ_BIN_DUMP_DBG(DispPqBinPrintf("NULL Table\n"));
        return;
    }

    switch (pTabInfo->u16TableType)
    {
        case PQ_TABTYPE_SCALER:
            MDrv_PQBin_DumpScalerRegTable(pTabInfo);
            break;
        case PQ_TABTYPE_COMB:
            MDrv_PQBin_DumpCombRegTable(pTabInfo);
            break;
        case PQ_TABTYPE_GENERAL:
            MDrv_PQBin_DumpGeneralRegTable(pTabInfo);
            break;
        case PQ_TABTYPE_SRAM1:
            if (u16SRAM1Table[pTabInfo->ePQWin] != pTabInfo->u16GroupIdx)
            {
                u16SRAM1Table[pTabInfo->ePQWin] = pTabInfo->u16GroupIdx;
                MDrv_PQBin_DumpFilterTable(pTabInfo);
            }
            break;
        case PQ_TABTYPE_SRAM2:
            if (u16SRAM2Table[pTabInfo->ePQWin] != pTabInfo->u16GroupIdx)
            {
                u16SRAM2Table[pTabInfo->ePQWin] = pTabInfo->u16GroupIdx;
                MDrv_PQBin_DumpFilterTable(pTabInfo);
            }
            break;
        case PQ_TABTYPE_SRAM3:
            if (u16SRAM3Table[pTabInfo->ePQWin] != pTabInfo->u16GroupIdx)
            {
                u16SRAM3Table[pTabInfo->ePQWin] = pTabInfo->u16GroupIdx;
                MDrv_PQBin_DumpFilterTable(pTabInfo);
            }
            break;
        case PQ_TABTYPE_SRAM4:
            if (u16SRAM4Table[pTabInfo->ePQWin] != pTabInfo->u16GroupIdx)
            {
                u16SRAM4Table[pTabInfo->ePQWin] = pTabInfo->u16GroupIdx;
                MDrv_PQBin_DumpFilterTable(pTabInfo);
            }
            break;
        case PQ_TABTYPE_C_SRAM1:
            if (u16CSRAM1Table[pTabInfo->ePQWin] != pTabInfo->u16GroupIdx)
            {
                u16CSRAM1Table[pTabInfo->ePQWin] = pTabInfo->u16GroupIdx;
                MDrv_PQBin_DumpFilterTable(pTabInfo);
            }
            break;
        case PQ_TABTYPE_C_SRAM2:
            if (u16CSRAM2Table[pTabInfo->ePQWin] != pTabInfo->u16GroupIdx)
            {
                u16CSRAM2Table[pTabInfo->ePQWin] = pTabInfo->u16GroupIdx;
                MDrv_PQBin_DumpFilterTable(pTabInfo);
            }
            break;
        case PQ_TABTYPE_C_SRAM3:
            if (u16CSRAM3Table[pTabInfo->ePQWin] != pTabInfo->u16GroupIdx)
            {
                u16CSRAM3Table[pTabInfo->ePQWin] = pTabInfo->u16GroupIdx;
                MDrv_PQBin_DumpFilterTable(pTabInfo);
            }
            break;
        case PQ_TABTYPE_C_SRAM4:
            if (u16CSRAM4Table[pTabInfo->ePQWin] != pTabInfo->u16GroupIdx)
            {
                u16CSRAM4Table[pTabInfo->ePQWin] = pTabInfo->u16GroupIdx;
                MDrv_PQBin_DumpFilterTable(pTabInfo);
            }
            break;

        case PQ_TABTYPE_VIP_IHC_CRD_SRAM:
            if (u16IHC_CRD_Table[pTabInfo->ePQWin] != pTabInfo->u16GroupIdx)
            {
                u16IHC_CRD_Table[pTabInfo->ePQWin] = pTabInfo->u16GroupIdx;
                MDrv_PQBin_DumpFilterTable(pTabInfo);
            }
            break;

        case PQ_TABTYPE_VIP_ICC_CRD_SRAM:
            if (u16ICC_CRD_Table[pTabInfo->ePQWin] != pTabInfo->u16GroupIdx)
            {
                u16ICC_CRD_Table[pTabInfo->ePQWin] = pTabInfo->u16GroupIdx;
                MDrv_PQBin_DumpFilterTable(pTabInfo);
            }
            break;

        default:
            PQ_BIN_DUMP_FILTER_DBG(DispPqBinPrintf("[PQBin]DumpTable:unknown type: %u\n", pTabInfo->u16TableType));
            break;
    }
}

short unsigned int MDrv_PQBin_GetIPNum(MS_PQBin_Header_Info *pPQBinHeader)
{
    PQ_BIN_DBG(DispPqBinPrintf("[PQBin]:IPNum=%u\n", pPQBinHeader->u16IP_Comm_Num));
    return pPQBinHeader->u16IP_Comm_Num;
}

short unsigned int MDrv_PQBin_GetTableNum(short unsigned int u16PQIPIdx, MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32Addr;
    long unsigned int u32Offset;
    short unsigned int u16TabNum;

    u32Addr   = pPQBinHeader->u32BinStartAddress + pPQBinHeader->u32IP_Comm_Offset;
    u32Offset = pPQBinHeader->u32IP_Comm_Pitch * (long unsigned int)u16PQIPIdx + PQ_BIN_IP_COMM_IP_GROUP_NUM_OFFSET;
    u16TabNum = MDrv_PQBin_Get2ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
    PQ_BIN_DBG(DispPqBinPrintf("[PQBin]TabNum=%u\n", u16TabNum));
    return u16TabNum;
}

short unsigned int MDrv_PQBin_GetCurrentTableIndex(short unsigned int u16PnlIdx, short unsigned int u16PQIPIdx,
                                                   unsigned char u8BinID)
{
    PQ_WIN ePQWin = MDrv_PQBin_TransToPQWin(u8BinID);

    return _u16PQTabIdx[ePQWin][u16PnlIdx][u16PQIPIdx];
}

short unsigned int MDrv_PQBin_GetTableIndex(short unsigned int u16PQSrcType, short unsigned int u16PQIPIdx,
                                            short unsigned int u16PQPnlIdx, MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32Addr;
    long unsigned int u32Offset;
    long unsigned int u32SourceLUT_Addr;
    long unsigned int u32SourceLUT_Offset;
    short unsigned int u16SourceLUT_SourceNum;
    short unsigned int u16SourceLUT_IPNum;
    long unsigned int u32SourceLUT_Data_Pitch;
    short unsigned int u16TableIdx;

    if (u16PQPnlIdx >= pPQBinHeader->u16SourceLUT_PnlNum)
    {
        PQ_BIN_DBG(DispPqBinPrintf("[PQBin]invalid panel type\n"));
        return PQ_BIN_IP_NULL;
    }

    u32Addr   = pPQBinHeader->u32BinStartAddress + pPQBinHeader->u32SourceLUT_Offset;
    u32Offset = pPQBinHeader->u32SourceLUT_Pitch * u16PQPnlIdx + PQ_BIN_SOURCELUT_SOURCE_NUM_OFFSET;
    u16SourceLUT_SourceNum = MDrv_PQBin_Get2ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
    if (u16PQSrcType >= u16SourceLUT_SourceNum)
    {
        PQ_BIN_DBG(DispPqBinPrintf("[PQBin]invalid input type\n"));
        return PQ_BIN_IP_NULL;
    }

    u32Offset          = pPQBinHeader->u32SourceLUT_Pitch * u16PQPnlIdx + PQ_BIN_SOURCELUT_IP_NUM_OFFSET;
    u16SourceLUT_IPNum = MDrv_PQBin_Get2ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
    if (u16PQIPIdx >= u16SourceLUT_IPNum)
    {
        PQ_BIN_DBG(DispPqBinPrintf("[PQBin]invalid ip type\n"));
        return PQ_BIN_IP_NULL;
    }

    u32Offset         = pPQBinHeader->u32SourceLUT_Pitch * u16PQPnlIdx + PQ_BIN_SOURCELUT_OFFSET_OFFSET;
    u32SourceLUT_Addr = MDrv_PQBin_Get4ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

    u32SourceLUT_Addr += pPQBinHeader->u32BinStartAddress + PQ_BIN_HEADER_LEN;
    u32SourceLUT_Data_Pitch = (long unsigned int)u16SourceLUT_IPNum * 2;
    u32SourceLUT_Offset     = u32SourceLUT_Data_Pitch * (long unsigned int)u16PQSrcType + (long unsigned int)u16PQIPIdx * 2;

    u16TableIdx =
        MDrv_PQBin_Get2ByteData((void *)(u32SourceLUT_Addr + u32SourceLUT_Offset), &u32SourceLUT_Offset);
    PQ_BIN_DBG(DispPqBinPrintf("[PQBin]TableId=%u\n", u16TableIdx));
    return u16TableIdx;
}

void MDrv_PQBin_GetTable(short unsigned int u16PnlIdx, short unsigned int u16TabIdx, short unsigned int u16PQIPIdx,
                         MS_PQBin_IP_Table_Info *pTableInfo, MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32Addr, u32Offset;
    PQ_WIN ePQWin = MDrv_PQBin_TransToPQWin(pPQBinHeader->u8BinID);

    if ((u16PnlIdx >= PQ_BIN_MAX_PNL) || (u16PQIPIdx >= PQ_BIN_MAX_IP))
    {
        DispPqBinPrintf("[PQBin]:Out Of Range!! PnlIdx=%u, IPIdx=%u\n", u16PnlIdx, u16PQIPIdx);
        SCL_ASSERT(0);
        return;
    }
    _u16PQTabIdx[ePQWin][u16PnlIdx][u16PQIPIdx] = u16TabIdx;

    if (u16TabIdx != PQ_BIN_IP_NULL)
    {
        u32Addr = pPQBinHeader->u32IP_Comm_Offset + pPQBinHeader->u32BinStartAddress;

        if (u16TabIdx == PQ_BIN_IP_COMM)
        {
            u32Offset = pPQBinHeader->u32IP_Comm_Pitch * (long unsigned int)u16PQIPIdx + PQ_BIN_IP_COMM_TABLE_TYPE_OFFSET;
            pTableInfo->u16TableType = MDrv_PQBin_Get2ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

            u32Offset =
                pPQBinHeader->u32IP_Comm_Pitch * (long unsigned int)u16PQIPIdx + PQ_BIN_IP_COMM_COMM_REG_NUM_OFFSET;
            pTableInfo->u16RegNum = MDrv_PQBin_Get2ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

            u32Offset = pPQBinHeader->u32IP_Comm_Pitch * (long unsigned int)u16PQIPIdx + PQ_BIN_IP_COMM_COMMOFFSET_OFFSET;
            pTableInfo->u32TabOffset = MDrv_PQBin_Get4ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
            pTableInfo->u32TabOffset += (pPQBinHeader->u32BinStartAddress + PQ_BIN_HEADER_LEN);

            pTableInfo->u16GroupNum = 1;
            pTableInfo->u16GroupIdx = 0;
        }
        else
        {
            u32Offset = pPQBinHeader->u32IP_Comm_Pitch * (long unsigned int)u16PQIPIdx + PQ_BIN_IP_COMM_TABLE_TYPE_OFFSET;
            pTableInfo->u16TableType = MDrv_PQBin_Get2ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

            u32Offset = pPQBinHeader->u32IP_Comm_Pitch * (long unsigned int)u16PQIPIdx + PQ_BIN_IP_COMM_IP_REG_NUM_OFFSET;
            pTableInfo->u16RegNum = MDrv_PQBin_Get2ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

            u32Offset =
                pPQBinHeader->u32IP_Comm_Pitch * (long unsigned int)u16PQIPIdx + PQ_BIN_IP_COMM_IP_GROUP_NUM_OFFSET;
            pTableInfo->u16GroupNum = MDrv_PQBin_Get2ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

            u32Offset = pPQBinHeader->u32IP_Comm_Pitch * (long unsigned int)u16PQIPIdx + PQ_BIN_IP_COMM_IPOFFSET_OFFSET;
            pTableInfo->u32TabOffset = MDrv_PQBin_Get4ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
            pTableInfo->u32TabOffset += (pPQBinHeader->u32BinStartAddress + PQ_BIN_HEADER_LEN);

            pTableInfo->u16GroupIdx = u16TabIdx;
        }
    }
    else
    {
        pTableInfo->u16GroupIdx  = 0;
        pTableInfo->u32TabOffset = PQ_BIN_ADDR_NULL;
        pTableInfo->u16RegNum    = 0;
        pTableInfo->u16TableType = 0;
        pTableInfo->u16GroupNum  = 0;
    }

    pTableInfo->ePQWin = MDrv_PQBin_TransToPQWin(pPQBinHeader->u8BinID);
}

unsigned char MDrv_PQBin_LoadPictureSetting(short unsigned int u16PnlIdx, short unsigned int u16TabIdx,
                                            short unsigned int u16PQIPIdx, MS_PQBin_Header_Info *pPQBinHeader,
                                            void *pTable, short unsigned int u16TableSize)
{
    MS_PQBin_IP_Table_Info stTableInfo;
    long unsigned int u32Addr = 0;

    memset(&stTableInfo, 0, sizeof(MS_PQBin_IP_Table_Info));

    MDrv_PQBin_GetTable(u16PnlIdx, u16TabIdx, u16PQIPIdx, &stTableInfo, pPQBinHeader);

    if (stTableInfo.u16GroupIdx >= stTableInfo.u16GroupNum)
    {
        PQ_BIN_DBG(DispPqBinPrintf("[PQBin]IP_Info error: LoadTable Data\n"));
        return FALSE;
    }

    if (u16TableSize > stTableInfo.u16RegNum)
    {
        PQ_BIN_DBG(DispPqBinPrintf("[PQBin]IP_Info error: LoadTable Data is too big\n"));
        return FALSE;
    }

    if (stTableInfo.u16TableType == PQ_TABTYPE_PICTURE_1)
    {
        u32Addr = stTableInfo.u32TabOffset + stTableInfo.u16RegNum * stTableInfo.u16GroupIdx * sizeof(unsigned char);
        memcpy((unsigned char *)pTable, (unsigned char *)u32Addr, sizeof(unsigned char) * stTableInfo.u16RegNum);
    }
    else if (stTableInfo.u16TableType == PQ_TABTYPE_PICTURE_2)
    {
        u32Addr = stTableInfo.u32TabOffset
                  + stTableInfo.u16RegNum * stTableInfo.u16GroupIdx * sizeof(short unsigned int);
        memcpy((short unsigned int *)pTable, (short unsigned int *)u32Addr,
               sizeof(short unsigned int) * stTableInfo.u16RegNum);
    }
    else
    {
        return FALSE;
    }

    return TRUE;
}

void MDrv_PQBin_LoadTableData(short unsigned int u16PnlIdx, short unsigned int u16TabIdx,
                              short unsigned int u16PQIPIdx, MS_PQBin_Header_Info *pPQBinHeader,
                              unsigned char *pTable, short unsigned int u16TableSize)
{
    MS_PQBin_IP_Table_Info stTableInfo;
    unsigned char u8Mask = 0;
    unsigned char u8Addr = 0;
    unsigned char u8Value = 0;
    unsigned char u8CurBank = 0xff;
    long unsigned int u32Addr = 0, u32Offset = 0;
    short unsigned int i = 0;

    UNUSED(u8CurBank);
    UNUSED(u8Addr);
    UNUSED(u8Mask);

    memset(&stTableInfo, 0, sizeof(MS_PQBin_IP_Table_Info));

    MDrv_PQBin_GetTable(u16PnlIdx, u16TabIdx, u16PQIPIdx, &stTableInfo, pPQBinHeader);

    PQ_BIN_DUMP_DBG(DispPqBinPrintf("LoadTableData: \n"));
    if (stTableInfo.u16GroupIdx >= stTableInfo.u16GroupNum)
    {
        PQ_BIN_DBG(DispPqBinPrintf("[PQBin]IP_Info error: LoadTable Data\n"));
        return;
    }

    if (u16TableSize < stTableInfo.u16RegNum)
    {
        PQ_BIN_DBG(DispPqBinPrintf("[PQBin]IP_Info error: LoadTable Data is too samall, %d %d\n", u16TableSize,
                                   stTableInfo.u16RegNum));
        return;
    }
    u32Addr = stTableInfo.u32TabOffset;
    PQ_BIN_DBG(DispPqBinPrintf("[PQBin], RegNum:%d\n", stTableInfo.u16RegNum));
    for (i = 0; i < stTableInfo.u16RegNum; i++)
    {
        u32Offset = (PQ_BIN_BANK_SIZE + PQ_BIN_ADDR_SIZE + PQ_BIN_MASK_SIZE + (long unsigned int)stTableInfo.u16GroupNum)
                    * (long unsigned int)i;
        u8CurBank = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
        u8Addr    = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
        u8Mask    = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

        u32Offset += (long unsigned int)stTableInfo.u16GroupIdx;
        u8Value = MDrv_PQBin_GetByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);

        pTable[i] = u8Value;
    }
}

void MDrv_PQBin_LoadTable(short unsigned int u16PnlIdx, short unsigned int u16TabIdx, short unsigned int u16PQIPIdx,
                          MS_PQBin_Header_Info *pPQBinHeader)
{
    MS_PQBin_IP_Table_Info stTableInfo;

    MDrv_PQBin_GetTable(u16PnlIdx, u16TabIdx, u16PQIPIdx, &stTableInfo, pPQBinHeader);

    MDrv_PQBin_DumpTable(&stTableInfo);
}

void MDrv_PQBin_LoadCommTable(short unsigned int u16PnlIdx, MS_PQBin_Header_Info *pPQBinHeader)
{
    short unsigned int i;
    MS_PQBin_IP_Table_Info stTableInfo;

    PQ_BIN_DBG(DispPqBinPrintf("[PQBin]LoadCommTable\n"));
    for (i = 0; i < pPQBinHeader->u16IP_Comm_Num; i++)
    {
        MDrv_PQBin_GetTable(u16PnlIdx, PQ_BIN_IP_COMM, i, &stTableInfo, pPQBinHeader);

        if (((stTableInfo.u16TableType >= PQ_TABTYPE_SRAM1) && (stTableInfo.u16TableType <= PQ_TABTYPE_C_SRAM1))
            || (stTableInfo.u16TableType == PQ_TABTYPE_VIP_IHC_CRD_SRAM)
            || (stTableInfo.u16TableType == PQ_TABTYPE_VIP_ICC_CRD_SRAM))
        {
            continue;
        }

        MDrv_PQBin_DumpTable(&stTableInfo);
    }
}

void MDrv_PQBin_Parsing(MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32PQBin_Addr;
    long unsigned int u32Offset;
    unsigned char i;

    {
        pPQBinHeader->u8Header[PQ_BIN_HEADER_LEN]           = '\0';
        pPQBinHeader->u8Version[PQ_BIN_VERSION_LEN]         = '\0';
        pPQBinHeader->u8Dummy[PQ_BIN_DUMMY]                 = '\0';
        pPQBinHeader->u8GRuleHader[PQ_BIN_HEADER_LEN]       = '\0';
        pPQBinHeader->u8XRuleHader[PQ_BIN_HEADER_LEN]       = '\0';
        pPQBinHeader->u8SkipRuleHader[PQ_BIN_HEADER_LEN]    = '\0';
        pPQBinHeader->u8IP_Comm_Header[PQ_BIN_HEADER_LEN]   = '\0';
        pPQBinHeader->u8SourceLUT_Header[PQ_BIN_HEADER_LEN] = '\0';
    }

    u32Offset     = 0;
    u32PQBin_Addr = pPQBinHeader->u32BinStartAddress;
    DispPqBinPrintf("\n BinStartaDDR ID%u=%lx \n", pPQBinHeader->u8BinID, u32PQBin_Addr);
    for (i = 0; i < PQ_BIN_HEADER_LEN; i++)
    {
        pPQBinHeader->u8Header[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }

    for (i = 0; i < PQ_BIN_HEADER_LEN; i++)
    {
        pPQBinHeader->u8Version[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }
    pPQBinHeader->u32StartOffset = MDrv_PQBin_Get4ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    pPQBinHeader->u32EndOffset   = MDrv_PQBin_Get4ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    for (i = 0; i < PQ_BIN_DUMMY; i++)
    {
        pPQBinHeader->u8Dummy[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }

    pPQBinHeader->u8PQID = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    PQ_BIN_DBG_HEADER(DispPqBinPrintf("Header :%s \n", pPQBinHeader->u8Header));
    PQ_BIN_DBG_HEADER(DispPqBinPrintf("Version:%s \n", pPQBinHeader->u8Version));
    PQ_BIN_DBG_HEADER(
        DispPqBinPrintf("startADDR=%lx, EndAddr=%lx \n", pPQBinHeader->u32StartOffset, pPQBinHeader->u32EndOffset));
    PQ_BIN_DBG_HEADER(DispPqBinPrintf("Dummy :%s \n", pPQBinHeader->u8Dummy));
    PQ_BIN_DBG_HEADER(DispPqBinPrintf("PQID :%d \n", pPQBinHeader->u8PQID));

    for (i = 0; i < PQ_BIN_HEADER_LEN; i++)
    {
        pPQBinHeader->u8GRuleHader[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }

    pPQBinHeader->u16GRule_RuleNum = MDrv_PQBin_Get2ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    pPQBinHeader->u16GRule_PnlNum  = MDrv_PQBin_Get2ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    pPQBinHeader->u32GRule_Offset = u32Offset;
    pPQBinHeader->u32GRule_Pitch  = PQ_BIN_GRULE_INFO_SIZE;
    u32Offset += pPQBinHeader->u32GRule_Pitch * (long unsigned int)pPQBinHeader->u16GRule_RuleNum;

    pPQBinHeader->u32GRule_Lvl_Offset = u32Offset;
    pPQBinHeader->u32GRule_Lvl_Pitch  = PQ_BIN_GRULE_LEVEL_INFO_SIZE;
    u32Offset += pPQBinHeader->u32GRule_Lvl_Pitch * (long unsigned int)pPQBinHeader->u16GRule_RuleNum
                 * (long unsigned int)pPQBinHeader->u16GRule_PnlNum;

    for (i = 0; i < PQ_BIN_HEADER_LEN; i++)
    {
        pPQBinHeader->u8XRuleHader[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }
    pPQBinHeader->u16XRuleNum = MDrv_PQBin_Get2ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    pPQBinHeader->u32XRule_Offset = u32Offset;
    pPQBinHeader->u32XRUle_Pitch  = PQ_BIN_XRULE_INFO_SIZE;
    u32Offset += pPQBinHeader->u32XRUle_Pitch * (long unsigned int)pPQBinHeader->u16XRuleNum;

    for (i = 0; i < PQ_BIN_HEADER_LEN; i++)
    {
        pPQBinHeader->u8SkipRuleHader[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }

    pPQBinHeader->u16SkipRule_IPNum  = MDrv_PQBin_Get2ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    pPQBinHeader->u32SkipRule_Offset = MDrv_PQBin_Get4ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    for (i = 0; i < PQ_BIN_HEADER_LEN; i++)
    {
        pPQBinHeader->u8IP_Comm_Header[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }

    pPQBinHeader->u16IP_Comm_Num = MDrv_PQBin_Get2ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    pPQBinHeader->u32IP_Comm_Offset = u32Offset;
    pPQBinHeader->u32IP_Comm_Pitch  = PQ_BIN_IP_COMM_INFO_SIZE;
    u32Offset += pPQBinHeader->u32IP_Comm_Pitch * (long unsigned int)pPQBinHeader->u16IP_Comm_Num;

    for (i = 0; i < PQ_BIN_HEADER_LEN; i++)
    {
        pPQBinHeader->u8SourceLUT_Header[i] =
            MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }

    pPQBinHeader->u16SourceLUT_PnlNum = MDrv_PQBin_Get2ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    pPQBinHeader->u32SourceLUT_Offset = u32Offset;
    pPQBinHeader->u32SourceLUT_Pitch  = PQ_BIN_SOURCELUT_INFO_SIZE;
    u32Offset += pPQBinHeader->u32SourceLUT_Pitch * (long unsigned int)pPQBinHeader->u16SourceLUT_PnlNum;
}

short unsigned int MDrv_PQBin_GetSourceLutPnlNum(MS_PQBin_Header_Info *pPQBinHeader)
{
    return pPQBinHeader->u16SourceLUT_PnlNum;
}

void MDrv_PQBin_GetSourceLut(MS_PQBin_Header_Info *pPQBinHeader, short unsigned int u16SourceLutPnlIdx,
                             MS_PQBin_SourceLUT_Info *pSrcLutInfo)
{
    long unsigned int u32tmpOffset;

    u32tmpOffset = pPQBinHeader->u32SourceLUT_Offset + PQ_BIN_SOURCELUT_INFO_SIZE * u16SourceLutPnlIdx;

    pSrcLutInfo->u16SourceNum = MDrv_PQBin_Get2ByteData((void *)(pPQBinHeader->u32BinStartAddress + u32tmpOffset), &u32tmpOffset);
    pSrcLutInfo->u16IPNum     = MDrv_PQBin_Get2ByteData((void *)(pPQBinHeader->u32BinStartAddress + u32tmpOffset), &u32tmpOffset);
    pSrcLutInfo->u32Offset    = MDrv_PQBin_Get4ByteData((void *)(pPQBinHeader->u32BinStartAddress + u32tmpOffset), &u32tmpOffset);

    DispPqBinPrintf("SourceLUT %u, SourceNum=%u, IPNum=%u, Offset=%lx\n", u16SourceLutPnlIdx,
                    pSrcLutInfo->u16SourceNum, pSrcLutInfo->u16IPNum, pSrcLutInfo->u32Offset);
}

short unsigned int MDrv_PQBin_GetSkipRule(short unsigned int u16PQIPIdx, MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32Addr;
    long unsigned int u32Offset;
    short unsigned int u16SkipRet;

    u32Addr = pPQBinHeader->u32SkipRule_Offset + pPQBinHeader->u32BinStartAddress + PQ_BIN_SKIPRULE_HEADER_LEN;

    u32Offset  = u16PQIPIdx * 2;
    u16SkipRet = MDrv_PQBin_Get2ByteData((void *)((void *)(u32Addr + u32Offset)), &u32Offset);
    return u16SkipRet;
}

void MDrv_PQBin_LoadTableBySrcType(short unsigned int u16PQSrcType, short unsigned int u16PQIPIdx,
                                   short unsigned int u16PQPnlIdx, MS_PQBin_Header_Info *pPQBinHeader)
{
    short unsigned int QMIPtype_size, i;
    short unsigned int u16TabIdx;
    MS_PQBin_IP_Table_Info stTableInfo;

    if (u16PQIPIdx == PQ_BIN_IP_ALL)
    {
        QMIPtype_size = MDrv_PQBin_GetIPNum(pPQBinHeader);
        u16PQIPIdx    = 0;
    }
    else
    {
        QMIPtype_size = 1;
    }

    DispPqBinPrintf("[PQ]QMIPtype_size=%d \n", QMIPtype_size);
    for (i = 0; i < QMIPtype_size; i++, u16PQIPIdx++)
    {
        if (MDrv_PQBin_GetSkipRule(u16PQIPIdx, pPQBinHeader))
        {
            PQ_BIN_DBG(DispPqBinPrintf("skip ip idx:%u\n", u16PQIPIdx));
            continue;
        }

        u16TabIdx = MDrv_PQBin_GetTableIndex(u16PQSrcType, u16PQIPIdx, u16PQPnlIdx, pPQBinHeader);

        MDrv_PQBin_GetTable(u16PQPnlIdx, u16TabIdx, u16PQIPIdx, &stTableInfo, pPQBinHeader);

        MDrv_PQBin_DumpTable(&stTableInfo);
    }
}

short unsigned int MDrv_PQBin_GetXRuleTableIndex(short unsigned int u16XRuleType, short unsigned int u16XRuleIdx,
                                                 short unsigned int u16XRuleIP, MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32Addr;
    long unsigned int u32Offset;
    long unsigned int u32Rule_Addr;
    long unsigned int u32Rule_Offset;
    short unsigned int u16IPNum;
    short unsigned int u16TableIdx;

    u32Addr = pPQBinHeader->u32XRule_Offset + pPQBinHeader->u32BinStartAddress;

    u32Offset = pPQBinHeader->u32XRUle_Pitch * u16XRuleType + PQ_BIN_XRULE_IP_NUM_OFFSET;
    u16IPNum  = MDrv_PQBin_Get2ByteData((void *)(u32Addr + u32Offset), &u32Offset);

    u32Offset    = pPQBinHeader->u32XRUle_Pitch * u16XRuleType + PQ_BIN_XRULE_GROUPOFFSET_OFFSET;
    u32Rule_Addr = MDrv_PQBin_Get4ByteData((void *)(u32Addr + u32Offset), &u32Offset) + pPQBinHeader->u32BinStartAddress;

    u32Rule_Offset = (u16IPNum * u16XRuleIdx + u16XRuleIP) * 2;
    u16TableIdx    = MDrv_PQBin_Get2ByteData((void *)(u32Rule_Addr + u32Rule_Offset), &u32Rule_Offset);

    PQ_BIN_XRULE_DBG(DispPqBinPrintf("[PQBin_XRule]: TableIdx=%u\n", u16TableIdx));
    return u16TableIdx;
}

short unsigned int MDrv_PQBin_GetXRuleIPIndex(short unsigned int u16XRuleType, short unsigned int u16XRuleIP,
                                              MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32Addr;
    long unsigned int u32Offset;
    long unsigned int u32IP_Addr;
    long unsigned int u32IP_Offset;
    short unsigned int u16IPIdx;

    u32Addr   = pPQBinHeader->u32XRule_Offset + pPQBinHeader->u32BinStartAddress;
    u32Offset = pPQBinHeader->u32XRUle_Pitch * u16XRuleType + PQ_BIN_XRULE_IPOFFSET_OFFSET;

    u32IP_Addr = MDrv_PQBin_Get4ByteData((void *)(u32Addr + u32Offset), &u32Offset) + pPQBinHeader->u32BinStartAddress
                 + PQ_BIN_XRULE_HEADER_LEN;

    u32IP_Offset = u16XRuleIP * 2;

    u16IPIdx = MDrv_PQBin_Get2ByteData((void *)(u32IP_Addr + u32IP_Offset), &u32IP_Offset);

    PQ_BIN_XRULE_DBG(DispPqBinPrintf("[PQBin_XRule]: IPIdx=%u\n", u16IPIdx));
    return u16IPIdx;
}

short unsigned int MDrv_PQBin_GetXRuleIPNum(short unsigned int u16XRuleType, MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32Addr;
    long unsigned int u32Offset;
    short unsigned int u16IPNum;

    u32Addr   = pPQBinHeader->u32XRule_Offset + pPQBinHeader->u32BinStartAddress;
    u32Offset = pPQBinHeader->u32XRUle_Pitch * u16XRuleType + PQ_BIN_XRULE_IP_NUM_OFFSET;
    u16IPNum  = MDrv_PQBin_Get2ByteData((void *)(u32Addr + u32Offset), &u32Offset);

    PQ_BIN_XRULE_DBG(DispPqBinPrintf("[PQBin_XRule]: IPNum=%u\n", u16IPNum));
    return u16IPNum;
}

short unsigned int MDrv_PQBin_GetGRule_LevelIndex(short unsigned int u16PnlIdx, short unsigned int u16GRuleType,
                                                  short unsigned int u16GRuleLvlIndex,
                                                  MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32Addr, u32Offset, u32Lvl_Addr;
    short unsigned int u16LvlNum;
    short unsigned int u16LvlIdx;

    if (u16PnlIdx >= pPQBinHeader->u16GRule_PnlNum)
    {
        SCL_ASSERT(0);
        DispPqBinPrintf("GRue: Pnl idx out of rage =%u\n", u16PnlIdx);
        return PQ_BIN_IP_NULL;
    }

    u32Addr = pPQBinHeader->u32GRule_Lvl_Offset + pPQBinHeader->u32BinStartAddress;

    u32Offset = pPQBinHeader->u32GRule_Lvl_Pitch
                    * (long unsigned int)(u16PnlIdx + pPQBinHeader->u16GRule_PnlNum * u16GRuleType)
                + PQ_BIN_GRULE_LEVEL_LVL_NUM_OFFSET;
    u16LvlNum = MDrv_PQBin_Get2ByteData((void *)(u32Addr + u32Offset), &u32Offset);

    if (u16GRuleLvlIndex >= u16LvlNum)
    {
        SCL_ASSERT(0);
        DispPqBinPrintf("GRule: lvl idx out of rage =%u\n", u16GRuleLvlIndex);
        return PQ_BIN_IP_NULL;
    }

    u32Addr   = pPQBinHeader->u32GRule_Lvl_Offset + pPQBinHeader->u32BinStartAddress;
    u32Offset = pPQBinHeader->u32GRule_Lvl_Pitch
                    * (long unsigned int)(u16PnlIdx + pPQBinHeader->u16GRule_PnlNum * u16GRuleType)
                + PQ_BIN_GRULE_LEVEL_OFFSET_OFFSET;

    u32Lvl_Addr = MDrv_PQBin_Get4ByteData((void *)(u32Addr + u32Offset), &u32Offset);

    u32Addr   = u32Lvl_Addr + pPQBinHeader->u32BinStartAddress;
    u32Offset = PQ_BIN_GRULE_HEADER_LEN + u16GRuleLvlIndex * 2;

    u16LvlIdx = MDrv_PQBin_Get2ByteData((void *)(u32Addr + u32Offset), &u32Offset);

    PQ_BIN_GRULE_DBG(DispPqBinPrintf("[PQBin_GRule: LvlIdx=%u\n", u16LvlIdx));
    return u16LvlIdx;
}

short unsigned int MDrv_PQBin_GetGRule_IPIndex(short unsigned int u16GRuleType, short unsigned int u16GRuleIPIndex,
                                               MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32Addr, u32Offset;
    long unsigned int u32IP_Addr, u32IP_Offset;
    short unsigned int u16IPIdx;

    u32Addr   = pPQBinHeader->u32GRule_Offset + pPQBinHeader->u32BinStartAddress;
    u32Offset = pPQBinHeader->u32GRule_Pitch * u16GRuleType + PQ_BIN_GRULE_IPOFFSET_OFFSET;

    u32IP_Addr = MDrv_PQBin_Get4ByteData((void *)(u32Addr + u32Offset), &u32Offset) + pPQBinHeader->u32BinStartAddress
                 + PQ_BIN_GRULE_HEADER_LEN;
    u32IP_Offset = u16GRuleIPIndex * 2;
    u16IPIdx     = MDrv_PQBin_Get2ByteData((void *)(u32IP_Addr + u32IP_Offset), &u32IP_Offset);

    PQ_BIN_GRULE_DBG(DispPqBinPrintf("[PQBin_GRule: IPIdx=%u\n", u16IPIdx));
    return u16IPIdx;
}

short unsigned int MDrv_PQBin_GetGRule_TableIndex(short unsigned int u16GRuleType, short unsigned int u16PQSrcType,
                                                  short unsigned int u16PQ_NRIdx, short unsigned int u16GRuleIPIndex,
                                                  MS_PQBin_Header_Info *pPQBinHeader)
{
    long unsigned int u32Addr, u32Offset;
    long unsigned int u32Rule_Addr, u32Rule_Offset;
    short unsigned int u16GroupNum, u16IPNum, u16SrcNum;
    short unsigned int u16TableIdx;

    if (u16GRuleType >= pPQBinHeader->u16GRule_RuleNum)
    {
        SCL_ASSERT(0);
        DispPqBinPrintf("GRule: ruleid out of range=%u\n", u16GRuleType);
        return PQ_BIN_IP_NULL;
    }

    u32Addr = pPQBinHeader->u32GRule_Offset + pPQBinHeader->u32BinStartAddress;

    u32Offset   = pPQBinHeader->u32GRule_Pitch * u16GRuleType + PQ_BIN_GRULE_GROUP_NUM_OFFSET;
    u16GroupNum = MDrv_PQBin_Get2ByteData((void *)(u32Addr + u32Offset), &u32Offset);

    u32Offset = pPQBinHeader->u32GRule_Pitch * u16GRuleType + PQ_BIN_GRULE_IP_NUM_OFFSET;
    u16IPNum  = MDrv_PQBin_Get2ByteData((void *)(u32Addr + u32Offset), &u32Offset);

    u32Offset = pPQBinHeader->u32GRule_Pitch * u16GRuleType + PQ_BIN_GRULE_SOURCE_NUM_OFFSET;
    u16SrcNum = MDrv_PQBin_Get2ByteData((void *)(u32Addr + u32Offset), &u32Offset);

    if (u16PQSrcType >= u16SrcNum)
    {
        SCL_ASSERT(0);
        DispPqBinPrintf("GRule: SrcIdx out of range =%u\n", u16PQSrcType);
        return PQ_BIN_IP_NULL;
    }

    if (u16PQ_NRIdx >= u16GroupNum)
    {
        SCL_ASSERT(0);
        DispPqBinPrintf("GRule: GroupIdx out of range =%u\n", u16PQ_NRIdx);
        return PQ_BIN_IP_NULL;
    }

    if (u16GRuleIPIndex >= u16IPNum)
    {
        SCL_ASSERT(0);
        DispPqBinPrintf("GRule: IPIdx out of range =%u\n", u16GRuleIPIndex);
        return PQ_BIN_IP_NULL;
    }

    u32Offset    = pPQBinHeader->u32GRule_Pitch * u16GRuleType + PQ_BIN_GRULE_RULEOFFSET_OFFSET;
    u32Rule_Addr = MDrv_PQBin_Get4ByteData((void *)(u32Addr + u32Offset), &u32Offset) + pPQBinHeader->u32BinStartAddress
                   + PQ_BIN_GRULE_HEADER_LEN;

    u32Rule_Offset = (u16IPNum * u16GroupNum * u16PQSrcType + u16IPNum * u16PQ_NRIdx + u16GRuleIPIndex) * 2;
    u16TableIdx    = MDrv_PQBin_Get2ByteData((void *)(u32Rule_Addr + u32Rule_Offset), &u32Rule_Offset);
    PQ_BIN_GRULE_DBG(DispPqBinPrintf("[PQBin_GRule: TabIdx=%u\n", u16TableIdx));
    return u16TableIdx;
}

void MDrv_PQBin_CheckCommTable(short unsigned int u16PnlIdx, MS_PQBin_Header_Info *pPQBinHeader)
{
    UNUSED(u16PnlIdx);
    UNUSED(pPQBinHeader);
}

void MDrv_PQBin_CheckTableBySrcType(short unsigned int u16PQSrcType, short unsigned int u16PQIPIdx,
                                    short unsigned int u16PQPnlIdx, MS_PQBin_Header_Info *pPQBinHeader)
{
    UNUSED(u16PQSrcType);
    UNUSED(u16PQIPIdx);
    UNUSED(u16PQPnlIdx);
    UNUSED(pPQBinHeader);
}

void MDrv_PQBin_SetDisplayType(PQ_BIN_DISPLAY_TYPE enDisplayType, PQ_WIN ePQWin)
{
    _gPQBinDisplayType[ePQWin] = enDisplayType;
}

PQ_BIN_DISPLAY_TYPE MDrv_PQBin_GetDisplayType(PQ_WIN ePQWin)
{
    return (PQ_BIN_DISPLAY_TYPE)_gPQBinDisplayType[ePQWin];
}

void MDrv_PQBin_SetPanelID(unsigned char u8PnlIDx, PQ_WIN ePQWin)
{
    _gPQBinPnlIdx[ePQWin] = u8PnlIDx;
}

unsigned char MDrv_PQBin_GetPanelIdx(PQ_WIN ePQWin)
{
    return _gPQBinPnlIdx[ePQWin] * 1 + _gPQBinDisplayType[ePQWin];
}

void MDrv_PQBin_Set_MLoadEn(unsigned char bEn)
{
    short unsigned int i;

    if (bEn == FALSE)
    {
        if (_u16MLoadCmdCnt)
        {
            for (i = 1; i < _u16MLoadCmdCnt; i++)
            {
                if (_u32MLoadCmd[i - 1] == _u32MLoadCmd[i])
                {
                    _u16MLoadMsk[i] |= _u16MLoadMsk[i - 1];
                    _u16MLoadVal[i] |= _u16MLoadVal[i - 1];
                }
            }

            _u16MLoadCmdCnt = 0;
        }
    }

    _bMLoadEn = bEn;
}

unsigned char MDrv_PQTextBin_Parsing(MS_PQTextBin_Header_Info *pPQTextBinHeader)
{
    long unsigned int u32PQBin_Addr;
    long unsigned int u32Offset;
    unsigned char i;

    u32Offset     = 0;
    u32PQBin_Addr = pPQTextBinHeader->u32BinStartAddress;
    DispPqBinPrintf("TextBinStartaDDR ID%u=%lx\n", pPQTextBinHeader->u8BinID, u32PQBin_Addr);
    for (i = 0; i < PQ_TEXT_BIN_HEADER_LEN; i++)
    {
        pPQTextBinHeader->u8Header[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }

    for (i = 0; i < PQ_TEXT_BIN_HEADER_LEN; i++)
    {
        pPQTextBinHeader->u8Version[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }

    pPQTextBinHeader->u32StartOffset = MDrv_PQBin_Get4ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    pPQTextBinHeader->u32EndOffset   = MDrv_PQBin_Get4ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    for (i = 0; i < PQ_TEXT_BIN_DUMMY; i++)
    {
        pPQTextBinHeader->u8Dummy[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }

    if (pPQTextBinHeader->u8Header[0] != 0x43 || pPQTextBinHeader->u8Header[0] != 0x33
        || pPQTextBinHeader->u8Dummy[0] != 0xA5 || pPQTextBinHeader->u8Dummy[0] != 0x59)
    {
        DispPqBinPrintf("PQ Parsing Fail \n");
        return FALSE;
    }

    for (i = 0; i < PQ_TEXT_BIN_HEADER_LEN; i++)
    {
        pPQTextBinHeader->u8SrcTypeHeader[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }
    pPQTextBinHeader->u16SrcNum = MDrv_PQBin_Get2ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    pPQTextBinHeader->u32SrcType_Offset = u32Offset;
    pPQTextBinHeader->u32SrcType_Pitch  = PQ_TEXT_BIN_SRCTYPE_INFO_SIZE;
    u32Offset += pPQTextBinHeader->u32SrcType_Pitch * (long unsigned int)pPQTextBinHeader->u16SrcNum;

    for (i = 0; i < PQ_TEXT_BIN_HEADER_LEN; i++)
    {
        pPQTextBinHeader->u8IPNameHeader[i] = MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }
    pPQTextBinHeader->u16IPNum = MDrv_PQBin_Get2ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    pPQTextBinHeader->u32IPName_Offset = u32Offset;
    pPQTextBinHeader->u32IPName_Pitch  = PQ_TEXT_BIN_IPNAME_INFO_SIZE;
    u32Offset += pPQTextBinHeader->u32IPName_Pitch * (long unsigned int)pPQTextBinHeader->u16IPNum;

    for (i = 0; i < PQ_TEXT_BIN_HEADER_LEN; i++)
    {
        pPQTextBinHeader->u8GroupNameHeader[i] =
            MDrv_PQBin_GetByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);
    }
    pPQTextBinHeader->u16GroupIPNum = MDrv_PQBin_Get2ByteData((void *)(u32PQBin_Addr + u32Offset), &u32Offset);

    pPQTextBinHeader->u32IP_Group_Offset = u32Offset;
    pPQTextBinHeader->u32IP_Group_pitch  = PQ_TEXT_BIN_GROUPNAME_INFO_SIZE;
    u32Offset += pPQTextBinHeader->u32IP_Group_pitch * (long unsigned int)pPQTextBinHeader->u16GroupIPNum;

    return TRUE;
}

long unsigned int MDrv_PQTextBin_GetSrcType(short unsigned int u16SrcIdx, MS_PQTextBin_Header_Info *pPQTextBinHeader)
{
    long unsigned int u32Addr, u32Offset;
    long unsigned int u32DstAddr;

    if (u16SrcIdx >= pPQTextBinHeader->u16SrcNum)
    {
        SCL_ASSERT(0);
        DispPqBinPrintf("[PQBinText] GetSrcType:: SrcIdx Out of range %u\n", u16SrcIdx);
        u16SrcIdx = 0;
    }
    u32Addr   = pPQTextBinHeader->u32SrcType_Offset + pPQTextBinHeader->u32BinStartAddress;
    u32Offset = pPQTextBinHeader->u32SrcType_Pitch * u16SrcIdx + PQ_TEXT_BIN_SRCTYPE_OFFSET_OFFSET;

    u32DstAddr = MDrv_PQBin_Get4ByteData((void *)(u32Addr + u32Offset), &u32Offset) + pPQTextBinHeader->u32BinStartAddress;

    PQ_TEXT_BIN_DBG(DispPqBinPrintf("PQTextBin SrcType: Addr%lx, SrcIdx%u\n", u32DstAddr, u16SrcIdx));
    return u32DstAddr;
}

long unsigned int MDrv_PQTextBin_GetIPName(short unsigned int u16PQIPIdx, MS_PQTextBin_Header_Info *pPQTextBinHeader)
{
    long unsigned int u32Addr, u32Offset;
    long unsigned int u32DstAddr;

    if (u16PQIPIdx >= pPQTextBinHeader->u16IPNum)
    {
        SCL_ASSERT(0);
        DispPqBinPrintf("[PQBinText] GetIPName:: IPIdx Out of range %u\n", u16PQIPIdx);
        u16PQIPIdx = 0;
    }
    u32Addr   = pPQTextBinHeader->u32IPName_Offset + pPQTextBinHeader->u32BinStartAddress;
    u32Offset = pPQTextBinHeader->u32IPName_Pitch * u16PQIPIdx + PQ_TEXT_BIN_IPNAME_OFFSET_OFFSET;

    u32DstAddr = MDrv_PQBin_Get4ByteData((void *)(u32Addr + u32Offset), &u32Offset) + pPQTextBinHeader->u32BinStartAddress;

    PQ_TEXT_BIN_DBG(DispPqBinPrintf("PQTextBin IPName: %lx\n", u32DstAddr));
    return u32DstAddr;
}

long unsigned int MDrv_PQTextBin_GetTableName(short unsigned int u16PQIPIdx, short unsigned int u16TabIdx,
                                              MS_PQTextBin_Header_Info *pPQTextBinHeader)
{
    long unsigned int u32Addr, u32Offset;
    long unsigned int u32DstAddr;
    short unsigned int u16GroupNum;
    long unsigned int u32Total_Len;
    long unsigned int i;

    if (u16PQIPIdx >= pPQTextBinHeader->u16GroupIPNum)
    {
        SCL_ASSERT(0);
        DispPqBinPrintf("[PQBinText] GetGroupName:: IPIdx Out of range %u\n", u16PQIPIdx);
        u16PQIPIdx = 0;
    }

    u32Addr     = pPQTextBinHeader->u32IP_Group_Offset + pPQTextBinHeader->u32BinStartAddress;
    u32Offset   = pPQTextBinHeader->u32IP_Group_pitch * u16PQIPIdx + PQ_TEXT_BIN_GROUPNAME_IPGROUP_GROUPNUM_OFFSET;
    u16GroupNum = MDrv_PQBin_Get2ByteData((void *)(u32Addr + u32Offset), &u32Offset);

    if (u16TabIdx >= u16GroupNum)
    {
        SCL_ASSERT(0);
        DispPqBinPrintf("[PQBinText] GetGroupName :: TableIdx Out of range %u\n", u16TabIdx);
        u16TabIdx = 0;
    }
    u32Addr = MDrv_PQBin_Get4ByteData((void *)(u32Addr + u32Offset), &u32Offset) + pPQTextBinHeader->u32BinStartAddress;

    u32Offset  = PQ_TEXT_BIN_GROUPNAME_GROUPOFFSET_OFFSET;
    u32DstAddr = MDrv_PQBin_Get4ByteData((void *)(u32Addr + u32Offset), &u32Offset) + pPQTextBinHeader->u32BinStartAddress;

    u32Total_Len = 0;
    for (i = 0; i < u16TabIdx; i++)
    {
        u32Offset = PQ_TEXT_BIN_GROUPNAME_GROUPOFFSET_LEN + PQ_TEXT_BIN_GROUPNAME_GROUPLENGTH_LEN * i;

        u32Total_Len += MDrv_PQBin_Get2ByteData((void *)(u32Addr + u32Offset), &u32Offset);
    }

    PQ_TEXT_BIN_DBG(DispPqBinPrintf("PQTextBin GroupName: %lx\n", (u32DstAddr + u32Total_Len)));
    return (u32DstAddr + u32Total_Len);
}
