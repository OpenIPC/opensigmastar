#ifndef _CAM_OS_WRAPPER_H_
#define _CAM_OS_WRAPPER_H_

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
    unsigned long nPriv[7];
} CamOsMutex_t;

typedef struct
{
    unsigned long nPriv[5];
} CamOsTsem_t;

typedef struct
{
    unsigned long nPriv[9];
} CamOsRwsem_t;

typedef struct
{
    unsigned int nPriority;
    unsigned int nStackSize;
    char *szName;
    struct
    {
        unsigned int nRuntime;
        unsigned int nDeadline;
    } Sched;
} CamOsThreadAttrb_t, *pCamOsThreadAttrb;

typedef void *CamOsThread;

CamOsRet_e CamOsPrintf(const char *szFmt, ...);
CamOsRet_e CamOsMutexInit(CamOsMutex_t *ptMutex);
CamOsRet_e CamOsMutexDestroy(CamOsMutex_t *ptMutex);
CamOsRet_e CamOsMutexLock(CamOsMutex_t *ptMutex);
CamOsRet_e CamOsMutexUnlock(CamOsMutex_t *ptMutex);
CamOsRet_e CamOsTsemInit(CamOsTsem_t *ptTsem, unsigned int nVal);
CamOsRet_e CamOsTsemDeinit(CamOsTsem_t *ptTsem);
void CamOsTsemDown(CamOsTsem_t *ptTsem);
void CamOsTsemUp(CamOsTsem_t *ptTsem);
CamOsRet_e CamOsRwsemInit(CamOsRwsem_t *ptRwsem);
CamOsRet_e CamOsRwsemDeinit(CamOsRwsem_t *ptRwsem);
void CamOsRwsemUpRead(CamOsRwsem_t *ptRwsem);
void CamOsRwsemUpWrite(CamOsRwsem_t *ptRwsem);
void CamOsRwsemDownRead(CamOsRwsem_t *ptRwsem);
void CamOsRwsemDownWrite(CamOsRwsem_t *ptRwsem);
void CamOsMsSleep(unsigned int nMsec);
void CamOsUsSleep(unsigned int nUsec);
unsigned int CamOsMsSleepInterruptible(unsigned int nMsec);
CamOsRet_e CamOsThreadCreate(CamOsThread *ptThread, CamOsThreadAttrb_t *ptAttrb, void *(*pfnStartRoutine)(void *),
                             void *pArg);
CamOsRet_e CamOsThreadJoin(CamOsThread tThread);
CamOsRet_e CamOsThreadSetName(CamOsThread tThread, const char *szName);
void *CamOsMemAlloc(unsigned int nSize);
void *CamOsMemCalloc(unsigned int nNum, unsigned int nSize);
void CamOsMemRelease(void *pPtr);

#endif
