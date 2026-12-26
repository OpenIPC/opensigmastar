#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_csi.h"
#include "csi_log.h"
#include "hal_csi_pub.h"
#include "sensor_macros.h"

typedef struct
{
    u32 uImgW;
    u32 uImgH;
    u32 uLastErrW;
    u32 uLastErrH;
} CsiRecvSizeCheck_t;

CamOsRwsem_t gp_gCsiApiCallRwsem;
u32 g_u32CsiPreClkRate[CSI_PAD_NUM];
u8 g_u32CsiPreSet[CSI_PAD_NUM];

int DRV_CSI_Init(u32 usmipi_pad)
{
    u32 nSnrPad;
    u32 nSnrClkId;

    for (nSnrPad = 0; nSnrPad < CSI_PAD_NUM; nSnrPad++)
    {
        if (HAL_CSI_ConvertSnrClkId(nSnrPad, &nSnrClkId) == -2)
            continue;
        DRV_CSI_ClkInit(nSnrClkId);
    }

    HAL_CSI_RegInit(usmipi_pad);

    return 0;
}

int DRV_CSI_Uninit(u32 usmipi_pad)
{
    u32 nSnrPad;
    u32 nSnrClkId;

    for (nSnrPad = 0; nSnrPad < CSI_PAD_NUM; nSnrPad++)
    {
        if (HAL_CSI_ConvertSnrClkId(nSnrPad, &nSnrClkId) == -2)
            continue;
        DRV_CSI_ClkDeInit(nSnrClkId);
    }

    HAL_CSI_RegUninit(usmipi_pad);

    return 0;
}

void DRV_CSI_SetClkDivMac(u32 usmipi_pad, CsiClkDiv_e csi_mac_div, u32 gate, u32 inv)
{
    HAL_CSI_MacCkgMac(usmipi_pad, csi_mac_div, gate, inv);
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
    u32 nSnrClkId = 0;

    if (!clk)
        return 0;

    HAL_CSI_ConvertSnrClkId(usmipi_pad, &nSnrClkId);
    if (nSnrClkId == -2)
        return 0;

    DRV_CSI_ClkSetRate(nSnrClkId, clk);

    return 0;
}

u32 DRV_CSI_GetRateByIdx(u32 usmipi_pad, u32 idx)
{
    u32 nSnrClkId = 0;
    u32 ret = 0;

    HAL_CSI_ConvertSnrClkId(usmipi_pad, &nSnrClkId);
    if (nSnrClkId != -2)
        ret = DRV_CSI_ClkGetRateByIdx(nSnrClkId, idx);

    return ret;
}

u32 DRV_CSI_GetClkDfs(u32 usmipi_pad, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator)
{
    u32 u32SnrClkId = 0;
    u32 ret = 0;

    HAL_CSI_ConvertSnrClkId(usmipi_pad, &u32SnrClkId);
    if (u32SnrClkId != -2)
        ret = DRV_CSI_ClkGetClkDfs(u32SnrClkId, u8ExtClkNumerator, u8ExtClkDenominator);

    return ret;
}

int DRV_CSI_GetClkRate(u32 usmipi_pad, u32 *pclk, void *m)
{
    u32 nSnrClkId = 0;
    int ret = 0;

    if (!pclk)
        return 0;

    HAL_CSI_ConvertSnrClkId(usmipi_pad, &nSnrClkId);
    if (nSnrClkId != -2)
        ret = DRV_CSI_ClkGetNodeRate(nSnrClkId, pclk, m);

    return ret;
}

int DRV_CSI_SetClk(u32 usmipi_pad, CUS_CSI_CLK eClk)
{
    u32 u32Clk = 0;
    u32 u32ClkRate;
    u32 u32SnrClkId;

    if (HAL_CSI_ConvertCsiClk(eClk, &u32Clk))
        return -2;

    if (HAL_CSI_ConvertSnrClkId(usmipi_pad, &u32SnrClkId) == -2)
        return -1;

    if (u32Clk == 0)
    {
        DRV_CSI_SetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 1, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
        DRV_CSI_ClkDisable(u32SnrClkId);
    }
    else
    {
        DRV_CSI_SetClkDivMac(usmipi_pad, E_CSI_CLK_DIV_1, 0, E_CSI_CLK_POLARITY_HIGH_ACTIVE);
        u32ClkRate = g_u32CsiPreClkRate[usmipi_pad];
        if (!u32ClkRate)
            u32ClkRate = u32Clk * 1000;
        DRV_CSI_ClkSetRate(u32SnrClkId, u32ClkRate);
        DRV_CSI_ClkEnable(u32SnrClkId);
    }

    return 0;
}

