#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "eptz.h"
#include "debug.h"
#include "file.h"
#include "ldc_split.h"
#include "math-sll.h"
#include "q15.h"
#include "time_log.h"
#include "world2cam.h"

mi_TABLE_MODE eptz_table_mode_init(mi_TABLE_MODE table_mode, int grid_size)
{
    int ret = 0;

    if (table_mode != TABLE_MODE_42x32_GRID)
    {
        if (grid_size == 1)
        {
            ret = 1;
        }
        else if (grid_size == 2)
        {
            ret = 2;
        }
        else if (grid_size == 4)
        {
            ret = 3;
        }
        else if (grid_size == 8)
        {
            ret = 4;
        }
        else if (grid_size == 16)
        {
            ret = 5;
        }
        else if (grid_size == 32)
        {
            ret = 6;
        }
        else if (grid_size == 64)
        {
            ret = 7;
        }
    }
    return ret;
}

int eptz_delta_Q15_size_calculate(ldc_split_tile *aptile, int tile_num)
{
    unsigned int ret = 0;
    ldc_split_tile *ile_sum;
    unsigned int delta_size_and = 0;
    int i = 0;

    if (tile_num > 649)
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("[ERR] eptz_delta_Q15_size_calculate: Over max tile number");
        }
        return -1;
    }
    for (i = 0; i < tile_num; i++)
    {
        ile_sum = aptile + i;
        delta_size_and += (ile_sum->delta_size & -4) * 2;
    }
    ret = delta_size_and;
    return ret;
}

int eptz_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    int i;
    int poly_num;
    LDCpoly *ldc_poly;
    mi_eptz_err ret = MI_EPTZ_ERR_NONE;
    int pan_max = apteptz_para->tconfig_para.pan_max;
    int pan_min = apteptz_para->tconfig_para.pan_min;
    int tilt_max = apteptz_para->tconfig_para.tilt_max;
    int tilt_min = apteptz_para->tconfig_para.tilt_min;
    int rotate_max = apteptz_para->tconfig_para.rotate_max;
    int rotate_min = apteptz_para->tconfig_para.rotate_min;
    int zoom_max = apteptz_para->tconfig_para.zoom_max;
    int zoom_min = apteptz_para->tconfig_para.zoom_min;
    int in_width = apteptz_para->tconfig_para.in_width;
    int in_height = apteptz_para->tconfig_para.in_height;
    int radius_max = apteptz_para->tconfig_para.radius_max;
    int radius_min = apteptz_para->tconfig_para.radius_min;
    int in_xc = apteptz_para->tconfig_para.in_xc;
    int in_yc = apteptz_para->tconfig_para.in_yc;
    int in_xc_offset = apteptz_para->tconfig_para.in_xc_offset;
    int in_yc_offset = apteptz_para->tconfig_para.in_yc_offset;
    int in_fisheye_radius = apteptz_para->tconfig_para.in_fisheye_radius;
    int fov_out_1p = apteptz_para->tconfig_para.fov_out_1p;
    LDCpoly **ppoly;
    float x_resize_ratio_ratio;
    float y_resize_ratio_ratio;

    apteptzData->bin_status = BIN_DONE;
    apteptz_para->tconfig_para.table_mode = eptz_table_mode_init(apteptz_para->tconfig_para.table_mode, apteptz_para->tconfig_para.grid_size);
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1025);
    }
    file_path_init(apteptzData->pfile_path, apteptz_para);
    if (apteptz_para->tconfig_para.ldc_mode == LDC_MODE_ST_STITCH)
    {
        file_stitch_init(apteptzData->pfile_path, apteptz_para, apteptzData->pstitch_region);
    }
    apteptzData->project_mode = RECTILINEAR;
    apteptz_para->pan = apteptz_para->pan < pan_max ? apteptz_para->pan : pan_max;
    apteptz_para->pan = apteptz_para->pan >= pan_min ? apteptz_para->pan : pan_min;
    apteptz_para->tilt = apteptz_para->tilt < tilt_max ? apteptz_para->tilt : tilt_max;
    apteptz_para->tilt = apteptz_para->tilt >= tilt_min ? apteptz_para->tilt : tilt_min;
    apteptz_para->rotate = apteptz_para->rotate < rotate_max ? apteptz_para->rotate : rotate_max;
    apteptz_para->rotate = apteptz_para->rotate >= rotate_min ? apteptz_para->rotate : rotate_min;
    apteptz_para->zoom = apteptz_para->zoom < (float)zoom_max ? apteptz_para->zoom : (float)zoom_max;
    apteptz_para->zoom = apteptz_para->zoom > (float)zoom_min ? apteptz_para->zoom : (float)zoom_min;
    apteptz_para->out_rot = apteptz_para->out_rot < 360 ? apteptz_para->out_rot : 360;
    apteptz_para->r_inside = radius_min;
    apteptz_para->r_outside = radius_max;
    apteptzData->para.pan = apteptz_para->pan;
    apteptzData->para.tilt = apteptz_para->tilt;
    apteptzData->para.rotate = apteptz_para->rotate;
    apteptzData->para.zoom = apteptz_para->zoom / 1e2f;
    apteptzData->para.pi = 3.1415927f;
    apteptzData->para.fc = 1.0f;
    apteptzData->para.fov = apteptzData->para.pi * 1.2e2f / 1.8e2f;
    apteptzData->para.r_inside = apteptz_para->r_inside;
    apteptzData->para.r_outside = apteptz_para->r_outside;
    memcpy(apteptzData, apteptz_para, 5880);
    apteptzData->para.fov_out = 180;
    if (fov_out_1p)
    {
        apteptzData->para.fov_out = fov_out_1p;
    }
    if (apteptzData->para.tconfig_para.ldc_mode != LDC_MODE_ST_STITCH && apteptzData->para.tconfig_para.ldc_mode != LDC_MODE_MAP2BIN && apteptzData->para.tconfig_para.ldc_mode != LDC_MODE_RSC && apteptzData->para.tconfig_para.ldc_mode != LDC_MODE_PERSPECTIVE)
    {
        if (DEB_MSG_LEVL & 2)
        {
            printf("[DEBUG] deb_state: %d\n", 1026);
        }
        if (DEB_MSG_LEVL & 2)
        {
            printf("[DEBUG] deb_state: %d\n", 1027);
        }
        if (apteptzData->para.tconfig_para.calib_type == 3 && apteptzData->para.tconfig_para.ldc_mode != LDC_MODE_1R)
        {
            return MI_EPTZ_ERR_ZOOM_LENS_INIT;
        }
        in_fisheye_radius = in_fisheye_radius / (apteptz_para->tconfig_para.x_resize_ratio / 100.0);
        apteptzData->world2cam_data.fc = apteptzData->para.fc;
        apteptzData->world2cam_data.ldc_poly.ptchnattr = apteptz_para->tconfig_para.ptchnattr;
        ret = world2cam_init(&apteptzData->world2cam_data, apteptzData->pfile_path, in_xc, in_yc, in_fisheye_radius, in_xc_offset, in_yc_offset, apteptzData->para.tconfig_para.calib_type);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
    }
    if (apteptz_para->tconfig_para.pixel_size)
    {
        apteptzData->world2cam_data.pixel_size = apteptz_para->tconfig_para.pixel_size / 1e2f;
        if (!((double)apteptzData->world2cam_data.pixel_size < 0.01) && !(apteptzData->world2cam_data.pixel_size > 1e1f))
        {
            goto exit;
        }
        return MI_EPTZ_ERR_PIXEL_SIZE;
    }
    if (apteptzData->para.tconfig_para.calib_type != 3)
    {
        apteptzData->world2cam_data.pixel_size = apteptzData->world2cam_data.ldc_poly.rd180 * 1e3f / apteptzData->world2cam_data.ldc_poly.radius;
    }
    else
    {
        ppoly = apteptzData->world2cam_data.ppoly;
        ldc_poly = *ppoly;
        apteptzData->world2cam_data.pixel_size = ldc_poly->rd180 * 1e3f / ldc_poly->radius;
    }
