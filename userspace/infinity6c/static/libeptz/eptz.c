#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "buffer.h"
#include "bypass.h"
#include "cosine_lut.h"
#include "cylinder.h"
#include "donut.h"
#include "eptz.h"
#include "equirectangular.h"
#include "map2bin.h"
#include "out_set.h"
#include "rs_correct.h"
#include "st_stitch.h"
#include "stitch.h"

#define DEG2RAD_HALF 0.00555555556f
#define EPTZ_EPS 0.000030517578125f
#define EPTZ_ALIGN(x) (((x) + 3) & ~3)
#define EPTZ_MAX_TILE_NUM 650
#define EPTZ_ATAN2_TABLE_SIZE (101 * sizeof(short))
#define EPTZ_SINE_TABLE_SIZE (91 * sizeof(short))
#define EPTZ_TRDU_TABLE_SIZE (10241 * sizeof(short))

int eptz_get_buffer_info(mi_eptz_config_param *aptconfig_para)
{
    int buf_size = 0;
    int tile_size;
    int dst_img_width, dst_img_height;
    int out_width_tile, out_height_tile;
    int avaliable_bit;
    int out_width_align, out_height_align;
    int map_width, map_height;
    int map_width_align, map_height_align;
    int map_width_tile, map_height_tile;
    int map_float_len = 0;

    dst_img_width = aptconfig_para->out_width;
    dst_img_height = aptconfig_para->out_height;
    tile_size = aptconfig_para->grid_size;
    avaliable_bit = -tile_size;
    out_width_align = (dst_img_width + (tile_size - 1)) & avaliable_bit;
    out_height_align = (dst_img_height + (tile_size - 1)) & avaliable_bit;
    out_width_tile = (out_width_align + tile_size) / tile_size;
    out_height_tile = (out_height_align + tile_size) / tile_size;
    aptconfig_para->out_width_tile = out_width_tile;
    aptconfig_para->out_height_tile = out_height_tile;
    map_width = aptconfig_para->map_width;
    map_height = aptconfig_para->map_height;
    map_width_align = (map_width + (tile_size - 1)) & avaliable_bit;
    map_width_tile = (map_width_align + tile_size) / tile_size;
    map_height_align = (map_height + (tile_size - 1)) & avaliable_bit;
    map_height_tile = (map_height_align + tile_size) / tile_size;
    aptconfig_para->map_width_tile = map_width_tile;
    aptconfig_para->map_height_tile = map_height_tile;
    buf_size += EPTZ_ALIGN(sizeof(eptz_data));
    buf_size += EPTZ_ALIGN(out_width_tile * out_height_tile * sizeof(Q15));
    buf_size += EPTZ_ALIGN(out_width_tile * out_height_tile * sizeof(Q15));
    buf_size += EPTZ_ALIGN(EPTZ_TRDU_TABLE_SIZE);
    buf_size += EPTZ_ALIGN(EPTZ_TRDU_TABLE_SIZE);
    buf_size += EPTZ_ALIGN(EPTZ_ATAN2_TABLE_SIZE);
    buf_size += EPTZ_ALIGN(EPTZ_SINE_TABLE_SIZE);
    buf_size += EPTZ_ALIGN(EPTZ_MAX_TILE_NUM * sizeof(ldc_split_tile));
    buf_size += EPTZ_ALIGN(sizeof(file_path_data));
    if (aptconfig_para->ldc_mode == LDC_MODE_MAP2BIN)
    {
        map_float_len = out_width_tile * out_height_tile * sizeof(float);
    }
    else if (aptconfig_para->ldc_mode == LDC_MODE_RSC)
    {
        map_float_len = map_width_tile * map_height_tile * sizeof(float);
    }
    buf_size += EPTZ_ALIGN(map_float_len);
    buf_size += EPTZ_ALIGN(map_float_len);

    return buf_size;
}

