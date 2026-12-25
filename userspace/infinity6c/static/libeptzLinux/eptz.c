#include <string.h>
#include "eptz.h"
#include "debug.h"
#include "math-sll.h"


void zl_tmp_map_generation(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    float pi = apteptzData->para.pi;
    int out_width = apteptzData->out_table.ulwidth;
    int out_height = apteptzData->out_table.ulheight;
    int out_xc = apteptzData->out_table.ulxc;
    int out_yc = apteptzData->out_table.ulyc;
    int tile_size = apteptzData->out_tile.tile_size;
    int tile_size_h = apteptzData->out_tile.tile_size_h;
    int out_width_tile = apteptzData->out_tile.out_width_tile;
    int out_height_tile = apteptzData->out_tile.out_height_tile;
    unsigned int out_rot = apteptzData->out_tile.out_rot;
    float *map_r = apteptzData->zl_tmp_map_r;
    Q15 *map_phi_Q15 = apteptzData->zl_tmp_map_phi_Q15;
    float outrot_angle = out_rot * (pi * DEG2RAD_HALF);
    Q15 cos_outrot_Q15 = FloatoQ15(cosine_sll(outrot_angle));
    Q15 sin_outrot_Q15 = FloatoQ15(sine_sll(outrot_angle));
    int i, j, i_out, j_out, x_temp, y_temp;
    Q15 x_Q15, y_Q15;
    float x, y;

    for (j = 0; j < out_height_tile; j++)
    {
        j_out = j * tile_size_h;
        j_out = (j_out >= out_height) ? out_height : j_out;
        y_temp = j_out - out_yc;
        for (i = 0; i < out_width_tile; i++)
        {
            i_out = i * tile_size;
            i_out = (i_out >= out_width) ? out_width : i_out;
            x_temp = i_out - out_xc;
            x_Q15 = Q15_sub(x_temp * cos_outrot_Q15, y_temp * sin_outrot_Q15);
            y_Q15 = Q15_add(x_temp * sin_outrot_Q15, y_temp * cos_outrot_Q15);
            x = Q15toFloat(x_Q15);
            y = Q15toFloat(y_Q15);
            map_r[j * out_width_tile + i] = sqrt_sll(x * x + y * y);
            map_phi_Q15[j * out_width_tile + i] = FloatoQ15(atan2_sll(y, x));
        }
    }
}

