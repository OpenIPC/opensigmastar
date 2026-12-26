#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_VENC_INC_HAL_VENC_DPB_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_VENC_INC_HAL_VENC_DPB_H_

#include "../../../../../common/inc/mhve_def.h"
#include "hal_venc_common.h"

E_CODEC_RET HalVencDpbManaOneFrame(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

E_CODEC_RET HalVencDpbUpdateFrame(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

E_CODEC_RET HalVencDpbDoneFrame(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalCurFrameDoneInfo *pstFrmDoneInfo);

E_CODEC_RET HalVencDpbInit(ST_HalSeqParam *pstSeqParam);

E_CODEC_RET HalVencDpbDeinit(ST_HalSeqParam *pstSeqParam);

#endif
