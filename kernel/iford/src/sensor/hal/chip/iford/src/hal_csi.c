#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "../../../../drv/inc/csi/drv_csi.h"
#include "../../../../drv/inc/csi/csi_log.h"
#include "../../../../drv/inc/csi/drv_csi_os.h"
#include "../inc/reg_csi2_mac_common.h"
#include "../inc/reg_dphy_ana_common.h"
#include "../inc/reg_dphy_dig_common.h"
#include "../inc/reg_csi2_mipi0.h"
#include "../../../pub/hal_csi_pub.h"
#include "../inc/hal_csi.h"

u32 g_au32CsiAnaLaneSelect[CSI_PAD_NUM][CSI_LANE_NUM] = {
    {2, 1, 0, 0, 0, 0, 0, 0, 0},
    {2, 1, 0, 0, 0, 0, 0, 0, 0},
    {2, 1, 0, 0, 0, 0, 0, 0, 0},
};

u32 g_au32CsiAnaLanePnSwap[CSI_PAD_NUM][CSI_LANE_NUM] = {
    {1, 1, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 0, 0, 0, 0, 0, 0},
};

volatile u32 g_uSnrPad2BankID[3] = {0, 1, 0};

u32 g_au32CsiAtopBanks[1] = {0x153f};

u32 g_au32CsiBanks[6] = {0x1538, 0x153a, 0x153b, 0x153c, 0x153d, 0x153e};

volatile MIPIGroup_t *g_ptMipiAtop[1];

volatile DPHYAnaCommon_t *g_ptAna[2];

u8 g_au8CsiLaneSupportNum[CSI_PAD_NUM];

volatile CSImacCommon_t *g_ptMac[2];

volatile DPHYdigCommon_t *g_ptDig[2];

static u32 _HalCsiGetLaneSelect(u32 usmipi_pad, u32 lane_idx)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return 0xff;

    return g_au32CsiAnaLaneSelect[usmipi_pad][lane_idx];
}

static u32 _HalCsiGetLaneSwap(u32 usmipi_pad, u32 lane_idx)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return 0;

    return g_au32CsiAnaLanePnSwap[usmipi_pad][lane_idx];
}

static void _HalCsiAtopRxInit(u32 usmipi_pad, u8 nNumLane)
{
    volatile MIPIGroup_t *ptAtop = g_ptMipiAtop[0];

    switch (nNumLane)
    {
    case 2:
        ptAtop->reg_mipi0_rx_2_2_sel = 1;
        ptAtop->reg_a0_en_topl_to_topr_rxdivclk = 0;
        ptAtop->reg_a0_en_topl_to_topr_txdivclk = 0;
        ptAtop->reg_a0_en_rxbus_clk_ch = 0x3f;
        ptAtop->reg_a0_en_rxclk_source_ch = 0x24;
        ptAtop->reg_a0_en_txclk_source_ch = 0;
        ptAtop->reg_a0_hsrx_sel = 0x3f;
        ptAtop->reg_a0_pd_ch = 0;
        ptAtop->reg_a0_test_vdet = 0x3f;
        ptAtop->reg_a0_en_rterm = 0;
        break;
    case 4:
        ptAtop->reg_mipi0_rx_2_2_sel = 0;
        ptAtop->reg_a0_en_topl_to_topr_rxdivclk = 1;
        ptAtop->reg_a0_en_rxbus_clk_ch = 0x1f;
        ptAtop->reg_a0_en_rxclk_source_ch = 0x4;
        ptAtop->reg_a0_en_txclk_source_ch = 0;
        ptAtop->reg_a0_hsrx_sel = 0x1f;
        ptAtop->reg_a0_pd_ch = 0;
        ptAtop->reg_a0_test_vdet = 0x1f;
        break;
    default:
        break;
    }
}

u32 _HalCsiGetBankIDbySnrPad(u32 usmipi_pad)
{
    return g_uSnrPad2BankID[usmipi_pad >> 1];
}

void HalCsiAnaHsRxTxAttribute(u32 usmipi_pad, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptAna->reg_ckg_rx_hs_short = csi_ckg_rx_hs_short;
    ptAna->reg_ckg_rx_hs_nor = csi_ckg_rx_hs_nor;
    ptAna->reg_ckg_bist_tx = csi_ckg_bist_tx;
}

void HalCsiAnaMCGConfig(u32 usmipi_pad, u8 hs_mcg_disable, u8 hs_mcg_en, u8 _hs_mcg_end_mode)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptAna->reg_clk_rx_hs_mcg_disable = hs_mcg_disable;
    ptAna->reg_sw_clk_rx_hs_mcg_en = hs_mcg_en;
    ptAna->reg_clk_rx_hs_mcg_end_mode = _hs_mcg_end_mode;
}

