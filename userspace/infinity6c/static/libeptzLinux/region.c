
#include <string.h>
#include "region.h"
#include "cam_os_wrapper.h"
#include "mi_eptz_linux.h"

static inline int region_clip(int value, int size)
{
    if (value < 0)
        value = 0;
    if (value >= size)
        value = size - 1;

    return value;
}

static inline int region_valid(Q15 *mapx_Q15, Q15 *mapy_Q15, int index, Q15 x_max_Q15, Q15 y_max_Q15)
{
    return mapx_Q15[index] >= 0 && mapx_Q15[index] <= x_max_Q15 && mapy_Q15[index] >= 0 && mapy_Q15[index] <= y_max_Q15;
}

static inline int region_x_valid(Q15 *mapx_Q15, int index, Q15 x_max_Q15)
{
    return mapx_Q15[index] >= 0 && mapx_Q15[index] <= x_max_Q15;
}

#define REGION_ROUND(x) ((x) >= 0 ? (int)((x) + 0.5) : (int)((x) - 0.5))
#define REGION_OVERLAP_INIT 99999
#define REGION_EDGE_NUM 5
#define REGION_BORDER 5

static inline int region_map_valid(float *mapx, float *mapy, int index, int src_width, int src_height)
{
    return mapx[index] >= 0 && mapx[index] < src_width && mapy[index] >= 0 && mapy[index] < src_height;
}

static inline int region_map_invalid_all(float *mapx, float *mapy, int index, int src_width, int src_height)
{
    return mapx[index] < 0 && mapx[index] >= src_width && mapy[index] < 0 && mapy[index] >= src_height;
}

static inline int region_map_inside(float *mapx, float *mapy, int index, int src_width, int src_height)
{
    return mapx[index] > 0 && mapx[index] < src_width && mapy[index] > 0 && mapy[index] < src_height;
}

