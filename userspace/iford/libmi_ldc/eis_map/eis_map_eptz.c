#include <stdio.h>
#include <string.h>
#include "eis_map.h"
#include "math-sll.h"

void emap_undist_calib_init(emap_config_param *config, emap_undist_calib *calib, emap_poly *poly)
{
    calib->calib_type = config->calib_type;
    memcpy(&calib->eis, &config->eis, sizeof(calib->eis));
    calib->crop_offset_x = config->crop_offset_x;
    calib->crop_offset_y = config->crop_offset_y;
    if (calib->eis.rotation == 1 || calib->eis.rotation == 4)
    {
        calib->in_width = config->in_height;
        calib->in_height = config->in_width;
        calib->map_width = config->map_height;
        calib->map_height = config->map_width;
    }
    else
    {
        calib->in_width = config->in_width;
        calib->in_height = config->in_height;
        calib->map_width = config->map_width;
        calib->map_height = config->map_height;
    }
    calib->rs_ratio_x_Q15 = FloatoQ15((float)calib->in_width / poly->src_img_width);
    calib->rs_ratio_y_Q15 = FloatoQ15((float)calib->in_height / poly->src_img_height);
    calib->poly_width = poly->src_img_width;
    calib->poly_height = poly->src_img_height;
    calib->xc = poly->src_img_xc;
    calib->yc = poly->src_img_yc;
    if (config->pixel_size)
    {
        calib->pixel_size = config->pixel_size / 100.0f;
    }
    else
    {
        calib->pixel_size = poly->rd180 * 1000.0f / poly->radius;
    }
    calib->poly.rd180_Q15 = FloatoQ15(poly->rd180 * 1000.0f / calib->pixel_size);
    calib->poly.ru180_Q15 = FloatoQ15(poly->ru180 * 1000.0f / calib->pixel_size);
    calib->grid_size = config->grid_size;
    calib->grid_size_h = config->grid_size_h;
    calib->map_ratio = 2;
    calib->undist_en = 1;
}

void emap_limit_set(emap_para *para, emap_data *data)
{
    int width = para->config.in_width;
    int height = para->config.in_height;
    int align_width = (para->config.grid_size - 1 + width) & -para->config.grid_size;
    int align_height = (para->config.grid_size_h - 1 + height) & -para->config.grid_size_h;

    data->split.x_last_Q15 = IntoQ15(align_width * (width - 3) / width);
    data->split.x_max_Q15 = IntoQ15(align_width);
    data->split.y_last_Q15 = IntoQ15(align_height * (height - 3) / height);
    data->split.y_max_Q15 = IntoQ15(align_height);
}

static int emap_scale_set(emap_data *data)
{
    float width = data->para.config.out_width;
    float height;

    if (width == 0.0f)
    {
        return EMAP_ERR_SCALE;
    }
    data->scale_x = data->para.config.out_width_final / width;
    data->inv_scale_x_Q15 = FloatoQ15(data->scale_x);
    data->inv_scale_x_Q15 = Q15_div(IntoQ15(1), FloatoQ15(data->scale_x));
    height = data->para.config.out_height;
    if (height == 0.0f)
    {
        return EMAP_ERR_SCALE;
    }
    data->scale_y = data->para.config.out_height_final / height;
    data->inv_scale_y_Q15 = FloatoQ15(data->scale_y);
    data->inv_scale_y_Q15 = Q15_div(IntoQ15(1), FloatoQ15(data->scale_y));
    return MI_EPTZ_ERR_NONE;
}

void emap_state_show(emap_data *data, int state)
{
    if (data->para.deb_state & 2)
    {
        printf("[DEBUG] deb_state: %d\n", state);
    }
}

static int emap_clamp(int value, int min, int max)
{
    value = value < max ? value : max;
    return value > min ? value : min;
}

static int emap_calib_init(emap_data *data, emap_para *para)
{
    emap_config_param *config = &data->para.config;
    emap_world2cam *w2c = &data->world2cam_data;
    int ret;

    emap_state_show(data, 1026);
    emap_state_show(data, 1027);
    if (config->calib_type == EMAP_CALIB_ZOOM && config->ldc_mode != LDC_MODE_1R && config->ldc_mode != LDC_MODE_RSC)
    {
        return MI_EPTZ_ERR_ZOOM_LENS_INIT;
    }
    w2c->fc = data->para.fc;
    w2c->ldc_poly.ptchnattr = para->config.ptchnattr;
    ret = emap_world2cam_init(w2c, data->pfile_path, para->config.in_xc, para->config.in_yc, para->config.in_fisheye_radius,
                              para->config.in_xc_offset, para->config.in_yc_offset, config->calib_type);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (config->ldc_mode == LDC_MODE_PERSPECTIVE || (config->ldc_mode == LDC_MODE_RSC && !EMAP_NO_CALIB(config->calib_type)))
    {
        data->undist_en = 1;
    }
    return MI_EPTZ_ERR_NONE;
}

