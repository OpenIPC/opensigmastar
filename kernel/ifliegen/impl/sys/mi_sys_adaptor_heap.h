#ifndef _MI_SYS_ADAPTOR_HEAP_H_
#define _MI_SYS_ADAPTOR_HEAP_H_

typedef struct MI_SYS_ADAPTOR_Allocator_s MI_SYS_ADAPTOR_Allocator_t;
typedef struct MI_SYS_ADAPTOR_BufAllocation_s MI_SYS_ADAPTOR_BufAllocation_t;
typedef struct MI_SYS_ADAPTOR_HeapOps_s MI_SYS_ADAPTOR_HeapOps_t;
typedef struct MI_SYS_BufConf_s MI_SYS_BufConf_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct mi_sys_AllocatorEchoCmdInfo_s mi_sys_AllocatorEchoCmdInfo_t;
typedef struct mi_sys_Allocator_s mi_sys_Allocator_t;
typedef struct mi_sys_BufFrameSpecial_s mi_sys_BufFrameSpecial_t;
typedef struct mi_sys_BufferAllocation_s mi_sys_BufferAllocation_t;
typedef struct mi_sys_DebugHandle_s mi_sys_DebugHandle_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"

struct MI_SYS_ADAPTOR_HeapOps_s
{
    MI_PHY (*alloc_cust_dma)(long unsigned int *, void *, const char *);
    void (*free_cust_dma)(MI_PHY, void *);
    void (*on_create_cust_heap)(void *);
    void (*on_destroy_cust_heap)(void *);
    void (*on_alloc_PreModifyBufConf)(MI_SYS_BufConf_t *, MI_SYS_BufConf_t *, MI_SYS_FrameBufExtraConfig_t *, void *);
    void (*on_alloc_PostModifyBufConf)(MI_SYS_BufConf_t *, MI_SYS_BufConf_t *, MI_SYS_FrameBufExtraConfig_t *, mi_sys_BufferAllocation_t *, void *);
    void (*on_alloc_FillBufInfo)(MI_SYS_BufConf_t *, MI_PHY, MI_U32, mi_sys_BufferAllocation_t *, void *, mi_sys_BufFrameSpecial_t *);
    void (*on_allocation_PreFree)(mi_sys_BufferAllocation_t *, void *);
    void *(*map_user)(MI_PHY, void *);
    void (*unmap_user)(MI_PHY, void *);
    void *(*vmap_kern)(MI_PHY, void *);
    void (*vunmap_kern)(MI_PHY, void *);
    MI_S32 (*procfs_dump_attr)(mi_sys_DebugHandle_t, void *);
    MI_S32 (*procfs_exec_cmd)(mi_sys_DebugHandle_t, mi_sys_AllocatorEchoCmdInfo_t *, void *);
};

typedef struct MI_SYS_ADAPTOR_HeapOps_s MI_SYS_ADAPTOR_HeapOps_t;

struct MI_SYS_ADAPTOR_BufAllocation_s
{
    MI_PHY phyCpuBusAddr;
    MI_VIRT vLength;
    struct MI_SYS_ADAPTOR_Allocator_s *pstCustAllocator;
    mi_sys_BufferAllocation_t stdBufAllocation;
    char *pKernVmapPtr;
    void *pUserMapPtr[MI_SYS_MAX_SUB_PLANE_CNT];
};

typedef struct MI_SYS_ADAPTOR_BufAllocation_s MI_SYS_ADAPTOR_BufAllocation_t;

struct MI_SYS_ADAPTOR_Allocator_s
{
    unsigned int u32MagicNumber;
    mi_sys_Allocator_t stdAllocator;
    char au8HeapName[32];
    CamOsTsem_t pstSemLock;
    void *pCustPrivateData;
    MI_SYS_ADAPTOR_HeapOps_t stCustOps;
};

typedef struct MI_SYS_ADAPTOR_Allocator_s MI_SYS_ADAPTOR_Allocator_t;

mi_sys_Allocator_t *MI_SYS_ADAPTOR_AllocatorCreate(const char *cust_heap_name, MI_SYS_ADAPTOR_HeapOps_t *pstCustOps, void *private_data);

void *MI_SYS_ADAPTOR_AllocatorGetPrivateData(mi_sys_Allocator_t *pstAllocator);

#endif
