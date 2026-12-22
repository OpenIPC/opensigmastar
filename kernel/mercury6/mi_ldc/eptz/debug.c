#include "debug.h"

int DEB_MSG_LEVL = DEB_LEVEL_ERR;

void debug_mi_eptz_config_param(mi_eptz_config_param *config)
{
    EPTZ_DBG("[mi_eptz_config_param] ldc_mode: %d\n", config->ldc_mode);
    EPTZ_DBG("[mi_eptz_config_param] in_width: %d\n", config->in_width);
    EPTZ_DBG("[mi_eptz_config_param] in_height: %d\n", config->in_height);
    EPTZ_DBG("[mi_eptz_config_param] out_width: %d\n", config->out_width);
    EPTZ_DBG("[mi_eptz_config_param] out_height: %d\n", config->out_height);
    EPTZ_DBG("[mi_eptz_config_param] out_width_tile: %d\n", config->out_width_tile);
    EPTZ_DBG("[mi_eptz_config_param] out_height_tile: %d\n", config->out_height_tile);
    EPTZ_DBG("[mi_eptz_config_param] in_xc: %d\n", config->in_xc);
    EPTZ_DBG("[mi_eptz_config_param] in_yc: %d\n", config->in_yc);
    EPTZ_DBG("[mi_eptz_config_param] in_fisheye_radius: %d\n", config->in_fisheye_radius);
    EPTZ_DBG("[mi_eptz_config_param] grid_size: %d\n", config->grid_size);
    EPTZ_DBG("[mi_eptz_config_param] grid_size_h: %d\n", config->grid_size_h);
    EPTZ_DBG("[mi_eptz_config_param] pan_min: %d\n", config->pan_min);
    EPTZ_DBG("[mi_eptz_config_param] pan_max: %d\n", config->pan_max);
    EPTZ_DBG("[mi_eptz_config_param] tilt_min: %d\n", config->tilt_min);
    EPTZ_DBG("[mi_eptz_config_param] tilt_max: %d\n", config->tilt_max);
    EPTZ_DBG("[mi_eptz_config_param] zoom_min: %d\n", config->zoom_min);
    EPTZ_DBG("[mi_eptz_config_param] zoom_max: %d\n", config->zoom_max);
    EPTZ_DBG("[mi_eptz_config_param] rotate_min: %d\n", config->rotate_min);
    EPTZ_DBG("[mi_eptz_config_param] rotate_max: %d\n", config->rotate_max);
    EPTZ_DBG("[mi_eptz_config_param] radius_min: %d\n", config->radius_min);
    EPTZ_DBG("[mi_eptz_config_param] radius_max: %d\n", config->radius_max);
    EPTZ_DBG("[mi_eptz_config_param] hw_mode: %d\n", config->hw_mode);
    EPTZ_DBG("[mi_eptz_config_param] in_xc_offset: %d\n", config->in_xc_offset);
    EPTZ_DBG("[mi_eptz_config_param] in_yc_offset: %d\n", config->in_yc_offset);
    EPTZ_DBG("[mi_eptz_config_param] frame_cnt: %d\n", config->frame_cnt);
    EPTZ_DBG("[mi_eptz_config_param] ldc_eis_split: %d\n", config->ldc_eis_split);
    EPTZ_DBG("[mi_eptz_config_param] table_width: %d\n", config->table_width);
    EPTZ_DBG("[mi_eptz_config_param] xBaseBits: %d\n", config->xBaseBits);
    EPTZ_DBG("[mi_eptz_config_param] yBaseBits: %d\n", config->yBaseBits);
    EPTZ_DBG("[mi_eptz_config_param] fov_out_1p: %d\n", config->fov_out_1p);
    EPTZ_DBG("[mi_eptz_config_param] map_width: %d\n", config->map_width);
    EPTZ_DBG("[mi_eptz_config_param] map_height: %d\n", config->map_height);
    EPTZ_DBG("[mi_eptz_config_param] map_width_tile: %d\n", config->map_width_tile);
    EPTZ_DBG("[mi_eptz_config_param] map_height_tile: %d\n", config->map_height_tile);
    EPTZ_DBG("[mi_eptz_config_param] square_width: %d\n", config->square_width);
    EPTZ_DBG("[mi_eptz_config_param] square_height: %d\n", config->square_height);
    EPTZ_DBG("[mi_eptz_config_param] squar_frame_number: %d\n", config->squar_frame_number);
    EPTZ_DBG("[mi_eptz_config_param] square_size: %d\n", config->square_size);
    EPTZ_DBG("[mi_eptz_config_param] stereo_detect_en: %d\n", config->stereo_detect_en);
    EPTZ_DBG("[mi_eptz_config_param] stereo_calib_en: %d\n", config->stereo_calib_en);
    EPTZ_DBG("[mi_eptz_config_param] stereo_rectify_offset_x: %d\n", config->stereo_rectify_offset_x);
    EPTZ_DBG("[mi_eptz_config_param] stereo_rectify_offset_y: %d\n", config->stereo_rectify_offset_y);
    EPTZ_DBG("[mi_eptz_config_param] stereo_rectify_offset_rot: %d\n", config->stereo_rectify_offset_rot);
    EPTZ_DBG("[mi_eptz_config_param] isShowing: %d\n", config->isShowing);
    EPTZ_DBG("[mi_eptz_config_param] l0_percentage: %d\n", config->l0_percentage);
    EPTZ_DBG("[mi_eptz_config_param] ln_percentage: %d\n", config->ln_percentage);
    EPTZ_DBG("[mi_eptz_config_param] minBlendStart: %d\n", config->minBlendStart);
    EPTZ_DBG("[mi_eptz_config_param] output_offset_x: %d\n", config->output_offset_x);
    EPTZ_DBG("[mi_eptz_config_param] output_offset_y: %d\n", config->output_offset_y);
    EPTZ_DBG("[mi_eptz_config_param] x_resize_ratio: %d\n", config->x_resize_ratio);
    EPTZ_DBG("[mi_eptz_config_param] y_resize_ratio: %d\n", config->y_resize_ratio);
    EPTZ_DBG("[mi_eptz_config_param] calib_type: %d\n", config->calib_type);
    EPTZ_DBG("[mi_eptz_config_param] crop_en: %d\n", config->crop_en);
    EPTZ_DBG("[mi_eptz_config_param] table_mode: %d\n", config->table_mode);
    EPTZ_DBG("[mi_eptz_config_param] pixel_size: %d\n", config->pixel_size);
}

