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
    u32 nPriv[7];
} CamOsMutex_t;

void CamOsPrintf(const char *szFmt, ...);

CamOsRet_e CamOsMutexInit(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexDestroy(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexLock(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexUnlock(CamOsMutex_t *ptMutex);

void *CamOsMemAlloc(u32 nSize);

void *CamOsMemCalloc(u32 nNum, u32 nSize);

void CamOsMemRelease(void *pPtr);

#endif
