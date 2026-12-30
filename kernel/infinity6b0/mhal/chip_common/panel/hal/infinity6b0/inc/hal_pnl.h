#ifndef _MHAL_CHIP_COMMON_PANEL_HAL_INFINITY6B0_INC_HAL_PNL_H_
#define _MHAL_CHIP_COMMON_PANEL_HAL_INFINITY6B0_INC_HAL_PNL_H_


short unsigned int HalPnlGetLpllIdx(long unsigned int u32Dclk);

short unsigned int HalPnlGetLpllGain(short unsigned int u16Idx);

short unsigned int HalPnlGetLpllDiv(short unsigned int u16Idx);

void HalPnlSetChipTop(unsigned char bEn);

void HalPnlDumpLpllSetting(short unsigned int u16Idx);

void HalPnlSetLpllSet(long unsigned int u32LpllSet);

void HalPnlSetOpenLpllCLK(unsigned char bLpllClk);

void HalPnlSetFrameColorEn(unsigned char bEn);

void HalPnlSetFrameColor(short unsigned int u16R, short unsigned int u16G, short unsigned int u16B);

void HalPnlSetVSyncSt(short unsigned int u16Val);

void HalPnlSetVSyncEnd(short unsigned int u16Val);

void HalPnlSetVfdeSt(short unsigned int u16Val);

void HalPnlSetVfdeEnd(short unsigned int u16Val);

void HalPnlSetVdeSt(short unsigned int u16Val);

void HalPnlSetVdeEnd(short unsigned int u16Val);

void HalPnlSetVtt(short unsigned int u16Val);

void HalPnlSetHSyncSt(short unsigned int u16Val);

void HalPnlSetHSyncEnd(short unsigned int u16Val);

void HalPnlSetHfdeSt(short unsigned int u16Val);

void HalPnlSetHfdeEnd(short unsigned int u16Val);

void HalPnlSetHdeSt(short unsigned int u16Val);

void HalPnlSetHdeEnd(short unsigned int u16Val);

void HalPnlSetHtt(short unsigned int u16Val);

void HalPnlSetClkInv(unsigned char bEn);

void HalPnlSetVsyncInv(unsigned char bEn);

void HalPnlSetHsyncInv(unsigned char bEn);

void HalPnlSetDeInv(unsigned char bEn);

void HalPnlSetVsynRefMd(unsigned char bEn);

void HalPnlResetOdclk(unsigned char bEn);

void HalPnlIfSetOutFormatConfig(short unsigned int eFormatMode);

void HalPnlSetLSSC(unsigned char u8SscEn, long unsigned int u32SSCStep, long unsigned int u32SSCSpan);

void HalPnlUnifiedSetMLSwap(unsigned char bSwap);

void HalPnlUnifiedSetFixedClk(long unsigned int u32FixedClkRate);

#endif
