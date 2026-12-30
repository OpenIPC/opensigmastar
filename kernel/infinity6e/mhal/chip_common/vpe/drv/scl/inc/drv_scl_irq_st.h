#ifndef _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_IRQ_ST_H_
#define _CHIP_COMMON_VPE_DRV_SCL_INC_DRV_SCL_IRQ_ST_H_

#include "linux/drv_scl_os.h"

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

typedef enum
{
    E_DRV_SCLIRQ_TimeStamp_Vsync = 0,
    E_DRV_SCLIRQ_TimeStamp_ISPDone = 1,
    E_DRV_SCLIRQ_TimeStamp_SCDone = 2,
    E_DRV_SCLIRQ_TimeStamp_Process = 3,
    E_DRV_SCLIRQ_TimeStamp_Late = 4,
    E_DRV_SCLIRQ_TimeStamp_Drop = 5,
    E_DRV_SCLIRQ_TimeStamp_SCDoneWhenLate = 6,
    E_DRV_SCLIRQ_TimeStamp_ProcessWhenLate = 7,
    E_DRV_SCLIRQ_TimeStamp_NUM = 8,
} DrvSclIrqTimeStampType_e;

typedef struct
{
    DrvSclOsDmemBusType_t memVirAddr;
    long unsigned int u32WPoint;
    long unsigned int u32RPoint;
    unsigned char bLock;
    unsigned char bRing;
} DrvSclIrqTimeStampConfig_t;

typedef struct DrvSclIrqTimeStampLinklistHead_s DrvSclIrqTimeStampLinklistHead_t;

struct DrvSclIrqTimeStampLinklistHead_s
{
    DrvSclIrqTimeStampLinklistHead_t *next;
    DrvSclIrqTimeStampLinklistHead_t *prev;
    long long unsigned int u64Val;
    DrvSclIrqTimeStampType_e enType;
};

typedef struct
{
    long unsigned int u32AffCount;
    long unsigned int u32VsyncCount;
    long unsigned int u32ISPDoneCount;
    long unsigned int u32LineDoneCount[4];
    long unsigned int u32PortDoneCount[4];
    long unsigned int u32SCLDoneCount;
    long unsigned int u32ActiveAddr[4];
    long unsigned int u32ActiveTime;
    long unsigned int u32ISPTime;
    long unsigned int u32BlankingTime;
    long unsigned int u32ProcessDiffTime;
    long unsigned int u32ProcessDiffDoneTime;
    short unsigned int u16ErrorCount;
    short unsigned int u16FakeErrorCount;
    unsigned char u8Act[4];
    long unsigned int u32QueueRCnt[4];
    long unsigned int u32QueueWCnt[4];
    short unsigned int u16InProcessCnt;
    short unsigned int u16ProcessFence;
    unsigned char u8ProcessLateCnt;
    unsigned char u8ProcessDropCnt;
} DrvSclIrqStatistic_t;

typedef struct
{
    long unsigned int u32DoneCount[4];
    long unsigned int u32OriTime[4];
    long unsigned int u32Fps[4];
} DrvSclIrqFpsStatistic_t;

#endif
