#include <math.h>
#include "cosine_lut.h"
#include "rs_correct.h"
#include "out_set.h"

#define DEG2RAD_HALF 0.00555555556f

int RSC_out_init(eptz_data *aptrscData, mi_eptz_para *aptrsc_para)
{
    int err_state = MI_EPTZ_ERR_NONE;
    eptz_out_tile *ptrsc_out = &aptrscData->out_tile;
    eptz_image_data *ptdst_img = &aptrscData->dst_img;
    eptz_image_data *ptout_table = &aptrscData->out_table;
    int out_table_width;
    int out_table_height;
    int out_width_align;
    int out_height_align;
    int tile_size = aptrsc_para->ptconfig_para->grid_size;
    int avaliable_bit = -tile_size;

    out_set_RSC(aptrsc_para, &ptrsc_out->flip_mode, ptdst_img, ptout_table);
    out_table_width = ptout_table->ulwidth;
    out_table_height = ptout_table->ulheight;
    ptrsc_out->tile_size = tile_size;
    out_width_align = (out_table_width + (tile_size - 1)) & avaliable_bit;
    out_height_align = (out_table_height + (tile_size - 1)) & avaliable_bit;
    ptrsc_out->out_width_tile = (out_width_align + ptrsc_out->tile_size) / ptrsc_out->tile_size;
    ptrsc_out->out_height_tile = (out_height_align + ptrsc_out->tile_size) / ptrsc_out->tile_size;
    ptrsc_out->out_width_tile_stride = ((ptrsc_out->out_width_tile + 1) >> 1) << 2;

    return err_state;
}

int RSC_parameter_set(int view_index, float zoom, float cx, float cy, eptz_data *aptrscpData)
{
    int error_state;
    mi_eptz_para *ptrsc_para = &aptrscpData->para;
    int zoom_max = ptrsc_para->ptconfig_para->zoom_max;
    int zoom_min = ptrsc_para->ptconfig_para->zoom_min;
    int pan = 0;
    int tilt = 0;
    int rotate = 0;
    int out_rot = 0;

    zoom = (zoom >= zoom_max) ? zoom_max : zoom;
    zoom = (zoom <= zoom_min) ? zoom_min : zoom;
    zoom = zoom / 100.0f;
    ptrsc_para->view_index = view_index;
    ptrsc_para->pan = pan;
    ptrsc_para->tilt = tilt;
    ptrsc_para->rotate = rotate;
    ptrsc_para->zoom = zoom;
    ptrsc_para->out_rot = out_rot;
    ptrsc_para->cx = cx;
    ptrsc_para->cy = cy;
    error_state = RSC_out_init(aptrscpData, ptrsc_para);

    return error_state;
}