int DRV_CSI_MacSoftwareReset(u32 id, CsiOnOff_e csi_on_off)
{
    HAL_CSI_MacSoftwareReset(id, csi_on_off);

    return 0;
}

int DRV_CSI_MacVCEn(u32 id, u8 vc_en)
{
    HAL_CSI_MacVCEn(id, vc_en);

    return 0;
}

int DRV_CSI_AtopPdCh(u32 id, u8 nEn)
{
    HAL_CSI_AtopPdCh(id, nEn);

    return 0;
}

u32 DRV_CSI_SetAnaLaneSwap(u32 usmipi_pad, u32 lane_idx, unsigned char *Swap)
{
    return HAL_CSI_SetAnaLaneSwap(usmipi_pad, lane_idx, Swap);
}

u32 DRV_CSI_SetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect)
{
    return HAL_CSI_SetAnaLaneSelect(usmipi_pad, lane_num, laneselect);
}

void DRV_CSI_SetPreSet(u32 usmipi_pad)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return;

    g_u32CsiPreSet[usmipi_pad] = 1;
}

int DRV_CSI_SetLane(u32 usmipi_pad, u16 lane, u8 bon_off)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return -2;

    if (!g_u32CsiPreSet[usmipi_pad])
    {
        HAL_CSI_HwReset(usmipi_pad);
        HAL_CSI_MacInit(usmipi_pad);
        HAL_CSI_AnaLaneInit(usmipi_pad);
        HAL_CSI_AnaSetLane(usmipi_pad, lane);
    }
    else
    {
        g_u32CsiPreSet[usmipi_pad] = 0;
    }

    return 0;
}

void DRV_CSI_SetVc0HsMode(u16 usmipi_pad, CsiVirtualChannel_e virtual_ch_num, u16 hs_mode)
{
    HAL_CSI_MacVirtualChannelHsyncMode(usmipi_pad, virtual_ch_num, hs_mode);
}

int DRV_CSI_SetLongPacket(u32 usmipi_pad, u16 ctl_cfg0_15, u16 ctl_cfg16_31, u16 ctl_cfg32_47)
{
    HAL_CSI_MacDtEnable(usmipi_pad, ctl_cfg0_15, ctl_cfg16_31, ctl_cfg32_47);

    return 0;
}

int DRV_CSI_SetClkDataSkip(u32 usmipi_pad, u8 rx_clk_skip_ns, u8 rx_data_skip_ns)
{
    HAL_CSI_AnaSkipHsInHSRXMode(usmipi_pad, rx_clk_skip_ns, rx_data_skip_ns);

    return 0;
}

int DRV_CSI_SetHdrMode(u16 usmipi_pad, CsiHdrMode_e csi_hdr_mode, u8 bon_off)
{
    HAL_CSI_MacHDRType(usmipi_pad, csi_hdr_mode, bon_off);

    return 0;
}

int DRV_CSI_SetYuvOrderSwap(u32 usmipi_pad, u8 swap)
{
    HAL_CSI_MacYuv4228bitOutMode(usmipi_pad, swap);

    return 0;
}

s32 DRV_CSI_QueryLaneNum(u32 usmipi_pad, u8 *lane_num)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        *lane_num = 0;
    else
        *lane_num = HAL_CSI_GetLaneNum(usmipi_pad);

    return 0;
}

s32 DRV_CSI_SetPatternGen(u32 usmipi_pad, u8 lane_num, CsiPatGenCfg_t tCsiPatgenCfg, u8 u8Enable)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return -1;

    DRV_CSI_SetLane(usmipi_pad, lane_num, u8Enable);
    HAL_CSI_SetPatGen(usmipi_pad, lane_num, tCsiPatgenCfg, u8Enable);

    return 0;
}

CsiRecvSizeCheck_t g_recvSizeCheck[CSI_PAD_NUM];

