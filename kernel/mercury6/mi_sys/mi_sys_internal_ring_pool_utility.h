#ifndef _MI_SYS_INTERNAL_RING_POOL_UTILITY_H_
#define _MI_SYS_INTERNAL_RING_POOL_UTILITY_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"

typedef struct
{
    MI_U32 u32MagicNumber;
    CamOsAtomic_t refCnt;
    CamOsSpinlock_t spinlock_of_recordlist;
    struct CamOsListHead_t list_of_record;
    MI_U32 u32EndOffset;
    MI_U64 PA;
    char *VA_In_Kernel;
    MI_BOOL bBufLock;
} mi_internal_ringpool_info;

struct mi_sys_internal_record_s
{
    struct CamOsListHead_t rec_node;
    struct CamOsListHead_t rec_queue_node;
    MI_BOOL bContentClosed;
    MI_BOOL bContentRead;
    MI_BOOL bPendingInRingPoolInfo;
    MI_SYS_RingPool_Record_t stContentRecord;
    MI_S32 s32ChnId;
};

typedef struct mi_sys_internal_record_s mi_sys_internal_record_t;

typedef struct
{
    MI_U32 u32MagicNumber;
    MI_U32 u32RingPoolNum;
    MI_S32 s32ChnId;
    MI_BOOL bByFrame;
    CamOsCondition_t wait_queue;
    struct CamOsListHead_t rec_info_list;
    CamOsSpinlock_t spinlock_of_rec_info_list;
    MI_SYS_RingPool_Config_t stConfig;
    mi_internal_ringpool_info astRingPoolInfo[4];
} mi_internal_ringpool_Res;

MI_S32 mi_sys_create_ringpool(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle);

MI_S32 mi_sys_destroy_ringpool(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle);

MI_S32 mi_sys_ringpool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest);

MI_S32 mi_sys_ringpool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest);

MI_S32 mi_sys_ringpool_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag);

MI_S32 mi_sys_ringpool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait);

MI_S32 mi_sys_ringpool_GetHeadRecordUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait);

MI_S32 mi_sys_ringpool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR);

MI_S32 mi_sys_ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_ringpool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_SYS_RingPool_Record_t *pNextContentRecord);

MI_S32 mi_sys_ringpool_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bFromISR, MI_BOOL bLock);

MI_S32 mi_sys_ringpool_ReleaseTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR);

MI_S32 mi_sys_ringpool_GetRingPoolTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace);

MI_S32 mi_sys_ringpool_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle);

MI_S32 mi_sys_ringpool_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize);

MI_S32 mi_sys_ringpool_GetRingPoolConfig(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Config_t *pstRingPoolConfig);

#endif
