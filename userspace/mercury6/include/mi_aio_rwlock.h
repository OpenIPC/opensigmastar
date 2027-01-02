/*
 * Reader/writer lock for libmi_ai and libmi_ao in which a writer gets its turn.
 *
 * CamOsRwsem_t is a pthread_rwlock_t here. With glibc and with musl new readers
 * pass a writer that waits, so two threads whose calls overlap keep it out for
 * ever. The gate stops that: a writer holds it while it waits, and new readers
 * queue behind it. A reader holds it only until it has the lock.
 *
 * As with the kernel's rwsem, a thread must not take a lock for reading twice.
 */
#ifndef MI_AIO_RWLOCK_H
#define MI_AIO_RWLOCK_H

/* needs cam_os_wrapper.h before it */

typedef struct _MI_AIO_RwLock_s
{
    CamOsMutex_t stGate;
    CamOsRwsem_t stRwSem;
} _MI_AIO_RwLock_t;

static inline void _MI_AIO_RwLockInit(_MI_AIO_RwLock_t *pstLock)
{
    CamOsMutexInit(&pstLock->stGate);
    CamOsRwsemInit(&pstLock->stRwSem);
}

static inline void _MI_AIO_ReadLock(_MI_AIO_RwLock_t *pstLock)
{
    CamOsMutexLock(&pstLock->stGate);
    CamOsRwsemDownRead(&pstLock->stRwSem);
    CamOsMutexUnlock(&pstLock->stGate);
}

static inline void _MI_AIO_ReadUnlock(_MI_AIO_RwLock_t *pstLock)
{
    CamOsRwsemUpRead(&pstLock->stRwSem);
}

static inline void _MI_AIO_WriteLock(_MI_AIO_RwLock_t *pstLock)
{
    CamOsMutexLock(&pstLock->stGate);
    CamOsRwsemDownWrite(&pstLock->stRwSem);
    CamOsMutexUnlock(&pstLock->stGate);
}

static inline void _MI_AIO_WriteUnlock(_MI_AIO_RwLock_t *pstLock)
{
    CamOsRwsemUpWrite(&pstLock->stRwSem);
}

#endif
