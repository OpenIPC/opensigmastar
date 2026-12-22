#ifndef _LDC_IOCTL_H_
#define _LDC_IOCTL_H_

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

#endif
