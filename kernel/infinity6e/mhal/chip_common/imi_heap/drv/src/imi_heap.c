#include "cam_os_wrapper.h"
#include "../pub/imi_heap.h"

#define IMI_HEAP_NUM         1
#define IMI_HEAP_MAX_BLK_NUM 16
#define IMI_HEAP_SIZE        0x20000

typedef struct
{
    struct CamOsListHead_t stNode;
    void *pAddr;
    u32 nSize;
    u32 nUsed;
} ImiHeapBlk_t;

static void ImiHeapInit(u32 nId);
static void ImiHeapDefragFreeList(u32 nId);
ImiHeapRet_e ImiHeapMalloc(u32 nId, u32 nSize, void **ppAddr);
ImiHeapRet_e ImiHeapFree(u32 nId, void *pAddr);
u32 ImiHeapQueryMaxFree(u32 nId);

ImiHeapBlk_t gImiBlkBank[1][17];

struct CamOsListHead_t gImiBlkBanklist[1];
struct CamOsListHead_t gImiUsageList[1];

s32 gImiInited[1];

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

static void ImiHeapDefragFreeList(u32 nId)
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
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    struct CamOsListHead_t *pCVar3;
    struct CamOsListHead_t *pCVar4;
    struct CamOsListHead_t *pCVar5;
    ImiHeapRet_e IVar6;

    CamOsMutexLock(&gImiHeapMutex);
    if (gImiInited[nId] == 0)
    {
        ImiHeapInit(nId);
        gImiInited[nId] = 1;
    }
    if (nSize == 0)
    {
        IVar6 = IMI_HEAP_NO_FIT_SZIE;
        pCVar2 = NULL;
    }
    else
    {
        for (pCVar4 = gImiUsageList[nId].pNext; pCVar4 != gImiUsageList + nId; pCVar4 = pCVar4->pNext)
        {
            if ((pCVar4[2].pNext == NULL) && (nSize <= pCVar4[1].pPrev))
            {
                pCVar2 = pCVar4[1].pNext;
                IVar6 = IMI_HEAP_OK;
                if (pCVar4[1].pPrev == (struct CamOsListHead_t *)nSize)
                {
                    pCVar4[2].pNext = (struct CamOsListHead_t *)0x1;
                }
                else
                {
                    pCVar5 = gImiBlkBanklist[nId].pNext;
                    if (pCVar5 == gImiBlkBanklist + nId)
                    {
                        CamOsPrintf("IMI Heap: Reach Max Allocate Block Limit\n");
                        CamOsMutexUnlock(&gImiHeapMutex);
                        return IMI_HEAP_REACH_MAX_ALLOCATE_CNT;
                    }
                    pCVar1 = pCVar5->pNext;
                    pCVar3 = pCVar5->pPrev;
                    pCVar1->pPrev = pCVar3;
                    pCVar3->pNext = pCVar1;
                    pCVar5->pNext = (struct CamOsListHead_t *)0x100100;
                    pCVar5->pPrev = (struct CamOsListHead_t *)0x200200;
                    pCVar5[1].pNext = (struct CamOsListHead_t *)((int)&pCVar2->pNext + nSize);
                    pCVar5[1].pPrev = (struct CamOsListHead_t *)((int)pCVar4[1].pPrev - nSize);
                    pCVar5[2].pNext = NULL;
                    pCVar4[2].pNext = (struct CamOsListHead_t *)0x1;
                    pCVar1 = pCVar4->pNext;
                    pCVar4[1].pPrev = (struct CamOsListHead_t *)nSize;
                    pCVar1->pPrev = pCVar5;
                    pCVar5->pNext = pCVar1;
                    pCVar5->pPrev = pCVar4;
                    pCVar4->pNext = pCVar5;
                }
                goto LAB_0005a65e;
            }
        }
        IVar6 = IMI_HEAP_NO_FIT_SZIE;
        pCVar2 = NULL;
    }
LAB_0005a65e:
    *ppAddr = pCVar2;
    CamOsMutexUnlock(&gImiHeapMutex);
    return IVar6;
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
