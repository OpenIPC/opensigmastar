#include <string.h>
#include "buffer.h"
#include "cosine_lut.h"
#include "out_set.h"
#include "stitch.h"

#define DEG2RAD_HALF 0.00555555556f
#define STITCH_ALIGN(x) (((x) + 3) & ~3)
#define STITCH_MAX_TILE_NUM 650
#define STITCH_ATAN2_TABLE_SIZE (101 * sizeof(short))
#define STITCH_SINE_TABLE_SIZE (91 * sizeof(short))
#define STITCH_TRDU_TABLE_SIZE (10241 * sizeof(short))

int stitch_get_buffer_info(mi_eptz_config_param *aptconfig_para)
{
    int buf_size = 0;
    int tile_size;
    int dst_img_width;
    int dst_img_height;
    int out_width_tile;
    int out_height_tile;
    int avaliable_bit;
    int out_width_align;
    int out_height_align;
    int frame_cnt, f_index;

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
    buf_size += STITCH_ALIGN(sizeof(eptz_data));
    if (aptconfig_para->ldc_mode == LDC_MODE_ST_STITCH)
    {
        buf_size += aptconfig_para->in_width * aptconfig_para->in_height * sizeof(float) * 4;
    }
    frame_cnt = aptconfig_para->frame_cnt;
    for (f_index = 0; f_index < frame_cnt; f_index++)
    {
        dst_img_width = aptconfig_para->s_param[f_index].s_out_width;
        dst_img_height = aptconfig_para->s_param[f_index].s_out_height;
        out_width_align = (dst_img_width + (tile_size - 1)) & avaliable_bit;
        out_height_align = (dst_img_height + (tile_size - 1)) & avaliable_bit;
        out_width_tile = (out_width_align + tile_size) / tile_size;
        out_height_tile = (out_height_align + tile_size) / tile_size;
        aptconfig_para->s_param[f_index].s_out_w_tile = out_width_tile;
        aptconfig_para->s_param[f_index].s_out_h_tile = out_height_tile;
    }
    dst_img_width = aptconfig_para->s_param[0].fs_out_width;
    dst_img_height = aptconfig_para->s_param[0].fs_out_height;
    out_width_align = (dst_img_width + (tile_size - 1)) & avaliable_bit;
    out_height_align = (dst_img_height + (tile_size - 1)) & avaliable_bit;
    out_width_tile = (out_width_align + tile_size) / tile_size;
    out_height_tile = (out_height_align + tile_size) / tile_size;
    aptconfig_para->s_param[0].fs_out_w_tile = out_width_tile;
    aptconfig_para->s_param[0].fs_out_h_tile = out_height_tile;
    buf_size += STITCH_ALIGN(out_width_tile * out_height_tile * sizeof(Q15));
    buf_size += STITCH_ALIGN(out_width_tile * out_height_tile * sizeof(Q15));
    buf_size += STITCH_ALIGN(STITCH_TRDU_TABLE_SIZE);
    buf_size += STITCH_ALIGN(STITCH_TRDU_TABLE_SIZE);
    buf_size += STITCH_ALIGN(STITCH_ATAN2_TABLE_SIZE);
    buf_size += STITCH_ALIGN(STITCH_SINE_TABLE_SIZE);
    buf_size += STITCH_ALIGN(STITCH_MAX_TILE_NUM * sizeof(ldc_split_tile));
    buf_size += STITCH_ALIGN(sizeof(file_path_data));

    return buf_size;
}

