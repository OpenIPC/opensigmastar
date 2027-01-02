#ifndef _THPOOL_H_
#define _THPOOL_H_

#include "MsTypes.h"

typedef struct thpool thpool_t;
thpool_t *thpool_init(unsigned int num_threads, int policy, int priority, char *name);
bool thpool_add_job(thpool_t *p, void *(*function)(void *), void *args);
void thpool_destroy(thpool_t *p);

#endif
