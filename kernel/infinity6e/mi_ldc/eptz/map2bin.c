#include "map2bin.h"
#include "out_set.h"

int map2bin_out_init(eptz_data *aptrscData, mi_eptz_para *aptrsc_para)
{
    unsigned int grid = aptrsc_para->tconfig_para.grid_size;
    eptz_out_tile *ptout_tile = &aptrscData->out_tile;

    out_set_map2bin(aptrsc_para, &ptout_tile->flip_mode, &aptrscData->dst_img, &aptrscData->out_table);
    ptout_tile->tile_size = grid;
    ptout_tile->tile_size_h = aptrsc_para->tconfig_para.grid_size_h;
    ptout_tile->out_width_tile = EPTZ_TILE_NUM(aptrscData->out_table.ulwidth, grid);
    ptout_tile->out_height_tile = EPTZ_TILE_NUM(aptrscData->out_table.ulheight, grid);
    ptout_tile->out_width_tile_stride = ((ptout_tile->out_width_tile + 1) >> 1) << 2;

    return MI_EPTZ_ERR_NONE;
}

int map2bin_parameter_set(int view_index, eptz_data *apterpData)
{
    apterpData->para.view_index = view_index;

    return map2bin_out_init(apterpData, &apterpData->para);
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

int map2bin_process(eptz_data *aptmap2binData)
{
    int err_state;

    err_state = map2bin_map_read(aptmap2binData);
    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;

    return map2bin_map_float2Q15(aptmap2binData->mapx_float, aptmap2binData->mapy_float, aptmap2binData->mapx_Q15,
                                 aptmap2binData->mapy_Q15, aptmap2binData);
}

int map2bin_map_gen(eptz_data *aptmap2binData)
{
    return map2bin_process(aptmap2binData);
}
