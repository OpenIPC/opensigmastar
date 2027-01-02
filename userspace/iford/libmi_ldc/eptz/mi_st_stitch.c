#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mi_st_stitch.h"
#include "debug.h"
#include "map_crop.h"
#include "mask.h"
#include "q15.h"
#include "st_stitch.h"
#include "mi_eptz_linux.h"

EPTZ_DEV_HANDLE mi_st_stitch_runtime_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para, st_stitch_region *aptregion)
{
    eptz_data *v8;
    eptz_data *v12;

    v8 = st_stitch_map_init(pWorkingBuffer, working_buf_len, apteptz_para, aptregion);
    if (v8->error_state != 512)
    {
        return NULL;
    }
    v12 = v8;
    return v12;
}

int mi_st_stitch_get_buffer_info(st_stitch_region *aptregion)
{
    int ret = 0;

    ret = st_stitch_get_buffer_info(aptregion);
    return ret;
}

mi_eptz_err mi_st_stitch_config_parse(mi_eptz_para *ptconfig_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    int i;
    int v24;
    int v28;
    int grid_size_mask;
    int v36;
    FILE *v40;
    int grid_size;
    int grid_size_sum;
    int v52;
    int v56;
    int v60;
    int v64;
    char folder[512];
    char info_path[1024];
    char info_name[512] = "st_stitch_info.bin";

    grid_size_mask = 0;
    v36 = 2;
    v24 = 0;
    v28 = 0;
    sprintf(folder, "%s", ptconfig_para->tconfig_para.path_name[0]);
    sprintf(info_path, "%s/%s", folder, info_name);
    v40 = fopen(info_path, "rb");
    if (!v40)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("Open st_stitch_info.bin error and the path = %s!!!\n", info_path);
        }
        ret = MI_EPTZ_ERR_PARSE_STITCH_FAIL;
    }
    else
    {
        ptconfig_para->tconfig_para.frame_cnt = v36;
        if (ptconfig_para->tconfig_para.grid_size != 8 && ptconfig_para->tconfig_para.grid_size != 16 && ptconfig_para->tconfig_para.grid_size != 32)
        {
            ptconfig_para->tconfig_para.grid_size = 16;
        }
        grid_size = ptconfig_para->tconfig_para.grid_size;
        if (ptconfig_para->tconfig_para.hw_mode == -1)
        {
            ptconfig_para->tconfig_para.hw_mode = 3;
        }
        grid_size_mask = -grid_size;
        for (i = 0; i < v36; i++)
        {
            if (!i)
            {
                fread(&ptconfig_para->tconfig_para.in_width, 4, 1, v40);
                fread(&ptconfig_para->tconfig_para.in_height, 4, 1, v40);
                fread(&ptconfig_para->tconfig_para.out_width, 4, 1, v40);
                fread(&ptconfig_para->tconfig_para.out_height, 4, 1, v40);
                fread(&ptconfig_para->tconfig_para.s_param[i].b_up, 2, 1, v40);
                fread(&ptconfig_para->tconfig_para.s_param[i].b_up.y, 2, 1, v40);
                fread(&ptconfig_para->tconfig_para.s_param[i].b_bottom, 2, 1, v40);
                fread(&ptconfig_para->tconfig_para.s_param[i].b_bottom.y, 2, 1, v40);
                fread(&ptconfig_para->tconfig_para.s_param[i].i_up, 2, 1, v40);
                fread(&ptconfig_para->tconfig_para.s_param[i].i_up.y, 2, 1, v40);
                fread(&ptconfig_para->tconfig_para.s_param[i].i_bottom, 2, 1, v40);
                fread(&ptconfig_para->tconfig_para.s_param[i].i_bottom.y, 2, 1, v40);
                ptconfig_para->tconfig_para.s_param[i].b_up.y = ptconfig_para->tconfig_para.s_param[i].i_up.y;
                ptconfig_para->tconfig_para.s_param[i].b_bottom.y = ptconfig_para->tconfig_para.s_param[i].i_bottom.y;
                v52 = (ptconfig_para->tconfig_para.s_param[i].b_up.x + grid_size - 1) & grid_size_mask;
                ptconfig_para->tconfig_para.s_param[i].b_up.x = v52;
                v56 = (ptconfig_para->tconfig_para.s_param[i].b_up.y + grid_size - 1) & grid_size_mask;
                ptconfig_para->tconfig_para.s_param[i].b_up.y = v56;
                v60 = ptconfig_para->tconfig_para.s_param[i].b_bottom.x - ptconfig_para->tconfig_para.s_param[i].b_up.x + 1;
                grid_size_sum = (grid_size + v60 - 1) & grid_size_mask;
                ptconfig_para->tconfig_para.s_param[i].b_bottom.x = (unsigned short)((unsigned short)((unsigned short)ptconfig_para->tconfig_para.s_param[i].b_up.x + (unsigned short)grid_size_sum) - 1);
                v52 = (ptconfig_para->tconfig_para.s_param[i].i_up.x + grid_size - 1) & grid_size_mask;
                ptconfig_para->tconfig_para.s_param[i].i_up.x = v52;
                v56 = (ptconfig_para->tconfig_para.s_param[i].i_up.y + grid_size - 1) & grid_size_mask;
                ptconfig_para->tconfig_para.s_param[i].i_up.y = v56;
                ptconfig_para->tconfig_para.s_param[i].s_out_width = ptconfig_para->tconfig_para.s_param[i].b_bottom.x - ptconfig_para->tconfig_para.s_param[i].i_up.x + 1;
                ptconfig_para->tconfig_para.s_param[i].s_out_height = ptconfig_para->tconfig_para.s_param[i].b_bottom.y - ptconfig_para->tconfig_para.s_param[i].b_up.y + 1;
                grid_size_sum = (ptconfig_para->tconfig_para.s_param[i].s_out_width - grid_size + 1) & grid_size_mask;
                ptconfig_para->tconfig_para.s_param[i].s_out_width = grid_size_sum;
                ptconfig_para->tconfig_para.s_param[i].i_up.x = (unsigned short)((unsigned short)((unsigned short)ptconfig_para->tconfig_para.s_param[i].b_bottom.x - (unsigned short)ptconfig_para->tconfig_para.s_param[i].s_out_width) + 1);
                v64 = (ptconfig_para->tconfig_para.s_param[i].s_out_height - grid_size + 1) & grid_size_mask;
                ptconfig_para->tconfig_para.s_param[i].s_out_height = v64;
                ptconfig_para->tconfig_para.s_param[i].b_bottom.y = (unsigned short)((unsigned short)((unsigned short)ptconfig_para->tconfig_para.s_param[i].b_up.y + (unsigned short)ptconfig_para->tconfig_para.s_param[i].s_out_height) - 1);
                v24 = ptconfig_para->tconfig_para.s_param[i].b_bottom.x - ptconfig_para->tconfig_para.s_param[i].i_up.x + 1;
                v28 = ptconfig_para->tconfig_para.s_param[i].b_bottom.y - ptconfig_para->tconfig_para.s_param[i].b_up.y + 1;
            }
            else
            {
                ptconfig_para->tconfig_para.s_param[i].b_up.x = *(short *)((char *)ptconfig_para + (i * 152 + 5232));
                ptconfig_para->tconfig_para.s_param[i].b_up.y = *(short *)((char *)ptconfig_para + (i * 152 + 5234));
                ptconfig_para->tconfig_para.s_param[i].b_bottom.x = *(short *)((char *)ptconfig_para + (i * 152 + 5236));
                ptconfig_para->tconfig_para.s_param[i].b_bottom.y = *(short *)((char *)ptconfig_para + (i * 152 + 5238));
                ptconfig_para->tconfig_para.s_param[i].i_up.x = *(short *)((char *)ptconfig_para + (i * 152 + 5240));
                ptconfig_para->tconfig_para.s_param[i].i_up.y = *(short *)((char *)ptconfig_para + (i * 152 + 5242));
                ptconfig_para->tconfig_para.s_param[i].i_bottom.x = *(short *)((char *)ptconfig_para + (i * 152 + 5244));
                ptconfig_para->tconfig_para.s_param[i].i_bottom.y = *(short *)((char *)ptconfig_para + (i * 152 + 5246));
                ptconfig_para->tconfig_para.s_param[i].s_out_width = ptconfig_para->tconfig_para.s_param[i].i_bottom.x - ptconfig_para->tconfig_para.s_param[i].b_up.x + 1;
                ptconfig_para->tconfig_para.s_param[i].s_out_height = ptconfig_para->tconfig_para.s_param[i].b_bottom.y - ptconfig_para->tconfig_para.s_param[i].b_up.y + 1;
                grid_size_sum = (ptconfig_para->tconfig_para.s_param[i].s_out_width - grid_size + 1) & grid_size_mask;
                ptconfig_para->tconfig_para.s_param[i].s_out_width = grid_size_sum;
                ptconfig_para->tconfig_para.s_param[i].i_bottom.x = (unsigned short)((unsigned short)((unsigned short)ptconfig_para->tconfig_para.s_param[i].b_up.x + (unsigned short)grid_size_sum) - 1);
                *(unsigned short *)((char *)ptconfig_para + (i * 152 + 5244)) = ptconfig_para->tconfig_para.s_param[i].i_bottom.x;
                v24 += ptconfig_para->tconfig_para.s_param[i].i_bottom.x - ptconfig_para->tconfig_para.s_param[i].b_up.x + 1;
                v28 = ptconfig_para->tconfig_para.s_param[i].b_bottom.y - ptconfig_para->tconfig_para.s_param[i].b_up.y + 1;
            }
        }
        for (i = v36 - 1; i >= 0; i--)
        {
            ptconfig_para->tconfig_para.s_param[i].fs_out_width = v24;
            ptconfig_para->tconfig_para.s_param[i].fs_out_height = v28;
        }
        fclose(v40);
    }
    return ret;
}