eptz_data *stitch_get_buffer_ptr(unsigned char *apucWorking_buf_ptr, int alWorking_buf_len, mi_eptz_config_param *aptconfig_para)
{
    int rval;
    int dst_img_width_tilt;
    int dst_img_height_tilt;
    unsigned char *address;
    eptz_data *eptzData;
    buf_handle teptz_buf;

    teptz_buf.working_buf = apucWorking_buf_ptr;
    teptz_buf.working_buf_len = alWorking_buf_len;
    teptz_buf.malloc_address_now = 0;
    rval = buffer_malloc(&teptz_buf, sizeof(eptz_data), &address);
    if (rval != 0)
    {
        return NULL;
    }
    eptzData = (eptz_data *)address;
    if (aptconfig_para->ldc_mode == LDC_MODE_ST_STITCH)
    {
        rval |= buffer_malloc(&teptz_buf, aptconfig_para->in_width * aptconfig_para->in_height * sizeof(float), &address);
        eptzData->mapx_float = (float *)address;
        rval |= buffer_malloc(&teptz_buf, aptconfig_para->in_width * aptconfig_para->in_height * sizeof(float), &address);
        eptzData->mapy_float = (float *)address;
        rval |= buffer_malloc(&teptz_buf, aptconfig_para->in_width * aptconfig_para->in_height * sizeof(float), &address);
        eptzData->mapx_float_2 = (float *)address;
        rval |= buffer_malloc(&teptz_buf, aptconfig_para->in_width * aptconfig_para->in_height * sizeof(float), &address);
        eptzData->mapy_float_2 = (float *)address;
    }
    dst_img_width_tilt = aptconfig_para->s_param[0].fs_out_w_tile;
    dst_img_height_tilt = aptconfig_para->s_param[0].fs_out_h_tile;
    rval |= buffer_malloc(&teptz_buf, dst_img_width_tilt * dst_img_height_tilt * sizeof(Q15), &address);
    eptzData->f_stitch_map_x_Q15 = (Q15 *)address;
    rval |= buffer_malloc(&teptz_buf, dst_img_width_tilt * dst_img_height_tilt * sizeof(Q15), &address);
    eptzData->f_stitch_map_y_Q15 = (Q15 *)address;
    rval |= buffer_malloc(&teptz_buf, STITCH_TRDU_TABLE_SIZE, &address);
    eptzData->world2cam_data.ldc_poly.trdu0.ptmap = (unsigned short *)address;
    rval |= buffer_malloc(&teptz_buf, STITCH_TRDU_TABLE_SIZE, &address);
    eptzData->world2cam_data.ldc_poly.trdu1.ptmap = (unsigned short *)address;
    rval |= buffer_malloc(&teptz_buf, STITCH_ATAN2_TABLE_SIZE, &address);
    eptzData->atan2Handle.atan2Table = (short *)address;
    rval |= buffer_malloc(&teptz_buf, STITCH_SINE_TABLE_SIZE, &address);
    eptzData->sineHandle.sineTable = (short *)address;
    rval |= buffer_malloc(&teptz_buf, STITCH_MAX_TILE_NUM * sizeof(ldc_split_tile), &address);
    eptzData->ldc_splitData.ptile = (ldc_split_tile *)address;
    rval |= buffer_malloc(&teptz_buf, sizeof(file_path_data), &address);
    eptzData->pfile_path = (file_path_data *)address;
    eptzData->error_state = (rval == 0) ? MI_EPTZ_ERR_NONE : MI_EPTZ_ERR_OUT_OF_MEMORY;

    return eptzData;
}

int stitch_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para)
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

    if (ldc_mode != LDC_MODE_STITCH)
    {
        return MI_EPTZ_ERR_NOT_INIT_OUT;
    }
    out_set_stitch(apterp_para, &pterp_out->out_rot, &pterp_out->flip_mode, ptdst_img, ptout_table);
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

int stitch_parameter_set(int view_index, int pan, int tilt, float zoom_h, float zoom_v, eptz_data *apterpData)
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
    zoom_h = (zoom_h >= zoom_max) ? zoom_max : zoom_h;
    zoom_h = (zoom_h <= zoom_min) ? zoom_min : zoom_h;
    zoom_h = zoom_h / 100.0f;
    zoom_v = (zoom_v >= zoom_max) ? zoom_max : zoom_v;
    zoom_v = (zoom_v <= zoom_min) ? zoom_min : zoom_v;
    zoom_v = zoom_v / 100.0f;
    pterp_para->view_index = view_index;
    pterp_para->pan = pan;
    pterp_para->tilt = tilt;
    pterp_para->zoom_h = zoom_h;
    pterp_para->zoom_v = zoom_v;
    error_state = stitch_out_init(apterpData, pterp_para);

    return error_state;
}

