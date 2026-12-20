#define _MDRV_PQ_C_

#include "../../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../../../pub/disp_debug.h"
#include "../../inc/hal_disp_util.h"
#include "inc/pq/drv_scl_pq_define.h"
#include "inc/pq/drv_scl_pq.h"
#include "../../inc/hal_disp_hpq.h"
#include "inc/pq/drv_disp_pq_bin.h"
#include "../../../../drv/disp/inc/drv_disp_os.h"

#ifndef UNUSED
#define UNUSED(var) (void)((var) = (var))
#endif

#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

#define DispPqBinPrintf(_fmt, _args...) CamOsPrintf(KERN_WARNING _fmt, ##_args)

#define MAIN_WINDOW 0

#define MAX_PQ_BIN_NUM      10
#define MAX_PQ_TEXT_BIN_NUM 2

#define PQ_BIN_STD_MAIN 0

#define PQ_DBG_PQTAB (0x0001)

#define PQTAB_DBG(x)                          \
    do                                        \
    {                                         \
        if (_u16PQDbgSwitch & PQ_DBG_PQTAB)   \
            x;                                \
    } while (0);

#define PQ_SRCTYPE_DEVICE_TTL  7
#define PQ_SRCTYPE_DEVICE_SRGB 10

static short unsigned int _u16PQSrcType[PQ_MAX_WINDOW];
short unsigned int _u16PQSrcType_DBK_Detect[PQ_MAX_WINDOW];

static PQ_INPUT_SOURCE_TYPE _enInputSourceType[PQ_MAX_WINDOW];

static short unsigned int _u16PQDbgSwitch = 0;

void *pHpqCtx;

static MS_PQ_Status _status = {FALSE, FALSE};

static unsigned char gbPQBinEnable = 0;
MS_PQBin_Header_Info stPQBinHeaderInfo[MAX_PQ_BIN_NUM];
extern MS_PQTextBin_Header_Info stPQTextBinHeaderInfo[MAX_PQ_TEXT_BIN_NUM];

long int _PQ_Mutex = -1;

MS_PQ_SrcType_Config gstPqSrcTypeCfg;

unsigned char _bOSD_On = FALSE;

void MDrv_PQBin_Clear_SRAM_Table_Index(void);
unsigned char MDrv_PQBin_GetPanelIdx(PQ_WIN ePQWin);
void MDrv_PQBin_SetDisplayType(PQ_BIN_DISPLAY_TYPE enDisplayType, PQ_WIN ePQWin);
void MDrv_PQBin_SetPanelID(unsigned char u8PnlIDx, PQ_WIN ePQWin);
void MDrv_PQBin_Parsing(MS_PQBin_Header_Info *pPQBinHeader);
void MDrv_PQBin_LoadCommTable(short unsigned int u16PnlIdx, MS_PQBin_Header_Info *pPQBinHeader);
short unsigned int MDrv_PQBin_GetSourceLutPnlNum(MS_PQBin_Header_Info *pPQBinHeader);
void MDrv_PQBin_GetSourceLut(MS_PQBin_Header_Info *pPQBinHeader, short unsigned int u16SourceLutPnlIdx,
                             MS_PQBin_SourceLUT_Info *pSrcLutInfo);
void MDrv_PQBin_LoadTableBySrcType(short unsigned int u16PQSrcType, short unsigned int u16PQIPIdx,
                                   short unsigned int u16PQPnlIdx, MS_PQBin_Header_Info *pPQBinHeader);
void MDrv_PQBin_LoadTable(short unsigned int u16PnlIdx, short unsigned int u16TabIdx, short unsigned int u16PQIPIdx,
                          MS_PQBin_Header_Info *pPQBinHeader);
void MDrv_PQBin_LoadTableData(short unsigned int u16PnlIdx, short unsigned int u16TabIdx,
                              short unsigned int u16PQIPIdx, MS_PQBin_Header_Info *pPQBinHeader,
                              unsigned char *pTable, short unsigned int u16TableSize);
short unsigned int MDrv_PQBin_GetTableIndex(short unsigned int u16PQSrcType, short unsigned int u16PQIPIdx,
                                            short unsigned int u16PQPnlIdx, MS_PQBin_Header_Info *pPQBinHeader);
short unsigned int QM_InputSourceToIndex(PQ_WIN eWindow, unsigned char enInputSourceType);
void Hal_PQ_set_sourceidx(PQ_WIN ePQWin, short unsigned int u16Idx);
short unsigned int MDrv_PQ_GetTableIndex(PQ_WIN eWindow, short unsigned int u16IPIdx);
void MDrv_PQ_LoadTableData(PQ_WIN eWindow, short unsigned int u16TabIdx, short unsigned int u16PQIPIdx,
                           unsigned char *pTable, short unsigned int u16TableSize);
