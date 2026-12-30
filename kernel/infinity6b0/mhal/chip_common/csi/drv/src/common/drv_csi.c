#include "../../pub/drv_csi.h"
#include "../../../hal/infinity6b0/pub/hal_csi.h"
#include "../../inc/csi_log.h"
#include "cam_os_wrapper.h"

void Drv_CSISetClkDiv_Mac(unsigned int usmipi_pad, CSI_CLK_DIV_e csi_mac_div, unsigned int gate, unsigned int inv);
void Drv_CSISetClkDiv_Lptx(unsigned int usmipi_pad, CSI_CLK_DIV_e csi_lptx_div, unsigned int gate, unsigned int inv);
void Drv_CSISetClkDiv_Ns(unsigned int usmipi_pad, CSI_CLK_DIV_e csi_ns_div, unsigned int gate, unsigned int inv);
void Drv_CSISelectFreq(unsigned int usmipi_pad, CSI_CLK_e freq, unsigned int gate, unsigned int inv);
int Drv_CSISetClk(unsigned int usmipi_pad, unsigned int clk);
int Drv_CSISetLane(unsigned int usmipi_pad, short unsigned int lane, unsigned char bon_off);
void Drv_CSISetVC0HSMode(short unsigned int usmipi_pad, CSI_VIRTUAL_CHANNEL_e virtual_ch_num, short unsigned int hs_mode);
int Drv_CSISetLongPacket(unsigned int usmipi_pad, short unsigned int ctl_cfg0_15, short unsigned int ctl_cfg16_31, short unsigned int ctl_cfg32_47);
int Drv_CSISetClkDataSkip(unsigned int usmipi_pad, unsigned char rx_clk_skip_ns, unsigned char rx_data_skip_ns);
int Drv_CSISetHDRMode(short unsigned int usmipi_pad, CSI_HDR_MODE_e csi_hdr_mode, unsigned char bon_off);
int Drv_CSIQueryLaneNum(unsigned int usmipi_pad, unsigned char *lane_num);
void Drv_CSIShowInts(void);
int Drv_CSIInit(unsigned int id);
int Drv_CSIUinit(unsigned int id);

