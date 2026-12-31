#ifndef _IMI_HEAP_H_
#define _IMI_HEAP_H_


typedef enum
{
    IMI_HEAP_OK = 0,
    IMI_HEAP_NO_FIT_SZIE = -1,
    IMI_HEAP_REACH_MAX_ALLOCATE_CNT = -2,
    IMI_HEAP_CREATE_NODE_FAIL = -3,
    IMI_HEAP_FREE_INVALID_ADDR = -4,
} ImiHeapRet_e;

ImiHeapRet_e ImiHeapMalloc(unsigned int u32HeapId, unsigned int u32Size, void **ppAddr);

ImiHeapRet_e ImiHeapFree(unsigned int u32HeapId, void *pAddr);

unsigned int ImiHeapQueryMaxFree(unsigned int u32HeapId);

#endif
