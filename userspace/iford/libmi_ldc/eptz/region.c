#include <stdlib.h>
#include <string.h>
#include "region.h"
#include "q15.h"
#include "mi_eptz_linux.h"

int find_horizontal_min_value_from_two_map(int *pmin, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int src_width, int src_height, int width)
{
    int ret = 0;
    int v12 = 0;
    int i;
    int x_diff;
    float v24;
    float v28;
    float v32;
    float v36;
    float v40;

    x_diff = x - num - 2;
    for (i = x - 2; i > x_diff; i--)
    {
        v24 = mapx_l[y * width + i];
        v28 = mapy_l[y * width + i];
        v32 = mapx_r[y * width + i];
        v36 = mapy_r[y * width + i];
        if (!(v24 >= 0.0f) || !(v24 < (float)src_width) || !(v28 >= 0.0f) || !(v28 < (float)src_height))
        {
            break;
        }
        if (v32 < 0.0f || v32 >= (float)src_width || v36 < 0.0f || v36 >= (float)src_height)
        {
            v12++;
        }
    }
    if (v12 == num)
    {
        v12 = 0;
        x_diff = x + num + 1;
        for (i = x + 1; i < x_diff; i++)
        {
            v24 = mapx_l[y * width + i];
            v28 = mapy_l[y * width + i];
            v32 = mapx_r[y * width + i];
            v36 = mapy_r[y * width + i];
            if (!(v24 >= 0.0f) || !(v24 < (float)src_width) || !(v32 >= 0.0f) || !(v32 < (float)src_height))
            {
                break;
            }
            if (v32 >= 0.0f && v32 < (float)src_width && v36 >= 0.0f && v36 < (float)src_height)
            {
                v12++;
            }
        }
        if (v12 == num)
        {
            v40 = x;
            if (v40 < (float)*pmin)
            {
                *pmin = v40 >= 0.0f ? v40 + 0.5 : v40 - 0.5;
                ret = 1;
            }
        }
    }
    return ret;
}

int find_horizontal_max_value_from_two_map(int *pmax, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int src_width, int src_height, int width)
{
    int ret = 0;
    int v12 = 0;
    int i;
    int num_sum;
    float v24;
    float v28;
    float v32;
    float v36;
    float v40;

    num_sum = num + x + 2;
    for (i = x + 2; i < num_sum; i++)
    {
        v24 = mapx_l[y * width + i];
        v28 = mapy_l[y * width + i];
        v32 = mapx_r[y * width + i];
        v36 = mapy_r[y * width + i];
        if (!(v24 < 0.0f) && !(v24 >= (float)src_width) && !(v28 < 0.0f) && !(v28 >= (float)src_height))
        {
            break;
        }
        if (v32 >= 0.0f && v32 < (float)src_width && v36 >= 0.0f && v36 < (float)src_height)
        {
            v12++;
        }
    }
    if (v12 == num)
    {
        v12 = 0;
        num_sum = x - num - 1;
        for (i = x - 1; i > num_sum; i--)
        {
            v24 = mapx_l[y * width + i];
            v28 = mapy_l[y * width + i];
            v32 = mapx_r[y * width + i];
            v36 = mapy_r[y * width + i];
            if (!(v24 >= 0.0f) || !(v24 < (float)src_width) || !(v28 >= 0.0f) || !(v28 < (float)src_height))
            {
                break;
            }
            if (v32 >= 0.0f && v32 < (float)src_width && v36 >= 0.0f && v36 < (float)src_height)
            {
                v12++;
            }
        }
        if (v12 == num)
        {
            v40 = x;
            if (v40 > (float)*pmax)
            {
                *pmax = v40 >= 0.0f ? v40 + 0.5 : v40 - 0.5;
                ret = 1;
            }
        }
    }
    return ret;
}

void region_overlap_horizontal_calculation(float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int *px_min, int *px_max, int src_width, int src_height, int width, int height)
{
    int i;
    int j;
    int num = 5;
    int v20 = 0;
    int pmin = 99999;
    int pmax = 0;
    float *mapx_l2 = mapx_l;
    float *mapy_l2 = mapy_l;
    float *mapx_r2 = mapx_r;
    float *mapy_r2 = mapy_r;
    int height_diff;
    int width_diff;
    int i_mul;
    float v52;
    float v56;
    float v60;
    float v64;
    float v68;
    float v72;
    float v76;
    float v80;

    height_diff = height - num;
    width_diff = width - num;
    for (i = num; i < height_diff; i++)
    {
        i_mul = i * width;
        for (j = num; j < width_diff; j++)
        {
            v52 = mapx_l2[i_mul + j];
            v56 = mapy_l2[i_mul + j];
            v60 = mapx_r2[i_mul + j];
            v64 = mapy_r2[i_mul + j];
            if (v52 >= 0.0f && v52 < (float)src_width && v56 >= 0.0f && v56 < (float)src_height && v60 >= 0.0f && v60 < (float)src_width && v64 >= 0.0f && v64 < (float)src_height)
            {
                v68 = mapx_l2[i_mul + j - 1];
                v72 = mapy_l2[i_mul + j - 1];
                v76 = mapx_r2[i_mul + j - 1];
                v80 = mapy_r2[i_mul + j - 1];
                if (v68 >= 0.0f && v68 < (float)src_width && v72 >= 0.0f && v72 < (float)src_height && (v76 < 0.0f || v76 >= (float)src_width || v80 < 0.0f || v80 >= (float)src_height))
                {
                    v20 = find_horizontal_min_value_from_two_map(&pmin, num, i, j, mapx_l2, mapy_l2, mapx_r2, mapy_r2, src_width, src_height, width);
                    if (v20 == 1)
                    {
                        goto L_bcc;
                    }
                }
            }
        }
L_bcc:;
    }
    height_diff = height - num;
    width_diff = width - num - 1;
    for (i = num; i < height_diff; i++)
    {
        i_mul = i * width;
        for (j = width_diff; j >= num; j--)
        {
            v52 = mapx_l2[i_mul + j];
            v56 = mapy_l2[i_mul + j];
            v60 = mapx_r2[i_mul + j];
            v64 = mapy_r2[i_mul + j];
            if (v52 >= 0.0f && v52 < (float)src_width && v56 >= 0.0f && v56 < (float)src_height && v60 >= 0.0f && v60 < (float)src_width && v64 >= 0.0f && v64 < (float)src_height)
            {
                v68 = mapx_l2[i_mul + j + 1];
                v72 = mapy_l2[i_mul + j + 1];
                v76 = mapx_r2[i_mul + j + 1];
                v80 = mapy_r2[i_mul + j + 1];
                if ((v68 < 0.0f || v68 >= (float)src_width || v72 < 0.0f || v72 >= (float)src_height) && v76 >= 0.0f && v76 < (float)src_width && v80 >= 0.0f && v80 < (float)src_height)
                {
                    v20 = find_horizontal_max_value_from_two_map(&pmax, num, i, j, mapx_l2, mapy_l2, mapx_r2, mapy_r2, src_width, src_height, width);
                    if (v20 == 1)
                    {
                        goto L_f24;
                    }
                }
            }
        }
L_f24:;
    }
    *px_min = pmin;
    *px_max = pmax;
}

