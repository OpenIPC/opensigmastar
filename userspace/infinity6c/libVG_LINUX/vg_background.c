#include <stdlib.h>
#include <string.h>

#include "vg_internal.h"

#define THRESHOLD_START  0x9999
#define THRESHOLD_STEP   0xa3d
#define THRESHOLD_FRAMES 14
#define SAME_VALUE_DIFF  10
#define UPDATE_FRAMES    29
#define PATTERN_WEIGHT   0x3333
#define INTEGRAL_SUM     0xfffffffULL
#define INTEGRAL_SHIFT   28

static void clear_images(struct vg_background_window *win)
{
    memset(win->update, 0, win->size);
    memset(win->variance.apu8VirAddr[0], 0, win->size * sizeof(uint16_t));
    memset(win->background.apu8VirAddr[0], 0, win->size);
    memset(win->integral.apu8VirAddr[0], 0, win->size * sizeof(uint64_t));
    memset(win->foreground.apu8VirAddr[0], 0, win->size);
}

static void restart_training(struct vg_background_window *win)
{
    win->frames    = 0;
    win->threshold = THRESHOLD_START;
    win->trained   = 0;
    win->done      = 0;
    win->changed   = 0;
}

void vg_background_set_window(struct vg_background *bg, int index, const struct vg_window *window)
{
    struct vg_background_window *win = &bg->window[index];

    win->window = *window;
    vg_window_size(window, &win->width, &win->height);
    win->size = win->width * win->height;
}

static int alloc_image(struct mve_handle *mve, const struct vg_background_window *win, MI_IVE_Image_t *image,
                       MI_IVE_ImageType_e type, const char *prefix, int index)
{
    char name[32];

    snprintf(name, sizeof(name), "%s%d", prefix, index);
    return MI_MVE_AllocateImage(mve, image, type, win->width, win->width, win->height, name, MVE_MEMORY_CONTIGUOUS);
}

static int alloc_window(struct mve_handle *mve, struct vg_background_window *win, int index)
{
    win->train  = calloc(win->size, sizeof(*win->train));
    win->update = malloc(win->size);
    if (!win->train || !win->update)
        return -3;
    if (MI_MVE_AllocateImage(mve, &win->variance, E_MI_IVE_IMAGE_TYPE_U16C1, win->width, win->width, win->height, NULL,
                             MVE_MEMORY_HEAP)
        || alloc_image(mve, win, &win->background, E_MI_IVE_IMAGE_TYPE_U8C1, "VG-MdBg", index)
        || alloc_image(mve, win, &win->integral, E_MI_IVE_IMAGE_TYPE_U64C1, "VG-MdIntel", index)
        || alloc_image(mve, win, &win->foreground, E_MI_IVE_IMAGE_TYPE_U8C1, "VG-MdFg", index))
        return -4;
    return 0;
}

int vg_background_init(struct vg_background *bg)
{
    int i, ret;

    ALGO_MSG("Start VG-MD init - With HW");
    for (i = 0; i < bg->count; i++)
    {
        restart_training(&bg->window[i]);
        ret = alloc_window(bg->mve, &bg->window[i], i);
        if (ret)
            return ret;
    }
    for (i = 0; i < bg->count; i++)
        clear_images(&bg->window[i]);
    return 0;
}

int vg_background_reset(struct vg_background *bg)
{
    int i;

    ALGO_MSG("Reset VG-MD Background");
    for (i = 0; i < bg->count; i++)
    {
        struct vg_background_window *win = &bg->window[i];

        if (win->train)
        {
            memset(win->train, 0, win->size * sizeof(*win->train));
            continue;
        }
        win->train = calloc(win->size, sizeof(*win->train));
        if (!win->train)
        {
            ALGO_ERR("[VG] Could not create BG buffer for background reset");
            return -3;
        }
    }
    bg->trained    = 0;
    bg->done_count = 0;
    bg->state      = 0;
    for (i = 0; i < bg->count; i++)
    {
        restart_training(&bg->window[i]);
        clear_images(&bg->window[i]);
    }
    return 0;
}

void vg_background_release(struct vg_background *bg)
{
    int i;

    for (i = 0; i < bg->count; i++)
    {
        struct vg_background_window *win = &bg->window[i];

        free(win->train);
        free(win->update);
        MI_MVE_FreeImage(bg->mve, &win->variance);
        MI_MVE_FreeImage(bg->mve, &win->background);
        MI_MVE_FreeImage(bg->mve, &win->integral);
        MI_MVE_FreeImage(bg->mve, &win->foreground);
    }
    ALGO_MSG("Release VG-MD buffer - Ok!!!");
}

