#ifndef _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSORIF_WORK_POOL_H_
#define _IMPL_SENSOR_DRV_INC_SENSORIF_DRV_SENSORIF_WORK_POOL_H_

#include "cam_os_wrapper.h"

struct task_struct;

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
    CamOsSpinlock_t tAddLock;
} SensorIfThreadWqPool_t;

int DRV_SENSORIF_WORK_ThreadWqAdd(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWorkCallback_fp fpCB, void *pData, u32 pDataSize);

void DRV_SENSORIF_WORK_ThreadWqInit(SensorIfThreadWqPool_t *pWorkPool, u8 u8Priority, const char *szName);

void DRV_SENSORIF_WORK_ThreadWqDeinit(SensorIfThreadWqPool_t *pWorkPool);

#endif
