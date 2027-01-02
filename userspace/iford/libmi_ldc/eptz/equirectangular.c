#include <stdio.h>
#include <string.h>
#include "equirectangular.h"
#include "debug.h"
#include "eptz.h"
#include "math-sll.h"
#include "out_set.h"
#include "q15.h"
#include "world2cam.h"

int erp_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para)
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
    if (v24 != LDC_MODE_1P_WM)
    {
        return MI_EPTZ_ERR_NOT_INIT_OUT;
    }
    out_set_1P_WM(apterp_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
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

int erp_parameter_set(int view_index, int pan, int tilt, int rot, float zoom_h, float zoom_v, int out_rot, float fc, int distort_intensity, eptz_data *apterpData)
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
    rot = rot < 360 ? rot : 360;
    rot = rot > 0 ? rot : 0;
    zoom_h = zoom_h < (float)zoom_max ? zoom_h : (float)zoom_max;
    zoom_h = zoom_h > (float)zoom_min ? zoom_h : (float)zoom_min;
    zoom_h /= 1e2f;
    zoom_v = zoom_v < (float)zoom_max ? zoom_v : (float)zoom_max;
    zoom_v = zoom_v > (float)zoom_min ? zoom_v : (float)zoom_min;
    zoom_v /= 1e2f;
    out_rot = out_rot < 360 ? out_rot : 360;
    out_rot = out_rot > 0 ? out_rot : 0;
    if (fc < 0.0f || fc == 0.0f)
    {
        fc = 1.0f;
    }
    p_data->para.view_index = view_index;
    p_data->para.pan = pan;
    p_data->para.tilt = tilt;
    p_data->para.rotate = rot;
    p_data->para.zoom_h = zoom_h;
    p_data->para.zoom_v = zoom_v;
    p_data->para.out_rot = out_rot;
    p_data->para.fc = fc;
    p_data->para.distort_intensity = distort_intensity;
    if (DEB_MSG_LEVL & 2048)
    {
        puts("erp_parameter_set");
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("pteptz_para->tconfig_para.in_width = %d\n", p_data->para.tconfig_para.in_width);
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("pteptz_para->tconfig_para.in_height = %d\n", p_data->para.tconfig_para.in_height);
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("pteptz_para->view_index = %d\n", p_data->para.view_index);
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("pteptz_para->pan = %d\n", p_data->para.pan);
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("pteptz_para->tilt = %d\n", p_data->para.tilt);
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("pteptz_para->rotate = %d\n", p_data->para.rotate);
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("pteptz_para->zoom_h = %f\n", (double)p_data->para.zoom_h);
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("pteptz_para->zoom_v = %f\n", (double)p_data->para.zoom_v);
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("pteptz_para->out_rot = %d\n", p_data->para.out_rot);
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("pteptz_para->fc = %f\n", (double)p_data->para.fc);
    }
    ret = erp_out_init(apterpData, &p_data->para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

void erp_coordination_Rto3D(int x, int y, pointQ15 *mc_Q15, mode_const *aptconst)
{
    unsigned int x_diff = 0;
    unsigned int y_diff = 0;
    Q15 q = 0;
    Q15 q2 = 0;
    Q15 pixel2theta_Q15 = 0;
    Q15 pixel2theta_Q15_2 = 0;
    float q_f = 0.0f;
    float q2_f = 0.0f;
    pointQ15 sc_Q15;
    pointQ15 sc_Q15_2;
    pointQ15 rrc_Q15;
    pointQ15 rrc_Q15_2;

    x_diff = x - aptconst->xc;
    y_diff = y - aptconst->yc;
    q = Q15_sub(aptconst->cos_rot_Q15 * x_diff, aptconst->sin_rot_Q15 * y_diff);
    q2 = Q15_add(aptconst->sin_rot_Q15 * x_diff, aptconst->cos_rot_Q15 * y_diff);
    q_f = Q15toFloat(q);
    q2_f = Q15toFloat(q2);
    pixel2theta_Q15_2 = FloatoQ15(aptconst->pixel2theta * q_f);
    pixel2theta_Q15 = FloatoQ15(aptconst->pixel2theta * q2_f);
    pixel2theta_Q15_2 = Q15_mul(pixel2theta_Q15_2, aptconst->zoom_h_inv_Q15);
    pixel2theta_Q15 = Q15_mul(pixel2theta_Q15, aptconst->zoom_v_inv_Q15);
    pixel2theta_Q15 = pixel2theta_Q15 < aptconst->theta_max_Q15 ? pixel2theta_Q15 : aptconst->theta_max_Q15;
    pixel2theta_Q15 = pixel2theta_Q15 >= aptconst->theta_min_Q15 ? pixel2theta_Q15 : aptconst->theta_min_Q15;
    pixel2theta_Q15_2 = pixel2theta_Q15_2 < aptconst->theta_max_Q15 ? pixel2theta_Q15_2 : aptconst->theta_max_Q15;
    pixel2theta_Q15_2 = pixel2theta_Q15_2 >= aptconst->theta_min_Q15 ? pixel2theta_Q15_2 : aptconst->theta_min_Q15;
    pixel2theta_Q15 = aptconst->half_pi_Q15 - pixel2theta_Q15;
    eptz_geographic2spherical(pixel2theta_Q15_2, pixel2theta_Q15, &sc_Q15);
    sc_Q15_2.x = sc_Q15.y;
    sc_Q15_2.y = sc_Q15.z;
    sc_Q15_2.z = sc_Q15.x;
    eptz_matrix_Mx_apha(&sc_Q15_2, aptconst->cos_apha_Q15, aptconst->sin_apha_Q15, &rrc_Q15);
    eptz_matrix_My_beta(&rrc_Q15, aptconst->cos_beta_Q15, aptconst->sin_beta_Q15, &rrc_Q15_2);
    eptz_matrix_Mz_gama(&rrc_Q15_2, aptconst->cos_gama_Q15, aptconst->sin_gama_Q15, &rrc_Q15);
    eptz_spherical2plane(&rrc_Q15, -IntoQ15(1), mc_Q15, aptconst->calib_type);
}

void erp_coordination_3DtoERP(Q15 x_Q15, Q15 y_Q15, Q15 z_Q15, pointQ15 *xy_Q15, mode_const *aptconst)
{
    float angle = 0.0f;
    float len = 0.0f;
    float angle2 = 0.0f;
    float angle_ratio = 0.0f;
    float angle2_ratio = 0.0f;
    float v36 = 0.0f;
    float v40 = 0.0f;
    pointQ15 mc_Q15;
    pointQ15 rc_Q15;

    rc_Q15.x = x_Q15;
    rc_Q15.y = y_Q15;
    rc_Q15.z = z_Q15;
    eptz_spherical2plane(&rc_Q15, -IntoQ15(1), &mc_Q15, aptconst->calib_type);
    eptz_matrix_Mz_gama(&mc_Q15, aptconst->cos_gama_Q15, -aptconst->sin_gama_Q15, &rc_Q15);
    eptz_matrix_My_beta(&rc_Q15, aptconst->cos_beta_Q15, -aptconst->sin_beta_Q15, &mc_Q15);
    eptz_matrix_Mx_apha(&mc_Q15, aptconst->cos_apha_Q15, -aptconst->sin_apha_Q15, &rc_Q15);
    mc_Q15.y = rc_Q15.x;
    mc_Q15.z = rc_Q15.y;
    mc_Q15.x = rc_Q15.z;
    angle = atan2_sll(Q15toFloat(mc_Q15.y), Q15toFloat(mc_Q15.x));
    len = sqrt_sll(Q15toFloat(mc_Q15.y) * Q15toFloat(mc_Q15.y) + Q15toFloat(mc_Q15.x) * Q15toFloat(mc_Q15.x));
    angle2 = atan2_sll(len, Q15toFloat(mc_Q15.z));
    angle2 = Q15toFloat(aptconst->half_pi_Q15) - angle2;
    angle2 = angle2 < Q15toFloat(aptconst->theta_max_Q15) ? angle2 : Q15toFloat(aptconst->theta_max_Q15);
    angle2 = angle2 > Q15toFloat(aptconst->theta_min_Q15) ? angle2 : Q15toFloat(aptconst->theta_min_Q15);
    angle = angle < Q15toFloat(aptconst->theta_max_Q15) ? angle : Q15toFloat(aptconst->theta_max_Q15);
    angle = angle > Q15toFloat(aptconst->theta_min_Q15) ? angle : Q15toFloat(aptconst->theta_min_Q15);
    angle /= Q15toFloat(aptconst->zoom_h_inv_Q15);
    angle2 /= Q15toFloat(aptconst->zoom_v_inv_Q15);
    angle_ratio = angle / aptconst->pixel2theta;
    angle2_ratio = angle2 / aptconst->pixel2theta;
    v36 = Q15toFloat(aptconst->cos_rot_Q15) * angle_ratio + Q15toFloat(aptconst->sin_rot_Q15) * angle2_ratio;
    v40 = -angle_ratio * Q15toFloat(aptconst->sin_rot_Q15) + Q15toFloat(aptconst->cos_rot_Q15) * angle2_ratio;
    angle_ratio = v36 + aptconst->xc;
    angle2_ratio = v40 + aptconst->yc;
    xy_Q15->x = FloatoQ15(angle_ratio);
    xy_Q15->y = FloatoQ15(angle2_ratio);
}

int erp_mode_const_set(mode_const *aptconst, eptz_data *apterpData)
{
    int tilt = 0;
    int pan = 0;
    int rotate = 0;
    unsigned int out_rot = 0;
    float zoom_h = 0.0f;
    float zoom_v = 0.0f;
    float fc = 0.0f;
    float angle = 0.0f;
    float angle2 = 0.0f;
    float angle3 = 0.0f;
    float angle4 = 0.0f;
    float f = 0.0f;
    float f2 = 0.0f;
    float f3 = 0.0f;
    Q15 cos_angle_Q15 = 0;
    Q15 sin_angle_Q15 = 0;
    Q15 cos_angle2_Q15 = 0;
    Q15 sin_angle2_Q15 = 0;
    Q15 cos_angle3_Q15 = 0;
    Q15 sin_angle3_Q15 = 0;
    Q15 cos_angle4_Q15 = 0;
    Q15 sin_angle4_Q15 = 0;
    Q15 f_Q15 = 0;
    Q15 f2_Q15 = 0;
    Q15 f3_Q15 = 0;
    Q15 fov_out_Q15 = 0;
    int fov_out_Q15_mask = 0;

    memset(aptconst, 0, 144);
    tilt = apterpData->para.tilt;
    pan = apterpData->para.pan;
    rotate = apterpData->para.rotate;
    zoom_h = apterpData->para.zoom_h;
    zoom_v = apterpData->para.zoom_v;
    fc = apterpData->para.fc;
    out_rot = apterpData->para.out_rot;
    if (!(EPTZ_ABS(zoom_h) > 0.0f) || !(EPTZ_ABS(zoom_v) > 0.0f) || !(EPTZ_ABS(fc) > 0.0f) || !apterpData->out_table.ulwidth)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_ERP;
    }
    angle = -tilt * 3.1415927f / 1.8e2f;
    angle2 = -pan * 3.1415927f / 1.8e2f;
    angle3 = rotate * 3.1415927f / 1.8e2f;
    angle4 = out_rot * 3.1415927f / 1.8e2f;
    cos_angle_Q15 = FloatoQ15(cosine_sll(angle));
    sin_angle_Q15 = FloatoQ15(sine_sll(angle));
    cos_angle2_Q15 = FloatoQ15(cosine_sll(angle2));
    sin_angle2_Q15 = FloatoQ15(sine_sll(angle2));
    cos_angle3_Q15 = FloatoQ15(cosine_sll(angle3));
    sin_angle3_Q15 = FloatoQ15(sine_sll(angle3));
    cos_angle4_Q15 = FloatoQ15(cosine_sll(angle4));
    sin_angle4_Q15 = FloatoQ15(sine_sll(angle4));
    f = 1.0f / zoom_h;
    f2 = 1.0f / zoom_v;
    f_Q15 = FloatoQ15(f);
    f2_Q15 = FloatoQ15(f2);
    f3 = 1.5707964f;
    f3_Q15 = FloatoQ15(f3);
    fov_out_Q15 = FloatoQ15(apterpData->para.fov_out * f3 / 1.8e2f);
    fov_out_Q15_mask = -fov_out_Q15;
    aptconst->calib_type = apterpData->para.tconfig_para.calib_type;
    aptconst->xc = apterpData->out_table.ulxc;
    aptconst->yc = apterpData->out_table.ulyc;
    aptconst->pixel2theta = 3.1415927f / apterpData->out_table.ulwidth;
    aptconst->cos_apha_Q15 = cos_angle_Q15;
    aptconst->sin_apha_Q15 = sin_angle_Q15;
    aptconst->cos_beta_Q15 = cos_angle2_Q15;
    aptconst->sin_beta_Q15 = sin_angle2_Q15;
    aptconst->cos_gama_Q15 = cos_angle3_Q15;
    aptconst->sin_gama_Q15 = sin_angle3_Q15;
    aptconst->cos_rot_Q15 = cos_angle4_Q15;
    aptconst->sin_rot_Q15 = sin_angle4_Q15;
    aptconst->zoom_h_inv_Q15 = f_Q15;
    aptconst->zoom_v_inv_Q15 = f2_Q15;
    aptconst->theta_max_Q15 = fov_out_Q15;
    aptconst->theta_min_Q15 = fov_out_Q15_mask;
    aptconst->half_pi_Q15 = f3_Q15;
    return MI_EPTZ_ERR_NONE;
}

int erp_calculate(int pan, int tilt, int rot, float zoom_h, float zoom_v, eptz_data *apterpData)
{
    int ret = MI_EPTZ_ERR_NONE;
    float f = 0.0f;
    float f2 = 0.0f;
    float fc = 0.0f;
    float pi = 0.0f;
    float pi_ratio = 0.0f;
    float pi_ratio2 = 0.0f;
    float angle3 = 0.0f;
    int width = 0;
    int height = 0;
    int out_width_tile = 0;
    int out_height_tile = 0;
    unsigned int xc = 0;
    unsigned int yc = 0;
    unsigned int tile_size = 0;
    unsigned int tile_size_h = 0;
    unsigned int out_rot = 0;
    int tile_size_ = 0;
    int tile_size_h_ = 0;
    int j;
    int i;
    int fov_out = 0;
    float angle = 0.0f;
    float angle2 = 0.0f;
    float angle4 = 0.0f;
    Q15 f_Q15 = 0;
    Q15 f2_Q15 = 0;
    Q15 cos_angle_Q15 = 0;
    Q15 sin_angle_Q15 = 0;
    Q15 cos_angle2_Q15 = 0;
    Q15 sin_angle2_Q15 = 0;
    Q15 xc2_Q15 = 0;
    Q15 yc2_Q15 = 0;
    Q15 rs_ratio_x_Q15 = 0;
    Q15 rs_ratio_y_Q15 = 0;
    Q15 pi_ratio_Q15 = 0;
    Q15 fov_out_Q15 = 0;
    int fov_out_Q15_mask = 0;
    Q15 cos_angle3_Q15 = 0;
    Q15 sin_angle3_Q15 = 0;
    Q15 cos_angle4_Q15 = 0;
    Q15 sin_angle4_Q15 = 0;
    int xc2;
    int yc2;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    pointQ15 mc_Q15;
    pointQ15 atpxy_Q15;
    Q15 v228;
    Q15 v232;
    mode_const const2;

    memset(&const2, 0, 144);
    fc = apterpData->para.fc;
    out_rot = apterpData->para.out_rot;
    pi = apterpData->para.pi;
    fov_out = apterpData->para.fov_out;
    pi_ratio = pi / 2.0f;
    xc2 = apterpData->calib_img.ulxc;
    yc2 = apterpData->calib_img.ulyc;
    xc2_Q15 = IntoQ15(xc2);
    yc2_Q15 = IntoQ15(yc2);
    pi_ratio_Q15 = FloatoQ15(pi_ratio);
    fov_out_Q15 = FloatoQ15(fov_out * pi_ratio / 1.8e2f);
    fov_out_Q15_mask = -fov_out_Q15;
    width = apterpData->out_table.ulwidth;
    height = apterpData->out_table.ulheight;
    xc = apterpData->out_table.ulxc;
    yc = apterpData->out_table.ulyc;
    tile_size = apterpData->out_tile.tile_size;
    tile_size_h = apterpData->out_tile.tile_size_h;
    if (!(EPTZ_ABS(zoom_h) > 0.0f) || !(EPTZ_ABS(zoom_v) > 0.0f) || !(EPTZ_ABS(fc) > 0.0f) || !width)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_ERP;
    }
    out_width_tile = apterpData->out_tile.out_width_tile;
    out_height_tile = apterpData->out_tile.out_height_tile;
    mapx_Q15 = apterpData->mapx_Q15;
    mapy_Q15 = apterpData->mapy_Q15;
    f = 1.0f / zoom_h;
    f_Q15 = FloatoQ15(f);
    f2 = 1.0f / zoom_v;
    f2_Q15 = FloatoQ15(f2);
    angle = -tilt * pi / 1.8e2f;
    angle2 = -pan * pi / 1.8e2f;
    angle4 = rot * pi / 1.8e2f;
    angle3 = out_rot * pi / 1.8e2f;
    cos_angle_Q15 = FloatoQ15(cosine_sll(angle));
    sin_angle_Q15 = FloatoQ15(sine_sll(angle));
    cos_angle2_Q15 = FloatoQ15(cosine_sll(angle2));
    sin_angle2_Q15 = FloatoQ15(sine_sll(angle2));
    cos_angle4_Q15 = FloatoQ15(cosine_sll(angle4));
    sin_angle4_Q15 = FloatoQ15(sine_sll(angle4));
    cos_angle3_Q15 = FloatoQ15(cosine_sll(angle3));
    sin_angle3_Q15 = FloatoQ15(sine_sll(angle3));
    rs_ratio_x_Q15 = apterpData->calib_img.rs_ratio_x_Q15;
    rs_ratio_y_Q15 = apterpData->calib_img.rs_ratio_y_Q15;
    pi_ratio2 = pi / width;
    if (DEB_MSG_LEVL & 2048)
    {
        printf("out_height_tile = %d\n", out_height_tile);
    }
    if (DEB_MSG_LEVL & 2048)
    {
        printf("out_width_tile = %d\n", out_width_tile);
    }
    const2.xc = xc;
    const2.yc = yc;
    const2.cos_rot_Q15 = cos_angle3_Q15;
    const2.sin_rot_Q15 = sin_angle3_Q15;
    const2.cos_apha_Q15 = cos_angle_Q15;
    const2.sin_apha_Q15 = sin_angle_Q15;
    const2.cos_beta_Q15 = cos_angle2_Q15;
    const2.sin_beta_Q15 = sin_angle2_Q15;
    const2.cos_gama_Q15 = cos_angle4_Q15;
    const2.sin_gama_Q15 = sin_angle4_Q15;
    const2.zoom_h_inv_Q15 = f_Q15;
    const2.zoom_v_inv_Q15 = f2_Q15;
    const2.pixel2theta = pi_ratio2;
    const2.theta_max_Q15 = fov_out_Q15;
    const2.theta_min_Q15 = fov_out_Q15_mask;
    const2.half_pi_Q15 = pi_ratio_Q15;
    const2.calib_type = apterpData->para.tconfig_para.calib_type;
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
            erp_coordination_Rto3D(tile_size_, tile_size_h_, &mc_Q15, &const2);
            world2cam_table(&apterpData->world2cam_data, xc2_Q15, yc2_Q15, &mc_Q15, &atpxy_Q15, apterpData->para.tconfig_para.calib_type);
            v232 = Q15_mul(atpxy_Q15.x, rs_ratio_x_Q15);
            v228 = Q15_mul(atpxy_Q15.y, rs_ratio_y_Q15);
            mapx_Q15[i * out_width_tile + j] = v232;
            mapy_Q15[i * out_width_tile + j] = v228;
            j++;
            tile_size_ += tile_size;
        }
        i++;
        tile_size_h_ += tile_size_h;
    }
    return ret;
}