int stitch_calculate_width_matrix(int f_index, int *fx_index, int alpan, int altilt, float afzoom_h, float afzoom_v, eptz_data *apterp_data)
{
    int erp_state = MI_EPTZ_ERR_NONE;
    int w_start, w_end, w_width;
    int h_start, h_end, h_height;
    int up_x, bottom_x;
    int roi_width, roi_tile;
    int grid_size;
    float zoom_h_inv;
    float fc;
    float fc_inv;
    float pi;
    float pi_half;
    float pi_outwidth_div;
    float zoom_outheight_div;
    unsigned int src_xc;
    unsigned int src_yc;
    int out_width;
    int out_height;
    unsigned int out_xc;
    unsigned int out_yc;
    unsigned int tile_size;
    int i;
    int j;
    int i_out;
    int j_out;
    int x;
    int y;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    float apha_angle;
    float beta_angle;
    Q15 fc_inv_Q15;
    Q15 zoom_h_inv_Q15;
    Q15 apha_angle_Q15;
    Q15 beta_angle_Q15;
    Q15 cos_apha_Q15;
    Q15 sin_apha_Q15;
    Q15 cos_beta_Q15;
    Q15 sin_beta_Q15;
    Q15 phi_Q15;
    Q15 theta_Q15;
    Q15 nD1_Q15;
    Q15 src_xc_Q15;
    Q15 src_yc_Q15;
    Q15 resize_ratio_x_Q15;
    Q15 resize_ratio_y_Q15;
    Q15 pi_half_Q15;
    pointQ15 psph_Q15;
    pointQ15 sc_Q15;
    pointQ15 rc_Q15;
    pointQ15 rrc_Q15;
    pointQ15 mc_Q15;
    pointQ15 fisheye_xy_Q15;
    pointQ15 src_resize_xy_Q15;
    sine_handle *ptsine_handle;
    atan2_handle *ptatan2_handle;
    int sp_index = 0;

    grid_size = apterp_data->para.ptconfig_para->grid_size;
    if (f_index == 0)
    {
        up_x = apterp_data->para.ptconfig_para->s_param[0].i_up.x;
        w_start = up_x / grid_size;
        w_end = w_start + apterp_data->para.ptconfig_para->s_param[0].s_out_w_tile;
        w_width = up_x + apterp_data->para.ptconfig_para->s_param[0].s_out_width;
    }
    else if (f_index == 1)
    {
        up_x = apterp_data->para.ptconfig_para->s_param[1].b_bottom.x + 1;
        bottom_x = apterp_data->para.ptconfig_para->s_param[1].i_bottom.x;
        w_start = up_x / grid_size;
        roi_width = bottom_x - up_x + 1 + grid_size;
        roi_tile = roi_width / grid_size;
        w_end = w_start + roi_tile;
        w_width = up_x + roi_width;
    }
    else
    {
        f_index = f_index - 1;
        up_x = apterp_data->para.ptconfig_para->s_param[f_index].b_up.x;
        bottom_x = apterp_data->para.ptconfig_para->s_param[f_index].b_bottom.x;
        w_start = up_x / grid_size;
        roi_width = bottom_x - up_x + 1 + grid_size;
        roi_tile = roi_width / grid_size;
        w_end = w_start + roi_tile;
        w_width = up_x + roi_width;
    }
    h_start = apterp_data->para.ptconfig_para->s_param[f_index].b_up.y / grid_size;
    h_end = h_start + apterp_data->para.ptconfig_para->s_param[f_index].s_out_h_tile;
    h_height = apterp_data->para.ptconfig_para->s_param[f_index].b_up.y + apterp_data->para.ptconfig_para->s_param[f_index].fs_out_height;
    ptsine_handle = &apterp_data->sineHandle;
    ptatan2_handle = &apterp_data->atan2Handle;
    fc = apterp_data->para.fc;
    pi = apterp_data->para.pi;
    pi_half = pi * 0.5f;
    src_xc = apterp_data->calib_img.ulxc;
    src_yc = apterp_data->calib_img.ulyc;
    src_xc_Q15 = IntoQ15(src_xc);
    src_yc_Q15 = IntoQ15(src_yc);
    pi_half_Q15 = FloatoQ15(pi_half);
    out_width = apterp_data->out_table.ulwidth;
    out_height = apterp_data->out_table.ulheight;
    out_xc = apterp_data->out_table.ulxc;
    out_yc = apterp_data->out_table.ulyc;
    tile_size = apterp_data->out_tile.tile_size;
    if (afzoom_h == 0 || afzoom_v == 0 || fc == 0 || out_width == 0 || out_height == 0)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_STITCH;
    }
    mapx_Q15 = apterp_data->f_stitch_map_x_Q15;
    mapy_Q15 = apterp_data->f_stitch_map_y_Q15;
    fc_inv = -1.0f / fc;
    fc_inv_Q15 = FloatoQ15(fc_inv);
    zoom_h_inv = 0.5f / afzoom_h;
    zoom_h_inv_Q15 = FloatoQ15(zoom_h_inv);
    apha_angle = -altilt * DEG2RAD_HALF * pi;
    beta_angle = -alpan * DEG2RAD_HALF * pi;
    apha_angle_Q15 = FloatoQ15(apha_angle);
    beta_angle_Q15 = FloatoQ15(beta_angle);
    cos_apha_Q15 = cosine_LUT(ptsine_handle, apha_angle_Q15);
    sin_apha_Q15 = sine_LUT(ptsine_handle, apha_angle_Q15);
    cos_beta_Q15 = cosine_LUT(ptsine_handle, beta_angle_Q15);
    sin_beta_Q15 = sine_LUT(ptsine_handle, beta_angle_Q15);
    nD1_Q15 = -IntoQ15(1);
    resize_ratio_x_Q15 = apterp_data->calib_img.rs_ratio_x_Q15;
    resize_ratio_y_Q15 = apterp_data->calib_img.rs_ratio_y_Q15;
    pi_outwidth_div = pi / out_width;
    zoom_outheight_div = 1.0f / (out_height * afzoom_v);
    if (f_index == 0)
    {
        for (j = h_start; j < h_end; j++)
        {
            j_out = j * tile_size;
            j_out = (j_out >= h_height - 1) ? h_height - 1 : j_out;
            for (i = w_start; i < w_end; i++)
            {
                i_out = i * tile_size;
                i_out = (i_out >= w_width - 1) ? w_width - 1 : i_out;
                x = i_out - out_xc;
                y = j_out - out_yc;
                phi_Q15 = FloatoQ15(x * pi_outwidth_div);
                theta_Q15 = FloatoQ15(y * zoom_outheight_div);
                phi_Q15 = Q15_mul(phi_Q15, zoom_h_inv_Q15);
                theta_Q15 = atan2_LUT(ptatan2_handle, theta_Q15, IntoQ15(1));
                eptz_geographic2spherical(ptsine_handle, phi_Q15, pi_half_Q15 - theta_Q15, &psph_Q15);
                sc_Q15.x = psph_Q15.y;
                sc_Q15.y = psph_Q15.z;
                sc_Q15.z = psph_Q15.x;
                eptz_matrix_Mx_apha(&sc_Q15, cos_apha_Q15, sin_apha_Q15, &rc_Q15);
                eptz_matrix_My_beta(&rc_Q15, cos_beta_Q15, sin_beta_Q15, &rrc_Q15);
                eptz_spherical2plane(&rrc_Q15, fc_inv_Q15, nD1_Q15, &mc_Q15);
                world2cam_table(&apterp_data->world2cam_data, ptsine_handle, ptatan2_handle, src_xc_Q15, src_yc_Q15, &mc_Q15, &fisheye_xy_Q15);
                src_resize_xy_Q15.x = Q15_mul(fisheye_xy_Q15.x, resize_ratio_x_Q15);
                src_resize_xy_Q15.y = Q15_mul(fisheye_xy_Q15.y, resize_ratio_y_Q15);
                mapx_Q15[sp_index] = src_resize_xy_Q15.x;
                mapy_Q15[sp_index] = src_resize_xy_Q15.y;
                sp_index++;
            }
        }
    }
    else
    {
        float tmp_z;
        float f_x, f_y;
        double matrix[9];

        memcpy(matrix, apterp_data->para.ptconfig_para->s_param[f_index].matrix_buf, sizeof(matrix));
        for (j = h_start; j < h_end; j++)
        {
            j_out = j * tile_size;
            j_out = (j_out >= h_height - 1) ? h_height - 1 : j_out;
            for (i = w_start; i < w_end; i++)
            {
                i_out = i * tile_size;
                i_out = (i_out >= w_width - 1) ? w_width - 1 : i_out;
                x = i_out - out_xc;
                y = j_out - out_yc;
                f_x = matrix[0] * x + matrix[1] * y + matrix[2];
                f_y = matrix[3] * x + matrix[4] * y + matrix[5];
                tmp_z = matrix[6] * x + matrix[7] * y + matrix[8];
                f_x = f_x / tmp_z;
                f_y = f_y / tmp_z;
                phi_Q15 = FloatoQ15(f_x * pi_outwidth_div);
                theta_Q15 = FloatoQ15(f_y * zoom_outheight_div);
                phi_Q15 = Q15_mul(phi_Q15, zoom_h_inv_Q15);
                theta_Q15 = atan2_LUT(ptatan2_handle, theta_Q15, IntoQ15(1));
                eptz_geographic2spherical(ptsine_handle, phi_Q15, pi_half_Q15 - theta_Q15, &psph_Q15);
                sc_Q15.x = psph_Q15.y;
                sc_Q15.y = psph_Q15.z;
                sc_Q15.z = psph_Q15.x;
                eptz_matrix_Mx_apha(&sc_Q15, cos_apha_Q15, sin_apha_Q15, &rc_Q15);
                eptz_matrix_My_beta(&rc_Q15, cos_beta_Q15, sin_beta_Q15, &rrc_Q15);
                eptz_spherical2plane(&rrc_Q15, fc_inv_Q15, nD1_Q15, &mc_Q15);
                world2cam_table(&apterp_data->world2cam_data, ptsine_handle, ptatan2_handle, src_xc_Q15, src_yc_Q15, &mc_Q15, &fisheye_xy_Q15);
                src_resize_xy_Q15.x = Q15_mul(fisheye_xy_Q15.x, resize_ratio_x_Q15);
                src_resize_xy_Q15.y = Q15_mul(fisheye_xy_Q15.y, resize_ratio_y_Q15);
                mapx_Q15[sp_index] = src_resize_xy_Q15.x;
                mapy_Q15[sp_index] = src_resize_xy_Q15.y;
                sp_index++;
            }
        }
    }
    *fx_index = 0;

    return erp_state;
}

