#ifndef _MI_SYS_MMA_HEAP_H_
#define _MI_SYS_MMA_HEAP_H_

typedef struct MI_SYS_CHUNK_Mgr_s MI_SYS_CHUNK_Mgr_t;
typedef struct MI_SYS_MMA_Allocator_s MI_SYS_MMA_Allocator_t;
typedef struct mi_sys_Allocator_s mi_sys_Allocator_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_chunk.h"
#include "mi_sys_internal.h"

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

#endif
