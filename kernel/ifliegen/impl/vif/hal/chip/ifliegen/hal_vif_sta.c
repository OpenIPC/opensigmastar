#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "drv_vif_datatype.h"
#include "reg_isp_xvr.h"
#include "reg_isp_sta.h"
#include "reg_isp_mcm.h"
#include "reg_vif_ai0.h"
#include "reg_vif_sta.h"
#include "reg_af0_common.h"
#include "reg_af1_common.h"
#include "hal_vif_sta_datatype.h"
#include "hal_vif_sta.h"
#include "hal_vif.h"
#include "drv_vif_log.h"
#include "drv_vif_utils.h"
#include "vif_macros.h"

#define VIF_STA_WIN_MIN_W        60
#define VIF_STA_WIN_MIN_H        40
#define VIF_STA_AE_BLK_NUM_X     128
#define VIF_STA_AE_BLK_NUM_Y     90
#define VIF_STA_AE_BLK_SIZE_X    10
#define VIF_STA_AE_BLK_SIZE_Y    8
#define VIF_STA_AF_WIN_NUM       16
#define VIF_STA_AF_WIN_RATIO     1024
#define VIF_STA_PIPE_P3          3
#define VIF_STA_PIPE_P7          7
#define VIF_STA_SRC_VIF_P3       13
#define VIF_STA_SRC_VIF_P7       14
#define VIF_STA_MCM_OFF          0x00
#define VIF_STA_MCM_ON           0xF0
#define VIF_STA_LIMIT(val, max)  ((val) > (max) ? (max) : (val))
#define VIF_STA_AT_LEAST(val, min) ((val) > (min) ? (val) : (min))
#define VIF_STA_AE_DIV_M1(num)   (((100 << 16) / (num) + 50) / 100 - 1)
#define VIF_STA_LDG_SLOPE(x, y, n) ((x)[(n) + 1] == (x)[n] ? 0 : (((((y)[(n) + 1] - (y)[n]) * 256) / ((x)[(n) + 1] - (x)[n])) & 0xFFF))

static VifAfFirFilter_t g_vifAfFirFilterInit = {
    .fir_b0 = 63,
    .fir_b1 = 2,
    .fir_b2 = 63,
};

int HAL_VIF_SetAeWinP3(VIF_Cus3aAeWin_t *pAeWin, const VIF_WindowRect_t *pRect, const VIF_WindowRect_t *pRectMax)
{
    volatile reg_isp_sta *ispSta = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_STA);
    VIF_Cus3aAeWin_t ae;
    u32              gbr, gbg, gbb;
    u32              br, bb, bg;

    if (pRect->w < VIF_STA_WIN_MIN_W || pRect->h < VIF_STA_WIN_MIN_H)
    {
        VIF_DRV_ERR("image (%d,%d) smaller than (%d, %d)\n", pRect->w, pRect->h, VIF_STA_WIN_MIN_W, VIF_STA_WIN_MIN_H);
        return -1;
    }
    if (pRect->x + pRect->w > pRectMax->w || pRect->y + pRect->h > pRectMax->h)
    {
        VIF_DRV_ERR("image (%d,%d) greater than (%d, %d)\n", pRect->w, pRect->h, pRectMax->w, pRectMax->h);
        return -1;
    }

    ae.blkNumX = pAeWin->blkNumX == 0 ? VIF_STA_AE_BLK_NUM_X : pAeWin->blkNumX;
    if (pRect->w < ae.blkNumX * VIF_STA_AE_BLK_SIZE_X)
    {
        ae.blkNumX      = pRect->w / VIF_STA_AE_BLK_SIZE_X;
        pAeWin->blkNumX = ae.blkNumX;
    }
    ae.blkNumY = pAeWin->blkNumY == 0 ? VIF_STA_AE_BLK_NUM_Y : pAeWin->blkNumY;
    if (pRect->h < ae.blkNumY * VIF_STA_AE_BLK_SIZE_Y)
    {
        ae.blkNumY      = pRect->h / VIF_STA_AE_BLK_SIZE_Y;
        pAeWin->blkNumY = ae.blkNumY;
    }
    ae.blkSizeX = pRect->w / ae.blkNumX;
    ae.blkSizeY = pRect->h / ae.blkNumY;
    ae.blkOfstH = pRect->x + (pRect->w % ae.blkNumX + 1) / 2;
    ae.blkOfstV = pRect->y + (pRect->h % ae.blkNumY + 1) / 2;

    gbr = ((ae.blkSizeX + 1) / 2) * (ae.blkSizeY / 2);
    gbb = (ae.blkSizeX / 2) * ((ae.blkSizeY + 1) / 2);
    gbg = ae.blkSizeX * ae.blkSizeY - gbr - gbb;
    br  = (ae.blkSizeX / 2) * (ae.blkSizeY / 2);
    bb  = ((ae.blkSizeX + 1) / 2) * ((ae.blkSizeY + 1) / 2);
    bg  = ae.blkSizeX * ae.blkSizeY - br - bb;

    ispSta->reg_ae_div_a_m1 = VIF_STA_AE_DIV_M1(gbr);
    ispSta->reg_ae_div_b_m1 = VIF_STA_AE_DIV_M1(gbg);
    ispSta->reg_ae_div_c_m1 = VIF_STA_AE_DIV_M1(gbb);
    ispSta->reg_ae_div_d_m1 = VIF_STA_AE_DIV_M1(br);
    ispSta->reg_ae_div_e_m1 = VIF_STA_AE_DIV_M1(bg);
    ispSta->reg_ae_div_f_m1 = VIF_STA_AE_DIV_M1(bb);

    ispSta->reg_ae_blksize_x_m1 = ae.blkSizeX - 1;
    ispSta->reg_ae_blksize_y_m1 = ae.blkSizeY - 1;
    ispSta->reg_ae_blknum_x_m1  = ae.blkNumX - 1;
    ispSta->reg_ae_blknum_y_m1  = ae.blkNumY - 1;
    ispSta->reg_ae_blk_h_offset = ae.blkOfstH;
    ispSta->reg_ae_blk_v_offset = ae.blkOfstV;
    ispSta->reg_ae_acc_sft      = 0;
    return 0;
}

int HAL_VIF_SetAeWinEnP3(u8 bAeEnable)
{
    volatile reg_isp_sta *ispSta = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_STA);

    ispSta->reg_isp_statis_ae_en = bAeEnable;
    return 0;
}

int HAL_VIF_SetAeSrcP3(u8 src)
{
    volatile reg_isp_sta *ispSta = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_STA);

    ispSta->reg_isp_sta_ae_gated_clk_en = 0;
    ispSta->reg_isp_ae_in_mode          = src;
    ispSta->reg_isp_sta_ae_gated_clk_en = 1;
    return 0;
}

void HAL_VIF_SetAeObcGainP3(VifAeObcGain_t *cfg)
{
}

void HAL_VIF_SetAfObcGainP3(VifAfObcGain_t *cfg)
{
}

void HAL_VIF_SetAeObcGainP7(VifAeObcGain_t *cfg)
{
}

void HAL_VIF_SetAfObcGainP7(VifAfObcGain_t *cfg)
{
}