eptz_data *eptz_get_buffer_ptr(unsigned char *apucWorking_buf_ptr, int alWorking_buf_len, mi_eptz_config_param *aptconfig_para)
{
    int rval;
    int dst_img_width_tilt;
    int dst_img_height_tilt;
    int map_width_tilt;
    int map_height_tilt;
    int map_float_len = 0;
    unsigned char *address;
    eptz_data *eptzData;
    buf_handle teptz_buf;

    dst_img_width_tilt = aptconfig_para->out_width_tile;
    dst_img_height_tilt = aptconfig_para->out_height_tile;
    map_width_tilt = aptconfig_para->map_width_tile;
    map_height_tilt = aptconfig_para->map_height_tile;
    teptz_buf.working_buf = apucWorking_buf_ptr;
    teptz_buf.working_buf_len = alWorking_buf_len;
    teptz_buf.malloc_address_now = 0;
    memset(apucWorking_buf_ptr, 0, alWorking_buf_len);
    rval = buffer_malloc(&teptz_buf, sizeof(eptz_data), &address);
    if (rval != 0)
    {
        return NULL;
    }
    eptzData = (eptz_data *)address;
    rval |= buffer_malloc(&teptz_buf, dst_img_width_tilt * dst_img_height_tilt * sizeof(Q15), &address);
    eptzData->mapx_Q15 = (Q15 *)address;
    rval |= buffer_malloc(&teptz_buf, dst_img_width_tilt * dst_img_height_tilt * sizeof(Q15), &address);
    eptzData->mapy_Q15 = (Q15 *)address;
    rval |= buffer_malloc(&teptz_buf, EPTZ_TRDU_TABLE_SIZE, &address);
    eptzData->world2cam_data.ldc_poly.trdu0.ptmap = (unsigned short *)address;
    rval |= buffer_malloc(&teptz_buf, EPTZ_TRDU_TABLE_SIZE, &address);
    eptzData->world2cam_data.ldc_poly.trdu1.ptmap = (unsigned short *)address;
    rval |= buffer_malloc(&teptz_buf, EPTZ_ATAN2_TABLE_SIZE, &address);
    eptzData->atan2Handle.atan2Table = (short *)address;
    rval |= buffer_malloc(&teptz_buf, EPTZ_SINE_TABLE_SIZE, &address);
    eptzData->sineHandle.sineTable = (short *)address;
    rval |= buffer_malloc(&teptz_buf, EPTZ_MAX_TILE_NUM * sizeof(ldc_split_tile), &address);
    eptzData->ldc_splitData.ptile = (ldc_split_tile *)address;
    rval |= buffer_malloc(&teptz_buf, sizeof(file_path_data), &address);
    eptzData->pfile_path = (file_path_data *)address;
    if (aptconfig_para->ldc_mode == LDC_MODE_MAP2BIN)
    {
        map_float_len = dst_img_width_tilt * dst_img_height_tilt * sizeof(float);
    }
    else if (aptconfig_para->ldc_mode == LDC_MODE_RSC)
    {
        map_float_len = map_width_tilt * map_height_tilt * sizeof(float);
    }
    rval |= buffer_malloc(&teptz_buf, map_float_len, &address);
    eptzData->mapx_float = (float *)address;
    rval |= buffer_malloc(&teptz_buf, map_float_len, &address);
    eptzData->mapy_float = (float *)address;
    eptzData->error_state = (rval == 0) ? MI_EPTZ_ERR_NONE : MI_EPTZ_ERR_OUT_OF_MEMORY;

    return eptzData;
}

int eptz_LUT_init(short *aps16atan2, short *aps16sine, file_path_data *aptfile_path)
{
    int eptz_state = MI_EPTZ_ERR_NONE;
    char *atan_path = aptfile_path->atan_path;
    char *sine_path = aptfile_path->sine_path;
    short *ps16atan2 = aps16atan2;
    short *ps16sine = aps16sine;
    FILE *pfile;

    pfile = fopen(atan_path, "rb");
    if (pfile == NULL)
    {
        printf("ERROR: can't open atan2 LUT file\n");
        return MI_EPTZ_ERR_NOT_INIT_LUT;
    }
    fread(ps16atan2, sizeof(short), 101, pfile);
    fclose(pfile);
    pfile = fopen(sine_path, "rb");
    if (pfile == NULL)
    {
        printf("ERROR: can't open sin LUT file\n");
        return MI_EPTZ_ERR_NOT_INIT_LUT;
    }
    fread(ps16sine, sizeof(short), 91, pfile);
    fclose(pfile);

    return eptz_state;
}

