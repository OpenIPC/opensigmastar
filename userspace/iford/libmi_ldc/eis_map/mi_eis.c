#include <stdio.h>
#include <string.h>
#include "CrossPlatform.h"
#include "eis_map.h"
#include "mi_eis.h"

static const char func_name[] = "mi_get_map_boundary";

void emap_file_path_init(emap_file_path *path, emap_para *para)
{
    char (*name)[512] = para->config.path_name;

    strcpy(path->in_folder_path, name[0]);
    strcpy(path->out_folder_path, name[1]);
    strcpy(path->ldc_bin_path, name[2]);
    sprintf(path->src_img_path, "%s/%s", path->in_folder_path, name[3]);
    strcpy(path->extra_path, name[10]);
    if (para->config.ldc_mode == LDC_MODE_MAP2BIN)
    {
        sprintf(path->mapx_path, "%s/%s", path->in_folder_path, name[5]);
        sprintf(path->mapy_path, "%s/%s", path->in_folder_path, name[6]);
    }
    else
    {
        sprintf(path->mapx_path, "%s/mapx.bin", path->out_folder_path);
        sprintf(path->mapy_path, "%s/mapy.bin", path->out_folder_path);
    }
    sprintf(path->tpoly_path, "%s/Cali_LDCpoly.bin", path->in_folder_path);
    sprintf(path->trdu0to180_path, "%s/trdu0to180.bin", path->in_folder_path);
    sprintf(path->trdu180to220_path, "%s/trdu180to220.bin", path->in_folder_path);
    sprintf(path->tpoly_new_path, "%s/CalibPoly_new.bin", path->in_folder_path);
    sprintf(path->matrix_path, "%s/matrix_3x3.txt", path->in_folder_path);
    sprintf(path->calib_cal_path, "%s/calib.cal", path->in_folder_path);
}

static void bin_status_show(emap_data *data, int deb_state)
{
    if (deb_state & 4096)
    {
        printf("[DEBUG] bin_status: %d\n", data->bin_status);
    }
}

static int map_ratio_get(emap_config_param *config)
{
    emap_undist_calib calib;
    emap_poly *poly = &calib.poly;
    int ret;

    poly->ptchnattr = config->ptchnattr;
    poly->trdu0.ptmap = NULL;
    poly->trdu1.ptmap = NULL;
    if (config->calib_type == EMAP_CALIB_ZOOM)
    {
        emap_poly_zoom_init((emap_poly **)poly, config->in_xc, config->in_yc, config->in_fisheye_radius, config->in_xc_offset, config->in_yc_offset, 1);
    }
    else
    {
        emap_poly_new_init(poly, NULL, config->in_xc, config->in_yc, config->in_fisheye_radius, config->in_xc_offset, config->in_yc_offset);
    }
    emap_undist_calib_init(config, &calib, poly);
    ret = emap_undist_boundary(NULL, NULL, &calib);
    config->map_ratio = calib.map_ratio;
    return ret;
}

static int buffer_info_get(emap_config_param *config)
{
    if (emap_config_check(config) != MI_EPTZ_ERR_NONE)
    {
        return -1;
    }
    if (config->ldc_mode == LDC_MODE_RSC && !EMAP_NO_CALIB(config->calib_type) && map_ratio_get(config) != MI_EPTZ_ERR_NONE)
    {
        return -1;
    }
    return emap_working_buffer_size(config);
}

