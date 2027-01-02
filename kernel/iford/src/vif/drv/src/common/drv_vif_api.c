#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../hal/pub/hal_vif_datatype_pub.h"
#include "../../inc/drv_vif_common.h"
#include "../../pub/drv_vif_datatype.h"
#include "../../inc/drv_vif_subdev.h"
#include "../../inc/drv_vif_device.h"
#include "../../inc/drv_vif_link.h"
#include "../../inc/drv_vif_devtree.h"
#include "../../../hal/chip/iford/hal_vif.h"
#include "../../inc/drv_vif_event.h"
#include "../../inc/drv_vif_utils.h"
#include "../../inc/drv_vif_log.h"
#include "../../pub/drv_vif_api.h"

#define DRV_VIF_INPUT_CHN(input_id) ((input_id)*4)

s32 DRV_VIF_QueryChnInfo(u32 chn_id, DRV_VIF_ChnInfoType_e info_type, void *chn_info);

s32 DRV_VIF_Init(void)
{
    u32 type;

    DRV_VIF_DevtreeCreate();
    if (DRV_VIF_ClkCtrl(0, E_VIF_CLK_TYPE_ISP, 1))
        return -1;

    for (type = E_VIF_DEVICE_TYPE_CHN; type < E_VIF_DEVICE_TYPE_MAX; type++)
        DRV_VIF_DEVICE_Init(DRV_VIF_GetDevHandle(type));
    return 0;
}

s32 DRV_VIF_Deinit(void)
{
    u32 type;

    for (type = E_VIF_DEVICE_TYPE_CHN; type < E_VIF_DEVICE_TYPE_MAX; type++)
        DRV_VIF_DEVICE_Deinit(DRV_VIF_GetDevHandle(type));
    DRV_VIF_ClkCtrl(0, E_VIF_CLK_TYPE_ISP, 0);
    DRV_VIF_DevtreeRelease();
    return 0;
}

s32 DRV_VIF_GetDrvCap(DRV_VIF_ResType_e eType, u32 res_id, void *resource)
{
    switch (eType)
    {
        case E_DRV_VIF_RES_INPUT:
        {
            DRV_VIF_InputCap_t *cap = resource;

            cap->intf_cap = 0x1F;
            cap->hdr_cap  = 0x7;
            break;
        }
        case E_DRV_VIF_RES_CHN:
        {
            DRV_VIF_ChnCap_t *cap = resource;

            cap->in_pixel_cap       = 0xFFFF;
            cap->out_pixel_cap      = 0xFFFF;
            cap->size_cap.u16Width  = 3900;
            cap->size_cap.u16Height = 2500;
            cap->bCrop              = TRUE;
            cap->bFramerate         = TRUE;
            cap->bPixelShift        = TRUE;
            break;
        }
        case E_DRV_VIF_RES_OUTPUT:
        {
            DRV_VIF_OutputCap_t *cap = resource;

            cap->output_type   = DRV_VIF_LinkGetOutputType(res_id);
            cap->compress_cap  = 0x80;
            cap->in_pixel_cap  = 0xFFFF;
            cap->out_pixel_cap = 0xFFFF;
            cap->bCrop         = TRUE;
            cap->bHdn          = FALSE;
            cap->b3ASta        = FALSE;
            break;
        }
        default:
            break;
    }
    return 0;
}

s32 DRV_VIF_InputCfg(u32 input_id, DRV_VIF_InputCfg_t input_cfg)
{
    VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, DRV_VIF_INPUT_CHN(input_id));

    return sd->ops->chn->s_source(sd, input_cfg.intf_mode);
}

s32 DRV_VIF_SensorCfg(u32 input_id, DRV_VIF_SensorCfg_t sensor_cfg)
{
    return 0;
}

s32 DRV_VIF_EnableInput(u32 input_id)
{
    VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, DRV_VIF_INPUT_CHN(input_id));

    sd->ops->chn->s_source_en(sd, 1);
    return 0;
}

s32 DRV_VIF_DisableInput(u32 input_id)
{
    VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, DRV_VIF_INPUT_CHN(input_id));

    sd->ops->chn->s_source_en(sd, 0);
    return 0;
}

