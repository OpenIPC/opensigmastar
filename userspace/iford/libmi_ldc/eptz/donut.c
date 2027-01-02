#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "donut.h"
#include "debug.h"
#include "eptz.h"
#include "math-sll.h"
#include "out_set.h"
#include "q15.h"
#include "world2cam.h"

int donut_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_out_tile *out_tile = &apteptzData->out_tile;
    eptz_image_data *dst_img = &apteptzData->dst_img;
    eptz_image_data *out_table = &apteptzData->out_table;
    mi_LDC_MODE v24 = LDC_MODE_4R_CM;
    unsigned int width = 0;
    unsigned int height = 0;
    int grid_size = 0;
    int grid_size_h = 0;
    int grid_size_mask = 0;
    int grid_size_h_mask = 0;
    unsigned int grid_size_sum;
    unsigned int grid_size_h_sum;

    v24 = apteptz_para->tconfig_para.ldc_mode;
    grid_size = apteptz_para->tconfig_para.grid_size;
    grid_size_h = apteptz_para->tconfig_para.grid_size_h;
    grid_size_mask = -grid_size;
    grid_size_h_mask = -grid_size_h;
    switch (v24)
    {
    case LDC_MODE_2P_CM:
        out_set_2P_CM(apteptz_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
        break;
    case LDC_MODE_2P_DM:
        out_set_2P_DM(apteptz_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
        break;
    case LDC_MODE_1P_CM:
    case LDC_MODE_1P_DM:
        out_set_1P_CM(apteptz_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
        break;
    default:
        return MI_EPTZ_ERR_NOT_INIT_OUT;
    }
    width = out_table->ulwidth;
    height = out_table->ulheight;
    out_tile->tile_size = grid_size;
    out_tile->tile_size_h = grid_size_h;
    grid_size_sum = grid_size + (grid_size_mask & (grid_size + width - 1));
    grid_size_h_sum = grid_size_h + (grid_size_h_mask & (grid_size_h + height - 1));
    out_tile->out_width_tile = grid_size_sum / grid_size;
    out_tile->out_height_tile = grid_size_h_sum / grid_size_h;
    out_tile->out_width_tile_stride = (out_tile->out_width_tile + 1 >> 1) * 4;
    return ret;
}

int donut_parameter_set(int v_index, int r_inside, int r_outside, int theta_start, int theta_end, int out_rot, float fc, eptz_data *apteptzData)
{
    int radius_min = 0;
    int radius_max = 0;
    mi_LDC_MODE ldc_mode = apteptzData->para.tconfig_para.ldc_mode;
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;
    int r_outside2;

    radius_min = ptz_data->para.tconfig_para.radius_min;
    radius_max = ptz_data->para.tconfig_para.radius_max;
    ptz_data->para.view_index = v_index;
    ptz_data->para.r_inside = r_inside;
    ptz_data->para.r_outside = r_outside;
    ptz_data->para.out_rot = out_rot;
    ptz_data->para.r_inside = ptz_data->para.r_inside >= radius_min ? ptz_data->para.r_inside : radius_min;
    ptz_data->para.r_inside = ptz_data->para.r_inside < radius_max ? ptz_data->para.r_inside : radius_max;
    ptz_data->para.r_outside = ptz_data->para.r_outside >= radius_min ? ptz_data->para.r_outside : radius_min;
    ptz_data->para.r_outside = ptz_data->para.r_outside < radius_max ? ptz_data->para.r_outside : radius_max;
    if (!ptz_data->para.r_inside)
    {
        ptz_data->para.r_inside = 1;
    }
    if (!ptz_data->para.r_outside)
    {
        ptz_data->para.r_outside = 1;
    }
    ptz_data->para.theta_start = theta_start;
    ptz_data->para.theta_end = theta_end;
    if (abs(ptz_data->para.theta_end - ptz_data->para.theta_start) > 360)
    {
        if (ptz_data->para.theta_end >= ptz_data->para.theta_start)
        {
            ptz_data->para.theta_end = ptz_data->para.theta_start + 360;
        }
        else
        {
            ptz_data->para.theta_end = ptz_data->para.theta_start - 360;
        }
    }
    if (ldc_mode == LDC_MODE_2P_CM || ldc_mode == LDC_MODE_1P_CM)
    {
        if (ptz_data->para.r_inside < ptz_data->para.r_outside)
        {
            r_outside2 = ptz_data->para.r_outside;
            ptz_data->para.r_outside = ptz_data->para.r_inside;
            ptz_data->para.r_inside = r_outside2;
        }
        if (ptz_data->para.theta_start > ptz_data->para.theta_end)
        {
            r_outside2 = ptz_data->para.theta_end;
            ptz_data->para.theta_end = ptz_data->para.theta_start;
            ptz_data->para.theta_start = r_outside2;
        }
    }
    else if (ldc_mode == LDC_MODE_2P_DM || ldc_mode == LDC_MODE_1P_DM)
    {
        if (ptz_data->para.r_inside > ptz_data->para.r_outside)
        {
            r_outside2 = ptz_data->para.r_outside;
            ptz_data->para.r_outside = ptz_data->para.r_inside;
            ptz_data->para.r_inside = r_outside2;
        }
        if (ptz_data->para.theta_start < ptz_data->para.theta_end)
        {
            r_outside2 = ptz_data->para.theta_end;
            ptz_data->para.theta_end = ptz_data->para.theta_start;
            ptz_data->para.theta_start = r_outside2;
        }
    }
    if (fc <= 0.0f)
    {
        fc = 1.0f;
    }
    ptz_data->para.fc = fc;
    if (DEB_MSG_LEVL & 128)
    {
        puts("\ndonut_parameter_set");
    }
    if (DEB_MSG_LEVL & 128)
    {
        printf("pteptz_para->tconfig_para.in_width = %d\n", ptz_data->para.tconfig_para.in_width);
    }
    if (DEB_MSG_LEVL & 128)
    {
        printf("pteptz_para->tconfig_para.in_height = %d\n", ptz_data->para.tconfig_para.in_height);
    }
    if (DEB_MSG_LEVL & 128)
    {
        printf("pteptz_para->r_inside = %d\n", ptz_data->para.r_inside);
    }
    if (DEB_MSG_LEVL & 128)
    {
        printf("pteptz_para->r_outside = %d\n", ptz_data->para.r_outside);
    }
    if (DEB_MSG_LEVL & 128)
    {
        printf("pteptz_para->theta_begin = %d\n", ptz_data->para.theta_start);
    }
    if (DEB_MSG_LEVL & 128)
    {
        printf("pteptz_para->theta_end = %d\n\n", ptz_data->para.theta_end);
    }
    ret = donut_out_init(apteptzData, &ptz_data->para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

void donut_coordination_Pto3D(int x, int y, pointQ15 *mc_Q15, mode_const *aptconst)
{
    unsigned int x_diff = 0;
    unsigned int y_diff = 0;
    Q15 q = 0;
    Q15 q2 = 0;
    float xc = 0.0f;
    float yc = 0.0f;
    float xc_mul = 0.0f;
    float yc_mul = 0.0f;
    float yc_mul_sum = 0.0f;
    float xc_mul_sum = 0.0f;
    float angle = 0.0f;
    float sin_angle = 0.0f;
    float cos_angle = 0.0f;
    float yc_mul_sum_mul = 0.0f;
    float yc_mul_sum_mul2 = 0.0f;
    float yc_mul_sum_mul_ = 0.0f;
    float yc_mul_sum_mul2_ = 0.0f;
    pointQ15 rc_Q15;
    float f = 0.0f;

    x_diff = x - aptconst->xc;
    y_diff = y - aptconst->yc;
    q = Q15_sub(aptconst->cos_rot_Q15 * x_diff, aptconst->sin_rot_Q15 * y_diff);
    q2 = Q15_add(aptconst->sin_rot_Q15 * x_diff, aptconst->cos_rot_Q15 * y_diff);
    xc = Q15toFloat(q);
    yc = Q15toFloat(q2);
    xc += aptconst->xc;
    yc += aptconst->yc;
    xc_mul = xc * aptconst->theta_step;
    yc_mul = yc * aptconst->r_step;
    yc_mul_sum = yc_mul + aptconst->r_inside;
    xc_mul_sum = xc_mul + aptconst->theta_start;
    yc_mul_sum_mul = yc_mul_sum * cosine_sll(xc_mul_sum);
    yc_mul_sum_mul2 = yc_mul_sum * sine_sll(xc_mul_sum);
    angle = yc_mul_sum * aptconst->r2theta;
    yc_mul_sum_mul_ = yc_mul_sum_mul;
    yc_mul_sum_mul2_ = yc_mul_sum_mul2;
    sin_angle = sine_sll(angle);
    cos_angle = cosine_sll(angle);
    if (sin_angle == 0.0f)
    {
        f = yc_mul_sum * cos_angle / sin_angle + 3.0517578e-5f;
    }
    else
    {
        f = yc_mul_sum * cos_angle / sin_angle;
    }
    if (f == 0.0f)
    {
        f += 3.0517578e-5f;
    }
    mc_Q15->x = FloatoQ15(yc_mul_sum_mul_);
    mc_Q15->y = FloatoQ15(yc_mul_sum_mul2_);
    mc_Q15->z = FloatoQ15(f);
    rc_Q15.x = FloatoQ15(yc_mul_sum_mul_);
    rc_Q15.y = FloatoQ15(yc_mul_sum_mul2_);
    rc_Q15.z = FloatoQ15(f);
    eptz_spherical2plane(&rc_Q15, -IntoQ15(1), mc_Q15, aptconst->calib_type);
}

float thetaMaping(float theta, float start, float end)
{
    float v8;
    float v12;
    float theta_diff;
    int theta_diff_ratio;

    v8 = start < end ? start : end;
    v12 = start > end ? start : end;
    theta_diff = 0.0f;
    theta_diff_ratio = 0;
    if (theta < v8)
    {
        theta_diff = v8 - theta;
        theta_diff_ratio = (int)(theta_diff / 2.0 / 3.1415927410125732) + 1;
        theta += theta_diff_ratio * 2 * 3.1415927f;
    }
    else if (theta > v12)
    {
        theta_diff = theta - v12;
        theta_diff_ratio = (int)(theta_diff / 2.0 / 3.1415927410125732) + 1;
        theta -= theta_diff_ratio * 2 * 3.1415927f;
    }
    return theta;
}

int donut_mode_const_set(mode_const *aptconst, eptz_data *apteptzData)
{
    float v8 = 0.0f;
    unsigned int out_rot;
    unsigned int xc;
    unsigned int yc;
    int r_inside;
    int r_outside;
    int width;
    int height;
    int r_outside_diff;
    int theta_start;
    int theta_end;
    int calib_type;
    float theta_end_mul_diff;
    float theta_start_mul;
    float theta_end_mul;
    float v68;
    float angle;
    float cos_angle;
    float sin_angle;
    Q15 cos_angle_Q15;
    Q15 sin_angle_Q15;
    float radius;
    float v96;

    v8 = 3.1415927f;
    out_rot = 0;
    xc = 0;
    yc = 0;
    r_inside = 0;
    r_outside = 0;
    width = 0;
    height = 0;
    r_outside_diff = 0;
    theta_start = 0;
    theta_end = 0;
    calib_type = 0;
    theta_end_mul_diff = 0.0f;
    theta_start_mul = 0.0f;
    theta_end_mul = 0.0f;
    v68 = 0.0f;
    angle = 0.0f;
    cos_angle = 0.0f;
    sin_angle = 0.0f;
    cos_angle_Q15 = 0;
    sin_angle_Q15 = 0;
    memset(aptconst, 0, 144);
    calib_type = apteptzData->para.tconfig_para.calib_type;
    xc = apteptzData->out_table.ulxc;
    yc = apteptzData->out_table.ulyc;
    r_inside = apteptzData->para.r_inside;
    r_outside = apteptzData->para.r_outside;
    theta_start = apteptzData->para.theta_start;
    theta_end = apteptzData->para.theta_end;
    height = apteptzData->out_table.ulheight;
    width = apteptzData->out_table.ulwidth;
    radius = apteptzData->world2cam_data.ldc_poly.radius;
    out_rot = apteptzData->para.out_rot;
    if (!height || !width || radius == 0.0f)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_DONUT;
    }
    aptconst->calib_type = calib_type;
    aptconst->xc = xc;
    aptconst->yc = yc;
    aptconst->r_inside = r_inside;
    r_outside_diff = r_outside - r_inside;
    aptconst->r_step = (float)r_outside_diff / (float)height;
    theta_start_mul = theta_start * v8 / 1.8e2f;
    theta_end_mul = theta_end * v8 / 1.8e2f;
    theta_end_mul_diff = theta_end_mul - theta_start_mul;
    aptconst->theta_step = theta_end_mul_diff / width;
    aptconst->theta_start = theta_start_mul;
    aptconst->theta_end = theta_end_mul;
    radius += radius;
    v96 = v8;
    v68 = v96 / radius;
    aptconst->r2theta = v68;
    angle = out_rot * v8 / 1.8e2f;
    cos_angle_Q15 = FloatoQ15(cosine_sll(angle));
    sin_angle_Q15 = FloatoQ15(sine_sll(angle));
    cos_angle = cosine_sll(-angle);
    sin_angle = sine_sll(-angle);
    aptconst->cos_rot_Q15 = cos_angle_Q15;
    aptconst->sin_rot_Q15 = sin_angle_Q15;
    aptconst->cos_rot_inv = cos_angle;
    aptconst->sin_rot_inv = sin_angle;
    return MI_EPTZ_ERR_NONE;
}

void donut_coordination_3DtoP(Q15 x_Q15, Q15 y_Q15, Q15 z_Q15, pointQ15 *xy_Q15, mode_const *aptconst)
{
    float x_f;
    float y_f;
    float z_f;
    float x;
    float x_ratio;
    float v36;
    float y;
    float x2;
    float angle;
    float len;
    float angle_diff;
    float len_diff;
    float xc;
    float yc;
    float xc2;
    float yc2;

    x_f = Q15toFloat(x_Q15);
    y_f = Q15toFloat(y_Q15);
    z_f = Q15toFloat(z_Q15);
    x = theta_restrict_2PI_s11(atan2_sll(sqrt_sll(x_f * x_f + y_f * y_f), -z_f));
    x_ratio = x / aptconst->r2theta;
    v36 = cosine_sll(x) * x_ratio / sine_sll(x) + 3.0517578e-5f;
    y = (v36 < 0.0f ? -v36 : v36) * y_f;
    x2 = (v36 < 0.0f ? -v36 : v36) * x_f;
    angle = atan2_sll(y, x2);
    len = sqrt_sll(x2 * x2 + y * y);
    angle = thetaMaping(angle, aptconst->theta_start, aptconst->theta_end);
    angle_diff = angle - aptconst->theta_start;
    len_diff = len - aptconst->r_inside;
    xc = angle_diff / aptconst->theta_step;
    yc = len_diff / aptconst->r_step;
    xc -= aptconst->xc;
    yc -= aptconst->yc;
    xc2 = aptconst->cos_rot_inv * xc - aptconst->sin_rot_inv * yc;
    yc2 = aptconst->sin_rot_inv * xc + aptconst->cos_rot_inv * yc;
    xc2 += aptconst->xc;
    yc2 += aptconst->yc;
    xy_Q15->x = FloatoQ15((int)(xc2 + 0.5));
    xy_Q15->y = FloatoQ15((int)(yc2 + 0.5));
}

int donut_calculate(int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    float pi = 0.0f;
    int width = 0;
    int height = 0;
    int out_width_tile = 0;
    int out_height_tile = 0;
    unsigned int tile_size = 0;
    unsigned int tile_size_h = 0;
    int tile_size_ = 0;
    int tile_size_h_ = 0;
    int v24;
    int v28;
    Q15 xc2_Q15 = 0;
    Q15 yc2_Q15 = 0;
    Q15 rs_ratio_x_Q15 = 0;
    Q15 rs_ratio_y_Q15 = 0;
    float pi__ratio = 0.0f;
    float angle = 0.0f;
    unsigned int out_rot = 0;
    unsigned int xc = 0;
    unsigned int yc = 0;
    Q15 cos_angle_Q15 = 0;
    Q15 sin_angle_Q15 = 0;
    int v108 = 0;
    int v112 = 0;
    float cos_angle = 0.0f;
    float sin_angle = 0.0f;
    int xc2;
    int yc2;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    int height2;
    int r_outside_diff;
    float r_outside_diff_ratio;
    int width2;
    float theta_start_mul;
    float theta_end_mul;
    float theta_end_mul_diff;
    float theta_end_mul_diff_ratio;
    float radius;
    float pi_;
    pointQ15 mc_Q15;
    pointQ15 atpxy_Q15;
    Q15 v208;
    Q15 v212;
    mode_const const2;

    memset(&const2, 0, 144);
    pi = apteptzData->para.pi;
    xc2 = apteptzData->calib_img.ulxc;
    yc2 = apteptzData->calib_img.ulyc;
    xc2_Q15 = IntoQ15(xc2);
    yc2_Q15 = IntoQ15(yc2);
    width = apteptzData->out_table.ulwidth;
    height = apteptzData->out_table.ulheight;
    tile_size = apteptzData->out_tile.tile_size;
    tile_size_h = apteptzData->out_tile.tile_size_h;
    out_width_tile = apteptzData->out_tile.out_width_tile;
    out_height_tile = apteptzData->out_tile.out_height_tile;
    mapx_Q15 = apteptzData->mapx_Q15;
    mapy_Q15 = apteptzData->mapy_Q15;
    rs_ratio_x_Q15 = apteptzData->calib_img.rs_ratio_x_Q15;
    rs_ratio_y_Q15 = apteptzData->calib_img.rs_ratio_y_Q15;
    height2 = apteptzData->out_table.ulheight;
    if (!height2)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_DONUT;
    }
    r_outside_diff = r_outside - r_inside;
    r_outside_diff_ratio = (float)r_outside_diff / (float)height2;
    width2 = apteptzData->out_table.ulwidth;
    if (!width2)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_DONUT;
    }
    theta_start_mul = theta_start * pi / 1.8e2f;
    theta_end_mul = theta_end * pi / 1.8e2f;
    theta_end_mul_diff = theta_end_mul - theta_start_mul;
    theta_end_mul_diff_ratio = theta_end_mul_diff / width2;
    radius = apteptzData->world2cam_data.ldc_poly.radius;
    if (radius == 0.0f)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_DONUT;
    }
    radius += radius;
    pi_ = pi;
    pi__ratio = pi_ / radius;
    if (DEB_MSG_LEVL & 128)
    {
        printf("out_height_tile = %d\n", out_height_tile);
    }
    if (DEB_MSG_LEVL & 128)
    {
        printf("out_width_tile = %d\n", out_width_tile);
    }
    out_rot = apteptzData->para.out_rot;
    angle = out_rot * pi / 1.8e2f;
    xc = apteptzData->out_table.ulxc;
    yc = apteptzData->out_table.ulyc;
    cos_angle_Q15 = FloatoQ15(cosine_sll(angle));
    sin_angle_Q15 = FloatoQ15(sine_sll(angle));
    cos_angle = cosine_sll(-angle);
    sin_angle = sine_sll(-angle);
    const2.xc = xc;
    const2.yc = yc;
    const2.r_inside = r_inside;
    const2.r_step = r_outside_diff_ratio;
    const2.theta_step = theta_end_mul_diff_ratio;
    const2.theta_start = theta_start_mul;
    const2.r2theta = pi__ratio;
    const2.cos_rot_Q15 = cos_angle_Q15;
    const2.sin_rot_Q15 = sin_angle_Q15;
    const2.cos_rot_inv = cos_angle;
    const2.sin_rot_inv = sin_angle;
    v28 = 0;
    tile_size_h_ = v112;
    while (v28 < out_height_tile)
    {
        tile_size_h_ = tile_size_h_ < height ? tile_size_h_ : height;
        v24 = 0;
        tile_size_ = v108;
        while (v24 < out_width_tile)
        {
            tile_size_ = tile_size_ < width ? tile_size_ : width;
            donut_coordination_Pto3D(tile_size_, tile_size_h_, &mc_Q15, &const2);
            world2cam_table(&apteptzData->world2cam_data, xc2_Q15, yc2_Q15, &mc_Q15, &atpxy_Q15, apteptzData->para.tconfig_para.calib_type);
            v212 = Q15_mul(atpxy_Q15.x, rs_ratio_x_Q15);
            v208 = Q15_mul(atpxy_Q15.y, rs_ratio_y_Q15);
            mapx_Q15[v28 * out_width_tile + v24] = v212;
            mapy_Q15[v28 * out_width_tile + v24] = v208;
            v24++;
            tile_size_ += tile_size;
        }
        v28++;
        tile_size_h_ += tile_size_h;
    }
    return ret;
}

