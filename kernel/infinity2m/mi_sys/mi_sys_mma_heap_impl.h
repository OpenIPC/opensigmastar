#ifndef _MI_SYS_MMA_HEAP_IMPL_H_
#define _MI_SYS_MMA_HEAP_IMPL_H_

#include "cam_os_wrapper.h"
#include "mi_sys_chunk_impl.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

struct mi_sys_mma_allocator_s;
struct CamOsHListNode_t;
struct CamOsListHead_t;

struct mi_sys_mma_buf_allocation_s
{
    long unsigned int offset_in_heap;
    long unsigned int length;
    struct mi_sys_mma_allocator_s *pstMMAAllocator;
    MI_SYS_BufferAllocation_t stdBufAllocation;
    struct CamOsHListNode_t hentry;
    char *kern_vmap_ptr;
    unsigned char padding[8];
    void *pOwner; /* the client of MI_SYS_MMA_Alloc, NULL: none */
};

typedef struct mi_sys_mma_buf_allocation_s mi_sys_mma_buf_allocation_t;

struct MMU_MMA_PA_Slice_s
{
    struct CamOsListHead_t list;
    long unsigned int phy_addr;
    int current_mmu_index;
};

typedef struct MMU_MMA_PA_Slice_s MMU_MMA_PA_Slice_t;

struct mi_sys_mma_allocator_s
{
    struct CamOsListHead_t list;
    unsigned int u32MagicNumber;
    long unsigned int length;
    short unsigned int first_entry;
    long long unsigned int heap_base_cpu_bus_addr;
    long long unsigned int mmu_start_addr;
    mi_sys_chunk_mgr_t chunk_mgr;
    mi_sys_Allocator_t stdAllocator;
    char heap_name[32];
    CamOsTsem_t semlock;
    struct CamOsListHead_t children_list;
    unsigned int real_entry_num;
    MMU_MMA_PA_Slice_t mmu_pa_slices[512];
    struct CamOsListHead_t free_mmu_pa_slice_list;
    int free_list_length;
    CamOsAtomic_t mmu_va_entry_refcnt[512];
    MMU_MMA_PA_Slice_t *mmu_va2pa_map[512];
};

typedef struct mi_sys_mma_allocator_s mi_sys_mma_allocator_t;

MI_SYS_BufferAllocation_t *mi_sys_alloc_from_mma_allocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig);

MI_SYS_BufferAllocation_t *mi_sys_mma_find_allocation_by_pa(long unsigned int phy_addr);

void mi_sys_mma_set_owner(MI_SYS_BufferAllocation_t *pstAllocation, void *pOwner);

MI_SYS_BufferAllocation_t *mi_sys_mma_disown(void *pOwner);

mi_sys_mma_allocator_t *mi_sys_mma_allocator_create(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length);

#endif