int find_virtical_min_value_from_two_map_L(int *pmin, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int src_width, int src_height, int width)
{
    int ret = 0;
    int v12 = 0;
    int i;
    int y_diff;
    float v24;
    float v28;
    float v32;
    float v36;
    float y2;

    y_diff = y - num - 2;
    for (i = y - 2; i > y_diff; i--)
    {
        v24 = mapx_l[i * width + x];
        v28 = mapy_l[i * width + x];
        v32 = mapx_r[i * width + x];
        v36 = mapy_r[i * width + x];
        if (!(v24 >= 0.0f) || !(v24 < (float)src_width) || !(v28 >= 0.0f) || !(v28 < (float)src_height))
        {
            break;
        }
        if (v32 < 0.0f || v32 >= (float)src_width || v36 < 0.0f || v36 >= (float)src_height)
        {
            v12++;
        }
    }
    if (v12 == num)
    {
        v12 = 0;
        y_diff = num + y + 1;
        for (i = y + 1; i < y_diff; i++)
        {
            v24 = mapx_l[i * width + x];
            v28 = mapy_l[i * width + x];
            v32 = mapx_r[i * width + x];
            v36 = mapy_r[i * width + x];
            if (!(v24 >= 0.0f) || !(v24 < (float)src_width) || !(v28 >= 0.0f) || !(v28 < (float)src_height))
            {
                break;
            }
            if (v32 >= 0.0f && v32 < (float)src_width && v36 >= 0.0f && v36 < (float)src_height)
            {
                v12++;
            }
        }
        if (v12 == num)
        {
            y2 = y;
            if (y2 < (float)*pmin)
            {
                *pmin = y2 >= 0.0f ? y2 + 0.5 : y2 - 0.5;
                ret = 1;
            }
        }
    }
    return ret;
}

int find_virtical_min_value_from_two_map_R(int *pmin, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int src_width, int src_height, int width)
{
    int ret = 0;
    int v12 = 0;
    int i;
    int y_diff;
    float v24;
    float v28;
    float v32;
    float v36;
    float y2;

    y_diff = y - num - 2;
    for (i = y - 2; i > y_diff; i--)
    {
        v24 = mapx_l[i * width + x];
        v28 = mapy_l[i * width + x];
        v32 = mapx_r[i * width + x];
        v36 = mapy_r[i * width + x];
        if (!(v24 < 0.0f) && !(v24 >= (float)src_width) && !(v28 < 0.0f) && !(v28 >= (float)src_height))
        {
            break;
        }
        if (v32 >= 0.0f && v32 < (float)src_width && v36 >= 0.0f && v36 < (float)src_height)
        {
            v12++;
        }
    }
    if (v12 == num)
    {
        v12 = 0;
        y_diff = num + y + 1;
        for (i = y + 1; i < y_diff; i++)
        {
            v24 = mapx_l[i * width + x];
            v28 = mapy_l[i * width + x];
            v32 = mapx_r[i * width + x];
            v36 = mapy_r[i * width + x];
            if (!(v24 >= 0.0f) || !(v24 < (float)src_width) || !(v28 >= 0.0f) || !(v28 < (float)src_height))
            {
                break;
            }
            if (v32 >= 0.0f && v32 < (float)src_width && v36 >= 0.0f && v36 < (float)src_height)
            {
                v12++;
            }
        }
        if (v12 == num)
        {
            y2 = y;
            if (y2 < (float)*pmin)
            {
                *pmin = y2 >= 0.0f ? y2 + 0.5 : y2 - 0.5;
                ret = 1;
            }
        }
    }
    return ret;
}

