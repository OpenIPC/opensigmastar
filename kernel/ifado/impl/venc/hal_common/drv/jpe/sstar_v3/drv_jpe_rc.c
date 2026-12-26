#include "inc/drv_jpe_rc.h"
#include "../../../hal/common/inc/hal_math.h"
#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "cam_os_wrapper.h"
#include "inc/drv_jpe_rc_util.h"

#define JPE_RC_MODE_CBR 0
#define JPE_RC_MODE_VBR 1

#define JPE_RC_MAX_BPS 800000000

#define JPE_RC_CHANGE_RATE 0x2
#define JPE_RC_CHANGE_BUF  0x4

#define JPE_RC_GRADIENT_INVALID 0x40000
#define JPE_RC_GRADIENT_MAX     (15 * 1024)
#define JPE_RC_GRADIENT_MIN     (5 * 1024)

void _DrvJpeRcStatic(jpe_seq_t *pstSeq, int s32RealPicBit);

static int _DrvJpeRcCalcBitPerFrame(uint32 u32Bps, jpe_seq_t *pstSeq)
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

static JPE_FLOAT_T _DrvJpeRcCalcQpFromBpp(jpe_rq_model_t *pstRqModel, JPE_FLOAT_T stBpp)
{
    JPE_FLOAT_T stQp;

    stQp = DrvJpeRcUtilFloatAdd(DrvJpeRcUtilFloatMul(pstRqModel->a, DrvJpeRcUtilFloatLog2(stBpp)), pstRqModel->b);

    return stQp;
}

static JPE_FLOAT_T _DrvJpeRcCalcBppFromQp(jpe_rq_model_t *pstRqModel, JPE_FLOAT_T stQp)
{
    JPE_FLOAT_T stBpp;

    stBpp = DrvJpeRcUtilFloatPower2(DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFloatSub(stQp, pstRqModel->b), pstRqModel->a));

    return stBpp;
}

static void _DrvJpeRcInitRqModel(jpe_rc_pic_t *pstRc)
{
    pstRc->intraModel.bpp = pstRc->avgBpp;
    pstRc->intraModel.dqp = 0;
}

static void _DrvJpeRcAllocGopBit(jpe_rc_pic_t *pstRc)
{
    pstRc->intraModel.bpp = pstRc->avgBpp;
}

static void _DrvJpeRcUpdateRqModel(jpe_rq_model_t *pstModel, JPE_FLOAT_T stBpp, int s32Qp)
{
    JPE_FLOAT_T stQpEst;
    JPE_FLOAT_T stError;
    JPE_FLOAT_T stLog2r;
    JPE_FLOAT_T stNewB;
    JPE_FLOAT_T stGain;

    stQpEst = _DrvJpeRcCalcQpFromBpp(pstModel, stBpp);

    stError = DrvJpeRcUtilFloatSub(DrvJpeRcUtilFinit(s32Qp, 0), stQpEst);
    stLog2r = DrvJpeRcUtilFloatLog2(stBpp);

    stGain = DrvJpeRcUtilFloatDiv(
        DrvJpeRcUtilFinit(0x4000, -16),
        DrvJpeRcUtilFloatAdd(DrvJpeRcUtilFloatMul(stLog2r, stLog2r), DrvJpeRcUtilFinit(1, 0)));

    pstModel->a =
        DrvJpeRcUtilFloatAdd(pstModel->a, DrvJpeRcUtilFloatMul(DrvJpeRcUtilFloatMul(stGain, stError), stLog2r));
    pstModel->a = DrvJpeRcUtilFloatMinMax(DrvJpeRcUtilFinit(-4, 0), DrvJpeRcUtilFinit(-2, 0), pstModel->a);

    stNewB = DrvJpeRcUtilFloatSub(DrvJpeRcUtilFinit(s32Qp, 0), DrvJpeRcUtilFloatMul(pstModel->a, stLog2r));

    pstModel->b = DrvJpeRcUtilFloatAdd(DrvJpeRcUtilFloatMul(DrvJpeRcUtilFinit(0x6000, -15), pstModel->b),
                                       DrvJpeRcUtilFloatMul(DrvJpeRcUtilFinit(0x4000, -16), stNewB));
}

static void _DrvJpeRcInitRcBuf(jpe_rc_pic_t *pstRc, int s32XmitBps, int s32BufSizeMs, int s32BufLv)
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

