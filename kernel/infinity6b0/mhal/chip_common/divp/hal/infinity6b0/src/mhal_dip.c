#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../drv/inc/linux/dip_dbg.h"
#include "../pub/mhal_dip.h"
#include "../../common/mhal_dip_common.h"
#include "cam_os_wrapper.h"

extern unsigned long gDipReqNum;
extern unsigned long gDipReqThd;
extern unsigned long gDipDevReport;

void HAL_XC_DIP_Clk_On(void *pstCmdQInfo, SCALER_DIP_WIN eWindow, long unsigned int ulClk);
void HAL_XC_DIP_Clk_Off(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
MS_BOOL HAL_XC_DIP_CheckSetDIPRTileReqNum(ST_XC_DIP_PROPERTY *pstDIPRProperty);
MS_BOOL HAL_XC_DIP_CheckSetDIPTileReqNum(ST_XC_DIP_PROPERTY *pstDIPWProperty);
MS_BOOL HAL_XC_DIP_CheckWidthLimit(MS_U16 u16Width);
MS_BOOL HAL_XC_DIP_CheckDmaWidthAlignSupport(MS_U16 u16Width, EN_DRV_XC_DWIN_DATA_FMT enDataFmt);
MS_BOOL HAL_XC_DIP_CheckDmaStrideAlignSupport(MS_U16 u16Stride, EN_DRV_XC_DWIN_DATA_FMT enDataFmt);
MS_BOOL HAL_XC_DIP_CheckDmaFormatSupport(EN_DRV_XC_DWIN_DATA_FMT enDataFmt);
MS_BOOL HAL_XC_DIP_CheckDmaBaseAddressSupport(MS_U64 *p64Addr, EN_DRV_XC_DWIN_DATA_FMT enDataFmt);
MS_BOOL HAL_XC_DIP_CheckRotFormatSupport(EN_DRV_XC_DWIN_DATA_FMT enDataFmt);
void HAL_XC_DIP_CheckInputSrcDataCorrect(MS_U32 u32Sel, MS_U64 *p64Addr, MS_U16 *p16Stride);
MS_BOOL HAL_XC_DIP_CheckMirrorNeedUVSwap(ST_XC_DIP_PROPERTY *pstDIPRProperty, MS_BOOL bH, MS_BOOL bV);
void HAL_XC_DIP_Reset(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_EnsureIdle(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
void HAL_XC_HvspSRAMDump(void *pstCmdQInfo, unsigned int u32Sram, unsigned int u32reg, HalDipHvspSramColorType_e eChromaEn);
inline MS_BOOL HAL_XC_HvspSramDump(void *pstCmdQInfo, HalDipHvspSramDumpType_e endump, unsigned int u32Sram, HalDipHvspSramColorType_e eChromaEn);
void HAL_XC_HvspSetModeYHo(void *pstCmdQInfo, HalDipHvspFilterMode_e enFilterMode);
void HAL_XC_HvspSetModeYVe(void *pstCmdQInfo, HalDipHvspFilterMode_e enFilterMode);
void HAL_XC_HvspSetHorizotnalScalingConfig(void *pstCmdQInfo, MS_BOOL bEn, MS_U32 u32Ratio);
void HAL_XC_HvspSetVerticalScalingConfig(void *pstCmdQInfo, MS_BOOL bEn, MS_U32 u32Ratio);
void HAL_XC_DIP_InitReportSetting(void *pstCmdQInfo, void **devinfo, MS_U32 *enType);
void HAL_XC_DIP_Init(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_SetYCSwap(void *pstCmdQInfo, ST_XC_DIP_YCSwap *pCfg);
void HAL_XC_DIP_SetUVSwap(void *pstCmdQInfo, ST_XC_DIP_UVSwap *pCfg);
void HAL_XC_DIP_SetInputSrc(void *pstCmdQInfo, MS_U32 u32Sel, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_SetMirror(void *pstCmdQInfo, MS_BOOL bHMirror, MS_BOOL bVMirror, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_SetRotation(void *pstCmdQInfo, ST_XC_DIP_Rotation *pCfg);
void HAL_XC_DIP_SetWriteFmt(void *pstCmdQInfo, EN_DRV_XC_DWIN_DATA_FMT fmt, SCALER_DIP_WIN eWindow);
inline void HAL_XC_DIP_SetRGBSwap(void *pstCmdQInfo, MS_BOOL bRGBSwap, SCALER_DIP_WIN eWindow, MS_BOOL mode);
void HAL_XC_DIP_SetCrop(void *pstCmdQInfo, ST_XC_DIP_CROP *pstCropCfg);
void HAL_XC_DIP_CheckCropEnable(ST_XC_DIP_CROP *pstCropCfg);
void HAL_XC_DIP_CheckHvspEnable(ST_XC_DIP_HVSP *pstHvspCfg);
void HAL_XC_DIP_SetScaling(void *pstCmdQInfo, ST_XC_DIP_HVSP *pstHvspCfg);
void HAL_XC_DIP_SetMiuSelect(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPProperty, SCALER_DIP_WIN eWindow, MS_BOOL mode);
void HAL_XC_DIP_SetDIPRProperty(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPRProperty, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_SetDIPRTileReqNum(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPRProperty, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_SetDIPWProperty(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPWProperty, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_SetDIPTileReqNum(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPWProperty, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_CheckToSetY2R(ST_XC_DIP_RYTrans *pstRYTran);
void HAL_XC_DIP_SetY2R(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_CheckToSetR2Y(ST_XC_DIP_RYTrans *pstRYTran);
void HAL_XC_DIP_SetR2Y(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_Set4k_422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
inline void HAL_XC_DIP_Setf422en(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_Set422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_Setf422en_osd(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_SetHWIdleStatus(void *pstCmdQInfo, MS_U16 bIdle);
MS_U16 HAL_XC_DIP_GetHWIdleStatus(void);
void HAL_XC_DIP_SetHWFrameCnt(void *pstCmdQInfo, MS_U16 u16FrameCnt);
MS_U16 HAL_XC_DIP_GetHWFrameCnt(void);
void HAL_XC_DIP_SetHWCh(void *pstCmdQInfo, MS_U16 u16Ch);
MS_U16 HAL_XC_DIP_GetHWCh(void);
void HAL_XC_DIP_Trigger(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_EnableIntr(void *pstCmdQInfo, MS_U16 u8mask, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_CMDQ_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow);
void HAL_XC_DIP_Int_Sel(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
MS_U16 HAL_XC_DIP_GetBPP(EN_DRV_XC_DWIN_DATA_FMT fbFmt);
MS_U16 HAL_XC_DIP_GetIntrStatus(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
void HAL_CMDQ_MultiWrite_Init(void);
MS_BOOL HAL_CMDQ_MultiWrite_End(void *pstCmdQInfo);
void DIP_W2BYTEMSK_CMDQ(MHAL_CMDQ_CmdqInterface_t *CmdQ, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask);
void DIP_W2BYTE_CMDQ(MHAL_CMDQ_CmdqInterface_t *CmdQ, MS_U32 u32Reg, MS_U16 u16Val);
MS_S32 HAL_XC_DIP_GetChipCapbility(ST_XC_DIP_Cap *pCfg, MS_U32 *pu32Caps);

MS_BOOL buseCMDQ;

MS_BOOL gbInputSrc;

MS_U32 g_u32CmdQWriteBurstSize;

MHAL_CMDQ_MultiCmdBufMask_t gCmdQWriteMaskBuf[128];

static const MS_U16 _gu16WidthLimit[34] = {
    1072, 1136, 1168, 1264, 1328, 1424, 1552, 1616, 1648, 1712, 1744, 1808, 2032, 2096, 2192, 2224, 2384, 2416, 2512,
    2608, 2672, 2768, 2864, 2896, 3056, 3088, 3152, 3184, 3376, 3568, 3632, 3664, 3728, 3824,
};

void HAL_XC_DIP_Clk_On(void *pstCmdQInfo, SCALER_DIP_WIN eWindow, long unsigned int ulClk)
{
    MS_U16 u16Val;

    if (ulClk == 320000000)
    {
        u16Val = 0;
    }
    else if (ulClk == 172000000)
    {
        u16Val = 0x10;
    }
    else if (ulClk == 384000000)
    {
        u16Val = 4;
    }
    else if (ulClk == 216000000)
    {
        u16Val = 8;
    }
    else if (ulClk == 192000000)
    {
        u16Val = 0xc;
    }
    else if (ulClk == 160000000)
    {
        u16Val = 0x14;
    }
    else
    {
        u16Val = 0;
        CamOsPrintf("\x1b[1;31mWrong Clock! (%ld), default use %ld\n\x1b[0m",__FUNCTION__,ulClk,320000000);
        ulClk = 320000000;
    }
    if (gDipDbgLvl != 0)
    {
        CamOsPrintf("\0017[%s]DIP CLK = %ld\n",__FUNCTION__,ulClk);
    }
    if (gDipDbgLvl != 0)
    {
        CamOsPrintf("\0017[%s]reg_dip_clk = 0x%x\n",__FUNCTION__,u16Val);
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x207148,0,1);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x207148,0,2);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x207148,u16Val,0x1c);
}

void HAL_XC_DIP_Clk_Off(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo, 0x207148, 1, 1);
}

MS_BOOL HAL_XC_DIP_CheckSetDIPRTileReqNum(ST_XC_DIP_PROPERTY *pstDIPRProperty)
{
    return pstDIPRProperty->enDataFmt == XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER;
}

MS_BOOL HAL_XC_DIP_CheckSetDIPTileReqNum(ST_XC_DIP_PROPERTY *pstDIPWProperty)
{
    return pstDIPWProperty->enDataFmt < XC_DWIN_DATA_FMT_MAX;
}

MS_BOOL HAL_XC_DIP_CheckWidthLimit(MS_U16 u16Width)
{
    short sVar1;
    MS_U16 *pMVar2;

    sVar1 = 0x22;
    pMVar2 = _gu16WidthLimit;
    do
    {
        if (*pMVar2 == u16Width)
            return 1;
        sVar1 = sVar1 + -1;
        pMVar2 = pMVar2 + 1;
    } while (sVar1 != 0);
    return 0;
}

MS_BOOL HAL_XC_DIP_CheckDmaWidthAlignSupport(MS_U16 u16Width, EN_DRV_XC_DWIN_DATA_FMT enDataFmt)
{
    return (u8)u16Width & 1;
}

MS_BOOL HAL_XC_DIP_CheckDmaStrideAlignSupport(MS_U16 u16Stride, EN_DRV_XC_DWIN_DATA_FMT enDataFmt)
{
    u8 bVar1;

    bVar1 = u16Stride & 0xf;
    if (!(u16Stride & 0xf))
        return bVar1;
    return 1;
}

MS_BOOL HAL_XC_DIP_CheckDmaFormatSupport(EN_DRV_XC_DWIN_DATA_FMT enDataFmt)
{
    return XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER < enDataFmt;
}

MS_BOOL HAL_XC_DIP_CheckDmaBaseAddressSupport(MS_U64 *p64Addr, EN_DRV_XC_DWIN_DATA_FMT enDataFmt)
{
    if ((enDataFmt == XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER) && ((p64Addr[1] & 0xf) != 0))
    {
        return 1;
    }
    return (*p64Addr & 0xf) != 0;
}

MS_BOOL HAL_XC_DIP_CheckRotFormatSupport(EN_DRV_XC_DWIN_DATA_FMT enDataFmt)
{
    return 0;
}

MS_BOOL HAL_XC_DIP_CheckMirrorNeedUVSwap(ST_XC_DIP_PROPERTY *pstDIPRProperty, MS_BOOL bH, MS_BOOL bV)
{
    if ((pstDIPRProperty->enDataFmt & ~XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER) == XC_DWIN_DATA_FMT_YUV422 )
    {
        return bH != 0;
    }
    return 0;
}

void HAL_XC_DIP_Reset(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475fc,1,1);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475fc,0,1);
}

void HAL_XC_DIP_EnsureIdle(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_SetHWIdleStatus(pstCmdQInfo,0);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475fc,1,1);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475fc,0,1);
}

unsigned char MST_SRAM1_Main_DIP[640] = {
    41, 155, 130, 65, 134, 41, 153, 98, 193, 134, 43, 151, 50, 193, 134, 44, 151, 18, 65, 135, 45, 151, 2, 65, 135,
    46, 149, 194, 64, 136, 48, 147, 146, 64, 136, 49, 149, 130, 192, 136, 50, 147, 98, 192, 136, 50, 139, 34, 192,
    136, 51, 141, 18, 64, 137, 52, 139, 34, 128, 137, 53, 135, 98, 0, 138, 54, 135, 114, 0, 138, 55, 133, 178, 0, 139,
    56, 129, 226, 0, 139, 57, 129, 2, 129, 139, 57, 123, 50, 129, 139, 58, 123, 82, 1, 140, 59, 119, 162, 1, 141, 60,
    115, 210, 1, 141, 61, 113, 242, 1, 141, 62, 109, 50, 130, 141, 61, 105, 98, 130, 142, 62, 99, 162, 130, 142, 63,
    97, 210, 2, 143, 63, 89, 18, 3, 143, 63, 87, 66, 3, 144, 64, 83, 130, 131, 144, 64, 77, 178, 131, 144, 64, 75,
    210, 3, 145, 65, 71, 2, 4, 145, 66, 65, 98, 4, 146, 65, 61, 114, 4, 146, 66, 57, 178, 132, 146, 65, 49, 242, 4,
    147, 66, 45, 34, 5, 147, 66, 41, 98, 5, 148, 66, 35, 146, 5, 148, 66, 29, 210, 133, 148, 67, 25, 18, 6, 149, 66,
    17, 66, 6, 149, 67, 13, 146, 6, 150, 66, 5, 210, 134, 150, 66, 1, 242, 134, 150, 66, 247, 81, 7, 151, 66, 245, 97,
    7, 151, 65, 235, 193, 7, 152, 66, 229, 17, 136, 152, 65, 223, 49, 136, 152, 65, 217, 113, 8, 153, 64, 207, 177, 8,
    153, 65, 205, 225, 136, 153, 64, 197, 33, 9, 154, 64, 189, 97, 9, 154, 63, 181, 161, 137, 154, 62, 173, 209, 137,
    154, 62, 169, 17, 138, 155, 62, 163, 81, 10, 156, 62, 155, 161, 138, 156, 61, 145, 225, 138, 156, 61, 139, 33, 11,
    157, 60, 129, 97, 11, 157, 60, 125, 145, 139, 157, 41, 155, 130, 65, 134, 41, 153, 98, 193, 134, 43, 151, 50, 193,
    134, 44, 151, 18, 65, 135, 45, 151, 2, 65, 135, 46, 149, 194, 64, 136, 48, 147, 146, 64, 136, 49, 149, 130, 192,
    136, 50, 147, 98, 192, 136, 50, 139, 34, 192, 136, 51, 141, 18, 64, 137, 52, 139, 34, 128, 137, 53, 135, 98, 0,
    138, 54, 135, 114, 0, 138, 55, 133, 178, 0, 139, 56, 129, 226, 0, 139, 57, 129, 2, 129, 139, 57, 123, 50, 129,
    139, 58, 123, 82, 1, 140, 59, 119, 162, 1, 141, 60, 115, 210, 1, 141, 61, 113, 242, 1, 141, 62, 109, 50, 130, 141,
    61, 105, 98, 130, 142, 62, 99, 162, 130, 142, 63, 97, 210, 2, 143, 63, 89, 18, 3, 143, 63, 87, 66, 3, 144, 64, 83,
    130, 131, 144, 64, 77, 178, 131, 144, 64, 75, 210, 3, 145, 65, 71, 2, 4, 145, 66, 65, 98, 4, 146, 65, 61, 114, 4,
    146, 66, 57, 178, 132, 146, 65, 49, 242, 4, 147, 66, 45, 34, 5, 147, 66, 41, 98, 5, 148, 66, 35, 146, 5, 148, 66,
    29, 210, 133, 148, 67, 25, 18, 6, 149, 66, 17, 66, 6, 149, 67, 13, 146, 6, 150, 66, 5, 210, 134, 150, 66, 1, 242,
    134, 150, 66, 247, 81, 7, 151, 66, 245, 97, 7, 151, 65, 235, 193, 7, 152, 66, 229, 17, 136, 152, 65, 223, 49, 136,
    152, 65, 217, 113, 8, 153, 64, 207, 177, 8, 153, 65, 205, 225, 136, 153, 64, 197, 33, 9, 154, 64, 189, 97, 9, 154,
    63, 181, 161, 137, 154, 62, 173, 209, 137, 154, 62, 169, 17, 138, 155, 62, 163, 81, 10, 156, 62, 155, 161, 138,
    156, 61, 145, 225, 138, 156, 61, 139, 33, 11, 157, 60, 129, 97, 11, 157, 60, 125, 145, 139, 157,
};

unsigned char MST_SRAM2_Main_DIP[640] = {
    61, 222, 208, 131, 11, 61, 222, 208, 131, 11, 61, 222, 224, 3, 11, 61, 224, 224, 131, 10, 60, 224, 240, 131, 10,
    60, 224, 240, 131, 10, 60, 224, 0, 4, 10, 60, 226, 0, 132, 9, 60, 226, 16, 4, 9, 60, 226, 16, 4, 9, 59, 226, 32,
    4, 9, 59, 228, 32, 132, 8, 59, 228, 32, 132, 8, 59, 228, 48, 4, 8, 59, 228, 48, 4, 8, 58, 228, 64, 4, 8, 58, 228,
    64, 4, 8, 58, 230, 64, 132, 7, 58, 230, 80, 4, 7, 58, 230, 80, 4, 7, 57, 230, 96, 4, 7, 57, 230, 96, 4, 7, 57,
    230, 112, 132, 6, 57, 230, 112, 132, 6, 56, 230, 128, 132, 6, 56, 230, 128, 132, 6, 56, 230, 128, 132, 6, 55, 230,
    144, 132, 6, 55, 230, 144, 132, 6, 55, 230, 144, 132, 6, 55, 230, 144, 132, 6, 54, 230, 160, 132, 6, 54, 230, 176,
    4, 6, 54, 230, 176, 4, 6, 53, 230, 192, 4, 6, 53, 230, 192, 4, 6, 53, 230, 192, 4, 6, 53, 230, 192, 4, 6, 52, 230,
    208, 4, 6, 52, 230, 208, 4, 6, 52, 230, 208, 4, 6, 51, 230, 224, 4, 6, 51, 230, 224, 4, 6, 51, 230, 224, 4, 6, 51,
    230, 224, 4, 6, 50, 230, 224, 132, 6, 50, 228, 240, 132, 6, 50, 228, 240, 132, 6, 49, 228, 0, 133, 6, 49, 228, 0,
    133, 6, 49, 228, 0, 133, 6, 48, 228, 16, 133, 6, 48, 228, 16, 133, 6, 48, 228, 16, 133, 6, 48, 228, 16, 133, 6,
    47, 228, 32, 133, 6, 47, 228, 32, 133, 6, 47, 228, 32, 133, 6, 46, 226, 48, 5, 7, 46, 226, 48, 5, 7, 46, 226, 48,
    5, 7, 45, 226, 64, 5, 7, 45, 226, 64, 5, 7, 45, 226, 64, 5, 7, 45, 226, 64, 5, 7, 44, 226, 64, 133, 7, 44, 224,
    80, 133, 7, 44, 224, 80, 133, 7, 43, 224, 96, 133, 7, 43, 224, 96, 133, 7, 43, 224, 96, 133, 7, 42, 224, 96, 5, 8,
    42, 224, 96, 5, 8, 42, 222, 112, 5, 8, 42, 222, 112, 5, 8, 41, 222, 128, 5, 8, 41, 222, 128, 5, 8, 41, 222, 128,
    5, 8, 40, 222, 128, 133, 8, 40, 222, 128, 133, 8, 40, 220, 144, 133, 8, 40, 220, 144, 133, 8, 39, 220, 144, 5, 9,
    38, 220, 160, 5, 9, 38, 220, 160, 5, 9, 38, 220, 160, 5, 9, 38, 218, 176, 5, 9, 38, 218, 176, 5, 9, 38, 218, 176,
    5, 9, 37, 218, 176, 133, 9, 37, 218, 176, 133, 9, 37, 216, 192, 133, 9, 37, 216, 192, 133, 9, 36, 216, 192, 5, 10,
    36, 216, 192, 5, 10, 35, 216, 208, 5, 10, 35, 216, 208, 5, 10, 35, 216, 208, 5, 10, 35, 214, 224, 5, 10, 35, 214,
    224, 5, 10, 34, 214, 224, 133, 10, 34, 214, 224, 133, 10, 34, 212, 240, 133, 10, 33, 212, 240, 5, 11, 33, 212,
    240, 5, 11, 33, 212, 240, 5, 11, 33, 212, 240, 5, 11, 32, 210, 0, 134, 11, 32, 210, 0, 134, 11, 32, 210, 0, 134,
    11, 32, 210, 0, 134, 11, 31, 210, 16, 134, 11, 31, 208, 16, 6, 12, 31, 208, 16, 6, 12, 31, 208, 16, 6, 12, 30,
    208, 32, 6, 12, 30, 208, 32, 6, 12, 30, 206, 32, 134, 12, 30, 206, 32, 134, 12, 29, 206, 48, 134, 12, 29, 206, 48,
    134, 12, 29, 204, 48, 6, 13, 29, 204, 48, 6, 13, 28, 204, 64, 6, 13, 28, 204, 64, 6, 13, 28, 204, 64, 6, 13, 28,
    202, 64, 134, 13, 27, 202, 80, 134, 13,
};

void HAL_XC_HvspSRAMDump(void *pstCmdQInfo, unsigned int u32Sram, unsigned int u32reg, HalDipHvspSramColorType_e eChromaEn)
{
    u8 bVar1;
    u8 bVar2;
    MS_U16 MVar3;
    u8 *pbVar4;
    u8 *pbVar5;
    MS_U16 u16Val;
    u32 uVar6;

    pbVar4 = MST_SRAM1_Main_DIP + 4;
    pbVar5 = MST_SRAM2_Main_DIP + 4;
    for (u16Val = 0; u16Val < 0x80; u16Val++)
    {
        MVar3 = (eChromaEn == E_HAL_DIPHVSP_SRAM_COLOR_CHROMA) ? 2 : 1;
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,u32reg,MVar3,MVar3);
        if ((int)(gDipDbgLvl << 0x1d) < 0)
            CamOsPrintf("\0017[HVSP]en:%hx\n", *(volatile u16 *)(u32reg + 0xfd000000));
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,u32reg + 4,u16Val,0xff);
        if ((int)(gDipDbgLvl << 0x1d) < 0)
            CamOsPrintf("\0017[HVSP]u16addr:%hx\n", *(volatile u16 *)(u32reg + 0xfd000004));
        uVar6 = u32Sram & 1;
        if (uVar6 != 0)
        {
            bVar1 = pbVar4[-3];
            bVar2 = pbVar4[-4];
        }
        else
        {
            bVar1 = pbVar5[-3];
            bVar2 = pbVar5[-4];
        }
        if ((int)(gDipDbgLvl << 0x1d) < 0)
            CamOsPrintf("\0017[HVSP] HAL_XC_HvspSRAMDump: u16tvalue:%hx\n", ((u16)((u8)(bVar1) << 8) | (u8)(bVar2)));
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,u32reg + 8,((u16)((u8)(bVar1) << 8) | (u8)(bVar2)),0xffff);
        if ((int)(gDipDbgLvl << 0x1d) < 0)
            CamOsPrintf("\0017[HVSP]Ytval12:%hx\n", *(volatile u16 *)(u32reg + 0xfd000008));
        if (uVar6 != 0)
        {
            bVar1 = pbVar4[-1];
            bVar2 = pbVar4[-2];
        }
        else
        {
            bVar1 = pbVar5[-1];
            bVar2 = pbVar5[-2];
        }
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,u32reg + 0xc,((u16)((u8)(bVar1) << 8) | (u8)(bVar2)),0xffff);
        if ((gDipDbgLvl & 4) != 0)
            CamOsPrintf("\0017[HVSP] HAL_XC_HvspSRAMDump: u16tvalue:%hx\n", ((u16)((u8)(bVar1) << 8) | (u8)(bVar2)));
        if ((int)(gDipDbgLvl << 0x1d) < 0)
            CamOsPrintf("\0017[HVSP]Ytval12:%hx\n", *(volatile u16 *)(u32reg + 0xfd00000c));
        bVar1 = (uVar6 != 0) ? *pbVar4 : *pbVar5;
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,u32reg + 0x10,bVar1,0xff);
        if ((int)(gDipDbgLvl << 0x1d) < 0)
            CamOsPrintf("\0017[HVSP] HAL_XC_HvspSRAMDump: u16tvalue:%hx\n", bVar1);
        if ((int)(gDipDbgLvl << 0x1d) < 0)
            CamOsPrintf("\0017[HVSP]Ytval12:%hx\n", *(volatile u16 *)(u32reg + 0xfd000010));
        MVar3 = (eChromaEn == E_HAL_DIPHVSP_SRAM_COLOR_CHROMA) ? 0x102 : 0x101;
        pbVar4 = pbVar4 + 5;
        pbVar5 = pbVar5 + 5;
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,u32reg,MVar3,MVar3);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,u32reg,0,3);
    }
}

inline MS_BOOL HAL_XC_HvspSramDump(void *pstCmdQInfo, HalDipHvspSramDumpType_e endump, unsigned int u32Sram, HalDipHvspSramColorType_e eChromaEn)
{
    if (endump == E_HAL_DIPHVSP_SRAM_DUMP_HVSP)
    {
        HAL_XC_HvspSRAMDump(pstCmdQInfo,u32Sram,0x247904,eChromaEn);
    }
    return 1;
}

void HAL_XC_HvspSetModeYHo(void *pstCmdQInfo, HalDipHvspFilterMode_e enFilterMode)
{
    MS_U16 MVar1;

    if (enFilterMode - E_HAL_DIPHVSP_FILTER_MODE_SRAM_0 < 2)
    {
        MVar1 = 0x40;
    }
    else
    {
        MVar1 = 0;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,MVar1,0x40);
    if (enFilterMode == E_HAL_DIPHVSP_FILTER_MODE_SRAM_1)
    {
        MVar1 = 0x80;
    }
    else
    {
        MVar1 = 0;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,MVar1,0x80);
}

void HAL_XC_HvspSetModeYVe(void *pstCmdQInfo, HalDipHvspFilterMode_e enFilterMode)
{
    MS_U16 MVar1;

    if (enFilterMode - E_HAL_DIPHVSP_FILTER_MODE_SRAM_0 < 2)
    {
        MVar1 = 0x4000;
    }
    else
    {
        MVar1 = 0;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,MVar1,0x4000);
    if (enFilterMode == E_HAL_DIPHVSP_FILTER_MODE_SRAM_1)
    {
        MVar1 = 0x8000;
    }
    else
    {
        MVar1 = 0;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,MVar1,0x8000);
}

void HAL_XC_HvspSetHorizotnalScalingConfig(void *pstCmdQInfo, MS_BOOL bEn, MS_U32 u32Ratio)
{
    HalDipHvspFilterMode_e enFilterMode;

    if (u32Ratio < 0x17fda9)
    {
        enFilterMode = E_HAL_DIPHVSP_FILTER_MODE_BYPASS;
        if (bEn != 0)
            enFilterMode = E_HAL_DIPHVSP_FILTER_MODE_BILINEAR;
    }
    else if (bEn != 0)
    {
        enFilterMode = E_HAL_DIPHVSP_FILTER_MODE_SRAM_0;
    }
    else
        enFilterMode = E_HAL_DIPHVSP_FILTER_MODE_BYPASS;
    HAL_XC_HvspSetModeYHo(pstCmdQInfo,enFilterMode);
    if (gDipDbgLvl != 0)
    {
        CamOsPrintf("\0017[HVSP] Set H scaling config: %d, u32Ratio : %d\n", bEn, u32Ratio);
        return;
    }
}

void HAL_XC_HvspSetVerticalScalingConfig(void *pstCmdQInfo, MS_BOOL bEn, MS_U32 u32Ratio)
{
    HalDipHvspFilterMode_e enFilterMode;

    if (u32Ratio < 0x17fda9)
    {
        enFilterMode = E_HAL_DIPHVSP_FILTER_MODE_BYPASS;
        if (bEn != 0)
            enFilterMode = E_HAL_DIPHVSP_FILTER_MODE_BILINEAR;
    }
    else if (bEn != 0)
    {
        enFilterMode = E_HAL_DIPHVSP_FILTER_MODE_SRAM_0;
    }
    else
        enFilterMode = E_HAL_DIPHVSP_FILTER_MODE_BYPASS;
    HAL_XC_HvspSetModeYVe(pstCmdQInfo,enFilterMode);
    if (gDipDbgLvl != 0)
    {
        CamOsPrintf("\0017[HVSP] Set V scaling config: %d, u32Ratio : %d\n", bEn, u32Ratio);
        return;
    }
}

void HAL_XC_DIP_InitReportSetting(void *pstCmdQInfo, void **devinfo, MS_U32 *enType)
{
    MS_U16 u16Val;
    bool bVar1;

    *devinfo = (void *)0xfd247598;
    devinfo[1] = (void *)0xfd247594;
    devinfo[2] = (void *)0xfd247618;
    bVar1 = gDipDevReport == 2;
    *enType = gDipDevReport;
    if (bVar1)
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247580,4,4);
        u16Val = 0x200;
    }
    else
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247580,0,4);
        u16Val = 0;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247608,u16Val,0x300);
    if (gDipDbgLvl != 0)
    {
        CamOsPrintf("\0017HAL_XC_DIP_InitReportSetting %x,%x,%x\n",(u32)*devinfo,(u32)devinfo[1], (u32)devinfo[2]);
        return;
    }
}

