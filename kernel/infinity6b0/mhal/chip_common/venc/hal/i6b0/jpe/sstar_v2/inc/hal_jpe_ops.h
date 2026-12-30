#ifndef _MHAL_CHIP_COMMON_VENC_HAL_I6B0_JPE_SSTAR_V2_INC_HAL_JPE_OPS_H_
#define _MHAL_CHIP_COMMON_VENC_HAL_I6B0_JPE_SSTAR_V2_INC_HAL_JPE_OPS_H_

#include "../../../common/inc/mhve_def.h"
#include "hal_jpe_ios.h"
#include "jpe_enc_rc.h"
#include <linux/types.h>

typedef enum
{
    JPE_CFG_DEFAULT = 0,
    JPE_CFG_INBUF = 1,
    JPE_CFG_OUTBUF = 2,
    JPE_CFG_CMDQ = 3,
    JPE_CFG_QUERY_INTERNALBUF = 4,
    JPE_CFG_INTERNALBUF = 5,
    JPE_CFG_RAWDATA = 6,
    JPE_CFG_RC = 7,
    JPE_CFG_FRAME = 8,
    JPE_CFG_RST = 9,
    JPE_CFG_HEAD = 10,
    JPE_CFG_FLUSH_CACHE = 11,
    JPE_CFG_USER_DATA = 12,
} JpeCfgType;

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
    bool bCmdqEnable;
    void *pCmdqHandle;
    uint64 *pCmdq;
    uint32 uCount;
    uint32 uMutiCount;
} JpeCmdqCfg_t;

typedef struct
{
    JpeBuffer_t tTotalBuf;
    JpeDumpRegBuf_t tDumpReg[1];
    JpeInputStaticBuf_t tInputStaticBuf;
} JpeInternalBuf;

typedef struct
{
    JpeRawFormat_e eRawFormat;
    uint32 uWidth;
    uint32 uHeight;
    uint32 uCropW;
    uint32 uCropH;
    uint32 uCropOffsetX;
    uint32 uCropOffsetY;
} JpeRawData_t;

typedef struct
{
    JpeRCMod_e eRCMod;
    uint16 uYQTable[64];
    uint16 uCQTable[64];
    uint32 uQFactor;
    uint32 uMaxQFactor;
    uint32 uMinQFactor;
    uint32 uBitRate;
    uint32 uFrmRateNum;
    uint32 uFrmRateDen;
    int32 nInitialDelay;
    int32 nBufLevel;
} JpeRC_t;

typedef struct
{
    int32 iQfOffset;
    uint32 uFrmSizeThr;
} JpeFrameCfg_t;

typedef struct
{
    uint32 uRestartInterval;
    bool bRstIrqEnable;
} JpeRestartInterval_t;

typedef struct
{
    bool bHeaderRemove;
} JpeHeaderRemove_t;

typedef struct
{
    uint8 *pUserData;
    uint32 uUserDataSize;
} JpeUserData_t;

typedef struct
{
    int (*pJpeFlushFunc)(void *, unsigned int);
} JpeFlushFunc_t;

typedef struct
{
    JpeCfgType type;
    union
    {
        JpeInBufCfg_t tInBufCfg;
        JpeOutBufCfg_t tOutBufCfg;
        JpeCmdqCfg_t tCmdqCfg;
        JpeInternalBuf tInternalBufCfg;
        JpeRawData_t tRawDataCfg;
        JpeRC_t tRCCfg;
        JpeFrameCfg_t tFrameCfg;
        JpeRestartInterval_t tRstCfg;
        JpeHeaderRemove_t tHeadCfg;
        JpeFlushFunc_t tFlushCfg;
        JpeUserData_t tUserData;
    } args;
} JpeCfg;

typedef struct
{
    uint32 uFrameNum;
    uint32 uFrameQf;
    uint32 uQScale;
    uint16 uYQTable[64];
    uint16 uCQTable[64];
    int32 nChangeRcParams;
    uint32 uEncBit;
    int32 nBufLevel;
    rc_pic_t tRc;
    seq_t tSeq;
} JpeRCEncParam;

struct JpeOpsCB_t
{
    void *(*jpe_job)(void *);
    int (*set_conf)(void *, JpeCfg *);
    int (*get_conf)(void *, JpeCfg *);
    int (*enc_buff)(void *);
    int (*enc_done)(void *, JpeBitstreamInfo_t *);
    int (*release)(void *);
    int (*enc_conf)(void *);
};

typedef struct JpeOpsCB_t JpeOpsCB_t;

typedef struct
{
    JpeOpsCB_t tOpsCB;
    uint32 uCtxId;
    JpeEncQ_t tEncQueue[1];
    JpeInBufCfg_t tInBufCfg;
    JpeOutBufCfg_t tOutBufCfg;
    JpeCmdqCfg_t tCmdqCfg;
    JpeInternalBuf tInternalBufCfg;
    JpeRawData_t tRawDataCfg;
    JpeRC_t tRCCfg;
    JpeFrameCfg_t tFrameCfg;
    JpeRestartInterval_t tRstCfg;
    JpeHeaderRemove_t tHeadCfg;
    JpeUserData_t tUserDataCfg;
    JpeFlushFunc_t tFlushCfg;
    bool bHeaderEncodeFlag;
    JpeRCEncParam tRCEncParam;
    void *pJpeHeader;
    uint32 uHeaderLen;
    uint32 uHeaderOffset;
    struct JpeReg_t tJpeReg;
} JpeOps_t;

JpeOpsCB_t *JpeOpsAcquire(int id);

extern unsigned short luminanceQTable[64];
extern unsigned short chrominanceQTable[64];

#endif
