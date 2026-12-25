

#include <stdio.h>
#include <string.h>
#include "debug.h"
#include "map_crop.h"
#include "mask.h"
#include "mi_st_stitch.h"

#define ST_STITCH_INFO_FILE "st_stitch_info.bin"

EPTZ_DEV_HANDLE mi_st_stitch_runtime_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para, st_stitch_region *aptregion)
{
    eptz_data *pteptzData = st_stitch_map_init(pWorkingBuffer, working_buf_len, apteptz_para, aptregion);

    if (pteptzData == NULL || pteptzData->error_state != MI_EPTZ_ERR_NONE)
        return NULL;

    return pteptzData;
}

int mi_st_stitch_get_buffer_info(st_stitch_region *aptregion)
{
    return st_stitch_get_buffer_info(aptregion);
}

EPTZ_NO_NEON mi_eptz_err mi_st_stitch_config_parse(mi_eptz_para *ptconfig_para)
{
    mi_eptz_config_param *ptconfig = &ptconfig_para->tconfig_para;
    mi_stitch_param *ps0 = &ptconfig->s_param[0];
    mi_stitch_param *ps1 = &ptconfig->s_param[1];
    char file_name[512] = ST_STITCH_INFO_FILE;
    char in_folder_path[512];
    char path[1028];
    CamFsFd fd;
    int grid, grid_mask, grid_m1, fs_out_width = 0;
    int b_up_x, b_bottom_x, i_up_y, s_out_width, s_out_height;
    int k;

    sprintf(in_folder_path, "%s", ptconfig->path_name[PATH_IN_FOLDER]);
    sprintf(path, "%s/%s", in_folder_path, file_name);
    if (CamFsOpen(&fd, path, 0, 0777) != CAM_FS_OK)
    {
        EPTZ_ERR("Open stitch_info.bin error !!!\n");
        return MI_EPTZ_ERR_PARSE_STITCH_FAIL;
    }

    grid = ptconfig->grid_size;
    ptconfig->frame_cnt = 2;
    if (grid == 32 || grid == 8 || grid == 16)
    {
        grid_mask = -grid;
        grid_m1 = grid - 1;
    }
    else
    {
        grid_mask = -16;
        ptconfig->grid_size = 16;
        grid = 16;
        grid_m1 = 15;
    }
    if (ptconfig->hw_mode == -1)
        ptconfig->hw_mode = 3;

    for (k = 0; k < 2; k++)
    {
        if (k == 0)
        {
            CamFsRead(fd, &ptconfig->in_width, 4);
            CamFsRead(fd, &ptconfig->in_height, 4);
            CamFsRead(fd, &ptconfig->out_width, 4);
            CamFsRead(fd, &ptconfig->out_height, 4);
            CamFsRead(fd, &ps0->b_up.x, 4);
            CamFsRead(fd, &ps0->b_up.y, 4);
            CamFsRead(fd, &ps0->b_bottom.x, 4);
            CamFsRead(fd, &ps0->b_bottom.y, 4);
            CamFsRead(fd, &ps0->i_up.x, 4);
            CamFsRead(fd, &ps0->i_up.y, 4);
            CamFsRead(fd, &ps0->i_bottom.x, 4);
            CamFsRead(fd, &ps0->i_bottom.y, 4);

            b_up_x = (ps0->b_up.x + grid - 1) & grid_mask;
            b_bottom_x = ((ps0->b_bottom.x - b_up_x + 1 + grid - 1) & grid_mask) + b_up_x - 1;
            i_up_y = (ps0->i_up.y + grid - 1) & grid_mask;
            s_out_width = (b_bottom_x - ((ps0->i_up.x + grid - 1) & grid_mask) + 1 - (grid - 1)) & grid_mask;
            s_out_height = (ps0->i_bottom.y - i_up_y + 1 - (grid - 1)) & grid_mask;
            ps0->b_up.x = b_up_x;
            ps0->b_up.y = i_up_y;
            ps0->b_bottom.x = b_bottom_x;
            ps0->i_up.y = i_up_y;
            ps0->i_up.x = b_bottom_x - s_out_width + 1;
            fs_out_width = b_bottom_x - ps0->i_up.x + 1;
            ps0->s_out_width = s_out_width;
            ps0->s_out_height = s_out_height;
            ps0->b_bottom.y = i_up_y + s_out_height - 1;
        }
        else
        {
            int i_bottom_x;
            int s1_out_width;
            int height;

            b_up_x = ps0->b_up.x;
            ps1->b_up = ps0->b_up;
            ps1->b_bottom = ps0->b_bottom;
            height = ps0->b_bottom.y - ps0->b_up.y + 1;
            ps1->i_up.x = ps0->i_up.x;
            s1_out_width = (ps0->i_bottom.x - b_up_x + 1 - grid_m1) & grid_mask;
            i_bottom_x = b_up_x + s1_out_width - 1;
            fs_out_width = fs_out_width + i_bottom_x - b_up_x + 1;
            ps1->i_up.y = ps0->i_up.y;
            ps1->i_bottom.y = ps0->i_bottom.y;
            ps1->s_out_height = height;
            ps1->s_out_width = s1_out_width;
            ps1->i_bottom.x = i_bottom_x;
            ps0->i_bottom.x = i_bottom_x;
            ps1->fs_out_width = fs_out_width;
            ps1->fs_out_height = height;
            ps0->fs_out_width = fs_out_width;
            ps0->fs_out_height = height;
        }
    }
    CamFsClose(fd);

    return MI_EPTZ_ERR_NONE;
}

