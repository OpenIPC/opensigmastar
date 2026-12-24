#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "od_internal.h"

#define MIN_TEXTURE 0x1de3

enum direction
{
    DIRECTION_RIGHT,
    DIRECTION_DOWN,
    DIRECTION_UP,
    DIRECTION_LEFT,
    DIRECTIONS,
    DIRECTION_NONE = DIRECTIONS,
};

struct projection
{
    int *row;
    int *column;
};

struct shift
{
    int8_t shift;
    int    contrast;
};

struct motion
{
    uint32_t still;
    uint32_t moved;
    uint32_t direction[DIRECTIONS];
};

static int min(int a, int b)
{
    return a < b ? a : b;
}

static int max(int a, int b)
{
    return a > b ? a : b;
}

static void project_block(const struct od_object *od, const uint8_t *pixels, int x0, int y0, int size,
                          struct projection out)
{
    uint32_t sum = 0, mean;
    int      i, j;

    memset(out.row, 0, size * sizeof(*out.row));
    memset(out.column, 0, size * sizeof(*out.column));
    for (j = 0; j < size; j++)
    {
        const uint8_t *line = pixels + min(y0 + j, od->height - 1) * od->source.azu16Stride[0];

        for (i = 0; i < size; i++)
        {
            uint8_t value = line[min(x0 + i, od->width - 1)];

            out.row[j] += value;
            out.column[i] += value;
        }
        sum += out.row[j];
    }
    mean = sum / size;
    for (i = 0; i < size; i++)
    {
        out.row[i] -= mean;
        out.column[i] -= mean;
    }
}

static struct shift find_shift(const int *current, const int *previous, int size, int range)
{
    int          best = (size << 9) ^ 0x400, worst = -1, position = -1;
    int          i, k, difference;
    struct shift result;

    range = min(range, size - 1);
    for (k = 0; k <= 2 * range; k++)
    {
        difference = 0;
        for (i = 0; i < size; i++)
            difference += abs(current[i] - previous[min(max(i + range - k, 0), size - 1)]);
        worst = max(worst, difference);
        if (difference < best)
        {
            best     = difference;
            position = k;
        }
    }
    result.shift    = position - range;
    result.contrast = worst - best;
    return result;
}

static enum direction classify(int dx, int dy)
{
    switch ((int)(atan2(dy, dx) * (4 / M_PI)))
    {
        case 0:
            return DIRECTION_RIGHT;
        case 1:
        case 2:
            return DIRECTION_DOWN;
        case -1:
        case -2:
            return DIRECTION_UP;
        default:
            return DIRECTION_LEFT;
    }
}

static void measure_motion(const struct od_object *od, struct projection current, struct projection previous,
                           struct motion *motion)
{
    int size = od->scene.param.blocksize, range = od->scene.param.search_range;
    int x, y;

    for (y = 0; y < od->height; y += size)
    {
        for (x = 0; x < od->width; x += size)
        {
            struct shift dx, dy;

            project_block(od, od->source.apu8VirAddr[0], x, y, size, current);
            project_block(od, od->previous.apu8VirAddr[0], x, y, size, previous);
            dx = find_shift(current.column, previous.column, size, range);
            dy = find_shift(current.row, previous.row, size, range);
            if ((uint32_t)(dx.contrast + dy.contrast) < MIN_TEXTURE)
                continue;
            if (!dx.shift && !dy.shift)
            {
                motion->still++;
                continue;
            }
            motion->moved++;
            motion->direction[classify(dx.shift, dy.shift)]++;
        }
    }
}

static int strongest(const uint32_t *count, int entries, uint32_t *best)
{
    int i, index = 0;

    for (i = 1; i < entries; i++)
    {
        if (count[i] > count[index])
            index = i;
    }
    *best = count[index];
    return index;
}

static int steady_direction(const struct od_scene *scene)
{
    uint32_t count[DIRECTIONS + 1] = {0}, best;
    int      i, direction;

    for (i = 0; i < scene->param.sc_min_duration; i++)
        count[scene->direction[i]]++;
    direction = strongest(count, DIRECTIONS + 1, &best);
    return direction != DIRECTION_NONE && best >= scene->param.thd_accu_dir_cnt;
}

static int judge_motion(struct od_object *od, const struct motion *motion)
{
    struct od_scene *       scene    = &od->scene;
    const MI_OD_sc_param_t *param    = &scene->param;
    int                     duration = param->sc_min_duration, size = param->blocksize;
    uint32_t                blocks = (od->width / size) * (od->height / size), textured = motion->still + motion->moved;
    uint8_t *               slot = &scene->direction[od->frame % duration];
    uint32_t                best;
    int                     direction = strongest(motion->direction, DIRECTIONS, &best);

    if (textured > blocks / 2 && motion->still <= textured * param->thd_ratio_zero_mv / 10)
    {
        *slot = best ? direction : DIRECTION_NONE;
        if (best > motion->moved * param->thd_ratio_max_mv / 10)
            scene->counter++;
        else
            scene->counter--;
    }
    else
    {
        *slot = DIRECTION_NONE;
        scene->counter--;
    }
    if (scene->counter < 0)
        scene->counter = 0;
    else if (scene->counter > duration * 2)
        scene->counter = duration * 2;
    return scene->counter >= duration && steady_direction(scene);
}

int od_scene_change(struct od_object *od)
{
    struct motion     motion = {0};
    struct projection current, previous;
    int               size = od->scene.param.blocksize, changed = 0;
    int *             work;

    if (od->frame > 1)
    {
        work = malloc(4 * size * sizeof(*work));
        if (!work)
            return -1;
        current  = (struct projection){work, work + size};
        previous = (struct projection){work + 2 * size, work + 3 * size};
        od_flush_image(&od->previous);
        measure_motion(od, current, previous, &motion);
        changed = judge_motion(od, &motion);
        free(work);
    }
    return od_copy_image(od, &od->source, &od->previous) ? -1 : changed;
}