int HAL_VIF_SetAeWinP7(VIF_Cus3aAeWin_t *pAeWin, const VIF_WindowRect_t *pRect, const VIF_WindowRect_t *pRectMax)
{
    volatile reg_isp_vif_sta *vifSta = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_STA);
    VIF_Cus3aAeWin_t ae;
    u32              gbr, gbg, gbb;
    u32              br, bb, bg;

    if (pRect->w < VIF_STA_WIN_MIN_W || pRect->h < VIF_STA_WIN_MIN_H)
    {
        VIF_DRV_ERR("image (%d,%d) smaller than (%d, %d)\n", pRect->w, pRect->h, VIF_STA_WIN_MIN_W, VIF_STA_WIN_MIN_H);
        return -1;
    }
    if (pRect->x + pRect->w > pRectMax->w || pRect->y + pRect->h > pRectMax->h)
    {
        VIF_DRV_ERR("image (%d,%d) greater than (%d, %d)\n", pRect->w, pRect->h, pRectMax->w, pRectMax->h);
        return -1;
    }

    ae.blkNumX = pAeWin->blkNumX == 0 ? VIF_STA_AE_BLK_NUM_X : pAeWin->blkNumX;
    if (pRect->w < ae.blkNumX * VIF_STA_AE_BLK_SIZE_X)
    {
        ae.blkNumX      = pRect->w / VIF_STA_AE_BLK_SIZE_X;
        pAeWin->blkNumX = ae.blkNumX;
    }
    ae.blkNumY = pAeWin->blkNumY == 0 ? VIF_STA_AE_BLK_NUM_Y : pAeWin->blkNumY;
    if (pRect->h < ae.blkNumY * VIF_STA_AE_BLK_SIZE_Y)
    {
        ae.blkNumY      = pRect->h / VIF_STA_AE_BLK_SIZE_Y;
        pAeWin->blkNumY = ae.blkNumY;
    }
    ae.blkSizeX = pRect->w / ae.blkNumX;
    ae.blkSizeY = pRect->h / ae.blkNumY;
    ae.blkOfstH = pRect->x + (pRect->w % ae.blkNumX + 1) / 2;
    ae.blkOfstV = pRect->y + (pRect->h % ae.blkNumY + 1) / 2;

    gbr = ((ae.blkSizeX + 1) / 2) * (ae.blkSizeY / 2);
    gbb = (ae.blkSizeX / 2) * ((ae.blkSizeY + 1) / 2);
    gbg = ae.blkSizeX * ae.blkSizeY - gbr - gbb;
    br  = (ae.blkSizeX / 2) * (ae.blkSizeY / 2);
    bb  = ((ae.blkSizeX + 1) / 2) * ((ae.blkSizeY + 1) / 2);
    bg  = ae.blkSizeX * ae.blkSizeY - br - bb;

    vifSta->reg_ae_div_a_m1 = VIF_STA_AE_DIV_M1(gbr);
    vifSta->reg_ae_div_b_m1 = VIF_STA_AE_DIV_M1(gbg);
    vifSta->reg_ae_div_c_m1 = VIF_STA_AE_DIV_M1(gbb);
    vifSta->reg_ae_div_d_m1 = VIF_STA_AE_DIV_M1(br);
    vifSta->reg_ae_div_e_m1 = VIF_STA_AE_DIV_M1(bg);
    vifSta->reg_ae_div_f_m1 = VIF_STA_AE_DIV_M1(bb);

    vifSta->reg_ae_blksize_x_m1 = ae.blkSizeX - 1;
    vifSta->reg_ae_blksize_y_m1 = ae.blkSizeY - 1;
    vifSta->reg_ae_blknum_x_m1  = ae.blkNumX - 1;
    vifSta->reg_ae_blknum_y_m1  = ae.blkNumY - 1;
    vifSta->reg_ae_blk_h_offset = ae.blkOfstH;
    vifSta->reg_ae_blk_v_offset = ae.blkOfstV;
    vifSta->reg_ae_acc_sft      = 0;
    return 0;
}

int HAL_VIF_SetAeWinEnP7(u8 bAeEnable)
{
    volatile reg_isp_vif_sta *vifSta = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_STA);

    vifSta->reg_isp_statis_ae_en = bAeEnable;
    return 0;
}

int HAL_VIF_SetAeSrcP7(u8 src)
{
    volatile reg_isp_vif_sta *vifSta = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_STA);

    vifSta->reg_isp_ae_in_mode = src;
    return 0;
}

static int _HAL_VIF_IntToTwosComplement(int in, int in_unsign, int in_bit, int out_bit)
{
    int out           = in;
    int s32SignMask   = 1 << (out_bit - 1);
    int s32Mask       = s32SignMask - 1;
    int s32UnsignMask = 0;

    if (in_unsign == 1)
    {
        s32UnsignMask = 1 << (in_bit - 1);
        if (out > s32UnsignMask)
            out = s32UnsignMask - out;
    }
    if (out < 0)
        out = (out & s32Mask) + s32SignMask;
    return out;
}

int HAL_VIF_SetAfFilterAttrConfig(volatile reg_af0_common *pAf0Addr, volatile reg_af1_common *pAf1Addr,
                                  VifAfFilterAttr_t *paf_filter_attr)
{
    if (!paf_filter_attr)
        return -1;

    pAf0Addr->reg_high_iir_b0 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_a0, 1, 10, 10);
    pAf0Addr->reg_high_iir_b1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_a1, 1, 11, 11);
    pAf0Addr->reg_high_iir_b2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_a2, 1, 10, 10);
    pAf0Addr->reg_high_iir_a1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_b1, 1, 14, 14);
    pAf0Addr->reg_high_iir_a2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_b2, 1, 14, 14);

    pAf0Addr->reg_high_1st_low_clip  = paf_filter_attr->iir1_1st_low_clip;
    pAf0Addr->reg_high_1st_high_clip = paf_filter_attr->iir1_1st_high_clip;
    pAf0Addr->reg_high_2nd_low_clip  = paf_filter_attr->iir1_2nd_low_clip;
    pAf0Addr->reg_high_2nd_high_clip = paf_filter_attr->iir1_2nd_high_clip;

    pAf0Addr->reg_low_iir_b0 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_a0, 1, 10, 10);
    pAf0Addr->reg_low_iir_b1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_a1, 1, 11, 11);
    pAf0Addr->reg_low_iir_b2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_a2, 1, 10, 10);
    pAf0Addr->reg_low_iir_a1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_b1, 1, 14, 14);
    pAf0Addr->reg_low_iir_a2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_b2, 1, 14, 14);

    pAf0Addr->reg_low_1st_low_clip  = paf_filter_attr->iir2_1st_low_clip;
    pAf0Addr->reg_low_1st_high_clip = paf_filter_attr->iir2_1st_high_clip;
    pAf0Addr->reg_low_2nd_low_clip  = paf_filter_attr->iir2_2nd_low_clip;
    pAf0Addr->reg_low_2nd_high_clip = paf_filter_attr->iir2_2nd_high_clip;

    pAf1Addr->reg_af_iire1_en = paf_filter_attr->iir1_e1_en;
    pAf1Addr->reg_af_iire1_b0 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_e1_a0, 1, 10, 10);
    pAf1Addr->reg_af_iire1_b1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_e1_a1, 1, 11, 11);
    pAf1Addr->reg_af_iire1_b2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_e1_a2, 1, 10, 10);
    pAf1Addr->reg_af_iire1_a1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_e1_b1, 1, 14, 14);
    pAf1Addr->reg_af_iire1_a2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_e1_b2, 1, 14, 14);

    pAf1Addr->reg_af_iire2_en = paf_filter_attr->iir1_e2_en;
    pAf1Addr->reg_af_iire2_b0 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_e2_a0, 1, 10, 10);
    pAf1Addr->reg_af_iire2_b1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_e2_a1, 1, 11, 11);
    pAf1Addr->reg_af_iire2_b2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_e2_a2, 1, 10, 10);
    pAf1Addr->reg_af_iire2_a1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_e2_b1, 1, 14, 14);
    pAf1Addr->reg_af_iire2_a2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir1_e2_b2, 1, 14, 14);

    pAf1Addr->reg_af_iire3_en = paf_filter_attr->iir2_e1_en;
    pAf1Addr->reg_af_iire3_b0 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_e1_a0, 1, 10, 10);
    pAf1Addr->reg_af_iire3_b1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_e1_a1, 1, 11, 11);
    pAf1Addr->reg_af_iire3_b2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_e1_a2, 1, 10, 10);
    pAf1Addr->reg_af_iire3_a1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_e1_b1, 1, 14, 14);
    pAf1Addr->reg_af_iire3_a2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_e1_b2, 1, 14, 14);

    pAf1Addr->reg_af_iire4_en = paf_filter_attr->iir2_e2_en;
    pAf1Addr->reg_af_iire4_b0 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_e2_a0, 1, 10, 10);
    pAf1Addr->reg_af_iire4_b1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_e2_a1, 1, 11, 11);
    pAf1Addr->reg_af_iire4_b2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_e2_a2, 1, 10, 10);
    pAf1Addr->reg_af_iire4_a1 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_e2_b1, 1, 14, 14);
    pAf1Addr->reg_af_iire4_a2 = _HAL_VIF_IntToTwosComplement(paf_filter_attr->iir2_e2_b2, 1, 14, 14);
    return 0;
}

