#include "cam_os_wrapper.h"
#include "../../pub/drv_csi.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_csi2_mac_2lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_csi2_mac_4lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_ana_2lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_ana_4lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_dig_2lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_dig_4lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_csi2_mipi0.h"
#include "../../../hal/infinity6c/pub/hal_csi.h"

typedef struct
{
    u32 uImgW;
    u32 uImgH;
    u32 uLastErrW;
    u32 uLastErrH;
} CsiRecvSizeCheck_t;

void DrvCsiSetClkDivMac(u32 usmipi_pad, CsiClkDiv_e csi_mac_div, u32 gate, u32 inv);
void DrvCsiSetClkDivLptx(u32 usmipi_pad, CsiClkDiv_e csi_lptx_div, u32 gate, u32 inv);
void DrvCsiSetClkDivNs(u32 usmipi_pad, CsiClkDiv_e csi_ns_div, u32 gate, u32 inv);
void DrvCsiSelectFreq(u32 usmipi_pad, CsiClk_e freq, u32 gate, u32 inv);
int DrvCsiSetClk(u32 usmipi_pad, u32 clk);
static inline u32 _DrvCsiGetLaneSwap(u32 usmipi_pad, u32 lane_idx);
u32 Drv_CSISetAnaLaneSwap(u32 usmipi_pad, u32 lane_idx, unsigned char *Swap);
static inline u32 _DrvCsiGetLaneSelect(u32 usmipi_pad, u32 lane_idx);
u32 Drv_CSISetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect);
int DrvCsiSetLane(u32 usmipi_pad, u16 lane, u8 bon_off);
void DrvCsiSetVc0HsMode(u16 usmipi_pad, CsiVirtualChannel_e virtual_ch_num, u16 hs_mode);
int DrvCsiSetLongPacket(u32 usmipi_pad, u16 ctl_cfg0_15, u16 ctl_cfg16_31, u16 ctl_cfg32_47);
int DrvCsiSetClkDataSkip(u32 usmipi_pad, u8 rx_clk_skip_ns, u8 rx_data_skip_ns);
int DrvCsiSetHdrMode(u16 usmipi_pad, CsiHdrMode_e csi_hdr_mode, u8 bon_off);
int DrvCsiSetYuvOrderSwap(u32 usmipi_pad, u8 swap);
s32 DrvCsiQueryLaneNum(u32 usmipi_pad, u8 *lane_num);
void DrvCsiDbgSetRecvSize(u32 id, u32 uImgW, u32 uImgH);
static inline void _DrvCsiDbgGetRecvSize(u32 id, u32 *pRecvW, u32 *pRecvH);
int DrvCsiDbgChkRecvSize(u32 id);
int DrvCsiDbgShowRecvSize(u32 id, char *sBuf, unsigned int nStrLen);
int DrvCsiInit(u32 id);
int DrvCsiUninit(u32 id);

void DrvCsiSetClkDivMac(u32 usmipi_pad, CsiClkDiv_e csi_mac_div, u32 gate, u32 inv)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4LaneCkgMac(0, csi_mac_div, gate, inv);
        break;
    case 2:
        HalCsiMacCkgMac(0, csi_mac_div, gate, inv);
        break;
    default:
        break;
    }
}

void DrvCsiSetClkDivLptx(u32 usmipi_pad, CsiClkDiv_e csi_lptx_div, u32 gate, u32 inv)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4LaneCkgMacLptx(0, csi_lptx_div, gate, inv);
        break;
    case 2:
        HalCsiMacCkgMacLptx(0, csi_lptx_div, gate, inv);
        break;
    default:
        break;
    }
}

void DrvCsiSetClkDivNs(u32 usmipi_pad, CsiClkDiv_e csi_ns_div, u32 gate, u32 inv)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4LaneCkgNs(0, csi_ns_div, gate, inv);
        break;
    case 2:
        HalCsiMacCkgNs(0, csi_ns_div, gate, inv);
        break;
    default:
        break;
    }
}

void DrvCsiSelectFreq(u32 usmipi_pad, CsiClk_e freq, u32 gate, u32 inv)
{
    HalClkGenSelectMacLptxFreq(usmipi_pad, freq, gate, inv);
    HalClkGenSelectMacFreq(usmipi_pad, freq, gate, inv);
    HalClkGenSelectNsFreq(usmipi_pad, freq, gate, inv);
}

