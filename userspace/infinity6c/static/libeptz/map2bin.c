#include "map2bin.h"
#include "out_set.h"

int map2bin_out_init(eptz_data *aptrscData, mi_eptz_para *aptrsc_para)
{
    int err_state = MI_EPTZ_ERR_NONE;
    eptz_out_tile *ptrsc_out = &aptrscData->out_tile;
    eptz_image_data *ptdst_img = &aptrscData->dst_img;
    eptz_image_data *ptout_table = &aptrscData->out_table;
    int out_table_width;
    int out_table_height;
    int out_width_align;
    int out_height_align;
    int tile_size = aptrsc_para->ptconfig_para->grid_size;
    int avaliable_bit = -tile_size;

    out_set_map2bin(aptrsc_para, &ptrsc_out->flip_mode, ptdst_img, ptout_table);
    out_table_width = ptout_table->ulwidth;
    out_table_height = ptout_table->ulheight;
    ptrsc_out->tile_size = tile_size;
    out_width_align = (out_table_width + (tile_size - 1)) & avaliable_bit;
    out_height_align = (out_table_height + (tile_size - 1)) & avaliable_bit;
    ptrsc_out->out_width_tile = (out_width_align + ptrsc_out->tile_size) / ptrsc_out->tile_size;
    ptrsc_out->out_height_tile = (out_height_align + ptrsc_out->tile_size) / ptrsc_out->tile_size;
    ptrsc_out->out_width_tile_stride = ((ptrsc_out->out_width_tile + 1) >> 1) << 2;

    return err_state;
}

int map2bin_parameter_set(int view_index, eptz_data *apterpData)
{
    int error_state;
    mi_eptz_para *pterp_para = &apterpData->para;

    pterp_para->view_index = view_index;
    error_state = map2bin_out_init(apterpData, pterp_para);

    return error_state;
}

int map2bin_map_read(eptz_data *apterpData)
{
    int error_state;
    int bin_len;
    char *pscmapx_path = apterpData->pfile_path->mapx_path;
    char *pscmapy_path = apterpData->pfile_path->mapy_path;
    float *pfcmapx = apterpData->mapx_float;
    float *pfcmapy = apterpData->mapy_float;

    bin_len = apterpData->out_tile.out_width_tile * apterpData->out_tile.out_height_tile * sizeof(float);
    error_state = ldc_bin_read((unsigned char *)pfcmapx, bin_len, pscmapx_path);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;
    error_state = ldc_bin_read((unsigned char *)pfcmapy, bin_len, pscmapy_path);

    return error_state;
}

int map2bin_map_float2Q15(float *apmapx_f32, float *apmapy_f32, Q15 *apmapx_Q15, Q15 *apmapy_Q15, eptz_data *aptmap2binData)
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

int map2bin_process(eptz_data *apterpData)
{
    int map2bin_state;

    map2bin_state = map2bin_map_read(apterpData);
    if (map2bin_state != MI_EPTZ_ERR_NONE)
        return map2bin_state;
    map2bin_state = map2bin_map_float2Q15(apterpData->mapx_float, apterpData->mapy_float, apterpData->mapx_Q15, apterpData->mapy_Q15, apterpData);

    return map2bin_state;
}

int map2bin_map_gen(eptz_data *aptmap2binData)
{
    int error_state;
    eptz_data *map2binData = aptmap2binData;

    error_state = map2bin_process(map2binData);

    return error_state;
}
