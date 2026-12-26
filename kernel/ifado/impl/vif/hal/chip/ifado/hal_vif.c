#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../pub/hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "../../../drv/inc/drv_vif_log.h"
#include "reg_isp0.h"
#include "reg_isp1.h"
#include "reg_isp_vif.h"
#include "reg_isp_xvr.h"
#include "reg_isp_xvr2.h"
#include "reg_padtop.h"
#include "reg_block.h"
#include "hal_vif_wdma.h"
#include "../../../drv/inc/drv_vif_utils.h"

typedef struct
{
    volatile infinity6d_reg_isp_vif *vif0_cfg;
    volatile infinity6d_reg_isp_vif *vif1_cfg;
    volatile infinity6d_reg_isp0 *isp0_cfg;
    volatile infinity6d_reg_isp1 *isp1_cfg;
    volatile infinity6d_reg_isp_xvr *xvr_cfg;
    volatile infinity6d_reg_isp_xvr2 *xvr2_cfg;
    volatile infinity6d_reg_padtop *padtop_cfg;
    volatile infinity6d_reg_block *block_cfg;
    void *padgpio_cfg;
} VifHandle_t;

#define REG_VIF0_BASE 0x1F261000
#define REG_VIF1_BASE 0x1F261200
#define REG_ISP0_BASE 0x1F260400
#define REG_ISP1_BASE 0x1F260600
#define REG_BANK_SIZE 0x200

VifHandle_t *g_VifHandle;

u32 *g_Au32VifReg[2];

unsigned long g_riuRegBase;

const char *_StrVifSrc[] = {
    "MIPI0", "NULL", "NULL", "PARALLEL0", "BT656_ITU", "BT656", "NULL", "BT1120",
};

const char *_InputFmt[] = {"YUV422", "RGB"};

u32 HAL_VIF_GetGrpId(u32 subdev_id, VifDeviceType_e dev_type)
{
    switch (dev_type)
    {
        case E_VIF_DEVICE_TYPE_CHN:
            return subdev_id / 4;
        case E_VIF_DEVICE_TYPE_AFIFO:
            return subdev_id / 2;
        case E_VIF_DEVICE_TYPE_PIPE:
            return subdev_id;
        case E_VIF_DEVICE_TYPE_WDMA:
            return DRV_VIF_SwIdMappingPhyId(subdev_id, 1, 2, 3) / 2;
        case E_VIF_DEVICE_TYPE_REAL_ISP:
            return subdev_id;
        case E_VIF_DEVICE_TYPE_REAL_SCL:
            return subdev_id;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("unsupport device type %d", dev_type);
            break;
    }
    return 0;
}

s32 HAL_VIF_SetChnBaseAddr(u32 chn_id)
{
    u32 grp_id = chn_id / 4;

    switch (grp_id)
    {
        case 0:
            g_Au32VifReg[0] = (u32 *)g_VifHandle->vif0_cfg;
            break;
        case 1:
            g_Au32VifReg[1] = (u32 *)g_VifHandle->vif1_cfg;
            break;
        default:
            return -2;
    }
    return 0;
}

u32 *HAL_VIF_GetChnBaseAddr(u32 chn_id)
{
    return g_Au32VifReg[chn_id / 4];
}

static void *g_pVif0Reg;
static void *g_pVif1Reg;

int vif_unmap(void *addr);

void HAL_VIF_Init(void)
{
    VifHandle_t *handle = CamOsMemAlloc(sizeof(VifHandle_t));
    u32 chn;

    g_pVif0Reg = CamOsIoremap(REG_VIF0_BASE, REG_BANK_SIZE);
    g_pVif1Reg = CamOsIoremap(REG_VIF1_BASE, REG_BANK_SIZE);

    handle->isp0_cfg = CamOsIoremap(REG_ISP0_BASE, REG_BANK_SIZE);
    handle->isp1_cfg = CamOsIoremap(REG_ISP1_BASE, REG_BANK_SIZE);
    handle->vif0_cfg = g_pVif0Reg;
    handle->vif1_cfg = g_pVif1Reg;
    if (handle->vif0_cfg->reg_vif_ch0_sw_used0 == 1)
    {
        handle->vif0_cfg = g_pVif1Reg;
        handle->vif1_cfg = g_pVif0Reg;
    }
    handle->xvr_cfg     = CamOsIoremap(0x1F261800, REG_BANK_SIZE);
    handle->xvr2_cfg    = CamOsIoremap(0x1F261E00, REG_BANK_SIZE);
    handle->padtop_cfg  = CamOsIoremap(0x1F207800, REG_BANK_SIZE);
    handle->block_cfg   = CamOsIoremap(0x1F226600, REG_BANK_SIZE);
    handle->padgpio_cfg = CamOsIoremap(0x1F207C00, REG_BANK_SIZE);
    if (!g_riuRegBase)
        g_riuRegBase = (unsigned long)CamOsIoremap(0x1F000000, 0x400000);
    g_VifHandle = handle;

    for (chn = 0; chn < 8; chn++)
        HAL_VIF_SetChnBaseAddr(chn);
}

void HAL_VIF_DeInit(void)
{
    vif_unmap((void *)g_VifHandle->isp0_cfg);
    vif_unmap((void *)g_VifHandle->isp1_cfg);
    vif_unmap(g_pVif0Reg);
    vif_unmap(g_pVif1Reg);
    vif_unmap((void *)g_VifHandle->xvr_cfg);
    vif_unmap((void *)g_VifHandle->xvr2_cfg);
    vif_unmap((void *)g_VifHandle->padtop_cfg);
    vif_unmap((void *)g_VifHandle->block_cfg);
    vif_unmap((void *)g_VifHandle->padgpio_cfg);
    g_pVif0Reg = NULL;
    g_pVif1Reg = NULL;
    CamOsMemRelease(g_VifHandle);
    g_VifHandle = NULL;
}

