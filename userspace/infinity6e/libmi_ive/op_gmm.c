#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "mve_extra.h"

#define FOREGROUND   255
#define BACKGROUND   0
#define GRAY         1
#define RGB          3
#define MAX_VARIANCE 0xffffff
#define NO_MODE      (-1)

#define FIXED_HISTORY         200
#define FIXED_VARIANCE_THRESH 6.25f
#define FIXED_BG_RATIO        0.7f
#define FIXED_NOISE_SIGMA     15.0f
#define FIXED_INITIAL_WEIGHT  0.05f

#define ADAPTIVE_HISTORY          500
#define ADAPTIVE_BG_THRESH        16.0f
#define ADAPTIVE_MATCH_THRESH     9.0f
#define ADAPTIVE_BG_RATIO         0.9f
#define ADAPTIVE_INITIAL_VARIANCE 15.0f
#define ADAPTIVE_MAX_VARIANCE     75.0f
#define ADAPTIVE_MIN_VARIANCE     4.0f
#define ADAPTIVE_PRUNING          0.05f

enum gmm_kind
{
    GMM_FIXED,
    GMM_ADAPTIVE,
};

struct gmm_fixed
{
    float variance_thresh;
    float bg_ratio;
    float initial_variance;
    float min_variance;
    float initial_key;
};

struct gmm_adaptive
{
    float bg_ratio;
    float min_variance;
    float max_variance;
};

struct mve_gmm
{
    enum gmm_kind kind;
    int           width;
    int           height;
    int           pixels;
    int           channels;
    int           modes;
    int           frames;
    float         rate;
    union
    {
        struct gmm_fixed    fixed;
        struct gmm_adaptive adaptive;
    };
    union
    {
        float keys[1];
        MI_U8 used[1];
    };
};

struct sample
{
    float value[RGB];
};

static float from_q16(MI_U16 value)
{
    return (float)(value * (1.0 / 65535.0));
}

static float from_q10(MI_U32 value)
{
    return (float)(value / 1024.0);
}

struct plane
{
    MI_U8 *data;
    int    stride;
};

static MI_U8 to_byte(float value)
{
    return value > 0.0f ? (MI_U8)(MI_U32)value : 0;
}

static inline struct sample load_sample(const MI_U8 *pixel, int channels)
{
    struct sample s = {{0}};
    int           c;

    for (c = 0; c < channels; c++)
        s.value[c] = pixel[c];
    return s;
}

static inline float squared_length(const struct sample *d, int channels)
{
    if (channels == GRAY)
        return d->value[0] * d->value[0];
    return d->value[1] * d->value[1] + d->value[0] * d->value[0] + d->value[2] * d->value[2];
}

static inline void swap_records(float *a, float *b, int size)
{
    int i;

    for (i = 0; i < size; i++)
    {
        float value = a[i];

        a[i] = b[i];
        b[i] = value;
    }
}

static inline void write_background(MI_U8 *out, const float *model, int modes, float ratio, int channels)
{
    int           size  = channels + 2;
    float         total = 0.0f;
    struct sample sum   = {{0}};
    int           c, k;

    for (k = 0; k < modes; k++, model += size)
    {
        total += model[0];
        for (c = 0; c < channels; c++)
            sum.value[c] += model[0] * model[1 + c];
        if (total > ratio)
            break;
    }
    if (!modes)
    {
        memset(out, 0, channels);
        return;
    }
    if (channels == GRAY)
    {
        *out = (MI_U32)((double)(sum.value[0] / total) + 0.5);
        return;
    }
    total = 1.0f / total;
    for (c = 0; c < channels; c++)
        out[c] = to_byte(sum.value[c] * total + 0.5f);
}

static inline float add_weights(float total, const float *model, int first, int count, int size)
{
    if (size == GRAY + 2 && count - first > 4)
    {
        const float *m = model + first * size;

        total += (m[0] + m[2 * size]) + (m[size] + m[3 * size]);
        first += 4;
    }
    for (; first < count; first++)
        total += model[first * size];
    return total;
}

