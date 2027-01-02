/*
 * The background model: a mixture of Gaussians for every pixel (Stauffer and Grimson, 1999) in integers.
 * The modes of a pixel are kept in the order of their weights, the heaviest first.
 */
#include <arm_neon.h>
#include "md.h"

/* The quick version needs cells with a width that is a multiple of eight. Its results are not the same. */
int md_quick(void)
{
    int i;

    for (i = 0; i < md.regions; i++)
        if (md.region[i].width % MD_GROUP)
            return 0;
    return 1;
}

static const U8 *cell_image(const struct md_region *region, const U8 *image, int column, int row)
{
    return image + (region->y + row * region->height) * md.width + region->x + column * region->width;
}

/* The weight a new value gets, of 256. */
static int learning_speed(struct md_region *region, int cell)
{
    struct md_limits *limits = &region->limits[cell];
    int speed;

    if (!md.mean_time)
        limits->speed = 255 / (md.frames < MD_HISTORY ? md.frames : MD_HISTORY);
    else if (md.last_mean_time != md.mean_time)
    {
        speed = md.mean_time * 256 / region->params[cell].learn_rate;
        limits->speed = speed > 255 ? 255 : speed < 2 ? 2 : speed;
    }
    return limits->speed;
}

static int cell_result(struct md_region *region, int cell, U32 pixels)
{
    const struct md_limits *limits = &region->limits[cell];
    MDParamsOut_t *result = &region->results[cell];

    result->obj_cnt = pixels;
    result->md_result = pixels > limits->min_pixels && pixels <= limits->max_pixels;
    return result->md_result;
}

/* Moves a mode forward to its place and returns the place. */
static int sort_mode(struct md_mode *mode, int place)
{
    for (; place > 0 && mode[place - 1].weight < mode[place].weight; place--)
    {
        struct md_mode swap = mode[place];

        mode[place] = mode[place - 1];
        mode[place - 1] = swap;
    }
    return place;
}

static void adapt_mode(struct md_mode *mode, int difference, int distance, int speed)
{
    int variance = mode->variance * 4;

    mode->weight += speed;
    mode->mean += difference * speed / 256;
    variance += (distance - variance) * speed / 256;
    if (variance < MD_MIN_VARIANCE * 4)
        variance = MD_MIN_VARIANCE * 4;
    variance /= 4;
    mode->variance = variance > MD_MAX_VARIANCE ? MD_MAX_VARIANCE : variance;
}

/* Brings the sum of the weights back to 256 and counts the modes that make the background. */
static int scale_weights(struct md_mode *mode, int used, U32 total)
{
    U32 scale = (0x10000 / total) & 0xffff, sum = 0;
    int background = -1, i;

    for (i = 0; i < used && mode[i].weight; i++)
    {
        U32 weight = mode[i].weight * scale >> 8;

        mode[i].weight = weight;
        sum += weight;
        if (background < 0 && sum >= MD_BACKGROUND_WEIGHT)
            background = i + 1;
    }
    return background;
}

/* Returns 1 for a foreground pixel. */
static int update_pixel(struct md_mode mode[MD_MODES], int pixel, int speed, U32 threshold)
{
    int value = pixel * 256, weight = 0, used, place = -1;
    U32 total = 0;

    for (used = 0; used < MD_MODES; used++)
    {
        int difference = value - mode[used].mean;
        U32 distance = (U32)(difference * difference) >> 8;

        weight = mode[used].weight * (256 - speed) >> 8;
        if (!mode[used].weight)
            break;
        mode[used].weight = weight;
        total += weight;
        if (place < 0 && distance < mode[used].variance * 4 * threshold >> 8)
        {
            adapt_mode(&mode[used], difference, distance, speed);
            total += speed;
            place = sort_mode(mode, used);
        }
    }
    if (place < 0)
    {
        place = used < MD_MODES ? used : MD_MODES - 1;
        total += speed - weight;
        mode[place].weight = speed;
        mode[place].mean = value;
        mode[place].variance = MD_INITIAL_VARIANCE;
        sort_mode(mode, place);
        used = place + 1;
    }
    return place >= scale_weights(mode, used, total);
}

