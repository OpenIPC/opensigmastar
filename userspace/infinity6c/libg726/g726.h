/*
 * SpanDSP - a series of DSP components for telephony
 *
 * g726.h - The ITU G.726 codec.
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
 */

#ifndef _G726_H_
#define _G726_H_

struct g726_state;

typedef unsigned char (*g726_encoder_t)(struct g726_state *s, short amp);
typedef short (*g726_decoder_t)(struct g726_state *s, unsigned char code);

typedef struct bitstream_state
{
    unsigned int bitstream;
    int residue;
} bitstream_state_t;

typedef struct g726_state
{
    int rate;
    int bits_per_sample;
    int yl;
    short yu;
    short dms;
    short dml;
    short ap;
    short a[2];
    short b[6];
    short pk[2];
    short dq[6];
    short sr[2];
    int td;
    bitstream_state_t bs;
    g726_encoder_t enc_func;
    g726_decoder_t dec_func;
} g726_state_t;

g726_state_t *g726_init(g726_state_t *s, int bit_rate);
int g726_decode(g726_state_t *s, short *amp, const unsigned char *data, int bytes);
int g726_encode(g726_state_t *s, unsigned char *data, const short *amp, int len);

#endif
