#include <stdlib.h>
#include <string.h>

#include "mve_extra.h"
#ifdef CHIP_IFORD
#include "mi_sys.h"
#endif

#define PIXEL_WEAK      0
#define PIXEL_NONE      1
#define PIXEL_STRONG    2
#define NEIGHBOURS      8
#define TANGENT_SHIFT   15
#define TANGENT_22_5    13573
#define MAGNITUDE_ROWS  3
#define GRADIENT_PLANES 2

/* SigmaStar's iford library takes the magnitudes of the row above and leaves the second row of the picture out */
#ifdef CHIP_IFORD
#define MAGNITUDE_LAG 1
#else
#define MAGNITUDE_LAG 0
#endif

struct canny_stack
{
    MI_U32 count;
    MI_U32 reserved[3];
    MI_U8 *points[];
};

struct edge_tracker
{
    struct canny_stack *stack;
    MI_U32              capacity;
    MI_U32              count;
};

struct edge_rows
{
    const MI_S16 *dx;
    const MI_S16 *dy;
    const MI_S32 *above;
    const MI_S32 *here;
    const MI_S32 *below;
    const MI_U8 * found;
    MI_U8 *       edge;
};

static const MI_IVE_FilterCtrl_t gaussian = {
    .as8Mask = {3, 6, 9, 6, 3, 6, 15, 18, 15, 6, 9, 18, 24, 18, 9, 6, 15, 18, 15, 6, 3, 6, 9, 6, 3},
    .u8Norm  = 8,
};

static int row_step(const MI_IVE_Image_t *image)
{
    return image->azu16Stride[0] > image->u16Width ? image->azu16Stride[0] : image->u16Width;
}

static MI_U32 entries_after_header(const MI_IVE_MemInfo_t *memory)
{
    if (memory->u32Size < sizeof(struct canny_stack))
        return 0;
    return (memory->u32Size - sizeof(struct canny_stack)) / sizeof(MI_U8 *);
}

static int has_room_for(const MI_IVE_MemInfo_t *memory, MI_U32 count)
{
    return (MI_S32)(memory->u32Size - sizeof(struct canny_stack)) >= (MI_S32)count;
}

static int push(struct edge_tracker *tracker, MI_U8 *point)
{
    if (tracker->count == tracker->capacity)
        return MVE_ERR_NO_MEMORY;
    *point                                    = PIXEL_STRONG;
    tracker->stack->points[tracker->count++] = point;
    return MVE_OK;
}

static int is_local_maximum(const struct edge_rows *r, int x)
{
    MI_S32 magnitude = r->here[x];
    MI_U32 width     = abs(r->dx[x]);
    MI_U32 height    = (MI_U32)abs(r->dy[x]) << TANGENT_SHIFT;
    MI_U32 gentle    = width * TANGENT_22_5;
    MI_U32 steep     = gentle + (width << (TANGENT_SHIFT + 1));
    int    slant;

    if (height < gentle)
        return magnitude > r->here[x - 1] && magnitude >= r->here[x + 1];
    if ((MI_S32)height > (MI_S32)steep)
        return magnitude > r->above[x] && magnitude >= r->below[x];
    slant = (r->dx[x] ^ r->dy[x]) < 0 ? -1 : 1;
    return magnitude > r->above[x - slant] && magnitude > r->below[x + slant];
}

static int classify_row(struct edge_tracker *tracker, const struct edge_rows *r, int width,
                        const MI_IVE_CannyHysEdgeCtrl_t *ctrl)
{
    int previous_is_strong = 0;
    int x;

    for (x = 1; x < width - 1; x++)
    {
        if (r->here[x] <= ctrl->u16LowThr || !is_local_maximum(r, x))
        {
            r->edge[x]         = PIXEL_NONE;
            previous_is_strong = 0;
        }
        else if (previous_is_strong || r->here[x] <= ctrl->u16HighThr || r->found[x] == PIXEL_STRONG)
        {
            r->edge[x] = PIXEL_WEAK;
        }
        else
        {
            if (push(tracker, &r->edge[x]))
                return MVE_ERR_NO_MEMORY;
            previous_is_strong = 1;
        }
    }
    return MVE_OK;
}

static void compute_magnitude(MI_S32 *magnitude, const MI_S16 *dx, const MI_S16 *dy, int width)
{
    int x;

    for (x = 0; x < width; x++)
        magnitude[x] = abs(dx[x]) + abs(dy[x]);
}

