#include <assert.h>
#include <pthread.h>
#include <stdlib.h>
#include "jobqueue.h"

typedef struct entry {
	job_t job;
	void *next;
} entry_t;

struct jobqueue {
	entry_t *head;
	entry_t *tail;
	unsigned int size;
	pthread_mutex_t lock;
};

jobqueue_t *jobqueue_init(void)
{
	jobqueue_t *q = malloc(sizeof(*q));

	if (!q)
		return NULL;
	q->head = NULL;
	q->tail = NULL;
	q->size = 0;
	pthread_mutex_init(&q->lock, NULL);
	return q;
}

bool jobqueue_push(jobqueue_t *q, job_t j)
{
	entry_t *e = malloc(sizeof(*e));

	if (!e)
		return FALSE;
	e->job = j;
	e->next = NULL;

	pthread_mutex_lock(&q->lock);
	if (!q->head) {
		q->head = e;
		q->tail = e;
	} else {
		q->tail->next = e;
		q->tail = e;
	}
	q->size++;
	pthread_mutex_unlock(&q->lock);
	return TRUE;
}

bool jobqueue_is_empty(const jobqueue_t *q)
{
	pthread_mutex_t *lock = (pthread_mutex_t *)&q->lock;
	bool empty;

	pthread_mutex_lock(lock);
	empty = q->head == NULL;
	pthread_mutex_unlock(lock);
	return empty;
}

job_t *jobqueue_top(jobqueue_t *q)
{
	job_t *top;

	pthread_mutex_lock(&q->lock);
	assert(q->head != 0);
	top = &q->head->job;
	pthread_mutex_unlock(&q->lock);
	return top;
}

bool jobqueue_pop(jobqueue_t *q, job_t *j)
{
	entry_t *top;

	pthread_mutex_lock(&q->lock);
	top = q->head;
	if (!top) {
		pthread_mutex_unlock(&q->lock);
		return FALSE;
	}
	if (j)
		*j = top->job;
	if (q->head == q->tail) {
		q->head = NULL;
		q->tail = NULL;
	} else {
		q->head = top->next;
	}
	q->size--;
	pthread_mutex_unlock(&q->lock);
	free(top);
	return TRUE;
}

unsigned int jobqueue_size(const jobqueue_t *q)
{
	return q->size;
}

void jobqueue_destroy(jobqueue_t *q)
{
	entry_t *cur, *next;

	pthread_mutex_lock(&q->lock);
	cur = q->head;
	while (cur) {
		next = cur->next;
		free(cur);
		cur = next;
	}
	pthread_mutex_unlock(&q->lock);
	pthread_mutex_destroy(&q->lock);
	free(q);
}
