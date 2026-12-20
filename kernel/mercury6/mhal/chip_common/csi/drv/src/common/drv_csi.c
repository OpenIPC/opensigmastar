#include "cam_os_wrapper.h"
#include "../../pub/drv_csi.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_csi2_mac_2lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_csi2_mac_4lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_ana_2lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_ana_4lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_dig_2lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_dig_4lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_csi2_mipi0.h"
#include "../../../hal/mercury6/pub/hal_csi.h"
#include "../../inc/csi_log.h"

void Drv_CSISetClkDiv_Mac(u32 usmipi_pad, CSI_CLK_DIV_e csi_mac_div, u32 gate, u32 inv);
void Drv_CSISetClkDiv_Lptx(u32 usmipi_pad, CSI_CLK_DIV_e csi_lptx_div, u32 gate, u32 inv);
void Drv_CSISetClkDiv_Ns(u32 usmipi_pad, CSI_CLK_DIV_e csi_ns_div, u32 gate, u32 inv);
void Drv_CSISelectFreq(u32 usmipi_pad, CSI_CLK_e freq, u32 gate, u32 inv);
int Drv_CSISetClk(u32 usmipi_pad, u32 clk);
static inline u32 Drv_CSIGetLaneSwap(u32 usmipi_pad, u32 lane_idx);
static inline u32 Drv_CSIGetLaneSelect(u32 usmipi_pad, u32 lane_idx);
int Drv_CSISetLane(u32 usmipi_pad, u16 lane, u8 bon_off);
void Drv_CSISetVC0HSMode(u16 usmipi_pad, CSI_VIRTUAL_CHANNEL_e virtual_ch_num, u16 hs_mode);
int Drv_CSISetLongPacket(u32 usmipi_pad, u16 ctl_cfg0_15, u16 ctl_cfg16_31, u16 ctl_cfg32_47);
int Drv_CSISetClkDataSkip(u32 usmipi_pad, u8 rx_clk_skip_ns, u8 rx_data_skip_ns);
int Drv_CSISetHDRMode(u16 usmipi_pad, CSI_HDR_MODE_e csi_hdr_mode, u8 bon_off);
int Drv_CSISetYUVOrderSwap(u32 usmipi_pad, u8 swap);
s32 Drv_CSIQueryLaneNum(u32 usmipi_pad, u8 *lane_num);
void Drv_CSIShowInts(void);
int Drv_CSIInit(u32 id);
int Drv_CSIUinit(u32 id);

void Drv_CSISetClkDiv_Mac(u32 usmipi_pad, CSI_CLK_DIV_e csi_mac_div, u32 gate, u32 inv)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4Lane_CkgMac(0, csi_mac_div, gate, inv);
        break;
    case 1:
        HalCsiMac4Lane_CkgMac(1, csi_mac_div, gate, inv);
        break;
    case 2:
        HalCsiMac_CkgMac(0, csi_mac_div, gate, inv);
        break;
    case 3:
        HalCsiMac_CkgMac(1, csi_mac_div, gate, inv);
        break;
    default:
        break;
    }
}

void Drv_CSISetClkDiv_Lptx(u32 usmipi_pad, CSI_CLK_DIV_e csi_lptx_div, u32 gate, u32 inv)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4Lane_CkgMacLptx(0, csi_lptx_div, gate, inv);
        break;
    case 1:
        HalCsiMac4Lane_CkgMacLptx(1, csi_lptx_div, gate, inv);
        break;
    case 2:
        HalCsiMac_CkgMacLptx(0, csi_lptx_div, gate, inv);
        break;
    case 3:
        HalCsiMac_CkgMacLptx(1, csi_lptx_div, gate, inv);
        break;
    default:
        break;
    }
}

