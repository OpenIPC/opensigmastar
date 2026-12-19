#ifndef __CAM_OS_WRAPPER_H__
#define __CAM_OS_WRAPPER_H__


typedef unsigned char u8;

typedef short unsigned int u16;

typedef unsigned int u32;

typedef long long unsigned int u64;

typedef signed int s32;

typedef enum
{
    CAM_OS_OK               = 0,
    CAM_OS_FAIL             = -1,
    CAM_OS_PARAM_ERR        = -2,
    CAM_OS_ALLOCMEM_FAIL    = -3,
    CAM_OS_TIMEOUT          = -4,
    CAM_OS_RESOURCE_BUSY    = -5,
    CAM_OS_INTERRUPTED      = -6,
} CamOsRet_e;

typedef struct
{
    u32 nPriv[7];
} CamOsMutex_t;

void CamOsPrintf(const char *szFmt, ...);

s32 CamOsSnprintf(char *szBuf, u32 nSize, const char *szFmt, ...);

CamOsRet_e CamOsMutexInit(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexDestroy(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexLock(CamOsMutex_t *ptMutex);

CamOsRet_e CamOsMutexUnlock(CamOsMutex_t *ptMutex);

void *CamOsMemAlloc(u32 nSize);

void CamOsMemRelease(void *pPtr);

#endif
