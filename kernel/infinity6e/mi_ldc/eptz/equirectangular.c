#include "equirectangular.h"
#include "debug.h"
#include "math-sll.h"
#include "out_set.h"

int erp_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para)
{
    unsigned int grid, grid_h;
    eptz_out_tile *ptout_tile = &apterpData->out_tile;

    if (apterp_para->tconfig_para.ldc_mode != LDC_MODE_1P_WM)
        return MI_EPTZ_ERR_NOT_INIT_OUT;

    grid = apterp_para->tconfig_para.grid_size;
    grid_h = apterp_para->tconfig_para.grid_size_h;
    out_set_1P_WM(apterp_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apterpData->dst_img, &apterpData->out_table);
    ptout_tile->tile_size = grid;
    ptout_tile->tile_size_h = grid_h;
    ptout_tile->out_width_tile = EPTZ_TILE_NUM(apterpData->out_table.ulwidth, grid);
    ptout_tile->out_height_tile = EPTZ_TILE_NUM(apterpData->out_table.ulheight, grid_h);
    ptout_tile->out_width_tile_stride = ((ptout_tile->out_width_tile + 1) >> 1) << 2;

    return MI_EPTZ_ERR_NONE;
}

int erp_parameter_set(int view_index, int pan, int tilt, int rot, float zoom_h, float zoom_v, int out_rot, float fc, int distort_intensity, eptz_data *apterpData)
{
    mi_eptz_para *pteptz_para = &apterpData->para;
    mi_eptz_config_param *ptconfig = &pteptz_para->tconfig_para;
    float zoom_max = ptconfig->zoom_max;
    float zoom_min;

    if (pan > ptconfig->pan_max)
        pan = ptconfig->pan_max;
    if (tilt > ptconfig->tilt_max)
        tilt = ptconfig->tilt_max;
    if (rot > 359)
        rot = 360;
    if (pan < ptconfig->pan_min)
        pan = ptconfig->pan_min;
    if (tilt < ptconfig->tilt_min)
        tilt = ptconfig->tilt_min;
    zoom_min = ptconfig->zoom_min;
    if (!(zoom_h <= zoom_max))
        zoom_h = zoom_max;
    if (zoom_h <= zoom_min)
        zoom_h = zoom_min;
    if (rot < 0)
        rot = 0;
    pteptz_para->view_index = view_index;
    pteptz_para->pan = pan;
    pteptz_para->tilt = tilt;
    pteptz_para->rotate = rot;
    if (zoom_v < zoom_max)
        zoom_max = zoom_v;
    pteptz_para->zoom_h = zoom_h * 0.01f;
    if (zoom_min < zoom_max)
        zoom_min = zoom_max;
    if (out_rot > 359)
        out_rot = 360;
    if (fc <= 0)
        fc = 1.0f;
    if (out_rot < 0)
        out_rot = 0;
    pteptz_para->zoom_v = zoom_min * 0.01f;
    pteptz_para->out_rot = out_rot;
    pteptz_para->fc = fc;
    pteptz_para->distort_intensity = distort_intensity;

    EPTZ_PRINT(DEB_LEVEL_ERP, "erp_parameter_set\n");
    EPTZ_PRINT(DEB_LEVEL_ERP, "pteptz_para->tconfig_para.in_width = %d\n", ptconfig->in_width);
    EPTZ_PRINT(DEB_LEVEL_ERP, "pteptz_para->tconfig_para.in_height = %d\n", ptconfig->in_height);
    EPTZ_PRINT(DEB_LEVEL_ERP, "pteptz_para->view_index = %d\n", pteptz_para->view_index);
    EPTZ_PRINT(DEB_LEVEL_ERP, "pteptz_para->pan = %d\n", pteptz_para->pan);
    EPTZ_PRINT(DEB_LEVEL_ERP, "pteptz_para->tilt = %d\n", pteptz_para->tilt);
    EPTZ_PRINT(DEB_LEVEL_ERP, "pteptz_para->rotate = %d\n", pteptz_para->rotate);
    EPTZ_PRINT(DEB_LEVEL_ERP, "pteptz_para->zoom_h = %f\n", pteptz_para->zoom_h);
    EPTZ_PRINT(DEB_LEVEL_ERP, "pteptz_para->zoom_v = %f\n", pteptz_para->zoom_v);
    EPTZ_PRINT(DEB_LEVEL_ERP, "pteptz_para->out_rot = %d\n", pteptz_para->out_rot);
    EPTZ_PRINT(DEB_LEVEL_ERP, "pteptz_para->fc = %f\n", pteptz_para->fc);

    return erp_out_init(apterpData, pteptz_para);
}

