#include <string.h>

#include "vg_internal.h"

void vg_flush_image(MI_IVE_Image_t *image, MI_U32 size)
{
    MI_SYS_FlushInvCache(image->apu8VirAddr[0], size);
    image->u16Reserved = 0;
}

static int alloc_image(struct mve_handle *mve, const struct vg_gate *gate, MI_IVE_Image_t *image,
                       MI_IVE_ImageType_e type, const char *name, int memory)
{
    return MI_MVE_AllocateImage(mve, image, type, gate->width, gate->width, gate->height, name, memory);
}

static int alloc_gate(struct mve_handle *mve, struct vg_gate *gate, int index)
{
    char name[32];

    if (alloc_image(mve, gate, &gate->label, E_MI_IVE_IMAGE_TYPE_U16C1, NULL, MVE_MEMORY_HEAP))
    {
        ALGO_ERR("VG Init Label Fail!!!");
        return VG_ERR_BUFFER;
    }
    if (alloc_image(mve, gate, &gate->parent, E_MI_IVE_IMAGE_TYPE_U16C1, NULL, MVE_MEMORY_HEAP))
    {
        ALGO_ERR("VG Init tamp Fail!!!");
        return VG_ERR_BUFFER;
    }
    snprintf(name, sizeof(name), "VG-Hist%d", index);
    if (alloc_image(mve, gate, &gate->hist, E_MI_IVE_IMAGE_TYPE_U32C1, name, MVE_MEMORY_CONTIGUOUS))
    {
        ALGO_ERR("VG Init Histogram Fail!!!");
        return VG_ERR_BUFFER;
    }
    vg_clear_objects(gate);
    return 0;
}

int IvaVG_Init(struct vg_object *vg)
{
    int i, ret;

    ALGO_MSG("Start VG init - With HW");
    if (!vg_check_ic())
    {
        ALGO_ERR("****** Warning!! IC version check wrong, disable VG Lib ******0x%d ", VG_BUILD);
        return vg->error = VG_ERR_IC;
    }
#ifdef CHIP_IFORD
    ALGO_MSG("IC version check pass");
#else
    ALGO_MSG("IC version check pass, VG Lib ver %d ", VG_VERSION);
#endif

    vg->mve = MI_MVE_Init();
    if (!vg->mve)
    {
        ALGO_ERR("[MVE] Could not create MVE handle");
        return vg->error = VG_ERR_BUFFER;
    }
    for (i = 0; i < vg->line_number; i++)
    {
        vg->error = alloc_gate(vg->mve, &vg->gate[i], i);
        if (vg->error)
            return vg->error;
    }

    vg->background->mve = vg->mve;
    ret                 = vg_background_init(vg->background);
    if (ret)
    {
        ALGO_ERR("VG-MD Init Fail!!! --- Error Number = %d", ret);
        return vg->error = VG_ERR_BACKGROUND;
    }
    ALGO_MSG("VG-MD Init Success!!!");
    ALGO_MSG("VG Init Success!!!");
    return 0;
}

static int detect(struct vg_object *vg, int index)
{
    MI_IVE_OrdStatFilter_t ctrl       = {.eMode = E_MI_IVE_ORD_STAT_FILTER_MODE_MEDIAN};
    struct vg_gate *       gate       = &vg->gate[index];
    MI_IVE_Image_t *       foreground = &vg->background->window[index].foreground;
    MI_IVE_Image_t         mask       = gate->hist;
    struct vg_feature      feature[VG_OBJECTS];
    int                    labels, count, ret;

    mask.eType = E_MI_IVE_IMAGE_TYPE_U8C1;
    vg_flush_image(foreground, gate->size);
    ret = MI_MVE_OrdStatFilter(vg->mve, foreground, &mask, &ctrl, TRUE);
    if (ret)
    {
        ALGO_ERR("MI_MVE_OrdStatFilter Fail!!! --- Error Number = %d", ret);
        return -1;
    }
    vg_flush_image(&mask, gate->size);

    labels = vg_find_objects(gate);
    count  = vg_measure_objects(gate, labels, vg->box_margin, feature);
    vg_cross_detection(vg->cross, index, count, feature, foreground->apu8VirAddr[0]);
    vg_clear_objects(gate);
    return 0;
}

