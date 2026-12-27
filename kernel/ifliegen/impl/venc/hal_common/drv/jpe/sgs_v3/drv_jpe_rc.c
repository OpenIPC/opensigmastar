#include "drv_jpe_rc.h"
#include "hal_math.h"
#include "hal_vcodec_common.h"
#include "cam_os_wrapper.h"
#include "drv_jpe_rc_util.h"
#include "venc_macros.h"

#define JPE_RC_MODE_CBR 0
#define JPE_RC_MODE_VBR 1

#define JPE_RC_MAX_BPS 800000000

#define JPE_RC_CHANGE_RATE 0x2
#define JPE_RC_CHANGE_BUF  0x4

#define JPE_RC_GRADIENT_INVALID 0x40000
#define JPE_RC_GRADIENT_MAX     (15 * 1024)
#define JPE_RC_GRADIENT_MIN     (5 * 1024)

void DRV_JPE_RC_Static(jpe_seq_t *pstSeq, int s32RealPicBit);

static int _DRV_JPE_RC_CalcBitPerFrame(uint32 u32Bps, jpe_seq_t *pstSeq)
{
    u64 u64Remainder;
    u64 u64Bit;

    if (pstSeq->frameRate_v2.frameRateNum == 0)
    {
        return 0;
    }
    u64Bit = CamOsMathDivU64((u64)u32Bps * pstSeq->frameRate_v2.frameRateDen, pstSeq->frameRate_v2.frameRateNum, &u64Remainder);
    return u64Bit > JPE_RC_MAX_BPS ? JPE_RC_MAX_BPS : u64Bit;
}

static JPE_FLOAT_T _DRV_JPE_RC_CalcQpFromBpp(jpe_rq_model_t *pstRqModel, JPE_FLOAT_T stBpp)
{
    JPE_FLOAT_T stQp;

    stQp = DRV_JPE_RC_UtilFloatAdd(DRV_JPE_RC_UtilFloatMul(pstRqModel->a, DRV_JPE_RC_UtilFloatLog2(stBpp)), pstRqModel->b);

    return stQp;
}

static JPE_FLOAT_T _DRV_JPE_RC_CalcBppFromQp(jpe_rq_model_t *pstRqModel, JPE_FLOAT_T stQp)
{
    JPE_FLOAT_T stBpp;

    stBpp = DRV_JPE_RC_UtilFloatPower2(DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFloatSub(stQp, pstRqModel->b), pstRqModel->a));

    return stBpp;
}

static void _DRV_JPE_RC_InitRqModel(jpe_rc_pic_t *pstRc)
{
    pstRc->intraModel.bpp = pstRc->avgBpp;
    pstRc->intraModel.dqp = 0;
}

static void _DRV_JPE_RC_AllocGopBit(jpe_rc_pic_t *pstRc)
{
    pstRc->intraModel.bpp = pstRc->avgBpp;
}

static void _DRV_JPE_RC_UpdateRqModel(jpe_rq_model_t *pstModel, JPE_FLOAT_T stBpp, int s32Qp)
{
    JPE_FLOAT_T stQpEst;
    JPE_FLOAT_T stError;
    JPE_FLOAT_T stLog2r;
    JPE_FLOAT_T stNewB;
    JPE_FLOAT_T stGain;

    stQpEst = _DRV_JPE_RC_CalcQpFromBpp(pstModel, stBpp);

    stError = DRV_JPE_RC_UtilFloatSub(DRV_JPE_RC_UtilFinit(s32Qp, 0), stQpEst);
    stLog2r = DRV_JPE_RC_UtilFloatLog2(stBpp);

    stGain = DRV_JPE_RC_UtilFloatDiv(
        DRV_JPE_RC_UtilFinit(0x4000, -16),
        DRV_JPE_RC_UtilFloatAdd(DRV_JPE_RC_UtilFloatMul(stLog2r, stLog2r), DRV_JPE_RC_UtilFinit(1, 0)));

    pstModel->a =
        DRV_JPE_RC_UtilFloatAdd(pstModel->a, DRV_JPE_RC_UtilFloatMul(DRV_JPE_RC_UtilFloatMul(stGain, stError), stLog2r));
    pstModel->a = DRV_JPE_RC_UtilFloatMinMax(DRV_JPE_RC_UtilFinit(-4, 0), DRV_JPE_RC_UtilFinit(-2, 0), pstModel->a);

    stNewB = DRV_JPE_RC_UtilFloatSub(DRV_JPE_RC_UtilFinit(s32Qp, 0), DRV_JPE_RC_UtilFloatMul(pstModel->a, stLog2r));

    pstModel->b = DRV_JPE_RC_UtilFloatAdd(DRV_JPE_RC_UtilFloatMul(DRV_JPE_RC_UtilFinit(0x6000, -15), pstModel->b),
                                       DRV_JPE_RC_UtilFloatMul(DRV_JPE_RC_UtilFinit(0x4000, -16), stNewB));
}