void HalCsiAnaLpAttribute(u32 usmipi_pad, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    if (usmipi_pad == 2)
    {
        ptAna->ckg_rx_lp_clk_u.ckg_rx_lp_clk_2lane.reg_ckg_rx_lp_clk = csi_ckg_rx_lp_clk << 2;
        ptAna->ckg_rx_lp_clk_u.ckg_rx_lp_clk_2lane.reg_ckg_rx_lp_d0 = csi_ckg_rx_lp_d0 << 2;
        ptAna->ckg_rx_lp_clk_u.ckg_rx_lp_clk_2lane.reg_ckg_rx_lp_d1 = csi_ckg_rx_lp_d1 << 2;
    }
    else if (usmipi_pad == 0)
    {
        ptAna->ckg_rx_lp_clk_u.ckg_rx_lp_clk_4lane.reg_ckg_rx_lp_clk = csi_ckg_rx_lp_clk << 2;
        ptAna->ckg_rx_lp_clk_u.ckg_rx_lp_clk_4lane.reg_ckg_rx_lp_d0 = csi_ckg_rx_lp_d0 << 2;
        ptAna->ckg_rx_lp_clk_u.ckg_rx_lp_clk_4lane.reg_ckg_rx_lp_d1 = csi_ckg_rx_lp_d1 << 2;
        ptAna->ckg_rx_lp_clk_u.ckg_rx_lp_clk_4lane.reg_ckg_rx_lp_d2 = csi_ckg_rx_lp_d2 << 2;
        ptAna->ckg_rx_lp_clk_u.ckg_rx_lp_clk_4lane.reg_ckg_rx_lp_d3 = csi_ckg_rx_lp_d3 << 2;
    }
}

void HalCsiAnaDynGatingClkNsEnable(u32 usmipi_pad, CsiOnOff_e csi_on_off)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptAna->reg_en_gate_clk_ns = csi_on_off;
}

void HalCsiAnaPowerDownLptxVreg(u32 usmipi_pad, u32 csi_pd_lptx_vreg)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptAna->reg_pd_ldo = csi_pd_lptx_vreg;
}

void HalCsiAnaPdHsMode(u32 usmipi_pad, CsiOnOff_e csi_on_off)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptAna->reg_pd_ib_dphy = csi_on_off;
}

void HalCsiAnaPdWholeDphyAnalog(u32 usmipi_pad, CsiOnOff_e csi_on_off)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptAna->reg_pd_dphy = csi_on_off;
}

void HalCsiAnaSetLpRxEnable(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_lprx_en, CsiOnOff_e csi_sw_lprx_en)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    switch (csi_data_ch)
    {
    case E_CSI_CHANNEL_0:
        ptAna->reg_sw_lprx_en0 = csi_lprx_en;
        ptAna->reg_en_sw_lprx_en0 = csi_sw_lprx_en;
        break;
    case E_CSI_CHANNEL_1:
        ptAna->reg_sw_lprx_en1 = csi_lprx_en;
        ptAna->reg_en_sw_lprx_en1 = csi_sw_lprx_en;
        break;
    case E_CSI_CHANNEL_2:
        ptAna->reg_sw_lprx_en2 = csi_lprx_en;
        ptAna->reg_en_sw_lprx_en2 = csi_sw_lprx_en;
        break;
    case E_CSI_CHANNEL_3:
        ptAna->lptx_rx_en3_4lane_u.lptx_rx_en3_4lane.reg_sw_lprx_en3 = csi_lprx_en;
        ptAna->lptx_rx_en3_4lane_u.lptx_rx_en3_4lane.reg_en_sw_lprx_en3 = csi_sw_lprx_en;
        break;
    case E_CSI_CHANNEL_4:
        ptAna->reg_sw_lprx_en4 = csi_lprx_en;
        ptAna->reg_en_sw_lprx_en4 = csi_sw_lprx_en;
        break;
    default:
        break;
    }
}

void HalCsiAnaSetHsTxPolarity(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_ds_pol)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    if (csi_data_ch == E_CSI_CHANNEL_0)
    {
        ptAna->reg_ds_pol_ch0 = csi_ds_pol;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_1)
    {
        ptAna->reg_ds_pol_ch1 = csi_ds_pol;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_2)
    {
        ptAna->reg_ds_pol_ch2 = csi_ds_pol;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_3)
    {
        ptAna->reg_ds_pol_ch3 = csi_ds_pol;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_4)
    {
        ptAna->reg_ds_pol_ch4 = csi_ds_pol;
    }
}