int eptz_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    int err_state = MI_EPTZ_ERR_NONE;
    eptz_out_tile *pteptz_out = &apteptzData->out_tile;
    eptz_image_data *ptdst_img = &apteptzData->dst_img;
    eptz_image_data *ptout_table = &apteptzData->out_table;
    eptz_image_data *ptcrop_table = &apteptzData->crop_table;
    int out_table_width;
    int out_table_height;
    int out_width_align;
    int out_height_align;
    int tile_size;
    int avaliable_bit;
    mi_LDC_MODE ldc_mode = apteptz_para->ptconfig_para->ldc_mode;

    tile_size = apteptz_para->ptconfig_para->grid_size;
    avaliable_bit = -tile_size;
    switch (ldc_mode)
    {
    case LDC_MODE_4R_CM:
        out_set_CM_4R(apteptz_para, &pteptz_out->out_rot, &pteptz_out->flip_mode, ptdst_img, ptout_table);
        break;
    case LDC_MODE_4R_WM:
        out_set_WM_4R(apteptz_para, &pteptz_out->out_rot, &pteptz_out->flip_mode, ptdst_img, ptout_table);
        break;
    case LDC_MODE_1R:
        out_set_1R(apteptz_para, &pteptz_out->out_rot, &pteptz_out->flip_mode, ptdst_img, ptout_table);
        break;
    case LDC_MODE_1R_WM:
        out_set_WM_1R(apteptz_para, &pteptz_out->out_rot, &pteptz_out->flip_mode, ptdst_img, ptout_table);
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
    ptcrop_table->ulx_start = 0;
    ptcrop_table->uly_start = 0;
    ptcrop_table->ulwidth = apteptz_para->ptconfig_para->map_width;
    ptcrop_table->ulheight = apteptz_para->ptconfig_para->map_height;

    return err_state;
}

int eptz_dst_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    mi_LDC_MODE ldc_mode = apteptz_para->ptconfig_para->ldc_mode;
    int err_state;

    switch (ldc_mode)
    {
    default:
        err_state = eptz_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_2P_CM:
    case LDC_MODE_2P_DM:
    case LDC_MODE_1P_CM:
    case LDC_MODE_1P_DM:
        err_state = donut_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_1P_WM:
        err_state = erp_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_RSC:
        err_state = RSC_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_1O:
        err_state = bypass_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_CYLINDER:
        err_state = cylinder_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_STITCH:
        err_state = stitch_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_MAP2BIN:
        err_state = map2bin_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_ST_STITCH:
        err_state = st_stitch_out_init(apteptzData, apteptz_para);
        break;
    }

    return err_state;
}

