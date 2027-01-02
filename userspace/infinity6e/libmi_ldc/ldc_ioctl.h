#ifndef _LDC_IOCTL_H_
#define _LDC_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_LDC_CreateDevice_s
{
    MI_LDC_DEV devId;
} MI_LDC_CreateDevice_t;

typedef struct MI_LDC_CreateChannel_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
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

typedef struct MI_LDC_SetBatchViewConfig_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_Config_t *pstCfg;
    MI_U32 u32CfgNum;
} MI_LDC_SetBatchViewConfig_t;

typedef struct MI_LDC_GetOutputPortAttr_s
{
    MI_LDC_DEV devId;
    MI_LDC_CHN chnId;
    MI_LDC_OutputPortAttr_t stGetOutputAttr;
} MI_LDC_GetOutputPortAttr_t;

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

#define MI_LDC_CREATE_DEVICE         _IOW('i', 2, MI_LDC_CreateDevice_t)
#define MI_LDC_DESTROY_DEVICE        _IOW('i', 3, MI_LDC_DEV)
#define MI_LDC_CREATE_CHANNEL        _IOW('i', 4, MI_LDC_CreateChannel_t)
#define MI_LDC_DESTROY_CHANNEL       _IOW('i', 5, MI_LDC_DestroyChannel_t)
#define MI_LDC_SET_CONFIG            _IOW('i', 6, MI_LDC_SetConfig_t)
#define MI_LDC_GET_OUTPUT_PORT_ATTR  _IOWR('i', 7, MI_LDC_GetOutputPortAttr_t)
#define MI_LDC_START_CHANNEL         _IOW('i', 8, MI_LDC_StartChannel_t)
#define MI_LDC_STOP_CHANNEL          _IOW('i', 9, MI_LDC_StopChannel_t)
#define MI_LDC_SET_BATCH_VIEW_CONFIG _IOW('i', 10, MI_LDC_SetBatchViewConfig_t)

#endif
