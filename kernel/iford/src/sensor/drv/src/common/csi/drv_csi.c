#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "../../../inc/csi/drv_csi.h"
#include "../../../inc/csi/csi_log.h"
#include "../../../../hal/pub/hal_csi_pub.h"
#include "../../../../hal/chip/iford/inc/hal_csi.h"

typedef struct
{
    u32 uImgW;
    u32 uImgH;
    u32 uLastErrW;
    u32 uLastErrH;
} CsiRecvSizeCheck_t;

u32 g_u32CsiPreClkRate[CSI_PAD_NUM];

u8 g_u32CsiPreSet[CSI_PAD_NUM];

CsiRecvSizeCheck_t gRecvSizeCheck[CSI_PAD_NUM];

int DRV_CSI_Init(u32 usmipi_pad)
{
    u32 u32ClkId;
    u32 i;

    for (i = 0; i < CSI_PAD_NUM; i++)
    {
        HalCsiConvertSnrClkId(i, &u32ClkId);
        if (u32ClkId == -2)
            continue;
        DRV_CSI_ClkInit(u32ClkId);
    }

    HalCsiRegInit(usmipi_pad);

    return 0;
}

int DRV_CSI_Uninit(u32 usmipi_pad)
{
    u32 u32ClkId;
    u32 i;

    for (i = 0; i < CSI_PAD_NUM; i++)
    {
        HalCsiConvertSnrClkId(i, &u32ClkId);
        if (u32ClkId == -2)
            continue;
        DRV_CSI_ClkDeInit(u32ClkId);
    }

    HalCsiRegUninit(usmipi_pad);

    return 0;
}

void DRV_CSI_SetClkDivMac(u32 usmipi_pad, CsiClkDiv_e csi_mac_div, u32 gate, u32 inv)
{
    HalCsiMacCkgMac(usmipi_pad, csi_mac_div, gate, inv);
}

void DRV_CSI_SetClkPreRate(u32 usmipi_pad, u32 clk)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return;

    g_u32CsiPreClkRate[usmipi_pad] = clk;
}

u32 DRV_CSI_GetClkPreRate(u32 usmipi_pad)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return 0;

    return g_u32CsiPreClkRate[usmipi_pad];
}

int DRV_CSI_SetClkRate(u32 usmipi_pad, u32 clk)
{
    u32 u32ClkId;

    if (!clk)
        return 0;

    HalCsiConvertSnrClkId(usmipi_pad, &u32ClkId);
    if (u32ClkId == -2)
        return 0;

    DRV_CSI_ClkSetRate(u32ClkId, clk);

    return 0;
}

u32 DRV_CSI_GetRateByIdx(u32 usmipi_pad, u32 idx)
{
    u32 u32ClkId;

    HalCsiConvertSnrClkId(usmipi_pad, &u32ClkId);
    if (u32ClkId == -2)
        return 0;

    return DRV_CSI_CLK_GetRateByIdx(u32ClkId, idx);
}

u32 DRV_CSI_GetClkDfs(u32 usmipi_pad, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator)
{
    u32 u32ClkId;

    HalCsiConvertSnrClkId(usmipi_pad, &u32ClkId);
    if (u32ClkId == -2)
        return 0;

    return DRV_CSI_CLK_GetClkDfs(u32ClkId, u8ExtClkNumerator, u8ExtClkDenominator);
}

int DRV_CSI_GetClkRate(u32 usmipi_pad, u32 *pclk, void *m)
{
    u32 u32ClkId;

    if (!pclk)
        return 0;

    HalCsiConvertSnrClkId(usmipi_pad, &u32ClkId);
    if (u32ClkId == -2)
        return 0;

    return DRV_CSI_ClkGetNodeRate(u32ClkId, pclk, m);
}

