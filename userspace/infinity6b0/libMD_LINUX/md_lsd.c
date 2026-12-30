#include <arm_neon.h>
#include <math.h>
#include <string.h>

#include "md_internal.h"

#define LSD_CELL              8
#define LSD_MIN_BLOCK         8
#define LSD_HIST_BINS         256
#define LSD_WARMUP_FRAMES     3
#define LSD_LEVEL_JUMP        3.5f
#define LSD_FULL_IMAGE        0.9
#define LSD_EDGE_MIN          10
#define LSD_EDGE_MAX          60
#define LSD_ANGLE_FG          (1.8f * LSD_CELL * LSD_CELL)
#define LSD_ANGLE_SAD         (1.5f * LSD_CELL * LSD_CELL)
#define LSD_BACKGROUND_WEIGHT 0xfbf4

static const struct ive_thresh_ctrl copy_all    = {.mode = IVE_THRESH_TRUNC, .low = 0xff};
static const struct ive_thresh_ctrl nonzero_max = {.mode = IVE_THRESH_BINARY, .max = 0xff};
static const struct ive_ccl_ctrl    lsd_ccl     = {8, 2};

static const struct ive_mag_ang_ctrl horizontal_edges = {
    .mode = IVE_MAG_AND_ANG,
    .mask = {0, 0, 0, 0, 0, 0, -1, -2, -1, 0, 0, 0, 0, 0, 0, 0, 1, 2, 1, 0, 0, 0, 0, 0, 0},
};

static const struct ive_thresh_u16_ctrl clip_edges = {
    .mode = IVE_THRESH_U16_MIN_ORI_MAX,
    .high = 0xff,
    .max  = 0xff,
};

void lsd_free(struct md_object *md)
{
    struct md_lsd *lsd = &md->lsd;

    ive_free_image(&lsd->background);
    ive_free_image(&lsd->edges_background);
    ive_free_image(&lsd->edges_current);
    ive_free_image(&lsd->edges_sad);
    ive_free_mem(&lsd->hist);
    ive_free_image(&lsd->regions);
    ive_free_image(&lsd->gradient);
    ive_free_image(&lsd->angle_background);
    ive_free_image(&lsd->angle_current);
    ive_free_image(&lsd->angle_sad);
    lsd->ready = 0;
}

static int alloc_frame(const struct md_object *md, struct ive_image *img, enum ive_image_type type)
{
    return ive_alloc_image(img, type, md->width, md->width, md->height);
}

static int alloc_cells(const struct md_object *md, struct ive_image *img, enum ive_image_type type)
{
    return ive_alloc_image(img, type, md->width / LSD_CELL, md->width / LSD_CELL, md->height / LSD_CELL);
}

static int lsd_init(struct md_object *md)
{
    struct md_lsd *lsd = &md->lsd;

    if (alloc_frame(md, &lsd->background, IVE_IMAGE_U8C1)
        || alloc_frame(md, &lsd->edges_background, IVE_IMAGE_U8C1)
        || alloc_frame(md, &lsd->edges_current, IVE_IMAGE_U8C1)
        || alloc_cells(md, &lsd->edges_sad, IVE_IMAGE_U8C1)
        || ive_alloc_mem(&lsd->hist, LSD_HIST_BINS * sizeof(uint32_t))
        || alloc_frame(md, &lsd->gradient, IVE_IMAGE_U16C1)
        || alloc_frame(md, &lsd->angle_background, IVE_IMAGE_U8C1)
        || alloc_frame(md, &lsd->angle_current, IVE_IMAGE_U8C1)
        || alloc_cells(md, &lsd->angle_sad, IVE_IMAGE_U16C1)
        || ive_alloc_image(&lsd->regions, IVE_IMAGE_U8C1, md->cols, md->cols, md->rows))
    {
        lsd_free(md);
        return MI_MD_RET_MALLOC_ERROR;
    }
    lsd->tracking       = 0;
    lsd->has_background = 0;
    lsd->level          = 1.0f;
    lsd->last_level     = 1.0f;
    lsd->ready          = 1;
    return 0;
}

static void blend_background(struct md_lsd *lsd)
{
    const uint16_t weight = 0x10000 - LSD_BACKGROUND_WEIGHT;
    int            x, y;

    ive_sync_image(&lsd->background, IVE_OWNER_CPU);
    for (y = 0; y < lsd->background.height; y++)
    {
        uint8_t *      old = lsd->background.virt[0] + y * lsd->background.stride[0];
        const uint8_t *now = lsd->current.virt[0] + y * lsd->current.stride[0];

        for (x = 0; x + 8 <= lsd->background.width; x += 8)
        {
            uint16x8_t a    = vmovl_u8(vld1_u8(old + x));
            uint16x8_t b    = vmovl_u8(vld1_u8(now + x));
            uint32x4_t low  = vmull_n_u16(vget_low_u16(a), LSD_BACKGROUND_WEIGHT);
            uint32x4_t high = vmull_n_u16(vget_high_u16(a), LSD_BACKGROUND_WEIGHT);

            low  = vmlal_n_u16(low, vget_low_u16(b), weight);
            high = vmlal_n_u16(high, vget_high_u16(b), weight);
            vst1_u8(old + x, vmovn_u16(vcombine_u16(vshrn_n_u32(low, 16), vshrn_n_u32(high, 16))));
        }
        for (; x < lsd->background.width; x++)
            old[x] = (old[x] * (uint32_t)LSD_BACKGROUND_WEIGHT + now[x] * (uint32_t)weight) >> 16;
    }
    lsd->background.owner = IVE_OWNER_CPU;
}