static inline MI_U8 update_fixed(struct mve_gmm *gmm, float *model, float *keys, const struct sample *x, int channels)
{
    const struct gmm_fixed *p     = &gmm->fixed;
    int                     size  = channels + 2;
    float                   total = 0.0f, scale;
    int                     hit = NO_MODE, first_foreground = NO_MODE;
    int                     c, i, k;

    for (k = 0; k < gmm->modes; k++)
    {
        float *       record = model + k * size;
        float         weight = record[0];
        float         before = total;
        float         distance;
        struct sample d;

        total += weight;
        if (weight < FLT_EPSILON)
            break;
        for (c = 0; c < channels; c++)
            d.value[c] = x->value[c] - record[1 + c];
        distance = squared_length(&d, channels);
        if (!(distance < p->variance_thresh * record[size - 1]))
            continue;

        for (c = 0; c < channels; c++)
            record[1 + c] += gmm->rate * d.value[c];
        record[size - 1] += (distance - record[size - 1]) * gmm->rate;
        if (record[size - 1] < p->min_variance)
            record[size - 1] = p->min_variance;
        record[0] = weight + (1.0f - weight) * gmm->rate;
        keys[k]   = (float)(weight / sqrt(record[size - 1]));

        for (i = k; i > 0 && keys[i - 1] < keys[i]; i--)
            swap_records(model + i * size, model + (i - 1) * size, size);
        hit   = i;
        total = add_weights(before, model, k, gmm->modes, size);
        break;
    }

    if (hit == NO_MODE)
    {
        float *record;

        hit       = k < gmm->modes ? k : gmm->modes - 1;
        record    = model + hit * size;
        total     = total + FIXED_INITIAL_WEIGHT - record[0];
        record[0] = FIXED_INITIAL_WEIGHT;
        memcpy(record + 1, x->value, channels * sizeof(float));
        record[size - 1] = p->initial_variance;
        keys[hit]        = p->initial_key;
    }

    scale = 1.0f / total;
    total = 0.0f;
    for (k = 0; k < gmm->modes; k++)
    {
        model[k * size] *= scale;
        keys[k] *= scale;
        total += model[k * size];
        if (first_foreground == NO_MODE && total > p->bg_ratio)
            first_foreground = k + 1;
    }
    return hit < first_foreground ? BACKGROUND : FOREGROUND;
}

static inline void insert_adaptive(const struct mve_gmm *gmm, float *model, MI_U8 *used, const struct sample *x,
                                   int channels)
{
    int    size  = channels + 2;
    int    slot  = *used < gmm->modes ? (*used)++ : gmm->modes - 1;
    float *added = model + slot * size;
    int    i;

    added[0] = slot ? gmm->rate : 1.0f;
    for (i = 0; i < slot; i++)
        model[i * size] *= 1.0f - gmm->rate;
    memcpy(added + 1, x->value, channels * sizeof(float));
    added[size - 1] = ADAPTIVE_INITIAL_VARIANCE;
    for (i = slot; i > 0 && !(gmm->rate < model[(i - 1) * size]); i--)
        swap_records(model + i * size, model + (i - 1) * size, size);
}

