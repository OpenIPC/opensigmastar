#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_MFE_INC_HAL_MFE_OPS_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_MFE_INC_HAL_MFE_OPS_H_

#include "../../../../../common/inc/mhve_def.h"
#include "../../venc/inc/hal_venc_common.h"
#include "hal_mfe_syntax.h"

typedef struct
{
    ST_HalSeqParam *pstSeqParam;
    ST_HalFrameParam *pstFrameParam;
    ST_HalMfeEncSyntax stHalMfeEncSyntax;
} ST_HalMfeOps;

E_CODEC_RET HalMfeOpsEncBuf(void *pVencOps, void *pstRcSeqParam);

E_CODEC_RET HalMfeOpsEncCfg(void *pVencOps);

E_CODEC_RET HalMfeOpsEncDone(void *pVencOps, ST_HalCurFrameDoneInfo *pstFrmDoneInfo);

E_CODEC_RET HalMfeOpsStreamOn(void *pVencOps);

E_CODEC_RET HalMfeOpsRelease(void *pVencOps);

E_CODEC_RET HalMfeOpsAcquire(void **ppVencOps, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

#endif