void debug_mi_eptz_para(mi_eptz_para *para)
{
    int i;

    debug_mi_eptz_config_param(&para->tconfig_para);
    EPTZ_DBG("[mi_eptz_para] view_index: %d\n", para->view_index);
    EPTZ_DBG("[mi_eptz_para] pan: %d\n", para->pan);
    EPTZ_DBG("[mi_eptz_para] tilt: %d\n", para->tilt);
    EPTZ_DBG("[mi_eptz_para] rotate: %d\n", para->rotate);
    EPTZ_DBG("[mi_eptz_para] zoom: %f\n", para->zoom);
    EPTZ_DBG("[mi_eptz_para] zoom_h: %f\n", para->zoom_h);
    EPTZ_DBG("[mi_eptz_para] zoom_v: %f\n", para->zoom_v);
    EPTZ_DBG("[mi_eptz_para] pi: %f\n", para->pi);
    EPTZ_DBG("[mi_eptz_para] fc: %f\n", para->fc);
    EPTZ_DBG("[mi_eptz_para] fov: %f\n", para->fov);
    EPTZ_DBG("[mi_eptz_para] out_rot: %d\n", para->out_rot);
    EPTZ_DBG("[mi_eptz_para] r_inside: %d\n", para->r_inside);
    EPTZ_DBG("[mi_eptz_para] r_outside: %d\n", para->r_outside);
    EPTZ_DBG("[mi_eptz_para] theta_start: %d\n", para->theta_start);
    EPTZ_DBG("[mi_eptz_para] theta_end: %d\n", para->theta_end);
    EPTZ_DBG("[mi_eptz_para] deb_state: %d\n", para->deb_state);
    EPTZ_DBG("[mi_eptz_para] fov_out: %d\n", para->fov_out);
    EPTZ_DBG("[mi_eptz_para] distort_intensity: %d\n", para->distort_intensity);
    for (i = 0; i < 9; i++)
        EPTZ_DBG("[mi_eptz_para] m33[%d]: %f\n", i, para->m33[i]);
    EPTZ_DBG("[mi_eptz_para] fov_h: %f\n", para->zl_param.fov_h);
    EPTZ_DBG("[mi_eptz_para] fov_v: %f\n", para->zl_param.fov_v);
}
