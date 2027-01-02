#include <unistd.h>
#include "SyncQueue.h"
#include "isp_sys_api.h"

#define WAIT_MS 1500

static void SyncQueueWakeWait(SyncQueue *sq)
{
	SyncEventTrigger(&sq->m_event);
}

static int SyncQueueNextIndex(SyncQueue *sq, int cur_index)
{
	if (cur_index >= sq->m_queue_size - 1)
		return 0;
	return cur_index + 1;
}

void SyncQueueInit(SyncQueue *sq, int nElems)
{
	sq->m_queue_size = nElems;
	sq->m_write_id = 0;
	sq->m_read_id = 0;
	sq->m_item_count = 0;
	sq->m_waiters = 0;
	sq->m_elems = IspSysMalloc(nElems * sizeof(_ElemType_));
	MutexInit(&sq->m_mutex);
	SyncEventInit(&sq->m_event);
}

void SyncQueueRelease(SyncQueue *sq)
{
	SyncQueueWakeWait(sq);
	MutexAcquire(&sq->m_mutex);
	while (sq->m_waiters) {
		SyncQueueWakeWait(sq);
		MutexRelease(&sq->m_mutex);
		usleep(500);
		MutexAcquire(&sq->m_mutex);
	}
	MutexRelease(&sq->m_mutex);
	MutexDestroy(&sq->m_mutex);
	SyncEventDestroy(&sq->m_event);
	IspSysFree(sq->m_elems);
	sq->m_elems = NULL;
}

_ElemType_ *SyncQueueGetElmForWrite(SyncQueue *sq)
{
	_ElemType_ *ret_elm;
	BOOL ret;

	MutexAcquire(&sq->m_mutex);
	if (sq->m_item_count == sq->m_queue_size) {
		sq->m_waiters++;
		ret = SyncEventMutexWait(&sq->m_event, &sq->m_mutex, WAIT_MS);
		sq->m_waiters--;
		if (ret == FALSE || sq->m_item_count >= sq->m_queue_size) {
			MutexRelease(&sq->m_mutex);
			return NULL;
		}
	}
	ret_elm = &sq->m_elems[sq->m_write_id];
	MutexRelease(&sq->m_mutex);
	return ret_elm;
}

void SyncQueueWriteDone(SyncQueue *sq)
{
	MutexAcquire(&sq->m_mutex);
	sq->m_write_id = SyncQueueNextIndex(sq, sq->m_write_id);
	if (sq->m_item_count > 0)
		SyncEventTrigger(&sq->m_event);
	sq->m_item_count++;
	MutexRelease(&sq->m_mutex);
}

_ElemType_ *SyncQueueGetElmForRead(SyncQueue *sq)
{
	_ElemType_ *ret_elm;
	BOOL ret;

	MutexAcquire(&sq->m_mutex);
	if (sq->m_item_count == 0) {
		sq->m_waiters++;
		ret = SyncEventMutexWait(&sq->m_event, &sq->m_mutex, WAIT_MS);
		sq->m_waiters--;
		if (ret == FALSE || sq->m_item_count == 0) {
			MutexRelease(&sq->m_mutex);
			return NULL;
		}
	}
	ret_elm = &sq->m_elems[sq->m_read_id];
	MutexRelease(&sq->m_mutex);
	return ret_elm;
}

void SyncQueueReadDone(SyncQueue *sq)
{
	MutexAcquire(&sq->m_mutex);
	sq->m_read_id = SyncQueueNextIndex(sq, sq->m_read_id);
	if (sq->m_item_count == sq->m_queue_size)
		SyncEventMutexWait(&sq->m_event, &sq->m_mutex, WAIT_MS);
	sq->m_item_count--;
	MutexRelease(&sq->m_mutex);
}

int SyncQueueGetItemCount(SyncQueue *sq)
{
	int item_count;

	MutexAcquire(&sq->m_mutex);
	item_count = sq->m_item_count;
	MutexRelease(&sq->m_mutex);
	return item_count;
}
