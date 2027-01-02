#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "../../../hal/chip/iford/hal_vif_datatype.h"
#include "../../inc/drv_vif_common.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_device.h"
#include "../../inc/drv_vif_subdev.h"
#include "../../inc/drv_vif_log.h"
#include "../../../hal/pub/hal_vif_if.h"

void DRV_VIF_SubdevCeate(VifSubdev_t *sd)
{
    CamOsMemset(sd, 0, sizeof(VifSubdev_t));
    CAM_OS_INIT_LIST_HEAD(&sd->list_node);
    CamOsSpinInit(&sd->lock);
    sd->owner       = NULL;
    sd->ops         = NULL;
    sd->name[0]     = 0;
    sd->subdev_id   = 0xFF;
    sd->subdev_priv = NULL;
    sd->refcnt      = 0;
    sd->grp_id      = 0xFF;
    sd->state       = E_VIF_SUBDEV_STATE_READY;
}

void DRV_VIF_SubdevRelease(VifSubdev_t *sd)
{
    CamOsSpinDeinit(&sd->lock);
    sd->state       = E_VIF_SUBDEV_STATE_INVAILD;
    sd->subdev_id   = 0xFF;
    sd->subdev_priv = NULL;
    sd->grp_id      = 0xFF;
    sd->owner       = NULL;
}

u32 _DRV_VIF_SubdevGetPrivSize(VifDeviceType_e dev_type)
{
    u32 size = 0;

    switch (dev_type)
    {
        case E_VIF_DEVICE_TYPE_CHN:
            size = sizeof(chn_params);
            break;
        case E_VIF_DEVICE_TYPE_AFIFO:
            size = sizeof(afifo_params);
            break;
        case E_VIF_DEVICE_TYPE_PIPE:
            size = sizeof(pipe_params);
            break;
        case E_VIF_DEVICE_TYPE_WDMA:
            size = sizeof(wdma_params);
            break;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            size = sizeof(isp_params);
            break;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            size = 4;
            break;
        default:
            break;
    }
    return size;
}

u32 _DRV_VIF_SubdevOpsMemalloc(VifDeviceType_e dev_type, struct vif_subdev_ops *ops)
{
    switch (dev_type)
    {
        case E_VIF_DEVICE_TYPE_CHN:
            ops->chn = CamOsMemCalloc(1, sizeof(struct chn_ops));
            break;
        case E_VIF_DEVICE_TYPE_AFIFO:
            ops->afifo = CamOsMemCalloc(1, sizeof(struct afifo_ops));
            break;
        case E_VIF_DEVICE_TYPE_PIPE:
            ops->pipe = CamOsMemCalloc(1, sizeof(struct pipe_ops));
            break;
        case E_VIF_DEVICE_TYPE_WDMA:
            ops->wdma = CamOsMemCalloc(1, sizeof(struct wdma_ops));
            break;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            ops->isp = CamOsMemCalloc(1, sizeof(struct isp_ops));
            break;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            ops->scl = CamOsMemCalloc(1, sizeof(struct scl_ops));
            break;
        default:
            break;
    }
    return 0;
}

void _DRV_VIF_SubdevOpsMemrelease(VifDeviceType_e dev_type, struct vif_subdev_ops *ops)
{
    switch (dev_type)
    {
        case E_VIF_DEVICE_TYPE_CHN:
            CamOsMemRelease(ops->chn);
            break;
        case E_VIF_DEVICE_TYPE_AFIFO:
            CamOsMemRelease(ops->afifo);
            break;
        case E_VIF_DEVICE_TYPE_PIPE:
            CamOsMemRelease(ops->pipe);
            break;
        case E_VIF_DEVICE_TYPE_WDMA:
            CamOsMemRelease(ops->wdma);
            break;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            CamOsMemRelease(ops->isp);
            break;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            CamOsMemRelease(ops->scl);
            break;
        default:
            break;
    }
}