static void _DRV_JPE_RC_InitRcBuf(jpe_rc_pic_t *pstRc, int s32XmitBps, int s32BufSizeMs, int s32BufLv)
{
    int s32InitBufLv;

    pstRc->bufSize   = s32BufSizeMs * (s32XmitBps / 1000);
    s32InitBufLv     = s32BufLv * 6 + 2;
    pstRc->initLevel = (pstRc->bufSize / 100) * s32InitBufLv;

    if (s32BufLv < 6)
    {
        pstRc->preventOverflowShift = 0;
    }
    else if (s32BufLv < 12)
    {
        pstRc->preventOverflowShift = 1;
    }
    else if (s32BufLv < 14)
    {
        pstRc->preventOverflowShift = 2;
    }
    else
    {
        pstRc->preventOverflowShift = 3;
    }

    pstRc->bufLevel = pstRc->initLevel;
}

static void _DRV_JPE_RC_UpdateRcBuf(jpe_rc_pic_t *pstRc, int s32PicBit, int *ps32FillerBufSize)
{
    int s32BitErr = s32PicBit - pstRc->xMitPicBit;

    if (pstRc->mode == JPE_RC_MODE_VBR && pstRc->stFloatGradPercent.sig != 0)
    {
        s32BitErr -= pstRc->xMitPicBitCompensate / 100
                     * DRV_JPE_RC_UtilFloatInt(DRV_JPE_RC_UtilFloatMul(DRV_JPE_RC_UtilFinit(100, 0), pstRc->stFloatGradPercent));
    }

    pstRc->bufLevel += s32BitErr;
    *ps32FillerBufSize = HAL_MATH_IntMax(0, -pstRc->bufLevel) >> 3;
    pstRc->bufLevel    = HAL_MATH_IntClip3(0, pstRc->bufSize, pstRc->bufLevel);
}