void HalCsiMac_CkgMac(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac_CkgMacLptx(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiMac_CkgNs(unsigned int id, unsigned int csi_mac_div, unsigned int csi_mac_gate, CSI_CLK_POLARITY_e csi_mac_inv);
void HalCsiDig_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_sw_rstz);
void HalCsiAna_SoftwareReset(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_PowerDown_LPTX_VREG(unsigned int id, unsigned int csi_pd_lptx_vreg);
void HalCsiAna_DynGatingClkNsEnable(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_PdHsMode(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_PdWholeDphyAnalog(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiAna_HsRxTxAttribute(unsigned int id, unsigned int csi_ckg_rx_hs_short, unsigned int csi_ckg_rx_hs_nor, unsigned int csi_ckg_bist_tx);
void HalCsiAna_LpAttribute(unsigned int id, unsigned int csi_ckg_rx_lp_clk, unsigned int csi_ckg_rx_lp_d0, unsigned int csi_ckg_rx_lp_d1);
void HalCsiAna_TestModeEnable(unsigned int id, unsigned char uEnable);
void HalCsiAna_SetLP_RXEnable(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_lprx_en, CSI_ONOFF_e csi_sw_lprx_en);
void HalCsiAna_SetHsRxData(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_sw_hsrx_en, CSI_ONOFF_e csi_en_sw_hsrx_en);
void HalCsiMac_DontCareDt(unsigned int id, CSI_ONOFF_e csi_on_off);
void HalCsiMac_VirtualChannelHsyncMode(unsigned int id, CSI_VIRTUAL_CHANNEL_e csi_vc, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e csi_vc_ch_hsync_mode);
void HalCsiAna_SkipHsInHSRXMode(unsigned int id, unsigned int csi_rx_clk_skip_ns, unsigned int csi_rx_data_skip_ns);
void HalCsiMac_DataLaneEnable(unsigned int id, CSI_DATA_LANE_e csi_data_lane, CSI_ONOFF_e csi_on_off);
void HalCsiAna_SetHsTxPolarity(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_ds_pol);
void HalCsiAna_SetLaneSelect(unsigned int id, CSI_CHANNEL_e csi_data_ch, CSI_ONOFF_e csi_en_sw_ch_lanesel, unsigned int csi_sw_ch_lanesel, unsigned int csi_ch_dat_sel, CSI_ONOFF_e csi_ch_hs_ml_swap);
void HalCsiMac_DtEnable(unsigned int id, unsigned int csi_dt_en, unsigned int csi_dt_en_1, unsigned int csi_dt_en_2);
void HalCsiMac_HDRType(unsigned int id, CSI_HDR_MODE_e csi_hdr_mode, CSI_ONOFF_e csi_on_off);

void Drv_CSISetClkDiv_Mac(unsigned int usmipi_pad, CSI_CLK_DIV_e csi_mac_div, unsigned int gate, unsigned int inv)
{
    if (usmipi_pad == 0)
    {
        HalCsiMac4Lane_CkgMac(0,csi_mac_div,gate,inv);
        return;
    }
}

void Drv_CSISetClkDiv_Lptx(unsigned int usmipi_pad, CSI_CLK_DIV_e csi_lptx_div, unsigned int gate, unsigned int inv)
{
    if (usmipi_pad == 0)
    {
        HalCsiMac4Lane_CkgMacLptx(0,csi_lptx_div,gate,inv);
        return;
    }
}

void Drv_CSISetClkDiv_Ns(unsigned int usmipi_pad, CSI_CLK_DIV_e csi_ns_div, unsigned int gate, unsigned int inv)
{
    if (usmipi_pad == 0)
    {
        HalCsiMac4Lane_CkgNs(0,csi_ns_div,gate,inv);
        return;
    }
}

void Drv_CSISelectFreq(unsigned int usmipi_pad, CSI_CLK_e freq, unsigned int gate, unsigned int inv)
{
    HalClkGen_SelectMacLptxFreq(usmipi_pad, freq, gate, inv);
    HalClkGen_SelectMacFreq(usmipi_pad, freq, gate, inv);
    HalClkGen_SelectNsFreq(usmipi_pad, freq, gate, inv);
}

int Drv_CSISetClk(unsigned int usmipi_pad, unsigned int clk)
{
    CSI_CLK_e eClk;

    if (HalCsiConvertCsiClk(clk, &eClk) != 0)
    {
        CSI_ERR("[%s] Not supported CSI CLK %d\n", __func__, clk);
        return -2;
    }

    switch (eClk)
    {
    case CSI_CLK_DISABLE:
        Drv_CSISetClkDiv_Mac(usmipi_pad, CSI_CLK_DIV_1, 1, 0);
        Drv_CSISetClkDiv_Lptx(usmipi_pad, CSI_CLK_DIV_1, 1, 0);
        Drv_CSISetClkDiv_Ns(usmipi_pad, CSI_CLK_DIV_1, 1, 0);
        Drv_CSISelectFreq(usmipi_pad, CSI_CLK_216M, 1, 0);
        break;
    case CSI_CLK_216M:
        Drv_CSISetClkDiv_Mac(usmipi_pad, CSI_CLK_DIV_1, 0, 0);
        Drv_CSISetClkDiv_Lptx(usmipi_pad, CSI_CLK_DIV_1, 0, 0);
        Drv_CSISetClkDiv_Ns(usmipi_pad, CSI_CLK_DIV_1, 0, 0);
        Drv_CSISelectFreq(usmipi_pad, CSI_CLK_216M, 0, 0);
        break;
    default:
        CSI_ERR("[%s] Not implemented CSI CLK %d\n", __func__, eClk);
        return -2;
    }

    return 0;
}

int Drv_CSISetLane(unsigned int usmipi_pad, short unsigned int lane, unsigned char bon_off)
{
    if (usmipi_pad != 0)
    {
        if (usmipi_pad != 2)
        {
            return 0;
        }
        if (lane == 1)
        {
            HalCsiRx22Sel(1);
        }
        else
        {
            if (lane != 2)
            {
                return 0;
            }
            HalCsiRx22Sel(1);
        }
        HalCsiSelRxClk(2);
        return 0;
    }
    if (lane == 2)
    {
        HalCsiDig4Lane_SoftwareReset(0,CSI_ENABLE);
        HalCsiAna4Lane_SoftwareReset(0,CSI_ENABLE);
        HalCsiAna4Lane_PowerDown_LPTX_VREG(0,0);
        HalCsiAna4Lane_DynGatingClkNsEnable(0,CSI_DISABLE);
        HalCsiAna4Lane_PdHsMode(0,CSI_DISABLE);
        HalCsiAna4Lane_PdWholeDphyAnalog(0,CSI_DISABLE);
        HalCsiAna4Lane_HsRxTxAttribute(0,0,0,0);
        HalCsiAna4Lane_LpAttribute(0,8,0,4,0,0);
        HalCsiAna4Lane_TestModeEnable(0,1);
        HalCsiAna4Lane_SetLP_RXEnable(0,g_CSILaneSelect[0][3],CSI_DISABLE,CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(0,g_CSILaneSelect[0][4],CSI_DISABLE,CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(0,g_CSILaneSelect[0][3],CSI_DISABLE,CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(0,g_CSILaneSelect[0][4],CSI_DISABLE,CSI_ENABLE);
        HalCsiMac4Lane_CkgMac(0,0,0,CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_CkgMacLptx(0,0,0,CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_CkgNs(0,0,0,CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_DontCareDt(0,CSI_DISABLE);
        HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_0,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_1,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_2,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_3,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiAna4Lane_SkipHsInHSRXMode(0,0x13,0x13);
        HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_0,CSI_ENABLE);
        HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_1,CSI_ENABLE);
        HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_2,CSI_DISABLE);
        HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_3,CSI_DISABLE);
        HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_0,g_CSILanePNSwap[0][0]);
        HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_1,g_CSILanePNSwap[0][1]);
        HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_2,g_CSILanePNSwap[0][2]);
        HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_3,g_CSILanePNSwap[0][3]);
        HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_4,g_CSILanePNSwap[0][4]);
        HalCsiAna4Lane_LpAttribute (0,g_CSILaneSelect[0][0],g_CSILaneSelect[0][1],g_CSILaneSelect[0][2],0,0);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_0,CSI_DISABLE,0,g_CSILaneSelect[0][0],CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_1,CSI_DISABLE,0,g_CSILaneSelect[0][1],CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_2,CSI_DISABLE,0,g_CSILaneSelect[0][2],CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_3,CSI_DISABLE,0,g_CSILaneSelect[0][3],CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_4,CSI_DISABLE,0,g_CSILaneSelect[0][4],CSI_DISABLE);
        if (g_MipiMode != 2)
        {
            return 0;
        }
        HalCsiAna4Lane_LpAttribute(0,2,1,3,0,0);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_0,CSI_DISABLE,0,2,CSI_DISABLE);
    }
    else
    {
        if (lane == 4)
        {
            HalCsiDig4Lane_SoftwareReset(0,CSI_ENABLE);
            HalCsiAna4Lane_SoftwareReset(0,CSI_ENABLE);
            HalCsiAna4Lane_PowerDown_LPTX_VREG(0,0);
            HalCsiAna4Lane_DynGatingClkNsEnable(0,CSI_DISABLE);
            HalCsiAna4Lane_PdHsMode(0,CSI_DISABLE);
            HalCsiAna4Lane_PdWholeDphyAnalog(0,CSI_DISABLE);
            HalCsiAna4Lane_HsRxTxAttribute(0,0,0,0);
            HalCsiAna4Lane_LpAttribute(0,8,0,4,0,0);
            HalCsiAna4Lane_TestModeEnable(0,1);
            HalCsiAna4Lane_SetLP_RXEnable(0,g_CSILaneSelect[0][2],CSI_DISABLE,CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(0,g_CSILaneSelect[0][3],CSI_DISABLE,CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(0,g_CSILaneSelect[0][4],CSI_DISABLE,CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0,g_CSILaneSelect[0][2],CSI_DISABLE,CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0,g_CSILaneSelect[0][3],CSI_DISABLE,CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0,g_CSILaneSelect[0][4],CSI_DISABLE,CSI_DISABLE);
            HalCsiMac4Lane_CkgMac(0,0,0,CSI_CLK_POLARITY_HIGH_ACTIVE);
            HalCsiMac4Lane_CkgMacLptx(0,0,0,CSI_CLK_POLARITY_HIGH_ACTIVE);
            HalCsiMac4Lane_CkgNs(0,0,0,CSI_CLK_POLARITY_HIGH_ACTIVE);
            HalCsiMac4Lane_DontCareDt(0,CSI_DISABLE);
            HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_0,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
            HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_1,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
            HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_2,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
            HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_3,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
            HalCsiAna4Lane_SkipHsInHSRXMode(0,0x13,0x13);
            HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_0,CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_1,CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_2,CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_3,CSI_ENABLE);
            HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_0,g_CSILanePNSwap[0][0]);
            HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_1,g_CSILanePNSwap[0][1]);
            HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_2,g_CSILanePNSwap[0][2]);
            HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_3,g_CSILanePNSwap[0][3]);
            HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_4,g_CSILanePNSwap[0][4]);
            HalCsiAna4Lane_LpAttribute (0,g_CSILaneSelect[0][0],g_CSILaneSelect[0][1],g_CSILaneSelect[0][2],0,0);
            HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_0,CSI_DISABLE,0,g_CSILaneSelect[0][0],CSI_DISABLE);
            HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_1,CSI_DISABLE,0,g_CSILaneSelect[0][1],CSI_DISABLE);
            HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_2,CSI_DISABLE,0,g_CSILaneSelect[0][2],CSI_DISABLE);
            HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_3,CSI_DISABLE,0,g_CSILaneSelect[0][3],CSI_DISABLE);
            HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_4,CSI_DISABLE,0,g_CSILaneSelect[0][4],CSI_DISABLE);
            return 0;
        }
        if (lane != 1)
        {
            return 0;
        }
        HalCsiDig4Lane_SoftwareReset(0,CSI_ENABLE);
        HalCsiAna4Lane_SoftwareReset(0,CSI_ENABLE);
        HalCsiAna4Lane_PowerDown_LPTX_VREG(0,0);
        HalCsiAna4Lane_DynGatingClkNsEnable(0,CSI_DISABLE);
        HalCsiAna4Lane_PdHsMode(0,CSI_DISABLE);
        HalCsiAna4Lane_PdWholeDphyAnalog(0,CSI_DISABLE);
        HalCsiAna4Lane_HsRxTxAttribute(0,0,0,0);
        HalCsiAna4Lane_LpAttribute(0,8,0,4,0,0);
        HalCsiAna4Lane_TestModeEnable(0,1);
        HalCsiAna4Lane_SetLP_RXEnable(0,g_CSILaneSelect[0][2],CSI_DISABLE,CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(0,g_CSILaneSelect[0][3],CSI_DISABLE,CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(0,g_CSILaneSelect[0][4],CSI_DISABLE,CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(0,g_CSILaneSelect[0][2],CSI_DISABLE,CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(0,g_CSILaneSelect[0][3],CSI_DISABLE,CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(0,g_CSILaneSelect[0][4],CSI_DISABLE,CSI_ENABLE);
        HalCsiMac4Lane_CkgMac(0,0,0,CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_CkgMacLptx(0,0,0,CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_CkgNs(0,0,0,CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_DontCareDt(0,CSI_DISABLE);
        HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_0,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_1,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_2,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode (0,CSI_VIRTUAL_CHANNEL_3,CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiAna4Lane_SkipHsInHSRXMode(0,0x13,0x13);
        HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_0,CSI_ENABLE);
        HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_1,CSI_DISABLE);
        HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_2,CSI_DISABLE);
        HalCsiMac4Lane_DataLaneEnable(0,CSI_DATA_LANE_3,CSI_DISABLE);
        HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_0,g_CSILanePNSwap[0][0]);
        HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_1,g_CSILanePNSwap[0][1]);
        HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_2,g_CSILanePNSwap[0][2]);
        HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_3,g_CSILanePNSwap[0][3]);
        HalCsiAna4Lane_SetHsTxPolarity(0,CSI_CHANNEL_4,g_CSILanePNSwap[0][4]);
        HalCsiAna4Lane_LpAttribute (0,g_CSILaneSelect[0][0],g_CSILaneSelect[0][1],g_CSILaneSelect[0][2],0,0);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_0,CSI_DISABLE,0,g_CSILaneSelect[0][0],CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_1,CSI_DISABLE,0,g_CSILaneSelect[0][1],CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_2,CSI_DISABLE,0,g_CSILaneSelect[0][2],CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_3,CSI_DISABLE,0,g_CSILaneSelect[0][3],CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_4,CSI_DISABLE,0,g_CSILaneSelect[0][4],CSI_DISABLE);
        if (g_MipiMode != 2)
        {
            return 0;
        }
        HalCsiAna4Lane_LpAttribute(0,2,1,3,0,0);
        HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_0,CSI_DISABLE,0,2,CSI_DISABLE);
    }
    HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_1,CSI_DISABLE,0,1,CSI_DISABLE);
    HalCsiAna4Lane_SetLaneSelect(0,CSI_CHANNEL_2,CSI_DISABLE,0,3,CSI_DISABLE);
    HalCsiAna4Lane_SetLP_RXEnable(0,CSI_CHANNEL_0,CSI_DISABLE,CSI_ENABLE);
    HalCsiAna4Lane_SetLP_RXEnable(0,CSI_CHANNEL_1,CSI_DISABLE,CSI_DISABLE);
    HalCsiAna4Lane_SetLP_RXEnable(0,CSI_CHANNEL_2,CSI_DISABLE,CSI_DISABLE);
    HalCsiAna4Lane_SetLP_RXEnable(0,CSI_CHANNEL_3,CSI_DISABLE,CSI_DISABLE);
    HalCsiAna4Lane_SetLP_RXEnable(0,CSI_CHANNEL_4,CSI_DISABLE,CSI_ENABLE);
    HalCsiAna4Lane_SetHsRxData(0,CSI_CHANNEL_0,CSI_DISABLE,CSI_ENABLE);
    HalCsiAna4Lane_SetHsRxData(0,CSI_CHANNEL_1,CSI_DISABLE,CSI_DISABLE);
    HalCsiAna4Lane_SetHsRxData(0,CSI_CHANNEL_2,CSI_DISABLE,CSI_DISABLE);
    HalCsiAna4Lane_SetHsRxData(0,CSI_CHANNEL_3,CSI_DISABLE,CSI_DISABLE);
    HalCsiAna4Lane_SetHsRxData(0,CSI_CHANNEL_4,CSI_DISABLE,CSI_ENABLE);
    return 0;
}

