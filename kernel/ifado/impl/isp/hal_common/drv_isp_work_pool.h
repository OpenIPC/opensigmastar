#ifndef _IMPL_ISP_HAL_COMMON_DRV_ISP_WORK_POOL_H_
#define _IMPL_ISP_HAL_COMMON_DRV_ISP_WORK_POOL_H_

#include "cam_os_wrapper.h"
#include "drv_isp.h"

struct task_struct;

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

void DRV_ISP_WORK_ThreadWqFlush(u32 nDevId);

int DRV_ISP_WORK_ThreadWqAddInIsr(u32 nDevId, DrvIspCallback fpCB, void *pData, void *pParam);

int DRV_ISP_WORK_ThreadWqStatusNumWorks(u32 nDevId);

int DRV_ISP_WORK_ThreadWqStatusWorkCounter(u32 nDevId);

int DRV_ISP_WORK_ThreadWqStatusFuncCounter(u32 nDevId);

int DRV_ISP_WORK_ThreadWqStatusTimeoutCounter(u32 nDevId);

void DRV_ISP_WORK_EarlyInit(u32 nDevId);

void DRV_ISP_WORK_FinalRelease(u32 nDevId);

#endif