int eptz_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    mi_eptz_config_param *ptconfig = &apteptz_para->tconfig_para;
    int pan_min = ptconfig->pan_min;
    int pan_max = ptconfig->pan_max;
    int tilt_min = ptconfig->tilt_min;
    int tilt_max = ptconfig->tilt_max;
    int zoom_min = ptconfig->zoom_min;
    int zoom_max = ptconfig->zoom_max;
    int rotate_min = ptconfig->rotate_min;
    int rotate_max = ptconfig->rotate_max;
    int radius_min = ptconfig->radius_min;
    int radius_max = ptconfig->radius_max;
    int in_width = ptconfig->in_width;
    int in_height = ptconfig->in_height;
    int in_xc = ptconfig->in_xc;
    int in_yc = ptconfig->in_yc;
    int in_xc_offset = ptconfig->in_xc_offset;
    int in_yc_offset = ptconfig->in_yc_offset;
    int in_fisheye_radius = ptconfig->in_fisheye_radius;
    int fov_out_1p = ptconfig->fov_out_1p;
    int pan, tilt, rotate, out_rot;
    float zoom;
    float x_ratio, y_ratio;
    int calib_width, calib_height;
    world2cam *ptw2c = &apteptzData->world2cam_data;
    LDCpoly *ptpoly;
    int poly_num;
    int i;
    int err_state;

    apteptzData->bin_status = BIN_DONE;
    EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x401);

    file_path_init(apteptzData->pfile_path, apteptz_para);
    if (ptconfig->ldc_mode == LDC_MODE_ST_STITCH)
    {
        if (apteptzData->pstitch_region == NULL)
            return MI_EPTZ_ERR_INVALID_PARAMETER_STITCH;
        file_stitch_init(apteptzData->pfile_path, apteptz_para, apteptzData->pstitch_region);
    }

    pan = apteptz_para->pan;
    if (pan > pan_max)
        pan = pan_max;
    if (pan < pan_min)
        pan = pan_min;
    tilt = apteptz_para->tilt;
    if (tilt > tilt_max)
        tilt = tilt_max;
    if (tilt < tilt_min)
        tilt = tilt_min;
    rotate = apteptz_para->rotate;
    if (rotate > rotate_max)
        rotate = rotate_max;
    if (rotate < rotate_min)
        rotate = rotate_min;
    zoom = zoom_max;
    if (apteptz_para->zoom < zoom)
        zoom = apteptz_para->zoom;
    if (zoom < (float)zoom_min)
        zoom = zoom_min;

    apteptzData->project_mode = RECTILINEAR;
    apteptz_para->pan = pan;
    apteptz_para->tilt = tilt;
    apteptz_para->rotate = rotate;
    apteptz_para->zoom = zoom;
    apteptz_para->r_inside = radius_min;
    out_rot = apteptz_para->out_rot;
    if (out_rot > 359)
        out_rot = 360;
    apteptz_para->out_rot = out_rot;
    apteptz_para->r_outside = radius_max;

    apteptzData->para.pan = pan;
    apteptzData->para.tilt = tilt;
    apteptzData->para.rotate = rotate;
    apteptzData->para.zoom = zoom * 0.01f;
    apteptzData->para.pi = 3.1415927f;
    apteptzData->para.fc = 1.0f;
    apteptzData->para.fov = 2.0943952f;
    apteptzData->para.r_inside = radius_min;
    apteptzData->para.r_outside = radius_max;
    memcpy(&apteptzData->para.tconfig_para, ptconfig, sizeof(mi_eptz_config_param));
    if (fov_out_1p == 0)
        apteptzData->para.fov_out = 180;
    else
        apteptzData->para.fov_out = fov_out_1p;

    if (apteptzData->para.tconfig_para.ldc_mode != LDC_MODE_ST_STITCH)
    {
        EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x402);
        EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x403);
        if (apteptzData->para.tconfig_para.calib_type == EPTZ_CALIB_ZOOM_LENS && apteptzData->para.tconfig_para.ldc_mode != LDC_MODE_1R)
            return MI_EPTZ_ERR_ZOOM_LENS_INIT;
        apteptzData->world2cam_data.fc = apteptzData->para.fc;
        apteptzData->world2cam_data.ldc_poly.ptchnattr = ptconfig->ptchnattr;
        err_state = world2cam_init(&apteptzData->world2cam_data, apteptzData->pfile_path, in_xc, in_yc, in_fisheye_radius,
                                   in_xc_offset, in_yc_offset, apteptzData->para.tconfig_para.calib_type);
        if (err_state != MI_EPTZ_ERR_NONE)
            return err_state;
    }

    if (ptconfig->pixel_size != 0)
    {
        ptw2c->pixel_size = (float)ptconfig->pixel_size * 0.01f;
        if (!EPTZ_PIXEL_SIZE_VALID(ptw2c->pixel_size))
            return MI_EPTZ_ERR_PIXEL_SIZE;
        ptpoly = (apteptzData->para.tconfig_para.calib_type == EPTZ_CALIB_ZOOM_LENS) ? ptw2c->ppoly[0] : &ptw2c->ldc_poly;
    }
    else
    {
        ptpoly = (apteptzData->para.tconfig_para.calib_type == EPTZ_CALIB_ZOOM_LENS) ? ptw2c->ppoly[0] : &ptw2c->ldc_poly;
        ptw2c->pixel_size = ptpoly->rd180 * 1000.0f / ptpoly->radius;
    }
    poly_num = (apteptzData->para.tconfig_para.calib_type == EPTZ_CALIB_ZOOM_LENS) ? ptw2c->poly_num : 1;
    for (i = 0; i < poly_num; i++)
    {
        if (EPTZ_PIXEL_SIZE_VALID(ptw2c->pixel_size))
            ptpoly[i].rd180_Q15 = FloatoQ15(ptpoly[i].rd180 * 1000.0f / ptw2c->pixel_size);
        else
            ptpoly[i].rd180_Q15 = ptpoly[i].radius_Q15;
    }

    apteptzData->src_img.ulwidth = in_width;
    apteptzData->src_img.ulheight = in_height;
    apteptzData->src_img.ulx_start = 0;
    apteptzData->src_img.uly_start = 0;
    x_ratio = (float)ptconfig->x_resize_ratio * 0.01f;
    y_ratio = (float)ptconfig->y_resize_ratio * 0.01f;
    apteptzData->src_img.ulxc = in_width / 2;
    apteptzData->src_img.ulyc = in_height / 2;
    if (apteptzData->para.tconfig_para.calib_type == 2)
    {
        calib_width = in_width;
        calib_height = in_height;
    }
    else
    {
        if (apteptzData->para.tconfig_para.calib_type == EPTZ_CALIB_ZOOM_LENS)
            memcpy(&ptw2c->ldc_poly, ptw2c->ppoly[0], sizeof(LDCpoly));
        calib_width = apteptzData->world2cam_data.ldc_poly.src_img_width;
        calib_height = apteptzData->world2cam_data.ldc_poly.src_img_height;
        x_ratio = x_ratio * ((float)apteptzData->src_img.ulwidth / (float)calib_width);
        y_ratio = y_ratio * ((float)apteptzData->src_img.ulheight / (float)calib_height);
    }
    apteptzData->calib_img.ulwidth = calib_width;
    apteptzData->calib_img.ulheight = calib_height;
    apteptzData->calib_img.rs_ratio_x_Q15 = FloatoQ15(x_ratio);
    apteptzData->calib_img.rs_ratio_y_Q15 = FloatoQ15(y_ratio);
    apteptzData->calib_img.ulxc = apteptzData->world2cam_data.ldc_poly.src_img_xc;
    apteptzData->calib_img.ulyc = apteptzData->world2cam_data.ldc_poly.src_img_yc;

    EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x404);
    err_state = eptz_dst_init(apteptzData, apteptz_para);
    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;
    if (apteptzData->para.tconfig_para.calib_type == EPTZ_CALIB_ZOOM_LENS)
        zl_tmp_map_generation(apteptzData, apteptz_para);

    EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x405);
    ldc_split_init(&apteptzData->ldc_splitData, apteptzData);
    EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x406);

    return time_log_init(apteptzData->ptime_log);
}

