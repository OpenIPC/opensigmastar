#ifndef _MI_OS_H_
#define _MI_OS_H_

#include "mi_common.h"

#define CHECK_PARAM_SMALL(x, min, max, ret)                                                                    \
    do                                                                                                         \
    {                                                                                                          \
        if ((x) < (min))                                                                                       \
        {                                                                                                      \
            printf("[%s %d] (%d)para too small [%d %d]!\n", __func__, __LINE__, x, min, max);                  \
            return ret;                                                                                        \
        }                                                                                                      \
    } while (0)

#define CHECK_PARAM_BIG(x, min, max, ret)                                                                      \
    do                                                                                                         \
    {                                                                                                          \
        if ((x) >= (max))                                                                                      \
        {                                                                                                      \
            printf("[%s %d] (%d)para too big! [%d %d]\n", __func__, __LINE__, x, min, max);                    \
            return ret;                                                                                        \
        }                                                                                                      \
    } while (0)

#define CHECK_PARAM(x, min, max, ret)                                                                          \
    do                                                                                                         \
    {                                                                                                          \
        CHECK_PARAM_SMALL(x, min, max, ret);                                                                   \
        CHECK_PARAM_BIG(x, min, max, ret);                                                                     \
    } while (0)

#define CHECK_HANDLE(p, ret)                                                                                   \
    do                                                                                                         \
    {                                                                                                          \
        if (!(p))                                                                                              \
        {                                                                                                      \
            printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);                                       \
            return ret;                                                                                        \
        }                                                                                                      \
    } while (0)

#define CHECK_TYPE(cond, ret)                                                                                  \
    do                                                                                                         \
    {                                                                                                          \
        if (!(cond))                                                                                           \
        {                                                                                                      \
            printf("[%s %d] err Invalid param!\n", __func__, __LINE__);                                        \
            return ret;                                                                                        \
        }                                                                                                      \
    } while (0)

int _MI_property_get(const char *key, char *value, const char *default_value);
int _MI_property_set(const char *key, const char *value);
U32 _MI_OS_GetProp_U32(const char *key, U32 default_val);
S32 _MI_OS_GetProp_S32(const char *key, S32 default_val);
void _MI_OS_DeinitProp(void);
U32 MI_OS_GetTime();
MI_RET MI_OS_MutexCreate(MI_HANDLE *phMutex);
MI_RET MI_OS_MutexDestroy(MI_HANDLE hMutex);
MI_RET MI_OS_MutexLock(MI_HANDLE hMutex);
MI_RET MI_OS_MutexUnlock(MI_HANDLE hMutex);
MI_RET MI_OS_CondCreate(MI_HANDLE *phCond);
MI_RET MI_OS_CondDestroy(MI_HANDLE hCond);
MI_RET MI_OS_CondSignal(MI_HANDLE hCond);
MI_RET MI_OS_CondBroadcast(MI_HANDLE hCond);
MI_RET MI_OS_CondTimedwait(MI_HANDLE hCond, MI_HANDLE hMutex, U32 timeout);
MI_RET MI_OS_EventCreate(MI_HANDLE *phEvent);
MI_RET MI_OS_EventDestroy(MI_HANDLE hEvent);
MI_RET MI_OS_EventReset(MI_HANDLE hEvent);
MI_RET MI_OS_EventSet(MI_HANDLE hEvent);
MI_RET MI_OS_EventWait(MI_HANDLE hEvent, U32 timeout, BOOL *pbTimedOut);
MI_RET MI_OS_CreatePipe(int *pipeFd);
S32 MI_OS_WritePipe(int *pipeFd, void *buf, int byte);
S32 MI_OS_ReadPipe(int *pipeFd, void *buf, int byte);
MI_RET MI_OS_DestroyPipe(int *pipeFd);
S32 MI_OS_WriteDev(S8 *devName, void *buf, S32 byte);

#endif
