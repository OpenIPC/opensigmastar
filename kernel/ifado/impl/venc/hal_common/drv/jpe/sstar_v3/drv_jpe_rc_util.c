#include "inc/drv_jpe_rc_util.h"
#include "../../../hal/common/inc/hal_math.h"
#include "cam_os_wrapper.h"

#define JPE_FLOAT_EXP_MIN (-32768)
#define JPE_FLOAT_EXP_MAX 32767

JPE_FLOAT_T DrvJpeRcUtilFloatMin(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY);
JPE_FLOAT_T DrvJpeRcUtilFloatMax(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY);

static uint32 _DrvJpeRcUtilCountSignBit(int32 s32Val)
{
    uint32 u32Cnt = 0;
    uint32 u32Val = (s32Val < 0) ? ~s32Val : s32Val;

    if (u32Val == 0)
    {
        return 32;
    }

    if ((u32Val >> 16) == 0)
    {
        u32Val <<= 16;
        u32Cnt += 16;
    }
    if ((u32Val >> 24) == 0)
    {
        u32Val <<= 8;
        u32Cnt += 8;
    }
    if ((u32Val >> 28) == 0)
    {
        u32Val <<= 4;
        u32Cnt += 4;
    }
    if ((u32Val >> 30) == 0)
    {
        u32Val <<= 2;
        u32Cnt += 2;
    }
    if ((u32Val >> 31) == 0)
    {
        u32Cnt += 1;
    }

    return u32Cnt;
}

static JPE_FLOAT_T _DrvJpeRcUtilNormalize(int32 s32Sig, int32 s32Exp)
{
    JPE_FLOAT_T stFloat;
    uint32      u32Shift = _DrvJpeRcUtilCountSignBit(s32Sig) - 1;

    s32Sig = s32Sig << u32Shift;
    s32Exp = s32Exp - u32Shift;

    stFloat.sig = s32Sig >> 16;
    stFloat.exp = HalVcodecMathIntClip3(JPE_FLOAT_EXP_MIN, JPE_FLOAT_EXP_MAX, s32Exp + 16);
    if (stFloat.sig == 0)
    {
        stFloat.exp = JPE_FLOAT_EXP_MIN;
    }

    return stFloat;
}

JPE_FLOAT_T DrvJpeRcUtilFinit(int32 s32Sig, int32 s32Exp)
{
    return _DrvJpeRcUtilNormalize(s32Sig, s32Exp);
}

JPE_FLOAT_T DrvJpeRcUtilFloatAdd(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY)
{
    int32 s32Sig1  = stFloatX.sig << 15;
    int32 s32Sig2  = stFloatY.sig << 15;
    int32 s32Shift = stFloatX.exp - stFloatY.exp;
    int32 s32Exp;

    if (s32Shift >= 0)
    {
        s32Exp = stFloatX.exp - 15;
        s32Sig2 >>= HalVcodecMathIntMin(s32Shift, 31);
    }
    else
    {
        s32Exp = stFloatY.exp - 15;
        s32Sig1 >>= HalVcodecMathIntMin(-s32Shift, 31);
    }

    return _DrvJpeRcUtilNormalize(s32Sig1 + s32Sig2, s32Exp);
}

JPE_FLOAT_T DrvJpeRcUtilFloatSub(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY)
{
    int32 s32Sig1 = stFloatX.sig << 15;
    int32 s32Sig2 = stFloatY.sig << 15;
    int32 shift   = stFloatX.exp - stFloatY.exp;
    int32 s32Exp;

    if (shift >= 0)
    {
        s32Exp = stFloatX.exp - 15;
        s32Sig2 >>= HalVcodecMathIntMin(shift, 31);
    }
    else
    {
        s32Exp = stFloatY.exp - 15;
        s32Sig1 >>= HalVcodecMathIntMin(-shift, 31);
    }

    return _DrvJpeRcUtilNormalize(s32Sig1 - s32Sig2, s32Exp);
}

JPE_FLOAT_T DrvJpeRcUtilFloatMul(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY)
{
    int32 s32Sig = stFloatX.sig * stFloatY.sig;
    int32 s32Exp = stFloatX.exp + stFloatY.exp;

    return _DrvJpeRcUtilNormalize(s32Sig, s32Exp);
}

