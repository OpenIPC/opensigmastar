#include "cam_os_wrapper.h"
#include "../../pub/hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "../../../drv/inc/drv_vif_common.h"
#include "../../../drv/pub/drv_vif_datatype.h"
#include "../../../drv/inc/drv_vif_log.h"
#include "../../../drv/inc/drv_vif_subdev.h"
#include "../../../drv/inc/drv_vif_device.h"
#include "reg_isp1.h"
#include "reg_isp_vif.h"
#include "reg_isp_dmag.h"
#include "reg_isp_xvr.h"
#include "reg_sgdma.h"
#include "hal_vif_wdma.h"
#include "hal_vif.h"
#include "../../pub/hal_vif_pub.h"
#include "../../pub/hal_vif_interrupt.h"
#include "../../../drv/inc/drv_vif_utils.h"
#include "../../../drv/inc/drv_vif_devtree.h"

u32 HAL_VIF_IF_GetDevNum(VifDeviceType_e dev_type)
{
    u32 dev_num[E_VIF_DEVICE_TYPE_MAX] = {8, 2, 2, 2, 1, 0};

    return dev_num[dev_type];
}

static s32 _HAL_VIF_IF_ChnInit(VifSubdev_t *sd)
{
    chn_params *priv = sd->subdev_priv;

    priv->fps    = 0;
    priv->source = E_VIF_GROUP_SRC_NONE;
    HAL_VIF_SensorMask(sd->subdev_id, E_VIF_ENABLE);
    return 0;
}

static void _HAL_VIF_IF_ChnDeInit(VifSubdev_t *sd)
{
    HAL_VIF_SensorMask(sd->subdev_id, E_VIF_ENABLE);
}

static s32 _HAL_VIF_IF_AfifoInit(VifSubdev_t *sd)
{
    afifo_params *priv = sd->subdev_priv;

    priv->src_grp_id = 0xFF;
    priv->src_chn_id = 0xFF;
    HAL_VIF_FifoMuxSelect(sd->subdev_id, sd->grp_id, 1);
    return 0;
}

static void _HAL_VIF_IF_AfifoDeInit(VifSubdev_t *sd)
{
}

static s32 _HAL_VIF_IF_PipeInit(VifSubdev_t *sd)
{
    pipe_params *priv = sd->subdev_priv;
    u32 pipe_id       = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);

    priv->src_afifo_id = 0xFF;
    priv->src_chn_id   = 0xFF;
    HAL_VIF_VcMux2PipeSelectMask(pipe_id, 0, 0, 0, E_VIF_AFIFO_TYPE_COMBINED);
    return 0;
}

static void _HAL_VIF_IF_PipeDeInit(VifSubdev_t *sd)
{
    u32 pipe_id = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);

    HAL_VIF_VcMux2PipeSelectMask(pipe_id, 0, 0, 0, E_VIF_AFIFO_TYPE_COMBINED);
}

static s32 _HAL_VIF_IF_WdmaInit(VifSubdev_t *sd)
{
    wdma_params *priv = sd->subdev_priv;
    u32 wdma_id       = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    u32 first_id;
    u32 wff_num;

    HAL_VIF_GetFristWdmaIdbyGroup(sd->grp_id, &first_id);
    if (first_id == wdma_id)
    {
        HAL_VIF_GetWdmaWffNum(sd->grp_id, &wff_num);
        priv->grp_wff_info = CamOsMemCalloc(wff_num, sizeof(WdmaFifoBuffInfo_t));
    }
    else
    {
        VifSubdev_t *first_sd = DRV_VIF_GetSubDevHandle(sd->owner->device_type, DRV_VIF_PhyIdMappingSwId(first_id, 1, 2, 3));

        priv->grp_wff_info = ((wdma_params *)first_sd->subdev_priv)->grp_wff_info;
    }
    HAL_VIF_WinfoPopMode(wdma_id, 1);
    HAL_VIF_WdmaGateClkEn(wdma_id, 1);
    return 0;
}

static void _HAL_VIF_IF_WdmaDeInit(VifSubdev_t *sd)
{
    wdma_params *priv = sd->subdev_priv;
    u32 wdma_id       = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    u32 first_id;

    HAL_VIF_GetFristWdmaIdbyGroup(sd->grp_id, &first_id);
    if (first_id == wdma_id)
        CamOsMemRelease(priv->grp_wff_info);
}

static s32 _HAL_VIF_IF_IspInit(VifSubdev_t *sd)
{
    isp_params *priv = sd->subdev_priv;

    priv->vif_pipe_id = DRV_VIF_PhyIdMappingSwId(HAL_VIF_GetVifToIspRealtimePipe(sd->subdev_id), 1, 2, 3);
    return 0;
}

static void _HAL_VIF_IF_IspDeInit(VifSubdev_t *sd)
{
}

static s32 _HAL_VIF_IF_SclInit(VifSubdev_t *sd)
{
    return 0;
}

static void _HAL_VIF_IF_SclDeInit(VifSubdev_t *sd)
{
}

static s32 _HAL_VIF_IF_WdmaGetInfo(VifSubdev_t *sd, u8 sel, IspDmaInfo_u *WdmaInfo)
{
    return HAL_VIF_WdmaGetInfo(DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3), sel, WdmaInfo);
}

static s32 _HAL_VIF_IF_ChnReset(VifSubdev_t *sd)
{
    HAL_VIF_SensorSwReset(sd->grp_id, E_VIF_DISABLE);
    HAL_VIF_SensorSwReset(sd->grp_id, E_VIF_ENABLE);
    return 0;
}

static s32 _HAL_VIF_IF_AfifoReset(VifSubdev_t *sd)
{
    HAL_VIF_AffReset(sd->subdev_id);
    return 0;
}