int DrvCsiSetClk(u32 usmipi_pad, u32 clk)
{
    CsiClk_e eClk;

    if (HalCsiConvertCsiClk(clk, (u32 *)&eClk) != 0)
        return -2;

    switch (eClk)
    {
    case E_CSI_CLK_DISABLE:
        DrvCsiSetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 1, 0);
        DrvCsiSetClkDivLptx(usmipi_pad, E_CSI_CLK_DIV_1, 1, 0);
        DrvCsiSetClkDivNs(usmipi_pad, E_CSI_CLK_DIV_1, 1, 0);
        DrvCsiSelectFreq(usmipi_pad, E_CSI_CLK_216M, 1, 0);
        break;
    case E_CSI_CLK_432M:
        DrvCsiSetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivLptx(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivNs(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSelectFreq(usmipi_pad, E_CSI_CLK_432M, 0, 0);
        break;
    case E_CSI_CLK_384M:
        DrvCsiSetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivLptx(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivNs(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSelectFreq(usmipi_pad, E_CSI_CLK_384M, 0, 0);
        break;
    case E_CSI_CLK_320M:
        DrvCsiSetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivLptx(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivNs(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSelectFreq(usmipi_pad, E_CSI_CLK_320M, 0, 0);
        break;
    case E_CSI_CLK_288M:
        DrvCsiSetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivLptx(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivNs(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSelectFreq(usmipi_pad, E_CSI_CLK_288M, 0, 0);
        break;
    case E_CSI_CLK_240M:
        DrvCsiSetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivLptx(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivNs(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSelectFreq(usmipi_pad, E_CSI_CLK_240M, 0, 0);
        break;
    case E_CSI_CLK_216M:
        DrvCsiSetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivLptx(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivNs(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSelectFreq(usmipi_pad, E_CSI_CLK_216M, 0, 0);
        break;
    case E_CSI_CLK_172M:
        DrvCsiSetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivLptx(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSetClkDivNs(usmipi_pad, E_CSI_CLK_DIV_1, 0, 0);
        DrvCsiSelectFreq(usmipi_pad, E_CSI_CLK_172M, 0, 0);
        break;
    default:
        return -2;
    }

    return 0;
}

static inline u32 _DrvCsiGetLaneSwap(u32 usmipi_pad, u32 lane_idx)
{
    return g_au32CsiAnaLanePnSwap[usmipi_pad][lane_idx];
}

u32 Drv_CSISetAnaLaneSwap(u32 usmipi_pad, u32 lane_idx, unsigned char *Swap)
{
    return HalCSISetAnaLaneSwap(usmipi_pad, lane_idx, Swap);
}

static inline u32 _DrvCsiGetLaneSelect(u32 usmipi_pad, u32 lane_idx)
{
    return g_au32CsiAnaLaneSelect[usmipi_pad][lane_idx];
}

u32 Drv_CSISetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect)
{
    return HalCSISetAnaLaneSelect(usmipi_pad, lane_num, laneselect);
}

int DrvCsiSetLane(u32 usmipi_pad, u16 lane, u8 bon_off)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiDig4LaneSoftwareReset(0, E_CSI_ENABLE);
        HalCsiAna4LaneSoftwareReset(0, E_CSI_ENABLE);
        HalCsiAna4LanePowerDownLptxVreg(0, 0);
        HalCsiAna4LaneDynGatingClkNsEnable(0, E_CSI_DISABLE);
        HalCsiAna4LanePdHsMode(0, E_CSI_DISABLE);
        HalCsiAna4LanePdWholeDphyAnalog(0, E_CSI_DISABLE);
        HalCsiAna4LaneHsRxTxAttribute(0, 0, 0, 0);
        HalCsiAna4LaneTestModeEnable(0, 1);
        HalCsiMac4LaneCkgMac(0, 0, 0, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4LaneCkgMacLptx(0, 0, 0, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4LaneCkgNs(0, 0, 0, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMac4LaneDontCareDt(0, E_CSI_DISABLE);
        HalCsiMac4LaneVirtualChannelHsyncMode(0, E_CSI_VIRTUAL_CHANNEL_0, E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4LaneVirtualChannelHsyncMode(0, E_CSI_VIRTUAL_CHANNEL_1, E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4LaneVirtualChannelHsyncMode(0, E_CSI_VIRTUAL_CHANNEL_2, E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMac4LaneVirtualChannelHsyncMode(0, E_CSI_VIRTUAL_CHANNEL_3, E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiAna4LaneSkipHsInHSRXMode(0, 0x13, 0x13);

        HalCsiAna4LaneSetHsTxPolarity(0, E_CSI_CHANNEL_0, _DrvCsiGetLaneSwap(usmipi_pad, 0));
        HalCsiAna4LaneSetHsTxPolarity(0, E_CSI_CHANNEL_1, _DrvCsiGetLaneSwap(usmipi_pad, 1));
        HalCsiAna4LaneSetHsTxPolarity(0, E_CSI_CHANNEL_2, _DrvCsiGetLaneSwap(usmipi_pad, 2));
        HalCsiAna4LaneSetHsTxPolarity(0, E_CSI_CHANNEL_3, _DrvCsiGetLaneSwap(usmipi_pad, 3));
        HalCsiAna4LaneSetHsTxPolarity(0, E_CSI_CHANNEL_4, _DrvCsiGetLaneSwap(usmipi_pad, 4));

        HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_0, E_CSI_DISABLE, 0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE);
        HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_1, E_CSI_DISABLE, 0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE);
        HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_2, E_CSI_DISABLE, 0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE);
        HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_3, E_CSI_DISABLE, 0, _DrvCsiGetLaneSelect(usmipi_pad, 3), E_CSI_DISABLE);
        HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_4, E_CSI_DISABLE, 0, _DrvCsiGetLaneSelect(usmipi_pad, 4), E_CSI_DISABLE);

        HalCsiDig4LaneSetLaneSelect(0, E_CSI_DATA_LANE_0, 1);
        HalCsiDig4LaneSetLaneSelect(0, E_CSI_DATA_LANE_1, 2);
        HalCsiDig4LaneSetLaneSelect(0, E_CSI_DATA_LANE_2, 0);
        HalCsiDig4LaneSetLaneSelect(0, E_CSI_DATA_LANE_3, 3);

        HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_0, E_CSI_DISABLE);
        HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_1, E_CSI_DISABLE);
        HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_2, E_CSI_DISABLE);
        HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_3, E_CSI_DISABLE);

        HalCsiAna4LaneLpAttribute(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), _DrvCsiGetLaneSelect(usmipi_pad, 1), _DrvCsiGetLaneSelect(usmipi_pad, 2), _DrvCsiGetLaneSelect(usmipi_pad, 3), _DrvCsiGetLaneSelect(usmipi_pad, 4));

        HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 3), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 4), E_CSI_DISABLE, E_CSI_ENABLE);

        HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 3), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 4), E_CSI_DISABLE, E_CSI_ENABLE);

        HalCsiAtop4LaneRxInit(0, lane);

        if (lane == 1)
        {
            HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_0, E_CSI_ENABLE);

            if (g_u32MipiMode == 2)
            {
                HalCsiAna4LaneLpAttribute(0, 2, 1, 3, 0, 0);
                HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_0, E_CSI_DISABLE, 0, 2, E_CSI_DISABLE);
                HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_1, E_CSI_DISABLE, 0, 1, E_CSI_DISABLE);
                HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_2, E_CSI_DISABLE, 0, 3, E_CSI_DISABLE);
                HalCsiAna4LaneSetLpRxEnable(0, E_CSI_CHANNEL_0, E_CSI_DISABLE, E_CSI_ENABLE);
                HalCsiAna4LaneSetLpRxEnable(0, E_CSI_CHANNEL_1, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetLpRxEnable(0, E_CSI_CHANNEL_2, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetLpRxEnable(0, E_CSI_CHANNEL_3, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetLpRxEnable(0, E_CSI_CHANNEL_4, E_CSI_DISABLE, E_CSI_ENABLE);
                HalCsiAna4LaneSetHsRxData(0, E_CSI_CHANNEL_0, E_CSI_DISABLE, E_CSI_ENABLE);
                HalCsiAna4LaneSetHsRxData(0, E_CSI_CHANNEL_1, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetHsRxData(0, E_CSI_CHANNEL_2, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetHsRxData(0, E_CSI_CHANNEL_3, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetHsRxData(0, E_CSI_CHANNEL_4, E_CSI_DISABLE, E_CSI_ENABLE);
            }
        }
        else if (lane == 2)
        {
            HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiDig4LaneEnableDataChannelDeskew(0, E_CSI_ENABLE, 2);
            HalCsiDig4LaneSetLaneSelect(0, E_CSI_DATA_LANE_0, 1);
            HalCsiDig4LaneSetLaneSelect(0, E_CSI_DATA_LANE_1, 0);
            HalCsiDig4LaneSetLaneSelect(0, E_CSI_DATA_LANE_2, 3);
            HalCsiDig4LaneSetLaneSelect(0, E_CSI_DATA_LANE_3, 2);
            HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_0, E_CSI_ENABLE);
            HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_1, E_CSI_ENABLE);

            if (g_u32MipiMode == 2)
            {
                HalCsiAna4LaneLpAttribute(0, 2, 1, 3, 0, 0);
                HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_0, E_CSI_DISABLE, 0, 2, E_CSI_DISABLE);
                HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_1, E_CSI_DISABLE, 0, 1, E_CSI_DISABLE);
                HalCsiAna4LaneSetLaneSelect(0, E_CSI_CHANNEL_2, E_CSI_DISABLE, 0, 3, E_CSI_DISABLE);
                HalCsiAna4LaneSetLpRxEnable(0, E_CSI_CHANNEL_0, E_CSI_DISABLE, E_CSI_ENABLE);
                HalCsiAna4LaneSetLpRxEnable(0, E_CSI_CHANNEL_1, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetLpRxEnable(0, E_CSI_CHANNEL_2, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetLpRxEnable(0, E_CSI_CHANNEL_3, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetLpRxEnable(0, E_CSI_CHANNEL_4, E_CSI_DISABLE, E_CSI_ENABLE);
                HalCsiAna4LaneSetHsRxData(0, E_CSI_CHANNEL_0, E_CSI_DISABLE, E_CSI_ENABLE);
                HalCsiAna4LaneSetHsRxData(0, E_CSI_CHANNEL_1, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetHsRxData(0, E_CSI_CHANNEL_2, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetHsRxData(0, E_CSI_CHANNEL_3, E_CSI_DISABLE, E_CSI_DISABLE);
                HalCsiAna4LaneSetHsRxData(0, E_CSI_CHANNEL_4, E_CSI_DISABLE, E_CSI_ENABLE);
            }
        }
        else if (lane == 4)
        {
            HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 3), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 4), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 3), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAna4LaneSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 4), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiDig4LaneEnableDataChannelDeskew(0, E_CSI_ENABLE, 4);
            HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_0, E_CSI_ENABLE);
            HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_1, E_CSI_ENABLE);
            HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_2, E_CSI_ENABLE);
            HalCsiMac4LaneDataLaneEnable(0, E_CSI_DATA_LANE_3, E_CSI_ENABLE);
        }
        break;
    case 2:
        HalCsiDigSoftwareReset(0, E_CSI_ENABLE);
        HalCsiAnaSoftwareReset(0, E_CSI_ENABLE);
        HalCsiAnaPowerDownLptxVreg(0, 0);
        HalCsiAnaDynGatingClkNsEnable(0, E_CSI_DISABLE);
        HalCsiAnaPdHsMode(0, E_CSI_DISABLE);
        HalCsiAnaPdWholeDphyAnalog(0, E_CSI_DISABLE);
        HalCsiAnaHsRxTxAttribute(0, 0, 0, 0);
        HalCsiAnaLpAttribute(0, 8, 0, 4, 0, 0);
        HalCsiAnaTestModeEnable(0, 1);
        HalCsiMacCkgMac(0, 0, 0, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMacCkgMacLptx(0, 0, 0, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMacCkgNs(0, 0, 0, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
        HalCsiMacDontCareDt(0, E_CSI_DISABLE);
        HalCsiMacVirtualChannelHsyncMode(0, E_CSI_VIRTUAL_CHANNEL_0, E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMacVirtualChannelHsyncMode(0, E_CSI_VIRTUAL_CHANNEL_1, E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMacVirtualChannelHsyncMode(0, E_CSI_VIRTUAL_CHANNEL_2, E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiMacVirtualChannelHsyncMode(0, E_CSI_VIRTUAL_CHANNEL_3, E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE);
        HalCsiAnaSkipHsInHSRXMode(0, 0x13, 0x13);

        HalCsiAnaSetHsTxPolarity(0, E_CSI_CHANNEL_0, _DrvCsiGetLaneSwap(usmipi_pad, 0));
        HalCsiAnaSetHsTxPolarity(0, E_CSI_CHANNEL_1, _DrvCsiGetLaneSwap(usmipi_pad, 1));
        HalCsiAnaSetHsTxPolarity(0, E_CSI_CHANNEL_2, _DrvCsiGetLaneSwap(usmipi_pad, 2));
        HalCsiAnaSetHsTxPolarity(0, E_CSI_CHANNEL_3, _DrvCsiGetLaneSwap(usmipi_pad, 3));
        HalCsiAnaSetHsTxPolarity(0, E_CSI_CHANNEL_4, _DrvCsiGetLaneSwap(usmipi_pad, 4));

        HalCsiAnaSetLaneSelect(0, E_CSI_CHANNEL_0, E_CSI_DISABLE, 0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE);
        HalCsiAnaSetLaneSelect(0, E_CSI_CHANNEL_1, E_CSI_DISABLE, 0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE);
        HalCsiAnaSetLaneSelect(0, E_CSI_CHANNEL_2, E_CSI_DISABLE, 0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE);
        HalCsiAnaSetLaneSelect(0, E_CSI_CHANNEL_3, E_CSI_DISABLE, 0, _DrvCsiGetLaneSelect(usmipi_pad, 3), E_CSI_DISABLE);
        HalCsiAnaSetLaneSelect(0, E_CSI_CHANNEL_4, E_CSI_DISABLE, 0, _DrvCsiGetLaneSelect(usmipi_pad, 4), E_CSI_DISABLE);

        HalCsiMacDataLaneEnable(0, E_CSI_DATA_LANE_0, E_CSI_DISABLE);
        HalCsiMacDataLaneEnable(0, E_CSI_DATA_LANE_1, E_CSI_DISABLE);
        HalCsiMacDataLaneEnable(0, E_CSI_DATA_LANE_2, E_CSI_DISABLE);
        HalCsiMacDataLaneEnable(0, E_CSI_DATA_LANE_3, E_CSI_DISABLE);

        HalCsiAnaLpAttribute(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), _DrvCsiGetLaneSelect(usmipi_pad, 1), _DrvCsiGetLaneSelect(usmipi_pad, 2), 0, 0);

        HalCsiAnaSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAnaSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAnaSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAnaSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 3), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAnaSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 4), E_CSI_DISABLE, E_CSI_ENABLE);

        HalCsiAnaSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAnaSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAnaSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAnaSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 3), E_CSI_DISABLE, E_CSI_ENABLE);
        HalCsiAnaSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 4), E_CSI_DISABLE, E_CSI_ENABLE);

        HalCsiAtopRxInit(0, lane);

        if (lane == 1)
        {
            HalCsiAnaSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAnaSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAnaSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAnaSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiMacDataLaneEnable(0, E_CSI_DATA_LANE_0, E_CSI_ENABLE);
        }
        else if (lane == 2)
        {
            HalCsiAnaSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAnaSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAnaSetLpRxEnable(0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAnaSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 0), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAnaSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 1), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiAnaSetHsRxData(0, _DrvCsiGetLaneSelect(usmipi_pad, 2), E_CSI_DISABLE, E_CSI_DISABLE);
            HalCsiDigEnableDataChannelDeskew(0, E_CSI_ENABLE, 0);
            HalCsiDigSetLaneSelect(0, E_CSI_DATA_LANE_0, 1);
            HalCsiDigSetLaneSelect(0, E_CSI_DATA_LANE_1, 0);
            HalCsiMacDataLaneEnable(0, E_CSI_DATA_LANE_0, E_CSI_ENABLE);
            HalCsiMacDataLaneEnable(0, E_CSI_DATA_LANE_1, E_CSI_ENABLE);
        }
        break;
    default:
        break;
    }

    return 0;
}

