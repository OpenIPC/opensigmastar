#ifndef _LDC_IOCTL_H_
#define _LDC_IOCTL_H_

#include <linux/ioctl.h>
#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"

struct MI_LDC_CreateDevice_s
{
    MI_LDC_DEV devId;
};

typedef struct MI_LDC_CreateDevice_s MI_LDC_CreateDevice_t;

struct MI_LDC_CreateChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_ChnAttr_t stChnnAttr;
};

typedef struct MI_LDC_CreateChannel_s MI_LDC_CreateChannel_t;

struct MI_LDC_DestroyChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
};

typedef struct MI_LDC_DestroyChannel_s MI_LDC_DestroyChannel_t;

typedef enum
{
    E_MI_LDC_CMD_CREATE_DEVICE,
    E_MI_LDC_CMD_DESTROY_DEVICE,
    E_MI_LDC_CMD_CREATE_CHANNEL,
    E_MI_LDC_CMD_DESTROY_CHANNEL,
    E_MI_LDC_CMD_GET_OUTPUT_PORT_ATTR,
    E_MI_LDC_CMD_SET_OUTPUT_PORT_ATTR,
    E_MI_LDC_CMD_START_CHANNEL,
    E_MI_LDC_CMD_STOP_CHANNEL,
    E_MI_LDC_CMD_SET_CHN_PARAM,
    E_MI_LDC_CMD_DO_LUT_DIRECT_TASK,
    E_MI_LDC_CMD_GET_CHN_ATTR,
    E_MI_LDC_CMD_MAX,
} MI_LDC_Cmd_e;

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

struct MI_LDC_SetChnParam_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_ChnParam_t stChnParam;
};

typedef struct MI_LDC_SetChnParam_s MI_LDC_SetChnParam_t;

struct MI_LDC_DoLutDirectTask_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_LutTaskAttr_t stLutTask;
};

typedef struct MI_LDC_DoLutDirectTask_s MI_LDC_DoLutDirectTask_t;

struct MI_LDC_IoctlModuleInfo_s
{
    MI_U16 u16DevUseCnt;
};

typedef struct MI_LDC_IoctlModuleInfo_s MI_LDC_IoctlModuleInfo_t;

struct MI_LDC_GetChnAttr_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_ChnAttr_t stChnAttr;
};

typedef struct MI_LDC_GetChnAttr_s MI_LDC_GetChnAttr_t;

struct MI_LDC_CreateChannelV2_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_ChnAttrV2_t stChnnAttr;
};

typedef struct MI_LDC_CreateChannelV2_s MI_LDC_CreateChannelV2_t;

struct MI_LDC_SetChnParamV2_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_ChnParamV2_t stChnParam;
};

typedef struct MI_LDC_SetChnParamV2_s MI_LDC_SetChnParamV2_t;

struct MI_LDC_GetChnAttrV2_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_ChnAttrV2_t stChnAttr;
};

typedef struct MI_LDC_GetChnAttrV2_s MI_LDC_GetChnAttrV2_t;

#define MI_LDC_CREATE_DEVICE _IOW('i', E_MI_LDC_CMD_CREATE_DEVICE, MI_LDC_CreateDevice_t)
#define MI_LDC_DESTROY_DEVICE _IOW('i', E_MI_LDC_CMD_DESTROY_DEVICE, MI_LDC_DEV)
#define MI_LDC_CREATE_CHANNEL _IOW('i', E_MI_LDC_CMD_CREATE_CHANNEL, MI_LDC_CreateChannel_t)
#define MI_LDC_DESTROY_CHANNEL _IOW('i', E_MI_LDC_CMD_DESTROY_CHANNEL, MI_LDC_DestroyChannel_t)
#define MI_LDC_GET_OUTPUT_PORT_ATTR _IOWR('i', E_MI_LDC_CMD_GET_OUTPUT_PORT_ATTR, MI_LDC_GetOutputPortAttr_t)
#define MI_LDC_SET_OUTPUT_PORT_ATTR _IOW('i', E_MI_LDC_CMD_SET_OUTPUT_PORT_ATTR, MI_LDC_SetOutputPortAttr_t)
#define MI_LDC_START_CHANNEL _IOW('i', E_MI_LDC_CMD_START_CHANNEL, MI_LDC_StartChannel_t)
#define MI_LDC_STOP_CHANNEL _IOW('i', E_MI_LDC_CMD_STOP_CHANNEL, MI_LDC_StopChannel_t)
#define MI_LDC_SET_CHN_PARAM _IOW('i', E_MI_LDC_CMD_SET_CHN_PARAM, MI_LDC_SetChnParam_t)
#define MI_LDC_DO_LUT_DIRECT_TASK _IOW('i', E_MI_LDC_CMD_DO_LUT_DIRECT_TASK, MI_LDC_DoLutDirectTask_t)
#define MI_LDC_GET_CHN_ATTR _IOWR('i', E_MI_LDC_CMD_GET_CHN_ATTR, MI_LDC_GetChnAttr_t)
#define MI_LDC_CREATE_CHANNEL_V2 _IOW('i', E_MI_LDC_CMD_CREATE_CHANNEL, MI_LDC_CreateChannelV2_t)
#define MI_LDC_SET_CHN_PARAM_V2 _IOW('i', E_MI_LDC_CMD_SET_CHN_PARAM, MI_LDC_SetChnParamV2_t)
#define MI_LDC_GET_CHN_ATTR_V2 _IOWR('i', E_MI_LDC_CMD_GET_CHN_ATTR, MI_LDC_GetChnAttrV2_t)

#endif
