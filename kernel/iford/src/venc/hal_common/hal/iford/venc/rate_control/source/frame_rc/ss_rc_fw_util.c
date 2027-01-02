#include <linux/kernel.h>
#include "ss_rc_fw_util.h"

void fw_util_queue_init(fw_util_queue_t *queue, int size)
{
    queue->size = size;
    queue->rd_ptr = 0;
    queue->wr_ptr = 0;
    queue->msb_rd = 0;
    queue->msb_wr = 0;
}

static void fw_util_queue_inc(fw_util_queue_t *queue, unsigned int *ptr, int *msb)
{
    (*ptr)++;
    if (*ptr == queue->size)
    {
        *msb = *msb ^ 1;
        *ptr = 0;
    }
}

void fw_util_queue_put(fw_util_queue_t *queue, int item)
{
    queue->data[queue->wr_ptr] = item;
    fw_util_queue_inc(queue, &queue->wr_ptr, &queue->msb_wr);
}

int fw_util_queue_get(fw_util_queue_t *queue)
{
    int val;

    val = queue->data[queue->rd_ptr];
    fw_util_queue_inc(queue, &queue->rd_ptr, &queue->msb_rd);
    return val;
}

int fw_util_queue_read(fw_util_queue_t *queue, int idx)
{
    return queue->data[(queue->rd_ptr + idx) % queue->size];
}

int fw_util_queue_last_idx(fw_util_queue_t *queue)
{
    int last_idx;

    last_idx = (queue->wr_ptr - 1 + queue->msb_wr * queue->size) - (queue->rd_ptr + queue->msb_rd * queue->size);
    while (last_idx < 0)
    {
        last_idx += queue->size;
    }
    while (last_idx > queue->size)
    {
        last_idx -= queue->size;
    }
    return last_idx;
}

int fw_util_queue_empty(fw_util_queue_t *queue)
{
    return queue->wr_ptr == queue->rd_ptr && queue->msb_wr == queue->msb_rd;
}

int fw_util_queue_full(fw_util_queue_t *queue)
{
    return queue->wr_ptr == queue->rd_ptr && queue->msb_wr != queue->msb_rd;
}

int fw_util_queue_valid(fw_util_queue_t *queue)
{
    return queue->wr_ptr > queue->rd_ptr;
}

s32 fw_util_abs(s32 x)
{
    return x < 0 ? -x : x;
}

s32 fw_util_min(s32 x, s32 y)
{
    return x < y ? x : y;
}

u32 fw_util_umin(u32 x, u32 y)
{
    return x < y ? x : y;
}

s32 fw_util_max(s32 x, s32 y)
{
    return x < y ? y : x;
}

s32 fw_util_min_max(s32 min, s32 max, s32 x)
{
    return x < min ? min : (x < max ? x : max);
}

s64 fw_util_min_64b(s64 x, s64 y)
{
    return x < y ? x : y;
}

s64 fw_util_max_64b(s64 x, s64 y)
{
    return x > y ? x : y;
}

s64 fw_util_min_max_64b(s64 min, s64 max, s64 x)
{
    return x < min ? min : (x < max ? x : max);
}

s32 fw_util_round_divide(s32 dividend, s32 divisor)
{
    return (dividend + (divisor >> 1)) / divisor;
}

u32 fw_util_min_max_ui(u32 min, u32 max, u32 x)
{
    return x < min ? min : (x < max ? x : max);
}

s32 fw_util_divide_ceil(s32 x, s32 divisor)
{
    int iVar1;

    iVar1 = ((int)(x + divisor + -1) / (int)(divisor));
    return iVar1;
}

u32 fw_util_sqrt(u32 x)
{
    u32 op  = x;
    u32 res = 0;
    u32 one = 1 << 30;

    while (one > op)
    {
        one >>= 2;
    }
    while (one != 0)
    {
        if (op >= res + one)
        {
            op  = op - (res + one);
            res = res + 2 * one;
        }
        res >>= 1;
        one >>= 2;
    }
    return res;
}

s32 fw_util_msb(s32 max_bit, s32 input)
{
    s32 msb = 0;
    s32 val;
    s32 i;

    for (i = max_bit - 1; i >= 0; i--)
    {
        val = input & (1 << i);
        if (val != 0)
        {
            msb = i;
            break;
        }
    }
    return msb;
}

s32 fw_util_msb_u64(s32 max_bit, u64 input)
{
    s32 msb = 0;
    u64 val;
    s32 i;

    for (i = max_bit - 1; i >= 0; i--)
    {
        val = input & ((u64)1 << i);
        if (val != 0)
        {
            msb = i;
            break;
        }
    }
    return msb;
}

u32 fw_util_ceil_log2(u32 x)
{
    u32 bits = 1;

    x = x - 1;
    while (x >>= 1)
    {
        bits++;
    }
    return bits;
}

