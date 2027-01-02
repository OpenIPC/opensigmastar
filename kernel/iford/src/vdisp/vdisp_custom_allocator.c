#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_vdisp_datatype.h"
#include "common/mi_common_rgnsub.h"
#include "sub_buf_allocator.h"
#include "mi_vdisp_impl.h"
#include "vdisp_custom_allocator.h"
#include "vdisp_customer_allocator_usermap.h"
#include "mi_vdisp_log.h"

void MI_VDISP_AllocationOnRef(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
void MI_VDISP_AllocationOnUnRef(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
MI_S32 MI_VDISP_AllocatorOnRef(struct mi_sys_Allocator_s *pstAllocator);
MI_S32 MI_VDISP_AllocatorOnUnRef(struct mi_sys_Allocator_s *pstAllocator);
static void _VDISP_CUSTOM_ALLOCATOR_BufallocationOnRelease(struct MI_SYS_BufferAllocation_s *thiz);
static void *_VDISP_CUSTOM_ALLOCATOR_BufallocationMapUser(struct MI_SYS_BufferAllocation_s *thiz);
static void _VDISP_CUSTOM_ALLOCATOR_BufallocationUnmapUser(struct MI_SYS_BufferAllocation_s *thiz);
static void *_VDISP_CUSTOM_ALLOCATOR_BufallocationVmapKern(struct MI_SYS_BufferAllocation_s *thiz);
static void _VDISP_CUSTOM_ALLOCATOR_BufallocationVunmapKern(struct MI_SYS_BufferAllocation_s *thiz);
static MI_S32 _VDISP_CUSTOM_ALLOCATOR_AllocatorOnRelease(struct mi_sys_Allocator_s *thiz);
static MI_SYS_BufferAllocation_t *_VDISP_CUSTOM_ALLOCATOR_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *stBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo);
static int _VDISP_CUSTOM_ALLOCATOR_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);




static CamOsMemCache_t g_allocationMemcache;


static CamOsMutex_t g_allocationHashtblMtx;


static struct CamOsHListHead_t allocation_hashtbl[256];


static buf_allocation_ops_t g_vdispBufallcops = {
    .OnRef = MI_VDISP_AllocationOnRef,
    .OnUnref = MI_VDISP_AllocationOnUnRef,
    .OnRelease = _VDISP_CUSTOM_ALLOCATOR_BufallocationOnRelease,
    .map_user = _VDISP_CUSTOM_ALLOCATOR_BufallocationMapUser,
    .unmap_user = _VDISP_CUSTOM_ALLOCATOR_BufallocationUnmapUser,
    .vmap_kern = _VDISP_CUSTOM_ALLOCATOR_BufallocationVmapKern,
    .vunmap_kern = _VDISP_CUSTOM_ALLOCATOR_BufallocationVunmapKern,
};


static buf_allocator_ops_t g_vdispAlloctorops = {
    .OnRef = MI_VDISP_AllocatorOnRef,
    .OnUnref = MI_VDISP_AllocatorOnUnRef,
    .OnRelease = _VDISP_CUSTOM_ALLOCATOR_AllocatorOnRelease,
    .alloc = _VDISP_CUSTOM_ALLOCATOR_AllocatorAlloc,
    .suit_bufconfig = _VDISP_CUSTOM_ALLOCATOR_AllocatorSuitBufconfig,
};

void MI_VDISP_AllocationOnRef(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    int iVar1;

    if (pstBufAllocation == NULL)
        MI_SYS_Proc_BugOn(0x27);
    if (pstBufAllocation->ops.OnRef != MI_VDISP_AllocationOnRef)
        MI_SYS_Proc_BugOn(0x28);
    if (pstBufAllocation->u32MagicNumber != 0x414c4c43)
        MI_SYS_Proc_BugOn(0x29);
    iVar1 = CamOsAtomicIncReturn(&pstBufAllocation->ref_cnt);
    if (iVar1 < 1)
    {
        MI_SYS_Proc_BugOn(0x2c);
        return;
    }
}

void MI_VDISP_AllocationOnUnRef(struct MI_SYS_BufferAllocation_s *pstBufAllocation)
{
    int iVar1;

    if (pstBufAllocation == NULL)
        MI_SYS_Proc_BugOn(0x32);
    if (pstBufAllocation->ops.OnUnref != MI_VDISP_AllocationOnUnRef)
        MI_SYS_Proc_BugOn(0x33);
    if (pstBufAllocation->u32MagicNumber != 0x414c4c43)
        MI_SYS_Proc_BugOn(0x34);
    iVar1 = CamOsAtomicDecReturn(&pstBufAllocation->ref_cnt);
    if (iVar1 < 0)
    {
        MI_SYS_Proc_BugOn(0x38);
        return;
    }
    if (iVar1 == 0)
    {
        (*pstBufAllocation->ops.OnRelease)(pstBufAllocation);
        return;
    }
}

