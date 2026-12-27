#ifndef _VDISP_IOCTL_H_
#define _VDISP_IOCTL_H_

typedef struct MI_VDISP_DisableInputChn_s MI_VDISP_DisableInputChn_t;
typedef struct MI_VDISP_EnableInputChn_s MI_VDISP_EnableInputChn_t;
typedef struct MI_VDISP_GetInputChnAttr_s MI_VDISP_GetInputChnAttr_t;
typedef struct MI_VDISP_GetOutputPortAttr_s MI_VDISP_GetOutputPortAttr_t;
typedef struct MI_VDISP_InputPortAttr_s MI_VDISP_InputChnAttr_t;
typedef struct MI_VDISP_OutputPortAttr_s MI_VDISP_OutputPortAttr_t;
typedef struct MI_VDISP_SetInputChnAttr_s MI_VDISP_SetInputChnAttr_t;
typedef struct MI_VDISP_SetOutputPortAttr_s MI_VDISP_SetOutputPortAttr_t;
typedef struct MI_VDISP_TopWindow_s MI_VDISP_TopWindow_t;

#include "mi_vdisp_datatype.h"

struct MI_VDISP_TopWindow_s
{
    MI_VDISP_DEV devId;
    MI_VDISP_CHN chnId;
};

typedef struct MI_VDISP_TopWindow_s MI_VDISP_TopWindow_t;

struct MI_VDISP_SetOutputPortAttr_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_PORT PortId;
    MI_VDISP_OutputPortAttr_t stOutputPortAttr;
};

typedef struct MI_VDISP_SetOutputPortAttr_s MI_VDISP_SetOutputPortAttr_t;

struct MI_VDISP_GetOutputPortAttr_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_PORT PortId;
    MI_VDISP_OutputPortAttr_t stOutputPortAttr;
};

typedef struct MI_VDISP_GetOutputPortAttr_s MI_VDISP_GetOutputPortAttr_t;

struct MI_VDISP_SetInputChnAttr_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;
    MI_VDISP_InputChnAttr_t stInputChnAttr;
};

typedef struct MI_VDISP_SetInputChnAttr_s MI_VDISP_SetInputChnAttr_t;

struct MI_VDISP_GetInputChnAttr_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;
    MI_VDISP_InputChnAttr_t stInputChnAttr;
};

typedef struct MI_VDISP_GetInputChnAttr_s MI_VDISP_GetInputChnAttr_t;

struct MI_VDISP_EnableInputChn_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;
};

typedef struct MI_VDISP_EnableInputChn_s MI_VDISP_EnableInputChn_t;

struct MI_VDISP_DisableInputChn_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;
};

typedef struct MI_VDISP_DisableInputChn_s MI_VDISP_DisableInputChn_t;

#endif
