#include <string.h>

#include "mve_extra.h"

#define FOREGROUND        255
#define MAX_GAP           20
#define MAX_DENSITY       50
#define MAX_HOR_THRESHOLD 50
#define MAX_VER_THRESHOLD 64
#define SPARE_EDGES       8
#define MIN_LEAD          10

struct edge_list
{
    MI_U16 *at;
    int     count;
};

struct line_filter
{
    struct edge_list edges;
    struct edge_list kept;
};

static int prepare(struct mve_handle *mve, struct line_filter *f, int length)
{
    MI_U32 capacity = length + SPARE_EDGES;

    f->edges.at = mve_scratch(mve, 2 * capacity * sizeof(MI_U16));
    if (!f->edges.at)
        return MVE_ERR_NO_MEMORY;
    f->kept.at = f->edges.at + capacity;
    return MVE_OK;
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
    memcpy(list->at, from->at, count * sizeof(MI_U16));
    list->count = count;
}

static int span(const struct edge_list *list, int index)
{
    return (MI_U16)(list->at[index + 1] - list->at[index]);
}

static int find_edges(struct edge_list *edges, const MI_U8 *line, int step, int length)
{
    int i;

    edges->at[0] = 0;
    edges->at[1] = 0;
    edges->count = 2;
    for (i = 1; i < length; i++)
    {
        if (line[i * step] != line[(i - 1) * step])
            append(edges, i);
    }
    append(edges, length);
    return line[0] >> 7;
}

static void join_dense_runs(struct line_filter *f, int first, const MVE_IVE_LineFilterHorCtrl_t *ctrl)
{
    const struct edge_list *edges = &f->edges;
    struct edge_list *      kept  = &f->kept;
    int                     last  = edges->count - 1;
    int                     white = 0, black = 0;
    int                     start, i;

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

static void bridge_short_gaps(struct line_filter *f, int first, int threshold)
{
    const struct edge_list *kept   = &f->kept;
    struct edge_list *      result = &f->edges;
    int                     i;

    copy_head(result, kept, first + 2);
    for (i = first; i + 3 < kept->count; i += 2)
    {
        int lead = span(kept, i);
        int gap  = span(kept, i + 1);
        int next = span(kept, i + 2);

        if (gap < threshold && next > 2 * threshold && lead >= MIN_LEAD && lead < 3 * threshold)
        {
            result->at[result->count - 1] = kept->at[i + 3];
            continue;
        }
        append(result, kept->at[i + 2]);
        append(result, kept->at[i + 3]);
    }
    append_from(result, kept, i);
}

static void draw_row(MI_U8 *row, int width, const struct edge_list *runs, int first)
{
    int i;

    memset(row, 0, width);
    for (i = first; i + 1 < runs->count; i += 2)
        memset(row + runs->at[i], FOREGROUND, runs->at[i + 1] - runs->at[i]);
}

static MI_S32 filter_rows(struct mve_handle *mve, MI_IVE_Image_t *image, const MVE_IVE_LineFilterHorCtrl_t *ctrl)
{
    struct line_filter f;
    int                y, width;

    if (!image || !ctrl)
        return MVE_ERR_NOT_ALLOCATED;
    if (image->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!ctrl->u8GapMinLen || ctrl->u8GapMinLen > MAX_GAP || !ctrl->u8DensityThr || ctrl->u8DensityThr > MAX_DENSITY ||
        !ctrl->u8HorThr || ctrl->u8HorThr > MAX_HOR_THRESHOLD)
    {
        MVE_LOG("horizontal line filter parameters are out of range");
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (mve_lacks_data(image, 1))
        return MVE_ERR_NOT_ALLOCATED;

    width = image->u16Width;
    if (prepare(mve, &f, width))
        return MVE_ERR_NO_MEMORY;

    for (y = 0; width && y < image->u16Height; y++)
    {
        MI_U8 *row   = image->apu8VirAddr[0] + y * width;
        int    first = find_edges(&f.edges, row, 1, width);

        join_dense_runs(&f, first, ctrl);
        bridge_short_gaps(&f, first, ctrl->u8HorThr);
        draw_row(row, width, &f.edges, first);
    }
    return MVE_OK;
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

static void join_vertical_runs(struct line_filter *f, int first, int threshold)
{
    const struct edge_list *edges = &f->edges;
    struct edge_list *      kept  = &f->kept;
    int                     i;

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

static void draw_column(MI_U8 *column, int stride, const struct edge_list *runs, int first)
{
    MI_U8 value = FOREGROUND;
    int   i, y;

    for (i = first; i + 1 < runs->count; i++)
    {
        for (y = runs->at[i]; y < runs->at[i + 1]; y++)
            column[y * stride] = value;
        value = ~value;
    }
}

static MI_S32 filter_columns(struct mve_handle *mve, MI_IVE_Image_t *image, const MVE_IVE_LineFilterVerCtrl_t *ctrl)
{
    struct line_filter f;
    int                x, height;

    if (!image || !ctrl)
        return MVE_ERR_NOT_ALLOCATED;
    if (image->eType != E_MI_IVE_IMAGE_TYPE_U8C1)
        return MVE_ERR_ILLEGAL_PARAM;
    if (!ctrl->u8VerThr || ctrl->u8VerThr > MAX_VER_THRESHOLD)
    {
        MVE_LOG("vertical line filter threshold %d must be between 1 and %d", ctrl->u8VerThr, MAX_VER_THRESHOLD);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (mve_lacks_data(image, 1))
        return MVE_ERR_NOT_ALLOCATED;

    height = image->u16Height;
    if (prepare(mve, &f, height))
        return MVE_ERR_NO_MEMORY;

    for (x = 0; height && x < image->u16Width; x++)
    {
        MI_U8 *column = image->apu8VirAddr[0] + x;
        int    first  = find_edges(&f.edges, column, image->azu16Stride[0], height);

        join_vertical_runs(&f, first, ctrl->u8VerThr);
        draw_column(column, image->azu16Stride[0], &f.kept, first);
    }
    return MVE_OK;
}

MI_S32 MI_MVE_LineFilterHor(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst,
                            MVE_IVE_LineFilterHorCtrl_t *pstLineFilterHorCtrl, MI_BOOL bInstant)
{
    MI_IVE_Image_t *  images[] = {pstSrcDst};
    struct mve_packed packed;
    MI_S32            ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    ret = mve_pack(&packed, images, 1);
    if (ret)
        return ret;
    ret = filter_rows(mve, images[0], pstLineFilterHorCtrl);
    mve_unpack(&packed, 0);
    return ret;
}

MI_S32 MI_MVE_LineFilterVer(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrcDst,
                            MVE_IVE_LineFilterVerCtrl_t *pstLineFilterVerCtrl, MI_BOOL bInstant)
{
    MI_S32 ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);

    ret = filter_columns(mve, pstSrcDst, pstLineFilterVerCtrl);
    return ret;
}
