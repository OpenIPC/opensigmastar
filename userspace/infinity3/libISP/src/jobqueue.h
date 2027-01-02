#ifndef _JOBQUEUE_H_
#define _JOBQUEUE_H_

#include "MsTypes.h"

typedef struct
{
    void *(*function)(void *);
    void *args;
} job_t;

typedef struct jobqueue jobqueue_t;

jobqueue_t *jobqueue_init(void);
bool jobqueue_push(jobqueue_t *q, job_t j);
bool jobqueue_is_empty(const jobqueue_t *q);
job_t *jobqueue_top(jobqueue_t *q);
bool jobqueue_pop(jobqueue_t *q, job_t *j);
unsigned int jobqueue_size(const jobqueue_t *q);
void jobqueue_destroy(jobqueue_t *q);

#endif