int eptz_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    float x_resize_ratio;
    float y_resize_ratio;
    int eptz_state;
    int pan_max = apteptz_para->ptconfig_para->pan_max;
    int pan_min = apteptz_para->ptconfig_para->pan_min;
    int tilt_max = apteptz_para->ptconfig_para->tilt_max;
    int tilt_min = apteptz_para->ptconfig_para->tilt_min;
    int rotate_max = apteptz_para->ptconfig_para->rotate_max;
    int rotate_min = apteptz_para->ptconfig_para->rotate_min;
    int zoom_max = apteptz_para->ptconfig_para->zoom_max;
    int zoom_min = apteptz_para->ptconfig_para->zoom_min;
    int src_img_width = apteptz_para->ptconfig_para->in_width;
    int src_img_height = apteptz_para->ptconfig_para->in_height;
    int radius_max = apteptz_para->ptconfig_para->radius_max;
    int radius_min = apteptz_para->ptconfig_para->radius_min;
    int in_xc = apteptz_para->ptconfig_para->in_xc;
    int in_yc = apteptz_para->ptconfig_para->in_yc;
    int in_xc_offset = apteptz_para->ptconfig_para->in_xc_offset;
    int in_yc_offset = apteptz_para->ptconfig_para->in_yc_offset;
    int in_fisheye_radius = apteptz_para->ptconfig_para->in_fisheye_radius;
    int fov_out_1p = apteptz_para->ptconfig_para->fov_out_1p;

    apteptzData->bin_status = BIN_DONE;
    file_path_init(apteptzData->pfile_path, apteptz_para->ptconfig_para);
    apteptzData->project_mode = RECTILINEAR;
    apteptz_para->pan = (apteptz_para->pan >= pan_max) ? pan_max : apteptz_para->pan;
    apteptz_para->pan = (apteptz_para->pan <= pan_min) ? pan_min : apteptz_para->pan;
    apteptz_para->tilt = (apteptz_para->tilt >= tilt_max) ? tilt_max : apteptz_para->tilt;
    apteptz_para->tilt = (apteptz_para->tilt <= tilt_min) ? tilt_min : apteptz_para->tilt;
    apteptz_para->rotate = (apteptz_para->rotate >= rotate_max) ? rotate_max : apteptz_para->rotate;
    apteptz_para->rotate = (apteptz_para->rotate <= rotate_min) ? rotate_min : apteptz_para->rotate;
    apteptz_para->zoom = (apteptz_para->zoom >= zoom_max) ? zoom_max : apteptz_para->zoom;
    apteptz_para->zoom = (apteptz_para->zoom <= zoom_min) ? zoom_min : apteptz_para->zoom;
    apteptz_para->out_rot = (apteptz_para->out_rot >= 360) ? 360 : apteptz_para->out_rot;
    apteptz_para->r_inside = radius_min;
    apteptz_para->r_outside = radius_max;
    apteptzData->para.pan = apteptz_para->pan;
    apteptzData->para.tilt = apteptz_para->tilt;
    apteptzData->para.rotate = apteptz_para->rotate;
    apteptzData->para.zoom = apteptz_para->zoom / 100.0f;
    apteptzData->para.pi = 3.14159265f;
    apteptzData->para.fc = 1.0f;
    apteptzData->para.fov = 2.0943952f;
    apteptzData->para.r_inside = radius_min;
    apteptzData->para.r_outside = radius_max;
    apteptzData->para.ptconfig_para = apteptz_para->ptconfig_para;
    if (fov_out_1p == 0)
    {
        apteptzData->para.fov_out = 180;
    }
    else
    {
        apteptzData->para.fov_out = fov_out_1p;
    }
    if (apteptzData->para.ptconfig_para->ldc_mode != LDC_MODE_ST_STITCH)
    {
        eptz_state = eptz_LUT_init(apteptzData->atan2Handle.atan2Table, apteptzData->sineHandle.sineTable, apteptzData->pfile_path);
        if (eptz_state != MI_EPTZ_ERR_NONE)
            return eptz_state;
        atan2_init(&apteptzData->atan2Handle, apteptzData->atan2Handle.atan2Table);
        sine_init(&apteptzData->sineHandle, apteptzData->sineHandle.sineTable);
        eptz_state = world2cam_init(&apteptzData->world2cam_data, apteptzData->pfile_path, in_xc, in_yc, in_fisheye_radius, in_xc_offset, in_yc_offset);
        if (eptz_state != MI_EPTZ_ERR_NONE)
            return eptz_state;
    }
    apteptzData->src_img.ulwidth = src_img_width;
    apteptzData->src_img.ulheight = src_img_height;
    apteptzData->src_img.ulx_start = 0;
    apteptzData->src_img.uly_start = 0;
    apteptzData->src_img.ulxc = src_img_width / 2;
    apteptzData->src_img.ulyc = src_img_height / 2;
    apteptzData->calib_img.ulwidth = apteptzData->world2cam_data.ldc_poly.src_img_width;
    apteptzData->calib_img.ulheight = apteptzData->world2cam_data.ldc_poly.src_img_height;
    x_resize_ratio = (float)apteptzData->src_img.ulwidth / (float)apteptzData->calib_img.ulwidth;
    y_resize_ratio = (float)apteptzData->src_img.ulheight / (float)apteptzData->calib_img.ulheight;
    apteptzData->calib_img.rs_ratio_x_Q15 = FloatoQ15(x_resize_ratio);
    apteptzData->calib_img.rs_ratio_y_Q15 = FloatoQ15(y_resize_ratio);
    apteptzData->calib_img.ulxc = apteptzData->world2cam_data.ldc_poly.src_img_xc;
    apteptzData->calib_img.ulyc = apteptzData->world2cam_data.ldc_poly.src_img_yc;
    eptz_state = eptz_dst_init(apteptzData, apteptz_para);
    if (eptz_state != MI_EPTZ_ERR_NONE)
        return eptz_state;
    ldc_split_init(&apteptzData->ldc_splitData, apteptzData);

    return eptz_state;
}