static int emap_pixel_size_set(emap_data *data, emap_para *para)
{
    emap_config_param *config = &data->para.config;
    emap_world2cam *w2c = &data->world2cam_data;
    emap_poly *poly;
    int num;
    int i;

    if (para->config.pixel_size > 0)
    {
        w2c->pixel_size = para->config.pixel_size / 100.0f;
        if (!EMAP_PIXEL_SIZE_VALID(w2c->pixel_size))
        {
            return MI_EPTZ_ERR_PIXEL_SIZE;
        }
    }
    else
    {
        if ((config->ldc_mode == LDC_MODE_RSC && data->undist_en == 1) || (config->ldc_mode == LDC_MODE_1R && config->calib_type == EMAP_CALIB_ZOOM))
        {
            puts("[WARNING] Without sensor pixel size... ");
            puts("[WARNING] If want to get more precise effect, please enter sensor pixel size !!!");
        }
        poly = config->calib_type == EMAP_CALIB_ZOOM ? w2c->ppoly[0] : &w2c->ldc_poly;
        w2c->pixel_size = poly->rd180 * 1000.0f / poly->radius;
    }
    if (config->calib_type == EMAP_CALIB_ZOOM)
    {
        if (!config->ptchnattr || w2c->poly_num <= 0)
        {
            return MI_EPTZ_ERR_NONE;
        }
        num = w2c->poly_num;
        poly = w2c->ppoly[0];
    }
    else
    {
        num = 1;
        poly = &w2c->ldc_poly;
    }
    for (i = 0; i < num; i++)
    {
        if (EMAP_PIXEL_SIZE_VALID(w2c->pixel_size))
        {
            poly[i].rd180_Q15 = FloatoQ15(poly[i].rd180 * 1000.0f / w2c->pixel_size);
            poly[i].ru180_Q15 = FloatoQ15(poly[i].ru180 * 1000.0f / w2c->pixel_size);
        }
        else
        {
            poly[i].rd180_Q15 = poly[i].radius_Q15;
        }
    }
    return MI_EPTZ_ERR_NONE;
}

