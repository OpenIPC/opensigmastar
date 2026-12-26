#include "cam_os_wrapper.h"
#include "cam_os_util_hash.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_vdisp_datatype.h"
#include "mi_vdisp_impl.h"
#include "vdisp_custom_allocator.h"
#include "vdisp_customer_allocator_usermap.h"
#include "mi_module_define.h"

#define VDISP_ALLOCATION_MAGIC     0x56445000
#define VDISP_SYS_ALLOCATION_MAGIC 0x414c4c43
#define VDISP_SYS_ALLOCATOR_MAGIC  0x4d414c43

#define VDISP_DEV_DOWN_READ(line, dev)                                \
    ({                                                                \
        MI_BOOL _bInit;                                               \
                                                                      \
        CamOsTsemDown(&gp_moduleSem);                                 \
        _bInit = g_stVdispModRes.bInit;                               \
        if (_bInit)                                                   \
            CamOsRwsemDownRead(&g_stVdispModRes.stDevLock[dev]);      \
        else                                                          \
            DBG_ERR(line, "vdisp is not inited!\n");                  \
        CamOsTsemUp(&gp_moduleSem);                                   \
        _bInit;                                                       \
    })

#define VDISP_DEV_UP_READ(dev) CamOsRwsemUpRead(&g_stVdispModRes.stDevLock[dev])

#define VDISP_QUEUE_NEXT(line, idx, max)                              \
    ({                                                                \
        MI_BUG_ON(line, !(max));                                      \
        ((idx) + 1) % (max);                                          \
    })

#define VDISP_ALLOCATION_OF(thiz) CAM_OS_CONTAINER_OF(thiz, MI_VDISP_CUSTOM_AllocationInfo_t, stSysAllocation)
#define VDISP_ALLOCATOR_OF(thiz)  CAM_OS_CONTAINER_OF(thiz, MI_VDISP_CUSTOM_AllocatorInfo_t, stSysAllocator)

extern MI_VDISP_IMPL_ModRes_t g_stVdispModRes;

static CamOsMemCache_t gp_allocationMemcache;
static CamOsMutex_t    gp_allocationHashtblMtx;
static CAM_OS_DEFINE_HASHTABLE(allocation_hashtbl, 8);
static MI_U32          g_au32DevGeneration[4];
static MI_BOOL         g_bAllocatorInit;
static CamOsAtomic_t   g_stAllocationCnt;

static void _VDISP_CUSTOM_AllocationAdd(MI_VDISP_CUSTOM_AllocationInfo_t *pstAllocationInfo)
{
    CamOsMutexLock(&gp_allocationHashtblMtx);
    CAM_OS_HASH_ADD(allocation_hashtbl, &pstAllocationInfo->node, pstAllocationInfo->phyAddr);
    CamOsAtomicIncReturn(&g_stAllocationCnt);
    CamOsMutexUnlock(&gp_allocationHashtblMtx);
}

static void _VDISP_CUSTOM_AllocationDel(MI_VDISP_CUSTOM_AllocationInfo_t *pstAllocationInfo)
{
    CamOsMutexLock(&gp_allocationHashtblMtx);
    CAM_OS_HASH_DEL(&pstAllocationInfo->node);
    CamOsMutexUnlock(&gp_allocationHashtblMtx);
}

void MI_VDISP_AllocationOnRef(struct mi_sys_BufferAllocation_s *pstBufAllocation)
{
    int refCnt;

    MI_BUG_ON(52, !pstBufAllocation);
    MI_BUG_ON(53, pstBufAllocation->stOps.OnRef != MI_VDISP_AllocationOnRef);
    MI_BUG_ON(54, pstBufAllocation->u32MagicNumber != VDISP_SYS_ALLOCATION_MAGIC);
    refCnt = CamOsAtomicIncReturn(&pstBufAllocation->stRefCnt);
    MI_BUG_ON(57, refCnt <= 0);
}