int find_virtical_max_value_from_two_map_L(int *pmax, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int src_width, int src_height, int width)
{
    int ret = 0;
    int v12 = 0;
    int i;
    int num_sum;
    float v24;
    float v28;
    float v32;
    float v36;
    float y2;

    num_sum = num + y + 2;
    for (i = y + 2; i < num_sum; i++)
    {
        v24 = mapx_l[i * width + x];
        v28 = mapy_l[i * width + x];
        v32 = mapx_r[i * width + x];
        v36 = mapy_r[i * width + x];
        if (!(v24 < 0.0f) && !(v24 >= (float)src_width) && !(v28 < 0.0f) && !(v28 >= (float)src_height))
        {
            break;
        }
        if (v32 >= 0.0f && v32 < (float)src_width && v36 >= 0.0f && v36 < (float)src_height)
        {
            v12++;
        }
    }
    if (v12 == num)
    {
        v12 = 0;
        num_sum = y - num - 1;
        for (i = y - 1; i > num_sum; i--)
        {
            v24 = mapx_l[i * width + x];
            v28 = mapy_l[i * width + x];
            v32 = mapx_r[i * width + x];
            v36 = mapy_r[i * width + x];
            if (!(v24 >= 0.0f) || !(v24 < (float)src_width) || !(v28 >= 0.0f) || !(v28 < (float)src_height))
            {
                break;
            }
            if (v32 >= 0.0f && v32 < (float)src_width && v36 >= 0.0f && v36 < (float)src_height)
            {
                v12++;
            }
        }
        if (v12 == num)
        {
            y2 = y;
            if (y2 > (float)*pmax)
            {
                *pmax = y2 >= 0.0f ? y2 + 0.5 : y2 - 0.5;
                ret = 1;
            }
        }
    }
    return ret;
}

int find_virtical_max_value_from_two_map_R(int *pmax, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int src_width, int src_height, int width)
{
    int ret = 0;
    int v12 = 0;
    int i;
    int num_sum;
    float v24;
    float v28;
    float v32;
    float v36;
    float y2;

    num_sum = num + y + 2;
    for (i = y + 2; i < num_sum; i++)
    {
        v24 = mapx_l[i * width + x];
        v28 = mapy_l[i * width + x];
        v32 = mapx_r[i * width + x];
        v36 = mapy_r[i * width + x];
        if (!(v24 >= 0.0f) || !(v24 < (float)src_width) || !(v28 >= 0.0f) || !(v28 < (float)src_height))
        {
            break;
        }
        if (v32 < 0.0f || v32 >= (float)src_width || v36 < 0.0f || v36 >= (float)src_height)
        {
            v12++;
        }
    }
    if (v12 == num)
    {
        v12 = 0;
        num_sum = y - num - 1;
        for (i = y - 1; i > num_sum; i--)
        {
            v24 = mapx_l[i * width + x];
            v28 = mapy_l[i * width + x];
            v32 = mapx_r[i * width + x];
            v36 = mapy_r[i * width + x];
            if (!(v24 >= 0.0f) || !(v24 < (float)src_width) || !(v28 >= 0.0f) || !(v28 < (float)src_height))
            {
                break;
            }
            if (v32 >= 0.0f && v32 < (float)src_width && v36 >= 0.0f && v36 < (float)src_height)
            {
                v12++;
            }
        }
        if (v12 == num)
        {
            y2 = y;
            if (y2 > (float)*pmax)
            {
                *pmax = y2 >= 0.0f ? y2 + 0.5 : y2 - 0.5;
                ret = 1;
            }
        }
    }
    return ret;
}

void region_overlap_virtical_calculation(float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int *py_min, int *py_max, int src_width, int src_height, int width, int height)
{
    int j;
    int i;
    int num = 5;
    int v20 = 0;
    int pmin = 99999;
    int pmax = 0;
    int pmin2 = 99999;
    int pmax2 = 0;
    float *mapx_l2 = mapx_l;
    float *mapy_l2 = mapy_l;
    float *mapx_r2 = mapx_r;
    float *mapy_r2 = mapy_r;
    int width_diff;
    int height_diff;
    float v48;
    float v52;
    float v56;
    float v60;
    float v64;
    float v68;
    float v72;
    float v76;

    width_diff = width - num;
    height_diff = height - num;
    for (i = num; i < width_diff; i++)
    {
        for (j = num; j < height_diff; j++)
        {
            v48 = mapx_l2[j * width + i];
            v52 = mapy_l2[j * width + i];
            v56 = mapx_r2[j * width + i];
            v60 = mapy_r2[j * width + i];
            if (v48 >= 0.0f && v48 < (float)src_width && v52 >= 0.0f && v52 < (float)src_height && v56 >= 0.0f && v56 < (float)src_width && v60 >= 0.0f && v60 < (float)src_height)
            {
                v64 = mapx_l2[(j - 1) * width + i];
                v68 = mapy_l2[(j - 1) * width + i];
                v72 = mapx_r2[(j - 1) * width + i];
                v76 = mapy_r2[(j - 1) * width + i];
                if (v64 >= 0.0f && v64 < (float)src_width && v68 >= 0.0f && v68 < (float)src_height && (v72 < 0.0f || v72 >= (float)src_width || v76 < 0.0f || v76 >= (float)src_height))
                {
                    v20 = find_virtical_min_value_from_two_map_L(&pmin, num, j, i, mapx_l2, mapy_l2, mapx_r2, mapy_r2, src_width, src_height, width);
                    if (v20 == 1)
                    {
                        goto L_24bc;
                    }
                }
                if ((v64 < 0.0f || v64 >= (float)src_width || v68 < 0.0f || v68 >= (float)src_height) && v72 >= 0.0f && v72 < (float)src_width && v76 >= 0.0f && v76 < (float)src_height)
                {
                    v20 = find_virtical_min_value_from_two_map_R(&pmin2, num, j, i, mapx_l2, mapy_l2, mapx_r2, mapy_r2, src_width, src_height, width);
                    if (v20 == 1)
                    {
                        goto L_24c4;
                    }
                }
            }
        }
L_24bc:
L_24c4:;
    }
    width_diff = width - num;
    height_diff = height - num - 1;
    for (i = num; i < width_diff; i++)
    {
        for (j = height_diff; j >= num; j--)
        {
            v48 = mapx_l2[j * width + i];
            v52 = mapy_l2[j * width + i];
            v56 = mapx_r2[j * width + i];
            v60 = mapy_r2[j * width + i];
            if (v48 >= 0.0f && v48 < (float)src_width && v52 >= 0.0f && v52 < (float)src_height && v56 >= 0.0f && v56 < (float)src_width && v60 >= 0.0f && v60 < (float)src_height)
            {
                v64 = mapx_l2[(j + 1) * width + i];
                v68 = mapy_l2[(j + 1) * width + i];
                v72 = mapx_r2[(j + 1) * width + i];
                v76 = mapy_r2[(j + 1) * width + i];
                if ((v64 < 0.0f || v64 >= (float)src_width || v68 < 0.0f || v68 >= (float)src_height) && (v72 >= 0.0f || v72 < (float)src_width || v76 >= 0.0f || v76 < (float)src_height))
                {
                    v20 = find_virtical_max_value_from_two_map_L(&pmax, num, j, i, mapx_l2, mapy_l2, mapx_r2, mapy_r2, src_width, src_height, width);
                    if (v20 == 1)
                    {
                        goto L_2958;
                    }
                }
                if ((v64 >= 0.0f || v64 < (float)src_width || v68 >= 0.0f || v68 < (float)src_height) && (v72 < 0.0f || v72 >= (float)src_width || v76 < 0.0f || v76 >= (float)src_height))
                {
                    v20 = find_virtical_max_value_from_two_map_R(&pmax2, num, j, i, mapx_l2, mapy_l2, mapx_r2, mapy_r2, src_width, src_height, width);
                    if (v20 == 1)
                    {
                        goto L_2960;
                    }
                }
            }
        }
L_2958:
L_2960:;
    }
    if (pmin > pmin2)
    {
        *py_min = pmin2;
    }
    else
    {
        *py_min = pmin;
    }
    if (pmax < pmax2)
    {
        *py_max = pmax;
        return;
    }
    *py_max = pmax2;
}

