#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_csi.h"
#include "csi_log.h"
#include "reg_csi2_mac_common.h"
#include "reg_dphy_ana_common.h"
#include "reg_dphy_dig_common.h"
#include "reg_csi2_mipi0.h"
#include "reg_padtop.h"
#include "hal_csi_pub.h"
#include "hal_csi.h"
#include "hal_sensor_if.h"
#include "sensor_macros.h"

volatile u32 g_uSnrPad2BankID[CSI_PAD_NUM] = {0, 1, 0};

u8 g_au8CsiLaneSupportNum[CSI_PAD_NUM];

u32 HAL_CSI_GetBankIDbySnrPad(u32 usmipi_pad)
{
    return g_uSnrPad2BankID[usmipi_pad >> 1];
}

s32 HAL_CSI_IsValidPad(u32 usmipi_pad)
{
    s32 ret = 1;

    if (usmipi_pad == 1)
        ret = 0;

    return ret;
}

u32 g_au32CsiBanks[] = {0x1538, 0x153a, 0x153b, 0x153c, 0x153d, 0x153e};
u32 g_au32CsiAtopBanks[] = {0x153f};
u32 g_au32CsiAnaLaneSelect[CSI_PAD_NUM][CSI_LANE_NUM] = {{2, 1, 0}, {2, 1, 0}, {2, 1, 0}};
u32 g_au32CsiAnaLanePnSwap[CSI_PAD_NUM][CSI_LANE_NUM] = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}};
volatile MIPIGroup_t *g_ptMipiAtop[1];
volatile DPHYAnaCommon_t *g_ptAna[2];
volatile DPHYdigCommon_t *g_ptDig[2];
volatile CSImacCommon_t *g_ptMac[2];
volatile void *g_ptChipTop;

void HAL_CSI_AnaHsRxTxAttribute(u32 usmipi_pad, u32 csi_ckg_rx_hs_short, u32 csi_ckg_rx_hs_nor, u32 csi_ckg_bist_tx)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiAnaHandle->reg_ckg_rx_hs_short = csi_ckg_rx_hs_short;
    pstCsiAnaHandle->reg_ckg_rx_hs_nor = csi_ckg_rx_hs_nor;
    pstCsiAnaHandle->reg_ckg_bist_tx = csi_ckg_bist_tx;
}

void HAL_CSI_AnaMCGConfig(u32 usmipi_pad, u8 hs_mcg_disable, u8 hs_mcg_en, u8 _hs_mcg_end_mode)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiAnaHandle->reg_clk_rx_hs_mcg_disable = hs_mcg_disable;
    pstCsiAnaHandle->reg_sw_clk_rx_hs_mcg_en = hs_mcg_en;
    pstCsiAnaHandle->reg_clk_rx_hs_mcg_end_mode = _hs_mcg_end_mode;
}

void HAL_CSI_AnaLpAttribute(u32 usmipi_pad, u32 csi_ckg_rx_lp_clk, u32 csi_ckg_rx_lp_d0, u32 csi_ckg_rx_lp_d1, u32 csi_ckg_rx_lp_d2, u32 csi_ckg_rx_lp_d3)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    if (usmipi_pad == 2)
    {
        pstCsiAnaHandle->ckg_rx_lp_clk_u.ckg_rx_lp_clk_2lane.reg_ckg_rx_lp_clk = csi_ckg_rx_lp_clk << 2;
        pstCsiAnaHandle->ckg_rx_lp_clk_u.ckg_rx_lp_clk_2lane.reg_ckg_rx_lp_d0 = csi_ckg_rx_lp_d0 << 2;
        pstCsiAnaHandle->ckg_rx_lp_clk_u.ckg_rx_lp_clk_2lane.reg_ckg_rx_lp_d1 = csi_ckg_rx_lp_d1 << 2;
    }
    else if (usmipi_pad == 0)
    {
        pstCsiAnaHandle->ckg_rx_lp_clk_u.ckg_rx_lp_clk_4lane.reg_ckg_rx_lp_clk = csi_ckg_rx_lp_clk << 2;
        pstCsiAnaHandle->ckg_rx_lp_clk_u.ckg_rx_lp_clk_4lane.reg_ckg_rx_lp_d0 = csi_ckg_rx_lp_d0 << 2;
        pstCsiAnaHandle->ckg_rx_lp_clk_u.ckg_rx_lp_clk_4lane.reg_ckg_rx_lp_d1 = csi_ckg_rx_lp_d1 << 2;
        pstCsiAnaHandle->ckg_rx_lp_clk_u.ckg_rx_lp_clk_4lane.reg_ckg_rx_lp_d2 = csi_ckg_rx_lp_d2 << 2;
        pstCsiAnaHandle->ckg_rx_lp_clk_u.ckg_rx_lp_clk_4lane.reg_ckg_rx_lp_d3 = csi_ckg_rx_lp_d3 << 2;
    }
}

void HAL_CSI_AnaDynGatingClkNsEnable(u32 usmipi_pad, CsiOnOff_e csi_on_off)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiAnaHandle->reg_en_gate_clk_ns = csi_on_off;
}