void eptz_geographic2spherical(sine_handle *aptsine_handle, Q15 phi_Q15, Q15 theta_Q15, pointQ15 *sc_Q15)
{
    Q15 cos_phi_Q15;
    Q15 sin_phi_Q15;
    Q15 cos_theta_Q15;
    Q15 sin_theta_Q15;

    cos_phi_Q15 = cosine_LUT(aptsine_handle, phi_Q15);
    sin_phi_Q15 = sine_LUT(aptsine_handle, phi_Q15);
    cos_theta_Q15 = cosine_LUT(aptsine_handle, theta_Q15);
    sin_theta_Q15 = sine_LUT(aptsine_handle, theta_Q15);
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

void eptz_spherical2plane(pointQ15 *rc_Q15, Q15 fc_inv_Q15, Q15 nD1_Q15, pointQ15 *mc_Q15)
{
    pointQ15 nc_Q15;
    int nz;

    nc_Q15.x = rc_Q15->x;
    nc_Q15.y = rc_Q15->y;
    nc_Q15.z = Q15_mul(rc_Q15->z, fc_inv_Q15);
    if (nc_Q15.z < 0)
    {
        nz = -1;
    }
    else
    {
        nz = 1;
    }
    if (nc_Q15.z == 0)
    {
        nc_Q15.z = FloatoQ15(EPTZ_EPS);
    }
    mc_Q15->x = nz * Q15_div(nc_Q15.x, nc_Q15.z);
    mc_Q15->y = nz * Q15_div(nc_Q15.y, nc_Q15.z);
    mc_Q15->z = IntoQ15(nz);
}

int eptz_calculate(int alpan, int altilt, int alrotate, float afzoom, eptz_data *apteptz_data)
{
    int eptz_state = MI_EPTZ_ERR_NONE;
    float zoom_inv;
    float fov;
    float fov_half;
    float tan_fov_half;
    float tan_fov_half_inv;
    float fc;
    float fc_inv;
    float pi;
    unsigned int width;
    unsigned int width_half;
    unsigned int src_xc;
    unsigned int src_yc;
    int out_width;
    int out_height;
    int out_width_tile;
    int out_height_tile;
    unsigned int out_rot;
    unsigned int out_xc;
    unsigned int out_yc;
    unsigned int tile_size;
    int i, j;
    int i_out, j_out;
    int x, y;
    int x_temp, y_temp;
    int r;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    float apha_angle, beta_angle, gama_angle;
    float outrot_angle;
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
    Q15 outrot_angle_Q15;
    Q15 cos_outrot_Q15, sin_outrot_Q15;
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

    ptsine_handle = &apteptz_data->sineHandle;
    ptatan2_handle = &apteptz_data->atan2Handle;
    fov = apteptz_data->para.fov;
    fc = apteptz_data->para.fc;
    pi = apteptz_data->para.pi;
    out_rot = apteptz_data->out_tile.out_rot;
    width = apteptz_data->calib_img.ulwidth;
    src_xc = apteptz_data->calib_img.ulxc;
    src_yc = apteptz_data->calib_img.ulyc;
    src_xc_Q15 = IntoQ15(src_xc);
    src_yc_Q15 = IntoQ15(src_yc);
    out_width = apteptz_data->out_table.ulwidth;
    out_height = apteptz_data->out_table.ulheight;
    out_xc = apteptz_data->out_table.ulxc;
    out_yc = apteptz_data->out_table.ulyc;
    tile_size = apteptz_data->out_tile.tile_size;
    out_width_tile = apteptz_data->out_tile.out_width_tile;
    out_height_tile = apteptz_data->out_tile.out_height_tile;
    mapx_Q15 = apteptz_data->mapx_Q15;
    mapy_Q15 = apteptz_data->mapy_Q15;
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
    z_Q15 = width_half * tan_fov_half_inv_Q15;
    resize_ratio_x_Q15 = apteptz_data->calib_img.rs_ratio_x_Q15;
    resize_ratio_y_Q15 = apteptz_data->calib_img.rs_ratio_y_Q15;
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
            x_Q15 = Q15_sub(x_temp * cos_outrot_Q15, y_temp * sin_outrot_Q15);
            y_Q15 = Q15_add(x_temp * sin_outrot_Q15, y_temp * cos_outrot_Q15);
            x = Q15toInt(x_Q15);
            y = Q15toInt(y_Q15);
            r = sqrt(x * x + y * y);
            phi_Q15 = atan2_LUT(ptatan2_handle, y_Q15, x_Q15);
            r_Q15 = r * zoom_inv_Q15;
            theta_Q15 = atan2_LUT(ptatan2_handle, r_Q15, z_Q15);
            eptz_geographic2spherical(ptsine_handle, phi_Q15, theta_Q15, &sc_Q15);
            eptz_matrix_Mx_apha(&sc_Q15, cos_apha_Q15, sin_apha_Q15, &rc_Q15);
            eptz_matrix_My_beta(&rc_Q15, cos_beta_Q15, sin_beta_Q15, &rrc_Q15);
            eptz_matrix_Mz_gama(&rrc_Q15, cos_gama_Q15, sin_gama_Q15, &rc_Q15);
            eptz_spherical2plane(&rc_Q15, fc_inv_Q15, nD1_Q15, &mc_Q15);
            world2cam_table(&apteptz_data->world2cam_data, ptsine_handle, ptatan2_handle, src_xc_Q15, src_yc_Q15, &mc_Q15, &fisheye_xy_Q15);
            src_resize_xy_Q15.x = Q15_mul(fisheye_xy_Q15.x, resize_ratio_x_Q15);
            src_resize_xy_Q15.y = Q15_mul(fisheye_xy_Q15.y, resize_ratio_y_Q15);
            mapx_Q15[j * out_width_tile + i] = src_resize_xy_Q15.x;
            mapy_Q15[j * out_width_tile + i] = src_resize_xy_Q15.y;
        }
    }

    return eptz_state;
}

