#include <arm_neon.h>
#include <string.h>

#include "md_internal.h"

#define FOREGROUND 0xff
#define LANES      8

struct gmm_params
{
    uint8x8_t  alpha;
    uint8x8_t  decay;
    int32x4_t  alpha32;
    uint16x4_t variance_thresh;
};

struct gmm_scale
{
    uint32x4_t factor[2];
    int32x4_t  shift[2];
};

struct gmm_component
{
    uint16x8_t mean;
    uint16x8_t variance;
    uint8x8_t  weight;
};

size_t gmm_model_size(const struct md_object *md)
{
    return md->roi_w * md->roi_h * GMM_GAUSSIANS * sizeof(struct gmm_gaussian);
}

static void update_alpha(struct md_object *md)
{
    const struct md_clock *clock = &md->clock;
    uint32_t               alpha;

    if (!clock->average)
    {
        md->gmm.alpha = 0xff / (md->frame < GMM_HISTORY ? md->frame : GMM_HISTORY);
        return;
    }
    if (clock->average == clock->last_average)
        return;
    alpha = (clock->average << 8) / md->learn_rate;
    if (alpha > 0xff)
        alpha = 0xff;
    md->gmm.alpha = alpha < 2 ? 2 : alpha;
}

static inline int all_set(uint8x8_t mask)
{
    return vget_lane_s64(vreinterpret_s64_u8(mask), 0) == -1;
}

static inline unsigned int max_lane(uint8x8_t v)
{
    v = vpmax_u8(v, v);
    v = vpmax_u8(v, v);
    v = vpmax_u8(v, v);
    return vget_lane_u8(v, 0);
}

static inline uint16x8_t widen_mask(uint8x8_t mask)
{
    return vreinterpretq_u16_s16(vmovl_s8(vreinterpret_s8_u8(mask)));
}

static inline uint16x4_t update_half(uint16_t *mean_ptr, uint16_t *variance_ptr, uint16x4_t pixel, uint16x4_t matched,
                                     const struct gmm_params *p)
{
    uint16x4_t mean     = vld1_u16(mean_ptr);
    uint16x4_t variance = vld1_u16(variance_ptr);
    int32x4_t  diff     = vreinterpretq_s32_u32(vsubl_u16(pixel, mean));
    int32x4_t  var32    = vreinterpretq_s32_u32(vmovl_u16(variance));
    uint32x4_t limit    = vshrq_n_u32(vmull_u16(variance, p->variance_thresh), 8);
    uint32x4_t distance = vshrq_n_u32(vreinterpretq_u32_s32(vmulq_s32(diff, diff)), 10);
    uint16x4_t hit      = vbic_u16(vmovn_u32(vcgtq_u32(limit, distance)), matched);
    uint16x4_t moved    = vadd_u16(mean, vreinterpret_u16_s16(vshrn_n_s32(vmulq_s32(diff, p->alpha32), 8)));
    int32x4_t  spread   = vsubq_s32(vreinterpretq_s32_u32(distance), var32);

    spread = vaddq_s32(var32, vshrq_n_s32(vmulq_s32(spread, p->alpha32), 8));
    spread = vmaxq_s32(spread, vdupq_n_s32(GMM_MIN_VARIANCE));
    spread = vminq_s32(spread, vdupq_n_s32(GMM_MAX_VARIANCE));

    vst1_u16(mean_ptr, vbsl_u16(hit, moved, mean));
    vst1_u16(variance_ptr, vbsl_u16(hit, vmovn_u32(vreinterpretq_u32_s32(spread)), variance));
    return hit;
}

static inline void prepare_half(struct gmm_scale *scale, int half, uint16x4_t total)
{
    uint32x4_t sum   = vmovl_u16(total);
    uint32x4_t zeros = vclzq_u32(sum);
    uint32x4_t recip = vshrq_n_u32(vrecpeq_u32(vshlq_u32(sum, vreinterpretq_s32_u32(zeros))), 23);

    scale->factor[half] = vbicq_u32(recip, vceqq_u32(sum, vdupq_n_u32(0)));
    scale->shift[half]  = vsubq_s32(vreinterpretq_s32_u32(zeros), vdupq_n_s32(40));
}