int erp_check_point(int x, int y, int w, int h, Q15 xc_Q15, Q15 yc_Q15, eptz_data *apterpData, mode_const *aptconst)
{
    float len = 0.0f;
    float rs_ratio_x_f;
    float rs_ratio_y_f;
    pointQ15 mc_Q15;
    pointQ15 atpxy_Q15;

    erp_coordination_Rto3D(x, y, &mc_Q15, aptconst);
    world2cam_table(&apterpData->world2cam_data, xc_Q15, yc_Q15, &mc_Q15, &atpxy_Q15, apterpData->para.tconfig_para.calib_type);
    len = sqrt_sll((Q15toFloat(atpxy_Q15.x) - (float)(unsigned int)w) * (Q15toFloat(atpxy_Q15.x) - (float)(unsigned int)w) + (Q15toFloat(atpxy_Q15.y) - (float)(unsigned int)h) * (Q15toFloat(atpxy_Q15.y) - (float)(unsigned int)h));
    rs_ratio_x_f = Q15toFloat(Q15_mul(atpxy_Q15.x, apterpData->calib_img.rs_ratio_x_Q15));
    rs_ratio_y_f = Q15toFloat(Q15_mul(atpxy_Q15.y, apterpData->calib_img.rs_ratio_y_Q15));
    if ((float)(int)len > apterpData->world2cam_data.ldc_poly.radius || rs_ratio_x_f < 0.0f || rs_ratio_x_f > (float)apterpData->para.tconfig_para.in_width || rs_ratio_y_f < 0.0f || rs_ratio_y_f > (float)apterpData->para.tconfig_para.in_height)
    {
        return MI_EPTZ_ERR_CHECK_PARA_FAIL;
    }
    return MI_EPTZ_ERR_NONE;
}

int erp_process(int pan, int tilt, int rot, float zoom_h, float zoom_v, eptz_data *apterpData)
{
    int ret = MI_EPTZ_ERR_NONE;

    ret = erp_calculate(pan, tilt, rot, zoom_h, zoom_v, apterpData);
    return ret;
}

int erp_map_gen(eptz_data *apterpData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *p_data = apterpData;

    ret = erp_process(p_data->para.pan, p_data->para.tilt, p_data->para.rotate, p_data->para.zoom_h, p_data->para.zoom_v, p_data);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