void HAL_XC_DIP_Init(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    if (gDipDbgLvl != 0)
    {
        CamOsPrintf("\0017HAL_XC_DIP_Init\n");
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475f0,0,0x8000);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247410,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247414,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247420,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247424,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x24742c,0);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247440,0x3fc2,0x3f00);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2474c0,0x20);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2474c4,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2475a0,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2475b0,0x1000);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2475b4,0x8168);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2475bc,3);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2475fc,0x2040);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247604,0x830);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247608,0x4ff);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x24760c,0x4000);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247640,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247644,0x20);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247680,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247684,0x20);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x24767c,0x2d0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2476bc,0x240);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2476fc,0x2d0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247788,0xff);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477bc,0x400a);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477d4,0x3f);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477f8,0x10);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24765c,0x800,0x800);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x24761c,0x4000);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x24769c,0x2d0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2476dc,0x240);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477d0,0x2d0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477e0,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477e4,0x10);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477e8,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477ec,0x20);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477f0,8);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477f4,0xfd8);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2477fc,0x402c);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x24762c,0x80);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x24781c,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247820,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247824,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247828,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x24782c,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247888,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x24788c,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247890,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247894,0);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2479c0,6);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247608,0,0x400);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477f4,0x4000,0x4000);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247620,0,0xff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2476e0,0xff,0xff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247760,0xff,0xff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2476a0,0,0xff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247720,0xff,0xff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477a0,0xff,0xff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247630,0,0x1000);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2479c0,4,6);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2479c0,1,1);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2479c0,0,1);
    HAL_XC_HvspSRAMDump(pstCmdQInfo,0,0x247904,E_HAL_DIPHVSP_SRAM_COLOR_LUMA);
    DIP_W2BYTE_CMDQ(pstCmdQInfo,0x2479c0,6);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474cc,0xe,0xe);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475f0,0x8000,0x8000);
    gbInputSrc = 1;
}

