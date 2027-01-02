#ifndef _CHIP_COMMON_MIPITX_DRV_PUB_DRV_MIPITX_CSI_H_
#define _CHIP_COMMON_MIPITX_DRV_PUB_DRV_MIPITX_CSI_H_

#include "mhal_mipitx_csi.h"

unsigned char DrvMipiTxCsiIfCreateInstance(void **pCtx);

unsigned char DrvMipiTxCsiIfDestroyInstance(void *pCtx);

unsigned char DrvMipiTxCsiIfSetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg);

unsigned char DrvMipiTxCsiIfGetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg);

unsigned char DrvMipiTxCsiIfSetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pstMipiTimingCfg);

unsigned char DrvMipiTxCsiIfGetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pstMipiTimingCfg);

unsigned char DrvMipiTxCsiIfProcess(void *pCtx, MhalMipiTxCsiInputBufConfig_t *pBufCfg);

unsigned char DrvMipiTxCsiIfGetIrqNum(long unsigned int *pu32IrqNum);

unsigned char DrvMipiTxCsiIfEnableIrq(unsigned char bEn);

MHalMipiTxCsiIrqStatus_e DrvMipiTxCsiIfCheckIrq(void);

unsigned char DrvMipiTxCsiIfSetDbgLevel(void *pDbgLevel);

#endif