s32 fw_util_align_floor(s32 x, s32 align)
{
    return x / align * align;
}

s32 fw_util_align_ceil(s32 x, s32 align)
{
    s32 val = x + align - 1;

    return fw_util_align_floor(val, align);
}

s32 fw_util_square(s32 x)
{
    return x * x;
}

static inline s32 int32_min_max(s32 min, s32 max, s32 x)
{
    if ((min <= x) && (min = x, max <= x))
        min = max;
    return min;
}

static inline s32 int32_min(s32 x, s32 y)
{
    if (y <= x)
        x = y;
    return x;
}

static u32 count_sign_bit(s32 x)
{
    u32 n = 0;

    x = x > ~x ? x : ~x;
    if (x == 0)
    {
        return 32;
    }
    if (((u32)x >> 16) == 0)
    {
        n += 16;
        x <<= 16;
    }
    if (((u32)x >> 24) == 0)
    {
        n += 8;
        x <<= 8;
    }
    if (((u32)x >> 28) == 0)
    {
        n += 4;
        x <<= 4;
    }
    if (((u32)x >> 30) == 0)
    {
        n += 2;
        x <<= 2;
    }
    if (((u32)x >> 31) == 0)
    {
        n += 1;
    }
    return n;
}

static FLOAT_T normalize(s32 sig, s32 exp)
{
    FLOAT_T f;
    u32     shift;

    shift = count_sign_bit(sig) - 1;
    f.sig = (sig << shift) >> 16;
    if (f.sig == 0)
    {
        f.exp = -32768;
    }
    else
    {
        f.exp = fw_util_min_max(-32768, 32767, exp - shift + 16);
    }
    return f;
}

static int fw_util_strlen(char *str)
{
    char *s;

    for (s = str; *s; ++s)
        ;
    return s - str;
}

FLOAT_T FINIT_U64(u64 sig, s32 exp)
{
    s32 msb;

    msb = fw_util_msb_u64(64, sig);
    if (msb > 30)
    {
        sig >>= msb - 30;
        exp += msb - 30;
    }
    return normalize((s32)sig, exp);
}

int FCONVERTtoI(FLOAT_T x)
{
    int fdec;
    int shift;

    if (x.exp > 0)
    {
        return 0x7fffffff;
    }
    shift = x.exp + 16;
    if (shift > 0)
    {
        fdec = x.sig << shift;
    }
    else
    {
        fdec = x.sig >> (-shift);
    }
    return fdec;
}

char *FCONVERTtoS(FLOAT_T x, char *szFloat)
{
    int   intval, decval, ndec;
    char *sz       = szFloat;
    int   sig      = abs(x.sig);
    int   exp      = abs(x.exp);
    int   max_size = 8, len;

    if (x.exp > 0)
    {
        intval = sig << exp;
        CamOsSnprintf(sz, max_size, "%d", intval);
    }
    else if (x.exp < 0)
    {
        intval = sig >> exp;
        decval = sig - (intval << exp);
        if (x.sig < 0)
        {
            intval = -intval;
        }
        CamOsSnprintf(sz, max_size, "%d.", intval);
        len = fw_util_strlen(sz);
        sz += len;
        max_size -= len;
        for (ndec = 0; ndec < 4 && max_size > 1; ndec++)
        {
            decval = decval * 10;
            intval = decval >> exp;
            decval = decval - (intval << exp);
            CamOsSnprintf(sz, max_size, "%d", intval);
            sz++;
            max_size--;
        }
    }
    return szFloat;
}

FLOAT_T FMIN(FLOAT_T x, FLOAT_T y)
{
    FLOAT_T tmp = SWFSUB(x, y);

    return tmp.sig < 0 ? x : y;
}

FLOAT_T FMAX(FLOAT_T x, FLOAT_T y)
{
    FLOAT_T tmp = SWFSUB(x, y);

    return tmp.sig > 0 ? x : y;
}

FLOAT_T FMINMAX(FLOAT_T min, FLOAT_T max, FLOAT_T x)
{
    return FMIN(max, FMAX(min, x));
}

FLOAT_T FABS(FLOAT_T x)
{
    x.sig = x.sig < 0 ? -x.sig : x.sig;
    return x;
}

int FGE(FLOAT_T x, FLOAT_T y)
{
    FLOAT_T tmp = SWFSUB(x, y);

    return tmp.sig >= 0;
}

int FGT(FLOAT_T x, FLOAT_T y)
{
    FLOAT_T tmp = SWFSUB(x, y);

    return tmp.sig > 0;
}

int FEQ(FLOAT_T x, FLOAT_T y)
{
    return x.sig == y.sig && x.exp == y.exp;
}

int FSIG(FLOAT_T x)
{
    return x.sig;
}

FLOAT_T SWFINIT(s32 sig, s32 exp)
{
    return normalize(sig, exp);
}