void MI_VDISP_AllocationOnUnRef(struct mi_sys_BufferAllocation_s *pstBufAllocation)
{
    int refCnt;

    MI_BUG_ON(63, !pstBufAllocation);
    MI_BUG_ON(64, pstBufAllocation->stOps.OnUnref != MI_VDISP_AllocationOnUnRef);
    MI_BUG_ON(65, pstBufAllocation->u32MagicNumber != VDISP_SYS_ALLOCATION_MAGIC);
    refCnt = CamOsAtomicDecReturn(&pstBufAllocation->stRefCnt);
    MI_BUG_ON(69, refCnt < 0);
    if (refCnt == 0)
        pstBufAllocation->stOps.OnRelease(pstBufAllocation);
}

void MI_VDISP_AllocationInit(mi_sys_BufferAllocation_t *pstBufAllocation, mi_sys_BufAllocationOps_t *ops)
{
    MI_BUG_ON(78, !pstBufAllocation);
    MI_BUG_ON(79, !ops);
    MI_BUG_ON(80, !ops->OnRef || !ops->OnUnref || !ops->OnRelease);
    pstBufAllocation->u32MagicNumber = VDISP_SYS_ALLOCATION_MAGIC;
    pstBufAllocation->stOps          = *ops;
    CamOsAtomicSet(&pstBufAllocation->stRefCnt, 0);
}

MI_S32 MI_VDISP_AllocatorOnRef(struct mi_sys_Allocator_s *pstAllocator)
{
    int refCnt;

    MI_BUG_ON(90, !pstAllocator);
    MI_BUG_ON(91, !pstAllocator->pstOps || pstAllocator->pstOps->OnRef != MI_VDISP_AllocatorOnRef);
    refCnt = CamOsAtomicIncReturn(&pstAllocator->stRefCnt);
    MI_BUG_ON(95, refCnt <= 0);

    return MI_SUCCESS;
}

MI_S32 MI_VDISP_AllocatorOnUnRef(struct mi_sys_Allocator_s *pstAllocator)
{
    int refCnt;

    MI_BUG_ON(102, !pstAllocator);
    MI_BUG_ON(103, !pstAllocator->pstOps || pstAllocator->pstOps->OnUnref != MI_VDISP_AllocatorOnUnRef);
    refCnt = CamOsAtomicDecReturn(&pstAllocator->stRefCnt);
    MI_BUG_ON(107, refCnt < 0);
    if (refCnt == 0)
        pstAllocator->pstOps->OnRelease(pstAllocator);

    return MI_SUCCESS;
}

void MI_VDISP_AllocatorInit(mi_sys_Allocator_t *pstAllocator, mi_sys_BufAllocatorOps_t *ops)
{
    MI_BUG_ON(117, !pstAllocator);
    MI_BUG_ON(119, !ops || !ops->OnRef || !ops->OnUnref || !ops->OnRelease || !ops->alloc || !ops->suit_bufconfig);
    pstAllocator->u32MagicNumber = VDISP_SYS_ALLOCATOR_MAGIC;
    CAM_OS_INIT_LIST_HEAD(&pstAllocator->stList);
    CamOsAtomicSet(&pstAllocator->stRefCnt, 0);
    pstAllocator->pstOps = ops;
}

static MI_BOOL _VDISP_CUSTOM_AllocatorIsDeviceAlive(MI_VDISP_CUSTOM_AllocatorInfo_t *pstAllocatorInfo)
{
    return pstAllocatorInfo->u32DevGeneration == g_au32DevGeneration[pstAllocatorInfo->u32DevId];
}

