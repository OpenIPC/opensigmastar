#include "st_stitch.h"
#include "buffer.h"
#include "eptz.h"
#include "ldc_bin.h"
#include "ldc_split.h"
#include "map_protection.h"
#include "out_set.h"
#include "q15.h"

int st_stitch_get_buffer_info(st_stitch_region *aptregion)
{
    int ret = 0;
    int i = 0;
    int map_width = 0;
    int map_height = 0;
    int table_width = 0;
    int table_height = 0;

    map_width = aptregion->map_width;
    map_height = aptregion->map_height;
    ret += 7088;
    ret += (map_width * map_height * 8 + 3) & -4;
    for (i = 0; i <= aptregion->overlap_num; i++)
    {
        table_width = aptregion->view[i].table_width;
        table_height = aptregion->view[i].table_height;
        ret += (table_width * table_height * 4 + 3) & -4;
        ret += (table_width * table_height * 4 + 3) & -4;
    }
    for (i = 0; i < aptregion->overlap_num; i++)
    {
        table_width = aptregion->overlap[i].table_width;
        table_height = aptregion->overlap[i].table_height;
        ret += (table_width * table_height * 4 + 3) & -4;
        ret += (table_width * table_height * 4 + 3) & -4;
    }
    table_width = aptregion->stitch_map_width;
    table_height = aptregion->stitch_map_height;
    ret += (table_width * table_height * 4 + 3) & -4;
    ret += (table_width * table_height * 4 + 3) & -4;
    ret += 20484;
    ret += 20484;
    ret += 421200;
    ret += 50176;
    return ret;
}

eptz_data *st_stitch_get_buffer_ptr(unsigned char *pWorkingBuffer, int working_buf_len, st_stitch_region *aptregion)
{
    eptz_data *data;
    int i = 0;
    int v12 = 0;
    int size = 0;
    int stitch_map_width = 0;
    int stitch_map_height = 0;
    int table_width;
    int table_height;
    void *addr;
    buf_handle buf_data;

    buf_data.working_buf = pWorkingBuffer;
    buf_data.working_buf_len = working_buf_len;
    buf_data.malloc_address_now = 0;
    size |= buffer_malloc(&buf_data, 7088, &addr);
    data = addr;
    size |= buffer_malloc(&buf_data, aptregion->map_width * aptregion->map_height * 4, &addr);
    data->mapx_float = addr;
    size |= buffer_malloc(&buf_data, aptregion->map_width * aptregion->map_height * 4, &addr);
    data->mapy_float = addr;
    v12 = 0;
    for (i = 0; i <= aptregion->overlap_num; i++)
    {
        table_width = aptregion->view[i].table_width;
        table_height = aptregion->view[i].table_height;
        size |= buffer_malloc(&buf_data, table_width * table_height * 4, &addr);
        data->stitch_mapx_Q15[v12] = addr;
        size |= buffer_malloc(&buf_data, table_width * table_height * 4, &addr);
        data->stitch_mapy_Q15[v12] = addr;
        v12++;
    }
    for (i = 0; i < aptregion->overlap_num; i++)
    {
        table_width = aptregion->overlap[i].table_width;
        table_height = aptregion->overlap[i].table_height;
        size |= buffer_malloc(&buf_data, table_width * table_height * 4, &addr);
        data->stitch_mapx_Q15[v12] = addr;
        size |= buffer_malloc(&buf_data, table_width * table_height * 4, &addr);
        data->stitch_mapy_Q15[v12] = addr;
        v12++;
    }
    stitch_map_width = aptregion->stitch_map_width;
    stitch_map_height = aptregion->stitch_map_height;
    size |= buffer_malloc(&buf_data, stitch_map_width * stitch_map_height * 4, &addr);
    data->f_stitch_map_x_Q15 = addr;
    size |= buffer_malloc(&buf_data, stitch_map_width * stitch_map_height * 4, &addr);
    data->f_stitch_map_y_Q15 = addr;
    size |= buffer_malloc(&buf_data, 20482, &addr);
    data->world2cam_data.ldc_poly.trdu0.ptmap = addr;
    size |= buffer_malloc(&buf_data, 20482, &addr);
    data->world2cam_data.ldc_poly.trdu1.ptmap = addr;
    size |= buffer_malloc(&buf_data, 421200, &addr);
    data->ldc_splitData.ptile = addr;
    size |= buffer_malloc(&buf_data, 50176, &addr);
    data->pfile_path = addr;
    if (size)
    {
        data->error_state = 521;
    }
    data->error_state = 512;
    return data;
}