static s32 _HAL_VIF_IF_PipeReset(VifSubdev_t *sd)
{
    HAL_VIF_PipeReset(DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3));
    return 0;
}

static s32 _HAL_VIF_IF_WdmaReset(VifSubdev_t *sd)
{
    u32 wdma_id                            = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    volatile infinity6d_reg_sgdma *sgdma   = _HAL_VIF_SgdmaBase(wdma_id);
    volatile infinity6d_reg_isp_dmag *dmag = _HAL_VIF_WdmaBase(wdma_id & ~3);
    int retry                              = 1001;
    u32 idle_cnt                           = 0;
    IspDmaInfo_u info;
    u32 axitest_out;
    u32 sent_cnt;
    u32 response_cnt;

    HAL_VIF_WdmaGateClkEn(wdma_id, 0);
    if (DRV_VIF_GetLogLv() & 2)
        CamOsPrintf("rst dma%d~\n", wdma_id);

    sgdma->reg_wdma_en    = 0;
    sgdma->reg_wreq_rst   = 1;
    dmag->reg_axitest_sel = 0x60 + (wdma_id & 1);

    while (1)
    {
        axitest_out = dmag->reg_axitest_out + (dmag->reg_axitest_out_1 << 16);
        _HAL_VIF_IF_WdmaGetInfo(sd, 11, &info);
        sent_cnt = info.req_sent_cnt;
        _HAL_VIF_IF_WdmaGetInfo(sd, 12, &info);
        response_cnt = info.req_valid_cnt;

        if (!sent_cnt && !response_cnt && !axitest_out)
            idle_cnt++;
        else
            idle_cnt = 0;

        if (--retry == 0)
        {
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("\n~wdma %d request not idle, axitest_out:0x%04x sent_cnt:0x%04x response_cnt:0x%04x\n", wdma_id, axitest_out,
                            sent_cnt, response_cnt);
            break;
        }
        CamOsUsDelay(1);

        if (idle_cnt > 2)
        {
            sgdma->reg_swrst_eng  = 1;
            sgdma->reg_swrst_axi  = 1;
            sgdma->reg_swrst_top  = 1;
            sgdma->reg_swrst_glue = 1;
            CamOsUsDelay(1);
            sgdma->reg_swrst_eng  = 0;
            sgdma->reg_swrst_axi  = 0;
            sgdma->reg_swrst_top  = 0;
            sgdma->reg_swrst_glue = 0;
            break;
        }
    }

    sgdma->reg_wreq_rst    = 0;
    sgdma->reg_wstatus_clr = 1;
    sgdma->reg_wevent_clr  = 0xFF;
    sgdma->reg_wdma_en     = 0;
    HAL_VIF_WdmaGateClkEn(wdma_id, 1);
    return 0;
}

static s32 _HAL_VIF_IF_IspReset(VifSubdev_t *sd)
{
    return 0;
}

static s32 _HAL_VIF_IF_SclReset(VifSubdev_t *sd)
{
    return 0;
}

static s32 _HAL_VIF_IF_ChnEnable(VifSubdev_t *sd)
{
    HAL_VIF_IspVifIntUnMask(sd->subdev_id, 0xB);
    return 0;
}

static s32 _HAL_VIF_IF_AfifoEnable(VifSubdev_t *sd)
{
    HAL_VIF_AffClkEnable(sd->subdev_id, 1);
    HAL_VIF_IspDmaUnMaskInt5(1 << sd->subdev_id);
    return 0;
}

static s32 _HAL_VIF_IF_PipeEnable(VifSubdev_t *sd)
{
    u32 pipe_id                          = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    switch (pipe_id)
    {
        case 0:
            reg->reg_isp_xvr_p0_enc_clk_en = 1;
            break;
        case 1:
            reg->reg_isp_xvr_p1_enc_clk_en = 1;
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] Unsupported pipe num!\n", __FUNCTION__);
            break;
    }
    return 0;
}

static s32 _HAL_VIF_IF_WdmaEnable(VifSubdev_t *sd)
{
    u32 wdma_id = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    u32 mask    = 1 << wdma_id;

    HAL_VIF_WdmaPipeClkEn(wdma_id, 1);
    HAL_VIF_IspDmaUnMaskInt1(mask);
    HAL_VIF_IspDmaUnMaskInt2(mask);
    HAL_VIF_IspDmaUnMaskInt6(mask);
    return 0;
}

static s32 _HAL_VIF_IF_IspEnable(VifSubdev_t *sd)
{
    return 0;
}

static s32 _HAL_VIF_IF_SclEnable(VifSubdev_t *sd)
{
    return 0;
}

static void _HAL_VIF_IF_ChnDisable(VifSubdev_t *sd)
{
    HAL_VIF_IspVifIntMask(sd->subdev_id, 0xFFFF);
    HAL_VIF_SensorSwReset(sd->grp_id, E_VIF_DISABLE);
    HAL_VIF_SensorSwReset(sd->grp_id, E_VIF_ENABLE);
}

static void _HAL_VIF_IF_AfifoDisable(VifSubdev_t *sd)
{
    HAL_VIF_AffMerge(sd->subdev_id, 0);
    HAL_VIF_IspDmaMaskInt5(1 << sd->subdev_id);
    HAL_VIF_AffClkEnable(sd->subdev_id, 0);
}

static void _HAL_VIF_IF_PipeDisable(VifSubdev_t *sd)
{
    u32 pipe_id                          = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    switch (pipe_id)
    {
        case 0:
            reg->reg_isp_xvr_p0_enc_clk_en = 0;
            break;
        case 1:
            reg->reg_isp_xvr_p1_enc_clk_en = 0;
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] Unsupported pipe num!\n", __FUNCTION__);
            break;
    }
}

