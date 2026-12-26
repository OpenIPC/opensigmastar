#ifndef _HAL_JPE_DEFS_H_
#define _HAL_JPE_DEFS_H_

typedef struct HAL_JPE_DEFS_EncParams_s HAL_JPE_DEFS_EncParams_t;
typedef struct HAL_JPE_DEFS_EncTask_s HAL_JPE_DEFS_EncTask_t;
typedef struct HAL_JPE_DEFS_FrameCfgParams_s HAL_JPE_DEFS_FrameCfgParams_t;
typedef struct HAL_JPE_DEFS_IfbcParams_s HAL_JPE_DEFS_IfbcParams_t;
typedef struct HAL_JPE_DEFS_InputInfo_s HAL_JPE_DEFS_InputInfo_t;
typedef struct HAL_JPE_DEFS_JpeBuffer_s HAL_JPE_DEFS_JpeBuffer_t;
typedef struct HAL_JPE_DEFS_JpeRoiDataParams_s HAL_JPE_DEFS_JpeRoiDataParams_t;
typedef struct HAL_JPE_DEFS_RcParams_s HAL_JPE_DEFS_RcParams_t;
typedef struct HAL_JPE_DEFS_RegParams_s HAL_JPE_DEFS_RegParams_t;
typedef struct HAL_JPE_DEFS_ResolutionParams_s HAL_JPE_DEFS_ResolutionParams_t;
typedef struct HAL_JPE_DEFS_RoiParams_s HAL_JPE_DEFS_RoiParams_t;
typedef struct HAL_JPE_DEFS_RstMarkerParams_s HAL_JPE_DEFS_RstMarkerParams_t;
typedef struct HAL_JPE_DEFS_UserDataParams_s HAL_JPE_DEFS_UserDataParams_t;
typedef struct HAL_JPE_REG_RegTable_s HAL_JPE_REG_RegTable_t;

#include "drv_types.h"
#include "hal_jpe_reg.h"
#include "mhve_def.h"

typedef enum
{
    E_JPE_RAW_YUYV = 0,
    E_JPE_RAW_YVYU = 1,
    E_JPE_RAW_N_V12 = 3,
    E_JPE_RAW_N_V21 = 4,
} E_JPE_RAW_FORMAT;

typedef enum
{
    E_JPE_RCMOD_CQP = 0,
    E_JPE_RCMOD_CBR = 1,
    E_JPE_RCMOD_VBR = 2,
} E_JPE_RCMOD;

struct HAL_JPE_DEFS_JpeBuffer_s
{
    void *pVirAddr;
    uint64 uMiuAddr;
    uint32 uBufSize;
};

typedef struct HAL_JPE_DEFS_JpeBuffer_s HAL_JPE_DEFS_JpeBuffer_t;

struct HAL_JPE_DEFS_ResolutionParams_s
{
    E_JPE_RAW_FORMAT eRawFormat;
    uint32 u32Width;
    uint32 u32Height;
    uint32 u32CropW;
    uint32 u32CropH;
    uint32 u32CropOffsetX;
    uint32 u32CropOffsetY;
};

typedef struct HAL_JPE_DEFS_ResolutionParams_s HAL_JPE_DEFS_ResolutionParams_t;

struct HAL_JPE_DEFS_RcParams_s
{
    E_JPE_RCMOD eRCMod;
    uint8 u8YQTable[64];
    uint8 u8CQTable[64];
    uint8 u8QFactor;
    uint8 u8MaxQFactor;
    uint8 u8MinQFactor;
    uint32 u32BitRate;
    uint32 u32FrmRateNum;
    uint32 u32FrmRateDen;
    int32 s32InitialDelay;
    int32 s32BufLevel;
    int32 s32ChangPos;
};

typedef struct HAL_JPE_DEFS_RcParams_s HAL_JPE_DEFS_RcParams_t;

struct HAL_JPE_DEFS_FrameCfgParams_s
{
    int32 iQfOffset;
    uint32 uFrmSizeThr;
};

typedef struct HAL_JPE_DEFS_FrameCfgParams_s HAL_JPE_DEFS_FrameCfgParams_t;

struct HAL_JPE_DEFS_IfbcParams_s
{
    uint8 u8Enable;
    uint8 u8McuSmoothWin;
    uint8 u8AdjustSetupInc;
    uint8 u8AdjustSetupDec;
    uint8 u8AcForceZeroEndPosL;
    uint8 u8AcForceZeroEndPosC;
    uint8 u8BitsPerMcuThr;
    uint16 u16TargetBitsPerMcu;
    uint32 u32StartMcuPos;
    uint32 u32TargetSize;
};

typedef struct HAL_JPE_DEFS_IfbcParams_s HAL_JPE_DEFS_IfbcParams_t;

struct HAL_JPE_DEFS_JpeRoiDataParams_s
{
    uint16 u16McuLeftTopX;
    uint16 u16McuLeftTopY;
    uint16 u16McuRightBottomX;
    uint16 u16McuRightBottomY;
};

typedef struct HAL_JPE_DEFS_JpeRoiDataParams_s HAL_JPE_DEFS_JpeRoiDataParams_t;

