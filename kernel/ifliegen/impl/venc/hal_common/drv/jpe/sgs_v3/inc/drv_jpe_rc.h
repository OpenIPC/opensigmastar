#ifndef _DRV_JPE_RC_H_
#define _DRV_JPE_RC_H_


#include "drv_jpe_rc_util.h"
#include "hal_jpe_defs.h"
#include "mhve_def.h"

typedef struct
{
    int dqp;
    JPE_FLOAT_T a;
    JPE_FLOAT_T b;
    JPE_FLOAT_T bpp;
} jpe_rq_model_t;

typedef struct
{
    int numPixelInPic;
    int mode;
    int avgPicBit;
    int xMitPicBit;
    jpe_rq_model_t intraModel;
    jpe_rq_model_t *currModel;
    JPE_FLOAT_T avgBpp;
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
    JPE_FLOAT_T stFloatVbrAvgBppCompensate;
    JPE_FLOAT_T stFloatGradPercent;
    JPE_FLOAT_T stFloatPreGradPercent;
    JPE_FLOAT_T stFloatPreGradDen;
    JPE_FLOAT_T stFloatVbrOverflowWeight;
} jpe_rc_pic_t;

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
} jpe_seq_t;

void DRV_JPE_RC_Init(jpe_rc_pic_t *pstRc);

void DRV_JPE_RC_SeqInit(jpe_rc_pic_t *pstRc, jpe_seq_t *pstSeq, int s32BufLv, int s32ChangeRcParams);

void DRV_JPE_RC_PicInit(jpe_rc_pic_t *pstRc, uint32 u32Gradient, int *ps32PicQp, int *ps32PicTargetBit);

void DRV_JPE_RC_PicEnd(jpe_rc_pic_t *pstRc, jpe_seq_t *pstSeq, int s32AvgQp, int s32RealPicBit, int *ps32FillerBytesSize);

#endif
