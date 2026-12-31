/*
 * g711.c - u-law, A-law and linear PCM conversions.
 *
 * This source code is a product of Sun Microsystems, Inc. and is provided
 * for unrestricted use.  Users may copy or modify this source code without
 * charge.
 *
 * SUN SOURCE CODE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING
 * THE WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 *
 * Sun source code is provided with no support and without any obligation on
 * the part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 *
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS SOFTWARE
 * OR ANY PART THEREOF.
 *
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even if
 * Sun has been advised of the possibility of such damages.
 *
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#include "g711.h"

#define G711_ULAW_BIAS 0x84
#define G711_SEGMENTS  8
#define G711_ULAW_MAX  (0x7FFF - G711_ULAW_BIAS)

unsigned char _u2a[128] = {
    1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8,
    9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24,
    25, 27, 29, 31, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44,
    46, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62,
    64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
    81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96,
    97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112,
    113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128,
};

unsigned char _a2u[128] = {
    1, 3, 5, 7, 9, 11, 13, 15, 16, 17, 18, 19, 20, 21, 22, 23,
    24, 25, 26, 27, 28, 29, 30, 31, 32, 32, 33, 33, 34, 34, 35, 35,
    36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 48, 49, 49,
    50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 64,
    65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 79,
    80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95,
    96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
    112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
};

static const short seg_end[G711_SEGMENTS] = {0xFF, 0x1FF, 0x3FF, 0x7FF, 0xFFF, 0x1FFF, 0x3FFF, 0x7FFF};

static int search(short val, const short *table, int size)
{
    int i;

    for (i = 0; i < size; i++)
    {
        if (val <= table[i])
        {
            return i;
        }
    }

    return size;
}

static unsigned char _af_linear2alaw(short pcm)
{
    unsigned char mask = 0xD5;
    unsigned char aval;
    int seg;

    if (pcm < 0)
    {
        mask = 0x55;
        pcm = ~pcm;
    }

    seg = search(pcm, seg_end, G711_SEGMENTS);
    aval = seg << 4;
    aval |= (pcm >> (seg < 2 ? 4 : seg + 3)) & 0xF;

    return aval ^ mask;
}

static short _af_alaw2linear(unsigned char aval)
{
    int seg;
    int t;

    aval ^= 0x55;
    t = (aval & 0xF) << 4;
    seg = (aval & 0x70) >> 4;
#ifdef SIGMASTAR_BUGS
    t = (0 == seg) ? 0 : (t + 0x108) << (seg - 1);
#else
    t = (0 == seg) ? t + 8 : (t + 0x108) << (seg - 1);
#endif

    return (aval & 0x80) ? t : -t;
}

static unsigned char _af_linear2ulaw(short pcm)
{
    unsigned char mask = 0xFF;
    unsigned char uval;
    int val = pcm;
    int seg;

    if (val < 0)
    {
        mask = 0x7F;
        val = -val;
    }

#ifdef SIGMASTAR_BUGS
    val = (short)(val + G711_ULAW_BIAS);
#else
    if (val > G711_ULAW_MAX)
    {
        val = G711_ULAW_MAX;
    }
    val += G711_ULAW_BIAS;
#endif

    seg = search(val, seg_end, G711_SEGMENTS);
    uval = (seg << 4) | ((val >> (seg + 3)) & 0xF);

    return uval ^ mask;
}

static short _af_ulaw2linear(unsigned char uval)
{
    int t;

    uval = ~uval;
    t = ((uval & 0xF) << 3) + G711_ULAW_BIAS;
    t <<= (uval & 0x70) >> 4;

    return (uval & 0x80) ? G711_ULAW_BIAS - t : t - G711_ULAW_BIAS;
}

static unsigned char alaw2ulaw(unsigned char aval)
{
    if (aval & 0x80)
    {
        return 0xFF ^ _a2u[aval ^ 0xD5];
    }

    return 0x7F ^ _a2u[aval ^ 0x55];
}

static unsigned char ulaw2alaw(unsigned char uval)
{
    if (uval & 0x80)
    {
        return 0xD5 ^ (_u2a[0xFF ^ uval] - 1);
    }

    return 0x55 ^ (_u2a[0x7F ^ uval] - 1);
}

void G711Encoder(const short *pcm, unsigned char *code, int size, int law)
{
    int i;

    for (i = 0; i < size; i++)
    {
        code[i] = (G711_ALAW == law) ? _af_linear2alaw(pcm[i]) : _af_linear2ulaw(pcm[i]);
    }
}

void G711Decoder(short *pcm, const unsigned char *code, int size, int law)
{
    int i;

    for (i = 0; i < size; i++)
    {
        pcm[i] = (G711_ALAW == law) ? _af_alaw2linear(code[i]) : _af_ulaw2linear(code[i]);
    }
}

void G711Covert(unsigned char *dst, const unsigned char *src, int size, int law)
{
    int i;

    for (i = 0; i < size; i++)
    {
        dst[i] = (G711_ALAW == law) ? alaw2ulaw(src[i]) : ulaw2alaw(src[i]);
    }
}
