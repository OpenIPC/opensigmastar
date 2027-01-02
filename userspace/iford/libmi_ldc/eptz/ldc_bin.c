#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ldc_bin.h"
#include "buffer.h"
#include "debug.h"
#include "eptz.h"
#include "ldc_split.h"
#include "q15.h"

void ldc_bin_locate_buffer_ptr(unsigned char *apucbin_buf, ldc_bin_mi_cfg *ptldc_bin_cfg)
{
    void *ucbin_buf = apucbin_buf;

    ptldc_bin_cfg->pstheader = ucbin_buf;
    ucbin_buf += 32;
    ptldc_bin_cfg->stldc_bin.header = ucbin_buf;
    ucbin_buf += 64;
    ptldc_bin_cfg->stldc_bin.blk_config = ucbin_buf;
}

int ldc_bin_get_buffer_ptr(unsigned char *apucWorking_buf_ptr, int alWorking_buf_len, ldc_split_tile *aptile, int blk_num, ldc_bin_mi_cfg *ptldc_bin_cfg, int eis_split)
{
    int v8 = 0;
    int ret = MI_EPTZ_ERR_NONE;
    int i;
    int size;
    unsigned int delta_size_and;
    ldc_split_tile *ile_sum;
    void *addr;
    buf_handle buf_data;

    buf_data.working_buf = apucWorking_buf_ptr;
    buf_data.working_buf_len = alWorking_buf_len;
    buf_data.malloc_address_now = 0;
    v8 |= buffer_malloc(&buf_data, 32, &addr);
    ptldc_bin_cfg->pstheader = addr;
    v8 |= buffer_malloc(&buf_data, 64, &addr);
    ptldc_bin_cfg->stldc_bin.header = addr;
    v8 |= buffer_malloc(&buf_data, blk_num * 64, &addr);
    ptldc_bin_cfg->stldc_bin.blk_config = addr;
    i = 0;
    size = 0;
    delta_size_and = 0;
    size = eptz_delta_size_calculate(aptile, blk_num, eis_split);
    if (size < 0)
    {
        ret = MI_EPTZ_ERR_BIN_SIZE_CALCULATE;
        return ret;
    }
    v8 |= buffer_malloc(&buf_data, size, &addr);
    ptldc_bin_cfg->stldc_bin.delta_tbl = addr;
    v8 |= buffer_malloc(&buf_data, blk_num * 256, &addr);
    ptldc_bin_cfg->stldc_bin.mask_tbl = addr;
    if (!eis_split)
    {
        for (i = 0; i < blk_num; i++)
        {
            ile_sum = aptile + i;
            delta_size_and = ile_sum->delta_size & -4;
            v8 |= buffer_malloc(&buf_data, delta_size_and, &addr);
            ile_sum->delta_mapx_Q15 = addr;
            v8 |= buffer_malloc(&buf_data, delta_size_and, &addr);
            ile_sum->delta_mapy_Q15 = addr;
        }
    }
    if (v8)
    {
        ret = MI_EPTZ_ERR_OUT_OF_MEMORY_BIN;
    }
    return ret;
}

int ldc_bin_get_buffer_info(ldc_split_tile *aptile, int blk_num, int eis_split)
{
    int ret = 0;

    ret = eptz_bin_size_calculate(aptile, blk_num, eis_split);
    ret += eptz_delta_Q15_size_calculate(aptile, blk_num);
    return ret;
}

