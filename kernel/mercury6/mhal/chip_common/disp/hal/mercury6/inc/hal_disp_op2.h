#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_OP2_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_OP2_H_


void HalDispSetSwReste(unsigned char u8Val, void *pCtx);

void HalDispClearDisp0SwReset(void *pCtx);

void HalDispSetTgenHtt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenVtt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenHsyncSt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenHsyncEnd(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenVsyncSt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenVsyncEnd(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenHfdeSt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenHfdeEnd(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenVfdeSt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenVfdeEnd(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenHdeSt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenHdeEnd(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenVdeSt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenVdeEnd(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenDacHsyncSt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenDacHsyncEnd(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenDacHdeSt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenDacHdeEnd(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenDacVdeSt(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenDacVdeEnd(short unsigned int u16Val, void *pCtx);

void HalDispSetTgenExtHsEn(short unsigned int u16Val, void *pCtx);

void HalDispSetFrameColor(unsigned char u8R, unsigned char u8G, unsigned char u8B, void *pCtx);

void HalDispSetDispWinColor(unsigned char u8R, unsigned char u8G, unsigned char u8B, void *pCtx);

void HalDispSetDispWinColorForce(unsigned char u8Val, void *pCtx);

void HalDispSetDacTrimming(short unsigned int u16R, short unsigned int u16G, short unsigned int u16B, void *pCtx);

void HalDispSetDacAffReset(unsigned char u8Val, void *pCtx);

void HalDispGetDacTriming(short unsigned int *pu16R, short unsigned int *pu16G, short unsigned int *pu16B, void *pCtx);

void HalDispSetDacFpllDly(short unsigned int u16Val, void *pCtx);

void HalDispSetDacFpllRefSel(short unsigned int u16Val, void *pCtx);

void HalDispSetDacExtFrmRstEn(short unsigned int u16Val, void *pCtx);

void HalDispSetVgaHVsyncPad(void *pCtx, unsigned char bEn);

void HalDispSetDacSynthSetSel(short unsigned int u16Val, void *pCtx);

void HalDispSetDacRgbHpdInit(void);

void HalDispSetDacFpllEn(unsigned char u8Val, void *pCtx);

void HalDispSetDacFpllRst(unsigned char u8Val, void *pCtx);

void HalDispClearDacFpllUnLock(void *pCtx);

void HalDispPollDacFpllLock(void *pCtx);

void HalDispSetDacFpllGain(short unsigned int u16Val, void *pCtx);

void HalDispSetDacFpllThd(short unsigned int u16Val, void *pCtx);

void HalDispSetDacPllPowerDonw(short unsigned int u16Val, void *pCtx);

void HalDispSetDacTestMode(void *pCtx);

short unsigned int HalDispGetPhaeErr(void *pCtx);

void HalDispSetLcdAffReset(unsigned char u8Val, void *pCtx);

void HalDispSetLcdFpllDly(short unsigned int u16Val, void *pCtx);

void HalDispSetLcdFpllRefSel(short unsigned int u16Val, void *pCtx);

void HalDispSetDsiClkGateEn(short unsigned int u16Val, void *pCtx);

void HalDispSetDsiAff(short unsigned int u16Val, void *pCtx);

void HalDispSetHdmi2OdClkRate(short unsigned int u16Val, void *pCtx);

void HalDispSetDacSrcMux(short unsigned int u16Val, void *pCtx);

void HalDispSetCvbsSrcMux(short unsigned int u16Val, void *pCtx);

void HalDispSetHdmiSrcMux(short unsigned int u16Val, void *pCtx);

void HalDispSetLcdSrcMux(short unsigned int u16Val, void *pCtx);

void HalDispSetDsiSrcMux(short unsigned int u16Val, void *pCtx);

void HalDispSetCmdqIntMask(short unsigned int u16Val, void *pCtx);

void HalDispSetMaceSrcSel(short unsigned int u16Val, void *pCtx);

void HalDispSetMopWinMerge(short unsigned int u16Val, void *pCtx);

void HalDispSetCvbsSwRst(unsigned char u8Val, void *pCtx);

void HalDispSetCmdqMux(unsigned char u8Val, void *pCtx);

void HalDispMcuLcdCmdqInit(long unsigned int u32Interface);

void HalDispKeepMcuReset(unsigned char u8Val, void *pCtx);

void HalDispDumpRegTab(void *pCtx, unsigned char *pData, short unsigned int u16RegNum, short unsigned int u16DataSize, unsigned char u8DataOffset);

void HalDispSetFrameLockDummy(short unsigned int u16Val, short unsigned int u16Mask, void *pCtx);

#endif