int donut_check_point(int x, int y, int w, int h, Q15 xc_Q15, Q15 yc_Q15, eptz_data *apteptzData, mode_const *aptconst)
{
    float len = 0.0f;
    float rs_ratio_x_f;
    float rs_ratio_y_f;
    pointQ15 mc_Q15;
    pointQ15 atpxy_Q15;

    donut_coordination_Pto3D(x, y, &mc_Q15, aptconst);
    world2cam_table(&apteptzData->world2cam_data, xc_Q15, yc_Q15, &mc_Q15, &atpxy_Q15, apteptzData->para.tconfig_para.calib_type);
    len = sqrt_sll((Q15toFloat(atpxy_Q15.x) - (float)(unsigned int)w) * (Q15toFloat(atpxy_Q15.x) - (float)(unsigned int)w) + (Q15toFloat(atpxy_Q15.y) - (float)(unsigned int)h) * (Q15toFloat(atpxy_Q15.y) - (float)(unsigned int)h));
    rs_ratio_x_f = Q15toFloat(Q15_mul(atpxy_Q15.x, apteptzData->calib_img.rs_ratio_x_Q15));
    rs_ratio_y_f = Q15toFloat(Q15_mul(atpxy_Q15.y, apteptzData->calib_img.rs_ratio_y_Q15));
    if ((float)(int)len > apteptzData->world2cam_data.ldc_poly.radius || rs_ratio_x_f < 0.0f || rs_ratio_x_f > (float)apteptzData->para.tconfig_para.in_width || rs_ratio_y_f < 0.0f || rs_ratio_y_f > (float)apteptzData->para.tconfig_para.in_height)
    {
        return MI_EPTZ_ERR_CHECK_PARA_FAIL;
    }
    return MI_EPTZ_ERR_NONE;
}

int donut_process(int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;

    ret = donut_calculate(r_inside, r_outside, theta_start, theta_end, apteptzData);
    return ret;
}

int donut_map_gen(eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;

    ret = donut_process(ptz_data->para.r_inside, ptz_data->para.r_outside, ptz_data->para.theta_start, ptz_data->para.theta_end, ptz_data);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
