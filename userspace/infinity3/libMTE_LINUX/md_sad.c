/* The difference between the picture and the background, by the vision engine. */
#include "md.h"

void md_sad_free(void)
{
    if (!md.mve)
        return;
    if (md.background.pu8Addr[0])
        MI_MVE_FreeImage(md.mve, &md.background);
    if (md.sad.pu8Addr[0])
        MI_MVE_FreeImage(md.mve, &md.sad);
    MI_MVE_Uninit(md.mve);
    md.mve = NULL;
    memset(&md.background, 0, sizeof(md.background));
    memset(&md.sad, 0, sizeof(md.sad));
}

static MI_RET prepare(int width, int height)
{
    MVE_IMG_INFO info = {md.width, md.height};

    if (md.mve && md.background.u16Width == width && md.background.u16Height == height)
        return MI_RET_SUCCESS;
    md_sad_free();
    md.mve = MI_MVE_Init(&info);
    if (!md.mve)
    {
        ALGO_ERR("[MVE] Could not create MVE handle\n");
        return MI_MD_RET_INVALID_HANDLE;
    }
    if (!MI_MVE_AllocateImage(md.mve, &md.background, MVE_IMAGE_TYPE_U8C1, width, width, height, "ucBackgroundImage", MVE_MEM_ALLOC_TYPE_VIRTUAL) &&
        !MI_MVE_AllocateImage(md.mve, &md.sad, MVE_IMAGE_TYPE_U16C1, width / 4, width / 4, height / 4, "ucSadResult", MVE_MEM_ALLOC_TYPE_VIRTUAL))
        return MI_RET_SUCCESS;
    md_sad_free();
    return MI_MD_RET_MALLOC_ERROR;
}

MI_RET MI_MD_ComputeImageSAD(const U8 *_ucImage, void *psad_result, MDSAD_ctrl_t *psad_ctrl)
{
    const struct md_region *region = &md.region[0];
    int width = region->columns * region->width, height = region->rows * region->height;
    int shift = psad_ctrl->enMode + 2, bytes;
    MVE_SAD_CTRL_S ctrl = {0};
    MVE_IMAGE_S image = {0};
    MI_RET ret;

    if (md.regions != 1)
        return MI_MD_RET_INVALID_PARAMETER;
    if (!region->ready)
        return MI_MD_RET_REGION_INIT_ERROR;
    ret = prepare(width, height);
    if (ret)
        return ret;
    if (psad_ctrl->enMode > MDSAD_MODE_MB_16x16 || psad_ctrl->enOutCtrl > MDSAD_OUT_CTRL_8BIT_SAD)
        return MI_MD_RET_INVALID_PARAMETER;
    ctrl.enMode = (MVE_SAD_MODE_E)psad_ctrl->enMode;
    ctrl.enOutCtrl = psad_ctrl->enOutCtrl == MDSAD_OUT_CTRL_16BIT_SAD ? MVE_SAD_OUT_CTRL_16BIT_SAD : MVE_SAD_OUT_CTRL_8BIT_SAD;
    bytes = psad_ctrl->enOutCtrl == MDSAD_OUT_CTRL_16BIT_SAD ? sizeof(U16) : sizeof(U8);

    md_model_background(md.background.pu8Addr[0]);
    image.enType = MVE_IMAGE_TYPE_U8C1;
    image.pu8Addr[0] = (U8 *)_ucImage + region->y * md.width + region->x;
    image.u16Stride[0] = md.width;
    image.u16Width = width;
    image.u16Height = height;
    md.sad.u16Stride[0] = md.sad.u16Width = width >> shift;
    md.sad.u16Height = height >> shift;
    if (MI_MVE_SAD(md.mve, &image, &md.background, &md.sad, NULL, &ctrl, 1))
        return MI_MD_RET_INVALID_PARAMETER;
    memcpy(psad_result, md.sad.pu8Addr[0], md.sad.u16Width * md.sad.u16Height * bytes);
    return MI_RET_SUCCESS;
}