void *HAL_VIF_GetVif0Reg(void)
{
    return g_pVif0Reg;
}

void *HAL_VIF_GetHandle(VifHandleId_e handle_id)
{
    switch (handle_id)
    {
        case E_VIF_HANDLE_ISP0:
            return (void *)g_VifHandle->isp0_cfg;
        case E_VIF_HANDLE_ISP1:
            return (void *)g_VifHandle->isp1_cfg;
        case E_VIF_HANDLE_ISP_XVR:
            return (void *)g_VifHandle->xvr_cfg;
        case E_VIF_HANDLE_ISP_XVR2:
            return (void *)g_VifHandle->xvr2_cfg;
        case E_VIF_HANDLE_PADTOP:
            return (void *)g_VifHandle->padtop_cfg;
        case E_VIF_HANDLE_PADGPIO:
            return g_VifHandle->padgpio_cfg;
        case E_VIF_HANDLE_ISPCLKGEN:
            return (void *)g_VifHandle->block_cfg;
        default:
            return NULL;
    }
}

void HAL_VIF_SetSnrParaPinMSBShift(void)
{
}

void HAL_VIF_SensorSwReset(u32 grp_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    reg->reg_vif_ch0_sensor_sw_rstz = OnOff;
}

void HAL_VIF_IfStatusReset(u32 grp_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    reg->reg_vif_ch0_if_state_rst = OnOff;
}

void HAL_VIF_SensorChannelEnable(u32 grp_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    reg->reg_vif_ch0_en = OnOff;
}

void HAL_VIF_SensorMask(u32 chn_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    if (OnOff)
    {
        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("[VIF] Ch%d mask~\n", chn_id);
    }
    else
    {
        if (DRV_VIF_GetLogLv() & 1)
            CamOsPrintf("[VIF] Ch%d unmask~\n", chn_id);
    }

    switch (chn_id % 4)
    {
        case 0:
            reg->reg_vif_ch0_sensor_mask_vc0 = OnOff;
            break;
        case 1:
            reg->reg_vif_ch0_sensor_mask_vc1 = OnOff;
            break;
        case 2:
            reg->reg_vif_ch0_sensor_mask_vc2 = OnOff;
            break;
        case 3:
            reg->reg_vif_ch0_sensor_mask_vc3 = OnOff;
            break;
    }
}

u32 HAL_VIF_GetSensorMask(u32 chn_id)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    u32 mask                             = 0;

    switch (chn_id % 4)
    {
        case 0:
            mask = reg->reg_vif_ch0_sensor_mask_status_vc0;
            break;
        case 1:
            mask = reg->reg_vif_ch0_sensor_mask_status_vc1;
            break;
        case 2:
            mask = reg->reg_vif_ch0_sensor_mask_status_vc2;
            break;
    }
    return mask;
}

void HAL_VIF_SensorMaskSel(u32 chn_id, u8 u8Mode)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    switch (chn_id % 4)
    {
        case 0:
            reg->reg_vif_ch0_sensor_mask_sel_vc0 = u8Mode;
            break;
        case 1:
            reg->reg_vif_ch0_sensor_mask_sel_vc1 = u8Mode;
            break;
        case 2:
            reg->reg_vif_ch0_sensor_mask_sel_vc2 = u8Mode;
            break;
    }
}

void HAL_VIF_SensorBitSwap(u32 chn_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_sensor_bit_swap = OnOff;
}

void HAL_VIF_SensorHsyncPolarity(u32 chn_id, VifSensorPolarity_e polarity)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_sensor_hsync_polarity = 0;
    if (polarity == E_VIF_SENSOR_POLARITY_HIGH_ACTIVE)
    {
        reg->reg_vif_ch0_sensor_hs_dly = 1;
        reg->reg_vif_ch0_hsync_invert  = 0;
    }
    else
    {
        reg->reg_vif_ch0_sensor_hs_dly = 0;
        reg->reg_vif_ch0_hsync_invert  = 1;
    }
}

void HAL_VIF_SensorVsyncPolarity(u32 chn_id, VifSensorPolarity_e polarity)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_sensor_vsync_polarity = 0;
    if (polarity == E_VIF_SENSOR_POLARITY_HIGH_ACTIVE)
    {
        reg->reg_vif_ch0_sensor_vs_dly = 3;
        reg->reg_vif_ch0_vsync_invert  = 0;
    }
    else
    {
        reg->reg_vif_ch0_sensor_vs_dly = 0;
        reg->reg_vif_ch0_vsync_invert  = 1;
    }
}

void HAL_VIF_SensorHsyncPolarityBt656(u32 chn_id, VifSensorPolarity_e polarity)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_sensor_hsync_polarity = 1;
    reg->reg_vif_ch0_sensor_hs_dly         = 1;
    reg->reg_vif_ch0_hsync_invert          = 0;
}

void HAL_VIF_SensorVsyncPolarityBt656(u32 chn_id, VifSensorPolarity_e polarity)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_sensor_vsync_polarity = 1;
    reg->reg_vif_ch0_sensor_vs_dly         = 3;
    reg->reg_vif_ch0_vsync_invert          = 0;
}

void HAL_VIF_SensorFormatGroup(u32 chn_id, VifSensorPixelBitShift_e ePixelBitShift, VifSensorBitMode_e mode, VifSensorFormat_e format)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    u16 dummy                            = reg->reg_vif_ch0_dummy1;
    u32 cfg                              = (ePixelBitShift & 3) | ((mode & 3) << 2) | ((format & 3) << 4);
    int i;

    reg->reg_vif_ch0_cfg_sel  = 1;
    reg->reg_vif_ch0_cfg_addr = chn_id % 4;
    reg->reg_vif_ch0_cfg_wd   = cfg;
    reg->reg_vif_ch0_cfg_we   = 1;
    for (i = 0; i < 10; i++)
        reg->reg_vif_ch0_dummy1 = dummy;
}

