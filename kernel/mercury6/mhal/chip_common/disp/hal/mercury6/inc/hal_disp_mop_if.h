#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_MOP_IF_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_MOP_IF_H_

#include "../../pub/hal_disp_st.h"

HalDispQueryRet_e HalDispMopIfGetInfoInputPortInit(void *pCtx, void *pCfg);

void HalDispMopIfSetInputPortInit(void *pCtx, void *pCfg);

HalDispQueryRet_e HalDispMopIfGetInfoInputPortEnable(void *pCtx, void *pCfg);

void HalDispMopIfSetInputPortEnable(void *pCtx, void *pCfg);

HalDispQueryRet_e HalDispMopIfGetInfoInputPortAttr(void *pCtx, void *pCfg);

void HalDispMopIfSetInputPortAttr(void *pCtx, void *pCfg);

HalDispQueryRet_e HalDispMopIfGetInfoInputPortFlip(void *pCtx, void *pCfg);

void HalDispMopIfSetInputPortFlip(void *pCtx, void *pCfg);

HalDispQueryRet_e HalDispMopIfGetInfoInputPortRotate(void *pCtx, void *pCfg);

void HalDispMopIfSetInputPortRotate(void *pCtx, void *pCfg);

HalDispQueryRet_e HalDispMopIfGetInfoInputPortCrop(void *pCtx, void *pCfg);

void HalDispMopIfSetInputPortCrop(void *pCtx, void *pCfg);

HalDispQueryRet_e HalDispMopIfGetInfoStretchWinSize(void *pCtx, void *pCfg);

void HalDispMopIfSetInfoStretchWinSize(void *pCtx, void *pCfg);

void HalDispMopIfSetInfoHextSize(void *pCtx, void *pCfg);

void HalDispMopIfInputPortDeinit(void);

void HalDispMopIfSetInfoStretchWinMop0Auto(void *pCtx, unsigned char bEnAuto);

HalDispQueryRet_e HalDispMopIfGetInfoInputPortRingBuffAttr(void *pCtx, void *pCfg);

void HalDispMopIfSetInputPortRingBuffAttr(void *pCtx, void *pCfg);

HalDispQueryRet_e HalDispMopIfGetInfoImiStartAddr(void *pCtx, void *pCfg);

void HalDispMopIfSetImiStartAddr(void *pCtx, void *pCfg);

void HalDispMopIfSetDdbfWr(void *pCtx);

void HalDispMopIfSetForceWr(void *pCtx, unsigned char bEn);

#endif
