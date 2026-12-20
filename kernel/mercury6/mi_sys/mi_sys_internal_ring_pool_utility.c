#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/wait.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_frc_impl.h"
#include "mi_sys_impl.h"
#include "mi_sys_internal_ring_pool_utility.h"
#include "mi_sys_debug.h"

#define MI_SYS_RINGPOOL_MAGIC 0x524e4750

#define MI_SYS_RINGPOOL_MAX_RECORD_LEN 0x1f0000

#define ALIGN_UP(x, align) (((x) + ((align) - 1)) / (align) * (align))
#define RINGPOOL_MIN(a, b) ((a) < (b) ? (a) : (b))

MI_S32 mi_sys_create_ringpool(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle);
inline mi_internal_ringpool_info *_MI_SYS_IMPL_FindRingPoolByRecord(mi_internal_ringpool_Res *pstRingPoolRes, const MI_SYS_RingPool_Record_t *pNextContentRecord);
inline MI_S32 _MI_SYS_IMPL_RingPool_Unref(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, mi_internal_ringpool_Res *pstRingPoolRes);
MI_S32 mi_sys_destroy_ringpool(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle);
static inline MI_S32 _MI_SYS_IMPL_GetRingPoolFreeSpace(mi_internal_ringpool_Res *pstRingPoolRes, mi_internal_ringpool_info *pstRingPoolInfo, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bPosRest);
MI_S32 mi_sys_ringpool_GetRingPoolTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace);
MI_S32 mi_sys_ringpool_EnsureTailSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest, MI_BOOL bIsr);
MI_S32 mi_sys_ringpool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest);
MI_S32 mi_sys_ringpool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest);
static inline MI_S32 _MI_SYS_IMPL_DumpRecordInfo(mi_internal_ringpool_Res *pstRingPoolRes, mi_internal_ringpool_info *pstRingPoolInfo);
MI_S32 mi_sys_ringpool_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle);
static MI_S32 mi_sys_ringpool_GetHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_BOOL bIsr);
static inline MI_S32 mi_sys_ringpool_GetHeadUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_BOOL bIsr);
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
MI_S32 mi_sys_ringpool_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize);
MI_S32 mi_sys_ringpool_GetRingPoolConfig(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Config_t *pstRingPoolConfig);

CamOsMemCache_t g_miSysRingpoolRecordCachep;