static MI_S32 classify_edges(MI_IVE_Image_t *edge, const MI_IVE_MemInfo_t *stack, const MI_S16 *dx, const MI_S16 *dy,
                             MI_S32 *magnitudes, const MI_IVE_CannyHysEdgeCtrl_t *ctrl)
{
    int                 width = edge->u16Width, height = edge->u16Height, step = row_step(edge);
    MI_U8 *             data    = edge->apu8VirAddr[0];
    MI_S32 *            above   = magnitudes;
    MI_S32 *            here    = above + width;
    MI_S32 *            below   = here + width;
    struct edge_tracker tracker = {(struct canny_stack *)stack->pu8VirAddr, entries_after_header(stack), 0};
    int                 y;

    memset(above, 0, width * sizeof(*above));
    memset(data, PIXEL_NONE, width);
    memset(data + (height - 1) * step, PIXEL_NONE, width);
    if (height > 2)
        compute_magnitude(here, dx + width, dy + width, width);

    for (y = 1 + MAGNITUDE_LAG; y < height - 1; y++)
    {
        struct edge_rows rows = {
            .dx    = dx + y * width,
            .dy    = dy + y * width,
            .above = above,
            .here  = here,
            .below = below,
            .found = data + (y - 1) * step,
            .edge  = data + y * step,
        };

        compute_magnitude(below, rows.dx + (1 - MAGNITUDE_LAG) * width, rows.dy + (1 - MAGNITUDE_LAG) * width, width);
        rows.edge[0]         = PIXEL_NONE;
        rows.edge[width - 1] = PIXEL_NONE;
        if (!has_room_for(stack, width + tracker.count) || classify_row(&tracker, &rows, width, ctrl))
            return MVE_ERR_NO_MEMORY;

        below = above;
        above = here;
        here  = (MI_S32 *)rows.below;
    }
    tracker.stack->count = tracker.count;
    return MVE_OK;
}

static MI_S32 compute_gradient(struct mve_handle *mve, MI_IVE_Image_t *src, const MI_IVE_CannyHysEdgeCtrl_t *ctrl,
                               MI_IVE_SobelOutCtrl_e direction, MI_BOOL instant)
{
    MI_IVE_SobelCtrl_t sobel  = {.eOutCtrl = direction};
    MI_IVE_Image_t     output = {
        .eType          = E_MI_IVE_IMAGE_TYPE_S16C1,
        .aphyPhyAddr[0] = ctrl->stMem.phyPhyAddr,
        .apu8VirAddr[0] = ctrl->stMem.pu8VirAddr,
        .azu16Stride[0] = src->u16Width,
        .u16Width       = src->u16Width,
        .u16Height      = src->u16Height,
    };
    MI_IVE_Image_t horizontal = output;
    MI_IVE_Image_t vertical   = output;
    MI_S32         ret;

    memcpy(sobel.as8Mask, ctrl->as8Mask, sizeof(sobel.as8Mask));
    ret = MI_MVE_Sobel(mve, src, &horizontal, &vertical, &sobel, instant);
    if (ret)
    {
        MVE_LOG("Sobel failed: 0x%x", ret);
        return ret;
    }
#ifdef CHIP_IFORD
    MI_SYS_FlushInvCache(output.apu8VirAddr[0], (src->u16Width * src->u16Height * sizeof(MI_S16) + 3) & ~3);
#endif
    return MVE_OK;
}