void MDrv_PQ_SetSrcType(PQ_WIN eWindow, short unsigned int u16SrcType);

void _MDrv_PQ_Clear_SRAM_Table_Index(void)
{
    if (gbPQBinEnable)
    {
        MDrv_PQBin_Clear_SRAM_Table_Index();
    }
}

void MDrv_PQ_Reset(void)
{
    _PQ_Mutex = -1;
}

unsigned char MDrv_PQ_GetMatchSoruceType(PQ_WIN eWindow, MS_PQ_SrcType_Info *pSrcTypeInfo,
                                         short unsigned int *pu16SrcType)
{
    unsigned char bRet = FALSE;
    short unsigned int i;
    short unsigned int u16SrcType = 0xFFFF;
    short unsigned int u16FirstDeviceMath = 0xFFFF;

    if (gstPqSrcTypeCfg.pSrcTypeInfoTbl && gstPqSrcTypeCfg.u16SrcTypeNum)
    {
        for (i = 0; i < gstPqSrcTypeCfg.u16SrcTypeNum; i++)
        {
            if (u16FirstDeviceMath == 0xFFFF && pSrcTypeInfo->u8Device == gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u8Device)
            {
                u16FirstDeviceMath = i;
            }

            if (pSrcTypeInfo->u8Device == gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u8Device
                && pSrcTypeInfo->u8Interface == gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u8Interface
                && pSrcTypeInfo->u16Width == gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u16Width
                && pSrcTypeInfo->u16Height == gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u16Height)
            {
                u16SrcType = i;
                break;
            }
        }

        if (u16SrcType == 0xFFFF)
        {
            u16SrcType = u16FirstDeviceMath;

            if (pSrcTypeInfo->u8Device >= PQ_SRCTYPE_DEVICE_TTL && pSrcTypeInfo->u8Device <= PQ_SRCTYPE_DEVICE_SRGB)
            {
                for (i = 0; i < gstPqSrcTypeCfg.u16SrcTypeNum; i++)
                {
                    if (pSrcTypeInfo->u8Device == gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u8Device
                        && pSrcTypeInfo->u8Interface == gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u8Interface)
                    {
                        break;
                    }
                }
            }
            else
            {
                for (i = 0; i < gstPqSrcTypeCfg.u16SrcTypeNum; i++)
                {
                    if (pSrcTypeInfo->u8Device == gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u8Device
                        && pSrcTypeInfo->u16Width == gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u16Width
                        && pSrcTypeInfo->u16Height == gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u16Height && gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u8Interface == 0)
                    {
                        break;
                    }
                }
            }

            if (i < gstPqSrcTypeCfg.u16SrcTypeNum)
            {
                u16SrcType = i;
            }
        }

        *pu16SrcType = u16SrcType;
        bRet         = TRUE;
    }

    return bRet;
}

unsigned char MDrv_PQ_InitSourceTypeTable(PQ_WIN eWindow)
{
    short unsigned int i, u16PnlNum;
    unsigned char bRet = FALSE;
    MS_PQBin_SourceLUT_Info stPqBinSrcLutInfo;
    unsigned char u8SourceInfoBuf[6];
    MS_PQBin_Header_Info *pPqBinHeader = &stPQBinHeaderInfo[PQ_BIN_STD_MAIN];

    u16PnlNum = MDrv_PQBin_GetSourceLutPnlNum(pPqBinHeader);

    if (u16PnlNum == 1)
    {
        MDrv_PQBin_GetSourceLut(pPqBinHeader, 0, &stPqBinSrcLutInfo);

        if (stPqBinSrcLutInfo.u16SourceNum > gstPqSrcTypeCfg.u16SrcTypeNum)
        {
            if (gstPqSrcTypeCfg.pSrcTypeInfoTbl)
            {
                CamOsMemRelease(gstPqSrcTypeCfg.pSrcTypeInfoTbl);
                gstPqSrcTypeCfg.pSrcTypeInfoTbl = NULL;
            }

            gstPqSrcTypeCfg.pSrcTypeInfoTbl = CamOsMemAlloc(sizeof(MS_PQ_SrcType_Info) * stPqBinSrcLutInfo.u16SourceNum);
            gstPqSrcTypeCfg.u16SrcTypeNum   = stPqBinSrcLutInfo.u16SourceNum;
        }

        if (gstPqSrcTypeCfg.pSrcTypeInfoTbl)
        {
            for (i = 0; i < stPqBinSrcLutInfo.u16SourceNum; i++)
            {
                short unsigned int u16TblIdx;

                MDrv_PQ_SetSrcType(PQ_MAIN_WINDOW, i);
                u16TblIdx = MDrv_PQ_GetTableIndex(PQ_MAIN_WINDOW, 0);
                MDrv_PQ_LoadTableData(PQ_MAIN_WINDOW, u16TblIdx, 0, u8SourceInfoBuf, sizeof(u8SourceInfoBuf));

                gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u8Device    = u8SourceInfoBuf[0];
                gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u8Interface = u8SourceInfoBuf[1];
                gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u16Width =
                    (short unsigned int)u8SourceInfoBuf[2] | ((short unsigned int)u8SourceInfoBuf[3] << 8);
                gstPqSrcTypeCfg.pSrcTypeInfoTbl[i].u16Height =
                    (short unsigned int)u8SourceInfoBuf[4] | ((short unsigned int)u8SourceInfoBuf[5] << 8);
            }
            bRet = TRUE;
        }
        else
        {
            DispPqBinPrintf("%s %d, Allocate SrcTypeInfo Table Fail\n", __FUNCTION__, 357);
        }
    }
    else
    {
        DispPqBinPrintf("%s %d, PnlNum:%d more than 1\n", __FUNCTION__, 336, u16PnlNum);
    }

    return bRet;
}

