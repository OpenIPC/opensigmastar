#ifndef _INTERFACE_SRC_LDC_LDC_IOCTL_H_
#define _INTERFACE_SRC_LDC_LDC_IOCTL_H_

#include "include/mi_ldc_share_datatype.h"
#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_sys_datatype.h"

struct MI_LDC_CreateDevice_s
{
    MI_LDC_DEV devId;
};

typedef struct MI_LDC_CreateDevice_s MI_LDC_CreateDevice_t;

struct MI_LDC_CreateChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_ChnAttr_t stChnAttr;
    mi_ldc_ShareMem_t stShareMem;
};

typedef struct MI_LDC_CreateChannel_s MI_LDC_CreateChannel_t;

struct MI_LDC_DestroyChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
};

typedef struct MI_LDC_DestroyChannel_s MI_LDC_DestroyChannel_t;

struct MI_LDC_SetInputPortAttr_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_InputPortAttr_t stSetInputAttr;
};

typedef struct MI_LDC_SetInputPortAttr_s MI_LDC_SetInputPortAttr_t;

struct MI_LDC_GetInputPortAttr_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_InputPortAttr_t stGetInputAttr;
};

typedef struct MI_LDC_GetInputPortAttr_s MI_LDC_GetInputPortAttr_t;

struct MI_LDC_SetOutputPortAttr_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_OutputPortAttr_t stSetOutputAttr;
};

typedef struct MI_LDC_SetOutputPortAttr_s MI_LDC_SetOutputPortAttr_t;

struct MI_LDC_GetOutputPortAttr_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_OutputPortAttr_t stGetOutputAttr;
};

typedef struct MI_LDC_GetOutputPortAttr_s MI_LDC_GetOutputPortAttr_t;

struct MI_LDC_StartChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
};

typedef struct MI_LDC_StartChannel_s MI_LDC_StartChannel_t;

struct MI_LDC_StopChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
};

typedef struct MI_LDC_StopChannel_s MI_LDC_StopChannel_t;

struct MI_LDC_AttachChn_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_SYS_ChnPort_t stChnPort;
};

typedef struct MI_LDC_AttachChn_s MI_LDC_AttachChn_t;

struct MI_LDC_DetachChn_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_SYS_ChnPort_t stChnPort;
};

typedef struct MI_LDC_DetachChn_s MI_LDC_DetachChn_t;

struct MI_LDC_DoLutDirectTask_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_LutTaskAttr_t stLutTask;
};

typedef struct MI_LDC_DoLutDirectTask_s MI_LDC_DoLutDirectTask_t;

struct MI_LDC_SetBatchCfg_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    mi_ldc_MMaBuf_t stBinCfgBuf;
};

typedef struct MI_LDC_SetBatchCfg_s MI_LDC_SetBatchCfg_t;

struct MI_LDC_DoneDisEvent_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    mi_ldc_DisEvent_t stDisEvent;
};

typedef struct MI_LDC_DoneDisEvent_s MI_LDC_DoneDisEvent_t;

struct MI_LDC_WaitDisEvent_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    mi_ldc_DisEvent_t stDisEvent;
};

typedef struct MI_LDC_WaitDisEvent_s MI_LDC_WaitDisEvent_t;

struct MI_LDC_MmaAlloc_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    char szBufName[32];
    MI_BOOL bTailAlloc;
    mi_ldc_MMaBuf_t stBuf;
};

typedef struct MI_LDC_MmaAlloc_s MI_LDC_MmaAlloc_t;

struct MI_LDC_MmaFree_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    mi_ldc_MMaBuf_t stBuf;
};

typedef struct MI_LDC_MmaFree_s MI_LDC_MmaFree_t;

struct MI_LDC_QueryChannelShareData_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    mi_ldc_ShareMem_t stShareMem;
};

typedef struct MI_LDC_QueryChannelShareData_s MI_LDC_QueryChannelShareData_t;

#endif
