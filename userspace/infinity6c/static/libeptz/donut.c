#include <math.h>
#include <stdlib.h>
#include "cosine_lut.h"
#include "donut.h"
#include "out_set.h"

#define DEG2RAD_HALF 0.00555555556f

#define DONUT_EPS 0.000030517578125f

int donut_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    int err_state = MI_EPTZ_ERR_NONE;
    eptz_out_tile *pteptz_out = &apteptzData->out_tile;
    eptz_image_data *ptdst_img = &apteptzData->dst_img;
    eptz_image_data *ptout_table = &apteptzData->out_table;
    mi_LDC_MODE ldc_mode = apteptz_para->ptconfig_para->ldc_mode;
    int out_table_width;
    int out_table_height;
    int out_width_align;
    int out_height_align;
    int tile_size = apteptz_para->ptconfig_para->grid_size;
    int avaliable_bit = -tile_size;

    switch (ldc_mode)
    {
    case LDC_MODE_2P_CM:
        out_set_2P_CM(apteptz_para, &pteptz_out->out_rot, &pteptz_out->flip_mode, ptdst_img, ptout_table);
        break;
    case LDC_MODE_2P_DM:
        out_set_2P_DM(apteptz_para, &pteptz_out->out_rot, &pteptz_out->flip_mode, ptdst_img, ptout_table);
        break;
    case LDC_MODE_1P_CM:
    case LDC_MODE_1P_DM:
        out_set_1P_CM(apteptz_para, &pteptz_out->out_rot, &pteptz_out->flip_mode, ptdst_img, ptout_table);
        break;
    default:
        return MI_EPTZ_ERR_NOT_INIT_OUT;
    }
    out_table_width = ptout_table->ulwidth;
    out_table_height = ptout_table->ulheight;
    pteptz_out->tile_size = tile_size;
    out_width_align = (out_table_width + (tile_size - 1)) & avaliable_bit;
    out_height_align = (out_table_height + (tile_size - 1)) & avaliable_bit;
    pteptz_out->out_width_tile = (out_width_align + pteptz_out->tile_size) / pteptz_out->tile_size;
    pteptz_out->out_height_tile = (out_height_align + pteptz_out->tile_size) / pteptz_out->tile_size;
    pteptz_out->out_width_tile_stride = ((pteptz_out->out_width_tile + 1) >> 1) << 2;

    return err_state;
}

int donut_parameter_set(int v_index, int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptzData)
{
    int temp;
    mi_eptz_para *pteptz_para = &apteptzData->para;
    int radius_min = pteptz_para->ptconfig_para->radius_min, radius_max = pteptz_para->ptconfig_para->radius_max;
    mi_LDC_MODE ldc_mode = pteptz_para->ptconfig_para->ldc_mode;
    int error_state;

    pteptz_para->view_index = v_index;
    r_inside = (r_inside < radius_min) ? radius_min : r_inside;
    r_inside = (r_inside >= radius_max) ? radius_max : r_inside;
    r_outside = (r_outside < radius_min) ? radius_min : r_outside;
    r_outside = (r_outside >= radius_max) ? radius_max : r_outside;
    pteptz_para->r_inside = r_inside;
    pteptz_para->r_outside = r_outside;
    if (pteptz_para->r_inside == 0)
    {
        pteptz_para->r_inside = 1;
    }
    if (pteptz_para->r_outside == 0)
    {
        pteptz_para->r_outside = 1;
    }
    pteptz_para->theta_start = theta_start;
    pteptz_para->theta_end = theta_end;
    if (abs(pteptz_para->theta_end - pteptz_para->theta_start) > 360)
    {
        if (pteptz_para->theta_end >= pteptz_para->theta_start)
        {
            pteptz_para->theta_end = pteptz_para->theta_start + 360;
        }
        else
        {
            pteptz_para->theta_end = pteptz_para->theta_start - 360;
        }
    }
    if (ldc_mode == LDC_MODE_2P_CM || ldc_mode == LDC_MODE_1P_CM)
    {
        if (pteptz_para->r_inside < pteptz_para->r_outside)
        {
            temp = pteptz_para->r_inside;
            pteptz_para->r_inside = pteptz_para->r_outside;
            pteptz_para->r_outside = temp;
        }
        if (pteptz_para->theta_start > pteptz_para->theta_end)
        {
            temp = pteptz_para->theta_start;
            pteptz_para->theta_start = pteptz_para->theta_end;
            pteptz_para->theta_end = temp;
        }
    }
    if (ldc_mode == LDC_MODE_2P_DM || ldc_mode == LDC_MODE_1P_DM)
    {
        if (pteptz_para->r_inside > pteptz_para->r_outside)
        {
            temp = pteptz_para->r_inside;
            pteptz_para->r_inside = pteptz_para->r_outside;
            pteptz_para->r_outside = temp;
        }
        if (pteptz_para->theta_start < pteptz_para->theta_end)
        {
            temp = pteptz_para->theta_start;
            pteptz_para->theta_start = pteptz_para->theta_end;
            pteptz_para->theta_end = temp;
        }
    }
    error_state = donut_out_init(apteptzData, pteptz_para);

    return error_state;
}