void eptz_geographic2spherical(Q15 phi_Q15, Q15 theta_Q15, pointQ15 *sc_Q15)
{
    float phi = Q15toFloat(phi_Q15);
    float theta = Q15toFloat(theta_Q15);
    Q15 cos_phi_Q15 = FloatoQ15(cosine_sll(phi));
    Q15 sin_phi_Q15 = FloatoQ15(sine_sll(phi));
    Q15 cos_theta_Q15 = FloatoQ15(cosine_sll(theta));
    Q15 sin_theta_Q15 = FloatoQ15(sine_sll(theta));

    sc_Q15->x = Q15_mul(sin_theta_Q15, cos_phi_Q15);
    sc_Q15->y = Q15_mul(sin_theta_Q15, sin_phi_Q15);
    sc_Q15->z = cos_theta_Q15;
}

void eptz_matrix_Mx_apha(pointQ15 *sc_Q15, Q15 cos_apha_Q15, Q15 sin_apha_Q15, pointQ15 *rrc_Q15)
{
    rrc_Q15->x = sc_Q15->x;
    rrc_Q15->y = Q15_add(Q15_mul(cos_apha_Q15, sc_Q15->y), Q15_mul(sin_apha_Q15, sc_Q15->z));
    rrc_Q15->z = Q15_sub(Q15_mul(cos_apha_Q15, sc_Q15->z), Q15_mul(sin_apha_Q15, sc_Q15->y));
}

void eptz_matrix_My_beta(pointQ15 *rc_Q15, Q15 cos_beta_Q15, Q15 sin_beta_Q15, pointQ15 *rrc_Q15)
{
    rrc_Q15->x = Q15_sub(Q15_mul(cos_beta_Q15, rc_Q15->x), Q15_mul(sin_beta_Q15, rc_Q15->z));
    rrc_Q15->y = rc_Q15->y;
    rrc_Q15->z = Q15_add(Q15_mul(sin_beta_Q15, rc_Q15->x), Q15_mul(cos_beta_Q15, rc_Q15->z));
}

