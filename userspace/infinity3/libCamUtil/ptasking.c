#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include "isp_sys_api.h"
#include "ptasking.h"
#include "thread_stack.h"

int MutexInit(PMutexData mutex_data)
{
	pthread_mutexattr_t attr;

	if (pthread_mutexattr_init(&attr) != 0) {
		printf("pthread_mutexattr_init() failed\r\n");
		return -1;
	}
	pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_init(&mutex_data->Mtx, &attr);
	pthread_mutexattr_destroy(&attr);
	return 0;
}

void MutexDestroy(PMutexData mutex_data)
{
	pthread_mutex_destroy(&mutex_data->Mtx);
}

BOOL MutexAcquire(PMutexData mutex_data)
{
	if (pthread_mutex_lock(&mutex_data->Mtx) != 0)
		printf("pthread_mutex_lock() failed (%s)\r\n", strerror(errno));
	return TRUE;
}

void MutexRelease(PMutexData mutex_data)
{
	pthread_mutex_unlock(&mutex_data->Mtx);
}

int SyncEventInit(PSyncEvent event_data)
{
	if (pthread_cond_init(&event_data->cond, NULL) != 0)
		return -1;
	return MutexInit(&event_data->internal_mutex);
}

void SyncEventDestroy(PSyncEvent event_data)
{
	MutexDestroy(&event_data->internal_mutex);
	pthread_cond_destroy(&event_data->cond);
}

static struct timespec makeTimespec(int milliseconds)
{
	struct timeval tv;
	struct timespec ts;

	gettimeofday(&tv, NULL);
	ts.tv_sec = tv.tv_sec + milliseconds / 1000;
	ts.tv_nsec = tv.tv_usec * 1000 + milliseconds % 1000 * 1000000;
	if (ts.tv_nsec >= 1000000000) {
		ts.tv_sec++;
		ts.tv_nsec -= 1000000000;
	}
	return ts;
}

BOOL SyncEventMutexWait(PSyncEvent event_data, PMutexData mutex_data, int milliseconds)
{
	struct timespec ts;
	int rc;

	if (milliseconds < 0) {
		rc = pthread_cond_wait(&event_data->cond, &mutex_data->Mtx);
	} else {
		do {
			ts = makeTimespec(milliseconds);
			rc = pthread_cond_timedwait(&event_data->cond, &mutex_data->Mtx, &ts);
		} while (rc == EINTR);
	}
	if (rc == ETIMEDOUT)
		return FALSE;
	if (rc == 0)
		return TRUE;
	return -1;
}

BOOL SyncEventWait(PSyncEvent event_data, int milliseconds)
{
	BOOL ret;

	MutexAcquire(&event_data->internal_mutex);
	ret = SyncEventMutexWait(event_data, &event_data->internal_mutex, milliseconds);
	MutexRelease(&event_data->internal_mutex);
	return ret;
}

void SyncEventTrigger(PSyncEvent event_data)
{
	MutexAcquire(&event_data->internal_mutex);
	pthread_cond_signal(&event_data->cond);
	MutexRelease(&event_data->internal_mutex);
}

void Sleep(unsigned int milliseconds)
{
	struct timespec ts;

	ts.tv_sec = milliseconds / 1000;
	ts.tv_nsec = milliseconds % 1000 * 1000000;
	nanosleep(&ts, NULL);
}

static void *thread_start_routine(void *data)
{
	PThreadData th = data;

	if (th->Detached) {
		pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
		pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
	}
	th->Running = TRUE;
	th->fpProc(th, th->private_data);
	th->Running = FALSE;
	pthread_exit(data);
}

PThreadData ThreadCreate(PTHREAD_ROUTINE proc, void *private_data, BOOL detached)
{
	PThreadData thread_data = IspSysMalloc(sizeof(*thread_data));
	pthread_attr_t attr;

	memset(thread_data, 0, sizeof(*thread_data));
	thread_data->fpProc = proc;
	thread_data->private_data = private_data;
	thread_data->Running = TRUE;
	thread_data->Detached = detached;
	thread_attr_init(&attr);
	if (pthread_create(&thread_data->thread_id, &attr, thread_start_routine, thread_data) != 0) {
		printf("pthread_create() failed: %s\r\n", strerror(errno));
		IspSysFree(thread_data);
		return NULL;
	}
	pthread_attr_destroy(&attr);
	if (thread_data->Detached)
		pthread_detach(thread_data->thread_id);
	return thread_data;
}

void ThreadStop(PThreadData thread_data)
{
	if (!thread_data)
		return;
	thread_data->Shutdown = TRUE;
	if (thread_data->Running && thread_data->Detached)
		pthread_cancel(thread_data->thread_id);
	if (!thread_data->Detached)
		pthread_join(thread_data->thread_id, NULL);
	thread_data->Running = FALSE;
}

void ThreadDestroy(PThreadData thread_data)
{
	if (thread_data && thread_data->Running) {
		ThreadStop(thread_data);
		IspSysFree(thread_data);
	}
}
