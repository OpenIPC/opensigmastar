#include <stdio.h>
#include <string.h>
#include "eis_map.h"

#define EMAP_LUT_SIZE 20482
#define EMAP_EIS_SPLIT_SIZE 136044
#define EMAP_POS_X_SIZE 84
#define EMAP_POS_Y_SIZE 64
#define EMAP_LEN_ALIGN(len) (((len) + 3) & -4)

int emap_buffer_malloc(buf_handle *handle, unsigned int size, void **addr)
{
    unsigned int now = handle->malloc_address_now;

    handle->malloc_address_now = (now + size + 3) & -4;
    if (handle->working_buf_len < handle->malloc_address_now)
    {
        *addr = NULL;
        return -1;
    }
    *addr = handle->working_buf + now;
    return 0;
}

static int undist_buffer_needed(emap_config_param *config)
{
    return config->crop_en || (config->ldc_mode == LDC_MODE_RSC && !config->ldc_eis_split) || config->ldc_mode == EMAP_MODE_PANINI;
}

static int zoom_buffer_needed(emap_config_param *config)
{
    return config->calib_type == EMAP_CALIB_ZOOM && (config->ldc_mode == LDC_MODE_1R || config->ldc_mode == LDC_MODE_RSC);
}

int emap_working_buffer_size(emap_config_param *config)
{
    int grid = config->grid_size;
    int grid_h = config->grid_size_h;
    int map_width = 0;
    int map_height = 0;
    int size = sizeof(emap_data);
    int map_size;
    int num;

    config->out_width_tile = EMAP_TILE_NUM(config->out_width, grid);
    config->out_height_tile = EMAP_TILE_NUM(config->out_height, grid_h);
    if (config->ldc_mode == LDC_MODE_RSC)
    {
        if (!EMAP_NO_CALIB(config->calib_type))
        {
            map_width = config->map_width * config->map_ratio;
            map_height = config->map_height * config->map_ratio;
        }
    }
    else if (config->ldc_mode == EMAP_MODE_PANINI)
    {
        map_width = config->map_width;
        map_height = config->map_height;
    }
    config->map_width_tile = EMAP_TILE_NUM(map_width, grid);
    config->map_height_tile = EMAP_TILE_NUM(map_height, grid_h);
    map_size = config->out_width_tile * config->out_height_tile * 4;
    size += 2 * map_size;
    if (undist_buffer_needed(config))
    {
        size += 2 * map_size + 2 * (config->map_width_tile * config->map_height_tile * 4);
    }
    if (config->ldc_mode == LDC_MODE_RSC && config->ldc_eis_split == 1)
    {
        size += EMAP_EIS_SPLIT_SIZE;
    }
    if (zoom_buffer_needed(config))
    {
        num = *(int *)config->ptchnattr->pCalibPolyBinAddr;
        size += num * (int)(sizeof(emap_poly *) + sizeof(emap_poly));
        if (num > 0)
        {
            size += num * 2 * EMAP_LEN_ALIGN(EMAP_LUT_SIZE);
        }
    }
    else
    {
        size += 2 * EMAP_LEN_ALIGN(EMAP_LUT_SIZE);
    }
    size += EMAP_MAX_TILE * sizeof(emap_split_tile) + EMAP_POS_X_SIZE + EMAP_POS_Y_SIZE + sizeof(emap_file_path);
    if (config->ldc_mode == LDC_MODE_MAP2BIN)
    {
        size += 2 * map_size;
    }
    return size + 2 * config->out_height_tile * 4;
}

