#include <math.h>
#include "cosine_lut.h"
#include "equirectangular.h"
#include "out_set.h"

#define DEG2RAD_HALF 0.00555555556f

int erp_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para)
{
    int err_state = MI_EPTZ_ERR_NONE;
    eptz_out_tile *pterp_out = &apterpData->out_tile;
    eptz_image_data *ptdst_img = &apterpData->dst_img;
    eptz_image_data *ptout_table = &apterpData->out_table;
    mi_LDC_MODE ldc_mode = apterp_para->ptconfig_para->ldc_mode;
    int out_table_width;
    int out_table_height;
    int out_width_align;
    int out_height_align;
    int tile_size = apterp_para->ptconfig_para->grid_size;
    int avaliable_bit = -tile_size;

    if (ldc_mode != LDC_MODE_1P_WM)
    {
        return MI_EPTZ_ERR_NOT_INIT_OUT;
    }
    out_set_1P_WM(apterp_para, &pterp_out->out_rot, &pterp_out->flip_mode, ptdst_img, ptout_table);
    out_table_width = ptout_table->ulwidth;
    out_table_height = ptout_table->ulheight;
    pterp_out->tile_size = tile_size;
    out_width_align = (out_table_width + (tile_size - 1)) & avaliable_bit;
    out_height_align = (out_table_height + (tile_size - 1)) & avaliable_bit;
    pterp_out->out_width_tile = (out_width_align + pterp_out->tile_size) / pterp_out->tile_size;
    pterp_out->out_height_tile = (out_height_align + pterp_out->tile_size) / pterp_out->tile_size;
    pterp_out->out_width_tile_stride = ((pterp_out->out_width_tile + 1) >> 1) << 2;

    return err_state;
}

int erp_parameter_set(int view_index, int pan, int tilt, int rot, float zoom_h, float zoom_v, int out_rot, eptz_data *apterpData)
{
    int error_state;
    mi_eptz_para *pterp_para = &apterpData->para;
    int pan_max = pterp_para->ptconfig_para->pan_max;
    int pan_min = pterp_para->ptconfig_para->pan_min;
    int tilt_max = pterp_para->ptconfig_para->tilt_max;
    int tilt_min = pterp_para->ptconfig_para->tilt_min;
    int zoom_max = pterp_para->ptconfig_para->zoom_max;
    int zoom_min = pterp_para->ptconfig_para->zoom_min;

    pan = (pan >= pan_max) ? pan_max : pan;
    pan = (pan <= pan_min) ? pan_min : pan;
    tilt = (tilt >= tilt_max) ? tilt_max : tilt;
    tilt = (tilt <= tilt_min) ? tilt_min : tilt;
    rot = (rot >= 360) ? 360 : rot;
    rot = (rot <= 0) ? 0 : rot;
    zoom_h = (zoom_h >= zoom_max) ? zoom_max : zoom_h;
    zoom_h = (zoom_h <= zoom_min) ? zoom_min : zoom_h;
    zoom_h = zoom_h / 100.0f;
    zoom_v = (zoom_v >= zoom_max) ? zoom_max : zoom_v;
    zoom_v = (zoom_v <= zoom_min) ? zoom_min : zoom_v;
    zoom_v = zoom_v / 100.0f;
    out_rot = (out_rot >= 360) ? 360 : out_rot;
    out_rot = (out_rot <= 0) ? 0 : out_rot;
    pterp_para->view_index = view_index;
    pterp_para->pan = pan;
    pterp_para->tilt = tilt;
    pterp_para->rotate = rot;
    pterp_para->zoom_h = zoom_h;
    pterp_para->zoom_v = zoom_v;
    pterp_para->out_rot = out_rot;
    error_state = erp_out_init(apterpData, pterp_para);

    return error_state;
}