void DrvCsiSetVc0HsMode(u16 usmipi_pad, CsiVirtualChannel_e virtual_ch_num, u16 hs_mode)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4LaneVirtualChannelHsyncMode(0, virtual_ch_num, hs_mode);
        break;
    case 2:
        HalCsiMacVirtualChannelHsyncMode(0, virtual_ch_num, hs_mode);
        break;
    default:
        break;
    }
}

int DrvCsiSetLongPacket(u32 usmipi_pad, u16 ctl_cfg0_15, u16 ctl_cfg16_31, u16 ctl_cfg32_47)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4LaneDtEnable(0, ctl_cfg0_15, ctl_cfg16_31, ctl_cfg32_47);
        break;
    case 2:
        HalCsiMacDtEnable(0, ctl_cfg0_15, ctl_cfg16_31, ctl_cfg32_47);
        break;
    default:
        break;
    }

    return 0;
}

int DrvCsiSetClkDataSkip(u32 usmipi_pad, u8 rx_clk_skip_ns, u8 rx_data_skip_ns)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiAna4LaneSkipHsInHSRXMode(0, rx_clk_skip_ns, rx_data_skip_ns);
        break;
    case 2:
        HalCsiAnaSkipHsInHSRXMode(0, rx_clk_skip_ns, rx_data_skip_ns);
        break;
    default:
        break;
    }

    return 0;
}

