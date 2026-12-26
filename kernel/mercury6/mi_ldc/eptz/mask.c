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

#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mask.h"

#define MASK_LEVEL_NUM 10
#define MASK_GRADIENT_LEN 36

static unsigned char mask_gradient[MASK_GRADIENT_LEN] = {
    0x00, 0x01, 0x02, 0x04, 0x07, 0x0a, 0x0e, 0x13, 0x18, 0x1e, 0x25, 0x2c, 0x34, 0x3c, 0x45, 0x4f, 0x59, 0x64,
    0x70, 0x7c, 0x89, 0x97, 0xa4, 0xb1, 0xbd, 0xc8, 0xd2, 0xdb, 0xe3, 0xea, 0xf0, 0xf5, 0xf9, 0xfc, 0xfe, 0xff,
};

static inline int saturate_cast_short(float x)
{
    int v = (int)(x + (x >= 0.f ? 0.5f : -0.5f));

    if (v < SHRT_MIN)
        v = SHRT_MIN;
    if (v > SHRT_MAX)
        v = SHRT_MAX;

    return (short)v;
}

int resize_bilinear(const unsigned char *src, int srcstride, int srcw, int srch, unsigned char *dst, int stride, int w, int h)
{
    const int INTER_RESIZE_COEF_BITS = 11;
    const int INTER_RESIZE_COEF_SCALE = 1 << INTER_RESIZE_COEF_BITS;
    //     const int ONE=INTER_RESIZE_COEF_SCALE;

    double scale_x = (double)srcw / w;
    double scale_y = (double)srch / h;

    int *buf = CamOsMemAlloc((w + h + w + h) * sizeof(int));

    int *xofs;
    int *yofs;

    short *ialpha;
    short *ibeta;

    float fx;
    float fy;
    int sx;
    int sy;

    short *rows0;
    short *rows1;
    short *rowsbuf0;
    short *rowsbuf1;
    int prev_sy1;
    int next = srcw > 1;
    int dx, dy;

    if (buf == NULL)
        return MI_EPTZ_ERR_MEM_ALLOCATE_FAIL;

    xofs = buf;     //new int[w];
    yofs = buf + w; //new int[h];

    ialpha = (short *)(buf + w + h);    //new short[w * 2];
    ibeta = (short *)(buf + w + h + w); //new short[h * 2];

    for (dx = 0; dx < w; dx++)
    {
        fx = (float)((dx + 0.5) * scale_x - 0.5);
        sx = (int)fx;
        fx -= sx;

        if (sx < 0)
        {
            sx = 0;
            fx = 0.f;
        }
        if (sx >= srcw - 1)
        {
            sx = next ? srcw - 2 : 0;
            fx = 1.f;
        }

        xofs[dx] = sx;

        {
            float a0 = (1.f - fx) * INTER_RESIZE_COEF_SCALE;
            float a1 = fx * INTER_RESIZE_COEF_SCALE;

            ialpha[dx * 2] = saturate_cast_short(a0);
            ialpha[dx * 2 + 1] = saturate_cast_short(a1);
        }
    }

    for (dy = 0; dy < h; dy++)
    {
        fy = (float)((dy + 0.5) * scale_y - 0.5);
        sy = (int)fy;
        fy -= sy;

        if (sy < 0)
        {
            sy = 0;
            fy = 0.f;
        }
        if (sy >= srch - 1)
        {
            sy = srch - 2;
            fy = 1.f;
        }

        yofs[dy] = sy;

        {
            float b0 = (1.f - fy) * INTER_RESIZE_COEF_SCALE;
            float b1 = fy * INTER_RESIZE_COEF_SCALE;

            ibeta[dy * 2] = saturate_cast_short(b0);
            ibeta[dy * 2 + 1] = saturate_cast_short(b1);
        }
    }

    // loop body
    rowsbuf0 = CamOsMemAlloc(w * sizeof(short));
    rowsbuf1 = CamOsMemAlloc(w * sizeof(short));
    if (rowsbuf0 == NULL || rowsbuf1 == NULL)
    {
        CamOsMemRelease(rowsbuf0);
        CamOsMemRelease(rowsbuf1);
        CamOsMemRelease(buf);
        return MI_EPTZ_ERR_MEM_ALLOCATE_FAIL;
    }
    rows0 = rowsbuf0;
    rows1 = rowsbuf1;

    prev_sy1 = -2;

    for (dy = 0; dy < h; dy++)
    {
        sy = yofs[dy];

        if (sy == prev_sy1)
        {
            // reuse all rows
        }
        else if (sy == prev_sy1 + 1)
        {
            // hresize one row
            short *rows0_old = rows0;
            const unsigned char *S1 = src + srcstride * (sy + 1);
            const short *ialphap = ialpha;
            short *rows1p;

            rows0 = rows1;
            rows1 = rows0_old;
            rows1p = rows1;
            for (dx = 0; dx < w; dx++)
            {
                short a0, a1;
                const unsigned char *S1p;

                sx = xofs[dx];
                a0 = ialphap[0];
                a1 = ialphap[1];

                S1p = S1 + sx;
                rows1p[dx] = (S1p[0] * a0 + S1p[next] * a1) >> 4;

                ialphap += 2;
            }
        }
        else
        {
            // hresize two rows
            const unsigned char *S0 = src + srcstride * (sy);
            const unsigned char *S1 = src + srcstride * (sy + 1);

            const short *ialphap = ialpha;
            short *rows0p = rows0;
            short *rows1p = rows1;
            for (dx = 0; dx < w; dx++)
            {
                short a0, a1;
                const unsigned char *S0p;
                const unsigned char *S1p;

                sx = xofs[dx];
                a0 = ialphap[0];
                a1 = ialphap[1];

                S0p = S0 + sx;
                S1p = S1 + sx;
                rows0p[dx] = (S0p[0] * a0 + S0p[next] * a1) >> 4;
                rows1p[dx] = (S1p[0] * a0 + S1p[next] * a1) >> 4;

                ialphap += 2;
            }
        }

        prev_sy1 = sy;

        {
            // vresize
            short b0 = ibeta[0];
            short b1 = ibeta[1];

            short *rows0p = rows0;
            short *rows1p = rows1;
            unsigned char *Dp = dst + stride * (dy);

            int remain = w;

            for (; remain; --remain)
            {
                //             D[x] = (rows0[x]*b0 + rows1[x]*b1) >> INTER_RESIZE_COEF_BITS;
                int value = ((short)((b0 * (short)(*rows0p++)) >> 16) + (short)((b1 * (short)(*rows1p++)) >> 16) + 2) >> 2;

                if (value > 255)
                    value = 255;
                *Dp++ = (unsigned char)value;
            }
        }

        ibeta += 2;
    }

    CamOsMemRelease(rows0);
    CamOsMemRelease(rows1);
    CamOsMemRelease(buf);

    return MI_EPTZ_ERR_NONE;
}

