/*
 * Background subtraction with a mixture of Gaussians for every pixel. There are two methods: one with
 * a fixed number of modes (KaewTraKulPong and Bowden, 2001) and one that also adapts the number of
 * modes (Zivkovic, 2004). The second is chosen when both limits for the variance are given.
 */
#include <float.h>
#include <math.h>
#include "mve.h"

#define FOREGROUND 255
#define BACKGROUND 0
#define GRAY 1
#define RGB 3
#define MAX_VARIANCE 0xffffff

#define FIXED_HISTORY 200
#define FIXED_VARIANCE_THRESH 6.25f
#define FIXED_BG_RATIO 0.7f
#define FIXED_NOISE_SIGMA 15.0f
#define FIXED_INITIAL_WEIGHT 0.05f

#define ADAPTIVE_HISTORY 500
#define ADAPTIVE_BG_THRESH 16.0f
#define ADAPTIVE_MATCH_THRESH 9.0f
#define ADAPTIVE_BG_RATIO 0.9f
#define ADAPTIVE_INITIAL_VARIANCE 15.0f
#define ADAPTIVE_MAX_VARIANCE 75.0f
#define ADAPTIVE_MIN_VARIANCE 4.0f
#define ADAPTIVE_PRUNING 0.05f

/* A mode is a weight, the mean of every channel and a variance; the memory of the model has "modes" of them for every pixel. */
struct gmm
{
    int adaptive;
    int pixels;
    int channels;
    int modes;
    int frames;
    float rate;
    float variance_thresh;
    float bg_ratio;
    float initial_variance;
    float min_variance;
    float max_variance;
    float initial_key;
    float *keys;
    U8 *used;
};

static float from_q16(U32 value)
{
    return value / 65535.0;
}

static float from_q10(U32 value)
{
    return value / 1024.0;
}

static inline void swap_modes(float *a, float *b, int size)
{
    int i;

    for (i = 0; i < size; i++)
    {
        float value = a[i];

        a[i] = b[i];
        b[i] = value;
    }
}

static inline float distance_to(const float *mean, const U8 *pixel, int channels)
{
    float d = pixel[0] - mean[0], sum = d * d;
    int c;

    for (c = 1; c < channels; c++)
    {
        d = pixel[c] - mean[c];
        sum = fmaf(d, d, sum);
    }
    return sum;
}

/* SigmaStar's library sorts the modes by "keys" but does not move the keys with them. */
static inline U8 update_fixed(const struct gmm *gmm, float *model, float *keys, const U8 *pixel, int channels)
{
    int size = channels + 2, modes = gmm->modes;
    float total = 0, scale;
    int hit = -1, background_modes = -1;
    int c, i, k;

    for (k = 0; k < modes; k++)
    {
        float *mode = model + k * size;
        float *variance = &mode[size - 1];
        float weight = mode[0];
        float distance = distance_to(mode + 1, pixel, channels);

        total += weight;
        if (weight < FLT_EPSILON)
            break;
        if (!(distance < gmm->variance_thresh * *variance))
            continue;

        total -= weight;
        mode[0] = fmaf(gmm->rate, 1.0f - weight, weight);
        for (c = 0; c < channels; c++)
            mode[1 + c] = fmaf(gmm->rate, pixel[c] - mode[1 + c], mode[1 + c]);
        *variance = fmaf(gmm->rate, distance - *variance, *variance);
        if (!(*variance > gmm->min_variance))
            *variance = gmm->min_variance;
        keys[k] = weight / sqrt(*variance);
        for (i = k; i > 0 && keys[i - 1] < keys[i]; i--)
            swap_modes(model + i * size, model + (i - 1) * size, size);
        hit = i;
        for (; k < modes; k++)
            total += model[k * size];
        break;
    }

    if (hit < 0)
    {
        float *mode;

        hit = k < modes ? k : modes - 1;
        mode = model + hit * size;
        total = FIXED_INITIAL_WEIGHT - mode[0] + total;
        mode[0] = FIXED_INITIAL_WEIGHT;
        for (c = 0; c < channels; c++)
            mode[1 + c] = pixel[c];
        mode[size - 1] = gmm->initial_variance;
        keys[hit] = gmm->initial_key;
    }

    scale = 1.0f / total;
    total = 0;
    for (k = 0; k < modes; k++)
    {
        model[k * size] *= scale;
        keys[k] *= scale;
        total += model[k * size];
        if (background_modes < 0 && total > gmm->bg_ratio)
            background_modes = k + 1;
    }
    return hit < background_modes ? BACKGROUND : FOREGROUND;
}