void HAL_XC_DIP_SetYCSwap(void *pstCmdQInfo, ST_XC_DIP_YCSwap *pCfg)
{
    MS_U16 MVar1;

    if (pCfg->bOutYCSwap == 0)
    {
        MVar1 = 0;
    }
    else
    {
        MVar1 = 0x8000;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247608,MVar1,0x8000);
    MVar1 = (MS_U16)pCfg->bInYCSwap;
    if (pCfg->bInYCSwap != 0)
    {
        MVar1 = 1;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477f0,MVar1,1);
}

void HAL_XC_DIP_SetUVSwap(void *pstCmdQInfo, ST_XC_DIP_UVSwap *pCfg)
{
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo, 0x247608, pCfg->bOutUVSwap ? 0x4000 : 0, 0x4000);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo, 0x2477F0, pCfg->bInUVSwap ? 4 : 0, 4);
}

void HAL_XC_DIP_SetMirror(void *pstCmdQInfo, MS_BOOL bHMirror, MS_BOOL bVMirror, SCALER_DIP_WIN eWindow)
{
    MS_U16 MVar1;

    if (bHMirror == 0)
    {
        MVar1 = 0;
    }
    else
    {
        MVar1 = 0x200;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24762c,MVar1,0x200);
    if (bVMirror == 0)
    {
        MVar1 = 0;
    }
    else
    {
        MVar1 = 0x400;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24762c,MVar1,0x400);
}