void HAL_CSI_AnaPowerDownLptxVreg(u32 usmipi_pad, u32 csi_pd_lptx_vreg)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiAnaHandle->reg_pd_ldo = csi_pd_lptx_vreg;
}

void HAL_CSI_AnaPdHsMode(u32 usmipi_pad, CsiOnOff_e csi_on_off)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiAnaHandle->reg_pd_ib_dphy = csi_on_off;
}

void HAL_CSI_AnaPdWholeDphyAnalog(u32 usmipi_pad, CsiOnOff_e csi_on_off)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiAnaHandle->reg_pd_dphy = csi_on_off;
}

void HAL_CSI_AnaSetLpRxEnable(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_lprx_en, CsiOnOff_e csi_sw_lprx_en)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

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
    case E_CSI_CHANNEL_3:
        pstCsiAnaHandle->lptx_rx_en3_4lane_u.lptx_rx_en3_4lane.reg_sw_lprx_en3 = csi_lprx_en;
        pstCsiAnaHandle->lptx_rx_en3_4lane_u.lptx_rx_en3_4lane.reg_en_sw_lprx_en3 = csi_sw_lprx_en;
        break;
    case E_CSI_CHANNEL_4:
        pstCsiAnaHandle->reg_sw_lprx_en4 = csi_lprx_en;
        pstCsiAnaHandle->reg_en_sw_lprx_en4 = csi_sw_lprx_en;
        break;
    default:
        break;
    }
}

void HAL_CSI_AnaSetHsTxPolarity(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_ds_pol)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    if (csi_data_ch == E_CSI_CHANNEL_0)
    {
        pstCsiAnaHandle->reg_ds_pol_ch0 = csi_ds_pol;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_1)
    {
        pstCsiAnaHandle->reg_ds_pol_ch1 = csi_ds_pol;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_2)
    {
        pstCsiAnaHandle->reg_ds_pol_ch2 = csi_ds_pol;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_3)
    {
        pstCsiAnaHandle->reg_ds_pol_ch3 = csi_ds_pol;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_4)
    {
        pstCsiAnaHandle->reg_ds_pol_ch4 = csi_ds_pol;
    }
}

void HAL_CSI_AnaTestModeEnable(u32 usmipi_pad, u8 uEnable)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = NULL;
    volatile reg_padtop *pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);
    u32 lanenum = HAL_CSI_GetLaneNum(usmipi_pad);

    if (usmipi_pad == 0 && (pstPadTopHandle->reg_sr0_mipi_mode == 1 || pstPadTopHandle->reg_sr0_mipi_mode == 3))
    {
        if (lanenum == 2)
            pstCsiAnaHandle = g_ptAna[0];
        else if (lanenum == 4)
            pstCsiAnaHandle = g_ptAna[1];

        if (uEnable)
            pstCsiAnaHandle->reg_testbit = 1;
        else
            pstCsiAnaHandle->reg_testbit = 0;
    }
}

void HAL_CSI_AnaSetLaneSelect(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_en_sw_ch_lanesel, u32 csi_sw_ch_lanesel, u32 csi_ch_dat_sel, CsiOnOff_e csi_ch_hs_ml_swap)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    csi_en_sw_ch_lanesel = E_CSI_DISABLE;
    csi_sw_ch_lanesel = 0;

    if (csi_data_ch == E_CSI_CHANNEL_0)
    {
        pstCsiAnaHandle->reg_en_sw_ch0_lanesel = csi_en_sw_ch_lanesel;
        pstCsiAnaHandle->reg_sw_ch0_lanesel = csi_sw_ch_lanesel;
        pstCsiAnaHandle->reg_ch0_dat_sel = csi_ch_dat_sel;
        pstCsiAnaHandle->reg_ch0_hs_ml_swap = csi_ch_hs_ml_swap;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_1)
    {
        pstCsiAnaHandle->reg_en_sw_ch1_lanesel = csi_en_sw_ch_lanesel;
        pstCsiAnaHandle->reg_sw_ch1_lanesel = csi_sw_ch_lanesel;
        pstCsiAnaHandle->reg_ch1_dat_sel = csi_ch_dat_sel;
        pstCsiAnaHandle->reg_ch1_hs_ml_swap = csi_ch_hs_ml_swap;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_2)
    {
        pstCsiAnaHandle->reg_en_sw_ch2_lanesel = csi_en_sw_ch_lanesel;
        pstCsiAnaHandle->reg_sw_ch2_lanesel = csi_sw_ch_lanesel;
        pstCsiAnaHandle->reg_ch2_dat_sel = csi_ch_dat_sel;
        pstCsiAnaHandle->reg_ch2_hs_ml_swap = csi_ch_hs_ml_swap;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_3)
    {
        pstCsiAnaHandle->reg_en_sw_ch3_lanesel = csi_en_sw_ch_lanesel;
        pstCsiAnaHandle->reg_sw_ch3_lanesel = csi_sw_ch_lanesel;
        pstCsiAnaHandle->reg_ch3_dat_sel = csi_ch_dat_sel;
        pstCsiAnaHandle->reg_ch3_hs_ml_swap = csi_ch_hs_ml_swap;
    }
    else if (csi_data_ch == E_CSI_CHANNEL_4)
    {
        pstCsiAnaHandle->reg_en_sw_ch4_lanesel = csi_en_sw_ch_lanesel;
        pstCsiAnaHandle->reg_sw_ch4_lanesel = csi_sw_ch_lanesel;
        pstCsiAnaHandle->reg_ch4_dat_sel = csi_ch_dat_sel;
        pstCsiAnaHandle->reg_ch4_hs_ml_swap = csi_ch_hs_ml_swap;
    }
}

