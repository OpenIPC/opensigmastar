#ifndef _MI_SYS_META_HEAP_H_
#define _MI_SYS_META_HEAP_H_

typedef struct MI_SYS_META_Allocator_s MI_SYS_META_Allocator_t;
typedef struct MI_SYS_META_BufAllocation_s MI_SYS_META_BufAllocation_t;
typedef struct mi_sys_Allocator_s mi_sys_Allocator_t;
typedef struct mi_sys_BufferAllocation_s mi_sys_BufferAllocation_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

struct MI_SYS_META_BufAllocation_s
{
    struct CamOsListHead_t stListInFreeList;
    struct CamOsListHead_t stListInAllList;
    MI_PHY phyCpuBusAddr;
    void *pVaInKern;
    MI_VIRT vLength;
    MI_VIRT vOffsetInPool;
    MI_VIRT vUserMapPtr;
    struct MI_SYS_META_Allocator_s *pstmetaAllocator;
    mi_sys_BufferAllocation_t stdBufAllocation;
};

typedef struct MI_SYS_META_BufAllocation_s MI_SYS_META_BufAllocation_t;

struct MI_SYS_META_Allocator_s
{
    long unsigned int u32MagicNumber;
    CamOsTsem_t pstSemLock;
    struct CamOsListHead_t stListOfFreeAllocations;
    struct CamOsListHead_t stListOfAllAllocations;
    void *pKernVaBase;
    MI_PHY u64MetaPhy;
    mi_sys_Allocator_t stdAllocator;
};

typedef struct MI_SYS_META_Allocator_s MI_SYS_META_Allocator_t;

#endif