int ldc_bin_concantenate(unsigned char **ppucbin_list, void **ppout_bin, int *pout_bin_size, int bin_num, int total_blk_num, char *path, int eis_split)
{
    int *in_height;
    int working_buf_len = 0;
    int i = 0;
    int k = 0;
    int ret = MI_EPTZ_ERR_NONE;
    int bin_num_mul;
    void *ucWorking_buf_ptr;
    ldc_bin_mi_cfg ptldc_bin_cfg;
    ldc_bin_mi_cfg ptldc_bin_cfg2;
    unsigned int u32NumRuns = 0;
    int j = 0;

    bin_num_mul = bin_num * 2 + 1;
    in_height = malloc(bin_num * 4 + 4);
    working_buf_len = ldc_bin_get_buffer_info(NULL, total_blk_num, eis_split);
    ucWorking_buf_ptr = malloc(working_buf_len);
    ret = ldc_bin_get_buffer_ptr(ucWorking_buf_ptr, working_buf_len, NULL, total_blk_num, &ptldc_bin_cfg, eis_split);
    if (ret == MI_EPTZ_ERR_NONE)
    {
        *ppout_bin = ptldc_bin_cfg.pstheader;
        *pout_bin_size = working_buf_len;
        ldc_bin_locate_buffer_ptr(*ppucbin_list, &ptldc_bin_cfg2);
        memcpy(ptldc_bin_cfg.pstheader, ptldc_bin_cfg2.pstheader, 32);
        memcpy(ptldc_bin_cfg.stldc_bin.header, ptldc_bin_cfg2.stldc_bin.header, ptldc_bin_cfg2.stldc_bin.header->u32NumRuns * 64 + 64);
        *in_height = ptldc_bin_cfg.stldc_bin.header->stLdcInImage.u16Height;
        u32NumRuns += ptldc_bin_cfg.stldc_bin.header->u32NumRuns;
        ptldc_bin_cfg.stldc_bin.header->u32NumRuns = total_blk_num;
        for (i = 1; i < bin_num_mul; i++)
        {
            ldc_bin_locate_buffer_ptr(ppucbin_list[i], &ptldc_bin_cfg2);
            memcpy(ptldc_bin_cfg.stldc_bin.blk_config + u32NumRuns, ptldc_bin_cfg2.stldc_bin.blk_config, ptldc_bin_cfg2.stldc_bin.header->u32NumRuns * 64);
            if (bin_num >= i)
            {
                in_height[i] = ptldc_bin_cfg2.stldc_bin.header->stLdcInImage.u16Height;
                ptldc_bin_cfg.stldc_bin.header->stLdcInImage.u16Height += (unsigned short)in_height[i];
                for (j = 0; j < (int)ptldc_bin_cfg2.stldc_bin.header->u32NumRuns; j++)
                {
                    for (k = 0; k < i; k++)
                    {
                        ptldc_bin_cfg.stldc_bin.blk_config[u32NumRuns + j].stInBlock.u16StartY += (unsigned short)in_height[k];
                    }
                }
            }
            else
            {
                for (j = 0; j < (int)ptldc_bin_cfg2.stldc_bin.header->u32NumRuns; j++)
                {
                    for (k = 0; k < i - bin_num; k++)
                    {
                        ptldc_bin_cfg.stldc_bin.blk_config[u32NumRuns + j].stInBlock.u16StartY += (unsigned short)in_height[k];
                    }
                }
            }
            ptldc_bin_cfg.stldc_bin.header->stLdcOutImage.u16Width += ptldc_bin_cfg2.stldc_bin.header->stLdcOutImage.u16Width;
            u32NumRuns += ptldc_bin_cfg2.stldc_bin.header->u32NumRuns;
        }
    }
    free(in_height);
    in_height = NULL;
    return ret;
}

int ldc_bin_write_eptz(unsigned char *aptldc_bin, int bin_len, int tilt, int rot, float zoom, int out_r, void *aptpath)
{
    static int frm_indx;
    char *ldc_bin_path;
    char *path;
    int ret = MI_EPTZ_ERR_NONE;
    FILE *v28;

    ldc_bin_path = ((file_path_data *)aptpath)->ldc_bin_path;
    path = ((file_path_data *)aptpath)->out_folder_path;
    if (!*path)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("ERROR: can't open out ldc bin, folder path = %s\n", path);
        }
        ret = MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
        return ret;
    }
    sprintf(ldc_bin_path, "%s/out_i%d_t%d_r%d_z%4.2f_rot%d.bin", path, frm_indx, tilt, rot, (double)zoom, out_r);
    v28 = NULL;
    v28 = fopen(ldc_bin_path, "wb");
    if (!v28)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("ERROR: can't open out ldc bin, ldc_bin_path = %s\n", ldc_bin_path);
        }
        ret = MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
        return ret;
    }
    fwrite(aptldc_bin, 1, bin_len, v28);
    fclose(v28);
    (frm_indx)++;
    return ret;
}