int region_map_find_min_x(float *mapx, float *mapy, int width, int height, int src_width, int src_height)
{
    int j;
    int i;
    int k;
    int j_sum = 0;
    float v32 = 0.0f;
    float v36 = 0.0f;
    int width2 = 0;
    int height2 = 0;
    int width2_diff = 0;
    int v20 = 0;
    int ret = 0;

    width2 = width;
    height2 = height;
    width2_diff = width2 - 5;
    ret = 65536;
    for (i = 0; i < height2; i++)
    {
        for (j = width2_diff; j > 5; j--)
        {
            j_sum = j + i * width2;
            v32 = mapx[j_sum];
            v36 = mapy[j_sum];
            if (v32 >= (float)src_width || v32 < 0.0f || v36 >= (float)src_height || v36 < 0.0f)
            {
                v20 = 1;
                for (k = -4; k <= 0; k++)
                {
                    v32 = mapx[j_sum + k];
                    v36 = mapy[j_sum + k];
                    if (v32 < (float)src_width && v32 > 0.0f && v36 < (float)src_height && v36 > 0.0f)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    goto L_2cf4;
                }
                for (k = 1; k <= 4; k++)
                {
                    v32 = mapx[j_sum + k];
                    v36 = mapy[j_sum + k];
                    if (v32 >= (float)src_width || v32 < 0.0f || v36 >= (float)src_height || v36 < 0.0f)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    continue;
                }
            }
            if (v20 == 1 && j < ret)
            {
                ret = j;
L_2cf4:;
            }
        }
    }
    return ret;
}

int region_map_find_max_x(float *mapx, float *mapy, int width, int height, int src_width, int src_height)
{
    int j;
    int i;
    int k;
    int j_sum = 0;
    float v32 = 0.0f;
    float v36 = 0.0f;
    int width2 = 0;
    int height2 = 0;
    int v48 = 0;
    int v20 = 0;
    int ret = 0;

    width2 = width;
    height2 = height;
    v48 = 5;
    ret = 0;
    for (i = 0; i < height2; i++)
    {
        for (j = v48; j < width2 - 5; j++)
        {
            j_sum = j + i * width2;
            v32 = mapx[j_sum];
            v36 = mapy[j_sum];
            if (v32 >= (float)src_width || v32 < 0.0f || v36 >= (float)src_height || v36 < 0.0f)
            {
                v20 = 1;
                for (k = 0; k <= 4; k++)
                {
                    v32 = mapx[j_sum + k];
                    v36 = mapy[j_sum + k];
                    if (v32 < (float)src_width && v32 > 0.0f && v36 < (float)src_height && v36 > 0.0f)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    goto L_3054;
                }
                for (k = -1; k >= -3; k--)
                {
                    v32 = mapx[j_sum + k];
                    v36 = mapy[j_sum + k];
                    if (v32 >= (float)src_width || v32 < 0.0f || v36 >= (float)src_height || v36 < 0.0f)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    continue;
                }
            }
            if (v20 == 1 && j > ret)
            {
                ret = j;
L_3054:;
            }
        }
    }
    return ret;
}

