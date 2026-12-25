#ifndef _MI_JPD_H_
#define _MI_JPD_H_

#include "mi_jpd_datatype.h"

#define JPD_MAJOR_VERSION 2
#define JPD_SUB_VERSION 1
#define MACRO_TO_STR(macro) #macro
#define JPD_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_jpd_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_jpd_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_jpd_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_JPD_API_VERSION JPD_VERSION_STR(JPD_MAJOR_VERSION, JPD_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_JPD_CreateDev(MI_JPD_DEV JpdDev, MI_JPD_InitParam_t *pstInitParam);
MI_S32 MI_JPD_DestroyDev(MI_JPD_DEV JpdDev);
MI_S32 MI_JPD_CreateChn(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn, MI_JPD_ChnCreatConf_t *pstChnCreatConf);
MI_S32 MI_JPD_DestroyChn(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn);
MI_S32 MI_JPD_GetChnAttr(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn, MI_JPD_ChnAttr_t *pstChnAttr);
MI_S32 MI_JPD_StartChn(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn);
MI_S32 MI_JPD_StopChn(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn);
MI_S32 MI_JPD_GetChnStatus(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn, MI_JPD_ChnStatus_t *pstChnStatus);
MI_S32 MI_JPD_ResetChn(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn);
MI_S32 MI_JPD_GetStreamBuf(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn, MI_U32 u32RequiredLength,
                           MI_JPD_StreamBuf_t *pstRetStreamBuf, MI_S32 s32MilliSecToWait);
MI_S32 MI_JPD_PutStreamBuf(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn, MI_JPD_StreamBuf_t *pstRetStreamBuf);
MI_S32 MI_JPD_DropStreamBuf(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn, MI_JPD_StreamBuf_t *pstRetStreamBuf);
MI_S32 MI_JPD_QueryStreamInfo(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn, MI_JPD_DirectInputBuf_t *pstInputBuf,
                              MI_JPD_StreamInfo_t *pstStreamInfo);
MI_S32 MI_JPD_DirectBufDecode(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn, MI_JPD_DirectInputBuf_t *pstInputBuf,
                              MI_JPD_DirectOutputBuf_t *pstOutputBuf);
MI_S32 MI_JPD_PauseChn(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn);
MI_S32 MI_JPD_RefreshChn(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn);
MI_S32 MI_JPD_ResumeChn(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn);
MI_S32 MI_JPD_StepChn(MI_JPD_DEV JpdDev, MI_JPD_CHN JpdChn);

#ifdef __cplusplus
}
#endif

#endif