void HAL_VIF_SelectSource(u32 grp_id, VifGroupSource_e src)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    switch (src)
    {
        case E_VIF_GROUP_SRC_BT656:
            reg->reg_vif_ch0_src_sel           = 4;
            reg->reg_vif_ch0_itu_tdm_bt1120_en = 0;
            reg->reg_vif_ch0_dummy             = 0;
            break;
        case E_VIF_GROUP_SRC_BT1120:
            reg->reg_vif_ch0_src_sel           = 4;
            reg->reg_vif_ch0_itu_tdm_bt1120_en = 1;
            reg->reg_vif_ch0_dummy             = 0;
            break;
        case E_VIF_GROUP_SRC_PATTERN_GEN:
            reg->reg_vif_ch0_src_sel           = 0x1F;
            reg->reg_vif_ch0_itu_tdm_bt1120_en = 0;
            reg->reg_vif_ch0_dummy             = 0;
            break;
        default:
            reg->reg_vif_ch0_src_sel           = src;
            reg->reg_vif_ch0_itu_tdm_bt1120_en = 0;
            break;
    }
}

void HAL_VIF_SensorRgbIn(u32 chn_id, VifSensorInputFormat_e format)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_sensor_rgb_in = format;
}

void HAL_VIF_SensorYc16Bit(u32 chn_id, VifSensorYcInputFormat_e format)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_sensor_yc16bit = format;
}

void HAL_VIF_SensorHsDly(u32 chn_id, VifSensorHsDelay_e delay)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_sensor_hs_dly = delay;
}

void HAL_VIF_Crop(u32 chn_id, u32 x, u32 y, u32 width, u32 height)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    u16 dummy                            = reg->reg_vif_ch0_dummy1;
    int i;

    reg->reg_vif_ch0_cfg_sel  = 2;
    reg->reg_vif_ch0_cfg_wd   = x;
    reg->reg_vif_ch0_cfg_wd_1 = x + width - 1;
    reg->reg_vif_ch0_cfg_wd_2 = y;
    reg->reg_vif_ch0_cfg_wd_3 = y + height - 1;
    reg->reg_vif_ch0_cfg_addr = chn_id % 4;
    reg->reg_vif_ch0_cfg_we   = 1;
    for (i = 0; i < 10; i++)
        reg->reg_vif_ch0_dummy1 = dummy;
}

void HAL_VIF_CropEnable(u32 chn_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    u8 val                               = reg->reg_vif_ch0_crop_en_all_vc;

    if (OnOff)
        val |= 1 << (chn_id % 4);
    else
        val &= ~(1 << (chn_id % 4));
    reg->reg_vif_ch0_crop_en_all_vc = val;
}

void HAL_VIF_Vif2IspLineCnt0(u32 chn_id, u32 LineCnt)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    u16 dummy                            = reg->reg_vif_ch0_dummy1;

    reg->reg_vif_ch0_cfg_re   = 1;
    reg->reg_vif_ch0_cfg_sel  = 3;
    reg->reg_vif_ch0_cfg_addr = chn_id % 4;
    reg->reg_vif_ch0_cfg_wd   = LineCnt;
    reg->reg_vif_ch0_cfg_wd_1 = reg->reg_vif_ch0_cfg_rd_1;
    reg->reg_vif_ch0_cfg_wd_2 = reg->reg_vif_ch0_cfg_rd_2;
    reg->reg_vif_ch0_cfg_wd_3 = reg->reg_vif_ch0_cfg_rd_3;
    reg->reg_vif_ch0_cfg_addr = chn_id % 4;
    reg->reg_vif_ch0_cfg_we   = 1;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
}

void HAL_VIF_Vif2IspLineCnt1(u32 chn_id, u32 LineCnt)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    u16 dummy                            = reg->reg_vif_ch0_dummy1;

    reg->reg_vif_ch0_cfg_re   = 1;
    reg->reg_vif_ch0_cfg_sel  = 3;
    reg->reg_vif_ch0_cfg_addr = chn_id % 4;
    reg->reg_vif_ch0_cfg_wd   = reg->reg_vif_ch0_cfg_rd;
    reg->reg_vif_ch0_cfg_wd_1 = LineCnt;
    reg->reg_vif_ch0_cfg_wd_2 = reg->reg_vif_ch0_cfg_rd_2;
    reg->reg_vif_ch0_cfg_wd_3 = reg->reg_vif_ch0_cfg_rd_3;
    reg->reg_vif_ch0_cfg_addr = chn_id % 4;
    reg->reg_vif_ch0_cfg_we   = 1;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
}

void HAL_VIF_Vif2IspPixCnt(u32 chn_id, u64 PixCnt)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    u16 dummy                            = reg->reg_vif_ch0_dummy1;

    reg->reg_vif_ch0_cfg_re   = 1;
    reg->reg_vif_ch0_cfg_sel  = 3;
    reg->reg_vif_ch0_cfg_addr = chn_id % 4;
    reg->reg_vif_ch0_cfg_wd   = reg->reg_vif_ch0_cfg_rd;
    reg->reg_vif_ch0_cfg_wd_1 = reg->reg_vif_ch0_cfg_rd_1;
    reg->reg_vif_ch0_cfg_wd_2 = PixCnt & 0xFFFF;
    reg->reg_vif_ch0_cfg_wd_3 = (PixCnt >> 16) & 0xFF;
    reg->reg_vif_ch0_cfg_addr = chn_id % 4;
    reg->reg_vif_ch0_cfg_we   = 1;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
}

void HAL_VIF_LiCh(u32 chn_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_li_ch = OnOff;
}

void HAL_VIF_LiModeEn(u32 chn_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_li_mode_en = OnOff;
}

void HAL_VIF_PatTgenEn(u32 grp_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    reg->reg_vif_ch0_pat_tgen_en = OnOff;
}

void HAL_VIF_PatDgenEn(u32 grp_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    reg->reg_vif_ch0_pat_dgen_en = OnOff;
}