static void _DrvJpeRcUpdateRcBuf(jpe_rc_pic_t *pstRc, int s32PicBit, int *ps32FillerBufSize)
{
    int s32BitErr = s32PicBit - pstRc->xMitPicBit;

    if (pstRc->mode == JPE_RC_MODE_VBR && pstRc->stFloatGradPercent.sig != 0)
    {
        s32BitErr -= pstRc->xMitPicBitCompensate / 100
                     * DrvJpeRcUtilFloatInt(DrvJpeRcUtilFloatMul(DrvJpeRcUtilFinit(100, 0), pstRc->stFloatGradPercent));
    }

    pstRc->bufLevel += s32BitErr;
    *ps32FillerBufSize = HalVcodecMathIntMax(0, -pstRc->bufLevel) >> 3;
    pstRc->bufLevel    = HalVcodecMathIntClip3(0, pstRc->bufSize, pstRc->bufLevel);
}

static int _DrvJpeRcAllocPicBit(jpe_rc_pic_t *pstRc)
{
    JPE_FLOAT_T stWeight;
    int     s32PicBit;
    int     s32ExtraPicBit;
    JPE_FLOAT_T stFloatCompare;
    JPE_FLOAT_T stFloatBpp;

    if (pstRc->bufLevel <= pstRc->bufSize + (int)0x80000000)
    {
        stWeight = DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFinit(0x80000000, 0),
                                        DrvJpeRcUtilFinit(pstRc->initLevel - pstRc->bufSize, 0));
    }
    else if (pstRc->bufLevel >= pstRc->initLevel)
    {
        stWeight = DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFinit(pstRc->bufLevel - pstRc->bufSize, 0),
                                        DrvJpeRcUtilFinit(pstRc->initLevel - pstRc->bufSize, 0));
    }
    else
    {
        int s32Coefficient = (pstRc->mode == JPE_RC_MODE_VBR) ? 1 : 2;

        stWeight = DrvJpeRcUtilFloatDiv(
            DrvJpeRcUtilFinit((pstRc->bufLevel * 2 - pstRc->bufSize - pstRc->initLevel) * s32Coefficient, 0),
            DrvJpeRcUtilFinit(pstRc->initLevel - pstRc->bufSize, 0));
    }

    stWeight = DrvJpeRcUtilFloatMinMax(DrvJpeRcUtilFinit(26, -8), DrvJpeRcUtilFinit(12, 0), stWeight);

    if (pstRc->mode == JPE_RC_MODE_VBR)
    {
        stFloatCompare = DrvJpeRcUtilFloatSub(stWeight, DrvJpeRcUtilFinit(1, 0));
        if (stFloatCompare.sig < 0)
        {
            stWeight = DrvJpeRcUtilFloatSub(stWeight, pstRc->stFloatVbrOverflowWeight);
            stWeight = DrvJpeRcUtilFloatSub(stWeight, DrvJpeRcUtilFinit(0x7d70, -15));
        }
        stFloatBpp =
            DrvJpeRcUtilFloatAdd(pstRc->currModel->bpp,
                                 DrvJpeRcUtilFloatMul(pstRc->stFloatVbrAvgBppCompensate, pstRc->stFloatGradPercent));
    }
    else
    {
        stFloatBpp = pstRc->currModel->bpp;
    }

    s32PicBit = DrvJpeRcUtilFloatInt(
        DrvJpeRcUtilFloatMul(DrvJpeRcUtilFloatMul(stFloatBpp, stWeight), DrvJpeRcUtilFinit(pstRc->numPixelInPic, 0)));

    if ((s32PicBit >> pstRc->preventOverflowShift) > pstRc->bufSize - pstRc->bufLevel)
    {
        s32PicBit = (pstRc->bufSize - pstRc->bufLevel) << pstRc->preventOverflowShift;
    }

    if (pstRc->mode == JPE_RC_MODE_CBR && pstRc->bufLevel < pstRc->xMitPicBit
        && pstRc->xMitPicBit - pstRc->bufLevel > s32PicBit)
    {
        stWeight       = DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFinit(pstRc->xMitPicBit - pstRc->bufLevel, 0),
                                        DrvJpeRcUtilFinit(pstRc->xMitPicBit, 0));
        s32ExtraPicBit = DrvJpeRcUtilFloatInt(DrvJpeRcUtilFloatMul(
            DrvJpeRcUtilFinit(1, -1), DrvJpeRcUtilFloatMul(DrvJpeRcUtilFinit(s32PicBit, 0), stWeight)));
        s32PicBit      = HalVcodecMathIntMin(s32PicBit + s32ExtraPicBit, pstRc->xMitPicBit - pstRc->bufLevel);
    }

    s32PicBit = HalVcodecMathIntMax(s32PicBit, 1);

    if (pstRc->maxSizeBit > 0)
    {
        s32PicBit = HalVcodecMathIntMin(s32PicBit, pstRc->maxSizeBit);
    }

    return s32PicBit;
}

