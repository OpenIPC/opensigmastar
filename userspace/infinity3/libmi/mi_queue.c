#include "mi_common.h"
#include "mi_queue.h"

#define MI_QUEUE_SIZE 8

int mi_queue_init(mi_queue_t *queue)
{
    mi_qelem_t *newelem;
    mi_qelem_t *current;
    int i;

    i = pthread_mutex_init(&queue->mutex, NULL);
    if (i != 0)
        return -1;

    queue->first = malloc(sizeof(mi_qelem_t));
    if (queue->first == NULL)
        return -1;
    memset(queue->first, 0, sizeof(mi_qelem_t));
    current = queue->last = queue->first;
    queue->nelem = 0;

    for (i = 0; i < MI_QUEUE_SIZE; i++)
    {
        newelem = malloc(sizeof(mi_qelem_t));
        if (newelem == NULL)
        {
            while (queue->first != NULL)
            {
                current = queue->first->q_forw;
                free(queue->first);
                queue->first = current;
            }
            return -1;
        }
        memset(newelem, 0, sizeof(mi_qelem_t));
        current->q_forw = newelem;
        current = newelem;
    }
    current->q_forw = queue->first;
    return 0;
}

void mi_queue_deinit(mi_queue_t *queue)
{
    mi_qelem_t *current;
    int i;

    if (queue == NULL)
        return;
    current = queue->first;
    for (i = 0; i < MI_QUEUE_SIZE; i++)
    {
        if (queue->first != NULL)
        {
            current = current->q_forw;
            free(queue->first);
            queue->first = current;
        }
    }
    if (queue->first != NULL)
    {
        free(queue->first);
        queue->first = NULL;
    }
    pthread_mutex_destroy(&queue->mutex);
}

int mi_queue(mi_queue_t *queue, void *data)
{
    if (queue->last->data != NULL)
        return -1;

    pthread_mutex_lock(&queue->mutex);
    queue->last->data = data;
    queue->last = queue->last->q_forw;
    queue->nelem++;
    pthread_mutex_unlock(&queue->mutex);
    return 0;
}

void *mi_dequeue(mi_queue_t *queue)
{
    void *data;

    if (queue->first->data == NULL)
        return NULL;

    pthread_mutex_lock(&queue->mutex);
    data = queue->first->data;
    queue->first->data = NULL;
    queue->first = queue->first->q_forw;
    queue->nelem--;
    pthread_mutex_unlock(&queue->mutex);
    return data;
}

int mi_getquenelem(mi_queue_t *queue)
{
    int nelem;

    pthread_mutex_lock(&queue->mutex);
    nelem = queue->nelem;
    pthread_mutex_unlock(&queue->mutex);
    return nelem;
}