int md_model_run(const U8 *image)
{
    int found = 0, i, column, row, x, y;

    for (i = 0; i < md.regions; i++)
    {
        struct md_region *region = &md.region[i];
        int stride = region->columns * region->width;

        for (row = 0; row < region->rows; row++)
            for (column = 0; column < region->columns; column++)
            {
                int cell = row * region->columns + column, pixels = 0, speed, threshold;
                struct md_mode *model = (struct md_mode *)region->model + (row * region->height * stride + column * region->width) * MD_MODES;
                const U8 *line = cell_image(region, image, column, row);

                if (!(region->params[cell].enable & 1))
                {
                    cell_result(region, cell, 0);
                    continue;
                }
                speed = learning_speed(region, cell);
                threshold = region->limits[cell].threshold;
                for (y = 0; y < region->height; y++, line += md.width, model += stride * MD_MODES)
                    for (x = 0; x < region->width; x++)
                        pixels += update_pixel(model + x * MD_MODES, line[x], speed, threshold);
                found += cell_result(region, cell, pixels);
            }
    }
    return found;
}

struct quick_cell
{
    U16 *mean;
    U16 *variance;
    U8 *weight;
};

static struct quick_cell quick_cell(const struct md_region *region, int cell)
{
    int modes = region->width * region->height * MD_MODES;
    struct quick_cell quick;

    quick.mean = (U16 *)((U8 *)region->model + cell * modes * MD_QUICK_MODE_SIZE);
    quick.variance = quick.mean + modes;
    quick.weight = (U8 *)(quick.variance + modes);
    return quick;
}

/* The first mode begins with the picture and the highest weight. */
static void start_cell(struct quick_cell cell, const U8 *image, int width, int height)
{
    int x, y;

    for (y = 0; y < height; y++, image += md.width)
        for (x = 0; x < width; x += MD_GROUP)
        {
            vst1q_u16(cell.mean, vshll_n_u8(vld1_u8(image + x), 8));
            vst1q_u16(cell.variance, vdupq_n_u16(MD_INITIAL_VARIANCE));
            vst1_u8(cell.weight, vdup_n_u8(255));
            cell.mean += MD_MODES * MD_GROUP;
            cell.variance += MD_MODES * MD_GROUP;
            cell.weight += MD_MODES * MD_GROUP;
        }
}

void md_model_start(const U8 *image)
{
    int i, cell;

    for (i = 0; i < md.regions; i++)
    {
        struct md_region *region = &md.region[i];

        for (cell = 0; cell < region->columns * region->rows; cell++)
            if (region->params[cell].enable)
                start_cell(quick_cell(region, cell), cell_image(region, image, cell % region->columns, cell / region->columns), region->width, region->height);
            else
                cell_result(region, cell, 0);
    }
}

/* Half a group: finds the pixels that belong to this mode and were not found before, and adapts their mean and variance. */
static inline uint16x4_t adapt_half(uint16x4_t value, uint16x4_t *mean, uint16x4_t *variance, uint16x4_t before, int16x4_t speed, uint16x4_t threshold)
{
    int16x4_t difference = vreinterpret_s16_u16(vsub_u16(value, *mean));
    uint32x4_t distance = vshrq_n_u32(vreinterpretq_u32_s32(vmull_s16(difference, difference)), 10);
    uint32x4_t limit = vshrq_n_u32(vmull_u16(*variance, threshold), 8);
    int32x4_t old = vreinterpretq_s32_u32(vmovl_u16(*variance));
    int32x4_t change = vmulq_s32(vsubq_s32(vreinterpretq_s32_u32(distance), old), vmovl_s16(speed));
    int32x4_t adapted = vaddq_s32(old, vshrq_n_s32(change, 8));
    uint16x4_t match = vbic_u16(vmovn_u32(vcgtq_u32(limit, distance)), before);
    uint16x4_t moved = vadd_u16(*mean, vreinterpret_u16_s16(vshrn_n_s32(vmull_s16(difference, speed), 8)));

    adapted = vminq_s32(vmaxq_s32(adapted, vdupq_n_s32(MD_MIN_VARIANCE)), vdupq_n_s32(MD_MAX_VARIANCE));
    *mean = vbsl_u16(match, moved, *mean);
    *variance = vbsl_u16(match, vreinterpret_u16_s16(vmovn_s32(adapted)), *variance);
    return match;
}