static int _DrvJpeRcCalcPicQp(jpe_rc_pic_t *pstRc, int s32PicBit, int *ps32OrgQp)
{
    int     s32Qp;
    JPE_FLOAT_T stBpp;
    JPE_FLOAT_T stQp;

    stBpp = DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFinit(s32PicBit, 0), DrvJpeRcUtilFinit(pstRc->numPixelInPic, 0));

    stQp = _DrvJpeRcCalcQpFromBpp(pstRc->currModel, stBpp);

    s32Qp      = DrvJpeRcUtilFloatInt(stQp);
    *ps32OrgQp = s32Qp;

    return HalVcodecMathIntClip3(pstRc->minQp, pstRc->maxQp, s32Qp);
}

void DrvJpeRcInit(jpe_rc_pic_t *pstRc)
{
    if (pstRc == NULL)
    {
        VenLogW("pstRc is null\n");
        return;
    }

    pstRc->u8RcInit     = 0;
    pstRc->intraModel.a = DrvJpeRcUtilFinit(-820, -8);
    pstRc->intraModel.b = DrvJpeRcUtilFinit(12225, -8);
}

void DrvJpeRcSeqInit(jpe_rc_pic_t *pstRc, jpe_seq_t *pstSeq, int s32BufLv, int s32ChangeRcParams)
{
    int    s32BufSizeMs = pstSeq->initialDelay;
    int    s32EncBps;
    uint32 u32TargetRateCompensate;

    if (pstSeq->eRCMod == JPE_RCMOD_CBR)
    {
        pstRc->mode = JPE_RC_MODE_CBR;
    }
    else if (pstSeq->eRCMod == JPE_RCMOD_VBR)
    {
        pstRc->mode = JPE_RC_MODE_VBR;
    }

    pstRc->numPixelInPic = pstSeq->picWidth * pstSeq->picHeight;

    if (pstRc->mode == JPE_RC_MODE_VBR)
    {
        s32EncBps = HalVcodecMathIntMin(pstSeq->targetRate, JPE_RC_MAX_BPS) / 100 * pstSeq->s32ChangePosition;
        if (pstSeq->s32ChangePosition >= 90)
        {
            u32TargetRateCompensate = pstSeq->targetRate - s32EncBps;
            pstRc->xMitPicBitCompensate = _DrvJpeRcCalcBitPerFrame(u32TargetRateCompensate, pstSeq) >> 1;
        }
        else
        {
            u32TargetRateCompensate = pstSeq->targetRate - s32EncBps;
            u32TargetRateCompensate -= HalVcodecMathIntMin(pstSeq->targetRate, JPE_RC_MAX_BPS) / 100 * 5;
            pstRc->xMitPicBitCompensate = _DrvJpeRcCalcBitPerFrame(u32TargetRateCompensate, pstSeq);
        }
        pstRc->stFloatVbrAvgBppCompensate = DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFinit(pstRc->xMitPicBitCompensate, 0),
                                                                 DrvJpeRcUtilFinit(pstRc->numPixelInPic, 0));
        pstRc->stFloatPreGradDen          = DrvJpeRcUtilFinit(10, 0);
    }
    else
    {
        s32EncBps = HalVcodecMathIntMin(pstSeq->targetRate, JPE_RC_MAX_BPS);
    }

    pstRc->avgPicBit  = _DrvJpeRcCalcBitPerFrame(s32EncBps, pstSeq);
    pstRc->xMitPicBit = pstRc->avgPicBit;

    pstRc->avgBpp =
        DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFinit(pstRc->avgPicBit, 0), DrvJpeRcUtilFinit(pstRc->numPixelInPic, 0));

    pstRc->minQp      = pstSeq->minQp;
    pstRc->maxQp      = pstSeq->maxQp;
    pstRc->maxSizeBit = pstSeq->maxSize << 3;
    pstRc->preQp      = 0;
    pstRc->initialQp  = pstSeq->rcInitQp;

    if (pstRc->mode == JPE_RC_MODE_VBR)
    {
        if (pstSeq->s32ChangePosition > 80)
        {
            pstRc->stFloatVbrOverflowWeight = DrvJpeRcUtilFloatSub(
                DrvJpeRcUtilFinit(1, 0),
                DrvJpeRcUtilFloatMul(DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFinit(pstSeq->s32ChangePosition - 80, 0),
                                                          DrvJpeRcUtilFinit(20, 0)),
                                     DrvJpeRcUtilFinit(0x6666, -17)));
        }
        else if (pstSeq->s32ChangePosition < 80)
        {
            pstRc->stFloatVbrOverflowWeight = DrvJpeRcUtilFloatAdd(
                DrvJpeRcUtilFinit(1, 0),
                DrvJpeRcUtilFloatMul(DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFinit(80 - pstSeq->s32ChangePosition, 0),
                                                          DrvJpeRcUtilFinit(80, 0)),
                                     DrvJpeRcUtilFinit(0x4000, -15)));
        }
        else
        {
            pstRc->stFloatVbrOverflowWeight = DrvJpeRcUtilFinit(1, 0);
        }
        pstRc->stFloatPreGradPercent = DrvJpeRcUtilFinit(0, 0);
    }

    pstRc->preQp = 0;

    if (s32ChangeRcParams & JPE_RC_CHANGE_BUF)
    {
        _DrvJpeRcInitRcBuf(pstRc, HalVcodecMathIntMin(pstSeq->targetRate, JPE_RC_MAX_BPS), s32BufSizeMs, s32BufLv);
    }

    if (s32ChangeRcParams & (JPE_RC_CHANGE_BUF | JPE_RC_CHANGE_RATE))
    {
        _DrvJpeRcInitRqModel(pstRc);
    }
}