unsigned char MDrv_PQ_Init(MS_PQ_Init_Info *pstPQInitInfo, void *pCtx)
{
    PQTABLE_INFO PQTableInfo;
    unsigned char i;
    unsigned char u8ID;

    pHpqCtx = pCtx;

    memset(&PQTableInfo, 0, sizeof(PQTableInfo));

    _status.bIsInitialized = TRUE;
    _status.bIsRunning     = TRUE;

    _MDrv_PQ_Clear_SRAM_Table_Index();

    if (pstPQInitInfo->u8PQBinCnt)
    {
        DispPqBinPrintf("Start PQ Bin Init \n");
        gbPQBinEnable = 1;
        MDrv_PQBin_SetDisplayType(PQ_BIN_DISPLAY_ONE, MAIN_WINDOW);
        MDrv_PQBin_SetPanelID(0, MAIN_WINDOW);

        for (i = 0; i < MAX_PQ_BIN_NUM; i++)
        {
            if (pstPQInitInfo->stPQBinInfo[i].PQ_Bin_BufSize > 0)
            {
                u8ID = pstPQInitInfo->stPQBinInfo[i].u8PQID;
                DispPqBinPrintf("u8ID=%d \n", u8ID);
                stPQBinHeaderInfo[u8ID].u8BinID            = (unsigned char)pstPQInitInfo->stPQBinInfo[i].u8PQID;
                stPQBinHeaderInfo[u8ID].u32BinStartAddress = (long unsigned int)(pstPQInitInfo->stPQBinInfo[i].PQBin_PhyAddr);
                MDrv_PQBin_Parsing(&stPQBinHeaderInfo[u8ID]);
                MDrv_PQBin_LoadCommTable((short unsigned int)MDrv_PQBin_GetPanelIdx(PQ_MAIN_WINDOW),
                                         &stPQBinHeaderInfo[u8ID]);
            }
            else
            {
                DispPqBinPrintf("MDrv_PQ_Init()  Error: idx:%d PQ_Bin_BufSize < 0 !!  \r\n", i);
            }
        }
    }
    else
    {
        gbPQBinEnable = 1;
    }

    return TRUE;
}

void MDrv_PQ_DesideSrcType(PQ_WIN eWindow, PQ_INPUT_SOURCE_TYPE enInputSourceType)
{
    _enInputSourceType[eWindow]       = enInputSourceType;
    _u16PQSrcType[eWindow]            = QM_InputSourceToIndex(eWindow, enInputSourceType);
    _u16PQSrcType_DBK_Detect[eWindow] = _u16PQSrcType[eWindow];
    PQTAB_DBG(DispPqBinPrintf("[PQ_DesideSrcType] window=%u, enInputSrcType=%u, SrcType=%u\r\n", eWindow,
                              enInputSourceType, _u16PQSrcType[eWindow]));

    Hal_PQ_set_sourceidx(eWindow, _u16PQSrcType[eWindow]);
}

unsigned char MDrv_PQ_Set_DisplayType_Main(short unsigned int u16DisplayWidth, PQ_DISPLAY_TYPE enDisplaType,
                                           unsigned char bSkipCommTable)
{
    UNUSED(u16DisplayWidth);
    UNUSED(enDisplaType);
    UNUSED(bSkipCommTable);
    return FALSE;
}

unsigned char MDrv_PQ_Set_DisplayType_Dspy(short unsigned int u16DisplayWidth, PQ_DISPLAY_TYPE enDisplaType,
                                           unsigned char bSkipCommTable)
{
    UNUSED(u16DisplayWidth);
    UNUSED(enDisplaType);
    UNUSED(bSkipCommTable);
    return FALSE;
}

