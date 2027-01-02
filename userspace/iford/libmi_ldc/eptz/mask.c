/* resize_bilinear() follows resize_bilinear_c1() of ncnn (src/mat_pixel_resize.cpp), its notice: */

// Tencent is pleased to support the open source community by making ncnn available.
//
// Copyright (C) 2018 THL A29 Limited, a Tencent company. All rights reserved.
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

#include <stdlib.h>
#include <string.h>
#include "mask.h"
#include "eptz.h"
#include "mi_eptz_linux.h"

static unsigned char gaussian_array_36[36] = {
    0, 1, 2, 4, 7, 10, 14, 19, 24, 30, 37, 44,
    52, 60, 69, 79, 89, 100, 112, 124, 137, 151, 164, 177,
    189, 200, 210, 219, 227, 234, 240, 245, 249, 252, 254, 255
};

static float _min_f(int a, int b)
{
    if (a < b)
    {
        return a;
    }
    return b;
}

static float _max_f(int a, int b)
{
    if (a < b)
    {
        return b;
    }
    return a;
}

static int SATURATE_CAST_SHORT(float f0)
{
    return (short)(int)_min_f(_max_f((f0 >= 0.0f ? 0.5f : -0.5f) + f0, -32768), 32767);
}

int resize_bilinear(const unsigned char *src, int srcstride, int srcw, int srch, unsigned char *dst, int stride, int w, int h)
{
    short int *ibetap;
    int prev_sy;
    short int *rows0;
    short int *rows1;
    short int *ialphap;
    short int *ialphap2;
    short int *rows0p;
    short int *rows1p;
    int coef_scale;
    int *buf;
    int *xofs;
    int *yofs;
    short int *ialpha;
    int sy;
    short int *rows0p2;
    short int *rows1p2;
    int sx;
    short int a0;
    short int a1;
    short int *rows0_old;
    short int *rows1p3;
    int sx2;
    short int a0_2;
    short int a1_2;
    short int b0;
    short int b1;
    int nn;
    short int val;
    float fb0;
    float fa0;
    int ret = MI_EPTZ_ERR_NONE;
    float i_sum;
    float j_sum;
    int srcw_diff;
    int srch_diff;
    int i;
    int j;
    unsigned char *dst_sum;
    int k;
    double srcw_ratio;
    double srch_ratio;
    int w2;
    const unsigned char *src_sum;
    const unsigned char *src_sum2;
    const unsigned char *src_sum_sum;
    const unsigned char *src_sum2_sum;
    const unsigned char *src_sum3;
    const unsigned char *src_sum3_sum;
    float j_sum_mul;
    float i_sum_mul;
    int coef_bits = 11;

    coef_scale = 1 << coef_bits;
    srcw_ratio = (double)srcw / (double)w;
    srch_ratio = (double)srch / (double)h;
    w2 = h * 2 + w * 2;
    buf = malloc(w2 * 4);
    if (!buf)
    {
        return MI_EPTZ_ERR_MEM_ALLOCATE_FAIL;
    }
    xofs = buf;
    yofs = buf + w;
    ialpha = (short *)(buf + (w + h));
    ibetap = (short *)(buf + (w * 2 + h));
    for (i = 0; i < w; i++)
    {
        i_sum = (i + 0.5) * srcw_ratio - 0.5;
        srcw_diff = i_sum < (float)(int)i_sum ? (int)i_sum - 1 : (int)i_sum;
        i_sum -= srcw_diff;
        if (srcw_diff < 0)
        {
            srcw_diff = 0;
            i_sum = 0.0f;
        }
        if (srcw_diff >= srcw - 1)
        {
            srcw_diff = srcw - 2;
            i_sum = 1.0f;
        }
        xofs[i] = srcw_diff;
        fa0 = (1.0f - i_sum) * coef_scale;
        i_sum_mul = i_sum * coef_scale;
        ialpha[i * 2] = SATURATE_CAST_SHORT(fa0);
        ialpha[i * 2 + 1] = SATURATE_CAST_SHORT(i_sum_mul);
    }
    for (j = 0; j < h; j++)
    {
        j_sum = (j + 0.5) * srch_ratio - 0.5;
        srch_diff = j_sum < (float)(int)j_sum ? (int)j_sum - 1 : (int)j_sum;
        j_sum -= srch_diff;
        if (srch_diff < 0)
        {
            srch_diff = 0;
            j_sum = 0.0f;
        }
        if (srch_diff >= srch - 1)
        {
            srch_diff = srch - 2;
            j_sum = 1.0f;
        }
        yofs[j] = srch_diff;
        fb0 = (1.0f - j_sum) * coef_scale;
        j_sum_mul = j_sum * coef_scale;
        ibetap[j * 2] = SATURATE_CAST_SHORT(fb0);
        ibetap[j * 2 + 1] = SATURATE_CAST_SHORT(j_sum_mul);
    }
    w2 = w;
    prev_sy = -2;
    rows0 = malloc(w2 * 2);
    rows1 = malloc(w2 * 2);
    memset(rows0, 0, w2 * 2);
    memset(rows1, 0, w2 * 2);
    if (!rows0 || !rows1)
    {
        ret = MI_EPTZ_ERR_MEM_ALLOCATE_FAIL;
    }
    else
    {
        for (j = 0; j < h; j++)
        {
            sy = yofs[j];
            if (sy != prev_sy)
            {
                if (sy == prev_sy + 1)
                {
                    rows0_old = rows0;
                    rows0 = rows1;
                    rows1 = rows0_old;
                    src_sum3 = src + (sy + 1) * srcstride;
                    ialphap = ialpha;
                    rows1p3 = rows1;
                    for (i = 0; i < w; i++)
                    {
                        sx2 = xofs[i];
                        a0_2 = *ialphap;
                        a1_2 = ialphap[1];
                        src_sum3_sum = src_sum3 + sx2;
                        rows1p3[i] = *src_sum3_sum * a0_2 + src_sum3_sum[1] * a1_2 >> 4;
                        ialphap += 2;
                    }
                }
                else
                {
                    src_sum = src + srcstride * sy;
                    src_sum2 = src + (sy + 1) * srcstride;
                    ialphap2 = ialpha;
                    rows0p2 = rows0;
                    rows1p2 = rows1;
                    for (i = 0; i < w; i++)
                    {
                        sx = xofs[i];
                        a0 = *ialphap2;
                        a1 = ialphap2[1];
                        src_sum_sum = src_sum + sx;
                        src_sum2_sum = src_sum2 + sx;
                        rows0p2[i] = *src_sum_sum * a0 + src_sum_sum[1] * a1 >> 4;
                        rows1p2[i] = *src_sum2_sum * a0 + src_sum2_sum[1] * a1 >> 4;
                        ialphap2 += 2;
                    }
                }
            }
            prev_sy = sy;
            b0 = *ibetap;
            b1 = ibetap[1];
            rows0p = rows0;
            rows1p = rows1;
            dst_sum = dst + stride * j;
            nn = 0;
            for (k = w - nn * 8; k; k--)
            {
                val = (short)(b0 * *rows0p++ >> 16) + (short)(b1 * *rows1p++ >> 16) + 2 >> 2;
                *dst_sum++ = val <= 255 ? val : 255;
            }
            ibetap += 2;
        }
    }
    free(rows0);
    rows0 = NULL;
    free(rows1);
    rows1 = NULL;
    free(buf);
    buf = NULL;
    return ret;
}

