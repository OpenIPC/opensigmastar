#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "od_internal.h"

#define ALPHA_MAX      10
#define SENSITIVITIES  5
#define TAMPER_THD     3
#define TAMPER_BLOCKS  4
#define DURATION       15
#define AVERAGE_ONE    256
#define AVERAGE_THD    128
#define WEIGHT_NEW     0x3333
#define WEIGHT_OLD     0xcccd
#define FULL           255
#define DEVIATION_MIN  5
#define IMAGES         8
#define BORDER_SHARE   8

static MI_IVE_DilateCtrl_t grow_3x3 = {{0, 0, 0, 0, 0, 0, FULL, FULL, FULL, 0, 0, FULL, FULL,
                                        FULL, 0, 0, FULL, FULL, FULL, 0, 0, 0, 0, 0, 0}};

static void images_of(struct od_object *od, od_image_t *list[IMAGES])
{
    list[0] = &od->frame_copy;
    list[1] = &od->scratch;
    list[2] = &od->edges;
    list[3] = &od->accumulator;
    list[4] = &od->stored;
    list[5] = &od->doubled;
    list[6] = &od->background;
    list[7] = &od->visible;
}

static int alloc_images(struct od_object *od)
{
    static const char *const name[] = {"src",   "EdgeMa", "EgMaDi", "EgAccu",
                                       "StgEg", "BgEgMa", "BgBin",  "FgNBg"};
    od_image_t *         list[IMAGES];
    char                     label[32];
    int                      i;

    images_of(od, list);
    for (i = 0; i < IMAGES; i++)
    {
        snprintf(label, sizeof(label), "od-%s%p", name[i], od);
        if (MI_MVE_AllocateImage(od->mve, list[i], E_MI_IVE_IMAGE_TYPE_U8C1, od->stride, od->width, od->height, label,
                                 OD_MEMORY))
            return -1;
    }
    snprintf(label, sizeof(label), "od-HistMa%p", od);
    return MI_MVE_AllocateBuffer(od->mve, &od->hist, MI_IVE_HIST_NUM * sizeof(uint32_t), label, OD_MEMORY);
}

static void fill_tables(struct od_object *od)
{
    int i;

    for (i = 0; i < MI_IVE_MAP_NUM; i++)
    {
        od->increment_table[i] = i < FULL ? i + 1 : FULL;
        od->double_table[i]    = i * 2;
    }
}

static void clear_accumulator(struct od_object *od)
{
    memset(od->accumulator.apu8VirAddr[0], 0, od->stride * od->height);
    od->accumulated = 0;
}

struct od_object *od_create(const MI_OD_static_param_t *param, int grid)
{
    struct od_object *od;

    if (!od_check_ic())
    {
        ALGO_WRN("****************** Warning!! IC version check wrong, disable TD Lib **********************0x%d ",
                 OD_BUILD);
        return NULL;
    }
    ALGO_MSG("IC version check pass, TD Library version %d ", OD_VERSION);

    od = calloc(1, sizeof(*od));
    if (!od)
        return NULL;
    od->mve = MI_MVE_Init();
    if (!od->mve)
    {
        ALGO_ERR("[MVE] Could not create MVE handle");
        od_destroy(od);
        return NULL;
    }
    MI_MVE_ConfigPadding(od->mve, MVE_PADDING_ZERO);

    od->width           = param->inImgW;
    od->height          = param->inImgH;
    od->stride          = param->inImgStride;
    od->alpha           = (uint8_t)param->alpha > ALPHA_MAX ? ALPHA_MAX : (uint8_t)param->alpha;
    od->period          = param->M;
    od->grid_width      = grid;
    od->grid_height     = grid;
    od->tamper_thd      = TAMPER_THD;
    od->tamper_blocks   = TAMPER_BLOCKS;
    od->duration        = DURATION;
    od->feature_percent = 1;
    od->learn           = 1;
    if (param->MotionSensitivity >= 1 && param->MotionSensitivity <= SENSITIVITIES)
        od->noise_margin = (SENSITIVITIES - param->MotionSensitivity) * 2;

    if (!od->width || !od->height || od->stride < (uint32_t)od->width || od->stride > UINT16_MAX)
    {
        ALGO_ERR("Tamper_init WRONG!!!");
        od_destroy(od);
        return NULL;
    }

    od->mask    = calloc(od->stride, od->height);
    od->average = calloc(od->stride, od->height * sizeof(*od->average));
    if (!od->mask || !od->average || alloc_images(od))
    {
        od_destroy(od);
        return NULL;
    }
    fill_tables(od);
    clear_accumulator(od);
    return od;
}

