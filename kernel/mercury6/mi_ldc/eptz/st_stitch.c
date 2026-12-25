#include "st_stitch.h"
#include "buffer.h"
#include "map_protection.h"
#include "out_set.h"

int st_stitch_get_buffer_info(st_stitch_region *aptregion)
{
    int size = sizeof(eptz_data) + aptregion->map_width * aptregion->map_height * 4 * 2;
    int i;

    if (aptregion->overlap_num >= 0)
    {
        for (i = 0; i <= aptregion->overlap_num; i++)
            size += BUF_ALIGN(aptregion->view[i].table_width * aptregion->view[i].table_height * 4) * 2;
        for (i = 0; i < aptregion->overlap_num; i++)
            size += BUF_ALIGN(aptregion->overlap[i].table_width * aptregion->overlap[i].table_height * 4) * 2;
    }

    return size + aptregion->stitch_map_width * aptregion->stitch_map_height * 4 * 2 + 2 * BUF_ALIGN(W2C_PTMAP_SIZE) + EPTZ_FIX_BUF_SIZE;
}

eptz_data *st_stitch_get_buffer_ptr(unsigned char *pWorkingBuffer, int working_buf_len, st_stitch_region *aptregion)
{
    buf_handle tbuf;
    eptz_data *pteptzData;
    unsigned char *addr;
    int size;
    int i;

    tbuf.working_buf = pWorkingBuffer;
    tbuf.working_buf_len = working_buf_len;
    tbuf.malloc_address_now = 0;

    if (buffer_malloc(&tbuf, sizeof(eptz_data), &addr) != 0)
        return NULL;
    pteptzData = (eptz_data *)addr;
    buffer_malloc(&tbuf, aptregion->map_width * aptregion->map_height * 4, &addr);
    pteptzData->mapx_float = (float *)addr;
    buffer_malloc(&tbuf, aptregion->map_width * aptregion->map_height * 4, &addr);
    pteptzData->mapy_float = (float *)addr;

    if (aptregion->overlap_num >= 0)
    {
        for (i = 0; i <= aptregion->overlap_num; i++)
        {
            size = aptregion->view[i].table_width * aptregion->view[i].table_height * 4;
            buffer_malloc(&tbuf, size, &addr);
            pteptzData->stitch_mapx_Q15[i] = (Q15 *)addr;
            buffer_malloc(&tbuf, size, &addr);
            pteptzData->stitch_mapy_Q15[i] = (Q15 *)addr;
        }
        for (i = 0; i < aptregion->overlap_num; i++)
        {
            size = aptregion->overlap[i].table_width * aptregion->overlap[i].table_height * 4;
            buffer_malloc(&tbuf, size, &addr);
            pteptzData->stitch_mapx_Q15[aptregion->overlap_num + 1 + i] = (Q15 *)addr;
            buffer_malloc(&tbuf, size, &addr);
            pteptzData->stitch_mapy_Q15[aptregion->overlap_num + 1 + i] = (Q15 *)addr;
        }
    }

    size = aptregion->stitch_map_width * aptregion->stitch_map_height * 4;
    buffer_malloc(&tbuf, size, &addr);
    pteptzData->f_stitch_map_x_Q15 = (Q15 *)addr;
    buffer_malloc(&tbuf, size, &addr);
    pteptzData->f_stitch_map_y_Q15 = (Q15 *)addr;
    buffer_malloc(&tbuf, W2C_PTMAP_SIZE, &addr);
    pteptzData->world2cam_data.ldc_poly.trdu0.ptmap = (short unsigned int *)addr;
    buffer_malloc(&tbuf, W2C_PTMAP_SIZE, &addr);
    pteptzData->world2cam_data.ldc_poly.trdu1.ptmap = (short unsigned int *)addr;
    buffer_malloc(&tbuf, LDC_SPLIT_MAX_TILE * sizeof(ldc_split_tile), &addr);
    pteptzData->ldc_splitData.ptile = (ldc_split_tile *)addr;
    buffer_malloc(&tbuf, sizeof(file_path_data), &addr);
    pteptzData->pfile_path = (file_path_data *)addr;
    pteptzData->error_state = tbuf.malloc_address_now > tbuf.working_buf_len ? MI_EPTZ_ERR_OUT_OF_MEMORY : MI_EPTZ_ERR_NONE;

    return pteptzData;
}

eptz_data *st_stitch_map_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para, st_stitch_region *aptregion)
{
    eptz_data *pteptzData = st_stitch_get_buffer_ptr(pWorkingBuffer, working_buf_len, aptregion);

    if (pteptzData == NULL || pteptzData->error_state != MI_EPTZ_ERR_NONE)
        return pteptzData;

    pteptzData->pstitch_region = aptregion;
    pteptzData->error_state = eptz_init(pteptzData, apteptz_para);

    return pteptzData;
}

