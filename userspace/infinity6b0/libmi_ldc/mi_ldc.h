#ifndef _MI_LDC_H_
#define _MI_LDC_H_

#include "mi_ldc_datatype.h"

MI_S32 MI_LDC_CreateDevice(MI_LDC_DEV devId, MI_LDC_WorkMode_e eWorkMode);
MI_S32 MI_LDC_DestroyDevice(MI_LDC_DEV devId);
MI_S32 MI_LDC_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChannelAttr_t *pstChnlAttr);
MI_S32 MI_LDC_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);
MI_S32 MI_LDC_SetChnBin(MI_LDC_DEV devId, MI_LDC_CHN chnId, const MI_S8 *pConfigPath);
MI_S32 MI_LDC_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstOutputAttr);
MI_S32 MI_LDC_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);
MI_S32 MI_LDC_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);
MI_S32 _MI_LDC_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pConfAddr, MI_U32 u32Size);

#endif