void HalCsiAnaTestModeEnable(u32 usmipi_pad, u8 uEnable)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    if (uEnable)
        ptAna->reg_testbit = 0x4000;
    else
        ptAna->reg_testbit = 0;
}

void HalCsiAnaSetLaneSelect(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CsiOnOff_e csi_ch_hs_ml_swap)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    if (csi_data_ch == E_CSI_CHANNEL_0)
    {
        ptAna->reg_ch0_dat_sel = csi_ch_dat_sel;
        ptAna->reg_ch0_hs_ml_swap = csi_ch_hs_ml_swap;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_1)
    {
        ptAna->reg_ch1_dat_sel = csi_ch_dat_sel;
        ptAna->reg_ch1_hs_ml_swap = csi_ch_hs_ml_swap;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_2)
    {
        ptAna->reg_ch2_dat_sel = csi_ch_dat_sel;
        ptAna->reg_ch2_hs_ml_swap = csi_ch_hs_ml_swap;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_3)
    {
        ptAna->reg_ch3_dat_sel = csi_ch_dat_sel;
        ptAna->reg_ch3_hs_ml_swap = csi_ch_hs_ml_swap;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_4)
    {
        ptAna->reg_ch4_dat_sel = csi_ch_dat_sel;
        ptAna->reg_ch4_hs_ml_swap = csi_ch_hs_ml_swap;
    }
}

void HalCsiAnaSetHsRxData(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_sw_hsrx_en, CsiOnOff_e csi_en_sw_hsrx_en)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    switch (csi_data_ch)
    {
    case E_CSI_CHANNEL_0:
        ptAna->reg_sw_hsrx_en_ch0 = csi_sw_hsrx_en;
        ptAna->reg_en_sw_hsrx_en_ch0 = csi_en_sw_hsrx_en;
        break;
    case E_CSI_CHANNEL_1:
        ptAna->reg_sw_hsrx_en_ch1 = csi_sw_hsrx_en;
        ptAna->reg_en_sw_hsrx_en_ch1 = csi_en_sw_hsrx_en;
        break;
    case E_CSI_CHANNEL_2:
        ptAna->reg_sw_hsrx_en_ch2 = csi_sw_hsrx_en;
        ptAna->reg_en_sw_hsrx_en_ch2 = csi_en_sw_hsrx_en;
        break;
    case E_CSI_CHANNEL_3:
        ptAna->sw_dati_dphy_u.sw_dati_dphy_4lane.reg_sw_hsrx_en_ch3 = csi_sw_hsrx_en;
        ptAna->sw_dati_dphy_u.sw_dati_dphy_4lane.reg_en_sw_hsrx_en_ch3 = csi_en_sw_hsrx_en;
        break;
    case E_CSI_CHANNEL_4:
        ptAna->reg_sw_hsrx_en_ch4 = csi_sw_hsrx_en;
        ptAna->reg_en_sw_hsrx_en_ch4 = csi_en_sw_hsrx_en;
        break;
    default:
        break;
    }
}

void HalCsiAnaGetDatalaneStatus(u32 usmipi_pad, Csi_Datalane_status_t *pCfg)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    CamOsMemset(pCfg, 0, sizeof(Csi_Datalane_status_t));

    if (usmipi_pad == 0)
    {
        pCfg->u16Status[0] = ptAna->reg_hsrx_4lane_dout0;
        pCfg->u16Status[1] = ptAna->reg_hsrx_4lane_dout1;
        pCfg->u16Status[2] = ptAna->reg_hsrx_4lane_dout2;
        pCfg->u16Status[3] = ptAna->reg_hsrx_4lane_dout3;
        pCfg->u16Status[4] = ptAna->reg_hsrx_4lane_dout4;
        pCfg->u16Status[5] = ptAna->reg_hsrx_dout5;
    }
    else
    {
        pCfg->u16Status[0] = ptAna->reg_hsrx_2lane_dout0;
        pCfg->u16Status[1] = ptAna->reg_hsrx_2lane_dout1;
        pCfg->u16Status[2] = ptAna->reg_hsrx_2lane_dout2;
        pCfg->u16Status[3] = ptAna->reg_hsrx_2lane_dout3;
    }

    pCfg->u8LaneCnt = g_au8CsiLaneSupportNum[usmipi_pad];
}

void HalCsiAnaSkipHsInHSRXMode(u32 usmipi_pad, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns)
{
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptAna->reg_csi_rx_clk_skip_ns = csi_rx_clk_skip_ns;
    ptAna->reg_csi_rx_data_skip_ns = csi_rx_data_skip_ns;
}