struct HAL_JPE_DEFS_RoiParams_s
{
    HAL_JPE_DEFS_JpeRoiDataParams_t stJpeRoiData[16];
    uint32 u32RoiLevel;
    uint16 u16RoiEnableBitMask;
};

typedef struct HAL_JPE_DEFS_RoiParams_s HAL_JPE_DEFS_RoiParams_t;

struct HAL_JPE_DEFS_UserDataParams_s
{
    uint8 *pUserData;
    uint32 uUserDataSize;
};

typedef struct HAL_JPE_DEFS_UserDataParams_s HAL_JPE_DEFS_UserDataParams_t;

struct HAL_JPE_DEFS_RstMarkerParams_s
{
    uint32 u32RestartInterval;
    uint32 u32RestartIntervalRowCount;
    uint8 u8RstIrqEnable;
};

typedef struct HAL_JPE_DEFS_RstMarkerParams_s HAL_JPE_DEFS_RstMarkerParams_t;

struct HAL_JPE_DEFS_EncParams_s
{
    HAL_JPE_DEFS_ResolutionParams_t stJpeResolutionParams;
    HAL_JPE_DEFS_RcParams_t stJpeRcParams;
    HAL_JPE_DEFS_FrameCfgParams_t stJpeFrameCfgParams;
    HAL_JPE_DEFS_IfbcParams_t stJpeIfbcParams;
    HAL_JPE_DEFS_UserDataParams_t stUserDataParams;
    HAL_JPE_DEFS_RstMarkerParams_t stJpeRstMarkerParams;
    HAL_JPE_DEFS_RoiParams_t stJpeRoiParams;
    uint8 u8CompressEnable;
    int (*pJpeFlushFunc)(void *, u32);
    uint8 u8HeaderRemove;
    u32 u32ParamsOperation;
};

typedef struct HAL_JPE_DEFS_EncParams_s HAL_JPE_DEFS_EncParams_t;

struct HAL_JPE_DEFS_InputInfo_s
{
    input_mode_e eInBufMode;
    uint32 u32Pitch;
    HAL_JPE_DEFS_JpeBuffer_t stInBufY;
    HAL_JPE_DEFS_JpeBuffer_t stInBufC;
    uint32 u32FrameIdx;
    uint16 u16RingBufStartline;
    uint16 u16RingBufHeight;
    uint8 u8DynamicImiEnable;
    uint8 u8DeCompressEnable;
};

typedef struct HAL_JPE_DEFS_InputInfo_s HAL_JPE_DEFS_InputInfo_t;

struct HAL_JPE_DEFS_EncTask_s
{
    u8 u8Used;
    void *pCmdqInterface;
    u32 u32CmdqCount;
    u8 u8Droped;
    u8 u8FrameQf;
    s32 s32CtxId;
    u32 u32TaskIdx;
    HAL_JPE_DEFS_InputInfo_t stInputInfo;
    HAL_JPE_DEFS_JpeBuffer_t stOutputBuffer;
    HAL_JPE_DEFS_JpeBuffer_t stDumpRegBuf;
    HAL_JPE_DEFS_JpeBuffer_t stQTableBuf;
    HAL_JPE_DEFS_JpeBuffer_t stJpeRoiBuf;
    u32 u32HeaderLen;
    u64 u64FrmNum;
    u8 u8LoadQns;
    u8 u8OneEsRingEnable;
    HAL_JPE_DEFS_JpeBuffer_t stJpeHeaderBuffer;
    int (*pJpeFlushFunc)(void *, unsigned int);
    void *pstTaskInfo;
    u8 u8HeaderRemove;
    u8 u8RstIrqEnable;
    u32 u32RstRowCnt;
    u32 u32FrmSizeThr;
    u32 u32UserDataSize;
    u16 u16RoiBitFlag;
    HAL_JPE_DEFS_ResolutionParams_t stResParam;
};

typedef struct HAL_JPE_DEFS_EncTask_s HAL_JPE_DEFS_EncTask_t;

struct HAL_JPE_DEFS_RegParams_s
{
    u32 u32JpeClkCycle[2];
    u64 u64OneEsRingEntryMiuAddr;
    u64 u64QnsTableMiuAddr;
    u32 u32MagicNum;
    u8 u8JpeHandShakeEnable;
    u8 u8JpeTimeOutIrqEnable;
    u8 u8JpeHwCycleEnable;
    u8 u8RgnAttached;
    HAL_JPE_REG_RegTable_t stJpeTable;
};

typedef struct HAL_JPE_DEFS_RegParams_s HAL_JPE_DEFS_RegParams_t;

typedef enum
{
    E_JPE_HAL_IRQ_FRAME_DONE = 1,
    E_JPE_HAL_IRQ_BSPOBUF_FULL = 2,
    E_JPE_HAL_IRQ_BSPOBUF_RST = 4,
    E_JPE_HAL_IRQ_TXIP_TIMEOUT = 8,
    E_JPE_HAL_IRQ_IMI_OVERFLOW = 16,
    E_JPE_HAL_IRQ_ENTRY_ERROR = 32,
    E_JPE_HAL_IRQ_BSP_OVERFLOW = 64,
    E_JPE_HAL_IRQ_ALL = 127,
} E_JPE_HAL_IRQ;

#endif