JPE_FLOAT_T DrvJpeRcUtilFloatDiv(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY)
{
    int32 s32Sig = stFloatX.sig;
    int32 s32Exp;

    if (stFloatY.sig == 0)
    {
        s32Exp = JPE_FLOAT_EXP_MAX;
    }
    else
    {
        s32Sig = (s32Sig << 16) / stFloatY.sig;
        s32Exp = stFloatX.exp - 16 - stFloatY.exp;
    }

    return _DrvJpeRcUtilNormalize(s32Sig, s32Exp);
}

JPE_FLOAT_T DrvJpeRcUtilFloatLog2(JPE_FLOAT_T stFloatX)
{
    const int s32Precision = 24;

    if (stFloatX.sig <= 0)
    {
        return _DrvJpeRcUtilNormalize(-1, JPE_FLOAT_EXP_MAX);
    }

    if (stFloatX.exp < -142 || stFloatX.exp > 113)
    {
        return _DrvJpeRcUtilNormalize(stFloatX.exp, 0);
    }
    else
    {
        int    i;
        int32  s32Y   = (stFloatX.exp + 14) << s32Precision;
        int32  s32B   = 1 << (s32Precision - 1);
        uint32 u32Sig = stFloatX.sig << 1;

        for (i = 0; i < s32Precision; i++)
        {
            u32Sig = (u32Sig * u32Sig) >> 15;
            if (u32Sig & 0x10000)
            {
                u32Sig >>= 1;
                s32Y += s32B;
            }
            s32B >>= 1;
        }

        return _DrvJpeRcUtilNormalize(s32Y, -s32Precision);
    }
}

JPE_FLOAT_T DrvJpeRcUtilFloatPower2(JPE_FLOAT_T x)
{
    const JPE_FLOAT_T coeff[5] = {{22713, -15}, {31487, -17}, {29100, -19}, {20171, -21}, {22370, -24}};

    if (x.exp >= 0)
    {
        return _DrvJpeRcUtilNormalize(1, x.sig << HalVcodecMathIntMin(x.exp, 16));
    }
    else
    {
        int     i;
        JPE_FLOAT_T stIntX;
        JPE_FLOAT_T stFracX;
        JPE_FLOAT_T stFracXn;
        JPE_FLOAT_T sum = _DrvJpeRcUtilNormalize(1, 0);

        stIntX   = _DrvJpeRcUtilNormalize(x.sig >> HalVcodecMathIntMin(-x.exp, 16), 0);
        stFracX  = DrvJpeRcUtilFloatSub(x, stIntX);
        stFracXn = stFracX;

        for (i = 0; i < 5; i++)
        {
            JPE_FLOAT_T tmp = DrvJpeRcUtilFloatMul(coeff[i], stFracXn);

            sum      = DrvJpeRcUtilFloatAdd(sum, tmp);
            stFracXn = DrvJpeRcUtilFloatMul(stFracXn, stFracX);
        }

        return _DrvJpeRcUtilNormalize(sum.sig, sum.exp + (stIntX.sig >> -stIntX.exp));
    }
}

int32 DrvJpeRcUtilFloatInt(JPE_FLOAT_T stFloatX)
{
    int32 s32Val;

    if (stFloatX.exp >= 0)
    {
        s32Val = stFloatX.sig << HalVcodecMathIntMin(stFloatX.exp, 16);
    }
    else if (stFloatX.exp >= -31)
    {
        int32 s32Shift = -stFloatX.exp;
        int32 s32Round = 1 << (s32Shift - 1);

        s32Val = (stFloatX.sig + s32Round) >> s32Shift;
    }
    else
    {
        s32Val = 0;
    }

    return s32Val;
}

JPE_FLOAT_T DrvJpeRcUtilFloatMin(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY)
{
    JPE_FLOAT_T stTmp;

    stTmp = DrvJpeRcUtilFloatSub(stFloatX, stFloatY);

    return (stTmp.sig < 0) ? stFloatX : stFloatY;
}

JPE_FLOAT_T DrvJpeRcUtilFloatMax(JPE_FLOAT_T stFloatX, JPE_FLOAT_T stFloatY)
{
    JPE_FLOAT_T stTmp;

    stTmp = DrvJpeRcUtilFloatSub(stFloatX, stFloatY);

    return (stTmp.sig > 0) ? stFloatX : stFloatY;
}

JPE_FLOAT_T DrvJpeRcUtilFloatMinMax(JPE_FLOAT_T stMin, JPE_FLOAT_T stMax, JPE_FLOAT_T stFloatX)
{
    return DrvJpeRcUtilFloatMin(stMax, DrvJpeRcUtilFloatMax(stMin, stFloatX));
}
