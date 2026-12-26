#ifndef _DRV_ISP_UTIL_H_
#define _DRV_ISP_UTIL_H_


#include "cam_os_wrapper.h"
#include "drv_isp_usersnr.h"

typedef void *ISP_RING_BUF_HND;

typedef void *ISP_BUF_POOL_HND;

typedef void *ISP_BUF_POOL_ELM_HND;

typedef void (*ISP_WORK_QUEUE_CALLBACK_FP)(void *);

typedef enum
{
    E_ISP_WORK_QUEUE_STATUS_INVALID = 0,
    E_ISP_WORK_QUEUE_STATUS_WAITING = 1,
    E_ISP_WORK_QUEUE_STATUS_EXPRIED = 2,
} ISP_WorkQueueStatus_e;

typedef enum
{
    E_ISP_WORK_QUEUE_PARAM_TYPE_SENSOR = 1,
    E_ISP_WORK_QUEUE_PARAM_TYPE_3A = 2,
    E_ISP_WORK_QUEUE_PARAM_TYPE_DGAIN = 4,
    E_ISP_WORK_QUEUE_PARAM_TYPE_AE_OUTPUT = 8,
    E_ISP_WORK_QUEUE_PARAM_TYPE_FE = 16,
    E_ISP_WORK_QUEUE_PARAM_TYPE_OBC_DGAIN = 32,
} ISP_WorkQueueParamType_e;

typedef union
{
    struct
    {
        u32 dev;
        u32 chn;
        u32 vifChn;
        u32 gain;
        u32 shutter;
    } ISP_WorkQueueSensorParam_t;
    struct
    {
        u32 dev;
        u32 chn;
        u8 data[64];
    } ISP_WorkQueueIspParam_t;
    struct
    {
        u32 dev;
        u32 chn;
        ss_miu_addr_t addr;
        u32 size;
    } ISP_WorkQueueRdmaParam_t;
    struct
    {
        u32 dev;
        u32 chn;
        u32 iqIndex;
        u32 iqPerFrameIndex;
        u32 ringMode;
    } ISP_ShadowTypeParam_t;
    struct
    {
        u32 dev;
        u32 chn;
        u32 shutter[3];
        u32 snrGain[3];
        u32 ispGain[3];
        u32 curYx10;
        u32 avgYx10;
        u16 fnx10;
        u32 debandFps;
        u32 hdrRatio[2];
        u32 targetx10;
    } ISP_WorkQueueAeOutputParam_t;
    struct
    {
        u32 dev;
        u32 chn;
        ISP_UserSnrI2cInfo_t *snrI2cInfo;
        ISP_BUF_POOL_ELM_HND bufPoolElmWorking;
    } ISP_WorkQueueSensorRegParam_t;
} ISP_WorkQueueParam_u;

typedef struct
{
    ISP_WorkQueueStatus_e status;
    u64 frameId;
    ISP_WORK_QUEUE_CALLBACK_FP fpWorkCb;
    ISP_WorkQueueParamType_e paramType;
    ISP_WorkQueueParam_u param;
    char msg[32];
    u32 diffCnt;
} ISP_WorkQueueData_t;

typedef struct
{
    CamOsMutex_t lock;
    u32 workNum;
    u32 curIndex;
    ISP_WorkQueueData_t *pWorks;
} ISP_WorkQueue_t;

typedef struct
{
    char *cmd;
    char *param[24];
    int (*call)(int, char **);
} ISP_DbgStoreData_t;

typedef enum
{
    E_ISP_DBG_READ_TYPE_NONE = 0,
    E_ISP_DBG_READ_TYPE_DEVICE = 1,
    E_ISP_DBG_READ_TYPE_CHANNEL = 2,
    E_ISP_DBG_READ_TYPE_MAX = 3,
} ISP_DbgReadType_e;

typedef struct
{
    ISP_DbgReadType_e type;
    char *title;
    int (*call)(void *, void *);
} ISP_DbgReadData_t;

#endif
