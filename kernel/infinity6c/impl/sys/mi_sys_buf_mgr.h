#ifndef _IMPL_SYS_MI_SYS_BUF_MGR_H_
#define _IMPL_SYS_MI_SYS_BUF_MGR_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct MI_SYS_Buf_Ref_s;

typedef void (*OnBufRefRelFunc)(struct MI_SYS_Buf_Ref_s *, void *);

struct MI_SYS_Buf_Ref_s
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
    MI_U32 u32EnqueueInferPulseIndex;
    struct MI_SYS_Buf_Ref_s *pstSrcBufRef;
};

typedef struct MI_SYS_Buf_Ref_s MI_SYS_Buf_Ref_t;

struct MI_SYS_Buf_Queue_s
{
    CamOsMutex_t mtx;
    struct CamOsListHead_t list;
    int queue_buf_count;
};

typedef struct MI_SYS_Buf_Queue_s MI_SYS_Buf_Queue_t;

struct MI_SYS_Buf_FrameSpecial_s
{
    MI_U32 phy_offset[3];
    MI_U32 u32Stride[3];
    MI_U32 u32BufSize;
};

typedef struct MI_SYS_Buf_FrameSpecial_s MI_SYS_Buf_FrameSpecial_t;

long unsigned int MI_SYS_Buf_MgrGetSize(MI_SYS_BufConf_t *pstBufConfig, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo);

MI_SYS_USER_MAP_CTX MI_SYS_Buf_GetCurUserMapCtx(void);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateBufref(MI_SYS_BufferAllocation_t *pstBufAllocation, MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_CreateRealtimeBufref(MI_SYS_BufConf_t *pstBufConfig, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_DupBufref(MI_SYS_Buf_Ref_t *pstBufRef, OnBufRefRelFunc onRelCB, void *pCBData, MI_U32 u32ChnId);

void MI_SYS_Buf_ReleaseBufref(MI_SYS_Buf_Ref_t *pstBufRef);

void MI_SYS_Buf_InitBufQueue(MI_SYS_Buf_Queue_t *pstQueue);

void MI_SYS_Buf_DeinitBufQueue(MI_SYS_Buf_Queue_t *pstQueue);

void MI_SYS_Buf_AddToQueueTail(MI_SYS_Buf_Ref_t *pstBufRef, MI_SYS_Buf_Queue_t *pstQueue);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_RemoveFromQueueHead(MI_SYS_Buf_Queue_t *pstQueue);

MI_SYS_Buf_Ref_t *MI_SYS_Buf_RemoveFromQueueTail(MI_SYS_Buf_Queue_t *pstQueue);

MI_U64 MI_SYS_Buf_CalcBufSizeInQueue(MI_SYS_Buf_Queue_t *pstQueue);

mi_sys_Allocator_t *MI_SYS_Buf_GetGlobalMetaAllocator(void);

void MI_SYS_Buf_DestroyGlobalMetaAllocator(void);

void MI_SYS_Buf_MgrFillBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo, MI_PHY *phyaddr, MI_U8 u8AddrNum);

MI_U32 MI_SYS_Buf_ClearFramebufPadingArea(MI_SYS_FrameData_t *pstFrameData, MI_SYS_BufFrameConfig_t *pstFrameCfg, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf);

MI_S32 MI_SYS_Buf_MgrFillHwRingBufinfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BufConf_t *pstBufConfig, MI_PHY phyAddr, MI_U32 u32BufSize, MI_SYS_Buf_FrameSpecial_t *pstFrameDataInfo);

#endif
