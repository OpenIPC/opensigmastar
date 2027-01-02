#include <limits.h>

#include "cpu.h"
#include "mve_extra.h"

/*
 * Finds the line, from the first row to the last, along which two overlapping pictures differ least. The caller follows
 * the line upwards from the end point with the table of steps, which holds for every pixel the column it is reached
 * from: a column of the row above or, with SIDEWAYS set, a neighbour in the same row.
 */

#define MAX_PLANES  3
#define SIDEWAYS    0x8000
#define MAX_WIDTH   SIDEWAYS
#define NO_STEP     0xff
#define FULL_WEIGHT 0x10000
#define STEP_LANES  8

struct plane
{
    MI_U8 *data;
    int    stride;
};

struct seam
{
    int             planes;
    int             width;
    int             height;
    struct plane    first[MAX_PLANES];
    struct plane    second[MAX_PLANES];
    struct plane    energy;
    MI_U16 *        steps;
    MI_IVE_Image_t  prior;
};

static struct plane plane_of(const MI_IVE_Image_t *image, int index)
{
    int stride = image->azu16Stride[index] ? image->azu16Stride[index] : image->azu16Stride[0];

    return (struct plane){image->apu8VirAddr[index], stride};
}

CPU_INLINE void measure_block(MI_U8 *dst, const MI_U8 *const *first, const MI_U8 *const *second, int planes, int x,
                              int count)
{
    uint8x16_t largest = vdupq_n_u8(0);
    int        i;

    for (i = 0; i < planes; i++)
        largest = vmaxq_u8(largest, vabdq_u8(cpu_load_u8(first[i] + x, count), cpu_load_u8(second[i] + x, count)));
    cpu_store_u8(dst + x, largest, count);
}

static void measure_difference(const struct seam *seam)
{
    int x, y, i;

    for (y = 0; y < seam->height; y++)
    {
        MI_U8 *      row = seam->energy.data + y * seam->energy.stride;
        const MI_U8 *first[MAX_PLANES], *second[MAX_PLANES];

        for (i = 0; i < seam->planes; i++)
        {
            first[i]  = seam->first[i].data + y * seam->first[i].stride;
            second[i] = seam->second[i].data + y * seam->second[i].stride;
        }
        if (seam->planes == 1)
            CPU_FOR_BLOCKS(x, 0, seam->width, measure_block, row, first, second, 1);
        else
            CPU_FOR_BLOCKS(x, 0, seam->width, measure_block, row, first, second, MAX_PLANES);
    }
}

/* Both rows of costs have a guard on either side that is never the smallest. */
static void step_down(const MI_U32 *above, MI_U32 *cost, MI_U16 *steps, const MI_U8 *energy, int width)
{
    static const MI_U16 first_columns[STEP_LANES] = {0, 1, 2, 3, 4, 5, 6, 7};
    uint16x8_t          columns                   = vld1q_u16(first_columns);
    int                 x, half;

    for (x = 0; x + STEP_LANES <= width; x += STEP_LANES)
    {
        uint16x8_t added = vmovl_u8(vld1_u8(energy + x));
        uint16x4_t from_left[2], from_right[2];
        uint16x8_t from;

        for (half = 0; half < 2; half++)
        {
            const MI_U32 *up     = above + x + half * 4;
            uint32x4_t    left   = vld1q_u32(up - 1);
            uint32x4_t    middle = vld1q_u32(up);
            uint32x4_t    right  = vld1q_u32(up + 1);
            uint32x4_t    best   = vminq_u32(left, middle);

            from_left[half]  = vmovn_u32(vcleq_u32(left, middle));
            from_right[half] = vmovn_u32(vcltq_u32(right, best));
            best             = vminq_u32(best, right);
            vst1q_u32(cost + x + half * 4, vaddw_u16(best, half ? vget_high_u16(added) : vget_low_u16(added)));
        }
        from = vaddq_u16(columns, vcombine_u16(from_left[0], from_left[1]));
        from = vbslq_u16(vcombine_u16(from_right[0], from_right[1]), vaddq_u16(columns, vdupq_n_u16(1)), from);
        vst1q_u16(steps + x, from);
        columns = vaddq_u16(columns, vdupq_n_u16(STEP_LANES));
    }
    for (; x < width; x++)
    {
        int from = above[x - 1] <= above[x] ? x - 1 : x;

        if (above[x + 1] < above[from])
            from = x + 1;
        cost[x]  = above[from] + energy[x];
        steps[x] = from;
    }

    /* Equal costs: the first column takes the one to its right, the last column its own. */
    if (width > 1 && above[0] == above[1])
        steps[0] = 1;
    if (width > 1 && above[width - 2] == above[width - 1])
        steps[width - 1] = width - 1;
}