int RSC_calculate(float afzoom, float afcx, float afcy, eptz_data *aptrsc_data)
{
    int eptz_state = MI_EPTZ_ERR_NONE;
    int altilt = 0;
    int alpan = 0;
    int alrotate = 0;
    float zoom_inv;
    float fov;
    float fov_half;
    float tan_fov_half;
    float tan_fov_half_inv;
    float fc;
    float fc_inv;
    float pi;
    float cx;
    float cy;
    float fx, fy, fr;
    unsigned int width;
    unsigned int width_half;
    unsigned int src_xc;
    unsigned int src_yc;
    int out_width;
    int out_height;
    int out_width_tile;
    int out_height_tile;
    unsigned int out_xc;
    unsigned int out_yc;
    unsigned int tile_size;
    int i, j;
    int i_out, j_out;
    int x_temp, y_temp;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    float apha_angle, beta_angle, gama_angle;
    Q15 tan_fov_half_inv_Q15;
    Q15 fc_inv_Q15;
    Q15 zoom_inv_Q15;
    Q15 apha_angle_Q15, beta_angle_Q15, gama_angle_Q15;
    Q15 cos_apha_Q15, sin_apha_Q15;
    Q15 cos_beta_Q15, sin_beta_Q15;
    Q15 cos_gama_Q15, sin_gama_Q15;
    Q15 x_Q15, y_Q15;
    Q15 phi_Q15;
    Q15 r_Q15;
    Q15 z_Q15;
    Q15 theta_Q15;
    Q15 nD1_Q15;
    Q15 src_xc_Q15;
    Q15 src_yc_Q15;
    Q15 resize_ratio_x_Q15;
    Q15 resize_ratio_y_Q15;
    pointQ15 sc_Q15;
    pointQ15 rc_Q15;
    pointQ15 rrc_Q15;
    pointQ15 mc_Q15;
    pointQ15 fisheye_xy_Q15;
    pointQ15 src_resize_xy_Q15;
    sine_handle *ptsine_handle;
    atan2_handle *ptatan2_handle;

    ptsine_handle = &aptrsc_data->sineHandle;
    ptatan2_handle = &aptrsc_data->atan2Handle;
    fov = aptrsc_data->para.fov;
    fc = aptrsc_data->para.fc;
    pi = aptrsc_data->para.pi;
    cx = aptrsc_data->para.cx;
    cy = aptrsc_data->para.cy;
    width = aptrsc_data->calib_img.ulwidth;
    src_xc = aptrsc_data->calib_img.ulxc;
    src_yc = aptrsc_data->calib_img.ulyc;
    src_xc_Q15 = IntoQ15(src_xc);
    src_yc_Q15 = IntoQ15(src_yc);
    out_width = aptrsc_data->out_table.ulwidth;
    out_height = aptrsc_data->out_table.ulheight;
    out_xc = aptrsc_data->out_table.ulxc;
    out_yc = aptrsc_data->out_table.ulyc;
    tile_size = aptrsc_data->out_tile.tile_size;
    out_width_tile = aptrsc_data->out_tile.out_width_tile;
    out_height_tile = aptrsc_data->out_tile.out_height_tile;
    mapx_Q15 = aptrsc_data->mapx_Q15;
    mapy_Q15 = aptrsc_data->mapy_Q15;
    width_half = width >> 1;
    fov_half = fov * 0.5f;
    tan_fov_half = tanf(fov_half);
    if (afzoom == 0 || fc == 0 || tan_fov_half == 0)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    tan_fov_half_inv = 1.0f / tan_fov_half;
    tan_fov_half_inv_Q15 = FloatoQ15(tan_fov_half_inv);
    fc_inv = -1.0f / fc;
    fc_inv_Q15 = FloatoQ15(fc_inv);
    zoom_inv = 1.0f / afzoom;
    zoom_inv_Q15 = FloatoQ15(zoom_inv);
    apha_angle = -altilt * DEG2RAD_HALF * pi;
    beta_angle = -alpan * DEG2RAD_HALF * pi;
    gama_angle = alrotate * DEG2RAD_HALF * pi;
    apha_angle_Q15 = FloatoQ15(apha_angle);
    beta_angle_Q15 = FloatoQ15(beta_angle);
    gama_angle_Q15 = FloatoQ15(gama_angle);
    cos_apha_Q15 = cosine_LUT(ptsine_handle, apha_angle_Q15);
    sin_apha_Q15 = sine_LUT(ptsine_handle, apha_angle_Q15);
    cos_beta_Q15 = cosine_LUT(ptsine_handle, beta_angle_Q15);
    sin_beta_Q15 = sine_LUT(ptsine_handle, beta_angle_Q15);
    cos_gama_Q15 = cosine_LUT(ptsine_handle, gama_angle_Q15);
    sin_gama_Q15 = sine_LUT(ptsine_handle, gama_angle_Q15);
    nD1_Q15 = -IntoQ15(1);
    z_Q15 = width_half * tan_fov_half_inv_Q15;
    resize_ratio_x_Q15 = aptrsc_data->calib_img.rs_ratio_x_Q15;
    resize_ratio_y_Q15 = aptrsc_data->calib_img.rs_ratio_y_Q15;
    for (j = 0; j < out_height_tile; j++)
    {
        j_out = j * tile_size;
        j_out = (j_out >= out_height - 1) ? out_height - 1 : j_out;
        for (i = 0; i < out_width_tile; i++)
        {
            i_out = i * tile_size;
            i_out = (i_out >= out_width - 1) ? out_width - 1 : i_out;
            x_temp = i_out - out_xc;
            y_temp = j_out - out_yc;
            fx = x_temp + y_temp * cx;
            fy = y_temp + x_temp * cy;
            x_Q15 = FloatoQ15(fx);
            y_Q15 = FloatoQ15(fy);
            fr = sqrtf(fx * fx + fy * fy);
            phi_Q15 = atan2_LUT(ptatan2_handle, y_Q15, x_Q15);
            r_Q15 = fr * zoom_inv_Q15;
            theta_Q15 = atan2_LUT(ptatan2_handle, r_Q15, z_Q15);
            eptz_geographic2spherical(ptsine_handle, phi_Q15, theta_Q15, &sc_Q15);
            eptz_matrix_Mx_apha(&sc_Q15, cos_apha_Q15, sin_apha_Q15, &rc_Q15);
            eptz_matrix_My_beta(&rc_Q15, cos_beta_Q15, sin_beta_Q15, &rrc_Q15);
            eptz_matrix_Mz_gama(&rrc_Q15, cos_gama_Q15, sin_gama_Q15, &rc_Q15);
            eptz_spherical2plane(&rc_Q15, fc_inv_Q15, nD1_Q15, &mc_Q15);
            world2cam_table(&aptrsc_data->world2cam_data, ptsine_handle, ptatan2_handle, src_xc_Q15, src_yc_Q15, &mc_Q15, &fisheye_xy_Q15);
            src_resize_xy_Q15.x = Q15_mul(fisheye_xy_Q15.x, resize_ratio_x_Q15);
            src_resize_xy_Q15.y = Q15_mul(fisheye_xy_Q15.y, resize_ratio_y_Q15);
            mapx_Q15[j * out_width_tile + i] = src_resize_xy_Q15.x;
            mapy_Q15[j * out_width_tile + i] = src_resize_xy_Q15.y;
        }
    }

    return eptz_state;
}

int RSC_process(float afzoom, float afcx, float afcy, eptz_data *apterpData)
{
    int rsc_state;

    rsc_state = RSC_calculate(afzoom, afcx, afcy, apterpData);

    return rsc_state;
}

int RSC_map_gen(eptz_data *aptrscData)
{
    int error_state;
    eptz_data *rscData = aptrscData;

    error_state = RSC_process(rscData->para.zoom, rscData->para.cx, rscData->para.cy, rscData);

    return error_state;
}
