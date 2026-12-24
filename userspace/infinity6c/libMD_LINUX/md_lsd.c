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
#define LSD_ANGLE_MIN         (1.8f * LSD_CELL * LSD_CELL)
#define LSD_BACKGROUND_WEIGHT 0xfbf4

struct lsd_grid
{
    int cols;
    int rows;
    int block_w;
    int block_h;
};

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

    lsd->current.phys[0] = lsd->current_buffer.phys[0];
    lsd->current.virt[0] = lsd->current_buffer.virt[0];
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
    ive_free_image(&lsd->current);
    memset(&lsd->current_buffer, 0, sizeof(lsd->current_buffer));
    lsd->ready = 0;
}

static int alloc_frame(const struct md_object *md, struct ive_image *img, enum ive_image_type type, const char *name)
{
    return ive_alloc_image(img, type, md->width, md->width, md->height, name);
}

static int alloc_cells(const struct md_object *md, struct ive_image *img, enum ive_image_type type, const char *name)
{
    return ive_alloc_image(img, type, md->width / LSD_CELL, md->width / LSD_CELL, md->height / LSD_CELL, name);
}

static int lsd_init(struct md_object *md, const struct lsd_grid *grid)
{
    struct md_lsd *lsd = &md->lsd;

    if (alloc_frame(md, &lsd->background, IVE_IMAGE_U8C1, "LSDbkg")
        || alloc_frame(md, &lsd->edges_background, IVE_IMAGE_U8C1, "LSDSobelBkg")
        || alloc_frame(md, &lsd->edges_current, IVE_IMAGE_U8C1, "LSDSobelCur")
        || alloc_cells(md, &lsd->edges_sad, IVE_IMAGE_U8C1, "LSDSobelSad")
        || ive_alloc_mem(&lsd->hist, LSD_HIST_BINS * sizeof(uint32_t), "LSD_Hist")
        || alloc_frame(md, &lsd->gradient, IVE_IMAGE_U16C1, "LSDsobelu16")
        || alloc_frame(md, &lsd->angle_background, IVE_IMAGE_U8C1, "LSD_angle_bkg")
        || alloc_frame(md, &lsd->angle_current, IVE_IMAGE_U8C1, "LSD_angle_cur")
        || alloc_cells(md, &lsd->angle_sad, IVE_IMAGE_U16C1, "LSD_angle_sad")
        || ive_alloc_image(&lsd->regions, IVE_IMAGE_U8C1, grid->cols, grid->cols, grid->rows, "LSDgmmoutori")
        || alloc_frame(md, &lsd->current, IVE_IMAGE_U8C1, "uccurrent"))
    {
        lsd_free(md);
        return MI_MD_RET_MALLOC_ERROR;
    }
    lsd->current_buffer = lsd->current;
    lsd->tracking       = 0;
    lsd->level          = 1.0f;
    lsd->last_level     = 1.0f;
    lsd->ready          = 1;
    return 0;
}

static int update_background(struct md_object *md)
{
    struct ive_add_ctrl add = {IVE_ADD_TRUNCATING, LSD_BACKGROUND_WEIGHT, 0x10000 - LSD_BACKGROUND_WEIGHT};
    struct md_lsd *     lsd = &md->lsd;

    if (md->frame == 1)
        return ive_thresh(md->ive, &lsd->current, &lsd->background, &copy_all);
    if (md->frame > 1)
        return ive_add(md->ive, &lsd->background, &lsd->current, &lsd->background, &add);
    return 0;
}

static int find_edges(struct md_object *md, struct ive_image *src, struct ive_image *edges, struct ive_image *angle)
{
    struct md_lsd *lsd = &md->lsd;

    return ive_mag_and_ang(md->ive, src, &lsd->gradient, angle, &horizontal_edges)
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
        || ive_hist(md->ive, &lsd->edges_sad, &lsd->hist))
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
    memset(md->gmm.model, 0, gmm_model_size(md));
    drop_objects(md, out);
    if (ive_thresh(md->ive, &md->lsd.current, &md->lsd.background, &copy_all))
        return -1;
    md->frame = 0;
    return 0;
}

