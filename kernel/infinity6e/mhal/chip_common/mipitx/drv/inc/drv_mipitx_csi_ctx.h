#ifndef _CHIP_COMMON_MIPITX_DRV_INC_DRV_MIPITX_CSI_CTX_H_
#define _CHIP_COMMON_MIPITX_DRV_INC_DRV_MIPITX_CSI_CTX_H_

#include "../../hal/infinity6e/pub/hal_mipitx_csi_st.h"

typedef struct
{
    HalMipiTxCsiParamConfig_t stParamCfg;
    HalMipiTxCsiMipiTimingConfig_t stMipiTimingCfg;
    HalMipiTxCsiInputBufConfig_t stBufCfg;
} DrvMipiTxCsiHalCtxContain_t;

typedef struct
{
    unsigned char bUsed;
    DrvMipiTxCsiHalCtxContain_t *pstHalCtx;
    HalMipiTxCsiHwCtxContain_t *pstHwCtx;
} DrvMipiTxCsiCtxConfig_t;

unsigned char DrvMipiTxCsiCtxInit(void);

unsigned char DrvMipiTxCsiCtxDeInit(void);

unsigned char DrvMipiTxCsiCtxAllocate(DrvMipiTxCsiCtxConfig_t **pCtx);

unsigned char DrvMipiTxCsiCtxFree(DrvMipiTxCsiCtxConfig_t *pCtx);

unsigned char DrvMipiTxCsiCtxIsAllFree(void);

#endif
