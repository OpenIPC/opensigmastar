#ifndef _MI_SYS_MMA_HEAP_IMPL_H_
#define _MI_SYS_MMA_HEAP_IMPL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_chunk_impl.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include <linux/types.h>

struct mi_sys_mma_buf_allocation_s
{
    long unsigned int offset_in_heap[4];
    long unsigned int length;
    struct mi_sys_mma_allocator_s *pstMMAAllocator;
    MI_SYS_BufferAllocation_t stdBufAllocation;
    struct CamOsHListNode_t hentry;
    long unsigned int kern_vmap_ptr[4];
    long unsigned int user_map_ptr[4];
    unsigned char padding[8];
    char bufCnt;
    long unsigned int u32AddSize_before;
    long unsigned int u32AddSize_after;
    bool bMmuMap;
};

typedef struct mi_sys_mma_buf_allocation_s mi_sys_mma_buf_allocation_t;

struct MMU_MMA_PA_Slice_s
{
    struct CamOsListHead_t list;
    long unsigned int phy_addr;
    int current_mmu_index;
    bool bMmuDelayUnMmap;
};

typedef struct MMU_MMA_PA_Slice_s MMU_MMA_PA_Slice_t;

struct mi_sys_mma_mmu_info_s
{
    short unsigned int first_entry;
    unsigned int real_entry_num;
    int free_list_length;
    struct CamOsListHead_t free_mmu_pa_slice_list;
    MMU_MMA_PA_Slice_t mmu_pa_slices[1024];
    CamOsAtomic_t mmu_va_entry_refcnt[1024];
    MMU_MMA_PA_Slice_t *mmu_va2pa_map[1024];
    int miu_block_id;
};

typedef struct mi_sys_mma_mmu_info_s mi_sys_mma_mmu_info_t;

struct mi_sys_mma_allocator_s
{
    struct CamOsListHead_t list;
    unsigned int u32MagicNumber;
    long unsigned int length;
    long long unsigned int heap_base_cpu_bus_addr;
    long long unsigned int mmu_start_addr;
    mi_sys_chunk_mgr_t chunk_mgr;
    mi_sys_Allocator_t stdAllocator;
    char heap_name[32];
    CamOsTsem_t semlock;
    struct CamOsListHead_t children_list;
    bool bEnableMmu;
    mi_sys_mma_mmu_info_t *pstMmaMmuInfo;
    struct mi_sys_mma_allocator_s *pstFatherMmaAllocator;
};

typedef struct mi_sys_mma_allocator_s mi_sys_mma_allocator_t;

MI_U16 mi_sys_mma_GetPageMode(void);

MI_SYS_BufferAllocation_t *mi_sys_alloc_from_mma_allocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_U64 u64Private);

MI_SYS_BufferAllocation_t *mi_sys_mma_find_allocation_by_pa(long unsigned int phy_addr);

mi_sys_mma_allocator_t *mi_sys_mma_allocator_create(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length);

MI_S32 mi_sys_mma_allocator_destory(mi_sys_mma_allocator_t *pst_mma_allocator);

MI_S32 mi_sys_mma_exchange_bufinfo(MI_SYS_BufferAllocation_t *pstBufferAllocation, MI_U64 u64Private);

#endif