s32 DRV_VIF_SUBDEV_Init(VifSubdev_t *sd)
{
    if (!sd->owner)
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("Register to any device frist!!");
        return -1;
    }

    sd->subdev_priv = CamOsMemCalloc(1, _DRV_VIF_SubdevGetPrivSize(sd->owner->device_type));
    sd->ops         = CamOsMemCalloc(1, sizeof(struct vif_subdev_ops));
    sd->ops->core   = CamOsMemCalloc(1, sizeof(struct core_ops));
    _DRV_VIF_SubdevOpsMemalloc(sd->owner->device_type, sd->ops);
    HAL_VIF_IF_SubdevInit(sd);
    return 0;
}

void DRV_VIF_SUBDEV_DeInit(VifSubdev_t *sd)
{
    HAL_VIF_IF_SubdevDeInit(sd);
    _DRV_VIF_SubdevOpsMemrelease(sd->owner->device_type, sd->ops);
    CamOsMemRelease(sd->ops->core);
    CamOsMemRelease(sd->ops);
    if (sd->subdev_priv)
        CamOsMemRelease(sd->subdev_priv);
    else if (DRV_VIF_GetLogLv() & 2)
        CamOsPrintf("sd %u priv is NULL", sd->subdev_id);
}

s32 DRV_VIF_SUBDEV_Enable(VifSubdev_t *sd)
{
    s32 ret = 0;

    if (!sd->refcnt)
    {
        sd->state = E_VIF_SUBDEV_STATE_WORKING;
        ret       = sd->ops->core->enable(sd);
        if (ret)
        {
            sd->ops->core->disable(sd);
            sd->state = E_VIF_SUBDEV_STATE_READY;
            return ret;
        }
    }
    sd->refcnt++;
    return 0;
}

void DRV_VIF_SUBDEV_Disable(VifSubdev_t *sd)
{
    if (sd->refcnt)
    {
        sd->refcnt--;
        if (!sd->refcnt)
        {
            sd->ops->core->disable(sd);
            sd->ops->core->reset(sd);
            sd->state = E_VIF_SUBDEV_STATE_READY;
        }
    }
}

s32 DRV_VIF_SUBDEV_Reset(VifSubdev_t *sd)
{
    return sd->ops->core->reset(sd);
}

void DRV_VIF_SUBDEV_ChnSetFormat(VifSubdev_t *sd, chn_format_t format)
{
    if (sd->ops->chn && sd->ops->chn->s_format)
        sd->ops->chn->s_format(sd, format);
}

void DRV_VIF_SUBDEV_ChnSetCrop(VifSubdev_t *sd, u8 enable, window_rect rect)
{
    if (sd->ops->chn && sd->ops->chn->s_crop)
        sd->ops->chn->s_crop(sd, enable, rect);
}

void DRV_VIF_SUBDEV_ChnSetCount(VifSubdev_t *sd, u32 line_cnt0, u32 line_cnt1, u32 pixel_cnt)
{
    if (sd->ops->chn && sd->ops->chn->s_cnt)
        sd->ops->chn->s_cnt(sd, line_cnt0, line_cnt1, pixel_cnt);
}

void DRV_VIF_SUBDEV_ChnSetStreamSel(VifSubdev_t *sd, u32 sel_chn_id)
{
    if (sd->ops->chn && sd->ops->chn->s_stream_sel)
    {
        if (sd->subdev_id != sel_chn_id)
            sd->ops->chn->s_stream_sel(sd, 2);
    }
}

void DRV_VIF_SUBDEV_ChnSetFps(VifSubdev_t *sd, u32 fps)
{
    chn_params *priv = sd->subdev_priv;

    priv->fps       = fps;
    priv->data_rate = priv->crop_rect.u16Width * priv->crop_rect.u16Height * fps * (8 + priv->format.pixel_width * 2);
}

void DRV_VIF_SUBDEV_ChnGetSource(VifSubdev_t *sd, VifGroupSource_e *group_source)
{
    chn_params *priv = sd->subdev_priv;

    *group_source = priv->source;
}
