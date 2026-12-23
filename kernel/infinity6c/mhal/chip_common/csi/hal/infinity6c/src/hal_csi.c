#include "cam_os_wrapper.h"
#include "../../../drv/pub/drv_csi.h"
#include "../inc/infinity6c_reg_csi2_mac_2lane.h"
#include "../inc/infinity6c_reg_csi2_mac_4lane.h"
#include "../inc/infinity6c_reg_dphy_ana_2lane.h"
#include "../inc/infinity6c_reg_dphy_ana_4lane.h"
#include "../inc/infinity6c_reg_dphy_dig_2lane.h"
#include "../inc/infinity6c_reg_dphy_dig_4lane.h"
#include "../inc/infinity6c_reg_CLKGEN.h"
#include "../inc/infinity6c_reg_csi2_mipi0.h"
#include "../pub/hal_csi.h"

volatile MIPIGroup_t *g_ptMipiAtop[1];
volatile CSImac_t *g_ptMac2Lane[1];
volatile DPHYAna_t *g_ptAna2Lane[1];
volatile DPHYdig_t *g_ptDig2Lane[1];
volatile void *g_ptClkGen[1];
volatile CSImac4Lane_t *g_ptMac4Lane[1];
volatile DPHYAna4Lane_t *g_ptAna4Lane[1];
volatile DPHYdig4Lane_t *g_ptDig4Lane[1];
volatile u16 *g_ptOtp[1];
volatile void *g_ptChipTop;
volatile u32 g_u32MipiMode;
u32 g_au32CsiBanks[6] = {0x153c, 0x153d, 0x153e, 0x1538, 0x153a, 0x153b};
u32 g_au32CsiAtopBanks[1] = {0x153f};
u32 g_au32CsiClkGenBanks[1] = {0x1038};
u32 g_au32OtpBanks[1] = {0x101f};
u32 g_au32CsiAnaLaneSelect[3][9] = {
    {2, 1, 0, 3, 4, 0, 0, 0, 0},
    {2, 1, 0, 0, 0, 0, 0, 0, 0},
    {2, 1, 0, 0, 0, 0, 0, 0, 0}
};
u32 g_au32CsiAnaLanePnSwap[3][9] = {
    {1, 1, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 0, 0, 0, 0, 0, 0}
};

