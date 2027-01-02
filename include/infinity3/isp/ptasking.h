#ifndef _PTASKING_H_
#define _PTASKING_H_

#include <pthread.h>
#include "MsTypes.h"

struct MutexData_
{
    pthread_mutex_t Mtx;
};

typedef struct MutexData_ MutexData;
typedef struct MutexData_ *PMutexData;
int MutexInit(PMutexData mutex_data);
void MutexDestroy(PMutexData mutex_data);
BOOL MutexAcquire(PMutexData mutex_data);
void MutexRelease(PMutexData mutex_data);
struct SyncEvent_
{
    MutexData internal_mutex;
    pthread_cond_t cond;
};

typedef struct SyncEvent_ *PSyncEvent;
typedef struct SyncEvent_ SyncEvent;
int SyncEventInit(PSyncEvent event_data);
void SyncEventTrigger(PSyncEvent event_data);
BOOL SyncEventWait(PSyncEvent event_data, int milliseconds);
BOOL SyncEventMutexWait(PSyncEvent event_data, PMutexData mutex_data, int milliseconds);
void SyncEventDestroy(PSyncEvent event_data);
typedef void (*PTHREAD_ROUTINE)(void *, void *);
struct ThreadData_
{
    pthread_t thread_id;
    BOOL Shutdown;
    BOOL Running;
    BOOL Detached;
    int StackSize;
    PTHREAD_ROUTINE fpProc;
    void *private_data;
};

typedef struct ThreadData_ *PThreadData;
PThreadData ThreadCreate(PTHREAD_ROUTINE, void *, BOOL);
void ThreadStop(PThreadData);
void ThreadDestroy(PThreadData);
void Sleep(unsigned int milliseconds);

#endif
