#ifndef _MI_SYS_MMA_HEAP_H_
#define _MI_SYS_MMA_HEAP_H_

typedef struct MI_SYS_BufConf_s MI_SYS_BufConf_t;
typedef struct MI_SYS_CHUNK_Mgr_s MI_SYS_CHUNK_Mgr_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_SYS_MMA_Allocator_s MI_SYS_MMA_Allocator_t;
typedef struct MI_SYS_MMA_BufAllocation_s MI_SYS_MMA_BufAllocation_t;
typedef struct mi_sys_AllocInfo_s mi_sys_AllocInfo_t;
typedef struct mi_sys_Allocator_s mi_sys_Allocator_t;
typedef struct mi_sys_BufferAllocation_s mi_sys_BufferAllocation_t;
struct CamOsHListNode_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_chunk.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

struct MI_SYS_MMA_BufAllocation_s
{
    MI_VIRT aOffsetInHeap[4];
    MI_VIRT aLength[4];
    struct MI_SYS_MMA_Allocator_s *pstMMAAllocator;
    mi_sys_BufferAllocation_t stdBufAllocation;
    struct CamOsHListNode_t stHentry;
    MI_VIRT aKernVmapPtr[4];
    MI_VIRT aUserMapPtr[4];
    MI_U8 au8Padding[8];
    MI_U8 u8BufCnt;
    MI_VIRT aRealSize[4];
};

typedef struct MI_SYS_MMA_BufAllocation_s MI_SYS_MMA_BufAllocation_t;

struct MI_SYS_MMA_Allocator_s
{
    struct CamOsListHead_t stList;
    MI_U32 u32MagicNumber;
    MI_VIRT vLength;
    MI_PHY phyHeapBaseCpuBusAddr;
    MI_PHY phyMmuStartAddr;
    MI_SYS_CHUNK_Mgr_t stChunkMgr;
    mi_sys_Allocator_t stdAllocator;
    MI_U8 au8HeapName[32];
    CamOsMutex_t pstRtLock;
    struct CamOsListHead_t stChildrenList;
    struct MI_SYS_MMA_Allocator_s *pstFatherMmaAllocator;
};

typedef struct MI_SYS_MMA_Allocator_s MI_SYS_MMA_Allocator_t;

mi_sys_BufferAllocation_t *MI_SYS_MMA_AllocFromMmaAllocators(const char *mma_heap_name, const char *buf_name, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_AllocInfo_t *pstAllocInfo, MI_VIRTx2 v2Private);

mi_sys_BufferAllocation_t *MI_SYS_MMA_FindAllocationByPa(MI_PHY phyAddr);

MI_SYS_MMA_Allocator_t *MI_SYS_MMA_AllocatorCreate(const char *mma_heap_name, long long unsigned int cpu_bus_addr, long unsigned int length);

MI_S32 MI_SYS_MMA_AllocatorDestory(MI_SYS_MMA_Allocator_t *pst_mma_allocator);

#endif