void MI_VDISP_AllocationInit(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops)
{
    void (*p_Var1)(struct MI_SYS_BufferAllocation_s *);
    void (*p_Var2)(struct MI_SYS_BufferAllocation_s *);
    void * (*p_Var3)(struct MI_SYS_BufferAllocation_s *);

    if (pstBufAllocation == NULL)
        MI_SYS_Proc_BugOn(0x41);
    if (ops == NULL)
        MI_SYS_Proc_BugOn(0x42);
    if (((ops->OnRef == NULL) || (ops->OnUnref == NULL)) || (ops->OnRelease == NULL))
        MI_SYS_Proc_BugOn(0x43);
    pstBufAllocation->u32MagicNumber = 0x414c4c43;
    p_Var1 = ops->OnUnref;
    p_Var2 = ops->OnRelease;
    p_Var3 = ops->map_user;
    pstBufAllocation->ops.OnRef = ops->OnRef;
    pstBufAllocation->ops.OnUnref = p_Var1;
    pstBufAllocation->ops.OnRelease = p_Var2;
    pstBufAllocation->ops.map_user = p_Var3;
    p_Var3 = ops->vmap_kern;
    p_Var1 = ops->vunmap_kern;
    p_Var2 = ops->shrink_content;
    pstBufAllocation->ops.unmap_user = ops->unmap_user;
    pstBufAllocation->ops.vmap_kern = p_Var3;
    pstBufAllocation->ops.vunmap_kern = p_Var1;
    pstBufAllocation->ops.shrink_content = p_Var2;
    CamOsAtomicSet(&pstBufAllocation->ref_cnt,0);
}

MI_S32 MI_VDISP_AllocatorOnRef(struct mi_sys_Allocator_s *pstAllocator)
{
    int iVar1;

    if (pstAllocator == NULL)
        MI_SYS_Proc_BugOn(0x4d);
    if ((pstAllocator->ops == NULL) || (pstAllocator->ops->OnRef != MI_VDISP_AllocatorOnRef))
        MI_SYS_Proc_BugOn(0x4e);
    iVar1 = CamOsAtomicIncReturn((CamOsAtomic_t *)pstAllocator);
    if (iVar1 < 1)
        MI_SYS_Proc_BugOn(0x52);
    return 0;
}

MI_S32 MI_VDISP_AllocatorOnUnRef(struct mi_sys_Allocator_s *pstAllocator)
{
    int iVar1;

    if (pstAllocator == NULL)
        MI_SYS_Proc_BugOn(0x59);
    if ((pstAllocator->ops == NULL) || (pstAllocator->ops->OnUnref != MI_VDISP_AllocatorOnUnRef))
        MI_SYS_Proc_BugOn(0x5a);
    iVar1 = CamOsAtomicDecReturn((CamOsAtomic_t *)pstAllocator);
    if (iVar1 < 0)
    {
        MI_SYS_Proc_BugOn(0x5e);
    }
    else if (iVar1 == 0)
        (*pstAllocator->ops->OnRelease)(pstAllocator);
    return 0;
}

void MI_VDISP_AllocatorInit(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops)
{
    if (pstAllocator == NULL)
        MI_SYS_Proc_BugOn(0x68);
    if ((((ops == NULL) || (ops->OnRef == NULL)) || (ops->OnUnref == NULL)) || (((ops->OnRelease == NULL || (ops->alloc == (void *)0x0)) || (ops->suit_bufconfig == NULL))))
        MI_SYS_Proc_BugOn(0x6a);
    pstAllocator->u32MagicNumber = 0x4d414c43;
    CAM_OS_INIT_LIST_HEAD(&pstAllocator->list);
    CamOsAtomicSet((CamOsAtomic_t *)pstAllocator,0);
    pstAllocator->ops = ops;
}

static void _VDISP_CUSTOM_ALLOCATOR_AddAllocation(vdisp_allocation_t *allocation)
{
    u32 uVar1;

    CamOsMutexLock(&g_allocationHashtblMtx);
    uVar1 = CAM_OS_HASH_32(allocation->phys[0], 8);
    CAM_OS_HLIST_ADD_HEAD(&allocation->node,allocation_hashtbl + uVar1);
    CamOsMutexUnlock(&g_allocationHashtblMtx);
}

