#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_SRC_DISP_HPQ_INC_PQ_DRV_SCL_PQ_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_SRC_DISP_HPQ_INC_PQ_DRV_SCL_PQ_H_


typedef enum
{
    PQ_DISPLAY_ONE = 0,
    PQ_DISPLAY_PIP = 1,
    PQ_DISPLAY_POP = 2,
} PQ_DISPLAY_TYPE;

typedef struct
{
    unsigned char u8PQID;
    void *pPQBin_AddrVirt;
    long unsigned int PQBin_PhyAddr;
    long unsigned int PQ_Bin_BufSize;
} PQ_Bin_Info;

typedef struct
{
    unsigned char bDDR2;
    long unsigned int u32miu0em_size;
    long unsigned int u32miu1em_size;
    long unsigned int u32DDRFreq;
    unsigned char u8BusWidth;
    short unsigned int u16PnlWidth;
    short unsigned int u16PnlHeight;
    short unsigned int u16Pnl_vtotal;
    short unsigned int u16OSD_hsize;
    unsigned char u8PQBinCnt;
    unsigned char u8PQTextBinCnt;
    PQ_Bin_Info stPQBinInfo[10];
    PQ_Bin_Info stPQTextBinInfo[2];
} MS_PQ_Init_Info;

typedef struct
{
    unsigned char u8Device;
    unsigned char u8Interface;
    short unsigned int u16Width;
    short unsigned int u16Height;
} MS_PQ_SrcType_Info;

typedef struct
{
    short unsigned int u16SrcTypeNum;
    MS_PQ_SrcType_Info *pSrcTypeInfoTbl;
} MS_PQ_SrcType_Config;

typedef struct
{
    unsigned char bIsInitialized;
    unsigned char bIsRunning;
} MS_PQ_Status;

#endif