void HAL_VIF_PatSensorArray(u32 grp_id, VifBayerMode_e bayer)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    reg->reg_vif_ch0_pat_sensor_array = bayer;
}

void HAL_VIF_PatDeRate(u32 grp_id, int rate)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    reg->reg_vif_ch0_pat_de_rate = rate;
}

void HAL_VIF_PatDgen4PMode(u32 grp_id, u32 nEnable)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    if (DRV_VIF_GetLogLv() & 2)
        CamOsPrintf("[%s]group:%d enable:%d", __FUNCTION__, grp_id, nEnable);
    if (reg)
        reg->reg_vif_ch0_pat_dgen_4p_mode = nEnable;
}

void HAL_VIF_PatGenInit(u32 grp_id, VifPatInfoParam_t *tVifPatInfo)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    reg->reg_vif_ch0_pat_img_width_m1   = tVifPatInfo->PAT_ImgWidthM1;
    reg->reg_vif_ch0_pat_img_height_m1  = tVifPatInfo->PAT_ImgHeightM1;
    reg->reg_vif_ch0_pat_vs_line        = tVifPatInfo->PAT_VsLine;
    reg->reg_vif_ch0_pat_hs_pxl         = tVifPatInfo->PAT_HsPxl;
    reg->reg_vif_ch0_pat_hblank         = tVifPatInfo->PAT_Hblank;
    reg->reg_vif_ch0_pat_vblank         = tVifPatInfo->PAT_Vblank;
    reg->reg_vif_ch0_pat_blk_width_m1   = tVifPatInfo->PAT_BlkWidthM1;
    reg->reg_vif_ch0_pat_blk_height_m1  = tVifPatInfo->PAT_BlkHeightM1;
    reg->reg_vif_ch0_pat_color_init_idx = tVifPatInfo->PAT_ColorInitIdx;
    reg->reg_vif_ch0_pat_color_percent  = tVifPatInfo->PAT_ColorPercent;
    reg->reg_vif_ch0_pat_frm_chg_rate   = tVifPatInfo->PAT_FrmChgRate;
    reg->reg_vif_ch0_pat_frm_chg_x      = tVifPatInfo->PAT_FrmChgX;
    reg->reg_vif_ch0_pat_frm_chg_y      = tVifPatInfo->PAT_FrmChgY;
    reg->reg_vif_ch0_test_yc_swap       = tVifPatInfo->PAT_TestYcSwap;
    reg->reg_vif_ch0_pat_dgen_4p_mode   = tVifPatInfo->PAT_Dgen4PMode;
    reg->reg_vif_ch0_pat_fd_en          = tVifPatInfo->PAT_PatFdEn;
}

void HAL_VIF_PatternGenPclkSrc(u32 grp_id)
{
    volatile infinity6d_reg_block *clk   = HAL_VIF_GetHandle(E_VIF_HANDLE_ISPCLKGEN);
    volatile infinity6d_reg_isp_vif *vif = HAL_VIF_GetVif0Reg();

    if (vif->reg_vif_ch0_sw_used0 == 1)
        grp_id = 1 - grp_id;
    switch (grp_id)
    {
        case 0:
            clk->reg_ckg_snr0 = 0x90;
            break;
        case 1:
            clk->reg_ckg_snr1 = 0x90;
            break;
        case 2:
            clk->reg_ckg_snr2 = 0x90;
            break;
        case 3:
            clk->reg_ckg_snr3 = 0x90;
            break;
        default:
            break;
    }
}

void HAL_VIF_Bt656InputSelect(void)
{
}

void HAL_VIF_Bt656ChannelDetectEnable(void)
{
}

void HAL_VIF_Bt656VsDelay(void)
{
}

void HAL_VIF_Bt656HorizontalCropSize(void)
{
}

void HAL_VIF_SetPclkSource(u32 chn_id, VifPclk_e eClk, u8 inverse, u8 gating)
{
    volatile infinity6d_reg_block *clk   = HAL_VIF_GetHandle(E_VIF_HANDLE_ISPCLKGEN);
    volatile infinity6d_reg_isp_vif *vif = HAL_VIF_GetVif0Reg();
    u8 val                               = ((inverse & 1) << 1) | (gating & 1);
    u32 grp_id                           = chn_id / 4;

    if (vif->reg_vif_ch0_sw_used0 == 1)
        grp_id = 1 - grp_id;
    switch (grp_id)
    {
        case 0:
            if (clk->reg_ckg_snr0 == 1)
                val = 8;
            clk->reg_ckg_snr0 = val;
            break;
        case 1:
            if (clk->reg_ckg_snr1 == 1)
                val = 8;
            clk->reg_ckg_snr1 = val;
            break;
        case 2:
            clk->reg_ckg_snr2 = val;
            break;
        case 3:
            clk->reg_ckg_snr3 = val;
            break;
        default:
            break;
    }
}

void HAL_VIF_SetPatternGenPclkSrc(u32 grp_id)
{
    volatile infinity6d_reg_block *clk   = HAL_VIF_GetHandle(E_VIF_HANDLE_ISPCLKGEN);
    volatile infinity6d_reg_isp_vif *vif = HAL_VIF_GetVif0Reg();

    if (vif->reg_vif_ch0_sw_used0 == 1)
        grp_id = 1 - grp_id;
    switch (grp_id)
    {
        case 0:
            clk->reg_ckg_snr0 = 8;
            break;
        case 1:
            clk->reg_ckg_snr1 = 8;
            break;
        case 2:
            clk->reg_ckg_snr2 = 8;
            break;
        case 3:
            clk->reg_ckg_snr3 = 8;
            break;
        default:
            break;
    }
}