static int is_real_motion(const struct md_object *md, const struct lsd_grid *grid, const struct ive_ccl_blob *blob,
                          uint8_t label)
{
    const struct md_lsd *  lsd       = &md->lsd;
    int                    cells     = lsd->edges_sad.width * lsd->edges_sad.height;
    int                    row       = (grid->block_w * blob->top) / LSD_CELL;
    int                    last      = (grid->block_h * blob->right) / LSD_CELL;
    const uint8_t *        region    = lsd->regions.virt[0] + row * LSD_CELL / grid->block_w * grid->cols;
    const uint8_t *        edge      = lsd->edges_sad.virt[0];
    const uint16_t *       angle     = (const uint16_t *)lsd->angle_sad.virt[0];
    int                    count     = 0;
    int                    edge_sum  = 0;
    int                    angle_sum = 0;
    int                    x;

    for (x = (grid->block_h * blob->left) / LSD_CELL; x <= last; x++)
    {
        int cell = row * lsd->edges_sad.stride[0] + x;

        if (cell < cells && region[x * LSD_CELL / grid->block_h] == label)
        {
            count++;
            edge_sum += edge[cell];
            angle_sum += angle[cell];
        }
    }
    if (!count || edge_sum < LSD_EDGE_MIN * count)
        return 0;
    if (edge_sum == LSD_EDGE_MIN * count || edge_sum > LSD_EDGE_MAX * count)
        return 1;
    return (float)angle_sum > LSD_ANGLE_MIN * (float)count;
}

static void erase_blob(const struct md_object *md, const struct lsd_grid *grid, const struct ive_ccl_blob *blob)
{
    int y;

    for (y = blob->top; y <= blob->bottom; y++)
        memset(md->lsd.regions.virt[0] + y * grid->cols + blob->left, 0, blob->right - blob->left + 1);
}

static void report_objects(const struct md_object *md, const struct lsd_grid *grid, MDOBJ_DATA_t *out)
{
    const struct ive_ccl_blob *blob = md->ccl.blob;
    MDOBJ_t *                  object;
    int                        i;

    out->u8RegionNum = md->ccl.count;
    for (i = 0; i < md->ccl.count; i++, blob++)
    {
        object            = &out->astRegion[i];
        object->u32Area   = blob->area * grid->block_w * grid->block_h;
        object->u16Left   = blob->left * grid->block_h + md->roi_x;
        object->u16Right  = (blob->right + 1) * grid->block_h + md->roi_x - 1;
        object->u16Top    = blob->top * grid->block_w + md->roi_y;
        object->u16Bottom = (blob->bottom + 1) * grid->block_w + md->roi_y - 1;
    }
}

static int filter_objects(struct md_object *md, const struct lsd_grid *grid, MDOBJ_DATA_t *out)
{
    struct md_lsd *lsd   = &md->lsd;
    uint32_t       total = 0;
    int            i;

    if (ive_thresh(md->ive, &md->blocks, &lsd->regions, &nonzero_max)
        || ive_ccl(md->ive, &lsd->regions, &md->ccl, &lsd_ccl))
        return -1;
    for (i = 0; i < md->ccl.count; i++)
        total += md->ccl.blob[i].area;
    if (total > LSD_FULL_IMAGE * (grid->rows * grid->cols))
        return restart(md, out);

    for (i = 0; i < md->ccl.count; i++)
    {
        if (!is_real_motion(md, grid, &md->ccl.blob[i], i + 1))
            erase_blob(md, grid, &md->ccl.blob[i]);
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
    report_objects(md, grid, out);
    return 0;
}

static int detect(struct md_object *md, const struct lsd_grid *grid, const struct md_image *image, MDOBJ_DATA_t *out)
{
    struct md_lsd *lsd = &md->lsd;

    if (!image->phys || image->phys == (uintptr_t)image->virt)
    {
        lsd->current.phys[0] = (uintptr_t)image->virt;
        lsd->current.virt[0] = image->virt;
    }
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
    return filter_objects(md, grid, out);
}

static int run_detection(struct md_object *md, const struct md_image *image, MDOBJ_DATA_t *out)
{
    struct lsd_grid grid = {md->cols, md->rows};
    int             ret;

    if (md->alg == MDALG_MODE_FRAMEDIFF)
    {
        grid.cols = (uint8_t)(md->width >> (md->mb_size + 2));
        grid.rows = (uint8_t)(md->height >> (md->mb_size + 2));
    }
    if (md->width % LSD_CELL || !grid.cols || !grid.rows)
        return MI_MD_RET_INVALID_PARAMETER;
    grid.block_w = md->width / grid.cols;
    grid.block_h = md->height / grid.rows;
    if (grid.block_w < LSD_MIN_BLOCK || grid.block_h < LSD_MIN_BLOCK)
        return MI_MD_RET_INVALID_PARAMETER;
    if (md->lsd.open != 1)
    {
        if (md->lsd.ready)
            lsd_free(md);
        return 0;
    }
    if (md->alg != MDALG_MODE_FG)
    {
        md_reset_current(md);
        return MI_MD_RET_INVALID_PARAMETER;
    }
    if (!md->lsd.ready)
    {
        ret = lsd_init(md, &grid);
        if (ret)
            return ret;
    }
    return detect(md, &grid, image, out) ? MI_MD_RET_INVALID_PARAMETER : 0;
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
