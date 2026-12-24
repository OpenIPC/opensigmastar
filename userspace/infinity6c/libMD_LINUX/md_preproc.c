#include <stdlib.h>
#include <string.h>

#include "md_internal.h"

struct span
{
    int start;
    int end;
};

struct block_map
{
    const uint8_t *data;
    size_t         size;
    int            cols;
    int            rows;
};

static int is_set(const struct block_map *map, int x, int y)
{
    size_t offset = y * map->cols + x;

    return offset < map->size && map->data[offset];
}

static struct span used_rows(const struct block_map *map)
{
    struct span rows = {map->rows, 0};
    int         x, y;

    for (y = 0; y < map->rows; y++)
    {
        for (x = 0; x < map->cols && !is_set(map, x, y); x++)
            ;
        if (x == map->cols)
            continue;
        if (y < rows.start)
            rows.start = y;
        rows.end = y + 1;
    }
    return rows;
}

static struct span used_cols(const struct block_map *map)
{
    struct span cols = {map->cols, 0};
    int         x, y;

    for (x = 0; x < map->cols; x++)
    {
        for (y = 0; y < map->rows && !is_set(map, x, y); y++)
            ;
        if (y == map->rows)
            continue;
        if (x < cols.start)
            cols.start = x;
        cols.end = x + 1;
    }
    return cols;
}

static struct span to_pixels(struct span blocks, int count, int shift)
{
    struct span pixels = {0, count << shift};

    if (blocks.end == 0)
        return pixels;
    if (blocks.start > 0)
        pixels.start = (blocks.start - 1) << shift;
    if (blocks.end < count)
        pixels.end = (blocks.end + 1) << shift;
    return pixels;
}

static int margin(int length, int align)
{
    int below = length / align * align;
    int above = (length + align - 1) & -align;
    int grow  = above - length;

    if (above == below)
        return 0;
    if (below && length - below < grow)
        return (below - length) / 2;
    return grow / 2;
}

static struct span align_span(struct span range, int size, int align)
{
    int         last = range.end - 1;
    int         add  = margin(range.end - range.start, align);
    struct span out;

    if (range.start < add)
    {
        out.start = 0;
        out.end   = 2 * add - range.start + last;
    }
    else if (last + add < size)
    {
        out.start = range.start - add;
        out.end   = last + add;
    }
    else
    {
        out.start = range.start - (2 * add - (size - range.end));
        out.end   = size - 1;
    }
    if (out.start < 0)
        out.start = 0;
    if (out.end >= size)
        out.end = size - 1;
    return out;
}

static void erase_small_objects(struct md_object *md, int limit)
{
    const struct ive_ccl_blob *blob  = md->ccl.blob;
    int                        shift = md->mb_size + 2;
    int                        bw    = md->roi_w / md->cols;
    int                        bh    = md->roi_h / md->rows;
    int                        i, y;

    for (i = 0; i < md->ccl.count; i++, blob++)
    {
        if ((blob->right - blob->left + 1) * bw << shift > limit
            || (blob->bottom - blob->top + 1) * bh << shift > limit)
            continue;
        for (y = blob->top; y <= blob->bottom; y++)
            memset(md->blocks.virt[0] + y * md->cols + blob->left, 0, blob->right - blob->left + 1);
    }
}

static int select_objects(struct md_object *md, const struct md_image *image, int limit)
{
    struct ive_thresh_ctrl nonzero_max = {.mode = IVE_THRESH_BINARY, .max = 0xff};
    MDCCL_ctrl_t           ctrl        = {8, 2};
    MDOBJ_DATA_t           objects     = {0};

    objects.astRegion = malloc(IVE_CCL_BLOBS * sizeof(MDOBJ_t));
    if (!objects.astRegion)
        return MI_MD_RET_MALLOC_ERROR;
    if (!md_ccl(md, &ctrl, &objects))
    {
        ive_thresh(md->ive, &md->blocks, &md->blocks, &nonzero_max);
        erase_small_objects(md, limit);
    }
    if (md->lsd.open == 1)
        md_light_switch(md, image, &objects);
    free(objects.astRegion);
    return 0;
}

int md_preprocess(struct md_object *md, const struct md_image *image, const struct md_image *background,
                  const MDPreproc_ctrl_t *ctrl, MDSAD_DATA_t *sad, MDblock_info_t *region)
{
    int               shift = md->mb_size + 2;
    int               align = ctrl->u16Align ? ctrl->u16Align : 1;
    struct ive_image *result;
    struct block_map  map;
    struct md_image   saved;
    struct span       x, y;
    int               ret;

    if (md_bad_magic(md, "IvaMD_Preprocess"))
        return MI_MD_RET_INVALID_PARAMETER;
    if (md->alg != MDALG_MODE_FRAMEDIFF)
    {
        ALGO_ERR("%s is not support FG and SAD mode.", "IvaMD_Preprocess");
        return MI_MD_RET_INVALID_PARAMETER;
    }
    if (!md->cols || !md->rows)
        return MI_MD_RET_INVALID_PARAMETER;

    md->frame++;
    saved                  = (struct md_image){md->background.phys[0], md->background.virt[0]};
    md->background.phys[0] = background->phys;
    md->background.virt[0] = background->virt;
    ret                    = md_compute_sad(md, image, sad);
    md->background.phys[0] = saved.phys;
    md->background.virt[0] = saved.virt;
    if (ret)
        return ret;

    result = &md->sad_mask;
    if (ctrl->u16Md_rgn_size)
    {
        ret = select_objects(md, image, ctrl->u16Md_rgn_size);
        if (ret)
            return ret;
        result = &md->blocks;
    }

    map.data = result->virt[0];
    map.size = map.data ? result->stride[0] * result->height : 0;
    map.cols = md->width >> shift;
    map.rows = md->height >> shift;
    x        = to_pixels(used_cols(&map), map.cols, shift);
    y        = to_pixels(used_rows(&map), map.rows, shift);

    if (!x.start && !y.start && (uint32_t)x.end == md->width && (uint32_t)y.end == md->height)
    {
        ALGO_MSG("if no motion, do nothing...");
        x.end--;
        y.end--;
    }
    else
    {
        x = align_span(x, md->width, align);
        y = align_span(y, md->height, align);
    }
    region->st_x  = x.start;
    region->st_y  = y.start;
    region->end_x = x.end;
    region->end_y = y.end;
    return 0;
}