static void _HAL_VIF_IF_WdmaDisable(VifSubdev_t *sd)
{
    u32 wdma_id = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    u32 mask    = 1 << wdma_id;

    HAL_VIF_WdmaGateClkEn(wdma_id, 0);
    HAL_VIF_IspDmaMaskInt1(mask);
    HAL_VIF_IspDmaMaskInt2(mask);
    HAL_VIF_IspDmaMaskInt6(mask);
    HAL_VIF_WdmaPipeClkEn(wdma_id, 0);
}

static void _HAL_VIF_IF_IspDisable(VifSubdev_t *sd)
{
}

static void _HAL_VIF_IF_SclDisable(VifSubdev_t *sd)
{
}

s32 (*vif_sd_init[E_VIF_DEVICE_TYPE_MAX])(VifSubdev_t *) = {
    _HAL_VIF_IF_ChnInit, _HAL_VIF_IF_AfifoInit, _HAL_VIF_IF_PipeInit, _HAL_VIF_IF_WdmaInit, _HAL_VIF_IF_IspInit, _HAL_VIF_IF_SclInit,
};

void (*vif_sd_deinit[E_VIF_DEVICE_TYPE_MAX])(VifSubdev_t *) = {
    _HAL_VIF_IF_ChnDeInit,  _HAL_VIF_IF_AfifoDeInit, _HAL_VIF_IF_PipeDeInit,
    _HAL_VIF_IF_WdmaDeInit, _HAL_VIF_IF_IspDeInit,   _HAL_VIF_IF_SclDeInit,
};

s32 (*vif_sd_reset[E_VIF_DEVICE_TYPE_MAX])(VifSubdev_t *) = {
    _HAL_VIF_IF_ChnReset,  _HAL_VIF_IF_AfifoReset, _HAL_VIF_IF_PipeReset,
    _HAL_VIF_IF_WdmaReset, _HAL_VIF_IF_IspReset,   _HAL_VIF_IF_SclReset,
};

s32 (*vif_sd_enable[E_VIF_DEVICE_TYPE_MAX])(VifSubdev_t *) = {
    _HAL_VIF_IF_ChnEnable,  _HAL_VIF_IF_AfifoEnable, _HAL_VIF_IF_PipeEnable,
    _HAL_VIF_IF_WdmaEnable, _HAL_VIF_IF_IspEnable,   _HAL_VIF_IF_SclEnable,
};

void (*vif_sd_disable[E_VIF_DEVICE_TYPE_MAX])(VifSubdev_t *) = {
    _HAL_VIF_IF_ChnDisable,  _HAL_VIF_IF_AfifoDisable, _HAL_VIF_IF_PipeDisable,
    _HAL_VIF_IF_WdmaDisable, _HAL_VIF_IF_IspDisable,   _HAL_VIF_IF_SclDisable,
};

static s32 _HAL_VIF_IF_CoreInit(VifSubdev_t *sd)
{
    if (vif_sd_init[sd->owner->device_type])
        return vif_sd_init[sd->owner->device_type](sd);
    return 0;
}

static void _HAL_VIF_IF_CoreDeInit(VifSubdev_t *sd)
{
    if (vif_sd_deinit[sd->owner->device_type])
        vif_sd_deinit[sd->owner->device_type](sd);
}

static s32 _HAL_VIF_IF_CoreReset(VifSubdev_t *sd)
{
    if (vif_sd_reset[sd->owner->device_type])
        return vif_sd_reset[sd->owner->device_type](sd);
    return 0;
}

static s32 _HAL_VIF_IF_CoreEnable(VifSubdev_t *sd)
{
    if (vif_sd_enable[sd->owner->device_type])
        return vif_sd_enable[sd->owner->device_type](sd);
    return 0;
}

static void _HAL_VIF_IF_CoreDisable(VifSubdev_t *sd)
{
    if (vif_sd_disable[sd->owner->device_type])
        vif_sd_disable[sd->owner->device_type](sd);
}

