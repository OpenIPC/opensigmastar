#include <dlfcn.h>
#include "mi_common.h"
#include "mi_os.h"

#ifdef __GLIBC__
#include <execinfo.h>
#endif

#define EVENT_WAIT_FOREVER 0xffffffff
#define PROPERTY_VALUE_MAX 92

typedef struct
{
    BOOL bSignaled;
    pthread_mutex_t mutex;
    pthread_cond_t condition;
} MI_THREAD_EVENT;

static int (*dlsym_property_get)(const char *, char *, const char *);
static void *atLibHandle;
static int (*dlsym_property_set)(const char *, const char *);

int _MI_property_get(const char *key, char *value, const char *default_value)
{
    if (dlsym_property_get == NULL)
    {
        atLibHandle = dlopen("libat.so", RTLD_NOW);
        if (atLibHandle == NULL)
        {
            LOG_ERROR(DBG_MODULE_WRAPER, " %s: load libat.so error \n", __func__);
            return 0;
        }
        dlsym_property_get = dlsym(atLibHandle, "property_get");
        if (dlsym_property_get == NULL)
        {
            LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym property_get failed, %s\n", __func__, dlerror());
            return 0;
        }
    }
    return dlsym_property_get(key, value, default_value);
}

int _MI_property_set(const char *key, const char *value)
{
    if (dlsym_property_set == NULL)
    {
        if (atLibHandle == NULL)
        {
            atLibHandle = dlopen("libat.so", RTLD_NOW);
            if (atLibHandle == NULL)
            {
                LOG_ERROR(DBG_MODULE_WRAPER, " %s: load libat.so error \n", __func__);
                return 0;
            }
        }
        dlsym_property_set = dlsym(atLibHandle, "property_set");
        if (dlsym_property_set == NULL)
        {
            LOG_ERROR(DBG_MODULE_WRAPER, " %s: dlsym property_set failed, %s\n", __func__, dlerror());
            return 0;
        }
    }
    return dlsym_property_set(key, value);
}

U32 _MI_OS_GetProp_U32(const char *key, U32 default_val)
{
    S8 strProp[PROPERTY_VALUE_MAX];
    S8 strDefault[PROPERTY_VALUE_MAX];

    sprintf(strDefault, "%d", default_val);
    _MI_property_get(key, strProp, strDefault);
    return atoi(strProp);
}

S32 _MI_OS_GetProp_S32(const char *key, S32 default_val)
{
    S8 strProp[PROPERTY_VALUE_MAX];
    S8 strDefault[PROPERTY_VALUE_MAX];

    sprintf(strDefault, "%d", default_val);
    _MI_property_get(key, strProp, strDefault);
    return atoi(strProp);
}

void _MI_OS_DeinitProp(void)
{
    if (atLibHandle != NULL)
    {
        dlclose(atLibHandle);
        atLibHandle = NULL;
    }
    dlsym_property_get = NULL;
    dlsym_property_set = NULL;
}

static inline void add_timespecs(struct timespec *time, long millisecs)
{
    long long nsec = time->tv_nsec + (long long)millisecs * 1000000;

    while (nsec > 1000000000)
    {
        time->tv_sec++;
        nsec -= 1000000000;
    }
    time->tv_nsec = nsec;
}

void *MI_SYS_Aligned_Malloc(size_t s, size_t alignTo)
{
    S8 *pFull = malloc(s + alignTo + sizeof(S8 *));
    S8 *pAlligned = (S8 *)(((unsigned long)pFull + sizeof(S8 *) + alignTo - 1) & ~(alignTo - 1));

    *(S8 **)(pAlligned - sizeof(S8 *)) = pFull;
    return pAlligned;
}

void MI_SYS_Aligned_Free(void *p)
{
    S8 *pFull;

    if (p == NULL)
        return;
    pFull = *(S8 **)((S8 *)p - sizeof(S8 *));
    free(pFull);
}

MI_RET MI_OS_MutexCreate(MI_HANDLE *phMutex)
{
    static pthread_mutexattr_t oAttr;
    static pthread_mutexattr_t *pAttr;
    pthread_mutex_t *pMutex = malloc(sizeof(pthread_mutex_t));

    if (pAttr == NULL && !pthread_mutexattr_init(&oAttr) && !pthread_mutexattr_settype(&oAttr, PTHREAD_MUTEX_RECURSIVE))
        pAttr = &oAttr;

    if (pMutex == NULL || pthread_mutex_init(pMutex, pAttr) != 0)
    {
        free(pMutex);
        return MI_RET_RESOURCE_LIMITED;
    }
    *phMutex = pMutex;
    return MI_RET_SUCCESS;
}