static void _VDISP_CUSTOM_AllocatorDropPending(MI_VDISP_CUSTOM_AllocatorInfo_t *pstAllocatorInfo)
{
    MI_VDISP_IMPL_DevInfo_t *    pstDevInfo     = &g_stVdispModRes.astDevInfo[pstAllocatorInfo->u32DevId];
    MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue = &pstDevInfo->stOutBufQueue;
    MI_U32                       u32ChnId       = pstAllocatorInfo->u32ChnId;
    MI_U32                       u32Idx;

    if (!_VDISP_CUSTOM_AllocatorIsDeviceAlive(pstAllocatorInfo))
        return;
    CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
    u32Idx = pstOutBufQueue->u32Done;
    while (pstOutBufQueue->au32Read[u32ChnId] != u32Idx)
    {
        pstOutBufQueue->pstOutBufInfo[u32Idx].eSubBufStatus[u32ChnId] = E_MI_VDISP_DROP;
        u32Idx = VDISP_QUEUE_NEXT(364, u32Idx, pstOutBufQueue->u32OutputTaskMax);
    }
    CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
    CamOsAtomicDecReturn(&pstDevInfo->stAllocatorCnt);
}

static void _VDISP_CUSTOM_AllocationOnRelease(struct mi_sys_BufferAllocation_s *thiz)
{
    MI_VDISP_CUSTOM_AllocationInfo_t *pstAllocationInfo = VDISP_ALLOCATION_OF(thiz);
    MI_VDISP_CUSTOM_AllocatorInfo_t * pstAllocatorInfo  = pstAllocationInfo->pstAllocatorInfo;
    MI_U32                            u32DevId          = pstAllocatorInfo->u32DevId;
    MI_U32                            u32ChnId          = pstAllocatorInfo->u32ChnId;
    MI_BOOL                           bLocked;
    MI_BOOL                           bDestroy;

    if (pstAllocationInfo->pstUserMap)
        VDISP_CUSTOMER_ALLOCATOR_UnmapUsr(pstAllocationInfo->pstUserMap);
    if (pstAllocationInfo->kern_vmap_ptr)
        g_miSysInternalApis.mi_sys_UnVmap(pstAllocationInfo->kern_vmap_ptr);

    bLocked = VDISP_DEV_DOWN_READ(140, u32DevId);
    CamOsMutexLock(&pstAllocatorInfo->stAllocatorMutex);
    if (bLocked && _VDISP_CUSTOM_AllocatorIsDeviceAlive(pstAllocatorInfo))
    {
        MI_VDISP_IMPL_DevInfo_t *    pstDevInfo     = &g_stVdispModRes.astDevInfo[u32DevId];
        MI_VDISP_IMPL_ChnInfo_t *    pstChnInfo     = &pstDevInfo->astChnInfo[u32ChnId];
        MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue = &pstDevInfo->stOutBufQueue;
        MI_VDISP_OutBufInfo_t *      pstOutBufInfo;

        CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
        pstOutBufInfo = &pstOutBufQueue->pstOutBufInfo[pstAllocationInfo->u32ReadRecord];
        if (pstOutBufInfo->eSubBufStatus[u32ChnId] == E_MI_VDISP_RUNNING)
        {
            pstOutBufInfo->eSubBufStatus[u32ChnId] = E_MI_VDISP_DROP;
            pstChnInfo->u32DropCnt++;
        }
        CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
        CamOsAtomicDecReturn(&pstChnInfo->stAtomSubTask);
    }
    _VDISP_CUSTOM_AllocationDel(pstAllocationInfo);
    CamOsMemCacheFree(&gp_allocationMemcache, pstAllocationInfo);
    CamOsAtomicDecReturn(&g_stAllocationCnt);
    pstAllocatorInfo->u32AllocationCnt--;
    bDestroy = pstAllocatorInfo->bRelease && !pstAllocatorInfo->u32AllocationCnt;
    if (bDestroy && bLocked)
        _VDISP_CUSTOM_AllocatorDropPending(pstAllocatorInfo);
    CamOsMutexUnlock(&pstAllocatorInfo->stAllocatorMutex);
    if (bDestroy)
        VDISP_CUSTOM_AllcatorDestroy(pstAllocatorInfo);
    if (bLocked)
        VDISP_DEV_UP_READ(u32DevId);
}

