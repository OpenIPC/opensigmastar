#ifndef __THREAD_STACK_H__
#define __THREAD_STACK_H__

#include <pthread.h>

/* More than the deepest thread of these libraries needs; musl gives a thread only 128 KB. */
#define THREAD_STACK_SIZE (512 * 1024)

/* Attributes with a stack of THREAD_STACK_SIZE, or the program's default when that is larger. */
static inline void thread_attr_init(pthread_attr_t *attr)
{
	size_t size;

	pthread_attr_init(attr);
	if (pthread_attr_getstacksize(attr, &size) != 0 || size < THREAD_STACK_SIZE)
		pthread_attr_setstacksize(attr, THREAD_STACK_SIZE);
}

static inline int thread_create(pthread_t *thread, void *(*start)(void *), void *arg)
{
	pthread_attr_t attr;
	int rc;

	thread_attr_init(&attr);
	rc = pthread_create(thread, &attr, start, arg);
	pthread_attr_destroy(&attr);
	return rc;
}

#endif
