#ifndef _MHAL_CHIP_COMMON_IMI_HEAP_DRV_PUB_IMI_HEAP_H_
#define _MHAL_CHIP_COMMON_IMI_HEAP_DRV_PUB_IMI_HEAP_H_


typedef enum
{
    IMI_HEAP_OK = 0,
    IMI_HEAP_NO_FIT_SZIE = -1,
    IMI_HEAP_REACH_MAX_ALLOCATE_CNT = -2,
    IMI_HEAP_CREATE_NODE_FAIL = -3,
    IMI_HEAP_FREE_INVALID_ADDR = -4,
} ImiHeapRet_e;

ImiHeapRet_e ImiHeapMalloc(unsigned int nId, unsigned int nSize, void **ppAddr);

ImiHeapRet_e ImiHeapFree(unsigned int nId, void *pAddr);

#endif