void eptz_matrix_Mz_gama(pointQ15 *rc_Q15, Q15 cos_gama_Q15, Q15 sin_gama_Q15, pointQ15 *rrc_Q15)
{
    rrc_Q15->x = Q15_add(Q15_mul(cos_gama_Q15, rc_Q15->x), Q15_mul(sin_gama_Q15, rc_Q15->y));
    rrc_Q15->y = Q15_sub(Q15_mul(cos_gama_Q15, rc_Q15->y), Q15_mul(sin_gama_Q15, rc_Q15->x));
    rrc_Q15->z = rc_Q15->z;
}

void eptz_spherical2plane(pointQ15 *rc_Q15, Q15 nD1_Q15, pointQ15 *mc_Q15, int calib_type)
{
    Q15 x_Q15 = rc_Q15->x;
    Q15 y_Q15 = rc_Q15->y;
    Q15 z_Q15 = rc_Q15->z;
    Q15 depth_Q15;
    int sign;

    if (calib_type == 2)
    {
        mc_Q15->x = x_Q15;
        mc_Q15->y = y_Q15;
        mc_Q15->z = z_Q15;
        return;
    }

    depth_Q15 = -z_Q15;
    if (z_Q15 > 0)
    {
        sign = -1;
    }
    else
    {
        sign = 1;
        if (z_Q15 == 0)
            depth_Q15 = FloatoQ15(3.0517578e-05f);
    }

    mc_Q15->x = sign * Q15_div(x_Q15, depth_Q15);
    mc_Q15->y = sign * Q15_div(y_Q15, depth_Q15);
    mc_Q15->z = IntoQ15(sign);
}

