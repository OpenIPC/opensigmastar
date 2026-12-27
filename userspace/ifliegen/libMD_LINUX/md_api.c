#include "md_internal.h"

static struct md_image image32(const MI_MD_IMG_t *image)
{
    struct md_image img = {(uintptr_t)image->pu32PhyAddr, image->pu8VirAddr};

    if (img.phys == (uintptr_t)img.virt)
        img.phys = 0;
    return img;
}

static struct md_image image64(const MI_MD_IMG64_t *image)
{
    struct md_image img = {image->u64PhyAddr, image->pu8VirAddr};

    return img;
}

uint32_t MI_MD_GetLibVersion(void)
{
    return MD_VERSION_NUMBER;
}

MD_HANDLE MI_MD_Init(MI_MD_static_param_t *static_param, MI_MD_param_t *param)
{
    struct md_object *md = NULL;

    ALGO_MSG("MI_MD_Init");
    if (!static_param || (static_param->stride >= static_param->width && static_param->stride <= UINT16_MAX))
        md = md_create(static_param, param);
    if (!md)
        ALGO_ERR("[mi] MD initialize failed ");
    return md;
}

void MI_MD_Uninit(MD_HANDLE handle)
{
    if (!handle)
    {
        ALGO_ERR("[mi] The handle is inconsistent.");
        return;
    }
    ALGO_MSG("MI_MD_Uninit");
    md_destroy(handle);
}

int32_t MI_MD_Run(MD_HANDLE handle, const MI_MD_IMG_t *image)
{
    struct md_image img = image32(image);

    return md_run(handle, &img);
}

int32_t MI_MD_Run64(MD_HANDLE handle, const MI_MD_IMG64_t *image)
{
    struct md_image img = image64(image);

    return md_run(handle, &img);
}

MI_MD_RET MI_MD_Preproc(MD_HANDLE handle, const MI_MD_IMG_t *image, const MI_MD_IMG_t *background, MDPreproc_ctrl_t *ctrl,
                      MDSAD_DATA_t *sad_data, MDblock_info_t *region)
{
    struct md_image img = {(uintptr_t)image->pu32PhyAddr, image->pu8VirAddr};
    struct md_image bg  = {(uintptr_t)background->pu32PhyAddr, background->pu8VirAddr};

    return md_preprocess(handle, &img, &bg, ctrl, sad_data, region);
}

MI_MD_RET MI_MD_SetParam(MD_HANDLE handle, MI_MD_param_t *param)
{
    return md_set_param(handle, param);
}

MI_MD_RET MI_MD_GetParam(MD_HANDLE handle, MI_MD_param_t *param)
{
    return md_get_param(handle, param);
}

MI_MD_RET MI_MD_GetMBResult(MD_HANDLE handle, uint8_t *result_img, uint32_t *result_len)
{
    return md_block_result(handle, result_img, result_len);
}

MI_MD_RET MI_MD_ComputeImageSAD(MD_HANDLE handle, const MI_MD_IMG_t *image, MDSAD_DATA_t *sad_data)
{
    struct md_image img = image32(image);

    return md_compute_sad(handle, &img, sad_data);
}

MI_MD_RET MI_MD_ComputeImageSAD64(MD_HANDLE handle, const MI_MD_IMG64_t *image, MDSAD_DATA_t *sad_data)
{
    struct md_image img = image64(image);

    return md_compute_sad(handle, &img, sad_data);
}

MI_MD_RET MI_MD_CCL(MD_HANDLE handle, MDCCL_ctrl_t *ccl_ctrl, MDOBJ_DATA_t *objects)
{
    return md_ccl(handle, ccl_ctrl, objects);
}

MI_MD_RET MI_MD_GetMotionCnt(MD_HANDLE handle, uint32_t *count)
{
    return md_motion_count(handle, count);
}

MI_MD_RET MI_MD_LightSwitchDetect(MD_HANDLE handle, const MI_MD_IMG_t *image, MDOBJ_DATA_t *objects)
{
    struct md_image img = image32(image);

    return md_light_switch(handle, &img, objects);
}

MI_MD_RET MI_MD_LightSwitchDetect64(MD_HANDLE handle, const MI_MD_IMG64_t *image, MDOBJ_DATA_t *objects)
{
    struct md_image img = image64(image);

    return md_light_switch(handle, &img, objects);
}

void MI_MD_SetTime(MD_HANDLE handle, uint32_t time_diff)
{
    md_set_time(handle, time_diff);
}
