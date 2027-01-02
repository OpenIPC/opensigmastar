#include <string.h>

#include "vg_internal.h"

#define BORDER     2
#ifdef CHIP_IFORD
#define MAX_LABELS 10
#else
#define MAX_LABELS 20
#endif

static uint16_t *labels_of(const struct vg_gate *gate)
{
    return (uint16_t *)gate->label.apu8VirAddr[0];
}

static uint16_t *parents_of(const struct vg_gate *gate)
{
    return (uint16_t *)gate->parent.apu8VirAddr[0];
}

static uint32_t *hist_of(const struct vg_gate *gate)
{
    return (uint32_t *)gate->hist.apu8VirAddr[0];
}

static int join_labels(uint16_t *parent, int up, int left)
{
    int label = parent[up - 1] < parent[left - 1] ? parent[up - 1] : parent[left - 1];

    parent[parent[up - 1] - 1]   = label;
    parent[parent[left - 1] - 1] = label;
    return label;
}

static int label_pixels(struct vg_gate *gate, const uint8_t *mask)
{
    uint16_t *parent = parents_of(gate);
    int       next = 1, x, y;

    for (y = BORDER; y < gate->height - BORDER; y++)
    {
        const uint8_t *src = mask + y * gate->width;
        uint16_t *     dst = labels_of(gate) + y * gate->width;

        for (x = BORDER; x < gate->width - BORDER; x++)
        {
            int up, left;

            if (src[x] != 1)
                continue;
            up   = dst[x - gate->width];
            left = dst[x - 1];
            if (up && left)
                dst[x] = join_labels(parent, up, left);
            else if (up || left)
                dst[x] = up | left;
            else
                dst[x] = next++;
        }
    }
    return next;
}

static void count_pixels(struct vg_gate *gate)
{
    const uint16_t *parent = parents_of(gate);
    uint32_t *      hist   = hist_of(gate);
    int             x, y;

    for (y = BORDER; y < gate->height - BORDER; y++)
    {
        uint16_t *label = labels_of(gate) + y * gate->width;

        for (x = BORDER; x < gate->width - BORDER; x++)
        {
            if (!label[x])
                continue;
            while (parent[label[x] - 1] != label[x])
                label[x] = parent[label[x] - 1];
            hist[label[x]]++;
        }
    }
}

static void swap(uint16_t *size, uint32_t *id, int a, int b)
{
    uint16_t s = size[a];
    uint32_t i = id[a];

    size[a] = size[b];
    size[b] = s;
    id[a]   = id[b];
    id[b]   = i;
}

static int partition(uint16_t *size, uint32_t *id, int low, int high)
{
    uint16_t pivot = size[low];
    int      i = low + 1, j = high;

    for (;;)
    {
        while (i <= high && size[i] >= pivot)
            i++;
        while (j > low && size[j] <= pivot)
            j--;
        if (i > j)
            break;
        swap(size, id, i, j);
    }
    swap(size, id, low, j);
    return j;
}

static void select_largest(uint16_t *size, uint32_t *id, int count)
{
    int low = 0, high = count - 1;

    for (;;)
    {
        int position = partition(size, id, low, high);

        if (position == MAX_LABELS - 1)
            break;
        if (position < MAX_LABELS - 1)
            low = position + 1;
        else
            high = position - 1;
    }
    memset(size + MAX_LABELS, 0, (count - MAX_LABELS) * sizeof(*size));
    memset(id + MAX_LABELS, 0, (count - MAX_LABELS) * sizeof(*id));
}

int vg_find_objects(struct vg_gate *gate)
{
    uint16_t *parent = parents_of(gate), *size = parent;
    uint32_t *hist = hist_of(gate), *id = hist;
    int       labels, large = 0, i;

    if (!gate->inner_size)
        return 1;
    for (i = 0; i < gate->inner_size; i++)
        parent[i] = i + 1;
    labels = label_pixels(gate, gate->hist.apu8VirAddr[0]);
    memset(hist, 0, gate->inner_size * sizeof(*hist));
    count_pixels(gate);
    memset(parent, 0, gate->inner_size * sizeof(*parent));

    for (i = 1; i < labels; i++)
    {
        if (hist[i] > gate->min_pixels)
        {
            size[i] = hist[i];
            large++;
        }
        id[i] = i;
    }
    if (large <= MAX_LABELS)
        return labels;
    select_largest(size, id, labels);
    return MAX_LABELS;
}

static struct vg_feature measure(const struct vg_gate *gate, uint32_t id, int top, int margin)
{
    const uint16_t *  label = labels_of(gate);
    struct vg_feature f     = {.up = gate->height, .left = gate->width};
    int               x, y;

    for (y = top; y < gate->height - BORDER; y++)
    {
        for (x = BORDER; x < gate->width - BORDER; x++)
        {
            if (label[y * gate->width + x] != id)
                continue;
            f.cx += x;
            f.cy += y;
            f.area++;
            if (y < f.up)
                f.up = y;
            if (y > f.down)
                f.down = y;
            if (x < f.left)
                f.left = x;
            if (x > f.right)
                f.right = x;
        }
    }
    f.cx /= f.area;
    f.cy /= f.area;
    f.up    = f.up > margin ? f.up - margin : 0;
    f.left  = f.left > margin ? f.left - margin : 0;
    f.down  = f.down + margin < gate->height ? f.down + margin : gate->height - 1;
    f.right = f.right + margin < gate->width ? f.right + margin : gate->width - 1;
    return f;
}

static int first_row(const struct vg_gate *gate, uint32_t id)
{
    const uint16_t *label = labels_of(gate);
    int             x, y;

    for (y = BORDER; y < gate->height - BORDER; y++)
    {
        for (x = BORDER; x < gate->width - BORDER; x++)
        {
            if (label[y * gate->width + x] == id)
                return y;
        }
    }
    return -1;
}

static void move_to_picture(const struct vg_gate *gate, struct vg_feature *f)
{
    int x = gate->window.x0 + BORDER, y = gate->window.y0 + BORDER;

    f->cx += x;
    f->cy += y;
    f->up += y;
    f->down += y;
    f->left += x;
    f->right += x;
}

int vg_measure_objects(const struct vg_gate *gate, int labels, int margin, struct vg_feature *feature)
{
    const uint16_t *size = parents_of(gate);
    const uint32_t *id   = hist_of(gate);
    int             count = 0, top, i;

    for (i = 0; i < labels; i++)
    {
        if (!size[i] || !id[i])
            continue;
        top = first_row(gate, id[i]);
        if (top < 0)
            continue;
        feature[count] = measure(gate, id[i], top, margin);
        move_to_picture(gate, &feature[count]);
        count++;
    }
    return count;
}

void vg_clear_objects(struct vg_gate *gate)
{
    memset(gate->label.apu8VirAddr[0], 0, gate->size * sizeof(uint16_t));
    memset(gate->parent.apu8VirAddr[0], 0, gate->size * sizeof(uint16_t));
    memset(gate->hist.apu8VirAddr[0], 0, gate->size * sizeof(uint32_t));
}
