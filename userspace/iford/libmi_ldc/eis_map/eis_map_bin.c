#include <stdio.h>
#include <stdlib.h>
#include "eis_map.h"

#define EMAP_ALIGN(len, align) ((len) + ((align) - (len) % (align)) % (align))

static int bin_buffer_set(void *buf, int buf_len, emap_split_tile *tile, int tile_num, emap_bin *bin, int eis_split)
{
    unsigned int fail = 0;
    unsigned int len;
    int size;
    int i;
    void *addr;
    buf_handle handle;

    handle.working_buf = buf;
    handle.working_buf_len = buf_len;
    handle.malloc_address_now = 0;
    fail |= emap_buffer_malloc(&handle, 32, &addr);
    bin->pstheader = addr;
    fail |= emap_buffer_malloc(&handle, 64, &addr);
    bin->header = addr;
    fail |= emap_buffer_malloc(&handle, tile_num * 64, &addr);
    bin->blk_config = addr;
    size = emap_delta_size(tile, tile_num, eis_split);
    if (size < 0)
    {
        return MI_EPTZ_ERR_BIN_SIZE_CALCULATE;
    }
    fail |= emap_buffer_malloc(&handle, size, &addr);
    bin->delta_tbl = addr;
    for (i = 0; i < tile_num; i++)
    {
        len = tile[i].delta_size & -4;
        fail |= emap_buffer_malloc(&handle, len, &addr);
        tile[i].delta_mapx_Q15 = addr;
        fail |= emap_buffer_malloc(&handle, len, &addr);
        tile[i].delta_mapy_Q15 = addr;
    }
    return fail ? MI_EPTZ_ERR_OUT_OF_MEMORY_BIN : MI_EPTZ_ERR_NONE;
}

static void header_set(MHAL_LDC_HEADER_T *header, emap_data *data)
{
    header->u32Id = data->para.view_index;
    header->u32NumRuns = data->split.tile_num;
    header->stLdcInImage.u16StartX = data->src_img.x_start;
    header->stLdcInImage.u16StartY = data->src_img.y_start;
    header->stLdcInImage.u16Width = data->src_img.width;
    header->stLdcInImage.u16Height = data->src_img.height;
    header->stLdcOutImage.u16StartX = data->dst_img.x_start + data->out_table.x_start;
    header->stLdcOutImage.u16StartY = data->dst_img.y_start + data->out_table.y_start;
    header->stLdcOutImage.u16Width = data->out_table.width;
    header->stLdcOutImage.u16Height = data->out_table.height;
    header->stSclOutImage.u16StartX = data->dst_img.x_start;
    header->stSclOutImage.u16StartY = data->dst_img.y_start;
    header->stSclOutImage.u16Width = data->dst_img.width;
    header->stSclOutImage.u16Height = data->dst_img.height;
}

static short delta_round(Q15 delta)
{
    return delta < 0 ? -(short)((1024 - delta) >> 11) : (short)((delta + 1024) >> 11);
}

static void delta_convert(MHAL_LDC_DELTA_TBL_ENTRY_T *table, int width, int height, Q15 *mapx, Q15 *mapy)
{
    MHAL_LDC_DELTA_TBL_ENTRY_T *out;
    int i;
    int j;

    for (i = 0; i < height; i += 2)
    {
        for (j = 0; j < width / 2; j++)
        {
            out = &table[(i / 2 * (width / 2) + j) * 4];
            out[3].u16DeltaY = delta_round(mapy[i * width + 2 * j]);
            out[3].u16DeltaX = delta_round(mapx[i * width + 2 * j]);
            out[2].u16DeltaY = delta_round(mapy[i * width + 2 * j + 1]);
            out[2].u16DeltaX = delta_round(mapx[i * width + 2 * j + 1]);
            out[1].u16DeltaY = delta_round(mapy[(i + 1) * width + 2 * j]);
            out[1].u16DeltaX = delta_round(mapx[(i + 1) * width + 2 * j]);
            out[0].u16DeltaY = delta_round(mapy[(i + 1) * width + 2 * j + 1]);
            out[0].u16DeltaX = delta_round(mapx[(i + 1) * width + 2 * j + 1]);
        }
    }
}

