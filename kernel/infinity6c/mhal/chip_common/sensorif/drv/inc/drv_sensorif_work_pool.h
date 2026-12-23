#ifndef _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_DRV_SENSORIF_WORK_POOL_H_
#define _MHAL_CHIP_COMMON_SENSORIF_DRV_INC_DRV_SENSORIF_WORK_POOL_H_

#include "cam_os_wrapper.h"
#include <linux/sched.h>

typedef void (*SensorIfThreadWorkCallback_fp)(void *);

typedef enum
{
    E_SENSORIF_THREAD_WORK_INVALID = 0,
    E_SENSORIF_THREAD_WORK_WAIT = 1,
} SensorIfThreadWorkStatus_e;

typedef struct
{
    SensorIfThreadWorkCallback_fp fpCB;
    void *pData;
    SensorIfThreadWorkStatus_e eStatus;
} SensorIfThreadWork_t;

typedef struct task_struct *SensorIfThreadWorkHandle;

typedef struct
{
    CamOsMutex_t tLock;
    CamOsAtomic_t tNumWorks;
    int nWIdx;
    int nRIdx;
    CamOsTsem_t tTsem;
    SensorIfThreadWorkHandle tThread;
    SensorIfThreadWork_t tWorks[16];
    char szName[32];
} SensorIfThreadWqPool_t;

int SensorIfThreadWqAdd(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWorkCallback_fp fpCB, void *pData);

void SensorIfThreadWqInit(SensorIfThreadWqPool_t *pWorkPool, u8 u8Priority, const char *szName);

void SensorIfThreadWqDeinit(SensorIfThreadWqPool_t *pWorkPool);

#endif