int ldc_bin_write(unsigned char *aptldc_bin, int bin_len, char *ldc_bin_path)
{
    int ret = MI_EPTZ_ERR_NONE;
    FILE *v20;

    v20 = fopen(ldc_bin_path, "wb");
    if (!v20)
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("ERROR: can't open out ldc bin");
        }
        ret = MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
        return ret;
    }
    fwrite(aptldc_bin, 1, bin_len, v20);
    fclose(v20);
    return ret;
}

int ldc_bin_read(unsigned char *aptldc_bin, int bin_len, char *ldc_bin_path)
{
    int ret = MI_EPTZ_ERR_NONE;
    FILE *v20;
    size_t v24;

    v20 = fopen(ldc_bin_path, "rb");
    if (!v20)
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("ERROR: can't open ldc bin");
        }
        ret = MI_EPTZ_ERR_LDC_BIN_READ;
        return ret;
    }
    v24 = fread(aptldc_bin, 1, bin_len, v20);
    if (bin_len != v24)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("ERROR: Read ldc bin error.fileName = %s, bin_len = %d, readEle = %d\n", ldc_bin_path, bin_len, v24);
        }
        ret = MI_EPTZ_ERR_LDC_BIN_READ;
        perror("Read ldc bin err.\n");
        fclose(v20);
        return ret;
    }
    fclose(v20);
    return ret;
}

int ldc_bin_read_downsample(float *apfldc_bin, char *ldc_bin_path, eptz_data *apterpData)
{
    int ret = MI_EPTZ_ERR_NONE;
    int j_mul = 0;
    int i_mul = 0;
    int j = 0;
    int i = 0;
    eptz_data *data = apterpData;
    int out_width_tile = data->out_tile.out_width_tile;
    int out_height_tile = data->out_tile.out_height_tile;
    int width = data->out_table.ulwidth;
    int height = data->out_table.ulheight;
    unsigned int tile_size = data->out_tile.tile_size;
    int v64 = 4;
    FILE *v68;
    int v24 = 0;

    v68 = fopen(ldc_bin_path, "rb");
    if (!v68)
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("ERROR: can't open ldc bin");
        }
        ret = MI_EPTZ_ERR_LDC_BIN_READ;
        return ret;
    }
    for (i = 0; i < out_height_tile; i++)
    {
        i_mul = i * tile_size;
        i_mul = i_mul < height - 1 ? i_mul : height - 1;
        i_mul = v64 * (i_mul * width);
        fseek(v68, i_mul, 0);
        for (j = 0; j < out_width_tile; j++)
        {
            j_mul = j * tile_size;
            j_mul = j_mul < width - 1 ? j_mul : width - 1;
            j_mul = j_mul * v64;
            fseek(v68, j_mul + i_mul, 0);
            fread(apfldc_bin + v24, 4, 1, v68);
            v24++;
        }
    }
    fclose(v68);
    return ret;
}

