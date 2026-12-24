#include <string.h>

#include "vg_internal.h"

#define BORDER          30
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

static int between(int value, int a, int b)
{
    return min(a, b) <= value && value <= max(a, b);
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

int IvaVG_RegionInfoCheck(MI_VgSet_t *user)
{
    const MI_VG_Point_t corner[4] = {user->first_p, user->second_p, user->third_p, user->fourth_p};
    MI_VG_Point_t       outside[4], inside[4];
    int                 i;

    user->line_number = 4;
    if (corner[1].x <= corner[0].x || corner[3].y <= corner[0].y || corner[2].y <= corner[1].y
        || corner[2].x <= corner[3].x)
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

static int edges_cross(MI_VG_Point_t a1, MI_VG_Point_t a2, MI_VG_Point_t b1, MI_VG_Point_t b2)
{
    int adx = a1.x - a2.x, ady = a1.y - a2.y;
    int bdx = b1.x - b2.x, bdy = b1.y - b2.y;
    int det = bdx * ady - bdy * adx;
    int ac, bc, x, y;

    if (!det)
        return 0;
    ac = ady * a1.x - adx * a1.y;
    bc = bdy * b1.x - bdx * b1.y;
    x  = (ac * bdx - bc * adx) / det;
    y  = (ac * bdy - bc * ady) / det;
    if (!between(y, a1.y, a2.y) || !between(y, b1.y, b2.y))
        return 0;
    return (a1.x <= x && x <= a2.x && b1.x <= x && x <= b2.x) || (a2.x <= x && x <= a1.x && b2.x <= x && x <= b1.x);
}

static int polygon_crosses_itself(const MI_VgSet_t *user)
{
    int i, j;

    for (i = 0; i < user->line_number; i++)
    {
        for (j = i + 2; j < user->line_number - 1; j++)
        {
            if (edges_cross(user->fp[i], user->sp[i], user->fp[j], user->sp[j]))
                return 1;
        }
    }
    return 0;
}

static int convex_corners(const MI_VgSet_t *user, int *convex)
{
    int count = user->line_number, left = 0, right = 0;
    int turn[VG_LINES];
    int i;

    for (i = 0; i < count; i++)
    {
        MI_VG_Point_t previous = user->fp[(i + count - 1) % count];
        MI_VG_Point_t corner   = user->fp[i];
        MI_VG_Point_t next     = user->fp[(i + 1) % count];

        turn[i] = (previous.y - corner.y) * (corner.x - next.x) - (previous.x - corner.x) * (corner.y - next.y);
        if (!turn[i])
            return -1;
        if (turn[i] > 0)
            left++;
        else
            right++;
    }
    if (left == right)
        return -1;
    for (i = 0; i < count; i++)
        convex[i] = left > right ? turn[i] > 0 : turn[i] < 0;
    return 0;
}

static int point_beside_edge(MI_VG_Point_t first, MI_VG_Point_t second, int side, MI_VG_Point_t *beside)
{
    int dx = first.x - second.x, dy = first.y - second.y;

    if (side && dy)
        *beside = point(first.x + ((side > 0) == (dy > 0) ? -1 : 1), first.y);
    else if (side && dx)
        *beside = point(first.x, first.y + ((side > 0) == (dx > 0) ? 1 : -1));
    else
        return -1;
    return 0;
}

static int set_polygon_directions(MI_VgSet_t *user)
{
    int count = user->line_number;
    int convex[VG_LINES];
    int i, side;

    if (!count || convex_corners(user, convex))
        return -1;
    for (i = 0; i < count; i++)
    {
        MI_VG_Point_t first  = user->fp[i];
        MI_VG_Point_t second = user->sp[i];
        MI_VG_Point_t far    = user->fp[(i + 2) % count];
        MI_VG_Point_t near;

        side = (far.x - first.x) * (first.y - second.y) - (far.y - first.y) * (first.x - second.x);
        if (point_beside_edge(first, second, side, &near))
        {
            ALGO_ERR("Second direction point generation fail !!!");
            return -1;
        }
        if (convex[(i + 1) % count] == (user->region_direction == VG_REGION_ENTER))
        {
            user->fdp[i] = near;
            user->sdp[i] = far;
        }
        else
        {
            user->fdp[i] = far;
            user->sdp[i] = near;
        }
    }
    return 0;
}

int IvaVG_Polygon_RegionInfoCheck(MI_VgSet_t *user)
{
    if (polygon_crosses_itself(user))
    {
        ALGO_ERR("MI_VG_SetPolygonRegionAndDir(): intersection error!");
        return VG_ERR_POLYGON;
    }
    switch (user->region_direction)
    {
        case VG_REGION_ENTER:
        case VG_REGION_LEAVING:
            return set_polygon_directions(user) ? VG_ERR_POLYGON : 0;
        case VG_REGION_CROSS:
            memset(user->fdp, 0, user->line_number * sizeof(user->fdp[0]));
            memset(user->sdp, 0, user->line_number * sizeof(user->sdp[0]));
            return 0;
        default:
            return VG_ERR_POLYGON;
    }
}

int vg_line_side(int index, MI_VG_Point_t first, MI_VG_Point_t second)
{
    int dx = first.x - second.x, dy = first.y - second.y;
    int side;

    switch (index)
    {
        case 0:
            side = dx;
            break;
        case 1:
            side = dy;
            break;
        case 2:
            side = -dx;
            break;
        case 3:
            side = -dy;
            break;
        default:
            side = first.y * dx - first.x * dy;
            break;
    }
    return side < 0 ? -1 : 1;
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

static int away_from_border(MI_VG_Point_t p, int width, int height)
{
    return p.x >= BORDER && p.x <= width - BORDER && p.y >= BORDER && p.y <= height - BORDER;
}

static int check_region(const MI_VgSet_t *user, int width, int height)
{
    int i, ret = 0;

    if (user->magic_number == VG_MAGIC_REGION)
    {
        if (!away_from_border(user->first_p, width, height) || !away_from_border(user->second_p, width, height)
            || !away_from_border(user->third_p, width, height) || !away_from_border(user->fourth_p, width, height))
            ret = VG_ERR_REGION;
    }
    else
    {
        for (i = 0; i < user->line_number; i++)
        {
            if (!away_from_border(user->fp[i], width, height))
                ret = VG_ERR_POLYGON;
        }
    }
    if (ret)
        ALGO_ERR("Input coordinate error, please set at least upper than 30 pixel from the boundary limitation");
    return ret;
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
    gate->min_pixels = (int)((double)gate->inner_size * min_percent * 0.01);
}

static struct vg_cross_params cross_params(const struct vg_object *vg, const MI_VgSet_t *user)
{
    struct vg_cross_params params;

    memset(&params, 0, sizeof(params));
    params.function_state = user->function_state;
    params.distance       = vg->distance;
    params.margin         = vg->box_margin;
    params.spec_dir       = vg->spec_dir;
    memcpy(params.first, user->fp, sizeof(params.first));
    memcpy(params.second, user->sp, sizeof(params.second));
    memcpy(params.first_dir, user->fdp, sizeof(params.first_dir));
    memcpy(params.second_dir, user->sdp, sizeof(params.second_dir));
    return params;
}

static int read_params(struct vg_object *vg, int width, int height, MI_VgSet_t *user)
{
    int ret;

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
        ALGO_ERR("Line number error : 1 ~ 10");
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
        ret = check_region(user, width, height);
        if (ret)
            return ret;
    }
    vg->spec_dir   = user->region_spdir_state;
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
             "Line_Number = %d ; Indoor = %d ; Invasion_Direction = %d ; spec_dir_state = %d",
             vg->width, vg->height, vg->function_state, (int)user->object_size_thd, vg->min_percent, vg->line_number,
             vg->indoor, user->region_direction, user->region_spdir_state);
    return 0;
}
