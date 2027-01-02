#include <string.h>

#include "vg_internal.h"

#define WINDOW_MARGIN   30
#define WINDOW_ALIGN    16
#define DIRECTION_SHIFT 10

static int min(int a, int b)
{
    return a < b ? a : b;
}

static int max(int a, int b)
{
    return a > b ? a : b;
}

static MI_VG_Point_t point(int x, int y)
{
    MI_VG_Point_t p = {x, y};

    return p;
}

static int shift_back(int value)
{
    return max(value, DIRECTION_SHIFT) - DIRECTION_SHIFT;
}

int vg_region_is_ordered(const MI_VgSet_t *user)
{
    return user->first_p.x < user->second_p.x && user->first_p.y < user->fourth_p.y
           && user->second_p.y < user->third_p.y && user->fourth_p.x < user->third_p.x;
}

int IvaVG_RegionInfoCheck(MI_VgSet_t *user)
{
    const MI_VG_Point_t corner[4] = {user->first_p, user->second_p, user->third_p, user->fourth_p};
    MI_VG_Point_t       outside[4], inside[4];
    int                 i;

    user->line_number = 4;
    if (!vg_region_is_ordered(user))
        return MI_VG_RET_INVALID_REGION_COORDINATE;

    for (i = 0; i < 4; i++)
    {
        user->fp[i] = corner[i];
        user->sp[i] = corner[(i + 1) % 4];
    }
    if (user->region_direction > VG_REGION_CROSS)
        return 0;

    outside[0] = point(corner[0].x, shift_back(corner[0].y));
    inside[0]  = point(corner[0].x, corner[0].y + DIRECTION_SHIFT);
    outside[1] = point(corner[1].x + DIRECTION_SHIFT, corner[1].y);
    inside[1]  = point(shift_back(corner[1].x), corner[1].y);
    outside[2] = point(corner[2].x, corner[2].y + DIRECTION_SHIFT);
    inside[2]  = point(corner[2].x, shift_back(corner[2].y));
    outside[3] = point(shift_back(corner[3].x), corner[3].y);
    inside[3]  = point(corner[3].x + DIRECTION_SHIFT, corner[3].y);

    for (i = 0; i < 4; i++)
    {
        switch (user->region_direction)
        {
            case VG_REGION_ENTER:
                user->fdp[i] = outside[i];
                user->sdp[i] = inside[i];
                break;
            case VG_REGION_LEAVING:
                user->fdp[i] = inside[i];
                user->sdp[i] = outside[i];
                break;
            default:
                user->fdp[i] = corner[i];
                user->sdp[i] = corner[i];
                break;
        }
    }
    return 0;
}

void vg_window_size(const struct vg_window *window, int *width, int *height)
{
    *width  = window->x1 - window->x0 + 1;
    *height = window->y1 - window->y0 + 1;
}

static float min_object_percent(MI_VgSet_t *user)
{
    static const float percent[] = {30.0f, 10.0f, 5.0f, 1.0f, 0.5f};

    if (user->object_size_thd > 0.0f && user->object_size_thd < 1.0f)
        user->object_size_thd = VG_SENSITIVELY_MAX;
    return percent[(int)user->object_size_thd];
}

static int in_picture(MI_VG_Point_t p, const struct vg_object *vg)
{
    return p.x >= 0 && p.x < vg->width && p.y >= 0 && p.y < vg->height;
}

static int check_line(const struct vg_object *vg, int index, const struct vg_line *line)
{
    if (line->first.x < 0 || line->first.x >= vg->width || line->second.x < 0 || line->second.x >= vg->width)
    {
        ALGO_MSG("The %d line : first x point = %d and second x point = %d ", index, line->first.x, line->second.x);
        return VG_ERR_LINE;
    }
    if (line->first.y < 0 || line->first.y >= vg->height || line->second.y < 0 || line->second.y >= vg->height)
    {
        ALGO_MSG("The %d line : first y point = %d and second y point = %d ", index, line->first.y, line->second.y);
        return VG_ERR_LINE;
    }
    if (vg->function_state != VG_VIRTUAL_GATE)
        return 0;
    if (!in_picture(line->first_dir, vg))
    {
        ALGO_MSG("The %d line : first direction point = (%d , %d) ", index, line->first_dir.x, line->first_dir.y);
        return VG_ERR_DIRECTION;
    }
    if (!in_picture(line->second_dir, vg))
    {
        ALGO_MSG("The %d line : second direction point = (%d , %d) ", index, line->second_dir.x, line->second_dir.y);
        return VG_ERR_DIRECTION;
    }
    return 0;
}

