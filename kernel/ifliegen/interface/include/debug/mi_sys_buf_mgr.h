#ifndef _MI_SYS_BUF_MGR_H_
#define _MI_SYS_BUF_MGR_H_

typedef struct MI_SYS_BUF_ParaInfo_s MI_SYS_BUF_ParaInfo_t;
typedef struct MI_SYS_BUF_Queue_s MI_SYS_BUF_Queue_t;
typedef struct MI_SYS_BUF_Ref_s MI_SYS_BUF_Ref_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_INFERGRAPH_ChnPipeLatency_s MI_SYS_INFERGRAPH_ChnPipeLatency_t;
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

#endif