void Drv_CSISetClkDiv_Ns(u32 usmipi_pad, CSI_CLK_DIV_e csi_ns_div, u32 gate, u32 inv)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4Lane_CkgNs(0, csi_ns_div, gate, inv);
        break;
    case 1:
        HalCsiMac4Lane_CkgNs(1, csi_ns_div, gate, inv);
        break;
    case 2:
        HalCsiMac_CkgNs(0, csi_ns_div, gate, inv);
        break;
    case 3:
        HalCsiMac_CkgNs(1, csi_ns_div, gate, inv);
        break;
    default:
        break;
    }
}

void Drv_CSISelectFreq(u32 usmipi_pad, CSI_CLK_e freq, u32 gate, u32 inv)
{
    HalClkGen_SelectMacLptxFreq(usmipi_pad, freq, gate, inv);
    HalClkGen_SelectMacFreq(usmipi_pad, freq, gate, inv);
    HalClkGen_SelectNsFreq(usmipi_pad, freq, gate, inv);
}

int Drv_CSISetClk(u32 usmipi_pad, u32 clk)
{
    CSI_CLK_e eClk;

    if (HalCsiConvertCsiClk(clk, (u32 *)&eClk) != 0)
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

static inline u32 Drv_CSIGetLaneSwap(u32 usmipi_pad, u32 lane_idx)
{
    return g_CSILanePNSwap[usmipi_pad][lane_idx];
}

static inline u32 Drv_CSIGetLaneSelect(u32 usmipi_pad, u32 lane_idx)
{
    return g_CSILaneSelect[usmipi_pad][lane_idx];
}

int Drv_CSISetLane(u32 usmipi_pad, u16 lane, u8 bon_off)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiDig4Lane_SoftwareReset(0, CSI_ENABLE);
        HalCsiAna4Lane_SoftwareReset(0, CSI_ENABLE);
        HalCsiAna4Lane_PowerDown_LPTX_VREG(0, 0);
        HalCsiAna4Lane_DynGatingClkNsEnable(0, CSI_DISABLE);
        HalCsiAna4Lane_PdHsMode(0, CSI_DISABLE);
        HalCsiAna4Lane_PdWholeDphyAnalog(0, CSI_DISABLE);
        HalCsiAna4Lane_HsRxTxAttribute(0, 0, 0, 0);
        HalCsiAna4Lane_LpAttribute(0, 0, 0, 0, 0, 0);
        HalCsiAna4Lane_TestModeEnable(0, 1);
        HalCsiMac4Lane_CkgMac(0, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_CkgMacLptx(0, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_CkgNs(0, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_DontCareDt(0, CSI_DISABLE);
        HalCsiMac4Lane_VirtualChannelHsyncMode(0, CSI_VIRTUAL_CHANNEL_0, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode(0, CSI_VIRTUAL_CHANNEL_1, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode(0, CSI_VIRTUAL_CHANNEL_2, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode(0, CSI_VIRTUAL_CHANNEL_3, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiAna4Lane_SkipHsInHSRXMode(0, 0x13, 0x13);

        HalCsiAna4Lane_SetHsTxPolarity(0, CSI_CHANNEL_0, Drv_CSIGetLaneSwap(usmipi_pad, 0));
        HalCsiAna4Lane_SetHsTxPolarity(0, CSI_CHANNEL_1, Drv_CSIGetLaneSwap(usmipi_pad, 1));
        HalCsiAna4Lane_SetHsTxPolarity(0, CSI_CHANNEL_2, Drv_CSIGetLaneSwap(usmipi_pad, 2));
        HalCsiAna4Lane_SetHsTxPolarity(0, CSI_CHANNEL_3, Drv_CSIGetLaneSwap(usmipi_pad, 3));
        HalCsiAna4Lane_SetHsTxPolarity(0, CSI_CHANNEL_4, Drv_CSIGetLaneSwap(usmipi_pad, 4));

        HalCsiAna4Lane_SetLaneSelect(0, CSI_CHANNEL_0, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0, CSI_CHANNEL_1, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0, CSI_CHANNEL_2, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0, CSI_CHANNEL_3, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(0, CSI_CHANNEL_4, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE);

        HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_0, CSI_DISABLE);
        HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_1, CSI_DISABLE);
        HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_2, CSI_DISABLE);
        HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_3, CSI_DISABLE);

        HalCsiAna4Lane_LpAttribute(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), Drv_CSIGetLaneSelect(usmipi_pad, 1), Drv_CSIGetLaneSelect(usmipi_pad, 2), Drv_CSIGetLaneSelect(usmipi_pad, 3), Drv_CSIGetLaneSelect(usmipi_pad, 4));

        HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_ENABLE);

        HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_ENABLE);

        if (lane == 1)
        {
            HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_0, CSI_ENABLE);
        }
        else if (lane == 2)
        {
            HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_0, CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_1, CSI_ENABLE);

            if (g_MipiMode == 2)
            {
                HalCsiAna4Lane_LpAttribute(0, 2, 1, 3, 0, 0);
                HalCsiAna4Lane_SetLaneSelect(0, CSI_CHANNEL_0, CSI_DISABLE, 0, 2, CSI_DISABLE);
                HalCsiAna4Lane_SetLaneSelect(0, CSI_CHANNEL_1, CSI_DISABLE, 0, 1, CSI_DISABLE);
                HalCsiAna4Lane_SetLaneSelect(0, CSI_CHANNEL_2, CSI_DISABLE, 0, 3, CSI_DISABLE);
                HalCsiAna4Lane_SetLP_RXEnable(0, CSI_CHANNEL_0, CSI_DISABLE, CSI_ENABLE);
                HalCsiAna4Lane_SetLP_RXEnable(0, CSI_CHANNEL_1, CSI_DISABLE, CSI_DISABLE);
                HalCsiAna4Lane_SetLP_RXEnable(0, CSI_CHANNEL_2, CSI_DISABLE, CSI_DISABLE);
                HalCsiAna4Lane_SetLP_RXEnable(0, CSI_CHANNEL_3, CSI_DISABLE, CSI_DISABLE);
                HalCsiAna4Lane_SetLP_RXEnable(0, CSI_CHANNEL_4, CSI_DISABLE, CSI_ENABLE);
                HalCsiAna4Lane_SetHsRxData(0, CSI_CHANNEL_0, CSI_DISABLE, CSI_ENABLE);
                HalCsiAna4Lane_SetHsRxData(0, CSI_CHANNEL_1, CSI_DISABLE, CSI_DISABLE);
                HalCsiAna4Lane_SetHsRxData(0, CSI_CHANNEL_2, CSI_DISABLE, CSI_DISABLE);
                HalCsiAna4Lane_SetHsRxData(0, CSI_CHANNEL_3, CSI_DISABLE, CSI_DISABLE);
                HalCsiAna4Lane_SetHsRxData(0, CSI_CHANNEL_4, CSI_DISABLE, CSI_ENABLE);
            }
        }
        else if (lane == 4)
        {
            HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_0, CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_1, CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_2, CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(0, CSI_DATA_LANE_3, CSI_ENABLE);
        }
        break;
    case 1:
        HalCsiDig4Lane_SoftwareReset(1, CSI_ENABLE);
        HalCsiAna4Lane_SoftwareReset(1, CSI_ENABLE);
        HalCsiAna4Lane_PowerDown_LPTX_VREG(1, 0);
        HalCsiAna4Lane_DynGatingClkNsEnable(1, CSI_DISABLE);
        HalCsiAna4Lane_PdHsMode(1, CSI_DISABLE);
        HalCsiAna4Lane_PdWholeDphyAnalog(1, CSI_DISABLE);
        HalCsiAna4Lane_HsRxTxAttribute(1, 0, 0, 0);
        HalCsiAna4Lane_LpAttribute(1, 0, 0, 0, 0, 0);
        HalCsiAna4Lane_TestModeEnable(1, 1);
        HalCsiMac4Lane_CkgMac(1, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_CkgMacLptx(1, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_CkgNs(1, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4Lane_DontCareDt(1, CSI_DISABLE);
        HalCsiMac4Lane_VirtualChannelHsyncMode(1, CSI_VIRTUAL_CHANNEL_0, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode(1, CSI_VIRTUAL_CHANNEL_1, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode(1, CSI_VIRTUAL_CHANNEL_2, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4Lane_VirtualChannelHsyncMode(1, CSI_VIRTUAL_CHANNEL_3, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiAna4Lane_SkipHsInHSRXMode(1, 0x13, 0x13);

        HalCsiAna4Lane_SetHsTxPolarity(1, CSI_CHANNEL_0, Drv_CSIGetLaneSwap(usmipi_pad, 0));
        HalCsiAna4Lane_SetHsTxPolarity(1, CSI_CHANNEL_1, Drv_CSIGetLaneSwap(usmipi_pad, 1));
        HalCsiAna4Lane_SetHsTxPolarity(1, CSI_CHANNEL_2, Drv_CSIGetLaneSwap(usmipi_pad, 2));
        HalCsiAna4Lane_SetHsTxPolarity(1, CSI_CHANNEL_3, Drv_CSIGetLaneSwap(usmipi_pad, 3));
        HalCsiAna4Lane_SetHsTxPolarity(1, CSI_CHANNEL_4, Drv_CSIGetLaneSwap(usmipi_pad, 4));

        HalCsiAna4Lane_SetLaneSelect(1, CSI_CHANNEL_0, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(1, CSI_CHANNEL_1, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(1, CSI_CHANNEL_2, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(1, CSI_CHANNEL_3, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE);
        HalCsiAna4Lane_SetLaneSelect(1, CSI_CHANNEL_4, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE);

        HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_0, CSI_DISABLE);
        HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_1, CSI_DISABLE);
        HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_2, CSI_DISABLE);
        HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_3, CSI_DISABLE);

        HalCsiAna4Lane_LpAttribute(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), Drv_CSIGetLaneSelect(usmipi_pad, 1), Drv_CSIGetLaneSelect(usmipi_pad, 2), Drv_CSIGetLaneSelect(usmipi_pad, 3), Drv_CSIGetLaneSelect(usmipi_pad, 4));

        HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_ENABLE);

        HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_ENABLE);

        if (lane == 1)
        {
            HalCsiMipi4Lane_MipiRx11Sel(1, 1);
            HalCsiMipi4Lane_SelRx11Clk(1, RXCLK_RX_2or2x2LANE);
            HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_0, CSI_ENABLE);
        }
        else if (lane == 2)
        {
            HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_0, CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_1, CSI_ENABLE);
        }
        else if (lane == 4)
        {
            HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna4Lane_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_0, CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_1, CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_2, CSI_ENABLE);
            HalCsiMac4Lane_DataLaneEnable(1, CSI_DATA_LANE_3, CSI_ENABLE);
        }
        break;
    case 2:
        HalCsiDig_SoftwareReset(0, CSI_ENABLE);
        HalCsiAna_SoftwareReset(0, CSI_ENABLE);
        HalCsiAna_PowerDown_LPTX_VREG(0, 0);
        HalCsiAna_DynGatingClkNsEnable(0, CSI_DISABLE);
        HalCsiAna_PdHsMode(0, CSI_DISABLE);
        HalCsiAna_PdWholeDphyAnalog(0, CSI_DISABLE);
        HalCsiAna_HsRxTxAttribute(0, 0, 0, 0);
        HalCsiAna_LpAttribute(0, 0, 0, 0, 0, 0);
        HalCsiAna_TestModeEnable(0, 1);
        HalCsiMac_CkgMac(0, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac_CkgMacLptx(0, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac_CkgNs(0, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac_DontCareDt(0, CSI_DISABLE);
        HalCsiMac_VirtualChannelHsyncMode(0, CSI_VIRTUAL_CHANNEL_0, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac_VirtualChannelHsyncMode(0, CSI_VIRTUAL_CHANNEL_1, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac_VirtualChannelHsyncMode(0, CSI_VIRTUAL_CHANNEL_2, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac_VirtualChannelHsyncMode(0, CSI_VIRTUAL_CHANNEL_3, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiAna_SkipHsInHSRXMode(0, 0x13, 0x13);

        HalCsiAna_SetHsTxPolarity(0, CSI_CHANNEL_0, Drv_CSIGetLaneSwap(usmipi_pad, 0));
        HalCsiAna_SetHsTxPolarity(0, CSI_CHANNEL_1, Drv_CSIGetLaneSwap(usmipi_pad, 1));
        HalCsiAna_SetHsTxPolarity(0, CSI_CHANNEL_2, Drv_CSIGetLaneSwap(usmipi_pad, 2));
        HalCsiAna_SetHsTxPolarity(0, CSI_CHANNEL_3, Drv_CSIGetLaneSwap(usmipi_pad, 3));
        HalCsiAna_SetHsTxPolarity(0, CSI_CHANNEL_4, Drv_CSIGetLaneSwap(usmipi_pad, 4));

        HalCsiAna_SetLaneSelect(0, CSI_CHANNEL_0, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE);
        HalCsiAna_SetLaneSelect(0, CSI_CHANNEL_1, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE);
        HalCsiAna_SetLaneSelect(0, CSI_CHANNEL_2, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE);
        HalCsiAna_SetLaneSelect(0, CSI_CHANNEL_3, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE);
        HalCsiAna_SetLaneSelect(0, CSI_CHANNEL_4, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE);

        HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_0, CSI_DISABLE);
        HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_1, CSI_DISABLE);
        HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_2, CSI_DISABLE);
        HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_3, CSI_DISABLE);

        HalCsiAna_LpAttribute(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), Drv_CSIGetLaneSelect(usmipi_pad, 1), Drv_CSIGetLaneSelect(usmipi_pad, 2), Drv_CSIGetLaneSelect(usmipi_pad, 3), Drv_CSIGetLaneSelect(usmipi_pad, 4));

        HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_ENABLE);

        HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_ENABLE);

        if (lane == 1)
        {
            HalCsiMipi_MipiRx22Sel(0, 1);
            HalCsiMipi_SelRxClk(0, RXCLK_RX_2or2x2LANE);
            HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_0, CSI_ENABLE);
        }
        else if (lane == 2)
        {
            HalCsiMipi_MipiRx22Sel(0, 1);
            HalCsiMipi_SelRxClk(0, RXCLK_RX_2or2x2LANE);
            HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_0, CSI_ENABLE);
            HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_1, CSI_ENABLE);
        }
        else if (lane == 4)
        {
            HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_0, CSI_ENABLE);
            HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_1, CSI_ENABLE);
            HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_2, CSI_ENABLE);
            HalCsiMac_DataLaneEnable(0, CSI_DATA_LANE_3, CSI_ENABLE);
        }
        break;
    case 3:
        HalCsiDig_SoftwareReset(1, CSI_ENABLE);
        HalCsiAna_SoftwareReset(1, CSI_ENABLE);
        HalCsiAna_PowerDown_LPTX_VREG(1, 0);
        HalCsiAna_DynGatingClkNsEnable(1, CSI_DISABLE);
        HalCsiAna_PdHsMode(1, CSI_DISABLE);
        HalCsiAna_PdWholeDphyAnalog(1, CSI_DISABLE);
        HalCsiAna_HsRxTxAttribute(1, 0, 0, 0);
        HalCsiAna_LpAttribute(1, 0, 0, 0, 0, 0);
        HalCsiAna_TestModeEnable(1, 1);
        HalCsiMac_CkgMac(1, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac_CkgMacLptx(1, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac_CkgNs(1, 0, 0, CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac_DontCareDt(1, CSI_DISABLE);
        HalCsiMac_VirtualChannelHsyncMode(1, CSI_VIRTUAL_CHANNEL_0, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac_VirtualChannelHsyncMode(1, CSI_VIRTUAL_CHANNEL_1, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac_VirtualChannelHsyncMode(1, CSI_VIRTUAL_CHANNEL_2, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac_VirtualChannelHsyncMode(1, CSI_VIRTUAL_CHANNEL_3, CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiAna_SkipHsInHSRXMode(1, 0x13, 0x13);

        HalCsiAna_SetHsTxPolarity(1, CSI_CHANNEL_0, Drv_CSIGetLaneSwap(usmipi_pad, 0));
        HalCsiAna_SetHsTxPolarity(1, CSI_CHANNEL_1, Drv_CSIGetLaneSwap(usmipi_pad, 1));
        HalCsiAna_SetHsTxPolarity(1, CSI_CHANNEL_2, Drv_CSIGetLaneSwap(usmipi_pad, 2));
        HalCsiAna_SetHsTxPolarity(1, CSI_CHANNEL_3, Drv_CSIGetLaneSwap(usmipi_pad, 3));
        HalCsiAna_SetHsTxPolarity(1, CSI_CHANNEL_4, Drv_CSIGetLaneSwap(usmipi_pad, 4));

        HalCsiAna_SetLaneSelect(1, CSI_CHANNEL_0, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE);
        HalCsiAna_SetLaneSelect(1, CSI_CHANNEL_1, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE);
        HalCsiAna_SetLaneSelect(1, CSI_CHANNEL_2, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE);
        HalCsiAna_SetLaneSelect(1, CSI_CHANNEL_3, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE);
        HalCsiAna_SetLaneSelect(1, CSI_CHANNEL_4, CSI_DISABLE, 0, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE);

        HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_0, CSI_DISABLE);
        HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_1, CSI_DISABLE);
        HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_2, CSI_DISABLE);
        HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_3, CSI_DISABLE);

        HalCsiAna_LpAttribute(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), Drv_CSIGetLaneSelect(usmipi_pad, 1), Drv_CSIGetLaneSelect(usmipi_pad, 2), Drv_CSIGetLaneSelect(usmipi_pad, 3), Drv_CSIGetLaneSelect(usmipi_pad, 4));

        HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_ENABLE);

        HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_ENABLE);
        HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_ENABLE);

        if (lane == 1)
        {
            HalCsiMipi_MipiRx22Sel(1, 1);
            HalCsiMipi_SelRxClk(1, RXCLK_RX_2or2x2LANE);
            HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_0, CSI_ENABLE);
        }
        else if (lane == 2)
        {
            HalCsiMipi_MipiRx22Sel(1, 1);
            HalCsiMipi_SelRxClk(1, RXCLK_RX_2or2x2LANE);
            HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_0, CSI_ENABLE);
            HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_1, CSI_ENABLE);
        }
        else if (lane == 4)
        {
            HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetLP_RXEnable(1, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 0), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 1), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 2), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 3), CSI_DISABLE, CSI_DISABLE);
            HalCsiAna_SetHsRxData(1, Drv_CSIGetLaneSelect(usmipi_pad, 4), CSI_DISABLE, CSI_DISABLE);
            HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_0, CSI_ENABLE);
            HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_1, CSI_ENABLE);
            HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_2, CSI_ENABLE);
            HalCsiMac_DataLaneEnable(1, CSI_DATA_LANE_3, CSI_ENABLE);
        }
        break;
    default:
        break;
    }

    return 0;
}

