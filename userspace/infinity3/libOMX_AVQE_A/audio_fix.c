/* 16.16 arithmetic of the wind noise filter and the gain control */
#include <math.h>

#include "audio_fix.h"

#define ROOT_FIRST    256
#define ROOT_LAST     1024
#define LOG_FIRST     512
#define LOG_LAST      1024
#define INVERSE_COUNT 512
#define DIVIDE_LIMIT  0x0fffffff
#define ONE_BY_LN2    0x17154

static int inverse_root[ROOT_LAST - ROOT_FIRST + 1];
static int log2_table[LOG_LAST - LOG_FIRST + 1];
static int inverse_table[INVERSE_COUNT];

void fix_init(void)
{
    int i;

    for (i = ROOT_FIRST; i <= ROOT_LAST; i++)
        inverse_root[i - ROOT_FIRST] = (1 << 21) / sqrt(i);
    for (i = LOG_FIRST; i <= LOG_LAST; i++)
        log2_table[i - LOG_FIRST] = 65536 * log2(i);
    for (i = 0; i < INVERSE_COUNT; i++)
        inverse_table[i] = rint((double)(1 << 25) / (INVERSE_COUNT + i));
}

/* 1 / value */
int fix_inverse(int value)
{
    unsigned int size    = value < 0 ? -(unsigned int)value : value;
    unsigned int inverse = 0xffffffff;
    int          i;

    if (size)
    {
        unsigned int rest = size;

        do
        {
            rest >>= 1;
            inverse >>= 1;
        } while (rest);
    }
    for (i = 0; i < 6; i++)
        inverse = fix_multiply(inverse, 0x20000 - fix_multiply(size, inverse));
    return value < 0 ? -inverse : inverse;
}

int fix_root(int value)
{
    unsigned int size;
    int          shift = 0;
    int          root;
    int          rest;

    if (value == 0)
        return 0;
    if (value == INT32_MIN)
        size = INT32_MAX;
    else
        size = value < 0 ? -value : value;
    for (; size < 1 << 24; size <<= 2)
        shift--;
    for (; size >= 1 << 26; size >>= 2)
        shift++;

    root = inverse_root[((size + 0x8000) >> 16) - ROOT_FIRST];
    if (size & 0xffff)
    {
        rest = 0x600000 - fix_multiply((fix_multiply(size, root) + 16) >> 5, root);
        if (rest < 0)
            rest = 0;
        root = (fix_multiply((rest + 16) >> 5, root) + 16) >> 6;
    }
    else
    {
        root = (root + 16) >> 5;
    }
    root = fix_multiply(size, root);
    return shift > 0 ? root << shift : root >> -shift;
}

int fix_log2(int value)
{
    unsigned int size;
    int          shift = 0;
    int          whole, rest;

    if (value == 0)
        return INT32_MIN;
    if (value == INT32_MIN)
        size = INT32_MAX;
    else
        size = value < 0 ? -value : value;
    for (; size < 1 << 25; size <<= 1)
        shift--;
    for (; size >= 1 << 26; size >>= 1)
        shift++;

    whole = size >> 16;
    rest  = size & 0xffff;
    if (rest)
        rest = fix_multiply(fix_multiply(rest, ONE_BY_LN2), fix_inverse(whole << 16));
    return log2_table[whole - LOG_FIRST] + rest + shift * 65536;
}

/* a / b, b > 0 */
int fix_divide(int a, int b)
{
    int zeros = b ? __builtin_clz(b) : 32;
    int inverse;

    if (zeros - (a ? __builtin_clz(a) : 32) > 12)
        return DIVIDE_LIMIT;
    if (b < 4)
    {
        inverse = INT32_MAX;
    }
    else
    {
        inverse = zeros < 22 ? b >> (22 - zeros) : b << (zeros - 22);
        inverse = inverse_table[inverse & (INVERSE_COUNT - 1)];
        inverse = zeros < 15 ? inverse >> (15 - zeros) : inverse << (zeros - 15);
    }
    return fix_multiply(a, inverse);
}
