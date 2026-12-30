#ifndef _CHIP_COMMON_MIPITX_HAL_INFINITY6E_INC_HAL_MIPITX_CSI_H_
#define _CHIP_COMMON_MIPITX_HAL_INFINITY6E_INC_HAL_MIPITX_CSI_H_

#include "../pub/hal_mipitx_csi_st.h"

void HalMipiTxCsiHwPhySetting(void);

void HalMipiTxCsiHwSetDphyTiming(HalMipiTxCsiHwDphyTimingConfig_t *pstDphyTimingCfg);

void HalMipiTxCsiHwSetLpllConfig(HalMipiTxCsiHwLpllConfig_t *pstLpllCfg);

void HalMipiTxCsiSetLaneSwap(HalMipiTxCsiHwPolarityConfig_t *pstPolarityCfg);

void HalMipiTxCsiHwSetParamConfig(HalMipiTxCsiHwCtxContain_t *pstHwCtx, HalMipiTxCsiParamConfig_t *pParamCfg);

void HalMipiTxCsiHwSetProcess(HalMipiTxCsiInputBufConfig_t *pBufCfg);

void HalMipiTxCsiHwInit(void);

void HalMipiTxCsiSetClk(long unsigned int u32Clk);

#endif