int region_map_find_max_y(float *mapx, float *mapy, int width, int height, int src_width, int src_height)
{
    int i;
    int j;
    int k;
    int i_sum = 0;
    float v32 = 0.0f;
    float v36 = 0.0f;
    int width2 = 0;
    int height2 = 0;
    int v48 = 0;
    int v20 = 0;
    int ret = 0;

    width2 = width;
    height2 = height;
    v48 = 5;
    ret = 0;
    for (i = 0; i < width2; i++)
    {
        for (j = v48; j < height2 - 5; j++)
        {
            i_sum = i + j * width2;
            v32 = mapx[i_sum];
            v36 = mapy[i_sum];
            if (v32 >= (float)src_width || v32 < 0.0f || v36 >= (float)src_height || v36 < 0.0f)
            {
                v20 = 1;
                for (k = 0; k <= 4; k++)
                {
                    v32 = mapx[k * width2 + i_sum];
                    v36 = mapy[k * width2 + i_sum];
                    if (v32 < (float)src_width && v32 > 0.0f && v36 < (float)src_height && v36 > 0.0f)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    goto L_33dc;
                }
                for (k = -1; k >= -3; k--)
                {
                    v32 = mapx[k * width2 + i_sum];
                    v36 = mapy[k * width2 + i_sum];
                    if (v32 >= (float)src_width || v32 < 0.0f || v36 >= (float)src_height || v36 < 0.0f)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    continue;
                }
            }
            if (v20 == 1 && j > ret)
            {
                ret = j;
L_33dc:;
            }
        }
    }
    return ret;
}

int region_map_find_min_y(float *mapx, float *mapy, int width, int height, int src_width, int src_height)
{
    int i;
    int j;
    int k;
    int i_sum = 0;
    float v32 = 0.0f;
    float v36 = 0.0f;
    int width2 = 0;
    int height2 = 0;
    int height2_diff = 0;
    int v20 = 0;
    int ret = 0;

    width2 = width;
    height2 = height;
    height2_diff = height2 - 5;
    ret = 65536;
    for (i = 0; i < width2; i++)
    {
        for (j = height2_diff; j > 5; j--)
        {
            i_sum = i + j * width2;
            v32 = mapx[i_sum];
            v36 = mapy[i_sum];
            if (v32 >= (float)src_width || v32 < 0.0f || v36 >= (float)src_height || v36 < 0.0f)
            {
                v20 = 1;
                for (k = -4; k <= 0; k++)
                {
                    v32 = mapx[k * width2 + i_sum];
                    v36 = mapy[k * width2 + i_sum];
                    if (v32 < (float)src_width && v32 > 0.0f && v36 < (float)src_height && v36 > 0.0f)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    goto L_3768;
                }
                for (k = 1; k <= 4; k++)
                {
                    v32 = mapx[k * width2 + i_sum];
                    v36 = mapy[k * width2 + i_sum];
                    if (v32 >= (float)src_width || v32 < 0.0f || v36 >= (float)src_height || v36 < 0.0f)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    continue;
                }
            }
            if (v20 == 1 && j < ret)
            {
                ret = j;
L_3768:;
            }
        }
    }
    return ret;
}

int region_map_find_max_x_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange)
{
    int j;
    int i;
    int k;
    int j_sum2 = 0;
    int width2 = 0;
    int height2 = 0;
    int v20 = 0;
    int ret = 0;
    int min_x = 0;
    int max_x = 0;
    int min_y = 0;
    int max_y = 0;
    int j_sum = 0;
    int i_sum = 0;
    int min_y_sum = 0;
    Q15 src_width_Q15;
    Q15 src_height_Q15;
    Q15 v76;
    Q15 v80;
    int j_sum3;

    width2 = width;
    height2 = height;
    ret = 65536;
    min_y = aptrange->min_y;
    max_y = aptrange->max_y;
    min_x = aptrange->min_x;
    max_x = aptrange->max_x;
    min_y_sum = min_y + max_y >> 1;
    src_width_Q15 = IntoQ15(src_width - 1);
    src_height_Q15 = IntoQ15(src_height - 1);
    for (i = min_y; i < max_y; i++)
    {
        for (j = max_x - 1; j > min_x; j--)
        {
            j_sum2 = j + i * width2;
            v76 = mapx_Q15[j_sum2];
            v80 = mapy_Q15[j_sum2];
            if (v76 <= src_width_Q15 && v76 >= 0 && v80 <= src_height_Q15 && v80 >= 0)
            {
                v20 = 1;
                for (k = 1; k <= 3; k++)
                {
                    j_sum3 = j + k;
                    j_sum3 = j_sum3 > 0 ? j_sum3 : 0;
                    j_sum3 = width2 <= j_sum3 ? width2 - 1 : j_sum3;
                    v76 = mapx_Q15[i * width2 + j_sum3];
                    v80 = mapy_Q15[i * width2 + j_sum3];
                    if (v76 <= src_width_Q15 && v76 >= 0 && v80 <= src_height_Q15 && v80 >= 0)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    goto L_3cf8;
                }
                for (k = -3; k < 0; k++)
                {
                    j_sum3 = j + k;
                    j_sum3 = j_sum3 > 0 ? j_sum3 : 0;
                    j_sum3 = width2 <= j_sum3 ? width2 - 1 : j_sum3;
                    v76 = mapx_Q15[i * width2 + j_sum3];
                    v80 = mapy_Q15[i * width2 + j_sum3];
                    if (v76 > src_width_Q15 || v76 < 0 || v80 > src_height_Q15 || v80 < 0)
                    {
                        v20 = 0;
                        break;
                    }
                }
                k = j + 1;
                j_sum = j + 1;
                i_sum = i + 1;
                while (k < width2)
                {
                    if (i > min_y_sum)
                    {
                        i_sum -= 4;
                    }
                    else
                    {
                        i_sum += 4;
                    }
                    j_sum = j_sum > 0 ? j_sum : 0;
                    j_sum = width2 <= j_sum ? width2 - 1 : j_sum;
                    i_sum = i_sum > 0 ? i_sum : 0;
                    i_sum = height2 <= i_sum ? height2 - 1 : i_sum;
                    j_sum2 = j_sum + i_sum * width2;
                    v76 = mapx_Q15[j_sum2];
                    v80 = mapy_Q15[j_sum2];
                    if (v76 <= src_width_Q15 && v76 >= 0 && v80 <= src_height_Q15 && v80 >= 0)
                    {
                        v20 = 0;
                        break;
                    }
                    k += 4;
                    j_sum += 4;
                }
                if (!v20)
                {
                    continue;
                }
            }
            if (v20 == 1 && j < ret)
            {
                ret = j;
                break;
L_3cf8:;
            }
        }
    }
    ret = ret > 0 ? ret : 0;
    ret = width2 <= ret ? width2 - 1 : ret;
    return ret;
}

