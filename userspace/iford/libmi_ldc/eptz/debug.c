#include <stdio.h>
#include "debug.h"

int DEB_MSG_LEVL = 1;

void debug_mi_eptz_config_param(mi_eptz_config_param *config)
{
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] ldc_mode: %d\n", config->ldc_mode);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] in_width: %d\n", config->in_width);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] in_height: %d\n", config->in_height);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] out_width: %d\n", config->out_width);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] out_height: %d\n", config->out_height);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] out_width_tile: %d\n", config->out_width_tile);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] out_height_tile: %d\n", config->out_height_tile);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] in_xc: %d\n", config->in_xc);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] in_yc: %d\n", config->in_yc);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] in_fisheye_radius: %d\n", config->in_fisheye_radius);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] grid_size: %d\n", config->grid_size);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] grid_size_h: %d\n", config->grid_size_h);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] pan_min: %d\n", config->pan_min);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] pan_max: %d\n", config->pan_max);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] tilt_min: %d\n", config->tilt_min);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] tilt_max: %d\n", config->tilt_max);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] zoom_min: %d\n", config->zoom_min);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] zoom_max: %d\n", config->zoom_max);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] rotate_min: %d\n", config->rotate_min);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] rotate_max: %d\n", config->rotate_max);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] radius_min: %d\n", config->radius_min);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] radius_max: %d\n", config->radius_max);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] hw_mode: %d\n", config->hw_mode);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] in_xc_offset: %d\n", config->in_xc_offset);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] in_yc_offset: %d\n", config->in_yc_offset);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] frame_cnt: %d\n", config->frame_cnt);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] ldc_eis_split: %d\n", config->ldc_eis_split);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] table_width: %d\n", config->table_width);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] xBaseBits: %d\n", config->xBaseBits);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] yBaseBits: %d\n", config->yBaseBits);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] fov_out_1p: %d\n", config->fov_out_1p);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] map_width: %d\n", config->map_width);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] map_height: %d\n", config->map_height);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] map_width_tile: %d\n", config->map_width_tile);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] map_height_tile: %d\n", config->map_height_tile);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] square_width: %d\n", config->square_width);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] square_height: %d\n", config->square_height);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] squar_frame_number: %d\n", config->squar_frame_number);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] square_size: %d\n", config->square_size);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] stereo_detect_en: %d\n", config->stereo_detect_en);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] stereo_calib_en: %d\n", config->stereo_calib_en);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] stereo_rectify_offset_x: %d\n", config->stereo_rectify_offset_x);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] stereo_rectify_offset_y: %d\n", config->stereo_rectify_offset_y);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] stereo_rectify_offset_rot: %d\n", config->stereo_rectify_offset_rot);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] isShowing: %d\n", config->isShowing);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] l0_percentage: %d\n", config->l0_percentage);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] ln_percentage: %d\n", config->ln_percentage);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] minBlendStart: %d\n", config->minBlendStart);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] output_offset_x: %d\n", config->output_offset_x);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] output_offset_y: %d\n", config->output_offset_y);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] x_resize_ratio: %d\n", config->x_resize_ratio);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] y_resize_ratio: %d\n", config->y_resize_ratio);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] calib_type: %d\n", config->calib_type);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] crop_en: %d\n", config->crop_en);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] table_mode: %d\n", config->table_mode);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_config_param] split_mode: %d\n", config->split_mode);
    }
}

void debug_mi_eptz_para(mi_eptz_para *para)
{
    int i = 0;
    int *m33;

    debug_mi_eptz_config_param(&para->tconfig_para);
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] view_index: %d\n", para->view_index);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] pan: %d\n", para->pan);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] tilt: %d\n", para->tilt);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] rotate: %d\n", para->rotate);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] zoom: %f\n", (double)para->zoom);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] zoom_h: %f\n", (double)para->zoom_h);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] zoom_v: %f\n", (double)para->zoom_v);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] pi: %f\n", (double)para->pi);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] fc: %f\n", (double)para->fc);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] fov: %f\n", (double)para->fov);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] out_rot: %d\n", para->out_rot);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] r_inside: %d\n", para->r_inside);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] r_outside: %d\n", para->r_outside);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] theta_start: %d\n", para->theta_start);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] theta_end: %d\n", para->theta_end);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] deb_state: %d\n", para->deb_state);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] fov_out: %d\n", para->fov_out);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] distort_intensity: %d\n", para->distort_intensity);
    }
    m33 = (int *)para->m33;
    for (i = 0; i <= 8; i++)
    {
        if (DEB_MSG_LEVL & 2)
        {
            printf("[mi_eptz_para] m33[%d] fixed: %d\n", i, m33[i]);
        }
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] fov_h: %f\n", (double)para->zl_param.fov_h);
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[mi_eptz_para] fov_v: %f\n", (double)para->zl_param.fov_v);
    }
}