static void _VDISP_CUSTOM_ALLOCATOR_RemoveAllocation(vdisp_allocation_t *allocation)
{
    CamOsMutexLock(&g_allocationHashtblMtx);
    CAM_OS_HASH_DEL(&allocation->node);
    CamOsMutexUnlock(&g_allocationHashtblMtx);
}

static vdisp_allocation_t *_VDISP_CUSTOM_ALLOCATOR_FindAllocation(phys_addr_t *phys, int cnt)
{
    u32 uVar1;
    u32 val;
    vdisp_allocation_t *pvVar2;

    if (cnt < 1)
    {
        pvVar2 = NULL;
    }
    else
    {
        CamOsMutexLock(&g_allocationHashtblMtx);
        val = *phys;
        uVar1 = CAM_OS_HASH_32(val, 8);
        for (pvVar2 = (vdisp_allocation_t *)allocation_hashtbl[uVar1].pFirst; (pvVar2 != NULL && ((val != pvVar2->phys[0] || ((cnt != 1 && ((pvVar2->phys[1] != phys[1] || ((cnt != 2 && (pvVar2->phys[2] != phys[2])))))))))); pvVar2 = (vdisp_allocation_t *)pvVar2->node.pNext)
            ;
        CamOsMutexUnlock(&g_allocationHashtblMtx);
    }
    return pvVar2;
}

void VDISP_CUSTOM_ALLOCATOR_AllcatorRelease(vdisp_allocator_t *allocator)
{
    MI_VDISP_IMPL_DevRes_t *pMVar1;

    pMVar1 = MI_VDISP_IMPL_GetDevice(allocator->port->u32DevId);
    CamOsAtomicDecReturn(&pMVar1->allocator_cnt);
    CamOsMutexUnlock(&allocator->mtx);
    CamOsMutexDestroy(&allocator->mtx);
    CamOsMemRelease(allocator);
}

static void _VDISP_CUSTOM_ALLOCATOR_BufallocationOnRelease(struct MI_SYS_BufferAllocation_s *thiz)
{
    MI_VDISP_IMPL_DevRes_t *pMVar1;
    int iVar2;
    vdisp_allocator_t *allocator;
    MI_SYS_ChnPort_t *pMVar3;

    allocator = (vdisp_allocator_t *)thiz[1].u32MagicNumber;
    CamOsMutexLock(&allocator->mtx);
    pMVar3 = allocator->port;
    pMVar1 = MI_VDISP_IMPL_GetDevice(pMVar3->u32DevId);
    SUB_BUF_ALLOCATOR_CompleteChn(&pMVar1->bufqueue,(sba_subbufhead_t *)thiz[1].ref_cnt.nCounter,(MI_U16)pMVar3->u32ChnId ,thiz->stBufInfo.bDrop);
    _VDISP_CUSTOM_ALLOCATOR_RemoveAllocation((vdisp_allocation_t *)&thiz[-1].private3);
    SUB_BUF_ALLOCATOR_Free(&pMVar1->bufqueue,(sba_subbufhead_t *)thiz[1].ref_cnt.nCounter);
    CamOsMemCacheFree(&g_allocationMemcache,&thiz[-1].private3);
    iVar2 = allocator->allocation_cnt + -1;
    allocator->allocation_cnt = iVar2;
    if ((iVar2 == 0) && (allocator->breleased != 0))
    {
        VDISP_CUSTOM_ALLOCATOR_AllcatorRelease(allocator);
        return;
    }
    CamOsMutexUnlock(&allocator->mtx);
}

static void *_VDISP_CUSTOM_ALLOCATOR_BufallocationMapUser(struct MI_SYS_BufferAllocation_s *thiz)
{
    MI_SYS_BufInfo_t *bufinfo;
    unsigned long len;
    void *pvVar1;
    void *p0;

    p0 = (void *)(thiz[1].u32MagicNumber + 0x28);
    CamOsMutexLock(p0);
    bufinfo = MI_VDISP_IMPL_GetBufInfoFromBufhead(*(sba_bufhead_t **)(thiz[1].ref_cnt.nCounter + 0xc)) ;
    if (bufinfo == NULL)
        MI_SYS_Proc_BugOn(0xdd);
    len = _MI_VDISP_IMPL_GetBufsizeFromBufinfo(bufinfo);
    if (len == 0)
        MI_SYS_Proc_BugOn(0xdf);
    pvVar1 = VDISP_CUSTOMER_ALLOCATOR_MapUsr(bufinfo->stFrameData.phyAddr[0],len);
    if (pvVar1 != NULL)
        pvVar1 = (void *)((int)pvVar1 + ((int)thiz[1].ops.OnRef - (int)bufinfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[1]));
    CamOsMutexUnlock(p0);
    return pvVar1;
}

