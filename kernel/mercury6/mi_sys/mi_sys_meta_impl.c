#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_meta_impl.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_debug.h"

#define __MI_SYS_META_ALLOCATOR_MAGIC_NUM__ 0x4d455441

#define MI_SYS_META_DATA_SIZE_MAX 256
#define MI_SYS_META_POOL_SIZE     (32 * 1024)

MI_S32 mi_sys_meta_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private);
MI_S32 mi_sys_meta_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private);
mi_sys_Allocator_t *mi_sys_meta_allocator_create(void);
static inline void mi_sys_meta_allocator_free(mi_sys_meta_allocator_t *pst_meta_allocator, mi_sys_meta_buf_allocation_t *pst_meta_allocation);
MI_SYS_BufferAllocation_t *mi_sys_meta_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);
inline int mi_sys_meta_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig);
MI_S32 mi_sys_meta_allocator_on_release(struct mi_sys_Allocator_s *pstAllocator);
void mi_sys_meta_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation);
static inline void *mi_sys_meta_allocator_map_usr(mi_sys_meta_allocator_t *pst_meta_allocator, mi_sys_meta_buf_allocation_t *pst_meta_allocation);
static inline void mi_sys_meta_allocator_unmap_usr(mi_sys_meta_allocator_t *pst_meta_allocator, mi_sys_meta_buf_allocation_t *pst_meta_allocation);
void *mi_sys_meta_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation);
inline void mi_sys_meta_allocation_unmap_user(MI_SYS_BufferAllocation_t *pstAllocation);
inline void *mi_sys_meta_allocation_on_map_kern(MI_SYS_BufferAllocation_t *pstAllocation);
inline void mi_sys_meta_allocation_on_unmap_kern(MI_SYS_BufferAllocation_t *pstAllocation);
mi_sys_Allocator_t *mi_sys_get_global_meta_allocator(void);

CamOsMemCache_t g_miSysMetaAllocationCachep;

buf_allocator_ops_t meta_allocator_ops = {
    .OnRef = generic_allocator_on_ref,
    .OnUnref = generic_allocator_on_unref,
    .OnRelease = mi_sys_meta_allocator_on_release,
    .alloc = mi_sys_meta_allocator_alloc,
    .suit_bufconfig = mi_sys_meta_allocator_suit_bufconfig,
};

buf_allocation_ops_t meta_allocation_ops = {
    .OnRef = generic_allocation_on_ref,
    .OnUnref = generic_allocation_on_unref,
    .OnRelease = mi_sys_meta_allocation_on_release,
    .map_user = mi_sys_meta_allocation_map_user,
    .unmap_user = mi_sys_meta_allocation_unmap_user,
    .vmap_kern = mi_sys_meta_allocation_on_map_kern,
    .vunmap_kern = mi_sys_meta_allocation_on_unmap_kern,
};

