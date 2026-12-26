#ifndef _HAL_DISP_IRQ_H_
#define _HAL_DISP_IRQ_H_

typedef struct HAL_DISP_IRQ_DeviceStatus_s HAL_DISP_IRQ_DeviceStatus_t;

#include "mi_common_datatype.h"

typedef enum
{
    E_HAL_DISP_IRQ_IOCTL_ENABLE = 0,
    E_HAL_DISP_IRQ_IOCTL_GET_FLAG = 1,
    E_HAL_DISP_IRQ_IOCTL_CLEAR = 2,
    E_HAL_DISP_IRQ_IOCTL_GET_ID = 3,
    E_HAL_DISP_IRQ_IOCTL_LCD_ENABLE = 4,
    E_HAL_DISP_IRQ_IOCTL_LCD_GET_FLAG = 5,
    E_HAL_DISP_IRQ_IOCTL_LCD_CLEAR = 6,
    E_HAL_DISP_IRQ_IOCTL_LCD_GET_ID = 7,
    E_HAL_DISP_IRQ_IOCTL_DMA_ENABLE = 8,
    E_HAL_DISP_IRQ_IOCTL_DMA_GET_FLAG = 9,
    E_HAL_DISP_IRQ_IOCTL_DMA_CLEAR = 10,
    E_HAL_DISP_IRQ_IOCTL_DMA_GET_ID = 11,
    E_HAL_DISP_IRQ_IOCTL_TIMEZONE_SUPPORTED = 12,
    E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_ID = 13,
    E_HAL_DISP_IRQ_IOCTL_TIMEZONE_ENABLE = 14,
    E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_FLAG = 15,
    E_HAL_DISP_IRQ_IOCTL_TIMEZONE_CLEAR = 16,
    E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_STATUS = 17,
    E_HAL_DISP_IRQ_IOCTL_VGA_HPD_SUPPORTED = 18,
    E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_ID = 19,
    E_HAL_DISP_IRQ_IOCTL_VGA_HPD_ENABLE = 20,
    E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_FLAG = 21,
    E_HAL_DISP_IRQ_IOCTL_VGA_HPD_CLEAR = 22,
    E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_STATUS = 23,
    E_HAL_DISP_IRQ_IOCTL_NUM = 24,
} HAL_DISP_IRQ_IoCtlType_e;

typedef enum
{
    E_HAL_DISP_IRQ_TYPE_NONE = 0,
    E_HAL_DISP_IRQ_TYPE_INPORT_VSYNC = 1,
    E_HAL_DISP_IRQ_TYPE_INPORT_VDE = 2,
    E_HAL_DISP_IRQ_TYPE_VS1_BY_FIELD = 4,
    E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE = 16,
    E_HAL_DISP_IRQ_TYPE_TIMEZONE_VS_POSITIVE = 32,
    E_HAL_DISP_IRQ_TYPE_TIMEZONE_FPLL_UNLOCK = 64,
    E_HAL_DISP_IRQ_TYPE_TIMEZONE_FPLL_LOCKED = 128,
    E_HAL_DISP_IRQ_TYPE_VGA_HPD_ON = 65536,
    E_HAL_DISP_IRQ_TYPE_VGA_HPD_OFF = 131072,
    E_HAL_DISP_IRQ_TYPE_VGA_FIFOFULL = 262144,
    E_HAL_DISP_IRQ_TYPE_VGA_FIFOEMPTY = 524288,
    E_HAL_DISP_IRQ_TYPE_CVBS_HPD_ON = 1048576,
    E_HAL_DISP_IRQ_TYPE_CVBS_HPD_OFF = 2097152,
    E_HAL_DISP_IRQ_TYPE_DMA_REGSETFAIL = 16777216,
    E_HAL_DISP_IRQ_TYPE_DMA_FIFOFULL = 33554432,
    E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON = 67108864,
    E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF = 134217728,
    E_HAL_DISP_IRQ_TYPE_DMA_REALDONE = 268435456,
    E_HAL_DISP_IRQ_TYPE_DMA_DONE = 536870912,
    E_HAL_DISP_IRQ_TYPE_DMA_MISC = 1073741824,
    E_HAL_DISP_IRQ_TYPE_DMA_TRIG_FAIL = 0x80000000,
} HAL_DISP_IRQ_Type_e;