static void _VDISP_CUSTOM_ALLOCATOR_BufallocationUnmapUser(struct MI_SYS_BufferAllocation_s *thiz)
{
    MI_SYS_BufInfo_t *pMVar1;
    void *p0;

    p0 = (void *)(thiz[1].u32MagicNumber + 0x28);
    CamOsMutexLock(p0);
    pMVar1 = MI_VDISP_IMPL_GetBufInfoFromBufhead(*(sba_bufhead_t **)(thiz[1].ref_cnt.nCounter + 0xc));
    if (pMVar1 == NULL)
        MI_SYS_Proc_BugOn(0xf2);
    VDISP_CUSTOMER_ALLOCATOR_UnmapUsr(pMVar1->stFrameData.phyAddr[0]);
    CamOsMutexUnlock(p0);
}

static void *_VDISP_CUSTOM_ALLOCATOR_BufallocationVmapKern(struct MI_SYS_BufferAllocation_s *thiz)
{
    MI_SYS_BufInfo_t *pMVar1;
    void * (*p_Var2)(struct MI_SYS_BufferAllocation_s *);
    void *p0;

    if (thiz->stBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        p0 = (void *)(thiz[1].u32MagicNumber + 0x28);
        CamOsMutexLock(p0);
        pMVar1 = MI_VDISP_IMPL_GetBufInfoFromBufhead(*(sba_bufhead_t **)(thiz[1].ref_cnt.nCounter + 0xc));
        if (pMVar1 == NULL)
            MI_SYS_Proc_BugOn(0x103);
        if (thiz[1].ops.map_user == NULL)
        {
            p_Var2 = g_mi_sys_internal_apis.mi_sys_Vmap (pMVar1->stFrameData.phyAddr[0], pMVar1->stFrameData.u32BufSize,1);
            thiz[1].ops.map_user = p_Var2;
        }
        CamOsMutexUnlock(p0);
        p_Var2 = thiz[1].ops.map_user;
    }
    else
        p_Var2 = NULL;
    return p_Var2;
}

static void _VDISP_CUSTOM_ALLOCATOR_BufallocationVunmapKern(struct MI_SYS_BufferAllocation_s *thiz)
{
    void *p0;

    if (thiz->stBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        p0 = (void *)(thiz[1].u32MagicNumber + 0x28);
        CamOsMutexLock(p0);
        g_mi_sys_internal_apis.mi_sys_UnVmap(thiz[1].ops.map_user);
        thiz[1].ops.map_user = NULL;
        CamOsMutexUnlock(p0);
        return;
    }
}

static MI_S32 _VDISP_CUSTOM_ALLOCATOR_AllocatorOnRelease(struct mi_sys_Allocator_s *thiz)
{
    CamOsMutexLock((void **)&thiz[1].list);
    thiz[1].list.pPrev = (struct CamOsListHead_t *)0x1;
    if (thiz[1].ops == NULL)
    {
        VDISP_CUSTOM_ALLOCATOR_AllcatorRelease((vdisp_allocator_t *)thiz);
    }
    else
        CamOsMutexUnlock((void **)&thiz[1].list);
    return 0;
}