MI_S32 mi_sys_meta_allocator_proc_dump_attr(MI_SYS_DEBUG_HANDLE_t handle, void *private)
{
    mi_sys_meta_allocator_t *pst_meta_allocator;
    mi_sys_Allocator_t *pstAllocator;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *pos_2;
    mi_sys_meta_buf_allocation_t *pst_meta_allocation;
    unsigned int total_free_allocation = 0;

    handle.OnPrintOut(handle, "===================  start meta_info  ================================\n");

    pstAllocator = mi_sys_get_global_meta_allocator();
    pst_meta_allocator = container_of(pstAllocator, mi_sys_meta_allocator_t, stdAllocator);

    CamOsTsemDown(&pst_meta_allocator->semlock);
    CAM_OS_LIST_FOR_EACH(pos_2, &pst_meta_allocator->list_of_free_allocations)
    {
        pst_meta_allocation = container_of(pos_2, mi_sys_meta_buf_allocation_t, list_in_free_list);
        MI_SYS_BUG_ON(69, !pst_meta_allocation);
        total_free_allocation++;
    }
    handle.OnPrintOut(handle, "basic info:\n");
    handle.OnPrintOut(handle, "each meta data size:%d    total_count_with_metadatasize  %d    total_free_count_with_metadatasize:%u\n",
                      MI_SYS_META_DATA_SIZE_MAX, MI_SYS_META_POOL_SIZE / MI_SYS_META_DATA_SIZE_MAX, total_free_allocation);
    CamOsTsemUp(&pst_meta_allocator->semlock);

    handle.OnPrintOut(handle, "meta info :\n");
    handle.OnPrintOut(handle, "ref_cnt=%d  \n", CamOsAtomicRead(&pstAllocator->ref_cnt));

    CamOsTsemDown(&pst_meta_allocator->semlock);
    handle.OnPrintOut(handle, "each allocation info:\n");
    handle.OnPrintOut(handle, "offset_in_pool   length    phy_addr       va_in_kern        real_used_flag\n");
    CAM_OS_LIST_FOR_EACH(pos, &pst_meta_allocator->list_of_all_allocations)
    {
        pst_meta_allocation = container_of(pos, mi_sys_meta_buf_allocation_t, list_in_all_list);
        handle.OnPrintOut(handle, "0x%lx        0x%lx         0x%llx      %p             ",
                          pst_meta_allocation->offset_in_pool, pst_meta_allocation->length,
                          pst_meta_allocation->cpu_bus_addr, pst_meta_allocation->va_in_kern);
        if (CAM_OS_LIST_EMPTY(&pst_meta_allocation->list_in_free_list))
            handle.OnPrintOut(handle, "1\n");
        else
            handle.OnPrintOut(handle, "0\n");
    }
    CamOsTsemUp(&pst_meta_allocator->semlock);

    handle.OnPrintOut(handle, "===================  end meta_info  ================================\n");
    return MI_SUCCESS;
}

MI_S32 mi_sys_meta_allocator_proc_exec_cmd(MI_SYS_DEBUG_HANDLE_t handle, allocator_echo_cmd_info_t *cmd_info, void *private)
{
    mi_sys_meta_allocator_t *pst_meta_allocator = (mi_sys_meta_allocator_t *)private;
    struct CamOsListHead_t *pos;
    mi_sys_meta_buf_allocation_t *pst_meta_allocation;
    unsigned long curr_offset = 0;
    MI_U32 target_offset = cmd_info->offset;
    MI_U32 target_length = cmd_info->length;
    struct file *fp;
    mm_segment_t old_fs;
    MI_S32 ret;

    if (target_offset >= MI_SYS_META_POOL_SIZE || target_offset + target_length > MI_SYS_META_POOL_SIZE)
    {
        DBG_ERR(124, "invalid offset or length,offset=%u,length=%u   max_offset=%u\n",
                target_offset, target_length, MI_SYS_META_POOL_SIZE);
        return E_MI_ERR_FAILED;
    }

    if (cmd_info->dir_name[cmd_info->dir_size - 1] == '/')
        sprintf(cmd_info->dir_name + cmd_info->dir_size, "meta__%u__%u.bin", target_offset, target_length);
    else
        sprintf(cmd_info->dir_name + cmd_info->dir_size, "/meta__%u__%u.bin", target_offset, target_length);
    printk("dir_and_file_name  is %s\n", cmd_info->dir_name);

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    fp = filp_open(cmd_info->dir_name, O_WRONLY | O_CREAT | O_TRUNC, 0777);
    if (IS_ERR(fp))
    {
        set_fs(old_fs);
        return E_MI_ERR_FAILED;
    }

    CamOsTsemDown(&pst_meta_allocator->semlock);
    CAM_OS_LIST_FOR_EACH(pos, &pst_meta_allocator->list_of_all_allocations)
    {
        pst_meta_allocation = container_of(pos, mi_sys_meta_buf_allocation_t, list_in_all_list);
        BUG_ON(pst_meta_allocation->offset_in_pool != curr_offset);
        if (target_offset >= curr_offset && target_offset <= curr_offset + pst_meta_allocation->length)
        {
            if (target_offset + target_length <= curr_offset + pst_meta_allocation->length)
            {
                ret = vfs_write(fp, pst_meta_allocation->va_in_kern + (target_offset - curr_offset), target_length, &fp->f_pos);
                CamOsTsemUp(&pst_meta_allocator->semlock);
                set_fs(old_fs);
                if (ret != target_length)
                {
                    DBG_ERR(165, "fail   ret=0x%x, length=0x%x\n", ret, target_length);
                    filp_close(fp, NULL);
                    return E_MI_ERR_FAILED;
                }
                BUG_ON(fp->f_pos != cmd_info->length);
                filp_close(fp, NULL);
                return MI_SUCCESS;
            }
            else
            {
                ret = vfs_write(fp, pst_meta_allocation->va_in_kern + (target_offset - curr_offset),
                                curr_offset + pst_meta_allocation->length - target_offset, &fp->f_pos);
                if (ret != curr_offset + pst_meta_allocation->length - target_offset)
                {
                    DBG_ERR(186, "fail   ret=0x%x, this length=0x%x\n", ret,
                            curr_offset + pst_meta_allocation->length - target_offset);
                    CamOsTsemUp(&pst_meta_allocator->semlock);
                    set_fs(old_fs);
                    filp_close(fp, NULL);
                    return E_MI_ERR_FAILED;
                }
                target_length -= ret;
                target_offset += ret;
            }
        }
        curr_offset += pst_meta_allocation->length;
    }
    CamOsTsemUp(&pst_meta_allocator->semlock);
    set_fs(old_fs);
    filp_close(fp, NULL);
    DBG_ERR(206, "error,fail,should not return from here\n");
    return E_MI_ERR_FAILED;
}