typedef enum
{
    E_HAL_DISP_IRQ_TYPE_LCD_NONE = 0,
    E_HAL_DISP_IRQ_TYPE_LCD_FRM_END = 1,
    E_HAL_DISP_IRQ_TYPE_LCD_IDX_RDY = 2,
    E_HAL_DISP_IRQ_TYPE_LCD_CMD_RDY = 4,
    E_HAL_DISP_IRQ_TYPE_LCD_FLM = 512,
} HAL_DISP_IRQ_LcdIrqType_e;

struct HAL_DISP_IRQ_DeviceStatus_s
{
    MI_U16 u16LockStatus[2];
    MI_U16 u16PhaseErr[2];
    MI_U16 u16FreqErr[2];
    MI_U16 u16DacAffStatus;
};

typedef struct HAL_DISP_IRQ_DeviceStatus_s HAL_DISP_IRQ_DeviceStatus_t;

typedef struct
{
    MI_U32 u32IrqFlags;
    MI_U64 u64TimeStamp[4];
} HAL_DISP_IRQ_TimeZoneStatus_t;

typedef struct
{
    HAL_DISP_IRQ_IoCtlType_e enIoctlType;
    HAL_DISP_IRQ_Type_e enIrqType;
    HAL_DISP_IRQ_LcdIrqType_e enLcdIrqType;
    void *pDispCtx;
    void *pParam;
} HAL_DISP_IRQ_IoctlConfig_t;

typedef struct
{
    MI_U32 u32FifoFullCnt;
    MI_U32 u32RcmdHitCnt;
    MI_U32 u32Error;
    MI_U64 u64FFTimeStamp;
    MI_U64 u64RcmdHitTimeStamp;
    MI_U64 u64ErrTimeStamp;
} HAL_DISP_IRQ_VidLayerWorkingHist_t;

typedef struct
{
    MI_U64 u64VsCnt;
    MI_U64 u64ChangeTimingCnt;
    MI_U64 u64TimeStamp;
    MI_U64 u64ChangeTimingTimeStamp;
    HAL_DISP_IRQ_VidLayerWorkingHist_t stVidLayerHist[1];
} HAL_DISP_IRQ_DevWorkingHist_t;

typedef struct
{
    MI_U8 u8Deviceused;
    MI_U8 u8VidLayerEn[1];
    MI_U8 u8bStartTimegen;
} HAL_DISP_IRQ_DevWorkingStatus_t;

typedef enum
{
    E_HAL_DISP_IRQ_TIMEZONE_FPLL_ST_DISABLE = 0,
    E_HAL_DISP_IRQ_TIMEZONE_FPLL_ST_LOCKING = 1,
    E_HAL_DISP_IRQ_TIMEZONE_FPLL_ST_LOCKED = 2,
    E_HAL_DISP_IRQ_TIMEZONE_FPLL_ST_STATBLE = 3,
    E_HAL_DISP_IRQ_TIMEZONE_FPLL_ST_FREE = 4,
} HAL_DISP_IRQ_TimeZoneFpllStatus_e;

typedef struct
{
    MI_U64 u64UnLockRstCnt;
    MI_U64 u64PhaseErrRstCnt;
    MI_U64 u64FpllLostLockCnt;
    MI_U64 u64UnLockRstTime;
    MI_U64 u64PhaseErrRstTime;
    MI_U64 u64FpllLostLockTime;
    MI_U64 u64FpllStableTime;
} HAL_DISP_IRQ_FpllWorkingHist_t;

typedef struct
{
    HAL_DISP_IRQ_TimeZoneFpllStatus_e enFpllStm;
    MI_U8 u8FpllLocked;
    MI_U8 u8FpllEn;
    MI_U8 u8FpllLockedIrqEn;
    MI_U8 u8FpllUnLockIrqEn;
    MI_U32 u32UnstableFrmCnt;
    MI_U32 u32PhaseErrCnt;
    MI_U32 u32LockedFrmCnt;
} HAL_DISP_IRQ_FpllWorkingStatus_t;

typedef struct
{
    MI_U64 u64TimeStamp[4];
    MI_U64 u64TimeStamp_Vde0;
    MI_U64 u64fps;
    MI_U64 u64VDeDoneCnt;
    MI_U64 u64VSCnt;
    MI_U64 u64FpllUnlockCnt;
    MI_U64 u64FplllockCnt;
} HAL_DISP_IRQ_TimeZoneWorkingHist_t;

typedef struct
{
    MI_U8 u8TimeZoneused;
    MI_U32 u32IrqFlags;
} HAL_DISP_IRQ_TimeZoneWorkingStatus_t;