void HAL_CSI_AnaSetHsRxData(u32 usmipi_pad, CsiChannel_e csi_data_ch, CsiOnOff_e csi_sw_hsrx_en, CsiOnOff_e csi_en_sw_hsrx_en)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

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
    case E_CSI_CHANNEL_3:
        pstCsiAnaHandle->sw_dati_dphy_u.sw_dati_dphy_4lane.reg_sw_hsrx_en_ch3 = csi_sw_hsrx_en;
        pstCsiAnaHandle->sw_dati_dphy_u.sw_dati_dphy_4lane.reg_en_sw_hsrx_en_ch3 = csi_en_sw_hsrx_en;
        break;
    case E_CSI_CHANNEL_4:
        pstCsiAnaHandle->reg_sw_hsrx_en_ch4 = csi_sw_hsrx_en;
        pstCsiAnaHandle->reg_en_sw_hsrx_en_ch4 = csi_en_sw_hsrx_en;
        break;
    default:
        break;
    }
}

void HAL_CSI_AnaGetDatalaneStatus(u32 usmipi_pad, Csi_Datalane_status_t *pCfg)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    CamOsMemset(pCfg, 0, sizeof(Csi_Datalane_status_t));

    if (usmipi_pad == 0)
    {
        pCfg->u16Status[0] = pstCsiAnaHandle->reg_hsrx_4lane_dout0;
        pCfg->u16Status[1] = pstCsiAnaHandle->reg_hsrx_4lane_dout1;
        pCfg->u16Status[2] = pstCsiAnaHandle->reg_hsrx_4lane_dout2;
        pCfg->u16Status[3] = pstCsiAnaHandle->reg_hsrx_4lane_dout3;
        pCfg->u16Status[4] = pstCsiAnaHandle->reg_hsrx_4lane_dout4;
        pCfg->u16Status[5] = pstCsiAnaHandle->reg_hsrx_dout5;
    }
    else
    {
        pCfg->u16Status[0] = pstCsiAnaHandle->reg_hsrx_2lane_dout0;
        pCfg->u16Status[1] = pstCsiAnaHandle->reg_hsrx_2lane_dout1;
        pCfg->u16Status[2] = pstCsiAnaHandle->reg_hsrx_2lane_dout2;
        pCfg->u16Status[3] = pstCsiAnaHandle->reg_hsrx_2lane_dout3;
    }

    pCfg->u8LaneCnt = g_au8CsiLaneSupportNum[usmipi_pad];
}

void HAL_CSI_AnaSkipHsInHSRXMode(u32 usmipi_pad, u32 csi_rx_clk_skip_ns, u32 csi_rx_data_skip_ns)
{
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiAnaHandle->reg_csi_rx_clk_skip_ns = csi_rx_clk_skip_ns;
    pstCsiAnaHandle->reg_csi_rx_data_skip_ns = csi_rx_data_skip_ns;
}

