#include <stdio.h>
#include "eis_map.h"

static void config_show(emap_config_param *config, int deb_state)
{
    if (!(deb_state & 2))
    {
        return;
    }
    printf("[mi_eptz_config_param] ldc_mode: %d\n", config->ldc_mode);
    printf("[mi_eptz_config_param] in_width: %d\n", config->in_width);
    printf("[mi_eptz_config_param] in_height: %d\n", config->in_height);
    printf("[mi_eptz_config_param] out_width: %d\n", config->out_width);
    printf("[mi_eptz_config_param] out_height: %d\n", config->out_height);
    printf("[mi_eptz_config_param] out_width_tile: %d\n", config->out_width_tile);
    printf("[mi_eptz_config_param] out_height_tile: %d\n", config->out_height_tile);
    printf("[mi_eptz_config_param] in_xc: %d\n", config->in_xc);
    printf("[mi_eptz_config_param] in_yc: %d\n", config->in_yc);
    printf("[mi_eptz_config_param] in_fisheye_radius: %d\n", config->in_fisheye_radius);
    printf("[mi_eptz_config_param] grid_size: %d\n", config->grid_size);
    printf("[mi_eptz_config_param] grid_size_h: %d\n", config->grid_size_h);
    printf("[mi_eptz_config_param] pan_min: %d\n", config->pan_min);
    printf("[mi_eptz_config_param] pan_max: %d\n", config->pan_max);
    printf("[mi_eptz_config_param] tilt_min: %d\n", config->tilt_min);
    printf("[mi_eptz_config_param] tilt_max: %d\n", config->tilt_max);
    printf("[mi_eptz_config_param] zoom_min: %d\n", config->zoom_min);
    printf("[mi_eptz_config_param] zoom_max: %d\n", config->zoom_max);
    printf("[mi_eptz_config_param] rotate_min: %d\n", config->rotate_min);
    printf("[mi_eptz_config_param] rotate_max: %d\n", config->rotate_max);
    printf("[mi_eptz_config_param] radius_min: %d\n", config->radius_min);
    printf("[mi_eptz_config_param] radius_max: %d\n", config->radius_max);
    printf("[mi_eptz_config_param] hw_mode: %d\n", config->hw_mode);
    printf("[mi_eptz_config_param] in_xc_offset: %d\n", config->in_xc_offset);
    printf("[mi_eptz_config_param] in_yc_offset: %d\n", config->in_yc_offset);
    printf("[mi_eptz_config_param] ldc_eis_split: %d\n", config->ldc_eis_split);
    printf("[mi_eptz_config_param] table_width: %d\n", config->table_width);
    printf("[mi_eptz_config_param] xBaseBits: %d\n", config->xBaseBits);
    printf("[mi_eptz_config_param] yBaseBits: %d\n", config->yBaseBits);
    printf("[mi_eptz_config_param] fov_out_1p: %d\n", config->fov_out_1p);
    printf("[mi_eptz_config_param] map_width: %d\n", config->map_width);
    printf("[mi_eptz_config_param] map_height: %d\n", config->map_height);
    printf("[mi_eptz_config_param] map_width_tile: %d\n", config->map_width_tile);
    printf("[mi_eptz_config_param] map_height_tile: %d\n", config->map_height_tile);
    printf("[mi_eptz_config_param] output_offset_x: %d\n", config->output_offset_x);
    printf("[mi_eptz_config_param] output_offset_y: %d\n", config->output_offset_y);
    printf("[mi_eptz_config_param] x_resize_ratio: %d\n", config->x_resize_ratio);
    printf("[mi_eptz_config_param] y_resize_ratio: %d\n", config->y_resize_ratio);
    printf("[mi_eptz_config_param] calib_type: %d\n", config->calib_type);
    printf("[mi_eptz_config_param] crop_en: %d\n", config->crop_en);
    printf("[mi_eptz_config_param] table_mode: %d\n", config->table_mode);
}

static int matrix_fix(int value, int bits)
{
    union
    {
        int fix;
        float real;
    } data;

    data.fix = value;
    return emap_float_to_fix(data.real, bits);
}

void emap_para_show(emap_para *para, int deb_state)
{
    config_show(&para->config, deb_state);
    if (!(deb_state & 2))
    {
        return;
    }
    printf("[mi_eptz_para] view_index: %d\n", para->view_index);
    printf("[mi_eptz_para] pan: %d\n", para->pan);
    printf("[mi_eptz_para] tilt: %d\n", para->tilt);
    printf("[mi_eptz_para] rotate: %d\n", para->rotate);
    printf("[mi_eptz_para] zoom: %d\n", (int)(para->zoom * 100.0f));
    printf("[mi_eptz_para] zoom_h: %d\n", (int)(para->zoom_h * 100.0f));
    printf("[mi_eptz_para] zoom_v: %d\n", (int)(para->zoom_v * 100.0f));
    printf("[mi_eptz_para] pi: %d\n", (int)(para->pi * 1000000.0f));
    printf("[mi_eptz_para] fc: %d\n", (int)(para->fc * 100.0f));
    printf("[mi_eptz_para] fov: %d\n", (int)(para->fov * 1000000.0f));
    printf("[mi_eptz_para] out_rot: %d\n", para->out_rot);
    printf("[mi_eptz_para] r_inside: %d\n", para->r_inside);
    printf("[mi_eptz_para] r_outside: %d\n", para->r_outside);
    printf("[mi_eptz_para] theta_start: %d\n", para->theta_start);
    printf("[mi_eptz_para] theta_end: %d\n", para->theta_end);
    printf("[mi_eptz_para] deb_state: %d\n", para->deb_state);
    printf("[mi_eptz_para] fov_out: %d\n", para->fov_out);
    printf("[mi_eptz_para] distort_intensity: %d\n", para->distort_intensity);
    printf("[mi_eptz_para] m33[0]: %d\n", matrix_fix(para->m33[0], 14));
    printf("[mi_eptz_para] m33[1]: %d\n", matrix_fix(para->m33[1], 14));
    printf("[mi_eptz_para] m33[2]: %d\n", matrix_fix(para->m33[2], 3));
    printf("[mi_eptz_para] m33[3]: %d\n", matrix_fix(para->m33[3], 14));
    printf("[mi_eptz_para] m33[4]: %d\n", matrix_fix(para->m33[4], 14));
    printf("[mi_eptz_para] m33[5]: %d\n", matrix_fix(para->m33[5], 3));
    printf("[mi_eptz_para] m33[6]: %d\n", matrix_fix(para->m33[6], 25));
    printf("[mi_eptz_para] m33[7]: %d\n", matrix_fix(para->m33[7], 25));
    printf("[mi_eptz_para] m33[8]: %d\n", matrix_fix(para->m33[8], 3));
    printf("[mi_eptz_para] fov_h: %d\n", (int)(para->zl_param.fov_h * 1000000.0f));
    printf("[mi_eptz_para] fov_v: %d\n", (int)(para->zl_param.fov_v * 1000000.0f));
}

void emap_deb_msg_init(int level, emap_data *data)
{
    if (!level)
    {
        level = 1;
    }
    data->para.deb_state = level;
    data->split.deb_state = level;
}