static inline MI_U8 update_adaptive(struct mve_gmm *gmm, float *model, MI_U8 *used, const struct sample *x,
                                    int channels)
{
    const struct gmm_adaptive *p         = &gmm->adaptive;
    int                        size      = channels + 2;
    float                      rate      = gmm->rate;
    float                      pruning   = rate * ADAPTIVE_PRUNING;
    float                      total     = 0.0f;
    int                        remaining = *used;
    int                        matched   = 0;
    MI_U8                      result    = FOREGROUND;
    int                        c, k;

    for (k = 0; k < remaining; k++)
    {
        float *record   = model + k * size;
        float *variance = &record[size - 1];
        float  weight   = (1.0f - rate) * record[0] - pruning;
        int    position = k;

        if (!matched)
        {
            struct sample d;
            float         distance;

            for (c = 0; c < channels; c++)
                d.value[c] = record[1 + c] - x->value[c];
            distance = squared_length(&d, channels);
            if (total < p->bg_ratio && distance < ADAPTIVE_BG_THRESH * *variance)
                result = BACKGROUND;
            if (distance < ADAPTIVE_MATCH_THRESH * *variance)
            {
                float share;

                weight += rate;
                share = rate / weight;
                for (c = 0; c < channels; c++)
                    record[1 + c] -= share * d.value[c];
                *variance += (distance - *variance) * share;
                if (*variance < p->min_variance)
                    *variance = p->min_variance;
                if (*variance > p->max_variance)
                    *variance = p->max_variance;
                for (; position > 0 && !(weight < model[(position - 1) * size]); position--)
                    swap_records(model + position * size, model + (position - 1) * size, size);
                matched = 1;
            }
        }
        if (weight < pruning)
        {
            weight = 0.0f;
            remaining--;
        }
        model[position * size] = weight;
        total += weight;
    }

    total = 1.0f / total;
    for (k = 0; k < remaining; k++)
        model[k * size] *= total;
    if (!matched)
        insert_adaptive(gmm, model, used, x, channels);
    return result;
}

static inline void run_fixed(struct mve_gmm *gmm, struct plane src, struct plane fg, struct plane bg, float *model,
                             int channels)
{
    int step = gmm->modes * (channels + 2);
    int x, y, i;

    for (i = 0, y = 0; y < gmm->height; y++, src.data += src.stride, fg.data += fg.stride)
    {
        for (x = 0; x < gmm->width; x++, i++)
        {
            struct sample s = load_sample(src.data + x * channels, channels);

            fg.data[x] = update_fixed(gmm, model + i * step, gmm->keys + i * gmm->modes, &s, channels);
        }
    }
    for (i = 0, y = 0; y < gmm->height; y++, bg.data += bg.stride)
    {
        for (x = 0; x < gmm->width; x++, i++)
            write_background(bg.data + x * channels, model + i * step, gmm->modes, gmm->fixed.bg_ratio, channels);
    }
}

static inline void run_adaptive(struct mve_gmm *gmm, struct plane src, struct plane fg, struct plane bg, float *model,
                                int channels)
{
    MI_U8 *mask = fg.data;
    int    step = gmm->modes * (channels + 2);
    int    x, y, i;

    for (i = 0, y = 0; y < gmm->height; y++, src.data += src.stride, fg.data += fg.stride)
    {
        for (x = 0; x < gmm->width; x++, i++)
        {
            struct sample s = load_sample(src.data + x * channels, channels);

            fg.data[x] = update_adaptive(gmm, model + i * step, &gmm->used[i], &s, channels);
        }
    }
    for (i = 0, y = 0; y < gmm->height; y++, bg.data += bg.stride)
    {
        for (x = 0; x < gmm->width; x++, i++)
            write_background(bg.data + x * channels, model + i * step, gmm->used[i], gmm->adaptive.bg_ratio, channels);
    }
    if (gmm->frames == 1)
        for (y = 0; y < gmm->height; y++)
            memset(mask + y * fg.stride, BACKGROUND, gmm->width);
}

static void configure_fixed(struct mve_gmm *gmm, const MI_IVE_GmmCtrl_t *ctrl)
{
    struct gmm_fixed *p              = &gmm->fixed;
    float             sigma          = FIXED_NOISE_SIGMA;
    float             initial_weight = FIXED_INITIAL_WEIGHT;

    if (ctrl->u22q10NoiseVar && ctrl->u22q10NoiseVar <= MAX_VARIANCE)
        sigma = from_q10(ctrl->u22q10NoiseVar);
    if (ctrl->u0q16InitWeight)
        initial_weight = from_q16(ctrl->u0q16InitWeight);

    p->variance_thresh  = ctrl->u8q8VarThr ? from_q16(ctrl->u8q8VarThr) : FIXED_VARIANCE_THRESH;
    p->bg_ratio         = ctrl->u0q16BgRatio ? from_q16(ctrl->u0q16BgRatio) : FIXED_BG_RATIO;
    p->min_variance     = sigma * sigma;
    p->initial_variance = p->min_variance * 4.0f;
    if (gmm->channels == GRAY)
    {
        p->initial_key = initial_weight * (1.0f / 30.0f);
    }
    else
    {
        p->initial_key = (float)(initial_weight * (1.0 / (30.0 * sqrt(3.0))));
        p->initial_variance *= RGB;
    }
}

