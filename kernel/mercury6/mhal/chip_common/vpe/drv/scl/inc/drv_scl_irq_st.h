#ifndef _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_IRQ_ST_H_
#define _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_IRQ_ST_H_


typedef enum
{
    E_DRV_SCL_IRQ_NONE = 0,
    E_DRV_SCL_IRQ_AFF = 1,
    E_DRV_SCL_IRQ_VSYNC = 2,
    E_DRV_SCL_IRQ_ISPDONE = 4,
    E_DRV_SCL_IRQ_SCDONE = 8,
    E_DRV_SCL_IRQ_ERR = 10,
    E_DRV_SCL_IRQ_VENCFRMST = 16,
    E_DRV_SCL_IRQ_PROCESSCNT = 32,
    E_DRV_SCL_IRQ_PROCESSLATE = 64,
    E_DRV_SCL_IRQ_PROCESSDROP = 128,
    E_DRV_SCL_IRQ_PROCESSDIFF = 256,
    E_DRV_SCL_IRQ_ADDINPORTQUEUE = 16384,
    E_DRV_SCL_IRQ_ADDROTPORTQUEUE = 32768,
    E_DRV_SCL_IRQ_ADDPORT0QUEUE = 65536,
    E_DRV_SCL_IRQ_ADDPORT1QUEUE = 131072,
    E_DRV_SCL_IRQ_ADDPORT2QUEUE = 262144,
    E_DRV_SCL_IRQ_ADDPORT3QUEUE = 524288,
    E_DRV_SCL_IRQ_ADDPORT4QUEUE = 1048576,
    E_DRV_SCL_IRQ_ADDPORT5QUEUE = 2097152,
    E_DRV_SCL_IRQ_MATCHLINE_0 = 16777216,
    E_DRV_SCL_IRQ_MATCHLINE_1 = 33554432,
    E_DRV_SCL_IRQ_MATCHLINE_2 = 67108864,
    E_DRV_SCL_IRQ_MATCHLINE_3 = 134217728,
    E_DRV_SCL_IRQ_MATCHLINE_4 = 268435456,
    E_DRV_SCL_IRQ_MATCHLINE_5 = 536870912,
} DrvSclIrqScIntsType_e;

typedef enum
{
    E_DRV_SCLIRQ_Process_Hist_10 = 0,
    E_DRV_SCLIRQ_Process_Hist_20 = 1,
    E_DRV_SCLIRQ_Process_Hist_30 = 2,
    E_DRV_SCLIRQ_Process_Hist_40 = 3,
    E_DRV_SCLIRQ_Process_Hist_50 = 4,
    E_DRV_SCLIRQ_Process_Hist_60 = 5,
    E_DRV_SCLIRQ_Process_Hist_70 = 6,
    E_DRV_SCLIRQ_Process_Hist_80 = 7,
    E_DRV_SCLIRQ_Process_Hist_90 = 8,
    E_DRV_SCLIRQ_Process_Hist_100 = 9,
    E_DRV_SCLIRQ_Process_Hist_100UP = 10,
    E_DRV_SCLIRQ_Process_Hist_MAX = 11,
} DrvSclIrqProcessHistType_e;

typedef struct
{
    unsigned int u32AffCount;
    unsigned int u32VsyncCount;
    unsigned int u32ISPDoneCount;
    unsigned int u32LineDoneCount[8];
    unsigned int u32PortDoneCount[8];
    unsigned int u32SCLDoneCount;
    unsigned int u32ActiveAddr[8];
    unsigned int u32ActiveTime;
    unsigned int u32ISPTime;
    unsigned int u32BlankingTime;
    unsigned int u32ProcessDiffTime;
    unsigned int u32ProcessDiffDoneTime;
    short unsigned int u16ErrorCount;
    short unsigned int u16FakeErrorCount;
    unsigned char u8Act[8];
    unsigned int u32QueueRCnt[8];
    unsigned int u32QueueWCnt[8];
    short unsigned int u16InProcessCnt;
    short unsigned int u16ProcessFence;
    unsigned char u8ProcessLateCnt;
    unsigned char u8ProcessDropCnt;
} DrvSclIrqStatistic_t;

typedef struct
{
    unsigned int u32DoneCount[8];
    unsigned int u32OriTime[8];
    unsigned int u32Fps[8];
} DrvSclIrqFpsStatistic_t;

#endif
