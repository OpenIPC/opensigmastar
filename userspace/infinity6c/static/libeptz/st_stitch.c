#include <stdio.h>
#include "st_stitch.h"
#include "out_set.h"

int st_stitch_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para)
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

    if (ldc_mode != LDC_MODE_ST_STITCH)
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

int st_stitch_parameter_set(int view_index, eptz_data *StStitchData)
{
    int error_state;
    mi_eptz_para *pterp_para = &StStitchData->para;

    pterp_para->view_index = view_index;
    error_state = st_stitch_out_init(StStitchData, pterp_para);

    return error_state;
}

int st_stitch_map_read(eptz_data *apterpData)
{
    int error_state;
    int bin_len;
    char *pscmapx_path_1 = apterpData->pfile_path->mapx_path;
    char *pscmapy_path_1 = apterpData->pfile_path->mapy_path;
    char *pscmapx_path_2 = apterpData->pfile_path->mapx_2_path;
    char *pscmapy_path_2 = apterpData->pfile_path->mapy_2_path;
    float *pfcmapx_1 = apterpData->mapx_float;
    float *pfcmapy_1 = apterpData->mapy_float;
    float *pfcmapx_2 = apterpData->mapx_float_2;
    float *pfcmapy_2 = apterpData->mapy_float_2;

    bin_len = apterpData->para.ptconfig_para->out_width * apterpData->para.ptconfig_para->out_height * sizeof(float);
    if (bin_len > (int)(apterpData->para.ptconfig_para->in_width * apterpData->para.ptconfig_para->in_height * sizeof(float)))
    {
        printf("ERROR: map size is larger than the input image\n");
        return MI_EPTZ_ERR_LDC_BIN_READ;
    }
    error_state = ldc_bin_read((unsigned char *)pfcmapx_1, bin_len, pscmapx_path_1);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;
    error_state = ldc_bin_read((unsigned char *)pfcmapy_1, bin_len, pscmapy_path_1);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;
    error_state = ldc_bin_read((unsigned char *)pfcmapx_2, bin_len, pscmapx_path_2);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;
    error_state = ldc_bin_read((unsigned char *)pfcmapy_2, bin_len, pscmapy_path_2);

    return error_state;
}

int st_stitch_map_float2Q15(float *apmapx_f32, float *apmapy_f32, Q15 *apmapx_Q15, Q15 *apmapy_Q15, eptz_data *aptmap2binData)
{
    int error_state = MI_EPTZ_ERR_NONE;
    int i;
    int out_width_tile = aptmap2binData->out_tile.out_width_tile;
    int out_height_tile = aptmap2binData->out_tile.out_height_tile;
    float *pmapx_f32 = apmapx_f32;
    float *pmapy_f32 = apmapy_f32;
    Q15 *pmapx_Q15 = apmapx_Q15;
    Q15 *pmapy_Q15 = apmapy_Q15;

    for (i = 0; i < out_width_tile * out_height_tile; i++)
    {
        pmapx_Q15[i] = FloatoQ15(pmapx_f32[i]);
        pmapy_Q15[i] = FloatoQ15(pmapy_f32[i]);
    }

    return error_state;
}