void HalCsiAnaDigSoftwareReset(u32 usmipi_pad, CsiOnOff_e csi_sw_rstz)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];
    volatile DPHYdigCommon_t *ptDig = g_ptDig[_HalCsiGetBankIDbySnrPad(usmipi_pad)];
    volatile DPHYAnaCommon_t *ptAna = g_ptAna[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptDig->reg_sc_hw_func_en = 0;
    ptDig->reg_sc_hw_fsm_rst = csi_sw_rstz;
    ptDig->reg_sc_hw_l0_rst = csi_sw_rstz;
    ptDig->reg_sc_hw_l1_rst = csi_sw_rstz;
    if (usmipi_pad == 0)
    {
        ptDig->reg_sc_hw_l2_rst = csi_sw_rstz;
        ptDig->reg_sc_hw_l3_rst = csi_sw_rstz;
    }
    ptMac->reg_sw_rst = csi_sw_rstz;
    ptDig->reg_sw_rstz = 0;
    ptAna->reg_sw_rstz = 0;

    ptDig->reg_sc_hw_func_en = csi_sw_rstz;
    ptDig->reg_sc_hw_fsm_rst = 0;
    ptDig->reg_sc_hw_l0_rst = 0;
    ptDig->reg_sc_hw_l1_rst = 0;
    if (usmipi_pad == 0)
    {
        ptDig->reg_sc_hw_l2_rst = 0;
        ptDig->reg_sc_hw_l3_rst = 0;
    }
    ptMac->reg_sw_rst = 0;
    ptDig->reg_sw_rstz = csi_sw_rstz;
    ptAna->reg_sw_rstz = csi_sw_rstz;

    if (usmipi_pad == 2)
        ptDig->reg_dly_over1 = 0;
    ptDig->reg_sc_hw_func_en = 0;
}

void HalCsiDigSetLaneSelect(u32 usmipi_pad, CsiDataLane_e ch, u32 sel)
{
    volatile DPHYdigCommon_t *ptDig = g_ptDig[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    switch (ch)
    {
    case E_CSI_DATA_LANE_0:
        ptDig->reg_data0_sel_ch = sel;
        break;
    case E_CSI_DATA_LANE_1:
        ptDig->reg_data1_sel_ch = sel;
        break;
    case E_CSI_DATA_LANE_2:
        ptDig->reg_data2_sel_ch = sel;
        break;
    case E_CSI_DATA_LANE_3:
        ptDig->reg_data3_sel_ch = sel;
        break;
    default:
        break;
    }
}

void HalCsiDigEnableDataChannelDeskew(u32 usmipi_pad, CsiOnOff_e csi_en_data_ch, u32 num_lane)
{
    volatile DPHYdigCommon_t *ptDig = g_ptDig[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptDig->reg_en_deskew = csi_en_data_ch;
}

s32 HalCsiConvertSnrClkId(u32 u32SnrPad, u32 *u32ClkId)
{
    s32 ret = 0;

    switch (u32SnrPad)
    {
    case 0:
        *u32ClkId = 0;
        break;
    case 2:
        *u32ClkId = 1;
        break;
    default:
        *u32ClkId = -2;
        ret = -2;
        break;
    }

    return ret;
}

void HalCsiMacDataLaneEnable(u32 usmipi_pad, CsiDataLane_e csi_data_lane, CsiOnOff_e csi_on_off)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];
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

    if (csi_on_off)
        ptMac->reg_lane_en |= u32CsiHalDataLane;
    else
        ptMac->reg_lane_en &= ~u32CsiHalDataLane;
}

void HalCsiMacVCEn(u32 id, u8 vc_en)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(id)];

    ptMac->reg_vc_en = vc_en;
}

void HalCsiMacYuv4228bitOutMode(u32 usmipi_pad, CsiYuv4228BitOutMode_e csi_yuv422_8bit_out_mode)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_uy_vy_sel = csi_yuv422_8bit_out_mode;
}

void HalCsiMacUserDef(u32 id, u8 user_def_dt, u8 packet_bit)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[id];

    ptMac->reg_sony_udef_raw10 = 0;
    ptMac->reg_sony_udef_raw12 = 0;
    ptMac->reg_sony_udef_raw14 = 0;
    ptMac->reg_sony_udef_raw16 = 0;

    if (user_def_dt == 1)
    {
        ptMac->reg_sony_udef = 1;
        ptMac->reg_sony_udef_dt = 0x36;
    }
    else if (user_def_dt == 2)
    {
        ptMac->reg_sony_udef = 1;
        ptMac->reg_sony_udef_dt = 0x37;
    }
    else
    {
        ptMac->reg_sony_udef = 0;
    }

    switch (packet_bit)
    {
    case 10:
        ptMac->reg_sony_udef_raw10 = 1;
        break;
    case 12:
        ptMac->reg_sony_udef_raw12 = 1;
        break;
    case 14:
        ptMac->reg_sony_udef_raw14 = 1;
        break;
    case 16:
        ptMac->reg_sony_udef_raw16 = 1;
        break;
    default:
        ptMac->reg_sony_udef_raw10 = 1;
        break;
    }
}

