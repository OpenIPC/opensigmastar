#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_MHE_INC_HAL_MHE_OPS_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_MHE_INC_HAL_MHE_OPS_H_

#include "../../../../../common/inc/mhve_def.h"
#include "../../venc/inc/hal_venc_common.h"
#include "hal_mhe_syntax.h"

typedef struct
{
    ST_HalSeqParam *pstSeqParam;
    ST_HalFrameParam *pstFrameParam;
    ST_HalMheEncSyntax stHalMheEncSyntax;
} ST_HalMheOps;

E_CODEC_RET HalMheOpsEncBuf(void *pVencOps, void *pstRcSeqParam);

E_CODEC_RET HalMheOpsEncCfg(void *pVencOps);

E_CODEC_RET HalMheOpsEncDone(void *pVencOps, ST_HalCurFrameDoneInfo *pstFrmDoneInfo);

E_CODEC_RET HalMheOpsStreamOn(void *pVencOps);

E_CODEC_RET HalMheOpsRelease(void *pVencOps);

E_CODEC_RET HalMheOpsAcquire(void **ppVencOps, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

#endif
