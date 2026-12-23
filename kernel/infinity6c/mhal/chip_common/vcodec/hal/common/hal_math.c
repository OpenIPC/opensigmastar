#include "cam_os_wrapper.h"
#include "../../drv/common/inc/drv_venc_sys.h"
#include "inc/mhve_def.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_ASSERT(line, cond, msg)                                     \
    do                                                                  \
    {                                                                   \
        if (!(cond))                                                    \
            VEN_ERR("[%s %d] assert !!:%s\n", __FUNCTION__, line, msg); \
    } while (0)

#define VEN_DIV_ZERO_CHECK(line, x)                                              \
    do                                                                           \
    {                                                                            \
        if ((x) == 0)                                                            \
            VEN_ERR("[%s %d] division by zero !!:%s\n", __FUNCTION__, line, #x); \
    } while (0)

#define VEN_INT_MAX 0x7FFFFFFF

inline int HalVcodecMathIntMin(int s32A, int s32B);
inline int HalVcodecMathIntMax(int s32A, int s32B);
int HalVcodecMathIntAbs(int s32A);
int HalVcodecMathIntClip3(int s32Low, int s32High, int s32Value);
inline uint32 HalVcodecMathUintMin(uint32 u32A, uint32 u32B);
inline uint32 HalVcodecMathUintMax(uint32 u32A, uint32 u32B);
uint32 HalVcodecMathUintClip3(uint32 u32Low, uint32 u32High, uint32 u32Value);
int64 HalVcodecMathI64Clip3(int64 s64Min, int64 s64Max, int64 S64Value);
uint64 HalVcodecMathU64Clip3(uint64 u64Min, uint64 u64Max, uint64 u64Value);
static inline uint32 _HalVcodecMathPowOfTwo(int s32Value);
uint32 HalVcodecMathFSqrt(uint32 u32Value);
static inline uint32 _HalVcodecMathFloatLog2RangelTo2(uint32 u32Value);
static inline uint32 _HalVcodecMathFloatLog2(uint32 u32Value);
int HalVcodecMathFloatLog(uint32 u32Value);
static inline uint32 _HalVcodecMathFExpFrac(uint32 u32Value);
static inline uint32 _HalVcodecMathFPowFrac(uint32 u32A, int s32Exponment);
static inline uint64 _HalVcodecMathHighPreciAxB(uint64 u64ValueA, uint64 u64ValueB);
static inline uint64 _HalVcodecMathFPow64IntHighOrder(uint32 u32Base, int s32Exponment);
static uint64 _HalVcodecMathFPow64Int(uint32 u32Base, int s32Exponment);
uint32 HalVcodecMathFExp(int s32Exponment);
uint64 HalVcodecMathFPow64(uint32 u32Base, int s32Exponment);

uint64 g_u64Remainder;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_MHE_DEFAULT;

inline int HalVcodecMathIntMin(int s32A, int s32B)
{
    return (s32A < s32B) ? s32A : s32B;
}

inline int HalVcodecMathIntMax(int s32A, int s32B)
{
    return (s32A > s32B) ? s32A : s32B;
}

int HalVcodecMathIntAbs(int s32A)
{
    return (s32A < 0) ? -s32A : s32A;
}

int HalVcodecMathIntClip3(int s32Low, int s32High, int s32Value)
{
    s32Value = HalVcodecMathIntMax(s32Value, s32Low);
    s32Value = HalVcodecMathIntMin(s32Value, s32High);
    return s32Value;
}

inline uint32 HalVcodecMathUintMin(uint32 u32A, uint32 u32B)
{
    return (u32A < u32B) ? u32A : u32B;
}

inline uint32 HalVcodecMathUintMax(uint32 u32A, uint32 u32B)
{
    return (u32A > u32B) ? u32A : u32B;
}

uint32 HalVcodecMathUintClip3(uint32 u32Low, uint32 u32High, uint32 u32Value)
{
    u32Value = HalVcodecMathUintMax(u32Value, u32Low);
    u32Value = HalVcodecMathUintMin(u32Value, u32High);
    return u32Value;
}

int64 HalVcodecMathI64Clip3(int64 s64Min, int64 s64Max, int64 S64Value)
{
    return (S64Value > s64Max) ? s64Max : ((S64Value < s64Min) ? s64Min : S64Value);
}

uint64 HalVcodecMathU64Clip3(uint64 u64Min, uint64 u64Max, uint64 u64Value)
{
    return (u64Value > u64Max) ? u64Max : ((u64Value < u64Min) ? u64Min : u64Value);
}

static inline uint32 _HalVcodecMathPowOfTwo(int s32Value)
{
    int s32Ret = -1;

    while (s32Value)
    {
        s32Ret++;
        s32Value >>= 1;
    }

    return (s32Ret < 0) ? 0 : s32Ret;
}

uint32 HalVcodecMathFSqrt(uint32 u32Value)
{
    uint64 u64XOrg, u64XUpdate, u64XIncr;
    int s32BitNum = _HalVcodecMathPowOfTwo(u32Value >> 16);
    int s32SqrtBitNum = s32BitNum >> 1;
    int s32GuessInt = 1 << s32SqrtBitNum;

    u64XOrg = (uint64)u32Value << 16;
    u64XUpdate = (int64)s32GuessInt << 16;

    if (u64XOrg == 0)
        return 0;

    VEN_DIV_ZERO_CHECK(103, u64XUpdate);
    u64XIncr = CamOsMathDivU64(u64XOrg, u64XUpdate, &g_u64Remainder);
    u64XUpdate = (u64XUpdate + u64XIncr) >> 1;
    VEN_DIV_ZERO_CHECK(106, u64XUpdate);
    u64XIncr = CamOsMathDivU64(u64XOrg, u64XUpdate, &g_u64Remainder);
    u64XUpdate = (u64XUpdate + u64XIncr) >> 1;
    VEN_DIV_ZERO_CHECK(109, u64XUpdate);
    u64XIncr = CamOsMathDivU64(u64XOrg, u64XUpdate, &g_u64Remainder);
    u64XUpdate = (u64XUpdate + u64XIncr) >> 1;
    VEN_DIV_ZERO_CHECK(112, u64XUpdate);
    u64XIncr = CamOsMathDivU64(u64XOrg, u64XUpdate, &g_u64Remainder);
    u64XUpdate = (u64XUpdate + u64XIncr) >> 1;

    return (uint32)u64XUpdate;
}

static inline uint32 _HalVcodecMathFloatLog2RangelTo2(uint32 u32Value)
{
    int s32Precision = 16, s32Iter;
    uint32 u32BitPrecision = 1 << (s32Precision - 1);
    uint32 u32Y = 0;
    int64 s64Z;

    VEN_ASSERT(132, u32Value != 0, "x=0");

    while (u32Value < (1 << s32Precision))
    {
        u32Value <<= 1;
        u32Y -= 1 << s32Precision;
    }

    while (u32Value >= (2 << s32Precision))
    {
        u32Value >>= 1;
        u32Y += 1 << s32Precision;
    }

    s64Z = u32Value;

    for (s32Iter = 0; s32Iter < s32Precision; s32Iter++)
    {
        s64Z = (s64Z * s64Z) >> s32Precision;
        if (s64Z >= (2 << s32Precision))
        {
            s64Z >>= 1;
            u32Y += u32BitPrecision;
        }
        u32BitPrecision >>= 1;
    }

    return u32Y;
}

static inline uint32 _HalVcodecMathFloatLog2(uint32 u32Value)
{
    int s32B = _HalVcodecMathPowOfTwo(u32Value >> 16);
    int64 s64A = u32Value >> s32B;
    int64 s64Log2A = _HalVcodecMathFloatLog2RangelTo2(s64A);
    int64 s64Log2X = s64Log2A + (s32B << 16);

    return s64Log2X;
}

int HalVcodecMathFloatLog(uint32 u32Value)
{
    int s32IntOfX = u32Value >> 16;
    int s32NormX;
    int64 s64LogX;

    if (u32Value == 0)
        return 0x80000000;
    if (u32Value == 1)
        return -726817;

    s32NormX = (s32IntOfX == 0) ? CamOsMathDivS64((int64)1 << 32, u32Value, &g_u64Remainder) : u32Value;

    s64LogX = ((uint64)_HalVcodecMathFloatLog2(s32NormX) * 0x58B90BFC) >> 31;
    s64LogX = (s32IntOfX == 0) ? -s64LogX : s64LogX;

    return s64LogX;
}

static inline uint32 _HalVcodecMathFExpFrac(uint32 u32Value)
{
    int s32PrecisionBit = 24;
    int64 s64Denom, s64Nom, s64CommonEvenTerm, s64CcommonOddterm;
    int64 u64XOrg = u32Value << (s32PrecisionBit - 16);
    int64 s64Ret;

    int64 s64C0 = 1 << s32PrecisionBit;
    int64 s64C1 = u64XOrg >> 1;
    int64 s64C2 = (u64XOrg * s64C1) >> (s32PrecisionBit + 2);
    int64 s64C3 = (u64XOrg * s64C2 * 0x2AAB) >> (s32PrecisionBit + 16);
    int64 s64C4 = (u64XOrg * s64C3) >> (s32PrecisionBit + 3);
    int64 s64C5 = (u64XOrg * s64C4 * 0x1999) >> (s32PrecisionBit + 16);

    s64CommonEvenTerm = s64C0 + s64C2 + s64C4;
    s64CcommonOddterm = s64C1 + s64C3 + s64C5;
    s64Nom = s64CommonEvenTerm + s64CcommonOddterm;
    s64Denom = s64CommonEvenTerm - s64CcommonOddterm;

    s64Ret = CamOsMathDivS64(s64Nom << 16, s64Denom, &g_u64Remainder);

    return s64Ret;
}

static inline uint32 _HalVcodecMathFPowFrac(uint32 u32A, int s32Exponment)
{
    int64 s64YXLnA;
    uint32 ret;

    int s32LnA = HalVcodecMathFloatLog(u32A);
    int s32SignLnA = (uint32)s32LnA >> 31;
    int s32SignExponment = (uint32)s32Exponment >> 31;
    int s32SignYXLnA = s32SignLnA ^ s32SignExponment;
    int s32AbsLnA = HalVcodecMathIntAbs(s32LnA);
    int s32AbsExponment = HalVcodecMathIntAbs(s32Exponment);
    int64 s64AbsYXAbsLnA = ((int64)s32AbsExponment * s32AbsLnA) >> 16;

    if (s64AbsYXAbsLnA > VEN_INT_MAX)
        s64AbsYXAbsLnA = VEN_INT_MAX;

    s64YXLnA = s32SignYXLnA ? -s64AbsYXAbsLnA : s64AbsYXAbsLnA;

    ret = HalVcodecMathFExp(s64YXLnA);

    return ret;
}

static inline uint64 _HalVcodecMathHighPreciAxB(uint64 u64ValueA, uint64 u64ValueB)
{
    uint64 u64IntA = u64ValueA >> 16;
    uint64 u64IntB = u64ValueB >> 16;
    uint64 u64FracA = u64ValueA & 0xFFFF;
    uint64 u64FracB = u64ValueB & 0xFFFF;

    uint64 u64IntMul = (u64IntA * u64IntB) << 16;
    uint64 u64FracMul = (u64FracA * u64FracB) >> 16;
    uint64 u64CrossMul = u64IntA * u64FracB + u64FracA * u64IntB;

    return u64IntMul + u64FracMul + u64CrossMul;
}

static inline uint64 _HalVcodecMathFPow64IntHighOrder(uint32 u32Base, int s32Exponment)
{
    uint64 u64Rst = 1 << 16;
    uint64 u64Pwr = u32Base;
    int s32BitPos;

    for (s32BitPos = s32Exponment; s32BitPos != 0; s32BitPos >>= 1)
    {
        if (s32BitPos & 1)
            u64Rst = _HalVcodecMathHighPreciAxB(u64Rst, u64Pwr);

        u64Pwr = _HalVcodecMathHighPreciAxB(u64Pwr, u64Pwr);
    }

    return u64Rst;
}

static uint64 _HalVcodecMathFPow64Int(uint32 u32Base, int s32Exponment)
{
    uint64 u64Rst;
    uint64 u64Ret;
    int s32AbsExp = HalVcodecMathIntAbs(s32Exponment);

    if (s32Exponment == 0)
        return 1 << 16;

    if (s32AbsExp == 1)
    {
        u64Rst = u32Base;
    }
    else if (s32AbsExp == 2)
    {
        u64Rst = (uint64)u32Base * u32Base;
        VEN_DIV_ZERO_CHECK(312, u64Rst);
        u64Ret = (s32Exponment > 0) ? (u64Rst >> 16) : CamOsMathDivS64((int64)1 << 48, u64Rst, &g_u64Remainder);
        return u64Ret;
    }
    else
    {
        u64Rst = _HalVcodecMathFPow64IntHighOrder(u32Base, s32AbsExp);
    }

    u64Ret = (s32Exponment > 0)
                 ? u64Rst
                 : (u64Rst ? CamOsMathDivU64((uint64)1 << 32, u64Rst, &g_u64Remainder) : ((uint64)1 << 32));

    return u64Ret;
}

uint32 HalVcodecMathFExp(int s32Exponment)
{
    uint32 u32Euler = 0x2B7E1;
    uint32 u32AbsExp = HalVcodecMathIntAbs(s32Exponment);
    uint32 u32Integer = u32AbsExp >> 16;
    uint32 u32Fraction = u32AbsExp & 0xFFFF;
    int64 s64ExpFrac, s64ExpInt, s64Rst;

    s64ExpFrac = _HalVcodecMathFExpFrac(u32Fraction);
    s64ExpInt = _HalVcodecMathFPow64Int(u32Euler, u32Integer);
    s64Rst = s64ExpFrac * s64ExpInt;

    if (s64Rst == 0 && s32Exponment < 0)
        VEN_DIV_ZERO_CHECK(346, s64Rst);

    s64Rst = (s32Exponment >= 0) ? (s64Rst >> 16) : CamOsMathDivS64((int64)1 << 48, s64Rst, &g_u64Remainder);

    return (s64Rst > 0xFFFFFFFFLL) ? 0xFFFFFFFF : s64Rst;
}

uint64 HalVcodecMathFPow64(uint32 u32Base, int s32Exponment)
{
    int s32AbsExp = HalVcodecMathIntAbs(s32Exponment);
    int integer = (s32Exponment >= 0) ? (s32AbsExp >> 16) : -(s32AbsExp >> 16);
    int fraction = s32Exponment - (integer << 16);
    uint32 u32PowFrac;
    uint64 u32PowInt;
    uint64 u64Rst;

    if (s32Exponment == 0)
        return 1 << 16;

    if (u32Base == 0)
        return 0;

    u32PowFrac = _HalVcodecMathFPowFrac(u32Base, fraction);
    u32PowInt = _HalVcodecMathFPow64Int(u32Base, integer);

    u64Rst = u32PowFrac * u32PowInt;
    u64Rst = ((u64Rst >> 16) == 0) ? 1 : (u64Rst >> 16);

    return u64Rst;
}
