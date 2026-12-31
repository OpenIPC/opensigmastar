#include "ldc_scale.h"

int CountTotalCycles(float scale, float *disp_mapx, float *disp_mapy, int twidth, ldc_split_tile *aptile)
{
    int ret = 0;
    float v64 = 1.3f;
    float v68 = 5.5f;
    int i_ = 1;
    int v12 = 0;
    int v16 = 0;
    int v20 = 0;
    int v24 = 999999;
    int v28 = 0;
    int v32 = 999999;
    float scale2 = 0.0f;
    int v40 = 0;
    int v72 = 999999;
    int v44 = 0;
    int v48 = 0;
    int v76 = aptile->tile.x0;
    int y0_2 = aptile->tile.y0;
    int v84 = aptile->tile.x1;
    int y1_2 = aptile->tile.y1;
    int j = 0;
    int i = 0;
    int v92 = 0;
    int v96 = 0;
    int v100 = 0;
    int v104 = 0;
    float *disp_mapx_sum;
    float *disp_mapy_sum;

    for (i = y0_2; i <= y1_2; i++)
    {
        disp_mapx_sum = disp_mapx + i * twidth;
        disp_mapy_sum = disp_mapy + i * twidth;
        for (j = v76; j <= v84; j++)
        {
            v92 = disp_mapx_sum[j];
            v96 = disp_mapy_sum[j];
            if ((!v20 && v24 == 999999) || i_ != i)
            {
                v40 = v92;
            }
            v72 = v92;
            if (v92 > v20)
            {
                v20 = v92;
            }
            if (v92 < v24)
            {
                v24 = v92;
            }
            if (v96 > v28)
            {
                v28 = v96;
            }
            if (v96 < v32)
            {
                v32 = v96;
            }
            scale2 += scale;
            if (scale2 >= 8.0f || i_ != i)
            {
                v100 = v20 - v24;
                v104 = v28 - v32;
                if (v100 > 11 || v104 > 2 || v40 > v72)
                {
                    v12 += 8;
                }
                else
                {
                    v16 += 8;
                }
                if (v40 > v72)
                {
                    v44 += 8;
                }
                else
                {
                    v48 += 8;
                }
                v20 = 0;
                v24 = 999999;
                v28 = 0;
                v32 = 999999;
                scale2 -= 8.0f;
            }
            i_ = i;
        }
    }
    if (scale2 > 0.0f)
    {
        v100 = v20 - v24;
        v104 = v28 - v32;
        if (v100 > 11 || v104 > 2)
        {
            v12 += 8;
        }
        else
        {
            v16 += 8;
        }
    }
    ret = v16 * v64 + v12 * v68;
    return ret;
}