void HAL_CSI_AnaDigSoftwareReset(u32 usmipi_pad, CsiOnOff_e csi_sw_rstz)
{
    volatile DPHYdigCommon_t *pstCsiDigHandle = g_ptDig[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiDigHandle->reg_sc_hw_func_en = 0;
    pstCsiDigHandle->reg_sc_hw_fsm_rst = csi_sw_rstz;
    pstCsiDigHandle->reg_sc_hw_l0_rst = csi_sw_rstz;
    pstCsiDigHandle->reg_sc_hw_l1_rst = csi_sw_rstz;
    if (usmipi_pad == 0)
    {
        pstCsiDigHandle->reg_sc_hw_l2_rst = csi_sw_rstz;
        pstCsiDigHandle->reg_sc_hw_l3_rst = csi_sw_rstz;
    }
    pstCsiAnaHandle->reg_sw_rstz = 0;

    pstCsiDigHandle->reg_sc_hw_func_en = csi_sw_rstz;
    pstCsiDigHandle->reg_sc_hw_fsm_rst = 0;
    pstCsiDigHandle->reg_sc_hw_l0_rst = 0;
    pstCsiDigHandle->reg_sc_hw_l1_rst = 0;
    if (usmipi_pad == 0)
    {
        pstCsiDigHandle->reg_sc_hw_l2_rst = 0;
        pstCsiDigHandle->reg_sc_hw_l3_rst = 0;
    }
    pstCsiAnaHandle->reg_sw_rstz = csi_sw_rstz;

    if (usmipi_pad == 2)
        pstCsiDigHandle->reg_dly_over1 = 0;
}

void HAL_CSI_DigSetLaneSelect(u32 usmipi_pad, CsiDataLane_e ch, u32 sel)
{
    volatile DPHYdigCommon_t *pstCsiDigHandle = g_ptDig[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    switch (ch)
    {
    case E_CSI_DATA_LANE_0:
        pstCsiDigHandle->reg_data0_sel_ch = sel;
        break;
    case E_CSI_DATA_LANE_1:
        pstCsiDigHandle->reg_data1_sel_ch = sel;
        break;
    case E_CSI_DATA_LANE_2:
        pstCsiDigHandle->reg_data2_sel_ch = sel;
        break;
    case E_CSI_DATA_LANE_3:
        pstCsiDigHandle->reg_data3_sel_ch = sel;
        break;
    default:
        break;
    }
}

void HAL_CSI_DigEnableDataChannelDeskew(u32 usmipi_pad, CsiOnOff_e csi_en_data_ch, u32 num_lane)
{
    volatile DPHYdigCommon_t *pstCsiDigHandle = g_ptDig[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiDigHandle->reg_en_deskew = csi_en_data_ch;
}

s32 HAL_CSI_ConvertSnrClkId(u32 u32SnrPad, u32 *u32ClkId)
{
    switch (u32SnrPad)
    {
    case 0:
        *u32ClkId = 0;
        break;
    case 2:
        *u32ClkId = 1;
        break;
    default:
        return -2;
    }

    return 0;
}

void HAL_CSI_MacDataLaneEnable(u32 usmipi_pad, CsiDataLane_e csi_data_lane, CsiOnOff_e csi_on_off)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];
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
        pstCsiHandle->reg_lane_en |= u32CsiHalDataLane;
    else
        pstCsiHandle->reg_lane_en &= ~u32CsiHalDataLane;
}

void HAL_CSI_MacVCEn(u32 id, u8 vc_en)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(id)];

    pstCsiHandle->reg_vc_en = vc_en;
}

void HAL_CSI_MacYuv4228bitOutMode(u32 usmipi_pad, CsiYuv4228BitOutMode_e csi_yuv422_8bit_out_mode)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_uy_vy_sel = csi_yuv422_8bit_out_mode;
}

void HAL_CSI_MacUserDef(u32 id, u8 user_def_dt, u8 packet_bit)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(id)];

    pstCsiHandle->reg_sony_udef_raw10 = 0;
    pstCsiHandle->reg_sony_udef_raw12 = 0;
    pstCsiHandle->reg_sony_udef_raw14 = 0;
    pstCsiHandle->reg_sony_udef_raw16 = 0;

    if (user_def_dt == 1)
    {
        pstCsiHandle->reg_sony_udef = 1;
        pstCsiHandle->reg_sony_udef_dt = 0x36;
    }
    else if (user_def_dt == 2)
    {
        pstCsiHandle->reg_sony_udef = 1;
        pstCsiHandle->reg_sony_udef_dt = 0x37;
    }
    else
    {
        pstCsiHandle->reg_sony_udef = 0;
    }

    switch (packet_bit)
    {
    case 10:
        pstCsiHandle->reg_sony_udef_raw10 = 1;
        break;
    case 12:
        pstCsiHandle->reg_sony_udef_raw12 = 1;
        break;
    case 14:
        pstCsiHandle->reg_sony_udef_raw14 = 1;
        break;
    case 16:
        pstCsiHandle->reg_sony_udef_raw16 = 1;
        break;
    default:
        pstCsiHandle->reg_sony_udef_raw10 = 1;
        break;
    }
}

void HAL_CSI_MacVirtualChannelHsyncMode(u32 usmipi_pad, CsiVirtualChannel_e csi_vc, CsiVirtualChannelHsyncMode_e csi_vc_ch_hsync_mode)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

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

void HAL_CSI_MacCkgMac(u32 usmipi_pad, u32 csi_mac_div, u32 csi_mac_gate, CsiClkPolarity_e csi_mac_inv)
{
    volatile CSImacCommon_t *pstCsiHandle;
    u32 value = (csi_mac_gate & 0x1) | ((csi_mac_inv & 0x1) << 1) | ((csi_mac_div & 0x3) << 2);

    pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];
    pstCsiHandle->reg_ckg_csi_mac = value;
    pstCsiHandle->reg_ckg_csi_mac_lptx = value;
    pstCsiHandle->reg_ckg_ns = value;
}

void HAL_CSI_MacMcgMac(u32 usmipi_pad, u8 mac_mcg_disable, u8 mac_mcg_en, u8 mac_mcg_end_mode)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_clk_mac_mcg_disable = mac_mcg_disable;
    pstCsiHandle->reg_sw_clk_mac_mcg_en = mac_mcg_en;
    pstCsiHandle->reg_clk_mac_mcg_end_mode = mac_mcg_end_mode;
}

void HAL_CSI_MacSoftwareReset(u32 id, CsiOnOff_e csi_on_off)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(id)];

    pstCsiHandle->reg_sw_rst = csi_on_off;
}

