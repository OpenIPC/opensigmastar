#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_VENC_INC_HAL_VENC_OPS_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_VENC_INC_HAL_VENC_OPS_H_

#include "../../../../../common/inc/mhve_def.h"
#include "hal_venc_common.h"

E_CODEC_RET HalVencOpsCalcFixedBw(ST_HalSeqParam *pstSeqParam);

E_CODEC_RET HalVenOpsCaculateTmvpScale(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

E_CODEC_RET HalVencOpsVenCfg(ST_HalSeqParam *pstHalSeqParams, ST_HalFrameParam *pstHalFrameParams);

E_CODEC_RET HalVencOpsRiscvFrameCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

E_CODEC_RET HalVencOpsEncDone(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalCurFrameDoneInfo *pstFrmDoneInfo);

E_CODEC_RET HalVencOpsCheckStatus(ST_HalSeqParam *pstSeqParam, codec_status_e *peCodecStatus);

E_CODEC_RET HalVencOpsFlushCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

#endif