static void configure_adaptive(struct mve_gmm *gmm, const MI_IVE_GmmCtrl_t *ctrl)
{
    struct gmm_adaptive *p = &gmm->adaptive;

    p->bg_ratio     = ctrl->u0q16BgRatio ? from_q16(ctrl->u0q16BgRatio) : ADAPTIVE_BG_RATIO;
    p->max_variance = ADAPTIVE_MAX_VARIANCE;
    if (ctrl->u22q10MaxVar <= MAX_VARIANCE)
        p->max_variance = from_q10(ctrl->u22q10MaxVar);
    p->min_variance = from_q10(ctrl->u22q10MinVar);
}

static int choose_modes(const MI_IVE_GmmCtrl_t *ctrl)
{
    return ctrl->u8ModelNum == 3 ? 3 : 5;
}

static size_t model_size(int pixels, int channels, int modes)
{
    return (size_t)pixels * modes * (channels + 2) * sizeof(float);
}

static MI_S32 find_or_create(struct mve_handle *mve, enum gmm_kind kind, const MI_IVE_Image_t *image, int channels,
                             const MI_IVE_GmmCtrl_t *ctrl, const MI_IVE_MemInfo_t *model, struct mve_gmm **found)
{
    struct mve_state *state = mve_state_get(mve);
    struct mve_gmm *  gmm;
    int               pixels = image->u16Width * image->u16Height;
    int               modes  = choose_modes(ctrl);
    int               fits;

    if (!state)
        return MVE_ERR_NO_MEMORY;
    gmm  = state->gmm;
    fits = gmm && gmm->kind == kind && gmm->pixels == pixels && gmm->channels == channels &&
           (kind == GMM_ADAPTIVE || gmm->modes == modes);
    if (fits)
        modes = gmm->modes;
    if (model->u32Size && model->u32Size < model_size(pixels, channels, modes))
    {
        MVE_LOG("%u bytes are too small for the model", model->u32Size);
        return MVE_ERR_ILLEGAL_PARAM;
    }

    if (!fits)
    {
        free(gmm);
        gmm = calloc(1, sizeof(*gmm) + pixels * (kind == GMM_FIXED ? modes * sizeof(float) : sizeof(MI_U8)));
        state->gmm = gmm;
        if (!gmm)
            return MVE_ERR_NO_MEMORY;
        gmm->kind     = kind;
        gmm->pixels   = pixels;
        gmm->channels = channels;
        gmm->modes    = modes;
        if (kind == GMM_FIXED)
            configure_fixed(gmm, ctrl);
        else
            configure_adaptive(gmm, ctrl);
    }
    gmm->width  = image->u16Width;
    gmm->height = image->u16Height;
    *found      = gmm;
    return MVE_OK;
}

static void advance_frame(struct mve_gmm *gmm, MI_U16 learn_rate)
{
    int history = gmm->kind == GMM_FIXED ? FIXED_HISTORY : ADAPTIVE_HISTORY;
    int frames;

    if (gmm->frames < 2 * ADAPTIVE_HISTORY)
        gmm->frames++;
    frames = gmm->kind == GMM_FIXED ? gmm->frames : 2 * gmm->frames;
    if (learn_rate)
        gmm->rate = from_q16(learn_rate);
    else
        gmm->rate = 1.0f / (float)(frames < history ? frames : history);
}

