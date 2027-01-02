#ifndef _LDC_IOCTL_H_
#define _LDC_IOCTL_H_

#include <sys/ioctl.h>

#include "mi_ldc_share_datatype.h"

typedef struct MI_LDC_CreateDevice_s
{
    MI_LDC_DEV devId;
} MI_LDC_CreateDevice_t;

typedef struct MI_LDC_CreateChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_ChnAttr_t stChnAttr;
    mi_ldc_ShareMem_t stShareMem;
} MI_LDC_CreateChannel_t;

typedef struct MI_LDC_DestroyChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
} MI_LDC_DestroyChannel_t;

typedef struct MI_LDC_SetInputPortAttr_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_InputPortAttr_t stSetInputAttr;
} MI_LDC_SetInputPortAttr_t;

typedef struct MI_LDC_SetOutputPortAttr_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_OutputPortAttr_t stSetOutputAttr;
} MI_LDC_SetOutputPortAttr_t;

typedef struct MI_LDC_StartChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
} MI_LDC_StartChannel_t;

typedef struct MI_LDC_StopChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
} MI_LDC_StopChannel_t;

typedef struct MI_LDC_AttachChn_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_SYS_ChnPort_t stChnPort;
} MI_LDC_AttachChn_t;

typedef struct MI_LDC_DetachChn_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_SYS_ChnPort_t stChnPort;
} MI_LDC_DetachChn_t;

typedef struct MI_LDC_SetBatchCfg_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    mi_ldc_MMaBuf_t stBinCfgBuf;
} MI_LDC_SetBatchCfg_t;

typedef struct MI_LDC_DoneDisEvent_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    mi_ldc_DisEvent_t stDisEvent;
} MI_LDC_DoneDisEvent_t;

typedef struct MI_LDC_WaitDisEvent_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    mi_ldc_DisEvent_t stDisEvent;
} MI_LDC_WaitDisEvent_t;

typedef struct MI_LDC_MmaAlloc_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_U8 szBufName[32];
    MI_BOOL bTailAlloc;
    mi_ldc_MMaBuf_t stBuf;
} MI_LDC_MmaAlloc_t;

typedef struct MI_LDC_MmaFree_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    mi_ldc_MMaBuf_t stBuf;
} MI_LDC_MmaFree_t;

typedef struct MI_LDC_QueryChannelShareData_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    mi_ldc_ShareMem_t stShareMem;
} MI_LDC_QueryChannelShareData_t;

#define MI_LDC_CREATE_DEVICE            _IOW('i', 0, MI_LDC_CreateDevice_t)
#define MI_LDC_DESTROY_DEVICE           _IOW('i', 1, MI_LDC_DEV)
#define MI_LDC_CREATE_CHANNEL           _IOWR('i', 2, MI_LDC_CreateChannel_t)
#define MI_LDC_DESTROY_CHANNEL          _IOW('i', 3, MI_LDC_DestroyChannel_t)
#define MI_LDC_GET_INPUT_PORT_ATTR      _IOWR('i', 4, MI_LDC_SetInputPortAttr_t)
#define MI_LDC_SET_INPUT_PORT_ATTR      _IOW('i', 5, MI_LDC_SetInputPortAttr_t)
#define MI_LDC_GET_OUTPUT_PORT_ATTR     _IOWR('i', 6, MI_LDC_SetOutputPortAttr_t)
#define MI_LDC_SET_OUTPUT_PORT_ATTR     _IOW('i', 7, MI_LDC_SetOutputPortAttr_t)
#define MI_LDC_START_CHANNEL            _IOW('i', 8, MI_LDC_StartChannel_t)
#define MI_LDC_STOP_CHANNEL             _IOW('i', 9, MI_LDC_StopChannel_t)
#define MI_LDC_ATTACH_TO_CHN            _IOW('i', 10, MI_LDC_AttachChn_t)
#define MI_LDC_DETACH_FROM_CHN          _IOW('i', 11, MI_LDC_DetachChn_t)
#define MI_LDC_SET_BATCH_CFG            _IOW('i', 13, MI_LDC_SetBatchCfg_t)
#define MI_LDC_DONE_DIS_EVENT           _IOW('i', 14, MI_LDC_DoneDisEvent_t)
#define MI_LDC_WAIT_DIS_EVENT           _IOWR('i', 15, MI_LDC_WaitDisEvent_t)
#define MI_LDC_MMA_ALLOC                _IOWR('i', 16, MI_LDC_MmaAlloc_t)
#define MI_LDC_MMA_FREE                 _IOW('i', 17, MI_LDC_MmaFree_t)
#define MI_LDC_QUERY_CHANNEL_SHARE_DATA _IOWR('i', 18, MI_LDC_QueryChannelShareData_t)

#endif
