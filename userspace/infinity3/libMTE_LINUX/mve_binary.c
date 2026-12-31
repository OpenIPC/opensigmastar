/* Adaptive and Otsu's threshold, and filters for the lines of black and white images. */
#include <math.h>
#include "mve.h"

#define WHITE 255

static MI_RET refuse(struct mve *mve, const char *function, const char *message)
{
    ALGO_ERR("%s\n", message);
    return mve_fail(mve, function, MI_MVE_RET_INVALID_PARAMETER);
}

static int bad_stride(U16 stride, U16 width)
{
    return stride < width || stride % 16;
}

static const char *adp_thresh_problem(const MVE_IMAGE_S *src, const MVE_IMAGE_S *integ, const MVE_IMAGE_S *dst, const MVE_ADP_THRESH_CTRL_S *ctrl)
{
    int width = src->u16Width, height = src->u16Height;
    int two_x = 2 * ctrl->u8HalfMaskx, two_y = 2 * ctrl->u8HalfMasky;

    if (src->enType != MVE_IMAGE_TYPE_U8C1)
        return "Source format must be MVE_IMAGE_TYPE_U8C1.";
    if (width < two_x + 2 || height < two_y + 2 || width + two_x > 2048 || width % 16 || height + two_y > 2048)
        return "Source Information Error";
    if (bad_stride(src->u16Stride[0], width) || bad_stride(integ->u16Stride[0], width) || bad_stride(dst->u16Stride[0], width))
        return "Parameter Stride Info Error";
    if (ctrl->u8RateThr < 1 || ctrl->u8RateThr > 20)
        return "Parameter u8RateThr Error";
    if (ctrl->u8HalfMaskx < 1 || ctrl->u8HalfMaskx > 40)
        return "Parameter u8HalfMaskx Error";
    if (ctrl->u8HalfMasky < 1 || ctrl->u8HalfMasky > 40)
        return "Parameter u8HalfMasky Error";
    if (ctrl->s16Offset < -128 || ctrl->s16Offset > 127)
        return "Parameter s8Offset Error";
    return ctrl->u8ValueThr ? NULL : "Parameter u8ValueThr Error";
}

/* White where the mean of the window, in tenths of u8RateThr, is below the pixel plus the offset. */
MI_RET MI_MVE_AdpThresh(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_SRC_IMAGE_S *pstInteg, MVE_DST_IMAGE_S *pstDst, MVE_ADP_THRESH_CTRL_S *pstAdpThrCtrl, bool bInstant)
{
    const U32 *integ = (const U32 *)pstInteg->pu8Addr[0];
    int width = pstSrc->u16Width, height = pstSrc->u16Height, stride = pstInteg->u16Stride[0];
    int half_x = pstAdpThrCtrl->u8HalfMaskx, half_y = pstAdpThrCtrl->u8HalfMasky;
    const char *problem;
    int x, y;

    if (mve_enter(pMveHandle, "MI_MVE_AdpThresh"))
        return MI_MVE_RET_INIT_ERROR;
    problem = adp_thresh_problem(pstSrc, pstInteg, pstDst, pstAdpThrCtrl);
    if (problem)
        return refuse(pMveHandle, "MI_MVE_AdpThresh", problem);

    memset(pstDst->pu8Addr[0], 0, height * pstDst->u16Stride[0]);
    for (y = 0; y < height; y++)
    {
        const U8 *src = pstSrc->pu8Addr[0] + y * pstSrc->u16Stride[0];
        U8 *dst = pstDst->pu8Addr[0] + y * pstDst->u16Stride[0];
        int top = y > half_y ? y - half_y : 0;
        int bottom = y + half_y < height ? y + half_y : height - 1;
        const U32 *above = top ? integ + (top - 1) * stride : NULL;
        const U32 *last = integ + bottom * stride;

        for (x = 0; x < width; x++)
        {
            int left = x > half_x ? x - half_x : 0;
            int right = x + half_x < width ? x + half_x : width - 1;
            U32 sum = last[right];
            int limit = (src[x] + pstAdpThrCtrl->s16Offset) * (right - left + 1) * (bottom - top + 1) * 10;

            if (left)
                sum -= last[left - 1];
            if (above)
                sum -= above[right];
            if (left && above)
                sum += above[left - 1];
            if ((S32)(sum * pstAdpThrCtrl->u8RateThr) < limit || src[x] >= pstAdpThrCtrl->u8ValueThr)
                dst[x] = WHITE;
        }
    }
    return MI_RET_SUCCESS;
}

