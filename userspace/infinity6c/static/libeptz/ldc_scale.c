#include "ldc_scale.h"

#define BLK_INIT_MIN 999999

int CountTotalCycles(float scale, float *disp_mapx, float *disp_mapy, int twidth, ldc_split_tile *aptile)
{
    int total_cyc;
    float Pquick = 1.3f;
    float Pslow = 5.5f;
    int cur_line = 1;
    int slow_pixel = 0;
    int quick_pixel = 0;
    int blkxmax = 0;
    int blkxmin = BLK_INIT_MIN;
    int blkymax = 0;
    int blkymin = BLK_INIT_MIN;
    float scalingX = 0;
    int blkxstart = 0;
    int i_str = aptile->tile.x0;
    int j_str = aptile->tile.y0;
    int i_end = aptile->tile.x1;
    int j_end = aptile->tile.y1;
    int i, j, x, y, xp, yp;
    float *pfmapx = disp_mapx;
    float *pfmapy = disp_mapy;

    for (j = j_str; j <= j_end; j++)
    {
        for (i = i_str; i <= i_end; i++)
        {
            xp = (int)pfmapx[j * twidth + i];
            yp = (int)pfmapy[j * twidth + i];
            if ((blkxmax == 0 && blkxmin == BLK_INIT_MIN) || cur_line != j)
            {
                blkxstart = xp;
            }
            if (xp > blkxmax)
                blkxmax = xp;
            if (xp <= blkxmin)
                blkxmin = xp;
            if (yp > blkymax)
                blkymax = yp;
            if (yp <= blkymin)
                blkymin = yp;
            scalingX = scalingX + scale;
            if (scalingX >= 8 || cur_line != j)
            {
                x = blkxmax - blkxmin;
                y = blkymax - blkymin;
                if (x > 11 || y > 2 || blkxstart > xp)
                {
                    slow_pixel += 8;
                }
                else
                {
                    quick_pixel += 8;
                }
                blkxmax = 0;
                blkxmin = BLK_INIT_MIN;
                blkymax = 0;
                blkymin = BLK_INIT_MIN;
                scalingX = scalingX - 8;
            }
            cur_line = j;
        }
    }
    if (scalingX > 0)
    {
        x = blkxmax - blkxmin;
        y = blkymax - blkymin;
        if (x > 11 || y > 2)
        {
            slow_pixel += 8;
        }
        else
        {
            quick_pixel += 8;
        }
    }
    total_cyc = quick_pixel * Pquick + slow_pixel * Pslow;

    return total_cyc;
}
