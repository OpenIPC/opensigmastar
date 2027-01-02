#ifndef _VDISP_IOCTL_H_
#define _VDISP_IOCTL_H_

#include <sys/ioctl.h>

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

#define MI_VDISP_INIT                   _IO('i', 0)
#define MI_VDISP_EXIT                   _IO('i', 1)
#define MI_VDISP_OPEN_DEVICE            _IOW('i', 2, MI_VDISP_DEV)
#define MI_VDISP_CLOSE_DEVICE           _IOW('i', 3, MI_VDISP_DEV)
#define MI_VDISP_SET_OUTPUT_PORT_ATTR   _IOW('i', 4, MI_VDISP_SetOutputPortAttr_t)
#define MI_VDISP_GET_OUTPUT_PORT_ATTR   _IOWR('i', 5, MI_VDISP_GetOutputPortAttr_t)
#define MI_VDISP_SET_INPUT_CHANNEL_ATTR _IOW('i', 6, MI_VDISP_SetInputChnAttr_t)
#define MI_VDISP_GET_INPUT_CHANNEL_ATTR _IOWR('i', 7, MI_VDISP_GetInputChnAttr_t)
#define MI_VDISP_ENABLE_INPUT_CHANNEL   _IOW('i', 8, MI_VDISP_EnableInputChn_t)
#define MI_VDISP_DISABLE_INPUT_CHANNEL  _IOW('i', 9, MI_VDISP_DisableInputChn_t)
#define MI_VDISP_START_DEV              _IOW('i', 10, MI_VDISP_DEV)
#define MI_VDISP_STOP_DEV               _IOW('i', 11, MI_VDISP_DEV)

#endif
