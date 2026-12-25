#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_HAL_VENC_RC_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_HAL_VENC_RC_H_

#include "../../../common/inc/hal_vcodec_common.h"
#include "../../../common/inc/mhve_def.h"
#include "../sstar_v5/venc/inc/hal_venc_common.h"

E_CODEC_RET HalVencRcDeflickerInit(ST_HalSeqParam *pstSeqParam, uint32 u32SclDownWidth, uint32 u32SclDownHeight);

E_CODEC_RET HalVencRcSetSadDefaultParameter(ST_HalSadInfo *pstSadInfo);

E_CODEC_RET HalVencRcSetHalAlgDefaultParameter(ST_HalSeqParam *pstSeqParam, E_VCODEC_TYPE eVencEngType);

E_CODEC_RET HalVencRcGetHalDefaultParam(void *pstVencHalParam, void *pstRcSeqParam, E_VENC_HalDefaultParamType_e eHalDefaultParamType);

#endif