int DrvCsiSetHdrMode(u16 usmipi_pad, CsiHdrMode_e csi_hdr_mode, u8 bon_off)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4LaneHDRType(0, csi_hdr_mode, bon_off);
        break;
    case 2:
        HalCsiMacHDRType(0, csi_hdr_mode, bon_off);
        break;
    default:
        break;
    }

    return 0;
}

int DrvCsiSetYuvOrderSwap(u32 usmipi_pad, u8 swap)
{
    switch (usmipi_pad)
    {
    case 0:
        HalCsiMac4LaneYuv4228bitOutMode(0, swap);
        break;
    case 2:
        HalCsiMacYuv4228bitOutMode(0, swap);
        break;
    default:
        break;
    }

    return 0;
}

s32 DrvCsiQueryLaneNum(u32 usmipi_pad, u8 *lane_num)
{
    if (usmipi_pad < 3)
        *lane_num = HalCsiGetLaneNum(usmipi_pad);
    else
        *lane_num = 0;

    return 0;
}

CsiRecvSizeCheck_t gRecvSizeCheck[3];

void DrvCsiDbgSetRecvSize(u32 id, u32 uImgW, u32 uImgH)
{
    if (id < 3)
    {
        gRecvSizeCheck[id].uImgW = uImgW;
        gRecvSizeCheck[id].uImgH = uImgH;
        gRecvSizeCheck[id].uLastErrW = 0;
        gRecvSizeCheck[id].uLastErrH = 0;
    }
}