void DrvJpeRcPicInit(jpe_rc_pic_t *pstRc, uint32 u32Gradient, int *ps32PicQp, int *ps32PicTargetBit)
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
        pstRc->stFloatGradPercent = DrvJpeRcUtilFinit(1, 0);
    }
    else if (u32Gradient <= JPE_RC_GRADIENT_MIN)
    {
        pstRc->stFloatGradPercent = DrvJpeRcUtilFinit(0, 0);
    }
    else
    {
        pstRc->stFloatGradPercent =
            DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFinit(u32Gradient - JPE_RC_GRADIENT_MIN, -10), pstRc->stFloatPreGradDen);
    }

    pstRc->stFloatPreGradPercent = pstRc->stFloatGradPercent;

    _DrvJpeRcAllocGopBit(pstRc);

    s32PicBit  = _DrvJpeRcAllocPicBit(pstRc);
    *ps32PicQp = _DrvJpeRcCalcPicQp(pstRc, s32PicBit, &orgQp);

    if (!pstRc->u8RcInit)
    {
        if (pstRc->initialQp > 0 && pstRc->initialQp < 100)
        {
            *ps32PicQp = HalVcodecMathIntClip3(pstRc->minQp, pstRc->maxQp, pstRc->initialQp);
        }
        else
        {
            *ps32PicQp = 100
                         - DrvJpeRcUtilFloatInt(DrvJpeRcUtilFloatDiv(
                             DrvJpeRcUtilFloatSub(pstRc->intraModel.bpp, DrvJpeRcUtilFinit(0x254D, -16)),
                             DrvJpeRcUtilFinit(0x2FF, -16)));
            *ps32PicQp = HalVcodecMathIntClip3(pstRc->minQp, pstRc->maxQp, *ps32PicQp);
        }
        pstRc->u8RcInit = 1;
    }

    if (pstRc->preQp != 0)
    {
        *ps32PicQp = HalVcodecMathIntClip3(pstRc->preQp - 6, pstRc->preQp + 6, *ps32PicQp);
        *ps32PicQp = HalVcodecMathIntClip3(pstRc->minQp, pstRc->maxQp, *ps32PicQp);
    }

    if (*ps32PicQp != orgQp)
    {
        s32PicBitClip = DrvJpeRcUtilFloatInt(
            DrvJpeRcUtilFloatMul(_DrvJpeRcCalcBppFromQp(pstRc->currModel, DrvJpeRcUtilFinit(*ps32PicQp, 0)),
                                 DrvJpeRcUtilFinit(pstRc->numPixelInPic, 0)));
        s32PicBit     = s32PicBitClip;
    }

    pstRc->preQp      = *ps32PicQp;
    *ps32PicTargetBit = s32PicBit;
}

void _DrvJpeRcStatic(jpe_seq_t *pstSeq, int s32RealPicBit)
{
    pstSeq->s32DebugFramCnt++;
    pstSeq->s32DebugTotalBit += s32RealPicBit;
    if (pstSeq->s32DebugFramCnt == pstSeq->frameRate_v2.frameRateNum)
    {
        pstSeq->s32DebugFramCnt  = 0;
        pstSeq->s32DebugTotalBit = 0;
    }
}

void DrvJpeRcPicEnd(jpe_rc_pic_t *pstRc, jpe_seq_t *pstSeq, int s32AvgQp, int s32RealPicBit, int *ps32FillerBytesSize)
{
    JPE_FLOAT_T stBpp;

    stBpp = DrvJpeRcUtilFloatDiv(DrvJpeRcUtilFinit(s32RealPicBit, 0), DrvJpeRcUtilFinit(pstRc->numPixelInPic, 0));

    _DrvJpeRcUpdateRqModel(pstRc->currModel, stBpp, s32AvgQp);
    _DrvJpeRcUpdateRcBuf(pstRc, s32RealPicBit, ps32FillerBytesSize);
    _DrvJpeRcStatic(pstSeq, s32RealPicBit);
}
