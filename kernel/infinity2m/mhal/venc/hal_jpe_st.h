#ifndef _I2M_HAL_JPE_ST_H_
#define _I2M_HAL_JPE_ST_H_

#include "cam_os_wrapper.h"
#include "mhve_def.h"
#include <linux/types.h>

typedef enum
{
    JPE_RAW_YUYV = 0,
    JPE_RAW_YVYU = 1,
    JPE_RAW_NV12 = 3,
    JPE_RAW_NV21 = 4,
} JpeRawFormat_e;

typedef enum
{
    JPE_RCMOD_CQP = 0,
    JPE_RCMOD_CBR = 1,
} JpeRCMod_e;

typedef struct
{
    long unsigned int nAddr;
    long unsigned int nOrigSize;
    long unsigned int nOutputSize;
    u32 nHeaderLen;
} JpeBitstreamInfo_t;

typedef struct
{
    u32 nInBufYAddr;
    u32 nInBufYSize;
    u32 nInBufCAddr;
    u32 nInBufCSize;
    u32 uFrameIdx;
} JpeInBufCfg_t;

typedef struct
{
    u32 nInBufYAddr;
    u32 nInBufYSize;
    u32 nInBufCAddr;
    u32 nInBufCSize;
    u32 uFrameIdx;
} *pJpeInBufCfg;

typedef struct
{
    u32 nHeaderLen;
    u32 nOutBufVirAddr;
    u32 nOutBufPhyAddr;
    u32 nOutBufSize;
    u32 nJpeOutBitOffset;
    u32 nPartialNotifySize;
    long unsigned int nPartialOffset;
    void (*notifyFunc)(long unsigned int, long unsigned int, long unsigned int, short unsigned int);
} JpeOutBufCfg_t;

typedef struct
{
    JpeRCMod_e eRCMod;
    u16 YQTable[64];
    u16 CQTable[64];
    u16 nQScale;
    u16 nQFactor;
    u16 nMaxQFactor;
    u16 nMinQFactor;
    u32 nBitRate;
    u32 nFrmRateNum;
    u32 nFrmRateDen;
    int i_qfoffset;
} JpeRCCfg_t;

typedef struct
{
    input_mode_e eInBufMode;
    JpeRawFormat_e eRawFormat;
    bool nCmdqEnable;
    u32 nCmdqCount;
    u32 nCmdqMultiCmdCount;
    void *nCmdqBuf;
    u32 nWidth;
    u32 nHeight;
    u32 nCropW;
    u32 nCropH;
    u32 nCropOffsetX;
    u32 nCropOffsetY;
    u32 nPitchWidth;
    u32 nRestartRowCount;
    u32 nRestartInterval;
    bool bHeaderRemove;
    bool bHeaderEncodeFlag;
    JpeRCCfg_t tRCCfg;
    unsigned char miuidx;
    JpeInBufCfg_t tInBuf;
    JpeOutBufCfg_t tOutBuf;
    int32 (*pFlushCache)(void *, u32);
} JpeCfg_t;

struct JpeEncOutbuf_t
{
    long unsigned int nAddr;
    long unsigned int nOrigSize;
    long unsigned int nOutputSize;
    u32 nHeaderLen;
    codec_status_e eState;
};

typedef struct JpeEncOutbuf_t JpeEncOutbuf_t;

#endif
