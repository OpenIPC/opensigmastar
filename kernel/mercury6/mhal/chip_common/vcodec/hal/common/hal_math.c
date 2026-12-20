#include "cam_os_wrapper.h"
#include "../../drv/common/inc/drv_venc_sys.h"
#include "../m6/common/inc/mhve_def.h"

uint64 g_uiremainder;

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_ASSERT(line, cond, msg)                                              \
    do                                                                           \
    {                                                                            \
        if (!(cond))                                                             \
            VEN_ERR("[%s %d] assert !!:%s\n", __FUNCTION__, line, msg);         \
    } while (0)

#define VEN_DIV_ZERO_CHECK(line, x)                                              \
    do                                                                           \
    {                                                                            \
        if ((x) == 0)                                                            \
            VEN_ERR("[%s %d] division by zero !!:%s\n", __FUNCTION__, line, #x); \
    } while (0)

#define INT_MAX_VAL 0x7FFFFFFF

inline int iMin(int a, int b);
inline int iMax(int a, int b);
int iAbs(int a);
int iClip3(int low, int high, int x);
inline uint32 uiMin(uint32 a, uint32 b);
inline uint32 uiMax(uint32 a, uint32 b);
uint32 uClip3(uint32 low, uint32 high, uint32 x);
int64 i64Clip3(int64 min, int64 max, int64 var);
uint64 u64Clip3(uint64 min, uint64 max, uint64 var);
static inline uint32 pow_of_two(int x);
uint32 fSqrt(uint32 x);
static inline uint32 fLog2_range1_to_2(uint32 x);
static inline uint32 fLog2(uint32 x);
int fLog(uint32 x);
static inline uint32 fExp_frac(uint32 x);
static inline uint32 fPow_frac(uint32 A, int exponment);
static inline uint64 high_preci_AxB(uint64 A, uint64 B);
static inline uint64 fPow64_int_high_order(uint32 base, int exponment);
static inline uint64 fPow64_int(uint32 base, int exponment);
uint32 fExp(int exponment);
uint64 fPow64(uint32 base, int exponment);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_MHE_DEFAULT;

inline int iMin(int a, int b)
{
    return (a < b) ? a : b;
}

inline int iMax(int a, int b)
{
    return (a > b) ? a : b;
}

int iAbs(int a)
{
    return (a < 0) ? -a : a;
}

int iClip3(int low, int high, int x)
{
    x = iMax(x, low);
    x = iMin(x, high);
    return x;
}

inline uint32 uiMin(uint32 a, uint32 b)
{
    return (a < b) ? a : b;
}

inline uint32 uiMax(uint32 a, uint32 b)
{
    return (a > b) ? a : b;
}

uint32 uClip3(uint32 low, uint32 high, uint32 x)
{
    x = uiMax(x, low);
    x = uiMin(x, high);
    return x;
}

int64 i64Clip3(int64 min, int64 max, int64 var)
{
    return (var > max) ? max : ((var < min) ? min : var);
}

uint64 u64Clip3(uint64 min, uint64 max, uint64 var)
{
    return (var > max) ? max : ((var < min) ? min : var);
}

static inline uint32 pow_of_two(int x)
{
    int p = -1;

    while (x)
    {
        p++;
        x >>= 1;
    }

    return (p < 0) ? 0 : p;
}

uint32 fSqrt(uint32 x)
{
    uint64 x_org, x_update, x_incr;
    int bit_num = pow_of_two(x >> 16);
    int sqrt_bit_num = bit_num >> 1;
    int guess_int = 1 << sqrt_bit_num;

    x_org = (uint64)x << 16;
    x_update = (int64)guess_int << 16;

    if (x_org == 0)
        return 0;

    VEN_DIV_ZERO_CHECK(77, x_update);
    x_incr = CamOsMathDivU64(x_org, x_update, &g_uiremainder);
    x_update = (x_update + x_incr) >> 1;
    VEN_DIV_ZERO_CHECK(80, x_update);
    x_incr = CamOsMathDivU64(x_org, x_update, &g_uiremainder);
    x_update = (x_update + x_incr) >> 1;
    VEN_DIV_ZERO_CHECK(83, x_update);
    x_incr = CamOsMathDivU64(x_org, x_update, &g_uiremainder);
    x_update = (x_update + x_incr) >> 1;
    VEN_DIV_ZERO_CHECK(86, x_update);
    x_incr = CamOsMathDivU64(x_org, x_update, &g_uiremainder);
    x_update = (x_update + x_incr) >> 1;

    return (uint32)x_update;
}

static inline uint32 fLog2_range1_to_2(uint32 x)
{
    int precision = 16, iter;
    uint32 b = 1 << (precision - 1);
    uint32 y = 0;
    int64 z;

    VEN_ASSERT(105, x != 0, "x=0");

    while (x < (1 << precision))
    {
        x <<= 1;
        y -= 1 << precision;
    }

    while (x >= (2 << precision))
    {
        x >>= 1;
        y += 1 << precision;
    }

    z = x;

    for (iter = 0; iter < precision; iter++)
    {
        z = (z * z) >> precision;
        if (z >= (2 << precision))
        {
            z >>= 1;
            y += b;
        }
        b >>= 1;
    }

    return y;
}

static inline uint32 fLog2(uint32 x)
{
    int intOfx = x >> 16;
    int B = pow_of_two(intOfx);
    int64 A = x >> B;
    int64 log2_A = fLog2_range1_to_2(A);
    int64 log2_x = log2_A + (B << 16);

    return log2_x;
}

int fLog(uint32 x)
{
    int intOfx = x >> 16;
    int norm_x;
    int64 log_x;

    if (x == 0)
        return 0x80000000;
    if (x == 1)
        return -726817;

    norm_x = (intOfx == 0) ? CamOsMathDivS64((int64)1 << 32, x, &g_uiremainder) : x;

    log_x = ((uint64)fLog2(norm_x) * 0x58B90BFC) >> 31;
    log_x = (intOfx == 0) ? -log_x : log_x;

    return log_x;
}

static inline uint32 fExp_frac(uint32 x)
{
    int PrecisionBit = 24;
    int64 denom, nom, common_c_0_2_4_term, common_c_1_3_5_term;
    int64 x_org = x << (PrecisionBit - 16);
    int64 ret;

    int64 c_0 = 1 << PrecisionBit;
    int64 c_1 = x_org >> 1;
    int64 c_2 = (x_org * c_1) >> (PrecisionBit + 2);
    int64 c_3 = (x_org * c_2 * 0x2AAB) >> (PrecisionBit + 16);
    int64 c_4 = (x_org * c_3) >> (PrecisionBit + 3);
    int64 c_5 = (x_org * c_4 * 0x1999) >> (PrecisionBit + 16);

    common_c_0_2_4_term = c_0 + c_2 + c_4;
    common_c_1_3_5_term = c_1 + c_3 + c_5;
    nom = common_c_0_2_4_term + common_c_1_3_5_term;
    denom = common_c_0_2_4_term - common_c_1_3_5_term;

    ret = CamOsMathDivS64(nom << 16, denom, &g_uiremainder);

    return ret;
}

static inline uint32 fPow_frac(uint32 A, int exponment)
{
    int64 Y_x_ln_A;
    uint32 ret;

    int ln_A = fLog(A);
    int sign_ln_A = (uint32)ln_A >> 31;
    int sign_exponment = (uint32)exponment >> 31;
    int sign_Y_x_ln_A = sign_ln_A ^ sign_exponment;
    int abs_ln_A = iAbs(ln_A);
    int abs_exponment = iAbs(exponment);
    int64 abs_Y_x_abs_ln_A = ((int64)abs_exponment * abs_ln_A) >> 16;

    if (abs_Y_x_abs_ln_A > INT_MAX_VAL)
    {
        VEN_WRN("abs_Y_x_abs_ln_A(%lld), INT_MAX(%u)\n", abs_Y_x_abs_ln_A, INT_MAX_VAL);
        abs_Y_x_abs_ln_A = INT_MAX_VAL;
    }

    Y_x_ln_A = sign_Y_x_ln_A ? -abs_Y_x_abs_ln_A : abs_Y_x_abs_ln_A;

    ret = fExp(Y_x_ln_A);

    return ret;
}

static inline uint64 high_preci_AxB(uint64 A, uint64 B)
{
    uint64 int_A = A >> 16;
    uint64 int_B = B >> 16;
    uint64 frac_A = A & 0xFFFF;
    uint64 frac_B = B & 0xFFFF;

    uint64 int_mul = (int_A * int_B) << 16;
    uint64 frac_mul = (frac_A * frac_B) >> 16;
    uint64 cross_mul = int_A * frac_B + frac_A * int_B;

    return int_mul + frac_mul + cross_mul;
}

static inline uint64 fPow64_int_high_order(uint32 base, int exponment)
{
    uint64 rst = 1 << 16;
    uint64 pwr = base;
    int bit_pos;

    for (bit_pos = exponment; bit_pos != 0; bit_pos >>= 1)
    {
        if (bit_pos & 1)
            rst = high_preci_AxB(rst, pwr);

        pwr = high_preci_AxB(pwr, pwr);
    }

    return rst;
}

static inline uint64 fPow64_int(uint32 base, int exponment)
{
    uint64 rst;
    int n = iAbs(exponment);

    if (exponment == 0)
        return 1 << 16;

    if (n == 1)
    {
        rst = base;
    }
    else if (n == 2)
    {
        rst = (uint64)base * base;
        VEN_DIV_ZERO_CHECK(267, rst);
        return (exponment > 0) ? (rst >> 16) : CamOsMathDivS64((int64)1 << 48, rst, &g_uiremainder);
    }
    else
    {
        rst = fPow64_int_high_order(base, n);
    }

    rst = (exponment > 0) ? rst : (rst ? CamOsMathDivU64((uint64)1 << 32, rst, &g_uiremainder) : ((uint64)1 << 32));

    return rst;
}

uint32 fExp(int exponment)
{
    uint32 Euler = 0x2B7E1;
    uint32 n = iAbs(exponment);
    uint32 integer = n >> 16;
    uint32 fraction = n & 0xFFFF;
    int64 exp_frac, exp_int, rst;

    exp_frac = fExp_frac(fraction);
    exp_int = fPow64_int(Euler, integer);
    rst = exp_frac * exp_int;

    if (rst == 0 && exponment < 0)
    {
        VEN_DIV_ZERO_CHECK(291, rst);
        VEN_WRN("rst(%lld), exponment(%d)\n", rst, exponment);
    }

    rst = (exponment >= 0) ? (rst >> 16) : CamOsMathDivS64((int64)1 << 48, rst, &g_uiremainder);

    return (rst > 0xFFFFFFFFLL) ? 0xFFFFFFFF : rst;
}

uint64 fPow64(uint32 base, int exponment)
{
    int abs_exp = iAbs(exponment);
    int integer = (exponment >= 0) ? (abs_exp >> 16) : -(abs_exp >> 16);
    int fraction = exponment - (integer << 16);
    uint32 pow_frac;
    uint64 pow_int;
    uint64 rst;

    if (exponment == 0)
        return 1 << 16;

    if (base == 0)
        return 0;

    pow_frac = fPow_frac(base, fraction);
    pow_int = fPow64_int(base, integer);

    rst = pow_frac * pow_int;
    rst = ((rst >> 16) == 0) ? 1 : (rst >> 16);

    return rst;
}
