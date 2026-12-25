#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_JPE_INC_HAL_JPE_DEFS_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_JPE_INC_HAL_JPE_DEFS_H_

#include "../../../common/inc/mhve_def.h"
#include "cam_os_wrapper.h"
#include "hal_jpe_reg.h"

#define JPE_PARAMS_RESOLUTION    (1 << 1)
#define JPE_PARAMS_RC            (1 << 2)
#define JPE_PARAMS_FRAME_CFG     (1 << 3)
#define JPE_PARAMS_RST_INTERVAL  (1 << 4)
#define JPE_PARAMS_FLUSH_FUNC    (1 << 5)
#define JPE_PARAMS_HEADER_REMOVE (1 << 6)
#define JPE_PARAMS_USER_DATA     (1 << 7)
#define JPE_PARAMS_COMPRESS      (1 << 8)

#define JPE_MEM_ALLOC(ptr, size, line)                                       \
    do                                                                       \
    {                                                                        \
        (ptr) = CamOsMemAlloc(size);                                         \
        if ((ptr) != NULL)                                                   \
        {                                                                    \
            g_s32VenMemAllcReleaseCnt++;                                     \
            CamOsMemset((ptr), 0, (size));                                   \
        }                                                                    \
        else                                                                 \
        {                                                                    \
            CamOsPrintf("[%s:%u] MemAlloc ERR\n", __FUNCTION__, (line));     \
        }                                                                    \
    } while (0)

typedef enum
{
    JPE_RAW_YUYV = 0,
    JPE_RAW_YVYU = 1,
    JPE_RAW_NV12 = 3,
    JPE_RAW_NV21 = 4,
} E_JPE_RAW_FORMAT;

typedef enum
{
    JPE_RCMOD_CQP = 0,
    JPE_RCMOD_CBR = 1,
    JPE_RCMOD_VBR = 2,
} E_JPE_RCMOD;

typedef struct
{
    void *pVirAddr;
    uint64 uMiuAddr;
    uint32 uBufSize;
} ST_JpeBuffer;

typedef struct
{
    E_JPE_RAW_FORMAT eRawFormat;
    uint32 u32Width;
    uint32 u32Height;
    uint32 u32CropW;
    uint32 u32CropH;
    uint32 u32CropOffsetX;
    uint32 u32CropOffsetY;
} ST_JpeResolutionParams;

typedef struct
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
} ST_JpeRcParams;

typedef struct
{
    int32 iQfOffset;
    uint32 uFrmSizeThr;
} ST_JpeFrameCfgParams;

typedef struct
{
    uint8 *pUserData;
    uint32 uUserDataSize;
} ST_JpeUserDataParams;

typedef struct
{
    uint32 u32RestartInterval;
    uint32 u32RestartIntervalRowCount;
    uint8 u8RstIrqEnable;
} ST_JpeRstMarkerParams;

typedef struct
{
    ST_JpeResolutionParams stJpeResolutionParams;
    ST_JpeRcParams stJpeRcParams;
    ST_JpeFrameCfgParams stJpeFrameCfgParams;
    ST_JpeUserDataParams stUserDataParams;
    ST_JpeRstMarkerParams stJpeRstMarkerParams;
    uint8 u8CompressEnable;
    int (*pJpeFlushFunc)(void *, u32);
    uint8 u8HeaderRemove;
    u32 u32ParamsOperation;
} ST_JpeEncParams;

typedef struct
{
    input_mode_e eInBufMode;
    uint32 u32Pitch;
    ST_JpeBuffer stInBufY;
    ST_JpeBuffer stInBufC;
    uint32 u32FrameIdx;
    uint16 u16RingBufStartline;
    uint16 u16RingBufHeight;
    uint8 u8DynamicImiEnable;
    uint8 u8DeCompressEnable;
} ST_JpeInputInfo;

typedef struct
{
    u8 u8Used;
    void *pCmdqInterface;
    u32 u32CmdqCount;
    u8 u8Droped;
    u8 u8FrameQf;
    s32 s32CtxId;
    u32 u32TaskIdx;
    ST_JpeInputInfo stInputInfo;
    ST_JpeBuffer stOutputBuffer;
    ST_JpeBuffer stDumpRegBuf;
    ST_JpeBuffer stQTableBuf;
    u32 u32HeaderLen;
    u64 u64FrmNum;
    u8 u8LoadQns;
    u8 u8OneEsRingEnable;
    ST_JpeBuffer stJpeHeaderBuffer;
    int (*pJpeFlushFunc)(void *, unsigned int);
    void *pstTaskInfo;
    u8 u8HeaderRemove;
    u8 u8RstIrqEnable;
    u32 u32RstRowCnt;
    u32 u32FrmSizeThr;
    u32 u32UserDataSize;
    ST_JpeResolutionParams stResParam;
} ST_JpeEncTask;

typedef struct
{
    u32 u32JpeClkCycle[2];
    u64 u64OneEsRingEntryMiuAddr;
    u64 u64QnsTableMiuAddr;
    u32 u32MagicNum;
    u8 u8JpeHandShakeEnable;
    u8 u8JpeTimeOutIrqEnable;
    u8 u8JpeHwCycleEnable;
    u8 u8RgnAttached;
    ST_JpeRegTable stJpeTable;
} ST_JpeRegParams;

typedef enum
{
    JPE_HAL_IRQ_FRAME_DONE = 1,
    JPE_HAL_IRQ_BSPOBUF_FULL = 2,
    JPE_HAL_IRQ_BSPOBUF_RST = 4,
    JPE_HAL_IRQ_TXIP_TIMEOUT = 8,
    JPE_HAL_IRQ_IMI_OVERFLOW = 16,
    JPE_HAL_IRQ_ENTRY_ERROR = 32,
    JPE_HAL_IRQ_ALL = 63,
} E_JPE_HAL_IRQ;

#endif
