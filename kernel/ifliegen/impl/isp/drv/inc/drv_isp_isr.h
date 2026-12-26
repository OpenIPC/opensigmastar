#ifndef _DRV_ISP_ISR_H_
#define _DRV_ISP_ISR_H_


#include "cam_os_wrapper.h"
#include "isp_sys_common.h"

typedef void (*ISP_THREAD_WORK_CALLBACK_FP)(void *, void *);

typedef enum
{
    E_ISP_THREAD_WORK_INVALID = 0,
    E_ISP_THREAD_WORK_WAIT = 1,
} ISP_ThreadWorkStatus_e;

typedef enum
{
    E_ISP_FIFOFULL_TYPE_AFIFO = 0,
    E_ISP_FIFOFULL_TYPE_FE_TO_IPU = 1,
    E_ISP_FIFOFULL_TYPE_FE_TO_BE = 2,
    E_ISP_FIFOFULL_TYPE_IPU_TO_BE = 3,
    E_ISP_FIFOFULL_TYPE_MAX = 4,
} ISP_FifoFullType_e;

typedef struct
{
    ISP_THREAD_WORK_CALLBACK_FP fpCB;
    void *pData;
    void *pParam;
    ISP_ThreadWorkStatus_e status;
} ISP_ThreadWork_t;

typedef struct
{
    CamOsSpinlock_t lock;
    CamOsAtomic_t workNum;
    u32 wIdx;
    u32 rIdx;
    CamOsTsem_t sem;
    CamOsThread thread;
    u32 threadWorkCounter;
    u32 threadFuncCounter;
    u32 threadTimeoutCounter;
    u16 priority;
    u16 stackSize;
    ISP_ThreadWork_t work[32];
} ISP_ThreadWorkPool_t;

typedef struct
{
    ISP_THREAD_WORK_CALLBACK_FP fpCB;
    void *pData;
    u32 param;
} ISP_CallBackParam_t;

typedef struct
{
    int count;
    ISP_FifoFullType_e eType;
    int afifoId;
    bool inProcess;
    bool forceReset;
} ISP_FifoFullStatus_t;

#endif
