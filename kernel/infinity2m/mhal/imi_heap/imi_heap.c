#include "cam_os_wrapper.h"
#include "imi_heap.h"

#define IMI_HEAP_NUM         1
#define IMI_HEAP_MAX_BLK_NUM 16
#define IMI_HEAP_SIZE        0x10000

typedef struct
{
    struct CamOsListHead_t stNode;
    void *pAddr;
    u32 nSize;
    u32 nUsed;
} ImiHeapBlk_t;

static void ImiHeapInit(u32 nId);
static inline void ImiHeapDefragFreeList(u32 nId);
ImiHeapRet_e ImiHeapMalloc(u32 nId, u32 nSize, void **ppAddr);
ImiHeapRet_e ImiHeapFree(u32 nId, void *pAddr);
u32 ImiHeapQueryMaxFree(u32 nId);

ImiHeapBlk_t gImiBlkBank[IMI_HEAP_NUM][IMI_HEAP_MAX_BLK_NUM + 1];

struct CamOsListHead_t gImiBlkBanklist[IMI_HEAP_NUM];
struct CamOsListHead_t gImiUsageList[IMI_HEAP_NUM];

int gImiInited[IMI_HEAP_NUM];

CamOsMutex_t gImiHeapMutex;

static void ImiHeapInit(u32 nId)
{
    ImiHeapBlk_t *stBlk;
    u32 i;

    CAM_OS_INIT_LIST_HEAD(&gImiBlkBanklist[nId]);
    CAM_OS_INIT_LIST_HEAD(&gImiUsageList[nId]);

    stBlk = &gImiBlkBank[nId][IMI_HEAP_MAX_BLK_NUM];
    stBlk->pAddr = NULL;
    stBlk->nSize = IMI_HEAP_SIZE;
    stBlk->nUsed = 0;
    CAM_OS_LIST_ADD(&stBlk->stNode, &gImiUsageList[nId]);

    for (i = 0; i < IMI_HEAP_MAX_BLK_NUM; i++)
    {
        stBlk = &gImiBlkBank[nId][i];
        stBlk->pAddr = NULL;
        stBlk->nSize = 0;
        stBlk->nUsed = 0;
        CAM_OS_LIST_ADD(&stBlk->stNode, &gImiBlkBanklist[nId]);
    }
}

static inline void ImiHeapDefragFreeList(u32 nId)
{
    ImiHeapBlk_t *stBlk;
    ImiHeapBlk_t *stTmp;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(stBlk, stTmp, &gImiUsageList[nId], stNode)
    {
        if (stBlk->stNode.pNext != &gImiUsageList[nId] && !stBlk->nUsed
            && !CAM_OS_LIST_NEXT_ENTRY(stBlk, stNode)->nUsed)
        {
            CAM_OS_LIST_NEXT_ENTRY(stBlk, stNode)->pAddr = stBlk->pAddr;
            CAM_OS_LIST_NEXT_ENTRY(stBlk, stNode)->nSize += stBlk->nSize;

            CAM_OS_LIST_DEL(&stBlk->stNode);

            stBlk->pAddr = NULL;
            stBlk->nSize = 0;
            stBlk->nUsed = 0;
            CAM_OS_LIST_ADD(&stBlk->stNode, &gImiBlkBanklist[nId]);
        }
    }
}

ImiHeapRet_e ImiHeapMalloc(u32 nId, u32 nSize, void **ppAddr)
{
    void *ptr = NULL;
    ImiHeapBlk_t *stBlk;
    ImiHeapBlk_t *stNewBlk;
    ImiHeapBlk_t *stTmp;
    s32 nRet = IMI_HEAP_NO_FIT_SZIE;
    u32 nFoundFreeBlk = 0;
    u32 nFoundIdleNode = 0;

    CamOsMutexLock(&gImiHeapMutex);

    if (!gImiInited[nId])
    {
        ImiHeapInit(nId);
        gImiInited[nId] = 1;
    }

    if (nSize)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(stBlk, &gImiUsageList[nId], stNode)
        {
            if (!stBlk->nUsed && stBlk->nSize >= nSize)
            {
                nFoundFreeBlk = 1;
                break;
            }
        }

        if (nFoundFreeBlk)
        {
            ptr = stBlk->pAddr;
            nRet = IMI_HEAP_OK;

            if (stBlk->nSize == nSize)
            {
                stBlk->nUsed = 1;
            }
            else
            {
                CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(stNewBlk, stTmp, &gImiBlkBanklist[nId], stNode)
                {
                    nFoundIdleNode = 1;
                    CAM_OS_LIST_DEL(&stNewBlk->stNode);
                    break;
                }

                if (!nFoundIdleNode)
                {
                    CamOsPrintf("IMI Heap: Reach Max Allocate Block Limit\n");
                    CamOsMutexUnlock(&gImiHeapMutex);
                    return IMI_HEAP_REACH_MAX_ALLOCATE_CNT;
                }

                stNewBlk->pAddr = (u8 *)ptr + nSize;
                stNewBlk->nSize = stBlk->nSize - nSize;
                stNewBlk->nUsed = 0;
                stBlk->nSize = nSize;
                stBlk->nUsed = 1;
                CAM_OS_LIST_ADD(&stNewBlk->stNode, &stBlk->stNode);
            }
        }
    }

    *ppAddr = ptr;

    CamOsMutexUnlock(&gImiHeapMutex);

    return nRet;
}

ImiHeapRet_e ImiHeapFree(u32 nId, void *pAddr)
{
    ImiHeapBlk_t *stBlk;
    s32 nRet = IMI_HEAP_FREE_INVALID_ADDR;

    CamOsMutexLock(&gImiHeapMutex);

    if (!gImiInited[nId])
    {
        ImiHeapInit(nId);
        gImiInited[nId] = 1;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(stBlk, &gImiUsageList[nId], stNode)
    {
        if (stBlk->pAddr == pAddr && stBlk->nUsed)
        {
            stBlk->nUsed = 0;
            nRet = IMI_HEAP_OK;
        }
    }

    ImiHeapDefragFreeList(nId);

    CamOsMutexUnlock(&gImiHeapMutex);

    return nRet;
}

u32 ImiHeapQueryMaxFree(u32 nId)
{
    ImiHeapBlk_t *stBlk;
    u32 nMaxFree = 0;

    CamOsMutexLock(&gImiHeapMutex);

    if (!gImiInited[nId])
    {
        ImiHeapInit(nId);
        gImiInited[nId] = 1;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(stBlk, &gImiUsageList[nId], stNode)
    {
        if (!stBlk->nUsed && stBlk->nSize > nMaxFree)
        {
            nMaxFree = stBlk->nSize;
        }
    }

    CamOsMutexUnlock(&gImiHeapMutex);

    return nMaxFree;
}