void HAL_CSI_MacDtEnable(u32 usmipi_pad, u32 csi_dt_en, u32 csi_dt_en_1, u32 csi_dt_en_2)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_dt_en = csi_dt_en;
    pstCsiHandle->reg_dt_en_1 = csi_dt_en_1;
    pstCsiHandle->reg_dt_en_2 = csi_dt_en_2;
    if (csi_dt_en & 0x4)
        (void)pstCsiHandle->reg_embedded_en;

    if ((csi_dt_en_1 & 0x4000) || (csi_dt_en & 0x8000))
        pstCsiHandle->reg_8to16_mode = 1;
    else
        pstCsiHandle->reg_8to16_mode = 0;
}

void HAL_CSI_MacDontCareDt(u32 usmipi_pad, CsiOnOff_e csi_on_off)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_dont_care_dt = csi_on_off;
}

void HAL_CSI_MacHDRType(u32 usmipi_pad, CsiHdrMode_e csi_hdr_mode, CsiOnOff_e csi_on_off)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_lef_num = 0;
    pstCsiHandle->reg_sef0_num = 0;

    if (usmipi_pad == 2)
    {
        switch (csi_hdr_mode)
        {
        case E_CSI_HDR_MODE_SONY_290_326:
            pstCsiHandle->raw_type_u.raw_type_2lane.reg_sony_hdr = csi_on_off;
            if (csi_on_off)
            {
                pstCsiHandle->reg_lef_num = 1;
                pstCsiHandle->reg_sef0_num = 2;
            }
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW8:
            pstCsiHandle->raw_type_u.raw_type_2lane.reg_raw8_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW10:
            pstCsiHandle->raw_type_u.raw_type_2lane.reg_raw10_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW12:
            pstCsiHandle->raw_type_u.raw_type_2lane.reg_raw12_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW16:
            pstCsiHandle->reg_8to16_mode = csi_on_off;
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
            pstCsiHandle->raw_type_u.raw_type_4lane.reg_sony_hdr = csi_on_off;
            if (csi_on_off)
            {
                pstCsiHandle->reg_lef_num = 1;
                pstCsiHandle->reg_sef0_num = 2;
            }
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW8:
            pstCsiHandle->raw_type_u.raw_type_4lane.reg_raw8_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW10:
            pstCsiHandle->raw_type_u.raw_type_4lane.reg_raw10_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW12:
            pstCsiHandle->raw_type_u.raw_type_4lane.reg_raw12_ed = csi_on_off;
            break;
        case E_CSI_HDR_MODE_EMBEDDED_RAW16:
            pstCsiHandle->reg_8to16_mode = csi_on_off;
            break;
        default:
            break;
        }
    }
}

u32 HAL_CSI_MacGetRptIntStatus(u32 usmipi_pad)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    return pstCsiHandle->reg_mac_rpt_int_src;
}

void HAL_CSI_MacMaskRptInt(u32 usmipi_pad, u32 mask)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_mac_rpt_int_mask |= mask;
}

void HAL_CSI_MacClearRptInt(u32 usmipi_pad, u32 clear)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_mac_rpt_int_clr |= clear;
    pstCsiHandle->reg_mac_rpt_int_clr = 0;
    pstCsiHandle->reg_mac_rpt_int_mask &= ~clear;
}

u32 HAL_CSI_MacRptIntMaskGet(u32 usmipi_pad)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    return pstCsiHandle->reg_mac_rpt_int_mask;
}

u32 HAL_CSI_MacRptIntMaskSet(u32 usmipi_pad, u16 mask)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    return pstCsiHandle->reg_mac_rpt_int_mask = mask;
}

u32 HAL_CSI_MacGetErrorIntStatus(u32 usmipi_pad)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    return pstCsiHandle->reg_mac_err_int_src;
}

void HAL_CSI_MacMaskErrorInt(u32 usmipi_pad, u32 mask)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_mac_err_int_mask |= mask;
}

u32 HAL_CSI_MacErrIntMaskGet(u32 usmipi_pad)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    return pstCsiHandle->reg_mac_err_int_mask;
}

void HAL_CSI_MacErrIntMaskSet(u32 usmipi_pad, u32 mask)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_mac_err_int_mask = mask;
}

void HAL_CSI_MacForceErrorInt(u32 usmipi_pad, u32 clear)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_mac_err_int_force |= clear;
}

void HAL_CSI_MacClearErrorInt(u32 usmipi_pad, u32 clear)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_mac_err_int_clr |= clear;
    pstCsiHandle->reg_mac_err_int_clr = 0;
    pstCsiHandle->reg_mac_err_int_mask &= ~clear;
}

void HAL_CSI_MacGetRecvSize(u32 usmipi_pad, u32 *pPixCnt, u32 *pLineCnt, MI_BOOL clearEnable)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    *pLineCnt = pstCsiHandle->reg_image_line_count;
    *pPixCnt = pstCsiHandle->reg_image_pixel_count;

    if (clearEnable)
        pstCsiHandle->reg_image_all_clr = 1;
}

