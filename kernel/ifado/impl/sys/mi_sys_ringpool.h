#ifndef _IMPL_SYS_MI_SYS_RINGPOOL_H_
#define _IMPL_SYS_MI_SYS_RINGPOOL_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct CamOsListHead_t;

struct MI_SYS_Ringpool_Info_s
{
    MI_U32 u32MagicNumber;
    CamOsAtomic_t refCnt;
    CamOsSpinlock_t spinlock_of_recordlist;
    struct CamOsListHead_t list_of_record;
    MI_U32 u32EndOffset;
    MI_U64 PA;
    char *VA_In_Kernel;
    MI_BOOL bBufLock;
};

typedef struct MI_SYS_Ringpool_Info_s MI_SYS_Ringpool_Info_t;

struct MI_SYS_Ringpool_Record_s
{
    struct CamOsListHead_t rec_node;
    struct CamOsListHead_t rec_queue_node;
    MI_BOOL bContentClosed;
    MI_BOOL bContentRead;
    MI_BOOL bPendingInRingPoolInfo;
    MI_SYS_RingPool_Record_t stContentRecord;
    MI_S16 s16ChnId;
};

typedef struct MI_SYS_Ringpool_Record_s MI_SYS_Ringpool_Record_t;

struct MI_SYS_Ringpool_Res_s
{
    MI_U32 u32MagicNumber;
    MI_U32 u32RingPoolNum;
    MI_S16 s16ChnId;
    MI_BOOL bByFrame;
    MI_BOOL bNonIsrUsageOnly;
    MI_S32 s32TotalContentClosedNum;
    MI_S32 s32UnReadContentClosedNum;
    MI_S32 s32UnReadRecordNum;
    CamOsCondition_t wait_queue;
    struct CamOsListHead_t rec_info_list;
    CamOsSpinlock_t spinlock_of_rec_info_list;
    MI_SYS_RingPool_Config_t stConfig;
    MI_SYS_Ringpool_Info_t astRingPoolInfo[4];
};

typedef struct MI_SYS_Ringpool_Res_s MI_SYS_Ringpool_Res_t;

#endif
