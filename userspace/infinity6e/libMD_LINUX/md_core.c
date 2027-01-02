#include <stdlib.h>
#include <string.h>

#include "md_internal.h"

#define SENSITIVITY_MAX   100
#define DEVIATION_MIN     5
#define DEVIATION_MAX     50
#define LEARN_RATE_MIN    1000
#define LEARN_RATE_MAX    30000
#define SAD_RATE_MAX      255
#define SLOW_UPDATE_RATIO 20
#define DIFF_THRESH       15

int md_bad_magic(const struct md_object *md, const char *caller)
{
    if (md->magic == MD_MAGIC)
        return 0;
    ALGO_ERR("%s, Error MD magic number(%p)", caller, md);
    return 1;
}

static void select_range(int start, int end, int size, char axis, uint16_t *offset, uint16_t *length)
{
    if (end >= size)
        end = size - 1;
    if (start < end)
    {
        *offset = start;
        *length = end + 1 - start;
        return;
    }
    ALGO_WRN("Waring: end %c is equal to or smaller than start %c, reset to full size!!!", axis, axis);
    *offset = 0;
    *length = size;
}

static int set_window(struct md_object *md, const MDROI_t *roi)
{
    if (roi->num != 4)
    {
        ALGO_ERR("It's wrong setting, point number must be 4!!!");
        return -1;
    }
    select_range(roi->pnt[0].x, roi->pnt[2].x, md->width, 'x', &md->roi_x, &md->roi_w);
    select_range(roi->pnt[0].y, roi->pnt[2].y, md->height, 'y', &md->roi_y, &md->roi_h);
    md->cols = md->roi_w >> (md->mb_size + 2);
    md->rows = md->roi_h >> (md->mb_size + 2);
    return 0;
}

static int alloc_gmm(struct md_object *md)
{
    size_t pixels = md->roi_w * md->roi_h;

    md->gmm.model = calloc(1, gmm_model_size(md));
    md->gmm.used  = calloc(1, pixels);
    md->gmm.mask  = calloc(1, pixels);
    return md->gmm.model && md->gmm.used && md->gmm.mask ? 0 : -1;
}

static int alloc_frame(struct md_object *md, struct ive_image *img)
{
    return ive_alloc_image(img, IVE_IMAGE_U8C1, md->stride, md->stride, md->height);
}

static int alloc_buffers(struct md_object *md)
{
    if (md->alg == MDALG_MODE_FG)
        return alloc_gmm(md);
    if (alloc_frame(md, &md->background))
        return -1;
    if (md->alg == MDALG_MODE_FRAMEDIFF)
        return 0;
    if (alloc_frame(md, &md->update))
        return -1;
    return alloc_frame(md, &md->difference);
}

static void free_object(struct md_object *md)
{
    lsd_free(md);
    ive_free_image(&md->background);
    ive_free_image(&md->update);
    ive_free_image(&md->difference);
    ive_free_image(&md->sad);
    ive_free_image(&md->sad_mask);
    ive_free_image(&md->blocks);
    ive_close(md->ive);
    free(md->gmm.model);
    free(md->gmm.used);
    free(md->gmm.mask);
    pthread_mutex_destroy(&md->lock);
    md->magic = 0;
    free(md);
}

struct md_object *md_create(const MI_MD_static_param_t *config, const MI_MD_param_t *param)
{
    struct md_object *md;

    if (!md_check_ic())
    {
        ALGO_WRN("IC version check wrong, disable MD Lib");
        return NULL;
    }
    ALGO_MSG("IC version check pass, MD Lib ver %s ", MD_VERSION_STRING);

    if (!config || !param || config->color != 1 || !config->stride || !config->width || !config->height)
    {
        ALGO_ERR("MD_init WRONG!!!");
        return NULL;
    }
    if (config->md_alg_mode >= MDALG_MODE_BUTT)
        return NULL;

    md = calloc(1, sizeof(*md));
    if (!md)
        return NULL;
    pthread_mutex_init(&md->lock, NULL);
    md->magic   = MD_MAGIC;
    md->width   = config->width;
    md->height  = config->height;
    md->stride  = config->stride;
    md->mb_size = config->mb_size;
    md->sad_out = config->sad_out_ctrl;
    md->alg     = config->md_alg_mode;

    if (set_window(md, &config->roi_md))
        goto fail;
    md_set_param(md, param);
    md->ive = ive_open();
    if (!md->ive)
    {
        ALGO_ERR("[MVE] Could not create MVE handle");
        goto fail;
    }
    if (alloc_buffers(md))
        goto fail;
    return md;

fail:
    free_object(md);
    return NULL;
}

void md_destroy(struct md_object *md)
{
    if (md_bad_magic(md, "IvaMD_Release"))
        return;
    pthread_mutex_lock(&md->lock);
    pthread_mutex_unlock(&md->lock);
    free_object(md);
}

static uint16_t clamp_rate(uint16_t rate)
{
    if (rate < LEARN_RATE_MIN)
        return LEARN_RATE_MIN;
    return rate > LEARN_RATE_MAX ? LEARN_RATE_MAX : rate;
}