static int _DRV_JPE_RC_AllocPicBit(jpe_rc_pic_t *pstRc)
{
    JPE_FLOAT_T stWeight;
    int     s32PicBit;
    int     s32ExtraPicBit;
    JPE_FLOAT_T stFloatCompare;
    JPE_FLOAT_T stFloatBpp;

    if (pstRc->bufSize + (int)0x80000000 >= pstRc->bufLevel)
    {
        stWeight = DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFinit(0x80000000, 0),
                                        DRV_JPE_RC_UtilFinit(pstRc->initLevel - pstRc->bufSize, 0));
    }
    else if (pstRc->bufLevel >= pstRc->initLevel)
    {
        stWeight = DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFinit(pstRc->bufLevel - pstRc->bufSize, 0),
                                        DRV_JPE_RC_UtilFinit(pstRc->initLevel - pstRc->bufSize, 0));
    }
    else
    {
        int s32Coefficient = (pstRc->mode == JPE_RC_MODE_VBR) ? 1 : 2;

        stWeight = DRV_JPE_RC_UtilFloatDiv(
            DRV_JPE_RC_UtilFinit((pstRc->bufLevel * 2 - pstRc->bufSize - pstRc->initLevel) * s32Coefficient, 0),
            DRV_JPE_RC_UtilFinit(pstRc->initLevel - pstRc->bufSize, 0));
    }

    stWeight = DRV_JPE_RC_UtilFloatMinMax(DRV_JPE_RC_UtilFinit(26, -8), DRV_JPE_RC_UtilFinit(12, 0), stWeight);

    if (pstRc->mode == JPE_RC_MODE_VBR)
    {
        stFloatCompare = DRV_JPE_RC_UtilFloatSub(stWeight, DRV_JPE_RC_UtilFinit(1, 0));
        if (stFloatCompare.sig < 0)
        {
            stWeight = DRV_JPE_RC_UtilFloatSub(stWeight, pstRc->stFloatVbrOverflowWeight);
            stWeight = DRV_JPE_RC_UtilFloatSub(stWeight, DRV_JPE_RC_UtilFinit(0x7d70, -15));
        }
        stFloatBpp =
            DRV_JPE_RC_UtilFloatAdd(pstRc->currModel->bpp,
                                 DRV_JPE_RC_UtilFloatMul(pstRc->stFloatVbrAvgBppCompensate, pstRc->stFloatGradPercent));
    }
    else
    {
        stFloatBpp = pstRc->currModel->bpp;
    }

    s32PicBit = DRV_JPE_RC_UtilFloatInt(
        DRV_JPE_RC_UtilFloatMul(DRV_JPE_RC_UtilFloatMul(stFloatBpp, stWeight), DRV_JPE_RC_UtilFinit(pstRc->numPixelInPic, 0)));

    if ((s32PicBit >> pstRc->preventOverflowShift) > pstRc->bufSize - pstRc->bufLevel)
    {
        s32PicBit = (pstRc->bufSize - pstRc->bufLevel) << pstRc->preventOverflowShift;
    }

    if (pstRc->mode == JPE_RC_MODE_CBR && pstRc->bufLevel < pstRc->xMitPicBit
        && pstRc->xMitPicBit - pstRc->bufLevel > s32PicBit)
    {
        stWeight       = DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFinit(pstRc->xMitPicBit - pstRc->bufLevel, 0),
                                        DRV_JPE_RC_UtilFinit(pstRc->xMitPicBit, 0));
        s32ExtraPicBit = DRV_JPE_RC_UtilFloatInt(DRV_JPE_RC_UtilFloatMul(
            DRV_JPE_RC_UtilFinit(1, -1), DRV_JPE_RC_UtilFloatMul(DRV_JPE_RC_UtilFinit(s32PicBit, 0), stWeight)));
        s32PicBit      = HAL_MATH_IntMin(s32PicBit + s32ExtraPicBit, pstRc->xMitPicBit - pstRc->bufLevel);
    }

    s32PicBit = HAL_MATH_IntMax(s32PicBit, 1);

    if (pstRc->maxSizeBit > 0)
    {
        s32PicBit = HAL_MATH_IntMin(s32PicBit, pstRc->maxSizeBit);
    }

    return s32PicBit;
}

static int _DRV_JPE_RC_CalcPicQp(jpe_rc_pic_t *pstRc, int s32PicBit, int *ps32OrgQp)
{
    int     s32Qp;
    JPE_FLOAT_T stBpp;
    JPE_FLOAT_T stQp;

    stBpp = DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFinit(s32PicBit, 0), DRV_JPE_RC_UtilFinit(pstRc->numPixelInPic, 0));

    stQp = _DRV_JPE_RC_CalcQpFromBpp(pstRc->currModel, stBpp);

    s32Qp      = DRV_JPE_RC_UtilFloatInt(stQp);
    *ps32OrgQp = s32Qp;

    return HAL_MATH_IntClip3(pstRc->minQp, pstRc->maxQp, s32Qp);
}

void DRV_JPE_RC_Init(jpe_rc_pic_t *pstRc)
{
    if (pstRc == NULL)
    {
        HAL_VCODEC_COMMON_VenLogW("pstRc is null\n");
        return;
    }

    pstRc->u8RcInit     = 0;
    pstRc->intraModel.a = DRV_JPE_RC_UtilFinit(-820, -8);
    pstRc->intraModel.b = DRV_JPE_RC_UtilFinit(12225, -8);
}

