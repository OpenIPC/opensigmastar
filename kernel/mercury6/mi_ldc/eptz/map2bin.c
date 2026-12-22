#include "map2bin.h"
#include "debug.h"
#include "out_set.h"

int map2bin_out_init(eptz_data *aptrscData, mi_eptz_para *aptrsc_para)
{
    unsigned int grid = aptrsc_para->tconfig_para.grid_size;
    unsigned int grid_h = aptrsc_para->tconfig_para.grid_size_h;
    eptz_out_tile *ptout_tile = &aptrscData->out_tile;

    out_set_map2bin(aptrsc_para, &ptout_tile->flip_mode, &aptrscData->dst_img, &aptrscData->out_table);
    ptout_tile->tile_size = grid;
    ptout_tile->tile_size_h = grid_h;
    ptout_tile->out_width_tile = EPTZ_TILE_NUM(aptrscData->out_table.ulwidth, grid);
    ptout_tile->out_height_tile = EPTZ_TILE_NUM(aptrscData->out_table.ulheight, grid_h);
    ptout_tile->out_width_tile_stride = ((ptout_tile->out_width_tile + 1) >> 1) << 2;

    return MI_EPTZ_ERR_NONE;
}

int map2bin_parameter_set(int view_index, eptz_data *apterpData)
{
    apterpData->para.view_index = view_index;

    return map2bin_out_init(apterpData, &apterpData->para);
}

int map2bin_map_read(eptz_data *aptmap2binData)
{
    file_path_data *ptfile_path = aptmap2binData->pfile_path;
    int map_len = aptmap2binData->out_tile.out_height_tile * aptmap2binData->out_tile.out_width_tile * 4;
    int err_state;

    err_state = ldc_bin_read((unsigned char *)aptmap2binData->mapx_float, map_len, ptfile_path->mapx_path);
    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;

    return ldc_bin_read((unsigned char *)aptmap2binData->mapy_float, map_len, ptfile_path->mapy_path);
}

int map2bin_map_float2Q15(float *mapx_float, float *mapy_float, Q15 *mapx_Q15, Q15 *mapy_Q15, eptz_data *aptmap2binData)
{
    int map_size = aptmap2binData->out_tile.out_height_tile * aptmap2binData->out_tile.out_width_tile;
    int i;

    for (i = 0; i < map_size; i++)
    {
        mapx_Q15[i] = FloatoQ15(mapx_float[i]);
        mapy_Q15[i] = FloatoQ15(mapy_float[i]);
    }

    return MI_EPTZ_ERR_NONE;
}

int map2bin_process(eptz_data *aptmap2binData)
{
    mi_eptz_chnattr_t *ptchnattr = aptmap2binData->para.tconfig_para.ptchnattr;
    unsigned int map_len = aptmap2binData->out_tile.out_height_tile * aptmap2binData->out_tile.out_width_tile * 4;
    int err_state;

    if (ptchnattr != NULL && ptchnattr->pXmapAddr != NULL && ptchnattr->pYmapAddr != NULL)
    {
        if (ptchnattr->u32XmapSize != map_len || ptchnattr->u32YmapSize != map_len)
        {
            EPTZ_ERR("ERROR: displacement map length is not correct:%u, x %u, y %u.\n", map_len, ptchnattr->u32XmapSize,
                     ptchnattr->u32YmapSize);
            return MI_EPTZ_ERR_LDC_BIN_READ;
        }

        return map2bin_map_float2Q15(ptchnattr->pXmapAddr, ptchnattr->pYmapAddr, aptmap2binData->mapx_Q15,
                                     aptmap2binData->mapy_Q15, aptmap2binData);
    }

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
