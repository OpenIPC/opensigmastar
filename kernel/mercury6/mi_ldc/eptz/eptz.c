#include "eptz.h"
#include "debug.h"
#include "math-sll.h"


static int eptz_pixel_size_set(eptz_data *apteptzData, mi_eptz_config_param *ptconfig)
{
    world2cam *ptw2c = &apteptzData->world2cam_data;
    int zoom_lens = ptconfig->calib_type == EPTZ_CALIB_ZOOM_LENS;
    LDCpoly *ptpoly = zoom_lens ? ptw2c->ppoly[0] : &ptw2c->ldc_poly;
    int poly_num = zoom_lens ? ptw2c->poly_num : 1;
    int i;

    if (ptconfig->pixel_size > 0)
    {
        ptw2c->pixel_size = (float)ptconfig->pixel_size * 0.01f;
        if (!world2cam_pixel_size_is_valid(ptw2c))
            return MI_EPTZ_ERR_PIXEL_SIZE;
    }
    else if (ptconfig->pixel_size == 0 || zoom_lens)
    {
        ptw2c->pixel_size = ptpoly->rd180 * 1000.0f / ptpoly->radius;
    }
    else
    {
        ptw2c->pixel_size = 0;
    }

    for (i = 0; i < poly_num; i++)
    {
        if (zoom_lens)
            ptpoly = ptw2c->ppoly[i];
        if (world2cam_pixel_size_is_valid(ptw2c))
            ptpoly->rd180_Q15 = FloatoQ15(ptpoly->rd180 * 1000.0f / ptw2c->pixel_size);
        else
            ptpoly->rd180_Q15 = ptpoly->radius_Q15;
    }
    if (zoom_lens)
        ptw2c->ldc_poly = *ptw2c->ppoly[0];

    return MI_EPTZ_ERR_NONE;
}