void DRV_JPE_RC_SeqInit(jpe_rc_pic_t *pstRc, jpe_seq_t *pstSeq, int s32BufLv, int s32ChangeRcParams)
{
    int    s32BufSizeMs = pstSeq->initialDelay;
    int    s32EncBps;
    uint32 u32TargetRateCompensate;

    if (pstSeq->eRCMod == E_JPE_RCMOD_CBR)
    {
        pstRc->mode = JPE_RC_MODE_CBR;
    }
    else if (pstSeq->eRCMod == E_JPE_RCMOD_VBR)
    {
        pstRc->mode = JPE_RC_MODE_VBR;
    }

    pstRc->numPixelInPic = pstSeq->picWidth * pstSeq->picHeight;

    if (pstRc->mode == JPE_RC_MODE_VBR)
    {
        s32EncBps = HAL_MATH_IntMin(pstSeq->targetRate, JPE_RC_MAX_BPS) / 100 * pstSeq->s32ChangePosition;
        if (pstSeq->s32ChangePosition < 90)
        {
            u32TargetRateCompensate = pstSeq->targetRate - s32EncBps;
            u32TargetRateCompensate -= HAL_MATH_IntMin(pstSeq->targetRate, JPE_RC_MAX_BPS) / 100 * 5;
            u32TargetRateCompensate = _DRV_JPE_RC_CalcBitPerFrame(u32TargetRateCompensate, pstSeq);
        }
        else
        {
            u32TargetRateCompensate = pstSeq->targetRate - s32EncBps;
            u32TargetRateCompensate = _DRV_JPE_RC_CalcBitPerFrame(u32TargetRateCompensate, pstSeq) >> 1;
        }
        pstRc->xMitPicBitCompensate       = u32TargetRateCompensate;
        pstRc->stFloatVbrAvgBppCompensate = DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFinit(pstRc->xMitPicBitCompensate, 0),
                                                                 DRV_JPE_RC_UtilFinit(pstRc->numPixelInPic, 0));
        pstRc->stFloatPreGradDen          = DRV_JPE_RC_UtilFinit(10, 0);
    }
    else
    {
        s32EncBps = HAL_MATH_IntMin(pstSeq->targetRate, JPE_RC_MAX_BPS);
    }

    pstRc->avgPicBit  = _DRV_JPE_RC_CalcBitPerFrame(s32EncBps, pstSeq);
    pstRc->xMitPicBit = pstRc->avgPicBit;

    pstRc->avgBpp =
        DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFinit(pstRc->avgPicBit, 0), DRV_JPE_RC_UtilFinit(pstRc->numPixelInPic, 0));

    pstRc->minQp      = pstSeq->minQp;
    pstRc->maxQp      = pstSeq->maxQp;
    pstRc->maxSizeBit = pstSeq->maxSize << 3;
    pstRc->preQp      = 0;
    pstRc->initialQp  = pstSeq->rcInitQp;

    if (pstRc->mode == JPE_RC_MODE_VBR)
    {
        if (pstSeq->s32ChangePosition > 80)
        {
            pstRc->stFloatVbrOverflowWeight = DRV_JPE_RC_UtilFloatSub(
                DRV_JPE_RC_UtilFinit(1, 0),
                DRV_JPE_RC_UtilFloatMul(DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFinit(pstSeq->s32ChangePosition - 80, 0),
                                                          DRV_JPE_RC_UtilFinit(20, 0)),
                                     DRV_JPE_RC_UtilFinit(0x6666, -17)));
        }
        else if (pstSeq->s32ChangePosition < 80)
        {
            pstRc->stFloatVbrOverflowWeight = DRV_JPE_RC_UtilFloatAdd(
                DRV_JPE_RC_UtilFinit(1, 0),
                DRV_JPE_RC_UtilFloatMul(DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFinit(80 - pstSeq->s32ChangePosition, 0),
                                                          DRV_JPE_RC_UtilFinit(80, 0)),
                                     DRV_JPE_RC_UtilFinit(0x4000, -15)));
        }
        else
        {
            pstRc->stFloatVbrOverflowWeight = DRV_JPE_RC_UtilFinit(1, 0);
        }
        pstRc->stFloatPreGradPercent = DRV_JPE_RC_UtilFinit(0, 0);
    }

    pstRc->preQp = 0;

    if (s32ChangeRcParams & JPE_RC_CHANGE_BUF)
    {
        _DRV_JPE_RC_InitRcBuf(pstRc, HAL_MATH_IntMin(pstSeq->targetRate, JPE_RC_MAX_BPS), s32BufSizeMs, s32BufLv);
    }

    if (s32ChangeRcParams & (JPE_RC_CHANGE_BUF | JPE_RC_CHANGE_RATE))
    {
        _DRV_JPE_RC_InitRqModel(pstRc);
    }
}