void HAL_VIF_Bt656PclkSrc(u32 grp_id)
{
    volatile infinity6d_reg_block *clk = HAL_VIF_GetHandle(E_VIF_HANDLE_ISPCLKGEN);

    clk->reg_ckg_bt656_0 = 0xC;
    switch (grp_id)
    {
        case 0:
            clk->reg_ckg_snr0 = 1;
            break;
        case 1:
            clk->reg_ckg_snr2 = 0x84;
            break;
        case 2:
            clk->reg_ckg_snr1 = 1;
            break;
        case 3:
            clk->reg_ckg_snr3 = 0x8C;
            break;
        default:
            break;
    }
}

void HAL_VIF_ParallelPclkSrc(u32 grp_id)
{
    volatile infinity6d_reg_block *clk;

    if (grp_id)
        return;
    clk = HAL_VIF_GetHandle(E_VIF_HANDLE_ISPCLKGEN);

    clk->reg_ckg_bt656_0 = 0xC;
    clk->reg_ckg_snr0    = 0x10;
}

void HAL_VIF_GetVifInfo(u32 chn_id, VifInfo_t *info)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    info->uReceiveWidth  = reg->reg_vif_ch0_total_pix_cnt0;
    info->uReceiveHeight = reg->reg_vif_ch0_total_line_cnt0;
}

int HAL_VIF_ShowInfo(u32 chn_id, void *m)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    static const u8 pix_fmt[4]           = {8, 10, 16, 12};
    u16 dummy                            = reg->reg_vif_ch0_dummy1;
    u32 vc                               = chn_id % 4;
    u32 src                              = reg->reg_vif_ch0_src_sel;

    CamProcSeqPrintf(m, "CH_EN: %d\n", reg->reg_vif_ch0_en);
    CamProcSeqPrintf(m, "SRC: %s\n", src < sizeof(_StrVifSrc) / sizeof(_StrVifSrc[0]) ? _StrVifSrc[src] : "NULL");
    CamProcSeqPrintf(m, "INPUT_FMT: %s\n", _InputFmt[reg->reg_vif_ch0_sensor_rgb_in]);
    reg->reg_vif_ch0_cfg_sel  = 1;
    reg->reg_vif_ch0_cfg_addr = vc;
    reg->reg_vif_ch0_cfg_re   = 1;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    CamProcSeqPrintf(m, "PIX_FMT: %d bits\n", pix_fmt[(u8)reg->reg_vif_ch0_cfg_rd >> 4]);
    CamProcSeqPrintf(m, "CROP_EN: %d\n", (reg->reg_vif_ch0_crop_en_all_vc >> vc) & 1);
    reg->reg_vif_ch0_cfg_sel  = 2;
    reg->reg_vif_ch0_cfg_addr = vc;
    reg->reg_vif_ch0_cfg_re   = 1;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    CamProcSeqPrintf(m, "CROP_START_X: %d - %d\t\n", reg->reg_vif_ch0_cfg_rd, reg->reg_vif_ch0_cfg_rd_1);
    CamProcSeqPrintf(m, "CROP_START_Y: %d - %d\t\n", reg->reg_vif_ch0_cfg_rd_2, reg->reg_vif_ch0_cfg_rd_3);
    reg->reg_vif_ch0_crop_cnt0_select  = vc;
    reg->reg_vif_ch0_total_cnt0_select = vc;
    reg->reg_vif_ch0_dummy1            = dummy;
    reg->reg_vif_ch0_dummy1            = dummy;
    reg->reg_vif_ch0_dummy1            = dummy;
    CamProcSeqPrintf(m, "PIXEL_CNT: %d\n", reg->reg_vif_ch0_crop_pix_cnt0);
    CamProcSeqPrintf(m, "LINE_CNT: %d\n", reg->reg_vif_ch0_crop_line_cnt0);
    CamProcSeqPrintf(m, "TOTAL_PIXEL_CNT: %d\n", reg->reg_vif_ch0_total_pix_cnt0);
    CamProcSeqPrintf(m, "TOTAL_LINE_CNT: %d\n", reg->reg_vif_ch0_total_line_cnt0);
    return 0;
}

int HAL_VIF_GetInfo(u32 chn_id, HalVifInfo_t *pInfo)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    u16 dummy                            = reg->reg_vif_ch0_dummy1;
    u32 vc                               = chn_id % 4;

    pInfo->bEn                         = reg->reg_vif_ch0_en;
    pInfo->nSrc                        = reg->reg_vif_ch0_src_sel;
    pInfo->nInputFmt                   = reg->reg_vif_ch0_sensor_rgb_in;
    reg->reg_vif_ch0_cfg_addr          = vc;
    reg->reg_vif_ch0_cfg_sel           = 1;
    reg->reg_vif_ch0_cfg_re            = 1;
    reg->reg_vif_ch0_dummy1            = dummy;
    reg->reg_vif_ch0_dummy1            = dummy;
    reg->reg_vif_ch0_dummy1            = dummy;
    pInfo->nPixelFmt                   = (reg->reg_vif_ch0_cfg_rd >> 4) & 3;
    pInfo->nVC                         = reg->reg_vif_ch0_src_sel;
    reg->reg_vif_ch0_cfg_addr          = vc;
    reg->reg_vif_ch0_cfg_sel           = 2;
    reg->reg_vif_ch0_cfg_re            = 1;
    reg->reg_vif_ch0_crop_cnt0_select  = vc;
    reg->reg_vif_ch0_total_cnt0_select = vc;
    reg->reg_vif_ch0_dummy1            = dummy;
    reg->reg_vif_ch0_dummy1            = dummy;
    reg->reg_vif_ch0_dummy1            = dummy;
    pInfo->nCropW                      = reg->reg_vif_ch0_cfg_rd_1 - reg->reg_vif_ch0_cfg_rd + 1;
    pInfo->nCropH                      = reg->reg_vif_ch0_cfg_rd_3 - reg->reg_vif_ch0_cfg_rd_2 + 1;
    pInfo->nRecvW                      = reg->reg_vif_ch0_crop_pix_cnt0;
    pInfo->nRecvH                      = reg->reg_vif_ch0_crop_line_cnt0;
    pInfo->nRecvTotalW                 = reg->reg_vif_ch0_total_pix_cnt0;
    pInfo->nRecvTotalH                 = reg->reg_vif_ch0_total_line_cnt0;
    pInfo->nCropX                      = reg->reg_vif_ch0_cfg_rd;
    pInfo->nCropY                      = reg->reg_vif_ch0_cfg_rd_2;
    return 0;
}