MI_RET MI_OS_MutexDestroy(MI_HANDLE hMutex)
{
    pthread_mutex_t *pMutex = hMutex;

    if (pMutex == NULL)
        return MI_RET_BAD_PARAMETER;
    if (pthread_mutex_destroy(pMutex) != 0)
        return MI_RET_BAD_PARAMETER;
    free(pMutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_OS_MutexTryLock(MI_HANDLE hMutex)
{
    pthread_mutex_t *pMutex = hMutex;
    int err;

    if (pMutex == NULL)
        return MI_RET_BAD_PARAMETER;

    err = pthread_mutex_trylock(pMutex);
    switch (err)
    {
    case 0:
        return MI_RET_SUCCESS;
    case EINVAL:
        return MI_RET_BAD_PARAMETER;
    case EBUSY:
        return MI_RET_BUSY;
    default:
        return MI_RET_UNDERFINED;
    }
}

MI_RET MI_OS_MutexLock(MI_HANDLE hMutex)
{
    pthread_mutex_t *pMutex = hMutex;
    int err;

    if (pMutex == NULL)
        return MI_RET_BAD_PARAMETER;

    err = pthread_mutex_lock(pMutex);
    switch (err)
    {
    case 0:
        return MI_RET_SUCCESS;
    case EINVAL:
        return MI_RET_BAD_PARAMETER;
    case EDEADLK:
        return MI_RET_NOT_READY;
    default:
        return MI_RET_UNDERFINED;
    }
}

MI_RET MI_OS_MutexUnlock(MI_HANDLE hMutex)
{
    pthread_mutex_t *pMutex = hMutex;
    int err;

    if (pMutex == NULL)
        return MI_RET_BAD_PARAMETER;

    err = pthread_mutex_unlock(pMutex);
    switch (err)
    {
    case 0:
        return MI_RET_SUCCESS;
    case EINVAL:
        return MI_RET_BAD_PARAMETER;
    case EPERM:
        return MI_RET_NOT_READY;
    default:
        return MI_RET_UNDERFINED;
    }
}

MI_RET MI_OS_CondCreate(MI_HANDLE *phCond)
{
    pthread_condattr_t attr;
    pthread_cond_t *pCond = malloc(sizeof(pthread_cond_t));

    if (pCond == NULL)
        return MI_RET_MEMORY_OUT;

    if (pthread_condattr_init(&attr) != 0)
        goto free_cond;
    if (pthread_condattr_setclock(&attr, CLOCK_MONOTONIC) != 0)
        goto destroy_attr;
    if (pthread_cond_init(pCond, &attr) != 0)
        goto destroy_attr;
    if (pthread_condattr_destroy(&attr) != 0)
        goto destroy_cond;

    *phCond = pCond;
    return MI_RET_SUCCESS;

destroy_cond:
    pthread_cond_destroy(pCond);
destroy_attr:
    pthread_condattr_destroy(&attr);
free_cond:
    free(pCond);
    return MI_RET_OVERFLOW;
}

MI_RET MI_OS_CondDestroy(MI_HANDLE hCond)
{
    pthread_cond_t *pCond = hCond;

    if (pCond == NULL)
        return MI_RET_BAD_PARAMETER;
    if (pthread_cond_destroy(pCond) != 0)
        return MI_RET_BAD_PARAMETER;
    free(pCond);
    return MI_RET_SUCCESS;
}

MI_RET MI_OS_CondSignal(MI_HANDLE hCond)
{
    pthread_cond_t *pCond = hCond;
    int err;

    if (pCond == NULL)
        return MI_RET_BAD_PARAMETER;

    err = pthread_cond_signal(pCond);
    switch (err)
    {
    case 0:
        return MI_RET_SUCCESS;
    case EINVAL:
        return MI_RET_BAD_PARAMETER;
    case EDEADLK:
        return MI_RET_NOT_READY;
    default:
        return MI_RET_UNDERFINED;
    }
}

MI_RET MI_OS_CondBroadcast(MI_HANDLE hCond)
{
    pthread_cond_t *pCond = hCond;
    int err;

    if (pCond == NULL)
        return MI_RET_BAD_PARAMETER;

    err = pthread_cond_broadcast(pCond);
    switch (err)
    {
    case 0:
        return MI_RET_SUCCESS;
    case EINVAL:
        return MI_RET_BAD_PARAMETER;
    case EDEADLK:
        return MI_RET_NOT_READY;
    default:
        return MI_RET_UNDERFINED;
    }
}

MI_RET MI_OS_CondWait(MI_HANDLE hCond, MI_HANDLE hMutex)
{
    pthread_cond_t *pCond = hCond;
    pthread_mutex_t *pMutex = hMutex;
    int err;

    if (pCond == NULL || pMutex == NULL)
        return MI_RET_BAD_PARAMETER;

    err = pthread_cond_wait(pCond, pMutex);
    switch (err)
    {
    case 0:
        return MI_RET_SUCCESS;
    case EINVAL:
        return MI_RET_BAD_PARAMETER;
    case EDEADLK:
        return MI_RET_NOT_READY;
    default:
        return MI_RET_UNDERFINED;
    }
}

MI_RET MI_OS_CondTimedwait(MI_HANDLE hCond, MI_HANDLE hMutex, U32 timeout)
{
    pthread_cond_t *pCond = hCond;
    pthread_mutex_t *pMutex = hMutex;
    struct timespec endtime;
    int err;

    if (pCond == NULL || pMutex == NULL)
        return MI_RET_BAD_PARAMETER;

    if (timeout == EVENT_WAIT_FOREVER)
        err = pthread_cond_wait(pCond, pMutex);
    else
    {
        clock_gettime(CLOCK_MONOTONIC, &endtime);
        add_timespecs(&endtime, timeout);
        err = pthread_cond_timedwait(pCond, pMutex, &endtime);
    }
    switch (err)
    {
    case 0:
        return MI_RET_SUCCESS;
    case EINVAL:
        return MI_RET_BAD_PARAMETER;
    case EDEADLK:
        return MI_RET_NOT_READY;
    case ETIMEDOUT:
        return MI_RET_TIMEOUT;
    default:
        return MI_RET_UNDERFINED;
    }
}

U32 MI_OS_GetTime(void)
{
    struct timespec t1;

    clock_gettime(CLOCK_MONOTONIC, &t1);
    return t1.tv_sec * 1000000 + t1.tv_nsec / 1000;
}

MI_RET MI_OS_EventCreate(MI_HANDLE *phEvent)
{
    pthread_condattr_t attr;
    MI_THREAD_EVENT *pEvent = malloc(sizeof(MI_THREAD_EVENT));

    if (pEvent == NULL)
        return MI_RET_MEMORY_OUT;

    if (pthread_condattr_init(&attr) != 0)
        goto free_event;
    if (pthread_condattr_setclock(&attr, CLOCK_MONOTONIC) != 0)
        goto destroy_attr;
    pEvent->bSignaled = FALSE;
    if (pthread_mutex_init(&pEvent->mutex, NULL) != 0)
        goto destroy_attr;
    if (pthread_cond_init(&pEvent->condition, &attr) != 0)
        goto destroy_mutex;
    if (pthread_condattr_destroy(&attr) != 0)
        goto destroy_cond;

    *phEvent = pEvent;
    return MI_RET_SUCCESS;

destroy_cond:
    pthread_cond_destroy(&pEvent->condition);
destroy_mutex:
    pthread_mutex_destroy(&pEvent->mutex);
destroy_attr:
    pthread_condattr_destroy(&attr);
free_event:
    free(pEvent);
    return MI_RET_OVERFLOW;
}

MI_RET MI_OS_EventDestroy(MI_HANDLE hEvent)
{
    MI_THREAD_EVENT *pEvent = hEvent;

    if (pEvent == NULL)
        return MI_RET_BAD_PARAMETER;
    if (pthread_mutex_lock(&pEvent->mutex) != 0)
        return MI_RET_BAD_PARAMETER;
    pthread_cond_destroy(&pEvent->condition);
    pthread_mutex_unlock(&pEvent->mutex);
    pthread_mutex_destroy(&pEvent->mutex);
    free(pEvent);
    return MI_RET_SUCCESS;
}

MI_RET MI_OS_EventReset(MI_HANDLE hEvent)
{
    MI_THREAD_EVENT *pEvent = hEvent;

    if (pEvent == NULL)
        return MI_RET_BAD_PARAMETER;
    if (pthread_mutex_lock(&pEvent->mutex) != 0)
        return MI_RET_BAD_PARAMETER;
    pEvent->bSignaled = FALSE;
    pthread_mutex_unlock(&pEvent->mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_OS_EventSet(MI_HANDLE hEvent)
{
    MI_THREAD_EVENT *pEvent = hEvent;

    if (pEvent == NULL)
        return MI_RET_BAD_PARAMETER;
    if (pthread_mutex_lock(&pEvent->mutex) != 0)
        return MI_RET_BAD_PARAMETER;
    pEvent->bSignaled = TRUE;
    pthread_cond_signal(&pEvent->condition);
    pthread_mutex_unlock(&pEvent->mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_OS_EventWait(MI_HANDLE hEvent, U32 timeout, BOOL *pbTimedOut)
{
    MI_THREAD_EVENT *pEvent = hEvent;
    struct timespec endtime;
    int retcode;

    if (pEvent == NULL)
        return MI_RET_BAD_PARAMETER;
    if (pthread_mutex_lock(&pEvent->mutex) != 0)
        return MI_RET_BAD_PARAMETER;

    if (timeout == 0)
    {
        if (!pEvent->bSignaled)
            *pbTimedOut = TRUE;
    }
    else if (timeout == EVENT_WAIT_FOREVER)
    {
        while (!pEvent->bSignaled)
            pthread_cond_wait(&pEvent->condition, &pEvent->mutex);
    }
    else
    {
        clock_gettime(CLOCK_MONOTONIC, &endtime);
        add_timespecs(&endtime, timeout);
        while (!pEvent->bSignaled)
        {
            retcode = pthread_cond_timedwait(&pEvent->condition, &pEvent->mutex, &endtime);
            if (retcode == ETIMEDOUT && !pEvent->bSignaled)
            {
                *pbTimedOut = TRUE;
                break;
            }
        }
    }
    pthread_mutex_unlock(&pEvent->mutex);
    return MI_RET_SUCCESS;
}

void MI_OS_PrintFunctionStack(void)
{
#ifdef __GLIBC__
    void *buffer[256];
    char **strings;
    int nptrs;
    int j;

    nptrs = backtrace(buffer, 256);
    strings = backtrace_symbols(buffer, nptrs);
    if (strings == NULL)
    {
        perror("backtrace_symbols. \n");
        return;
    }
    for (j = 1; j < nptrs; j++)
        printf("line<%d> %s\n", j, strings[j]);
    free(strings);
#else
    printf("%s: the C library has no backtrace\n", __func__);
#endif
}

MI_RET MI_OS_CreatePipe(int *pipeFd)
{
    if (pipeFd[0] > 0 || pipeFd[1] > 0)
    {
        LOG_WARNING(DBG_MODULE_OS, "[%s %d] pipeFd[0] = %d, pipeFd[1] = %d\n", __func__, __LINE__, pipeFd[0], pipeFd[1]);
        return MI_RET_BAD_PARAMETER;
    }
    if (pipe(pipeFd))
    {
        LOG_ERROR(DBG_MODULE_OS, "[%s %d] pipe error %d\n", __func__, __LINE__, errno);
        return MI_RET_FAIL;
    }
    fcntl(pipeFd[0], F_SETFL, O_NONBLOCK);
    fcntl(pipeFd[1], F_SETFL, O_NONBLOCK);
    return MI_RET_SUCCESS;
}

S32 MI_OS_WritePipe(int *pipeFd, void *buf, int byte)
{
    S32 ret = -1;

    if (pipeFd[1] > 0)
    {
        ret = write(pipeFd[1], buf, byte);
        fsync(pipeFd[1]);
    }
    return ret;
}

S32 MI_OS_ReadPipe(int *pipeFd, void *buf, int byte)
{
    S32 ret = -1;

    if (pipeFd[0] > 0)
        ret = read(pipeFd[0], buf, byte);
    return ret;
}

MI_RET MI_OS_DestroyPipe(int *pipeFd)
{
    if (pipeFd[0] > 0)
    {
        close(pipeFd[0]);
        pipeFd[0] = 0;
    }
    if (pipeFd[1] > 0)
    {
        close(pipeFd[1]);
        pipeFd[1] = 0;
    }
    return MI_RET_SUCCESS;
}

U32 MI_OS_GetMemoryAvailable(void)
{
    U64 memtotal;
    U64 memfree;
    U64 memavailable;
    U64 buffers;
    U64 cached;
    FILE *file;

    file = fopen("/proc/meminfo", "r");
    fscanf(file, "MemTotal: %llu kB MemFree: %llu kB MemAvailable: %llu kB Buffers: %llu kB Cached: %llu kB",
           &memtotal, &memfree, &memavailable, &buffers, &cached);
    fclose(file);
    return memavailable;
}

S32 MI_OS_WriteDev(S8 *devName, void *buf, S32 byte)
{
    S32 writeByte;
    S32 fd;

    fd = open(devName, O_RDWR);
    if (fd <= 0)
    {
        LOG_ERROR(DBG_MODULE_OS, "%s: open %s failed\n", __func__, devName);
        return 0;
    }
    writeByte = write(fd, buf, byte);
    close(fd);
    return writeByte;
}