s32 DRV_VIF_ChnCfg(u32 chn_id, DRV_VIF_ChnCfg_t chn_cfg)
{
    VifDevice_t *dev = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_CHN);
    VifSubdev_t *sd  = DRV_VIF_DEVICE_GetSubdev(dev, chn_id);
    s32 width, height;
    chn_format_t format;

    CamOsSpinLock(&dev->lock);
    DRV_VIF_SUBDEV_Reset(sd);

    width              = chn_cfg.win_info.out_rect.u16Width;
    height             = chn_cfg.win_info.out_rect.u16Height;
    format.pixel_shift = E_VIF_SENSOR_PIXEL_SHIFT_OFF;
    format.bit_mode    = E_VIF_SENSOR_BIT_MODE_0;
    format.pixel_width = chn_cfg.win_info.pixel_width;
    DRV_VIF_SUBDEV_ChnSetFormat(sd, format);
    DRV_VIF_SUBDEV_ChnSetCrop(sd, 1, chn_cfg.win_info.out_rect);
    DRV_VIF_SUBDEV_ChnSetCount(sd, height - height * 5 / 1000, chn_cfg.line_cnt, width * height);
    DRV_VIF_SUBDEV_ChnSetFps(sd, chn_cfg.fps);
    DRV_VIF_SUBDEV_ChnSetStreamSel(sd, chn_cfg.mask_sel);
    DRV_VIF_RegisterEventCb(chn_id, E_VIF_EVENT_FRAME_START, chn_cfg.OnChnEvent, chn_cfg.pPrivateData);
    DRV_VIF_RegisterEventCb(chn_id, E_VIF_EVENT_LINE_COUNT_HIT0, chn_cfg.OnChnEvent, chn_cfg.pPrivateData);
    DRV_VIF_RegisterEventCb(chn_id, E_VIF_EVENT_FRAME_END, chn_cfg.OnChnEvent, chn_cfg.pPrivateData);
    DRV_VIF_RegisterEventCb(chn_id, E_VIF_EVENT_FIFO_FULL, chn_cfg.OnChnEvent, chn_cfg.pPrivateData);
    CamOsSpinUnlock(&dev->lock);
    return 0;
}

s32 DRV_VIF_EnableChn(u32 chn_id)
{
    VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chn_id);

    return DRV_VIF_SUBDEV_Enable(sd);
}

s32 DRV_VIF_DisableChn(u32 chn_id)
{
    VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chn_id);

    DRV_VIF_SUBDEV_Disable(sd);
    return 0;
}

inline s32 DRV_VIF_QueryChnInfo(u32 chn_id, DRV_VIF_ChnInfoType_e info_type, void *chn_info)
{
    return 0;
}

