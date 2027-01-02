#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFORD_VENC_INC_HAL_VENC_RC_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFORD_VENC_INC_HAL_VENC_RC_H_

#include "../../../common/inc/hal_vcodec_common.h"
#include "../../../common/inc/mhve_def.h"
#include "../sstar_v5/venc/inc/hal_venc_common.h"

E_CODEC_RET HalVencRcDeflickerInit(ST_HalSeqParam *pstSeqParam, uint32 u32SclDownWidth, uint32 u32SclDownHeight);

E_CODEC_RET HalVencRcInit(E_VCODEC_TYPE eVencEngType, uint8 u8CtxId, void **ppstRcSeqAttr);

E_CODEC_RET HalVencRcSeqInit(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr, uint8 u8DumpRcFlag, uint8 *u8DumpPath);

E_CODEC_RET HalVencRcFire(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr);

E_CODEC_RET HalVencRcDone(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr, E_VCODEC_TYPE eVencEngType);

E_CODEC_RET HalVencRcEncode(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr, E_VCODEC_TYPE eVencEngType);

E_CODEC_RET HalVencRcSetVenParaCfgUpdatePath(ST_HalSeqParam *pstSeqParam, void *pstRcSeqAttr, ST_HalFrameParam *pstFrameParam, uint8 *pu8CfgPath);

E_CODEC_RET HalVencRcOutputVenParaCfg(ST_HalSeqParam *pstSeqParam, void *pstRcSeqAttr, void *pFd);

E_CODEC_RET HalVencRcSetSadDefaultParameter(ST_HalSadInfo *pstSadInfo);

E_CODEC_RET HalVencRcSetHalAlgDefaultParameter(ST_HalSeqParam *pstSeqParam, E_VCODEC_TYPE eVencEngType);

E_CODEC_RET HalVencRcShowVenParaInfo(void *pfnPrint, void *pFile, ST_HalSeqParam *pstSeqParam, void *pstRcSeqAttr);

E_CODEC_RET HalVencRcGetHalDefaultParam(void *pstVencHalParam, E_VENC_HalDefaultParamType_e eHalDefaultParamType);

#endif
