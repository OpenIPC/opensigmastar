#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_JPE_SSTAR_V3_INC_DRV_JPE_RC_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_JPE_SSTAR_V3_INC_DRV_JPE_RC_H_

#include "../../../../hal/common/inc/mhve_def.h"
#include "../../../../hal/i6c/jpe/inc/hal_jpe_defs.h"
#include "drv_jpe_rc_util.h"

typedef struct
{
    int dqp;
    FLOAT_T a;
    FLOAT_T b;
    FLOAT_T bpp;
} rq_model_t;

typedef struct
{
    int numPixelInPic;
    int mode;
    int avgPicBit;
    int xMitPicBit;
    rq_model_t intraModel;
    rq_model_t *currModel;
    FLOAT_T avgBpp;
    int minQp;
    int maxQp;
    int maxSizeBit;
    int preventOverflowShift;
    int bufLevel;
    int initLevel;
    int bufSize;
    uint8 u8RcInit;
    int initialQp;
    int preQp;
    int xMitPicBitCompensate;
    FLOAT_T stFloatVbrAvgBppCompensate;
    FLOAT_T stFloatGradPercent;
    FLOAT_T stFloatPreGradPercent;
    FLOAT_T stFloatPreGradDen;
    FLOAT_T stFloatVbrOverflowWeight;
} rc_pic_t;

typedef struct
{
    E_JPE_RCMOD eRCMod;
    uint32 picWidth;
    uint32 picHeight;
    union
    {
        struct
        {
            uint32 frameRateNum : 16;
            uint32 frameRateDen : 16;
        } frameRate_v2;
        uint32 frameRateV1;
    };
    uint32 initialDelay;
    uint32 targetRate;
    int s32ChangePosition;
    uint8 rcInitQp;
    uint8 minQp;
    uint8 maxQp;
    uint32 maxSize;
    int s32DebugFramCnt;
    int s32DebugTotalBit;
} seq_t;

void DrvJpeRcInit(rc_pic_t *pstRc);

void DrvJpeRcSeqInit(rc_pic_t *pstRc, seq_t *pstSeq, int s32BufLv, int s32ChangeRcParams);

void DrvJpeRcPicInit(rc_pic_t *pstRc, uint32 u32Gradient, int *ps32PicQp, int *ps32PicTargetBit);

void DrvJpeRcPicEnd(rc_pic_t *pstRc, seq_t *pstSeq, int s32AvgQp, int s32RealPicBit, int *ps32FillerBytesSize);

#endif
