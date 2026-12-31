/*
 * The iteration follows cvUndistortPoints of OpenCV (modules/imgproc/src/undistort.cpp), its notice:
 *
 *                           License Agreement
 *                For Open Source Computer Vision Library
 *
 * Copyright (C) 2000-2008, Intel Corporation, all rights reserved.
 * Copyright (C) 2009, Willow Garage Inc., all rights reserved.
 * Third party copyrights are property of their respective owners.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 *   * Redistribution's of source code must retain the above copyright notice,
 *     this list of conditions and the following disclaimer.
 *
 *   * Redistribution's in binary form must reproduce the above copyright notice,
 *     this list of conditions and the following disclaimer in the documentation
 *     and/or other materials provided with the distribution.
 *
 *   * The name of the copyright holders may not be used to endorse or promote products
 *     derived from this software without specific prior written permission.
 *
 * This software is provided by the copyright holders and contributors "as is" and
 * any express or implied warranties, including, but not limited to, the implied
 * warranties of merchantability and fitness for a particular purpose are disclaimed.
 * In no event shall the Intel Corporation or contributors be liable for any direct,
 * indirect, incidental, special, exemplary, or consequential damages
 * (including, but not limited to, procurement of substitute goods or services;
 * loss of use, data, or profits; or business interruption) however caused
 * and on any theory of liability, whether in contract, strict liability,
 * or tort (including negligence or otherwise) arising in any way out of
 * the use of this software, even if advised of the possibility of such damage.
 */
#include <float.h>
#include <math.h>
#include "eis_map.h"

#define UNDIST_FAR 99999.0f

/* With out NULL the edges give the boundary, else each edge gives one point: x in out[0..3], y in out[4..7] */
void emap_undist_boundary_cal(emap_data *data, float *out)
{
    emap_cal *cal = &data->world2cam_data.cal;
    emap_edge *edge = &data->edge;
    float k[14] = {0};
    float fx = Q15toFloat(cal->focal_x_Q15);
    float fy = Q15toFloat(cal->focal_y_Q15);
    float cx = Q15toFloat(cal->center_x_Q15);
    float cy = Q15toFloat(cal->center_y_Q15);
    float distort = data->para.distort_intensity;
    short width = data->para.config.in_width;
    short height = data->para.config.in_height;
    float bottom = UNDIST_FAR;
    float top = -UNDIST_FAR;
    float right = UNDIST_FAR;
    float left = -UNDIST_FAR;
    float ifx;
    float ify;
    float u;
    float v;
    float x;
    float y;
    float x0;
    float y0;
    float r2;
    float r4;
    float r6;
    float a1;
    float a2;
    float a3;
    float radial;
    float icdist;
    float cdist;
    float icdist2;
    float dx;
    float dy;
    float w;
    double error_x;
    double error_y;
    double error;
    int row;
    int col;
    int i;
    int j;

    k[0] = cal->coeff[0];
    k[1] = cal->coeff[1];
    k[2] = cal->coeff[2];
    k[3] = cal->coeff[3];
    k[4] = cal->coeff[4];
    if (!(distort > -1000.0f))
    {
        distort = -10.0f;
    }
    else if (distort < 1000.0f)
    {
        distort = distort / 100.0f;
    }
    else
    {
        distort = 10.0f;
    }
    if (fx == 0.0f || fy == 0.0f || cx == 0.0f || cy == 0.0f)
    {
        data->boundary.min_x = 0;
        data->boundary.min_y = 0;
        data->boundary.max_x = width - 1;
        data->boundary.max_y = height - 1;
        return;
    }
    ifx = 1.0f / fx;
    ify = 1.0f / fy;
    for (i = 0; i < 4; i++)
    {
        for (row = edge->y_start[i]; row < edge->y_end[i]; row++)
        {
            for (col = edge->x_start[i]; col < edge->x_end[i]; col++)
            {
                u = col;
                v = row;
                x0 = (u - cx) * ifx;
                y0 = (v - cy) * ify;
                x = x0;
                y = y0;
                for (j = 0; j < 10; j++)
                {
                    r2 = x * x + y * y;
                    radial = ((k[4] * r2 + k[1]) * r2 + k[0]) * r2;
                    if (distort != 0.0f)
                    {
                        radial = (1.0f + distort * radial) * radial;
                    }
                    icdist = (1.0f + ((k[7] * r2 + k[6]) * r2 + k[5]) * r2) / (1.0f + radial);
                    if (icdist < 0.0f)
                    {
                        x = x0;
                        y = y0;
                        break;
                    }
                    dx = 2.0f * k[2] * x * y + k[3] * (r2 + 2.0f * x * x) + k[8] * r2 + k[9] * r2 * r2;
                    dy = k[2] * (r2 + 2.0f * y * y) + 2.0f * k[3] * x * y + k[10] * r2 + k[11] * r2 * r2;
                    x = (x0 - dx) * icdist;
                    y = (y0 - dy) * icdist;
                    r2 = x * x + y * y;
                    r4 = r2 * r2;
                    r6 = r4 * r2;
                    a1 = 2.0f * x * y;
                    a2 = r2 + 2.0f * x * x;
                    a3 = r2 + 2.0f * y * y;
                    if (distort != 0.0f)
                    {
                        radial = k[0] * r2 + k[1] * r4 + k[4] * r2 * r4;
                        cdist = 1.0f + (1.0f + radial * distort) * radial;
                    }
                    else
                    {
                        cdist = 1.0f + k[0] * r2 + k[1] * r4 + k[4] * r2 * r4;
                    }
                    icdist2 = 1.0f / (1.0f + k[5] * r2 + k[6] * r4 + k[7] * r6);
                    dx = x * cdist * icdist2 + k[2] * a1 + k[3] * a2 + k[8] * r2 + k[9] * r4;
                    dy = y * cdist * icdist2 + k[2] * a3 + k[3] * a1 + k[10] * r2 + k[11] * r4;
                    error_x = dx * fx + cx - u;
                    error_y = dy * fy + cy - v;
                    error = sqrt(error_x * error_x + error_y * error_y);
                    if (error < DBL_EPSILON)
                    {
                        break;
                    }
                }
                w = 1.0f / (0.0f * x + 0.0f * y + 1.0f);
                dx = (fx * x + 0.0f * y + cx) * w;
                dy = (0.0f * x + fy * y + cy) * w;
                if (out)
                {
                    out[i] = dx;
                    out[i + 4] = dy;
                }
                else if (i == 0)
                {
                    if (dy > top)
                    {
                        top = dy;
                    }
                }
                else if (i == 1)
                {
                    if (dy < bottom)
                    {
                        bottom = dy;
                    }
                }
                else if (i == 2)
                {
                    if (dx > left)
                    {
                        left = dx;
                    }
                }
                else if (dx < right)
                {
                    right = dx;
                }
            }
        }
    }
    if (!out)
    {
        data->boundary.max_x = right == UNDIST_FAR ? width - 1 : (int)right;
        data->boundary.max_y = bottom == UNDIST_FAR ? height - 1 : (int)bottom;
        data->boundary.min_x = left == -UNDIST_FAR ? 0 : (int)(left + 1.0f);
        data->boundary.min_y = top == -UNDIST_FAR ? 0 : (int)(top + 1.0f);
    }
}