static inline void add_mode(const struct gmm *gmm, float *model, U8 *used, const U8 *pixel, int channels)
{
    int size = channels + 2;
    int slot = *used < gmm->modes ? (*used)++ : gmm->modes - 1;
    float *mode = model + slot * size;
    int c, i;

    mode[0] = slot ? gmm->rate : 1.0f;
    for (i = 0; i < slot; i++)
        model[i * size] *= 1.0f - gmm->rate;
    for (c = 0; c < channels; c++)
        mode[1 + c] = pixel[c];
    mode[size - 1] = gmm->initial_variance;
    for (i = slot; i > 0 && !(model[(i - 1) * size] > gmm->rate); i--)
        swap_modes(model + i * size, model + (i - 1) * size, size);
}

static inline U8 update_adaptive(const struct gmm *gmm, float *model, U8 *used, const U8 *pixel, int channels)
{
    int size = channels + 2, remaining = *used;
    float rate = gmm->rate, pruning = rate * ADAPTIVE_PRUNING;
    float total = 0;
    U8 result = FOREGROUND;
    int matched = 0;
    int c, k;

    for (k = 0; k < remaining; k++)
    {
        float *mode = model + k * size;
        float *variance = &mode[size - 1];
        float weight = fmaf(1.0f - rate, mode[0], -pruning);
        int position = k;

        if (!matched)
        {
            float difference[RGB], distance;

            for (c = 0; c < channels; c++)
                difference[c] = mode[1 + c] - pixel[c];
            if (channels == GRAY)
                distance = difference[0] * difference[0];
            else
                distance = fmaf(difference[2], difference[2], fmaf(difference[0], difference[0], difference[1] * difference[1]));
            if (total < gmm->bg_ratio && distance < ADAPTIVE_BG_THRESH * *variance)
                result = BACKGROUND;
            if (distance < gmm->variance_thresh * *variance)
            {
                float share;

                weight += rate;
                share = rate / weight;
                for (c = 0; c < channels; c++)
                    mode[1 + c] = fmaf(-share, difference[c], mode[1 + c]);
                *variance = fmaf(share, distance - *variance, *variance);
                if (!(*variance > gmm->min_variance))
                    *variance = gmm->min_variance;
                if (!(*variance < gmm->max_variance))
                    *variance = gmm->max_variance;
                for (; position > 0 && !(model[(position - 1) * size] > weight); position--)
                    swap_modes(model + position * size, model + (position - 1) * size, size);
                matched = 1;
            }
        }
        if (weight < pruning)
        {
            weight = 0;
            remaining--;
        }
        model[position * size] = weight;
        total += weight;
    }

    total = 1.0f / total;
    for (k = 0; k < remaining; k++)
        model[k * size] *= total;
    if (!matched)
        add_mode(gmm, model, used, pixel, channels);
    return result;
}

static inline void run(const struct gmm *gmm, const U8 *src, U8 *fg, float *model, int channels)
{
    int step = gmm->modes * (channels + 2);
    int i;

    for (i = 0; i < gmm->pixels; i++, src += channels, model += step)
        fg[i] = gmm->adaptive ? update_adaptive(gmm, model, &gmm->used[i], src, channels) : update_fixed(gmm, model, gmm->keys + i * gmm->modes, src, channels);
}

/* The mean of the modes that together have the weight of the background. */
static inline void write_background(const struct gmm *gmm, U8 *bg, const float *model, int channels)
{
    int size = channels + 2;
    int c, i, k;

    for (i = 0; i < gmm->pixels; i++, bg += channels, model += gmm->modes * size)
    {
        int modes = gmm->adaptive ? gmm->used[i] : gmm->modes;
        float total = 0, sum[RGB] = {0};

        for (k = 0; k < modes && !(total > gmm->bg_ratio); k++)
        {
            total += model[k * size];
            for (c = 0; c < channels; c++)
                sum[c] = fmaf(model[k * size], model[k * size + 1 + c], sum[c]);
        }
        total = 1.0f / total;
        for (c = 0; c < channels; c++)
            bg[c] = (U32)((double)(sum[c] * total) + 0.5);
    }
}

