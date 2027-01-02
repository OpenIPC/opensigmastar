#include <stdio.h>
#include "map2bin.h"
#include "neon.h"
#include "debug.h"
#include "ldc_bin.h"
#include "out_set.h"
#include "mi_eptz_linux.h"

int map2bin_out_init(eptz_data *aptrscData, mi_eptz_para *aptrsc_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_out_tile *out_tile = &aptrscData->out_tile;
    eptz_image_data *dst_img = &aptrscData->dst_img;
    eptz_image_data *out_table = &aptrscData->out_table;
    unsigned int width = 0;
    unsigned int height = 0;
    int grid_size = 0;
    int grid_size_h = 0;
    int grid_size_mask = 0;
    unsigned int grid_size_sum;
    unsigned int grid_size_sum2;

    grid_size = aptrsc_para->tconfig_para.grid_size;
    grid_size_mask = -grid_size;
    out_set_map2bin(aptrsc_para, &out_tile->flip_mode, dst_img, out_table);
    width = out_table->ulwidth;
    height = out_table->ulheight;
    out_tile->tile_size = grid_size;
    grid_size_h = aptrsc_para->tconfig_para.grid_size_h;
    out_tile->tile_size_h = grid_size_h;
    grid_size_sum = grid_size + (grid_size_mask & (grid_size + width - 1));
    grid_size_sum2 = grid_size + (grid_size_mask & (grid_size + height - 1));
    out_tile->out_width_tile = grid_size_sum / grid_size;
    out_tile->out_height_tile = grid_size_sum2 / grid_size;
    out_tile->out_width_tile_stride = (out_tile->out_width_tile + 1 >> 1) * 4;
    return ret;
}

int map2bin_parameter_set(int view_index, eptz_data *apterpData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *p_data = apterpData;

    p_data->para.view_index = view_index;
    ret = map2bin_out_init(apterpData, &p_data->para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int map2bin_map_read(eptz_data *aptmap2binData)
{
    int ret = MI_EPTZ_ERR_NONE;
    unsigned int size = 0;
    char *mapx_path = aptmap2binData->pfile_path->mapx_path;
    char *mapy_path = aptmap2binData->pfile_path->mapy_path;
    float *mapx_float = aptmap2binData->mapx_float;
    float *mapy_float = aptmap2binData->mapy_float;

    size = aptmap2binData->out_tile.out_width_tile * aptmap2binData->out_tile.out_height_tile * 4;
    ret = ldc_bin_read((unsigned char *)mapx_float, size, mapx_path);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = ldc_bin_read((unsigned char *)mapy_float, size, mapy_path);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int map2bin_process(eptz_data *aptmap2binData)
{
    int ret = MI_EPTZ_ERR_NONE;
    unsigned int size = 0;
    unsigned int size2;
    void *pfloatXmapAddr = aptmap2binData->para.tconfig_para.ptchnattr->pfloatXmapAddr;
    void *pfloatYmapAddr = aptmap2binData->para.tconfig_para.ptchnattr->pfloatYmapAddr;

    if (pfloatXmapAddr && pfloatYmapAddr)
    {
        size = aptmap2binData->out_tile.out_width_tile * aptmap2binData->out_tile.out_height_tile * 4;
        if (aptmap2binData->para.tconfig_para.ptchnattr->u32FloatXmapSize != size)
        {
            if (DEB_MSG_LEVL & 1)
            {
                printf("ERROR: xBin lenth is not correct:%d,%u.\n", size, aptmap2binData->para.tconfig_para.ptchnattr->u32FloatXmapSize);
            }
            return MI_EPTZ_ERR_LDC_BIN_READ;
        }
        if (aptmap2binData->para.tconfig_para.ptchnattr->u32FloatYmapSize == size)
        {
            goto L_46c;
        }
        if (DEB_MSG_LEVL & 1)
        {
            printf("ERROR: yBin lenth is not correct:%d,%u.\n", size, aptmap2binData->para.tconfig_para.ptchnattr->u32FloatYmapSize);
        }
        return MI_EPTZ_ERR_LDC_BIN_READ;
    }
    ret = map2bin_map_read(aptmap2binData);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    pfloatXmapAddr = aptmap2binData->mapx_float;
    pfloatYmapAddr = aptmap2binData->mapy_float;
L_46c:
    size2 = aptmap2binData->out_tile.out_width_tile * aptmap2binData->out_tile.out_height_tile;
    map2bin_map_float2Q15_neon(pfloatXmapAddr, pfloatYmapAddr, aptmap2binData->mapx_Q15, aptmap2binData->mapy_Q15, size2);
    return ret;
}

int map2bin_map_gen(eptz_data *aptmap2binData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *map2bin_data = aptmap2binData;

    ret = map2bin_process(map2bin_data);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