void ldc_bin_header_set(MHAL_LDC_HEADER_T *aptheader, eptz_data *apteptz_data)
{
    ldc_split_handle *split = &apteptz_data->ldc_splitData;
    eptz_image_data *src_img = &apteptz_data->src_img;
    eptz_image_data *dst_img = &apteptz_data->dst_img;
    eptz_image_data *out_table = &apteptz_data->out_table;
    int view_index = apteptz_data->para.view_index;

    aptheader->u32Id = view_index;
    aptheader->u32NumRuns = split->tile_num;
    aptheader->stLdcInImage.u16StartX = (unsigned short)((unsigned short)src_img->ulx_start + 15) & -16;
    aptheader->stLdcInImage.u16StartY = (unsigned short)((unsigned short)src_img->uly_start + 1) & -2;
    aptheader->stLdcInImage.u16Width = src_img->ulwidth;
    aptheader->stLdcInImage.u16Height = src_img->ulheight;
    aptheader->stLdcOutImage.u16StartX = (unsigned short)dst_img->ulx_start + (unsigned short)out_table->ulx_start;
    aptheader->stLdcOutImage.u16StartY = (unsigned short)dst_img->uly_start + (unsigned short)out_table->uly_start;
    aptheader->stLdcOutImage.u16Width = out_table->ulwidth;
    aptheader->stLdcOutImage.u16Height = out_table->ulheight;
    aptheader->stSclOutImage.u16StartX = dst_img->ulx_start;
    aptheader->stSclOutImage.u16StartY = dst_img->uly_start;
    aptheader->stSclOutImage.u16Width = dst_img->ulwidth;
    aptheader->stSclOutImage.u16Height = dst_img->ulheight;
}

void ldc_bin_DeltaYX_convert(MHAL_LDC_DELTA_TBL_ENTRY_T *aptDeltaTbl, int width, int height, ldc_split_handle *apldc_splitData, Q15 *delta_mapx_Q15, Q15 *delta_mapy_Q15)
{
    int i;
    int j;
    int v16;
    int v20;
    int v24;
    int v28;
    int i_mul = 0;
    int j_mul = 0;
    int width_ratio;
    int v60;
    int deltaX_base;
    int deltaY_base;
    int width2;
    int height2;
    MHAL_LDC_DELTA_TBL_ENTRY_T *deltaTbl;
    Q15 *delta_mapx_Q15_2;
    Q15 *delta_mapy_Q15_2;
    int v32 = 0;
    int v36 = 0;
    int width_ratio_mul;
    int width_ratio_mul2;

    width_ratio = width / 2;
    v60 = 0;
    deltaX_base = 0;
    deltaY_base = 0;
    width2 = 0;
    height2 = 0;
    deltaTbl = aptDeltaTbl;
    width2 = width;
    height2 = height;
    deltaX_base = apldc_splitData->var.DeltaX_base;
    deltaY_base = apldc_splitData->var.DeltaY_base;
    v60 = 8;
    delta_mapx_Q15_2 = delta_mapx_Q15;
    delta_mapy_Q15_2 = delta_mapy_Q15;
    for (i = 0; i < height2; i++)
    {
        i_mul = i * width2;
        if (!(i & 1))
        {
            v16 = 0;
            v20 = 1;
            v32++;
            if (v32 == 1)
            {
                width_ratio_mul = 0;
                width_ratio_mul2 = width_ratio * v32;
            }
            else
            {
                width_ratio_mul = width_ratio * (v32 - 1);
                width_ratio_mul2 = width_ratio * v32;
            }
            for (j = width_ratio_mul; j < width_ratio_mul2; j++)
            {
                j_mul = j * v60;
                *(short *)((char *)deltaTbl + (j_mul * 2 + 12)) = Q15toQn(delta_mapy_Q15_2[i_mul + v16] << deltaX_base >= 0 ? (delta_mapy_Q15_2[i_mul + v16] << deltaX_base) + 16384 : (delta_mapy_Q15_2[i_mul + v16] << deltaX_base) - 16384);
                *(short *)((char *)deltaTbl + (j_mul * 2 + 14)) = Q15toQn(delta_mapx_Q15_2[i_mul + v16] << deltaX_base >= 0 ? (delta_mapx_Q15_2[i_mul + v16] << deltaX_base) + 16384 : (delta_mapx_Q15_2[i_mul + v16] << deltaX_base) - 16384);
                *(short *)((char *)deltaTbl + (j_mul * 2 + 8)) = Q15toQn(delta_mapy_Q15_2[i_mul + v20] << deltaY_base >= 0 ? (delta_mapy_Q15_2[i_mul + v20] << deltaY_base) + 16384 : (delta_mapy_Q15_2[i_mul + v20] << deltaY_base) - 16384);
                *(short *)((char *)deltaTbl + (j_mul * 2 + 10)) = Q15toQn(delta_mapx_Q15_2[i_mul + v20] << deltaX_base >= 0 ? (delta_mapx_Q15_2[i_mul + v20] << deltaX_base) + 16384 : (delta_mapx_Q15_2[i_mul + v20] << deltaX_base) - 16384);
                v16 += 2;
                v20 += 2;
            }
        }
        else
        {
            v24 = 0;
            v28 = 1;
            v36++;
            if (v36 == 1)
            {
                width_ratio_mul = 0;
                width_ratio_mul2 = width_ratio * v36;
            }
            else
            {
                width_ratio_mul = width_ratio * (v32 - 1);
                width_ratio_mul2 = width_ratio * v36;
            }
            for (j = width_ratio_mul; j < width_ratio_mul2; j++)
            {
                j_mul = j * v60;
                *(short *)((char *)deltaTbl + (j_mul * 2 + 4)) = Q15toQn(delta_mapy_Q15_2[i_mul + v24] << deltaY_base >= 0 ? (delta_mapy_Q15_2[i_mul + v24] << deltaY_base) + 16384 : (delta_mapy_Q15_2[i_mul + v24] << deltaY_base) - 16384);
                *(short *)((char *)deltaTbl + (j_mul * 2 + 6)) = Q15toQn(delta_mapx_Q15_2[i_mul + v24] << deltaX_base >= 0 ? (delta_mapx_Q15_2[i_mul + v24] << deltaX_base) + 16384 : (delta_mapx_Q15_2[i_mul + v24] << deltaX_base) - 16384);
                *(short *)((char *)deltaTbl + j_mul * 2) = Q15toQn(delta_mapy_Q15_2[i_mul + v28] << deltaY_base >= 0 ? (delta_mapy_Q15_2[i_mul + v28] << deltaY_base) + 16384 : (delta_mapy_Q15_2[i_mul + v28] << deltaY_base) - 16384);
                *(short *)((char *)deltaTbl + (j_mul * 2 + 2)) = Q15toQn(delta_mapx_Q15_2[i_mul + v28] << deltaX_base >= 0 ? (delta_mapx_Q15_2[i_mul + v28] << deltaX_base) + 16384 : (delta_mapx_Q15_2[i_mul + v28] << deltaX_base) - 16384);
                v24 += 2;
                v28 += 2;
            }
        }
    }
}