void od_destroy(struct od_object *od)
{
    od_image_t *list[IMAGES];
    int             i;

    images_of(od, list);
    for (i = 0; i < IMAGES; i++)
        MI_MVE_FreeImage(od->mve, list[i]);
    MI_MVE_FreeBuffer(od->mve, &od->hist);
    MI_MVE_Uninit(od->mve);
    free(od->mask);
    free(od->average);
    free(od);
}

void od_set_window(struct od_object *od, int x0, int y0, int x1, int y1)
{
    if (x1 >= od->width)
        x1 = od->width - 1;
    if (y1 >= od->height)
        y1 = od->height - 1;
    if (x0 >= x1)
    {
        ALGO_WRN("Waring: end x is equal to or smaller than start x, reset to full size!!!");
        x0 = 0;
        x1 = od->width - 1;
    }
    if (y0 >= y1)
    {
        ALGO_WRN("Waring: end y is equal to or smaller than start y, reset to full size!!!");
        y0 = 0;
        y1 = od->height - 1;
    }
    od->window_x     = x0;
    od->window_y     = y0;
    od->block_width  = (x1 - x0 + 1) / od->grid_width;
    od->block_height = (y1 - y0 + 1) / od->grid_height;
}

static void flush_image(od_image_t *image)
{
    MI_SYS_FlushInvCache(image->apu8VirAddr[0], image->azu16Stride[0] * image->u16Height);
    image->u16Reserved = 0;
}

static int threshold(struct od_object *od, od_image_t *src, od_image_t *dst, uint8_t level, uint8_t below,
                     uint8_t above)
{
    MI_IVE_ThreshCtrl_t ctrl = {
        .eMode = E_MI_IVE_THRESH_MODE_BINARY, .u8LowThr = level, .u8MinVal = below, .u8MaxVal = above};

    return MI_MVE_Thresh(od->mve, src, dst, &ctrl, TRUE);
}

static int copy_image(struct od_object *od, od_image_t *src, od_image_t *dst)
{
    MI_IVE_ThreshCtrl_t ctrl = {.eMode = E_MI_IVE_THRESH_MODE_TRUNC, .u8LowThr = FULL};

    return MI_MVE_Thresh(od->mve, src, dst, &ctrl, TRUE);
}

static void clear_border(od_image_t *image, int border)
{
    int y;

    for (y = 0; y < image->u16Height; y++)
    {
        uint8_t *line = image->apu8VirAddr[0] + y * image->azu16Stride[0];

        if (y < border || y >= image->u16Height - border || image->u16Width <= 2 * border)
        {
            memset(line, 0, image->u16Width);
            continue;
        }
        memset(line, 0, border);
        memset(line + image->u16Width - border, 0, border);
    }
}

static uint8_t edge_threshold(const uint32_t *hist, int pixels)
{
    uint64_t sum = 0, squares = 0, mean;
    uint8_t  deviation;
    uint32_t i;

    for (i = 1; i < 256; i++)
    {
        sum += hist[i] * i;
        squares += hist[i] * i * i;
    }
    mean      = sum / pixels;
    deviation = sqrt((double)(squares / pixels - mean * mean));
    return mean + (deviation < DEVIATION_MIN ? DEVIATION_MIN - 1 : 2 * deviation);
}

static int filter(struct od_object *od, od_image_t *src, od_image_t *dst, MI_IVE_OrdStatFilterMode_e mode)
{
    MI_IVE_OrdStatFilter_t ctrl = {.eMode = mode};

    return MI_MVE_OrdStatFilter(od->mve, src, dst, &ctrl, TRUE);
}

static int find_edges(struct od_object *od)
{
    MI_IVE_SubCtrl_t distance = {.eMode = E_MI_IVE_SUB_MODE_ABS};
    const uint32_t * hist     = (const uint32_t *)od->hist.pu8VirAddr;
    uint8_t          level;

    if (filter(od, &od->source, &od->scratch, E_MI_IVE_ORD_STAT_FILTER_MODE_MAX)
        || filter(od, &od->source, &od->edges, E_MI_IVE_ORD_STAT_FILTER_MODE_MIN)
        || MI_MVE_Sub(od->mve, &od->scratch, &od->edges, &od->edges, &distance, TRUE))
        return -1;
    clear_border(&od->edges, 1);
    flush_image(&od->edges);

    if (MI_MVE_Hist(od->mve, &od->edges, &od->hist, TRUE))
        return -1;
    level = edge_threshold(hist, od->width * od->height);
    if (threshold(od, &od->edges, &od->scratch, level, 0, FULL)
        || MI_MVE_Dilate(od->mve, &od->scratch, &od->edges, &grow_3x3, TRUE))
        return -1;
    clear_border(&od->edges, 2);
    flush_image(&od->edges);
    return 0;
}