static s32 HAL_VIF_IF_ChnSetSource(VifSubdev_t *sd, DRV_VIF_IntfMode_e intf)
{
    chn_params *priv = sd->subdev_priv;

    switch (intf)
    {
        case E_DRV_VIF_MODE_MIPI:
            HAL_VIF_SelectSource(sd->grp_id, E_VIF_GROUP_SRC_MIPI_0);
            HAL_VIF_SetPclkSource(sd->subdev_id, E_VIF_PCLK_MIPI_0, 0, 0);
            priv->source = E_VIF_GROUP_SRC_MIPI_0;
            break;
        case E_DRV_VIF_MODE_PATGEN:
            HAL_VIF_SelectSource(sd->grp_id, E_VIF_GROUP_SRC_PATTERN_GEN);
            HAL_VIF_SetPatternGenPclkSrc(sd->grp_id);
            priv->source = E_VIF_GROUP_SRC_PATTERN_GEN;
            break;
        case E_DRV_VIF_MODE_DIGITAL_CAMERA:
            HAL_VIF_SensorRgbIn(sd->subdev_id, E_VIF_SENSOR_INPUT_FORMAT_RGB);
            HAL_VIF_SensorHsyncPolarity(sd->subdev_id, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
            HAL_VIF_SensorVsyncPolarity(sd->subdev_id, E_VIF_SENSOR_POLARITY_HIGH_ACTIVE);
            HAL_VIF_SelectSource(sd->grp_id, E_VIF_GROUP_SRC_PARALLEL_SENSOR_0);
            HAL_VIF_ParallelPclkSrc(sd->grp_id);
            priv->source = E_VIF_GROUP_SRC_PARALLEL_SENSOR_0;
            break;
        default:
            priv->source = E_VIF_GROUP_SRC_NONE;
            return -1;
    }
    return 0;
}

static void HAL_VIF_IF_ChnSourceOnoff(VifSubdev_t *sd, u8 enable)
{
    if (enable)
    {
        HAL_VIF_IrqClkEn(sd->grp_id, 1);
        HAL_VIF_SensorChannelEnable(sd->grp_id, E_VIF_ENABLE);
    }
    else
    {
        HAL_VIF_SensorChannelEnable(sd->grp_id, E_VIF_DISABLE);
        HAL_VIF_IrqClkEn(sd->grp_id, 0);
    }
}

static void HAL_VIF_IF_ChnGetSource(VifSubdev_t *sd, DRV_VIF_IntfMode_e *intf)
{
    chn_params *priv = sd->subdev_priv;

    switch (priv->source)
    {
        case E_VIF_GROUP_SRC_MIPI_0:
            *intf = E_DRV_VIF_MODE_MIPI;
            break;
        case E_VIF_GROUP_SRC_PARALLEL_SENSOR_0:
            *intf = E_DRV_VIF_MODE_DIGITAL_CAMERA;
            break;
        case E_VIF_GROUP_SRC_BT656:
            *intf = E_DRV_VIF_MODE_BT656;
            break;
        case E_VIF_GROUP_SRC_BT1120:
            *intf = E_DRV_VIF_MODE_BT1120_STANDARD;
            break;
        case E_VIF_GROUP_SRC_PATTERN_GEN:
            *intf = E_DRV_VIF_MODE_PATGEN;
            break;
        default:
            *intf = E_DRV_VIF_MODE_MAX;
            break;
    }
}

static void HAL_VIF_IF_ChnSetCnt(VifSubdev_t *sd, u32 linecnt0, u32 linecnt1, u32 total_pixelcnt)
{
    HAL_VIF_Vif2IspLineCnt0(sd->subdev_id, linecnt0);
    HAL_VIF_Vif2IspLineCnt1(sd->subdev_id, linecnt1);
    HAL_VIF_Vif2IspPixCnt(sd->subdev_id, total_pixelcnt);
}

static void HAL_VIF_IF_ChnSetCrop(VifSubdev_t *sd, u8 crop_en, window_rect rect)
{
    chn_params *priv = sd->subdev_priv;

    if (crop_en)
    {
        HAL_VIF_Crop(sd->subdev_id, rect.u16X, rect.u16Y, rect.u16Width, rect.u16Height);
        HAL_VIF_CropEnable(sd->subdev_id, E_VIF_ENABLE);
        CamOsMemcpy(&priv->crop_rect, &rect, sizeof(window_rect));
    }
    else
    {
        HAL_VIF_CropEnable(sd->subdev_id, E_VIF_DISABLE);
        CamOsMemset(&priv->crop_rect, 0, sizeof(window_rect));
    }
}

static void HAL_VIF_IF_ChnSetFormat(VifSubdev_t *sd, chn_format_t format)
{
    VifSensorFormat_e sensor_format;

    switch (format.pixel_width)
    {
        case E_MI_SYS_DATA_PRECISION_8BPP:
            sensor_format = E_VIF_SENSOR_FORMAT_8BIT;
            break;
        case E_MI_SYS_DATA_PRECISION_10BPP:
            sensor_format = E_VIF_SENSOR_FORMAT_10BIT;
            break;
        case E_MI_SYS_DATA_PRECISION_12BPP:
            sensor_format = E_VIF_SENSOR_FORMAT_12BIT;
            break;
        case E_MI_SYS_DATA_PRECISION_14BPP:
            sensor_format = E_VIF_SENSOR_FORMAT_16BIT;
            format.pixel_shift = E_VIF_SENSOR_PIXEL_SHIFT_2BIT;
            break;
        case E_MI_SYS_DATA_PRECISION_16BPP:
            sensor_format = E_VIF_SENSOR_FORMAT_16BIT;
            break;
        default:
            sensor_format = E_VIF_SENSOR_FORMAT_16BIT;
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("pixel type %d Error!!", format.pixel_width);
            break;
    }
    HAL_VIF_SensorFormatGroup(sd->subdev_id, format.pixel_shift, format.bit_mode, sensor_format);
}

static void HAL_VIF_IF_ChnStream(VifSubdev_t *sd, u8 enable, u8 frame_sync_en)
{
    HAL_VIF_SensorMask(sd->subdev_id, enable ? E_VIF_DISABLE : E_VIF_ENABLE);
}

static void HAL_VIF_IF_ChnStreamSel(VifSubdev_t *sd, u8 mode)
{
    HAL_VIF_SensorMaskSel(sd->subdev_id, mode);
}

static void HAL_VIF_IF_ChnGetSizeInfo(VifSubdev_t *sd, VifInfo_t *info)
{
    HalVifInfo_t hal_info;

    HAL_VIF_GetInfo(sd->subdev_id, &hal_info);
    info->uReceiveHeight = hal_info.nRecvTotalH;
    info->uReceiveWidth  = hal_info.nRecvTotalW;
}

static void HAL_VIF_IF_GetChnStreamState(VifSubdev_t *sd, u8 *enable_status)
{
    *enable_status = !HAL_VIF_GetSensorMask(sd->subdev_id);
}

static s32 HAL_VIF_IF_AfifoSelChn(VifSubdev_t *sd, VifSubdev_t *chn_sd, VifCmdqIf_t *VifCmdqHd, VifCmdqParam_t *cmdqParam)
{
    afifo_params *priv = sd->subdev_priv;

    if (priv->transfer_mode == E_VIF_AFIFO_TRANSFOR_MODE_ONE_CHN)
    {
        if (VifCmdqHd)
            HAL_VIF_FifoMuxSelectWM(VifCmdqHd, sd->subdev_id, chn_sd->subdev_id, 0);
        else
            HAL_VIF_FifoMuxSelect(sd->subdev_id, chn_sd->subdev_id, 0);
        priv->src_chn_id = chn_sd->subdev_id;
    }
    else
    {
        if (VifCmdqHd)
            HAL_VIF_FifoMuxSelectWM(VifCmdqHd, sd->subdev_id, chn_sd->grp_id * 4, 1);
        else
            HAL_VIF_FifoMuxSelect(sd->subdev_id, chn_sd->grp_id * 4, 1);
        priv->src_chn_id = 0xFF;
    }
    HAL_VIF_AffMerge(sd->subdev_id, priv->merge_en);
    priv->src_grp_id = chn_sd->grp_id;
    return 0;
}

static s32 HAL_VIF_IF_AfifoGetSelChn(VifSubdev_t *sd, u32 *chn_id)
{
    u32 afifo_id                         = sd->subdev_id;
    volatile infinity6d_reg_isp1 *reg    = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);
    volatile infinity6d_reg_isp_vif *vif = HAL_VIF_GetVif0Reg();
    u32 vif_sel;

    switch (afifo_id)
    {
        case 0:
            vif_sel = reg->reg_aff0_vif_sel & 3;
            break;
        case 1:
            vif_sel = reg->reg_aff1_vif_sel & 3;
            break;
        default:
            vif_sel = 0;
            break;
    }
    if (vif->reg_vif_ch0_sw_used0 == 1)
        vif_sel = !vif_sel;
    *chn_id = vif_sel * 4;
    return 0;
}