MI_S32 mi_sys_create_ringpool(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle)
{
    mi_internal_ringpool_Res *pstRingPoolRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 ret;
    int index;

    if (!pHandle || !pstRingPoolConfig
        || pstRingPoolConfig->u32Alignment >= pstRingPoolConfig->u32SizeOfPool
        || (pstRingPoolConfig->u32Alignment & (pstRingPoolConfig->u32Alignment - 1))
        || pstRingPoolConfig->u32MinAllocSize >= pstRingPoolConfig->u32SizeOfPool)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    pstRingPoolRes = CamOsMemAlloc(sizeof(mi_internal_ringpool_Res));
    if (!pstRingPoolRes)
        return MI_ERR_SYS_NOMEM;
    memset(pstRingPoolRes, 0, sizeof(mi_internal_ringpool_Res));

    pstRingPoolRes->u32MagicNumber = MI_SYS_RINGPOOL_MAGIC;
    pstRingPoolRes->u32RingPoolNum = pstRingPoolConfig->u32RingPoolNum;
    pstRingPoolRes->s32ChnId = s32ChnId;
    pstRingPoolRes->bByFrame = pstRingPoolConfig->bByFrame;
    CamOsConditionInit(&pstRingPoolRes->wait_queue);
    CAM_OS_INIT_LIST_HEAD(&pstRingPoolRes->rec_info_list);
    CamOsSpinInit(&pstRingPoolRes->spinlock_of_rec_info_list);

    pstRingPoolRes->stConfig = *pstRingPoolConfig;
    if (!pstRingPoolRes->stConfig.u32Alignment)
        pstRingPoolRes->stConfig.u32Alignment = 32;
    pstRingPoolRes->stConfig.u32SizeOfPool =
        ALIGN_UP(ALIGN_UP(pstRingPoolRes->stConfig.u32SizeOfPool, pstRingPoolRes->stConfig.u32Alignment), 4096);
    if (!pstRingPoolRes->stConfig.u32MinAllocSize)
        pstRingPoolRes->stConfig.u32MinAllocSize = pstRingPoolRes->stConfig.u32Alignment;
    pstRingPoolRes->stConfig.u32MinAllocSize =
        ALIGN(pstRingPoolRes->stConfig.u32MinAllocSize, pstRingPoolRes->stConfig.u32Alignment);

    ret = mi_sys_PrivateDevChnHeapAlloc(miSysDrvHandle, s32ChnId, NULL, strRingPoolName,
                                        pstRingPoolRes->stConfig.u32SizeOfPool * pstRingPoolConfig->u32RingPoolNum,
                                        &pstRingPoolRes->astRingPoolInfo[0].PA, TRUE);
    if (ret != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SYS_NOMEM;
        goto ERR_FREE_POOL_INFO;
    }

    pstRingPoolRes->astRingPoolInfo[0].VA_In_Kernel =
        mi_sys_Vmap(pstRingPoolRes->astRingPoolInfo[0].PA,
                    pstRingPoolRes->stConfig.u32SizeOfPool * pstRingPoolConfig->u32RingPoolNum, FALSE);
    if (!pstRingPoolRes->astRingPoolInfo[0].VA_In_Kernel)
    {
        s32Ret = MI_ERR_SYS_NOVASAPCE;
        goto ERR_FREE_MMA_BUF;
    }

    for (index = 0; index < pstRingPoolConfig->u32RingPoolNum; index++)
    {
        if (index)
        {
            pstRingPoolRes->astRingPoolInfo[index].PA =
                pstRingPoolRes->astRingPoolInfo[0].PA + pstRingPoolRes->stConfig.u32SizeOfPool * index;
            pstRingPoolRes->astRingPoolInfo[index].VA_In_Kernel =
                pstRingPoolRes->astRingPoolInfo[0].VA_In_Kernel + pstRingPoolRes->stConfig.u32SizeOfPool * index;
        }
        pstRingPoolRes->astRingPoolInfo[index].u32EndOffset = 0;
        DBG_INFO(132, "pstRingPoolInfo[0x%p] PA[0x%llx] VA[0x%p] u32SizeOfPool[0x%x]\n",
                 &pstRingPoolRes->astRingPoolInfo[index], pstRingPoolRes->astRingPoolInfo[index].PA,
                 pstRingPoolRes->astRingPoolInfo[index].VA_In_Kernel, pstRingPoolRes->stConfig.u32SizeOfPool);
        CamOsAtomicSet(&pstRingPoolRes->astRingPoolInfo[index].refCnt, 1);
        CamOsSpinInit(&pstRingPoolRes->astRingPoolInfo[index].spinlock_of_recordlist);
        CAM_OS_INIT_LIST_HEAD(&pstRingPoolRes->astRingPoolInfo[index].list_of_record);
    }

    *pHandle = pstRingPoolRes;
    return s32Ret;

ERR_FREE_MMA_BUF:
    mi_sys_PrivateDevChnHeapFree(miSysDrvHandle, s32ChnId, pstRingPoolRes->astRingPoolInfo[0].PA);
ERR_FREE_POOL_INFO:
    MI_SYS_POISON_MEM(146, pstRingPoolRes);
    CamOsMemRelease(pstRingPoolRes);
    return s32Ret;
}

inline mi_internal_ringpool_info *_MI_SYS_IMPL_FindRingPoolByRecord(mi_internal_ringpool_Res *pstRingPoolRes, const MI_SYS_RingPool_Record_t *pNextContentRecord)
{
    int index = (pNextContentRecord->PA - pstRingPoolRes->astRingPoolInfo[0].PA) / pstRingPoolRes->stConfig.u32SizeOfPool;

    MI_SYS_BUG_ON(156, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
    return &pstRingPoolRes->astRingPoolInfo[index];
}

inline MI_S32 _MI_SYS_IMPL_RingPool_Unref(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, mi_internal_ringpool_Res *pstRingPoolRes)
{
    mi_sys_internal_record_t *pstInternalRecord;
    mi_sys_internal_record_t *pstTempInternalRecord;
    int refcnt = 0;
    int i;

    for (i = 0; i < pstRingPoolRes->u32RingPoolNum; i++)
        refcnt += CamOsAtomicDecReturn(&pstRingPoolRes->astRingPoolInfo[i].refCnt);

    MI_SYS_BUG_ON(173, refcnt < 0);

    if (refcnt == 0)
    {
        CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInternalRecord, pstTempInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
        {
            CAM_OS_LIST_DEL(&pstInternalRecord->rec_queue_node);
        }

        for (i = 0; i < pstRingPoolRes->u32RingPoolNum; i++)
        {
            CamOsSpinLockIrqSave(&pstRingPoolRes->astRingPoolInfo[i].spinlock_of_recordlist);
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInternalRecord, pstTempInternalRecord, &pstRingPoolRes->astRingPoolInfo[i].list_of_record, rec_node)
            {
                CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
                MI_SYS_POISON_MEM(190, pstInternalRecord);
                CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
            }
            CamOsSpinUnlockIrqRestore(&pstRingPoolRes->astRingPoolInfo[i].spinlock_of_recordlist);
            DBG_INFO(194, "pstRingPoolInfo[0x%p] PA[0x%llx] VA[0x%p] u32SizeOfPool[0x%x]\n",
                     &pstRingPoolRes->astRingPoolInfo[i], pstRingPoolRes->astRingPoolInfo[i].PA,
                     pstRingPoolRes->astRingPoolInfo[i].VA_In_Kernel, pstRingPoolRes->stConfig.u32SizeOfPool);
        }
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);

        mi_sys_UnVmap(pstRingPoolRes->astRingPoolInfo[0].VA_In_Kernel);
        mi_sys_PrivateDevChnHeapFree(miSysDrvHandle, s32ChnId, pstRingPoolRes->astRingPoolInfo[0].PA);
        MI_SYS_POISON_MEM(201, pstRingPoolRes);
        CamOsMemRelease(pstRingPoolRes);
    }

    return MI_SUCCESS;
}

