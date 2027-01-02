#include "eis_map.h"
#include "math-sll.h"

struct _emap_size
{
    float x;
    float y;
};

typedef struct _emap_size emap_size;

static int emap_round(float value)
{
    return value < 0.0f ? (int)(value - 0.5) : (int)(value + 0.5);
}

static emap_size emap_sphere_distort(emap_point *point, emap_point *distort, int inverse)
{
    emap_size out;
    float intensity = distort->x;
    float r;
    float scale;

    if (!inverse)
    {
        intensity = -intensity;
    }
    r = sqrt_sll(point->x * point->x + point->y * point->y);
    r = r * point->z;
    scale = r * r * intensity + 1.0f;
    out.x = point->x * scale;
    out.y = point->y * scale;
    return out;
}

void emap_sphere_parameters(emap_data *data, emap_sphere *sphere)
{
    float scale_x = data->scale_x;
    float scale_y = data->scale_y;

    sphere->scale_x = scale_x;
    sphere->scale_y = scale_y;
    sphere->x_offset = emap_round(data->out_table.xc * scale_x);
    sphere->y_offset = emap_round(data->out_table.yc * scale_y);
    sphere->inv_focal = 1.0f / emap_focal(data);
}

int emap_sphere_out_size(emap_data *data, boundary_info *boundary)
{
    emap_point distort = {0.0f, 0.0f, 0.0f};
    emap_point point;
    emap_size out;
    float width;
    float height;
    int focal;

    distort.x = data->para.distort_intensity / 100.0f;
    focal = emap_focal(data);
    if (!focal)
    {
        return EMAP_ERR_DISTORT_FOCAL;
    }
    point.x = data->para.config.out_width >> 1;
    point.y = data->para.config.out_height >> 1;
    point.z = 1.0f / focal;
    out = emap_sphere_distort(&point, &distort, 1);
    width = out.x + out.x;
    height = out.y + out.y;
    boundary->outer2undist_w = width >= 0.0f ? (int)(width + 0.5) : (int)(width - 0.5);
    boundary->outer2undist_h = height >= 0.0f ? (int)(height + 0.5) : (int)(height - 0.5);
    return MI_EPTZ_ERR_NONE;
}

void emap_sphere_projection(float distort, float *x, float *y, float *inv_focal)
{
    emap_point intensity = {0.0f, 0.0f, 0.0f};
    emap_point point;
    emap_size out;

    if (distort == 0.0f)
    {
        return;
    }
    intensity.x = distort;
    point.x = *x;
    point.y = *y;
    point.z = *inv_focal;
    out = emap_sphere_distort(&point, &intensity, 1);
    *x = out.x;
    *y = out.y;
}
