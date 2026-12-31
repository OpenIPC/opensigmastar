#include "cylinder.h"
#include "eptz.h"
#include "math-sll.h"
#include "out_set.h"
#include "q15.h"
#include "world2cam.h"

int cylinder_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_out_tile *out_tile = &apterpData->out_tile;
    eptz_image_data *dst_img = &apterpData->dst_img;
    eptz_image_data *out_table = &apterpData->out_table;
    mi_LDC_MODE v24 = LDC_MODE_4R_CM;
    unsigned int width = 0;
    unsigned int height = 0;
    int grid_size = 0;
    int grid_size_h = 0;
    int grid_size_mask = 0;
    int grid_size_h_mask = 0;
    unsigned int grid_size_sum;
    unsigned int grid_size_h_sum;

    v24 = apterp_para->tconfig_para.ldc_mode;
    grid_size = apterp_para->tconfig_para.grid_size;
    grid_size_h = apterp_para->tconfig_para.grid_size_h;
    grid_size_mask = -grid_size;
    grid_size_h_mask = -grid_size_h;
    if (v24 != LDC_MODE_CYLINDER)
    {
        return MI_EPTZ_ERR_NOT_INIT_OUT;
    }
    out_set_cylinder(apterp_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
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

int cylinder_parameter_set(int view_index, int pan, int tilt, float zoom_h, float zoom_v, float fc, eptz_data *apterpData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *p_data = apterpData;
    int pan_max = p_data->para.tconfig_para.pan_max;
    int pan_min = p_data->para.tconfig_para.pan_min;
    int tilt_max = p_data->para.tconfig_para.tilt_max;
    int tilt_min = p_data->para.tconfig_para.tilt_min;
    int zoom_max = p_data->para.tconfig_para.zoom_max;
    int zoom_min = p_data->para.tconfig_para.zoom_min;

    pan = pan < pan_max ? pan : pan_max;
    pan = pan >= pan_min ? pan : pan_min;
    tilt = tilt < tilt_max ? tilt : tilt_max;
    tilt = tilt >= tilt_min ? tilt : tilt_min;
    zoom_h = zoom_h < (float)zoom_max ? zoom_h : zoom_max;
    zoom_h = zoom_h > (float)zoom_min ? zoom_h : zoom_min;
    zoom_h /= 1e2f;
    zoom_v = zoom_v < (float)zoom_max ? zoom_v : zoom_max;
    zoom_v = zoom_v > (float)zoom_min ? zoom_v : zoom_min;
    zoom_v /= 1e2f;
    if (fc < 0.0f || fc == 0.0f)
    {
        fc = 1.0f;
    }
    p_data->para.view_index = view_index;
    p_data->para.pan = pan;
    p_data->para.tilt = tilt;
    p_data->para.zoom_h = zoom_h;
    p_data->para.zoom_v = zoom_v;
    p_data->para.fc = fc;
    ret = cylinder_out_init(apterpData, &p_data->para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int cylinder_calculate(int pan, int tilt, float zoom_h, float zoom_v, eptz_data *apterpData)
{
    int ret = MI_EPTZ_ERR_NONE;
    float f = 0.0f;
    float fc = 0.0f;
    float pi = 0.0f;
    float pi_ratio = 0.0f;
    float pi_ratio2 = 0.0f;
    float v48 = 0.0f;
    int width = 0;
    int height = 0;
    int out_width_tile = 0;
    int out_height_tile = 0;
    unsigned int xc = 0;
    unsigned int yc = 0;
    unsigned int tile_size = 0;
    unsigned int tile_size_h = 0;
    int tile_size_ = 0;
    int tile_size_h_ = 0;
    int j;
    int i;
    int tile_size__diff = 0;
    int tile_size_h__diff = 0;
    float angle = 0.0f;
    float angle2 = 0.0f;
    float f2 = 0.0f;
    Q15 b = 0;
    Q15 cos_angle_Q15 = 0;
    Q15 sin_angle_Q15 = 0;
    Q15 cos_angle2_Q15 = 0;
    Q15 sin_angle2_Q15 = 0;
    Q15 theta_Q15 = 0;
    Q15 pi_ratio2_Q15 = 0;
    int nD1_Q15 = 0;
    Q15 xc2_Q15 = 0;
    Q15 yc2_Q15 = 0;
    Q15 rs_ratio_x_Q15 = 0;
    Q15 rs_ratio_y_Q15 = 0;
    Q15 pi_ratio_Q15 = 0;
    int xc2;
    int yc2;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    pointQ15 sc_Q15;
    pointQ15 sc_Q15_2;
    pointQ15 rrc_Q15;
    pointQ15 rrc_Q15_2;
    pointQ15 mc_Q15;
    pointQ15 atpxy_Q15;
    Q15 v248;
    Q15 v252;

    fc = apterpData->para.fc;
    pi = apterpData->para.pi;
    pi_ratio = pi / 2.0f;
    xc2 = apterpData->calib_img.ulxc;
    yc2 = apterpData->calib_img.ulyc;
    xc2_Q15 = IntoQ15(xc2);
    yc2_Q15 = IntoQ15(yc2);
    pi_ratio_Q15 = FloatoQ15(pi_ratio);
    width = apterpData->out_table.ulwidth;
    height = apterpData->out_table.ulheight;
    xc = apterpData->out_table.ulxc;
    yc = apterpData->out_table.ulyc;
    tile_size = apterpData->out_tile.tile_size;
    tile_size_h = apterpData->out_tile.tile_size_h;
    if (zoom_h == 0.0f || zoom_v == 0.0f || fc == 0.0f || !width || !height)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_CYLINDER;
    }
    out_width_tile = apterpData->out_tile.out_width_tile;
    out_height_tile = apterpData->out_tile.out_height_tile;
    mapx_Q15 = apterpData->mapx_Q15;
    mapy_Q15 = apterpData->mapy_Q15;
    f = 1.0f / (zoom_h + zoom_h);
    b = FloatoQ15(f);
    angle = -tilt * pi / 1.8e2f;
    angle2 = -pan * pi / 1.8e2f;
    cos_angle_Q15 = FloatoQ15(cosine_sll(angle));
    sin_angle_Q15 = FloatoQ15(sine_sll(angle));
    cos_angle2_Q15 = FloatoQ15(cosine_sll(angle2));
    sin_angle2_Q15 = FloatoQ15(sine_sll(angle2));
    nD1_Q15 = -IntoQ15(1);
    rs_ratio_x_Q15 = apterpData->calib_img.rs_ratio_x_Q15;
    rs_ratio_y_Q15 = apterpData->calib_img.rs_ratio_y_Q15;
    pi_ratio2 = pi / width;
    v48 = 1.0f / (height * zoom_v);
    i = 0;
    tile_size_h_ = 0;
    while (i < out_height_tile)
    {
        tile_size_h_ = tile_size_h_ < height ? tile_size_h_ : height;
        j = 0;
        tile_size_ = 0;
        while (j < out_width_tile)
        {
            tile_size_ = tile_size_ < width ? tile_size_ : width;
            tile_size__diff = tile_size_ - xc;
            tile_size_h__diff = tile_size_h_ - yc;
            pi_ratio2_Q15 = FloatoQ15(tile_size__diff * pi_ratio2);
            f2 = v48 * tile_size_h__diff;
            theta_Q15 = FloatoQ15(f2);
            pi_ratio2_Q15 = Q15_mul(pi_ratio2_Q15, b);
            theta_Q15 = FloatoQ15(atan2_sll(f2, 1.0f));
            theta_Q15 = pi_ratio_Q15 - theta_Q15;
            eptz_geographic2spherical(pi_ratio2_Q15, theta_Q15, &sc_Q15);
            sc_Q15_2.x = sc_Q15.y;
            sc_Q15_2.y = sc_Q15.z;
            sc_Q15_2.z = sc_Q15.x;
            eptz_matrix_Mx_apha(&sc_Q15_2, cos_angle_Q15, sin_angle_Q15, &rrc_Q15);
            eptz_matrix_My_beta(&rrc_Q15, cos_angle2_Q15, sin_angle2_Q15, &rrc_Q15_2);
            eptz_spherical2plane(&rrc_Q15_2, nD1_Q15, &mc_Q15, apterpData->para.tconfig_para.calib_type);
            world2cam_table(&apterpData->world2cam_data, xc2_Q15, yc2_Q15, &mc_Q15, &atpxy_Q15, apterpData->para.tconfig_para.calib_type);
            v252 = Q15_mul(atpxy_Q15.x, rs_ratio_x_Q15);
            v248 = Q15_mul(atpxy_Q15.y, rs_ratio_y_Q15);
            mapx_Q15[i * out_width_tile + j] = v252;
            mapy_Q15[i * out_width_tile + j] = v248;
            j++;
            tile_size_ += tile_size;
        }
        i++;
        tile_size_h_ += tile_size_h;
    }
    return ret;
}

int cylinder_process(int pan, int tilt, float zoom_h, float zoom_v, eptz_data *apterpData)
{
    int ret = MI_EPTZ_ERR_NONE;

    ret = cylinder_calculate(pan, tilt, zoom_h, zoom_v, apterpData);
    return ret;
}

int cylinder_map_gen(eptz_data *apterpData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *p_data = apterpData;

    ret = cylinder_process(p_data->para.pan, p_data->para.tilt, p_data->para.zoom_h, p_data->para.zoom_v, p_data);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