void HAL_XC_DIP_SetInputSrc(void *pstCmdQInfo, MS_U32 u32Sel, SCALER_DIP_WIN eWindow)
{
    u32 uVar1;
    MS_U16 u16Val;

    uVar1 = CamOsChipRevision();
    if (((uVar1 == 1) && (gbInputSrc == 0)) && (u32Sel == 0x8000))
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477fc,0,0x80);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474cc,0x8000,0x8000);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247608,0x400,0x400);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477fc,0x80,0x80);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247608,0,0x400);
    }
    gbInputSrc = (MS_BOOL)u32Sel;
    if (u32Sel == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x8000;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475f0,u16Val,0x8000);
}

void HAL_XC_DIP_SetRotation(void *pstCmdQInfo, ST_XC_DIP_Rotation *pCfg)
{

}

void HAL_XC_DIP_SetWriteFmt(void *pstCmdQInfo, EN_DRV_XC_DWIN_DATA_FMT fmt, SCALER_DIP_WIN eWindow)
{
}

inline void HAL_XC_DIP_SetRGBSwap(void *pstCmdQInfo, MS_BOOL bRGBSwap, SCALER_DIP_WIN eWindow, MS_BOOL mode)
{
    MS_U32 u32Reg;
    MS_U16 u16Val;
    MS_U16 u16Mask;

    if (mode == 0)
    {
        u16Mask = 2;
        u32Reg = 0x2477f0;
        if (bRGBSwap == 0)
        {
            u16Val = 0;
        }
        else
        {
            u16Val = 2;
        }
    }
    else
    {
        u32Reg = 0x2477f8;
        if (bRGBSwap == 0)
        {
            u16Val = 0;
        }
        else
        {
            u16Val = 0x2000;
        }
        u16Mask = 0x2000;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,u32Reg,u16Val,u16Mask);
}