static struct plane image_plane(const MI_IVE_Image_t *image, int channels)
{
    struct plane plane = {image->apu8VirAddr[0], mve_row_length(image) * channels};

    return plane;
}

static MI_S32 check_images(const MI_IVE_Image_t *src, const MI_IVE_Image_t *fg, const MI_IVE_Image_t *bg)
{
    if (!mve_same_size(src, fg) || !mve_same_size(src, bg))
    {
        MVE_LOG("source, foreground and background must have the same size");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if ((src->eType != E_MI_IVE_IMAGE_TYPE_U8C1 && src->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE) ||
        (bg->eType != E_MI_IVE_IMAGE_TYPE_U8C1 && bg->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE) ||
        fg->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
    {
        MVE_LOG("source, foreground and background types %d, %d and %d are not supported", src->eType, fg->eType,
                bg->eType);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (src->eType == E_MI_IVE_IMAGE_TYPE_U8C3_PACKAGE && bg->eType == E_MI_IVE_IMAGE_TYPE_U8C1)
    {
        MVE_LOG("background of an RGB source must be RGB too");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    return MVE_OK;
}

static void order_variances(MI_IVE_GmmCtrl_t *ctrl)
{
    MI_U22Q10 smaller = ctrl->u22q10MaxVar;

    if (smaller >= ctrl->u22q10MinVar)
        return;
    ctrl->u22q10MaxVar = ctrl->u22q10MinVar;
    ctrl->u22q10MinVar = smaller;
}

MI_S32 MI_MVE_GMM_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg,
                        MI_IVE_DstImage_t *pstBg, MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstGmmCtrl,
                        MI_BOOL bInstant)
{
    enum gmm_kind   kind = GMM_FIXED;
    struct mve_gmm *gmm;
    struct plane    src, fg, bg;
    float *         model;
    MI_S32          ret;
    int             channels;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstFg || !pstBg || !pstModel || !pstGmmCtrl)
        return MVE_ERR_NOT_ALLOCATED;
    ret = check_images(pstSrc, pstFg, pstBg);
    if (ret)
        return ret;

    if (mve_lacks_data(pstSrc, 1) || mve_lacks_data(pstFg, 1) || mve_lacks_data(pstBg, 1) || !pstModel->pu8VirAddr)
        return MVE_ERR_NOT_ALLOCATED;

    channels = pstSrc->eType == E_MI_IVE_IMAGE_TYPE_U8C1 ? GRAY : RGB;
    if (pstGmmCtrl->u22q10MaxVar && pstGmmCtrl->u22q10MinVar)
    {
        kind = GMM_ADAPTIVE;
        order_variances(pstGmmCtrl);
    }
    ret = find_or_create(mve, kind, pstSrc, channels, pstGmmCtrl, pstModel, &gmm);
    if (ret)
        return ret;
    advance_frame(gmm, pstGmmCtrl->u0q16LearnRate);

    src   = image_plane(pstSrc, channels);
    fg    = image_plane(pstFg, GRAY);
    bg    = image_plane(pstBg, channels);
    model = (float *)pstModel->pu8VirAddr;
    if (kind == GMM_FIXED && channels == GRAY)
        run_fixed(gmm, src, fg, bg, model, GRAY);
    else if (kind == GMM_FIXED)
        run_fixed(gmm, src, fg, bg, model, RGB);
    else if (channels == GRAY)
        run_adaptive(gmm, src, fg, bg, model, GRAY);
    else
        run_adaptive(gmm, src, fg, bg, model, RGB);
    return MVE_OK;
}

MI_S32 MI_MVE_GMM(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg,
                  MI_IVE_DstImage_t *pstBg, MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstGmmCtrl,
                  MI_BOOL bInstant)
{
    MI_S32 ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    mve_image_to_cpu(pstSrc);
    ret = MI_MVE_GMM_PureC(mve, pstSrc, pstFg, pstBg, pstModel, pstGmmCtrl, bInstant);
    mve_mark_cpu(pstFg);
    mve_mark_cpu(pstBg);
    return ret;
}