static s32 HAL_VIF_IF_AfifoSetTransMode(VifSubdev_t *sd, VifAfifoTransMode_e trans_mode)
{
    afifo_params *priv = sd->subdev_priv;

    priv->transfer_mode = trans_mode;
    return 0;
}

static s32 HAL_VIF_IF_AfifoSetgrpBuffSize(VifSubdev_t *sd, u32 buff_size)
{
    return 0;
}

static u32 HAL_VIF_IF_PipeGetSelChn(VifSubdev_t *sd)
{
    pipe_params *priv = sd->subdev_priv;

    return priv->src_chn_id;
}

static s32 HAL_VIF_IF_PipeSelSource(VifSubdev_t *sd, VifSubdev_t *afifo_sd, u32 chn_id)
{
    pipe_params *priv        = sd->subdev_priv;
    afifo_params *afifo_priv = afifo_sd->subdev_priv;
    u32 pipe_id              = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);

    if (priv->src_afifo_id != afifo_sd->subdev_id || priv->src_chn_id != chn_id)
    {
        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("Pipe %u Select Change afifo %u chn %u", sd->subdev_id, afifo_sd->subdev_id, chn_id);
        HAL_VIF_VcMux2PipeSelectMask(pipe_id, 1, afifo_sd->subdev_id, chn_id, afifo_priv->afifo_type);
        priv->src_afifo_id = afifo_sd->subdev_id;
        priv->src_chn_id   = chn_id;
    }
    return 0;
}

static s32 HAL_VIF_IF_PipeSetCrop(VifSubdev_t *sd, u8 crop_en, window_rect rect)
{
    u32 pipe_id = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);

    if (crop_en)
    {
        HAL_VIF_PipeCropEnable(pipe_id, 1);
        HAL_VIF_PipeCrop(pipe_id, rect.u16X, rect.u16Width, rect.u16Y, rect.u16Height);
        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("[vif]Pipe %u crop en (%u,%u,%u,%u)", pipe_id, rect.u16X, rect.u16Y, rect.u16Width, rect.u16Height);
    }
    else
    {
        HAL_VIF_PipeCropEnable(pipe_id, 0);
    }
    return 0;
}

static s32 HAL_VIF_IF_PipeHdn(VifSubdev_t *sd, u8 enable)
{
    return 0;
}

static s32 HAL_VIF_IF_PipeY2B(VifSubdev_t *sd, u8 enable)
{
    return 0;
}

static s32 HAL_VIF_IF_PipeGetOutSize(VifSubdev_t *sd, window_size *size)
{
    return 0;
}

static void _HAL_VIF_IF_SetWdmaFifoBuffInfo(VifSubdev_t *sd, u32 wdma_offset, WdmaFifoBuffInfo_t WffInfo)
{
    wdma_params *priv = sd->subdev_priv;

    priv->grp_wff_info[wdma_offset].WffStart = WffInfo.WffStart;
    priv->grp_wff_info[wdma_offset].WffSize  = WffInfo.WffSize;
}

static void _HAL_VIF_IF_GetWdmaFifoBuffInfo(VifSubdev_t *sd, u32 wdma_offset, WdmaFifoBuffInfo_t *WffInfo)
{
    wdma_params *priv = sd->subdev_priv;

    WffInfo->WffStart = priv->grp_wff_info[wdma_offset].WffStart;
    WffInfo->WffSize  = priv->grp_wff_info[wdma_offset].WffSize;
}

#define VIF_WFF_UNIT 0x80

static int __HAL_VIF_IF_WffCalMaxBuffSize(u32 u32Maskbit, u32 WffNum, u16 *u16WffStart, u16 *u16MaxWffSize)
{
    u16 i;
    u16 start     = 0;
    u16 max_start = 0;
    u16 size      = 0;
    u16 max_size  = 0;
    u32 used      = 0;

    for (i = 0; i < WffNum; i++)
    {
        u32 bit = u32Maskbit & (1 << i);

        if (!bit)
        {
            if (used)
            {
                start = i;
                size  = VIF_WFF_UNIT;
            }
            else
            {
                size += VIF_WFF_UNIT;
            }
        }
        used = bit;
        if (size > max_size)
        {
            max_size  = size;
            max_start = start;
        }
    }
    *u16WffStart   = max_start;
    *u16MaxWffSize = max_size;
    return 0;
}