static emap_data *data_init(void *buf, int buf_len, emap_para *para)
{
    int ldc_mode = para->config.ldc_mode;
    emap_data *data;

    data = emap_working_buffer_set(buf, buf_len, &para->config);
    if (data->error_state != MI_EPTZ_ERR_NONE)
    {
        printf("get buffer ptr err: %d\n", data->error_state);
        return data;
    }
    data->error_state = emap_version_check(&para->config);
    if (data->error_state != MI_EPTZ_ERR_NONE)
    {
        return data;
    }
    data->error_state = emap_init(data, para);
    if (data->error_state != MI_EPTZ_ERR_NONE)
    {
        printf("eptz_init err: %d\n", data->error_state);
        return data;
    }
    if (ldc_mode == LDC_MODE_RSC)
    {
        if (!para->config.ldc_eis_split)
        {
            data->error_state = emap_boundary_search(data, NULL);
            if (data->error_state != MI_EPTZ_ERR_NONE)
            {
                printf("RSC_boundary_search err: %d\n", data->error_state);
                return data;
            }
            if (data->para.config.calib_type != EMAP_CALIB_ZOOM && data->undist_en == 1)
            {
                data->error_state = emap_undist_map(0, 0, 0, data, data->undist_mapx_Q15, data->undist_mapy_Q15);
                if (data->error_state != MI_EPTZ_ERR_NONE)
                {
                    printf("RSC_dispmap_gen err: %d\n", data->error_state);
                    return data;
                }
            }
        }
    }
    else if (ldc_mode == EMAP_MODE_PANINI)
    {
        data->error_state = emap_undist_map(0, 0, 0, data, data->undist_mapx_Q15, data->undist_mapy_Q15);
        if (data->error_state != MI_EPTZ_ERR_NONE)
        {
            printf("Panini_dispmap_gen err: %d\n", data->error_state);
            return data;
        }
    }
    data->para.zl_param = para->zl_param;
    emap_limit_set(&data->para, data);
    return data;
}

static emap_data *runtime_init(void *buf, int buf_len, emap_para *para)
{
    emap_data *data;

    if (!Platform_Check())
    {
        puts("****** Warning!! IC version check wrong ******");
        return NULL;
    }
    data = data_init(buf, buf_len, para);
    return data->error_state == MI_EPTZ_ERR_NONE ? data : NULL;
}

static int parameter_set(emap_data *data, emap_para *para)
{
    int ret = MI_EPTZ_ERR_BIN_NOT_DONE;

    if (data->bin_status == 2)
    {
        data->bin_status = 0;
        ret = emap_rsc_parameter_set(para->zoom, para->zl_param.fov_h, para->zl_param.fov_v, para->view_index, para->m33, &para->rsc_region, para->out_rot, data);
        emap_distort_intensity_set(&data->world2cam_data, para->distort_intensity);
        data->dst_img.xc -= data->para.config.output_offset_x;
        data->dst_img.yc -= data->para.config.output_offset_y;
        if (ret == MI_EPTZ_ERR_NONE)
        {
            emap_split_init(&data->split, data);
            emap_fc_set(data->para.fc, &data->world2cam_data);
            return ret;
        }
    }
    data->bin_status = 2;
    return ret;
}

static int runtime_parameter_set(emap_data *data, emap_para *para)
{
    int ret;

    emap_deb_msg_init(para->deb_state, data);
    ret = parameter_set(data, para);
    bin_status_show(data, data->para.deb_state);
    emap_para_show(&data->para, data->para.deb_state);
    return ret;
}

static int bin_size_get(emap_data *data, int *bin_size)
{
    emap_split *split = &data->split;
    int deb_state = data->para.deb_state;
    int ret = MI_EPTZ_ERR_BIN_NOT_READY;

    if (!data->bin_status)
    {
        data->bin_status = 1;
        ret = emap_rsc_map_gen(data);
        if (ret == MI_EPTZ_ERR_NONE)
        {
            if (deb_state & 2)
            {
                printf("[DEBUG] deb_state: %d\n", 1040);
            }
            ret = emap_split_process(split, data->mapx_Q15, data->mapy_Q15);
            if (ret == MI_EPTZ_ERR_NONE)
            {
                *bin_size = emap_bin_size(split->ptile, split->tile_num, data->para.config.ldc_eis_split);
                *bin_size += emap_delta_Q15_size(split->ptile, split->tile_num);
                bin_status_show(data, deb_state);
                return ret;
            }
        }
    }
    bin_status_show(data, deb_state);
    data->bin_status = 2;
    return ret;
}

static int runtime_bin_size(emap_data *data, emap_para *para, int *bin_size)
{
    int show = data->para.deb_state & 2;
    int ret;

    if (show)
    {
        printf("[DEBUG] deb_state: %d\n", 1031);
    }
    ret = runtime_parameter_set(data, para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (show)
    {
        printf("[DEBUG] deb_state: %d\n", 1032);
    }
    return bin_size_get(data, bin_size);
}

static int bin_get(emap_data *data, emap_bin *bin, void **ppbin_buf)
{
    int deb_state = data->para.deb_state;
    int ret;

    if (data->bin_status == 1)
    {
        ret = emap_bin_gen(data, bin, ppbin_buf);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            bin_status_show(data, deb_state);
            data->bin_status = 2;
            return ret;
        }
        *ppbin_buf = bin->pstheader;
        data->bin_status = 2;
    }
    ret = time_log_show(data->ptime_log);
    bin_status_show(data, deb_state);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        data->bin_status = 2;
    }
    return ret;
}