int mi_st_stitch_runtime_map_gen(EPTZ_DEV_HANDLE eptz_handle, float **ppmapx, float **ppmapy, st_stitch_out *aptout)
{
    eptz_data *pteptzData = eptz_handle;
    st_stitch_layout *ptlayout = aptout->layout;
    ldc_bin_mi_cfg tldc_bin_cfg;
    int err_state;

    err_state = st_stitch_map_gen(pteptzData, ppmapx, ppmapy, &tldc_bin_cfg, aptout);
    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;
    err_state = st_stitch_region_infor(pteptzData->pstitch_region, aptout);
    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;

    return mask_stitch_generate_mask(ptlayout, ptlayout->view_total, pteptzData->para.tconfig_para.ln_percentage);
}

mi_eptz_err mi_st_stitch_buffer_free(st_stitch_out *aptout)
{
    int i;

    for (i = 0; i < aptout->bin_num; i++)
    {
        if (aptout->pbin[i] == NULL)
            return MI_EPTZ_ERR_MEM_FREE_FAIL;
        CamOsMemRelease(aptout->pbin[i]);
    }

    return MI_EPTZ_ERR_NONE;
}

static inline int st_stitch_point_valid(Q15 *mapx_Q15, Q15 *mapy_Q15, int index, int src_width, int src_height)
{
    return mapx_Q15[index] >= 0 && mapx_Q15[index] < IntoQ15(src_width) && mapy_Q15[index] >= 0 && mapy_Q15[index] < IntoQ15(src_height);
}

