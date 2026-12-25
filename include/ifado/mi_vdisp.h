#ifndef _MI_VDISP_H_
#define _MI_VDISP_H_

#include "mi_vdisp_datatype.h"

#define VDISP_MAJOR_VERSION 2
#define VDISP_SUB_VERSION 6
#define MACRO_TO_STR(macro) #macro
#define VDISP_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_vdisp_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_vdisp_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_vdisp_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_VDISP_API_VERSION VDISP_VERSION_STR(VDISP_MAJOR_VERSION, VDISP_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_VDISP_Init(void);
MI_S32 MI_VDISP_Exit(void);
MI_S32 MI_VDISP_OpenDevice(MI_VDISP_DEV DevId);
MI_S32 MI_VDISP_CloseDevice(MI_VDISP_DEV DevId);
MI_S32 MI_VDISP_SetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId,
                                  MI_VDISP_OutputPortAttr_t *pstOutputPortAttr);
MI_S32 MI_VDISP_GetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId,
                                  MI_VDISP_OutputPortAttr_t *pstOutputPortAttr);
MI_S32 MI_VDISP_SetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr);
MI_S32 MI_VDISP_GetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr);
MI_S32 MI_VDISP_EnableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);
MI_S32 MI_VDISP_DisableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);
MI_S32 MI_VDISP_ResumeInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);
MI_S32 MI_VDISP_PauseInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);
MI_S32 MI_VDISP_StartDev(MI_VDISP_DEV DevId);
MI_S32 MI_VDISP_StopDev(MI_VDISP_DEV DevId);
MI_S32 MI_VDISP_MoveToTop(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);
MI_S32 MI_VDISP_InitDev(MI_VDISP_InitParam_t *pstInitParam);
MI_S32 MI_VDISP_DeInitDev(void);

#ifdef __cplusplus
}
#endif

#endif
