#ifndef _DRV_SENSORIF_WORK_POOL_H_
#define _DRV_SENSORIF_WORK_POOL_H_

struct task_struct;

#include "cam_os_wrapper.h"

typedef void (*SENSOR_IF_THREAD_WORK_CALLBACK_FP)(void *);

typedef enum
{
    E_SENSORIF_THREAD_WORK_INVALID = 0,
    E_SENSORIF_THREAD_WORK_WAIT = 1,
} SensorIfThreadWorkStatus_e;

typedef struct
{
    SENSOR_IF_THREAD_WORK_CALLBACK_FP fpCB;
    void *pData;
    int pDataSize;
    SensorIfThreadWorkStatus_e eStatus;
} SensorIfThreadWork_t;

typedef struct task_struct *SENSOR_IF_THREAD_WORK_HANDLE;

typedef struct
{
    CamOsMutex_t tLock;
    CamOsAtomic_t tNumWorks;
    int nWIdx;
    int nRIdx;
    CamOsTsem_t tTsem;
    SENSOR_IF_THREAD_WORK_HANDLE tThread;
    SensorIfThreadWork_t tWorks[16];
    char szName[32];
    char state;
} SensorIfThreadWqPool_t;

int DRV_SENSORIF_WorkThreadWqAdd(SensorIfThreadWqPool_t *ptWorkPool, SENSOR_IF_THREAD_WORK_CALLBACK_FP fpCB, void *pData, int pDataSize);

void DRV_SENSORIF_WorkThreadWqInit(SensorIfThreadWqPool_t *pWorkPool, u8 u8Priority, const char *szName);

void DRV_SENSORIF_WorkThreadWqDeinit(SensorIfThreadWqPool_t *pWorkPool);

int DRV_SENSORIF_WorkThreadWqGet(SensorIfThreadWqPool_t *ptWorkPool, SensorIfThreadWork_t *ptWork);

int DRV_SENSORIF_WorkThreadWqClean(SensorIfThreadWqPool_t *ptWorkPool);

void *DRV_SENSORIF_WorkThreadWqProc(void *pArg);

void DRV_SENSORIF_WorkThreadWqFlush(void);

#endif