void HalCsiMacDataLaneEnable(u32 id, CsiDataLane_e csi_data_lane, CsiOnOff_e csi_on_off);
void HalCsiMacYuv4228bitOutMode(u32 id, CsiYuv4228BitOutMode_e csi_yuv422_8bit_out_mode);
void HalCsiMacVirtualChannelHsyncMode(u32 id, CsiVirtualChannel_e csi_vc, CsiVirtualChannelHsyncMode_e csi_vc_ch_hsync_mode);
void HalCsiMacCkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);
void HalCsiMacCkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);
void HalCsiMacCkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);
void HalCsiMacDtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2);
void HalCsiMacDontCareDt(u32 id, CsiOnOff_e csi_on_off);
void HalCsiMacHDRType(u32 id, CsiHdrMode_e csi_hdr_mode, CsiOnOff_e csi_on_off);
u32 HalCsiMacGetRptIntStatus(u32 id);
void HalCsiMacMaskRptInt(u32 id, u32 mask);
void HalCsiMacClearRptInt(u32 id, u32 clear);
u32 HalCsiMacRptIntMaskGet(u32 id);
u32 HalCsiMacRptIntMaskSet(u32 id, u16 mask);
u32 HalCsiMacGetErrorIntStatus(u32 id);
void HalCsiMacMaskErrorInt(u32 id, u32 mask);
u32 HalCsiMacErrIntMaskGet(u32 id);
void HalCsiMacErrIntMaskSet(u32 id, u32 mask);
void HalCsiMacForceErrorInt(u32 id, u32 clear);
void HalCsiMacClearErrorInt(u32 id, u32 clear);
inline void HalCsiMacGetRecvSize(u32 id, u32 *pPixCnt, u32 *pLineCnt);
void HalCsiAnaHsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx);
void HalCsiAnaLpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3);
void HalCsiAnaSoftwareReset(u32 id, CsiOnOff_e csi_on_off);
void HalCsiAnaDynGatingClkNsEnable(u32 id, CsiOnOff_e csi_on_off);
void HalCsiAnaPowerDownLptxVreg(u32 id, u32 csi_pd_lptx_vreg);
void HalCsiAnaPdHsMode(u32 id, CsiOnOff_e csi_on_off);
void HalCsiAnaPdWholeDphyAnalog(u32 id, CsiOnOff_e csi_on_off);
void HalCsiAnaSetLpRxEnable(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_lprx_en, CsiOnOff_e csi_sw_lprx_en);
void HalCsiAnaSetHsTxPolarity(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_ds_pol);
void HalCsiAnaTestModeEnable(u32 id, u8 uEnable);
void HalCsiAnaSetLaneSelect(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CsiOnOff_e csi_ch_hs_ml_swap);
void HalCsiDigSetLaneSelect(u32 id, CsiDataLane_e ch, u32 sel);
void HalCsiAnaSetHsRxData(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_sw_hsrx_en, CsiOnOff_e csi_en_sw_hsrx_en);
void HalCsiAnaSkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns);
void HalCsiDigSoftwareReset(u32 id, CsiOnOff_e csi_sw_rstz);
inline void HalCsiDigEnableDataChannelDeskew(u32 id, CsiOnOff_e csi_en_data_ch, u32 num_lane);
void HalClkGenSelectMacLptxFreq(u32 id, u32 freq, u32 gate, u32 inv);
void HalClkGenSelectMacFreq(u32 id, u32 freq, u32 gate, u32 inv);
void HalClkGenSelectNsFreq(u32 id, u32 freq, u32 gate, u32 inv);
void HalCsiMac4LaneDataLaneEnable(u32 id, CsiDataLane_e csi_data_lane, CsiOnOff_e csi_on_off);
void HalCsiMac4LaneYuv4228bitOutMode(u32 id, CsiYuv4228BitOutMode_e csi_yuv422_8bit_out_mode);
void HalCsiMac4LaneVirtualChannelHsyncMode(u32 id, CsiVirtualChannel_e csi_vc, CsiVirtualChannelHsyncMode_e csi_vc_ch_hsync_mode);
void HalCsiMac4LaneCkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);
void HalCsiMac4LaneCkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);
void HalCsiMac4LaneCkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv);
void HalCsiMac4LaneDtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2);
void HalCsiMac4LaneDontCareDt(u32 id, CsiOnOff_e csi_on_off);
void HalCsiMac4LaneHDRType(u32 id, CsiHdrMode_e csi_hdr_mode, CsiOnOff_e csi_on_off);
u32 HalCsiMac4LaneGetRptIntStatus(u32 id);
void HalCsiMac4LaneMaskRptInt(u32 id, u32 mask);
void HalCsiMac4LaneClearRptInt(u32 id, u32 clear);
u32 HalCsiMac4LaneRptIntMaskGet(u32 id);
u32 HalCsiMac4LaneRptIntMaskSet(u32 id, u16 mask);
u32 HalCsiMac4LaneGetErrorIntStatus(u32 id);
void HalCsiMac4LaneMaskErrorInt(u32 id, u32 mask);
void HalCsiMac4LaneErrIntMaskSet(u32 id, u32 mask);
u32 HalCsiMac4LaneErrIntMaskGet(u32 id);
void HalCsiMac4LaneForceErrorInt(u32 id, u32 clear);
void HalCsiMac4LaneClearErrorInt(u32 id, u32 clear);
void HalCsiMac4LaneGetRecvSize(u32 id, u32 *pPixCnt, u32 *pLineCnt);
void HalCsiAna4LaneHsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx);
void HalCsiAna4LaneLpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3);
void HalCsiAna4LaneSoftwareReset(u32 id, CsiOnOff_e csi_on_off);
void HalCsiAna4LaneDynGatingClkNsEnable(u32 id, CsiOnOff_e csi_on_off);
void HalCsiAna4LanePowerDownLptxVreg(u32 id, u32 csi_pd_lptx_vreg);
void HalCsiAna4LanePdHsMode(u32 id, CsiOnOff_e csi_on_off);
void HalCsiAna4LanePdWholeDphyAnalog(u32 id, CsiOnOff_e csi_on_off);
void HalCsiAna4LaneSetLpRxEnable(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_lprx_en, CsiOnOff_e csi_sw_lprx_en);
void HalCsiAna4LaneSetHsRxData(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_hsrx_en, CsiOnOff_e csi_sw_hsrx_en);
void HalCsiAna4LaneSetHsTxPolarity(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_ds_pol);
void HalCsiAna4LaneTestModeEnable(u32 id, u8 uEnable);
void HalCsiAna4LaneSetLaneSelect(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CsiOnOff_e csi_ch_hs_ml_swap);
void HalCsiDig4LaneSetLaneSelect(u32 id, CsiDataLane_e ch, u32 sel);
void HalCsiAna4LaneSkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns);
void HalCsiDig4LaneSoftwareReset(u32 id, CsiOnOff_e csi_sw_rstz);
void HalCsiDig4LaneEnableDataChannelDeskew(u32 id, CsiOnOff_e csi_en_data_ch, u32 num_lane);
void HalCsiSetLaneNum(u32 nSNRPadID, u8 nLaneNum);
inline u8 HalCsiGetLaneNum(u32 nSNRPadID);
s32 HalCsiConvertCsiClk(u32 nClk, u32 *eClk);
void HalCsiMipiRx22Sel(u32 id, u8 nNum);
static inline void _HalCsiAtopRxInit(u32 id, u8 nNumLane);
inline void HalCsiAtop4LaneRxInit(u32 id, u8 nNumLane);
void HalCsiAtopRxInit(u32 id, u8 nNumLane);
inline void HalCsiRegInit(u32 id);
void HalCsiRegUninit(u32 id);
s32 HalCsiDummy(void);
u32 HalCSISetAnaLaneSwap(u32 usmipi_pad, u32 lane_num, unsigned char *swap);
u32 HalCSISetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect);

u8 g_au8CsiLaneSupportNum[3];

void HalCsiMacDataLaneEnable(u32 id, CsiDataLane_e csi_data_lane, CsiOnOff_e csi_on_off)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];
    u32 u32CsiHalDataLane;

    switch (csi_data_lane)
    {
    case E_CSI_DATA_LANE_1:
        u32CsiHalDataLane = 0x2;
        break;
    case E_CSI_DATA_LANE_2:
        u32CsiHalDataLane = 0x4;
        break;
    case E_CSI_DATA_LANE_3:
        u32CsiHalDataLane = 0x8;
        break;
    case E_CSI_DATA_LANE_0:
    default:
        u32CsiHalDataLane = 0x1;
        break;
    }

    if (csi_on_off == E_CSI_DISABLE)
        pstCsiHandle->reg_lane_en &= ~u32CsiHalDataLane;
    else
        pstCsiHandle->reg_lane_en |= u32CsiHalDataLane;
}

void HalCsiMacYuv4228bitOutMode(u32 id, CsiYuv4228BitOutMode_e csi_yuv422_8bit_out_mode)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_uy_vy_sel = csi_yuv422_8bit_out_mode;
}

void HalCsiMacVirtualChannelHsyncMode(u32 id, CsiVirtualChannel_e csi_vc, CsiVirtualChannelHsyncMode_e csi_vc_ch_hsync_mode)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    switch (csi_vc)
    {
    case E_CSI_VIRTUAL_CHANNEL_0:
        pstCsiHandle->reg_vc0_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case E_CSI_VIRTUAL_CHANNEL_1:
        pstCsiHandle->reg_vc1_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case E_CSI_VIRTUAL_CHANNEL_2:
        pstCsiHandle->reg_vc2_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case E_CSI_VIRTUAL_CHANNEL_3:
        pstCsiHandle->reg_vc3_hs_mode = csi_vc_ch_hsync_mode;
        break;
    default:
        break;
    }
}

void HalCsiMacCkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_ckg_csi_mac = ((csi_mac_div & 0xF) << 2) | ((csi_mac_inv & 0x1) << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMacCkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_ckg_csi_mac_lptx = ((csi_mac_div & 0x7) << 2) | ((csi_mac_inv & 0x1) << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMacCkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_ckg_ns = ((csi_mac_div & 0x7) << 2) | ((csi_mac_inv & 0x1) << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMacDtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_dt_en = csi_dt_en;
    pstCsiHandle->reg_dt_en_1 = csi_dt_en_1;
    pstCsiHandle->reg_dt_en_2 = csi_dt_en_2;

    if (csi_dt_en & 0x4)
        pstCsiHandle->reg_embedded_en;
}

void HalCsiMacDontCareDt(u32 id, CsiOnOff_e csi_on_off)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_dont_care_dt = csi_on_off;
}

void HalCsiMacHDRType(u32 id, CsiHdrMode_e csi_hdr_mode, CsiOnOff_e csi_on_off)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    switch (csi_hdr_mode)
    {
    case E_CSI_HDR_MODE_SONY_290_326:
        pstCsiHandle->reg_sony_hdr = csi_on_off;
        if (csi_on_off)
        {
            pstCsiHandle->reg_lef_num = 1;
            pstCsiHandle->reg_sef0_num = 2;
        }
        else
        {
            pstCsiHandle->reg_lef_num = 0;
            pstCsiHandle->reg_sef0_num = 0;
        }
        break;
    case E_CSI_HDR_MODE_EMBEDDED_RAW8:
        pstCsiHandle->reg_raw8_ed = csi_on_off;
        pstCsiHandle->reg_lef_num = 0;
        pstCsiHandle->reg_sef0_num = 0;
        break;
    case E_CSI_HDR_MODE_EMBEDDED_RAW10:
        pstCsiHandle->reg_raw10_ed = csi_on_off;
        pstCsiHandle->reg_lef_num = 0;
        pstCsiHandle->reg_sef0_num = 0;
        break;
    case E_CSI_HDR_MODE_EMBEDDED_RAW12:
        pstCsiHandle->reg_raw12_ed = csi_on_off;
        pstCsiHandle->reg_lef_num = 0;
        pstCsiHandle->reg_sef0_num = 0;
        break;
    case E_CSI_HDR_MODE_EMBEDDED_RAW16:
        pstCsiHandle->reg_8to16_mode = csi_on_off;
        pstCsiHandle->reg_lef_num = 0;
        pstCsiHandle->reg_sef0_num = 0;
        break;
    default:
        break;
    }
}

u32 HalCsiMacGetRptIntStatus(u32 id)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    return pstCsiHandle->reg_mac_rpt_int_src;
}

void HalCsiMacMaskRptInt(u32 id, u32 mask)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_mac_rpt_int_mask |= mask;
}

void HalCsiMacClearRptInt(u32 id, u32 clear)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_mac_rpt_int_clr |= clear;
    pstCsiHandle->reg_mac_rpt_int_clr = 0;
    pstCsiHandle->reg_mac_rpt_int_mask &= ~clear;
}

u32 HalCsiMacRptIntMaskGet(u32 id)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    return pstCsiHandle->reg_mac_rpt_int_mask;
}

u32 HalCsiMacRptIntMaskSet(u32 id, u16 mask)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    return pstCsiHandle->reg_mac_rpt_int_mask = mask;
}

u32 HalCsiMacGetErrorIntStatus(u32 id)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    return pstCsiHandle->reg_mac_err_int_src;
}

void HalCsiMacMaskErrorInt(u32 id, u32 mask)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_mac_err_int_mask |= mask;
}

u32 HalCsiMacErrIntMaskGet(u32 id)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    return pstCsiHandle->reg_mac_err_int_mask;
}

void HalCsiMacErrIntMaskSet(u32 id, u32 mask)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_mac_err_int_mask = mask;
}

void HalCsiMacForceErrorInt(u32 id, u32 clear)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_mac_err_int_force |= clear;
}

void HalCsiMacClearErrorInt(u32 id, u32 clear)
{
    volatile CSImac_t *pstCsiHandle = g_ptMac2Lane[id];

    pstCsiHandle->reg_mac_err_int_clr |= (u16)clear;
    pstCsiHandle->reg_mac_err_int_clr = 0;
    pstCsiHandle->reg_mac_err_int_mask &= ~(u16)clear;
}

inline void HalCsiMacGetRecvSize(u32 id, u32 *pPixCnt, u32 *pLineCnt)
{
}

void HalCsiAnaHsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    pstCsiAnaHandle->reg_ckg_rx_hs_short = csi_ckg_rx_hs_short;
    pstCsiAnaHandle->reg_ckg_rx_hs_nor = csi_ckg_rx_hs_nor;
    pstCsiAnaHandle->reg_ckg_bist_tx = csi_ckg_bist_tx;
}

void HalCsiAnaLpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    pstCsiAnaHandle->reg_ckg_rx_lp_clk = csi_ckg_rx_lp_clk << 2;
    pstCsiAnaHandle->reg_ckg_rx_lp_d0 = csi_ckg_rx_lp_d0 << 2;
    pstCsiAnaHandle->reg_ckg_rx_lp_d1 = csi_ckg_rx_lp_d1 << 2;
}

void HalCsiAnaSoftwareReset(u32 id, CsiOnOff_e csi_on_off)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    pstCsiAnaHandle->reg_sw_rstz = csi_on_off;
}

void HalCsiAnaDynGatingClkNsEnable(u32 id, CsiOnOff_e csi_on_off)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    pstCsiAnaHandle->reg_en_gate_clk_ns = csi_on_off;
}

void HalCsiAnaPowerDownLptxVreg(u32 id, u32 csi_pd_lptx_vreg)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    pstCsiAnaHandle->reg_pd_ldo = csi_pd_lptx_vreg;
}

void HalCsiAnaPdHsMode(u32 id, CsiOnOff_e csi_on_off)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    pstCsiAnaHandle->reg_pd_ib_dphy = csi_on_off;
}

void HalCsiAnaPdWholeDphyAnalog(u32 id, CsiOnOff_e csi_on_off)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    pstCsiAnaHandle->reg_pd_dphy = csi_on_off;
}

