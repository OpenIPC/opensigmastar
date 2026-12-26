#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "drv_vif_common.h"
#include "drv_vif_datatype.h"
#include "drv_vif_device.h"
#include "drv_vif_subdev.h"
#include "drv_vif_log.h"
#include "drv_vif_utils.h"
#include "hal_vif_if.h"
#include "vif_macros.h"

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

static u32 _DRV_VIF_SubdevGetPrivSize(VifDeviceType_e dev_type)
{
    u32 size = 0;

    switch (dev_type)
    {
        case E_VIF_DEVICE_TYPE_CHN:
            size = sizeof(VifChnParams_t);
            break;
        case E_VIF_DEVICE_TYPE_AFIFO:
            size = sizeof(VifAfifoParams_t);
            break;
        case E_VIF_DEVICE_TYPE_PIPE:
            size = sizeof(VifPipeParams_t);
            break;
        case E_VIF_DEVICE_TYPE_WDMA:
            size = sizeof(VifWdmaParams_t);
            break;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            size = sizeof(VifIspParams_t);
            break;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            size = sizeof(VifSclParams_t);
            break;
        case E_VIF_DEVICE_TYPE_STA_WDMA:
            size = sizeof(VifStaParams_t);
            break;
        default:
            break;
    }
    return size;
}

static s32 _DRV_VIF_SubdevOpsMemalloc(VifDeviceType_e dev_type, struct DRV_VIF_SubdevOps_s *ops)
{
    switch (dev_type)
    {
        case E_VIF_DEVICE_TYPE_CHN:
            ops->chn = CamOsMemCalloc(1, sizeof(struct DRV_VIF_ChnOps_s));
            return ops->chn ? 0 : -1;
        case E_VIF_DEVICE_TYPE_AFIFO:
            ops->afifo = CamOsMemCalloc(1, sizeof(struct DRV_VIF_AfifoOps_s));
            return ops->afifo ? 0 : -1;
        case E_VIF_DEVICE_TYPE_PIPE:
            ops->pipe = CamOsMemCalloc(1, sizeof(struct DRV_VIF_PipeOps_s));
            return ops->pipe ? 0 : -1;
        case E_VIF_DEVICE_TYPE_WDMA:
            ops->wdma = CamOsMemCalloc(1, sizeof(struct DRV_VIF_WdmaOps_s));
            return ops->wdma ? 0 : -1;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            ops->isp = CamOsMemCalloc(1, sizeof(struct DRV_VIF_IspOps_s));
            return ops->isp ? 0 : -1;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            ops->scl = CamOsMemCalloc(1, sizeof(struct DRV_VIF_SclOps_s));
            return ops->scl ? 0 : -1;
        case E_VIF_DEVICE_TYPE_STA_WDMA:
            ops->sta = CamOsMemCalloc(1, sizeof(struct DRV_VIF_StaOps_s));
            return ops->sta ? 0 : -1;
        default:
            break;
    }
    return 0;
}

static void _DRV_VIF_SubdevOpsMemrelease(VifDeviceType_e dev_type, struct DRV_VIF_SubdevOps_s *ops)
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
        case E_VIF_DEVICE_TYPE_STA_WDMA:
            CamOsMemRelease(ops->sta);
            break;
        default:
            break;
    }
}

s32 DRV_VIF_SubdevInit(VifSubdev_t *sd)
{
    if (!sd->owner)
    {
        VIF_DRV_ERR("Register to any device frist!!");
        return -1;
    }

    sd->subdev_priv = CamOsMemCalloc(1, _DRV_VIF_SubdevGetPrivSize(sd->owner->device_type));
    if (!sd->subdev_priv)
    {
        VIF_DRV_ERR("mem alloc failed !!!\n");
        return -1;
    }
    sd->ops = CamOsMemCalloc(1, sizeof(struct DRV_VIF_SubdevOps_s));
    if (!sd->ops)
        goto OPS_FAIL;
    sd->ops->core = CamOsMemCalloc(1, sizeof(struct DRV_VIF_CoreOps_s));
    if (!sd->ops->core)
        goto CORE_FAIL;
    if (_DRV_VIF_SubdevOpsMemalloc(sd->owner->device_type, sd->ops))
        goto PRIV_OPS_FAIL;
    HAL_VIF_IfSubdevInit(sd);
    return 0;

PRIV_OPS_FAIL:
    CamOsMemRelease(sd->ops->core);
CORE_FAIL:
    CamOsMemRelease(sd->ops);
    sd->ops = NULL;
OPS_FAIL:
    CamOsMemRelease(sd->subdev_priv);
    sd->subdev_priv = NULL;
    VIF_DRV_ERR("mem alloc failed !!!\n");
    return -1;
}

void DRV_VIF_SubdevDeInit(VifSubdev_t *sd)
{
    HAL_VIF_IfSubdevDeInit(sd);
    _DRV_VIF_SubdevOpsMemrelease(sd->owner->device_type, sd->ops);
    CamOsMemRelease(sd->ops->core);
    CamOsMemRelease(sd->ops);
    if (sd->subdev_priv)
        CamOsMemRelease(sd->subdev_priv);
    else
        VIF_DRV_ERR("sd %u priv is NULL", sd->subdev_id);
}

s32 DRV_VIF_SubdevEnable(VifSubdev_t *sd)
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

void DRV_VIF_SubdevDisable(VifSubdev_t *sd)
{
    if (sd->refcnt)
    {
        sd->refcnt--;
        if (!sd->refcnt)
        {
            sd->ops->core->reset(sd);
            sd->ops->core->disable(sd);
            sd->state = E_VIF_SUBDEV_STATE_READY;
        }
    }
}

s32 DRV_VIF_SubdevReset(VifSubdev_t *sd)
{
    return sd->ops->core->reset(sd);
}

void DRV_VIF_SubdevChnSetFormat(VifSubdev_t *sd, VifChnFormat_t chn_format)
{
    if (sd->ops->chn && sd->ops->chn->s_format)
        sd->ops->chn->s_format(sd, chn_format);
}

void DRV_VIF_SubdevChnSetCrop(VifSubdev_t *sd, u8 enable, WINDOW_RECT rect)
{
    if (sd->ops->chn && sd->ops->chn->s_crop)
        sd->ops->chn->s_crop(sd, enable, rect);
}

void DRV_VIF_SubdevChnSetCount(VifSubdev_t *sd, u32 line_cnt0, u32 line_cnt1, u32 total_cnt)
{
    if (sd->ops->chn && sd->ops->chn->s_cnt)
        sd->ops->chn->s_cnt(sd, line_cnt0, line_cnt1, total_cnt);
}

void DRV_VIF_SubdevChnSetStreamSel(VifSubdev_t *sd, u32 sel_chn_id)
{
    if (sd->ops->chn && sd->ops->chn->s_stream_sel)
    {
        if (sd->subdev_id != sel_chn_id)
            sd->ops->chn->s_stream_sel(sd, 2);
    }
}

void DRV_VIF_SubdevChnSetFps(VifSubdev_t *sd, u32 fps)
{
    VifChnParams_t *priv = sd->subdev_priv;

    priv->fps       = fps;
    priv->data_rate = fps * priv->crop_rect.u16Height * priv->crop_rect.u16Width * (8 + priv->format.pixel_width * 2);
}

void DRV_VIF_SubdevChnGetSource(VifSubdev_t *sd, VifGroupSource_e *group_source)
{
    VifChnParams_t *priv = sd->subdev_priv;

    *group_source = priv->source;
}
