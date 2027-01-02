#include "check_para.h"
#include "donut.h"
#include "eptz.h"
#include "equirectangular.h"
#include "q15.h"

int erp_check_para(eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    int width = 0;
    int height = 0;
    int width_diff = 0;
    int height_diff = 0;
    Q15 xc_Q15 = 0;
    Q15 yc_Q15 = 0;
    int xc;
    int yc;
    mode_const const2;

    erp_mode_const_set(&const2, apteptzData);
    width = apteptzData->out_table.ulwidth;
    height = apteptzData->out_table.ulheight;
    xc = apteptzData->calib_img.ulxc;
    yc = apteptzData->calib_img.ulyc;
    xc_Q15 = IntoQ15(xc);
    yc_Q15 = IntoQ15(yc);
    height_diff = 0;
    for (width_diff = 0; width_diff <= ((width + 63) & -64); width_diff += 64)
    {
        width_diff = width_diff < width - 1 ? width_diff : width - 1;
        ret = erp_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_334;
        }
    }
    height_diff = height - 1;
    for (width_diff = 0; width_diff <= ((width + 63) & -64); width_diff += 64)
    {
        width_diff = width_diff < width - 1 ? width_diff : width - 1;
        ret = erp_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_33c;
        }
    }
    width_diff = 0;
    for (height_diff = 0; height_diff <= ((height + 63) & -64); height_diff += 64)
    {
        height_diff = height_diff < height - 1 ? height_diff : height - 1;
        ret = erp_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_344;
        }
    }
    width_diff = width - 1;
    for (height_diff = 0; height_diff <= ((height + 63) & -64); height_diff += 64)
    {
        height_diff = height_diff < height - 1 ? height_diff : height - 1;
        ret = erp_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_34c;
        }
    }
    goto L_350;
L_334:
    goto L_350;
L_33c:
    goto L_350;
L_344:
L_34c:
L_350:
    return ret;
}

int donut_check_para(eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    int width = 0;
    int height = 0;
    int width_diff = 0;
    int height_diff = 0;
    Q15 xc_Q15 = 0;
    Q15 yc_Q15 = 0;
    int xc;
    int yc;
    mode_const const2;

    donut_mode_const_set(&const2, apteptzData);
    width = apteptzData->out_table.ulwidth;
    height = apteptzData->out_table.ulheight;
    xc = apteptzData->calib_img.ulxc;
    yc = apteptzData->calib_img.ulyc;
    xc_Q15 = IntoQ15(xc);
    yc_Q15 = IntoQ15(yc);
    height_diff = 0;
    for (width_diff = 0; width_diff <= ((width + 63) & -64); width_diff += 64)
    {
        width_diff = width_diff < width - 1 ? width_diff : width - 1;
        ret = donut_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_694;
        }
    }
    height_diff = height - 1;
    for (width_diff = 0; width_diff <= ((width + 63) & -64); width_diff += 64)
    {
        width_diff = width_diff < width - 1 ? width_diff : width - 1;
        ret = donut_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_69c;
        }
    }
    width_diff = 0;
    for (height_diff = 0; height_diff <= ((height + 63) & -64); height_diff += 64)
    {
        height_diff = height_diff < height - 1 ? height_diff : height - 1;
        ret = donut_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_6a4;
        }
    }
    width_diff = width - 1;
    for (height_diff = 0; height_diff <= ((height + 63) & -64); height_diff += 64)
    {
        height_diff = height_diff < height - 1 ? height_diff : height - 1;
        ret = donut_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_6ac;
        }
    }
    goto L_6b0;
L_694:
    goto L_6b0;
L_69c:
    goto L_6b0;
L_6a4:
L_6ac:
L_6b0:
    return ret;
}

int eptz_check_para(eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    int width = 0;
    int height = 0;
    int width_diff = 0;
    int height_diff = 0;
    Q15 xc_Q15 = 0;
    Q15 yc_Q15 = 0;
    int xc;
    int yc;
    mode_const const2;

    width = apteptzData->out_table.ulwidth;
    height = apteptzData->out_table.ulheight;
    xc = apteptzData->calib_img.ulxc;
    yc = apteptzData->calib_img.ulyc;
    xc_Q15 = IntoQ15(xc);
    yc_Q15 = IntoQ15(yc);
    eptz_mode_const_set(&const2, apteptzData);
    height_diff = 0;
    for (width_diff = 0; width_diff <= ((width + 63) & -64); width_diff += 64)
    {
        width_diff = width_diff < width - 1 ? width_diff : width - 1;
        ret = eptz_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_9f4;
        }
    }
    height_diff = height - 1;
    for (width_diff = 0; width_diff <= ((width + 63) & -64); width_diff += 64)
    {
        width_diff = width_diff < width - 1 ? width_diff : width - 1;
        ret = eptz_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_9fc;
        }
    }
    width_diff = 0;
    for (height_diff = 0; height_diff <= ((height + 63) & -64); height_diff += 64)
    {
        height_diff = height_diff < height - 1 ? height_diff : height - 1;
        ret = eptz_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_a04;
        }
    }
    width_diff = width - 1;
    for (height_diff = 0; height_diff <= ((height + 63) & -64); height_diff += 64)
    {
        height_diff = height_diff < height - 1 ? height_diff : height - 1;
        ret = eptz_check_point(width_diff, height_diff, xc, yc, xc_Q15, yc_Q15, apteptzData, &const2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            goto L_a0c;
        }
    }
    goto L_a10;
L_9f4:
    goto L_a10;
L_9fc:
    goto L_a10;
L_a04:
L_a0c:
L_a10:
    return ret;
}