int st_stitch_map_selection(int f_index, eptz_data *apterp_data)
{
    int error_state = MI_EPTZ_ERR_NONE;
    int tile_size;
    int w_start, w_end, w_width;
    int h_start, h_end, h_height;
    int up_x;
    int roi_width, roi_tile;
    float *mapx_float;
    float *mapy_float;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    int j, i;
    int j_out, i_out;
    int map_width;
    int sp_index = 0;

    tile_size = apterp_data->out_tile.tile_size;
    h_start = apterp_data->para.ptconfig_para->s_param[0].b_up.y / tile_size;
    h_end = h_start + apterp_data->para.ptconfig_para->s_param[0].s_out_h_tile;
    h_height = apterp_data->para.ptconfig_para->s_param[0].b_up.y + apterp_data->para.ptconfig_para->s_param[0].fs_out_height;
    if (f_index == 0)
    {
        up_x = apterp_data->para.ptconfig_para->s_param[0].i_up.x;
        w_start = up_x / tile_size;
        w_end = w_start + apterp_data->para.ptconfig_para->s_param[0].s_out_w_tile;
        w_width = up_x + apterp_data->para.ptconfig_para->s_param[0].s_out_width;
    }
    else if (f_index == 1)
    {
        up_x = apterp_data->para.ptconfig_para->s_param[1].b_bottom.x + 1;
        w_start = up_x / tile_size;
        roi_width = apterp_data->para.ptconfig_para->s_param[1].i_bottom.x - up_x + 1 + tile_size;
        roi_tile = roi_width / tile_size;
        w_end = w_start + roi_tile;
        w_width = up_x + roi_width;
    }
    else
    {
        up_x = apterp_data->para.ptconfig_para->s_param[f_index - 1].b_up.x;
        w_start = up_x / tile_size;
        roi_width = apterp_data->para.ptconfig_para->s_param[f_index - 1].b_bottom.x - up_x + 1 + tile_size;
        roi_tile = roi_width / tile_size;
        w_end = w_start + roi_tile;
        w_width = up_x + roi_width;
    }
    if (f_index == 0)
    {
        mapx_float = apterp_data->mapx_float;
        mapy_float = apterp_data->mapy_float;
    }
    else
    {
        mapx_float = apterp_data->mapx_float_2;
        mapy_float = apterp_data->mapy_float_2;
    }
    mapx_Q15 = apterp_data->f_stitch_map_x_Q15;
    mapy_Q15 = apterp_data->f_stitch_map_y_Q15;
    map_width = apterp_data->para.ptconfig_para->out_width;
    for (j = h_start; j < h_end; j++)
    {
        j_out = j * tile_size;
        j_out = (j_out >= h_height - 1) ? h_height - 1 : j_out;
        for (i = w_start; i < w_end; i++)
        {
            i_out = i * tile_size;
            i_out = (i_out >= w_width - 1) ? w_width - 1 : i_out;
            mapx_Q15[sp_index] = FloatoQ15(mapx_float[j_out * map_width + i_out] * 2);
            mapy_Q15[sp_index] = FloatoQ15(mapy_float[j_out * map_width + i_out] * 2);
            sp_index++;
        }
    }

    return error_state;
}

int st_stitch_process(int f_index, eptz_data *StStitchData)
{
    int error_state;

    error_state = st_stitch_map_selection(f_index, StStitchData);

    return error_state;
}