static int _HAL_VIF_IF_WdmaWffAlloc(VifSubdev_t *sd, u16 u16WffSize)
{
    u16 wff_start = 0;
    u16 wff_size  = 0;
    u32 wdma_id   = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    u32 grp_id    = sd->grp_id;
    u32 used_size = 0;
    u32 maskbit   = 0;
    WdmaFifoBuffInfo_t wff_info;
    u32 first_id;
    u32 wff_num;
    u32 max_size;
    u32 wdma_offset;
    u32 i;

    HAL_VIF_GetFristWdmaIdbyGroup(grp_id, &first_id);
    if (wdma_id >= first_id)
    {
        wdma_offset = wdma_id - first_id;
    }
    else
    {
        wdma_offset = 0;
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[%s][%d] wdma_offset occur underflow !", __FUNCTION__, 813);
    }

    wff_info.WffStart = 0;
    wff_info.WffSize  = 0;
    _HAL_VIF_IF_SetWdmaFifoBuffInfo(sd, wdma_offset, wff_info);
    HAL_VIF_GetWdmaWffNum(grp_id, &wff_num);
    for (i = 0; i < wff_num; i++)
    {
        _HAL_VIF_IF_GetWdmaFifoBuffInfo(sd, i, &wff_info);
        wff_start = wff_info.WffStart;
        wff_size  = wff_info.WffSize;
        used_size += wff_size;
        if (wff_size)
            maskbit |= (1 << (wff_size / VIF_WFF_UNIT - 1)) << wff_start;
    }
    _HAL_VIF_IF_GetWdmaFifoBuffInfo(sd, wdma_offset, &wff_info);
    HAL_VIF_GetWdmaWffMaxSize(grp_id, &max_size);
    if (max_size - used_size < VIF_WFF_UNIT)
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[%s] GroupMaxsize:%d UsedSize%d wffSize not enough", __FUNCTION__, max_size, used_size);
        return -1;
    }

    __HAL_VIF_IF_WffCalMaxBuffSize(maskbit, wff_num, &wff_start, &wff_size);
    if (wff_size < VIF_WFF_UNIT)
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[%s] u16tempWffSize:%d u16WffSize%d continuous buff size not enough\n", __FUNCTION__, wff_size, VIF_WFF_UNIT);
        return -1;
    }

    wff_info.WffStart = wff_start;
    wff_info.WffSize  = VIF_WFF_UNIT;
    _HAL_VIF_IF_SetWdmaFifoBuffInfo(sd, wdma_offset, wff_info);
    HAL_VIF_SetWdmaWffStart(wdma_id, wff_start * VIF_WFF_UNIT);
    HAL_VIF_SetWdmaWffSize(wdma_id, VIF_WFF_UNIT);
    return 0;
}

s32 _HAL_VIF_IF_WDMA_Config(u32 wdma_id, u32 width, u32 height, ISP_DATAPRECISION in_prec)
{
    ISP_DATAPRECISION out_prec;
    IspWdmaCfg_t wdma_cfg;

    switch (in_prec)
    {
        case ISP_DATAPRECISION_8:
            out_prec = ISP_DATAPRECISION_1T4P_8;
            break;
        case ISP_DATAPRECISION_10:
            out_prec = ISP_DATAPRECISION_1T4P_10;
            break;
        case ISP_DATAPRECISION_12:
            out_prec = ISP_DATAPRECISION_1T4P_12;
            break;
        case ISP_DATAPRECISION_16:
            out_prec = ISP_DATAPRECISION_1T4P_16;
            break;
        case ISP_DATAPRECISION_FBC_12:
        case ISP_DATAPRECISION_CE:
            out_prec = in_prec;
            break;
        default:
            return -1;
    }

    HAL_VIF_Wdmanofifoemptyirq(wdma_id, 1);
    HAL_VIF_PipeRawStoreMode(wdma_id, E_ISP_DMA_POSITION_HEAD, 1);
    HAL_VIF_WdmaSetPitch(wdma_id, width, height, out_prec);
    HAL_VIF_WdmaDataPrecision(wdma_id, out_prec);
    switch (out_prec)
    {
        case ISP_DATAPRECISION_1T4P_8:
        case ISP_DATAPRECISION_1T4P_10:
        case ISP_DATAPRECISION_1T4P_12:
        case ISP_DATAPRECISION_FBC_12:
            HAL_VIF_4PixelDataPakAtMsbToWdma(wdma_id, 1);
            break;
        default:
            HAL_VIF_4PixelDataPakAtMsbToWdma(wdma_id, 0);
            break;
    }
    HAL_VIF_WdmaGetMiuReqParam(wdma_id, &wdma_cfg, width, height, out_prec);
    HAL_VIF_WdmaSetHighPri(wdma_id, 0);
    HAL_VIF_WdmaReqThd(wdma_id, wdma_cfg.u8MiuReqThrd);
    HAL_VIF_WdmaReqHighPriThd(wdma_id, 0x18);
    HAL_VIF_WdmaReqBustNum(wdma_id, wdma_cfg.u8MiuReqMax);
    HAL_VIF_WdmaStatusClear(wdma_id);
    HAL_VIF_WdmaFifoBaseClr(wdma_id);
    HAL_VIF_WdmaFieldModeConfig(wdma_id, 2, 3);
    HAL_VIF_WdmaTimerEnable(wdma_id, 1);
    return 0;
}

