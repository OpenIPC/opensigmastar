#include <linux/kernel.h>
#include <linux/bug.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "cam_os_util.h"
#include "cam_os_util_hash.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_vdisp_datatype.h"
#include "mi_vdisp_impl.h"
#include "sub_buf_allocator.h"
#include "vdisp_custom_allocator.h"
#include "vdisp_customer_allocator_usermap.h"

void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);
MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator);
MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator);

#define VDISP_ALLOCATION_MAGIC 0x56445000

static CamOsMemCache_t allocation_memcache;
static CamOsMutex_t allocation_hashtbl_mtx = {{0}};
static CAM_OS_DEFINE_HASHTABLE(allocation_hashtbl, 8);

static inline void _vdisp_add_allocation(vdisp_allocation_t *allocation)
{
    CamOsMutexLock(&allocation_hashtbl_mtx);
    CAM_OS_HASH_ADD(allocation_hashtbl, &allocation->node, allocation->phys[0]);
    CamOsMutexUnlock(&allocation_hashtbl_mtx);
}

static inline void _vdisp_remove_allocation(vdisp_allocation_t *allocation)
{
    CamOsMutexLock(&allocation_hashtbl_mtx);
    CAM_OS_HASH_DEL(&allocation->node);
    CamOsMutexUnlock(&allocation_hashtbl_mtx);
}

static inline vdisp_allocation_t *_vdisp_find_allocation(phys_addr_t *phys, int cnt)
{
    vdisp_allocation_t *allocation;

    CamOsMutexLock(&allocation_hashtbl_mtx);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(allocation_hashtbl, allocation, node, phys[0])
    {
        if (phys[0] == allocation->phys[0] && (cnt == 1 || phys[1] == allocation->phys[1]))
            break;
    }
    CamOsMutexUnlock(&allocation_hashtbl_mtx);
    return allocation;
}

void vdisp_allcator_release(vdisp_allocator_t *allocator)
{
    vdisp_device_t *dev = MI_VDISP_IMPL_GetDevice(allocator->port->u32DevId);

    CamOsAtomicDecReturn(&dev->allocator_cnt);
    CamOsMutexUnlock(&allocator->mtx);
    CamOsMutexDestroy(&allocator->mtx);
    CamOsMemRelease(allocator);
}

atomic_t vdisp_peer_cnt[VDISP_DEV_NUM];

static void vdisp_bufallocation_OnRelease(struct MI_SYS_BufferAllocation_s *thiz)
{
    MI_BOOL bNotCopyPreFrame;
    vdisp_allocation_t *allocation = container_of(thiz, vdisp_allocation_t, sys_allocation);
    vdisp_allocator_t *allocator = allocation->allocator;
    vdisp_device_t *dev;
    vdisp_inputport_t *inputport;

    CamOsMutexLock(&allocator->mtx);
    inputport = container_of(allocator->port, vdisp_inputport_t, inputport);
    dev = MI_VDISP_IMPL_GetDevice(inputport->inputport.u32DevId);
    bNotCopyPreFrame = thiz->stBufInfo.bDrop;
    sba_completeChn(&dev->bufqueue, allocation->subbufhd, inputport->inputport.u32ChnId, inputport, bNotCopyPreFrame);
    _vdisp_remove_allocation(allocation);
    sba_free(&dev->bufqueue, allocation->subbufhd);
    if (allocator->porttype == VDISP_PORT_OUTPUT)
        atomic_dec(&vdisp_peer_cnt[inputport->inputport.u32DevId]);
    CamOsMemCacheFree(&allocation_memcache, allocation);
    allocator->allocation_cnt--;
    if (allocator->allocation_cnt == 0 && allocator->breleased)
        vdisp_allcator_release(allocator);
    else
        CamOsMutexUnlock(&allocator->mtx);
}

static void *vdisp_bufallocation_map_user(struct MI_SYS_BufferAllocation_s *thiz)
{
    vdisp_allocation_t *allocation = container_of(thiz, vdisp_allocation_t, sys_allocation);
    vdisp_allocator_t *allocator = allocation->allocator;
    void *va;
    int total_len;
    MI_SYS_BufInfo_t *bufinfo;

    CamOsMutexLock(&allocator->mtx);
    bufinfo = MI_VDISP_IMPL_GetBufInfoFromBufhead(allocation->subbufhd->buf);
    BUG_ON(!bufinfo);
    total_len = MI_VDISP_IMPL_GetBufsizeFromBufinfo(bufinfo);
    BUG_ON(!total_len);
    va = vdisp_map_usr(bufinfo->stFrameData.phyAddr[0], total_len);
    if (va)
        va += allocation->phys[0] - (phys_addr_t)bufinfo->stFrameData.phyAddr[0];
    CamOsMutexUnlock(&allocator->mtx);
    return va;
}