void HAL_XC_DIP_SetCrop(void *pstCmdQInfo, ST_XC_DIP_CROP *pstCropCfg)
{
    if (pstCropCfg->bEnableCrop != 0)
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247580,3,3);
        DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247584,pstCropCfg->u16X + 1);
        DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247588,pstCropCfg->u16X + pstCropCfg->u16CropWidth);
        DIP_W2BYTE_CMDQ(pstCmdQInfo,0x24758c,pstCropCfg->u16Y + 1);
        DIP_W2BYTE_CMDQ(pstCmdQInfo,0x247590,pstCropCfg->u16Y + pstCropCfg->u16CropHeight);
        return;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247580,0,1);
}

void HAL_XC_DIP_CheckCropEnable(ST_XC_DIP_CROP *pstCropCfg)
{
    int iVar1;

    if ((((pstCropCfg->u16SrcHeight != pstCropCfg->u16CropHeight) && (pstCropCfg->u16CropHeight != 0)) || ((pstCropCfg->u16SrcWidth != pstCropCfg->u16CropWidth && (pstCropCfg->u16CropWidth != 0)))) || (*(u16 *)((char *)&iVar1 + 0) = pstCropCfg->u16X, *(u16 *)((char *)&iVar1 + 2) = pstCropCfg->u16Y, iVar1 != 0))
    {
        pstCropCfg->bEnableCrop = 1;
    }
}

