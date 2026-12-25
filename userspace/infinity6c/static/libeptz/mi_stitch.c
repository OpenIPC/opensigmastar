#include <stdio.h>
#include <string.h>
#include "eptz.h"
#include "mi_stitch.h"
#include "stitch.h"

mi_eptz_err mi_stitch_config_parse(mi_eptz_config_param *tconfig_para)
{
    mi_eptz_err err_state = MI_EPTZ_ERR_NONE;
    char in_folder_path[512];
    char src_bin_path[1024];
    char bin_name[512] = "stitch_info.bin";
    int tile_size;
    int avaliable_bit;
    int width_align, height_align;
    int tmp_width;
    int f_index, f_thresh;
    int f_width = 0, f_height = 0;
    int x_align, y_align;
    int bin_size;
    FILE *READ;

    sprintf(in_folder_path, "%s", tconfig_para->path_name[PATH_IN_FOLDER]);
    sprintf(src_bin_path, "%s/%s", in_folder_path, bin_name);
    READ = fopen(src_bin_path, "rb");
    if (READ == NULL)
    {
        printf("Open stitch_info.bin error !!!\n");
        return MI_EPTZ_ERR_PARSE_STITCH_FAIL;
    }
    fseek(READ, 0, SEEK_END);
    bin_size = ftell(READ);
    if (bin_size != 184)
    {
        printf("Version of stitch tool error !!!\n");
        fclose(READ);
        return MI_EPTZ_ERR_PARSE_STITCH_FAIL;
    }
    fseek(READ, 0, SEEK_SET);
    fread(&tconfig_para->frame_cnt, sizeof(int), 1, READ);
    f_thresh = tconfig_para->frame_cnt;
    if (f_thresh > (int)(sizeof(tconfig_para->s_param) / sizeof(tconfig_para->s_param[0])))
    {
        printf("Frame count of stitch_info.bin error !!!\n");
        fclose(READ);
        return MI_EPTZ_ERR_PARSE_STITCH_FAIL;
    }
    fread(&tconfig_para->in_width, sizeof(int), 1, READ);
    fread(&tconfig_para->in_height, sizeof(int), 1, READ);
    fread(&tconfig_para->out_width, sizeof(int), 1, READ);
    fread(&tconfig_para->out_height, sizeof(int), 1, READ);
    fread(&tconfig_para->in_xc, sizeof(int), 1, READ);
    fread(&tconfig_para->in_yc, sizeof(int), 1, READ);
    fread(&tconfig_para->in_fisheye_radius, sizeof(int), 1, READ);
    fread(&tconfig_para->grid_size, sizeof(int), 1, READ);
    fread(&tconfig_para->pan_min, sizeof(int), 1, READ);
    fread(&tconfig_para->pan_max, sizeof(int), 1, READ);
    fread(&tconfig_para->tilt_min, sizeof(int), 1, READ);
    fread(&tconfig_para->tilt_max, sizeof(int), 1, READ);
    fread(&tconfig_para->zoom_min, sizeof(int), 1, READ);
    fread(&tconfig_para->zoom_max, sizeof(int), 1, READ);
    fread(&tconfig_para->s_param[0].pan, sizeof(int), 1, READ);
    fread(&tconfig_para->s_param[0].tilt, sizeof(int), 1, READ);
    fread(&tconfig_para->s_param[0].zoom_h, sizeof(int), 1, READ);
    fread(&tconfig_para->s_param[0].zoom_v, sizeof(int), 1, READ);
    fread(&tconfig_para->s_param[0].fc, sizeof(int), 1, READ);
    tile_size = tconfig_para->grid_size;
    avaliable_bit = -tile_size;
    for (f_index = 0; f_index < f_thresh; f_index++)
    {
        if (f_index == 0)
        {
            fread(tconfig_para->s_param[f_index].matrix_buf, sizeof(double), 9, READ);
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
            memcpy(tconfig_para->s_param[f_index].matrix_buf, tconfig_para->s_param[f_index - 1].matrix_buf, sizeof(tconfig_para->s_param[f_index].matrix_buf));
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

mi_eptz_err mi_stitch_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, ldc_bin_info *ldc_bin_result)
{
    eptz_data *pterpData = (eptz_data *)apteptz_handle;
    ldc_bin_mi_cfg tldc_bin_cfg;
    mi_eptz_err error_state;
    mi_eptz_para aptmi_stitch_para;
    int frame_cnt;
    int i;
    int pre_width = 0;

    aptmi_stitch_para.pan = pterpData->para.ptconfig_para->s_param[0].pan;
    aptmi_stitch_para.tilt = pterpData->para.ptconfig_para->s_param[0].tilt;
    aptmi_stitch_para.zoom_h = pterpData->para.ptconfig_para->s_param[0].zoom_h;
    aptmi_stitch_para.zoom_v = pterpData->para.ptconfig_para->s_param[0].zoom_v;
    pterpData->para.fc = pterpData->para.ptconfig_para->s_param[0].fc;
    error_state = stitch_parameter_set(0, aptmi_stitch_para.pan, aptmi_stitch_para.tilt, aptmi_stitch_para.zoom_h, aptmi_stitch_para.zoom_v, pterpData);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;
    error_state = stitch_map_gen(pterpData, &tldc_bin_cfg, ldc_bin_result);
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