int HAL_VIF_SetAfFilterSqConfig(volatile reg_af0_common *pAf0Addr, volatile reg_af1_common *pAf1Addr,
                                VifAfFilterSq_t *paf_filtersq)
{
    if (!paf_filtersq)
        return -1;

    pAf0Addr->reg_sobel_ysat_en        = VIF_STA_LIMIT(paf_filtersq->bSobelYSatEn, 1);
    pAf0Addr->reg_sobel_ythreshold     = VIF_STA_LIMIT(paf_filtersq->u16SobelYThd, 0x3FF);
    pAf0Addr->reg_iirh_square_acc_en   = VIF_STA_LIMIT(paf_filtersq->bIIRSquareAccEn, 1);
    pAf0Addr->reg_iirl_square_acc_en   = VIF_STA_LIMIT(paf_filtersq->bIIRSquareAccEn, 1);
    pAf0Addr->reg_sobelh_square_acc_en = VIF_STA_LIMIT(paf_filtersq->bSobelSquareAccEn, 1);
    pAf0Addr->reg_sobelv_square_acc_en = VIF_STA_LIMIT(paf_filtersq->bSobelSquareAccEn, 1);
    pAf0Addr->reg_high_iir_threshold   = VIF_STA_LIMIT(paf_filtersq->u16IIR1Thd, 0x3FF);
    pAf0Addr->reg_low_iir_threshold    = VIF_STA_LIMIT(paf_filtersq->u16IIR2Thd, 0x3FF);
    pAf0Addr->reg_sobelh_threshold     = VIF_STA_LIMIT(paf_filtersq->u16SobelHThd, 0x3FF);
    pAf0Addr->reg_sobelv_threshold     = VIF_STA_LIMIT(paf_filtersq->u16SobelVThd, 0x3FF);

    pAf0Addr->reg_af_tblh_sft0  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[0], 0xF);
    pAf0Addr->reg_af_tblh_sft1  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[1], 0xF);
    pAf0Addr->reg_af_tblh_sft2  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[2], 0xF);
    pAf0Addr->reg_af_tblh_sft3  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[3], 0xF);
    pAf0Addr->reg_af_tblh_sft4  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[4], 0xF);
    pAf0Addr->reg_af_tblh_sft5  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[5], 0xF);
    pAf0Addr->reg_af_tblh_sft6  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[6], 0xF);
    pAf0Addr->reg_af_tblh_sft7  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[7], 0xF);
    pAf0Addr->reg_af_tblh_sft8  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[8], 0xF);
    pAf0Addr->reg_af_tblh_sft9  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[9], 0xF);
    pAf0Addr->reg_af_tblh_sft10 = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[10], 0xF);
    pAf0Addr->reg_af_tblh_sft11 = VIF_STA_LIMIT(paf_filtersq->u8AFTbl1X[11], 0xF);

    pAf0Addr->reg_af_tblh_filter0  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[0], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter1  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[1], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter2  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[2], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter3  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[3], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter4  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[4], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter5  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[5], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter6  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[6], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter7  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[7], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter8  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[8], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter9  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[9], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter10 = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[10], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter11 = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[11], 0x1FFF);
    pAf0Addr->reg_af_tblh_filter12 = VIF_STA_LIMIT(paf_filtersq->u16AFTbl1Y[12], 0x1FFF);

    pAf1Addr->reg_af_tbll_sft0  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[0], 0xF);
    pAf1Addr->reg_af_tbll_sft1  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[1], 0xF);
    pAf1Addr->reg_af_tbll_sft2  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[2], 0xF);
    pAf1Addr->reg_af_tbll_sft3  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[3], 0xF);
    pAf1Addr->reg_af_tbll_sft4  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[4], 0xF);
    pAf1Addr->reg_af_tbll_sft5  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[5], 0xF);
    pAf1Addr->reg_af_tbll_sft6  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[6], 0xF);
    pAf1Addr->reg_af_tbll_sft7  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[7], 0xF);
    pAf1Addr->reg_af_tbll_sft8  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[8], 0xF);
    pAf1Addr->reg_af_tbll_sft9  = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[9], 0xF);
    pAf1Addr->reg_af_tbll_sft10 = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[10], 0xF);
    pAf1Addr->reg_af_tbll_sft11 = VIF_STA_LIMIT(paf_filtersq->u8AFTbl2X[11], 0xF);

    pAf1Addr->reg_af_tbll_filter0  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[0], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter1  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[1], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter2  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[2], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter3  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[3], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter4  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[4], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter5  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[5], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter6  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[6], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter7  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[7], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter8  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[8], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter9  = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[9], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter10 = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[10], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter11 = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[11], 0x1FFF);
    pAf1Addr->reg_af_tbll_filter12 = VIF_STA_LIMIT(paf_filtersq->u16AFTbl2Y[12], 0x1FFF);
    return 0;
}