int eptz_calculate(int alpan, int altilt, int alrotate, float afzoom, eptz_data *apteptzData)
{
    int eptz_state = MI_EPTZ_ERR_NONE;
    float zoom_inv;
    float fov = apteptzData->para.fov;
    float fov_half;
    float tan_fov_half;
    float tan_fov_half_inv;
    float pi = apteptzData->para.pi;
    unsigned int out_rot = apteptzData->out_tile.out_rot;
    unsigned int width = apteptzData->calib_img.ulwidth;
    int width_half;
    int src_xc = apteptzData->calib_img.ulxc;
    int src_yc = apteptzData->calib_img.ulyc;
    Q15 src_xc_Q15 = IntoQ15(src_xc);
    Q15 src_yc_Q15 = IntoQ15(src_yc);
    int out_width = apteptzData->out_table.ulwidth;
    int out_height = apteptzData->out_table.ulheight;
    int out_xc = apteptzData->out_table.ulxc;
    int out_yc = apteptzData->out_table.ulyc;
    int tile_size = apteptzData->out_tile.tile_size;
    int tile_size_h = apteptzData->out_tile.tile_size_h;
    int out_width_tile = apteptzData->out_tile.out_width_tile;
    int out_height_tile = apteptzData->out_tile.out_height_tile;
    Q15 *mapx_Q15 = apteptzData->mapx_Q15;
    Q15 *mapy_Q15 = apteptzData->mapy_Q15;
    world2cam *ptworld2cam = &apteptzData->world2cam_data;
    int i, j, i_out, j_out, x_temp, y_temp;
    float apha_angle, beta_angle, gama_angle, outrot_angle;
    Q15 cos_apha_Q15, sin_apha_Q15, cos_beta_Q15, sin_beta_Q15;
    Q15 cos_gama_Q15, sin_gama_Q15, cos_outrot_Q15, sin_outrot_Q15;
    Q15 nD1_Q15;
    Q15 resize_ratio_x_Q15, resize_ratio_y_Q15;
    Q15 x_Q15, y_Q15, phi_Q15, theta_Q15;
    float x, y, r, z;
    pointQ15 sc_Q15, rc_Q15, rrc_Q15, rrrc_Q15, mc_Q15, fisheye_xy_Q15;

    if (afzoom == 0)
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;

    zoom_inv = 1.0f / afzoom;
    apha_angle = -altilt * DEG2RAD_HALF * pi;
    beta_angle = -alpan * DEG2RAD_HALF * pi;
    gama_angle = alrotate * DEG2RAD_HALF * pi;
    outrot_angle = out_rot * (pi * DEG2RAD_HALF);
    cos_apha_Q15 = FloatoQ15(cosine_sll(apha_angle));
    sin_apha_Q15 = FloatoQ15(sine_sll(apha_angle));
    cos_beta_Q15 = FloatoQ15(cosine_sll(beta_angle));
    sin_beta_Q15 = FloatoQ15(sine_sll(beta_angle));
    cos_gama_Q15 = FloatoQ15(cosine_sll(gama_angle));
    sin_gama_Q15 = FloatoQ15(sine_sll(gama_angle));
    cos_outrot_Q15 = FloatoQ15(cosine_sll(outrot_angle));
    sin_outrot_Q15 = FloatoQ15(sine_sll(outrot_angle));
    nD1_Q15 = IntoQ15(1);
    if (EPTZ_PIXEL_SIZE_VALID(ptworld2cam->pixel_size))
    {
        z = ptworld2cam->ldc_poly.focal * 1000.0f / ptworld2cam->pixel_size;
    }
    else
    {
        fov_half = fov * 0.5f;
        tan_fov_half = tan_sll(fov_half);
        tan_fov_half_inv = 1.0f / tan_fov_half;
        width_half = width >> 1;
        z = width_half * tan_fov_half_inv;
    }
    resize_ratio_x_Q15 = apteptzData->calib_img.rs_ratio_x_Q15;
    resize_ratio_y_Q15 = apteptzData->calib_img.rs_ratio_y_Q15;

    for (j = 0; j < out_height_tile; j++)
    {
        j_out = j * tile_size_h;
        j_out = (j_out >= out_height) ? out_height : j_out;
        y_temp = j_out - out_yc;
        for (i = 0; i < out_width_tile; i++)
        {
            i_out = i * tile_size;
            i_out = (i_out >= out_width) ? out_width : i_out;
            x_temp = i_out - out_xc;
            x_Q15 = Q15_sub(x_temp * cos_outrot_Q15, y_temp * sin_outrot_Q15);
            y_Q15 = Q15_add(x_temp * sin_outrot_Q15, y_temp * cos_outrot_Q15);
            x = Q15toFloat(x_Q15);
            y = Q15toFloat(y_Q15);
            r = sqrt_sll(x * x + y * y);
            phi_Q15 = FloatoQ15(atan2_sll(y, x));
            theta_Q15 = FloatoQ15(atan2_sll(zoom_inv * r, z));
            eptz_geographic2spherical(phi_Q15, theta_Q15, &sc_Q15);
            eptz_matrix_Mx_apha(&sc_Q15, cos_apha_Q15, sin_apha_Q15, &rc_Q15);
            eptz_matrix_My_beta(&rc_Q15, cos_beta_Q15, sin_beta_Q15, &rrc_Q15);
            eptz_matrix_Mz_gama(&rrc_Q15, cos_gama_Q15, sin_gama_Q15, &rrrc_Q15);
            eptz_spherical2plane(&rrrc_Q15, nD1_Q15, &mc_Q15, apteptzData->para.tconfig_para.calib_type);
            world2cam_table(ptworld2cam, src_xc_Q15, src_yc_Q15, &mc_Q15, &fisheye_xy_Q15, apteptzData->para.tconfig_para.calib_type);
            mapx_Q15[j * out_width_tile + i] = Q15_mul(fisheye_xy_Q15.x, resize_ratio_x_Q15);
            mapy_Q15[j * out_width_tile + i] = Q15_mul(fisheye_xy_Q15.y, resize_ratio_y_Q15);
        }
    }

    return eptz_state;
}

int zoom_lens_step_calculation(float focal, int *step_l, int *step_h, int poly_num, LDCpoly **ppoly)
{
    LDCpoly *ptpoly_first = ppoly[0];
    LDCpoly *ptpoly_last = ppoly[poly_num - 1];
    int i;

    for (i = 0; i < poly_num; i++)
    {
        if (i + 1 < poly_num && ppoly[i]->focal >= ppoly[i + 1]->focal)
            return 1;
        if (i + 1 < poly_num && focal >= ppoly[i]->focal && focal < ppoly[i + 1]->focal)
        {
            *step_l = i;
            *step_h = i + 1;
            return 0;
        }
        if (focal < ptpoly_first->focal)
        {
            *step_l = 0;
            *step_h = 0;
            return 0;
        }
        if (focal >= ptpoly_last->focal)
        {
            *step_l = poly_num - 1;
            *step_h = poly_num - 1;
            return 0;
        }
    }

    return 1;
}