void HAL_CSI_MipiRx22Sel(u32 usmipi_pad, u8 nNum)
{
    volatile MIPIGroup_t *pstCsiHandle = g_ptMipiAtop[0];

    pstCsiHandle->reg_mipi_rx_2_2_sel = nNum;
}

static void _HAL_CSI_AtopRxInit(u32 usmipi_pad, u8 nNumLane)
{
    volatile MIPIGroup_t *atop = g_ptMipiAtop[0];
    volatile DPHYAnaCommon_t *pstCsiAnaHandle = g_ptAna[0];

    atop->reg_pd_txldo = 0;
    pstCsiAnaHandle->reg_lpref_test = 0;

    switch (nNumLane)
    {
    case 2:
        atop->reg_mipi_rx_2_2_sel = 1;
        atop->reg_sel_rxclk = 2;
        break;
    case 4:
        atop->reg_mipi_rx_2_2_sel = 0;
        break;
    default:
        break;
    }
}

void HAL_CSI_AtopPdCh(u32 id, u8 nEn)
{

}

void HAL_CSI_AtopRxInit(u32 usmipi_pad, u8 nNumLane)
{
    _HAL_CSI_AtopRxInit(usmipi_pad, nNumLane);
}

void HAL_CSI_MipiSelRxClk(u32 usmipi_pad, CsiSelectRxClk_e rxclk_sel)
{

}

void HAL_CSI_SetLaneNum(u32 nSNRPadID, u8 nLaneNum)
{
    if (nSNRPadID >= CSI_PAD_NUM || nLaneNum >= CSI_LANE_NUM)
        return;

    g_au8CsiLaneSupportNum[nSNRPadID] = nLaneNum;
}

u8 HAL_CSI_GetLaneNum(u32 nSNRPadID)
{
    if (nSNRPadID >= CSI_PAD_NUM)
        return 0;

    return g_au8CsiLaneSupportNum[nSNRPadID];
}

s32 HAL_CSI_ConvertCsiClk(CUS_CSI_CLK eClk, u32 *u32Clk)
{
    s32 ret = 0;

    switch (eClk)
    {
    case CUS_CSI_CLK_432M:
    case CUS_CSI_CLK_384M:
        *u32Clk = 432000;
        break;
    case CUS_CSI_CLK_320M:
        *u32Clk = 320000;
        break;
    case CUS_CSI_CLK_288M:
    case CUS_CSI_CLK_240M:
    case CUS_CSI_CLK_216M:
        *u32Clk = 288000;
        break;
    case CUS_CSI_CLK_172M:
        *u32Clk = 172000;
        break;
    case CUS_CSI_CLK_DISABLE:
        *u32Clk = 0;
        break;
    default:
        *u32Clk = 0;
        ret = -2;
        break;
    }

    return ret;
}

void HAL_CSI_RegInit(u32 usmipi_pad)
{
}

void HAL_CSI_RegUninit(u32 usmipi_pad)
{
}

s32 HAL_CSI_Dummy(void)
{
    return 0;
}

u32 HAL_CSI_SetAnaLaneSwap(u32 usmipi_pad, u32 lane_num, unsigned char *swap)
{
    int i;

    if (usmipi_pad >= CSI_PAD_NUM || lane_num >= CSI_LANE_NUM)
        return 0;

    for (i = 0; i < lane_num + 1; i++)
        g_au32CsiAnaLanePnSwap[usmipi_pad][i] = swap[i];

    return 0;
}

u32 HAL_CSI_SetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect)
{
    int i;

    if (usmipi_pad >= CSI_PAD_NUM || lane_num >= CSI_LANE_NUM)
        return 0;

    for (i = 0; i < lane_num + 1; i++)
        g_au32CsiAnaLaneSelect[usmipi_pad][i] = laneselect[i];

    return 0;
}

static u32 _HAL_CSI_GetLaneSelect(u32 usmipi_pad, u32 lane_idx)
{
    u32 laneNumUsed;
    u32 value = 0;

    if (usmipi_pad >= CSI_PAD_NUM)
        return 0xff;

    laneNumUsed = g_au8CsiLaneSupportNum[usmipi_pad];
    if (laneNumUsed == 2)
    {
        if (lane_idx <= 2)
            value = 2 - g_au32CsiAnaLaneSelect[usmipi_pad][lane_idx];
    }
    else if (laneNumUsed == 4)
    {
        if (lane_idx <= 4)
            value = 5 - g_au32CsiAnaLaneSelect[usmipi_pad][lane_idx];
    }

    return value;
}

static u32 _HAL_CSI_GetLaneSwap(u32 usmipi_pad, u32 lane_idx)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return 0;

    return 1 - g_au32CsiAnaLanePnSwap[usmipi_pad][lane_idx];
}

void HAL_CSI_HwReset(u32 usmipi_pad)
{
    HAL_CSI_AnaDigSoftwareReset(usmipi_pad, E_CSI_ENABLE);
    HAL_CSI_AnaPowerDownLptxVreg(usmipi_pad, 0);
    HAL_CSI_AnaDynGatingClkNsEnable(usmipi_pad, E_CSI_DISABLE);
    HAL_CSI_AnaPdHsMode(usmipi_pad, E_CSI_DISABLE);
    HAL_CSI_AnaPdWholeDphyAnalog(usmipi_pad, E_CSI_DISABLE);
    HAL_CSI_AnaHsRxTxAttribute(usmipi_pad, 0, 0, 0xf);
    HAL_CSI_AnaTestModeEnable(usmipi_pad, 1);
}