static void configure_fixed(struct gmm *gmm, const MVE_GMM_CTRL_S *ctrl)
{
    float sigma = FIXED_NOISE_SIGMA;
    float weight = ctrl->u0q16InitWeight ? from_q16(ctrl->u0q16InitWeight) : FIXED_INITIAL_WEIGHT;

    if (ctrl->u22q10NoiseVar && ctrl->u22q10NoiseVar <= MAX_VARIANCE)
        sigma = from_q10(ctrl->u22q10NoiseVar);
    gmm->variance_thresh = ctrl->u8q8VarThr ? from_q16(ctrl->u8q8VarThr) : FIXED_VARIANCE_THRESH;
    gmm->bg_ratio = ctrl->u0q16BgRatio ? from_q16(ctrl->u0q16BgRatio) : FIXED_BG_RATIO;
    gmm->min_variance = sigma * sigma;
    gmm->initial_variance = (sigma + sigma) * (sigma + sigma);
    if (gmm->channels == RGB)
        gmm->initial_variance *= 3.0f;
    gmm->initial_key = gmm->channels == GRAY ? weight / 30.0f : weight / 51.96152422706631;
}

static void configure_adaptive(struct gmm *gmm, const MVE_GMM_CTRL_S *ctrl)
{
    gmm->variance_thresh = ADAPTIVE_MATCH_THRESH;
    gmm->bg_ratio = ADAPTIVE_BG_RATIO;
    gmm->initial_variance = ADAPTIVE_INITIAL_VARIANCE;
    gmm->max_variance = ctrl->u22q10MaxVar <= MAX_VARIANCE ? from_q10(ctrl->u22q10MaxVar) : ADAPTIVE_MAX_VARIANCE;
    gmm->min_variance = from_q10(ctrl->u22q10MinVar);
}

static struct gmm *create(struct mve *mve, const struct gmm *wanted)
{
    U32 size = wanted->adaptive ? MVE_ALIGN4(wanted->pixels) : wanted->pixels * wanted->modes * sizeof(float);
    struct gmm *gmm;

    free(mve->gmm);
    gmm = calloc(1, sizeof(*gmm) + size);
    mve->gmm = gmm;
    mve->gmm_size = gmm ? size : 0;
    if (!gmm)
        return NULL;
    if (mve->profile.data)
        mve->profile.data->work_buffer = mve->work_size + size;
    *gmm = *wanted;
    gmm->keys = (float *)(gmm + 1);
    gmm->used = (U8 *)(gmm + 1);
    return gmm;
}

static int matches(const struct gmm *gmm, const struct gmm *wanted)
{
    return gmm && gmm->adaptive == wanted->adaptive && gmm->pixels == wanted->pixels && gmm->channels == wanted->channels;
}

static void next_frame(struct gmm *gmm, U16 learn_rate)
{
    int history = gmm->adaptive ? ADAPTIVE_HISTORY : FIXED_HISTORY;
    int frames;

    if (gmm->frames < ADAPTIVE_HISTORY)
        gmm->frames++;
    frames = gmm->adaptive ? 2 * gmm->frames : gmm->frames;
    if (learn_rate)
        gmm->rate = from_q16(learn_rate);
    else
        gmm->rate = 1.0f / (float)(frames < history ? frames : history);
}

static int is_pixel_type(MVE_IMAGE_TYPE_E type)
{
    return type == MVE_IMAGE_TYPE_U8C1 || type == MVE_IMAGE_TYPE_U8C3_PACKAGE;
}

