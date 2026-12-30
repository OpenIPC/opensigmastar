#ifndef _MHAL_CHIP_COMMON_VPE_HAL_INFINITY6B0_SCL_INC_HAL_SCL_H_
#define _MHAL_CHIP_COMMON_VPE_HAL_INFINITY6B0_SCL_INC_HAL_SCL_H_

#include "hal_scl_st.h"

void HalSclHwInit(void);

void HalSclHwDeInit(void);

void HalSclHwChanOpen(HalSclHandlerConfig_t *pCtx);

void HalSclForceCmdqIrq(HalSclHandlerConfig_t *pCtx, unsigned char bEn);

void HalSclHwClose(HalSclHandlerConfig_t *pCtx);

void HalSclHwSetSizeConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pstSizeCfg);

void HalSclHwSetInputConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg);

void HalSclHwRegFlip(HalSclHandlerConfig_t *pCtx, HalSetRegFilpConfig_t *pstRegFlipCfg);

short unsigned int HalSclGetRegVal(long unsigned int u32Reg);

void HalSclHwWaitDone(HalSclHandlerConfig_t *pCtx, HalSclWaitDoneType_e enWait);

void HalSclHwGetQpHistogram(HalSclHandlerConfig_t *pCtx, HalSetQpHistogramConfig_t *pstQpCfg);

void HalSclSetHvsp1Swap(HalSclHandlerConfig_t *pCtx, unsigned char bSwap);

void HalSclSetHvsp2Swap(HalSclHandlerConfig_t *pCtx, unsigned char bSwap);

void HalSclDmaSetMirror(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);

void HalSclDmaSetFlip(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);

void HalSclDmaSetRot(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);

void HalSclDmaSetConfig(HalSclHandlerConfig_t *pCtx, HalSetDmaConfig_t *pstDmaCfg);

void HalSclDmaSetBufferConfig(HalSclHandlerConfig_t *pCtx, HalSetProcessConfig_t *pstProcessCfg);

#endif