static s32 HAL_VIF_IF_WdmaCfg(VifSubdev_t *sd, window_size size, data_precision pixel_width, compress_mode compress)
{
    u32 wdma_id                         = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    ISP_DATAPRECISION data_precision[5] = {ISP_DATAPRECISION_8, ISP_DATAPRECISION_10, ISP_DATAPRECISION_12, ISP_DATAPRECISION_16,
                                           ISP_DATAPRECISION_16};
    u32 width                           = size.u16Width;
    u32 height                          = size.u16Height;
    ISP_DATAPRECISION prec              = data_precision[pixel_width];
    s32 ret;

    HAL_VIF_WdmaGateClkEn(wdma_id, 0);
    switch (compress)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            HAL_VIF_WdmaFbcEnable(wdma_id, 0);
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_8BIT:
            HAL_VIF_WdmaFbcEnable(wdma_id, 1);
            HAL_VIF_WdmaFbcWidth(wdma_id, width);
            prec = ISP_DATAPRECISION_FBC_12;
            break;
        default:
            return -1;
    }
    HAL_VIF_WdmaSetLineCntHit(wdma_id, 1);
    _HAL_VIF_IF_WDMA_Config(wdma_id, width, height, prec);
    ret = _HAL_VIF_IF_WdmaWffAlloc(sd, VIF_WFF_UNIT);
    HAL_VIF_WdmaGateClkEn(wdma_id, 1);
    return ret;
}

static s32 _HAL_VIF_FrameGetValidCnt(VifSubdev_t *sd, u8 *ValidCnt)
{
    IspDmaInfo_u info;
    s32 ret = _HAL_VIF_IF_WdmaGetInfo(sd, 3, &info);

    *ValidCnt = info.valid_cnt;
    return ret;
}

static s32 _HAL_VIF_FrameGetWptrm(VifSubdev_t *sd, u8 *wptrm)
{
    IspDmaInfo_u info;
    s32 ret = _HAL_VIF_IF_WdmaGetInfo(sd, 13, &info);

    *wptrm = info.wptrm;
    return ret;
}

static s32 _HAL_VIF_FrameGetWdmaInactive(VifSubdev_t *sd, u8 *u8WdmaInactive)
{
    IspDmaInfo_u info;
    s32 ret = _HAL_VIF_IF_WdmaGetInfo(sd, 7, &info);

    *u8WdmaInactive = info.a_skip;
    return ret;
}

static s32 _HAL_VIF_IF_WdmaGetCurTime(VifSubdev_t *sd, u32 *u32CurrentTime)
{
    IspDmaInfo_u info;
    s32 ret = _HAL_VIF_IF_WdmaGetInfo(sd, 10, &info);

    *u32CurrentTime = info.wdma_current_time;
    return ret;
}

#define VIF_WDMA_QUEUE_DEPTH 4

static s32 HAL_VIF_IF_WdmaQueueBuff(VifSubdev_t *sd, DRV_VIF_BufConf_t *buff_cfg)
{
    u32 wdma_id        = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    u8 frame_id        = buff_cfg->CusFrameId;
    ss_miu_addr_t addr = buff_cfg->PhyAddr;
    u32 stride         = buff_cfg->Stride;
    int retry          = 20000;
    s32 ret            = 0;
    u8 valid_cnt;
    u8 wptrm;
    u8 last_wptrm;

    HAL_VIF_WdmaGateClkEn(wdma_id, 0);
    _HAL_VIF_FrameGetWptrm(sd, &wptrm);
    last_wptrm = wptrm;
    _HAL_VIF_FrameGetValidCnt(sd, &valid_cnt);
    if (valid_cnt > VIF_WDMA_QUEUE_DEPTH)
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("ERROR: QueueFrameBuffer%d Fifo oversize, valid %d\n", wdma_id, valid_cnt);
        ret = -3;
        goto out;
    }

    if (buff_cfg->eFieldType == E_MI_SYS_FIELDTYPE_BOTH)
    {
        HAL_VIF_Wdma2FieldTrigEnable(wdma_id, 1, 1);
        HAL_VIF_WdmaBase1Addr(wdma_id, addr + stride, buff_cfg->u8SkipFrame);
        HAL_VIF_WdmaUpdatePitch(wdma_id, stride * 2 / 16);
    }
    else
    {
        HAL_VIF_Wdma2FieldTrigEnable(wdma_id, 0, 0);
        HAL_VIF_WdmaUpdatePitch(wdma_id, stride / 16);
    }
    HAL_VIF_WdmaEnable(wdma_id, 1);
    HAL_VIF_WdmaSetCrcMode(wdma_id, buff_cfg->eCrcMode);
    HAL_VIF_WdmaBaseAddr(wdma_id, addr, buff_cfg->u8SkipFrame);
    HAL_VIF_WdmaCusFrameId(wdma_id, frame_id);
    HAL_VIF_WdmaFifoPush(wdma_id);

    do
    {
        _HAL_VIF_FrameGetWptrm(sd, &wptrm);
        if (wptrm != last_wptrm)
            goto out;
    } while (--retry);

    if (DRV_VIF_GetLogLv() & 2)
        CamOsPrintf("wdma %d queue buffer:%d fail wptrm:%d last:%d", wdma_id, buff_cfg->CusFrameId, wptrm, last_wptrm);
    ret = -1;
out:
    HAL_VIF_WdmaGateClkEn(wdma_id, 1);
    return ret;
}