void HalCsiMacVirtualChannelHsyncMode(u32 usmipi_pad, CsiVirtualChannel_e csi_vc, CsiVirtualChannelHsyncMode_e csi_vc_ch_hsync_mode)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    switch (csi_vc)
    {
    case E_CSI_VIRTUAL_CHANNEL_0:
        ptMac->reg_vc0_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case E_CSI_VIRTUAL_CHANNEL_1:
        ptMac->reg_vc1_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case E_CSI_VIRTUAL_CHANNEL_2:
        ptMac->reg_vc2_hs_mode = csi_vc_ch_hsync_mode;
        break;
    case E_CSI_VIRTUAL_CHANNEL_3:
        ptMac->reg_vc3_hs_mode = csi_vc_ch_hsync_mode;
        break;
    default:
        break;
    }
}

void HalCsiMacCkgMac(u32 usmipi_pad, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv)
{
    u8 u8Ckg = (csi_mac_gate & 0x1) | ((csi_mac_inv & 0x1) << 1) | ((csi_mac_div & 0xf) << 2);
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_ckg_csi_mac = u8Ckg;
    ptMac->reg_ckg_csi_mac_lptx = u8Ckg;
    ptMac->reg_ckg_ns = u8Ckg;
}

void HalCsiMacMcgMac(u32 usmipi_pad, u8 mac_mcg_disable, u8 mac_mcg_en, u8 mac_mcg_end_mode)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_clk_mac_mcg_disable = mac_mcg_disable;
    ptMac->reg_sw_clk_mac_mcg_en = mac_mcg_en;
    ptMac->reg_clk_mac_mcg_end_mode = mac_mcg_end_mode;
}

void HalCsiMacSoftwareReset(u32 id, CsiOnOff_e csi_on_off)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(id)];

    ptMac->reg_sw_rst = csi_on_off;
}

void HalCsiMacDtEnable(u32 usmipi_pad, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_dt_en = csi_dt_en;
    ptMac->reg_dt_en_1 = csi_dt_en_1;
    ptMac->reg_dt_en_2 = csi_dt_en_2;
    if (csi_dt_en & 0x4)
        (void)ptMac->reg_embedded_en;
}

void HalCsiMacDontCareDt(u32 usmipi_pad, CsiOnOff_e csi_on_off)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_dont_care_dt = csi_on_off;
}

void HalCsiMacHDRType(u32 usmipi_pad, CsiHdrMode_e csi_hdr_mode, CsiOnOff_e csi_on_off)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_lef_num = 0;
    ptMac->reg_sef0_num = 0;

    if (usmipi_pad == 2)
    {
        switch (csi_hdr_mode)
        {
        case E_CSI_HDR_MODE_SONY_290_326:
            ptMac->raw_type_u.raw_type_2lane.reg_sony_hdr = csi_on_off;
            if (csi_on_off)
            {
                ptMac->reg_lef_num = 1;
                ptMac->reg_sef0_num = 2;
            }
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW8:
            ptMac->raw_type_u.raw_type_2lane.reg_raw8_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW10:
            ptMac->raw_type_u.raw_type_2lane.reg_raw10_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW12:
            ptMac->raw_type_u.raw_type_2lane.reg_raw12_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW16:
            ptMac->reg_8to16_mode = csi_on_off;
            break;
        default:
            break;
        }
    }
    else if (usmipi_pad == 0)
    {
        switch (csi_hdr_mode)
        {
        case E_CSI_HDR_MODE_SONY_290_326:
            ptMac->raw_type_u.raw_type_4lane.reg_sony_hdr = csi_on_off;
            if (csi_on_off)
            {
                ptMac->reg_lef_num = 1;
                ptMac->reg_sef0_num = 2;
            }
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW8:
            ptMac->raw_type_u.raw_type_4lane.reg_raw8_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW10:
            ptMac->raw_type_u.raw_type_4lane.reg_raw10_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW12:
            ptMac->raw_type_u.raw_type_4lane.reg_raw12_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW16:
            ptMac->reg_8to16_mode = csi_on_off;
            break;
        default:
            break;
        }
    }
}

u32 HalCsiMacGetRptIntStatus(u32 usmipi_pad)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    return ptMac->reg_mac_rpt_int_src;
}

void HalCsiMacMaskRptInt(u32 usmipi_pad, u32 mask)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_mac_rpt_int_mask |= mask;
}

