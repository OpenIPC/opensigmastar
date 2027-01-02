// Tencent is pleased to support the open source community by making ncnn available.
//
// Copyright (C) 2020 THL A29 Limited, a Tencent company. All rights reserved.
//
// Licensed under the BSD 3-Clause License (the "License"); you may not use this file except
// in compliance with the License. You may obtain a copy of the License at
//
// https://opensource.org/licenses/BSD-3-Clause
//
// Unless required by applicable law or agreed to in writing, software distributed
// under the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
// CONDITIONS OF ANY KIND, either express or implied. See the License for the
// specific language governing permissions and limitations under the License.
//
// The text of the BSD 3-Clause License:
//
// Redistribution and use in source and binary forms, with or without modification, are permitted
// provided that the following conditions are met:
//
// Redistributions of source code must retain the above copyright notice, this list of conditions
// and the following disclaimer.
//
// Redistributions in binary form must reproduce the above copyright notice, this list of
// conditions and the following disclaimer in the documentation and/or other materials provided
// with the distribution.
//
// Neither the name of [copyright holder] nor the names of its contributors may be used to endorse
// or promote products derived from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR
// IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND
// FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
// CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
// CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
// SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
// OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
// POSSIBILITY OF SUCH DAMAGE.

/* After src/mat_pixel_affine.cpp of ncnn: one function for all channel counts, black border */

#include "fr_internal.h"

#define FRACTION  10
#define ONE       (1 << FRACTION)

void fr_affine_get(const float *from, const float *to, int points, float *tm)
{
	float ma[4][4] = {{0.0f}};
	float mb[4] = {0.0f};
	float mm[4];
	float mai[4][4];
	float det;
	int i;

	for (i = 0; i < points; i++) {
		ma[0][0] += from[0] * from[0] + from[1] * from[1];
		ma[0][2] += from[0];
		ma[0][3] += from[1];

		mb[0] += from[0] * to[0] + from[1] * to[1];
		mb[1] += from[0] * to[1] - from[1] * to[0];
		mb[2] += to[0];
		mb[3] += to[1];

		from += 2;
		to += 2;
	}

	ma[1][1] = ma[0][0];
	ma[2][1] = ma[1][2] = -ma[0][3];
	ma[3][1] = ma[1][3] = ma[2][0] = ma[0][2];
	ma[2][2] = ma[3][3] = (float)points;
	ma[3][0] = ma[0][3];

	/* matrix 4x4 invert by https://github.com/willnode/N-Matrix-Programmer */
	{
		float A2323 = ma[2][2] * ma[3][3] - ma[2][3] * ma[3][2];
		float A1323 = ma[2][1] * ma[3][3] - ma[2][3] * ma[3][1];
		float A1223 = ma[2][1] * ma[3][2] - ma[2][2] * ma[3][1];
		float A0323 = ma[2][0] * ma[3][3] - ma[2][3] * ma[3][0];
		float A0223 = ma[2][0] * ma[3][2] - ma[2][2] * ma[3][0];
		float A0123 = ma[2][0] * ma[3][1] - ma[2][1] * ma[3][0];
		float A2313 = ma[1][2] * ma[3][3] - ma[1][3] * ma[3][2];
		float A1313 = ma[1][1] * ma[3][3] - ma[1][3] * ma[3][1];
		float A1213 = ma[1][1] * ma[3][2] - ma[1][2] * ma[3][1];
		float A2312 = ma[1][2] * ma[2][3] - ma[1][3] * ma[2][2];
		float A1312 = ma[1][1] * ma[2][3] - ma[1][3] * ma[2][1];
		float A1212 = ma[1][1] * ma[2][2] - ma[1][2] * ma[2][1];
		float A0313 = ma[1][0] * ma[3][3] - ma[1][3] * ma[3][0];
		float A0213 = ma[1][0] * ma[3][2] - ma[1][2] * ma[3][0];
		float A0312 = ma[1][0] * ma[2][3] - ma[1][3] * ma[2][0];
		float A0212 = ma[1][0] * ma[2][2] - ma[1][2] * ma[2][0];
		float A0113 = ma[1][0] * ma[3][1] - ma[1][1] * ma[3][0];
		float A0112 = ma[1][0] * ma[2][1] - ma[1][1] * ma[2][0];

		det = ma[0][0] * (ma[1][1] * A2323 - ma[1][2] * A1323 + ma[1][3] * A1223)
		    - ma[0][1] * (ma[1][0] * A2323 - ma[1][2] * A0323 + ma[1][3] * A0223)
		    + ma[0][2] * (ma[1][0] * A1323 - ma[1][1] * A0323 + ma[1][3] * A0123)
		    - ma[0][3] * (ma[1][0] * A1223 - ma[1][1] * A0223 + ma[1][2] * A0123);

		det = 1.0f / det;

		mai[0][0] =   (ma[1][1] * A2323 - ma[1][2] * A1323 + ma[1][3] * A1223);
		mai[0][1] = - (ma[0][1] * A2323 - ma[0][2] * A1323 + ma[0][3] * A1223);
		mai[0][2] =   (ma[0][1] * A2313 - ma[0][2] * A1313 + ma[0][3] * A1213);
		mai[0][3] = - (ma[0][1] * A2312 - ma[0][2] * A1312 + ma[0][3] * A1212);
		mai[1][0] = - (ma[1][0] * A2323 - ma[1][2] * A0323 + ma[1][3] * A0223);
		mai[1][1] =   (ma[0][0] * A2323 - ma[0][2] * A0323 + ma[0][3] * A0223);
		mai[1][2] = - (ma[0][0] * A2313 - ma[0][2] * A0313 + ma[0][3] * A0213);
		mai[1][3] =   (ma[0][0] * A2312 - ma[0][2] * A0312 + ma[0][3] * A0212);
		mai[2][0] =   (ma[1][0] * A1323 - ma[1][1] * A0323 + ma[1][3] * A0123);
		mai[2][1] = - (ma[0][0] * A1323 - ma[0][1] * A0323 + ma[0][3] * A0123);
		mai[2][2] =   (ma[0][0] * A1313 - ma[0][1] * A0313 + ma[0][3] * A0113);
		mai[2][3] = - (ma[0][0] * A1312 - ma[0][1] * A0312 + ma[0][3] * A0112);
		mai[3][0] = - (ma[1][0] * A1223 - ma[1][1] * A0223 + ma[1][2] * A0123);
		mai[3][1] =   (ma[0][0] * A1223 - ma[0][1] * A0223 + ma[0][2] * A0123);
		mai[3][2] = - (ma[0][0] * A1213 - ma[0][1] * A0213 + ma[0][2] * A0113);
		mai[3][3] =   (ma[0][0] * A1212 - ma[0][1] * A0212 + ma[0][2] * A0112);
	}

	for (i = 0; i < 4; i++)
		mm[i] = det * (mai[i][0] * mb[0] + mai[i][1] * mb[1] + mai[i][2] * mb[2] + mai[i][3] * mb[3]);

	tm[0] = tm[4] = mm[0];
	tm[1] = -mm[1];
	tm[3] = mm[1];
	tm[2] = mm[2];
	tm[5] = mm[3];
}