void eptz_map_save(Q15 *apfmapx_Q15, Q15 *apfmapy_Q15, unsigned int alwidth, unsigned int alheight, file_path_data *aptpath)
{
    int i;
    char *mapx_path = aptpath->mapx_path;
    char *mapy_path = aptpath->mapy_path;
    FILE *pFile_mapx;
    FILE *pFile_mapy;
    float *pfmapx;
    float *pfmapy;
    int buff_len = alwidth * alheight;

    pfmapx = (float *)malloc(buff_len * sizeof(float));
    pfmapy = (float *)malloc(buff_len * sizeof(float));
    if (pfmapx == NULL || pfmapy == NULL)
    {
        printf("ERROR: can't allocate memory\n");
        free(pfmapx);
        free(pfmapy);
        return;
    }
    for (i = 0; i < buff_len; i++)
    {
        pfmapx[i] = Q15toFloat(apfmapx_Q15[i]);
        pfmapy[i] = Q15toFloat(apfmapy_Q15[i]);
    }
    pFile_mapx = fopen(mapx_path, "wb");
    if (pFile_mapx == NULL)
    {
        printf("ERROR: can't open mapx bin\n");
    }
    else
    {
        if (fwrite(pfmapx, sizeof(float), buff_len, pFile_mapx) != (size_t)buff_len)
            printf("ERROR: can't write mapx bin\n");
        fclose(pFile_mapx);
    }
    pFile_mapy = fopen(mapy_path, "wb");
    if (pFile_mapy == NULL)
    {
        printf("ERROR: can't open mapy bin\n");
    }
    else
    {
        if (fwrite(pfmapy, sizeof(float), buff_len, pFile_mapy) != (size_t)buff_len)
            printf("ERROR: can't write mapy bin\n");
        fclose(pFile_mapy);
    }
    free(pfmapx);
    free(pfmapy);
}

void eptz_map_read(float *apfmapx, float *apfmapy, unsigned int alwidth, unsigned int alheight, file_path_data *aptpath)
{
    char *mapx_path = aptpath->mapx_path;
    char *mapy_path = aptpath->mapy_path;
    FILE *pFile_mapx;
    FILE *pFile_mapy;

    pFile_mapx = fopen(mapx_path, "rb");
    if (pFile_mapx == NULL)
    {
        printf("ERROR: can't open mapx bin\n");
    }
    else
    {
        fread(apfmapx, sizeof(float), alwidth * alheight, pFile_mapx);
        fclose(pFile_mapx);
    }
    pFile_mapy = fopen(mapy_path, "rb");
    if (pFile_mapy == NULL)
    {
        printf("ERROR: can't open mapy bin\n");
    }
    else
    {
        fread(apfmapy, sizeof(float), alwidth * alheight, pFile_mapy);
        fclose(pFile_mapy);
    }
}