static int mask_gradient_generate(unsigned char *dst, int stride, int width)
{
    return resize_bilinear(mask_gradient, MASK_GRADIENT_LEN, MASK_GRADIENT_LEN, 1, dst, stride, width, 1);
}

static int mask_table_resize(unsigned char *src, int srcstride, int width, int height, unsigned char *table)
{
    return resize_bilinear(src, srcstride, width, height, table, ST_STITCH_MASK_WIDTH, ST_STITCH_MASK_WIDTH, ST_STITCH_MASK_HEIGHT);
}

int mask_stitch_generate_mask(st_stitch_layout *aptlayout, int view_total, int ln_percentage)
{
    int mask_level[MASK_LEVEL_NUM] = {1, 0, 0, 0, 1, 0, 0, 0, 0, 0};
    unsigned char level_num = 0;
    unsigned int max_level = 0;
    int half = (view_total - 1) / 2;
    st_stitch_view_info *ptview;
    unsigned char *pmask;
    unsigned char *pgradient;
    unsigned int percentage;
    int gradient_len;
    int index;
    int err_state;
    int i, k, x, y;

    if (ln_percentage < 5)
        ln_percentage = 5;

    for (i = 0; i < MASK_LEVEL_NUM; i++)
    {
        if (mask_level[i] == 1)
        {
            level_num++;
            max_level = i;
        }
    }

    aptlayout->level_num = level_num;
    if (level_num != ST_STITCH_MASK_LEVEL && aptlayout->blend_mode == 1)
        return MI_EPTZ_ERR_PARSE_BLENDING_INFORMATION;

    for (k = 0; k < view_total - 1 - half; k++)
    {
        ptview = &aptlayout->view[half + 1 + k];
        gradient_len = ptview->width * 5 / 100;
        pmask = CamOsMemAlloc(ptview->height * ptview->width);
        pgradient = CamOsMemAlloc(ptview->width);
        if (pmask == NULL || pgradient == NULL)
        {
            err_state = MI_EPTZ_ERR_MEM_ALLOCATE_FAIL;
            goto err;
        }
        memset(pmask, 0, ptview->width * ptview->height);
        memset(pgradient, 0, gradient_len);

        err_state = mask_gradient_generate(pgradient, gradient_len, gradient_len);
        if (err_state != MI_EPTZ_ERR_NONE)
            goto err;

        for (y = 0; y < ptview->height; y++)
        {
            memcpy(pmask + ptview->width * y + ptview->width / 2 - ptview->width * 5 / 200, pgradient, gradient_len);
            for (x = ptview->width * 5 / 200 + ptview->width / 2; x < ptview->width; x++)
                pmask[ptview->width * y + x] = 0xff;
        }

        aptlayout->mask[k].level[0] = 0;
        err_state = mask_table_resize(pmask, ptview->width, ptview->width, ptview->height, aptlayout->mask[k].table[0]);
        if (err_state != MI_EPTZ_ERR_NONE)
            goto err;

        if (aptlayout->blend_mode == 1)
        {
            index = 0;
            percentage = ln_percentage;
            for (i = 1; i < MASK_LEVEL_NUM; i++, percentage += ln_percentage)
            {
                if (mask_level[i] != 1)
                    continue;

                index++;
                memset(pmask, 0, ptview->width * ptview->height);
                if (ptview->height > 0)
                {
                    float radius = (ptview->width * (int)(100 - percentage / max_level)) / 200;

                    for (y = 0; y < ptview->height; y++)
                    {
                        for (x = 0; x < ptview->width / 2; x++)
                        {
                            float dy = ((float)y - ptview->height * 0.5f) * 2 / ptview->height;
                            float dx = (float)x / radius;

                            if (dy * dy + dx * dx >= 1.0f)
                            {
                                mask_gradient_generate(pgradient, ptview->width - 2 * x, ptview->width - 2 * x);
                                memcpy(pmask + y * ptview->width + x, pgradient, ptview->width - 2 * x);
                                for (x = ptview->width - x; x < ptview->width; x++)
                                    pmask[ptview->width * y + x] = 0xff;
                                break;
                            }
                            pmask[y * ptview->width + x] = 0;
                        }
                    }
                }
                aptlayout->mask[k].level[index] = i;
                err_state = mask_table_resize(pmask, ptview->width, ptview->width, ptview->height, aptlayout->mask[k].table[index]);
                if (err_state != MI_EPTZ_ERR_NONE)
                    goto err;
            }
        }

        CamOsMemRelease(pmask);
        CamOsMemRelease(pgradient);
    }

    return MI_EPTZ_ERR_NONE;

err:
    CamOsMemRelease(pmask);
    CamOsMemRelease(pgradient);

    return err_state;
}
