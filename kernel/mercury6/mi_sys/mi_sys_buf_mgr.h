#ifndef _MI_SYS_BUF_MGR_H_
#define _MI_SYS_BUF_MGR_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"

struct MI_SYS_BufRef_s;

typedef void (*OnBufRefRelFunc)(struct MI_SYS_BufRef_s *, void *);

struct MI_SYS_BufRef_s
{
    unsigned int u32MagicNumber;
    struct CamOsListHead_t list;
    struct MI_SYS_BufferAllocation_s *pstBufAllocation;
    OnBufRefRelFunc onRelCB;
    void *pCBData;
    MI_SYS_BufInfo_t bufinfo;
    MI_BOOL is_dumped;
    MI_U32 u32ExtFlag;
    struct CamOsListHead_t list_in_pass;
    struct CamOsListHead_t list_in_port;
    MI_U32 u32ChannelId;
    union
    {
        MI_S64 s64FireTimeStampInNS;
    } uTimeStamp;
    MI_U32 u32InferFrameNumber;
    MI_U32 u32EnqueueInferPulseIndex;
    MI_S64 s64BufContentTimeStampInNS;
    struct MI_SYS_BufRef_s *pstSrcBufRef;
};

typedef struct MI_SYS_BufRef_s MI_SYS_BufRef_t;

typedef enum
{
    MI_SYS_QUEUE_ID_USR_INJECT = 0,
    MI_SYS_QUEUE_ID_USR_GET_FIFO = 1,
    MI_SYS_QUEUE_ID_BIND_INPUT = 2,
    MI_SYS_QUEUE_ID_DRIVER_BACK_REF = 3,
    MI_SYS_QUEUE_ID_WORKING = 4,
} MI_SYS_QueueId_e;

struct MI_SYS_BufferQueue_s
{
    CamOsMutex_t mtx;
    struct CamOsListHead_t list;
    int queue_buf_count;
    MI_BOOL dump_buffer_wq_cond;
    CamOsCondition_t dump_buffer_wq;
    MI_ModuleId_e module_id;
    MI_SYS_QueueId_e queue_id;
    unsigned char device_id;
    unsigned char channel_id;
    unsigned char port;
    unsigned char io;
    unsigned char pass_id;
};

typedef struct MI_SYS_BufferQueue_s MI_SYS_BufferQueue_t;

struct MI_SYS_AllocatorRef_s
{
    struct CamOsListHead_t list;
    struct mi_sys_Allocator_s *pstAllocator;
};

typedef struct MI_SYS_AllocatorRef_s MI_SYS_AllocatorRef_t;

struct MI_SYS_Allocator_Collection_s
{
    unsigned int u32MagicNumber;
    CamOsTsem_t semlock;
    struct CamOsListHead_t list;
    int collection_size;
};

typedef struct MI_SYS_Allocator_Collection_s MI_SYS_Allocator_Collection_t;

struct MI_SYS_FrameSpecial_s
{
    MI_U32 phy_offset[3];
    MI_U32 u32Stride[3];
    MI_U32 u32BufSize;
};

typedef struct MI_SYS_FrameSpecial_s MI_SYS_FrameSpecial_t;

void mi_sys_init_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection);

void mi_sys_deinit_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection);

MI_SYS_BufferAllocation_t *mi_sys_alloc_from_allocator_collection(MI_SYS_Allocator_Collection_t *pstAllocatorCollection, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

long unsigned int mi_sys_buf_mgr_get_size(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_FrameSpecial_t *pstFrameDataInfo);

MI_SYS_USER_MAP_CTX mi_sys_buf_get_cur_user_map_ctx(void);

int mi_sys_buf_mgr_user_map(MI_PHY phy_addr, MI_U32 total_len, void **pp_user_map_ptr, void *key, unsigned int ops_flag);

int mi_sys_buf_mgr_user_unmap(void *key, MI_BOOL bForceUnmapAllValue);

void *mi_sys_do_map_user(MI_PHY phy_addr, MI_U32 total_len, MI_U32 b_cache);

void mi_sys_do_unmap_user(void *vir_addr, MI_U32 total_len);

MI_SYS_BufRef_t *mi_sys_create_bufref(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId);

MI_SYS_BufRef_t *mi_sys_create_realtime_bufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_SYS_BufRef_t *mi_sys_dup_bufref(MI_SYS_BufRef_t *pstBufRef, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId);

void mi_sys_release_bufref(MI_SYS_BufRef_t *pstBufRef);

void mi_sys_init_buf_queue(MI_SYS_BufferQueue_t *pstQueue, MI_ModuleId_e eModuleId, MI_SYS_QueueId_e eQueueId, unsigned char device_id, unsigned char channel_id, unsigned char pass_id, unsigned char port, unsigned char io);

void mi_sys_add_to_queue_tail(MI_SYS_BufRef_t *pstBufRef, MI_SYS_BufferQueue_t *pstQueue);

MI_SYS_BufRef_t *mi_sys_remove_from_queue_head(MI_SYS_BufferQueue_t *pstQueue);

MI_SYS_BufRef_t *mi_sys_remove_from_queue_tail(MI_SYS_BufferQueue_t *pstQueue);

MI_U64 mi_sys_calc_buf_size_in_queue(MI_SYS_BufferQueue_t *pstQueue);

MI_S32 mi_sys_buf_map_kern_va(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bFlushCache);

int mi_sys_buf_mgr_vmap_kern(MI_PHY phyAddr, unsigned int size, void **pp_kern_map_ptr, unsigned int ops_flag);

int mi_sys_buf_mgr_vunmap_kern(void *va_in_kern);

int mi_sys_check_addr_range_mapable(MI_PHY cpu_bus_addr, MI_U32 u32Size);

mi_sys_Allocator_t *mi_sys_get_global_meta_allocator(void);

void mi_sys_buf_mgr_fill_bufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum);

MI_U32 _mi_clear_framebuf_pading_area(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

#endif