static void zl_tmp_map_generation(eptz_data *apteptzData)
{
    float pi = apteptzData->para.pi;
    int table_width = apteptzData->out_table.ulwidth;
    int table_height = apteptzData->out_table.ulheight;
    int table_xc = apteptzData->out_table.ulxc;
    int table_yc = apteptzData->out_table.ulyc;
    int tile_size = apteptzData->out_tile.tile_size;
    int tile_size_h = apteptzData->out_tile.tile_size_h;
    int out_width_tile = apteptzData->out_tile.out_width_tile;
    int out_height_tile = apteptzData->out_tile.out_height_tile;
    float rot = (float)apteptzData->out_tile.out_rot * pi * DEG2RAD_HALF;
    Q15 cos_rot_Q15 = FloatoQ15(cosine_sll(rot));
    Q15 sin_rot_Q15 = FloatoQ15(sine_sll(rot));
    int i, j, x, y, dx, dy;
    int index = 0;

    y = 0;
    for (j = 0; j < out_height_tile; j++)
    {
        if (y >= table_height)
            y = table_height;
        dy = y - table_yc;
        x = 0;
        for (i = 0; i < out_width_tile; i++)
        {
            float rx, ry;

            if (x >= table_width)
                x = table_width;
            dx = x - table_xc;
            rx = Q15toFloat(Q15_sub(dx * cos_rot_Q15, dy * sin_rot_Q15));
            ry = Q15toFloat(Q15_add(dx * sin_rot_Q15, dy * cos_rot_Q15));
            apteptzData->zl_tmp_map_r[index + i] = sqrt_sll(ry * ry + rx * rx);
            apteptzData->zl_tmp_map_phi_Q15[index + i] = FloatoQ15(atan2_sll(ry, rx));
            x += tile_size;
        }
        index += out_width_tile;
        y += tile_size_h;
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

    if (apteptzData->para.tconfig_para.ldc_mode != LDC_MODE_ST_STITCH && apteptzData->para.tconfig_para.ldc_mode != LDC_MODE_MAP2BIN)
    {
        EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x402);
        EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x403);
        if (ptconfig->calib_type == EPTZ_CALIB_ZOOM_LENS && ptconfig->ldc_mode != LDC_MODE_1R)
            return MI_EPTZ_ERR_ZOOM_LENS_INIT;
        apteptzData->world2cam_data.fc = apteptzData->para.fc;
        apteptzData->world2cam_data.ldc_poly.ptchnattr = ptconfig->ptchnattr;
        err_state = world2cam_init(&apteptzData->world2cam_data, apteptzData->pfile_path, in_xc, in_yc, in_fisheye_radius,
                                   in_xc_offset, in_yc_offset, apteptzData->para.tconfig_para.calib_type);
        if (err_state != MI_EPTZ_ERR_NONE)
            return err_state;
        err_state = eptz_pixel_size_set(apteptzData, ptconfig);
        if (err_state != MI_EPTZ_ERR_NONE)
            return err_state;
    }

    apteptzData->src_img.ulwidth = in_width;
    apteptzData->src_img.ulheight = in_height;
    apteptzData->src_img.ulx_start = 0;
    apteptzData->src_img.uly_start = 0;
    x_ratio = (float)ptconfig->x_resize_ratio * 0.01f;
    y_ratio = (float)ptconfig->y_resize_ratio * 0.01f;
    apteptzData->src_img.ulxc = in_width / 2;
    apteptzData->src_img.ulyc = in_height / 2;
    if (apteptzData->para.tconfig_para.calib_type == 2 || apteptzData->para.tconfig_para.ldc_mode == LDC_MODE_MAP2BIN)
    {
        calib_width = in_width;
        calib_height = in_height;
    }
    else
    {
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

int eptz_calculate(int pan, int tilt, int rotate, float zoom, eptz_data *apteptzData)
{
    float fov = apteptzData->para.fov;
    float fc = apteptzData->para.fc;
    float pi = apteptzData->para.pi;
    unsigned int out_rot = apteptzData->out_tile.out_rot;
    int half_width = apteptzData->calib_img.ulwidth >> 1;
    Q15 xc_Q15 = IntoQ15(apteptzData->calib_img.ulxc);
    Q15 yc_Q15 = IntoQ15(apteptzData->calib_img.ulyc);
    int table_width = apteptzData->out_table.ulwidth;
    int table_height = apteptzData->out_table.ulheight;
    int table_xc = apteptzData->out_table.ulxc;
    int table_yc = apteptzData->out_table.ulyc;
    int tile_size_h = apteptzData->out_tile.tile_size_h;
    int out_width_tile = apteptzData->out_tile.out_width_tile;
    int tile_size = apteptzData->out_tile.tile_size;
    Q15 *mapx_Q15 = apteptzData->mapx_Q15;
    Q15 *mapy_Q15 = apteptzData->mapy_Q15;
    int out_height_tile = apteptzData->out_tile.out_height_tile;
    int pixel_size_en = world2cam_pixel_size_is_valid(&apteptzData->world2cam_data);
    float tan_half_fov = tan_sll(fov * 0.5f);
    float apha, beta, gama, rot;
    Q15 cos_apha_Q15, sin_apha_Q15, cos_beta_Q15, sin_beta_Q15;
    Q15 cos_gama_Q15, sin_gama_Q15, cos_rot_Q15, sin_rot_Q15;
    Q15 nD1_Q15;
    Q15 rs_ratio_x_Q15, rs_ratio_y_Q15;
    float focal;
    int i, j, x, y, dx, dy;
    int index;
    pointQ15 sc_Q15, rc1_Q15, rc2_Q15, rc3_Q15, mc_Q15, xy_Q15;

    if (tan_half_fov == 0 || fc == 0 || zoom == 0)
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;

    apha = (float)(-tilt) * DEG2RAD_HALF * pi;
    beta = (float)(-pan) * DEG2RAD_HALF * pi;
    gama = (float)rotate * DEG2RAD_HALF * pi;
    rot = (float)out_rot * pi * DEG2RAD_HALF;
    cos_apha_Q15 = FloatoQ15(cosine_sll(apha));
    sin_apha_Q15 = FloatoQ15(sine_sll(apha));
    cos_beta_Q15 = FloatoQ15(cosine_sll(beta));
    sin_beta_Q15 = FloatoQ15(sine_sll(beta));
    cos_gama_Q15 = FloatoQ15(cosine_sll(gama));
    sin_gama_Q15 = FloatoQ15(sine_sll(gama));
    cos_rot_Q15 = FloatoQ15(cosine_sll(rot));
    sin_rot_Q15 = FloatoQ15(sine_sll(rot));
    nD1_Q15 = IntoQ15(1);
    rs_ratio_x_Q15 = apteptzData->calib_img.rs_ratio_x_Q15;
    if (pixel_size_en)
        focal = apteptzData->world2cam_data.ldc_poly.focal * 1000.0f / apteptzData->world2cam_data.pixel_size;
    else
        focal = (float)half_width / tan_half_fov;
    rs_ratio_y_Q15 = apteptzData->calib_img.rs_ratio_y_Q15;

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
            Q15 rx_Q15, ry_Q15;
            float rx, ry, r;

            if (x >= table_width)
                x = table_width;
            dx = x - table_xc;
            rx_Q15 = Q15_sub(dx * cos_rot_Q15, dy * sin_rot_Q15);
            ry_Q15 = Q15_add(dx * sin_rot_Q15, dy * cos_rot_Q15);
            rx = Q15toFloat(rx_Q15);
            ry = Q15toFloat(ry_Q15);
            r = sqrt_sll(ry * ry + rx * rx);
            eptz_geographic2spherical(FloatoQ15(atan2_sll(ry, rx)),
                                      FloatoQ15(atan2_sll((1.0f / zoom) * r, focal)), &sc_Q15);
            eptz_matrix_Mx_apha(&sc_Q15, cos_apha_Q15, sin_apha_Q15, &rc1_Q15);
            eptz_matrix_My_beta(&rc1_Q15, cos_beta_Q15, sin_beta_Q15, &rc2_Q15);
            eptz_matrix_Mz_gama(&rc2_Q15, cos_gama_Q15, sin_gama_Q15, &rc3_Q15);
            eptz_spherical2plane(&rc3_Q15, nD1_Q15, &mc_Q15, apteptzData->para.tconfig_para.calib_type);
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

int eptz_zoom_lens_calculate(int pan, int tilt, int rotate, float zoom, eptz_data *apteptzData)
{
    world2cam *ptw2c = &apteptzData->world2cam_data;
    zoom_lens_param *ptzl_param = &apteptzData->para.zl_param;
    float pi = apteptzData->para.pi;
    Q15 xc_Q15 = IntoQ15(apteptzData->calib_img.ulxc);
    Q15 yc_Q15 = IntoQ15(apteptzData->calib_img.ulyc);
    Q15 rs_ratio_x_Q15 = apteptzData->calib_img.rs_ratio_x_Q15;
    Q15 rs_ratio_y_Q15 = apteptzData->calib_img.rs_ratio_y_Q15;
    int map_size = apteptzData->out_tile.out_width_tile * apteptzData->out_tile.out_height_tile;
    float apha, beta, gama;
    Q15 cos_apha_Q15, sin_apha_Q15, cos_beta_Q15, sin_beta_Q15, cos_gama_Q15, sin_gama_Q15;
    float focal_h, focal_v, focal;
    float ratio_l, ratio_h;
    LDCpoly *ptpoly_l, *ptpoly_h;
    zoom_lens_step tstep;
    int i;
    pointQ15 sc_Q15, rc1_Q15, rc2_Q15, rc3_Q15, mc_Q15, xy_Q15;

    if (zoom == 0 || ptzl_param->fov_h <= 0 || ptzl_param->fov_h >= 180.0f || ptzl_param->fov_v <= 0 || ptzl_param->fov_v >= 180.0f)
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;

    apha = (float)(-tilt) * DEG2RAD_HALF * pi;
    beta = (float)(-pan) * DEG2RAD_HALF * pi;
    gama = (float)rotate * DEG2RAD_HALF * pi;
    cos_apha_Q15 = FloatoQ15(cosine_sll(apha));
    sin_apha_Q15 = FloatoQ15(sine_sll(apha));
    cos_beta_Q15 = FloatoQ15(cosine_sll(beta));
    sin_beta_Q15 = FloatoQ15(sine_sll(beta));
    cos_gama_Q15 = FloatoQ15(cosine_sll(gama));
    sin_gama_Q15 = FloatoQ15(sine_sll(gama));

    focal_h = (float)(ptw2c->ldc_poly.src_img_width >> 1) / tan_sll((float)((ptzl_param->fov_h * 0.5f) * (double)pi * (1.0 / 180.0)));
    focal_v = (float)(ptw2c->ldc_poly.src_img_height >> 1) / tan_sll((float)((double)pi * (1.0 / 180.0) * (ptzl_param->fov_v * 0.5f)));
    focal = focal_h < focal_v ? focal_h : focal_v;

    tstep.focal = ptw2c->pixel_size * focal * 0.001f;
    if (zoom_lens_step_calculation(tstep.focal, &tstep.step_l, &tstep.step_h, ptw2c->poly_num, ptw2c->ppoly))
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    ptpoly_l = ptw2c->ppoly[tstep.step_l];
    ptpoly_h = ptw2c->ppoly[tstep.step_h];
    if (tstep.step_l == tstep.step_h)
    {
        ratio_l = 0.5f;
        ratio_h = 0.5f;
    }
    else
    {
        float inv_focal = 1.0f / tstep.focal;
        float inv_focal_l = 1.0f / ptpoly_l->focal;
        float inv_focal_h = 1.0f / ptpoly_h->focal;

        ratio_l = (inv_focal - inv_focal_h) / (inv_focal_l - inv_focal_h);
        ratio_h = (inv_focal_l - inv_focal) / (inv_focal_l - inv_focal_h);
    }
    tstep.ratio_l_Q15 = FloatoQ15(ratio_l);
    tstep.ratio_h_Q15 = FloatoQ15(ratio_h);
    tstep.inv_ru180 = ratio_h * ptpoly_h->inv_ru180 + ratio_l * ptpoly_l->inv_ru180;
    tstep.rd180_Q15 = FloatoQ15((ratio_h * ptpoly_h->rd180 + ratio_l * ptpoly_l->rd180) * 1000.0f / ptw2c->pixel_size);

    for (i = 0; i < map_size; i++)
    {
        eptz_geographic2spherical(apteptzData->zl_tmp_map_phi_Q15[i],
                                  FloatoQ15(atan2_sll((1.0f / zoom) * apteptzData->zl_tmp_map_r[i], focal)), &sc_Q15);
        eptz_matrix_Mx_apha(&sc_Q15, cos_apha_Q15, sin_apha_Q15, &rc1_Q15);
        eptz_matrix_My_beta(&rc1_Q15, cos_beta_Q15, sin_beta_Q15, &rc2_Q15);
        eptz_matrix_Mz_gama(&rc2_Q15, cos_gama_Q15, sin_gama_Q15, &rc3_Q15);
        eptz_spherical2plane(&rc3_Q15, IntoQ15(1), &mc_Q15, apteptzData->para.tconfig_para.calib_type);
        zl_world2cam_table(ptw2c, xc_Q15, yc_Q15, &mc_Q15, &xy_Q15, &tstep);
        apteptzData->mapx_Q15[i] = Q15_mul(xy_Q15.x, rs_ratio_x_Q15);
        apteptzData->mapy_Q15[i] = Q15_mul(xy_Q15.y, rs_ratio_y_Q15);
    }

    return MI_EPTZ_ERR_NONE;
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
    if (err_state == MI_EPTZ_ERR_NONE && ptconfig->calib_type == EPTZ_CALIB_ZOOM_LENS)
        zl_tmp_map_generation(apteptzData);

    return err_state;
}

int eptz_map_gen(eptz_data *apteptzData)
{
    return eptz_process(apteptzData->para.pan, apteptzData->para.tilt, apteptzData->para.rotate, apteptzData->para.zoom,
                        apteptzData);
}