/* Marks the lines on which the colour changes at least "threshold" times. */
static void mark_busy_lines(U8 *marks, const U8 *data, int lines, int line_step, int length, int pixel_step, int threshold)
{
    int i, k;

    for (i = 0; i < lines; i++, data += line_step)
    {
        int changes = 0;

        for (k = 1; k < length; k++)
            changes += data[k * pixel_step] != data[(k - 1) * pixel_step];
        if (changes >= threshold)
            marks[i] = 1;
    }
}

static MI_RET prepare_marks(struct mve *mve, MVE_DST_MEM_INFO_S *memory, U32 lines)
{
    if (!memory || !memory->pu8VirAddr || memory->u32Size < lines)
    {
        ALGO_ERR("Invalid data pointer or size\n");
        return mve_fail(mve, "MI_MVE_BinaryAlterTimes", MI_MVE_RET_INVALID_ADDRESS);
    }
    memset(memory->pu8VirAddr, 0, memory->u32Size);
    return MI_RET_SUCCESS;
}

MI_RET MI_MVE_BinaryAlterTimes(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_MEM_INFO_S *pstHor, MVE_DST_MEM_INFO_S *pstVer, MVE_BINARY_ALTER_TIMES_CTRL_S *pstCtrl, bool bInstant)
{
    const char *message = NULL;
    const U8 *data;
    int width, height, stride;
    MI_RET ret;

    if (mve_enter(pMveHandle, "MI_MVE_BinaryAlterTimes"))
        return MI_MVE_RET_INIT_ERROR;
    if (!pstSrc || !pstSrc->pu8Addr[0])
    {
        ALGO_ERR("MVE_IMAGE_S is NULL\n");
        return mve_fail(pMveHandle, "MI_MVE_BinaryAlterTimes", MI_MVE_RET_INVALID_ADDRESS);
    }
    if (pstSrc->enType != MVE_IMAGE_TYPE_U8C1)
        message = "Source format must be MVE_IMAGE_TYPE_U8C1.";
    else if (pstCtrl->enMode > MVE_BINARY_ALTER_TIMES_MODE_VER)
        message = "Operation mode is not supported";
    if (message)
    {
        ALGO_ERR("%s\n", message);
        return mve_fail(pMveHandle, "MI_MVE_BinaryAlterTimes", MI_MVE_RET_NOT_SUPPORT);
    }

    data = pstSrc->pu8Addr[0];
    width = pstSrc->u16Width;
    height = pstSrc->u16Height;
    stride = pstSrc->u16Stride[0];
    if (pstCtrl->enMode != MVE_BINARY_ALTER_TIMES_MODE_VER)
    {
        ret = prepare_marks(pMveHandle, pstHor, height);
        if (ret)
            return ret;
        mark_busy_lines(pstHor->pu8VirAddr, data, height, stride, width, 1, pstCtrl->u16HorThr);
    }
    if (pstCtrl->enMode != MVE_BINARY_ALTER_TIMES_MODE_HOR)
    {
        ret = prepare_marks(pMveHandle, pstVer, width);
        if (ret)
            return ret;
        mark_busy_lines(pstVer->pu8VirAddr, data, width, 1, height, stride, pstCtrl->u16VerThr);
    }
    return MI_RET_SUCCESS;
}

/*
 * The lines of a black and white image are handled as lists of the positions where the colour changes.
 * A list starts with two zeros, so that the runs of white pixels begin at the even entries, or at the
 * odd ones when the first pixel is white; "first" is 0 or 1 accordingly.
 */
struct edge_list
{
    U16 *at;
    int count;
};

struct line_filter
{
    struct edge_list edges;
    struct edge_list kept;
};

static int make_lists(struct mve *mve, const char *function, struct line_filter *filter, int length)
{
    int capacity = length + 8;

    if (mve_work_buffer(mve, 2 * capacity * sizeof(U16)))
    {
        mve_fail(mve, function, MI_MVE_RET_MALLOC_ERROR);
        return -1;
    }
    filter->edges.at = (U16 *)mve->work;
    filter->kept.at = filter->edges.at + capacity;
    return 0;
}