int HAL_VIF_SetAfBnrConfig(volatile reg_af0_common *pAf0Addr, VifAfBnr_t *pAfBNR)
{
    volatile reg_isp_vif_sta *vifSta = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_STA);
    u8  log14to10X[35] = {
        8, 8, 8, 8, 10, 11, 12, 13, 13, 13, 9, 9, 11, 11, 9, 9, 9, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 8, 9, 9, 9};
    u16 log14to10Y[36] = {
        0, 72, 135, 183, 222, 340, 501, 722, 1023, 300, 601, 618,
        655, 764, 839, 854, 869, 882, 895, 908, 919, 930, 941, 951,
        961, 971, 980, 988, 997, 1005, 1013, 1020, 1023, 7, 14, 21};

    if (!pAfBNR)
        return -1;

    pAf0Addr->reg_af_bnr_en        = pAfBNR->bnr_en;
    pAf0Addr->reg_af_nr_filter_str = pAfBNR->filter_str;

    vifSta->reg_log_en    = pAfBNR->bnr_en;
    vifSta->reg_log_adj_0 = 4;
    vifSta->reg_log_adj_1 = 16;
    vifSta->reg_log_adj_2 = 64;

    vifSta->reg_log_s_0  = log14to10X[0];
    vifSta->reg_log_s_1  = log14to10X[1];
    vifSta->reg_log_s_2  = log14to10X[2];
    vifSta->reg_log_s_3  = log14to10X[3];
    vifSta->reg_log_s_4  = log14to10X[4];
    vifSta->reg_log_s_5  = log14to10X[5];
    vifSta->reg_log_s_6  = log14to10X[6];
    vifSta->reg_log_s_7  = log14to10X[7];
    vifSta->reg_log_s_8  = log14to10X[8];
    vifSta->reg_log_s_9  = log14to10X[9];
    vifSta->reg_log_s_10 = log14to10X[10];
    vifSta->reg_log_s_11 = log14to10X[11];
    vifSta->reg_log_s_12 = log14to10X[12];
    vifSta->reg_log_s_13 = log14to10X[13];
    vifSta->reg_log_s_14 = log14to10X[14];
    vifSta->reg_log_s_15 = log14to10X[15];
    vifSta->reg_log_s_16 = log14to10X[16];
    vifSta->reg_log_s_17 = log14to10X[17];
    vifSta->reg_log_s_18 = log14to10X[18];
    vifSta->reg_log_s_19 = log14to10X[19];
    vifSta->reg_log_s_20 = log14to10X[20];
    vifSta->reg_log_s_21 = log14to10X[21];
    vifSta->reg_log_s_22 = log14to10X[22];
    vifSta->reg_log_s_23 = log14to10X[23];
    vifSta->reg_log_s_24 = log14to10X[24];
    vifSta->reg_log_s_25 = log14to10X[25];
    vifSta->reg_log_s_26 = log14to10X[26];
    vifSta->reg_log_s_27 = log14to10X[27];
    vifSta->reg_log_s_28 = log14to10X[28];
    vifSta->reg_log_s_29 = log14to10X[29];
    vifSta->reg_log_s_30 = log14to10X[30];
    vifSta->reg_log_s_31 = log14to10X[31];
    vifSta->reg_log_s_32 = log14to10X[32];
    vifSta->reg_log_s_33 = log14to10X[33];
    vifSta->reg_log_s_34 = log14to10X[34];

    vifSta->reg_log_out_0  = log14to10Y[0];
    vifSta->reg_log_out_1  = log14to10Y[1];
    vifSta->reg_log_out_2  = log14to10Y[2];
    vifSta->reg_log_out_3  = log14to10Y[3];
    vifSta->reg_log_out_4  = log14to10Y[4];
    vifSta->reg_log_out_5  = log14to10Y[5];
    vifSta->reg_log_out_6  = log14to10Y[6];
    vifSta->reg_log_out_7  = log14to10Y[7];
    vifSta->reg_log_out_8  = log14to10Y[8];
    vifSta->reg_log_out_9  = log14to10Y[9];
    vifSta->reg_log_out_10 = log14to10Y[10];
    vifSta->reg_log_out_11 = log14to10Y[11];
    vifSta->reg_log_out_12 = log14to10Y[12];
    vifSta->reg_log_out_13 = log14to10Y[13];
    vifSta->reg_log_out_14 = log14to10Y[14];
    vifSta->reg_log_out_15 = log14to10Y[15];
    vifSta->reg_log_out_16 = log14to10Y[16];
    vifSta->reg_log_out_17 = log14to10Y[17];
    vifSta->reg_log_out_18 = log14to10Y[18];
    vifSta->reg_log_out_19 = log14to10Y[19];
    vifSta->reg_log_out_20 = log14to10Y[20];
    vifSta->reg_log_out_21 = log14to10Y[21];
    vifSta->reg_log_out_22 = log14to10Y[22];
    vifSta->reg_log_out_23 = log14to10Y[23];
    vifSta->reg_log_out_24 = log14to10Y[24];
    vifSta->reg_log_out_25 = log14to10Y[25];
    vifSta->reg_log_out_26 = log14to10Y[26];
    vifSta->reg_log_out_27 = log14to10Y[27];
    vifSta->reg_log_out_28 = log14to10Y[28];
    vifSta->reg_log_out_29 = log14to10Y[29];
    vifSta->reg_log_out_30 = log14to10Y[30];
    vifSta->reg_log_out_31 = log14to10Y[31];
    vifSta->reg_log_out_32 = log14to10Y[32];
    vifSta->reg_log_out_33 = log14to10Y[33];
    vifSta->reg_log_out_34 = log14to10Y[34];
    vifSta->reg_log_out_35 = log14to10Y[35];
    return 0;
}

int HAL_VIF_SetAfYParamConfig(volatile reg_af0_common *pAf0Addr, VifAfYParam_t *pAfYParam)
{
    if (!pAfYParam)
        return -1;

    pAf0Addr->reg_af_kr_value  = pAfYParam->r;
    pAf0Addr->reg_af_kgr_value = pAfYParam->g;
    pAf0Addr->reg_af_kgb_value = pAfYParam->g;
    pAf0Addr->reg_af_kb_value  = pAfYParam->b;
    return 0;
}

int HAL_VIF_SetAfPreFilterConfig(volatile reg_af1_common *pAf1Addr, VifAfPreFilter_t *pAfPreFilter)
{
    if (!pAfPreFilter)
        return -1;

    pAf1Addr->reg_af_pfh_en   = pAfPreFilter->iir1_en;
    pAf1Addr->reg_af_pfh_cor  = pAfPreFilter->iir1_cor;
    pAf1Addr->reg_af_pfh_hor  = pAfPreFilter->iir1_hor;
    pAf1Addr->reg_af_pfh_vert = pAfPreFilter->iir1_vert;
    pAf1Addr->reg_af_pfh_cent = pAfPreFilter->iir1_cent;
    pAf1Addr->reg_af_pfh_s    = pAfPreFilter->iir1_div;
    pAf1Addr->reg_af_pfl_en   = pAfPreFilter->iir2_en;
    pAf1Addr->reg_af_pfl_cor  = pAfPreFilter->iir2_cor;
    pAf1Addr->reg_af_pfl_hor  = pAfPreFilter->iir2_hor;
    pAf1Addr->reg_af_pfl_vert = pAfPreFilter->iir2_vert;
    pAf1Addr->reg_af_pfl_cent = pAfPreFilter->iir2_cent;
    pAf1Addr->reg_af_pfl_s    = pAfPreFilter->iir2_div;
    return 0;
}