void HAL_VIF_ItuSetPadEnable(u32 group, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_padtop *reg;

    if (group == 2)
    {
        reg                    = HAL_VIF_GetHandle(E_VIF_HANDLE_PADTOP);
        reg->reg_isp0_itu_en = OnOff;
    }
}

void HAL_VIF_ItuTdmEnable(u32 group, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (group >= 2)
        return;
    reg = (void *)g_Au32VifReg[group];

    reg->reg_vif_ch0_itu_tdm_en = OnOff;
}

void HAL_VIF_ItuTdmConfig(u32 group, u32 ch_num, u32 edge)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (group >= 2)
        return;
    reg = (void *)g_Au32VifReg[group];

    switch (ch_num)
    {
        case 0:
            reg->reg_vif_ch0_itu_tdm_ch_num       = 0;
            reg->reg_vif_ch0_itu_tdm_ch_num_embed = 0;
            break;
        case 1:
            reg->reg_vif_ch0_itu_tdm_ch_num       = 1;
            reg->reg_vif_ch0_itu_tdm_ch_num_embed = 1;
            break;
        case 2:
            reg->reg_vif_ch0_itu_tdm_ch_num       = 3;
            reg->reg_vif_ch0_itu_tdm_ch_num_embed = 1;
            break;
        default:
            break;
    }
    if (edge == 2)
        reg->reg_vif_ch0_itu_tdm_dual_edge_en = 1;
    else
        reg->reg_vif_ch0_itu_tdm_dual_edge_en = 0;
}

void HAL_VIF_ItuTdmYcOutSwap(u32 chn_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_itu_tdm_yc_out_swap_en = OnOff;
}

void HAL_VIF_ItuTdmYcInSwap(u32 chn_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_itu_tdm_yc_in_swap_en = OnOff;
}

u32 HAL_VIF_ItuTdmGetYcOutSwap(u32 chn_id)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    return reg->reg_vif_ch0_itu_tdm_yc_out_swap_en;
}

void HAL_VIF_ItuTdmBt1120YuvSwap(void)
{
}

void HAL_VIF_AffMerge(u32 u32AFifoId, u32 u32MergeEn)
{
    volatile infinity6d_reg_isp1 *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);

    switch (u32AFifoId)
    {
        case 0:
            reg->reg_sfifo0_2in1_en = !u32MergeEn;
            break;
        case 1:
            reg->reg_sfifo0_2in1_en = 1;
            break;
        case 2:
            reg->reg_sfifo2_2in1_en = 0;
            break;
        default:
            break;
    }
}

void HAL_VIF_FifoMuxSelect(u32 afifo_id, u32 chn_id, u32 u32AllVCEn)
{
    volatile infinity6d_reg_isp1 *reg    = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);
    volatile infinity6d_reg_isp_vif *vif = HAL_VIF_GetVif0Reg();
    u32 vif_sel                          = chn_id / 4;

    if (vif->reg_vif_ch0_sw_used0 == 1)
    {
        if (vif_sel == 0)
            vif_sel = 1;
        else if (vif_sel == 1)
            vif_sel = 0;
    }
    switch (afifo_id)
    {
        case 0:
            reg->reg_aff0_vif_sel = vif_sel & 3;
            reg->reg_aff0_vc_sel  = ((chn_id & 3) | (u32AllVCEn << 4)) & 0x13;
            break;
        case 1:
            reg->reg_aff1_vif_sel = vif_sel & 3;
            reg->reg_aff1_vc_sel  = ((chn_id & 3) | (u32AllVCEn << 4)) & 0x13;
            break;
        case 2:
            reg->reg_aff2_vif_sel = vif_sel & 3;
            reg->reg_aff2_vc_sel  = ((chn_id & 3) | (u32AllVCEn << 4)) & 0x13;
            break;
        case 3:
            reg->reg_aff3_vif_sel = vif_sel & 3;
            reg->reg_aff3_vc_sel  = ((chn_id & 3) | (u32AllVCEn << 4)) & 0x13;
            break;
        default:
            break;
    }
}

u32 VifSysRegV2R(void *virt)
{
    return (unsigned long)virt - g_riuRegBase;
}

void VifRegWM(VifCmdqIf_t *handle, u32 ispDevId, void *pVirtBase, u16 nOffset, u16 nVal, u16 nMask)
{
    u8 shift = VifRegBitShift(nMask);

    if (handle && pVirtBase && handle->RegWM)
        handle->RegWM(ispDevId, handle, (VifSysRegV2R(pVirtBase) >> 1) + nOffset, nVal << shift, nMask);
}

void HAL_VIF_FifoMuxSelectWM(VifCmdqIf_t *handle, u32 afifo_id, u32 chn_id, u32 u32AllVCEn)
{
    void *reg                            = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);
    volatile infinity6d_reg_isp_vif *vif = HAL_VIF_GetVif0Reg();
    u32 vif_sel                          = chn_id / 4;

    if (vif->reg_vif_ch0_sw_used0 == 1)
    {
        if (vif_sel == 0)
            vif_sel = 1;
        else if (vif_sel == 1)
            vif_sel = 0;
    }
    switch (afifo_id)
    {
        case 0:
            VifRegWM(handle, 0, reg, 0x10, vif_sel & 3, 0xF);
            break;
        case 1:
            VifRegWM(handle, 0, reg, 0x12, vif_sel & 3, 0xF);
            break;
        default:
            break;
    }
}