void HalCsiMacClearRptInt(u32 usmipi_pad, u32 clear)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_mac_rpt_int_clr |= clear;
    ptMac->reg_mac_rpt_int_clr = 0;
    ptMac->reg_mac_rpt_int_mask &= ~clear;
}

u32 HalCsiMacRptIntMaskGet(u32 usmipi_pad)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    return ptMac->reg_mac_rpt_int_mask;
}

u32 HalCsiMacRptIntMaskSet(u32 usmipi_pad, u16 mask)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    return ptMac->reg_mac_rpt_int_mask = mask;
}

u32 HalCsiMacGetErrorIntStatus(u32 usmipi_pad)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    return ptMac->reg_mac_err_int_src;
}

void HalCsiMacMaskErrorInt(u32 usmipi_pad, u32 mask)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_mac_err_int_mask |= mask;
}

u32 HalCsiMacErrIntMaskGet(u32 usmipi_pad)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    return ptMac->reg_mac_err_int_mask;
}

void HalCsiMacErrIntMaskSet(u32 usmipi_pad, u32 mask)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_mac_err_int_mask = mask;
}

void HalCsiMacForceErrorInt(u32 usmipi_pad, u32 clear)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_mac_err_int_force |= clear;
}

void HalCsiMacClearErrorInt(u32 usmipi_pad, u32 clear)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    ptMac->reg_mac_err_int_clr |= clear;
    ptMac->reg_mac_err_int_clr = 0;
    ptMac->reg_mac_err_int_mask &= ~clear;
}

void HalCsiMacGetRecvSize(u32 usmipi_pad, u32 *pPixCnt, u32 *pLineCnt)
{
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(usmipi_pad)];

    *pLineCnt = ptMac->reg_image_line_count;
    *pPixCnt = ptMac->reg_image_pixel_count;
    ptMac->reg_image_all_clr = 1;
}

void HalCsiMipiRx22Sel(u32 usmipi_pad, u8 nNum)
{
    volatile MIPIGroup_t *ptAtop = g_ptMipiAtop[0];

    ptAtop->reg_mipi0_rx_2_2_sel = nNum;
}

void HalCsiAtopPdCh(u32 id, u8 nEn)
{

}

void HalCsiAtopPdSel(u32 id, u8 nLaneMode, u8 nSensorLane)
{
    volatile MIPIGroup_t *ptAtop = g_ptMipiAtop[0];

    if (nLaneMode == 4)
    {
        if (nSensorLane == 2)
            ptAtop->reg_a0_pd_ch = 0x31;
        else if (nSensorLane == 1)
            ptAtop->reg_a0_pd_ch = 0x39;
        else
            ptAtop->reg_a0_pd_ch = 0;
    }
    else if (nLaneMode == 2)
    {
        if (nSensorLane == 1)
        {
            if (id == 0)
                ptAtop->reg_a0_pd_ch |= 0x1;
            else
                ptAtop->reg_a0_pd_ch |= 0x8;
        }
        else
        {
            if (id == 0)
                ptAtop->reg_a0_pd_ch &= ~0x7;
            else
                ptAtop->reg_a0_pd_ch &= ~0x38;
        }
    }
}

void HalCsiAtopRxInit(u32 usmipi_pad, u8 nNumLane)
{
    _HalCsiAtopRxInit(usmipi_pad, nNumLane);
}

void HalCsiSetLaneNum(u32 nSNRPadID, u8 nLaneNum)
{
    if (nSNRPadID < CSI_PAD_NUM)
        g_au8CsiLaneSupportNum[nSNRPadID] = nLaneNum;
}

u8 HalCsiGetLaneNum(u32 nSNRPadID)
{
    if (nSNRPadID < CSI_PAD_NUM)
        return g_au8CsiLaneSupportNum[nSNRPadID];

    return 0;
}

s32 HalCsiConvertCsiClk(u32 nClk, u32 *eClk)
{
    switch (nClk)
    {
    case 384000:
    case 432000:
        *eClk = E_CSI_CLK_432M;
        break;
    case 320000:
        *eClk = E_CSI_CLK_320M;
        break;
    case 288000:
    case 240000:
    case 216000:
        *eClk = E_CSI_CLK_288M;
        break;
    case 172000:
        *eClk = E_CSI_CLK_172M;
        break;
    case 0:
        *eClk = E_CSI_CLK_DISABLE;
        break;
    default:
        *eClk = E_CSI_CLK_DISABLE;
        return -2;
    }

    return 0;
}

void HalCsiRegInit(u32 usmipi_pad)
{

}

void HalCsiRegUninit(u32 usmipi_pad)
{

}