void Drv_CSISetVC0HSMode(u16 usmipi_pad, CSI_VIRTUAL_CHANNEL_e virtual_ch_num, u16 hs_mode)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4Lane_VirtualChannelHsyncMode(0, virtual_ch_num, hs_mode);
        break;
    case 1:
        HalCsiMac4Lane_VirtualChannelHsyncMode(1, virtual_ch_num, hs_mode);
        break;
    case 2:
        HalCsiMac_VirtualChannelHsyncMode(0, virtual_ch_num, hs_mode);
        break;
    case 3:
        HalCsiMac_VirtualChannelHsyncMode(1, virtual_ch_num, hs_mode);
        break;
    default:
        break;
    }
}

int Drv_CSISetLongPacket(u32 usmipi_pad, u16 ctl_cfg0_15, u16 ctl_cfg16_31, u16 ctl_cfg32_47)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4Lane_DtEnable(0, ctl_cfg0_15, ctl_cfg16_31, ctl_cfg32_47);
        break;
    case 1:
        HalCsiMac4Lane_DtEnable(1, ctl_cfg0_15, ctl_cfg16_31, ctl_cfg32_47);
        break;
    case 2:
        HalCsiMac_DtEnable(0, ctl_cfg0_15, ctl_cfg16_31, ctl_cfg32_47);
        break;
    case 3:
        HalCsiMac_DtEnable(1, ctl_cfg0_15, ctl_cfg16_31, ctl_cfg32_47);
        break;
    default:
        break;
    }

    return 0;
}

