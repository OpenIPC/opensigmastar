/*
 * SpanDSP - a series of DSP components for telephony
 *
 * g726.c - The ITU G.726 codec.
 *
 * Written by Steve Underwood <steveu@coppice.org>
 *
 * Copyright (C) 2006 Steve Underwood
 *
 * All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License version 2.1,
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this program; if not, write to the Free Software
 * Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 *
 * Based on G.721/G.723 code which is:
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

#include <stdlib.h>

#include "g726.h"

static const int s32G726_16_DqlnTable[4] = {
    116, 365, 365, 116,
};

static const int s32G726_16_WiTable[4] = {
    -704, 14048, 14048, -704,
};

static const int s32G726_16_FiTable[4] = {
    0, 3584, 3584, 0,
};

static const int s32G726_24_DqlnTable[8] = {
    -2048, 135, 273, 373, 373, 273, 135, -2048,
};

static const int s32G726_24_WiTable[8] = {
    -128, 960, 4384, 18624, 18624, 4384, 960, -128,
};

static const int s32G726_24_FiTable[8] = {
    0, 512, 1024, 3584, 3584, 1024, 512, 0,
};

static const int s32G726_32_DqlnTable[16] = {
    -2048, 4, 135, 213, 273, 323, 373, 425,
    425, 373, 323, 273, 213, 135, 4, -2048,
};

static const int s32G726_32_WiTable[16] = {
    -384, 576, 1312, 2048, 3584, 6336, 11360, 35904,
    35904, 11360, 6336, 3584, 2048, 1312, 576, -384,
};

static const int s32G726_32_FiTable[16] = {
    0, 0, 0, 512, 512, 512, 1536, 3584,
    3584, 1536, 512, 512, 512, 0, 0, 0,
};

static const int s32G726_40_DqlnTable[32] = {
    -2048, -66, 28, 104, 169, 224, 274, 318,
    358, 395, 429, 459, 488, 514, 539, 566,
    566, 539, 514, 488, 459, 429, 395, 358,
    318, 274, 224, 169, 104, 28, -66, -2048,
};

static const int s32G726_40_WiTable[32] = {
    448, 448, 768, 1248, 1280, 1312, 1856, 3200,
    4512, 5728, 7008, 8960, 11456, 14080, 16928, 22272,
    22272, 16928, 14080, 11456, 8960, 7008, 5728, 4512,
    3200, 1856, 1312, 1280, 1248, 768, 448, 448,
};

static const int s32G726_40_FiTable[32] = {
    0, 0, 0, 0, 0, 512, 512, 512,
    512, 512, 1024, 1536, 2048, 2560, 3072, 3072,
    3072, 3072, 2560, 2048, 1536, 1024, 512, 512,
    512, 512, 512, 0, 0, 0, 0, 0,
};

static const int qtab_726_16[1] = {
    261,
};

static const int qtab_726_24[3] = {
    8, 218, 331,
};

static const int qtab_726_32[7] = {
    -124, 80, 178, 246, 300, 349, 400,
};

static const int qtab_726_40[15] = {
    -122, -16, 68, 139, 198, 250, 298, 339,
    378, 413, 445, 475, 502, 528, 553,
};

static int top_bit(unsigned int bits)
{
    return bits ? 31 - __builtin_clz(bits) : -1;
}

static bitstream_state_t *bitstream_init(bitstream_state_t *s)
{
    if (NULL == s)
    {
        return NULL;
    }

    s->bitstream = 0;
    s->residue = 0;
    return s;
}

static short quantize(int d, int y, const int *table, int quantizer_states)
{
    short dqm = abs(d);
    short exp = top_bit(dqm >> 1) + 1;
    short mant = ((dqm << 7) >> exp) & 0x7F;
    short dln = (exp << 7) + mant - (y >> 2);
    int size = (quantizer_states - 1) >> 1;
    int i;

    for (i = 0; i < size; i++)
    {
        if (dln < table[i])
        {
            break;
        }
    }

    if (d < 0)
    {
        return (size << 1) + 1 - i;
    }

    if ((0 == i) && (quantizer_states & 1))
    {
        return quantizer_states;
    }

    return i;
}

static short fmult(short an, short srn)
{
    short anmag = (an > 0) ? an : ((-an) & 0x1FFF);
    short anexp = top_bit(anmag) - 5;
    short anmant;
    short wanexp;
    short wanmant;
    short retval;

    if (0 == anmag)
    {
        anmant = 32;
    }
    else
    {
        anmant = (anexp >= 0) ? (anmag >> anexp) : (anmag << -anexp);
    }

    wanexp = anexp + ((srn >> 6) & 0xF) - 13;
    wanmant = (anmant * (srn & 0x3F) + 0x30) >> 4;
    retval = (wanexp >= 0) ? ((wanmant << wanexp) & 0x7FFF) : (wanmant >> -wanexp);

    return ((an ^ srn) < 0) ? -retval : retval;
}

static short predictor_zero(g726_state_t *s)
{
    int sezi = fmult(s->b[0] >> 2, s->dq[0]);
    int i;

    for (i = 1; i < 6; i++)
    {
        sezi += fmult(s->b[i] >> 2, s->dq[i]);
    }

    return sezi;
}

static short predictor_pole(g726_state_t *s)
{
    return fmult(s->a[1] >> 2, s->sr[1]) + fmult(s->a[0] >> 2, s->sr[0]);
}

static int step_size(g726_state_t *s)
{
    int y;
    int dif;
    int al;

    if (s->ap >= 256)
    {
        return s->yu;
    }

    y = s->yl >> 6;
    dif = s->yu - y;
    al = s->ap >> 2;
    if (dif > 0)
    {
        y += (dif * al) >> 6;
    }
    else if (dif < 0)
    {
        y += (dif * al + 0x3F) >> 6;
    }

    return y;
}

static short reconstruct(int sign, int dqln, int y)
{
    short dql = dqln + (y >> 2);
    short dex;
    short dqt;
    short dq;

    if (dql < 0)
    {
        return sign ? -0x8000 : 0;
    }

    dex = (dql >> 7) & 15;
    dqt = 128 + (dql & 127);
    dq = (dqt << 7) >> (14 - dex);

    return sign ? (dq - 0x8000) : dq;
}

static short float_magnitude(int mag)
{
    short exp = top_bit(mag) + 1;

    return (exp << 6) + ((mag << 6) >> exp);
}

static void update(g726_state_t *s, int y, int wi, int fi, int dq, int sr, int dqsez)
{
    short a2p = 0;
    short pk0 = (dqsez < 0) ? 1 : 0;
    short mag = dq & 0x7FFF;
    short ylint = s->yl >> 15;
    short ylfrac = (s->yl >> 10) & 0x1F;
    short thr = (ylint > 9) ? (31 << 10) : ((32 + ylfrac) << ylint);
    short dqthr = (thr + (thr >> 1)) >> 1;
    short pks1;
    short fa1;
    short a1ul;
    int tr = (0 != s->td) && (mag > dqthr);
    int i;

    s->yu = y + ((wi - y) >> 5);
    if (s->yu < 544)
    {
        s->yu = 544;
    }
    else if (s->yu > 5120)
    {
        s->yu = 5120;
    }

    s->yl += s->yu + ((-s->yl) >> 6);

    if (tr)
    {
        s->a[0] = 0;
        s->a[1] = 0;
        for (i = 0; i < 6; i++)
        {
            s->b[i] = 0;
        }
    }
    else
    {
        pks1 = pk0 ^ s->pk[0];

        a2p = s->a[1] - (s->a[1] >> 7);
        if (0 != dqsez)
        {
            fa1 = pks1 ? s->a[0] : -s->a[0];
            if (fa1 < -8191)
            {
                a2p -= 0x100;
            }
            else if (fa1 > 8191)
            {
                a2p += 0xFF;
            }
            else
            {
                a2p += fa1 >> 5;
            }

            if (pk0 != s->pk[1])
            {
                if (a2p <= -12160)
                {
                    a2p = -12288;
                }
                else if (a2p >= 12416)
                {
                    a2p = 12288;
                }
                else
                {
                    a2p -= 0x80;
                }
            }
            else if (a2p <= -12416)
            {
                a2p = -12288;
            }
            else if (a2p >= 12160)
            {
                a2p = 12288;
            }
            else
            {
                a2p += 0x80;
            }
        }
        s->a[1] = a2p;

        s->a[0] -= s->a[0] >> 8;
        if (0 != dqsez)
        {
            s->a[0] += pks1 ? -192 : 192;
        }

        a1ul = 15360 - a2p;
        if (s->a[0] < -a1ul)
        {
            s->a[0] = -a1ul;
        }
        else if (s->a[0] > a1ul)
        {
            s->a[0] = a1ul;
        }

        for (i = 0; i < 6; i++)
        {
            s->b[i] -= s->b[i] >> ((5 == s->bits_per_sample) ? 9 : 8);
            if (0 != mag)
            {
                s->b[i] += ((dq ^ s->dq[i]) >= 0) ? 128 : -128;
            }
        }
    }

    for (i = 5; i > 0; i--)
    {
        s->dq[i] = s->dq[i - 1];
    }

    if (0 == mag)
    {
        s->dq[0] = (dq >= 0) ? 0x20 : (short)0xFC20;
    }
    else
    {
        s->dq[0] = float_magnitude(mag) - ((dq >= 0) ? 0 : 0x400);
    }

    s->sr[1] = s->sr[0];
    if (0 == sr)
    {
        s->sr[0] = 0x20;
    }
    else if (sr > 0)
    {
        s->sr[0] = float_magnitude(sr);
    }
    else if (sr > -32768)
    {
        s->sr[0] = float_magnitude(-sr) - 0x400;
    }
    else
    {
        s->sr[0] = (short)0xFC20;
    }

    s->pk[1] = s->pk[0];
    s->pk[0] = pk0;
    s->td = !tr && (a2p < -11776);

    s->dms += ((short)fi - s->dms) >> 5;
    s->dml += ((short)(fi << 2) - s->dml) >> 7;

    if (tr)
    {
        s->ap = 256;
    }
    else if ((y < 1536) || (0 != s->td) || (abs((s->dms << 2) - s->dml) >= (s->dml >> 3)))
    {
        s->ap += (0x200 - s->ap) >> 4;
    }
    else
    {
        s->ap += (-s->ap) >> 4;
    }
}

static short g726_16_decoder(g726_state_t *s, unsigned char code)
{
    short sezi;
    short sei;
    short se;
    short sr;
    short dq;
    short dqsez;
    int y;

    code &= 0x3;
    sezi = predictor_zero(s);
    sei = sezi + predictor_pole(s);
    y = step_size(s);
    dq = reconstruct(code & 0x2, s32G726_16_DqlnTable[code], y);

    se = sei >> 1;
    sr = (dq < 0) ? (se - (dq & 0x3FFF)) : (se + dq);
    dqsez = sr + (sezi >> 1) - se;
    update(s, y, s32G726_16_WiTable[code], s32G726_16_FiTable[code], dq, sr, dqsez);

    return sr << 2;
}

static unsigned char g726_16_encoder(g726_state_t *s, short amp)
{
    short sezi;
    short sei;
    short se;
    short d;
    short sr;
    short dq;
    short dqsez;
    short code;
    int y;

    sezi = predictor_zero(s);
    sei = sezi + predictor_pole(s);
    se = sei >> 1;
    d = amp - se;

    y = step_size(s);
    code = quantize(d, y, qtab_726_16, 4);
    dq = reconstruct(code & 0x2, s32G726_16_DqlnTable[code], y);

    sr = (dq < 0) ? (se - (dq & 0x3FFF)) : (se + dq);
    dqsez = sr + (sezi >> 1) - se;
    update(s, y, s32G726_16_WiTable[code], s32G726_16_FiTable[code], dq, sr, dqsez);

    return code;
}

static short g726_24_decoder(g726_state_t *s, unsigned char code)
{
    short sezi;
    short sei;
    short se;
    short sr;
    short dq;
    short dqsez;
    int y;

    code &= 0x7;
    sezi = predictor_zero(s);
    sei = sezi + predictor_pole(s);
    y = step_size(s);
    dq = reconstruct(code & 0x4, s32G726_24_DqlnTable[code], y);

    se = sei >> 1;
    sr = (dq < 0) ? (se - (dq & 0x3FFF)) : (se + dq);
    dqsez = sr + (sezi >> 1) - se;
    update(s, y, s32G726_24_WiTable[code], s32G726_24_FiTable[code], dq, sr, dqsez);

    return sr << 2;
}

static unsigned char g726_24_encoder(g726_state_t *s, short amp)
{
    short sezi;
    short sei;
    short se;
    short d;
    short sr;
    short dq;
    short dqsez;
    short code;
    int y;

    sezi = predictor_zero(s);
    sei = sezi + predictor_pole(s);
    se = sei >> 1;
    d = amp - se;

    y = step_size(s);
    code = quantize(d, y, qtab_726_24, 7);
    dq = reconstruct(code & 0x4, s32G726_24_DqlnTable[code], y);

    sr = (dq < 0) ? (se - (dq & 0x3FFF)) : (se + dq);
    dqsez = sr + (sezi >> 1) - se;
    update(s, y, s32G726_24_WiTable[code], s32G726_24_FiTable[code], dq, sr, dqsez);

    return code;
}

static short g726_32_decoder(g726_state_t *s, unsigned char code)
{
    short sezi;
    short sei;
    short se;
    short sr;
    short dq;
    short dqsez;
    int y;

    code &= 0xF;
    sezi = predictor_zero(s);
    sei = sezi + predictor_pole(s);
    y = step_size(s);
    dq = reconstruct(code & 0x8, s32G726_32_DqlnTable[code], y);

    se = sei >> 1;
    sr = (dq < 0) ? (se - (dq & 0x3FFF)) : (se + dq);
    dqsez = sr + (sezi >> 1) - se;
    update(s, y, s32G726_32_WiTable[code], s32G726_32_FiTable[code], dq, sr, dqsez);

    return sr << 2;
}

static unsigned char g726_32_encoder(g726_state_t *s, short amp)
{
    short sezi;
    short sei;
    short se;
    short d;
    short sr;
    short dq;
    short dqsez;
    short code;
    int y;

    sezi = predictor_zero(s);
    sei = sezi + predictor_pole(s);
    se = sei >> 1;
    d = amp - se;

    y = step_size(s);
    code = quantize(d, y, qtab_726_32, 15);
    dq = reconstruct(code & 0x8, s32G726_32_DqlnTable[code], y);

    sr = (dq < 0) ? (se - (dq & 0x3FFF)) : (se + dq);
    dqsez = sr + (sezi >> 1) - se;
    update(s, y, s32G726_32_WiTable[code], s32G726_32_FiTable[code], dq, sr, dqsez);

    return code;
}

static short g726_40_decoder(g726_state_t *s, unsigned char code)
{
    short sezi;
    short sei;
    short se;
    short sr;
    short dq;
    short dqsez;
    int y;

    code &= 0x1F;
    sezi = predictor_zero(s);
    sei = sezi + predictor_pole(s);
    y = step_size(s);
    dq = reconstruct(code & 0x10, s32G726_40_DqlnTable[code], y);

    se = sei >> 1;
    sr = (dq < 0) ? (se - (dq & 0x7FFF)) : (se + dq);
    dqsez = sr + (sezi >> 1) - se;
    update(s, y, s32G726_40_WiTable[code], s32G726_40_FiTable[code], dq, sr, dqsez);

    return sr << 2;
}

static unsigned char g726_40_encoder(g726_state_t *s, short amp)
{
    short sezi;
    short sei;
    short se;
    short d;
    short sr;
    short dq;
    short dqsez;
    short code;
    int y;

    sezi = predictor_zero(s);
    sei = sezi + predictor_pole(s);
    se = sei >> 1;
    d = amp - se;

    y = step_size(s);
    code = quantize(d, y, qtab_726_40, 31);
    dq = reconstruct(code & 0x10, s32G726_40_DqlnTable[code], y);

    sr = (dq < 0) ? (se - (dq & 0x7FFF)) : (se + dq);
    dqsez = sr + (sezi >> 1) - se;
    update(s, y, s32G726_40_WiTable[code], s32G726_40_FiTable[code], dq, sr, dqsez);

    return code;
}

g726_state_t *g726_init(g726_state_t *s, int bit_rate)
{
    int i;

    if (NULL == s)
    {
        return NULL;
    }

    if ((16000 != bit_rate) && (24000 != bit_rate) && (32000 != bit_rate) && (40000 != bit_rate))
    {
        return NULL;
    }

    s->yl = 34816;
    s->yu = 544;
    s->dms = 0;
    s->dml = 0;
    s->ap = 0;
    s->rate = bit_rate;
    for (i = 0; i < 2; i++)
    {
        s->a[i] = 0;
        s->pk[i] = 0;
        s->sr[i] = 32;
    }
    for (i = 0; i < 6; i++)
    {
        s->b[i] = 0;
        s->dq[i] = 32;
    }
    s->td = 0;

    switch (bit_rate)
    {
        case 16000:
            s->enc_func = g726_16_encoder;
            s->dec_func = g726_16_decoder;
            s->bits_per_sample = 2;
            break;
        case 24000:
            s->enc_func = g726_24_encoder;
            s->dec_func = g726_24_decoder;
            s->bits_per_sample = 3;
            break;
        case 32000:
        default:
            s->enc_func = g726_32_encoder;
            s->dec_func = g726_32_decoder;
            s->bits_per_sample = 4;
            break;
        case 40000:
            s->enc_func = g726_40_encoder;
            s->dec_func = g726_40_decoder;
            s->bits_per_sample = 5;
            break;
    }

    bitstream_init(&s->bs);
    return s;
}

int g726_decode(g726_state_t *s, short *amp, const unsigned char *data, int bytes)
{
    unsigned char code;
    int samples = 0;
    int i = 0;

    for (;;)
    {
        if (s->bs.residue < s->bits_per_sample)
        {
            if (i >= bytes)
            {
                break;
            }
            s->bs.bitstream = (s->bs.bitstream << 8) | data[i++];
            s->bs.residue += 8;
        }

        code = (s->bs.bitstream >> (s->bs.residue - s->bits_per_sample)) & ((1 << s->bits_per_sample) - 1);
        s->bs.residue -= s->bits_per_sample;
        amp[samples++] = s->dec_func(s, code);
    }

    return samples;
}

int g726_encode(g726_state_t *s, unsigned char *data, const short *amp, int len)
{
    unsigned char code;
    int bytes = 0;
    int i;

    for (i = 0; i < len; i++)
    {
        code = s->enc_func(s, amp[i] >> 2);
        s->bs.bitstream = (s->bs.bitstream << s->bits_per_sample) | code;
        s->bs.residue += s->bits_per_sample;
        if (s->bs.residue >= 8)
        {
            data[bytes++] = s->bs.bitstream >> (s->bs.residue - 8);
            s->bs.residue -= 8;
        }
    }

    return bytes;
}