MI_S32 mi_sys_destroy_ringpool(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;

    MI_SYS_BUG_ON(213, !pstRingPoolRes);
    MI_SYS_BUG_ON(214, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    return _MI_SYS_IMPL_RingPool_Unref(miSysDrvHandle, s32ChnId, pstRingPoolRes);
}

static inline MI_S32 _MI_SYS_IMPL_GetRingPoolFreeSpace(mi_internal_ringpool_Res *pstRingPoolRes, mi_internal_ringpool_info *pstRingPoolInfo, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bPosRest)
{
    MI_S32 record_beg_offset;
    MI_S32 record_end_offset;
    mi_sys_internal_record_t *pstInternalRecord;

    if (bPosRest)
    {
        if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA;
            pNextFreeSpace->u32Length = RINGPOOL_MIN(pstRingPoolRes->stConfig.u32SizeOfPool, MI_SYS_RINGPOOL_MAX_RECORD_LEN);
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
            return MI_SUCCESS;
        }
    }
    else if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
    {
        record_end_offset = pstRingPoolInfo->u32EndOffset;
        MI_SYS_BUG_ON(238, record_end_offset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(239, record_end_offset > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstRingPoolRes->stConfig.u32SizeOfPool - record_end_offset >= pstRingPoolRes->stConfig.u32MinAllocSize)
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA + record_end_offset;
            pNextFreeSpace->u32Length = RINGPOOL_MIN(pstRingPoolRes->stConfig.u32SizeOfPool - record_end_offset, MI_SYS_RINGPOOL_MAX_RECORD_LEN);
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + record_end_offset;
        }
        else
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA;
            pNextFreeSpace->u32Length = RINGPOOL_MIN(pstRingPoolRes->stConfig.u32SizeOfPool, MI_SYS_RINGPOOL_MAX_RECORD_LEN);
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
        }
        return MI_SUCCESS;
    }

    pstInternalRecord = CAM_OS_LIST_FIRST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_node);
    MI_SYS_BUG_ON(267, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(268, !pstInternalRecord->stContentRecord.u32Length);
    record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(270, record_beg_offset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(271, record_beg_offset >= pstRingPoolRes->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_node);
    MI_SYS_BUG_ON(276, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(277, !pstInternalRecord->stContentRecord.u32Length);
    record_end_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(279, record_end_offset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(280, record_end_offset >= pstRingPoolRes->stConfig.u32SizeOfPool || record_end_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    record_end_offset = ALIGN_UP(record_end_offset + pstInternalRecord->stContentRecord.u32Length, pstRingPoolRes->stConfig.u32Alignment);
    MI_SYS_BUG_ON(285, record_end_offset > pstRingPoolRes->stConfig.u32SizeOfPool);

    if (record_beg_offset < record_end_offset)
    {
        if (record_beg_offset > (pstRingPoolRes->stConfig.u32SizeOfPool - record_end_offset) * 4)
        {
            if (record_beg_offset >= pstRingPoolRes->stConfig.u32MinAllocSize)
                goto USE_HEAD;
            if (pstRingPoolRes->stConfig.u32SizeOfPool - record_end_offset >= pstRingPoolRes->stConfig.u32MinAllocSize)
                goto USE_TAIL;
            return MI_ERR_SYS_NOMEM;
        }
        else
        {
            if (pstRingPoolRes->stConfig.u32SizeOfPool - record_end_offset >= pstRingPoolRes->stConfig.u32MinAllocSize)
                goto USE_TAIL;
            if (record_beg_offset >= pstRingPoolRes->stConfig.u32MinAllocSize)
                goto USE_HEAD;
            return MI_ERR_SYS_NOMEM;
        }
    }
    else
    {
        if (record_beg_offset - record_end_offset < pstRingPoolRes->stConfig.u32MinAllocSize)
            return MI_ERR_SYS_NOMEM;
        pNextFreeSpace->PA = pstRingPoolInfo->PA + record_end_offset;
        pNextFreeSpace->u32Length = RINGPOOL_MIN(record_beg_offset - record_end_offset, MI_SYS_RINGPOOL_MAX_RECORD_LEN);
        pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + record_end_offset;
        return MI_SUCCESS;
    }

USE_HEAD:
    pNextFreeSpace->PA = pstRingPoolInfo->PA;
    pNextFreeSpace->u32Length = RINGPOOL_MIN(record_beg_offset, MI_SYS_RINGPOOL_MAX_RECORD_LEN);
    pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
    return MI_SUCCESS;

USE_TAIL:
    pNextFreeSpace->PA = pstRingPoolInfo->PA + record_end_offset;
    pNextFreeSpace->u32Length = RINGPOOL_MIN(pstRingPoolRes->stConfig.u32SizeOfPool - record_end_offset, MI_SYS_RINGPOOL_MAX_RECORD_LEN);
    pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + record_end_offset;
    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_GetRingPoolTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;

    MI_SYS_BUG_ON(331, !pstRingPoolRes);
    MI_SYS_BUG_ON(332, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!pNextFreeSpace)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    memset(pNextFreeSpace, 0, sizeof(MI_SYS_RingPool_Record_t));
    pNextFreeSpace->PA = pstRingPoolRes->astRingPoolInfo[0].PA;
    pNextFreeSpace->VA_In_Kernel = pstRingPoolRes->astRingPoolInfo[0].VA_In_Kernel;
    pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool * pstRingPoolRes->u32RingPoolNum;

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_EnsureTailSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest, MI_BOOL bIsr)
{
    MI_S32 ret = MI_SUCCESS;
    int index;
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_internal_ringpool_info *pstRingPoolInfo = NULL;
    mi_internal_ringpool_info *pstTmpRingPoolInfo;

    MI_SYS_BUG_ON(356, !pstRingPoolRes);
    MI_SYS_BUG_ON(357, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (bIsr)
    {
        MI_SYS_BUG_ON(360, CamOsInInterrupt() != CAM_OS_OK);
    }
    else
    {
        MI_SYS_BUG_ON(364, CamOsInInterrupt() == CAM_OS_OK);
    }

    if (!pNextFreeSpace)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    if (pPrevFreeSpace)
    {
        pstRingPoolInfo = _MI_SYS_IMPL_FindRingPoolByRecord(pstRingPoolRes, pPrevFreeSpace);
    }
    else
    {
        for (index = 0; index < pstRingPoolRes->u32RingPoolNum; index++)
        {
            pstTmpRingPoolInfo = &pstRingPoolRes->astRingPoolInfo[index];
            if (pstRingPoolRes->u32RingPoolNum == 1 || !pstTmpRingPoolInfo->bBufLock)
            {
                pstRingPoolInfo = pstTmpRingPoolInfo;
                break;
            }
        }
    }

    if (!pstRingPoolInfo)
        return MI_ERR_SYS_FAILED;

    if (bIsr)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    ret = _MI_SYS_IMPL_GetRingPoolFreeSpace(pstRingPoolRes, pstRingPoolInfo, pNextFreeSpace, bPosRest);
    if (ret != MI_SUCCESS)
        goto out;

    pstRingPoolInfo->bBufLock = TRUE;

out:
    if (bIsr)
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    return ret;
}

MI_S32 mi_sys_ringpool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    return mi_sys_ringpool_EnsureTailSpace(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest, TRUE);
}

MI_S32 mi_sys_ringpool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    MI_S32 ret;
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;

    ret = mi_sys_ringpool_EnsureTailSpace(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest, FALSE);
    if (ret == MI_SUCCESS)
        return MI_SUCCESS;

    if (u32MaxMsToWait)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = mi_sys_ringpool_EnsureTailSpace(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

static inline MI_S32 _MI_SYS_IMPL_DumpRecordInfo(mi_internal_ringpool_Res *pstRingPoolRes, mi_internal_ringpool_info *pstRingPoolInfo)
{
    mi_sys_internal_record_t *pstInternalRecord;
    int index = 0;

    MI_COMMON_Print("pstRingPoolInfo[0x%p] PA[0x%llx] VA[0x%p] Size[0x%x] MinSize[0x%x] Align[%u] bBufLock[%u]\n",
                    pstRingPoolInfo, pstRingPoolInfo->PA, pstRingPoolInfo->VA_In_Kernel,
                    pstRingPoolRes->stConfig.u32SizeOfPool, pstRingPoolRes->stConfig.u32MinAllocSize,
                    pstRingPoolRes->stConfig.u32Alignment, pstRingPoolInfo->bBufLock);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->list_of_record, rec_node)
    {
        MI_COMMON_Print("pstInternalRecord[0x%p] index[%d] bContentClosed[%u] bContentRead[%u] PA[0x%llx] VA[0x%p] length[0x%x] extFlags[0x%llx] pts[0x%llx] seqNum[0x%llx] bEOS[%u]\n",
                        pstInternalRecord, index, pstInternalRecord->bContentClosed, pstInternalRecord->bContentRead,
                        pstInternalRecord->stContentRecord.PA, pstInternalRecord->stContentRecord.VA_In_Kernel,
                        pstInternalRecord->stContentRecord.u32Length, pstInternalRecord->stContentRecord.u64ExtFlags,
                        pstInternalRecord->stContentRecord.u64Pts, pstInternalRecord->stContentRecord.u64SeqNum,
                        pstInternalRecord->stContentRecord.bEndOfStream);
        index++;
    }

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle)
{
    MI_S32 ret = MI_SUCCESS;
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_internal_ringpool_info *pstRingPoolInfo;
    int index;

    for (index = 0; index < pstRingPoolRes->u32RingPoolNum; index++)
    {
        pstRingPoolInfo = &pstRingPoolRes->astRingPoolInfo[index];
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);
        _MI_SYS_IMPL_DumpRecordInfo(pstRingPoolRes, pstRingPoolInfo);
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);
    }

    return ret;
}

static MI_S32 mi_sys_ringpool_GetHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_BOOL bIsr)
{
    MI_S32 ret = MI_SUCCESS;
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_S32 record_beg_offset;

    MI_SYS_BUG_ON(562, !pstRingPoolRes);
    MI_SYS_BUG_ON(563, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!pNextContentRecord)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    if (bIsr)
    {
        CamOsSpinLock(&pstRingPoolRes->spinlock_of_rec_info_list);
        MI_SYS_BUG_ON(572, CamOsInInterrupt() != CAM_OS_OK);
    }
    else
    {
        CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);
        MI_SYS_BUG_ON(577, CamOsInInterrupt() == CAM_OS_OK);
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if (!pstInternalRecord->bContentRead && pstInternalRecord->s32ChnId == s32ChnId)
        {
            {
                int index = (pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[0].PA) / pstRingPoolRes->stConfig.u32SizeOfPool;

                MI_SYS_BUG_ON(594, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
                MI_SYS_BUG_ON(595, pstInternalRecord->stContentRecord.PA < pstRingPoolRes->astRingPoolInfo[0].PA);
                MI_SYS_BUG_ON(596, !pstInternalRecord->stContentRecord.VA_In_Kernel);
                record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[index].PA;
                MI_SYS_BUG_ON(598, record_beg_offset & (pstRingPoolRes->stConfig.u32Alignment - 1));
                MI_SYS_BUG_ON(599, record_beg_offset >= pstRingPoolRes->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);
            }
            if (bReadFlag)
                pstInternalRecord->bContentRead = TRUE;
            *pNextContentRecord = pstInternalRecord->stContentRecord;
            goto OUT;
        }
    }
    ret = MI_ERR_SYS_FAILED;

OUT:
    if (bIsr)
        CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);

    return ret;
}

