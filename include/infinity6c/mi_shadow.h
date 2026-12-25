#ifndef _MI_SHADOW_H_
#define _MI_SHADOW_H_

#include "mi_common.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"

#define SHADOW_MAJOR_VERSION 2
#define SHADOW_SUB_VERSION 3
#define MACRO_TO_STR(macro) #macro
#define SHADOW_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_shadow_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_shadow_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_shadow_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_SHADOW_API_VERSION SHADOW_VERSION_STR(SHADOW_MAJOR_VERSION, SHADOW_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_SHADOW_SetCallbackResult(MI_HANDLE hShadow, MI_S32 s32Result);
MI_S32 MI_SHADOW_RegisterDev(MI_SHADOW_RegisterDevParams_t *pstDevParams, MI_HANDLE *phShadow);
MI_S32 MI_SHADOW_UnRegisterDev(MI_HANDLE hShadow);
MI_S32 MI_SHADOW_GetOutputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufConf_t *pstBufConfig,
                                  MI_BOOL *pbBlockedByRateCtrl, MI_SYS_BufInfo_t *pstBufInfo,
                                  MI_SYS_BUF_HANDLE *phBufHandle);
MI_S32 MI_SHADOW_GetInputPortBuf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId, MI_SYS_BufInfo_t *pstBufInfo,
                                 MI_SYS_BUF_HANDLE *phBufHandle);
MI_S32 MI_SHADOW_FinishBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle);
MI_S32 MI_SHADOW_RewindBuf(MI_HANDLE hShadow, MI_SYS_BUF_HANDLE hBufHandle);
MI_S32 MI_SHADOW_WaitOnInputTaskAvailable(MI_HANDLE hShadow, MI_S32 u32TimeOutMs);
MI_S32 MI_SHADOW_EnableChannel(MI_HANDLE hShadow, MI_U32 u32ChnId);
MI_S32 MI_SHADOW_DisableChannel(MI_HANDLE hShadow, MI_U32 u32ChnId);
MI_S32 MI_SHADOW_EnableOutputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId);
MI_S32 MI_SHADOW_DisableOutputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId);
MI_S32 MI_SHADOW_EnableInputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId);
MI_S32 MI_SHADOW_DisableInputPort(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId);
MI_S32 MI_SHADOW_SetInputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId,
                                        MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SHADOW_SetOutputPortBufExtConf(MI_HANDLE hShadow, MI_U32 u32ChnId, MI_U32 u32PortId,
                                         MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
MI_S32 MI_SHADOW_InitDev(MI_SHADOW_InitParam_t *pstInitParam);
MI_S32 MI_SHADOW_DeInitDev(void);

#ifdef __cplusplus
}
#endif

#endif