int stitch_process(int f_index, int *fx_index, int alpan, int altilt, float afzoom_h, float afzoom_v, eptz_data *apterpData)
{
    int erp_state;

    erp_state = stitch_calculate_width_matrix(f_index, fx_index, alpan, altilt, afzoom_h, afzoom_v, apterpData);

    return erp_state;
}

int stitch_map_gen(eptz_data *apterpData, ldc_bin_mi_cfg *aptldc_bin_cfg, ldc_bin_info *ldc_bin_result)
{
    int error_state = MI_EPTZ_ERR_NONE;
    int frame_cnt, f_index;
    int fx_index = 0;
    int grid_size = apterpData->para.ptconfig_para->grid_size;
    eptz_data *stitchData = apterpData;
    ldc_split_handle *ldc_data;
    int stitch_w_tile;
    int up_x, bottom_x, roi_width;
    int s_start_x, s_width;
    int pre_width;

    ldc_data = &stitchData->ldc_splitData;
    pre_width = 0;
    frame_cnt = stitchData->para.ptconfig_para->frame_cnt;
    for (f_index = 0; f_index <= frame_cnt; f_index++)
    {
        int ldc_block_num;
        eptz_image_data *psrc_img = &stitchData->src_img;
        eptz_image_data *pdst_img = &stitchData->dst_img;
        eptz_image_data *pout_table = &stitchData->out_table;

        error_state = stitch_process(f_index, &fx_index, stitchData->para.pan, stitchData->para.tilt, stitchData->para.zoom_h, stitchData->para.zoom_v, stitchData);
        if (error_state != MI_EPTZ_ERR_NONE)
        {
            return error_state;
        }
        if (f_index == 0)
        {
            stitchData->para.view_index = 0;
            ldc_data->var.TABLE_WIDTH_SUBSAMPLE = stitchData->para.ptconfig_para->s_param[0].s_out_w_tile;
            ldc_data->var.TABLE_HEIGHT_SUBSAMPLE = stitchData->para.ptconfig_para->s_param[0].s_out_h_tile;
            roi_width = stitchData->para.ptconfig_para->s_param[0].s_out_width;
        }
        else if (f_index == 1)
        {
            stitchData->para.view_index = 1;
            up_x = stitchData->para.ptconfig_para->s_param[1].b_bottom.x;
            bottom_x = stitchData->para.ptconfig_para->s_param[1].i_bottom.x;
            roi_width = bottom_x - up_x;
            stitch_w_tile = (roi_width + grid_size) / grid_size;
            ldc_data->var.TABLE_WIDTH_SUBSAMPLE = stitch_w_tile;
            ldc_data->var.TABLE_HEIGHT_SUBSAMPLE = stitchData->para.ptconfig_para->s_param[1].s_out_h_tile;
        }
        else
        {
            stitchData->para.view_index = 2;
            up_x = stitchData->para.ptconfig_para->s_param[f_index - 1].b_up.x;
            bottom_x = stitchData->para.ptconfig_para->s_param[f_index - 1].b_bottom.x;
            roi_width = bottom_x - up_x + 1;
            stitch_w_tile = (roi_width + grid_size) / grid_size;
            ldc_data->var.TABLE_WIDTH_SUBSAMPLE = stitch_w_tile;
            ldc_data->var.TABLE_HEIGHT_SUBSAMPLE = stitchData->para.ptconfig_para->s_param[f_index - 1].s_out_h_tile;
        }
        s_start_x = pre_width;
        s_width = roi_width;
        pre_width += s_width;
        error_state = ldc_split_process(ldc_data, stitchData->f_stitch_map_x_Q15, stitchData->f_stitch_map_y_Q15);
        if (error_state != MI_EPTZ_ERR_NONE)
        {
            return error_state;
        }
        psrc_img->ulx_start = 0;
        if (f_index == 0)
        {
            psrc_img->uly_start = 0;
        }
        else
        {
            psrc_img->uly_start = stitchData->para.ptconfig_para->in_height;
        }
        psrc_img->ulwidth = stitchData->para.ptconfig_para->in_width;
        psrc_img->ulheight = stitchData->para.ptconfig_para->in_height;
        pdst_img->ulx_start = 0;
        pdst_img->uly_start = 0;
        pout_table->ulx_start = s_start_x;
        pout_table->uly_start = 0;
        pout_table->ulwidth = s_width;
        pout_table->ulheight = stitchData->para.ptconfig_para->s_param[0].s_out_height;
        pdst_img->ulwidth = stitchData->para.ptconfig_para->s_param[0].fs_out_width;
        pdst_img->ulheight = stitchData->para.ptconfig_para->s_param[0].s_out_height;
        error_state = ldc_bin_gen(aptldc_bin_cfg, stitchData);
        if (error_state != MI_EPTZ_ERR_NONE)
        {
            return error_state;
        }
        ldc_block_num = ldc_data->tile_num;
        ldc_bin_result->ldc_bin_ptr[f_index] = (LDC_BIN_HANDLE)aptldc_bin_cfg->pstheader;
        ldc_bin_result->ldc_bin_size[f_index] = sizeof(MHAL_MI_LDC_BIN_header_T) + sizeof(MHAL_LDC_HEADER_T) + ldc_block_num * sizeof(MHAL_LDC_BLK_CONFIG_T);
        pout_table->ulx_start = 0;
        pout_table->uly_start = 0;
        pout_table->ulwidth = stitchData->para.ptconfig_para->in_width;
        pout_table->ulheight = stitchData->para.ptconfig_para->in_height;
    }

    return error_state;
}
