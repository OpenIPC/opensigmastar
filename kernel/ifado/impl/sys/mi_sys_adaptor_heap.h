#ifndef _IMPL_SYS_MI_SYS_ADAPTOR_HEAP_H_
#define _IMPL_SYS_MI_SYS_ADAPTOR_HEAP_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct MI_SYS_Adaptor_Allocator_s;

struct MI_SYS_Adaptor_HeapOps_s
{
    MI_PHY (*alloc_cust_dma)(long unsigned int *, void *, const char *);
    void (*free_cust_dma)(MI_PHY, void *);
    void (*on_create_cust_heap)(void *);
    void (*on_destroy_cust_heap)(void *);
    void (*on_alloc_PreModifyBufConf)(MI_SYS_BufConf_t *, MI_SYS_BufConf_t *, MI_SYS_FrameBufExtraConfig_t *, void *);
    void (*on_alloc_PostModifyBufConf)(MI_SYS_BufConf_t *, MI_SYS_BufConf_t *, MI_SYS_FrameBufExtraConfig_t *, MI_SYS_BufferAllocation_t *, void *);
    void (*on_alloc_FillBufInfo)(MI_SYS_BufConf_t *, MI_PHY, MI_U32, MI_SYS_BufferAllocation_t *, void *, MI_SYS_Buf_FrameSpecial_t *);
    void (*on_allocation_PreFree)(MI_SYS_BufferAllocation_t *, void *);
    void *(*map_user)(MI_PHY, void *);
    void (*unmap_user)(MI_PHY, void *);
    void *(*vmap_kern)(MI_PHY, void *);
    void (*vunmap_kern)(MI_PHY, void *);
    MI_S32 (*procfs_dump_attr)(MI_SYS_DEBUG_HANDLE_t, void *);
    MI_S32 (*procfs_exec_cmd)(MI_SYS_DEBUG_HANDLE_t, allocator_echo_cmd_info_t *, void *);
};

typedef struct MI_SYS_Adaptor_HeapOps_s MI_SYS_Adaptor_HeapOps_t;

struct MI_SYS_Adaptor_BufAllocation_s
{
    MI_PHY cpu_bus_addr;
    long unsigned int length;
    struct MI_SYS_Adaptor_Allocator_s *pstCustAllocator;
    MI_SYS_BufferAllocation_t stdBufAllocation;
    char *kern_vmap_ptr;
    void *user_map_ptr[MI_SYS_MAX_SUB_PLANE_CNT];
};

typedef struct MI_SYS_Adaptor_BufAllocation_s MI_SYS_Adaptor_BufAllocation_t;

struct MI_SYS_Adaptor_Allocator_s
{
    unsigned int u32MagicNumber;
    mi_sys_Allocator_t stdAllocator;
    char heap_name[32];
    CamOsTsem_t semlock;
    void *pCustPrivateData;
    MI_SYS_Adaptor_HeapOps_t stCustOps;
};

typedef struct MI_SYS_Adaptor_Allocator_s MI_SYS_Adaptor_Allocator_t;

mi_sys_Allocator_t *MI_SYS_Adaptor_AllocatorCreate(const char *cust_heap_name, MI_SYS_Adaptor_HeapOps_t *pstCustOps, void *private_data);

void *MI_SYS_Adaptor_AllocatorGetPrivateData(mi_sys_Allocator_t *pstAllocator);

#endif