int DRV_CSI_SetClk(u32 usmipi_pad, u32 clk)
{
    u32 eClk;
    u32 u32ClkId;
    u32 u32Rate;

    if (HalCsiConvertCsiClk(clk, &eClk))
        return -2;

    if (HalCsiConvertSnrClkId(usmipi_pad, &u32ClkId) == -2)
        return -1;

    if (eClk == E_CSI_CLK_DISABLE)
    {
        DRV_CSI_SetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 1, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
        DRV_CSI_ClkDisable(u32ClkId);
    }
    else
    {
        DRV_CSI_SetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 0, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
        if (g_u32CsiPreClkRate[usmipi_pad])
            u32Rate = g_u32CsiPreClkRate[usmipi_pad];
        else
            u32Rate = clk * 1000;
        DRV_CSI_ClkSetRate(u32ClkId, u32Rate);
        DRV_CSI_ClkEnable(u32ClkId);
    }

    return 0;
}

int DRV_CSI_MacSoftwareReset(u32 id, CsiOnOff_e csi_on_off)
{
    HalCsiMacSoftwareReset(id, csi_on_off);

    return 0;
}

int DRV_CSI_MacVCEn(u32 id, u8 vc_en)
{
    HalCsiMacVCEn(id, vc_en);

    return 0;
}

int DRV_CSI_AtopPdCh(u32 id, u8 nEn)
{
    HalCsiAtopPdCh(id, nEn);

    return 0;
}

u32 Drv_CSI_SetAnaLaneSwap(u32 usmipi_pad, u32 lane_idx, unsigned char *Swap)
{
    return HalCSISetAnaLaneSwap(usmipi_pad, lane_idx, Swap);
}

u32 Drv_CSI_SetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect)
{
    return HalCSISetAnaLaneSelect(usmipi_pad, lane_num, laneselect);
}

void DRV_CSI_SetPreSet(u32 usmipi_pad)
{
    g_u32CsiPreSet[usmipi_pad] = 1;
}

int DRV_CSI_SetLane(u32 usmipi_pad, u16 lane, u8 bon_off)
{
    if (!g_u32CsiPreSet[usmipi_pad])
    {
        HalCsiHwReset(usmipi_pad);
        HalCsiMacInit(usmipi_pad);
        HalCsiAnaLaneInit(usmipi_pad);
        HalCsiAnaSetLane(usmipi_pad, lane);
    }
    else
    {
        g_u32CsiPreSet[usmipi_pad] = 0;
    }

    return 0;
}

void DrvCsiSetVc0HsMode(u16 usmipi_pad, CsiVirtualChannel_e virtual_ch_num, u16 hs_mode)
{
    HalCsiMacVirtualChannelHsyncMode(usmipi_pad, virtual_ch_num, hs_mode);
}

int DRV_CSI_SetLongPacket(u32 usmipi_pad, u16 ctl_cfg0_15, u16 ctl_cfg16_31, u16 ctl_cfg32_47)
{
    HalCsiMacDtEnable(usmipi_pad, ctl_cfg0_15, ctl_cfg16_31, ctl_cfg32_47);

    return 0;
}

int DrvCsiSetClkDataSkip(u32 usmipi_pad, u8 rx_clk_skip_ns, u8 rx_data_skip_ns)
{
    HalCsiAnaSkipHsInHSRXMode(usmipi_pad, rx_clk_skip_ns, rx_data_skip_ns);

    return 0;
}

int DRV_CSI_SetHdrMode(u16 usmipi_pad, CsiHdrMode_e csi_hdr_mode, u8 bon_off)
{
    HalCsiMacHDRType(usmipi_pad, csi_hdr_mode, bon_off);

    return 0;
}

int DRV_CSI_SetYuvOrderSwap(u32 usmipi_pad, u8 swap)
{
    HalCsiMacYuv4228bitOutMode(usmipi_pad, swap);

    return 0;
}

s32 DRV_CSI_QueryLaneNum(u32 usmipi_pad, u8 *lane_num)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        *lane_num = 0;
    else
        *lane_num = HalCsiGetLaneNum(usmipi_pad);

    return 0;
}