static int update_background(struct md_object *md)
{
    struct ive_add_ctrl add = {IVE_ADD_TRUNCATING, LSD_BACKGROUND_WEIGHT, 0x10000 - LSD_BACKGROUND_WEIGHT};
    struct md_lsd *     lsd = &md->lsd;

    if (md->frame == 1 || !lsd->has_background)
    {
        if (ive_thresh(md->ive, &lsd->current, &lsd->background, &copy_all))
            return -1;
        lsd->has_background = 1;
        return 0;
    }
    if (md->frame > 1 && ive_hw_ok(&lsd->background) && !ive_hw_ok(&lsd->current))
        blend_background(lsd);
    else if (md->frame > 1)
        return ive_add(md->ive, &lsd->background, &lsd->current, &lsd->background, &add);
    return 0;
}

static int find_edges(struct md_object *md, struct ive_image *src, struct ive_image *edges, struct ive_image *angle)
{
    struct md_lsd *lsd = &md->lsd;

    return ive_mag_and_ang(src, &lsd->gradient, angle, &horizontal_edges)
           || ive_thresh_u16(md->ive, &lsd->gradient, edges, &clip_edges);
}

static int compare_images(struct md_object *md)
{
    struct ive_sad_ctrl sad = {.block = IVE_SAD_BLOCK_8X8, .thresh = LSD_CELL * LSD_CELL * 15, .max = 0xff};
    struct md_lsd *     lsd = &md->lsd;

    if (find_edges(md, &lsd->background, &lsd->edges_background, &lsd->angle_background)
        || find_edges(md, &lsd->current, &lsd->edges_current, &lsd->angle_current))
        return -1;
    sad.out = IVE_SAD_OUT_8BIT_SAD;
    if (ive_sad(md->ive, &lsd->edges_current, &lsd->edges_background, &lsd->edges_sad, NULL, &sad)
        || ive_hist(&lsd->edges_sad, &lsd->hist))
        return -1;
    sad.out = IVE_SAD_OUT_16BIT_SAD;
    return ive_sad(md->ive, &lsd->angle_background, &lsd->angle_current, &lsd->angle_sad, NULL, &sad);
}

static float histogram_mean(const struct md_lsd *lsd)
{
    const uint32_t *bin    = (const uint32_t *)lsd->hist.virt;
    float           sum[4] = {0};
    int             i;

    for (i = 0; i < LSD_HIST_BINS; i++)
        sum[i % 4] += (float)(int32_t)(i * bin[i]);
    return (sum[0] + sum[2] + (sum[1] + sum[3])) / (lsd->edges_sad.width * lsd->edges_sad.height);
}

static void drop_objects(struct md_object *md, MDOBJ_DATA_t *out)
{
    out->u8RegionNum = 0;
    md->ccl.count    = 0;
}

static int restart(struct md_object *md, MDOBJ_DATA_t *out)
{
    md->lsd.tracking = 0;
    if (md->alg == MDALG_MODE_FG)
        memset(md->gmm.model, 0, gmm_model_size(md));
    drop_objects(md, out);
    if (ive_thresh(md->ive, &md->lsd.current, &md->lsd.background, &copy_all))
        return -1;
    md->frame = 0;
    return 0;
}

static int block_column(const struct md_object *md, int cell)
{
    int offset = cell * LSD_CELL - md->roi_x;

    return offset > 0 ? offset / (md->roi_w / md->cols) : 0;
}

static int is_real_motion(const struct md_object *md, const struct ive_ccl_blob *blob, uint8_t label)
{
    const struct md_lsd *lsd       = &md->lsd;
    int                  block_w   = md->roi_w / md->cols;
    int                  block_h   = md->roi_h / md->rows;
    int                  row       = (md->roi_y + block_h * blob->top) / LSD_CELL;
    int                  last      = (md->roi_x + block_w * blob->right) / LSD_CELL;
    const uint8_t *      region    = lsd->regions.virt[0] + blob->top * md->cols;
    const uint8_t *      edge      = lsd->edges_sad.virt[0] + row * lsd->edges_sad.stride[0];
    const uint16_t *     angle     = (const uint16_t *)lsd->angle_sad.virt[0] + row * lsd->angle_sad.stride[0];
    float                angle_min = md->alg == MDALG_MODE_FG ? LSD_ANGLE_FG : LSD_ANGLE_SAD;
    int                  count     = 0;
    int                  edge_sum  = 0;
    int                  angle_sum = 0;
    int                  x;

    if (row >= lsd->edges_sad.height)
        return 0;
    for (x = (md->roi_x + block_w * blob->left) / LSD_CELL; x <= last && x < lsd->edges_sad.width; x++)
    {
        if (region[block_column(md, x)] == label)
        {
            count++;
            edge_sum += edge[x];
            angle_sum += angle[x];
        }
    }
    if (!count || edge_sum < LSD_EDGE_MIN * count)
        return 0;
    if (edge_sum == LSD_EDGE_MIN * count || edge_sum > LSD_EDGE_MAX * count)
        return 1;
    return (float)angle_sum > angle_min * (float)count;
}