static void append(struct edge_list *list, int position)
{
    list->at[list->count++] = position;
}

static void append_from(struct edge_list *list, const struct edge_list *from, int index)
{
    while (index < from->count)
        append(list, from->at[index++]);
}

static void copy_head(struct edge_list *list, const struct edge_list *from, int count)
{
    memcpy(list->at, from->at, count * sizeof(U16));
    list->count = count;
}

static int span(const struct edge_list *list, int index)
{
    return (U16)(list->at[index + 1] - list->at[index]);
}

static int find_edges(struct edge_list *edges, const U8 *line, int step, int length)
{
    int i;

    edges->at[0] = 0;
    edges->at[1] = 0;
    edges->count = 2;
    for (i = 1; i < length; i++)
        if (line[i * step] != line[(i - 1) * step])
            append(edges, i);
    append(edges, length);
    return line[0] >> 7;
}

/* Joins white runs with gaps shorter than u8GapMinLen and drops the groups that are not dense enough. */
static void join_dense_runs(struct line_filter *filter, int first, const MVE_LINE_FILTER_HOR_CTRL_S *ctrl)
{
    const struct edge_list *edges = &filter->edges;
    struct edge_list *kept = &filter->kept;
    int last = edges->count - 1;
    int white = 0, black = 0;
    int start, i;

    copy_head(kept, edges, first + 2);
    start = kept->at[first + 1];
    for (i = first; i + 2 <= last; i += 2)
    {
        int gap = span(edges, i + 1);

        white += span(edges, i);
        if (gap < ctrl->u8GapMinLen)
        {
            black += gap;
            continue;
        }
        if (white > 1 && 10 * (white + black) <= ctrl->u8DensityThr * white)
        {
            append(kept, start);
            append(kept, edges->at[i + 1]);
        }
        start = edges->at[i + 2];
        white = 0;
        black = 0;
    }
    if (i == last - 1)
    {
        white += span(edges, i);
        if (10 * (white + black) <= ctrl->u8DensityThr * white)
            append(kept, start);
        append(kept, edges->at[last]);
    }
    else if (black)
    {
        int length = white + black - span(edges, last - 1);

        if (length > 1 && 10 * length <= ctrl->u8DensityThr * white)
        {
            append(kept, start);
            append(kept, edges->at[last - 1]);
        }
        append(kept, edges->at[last]);
    }
}

static void bridge_short_gaps(struct line_filter *filter, int first, int threshold)
{
    const struct edge_list *kept = &filter->kept;
    struct edge_list *result = &filter->edges;
    int i;

    copy_head(result, kept, first + 2);
    for (i = first; i + 3 < kept->count; i += 2)
    {
        int before = span(kept, i), gap = span(kept, i + 1), after = span(kept, i + 2);

        if (gap < threshold && after > 2 * threshold && before >= 10 && before < 3 * threshold)
        {
            result->at[result->count - 1] = kept->at[i + 3];
            continue;
        }
        append(result, kept->at[i + 2]);
        append(result, kept->at[i + 3]);
    }
    append_from(result, kept, i);
}

/* The width is also used as the stride, as in SigmaStar's library. */
MI_RET MI_MVE_LineFilterHor(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstSrcDst, MVE_LINE_FILTER_HOR_CTRL_S *pstLineFilterHorCtrl, bool bInstant)
{
    const MVE_LINE_FILTER_HOR_CTRL_S *ctrl = pstLineFilterHorCtrl;
    struct line_filter filter;
    int width = pstSrcDst->u16Width;
    int i, y;

    if (mve_enter(pMveHandle, "MI_MVE_LineFilterHor"))
        return MI_MVE_RET_INIT_ERROR;
    if (pstSrcDst->enType != MVE_IMAGE_TYPE_U8C1)
        return refuse(pMveHandle, "MI_MVE_LineFilterHor", "Source format must be MVE_IMAGE_TYPE_U8C1.");
    if (ctrl->u8GapMinLen < 1 || ctrl->u8GapMinLen > 20 || ctrl->u8DensityThr < 1 || ctrl->u8DensityThr > 50 || ctrl->u8HorThr < 1 || ctrl->u8HorThr > 50)
        return refuse(pMveHandle, "MI_MVE_LineFilterHor", "Input parameter error.");
    if (make_lists(pMveHandle, "MI_MVE_LineFilterHor", &filter, width))
        return MI_MVE_RET_MALLOC_ERROR;

    for (y = 0; y < pstSrcDst->u16Height && width; y++)
    {
        U8 *row = pstSrcDst->pu8Addr[0] + y * width;
        int first = find_edges(&filter.edges, row, 1, width);

        join_dense_runs(&filter, first, ctrl);
        bridge_short_gaps(&filter, first, ctrl->u8HorThr);
        memset(row, 0, width);
        for (i = first; i + 1 < filter.edges.count; i += 2)
            memset(row + filter.edges.at[i], WHITE, filter.edges.at[i + 1] - filter.edges.at[i]);
    }
    return MI_RET_SUCCESS;
}