static void config_simple_set(mi_eptz_para *para, emap_config_param *config)
{
    mi_eptz_config_param *in = &para->tconfig_para;

    memset(config, 0, sizeof(*config));
    config->ldc_mode = in->ldc_mode;
    config->in_width = in->in_width;
    config->in_height = in->in_height;
    config->out_width = in->out_width;
    config->out_height = in->out_height;
    config->grid_size = in->grid_size;
    config->grid_size_h = in->grid_size_h;
    config->ldc_eis_split = in->ldc_eis_split;
    config->map_width = in->map_width;
    config->map_height = in->map_height;
    config->calib_type = in->calib_type;
    config->map_ratio = in->map_ratio;
    if (in->ptchnattr)
    {
        config->ptchnattr = in->ptchnattr;
    }
    memcpy(&config->eis, in->ex_eis_para, sizeof(config->eis));
}

static void calib_type_set(emap_config_param *config)
{
    mi_eptz_chnattr_t *ptchnattr = config->ptchnattr;

    if (!ptchnattr || EMAP_NO_CALIB(config->calib_type))
    {
        config->calib_type = EMAP_CALIB_NONE;
        return;
    }
    if (*(int *)ptchnattr->pCalibPolyBinAddr <= 99 && ptchnattr->u32CalibPolyBinSize > 16140)
    {
        config->calib_type = EMAP_CALIB_ZOOM;
    }
    else
    {
        config->calib_type = EMAP_CALIB_NEW;
    }
}

static void runtime_para_set(mi_eptz_para *in, emap_para *para)
{
    para->deb_state = in->deb_state;
    para->rsc_region = in->rsc_region;
    memcpy(para->m33, in->m33, sizeof(para->m33));
    para->zl_param = in->zl_param;
    para->out_rot = in->out_rot;
    para->distort_intensity = in->distort_intensity;
}

static void para_set(mi_eptz_para *para, emap_para *out)
{
    mi_eptz_config_param *in = &para->tconfig_para;
    emap_config_param *config = &out->config;

    config->ldc_mode = in->ldc_mode;
    config->in_width = in->in_width;
    config->in_height = in->in_height;
    config->out_width = in->out_width;
    config->out_height = in->out_height;
    config->out_width_tile = in->out_width_tile;
    config->out_height_tile = in->out_height_tile;
    config->in_xc = in->in_xc;
    config->in_yc = in->in_yc;
    config->in_fisheye_radius = in->in_fisheye_radius;
    config->grid_size = in->grid_size;
    config->grid_size_h = in->grid_size_h;
    config->pan_min = in->pan_min;
    config->pan_max = in->pan_max;
    config->tilt_min = in->tilt_min;
    config->tilt_max = in->tilt_max;
    config->zoom_min = in->zoom_min;
    config->zoom_max = in->zoom_max;
    config->rotate_min = in->rotate_min;
    config->rotate_max = in->rotate_max;
    config->radius_min = in->radius_min;
    config->radius_max = in->radius_max;
    config->hw_mode = in->hw_mode;
    config->in_xc_offset = in->in_xc_offset;
    config->in_yc_offset = in->in_yc_offset;
    config->ldc_eis_split = in->ldc_eis_split;
    config->table_width = in->table_width;
    config->map_width = in->map_width;
    config->map_height = in->map_height;
    config->map_width_tile = in->map_width_tile;
    config->map_height_tile = in->map_height_tile;
    config->output_offset_x = 0;
    config->output_offset_y = 0;
    config->x_resize_ratio = 100;
    config->y_resize_ratio = 100;
    config->calib_type = in->calib_type;
    if (in->ptchnattr)
    {
        config->ptchnattr = in->ptchnattr;
    }
    config->crop_en = 0;
    config->table_mode = in->table_mode;
    config->screen_width = in->screen_width;
    config->screen_height = in->screen_height;
    config->out_x = in->out_x;
    config->out_y = in->out_y;
    config->pixel_size = in->pixel_size;
    config->in_width_stride = in->in_width;
    config->in_height_stride = in->in_height;
    config->out_width_final = in->out_width;
    config->out_height_final = in->out_height;
    config->map_ratio = in->map_ratio;
    memcpy(&config->eis, in->ex_eis_para, sizeof(config->eis));
    runtime_para_set(para, out);
}