static inline MI_S32 mi_sys_ringpool_GetHeadUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_BOOL bIsr)
{
    MI_S32 ret = MI_SUCCESS;
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_S32 record_beg_offset;

    MI_SYS_BUG_ON(636, !pstRingPoolRes);
    MI_SYS_BUG_ON(637, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!pNextContentRecord)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    if (bIsr)
    {
        CamOsSpinLock(&pstRingPoolRes->spinlock_of_rec_info_list);
        MI_SYS_BUG_ON(646, CamOsInInterrupt() != CAM_OS_OK);
    }
    else
    {
        CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);
        MI_SYS_BUG_ON(651, CamOsInInterrupt() == CAM_OS_OK);
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if (pstInternalRecord->s32ChnId == s32ChnId)
        {
            {
                int index = (pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[0].PA) / pstRingPoolRes->stConfig.u32SizeOfPool;

                MI_SYS_BUG_ON(668, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
                MI_SYS_BUG_ON(669, pstInternalRecord->stContentRecord.PA < pstRingPoolRes->astRingPoolInfo[0].PA);
                MI_SYS_BUG_ON(670, !pstInternalRecord->stContentRecord.VA_In_Kernel);
                record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[index].PA;
                MI_SYS_BUG_ON(672, record_beg_offset & (pstRingPoolRes->stConfig.u32Alignment - 1));
                MI_SYS_BUG_ON(673, record_beg_offset >= pstRingPoolRes->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);
            }
            *pNextContentRecord = pstInternalRecord->stContentRecord;
            goto OUT;
        }
    }
    ret = MI_ERR_SYS_FAILED;

OUT:
    if (bIsr)
        CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);

    return ret;
}