static int block_set(MHAL_LDC_BLK_CONFIG_T *blk, emap_split_tile *tile, emap_split *split)
{
    int width = EMAP_ALIGN(split->TABLE_WIDTH, split->OUT_IMG_ALIGN_X);
    int height = EMAP_ALIGN(split->TABLE_HEIGHT, split->OUT_IMG_ALIGN_Y);

    blk->stInBlock.u16StartX = tile->bb.x;
    blk->stInBlock.u16StartY = tile->bb.y;
    blk->stInBlock.u16Width = tile->bb.w;
    blk->stInBlock.u16Height = tile->bb.h;
    blk->stSclBlock.u16StartX = tile->tile.x0 * split->STEPMODNUM;
    blk->stSclBlock.u16StartY = tile->tile.y0 * split->STEPMODNUM_H;
    blk->stSclBlock.u16Width = (tile->tile.w - 1) * split->STEPMODNUM;
    blk->stSclBlock.u16Height = (tile->tile.h - 1) * split->STEPMODNUM_H;
    blk->u32MinInputLineNum = 0;
    blk->u32MinOutputLineNum = 0;
    blk->u8DirectInv = 0;
    if (blk->stSclBlock.u16StartX >= width || blk->stSclBlock.u16StartY >= height)
    {
        return MI_EPTZ_ERR_OUT_SIZE_ALIGN;
    }
    if (blk->stSclBlock.u16StartX + blk->stSclBlock.u16Width > width)
    {
        blk->stSclBlock.u16Width = width - blk->stSclBlock.u16StartX;
    }
    if (blk->stSclBlock.u16StartY + blk->stSclBlock.u16Height > height)
    {
        blk->stSclBlock.u16Height = height - blk->stSclBlock.u16StartY;
    }
    blk->stOutBlock.u16StartX = 0;
    blk->stOutBlock.u16StartY = 0;
    blk->stOutBlock.u16Width = blk->stSclBlock.u16Width;
    blk->stOutBlock.u16Height = blk->stSclBlock.u16Height;
    blk->stDeltaBase.u8DeltaBaseX = split->DeltaX_base;
    blk->stDeltaBase.u8DeltaBaseY = split->DeltaY_base;
    blk->stDeltaDesc.u32Offset = tile->delta_offset + split->delta_base;
    blk->stDeltaDesc.u32Size = tile->delta_size;
    blk->stMaskDesc.u32Offset = tile->mask_offset + split->mask_base;
    blk->stMaskDesc.u32Size = tile->mask_size;
    return MI_EPTZ_ERR_NONE;
}

static void delta_set(emap_bin *bin, emap_split_tile *tile, emap_split *split)
{
    MHAL_MI_LDC_BIN_header_T *header = bin->pstheader;
    MHAL_LDC_DELTA_TBL_ENTRY_T *table;
    int num = bin->header->u32NumRuns;
    int table_mode = header->table_mode;
    int i;

    for (i = 0; i < num; i++)
    {
        table = (MHAL_LDC_DELTA_TBL_ENTRY_T *)((char *)header + bin->blk_config[i].stDeltaDesc.u32Offset);
        if (!table_mode)
        {
            delta_convert(table, split->X_SHIFTTABLEORI_LEN, split->Y_SHIFTTABLEORI_LEN, tile[i].delta_mapx_Q15, tile[i].delta_mapy_Q15);
        }
        else
        {
            delta_convert(table, tile[i].delta_width, tile[i].delta_height, tile[i].delta_mapx_Q15, tile[i].delta_mapy_Q15);
        }
    }
}

