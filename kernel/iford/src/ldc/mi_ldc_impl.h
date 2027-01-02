#ifndef _IMPL_LDC_MI_LDC_IMPL_H_
#define _IMPL_LDC_MI_LDC_IMPL_H_

#include "include/mi_ldc_share_datatype.h"
#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 MI_LDC_IMPL_Init(void);

MI_S32 MI_LDC_IMPL_DeInit(void);

MI_S32 MI_LDC_IMPL_CreateDevice(MI_LDC_DEV devId);

MI_S32 MI_LDC_IMPL_DestroyDevice(MI_LDC_DEV devId);

MI_S32 MI_LDC_IMPL_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr, mi_ldc_ShareMem_t *pstShareMem);

MI_S32 MI_LDC_IMPL_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_GetInputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_InputPortAttr_t *pstGetInputAttr);

MI_S32 MI_LDC_IMPL_SetInputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_InputPortAttr_t *pstSetInputAttr);

MI_S32 MI_LDC_IMPL_UnbindAllInputport(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstGetOutputAttr);

MI_S32 MI_LDC_IMPL_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstSetOutputAttr);

MI_S32 MI_LDC_IMPL_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);

MI_S32 MI_LDC_IMPL_AttachToChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstAttachChnPort);

MI_S32 MI_LDC_IMPL_DetachFromChn(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_ChnPort_t *pstAttachChnPort);

MI_S32 MI_LDC_IMPL_DoLutDirectTask(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_LutTaskAttr_t *pstLutTask);

MI_S32 MI_LDC_IMPL_SetBatchCfg(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_MMaBuf_t *pstBinCfgBuf);

MI_S32 MI_LDC_IMPL_DoneDisEvent(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_DisEvent_t *pstEvent);

MI_S32 MI_LDC_IMPL_WaitDisEvent(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_DisEvent_t *pstEvent);

MI_S32 MI_LDC_IMPL_MmaAlloc(MI_LDC_DEV devId, MI_LDC_CHN chnId, char *szBufName, MI_BOOL bTailAlloc, mi_ldc_MMaBuf_t *pstBuf);

MI_S32 MI_LDC_IMPL_MmaFree(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_MMaBuf_t *pstBuf);

MI_S32 MI_LDC_IMPL_Insmod(void);

void MI_LDC_IMPL_Rmmod(void);

MI_S32 MI_LDC_IMPL_QueryChannelShareData(MI_LDC_DEV devId, MI_LDC_CHN chnId, mi_ldc_ShareMem_t *pstShareMem);

#endif
