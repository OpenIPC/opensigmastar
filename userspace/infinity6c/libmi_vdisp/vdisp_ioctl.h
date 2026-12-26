#ifndef _VDISP_IOCTL_H_
#define _VDISP_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_vdisp_datatype.h"

#define MI_ERR_VDISP_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_VDISP, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

typedef struct MI_VDISP_SetOutputPortAttr_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_PORT PortId;
    MI_VDISP_OutputPortAttr_t stOutputPortAttr;
} MI_VDISP_SetOutputPortAttr_t;

typedef struct MI_VDISP_GetOutputPortAttr_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_PORT PortId;
    MI_VDISP_OutputPortAttr_t stOutputPortAttr;
} MI_VDISP_GetOutputPortAttr_t;

typedef struct MI_VDISP_SetInputChnAttr_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;
    MI_VDISP_InputChnAttr_t stInputChnAttr;
} MI_VDISP_SetInputChnAttr_t;

typedef struct MI_VDISP_GetInputChnAttr_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;
    MI_VDISP_InputChnAttr_t stInputChnAttr;
} MI_VDISP_GetInputChnAttr_t;

typedef struct MI_VDISP_EnableInputChn_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;
} MI_VDISP_EnableInputChn_t;

typedef struct MI_VDISP_DisableInputChn_s
{
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;
} MI_VDISP_DisableInputChn_t;

#endif