void HAL_VIF_GpioSelectWM(VifCmdqIf_t *handle, u32 offset, u32 mask, u32 level)
{
    volatile u16 *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_PADGPIO);

    if (handle)
    {
        VifRegWM(handle, 0, (void *)reg, offset, level & 1, mask);
    }
    else
    {
        u16 val = reg[offset] & ~mask;

        if (level & 1)
            val |= mask;
        reg[offset] = val;
    }
}

void HAL_VIF_GpioRead(u32 offset, u32 mask, u32 *value)
{
    volatile u16 *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_PADGPIO);

    *value = (reg[offset] >> 1) & 1;
}

void HAL_VIF_VcMux2PipeSelectMask(u32 pipe_id, u8 OnOff, u32 afifo_id, u32 chn_id, VifAFifoType_e afifo_type)
{
    volatile infinity6d_reg_isp1 *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP1);

    switch (pipe_id)
    {
        case 0:
            reg->reg_srcp0_aff_sel = (~OnOff << 2) | afifo_id;
            reg->reg_srcp0_src_sel = afifo_type;
            reg->reg_srcp0_vc_sel  = chn_id;
            break;
        case 1:
            reg->reg_srcp1_aff_sel = (~OnOff << 2) | afifo_id;
            reg->reg_srcp1_src_sel = afifo_type;
            reg->reg_srcp1_vc_sel  = chn_id;
            break;
        default:
            break;
    }
}

s32 HAL_VIF_PipeReset(u32 pipe_id)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    switch (pipe_id)
    {
        case 0:
            reg->reg_isp_xvr_p0_rstz = 0;
            reg->reg_isp_xvr_p0_rstz = 1;
            break;
        case 1:
            reg->reg_isp_xvr_p1_rstz = 0;
            reg->reg_isp_xvr_p1_rstz = 1;
            break;
        default:
            break;
    }
    return 0;
}

void HAL_VIF_AffReset(u32 afifo_id)
{
    volatile infinity6d_reg_isp_xvr *xvr = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);
    volatile infinity6d_reg_isp0 *isp0   = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP0);

    if (DRV_VIF_GetLogLv() & 2)
        CamOsPrintf("rst affo%d~\n", afifo_id);
    switch (afifo_id)
    {
        case 0:
            xvr->reg_isp_sw_aff0_rstz     = 0;
            xvr->reg_isp_sw_aff0_rstz     = 1;
            isp0->reg_clr_afifo0_maxvalid = 1;
            break;
        case 1:
            xvr->reg_isp_sw_aff1_rstz     = 0;
            xvr->reg_isp_sw_aff1_rstz     = 1;
            isp0->reg_clr_afifo1_maxvalid = 1;
            break;
        case 2:
            xvr->reg_isp_sw_aff2_rstz     = 0;
            xvr->reg_isp_sw_aff2_rstz     = 1;
            isp0->reg_clr_afifo2_maxvalid = 1;
            break;
        case 3:
            xvr->reg_isp_sw_aff3_rstz     = 0;
            xvr->reg_isp_sw_aff3_rstz     = 1;
            isp0->reg_clr_afifo3_maxvalid = 1;
            break;
        default:
            break;
    }
}

void HAL_VIF_AffClkEnable(u32 afifo_id, u8 nEnable)
{
    volatile infinity6d_reg_isp_xvr *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);
    volatile infinity6d_reg_isp_vif *vif = (void *)HAL_VIF_GetChnBaseAddr(0);
    u16 dummy                            = vif->reg_vif_ch0_dummy1;
    int i;

    switch (afifo_id)
    {
        case 0:
            if (nEnable)
            {
                reg->reg_isp_sw_aff0_rstz         = 0;
                reg->reg_isp_vif0_afifo0_clk_en = nEnable;
                for (i = 0; i < 10; i++)
                    vif->reg_vif_ch0_dummy1 = dummy;
                reg->reg_isp_sw_aff0_rstz = 1;
            }
            else
            {
                reg->reg_isp_vif0_afifo0_clk_en = 0;
            }
            break;
        case 1:
            if (nEnable)
            {
                reg->reg_isp_sw_aff0_rstz         = 0;
                reg->reg_isp_vif1_afifo0_clk_en = nEnable;
                for (i = 0; i < 10; i++)
                    vif->reg_vif_ch0_dummy1 = dummy;
                reg->reg_isp_sw_aff0_rstz = 1;
            }
            else
            {
                reg->reg_isp_vif1_afifo0_clk_en = 0;
            }
            break;
        case 2:
            if (nEnable)
            {
                reg->reg_isp_sw_aff0_rstz         = 0;
                reg->reg_isp_vif2_afifo0_clk_en = nEnable;
                for (i = 0; i < 10; i++)
                    vif->reg_vif_ch0_dummy1 = dummy;
                reg->reg_isp_sw_aff0_rstz = 1;
            }
            else
            {
                reg->reg_isp_vif2_afifo0_clk_en = 0;
            }
            break;
        case 3:
            if (nEnable)
            {
                reg->reg_isp_sw_aff0_rstz         = 0;
                reg->reg_isp_vif3_afifo0_clk_en = nEnable;
                for (i = 0; i < 10; i++)
                    vif->reg_vif_ch0_dummy1 = dummy;
                reg->reg_isp_sw_aff0_rstz = 1;
            }
            else
            {
                reg->reg_isp_vif3_afifo0_clk_en = 0;
            }
            break;
        default:
            break;
    }
}

void HAL_VIF_MaskFifoVsync2T(u32 u32Pipe, VifOnOff_e OnOff)
{
}