static int accumulate_edges(struct od_object *od)
{
    flush_image(&od->accumulator);
    if (MI_MVE_Map(od->mve, &od->accumulator, od->increment_table, &od->scratch, TRUE)
        || MI_MVE_And(od->mve, &od->scratch, &od->edges, &od->scratch, TRUE)
        || threshold(od, &od->edges, &od->visible, 0, FULL, 0)
        || MI_MVE_And(od->mve, &od->accumulator, &od->visible, &od->visible, TRUE)
        || MI_MVE_Or(od->mve, &od->scratch, &od->visible, &od->accumulator, TRUE))
        return -1;
    od->accumulated++;
    return 0;
}

static int max(int a, int b)
{
    return a > b ? a : b;
}

static int min(int a, int b)
{
    return a < b ? a : b;
}

static int block_pixels(struct od_object *od, od_image_t *image, int column, int row, int border)
{
    od_image_t part   = *image;
    int            left   = max(od->window_x + column * od->block_width, border);
    int            top    = max(od->window_y + row * od->block_height, border);
    int            right  = min(od->window_x + (column + 1) * od->block_width, od->width - border);
    int            bottom = min(od->window_y + (row + 1) * od->block_height, od->height - border);
    int            offset = top * od->stride + left;

    if (left >= right || top >= bottom)
        return 0;
    part.aphyPhyAddr[0] += offset;
    part.apu8VirAddr[0] += offset;
    part.u16Width  = right - left;
    part.u16Height = bottom - top;
    if (MI_MVE_Hist(od->mve, &part, &od->hist, TRUE))
        return -1;
    return ((const uint32_t *)od->hist.pu8VirAddr)[FULL];
}

static int feature_pixels(const struct od_object *od)
{
    return od->feature_percent * od->block_width * od->block_height / 100;
}

static int count_background(struct od_object *od)
{
    struct od_block *block = od->block;
    int              row, column;

    od->featureless = 0;
    for (row = 0; row < od->grid_height; row++)
    {
        for (column = 0; column < od->grid_width; column++, block++)
        {
            block->background = block_pixels(od, &od->background, column, row, 0);
            if (block->background < 0)
                return -1;
            block->expected = block->background;
            if (block->background < feature_pixels(od))
            {
                block->state = OD_BLOCK_NO_FEATURE;
                od->featureless++;
            }
        }
    }
    return 0;
}

static int count_inside(struct od_object *od, int border)
{
    struct od_block *block = od->block;
    int              row, column;

    for (row = 0; row < od->grid_height; row++)
    {
        for (column = 0; column < od->grid_width; column++, block++)
        {
            block->expected = block_pixels(od, &od->background, column, row, border);
            if (block->expected < 0)
                return -1;
        }
    }
    return 0;
}

static int remove_noise(struct od_object *od)
{
    int border = min(od->noise_margin * 2, min(od->width, od->height) / BORDER_SHARE);
    int i;

    if (!od->noise_margin)
        return 0;
    if (count_inside(od, border))
        return -1;
    for (i = 0; i < od->noise_margin / 2; i++)
    {
        if (MI_MVE_Dilate(od->mve, &od->background, &od->scratch, &grow_3x3, TRUE)
            || MI_MVE_Dilate(od->mve, &od->scratch, &od->background, &grow_3x3, TRUE))
            return -1;
    }
    clear_border(&od->background, border);
    flush_image(&od->background);
    return 0;
}

static void average_edges(struct od_object *od, int first)
{
    unsigned int keep = ((ALPHA_MAX - od->alpha) * AVERAGE_ONE) / ALPHA_MAX;
    unsigned int add  = od->alpha * AVERAGE_ONE / ALPHA_MAX;
    unsigned int frames = first ? od->accumulated : od->period;
    unsigned int limit;
    int          x, y;

    flush_image(&od->accumulator);
    limit = AVERAGE_THD * (frames < FULL ? frames : FULL);
    for (y = 1; y < od->height - 1; y++)
    {
        const uint8_t *count   = od->accumulator.apu8VirAddr[0] + y * od->stride;
        uint16_t *     average = od->average + y * od->stride;
        uint8_t *      mask    = od->mask + y * od->stride;

        for (x = 1; x < od->width - 1; x++)
        {
            average[x] = first ? count[x] * AVERAGE_ONE : (average[x] * keep >> 8) + count[x] * add;
            mask[x]    = average[x] > limit ? FULL : 0;
        }
    }
    for (y = 0; y < od->height; y++)
        memcpy(od->background.apu8VirAddr[0] + y * od->background.azu16Stride[0], od->mask + y * od->stride, od->width);
}

