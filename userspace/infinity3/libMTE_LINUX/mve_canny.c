/* Canny's edge detector: candidates and strong edges first, then the edges connected to them. */
#include "mve.h"

#define PIXEL_WEAK 0
#define PIXEL_NONE 1
#define PIXEL_STRONG 2
#define TANGENT_SHIFT 15
#define TANGENT_22_5 13573

static const MVE_FILTER_CTRL_S gaussian = {
    .as8Mask = {3, 6, 9, 6, 3, 6, 15, 18, 15, 6, 9, 18, 24, 18, 9, 6, 15, 18, 15, 6, 3, 6, 9, 6, 3},
    .u8Norm = 8,
};

/* The caller's memory: MVE_CANNY_STACK_SIZE_S and then the pixels whose neighbours are still to be looked at. */
struct edge_stack
{
    MVE_CANNY_STACK_SIZE_S *header;
    U8 **points;
    S32 size;
    S32 capacity;
    S32 count;
};

static struct edge_stack open_stack(const MVE_MEM_INFO_S *memory)
{
    struct edge_stack stack = {.header = (MVE_CANNY_STACK_SIZE_S *)memory->pu8VirAddr};

    stack.points = (U8 **)(stack.header + 1);
    stack.size = memory->u32Size - sizeof(*stack.header);
    stack.capacity = stack.size > 0 ? stack.size / (S32)sizeof(U8 *) : 0;
    return stack;
}

static MI_RET push(struct edge_stack *stack, U8 *point)
{
    if (stack->count >= stack->capacity)
        return MI_MVE_RET_MALLOC_ERROR;
    *point = PIXEL_STRONG;
    stack->points[stack->count++] = point;
    return MI_RET_SUCCESS;
}

struct edge_rows
{
    const S16 *dx;
    const S16 *dy;
    const S32 *above;
    const S32 *here;
    const S32 *below;
    const U8 *found;
    U8 *edge;
};

static int is_local_maximum(const struct edge_rows *rows, int x)
{
    S32 magnitude = rows->here[x];
    U32 width = abs(rows->dx[x]);
    S32 height = abs(rows->dy[x]) << TANGENT_SHIFT;
    S32 gentle = width * TANGENT_22_5;
    S32 steep = gentle + (width << (TANGENT_SHIFT + 1));
    int slant;

    if (height < gentle)
        return magnitude > rows->here[x - 1] && magnitude >= rows->here[x + 1];
    if (height > steep)
        return magnitude > rows->above[x] && magnitude >= rows->below[x];
    slant = (rows->dx[x] ^ rows->dy[x]) < 0 ? -1 : 1;
    return magnitude > rows->above[x - slant] && magnitude > rows->below[x + slant];
}

static MI_RET classify_row(struct edge_stack *stack, const struct edge_rows *rows, int width, const MVE_CANNY_HYS_EDGE_CTRL_S *ctrl)
{
    int previous_is_strong = 0;
    int x;

    for (x = 1; x < width - 1; x++)
    {
        if (rows->here[x] <= ctrl->u16LowThr || !is_local_maximum(rows, x))
        {
            rows->edge[x] = PIXEL_NONE;
            previous_is_strong = 0;
        }
        else if (previous_is_strong || rows->here[x] <= ctrl->u16HighThr || rows->found[x] == PIXEL_STRONG)
        {
            rows->edge[x] = PIXEL_WEAK;
        }
        else
        {
            if (push(stack, &rows->edge[x]))
                return MI_MVE_RET_MALLOC_ERROR;
            previous_is_strong = 1;
        }
    }
    return MI_RET_SUCCESS;
}

static void add_magnitudes(S32 *magnitude, const S16 *dx, const S16 *dy, int width)
{
    int x;

    for (x = 0; x < width; x++)
        magnitude[x] = abs(dx[x]) + abs(dy[x]);
}

/*
 * As in SigmaStar's library the result is one line too low, the directions are taken from the line
 * below the magnitudes, and line 1 keeps the values of the smoothed image.
 */
static MI_RET classify(U8 *data, int width, int height, struct edge_stack *stack, const S16 *dx, const S16 *dy, S32 *magnitudes, const MVE_CANNY_HYS_EDGE_CTRL_S *ctrl)
{
    S32 *above = magnitudes;
    S32 *here = above + width;
    S32 *below = here + width;
    int y;

    if (!width || !height)
        return MI_RET_SUCCESS;
    memset(above, 0, width * sizeof(*above));
    memset(data, PIXEL_NONE, width);
    memset(data + (height - 1) * width, PIXEL_NONE, width);
    if (height > 2)
        add_magnitudes(here, dx + width, dy + width, width);
    for (y = 2; y < height - 1; y++)
    {
        struct edge_rows rows = {
            .dx = dx + y * width,
            .dy = dy + y * width,
            .above = above,
            .here = here,
            .below = below,
            .found = data + (y - 1) * width,
            .edge = data + y * width,
        };

        add_magnitudes(below, rows.dx, rows.dy, width);
        rows.edge[0] = PIXEL_NONE;
        rows.edge[width - 1] = PIXEL_NONE;
        if (stack->size < stack->count + width || classify_row(stack, &rows, width, ctrl))
            return MI_MVE_RET_MALLOC_ERROR;
        below = above;
        above = here;
        here = (S32 *)rows.below;
    }
    stack->header->u32StackSize = stack->count;
    return MI_RET_SUCCESS;
}