typedef struct
{
    MI_U64 u64HPDonCnt;
    MI_U64 u64HPDoffCnt;
    MI_U64 u64affCnt;
    MI_U64 u64afeCnt;
    MI_U64 u64DacRstCnt;
    MI_U64 u64TimeStamp[4];
} HAL_DISP_IRQ_VgaWorkingHist_t;

typedef struct
{
    MI_U8 u8Vgaused;
    MI_U8 u8DacSwEn;
    MI_U8 u8DacMute;
    MI_U8 u8DacRst;
    MI_U32 u32DacBindDev;
} HAL_DISP_IRQ_VgaWorkingStatus_t;

typedef struct
{
    MI_U32 u32HPDonCnt;
    MI_U32 u32HPDoffCnt;
    MI_U64 u64TimeStamp[2];
} HAL_DISP_IRQ_CvbsWorkingHist_t;

typedef struct
{
    MI_U8 u8Cvsbused;
} HAL_DISP_IRQ_CvbsWorkingStatus_t;

typedef struct
{
    MI_U64 u64TimeStamp;
} HAL_DISP_IRQ_LcdWorkingHist_t;

typedef struct
{
    MI_U8 u8Lcdused;
} HAL_DISP_IRQ_LcdWorkingStatus_t;

typedef struct
{
    MI_U64 u64FrDoneCnt;
    MI_U64 u64FrActCnt;
    MI_U64 u64FrTrigCnt;
    MI_U64 u64affCnt;
    MI_U64 u64SetFailCnt;
    MI_U64 u64TrigFailCnt;
    MI_U64 u64DoubleVsyncCnt;
    MI_U64 u64DmaRstCnt;
    MI_U64 u64OverWriteCnt;
    MI_U64 u64CmdFIFOEmptyCnt;
    MI_U64 u64TimeStamp[11];
} HAL_DISP_IRQ_DmaWorkingHist_t;

typedef struct
{
    MI_U8 u8Dmaused;
    MI_U8 u8DmaBindDevSrc;
    MI_U8 u8DmaBindDevDst;
    MI_U8 u8bRstWdma;
    MI_U8 u8bDmaIdle;
    MI_U16 u16Crc16Md;
    MI_U32 u32CRC16[3];
    MI_U8 u8DmaDvStop;
} HAL_DISP_IRQ_DmaWorkingStatus_t;

typedef struct
{
    HAL_DISP_IRQ_DevWorkingHist_t stDevHist[1];
    HAL_DISP_IRQ_TimeZoneWorkingHist_t stTimeZoneHist[1];
    HAL_DISP_IRQ_DmaWorkingHist_t stDmaHist[0];
    HAL_DISP_IRQ_VgaWorkingHist_t stVgaHist;
    HAL_DISP_IRQ_CvbsWorkingHist_t stCvbsHist;
    HAL_DISP_IRQ_LcdWorkingHist_t stLcdHist;
    HAL_DISP_IRQ_FpllWorkingHist_t stFpllHist[2];
} HAL_DISP_IRQ_WorkingHist_t;

typedef struct
{
    HAL_DISP_IRQ_DevWorkingStatus_t stDevStatus[1];
    HAL_DISP_IRQ_TimeZoneWorkingStatus_t stTimeZoneStatus[1];
    HAL_DISP_IRQ_DmaWorkingStatus_t stDmaStatus[0];
    HAL_DISP_IRQ_VgaWorkingStatus_t stVgaStatus;
    HAL_DISP_IRQ_CvbsWorkingStatus_t stCvbsStatus;
    HAL_DISP_IRQ_LcdWorkingStatus_t stLcdStatus;
    HAL_DISP_IRQ_FpllWorkingStatus_t stFpllStatus[2];
} HAL_DISP_IRQ_WorkingStatus_t;

typedef struct
{
    HAL_DISP_IRQ_WorkingHist_t stWorkingHist;
    HAL_DISP_IRQ_WorkingStatus_t stWorkingStatus;
} HAL_DISP_IRQ_StatusHist_t;

extern HAL_DISP_IRQ_StatusHist_t g_stDispIrqHist;

MI_U8 HAL_DISP_IRQ_IoCtl(HAL_DISP_IRQ_IoctlConfig_t *pCfg);

void HAL_DISP_IRQ_SetDevIntClr(MI_U32 u32DevId, MI_U16 val);

void HAL_DISP_IRQ_Init(void);

MI_U32 HAL_DISP_IRQ_SetFps(MI_U64 u64Time, MI_U64 u64OriTime, MI_U32 u32DoneCount);

void HAL_DISP_IRQ_SetDmaTriggerCount(MI_U8 u8Reset, MI_U32 u32DevId);

#endif
