#include "../../../common/inc/mhve_def.h"
#include "../inc/jpe_rc_util.h"
#include "../../../../../drv/common/inc/drv_venc_sys.h"

void fw_util_queue_init(fw_util_queue_t *queue, int size);
static inline void fw_util_queue_inc(fw_util_queue_t *queue, unsigned int *ptr, int *msb);
void fw_util_queue_put(fw_util_queue_t *queue, int item);
int fw_util_queue_get(fw_util_queue_t *queue);
int fw_util_queue_read(fw_util_queue_t *queue, int idx);
int fw_util_queue_empty(fw_util_queue_t *queue);
int fw_util_queue_full(fw_util_queue_t *queue);
int fw_util_queue_valid(fw_util_queue_t *queue);
int32 fw_util_abs(int32 x);
int32 fw_util_min(int32 x, int32 y);
int32 fw_util_max(int32 x, int32 y);
int32 fw_util_min_max(int32 min, int32 max, int32 x);
int32 fw_util_round_divide(int32 dividend, int32 divisor);
uint32 fw_util_min_max_ui(uint32 min, uint32 max, uint32 x);
int32 fw_util_divide_ceil(int32 x, int32 divisor);
uint32 fw_util_sqrt(uint32 x);
int32 fw_util_msb(int32 max_bit, int32 input);
uint32 fw_util_ceil_log2(uint32 x);
inline int32 fw_util_align_floor(int32 x, int32 align);
int32 fw_util_align_ceil(int32 x, int32 align);
int32 fw_util_square(int32 x);
static inline int32 int32_min(int32 x, int32 y);
static inline int32 int32_min_max(int32 min, int32 max, int32 x);
static inline uint32 count_sign_bit(int32 x);
static FLOAT_T normalize(int32 sig, int32 exp);
FLOAT_T FINIT(int32 sig, int32 exp);
FLOAT_T FADD(FLOAT_T x, FLOAT_T y);
FLOAT_T FSUB(FLOAT_T x, FLOAT_T y);
FLOAT_T FMUL(FLOAT_T x, FLOAT_T y);
FLOAT_T FDIV(FLOAT_T x, FLOAT_T y);
FLOAT_T FLOG2(FLOAT_T x);
FLOAT_T FPOW2(FLOAT_T x);
int32 FINT(FLOAT_T x);
FLOAT_T FMIN(FLOAT_T x, FLOAT_T y);
FLOAT_T FMAX(FLOAT_T x, FLOAT_T y);
FLOAT_T FMINMAX(FLOAT_T min, FLOAT_T max, FLOAT_T x);
int FGE(FLOAT_T x, FLOAT_T y);
int FGT(FLOAT_T x, FLOAT_T y);
FLOAT_T FABS(FLOAT_T x);
FLOAT_T FSQRT(FLOAT_T x);

void fw_util_queue_init(fw_util_queue_t *queue, int size)
{
    queue->size = size;
    queue->wr_ptr = 0;
    queue->rd_ptr = 0;
    queue->msb_rd = 0;
    queue->msb_wr = 0;
}

