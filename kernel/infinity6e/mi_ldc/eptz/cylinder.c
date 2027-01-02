#include "cylinder.h"
#include "math-sll.h"
#include "out_set.h"

int cylinder_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para)
{
    unsigned int grid, grid_h;
    eptz_out_tile *ptout_tile = &apterpData->out_tile;

    if (apterp_para->tconfig_para.ldc_mode != LDC_MODE_CYLINDER)
        return MI_EPTZ_ERR_NOT_INIT_OUT;

    grid = apterp_para->tconfig_para.grid_size;
    grid_h = apterp_para->tconfig_para.grid_size_h;
    out_set_cylinder(apterp_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apterpData->dst_img, &apterpData->out_table);
    ptout_tile->tile_size = grid;
    ptout_tile->tile_size_h = grid_h;
    ptout_tile->out_width_tile = EPTZ_TILE_NUM(apterpData->out_table.ulwidth, grid);
    ptout_tile->out_height_tile = EPTZ_TILE_NUM(apterpData->out_table.ulheight, grid_h);
    ptout_tile->out_width_tile_stride = ((ptout_tile->out_width_tile + 1) >> 1) << 2;

    return MI_EPTZ_ERR_NONE;
}

int cylinder_parameter_set(int view_index, int pan, int tilt, float zoom_h, float zoom_v, float fc, eptz_data *apterpData)
{
    mi_eptz_config_param *ptconfig = &apterpData->para.tconfig_para;
    float zoom_max = ptconfig->zoom_max;
    float zoom_min;

    if (pan > ptconfig->pan_max)
        pan = ptconfig->pan_max;
    if (tilt > ptconfig->tilt_max)
        tilt = ptconfig->tilt_max;
    if (pan < ptconfig->pan_min)
        pan = ptconfig->pan_min;
    if (tilt < ptconfig->tilt_min)
        tilt = ptconfig->tilt_min;
    zoom_min = ptconfig->zoom_min;
    if (!(zoom_h <= zoom_max))
        zoom_h = zoom_max;
    apterpData->para.pan = pan;
    apterpData->para.tilt = tilt;
    apterpData->para.view_index = view_index;
    if (zoom_h <= zoom_min)
        zoom_h = zoom_min;
    if (zoom_v < zoom_max)
        zoom_max = zoom_v;
    apterpData->para.zoom_h = zoom_h * 0.01f;
    if (zoom_min < zoom_max)
        zoom_min = zoom_max;
    if (fc <= 0)
        fc = 1.0f;
    apterpData->para.zoom_v = zoom_min * 0.01f;
    apterpData->para.fc = fc;

    return cylinder_out_init(apterpData, &apterpData->para);
}

int cylinder_calculate(int pan, int tilt, float zoom_h, float zoom_v, eptz_data *apterpData)
{
    float pi = apterpData->para.pi;
    float fc = apterpData->para.fc;
    Q15 xc_Q15 = IntoQ15(apterpData->calib_img.ulxc);
    Q15 yc_Q15 = IntoQ15(apterpData->calib_img.ulyc);
    Q15 half_pi_Q15 = FloatoQ15(pi * 0.5f);
    int table_width, table_height, table_xc, table_yc;
    int tile_size, tile_size_h, out_width_tile, out_height_tile;
    Q15 *mapx_Q15, *mapy_Q15;
    Q15 zoom_h_inv_Q15;
    float apha, beta;
    Q15 cos_apha_Q15, sin_apha_Q15, cos_beta_Q15, sin_beta_Q15;
    Q15 nD1_Q15;
    float height, width;
    Q15 rs_ratio_x_Q15, rs_ratio_y_Q15;
    int i, j, x, y;
    int index;
    pointQ15 sc_Q15, rc_Q15, rc1_Q15, rc2_Q15, mc_Q15, xy_Q15;

    if (zoom_v == 0 || zoom_h == 0)
        return MI_EPTZ_ERR_INVALID_PARAMETER_CYLINDER;
    table_height = apterpData->out_table.ulheight;
    table_width = apterpData->out_table.ulwidth;
    if (fc == 0 || table_width == 0 || table_height == 0)
        return MI_EPTZ_ERR_INVALID_PARAMETER_CYLINDER;

    table_xc = apterpData->out_table.ulxc;
    table_yc = apterpData->out_table.ulyc;
    tile_size = apterpData->out_tile.tile_size;
    tile_size_h = apterpData->out_tile.tile_size_h;
    out_width_tile = apterpData->out_tile.out_width_tile;
    out_height_tile = apterpData->out_tile.out_height_tile;
    mapx_Q15 = apterpData->mapx_Q15;
    mapy_Q15 = apterpData->mapy_Q15;
    zoom_h_inv_Q15 = FloatoQ15(0.5f / zoom_h);
    apha = (float)(-tilt) * DEG2RAD_HALF * pi;
    beta = (float)(-pan) * DEG2RAD_HALF * pi;
    cos_apha_Q15 = FloatoQ15(cosine_sll(apha));
    sin_apha_Q15 = FloatoQ15(sine_sll(apha));
    cos_beta_Q15 = FloatoQ15(cosine_sll(beta));
    sin_beta_Q15 = FloatoQ15(sine_sll(beta));
    nD1_Q15 = IntoQ15(1);
    height = table_height;
    width = table_width;
    rs_ratio_x_Q15 = apterpData->calib_img.rs_ratio_x_Q15;
    rs_ratio_y_Q15 = apterpData->calib_img.rs_ratio_y_Q15;

    index = 0;
    y = 0;
    for (j = 0; j < out_height_tile; j++)
    {
        float fy;

        if (y >= table_height)
            y = table_height;
        fy = (float)(y - table_yc) * (1.0f / (height * zoom_v));
        x = 0;
        for (i = 0; i < out_width_tile; i++)
        {
            Q15 phi_Q15, fy_Q15;

            if (x >= table_width)
                x = table_width;
            phi_Q15 = FloatoQ15((float)(x - table_xc) * (pi / width));
            fy_Q15 = FloatoQ15(fy);
            phi_Q15 = Q15_mul(phi_Q15, zoom_h_inv_Q15);
            eptz_geographic2spherical(phi_Q15, half_pi_Q15 - FloatoQ15(atan2_sll(fy, 1.0f)), &sc_Q15);
            rc_Q15.x = sc_Q15.y;
            rc_Q15.y = sc_Q15.z;
            rc_Q15.z = sc_Q15.x;
            eptz_matrix_Mx_apha(&rc_Q15, cos_apha_Q15, sin_apha_Q15, &rc1_Q15);
            eptz_matrix_My_beta(&rc1_Q15, cos_beta_Q15, sin_beta_Q15, &rc2_Q15);
            eptz_spherical2plane(&rc2_Q15, -nD1_Q15, &mc_Q15, apterpData->para.tconfig_para.calib_type);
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

int cylinder_process(int pan, int tilt, float zoom_h, float zoom_v, eptz_data *apterpData)
{
    return cylinder_calculate(pan, tilt, zoom_h, zoom_v, apterpData);
}

int cylinder_map_gen(eptz_data *apterpData)
{
    return cylinder_calculate(apterpData->para.pan, apterpData->para.tilt, apterpData->para.zoom_h, apterpData->para.zoom_v,
                              apterpData);
}