static int bin_init(emap_bin *bin, emap_data *data, void *buf)
{
    emap_split *split = &data->split;
    int tile_num = split->tile_num;
    int size;
    int ret;

    size = emap_bin_size(split->ptile, tile_num, data->para.config.ldc_eis_split);
    size += emap_delta_Q15_size(split->ptile, tile_num);
    split->mask_base = 0;
    split->delta_base = split->tile_num * 64 + 96;
    if (!buf)
    {
        buf = malloc(size);
    }
    ret = bin_buffer_set(buf, size, split->ptile, split->tile_num, bin, data->para.config.ldc_eis_split);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    bin->pstheader->mode = data->para.config.ldc_mode;
    bin->pstheader->table_mode = data->para.config.table_mode;
    bin->pstheader->ldc_eis_sel = data->para.config.ldc_eis_split;
    header_set(bin->header, data);
    return MI_EPTZ_ERR_NONE;
}

static int tile_gen(emap_bin *bin, emap_data *data, int tile_index, int pos_index)
{
    emap_split *split = &data->split;
    emap_split_tile *tile = &split->ptile[tile_index];
    MHAL_LDC_BLK_CONFIG_T *blk = &bin->blk_config[tile_index];
    int ret;

    if (!data->para.config.ldc_eis_split)
    {
        if (!bin->pstheader->table_mode)
        {
            ret = emap_split_delta_map(split, data->mapx_Q15, data->mapy_Q15, tile, pos_index);
        }
        else
        {
            ret = emap_split_delta_map_per_pixel(split, data->mapx_Q15, data->mapy_Q15, tile);
        }
        if (ret != MI_EPTZ_ERR_NONE)
        {
            printf("Fail to convert to delta/pos map.");
            return ret;
        }
    }
    ret = block_set(blk, tile, split);
    if (ret == MI_EPTZ_ERR_NONE)
    {
        blk->stSclBlock.u16StartX += data->out_table.x_start;
        blk->stSclBlock.u16StartY += data->out_table.y_start;
    }
    return ret;
}

static void pos_index_reset(int *index)
{
    if (*index > 0)
    {
        *index = 0;
    }
}

int emap_bin_gen(emap_data *data, emap_bin *bin, void **ppbin_buf)
{
    emap_split *split = &data->split;
    emap_split_tile *tile;
    int deb_state = split->deb_state;
    int pos_index = 0;
    int ret;
    int i;

    ret = bin_init(bin, data, *ppbin_buf);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    for (i = 0; i < split->tile_num; i++)
    {
        pos_index_reset(&pos_index);
        tile = &split->ptile[i];
        tile->scale_x = 1;
        tile->scale_y = 1;
        tile->scale_tile = tile->tile;
        if (deb_state & 0x20)
        {
            printf("[debug] ldc_split_process(), ldc_data->ptile[i].tile.x0 = %d\n", tile->tile.x0);
            printf("[debug] ldc_split_process(), ldc_data->ptile[i].tile.y0 = %d\n", tile->tile.y0);
            printf("[debug] ldc_split_process(), ldc_data->ptile[i].tile.w = %d\n", tile->tile.w);
            printf("[debug] ldc_split_process(), ldc_data->ptile[i].tile.h = %d\n", tile->tile.h);
            printf("[debug] ldc_split_process(), ldc_data->ptile[i].bb.x = %d\n", tile->bb.x);
            printf("[debug] ldc_split_process(), ldc_data->ptile[i].bb.y = %d\n", tile->bb.y);
            printf("[debug] ldc_split_process(), ldc_data->ptile[i].bb.w = %d\n", tile->bb.w);
            printf("[debug] ldc_split_process(), ldc_data->ptile[i].bb.h = %d\n", tile->bb.h);
        }
        if (deb_state & 2)
        {
            printf("[DEBUG] deb_state: %d\n", 1041);
        }
        ret = tile_gen(bin, data, i, pos_index);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        pos_index++;
    }
    if (!data->para.config.ldc_eis_split)
    {
        delta_set(bin, split->ptile, split);
    }
    return MI_EPTZ_ERR_NONE;
}