s32 DRV_VIF_OutputCfg(u32 output_id, u32 chn_id, DRV_VIF_OutputCfg_t *output_cfg)
{
    VifDevice_t *dev     = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_CHN);
    VifSubdev_t *src_sd  = DRV_VIF_DEVICE_GetSubdev(dev, chn_id);
    VifSubdev_t *dest_sd = DRV_VIF_LinkGetSubdevByOutputId(output_id);
    VifSubdev_t *afifo   = NULL;
    VifLink_t *link;
    VifLinkPathNode_t *node;
    s32 ret = 0;

    CamOsSpinLock(&dest_sd->owner->lock);
    link = DRV_VIF_LinkCreate(src_sd, dest_sd);
    if (!link)
    {
        ret = -1;
        goto out;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(node, &link->path_list_head, path_list_node)
    {
        VifSubdev_t *sd = node->sd_node;

        if (sd->owner->device_type == E_VIF_DEVICE_TYPE_CHN)
        {
        }
        else if (sd->owner->device_type == E_VIF_DEVICE_TYPE_AFIFO)
        {
            sd->ops->afifo->s_chn_sel(sd, src_sd, NULL, NULL);
            afifo = node->sd_node;
        }
        else if (sd->owner->device_type == E_VIF_DEVICE_TYPE_PIPE)
        {
            if (!afifo)
                goto fail;
            sd->ops->pipe->s_afifo_chn_sel(sd, afifo, chn_id);
            sd->ops->pipe->s_crop(sd, output_cfg->crop_en, output_cfg->win.out_rect);
        }
        else if (sd->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
        {
            window_size size;

            size.u16Height = output_cfg->win.out_rect.u16Height;
            size.u16Width  = output_cfg->win.out_rect.u16Width;
            if (sd->ops->wdma->s_window(sd, size, output_cfg->win.pixel_width, output_cfg->compress_mode))
                goto fail;
            DRV_VIF_RegisterFrameEventCb(sd, E_VIF_FRAME_EVENT_WDMA_FRAME_START, output_cfg->OnEventCallBack, output_cfg->pPrivateData);
            DRV_VIF_RegisterFrameEventCb(sd, E_VIF_FRAME_EVENT_WDMA_DONE, output_cfg->OnEventCallBack, output_cfg->pPrivateData);
            DRV_VIF_RegisterFrameEventCb(sd, E_VIF_FRAME_EVENT_WDMA_LINE_CNT, output_cfg->OnEventCallBack, output_cfg->pPrivateData);
            DRV_VIF_RegisterFrameEventCb(sd, E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC, output_cfg->OnEventCallBack, output_cfg->pPrivateData);
            DRV_VIF_RegisterFrameEventCb(sd, E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE, output_cfg->OnEventCallBack, output_cfg->pPrivateData);
        }
    }
    goto out;

fail:
    DRV_VIF_LinkDestroy(link);
    ret = -1;
out:
    CamOsSpinUnlock(&dest_sd->owner->lock);
    return ret;
}

s32 DRV_VIF_EnableOutput(u32 output_id)
{
    VifLink_t *link = DRV_VIF_FindLinkByDestSubdev(DRV_VIF_LinkGetSubdevByOutputId(output_id));
    VifLinkPathNode_t *node;

    if (CAM_OS_LIST_EMPTY(&link->path_list_head))
        return -1;

    CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(node, &link->path_list_head, path_list_node)
    {
        if (node->node_type)
            DRV_VIF_SUBDEV_Enable(node->sd_node);
    }
    return 0;
}

s32 DRV_VIF_DisableOutput(u32 output_id)
{
    VifLink_t *link = DRV_VIF_FindLinkByDestSubdev(DRV_VIF_LinkGetSubdevByOutputId(output_id));
    VifLinkPathNode_t *node;

    if (!link)
        return 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(node, &link->path_list_head, path_list_node)
    {
        if (node->node_type)
            DRV_VIF_SUBDEV_Disable(node->sd_node);
    }
    return 0;
}

s32 DRV_VIF_QueryOutputInfo(u32 output_id, DRV_VIF_OutputInfoType_e info_type, void *output_info)
{
    switch (info_type)
    {
        case E_VIF_OUTPUT_INFO_OUTPUT_STATUS:
        {
            DRV_VIF_OutputStat_t *stat = output_info;
            VifSubdev_t *dest_sd, *src_sd;
            VifInfo_t info;

            CamOsMemset(stat, 0, sizeof(stat));
            dest_sd = DRV_VIF_LinkGetSubdevByOutputId(output_id);
            src_sd  = DRV_VIF_FindSrcSubdevByDestSubdev(dest_sd);
            if (!src_sd || !dest_sd)
                return -1;

            src_sd->ops->chn->g_size_info(src_sd, &info);
            stat->nReceiveWidth  = info.uReceiveWidth;
            stat->nReceiveHeight = info.uReceiveHeight;
            if (dest_sd->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
            {
                WdmaInfo_t wdma_info;

                dest_sd->ops->wdma->g_size_info(dest_sd, &wdma_info);
                stat->nOutputWidth  = wdma_info.uWidth;
                stat->nOutputHeight = wdma_info.uHeight;
            }
            else
            {
                stat->nOutputWidth  = info.uReceiveWidth;
                stat->nOutputHeight = info.uReceiveHeight;
            }
            break;
        }
        default:
            break;
    }
    return 0;
}

s32 DRV_VIF_QueueBuff(u32 output_id, DRV_VIF_BufConf_t *buff_cfg)
{
    VifSubdev_t *sd = DRV_VIF_LinkGetSubdevByOutputId(output_id);

    if (sd->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
        sd->ops->wdma->q_buff(sd, buff_cfg);
    return 0;
}

s32 DRV_VIF_QueryBuffInfo(u32 output_id, DRV_VIF_FrameInfo_t *buff_info)
{
    VifSubdev_t *sd = DRV_VIF_LinkGetSubdevByOutputId(output_id);

    if (sd->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
        sd->ops->wdma->g_buff_info(sd, buff_info);
    return 0;
}

s32 DRV_VIF_DequeueBuff(u32 output_id, DRV_VIF_FrameInfo_t *buff_info)
{
    return 0;
}

s32 DRV_VIF_StreamOnOff(u32 chn_id, MI_BOOL bOnOff, MI_BOOL bFrameSync)
{
    VifSubdev_t *sd = DRV_VIF_DEVICE_GetSubdev(DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_CHN), chn_id);

    sd->ops->chn->s_stream(sd, bOnOff, bFrameSync);
    return 0;
}

s32 DRV_VIF_GetStreamStatus(u32 chn_id, MI_BOOL *bOnOff)
{
    VifSubdev_t *sd = DRV_VIF_DEVICE_GetSubdev(DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_CHN), chn_id);

    sd->ops->chn->g_stream_state(sd, bOnOff);
    return 0;
}

s32 DRV_VIF_PatGenConfig(u32 input_id, DRV_VIF_PatGenCfg_t *tVifPatGen)
{
    u32 chn_id      = DRV_VIF_INPUT_CHN(input_id);
    VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chn_id);
    VifSensorInputFormat_e input_format;
    VifSensorFormat_e format;
    VifBayerMode_e bayer;
    MI_SYS_BayerId_e bayer_id;
    VifGroupSource_e source;
    VifPatInfoParam_t pat_info;
    int derate;
    u32 i;

    switch (tVifPatGen->eInputFmt)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            input_format = E_VIF_SENSOR_INPUT_FORMAT_YUV422;
            format       = E_VIF_SENSOR_FORMAT_16BIT;
            bayer        = E_VIF_RGRG_GBGB;
            break;
        default:
            input_format = E_VIF_SENSOR_INPUT_FORMAT_RGB;
            format       = E_VIF_SENSOR_FORMAT_12BIT;
            bayer_id     = (tVifPatGen->eInputFmt - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;
            if (bayer_id == E_MI_SYS_PIXEL_BAYERID_RG)
                bayer = E_VIF_RGRG_GBGB;
            else if (bayer_id == E_MI_SYS_PIXEL_BAYERID_GR)
                bayer = E_VIF_GRGR_BGBG;
            else if (bayer_id == E_MI_SYS_PIXEL_BAYERID_BG)
                bayer = E_VIF_BGBG_GRGR;
            else if (bayer_id == E_MI_SYS_PIXEL_BAYERID_GB)
                bayer = E_VIF_GBGB_RGRG;
            else
                bayer = E_VIF_RGRG_GBGB;
            break;
    }

    DRV_VIF_SUBDEV_ChnGetSource(sd, &source);

    if (tVifPatGen->nEnable == 1)
    {
        HAL_VIF_PatTgenEn(input_id, E_VIF_DISABLE);
        HAL_VIF_ItuTdmEnable(input_id, E_VIF_DISABLE);
        HAL_VIF_SelectSource(input_id, E_VIF_GROUP_SRC_PATTERN_GEN);
        HAL_VIF_PatSensorArray(input_id, bayer);
        pat_info.PAT_ImgWidthM1   = tVifPatGen->nWidth - 1;
        pat_info.PAT_ImgHeightM1  = tVifPatGen->nHeight - 1;
        pat_info.PAT_VsLine       = 2;
        pat_info.PAT_HsPxl        = 2;
        pat_info.PAT_Hblank       = 0x20;
        pat_info.PAT_Vblank       = 0xC;
        pat_info.PAT_BlkWidthM1   = 0x1F;
        pat_info.PAT_BlkHeightM1  = 0x1F;
        pat_info.PAT_ColorInitIdx = 0;
        pat_info.PAT_ColorPercent = 0;
        pat_info.PAT_FrmChgRate   = 0;
        pat_info.PAT_FrmChgX      = 0;
        pat_info.PAT_FrmChgY      = 0;
        pat_info.PAT_TestYcSwap   = 0;
        pat_info.PAT_Dgen4PMode   = 0;
        pat_info.PAT_PatFdEn      = tVifPatGen->nFieldModeEnable;
        pat_info.PAT_ChnNum       = tVifPatGen->nChn;
        HAL_VIF_PatGenInit(input_id, &pat_info);
        HAL_VIF_SensorRgbIn(input_id, input_format);
        HAL_VIF_SensorHsyncPolarityBt656(input_id, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
        HAL_VIF_SensorVsyncPolarityBt656(input_id, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
        HAL_VIF_SensorFormatGroup(chn_id, E_VIF_SENSOR_PIXEL_SHIFT_OFF, E_VIF_SENSOR_BIT_MODE_1, format);
        HAL_VIF_PatternGenPclkSrc(input_id);

        derate = 0;
        if (tVifPatGen->nChn == 2)
        {
            HAL_VIF_CropEnable(chn_id, E_VIF_DISABLE);
            HAL_VIF_CropEnable(chn_id + 1, E_VIF_DISABLE);
            HAL_VIF_ItuTdmEnable(input_id, E_VIF_ENABLE);
            derate = 1;
        }
        else if (tVifPatGen->nChn == 4)
        {
            for (i = chn_id; i < chn_id + 4; i++)
                HAL_VIF_CropEnable(i, E_VIF_DISABLE);
            HAL_VIF_ItuTdmEnable(input_id, E_VIF_ENABLE);
            derate = 3;
        }
        else
        {
            HAL_VIF_ItuTdmEnable(input_id, E_VIF_DISABLE);
        }
        HAL_VIF_PatDeRate(input_id, derate);
        HAL_VIF_SensorChannelEnable(input_id, tVifPatGen->nEnable);
    }
    else
    {
        switch (source)
        {
            case E_VIF_GROUP_SRC_BT656:
            case E_VIF_GROUP_SRC_BT1120:
                HAL_VIF_SensorHsyncPolarityBt656(input_id, E_VIF_SENSOR_POLARITY_LOW_ACTIVE);
                HAL_VIF_SensorVsyncPolarityBt656(input_id, E_VIF_SENSOR_POLARITY_LOW_ACTIVE);
                HAL_VIF_SelectSource(input_id, E_VIF_GROUP_SRC_BT656_BT1120_ITU);
                HAL_VIF_ItuTdmEnable(input_id, E_VIF_ENABLE);
                HAL_VIF_SensorRgbIn(input_id, E_VIF_SENSOR_INPUT_FORMAT_YUV422);
                break;
            case E_VIF_GROUP_SRC_MIPI_0:
                HAL_VIF_SensorRgbIn(input_id, E_VIF_SENSOR_INPUT_FORMAT_RGB);
                HAL_VIF_CropEnable(chn_id, E_VIF_ENABLE);
                HAL_VIF_SelectSource(input_id, E_VIF_GROUP_SRC_MIPI_0);
                HAL_VIF_ItuTdmEnable(input_id, E_VIF_DISABLE);
                if (input_format == E_VIF_SENSOR_INPUT_FORMAT_YUV422)
                {
                    if (tVifPatGen->nChn == 2)
                    {
                        HAL_VIF_CropEnable(chn_id, E_VIF_ENABLE);
                        HAL_VIF_CropEnable(chn_id, E_VIF_ENABLE);
                    }
                    else if (tVifPatGen->nChn == 4)
                    {
                        for (i = chn_id; i < chn_id + 4; i++)
                            HAL_VIF_CropEnable(chn_id, E_VIF_ENABLE);
                    }
                }
                else
                {
                    HAL_VIF_SensorRgbIn(input_id, E_VIF_SENSOR_INPUT_FORMAT_RGB);
                }
                break;
            case E_VIF_GROUP_SRC_PARALLEL_SENSOR_0:
                HAL_VIF_SensorRgbIn(input_id, E_VIF_SENSOR_INPUT_FORMAT_RGB);
                HAL_VIF_CropEnable(chn_id, E_VIF_ENABLE);
                HAL_VIF_SensorHsyncPolarity(input_id, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
                HAL_VIF_SensorVsyncPolarity(input_id, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
                HAL_VIF_SelectSource(input_id, E_VIF_GROUP_SRC_PARALLEL_SENSOR_0);
                HAL_VIF_ItuTdmEnable(input_id, E_VIF_DISABLE);
                break;
            default:
                break;
        }
    }

    HAL_VIF_SensorYc16Bit(input_id, tVifPatGen->nEnable);
    HAL_VIF_PatTgenEn(input_id, tVifPatGen->nEnable);
    HAL_VIF_PatDgenEn(input_id, tVifPatGen->nEnable);
    return 0;
}

s32 DRV_VIF_DataGenEnable(u32 input_id, u8 Enable)
{
    VifSubdev_t *sd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, DRV_VIF_INPUT_CHN(input_id));
    VifGroupSource_e source;

    DRV_VIF_SUBDEV_ChnGetSource(sd, &source);
    HAL_VIF_PatDgenEn(input_id, Enable);
    HAL_VIF_SensorYc16Bit(input_id, Enable);
    if (Enable)
    {
        switch (source)
        {
            case E_VIF_GROUP_SRC_BT656:
            case E_VIF_GROUP_SRC_BT1120:
            case E_VIF_GROUP_SRC_MIPI_0:
                HAL_VIF_PatDgen4PMode(input_id, 1);
                break;
            default:
                HAL_VIF_PatDgen4PMode(input_id, 0);
                break;
        }
    }
    else
    {
        HAL_VIF_PatDgen4PMode(input_id, Enable);
    }
    HAL_VIF_PatDgenEn(input_id, Enable);
    return 0;
}

s32 DRV_VIF_VirtualGetDrvCap(DRV_VIF_ResType_e eType, u32 res_id, void *resource)
{
    if (eType == E_DRV_VIF_RES_OUTPUT && res_id == 5)
    {
        DRV_VIF_OutputCap_t *cap = resource;

        cap->output_type   = E_DRV_VIF_OUTPUT_TYPE_REAL_ISP;
        cap->compress_cap  = 0x80;
        cap->in_pixel_cap  = 0xFFFF;
        cap->out_pixel_cap = 0xFFFF;
        cap->bCrop         = TRUE;
        cap->bHdn          = FALSE;
        cap->b3ASta        = FALSE;
    }
    else
    {
        DRV_VIF_GetDrvCap(eType, res_id, resource);
    }
    return 0;
}

u32 DRV_VIF_VirtualTransToPhyId(u32 output_id)
{
    if (output_id == 3 || output_id == 5)
        return 3;
    return output_id;
}

s32 DRV_VIF_VirtualOutputCfg(u32 output_id, u32 chn_id, DRV_VIF_OutputCfg_t *output_cfg)
{
    u32 phy_id      = DRV_VIF_VirtualTransToPhyId(output_id);
    VifSubdev_t *sd = DRV_VIF_LinkGetSubdevByOutputId(phy_id);

    if (!DRV_VIF_FindLinkByDestSubdev(sd) || sd->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
        return DRV_VIF_OutputCfg(phy_id, chn_id, output_cfg);
    return 0;
}

s32 DRV_VIF_VirtualEnableOutput(u32 output_id)
{
    return DRV_VIF_EnableOutput(DRV_VIF_VirtualTransToPhyId(output_id));
}

s32 DRV_VIF_VirtualDisableOutput(u32 output_id)
{
    return DRV_VIF_DisableOutput(DRV_VIF_VirtualTransToPhyId(output_id));
}

s32 DRV_VIF_VirtualQueryOutputInfo(u32 output_id, DRV_VIF_OutputInfoType_e info_type, void *output_info)
{
    return DRV_VIF_QueryOutputInfo(DRV_VIF_VirtualTransToPhyId(output_id), info_type, output_info);
}

s32 DRV_VIF_VirtualQueryBuffInfo(u32 output_id, DRV_VIF_FrameInfo_t *buff_info)
{
    return DRV_VIF_QueryBuffInfo(DRV_VIF_VirtualTransToPhyId(output_id), buff_info);
}