static inline void _DrvCsiDbgGetRecvSize(u32 id, u32 *pRecvW, u32 *pRecvH)
{
    if (id >= 3)
        return;

    switch (id)
    {
    case 0:
        HalCsiMac4LaneGetRecvSize(0, pRecvW, pRecvH);
        break;
    case 2:
        HalCsiMacGetRecvSize(0, pRecvW, pRecvH);
        break;
    default:
        break;
    }
}

int DrvCsiDbgChkRecvSize(u32 id)
{
    u32 uRecvW = 0;
    u32 uRecvH = 0;

    if (id >= 3)
        return -2;

    _DrvCsiDbgGetRecvSize(id, &uRecvW, &uRecvH);
    if (gRecvSizeCheck[id].uImgW != uRecvW || gRecvSizeCheck[id].uImgH != uRecvH)
    {
        gRecvSizeCheck[id].uLastErrW = uRecvW;
        gRecvSizeCheck[id].uLastErrH = uRecvH;
    }

    return 0;
}

int DrvCsiDbgShowRecvSize(u32 id, char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;
    u32 uRecvW = 0;
    u32 uRecvH = 0;

    _DrvCsiDbgGetRecvSize(id, &uRecvW, &uRecvH);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "IDEAL_RECV_SIZE = %d, %d\n", gRecvSizeCheck[id].uImgW, gRecvSizeCheck[id].uImgH);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CUR_RECV_SIZE = %d, %d\n", uRecvW, uRecvH);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "LAST_ERR_SIZE = %d, %d\n", gRecvSizeCheck[id].uLastErrW, gRecvSizeCheck[id].uLastErrH);

    return str - sBuf;
}

int DrvCsiInit(u32 id)
{
    HalCsiRegInit(id);
    return 0;
}

int DrvCsiUninit(u32 id)
{
    HalCsiRegUninit(id);
    return 0;
}