mi_sys_Allocator_t *mi_sys_meta_allocator_create(void)
{
    int ret;
    mi_sys_meta_allocator_t *pst_meta_allocator;
    mi_sys_meta_buf_allocation_t *pst_meta_allocation;
    unsigned long offset_in_pool;
    MI_PHY u64MiuAddr = 0;
    void *pVirAddr;
    mi_sys_AllocatorProcfsOps_t Ops;

    DBG_INFO(227, "%s:%d \n", __FUNCTION__, 227);

    pst_meta_allocator = CamOsMemAlloc(sizeof(mi_sys_meta_allocator_t));
    if (!pst_meta_allocator)
    {
        DBG_ERR(231, " fail\n");
        return NULL;
    }

    generic_allocator_init(&pst_meta_allocator->stdAllocator, &meta_allocator_ops);
    pst_meta_allocator->u32MagicNumber = __MI_SYS_META_ALLOCATOR_MAGIC_NUM__;
    CAM_OS_INIT_LIST_HEAD(&pst_meta_allocator->list_of_free_allocations);
    CAM_OS_INIT_LIST_HEAD(&pst_meta_allocator->list_of_all_allocations);
    CamOsTsemInit(&pst_meta_allocator->semlock, 1);

    MI_SYS_IMPL_MmaAlloc(NULL, (MI_U8 *)"metaData", MI_SYS_META_POOL_SIZE, &u64MiuAddr);
    if (!u64MiuAddr)
    {
        DBG_ERR(248, "mma alloc fail\n");
        goto failed_n_free;
    }

    pVirAddr = MI_SYS_IMPL_Vmap(u64MiuAddr, MI_SYS_META_POOL_SIZE, TRUE);
    if (!pVirAddr)
    {
        DBG_ERR(256, "Vmap fail\n");
        goto failed_n_free;
    }
    MI_SYS_IMPL_FlushInvCache(pVirAddr, MI_SYS_META_POOL_SIZE);

    pst_meta_allocator->pKernVaBase = pVirAddr;
    pst_meta_allocator->u64MetaPhy = u64MiuAddr;

    for (offset_in_pool = 0; offset_in_pool < MI_SYS_META_POOL_SIZE; offset_in_pool += MI_SYS_META_DATA_SIZE_MAX)
    {
        pst_meta_allocation = CamOsMemCacheAlloc(&g_miSysMetaAllocationCachep);
        if (!pst_meta_allocation)
        {
            DBG_ERR(269, " fail\n");
            MI_SYS_IMPL_FlushInvCache(pVirAddr, MI_SYS_META_POOL_SIZE);
            MI_SYS_IMPL_UnVmap(pVirAddr);
            goto failed_n_free;
        }
        pst_meta_allocation->length = MI_SYS_META_DATA_SIZE_MAX;
        pst_meta_allocation->cpu_bus_addr = MI_SYS_IMPL_Miu2Cpu_BusAddr(pst_meta_allocator->u64MetaPhy) + offset_in_pool;
        pst_meta_allocation->pstmetaAllocator = pst_meta_allocator;
        pst_meta_allocation->offset_in_pool = offset_in_pool;
        pst_meta_allocation->va_in_kern = pVirAddr + offset_in_pool;
        CAM_OS_LIST_ADD_TAIL(&pst_meta_allocation->list_in_all_list, &pst_meta_allocator->list_of_all_allocations);
        CAM_OS_LIST_ADD_TAIL(&pst_meta_allocation->list_in_free_list, &pst_meta_allocator->list_of_free_allocations);
    }

    Ops.OnDumpAllocatorAttr = mi_sys_meta_allocator_proc_dump_attr;
    Ops.OnAllocatorExecCmd = mi_sys_meta_allocator_proc_exec_cmd;
    ret = mi_sys_allocator_proc_create((MI_U8 *)"meta", &Ops, pst_meta_allocator);
    MI_SYS_BUG_ON(287, ret != MI_SUCCESS);

    return &pst_meta_allocator->stdAllocator;

failed_n_free:
    if (u64MiuAddr)
        MI_SYS_IMPL_MmaFree(u64MiuAddr);

    while (!CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_all_allocations))
    {
        pst_meta_allocation = CAM_OS_LIST_FIRST_ENTRY(&pst_meta_allocator->list_of_all_allocations,
                                                      mi_sys_meta_buf_allocation_t, list_in_all_list);
        CAM_OS_LIST_DEL(&pst_meta_allocation->list_in_all_list);
        CamOsMemCacheFree(&g_miSysMetaAllocationCachep, pst_meta_allocation);
    }
    CamOsMemRelease(pst_meta_allocator);

    DBG_ERR(313, " fail\n");
    return NULL;
}