exit:
    if (apteptzData->para.tconfig_para.calib_type != 3)
    {
        poly_num = 1;
        ldc_poly = &apteptzData->world2cam_data.ldc_poly;
    }
    else
    {
        poly_num = apteptzData->world2cam_data.poly_num;
        ppoly = apteptzData->world2cam_data.ppoly;
        ldc_poly = *ppoly;
    }
    for (i = 0; i < poly_num; i++)
    {
        if ((double)apteptzData->world2cam_data.pixel_size >= 0.01 && apteptzData->world2cam_data.pixel_size <= 1e1f)
        {
            ldc_poly->rd180_Q15 = FloatoQ15(ldc_poly->rd180 * 1e3f / apteptzData->world2cam_data.pixel_size);
        }
        else
        {
            ldc_poly->rd180_Q15 = ldc_poly->radius_Q15;
        }
        ldc_poly++;
    }
    apteptzData->src_img.ulwidth = in_width;
    apteptzData->src_img.ulheight = in_height;
    apteptzData->src_img.ulx_start = 0;
    apteptzData->src_img.uly_start = 0;
    apteptzData->src_img.ulxc = in_width / 2;
    apteptzData->src_img.ulyc = in_height / 2;
    x_resize_ratio_ratio = apteptz_para->tconfig_para.x_resize_ratio / 1e2f;
    y_resize_ratio_ratio = apteptz_para->tconfig_para.y_resize_ratio / 1e2f;
    if (apteptzData->para.tconfig_para.calib_type == 2)
    {
        apteptzData->calib_img.ulwidth = apteptzData->src_img.ulwidth;
        apteptzData->calib_img.ulheight = apteptzData->src_img.ulheight;
    }
    else
    {
        if (apteptzData->para.tconfig_para.calib_type == 3)
        {
            ppoly = apteptzData->world2cam_data.ppoly;
            ldc_poly = *ppoly;
            memcpy(&apteptzData->world2cam_data.ldc_poly, ldc_poly, 264);
        }
        apteptzData->calib_img.ulwidth = apteptzData->world2cam_data.ldc_poly.src_img_width;
        apteptzData->calib_img.ulheight = apteptzData->world2cam_data.ldc_poly.src_img_height;
    }
    apteptzData->calib_img.rs_ratio_x_Q15 = FloatoQ15(x_resize_ratio_ratio);
    apteptzData->calib_img.rs_ratio_y_Q15 = FloatoQ15(y_resize_ratio_ratio);
    apteptzData->calib_img.ulxc = apteptzData->world2cam_data.ldc_poly.src_img_xc == -1 ? (apteptzData->src_img.ulwidth >> 1) + in_xc_offset : apteptzData->world2cam_data.ldc_poly.src_img_xc;
    apteptzData->calib_img.ulyc = apteptzData->world2cam_data.ldc_poly.src_img_yc == -1 ? (apteptzData->src_img.ulheight >> 1) + in_yc_offset : apteptzData->world2cam_data.ldc_poly.src_img_yc;
    apteptzData->calib_img.ulxc = apteptzData->calib_img.ulxc / x_resize_ratio_ratio;
    apteptzData->calib_img.ulyc = apteptzData->calib_img.ulyc / y_resize_ratio_ratio;
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1028);
    }
    ret = eptz_dst_init(apteptzData, apteptz_para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1029);
    }
    ldc_split_init(&apteptzData->ldc_splitData, apteptzData);
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1030);
    }
    ret = time_log_init(apteptzData->ptime_log);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