static inline int fixed(float v)
{
	return v + (v >= 0.0f ? 0.5f : -0.5f);
}

static inline int saturate_short(int v)
{
	return v < -32768 ? -32768 : v > 32767 ? 32767 : v;
}

static inline void warp(const MI_U8 *src, int src_width, int src_height, MI_U8 *dst, int width, int height,
			const int channels, const float *tm)
{
	static const MI_U8 black[4];
	const int stride = src_width * channels;
	int dx[width], dy[width];
	int x, y, c;

	for (x = 0; x < width; x++) {
		dx[x] = fixed(tm[0] * x * ONE);
		dy[x] = fixed(tm[3] * x * ONE);
	}
	for (y = 0; y < height; y++) {
		const int x0 = fixed((tm[1] * y + tm[2]) * ONE);
		const int y0 = fixed((tm[4] * y + tm[5]) * ONE);

		for (x = 0; x < width; x++, dst += channels) {
			const int px = x0 + dx[x];
			const int py = y0 + dy[x];
			const int sx = saturate_short(px >> FRACTION);
			const int sy = saturate_short(py >> FRACTION);
			const int fx = px & (ONE - 1);
			const int fy = py & (ONE - 1);
			const MI_U8 *a0, *a1, *b0, *b1;

			if (sx < -1 || sx >= src_width || sy < -1 || sy >= src_height) {
				for (c = 0; c < channels; c++)
					dst[c] = 0;
				continue;
			}
			a0 = src + stride * sy + sx * channels;
			a1 = a0 + channels;
			b0 = a0 + stride;
			b1 = b0 + channels;
			if (sx < 0 || sy < 0)
				a0 = black;
			if (sx + 1 >= src_width || sy < 0)
				a1 = black;
			if (sx < 0 || sy + 1 >= src_height)
				b0 = black;
			if (sx + 1 >= src_width || sy + 1 >= src_height)
				b1 = black;
			for (c = 0; c < channels; c++)
				dst[c] = (((a0[c] * (ONE - fx) + a1[c] * fx) >> 5) * (ONE - fy) +
					  ((b0[c] * (ONE - fx) + b1[c] * fx) >> 5) * fy) >> 15;
		}
	}
}

void fr_warp(const MI_U8 *src, int src_width, int src_height, MI_U8 *dst, int width, int height, int channels,
	     const float *tm)
{
	if (channels == 1)
		warp(src, src_width, src_height, dst, width, height, 1, tm);
	else if (channels == 2)
		warp(src, src_width, src_height, dst, width, height, 2, tm);
	else
		warp(src, src_width, src_height, dst, width, height, 4, tm);
}