int st_stitch_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para)
{
    unsigned int grid;
    unsigned int grid_h;
    eptz_out_tile *ptout_tile = &apterpData->out_tile;
    eptz_image_data *ptout_table = &apterpData->out_table;

    if ((int)apterp_para->tconfig_para.ldc_mode != LDC_MODE_ST_STITCH)
        return MI_EPTZ_ERR_NOT_INIT_OUT;

    grid = apterp_para->tconfig_para.grid_size;
    grid_h = apterp_para->tconfig_para.grid_size_h;
    out_set_stitch(apterp_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apterpData->dst_img, ptout_table);
    ptout_tile->tile_size = grid;
    ptout_tile->tile_size_h = grid_h;
    ptout_tile->out_width_tile = (ALIGN_UP(ptout_table->ulwidth, grid) + grid) / grid;
    ptout_tile->out_height_tile = (ALIGN_UP(ptout_table->ulheight, grid_h) + grid_h) / grid_h;
    ptout_tile->out_width_tile_stride = ((ptout_tile->out_width_tile + 1) >> 1) << 2;

    return MI_EPTZ_ERR_NONE;
}

int st_stitch_parameter_set(int view_index, eptz_data *StStitchData)
{
    StStitchData->para.view_index = view_index;

    return st_stitch_out_init(StStitchData, &StStitchData->para);
}

int st_stitch_map_read(eptz_data *StStitchData, int index)
{
    int size = StStitchData->para.tconfig_para.out_width * StStitchData->para.tconfig_para.out_height * 4;

    int err_state = ldc_bin_read((unsigned char *)StStitchData->mapx_float, size, StStitchData->pfile_path->stitch_mapx_path[index]);

    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;

    return ldc_bin_read((unsigned char *)StStitchData->mapy_float, size, StStitchData->pfile_path->stitch_mapy_path[index]);
}

int st_stitch_map_float2Q15(float *mapx, float *mapy, Q15 *mapx_Q15, Q15 *mapy_Q15, eptz_data *StStitchData)
{
    int num = StStitchData->out_tile.out_width_tile * StStitchData->out_tile.out_height_tile;
    int i;

    for (i = 0; i < num; i++)
    {
        mapx_Q15[i] = FloatoQ15(mapx[i]);
        mapy_Q15[i] = FloatoQ15(mapy[i]);
    }

    return MI_EPTZ_ERR_NONE;
}

int st_stitch_map_selection(int view_index, eptz_data *StStitchData, int x_start, int x_end, int width, int y_start, int y_end, int height)
{
    st_stitch_region *ptregion = StStitchData->pstitch_region;
    int src_width = ptregion->src_width;
    int src_height = ptregion->src_height;
    float *mapx = StStitchData->mapx_float;
    float *mapy = StStitchData->mapy_float;
    int step = StStitchData->out_tile.tile_size;
    map_region tregion;
    int i, j, x, y, index;

    for (j = y_start; j <= y_end; j++)
    {
        y = j * step;
        if (y >= height - 1)
            y = height - 1;
        map_region_find(&mapx[width * y], &mapy[width * y], width, src_width, src_height, x_start * step, x_end * step, &tregion, step);
        for (i = x_start; i <= x_end; i++)
        {
            x = i * step;
            if (x > width - 1)
                x = width - 1;
            index = width * y + x;
            map_region_protect(&mapx[index], &mapy[index], src_width, src_height, i, (x_start + x_end) >> 1, &tregion);
        }
    }

    return MI_EPTZ_ERR_NONE;
}

int st_stitch_process(int view_index, eptz_data *StStitchData, int x_start, int x_end, int width, int y_start, int y_end, int height)
{
    return st_stitch_map_selection(view_index, StStitchData, x_start, x_end, width, y_start, y_end, height);
}