void HalCsiAnaSetLpRxEnable(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_lprx_en, CsiOnOff_e csi_sw_lprx_en)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    switch (csi_data_ch)
    {
    case E_CSI_CHANNEL_0:
        pstCsiAnaHandle->reg_sw_lprx_en0 = csi_lprx_en;
        pstCsiAnaHandle->reg_en_sw_lprx_en0 = csi_sw_lprx_en;
        break;
    case E_CSI_CHANNEL_1:
        pstCsiAnaHandle->reg_sw_lprx_en1 = csi_lprx_en;
        pstCsiAnaHandle->reg_en_sw_lprx_en1 = csi_sw_lprx_en;
        break;
    case E_CSI_CHANNEL_2:
        pstCsiAnaHandle->reg_sw_lprx_en2 = csi_lprx_en;
        pstCsiAnaHandle->reg_en_sw_lprx_en2 = csi_sw_lprx_en;
        break;
    default:
        break;
    }
}

void HalCsiAnaSetHsTxPolarity(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_ds_pol)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    switch (csi_data_ch)
    {
    case E_CSI_CHANNEL_0:
        pstCsiAnaHandle->reg_ds_pol_ch0 = csi_ds_pol;
        break;
    case E_CSI_CHANNEL_1:
        pstCsiAnaHandle->reg_ds_pol_ch1 = csi_ds_pol;
        break;
    case E_CSI_CHANNEL_2:
        pstCsiAnaHandle->reg_ds_pol_ch2 = csi_ds_pol;
        break;
    default:
        break;
    }
}

void HalCsiAnaTestModeEnable(u32 id, u8 uEnable)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    if (uEnable)
        pstCsiAnaHandle->reg_dummy0 = 0x4000;
    else
        pstCsiAnaHandle->reg_dummy0 = 0x0;
}

void HalCsiAnaSetLaneSelect(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CsiOnOff_e csi_ch_hs_ml_swap)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    switch (csi_data_ch)
    {
    case E_CSI_CHANNEL_0:
        pstCsiAnaHandle->reg_en_sw_ch0_lanesel = csi_en_sw_ch_lanesel;
        pstCsiAnaHandle->reg_sw_ch0_lanesel = csi_sw_ch_lanesel;
        pstCsiAnaHandle->reg_ch0_dat_sel = csi_ch_dat_sel;
        pstCsiAnaHandle->reg_ch0_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    case E_CSI_CHANNEL_1:
        pstCsiAnaHandle->reg_en_sw_ch1_lanesel = csi_en_sw_ch_lanesel;
        pstCsiAnaHandle->reg_sw_ch1_lanesel = csi_sw_ch_lanesel;
        pstCsiAnaHandle->reg_ch1_dat_sel = csi_ch_dat_sel;
        pstCsiAnaHandle->reg_ch1_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    case E_CSI_CHANNEL_2:
        pstCsiAnaHandle->reg_en_sw_ch2_lanesel = csi_en_sw_ch_lanesel;
        pstCsiAnaHandle->reg_sw_ch2_lanesel = csi_sw_ch_lanesel;
        pstCsiAnaHandle->reg_ch2_dat_sel = csi_ch_dat_sel;
        pstCsiAnaHandle->reg_ch2_hs_ml_swap = csi_ch_hs_ml_swap;
        break;
    default:
        break;
    }
}

void HalCsiDigSetLaneSelect(u32 id, CsiDataLane_e ch, u32 sel)
{
}

void HalCsiAnaSetHsRxData(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_sw_hsrx_en, CsiOnOff_e csi_en_sw_hsrx_en)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    switch (csi_data_ch)
    {
    case E_CSI_CHANNEL_0:
        pstCsiAnaHandle->reg_sw_hsrx_en_ch0 = csi_sw_hsrx_en;
        pstCsiAnaHandle->reg_en_sw_hsrx_en_ch0 = csi_en_sw_hsrx_en;
        break;
    case E_CSI_CHANNEL_1:
        pstCsiAnaHandle->reg_sw_hsrx_en_ch1 = csi_sw_hsrx_en;
        pstCsiAnaHandle->reg_en_sw_hsrx_en_ch1 = csi_en_sw_hsrx_en;
        break;
    case E_CSI_CHANNEL_2:
        pstCsiAnaHandle->reg_sw_hsrx_en_ch2 = csi_sw_hsrx_en;
        pstCsiAnaHandle->reg_en_sw_hsrx_en_ch2 = csi_en_sw_hsrx_en;
        break;
    default:
        break;
    }
}

void HalCsiAnaSkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns)
{
    volatile DPHYAna_t *pstCsiAnaHandle = g_ptAna2Lane[id];

    pstCsiAnaHandle->reg_csi_rx_clk_skip_ns = csi_rx_clk_skip_ns - 8;
    pstCsiAnaHandle->reg_csi_rx_data_skip_ns = csi_rx_data_skip_ns - 8;
}

void HalCsiDigSoftwareReset(u32 id, CsiOnOff_e csi_sw_rstz)
{
    volatile DPHYdig_t *pstCsiDigHandle = g_ptDig2Lane[id];

    pstCsiDigHandle->reg_sw_rstz = 0;
    pstCsiDigHandle->reg_sw_rstz = csi_sw_rstz;
}

inline void HalCsiDigEnableDataChannelDeskew(u32 id, CsiOnOff_e csi_en_data_ch, u32 num_lane)
{
}

void HalClkGenSelectMacLptxFreq(u32 id, u32 freq, u32 gate, u32 inv)
{
    volatile infinity6c_reg_CLKGEN *clkgen = (volatile infinity6c_reg_CLKGEN *)g_ptClkGen[0];
    u32 value = ((freq & 0x7) << 2) | ((inv & 0x1) << 1) | (gate & 0x1);

    switch (id)
    {
    case 0:
        clkgen->reg_ckg_csi0_mac_lptx_top_i = value;
        break;
    case 2:
        clkgen->reg_ckg_csi1_mac_lptx_top_i = value;
        break;
    default:
        break;
    }
}