void eptz_geographic2spherical(Q15 phi_Q15, Q15 theta_Q15, pointQ15 *sc_Q15)
{
    float phi_f = 0.0f;
    float theta_f = 0.0f;
    Q15 cos_phi_f_Q15 = 0;
    Q15 sin_phi_f_Q15 = 0;
    Q15 cos_theta_f_Q15 = 0;
    Q15 sin_theta_f_Q15 = 0;

    phi_f = Q15toFloat(phi_Q15);
    theta_f = Q15toFloat(theta_Q15);
    cos_phi_f_Q15 = FloatoQ15(cosine_sll(phi_f));
    sin_phi_f_Q15 = FloatoQ15(sine_sll(phi_f));
    cos_theta_f_Q15 = FloatoQ15(cosine_sll(theta_f));
    sin_theta_f_Q15 = FloatoQ15(sine_sll(theta_f));
    sc_Q15->x = Q15_mul(sin_theta_f_Q15, cos_phi_f_Q15);
    sc_Q15->y = Q15_mul(sin_theta_f_Q15, sin_phi_f_Q15);
    sc_Q15->z = cos_theta_f_Q15;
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
    int d = 0;
    int z;
    Q15 y;
    Q15 x;

    if (calib_type == 2)
    {
        mc_Q15->x = rc_Q15->x;
        mc_Q15->y = rc_Q15->y;
        mc_Q15->z = rc_Q15->z;
        return;
    }
    x = rc_Q15->x;
    y = rc_Q15->y;
    z = -rc_Q15->z;
    if (z < 0)
    {
        d = -1;
    }
    else
    {
        d = 1;
    }
    if (!z)
    {
        z += FloatoQ15(3.0517578e-5f);
    }
    mc_Q15->x = Q15_div(x, z) * d;
    mc_Q15->y = Q15_div(y, z) * d;
    mc_Q15->z = IntoQ15(d);
}

void eptz_plane(int x, int y, pointQ15 *mc_Q15, float step)
{
    float step_mul;
    float step_mul2;

    step_mul = step * x;
    step_mul2 = step * y;
    mc_Q15->x = FloatoQ15(step_mul);
    mc_Q15->y = FloatoQ15(step_mul2);
    mc_Q15->z = IntoQ15(-1);
}

int zoom_lens_step_calculation(float focal, int *step_l, int *step_h, int poly_num, LDCpoly **ppoly)
{
    int ret = 1;
    int i;
    LDCpoly *v16;
    LDCpoly *v20;
    LDCpoly *v24;
    LDCpoly *v28;

    v16 = *ppoly;
    v20 = ppoly[poly_num - 1];
    for (i = 0; i < poly_num; i++)
    {
        v24 = ppoly[i];
        v28 = ppoly[i + 1];
        if (v24->focal >= v28->focal)
        {
            ret = 1;
            break;
        }
        if (focal >= v24->focal && focal < v28->focal)
        {
            *step_l = i;
            *step_h = i + 1;
            ret = 0;
            break;
        }
        if (focal < v16->focal)
        {
            *step_l = 0;
            *step_h = 0;
            ret = 0;
            break;
        }
        if (focal > v20->focal)
        {
            *step_l = poly_num - 1;
            *step_h = poly_num - 1;
            ret = 0;
            break;
        }
    }
    return ret;
}