static void erase_blob(const struct md_object *md, const struct ive_ccl_blob *blob)
{
    int y;

    for (y = blob->top; y <= blob->bottom; y++)
        memset(md->lsd.regions.virt[0] + y * md->cols + blob->left, 0, blob->right - blob->left + 1);
}

static int filter_objects(struct md_object *md, MDOBJ_DATA_t *out)
{
    struct md_lsd *lsd   = &md->lsd;
    uint32_t       total = 0;
    int            i;

    if (ive_thresh(md->ive, &md->blocks, &lsd->regions, &nonzero_max)
        || ive_ccl(md->ive, &lsd->regions, &md->ccl, &lsd_ccl))
        return -1;
    for (i = 0; i < md->ccl.count; i++)
        total += md->ccl.blob[i].area;
    if (total > LSD_FULL_IMAGE * (md->rows * md->cols))
        return restart(md, out);

    for (i = 0; i < md->ccl.count; i++)
    {
        if (!is_real_motion(md, &md->ccl.blob[i], i + 1))
            erase_blob(md, &md->ccl.blob[i]);
    }
    ive_sync_image(&lsd->regions, IVE_OWNER_HW);
    lsd->regions.owner = IVE_OWNER_NONE;

    if (ive_thresh(md->ive, &lsd->regions, &md->blocks, &nonzero_max))
        return -1;
    if (ive_ccl(md->ive, &md->blocks, &md->ccl, &lsd_ccl))
    {
        drop_objects(md, out);
        return -1;
    }
    md_report_objects(md, out);
    return 0;
}

static struct ive_image wrap_image(const struct md_object *md, const struct md_image *image)
{
    struct ive_image wrapped = {.type = IVE_IMAGE_U8C1, .width = md->width, .height = md->height};

    wrapped.stride[0] = md->stride;
    wrapped.phys[0]   = image->phys;
    wrapped.virt[0]   = image->virt;
    return wrapped;
}

static int detect(struct md_object *md, const struct md_image *image, MDOBJ_DATA_t *out)
{
    struct md_lsd *lsd = &md->lsd;

    lsd->current = wrap_image(md, image);
    if (update_background(md) || compare_images(md))
        return -1;

    lsd->level = histogram_mean(lsd);
    if (!lsd->tracking && md->frame < LSD_WARMUP_FRAMES)
    {
        drop_objects(md, out);
        lsd->tracking = md->frame == LSD_WARMUP_FRAMES - 1;
        return 0;
    }
    if (!out->u8RegionNum)
        return 0;
    if (lsd->last_level != 0.0f && fabsf(lsd->last_level - lsd->level) > LSD_LEVEL_JUMP)
        return restart(md, out);
    return filter_objects(md, out);
}

static int run_detection(struct md_object *md, const struct md_image *image, MDOBJ_DATA_t *out)
{
    int ret;

    if (md->width % LSD_CELL || !md->cols || !md->rows)
        return MI_MD_RET_INVALID_PARAMETER;
    if (md->roi_w / md->cols < LSD_MIN_BLOCK || md->roi_h / md->rows < LSD_MIN_BLOCK)
        return MI_MD_RET_INVALID_PARAMETER;
    if (md->lsd.open != 1)
    {
        if (md->lsd.ready)
            lsd_free(md);
        return 0;
    }
    if (!md->lsd.ready)
    {
        ret = lsd_init(md);
        if (ret)
            return ret;
    }
    return detect(md, image, out) ? MI_MD_RET_INVALID_PARAMETER : 0;
}

int md_light_switch(struct md_object *md, const struct md_image *image, MDOBJ_DATA_t *out)
{
    int ret;

    if (md_bad_magic(md, "IvaMD_LightSwitchDetect"))
        return MI_MD_RET_INVALID_PARAMETER;
    pthread_mutex_lock(&md->lock);
    ret                = run_detection(md, image, out);
    md->lsd.last_level = md->lsd.level;
    pthread_mutex_unlock(&md->lock);
    return ret;
}

MI_MD_RET MI_MD_LightSwitchDetect(MD_HANDLE handle, const MI_MD_IMG_t *image, MDOBJ_DATA_t *objects)
{
    struct md_image img = {(uintptr_t)image->pu32PhyAddr, image->pu8VirAddr};

    return md_light_switch(handle, &img, objects);
}