void HalClkGenSelectMacFreq(u32 id, u32 freq, u32 gate, u32 inv)
{
    volatile infinity6c_reg_CLKGEN *clkgen = (volatile infinity6c_reg_CLKGEN *)g_ptClkGen[0];
    u32 value = ((freq & 0x7) << 2) | ((inv & 0x1) << 1) | (gate & 0x1);

    switch (id)
    {
    case 0:
        clkgen->reg_ckg_csi0_mac_top_i = value;
        break;
    case 2:
        clkgen->reg_ckg_csi1_mac_top_i = value;
        break;
    default:
        break;
    }
}

void HalClkGenSelectNsFreq(u32 id, u32 freq, u32 gate, u32 inv)
{
    volatile infinity6c_reg_CLKGEN *clkgen = (volatile infinity6c_reg_CLKGEN *)g_ptClkGen[0];
    u32 value = ((freq & 0x7) << 2) | ((inv & 0x1) << 1) | (gate & 0x1);

    switch (id)
    {
    case 0:
        clkgen->reg_ckg_csi0_ns_top_i = value;
        break;
    case 2:
        clkgen->reg_ckg_csi1_ns_top_i = value;
        break;
    default:
        break;
    }
}

void HalCsiMac4LaneDataLaneEnable(u32 id, CsiDataLane_e csi_data_lane, CsiOnOff_e csi_on_off)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];
    u32 u32CsiHalDataLane;

    if (id == 0)
    {
        switch (csi_data_lane)
        {
        case E_CSI_DATA_LANE_1:
            u32CsiHalDataLane = 0x2;
            break;
        case E_CSI_DATA_LANE_2:
            u32CsiHalDataLane = 0x4;
            break;
        case E_CSI_DATA_LANE_3:
            u32CsiHalDataLane = 0x8;
            break;
        case E_CSI_DATA_LANE_0:
        default:
            u32CsiHalDataLane = 0x1;
            break;
        }

        if (csi_on_off == E_CSI_DISABLE)
            pstCsiMac4laneHandle->reg_lane_en &= ~u32CsiHalDataLane;
        else
            pstCsiMac4laneHandle->reg_lane_en |= u32CsiHalDataLane;
    }
}

void HalCsiMac4LaneYuv4228bitOutMode(u32 id, CsiYuv4228BitOutMode_e csi_yuv422_8bit_out_mode)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        pstCsiMac4laneHandle->reg_uy_vy_sel = csi_yuv422_8bit_out_mode;
}

void HalCsiMac4LaneVirtualChannelHsyncMode(u32 id, CsiVirtualChannel_e csi_vc, CsiVirtualChannelHsyncMode_e csi_vc_ch_hsync_mode)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
    {
        switch (csi_vc)
        {
        case E_CSI_VIRTUAL_CHANNEL_0:
            pstCsiMac4laneHandle->reg_vc0_hs_mode = csi_vc_ch_hsync_mode;
            break;
        case E_CSI_VIRTUAL_CHANNEL_1:
            pstCsiMac4laneHandle->reg_vc1_hs_mode = csi_vc_ch_hsync_mode;
            break;
        case E_CSI_VIRTUAL_CHANNEL_2:
            pstCsiMac4laneHandle->reg_vc2_hs_mode = csi_vc_ch_hsync_mode;
            break;
        case E_CSI_VIRTUAL_CHANNEL_3:
            pstCsiMac4laneHandle->reg_vc3_hs_mode = csi_vc_ch_hsync_mode;
            break;
        default:
            break;
        }
    }
}

void HalCsiMac4LaneCkgMac(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        pstCsiMac4laneHandle->reg_ckg_csi_mac = ((csi_mac_div & 0xF) << 2) | ((csi_mac_inv & 0x1) << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac4LaneCkgMacLptx(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        pstCsiMac4laneHandle->reg_ckg_csi_mac_lptx = ((csi_mac_div & 0x7) << 2) | ((csi_mac_inv & 0x1) << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac4LaneCkgNs(u32 id, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        pstCsiMac4laneHandle->reg_ckg_ns = ((csi_mac_div & 0x7) << 2) | ((csi_mac_inv & 0x1) << 1) | (csi_mac_gate & 0x1);
}

void HalCsiMac4LaneDtEnable(u32 id, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
    {
        pstCsiMac4laneHandle->reg_dt_en = csi_dt_en;
        pstCsiMac4laneHandle->reg_dt_en_1 = csi_dt_en_1;
        pstCsiMac4laneHandle->reg_dt_en_2 = csi_dt_en_2;

        if (csi_dt_en & 0x4)
            pstCsiMac4laneHandle->reg_embedded_en;
    }
}

void HalCsiMac4LaneDontCareDt(u32 id, CsiOnOff_e csi_on_off)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        pstCsiMac4laneHandle->reg_dont_care_dt = csi_on_off;
}

void HalCsiMac4LaneHDRType(u32 id, CsiHdrMode_e csi_hdr_mode, CsiOnOff_e csi_on_off)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
    {
        switch (csi_hdr_mode)
        {
        case E_CSI_HDR_MODE_SONY_290_326:
            pstCsiMac4laneHandle->reg_sony_hdr = csi_on_off;
            if (csi_on_off)
            {
                pstCsiMac4laneHandle->reg_lef_num = 1;
                pstCsiMac4laneHandle->reg_sef0_num = 2;
            }
            else
            {
                pstCsiMac4laneHandle->reg_lef_num = 0;
                pstCsiMac4laneHandle->reg_sef0_num = 0;
            }
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW8:
            pstCsiMac4laneHandle->reg_raw8_ed = csi_on_off;
            pstCsiMac4laneHandle->reg_lef_num = 0;
            pstCsiMac4laneHandle->reg_sef0_num = 0;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW10:
            pstCsiMac4laneHandle->reg_raw10_ed = csi_on_off;
            pstCsiMac4laneHandle->reg_lef_num = 0;
            pstCsiMac4laneHandle->reg_sef0_num = 0;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW12:
            pstCsiMac4laneHandle->reg_raw12_ed = csi_on_off;
            pstCsiMac4laneHandle->reg_lef_num = 0;
            pstCsiMac4laneHandle->reg_sef0_num = 0;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW16:
            pstCsiMac4laneHandle->reg_8to16_mode = csi_on_off;
            pstCsiMac4laneHandle->reg_lef_num = 0;
            pstCsiMac4laneHandle->reg_sef0_num = 0;
            break;
        default:
            break;
        }
    }
}

u32 HalCsiMac4LaneGetRptIntStatus(u32 id)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        return pstCsiMac4laneHandle->reg_mac_rpt_int_src;

    return 0;
}

void HalCsiMac4LaneMaskRptInt(u32 id, u32 mask)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    pstCsiMac4laneHandle->reg_mac_rpt_int_mask |= mask;
}

