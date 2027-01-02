#ifndef __AUDIO_FIX_H__
#define __AUDIO_FIX_H__

#include <stdint.h>

/* 16.16 numbers */
static inline int fix_multiply(int a, int b)
{
    return (int64_t)a * b >> 16;
}

#pragma GCC visibility push(hidden)

void fix_init(void);
int  fix_inverse(int value);
int  fix_root(int value);
int  fix_log2(int value);
int  fix_divide(int a, int b);

#pragma GCC visibility pop

#endif