/* One pass over eight pixels; the answer has a bit set in every lane that is foreground. */
static inline uint8x8_t update_group(const U8 *pixels, struct quick_cell cell, int speed, uint16x4_t threshold)
{
    uint16x8_t value = vshll_n_u8(vld1_u8(pixels), 8), found = vdupq_n_u16(0), mean, variance;
    uint8x8_t place = vdup_n_u8(0), sum = place, foreground = place, weight, missing;
    int i;

    for (i = 0; i < MD_MODES; i++)
    {
        uint16x4_t low, high;
        uint8x8_t match;

        mean = vld1q_u16(cell.mean + i * MD_GROUP);
        variance = vld1q_u16(cell.variance + i * MD_GROUP);
        low = vget_low_u16(mean);
        high = vget_low_u16(variance);
        {
            uint16x4_t mean_high = vget_high_u16(mean), variance_high = vget_high_u16(variance);
            uint16x4_t match_low = adapt_half(vget_low_u16(value), &low, &high, vget_low_u16(found), vdup_n_s16(speed), threshold);
            uint16x4_t match_high = adapt_half(vget_high_u16(value), &mean_high, &variance_high, vget_high_u16(found), vdup_n_s16(speed), threshold);

            vst1q_u16(cell.mean + i * MD_GROUP, vcombine_u16(low, mean_high));
            vst1q_u16(cell.variance + i * MD_GROUP, vcombine_u16(high, variance_high));
            match = vmovn_u16(vcombine_u16(match_low, match_high));
            found = vorrq_u16(found, vcombine_u16(match_low, match_high));
        }
        weight = vshrn_n_u16(vmull_u8(vld1_u8(cell.weight + i * MD_GROUP), vdup_n_u8(-speed)), 8);
        vst1_u8(cell.weight + i * MD_GROUP, vadd_u8(weight, vand_u8(match, vdup_n_u8(speed))));
        place = vadd_u8(place, vand_u8(match, vdup_n_u8(i)));
    }

    /* A pixel that fits no mode takes the place of the lightest. */
    i = MD_MODES - 1;
    missing = vmvn_u8(vmovn_u16(found));
    place = vorr_u8(place, vand_u8(missing, vdup_n_u8(i)));
    mean = vbslq_u16(found, vld1q_u16(cell.mean + i * MD_GROUP), value);
    variance = vbslq_u16(found, vld1q_u16(cell.variance + i * MD_GROUP), vdupq_n_u16(MD_INITIAL_VARIANCE));
    weight = vbsl_u8(missing, vdup_n_u8(speed), vld1_u8(cell.weight + i * MD_GROUP));

    /* From the last mode to the first the heavier one goes on; "sum" is the weight of the modes behind. */
    for (; i > 0; i--)
    {
        uint16x8_t next_mean = vld1q_u16(cell.mean + (i - 1) * MD_GROUP), next_variance = vld1q_u16(cell.variance + (i - 1) * MD_GROUP);
        uint8x8_t next_weight = vld1_u8(cell.weight + (i - 1) * MD_GROUP);
        uint8x8_t heavier = vcgt_u8(weight, next_weight), light = vmin_u8(weight, next_weight);
        uint16x8_t swap = vcombine_u16(vreinterpret_u16_u8(vzip_u8(heavier, heavier).val[0]), vreinterpret_u16_u8(vzip_u8(heavier, heavier).val[1]));

        place = vbsl_u8(heavier, vdup_n_u8(i - 1), place);
        sum = vadd_u8(sum, light);
        foreground = vorr_u8(foreground, vand_u8(vceq_u8(place, vdup_n_u8(i)), vcle_u8(sum, vdup_n_u8((U8)~MD_BACKGROUND_WEIGHT))));
        vst1q_u16(cell.mean + i * MD_GROUP, vbslq_u16(swap, next_mean, mean));
        vst1q_u16(cell.variance + i * MD_GROUP, vbslq_u16(swap, next_variance, variance));
        vst1_u8(cell.weight + i * MD_GROUP, light);
        mean = vbslq_u16(swap, mean, next_mean);
        variance = vbslq_u16(swap, variance, next_variance);
        weight = vmax_u8(weight, next_weight);
    }
    vst1q_u16(cell.mean, mean);
    vst1q_u16(cell.variance, variance);
    vst1_u8(cell.weight, weight);
    return foreground;
}