int HAL_VIF_SetAfFirFilterConfig(volatile reg_af0_common *pAf0Addr, VifAfFirFilter_t *pAfFirFilter)
{
    u8 sft;
    u8 b0, b1, b2;

    if (!pAfFirFilter)
        return -1;

    if (pAfFirFilter->fir_b0 == 0 && pAfFirFilter->fir_b1 == 0 && pAfFirFilter->fir_b2 == 0)
    {
        CamOsMemcpy(pAfFirFilter, &g_vifAfFirFilterInit, sizeof(VifAfFirFilter_t));
    }
    b0 = pAfFirFilter->fir_b0 >= 32 ? 0 : pAfFirFilter->fir_b0;
    b1 = pAfFirFilter->fir_b1 >= 32 ? 0 : pAfFirFilter->fir_b1;
    b2 = pAfFirFilter->fir_b2 >= 32 ? 0 : pAfFirFilter->fir_b2;

    pAf0Addr->reg_af_fir_b0 = pAfFirFilter->fir_b0;
    pAf0Addr->reg_af_fir_b1 = pAfFirFilter->fir_b1;
    pAf0Addr->reg_af_fir_b2 = pAfFirFilter->fir_b2;
    for (sft = 0; VIF_STA_AT_LEAST(VIF_STA_AT_LEAST(b0, b1), b2) > (1 << sft); sft++)
        ;
    pAf0Addr->reg_af_fir_shift = sft;
    return 0;
}

int HAL_VIF_SetAfYMapConfig(volatile reg_af1_common *pAf1Addr, VifAfYMap_t *pAfYMap)
{
    u8  ymapX[35] = {
        3, 3, 1, 1, 2, 3, 4, 5, 5, 5, 5, 5, 7, 7, 5, 5, 5, 5,
        5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 4, 5, 5, 5};
    u16 ymapY[36] = {
        0, 33, 64, 71, 78, 93, 119, 169, 252, 322, 381, 434,
        480, 626, 735, 758, 780, 801, 820, 839, 857, 875, 892, 908,
        923, 938, 952, 966, 980, 993, 1005, 1018, 0, 11, 23, 36};

    if (!pAfYMap)
        return -1;

    CamOsMemcpy(pAfYMap->ymap_x, ymapX, sizeof(ymapX));
    CamOsMemcpy(pAfYMap->ymap_y, ymapY, sizeof(ymapY));

    pAf1Addr->reg_af_ymap_en     = pAfYMap->ymap_en;
    pAf1Addr->reg_af_ymap_filter = pAfYMap->ymap_filter_source;
    pAf1Addr->reg_af_ymap_lum    = pAfYMap->luma_source;
    pAf1Addr->reg_log_en         = pAfYMap->ymap_en;
    pAf1Addr->reg_log_adj_0      = 4;
    pAf1Addr->reg_log_adj_1      = 16;
    pAf1Addr->reg_log_adj_2      = 64;

    pAf1Addr->reg_log_s_0  = pAfYMap->ymap_x[0];
    pAf1Addr->reg_log_s_1  = pAfYMap->ymap_x[1];
    pAf1Addr->reg_log_s_2  = pAfYMap->ymap_x[2];
    pAf1Addr->reg_log_s_3  = pAfYMap->ymap_x[3];
    pAf1Addr->reg_log_s_4  = pAfYMap->ymap_x[4];
    pAf1Addr->reg_log_s_5  = pAfYMap->ymap_x[5];
    pAf1Addr->reg_log_s_6  = pAfYMap->ymap_x[6];
    pAf1Addr->reg_log_s_7  = pAfYMap->ymap_x[7];
    pAf1Addr->reg_log_s_8  = pAfYMap->ymap_x[8];
    pAf1Addr->reg_log_s_9  = pAfYMap->ymap_x[9];
    pAf1Addr->reg_log_s_10 = pAfYMap->ymap_x[10];
    pAf1Addr->reg_log_s_11 = pAfYMap->ymap_x[11];
    pAf1Addr->reg_log_s_12 = pAfYMap->ymap_x[12];
    pAf1Addr->reg_log_s_13 = pAfYMap->ymap_x[13];
    pAf1Addr->reg_log_s_14 = pAfYMap->ymap_x[14];
    pAf1Addr->reg_log_s_15 = pAfYMap->ymap_x[15];
    pAf1Addr->reg_log_s_16 = pAfYMap->ymap_x[16];
    pAf1Addr->reg_log_s_17 = pAfYMap->ymap_x[17];
    pAf1Addr->reg_log_s_18 = pAfYMap->ymap_x[18];
    pAf1Addr->reg_log_s_19 = pAfYMap->ymap_x[19];
    pAf1Addr->reg_log_s_20 = pAfYMap->ymap_x[20];
    pAf1Addr->reg_log_s_21 = pAfYMap->ymap_x[21];
    pAf1Addr->reg_log_s_22 = pAfYMap->ymap_x[22];
    pAf1Addr->reg_log_s_23 = pAfYMap->ymap_x[23];
    pAf1Addr->reg_log_s_24 = pAfYMap->ymap_x[24];
    pAf1Addr->reg_log_s_25 = pAfYMap->ymap_x[25];
    pAf1Addr->reg_log_s_26 = pAfYMap->ymap_x[26];
    pAf1Addr->reg_log_s_27 = pAfYMap->ymap_x[27];
    pAf1Addr->reg_log_s_28 = pAfYMap->ymap_x[28];
    pAf1Addr->reg_log_s_29 = pAfYMap->ymap_x[29];
    pAf1Addr->reg_log_s_30 = pAfYMap->ymap_x[30];
    pAf1Addr->reg_log_s_31 = pAfYMap->ymap_x[31];
    pAf1Addr->reg_log_s_32 = pAfYMap->ymap_x[32];
    pAf1Addr->reg_log_s_33 = pAfYMap->ymap_x[33];
    pAf1Addr->reg_log_s_34 = pAfYMap->ymap_x[34];

    pAf1Addr->reg_log_out_0  = pAfYMap->ymap_y[0];
    pAf1Addr->reg_log_out_1  = pAfYMap->ymap_y[1];
    pAf1Addr->reg_log_out_2  = pAfYMap->ymap_y[2];
    pAf1Addr->reg_log_out_3  = pAfYMap->ymap_y[3];
    pAf1Addr->reg_log_out_4  = pAfYMap->ymap_y[4];
    pAf1Addr->reg_log_out_5  = pAfYMap->ymap_y[5];
    pAf1Addr->reg_log_out_6  = pAfYMap->ymap_y[6];
    pAf1Addr->reg_log_out_7  = pAfYMap->ymap_y[7];
    pAf1Addr->reg_log_out_8  = pAfYMap->ymap_y[8];
    pAf1Addr->reg_log_out_9  = pAfYMap->ymap_y[9];
    pAf1Addr->reg_log_out_10 = pAfYMap->ymap_y[10];
    pAf1Addr->reg_log_out_11 = pAfYMap->ymap_y[11];
    pAf1Addr->reg_log_out_12 = pAfYMap->ymap_y[12];
    pAf1Addr->reg_log_out_13 = pAfYMap->ymap_y[13];
    pAf1Addr->reg_log_out_14 = pAfYMap->ymap_y[14];
    pAf1Addr->reg_log_out_15 = pAfYMap->ymap_y[15];
    pAf1Addr->reg_log_out_16 = pAfYMap->ymap_y[16];
    pAf1Addr->reg_log_out_17 = pAfYMap->ymap_y[17];
    pAf1Addr->reg_log_out_18 = pAfYMap->ymap_y[18];
    pAf1Addr->reg_log_out_19 = pAfYMap->ymap_y[19];
    pAf1Addr->reg_log_out_20 = pAfYMap->ymap_y[20];
    pAf1Addr->reg_log_out_21 = pAfYMap->ymap_y[21];
    pAf1Addr->reg_log_out_22 = pAfYMap->ymap_y[22];
    pAf1Addr->reg_log_out_23 = pAfYMap->ymap_y[23];
    pAf1Addr->reg_log_out_24 = pAfYMap->ymap_y[24];
    pAf1Addr->reg_log_out_25 = pAfYMap->ymap_y[25];
    pAf1Addr->reg_log_out_26 = pAfYMap->ymap_y[26];
    pAf1Addr->reg_log_out_27 = pAfYMap->ymap_y[27];
    pAf1Addr->reg_log_out_28 = pAfYMap->ymap_y[28];
    pAf1Addr->reg_log_out_29 = pAfYMap->ymap_y[29];
    pAf1Addr->reg_log_out_30 = pAfYMap->ymap_y[30];
    pAf1Addr->reg_log_out_31 = pAfYMap->ymap_y[31];
    pAf1Addr->reg_log_out_32 = pAfYMap->ymap_y[32];
    pAf1Addr->reg_log_out_33 = pAfYMap->ymap_y[33];
    pAf1Addr->reg_log_out_34 = pAfYMap->ymap_y[34];
    pAf1Addr->reg_log_out_35 = pAfYMap->ymap_y[35];
    return 0;
}