void HAL_XC_DIP_CheckHvspEnable(ST_XC_DIP_HVSP *pstHvspCfg)
{
    MS_BOOL MVar1;
    u16 uVar2;
    bool bVar3;

    uVar2 = pstHvspCfg->u16DspWidth;
    if ((uVar2 & 0xf) == 0)
    {
        bVar3 = pstHvspCfg->u16SrcWidth == uVar2;
        if (bVar3)
        {
            pstHvspCfg->bEnableHsp = (u8)uVar2 & 0xf;
        }
        else
        {
            uVar2 = 1;
        }
        if (!bVar3)
        {
            pstHvspCfg->bEnableHsp = (MS_BOOL)uVar2;
        }
        if (pstHvspCfg->u16SrcHeight == pstHvspCfg->u16DspHeight)
        {
            MVar1 = 0;
        }
        else
        {
            MVar1 = 1;
        }
    }
    else
    {
        MVar1 = 1;
        pstHvspCfg->bEnableHsp = 1;
    }
    pstHvspCfg->bEnableVsp = MVar1;
}

void HAL_XC_DIP_SetScaling(void *pstCmdQInfo, ST_XC_DIP_HVSP *pstHvspCfg)
{
    int iVar1;
    MS_U16 MVar2;
    MS_U32 u32Ratio;

    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474c8,0,0x1000);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247844,0,3);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2479c0,6,6);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247888,pstHvspCfg->u16SrcWidth,0x1fff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247890,pstHvspCfg->u16DspWidth + 0xf & 0xfff0,0x1fff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24788c,pstHvspCfg->u16SrcHeight,0xfff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247894,pstHvspCfg->u16DspHeight,0xfff);
    if (pstHvspCfg->bEnableHsp == 0)
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247820,0,0x100);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24781c,0,0xffff);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247820,0,0xff);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,0,1);
        MVar2 = 0;
        u32Ratio = 0;
    }
    else
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247820,0x100,0x100);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2479c0,4,6);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474c8,0x1000,0x1000);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247844,3,3);
        iVar1 = ((0x100000) / (pstHvspCfg->u16DspWidth));
        u32Ratio = iVar1 * pstHvspCfg->u16SrcWidth;
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24781c,(MS_U16)u32Ratio,0xffff);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247820,(u16)(u8)(u32Ratio >> 0x10),0xff);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,1,1);
        MVar2 = 2;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,MVar2,0xe);
    HAL_XC_HvspSetHorizotnalScalingConfig(pstCmdQInfo,pstHvspCfg->bEnableHsp,u32Ratio);
    if (pstHvspCfg->bEnableVsp == 0)
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247828,0,0x100);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247824,0,0xffff);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247828,0,0xff);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,0,0x100);
        MVar2 = 0;
    }
    else
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247828,0x100,0x100);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2479c0,4,6);
        iVar1 = ((0x100000) / (pstHvspCfg->u16DspHeight));
        u32Ratio = iVar1 * pstHvspCfg->u16SrcHeight;
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247824,(MS_U16)u32Ratio,0xffff);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247828,(u16)(u8)(u32Ratio >> 0x10),0xff);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474c8,0x1000,0x1000);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247844,3,3);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,0x100,0x100);
        MVar2 = 0x200;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,MVar2,0x600);
    if (pstHvspCfg->u16SrcWidth >= 0x541)
    {
        u32Ratio = 0;
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,0x800,0x800);
    }
    else
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24782c,0,0x800);
    HAL_XC_HvspSetVerticalScalingConfig(pstCmdQInfo,pstHvspCfg->bEnableVsp,u32Ratio);
}

void HAL_XC_DIP_SetMiuSelect(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPProperty, SCALER_DIP_WIN eWindow, MS_BOOL mode)
{
}

void HAL_XC_DIP_SetDIPRProperty(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPRProperty, SCALER_DIP_WIN eWindow)
{
    MS_U32 u32Reg;
    MS_U16 MVar1;
    MS_U16 u16Mask;
    EN_DRV_XC_DWIN_DATA_FMT EVar2;

    EVar2 = pstDIPRProperty->enDataFmt;
    if (EVar2 == XC_DWIN_DATA_FMT_YUV422)
    {
        MVar1 = 0;
    }
    else if (EVar2 == XC_DWIN_DATA_FMT_RGB565)
    {
        MVar1 = 0x40;
    }
    else if (EVar2 - XC_DWIN_DATA_FMT_ARGB8888 < 2)
    {
        MVar1 = 0x80;
    }
    else if (EVar2 == XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER)
    {
        MVar1 = 0xc0;
    }
    else
    {
        MVar1 = 0;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477f4,MVar1,0xc0);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475b4,pstDIPRProperty->u16Width >> 1,0xfff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24769c,pstDIPRProperty->u16Width,0xfff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2476dc,pstDIPRProperty->u16Height,0xfff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477d0,pstDIPRProperty->u16Pitch,0x1fff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477e0,(MS_U16)((pstDIPRProperty->u32YBufAddr << 0xc) >> 0x10), 0xffff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477e4,(u16)(pstDIPRProperty->u32YBufAddr >> 0x14),0x7ff);
    if (EVar2 == XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER)
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24761c,0x4000,0x4000);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477f0,8,8);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477e8,(MS_U16)((pstDIPRProperty->u32CBufAddr << 0xc) >> 0x10), 0xffff);
        u32Reg = 0x2477ec;
        u16Mask = 0x7ff;
        MVar1 = (MS_U16)(pstDIPRProperty->u32CBufAddr >> 0x14);
    }
    else
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24761c,0,0x4000);
        u32Reg = 0x2477f0;
        MVar1 = 0;
        u16Mask = 8;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,u32Reg,MVar1,u16Mask);
    if (EVar2 - XC_DWIN_DATA_FMT_RGB565 < 3)
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475b0,0,0x600);
        if (EVar2 == XC_DWIN_DATA_FMT_ABGR8888)
        {
            MVar1 = 2;
            goto LAB_00053ec2;
        }
    }
    else
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475b0,0x600,0x600);
    }
    MVar1 = 0;
LAB_00053ec2:
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477f0,MVar1,2);
}

void HAL_XC_DIP_SetDIPRTileReqNum(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPRProperty, SCALER_DIP_WIN eWindow)
{
    MS_U16 u16factor, u16ReqNum;
    MS_U16 u16width = pstDIPRProperty->u16Width >> 4;
    for (u16factor = 0x3e; u16factor != 0; u16factor--)
    {
        if (u16width % u16factor == 0)
            break;
    }
    if (u16factor == 1)
    {
        for (u16factor = 0x3e; u16factor <= u16width; u16factor++)
        {
            if (u16width % u16factor == 0)
                break;
        }
    }
    u16ReqNum = u16factor - 1;
    if (gDipDbgLvl & 4)
        CamOsPrintf(KERN_DEBUG "[%s]DIPRTileReqNum = %d\n", __FUNCTION__, u16ReqNum);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo, 0x2477fc, u16ReqNum | 0x4000, 0xffff);
}