static inline uint16x4_t scale_half(const struct gmm_scale *scale, int half, uint16x4_t weight)
{
    return vmovn_u32(vshlq_u32(vmulq_u32(vmovl_u16(weight), scale->factor[half]), scale->shift[half]));
}

static inline uint8x8_t scale_weight(const struct gmm_scale *scale, uint8x8_t weight)
{
    uint16x8_t w = vshll_n_u8(weight, 8);

    return vmovn_u16(vcombine_u16(scale_half(scale, 0, vget_low_u16(w)), scale_half(scale, 1, vget_high_u16(w))));
}

static inline struct gmm_component load_component(const struct gmm_planes *m, int slot)
{
    struct gmm_component c = {vld1q_u16(m->mean + slot * LANES), vld1q_u16(m->variance + slot * LANES),
                              vld1_u8(m->weight + slot * LANES)};

    return c;
}

static inline void store_component(const struct gmm_planes *m, int slot, struct gmm_component c)
{
    vst1q_u16(m->mean + slot * LANES, c.mean);
    vst1q_u16(m->variance + slot * LANES, c.variance);
    vst1_u8(m->weight + slot * LANES, c.weight);
}

static inline struct gmm_component select_component(uint8x8_t mask, struct gmm_component a, struct gmm_component b)
{
    uint16x8_t           wide = widen_mask(mask);
    struct gmm_component c    = {vbslq_u16(wide, a.mean, b.mean), vbslq_u16(wide, a.variance, b.variance),
                              vbsl_u8(mask, a.weight, b.weight)};

    return c;
}

static inline uint8x8_t update_lanes(const uint8_t *image, const struct gmm_planes *m, uint8_t *used_ptr,
                                     const struct gmm_params *p)
{
    const uint8x8_t      one        = vdup_n_u8(1);
    uint16x8_t           pixel      = vshll_n_u8(vld1_u8(image), 8);
    uint8x8_t            used       = vld1_u8(used_ptr);
    uint8x8_t            match      = vdup_n_u8(0);
    uint8x8_t            total      = vdup_n_u8(0);
    uint8x8_t            order      = vdup_n_u8(0);
    uint8x8_t            foreground = vdup_n_u8(0);
    uint16x8_t           matched    = vdupq_n_u16(0);
    int                  complete   = 0;
    int                  slots      = 0;
    uint8x8_t            unmatched, added;
    struct gmm_component carry;
    struct gmm_scale     scale;
    int                  i, slot;

    while (slots < GMM_GAUSSIANS)
    {
        uint8x8_t index  = vdup_n_u8(slots);
        uint8x8_t active = vclt_u8(index, used);
        uint8x8_t hit    = vdup_n_u8(0);
        uint8x8_t weight, empty, fewer;

        if (!max_lane(active))
            break;
        if (!complete)
        {
            uint16_t * mean     = m->mean + slots * LANES;
            uint16_t * variance = m->variance + slots * LANES;
            uint16x4_t low      = update_half(mean, variance, vget_low_u16(pixel), vget_low_u16(matched), p);
            uint16x4_t high     = update_half(mean + 4, variance + 4, vget_high_u16(pixel), vget_high_u16(matched), p);
            uint16x8_t hits     = vandq_u16(vcombine_u16(low, high), widen_mask(active));

            matched  = vorrq_u16(matched, hits);
            hit      = vmovn_u16(hits);
            complete = all_set(vmovn_u16(matched));
        }
        weight = vshrn_n_u16(vmull_u8(vld1_u8(m->weight + slots * LANES), p->decay), 8);
        weight = vadd_u8(weight, vand_u8(hit, p->alpha));
        vst1_u8(m->weight + slots * LANES, weight);
        match = vadd_u8(match, vand_u8(hit, index));
        total = vadd_u8(total, weight);
        if (slots)
        {
            empty = vand_u8(vceq_u8(weight, vdup_n_u8(0)), active);
            fewer = vmax_u8(vsub_u8(used, one), one);
            used  = vbsl_u8(empty, fewer, used);
            if (all_set(vcge_u8(index, used)))
                break;
        }
        slots++;
    }

    unmatched = vmvn_u8(vmovn_u16(matched));
    slot      = slots - 1;
    if (complete)
    {
        if (all_set(vceq_u8(used, one)))
        {
            vst1_u8(used_ptr, used);
            return foreground;
        }
        carry = load_component(m, slot);
    }
    else
    {
        struct gmm_component fresh = {pixel, vdupq_n_u16(GMM_INIT_VARIANCE), p->alpha};
        struct gmm_component old   = {vdupq_n_u16(0), vdupq_n_u16(0), vdup_n_u8(0)};

        if (max_lane(vand_u8(used, unmatched)) == slots && slots < GMM_GAUSSIANS)
            slot = slots;
        else
            old = load_component(m, slot);
        carry = select_component(unmatched, fresh, old);
        added = vsub_u8(p->alpha, old.weight);
        total = vadd_u8(total, vand_u8(added, unmatched));
        used  = vmin_u8(vadd_u8(used, vand_u8(unmatched, one)), vdup_n_u8(GMM_GAUSSIANS));
        match = vorr_u8(match, vand_u8(vsub_u8(used, one), unmatched));
    }

    prepare_half(&scale, 0, vget_low_u16(vmovl_u8(total)));
    prepare_half(&scale, 1, vget_high_u16(vmovl_u8(total)));
    for (i = GMM_GAUSSIANS - 1; i > 0; i--)
    {
        struct gmm_component before, out;
        uint8x8_t            heavier;

        if (all_set(vcge_u8(vdup_n_u8(i), used)))
            continue;
        before     = load_component(m, slot - 1);
        heavier    = vcgt_u8(carry.weight, before.weight);
        match      = vbsl_u8(heavier, vdup_n_u8(i - 1), match);
        out        = select_component(heavier, before, carry);
        carry      = select_component(heavier, carry, before);
        out.weight = scale_weight(&scale, out.weight);
        order      = vadd_u8(order, out.weight);
        foreground = vadd_u8(foreground, vand_u8(vceq_u8(match, vdup_n_u8(i)),
                                                 vcle_u8(order, vdup_n_u8(0xff - GMM_BACKGROUND_WEIGHT))));
        store_component(m, slot--, out);
    }
    carry.weight = scale_weight(&scale, carry.weight);
    store_component(m, slot, carry);
    vst1_u8(used_ptr, used);
    return foreground;
}