void MDRv_PQ_Check_Type(PQ_WIN eWindow, PQ_CHECK_TYPE EnCheck)
{
    if (eWindow == PQ_MAIN_WINDOW)
    {
        if (gbPQBinEnable)
        {
        }
    }
}

void MDRv_PQ_Set_CmdqCfg(PQ_WIN eWindow, unsigned char bEnCMDQ, unsigned char u8FmCnt, unsigned char bFire)
{
    if (eWindow == PQ_MAIN_WINDOW)
    {
        if (gbPQBinEnable)
        {
        }
    }
}

short unsigned int MDrv_PQ_GetIPRegCount(short unsigned int u16PQIPIdx)
{
    return 0;
}

short unsigned int MDrv_PQ_GetIPRegCount_Sub(short unsigned int u16PQIPIdx)
{
    return 0;
}

void MDrv_PQ_LoadSettingByData(PQ_WIN eWindow, unsigned char u8PQIPIdx, unsigned char *pData,
                               short unsigned int u16DataSize)
{
    if (eWindow == PQ_MAIN_WINDOW)
    {
        if (gbPQBinEnable)
        {
        }
    }
}

void MDrv_PQ_LoadSettings(PQ_WIN eWindow)
{
    if (eWindow == PQ_MAIN_WINDOW)
    {
        if (gbPQBinEnable)
        {
            MDrv_PQBin_LoadTableBySrcType(_u16PQSrcType[eWindow], PQ_BIN_IP_ALL,
                                          (short unsigned int)MDrv_PQBin_GetPanelIdx(PQ_MAIN_WINDOW),
                                          &stPQBinHeaderInfo[PQ_BIN_STD_MAIN]);
        }
    }
}

void MDrv_PQ_LoadTable(PQ_WIN eWindow, short unsigned int u16TabIdx, short unsigned int u16PQIPIdx)
{
    if (eWindow == PQ_MAIN_WINDOW)
    {
        if (gbPQBinEnable)
        {
            MDrv_PQBin_LoadTable((short unsigned int)MDrv_PQBin_GetPanelIdx(PQ_MAIN_WINDOW), u16TabIdx, u16PQIPIdx,
                                 &stPQBinHeaderInfo[PQ_BIN_STD_MAIN]);
        }
    }
    else if (eWindow == PQ_DSPY_WINDOW)
    {
        DispPqBinPrintf("MDrv_PQ_LoadTable for  PQ_DSPY_WINDOW \r\n");
    }
}

void MDrv_PQ_LoadTableData(PQ_WIN eWindow, short unsigned int u16TabIdx, short unsigned int u16PQIPIdx,
                           unsigned char *pTable, short unsigned int u16TableSize)
{
    if (eWindow == PQ_MAIN_WINDOW)
    {
        if (gbPQBinEnable)
        {
            MDrv_PQBin_LoadTableData((short unsigned int)MDrv_PQBin_GetPanelIdx(PQ_MAIN_WINDOW), u16TabIdx, u16PQIPIdx,
                                     &stPQBinHeaderInfo[PQ_BIN_STD_MAIN], pTable, u16TableSize);
        }
    }
}

void MDrv_PQ_SetSrcType(PQ_WIN eWindow, short unsigned int u16SrcType)
{
    _u16PQSrcType[eWindow] = u16SrcType;
}

short unsigned int MDrv_PQ_GetSrcType(PQ_WIN eWindow)
{
    return _u16PQSrcType[eWindow];
}

short unsigned int MDrv_PQ_GetPnlNum(PQ_WIN eWindow)
{
    return MDrv_PQBin_GetSourceLutPnlNum(&stPQBinHeaderInfo[PQ_BIN_STD_MAIN]);
}

void MDrv_PQ_SetPnlId(PQ_WIN eWindow, short unsigned int u16PnlId)
{
    MDrv_PQBin_SetPanelID((unsigned char)u16PnlId, eWindow);
}

short unsigned int MDrv_PQ_GetTableIndex(PQ_WIN eWindow, short unsigned int u16IPIdx)
{
    unsigned char u16TabIdx = 0;

    if (eWindow == PQ_MAIN_WINDOW)
    {
        if (gbPQBinEnable)
        {
            u16TabIdx = (unsigned char)MDrv_PQBin_GetTableIndex(_u16PQSrcType[eWindow], u16IPIdx,
                                                                (short unsigned int)MDrv_PQBin_GetPanelIdx(PQ_MAIN_WINDOW),
                                                                &stPQBinHeaderInfo[PQ_BIN_STD_MAIN]);
        }
        else
        {
            u16TabIdx = 0;
        }
    }

    return u16TabIdx;
}