static const uint8_t *window_row(const struct vg_background *bg, const struct vg_background_window *win,
                                 const uint8_t *image, int y)
{
    return image + (win->window.y0 + y) * bg->width + win->window.x0;
}

static void add_mode(struct vg_train_pixel *pixel, uint8_t *modes, uint8_t value)
{
    pixel->value[*modes]  = value;
    pixel->weight[*modes] = 1;
    (*modes)++;
}

static int find_mode(const struct vg_train_pixel *pixel, int modes, uint8_t value)
{
    int i, best = -1, weight = 0;

    for (i = 0; i < modes; i++)
    {
        if (abs(value - pixel->value[i]) <= SAME_VALUE_DIFF && pixel->weight[i] > weight)
        {
            best   = i;
            weight = pixel->weight[i];
        }
    }
    return best;
}

static void learn_value(struct vg_train_pixel *pixel, uint8_t *modes, uint8_t value)
{
    int mode = find_mode(pixel, *modes, value);
    int weight;

    if (mode < 0)
    {
        if (*modes < VG_TRAIN_MODES)
            add_mode(pixel, modes, value);
        return;
    }
    weight               = ++pixel->weight[mode];
    pixel->value[mode] = (pixel->value[mode] * (weight - 1) + value) / weight;
}

static int strongest_mode(const struct vg_train_pixel *pixel, int modes, int *share)
{
    int i, best = 0, sum = 0;

    for (i = 0; i < modes; i++)
    {
        sum += pixel->weight[i];
        if (pixel->weight[i] > pixel->weight[best])
            best = i;
    }
    *share = (float)((double)pixel->weight[best] / sum) * 65536.0f;
#ifdef CHIP_IFORD
    *share &= 0xffff; /* as in SigmaStar's library: a share of 1 counts as 0 */
#endif
    return best;
}

static int train_window(struct vg_background *bg, struct vg_background_window *win, const uint8_t *image)
{
    struct vg_train_pixel *pixel  = win->train;
    uint8_t *              modes  = win->update;
    uint8_t *              result = win->background.apu8VirAddr[0];
    int                    x, y, mode, share;

    if (win->trained == win->size)
        return 0;
    if (win->frames > THRESHOLD_FRAMES)
        win->threshold -= THRESHOLD_STEP;

    for (y = 0; y < win->height; y++)
    {
        const uint8_t *src = window_row(bg, win, image, y);

        for (x = 0; x < win->width; x++, pixel++, modes++, result++)
        {
            if (pixel->done)
                continue;
            learn_value(pixel, modes, src[x]);
            if (win->frames < THRESHOLD_FRAMES)
                continue;
            mode = strongest_mode(pixel, *modes, &share);
            if (share < win->threshold)
                continue;
            pixel->done = 1;
            *result     = pixel->value[mode];
            win->trained++;
        }
    }
    win->frames++;
    return 1;
}

static void train(struct vg_background *bg, const uint8_t *image)
{
    int i;

    for (i = 0; i < bg->count; i++)
    {
        struct vg_background_window *win = &bg->window[i];

        if (!train_window(bg, win, image) && !win->done)
        {
            win->done = 1;
            bg->done_count++;
        }
    }
    if (bg->done_count < bg->count)
        return;

    ALGO_MSG("Background Training Success");
    for (i = 0; i < bg->count; i++)
    {
        free(bg->window[i].train);
        bg->window[i].train = NULL;
    }
    bg->state   = 1;
    bg->trained = 1;
}

static uint32_t sum_3x3(const uint64_t *bottom, const uint64_t *top, int x)
{
    return (uint32_t)(bottom[x + 1] & INTEGRAL_SUM) - (uint32_t)(bottom[x - 2] & INTEGRAL_SUM)
           - (uint32_t)(top[x + 1] & INTEGRAL_SUM) + (uint32_t)(top[x - 2] & INTEGRAL_SUM);
}