void HAL_CSI_MacMcgDelayConfig(u32 usmipi_pad, u8 hs_mcg_delay_en, u8 hs_mcg_delay)
{
    volatile CSImacCommon_t *pstCsiHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(usmipi_pad)];

    pstCsiHandle->reg_clk_mac_mcg_end_delay = hs_mcg_delay;
    pstCsiHandle->reg_clk_mac_mcg_end_delay_en = hs_mcg_delay_en;
}

void HAL_CSI_MacInit(u32 usmipi_pad)
{
    int ch;

    HAL_CSI_MacCkgMac(usmipi_pad, 0, 0, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
    HAL_CSI_MacMcgMac(usmipi_pad, 1, 0, 0);
    HAL_CSI_MacMcgDelayConfig(usmipi_pad, 1, 0xf);
    HAL_CSI_MacDontCareDt(usmipi_pad, E_CSI_DISABLE);

    for (ch = E_CSI_VIRTUAL_CHANNEL_0; ch < E_CSI_VIRTUAL_CHANNEL_4; ch++)
        HAL_CSI_MacVirtualChannelHsyncMode(usmipi_pad, ch, E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
}

void HAL_CSI_AnaLaneInit(u32 usmipi_pad)
{
    int ch;
    u32 u32LpClk;
    u32 u32LpD0;
    u32 u32LpD1;
    u32 u32LpD2;
    u32 u32LpD3;

    HAL_CSI_AnaSkipHsInHSRXMode(usmipi_pad, 0x13, 0xb13);
    HAL_CSI_AnaHsRxTxAttribute(usmipi_pad, 0, 0, 0xf);
    HAL_CSI_AnaMCGConfig(usmipi_pad, 1, 0, 0);

    u32LpClk = _HAL_CSI_GetLaneSelect(usmipi_pad, 0);
    u32LpD0 = _HAL_CSI_GetLaneSelect(usmipi_pad, 1);
    u32LpD1 = _HAL_CSI_GetLaneSelect(usmipi_pad, 2);
    u32LpD2 = _HAL_CSI_GetLaneSelect(usmipi_pad, 3);
    u32LpD3 = _HAL_CSI_GetLaneSelect(usmipi_pad, 4);
    HAL_CSI_AnaLpAttribute(usmipi_pad, u32LpClk, u32LpD0, u32LpD1, u32LpD2, u32LpD3);

    for (ch = E_CSI_CHANNEL_0; ch < E_CSI_CHANNEL_MAX; ch++)
    {
        HAL_CSI_AnaSetHsTxPolarity(usmipi_pad, ch, _HAL_CSI_GetLaneSwap(usmipi_pad, ch));
        HAL_CSI_AnaSetLaneSelect(usmipi_pad, ch, E_CSI_DISABLE, 0, _HAL_CSI_GetLaneSelect(usmipi_pad, ch), E_CSI_DISABLE);
        HAL_CSI_AnaSetLpRxEnable(usmipi_pad, ch, E_CSI_DISABLE, E_CSI_ENABLE);
        HAL_CSI_AnaSetHsRxData(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, ch), E_CSI_DISABLE, E_CSI_ENABLE);
    }

    for (ch = E_CSI_DATA_LANE_0; ch < E_CSI_DATA_LANE_4; ch++)
        HAL_CSI_MacDataLaneEnable(usmipi_pad, ch, E_CSI_DISABLE);
}

void HAL_CSI_AnaSetLane(u32 usmipi_pad, u16 lane)
{
    int ch;
    int nRXLaneMode;
    u32 mipiPadRev;

    nRXLaneMode = HAL_CSI_GetLaneNum(usmipi_pad);

    HAL_CSI_AtopRxInit(usmipi_pad, nRXLaneMode);

    mipiPadRev = HAL_CSI_GetLaneNum(0);

    if ((mipiPadRev == 2 && usmipi_pad == 2) || (mipiPadRev != 2 && usmipi_pad == 0))
    {
        for (ch = 0; ch < 5; ch++)
        {
            HAL_CSI_AnaSetLpRxEnable(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, ch), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_AnaSetHsRxData(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, ch), E_CSI_DISABLE, E_CSI_DISABLE);
        }

        HAL_CSI_MacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_0, E_CSI_ENABLE);

        if (nRXLaneMode == 2)
        {
            HAL_CSI_DigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_0, 0);
            HAL_CSI_DigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_1, 1);
            HAL_CSI_DigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_2, 3);
            HAL_CSI_DigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_3, 2);
        }

        if (lane >= 1)
        {
            HAL_CSI_MacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_0, E_CSI_ENABLE);
            HAL_CSI_AnaSetLpRxEnable(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_AnaSetHsRxData(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_AnaSetLpRxEnable(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_AnaSetHsRxData(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
        }

        if (lane >= 2)
        {
            HAL_CSI_MacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_1, E_CSI_ENABLE);
            HAL_CSI_AnaSetLpRxEnable(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_AnaSetHsRxData(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_AnaSetLpRxEnable(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_AnaSetHsRxData(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_DigEnableDataChannelDeskew(usmipi_pad, E_CSI_ENABLE, 2);
        }

        if (lane >= 4)
        {
            for (ch = 2; ch < 4; ch++)
            {
                HAL_CSI_MacDataLaneEnable(usmipi_pad, ch, E_CSI_ENABLE);
                HAL_CSI_AnaSetLpRxEnable(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, ch), E_CSI_DISABLE, E_CSI_DISABLE);
                HAL_CSI_AnaSetHsRxData(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, ch), E_CSI_DISABLE, E_CSI_DISABLE);
            }
            HAL_CSI_AnaSetLpRxEnable(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 4), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_AnaSetHsRxData(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 4), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_DigEnableDataChannelDeskew(usmipi_pad, E_CSI_ENABLE, 4);
        }
    }
    else if (usmipi_pad == 0 || usmipi_pad == 2)
    {
        if (lane >= 1)
        {
            HAL_CSI_MipiRx22Sel(usmipi_pad, 1);
            for (ch = 0; ch < 2; ch++)
            {
                HAL_CSI_AnaSetLpRxEnable(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, ch), E_CSI_DISABLE, E_CSI_DISABLE);
                HAL_CSI_AnaSetHsRxData(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, ch), E_CSI_DISABLE, E_CSI_DISABLE);
            }
            HAL_CSI_MacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_0, E_CSI_ENABLE);
        }

        if (lane >= 2)
        {
            HAL_CSI_AnaSetLpRxEnable(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_AnaSetHsRxData(usmipi_pad, _HAL_CSI_GetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HAL_CSI_DigEnableDataChannelDeskew(usmipi_pad, E_CSI_ENABLE, 2);
            HAL_CSI_DigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_0, 1);
            HAL_CSI_DigSetLaneSelect(usmipi_pad, E_CSI_DATA_LANE_1, 0);
            HAL_CSI_MacDataLaneEnable(usmipi_pad, E_CSI_DATA_LANE_1, E_CSI_ENABLE);
        }
    }
}

