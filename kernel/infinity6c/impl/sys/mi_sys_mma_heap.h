#ifndef _IMPL_SYS_MI_SYS_MMA_HEAP_H_
#define _IMPL_SYS_MI_SYS_MMA_HEAP_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_chunk.h"
#include "mi_sys_datatype.h"
#include <linux/types.h>

struct MI_SYS_Mma_BufAllocation_s
{
    long unsigned int offset_in_heap[8];
    long unsigned int length;
    struct MI_SYS_Mma_Allocator_s *pstMMAAllocator;
    MI_SYS_BufferAllocation_t stdBufAllocation;
    struct CamOsHListNode_t hentry;
    long unsigned int kern_vmap_ptr[8];
    long unsigned int user_map_ptr[8];
    unsigned char padding[8];
    char bufCnt;
    bool bMmuMap;
    long unsigned int real_size;
};

typedef struct MI_SYS_Mma_BufAllocation_s MI_SYS_Mma_BufAllocation_t;

struct MI_SYS_Mma_MmuPaSlice_s
{
    struct CamOsListHead_t list;
    long unsigned int phy_addr;
    int current_mmu_index;
};

typedef struct MI_SYS_Mma_MmuPaSlice_s MI_SYS_Mma_MmuPaSlice_t;

struct MI_SYS_Mma_MmuInfo_s
{
    short unsigned int first_entry;
    unsigned int real_entry_num;
    int free_list_length;
    struct CamOsListHead_t free_mmu_pa_slice_list;
    MI_SYS_Mma_MmuPaSlice_t *pstmmu_pa_slices;
    CamOsAtomic_t *pstmmu_va_entry_refcnt;
    MI_SYS_Mma_MmuPaSlice_t **ppstmmu_va2pa_map;
    int miu_block_id;
};

typedef struct MI_SYS_Mma_MmuInfo_s MI_SYS_Mma_MmuInfo_t;

struct MI_SYS_Mma_Allocator_s
{
    struct CamOsListHead_t list;
    unsigned int u32MagicNumber;
    long unsigned int length;
    long long unsigned int heap_base_cpu_bus_addr;
    long long unsigned int mmu_start_addr;
    MI_SYS_Chunk_Mgr_t chunk_mgr;
    mi_sys_Allocator_t stdAllocator;
    char heap_name[32];
    CamOsTsem_t semlock;
    struct CamOsListHead_t children_list;
    bool bEnableMmu;
    MI_SYS_Mma_MmuInfo_t *pstMmaMmuInfo;
    bool bEnableMmuDebug;
};

typedef struct MI_SYS_Mma_Allocator_s MI_SYS_Mma_Allocator_t;

MI_BOOL MI_SYS_Mma_IsEnableMMU(void);

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_GetMainMmuAllocator(void);

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocFromMmaAllocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private);

MI_SYS_BufferAllocation_t *MI_SYS_Mma_FindAllocationByPa(MI_PHY phy_addr);

MI_PHY MI_SYS_Mma_Pa2Vpa(MI_PHY phyAddr);

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_AllocatorCreate(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length);

MI_S32 MI_SYS_Mma_AllocatorDestory(MI_SYS_Mma_Allocator_t *pst_mma_allocator);

MI_S32 MI_SYS_Mma_ExchangeBufInfo(MI_SYS_BufferAllocation_t *pstBufferAllocation, MI_VIRTx2 v2Private);

MI_U64 MI_SYS_Mma_MmapTotalSize(void);

MI_U64 MI_SYS_Mma_GetAddrLimit(MI_PHY pa);

#endif