int eptz_zoom_lens_calculate(int pan, int tilt, int rotate, float zoom, eptz_data *apteptzData)
{
    zoom_lens_step step;
    int j;
    int i;
    int ret = MI_EPTZ_ERR_NONE;
    int out_width_tile = 0;
    int out_height_tile = 0;
    float src_img_height_shr_ = 0.0f;
    float f;
    float f2;
    int v44;
    int out_width_tile_mul;
    int v52;
    int out_width_tile_mul2;
    int tile_size_;
    int tile_size_h_;
    int out_width_tile_shr_diff;
    int out_width_tile_mul3;
    Q15 xc_Q15 = 0;
    Q15 yc_Q15 = 0;
    Q15 rs_ratio_x_Q15 = 0;
    Q15 rs_ratio_y_Q15 = 0;
    int xc = apteptzData->calib_img.ulxc;
    int yc = apteptzData->calib_img.ulyc;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    LDCpoly *v120;
    LDCpoly *v124;
    LDCpoly **ppoly;
    float len_scale;
    unsigned int tile_size;
    unsigned int tile_size_h;
    unsigned int xc2;
    unsigned int yc2;
    unsigned int tile_size__diff;
    unsigned int tile_size_h__diff;
    int width;
    int height;
    float pixel_size_ratio;
    float fov_h_ratio;
    float fov_v_ratio;
    float src_img_width_shr;
    float src_img_height_shr;
    float pixel_size_mul;
    float v192;
    float v196;
    float v200;
    float v204;
    float v208;
    float v212;
    float rd180_mul;
    int out_width_tile_shr;
    int out_height_tile_shr;
    int out_height_tile_shr_mul;
    float v232;
    pointQ15 mc_Q15;
    pointQ15 atpxy_Q15;
    Q15 v264;
    Q15 v268;
    int step_l;
    int step_h;

    xc_Q15 = IntoQ15(xc);
    yc_Q15 = IntoQ15(yc);
    out_width_tile = apteptzData->out_tile.out_width_tile;
    out_height_tile = apteptzData->out_tile.out_height_tile;
    mapx_Q15 = apteptzData->mapx_Q15;
    mapy_Q15 = apteptzData->mapy_Q15;
    if (zoom == 0.0f)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    rs_ratio_x_Q15 = apteptzData->calib_img.rs_ratio_x_Q15;
    rs_ratio_y_Q15 = apteptzData->calib_img.rs_ratio_y_Q15;
    v120 = NULL;
    v124 = NULL;
    ppoly = NULL;
    len_scale = 0.0f;
    tile_size_ = 0;
    tile_size_h_ = 0;
    tile_size = 0;
    tile_size_h = 0;
    xc2 = 0;
    yc2 = 0;
    tile_size__diff = 0;
    tile_size_h__diff = 0;
    width = 0;
    height = 0;
    pixel_size_ratio = apteptzData->world2cam_data.pixel_size / 1e3f;
    len_scale = 1.0f / zoom;
    fov_h_ratio = apteptzData->para.zl_param.fov_h / 2.0f;
    fov_v_ratio = apteptzData->para.zl_param.fov_v / 2.0f;
    src_img_width_shr = (apteptzData->world2cam_data.ldc_poly.src_img_width >> 1) / tan_sll((double)fov_h_ratio * (double)apteptzData->para.pi / 180.0);
    src_img_height_shr = (apteptzData->world2cam_data.ldc_poly.src_img_height >> 1) / tan_sll((double)fov_v_ratio * (double)apteptzData->para.pi / 180.0);
    if (src_img_width_shr >= src_img_height_shr)
    {
        src_img_height_shr_ = src_img_height_shr;
    }
    else
    {
        src_img_height_shr_ = src_img_width_shr;
    }
    pixel_size_mul = apteptzData->world2cam_data.pixel_size * src_img_height_shr_ / 1e3f;
    if (zoom_lens_step_calculation(pixel_size_mul, &step_l, &step_h, apteptzData->world2cam_data.poly_num, apteptzData->world2cam_data.ppoly))
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    ppoly = apteptzData->world2cam_data.ppoly;
    v120 = ppoly[step_l];
    v124 = ppoly[step_h];
    if (step_l == step_h)
    {
        f = 0.5f;
        f2 = 0.5f;
    }
    else
    {
        v192 = 1.0f / pixel_size_mul;
        v196 = 1.0f / v120->focal;
        v200 = 1.0f / v124->focal;
        v204 = v196 - v200;
        v208 = v192 - v200;
        v212 = v196 - v192;
        f = v208 / v204;
        f2 = v212 / v204;
    }
    step.inv_ru180 = v120->inv_ru180 * f + v124->inv_ru180 * f2;
    rd180_mul = v120->rd180 * f + v124->rd180 * f2;
    rd180_mul = rd180_mul * 1e3f / apteptzData->world2cam_data.pixel_size;
    step.ratio_l_Q15 = FloatoQ15(f);
    step.ratio_h_Q15 = FloatoQ15(f2);
    step.rd180_Q15 = FloatoQ15(rd180_mul);
    step.step_l = step_l;
    step.step_h = step_h;
    step.focal = pixel_size_mul;
    out_width_tile_shr = out_width_tile >> 1;
    out_height_tile_shr = out_height_tile >> 1;
    out_height_tile_shr_mul = out_height_tile_shr * out_width_tile;
    tile_size = apteptzData->out_tile.tile_size;
    tile_size_h = apteptzData->out_tile.tile_size_h;
    width = apteptzData->out_table.ulwidth;
    height = apteptzData->out_table.ulheight;
    xc2 = apteptzData->out_table.ulxc;
    yc2 = apteptzData->out_table.ulyc;
    if (!(out_width_tile & 1))
    {
        v52 = 3;
        out_width_tile_shr_diff = out_width_tile_shr - 1;
    }
    else
    {
        v52 = 2;
        out_width_tile_shr_diff = out_width_tile_shr;
    }
    v44 = v52;
    if (!(out_height_tile & 1))
    {
        out_width_tile_mul2 = out_width_tile * 3;
        out_width_tile_mul3 = out_width_tile * (out_height_tile_shr - 1);
    }
    else
    {
        out_width_tile_mul2 = out_width_tile * 2;
        out_width_tile_mul3 = out_height_tile_shr * out_width_tile;
    }
    out_width_tile_mul = out_width_tile_mul2;
    i = 0;
    tile_size_h_ = 0;
    while (i <= out_height_tile_shr)
    {
        tile_size_h_ = tile_size_h_ < height ? tile_size_h_ : height;
        j = 0;
        tile_size_ = 0;
        while (j < out_width_tile)
        {
            if (j <= out_width_tile_shr)
            {
                tile_size_ = tile_size_ < width ? tile_size_ : width;
                tile_size__diff = tile_size_ - xc2;
                tile_size_h__diff = tile_size_h_ - yc2;
                eptz_plane(tile_size__diff, tile_size_h__diff, &mc_Q15, pixel_size_ratio);
                zl_world2cam_table(&apteptzData->world2cam_data, xc_Q15, yc_Q15, &mc_Q15, len_scale, &atpxy_Q15, step);
                v268 = Q15_mul(atpxy_Q15.x, rs_ratio_x_Q15);
                v264 = Q15_mul(atpxy_Q15.y, rs_ratio_y_Q15);
                mapx_Q15[i * out_width_tile + j] = v268;
                mapy_Q15[i * out_width_tile + j] = v264;
            }
            else
            {
                v232 = mapx_Q15[i * out_width_tile + out_width_tile_shr_diff] - mapx_Q15[i * out_width_tile + j - v44];
                mapx_Q15[i * out_width_tile + j] = mapx_Q15[i * out_width_tile + out_width_tile_shr] + v232;
                mapy_Q15[i * out_width_tile + j] = mapy_Q15[i * out_width_tile + j - v44];
                v44 += 2;
            }
            j++;
            tile_size_ += tile_size;
        }
        v44 = v52;
        i++;
        tile_size_h_ += tile_size_h;
    }
    for (i = out_height_tile_shr + 1; i < out_height_tile; i++)
    {
        for (j = 0; j < out_width_tile; j++)
        {
            mapx_Q15[i * out_width_tile + j] = mapx_Q15[i * out_width_tile + j - out_width_tile_mul];
            v232 = mapy_Q15[j + out_width_tile_mul3] - mapy_Q15[i * out_width_tile + j - out_width_tile_mul];
            mapy_Q15[i * out_width_tile + j] = mapy_Q15[j + out_height_tile_shr_mul] + v232;
        }
        out_width_tile_mul += out_width_tile * 2;
    }
    return ret;
}