int erp_calculate(int alpan, int altilt, int alrotate, float afzoom_h, float afzoom_v, eptz_data *apterp_data)
{
    int erp_state = MI_EPTZ_ERR_NONE;
    float zoom_h_inv, zoom_v_inv;
    float fc;
    float fc_inv;
    float pi;
    float pi_half;
    float pi_outwidth_div;
    float outrot_angle;
    unsigned int src_xc;
    unsigned int src_yc;
    int out_width;
    int out_height;
    int out_width_tile;
    int out_height_tile;
    unsigned int out_xc;
    unsigned int out_yc;
    unsigned int tile_size;
    unsigned int out_rot;
    int i, j;
    int i_out, j_out;
    int x, y;
    int fov_out;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    float apha_angle, beta_angle, gama_angle;
    Q15 fc_inv_Q15;
    Q15 zoom_h_inv_Q15, zoom_v_inv_Q15;
    Q15 apha_angle_Q15, beta_angle_Q15;
    Q15 cos_apha_Q15, sin_apha_Q15;
    Q15 cos_beta_Q15, sin_beta_Q15;
    Q15 phi_Q15, theta_Q15;
    Q15 nD1_Q15;
    Q15 src_xc_Q15;
    Q15 src_yc_Q15;
    Q15 resize_ratio_x_Q15;
    Q15 resize_ratio_y_Q15;
    Q15 pi_half_Q15;
    Q15 f_pi_half_Q15;
    Q15 n_pi_half_Q15;
    Q15 x_Q15, y_Q15;
    Q15 outrot_angle_Q15;
    Q15 cos_outrot_Q15, sin_outrot_Q15;
    Q15 cos_gama_Q15, sin_gama_Q15;
    Q15 gama_angle_Q15;
    pointQ15 psph_Q15;
    pointQ15 sc_Q15;
    pointQ15 rc_Q15;
    pointQ15 rrc_Q15;
    pointQ15 mc_Q15;
    pointQ15 fisheye_xy_Q15;
    pointQ15 src_resize_xy_Q15;
    sine_handle *ptsine_handle;
    atan2_handle *ptatan2_handle;

    ptsine_handle = &apterp_data->sineHandle;
    ptatan2_handle = &apterp_data->atan2Handle;
    fc = apterp_data->para.fc;
    out_rot = apterp_data->para.out_rot;
    pi = apterp_data->para.pi;
    fov_out = apterp_data->para.fov_out;
    pi_half = pi * 0.5f;
    src_xc = apterp_data->calib_img.ulxc;
    src_yc = apterp_data->calib_img.ulyc;
    src_xc_Q15 = IntoQ15(src_xc);
    src_yc_Q15 = IntoQ15(src_yc);
    pi_half_Q15 = FloatoQ15(pi_half);
    f_pi_half_Q15 = FloatoQ15(fov_out * pi_half * DEG2RAD_HALF);
    n_pi_half_Q15 = -f_pi_half_Q15;
    out_width = apterp_data->out_table.ulwidth;
    out_height = apterp_data->out_table.ulheight;
    out_xc = apterp_data->out_table.ulxc;
    out_yc = apterp_data->out_table.ulyc;
    tile_size = apterp_data->out_tile.tile_size;
    if (afzoom_h == 0 || afzoom_v == 0 || fc == 0 || out_width == 0)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_ERP;
    }
    out_width_tile = apterp_data->out_tile.out_width_tile;
    out_height_tile = apterp_data->out_tile.out_height_tile;
    mapx_Q15 = apterp_data->mapx_Q15;
    mapy_Q15 = apterp_data->mapy_Q15;
    fc_inv = -1.0f / fc;
    fc_inv_Q15 = FloatoQ15(fc_inv);
    zoom_h_inv = 1.0f / afzoom_h;
    zoom_h_inv_Q15 = FloatoQ15(zoom_h_inv);
    zoom_v_inv = 1.0f / afzoom_v;
    zoom_v_inv_Q15 = FloatoQ15(zoom_v_inv);
    apha_angle = -altilt * DEG2RAD_HALF * pi;
    beta_angle = -alpan * DEG2RAD_HALF * pi;
    gama_angle = alrotate * DEG2RAD_HALF * pi;
    outrot_angle = out_rot * (pi * DEG2RAD_HALF);
    apha_angle_Q15 = FloatoQ15(apha_angle);
    beta_angle_Q15 = FloatoQ15(beta_angle);
    gama_angle_Q15 = FloatoQ15(gama_angle);
    cos_apha_Q15 = cosine_LUT(ptsine_handle, apha_angle_Q15);
    sin_apha_Q15 = sine_LUT(ptsine_handle, apha_angle_Q15);
    cos_beta_Q15 = cosine_LUT(ptsine_handle, beta_angle_Q15);
    sin_beta_Q15 = sine_LUT(ptsine_handle, beta_angle_Q15);
    cos_gama_Q15 = cosine_LUT(ptsine_handle, gama_angle_Q15);
    sin_gama_Q15 = sine_LUT(ptsine_handle, gama_angle_Q15);
    outrot_angle_Q15 = FloatoQ15(outrot_angle);
    cos_outrot_Q15 = cosine_LUT(ptsine_handle, outrot_angle_Q15);
    sin_outrot_Q15 = sine_LUT(ptsine_handle, outrot_angle_Q15);
    nD1_Q15 = -IntoQ15(1);
    resize_ratio_x_Q15 = apterp_data->calib_img.rs_ratio_x_Q15;
    resize_ratio_y_Q15 = apterp_data->calib_img.rs_ratio_y_Q15;
    pi_outwidth_div = pi / out_width;
    for (j = 0; j < out_height_tile; j++)
    {
        j_out = j * tile_size;
        j_out = (j_out >= out_height - 1) ? out_height - 1 : j_out;
        for (i = 0; i < out_width_tile; i++)
        {
            i_out = i * tile_size;
            i_out = (i_out >= out_width - 1) ? out_width - 1 : i_out;
            x = i_out - out_xc;
            y = j_out - out_yc;
            x_Q15 = Q15_sub(x * cos_outrot_Q15, y * sin_outrot_Q15);
            y_Q15 = Q15_add(x * sin_outrot_Q15, y * cos_outrot_Q15);
            x = Q15toInt(x_Q15);
            y = Q15toInt(y_Q15);
            phi_Q15 = FloatoQ15(x * pi_outwidth_div);
            theta_Q15 = FloatoQ15(y * pi_outwidth_div);
            phi_Q15 = Q15_mul(phi_Q15, zoom_h_inv_Q15);
            theta_Q15 = Q15_mul(theta_Q15, zoom_v_inv_Q15);
            theta_Q15 = (theta_Q15 >= f_pi_half_Q15) ? f_pi_half_Q15 : theta_Q15;
            theta_Q15 = (theta_Q15 <= n_pi_half_Q15) ? n_pi_half_Q15 : theta_Q15;
            phi_Q15 = (phi_Q15 > f_pi_half_Q15) ? f_pi_half_Q15 : phi_Q15;
            phi_Q15 = (phi_Q15 < n_pi_half_Q15) ? n_pi_half_Q15 : phi_Q15;
            eptz_geographic2spherical(ptsine_handle, phi_Q15, pi_half_Q15 - theta_Q15, &psph_Q15);
            sc_Q15.x = psph_Q15.y;
            sc_Q15.y = psph_Q15.z;
            sc_Q15.z = psph_Q15.x;
            eptz_matrix_Mx_apha(&sc_Q15, cos_apha_Q15, sin_apha_Q15, &rc_Q15);
            eptz_matrix_My_beta(&rc_Q15, cos_beta_Q15, sin_beta_Q15, &rrc_Q15);
            eptz_matrix_Mz_gama(&rrc_Q15, cos_gama_Q15, sin_gama_Q15, &rc_Q15);
            eptz_spherical2plane(&rc_Q15, fc_inv_Q15, nD1_Q15, &mc_Q15);
            world2cam_table(&apterp_data->world2cam_data, ptsine_handle, ptatan2_handle, src_xc_Q15, src_yc_Q15, &mc_Q15, &fisheye_xy_Q15);
            src_resize_xy_Q15.x = Q15_mul(fisheye_xy_Q15.x, resize_ratio_x_Q15);
            src_resize_xy_Q15.y = Q15_mul(fisheye_xy_Q15.y, resize_ratio_y_Q15);
            mapx_Q15[j * out_width_tile + i] = src_resize_xy_Q15.x;
            mapy_Q15[j * out_width_tile + i] = src_resize_xy_Q15.y;
        }
    }

    return erp_state;
}

int erp_process(int alpan, int altilt, int alrot, float afzoom_h, float afzoom_v, eptz_data *apterpData)
{
    int erp_state;

    erp_state = erp_calculate(alpan, altilt, alrot, afzoom_h, afzoom_v, apterpData);

    return erp_state;
}

int erp_map_gen(eptz_data *apterpData)
{
    int error_state;
    eptz_data *erpData = apterpData;

    error_state = erp_process(erpData->para.pan, erpData->para.tilt, erpData->para.rotate, erpData->para.zoom_h, erpData->para.zoom_v, erpData);

    return error_state;
}
