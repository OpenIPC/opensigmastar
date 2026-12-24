#include <stdlib.h>
#include <string.h>

#include "vg_internal.h"

#define EVENT_FRAMES 9
#define FAR_AWAY     9999
#define NO_TRACK     (-1)

enum alarm_type
{
    ALARM_FORWARD  = 1,
    ALARM_BACKWARD = 2,
};

struct match
{
    int           track;
    int           distance;
    MI_VG_Point_t previous;
    MI_VG_Point_t current;
};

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

static int64_t point_side(const struct vg_cross_line *line, int64_t x, int64_t y)
{
    return (line->first.y - line->second.y) * (x - line->first.x)
           - (line->first.x - line->second.x) * (y - line->first.y);
}

static int allowed_direction(const struct vg_cross_line *line, MI_VG_Point_t first_dir, MI_VG_Point_t second_dir)
{
    int64_t first  = point_side(line, first_dir.x, first_dir.y);
    int64_t second = point_side(line, second_dir.x, second_dir.y);

    if ((first_dir.x == second_dir.x && first_dir.y == second_dir.y) || (first > 0 && second > 0)
        || (first < 0 && second < 0) || (!first && !second))
        return 0;
    return first > 0 || second < 0 ? 1 : -1;
}

int vg_cross_setparams(struct vg_cross *cross, int width, int height, uint32_t count, struct vg_cross_params params)
{
    uint32_t i;

    cross->function_state = params.function_state;
    if (count > VG_LINES)
        return VG_ERR_CROSS_COUNT;
    cross->count    = count;
    cross->distance = params.distance;
    cross->margin   = params.margin;
    cross->spec_dir = params.spec_dir == VG_SPEC_DIRECTION_OPEN;
    for (i = 0; i < count; i++)
    {
        struct vg_cross_line *line = &cross->line[i];

        line->first  = params.first[i];
        line->second = params.second[i];
        if (line->first.x < 0 || line->first.x >= width || line->first.y < 0 || line->first.y >= height
            || line->second.x < 0 || line->second.x >= width || line->second.y < 0 || line->second.y >= height)
            return VG_ERR_CROSS_LINE;
        line->direction = allowed_direction(line, params.first_dir[i], params.second_dir[i]);
        line->side      = vg_line_side(i, line->first, line->second);
    }
    return 0;
}

static void forget_old_events(struct vg_events *event)
{
    int i, k, last = 0, kept = 0;

    for (i = 0; i < event->count; i++)
    {
        if (event->age[i] <= EVENT_FRAMES)
            continue;
        event->x[i]   = 0;
        event->y[i]   = 0;
        event->age[i] = 0;
        for (k = last; k < event->count && !event->x[k]; k++)
            ;
        if (k < event->count)
        {
            last         = k;
            kept         = 1;
            event->count = k + 1;
        }
        else if (!kept)
        {
            event->count = 0;
        }
    }
}

static void age_events(struct vg_events *event)
{
    int i;

    for (i = 0; i < event->count; i++)
    {
        if (event->x[i])
            event->age[i]++;
    }
}

static void store_event(struct vg_events *event, int slot, int x, int y)
{
    event->x[slot] = x;
    event->y[slot] = y;
}

static int add_event(struct vg_events *event, int distance, int x, int y)
{
    int i, slot = -1, seen = 0;

    for (i = 0; i < event->count; i++)
    {
        if (!event->x[i])
        {
            if (slot < 0)
                slot = i;
        }
        else if (event->y[i] && abs(event->x[i] - x) <= distance && abs(event->y[i] - y) <= distance)
        {
            seen = 1;
        }
    }
    if (seen)
    {
        if (slot >= 0)
        {
            store_event(event, slot, x, y);
            event->count = slot + 1;
        }
        return 0;
    }
    if (slot < 0 && event->count < VG_EVENTS)
        slot = event->count++;
    if (slot >= 0)
        store_event(event, slot, x, y);
    return 1;
}

static int track_hits_line(const struct vg_cross_line *line, const struct match *move)
{
    int tdx = move->current.x - move->previous.x, tdy = move->current.y - move->previous.y;
    int ldx = line->first.x - line->second.x, ldy = line->first.y - line->second.y;
    int det = ldx * tdy - ldy * tdx;
    int tc, lc;

    if (!det)
        return 0;
    tc = move->current.x * tdy - tdx * move->current.y;
    lc = ldy * line->first.x - ldx * line->first.y;
    return between((tc * ldx - lc * tdx) / det, line->first.x, line->second.x)
           && between((tc * ldy - lc * tdy) / det, line->first.y, line->second.y);
}

static int movement(const struct vg_cross_line *line, const struct match *move)
{
    int64_t before = point_side(line, move->previous.x, move->previous.y);
    int64_t now    = point_side(line, move->current.x, move->current.y);

    if (!before && !now)
        return 0;
    if (before >= 0 && now <= 0)
        return 1;
    if (before <= 0 && now >= 0)
        return -1;
    return 0;
}

static int check_crossing(struct vg_cross *cross, int index, const struct match *move)
{
    const struct vg_cross_line *line  = &cross->line[index];
    struct vg_events *          event = &cross->event[index];
    int                         moved = movement(line, move);

    if (!moved || !track_hits_line(line, move))
        return 0;
    if (!add_event(event, cross->distance, move->current.x, move->current.y))
        return 0;
    if (line->direction && moved != line->direction)
        return 0;
    event->alarm = !line->direction && cross->spec_dir && moved != line->side ? ALARM_BACKWARD : ALARM_FORWARD;
    event->counter++;
    return 1;
}

static int boxes_overlap(const struct vg_feature *a, const struct vg_feature *b)
{
    return min(a->right, b->right) >= max(a->left, b->left) && min(a->down, b->down) >= max(a->up, b->up);
}