s32 HalCsiDummy(void)
{
    return 0;
}

u32 HalCSISetAnaLaneSwap(u32 usmipi_pad, u32 lane_num, unsigned char *swap)
{
    u32 i;

    if (usmipi_pad >= CSI_PAD_NUM || lane_num >= CSI_LANE_NUM)
        return 0;

    for (i = 0; i <= lane_num; i++)
        g_au32CsiAnaLanePnSwap[usmipi_pad][i] = swap[i];

    return 0;
}

u32 HalCSISetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect)
{
    u32 i;

    if (usmipi_pad >= CSI_PAD_NUM || lane_num >= CSI_LANE_NUM)
        return 0;

    for (i = 0; i <= lane_num; i++)
        g_au32CsiAnaLaneSelect[usmipi_pad][i] = laneselect[i];

    return 0;
}

void HalCsiHwReset(u32 usmipi_pad)
{
    HalCsiAnaDigSoftwareReset(usmipi_pad, E_CSI_ENABLE);
    HalCsiAnaPowerDownLptxVreg(usmipi_pad, 0);
    HalCsiAnaDynGatingClkNsEnable(usmipi_pad, E_CSI_DISABLE);
    HalCsiAnaPdHsMode(usmipi_pad, E_CSI_DISABLE);
    HalCsiAnaPdWholeDphyAnalog(usmipi_pad, E_CSI_DISABLE);
    HalCsiAnaHsRxTxAttribute(usmipi_pad, 0, 0, 0);
    HalCsiAnaTestModeEnable(usmipi_pad, 1);
}

void HalCsiMacInit(u32 usmipi_pad)
{
    u32 i;

    HalCsiMacCkgMac(usmipi_pad, 0, 0, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
    HalCsiMacMcgMac(usmipi_pad, 0, 1, 0);
    HalCsiMacDontCareDt(usmipi_pad, E_CSI_DISABLE);

    for (i = E_CSI_VIRTUAL_CHANNEL_0; i < E_CSI_VIRTUAL_CHANNEL_4; i++)
        HalCsiMacVirtualChannelHsyncMode(usmipi_pad, i, E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
}

void HalCsiAnaLaneInit(u32 usmipi_pad)
{
    u32 i;
    u32 u32LpClk;
    u32 u32LpD0;
    u32 u32LpD1;
    u32 u32LpD2;
    u32 u32LpD3;

    HalCsiAnaSkipHsInHSRXMode(usmipi_pad, 0x13, 0xb13);
    HalCsiAnaHsRxTxAttribute(usmipi_pad, 8, 8, 0);
    HalCsiAnaMCGConfig(usmipi_pad, 0, 1, 0);

    u32LpClk = _HalCsiGetLaneSelect(usmipi_pad, 0);
    u32LpD0 = _HalCsiGetLaneSelect(usmipi_pad, 1);
    u32LpD1 = _HalCsiGetLaneSelect(usmipi_pad, 2);
    u32LpD2 = _HalCsiGetLaneSelect(usmipi_pad, 3);
    u32LpD3 = _HalCsiGetLaneSelect(usmipi_pad, 4);
    HalCsiAnaLpAttribute(usmipi_pad, u32LpClk, u32LpD0, u32LpD1, u32LpD2, u32LpD3);

    for (i = E_CSI_CHANNEL_0; i < E_CSI_CHANNEL_MAX; i++)
    {
        HalCsiAnaSetHsTxPolarity(usmipi_pad, i, _HalCsiGetLaneSwap(usmipi_pad, i));
        HalCsiAnaSetLaneSelect(usmipi_pad, i, E_CSI_DISABLE, 0, _HalCsiGetLaneSelect(usmipi_pad, i), E_CSI_DISABLE);
        HalCsiAnaSetLpRxEnable(usmipi_pad, i, E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAnaSetHsRxData(usmipi_pad, _HalCsiGetLaneSelect(usmipi_pad, i), E_CSI_DISABLE, E_CSI_ENABLE);
    }

    for (i = E_CSI_DATA_LANE_0; i < E_CSI_DATA_LANE_4; i++)
        HalCsiMacDataLaneEnable(usmipi_pad, i, E_CSI_DISABLE);
}

void HalCsiAnaSetLane(u32 usmipi_pad, u16 lane)
{
    u8 u8LaneNum = HalCsiGetLaneNum(usmipi_pad);
    u32 i;

    HalCsiAtopRxInit(usmipi_pad, u8LaneNum);

    if (usmipi_pad == 0)
    {
        for (i = 0; i < 5; i++)
        {
            HalCsiAnaSetLpRxEnable(usmipi_pad, _HalCsiGetLaneSelect(usmipi_pad, i), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAnaSetHsRxData(usmipi_pad, _HalCsiGetLaneSelect(usmipi_pad, i), E_CSI_DISABLE, E_CSI_DISABLE);
        }
        HalCsiMacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_0, E_CSI_ENABLE);
        HalCsiAtopPdSel(usmipi_pad, u8LaneNum, lane);

        if (u8LaneNum == 2)
        {
            HalCsiDigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_0, 0);
            HalCsiDigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_1, 1);
            HalCsiDigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_2, 2);
            HalCsiDigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_3, 3);
        }

        if (lane >= 2)
        {
            HalCsiMacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_1, E_CSI_ENABLE);
            HalCsiDigEnableDataChannelDeskew(usmipi_pad, E_CSI_ENABLE, 2);
        }

        if (lane >= 4)
        {
            HalCsiMacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_2, E_CSI_ENABLE);
            HalCsiMacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_3, E_CSI_ENABLE);
            HalCsiDigEnableDataChannelDeskew(usmipi_pad, E_CSI_ENABLE, 4);
        }
    }
    else if (usmipi_pad == 2)
    {
        if (lane >= 1)
        {
            HalCsiMipiRx22Sel(usmipi_pad, 1);
            for (i = 0; i < 2; i++)
            {
                HalCsiAnaSetLpRxEnable(usmipi_pad, _HalCsiGetLaneSelect(usmipi_pad, i), E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAnaSetHsRxData(usmipi_pad, _HalCsiGetLaneSelect(usmipi_pad, i), E_CSI_DISABLE, E_CSI_DISABLE);
            }
            HalCsiMacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_0, E_CSI_ENABLE);
            HalCsiAtopPdSel(usmipi_pad, u8LaneNum, lane);
        }

        if (lane >= 2)
        {
            HalCsiAnaSetLpRxEnable(usmipi_pad, _HalCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAnaSetHsRxData(usmipi_pad, _HalCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiDigEnableDataChannelDeskew(usmipi_pad, E_CSI_ENABLE, 2);
            HalCsiDigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_0, 0);
            HalCsiDigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_1, 1);
            HalCsiMacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_1, E_CSI_ENABLE);
        }
    }
}