int eptz_mode_const_set(mode_const *aptconst, eptz_data *apteptzData)
{
    float focal_mul;
    float v12 = 0.0f;
    int calib_type;
    unsigned int xc;
    unsigned int yc;
    unsigned int out_rot;
    unsigned int width;
    int pan;
    int tilt;
    int rotate;
    float zoom;
    float angle;
    float angle2;
    float angle3;
    float angle4;
    float v68;
    float tan_fov;
    float v76;
    Q15 cos_angle_Q15;
    Q15 sin_angle_Q15;
    Q15 cos_angle2_Q15;
    Q15 sin_angle2_Q15;
    Q15 cos_angle3_Q15;
    Q15 sin_angle3_Q15;
    Q15 cos_angle4_Q15;
    Q15 sin_angle4_Q15;

    v12 = 3.1415927f;
    calib_type = 0;
    xc = 0;
    yc = 0;
    out_rot = 0;
    width = 0;
    pan = 0;
    tilt = 0;
    rotate = 0;
    zoom = 0.0f;
    angle = 0.0f;
    angle2 = 0.0f;
    angle3 = 0.0f;
    angle4 = 0.0f;
    v68 = 0.0f;
    focal_mul = 0.0f;
    tan_fov = 0.0f;
    v76 = 0.0f;
    cos_angle_Q15 = 0;
    sin_angle_Q15 = 0;
    cos_angle2_Q15 = 0;
    sin_angle2_Q15 = 0;
    cos_angle3_Q15 = 0;
    sin_angle3_Q15 = 0;
    cos_angle4_Q15 = 0;
    sin_angle4_Q15 = 0;
    memset(aptconst, 0, 144);
    calib_type = apteptzData->para.tconfig_para.calib_type;
    pan = apteptzData->para.pan;
    tilt = apteptzData->para.tilt;
    rotate = apteptzData->para.rotate;
    zoom = apteptzData->para.zoom;
    out_rot = apteptzData->out_tile.out_rot;
    xc = apteptzData->out_table.ulxc;
    yc = apteptzData->out_table.ulyc;
    width = apteptzData->calib_img.ulwidth;
    if (zoom == 0.0f)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    angle = -tilt * v12 / 1.8e2f;
    angle2 = -pan * v12 / 1.8e2f;
    angle3 = rotate * v12 / 1.8e2f;
    angle4 = out_rot * v12 / 1.8e2f;
    cos_angle_Q15 = FloatoQ15(cosine_sll(angle));
    sin_angle_Q15 = FloatoQ15(sine_sll(angle));
    cos_angle2_Q15 = FloatoQ15(cosine_sll(angle2));
    sin_angle2_Q15 = FloatoQ15(sine_sll(angle2));
    cos_angle3_Q15 = FloatoQ15(cosine_sll(angle3));
    sin_angle3_Q15 = FloatoQ15(sine_sll(angle3));
    cos_angle4_Q15 = FloatoQ15(cosine_sll(angle4));
    sin_angle4_Q15 = FloatoQ15(sine_sll(angle4));
    v68 = 1.0f / zoom;
    if ((double)apteptzData->world2cam_data.pixel_size >= 0.01 && apteptzData->world2cam_data.pixel_size <= 1e1f)
    {
        focal_mul = apteptzData->world2cam_data.ldc_poly.focal * 1e3f / apteptzData->world2cam_data.pixel_size;
    }
    else
    {
        tan_fov = tan_sll(apteptzData->para.fov / 2.0f);
        v76 = 1.0f / tan_fov;
        focal_mul = v76 * (width >> 1);
    }
    aptconst->calib_type = calib_type;
    aptconst->xc = xc;
    aptconst->yc = yc;
    aptconst->cos_rot_Q15 = cos_angle4_Q15;
    aptconst->sin_rot_Q15 = sin_angle4_Q15;
    aptconst->cos_apha_Q15 = cos_angle_Q15;
    aptconst->sin_apha_Q15 = sin_angle_Q15;
    aptconst->cos_beta_Q15 = cos_angle2_Q15;
    aptconst->sin_beta_Q15 = sin_angle2_Q15;
    aptconst->cos_gama_Q15 = cos_angle3_Q15;
    aptconst->sin_gama_Q15 = sin_angle3_Q15;
    aptconst->zoom_inv = v68;
    aptconst->focal = focal_mul;
    return MI_EPTZ_ERR_NONE;
}