int Drv_CSISetClkDataSkip(u32 usmipi_pad, u8 rx_clk_skip_ns, u8 rx_data_skip_ns)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiAna4Lane_SkipHsInHSRXMode(0, rx_clk_skip_ns, rx_data_skip_ns);
        break;
    case 1:
        HalCsiAna4Lane_SkipHsInHSRXMode(1, rx_clk_skip_ns, rx_data_skip_ns);
        break;
    case 2:
        HalCsiAna_SkipHsInHSRXMode(0, rx_clk_skip_ns, rx_data_skip_ns);
        break;
    case 3:
        HalCsiAna_SkipHsInHSRXMode(1, rx_clk_skip_ns, rx_data_skip_ns);
        break;
    default:
        break;
    }

    return 0;
}

int Drv_CSISetHDRMode(u16 usmipi_pad, CSI_HDR_MODE_e csi_hdr_mode, u8 bon_off)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4Lane_HDRType(0, csi_hdr_mode, bon_off);
        break;
    case 1:
        HalCsiMac4Lane_HDRType(1, csi_hdr_mode, bon_off);
        break;
    case 2:
        HalCsiMac_HDRType(0, csi_hdr_mode, bon_off);
        break;
    case 3:
        HalCsiMac_HDRType(1, csi_hdr_mode, bon_off);
        break;
    default:
        break;
    }

    return 0;
}

int Drv_CSISetYUVOrderSwap(u32 usmipi_pad, u8 swap)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4Lane_YUV422_8bitOutMode(0, swap);
        break;
    case 1:
        HalCsiMac4Lane_YUV422_8bitOutMode(1, swap);
        break;
    case 2:
        HalCsiMac_YUV422_8bitOutMode(0, swap);
        break;
    case 3:
        HalCsiMac_YUV422_8bitOutMode(1, swap);
        break;
    default:
        break;
    }

    return 0;
}

s32 Drv_CSIQueryLaneNum(u32 usmipi_pad, u8 *lane_num)
{
    if (usmipi_pad < 4)
        *lane_num = HalCsiGetLaneNum(usmipi_pad);
    else
        *lane_num = 0;

    return 0;
}

void Drv_CSIShowInts(void)
{
}

int Drv_CSIInit(u32 id)
{
    HalCsi_RegInit(id);
    return 0;
}

int Drv_CSIUinit(u32 id)
{
    HalCsi_RegUninit(id);
    return 0;
}
