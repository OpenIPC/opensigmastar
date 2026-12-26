#ifndef _MI_SYS_RINGPOOL_H_
#define _MI_SYS_RINGPOOL_H_

typedef struct MI_SYS_RINGPOOL_Info_s MI_SYS_RINGPOOL_Info_t;
typedef struct MI_SYS_RINGPOOL_Record_s MI_SYS_RINGPOOL_Record_t;
typedef struct MI_SYS_RINGPOOL_Res_s MI_SYS_RINGPOOL_Res_t;
typedef struct mi_sys_RingPoolConfig_s mi_sys_RingPoolConfig_t;
typedef struct mi_sys_RingPoolRecord_s mi_sys_RingPoolRecord_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

struct MI_SYS_RINGPOOL_Info_s
{
    MI_U32 u32MagicNumber;
    CamOsAtomic_t stRefCnt;
    CamOsSpinlock_t pstSpinlockOfRecordlist;
    struct CamOsListHead_t stListOfRecord;
    MI_U32 u32EndOffset;
    MI_PHY phyAddr;
    char *pVaInKernel;
    MI_BOOL bBufLock;
};

typedef struct MI_SYS_RINGPOOL_Info_s MI_SYS_RINGPOOL_Info_t;

struct MI_SYS_RINGPOOL_Record_s
{
    struct CamOsListHead_t stRecNode;
    struct CamOsListHead_t stRecQueueNode;
    MI_BOOL bContentClosed;
    MI_BOOL bSliceClosed;
    MI_BOOL bContentRead;
    MI_BOOL bPendingInRingPoolInfo;
    mi_sys_RingPoolRecord_t stContentRecord;
    MI_S16 s16ChnId;
};

typedef struct MI_SYS_RINGPOOL_Record_s MI_SYS_RINGPOOL_Record_t;

struct MI_SYS_RINGPOOL_Res_s
{
    MI_U32 u32MagicNumber;
    MI_U32 u32RingPoolNum;
    MI_S16 s16ChnId;
    MI_BOOL bByFrame;
    MI_BOOL bNonIsrUsageOnly;
    MI_U32 u32TotalContentClosedNum;
    MI_U32 u32UnReadContentClosedNum;
    MI_U32 u32UnReadRecordNum;
    MI_U32 u32TotalSliceClosedNum;
    MI_U32 u32UnReadSliceClosedNum;
    CamOsCondition_t pstWaitQueue;
    struct CamOsListHead_t stRecInfoList;
    CamOsSpinlock_t pstSpinlockOfRecInfoList;
    mi_sys_RingPoolConfig_t stConfig;
    MI_SYS_RINGPOOL_Info_t astRingPoolInfo[4];
};

typedef struct MI_SYS_RINGPOOL_Res_s MI_SYS_RINGPOOL_Res_t;

#endif
