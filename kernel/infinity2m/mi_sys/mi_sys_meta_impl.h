#ifndef _MI_SYS_META_IMPL_H_
#define _MI_SYS_META_IMPL_H_

#include <linux/mm_types.h>
#include <linux/scatterlist.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

struct mi_sys_meta_buf_allocation_s
{
    struct CamOsListHead_t list_in_free_list;
    struct CamOsListHead_t list_in_all_list;
    MI_PHY phy_addr;
    void *va_in_kern;
    long unsigned int length;
    long unsigned int offset_in_pool;
    struct mi_sys_meta_allocator_s *pstmetaAllocator;
    MI_SYS_BufferAllocation_t stdBufAllocation;
};

typedef struct mi_sys_meta_buf_allocation_s mi_sys_meta_buf_allocation_t;

struct mi_sys_meta_allocator_s
{
    long unsigned int u32MagicNumber;
    CamOsTsem_t semlock;
    struct CamOsListHead_t list_of_free_allocations;
    struct CamOsListHead_t list_of_all_allocations;
    struct page *pages[16];
    mi_sys_Allocator_t stdAllocator;
    struct sg_table *sg_table;
};

typedef struct mi_sys_meta_allocator_s mi_sys_meta_allocator_t;

#endif