static MI_BOOL _VDISP_CUSTOM_AllocationGetFrame(MI_VDISP_CUSTOM_AllocationInfo_t *pstAllocationInfo, MI_PHY *pphyFrame,
                                                MI_U32 *pu32Size)
{
    MI_VDISP_CUSTOM_AllocatorInfo_t *pstAllocatorInfo = pstAllocationInfo->pstAllocatorInfo;
    MI_VDISP_IMPL_OutBufQueue_t *    pstOutBufQueue;
    MI_VDISP_OutBufInfo_t *          pstOutBufInfo = NULL;

    if (!VDISP_DEV_DOWN_READ(198, pstAllocatorInfo->u32DevId))
        return FALSE;
    if (_VDISP_CUSTOM_AllocatorIsDeviceAlive(pstAllocatorInfo))
    {
        pstOutBufQueue = &g_stVdispModRes.astDevInfo[pstAllocatorInfo->u32DevId].stOutBufQueue;
        CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
        pstOutBufInfo =
            MI_VDISP_IMPL_FindOutPutBuf(pstAllocationInfo->phyAddr, pstAllocatorInfo->u32ChnId, pstOutBufQueue);
        if (pstOutBufInfo)
        {
            *pphyFrame = pstOutBufInfo->pstSysBufInfo->stFrameData.phyAddr[0];
            *pu32Size  = pstOutBufInfo->pstSysBufInfo->stFrameData.u32BufSize;
        }
        CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
    }
    VDISP_DEV_UP_READ(pstAllocatorInfo->u32DevId);
    if (!pstOutBufInfo)
        DBG_WRN(222, "find output buffer fail,this buffer is not requested from vdisp\n\n");

    return pstOutBufInfo != NULL;
}

static void *_VDISP_CUSTOM_AllocationMapUser(struct mi_sys_BufferAllocation_s *thiz)
{
    MI_VDISP_CUSTOM_AllocationInfo_t *pstAllocationInfo = VDISP_ALLOCATION_OF(thiz);
    MI_VDISP_CUSTOM_AllocatorInfo_t * pstAllocatorInfo  = pstAllocationInfo->pstAllocatorInfo;
    void *                            pRet              = NULL;
    void *                            va                = NULL;
    MI_PHY                            phyFrame;
    MI_U32                            u32Size;

    if (!_VDISP_CUSTOM_AllocationGetFrame(pstAllocationInfo, &phyFrame, &u32Size))
        return NULL;

    CamOsMutexLock(&pstAllocatorInfo->stAllocatorMutex);
    if (!pstAllocationInfo->pstUserMap)
    {
        pstAllocationInfo->pstUserMap = VDISP_CUSTOMER_ALLOCATOR_MapUsr(phyFrame, u32Size, &va);
        if (pstAllocationInfo->pstUserMap)
            pstAllocationInfo->aUserVirAddr[0] = (MI_VIRT)va + (MI_VIRT)(pstAllocationInfo->phyAddr - phyFrame);
    }
    if (pstAllocationInfo->pstUserMap)
        pRet = pstAllocationInfo->aUserVirAddr;
    CamOsMutexUnlock(&pstAllocatorInfo->stAllocatorMutex);

    return pRet;
}

static void _VDISP_CUSTOM_AllocationUnmapUser(struct mi_sys_BufferAllocation_s *thiz)
{
    MI_VDISP_CUSTOM_AllocationInfo_t *pstAllocationInfo = VDISP_ALLOCATION_OF(thiz);
    MI_VDISP_CUSTOM_AllocatorInfo_t * pstAllocatorInfo  = pstAllocationInfo->pstAllocatorInfo;

    CamOsMutexLock(&pstAllocatorInfo->stAllocatorMutex);
    if (pstAllocationInfo->pstUserMap)
        VDISP_CUSTOMER_ALLOCATOR_UnmapUsr(pstAllocationInfo->pstUserMap);
    pstAllocationInfo->pstUserMap      = NULL;
    pstAllocationInfo->aUserVirAddr[0] = 0;
    CamOsMutexUnlock(&pstAllocatorInfo->stAllocatorMutex);
}

