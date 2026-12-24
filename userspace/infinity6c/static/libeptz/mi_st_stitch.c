#include <stdio.h>
#include <string.h>
#include "eptz.h"
#include "mi_st_stitch.h"
#include "st_stitch.h"

mi_eptz_err mi_st_stitch_config_parse(mi_eptz_config_param *tconfig_para)
{
    mi_eptz_err err_state = MI_EPTZ_ERR_NONE;
    char in_folder_path[512];
    char src_bin_path[1024];
    char bin_name[512] = "st_stitch_info.bin";
    int tile_size;
    int avaliable_bit;
    int width_align, height_align;
    int tmp_width;
    int f_index, f_thresh;
    int f_width = 0, f_height = 0;
    int x_align, y_align;
    FILE *READ;

    sprintf(in_folder_path, "%s", tconfig_para->path_name[PATH_IN_FOLDER]);
    sprintf(src_bin_path, "%s/%s", in_folder_path, bin_name);
    READ = fopen(src_bin_path, "rb");
    if (READ == NULL)
    {
        printf("Open st_stitch_info.bin error and the path = %s!!!\n", src_bin_path);
        err_state = MI_EPTZ_ERR_PARSE_STITCH_FAIL;
        return err_state;
    }
    tconfig_para->frame_cnt = 2;
    f_thresh = 2;
    tile_size = tconfig_para->grid_size;
    if (!(tile_size == 8 || tile_size == 16 || tile_size == 32))
    {
        tile_size = 16;
        tconfig_para->grid_size = tile_size;
    }
    avaliable_bit = -tile_size;
    if (tconfig_para->hw_mode == -1)
    {
        tconfig_para->hw_mode = 3;
    }
    for (f_index = 0; f_index < f_thresh; f_index++)
    {
        if (f_index == 0)
        {
            fread(&tconfig_para->in_width, sizeof(int), 1, READ);
            fread(&tconfig_para->in_height, sizeof(int), 1, READ);
            fread(&tconfig_para->out_width, sizeof(int), 1, READ);
            fread(&tconfig_para->out_height, sizeof(int), 1, READ);
            fread(&tconfig_para->s_param[f_index].b_up.x, sizeof(int), 1, READ);
            fread(&tconfig_para->s_param[f_index].b_up.y, sizeof(int), 1, READ);
            fread(&tconfig_para->s_param[f_index].b_bottom.x, sizeof(int), 1, READ);
            fread(&tconfig_para->s_param[f_index].b_bottom.y, sizeof(int), 1, READ);
            fread(&tconfig_para->s_param[f_index].i_up.x, sizeof(int), 1, READ);
            fread(&tconfig_para->s_param[f_index].i_up.y, sizeof(int), 1, READ);
            fread(&tconfig_para->s_param[f_index].i_bottom.x, sizeof(int), 1, READ);
            fread(&tconfig_para->s_param[f_index].i_bottom.y, sizeof(int), 1, READ);
            width_align = (tconfig_para->s_param[f_index].b_up.x + (tile_size - 1)) & avaliable_bit;
            tconfig_para->s_param[f_index].b_up.x = width_align;
            height_align = (tconfig_para->s_param[f_index].i_up.y + (tile_size - 1)) & avaliable_bit;
            tconfig_para->s_param[f_index].b_up.y = height_align;
            tmp_width = tconfig_para->s_param[f_index].b_bottom.x - width_align + 1;
            tmp_width = (tmp_width + (tile_size - 1)) & avaliable_bit;
            tconfig_para->s_param[f_index].b_bottom.x = tmp_width + width_align - 1;
            x_align = (tconfig_para->s_param[f_index].i_up.x + (tile_size - 1)) & avaliable_bit;
            y_align = height_align;
            tconfig_para->s_param[f_index].i_up.y = y_align;
            f_width = tconfig_para->s_param[f_index].b_bottom.x - x_align + 1;
            f_height = tconfig_para->s_param[f_index].i_bottom.y - y_align + 1;
            x_align = (f_width - (tile_size - 1)) & avaliable_bit;
            tconfig_para->s_param[f_index].s_out_width = x_align;
            tconfig_para->s_param[f_index].i_up.x = tconfig_para->s_param[f_index].b_bottom.x - x_align + 1;
            y_align = (f_height - (tile_size - 1)) & avaliable_bit;
            tconfig_para->s_param[f_index].s_out_height = y_align;
            tconfig_para->s_param[f_index].b_bottom.y = tconfig_para->s_param[f_index].b_up.y + y_align - 1;
            f_width = tconfig_para->s_param[f_index].b_bottom.x - tconfig_para->s_param[f_index].i_up.x + 1;
            f_height = tconfig_para->s_param[f_index].b_bottom.y - tconfig_para->s_param[f_index].b_up.y + 1;
        }
        else
        {
            tconfig_para->s_param[f_index].b_up.x = tconfig_para->s_param[f_index - 1].b_up.x;
            tconfig_para->s_param[f_index].b_up.y = tconfig_para->s_param[f_index - 1].b_up.y;
            tconfig_para->s_param[f_index].b_bottom.x = tconfig_para->s_param[f_index - 1].b_bottom.x;
            tconfig_para->s_param[f_index].b_bottom.y = tconfig_para->s_param[f_index - 1].b_bottom.y;
            tconfig_para->s_param[f_index].i_up.x = tconfig_para->s_param[f_index - 1].i_up.x;
            tconfig_para->s_param[f_index].i_up.y = tconfig_para->s_param[f_index - 1].i_up.y;
            tconfig_para->s_param[f_index].i_bottom.x = tconfig_para->s_param[f_index - 1].i_bottom.x;
            tconfig_para->s_param[f_index].i_bottom.y = tconfig_para->s_param[f_index - 1].i_bottom.y;
            tmp_width = tconfig_para->s_param[f_index].i_bottom.x - tconfig_para->s_param[f_index].b_up.x + 1;
            f_height = tconfig_para->s_param[f_index].b_bottom.y - tconfig_para->s_param[f_index].b_up.y + 1;
            tconfig_para->s_param[f_index].s_out_height = f_height;
            x_align = (tmp_width - (tile_size - 1)) & avaliable_bit;
            tconfig_para->s_param[f_index].s_out_width = x_align;
            tconfig_para->s_param[f_index].i_bottom.x = tconfig_para->s_param[f_index].b_up.x + x_align - 1;
            tconfig_para->s_param[f_index - 1].i_bottom.x = tconfig_para->s_param[f_index].i_bottom.x;
            f_width = f_width + tconfig_para->s_param[f_index].i_bottom.x - tconfig_para->s_param[f_index].b_up.x + 1;
        }
    }
    for (f_index = f_thresh - 1; f_index >= 0; f_index--)
    {
        tconfig_para->s_param[f_index].fs_out_width = f_width;
        tconfig_para->s_param[f_index].fs_out_height = f_height;
    }
    fclose(READ);

    return err_state;
}