int ldc_bin_block_set(MHAL_LDC_BLK_CONFIG_T *aptblk, ldc_split_tile *aptile, ldc_split_handle *apldc_splitData, eptz_data *apteptz_data)
{
    int connect_type = apteptz_data->para.tconfig_para.connect_type;
    int v12 = apldc_splitData->var.STEPMODNUM;
    int v16 = apldc_splitData->var.STEPMODNUM_H;
    int TABLE_WIDTH_sum;
    int TABLE_HEIGHT_sum;

    TABLE_WIDTH_sum = apldc_splitData->var.TABLE_WIDTH + (apldc_splitData->var.OUT_IMG_ALIGN_X - apldc_splitData->var.TABLE_WIDTH % apldc_splitData->var.OUT_IMG_ALIGN_X) % apldc_splitData->var.OUT_IMG_ALIGN_X;
    TABLE_HEIGHT_sum = apldc_splitData->var.TABLE_HEIGHT + (apldc_splitData->var.OUT_IMG_ALIGN_Y - apldc_splitData->var.TABLE_HEIGHT % apldc_splitData->var.OUT_IMG_ALIGN_Y) % apldc_splitData->var.OUT_IMG_ALIGN_Y;
    aptblk->stInBlock.u16StartX = aptile->bb.x;
    aptblk->stInBlock.u16StartY = aptile->bb.y;
    aptblk->stInBlock.u16Width = aptile->bb.w;
    aptblk->stInBlock.u16Height = aptile->bb.h;
    aptblk->stSclBlock.u16StartX = (unsigned short)v12 * (unsigned short)aptile->tile.x0;
    aptblk->stSclBlock.u16StartY = (unsigned short)v16 * (unsigned short)aptile->tile.y0;
    aptblk->stSclBlock.u16Width = (unsigned short)v12 * (unsigned short)(aptile->tile.w - 1);
    aptblk->stSclBlock.u16Height = (unsigned short)v16 * (unsigned short)(aptile->tile.h - 1);
    if (connect_type == 2)
    {
        aptblk->u32MinInputLineNum = aptile->tile.min_in_line;
        aptblk->u32MinOutputLineNum = aptile->tile.min_out_line;
        aptblk->u8DirectInv = aptile->tile.inv_y_dir;
    }
    else
    {
        aptblk->u8DirectInv = aptile->tile.inv_y_dir;
        aptblk->u32MinInputLineNum = aptile->tile.min_in_line;
        aptblk->u32MinOutputLineNum = aptile->tile.min_out_line;
    }
    if (TABLE_WIDTH_sum <= aptblk->stSclBlock.u16StartX)
    {
        return MI_EPTZ_ERR_OUT_SIZE_ALIGN;
    }
    if (TABLE_HEIGHT_sum <= aptblk->stSclBlock.u16StartY)
    {
        return MI_EPTZ_ERR_OUT_SIZE_ALIGN;
    }
    if (TABLE_WIDTH_sum < aptblk->stSclBlock.u16Width + aptblk->stSclBlock.u16StartX)
    {
        aptblk->stSclBlock.u16Width = (unsigned short)TABLE_WIDTH_sum - aptblk->stSclBlock.u16StartX;
    }
    if (TABLE_HEIGHT_sum < aptblk->stSclBlock.u16Height + aptblk->stSclBlock.u16StartY)
    {
        aptblk->stSclBlock.u16Height = (unsigned short)TABLE_HEIGHT_sum - aptblk->stSclBlock.u16StartY;
    }
    aptblk->stOutBlock.u16StartX = 0;
    aptblk->stOutBlock.u16StartY = 0;
    aptblk->stOutBlock.u16Width = aptblk->stSclBlock.u16Width;
    aptblk->stOutBlock.u16Height = aptblk->stSclBlock.u16Height;
    aptblk->stDeltaBase.u8DeltaBaseX = apldc_splitData->var.DeltaX_base;
    aptblk->stDeltaBase.u8DeltaBaseY = apldc_splitData->var.DeltaY_base;
    aptblk->stDeltaDesc.u32Offset = aptile->delta_offset + apldc_splitData->delta_base;
    aptblk->stDeltaDesc.u32Size = aptile->delta_size;
    aptblk->stMaskDesc.u32Offset = aptile->mask_offset + apldc_splitData->mask_base;
    aptblk->stMaskDesc.u32Size = aptile->mask_size;
    return MI_EPTZ_ERR_NONE;
}