void HAL_XC_DIP_SetDIPWProperty(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPWProperty, SCALER_DIP_WIN eWindow)
{
    MS_U32 u32Reg;
    MS_U16 MVar1;
    MS_U16 u16Mask;
    EN_DRV_XC_DWIN_DATA_FMT EVar2;

    EVar2 = pstDIPWProperty->enDataFmt;
    if (EVar2 == XC_DWIN_DATA_FMT_YUV422)
    {
        MVar1 = 0;
    }
    else if (EVar2 == XC_DWIN_DATA_FMT_RGB565)
    {
        MVar1 = 0x10;
    }
    else if (EVar2 - XC_DWIN_DATA_FMT_ARGB8888 < 2)
    {
        MVar1 = 0x20;
    }
    else if (EVar2 == XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER)
    {
        MVar1 = 0x30;
    }
    else
    {
        MVar1 = 0;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247604,MVar1,0x30);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24767c,pstDIPWProperty->u16Width + 0xf & 0xfff0,0xfff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2476bc,pstDIPWProperty->u16Height,0xfff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2476fc,pstDIPWProperty->u16Pitch,0xfff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247640,(MS_U16)((pstDIPWProperty->u32YBufAddr << 0xc) >> 0x10), 0xffff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247644,(u16)(pstDIPWProperty->u32YBufAddr >> 0x14),0x7ff);
    u32Reg = 0x24760c;
    if (EVar2 == XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER)
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24760c,0x4000,0x4000);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247680,(MS_U16)((pstDIPWProperty->u32CBufAddr << 0xc) >> 0x10), 0xffff);
        u32Reg = 0x247684;
        u16Mask = 0x7ff;
        MVar1 = (MS_U16)(pstDIPWProperty->u32CBufAddr >> 0x14);
    }
    else
    {
        MVar1 = 0;
        u16Mask = 0x4000;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,u32Reg,MVar1,u16Mask);
    if (EVar2 - XC_DWIN_DATA_FMT_RGB565 < 3)
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24742c,0,0x1000);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474c0,0,0x20);
        if (EVar2 == XC_DWIN_DATA_FMT_ABGR8888)
        {
            MVar1 = 0x2000;
            goto LAB_00053d42;
        }
    }
    else
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24742c,0x1000,0x1000);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474c0,0x20,0x20);
    }
    MVar1 = 0;
LAB_00053d42:
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477f8,MVar1,0x2000);
}

void HAL_XC_DIP_SetDIPTileReqNum(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPWProperty, SCALER_DIP_WIN eWindow)
{
    u16 uVar1;
    int iVar2;
    int iVar3;
    u16 uVar4;
    u32 uVar5;
    u32 b;
    int a;
    u32 uVar6;
    u64 uVar7;

    uVar1 = pstDIPWProperty->u16Height;
    uVar4 = pstDIPWProperty->u16Width + 0xf;
    if ((((uVar4 & 0xfff0) < 0x181) && (uVar1 < 0x181)) && (pstDIPWProperty->enDataFmt == XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER))
    {
        uVar6 = (u32)(uVar4 >> 4);
        b = 0x30;
        a = (uVar1 - 1) * uVar6;
        do
        {
            uVar7 = (((u64)(u32)((int)(a) % (int)(b)) << 32) | (u32)((int)(a) / (int)(b)));
            uVar5 = b & 0xffff;
            if ((int)(uVar7 >> 0x20) <= (int)uVar6)
            {
                iVar2 = ((int)(a + -1 + b) / (int)(b));
                iVar3 = ((int)(((uVar5 >> 1) - 1) + (uVar1 >> 1) * uVar6) / (int)(uVar5 >> 1));
                if ((iVar2 == iVar3) && ((int)(b * 2) <= (int)(a + uVar6))) goto LAB_000539ba;
            }
            b = b - 2;
        } while (b != 2);
        uVar5 = 0;
        CamOsPrintf("\x1b[1;31mError!DIPTileReqNum not found!\n\x1b[0m");
    }
    else if (gDipReqNum == 0)
    {
        uVar5 = 0x18;
    }
    else
    {
        uVar5 = gDipReqNum & 0xffff;
    }
LAB_000539ba:
    if ((gDipDbgLvl & 4) != 0)
    {
        CamOsPrintf("\0017DIPTileReqNum = %d\n",uVar5);
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477f8,(MS_U16)uVar5,0x7f);
    if ((uVar4 & 0xfff0) < 0x181)
    {
        uVar5 = (u32)(uVar4 >> 4);
    }
    else if (gDipReqThd == 0)
    {
        uVar5 = 0x16;
    }
    else
    {
        uVar5 = gDipReqThd & 0xffff;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477bc,(u16)uVar5 | 0x4000,0xffff);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
    {
        CamOsPrintf("\0017DIPTileReqThd = %d\n",uVar5);
        return;
    }
}

void HAL_XC_DIP_CheckToSetY2R(ST_XC_DIP_RYTrans *pstRYTran)
{
    pstRYTran->bEn = pstRYTran->bOutputRGB != 0;
}

void HAL_XC_DIP_SetY2R(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    MS_U16 u16Val;

    if (bEnable == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x800;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477f8,u16Val,0x800);
}

void HAL_XC_DIP_CheckToSetR2Y(ST_XC_DIP_RYTrans *pstRYTran)
{
    pstRYTran->bEn = pstRYTran->bInputRGB != 0;
}

void HAL_XC_DIP_SetR2Y(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    u16 u16Val;

    u16Val = (u16)bEnable;
    if (bEnable != 0)
    {
        u16Val = 1;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474c4,u16Val,1);
}

void HAL_XC_DIP_Set4k_422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    MS_U16 u16Val;

    if (bEnable == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x200;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475b0,u16Val,0x200);
}

inline void HAL_XC_DIP_Setf422en(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
}

void HAL_XC_DIP_Set422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    MS_U16 u16Val;

    if (bEnable == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x600;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2475a0,u16Val,0x600);
}

void HAL_XC_DIP_Setf422en_osd(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    MS_U16 u16Val;

    if (bEnable == 0)
    {
        u16Val = 0;
    }
    else
    {
        u16Val = 0x1000;
    }
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x24742c,u16Val,0x1000);
}

void HAL_XC_DIP_SetHWIdleStatus(void *pstCmdQInfo, MS_U16 bIdle)
{
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247968,bIdle,0xffff);
}

MS_U16 HAL_XC_DIP_GetHWIdleStatus(void)
{
    return (*(volatile u16 *)0xFD247968);
}

void HAL_XC_DIP_SetHWFrameCnt(void *pstCmdQInfo, MS_U16 u16FrameCnt)
{
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo, 0x247960, u16FrameCnt, 0xFFFF);
}

MS_U16 HAL_XC_DIP_GetHWFrameCnt(void)
{
    return (*(volatile u16 *)0xFD247960);
}