static void join_boxes(struct vg_feature *a, const struct vg_feature *b)
{
    a->up    = min(a->up, b->up);
    a->down  = max(a->down, b->down);
    a->left  = min(a->left, b->left);
    a->right = max(a->right, b->right);
}

static void clear_box(struct vg_feature *box)
{
    box->up = box->down = box->left = box->right = 0;
}

void vg_cross_bounding_box_info(struct vg_cross *cross, struct vg_feature feature)
{
    struct vg_feature *joined = NULL;
    int                i;

    feature.up += cross->margin;
    feature.left += cross->margin;
    feature.down -= cross->margin;
    feature.right -= cross->margin;

    for (i = cross->box_count - 1; i >= 0; i--)
    {
        struct vg_feature *box = &cross->box[i];

        if (!boxes_overlap(box, joined ? joined : &feature))
            continue;
        join_boxes(box, joined ? joined : &feature);
        if (joined)
            clear_box(joined);
        joined = box;
    }
    if (!joined && cross->box_count < VG_BOXES)
        cross->box[cross->box_count++] = feature;
}

static void group_features(const struct vg_feature *feature, int count, int *group)
{
    int i, j;

    for (i = 0; i < count; i++)
        group[i] = i;
    for (i = 0; i < count; i++)
    {
        for (j = i + 1; j < count; j++)
        {
            if (boxes_overlap(&feature[i], &feature[j]))
                group[i] = group[j] = min(group[i], group[j]);
        }
    }
}

static void join_features(struct vg_feature *a, const struct vg_feature *b)
{
    int area = a->area + b->area;

    a->cx = (a->cx * a->area + b->cx * b->area) / area;
    a->cy = (a->cy * a->area + b->cy * b->area) / area;
    join_boxes(a, b);
}

static int merge_features(struct vg_feature *feature, int count)
{
    int group[VG_OBJECTS], joined[VG_OBJECTS] = {0};
    int i, j, left = 0;

    group_features(feature, count, group);
    for (i = 0; i < count; i++)
    {
        if (joined[i])
            continue;
        for (j = i + 1; j < count; j++)
        {
            if (group[j] != group[i])
                continue;
            if (!feature[i].area || !feature[j].area)
            {
                ALGO_ERR("Input feature size error");
                return -1;
            }
            join_features(&feature[i], &feature[j]);
            joined[j] = 1;
        }
    }
    for (i = 0; i < count; i++)
    {
        if (!joined[i])
            feature[left++] = feature[i];
    }
    return left;
}

static struct match find_track(const struct vg_cross *cross, const struct vg_tracks *track, int x, int y)
{
    struct match match = {.track = NO_TRACK, .distance = FAR_AWAY};
    int          i, distance;

    for (i = 0; i < track->count; i++)
    {
        distance = abs(x - track->x[i]) + abs(y - track->y[i]);
        if (distance >= min(match.distance, cross->distance))
            continue;
        match.track      = i;
        match.distance   = distance;
        match.previous.x = track->x[i];
        match.previous.y = track->y[i];
    }
    match.current.x = x;
    match.current.y = y;
    return match;
}

static void keep_nearest(struct match *match, int count, int track)
{
    int i, j;

    for (i = 0; i < count; i++)
    {
        for (j = i + 1; j < count && match[i].track == track; j++)
        {
            if (match[j].track != track)
                continue;
            if (match[i].distance < match[j].distance)
                match[j].track = NO_TRACK;
            else
                match[i].track = NO_TRACK;
        }
    }
}

int vg_cross_detection(struct vg_cross *cross, int line, int count, const struct vg_feature *feature,
                       const uint8_t *foreground)
{
    struct vg_tracks *track = &cross->track[line];
    struct vg_feature object[VG_OBJECTS];
    struct match      match[VG_OBJECTS];
    int               used[VG_OBJECTS] = {0};
    int               i;

    (void)foreground;
    forget_old_events(&cross->event[line]);
    count = min(count, VG_OBJECTS);
    if (count > 0)
        memcpy(object, feature, count * sizeof(*feature));
    count = merge_features(object, count);
    if (count < 0)
        return VG_ERR_FEATURE;

    for (i = 0; i < count; i++)
    {
        match[i] = find_track(cross, track, object[i].cx, object[i].cy);
        if (match[i].track != NO_TRACK)
            used[match[i].track]++;
        else if (i > 0)
            match[i] = (struct match){.track = 0};
    }
    for (i = 0; i < track->count; i++)
    {
        if (used[i] > 1)
            keep_nearest(match, count, i);
    }
    for (i = 0; i < count; i++)
    {
        if (match[i].track != NO_TRACK && check_crossing(cross, line, &match[i]))
            vg_cross_bounding_box_info(cross, object[i]);
    }

    memset(track, 0, sizeof(*track));
    track->count = count;
    for (i = 0; i < count; i++)
    {
        track->x[i] = object[i].cx;
        track->y[i] = object[i].cy;
    }
    age_events(&cross->event[line]);
    return 0;
}

void vg_cross_result(struct vg_cross *cross, int *alarm)
{
    int i;

    for (i = 0; i < cross->count; i++)
    {
        struct vg_events *event = &cross->event[i];

        alarm[i] = event->alarm;
        if (cross->function_state != VG_VIRTUAL_GATE && event->counter == 1)
            event->counter = 0;
        if (cross->function_state == VG_REGION_INVASION
            && (event->alarm == ALARM_FORWARD || event->alarm == ALARM_BACKWARD))
        {
            alarm[i] = 0;
            alarm[0] = event->alarm;
        }
        event->alarm = 0;
    }
}