int region_map_find_min_x_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange)
{
    int j;
    int i;
    int k;
    int j_sum = 0;
    int j_sum2 = 0;
    int width2 = 0;
    int height2 = 0;
    int v20 = 0;
    int ret = 0;
    int min_x = 0;
    int max_x = 0;
    int min_y = 0;
    int max_y = 0;
    int j_diff = 0;
    int i_sum = 0;
    int min_y_sum = 0;
    Q15 src_width_Q15;
    Q15 src_height_Q15;
    Q15 v80;
    Q15 v84;

    width2 = width;
    height2 = height;
    ret = 0;
    min_y = aptrange->min_y;
    max_y = aptrange->max_y;
    min_x = aptrange->min_x;
    max_x = aptrange->max_x;
    min_y_sum = min_y + max_y >> 1;
    src_width_Q15 = IntoQ15(src_width - 1);
    src_height_Q15 = IntoQ15(src_height - 1);
    for (i = min_y; i < max_y; i++)
    {
        for (j = min_x; j < max_x; j++)
        {
            j_sum2 = j + i * width2;
            v80 = mapx_Q15[j_sum2];
            v84 = mapy_Q15[j_sum2];
            if (v80 <= src_width_Q15 && v80 >= 0 && v84 <= src_height_Q15 && v84 >= 0)
            {
                v20 = 1;
                for (k = -3; k < 0; k++)
                {
                    j_sum = j + k;
                    j_sum = j_sum > 0 ? j_sum : 0;
                    j_sum = width2 <= j_sum ? width2 - 1 : j_sum;
                    v80 = mapx_Q15[i * width2 + j_sum];
                    v84 = mapy_Q15[i * width2 + j_sum];
                    if (v80 <= src_width_Q15 && v80 >= 0 && v84 <= src_height_Q15 && v84 >= 0)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    goto L_42b8;
                }
                for (k = 1; k <= 3; k++)
                {
                    j_sum = j + k;
                    j_sum = j_sum > 0 ? j_sum : 0;
                    j_sum = width2 <= j_sum ? width2 - 1 : j_sum;
                    v80 = mapx_Q15[i * width2 + j_sum];
                    v84 = mapy_Q15[i * width2 + j_sum];
                    if (v80 > src_width_Q15 || v80 < 0 || v84 > src_height_Q15 || v84 < 0)
                    {
                        v20 = 0;
                        break;
                    }
                }
                k = j - 1;
                j_diff = j - 1;
                i_sum = i + 1;
                while (k > 0)
                {
                    if (i > min_y_sum)
                    {
                        i_sum -= 4;
                    }
                    else
                    {
                        i_sum += 4;
                    }
                    j_diff = j_diff > 0 ? j_diff : 0;
                    j_diff = width2 <= j_diff ? width2 - 1 : j_diff;
                    i_sum = i_sum > 0 ? i_sum : 0;
                    i_sum = height2 <= i_sum ? height2 - 1 : i_sum;
                    j_sum2 = j_diff + i_sum * width2;
                    v80 = mapx_Q15[j_sum2];
                    v84 = mapy_Q15[j_sum2];
                    if (v80 <= src_width_Q15 && v80 >= 0 && v84 <= src_height_Q15 && v84 >= 0)
                    {
                        v20 = 0;
                        break;
                    }
                    k -= 4;
                    j_diff -= 4;
                }
                if (!v20)
                {
                    continue;
                }
            }
            if (v20 == 1 && j > ret)
            {
                ret = j;
                break;
L_42b8:;
            }
        }
    }
    ret = ret > 0 ? ret : 0;
    ret = width2 <= ret ? width2 - 1 : ret;
    return ret;
}