static int joins_vertically(int before, int gap, int after, int threshold)
{
    if (gap >= threshold)
        return 0;
    if (after >= 7 && after <= 24 && before <= 11)
        return 1;
    if (gap < threshold - 1 && after <= 10 && before <= 10 && before + after <= 15)
        return 1;
    return after <= 7 && before <= 7;
}

static void join_vertical_runs(struct line_filter *filter, int first, int threshold)
{
    const struct edge_list *edges = &filter->edges;
    struct edge_list *kept = &filter->kept;
    int i;

    copy_head(kept, edges, first + 2);
    for (i = first; i + 3 < edges->count; i += 2)
    {
        if (joins_vertically(span(edges, i), span(edges, i + 1), span(edges, i + 2), threshold))
        {
            kept->at[kept->count - 1] = edges->at[i + 3];
            continue;
        }
        append(kept, edges->at[i + 2]);
        append(kept, edges->at[i + 3]);
    }
    append_from(kept, edges, i);
}

MI_RET MI_MVE_LineFilterVer(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstSrcDst, MVE_LINE_FILTER_VER_CTRL_S *pstLineFilterVerCtrl, bool bInstant)
{
    struct line_filter filter;
    int height = pstSrcDst->u16Height, stride = pstSrcDst->u16Stride[0];
    int i, x, y;

    if (mve_enter(pMveHandle, "MI_MVE_LineFilterVer"))
        return MI_MVE_RET_INIT_ERROR;
    if (pstSrcDst->enType != MVE_IMAGE_TYPE_U8C1)
        return refuse(pMveHandle, "MI_MVE_LineFilterVer", "Source format must be MVE_IMAGE_TYPE_U8C1.");
    if (pstLineFilterVerCtrl->u8VerThr < 1 || pstLineFilterVerCtrl->u8VerThr > 64)
        return refuse(pMveHandle, "MI_MVE_LineFilterVer", "Input parameter error.");
    if (make_lists(pMveHandle, "MI_MVE_LineFilterVer", &filter, height))
        return MI_MVE_RET_MALLOC_ERROR;

    for (x = 0; x < pstSrcDst->u16Width && height; x++)
    {
        U8 *column = pstSrcDst->pu8Addr[0] + x;
        int first = find_edges(&filter.edges, column, stride, height);
        U8 value = WHITE;

        join_vertical_runs(&filter, first, pstLineFilterVerCtrl->u8VerThr);
        for (i = first; i + 1 < filter.kept.count; i++, value = ~value)
            for (y = filter.kept.at[i]; y < filter.kept.at[i + 1]; y++)
                column[y * stride] = value;
    }
    return MI_RET_SUCCESS;
}

/* Blackens the white runs whose length is not allowed. Pixels with the value 1 become white. */
static void remove_runs(U8 *line, int step, int count, int shortest, int longest)
{
    int i, k, length = 0;

    for (i = 0; i <= count; i++)
    {
        U8 *pixel = line + i * step;

        if (i < count && *pixel == WHITE)
        {
            length++;
            continue;
        }
        if (length < shortest || length > longest)
            for (k = 1; k <= length; k++)
                pixel[-k * step] = 0;
        if (i < count && *pixel == 1)
            *pixel = WHITE;
        length = 0;
    }
}

static const char *noise_problem(const MVE_IMAGE_S *image, int shortest, int longest)
{
    if (image->enType != MVE_IMAGE_TYPE_U8C1)
        return "Source format must be MVE_IMAGE_TYPE_U8C1.";
    return shortest < 1 || shortest > 100 || longest < 1 || longest > 100 ? "Input parameter error." : NULL;
}

