#ifndef _OMX_JPEGENC_FIFO_H_
#define _OMX_JPEGENC_FIFO_H_

#include <stdbool.h>
#include <stddef.h>
#include <semaphore.h>
#include <pthread.h>
#include "OMX_Types.h"

struct _JPEGENC_FIFO_DATA
{
    void *pData;
    struct _JPEGENC_FIFO_DATA *pNext;
};

typedef struct _JPEGENC_FIFO_DATA JPEGENC_FIFO_DATA;

struct JPEGENC_FIFO
{
    bool bEnable;
    size_t nDataSize;
    pthread_mutex_t Mutex;
    sem_t Sem;
    JPEGENC_FIFO_DATA *pData;
};

typedef struct JPEGENC_FIFO JPEGENC_FIFO;

OMX_BOOL omx_jpegenc_fifo_Init(JPEGENC_FIFO *pFifo, unsigned long nDataSize);
void omx_jpegenc_fifo_Destroy(JPEGENC_FIFO *pFifo);
OMX_BOOL omx_jpegenc_fifo_Enable(JPEGENC_FIFO *pFifo, OMX_BOOL bEnable);
OMX_BOOL omx_jpegenc_fifo_AddData(JPEGENC_FIFO *pFifo, void *pData);
OMX_BOOL omx_jpegenc_fifo_GetData(JPEGENC_FIFO *pFifo, void *pData);
OMX_BOOL omx_jpegenc_fifo_IsEnabled(JPEGENC_FIFO *pFifo);

#endif