s32 DRV_CSI_SetPatternGen(u32 usmipi_pad, u8 lane_num, CsiPatGenCfg_t tCsiPatgenCfg, u8 u8Enable)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return -1;

    DRV_CSI_SetLane(usmipi_pad, lane_num, u8Enable);
    HalCsiSetPatGen(usmipi_pad, lane_num, tCsiPatgenCfg, u8Enable);

    return 0;
}

void DRV_CSI_DbgSetRecvSize(u32 usmipi_pad, u32 uImgW, u32 uImgH)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return;

    gRecvSizeCheck[usmipi_pad].uImgW = uImgW;
    gRecvSizeCheck[usmipi_pad].uImgH = uImgH;
    gRecvSizeCheck[usmipi_pad].uLastErrW = 0;
    gRecvSizeCheck[usmipi_pad].uLastErrH = 0;
}

int DRV_CSI_DbgChkRecvSize(u32 usmipi_pad)
{
    u32 u32PixCnt = 0;
    u32 u32LineCnt = 0;

    if (usmipi_pad >= CSI_PAD_NUM)
        return -2;

    HalCsiMacGetRecvSize(usmipi_pad, &u32PixCnt, &u32LineCnt);

    if (gRecvSizeCheck[usmipi_pad].uImgW != u32PixCnt || gRecvSizeCheck[usmipi_pad].uImgH != u32LineCnt)
    {
        gRecvSizeCheck[usmipi_pad].uLastErrW = u32PixCnt;
        gRecvSizeCheck[usmipi_pad].uLastErrH = u32LineCnt;
    }

    return 0;
}

int DRV_CSI_DbgShowRecvSize(u32 usmipi_pad, void *m)
{
    u32 u32PixCnt = 0;
    u32 u32LineCnt = 0;
    Csi_Datalane_status_t stStatus;
    u8 i;

    HalCsiMacGetRecvSize(usmipi_pad, &u32PixCnt, &u32LineCnt);

    CamProcSeqPrintf(m, "IDEAL_RECV_SIZE = %d, %d\n", gRecvSizeCheck[usmipi_pad].uImgW, gRecvSizeCheck[usmipi_pad].uImgH);
    CamProcSeqPrintf(m, "CUR_RECV_SIZE = %d, %d\n", u32PixCnt, u32LineCnt);
    CamProcSeqPrintf(m, "LAST_ERR_SIZE = %d, %d\n", gRecvSizeCheck[usmipi_pad].uLastErrW, gRecvSizeCheck[usmipi_pad].uLastErrH);

    HalCsiAnaGetDatalaneStatus(usmipi_pad, &stStatus);
    CamProcSeqPrintf(m, "RECV_%dDlane Out = %x", stStatus.u8LaneCnt, stStatus.u16Status[0]);
    for (i = 1; i < stStatus.u8LaneCnt; i++)
        CamProcSeqPrintf(m, " %x", stStatus.u16Status[i]);
    CamProcSeqPrintf(m, "\n");

    return 0;
}

void DRV_CSI_DbgSetMask(u32 nSnrPad, u32 nMask)
{
    HalCsiMacErrIntMaskSet(nSnrPad, nMask);
}

int DRV_CSI_DbgGetMask(void *m)
{
    CamProcSeqPrintf(m, "sensor 0 csi dbg mask = 0x%x\n", HalCsiMacErrIntMaskGet(0));
    CamProcSeqPrintf(m, "sensor 2 csi dbg mask = 0x%x\n", HalCsiMacErrIntMaskGet(2));
    CamProcSeqPrintf(m, "\n");

    return 0;
}

void DRV_CSI_RptSetMask(u32 nSnrPad, u32 nMask)
{
    HalCsiMacRptIntMaskSet(nSnrPad, nMask);
}

int DRV_CSI_RptGetMask(void *m)
{
    CamProcSeqPrintf(m, "sensor 0 csi rpt mask = 0x%x\n", HalCsiMacRptIntMaskGet(0));
    CamProcSeqPrintf(m, "sensor 2 csi rpt mask = 0x%x\n", HalCsiMacRptIntMaskGet(2));
    CamProcSeqPrintf(m, "\n");

    return 0;
}