static inline void mi_sys_meta_allocator_free(mi_sys_meta_allocator_t *pst_meta_allocator, mi_sys_meta_buf_allocation_t *pst_meta_allocation)
{
    MI_SYS_BUG_ON(323, !pst_meta_allocation);

    mi_sys_buf_mgr_user_unmap(pst_meta_allocation, TRUE);

    CamOsTsemDown(&pst_meta_allocator->semlock);
    CAM_OS_LIST_ADD_TAIL(&pst_meta_allocation->list_in_free_list, &pst_meta_allocator->list_of_free_allocations);
    CamOsTsemUp(&pst_meta_allocator->semlock);

    pst_meta_allocator->stdAllocator.ops->OnUnref(&pst_meta_allocator->stdAllocator);
}

MI_SYS_BufferAllocation_t *mi_sys_meta_allocator_alloc(mi_sys_Allocator_t *pstAllocator, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    mi_sys_meta_buf_allocation_t *pst_meta_allocation = NULL;
    mi_sys_meta_allocator_t *pst_meta_allocator;
    MI_PHY PhyAddr;

    DBG_INFO(345, "%s %d \n", __FUNCTION__, 345);
    MI_SYS_BUG_ON(346, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(347, !pstBufConfig);

    pst_meta_allocator = container_of(pstAllocator, mi_sys_meta_allocator_t, stdAllocator);
    MI_SYS_BUG_ON(350, pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    if (pstBufConfig->eBufType != E_MI_SYS_BUFDATA_META)
    {
        DBG_ERR(354, " fail\n");
        return NULL;
    }

    if (pstBufConfig->stMetaCfg.u32Size > MI_SYS_META_DATA_SIZE_MAX)
    {
        DBG_ERR(360, " fail\n");
        return NULL;
    }

    CamOsTsemDown(&pst_meta_allocator->semlock);
    if (!CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_free_allocations))
    {
        pst_meta_allocation = CAM_OS_LIST_FIRST_ENTRY(&pst_meta_allocator->list_of_free_allocations,
                                                      mi_sys_meta_buf_allocation_t, list_in_free_list);
        CAM_OS_LIST_DEL_INIT(&pst_meta_allocation->list_in_free_list);
    }
    CamOsTsemUp(&pst_meta_allocator->semlock);

    if (!pst_meta_allocation)
    {
        DBG_ERR(381, " fail\n");
        return NULL;
    }

    DBG_INFO(384, "%s %d will init meta_allocation_ops\n", __FUNCTION__, 384);
    generic_allocation_init(&pst_meta_allocation->stdBufAllocation, &meta_allocation_ops);

    PhyAddr = mi_sys_Cpu2Miu_BusAddr(pst_meta_allocation->cpu_bus_addr);
    mi_sys_buf_mgr_fill_bufinfo(&pst_meta_allocation->stdBufAllocation.stBufInfo, pstBufConfig, NULL, &PhyAddr, 1);

    MI_SYS_BUG_ON(390, CamOsAtomicRead(&pst_meta_allocation->stdBufAllocation.ref_cnt) != 0);
    pstAllocator->ops->OnRef(pstAllocator);

    return &pst_meta_allocation->stdBufAllocation;
}

inline int mi_sys_meta_allocator_suit_bufconfig(mi_sys_Allocator_t *pstAllocator, MI_SYS_BufConf_t *pstBufConfig)
{
    mi_sys_meta_allocator_t *pst_meta_allocator;

    MI_SYS_BUG_ON(401, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    MI_SYS_BUG_ON(402, !pstBufConfig);

    pst_meta_allocator = container_of(pstAllocator, mi_sys_meta_allocator_t, stdAllocator);
    MI_SYS_BUG_ON(406, pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    if (pstBufConfig->eBufType == E_MI_SYS_BUFDATA_META && pstBufConfig->stMetaCfg.u32Size <= MI_SYS_META_DATA_SIZE_MAX)
        return 10000;

    return INT_MIN;
}

MI_S32 mi_sys_meta_allocator_on_release(struct mi_sys_Allocator_s *pstAllocator)
{
    mi_sys_meta_allocator_t *pst_meta_allocator;
    mi_sys_meta_buf_allocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(422, !pstAllocator || pstAllocator->u32MagicNumber != __MI_SYS_ALLOCATOR_MAGIC_NUM__);
    pst_meta_allocator = container_of(pstAllocator, mi_sys_meta_allocator_t, stdAllocator);
    MI_SYS_BUG_ON(424, !pst_meta_allocator || pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    CamOsTsemDown(&pst_meta_allocator->semlock);

    MI_SYS_BUG_ON(428, CamOsAtomicRead(&pst_meta_allocator->stdAllocator.ref_cnt));

    while (!CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_all_allocations))
    {
        pst_meta_allocation = CAM_OS_LIST_FIRST_ENTRY(&pst_meta_allocator->list_of_all_allocations,
                                                      mi_sys_meta_buf_allocation_t, list_in_all_list);
        MI_SYS_BUG_ON(435, CAM_OS_LIST_EMPTY(&pst_meta_allocation->list_in_free_list));
        CAM_OS_LIST_DEL(&pst_meta_allocation->list_in_all_list);
        CAM_OS_LIST_DEL(&pst_meta_allocation->list_in_free_list);
        MI_SYS_POISON_MEM(440, pst_meta_allocation);
        CamOsMemCacheFree(&g_miSysMetaAllocationCachep, pst_meta_allocation);
    }

    MI_SYS_BUG_ON(443, !CAM_OS_LIST_EMPTY(&pst_meta_allocator->list_of_free_allocations));

    if (pst_meta_allocator->pKernVaBase)
    {
        MI_SYS_IMPL_FlushInvCache(pst_meta_allocator->pKernVaBase, MI_SYS_META_POOL_SIZE);
        MI_SYS_IMPL_UnVmap(pst_meta_allocator->pKernVaBase);
    }
    if (pst_meta_allocator->u64MetaPhy)
        MI_SYS_IMPL_MmaFree(pst_meta_allocator->u64MetaPhy);

    CamOsTsemUp(&pst_meta_allocator->semlock);

    MI_SYS_POISON_MEM(457, pst_meta_allocator);
    CamOsMemRelease(pst_meta_allocator);
    return MI_SUCCESS;
}

void mi_sys_meta_allocation_on_release(MI_SYS_BufferAllocation_t *pst_allocation)
{
    mi_sys_meta_buf_allocation_t *pst_meta_allocation;
    mi_sys_meta_allocator_t *pst_meta_allocator;

    MI_SYS_BUG_ON(467, !pst_allocation);
    MI_SYS_BUG_ON(468, CamOsAtomicRead(&pst_allocation->ref_cnt));

    pst_meta_allocation = container_of(pst_allocation, mi_sys_meta_buf_allocation_t, stdBufAllocation);
    pst_meta_allocator = pst_meta_allocation->pstmetaAllocator;

    MI_SYS_BUG_ON(474, !pst_meta_allocator || pst_meta_allocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    mi_sys_meta_allocator_free(pst_meta_allocator, pst_meta_allocation);
}

static inline void *mi_sys_meta_allocator_map_usr(mi_sys_meta_allocator_t *pst_meta_allocator, mi_sys_meta_buf_allocation_t *pst_meta_allocation)
{
    int ret;
    void *user_map_ptr;
    MI_PHY cpu_bus_addr;
    int len;

    MI_SYS_BUG_ON(487, !pst_meta_allocation);

    CamOsTsemDown(&pst_meta_allocator->semlock);
    cpu_bus_addr = pst_meta_allocation->cpu_bus_addr;
    len = pst_meta_allocation->length;
    ret = mi_sys_buf_mgr_user_map(cpu_bus_addr, len, &user_map_ptr, pst_meta_allocation, 3);
    CamOsTsemUp(&pst_meta_allocator->semlock);

    if (ret)
    {
        DBG_ERR(498, " fail\n");
        return NULL;
    }

    return user_map_ptr;
}

static inline void mi_sys_meta_allocator_unmap_usr(mi_sys_meta_allocator_t *pst_meta_allocator, mi_sys_meta_buf_allocation_t *pst_meta_allocation)
{
    MI_SYS_BUG_ON(508, !pst_meta_allocation);
}

void *mi_sys_meta_allocation_map_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_meta_buf_allocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(515, !pstAllocation);
    pst_meta_allocation = container_of(pstAllocation, mi_sys_meta_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(517, !pst_meta_allocation->pstmetaAllocator || pst_meta_allocation->pstmetaAllocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    return mi_sys_meta_allocator_map_usr(pst_meta_allocation->pstmetaAllocator, pst_meta_allocation);
}

inline void mi_sys_meta_allocation_unmap_user(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_meta_buf_allocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(524, !pstAllocation);
    pst_meta_allocation = container_of(pstAllocation, mi_sys_meta_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(526, !pst_meta_allocation->pstmetaAllocator || pst_meta_allocation->pstmetaAllocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    mi_sys_meta_allocator_unmap_usr(pst_meta_allocation->pstmetaAllocator, pst_meta_allocation);
}

inline void *mi_sys_meta_allocation_on_map_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    mi_sys_meta_buf_allocation_t *pst_meta_allocation;

    MI_SYS_BUG_ON(534, !pstAllocation);
    pst_meta_allocation = container_of(pstAllocation, mi_sys_meta_buf_allocation_t, stdBufAllocation);
    MI_SYS_BUG_ON(536, !pst_meta_allocation->pstmetaAllocator || pst_meta_allocation->pstmetaAllocator->u32MagicNumber != __MI_SYS_META_ALLOCATOR_MAGIC_NUM__);

    return pst_meta_allocation->va_in_kern;
}

inline void mi_sys_meta_allocation_on_unmap_kern(MI_SYS_BufferAllocation_t *pstAllocation)
{
    MI_SYS_BUG_ON(543, !pstAllocation);
}

mi_sys_Allocator_t *mi_sys_get_global_meta_allocator(void)
{
    static mi_sys_Allocator_t *g_metadata_allocator = NULL;

    DBG_INFO(551, "%s:%d \n", __FUNCTION__, 551);

    if (g_metadata_allocator)
    {
        DBG_INFO(555, "%s:%d \n", __FUNCTION__, 555);
        return g_metadata_allocator;
    }

    g_metadata_allocator = mi_sys_meta_allocator_create();
    if (!g_metadata_allocator)
    {
        DBG_INFO(566, "%s:%d \n", __FUNCTION__, 566);
        MI_SYS_BUG_ON(567, 1);
    }

    g_metadata_allocator->ops->OnRef(g_metadata_allocator);
    DBG_INFO(570, "%s:%d \n", __FUNCTION__, 570);

    return g_metadata_allocator;
}