int eptz_process(int alpan, int altilt, int alrotate, float afzoom, eptz_data *apteptzData)
{
    int eptz_state;

    eptz_state = eptz_calculate(alpan, altilt, alrotate, afzoom, apteptzData);

    return eptz_state;
}

int eptz_parameter_set(int view_index, int pan, int tilt, int rotate, float zoom, int out_rot, eptz_data *apteptzData)
{
    int error_state;
    mi_eptz_para *pteptz_para = &apteptzData->para;
    int pan_max = pteptz_para->ptconfig_para->pan_max;
    int pan_min = pteptz_para->ptconfig_para->pan_min;
    int tilt_max = pteptz_para->ptconfig_para->tilt_max;
    int tilt_min = pteptz_para->ptconfig_para->tilt_min;
    int rotate_max = pteptz_para->ptconfig_para->rotate_max;
    int rotate_min = pteptz_para->ptconfig_para->rotate_min;
    int zoom_max = pteptz_para->ptconfig_para->zoom_max;
    int zoom_min = pteptz_para->ptconfig_para->zoom_min;

    pan = (pan >= pan_max) ? pan_max : pan;
    pan = (pan <= pan_min) ? pan_min : pan;
    tilt = (tilt >= tilt_max) ? tilt_max : tilt;
    tilt = (tilt <= tilt_min) ? tilt_min : tilt;
    rotate = (rotate >= rotate_max) ? rotate_max : rotate;
    rotate = (rotate <= rotate_min) ? rotate_min : rotate;
    zoom = (zoom >= zoom_max) ? zoom_max : zoom;
    zoom = (zoom <= zoom_min) ? zoom_min : zoom;
    zoom = zoom / 100.0f;
    out_rot = (out_rot >= 360) ? 360 : out_rot;
    pteptz_para->view_index = view_index;
    pteptz_para->pan = pan;
    pteptz_para->tilt = tilt;
    pteptz_para->rotate = rotate;
    pteptz_para->zoom = zoom;
    pteptz_para->out_rot = out_rot;
    error_state = eptz_out_init(apteptzData, pteptz_para);

    return error_state;
}

static int eptz_lib_fail(eptz_data *apteptzData, int error_state)
{
    apteptzData->bin_status = BIN_DONE;

    return error_state;
}

int eptz_lib_parameter_set(eptz_data *apteptzData, mi_eptz_para *aptmi_erp_para)
{
    int error_state;
    mi_eptz_para *pteptz_para = aptmi_erp_para;
    mi_LDC_MODE ldc_mode;

    if (apteptzData->bin_status == BIN_DONE)
    {
        apteptzData->bin_status = BIN_READY;
        ldc_mode = apteptzData->para.ptconfig_para->ldc_mode;
        switch (ldc_mode)
        {
        default:
            error_state = eptz_parameter_set(pteptz_para->view_index, pteptz_para->pan, pteptz_para->tilt, pteptz_para->rotate, pteptz_para->zoom, pteptz_para->out_rot, apteptzData);
            break;
        case LDC_MODE_1P_WM:
            error_state = erp_parameter_set(pteptz_para->view_index, pteptz_para->pan, pteptz_para->tilt, pteptz_para->rotate, pteptz_para->zoom_h, pteptz_para->zoom_v, pteptz_para->out_rot, apteptzData);
            break;
        case LDC_MODE_2P_CM:
        case LDC_MODE_2P_DM:
        case LDC_MODE_1P_CM:
        case LDC_MODE_1P_DM:
            error_state = donut_parameter_set(pteptz_para->view_index, pteptz_para->r_inside, pteptz_para->r_outside, pteptz_para->theta_start, pteptz_para->theta_end, apteptzData);
            break;
        case LDC_MODE_1O:
            error_state = bypass_parameter_set(pteptz_para->view_index, apteptzData);
            break;
        case LDC_MODE_RSC:
            error_state = RSC_parameter_set(pteptz_para->view_index, pteptz_para->zoom, pteptz_para->cx, pteptz_para->cy, apteptzData);
            break;
        case LDC_MODE_CYLINDER:
            error_state = cylinder_parameter_set(pteptz_para->view_index, pteptz_para->pan, pteptz_para->tilt, pteptz_para->zoom_h, pteptz_para->zoom_v, apteptzData);
            break;
        case LDC_MODE_MAP2BIN:
            error_state = map2bin_parameter_set(pteptz_para->view_index, apteptzData);
            break;
        }
        if (error_state != MI_EPTZ_ERR_NONE)
        {
            return eptz_lib_fail(apteptzData, error_state);
        }
        ldc_split_init(&apteptzData->ldc_splitData, apteptzData);
    }
    else
    {
        error_state = MI_EPTZ_ERR_BIN_NOT_DONE;
    }

    return error_state;
}