static int blend_edges(struct od_object *od)
{
    MI_IVE_AddCtrl_t blend = {.eMode = E_MI_IVE_ADD_MOD_CLIPPING, .u0q16X = WEIGHT_NEW, .u0q16Y = WEIGHT_OLD};

    return MI_MVE_Add(od->mve, &od->accumulator, &od->stored, &od->stored, &blend, TRUE);
}

static int mostly_featureless(const struct od_object *od)
{
    int limit = od->grid_width * od->grid_height * 2 / 3;

    return od->featureless >= (limit ? limit : 1);
}

static int learn_background(struct od_object *od)
{
    if (od->period >= OD_LONG_TERM)
    {
        average_edges(od, 1);
    }
    else
    {
        if (copy_image(od, &od->accumulator, &od->stored)
            || MI_MVE_Map(od->mve, &od->accumulator, od->double_table, &od->doubled, TRUE)
            || threshold(od, &od->doubled, &od->background, od->accumulated, 0, FULL))
            return -1;
    }
    flush_image(&od->background);
    if (count_background(od))
        return -1;

    if (mostly_featureless(od))
    {
        od->frame = 0;
        clear_accumulator(od);
    }
    if (od->accumulated == od->period)
    {
        clear_accumulator(od);
        return remove_noise(od);
    }
    return 0;
}

static int refresh_background(struct od_object *od)
{
    if (!od->learn)
    {
        clear_accumulator(od);
        return 0;
    }
    if (od->period >= OD_LONG_TERM)
    {
        average_edges(od, 0);
    }
    else if (blend_edges(od) || MI_MVE_Map(od->mve, &od->stored, od->double_table, &od->doubled, TRUE)
             || threshold(od, &od->doubled, &od->background, od->period, 0, FULL))
    {
        return -1;
    }
    flush_image(&od->background);
    if (count_background(od))
        return -1;
    clear_accumulator(od);
    return remove_noise(od);
}

static int update_background(struct od_object *od)
{
    if (od->frame <= od->period)
        return learn_background(od);
    if (od->accumulated == od->period)
        return refresh_background(od);
    return 0;
}

static int count_covered(struct od_object *od)
{
    struct od_block *block = od->block;
    int              row, column, covered = 0;

    flush_image(&od->visible);
    for (row = 0; row < od->grid_height; row++)
    {
        for (column = 0; column < od->grid_width; column++, block++)
        {
            block->visible = block_pixels(od, &od->visible, column, row, 0);
            if (block->visible < 0)
                return -1;
            if (block->background < feature_pixels(od))
                block->state = OD_BLOCK_NO_FEATURE;
            else if (block->visible < block->expected * od->tamper_thd / 10)
                block->state = OD_BLOCK_COVERED;
            else
                block->state = OD_BLOCK_VISIBLE;
            covered += block->state == OD_BLOCK_COVERED;
        }
    }
    return covered;
}

static int looks_covered(const struct od_object *od, int covered)
{
    return covered >= od->tamper_blocks || od->featureless + covered == od->grid_width * od->grid_height;
}

static int judge(struct od_object *od, int covered)
{
    od->counter += covered ? 1 : -1;
    if (od->counter < 0)
        od->counter = 0;
    else if (od->counter > od->duration * 2)
        od->counter = od->duration * 2;

    if (od->counter >= od->duration)
    {
        od->learn = 0;
        return 1;
    }
    od->learn = !od->counter;
    return 0;
}

static void set_source(struct od_object *od, MI_PHY phys, uint8_t *virt)
{
    int y;

    od->source = od->frame_copy;
    if (phys && phys != (uintptr_t)virt)
    {
        od->source.aphyPhyAddr[0] = phys;
        od->source.apu8VirAddr[0] = virt;
        return;
    }
    for (y = 0; y < od->height; y++)
        memcpy(od->source.apu8VirAddr[0] + y * od->stride, virt + y * od->stride, od->width);
    flush_image(&od->source);
}

int od_run(struct od_object *od, MI_PHY phys, uint8_t *virt)
{
    int covered;

    od->frame++;
    set_source(od, phys, virt);
    if (find_edges(od) || accumulate_edges(od) || update_background(od)
        || MI_MVE_And(od->mve, &od->background, &od->edges, &od->visible, TRUE))
        return -1;
    covered = count_covered(od);
    if (covered < 0)
        return -1;
    return judge(od, looks_covered(od, covered));
}