static void *_VDISP_CUSTOM_AllocationVmapKern(struct mi_sys_BufferAllocation_s *thiz)
{
    MI_VDISP_CUSTOM_AllocationInfo_t *pstAllocationInfo = VDISP_ALLOCATION_OF(thiz);
    MI_VDISP_CUSTOM_AllocatorInfo_t * pstAllocatorInfo  = pstAllocationInfo->pstAllocatorInfo;
    void *                            va                = NULL;
    MI_PHY                            phyFrame;
    MI_U32                            u32Size;

    if (thiz->stBufInfo.eBufType != E_MI_SYS_BUFDATA_FRAME)
        return NULL;
    if (!_VDISP_CUSTOM_AllocationGetFrame(pstAllocationInfo, &phyFrame, &u32Size))
        return NULL;

    CamOsMutexLock(&pstAllocatorInfo->stAllocatorMutex);
    if (!pstAllocationInfo->kern_vmap_ptr)
        pstAllocationInfo->kern_vmap_ptr = g_miSysInternalApis.mi_sys_Vmap(phyFrame, u32Size, FALSE);
    if (pstAllocationInfo->kern_vmap_ptr)
        va = (char *)pstAllocationInfo->kern_vmap_ptr + (MI_VIRT)(pstAllocationInfo->phyAddr - phyFrame);
    CamOsMutexUnlock(&pstAllocatorInfo->stAllocatorMutex);

    return va;
}

static void _VDISP_CUSTOM_AllocationVunmapKern(struct mi_sys_BufferAllocation_s *thiz)
{
    MI_VDISP_CUSTOM_AllocationInfo_t *pstAllocationInfo = VDISP_ALLOCATION_OF(thiz);
    MI_VDISP_CUSTOM_AllocatorInfo_t * pstAllocatorInfo  = pstAllocationInfo->pstAllocatorInfo;

    CamOsMutexLock(&pstAllocatorInfo->stAllocatorMutex);
    if (pstAllocationInfo->kern_vmap_ptr)
        g_miSysInternalApis.mi_sys_UnVmap(pstAllocationInfo->kern_vmap_ptr);
    pstAllocationInfo->kern_vmap_ptr = NULL;
    CamOsMutexUnlock(&pstAllocatorInfo->stAllocatorMutex);
}

static mi_sys_BufAllocationOps_t g_vdispAllocationOps = {
    .OnRef       = MI_VDISP_AllocationOnRef,
    .OnUnref     = MI_VDISP_AllocationOnUnRef,
    .OnRelease   = _VDISP_CUSTOM_AllocationOnRelease,
    .map_user    = _VDISP_CUSTOM_AllocationMapUser,
    .unmap_user  = _VDISP_CUSTOM_AllocationUnmapUser,
    .vmap_kern   = _VDISP_CUSTOM_AllocationVmapKern,
    .vunmap_kern = _VDISP_CUSTOM_AllocationVunmapKern,
};

static MI_S32 _VDISP_CUSTOM_AllocatorOnRelease(struct mi_sys_Allocator_s *thiz)
{
    MI_VDISP_CUSTOM_AllocatorInfo_t *pstAllocatorInfo = VDISP_ALLOCATOR_OF(thiz);
    MI_BOOL                          bDestroy;

    CamOsMutexLock(&pstAllocatorInfo->stAllocatorMutex);
    pstAllocatorInfo->bRelease = TRUE;
    bDestroy                   = !pstAllocatorInfo->u32AllocationCnt;
    if (bDestroy)
        _VDISP_CUSTOM_AllocatorDropPending(pstAllocatorInfo);
    CamOsMutexUnlock(&pstAllocatorInfo->stAllocatorMutex);
    if (bDestroy)
        VDISP_CUSTOM_AllcatorDestroy(pstAllocatorInfo);

    return MI_SUCCESS;
}