void DRV_JPE_RC_PicInit(jpe_rc_pic_t *pstRc, uint32 u32Gradient, int *ps32PicQp, int *ps32PicTargetBit)
{
    int s32PicBit;
    int s32PicBitClip;
    int orgQp = 0;

    pstRc->currModel = &pstRc->intraModel;

    if (u32Gradient >= JPE_RC_GRADIENT_INVALID)
    {
        pstRc->stFloatGradPercent = pstRc->stFloatPreGradPercent;
    }
    else if (u32Gradient >= JPE_RC_GRADIENT_MAX)
    {
        pstRc->stFloatGradPercent = DRV_JPE_RC_UtilFinit(1, 0);
    }
    else if (u32Gradient <= JPE_RC_GRADIENT_MIN)
    {
        pstRc->stFloatGradPercent = DRV_JPE_RC_UtilFinit(0, 0);
    }
    else
    {
        pstRc->stFloatGradPercent =
            DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFinit(u32Gradient - JPE_RC_GRADIENT_MIN, -10), pstRc->stFloatPreGradDen);
    }

    pstRc->stFloatPreGradPercent = pstRc->stFloatGradPercent;

    _DRV_JPE_RC_AllocGopBit(pstRc);

    s32PicBit  = _DRV_JPE_RC_AllocPicBit(pstRc);
    *ps32PicQp = _DRV_JPE_RC_CalcPicQp(pstRc, s32PicBit, &orgQp);

    if (!pstRc->u8RcInit)
    {
        if (pstRc->initialQp > 0 && pstRc->initialQp < 100)
        {
            *ps32PicQp = HAL_MATH_IntClip3(pstRc->minQp, pstRc->maxQp, pstRc->initialQp);
        }
        else
        {
            *ps32PicQp = 100
                         - DRV_JPE_RC_UtilFloatInt(DRV_JPE_RC_UtilFloatDiv(
                             DRV_JPE_RC_UtilFloatSub(pstRc->intraModel.bpp, DRV_JPE_RC_UtilFinit(0x254D, -16)),
                             DRV_JPE_RC_UtilFinit(0x2FF, -16)));
            *ps32PicQp = HAL_MATH_IntClip3(pstRc->minQp, pstRc->maxQp, *ps32PicQp);
        }
        pstRc->u8RcInit = 1;
    }

    if (pstRc->preQp != 0)
    {
        *ps32PicQp = HAL_MATH_IntClip3(pstRc->preQp - 6, pstRc->preQp + 6, *ps32PicQp);
        *ps32PicQp = HAL_MATH_IntClip3(pstRc->minQp, pstRc->maxQp, *ps32PicQp);
    }

    if (*ps32PicQp != orgQp)
    {
        s32PicBitClip = DRV_JPE_RC_UtilFloatInt(
            DRV_JPE_RC_UtilFloatMul(_DRV_JPE_RC_CalcBppFromQp(pstRc->currModel, DRV_JPE_RC_UtilFinit(*ps32PicQp, 0)),
                                 DRV_JPE_RC_UtilFinit(pstRc->numPixelInPic, 0)));
        s32PicBit     = s32PicBitClip;
    }

    pstRc->preQp      = *ps32PicQp;
    *ps32PicTargetBit = s32PicBit;
}

void DRV_JPE_RC_Static(jpe_seq_t *pstSeq, int s32RealPicBit)
{
    pstSeq->s32DebugFramCnt++;
    pstSeq->s32DebugTotalBit += s32RealPicBit;
    if (pstSeq->s32DebugFramCnt == pstSeq->frameRate_v2.frameRateNum)
    {
        pstSeq->s32DebugFramCnt  = 0;
        pstSeq->s32DebugTotalBit = 0;
    }
}

void DRV_JPE_RC_PicEnd(jpe_rc_pic_t *pstRc, jpe_seq_t *pstSeq, int s32AvgQp, int s32RealPicBit, int *ps32FillerBytesSize)
{
    JPE_FLOAT_T stBpp;

    stBpp = DRV_JPE_RC_UtilFloatDiv(DRV_JPE_RC_UtilFinit(s32RealPicBit, 0), DRV_JPE_RC_UtilFinit(pstRc->numPixelInPic, 0));

    _DRV_JPE_RC_UpdateRqModel(pstRc->currModel, stBpp, s32AvgQp);
    _DRV_JPE_RC_UpdateRcBuf(pstRc, s32RealPicBit, ps32FillerBytesSize);
    DRV_JPE_RC_Static(pstSeq, s32RealPicBit);
}