static uint32_t square_sum_3x3(const uint64_t *bottom, const uint64_t *top, int x)
{
    return (uint32_t)(bottom[x + 1] >> INTEGRAL_SHIFT) - (uint32_t)(bottom[x - 2] >> INTEGRAL_SHIFT)
           - (uint32_t)(top[x + 1] >> INTEGRAL_SHIFT) + (uint32_t)(top[x - 2] >> INTEGRAL_SHIFT);
}

static void compute_variance(struct vg_background_window *win)
{
    const uint64_t *integral = (const uint64_t *)win->integral.apu8VirAddr[0];
    uint16_t *      variance = (uint16_t *)win->variance.apu8VirAddr[0];
    int             x, y;

    for (y = 2; y < win->height - 2; y++)
    {
        const uint64_t *top    = integral + (y - 2) * win->width;
        const uint64_t *bottom = integral + (y + 1) * win->width;
        uint16_t *      out    = variance + y * win->width;

        for (x = 2; x < win->width - 2; x++)
        {
            int16_t mean = (int)sum_3x3(bottom, top, x) / 9;

            out[x] = (int)square_sum_3x3(bottom, top, x) / 9 - mean * mean;
        }
    }
}

static unsigned int neighbour_pattern(const uint8_t *center, int stride)
{
    int          tolerance = *center * PATTERN_WEIGHT >> 16;
    unsigned int pattern   = 0;
    int          x, y, bit = 0;

    for (y = -1; y <= 1; y++)
    {
        for (x = -1; x <= 1; x++, bit++)
        {
            if (abs(*center - center[y * stride + x]) <= tolerance)
                pattern |= 1u << bit;
        }
    }
    return pattern & 0xff;
}

static int pixel_changed(const struct vg_background *bg, struct vg_background_window *win, const uint8_t *pixel,
                         const uint8_t *background, uint16_t variance)
{
    int diff = *pixel - *background;

    if (bg->fixed_thd == 1)
        return abs(diff) > bg->thd;
    if (diff * diff <= variance)
        return 0;
    if (neighbour_pattern(background, win->width) == neighbour_pattern(pixel, bg->width))
        return 0;
    win->changed++;
    return 1;
}

static void find_foreground(const struct vg_background *bg, struct vg_background_window *win, const uint8_t *image)
{
    int x, y;

    for (y = 1; y < win->height - 1; y++)
    {
        const uint8_t * src        = window_row(bg, win, image, y);
        const uint16_t *variance   = (const uint16_t *)win->variance.apu8VirAddr[0] + y * win->width;
        uint8_t *       background = win->background.apu8VirAddr[0] + y * win->width;
        uint8_t *       foreground = win->foreground.apu8VirAddr[0] + y * win->width;
        uint8_t *       update     = win->update + y * win->width;

        for (x = 1; x < win->width - 1; x++)
        {
            foreground[x] = pixel_changed(bg, win, src + x, background + x, variance[x]);
            if (foreground[x])
            {
                update[x] = 0;
                continue;
            }
            if (update[x] > UPDATE_FRAMES)
                background[x] = (background[x] * 7 + src[x]) >> 3;
#ifdef CHIP_IFORD
            if (update[x] < 255)
#endif
                update[x]++;
        }
    }
}

int vg_background_run(struct vg_background *bg, const uint8_t *image)
{
    MI_IVE_IntegCtrl_t ctrl    = {.eOutCtrl = E_MI_IVE_INTEG_OUT_CTRL_COMBINE};
    int                changed = 0, size = 0;
    int                i, ret;

    if (!bg->trained)
    {
        train(bg, image);
        return VG_BACKGROUND_TRAINING;
    }

    for (i = 0; i < bg->count; i++)
    {
        struct vg_background_window *win = &bg->window[i];

        vg_flush_image(&win->background, win->size);
        ret = MI_MVE_Integ(bg->mve, &win->background, &win->integral, &ctrl, TRUE);
        if (ret)
        {
            ALGO_ERR("MI_MVE_Integ Fail!!! --- Error Number = %d", ret);
            return -6;
        }
        vg_flush_image(&win->integral, win->size * sizeof(uint64_t));
        compute_variance(win);
        find_foreground(bg, win, image);
        changed += win->changed;
        size += win->size;
    }
    if (changed > size / 3 * 2)
    {
        vg_background_reset(bg);
        return VG_BACKGROUND_READY;
    }
    for (i = 0; i < bg->count; i++)
        bg->window[i].changed = 0;
    return VG_BACKGROUND_READY;
}