int HalCsiShowLaneInfo(void *m, u32 nSNRPadID)
{
    if (nSNRPadID >= CSI_PAD_NUM)
        return 0;

    CamProcSeqPrintf(m, "lanenum:%d lane[%d %d %d %d %d] swap[%d %d %d %d %d]\n", HalCsiGetLaneNum(nSNRPadID),
                     _HalCsiGetLaneSelect(nSNRPadID, 0), _HalCsiGetLaneSelect(nSNRPadID, 1), _HalCsiGetLaneSelect(nSNRPadID, 2),
                     _HalCsiGetLaneSelect(nSNRPadID, 3), _HalCsiGetLaneSelect(nSNRPadID, 4), _HalCsiGetLaneSwap(nSNRPadID, 0),
                     _HalCsiGetLaneSwap(nSNRPadID, 1), _HalCsiGetLaneSwap(nSNRPadID, 2), _HalCsiGetLaneSwap(nSNRPadID, 3),
                     _HalCsiGetLaneSwap(nSNRPadID, 4));

    return 0;
}

void HalCsiSetPatGen(u32 u32mipi_pad, u32 u32lane_num, CsiPatGenCfg_t tCsiPatgenCfg, u8 u8Enable)
{
    volatile DPHYdigCommon_t *ptDig = g_ptDig[_HalCsiGetBankIDbySnrPad(u32mipi_pad)];
    volatile CSImacCommon_t *ptMac = g_ptMac[_HalCsiGetBankIDbySnrPad(u32mipi_pad)];

    if (u8Enable)
    {
        ptDig->reg_pgen_raw12 = tCsiPatgenCfg.u16DataPrec;
        ptDig->reg_pgen_hnum = tCsiPatgenCfg.u16Width;
        ptDig->reg_pgen_vnum = tCsiPatgenCfg.u16Height;
        ptDig->reg_pgen_hblank = tCsiPatgenCfg.u16Hblank;
        ptDig->reg_pgen_vblank = tCsiPatgenCfg.u16Vblank;

        switch (u32lane_num)
        {
        case 2:
            ptDig->reg_pgen_lane_num = 0;
            break;
        case 4:
            ptDig->reg_pgen_lane_num = 1;
            break;
        case 8:
            ptDig->reg_pgen_lane_num = 2;
            break;
        default:
            break;
        }

        ptMac->reg_sot_sel = 0;
    }
    else
    {
        ptMac->reg_sot_sel = 1;
    }

    ptDig->reg_pgen_start = u8Enable;
}