int erp_calculate(int pan, int tilt, int rot, float zoom_h, float zoom_v, eptz_data *apterpData)
{
    unsigned int out_rot = apterpData->para.out_rot;
    float pi = apterpData->para.pi;
    float fc = apterpData->para.fc;
    float fov_out = apterpData->para.fov_out;
    Q15 xc_Q15 = IntoQ15(apterpData->calib_img.ulxc);
    Q15 yc_Q15 = IntoQ15(apterpData->calib_img.ulyc);
    float half_pi = pi * 0.5f;
    Q15 half_pi_Q15 = FloatoQ15(half_pi);
    Q15 limit_Q15 = FloatoQ15(half_pi * fov_out * DEG2RAD_HALF);
    int table_width, table_height, table_xc, table_yc;
    int tile_size, tile_size_h, out_width_tile, out_height_tile;
    Q15 *mapx_Q15, *mapy_Q15;
    Q15 zoom_h_inv_Q15, zoom_v_inv_Q15;
    float apha, beta, gama, rot_angle;
    Q15 cos_apha_Q15, sin_apha_Q15, cos_beta_Q15, sin_beta_Q15;
    Q15 cos_gama_Q15, sin_gama_Q15, cos_rot_Q15, sin_rot_Q15;
    Q15 nD1_Q15;
    float width;
    Q15 rs_ratio_x_Q15, rs_ratio_y_Q15;
    int i, j, x, y, dx, dy;
    int index;
    pointQ15 sc_Q15, rc_Q15, rc1_Q15, rc2_Q15, mc_Q15, xy_Q15;

    if (zoom_v == 0 || zoom_h == 0)
        return MI_EPTZ_ERR_INVALID_PARAMETER_ERP;
    table_width = apterpData->out_table.ulwidth;
    if (table_width == 0 || fc == 0)
        return MI_EPTZ_ERR_INVALID_PARAMETER_ERP;

    table_height = apterpData->out_table.ulheight;
    table_xc = apterpData->out_table.ulxc;
    table_yc = apterpData->out_table.ulyc;
    tile_size = apterpData->out_tile.tile_size;
    tile_size_h = apterpData->out_tile.tile_size_h;
    out_width_tile = apterpData->out_tile.out_width_tile;
    out_height_tile = apterpData->out_tile.out_height_tile;
    mapx_Q15 = apterpData->mapx_Q15;
    mapy_Q15 = apterpData->mapy_Q15;
    zoom_h_inv_Q15 = FloatoQ15(1.0f / zoom_h);
    zoom_v_inv_Q15 = FloatoQ15(1.0f / zoom_v);
    apha = (float)(-tilt) * DEG2RAD_HALF * pi;
    beta = (float)(-pan) * DEG2RAD_HALF * pi;
    gama = (float)rot * DEG2RAD_HALF * pi;
    rot_angle = (float)out_rot * pi * DEG2RAD_HALF;
    cos_apha_Q15 = FloatoQ15(cosine_sll(apha));
    sin_apha_Q15 = FloatoQ15(sine_sll(apha));
    cos_beta_Q15 = FloatoQ15(cosine_sll(beta));
    sin_beta_Q15 = FloatoQ15(sine_sll(beta));
    cos_gama_Q15 = FloatoQ15(cosine_sll(gama));
    sin_gama_Q15 = FloatoQ15(sine_sll(gama));
    cos_rot_Q15 = FloatoQ15(cosine_sll(rot_angle));
    sin_rot_Q15 = FloatoQ15(sine_sll(rot_angle));
    nD1_Q15 = IntoQ15(1);
    width = table_width;
    rs_ratio_x_Q15 = apterpData->calib_img.rs_ratio_x_Q15;
    rs_ratio_y_Q15 = apterpData->calib_img.rs_ratio_y_Q15;
    EPTZ_PRINT(DEB_LEVEL_ERP, "out_height_tile = %d\n", out_height_tile);
    EPTZ_PRINT(DEB_LEVEL_ERP, "out_width_tile = %d\n", out_width_tile);

    index = 0;
    y = 0;
    for (j = 0; j < out_height_tile; j++)
    {
        if (y >= table_height)
            y = table_height;
        dy = y - table_yc;
        x = 0;
        for (i = 0; i < out_width_tile; i++)
        {
            Q15 rx_Q15, ry_Q15, phi_Q15, theta_Q15;

            if (x >= table_width)
                x = table_width;
            dx = x - table_xc;
            rx_Q15 = Q15_sub(dx * cos_rot_Q15, dy * sin_rot_Q15);
            ry_Q15 = Q15_add(dx * sin_rot_Q15, dy * cos_rot_Q15);
            rx_Q15 = FloatoQ15((pi / width) * Q15toFloat(rx_Q15));
            ry_Q15 = FloatoQ15((pi / width) * Q15toFloat(ry_Q15));
            phi_Q15 = Q15_mul(rx_Q15, zoom_h_inv_Q15);
            theta_Q15 = Q15_mul(ry_Q15, zoom_v_inv_Q15);
            if (phi_Q15 >= limit_Q15)
                phi_Q15 = limit_Q15;
            if (theta_Q15 >= limit_Q15)
                theta_Q15 = limit_Q15;
            if (phi_Q15 < -limit_Q15)
                phi_Q15 = -limit_Q15;
            if (theta_Q15 < -limit_Q15)
                theta_Q15 = -limit_Q15;
            eptz_geographic2spherical(phi_Q15, half_pi_Q15 - theta_Q15, &sc_Q15);
            rc_Q15.x = sc_Q15.y;
            rc_Q15.y = sc_Q15.z;
            rc_Q15.z = sc_Q15.x;
            eptz_matrix_Mx_apha(&rc_Q15, cos_apha_Q15, sin_apha_Q15, &rc1_Q15);
            eptz_matrix_My_beta(&rc1_Q15, cos_beta_Q15, sin_beta_Q15, &rc2_Q15);
            eptz_matrix_Mz_gama(&rc2_Q15, cos_gama_Q15, sin_gama_Q15, &rc1_Q15);
            eptz_spherical2plane(&rc1_Q15, -nD1_Q15, &mc_Q15, apterpData->para.tconfig_para.calib_type);
            world2cam_table(&apterpData->world2cam_data, xc_Q15, yc_Q15, &mc_Q15, &xy_Q15,
                            apterpData->para.tconfig_para.calib_type);
            mapx_Q15[index + i] = Q15_mul(xy_Q15.x, rs_ratio_x_Q15);
            mapy_Q15[index + i] = Q15_mul(xy_Q15.y, rs_ratio_y_Q15);
            x += tile_size;
        }
        index += out_width_tile;
        y += tile_size_h;
    }

    return MI_EPTZ_ERR_NONE;
}

int erp_process(int pan, int tilt, int rot, float zoom_h, float zoom_v, eptz_data *apterpData)
{
    return erp_calculate(pan, tilt, rot, zoom_h, zoom_v, apterpData);
}

int erp_map_gen(eptz_data *apterpData)
{
    return erp_calculate(apterpData->para.pan, apterpData->para.tilt, apterpData->para.rotate, apterpData->para.zoom_h,
                         apterpData->para.zoom_v, apterpData);
}
