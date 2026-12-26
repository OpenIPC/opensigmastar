#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "drv_vif_common.h"
#include "drv_vif_datatype.h"
#include "drv_vif_subdev.h"
#include "drv_vif_device.h"
#include "drv_vif_link.h"
#include "drv_vif_devtree.h"
#include "drv_vif_virt.h"
#include "hal_vif.h"
#include "hal_vif_if.h"
#include "drv_vif_event.h"
#include "drv_vif_utils.h"
#include "drv_vif_log.h"
#include "drv_vif_api.h"
#include "mi_sys_internal.h"
#include "vif_macros.h"

#define VIF_DRV_NULL_ERR(line) VIF_DRV_ERR("[%s][%d] Dereferencing a pointer, error!", __FUNCTION__, line)

s32 DRV_VIF_Init(VifPMStatus_e ePmStatus)
{
    VifDevice_t *   vifDev  = NULL;
    VifDeviceType_e devType = E_VIF_DEVICE_TYPE_CHN;

    if (ePmStatus == E_DRV_VIF_STATUS_ON && DRV_VIF_DevtreeCreate())
        return -1;

    if (DRV_VIF_ClkCtrl(0, E_VIF_CLK_TYPE_ISP, 1))
        goto CLK_FAIL;

    DRV_VIF_HwInit();

    for (devType = E_VIF_DEVICE_TYPE_CHN; devType < E_VIF_DEVICE_TYPE_MAX; devType++)
    {
        vifDev = DRV_VIF_GetDevHandle(devType);
        if (DRV_VIF_DeviceInit(vifDev))
            goto DEV_FAIL;
    }
    DRV_VIF_VirtInit();
    return 0;

DEV_FAIL:
    DRV_VIF_HwDeInit();
    DRV_VIF_ClkCtrl(0, E_VIF_CLK_TYPE_ISP, 0);
CLK_FAIL:
    if (ePmStatus == E_DRV_VIF_STATUS_ON)
        DRV_VIF_DevtreeRelease();
    return -1;
}

s32 DRV_VIF_Deinit(VifPMStatus_e ePmStatus)
{
    VifDevice_t *   vifDev  = NULL;
    VifDeviceType_e devType = E_VIF_DEVICE_TYPE_CHN;

    DRV_VIF_VirtDeInit();
    for (devType = E_VIF_DEVICE_TYPE_CHN; devType < E_VIF_DEVICE_TYPE_MAX; devType++)
    {
        vifDev = DRV_VIF_GetDevHandle(devType);
        DRV_VIF_DeviceDeinit(vifDev);
    }

    DRV_VIF_HwDeInit();

    if (DRV_VIF_ClkCtrl(0, E_VIF_CLK_TYPE_ISP, 0))
        return -1;

    if (ePmStatus == E_DRV_VIF_STATUS_OFF)
        DRV_VIF_DevtreeRelease();
    return 0;
}

s32 DRV_VIF_GetDrvCap(VifResType_e eType, u32 res_id, void *resource)
{
    VifInputCap_t * input  = NULL;
    VifChnCap_t *   chn    = NULL;
    VifOutputCap_t *output = NULL;

    switch (eType)
    {
        case E_DRV_VIF_RES_INPUT:
            input           = resource;
            input->intf_cap = 0x1F;
            input->hdr_cap  = 0x7;
            break;
        case E_DRV_VIF_RES_CHN:
            chn                     = resource;
            chn->in_pixel_cap       = 0xFFFF;
            chn->out_pixel_cap      = 0xFFFF;
            chn->size_cap.u16Width  = 3840;
            chn->size_cap.u16Height = 2160;
            chn->bCrop              = 1;
            chn->bFramerate         = 1;
            chn->bPixelShift        = 1;
            break;
        case E_DRV_VIF_RES_OUTPUT:
            output                = resource;
            output->output_type   = DRV_VIF_LinkGetOutputType(res_id);
            output->compress_cap  = 0x80;
            output->in_pixel_cap  = 0xFFFF;
            output->out_pixel_cap = 0xFFFF;
            output->bCrop         = 1;
            output->bHdn          = 0;
            output->b3ASta        = 0;
            break;
        default:
            break;
    }
    return 0;
}

s32 DRV_VIF_InputCfg(u32 input_id, VifInputCfg_t input_cfg)
{
    s32          ret   = 0;
    u32          chnId = DRV_VIF_INPUT_CHN(input_id);
    VifSubdev_t *chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);

    if (!chnSd)
    {
        VIF_DRV_NULL_ERR(177);
        return -1;
    }
    ret = chnSd->ops->chn->s_source(chnSd, input_cfg.intf_mode);
    return ret;
}

s32 DRV_VIF_SensorCfg(u32 input_id, DRV_VIF_SensorCfg_t sensor_cfg)
{
    return 0;
}

s32 DRV_VIF_EnableInput(u32 input_id)
{
    s32          ret   = 0;
    u32          chnId = DRV_VIF_INPUT_CHN(input_id);
    VifSubdev_t *chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);

    if (!chnSd)
    {
        VIF_DRV_NULL_ERR(200);
        return -1;
    }
    chnSd->ops->chn->s_source_en(chnSd, 1);
    return ret;
}

s32 DRV_VIF_DisableInput(u32 input_id)
{
    s32          ret   = 0;
    u32          chnId = DRV_VIF_INPUT_CHN(input_id);
    VifSubdev_t *chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);

    if (!chnSd)
    {
        VIF_DRV_NULL_ERR(216);
        return -1;
    }
    chnSd->ops->chn->s_source_en(chnSd, 0);
    return ret;
}