int HAL_VIF_SetAfLdgConfig(volatile reg_af1_common *pAf1Addr, VifAfLdg_t *pData)
{
    if (!pData)
        return -1;

    pAf1Addr->reg_af_ih_gain_en = pData->iir1_en;
    pAf1Addr->reg_af_il_gain_en = pData->iir2_en;
    pAf1Addr->reg_af_fh_gain_en = pData->fir1_en;
    pAf1Addr->reg_af_fl_gain_en = pData->fir2_en;

    pAf1Addr->reg_af_ildg_x0 = pData->iir_curve_x[0];
    pAf1Addr->reg_af_ildg_x1 = pData->iir_curve_x[1];
    pAf1Addr->reg_af_ildg_x2 = pData->iir_curve_x[2];
    pAf1Addr->reg_af_ildg_x3 = pData->iir_curve_x[3];
    pAf1Addr->reg_af_ildg_x4 = pData->iir_curve_x[4];
    pAf1Addr->reg_af_ildg_x5 = pData->iir_curve_x[5];
    pAf1Addr->reg_af_ildg_y0 = pData->iir_curve_y[0];
    pAf1Addr->reg_af_ildg_y1 = pData->iir_curve_y[1];
    pAf1Addr->reg_af_ildg_y2 = pData->iir_curve_y[2];
    pAf1Addr->reg_af_ildg_y3 = pData->iir_curve_y[3];
    pAf1Addr->reg_af_ildg_y4 = pData->iir_curve_y[4];
    pAf1Addr->reg_af_ildg_y5 = pData->iir_curve_y[5];
    pAf1Addr->reg_af_fldg_x0 = pData->fir_curve_x[0];
    pAf1Addr->reg_af_fldg_x1 = pData->fir_curve_x[1];
    pAf1Addr->reg_af_fldg_x2 = pData->fir_curve_x[2];
    pAf1Addr->reg_af_fldg_x3 = pData->fir_curve_x[3];
    pAf1Addr->reg_af_fldg_x4 = pData->fir_curve_x[4];
    pAf1Addr->reg_af_fldg_x5 = pData->fir_curve_x[5];
    pAf1Addr->reg_af_fldg_y0 = pData->fir_curve_y[0];
    pAf1Addr->reg_af_fldg_y1 = pData->fir_curve_y[1];
    pAf1Addr->reg_af_fldg_y2 = pData->fir_curve_y[2];
    pAf1Addr->reg_af_fldg_y3 = pData->fir_curve_y[3];
    pAf1Addr->reg_af_fldg_y4 = pData->fir_curve_y[4];
    pAf1Addr->reg_af_fldg_y5 = pData->fir_curve_y[5];

    pAf1Addr->reg_af_ildg_slope0 = VIF_STA_LDG_SLOPE(pData->iir_curve_x, pData->iir_curve_y, 0);
    pAf1Addr->reg_af_ildg_slope1 = VIF_STA_LDG_SLOPE(pData->iir_curve_x, pData->iir_curve_y, 1);
    pAf1Addr->reg_af_ildg_slope2 = VIF_STA_LDG_SLOPE(pData->iir_curve_x, pData->iir_curve_y, 2);
    pAf1Addr->reg_af_ildg_slope3 = VIF_STA_LDG_SLOPE(pData->iir_curve_x, pData->iir_curve_y, 3);
    pAf1Addr->reg_af_ildg_slope4 = VIF_STA_LDG_SLOPE(pData->iir_curve_x, pData->iir_curve_y, 4);
    pAf1Addr->reg_af_fldg_slope0 = VIF_STA_LDG_SLOPE(pData->fir_curve_x, pData->fir_curve_y, 0);
    pAf1Addr->reg_af_fldg_slope1 = VIF_STA_LDG_SLOPE(pData->fir_curve_x, pData->fir_curve_y, 1);
    pAf1Addr->reg_af_fldg_slope2 = VIF_STA_LDG_SLOPE(pData->fir_curve_x, pData->fir_curve_y, 2);
    pAf1Addr->reg_af_fldg_slope3 = VIF_STA_LDG_SLOPE(pData->fir_curve_x, pData->fir_curve_y, 3);
    pAf1Addr->reg_af_fldg_slope4 = VIF_STA_LDG_SLOPE(pData->fir_curve_x, pData->fir_curve_y, 4);
    return 0;
}

int HAL_VIF_SetAfPeakModeConfig(volatile reg_af1_common *pAf1Addr, VifAfPeakMode_t *pAfPeakMode)
{
    if (!pAfPeakMode)
        return -1;

    pAf1Addr->reg_af_peak_modeh_en  = pAfPeakMode->iir1_en;
    pAf1Addr->reg_af_peak_model_en  = pAfPeakMode->iir2_en;
    pAf1Addr->reg_af_peak_subsample = pAfPeakMode->subsample;
    pAf1Addr->reg_af_peak_overlap   = pAfPeakMode->overlap;
    return 0;
}

int HAL_VIF_SetAfGModeConfig(volatile reg_af0_common *pAf0Addr, VifAfGMode_t *pAfGMode)
{
    if (!pAfGMode)
        return -1;

    pAf0Addr->reg_afgmode_en = pAfGMode->gmode_en;
    return 0;
}