int donut_calculate(int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptz_data)
{
    int eptz_state = MI_EPTZ_ERR_NONE;
    float fc;
    float fc_inv;
    float pi;
    unsigned int src_xc;
    unsigned int src_yc;
    int out_width;
    int out_height;
    int out_width_tile;
    int out_height_tile;
    unsigned int tile_size;
    int i, j;
    float fi, fj;
    int i_out, j_out;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    Q15 fc_inv_Q15;
    Q15 nD1_Q15;
    Q15 src_xc_Q15;
    Q15 src_yc_Q15;
    Q15 resize_ratio_x_Q15;
    Q15 resize_ratio_y_Q15;
    pointQ15 rc_Q15;
    pointQ15 mc_Q15;
    pointQ15 fisheye_xy_Q15;
    pointQ15 src_resize_xy_Q15;
    int rad_diff;
    float rad_part;
    float b_radian_theta, e_radian_theta;
    float theta_diff, theta_part;
    float rad_value;
    float theta_value;
    float x_value, y_value;
    int output_w_part, output_h_part;
    float ldc_poly_radius, FOV, phi;
    float psph_x, psph_y, psph_z;
    float FOV_div_ldc_poly_radius;
    float sin_phi;
    float cos_phi;
    sine_handle *ptsine_handle;
    atan2_handle *ptatan2_handle;

    ptsine_handle = &apteptz_data->sineHandle;
    ptatan2_handle = &apteptz_data->atan2Handle;
    fc = apteptz_data->para.fc;
    pi = apteptz_data->para.pi;
    src_xc = apteptz_data->calib_img.ulxc;
    src_yc = apteptz_data->calib_img.ulyc;
    src_xc_Q15 = IntoQ15(src_xc);
    src_yc_Q15 = IntoQ15(src_yc);
    out_width = apteptz_data->out_table.ulwidth;
    out_height = apteptz_data->out_table.ulheight;
    tile_size = apteptz_data->out_tile.tile_size;
    out_width_tile = apteptz_data->out_tile.out_width_tile;
    out_height_tile = apteptz_data->out_tile.out_height_tile;
    mapx_Q15 = apteptz_data->mapx_Q15;
    mapy_Q15 = apteptz_data->mapy_Q15;
    fc_inv = -1.0f / fc;
    fc_inv_Q15 = FloatoQ15(fc_inv);
    nD1_Q15 = IntoQ15(1);
    resize_ratio_x_Q15 = apteptz_data->calib_img.rs_ratio_x_Q15;
    resize_ratio_y_Q15 = apteptz_data->calib_img.rs_ratio_y_Q15;
    output_h_part = apteptz_data->out_table.ulheight;
    if (output_h_part == 0)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_DONUT;
    }
    rad_diff = r_outside - r_inside;
    rad_part = (float)rad_diff / output_h_part;
    output_w_part = apteptz_data->out_table.ulwidth;
    if (output_w_part == 0)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_DONUT;
    }
    b_radian_theta = theta_start * DEG2RAD_HALF * pi;
    e_radian_theta = theta_end * DEG2RAD_HALF * pi;
    theta_diff = e_radian_theta - b_radian_theta;
    theta_part = theta_diff / output_w_part;
    ldc_poly_radius = apteptz_data->world2cam_data.ldc_poly.radius;
    if (ldc_poly_radius == 0)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_DONUT;
    }
    FOV = pi * 0.5f;
    FOV_div_ldc_poly_radius = FOV / ldc_poly_radius;
    for (j = 0; j < out_height_tile; j++)
    {
        j_out = j * tile_size;
        j_out = (j_out <= out_height) ? j_out : out_height;
        fj = j_out;
        for (i = 0; i < out_width_tile; i++)
        {
            i_out = i * tile_size;
            i_out = (i_out <= out_width) ? i_out : out_width;
            fi = i_out;
            rad_value = r_inside + fj * rad_part;
            theta_value = b_radian_theta + fi * theta_part;
            x_value = rad_value * cosf(theta_value);
            y_value = rad_value * sinf(theta_value);
            phi = FOV_div_ldc_poly_radius * rad_value;
            sin_phi = sinf(phi);
            cos_phi = cosf(phi);
            psph_x = x_value;
            psph_y = y_value;
            if (sin_phi == 0)
            {
                psph_z = rad_value * cos_phi / sin_phi + DONUT_EPS;
            }
            else
            {
                psph_z = rad_value * cos_phi / sin_phi;
            }
            if (psph_z == 0)
            {
                psph_z = DONUT_EPS;
            }
            rc_Q15.x = FloatoQ15(psph_x);
            rc_Q15.y = FloatoQ15(psph_y);
            rc_Q15.z = FloatoQ15(psph_z);
            eptz_spherical2plane(&rc_Q15, fc_inv_Q15, -nD1_Q15, &mc_Q15);
            world2cam_table(&apteptz_data->world2cam_data, ptsine_handle, ptatan2_handle, src_xc_Q15, src_yc_Q15, &mc_Q15, &fisheye_xy_Q15);
            src_resize_xy_Q15.x = Q15_mul(fisheye_xy_Q15.x, resize_ratio_x_Q15);
            src_resize_xy_Q15.y = Q15_mul(fisheye_xy_Q15.y, resize_ratio_y_Q15);
            mapx_Q15[j * out_width_tile + i] = src_resize_xy_Q15.x;
            mapy_Q15[j * out_width_tile + i] = src_resize_xy_Q15.y;
        }
    }

    return eptz_state;
}

int donut_process(int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptzData)
{
    int eptz_state;

    eptz_state = donut_calculate(r_inside, r_outside, theta_start, theta_end, apteptzData);

    return eptz_state;
}

int donut_map_gen(eptz_data *apteptzData)
{
    int error_state;
    eptz_data *eptzData = apteptzData;

    error_state = donut_process(eptzData->para.r_inside, eptzData->para.r_outside, eptzData->para.theta_start, eptzData->para.theta_end, eptzData);

    return error_state;
}