static MVE_IMAGE_S gradient_image(void *data, int width, int height)
{
    return (MVE_IMAGE_S){
        .enType = MVE_IMAGE_TYPE_S16C1,
        .pu32PhyAddr[0] = data,
        .pu8Addr[0] = data,
        .u16Stride[0] = width,
        .u16Width = width,
        .u16Height = height,
    };
}

MI_RET MI_MVE_CannyHysEdge(MVE_HANDLE pMveHandle, MVE_SRC_IMAGE_S *pstSrc, MVE_DST_IMAGE_S *pstEdge, MVE_DST_MEM_INFO_S *pstStack, MVE_CANNY_HYS_EDGE_CTRL_S *pstCannyHysEdgeCtrl, bool bInstant)
{
    int width = pstSrc->u16Width, height = pstSrc->u16Height;
    U32 gradient_size = MVE_ALIGN4(width * height * sizeof(S16));
    MVE_FILTER_CTRL_S filter = gaussian;
    MVE_SOBEL_CTRL_S sobel = {.enOutCtrl = MVE_SOBEL_OUT_CTRL_BOTH};
    MVE_IMAGE_S horizontal, vertical;
    const char *problem = NULL;
    struct edge_stack stack;
    U8 *memory;
    MI_RET ret;

    if (mve_enter(pMveHandle, "MI_MVE_CannyHysEdge"))
        return MI_MVE_RET_INIT_ERROR;
    if (!pstEdge || !pstCannyHysEdgeCtrl || !pstStack)
    {
        ALGO_ERR("Input argument 1~5 cannot be NULL\n");
        return mve_fail(pMveHandle, "MI_MVE_CannyHysEdge", MI_MVE_RET_INVALID_ADDRESS);
    }
    if (pstSrc->enType != MVE_IMAGE_TYPE_U8C1)
        problem = "Source format must be MVE_IMAGE_TYPE_U8C1.";
    else if (!mve_same_size(pstSrc, pstEdge))
        problem = "Src/Dst format incompatible.";
    if (problem)
    {
        ALGO_ERR("%s\n", problem);
        mve_fail(pMveHandle, "MI_MVE_CannyHysEdge", MI_MVE_RET_INVALID_ADDRESS);
        return MI_MVE_RET_INVALID_PARAMETER;
    }
    if (pstCannyHysEdgeCtrl->stMem.u32Size < 2 * gradient_size + 3 * width * sizeof(S32))
        return mve_fail(pMveHandle, "MI_MVE_CannyHysEdge", MI_MVE_RET_MALLOC_ERROR);

    ret = MI_MVE_Filter(pMveHandle, pstSrc, pstEdge, &filter, true);
    if (ret)
    {
        ALGO_ERR("ERROR @ MI_MVE_Filter().\n");
        return mve_fail(pMveHandle, "MI_MVE_CannyHysEdge", ret);
    }
    memory = pstCannyHysEdgeCtrl->stMem.pu8VirAddr;
    horizontal = gradient_image(memory, width, height);
    vertical = gradient_image(memory + gradient_size, width, height);
    memcpy(sobel.as8Mask, pstCannyHysEdgeCtrl->as8Mask, sizeof(sobel.as8Mask));
    ret = MI_MVE_Sobel(pMveHandle, pstEdge, &horizontal, &vertical, &sobel, bInstant);
    if (ret)
    {
        ALGO_ERR("ERROR @ MI_MVE_Sobel().\n");
        return mve_fail(pMveHandle, "MI_MVE_CannyHysEdge", ret);
    }
    stack = open_stack(pstStack);
    return classify(pstEdge->pu8Addr[0], width, height, &stack, (S16 *)memory, (S16 *)(memory + gradient_size), (S32 *)(memory + 2 * gradient_size), pstCannyHysEdgeCtrl);
}

static MI_RET follow_edges(struct edge_stack *stack, U8 *data, int width, U32 pixels)
{
    const int offsets[] = {-1, 1, -width - 1, -width, -width + 1, width - 1, width, width + 1};
    unsigned i;

    while (stack->count > 0)
    {
        U32 position;

        if (stack->size <= stack->count + 7)
            return MI_MVE_RET_MALLOC_ERROR;
        position = stack->points[--stack->count] - data;
        if (position >= pixels)
            continue;
        for (i = 0; i < sizeof(offsets) / sizeof(offsets[0]); i++)
        {
            U32 neighbour = position + offsets[i];

            if (neighbour < pixels && data[neighbour] == PIXEL_WEAK && push(stack, data + neighbour))
                return MI_MVE_RET_MALLOC_ERROR;
        }
    }
    return MI_RET_SUCCESS;
}

/* The width is also used as the stride, as in SigmaStar's library. */
MI_RET MI_MVE_CannyEdge(MVE_HANDLE pMveHandle, MVE_IMAGE_S *pstEdge, MVE_MEM_INFO_S *pstStack)
{
    struct edge_stack stack = open_stack(pstStack);
    U32 pixels = pstEdge->u16Width * pstEdge->u16Height;
    U8 *data = pstEdge->pu8Addr[0];
    U32 i;

    if (mve_enter(pMveHandle, "MI_MVE_CannyEdge"))
        return MI_MVE_RET_INIT_ERROR;
    if (stack.header->u32StackSize > (U32)stack.capacity)
        return MI_MVE_RET_MALLOC_ERROR;
    stack.count = stack.header->u32StackSize;
    if (follow_edges(&stack, data, pstEdge->u16Width, pixels))
        return MI_MVE_RET_MALLOC_ERROR;
    for (i = 0; i < pixels; i++)
        data[i] = -(data[i] >> 1);
    return MI_RET_SUCCESS;
}