static mi_sys_BufferAllocation_t *_VDISP_CUSTOM_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name,
                                                              MI_SYS_BufConf_t *            stBufConfig,
                                                              MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf,
                                                              mi_sys_AllocInfo_t *          pstAllocInfo)
{
    MI_VDISP_CUSTOM_AllocatorInfo_t * pstAllocatorInfo  = VDISP_ALLOCATOR_OF(pstAllocator);
    MI_VDISP_CUSTOM_AllocationInfo_t *pstAllocationInfo = NULL;
    MI_VDISP_IMPL_DevInfo_t *         pstDevInfo;
    MI_VDISP_IMPL_ChnInfo_t *         pstChnInfo;
    MI_U32                            u32DevId = pstAllocatorInfo->u32DevId;
    MI_U32                            u32ChnId = pstAllocatorInfo->u32ChnId;
    MI_U32                            u32Read;
    MI_VDISP_IMPL_OutBufQueue_t *     pstOutBufQueue;
    MI_VDISP_OutBufInfo_t *           pstOutBufInfo;

    pstDevInfo     = &g_stVdispModRes.astDevInfo[u32DevId];
    pstChnInfo     = &pstDevInfo->astChnInfo[u32ChnId];
    pstOutBufQueue = &pstDevInfo->stOutBufQueue;

    if (!VDISP_DEV_DOWN_READ(401, u32DevId))
        return NULL;
    if (!_VDISP_CUSTOM_AllocatorIsDeviceAlive(pstAllocatorInfo))
        goto EXIT;
    if (pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_ENABLED)
    {
        DBG_WRN(408, "chn %d is not enabled, sta= %d!\n\n", u32ChnId, pstChnInfo->eChnStatus);
        goto EXIT;
    }
    if (pstDevInfo->eDevStatus != E_VDISP_DEV_START)
    {
        DBG_WRN(414, "dev %d is not started, sta= %d!\n\n", u32DevId, pstDevInfo->eDevStatus);
        goto EXIT;
    }
    if (pstAllocatorInfo->bRelease)
    {
        DBG_WRN(420, "Releasing Allocator!\n\n");
        goto EXIT;
    }

    CamOsMutexLock(&pstAllocatorInfo->stAllocatorMutex);
    if (!MI_VDISP_IMPL_CheckInputAlignment(pstDevInfo, u32ChnId))
        goto EXIT_UNLOCK;

    CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
    while (pstOutBufQueue->u32Write != pstOutBufQueue->au32Read[u32ChnId]
           && pstOutBufQueue->pstOutBufInfo[pstOutBufQueue->au32Read[u32ChnId]].bAllSubBufDone)
    {
        DBG_KMSG(439, "dev= %d, chn= %d, w= %d ,r= %d, d= %d\n", u32DevId, u32ChnId, pstOutBufQueue->u32Write,
                 pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
        pstOutBufQueue->au32Read[u32ChnId] =
            VDISP_QUEUE_NEXT(441, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32OutputTaskMax);
    }

    if (pstDevInfo->stOutPortAttr.u32FrmRate && CamOsAtomicRead(&pstDevInfo->stTimer.bTriggered)
        && pstOutBufQueue->pstOutBufInfo[pstOutBufQueue->u32Done].eSubBufStatus[u32ChnId] == E_MI_VDISP_RUNNING
        && pstChnInfo->bCanSkipAlloc)
    {
        if (pstOutBufQueue->au32Read[u32ChnId] == pstOutBufQueue->u32Write)
        {
            CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
            DBG_KMSG(457, "No empty output buffer remained, chn= %d, w= %d, r= %d, d= %d!\n", u32ChnId,
                     pstOutBufQueue->u32Write, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
            goto EXIT_UNLOCK;
        }
        DBG_KMSG(461, "not alloc, skip\n");
        pstChnInfo->bCanSkipAlloc = FALSE;
        pstOutBufQueue->au32Read[u32ChnId] =
            VDISP_QUEUE_NEXT(463, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32OutputTaskMax);
    }

    u32Read = pstOutBufQueue->au32Read[u32ChnId];
    if (pstOutBufQueue->u32Write == u32Read)
    {
        CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
        DBG_KMSG(473, "No empty output buffer remained, chn= %d, w= %d, r= %d, d= %d!\n", u32ChnId,
                 pstOutBufQueue->u32Write, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
        goto EXIT_UNLOCK;
    }

    pstOutBufInfo = &pstOutBufQueue->pstOutBufInfo[u32Read];
    if (pstChnInfo->stChnAttr.u32OutX + pstChnInfo->stChnAttr.u32OutWidth
            > pstOutBufInfo->pstSysBufInfo->stFrameData.u16Width
        || pstChnInfo->stChnAttr.u32OutY + pstChnInfo->stChnAttr.u32OutHeight
               > pstOutBufInfo->pstSysBufInfo->stFrameData.u16Height)
    {
        pstOutBufInfo->eSubBufStatus[u32ChnId] = E_MI_VDISP_DROP;
        pstOutBufQueue->au32Read[u32ChnId]     = VDISP_QUEUE_NEXT(497, u32Read, pstOutBufQueue->u32OutputTaskMax);
        CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
        DBG_KMSG(473, "chn %d does not fit in the queued output buffer\n", u32ChnId);
        goto EXIT_UNLOCK;
    }

    pstAllocationInfo = CamOsMemCacheAlloc(&gp_allocationMemcache);
    if (!pstAllocationInfo)
    {
        CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
        DBG_ERR(482, "fati to alloc mem!\n");
        goto EXIT_UNLOCK;
    }
    CamOsMemset(pstAllocationInfo, 0, sizeof(*pstAllocationInfo));
    pstAllocationInfo->magic = VDISP_ALLOCATION_MAGIC;
    MI_VDISP_AllocationInit(&pstAllocationInfo->stSysAllocation, &g_vdispAllocationOps);

    pstOutBufInfo->eSubBufStatus[u32ChnId] = E_MI_VDISP_RUNNING;
    DBG_KMSG(493, "dev= %d, chn= %d, w= %d, r= %d, d= %d\n", u32DevId, u32ChnId, pstOutBufQueue->u32Write,
             pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
    DBG_KMSG(495, "dev= %d, chn= %d, out= %x, phy= %llx,\n", u32DevId, u32ChnId,
             (unsigned int)(MI_VIRT)pstOutBufInfo->pstSysBufInfo, pstOutBufInfo->pstSysBufInfo->stFrameData.phyAddr[0]);
    pstOutBufQueue->au32Read[u32ChnId] = VDISP_QUEUE_NEXT(497, u32Read, pstOutBufQueue->u32OutputTaskMax);
    CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);

    DBG_KMSG(501, "dev= %d, chn= %d, H= %d, V= %d\n", u32DevId, u32ChnId, pstBufExtraConf->u16BufHAlignment,
             pstBufExtraConf->u16BufVAlignment);
    MI_VDISP_IMPL_InitSubBufInfo(&pstAllocationInfo->stSysAllocation.stBufInfo, stBufConfig->u64TargetPts,
                                 &pstChnInfo->stChnAttr, pstOutBufInfo->pstSysBufInfo, pstBufExtraConf);
    pstAllocationInfo->u32ReadRecord = u32Read;
    pstAllocatorInfo->u32AllocationCnt++;
    pstAllocationInfo->pstAllocatorInfo = pstAllocatorInfo;
    pstAllocationInfo->phyAddr          = pstAllocationInfo->stSysAllocation.stBufInfo.stFrameData.phyAddr[0];
    _VDISP_CUSTOM_AllocationAdd(pstAllocationInfo);
    CamOsAtomicIncReturn(&pstChnInfo->stAtomSubTask);
    DBG_KMSG(512, "dev= %d, chn= %d, task_cnt= %d, sub_phy= %llx\n", u32DevId, u32ChnId,
             CamOsAtomicRead(&pstChnInfo->stAtomSubTask), pstAllocationInfo->phyAddr);

EXIT_UNLOCK:
    CamOsMutexUnlock(&pstAllocatorInfo->stAllocatorMutex);
EXIT:
    VDISP_DEV_UP_READ(u32DevId);

    return pstAllocationInfo ? &pstAllocationInfo->stSysAllocation : NULL;
}

static MI_S32 _VDISP_CUSTOM_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    return 0x7fffffff;
}

static mi_sys_BufAllocatorOps_t g_vdispAlloctorOps = {
    .OnRef          = MI_VDISP_AllocatorOnRef,
    .OnUnref        = MI_VDISP_AllocatorOnUnRef,
    .OnRelease      = _VDISP_CUSTOM_AllocatorOnRelease,
    .alloc          = _VDISP_CUSTOM_AllocatorAlloc,
    .suit_bufconfig = _VDISP_CUSTOM_AllocatorSuitBufconfig,
};

MI_VDISP_CUSTOM_AllocatorInfo_t *VDISP_CUSTOM_AllcatorCreate(MI_U32 u32DevId, MI_U32 u32ChnId)
{
    MI_VDISP_IMPL_DevInfo_t *        pstDevInfo = &g_stVdispModRes.astDevInfo[u32DevId];
    MI_VDISP_CUSTOM_AllocatorInfo_t *pstAllocatorInfo;

    pstAllocatorInfo = CamOsMemAlloc(sizeof(*pstAllocatorInfo));
    if (!pstAllocatorInfo)
    {
        DBG_ERR(546, "fail to alloc mem!\n");
        return NULL;
    }
    pstAllocatorInfo->u32ChnId = u32ChnId;
    pstAllocatorInfo->u32DevId = u32DevId;
    pstAllocatorInfo->bRelease = FALSE;
    pstAllocatorInfo->u32AllocationCnt = 0;
    pstAllocatorInfo->u32DevGeneration = g_au32DevGeneration[u32DevId];
    CamOsMutexInit(&pstAllocatorInfo->stAllocatorMutex);
    MI_VDISP_AllocatorInit(&pstAllocatorInfo->stSysAllocator, &g_vdispAlloctorOps);
    CamOsAtomicIncReturn(&pstDevInfo->stAllocatorCnt);

    return pstAllocatorInfo;
}

void VDISP_CUSTOM_AllcatorDeviceGone(MI_U32 u32DevId)
{
    g_au32DevGeneration[u32DevId]++;
}

void VDISP_CUSTOM_AllcatorDestroy(MI_VDISP_CUSTOM_AllocatorInfo_t *pstAllocatorInfo)
{
    CamOsMutexDestroy(&pstAllocatorInfo->stAllocatorMutex);
    CamOsMemRelease(pstAllocatorInfo);
}

MI_S32 VDISP_CUSTOM_AllcatorInit(void)
{
    CamOsRet_e eRet;

    if (g_bAllocatorInit)
        return MI_SUCCESS;
    eRet = CamOsMemCacheCreate(&gp_allocationMemcache, "vdispallocation-cache",
                               sizeof(MI_VDISP_CUSTOM_AllocationInfo_t), TRUE);
    if (eRet == CAM_OS_FAIL)
    {
        DBG_ERR(574, "vdispallocation-cache create fail\n");
        return eRet;
    }
    CAM_OS_HASH_INIT(allocation_hashtbl);
    CamOsMutexInit(&gp_allocationHashtblMtx);
    CamOsAtomicSet(&g_stAllocationCnt, 0);
    VDISP_CUSTOMER_ALLOCATOR_Init();
    g_bAllocatorInit = TRUE;

    return eRet;
}

void VDISP_CUSTOM_AllcatorDeinit(void)
{
    if (CamOsAtomicRead(&g_stAllocationCnt))
        return;
    g_bAllocatorInit = FALSE;
    CamOsMemCacheDestroy(&gp_allocationMemcache);
    CamOsMutexDestroy(&gp_allocationHashtblMtx);
    VDISP_CUSTOMER_ALLOCATOR_Deinit();
}