static void vdisp_bufallocation_unmap_user(struct MI_SYS_BufferAllocation_s *thiz)
{
    vdisp_allocation_t *allocation = container_of(thiz, vdisp_allocation_t, sys_allocation);
    vdisp_allocator_t *allocator = allocation->allocator;
    MI_SYS_BufInfo_t *bufinfo;

    CamOsMutexLock(&allocator->mtx);
    bufinfo = MI_VDISP_IMPL_GetBufInfoFromBufhead(allocation->subbufhd->buf);
    BUG_ON(!bufinfo);
    vdisp_unmap_usr(bufinfo->stFrameData.phyAddr[0]);
    CamOsMutexUnlock(&allocator->mtx);
}

static void *vdisp_bufallocation_vmap_kern(struct MI_SYS_BufferAllocation_s *thiz)
{
    vdisp_allocation_t *allocation = container_of(thiz, vdisp_allocation_t, sys_allocation);
    MI_SYS_BufInfo_t *bufinfo;
    vdisp_allocator_t *allocator = allocation->allocator;

    if (thiz->stBufInfo.eBufType != E_MI_SYS_BUFDATA_FRAME)
        return NULL;
    CamOsMutexLock(&allocator->mtx);
    bufinfo = MI_VDISP_IMPL_GetBufInfoFromBufhead(allocation->subbufhd->buf);
    BUG_ON(!bufinfo);
    if (allocation->kern_vmap_ptr)
    {
        CamOsMutexUnlock(&allocator->mtx);
        return allocation->kern_vmap_ptr;
    }
    allocation->kern_vmap_ptr = mi_sys_Vmap(bufinfo->stFrameData.phyAddr[0], bufinfo->stFrameData.u32BufSize, TRUE);
    CamOsMutexUnlock(&allocator->mtx);
    return allocation->kern_vmap_ptr;
}

static void vdisp_bufallocation_vunmap_kern(struct MI_SYS_BufferAllocation_s *thiz)
{
    vdisp_allocation_t *allocation = container_of(thiz, vdisp_allocation_t, sys_allocation);
    vdisp_allocator_t *allocator = allocation->allocator;

    if (thiz->stBufInfo.eBufType != E_MI_SYS_BUFDATA_FRAME)
        return;
    CamOsMutexLock(&allocator->mtx);
    mi_sys_UnVmap(allocation->kern_vmap_ptr);
    allocation->kern_vmap_ptr = NULL;
    CamOsMutexUnlock(&allocator->mtx);
}

static buf_allocation_ops_t vdisp_bufallcops = {
    .OnRef = generic_allocation_on_ref,
    .OnUnref = generic_allocation_on_unref,
    .OnRelease = vdisp_bufallocation_OnRelease,
    .map_user = vdisp_bufallocation_map_user,
    .unmap_user = vdisp_bufallocation_unmap_user,
    .vmap_kern = vdisp_bufallocation_vmap_kern,
    .vunmap_kern = vdisp_bufallocation_vunmap_kern,
};

static MI_S32 vdisp_allocator_OnRelease(struct mi_sys_Allocator_s *thiz)
{
    vdisp_allocator_t *allocator = container_of(thiz, vdisp_allocator_t, sys_allocator);

    CamOsMutexLock(&allocator->mtx);
    allocator->breleased = 1;
    if (allocator->allocation_cnt == 0)
        vdisp_allcator_release(allocator);
    else
        CamOsMutexUnlock(&allocator->mtx);
    return 0;
}

