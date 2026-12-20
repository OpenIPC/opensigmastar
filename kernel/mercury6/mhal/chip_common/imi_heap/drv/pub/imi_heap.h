#ifndef _CHIP_COMMON_IMI_HEAP_DRV_PUB_IMI_HEAP_H_
#define _CHIP_COMMON_IMI_HEAP_DRV_PUB_IMI_HEAP_H_

#include "cam_os_wrapper.h"

typedef enum
{
    IMI_HEAP_OK = 0,
    IMI_HEAP_NO_FIT_SZIE = -1,
    IMI_HEAP_REACH_MAX_ALLOCATE_CNT = -2,
    IMI_HEAP_CREATE_NODE_FAIL = -3,
    IMI_HEAP_FREE_INVALID_ADDR = -4,
} ImiHeapRet_e;

ImiHeapRet_e ImiHeapMalloc(u32 nId, u32 nSize, void **ppAddr);

ImiHeapRet_e ImiHeapFree(u32 nId, void *pAddr);

u32 ImiHeapQueryMaxFree(u32 nId);

#endif