int st_stitch_map_gen(eptz_data *StStitchData, ldc_bin_mi_cfg *aptldc_bin_cfg, ldc_bin_info *ldc_bin_result)
{
    int error_state;
    eptz_data *St_Stitch_Data = StStitchData;
    int tile_size;
    int frame_cnt, f_index;
    ldc_split_handle *ldc_data;
    int stitch_w_tile;
    int up_x, bottom_x, roi_width;
    int s_start_x, s_width;
    int pre_width;

    error_state = st_stitch_map_read(St_Stitch_Data);
    if (error_state != MI_EPTZ_ERR_NONE)
    {
        return error_state;
    }
    ldc_data = &St_Stitch_Data->ldc_splitData;
    pre_width = 0;
    frame_cnt = St_Stitch_Data->para.ptconfig_para->frame_cnt;
    tile_size = St_Stitch_Data->out_tile.tile_size;
    for (f_index = 0; f_index <= frame_cnt; f_index++)
    {
        int ldc_block_num;
        eptz_image_data *psrc_img = &St_Stitch_Data->src_img;
        eptz_image_data *pdst_img = &St_Stitch_Data->dst_img;
        eptz_image_data *pout_table = &St_Stitch_Data->out_table;

        error_state = st_stitch_process(f_index, St_Stitch_Data);
        if (error_state != MI_EPTZ_ERR_NONE)
        {
            return error_state;
        }
        if (f_index == 0)
        {
            St_Stitch_Data->para.view_index = 0;
            ldc_data->var.TABLE_WIDTH_SUBSAMPLE = St_Stitch_Data->para.ptconfig_para->s_param[0].s_out_w_tile;
            ldc_data->var.TABLE_HEIGHT_SUBSAMPLE = St_Stitch_Data->para.ptconfig_para->s_param[0].s_out_h_tile;
            roi_width = St_Stitch_Data->para.ptconfig_para->s_param[0].s_out_width;
        }
        else if (f_index == 1)
        {
            St_Stitch_Data->para.view_index = 1;
            up_x = St_Stitch_Data->para.ptconfig_para->s_param[1].b_bottom.x;
            bottom_x = St_Stitch_Data->para.ptconfig_para->s_param[1].i_bottom.x;
            roi_width = bottom_x - up_x;
            stitch_w_tile = (roi_width + tile_size) / tile_size;
            ldc_data->var.TABLE_WIDTH_SUBSAMPLE = stitch_w_tile;
            ldc_data->var.TABLE_HEIGHT_SUBSAMPLE = St_Stitch_Data->para.ptconfig_para->s_param[1].s_out_h_tile;
        }
        else
        {
            St_Stitch_Data->para.view_index = 2;
            up_x = St_Stitch_Data->para.ptconfig_para->s_param[f_index - 1].b_up.x;
            bottom_x = St_Stitch_Data->para.ptconfig_para->s_param[f_index - 1].b_bottom.x;
            roi_width = bottom_x - up_x + 1;
            stitch_w_tile = (roi_width + tile_size) / tile_size;
            ldc_data->var.TABLE_WIDTH_SUBSAMPLE = stitch_w_tile;
            ldc_data->var.TABLE_HEIGHT_SUBSAMPLE = St_Stitch_Data->para.ptconfig_para->s_param[f_index - 1].s_out_h_tile;
        }
        s_start_x = pre_width;
        s_width = roi_width;
        pre_width += s_width;
        error_state = ldc_split_process(ldc_data, St_Stitch_Data->f_stitch_map_x_Q15, St_Stitch_Data->f_stitch_map_y_Q15);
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
            psrc_img->uly_start = St_Stitch_Data->para.ptconfig_para->in_height;
        }
        psrc_img->ulwidth = St_Stitch_Data->para.ptconfig_para->in_width;
        psrc_img->ulheight = St_Stitch_Data->para.ptconfig_para->in_height;
        pdst_img->ulx_start = 0;
        pdst_img->uly_start = 0;
        pout_table->ulx_start = s_start_x;
        pout_table->uly_start = 0;
        pout_table->ulwidth = s_width;
        pout_table->ulheight = St_Stitch_Data->para.ptconfig_para->s_param[0].s_out_height;
        pdst_img->ulwidth = St_Stitch_Data->para.ptconfig_para->s_param[0].fs_out_width;
        pdst_img->ulheight = St_Stitch_Data->para.ptconfig_para->s_param[0].s_out_height;
        error_state = ldc_bin_gen(aptldc_bin_cfg, St_Stitch_Data);
        if (error_state != MI_EPTZ_ERR_NONE)
        {
            return error_state;
        }
        ldc_block_num = ldc_data->tile_num;
        ldc_bin_result->ldc_bin_ptr[f_index] = (LDC_BIN_HANDLE)aptldc_bin_cfg->pstheader;
        ldc_bin_result->ldc_bin_size[f_index] = sizeof(MHAL_MI_LDC_BIN_header_T) + sizeof(MHAL_LDC_HEADER_T) + ldc_block_num * sizeof(MHAL_LDC_BLK_CONFIG_T);
        pout_table->ulx_start = 0;
        pout_table->uly_start = 0;
        pout_table->ulwidth = St_Stitch_Data->para.ptconfig_para->in_width;
        pout_table->ulheight = St_Stitch_Data->para.ptconfig_para->in_height;
    }

    return error_state;
}
