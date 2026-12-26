#ifndef _MI_SYS_BUF_MGR_H_
#define _MI_SYS_BUF_MGR_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_inferGraph.h"

struct CamOsListHead_t;
struct MI_SYS_Buf_Ref_s;
struct MI_SYS_BufferAllocation_s;

struct MI_SYS_Buf_ParaInfo_s
{
    MI_SYS_ModParaInfoArray_t stParaInfoArray;
    CamOsAtomic_t RefCnt;
    CamOsRwsem_t RwSem;
    MI_BOOL bIsValid;
};

typedef struct MI_SYS_Buf_ParaInfo_s MI_SYS_Buf_ParaInfo_t;

typedef void (*OnBufRefRelFunc)(struct MI_SYS_Buf_Ref_s *, void *);

struct MI_SYS_Buf_Ref_s
{
    unsigned int u32MagicNumber;
    struct CamOsListHead_t list;
    struct MI_SYS_BufferAllocation_s *pstBufAllocation;
    OnBufRefRelFunc onRelCB;
    void *pCBData;
    MI_SYS_BufInfo_t bufinfo;
    MI_BOOL bInplaceProcess;
    MI_U32 u8DupMultiPlaneIndex;
    MI_BOOL is_dumped;
    MI_U32 u32ExtFlag;
    struct CamOsListHead_t list_in_pass;
    struct CamOsListHead_t list_in_port;
    MI_U16 u16ChannelId;
    union
    {
        MI_S64 s64FireTimeStampInNS;
    } uTimeStamp;
    MI_U32 u32InferFrameNumber;
    MI_U32 u32EnqueueInferPulseIndex;
    MI_SYS_ChnPipeLatency_t stChnPipeLatency;
    struct MI_SYS_Buf_Ref_s *pstSrcBufRef;
    MI_SYS_Buf_ParaInfo_t *pstBufParaInfo;
};

typedef struct MI_SYS_Buf_Ref_s MI_SYS_Buf_Ref_t;

typedef enum
{
    E_MI_SYS_QUEUE_ID_USR_INJECT = 0,
    E_MI_SYS_QUEUE_ID_USR_GET_FIFO = 1,
    E_MI_SYS_QUEUE_ID_BIND_INPUT = 2,
    E_MI_SYS_QUEUE_ID_DRIVER_BACK_REF = 3,
    E_MI_SYS_QUEUE_ID_WORKING = 4,
} MI_SYS_QueueId_e;

struct MI_SYS_Buf_Queue_s
{
    CamOsMutex_t mtx;
    struct CamOsListHead_t list;
    int queue_buf_count;
    MI_BOOL dump_buffer_wq_cond;
    CamOsCondition_t dump_buffer_wq;
    MI_ModuleId_e module_id;
    MI_SYS_QueueId_e queue_id;
};

typedef struct MI_SYS_Buf_Queue_s MI_SYS_Buf_Queue_t;

MI_SYS_USER_MAP_CTX MI_SYS_Buf_GetCurUserMapCtx(void);

void generic_allocation_on_ref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);

void generic_allocation_on_unref(struct MI_SYS_BufferAllocation_s *pstBufAllocation);

MI_S32 generic_allocator_on_ref(struct mi_sys_Allocator_s *pstAllocator);

MI_S32 generic_allocator_on_unref(struct mi_sys_Allocator_s *pstAllocator);

void generic_allocation_init(MI_SYS_BufferAllocation_t *pstBufAllocation, buf_allocation_ops_t *ops);

void generic_allocator_init(mi_sys_Allocator_t *pstAllocator, buf_allocator_ops_t *ops);

long unsigned int MI_SYS_Buf_MgrGetSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo, MI_U8 u8FrameCnt);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateBufref(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U16 u16ChnId, MI_SYS_Buf_ParaInfo_t *pstBufParaInfo);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateMetaBufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U16 u16ChnId);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateRealtimeBufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U16 u16ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_ParaInfo_t *pstBufParaInfo);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_DupBufref(MI_SYS_Buf_Ref_t *pstBufRef, OnBufRefRelFunc onRelCB, void *pCBData, MI_U16 u16ChnId);

void MI_SYS_Buf_ReleaseBufref(MI_SYS_Buf_Ref_t *pstBufRef);

void MI_SYS_Buf_InitBufQueue(MI_SYS_Buf_Queue_t *pstQueue, MI_ModuleId_e eModuleId, MI_SYS_QueueId_e eQueueId, unsigned char device_id, unsigned char channel_id, unsigned char pass_id, unsigned char port, unsigned char io);

void MI_SYS_Buf_DeinitBufQueue(MI_SYS_Buf_Queue_t *pstQueue);

void MI_SYS_Buf_AddToQueueTail(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_RemoveFromQueueHead(MI_SYS_Buf_Queue_t *pstQueue);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_RemoveFromQueueTail(MI_SYS_Buf_Queue_t *pstQueue);

mi_sys_Allocator_t *MI_SYS_Buf_GetGlobalMetaAllocator(void);

void MI_SYS_Buf_DestroyGlobalMetaAllocator(void);

void MI_SYS_Buf_MgrFillBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum);

MI_U32 MI_SYS_Buf_ClearFramebufPadingArea(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_U32 MI_SYS_Buf_ClearFbcbufPadingArea(MI_SYS_FbcData_t *pstFbcData, MI_SYS_FbcDataConfig_t *pstFbcCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_Buf_MgrFillHwRingBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_PHY phyAddr, MI_U32 u32BufSize, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo);

#endif