static inline void fw_util_queue_inc(fw_util_queue_t *queue, unsigned int *ptr, int *msb)
{
    (*ptr)++;
    if (*ptr == queue->size)
    {
        *msb ^= 1;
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

int fw_util_queue_empty(fw_util_queue_t *queue)
{
    return (queue->wr_ptr == queue->rd_ptr) && (queue->msb_wr == queue->msb_rd);
}

int fw_util_queue_full(fw_util_queue_t *queue)
{
    return (queue->wr_ptr == queue->rd_ptr) && (queue->msb_wr != queue->msb_rd);
}

int fw_util_queue_valid(fw_util_queue_t *queue)
{
    return queue->wr_ptr > queue->rd_ptr;
}

int32 fw_util_abs(int32 x)
{
    if (x < 0)
        return -x;

    return x;
}

int32 fw_util_min(int32 x, int32 y)
{
    if (x < y)
        return x;

    return y;
}

int32 fw_util_max(int32 x, int32 y)
{
    if (x > y)
        return x;

    return y;
}

int32 fw_util_min_max(int32 min, int32 max, int32 x)
{
    return (x < min) ? min : ((x > max) ? max : x);
}

int32 fw_util_round_divide(int32 dividend, int32 divisor)
{
    return (dividend + (divisor >> 1)) / divisor;
}

uint32 fw_util_min_max_ui(uint32 min, uint32 max, uint32 x)
{
    return (x < min) ? min : ((x > max) ? max : x);
}

int32 fw_util_divide_ceil(int32 x, int32 divisor)
{
    return (x + divisor - 1) / divisor;
}

uint32 fw_util_sqrt(uint32 x)
{
    uint32 op = x;
    uint32 res = 0;
    uint32 one = 1uL << 30;

    while (one > op)
        one >>= 2;

    while (one != 0)
    {
        if (op >= res + one)
        {
            op = op - (res + one);
            res = res + 2 * one;
        }
        res >>= 1;
        one >>= 2;
    }

    return res;
}

int32 fw_util_msb(int32 max_bit, int32 input)
{
    int32 msb = 0;
    int32 val;
    int32 i;

    for (i = max_bit - 1; i >= 0; i--)
    {
        val = 1 << i;
        if (input & val)
        {
            msb = i;
            break;
        }
    }

    return msb;
}

uint32 fw_util_ceil_log2(uint32 x)
{
    uint32 bits;

    for (bits = 1, x = x - 1; (x >>= 1) != 0; bits++);

    return bits;
}

inline int32 fw_util_align_floor(int32 x, int32 align)
{
    x = x / align;
    return x * align;
}

int32 fw_util_align_ceil(int32 x, int32 align)
{
    int32 val = fw_util_align_floor(x + align - 1, align);

    return val;
}

int32 fw_util_square(int32 x)
{
    return x * x;
}

static inline int32 int32_min(int32 x, int32 y)
{
    if (x < y)
        return x;
    else
        return y;
}

static inline int32 int32_min_max(int32 min, int32 max, int32 x)
{
    return (x < min) ? min : int32_min(x, max);
}

static inline uint32 count_sign_bit(int32 x)
{
    uint32 n = 0;

    x = (x < 0) ? ~x : x;

    if (x == 0)
        return 32;

    if ((x >> 16) == 0) { x <<= 16; n += 16; }
    if ((x >> 24) == 0) { x <<= 8; n += 8; }
    if ((x >> 28) == 0) { x <<= 4; n += 4; }
    if ((x >> 30) == 0) { x <<= 2; n += 2; }
    if ((x >> 31) == 0) { n += 1; }

    return n;
}

static FLOAT_T normalize(int32 sig, int32 exp)
{
    FLOAT_T f;
    uint32 shift = count_sign_bit(sig) - 1;

    sig = sig << shift;
    exp = exp - shift;
    f.sig = sig >> 16;
    exp = exp + 16;
    f.exp = (f.sig == 0) ? -32768 : int32_min_max(-32768, 32767, exp);
    return f;
}

FLOAT_T FINIT(int32 sig, int32 exp)
{
    return normalize(sig, exp);
}

FLOAT_T FADD(FLOAT_T x, FLOAT_T y)
{
    int32 sig1 = x.sig << 15;
    int32 sig2 = y.sig << 15;
    int32 exp;
    int32 shift = x.exp - y.exp;

    if (shift >= 0)
    {
        exp = x.exp - 15;
        sig2 >>= int32_min(shift, 31);
    }
    else
    {
        exp = y.exp - 15;
        sig1 >>= int32_min(-shift, 31);
    }
    return normalize(sig1 + sig2, exp);
}

FLOAT_T FSUB(FLOAT_T x, FLOAT_T y)
{
    int32 sig1 = x.sig << 15;
    int32 sig2 = y.sig << 15;
    int32 exp;
    int32 shift = x.exp - y.exp;

    if (shift >= 0)
    {
        exp = x.exp - 15;
        sig2 >>= int32_min(shift, 31);
    }
    else
    {
        exp = y.exp - 15;
        sig1 >>= int32_min(-shift, 31);
    }
    return normalize(sig1 - sig2, exp);
}

FLOAT_T FMUL(FLOAT_T x, FLOAT_T y)
{
    int32 sig = x.sig * y.sig;
    int32 exp = x.exp + y.exp;

    return normalize(sig, exp);
}

FLOAT_T FDIV(FLOAT_T x, FLOAT_T y)
{
    int32 sig = x.sig;
    int32 exp;

    if (y.sig != 0)
    {
        sig = (sig << 16) / y.sig;
        exp = x.exp - 16 - y.exp;
    }
    else
        exp = 32767;
    return normalize(sig, exp);
}

FLOAT_T FLOG2(FLOAT_T x)
{
    const int precision = 24;

    if (x.sig <= 0)
        return FINIT(-1, 32767);
    if (x.exp < -142 || x.exp > 113)
        return FINIT(x.exp, 0);
    {
        int i;
        int32 y = (x.exp + 14) << precision;
        int32 b = 1 << (precision - 1);
        uint32 sig = x.sig << 1;
        for (i = 0; i < precision; i++)
        {
            sig = (sig * sig) >> 15;
            if (sig & 0x10000)
            {
                sig >>= 1;
                y += b;
            }
            b >>= 1;
        }
        return FINIT(y, -precision);
    }
}

FLOAT_T FPOW2(FLOAT_T x)
{
    const FLOAT_T coeff[5] = {{22713, -15}, {31487, -17}, {29100, -19}, {20171, -21}, {22370, -24}};

    if (x.exp >= 0)
        return FINIT(1, x.sig << int32_min(x.exp, 16));
    int i;
    FLOAT_T int_x;
    FLOAT_T frac_x;
    FLOAT_T frac_xn;
    FLOAT_T sum = FINIT(1, 0);
    int_x = FINIT(x.sig >> int32_min(-x.exp, 16), 0);
    frac_x = FSUB(x, int_x);
    frac_xn = frac_x;
    for (i = 0; i < 5; i++)
    {
        FLOAT_T tmp = FMUL(coeff[i], frac_xn);
        sum = FADD(sum, tmp);
        frac_xn = FMUL(frac_xn, frac_x);
    }
    return FINIT(sum.sig, sum.exp + (int_x.sig >> -int_x.exp));
}

int32 FINT(FLOAT_T x)
{
    int32 val;

    if (x.exp >= 0)
    {
        val = x.sig << int32_min(x.exp, 16);
    }
    else if (x.exp >= -31)
    {
        int32 shift = -x.exp;
        int32 round = 1 << (shift - 1);
        val = (x.sig + round) >> shift;
    }
    else
    {
        val = 0;
    }

    return val;
}

FLOAT_T FMIN(FLOAT_T x, FLOAT_T y)
{
    FLOAT_T tmp = FSUB(x, y);

    return (tmp.sig < 0) ? x : y;
}

FLOAT_T FMAX(FLOAT_T x, FLOAT_T y)
{
    FLOAT_T tmp = FSUB(x, y);

    return (tmp.sig > 0) ? x : y;
}

FLOAT_T FMINMAX(FLOAT_T min, FLOAT_T max, FLOAT_T x)
{
    return FMIN(max, FMAX(min, x));
}

int FGE(FLOAT_T x, FLOAT_T y)
{
    FLOAT_T tmp = FSUB(x, y);

    return tmp.sig >= 0;
}

int FGT(FLOAT_T x, FLOAT_T y)
{
    FLOAT_T tmp = FSUB(x, y);

    return tmp.sig > 0;
}

FLOAT_T FABS(FLOAT_T x)
{
    if (x.sig < 0)
        x.sig = -x.sig;

    return x;
}

FLOAT_T FSQRT(FLOAT_T x)
{
    int i, bits = 1;
    int16 sig[15] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384};
    uint32 val;
    int32 shift;
    FLOAT_T tmp = FINIT(0, 0);
    if (x.sig < 0)
        return tmp;
    for (i = 14; i >= 0; i--)
    {
        if (x.sig > sig[i])
        {
            bits = i + 1;
            break;
        }
    }
    shift = (31 - x.exp - bits) & ~1;
    tmp = FINIT(x.sig, x.exp + shift);
    val = FINT(tmp);
    val = fw_util_sqrt(val);
    return FINIT(val, -shift / 2);
}