void HAL_VIF_FrameMask(u32 chn_id, VifFrameRate_e u32Chnfps)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);
    u16 dummy                            = reg->reg_vif_ch0_dummy1;
    u8 vc                                = chn_id % 4;
    u8 mask                              = 1 << vc;
    u16 cfg;

    reg->reg_vif_ch0_cfg_sel  = 1;
    reg->reg_vif_ch0_cfg_addr = vc;
    reg->reg_vif_ch0_cfg_re   = 1;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    cfg                       = reg->reg_vif_ch0_cfg_rd & 0xFF;

    reg->reg_vif_ch0_frame_mask_clr_all_vc |= mask;
    switch (u32Chnfps)
    {
        case E_VIF_FRAMERATE_FULL:
            reg->reg_vif_ch0_cfg_wd = cfg;
            break;
        case E_VIF_FRAMERATE_HALF:
            reg->reg_vif_ch0_cfg_wd = cfg | (4 << 9);
            break;
        case E_VIF_FRAMERATE_QUARTER:
            reg->reg_vif_ch0_cfg_wd = cfg | (2 << 9);
            break;
        case E_VIF_FRAMERATE_OCTANT:
            reg->reg_vif_ch0_cfg_wd = cfg | (1 << 9);
            break;
        case E_VIF_FRAMERATE_THREE_QUARTERS:
            reg->reg_vif_ch0_cfg_wd = cfg | (6 << 9);
            break;
        default:
            reg->reg_vif_ch0_cfg_wd = cfg;
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] unsupport frame rate\n", __FUNCTION__);
            break;
    }
    reg->reg_vif_ch0_cfg_sel  = 1;
    reg->reg_vif_ch0_cfg_addr = vc;
    reg->reg_vif_ch0_cfg_we   = 1;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_dummy1   = dummy;
    reg->reg_vif_ch0_frame_mask_clr_all_vc &= ~mask;
}

void HAL_VIF_ItuTdmUvSwap(u32 chn_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_itu_tdm_cbcr_swap_en = OnOff;
}

void HAL_VIF_PatFdEn(u32 chn_id, VifOnOff_e OnOff)
{
    volatile infinity6d_reg_isp_vif *reg;

    if (chn_id % 4)
        return;
    reg = (void *)HAL_VIF_GetChnBaseAddr(chn_id);

    reg->reg_vif_ch0_pat_fd_en = OnOff;
}

void HAL_VIF_ClearSwWdmaDoneStatus(u32 u32Pipe)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)g_Au32VifReg[0];

    reg->reg_vif_ch0_sw_used0 &= ~(1 << u32Pipe);
}

u32 HAL_VIF_GetSwWdmaDoneStatus(u32 u32Pipe)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)g_Au32VifReg[0];

    return reg->reg_vif_ch0_sw_used0 & (1 << u32Pipe);
}

int HAL_VIF_IrqClkEn(u32 grp_id, u32 bEn)
{
    volatile infinity6d_reg_isp_vif *reg = (void *)HAL_VIF_GetChnBaseAddr(grp_id * 4);

    if (reg->reg_vif_ch0_irq_clk_en != bEn)
        reg->reg_vif_ch0_irq_clk_en = bEn;
    return 0;
}

void HAL_VIF_PipeCropEnable(u32 pipe, u32 enable)
{
    volatile infinity6d_reg_isp_xvr2 *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    if (enable)
        reg->reg_pxl_crop_en |= 1 << pipe;
    else
        reg->reg_pxl_crop_en &= ~(1 << pipe);
}

void HAL_VIF_PipeCrop(u32 pipe, u32 pxl_st, u32 width, u32 line_st, u32 height)
{
    volatile infinity6d_reg_isp_xvr2 *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    switch (pipe)
    {
        case 0:
            reg->reg_pxl_st0   = pxl_st;
            reg->reg_pxl_end0  = pxl_st + width - 1;
            reg->reg_line_st0  = line_st;
            reg->reg_line_end0 = line_st + height - 1;
            break;
        case 1:
            reg->reg_pxl_st1   = pxl_st;
            reg->reg_pxl_end1  = pxl_st + width - 1;
            reg->reg_line_st1  = line_st;
            reg->reg_line_end1 = line_st + height - 1;
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] Unsupported pipe num!\n", __FUNCTION__);
            break;
    }
}

void HAL_VIF_PipePixelRecoveryRangeEnable(u32 pipe, u32 enable)
{
    volatile infinity6d_reg_isp_xvr2 *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    if (enable)
        reg->reg_pxl_fix_en |= 1 << pipe;
    else
        reg->reg_pxl_fix_en &= ~(1 << pipe);
}

void HAL_VIF_PipePixelRecoveryRange(u32 pipe, u32 range)
{
    volatile infinity6d_reg_isp_xvr2 *reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR2);

    switch (pipe)
    {
        case 0:
            reg->reg_pxl_fix_range0 = range;
            break;
        case 1:
            reg->reg_pxl_fix_range1 = range;
            break;
        default:
            if (DRV_VIF_GetLogLv() & 2)
                CamOsPrintf("[%s] Unsupported pipe num!\n", __FUNCTION__);
            break;
    }
}

int HAL_VIF_PipeRawStoreMode(u32 pipe_id, VifIspWdmaPosition_e isp_dma_pos, u32 ulmode)
{
    volatile infinity6d_reg_isp0 *reg;

    if (isp_dma_pos == E_ISP_DMA_POSITION_HEAD)
    {
        reg = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP0);
        switch (pipe_id)
        {
            case 0:
                reg->reg_p0h_rawstore_mode = ulmode;
                break;
            case 1:
                reg->reg_p1h_rawstore_mode = ulmode;
                break;
            default:
                break;
        }
    }
    else
    {
        if (DRV_VIF_GetLogLv() & 2)
            CamOsPrintf("[%s] %d Unsupported DMA position type!\n", __FUNCTION__, 1624);
        return -1;
    }
    return 0;
}

u32 HAL_VIF_GetVifToIspRealtimePipe(u32 isp_pipe_id)
{
    u32 pipe = 0;

    if (isp_pipe_id == 1)
        pipe = 1;
    return pipe;
}