void eptz_coordination_Rto3D(int x, int y, pointQ15 *mc_Q15, mode_const *aptconst)
{
    unsigned int x_diff = 0;
    unsigned int y_diff = 0;
    Q15 q = 0;
    Q15 q2 = 0;
    Q15 phi_Q15 = 0;
    Q15 focal_Q15 = 0;
    float x2 = 0.0f;
    float y2 = 0.0f;
    float len = 0.0f;
    float len_mul = 0.0f;
    pointQ15 sc_Q15;
    pointQ15 rrc_Q15;
    pointQ15 rrc_Q15_2;

    x_diff = x - aptconst->xc;
    y_diff = y - aptconst->yc;
    q = Q15_sub(aptconst->cos_rot_Q15 * x_diff, aptconst->sin_rot_Q15 * y_diff);
    q2 = Q15_add(aptconst->sin_rot_Q15 * x_diff, aptconst->cos_rot_Q15 * y_diff);
    x2 = Q15toFloat(q);
    y2 = Q15toFloat(q2);
    len = sqrt_sll(x2 * x2 + y2 * y2);
    phi_Q15 = FloatoQ15(atan2_sll(y2, x2));
    len_mul = len * aptconst->zoom_inv;
    focal_Q15 = FloatoQ15(atan2_sll(len_mul, aptconst->focal));
    eptz_geographic2spherical(phi_Q15, focal_Q15, &sc_Q15);
    eptz_matrix_Mx_apha(&sc_Q15, aptconst->cos_apha_Q15, aptconst->sin_apha_Q15, &rrc_Q15);
    eptz_matrix_My_beta(&rrc_Q15, aptconst->cos_beta_Q15, aptconst->sin_beta_Q15, &rrc_Q15_2);
    eptz_matrix_Mz_gama(&rrc_Q15_2, aptconst->cos_gama_Q15, aptconst->sin_gama_Q15, &rrc_Q15);
    eptz_spherical2plane(&rrc_Q15, -IntoQ15(1), mc_Q15, aptconst->calib_type);
}