static MI_SYS_BufferAllocation_t *_VDISP_CUSTOM_ALLOCATOR_AllocatorAlloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *stBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo)
{
    MI_VDISP_IMPL_DevRes_t *pMVar1;
    vdisp_allocation_t *allocation;
    sba_subbufhead_t *subbufhd;
    MI_SYS_BufferAllocation_t *pstBufAllocation;
    u32 uVar2;

    CamOsMutexLock((void **)&pstAllocator[1].list);
    if ((stBufConfig->eBufType == E_MI_SYS_BUFDATA_FRAME) && (pstAllocator[1].list.pPrev == NULL))
    {
        uVar2 = pstAllocator[1].u32MagicNumber;
        pMVar1 = MI_VDISP_IMPL_GetDevice(*(MI_VDISP_DEV *)(uVar2 + 4));
        if (-1 < *(int *)(uVar2 + 0x14))
        {
            allocation = CamOsMemCacheAlloc(&g_allocationMemcache);
            CamOsMemset(allocation,0,0x2e8);
            if (allocation != NULL)
            {
                subbufhd = SUB_BUF_ALLOCATOR_Alloc(&pMVar1->bufqueue,*(int *)(uVar2 + 0x14),stBufConfig->u64TargetPts, (u32)(*(int *)(uVar2 - 8) != 0));
                if (subbufhd == NULL)
                {
                    CamOsMemCacheFree(&g_allocationMemcache,allocation);
                    pstBufAllocation = NULL;
                }
                else
                {
                    pstAllocator[1].ops = (buf_allocator_ops_t *)((int)&(pstAllocator[1].ops)->OnRef + 1);
                    allocation->allocator = (vdisp_allocator_t *)pstAllocator;
                    allocation->subbufhd = subbufhd;
                    pstBufAllocation = &allocation->sys_allocation;
                    allocation->magic = 0x56445000;
                    MI_VDISP_AllocationInit(pstBufAllocation,&g_vdispBufallcops);
                    MI_VDISP_IMPL_InitBufInfoFromSubBuf(&allocation->sys_allocation.stBufInfo,subbufhd,stBufConfig->u64TargetPts);
                    allocation->phys[0] = (phys_addr_t) allocation->sys_allocation.stBufInfo.stFrameDataMultiPlane.stSubPlanes[0]. phyAddr[1];
                    allocation->phys[1] = *(phys_addr_t *) allocation->sys_allocation.stBufInfo.stFrameDataMultiPlane.stSubPlanes[0] .u16Stride;
                    allocation->phys[2] = allocation->sys_allocation.stBufInfo.stFrameDataMultiPlane.stSubPlanes[0]. ePhySignalType;
                    _VDISP_CUSTOM_ALLOCATOR_AddAllocation(allocation);
                }
                goto LAB_60006102;
            }
        }
    }
    pstBufAllocation = NULL;
LAB_60006102:
    CamOsMutexUnlock((void **)&pstAllocator[1].list);
    return pstBufAllocation;
}

static int _VDISP_CUSTOM_ALLOCATOR_AllocatorSuitBufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    return 0x7fffffff;
}

int VDISP_CUSTOM_ALLOCATOR_AllcatorInit(void)
{
    u32 uVar1;

    uVar1 = CamOsMemCacheCreate(&g_allocationMemcache,"vdispallocation-cache",0x2e8,1);
    if (uVar1 == 0xffffffff)
    {
        DBG_ERR(429, "vdispallocation-cache create fail\n");
    }
    else
    {
        _CAM_OS_HASH_INIT((void *)&allocation_hashtbl, 256);
        CamOsMutexInit(&g_allocationHashtblMtx);
    }
    return uVar1;
}

void VDISP_CUSTOM_ALLOCATOR_AllcatorDeinit(void)
{
    CamOsMemCacheDestroy(&g_allocationMemcache);
    CamOsMutexDestroy(&g_allocationHashtblMtx);
}

vdisp_allocator_t *VDISP_CUSTOM_ALLOCATOR_AllcatorCreate(vdisp_port_type_e porttype, MI_SYS_ChnPort_t *port)
{
    MI_VDISP_IMPL_DevRes_t *pMVar1;
    vdisp_allocator_t *pstAllocator;

    pMVar1 = MI_VDISP_IMPL_GetDevice(port->u32DevId);
    pstAllocator = CamOsMemAlloc(0x38);
    if (pstAllocator != NULL)
    {
        pstAllocator->porttype = porttype;
        pstAllocator->port = port;
        CamOsMutexInit(&pstAllocator->mtx);
        pstAllocator->breleased = 0;
        pstAllocator->allocation_cnt = 0;
        MI_VDISP_AllocatorInit(&pstAllocator->sys_allocator,&g_vdispAlloctorops);
        CamOsAtomicIncReturn(&pMVar1->allocator_cnt);
    }
    return pstAllocator;
}

vdisp_allocation_t *VDISP_CUSTOM_ALLOCATOR_Bufinfo2allocation(MI_SYS_BufInfo_t *bufinfo)
{
    int iVar1;
    vdisp_allocation_t *pvVar2;
    phys_addr_t phys[3];

    iVar1 = _MI_VDISP_IMPL_IsSupBufInfo(bufinfo);
    pvVar2 = NULL;
    if (iVar1 != 0)
    {
        iVar1 = _MI_VDISP_IMPL_GetBufPlaneNum(bufinfo->stFrameData.ePixelFormat);
        phys[0] = (phys_addr_t)bufinfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[1];
        phys[1] = *(phys_addr_t *)bufinfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride;
        phys[2] = bufinfo->stFrameDataMultiPlane.stSubPlanes[0].ePhySignalType;
        return _VDISP_CUSTOM_ALLOCATOR_FindAllocation(phys,iVar1);
    }
    return pvVar2;
}
