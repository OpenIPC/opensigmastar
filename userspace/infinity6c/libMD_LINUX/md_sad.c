#include <string.h>

#include "md_internal.h"

static int alloc_results(struct md_object *md)
{
    uint32_t shift  = md->mb_size + 2;
    uint16_t width  = md->stride >> shift;
    uint16_t height = md->height >> shift;

    md->sad_stride = (width + 15) & ~15;
    if (ive_alloc_image(&md->sad, IVE_IMAGE_U16C1, md->sad_stride, width, height, "md-ucSadResult")
        || ive_alloc_image(&md->sad_mask, IVE_IMAGE_U8C1, md->sad_stride, width, height, "md-ucThdResult"))
    {
        ive_free_image(&md->sad);
        return MI_MD_RET_MALLOC_ERROR;
    }
    return 0;
}

static void copy_window(const struct md_object *md, MDSAD_DATA_t *out)
{
    uint32_t       shift  = md->mb_size + 2;
    uint32_t       bytes  = md->sad_out == MDSAD_OUT_CTRL_16BIT_SAD ? 2 : 1;
    uint32_t       pitch  = md->sad_stride * bytes;
    uint32_t       length = (md->roi_w >> shift) * bytes;
    const uint8_t *from   = md->sad.virt[0] + (md->roi_y >> shift) * pitch + (md->roi_x >> shift) * bytes;
    uint8_t *      to     = out->paddr;
    int            y;

    for (y = 0; y < md->roi_h >> shift; y++, from += pitch, to += length)
        memcpy(to, from, length);
    out->enOutCtrl = md->sad_out;
    out->stride    = md->stride >> shift;
}

static int compute_sad(struct md_object *md, const struct md_image *image, MDSAD_DATA_t *out)
{
    struct ive_thresh_ctrl copy = {.mode = IVE_THRESH_TRUNC, .low = 0xff};
    struct ive_sad_ctrl    ctrl;
    uint32_t               block;
    int                    ret;

    if (md->alg == MDALG_MODE_FG)
    {
        ALGO_ERR("%s is not support FG mode.", "IvaMD_ComputeImageSAD");
        return MI_MD_RET_INVALID_PARAMETER;
    }
    if (!md->sad_mask.virt[0])
    {
        ret = alloc_results(md);
        if (ret)
            return ret;
    }
    if (md->mb_size >= MDMB_MODE_BUTT || md->sad_out >= MDSAD_OUT_CTRL_BUTT)
        return MI_MD_RET_INVALID_PARAMETER;

    block               = 4 << md->mb_size;
    ctrl.block          = md->mb_size;
    ctrl.out            = md->sad_out;
    ctrl.thresh         = block * block * md->md_thr;
    ctrl.min            = 0;
    ctrl.max            = 0xff;
    md->current.phys[0] = image->phys;
    md->current.virt[0] = image->virt;
    if (ive_sad(md->ive, &md->current, &md->background, &md->sad, &md->sad_mask, &ctrl))
        return MI_MD_RET_INVALID_PARAMETER;

    ive_sync_image(&md->sad, IVE_OWNER_CPU);
    ive_sync_image(&md->sad_mask, IVE_OWNER_CPU);
    md->sad.owner      = IVE_OWNER_NONE;
    md->sad_mask.owner = IVE_OWNER_NONE;
    if (out)
        copy_window(md, out);

    if (md->alg == MDALG_MODE_FRAMEDIFF && ive_thresh(md->ive, &md->current, &md->background, &copy))
        return MI_MD_RET_INVALID_PARAMETER;
    return 0;
}

int md_compute_sad(struct md_object *md, const struct md_image *image, MDSAD_DATA_t *out)
{
    int ret;

    if (md_bad_magic(md, "IvaMD_ComputeImageSAD"))
        return MI_MD_RET_INVALID_PARAMETER;
    pthread_mutex_lock(&md->lock);
    ret = compute_sad(md, image, out);
    pthread_mutex_unlock(&md->lock);
    return ret;
}