static void apply_param(struct md_object *md, const MI_MD_param_t *param)
{
    uint32_t rate = param->learn_rate > SAD_RATE_MAX ? SAD_RATE_MAX : param->learn_rate;

    if (param->sensitivity > SENSITIVITY_MAX)
        md->deviation = DEVIATION_MIN;
    else if (param->sensitivity < 10)
        md->deviation = DEVIATION_MAX;
    else
        md->deviation = (SENSITIVITY_MAX - param->sensitivity) / 2 + DEVIATION_MIN;
    md->gmm.variance_thresh = md->deviation * md->deviation * 256 / 100;

    if (md->alg == MDALG_MODE_FG)
    {
        md->learn_rate      = clamp_rate(param->learn_rate);
        md->gmm.block_ratio = param->md_thr * 0.01f;
    }
    else
    {
        md->learn_rate  = param->learn_rate;
        md->md_thr      = param->md_thr;
        md->fast_weight = rate << 8;
        md->slow_weight = rate / SLOW_UPDATE_RATIO << 8;
    }
    md->obj_num_max        = param->obj_num_max;
#ifdef MD_LIGHT_SWITCH
    md->lsd.open           = param->LSD_open;
#endif
    md->gmm.high_count     = md->roi_w * md->roi_h;
    md->gmm.low_count      = md->gmm.high_count / 50;
    md->clock.last_average = 0;
}

int md_set_param(struct md_object *md, const MI_MD_param_t *param)
{
    if (md_bad_magic(md, "IvaMD_SetAttr"))
        return MI_MD_RET_INVALID_PARAMETER;
    if (!param)
    {
        ALGO_ERR("Parameter is null!!!");
        return MI_MD_RET_INVALID_PARAMETER;
    }
    pthread_mutex_lock(&md->lock);
    apply_param(md, param);
    pthread_mutex_unlock(&md->lock);
    return 0;
}

int md_get_param(struct md_object *md, MI_MD_param_t *param)
{
    if (md_bad_magic(md, "IvaMD_GetAttr"))
        return MI_MD_RET_INVALID_PARAMETER;
    param->sensitivity = SENSITIVITY_MAX + 2 * DEVIATION_MIN - 2 * md->deviation;
    param->learn_rate  = md->learn_rate;
    param->md_thr      = md->alg == MDALG_MODE_FG ? (uint32_t)(md->gmm.block_ratio * 100.0f) : md->md_thr;
    param->obj_num_max = md->obj_num_max;
    return 0;
}

void md_set_time(struct md_object *md, uint32_t time_diff)
{
    pthread_mutex_lock(&md->lock);
    md->clock.time_diff = time_diff;
    pthread_mutex_unlock(&md->lock);
}

static void update_clock(struct md_object *md)
{
    struct md_clock *clock = &md->clock;

    if (md->frame < 2)
    {
        clock->frames  = 0;
        clock->sum     = 0;
        clock->average = 0;
        return;
    }
    clock->frames++;
    clock->sum += clock->time_diff;
    if (clock->frames == GMM_HISTORY)
    {
        clock->average = clock->sum / GMM_HISTORY;
        clock->frames  = 0;
        clock->sum     = 0;
    }
}

static int blend_background(struct md_object *md, uint16_t weight, struct ive_image *out)
{
    struct ive_add_ctrl add = {IVE_ADD_ROUNDING, weight, -weight};

    if (!weight)
        return ive_and(md->ive, &md->difference, &md->background, out);
    if (ive_add(md->ive, &md->current, &md->background, out, &add))
        return -1;
    return ive_and(md->ive, &md->difference, out, out);
}

static int update_background(struct md_object *md)
{
    struct ive_thresh_ctrl moving = {.mode = IVE_THRESH_BINARY, .low = DIFF_THRESH, .high = 0xff, .max = 0xff};
    struct ive_thresh_ctrl invert = {.mode = IVE_THRESH_BINARY, .min = 0xff};
    struct ive_sub_ctrl    sub    = {IVE_SUB_ABS};

    if (!md->fast_weight)
        return 0;
    if (ive_sub(md->ive, &md->current, &md->background, &md->difference, &sub)
        || ive_thresh(md->ive, &md->difference, &md->difference, &moving)
        || blend_background(md, md->slow_weight, &md->update)
        || ive_thresh(md->ive, &md->difference, &md->difference, &invert)
        || blend_background(md, md->fast_weight, &md->background)
        || ive_or(md->ive, &md->update, &md->background, &md->background))
        return -1;
    return 0;
}

void md_reset_current(struct md_object *md)
{
    memset(&md->current, 0, sizeof(md->current));
    md->current.type      = IVE_IMAGE_U8C1;
    md->current.stride[0] = md->stride;
    md->current.width     = md->stride;
    md->current.height    = md->height;
}

void md_sync_input(const struct md_object *md, const struct md_image *image)
{
    MI_SYS_FlushInvCache(image->virt, md->stride * md->height);
}

static int run_reference(struct md_object *md, const struct md_image *image)
{
    struct ive_thresh_ctrl copy = {.mode = IVE_THRESH_TRUNC, .low = 0xff};

    if (md->frame == 1)
        md_reset_current(md);
    md->current.phys[0] = image->phys;
    md->current.virt[0] = image->virt;

    md_sync_input(md, image);
    if (md->frame == 1)
        return ive_thresh(md->ive, &md->current, &md->background, &copy) ? -1 : 0;
    return update_background(md);
}

int md_run(struct md_object *md, const struct md_image *image)
{
    int ret;

    if (md_bad_magic(md, "IvaMD_Run"))
        return -1;
    pthread_mutex_lock(&md->lock);
    md->frame++;
    update_clock(md);
    if (md->alg == MDALG_MODE_FG)
        ret = gmm_run(md, image->virt);
    else if (md->alg == MDALG_MODE_SAD)
        ret = run_reference(md, image);
    else
    {
        ALGO_ERR("%s is not support!", "IvaMD_Run");
        ret = -1;
    }
    md->clock.last_average = md->clock.average;
    pthread_mutex_unlock(&md->lock);
    return ret;
}