MI_RET MI_MVE_NoiseRemoveHor(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstSrcDst, MVE_NOISE_REMOVE_HOR_CTRL_S *pstNoiseRemoveHorCtrl, bool bInstant)
{
    int shortest = pstNoiseRemoveHorCtrl->u8HorThr, longest = pstNoiseRemoveHorCtrl->u8HorThrMax;
    const char *problem;
    int y;

    if (mve_enter(pMveHandle, "MI_MVE_NoiseRemoveHor"))
        return MI_MVE_RET_INIT_ERROR;
    problem = noise_problem(pstSrcDst, shortest, longest);
    if (problem)
        return refuse(pMveHandle, "MI_MVE_NoiseRemoveHor", problem);
    for (y = 0; y < pstSrcDst->u16Height; y++)
        remove_runs(pstSrcDst->pu8Addr[0] + y * pstSrcDst->u16Stride[0], 1, pstSrcDst->u16Width, shortest, longest);
    return MI_RET_SUCCESS;
}

/* The only function that neither checks the handle nor counts the call. */
MI_RET MI_MVE_NoiseRemoveVer(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstSrcDst, MVE_NOISE_REMOVE_VER_CTRL_S *pstNoiseRemoveVerCtrl, bool bInstant)
{
    int shortest = pstNoiseRemoveVerCtrl->u8VerThr, longest = pstNoiseRemoveVerCtrl->u8VerThrMax;
    const char *problem = noise_problem(pstSrcDst, shortest, longest);
    int x;

    if (problem)
        return refuse(pMveHandle, "MI_MVE_NoiseRemoveVer", problem);
    for (x = 0; x < pstSrcDst->u16Width; x++)
        remove_runs(pstSrcDst->pu8Addr[0] + x, pstSrcDst->u16Stride[0], pstSrcDst->u16Height, shortest, longest);
    return MI_RET_SUCCESS;
}

/*
 * Otsu's method: the threshold with the largest variance between the two classes. As in SigmaStar's
 * library an image without a pixel of value 0 gets the threshold 0, because the mean of the empty
 * first class is 0 / 0 and stays "not a number".
 */
static double otsu_threshold(const int *hist, int pixels)
{
    double scale = 1.0 / pixels;
    double sum = 0, mean = 0, weight = 0, best = 0, threshold = 0;
    int i;

    for (i = 0; i < 256; i++)
        sum = fma(i + 1, hist[i], sum);
    sum *= scale;
    for (i = 0; i < 256; i++)
    {
        double part = hist[i] * scale;
        double above = fma(mean, weight, (i + 1) * part);
        double rest, difference, variance;

        weight += part;
        rest = 1.0 - weight;
        mean = above / weight;
        difference = mean - fma(-weight, mean, sum) / rest;
        variance = difference * (weight * rest * difference);
        if (variance > best)
        {
            best = variance;
            threshold = i;
        }
    }
    return threshold;
}

/* The width is also used as the stride, as in SigmaStar's library. */
MI_RET MI_MVE_Otsu(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstDst, U8 *pu8Thr)
{
    const U8 *src = pstSrc->pu8Addr[0];
    U8 *dst = pstDst->pu8Addr[0];
    int pixels = pstSrc->u16Width * pstSrc->u16Height;
    int hist[256] = {0};
    int threshold;
    int i;

    if (mve_enter(pMveHandle, "MI_MVE_Otsu"))
        return MI_MVE_RET_INIT_ERROR;
    if (!src || !dst)
    {
        ALGO_ERR("Buf is NULL\n");
        return mve_fail(pMveHandle, "MI_MVE_Otsu", MI_MVE_RET_MALLOC_ERROR);
    }
    if (!mve_same_size(pstSrc, pstDst))
        return refuse(pMveHandle, "MI_MVE_Otsu", "Source/Destination format incompatible.");
    for (i = 0; i < pixels; i++)
        hist[src[i]]++;
    threshold = otsu_threshold(hist, pixels);
    *pu8Thr = threshold;
    for (i = 0; i < pixels; i++)
        dst[i] = src[i] > threshold ? WHITE : 0;
    return MI_RET_SUCCESS;
}