eptz_data *st_stitch_map_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para, st_stitch_region *aptregion)
{
    eptz_data *ptz_data;
    int *error_state;

    ptz_data = st_stitch_get_buffer_ptr(pWorkingBuffer, working_buf_len, aptregion);
    error_state = &ptz_data->error_state;
    if (*error_state != 512)
    {
        return ptz_data;
    }
    ptz_data->pstitch_region = aptregion;
    *error_state = eptz_init(ptz_data, apteptz_para);
    if (*error_state != 512)
    {
        return ptz_data;
    }
    return ptz_data;
}

int st_stitch_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_out_tile *out_tile = &apterpData->out_tile;
    eptz_image_data *dst_img = &apterpData->dst_img;
    eptz_image_data *out_table = &apterpData->out_table;
    mi_LDC_MODE v24 = LDC_MODE_4R_CM;
    int grid_size = 0;
    int grid_size_h = 0;
    int grid_size_mask = 0;
    int grid_size_h_mask = 0;
    unsigned int width;
    unsigned int height;
    unsigned int grid_size_sum;
    unsigned int grid_size_h_sum;

    v24 = apterp_para->tconfig_para.ldc_mode;
    grid_size = apterp_para->tconfig_para.grid_size;
    grid_size_h = apterp_para->tconfig_para.grid_size_h;
    grid_size_mask = -grid_size;
    grid_size_h_mask = -grid_size_h;
    if (v24 != LDC_MODE_ST_STITCH)
    {
        return MI_EPTZ_ERR_NOT_INIT_OUT;
    }
    out_set_stitch(apterp_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
    width = out_table->ulwidth;
    height = out_table->ulheight;
    out_tile->tile_size = grid_size;
    out_tile->tile_size_h = grid_size_h;
    grid_size_sum = grid_size + (grid_size_mask & (grid_size + width - 1));
    grid_size_h_sum = grid_size_h + (grid_size_h_mask & (grid_size_h + height - 1));
    out_tile->out_width_tile = grid_size_sum / grid_size;
    out_tile->out_height_tile = grid_size_h_sum / grid_size_h;
    out_tile->out_width_tile_stride = (out_tile->out_width_tile + 1 >> 1) * 4;
    return ret;
}