int eptz_zoom_lens_calculate(int alpan, int altilt, int alrotate, float afzoom, eptz_data *apteptzData)
{
    int eptz_state = MI_EPTZ_ERR_NONE;
    float zoom_inv;
    float pi = apteptzData->para.pi;
    int src_xc = apteptzData->calib_img.ulxc;
    int src_yc = apteptzData->calib_img.ulyc;
    float *map_r = apteptzData->zl_tmp_map_r;
    Q15 *map_phi_Q15 = apteptzData->zl_tmp_map_phi_Q15;
    Q15 src_xc_Q15 = IntoQ15(src_xc);
    Q15 src_yc_Q15 = IntoQ15(src_yc);
    int out_width_tile = apteptzData->out_tile.out_width_tile;
    int out_height_tile = apteptzData->out_tile.out_height_tile;
    Q15 *mapx_Q15 = apteptzData->mapx_Q15;
    Q15 *mapy_Q15 = apteptzData->mapy_Q15;
    world2cam *ptworld2cam = &apteptzData->world2cam_data;
    zoom_lens_param *ptzl_param = &apteptzData->para.zl_param;
    LDCpoly *ptpoly_l, *ptpoly_h;
    zoom_lens_step tstep;
    int i, j;
    float apha_angle, beta_angle, gama_angle;
    Q15 cos_apha_Q15, sin_apha_Q15, cos_beta_Q15, sin_beta_Q15, cos_gama_Q15, sin_gama_Q15;
    Q15 nD1_Q15;
    Q15 resize_ratio_x_Q15, resize_ratio_y_Q15;
    Q15 theta_Q15;
    float z_h, z_v, z;
    float focal, ratio_l, ratio_h, rd180;
    float focal_inv, focal_l_inv, focal_h_inv;
    pointQ15 sc_Q15, rc_Q15, rrc_Q15, rrrc_Q15, mc_Q15, fisheye_xy_Q15;

    if (afzoom == 0)
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;

    zoom_inv = 1.0f / afzoom;
    apha_angle = -altilt * DEG2RAD_HALF * pi;
    beta_angle = -alpan * DEG2RAD_HALF * pi;
    gama_angle = alrotate * DEG2RAD_HALF * pi;
    cos_apha_Q15 = FloatoQ15(cosine_sll(apha_angle));
    sin_apha_Q15 = FloatoQ15(sine_sll(apha_angle));
    cos_beta_Q15 = FloatoQ15(cosine_sll(beta_angle));
    sin_beta_Q15 = FloatoQ15(sine_sll(beta_angle));
    cos_gama_Q15 = FloatoQ15(cosine_sll(gama_angle));
    sin_gama_Q15 = FloatoQ15(sine_sll(gama_angle));
    nD1_Q15 = IntoQ15(1);
    resize_ratio_x_Q15 = apteptzData->calib_img.rs_ratio_x_Q15;
    resize_ratio_y_Q15 = apteptzData->calib_img.rs_ratio_y_Q15;
    z_h = (ptworld2cam->ldc_poly.src_img_width >> 1) / tan_sll(ptzl_param->fov_h * 0.5f * (apteptzData->para.pi / 180.0));
    z_v = (ptworld2cam->ldc_poly.src_img_height >> 1) / tan_sll(ptzl_param->fov_v * 0.5f * (apteptzData->para.pi / 180.0));
    z = (z_h < z_v) ? z_h : z_v;
    focal = z * ptworld2cam->pixel_size * 0.001f;
    if (zoom_lens_step_calculation(focal, &tstep.step_l, &tstep.step_h, ptworld2cam->poly_num, ptworld2cam->ppoly))
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;

    ptpoly_l = ptworld2cam->ppoly[tstep.step_l];
    ptpoly_h = ptworld2cam->ppoly[tstep.step_h];
    if (tstep.step_l == tstep.step_h)
    {
        ratio_l = 0.5f;
        ratio_h = 0.5f;
    }
    else
    {
        focal_inv = 1.0f / focal;
        focal_l_inv = 1.0f / ptpoly_l->focal;
        focal_h_inv = 1.0f / ptpoly_h->focal;
        ratio_l = (focal_inv - focal_h_inv) / (focal_l_inv - focal_h_inv);
        ratio_h = (focal_l_inv - focal_inv) / (focal_l_inv - focal_h_inv);
    }
    tstep.focal = focal;
    rd180 = ratio_l * ptpoly_l->rd180 + ratio_h * ptpoly_h->rd180;
    tstep.inv_ru180 = ratio_l * ptpoly_l->inv_ru180 + ratio_h * ptpoly_h->inv_ru180;
    tstep.ratio_l_Q15 = FloatoQ15(ratio_l);
    tstep.ratio_h_Q15 = FloatoQ15(ratio_h);
    tstep.rd180_Q15 = FloatoQ15(rd180 * 1000.0f / ptworld2cam->pixel_size);

    for (j = 0; j < out_height_tile; j++)
    {
        for (i = 0; i < out_width_tile; i++)
        {
            theta_Q15 = FloatoQ15(atan2_sll(zoom_inv * map_r[j * out_width_tile + i], z));
            eptz_geographic2spherical(map_phi_Q15[j * out_width_tile + i], theta_Q15, &sc_Q15);
            eptz_matrix_Mx_apha(&sc_Q15, cos_apha_Q15, sin_apha_Q15, &rc_Q15);
            eptz_matrix_My_beta(&rc_Q15, cos_beta_Q15, sin_beta_Q15, &rrc_Q15);
            eptz_matrix_Mz_gama(&rrc_Q15, cos_gama_Q15, sin_gama_Q15, &rrrc_Q15);
            eptz_spherical2plane(&rrrc_Q15, nD1_Q15, &mc_Q15, apteptzData->para.tconfig_para.calib_type);
            zl_world2cam_table(ptworld2cam, src_xc_Q15, src_yc_Q15, &mc_Q15, &fisheye_xy_Q15, tstep);
            mapx_Q15[j * out_width_tile + i] = Q15_mul(fisheye_xy_Q15.x, resize_ratio_x_Q15);
            mapy_Q15[j * out_width_tile + i] = Q15_mul(fisheye_xy_Q15.y, resize_ratio_y_Q15);
        }
    }

    return eptz_state;
}