static struct gmm_planes model_planes(const struct md_object *md)
{
    size_t            count = md->roi_w * md->roi_h * GMM_GAUSSIANS;
    struct gmm_planes m;

    m.mean     = md->gmm.model;
    m.variance = m.mean + count;
    m.weight   = (uint8_t *)(m.variance + count);
    return m;
}

static void next_lanes(struct gmm_planes *m)
{
    m->mean += LANES * GMM_GAUSSIANS;
    m->variance += LANES * GMM_GAUSSIANS;
    m->weight += LANES * GMM_GAUSSIANS;
}

static void start_vector(struct md_object *md, const uint8_t *image)
{
    struct gmm_planes m = model_planes(md);
    int               x, y;

    for (y = 0; y < md->roi_h; y++, image += md->stride)
    {
        for (x = 0; x < md->roi_w; x += LANES)
        {
            struct gmm_component first = {vshll_n_u8(vld1_u8(image + x), 8), vdupq_n_u16(GMM_INIT_VARIANCE),
                                          vdup_n_u8(0xff)};

            store_component(&m, 0, first);
            next_lanes(&m);
        }
    }
    memset(md->gmm.used, 1, md->roi_w * md->roi_h);
}

static uint32_t update_vector(struct md_object *md, const uint8_t *image)
{
    struct gmm_planes m     = model_planes(md);
    uint8_t *         used  = md->gmm.used;
    uint8_t *         mask  = md->gmm.mask;
    uint32x4_t        count = vdupq_n_u32(0);
    struct gmm_params p;
    int               x, y;

    p.alpha           = vdup_n_u8(md->gmm.alpha);
    p.decay           = vdup_n_u8(-md->gmm.alpha);
    p.alpha32         = vdupq_n_s32(md->gmm.alpha);
    p.variance_thresh = vdup_n_u16(md->gmm.variance_thresh);

    for (y = 0; y < md->roi_h; y++, image += md->stride)
    {
        uint16x8_t row = vdupq_n_u16(0);

        for (x = 0; x < md->roi_w; x += LANES)
        {
            uint8x8_t foreground = update_lanes(image + x, &m, used, &p);

            vst1_u8(mask, foreground);
            row = vaddw_u8(row, vshr_n_u8(foreground, 7));
            next_lanes(&m);
            used += LANES;
            mask += LANES;
        }
        count = vpadalq_u16(count, row);
    }
    return vgetq_lane_u32(count, 0) + vgetq_lane_u32(count, 1) + vgetq_lane_u32(count, 2) + vgetq_lane_u32(count, 3);
}