int mi_eis_status_check(void *pdata, int is_handle)
{
    emap_data *data = pdata;
    mi_eptz_para *para = pdata;

    if (is_handle)
    {
        return data->para.config.ldc_mode != LDC_MODE_RSC || data->para.config.ldc_eis_split;
    }
    return para->tconfig_para.ldc_mode != LDC_MODE_RSC || para->tconfig_para.ldc_eis_split;
}

int mi_eis_get_buffer_info(mi_eptz_para *ptconfig_para)
{
    mi_eptz_config_param *out = &ptconfig_para->tconfig_para;
    emap_config_param config;
    int ret;

    config_simple_set(ptconfig_para, &config);
    calib_type_set(&config);
    ret = buffer_info_get(&config);
    out->out_width_tile = config.out_width_tile;
    out->out_height_tile = config.out_height_tile;
    out->map_width_tile = config.map_width_tile;
    out->map_height_tile = config.map_height_tile;
    out->calib_type = config.calib_type;
    return ret;
}

EPTZ_DEV_HANDLE mi_eis_runtime_init(void *pWorkingBuffer, int working_buf_len, mi_eptz_para *ptconfig_para)
{
    mi_eptz_config_param *out = &ptconfig_para->tconfig_para;
    emap_config_param *config;
    emap_data *data;
    emap_para para;

    memset(&para, 0, sizeof(para));
    para.config.size = sizeof(para.config);
    para.config.version = EMAP_VERSION;
    para_set(ptconfig_para, &para);
    data = runtime_init(pWorkingBuffer, working_buf_len, &para);
    if (data->error_state != MI_EPTZ_ERR_NONE)
    {
        return NULL;
    }
    config = &data->para.config;
    out->map_width = config->map_width;
    out->map_height = config->map_height;
    out->map_width_tile = config->map_width_tile;
    out->map_height_tile = config->map_height_tile;
    return data;
}

int mi_eis_runtime_bin_size(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para, int *pbin_size)
{
    emap_para para;

    memset(&para, 0, sizeof(para));
    para.view_index = ptconfig_para->view_index;
    runtime_para_set(ptconfig_para, &para);
    return runtime_bin_size(eptz_handle, &para, pbin_size);
}

int mi_eis_runtime_bin_gen(EPTZ_DEV_HANDLE eptz_handle, void **ppbin_buf, int *pbin_size)
{
    emap_data *data = eptz_handle;
    int deb_state = data->para.deb_state;
    emap_bin bin;
    int ret;

    ret = bin_get(data, &bin, ppbin_buf);
    if (ret == MI_EPTZ_ERR_NONE)
    {
        *pbin_size = emap_bin_size(data->split.ptile, data->split.tile_num, data->para.config.ldc_eis_split);
        if (deb_state & 2)
        {
            printf("[DEBUG] deb_state: %d\n", 1033);
        }
    }
    return ret;
}

static int map_gen(emap_data *data, emap_bin *bin, void **ppbin_buf, int *pbin_size)
{
    emap_split *split = &data->split;
    int deb_state = data->para.deb_state;
    int ret = MI_EPTZ_ERR_NONE;

    if (!data->bin_status)
    {
        data->bin_status = 1;
        ret = emap_rsc_map_gen(data);
        if (ret == MI_EPTZ_ERR_NONE)
        {
            if (deb_state & 2)
            {
                printf("[DEBUG] deb_state: %d\n", 1040);
            }
            ret = emap_split_process(split, data->mapx_Q15, data->mapy_Q15);
        }
        if (ret == MI_EPTZ_ERR_NONE)
        {
            *ppbin_buf = NULL;
            ret = emap_bin_gen(data, bin, ppbin_buf);
        }
        if (ret == MI_EPTZ_ERR_NONE)
        {
            if (deb_state & 2)
            {
                printf("[DEBUG] deb_state: %d\n", 1041);
            }
            *ppbin_buf = bin->pstheader;
            *pbin_size = emap_bin_size(split->ptile, bin->header->u32NumRuns, data->para.config.ldc_eis_split);
            data->bin_status = 2;
        }
    }
    if (ret == MI_EPTZ_ERR_NONE)
    {
        ret = time_log_show(data->ptime_log);
    }
    bin_status_show(data, deb_state);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        data->bin_status = 2;
    }
    return ret;
}

