#ifndef _MI_JPD_H_
#define _MI_JPD_H_

#include "mi_common.h"
#include "mi_sys_datatype.h"
#include "mi_jpd_datatype.h"

#define JPD_MAJOR_VERSION 2
#define JPD_SUB_VERSION 0
#define MACRO_TO_STR(macro) #macro
#define JPD_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_jpd_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_jpd_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_jpd_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_JPD_API_VERSION JPD_VERSION_STR(JPD_MAJOR_VERSION, JPD_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_JPD_CreateDev(MI_U32 JpdDev, MI_JPD_InitParam_t *pstInitParam);
MI_S32 MI_JPD_DestroyDev(MI_U32 JpdDev);
MI_S32 MI_JPD_CreateChn(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_ChnCreatConf_t *pstChnCreatConf);
MI_S32 MI_JPD_DestroyChn(MI_U32 JpdDev, MI_U32 JpdChn);
MI_S32 MI_JPD_GetChnAttr(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_ChnAttr_t *pstChnAttr);
MI_S32 MI_JPD_StartChn(MI_U32 JpdDev, MI_U32 JpdChn);
MI_S32 MI_JPD_StopChn(MI_U32 JpdDev, MI_U32 JpdChn);
MI_S32 MI_JPD_GetChnStatus(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_ChnStatus_t *pstChnStatus);
MI_S32 MI_JPD_ResetChn(MI_U32 JpdDev, MI_U32 JpdChn);
MI_S32 MI_JPD_GetStreamBuf(MI_U32 JpdDev, MI_U32 JpdChn, MI_U32 u32RequiredLength, MI_JPD_StreamBuf_t *pstRetStreamBuf,
                           MI_S32 s32MilliSecToWait);
MI_S32 MI_JPD_PutStreamBuf(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_StreamBuf_t *pstRetStreamBuf);
MI_S32 MI_JPD_DropStreamBuf(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_StreamBuf_t *pstRetStreamBuf);
MI_S32 MI_JPD_QueryStreamInfo(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_DirectInputBuf_t *pstInputBuf,
                              MI_JPD_StreamInfo_t *pstStreamInfo);
MI_S32 MI_JPD_DirectBufDecode(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_DirectInputBuf_t *pstInputBuf,
                              MI_JPD_DirectOutputBuf_t *pstOutputBuf);

#ifdef __cplusplus
}
#endif

#endif