int eptz_process(int pan, int tilt, int rotate, float zoom, eptz_data *apteptzData)
{
    if (apteptzData->para.tconfig_para.calib_type == EPTZ_CALIB_ZOOM_LENS)
        return eptz_zoom_lens_calculate(pan, tilt, rotate, zoom, apteptzData);

    return eptz_calculate(pan, tilt, rotate, zoom, apteptzData);
}

int eptz_parameter_set(int view_index, int pan, int tilt, int rotate, float zoom, int out_rot, int distort_intensity, float fov_h, float fov_v, eptz_data *apteptzData)
{
    mi_eptz_config_param *ptconfig = &apteptzData->para.tconfig_para;
    float zoom_max = ptconfig->zoom_max;
    float zoom_min;
    int err_state;

    if (pan > ptconfig->pan_max)
        pan = ptconfig->pan_max;
    if (tilt > ptconfig->tilt_max)
        tilt = ptconfig->tilt_max;
    if (rotate > ptconfig->rotate_max)
        rotate = ptconfig->rotate_max;
    if (pan < ptconfig->pan_min)
        pan = ptconfig->pan_min;
    if (tilt < ptconfig->tilt_min)
        tilt = ptconfig->tilt_min;
    if (rotate < ptconfig->rotate_min)
        rotate = ptconfig->rotate_min;
    apteptzData->para.pan = pan;
    zoom_min = ptconfig->zoom_min;
    if (zoom <= zoom_max)
        zoom_max = zoom;
    apteptzData->para.tilt = tilt;
    apteptzData->para.rotate = rotate;
    apteptzData->para.view_index = view_index;
    if (zoom_min < zoom_max)
        zoom_min = zoom_max;
    if (out_rot > 359)
        out_rot = 360;
    apteptzData->para.zoom = zoom_min * 0.01f;
    apteptzData->para.out_rot = out_rot;
    apteptzData->para.distort_intensity = distort_intensity;
    apteptzData->para.zl_param.fov_h = fov_h;
    apteptzData->para.zl_param.fov_v = fov_v;

    err_state = eptz_out_init(apteptzData, &apteptzData->para);

    return err_state;
}

int eptz_map_gen(eptz_data *apteptzData)
{
    return eptz_process(apteptzData->para.pan, apteptzData->para.tilt, apteptzData->para.rotate, apteptzData->para.zoom,
                        apteptzData);
}
