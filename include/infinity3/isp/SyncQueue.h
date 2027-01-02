#ifndef _SYNCQUEUE_H_
#define _SYNCQUEUE_H_

#include "ptasking.h"

typedef void *_ElemType_;
typedef struct
{
    _ElemType_ *m_elems;
    int m_queue_size;
    int m_write_id;
    int m_read_id;
    int m_item_count;
    int m_waiters;
    MutexData m_mutex;
    SyncEvent m_event;
} SyncQueue;

void SyncQueueInit(SyncQueue *sq, int nElems);
void SyncQueueRelease(SyncQueue *sq);
_ElemType_ *SyncQueueGetElmForWrite(SyncQueue *sq);
void SyncQueueWriteDone(SyncQueue *sq);
_ElemType_ *SyncQueueGetElmForRead(SyncQueue *sq);
void SyncQueueReadDone(SyncQueue *sq);
int SyncQueueGetItemCount(SyncQueue *sq);

#endif
