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

#define CAM_OS_MUTEX_SIZE 7

typedef struct
{
    u32 nPriv[CAM_OS_MUTEX_SIZE];
} CamOsMutex_t;

void CamOsMsSleep(u32 nMsec);

CamOsRet_e CamOsMutexInit(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexDestroy(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexLock(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexUnlock(CamOsMutex_t *ptMutex);

#endif