void DRV_CSI_DbgSetRecvSize(u32 usmipi_pad, u32 uImgW, u32 uImgH)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return;

    g_recvSizeCheck[usmipi_pad].uImgW = uImgW;
    g_recvSizeCheck[usmipi_pad].uImgH = uImgH;
    g_recvSizeCheck[usmipi_pad].uLastErrW = 0;
    g_recvSizeCheck[usmipi_pad].uLastErrH = 0;
}

int DRV_CSI_DbgChkRecvSize(u32 usmipi_pad)
{
    u32 uRecvW = 0;
    u32 uRecvH = 0;

    if (usmipi_pad >= CSI_PAD_NUM)
        return -2;

    HAL_CSI_MacGetRecvSize(usmipi_pad, &uRecvW, &uRecvH, 0);

    if (g_recvSizeCheck[usmipi_pad].uImgW != uRecvW || g_recvSizeCheck[usmipi_pad].uImgH != uRecvH)
    {
        g_recvSizeCheck[usmipi_pad].uLastErrW = uRecvW;
        g_recvSizeCheck[usmipi_pad].uLastErrH = uRecvH;
    }

    return 0;
}

int DRV_CSI_DbgShowRecvSize(u32 usmipi_pad, void *m)
{
    u32 uRecvW = 0;
    u32 uRecvH = 0;
    u8 i;
    Csi_Datalane_status_t stCfg;

    if (usmipi_pad >= CSI_PAD_NUM)
        return -2;

    HAL_CSI_MacGetRecvSize(usmipi_pad, &uRecvW, &uRecvH, 0);

    CamProcSeqPrintf(m, "IDEAL_RECV_SIZE = %d, %d\n", g_recvSizeCheck[usmipi_pad].uImgW, g_recvSizeCheck[usmipi_pad].uImgH);
    CamProcSeqPrintf(m, "CUR_RECV_SIZE = %d, %d\n", uRecvW, uRecvH);
    CamProcSeqPrintf(m, "LAST_ERR_SIZE = %d, %d\n", g_recvSizeCheck[usmipi_pad].uLastErrW, g_recvSizeCheck[usmipi_pad].uLastErrH);

    HAL_CSI_AnaGetDatalaneStatus(usmipi_pad, &stCfg);
    CamProcSeqPrintf(m, "RECV_%dDlane Out = %x", stCfg.u8LaneCnt, stCfg.u16Status[0]);
    for (i = 1; i < stCfg.u8LaneCnt; i++)
        CamProcSeqPrintf(m, " %x", stCfg.u16Status[i]);
    CamProcSeqPrintf(m, "\n");

    return 0;
}

void DRV_CSI_DbgSetMask(u32 nSnrPad, u32 nMask)
{
    HAL_CSI_MacErrIntMaskSet(nSnrPad, nMask);
}

int DRV_CSI_DbgGetMask(void *m)
{
    CamProcSeqPrintf(m, "sensor 0 csi dbg mask = 0x%x\n", HAL_CSI_MacErrIntMaskGet(0));
    CamProcSeqPrintf(m, "sensor 2 csi dbg mask = 0x%x\n", HAL_CSI_MacErrIntMaskGet(2));
    CamProcSeqPrintf(m, "\n");

    return 0;
}

void DRV_CSI_RptSetMask(u32 nSnrPad, u32 nMask)
{
    HAL_CSI_MacRptIntMaskSet(nSnrPad, nMask);
}

int DRV_CSI_RptGetMask(void *m)
{
    CamProcSeqPrintf(m, "sensor 0 csi rpt mask = 0x%x\n", HAL_CSI_MacRptIntMaskGet(0));
    CamProcSeqPrintf(m, "sensor 2 csi rpt mask = 0x%x\n", HAL_CSI_MacRptIntMaskGet(2));
    CamProcSeqPrintf(m, "\n");

    return 0;
}

int DRV_CSI_GetRecvSize(u32 usmipi_pad, u32 *pPixCnt, u32 *pLineCnt, MI_BOOL clearEnable)
{
    if (usmipi_pad >= CSI_PAD_NUM)
        return -2;

    HAL_CSI_MacGetRecvSize(usmipi_pad, pPixCnt, pLineCnt, clearEnable);

    return 0;
}