int HAL_CSI_ShowLaneInfo(void *m, u32 nSNRPadID)
{
    if (nSNRPadID >= CSI_PAD_NUM)
        return 0;

    CamProcSeqPrintf(m, "lanenum:%d lane[%d %d %d %d %d] swap[%d %d %d %d %d]\n", HAL_CSI_GetLaneNum(nSNRPadID),
                     _HAL_CSI_GetLaneSelect(nSNRPadID, 0), _HAL_CSI_GetLaneSelect(nSNRPadID, 1), _HAL_CSI_GetLaneSelect(nSNRPadID, 2),
                     _HAL_CSI_GetLaneSelect(nSNRPadID, 3), _HAL_CSI_GetLaneSelect(nSNRPadID, 4), _HAL_CSI_GetLaneSwap(nSNRPadID, 0),
                     _HAL_CSI_GetLaneSwap(nSNRPadID, 1), _HAL_CSI_GetLaneSwap(nSNRPadID, 2), _HAL_CSI_GetLaneSwap(nSNRPadID, 3),
                     _HAL_CSI_GetLaneSwap(nSNRPadID, 4));

    return 0;
}

void HAL_CSI_SetPatGen(u32 u32mipi_pad, u32 u32lane_num, CsiPatGenCfg_t tCsiPatgenCfg, u8 u8Enable)
{
    volatile DPHYdigCommon_t *pstCsiDigHandle = g_ptDig[HAL_CSI_GetBankIDbySnrPad(u32mipi_pad)];
    volatile CSImacCommon_t *pstCsiMacHandle = g_ptMac[HAL_CSI_GetBankIDbySnrPad(u32mipi_pad)];

    if (u8Enable)
    {
        pstCsiDigHandle->reg_pgen_raw12 = tCsiPatgenCfg.u16DataPrec;
        pstCsiDigHandle->reg_pgen_hnum = tCsiPatgenCfg.u16Width;
        pstCsiDigHandle->reg_pgen_vnum = tCsiPatgenCfg.u16Height;
        pstCsiDigHandle->reg_pgen_hblank = tCsiPatgenCfg.u16Hblank;
        pstCsiDigHandle->reg_pgen_vblank = tCsiPatgenCfg.u16Vblank;

        switch (u32lane_num)
        {
        case 2:
            pstCsiDigHandle->reg_pgen_lane_num = 0;
            break;
        case 4:
            pstCsiDigHandle->reg_pgen_lane_num = 1;
            break;
        case 8:
            pstCsiDigHandle->reg_pgen_lane_num = 2;
            break;
        default:
            break;
        }

        pstCsiMacHandle->reg_sot_sel = 0;
    }
    else
    {
        pstCsiMacHandle->reg_sot_sel = 1;
    }

    pstCsiDigHandle->reg_pgen_start = u8Enable;
}