static const char *find_problem(const MVE_IMAGE_S *src, const MVE_IMAGE_S *fg, const MVE_IMAGE_S *bg)
{
    if (!mve_same_size(src, fg) || !mve_same_size(src, bg))
        return "Src/Fg/Bg format incompatible";
    if (!is_pixel_type(src->enType))
        return "Src format must be MVE_IMAGE_TYPE_U8C1 or MVE_IMAGE_TYPE_U8C3_PACKAGE";
    if (fg->enType != MVE_IMAGE_TYPE_U8C1)
        return "Fg format must be MVE_IMAGE_TYPE_U8C1";
    if (!is_pixel_type(bg->enType))
        return "Bg format must be MVE_IMAGE_TYPE_U8C1 or MVE_IMAGE_TYPE_U8C3_PACKAGE";
    if (src->enType == MVE_IMAGE_TYPE_U8C3_PACKAGE && bg->enType == MVE_IMAGE_TYPE_U8C1)
        return "Src/Bg format incompatible";
    return NULL;
}

/* The width is also used as the stride of all images, as in SigmaStar's library. */
MI_RET MI_MVE_GMM(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstFg, MVE_DST_IMAGE_S *pstBg, MVE_MEM_INFO_S *pstModel, MVE_GMM_CTRL_S *pstGmmCtrl, bool bInstant)
{
    struct mve *mve = pMveHandle;
    struct gmm wanted = {0};
    const char *problem;
    struct gmm *gmm;
    float *model;
    int modes;

    if (mve_enter(mve, "MI_MVE_GMM"))
        return MI_MVE_RET_INIT_ERROR;
    if (!pstFg || !pstModel || !pstBg || !pstGmmCtrl)
    {
        ALGO_ERR("Input arguments are NULL\n");
        return mve_fail(mve, "MI_MVE_GMM", MI_MVE_RET_INVALID_ADDRESS);
    }
    problem = find_problem(pstSrc, pstFg, pstBg);
    if (problem)
    {
        ALGO_ERR("%s\n", problem);
        return mve_fail(mve, "MI_MVE_GMM", MI_MVE_RET_INVALID_PARAMETER);
    }

    wanted.pixels = pstSrc->u16Width * pstSrc->u16Height;
    wanted.channels = pstSrc->enType == MVE_IMAGE_TYPE_U8C1 ? GRAY : RGB;
    wanted.modes = pstGmmCtrl->u8ModelNum == 3 ? 3 : 5;
    wanted.adaptive = pstGmmCtrl->u22q10MaxVar && pstGmmCtrl->u22q10MinVar;
    if (wanted.adaptive && pstGmmCtrl->u22q10MaxVar < pstGmmCtrl->u22q10MinVar)
    {
        U32 smaller = pstGmmCtrl->u22q10MaxVar;

        pstGmmCtrl->u22q10MaxVar = pstGmmCtrl->u22q10MinVar;
        pstGmmCtrl->u22q10MinVar = smaller;
    }
    gmm = mve->gmm;
    modes = matches(gmm, &wanted) ? gmm->modes : wanted.modes;
    if (pstModel->u32Size && pstModel->u32Size < wanted.pixels * modes * (wanted.channels + 2) * sizeof(float))
    {
        ALGO_ERR("The memory for the model is too small\n");
        return mve_fail(mve, "MI_MVE_GMM", MI_MVE_RET_INVALID_PARAMETER);
    }
    if (!matches(gmm, &wanted))
    {
        if (wanted.adaptive)
            configure_adaptive(&wanted, pstGmmCtrl);
        else
            configure_fixed(&wanted, pstGmmCtrl);
        gmm = create(mve, &wanted);
        if (!gmm)
            return mve_fail(mve, "MI_MVE_GMM", MI_MVE_RET_MALLOC_ERROR);
    }
    next_frame(gmm, pstGmmCtrl->u0q16LearnRate);

    model = (float *)pstModel->pu8VirAddr;
    if (gmm->channels == GRAY)
    {
        run(gmm, pstSrc->pu8Addr[0], pstFg->pu8Addr[0], model, GRAY);
        write_background(gmm, pstBg->pu8Addr[0], model, GRAY);
    }
    else
    {
        run(gmm, pstSrc->pu8Addr[0], pstFg->pu8Addr[0], model, RGB);
        write_background(gmm, pstBg->pu8Addr[0], model, RGB);
    }
    if (gmm->adaptive && gmm->frames == 1)
        memset(pstFg->pu8Addr[0], BACKGROUND, gmm->pixels);
    return MI_RET_SUCCESS;
}
