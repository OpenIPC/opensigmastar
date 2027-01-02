#ifndef _LDC_IOCTL_H_
#define _LDC_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_LDC_CreateDevice_s
{
    MI_LDC_DEV devId;
    MI_LDC_WorkMode_e eWorkMode;
} MI_LDC_CreateDevice_t;

typedef struct MI_LDC_CreateChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_ChannelAttr_t LdcChnattr;
} MI_LDC_CreateChannel_t;

typedef struct MI_LDC_DestroyChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
} MI_LDC_DestroyChannel_t;

typedef struct MI_LDC_SetConfig_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    void *pConfAddr;
    MI_U32 u32Size;
} MI_LDC_SetConfig_t;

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

#define MI_LDC_CREATE_DEVICE        _IOW('i', 2, MI_LDC_CreateDevice_t)
#define MI_LDC_DESTROY_DEVICE       _IOW('i', 3, MI_LDC_DEV)
#define MI_LDC_CREATE_CHANNEL       _IOW('i', 4, MI_LDC_CreateChannel_t)
#define MI_LDC_DESTROY_CHANNEL      _IOW('i', 5, MI_LDC_DestroyChannel_t)
#define MI_LDC_SET_CONFIG           _IOW('i', 6, MI_LDC_SetConfig_t)
#define MI_LDC_SET_OUTPUT_PORT_ATTR _IOW('i', 7, MI_LDC_SetOutputPortAttr_t)
#define MI_LDC_START_CHANNEL        _IOW('i', 8, MI_LDC_StartChannel_t)
#define MI_LDC_STOP_CHANNEL         _IOW('i', 9, MI_LDC_StopChannel_t)

#endif
