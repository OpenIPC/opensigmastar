#ifndef _MI_SYS_BUF_MGR_H_
#define _MI_SYS_BUF_MGR_H_

typedef struct MI_SYS_BUF_ParaInfo_s MI_SYS_BUF_ParaInfo_t;
typedef struct MI_SYS_BUF_Queue_s MI_SYS_BUF_Queue_t;
typedef struct MI_SYS_BUF_Ref_s MI_SYS_BUF_Ref_t;
typedef struct MI_SYS_BufConf_s MI_SYS_BufConf_t;
typedef struct MI_SYS_BufFrameConfig_s MI_SYS_BufFrameConfig_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_FbcData_s MI_SYS_FbcData_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_SYS_FrameData_s MI_SYS_FrameData_t;
typedef struct MI_SYS_INFERGRAPH_ChnPipeLatency_s MI_SYS_INFERGRAPH_ChnPipeLatency_t;
typedef struct mi_sys_Allocator_s mi_sys_Allocator_t;
typedef struct mi_sys_BufAllocationOps_s mi_sys_BufAllocationOps_t;
typedef struct mi_sys_BufAllocatorOps_s mi_sys_BufAllocatorOps_t;
typedef struct mi_sys_BufFrameSpecial_s mi_sys_BufFrameSpecial_t;
typedef struct mi_sys_BufferAllocation_s mi_sys_BufferAllocation_t;
typedef struct mi_sys_ModParaInfoArray_s mi_sys_ModParaInfoArray_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_internal.h"

struct MI_SYS_BUF_ParaInfo_s
{
    mi_sys_ModParaInfoArray_t stParaInfoArray;
    CamOsAtomic_t stRefCnt;
    CamOsRwsem_t pstRwSem;
    MI_BOOL bIsValid;
};

typedef struct MI_SYS_BUF_ParaInfo_s MI_SYS_BUF_ParaInfo_t;

typedef void (*ON_BUF_REF_REL_FUNC)(struct MI_SYS_BUF_Ref_s *, void *);

struct MI_SYS_BUF_Ref_s
{
    unsigned int u32MagicNumber;
    struct CamOsListHead_t stList;
    struct mi_sys_BufferAllocation_s *pstBufAllocation;
    ON_BUF_REF_REL_FUNC onRelCB;
    void *pCBData;
    MI_SYS_BufInfo_t bufinfo;
    MI_BOOL bInplaceProcess;
    MI_U32 u8DupMultiPlaneIndex;
    MI_BOOL bIsDumped;
    MI_U32 u32ExtFlag;
    struct CamOsListHead_t stListInPass;
    struct CamOsListHead_t stListInPort;
    MI_U16 u16ChannelId;
    union
    {
        MI_S64 s64FireTimeStampInNS;
    } uTimeStamp;
    MI_U32 u32InferFrameNumber;
    MI_U32 u32EnqueueInferPulseIndex;
    MI_SYS_INFERGRAPH_ChnPipeLatency_t stChnPipeLatency;
    struct MI_SYS_BUF_Ref_s *pstSrcBufRef;
    MI_SYS_BUF_ParaInfo_t *pstBufParaInfo;
};

typedef struct MI_SYS_BUF_Ref_s MI_SYS_BUF_Ref_t;

typedef enum
{
    E_MI_SYS_QUEUE_ID_USR_INJECT = 0,
    E_MI_SYS_QUEUE_ID_USR_GET_FIFO = 1,
    E_MI_SYS_QUEUE_ID_BIND_INPUT = 2,
    E_MI_SYS_QUEUE_ID_DRIVER_BACK_REF = 3,
    E_MI_SYS_QUEUE_ID_WORKING = 4,
} MI_SYS_BUF_QueueId_e;

struct MI_SYS_BUF_Queue_s
{
    CamOsMutex_t pstMutexLock;
    struct CamOsListHead_t stList;
    MI_S32 s32QueueBufCount;
    MI_BOOL bDumpBufferWqCond;
    CamOsCondition_t pstDumpBufferWq;
    MI_ModuleId_e eModuleId;
    MI_SYS_BUF_QueueId_e eQueueId;
};

typedef struct MI_SYS_BUF_Queue_s MI_SYS_BUF_Queue_t;

void MI_SYS_BUF_GenericAllocationInit(mi_sys_BufferAllocation_t *pstBufAllocation, mi_sys_BufAllocationOps_t *ops);

void MI_SYS_BUF_GenericAllocatorInit(mi_sys_Allocator_t *pstAllocator, mi_sys_BufAllocatorOps_t *ops);

long unsigned int MI_SYS_BUF_MgrGetSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, mi_sys_BufFrameSpecial_t *pstFrameDataInfo, MI_U8 u8FrameCnt);

MI_SYS_BUF_Ref_t *MI_SYS_BUF_CreateBufref(mi_sys_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, ON_BUF_REF_REL_FUNC onRelCB, void *pCBData, MI_U16 u16ChnId);

MI_SYS_BUF_Ref_t *MI_SYS_BUF_CreateRealtimeBufref(MI_SYS_BufConf_t *pstBufConfig, ON_BUF_REF_REL_FUNC onRelCB, void *pCBData, MI_U16 u16ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_SYS_BUF_Ref_t *MI_SYS_BUF_DupBufref(MI_SYS_BUF_Ref_t *pstBufRef, ON_BUF_REF_REL_FUNC onRelCB, void *pCBData, MI_U16 u16ChnId);

void MI_SYS_BUF_ReleaseBufref(MI_SYS_BUF_Ref_t *pstBufRef);

void MI_SYS_BUF_InitBufQueue(MI_SYS_BUF_Queue_t *pstQueue, MI_ModuleId_e eModuleId, MI_SYS_BUF_QueueId_e eQueueId, unsigned char device_id, unsigned char channel_id, unsigned char pass_id, unsigned char port, unsigned char io);

void MI_SYS_BUF_DeinitBufQueue(MI_SYS_BUF_Queue_t *pstQueue);

void MI_SYS_BUF_AddToQueueTail(MI_SYS_BUF_Ref_t *pstBufRef, MI_SYS_BUF_Queue_t *pstQueue);

MI_SYS_BUF_Ref_t *MI_SYS_BUF_RemoveFromQueueHead(MI_SYS_BUF_Queue_t *pstQueue);

MI_SYS_BUF_Ref_t *MI_SYS_BUF_RemoveFromQueueTail(MI_SYS_BUF_Queue_t *pstQueue);

MI_BOOL MI_SYS_BUF_IsBufInfoMeetBufExtraConfigRequire(MI_SYS_BUF_Ref_t *pstBufRef, MI_SYS_FrameBufExtraConfig_t *pstFrameBufExtraConfig);

void MI_SYS_BUF_MgrFillBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, mi_sys_BufFrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum);

MI_U32 MI_SYS_BUF_ClearFramebufPadingArea(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_U32 MI_SYS_BUF_ClearFbcbufPadingArea(MI_SYS_FbcData_t *pstFbcData, MI_SYS_FbcDataConfig_t *pstFbcCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_BUF_MgrFillHwRingBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_PHY phyAddr, MI_U32 u32BufSize, mi_sys_BufFrameSpecial_t *pstFrameDataInfo);

#endif