void ldc_bin_delta_set(ldc_bin_mi_cfg *aptldc_bin, ldc_split_tile *aptile, ldc_split_handle *apldc_splitData)
{
    int width = 0;
    int height = 0;
    int i = 0;
    int u32NumRuns = 0;
    MHAL_MI_LDC_BIN_header_T *header = NULL;
    int table_mode;
    ldc_split_tile *ile_sum;
    MHAL_LDC_BLK_CONFIG_T *blk_config_sum;
    MHAL_LDC_DELTA_TBL_ENTRY_T *deltaTbl;
    Q15 *delta_mapx_Q15;
    Q15 *delta_mapy_Q15;

    u32NumRuns = aptldc_bin->stldc_bin.header->u32NumRuns;
    header = aptldc_bin->pstheader;
    table_mode = aptldc_bin->pstheader->table_mode;
    for (i = 0; i < u32NumRuns; i++)
    {
        ile_sum = aptile + i;
        blk_config_sum = aptldc_bin->stldc_bin.blk_config + i;
        deltaTbl = (MHAL_LDC_DELTA_TBL_ENTRY_T *)((char *)header + blk_config_sum->stDeltaDesc.u32Offset);
        delta_mapx_Q15 = ile_sum->delta_mapx_Q15;
        delta_mapy_Q15 = ile_sum->delta_mapy_Q15;
        if (!table_mode)
        {
            width = apldc_splitData->var.X_SHIFTTABLEORI_LEN;
            height = apldc_splitData->var.Y_SHIFTTABLEORI_LEN;
        }
        else
        {
            width = ile_sum->delta_width;
            height = ile_sum->delta_height;
        }
        ldc_bin_DeltaYX_convert(deltaTbl, width, height, apldc_splitData, delta_mapx_Q15, delta_mapy_Q15);
    }
}

