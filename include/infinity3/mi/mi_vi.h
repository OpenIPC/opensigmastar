#ifndef __MI_VI_H__
#define __MI_VI_H__

#include "mi_vi_type.h"

#ifdef __cplusplus
extern "C" {
#endif

MI_RET MI_VI_SetDevAttr(const ViDevAtrr_t *pstAttr);

MI_RET MI_VI_GetDevAttr(ViDevAtrr_t *pstAttr);

MI_RET MI_VI_SetChnAttr(VI_CHN ViChn, const ViChnAttr_t *pstAttr);

MI_RET MI_VI_GetChnAttr(VI_CHN ViChn, ViChnAttr_t *pstAttr);

MI_RET MI_VI_EnableChn(VI_CHN ViChn);

MI_RET MI_VI_DisableChn(VI_CHN ViChn);

MI_RET MI_VI_GetFrame(VI_CHN ViChn, VideoFrameInfo_t *pstFrameInfo);

MI_RET MI_VI_GetFrameTimeOut(VI_CHN ViChn, VideoFrameInfo_t *pstFrameInfo, U32 u32MilliSec);

MI_RET MI_VI_ReleaseFrame(VI_CHN ViChn, VideoFrameInfo_t *pstFrameInfo);

MI_RET MI_VI_GetFrameEx(VI_CHN ViChn, VideoFrameInfoEx_t *pstFrameInfo);

MI_RET MI_VI_GetFrameTimeOutEx(VI_CHN ViChn, VideoFrameInfoEx_t *pstFrameInfo, U32 u32MilliSec);

MI_RET MI_VI_ReleaseFrameEx(VI_CHN ViChn, VideoFrameInfoEx_t *pstFrameInfo);

MI_RET MI_VI_ReleaseMutiFrame(VI_CHN ViChn, VideoFrameInfo_t *pstFrameInfo, U32 restFrameNum);

MI_RET MI_VI_SetSensorFrameRate(F32 frameRate);
MI_RET MI_VI_GetSensorFrameRate(F32 *frameRate);

MI_RET MI_VI_FlashTrigger(VI_CHN ViChn);

MI_RET MI_VI_SetFrameDepth(VI_CHN ViChn, U32 depth);

MI_RET MI_VI_GetFrameDepth(VI_CHN ViChn, U32 *pDepth);

MI_RET MI_VI_SetRotate(S32 Rotation);

MI_RET MI_ISP_SetInputCrop(U32 nChannel, Rect_t CropRect);
MI_RET MI_ISP_GetInputCrop(U32 nChannel, Rect_t *pCropRect);

MI_RET MI_ISP_SetDigitalZoom(U32 nChannel, S32 Width, S32 Height);
MI_RET MI_ISP_GetDigitalZoom(U32 nChannel, S32 *pWidth, S32 *pHeight);

MI_RET MI_ISP_SetExclusionRect(U32 nChannel, Rect_t ExclusionRect);
MI_RET MI_ISP_GetExclusionRect(U32 nChannel, Rect_t *pExclusionRect);

MI_RET MI_VI_SetChnCrop(VI_CHN ViChn, Rect_t *pRect);

#ifdef __cplusplus
}
#endif

#endif
