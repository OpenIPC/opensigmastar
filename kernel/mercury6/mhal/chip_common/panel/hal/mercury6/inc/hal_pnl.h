#ifndef _CHIP_COMMON_PANEL_HAL_MERCURY6_INC_HAL_PNL_H_
#define _CHIP_COMMON_PANEL_HAL_MERCURY6_INC_HAL_PNL_H_

#include "../../pub/hal_pnl_st.h"

unsigned char HalPnlGetLpllIdx(long unsigned int u32Dclk, short unsigned int *pu16Idx, unsigned char bDsi);

short unsigned int HalPnlGetLpllGain(short unsigned int u16Idx, unsigned char bDsi);

short unsigned int HalPnlGetLpllDiv(short unsigned int u16Idx, unsigned char bDsi);

void HalPnlSetAllPadIn(void);

void HalPnlSetTTLPadMux(short unsigned int u16Val);

void HalPnlSetBTPadMux(HalPnlLinkType_e eLinkType, short unsigned int u16Val);

void HalPnlSetRGBPadMux(HalPnlOutputFormatBitMode_e enFmt, short unsigned int u16Val);

void HalPnlSetMipiDisPadMux(HalPnlMipiDsiLaneMode_e enLaneNum);

void HalPnlSetTtlPadCotnrol(long unsigned int u32Ie, long unsigned int u32Pe, long unsigned int u32Ps, long unsigned int u32Drv);

void HalPnlDumpLpllSetting(short unsigned int u16Idx, unsigned char bDispPll);

void HalPnlSetLpllSet(long unsigned int u32LpllSet, unsigned char bDispPll);

void HalPnlSetFrameColorEn(unsigned char bEn, void *pCtx);

void HalPnlSetFrameColor(unsigned char u16R, short unsigned int u16G, short unsigned int u16B, void *pCtx);

void HalPnlSetTgenExtHsEn(unsigned char u8Val, void *pCtx);

void HalPnlSetRgbMode(HalPnlOutputFormatBitMode_e enFmt, void *pCtx);

void HalPnlSetDispToDsiMd(unsigned char u8Val, void *pCtx);

void HalPnlSetLpllSkew(short unsigned int u16Val);

void HalPnlSetRgbSwap(HalPnlRgbSwapType_e enChR, HalPnlRgbSwapType_e enChG, HalPnlRgbSwapType_e enChB, void *pCtx);

void HalPnlSetRgbMlSwap(unsigned char u8Val, void *pCtx);

void HalPnlSetSscEn(unsigned char u8Val);

void HalPnlSetSscSpan(short unsigned int u16Val);

void HalPnlSetSscStep(short unsigned int u16Val);

long unsigned int HalPnlGetLpllSet(unsigned char bDispPll);

long unsigned int HalPnlGetRevision(void);

void HalPnlClkSetMipiTxDsi(unsigned char bEn, long unsigned int u32ClkRate);

void HalPnlClkGetMipiTxDsi(unsigned char *pbEn, long unsigned int *pu32ClkRate);

void HalPnlSetLcdRgbVSyncWidth(short unsigned int u16Val);

void HalPnlSetLcdRgbVBp(short unsigned int u16Val);

void HalPnlSetLcdRgbVPorchTotal(short unsigned int u16Val);

void HalPnlSetLcdRgbVActive(short unsigned int u16Val);

void HalPnlSetLcdRgbHSyncWidth(short unsigned int u16Val);

void HalPnlSetLcdRgbHBp(short unsigned int u16Val);

void HalPnlSetLcdRgbHPorchTotal(short unsigned int u16Val);

void HalPnlSetLcdRgbHActive(short unsigned int u16Val);

void HalPnlSetLcdRgbFramePixelCnt(long unsigned int u32Cnt);

void HalPnlSetLcdRgbDeltaMode(HalPnlRgbDeltaMode_e eOddLine, HalPnlRgbDeltaMode_e eEvenLine);

void HalPnlSetLcdRgbDswap(unsigned char u8Val);

void HalPnlSetLcdRgbDtype(short unsigned int u16Val);

void HalPnlSetLcdRgbEn(short unsigned int u16Val);

void HalPnlSetLcdMiscTgenSyncEn(short unsigned int u16Val);

void HalPnlSetLcdRgbVsyncPol(short unsigned int u16Val);

void HalPnlSetLcdRgbHsyncPol(short unsigned int u16Val);

void HalPnlSetLcdRgbClkPol(short unsigned int u16Val);

void HalPnlSetLcdDisp1Used(short unsigned int u16Val);

void HalPnlSetLcdDisp1Type(short unsigned int u16Val);

void HalPnlSetLcdBtEncMode(short unsigned int u16Val);

void HalPnlSetLcdBtClip(short unsigned int u16Val);

void HalPnlSetLcdBtEncModeEn(short unsigned int u16Val);

void HalPnlSetLcdBt601En(short unsigned int u16Val);

void HalPnlSetDsiGateEn(short unsigned int u16Val);

void HalPnlSetLcdMiscDacMux(short unsigned int u16Val);

void HalPnlSetMCUPadMux(HalPnlMcuDataBusCfg databus, short unsigned int u16Val);

void HalPnlMcuSetBus(HalPnlMcuDataBusCfg databus);

void HalPnlMcuCtl(void);

void HalPnlSetMcuType(HalPnlMcuType enMcuSys);

void HalPnlSetMcuPhase(unsigned char bPHA);

void HalPnlSetMcuPolar(unsigned char bPOR);

void HalPnlSetMcuRsPolarity(unsigned char bRsPor);

void HalPnlSetMCUCycleCnt(unsigned char u8RSLeadCs, unsigned char u8CSLeadRW, unsigned char u8RW_Cnt);

void HalPnlSetMcuUnifiedAutoCmdBuff(long unsigned int *pu32CmdBuff, long unsigned int u32CmdNum);

void HalPnlSetMcuUnifiedInitCmdBuff(long unsigned int *pu32CmdBuff, long unsigned int u32CmdNum);

void HalPnlInitMipiDsiDphy(void);

void HalPnlSetMipiDsiPadOutSel(HalPnlMipiDsiLaneMode_e enLaneMode);

void HalPnlEnableMipiDsiClk(void);

void HalPnlSetMipiDsiLaneNum(HalPnlMipiDsiLaneMode_e enLaneMode);

void HalPnlSetMipiDsiCtrlMode(HalPnlMipiDsiCtrlMode_e enCtrlMode);

void HalPnlSetMpiDsiClkHsMode(unsigned char bEn);

unsigned char HalPnlSetMipiDsiShortPacket(HalPnlMipiDsiPacketType_e enPacketType, unsigned char u8Count, unsigned char u8Cmd, unsigned char *pu8ParamList);

unsigned char HalPnlSetMipiDsiLongPacket(HalPnlMipiDsiPacketType_e enPacketType, unsigned char u8Count, unsigned char u8Cmd, unsigned char *pu8ParamList);

unsigned char HalPnlSetMipiDsiPhyTimConfig(HalPnlMipiDsiConfig_t *pstMipiDsiCfg);

unsigned char HalPnlSetMipiDsiVideoTimingConfig(HalPnlMipiDsiConfig_t *pstMipiDsiCfg, HalPnlHwMipiDsiConfig_t *pstHwCfg);

void HalPnlSetMipiDsiChPolarity(unsigned char *pu8ChPol);

void HalPnlSetMipiDsiChSel(HalPnlMipiDsiConfig_t *pstMipiDisCfg);

#endif