int find_horizontal_min_value_from_two_map(int *pmin, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width)
{
    float fx;
    int count = 0;
    int index;
    int i;

    for (i = x - 2; i > x - 2 - num; i--)
    {
        index = y * width + i;
        if (!region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (!region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    count = 0;
    for (i = x + 1; i <= x + num; i++)
    {
        index = y * width + i;
        if (!region_map_valid(mapx_l, mapx_r, index, src_width, src_height))
            break;
        if (region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    fx = x;
    if (*pmin > fx)
    {
        *pmin = REGION_ROUND(fx);
        return 1;
    }

    return 0;
}

int find_horizontal_max_value_from_two_map(int *pmax, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width)
{
    float fx;
    int count = 0;
    int index;
    int i;

    for (i = x + 2; i < x + 2 + num; i++)
    {
        index = y * width + i;
        if (region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    count = 0;
    for (i = x - 1; i > x - 1 - num; i--)
    {
        index = y * width + i;
        if (!region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    fx = x;
    if (*pmax < fx)
    {
        *pmax = REGION_ROUND(fx);
        return 1;
    }

    return 0;
}

void region_overlap_horizontal_calculation(float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int *px_min, int *px_max, int src_width,
                                           int src_height, int width, int height)
{
    int x_min = REGION_OVERLAP_INIT;
    int x_max = 0;
    int index;
    int i, j;

    for (j = REGION_BORDER; j < height - REGION_BORDER; j++)
    {
        for (i = REGION_BORDER; i < width - REGION_BORDER; i++)
        {
            index = j * width + i;
            if (region_map_valid(mapx_l, mapy_l, index, src_width, src_height) && region_map_valid(mapx_r, mapy_r, index, src_width, src_height)
                && region_map_valid(mapx_l, mapy_l, index - 1, src_width, src_height)
                && !region_map_valid(mapx_r, mapy_r, index - 1, src_width, src_height)
                && find_horizontal_min_value_from_two_map(&x_min, REGION_EDGE_NUM, j, i, mapx_l, mapy_l, mapx_r, mapy_r, src_width, src_height,
                                                          width) == 1)
                break;
        }
    }

    for (j = REGION_BORDER; j < height - REGION_BORDER; j++)
    {
        for (i = width - REGION_BORDER - 1; i >= REGION_BORDER; i--)
        {
            index = j * width + i;
            if (region_map_valid(mapx_l, mapy_l, index, src_width, src_height) && region_map_valid(mapx_r, mapy_r, index, src_width, src_height)
                && !region_map_valid(mapx_l, mapy_l, index + 1, src_width, src_height)
                && region_map_valid(mapx_r, mapy_r, index + 1, src_width, src_height)
                && find_horizontal_max_value_from_two_map(&x_max, REGION_EDGE_NUM, j, i, mapx_l, mapy_l, mapx_r, mapy_r, src_width, src_height,
                                                          width) == 1)
                break;
        }
    }

    *px_min = x_min;
    *px_max = x_max;
}

int find_virtical_min_value_from_two_map_L(int *pmin, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width)
{
    float fy;
    int count = 0;
    int index;
    int j;

    for (j = y - 2; j > y - 2 - num; j--)
    {
        index = j * width + x;
        if (!region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (!region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    count = 0;
    for (j = y + 1; j < y + 1 + num; j++)
    {
        index = j * width + x;
        if (!region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    fy = y;
    if (*pmin > fy)
    {
        *pmin = REGION_ROUND(fy);
        return 1;
    }

    return 0;
}

int find_virtical_min_value_from_two_map_R(int *pmin, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width)
{
    float fy;
    int count = 0;
    int index;
    int j;

    for (j = y - 2; j > y - 2 - num; j--)
    {
        index = j * width + x;
        if (region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    count = 0;
    for (j = y + 1; j < y + 1 + num; j++)
    {
        index = j * width + x;
        if (!region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    fy = y;
    if (*pmin > fy)
    {
        *pmin = REGION_ROUND(fy);
        return 1;
    }

    return 0;
}

int find_virtical_max_value_from_two_map_L(int *pmax, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width)
{
    float fy;
    int count = 0;
    int index;
    int j;

    for (j = y + 2; j < y + 2 + num; j++)
    {
        index = j * width + x;
        if (region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    count = 0;
    for (j = y - 1; j > y - 1 - num; j--)
    {
        index = j * width + x;
        if (!region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    fy = y;
    if (*pmax < fy)
    {
        *pmax = REGION_ROUND(fy);
        return 1;
    }

    return 0;
}

int find_virtical_max_value_from_two_map_R(int *pmax, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width)
{
    float fy;
    int count = 0;
    int index;
    int j;

    for (j = y + 2; j < y + 2 + num; j++)
    {
        index = j * width + x;
        if (!region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (!region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    count = 0;
    for (j = y - 1; j > y - 1 - num; j--)
    {
        index = j * width + x;
        if (!region_map_valid(mapx_l, mapy_l, index, src_width, src_height))
            break;
        if (region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
            count++;
    }
    if (count != num)
        return 0;

    fy = y;
    if (*pmax < fy)
    {
        *pmax = REGION_ROUND(fy);
        return 1;
    }

    return 0;
}

void region_overlap_virtical_calculation(float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int *py_min, int *py_max, int src_width,
                                         int src_height, int width, int height)
{
    int y_min_l = REGION_OVERLAP_INIT;
    int y_max_l = 0;
    int y_min_r = REGION_OVERLAP_INIT;
    int y_max_r = 0;
    int index;
    int i, j;

    for (i = REGION_BORDER; i < width - REGION_BORDER; i++)
    {
        for (j = REGION_BORDER; j < height - REGION_BORDER; j++)
        {
            index = j * width + i;
            if (!region_map_valid(mapx_l, mapy_l, index, src_width, src_height) || !region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
                continue;
            if (region_map_valid(mapx_l, mapy_l, index - width, src_width, src_height)
                && !region_map_valid(mapx_r, mapy_r, index - width, src_width, src_height)
                && find_virtical_min_value_from_two_map_L(&y_min_l, REGION_EDGE_NUM, j, i, mapx_l, mapy_l, mapx_r, mapy_r, src_width, src_height,
                                                          width) == 1)
                break;
            if (!region_map_valid(mapx_l, mapy_l, index - width, src_width, src_height)
                && region_map_valid(mapx_r, mapy_r, index - width, src_width, src_height)
                && find_virtical_min_value_from_two_map_R(&y_min_r, REGION_EDGE_NUM, j, i, mapx_l, mapy_l, mapx_r, mapy_r, src_width, src_height,
                                                          width) == 1)
                break;
        }
    }

    for (i = REGION_BORDER; i < width - REGION_BORDER; i++)
    {
        for (j = height - REGION_BORDER - 1; j >= REGION_BORDER; j--)
        {
            index = j * width + i;
            if (!region_map_valid(mapx_l, mapy_l, index, src_width, src_height) || !region_map_valid(mapx_r, mapy_r, index, src_width, src_height))
                continue;
            if (!region_map_valid(mapx_l, mapy_l, index + width, src_width, src_height)
                && !region_map_invalid_all(mapx_r, mapy_r, index + width, src_width, src_height)
                && find_virtical_max_value_from_two_map_L(&y_max_l, REGION_EDGE_NUM, j, i, mapx_l, mapy_l, mapx_r, mapy_r, src_width, src_height,
                                                          width) == 1)
                break;
            if (!region_map_invalid_all(mapx_l, mapy_l, index + width, src_width, src_height)
                && !region_map_valid(mapx_r, mapy_r, index + width, src_width, src_height)
                && find_virtical_max_value_from_two_map_R(&y_max_r, REGION_EDGE_NUM, j, i, mapx_l, mapy_l, mapx_r, mapy_r, src_width, src_height,
                                                          width) == 1)
                break;
        }
    }

    *py_min = y_min_l < y_min_r ? y_min_l : y_min_r;
    *py_max = y_max_l < y_max_r ? y_max_l : y_max_r;
}

int region_map_find_min_x(float *mapx, float *mapy, int width, int height, int src_width, int src_height)
{
    int min_x = REGION_FIND_INIT;
    int edge = 0;
    int i, j, row;

    for (j = 0; j < height; j++)
    {
        row = j * width;
        for (i = width - 5; i > 5; i--)
        {
            if (region_map_valid(mapx, mapy, row + i, src_width, src_height))
            {
                if (!edge)
                    continue;
            }
            else if (region_map_inside(mapx, mapy, row + i - 4, src_width, src_height) || region_map_inside(mapx, mapy, row + i - 3, src_width, src_height)
                     || region_map_inside(mapx, mapy, row + i - 2, src_width, src_height)
                     || region_map_inside(mapx, mapy, row + i - 1, src_width, src_height)
                     || region_map_inside(mapx, mapy, row + i, src_width, src_height)
                     || !region_map_valid(mapx, mapy, row + i + 1, src_width, src_height)
                     || !region_map_valid(mapx, mapy, row + i + 2, src_width, src_height)
                     || !region_map_valid(mapx, mapy, row + i + 3, src_width, src_height)
                     || !region_map_valid(mapx, mapy, row + i + 4, src_width, src_height))
            {
                edge = 0;
                continue;
            }
            edge = 1;
            if (i <= min_x)
                min_x = i;
        }
    }

    return min_x;
}

int region_map_find_max_x(float *mapx, float *mapy, int width, int height, int src_width, int src_height)
{
    int max_x = 0;
    int edge = 0;
    int i, j, row;

    for (j = 0; j < height; j++)
    {
        row = j * width;
        for (i = 5; i < width - 5; i++)
        {
            if (region_map_valid(mapx, mapy, row + i, src_width, src_height))
            {
                if (!edge)
                    continue;
            }
            else if (region_map_inside(mapx, mapy, row + i, src_width, src_height) || region_map_inside(mapx, mapy, row + i + 1, src_width, src_height)
                     || region_map_inside(mapx, mapy, row + i + 2, src_width, src_height)
                     || region_map_inside(mapx, mapy, row + i + 3, src_width, src_height)
                     || region_map_inside(mapx, mapy, row + i + 4, src_width, src_height)
                     || !region_map_valid(mapx, mapy, row + i - 1, src_width, src_height)
                     || !region_map_valid(mapx, mapy, row + i - 2, src_width, src_height)
                     || !region_map_valid(mapx, mapy, row + i - 3, src_width, src_height))
            {
                edge = 0;
                continue;
            }
            edge = 1;
            if (max_x < i)
                max_x = i;
        }
    }

    return max_x;
}

int region_map_find_max_y(float *mapx, float *mapy, int width, int height, int src_width, int src_height)
{
    int max_y = 0;
    int edge = 0;
    int i, j;

    for (i = 0; i < width; i++)
    {
        for (j = 5; j < height - 5; j++)
        {
            if (region_map_valid(mapx, mapy, j * width + i, src_width, src_height))
            {
                if (!edge)
                    continue;
            }
            else if (region_map_inside(mapx, mapy, j * width + i, src_width, src_height)
                     || region_map_inside(mapx, mapy, (j + 1) * width + i, src_width, src_height)
                     || region_map_inside(mapx, mapy, (j + 2) * width + i, src_width, src_height)
                     || region_map_inside(mapx, mapy, (j + 3) * width + i, src_width, src_height)
                     || region_map_inside(mapx, mapy, (j + 4) * width + i, src_width, src_height)
                     || !region_map_valid(mapx, mapy, (j - 1) * width + i, src_width, src_height)
                     || !region_map_valid(mapx, mapy, (j - 2) * width + i, src_width, src_height)
                     || !region_map_valid(mapx, mapy, (j - 3) * width + i, src_width, src_height))
            {
                edge = 0;
                continue;
            }
            edge = 1;
            if (max_y < j)
                max_y = j;
        }
    }

    return max_y;
}

int region_map_find_min_y(float *mapx, float *mapy, int width, int height, int src_width, int src_height)
{
    int min_y = REGION_FIND_INIT;
    int edge = 0;
    int i, j;

    for (i = 0; i < width; i++)
    {
        for (j = height - 5; j > 5; j--)
        {
            if (region_map_valid(mapx, mapy, j * width + i, src_width, src_height))
            {
                if (!edge)
                    continue;
            }
            else if (region_map_inside(mapx, mapy, (j - 4) * width + i, src_width, src_height)
                     || region_map_inside(mapx, mapy, (j - 3) * width + i, src_width, src_height)
                     || region_map_inside(mapx, mapy, (j - 2) * width + i, src_width, src_height)
                     || region_map_inside(mapx, mapy, (j - 1) * width + i, src_width, src_height)
                     || region_map_inside(mapx, mapy, j * width + i, src_width, src_height)
                     || !region_map_valid(mapx, mapy, (j + 1) * width + i, src_width, src_height)
                     || !region_map_valid(mapx, mapy, (j + 2) * width + i, src_width, src_height)
                     || !region_map_valid(mapx, mapy, (j + 3) * width + i, src_width, src_height)
                     || !region_map_valid(mapx, mapy, (j + 4) * width + i, src_width, src_height))
            {
                edge = 0;
                continue;
            }
            edge = 1;
            if (j <= min_y)
                min_y = j;
        }
    }

    return min_y;
}

int region_map_find_max_x_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange)
{
    int y_end = aptrange->max_y;
    int y_start = aptrange->min_y;
    int x_start = aptrange->min_x;
    int x_end = aptrange->max_x;
    Q15 x_max_Q15 = IntoQ15(src_width - 1);
    Q15 y_max_Q15 = IntoQ15(src_height - 1);
    int max_x = REGION_FIND_INIT;
    int edge_flag = 0;
    int mid, step;
    int i, j, k, x, y, row;

    if (y_start < y_end)
    {
        mid = (y_start + y_end) >> 1;
        for (j = y_start; j < y_end; j++)
        {
            step = j <= mid ? 4 : -4;
            row = j * width;
            for (i = x_end - 1; i > x_start; i--)
            {
                if (region_valid(mapx_Q15, mapy_Q15, row + i, x_max_Q15, y_max_Q15))
                {
                    int edge = 0;

                    if (!region_valid(mapx_Q15, mapy_Q15, row + region_clip(i + 1, width), x_max_Q15, y_max_Q15)
                        && !region_valid(mapx_Q15, mapy_Q15, row + region_clip(i + 2, width), x_max_Q15, y_max_Q15)
                        && !region_valid(mapx_Q15, mapy_Q15, row + region_clip(i + 3, width), x_max_Q15, y_max_Q15))
                    {
                        edge = region_valid(mapx_Q15, mapy_Q15, row + region_clip(i - 3, width), x_max_Q15, y_max_Q15)
                               && region_valid(mapx_Q15, mapy_Q15, row + region_clip(i - 2, width), x_max_Q15, y_max_Q15)
                               && region_valid(mapx_Q15, mapy_Q15, row + region_clip(i - 1, width), x_max_Q15, y_max_Q15);
                        if (i + 1 < width)
                        {
                            k = i + 1;
                            x = i + 1;
                            y = j + 1;
                            do
                            {
                                int xi = region_clip(x, width);

                                k += 4;
                                y = region_clip(y + step, height);
                                x = xi + 4;
                                if (region_valid(mapx_Q15, mapy_Q15, y * width + xi, x_max_Q15, y_max_Q15))
                                {
                                    edge = 0;
                                    break;
                                }
                            } while (k < width);
                        }
                    }
                    if (!edge)
                    {
                        edge_flag = 0;
                        continue;
                    }
                }
                else if (!edge_flag)
                {
                    continue;
                }

                edge_flag = 1;
                if (i < max_x)
                {
                    max_x = i;
                    break;
                }
            }
        }
    }

    if (max_x < 0)
        max_x = 0;
    if (max_x >= width)
        max_x = width - 1;

    return max_x;
}

int region_map_find_min_x_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange)
{
    int y_end = aptrange->max_y;
    int y_start = aptrange->min_y;
    int x_start = aptrange->min_x;
    int x_end = aptrange->max_x;
    Q15 x_max_Q15 = IntoQ15(src_width - 1);
    Q15 y_max_Q15 = IntoQ15(src_height - 1);
    int min_x = 0;
    int edge_flag = 0;
    int mid, step;
    int i, j, k, x, y, row;

    if (y_start < y_end)
    {
        mid = (y_start + y_end) >> 1;
        for (j = y_start; j < y_end; j++)
        {
            step = j <= mid ? 4 : -4;
            row = j * width;
            for (i = x_start; i < x_end; i++)
            {
                if (region_valid(mapx_Q15, mapy_Q15, row + i, x_max_Q15, y_max_Q15))
                {
                    int edge = 0;

                    if (!region_valid(mapx_Q15, mapy_Q15, row + region_clip(i - 3, width), x_max_Q15, y_max_Q15)
                        && !region_valid(mapx_Q15, mapy_Q15, row + region_clip(i - 2, width), x_max_Q15, y_max_Q15)
                        && !region_valid(mapx_Q15, mapy_Q15, row + region_clip(i - 1, width), x_max_Q15, y_max_Q15))
                    {
                        edge = region_valid(mapx_Q15, mapy_Q15, row + region_clip(i + 1, width), x_max_Q15, y_max_Q15)
                               && region_valid(mapx_Q15, mapy_Q15, row + region_clip(i + 2, width), x_max_Q15, y_max_Q15)
                               && region_valid(mapx_Q15, mapy_Q15, row + region_clip(i + 3, width), x_max_Q15, y_max_Q15);
                        if (i - 1 > 0)
                        {
                            k = i - 1;
                            x = i - 1;
                            y = j + 1;
                            do
                            {
                                int xi = region_clip(x, width);

                                k -= 4;
                                y = region_clip(y + step, height);
                                x = xi - 4;
                                if (region_valid(mapx_Q15, mapy_Q15, y * width + xi, x_max_Q15, y_max_Q15))
                                {
                                    edge = 0;
                                    break;
                                }
                            } while (k > 0);
                        }
                    }
                    if (!edge)
                    {
                        edge_flag = 0;
                        continue;
                    }
                }
                else if (!edge_flag)
                {
                    continue;
                }

                edge_flag = 1;
                if (min_x < i)
                {
                    min_x = i;
                    break;
                }
            }
        }
    }

    if (min_x >= width)
        min_x = width - 1;

    return min_x;
}

int region_map_find_max_y_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange)
{
    int x_end = aptrange->max_x;
    int x_start = aptrange->min_x;
    int y_start = aptrange->min_y;
    int y_end = aptrange->max_y;
    Q15 x_max_Q15 = IntoQ15(src_width - 1);
    Q15 y_max_Q15 = IntoQ15(src_height - 1);
    int max_y = REGION_FIND_INIT;
    int edge_flag = 0;
    int mid, step;
    int i, j, k, x, y;

    if (x_start < x_end)
    {
        mid = (x_start + x_end) >> 1;
        for (i = x_start; i < x_end; i++)
        {
            step = i <= mid ? 4 : -4;
            for (j = y_end - 1; j > y_start; j--)
            {
                if (region_valid(mapx_Q15, mapy_Q15, j * width + i, x_max_Q15, y_max_Q15))
                {
                    int edge = 0;

                    if (!region_valid(mapx_Q15, mapy_Q15, region_clip(j + 1, height) * width + i, x_max_Q15, y_max_Q15)
                        && !region_valid(mapx_Q15, mapy_Q15, region_clip(j + 2, height) * width + i, x_max_Q15, y_max_Q15)
                        && !region_valid(mapx_Q15, mapy_Q15, region_clip(j + 3, height) * width + i, x_max_Q15, y_max_Q15))
                    {
                        edge = region_x_valid(mapx_Q15, region_clip(j - 3, height) * width + i, x_max_Q15)
                               && (float)y_max_Q15 >= 0
                               && region_x_valid(mapx_Q15, region_clip(j - 2, height) * width + i, x_max_Q15)
                               && region_x_valid(mapx_Q15, region_clip(j - 1, height) * width + i, x_max_Q15);
                        if (j + 1 < height)
                        {
                            k = j + 1;
                            y = j + 1;
                            x = i + 1;
                            do
                            {
                                int yi = region_clip(y, height);

                                k += 4;
                                x = region_clip(x + step, width);
                                y = yi + 4;
                                if (region_valid(mapx_Q15, mapy_Q15, yi * width + x, x_max_Q15, y_max_Q15))
                                {
                                    edge = 0;
                                    break;
                                }
                            } while (k < height);
                        }
                    }
                    if (!edge)
                    {
                        edge_flag = 0;
                        continue;
                    }
                }
                else if (!edge_flag)
                {
                    continue;
                }

                edge_flag = 1;
                if (j < max_y)
                {
                    max_y = j;
                    break;
                }
            }
        }
    }

    if (max_y < 0)
        max_y = 0;
    if (max_y >= height)
        max_y = height - 1;

    return max_y;
}

int region_map_find_min_y_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange)
{
    int x_end = aptrange->max_x;
    int x_start = aptrange->min_x;
    int y_end = aptrange->max_y;
    int y_start = aptrange->min_y;
    Q15 x_max_Q15 = IntoQ15(src_width - 1);
    Q15 y_max_Q15 = IntoQ15(src_height - 1);
    int min_y = 0;
    int edge_flag = 0;
    int mid, step;
    int i, j, k, x, y;

    if (x_start < x_end)
    {
        mid = (x_start + x_end) >> 1;
        for (i = x_start; i < x_end; i++)
        {
            step = i <= mid ? 4 : -4;
            for (j = y_start; j < y_end; j++)
            {
                if (region_valid(mapx_Q15, mapy_Q15, j * width + i, x_max_Q15, y_max_Q15))
                {
                    int edge = 0;

                    if (!region_valid(mapx_Q15, mapy_Q15, region_clip(j - 3, height) * width + i, x_max_Q15, y_max_Q15)
                        && !region_valid(mapx_Q15, mapy_Q15, region_clip(j - 2, height) * width + i, x_max_Q15, y_max_Q15)
                        && !region_valid(mapx_Q15, mapy_Q15, region_clip(j - 1, height) * width + i, x_max_Q15, y_max_Q15))
                    {
                        edge = region_valid(mapx_Q15, mapy_Q15, region_clip(j + 1, height) * width + i, x_max_Q15, y_max_Q15)
                               && region_valid(mapx_Q15, mapy_Q15, region_clip(j + 2, height) * width + i, x_max_Q15, y_max_Q15)
                               && region_valid(mapx_Q15, mapy_Q15, region_clip(j + 3, height) * width + i, x_max_Q15, y_max_Q15);
                        if (j - 1 > 0)
                        {
                            k = j - 1;
                            y = j - 1;
                            x = i + 1;
                            do
                            {
                                int yi = region_clip(y, height);

                                k -= 4;
                                x = region_clip(x + step, width);
                                y = yi - 4;
                                if (region_valid(mapx_Q15, mapy_Q15, yi * width + x, x_max_Q15, y_max_Q15))
                                {
                                    edge = 0;
                                    break;
                                }
                            } while (k > 0);
                        }
                    }
                    if (!edge)
                    {
                        edge_flag = 0;
                        continue;
                    }
                }
                else if (!edge_flag)
                {
                    continue;
                }

                edge_flag = 1;
                if (min_y < j)
                {
                    min_y = j;
                    break;
                }
            }
        }
    }

    if (min_y >= height)
        min_y = height - 1;

    return min_y;
}

int region_map_find_valid_ROI(unsigned char *pmask, region_roi *aptroi)
{
    int width = aptroi->width;
    int height = aptroi->height;
    int *prow_sum = CamOsMemAlloc(height * sizeof(int));
    int x_center = width / 2;
    int y_center = height / 2;
    int *pcol_sum = CamOsMemAlloc(aptroi->width * sizeof(int));
    int err_state;
    int i, j;

    if (prow_sum == NULL || pcol_sum == NULL)
    {
        CamOsMemRelease(prow_sum);
        CamOsMemRelease(pcol_sum);
        return MI_EPTZ_ERR_MEM_ALLOCATE_FAIL;
    }
    memset(prow_sum, 0, aptroi->height * sizeof(int));
    memset(pcol_sum, 0, aptroi->width * sizeof(int));
    aptroi->x_start = 0;
    aptroi->x_end = 0;
    aptroi->y_start = 0;
    aptroi->y_end = 0;

    for (j = 0; j < aptroi->height; j++)
    {
        for (i = 0; i < aptroi->width; i++)
        {
            prow_sum[j] += pmask[aptroi->width * j + i];
            pcol_sum[i] += pmask[aptroi->width * j + i];
        }
    }

    for (i = x_center; i >= 0; i--)
    {
        if (pcol_sum[i] <= 0)
            break;
        aptroi->x_start = i;
    }
    for (i = x_center; i < aptroi->width; i++)
    {
        if (pcol_sum[i] <= 0)
            break;
        aptroi->x_end = i;
    }
    for (j = y_center; j >= 0; j--)
    {
        if (prow_sum[j] <= 0)
            break;
        aptroi->y_start = j;
    }
    for (j = y_center; j < aptroi->height; j++)
    {
        if (prow_sum[j] <= 0)
            break;
        aptroi->y_end = j;
    }

    if ((aptroi->x_start == 0 && aptroi->x_end == 0) || (aptroi->y_start == 0 && aptroi->y_end == 0))
        err_state = MI_EPTZ_ERR_INVALID_ROI_FIND;
    else
        err_state = MI_EPTZ_ERR_NONE;

    CamOsMemRelease(prow_sum);
    CamOsMemRelease(pcol_sum);
    aptroi->roi_width = aptroi->x_end - aptroi->x_start + 1;
    aptroi->roi_height = aptroi->y_end - aptroi->y_start + 1;

    return err_state;
}

static inline int region_inside(Q15 *mapx_Q15, Q15 *mapy_Q15, int index, Q15 zero_Q15, Q15 src_width_Q15, Q15 src_height_Q15)
{
    return mapx_Q15[index] >= zero_Q15 && mapx_Q15[index] < src_width_Q15 && mapy_Q15[index] >= zero_Q15 && mapy_Q15[index] < src_height_Q15;
}

int region_map_find_inside_refine_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptregion)
{
    int max_y = aptregion->max_y;
    int min_y = aptregion->min_y;
    int max_x = aptregion->max_x;
    int min_x = aptregion->min_x;
    Q15 src_width_Q15 = IntoQ15(src_width);
    Q15 src_height_Q15 = IntoQ15(src_height);
    Q15 zero_Q15 = IntoQ15(0);
    int half;
    int k;

    if (max_y - min_y > 0)
    {
        half = (max_y - min_y + 1) / 2;
        for (k = 0; k < half; k++)
        {
            if (!region_inside(mapx_Q15, mapy_Q15, min_y * width + min_x, zero_Q15, src_width_Q15, src_height_Q15)
                || !region_inside(mapx_Q15, mapy_Q15, min_y * width + max_x, zero_Q15, src_width_Q15, src_height_Q15))
            {
                min_y = aptregion->min_y + k;
            }
            else if (!region_inside(mapx_Q15, mapy_Q15, max_y * width + min_x, zero_Q15, src_width_Q15, src_height_Q15)
                     || !region_inside(mapx_Q15, mapy_Q15, max_y * width + max_x, zero_Q15, src_width_Q15, src_height_Q15))
            {
                max_y = aptregion->max_y - k;
            }
            else
            {
                aptregion->max_x = max_x;
                aptregion->min_x = min_x;
                aptregion->max_y = max_y;
                aptregion->min_y = min_y;
                return MI_EPTZ_ERR_NONE;
            }
        }
    }

    return MI_EPTZ_ERR_REGION_FIND_REFINE;
}
