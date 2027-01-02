#ifndef _MI_QUEUE_H_
#define _MI_QUEUE_H_

#include <pthread.h>

typedef struct mi_qelem_t mi_qelem_t;

struct mi_qelem_t
{
    mi_qelem_t *q_forw;
    void *data;
};

typedef struct mi_queue_t
{
    mi_qelem_t *first;
    mi_qelem_t *last;
    int nelem;
    pthread_mutex_t mutex;
} mi_queue_t;

int mi_queue_init(mi_queue_t *queue);
void mi_queue_deinit(mi_queue_t *queue);
int mi_queue(mi_queue_t *queue, void *data);
void *mi_dequeue(mi_queue_t *queue);
int mi_getquenelem(mi_queue_t *queue);

#endif
