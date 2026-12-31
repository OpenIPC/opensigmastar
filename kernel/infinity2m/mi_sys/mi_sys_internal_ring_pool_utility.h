#ifndef _MI_SYS_INTERNAL_RING_POOL_UTILITY_H_
#define _MI_SYS_INTERNAL_RING_POOL_UTILITY_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_datatype.h"

struct CamOsListHead_t;

MI_S32 mi_sys_create_ringpool(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle);

MI_S32 mi_sys_destroy_ringpool(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle);

MI_S32 mi_sys_ringpool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bPosRest);

MI_S32 mi_sys_ringpool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bPosRest);

MI_S32 mi_sys_ringpool_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag);

MI_S32 mi_sys_ringpool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait);

MI_S32 mi_sys_ringpool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR);

MI_S32 mi_sys_ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num);

MI_S32 mi_sys_ringpool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_SYS_RingPool_Record_t *pNextContentRecord);

MI_S32 mi_sys_ringpool_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR);

MI_S32 mi_sys_ringpool_ReleaseTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR);

MI_S32 mi_sys_ringpool_GetRingPoolTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace);

MI_S32 mi_sys_ringpool_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle);

#endif