static void set_window(const struct vg_object *vg, struct vg_gate *gate)
{
    const struct vg_line *line   = &gate->line;
    struct vg_window *    window = &gate->window;
    int                   width, aligned;

    window->x0 = max(min(line->first.x, line->second.x) - WINDOW_MARGIN, 0);
    window->y0 = max(min(line->first.y, line->second.y) - WINDOW_MARGIN, 0);
    window->x1 = min(max(line->first.x, line->second.x) + WINDOW_MARGIN, vg->width - 1);
    window->y1 = min(max(line->first.y, line->second.y) + WINDOW_MARGIN, vg->height - 1);

    width   = window->x1 - window->x0 + 1;
    aligned = (width + WINDOW_ALIGN - 1) / WINDOW_ALIGN * WINDOW_ALIGN;
    if (window->x0 + aligned > vg->width)
        aligned = width / WINDOW_ALIGN * WINDOW_ALIGN;
    window->x1 = window->x0 + aligned - 1;
}

static void set_gate_size(struct vg_gate *gate, float min_percent)
{
    vg_window_size(&gate->window, &gate->width, &gate->height);
    gate->size       = gate->width * gate->height;
    gate->inner_size = gate->width > 4 && gate->height > 4 ? (gate->width - 4) * (gate->height - 4) : 0;
    gate->min_pixels = (int)(gate->inner_size * (min_percent / 100.0));
}

static struct vg_cross_params cross_params(const struct vg_object *vg, const MI_VgSet_t *user)
{
    struct vg_cross_params params;

    memset(&params, 0, sizeof(params));
    params.function_state = user->function_state;
    params.distance       = vg->distance;
    params.margin         = vg->box_margin;
    memcpy(params.first, user->fp, sizeof(params.first));
    memcpy(params.second, user->sp, sizeof(params.second));
    memcpy(params.first_dir, user->fdp, sizeof(params.first_dir));
    memcpy(params.second_dir, user->sdp, sizeof(params.second_dir));
    return params;
}

static int read_params(struct vg_object *vg, int width, int height, MI_VgSet_t *user)
{
    vg->function_state = user->function_state;
    if (vg->function_state != VG_VIRTUAL_GATE && vg->function_state != VG_REGION_INVASION)
    {
        ALGO_ERR("Function status error : VG_VIRTUAL_GATE or VG_REGION_INVASION");
        return VG_ERR_FUNCTION_STATE;
    }
    vg->width  = (int16_t)width;
    vg->height = (int16_t)height;
    if (vg->width <= 0 || vg->height <= 0)
        return VG_ERR_SOURCE;
    if ((int)user->object_size_thd < VG_SENSITIVELY_MIN || (int)user->object_size_thd > VG_SENSITIVELY_MAX)
    {
        ALGO_ERR("object_size_thd parameter error : 0 ~ 4");
        return VG_ERR_OBJECT_THD;
    }
    vg->min_percent = min_object_percent(user);
    vg->line_number = user->line_number;
    vg->indoor      = user->indoor;
    if (vg->line_number < 1 || vg->line_number > VG_LINES)
    {
        ALGO_ERR("Line number error : 1 ~ 4");
        return VG_ERR_LINE_NUMBER;
    }
    if (vg->indoor > 1)
    {
        ALGO_ERR("Indoor parameter error : 0 or 1");
        return VG_ERR_ENVIRONMENT;
    }
    if (vg->function_state == VG_REGION_INVASION)
    {
        if (user->region_direction > VG_REGION_CROSS)
        {
            ALGO_ERR("Region direction error, please enter VG_REGION_ENTER, VG_REGION_LEAVING or VG_REGION_CROSS");
            return VG_ERR_REGION_DIR;
        }
        if (!vg_region_is_ordered(user))
            return VG_ERR_REGION;
    }
    vg->box_margin = vg->indoor ? 20 : 5;
    vg->distance   = vg->indoor ? 50 : 25;
    return 0;
}

int IvaVG_SetParams(struct vg_object *vg, int width, int height, MI_VgSet_t *user)
{
    int i, ret;

    vg->error = read_params(vg, width, height, user);
    if (vg->error)
        return vg->error;

    vg->background->width  = vg->width;
    vg->background->height = vg->height;
    vg->background->count  = vg->line_number;
    for (i = 0; i < vg->line_number; i++)
    {
        struct vg_gate *gate = &vg->gate[i];

        gate->line.first      = user->fp[i];
        gate->line.second     = user->sp[i];
        gate->line.first_dir  = user->fdp[i];
        gate->line.second_dir = user->sdp[i];
        vg->error             = check_line(vg, i, &gate->line);
        if (vg->error)
            return vg->error;
        set_window(vg, gate);
        set_gate_size(gate, vg->min_percent);
        vg_background_set_window(vg->background, i, &gate->window);
    }

    ret = vg_cross_setparams(vg->cross, width, height, user->line_number, cross_params(vg, user));
    if (ret)
        return ret == VG_ERR_CROSS_COUNT ? VG_ERR_LINE_NUMBER : VG_ERR_LINE;

    ALGO_MSG("Input VG Parameters - W = %d ; H = %d ; Function_State = %d ; Sensitivity = %d ; Object_Size = %f ; "
             "Line_Number = %d ; Indoor = %d ; Invasion_Direction = %d",
             vg->width, vg->height, vg->function_state, (int)user->object_size_thd, vg->min_percent, vg->line_number,
             vg->indoor, user->region_direction);
    return 0;
}
