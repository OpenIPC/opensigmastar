#include <string.h>

#include "md_internal.h"

#define FOREGROUND 0xff

static uint32_t block_foreground(const uint8_t *mask, uint32_t pitch, uint32_t width, uint32_t height)
{
    uint32_t count = 0;
    uint32_t x, y;

    for (y = 0; y < height; y++, mask += pitch)
    {
        for (x = 0; x + 4 <= width; x += 4)
        {
            uint32_t four;

            memcpy(&four, mask + x, 4);
            count += (four & 0x01010101) * 0x01010101 >> 24;
        }
        for (; x < width; x++)
            count += mask[x] == FOREGROUND;
    }
    return count;
}

static void blocks_from_mask(struct md_object *md, uint32_t bw, uint32_t bh)
{
    const uint8_t *mask  = md->gmm.mask;
    uint8_t *      block = md->blocks.virt[0];
    int            x, y;

    for (y = 0; y < md->rows; y++, mask += bh * md->roi_w)
    {
        for (x = 0; x < md->cols; x++)
        {
            float ratio = (float)block_foreground(mask + x * bw, md->roi_w, bw, bh) / (bw * bh);

            *block++ = ratio > md->gmm.block_ratio ? FOREGROUND : 0;
        }
    }
}

static void blocks_from_sad(struct md_object *md)
{
    uint32_t       shift = md->mb_size + 2;
    const uint8_t *from  = md->sad_mask.virt[0] + (md->roi_y >> shift) * md->sad_stride + (md->roi_x >> shift);
    int            y;

    for (y = 0; y < md->rows; y++, from += md->sad_stride)
        memcpy(md->blocks.virt[0] + y * md->cols, from, md->cols);
}

static int is_reported(const struct md_object *md, int index)
{
    const struct ive_ccl_blob *blob   = md->ccl.blob;
    uint32_t                   larger = 0;
    int                        i;

    if (!md->obj_num_max)
        return 1;
    for (i = 0; i < md->ccl.count; i++)
        larger += blob[i].area > blob[index].area || (i < index && blob[i].area == blob[index].area);
    return larger < md->obj_num_max;
}

void md_report_objects(const struct md_object *md, MDOBJ_DATA_t *out)
{
    const struct ive_ccl_blob *blob  = md->ccl.blob;
    uint32_t                   bw    = md->roi_w / md->cols;
    uint32_t                   bh    = md->roi_h / md->rows;
    int                        count = 0;
    int                        i;

    out->u8RegionNum = 0;
    if (!md->ccl.count)
        return;
    out->indexofmaxobj  = 0;
    out->areaofmaxobj   = 0;
    out->areaoftotalobj = 0;
    for (i = 0; i < md->ccl.count; i++, blob++)
    {
        MDOBJ_t *object = &out->astRegion[count];

        if (!is_reported(md, i))
            continue;
        object->u32Area   = blob->area * bw * bh;
        object->u16Left   = blob->left * bw + md->roi_x;
        object->u16Right  = (blob->right + 1) * bw + md->roi_x - 1;
        object->u16Top    = blob->top * bh + md->roi_y;
        object->u16Bottom = (blob->bottom + 1) * bh + md->roi_y - 1;
        out->areaoftotalobj += object->u32Area;
        if (object->u32Area > out->areaofmaxobj)
        {
            out->areaofmaxobj  = object->u32Area;
            out->indexofmaxobj = count;
        }
        count++;
    }
    out->u8RegionNum = count;
}

static int find_objects(struct md_object *md, const MDCCL_ctrl_t *ctrl, MDOBJ_DATA_t *out)
{
    struct ive_ccl_ctrl ccl = {ctrl->u16InitAreaThr, ctrl->u16Step};

    if (!md->cols || !md->rows || (md->alg != MDALG_MODE_FG && !md->sad_mask.virt[0]))
        return MI_MD_RET_INIT_ERROR;
    if (!md->blocks.virt[0] && ive_malloc_image(&md->blocks, IVE_IMAGE_U8C1, md->cols, md->cols, md->rows))
        return MI_MD_RET_MALLOC_ERROR;

    if (md->alg == MDALG_MODE_FG)
        blocks_from_mask(md, md->roi_w / md->cols, md->roi_h / md->rows);
    else
        blocks_from_sad(md);

    if (ive_ccl(md->ive, &md->blocks, &md->ccl, &ccl))
    {
        md->ccl.count = 0;
        return MI_MD_RET_INVALID_PARAMETER;
    }
    md_report_objects(md, out);
    return 0;
}

int md_ccl(struct md_object *md, const MDCCL_ctrl_t *ctrl, MDOBJ_DATA_t *out)
{
    int ret;

    if (md_bad_magic(md, "IvaMD_CCL"))
        return MI_MD_RET_INVALID_PARAMETER;
    pthread_mutex_lock(&md->lock);
    ret = find_objects(md, ctrl, out);
    pthread_mutex_unlock(&md->lock);
    return ret;
}

static int fill_blocks(struct md_object *md, uint8_t *out, uint32_t *len)
{
    uint32_t                   size = md->cols * md->rows;
    const struct ive_ccl_blob *blob = md->ccl.blob;
    int                        i, y;

    if (!md->blocks.virt[0])
        return MI_MD_RET_INIT_ERROR;

    memset(md->blocks.virt[0], 0, size);
    for (i = 0; i < md->ccl.count; i++, blob++)
    {
        for (y = blob->top; y <= blob->bottom; y++)
            memset(md->blocks.virt[0] + y * md->cols + blob->left, FOREGROUND, blob->right - blob->left + 1);
    }
    memcpy(out, md->blocks.virt[0], size);
    *len = size;
    return 0;
}

int md_block_result(struct md_object *md, uint8_t *out, uint32_t *len)
{
    int ret;

    if (md_bad_magic(md, "IvaMD_GetMBResult"))
        return MI_MD_RET_INVALID_PARAMETER;
    pthread_mutex_lock(&md->lock);
    ret = fill_blocks(md, out, len);
    pthread_mutex_unlock(&md->lock);
    return ret;
}

int md_motion_count(struct md_object *md, uint32_t *count)
{
    if (md_bad_magic(md, "IvaMD_GetMotionCnt"))
        return MI_MD_RET_INVALID_PARAMETER;
    if (md->alg != MDALG_MODE_FG)
    {
        ALGO_WRN("This function is use for only MD_ALG_MODE_FG.");
        return 0;
    }
    pthread_mutex_lock(&md->lock);
    *count = md->gmm.motion_count;
    pthread_mutex_unlock(&md->lock);
    return 0;
}