MI_S32 MI_MVE_CannyHysEdge_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstEdge,
                                 MI_IVE_DstMemInfo_t *pstStack, MI_IVE_CannyHysEdgeCtrl_t *pstCannyHysEdgeCtrl,
                                 MI_BOOL bInstant)
{
    MI_IVE_FilterCtrl_t blur = gaussian;
    MI_U32              gradient_size;
    MI_S16 *            dx;
    MI_S16 *            dy;
    MI_S32 *            magnitudes;
    MI_S32              ret;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (!pstSrc || !pstEdge || !pstStack || !pstCannyHysEdgeCtrl)
        return MVE_ERR_NOT_ALLOCATED;
    if (pstSrc->eType != E_MI_IVE_IMAGE_TYPE_U8C1 || !mve_same_size(pstSrc, pstEdge))
        return MVE_ERR_ILLEGAL_PARAM;

    if (mve_lacks_data(pstSrc, 1) || mve_lacks_data(pstEdge, 1))
        return MVE_ERR_NOT_ALLOCATED;

    gradient_size = (pstEdge->u16Width * pstEdge->u16Height * sizeof(MI_S16) + 3) & ~3;
    if (pstCannyHysEdgeCtrl->stMem.u32Size <
        GRADIENT_PLANES * gradient_size + MAGNITUDE_ROWS * pstEdge->u16Width * sizeof(MI_S32))
        return MVE_ERR_NO_MEMORY;
    if (!pstStack->pu8VirAddr || !pstCannyHysEdgeCtrl->stMem.pu8VirAddr)
        return MVE_ERR_NOT_ALLOCATED;

    ret = MI_MVE_Filter(mve, pstSrc, pstEdge, &blur, TRUE);
    if (ret)
    {
        MVE_LOG("Gaussian filter failed: 0x%x", ret);
        return ret;
    }

    dx         = (MI_S16 *)pstCannyHysEdgeCtrl->stMem.pu8VirAddr;
    dy         = (MI_S16 *)((MI_U8 *)dx + gradient_size);
    magnitudes = (MI_S32 *)((MI_U8 *)dy + gradient_size);

    ret = compute_gradient(mve, pstEdge, pstCannyHysEdgeCtrl, E_MI_IVE_SOBEL_OUT_CTRL_VER, bInstant);
    if (ret)
        return ret;
    memcpy(dy, dx, gradient_size);
    ret = compute_gradient(mve, pstEdge, pstCannyHysEdgeCtrl, E_MI_IVE_SOBEL_OUT_CTRL_HOR, bInstant);
    if (ret)
        return ret;

    if (!pstEdge->u16Width || !pstEdge->u16Height)
        return MVE_OK;
    return classify_edges(pstEdge, pstStack, dx, dy, magnitudes, pstCannyHysEdgeCtrl);
}

static MI_S32 follow_edges(struct edge_tracker *tracker, const MI_IVE_MemInfo_t *memory, const MI_IVE_Image_t *edge)
{
    MI_U8 *      data                = edge->apu8VirAddr[0];
    int          step                = row_step(edge);
    const MI_U32 end                 = step * edge->u16Height;
    const int    offsets[NEIGHBOURS] = {-1, 1, -step - 1, -step, -step + 1, step - 1, step, step + 1};

    while (tracker->count)
    {
        MI_U32 position;
        int    i;

        if (!has_room_for(memory, tracker->count + NEIGHBOURS))
            return MVE_ERR_NO_MEMORY;

        position = tracker->stack->points[--tracker->count] - data;
        if (position >= end || position % step >= edge->u16Width)
            continue;
        for (i = 0; i < NEIGHBOURS; i++)
        {
            MI_U32 neighbour = position + offsets[i];

            if (neighbour < end && neighbour % step < edge->u16Width && data[neighbour] == PIXEL_WEAK && push(tracker, data + neighbour))
                return MVE_ERR_NO_MEMORY;
        }
    }
    return MVE_OK;
}

MI_S32 MI_MVE_CannyEdge_PureC(struct mve_handle *mve, MI_IVE_SrcImage_t *pstEdge, MI_IVE_MemInfo_t *pstStack,
                              MI_BOOL bInstant)
{
    struct edge_tracker tracker;
    MI_U8 *             data;
    MI_U32              x, y;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NOT_INIT);
    if (mve_lacks_data(pstEdge, 1) || !pstStack || !pstStack->pu8VirAddr)
        return MVE_ERR_NOT_ALLOCATED;

    tracker.stack    = (struct canny_stack *)pstStack->pu8VirAddr;
    tracker.capacity = entries_after_header(pstStack);
    tracker.count    = tracker.stack->count;
    if (tracker.count > tracker.capacity)
        return MVE_ERR_NO_MEMORY;

    if (follow_edges(&tracker, pstStack, pstEdge))
        return MVE_ERR_NO_MEMORY;
    data = pstEdge->apu8VirAddr[0];
    for (y = 0; y < pstEdge->u16Height; y++, data += row_step(pstEdge))
    {
        for (x = 0; x < pstEdge->u16Width; x++)
            data[x] = -(data[x] >> 1);
    }
    return MVE_OK;
}

MI_S32 MI_MVE_CannyHysEdge(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstEdge,
                           MI_IVE_DstMemInfo_t *pstStack, MI_IVE_CannyHysEdgeCtrl_t *pstCannyHysEdgeCtrl,
                           MI_BOOL bInstant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return MI_MVE_CannyHysEdge_PureC(mve, pstSrc, pstEdge, pstStack, pstCannyHysEdgeCtrl, bInstant);
}

MI_S32 MI_MVE_CannyEdge(struct mve_handle *mve, MI_IVE_SrcImage_t *pstEdge, MI_IVE_MemInfo_t *pstStack,
                        MI_BOOL bInstant)
{
    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    return MI_MVE_CannyEdge_PureC(mve, pstEdge, pstStack, bInstant);
}