int eptz_map_gen(eptz_data *apteptzData)
{
    int error_state;
    eptz_data *eptzData = apteptzData;

    error_state = eptz_process(eptzData->para.pan, eptzData->para.tilt, eptzData->para.rotate, eptzData->para.zoom, eptzData);

    return error_state;
}

int eptz_lib_map_gen(eptz_data *apteptzData, ldc_bin_mi_cfg *aptldc_bin_cfg, LDC_BIN_HANDLE *apldc_bin, int *aplbin_size)
{
    int ldc_mode;
    int error_state;
    eptz_data *eptzData = apteptzData;
    unsigned int ldc_block_num;

    if (eptzData->bin_status == BIN_READY)
    {
        eptzData->bin_status = BIN_RUN;
        ldc_mode = eptzData->para.ptconfig_para->ldc_mode;
        switch (ldc_mode)
        {
        default:
            error_state = eptz_map_gen(eptzData);
            break;
        case LDC_MODE_1P_WM:
            error_state = erp_map_gen(eptzData);
            break;
        case LDC_MODE_2P_CM:
        case LDC_MODE_2P_DM:
        case LDC_MODE_1P_CM:
        case LDC_MODE_1P_DM:
            error_state = donut_map_gen(eptzData);
            break;
        case LDC_MODE_1O:
            error_state = bypass_map_gen(eptzData);
            break;
        case LDC_MODE_RSC:
            error_state = RSC_map_gen(eptzData);
            break;
        case LDC_MODE_CYLINDER:
            error_state = cylinder_map_gen(eptzData);
            break;
        case LDC_MODE_MAP2BIN:
            error_state = map2bin_map_gen(eptzData);
            break;
        }
        if (error_state != MI_EPTZ_ERR_NONE)
        {
            return eptz_lib_fail(eptzData, error_state);
        }
        error_state = ldc_split_process(&eptzData->ldc_splitData, eptzData->mapx_Q15, eptzData->mapy_Q15);
        if (error_state != MI_EPTZ_ERR_NONE)
        {
            return eptz_lib_fail(eptzData, error_state);
        }
        error_state = ldc_bin_gen(aptldc_bin_cfg, eptzData);
        if (error_state != MI_EPTZ_ERR_NONE)
        {
            return eptz_lib_fail(eptzData, error_state);
        }
        ldc_block_num = aptldc_bin_cfg->stldc_bin.header->u32NumRuns;
        *apldc_bin = (LDC_BIN_HANDLE)aptldc_bin_cfg->pstheader;
        *aplbin_size = sizeof(MHAL_MI_LDC_BIN_header_T) + sizeof(MHAL_LDC_HEADER_T) + ldc_block_num * sizeof(MHAL_LDC_BLK_CONFIG_T);
        eptzData->bin_status = BIN_DONE;
    }
    else
    {
        error_state = MI_EPTZ_ERR_BIN_NOT_READY;
    }

    return error_state;
}

eptz_data *eptz_map_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para)
{
    int ldc_mode;
    eptz_data *pteptzData;
    int *error_state;

    ldc_mode = apteptz_para->ptconfig_para->ldc_mode;
    if (ldc_mode != LDC_MODE_STITCH && ldc_mode != LDC_MODE_ST_STITCH)
    {
        pteptzData = eptz_get_buffer_ptr(pWorkingBuffer, working_buf_len, apteptz_para->ptconfig_para);
    }
    else
    {
        pteptzData = stitch_get_buffer_ptr(pWorkingBuffer, working_buf_len, apteptz_para->ptconfig_para);
    }
    if (pteptzData == NULL)
    {
        return NULL;
    }
    error_state = &pteptzData->error_state;
    if (*error_state != MI_EPTZ_ERR_NONE)
    {
        return pteptzData;
    }
    *error_state = eptz_init(pteptzData, apteptz_para);

    return pteptzData;
}