void Drv_CSISetVC0HSMode(short unsigned int usmipi_pad, CSI_VIRTUAL_CHANNEL_e virtual_ch_num, short unsigned int hs_mode)
{
    if (usmipi_pad == 0)
    {
        HalCsiMac4Lane_VirtualChannelHsyncMode(0,virtual_ch_num,(u32)hs_mode);
        return;
    }
}

int Drv_CSISetLongPacket(unsigned int usmipi_pad, short unsigned int ctl_cfg0_15, short unsigned int ctl_cfg16_31, short unsigned int ctl_cfg32_47)
{
    if (usmipi_pad == 0)
    {
        HalCsiMac4Lane_DtEnable(0,(u32)ctl_cfg0_15,(u32)ctl_cfg16_31,(u32)ctl_cfg32_47);
    }
    return 0;
}

int Drv_CSISetClkDataSkip(unsigned int usmipi_pad, unsigned char rx_clk_skip_ns, unsigned char rx_data_skip_ns)
{
    if (usmipi_pad == 0)
    {
        HalCsiAna4Lane_SkipHsInHSRXMode(0,(u32)rx_clk_skip_ns,(u32)rx_data_skip_ns);
    }
    return 0;
}

int Drv_CSISetHDRMode(short unsigned int usmipi_pad, CSI_HDR_MODE_e csi_hdr_mode, unsigned char bon_off)
{
    if (usmipi_pad == 0)
    {
        HalCsiMac4Lane_HDRType(0,csi_hdr_mode,(u32)bon_off);
    }
    return 0;
}

int Drv_CSIQueryLaneNum(unsigned int usmipi_pad, unsigned char *lane_num)
{
    u8 uVar1;

    if (usmipi_pad != 0)
    {
        *lane_num = 0;
    }
    else
    {
        uVar1 = HalCsiGetLaneNum(0);
        *lane_num = uVar1;
    }
    return 0;
}

void Drv_CSIShowInts(void)
{
}

int Drv_CSIInit(unsigned int id)
{
    HalCsi_RegInit(id);
    return 0;
}

int Drv_CSIUinit(unsigned int id)
{
    HalCsi_RegUninit(id);
    return 0;
}