int eptz_calculate(int pan, int tilt, int rotate, float zoom, eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    float v32 = 0.0f;
    float pi = 0.0f;
    unsigned int width = 0;
    int width2 = 0;
    int height = 0;
    int out_width_tile = 0;
    int out_height_tile = 0;
    unsigned int out_rot = 0;
    unsigned int xc = 0;
    unsigned int yc = 0;
    unsigned int tile_size = 0;
    unsigned int tile_size_h = 0;
    int tile_size_ = 0;
    int tile_size_h_ = 0;
    int j;
    int i;
    float angle = 0.0f;
    float angle2 = 0.0f;
    float angle3 = 0.0f;
    float angle4 = 0.0f;
    float focal_mul = 0.0f;
    Q15 cos_angle_Q15 = 0;
    Q15 sin_angle_Q15 = 0;
    Q15 cos_angle2_Q15 = 0;
    Q15 sin_angle2_Q15 = 0;
    Q15 cos_angle3_Q15 = 0;
    Q15 sin_angle3_Q15 = 0;
    Q15 xc2_Q15 = 0;
    Q15 yc2_Q15 = 0;
    Q15 cos_angle4_Q15 = 0;
    Q15 sin_angle4_Q15 = 0;
    Q15 rs_ratio_x_Q15 = 0;
    Q15 rs_ratio_y_Q15 = 0;
    float tan_fov = 0.0f;
    float v148 = 0.0f;
    int xc2;
    int yc2;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    pointQ15 mc_Q15;
    pointQ15 atpxy_Q15;
    Q15 v196;
    Q15 v200;
    mode_const const2;

    memset(&const2, 0, 144);
    pi = apteptzData->para.pi;
    out_rot = apteptzData->out_tile.out_rot;
    width = apteptzData->calib_img.ulwidth;
    xc2 = apteptzData->calib_img.ulxc;
    yc2 = apteptzData->calib_img.ulyc;
    xc2_Q15 = IntoQ15(xc2);
    yc2_Q15 = IntoQ15(yc2);
    width2 = apteptzData->out_table.ulwidth;
    height = apteptzData->out_table.ulheight;
    xc = apteptzData->out_table.ulxc;
    yc = apteptzData->out_table.ulyc;
    tile_size = apteptzData->out_tile.tile_size;
    tile_size_h = apteptzData->out_tile.tile_size_h;
    out_width_tile = apteptzData->out_tile.out_width_tile;
    out_height_tile = apteptzData->out_tile.out_height_tile;
    mapx_Q15 = apteptzData->mapx_Q15;
    mapy_Q15 = apteptzData->mapy_Q15;
    if (zoom == 0.0f)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    v32 = 1.0f / zoom;
    angle = -tilt * pi / 1.8e2f;
    angle2 = -pan * pi / 1.8e2f;
    angle3 = rotate * pi / 1.8e2f;
    angle4 = out_rot * pi / 1.8e2f;
    cos_angle_Q15 = FloatoQ15(cosine_sll(angle));
    sin_angle_Q15 = FloatoQ15(sine_sll(angle));
    cos_angle2_Q15 = FloatoQ15(cosine_sll(angle2));
    sin_angle2_Q15 = FloatoQ15(sine_sll(angle2));
    cos_angle3_Q15 = FloatoQ15(cosine_sll(angle3));
    sin_angle3_Q15 = FloatoQ15(sine_sll(angle3));
    cos_angle4_Q15 = FloatoQ15(cosine_sll(angle4));
    sin_angle4_Q15 = FloatoQ15(sine_sll(angle4));
    if ((double)apteptzData->world2cam_data.pixel_size >= 0.01 && apteptzData->world2cam_data.pixel_size <= 1e1f)
    {
        focal_mul = apteptzData->world2cam_data.ldc_poly.focal * 1e3f / apteptzData->world2cam_data.pixel_size;
    }
    else
    {
        tan_fov = tan_sll(apteptzData->para.fov / 2.0f);
        v148 = 1.0f / tan_fov;
        focal_mul = v148 * (width >> 1);
    }
    rs_ratio_x_Q15 = apteptzData->calib_img.rs_ratio_x_Q15;
    rs_ratio_y_Q15 = apteptzData->calib_img.rs_ratio_y_Q15;
    const2.xc = xc;
    const2.yc = yc;
    const2.cos_rot_Q15 = cos_angle4_Q15;
    const2.sin_rot_Q15 = sin_angle4_Q15;
    const2.cos_apha_Q15 = cos_angle_Q15;
    const2.sin_apha_Q15 = sin_angle_Q15;
    const2.cos_beta_Q15 = cos_angle2_Q15;
    const2.sin_beta_Q15 = sin_angle2_Q15;
    const2.cos_gama_Q15 = cos_angle3_Q15;
    const2.sin_gama_Q15 = sin_angle3_Q15;
    const2.zoom_inv = v32;
    const2.focal = focal_mul;
    i = 0;
    tile_size_h_ = 0;
    while (i < out_height_tile)
    {
        tile_size_h_ = tile_size_h_ < height ? tile_size_h_ : height;
        j = 0;
        tile_size_ = 0;
        while (j < out_width_tile)
        {
            tile_size_ = tile_size_ < width2 ? tile_size_ : width2;
            eptz_coordination_Rto3D(tile_size_, tile_size_h_, &mc_Q15, &const2);
            world2cam_table(&apteptzData->world2cam_data, xc2_Q15, yc2_Q15, &mc_Q15, &atpxy_Q15, apteptzData->para.tconfig_para.calib_type);
            v200 = Q15_mul(atpxy_Q15.x, rs_ratio_x_Q15);
            v196 = Q15_mul(atpxy_Q15.y, rs_ratio_y_Q15);
            mapx_Q15[i * out_width_tile + j] = v200;
            mapy_Q15[i * out_width_tile + j] = v196;
            j++;
            tile_size_ += tile_size;
        }
        i++;
        tile_size_h_ += tile_size_h;
    }
    return ret;
}

int eptz_check_point(int x, int y, int w, int h, Q15 xc_Q15, Q15 yc_Q15, eptz_data *apteptzData, mode_const *aptconst)
{
    float len = 0.0f;
    float rs_ratio_x_f;
    float rs_ratio_y_f;
    pointQ15 mc_Q15;
    pointQ15 atpxy_Q15;

    eptz_coordination_Rto3D(x, y, &mc_Q15, aptconst);
    world2cam_table(&apteptzData->world2cam_data, xc_Q15, yc_Q15, &mc_Q15, &atpxy_Q15, apteptzData->para.tconfig_para.calib_type);
    len = sqrt_sll((Q15toFloat(atpxy_Q15.x) - (float)(unsigned int)w) * (Q15toFloat(atpxy_Q15.x) - (float)(unsigned int)w) + (Q15toFloat(atpxy_Q15.y) - (float)(unsigned int)h) * (Q15toFloat(atpxy_Q15.y) - (float)(unsigned int)h));
    rs_ratio_x_f = Q15toFloat(Q15_mul(atpxy_Q15.x, apteptzData->calib_img.rs_ratio_x_Q15));
    rs_ratio_y_f = Q15toFloat(Q15_mul(atpxy_Q15.y, apteptzData->calib_img.rs_ratio_y_Q15));
    if ((float)(int)len > apteptzData->world2cam_data.ldc_poly.radius || rs_ratio_x_f < 0.0f || rs_ratio_x_f > (float)apteptzData->para.tconfig_para.in_width || rs_ratio_y_f < 0.0f || rs_ratio_y_f > (float)apteptzData->para.tconfig_para.in_height)
    {
        return MI_EPTZ_ERR_CHECK_PARA_FAIL;
    }
    return MI_EPTZ_ERR_NONE;
}