int ldc_bin_gen(ldc_bin_mi_cfg *aptldc_bin, eptz_data *apteptz_data)
{
    int i = 0;
    int tile_num = 0;
    int working_buf_len = 0;
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptz_data;
    ldc_split_handle *ldc_split_data;
    void *ucWorking_buf_ptr;
    MHAL_LDC_BLK_CONFIG_T *blk_config_sum;
    ldc_split_tile *ptile_sum;

    ptz_data->ldc_splitData.delta_base = ptz_data->ldc_splitData.tile_num * 64 + 96;
    ldc_split_data = &ptz_data->ldc_splitData;
    tile_num = ldc_split_data->tile_num;
    working_buf_len = ldc_bin_get_buffer_info(ldc_split_data->ptile, tile_num, ptz_data->para.tconfig_para.ldc_eis_split);
    ucWorking_buf_ptr = malloc(working_buf_len);
    ret = ldc_bin_get_buffer_ptr(ucWorking_buf_ptr, working_buf_len, ldc_split_data->ptile, tile_num, aptldc_bin, ptz_data->para.tconfig_para.ldc_eis_split);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    aptldc_bin->pstheader->mode = ptz_data->para.tconfig_para.ldc_mode;
    aptldc_bin->pstheader->table_mode = ptz_data->para.tconfig_para.table_mode;
    aptldc_bin->pstheader->ldc_eis_sel = ptz_data->para.tconfig_para.ldc_eis_split;
    aptldc_bin->pstheader->connect_type = ptz_data->para.tconfig_para.connect_type;
    aptldc_bin->pstheader->mask_en = ptz_data->para.tconfig_para.mask_en;
    ldc_bin_header_set(aptldc_bin->stldc_bin.header, apteptz_data);
    for (i = 0; i < tile_num; i++)
    {
        blk_config_sum = aptldc_bin->stldc_bin.blk_config + i;
        ptile_sum = ldc_split_data->ptile + i;
        if (!aptldc_bin->pstheader->table_mode)
        {
            if (DEB_MSG_LEVL & 1)
            {
                puts("ERROR: CHIP no support table_mode=0");
            }
            ret = MI_EPTZ_ERR_INVALID_PARAMETER_MAP_DOWNSAMPLE;
            return ret;
        }
        ret = ldc_split_map_downsample_perPixel(ldc_split_data, ptz_data->mapx_Q15, ptz_data->mapy_Q15, ptile_sum);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            if (DEB_MSG_LEVL & 1)
            {
                printf("Fail to convert to delta/pos map.");
            }
            return ret;
        }
        ret = ldc_bin_block_set(blk_config_sum, ptile_sum, ldc_split_data, ptz_data);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        blk_config_sum->stSclBlock.u16StartX += (unsigned short)ptz_data->out_table.ulx_start;
        blk_config_sum->stSclBlock.u16StartY += (unsigned short)ptz_data->out_table.uly_start;
    }
    if (!ptz_data->para.tconfig_para.ldc_eis_split)
    {
        ldc_bin_delta_set(aptldc_bin, ldc_split_data->ptile, ldc_split_data);
    }
    return ret;
}

