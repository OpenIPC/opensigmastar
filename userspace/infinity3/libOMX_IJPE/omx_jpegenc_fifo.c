#include <stdlib.h>
#include <string.h>
#include "omx_comp_debug_levels.h"
#include "omx_jpegenc_fifo.h"

OMX_BOOL omx_jpegenc_fifo_IsEnabled(JPEGENC_FIFO *pFifo)
{
    return pFifo->bEnable;
}

static inline void omx_jpegenc_fifo_EenterCritical(JPEGENC_FIFO *pFifo)
{
    pthread_mutex_lock(&pFifo->Mutex);
}

static inline void omx_jpegenc_fifo_LeaveCritical(JPEGENC_FIFO *pFifo)
{
    pthread_mutex_unlock(&pFifo->Mutex);
}

static void omx_jpegenc_fifo_ReleaseAllFifoData(JPEGENC_FIFO *pFifo)
{
    JPEGENC_FIFO_DATA *pNext;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s: for fifo %p\n", __func__, pFifo);

    while (pFifo->pData != NULL)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s: data %p->%p\n", __func__, pFifo, pFifo->pData);
        pNext = pFifo->pData->pNext;
        free(pFifo->pData);
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d free: %p\n", __func__, __LINE__, pFifo->pData);
        pFifo->pData = pNext;
    }

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "out %s: for fifo %p\n", __func__, pFifo);
}

OMX_BOOL omx_jpegenc_fifo_Init(JPEGENC_FIFO *pFifo, unsigned long nDataSize)
{
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s: for fifo %p\n", __func__, pFifo);

    memset(pFifo, 0, sizeof(JPEGENC_FIFO));

    if (pthread_mutex_init(&pFifo->Mutex, NULL) != 0)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s: Can't init mutex\n", __func__);
        return OMX_FALSE;
    }
    if (sem_init(&pFifo->Sem, 0, 0) != 0)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s: Can't init semaphore\n", __func__);
        pthread_mutex_destroy(&pFifo->Mutex);
        return OMX_FALSE;
    }
    pFifo->nDataSize = nDataSize;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s: for fifo %p\n", __func__, pFifo);
    return OMX_TRUE;
}

void omx_jpegenc_fifo_Destroy(JPEGENC_FIFO *pFifo)
{
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s: for fifo %p\n", __func__, pFifo);

    if (pFifo->bEnable)
    {
        omx_jpegenc_fifo_Enable(pFifo, OMX_FALSE);
    }
    pthread_mutex_destroy(&pFifo->Mutex);
    sem_destroy(&pFifo->Sem);
    omx_jpegenc_fifo_ReleaseAllFifoData(pFifo);
    memset(pFifo, 0, sizeof(JPEGENC_FIFO));

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s: for fifo %p\n", __func__, pFifo);
}

OMX_BOOL omx_jpegenc_fifo_Enable(JPEGENC_FIFO *pFifo, OMX_BOOL bEnable)
{
    int value = 0;
    OMX_BOOL ret = OMX_TRUE;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s: %s fifo %p\n", __func__, bEnable ? "enable" : "disable", pFifo);

    if (pFifo->bEnable == bEnable)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s: does not change state\n", __func__);
        return OMX_TRUE;
    }

    omx_jpegenc_fifo_EenterCritical(pFifo);
    pFifo->bEnable = bEnable;

    if (!bEnable)
    {
        /* wake a reader, then drain the semaphore */
        while (value == 0)
        {
            if (sem_post(&pFifo->Sem) != 0)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s: can't post semaphore\n", __func__);
                ret = OMX_FALSE;
                goto EXIT;
            }
            if (sem_getvalue(&pFifo->Sem, &value) != 0)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s: can't get semaphore value\n", __func__);
                ret = OMX_FALSE;
                goto EXIT;
            }
        }
        while (sem_trywait(&pFifo->Sem) == 0)
            ;
        omx_jpegenc_fifo_ReleaseAllFifoData(pFifo);
    }

EXIT:
    omx_jpegenc_fifo_LeaveCritical(pFifo);
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s: for fifo %p\n", __func__, pFifo);
    return ret;
}

OMX_BOOL omx_jpegenc_fifo_AddData(JPEGENC_FIFO *pFifo, void *pData)
{
    JPEGENC_FIFO_DATA *pFifoData;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s: for fifo %p\n", __func__, pFifo);

    if (!omx_jpegenc_fifo_IsEnabled(pFifo))
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s: Fifo is not enabled\n", __func__);
        return OMX_FALSE;
    }

    pFifoData = malloc(pFifo->nDataSize + sizeof(JPEGENC_FIFO_DATA));
    if (pFifoData == NULL)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s: can't allocate buffer\n", __func__);
        return OMX_FALSE;
    }
    DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d malloc: %p, size=%u\n", __func__, __LINE__, pFifoData, pFifo->nDataSize + sizeof(JPEGENC_FIFO_DATA));

    pFifoData->pNext = NULL;
    pFifoData->pData = pFifoData + 1;
    memcpy(pFifoData->pData, pData, pFifo->nDataSize);

    omx_jpegenc_fifo_EenterCritical(pFifo);
    if (pFifo->pData == NULL)
    {
        pFifo->pData = pFifoData;
    }
    else
    {
        JPEGENC_FIFO_DATA *pNext = pFifo->pData;

        while (pNext->pNext != NULL)
        {
            pNext = pNext->pNext;
        }
        pNext->pNext = pFifoData;
    }
    sem_post(&pFifo->Sem);
    omx_jpegenc_fifo_LeaveCritical(pFifo);

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s: for fifo %p\n", __func__, pFifo);
    return OMX_TRUE;
}

OMX_BOOL omx_jpegenc_fifo_GetData(JPEGENC_FIFO *pFifo, void *pData)
{
    OMX_BOOL ret = OMX_FALSE;
    JPEGENC_FIFO_DATA *pFifoData;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s: for fifo %p\n", __func__, pFifo);

    if (!omx_jpegenc_fifo_IsEnabled(pFifo))
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Out %s: Fifo is not enabled\n", __func__);
        return OMX_FALSE;
    }

    if (pFifo->pData == NULL)
    {
        if (sem_wait(&pFifo->Sem) != 0)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s: can't post semaphore\n", __func__);
            return OMX_FALSE;
        }
    }

    omx_jpegenc_fifo_EenterCritical(pFifo);
    pFifoData = pFifo->pData;
    if (pFifoData)
    {
        pFifo->pData = pFifoData->pNext;
        memcpy(pData, pFifoData->pData, pFifo->nDataSize);
        free(pFifoData);
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d free: %p\n", __func__, __LINE__, pFifoData);
        ret = OMX_TRUE;
    }
    omx_jpegenc_fifo_LeaveCritical(pFifo);

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s: for fifo %p\n", __func__, pFifo);
    return ret;
}
