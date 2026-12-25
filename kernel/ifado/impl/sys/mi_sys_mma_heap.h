#ifndef _MI_SYS_MMA_HEAP_H_
#define _MI_SYS_MMA_HEAP_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_chunk.h"
#include "mi_sys_datatype.h"

#define __MI_SYS_MMA_ALLOCATOR_MAGIC_NUM__ 0x484d4d41

struct CamOsHListNode_t;
struct CamOsListHead_t;
struct MI_SYS_Mma_Allocator_s;

extern struct CamOsListHead_t g_mmaHeapList;

struct MI_SYS_Mma_BufAllocation_s
{
    long unsigned int offset_in_heap[MI_SYS_MAX_SUB_PLANE_CNT];
    long unsigned int length[MI_SYS_MAX_SUB_PLANE_CNT];
    struct MI_SYS_Mma_Allocator_s *pstMMAAllocator;
    MI_SYS_BufferAllocation_t stdBufAllocation;
    struct CamOsHListNode_t hentry;
    long unsigned int kern_vmap_ptr[MI_SYS_MAX_SUB_PLANE_CNT];
    long unsigned int user_map_ptr[MI_SYS_MAX_SUB_PLANE_CNT];
    unsigned char padding[8];
    char bufCnt;
    long unsigned int real_size[MI_SYS_MAX_SUB_PLANE_CNT];
};

typedef struct MI_SYS_Mma_BufAllocation_s MI_SYS_Mma_BufAllocation_t;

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
    CamOsMutex_t semlock;
    struct CamOsListHead_t children_list;
    struct MI_SYS_Mma_Allocator_s *pstFatherMmaAllocator;
};

typedef struct MI_SYS_Mma_Allocator_s MI_SYS_Mma_Allocator_t;

MI_SYS_BufferAllocation_t *MI_SYS_Mma_AllocFromMmaAllocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private);

MI_SYS_BufferAllocation_t *MI_SYS_Mma_FindAllocationByPa(MI_PHY phy_addr);

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_AllocatorCreate(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length);

MI_S32 MI_SYS_Mma_AllocatorDestory(MI_SYS_Mma_Allocator_t *pst_mma_allocator);

MI_S32 MI_SYS_Mma_ExchangeBufInfo(MI_SYS_BufferAllocation_t *pstBufferAllocation, MI_VIRTx2 v2Private);

MI_SYS_Mma_Allocator_t *MI_SYS_Mma_FindAllocatorByPa(MI_PHY phy_addr);

MI_U64 MI_SYS_Mma_MmapTotalSize(void);
MI_BOOL MI_SYS_Mma_IsDramRange(MI_PHY pa, MI_U64 u64Size);

void MI_SYS_Mma_AllocatorAssignEarlyInitOps(MI_SYS_Mma_Allocator_t *pstMmaAllocator);

#endif