s32 SWFINT(FLOAT_T x)
{
    s32 val;

    if (x.exp >= 0)
    {
        val = x.sig << fw_util_min(x.exp, 16);
    }
    else if (x.exp >= -31)
    {
        s32 shift = -x.exp;
        s32 round = 1 << (shift - 1);

        val = (x.sig + round) >> shift;
    }
    else
    {
        val = 0;
    }
    return val;
}

FLOAT_T SWFADD(FLOAT_T x, FLOAT_T y)
{
    s32 sig1 = x.sig << 15;
    s32 sig2 = y.sig << 15;
    s32 exp;
    s32 shift = x.exp - y.exp;

    if (shift >= 0)
    {
        sig2 >>= fw_util_min(shift, 31);
        exp = x.exp - 15;
    }
    else
    {
        shift = y.exp - x.exp;
        sig1 >>= fw_util_min(shift, 31);
        exp = y.exp - 15;
    }
    return normalize(sig1 + sig2, exp);
}

FLOAT_T SWFSUB(FLOAT_T x, FLOAT_T y)
{
    s32 sig1 = x.sig << 15;
    s32 sig2 = y.sig << 15;
    s32 exp;
    s32 shift = x.exp - y.exp;

    if (shift >= 0)
    {
        sig2 >>= fw_util_min(shift, 31);
        exp = x.exp - 15;
    }
    else
    {
        shift = y.exp - x.exp;
        sig1 >>= fw_util_min(shift, 31);
        exp = y.exp - 15;
    }
    return normalize(sig1 - sig2, exp);
}

FLOAT_T SWFMUL(FLOAT_T x, FLOAT_T y)
{
    s32 sig = x.sig * y.sig;
    s32 exp = x.exp + y.exp;

    return normalize(sig, exp);
}

FLOAT_T SWFDIV(FLOAT_T x, FLOAT_T y)
{
    s32 sig;
    s32 exp;

    if (y.sig == 0)
    {
        sig = x.sig;
        exp = 0x7fff;
    }
    else
    {
        sig = (x.sig << 16) / y.sig;
        exp = x.exp - 16 - y.exp;
    }
    return normalize(sig, exp);
}

FLOAT_T SWFSQRT(FLOAT_T x)
{
    int     i, bits = 1;
    s16     sig[15] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384};
    u32     val;
    s32     shift;
    FLOAT_T tmp = SWFINIT(0, 0);

    if (x.sig < 0)
    {
        return tmp;
    }
    for (i = 14; i >= 0; i--)
    {
        if (sig[i] < x.sig)
        {
            bits = i + 1;
            break;
        }
    }
    shift = (31 - x.exp - bits) & ~1;
    tmp   = SWFINIT(x.sig, x.exp + shift);
    val   = SWFINT(tmp);
    val   = fw_util_sqrt(val);
    return SWFINIT(val, -shift / 2);
}

FLOAT_T SWFLOG2_wPrecision(FLOAT_T x, const int precision)
{
    if (x.sig <= 0)
    {
        return normalize(-1, 0x7fff);
    }
    if (x.exp + 14 > (0x7fffffff >> precision) || x.exp + 14 < ((s32)0x80000000 >> precision))
    {
        return normalize(x.exp, 0);
    }
    else
    {
        int i;
        s32 y   = (x.exp + 14) << precision;
        s32 b   = 1 << (precision - 1);
        u32 sig = x.sig << 1;

        for (i = 0; i < precision; i++)
        {
            sig = sig * sig;
            if (sig & 0x80000000)
            {
                y += b;
                sig >>= 16;
            }
            else
            {
                sig >>= 15;
            }
            b >>= 1;
        }
        return normalize(y, -precision);
    }
}

FLOAT_T SWFPOW2_wPrecision(FLOAT_T x, const int precision)
{
    const FLOAT_T coeff[5] = {{22713, -15}, {31487, -17}, {29100, -19}, {20171, -21}, {22370, -24}};

    if (x.exp >= 0)
    {
        return normalize(1, x.sig << fw_util_min(x.exp, 16));
    }
    else
    {
        int     i;
        FLOAT_T int_x   = normalize(x.sig >> fw_util_min(-x.exp, 16), 0);
        FLOAT_T frac_x  = SWFSUB(x, int_x);
        FLOAT_T frac_xn = frac_x;
        FLOAT_T sum     = {16384, -14};

        for (i = 0; i < precision; i++)
        {
            FLOAT_T tmp = SWFMUL(coeff[i], frac_xn);

            sum = SWFADD(sum, tmp);
            if (i < precision - 1)
            {
                frac_xn = SWFMUL(frac_xn, frac_x);
            }
        }
        return normalize(sum.sig, sum.exp + (int_x.sig >> -int_x.exp));
    }
}
