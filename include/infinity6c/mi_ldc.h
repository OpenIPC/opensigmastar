#ifndef _MI_LDC_H_
#define _MI_LDC_H_

#include "mi_common.h"
#include "mi_ldc_datatype.h"

#define LDC_MAJOR_VERSION 3
#define LDC_SUB_VERSION 1
#define MACRO_TO_STR(macro) #macro
#define LDC_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_ldc_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_ldc_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_ldc_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_LDC_API_VERSION LDC_VERSION_STR(LDC_MAJOR_VERSION, LDC_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_LDC_CreateDevice(MI_LDC_DEV devId, MI_LDC_DevAttr_t *pstDevAttr);
MI_S32 MI_LDC_DestroyDevice(MI_LDC_DEV devId);
MI_S32 MI_LDC_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr);
MI_S32 MI_LDC_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);
MI_S32 MI_LDC_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr);
MI_S32 MI_LDC_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr);
MI_S32 MI_LDC_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);
MI_S32 MI_LDC_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);
MI_S32 MI_LDC_SetChnParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParam_t *pstChnParam);
MI_S32 MI_LDC_DoLutDirectTask(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_LutTaskAttr_t *pstLutTask);
MI_S32 MI_LDC_AttachToChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstChnPort);
MI_S32 MI_LDC_DetachFromChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstChnPort);

#ifdef __cplusplus
}
#endif

#endif