/* Whether any of the next pixels is cheaper to reach from its neighbour on the given side. */
CPU_INLINE int gains_sideways(const MI_U32 *cost, const MI_U32 *beside, const MI_U8 *energy)
{
    uint16x8_t added = vmovl_u8(vld1_u8(energy));
    uint32x4_t low   = vcltq_u32(vaddw_u16(vld1q_u32(beside), vget_low_u16(added)), vld1q_u32(cost));
    uint32x4_t high  = vcltq_u32(vaddw_u16(vld1q_u32(beside + 4), vget_high_u16(added)), vld1q_u32(cost + 4));
    uint16x4_t any   = vorr_u16(vmovn_u32(low), vmovn_u32(high));

    return vget_lane_u64(vreinterpret_u64_u16(any), 0) != 0;
}

/* Lets the pixels from first to last take over the cost of the neighbour they come after. */
CPU_INLINE void spread(MI_U32 *cost, MI_U16 *steps, const MI_U8 *energy, int first, int last, int direction)
{
    MI_U32 beside = cost[first - direction];
    int    x;

    for (x = first; x != last + direction; x += direction)
    {
        MI_U32 here = cost[x];

        beside += energy[x];
        if (beside < here)
        {
            cost[x]  = beside;
            steps[x] = SIDEWAYS | (x - direction);
        }
        else
            beside = here;
    }
}

static void step_sideways(MI_U32 *cost, MI_U16 *steps, const MI_U8 *energy, int width)
{
    int x;

    for (x = 1; x + STEP_LANES <= width; x += STEP_LANES)
    {
        if (gains_sideways(cost + x, cost + x - 1, energy + x))
            spread(cost, steps, energy, x, x + STEP_LANES - 1, 1);
    }
    if (x < width)
        spread(cost, steps, energy, x, width - 1, 1);

    for (x = width - 1; x >= STEP_LANES; x -= STEP_LANES)
    {
        const int start = x - STEP_LANES;

        if (gains_sideways(cost + start, cost + start + 1, energy + start))
            spread(cost, steps, energy, x - 1, start, -1);
    }
    if (x > 0)
        spread(cost, steps, energy, x - 1, 0, -1);
}

static int find_smallest(const MI_U32 *cost, int width)
{
    int best = 0;
    int x;

    for (x = 1; x < width; x++)
    {
        if (cost[x] < cost[best])
            best = x;
    }
    return best;
}

static int trace(const struct seam *seam, MI_U32 *memory)
{
    int          width  = seam->width;
    MI_U32 *     above  = memory + 1;
    MI_U32 *     cost   = above + width + 2;
    const MI_U8 *energy = seam->energy.data;
    MI_U16 *     steps  = seam->steps;
    int          x, y;

    above[-1] = above[width] = UINT_MAX;
    cost[-1] = cost[width] = UINT_MAX;
    for (x = 0; x < width; x++)
        above[x] = energy[x];
    memset(steps, NO_STEP, width * sizeof(*steps));

    for (y = 1; y < seam->height; y++)
    {
        MI_U32 *done = above;

        energy += seam->energy.stride;
        steps += seam->energy.stride;
        step_down(above, cost, steps, energy, width);
        step_sideways(cost, steps, energy, width);
        above = cost;
        cost  = done;
    }
    return find_smallest(above, width);
}

static void sync_cache(MI_PHY phys, void *virt, MI_U32 size)
{
    if (phys && phys != (uintptr_t)virt)
        MI_SYS_FlushInvCache(virt, size);
}

/* The images of 2020 do not say whether the engine wrote them. */
static void sync_plane(const MI_IVE_Image_t *image, int index, const struct plane *plane)
{
#ifdef MVE_API_2020
    if (mve_image_fits_engine(image))
        sync_cache(image->aphyPhyAddr[index], plane->data,
                   plane->stride * (image->u16Height - 1) + image->u16Width);
#endif
}

/*
 * The step table has the row length of the result. The prior starts width * height bytes in, without gaps, and is read
 * before the table is written.
 */
static uint64_t memory_needed(const struct seam *seam, const MVE_IVE_OptimalSeamCtrl_t *ctrl)
{
    uint64_t table = ((uint64_t)(seam->height - 1) * seam->energy.stride + seam->width) * sizeof(MI_U16);
    uint64_t prior = (uint64_t)seam->width * seam->height * 2;

    return ctrl->bPrior && prior > table ? prior : table;
}