int mi_st_stitch_runtime_map_gen(EPTZ_DEV_HANDLE eptz_handle, float **ppmapx, float **ppmapy, st_stitch_out *aptout)
{
    int ret = MI_EPTZ_ERR_NONE;
    st_stitch_layout *layout = aptout->layout;
    EPTZ_DEV_HANDLE eptz_handle2 = eptz_handle;
    ldc_bin_mi_cfg bin_cfg;

    ret = st_stitch_map_gen(eptz_handle2, ppmapx, ppmapy, &bin_cfg, aptout);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = st_stitch_region_infor(((st_stitch_region **)eptz_handle2)[1756], aptout);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = mask_stitch_generate_mask(layout, layout->view_total, ((int *)eptz_handle2)[1413]);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

mi_eptz_err mi_st_stitch_buffer_free(st_stitch_out *aptout)
{
    int i;
    int ret = MI_EPTZ_ERR_NONE;

    for (i = 0; i < aptout->bin_num; i++)
    {
        if (!aptout->pbin[i])
        {
            ret = MI_EPTZ_ERR_MEM_FREE_FAIL;
            return ret;
        }
        free(aptout->pbin[i]);
        aptout->pbin[i] = NULL;
    }
    return ret;
}

int mi_st_stitch_autocrop(st_stitch_autocrop *aptcrop, int blend_mode)
{
    int ret = MI_EPTZ_ERR_NONE;
    Q15 *mapx_Q15_sum = NULL;
    Q15 *mapy_Q15_sum = NULL;
    int k_ = 0;
    int k_2 = 0;
    int k = 0;
    int j = 0;
    int i = 0;
    int i_ = 0;
    int k_sum = 0;
    int width = 0;
    int height = 0;
    int src_width = 0;
    int src_height = 0;
    int view_num = aptcrop->view_num;
    Q15 *mapx_Q15 = aptcrop->mapx_Q15;
    Q15 *mapy_Q15 = aptcrop->mapy_Q15;
    Q15 *posmapx_Q15 = aptcrop->posmapx_Q15;
    Q15 *posmapy_Q15 = aptcrop->posmapy_Q15;
    Q15 *dst_mapx_Q15 = aptcrop->dst_mapx_Q15;
    Q15 *dst_mapy_Q15 = aptcrop->dst_mapy_Q15;
    float **ppmapx;
    float **ppmapy;
    st_stitch_rect *pview_rect;
    st_stitch_rect *poverlap_rect;
    st_stitch_rect *pcrop_rect;
    float *v120;
    float *v124;
    region_info region;

    width = aptcrop->width;
    height = aptcrop->height;
    src_width = aptcrop->src_width;
    src_height = aptcrop->src_height;
    ppmapx = aptcrop->ppmapx;
    ppmapy = aptcrop->ppmapy;
    pview_rect = aptcrop->pview_rect;
    poverlap_rect = aptcrop->poverlap_rect;
    pcrop_rect = aptcrop->pcrop_rect;
    for (i = 0; i < view_num; i++)
    {
        i_ = i;
        mapx_Q15_sum = mapx_Q15 + width * height * i;
        mapy_Q15_sum = mapy_Q15 + width * height * i;
        ret = map_crop_find(mapx_Q15_sum, mapy_Q15_sum, &region, width, height, src_width, src_height);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        k_ = 0;
        k_2 = width;
        for (j = 0; j < height; j++)
        {
            for (k = 0; k < width; k++)
            {
                k_sum = k + j * width;
                if (mapx_Q15_sum[k_sum] >= 0 && mapx_Q15_sum[k_sum] < IntoQ15(src_width) && mapy_Q15_sum[k_sum] >= 0 && mapy_Q15_sum[k_sum] < IntoQ15(src_height))
                {
                    if (k < k_2 && mapx_Q15_sum[k_sum + 2] >= 0 && mapx_Q15_sum[k_sum + 2] < IntoQ15(src_width) && mapy_Q15_sum[k_sum + 2] >= 0 && mapy_Q15_sum[k_sum + 2] < IntoQ15(src_height))
                    {
                        k_2 = k;
                    }
                    if (k > k_ && mapx_Q15_sum[k_sum - 2] >= 0 && mapx_Q15_sum[k_sum - 2] < IntoQ15(src_width) && mapy_Q15_sum[k_sum - 2] >= 0 && mapy_Q15_sum[k_sum - 2] < IntoQ15(src_height))
                    {
                        k_ = k;
                    }
                }
            }
        }
        if (blend_mode == 512)
        {
            pview_rect[i].x_start = region.min_x;
            pview_rect[i].x_end = region.max_x;
        }
        else if (!i_)
        {
            pview_rect[i].x_start = region.min_x;
            pview_rect[i].x_end = k_;
        }
        else if (i_ == view_num - 1)
        {
            pview_rect[i].x_start = k_2;
            pview_rect[i].x_end = region.max_x;
        }
        else
        {
            pview_rect[i].x_start = k_2;
            pview_rect[i].x_end = k_;
        }
        pview_rect[i].y_start = region.min_y;
        pview_rect[i].y_end = region.max_y;
        pview_rect[i].width = pview_rect[i].x_end - pview_rect[i].x_start + 1;
        pview_rect[i].height = pview_rect[i].y_end - pview_rect[i].y_start + 1;
    }
    pcrop_rect->x_start = width;
    pcrop_rect->y_start = 0;
    pcrop_rect->x_end = 0;
    pcrop_rect->y_end = height;
    for (i = 0; i < view_num; i++)
    {
        pcrop_rect->x_start = pview_rect[i].x_start < pcrop_rect->x_start ? pview_rect[i].x_start : pcrop_rect->x_start;
        pcrop_rect->x_end = pview_rect[i].x_end >= pcrop_rect->x_end ? pview_rect[i].x_end : pcrop_rect->x_end;
        pcrop_rect->y_start = pview_rect[i].y_start >= pcrop_rect->y_start ? pview_rect[i].y_start : pcrop_rect->y_start;
        pcrop_rect->y_end = pview_rect[i].y_end < pcrop_rect->y_end ? pview_rect[i].y_end : pcrop_rect->y_end;
    }
    pcrop_rect->width = pcrop_rect->x_end - pcrop_rect->x_start + 1;
    pcrop_rect->height = pcrop_rect->y_end - pcrop_rect->y_start + 1;
    for (i = 0; i < view_num - 1; i++)
    {
        poverlap_rect[i].x_start = pview_rect[i + 1].x_start;
        poverlap_rect[i].x_end = pview_rect[i].x_end;
        poverlap_rect[i].y_start = pcrop_rect->y_start;
        poverlap_rect[i].y_end = pcrop_rect->y_end;
        poverlap_rect[i].width = poverlap_rect[i].x_end - poverlap_rect[i].x_start + 1;
        poverlap_rect[i].height = poverlap_rect[i].y_end - poverlap_rect[i].y_start + 1;
    }
    region.min_x = pcrop_rect->x_start;
    region.min_y = pcrop_rect->y_start;
    region.max_x = pcrop_rect->x_end;
    region.max_y = pcrop_rect->y_end;
    map_crop_posmap_create(posmapx_Q15, posmapy_Q15, &region, width, height);
    for (i = 0; i < view_num; i++)
    {
        mapx_Q15_sum = mapx_Q15 + width * height * i;
        mapy_Q15_sum = mapy_Q15 + width * height * i;
        map_crop_resize(mapx_Q15_sum, mapy_Q15_sum, posmapx_Q15, posmapy_Q15, dst_mapx_Q15, dst_mapy_Q15, width, height);
        v120 = ppmapx[i];
        v124 = ppmapy[i];
        for (k = 0; k < width * height; k++)
        {
            v120[k] = Q15toFloat(dst_mapx_Q15[k]);
            v124[k] = Q15toFloat(dst_mapy_Q15[k]);
        }
    }
    for (i = 0; i < view_num - 1; i++)
    {
        poverlap_rect[i].x_start = (poverlap_rect[i].x_start - pcrop_rect->x_start) * width / pcrop_rect->width;
        poverlap_rect[i].y_start = (poverlap_rect[i].y_start - pcrop_rect->y_start) * height / pcrop_rect->height;
        poverlap_rect[i].width = poverlap_rect[i].width * width / pcrop_rect->width;
        poverlap_rect[i].height = poverlap_rect[i].height * height / pcrop_rect->height;
        poverlap_rect[i].x_end = poverlap_rect[i].x_start + poverlap_rect[i].width - 1;
        poverlap_rect[i].y_end = poverlap_rect[i].y_start + poverlap_rect[i].height - 1;
    }
    pcrop_rect->x_start = 0;
    pcrop_rect->y_start = 0;
    pcrop_rect->width = width;
    pcrop_rect->height = height;
    pcrop_rect->x_end = pcrop_rect->x_start + pcrop_rect->width - 1;
    pcrop_rect->y_end = pcrop_rect->y_start + pcrop_rect->height - 1;
    return ret;
}