static int sort_up(struct gmm_gaussian *g, int slot)
{
    while (slot && g[slot].weight > g[slot - 1].weight)
    {
        struct gmm_gaussian lighter = g[slot - 1];

        g[slot - 1] = g[slot];
        g[slot]     = lighter;
        slot--;
    }
    return slot;
}

static int is_foreground(struct gmm_gaussian *g, int count, int match, uint32_t total)
{
    uint32_t scale = 0x10000 / total & 0xffff;
    uint16_t sum   = 0;
    int      i;

    for (i = 0; i < count && g[i].weight; i++)
    {
        uint32_t weight = g[i].weight * scale >> 8;

        g[i].weight = weight;
        sum += weight;
        if (sum >= GMM_BACKGROUND_WEIGHT)
        {
            int background = i + 1;

            for (i++; i < count && g[i].weight; i++)
                g[i].weight = g[i].weight * scale >> 8;
            return match >= background;
        }
    }
    return 1;
}

static int update_pixel(struct gmm_gaussian *g, uint8_t value, const struct md_gmm *gmm)
{
    int      alpha  = gmm->alpha;
    int      pixel  = value << 8;
    uint16_t others = 0;
    int      last   = 0;
    int      i, match;

    for (i = 0; i < GMM_GAUSSIANS && g[i].weight; i++)
    {
        int      diff     = pixel - g[i].mean;
        uint32_t distance = (uint32_t)(diff * diff) >> 8;
        uint32_t variance = g[i].variance * 4;
        uint16_t total;
        int      spread;

        last        = (0x100 - alpha) * g[i].weight >> 8;
        g[i].weight = last;
        others += last;
        if (distance >= variance * gmm->variance_thresh >> 8)
            continue;

        spread        = variance + (int)(alpha * (distance - variance)) / 0x100;
        spread        = spread < GMM_MIN_VARIANCE * 4 ? GMM_MIN_VARIANCE : spread >> 2;
        g[i].variance = spread < GMM_MAX_VARIANCE ? spread : GMM_MAX_VARIANCE;
        g[i].mean += alpha * diff / 0x100;
        g[i].weight = alpha + last;
        total       = alpha + others;
        match       = sort_up(g, i);
        for (i++; i < GMM_GAUSSIANS && g[i].weight; i++)
        {
            g[i].weight = (0x100 - alpha) * g[i].weight >> 8;
            total += g[i].weight;
        }
        return is_foreground(g, i, match, total);
    }

    if (i == GMM_GAUSSIANS)
    {
        others -= last;
        i--;
    }
    g[i] = (struct gmm_gaussian){alpha, pixel, GMM_INIT_VARIANCE};
    sort_up(g, i);
    return is_foreground(g, i + 1, i, (uint16_t)(alpha + others));
}

static uint32_t update_scalar(struct md_object *md, const uint8_t *image)
{
    struct gmm_gaussian *g     = md->gmm.model;
    uint8_t *            mask  = md->gmm.mask;
    uint32_t             count = 0;
    int                  x, y;

    for (y = 0; y < md->roi_h; y++, image += md->stride)
    {
        for (x = 0; x < md->roi_w; x++, g += GMM_GAUSSIANS)
        {
            int foreground = update_pixel(g, image[x], &md->gmm);

            *mask++ = foreground ? FOREGROUND : 0;
            count += foreground;
        }
    }
    return count;
}

int gmm_run(struct md_object *md, const uint8_t *image)
{
    struct md_gmm *gmm    = &md->gmm;
    int            vector = md->roi_w % LANES == 0;

    image += md->roi_y * md->stride + md->roi_x;
    if (vector && md->frame < 2)
    {
        start_vector(md, image);
        return 0;
    }
    update_alpha(md);
    gmm->motion_count = vector ? update_vector(md, image) : update_scalar(md, image);
    return gmm->motion_count > gmm->low_count && gmm->motion_count <= gmm->high_count;
}