s32 DRV_VIF_ChnCfg(u32 chnId, VifChnCfg_t chn_cfg)
{
    s32            ret    = 0;
    VifDevice_t *  chnDev = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_CHN);
    VifSubdev_t *  chnSd  = DRV_VIF_DeviceGetSubdev(chnDev, chnId);
    u16            capW, capH;
    VifChnFormat_t chnFormat;

    if (!chnSd)
    {
        VIF_DRV_NULL_ERR(238);
        return -1;
    }

    CamOsSpinLock(&chnDev->lock);
    DRV_VIF_SubdevReset(chnSd);

    capW = chn_cfg.win_info.out_rect.u16Width;
    capH = chn_cfg.win_info.out_rect.u16Height;

    chnFormat.pixel_width = chn_cfg.win_info.pixel_width;
    chnFormat.bit_mode    = E_VIF_SENSOR_BIT_MODE_0;
    chnFormat.pixel_shift = E_VIF_SENSOR_PIXEL_SHIFT_OFF;

    DRV_VIF_SubdevChnSetFormat(chnSd, chnFormat);
    DRV_VIF_SubdevChnSetCrop(chnSd, 1, chn_cfg.win_info.out_rect);
    DRV_VIF_SubdevChnSetCount(chnSd, capH - capH * 5 / 1000, chn_cfg.line_cnt, capW * capH);
    DRV_VIF_SubdevChnSetFps(chnSd, chn_cfg.fps);
    DRV_VIF_SubdevChnSetStreamSel(chnSd, chn_cfg.mask_sel);

    DRV_VIF_RegisterEventCb(chnId, E_VIF_EVENT_FRAME_START, chn_cfg.OnChnEvent, chn_cfg.pPrivateData);
    DRV_VIF_RegisterEventCb(chnId, E_VIF_EVENT_LINE_COUNT_HIT0, chn_cfg.OnChnEvent, chn_cfg.pPrivateData);
    DRV_VIF_RegisterEventCb(chnId, E_VIF_EVENT_FRAME_END, chn_cfg.OnChnEvent, chn_cfg.pPrivateData);
    DRV_VIF_RegisterEventCb(chnId, E_VIF_EVENT_FIFO_FULL, chn_cfg.OnChnEvent, chn_cfg.pPrivateData);

    if (chn_cfg.sta_set_flag)
        DRV_VIF_RegisterEventCb(chnId, E_VIF_EVENT_LINE_COUNT_HIT1, HAL_VIF_IfStaParamUpdate, NULL);

    CamOsSpinUnlock(&chnDev->lock);
    return ret;
}

s32 DRV_VIF_EnableChn(u32 chnId)
{
    s32          ret   = 0;
    VifSubdev_t *chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);

    if (!chnSd)
    {
        VIF_DRV_NULL_ERR(279);
        return -1;
    }
    DRV_VIF_SubdevEnable(chnSd);
    return ret;
}

s32 DRV_VIF_DisableChn(u32 chnId)
{
    s32          ret   = 0;
    VifSubdev_t *chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);

    if (!chnSd)
    {
        VIF_DRV_NULL_ERR(295);
        return -1;
    }
    DRV_VIF_SubdevDisable(chnSd);
    return ret;
}

s32 DRV_VIF_QueryChnInfo(u32 chnId, VifChnInfoType_e info_type, void *chn_info)
{
    return 0;
}

s32 DRV_VIF_OutputCfg(u32 output_id, u32 chnId, VifOutputCfg_t *output_cfg)
{
    s32                ret = 0;
    WINDOW_SIZE        size;
    VifLink_t *        link     = NULL;
    VifLinkPathNode_t *pathNode = NULL;
    VifSubdev_t *      chnSd = NULL, *destSd = NULL, *tempSd = NULL, *afifoSd = NULL;
    VifDevice_t *      chnDev = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_CHN);

    chnSd  = DRV_VIF_DeviceGetSubdev(chnDev, chnId);
    destSd = DRV_VIF_LinkGetSubdevByOutputId(output_id);
    if (!chnSd || !destSd)
    {
        VIF_DRV_NULL_ERR(326);
        return -1;
    }

    if (DRV_VIF_InIrq())
        CamOsSpinLock(&destSd->owner->lock);
    else
        CamOsSpinLockIrqSave(&destSd->owner->lock);

    if (destSd->state == E_VIF_SUBDEV_STATE_USED || destSd->state == E_VIF_SUBDEV_STATE_WORKING)
    {
        VIF_DRV_MSG("skip outputId:%d config\n", output_id);
        goto EXIT;
    }
    destSd->state = E_VIF_SUBDEV_STATE_USED;

    link = DRV_VIF_LinkCreate(chnSd, destSd);
    if (!link)
    {
        destSd->state = E_VIF_SUBDEV_STATE_READY;
        ret           = -1;
        goto EXIT;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pathNode, &link->path_list_head, path_list_node)
    {
        tempSd = pathNode->sd_node;
        if (tempSd->owner->device_type == E_VIF_DEVICE_TYPE_CHN)
            continue;
        else if (tempSd->owner->device_type == E_VIF_DEVICE_TYPE_AFIFO)
        {
            tempSd->ops->afifo->s_chn_sel(tempSd, chnSd, NULL, NULL);
            afifoSd = pathNode->sd_node;
        }
        else if (tempSd->owner->device_type == E_VIF_DEVICE_TYPE_PIPE)
        {
            if (!afifoSd)
                goto CONFIG_ERR_EXIT;
            tempSd->ops->pipe->s_afifo_chn_sel(tempSd, afifoSd, chnId);
            tempSd->ops->pipe->s_crop(tempSd, output_cfg->crop_en, output_cfg->win.out_rect);
            tempSd->ops->pipe->s_cfa_trans(tempSd, output_cfg->cfa_trans_en, output_cfg->cfa_src_format,
                                           output_cfg->cfa_dst_format);
            tempSd->ops->pipe->s_pipe_fmt_set(tempSd, output_cfg->win.out_rect);
            tempSd->ops->pipe->s_sta_chn_set(tempSd, output_cfg->sta_attr, output_cfg->win.out_rect);
        }
        else if (tempSd->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
        {
            size.u16Height = output_cfg->win.out_rect.u16Height;
            size.u16Width  = output_cfg->win.out_rect.u16Width;
            if (tempSd->ops->wdma->s_window(tempSd, size, output_cfg->win.pixel_width, output_cfg->compress_mode))
                goto CONFIG_ERR_EXIT;
            DRV_VIF_RegisterFrameEventCb(tempSd, E_VIF_FRAME_EVENT_WDMA_FRAME_START, output_cfg->OnEventCallBack,
                                         output_cfg->pPrivateData);
            DRV_VIF_RegisterFrameEventCb(tempSd, E_VIF_FRAME_EVENT_WDMA_DONE, output_cfg->OnEventCallBack,
                                         output_cfg->pPrivateData);
            DRV_VIF_RegisterFrameEventCb(tempSd, E_VIF_FRAME_EVENT_WDMA_LINE_CNT, output_cfg->OnEventCallBack,
                                         output_cfg->pPrivateData);
            DRV_VIF_RegisterFrameEventCb(tempSd, E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC, output_cfg->OnEventCallBack,
                                         output_cfg->pPrivateData);
            DRV_VIF_RegisterFrameEventCb(tempSd, E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE, output_cfg->OnEventCallBack,
                                         output_cfg->pPrivateData);
        }
        else if (tempSd->owner->device_type == E_VIF_DEVICE_TYPE_REAL_ISP)
        {
            if (tempSd->ops->isp->s_connect(tempSd))
                goto CONFIG_ERR_EXIT;
        }
        else if (tempSd->owner->device_type == E_VIF_DEVICE_TYPE_REAL_SCL)
        {
            size.u16Height = output_cfg->win.out_rect.u16Height;
            size.u16Width  = output_cfg->win.out_rect.u16Width;
            if (tempSd->ops->scl->s_connect(tempSd, size))
                goto CONFIG_ERR_EXIT;
        }
    }
    goto EXIT;

CONFIG_ERR_EXIT:
    DRV_VIF_LinkDestroy(link);
    destSd->state = E_VIF_SUBDEV_STATE_READY;
    if (afifoSd && !afifoSd->refcnt)
        afifoSd->state = E_VIF_SUBDEV_STATE_READY;
    ret = -1;
EXIT:
    if (DRV_VIF_InIrq())
        CamOsSpinUnlock(&destSd->owner->lock);
    else
        CamOsSpinUnlockIrqRestore(&destSd->owner->lock);
    return ret;
}