static MI_SYS_BufferAllocation_t *vdisp_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *stBufConfig)
{
    vdisp_allocator_t *allocator = container_of(pstAllocator, vdisp_allocator_t, sys_allocator);
    vdisp_allocation_t *allocation;
    MI_SYS_BufferAllocation_t *ret = NULL;
    vdisp_device_t *dev = NULL;
    vdisp_inputport_t *inputport;
    sba_subbufhead_t *subbufhd;
    MI_SYS_BufInfo_t *bufinfo;

    if (stBufConfig->eBufType != E_MI_SYS_BUFDATA_FRAME)
        return NULL;
    CamOsMutexLock(&allocator->mtx);
    if (allocator->breleased)
        goto out;
    inputport = container_of(allocator->port, vdisp_inputport_t, inputport);
    dev = MI_VDISP_IMPL_GetDevice(allocator->port->u32DevId);
    if (inputport->sub_buf_id < 0)
        goto out;
    allocation = CamOsMemCacheAlloc(&allocation_memcache);
    if (!allocation)
        goto out;
    memset(allocation, 0, sizeof(*allocation));
    subbufhd = sba_alloc(&dev->bufqueue, inputport->sub_buf_id, stBufConfig->u64TargetPts, inputport->attr.s32IsFreeRun ? 1 : 0);
    if (!subbufhd)
    {
        CamOsMemCacheFree(&allocation_memcache, allocation);
        goto out;
    }
    allocator->allocation_cnt++;
    if (allocator->porttype == VDISP_PORT_OUTPUT)
        atomic_inc(&vdisp_peer_cnt[inputport->inputport.u32DevId]);
    allocation->magic = VDISP_ALLOCATION_MAGIC;
    allocation->allocator = allocator;
    allocation->subbufhd = subbufhd;
    ret = &allocation->sys_allocation;
    generic_allocation_init(ret, &vdisp_bufallcops);
    bufinfo = &ret->stBufInfo;
    MI_VDISP_IMPL_InitBufInfoFromSubBuf(bufinfo, subbufhd, stBufConfig->u64TargetPts);
    allocation->phys[0] = bufinfo->stFrameData.phyAddr[0];
    allocation->phys[1] = bufinfo->stFrameData.phyAddr[1];
    allocation->phys[2] = bufinfo->stFrameData.phyAddr[2];
    _vdisp_add_allocation(allocation);
out:
    CamOsMutexUnlock(&allocator->mtx);
    if (!ret && dev)
        sba_dump_bufQ(&dev->bufqueue);
    return ret;
}

static int vdisp_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    return 0x7fffffff;
}

static buf_allocator_ops_t vdisp_alloctorops = {
    .OnRef = generic_allocator_on_ref,
    .OnUnref = generic_allocator_on_unref,
    .OnRelease = vdisp_allocator_OnRelease,
    .alloc = vdisp_allocator_alloc,
    .suit_bufconfig = vdisp_allocator_suit_bufconfig,
};

int vdisp_allcator_init(void)
{
    CamOsRet_e eRet;

    eRet = CamOsMemCacheCreate(&allocation_memcache, "vdispallocation-cache", sizeof(vdisp_allocation_t), 1);
    if (eRet != CAM_OS_OK)
        CAM_OS_HASH_INIT(allocation_hashtbl);
    return eRet;
}

void vdisp_allcator_deinit(void)
{
    CamOsMemCacheDestroy(&allocation_memcache);
}

vdisp_allocator_t *vdisp_allcator_create(vdisp_port_type_e porttype, MI_SYS_ChnPort_t *port)
{
    vdisp_device_t *dev = MI_VDISP_IMPL_GetDevice(port->u32DevId);
    vdisp_allocator_t *allocator;

    allocator = CamOsMemAlloc(sizeof(*allocator));
    if (allocator)
    {
        allocator->porttype = porttype;
        allocator->port = port;
        CamOsMutexInit(&allocator->mtx);
        allocator->breleased = 0;
        allocator->allocation_cnt = 0;
        generic_allocator_init(&allocator->sys_allocator, &vdisp_alloctorops);
        CamOsAtomicIncReturn(&dev->allocator_cnt);
    }
    return allocator;
}

vdisp_allocation_t *vdisp_bufinfo2allocation(MI_SYS_BufInfo_t *bufinfo)
{
    int cnt;
    vdisp_allocation_t *allocation;
    phys_addr_t phys[3];

    if (!MI_VDISP_IMPL_IsSupBufInfo(bufinfo))
        return NULL;
    cnt = MI_VDISP_IMPL_GetBufPlaneNum(bufinfo->stFrameData.ePixelFormat);
    phys[0] = bufinfo->stFrameData.phyAddr[0];
    phys[1] = bufinfo->stFrameData.phyAddr[1];
    phys[2] = bufinfo->stFrameData.phyAddr[2];
    allocation = _vdisp_find_allocation(phys, cnt);
    return allocation;
}