mi_eptz_err mi_st_stitch_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, ldc_bin_info *ldc_bin_result)
{
    eptz_data *pterpData = (eptz_data *)apteptz_handle;
    ldc_bin_mi_cfg tldc_bin_cfg;
    mi_eptz_err error_state;
    int frame_cnt;
    int i;
    int pre_width = 0;

    error_state = st_stitch_parameter_set(0, pterpData);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;
    error_state = st_stitch_map_gen(pterpData, &tldc_bin_cfg, ldc_bin_result);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;
    frame_cnt = pterpData->para.ptconfig_para->frame_cnt;
    for (i = 0; i <= frame_cnt; i++)
    {
        ldc_bin_result->region_info[i].x_info = pre_width;
        ldc_bin_result->region_info[i].y_info = 0;
        if (i == 0)
        {
            ldc_bin_result->region_info[i].r_width = pterpData->para.ptconfig_para->s_param[0].s_out_width;
            ldc_bin_result->region_info[i].r_height = pterpData->para.ptconfig_para->s_param[0].s_out_height;
        }
        else if (i == 1)
        {
            ldc_bin_result->region_info[i].r_width = pterpData->para.ptconfig_para->s_param[1].i_bottom.x - pterpData->para.ptconfig_para->s_param[1].b_bottom.x;
            ldc_bin_result->region_info[i].r_height = pterpData->para.ptconfig_para->s_param[1].s_out_height;
        }
        else
        {
            ldc_bin_result->region_info[i].r_width = pterpData->para.ptconfig_para->s_param[i - 1].b_bottom.x - pterpData->para.ptconfig_para->s_param[i - 1].b_up.x + 1;
            ldc_bin_result->region_info[i].r_height = pterpData->para.ptconfig_para->s_param[i - 1].s_out_height;
        }
        pre_width += ldc_bin_result->region_info[i].r_width;
    }

    return error_state;
}