static void emap_calib_image_set(emap_data *data, emap_para *para)
{
    emap_config_param *config = &data->para.config;
    emap_world2cam *w2c = &data->world2cam_data;
    emap_calib_image *calib_img = &data->calib_img;
    emap_cal *cal = &w2c->cal;
    int in_width = para->config.in_width;
    int in_height = para->config.in_height;
    float ratio_x = para->config.x_resize_ratio / 100.0f;
    float ratio_y = para->config.y_resize_ratio / 100.0f;
    float width;
    float height;

    data->src_img.reserved[2] = para->config.in_width_stride;
    data->src_img.reserved[3] = para->config.in_height_stride;
    data->src_img.width = in_width;
    data->src_img.height = in_height;
    data->src_img.xc = in_width / 2;
    data->src_img.yc = in_height / 2;
    data->src_img.x_start = 0;
    data->src_img.y_start = 0;
    if (config->calib_type == EMAP_CALIB_FTHETA)
    {
        calib_img->width = in_width;
        calib_img->height = in_height;
    }
    else
    {
        if (config->calib_type == EMAP_CALIB_ZOOM && (config->ldc_mode == LDC_MODE_1R || (config->ldc_mode == LDC_MODE_RSC && data->undist_en == 1)))
        {
            memcpy(&w2c->ldc_poly, w2c->ppoly[0], sizeof(w2c->ldc_poly));
        }
        calib_img->width = w2c->ldc_poly.src_img_width;
        calib_img->height = w2c->ldc_poly.src_img_height;
        if (!calib_img->width || !calib_img->height)
        {
            ratio_x = 1.0f;
            ratio_y = 1.0f;
        }
        else
        {
            width = data->src_img.width;
            height = data->src_img.height;
            if (data->transpose == 1)
            {
                width = data->src_img.height;
                height = data->src_img.width;
            }
            ratio_x = ratio_x * (width / calib_img->width);
            ratio_y = ratio_y * (height / calib_img->height);
        }
    }
    if (config->ldc_mode == LDC_MODE_PERSPECTIVE && data->undist_en == 1)
    {
        calib_img->rs_ratio_x_Q15 = FloatoQ15((float)in_width / cal->width);
        calib_img->rs_ratio_y_Q15 = FloatoQ15((float)in_height / cal->height);
    }
    else
    {
        if (config->ldc_mode != LDC_MODE_RSC && config->calib_type == EMAP_CALIB_CAL)
        {
            ratio_x = (float)data->src_img.width / cal->width;
            ratio_y = (float)data->src_img.height / cal->height;
            cal->center_x_Q15 = Q15_mul(cal->center_x_Q15, FloatoQ15(ratio_x));
            cal->center_y_Q15 = Q15_mul(cal->center_y_Q15, FloatoQ15(ratio_y));
            cal->focal_x_Q15 = Q15_mul(cal->focal_x_Q15, FloatoQ15(ratio_x));
            cal->focal_y_Q15 = Q15_mul(cal->focal_y_Q15, FloatoQ15(ratio_y));
        }
        w2c->offset_x_Q15 = 0;
        w2c->offset_y_Q15 = 0;
        if (config->crop_width && config->crop_height)
        {
            ratio_x = (float)config->crop_width / calib_img->width;
            ratio_y = (float)config->crop_height / calib_img->height;
            w2c->offset_x_Q15 = IntoQ15(config->crop_offset_x);
            w2c->offset_y_Q15 = IntoQ15(config->crop_offset_y);
        }
        if (data->transpose == 1)
        {
            w2c->rs_ratio_x_Q15 = FloatoQ15(ratio_y);
            w2c->rs_ratio_y_Q15 = FloatoQ15(ratio_x);
        }
        else
        {
            w2c->rs_ratio_x_Q15 = FloatoQ15(ratio_x);
            w2c->rs_ratio_y_Q15 = FloatoQ15(ratio_y);
        }
        calib_img->rs_ratio_x_Q15 = FloatoQ15(ratio_x);
        calib_img->rs_ratio_y_Q15 = FloatoQ15(ratio_y);
    }
    calib_img->xc = w2c->ldc_poly.src_img_xc;
    calib_img->yc = w2c->ldc_poly.src_img_yc;
}