int HAL_VIF_SetAfWin(volatile reg_af0_common *pAf0Addr, VIF_Cus3aAfWin_t *pWin, VIF_WindowRect_t *pRect, u8 afSource,
                     u8 gmode_en)
{
    u8                  id = 0;
    u32                 startX;
    u32                 startY;
    u32                 endX;
    u32                 endY;
    volatile u32 *      pstBaseAddrTmp;
    VIF_Cus3aAfSubWin_t afSubWin;

    pstBaseAddrTmp = (volatile u32 *)pAf0Addr + 14;
    for (id = 0; id < VIF_STA_AF_WIN_NUM; id++)
    {
        startX = pWin->afSubWin[id].startX * pRect->w / VIF_STA_AF_WIN_RATIO;
        endX   = pWin->afSubWin[id].endX * pRect->w / VIF_STA_AF_WIN_RATIO;
        startY = pWin->afSubWin[id].startY * pRect->h / VIF_STA_AF_WIN_RATIO;
        endY   = pWin->afSubWin[id].endY * pRect->h / VIF_STA_AF_WIN_RATIO;

        if (endX >= pRect->w)
            endX = pRect->w - 2;
        if (endY >= pRect->h)
            endY = pRect->h - 2;

        if (gmode_en == 1)
        {
            afSubWin.startX = startX;
            afSubWin.endX   = endX - 1;
            afSubWin.endX   = VIF_STA_AT_LEAST(afSubWin.endX, 1);
            afSubWin.startY = startY;
            afSubWin.endY   = endY - 1;
            afSubWin.endY   = VIF_STA_AT_LEAST(afSubWin.endY, 1);
        }
        else
        {
            afSubWin.startX = startX / 4 * 2;
            afSubWin.endX   = endX / 4 * 2 - 1;
            afSubWin.endX   = VIF_STA_AT_LEAST(afSubWin.endX, 1);
            afSubWin.startY = startY;
            afSubWin.endY   = endY - 2;
            afSubWin.endY   = VIF_STA_AT_LEAST(afSubWin.endY, 1);
        }
        if (afSubWin.startX > afSubWin.endX || afSubWin.startY > afSubWin.endY)
        {
            VIF_DRV_ERR("af win param err(%d,%d,%d,%d)\n", afSubWin.startX, afSubWin.endX, afSubWin.startY,
                        afSubWin.endY);
            return -1;
        }
        pstBaseAddrTmp[id * 4 + 0] = afSubWin.startX & 0xFFF;
        pstBaseAddrTmp[id * 4 + 1] = afSubWin.endX & 0xFFF;
        pstBaseAddrTmp[id * 4 + 2] = afSubWin.startY & 0xFFF;
        pstBaseAddrTmp[id * 4 + 3] = afSubWin.endY & 0xFFF;
    }
    return 0;
}

int HAL_VIF_SetAfRoiMode(volatile reg_af0_common *pAf0Addr, HAL_VIF_AF_ROI_MODE_e u16AfRoiMode, u16 u16VerticalBlockNum)
{
    if (u16VerticalBlockNum < 1)
    {
        VIF_DRV_ERR("[%s] line:0x%d error.\n", __FUNCTION__, 885);
    }
    switch (u16AfRoiMode)
    {
        case E_VIF_AF_ROI_MODE_NORMAL:
            pAf0Addr->reg_af_roi_mode     = 0;
            pAf0Addr->reg_af_blk_num_v_m1 = 0;
            break;
        case E_VIF_AF_ROI_MODE_MATRIX:
            pAf0Addr->reg_af_roi_mode     = 1;
            pAf0Addr->reg_af_blk_num_v_m1 = VIF_STA_LIMIT(u16VerticalBlockNum - 1, 15);
            break;
        default:
            break;
    }
    return 0;
}

int HAL_VIF_SetIspAfStatsEn(volatile reg_af0_common *pAf0Addr, volatile reg_af1_common *pAf1Addr, u8 bAfEnable)
{
    pAf0Addr->reg_high_image_pipe_en = bAfEnable;
    pAf0Addr->reg_low_image_pipe_en  = bAfEnable;
    pAf0Addr->reg_luma_image_pipe_en = bAfEnable;
    pAf0Addr->reg_sobelv_en          = bAfEnable;
    pAf0Addr->reg_sobelh_en          = bAfEnable;
    pAf0Addr->reg_sobel_ysat_en      = bAfEnable;

    pAf0Addr->reg_luma_low_clip        = 0;
    pAf0Addr->reg_luma_high_clip       = 1023;
    pAf0Addr->reg_sobelv_1st_low_clip  = 0;
    pAf0Addr->reg_sobelv_1st_high_clip = 1023;
    pAf0Addr->reg_sobelv_2nd_low_clip  = 0;
    pAf0Addr->reg_sobelv_2nd_high_clip = 1023;
    pAf0Addr->reg_sobelh_1st_low_clip  = 0;
    pAf0Addr->reg_sobelh_1st_high_clip = 1023;
    pAf0Addr->reg_sobelh_2nd_low_clip  = 0;
    pAf0Addr->reg_sobelh_2nd_high_clip = 1023;

    pAf1Addr->reg_af_eroded      = 15;
    pAf1Addr->reg_af_fldg_mode   = 0;
    pAf1Addr->reg_af_lddl_x0     = 0;
    pAf1Addr->reg_af_lddl_x1     = 716;
    pAf1Addr->reg_af_lddl_x2     = 1023;
    pAf1Addr->reg_af_lddl_x3     = 1023;
    pAf1Addr->reg_af_lddl_x4     = 1023;
    pAf1Addr->reg_af_lddl_y0     = 0;
    pAf1Addr->reg_af_lddl_y1     = 0;
    pAf1Addr->reg_af_lddl_y2     = 220;
    pAf1Addr->reg_af_lddl_y3     = 220;
    pAf1Addr->reg_af_lddl_y4     = 220;
    pAf1Addr->reg_af_lddl_slope0 = 0;
    pAf1Addr->reg_af_lddl_slope1 = 180;
    pAf1Addr->reg_af_lddl_slope2 = 0;
    pAf1Addr->reg_af_lddl_slope3 = 0;

    pAf1Addr->reg_af_ydecay_s0 = 4;
    pAf1Addr->reg_af_ydecay_s1 = 4;
    pAf1Addr->reg_af_ydecay_s2 = 4;
    pAf1Addr->reg_af_ydecay_s3 = 4;
    pAf1Addr->reg_af_ydecay_s4 = 4;
    pAf1Addr->reg_af_ydecay_s5 = 7;
    pAf1Addr->reg_af_ydecay_s6 = 7;
    pAf1Addr->reg_af_ydecay_s7 = 7;
    pAf1Addr->reg_af_ydecay_v0 = 255;
    pAf1Addr->reg_af_ydecay_v1 = 250;
    pAf1Addr->reg_af_ydecay_v2 = 240;
    pAf1Addr->reg_af_ydecay_v3 = 220;
    pAf1Addr->reg_af_ydecay_v4 = 128;
    pAf1Addr->reg_af_ydecay_v5 = 128;
    pAf1Addr->reg_af_ydecay_v6 = 0;
    pAf1Addr->reg_af_ydecay_v7 = 0;
    pAf1Addr->reg_af_ydecay_v8 = 0;
    return 0;
}

int HAL_VIF_SetIspAfSrc(volatile reg_af0_common *pAf0Addr, u8 src)
{
    volatile reg_isp_sta *ispSta = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_STA);

    ispSta->reg_isp_sta_af_gated_clk_en = 0;
    pAf0Addr->reg_isp_af_in_mode        = src;
    ispSta->reg_isp_sta_af_gated_clk_en = 1;
    return 0;
}

