#ifndef _CAM_OS_WRAPPER_H_
#define _CAM_OS_WRAPPER_H_

typedef unsigned int u32;

typedef enum
{
    CAM_OS_OK            = 0,
    CAM_OS_FAIL          = -1,
    CAM_OS_PARAM_ERR     = -2,
    CAM_OS_ALLOCMEM_FAIL = -3,
    CAM_OS_TIMEOUT       = -4,
    CAM_OS_RESOURCE_BUSY = -5,
    CAM_OS_INTERRUPTED   = -6,
} CamOsRet_e;

typedef struct
{
    u32 nPriv[9];
} CamOsRwsem_t;

typedef struct
{
    u32 nPriv[8];
} CamOsMutex_t;

CamOsRet_e CamOsMutexInit(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexLock(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexUnlock(CamOsMutex_t *ptMutex);

typedef struct
{
    u32 nSec;
    u32 nNanoSec;
} CamOsTimespec_t;

void CamOsUsSleep(u32 nUsec);

void CamOsGetTimeOfDay(CamOsTimespec_t *ptRes);

CamOsRet_e CamOsRwsemInit(CamOsRwsem_t *ptRwsem);

void CamOsRwsemUpRead(CamOsRwsem_t *ptRwsem);

void CamOsRwsemUpWrite(CamOsRwsem_t *ptRwsem);

void CamOsRwsemDownRead(CamOsRwsem_t *ptRwsem);

void CamOsRwsemDownWrite(CamOsRwsem_t *ptRwsem);

void *CamOsMemAlloc(u32 nSize);

void CamOsMemRelease(void *pPtr);

#endif
