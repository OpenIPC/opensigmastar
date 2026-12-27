#ifndef _MI_VIF_WORKPOOL_H_
#define _MI_VIF_WORKPOOL_H_

typedef struct MI_VIF_WORKPOOL_ThreadWork_s MI_VIF_WORKPOOL_ThreadWork_t;
typedef struct MI_VIF_WORKPOOL_ThreadWqPool_s MI_VIF_WORKPOOL_ThreadWqPool_t;
struct task_struct;

#include "cam_os_wrapper.h"

typedef void (*MI_VIF_THREAD_WORK_CALLBACK_FP)(void *, int);

typedef enum
{
    E_MI_VIF_THREAD_WORK_INVALID = 0,
    E_MI_VIF_THREAD_WORK_WAIT = 1,
} MI_VIF_ThreadWorkStatus_e;

struct MI_VIF_WORKPOOL_ThreadWork_s
{
    MI_VIF_THREAD_WORK_CALLBACK_FP fpCB;
    void *pData;
    int pDataSize;
    MI_VIF_ThreadWorkStatus_e eStatus;
};

typedef struct MI_VIF_WORKPOOL_ThreadWork_s MI_VIF_WORKPOOL_ThreadWork_t;

typedef struct task_struct *MI_VIF_ThreadWorkHandle;

struct MI_VIF_WORKPOOL_ThreadWqPool_s
{
    CamOsMutex_t tLock;
    CamOsAtomic_t tNumWorks;
    int nWIdx;
    int nRIdx;
    CamOsTsem_t tTsem;
    MI_VIF_ThreadWorkHandle tThread;
    MI_VIF_WORKPOOL_ThreadWork_t tWorks[16];
    char szName[32];
    char state;
};

typedef struct MI_VIF_WORKPOOL_ThreadWqPool_s MI_VIF_WORKPOOL_ThreadWqPool_t;

int MI_VIF_WORKPOOL_ThreadWqAdd(MI_VIF_WORKPOOL_ThreadWqPool_t *ptWorkPool, MI_VIF_THREAD_WORK_CALLBACK_FP fpCB, void *pData, int pDataSize);

void MI_VIF_WORKPOOL_ThreadWqInit(MI_VIF_WORKPOOL_ThreadWqPool_t *pWorkPool, u8 u8Priority, const char *szName);

void MI_VIF_WORKPOOL_ThreadWqDeinit(MI_VIF_WORKPOOL_ThreadWqPool_t *pWorkPool);

int MI_VIF_WORKPOOL_ThreadWqGet(MI_VIF_WORKPOOL_ThreadWqPool_t *ptWorkPool, MI_VIF_WORKPOOL_ThreadWork_t *ptWork);

int MI_VIF_WORKPOOL_ThreadWqClean(MI_VIF_WORKPOOL_ThreadWqPool_t *ptWorkPool);

void *MI_VIF_WORKPOOL_ThreadWqProc(void *pArg);

void MI_VIF_WORKPOOL_ThreadWqFlush(void);

#endif