int st_stitch_map_gen(eptz_data *StStitchData, ldc_bin_mi_cfg *aptldc_bin_cfg, st_stitch_out *aptout)
{
    st_stitch_region *ptregion = StStitchData->pstitch_region;
    int bin_num = ptregion->overlap_num * 2 + 1;
    unsigned char *pbin_list[ST_STITCH_MAX_BIN + 1];
    st_stitch_view *ptview;
    int total_blk_num = 0;
    int x_offset = 0;
    int index = 0;
    int view, width, height;
    int err_state;
    int i, k;

    for (i = 0; i < bin_num; i++)
    {
        width = ptregion->map_width;
        height = ptregion->map_height;
        if (i > ptregion->overlap_num)
        {
            view = index % (ptregion->overlap_num + 1);
            index = view + 1;
            ptview = &ptregion->overlap[view];
        }
        else
        {
            view = index;
            ptview = &ptregion->view[view];
        }
        StStitchData->ldc_splitData.var.TABLE_WIDTH_SUBSAMPLE = ptview->table_width;
        StStitchData->ldc_splitData.var.TABLE_HEIGHT_SUBSAMPLE = ptview->table_height;

        err_state = ldc_bin_read((unsigned char *)StStitchData->mapx_float,
                                 StStitchData->para.tconfig_para.out_width * StStitchData->para.tconfig_para.out_height * 4,
                                 StStitchData->pfile_path->stitch_mapx_path[index]);
        if (err_state != MI_EPTZ_ERR_NONE)
            goto err;
        err_state = ldc_bin_read((unsigned char *)StStitchData->mapy_float,
                                 StStitchData->para.tconfig_para.out_width * StStitchData->para.tconfig_para.out_height * 4,
                                 StStitchData->pfile_path->stitch_mapy_path[index]);
        if (err_state != MI_EPTZ_ERR_NONE)
            goto err;
        err_state = st_stitch_map_selection(i, StStitchData, ptview->x_start, ptview->x_end, width, ptview->y_start, ptview->y_end, height);
        if (err_state != MI_EPTZ_ERR_NONE)
            goto err;
        err_state = ldc_split_process(&StStitchData->ldc_splitData, StStitchData->stitch_mapx_Q15[i], StStitchData->stitch_mapy_Q15[i]);
        if (err_state != MI_EPTZ_ERR_NONE)
            goto err;

        StStitchData->src_img.ulwidth = StStitchData->para.tconfig_para.in_width;
        StStitchData->src_img.ulheight = StStitchData->para.tconfig_para.in_height;
        StStitchData->src_img.ulx_start = 0;
        StStitchData->src_img.uly_start = i == 0 ? 0 : StStitchData->para.tconfig_para.in_height;
        StStitchData->out_table.ulwidth = ptview->width;
        StStitchData->out_table.ulheight = ptregion->out_height;
        StStitchData->out_table.ulx_start = x_offset;
        StStitchData->out_table.uly_start = 0;
        StStitchData->dst_img.ulx_start = 0;
        StStitchData->dst_img.uly_start = 0;
        StStitchData->dst_img.ulwidth = ptregion->base_width;
        StStitchData->dst_img.ulheight = ptregion->out_height;
        if (ptregion->overlap_num > 0)
        {
            width = ptregion->base_width;
            for (k = 0; k < ptregion->overlap_num; k++)
                width += ptregion->overlap[k].width;
            StStitchData->dst_img.ulwidth = width;
        }
        StStitchData->para.view_index = i;

        err_state = ldc_bin_gen(aptldc_bin_cfg, StStitchData);
        if (err_state != MI_EPTZ_ERR_NONE)
            goto err;

        StStitchData->out_table.ulx_start = 0;
        StStitchData->out_table.uly_start = 0;
        pbin_list[i] = (unsigned char *)aptldc_bin_cfg->pstheader;
        total_blk_num += StStitchData->ldc_splitData.tile_num;
        StStitchData->out_table.ulwidth = StStitchData->para.tconfig_para.in_width;
        StStitchData->out_table.ulheight = StStitchData->para.tconfig_para.in_height;
        x_offset += ptview->width;
        index = view + 1;
    }

    err_state = ldc_bin_concantenate(pbin_list, aptout->pbin, aptout->bin_size, ptregion->overlap_num, total_blk_num);

err:
    ldc_bin_free((void **)pbin_list, i);

    return err_state;
}

int st_stitch_region_infor(st_stitch_region *aptregion, st_stitch_out *aptout)
{
    st_stitch_layout *ptlayout = &aptout->layout;
    int view_num = aptregion->overlap_num + 1;
    int total = aptregion->overlap_num + view_num;
    int total_width = 0;
    int x = 0;
    int index = 0;
    int i;

    aptout->bin_num = 1;
    ptlayout->overlap_num = aptregion->overlap_num;
    ptlayout->view_total = total;

    for (i = 0; i < view_num && i < total; i++)
    {
        ptlayout->view[i].x = x;
        ptlayout->view[i].y = 0;
        ptlayout->view[i].width = aptregion->view[i].width;
        ptlayout->view[i].height = aptregion->view[i].height;
        index = (index + 1) % view_num;
        total_width += aptregion->view[i].width;
        x += aptregion->view[i].width;
    }
    for (; i < total; i++)
    {
        ptlayout->view[i].x = x;
        ptlayout->view[i].y = 0;
        ptlayout->view[i].width = aptregion->overlap[index].width;
        x += aptregion->overlap[index].width;
        ptlayout->view[i].height = aptregion->overlap[index].height;
        index = (index + 1) % view_num;
    }
    ptlayout->total_width = total_width;
    ptlayout->height = aptregion->view[0].height;

    return MI_EPTZ_ERR_NONE;
}