int mi_st_stitch_autocrop(st_stitch_autocrop *aptcrop, int blend_mode)
{
    int view_num = aptcrop->view_num;
    Q15 *mapx_Q15 = aptcrop->mapx_Q15;
    Q15 *mapy_Q15 = aptcrop->mapy_Q15;
    int width = aptcrop->width;
    int height = aptcrop->height;
    int src_width = aptcrop->src_width;
    int src_height = aptcrop->src_height;
    int map_size = width * height;
    st_stitch_rect *ptview = aptcrop->pview_rect;
    st_stitch_rect *ptoverlap = aptcrop->poverlap_rect;
    st_stitch_rect *ptcrop = aptcrop->pcrop_rect;
    region_info tregion;
    int x_min, x_max;
    int err_state;
    int i, j, k, row;

    for (k = 0; k < view_num; k++)
    {
        Q15 *pmapx = mapx_Q15 + k * map_size;
        Q15 *pmapy = mapy_Q15 + k * map_size;

        err_state = map_crop_find(pmapx, pmapy, &tregion, width, height, src_width, src_height);
        if (err_state != MI_EPTZ_ERR_NONE)
            return err_state;

        x_min = width;
        x_max = 0;
        for (j = 0, row = 0; j < height; j++, row += width)
        {
            for (i = 0; i < width; i++)
            {
                if (!st_stitch_point_valid(pmapx, pmapy, row + i, src_width, src_height))
                    continue;
                if (i < x_min && st_stitch_point_valid(pmapx, pmapy, row + i + 2, src_width, src_height))
                    x_min = i;
                if (i > x_max && st_stitch_point_valid(pmapx, pmapy, row + i - 2, src_width, src_height))
                    x_max = i;
            }
        }

        if (blend_mode == ST_STITCH_BLEND_ALPHA)
        {
            ptview[k].x_start = tregion.min_x;
            x_min = tregion.min_x;
            ptview[k].x_end = tregion.max_x;
            x_max = tregion.max_x;
        }
        else if (k == 0)
        {
            ptview[0].x_start = tregion.min_x;
            ptview[0].x_end = x_max;
            x_max = ptview[k].x_end;
            x_min = ptview[k].x_start;
        }
        else if (k == view_num - 1)
        {
            ptview[k].x_start = x_min;
            x_max = tregion.max_x;
            ptview[k].x_end = x_max;
        }
        else
        {
            ptview[k].x_start = x_min;
            ptview[k].x_end = x_max;
        }
        ptview[k].y_start = tregion.min_y;
        ptview[k].width = x_max - x_min + 1;
        ptview[k].y_end = tregion.max_y;
        ptview[k].height = tregion.max_y - tregion.min_y + 1;
    }

    ptcrop->y_start = 0;
    ptcrop->y_end = height;
    ptcrop->x_end = 0;
    ptcrop->x_start = width;
    for (k = 0; k < view_num; k++)
    {
        if (ptcrop->x_start >= ptview[k].x_start)
            ptcrop->x_start = ptview[k].x_start;
        if (ptcrop->x_end < ptview[k].x_end)
            ptcrop->x_end = ptview[k].x_end;
        if (ptcrop->y_start < ptview[k].y_start)
            ptcrop->y_start = ptview[k].y_start;
        if (ptcrop->y_end >= ptview[k].y_end)
            ptcrop->y_end = ptview[k].y_end;
    }
    ptcrop->width = ptcrop->x_end - ptcrop->x_start + 1;
    ptcrop->height = ptcrop->y_end - ptcrop->y_start + 1;

    for (k = 0; k < view_num - 1; k++)
    {
        ptoverlap[k].x_start = ptview[k + 1].x_start;
        ptoverlap[k].height = ptcrop->y_end - ptcrop->y_start + 1;
        ptoverlap[k].x_end = ptview[k].x_end;
        ptoverlap[k].width = ptview[k].x_end - ptview[k + 1].x_start + 1;
        ptoverlap[k].y_start = ptcrop->y_start;
        ptoverlap[k].y_end = ptcrop->y_end;
    }

    tregion.max_x = ptcrop->x_end;
    tregion.min_x = ptcrop->x_start;
    tregion.max_y = ptcrop->y_end;
    tregion.min_y = ptcrop->y_start;
    map_crop_posmap_create(aptcrop->posmapx_Q15, aptcrop->posmapy_Q15, &tregion, width, height);

    for (k = 0; k < view_num; k++)
    {
        float *pmapx = aptcrop->ppmapx[k];
        float *pmapy = aptcrop->ppmapy[k];

        map_crop_resize(mapx_Q15 + k * map_size, mapy_Q15 + k * map_size, aptcrop->posmapx_Q15, aptcrop->posmapy_Q15, aptcrop->dst_mapx_Q15,
                        aptcrop->dst_mapy_Q15, width, height);
        for (i = 0; i < map_size; i++)
        {
            pmapx[i] = Q15toFloat(aptcrop->dst_mapx_Q15[i]);
            pmapy[i] = Q15toFloat(aptcrop->dst_mapy_Q15[i]);
        }
    }

    for (k = 0; k < view_num - 1; k++)
    {
        int x = width * (ptoverlap[k].x_start - ptcrop->x_start) / ptcrop->width;
        int w = ptoverlap[k].width * width / ptcrop->width;
        int y = height * (ptoverlap[k].y_start - ptcrop->y_start) / ptcrop->height;
        int h = ptoverlap[k].height * height / ptcrop->height;

        ptoverlap[k].x_start = x;
        ptoverlap[k].x_end = x + w - 1;
        ptoverlap[k].width = w;
        ptoverlap[k].y_start = y;
        ptoverlap[k].y_end = y + h - 1;
        ptoverlap[k].height = h;
    }

    ptcrop->width = width;
    ptcrop->height = height;
    ptcrop->x_end = width - 1;
    ptcrop->y_end = height - 1;
    ptcrop->x_start = 0;
    ptcrop->y_start = 0;

    return MI_EPTZ_ERR_NONE;
}
