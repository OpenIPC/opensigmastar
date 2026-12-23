#include "donut.h"
#include "debug.h"
#include "math-sll.h"
#include "out_set.h"

#define DONUT_EPS 3.0517578e-05f

int donut_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    unsigned int grid = apteptz_para->tconfig_para.grid_size;
    unsigned int grid_h = apteptz_para->tconfig_para.grid_size_h;
    eptz_out_tile *ptout_tile = &apteptzData->out_tile;

    switch (apteptz_para->tconfig_para.ldc_mode)
    {
        case LDC_MODE_2P_CM:
            out_set_2P_CM(apteptz_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apteptzData->dst_img, &apteptzData->out_table);
            break;
        case LDC_MODE_1P_CM:
        case LDC_MODE_1P_DM:
            out_set_1P_CM(apteptz_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apteptzData->dst_img, &apteptzData->out_table);
            break;
        case LDC_MODE_2P_DM:
            out_set_2P_DM(apteptz_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apteptzData->dst_img, &apteptzData->out_table);
            break;
        default:
            return MI_EPTZ_ERR_NOT_INIT_OUT;
    }

    ptout_tile->tile_size = grid;
    ptout_tile->out_width_tile = EPTZ_TILE_NUM(apteptzData->out_table.ulwidth, grid);
    ptout_tile->out_height_tile = EPTZ_TILE_NUM(apteptzData->out_table.ulheight, grid_h);
    ptout_tile->out_width_tile_stride = ((ptout_tile->out_width_tile + 1) >> 1) << 2;
    ptout_tile->tile_size_h = grid_h;

    return MI_EPTZ_ERR_NONE;
}

int donut_parameter_set(int v_index, int r_inside, int r_outside, int theta_start, int theta_end, int out_rot, float fc, eptz_data *apteptzData)
{
    mi_eptz_para *pteptz_para = &apteptzData->para;
    int radius_min = pteptz_para->tconfig_para.radius_min;
    int radius_max = pteptz_para->tconfig_para.radius_max;
    int theta_range;

    pteptz_para->view_index = v_index;
    if (r_inside < radius_min)
        r_inside = radius_min;
    if (r_outside < radius_min)
        r_outside = radius_min;
    pteptz_para->out_rot = out_rot;
    if (r_inside >= radius_max)
        r_inside = radius_max;
    if (r_outside >= radius_max)
        r_outside = radius_max;
    pteptz_para->r_inside = r_inside;
    pteptz_para->r_outside = r_outside;
    if (r_inside == 0)
        pteptz_para->r_inside = 1;
    if (r_outside == 0)
    {
        r_outside = 1;
        pteptz_para->r_outside = 1;
    }

    theta_range = theta_end - theta_start;
    if (theta_range < 0)
        theta_range = -theta_range;
    pteptz_para->theta_start = theta_start;
    if (theta_range > 360)
    {
        if (theta_start <= theta_end)
            theta_end = theta_start + 360;
        else
            theta_end = theta_start - 360;
    }
    pteptz_para->theta_end = theta_end;

    if (pteptz_para->tconfig_para.ldc_mode == LDC_MODE_2P_CM || pteptz_para->tconfig_para.ldc_mode == LDC_MODE_1P_CM)
    {
        if (pteptz_para->r_inside < r_outside)
        {
            pteptz_para->r_outside = pteptz_para->r_inside;
            pteptz_para->r_inside = r_outside;
        }
        if (theta_end < theta_start)
        {
            pteptz_para->theta_end = theta_start;
            pteptz_para->theta_start = theta_end;
        }
    }
    else if (pteptz_para->tconfig_para.ldc_mode == LDC_MODE_2P_DM || pteptz_para->tconfig_para.ldc_mode == LDC_MODE_1P_DM)
    {
        if (r_outside < pteptz_para->r_inside)
        {
            pteptz_para->r_outside = pteptz_para->r_inside;
            pteptz_para->r_inside = r_outside;
        }
        if (theta_start < theta_end)
        {
            pteptz_para->theta_end = theta_start;
            pteptz_para->theta_start = theta_end;
        }
    }

    pteptz_para->fc = fc > 0 ? fc : 1.0f;

    EPTZ_INFO("\ndonut_parameter_set\n");
    EPTZ_INFO("pteptz_para->tconfig_para.in_width = %d\n", pteptz_para->tconfig_para.in_width);
    EPTZ_INFO("pteptz_para->tconfig_para.in_height = %d\n", pteptz_para->tconfig_para.in_height);
    EPTZ_INFO("pteptz_para->r_inside = %d\n", pteptz_para->r_inside);
    EPTZ_INFO("pteptz_para->r_outside = %d\n", pteptz_para->r_outside);
    EPTZ_INFO("pteptz_para->theta_begin = %d\n", pteptz_para->theta_start);
    EPTZ_INFO("pteptz_para->theta_end = %d\n\n", pteptz_para->theta_end);

    return donut_out_init(apteptzData, pteptz_para);
}