int HAL_VIF_StaPipeSetForLinear(u32 pipe_id)
{
    volatile reg_isp_vif_ai0 *ai0Bank = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    switch (pipe_id)
    {
        case 1:
        case VIF_STA_PIPE_P3:
            ai0Bank->reg_p1h_sta_af_en        = 1;
            ai0Bank->reg_p1h_rawstore_iq_mode = 1;
            break;
        case 2:
        case VIF_STA_PIPE_P7:
            ai0Bank->reg_p2h_sta_af_en        = 1;
            ai0Bank->reg_p2h_rawstore_iq_mode = 1;
            break;
        default:
            VIF_DRV_ERR("wrong pipe id:%d", pipe_id);
            break;
    }
    return 0;
}

int HAL_VIF_StaPipeSetForHdr(u32 pipe_id)
{
    volatile reg_isp_vif_ai0 *ai0Bank = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    switch (pipe_id)
    {
        case 1:
        case VIF_STA_PIPE_P3:
            ai0Bank->reg_p1h_sta_af_en        = 1;
            ai0Bank->reg_p1h_rawstore_iq_mode = 1;
            break;
        case 2:
        case VIF_STA_PIPE_P7:
            ai0Bank->reg_p2h_sta_af_en        = 1;
            ai0Bank->reg_p2h_rawstore_iq_mode = 1;
            break;
        default:
            VIF_DRV_ERR("wrong pipe id:%d", pipe_id);
            break;
    }
    return 0;
}

int HAL_VIF_StaPipeSetForDefault(u32 pipe_id)
{
    volatile reg_isp_vif_ai0 *ai0Bank = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    switch (pipe_id)
    {
        case 1:
        case VIF_STA_PIPE_P3:
            ai0Bank->reg_p1h_sta_af_en        = 0;
            ai0Bank->reg_p1h_rawstore_iq_mode = 0;
            break;
        case 2:
        case VIF_STA_PIPE_P7:
            ai0Bank->reg_p2h_sta_af_en        = 0;
            ai0Bank->reg_p2h_rawstore_iq_mode = 0;
            break;
        default:
            break;
    }
    return 0;
}

void HAL_VIF_SetStaWdmaClkEn(u8 en)
{
    volatile reg_isp_xvr *ispXvr = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_XVR);

    ispXvr->reg_isp_vif_sta_dma_clk_en = en;
}

void HAL_VIF_SetIspStaBaseCfg(void)
{
    volatile reg_isp_sta *ispSta = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_STA);

    ispSta->reg_isp_statis_seg_vif_en   = 1;
    ispSta->reg_isp_statis_seg_vifp3_en = 1;
    ispSta->reg_isp_statis_seg1_p0_en   = 1;
    ispSta->reg_isp_statis_seg1_p1_en   = 1;
    ispSta->reg_isp_statis_seg2_en      = 1;
}

void HAL_VIF_SetStaResetP3(ISP_VIF_STA_TYPE_SEL sta_type)
{
    volatile reg_isp_mcm *ispMcm = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_MCM);
    volatile reg_isp_sta *ispSta = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_STA);

    ispMcm->reg_mcm_ctrl_isp_sta = VIF_STA_MCM_OFF;
    switch (sta_type)
    {
        case E_ISP_VIF_STA_TYPE_AE:
            ispSta->reg_isp_sta_ae_sw_rstz = 0;
            ispSta->reg_isp_sta_ae_sw_rstz = 1;
            break;
        case E_ISP_VIF_STA_TYPE_AF:
            ispSta->reg_isp_sta_af_sw_rstz = 0;
            ispSta->reg_isp_sta_af_sw_rstz = 1;
            break;
        default:
            break;
    }
    ispMcm->reg_mcm_ctrl_isp_sta = VIF_STA_MCM_ON;
}

void HAL_VIF_SetStaResetP7(ISP_VIF_STA_TYPE_SEL sta_type)
{
    volatile reg_isp_mcm *ispMcm = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_MCM);
    volatile reg_isp_vif_sta *vifSta = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_STA);

    ispMcm->reg_mcm_ctrl_isp_vif_sta = VIF_STA_MCM_OFF;
    switch (sta_type)
    {
        case E_ISP_VIF_STA_TYPE_AE:
            vifSta->reg_isp_vif_ae_sw_rstz = 0;
            vifSta->reg_isp_vif_ae_sw_rstz = 1;
            break;
        case E_ISP_VIF_STA_TYPE_AF:
            vifSta->reg_isp_vif_af_sw_rstz = 0;
            vifSta->reg_isp_vif_af_sw_rstz = 1;
            break;
        default:
            break;
    }
    ispMcm->reg_mcm_ctrl_isp_vif_sta = VIF_STA_MCM_ON;
}

void HAL_VIF_SetStaDisable(u8 wdmaid)
{
    u8                       p3StaEn = 0, p7StaEn = 0;
    volatile reg_af0_common *pstAf0Addr = NULL;
    volatile reg_af1_common *pstAf1Addr = NULL;
    volatile reg_isp_sta *   ispSta = HAL_VIF_GetHandle(E_VIF_HANDLE_ISP_STA);
    volatile reg_isp_vif_sta *vifSta = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_STA);
    u8                       staPipeId = 0;

    if (wdmaid == 1 && (ispSta->reg_isp_ae_in_mode == VIF_STA_SRC_VIF_P3 || ispSta->reg_isp_ae_in_mode == VIF_STA_SRC_VIF_P7))
    {
        staPipeId = VIF_STA_PIPE_P3;
        p3StaEn   = 1;
    }
    else if (wdmaid == 2 && (vifSta->reg_isp_ae_in_mode == VIF_STA_SRC_VIF_P3 || vifSta->reg_isp_ae_in_mode == VIF_STA_SRC_VIF_P7))
    {
        staPipeId = VIF_STA_PIPE_P7;
        p7StaEn   = 1;
    }
    else
    {
        return;
    }

    if (p3StaEn)
        HAL_VIF_SetAeWinEnP3(0);
    else if (p7StaEn)
        HAL_VIF_SetAeWinEnP7(0);

    if (HAL_VIF_GetStaBaseAddr(staPipeId, &pstAf0Addr, &pstAf1Addr) != 0)
    {
        VIF_DRV_ERR(KERN_DEBUG "%s %d No more STA:%d bank!\n", __func__, 1191, staPipeId);
        return;
    }
    pstAf0Addr->reg_high_image_pipe_en = 0;
    pstAf0Addr->reg_low_image_pipe_en  = 0;
    pstAf0Addr->reg_luma_image_pipe_en = 0;
    pstAf0Addr->reg_sobelv_en          = 0;
    pstAf0Addr->reg_sobelh_en          = 0;
    pstAf0Addr->reg_sobel_ysat_en      = 0;

    if (p3StaEn)
    {
        HAL_VIF_SetStaResetP3(E_ISP_VIF_STA_TYPE_AE);
        HAL_VIF_SetStaResetP3(E_ISP_VIF_STA_TYPE_AF);
    }
    else if (p7StaEn)
    {
        HAL_VIF_SetStaResetP7(E_ISP_VIF_STA_TYPE_AE);
        HAL_VIF_SetStaResetP7(E_ISP_VIF_STA_TYPE_AF);
    }
}