s32 DRV_VIF_EnableOutput(u32 output_id)
{
    s32                ret      = 0;
    VifSubdev_t *      destSd   = DRV_VIF_LinkGetSubdevByOutputId(output_id);
    VifLink_t *        link     = DRV_VIF_FindLinkByDestSubdev(destSd);
    VifLinkPathNode_t *pathNode = NULL;

    if (!link)
    {
        VIF_DRV_NULL_ERR(458);
        return -1;
    }
    if (CAM_OS_LIST_EMPTY(&link->path_list_head))
        return -1;

    CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pathNode, &link->path_list_head, path_list_node)
    {
        if (pathNode->node_type)
            DRV_VIF_SubdevEnable(pathNode->sd_node);
    }
    return ret;
}

s32 DRV_VIF_DisableOutput(u32 output_id)
{
    s32                ret      = 0;
    VifSubdev_t *      destSd   = DRV_VIF_LinkGetSubdevByOutputId(output_id);
    VifLink_t *        link     = DRV_VIF_FindLinkByDestSubdev(destSd);
    VifLinkPathNode_t *pathNode = NULL;

    if (!link)
        return 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pathNode, &link->path_list_head, path_list_node)
    {
        if (pathNode->node_type)
        {
            if (destSd->refcnt == 1)
            {
                DRV_VIF_SubdevReset(pathNode->sd_node);
                DRV_VIF_SubdevDisable(pathNode->sd_node);
            }
            else if (pathNode->sd_node->refcnt)
            {
                pathNode->sd_node->refcnt--;
            }
        }
    }
    return ret;
}