void HalCsiMac4LaneClearRptInt(u32 id, u32 clear)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
    {
        pstCsiMac4laneHandle->reg_mac_rpt_int_clr |= clear;
        pstCsiMac4laneHandle->reg_mac_rpt_int_clr = 0;
        pstCsiMac4laneHandle->reg_mac_rpt_int_mask &= ~clear;
    }
}

u32 HalCsiMac4LaneRptIntMaskGet(u32 id)
{
    volatile CSImac4Lane_t *pstCsiHandle = g_ptMac4Lane[0];

    if (id == 0)
        return pstCsiHandle->reg_mac_rpt_int_mask;

    return 0;
}

u32 HalCsiMac4LaneRptIntMaskSet(u32 id, u16 mask)
{
    volatile CSImac4Lane_t *pstCsiHandle = g_ptMac4Lane[0];

    if (id == 0)
        return pstCsiHandle->reg_mac_rpt_int_mask = mask;

    return 0;
}

u32 HalCsiMac4LaneGetErrorIntStatus(u32 id)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        return pstCsiMac4laneHandle->reg_mac_err_int_src;

    return 0;
}

void HalCsiMac4LaneMaskErrorInt(u32 id, u32 mask)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        pstCsiMac4laneHandle->reg_mac_err_int_mask |= mask;
}

void HalCsiMac4LaneErrIntMaskSet(u32 id, u32 mask)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        pstCsiMac4laneHandle->reg_mac_err_int_mask = mask;
}

u32 HalCsiMac4LaneErrIntMaskGet(u32 id)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        return pstCsiMac4laneHandle->reg_mac_err_int_mask;

    return 0;
}

void HalCsiMac4LaneForceErrorInt(u32 id, u32 clear)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
        pstCsiMac4laneHandle->reg_mac_err_int_force |= clear;
}

void HalCsiMac4LaneClearErrorInt(u32 id, u32 clear)
{
    volatile CSImac4Lane_t *pstCsiMac4laneHandle = g_ptMac4Lane[0];

    if (id == 0)
    {
        pstCsiMac4laneHandle->reg_mac_err_int_clr |= (u16)clear;
        pstCsiMac4laneHandle->reg_mac_err_int_clr = 0;
        pstCsiMac4laneHandle->reg_mac_err_int_mask &= ~(u16)clear;
    }
}

void HalCsiMac4LaneGetRecvSize(u32 id, u32 *pPixCnt, u32 *pLineCnt)
{
}

void HalCsiAna4LaneHsRxTxAttribute(u32 id, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
    {
        pstCsiAna4laneHandle->reg_ckg_rx_hs_short = csi_ckg_rx_hs_short;
        pstCsiAna4laneHandle->reg_ckg_rx_hs_nor = csi_ckg_rx_hs_nor;
        pstCsiAna4laneHandle->reg_ckg_bist_tx = csi_ckg_bist_tx;
    }
}

void HalCsiAna4LaneLpAttribute(u32 id, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
    {
        if (csi_ckg_rx_lp_d0 == 5)
            csi_ckg_rx_lp_d0 = 4;
        if (csi_ckg_rx_lp_d1 == 5)
            csi_ckg_rx_lp_d1 = 4;
        if (csi_ckg_rx_lp_d2 == 5)
            csi_ckg_rx_lp_d2 = 4;
        if (csi_ckg_rx_lp_d3 == 5)
            csi_ckg_rx_lp_d3 = 4;

        pstCsiAna4laneHandle->reg_ckg_rx_lp_clk = csi_ckg_rx_lp_clk << 2;
        pstCsiAna4laneHandle->reg_ckg_rx_lp_d0 = csi_ckg_rx_lp_d0 << 2;
        pstCsiAna4laneHandle->reg_ckg_rx_lp_d1 = csi_ckg_rx_lp_d1 << 2;
        pstCsiAna4laneHandle->reg_ckg_rx_lp_d2 = csi_ckg_rx_lp_d2 << 2;
        pstCsiAna4laneHandle->reg_ckg_rx_lp_d3 = csi_ckg_rx_lp_d3 << 2;
    }
}

void HalCsiAna4LaneSoftwareReset(u32 id, CsiOnOff_e csi_on_off)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
        pstCsiAna4laneHandle->reg_sw_rstz = csi_on_off;
}

void HalCsiAna4LaneDynGatingClkNsEnable(u32 id, CsiOnOff_e csi_on_off)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
        pstCsiAna4laneHandle->reg_en_gate_clk_ns = csi_on_off;
}

void HalCsiAna4LanePowerDownLptxVreg(u32 id, u32 csi_pd_lptx_vreg)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
        pstCsiAna4laneHandle->reg_pd_ldo = csi_pd_lptx_vreg;
}

void HalCsiAna4LanePdHsMode(u32 id, CsiOnOff_e csi_on_off)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
        pstCsiAna4laneHandle->reg_pd_ib_dphy = csi_on_off;
}

void HalCsiAna4LanePdWholeDphyAnalog(u32 id, CsiOnOff_e csi_on_off)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
        pstCsiAna4laneHandle->reg_pd_dphy = csi_on_off;
}

