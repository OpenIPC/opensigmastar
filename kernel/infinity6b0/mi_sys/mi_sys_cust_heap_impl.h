#ifndef _MI_SYS_CUST_HEAP_IMPL_H_
#define _MI_SYS_CUST_HEAP_IMPL_H_

#include <linux/scatterlist.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

struct sg_table;
struct mi_sys_cust_allocator_s;

struct mi_sys_cust_heap_ops_s
{
    struct sg_table *(*alloc_cust_dma_sglist)(long unsigned int *, void *, const char *);
    void (*free_cust_dma_sglist)(struct sg_table *, void *);
    void (*on_create_cust_heap)(void *);
    void (*on_destroy_cust_heap)(void *);
    void (*on_alloc_PreModifyBufConf)(MI_SYS_BufConf_t *, MI_SYS_BufConf_t *, void *);
    void (*on_alloc_PostFillBufInfo)(MI_SYS_BufConf_t *, MI_SYS_BufConf_t *, MI_SYS_BufferAllocation_t *, void *);
    void (*on_allocation_PreFree)(MI_SYS_BufferAllocation_t *, void *);
    void *(*map_user)(struct sg_table *, void *);
    void (*unmap_user)(struct sg_table *, void *);
    void *(*vmap_kern)(struct sg_table *, void *);
    void (*vunmap_kern)(struct sg_table *, void *);
    MI_S32 (*procfs_dump_attr)(MI_SYS_DEBUG_HANDLE_t, void *);
    MI_S32 (*procfs_exec_cmd)(MI_SYS_DEBUG_HANDLE_t, allocator_echo_cmd_info_t *, void *);
};

typedef struct mi_sys_cust_heap_ops_s mi_sys_cust_heap_ops_t;

struct mi_sys_cust_buf_allocation_s
{
    struct sg_table *cust_dmabuf_table;
    long unsigned int length;
    struct mi_sys_cust_allocator_s *pstCustAllocator;
    MI_SYS_BufferAllocation_t stdBufAllocation;
    char *kern_vmap_ptr;
};

typedef struct mi_sys_cust_buf_allocation_s mi_sys_cust_buf_allocation_t;

struct mi_sys_cust_allocator_s
{
    unsigned int u32MagicNumber;
    mi_sys_Allocator_t stdAllocator;
    char heap_name[256];
    CamOsTsem_t semlock;
    void *pCustPrivateData;
    mi_sys_cust_heap_ops_t stCustOps;
};

typedef struct mi_sys_cust_allocator_s mi_sys_cust_allocator_t;

mi_sys_Allocator_t *mi_sys_cust_allocator_create(const char *cust_heap_name, mi_sys_cust_heap_ops_t *pstCustOps, void *private_data);

#endif