int IvaVG_Run(struct vg_object *vg, uint8_t *image)
{
    int i, ret;

    if (vg->error)
        return VG_ERR_BACKGROUND;

    ret = vg_background_run(vg->background, image);
    if (ret < 0)
        return vg->error = VG_ERR_BUFFER;
    if (ret == VG_BACKGROUND_TRAINING)
        return 0;
    for (i = 0; i < vg->line_number; i++)
    {
        if (detect(vg, i))
            return vg->error = VG_ERR_IC;
    }
    return 0;
}

int IvaVG_GetResult(struct vg_object *vg, MI_VgResult_t *result)
{
    struct vg_cross *cross = vg->cross;
    int              i;

    vg_cross_result(cross, result->alarm);
    memset(result->bounding_box, 0, sizeof(result->bounding_box));
    result->alarm_cnt = cross->box_count;
    for (i = 0; i < cross->box_count; i++)
    {
        result->bounding_box[i].up    = cross->box[i].up;
        result->bounding_box[i].down  = cross->box[i].down;
        result->bounding_box[i].left  = cross->box[i].left;
        result->bounding_box[i].right = cross->box[i].right;
    }
    cross->box_count = 0;
    return 0;
}

void IvaVG_Release(struct vg_object *vg)
{
    int i;

    vg_background_release(vg->background);
    for (i = 0; i < vg->line_number; i++)
    {
        MI_MVE_FreeImage(vg->mve, &vg->gate[i].label);
        MI_MVE_FreeImage(vg->mve, &vg->gate[i].parent);
        MI_MVE_FreeImage(vg->mve, &vg->gate[i].hist);
    }
    MI_MVE_Uninit(vg->mve);
    vg->mve = NULL;
    ALGO_MSG("Release VG buffer - Ok!!!");
}

int IvaVG_Reset(struct vg_object *vg)
{
    int i;

    ALGO_MSG("Start reset function!!!");
    if (vg_background_reset(vg->background))
        return VG_ERR_BACKGROUND;

    ALGO_MSG("Input VG Parameters - W = %d ; H = %d ; Function_State = %d ; Object_Size = %f ; Line_Number = %d ; "
             "Indoor = %d",
             vg->width, vg->height, vg->function_state, vg->min_percent, vg->line_number, vg->indoor);
    for (i = 0; i < vg->line_number; i++)
    {
        const struct vg_line *line = &vg->gate[i].line;

        vg_clear_objects(&vg->gate[i]);
        ALGO_MSG("Line %d = (%d,%d) - (%d,%d)", i, line->first.x, line->first.y, line->second.x, line->second.y);
        ALGO_MSG("Direction %d = (%d,%d) - (%d,%d)", i, line->first_dir.x, line->first_dir.y, line->second_dir.x,
                 line->second_dir.y);
    }
    return 0;
}

void IvaVG_SetForegroundThd(struct vg_object *vg, const MI_VgDetectThd *thd)
{
    vg->background->fixed_thd = thd->function_switch;
    vg->background->thd       = thd->detect_thd;
    ALGO_MSG("Set detection threshold - Switch = %d ; Thd = %d", thd->function_switch, thd->detect_thd);
}

int IvaVG_GetDebugInfo(struct vg_object *vg, MI_VgDebug_t *debug)
{
    int i;

    debug->background_state  = vg->background->state;
#ifndef CHIP_IFORD
    debug->version           = VG_VERSION;
#endif
    debug->debug_object_size = vg->min_percent;
    debug->debug_state       = 0;
    for (i = 0; i < vg->line_number; i++)
    {
        debug->dfp[i]  = vg->gate[i].line.first;
        debug->dsp[i]  = vg->gate[i].line.second;
        debug->dfdp[i] = vg->gate[i].line.first_dir;
        debug->dsdp[i] = vg->gate[i].line.second_dir;
    }
    return 0;
}