void HalCsiAna4LaneSetLpRxEnable(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_lprx_en, CsiOnOff_e csi_sw_lprx_en)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
    {
        switch (csi_data_ch)
        {
        case E_CSI_CHANNEL_0:
        case E_CSI_CHANNEL_5:
            pstCsiAna4laneHandle->reg_sw_lprx_en0 = csi_lprx_en;
            pstCsiAna4laneHandle->reg_en_sw_lprx_en0 = csi_sw_lprx_en;
            break;
        case E_CSI_CHANNEL_1:
            pstCsiAna4laneHandle->reg_sw_lprx_en1 = csi_lprx_en;
            pstCsiAna4laneHandle->reg_en_sw_lprx_en1 = csi_sw_lprx_en;
            break;
        case E_CSI_CHANNEL_2:
            pstCsiAna4laneHandle->reg_sw_lprx_en2 = csi_lprx_en;
            pstCsiAna4laneHandle->reg_en_sw_lprx_en2 = csi_sw_lprx_en;
            break;
        case E_CSI_CHANNEL_3:
            pstCsiAna4laneHandle->reg_sw_lprx_en3 = csi_lprx_en;
            pstCsiAna4laneHandle->reg_en_sw_lprx_en3 = csi_sw_lprx_en;
            break;
        case E_CSI_CHANNEL_4:
            pstCsiAna4laneHandle->reg_sw_lprx_en4 = csi_lprx_en;
            pstCsiAna4laneHandle->reg_en_sw_lprx_en4 = csi_sw_lprx_en;
            break;
        default:
            break;
        }
    }
}

void HalCsiAna4LaneSetHsRxData(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_hsrx_en, CsiOnOff_e csi_sw_hsrx_en)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
    {
        switch (csi_data_ch)
        {
        case E_CSI_CHANNEL_0:
        case E_CSI_CHANNEL_5:
            pstCsiAna4laneHandle->reg_sw_hsrx_en_ch0 = csi_hsrx_en;
            pstCsiAna4laneHandle->reg_en_sw_hsrx_en_ch0 = csi_sw_hsrx_en;
            break;
        case E_CSI_CHANNEL_1:
            pstCsiAna4laneHandle->reg_sw_hsrx_en_ch1 = csi_hsrx_en;
            pstCsiAna4laneHandle->reg_en_sw_hsrx_en_ch1 = csi_sw_hsrx_en;
            break;
        case E_CSI_CHANNEL_2:
            pstCsiAna4laneHandle->reg_sw_hsrx_en_ch2 = csi_hsrx_en;
            pstCsiAna4laneHandle->reg_en_sw_hsrx_en_ch2 = csi_sw_hsrx_en;
            break;
        case E_CSI_CHANNEL_3:
            pstCsiAna4laneHandle->reg_sw_hsrx_en_ch3 = csi_hsrx_en;
            pstCsiAna4laneHandle->reg_en_sw_hsrx_en_ch3 = csi_sw_hsrx_en;
            break;
        case E_CSI_CHANNEL_4:
            pstCsiAna4laneHandle->reg_sw_hsrx_en_ch4 = csi_hsrx_en;
            pstCsiAna4laneHandle->reg_en_sw_hsrx_en_ch4 = csi_sw_hsrx_en;
            break;
        default:
            break;
        }
    }
}

void HalCsiAna4LaneSetHsTxPolarity(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_ds_pol)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
    {
        switch (csi_data_ch)
        {
        case E_CSI_CHANNEL_0:
        case E_CSI_CHANNEL_5:
            pstCsiAna4laneHandle->reg_ds_pol_ch0 = csi_ds_pol;
            break;
        case E_CSI_CHANNEL_1:
            pstCsiAna4laneHandle->reg_ds_pol_ch1 = csi_ds_pol;
            break;
        case E_CSI_CHANNEL_2:
            pstCsiAna4laneHandle->reg_ds_pol_ch2 = csi_ds_pol;
            break;
        case E_CSI_CHANNEL_3:
            pstCsiAna4laneHandle->reg_ds_pol_ch3 = csi_ds_pol;
            break;
        case E_CSI_CHANNEL_4:
            pstCsiAna4laneHandle->reg_ds_pol_ch4 = csi_ds_pol;
            break;
        default:
            break;
        }
    }
}

void HalCsiAna4LaneTestModeEnable(u32 id, u8 uEnable)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
    {
        if (uEnable)
            pstCsiAna4laneHandle->reg_dummy0 = 0x4000;
        else
            pstCsiAna4laneHandle->reg_dummy0 = 0x0;
    }
}

void HalCsiAna4LaneSetLaneSelect(u32 id, CsiChannel_e csi_data_ch, CsiOnOff_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CsiOnOff_e csi_ch_hs_ml_swap)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
    {
        if (csi_ch_dat_sel == 5)
        {
            csi_en_sw_ch_lanesel = E_CSI_ENABLE;
            csi_sw_ch_lanesel = 5;
            csi_ch_dat_sel = 4;
        }

        switch (csi_data_ch)
        {
        case E_CSI_CHANNEL_0:
        case E_CSI_CHANNEL_5:
            pstCsiAna4laneHandle->reg_en_sw_ch0_lanesel = csi_en_sw_ch_lanesel;
            pstCsiAna4laneHandle->reg_sw_ch0_lanesel = csi_sw_ch_lanesel;
            pstCsiAna4laneHandle->reg_ch0_dat_sel = csi_ch_dat_sel;
            pstCsiAna4laneHandle->reg_ch0_hs_ml_swap = csi_ch_hs_ml_swap;
            break;
        case E_CSI_CHANNEL_1:
            pstCsiAna4laneHandle->reg_en_sw_ch1_lanesel = csi_en_sw_ch_lanesel;
            pstCsiAna4laneHandle->reg_sw_ch1_lanesel = csi_sw_ch_lanesel;
            pstCsiAna4laneHandle->reg_ch1_dat_sel = csi_ch_dat_sel;
            pstCsiAna4laneHandle->reg_ch1_hs_ml_swap = csi_ch_hs_ml_swap;
            break;
        case E_CSI_CHANNEL_2:
            pstCsiAna4laneHandle->reg_en_sw_ch2_lanesel = csi_en_sw_ch_lanesel;
            pstCsiAna4laneHandle->reg_sw_ch2_lanesel = csi_sw_ch_lanesel;
            pstCsiAna4laneHandle->reg_ch2_dat_sel = csi_ch_dat_sel;
            pstCsiAna4laneHandle->reg_ch2_hs_ml_swap = csi_ch_hs_ml_swap;
            break;
        case E_CSI_CHANNEL_3:
            pstCsiAna4laneHandle->reg_en_sw_ch3_lanesel = csi_en_sw_ch_lanesel;
            pstCsiAna4laneHandle->reg_sw_ch3_lanesel = csi_sw_ch_lanesel;
            pstCsiAna4laneHandle->reg_ch3_dat_sel = csi_ch_dat_sel;
            pstCsiAna4laneHandle->reg_ch3_hs_ml_swap = csi_ch_hs_ml_swap;
            break;
        case E_CSI_CHANNEL_4:
            pstCsiAna4laneHandle->reg_en_sw_ch4_lanesel = csi_en_sw_ch_lanesel;
            pstCsiAna4laneHandle->reg_sw_ch4_lanesel = csi_sw_ch_lanesel;
            pstCsiAna4laneHandle->reg_ch4_dat_sel = csi_ch_dat_sel;
            pstCsiAna4laneHandle->reg_ch4_hs_ml_swap = csi_ch_hs_ml_swap;
            break;
        default:
            break;
        }
    }
}

