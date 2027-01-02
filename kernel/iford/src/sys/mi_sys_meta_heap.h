#ifndef _IMPL_SYS_MI_SYS_META_HEAP_H_
#define _IMPL_SYS_MI_SYS_META_HEAP_H_

#include "sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct CamOsListHead_t;
struct MI_SYS_Meta_Allocator_s;

struct MI_SYS_Meta_BufAllocation_s
{
    struct CamOsListHead_t list_in_free_list;
    struct CamOsListHead_t list_in_all_list;
    MI_PHY cpu_bus_addr;
    void *va_in_kern;
    long unsigned int length;
    long unsigned int offset_in_pool;
    long unsigned int user_map_ptr;
    struct MI_SYS_Meta_Allocator_s *pstmetaAllocator;
    MI_SYS_BufferAllocation_t stdBufAllocation;
};

typedef struct MI_SYS_Meta_BufAllocation_s MI_SYS_Meta_BufAllocation_t;

extern CamOsMemCache_t g_miSysMetaAllocationCachep;

struct MI_SYS_Meta_Allocator_s
{
    long unsigned int u32MagicNumber;
    CamOsTsem_t semlock;
    struct CamOsListHead_t list_of_free_allocations;
    struct CamOsListHead_t list_of_all_allocations;
    void *pKernVaBase;
    MI_PHY u64MetaPhy;
    mi_sys_Allocator_t stdAllocator;
};

typedef struct MI_SYS_Meta_Allocator_s MI_SYS_Meta_Allocator_t;

#endif