int st_stitch_parameter_set(int view_index, eptz_data *StStitchData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *stStitch_data = StStitchData;

    stStitch_data->para.view_index = view_index;
    ret = st_stitch_out_init(StStitchData, &stStitch_data->para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int st_stitch_map_read(eptz_data *StStitchData, int index)
{
    int ret = MI_EPTZ_ERR_NONE;
    int size = 0;
    char *stitch_mapx_path = StStitchData->pfile_path->stitch_mapx_path[index];
    char *stitch_mapy_path = StStitchData->pfile_path->stitch_mapy_path[index];
    float *mapx_float = StStitchData->mapx_float;
    float *mapy_float = StStitchData->mapy_float;

    size = StStitchData->para.tconfig_para.out_width * StStitchData->para.tconfig_para.out_height * 4;
    ret = ldc_bin_read((unsigned char *)mapx_float, size, stitch_mapx_path);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = ldc_bin_read((unsigned char *)mapy_float, size, stitch_mapy_path);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int st_stitch_map_float2Q15(float *mapx, float *mapy, Q15 *mapx_Q15, Q15 *mapy_Q15, eptz_data *StStitchData)
{
    int ret = MI_EPTZ_ERR_NONE;
    int i = 0;
    int out_width_tile = 0;
    int out_height_tile = 0;
    float *mapx2;
    float *mapy2;
    Q15 *mapx_Q15_2;
    Q15 *mapy_Q15_2;

    out_width_tile = StStitchData->out_tile.out_width_tile;
    out_height_tile = StStitchData->out_tile.out_height_tile;
    mapx2 = mapx;
    mapy2 = mapy;
    mapx_Q15_2 = mapx_Q15;
    mapy_Q15_2 = mapy_Q15;
    for (i = 0; i < out_height_tile * out_width_tile; i++)
    {
        mapx_Q15_2[i] = FloatoQ15(mapx2[i]);
        mapy_Q15_2[i] = FloatoQ15(mapy2[i]);
    }
    return ret;
}

int st_stitch_map_selection(int view_index, eptz_data *StStitchData, int x_start, int x_end, int width, int y_start, int y_end, int height)
{
    int i;
    int j;
    int ret = MI_EPTZ_ERR_NONE;
    int src_width = 0;
    int src_height = 0;
    int x_start_sum = 0;
    int v16 = 0;
    st_stitch_region *stitch_region = StStitchData->pstitch_region;
    unsigned int tile_size = StStitchData->out_tile.tile_size;
    float *mapx_float = StStitchData->mapx_float;
    float *mapy_float = StStitchData->mapy_float;
    int i_mul;
    int j_mul;
    float *mapx_float_sum;
    float *mapy_float_sum;
    map_region region;

    src_width = stitch_region->src_width;
    src_height = stitch_region->src_height;
    x_start_sum = x_start + x_end >> 1;
    for (i = y_start; i <= y_end; i++)
    {
        i_mul = i * tile_size;
        i_mul = i_mul < height - 1 ? i_mul : height - 1;
        map_region_find(mapx_float + i_mul * width, mapy_float + i_mul * width, width, src_width, src_height, x_start * tile_size, x_end * tile_size, &region, tile_size);
        for (j = x_start; j <= x_end; j++)
        {
            j_mul = j * tile_size;
            j_mul = j_mul < width - 1 ? j_mul : width - 1;
            mapx_float_sum = mapx_float + (i_mul * width + j_mul);
            mapy_float_sum = mapy_float + (i_mul * width + j_mul);
            map_region_protect(mapx_float_sum, mapy_float_sum, src_width, src_height, j, x_start_sum, &region);
            v16++;
        }
    }
    return ret;
}

int st_stitch_process(int view_index, eptz_data *StStitchData, int x_start, int x_end, int width, int y_start, int y_end, int height)
{
    int ret = MI_EPTZ_ERR_NONE;

    ret = st_stitch_map_selection(view_index, StStitchData, x_start, x_end, width, y_start, y_end, height);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int st_stitch_map_gen(eptz_data *StStitchData, float **ppmapx, float **ppmapy, ldc_bin_mi_cfg *aptldc_bin_cfg, st_stitch_out *aptout)
{
    unsigned char *bin_list[23];
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *stStitch_data = StStitchData;
    int v8 = 0;
    int v12 = 0;
    int x_start = 0;
    int x_end = 0;
    int map_width = 0;
    int y_start = 0;
    int y_end = 0;
    int map_height = 0;
    int j;
    int i;
    int width__;
    int width;
    eptz_data *stStitch_data2 = StStitchData;
    st_stitch_region *region = stStitch_data2->pstitch_region;
    ldc_split_handle *ldc_split_data = &stStitch_data2->ldc_splitData;
    int overlap_num_mul;
    int tile_num;
    ldc_split_handle *ldc_split_data2;
    eptz_image_data *src_img;
    eptz_image_data *dst_img;
    eptz_image_data *out_table;
    int width_ = 0;
    int tile_num_ = 0;

    overlap_num_mul = region->overlap_num * 2 + 1;
    j = 0;
    v8 = 0;
    while (j < overlap_num_mul)
    {
        if (j <= region->overlap_num)
        {
            x_start = region->view[v8].x_start;
            x_end = region->view[v8].x_end;
            map_width = region->map_width;
            y_start = region->view[v8].y_start;
            y_end = region->view[v8].y_end;
            map_height = region->map_height;
            ldc_split_data->var.TABLE_WIDTH_SUBSAMPLE = region->view[v8].table_width;
            ldc_split_data->var.TABLE_HEIGHT_SUBSAMPLE = region->view[v8].table_height;
            width__ = width_;
            width = region->view[v8].width;
        }
        else
        {
            v8 = v8 % (region->overlap_num + 1);
            x_start = region->overlap[v8].x_start;
            x_end = region->overlap[v8].x_end;
            map_width = region->map_width;
            y_start = region->overlap[v8].y_start;
            y_end = region->overlap[v8].y_end;
            map_height = region->map_height;
            ldc_split_data->var.TABLE_WIDTH_SUBSAMPLE = region->overlap[v8].table_width;
            ldc_split_data->var.TABLE_HEIGHT_SUBSAMPLE = region->overlap[v8].table_height;
            width__ = width_;
            width = region->overlap[v8].width;
        }
        if (j <= region->overlap_num)
        {
            v12 = v8;
        }
        else
        {
            v12 = v8 + 1;
        }
        stStitch_data->mapx_float = ppmapx[v12];
        stStitch_data->mapy_float = ppmapy[v12];
        ret = st_stitch_process(j, stStitch_data2, x_start, x_end, map_width, y_start, y_end, map_height);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        width_ += width;
        tile_num = 0;
        ldc_split_data2 = &stStitch_data2->ldc_splitData;
        ret = ldc_split_process(&stStitch_data2->ldc_splitData, stStitch_data2->stitch_mapx_Q15[j], stStitch_data2->stitch_mapy_Q15[j]);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        src_img = &stStitch_data2->src_img;
        dst_img = &stStitch_data2->dst_img;
        out_table = &stStitch_data2->out_table;
        src_img->ulx_start = 0;
        if (!j)
        {
            src_img->uly_start = 0;
        }
        else
        {
            src_img->uly_start = stStitch_data2->para.tconfig_para.in_height;
        }
        src_img->ulwidth = stStitch_data2->para.tconfig_para.in_width;
        src_img->ulheight = stStitch_data2->para.tconfig_para.in_height;
        out_table->ulx_start = width__;
        out_table->uly_start = 0;
        out_table->ulwidth = width;
        out_table->ulheight = region->out_height;
        dst_img->ulx_start = 0;
        dst_img->uly_start = 0;
        dst_img->ulwidth = region->base_width;
        dst_img->ulheight = region->out_height;
        for (i = 0; i < region->overlap_num; i++)
        {
            dst_img->ulwidth += region->overlap[i].width;
        }
        stStitch_data2->para.view_index = j;
        ret = ldc_bin_gen(aptldc_bin_cfg, stStitch_data2);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        tile_num = ldc_split_data2->tile_num;
        bin_list[j] = (unsigned char *)aptldc_bin_cfg->pstheader;
        tile_num_ += tile_num;
        out_table->ulx_start = 0;
        out_table->uly_start = 0;
        out_table->ulwidth = stStitch_data2->para.tconfig_para.in_width;
        out_table->ulheight = stStitch_data2->para.tconfig_para.in_height;
        j++;
        v8++;
    }
    ret = ldc_bin_concantenate(bin_list, aptout->pbin, aptout->bin_size, region->overlap_num, tile_num_, StStitchData->para.tconfig_para.path_name[9], StStitchData->para.tconfig_para.ldc_eis_split);
    ldc_bin_free((void **)bin_list, overlap_num_mul);
    return ret;
}

int st_stitch_region_infor(st_stitch_region *aptregion, st_stitch_out *aptout)
{
    int ret = MI_EPTZ_ERR_NONE;
    int overlap_num_sum = 0;
    int i = 0;
    int v12 = 0;
    int width = 0;
    int width2 = 0;
    st_stitch_layout *layout = aptout->layout;

    overlap_num_sum = aptregion->overlap_num + 1;
    aptout->bin_num = 1;
    layout->view_total = aptregion->overlap_num + overlap_num_sum;
    layout->overlap_num = aptregion->overlap_num;
    i = 0;
    v12 = 0;
    while (i < layout->view_total)
    {
        layout->view[i].y = 0;
        layout->view[i].x = width;
        if (i < overlap_num_sum)
        {
            layout->view[i].width = aptregion->view[i].width;
            layout->view[i].height = aptregion->view[i].height;
            width2 += layout->view[i].width;
        }
        else
        {
            layout->view[i].width = aptregion->overlap[v12].width;
            layout->view[i].height = aptregion->overlap[v12].height;
        }
        width += layout->view[i].width;
        i++;
        v12 = (v12 + 1) % overlap_num_sum;
    }
    layout->total_width = width2;
    layout->height = aptregion->view[0].height;
    return ret;
}