int donut_calculate(int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptzData)
{
    float pi = apteptzData->para.pi;
    Q15 xc_Q15 = IntoQ15(apteptzData->calib_img.ulxc);
    Q15 yc_Q15 = IntoQ15(apteptzData->calib_img.ulyc);
    int table_width = apteptzData->out_table.ulwidth;
    int table_height = apteptzData->out_table.ulheight;
    int tile_size = apteptzData->out_tile.tile_size;
    int tile_size_h = apteptzData->out_tile.tile_size_h;
    int out_width_tile = apteptzData->out_tile.out_width_tile;
    int out_height_tile = apteptzData->out_tile.out_height_tile;
    Q15 *mapx_Q15 = apteptzData->mapx_Q15;
    Q15 *mapy_Q15 = apteptzData->mapy_Q15;
    Q15 nD1_Q15 = IntoQ15(1);
    float radius;
    float phi_scale;
    Q15 rs_ratio_x_Q15, rs_ratio_y_Q15;
    unsigned int table_xc, table_yc;
    float rot;
    Q15 cos_rot_Q15, sin_rot_Q15;
    int start;
    float theta_begin, theta_step, r_step, r_begin;
    float xc, yc;
    int i, j, x, y, dx, dy;
    int index;
    pointQ15 pc_Q15, mc_Q15, xy_Q15;

    if (table_height == 0 || table_width == 0)
        return MI_EPTZ_ERR_INVALID_PARAMETER_DONUT;
    radius = apteptzData->world2cam_data.ldc_poly.radius;
    if (radius == 0)
        return MI_EPTZ_ERR_INVALID_PARAMETER_DONUT;

    rs_ratio_x_Q15 = apteptzData->calib_img.rs_ratio_x_Q15;
    rs_ratio_y_Q15 = apteptzData->calib_img.rs_ratio_y_Q15;
    phi_scale = (pi * 0.5f) / radius;
    EPTZ_INFO("out_height_tile = %d\n", out_height_tile);
    EPTZ_INFO("out_width_tile = %d\n", out_width_tile);

    table_xc = apteptzData->out_table.ulxc;
    table_yc = apteptzData->out_table.ulyc;
    rot = (float)apteptzData->para.out_rot * (pi * DEG2RAD_HALF);
    cos_rot_Q15 = FloatoQ15(cosine_sll(rot));
    sin_rot_Q15 = FloatoQ15(sine_sll(rot));
    start = apteptzData->out_tile.flip_mode == 3;

    if (out_height_tile <= 0)
        return MI_EPTZ_ERR_NONE;
    theta_begin = (float)theta_start * DEG2RAD_HALF * pi;
    if (out_width_tile <= 0)
        return MI_EPTZ_ERR_NONE;
    theta_step = ((float)theta_end * DEG2RAD_HALF * pi - theta_begin) / (float)table_width;
    r_step = (float)(r_outside - r_inside) / (float)table_height;
    r_begin = (float)r_inside;
    xc = (float)table_xc;
    yc = (float)table_yc;

    index = 0;
    y = start;
    for (j = 0; j < out_height_tile; j++)
    {
        if (y >= table_height)
            y = table_height;
        dy = y - (int)table_yc;
        x = start;
        for (i = 0; i < out_width_tile; i++)
        {
            Q15 rx_Q15, ry_Q15;
            float theta, r, phi, cos_phi, sin_phi, z;
            float cos_theta, sin_theta;

            if (x >= table_width)
                x = table_width;
            dx = x - (int)table_xc;
            rx_Q15 = Q15_sub(dx * cos_rot_Q15, dy * sin_rot_Q15);
            ry_Q15 = Q15_add(dx * sin_rot_Q15, dy * cos_rot_Q15);
            theta = theta_begin + (Q15toFloat(rx_Q15) + xc) * theta_step;
            r = r_begin + (Q15toFloat(ry_Q15) + yc) * r_step;
            phi = phi_scale * r;
            cos_theta = cosine_sll(theta) * r;
            sin_theta = sine_sll(theta) * r;
            sin_phi = sine_sll(phi);
            cos_phi = cosine_sll(phi);
            if (sin_phi != 0)
                z = (r * cos_phi) / sin_phi;
            else
                z = cos_phi * __builtin_inff() * r + DONUT_EPS;
            if (z == 0)
                z = DONUT_EPS;
            pc_Q15.x = FloatoQ15(cos_theta);
            pc_Q15.y = FloatoQ15(sin_theta);
            pc_Q15.z = FloatoQ15(z);
            eptz_spherical2plane(&pc_Q15, -nD1_Q15, &mc_Q15, apteptzData->para.tconfig_para.calib_type);
            world2cam_table(&apteptzData->world2cam_data, xc_Q15, yc_Q15, &mc_Q15, &xy_Q15,
                            apteptzData->para.tconfig_para.calib_type);
            mapx_Q15[index + i] = Q15_mul(xy_Q15.x, rs_ratio_x_Q15);
            mapy_Q15[index + i] = Q15_mul(xy_Q15.y, rs_ratio_y_Q15);
            x += tile_size;
        }
        index += out_width_tile;
        y += tile_size_h;
    }

    return MI_EPTZ_ERR_NONE;
}

int donut_process(int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptzData)
{
    return donut_calculate(r_inside, r_outside, theta_start, theta_end, apteptzData);
}

int donut_map_gen(eptz_data *apteptzData)
{
    return donut_calculate(apteptzData->para.r_inside, apteptzData->para.r_outside, apteptzData->para.theta_start,
                           apteptzData->para.theta_end, apteptzData);
}