static s32 HAL_VIF_IF_WdmaGetBuffInfo(VifSubdev_t *sd, DRV_VIF_FrameInfoList_t *buff_info)
{
    u32 wdma_id = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);
    IspDmaStsRaw_t sts;
    u32 i;

    for (i = 0; i < DRV_VIF_FRAME_INFO_MAX; i++)
    {
        DRV_VIF_FrameInfo_t *frame = &buff_info->stFrame[i];

        HAL_VIF_WdmaGateClkEn(wdma_id, 0);
        _HAL_VIF_IF_WdmaGetCurTime(sd, &buff_info->u32CurrentTime);
        HAL_VIF_GetWdmaStsInfo(wdma_id, &sts);
        if (!sts.sts_flag.baseinfo_sel15.sts2dst_rdy)
        {
            HAL_VIF_WdmaGateClkEn(wdma_id, 1);
            break;
        }
        buff_info->u32FrameNum++;
        frame->u64MetaData = (u64)(wdma_id << 16) << 32;
        frame->u64PhyAddr  = (u64)sts.sts_addr << 4;
        frame->u32Custom   = sts.sts_flag.baseinfo_sel15.sts_custom;
        frame->u32DoneTime = sts.sts_time;
        if (sts.sts_flag.baseinfo_sel15.sts_overwrite_frame)
            frame->bOverWrite = 1;
        if (sts.sts_flag.baseinfo_sel15.sts_double_frame)
            frame->bDoubleFrame = 1;
        if (sts.sts_flag.baseinfo_sel15.sts_eof_frame)
            frame->bEof = 1;
        HAL_VIF_WInfoPop(wdma_id);
        HAL_VIF_WdmaGateClkEn(wdma_id, 1);
    }
    return 0;
}

static s32 HAL_VIF_IF_WdmaGetSizeInfo(VifSubdev_t *sd, WdmaInfo_t *info)
{
    u32 wdma_id = DRV_VIF_SwIdMappingPhyId(sd->subdev_id, 1, 2, 3);

    HAL_VIF_WdmaGetSizeInfo(wdma_id, info);
    _HAL_VIF_FrameGetValidCnt(sd, &info->u8ValidCnt);
    _HAL_VIF_FrameGetWdmaInactive(sd, &info->u8WdmaInactive);
    return 0;
}

s32 HAL_VIF_IF_Init(void)
{
    HAL_VIF_Init();
    HAL_VIF_WdmaInit();
    HAL_VIF_WdmaIrqClkEn(1);
    HAL_VIF_IspDmaMaskIntAll();
    return 0;
}

void HAL_VIF_IF_DeInit(void)
{
    HAL_VIF_WdmaIrqClkEn(0);
    HAL_VIF_WdmaDeinit();
    HAL_VIF_DeInit();
}

u32 HAL_VIF_IF_GetDevCap(u32 dev_id, VifDeviceType_e dev_type)
{
    return 0xFFFF;
}

void HAL_VIF_IF_SetPrivOps(VifDeviceType_e dev_type, struct vif_subdev_ops *ops)
{
    switch (dev_type)
    {
        case E_VIF_DEVICE_TYPE_CHN:
            ops->chn->s_source       = HAL_VIF_IF_ChnSetSource;
            ops->chn->s_source_en    = HAL_VIF_IF_ChnSourceOnoff;
            ops->chn->s_cnt          = HAL_VIF_IF_ChnSetCnt;
            ops->chn->s_crop         = HAL_VIF_IF_ChnSetCrop;
            ops->chn->s_format       = HAL_VIF_IF_ChnSetFormat;
            ops->chn->s_stream       = HAL_VIF_IF_ChnStream;
            ops->chn->s_stream_sel   = HAL_VIF_IF_ChnStreamSel;
            ops->chn->g_stream_state = HAL_VIF_IF_GetChnStreamState;
            ops->chn->g_size_info    = HAL_VIF_IF_ChnGetSizeInfo;
            ops->chn->g_source       = HAL_VIF_IF_ChnGetSource;
            break;
        case E_VIF_DEVICE_TYPE_AFIFO:
            ops->afifo->s_chn_sel       = HAL_VIF_IF_AfifoSelChn;
            ops->afifo->g_chn_sel       = HAL_VIF_IF_AfifoGetSelChn;
            ops->afifo->s_afifo_trans   = HAL_VIF_IF_AfifoSetTransMode;
            ops->afifo->s_grp_buff_size = HAL_VIF_IF_AfifoSetgrpBuffSize;
            break;
        case E_VIF_DEVICE_TYPE_PIPE:
            ops->pipe->g_sel_chn       = HAL_VIF_IF_PipeGetSelChn;
            ops->pipe->s_afifo_chn_sel = HAL_VIF_IF_PipeSelSource;
            ops->pipe->s_crop          = HAL_VIF_IF_PipeSetCrop;
            ops->pipe->s_hdn_en        = HAL_VIF_IF_PipeHdn;
            ops->pipe->s_y2b_en        = HAL_VIF_IF_PipeY2B;
            ops->pipe->g_out_size      = HAL_VIF_IF_PipeGetOutSize;
            break;
        case E_VIF_DEVICE_TYPE_WDMA:
            ops->wdma->s_window    = HAL_VIF_IF_WdmaCfg;
            ops->wdma->q_buff      = HAL_VIF_IF_WdmaQueueBuff;
            ops->wdma->g_buff_info = HAL_VIF_IF_WdmaGetBuffInfo;
            ops->wdma->g_size_info = HAL_VIF_IF_WdmaGetSizeInfo;
            break;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            break;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("not support Device type %s", VIF_DEV2STR(dev_type));
            break;
    }
}

void HAL_VIF_IF_SubdevInit(VifSubdev_t *sd)
{
    sd->grp_id             = HAL_VIF_GetGrpId(sd->subdev_id, sd->owner->device_type);
    sd->subdev_cap         = HAL_VIF_IF_GetDevCap(sd->subdev_id, sd->owner->device_type);
    sd->ops->core->init    = _HAL_VIF_IF_CoreInit;
    sd->ops->core->deinit  = _HAL_VIF_IF_CoreDeInit;
    sd->ops->core->reset   = _HAL_VIF_IF_CoreReset;
    sd->ops->core->enable  = _HAL_VIF_IF_CoreEnable;
    sd->ops->core->disable = _HAL_VIF_IF_CoreDisable;
    HAL_VIF_IF_SetPrivOps(sd->owner->device_type, sd->ops);
}

void HAL_VIF_IF_SubdevDeInit(VifSubdev_t *sd)
{
}