void eptz_gpu_map_save(eptz_data *apteptzData)
{
    int i = 0;
    file_path_data *pfile_path = apteptzData->pfile_path;
    Q15 *mapx_Q15 = apteptzData->mapx_Q15;
    Q15 *mapy_Q15 = apteptzData->mapy_Q15;
    unsigned int out_width_tile = apteptzData->out_tile.out_width_tile;
    unsigned int out_height_tile = apteptzData->out_tile.out_height_tile;
    unsigned int width = apteptzData->src_img.ulwidth;
    unsigned int height = apteptzData->src_img.ulheight;
    unsigned int width2 = apteptzData->dst_img.ulwidth;
    unsigned int height2 = apteptzData->dst_img.ulheight;
    int grid_size = apteptzData->para.tconfig_para.grid_size;
    int out_width_tile_mul;
    void *v64;
    void *v68;
    FILE *v72;
    FILE *v76;
    FILE *v80;
    unsigned char buf_1104[1024];
    unsigned char buf_2128[1024];
    unsigned char buf_3152[1024];

    out_width_tile_mul = out_width_tile * out_height_tile;
    sprintf(buf_1104, "%s/mapx.bin", pfile_path->out_folder_path);
    sprintf(buf_2128, "%s/mapy.bin", pfile_path->out_folder_path);
    sprintf(buf_3152, "%s/info.txt", pfile_path->out_folder_path);
    printf("in res:%dx%d out res:%dx%d\n", width, height, width2, height2);
    printf("map grid:%dx%d gridsz:%d\n", out_width_tile, out_height_tile, grid_size);
    printf("mapx_path:%s\n", buf_1104);
    printf("mapy_path:%s\n", buf_2128);
    printf("info_path:%s\n", buf_3152);
    v64 = malloc(out_width_tile_mul * 4);
    v68 = malloc(out_width_tile_mul * 4);
    for (i = 0; i < out_width_tile_mul; i++)
    {
        ((float *)v64)[i] = Q15toFloat(mapx_Q15[i]);
        ((float *)v68)[i] = Q15toFloat(mapy_Q15[i]);
    }
    v72 = fopen(buf_1104, "wb");
    fwrite(v64, 4, out_width_tile_mul, v72);
    fclose(v72);
    v76 = fopen(buf_2128, "wb");
    fwrite(v68, 4, out_width_tile_mul, v76);
    fclose(v76);
    v80 = fopen(buf_3152, "w");
    fprintf(v80, "in_res_w:%d\n", width);
    fprintf(v80, "in_res_h:%d\n", height);
    fprintf(v80, "out_res_w:%d\n", width2);
    fprintf(v80, "out_res_h:%d\n", height2);
    fprintf(v80, "map_x_grid:%d\n", out_width_tile);
    fprintf(v80, "map_y_grid:%d\n", out_height_tile);
    fprintf(v80, "grid_size:%d\n", grid_size);
    fclose(v80);
    free(v64);
    v64 = NULL;
    free(v68);
    v68 = NULL;
}

int eptz_process(int pan, int tilt, int rotate, float zoom, eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;

    if (apteptzData->para.tconfig_para.calib_type == 3)
    {
        ret = eptz_zoom_lens_calculate(pan, tilt, rotate, zoom, apteptzData);
    }
    else
    {
        ret = eptz_calculate(pan, tilt, rotate, zoom, apteptzData);
    }
    return ret;
}

int eptz_parameter_set(int view_index, int pan, int tilt, int rotate, float zoom, int out_rot, int distort_intensity, float fov_h, float fov_v, eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;
    int pan_max = ptz_data->para.tconfig_para.pan_max;
    int pan_min = ptz_data->para.tconfig_para.pan_min;
    int tilt_max = ptz_data->para.tconfig_para.tilt_max;
    int tilt_min = ptz_data->para.tconfig_para.tilt_min;
    int rotate_max = ptz_data->para.tconfig_para.rotate_max;
    int rotate_min = ptz_data->para.tconfig_para.rotate_min;
    int zoom_max = ptz_data->para.tconfig_para.zoom_max;
    int zoom_min = ptz_data->para.tconfig_para.zoom_min;

    pan = pan < pan_max ? pan : pan_max;
    pan = pan >= pan_min ? pan : pan_min;
    tilt = tilt < tilt_max ? tilt : tilt_max;
    tilt = tilt >= tilt_min ? tilt : tilt_min;
    rotate = rotate < rotate_max ? rotate : rotate_max;
    rotate = rotate >= rotate_min ? rotate : rotate_min;
    zoom = zoom < (float)zoom_max ? zoom : (float)zoom_max;
    zoom = zoom > (float)zoom_min ? zoom : (float)zoom_min;
    zoom /= 1e2f;
    out_rot = out_rot < 360 ? out_rot : 360;
    ptz_data->para.view_index = view_index;
    ptz_data->para.pan = pan;
    ptz_data->para.tilt = tilt;
    ptz_data->para.rotate = rotate;
    ptz_data->para.zoom = zoom;
    ptz_data->para.out_rot = out_rot;
    ptz_data->para.distort_intensity = distort_intensity;
    ptz_data->para.zl_param.fov_h = fov_h;
    ptz_data->para.zl_param.fov_v = fov_v;
    ret = eptz_out_init(apteptzData, &ptz_data->para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int eptz_map_gen(eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;

    ret = eptz_process(ptz_data->para.pan, ptz_data->para.tilt, ptz_data->para.rotate, ptz_data->para.zoom, ptz_data);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