s32 DRV_VIF_QueryOutputInfo(u32 output_id, VifOutputInfoType_e info_type, void *output_info)
{
    s32 ret = 0;

    switch (info_type)
    {
        case E_VIF_OUTPUT_INFO_OUTPUT_STATUS:
        {
            VifWdmaInfo_t    stWdmaInfo;
            VifInfo_t        stVifInfo;
            VifSubdev_t *    chnSd = NULL, *destSd = NULL;
            VifOutputStat_t *outputStats = output_info;

            CamOsMemset(outputStats, 0, sizeof(*outputStats));
            destSd = DRV_VIF_LinkGetSubdevByOutputId(output_id);
            chnSd  = DRV_VIF_FindSrcSubdevByDestSubdev(destSd);
            if (chnSd && destSd)
            {
                CamOsSpinLock(&chnSd->owner->lock);
                chnSd->ops->chn->g_size_info(chnSd, &stVifInfo);
                outputStats->nReceiveWidth  = stVifInfo.uReceiveWidth;
                outputStats->nReceiveHeight = stVifInfo.uReceiveHeight;
                if (destSd->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
                {
                    destSd->ops->wdma->g_size_info(destSd, &stWdmaInfo);
                    outputStats->nOutputWidth  = stWdmaInfo.uWidth;
                    outputStats->nOutputHeight = stWdmaInfo.uHeight;
                    outputStats->wdmaInactive  = stWdmaInfo.inactive;
                    outputStats->wdmaValidCnt  = stWdmaInfo.valid_cnt;
                }
                else
                {
                    outputStats->nOutputWidth  = stVifInfo.uReceiveWidth;
                    outputStats->nOutputHeight = stVifInfo.uReceiveHeight;
                }
                CamOsSpinUnlock(&chnSd->owner->lock);
            }
            else
            {
                ret = -1;
            }
            break;
        }
        default:
            break;
    }
    return ret;
}

s32 DRV_VIF_CheckQueueRoom(u32 output_id)
{
    VifSubdev_t *destSd = DRV_VIF_LinkGetSubdevByOutputId(output_id);

    if (destSd->owner->device_type != E_VIF_DEVICE_TYPE_WDMA)
        return 0;
    return HAL_VIF_IfWdmaCheckRoom(destSd);
}

s32 DRV_VIF_QueueBuff(u32 output_id, VifBufConf_t *buff_cfg)
{
    s32          ret = 0;
    u32          cnt = 0;
    VifSubdev_t *destSd[4];

    for (cnt = 0; cnt < buff_cfg->MultiPushSel.PipeNum; cnt++)
        destSd[cnt] = DRV_VIF_LinkGetSubdevByOutputId(buff_cfg->PipeIdTab[cnt]);

    if (destSd[0]->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
        ret = destSd[0]->ops->wdma->q_buff(destSd, buff_cfg);
    return ret;
}

s32 DRV_VIF_QueryBuffInfo(u32 output_id, DRV_VIF_FrameInfo_t *buff_info)
{
    VifSubdev_t *destSd = DRV_VIF_LinkGetSubdevByOutputId(output_id);

    if (destSd->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
        destSd->ops->wdma->g_buff_info(destSd, buff_info);
    return 0;
}

s32 DRV_VIF_QueryStsInfo(u32 output_id, VifFramesInfo_t *buff_info)
{
    VifSubdev_t *destSd = NULL;
    u64          pts1   = 0;
    u64          pts2   = 0;

    destSd = DRV_VIF_LinkGetSubdevByOutputId(output_id);
    if (destSd->owner->device_type == E_VIF_DEVICE_TYPE_WDMA)
    {
        g_miSysInternalApis.mi_sys_GetCurPts(&pts1);
        destSd->ops->wdma->g_sts_info(destSd, buff_info);
        g_miSysInternalApis.mi_sys_GetCurPts(&pts2);
        DRV_VIF_FrameCalculatePts(buff_info, pts1, pts2);
    }
    return 0;
}

s32 DRV_VIF_DequeueBuff(u32 output_id, VifFrameInfo_t *buff_info)
{
    return 0;
}

s32 DRV_VIF_StreamOnOff(u32 chnId, MI_BOOL bOnOff, MI_BOOL bFrameSync)
{
    s32          ret    = 0;
    VifDevice_t *chnDev = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_CHN);
    VifSubdev_t *chnSd  = DRV_VIF_DeviceGetSubdev(chnDev, chnId);

    if (!chnSd)
    {
        VIF_DRV_NULL_ERR(635);
        return -1;
    }
    chnSd->ops->chn->s_stream(chnSd, bOnOff, bFrameSync);
    return ret;
}

s32 DRV_VIF_GetStreamStatus(u32 chnId, MI_BOOL *bOnOff)
{
    s32          ret    = 0;
    VifDevice_t *chnDev = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_CHN);
    VifSubdev_t *chnSd  = DRV_VIF_DeviceGetSubdev(chnDev, chnId);

    if (!chnSd)
    {
        VIF_DRV_NULL_ERR(651);
        return -1;
    }
    chnSd->ops->chn->g_stream_state(chnSd, bOnOff);
    return ret;
}

s32 DRV_VIF_PatGenConfig(u32 input_id, VifPatGenCfg_t *tVifPatGen)
{
    u32                    chnCnt = 0;
    VifGroupSource_e       groupSource;
    VifBayerMode_e         eBayerID      = E_VIF_RGRG_GBGB;
    VifSensorInputFormat_e eInputFmt     = E_VIF_SENSOR_INPUT_FORMAT_RGB;
    VifSensorFormat_e      eSensorFormat = E_VIF_SENSOR_FORMAT_12BIT;
    MI_SYS_BayerId_e       peBayerId     = E_MI_SYS_PIXEL_BAYERID_RG;
    u32                    chnId         = DRV_VIF_INPUT_CHN(input_id);
    VifSubdev_t *          chnSd         = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);
    VifPclk_e              eClk          = E_VIF_PCLK_MIPI_00;

    if (tVifPatGen->eInputFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || tVifPatGen->eInputFmt == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || tVifPatGen->eInputFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || tVifPatGen->eInputFmt == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        eInputFmt     = E_VIF_SENSOR_INPUT_FORMAT_YUV422;
        eSensorFormat = E_VIF_SENSOR_FORMAT_16BIT;
    }
    else
    {
        peBayerId = (tVifPatGen->eInputFmt - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;
        if (peBayerId == E_MI_SYS_PIXEL_BAYERID_RG)
        {
            eBayerID = E_VIF_RGRG_GBGB;
        }
        else if (peBayerId == E_MI_SYS_PIXEL_BAYERID_GR)
        {
            eBayerID = E_VIF_GRGR_BGBG;
        }
        else if (peBayerId == E_MI_SYS_PIXEL_BAYERID_BG)
        {
            eBayerID = E_VIF_BGBG_GRGR;
        }
        else if (peBayerId == E_MI_SYS_PIXEL_BAYERID_GB)
        {
            eBayerID = E_VIF_GBGB_RGRG;
        }
        eInputFmt     = E_VIF_SENSOR_INPUT_FORMAT_RGB;
        eSensorFormat = E_VIF_SENSOR_FORMAT_12BIT;
    }
    if (!chnSd)
    {
        VIF_DRV_NULL_ERR(704);
        return -1;
    }
    DRV_VIF_SubdevChnGetSource(chnSd, &groupSource);

    if (tVifPatGen->nEnable == 1)
    {
        VifPatInfoParam_t patInfo;

        HAL_VIF_PatTgenEn(input_id, E_VIF_DISABLE);
        HAL_VIF_ItuTdmEnable(input_id, E_VIF_DISABLE);
        HAL_VIF_SetPclkSource(input_id, E_VIF_PCLK_12MHZ, 0, 0);
        HAL_VIF_SelectSource(input_id, E_VIF_GROUP_SRC_PATTERN_GEN);

        HAL_VIF_PatSensorArray(input_id, eBayerID);
        patInfo.PAT_ImgWidthM1   = tVifPatGen->nWidth - 1;
        patInfo.PAT_ImgHeightM1  = tVifPatGen->nHeight - 1;
        patInfo.PAT_VsLine       = 2;
        patInfo.PAT_HsPxl        = 2;
        patInfo.PAT_Hblank       = 0x20;
        patInfo.PAT_Vblank       = 0x20;
        patInfo.PAT_BlkWidthM1   = 0x1F;
        patInfo.PAT_BlkHeightM1  = 0x1F;
        patInfo.PAT_ColorInitIdx = 0;
        patInfo.PAT_ColorPercent = 0;
        patInfo.PAT_FrmChgRate   = 0;
        patInfo.PAT_FrmChgX      = 0;
        patInfo.PAT_FrmChgY      = 0;
        patInfo.PAT_TestYcSwap   = 0;
        patInfo.PAT_PatFdEn      = tVifPatGen->nFieldModeEnable;
        patInfo.PAT_ChnNum       = tVifPatGen->nChn;
        patInfo.PAT_Dgen4PMode   = 0;
        HAL_VIF_PatGenInit(input_id, &patInfo);

        HAL_VIF_SensorRgbIn(input_id, eInputFmt);
        HAL_VIF_SensorHsyncPolarityBt656(input_id, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
        HAL_VIF_SensorVsyncPolarityBt656(input_id, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
        HAL_VIF_SensorFormatGroup(chnId, E_VIF_SENSOR_PIXEL_SHIFT_OFF, E_VIF_SENSOR_BIT_MODE_1, eSensorFormat);

        if (!tVifPatGen->nHdrMode)
        {
            switch (tVifPatGen->nChn)
            {
                case 2:
                    HAL_VIF_CropEnable(chnId, E_VIF_DISABLE);
                    HAL_VIF_CropEnable(chnId + 1, E_VIF_DISABLE);
                    HAL_VIF_ItuTdmEnable(input_id, E_VIF_ENABLE);
                    HAL_VIF_PatDeRate(input_id, 1);
                    break;
                case 4:
                    for (chnCnt = chnId; chnCnt < chnId + 4; chnCnt++)
                        HAL_VIF_CropEnable(chnCnt, E_VIF_DISABLE);
                    HAL_VIF_ItuTdmEnable(input_id, E_VIF_ENABLE);
                    HAL_VIF_PatDeRate(input_id, 3);
                    break;
                default:
                    HAL_VIF_ItuTdmEnable(input_id, E_VIF_DISABLE);
                    HAL_VIF_PatDeRate(input_id, 0);
                    break;
            }
        }
        else
        {
            HAL_VIF_HdrModeEn(input_id, tVifPatGen->nHdrMode);
            HAL_VIF_HdrVsyncModeSet(input_id, 0);
            HAL_VIF_HdrColorIndex(input_id, tVifPatGen->nF2ColorIndex);
            HAL_VIF_HdrOffsetSet(input_id, 0xA0);
        }
        HAL_VIF_SensorChannelEnable(input_id, tVifPatGen->nEnable);
    }
    else
    {
        switch (groupSource)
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
                HAL_VIF_CropEnable(chnId, E_VIF_ENABLE);
                HAL_VIF_SelectSource(input_id, E_VIF_GROUP_SRC_MIPI_0);
                HAL_VIF_ItuTdmEnable(input_id, E_VIF_DISABLE);
                if (eInputFmt == E_VIF_SENSOR_INPUT_FORMAT_YUV422)
                {
                    switch (tVifPatGen->nChn)
                    {
                        case 2:
                            HAL_VIF_CropEnable(chnId, E_VIF_ENABLE);
                            HAL_VIF_CropEnable(chnId + 1, E_VIF_ENABLE);
                            break;
                        case 4:
                            for (chnCnt = chnId; chnCnt < chnId + 4; chnCnt++)
                                HAL_VIF_CropEnable(chnCnt, E_VIF_ENABLE);
                            break;
                        default:
                            break;
                    }
                }
                else
                {
                    HAL_VIF_SensorRgbIn(input_id, E_VIF_SENSOR_INPUT_FORMAT_RGB);
                }
                break;
            case E_VIF_GROUP_SRC_PARALLEL_SENSOR_0:
                HAL_VIF_SensorRgbIn(input_id, E_VIF_SENSOR_INPUT_FORMAT_RGB);
                HAL_VIF_CropEnable(chnId, E_VIF_ENABLE);
                HAL_VIF_SensorHsyncPolarity(input_id, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
                HAL_VIF_SensorVsyncPolarity(input_id, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
                HAL_VIF_SelectSource(input_id, E_VIF_GROUP_SRC_PARALLEL_SENSOR_0);
                HAL_VIF_ItuTdmEnable(input_id, E_VIF_DISABLE);
                break;
            default:
                break;
        }
        HAL_VIF_GetPclkSource(input_id, groupSource, &eClk);
        HAL_VIF_SetPclkSource(input_id, eClk, 0, 0);
    }
    HAL_VIF_SensorYc16Bit(input_id, tVifPatGen->nEnable);
    HAL_VIF_PatTgenEn(input_id, tVifPatGen->nEnable);
    HAL_VIF_PatDgenEn(input_id, tVifPatGen->nEnable);
    return 0;
}

s32 DRV_VIF_DataGenEnable(u32 input_id, u8 Enable)
{
    u32              chnId = DRV_VIF_INPUT_CHN(input_id);
    VifSubdev_t *    chnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);
    VifGroupSource_e groupSource;

    if (!chnSd)
    {
        VIF_DRV_NULL_ERR(860);
        return -1;
    }
    DRV_VIF_SubdevChnGetSource(chnSd, &groupSource);
    HAL_VIF_PatDgenEn(input_id, Enable);
    HAL_VIF_SensorYc16Bit(input_id, Enable);
    if (Enable)
    {
        switch (groupSource)
        {
            case E_VIF_GROUP_SRC_BT656:
            case E_VIF_GROUP_SRC_BT1120:
            case E_VIF_GROUP_SRC_MIPI_0:
            case E_VIF_GROUP_SRC_BT656_BT1120_ITU:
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

s32 DRV_VIF_VirtGetDrvCap(VifResType_e eType, u32 res_id, void *resource)
{
    if (eType == E_DRV_VIF_RES_OUTPUT)
        res_id = res_id < VIF_PHY_OUTPUT_MAX ? res_id : VIF_PHY_OUTPUT_MAX - 2;
    else if (eType == E_DRV_VIF_RES_INPUT)
        res_id = res_id < VIF_PHY_INPUT_MAX ? res_id : VIF_PHY_INPUT_MAX - 1;
    else if (eType == E_DRV_VIF_RES_CHN)
        res_id = res_id < VIF_PHY_CHN_MAX ? res_id : VIF_PHY_CHN_MAX - 1;
    DRV_VIF_GetDrvCap(eType, res_id, resource);
    return 0;
}

s32 DRV_VIF_VirtInputCfg(u32 input_id, VifInputCfg_t input_cfg)
{
    u32           phyInputId = DRV_VIF_VirtInputIdTransToPhyId(input_id);
    u32           chnId      = DRV_VIF_INPUT_CHN(phyInputId);
    VifSubdev_t * chnSd      = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, chnId);
    VifIntfMode_e intfMode;

    if (!chnSd)
        return -1;
    chnSd->ops->chn->g_source(chnSd, &intfMode);
    if (!chnSd->refcnt || intfMode == E_DRV_VIF_MODE_PATGEN)
        return DRV_VIF_InputCfg(phyInputId, input_cfg);
    return 0;
}

s32 DRV_VIF_VirtEnableInput(u32 input_id)
{
    u32 phyInputId = DRV_VIF_VirtInputIdTransToPhyId(input_id);

    return DRV_VIF_EnableInput(phyInputId);
}

s32 DRV_VIF_VirtDisableInput(u32 input_id)
{
    u32 phyInputId = DRV_VIF_VirtInputIdTransToPhyId(input_id);

    return DRV_VIF_DisableInput(phyInputId);
}

s32 DRV_VIF_VirtQueryInputInfo(u32 input_id, VifInputInfoType_e info_type, VifInputInfo_t *input_info)
{
    return 0;
}

s32 DRV_VIF_VirtChnCfg(u32 virt_chn_id, VifChnCfg_t chn_cfg)
{
    s32          ret      = 0;
    u32          phyChnId = DRV_VIF_VirtChnIdTransToPhyId(virt_chn_id);
    VifSubdev_t *phyChnSd = DRV_VIF_GetSubDevHandle(E_VIF_DEVICE_TYPE_CHN, phyChnId);

    if (!phyChnSd)
        return -1;
    chn_cfg.mask_sel = DRV_VIF_VirtChnIdTransToPhyId(chn_cfg.mask_sel);
    if (!phyChnSd->refcnt)
    {
        ret = DRV_VIF_ChnCfg(phyChnId, chn_cfg);
        if (!ret)
            ret = DRV_VIF_VirtCheckListAddExternalCmd(virt_chn_id, phyChnId);
    }
    return ret;
}

s32 DRV_VIF_VirtEnableChn(u32 chn_id)
{
    u32 phyInputId = DRV_VIF_VirtChnIdTransToPhyId(chn_id);

    return DRV_VIF_EnableChn(phyInputId);
}

s32 DRV_VIF_VirtDisableChn(u32 chn_id)
{
    u32 phyInputId = DRV_VIF_VirtChnIdTransToPhyId(chn_id);

    return DRV_VIF_DisableChn(phyInputId);
}

s32 DRV_VIF_VirtStreamOnOff(u32 chn_id, MI_BOOL bOnOff, MI_BOOL bFrameSync)
{
    u32             ret      = 0;
    VifChnParams_t *chnPa    = NULL;
    u32             phyChnId = DRV_VIF_VirtChnIdTransToPhyId(chn_id);
    VifDevice_t *   chnDev   = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_CHN);
    VifSubdev_t *   chnSd    = DRV_VIF_DeviceGetSubdev(chnDev, phyChnId);

    if (!chnSd)
        return -1;
    chnPa = chnSd->subdev_priv;
    if (bOnOff)
    {
        chnPa->maskChnBit |= 1 << chn_id;
        ret = DRV_VIF_StreamOnOff(phyChnId, bOnOff, bFrameSync);
    }
    else
    {
        chnPa->maskChnBit &= ~(1 << chn_id);
        if (!chnPa->maskChnBit)
            ret = DRV_VIF_StreamOnOff(phyChnId, bOnOff, bFrameSync);
    }
    return ret;
}

s32 DRV_VIF_VirtGetStreamStatus(u32 chn_id, MI_BOOL *bOnOff)
{
    u8              i            = 0;
    u32             ret          = 0;
    u32             unMaskChnCnt = 0;
    VifChnParams_t *chnPa        = NULL;
    u32             phyChnId     = DRV_VIF_VirtChnIdTransToPhyId(chn_id);
    VifDevice_t *   chnDev       = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_CHN);
    VifSubdev_t *   chnSd        = DRV_VIF_DeviceGetSubdev(chnDev, phyChnId);

    if (!chnSd)
        return -1;
    chnPa = chnSd->subdev_priv;
    for (i = 0; i < VIF_VIRT_CHN_MAX; i++)
    {
        if (chnPa->maskChnBit & (1 << i))
            unMaskChnCnt++;
    }
    if (unMaskChnCnt && !(chnPa->maskChnBit & (1 << chn_id)))
        *bOnOff = 0;
    else
        ret = DRV_VIF_GetStreamStatus(phyChnId, bOnOff);
    return ret;
}

s32 DRV_VIF_VirtQueryChnInfo(u32 chn_id, VifChnInfoType_e info_type, void *chn_info)
{
    u32 phyInputId = DRV_VIF_VirtChnIdTransToPhyId(chn_id);

    return DRV_VIF_QueryChnInfo(phyInputId, info_type, chn_info);
}

static void _DRV_VIF_OutputCfgUndo(VifSubdev_t *destSd, VifSubdev_t *afifoSd)
{
    VifAfifoParams_t *afifoPa = afifoSd->subdev_priv;

    if (DRV_VIF_InIrq())
        CamOsSpinLock(&destSd->owner->lock);
    else
        CamOsSpinLockIrqSave(&destSd->owner->lock);

    DRV_VIF_LinkDestroy(DRV_VIF_FindLinkByDestSubdev(destSd));
    destSd->state = E_VIF_SUBDEV_STATE_READY;
    if (!afifoSd->refcnt && afifoPa->transfer_mode == E_VIF_AFIFO_TRANSFOR_MODE_ONE_CHN)
        afifoSd->state = E_VIF_SUBDEV_STATE_READY;

    if (DRV_VIF_InIrq())
        CamOsSpinUnlock(&destSd->owner->lock);
    else
        CamOsSpinUnlockIrqRestore(&destSd->owner->lock);
}

s32 DRV_VIF_VirtOutputCfg(u32 virt_output_id, u32 virt_chn_id, VifOutputCfg_t *output_cfg)
{
    s32          ret     = 0;
    VifSubdev_t *destSd  = NULL;
    VifSubdev_t *afifoSd = NULL;
    u32          phyOutputId;
    u32          phyChnId;
    u8           newLink;

    phyChnId    = DRV_VIF_VirtChnIdTransToPhyId(virt_chn_id);
    phyOutputId = DRV_VIF_VirtOutputIdTransToPhyId(virt_output_id);
    destSd      = DRV_VIF_LinkGetSubdevByOutputId(phyOutputId);
    newLink     = destSd->state != E_VIF_SUBDEV_STATE_USED && destSd->state != E_VIF_SUBDEV_STATE_WORKING;

    if (DRV_VIF_OutputCfg(phyOutputId, phyChnId, output_cfg))
    {
        ret = -1;
        goto EXIT;
    }

    afifoSd = DRV_VIF_FindSubdevInLink(DRV_VIF_FindLinkByDestSubdev(destSd), E_VIF_DEVICE_TYPE_AFIFO);
    ret     = DRV_VIF_VirtCheckListAddFifoMuxCmd(phyChnId, afifoSd->subdev_id);

    if (!ret && destSd->owner->device_type == E_VIF_DEVICE_TYPE_REAL_ISP)
        ret = DRV_VIF_VirtAddFifoMuxSwitchItem(virt_chn_id, afifoSd->subdev_id, phyChnId);
    if (ret && newLink)
        _DRV_VIF_OutputCfgUndo(destSd, afifoSd);
EXIT:
    return ret;
}

s32 DRV_VIF_VirtEnableOutput(u32 output_id)
{
    s32 ret         = 0;
    u32 phyOutputId = DRV_VIF_VirtOutputIdTransToPhyId(output_id);

    ret = DRV_VIF_EnableOutput(phyOutputId);
    return ret;
}

s32 DRV_VIF_VirtDisableOutput(u32 output_id)
{
    s32 ret         = 0;
    u32 phyOutputId = DRV_VIF_VirtOutputIdTransToPhyId(output_id);

    ret = DRV_VIF_DisableOutput(phyOutputId);
    return ret;
}

s32 DRV_VIF_VirtQueryOutputInfo(u32 output_id, VifOutputInfoType_e info_type, void *output_info)
{
    s32 ret         = 0;
    u32 phyOutputId = DRV_VIF_VirtOutputIdTransToPhyId(output_id);

    ret = DRV_VIF_QueryOutputInfo(phyOutputId, info_type, output_info);
    return ret;
}

s32 DRV_VIF_VirtQueryBuffInfo(u32 output_id, DRV_VIF_FrameInfo_t *buff_info)
{
    s32 ret         = 0;
    u32 phyOutputId = DRV_VIF_VirtOutputIdTransToPhyId(output_id);

    ret = DRV_VIF_QueryBuffInfo(phyOutputId, buff_info);
    return ret;
}

s32 DRV_VIF_VirtQueryStsInfo(u32 output_id, VifFramesInfo_t *buff_info)
{
    s32 ret         = 0;
    u32 phyOutputId = DRV_VIF_VirtOutputIdTransToPhyId(output_id);

    ret = DRV_VIF_QueryStsInfo(phyOutputId, buff_info);
    return ret;
}

s32 DRV_VIF_IqParamSet(u8 nSensorPad, VIF_IqCfg_t *iqcfg)
{
    return HAL_VIF_IfIqParamSet(nSensorPad, iqcfg);
}

s32 DRV_VIF_NormalWdmaCfg(u16 wdma_id, u16 width, u16 height, VIF_DATAPRECISION in_prec)
{
    return HAL_VIF_IfNormalWdmaCfg(wdma_id, width, height, in_prec);
}

s32 DRV_VIF_NormalWdmaQueueBuff(u16 wdma_id, u64 addr, u16 multi_push_en)
{
    return HAL_VIF_IfNormalWdmaQueueBuff(wdma_id, addr, multi_push_en);
}

s32 DRV_VIF_StaWdmaQueueBuff(u8 ae_pipe, u8 af_pipe, u64 phy_addr_ae, u64 phy_addr_af, u32 ae_size, u32 af_size)
{
    s32 ret = 0;

    return ret;
}

s32 DRV_VIF_MultiPushSet(VIF_MultiPush_t cfg)
{
    return HAL_VIF_IfMultiPushSet(cfg);
}

s32 DRV_VIF_GetAiPathCfg(DRV_VIF_AiCfgDesc_t cfg_desc, DRV_VIF_AiPathCfg_t *ai_cfg)
{
    return HAL_VIF_IfGetAiPathCfg(cfg_desc, ai_cfg);
}

void DRV_VIF_SetStaRegUpdateMode(VIF_StaUpdateCfg_t *sta_cfg)
{
    HAL_VIF_IfSetStaRegUpdateMode(sta_cfg);
}

int DRV_VIF_GetAiPipeMsg(DRV_VIF_AiPipeParam_t stPipeParam, DRV_VIF_AiPipeMsg_t *pstPipeMsg)
{
    s32            ret = 0;
    VifAiPipeMsg_t stPipeMsg;

    CamOsMemset(&stPipeMsg, 0, sizeof(VifAiPipeMsg_t));

    ret = HAL_VIF_IfGetAiPipeMsg(stPipeParam, &stPipeMsg);
    if (ret)
    {
        VIF_DRV_ERR("[%s] alloc pipe failed!\n", __FUNCTION__);
        ret = -1;
    }
    else
    {
        pstPipeMsg->pipe_cnt       = stPipeMsg.pipe_cnt;
        pstPipeMsg->pipe_tab[0][0] = stPipeMsg.pipe_sef;
        pstPipeMsg->pipe_tab[1][0] = stPipeMsg.pipe_lef;
        pstPipeMsg->pipe_tab[2][0] = stPipeMsg.pipe_scal;
        pstPipeMsg->pipe_tab[3][0] = stPipeMsg.pipe_sta0;
        pstPipeMsg->pipe_tab[4][0] = stPipeMsg.pipe_sta1;
        pstPipeMsg->pipe_tab[0][2] = 0;
        pstPipeMsg->pipe_tab[1][2] = 0;
        pstPipeMsg->pipe_tab[2][2] = 0;
        pstPipeMsg->pipe_tab[3][2] = 1;
        pstPipeMsg->pipe_tab[4][2] = 1;
    }
    HAL_VIF_IfPipePhyIdtoLogicId(&pstPipeMsg->pipe_tab[0][1], &pstPipeMsg->pipe_tab[1][1], pstPipeMsg->pipe_tab[0][0],
                                 pstPipeMsg->pipe_tab[1][0], stPipeParam.bind_mode, stPipeParam.scl_en);
    return ret;
}

void DRV_VIF_FreePipe(u8 outputId)
{
    u8 pipe, phyPipeId;

    pipe = DRV_VIF_VirtOutputIdTransToPhyId(outputId);
    if (HAL_VIF_IfPipeLogicIdToPhyId(pipe, &phyPipeId) == -1)
        return;
    HAL_VIF_IfCfaDisable(phyPipeId);
    HAL_VIF_FreePipe(phyPipeId);
}

s32 DRV_VIF_StaSetUpdate(void *pIspVifStaParam)
{
    return HAL_VIF_IfStaSetUpdate(pIspVifStaParam);
}

s32 DRV_VIF_GetMetaDataSize(MI_U8 u8DevId, MI_U32 *pu32MetaDataSize)
{
    return HAL_VIF_IfGetMetaDataSize(u8DevId, pu32MetaDataSize);
}

void DRV_VIF_SaclerDownSet(u16 wdma_id, scalercfg_t *cfg)
{
    HAL_VIF_IfSaclerDownSet(wdma_id, cfg);
}

void DRV_VIF_Log12to8Set(u16 wdma_id, log12to8cfg_t *cfg)
{
    HAL_VIF_IfLog12to8Set(wdma_id, cfg);
}

s32 DRV_VIF_CfaTransSet(u32 snr_pad, u8 cfa_en, u8 out_bayer_id)
{
    HAL_VIF_IfPipeCfaCfgTabSet(snr_pad, cfa_en, 0xFF, out_bayer_id);
    return 0;
}

static u8 _DRV_VIF_OutputIdToPipeId(u32 outputid)
{
    u8 pipe = 0;

    if (outputid < VIF_PHY_OUTPUT_MAX)
    {
        if (outputid > 2)
        {
            if (outputid == 5)
            {
                pipe = 2;
            }
            else
            {
                VifSubdev_t *ispDev = DRV_VIF_LinkGetSubdevByOutputId(outputid);

                pipe = ispDev->subdev_id;
            }
        }
        else
        {
            pipe = outputid;
        }
    }
    return pipe;
}

void DRV_VIF_CfaTransSetToReg(u32 outputid)
{
    u8           pipeCnt, pipeTmp, snrPad, cfaEn, inBayerId, outBayerId;
    u8           pipeId[5], cfaPipe;
    VifSubdev_t *pipeSd  = NULL;
    VifDevice_t *pipeDev = DRV_VIF_GetDevHandle(E_VIF_DEVICE_TYPE_PIPE);

    cfaPipe = _DRV_VIF_OutputIdToPipeId(outputid);

    HAL_VIF_IfPipeIdToSnrPad(cfaPipe, &snrPad);
    HAL_VIF_IfPipeCfaCfgTabGet(snrPad, &cfaEn, &inBayerId, &outBayerId);

    HAL_VIF_IfSnrPadToPipeId(snrPad, &pipeCnt, pipeId);

    for (pipeTmp = 0; pipeTmp < pipeCnt; pipeTmp++)
    {
        if (pipeId[pipeTmp] == cfaPipe)
        {
            if (pipeDev)
            {
                pipeSd = DRV_VIF_DeviceGetSubdev(pipeDev, cfaPipe);
                HAL_VIF_IfPipeSetCfaTrans(pipeSd, cfaEn, inBayerId, outBayerId);
            }
        }
    }
}

s32 DRV_VIF_ObcParamSet(u32 snr_pad, VifAeObcGain_t *ae_obc_cfg, VifAfObcGain_t *af_obc_cfg)
{
    return HAL_VIF_ObcParamSet(snr_pad, ae_obc_cfg, af_obc_cfg);
}

int DRV_VIF_PipeLogicIdToPhyId(u8 logic_id, u8 *phy_id)
{
    return HAL_VIF_IfPipeLogicIdToPhyId(logic_id, phy_id);
}