static MI_S32 check_images(const MI_IVE_Image_t *first, const MI_IVE_Image_t *result, const MI_IVE_Image_t *second)
{
    if (!first || !result || !second)
        return MVE_ERR_NOT_ALLOCATED;
    if (first->eType != result->eType || first->eType != second->eType ||
        (first->eType != E_MI_IVE_IMAGE_TYPE_U8C1 && first->eType != E_MI_IVE_IMAGE_TYPE_U8C3_PLANAR))
    {
        MVE_LOG("image types %d, %d and %d must all be U8C1 or all U8C3_PLANAR", first->eType, result->eType,
                second->eType);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    if (!mve_same_size(first, result) || !mve_same_size(first, second) || !first->u16Width || !first->u16Height ||
        first->u16Width > MAX_WIDTH)
    {
        MVE_LOG("the images must have the same size, at most %d wide", MAX_WIDTH);
        return MVE_ERR_ILLEGAL_PARAM;
    }
    return MVE_OK;
}

static MI_S32 set_up(struct seam *seam, const MI_IVE_Image_t *first, const MI_IVE_Image_t *result,
                     const MI_IVE_Image_t *second, const MI_IVE_MemInfo_t *memory,
                     const MVE_IVE_OptimalSeamCtrl_t *ctrl)
{
    MI_S32 ret = check_images(first, result, second);
    MI_U32 pixels;
    int    i;

    if (ret)
        return ret;
    if (!memory || !memory->pu8VirAddr || !ctrl)
        return MVE_ERR_NOT_ALLOCATED;

    seam->planes = first->eType == E_MI_IVE_IMAGE_TYPE_U8C1 ? 1 : MAX_PLANES;
    seam->width  = first->u16Width;
    seam->height = first->u16Height;
    seam->energy = plane_of(result, seam->planes - 1);
    if (!seam->energy.data)
        return MVE_ERR_NOT_ALLOCATED;
    for (i = 0; i < seam->planes; i++)
    {
        seam->first[i]  = plane_of(first, i);
        seam->second[i] = plane_of(second, i);
        if (!seam->first[i].data || !seam->second[i].data)
            return MVE_ERR_NOT_ALLOCATED;
        if (seam->first[i].stride < seam->width || seam->second[i].stride < seam->width)
            return MVE_ERR_ILLEGAL_PARAM;
    }
    if (seam->energy.stride < seam->width)
        return MVE_ERR_ILLEGAL_PARAM;
    if (memory->u32Size && memory->u32Size < memory_needed(seam, ctrl))
    {
        MVE_LOG("%u bytes are too small for the steps of the seam", memory->u32Size);
        return MVE_ERR_ILLEGAL_PARAM;
    }

    pixels      = (MI_U32)seam->width * seam->height;
    seam->steps = (MI_U16 *)memory->pu8VirAddr;
    seam->prior = (MI_IVE_Image_t){.eType       = E_MI_IVE_IMAGE_TYPE_U8C1,
                                   .aphyPhyAddr = {memory->phyPhyAddr ? memory->phyPhyAddr + pixels : 0},
                                   .apu8VirAddr = {memory->pu8VirAddr + pixels},
                                   .azu16Stride = {seam->width},
                                   .u16Width    = seam->width,
                                   .u16Height   = seam->height};
    return MVE_OK;
}

static MI_S32 add_prior(struct mve_handle *mve, struct seam *seam, const MVE_IVE_OptimalSeamCtrl_t *ctrl)
{
    MI_IVE_AddCtrl_t weights = {E_MI_IVE_ADD_MOD_CLIPPING, ctrl->u0q16Difference, ctrl->u0q16Prior};
    MI_IVE_Image_t   energy  = seam->prior;

    if (ctrl->u0q16Difference + ctrl->u0q16Prior != FULL_WEIGHT)
    {
        MVE_LOG("weights %u and %u do not add up to %u, the prior is not used", ctrl->u0q16Difference,
                ctrl->u0q16Prior, FULL_WEIGHT);
        return MVE_OK;
    }
    energy.apu8VirAddr[0] = seam->energy.data;
    energy.azu16Stride[0] = seam->energy.stride;
    sync_cache(seam->prior.aphyPhyAddr[0], seam->prior.apu8VirAddr[0], seam->width * seam->height);
    return mve_cpu_add(mve, &energy, &seam->prior, &energy, &weights);
}

MI_S32 MI_MVE_OptimalSeam(struct mve_handle *mve, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_SrcImage_t *pstSrc2, MI_IVE_MemInfo_t *pstMem, MVE_IVE_OptimalSeamCtrl_t *pstCtrl,
                          MI_BOOL bInstant)
{
    struct seam seam;
    MI_U32 *    costs;
    MI_S32      ret;
    int         i;

    MVE_CHECK_HANDLE(mve, MVE_ERR_NULL_HANDLE);
    ret = set_up(&seam, pstSrc1, pstDst, pstSrc2, pstMem, pstCtrl);
    if (ret)
        return ret;
    costs = mve_scratch(mve, 2 * (seam.width + 2) * sizeof(*costs));
    if (!costs)
        return MVE_ERR_NO_MEMORY;

    mve_image_to_cpu(pstSrc1);
    mve_image_to_cpu(pstSrc2);
    for (i = 0; i < seam.planes; i++)
    {
        sync_plane(pstSrc1, i, &seam.first[i]);
        sync_plane(pstSrc2, i, &seam.second[i]);
    }
    measure_difference(&seam);
    ret = pstCtrl->bPrior ? add_prior(mve, &seam, pstCtrl) : MVE_OK;
    if (!ret)
    {
        pstCtrl->u16EndX = trace(&seam, costs);
        pstCtrl->u16EndY = seam.height - 1;
    }
    sync_plane(pstDst, seam.planes - 1, &seam.energy);
    mve_mark_cpu(pstDst);
    return ret;
}