emap_data *emap_working_buffer_set(void *buf, int buf_len, emap_config_param *config)
{
    int width = config->out_width_tile;
    int height = config->out_height_tile;
    int undist_size = config->map_width_tile * config->map_height_tile * 4;
    int map_size = width * height * 4;
    unsigned int fail = 0;
    emap_data *data;
    emap_world2cam *w2c;
    emap_poly *poly;
    buf_handle handle;
    void *addr;
    int num;
    int i;

    handle.working_buf = buf;
    handle.working_buf_len = buf_len;
    handle.malloc_address_now = 0;
    fail |= emap_buffer_malloc(&handle, sizeof(emap_data), &addr);
    data = addr;
    memset(data, 0, sizeof(emap_data));
    w2c = &data->world2cam_data;
    fail |= emap_buffer_malloc(&handle, map_size, &addr);
    data->mapx_Q15 = addr;
    fail |= emap_buffer_malloc(&handle, map_size, &addr);
    data->mapy_Q15 = addr;
    if (undist_buffer_needed(config))
    {
        fail |= emap_buffer_malloc(&handle, map_size, &addr);
        data->posmap_x_Q15 = addr;
        fail |= emap_buffer_malloc(&handle, map_size, &addr);
        data->posmap_y_Q15 = addr;
        fail |= emap_buffer_malloc(&handle, undist_size, &addr);
        data->undist_mapx_Q15 = addr;
        fail |= emap_buffer_malloc(&handle, undist_size, &addr);
        data->undist_mapy_Q15 = addr;
    }
    if (config->ldc_mode == LDC_MODE_RSC && config->ldc_eis_split == 1)
    {
        fail |= emap_buffer_malloc(&handle, EMAP_EIS_SPLIT_SIZE, &addr);
        data->peis_split = addr;
    }
    if (zoom_buffer_needed(config))
    {
        num = *(int *)config->ptchnattr->pCalibPolyBinAddr;
        w2c->poly_num = num;
        fail |= emap_buffer_malloc(&handle, num * sizeof(emap_poly *), &addr);
        w2c->ppoly = addr;
        fail |= emap_buffer_malloc(&handle, num * sizeof(emap_poly), &addr);
        poly = addr;
        w2c->ppoly[0] = poly;
        for (i = 0; i < num; i++)
        {
            w2c->ppoly[i] = &poly[i];
            poly[i].ptchnattr = config->ptchnattr;
            fail |= emap_buffer_malloc(&handle, EMAP_LUT_SIZE, &addr);
            poly[i].trdu0.ptmap = addr;
            fail |= emap_buffer_malloc(&handle, EMAP_LUT_SIZE, &addr);
            poly[i].trdu1.ptmap = addr;
        }
    }
    else
    {
        fail |= emap_buffer_malloc(&handle, EMAP_LUT_SIZE, &addr);
        w2c->ldc_poly.trdu0.ptmap = addr;
        fail |= emap_buffer_malloc(&handle, EMAP_LUT_SIZE, &addr);
        w2c->ldc_poly.trdu1.ptmap = addr;
    }
    fail |= emap_buffer_malloc(&handle, EMAP_MAX_TILE * sizeof(emap_split_tile), &addr);
    data->split.ptile = addr;
    fail |= emap_buffer_malloc(&handle, EMAP_POS_X_SIZE, &addr);
    data->split.pos_x[0] = addr;
    fail |= emap_buffer_malloc(&handle, EMAP_POS_Y_SIZE, &addr);
    data->split.pos_y[0] = addr;
    fail |= emap_buffer_malloc(&handle, sizeof(emap_file_path), &addr);
    data->pfile_path = addr;
    if (config->ldc_mode == LDC_MODE_MAP2BIN)
    {
        fail |= emap_buffer_malloc(&handle, map_size, &addr);
        data->in_mapx_Q15 = addr;
        fail |= emap_buffer_malloc(&handle, map_size, &addr);
        data->in_mapy_Q15 = addr;
    }
    data->error_state = fail ? MI_EPTZ_ERR_OUT_OF_MEMORY : MI_EPTZ_ERR_NONE;
    if (config->ldc_mode == LDC_MODE_RSC && !EMAP_NO_CALIB(config->calib_type))
    {
        config->map_height_tile = EMAP_TILE_NUM(config->map_height, config->grid_size_h);
        config->map_width_tile = EMAP_TILE_NUM(config->map_width, config->grid_size);
    }
    emap_buffer_malloc(&handle, height * 4, &addr);
    data->split.line_max = addr;
    emap_buffer_malloc(&handle, height * 4, &addr);
    data->split.line_min = addr;
    return data;
}

int emap_delta_Q15_size(emap_split_tile *tile, int tile_num)
{
    int size = 0;
    int i;

    if (tile_num >= EMAP_MAX_TILE)
    {
        puts("[ERR] eptz_delta_Q15_size_calculate: Over max tile number");
        return -1;
    }
    for (i = 0; i < tile_num; i++)
    {
        size += (tile[i].delta_size & -4) * 2;
    }
    return size;
}

int emap_delta_size(emap_split_tile *tile, int tile_num, int eis_split)
{
    int size = 0;
    int i;

    if (eis_split)
    {
        return 0;
    }
    if (tile_num >= EMAP_MAX_TILE)
    {
        puts("[ERR] eptz_delta_size_calculate: Over max tile number");
        return -1;
    }
    for (i = 0; i < tile_num; i++)
    {
        size += tile[i].delta_size;
    }
    return size;
}

int emap_bin_size(emap_split_tile *tile, int tile_num, int eis_split)
{
    int size = (emap_delta_size(tile, tile_num, eis_split) + 31) & -32;

    if (size < 0)
    {
        return -1;
    }
    return tile_num * 64 + 96 + size;
}
