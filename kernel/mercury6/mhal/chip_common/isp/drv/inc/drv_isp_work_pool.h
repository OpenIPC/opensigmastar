#ifndef _CHIP_COMMON_ISP_DRV_INC_DRV_ISP_WORK_POOL_H_
#define _CHIP_COMMON_ISP_DRV_INC_DRV_ISP_WORK_POOL_H_

#include "cam_os_wrapper.h"
#include <linux/sched.h>

typedef void (*IspDriverThreadWorkCallback_fp)(void *, void *);

typedef enum
{
    eIspDriverThreadWork_Invalid = 0,
    eIspDriverThreadWork_Wait = 1,
} IspDriverThreadWorkStatus_e;

typedef struct
{
    IspDriverThreadWorkCallback_fp fpCB;
    void *pData;
    void *pParam;
    IspDriverThreadWorkStatus_e eStatus;
} IspDriverThreadWork_t;

typedef struct task_struct *IspDriverThreadWorkHandle;

typedef struct
{
    CamOsMutex_t tLock;
    CamOsAtomic_t tNumWorks;
    int nWIdx;
    int nRIdx;
    CamOsTsem_t tTsem;
    IspDriverThreadWorkHandle tThread;
    IspDriverThreadWork_t *tWorks;
    unsigned char bShouldStop;
    unsigned int nThreadWorkCounter;
    unsigned int nThreadFuncCounter;
    unsigned int nThreadTimeoutCounter;
} IspDriverThreadWqPool_t;

#endif