int emap_init(emap_data *data, emap_para *para)
{
    emap_config_param *config = &para->config;
    int distort_intensity;
    int need_calib;
    int ret;

    data->bin_status = 2;
    if (data->para.deb_state & 4096)
    {
        printf("[DEBUG] bin_state: %d\n", data->bin_status);
    }
    emap_deb_msg_init(para->deb_state, data);
    config->table_mode = emap_table_mode(config->table_mode, config->grid_size);
    emap_state_show(data, 1025);
    emap_file_path_init(data->pfile_path, para);
    distort_intensity = para->distort_intensity;
    data->project_mode = 1;
    para->pan = emap_clamp(para->pan, config->pan_min, config->pan_max);
    para->tilt = emap_clamp(para->tilt, config->tilt_min, config->tilt_max);
    para->rotate = emap_clamp(para->rotate, config->rotate_min, config->rotate_max);
    para->zoom = para->zoom < config->zoom_max ? para->zoom : config->zoom_max;
    para->zoom = para->zoom > config->zoom_min ? para->zoom : config->zoom_min;
    para->out_rot = para->out_rot < 360 ? para->out_rot : 360;
    para->r_inside = config->radius_min;
    para->r_outside = config->radius_max;
    data->para.pan = para->pan;
    data->para.tilt = para->tilt;
    data->para.rotate = para->rotate;
    data->para.zoom = para->zoom / 100.0f;
    data->para.pi = 3.14159274f;
    data->para.fc = 1.0f;
    data->para.fov = 2.09439516f;
    data->para.r_inside = para->r_inside;
    data->para.r_outside = para->r_outside;
    data->para.distort_intensity = distort_intensity;
    memcpy(&data->para.config, config, sizeof(data->para.config));
    data->para.fov_out = config->fov_out_1p ? config->fov_out_1p : 180;
    switch (data->para.config.ldc_mode)
    {
    case LDC_MODE_RSC:
        need_calib = data->para.config.ptchnattr != NULL;
        break;
    case LDC_MODE_PERSPECTIVE:
        need_calib = data->para.config.calib_type == EMAP_CALIB_CAL;
        break;
    case LDC_MODE_MAP2BIN:
    case LDC_MODE_ST_STITCH:
        need_calib = 0;
        break;
    default:
        need_calib = 1;
        break;
    }
    if (need_calib)
    {
        ret = emap_calib_init(data, para);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
    }
    ret = emap_pixel_size_set(data, para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = emap_rotation_status(data, config->eis.rotation);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    emap_calib_image_set(data, para);
    ret = emap_scale_set(data);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (data->para.config.eis.scale_w && data->para.config.eis.scale_h)
    {
        data->scale_en = 1;
    }
    emap_state_show(data, 1028);
    ret = emap_rsc_out_init(data, para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    emap_state_show(data, 1029);
    emap_split_init(&data->split, data);
    emap_state_show(data, 1030);
    return time_log_init(data->ptime_log);
}

static void emap_point_normalize(float x, float y, float scale, pointQ15 *m_Q15)
{
    m_Q15->x = FloatoQ15(x * scale);
    m_Q15->y = FloatoQ15(y * scale);
    m_Q15->z = IntoQ15(-1);
}

int emap_zoom_status(emap_data *data, boundary_info *boundary, unsigned int *changed)
{
    float fov_h = boundary->zl_data.fov_h;
    float fov_v = boundary->zl_data.fov_v;

    data->para.zl_param.fov_h = fov_h;
    data->para.zl_param.fov_v = fov_v;
    if (fov_h == 0.0f || fov_v == 0.0f)
    {
        puts("zoom_lens_status_calculation : error !!!");
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    *changed = fov_h != data->world2cam_data.fov_h || fov_v != data->world2cam_data.fov_v;
    data->world2cam_data.fov_h = fov_h;
    data->world2cam_data.fov_v = fov_v;
    return MI_EPTZ_ERR_NONE;
}

static int emap_zoom_step_find(float focal, int *step_l, int *step_h, int num, emap_poly **ppoly)
{
    float first = ppoly[0]->focal;
    float last = ppoly[num - 1]->focal;
    float min = first - (ppoly[(num < 2 ? num : 2) - 1]->focal - first);
    float max = last + (last - ppoly[(num > 2 ? num : 2) - 2]->focal);
    int i;

    min = min > 0.0f ? min : 0.0f;
    for (i = 0; i < num; i++)
    {
        if (ppoly[i]->focal < focal && focal < ppoly[i + 1]->focal)
        {
            *step_l = i;
            *step_h = i + 1;
            return 0;
        }
        if (focal == ppoly[i]->focal)
        {
            *step_l = i;
            *step_h = i;
            return 0;
        }
        if (focal == ppoly[i + 1]->focal)
        {
            *step_l = i + 1;
            *step_h = i + 1;
            return 0;
        }
        if (focal < first && focal > min)
        {
            *step_l = 0;
            *step_h = 0;
            return 0;
        }
        if (focal > last && focal < max)
        {
            *step_l = num - 1;
            *step_h = num - 1;
            return 0;
        }
    }
    return 1;
}

static void emap_center_mirror(int len, Q15 *in, Q15 *out)
{
    *out = Q15_sub(IntoQ15(len), *in);
}

static void emap_center_rotate(emap_data *data, pointQ15 *in, pointQ15 *out)
{
    static const float angle_table[4] = {90.0f, 180.0f, 0.0f, 270.0f};
    int rotation = data->rotation;
    Q15 xc_Q15 = IntoQ15(data->world2cam_data.ldc_poly.src_img_width >> 1);
    Q15 yc_Q15 = IntoQ15(data->world2cam_data.ldc_poly.src_img_height >> 1);
    float angle = 0.0f;
    Q15 cos_Q15;
    Q15 sin_Q15;
    Q15 x_Q15;
    Q15 y_Q15;
    Q15 rot_x_Q15;
    Q15 rot_y_Q15;

    if (rotation >= 1 && rotation <= 4)
    {
        angle = angle_table[rotation - 1];
    }
    angle = angle * data->para.pi / 180.0f;
    cos_Q15 = FloatoQ15(cosine_sll(angle));
    sin_Q15 = FloatoQ15(sine_sll(angle));
    x_Q15 = Q15_sub(in->x, xc_Q15);
    y_Q15 = Q15_sub(in->y, yc_Q15);
    rot_x_Q15 = Q15_sub(Q15_mul(x_Q15, cos_Q15), Q15_mul(y_Q15, sin_Q15));
    rot_y_Q15 = Q15_add(Q15_mul(x_Q15, sin_Q15), Q15_mul(y_Q15, cos_Q15));
    if (rotation == 1 || rotation == 4)
    {
        out->x = Q15_add(rot_x_Q15, yc_Q15);
        out->y = Q15_add(rot_y_Q15, xc_Q15);
    }
    else
    {
        out->x = Q15_add(rot_x_Q15, xc_Q15);
        out->y = Q15_add(rot_y_Q15, yc_Q15);
    }
}

static void emap_center_status(emap_data *data, pointQ15 *in, pointQ15 *out)
{
    if (data->flip == 1)
    {
        emap_center_mirror(data->world2cam_data.ldc_poly.src_img_height, &in->y, &out->y);
        out->x = in->x;
        in->y = out->y;
    }
    if (data->mirror == 1)
    {
        emap_center_mirror(data->world2cam_data.ldc_poly.src_img_width, &in->x, &out->x);
        out->y = in->y;
        in->x = out->x;
    }
    if (data->rotation)
    {
        emap_center_rotate(data, in, out);
    }
}

static int emap_zoom_step_set(emap_data *data, emap_zoom_step *step)
{
    emap_world2cam *w2c = &data->world2cam_data;
    float fov_h = data->para.zl_param.fov_h;
    float fov_v = data->para.zl_param.fov_v;
    emap_poly *poly_l;
    emap_poly *poly_h;
    float focal_h;
    float focal_v;
    float focal;
    float inv_l;
    float inv_h;
    float ratio_l;
    float ratio_h;
    int step_l;
    int step_h;

    if (fov_h == 0.0f || fov_v == 0.0f)
    {
        puts("ERROR: Fov data error !!!");
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    focal_h = (w2c->ldc_poly.src_img_width >> 1) / tan_sll(fov_h * 0.5f * (double)data->para.pi / 180.0);
    focal_v = (w2c->ldc_poly.src_img_height >> 1) / tan_sll(fov_v * 0.5f * (double)data->para.pi / 180.0);
    focal = (focal_h < focal_v ? focal_h : focal_v) * w2c->pixel_size / 1000.0f;
    if (emap_zoom_step_find(focal, &step_l, &step_h, w2c->poly_num, w2c->ppoly) != 0)
    {
        puts("ERROR: Lens spec data error !!!");
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    poly_l = w2c->ppoly[step_l];
    poly_h = w2c->ppoly[step_h];
    if (step_l == step_h)
    {
        ratio_l = 0.5f;
        ratio_h = 0.5f;
    }
    else
    {
        inv_l = 1.0f / poly_l->focal;
        inv_h = 1.0f / poly_h->focal;
        ratio_h = (inv_l - 1.0f / focal) / (inv_l - inv_h);
        ratio_l = (1.0f / focal - inv_h) / (inv_l - inv_h);
    }
    step->inv_ru180 = ratio_h * poly_h->inv_ru180 + ratio_l * poly_l->inv_ru180;
    step->ratio_l_Q15 = FloatoQ15(ratio_l);
    step->ratio_h_Q15 = FloatoQ15(ratio_h);
    step->rd180_Q15 = FloatoQ15((ratio_h * poly_h->rd180 + ratio_l * poly_l->rd180) * 1000.0f / w2c->pixel_size);
    step->focal = focal;
    step->step_l = step_l;
    step->step_h = step_h;
    w2c->ldc_poly.focal = focal;
    return MI_EPTZ_ERR_NONE;
}

/* One quarter is calculated, the others are mirrored from it */
int emap_table_mode(int table_mode, int grid_size)
{
    if (!table_mode)
    {
        return 0;
    }
    switch (grid_size)
    {
    case 1:
        return 1;
    case 2:
        return 2;
    case 4:
        return 3;
    case 8:
        return 4;
    case 16:
        return 5;
    case 32:
        return 6;
    case 64:
        return 7;
    default:
        return 0;
    }
}

int emap_undist_map(int pan, int tilt, int rotate, emap_data *data, Q15 *mapx, Q15 *mapy)
{
    emap_config_param *config = &data->para.config;
    emap_world2cam *w2c = &data->world2cam_data;
    int tile_size = data->out_tile.tile_size;
    int tile_size_h = data->out_tile.tile_size_h;
    int width = data->undist_width;
    int height = data->undist_height;
    int width_tile = data->undist_width_tile;
    int height_tile = data->undist_height_tile;
    int half_width = width_tile >> 1;
    int half_height = height_tile >> 1;
    int x_center = data->undist_xc;
    int y_center = data->undist_yc;
    float scale_x = 1.0f;
    float scale_y = 1.0f;
    float pixel_size = w2c->pixel_size;
    float scale = 0.0f;
    pointQ15 center_Q15;
    pointQ15 xy_center_Q15 = {0};
    pointQ15 m_Q15;
    pointQ15 xy_Q15;
    emap_zoom_step step;
    float x;
    float y;
    int center;
    int row;
    int src;
    int mid;
    int offset;
    int index;
    int ret;
    int i;
    int j;

    (void)pan;
    (void)tilt;
    (void)rotate;
    if (config->ldc_mode != LDC_MODE_RSC)
    {
        scale_x = data->scale_x;
        scale_y = data->scale_y;
    }
    center_Q15.x = IntoQ15(data->calib_img.xc);
    center_Q15.y = IntoQ15(data->calib_img.yc);
    if (config->calib_type == EMAP_CALIB_ZOOM)
    {
        ret = emap_zoom_step_set(data, &step);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
    }
    else if (config->calib_type == EMAP_CALIB_CAL)
    {
        scale = 1.0f / Q15toFloat(w2c->cal.focal_x_Q15);
    }
    else if (EMAP_PIXEL_SIZE_VALID(pixel_size))
    {
        scale = pixel_size / (w2c->ldc_poly.focal * 1000.0f);
    }
    else
    {
        scale = 1.0f / tan_sll(data->para.fov * 0.5f);
        scale = 1.0f / ((int)((unsigned int)data->calib_img.width >> 1) * scale);
    }
    if (config->ldc_mode == LDC_MODE_RSC && config->calib_type == EMAP_CALIB_ZOOM)
    {
        emap_boundary_search(data, &step);
    }
    if (config->eis.rotation)
    {
        emap_center_status(data, &center_Q15, &xy_center_Q15);
    }
    else
    {
        xy_center_Q15 = center_Q15;
    }
    center = width_tile & 1 ? half_width : half_width - 1;
    for (i = 0; i <= half_height; i++)
    {
        row = i * width_tile;
        y = ((i * tile_size_h < height ? i * tile_size_h : height) - (float)y_center) * scale_y;
        offset = width_tile & 1 ? 2 : 3;
        for (j = 0; j < width_tile; j++)
        {
            index = row + j;
            if (j <= half_width)
            {
                x = ((j * tile_size < width ? j * tile_size : width) - (float)x_center) * scale_x;
                if (config->calib_type == EMAP_CALIB_ZOOM)
                {
                    emap_point_normalize(x, y, pixel_size / 1000.0f, &m_Q15);
                    emap_zoom_world2cam_table(w2c, xy_center_Q15.x, xy_center_Q15.y, &m_Q15, 1.0f, &xy_Q15, step);
                }
                else
                {
                    emap_point_normalize(x, y, scale, &m_Q15);
                    emap_world2cam_table(w2c, xy_center_Q15.x, xy_center_Q15.y, &m_Q15, &xy_Q15, config->calib_type);
                }
                mapx[index] = xy_Q15.x;
                mapy[index] = xy_Q15.y;
            }
            else
            {
                mapx[index] = mapx[row + center] - mapx[index - offset] + mapx[row + half_width];
                mapy[index] = mapy[index - offset];
                offset += 2;
            }
        }
    }
    mid = (height_tile & 1 ? half_height : half_height - 1) * width_tile;
    offset = height_tile & 1 ? 2 : 3;
    for (i = half_height + 1; i < height_tile; i++)
    {
        row = i * width_tile;
        src = row - offset * width_tile;
        for (j = 0; j < width_tile; j++)
        {
            mapx[row + j] = mapx[src + j];
            mapy[row + j] = mapy[mid + j] - mapy[src + j] + mapy[half_height * width_tile + j];
        }
        offset += 2;
    }
    return MI_EPTZ_ERR_NONE;
}