int region_map_find_max_y_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange)
{
    int i;
    int j;
    int k;
    int j_sum2 = 0;
    int i_sum2 = 0;
    int width2 = 0;
    int height2 = 0;
    int v20 = 0;
    int ret = 0;
    int min_x = 0;
    int max_x = 0;
    int min_y = 0;
    int max_y = 0;
    int i_sum = 0;
    int j_sum = 0;
    int min_x_sum = 0;
    Q15 src_width_Q15;
    Q15 src_height_Q15;
    Q15 v80;
    Q15 v84;

    width2 = width;
    height2 = height;
    ret = 65536;
    min_x = aptrange->min_x;
    max_x = aptrange->max_x;
    min_y = aptrange->min_y;
    max_y = aptrange->max_y;
    min_x_sum = min_x + max_x >> 1;
    src_width_Q15 = IntoQ15(src_width - 1);
    src_height_Q15 = IntoQ15(src_height - 1);
    for (i = min_x; i < max_x; i++)
    {
        for (j = max_y - 1; j > min_y; j--)
        {
            i_sum2 = i + j * width2;
            v80 = mapx_Q15[i_sum2];
            v84 = mapy_Q15[i_sum2];
            if (v80 <= src_width_Q15 && v80 >= 0 && v84 <= src_height_Q15 && v84 >= 0)
            {
                v20 = 1;
                for (k = 1; k <= 3; k++)
                {
                    j_sum2 = j + k;
                    j_sum2 = j_sum2 > 0 ? j_sum2 : 0;
                    j_sum2 = height2 <= j_sum2 ? height2 - 1 : j_sum2;
                    v80 = mapx_Q15[j_sum2 * width2 + i];
                    v84 = mapy_Q15[j_sum2 * width2 + i];
                    if (v80 <= src_width_Q15 && v80 >= 0 && v84 <= src_height_Q15 && v84 >= 0)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    goto L_4880;
                }
                for (k = -3; k < 0; k++)
                {
                    j_sum2 = j + k;
                    j_sum2 = j_sum2 > 0 ? j_sum2 : 0;
                    j_sum2 = height2 <= j_sum2 ? height2 - 1 : j_sum2;
                    v80 = mapx_Q15[j_sum2 * width2 + i];
                    v84 = mapy_Q15[j_sum2 * width2 + i];
                    if (v80 > src_width_Q15 || v80 < 0 || v84 > src_height_Q15 || v84 < 0)
                    {
                        v20 = 0;
                        break;
                    }
                }
                k = j + 1;
                i_sum = i + 1;
                j_sum = j + 1;
                while (k < height2)
                {
                    if (i > min_x_sum)
                    {
                        i_sum -= 4;
                    }
                    else
                    {
                        i_sum += 4;
                    }
                    i_sum = i_sum > 0 ? i_sum : 0;
                    i_sum = width2 <= i_sum ? width2 - 1 : i_sum;
                    j_sum = j_sum > 0 ? j_sum : 0;
                    j_sum = height2 <= j_sum ? height2 - 1 : j_sum;
                    i_sum2 = i_sum + j_sum * width2;
                    v80 = mapx_Q15[i_sum2];
                    v84 = mapy_Q15[i_sum2];
                    if (v80 <= src_width_Q15 && v80 >= 0 && v84 <= src_height_Q15 && v84 >= 0)
                    {
                        v20 = 0;
                        break;
                    }
                    k += 4;
                    j_sum += 4;
                }
                if (!v20)
                {
                    continue;
                }
            }
            if (v20 == 1 && j < ret)
            {
                ret = j;
                break;
L_4880:;
            }
        }
    }
    ret = ret > 0 ? ret : 0;
    ret = height2 <= ret ? height2 - 1 : ret;
    return ret;
}

int region_map_find_min_y_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange)
{
    int i;
    int j;
    int k;
    int i_sum2 = 0;
    int width2 = 0;
    int height2 = 0;
    int v20 = 0;
    int ret = 0;
    int min_x = 0;
    int max_x = 0;
    int min_y = 0;
    int max_y = 0;
    int i_sum = 0;
    int j_diff = 0;
    int min_x_sum = 0;
    Q15 src_width_Q15;
    Q15 src_height_Q15;
    Q15 v76;
    Q15 v80;
    int j_sum;

    width2 = width;
    height2 = height;
    ret = 0;
    min_x = aptrange->min_x;
    max_x = aptrange->max_x;
    min_y = aptrange->min_y;
    max_y = aptrange->max_y;
    min_x_sum = min_x + max_x >> 1;
    src_width_Q15 = IntoQ15(src_width - 1);
    src_height_Q15 = IntoQ15(src_height - 1);
    for (i = min_x; i < max_x; i++)
    {
        for (j = min_y; j < max_y; j++)
        {
            i_sum2 = i + j * width2;
            v76 = mapx_Q15[i_sum2];
            v80 = mapy_Q15[i_sum2];
            if (v76 <= src_width_Q15 && v76 >= 0 && v80 <= src_height_Q15 && v80 >= 0)
            {
                v20 = 1;
                for (k = -3; k < 0; k++)
                {
                    j_sum = j + k;
                    j_sum = j_sum > 0 ? j_sum : 0;
                    j_sum = height2 <= j_sum ? height2 - 1 : j_sum;
                    v76 = mapx_Q15[j_sum * width2 + i];
                    v80 = mapy_Q15[j_sum * width2 + i];
                    if (v76 <= src_width_Q15 && v76 >= 0 && v80 <= src_height_Q15 && v80 >= 0)
                    {
                        v20 = 0;
                        break;
                    }
                }
                if (!v20)
                {
                    goto L_4e38;
                }
                for (k = 1; k <= 3; k++)
                {
                    j_sum = j + k;
                    j_sum = j_sum > 0 ? j_sum : 0;
                    j_sum = height2 <= j_sum ? height2 - 1 : j_sum;
                    v76 = mapx_Q15[j_sum * width2 + i];
                    v80 = mapy_Q15[j_sum * width2 + i];
                    if (v76 > src_width_Q15 || v76 < 0 || v80 > src_height_Q15 || v80 < 0)
                    {
                        v20 = 0;
                        break;
                    }
                }
                k = j - 1;
                i_sum = i + 1;
                j_diff = j - 1;
                while (k > 0)
                {
                    if (i > min_x_sum)
                    {
                        i_sum -= 4;
                    }
                    else
                    {
                        i_sum += 4;
                    }
                    i_sum = i_sum > 0 ? i_sum : 0;
                    i_sum = width2 <= i_sum ? width2 - 1 : i_sum;
                    j_diff = j_diff > 0 ? j_diff : 0;
                    j_diff = height2 <= j_diff ? height2 - 1 : j_diff;
                    i_sum2 = i_sum + j_diff * width2;
                    v76 = mapx_Q15[i_sum2];
                    v80 = mapy_Q15[i_sum2];
                    if (v76 <= src_width_Q15 && v76 >= 0 && v80 <= src_height_Q15 && v80 >= 0)
                    {
                        v20 = 0;
                        break;
                    }
                    k -= 4;
                    j_diff -= 4;
                }
                if (!v20)
                {
                    continue;
                }
            }
            if (v20 == 1 && j > ret)
            {
                ret = j;
                break;
L_4e38:;
            }
        }
    }
    ret = ret > 0 ? ret : 0;
    ret = height2 <= ret ? height2 - 1 : ret;
    return ret;
}

