#include <pthread.h>
#include <stdlib.h>
#include "jobqueue.h"
#include "thpool.h"
#include "thread_stack.h"

struct thpool {
	pthread_t *threads;
	jobqueue_t *queue;
	unsigned int num_threads;
	int policy;
	pthread_mutex_t update_mutex;
	pthread_cond_t update_cv;
	bool running;
};

static void *thread_do(thpool_t *p)
{
	bool running;
	job_t j;

	for (;;) {
		/* Looked at under the mutex: a job or the end may come just before the wait. */
		pthread_mutex_lock(&p->update_mutex);
		while (p->running && jobqueue_is_empty(p->queue))
			pthread_cond_wait(&p->update_cv, &p->update_mutex);
		running = p->running;
		pthread_mutex_unlock(&p->update_mutex);
		if (!running)
			break;
		if (jobqueue_pop(p->queue, &j))
			j.function(j.args);
	}
	pthread_exit(NULL);
}

thpool_t *thpool_init(unsigned int num_threads, int policy, int priority, char *name)
{
	unsigned int i;
	struct sched_param param = { 0 };
	thpool_t *p = malloc(sizeof(*p));
	int rc;

	if (!p)
		return NULL;
	p->threads = malloc(num_threads * sizeof(pthread_t));
	if (!p->threads)
		return NULL;
	p->queue = jobqueue_init();
	pthread_mutex_init(&p->update_mutex, NULL);
	pthread_cond_init(&p->update_cv, NULL);
	p->num_threads = num_threads;
	p->running = TRUE;

	for (i = 0; i < num_threads; i++) {
		rc = thread_create(&p->threads[i], (void *(*)(void *))thread_do, p);
		if (rc)
			return NULL;
		pthread_setname_np(p->threads[i], name);
		if (policy == SCHED_FIFO || policy == SCHED_RR) {
			param.sched_priority = priority;
			pthread_setschedparam(p->threads[i], policy, &param);
		}
	}
	return p;
}

bool thpool_add_job(thpool_t *p, void *(*function)(void *), void *args)
{
	bool res = jobqueue_push(p->queue, (job_t){ function, args });

	if (res) {
		pthread_mutex_lock(&p->update_mutex);
		pthread_cond_broadcast(&p->update_cv);
		pthread_mutex_unlock(&p->update_mutex);
	}
	return res;
}

unsigned int thpool_size(const thpool_t *p)
{
	return p->num_threads;
}

unsigned int thpool_jobqueue_is_empty(const thpool_t *p)
{
	return jobqueue_is_empty(p->queue);
}

unsigned int thpool_jobqueue_size(const thpool_t *p)
{
	return jobqueue_size(p->queue);
}

void thpool_destroy(thpool_t *p)
{
	unsigned int i;

	pthread_mutex_lock(&p->update_mutex);
	p->running = FALSE;
	pthread_cond_broadcast(&p->update_cv);
	pthread_mutex_unlock(&p->update_mutex);
	/* The threads use the pool until their end. */
	for (i = 0; i < p->num_threads; i++)
		pthread_join(p->threads[i], NULL);
	free(p->threads);
	jobqueue_destroy(p->queue);
	pthread_mutex_destroy(&p->update_mutex);
	pthread_cond_destroy(&p->update_cv);
	free(p);
}