MI_S32 mi_sys_ringpool_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag)
{
    return mi_sys_ringpool_GetHeadRecord(handle, s32ChnId, pNextContentRecord, bReadFlag, TRUE);
}

MI_S32 mi_sys_ringpool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;

    ret = mi_sys_ringpool_GetHeadRecord(handle, s32ChnId, pNextContentRecord, bReadFlag, FALSE);
    if (ret == MI_SUCCESS)
        return MI_SUCCESS;

    if (u32MaxMsToWait && pstRingPoolRes->s32ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = mi_sys_ringpool_GetHeadRecord(handle, s32ChnId, pNextContentRecord, bReadFlag, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 mi_sys_ringpool_GetHeadRecordUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;

    ret = mi_sys_ringpool_GetHeadUnrelease(handle, s32ChnId, pNextContentRecord, bReadFlag, FALSE);
    if (ret == MI_SUCCESS)
        return MI_SUCCESS;

    if (u32MaxMsToWait && pstRingPoolRes->s32ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = mi_sys_ringpool_GetHeadUnrelease(handle, s32ChnId, pNextContentRecord, bReadFlag, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 mi_sys_ringpool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    mi_internal_ringpool_info *pstRingPoolInfo;
    MI_U32 record_beg_offset;
    MI_BOOL bWakeUp = FALSE;
    MI_BOOL bFind = FALSE;

    MI_SYS_BUG_ON(764, !pstRingPoolRes);
    MI_SYS_BUG_ON(765, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(766, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if (pstInternalRecord->s32ChnId == s32ChnId)
        {
            bFind = TRUE;
            break;
        }
    }

    if (!bFind)
    {
        if (bFromISR)
            CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
        else
            CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstRingPoolInfo = _MI_SYS_IMPL_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    MI_SYS_BUG_ON(811, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(812, !pstInternalRecord->stContentRecord.VA_In_Kernel);
    record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(814, record_beg_offset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(815, record_beg_offset >= pstRingPoolRes->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    CAM_OS_LIST_DEL(&pstInternalRecord->rec_queue_node);
    CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
    MI_SYS_POISON_MEM(821, pstInternalRecord);
    CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
    bWakeUp = TRUE;

    if (bFromISR)
    {
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
        CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
    }
    else
    {
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);
    }

    if (bWakeUp)
        CamOsConditionWakeUpAll(&pstRingPoolRes->wait_queue);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(858, !pstRingPoolRes);
    MI_SYS_BUG_ON(859, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(860, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if (pstInternalRecord->s32ChnId == s32ChnId && pstInternalRecord->bContentClosed)
            u32Total++;
    }
    *pu32Num = u32Total;

    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(902, !pstRingPoolRes);
    MI_SYS_BUG_ON(903, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(904, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if ((!pstRingPoolRes->bByFrame || pstInternalRecord->bContentClosed)
            && !pstInternalRecord->bContentRead && pstInternalRecord->s32ChnId == s32ChnId)
            u32Total++;
    }
    *pu32Num = u32Total;

    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 u32Total = 0;
    MI_BOOL bFindClosed = FALSE;

    MI_SYS_BUG_ON(945, !pstRingPoolRes);
    MI_SYS_BUG_ON(946, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(947, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if (pstInternalRecord->s32ChnId == s32ChnId)
        {
            u32Total++;
            if (pstInternalRecord->bContentClosed)
            {
                bFindClosed = TRUE;
                break;
            }
        }
    }

    if (pstRingPoolRes->bByFrame && !bFindClosed)
        u32Total = 0;
    *pu32Num = u32Total;

    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_SYS_RingPool_Record_t *pNextContentRecord)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_internal_ringpool_info *pstRingPoolInfo;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_S32 ret = MI_SUCCESS;
    MI_BOOL bWakeUp = FALSE;
    mi_internal_ringpool_info *pstPrevRingPoolInfo;
    mi_sys_internal_record_t *pstPrevInternalRecord;

    MI_SYS_BUG_ON(1003, !pstRingPoolRes);
    MI_SYS_BUG_ON(1004, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1005, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));
    MI_SYS_BUG_ON(1006, !pNextContentRecord);

    if (bFromISR)
    {
        pstInternalRecord = CamOsMemCacheAllocAtomic(&g_miSysRingpoolRecordCachep);
        CamOsSpinLock(&pstRingPoolRes->spinlock_of_rec_info_list);
    }
    else
    {
        pstInternalRecord = CamOsMemCacheAlloc(&g_miSysRingpoolRecordCachep);
        CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);
    }

    if (!pstInternalRecord)
    {
        DBG_ERR(1021, "no mem error\n");
        ret = MI_ERR_SYS_NOMEM;
        goto UNLOCK_REC_INFO_RET;
    }

    pstRingPoolInfo = _MI_SYS_IMPL_FindRingPoolByRecord(pstRingPoolRes, pNextContentRecord);
    MI_SYS_BUG_ON(1027, !pstRingPoolInfo);

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    if (pNextContentRecord->PA < pstRingPoolInfo->PA
        || (pNextContentRecord->PA + pNextContentRecord->u32Length > pstRingPoolInfo->PA + pstRingPoolRes->stConfig.u32SizeOfPool))
    {
        DBG_WRN(1046, "pNextContentRecord(%llx, %u)\n", pNextContentRecord->PA, pNextContentRecord->u32Length);
        DBG_WRN(1047, "pstRingPoolInfo(%llx, %u)\n", pstRingPoolInfo->PA, pstRingPoolRes->stConfig.u32SizeOfPool);
    }
    MI_SYS_BUG_ON(1049, pNextContentRecord->PA < pstRingPoolInfo->PA || (pNextContentRecord->PA + pNextContentRecord->u32Length > pstRingPoolInfo->PA + pstRingPoolRes->stConfig.u32SizeOfPool));

    if (bContentClosed == TRUE)
        bWakeUp = TRUE;

    if (!pNextContentRecord->u32Length)
    {
        pstRingPoolInfo->bBufLock = !bContentClosed;
        if (!CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record) && bContentClosed)
            CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_node)->bContentClosed = TRUE;
        CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
        goto UNLOCK_RECORD_RET;
    }

    pstInternalRecord->bContentClosed = bContentClosed;
    pstInternalRecord->s32ChnId = s32ChnId;
    pstInternalRecord->stContentRecord = *pNextContentRecord;
    CAM_OS_LIST_ADD_TAIL(&pstInternalRecord->rec_node, &pstRingPoolInfo->list_of_record);
    pstInternalRecord->bContentRead = FALSE;
    pstInternalRecord->bPendingInRingPoolInfo = TRUE;

    pstRingPoolInfo->u32EndOffset = pNextContentRecord->PA
                                    + ALIGN_UP(pNextContentRecord->u32Length, pstRingPoolRes->stConfig.u32Alignment)
                                    - pstRingPoolInfo->PA;
    pstRingPoolInfo->bBufLock = !bContentClosed;

    if (!CAM_OS_LIST_EMPTY(&pstRingPoolRes->rec_info_list))
    {
        pstPrevInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->rec_info_list, mi_sys_internal_record_t, rec_queue_node);
        pstPrevRingPoolInfo = _MI_SYS_IMPL_FindRingPoolByRecord(pstRingPoolRes, &pstPrevInternalRecord->stContentRecord);
        MI_SYS_BUG_ON(1096, !pstPrevRingPoolInfo);
        if (pstPrevInternalRecord && pstPrevRingPoolInfo != pstRingPoolInfo && !pstPrevInternalRecord->bContentClosed)
            goto UNLOCK_RECORD_RET;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->list_of_record, rec_node)
    {
        if (pstInternalRecord->bPendingInRingPoolInfo)
        {
            CAM_OS_LIST_ADD_TAIL(&pstInternalRecord->rec_queue_node, &pstRingPoolRes->rec_info_list);
            pstInternalRecord->bPendingInRingPoolInfo = FALSE;
        }
    }

UNLOCK_RECORD_RET:
    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

UNLOCK_REC_INFO_RET:
    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);

    if (bWakeUp)
        CamOsConditionWakeUpAll(&pstRingPoolRes->wait_queue);

    return ret;
}

MI_S32 mi_sys_ringpool_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bFromISR, MI_BOOL bLock)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_internal_ringpool_info *pstRingPoolInfo;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 record_beg_offset;
    MI_BOOL bWakeUp = FALSE;
    mi_internal_ringpool_info *pstPrevRingPoolInfo;

    MI_SYS_BUG_ON(1153, !pstRingPoolRes);
    MI_SYS_BUG_ON(1154, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1155, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);

    pstRingPoolInfo = _MI_SYS_IMPL_FindRingPoolByRecord(pstRingPoolRes, pNextFreeSpace);

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    pstRingPoolInfo->bBufLock = bLock;

    while (!CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_node);
        MI_SYS_BUG_ON(1183, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
        MI_SYS_BUG_ON(1184, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        MI_SYS_BUG_ON(1186, record_beg_offset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(1187, record_beg_offset >= pstRingPoolRes->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstInternalRecord->bContentClosed || !pstInternalRecord->bPendingInRingPoolInfo)
            break;

        pstRingPoolInfo->u32EndOffset = record_beg_offset;
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
        MI_SYS_POISON_MEM(1197, pstInternalRecord);
        CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
        bWakeUp = TRUE;
    }

    while (!CAM_OS_LIST_EMPTY(&pstRingPoolRes->rec_info_list))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->rec_info_list, mi_sys_internal_record_t, rec_queue_node);
        pstPrevRingPoolInfo = _MI_SYS_IMPL_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);
        MI_SYS_BUG_ON(1217, !pstPrevRingPoolInfo);

        if (pstPrevRingPoolInfo != pstRingPoolInfo)
            break;

        MI_SYS_BUG_ON(1222, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
        MI_SYS_BUG_ON(1223, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        MI_SYS_BUG_ON(1225, record_beg_offset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(1226, record_beg_offset >= pstRingPoolRes->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstInternalRecord->bContentClosed || pstInternalRecord->bContentRead)
            break;

        pstRingPoolInfo->u32EndOffset = record_beg_offset;
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_queue_node);
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
        MI_SYS_POISON_MEM(1235, pstInternalRecord);
        CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
        bWakeUp = TRUE;
    }

    if (bFromISR)
    {
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
        CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
    }
    else
    {
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);
    }

    if (bWakeUp)
        CamOsConditionWakeUpAll(&pstRingPoolRes->wait_queue);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_ReleaseTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    mi_internal_ringpool_info *pstRingPoolInfo = NULL;
    MI_U32 record_beg_offset;
    MI_BOOL bWakeUp = FALSE;

    MI_SYS_BUG_ON(1279, !pstRingPoolRes);
    MI_SYS_BUG_ON(1280, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1281, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolRes->spinlock_of_rec_info_list);
    else
        CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);

    if (CAM_OS_LIST_EMPTY(&pstRingPoolRes->rec_info_list))
    {
        DBG_INFO(1294, "pstRingPoolRes[0x%p] list is empty\n", pstRingPoolRes);
        if (bFromISR)
            CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
        else
            CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->rec_info_list, mi_sys_internal_record_t, rec_queue_node);
    pstRingPoolInfo = _MI_SYS_IMPL_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    MI_SYS_BUG_ON(1320, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(1321, !pstInternalRecord->stContentRecord.VA_In_Kernel);
    record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(1323, record_beg_offset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(1324, record_beg_offset >= pstRingPoolRes->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    pstRingPoolInfo->u32EndOffset = record_beg_offset;
    CAM_OS_LIST_DEL(&pstInternalRecord->rec_queue_node);
    CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
    MI_SYS_POISON_MEM(1331, pstInternalRecord);
    CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
    bWakeUp = TRUE;

    if (bFromISR)
    {
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
        CamOsSpinUnlock(&pstRingPoolRes->spinlock_of_rec_info_list);
    }
    else
    {
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);
    }

    if (bWakeUp)
        CamOsConditionWakeUpAll(&pstRingPoolRes->wait_queue);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;

    MI_SYS_BUG_ON(1364, !pstRingPoolRes);
    MI_SYS_BUG_ON(1365, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!u32MinAllocSize || u32MinAllocSize >= pstRingPoolRes->stConfig.u32SizeOfPool)
    {
        DBG_ERR(1369, "u32MinAllocSize:0x%x is invalid\n", u32MinAllocSize);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstRingPoolRes->stConfig.u32MinAllocSize = ALIGN(u32MinAllocSize, pstRingPoolRes->stConfig.u32Alignment);
    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_GetRingPoolConfig(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Config_t *pstRingPoolConfig)
{
    mi_internal_ringpool_Res *pstRingPoolRes = (mi_internal_ringpool_Res *)handle;

    MI_SYS_BUG_ON(1383, !pstRingPoolRes);
    MI_SYS_BUG_ON(1384, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1385, !pstRingPoolConfig);

    *pstRingPoolConfig = pstRingPoolRes->stConfig;
    return MI_SUCCESS;
}
