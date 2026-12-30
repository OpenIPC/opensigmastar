#ifndef _MHAL_CHIP_COMMON_ISP_DRV_INC_DRV_ISP_WORK_POOL_H_
#define _MHAL_CHIP_COMMON_ISP_DRV_INC_DRV_ISP_WORK_POOL_H_

#include "cam_os_wrapper.h"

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
    CamOsTcond_t tTcond;
    IspDriverThreadWorkHandle tThread;
    IspDriverThreadWork_t tWorks[64];
    unsigned char bShouldStop;
} IspDriverThreadWqPool_t;

#endif
