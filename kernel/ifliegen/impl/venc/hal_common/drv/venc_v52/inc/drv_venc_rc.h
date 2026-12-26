#ifndef _DRV_VENC_RC_H_
#define _DRV_VENC_RC_H_


#include "hal_vcodec_common.h"
#include "hal_venc_common.h"
#include "mhve_def.h"

E_CODEC_RET DRV_VENC_RC_GetHalDefaultParam(void *pstVencHalParam, void *pstRcAttr, E_VENC_HalDefaultParamType_e eHalDefaultParamType);

E_CODEC_RET DRV_VENC_RC_ShowVenParaInfo(PROC_PRINT pFunc, void *handle, void *pstDev, uint32 u32ChnId, void *pstRiscRcAttr, ST_HAL_VENC_HW_REG *pstRiscHwReg);

E_CODEC_RET DRV_VENC_RC_SetSadDefaultParameter(ST_HAL_SAD_INFO *pstSadInfo);

E_CODEC_RET DRV_VENC_RC_GetRcTag(void *pRcTag);

#endif