static U32 update_cell(struct quick_cell cell, const U8 *image, int width, int height, int speed, int threshold)
{
    uint16x8_t count = vdupq_n_u16(0);
    uint64x2_t sum;
    int x, y;

    for (y = 0; y < height; y++, image += md.width)
        for (x = 0; x < width; x += MD_GROUP)
        {
            count = vaddw_u8(count, vshr_n_u8(update_group(image + x, cell, speed, vdup_n_u16(threshold)), 7));
            cell.mean += MD_MODES * MD_GROUP;
            cell.variance += MD_MODES * MD_GROUP;
            cell.weight += MD_MODES * MD_GROUP;
        }
    sum = vpaddlq_u32(vpaddlq_u16(count));
    return vgetq_lane_u64(sum, 0) + vgetq_lane_u64(sum, 1);
}

int md_model_run_quick(const U8 *image)
{
    int found = 0, i, cell;

    for (i = 0; i < md.regions; i++)
    {
        struct md_region *region = &md.region[i];

        for (cell = 0; cell < region->columns * region->rows; cell++)
        {
            U32 pixels = 0;

            if (region->params[cell].enable)
            {
                int speed = learning_speed(region, cell);

                pixels = update_cell(quick_cell(region, cell), cell_image(region, image, cell % region->columns, cell / region->columns),
                                     region->width, region->height, speed, region->limits[cell].threshold);
                found += cell_result(region, cell, pixels);
            }
            else
                cell_result(region, cell, 0);
        }
    }
    return found;
}

/* The mean of the background modes. */
static U8 mix(U32 sum, U32 weight)
{
    return weight ? sum * (0x10000 / weight) >> 16 : 0;
}

static U8 pixel_background(const struct md_mode *mode)
{
    U32 weight = 0, sum = 0;
    int i;

    for (i = 0; i < MD_MODES && weight < MD_BACKGROUND_WEIGHT; i++)
    {
        weight += mode[i].weight;
        sum += mode[i].weight * mode[i].mean >> 8;
    }
    return mix(sum, weight);
}

static U8 lane_background(const U8 *weights, const U16 *mean)
{
    U32 weight = 0, sum = 0;
    int i;

    for (i = 0; i < MD_MODES * MD_GROUP && weight < MD_BACKGROUND_WEIGHT; i += MD_GROUP)
    {
        weight += weights[i];
        sum += weights[i] * mean[i] >> 8;
    }
    return mix(sum, weight);
}

/* Draws the background of the first region. */
void md_model_background(U8 *out)
{
    const struct md_region *region = &md.region[0];
    int stride = region->width * region->columns, i, x, y, cell;
    const struct md_mode *model = region->model;

    if (!md_quick())
    {
        for (i = 0; i < stride * region->height * region->rows; i++)
            out[i] = pixel_background(model + i * MD_MODES);
        return;
    }
    for (cell = 0; cell < region->columns * region->rows; cell++)
    {
        struct quick_cell quick = quick_cell(region, cell);
        U8 *line = out + cell / region->columns * region->height * stride + cell % region->columns * region->width;

        for (y = 0; y < region->height; y++, line += stride)
            for (x = 0; x < region->width; x++)
            {
                i = (y * region->width + x / MD_GROUP * MD_GROUP) * MD_MODES + x % MD_GROUP;
                line[x] = lane_background(quick.weight + i, quick.mean + i);
            }
    }
}
