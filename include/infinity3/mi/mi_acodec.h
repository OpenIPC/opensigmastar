#ifndef __MI_ACODEC_H__
#define __MI_ACODEC_H__

#include "mi_audio_type.h"

#ifdef __cplusplus
extern "C" {
#endif

MI_RET MI_AENC_CreateChn(AENC_CHN AeChn, AencChnAttr_t *pstAttr);

MI_RET MI_AENC_DestroyChn(AENC_CHN AeChn);

MI_RET MI_AENC_StartStream(AENC_CHN AeChn);

MI_RET MI_AENC_GetStream(AENC_CHN AeChn, AudioStream_t *pstStream, S32 sMilliSec);

MI_RET MI_AENC_ReleaseStream(AENC_CHN AeChn, AudioStream_t *pstStream);

S32 MI_AENC_GetFd(AENC_CHN AeChn);

MI_RET MI_ADEC_CreateChn(ADEC_CHN AdChn, AdecChnAttr_t *pstAttr);

MI_RET MI_ADEC_DestroyChn(ADEC_CHN AdChn);

MI_RET MI_ADEC_SendStream(ADEC_CHN AdChn, AudioStream_t *pstStream, S32 sBlock, AdecCallback_t *pAdecCB);

#ifdef __cplusplus
}
#endif

#endif