int ldc_bin_gen_with_ptr(ldc_bin_mi_cfg *aptldc_bin, eptz_data *apteptz_data, void *pbin_buf, int bin_size)
{
    int i = 0;
    int tile_num = 0;
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptz_data;
    ldc_split_handle *ldc_split_data;
    int v36;
    MHAL_LDC_BLK_CONFIG_T *blk_config_sum;
    ldc_split_tile *ptile_sum;

    ptz_data->ldc_splitData.delta_base = ptz_data->ldc_splitData.tile_num * 64 + 96;
    ldc_split_data = &ptz_data->ldc_splitData;
    tile_num = ldc_split_data->tile_num;
    v36 = (eptz_delta_size_calculate(ldc_split_data->ptile, tile_num, ptz_data->para.tconfig_para.ldc_eis_split) + 31) & -32;
    if (v36 < 0)
    {
        return -1;
    }
    ptz_data->ldc_splitData.mask_base = ptz_data->ldc_splitData.delta_base + v36;
    ret = ldc_bin_get_buffer_ptr(pbin_buf, bin_size, ldc_split_data->ptile, tile_num, aptldc_bin, ptz_data->para.tconfig_para.ldc_eis_split);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    aptldc_bin->pstheader->mode = ptz_data->para.tconfig_para.ldc_mode;
    aptldc_bin->pstheader->table_mode = ptz_data->para.tconfig_para.table_mode;
    aptldc_bin->pstheader->ldc_eis_sel = ptz_data->para.tconfig_para.ldc_eis_split;
    aptldc_bin->pstheader->connect_type = ptz_data->para.tconfig_para.connect_type;
    aptldc_bin->pstheader->mask_en = ptz_data->para.tconfig_para.mask_en;
    ldc_bin_header_set(aptldc_bin->stldc_bin.header, apteptz_data);
    for (i = 0; i < tile_num; i++)
    {
        blk_config_sum = aptldc_bin->stldc_bin.blk_config + i;
        ptile_sum = ldc_split_data->ptile + i;
        if (!ptz_data->para.tconfig_para.ldc_eis_split)
        {
            if (!aptldc_bin->pstheader->table_mode)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    puts("ERROR: CHIP no support table_mode=0");
                }
                ret = MI_EPTZ_ERR_INVALID_PARAMETER_MAP_DOWNSAMPLE;
                return ret;
            }
            ret = ldc_split_map_downsample_perPixel(ldc_split_data, ptz_data->mapx_Q15, ptz_data->mapy_Q15, ptile_sum);
            if (ret != MI_EPTZ_ERR_NONE)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("Fail to convert to delta/pos map.");
                }
                return ret;
            }
        }
        ret = ldc_bin_block_set(blk_config_sum, ptile_sum, ldc_split_data, ptz_data);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        blk_config_sum->stSclBlock.u16StartX += (unsigned short)ptz_data->out_table.ulx_start;
        blk_config_sum->stSclBlock.u16StartY += (unsigned short)ptz_data->out_table.uly_start;
    }
    if (!ptz_data->para.tconfig_para.ldc_eis_split)
    {
        ldc_bin_delta_set(aptldc_bin, ldc_split_data->ptile, ldc_split_data);
    }
    for (i = 0; i < tile_num; i++)
    {
        blk_config_sum = aptldc_bin->stldc_bin.blk_config + i;
        ptile_sum = ldc_split_data->ptile + i;
        memcpy((char *)aptldc_bin->pstheader + blk_config_sum->stMaskDesc.u32Offset, ptile_sum->mask, blk_config_sum->stMaskDesc.u32Size);
    }
    return ret;
}

int ldc_bin_free(void **ppbin, int bin_num)
{
    int i;
    int ret = MI_EPTZ_ERR_NONE;

    if (!ppbin)
    {
        ret = MI_EPTZ_ERR_MEM_FREE_FAIL;
        return ret;
    }
    for (i = 0; i < bin_num; i++)
    {
        free(ppbin[i]);
        ppbin[i] = NULL;
    }
    return ret;
}