int region_map_find_valid_ROI(unsigned char *pmask, region_roi *aptroi)
{
    int ret = MI_EPTZ_ERR_NONE;
    int i;
    int j;
    int *psum;
    int m;
    int k;
    int width_ratio;
    int height_ratio;
    int *y_sum;
    int *x_sum;
    unsigned char *pmask_sum;

    width_ratio = aptroi->width / 2;
    height_ratio = aptroi->height / 2;
    m = 0;
    k = 0;
    y_sum = malloc(aptroi->height * 4);
    x_sum = malloc(aptroi->width * 4);
    memset(y_sum, 0, aptroi->height * 4);
    memset(x_sum, 0, aptroi->width * 4);
    aptroi->x_start = 0;
    aptroi->y_start = 0;
    aptroi->x_end = 0;
    aptroi->y_end = 0;
    for (i = 0; i < aptroi->height; i++)
    {
        pmask_sum = pmask + aptroi->width * i;
        for (j = 0; j < aptroi->width; j++)
        {
            y_sum[i] += pmask_sum[j];
            x_sum[j] += pmask_sum[j];
        }
    }
    psum = x_sum + width_ratio;
    for (k = width_ratio; k >= 0; k--)
    {
        if (*psum <= 0)
        {
            break;
        }
        psum--;
        aptroi->x_start = k;
    }
    psum = x_sum + width_ratio;
    for (k = width_ratio; k < aptroi->width; k++)
    {
        if (*psum <= 0)
        {
            break;
        }
        psum++;
        aptroi->x_end = k;
    }
    psum = y_sum + height_ratio;
    for (m = height_ratio; m >= 0; m--)
    {
        if (*psum <= 0)
        {
            break;
        }
        psum--;
        aptroi->y_start = m;
    }
    psum = y_sum + height_ratio;
    for (m = height_ratio; m < aptroi->height; m++)
    {
        if (*psum <= 0)
        {
            break;
        }
        psum++;
        aptroi->y_end = m;
    }
    if ((!aptroi->x_start && !aptroi->x_end) || (!aptroi->y_start && !aptroi->y_end))
    {
        ret = MI_EPTZ_ERR_INVALID_ROI_FIND;
    }
    free(y_sum);
    y_sum = NULL;
    free(x_sum);
    x_sum = NULL;
    aptroi->roi_width = aptroi->x_end - aptroi->x_start + 1;
    aptroi->roi_height = aptroi->y_end - aptroi->y_start + 1;
    return ret;
}

int region_map_find_inside_refine_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptregion)
{
    int ret = MI_EPTZ_ERR_REGION_FIND_REFINE;
    int max_x = 0;
    int min_x = 0;
    int max_y = 0;
    int min_y = 0;
    Q15 *mapx_Q15_sum = NULL;
    Q15 *mapx_Q15_sum2 = NULL;
    Q15 *mapy_Q15_sum = NULL;
    Q15 *mapy_Q15_sum2 = NULL;
    int max_y_diff;
    Q15 src_width_Q15;
    Q15 src_height_Q15;
    Q15 v60;
    int i = 0;

    max_y_diff = (aptregion->max_y - aptregion->min_y + 1) / 2;
    min_x = aptregion->min_x;
    max_x = aptregion->max_x;
    min_y = aptregion->min_y;
    max_y = aptregion->max_y;
    src_width_Q15 = IntoQ15(src_width);
    src_height_Q15 = IntoQ15(src_height);
    v60 = IntoQ15(0);
    for (i = 0; i < max_y_diff; i++)
    {
        mapx_Q15_sum2 = mapx_Q15 + min_y * width;
        mapx_Q15_sum = mapx_Q15 + max_y * width;
        mapy_Q15_sum2 = mapy_Q15 + min_y * width;
        mapy_Q15_sum = mapy_Q15 + max_y * width;
        if (v60 > mapx_Q15_sum2[min_x] || src_width_Q15 <= mapx_Q15_sum2[min_x] || v60 > mapy_Q15_sum2[min_x] || src_height_Q15 <= mapy_Q15_sum2[min_x] || v60 > mapx_Q15_sum2[max_x] || src_width_Q15 <= mapx_Q15_sum2[max_x] || v60 > mapy_Q15_sum2[max_x] || src_height_Q15 <= mapy_Q15_sum2[max_x])
        {
            min_y = i + aptregion->min_y;
        }
        else if (v60 > mapx_Q15_sum[min_x] || src_width_Q15 <= mapx_Q15_sum[min_x] || v60 > mapy_Q15_sum[min_x] || src_height_Q15 <= mapy_Q15_sum[min_x] || v60 > mapx_Q15_sum[max_x] || src_width_Q15 <= mapx_Q15_sum[max_x] || v60 > mapy_Q15_sum[max_x] || src_height_Q15 <= mapy_Q15_sum[max_x])
        {
            max_y = aptregion->max_y - i;
        }
        else
        {
            aptregion->min_x = min_x;
            aptregion->max_x = max_x;
            aptregion->min_y = min_y;
            aptregion->max_y = max_y;
            ret = MI_EPTZ_ERR_NONE;
            return ret;
        }
    }
    return ret;
}