int mi_panini_runtime_map_gen(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para, void **ppbin_buf, int *pbin_size)
{
    emap_data *data = eptz_handle;
    int show = data->para.deb_state & 2;
    emap_bin bin;
    int ret;

    if (show)
    {
        printf("[DEBUG] deb_state: %d\n", 1034);
    }
    ret = runtime_parameter_set(data, (emap_para *)ptconfig_para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (show)
    {
        printf("[DEBUG] deb_state: %d\n", 1035);
    }
    ret = map_gen(data, &bin, ppbin_buf, pbin_size);
    if (ret == MI_EPTZ_ERR_NONE && show)
    {
        printf("[DEBUG] deb_state: %d\n", 1036);
    }
    return ret;
}

int mi_get_eis_map_boundary(EPTZ_DEV_HANDLE eptz_handle, boundary_info *ptboundary)
{
    emap_data *data = eptz_handle;
    int deb_state;
    unsigned int changed = 1;
    int distort_intensity;
    int ret;

    if (!ptboundary)
    {
        return MI_EPTZ_ERR_NOT_INIT;
    }
    deb_state = data->para.deb_state;
    distort_intensity = ptboundary->distort_intensity;
    if (distort_intensity < -1000 || distort_intensity > 1000)
    {
        distort_intensity = 0;
    }
    data->para.distort_intensity = distort_intensity;
    if (data->para.config.calib_type == EMAP_CALIB_ZOOM && data->undist_en == 1)
    {
        ret = emap_zoom_status(data, ptboundary, &changed);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            puts("zoom_lens_status_calculation error !!!");
            return ret;
        }
        if (changed)
        {
            ret = emap_undist_map(0, 0, 0, data, data->undist_mapx_Q15, data->undist_mapy_Q15);
        }
        else
        {
            ret = emap_distort_update(data);
            if (ret != MI_EPTZ_ERR_NONE)
            {
                return ret;
            }
        }
    }
    else
    {
        ret = emap_boundary_search(data, NULL);
    }
    ptboundary->max_x = data->boundary.max_x;
    ptboundary->max_y = data->boundary.max_y;
    ptboundary->min_x = data->boundary.min_x;
    ptboundary->min_y = data->boundary.min_y;
    ptboundary->map_w = data->boundary.map_w;
    ptboundary->map_h = data->boundary.map_h;
    ptboundary->outer2undist_w = data->boundary.outer2undist_w;
    ptboundary->outer2undist_h = data->boundary.outer2undist_h;
    ptboundary->intr_para.xc = data->para.config.in_xc;
    ptboundary->intr_para.yc = data->para.config.in_yc;
    if (data->world2cam_data.ldc_poly.focal == 0.0f)
    {
        ptboundary->intr_para.focal = data->para.config.eis.focal;
    }
    else
    {
        ptboundary->intr_para.focal = emap_focal(data);
    }
    if (deb_state & 16)
    {
        printf("[DEBUG] func: %s, map_w: %d\n", func_name, ptboundary->map_w);
        printf("[DEBUG] func: %s, map_h: %d\n", func_name, ptboundary->map_h);
        printf("[DEBUG] func: %s, min_x: %d\n", func_name, ptboundary->min_x);
        printf("[DEBUG] func: %s, min_y: %d\n", func_name, ptboundary->min_y);
        printf("[DEBUG] func: %s, max_x: %d\n", func_name, ptboundary->max_x);
        printf("[DEBUG] func: %s, max_y: %d\n", func_name, ptboundary->max_y);
        printf("[DEBUG] func: %s, outer2undist_w: %d\n", func_name, ptboundary->outer2undist_w);
        printf("[DEBUG] func: %s, outer2undist_h: %d\n", func_name, ptboundary->outer2undist_h);
        printf("[DEBUG] func: %s, xc: %d\n", func_name, ptboundary->intr_para.xc);
        printf("[DEBUG] func: %s, yc: %d\n", func_name, ptboundary->intr_para.yc);
        printf("[DEBUG] func: %s, focal: %d\n", func_name, ptboundary->intr_para.focal);
    }
    return ret;
}
