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
    u32 nPriority;
    u32 nStackSize;
    char *szName;
    struct
    {
        u32 nRuntime;
        u32 nDeadline;
    } Sched;
} CamOsThreadAttrb_t, *pCamOsThreadAttrb;

typedef void *CamOsThread;

void CamOsMsSleep(u32 nMsec);

CamOsRet_e CamOsThreadCreate(CamOsThread *ptThread, CamOsThreadAttrb_t *ptAttrb, void *(*pfnStartRoutine)(void *),
                             void *pArg);

CamOsRet_e CamOsThreadJoin(CamOsThread tThread);

CamOsRet_e CamOsThreadSetName(CamOsThread tThread, const char *szName);

#endif
