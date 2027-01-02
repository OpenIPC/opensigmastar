#ifndef _CHIP_COMMON_VPE_HAL_INFINITY6E_SCL_INC_HAL_SCL_H_
#define _CHIP_COMMON_VPE_HAL_INFINITY6E_SCL_INC_HAL_SCL_H_

#include "hal_scl_st.h"

void HalSclHwInit(void);

void HalSclHwDeInit(void);

void HalSclHwChanOpen(HalSclHandlerConfig_t *pCtx);

void HalSclForceCmdqIrq(HalSclHandlerConfig_t *pCtx, unsigned char bEn);

void HalSclHwClose(HalSclHandlerConfig_t *pCtx);

void HalSclHwSetSizeConfig(HalSclHandlerConfig_t *pCtx, HalSetSizeConfig_t *pstSizeCfg);

void HalSclHwSetInputConfig(HalSclHandlerConfig_t *pCtx, HalSetInputConfig_t *pstInputCfg);

void HalSclHwRegFlip(HalSclHandlerConfig_t *pCtx, HalSetRegFilpConfig_t *pstRegFlipCfg);

void HalSclHwWaitDone(HalSclHandlerConfig_t *pCtx, HalSclWaitDoneType_e enWait);

void HalSclHwGetQpHistogram(HalSclHandlerConfig_t *pCtx, HalSetQpHistogramConfig_t *pstQpCfg);

void HalSclHwSwReset(HalSetSwResetConfig_t *pstReset);

void HalSclHwSetDmaMirror(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);

void HalSclHwSetDmaFlip(HalSclHandlerConfig_t *pCtx, HalSetImageConfig_t *pstImgCfg);

void HalSclHwSetDmaConfig(HalSclHandlerConfig_t *pCtx, HalSetDmaConfig_t *pstDmaCfg);

void HalSclHwSetDmaBufConfig(HalSclHandlerConfig_t *pCtx, HalSetProcessConfig_t *pstProcessCfg);

#endif
