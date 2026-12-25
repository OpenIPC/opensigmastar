#ifndef _IMPL_VIF_MI_MI_VIF_WORKPOOL_H_
#define _IMPL_VIF_MI_MI_VIF_WORKPOOL_H_

#include "cam_os_wrapper.h"

struct task_struct;

typedef void (*MI_VIF_ThreadWorkCallback_fp)(void *, int);

typedef enum
{
    E_MI_VIF_THREAD_WORK_INVALID = 0,
    E_MI_VIF_THREAD_WORK_WAIT = 1,
} MI_VIF_ThreadWorkStatus_e;

struct MI_VIF_ThreadWork_s
{
    MI_VIF_ThreadWorkCallback_fp fpCB;
    void *pData;
    int pDataSize;
    MI_VIF_ThreadWorkStatus_e eStatus;
};

typedef struct MI_VIF_ThreadWork_s MI_VIF_ThreadWork_t;

typedef struct task_struct *MI_VIF_ThreadWorkHandle;

struct MI_VIF_ThreadWqPool_s
{
    CamOsMutex_t tLock;
    CamOsAtomic_t tNumWorks;
    int nWIdx;
    int nRIdx;
    CamOsTsem_t tTsem;
    MI_VIF_ThreadWorkHandle tThread;
    MI_VIF_ThreadWork_t tWorks[16];
    char szName[32];
};

typedef struct MI_VIF_ThreadWqPool_s MI_VIF_ThreadWqPool_t;

#endif