int mask_stitch_generate_mask(st_stitch_layout *aptlayout, int view_total, double ln_percentage)
{
    int level;
    unsigned char *dst;
    unsigned char *src;
    double min_percentage;
    int half_width;
    int ret = MI_EPTZ_ERR_NONE;
    int i;
    int m;
    int j;
    int n;
    int k;
    int view_total_diff;
    int stride;
    double k_mul;
    float i_;
    float m_;
    float m__ratio;
    int stride2;
    int last_level = 0;
    int level_num = 0;

    view_total_diff = (view_total - 1) / 2;
    min_percentage = 0.0675;
    dst = NULL;
    src = NULL;
    int level_en[11] = {0};
    level_en[0] = 1;
    level_en[4] = 1;
    ln_percentage = EPTZ_MAX(ln_percentage, min_percentage);
    if (level_en[0] != 1)
    {
        return MI_EPTZ_ERR_PARSE_BLENDING_INFORMATION;
    }
    for (i = 0; i <= 9; i++)
    {
        if (level_en[i] == 1)
        {
            last_level = i;
            level_num++;
        }
    }
    aptlayout->level_num = level_num;
    if (aptlayout->blend_mode == 513 && (aptlayout->level_num <= 1 || aptlayout->level_num > 2))
    {
        return MI_EPTZ_ERR_PARSE_BLENDING_INFORMATION;
    }
    for (j = 0; j < view_total_diff; j++)
    {
        level = 0;
        half_width = aptlayout->mask_view[j].width / 2.0 * ((100.0 - min_percentage) / 100.0);
        stride = aptlayout->mask_view[j].width * min_percentage;
        stride = stride >> 1;
        stride = stride * 2;
        stride = stride < aptlayout->mask_view[j].width ? stride : aptlayout->mask_view[j].width;
        if (aptlayout->blend_mode == 512)
        {
            aptlayout->mask_width[j] = stride;
        }
        else
        {
            aptlayout->mask_width[j] = aptlayout->mask_view[j].width;
        }
        src = malloc(aptlayout->mask_view[j].height * stride);
        if (!src)
        {
            ret = MI_EPTZ_ERR_MEM_ALLOCATE_FAIL;
            goto exit;
        }
        dst = malloc(aptlayout->mask_view[j].width);
        if (!dst)
        {
            ret = MI_EPTZ_ERR_MEM_ALLOCATE_FAIL;
            goto exit;
        }
        memset(src, 0, aptlayout->mask_view[j].height * stride);
        memset(dst, 0, stride);
        ret = resize_bilinear(gaussian_array_36, 36, 36, 1, dst, stride, stride, 1);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto exit;
        }
        for (i = 0; i < aptlayout->mask_view[j].height; i++)
        {
            memcpy(src + i * stride, dst, stride);
        }
        aptlayout->mask[j].level[0] = 0;
        ret = resize_bilinear(src, stride, stride, aptlayout->mask_view[j].height, aptlayout->mask[j].table[level], 32, 32, 42);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto exit;
        }
        if (aptlayout->blend_mode == 513)
        {
            for (k = 1; k <= 9; k++)
            {
                if (level_en[k] == 1)
                {
                    level++;
                    k_mul = k * ln_percentage / last_level;
                    memset(src, 0, aptlayout->mask_view[j].height * aptlayout->mask_view[j].width);
                    half_width = (int)(aptlayout->mask_view[j].width - k_mul) / 2;
                    for (i = 0; i < aptlayout->mask_view[j].height; i++)
                    {
                        for (m = 0; m < aptlayout->mask_view[j].width / 2; m++)
                        {
                            i_ = i;
                            m_ = m;
                            m__ratio = m_ / half_width * (m_ / half_width) + (i_ - aptlayout->mask_view[j].height / 2.0f) / (aptlayout->mask_view[j].height / 2.0f) * ((i_ - aptlayout->mask_view[j].height / 2.0f) / (aptlayout->mask_view[j].height / 2.0f));
                            if (m__ratio < 1.0f)
                            {
                                src[aptlayout->mask_view[j].width * i + m] = 0;
                            }
                            else
                            {
                                stride2 = aptlayout->mask_view[j].width - m * 2;
                                ret = resize_bilinear(gaussian_array_36, 36, 36, 1, dst, stride2, stride2, 1);
                                if (ret != MI_EPTZ_ERR_NONE)
                                {
                                    goto exit;
                                }
                                memcpy(src + (aptlayout->mask_view[j].width * i + m), dst, aptlayout->mask_view[j].width - m * 2);
                                for (n = aptlayout->mask_view[j].width - m; n < aptlayout->mask_view[j].width; n++)
                                {
                                    src[aptlayout->mask_view[j].width * i + n] = 255;
                                }
                                break;
                            }
                        }
                    }
                    aptlayout->mask[j].level[level] = k;
                    ret = resize_bilinear(src, aptlayout->mask_view[j].width, aptlayout->mask_view[j].width, aptlayout->mask_view[j].height, aptlayout->mask[j].table[level], 32, 32, 42);
                    if (ret != MI_EPTZ_ERR_NONE)
                    {
                        goto exit;
                    }
                }
            }
        }
        free(src);
        src = NULL;
        free(dst);
        dst = NULL;
    }
exit:
    free(src);
    src = NULL;
    free(dst);
    dst = NULL;
    return ret;
}
