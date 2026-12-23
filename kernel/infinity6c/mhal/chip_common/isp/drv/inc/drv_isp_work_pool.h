#ifndef _MHAL_CHIP_COMMON_ISP_DRV_INC_DRV_ISP_WORK_POOL_H_
#define _MHAL_CHIP_COMMON_ISP_DRV_INC_DRV_ISP_WORK_POOL_H_

#include "cam_os_wrapper.h"
#include <linux/sched.h>

typedef void (*ISP_DRIVER_THREAD_WORK_CALLBACK_FP)(void *, void *);

typedef enum
{
    E_ISP_DRIVER_THREAD_WORK_INVALID = 0,
    E_ISP_DRIVER_THREAD_WORK_WAIT = 1,
} IspDriverThreadWorkStatus_e;

typedef struct
{
    ISP_DRIVER_THREAD_WORK_CALLBACK_FP fpCB;
    void *pData;
    void *pParam;
    IspDriverThreadWorkStatus_e eStatus;
} IspDriverThreadWork_t;

typedef struct task_struct *IspDriverThreadWorkHandle_t;

typedef struct
{
    CamOsMutex_t tLock;
    CamOsAtomic_t tNumWorks;
    int nWIdx;
    int nRIdx;
    CamOsTsem_t tTsem;
    IspDriverThreadWorkHandle_t tThread;
    IspDriverThreadWork_t *tWorks;
    unsigned char bShouldStop;
    unsigned int nThreadWorkCounter;
    unsigned int nThreadFuncCounter;
    unsigned int nThreadTimeoutCounter;
} IspDriverThreadWqPool_t;

#endif