void HalCsiDig4LaneSetLaneSelect(u32 id, CsiDataLane_e ch, u32 sel)
{
}

void HalCsiAna4LaneSkipHsInHSRXMode(u32 id, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns)
{
    volatile DPHYAna4Lane_t *pstCsiAna4laneHandle = g_ptAna4Lane[0];

    if (id == 0)
    {
        pstCsiAna4laneHandle->reg_csi_rx_clk_skip_ns = csi_rx_clk_skip_ns - 8;
        pstCsiAna4laneHandle->reg_csi_rx_data_skip_ns = csi_rx_data_skip_ns - 8;
    }
}

void HalCsiDig4LaneSoftwareReset(u32 id, CsiOnOff_e csi_sw_rstz)
{
    volatile DPHYdig4Lane_t *pstCsiDigHandle = g_ptDig4Lane[0];

    if (id == 0)
    {
        pstCsiDigHandle->reg_sw_rstz = 0;
        pstCsiDigHandle->reg_sw_rstz = csi_sw_rstz;
    }
}

void HalCsiDig4LaneEnableDataChannelDeskew(u32 id, CsiOnOff_e csi_en_data_ch, u32 num_lane)
{
    volatile DPHYdig4Lane_t *pstCsiDigHandle = g_ptDig4Lane[0];

    if (id == 0)
        pstCsiDigHandle->reg_en_deskew = csi_en_data_ch;
}

void HalCsiSetLaneNum(u32 nSNRPadID, u8 nLaneNum)
{
    if (nSNRPadID < 3)
        g_au8CsiLaneSupportNum[nSNRPadID] = nLaneNum;
}

inline u8 HalCsiGetLaneNum(u32 nSNRPadID)
{
    if (nSNRPadID < 3)
        return g_au8CsiLaneSupportNum[nSNRPadID];
    return 0;
}

s32 HalCsiConvertCsiClk(u32 nClk, u32 *eClk)
{
    s32 ret = 0;

    switch (nClk)
    {
    case 432000:
        *eClk = E_CSI_CLK_432M;
        break;
    case 384000:
        *eClk = E_CSI_CLK_384M;
        break;
    case 320000:
        *eClk = E_CSI_CLK_320M;
        break;
    case 288000:
        *eClk = E_CSI_CLK_288M;
        break;
    case 240000:
        *eClk = E_CSI_CLK_240M;
        break;
    case 216000:
        *eClk = E_CSI_CLK_216M;
        break;
    case 172000:
        *eClk = E_CSI_CLK_172M;
        break;
    case 144000:
        *eClk = E_CSI_CLK_144M;
        break;
    case 0:
        *eClk = E_CSI_CLK_DISABLE;
        break;
    default:
        *eClk = E_CSI_CLK_DISABLE;
        ret = -2;
        break;
    }

    return ret;
}

void HalCsiMipiRx22Sel(u32 id, u8 nNum)
{
    volatile MIPIGroup_t *pstCsiHandle = g_ptMipiAtop[id];

    pstCsiHandle->reg_mipi_rx_2_2_sel = nNum;
}

static inline void _HalCsiAtopRxInit(u32 id, u8 nNumLane)
{
    volatile MIPIGroup_t *atop = g_ptMipiAtop[0];
    u8 u8Sensor0LaneInfo;

    u8Sensor0LaneInfo = HalCsiGetLaneNum(id);

    if (u8Sensor0LaneInfo == 4)
    {
        atop->reg_dummy1 = 0;
        atop->reg_mipi_rx_2_2_sel = 0;
        atop->reg_pd_txldo = 0;
        atop->reg_sel_rxclk = 0;
    }
    else
    {
        atop->reg_dummy1 = 0;
        atop->reg_mipi_rx_2_2_sel = 1;
        atop->reg_pd_txldo = 0;
        atop->reg_sel_rxclk = 2;
    }
}

inline void HalCsiAtop4LaneRxInit(u32 id, u8 nNumLane)
{
    _HalCsiAtopRxInit(id, nNumLane);
}

void HalCsiAtopRxInit(u32 id, u8 nNumLane)
{
    _HalCsiAtopRxInit(id, nNumLane);
}

inline void HalCsiRegInit(u32 id)
{
}

void HalCsiRegUninit(u32 id)
{
}

s32 HalCsiDummy(void)
{
    return 0;
}

u32 HalCSISetAnaLaneSwap(u32 usmipi_pad, u32 lane_num, unsigned char *swap)
{
    int i;

    if (usmipi_pad < 3 && lane_num < 9)
    {
        for (i = 0; i <= lane_num; i++)
            g_au32CsiAnaLanePnSwap[usmipi_pad][i] = swap[i];
    }

    return 0;
}

u32 HalCSISetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect)
{
    int i;

    if (usmipi_pad < 3 && lane_num < 9)
    {
        for (i = 0; i <= lane_num; i++)
            g_au32CsiAnaLaneSelect[usmipi_pad][i] = laneselect[i];
    }

    return 0;
}