void HAL_XC_DIP_SetHWCh(void *pstCmdQInfo, MS_U16 u16Ch)
{
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo, 0x247964, u16Ch, 0xFFFF);
}

MS_U16 HAL_XC_DIP_GetHWCh(void)
{
    return (*(volatile u16 *)0xFD247964);
}

void HAL_XC_DIP_CheckInputSrcDataCorrect(MS_U32 u32Sel, MS_U64 *p64Addr, MS_U16 *p16Stride)
{
    if (u32Sel != 0)
    {
        *(u32 *)p64Addr = 0;
        *(u32 *)((int)p64Addr + 4) = 0;
        *p16Stride = 0;
        *(u32 *)(p64Addr + 1) = 0;
        *(u32 *)((int)p64Addr + 0xc) = 0;
        p16Stride[1] = 0;
        *(u32 *)(p64Addr + 2) = 0;
        *(u32 *)((int)p64Addr + 0x14) = 0;
        p16Stride[2] = 0;
    }
}

void HAL_XC_DIP_Trigger(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474cc,0xe,0xe);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474cc,1,1);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477f0,0x8000,0x8000);
}

void HAL_XC_DIP_EnableIntr(void *pstCmdQInfo, MS_U16 u8mask, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    MS_U16 MVar1;

    MVar1 = (bEnable != 0) ? (*(volatile u16 *)0xFD247620) & 0xff & ~u8mask : u8mask | (*(volatile u16 *)0xFD247620) & 0xff;
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247620,MVar1,0xff);
    MVar1 = (bEnable != 0) ? (*(volatile u16 *)0xFD2476A0) & 0xff & ~u8mask : u8mask | (*(volatile u16 *)0xFD2476A0) & 0xff;
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2476a0,MVar1,0xff);
}

void HAL_XC_DIP_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow)
{
    u32 uVar1;

    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x247624,u16mask,0xff);
    if ((gbInputSrc != 0) && (uVar1 = CamOsChipRevision(), uVar1 == 1))
    {
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2477fc,0,0x80);
        DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2474cc,0,0x8000);
    }
    if (buseCMDQ == 0)
    {
        HAL_XC_DIP_SetHWIdleStatus(pstCmdQInfo,1);
        return;
    }
}

void HAL_XC_DIP_CMDQ_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow)
{
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2476a4,u16mask,0xff);
    DIP_W2BYTEMSK_CMDQ(pstCmdQInfo,0x2476a4,0,0xff);
    if (pstCmdQInfo != NULL)
    {
        HAL_XC_DIP_SetHWIdleStatus(pstCmdQInfo,1);
        buseCMDQ = 1;
    }
}

void HAL_XC_DIP_Int_Sel(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
}

MS_U16 HAL_XC_DIP_GetBPP(EN_DRV_XC_DWIN_DATA_FMT fbFmt)
{
    switch (fbFmt)
    {
        case XC_DWIN_DATA_FMT_YUV422:
        case XC_DWIN_DATA_FMT_RGB565:
            return 2;
        case XC_DWIN_DATA_FMT_ARGB8888:
        case XC_DWIN_DATA_FMT_ABGR8888:
            return 4;
        case XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER:
            return 1;
        default:
            return 0;
    }
}

MS_U16 HAL_XC_DIP_GetIntrStatus(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    return (*(volatile u16 *)0xFD247628) & 0xff;
}

void HAL_CMDQ_MultiWrite_Init(void)
{
    g_u32CmdQWriteBurstSize = 0;
}

MS_BOOL HAL_CMDQ_MultiWrite_End(void *pstCmdQInfo)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdQ = pstCmdQInfo;

    if (pstCmdQ == NULL)
        return 0;

    if (pstCmdQ->MHAL_CMDQ_WriteRegCmdqMaskMulti && g_u32CmdQWriteBurstSize - 1 < 0x7f)
    {
        pstCmdQ->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdQ, gCmdQWriteMaskBuf, g_u32CmdQWriteBurstSize);
        if (gDipDbgLvl != 0)
        {
            CamOsPrintf("\0017CmdQ Multi Write Size = %d\n", g_u32CmdQWriteBurstSize);
        }
        g_u32CmdQWriteBurstSize = 0;
        return 1;
    }

    CamOsPrintf("\033[1;31mCmdQ Multi-Write Size is too large!!!!\n\033[0m");
    g_u32CmdQWriteBurstSize = 0;
    return 0;
}

void DIP_W2BYTEMSK_CMDQ(MHAL_CMDQ_CmdqInterface_t *CmdQ, MS_U32 u32Reg, MS_U16 u16Val, MS_U16 u16Mask)
{
    MS_U32 MVar2;

    if ((int)(gDipDbgLvl << 0x1c) < 0)
        CamOsPrintf("\0017wriu 0x%x 0x%hx\n", u32Reg >> 1, (u32)(u16Val & u16Mask) | (u32)*(volatile u16 *)(u32Reg + 0xfd000000) & ~(u32)u16Mask);
    MVar2 = g_u32CmdQWriteBurstSize;
    if (CmdQ == NULL)
    {
        *(volatile u16 *)(u32Reg + 0xfd000000) = *(volatile u16 *)(u32Reg + 0xfd000000) & ~u16Mask | u16Mask & u16Val;
        return;
    }
    if (g_u32CmdQWriteBurstSize < 0x80)
    {
        
        (gCmdQWriteMaskBuf + g_u32CmdQWriteBurstSize)->u32RegAddr = u32Reg >> 1;
        gCmdQWriteMaskBuf[MVar2].u16RegValue = u16Val;
        gCmdQWriteMaskBuf[MVar2].u16Mask = u16Mask;
        g_u32CmdQWriteBurstSize = MVar2 + 1;
    }
}

void DIP_W2BYTE_CMDQ(MHAL_CMDQ_CmdqInterface_t *CmdQ, MS_U32 u32Reg, MS_U16 u16Val)
{
    if ((int)(gDipDbgLvl << 0x1c) < 0)
    {
        CamOsPrintf("\0017wriu 0x%x 0x%hx\n",u32Reg >> 1,(u32)u16Val);
    }
    if (CmdQ == NULL)
    {
        *(volatile MS_U16 *)(u32Reg + 0xfd000000) = u16Val;
        return;
    }
    if (g_u32CmdQWriteBurstSize < 0x80)
    {
        gCmdQWriteMaskBuf[g_u32CmdQWriteBurstSize].u32RegAddr = u32Reg >> 1;
        gCmdQWriteMaskBuf[g_u32CmdQWriteBurstSize].u16RegValue = u16Val;
        gCmdQWriteMaskBuf[g_u32CmdQWriteBurstSize].u16Mask = 0xffff;
        g_u32CmdQWriteBurstSize = g_u32CmdQWriteBurstSize + 1;
    }
}

MS_S32 HAL_XC_DIP_GetChipCapbility(ST_XC_DIP_Cap *pCfg, MS_U32 *pu32Caps)
{
    if (pCfg->enDipWin == DIP_WINDOW)
    {
        *pu32Caps = 3;
        return 0;
    }
    *pu32Caps = 0;
    CamOsPrintf("\x1b[1;31m[%s] Device ID is not support : eDevId = %u .\n\x1b[0m", __FUNCTION__, pCfg->enDipWin);
    return -1;
}

