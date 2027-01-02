#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/wait.h>

#include <linux/slab.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_buf_mgr.h"
#include "mi_sys_internal_ring_pool_utility.h"
#include "mi_sys_debug.h"

#define MI_SYS_RINGPOOL_MAGIC 0x524e4750


#define ALIGN_UP(x, align) (((x) + ((align) - 1)) / (align) * (align))

#define MI_SYS_RINGPOOL_MAX_SPACE 0x1f0000

struct mi_sys_internal_record_s
{
    struct CamOsListHead_t rec_list;
    MI_BOOL bAllocated;
    MI_BOOL bContentClosed;
    MI_BOOL bContentRead;
    MI_SYS_RingPool_Record_t stContentRecord;
};

typedef struct mi_sys_internal_record_s mi_sys_internal_record_t;

typedef struct
{
    MI_U32 u32MagicNumber;
    MI_SYS_RingPool_Config_t stConfig;
    CamOsAtomic_t refCnt;
    CamOsSpinlock_t spinlock_of_recordlist;
    struct CamOsListHead_t list_of_record;
    MI_U32 u32EndOffset;
    CamOsTcond_t wait_queue;
    MI_U64 PA;
    char *VA_In_Kernel;
    mi_sys_internal_record_t *pstInternalRecordPool;
    MI_U32 u32InternalRecordCnt;
} mi_internal_ringpool_info;

MI_S32 mi_sys_create_ringpool(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName,
                              MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle)
{
    mi_internal_ringpool_info *pstRingPoolInfo;
    MI_S32 s32Ret;
    MI_S32 ret = MI_SUCCESS;

    if (!pHandle || !pstRingPoolConfig)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    if (pstRingPoolConfig->u32SizeOfPool <= pstRingPoolConfig->u32Alignment)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    if (pstRingPoolConfig->u32Alignment & (pstRingPoolConfig->u32Alignment - 1))
        return MI_ERR_SYS_ILLEGAL_PARAM;

    if (pstRingPoolConfig->u32MinAllocSize >= pstRingPoolConfig->u32SizeOfPool)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    pstRingPoolInfo = CamOsMemAlloc(sizeof(mi_internal_ringpool_info));
    if (!pstRingPoolInfo)
        return MI_ERR_SYS_NOMEM;
    memset(pstRingPoolInfo, 0, sizeof(mi_internal_ringpool_info));

    pstRingPoolInfo->u32MagicNumber = MI_SYS_RINGPOOL_MAGIC;
    memcpy(&pstRingPoolInfo->stConfig, pstRingPoolConfig, sizeof(MI_SYS_RingPool_Config_t));

    if (!pstRingPoolInfo->stConfig.u32Alignment)
        pstRingPoolInfo->stConfig.u32Alignment = 32;

    pstRingPoolInfo->stConfig.u32SizeOfPool =
        ALIGN_UP(ALIGN_UP(pstRingPoolInfo->stConfig.u32SizeOfPool, pstRingPoolInfo->stConfig.u32Alignment), 4096);

    if (!pstRingPoolInfo->stConfig.u32MinAllocSize)
        pstRingPoolInfo->stConfig.u32MinAllocSize = pstRingPoolInfo->stConfig.u32Alignment;

    pstRingPoolInfo->stConfig.u32MinAllocSize =
        ALIGN_UP(pstRingPoolInfo->stConfig.u32MinAllocSize, pstRingPoolInfo->stConfig.u32Alignment);

    pstRingPoolInfo->u32InternalRecordCnt = pstRingPoolInfo->stConfig.u32SizeOfPool / pstRingPoolInfo->stConfig.u32MinAllocSize * 3;
    pstRingPoolInfo->pstInternalRecordPool =
        CamOsMemAlloc(sizeof(mi_sys_internal_record_t) * pstRingPoolInfo->u32InternalRecordCnt);
    if (!pstRingPoolInfo->pstInternalRecordPool)
    {
        ret = MI_ERR_SYS_NOMEM;
        goto ERR_FREE_POOL_INFO;
    }
    memset(pstRingPoolInfo->pstInternalRecordPool, 0, sizeof(mi_sys_internal_record_t) * pstRingPoolInfo->u32InternalRecordCnt);

    s32Ret = mi_sys_PrivateDevChnHeapAlloc(eModule, u32Devid, s32ChnId, strRingPoolName, pstRingPoolInfo->stConfig.u32SizeOfPool,
                                        &pstRingPoolInfo->PA, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        ret = MI_ERR_SYS_NOMEM;
        goto ERR_FREE_POOL_INFO;
    }

    pstRingPoolInfo->VA_In_Kernel = mi_sys_Vmap(pstRingPoolInfo->PA, pstRingPoolInfo->stConfig.u32SizeOfPool, FALSE);
    if (!pstRingPoolInfo->VA_In_Kernel)
    {
        ret = MI_ERR_SYS_NOVASAPCE;
        goto ERR_FREE_MMA_BUF;
    }

    pstRingPoolInfo->u32EndOffset = 0;
    DBG_INFO(132, "pstRingPoolInfo[0x%p] PA[0x%llx] VA[0x%p] u32SizeOfPool[0x%x]\n", pstRingPoolInfo, pstRingPoolInfo->PA,
             pstRingPoolInfo->VA_In_Kernel, pstRingPoolInfo->stConfig.u32SizeOfPool);

    CamOsAtomicSet(&pstRingPoolInfo->refCnt, 1);
    CamOsSpinInit(&pstRingPoolInfo->spinlock_of_recordlist);
    CAM_OS_INIT_LIST_HEAD(&pstRingPoolInfo->list_of_record);
    CamOsTcondInit(&pstRingPoolInfo->wait_queue);
    *pHandle = pstRingPoolInfo;
    return s32Ret;

ERR_FREE_MMA_BUF:
    mi_sys_PrivateDevChnHeapFree(eModule, u32Devid, s32ChnId, pstRingPoolInfo->PA);
ERR_FREE_POOL_INFO:
    if (pstRingPoolInfo->pstInternalRecordPool)
    {
        MI_SYS_POISON_MEM(146, pstRingPoolInfo->pstInternalRecordPool);
        CamOsMemRelease(pstRingPoolInfo->pstInternalRecordPool);
    }
    MI_SYS_POISON_MEM(149, pstRingPoolInfo);
    CamOsMemRelease(pstRingPoolInfo);
    return ret;
}

MI_S32 _MI_SYS_IMPL_RingPool_Unref(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, mi_internal_ringpool_info *pstRingPoolInfo)
{
    mi_sys_internal_record_t *pstInternalRecord;
    mi_sys_internal_record_t *pstTempInternalRecord;
    MI_S32 refcnt = CamOsAtomicDecReturn(&pstRingPoolInfo->refCnt);

    MI_SYS_BUG_ON(160, refcnt < 0);

    if (refcnt == 0)
    {
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInternalRecord, pstTempInternalRecord, &pstRingPoolInfo->list_of_record, rec_list)
        {
            CAM_OS_LIST_DEL(&pstInternalRecord->rec_list);
            MI_SYS_POISON_MEM(167, pstInternalRecord);
            pstInternalRecord->bAllocated = FALSE;
        }
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

        DBG_INFO(173, "pstRingPoolInfo[0x%p] PA[0x%llx] VA[0x%p] u32SizeOfPool[0x%x]\n", pstRingPoolInfo, pstRingPoolInfo->PA,
                 pstRingPoolInfo->VA_In_Kernel, pstRingPoolInfo->stConfig.u32SizeOfPool);
        mi_sys_UnVmap(pstRingPoolInfo->VA_In_Kernel);
        mi_sys_PrivateDevChnHeapFree(eModule, u32Devid, s32ChnId, pstRingPoolInfo->PA);
        MI_SYS_POISON_MEM(176, pstRingPoolInfo->pstInternalRecordPool);
        CamOsMemRelease(pstRingPoolInfo->pstInternalRecordPool);
        MI_SYS_POISON_MEM(178, pstRingPoolInfo);
        CamOsMemRelease(pstRingPoolInfo);
    }

    return MI_SUCCESS;
}

MI_S32 mi_sys_destroy_ringpool(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle)
{
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;

    MI_SYS_BUG_ON(189, !pstRingPoolInfo);
    MI_SYS_BUG_ON(190, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    CamOsTcondDeinit(&pstRingPoolInfo->wait_queue);
    return _MI_SYS_IMPL_RingPool_Unref(eModule, u32Devid, s32ChnId, pstRingPoolInfo);
}

static MI_S32 _MI_SYS_IMPL_GetRingPoolFreeSpace(mi_internal_ringpool_info *pstRingPoolInfo, MI_SYS_RingPool_Record_t *pNextFreeSpace,
                                                MI_BOOL bPosRest)
{
    MI_S32 record_beg_offset, record_end_offset;
    mi_sys_internal_record_t *pstInternalRecord;

    MI_SYS_BUG_ON(201, !pstRingPoolInfo);
    MI_SYS_BUG_ON(202, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!pNextFreeSpace)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    if (!bPosRest)
    {
        if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
        {
            record_end_offset = pstRingPoolInfo->u32EndOffset;
            MI_SYS_BUG_ON(212, record_end_offset & (pstRingPoolInfo->stConfig.u32Alignment - 1));
            MI_SYS_BUG_ON(213, record_end_offset > pstRingPoolInfo->stConfig.u32SizeOfPool);
            if (pstRingPoolInfo->stConfig.u32SizeOfPool - record_end_offset >= pstRingPoolInfo->stConfig.u32MinAllocSize)
            {
                pNextFreeSpace->PA = pstRingPoolInfo->PA + record_end_offset;
                pNextFreeSpace->u32Length = min_t(MI_U32, pstRingPoolInfo->stConfig.u32SizeOfPool - record_end_offset, MI_SYS_RINGPOOL_MAX_SPACE);
                pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + record_end_offset;
            }
            else
            {
                pNextFreeSpace->PA = pstRingPoolInfo->PA;
                pNextFreeSpace->u32Length = min_t(MI_U32, pstRingPoolInfo->stConfig.u32SizeOfPool, MI_SYS_RINGPOOL_MAX_SPACE);
                pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
            }
            return MI_SUCCESS;
        }
    }
    else
    {
        if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA;
            pNextFreeSpace->u32Length = min_t(MI_U32, pstRingPoolInfo->stConfig.u32SizeOfPool, MI_SYS_RINGPOOL_MAX_SPACE);
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
            return MI_SUCCESS;
        }
    }

    pstInternalRecord = CAM_OS_LIST_FIRST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_list);
    MI_SYS_BUG_ON(242, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(244, record_beg_offset & (pstRingPoolInfo->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(246, record_beg_offset >= pstRingPoolInfo->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolInfo->stConfig.u32SizeOfPool);

    pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_list);
    MI_SYS_BUG_ON(249, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(250, !pstInternalRecord->stContentRecord.u32Length);
    record_end_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(252, record_end_offset & (pstRingPoolInfo->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(254, record_end_offset >= pstRingPoolInfo->stConfig.u32SizeOfPool || record_end_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolInfo->stConfig.u32SizeOfPool);

    record_end_offset = ALIGN_UP(record_end_offset + pstInternalRecord->stContentRecord.u32Length, pstRingPoolInfo->stConfig.u32Alignment);
    MI_SYS_BUG_ON(257, record_end_offset > pstRingPoolInfo->stConfig.u32SizeOfPool);

    if (record_beg_offset < record_end_offset)
    {
        if (pstRingPoolInfo->stConfig.u32SizeOfPool - record_end_offset >= pstRingPoolInfo->stConfig.u32MinAllocSize)
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA + record_end_offset;
            pNextFreeSpace->u32Length = min_t(MI_U32, pstRingPoolInfo->stConfig.u32SizeOfPool - record_end_offset, MI_SYS_RINGPOOL_MAX_SPACE);
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + record_end_offset;
            return MI_SUCCESS;
        }
        else if (record_beg_offset >= pstRingPoolInfo->stConfig.u32MinAllocSize)
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA;
            pNextFreeSpace->u32Length = min(record_beg_offset, MI_SYS_RINGPOOL_MAX_SPACE);
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
            return MI_SUCCESS;
        }
    }
    else if (record_beg_offset - record_end_offset >= pstRingPoolInfo->stConfig.u32MinAllocSize)
    {
        pNextFreeSpace->PA = pstRingPoolInfo->PA + record_end_offset;
        pNextFreeSpace->u32Length = min(record_beg_offset - record_end_offset, MI_SYS_RINGPOOL_MAX_SPACE);
        pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + record_end_offset;
        return MI_SUCCESS;
    }

    return MI_ERR_SYS_NOMEM;
}

MI_S32 mi_sys_ringpool_GetRingPoolTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace)
{
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;

    MI_SYS_BUG_ON(293, !pstRingPoolInfo);
    MI_SYS_BUG_ON(294, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!pNextFreeSpace)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    memset(pNextFreeSpace, 0, sizeof(MI_SYS_RingPool_Record_t));
    pNextFreeSpace->PA = pstRingPoolInfo->PA;
    pNextFreeSpace->u32Length = pstRingPoolInfo->stConfig.u32SizeOfPool;
    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bPosRest)
{
    MI_S32 ret;
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;

    MI_SYS_BUG_ON(312, !pstRingPoolInfo);
    MI_SYS_BUG_ON(313, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(314, CamOsInInterrupt() != CAM_OS_OK);

    if (!pNextFreeSpace)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    ret = _MI_SYS_IMPL_GetRingPoolFreeSpace(pstRingPoolInfo, pNextFreeSpace, bPosRest);
    CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    return ret;
}

MI_S32 mi_sys_ringpool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait,
                                              MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bPosRest)
{
    MI_S32 ret;
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;

    MI_SYS_BUG_ON(332, !pstRingPoolInfo);
    MI_SYS_BUG_ON(333, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(334, CamOsInInterrupt() == CAM_OS_OK);

    if (!pNextFreeSpace)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);
    ret = _MI_SYS_IMPL_GetRingPoolFreeSpace(pstRingPoolInfo, pNextFreeSpace, bPosRest);
    CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    if (ret != MI_SUCCESS && u32MaxMsToWait)
    {
        MI_SYS_TCOND_TIMED_WAIT(&pstRingPoolInfo->wait_queue,
                                ({
                                    CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);
                                    ret = _MI_SYS_IMPL_GetRingPoolFreeSpace(pstRingPoolInfo, pNextFreeSpace, bPosRest);
                                    CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);
                                    ret == MI_SUCCESS;
                                }),
                                u32MaxMsToWait);
    }

    return ret;
}

static MI_S32 _MI_SYS_IMPL_DumpRecordInfo(mi_internal_ringpool_info *pstRingPoolInfo)
{
    mi_sys_internal_record_t *pstInternalRecord;
    int index = 0;

    MI_COMMON_Print("pstRingPoolInfo[0x%p] PA[0x%llx] VA[0x%p] Size[0x%x] MinSize[0x%x] Align[%u]\n", pstRingPoolInfo,
                    pstRingPoolInfo->PA, pstRingPoolInfo->VA_In_Kernel, pstRingPoolInfo->stConfig.u32SizeOfPool,
                    pstRingPoolInfo->stConfig.u32MinAllocSize, pstRingPoolInfo->stConfig.u32Alignment);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->list_of_record, rec_list)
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
    MI_S32 ret;
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;

    CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);
    ret = _MI_SYS_IMPL_DumpRecordInfo(pstRingPoolInfo);
    CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    return ret;
}

static MI_S32 _MI_SYS_IMPL_GetHeadRecord(mi_internal_ringpool_info *pstRingPoolInfo, MI_SYS_RingPool_Record_t *pNextContentRecord,
                                         MI_BOOL bReadFlag)
{
    mi_sys_internal_record_t *pstInternalRecord;
    MI_S32 record_beg_offset;
    MI_BOOL bFind = FALSE;

    MI_SYS_BUG_ON(400, !pstRingPoolInfo);
    MI_SYS_BUG_ON(401, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->list_of_record, rec_list)
    {
        if (pstInternalRecord->bContentClosed && !pstInternalRecord->bContentRead)
        {
            bFind = TRUE;
            break;
        }
    }

    if (bFind)
    {
        pstInternalRecord = CAM_OS_LIST_FIRST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_list);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->list_of_record, rec_list)
        {
            if (!pstInternalRecord->bContentRead)
            {
                MI_SYS_BUG_ON(439, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
                MI_SYS_BUG_ON(440, !pstInternalRecord->stContentRecord.VA_In_Kernel);
                record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
                MI_SYS_BUG_ON(442, record_beg_offset & (pstRingPoolInfo->stConfig.u32Alignment - 1));
                MI_SYS_BUG_ON(444, record_beg_offset >= pstRingPoolInfo->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolInfo->stConfig.u32SizeOfPool);
                if (bReadFlag)
                    pstInternalRecord->bContentRead = TRUE;
                memcpy(pNextContentRecord, &pstInternalRecord->stContentRecord, sizeof(MI_SYS_RingPool_Record_t));
                return MI_SUCCESS;
            }
        }
    }

    return MI_ERR_SYS_NOITEM;
}

MI_S32 mi_sys_ringpool_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag)
{
    MI_S32 ret;
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;

    MI_SYS_BUG_ON(463, !pstRingPoolInfo);
    MI_SYS_BUG_ON(464, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!pNextContentRecord)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    MI_SYS_BUG_ON(468, CamOsInInterrupt() != CAM_OS_OK);
    CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    ret = _MI_SYS_IMPL_GetHeadRecord(pstRingPoolInfo, pNextContentRecord, bReadFlag);
    CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    return ret;
}

MI_S32 mi_sys_ringpool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextContentRecord,
                                            MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;

    MI_SYS_BUG_ON(481, !pstRingPoolInfo);
    MI_SYS_BUG_ON(482, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!pNextContentRecord)
        return MI_ERR_SYS_ILLEGAL_PARAM;

    MI_SYS_BUG_ON(486, CamOsInInterrupt() == CAM_OS_OK);
    CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);
    ret = _MI_SYS_IMPL_GetHeadRecord(pstRingPoolInfo, pNextContentRecord, bReadFlag);
    CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    if (ret != MI_SUCCESS && u32MaxMsToWait)
    {
        MI_SYS_TCOND_TIMED_WAIT(&pstRingPoolInfo->wait_queue,
                                ({
                                    CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);
                                    ret = _MI_SYS_IMPL_GetHeadRecord(pstRingPoolInfo, pNextContentRecord, bReadFlag);
                                    CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);
                                    ret == MI_SUCCESS;
                                }),
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 mi_sys_ringpool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR)
{
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 record_beg_offset;
    MI_BOOL bWakeUp = FALSE;

    MI_SYS_BUG_ON(513, !pstRingPoolInfo);
    MI_SYS_BUG_ON(514, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(515, (CAM_OS_OK!=CamOsInInterrupt() && bFromISR) || (CAM_OS_OK==CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
    {
        DBG_INFO(526, "pstRingPoolInfo[0x%p] list is empty\n", pstRingPoolInfo);
        if (bFromISR)
            CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
        else
            CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstInternalRecord = CAM_OS_LIST_FIRST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_list);
    MI_SYS_BUG_ON(537, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(538, !pstInternalRecord->stContentRecord.VA_In_Kernel);
    record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(540, record_beg_offset & (pstRingPoolInfo->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(542, record_beg_offset >= pstRingPoolInfo->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolInfo->stConfig.u32SizeOfPool);

    CAM_OS_LIST_DEL(&pstInternalRecord->rec_list);
    MI_SYS_POISON_MEM(544, pstInternalRecord);
    pstInternalRecord->bAllocated = FALSE;
    bWakeUp = TRUE;

    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    if (bWakeUp)
        CamOsTcondSignalAll(&pstRingPoolInfo->wait_queue);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(566, !pstRingPoolInfo);
    MI_SYS_BUG_ON(567, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(568, (CAM_OS_OK!=CamOsInInterrupt() && bFromISR) || (CAM_OS_OK==CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->list_of_record, rec_list)
    {
        if (pstInternalRecord->bContentClosed)
            u32Total++;
    }
    *pu32Num = u32Total;

    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(598, !pstRingPoolInfo);
    MI_SYS_BUG_ON(599, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(600, (CAM_OS_OK!=CamOsInInterrupt() && bFromISR) || (CAM_OS_OK==CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->list_of_record, rec_list)
    {
        if (pstInternalRecord->bContentClosed && !pstInternalRecord->bContentRead)
            u32Total++;
    }
    *pu32Num = u32Total;

    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(630, !pstRingPoolInfo);
    MI_SYS_BUG_ON(631, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(632, (CAM_OS_OK!=CamOsInInterrupt() && bFromISR) || (CAM_OS_OK==CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->list_of_record, rec_list)
    {
        u32Total++;
        if (pstInternalRecord->bContentClosed)
            break;
    }
    *pu32Num = u32Total;

    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR, MI_BOOL bContentClosed,
                                                   MI_SYS_RingPool_Record_t *pNextContentRecord)
{
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 record_beg_offset;
    MI_S32 ret = MI_SUCCESS;
    MI_BOOL bWakeUp = FALSE;
    MI_U32 u32InternalRecordIdx;

    MI_SYS_BUG_ON(666, !pstRingPoolInfo);
    MI_SYS_BUG_ON(667, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(668, (CAM_OS_OK!=CamOsInInterrupt() && bFromISR) ||(CAM_OS_OK==CamOsInInterrupt() && !bFromISR));
    MI_SYS_BUG_ON(669, !pNextContentRecord);

    if (pNextContentRecord->PA < pstRingPoolInfo->PA
        || (pNextContentRecord->PA + pNextContentRecord->u32Length > pstRingPoolInfo->PA + pstRingPoolInfo->stConfig.u32SizeOfPool))
    {
        DBG_WRN(677, "pNextContentRecord(%llx, %u)\n", pNextContentRecord->PA, pNextContentRecord->u32Length);
        DBG_WRN(678, "pstRingPoolInfo(%llx, %u)\n", pstRingPoolInfo->PA, pstRingPoolInfo->stConfig.u32SizeOfPool);
    }
    MI_SYS_BUG_ON(685, pNextContentRecord->PA<pstRingPoolInfo->PA || (pNextContentRecord->PA+pNextContentRecord->u32Length > pstRingPoolInfo->PA+pstRingPoolInfo->stConfig.u32SizeOfPool));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    if (bContentClosed == TRUE)
        bWakeUp = TRUE;

    if (!CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_list);
        MI_SYS_BUG_ON(698, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
        MI_SYS_BUG_ON(699, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        MI_SYS_BUG_ON(701, record_beg_offset & (pstRingPoolInfo->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(703, record_beg_offset >= pstRingPoolInfo->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolInfo->stConfig.u32SizeOfPool);

        if (!pstInternalRecord->bContentClosed
            && (pstInternalRecord->stContentRecord.PA + pstInternalRecord->stContentRecord.u32Length == pNextContentRecord->PA
                || !pNextContentRecord->u32Length))
        {
            pstInternalRecord->stContentRecord.u32Length += pNextContentRecord->u32Length;
            pstInternalRecord->stContentRecord.u64ExtFlags |= pNextContentRecord->u64ExtFlags;
            pstInternalRecord->stContentRecord.u64Pts = pNextContentRecord->u64Pts;
            pstInternalRecord->stContentRecord.u64SeqNum = pNextContentRecord->u64SeqNum;
            pstInternalRecord->stContentRecord.bEndOfStream = pNextContentRecord->bEndOfStream;
            pstInternalRecord->bContentClosed = bContentClosed;
            pstInternalRecord->bContentRead = FALSE;
            goto UNLOCK_RET;
        }
    }

    for (u32InternalRecordIdx = 0; u32InternalRecordIdx < pstRingPoolInfo->u32InternalRecordCnt; u32InternalRecordIdx++)
    {
        pstInternalRecord = &pstRingPoolInfo->pstInternalRecordPool[u32InternalRecordIdx];
        if (!pstInternalRecord->bAllocated)
        {
            pstInternalRecord->bAllocated = TRUE;
            break;
        }
    }

    if (u32InternalRecordIdx == pstRingPoolInfo->u32InternalRecordCnt)
    {
        ret = MI_ERR_SYS_NOMEM;
        goto UNLOCK_RET;
    }

    pstInternalRecord->bContentClosed = bContentClosed;
    memcpy(&pstInternalRecord->stContentRecord, pNextContentRecord, sizeof(MI_SYS_RingPool_Record_t));
    CAM_OS_LIST_ADD_TAIL(&pstInternalRecord->rec_list, &pstRingPoolInfo->list_of_record);
    pstInternalRecord->bContentRead = FALSE;
    pstRingPoolInfo->u32EndOffset = pNextContentRecord->PA
                                    + ALIGN_UP(pNextContentRecord->u32Length, pstRingPoolInfo->stConfig.u32Alignment)
                                    - pstRingPoolInfo->PA;

UNLOCK_RET:
    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    if (bWakeUp)
        CamOsTcondSignalAll(&pstRingPoolInfo->wait_queue);

    return ret;
}

MI_S32 mi_sys_ringpool_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR)
{
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 record_beg_offset;
    MI_BOOL bWakeUp = FALSE;

    MI_SYS_BUG_ON(769, !pstRingPoolInfo);
    MI_SYS_BUG_ON(770, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(771, (CAM_OS_OK!=CamOsInInterrupt() && bFromISR) ||(CAM_OS_OK==CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    while (!CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_list);
        MI_SYS_BUG_ON(781, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
        MI_SYS_BUG_ON(782, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        MI_SYS_BUG_ON(784, record_beg_offset & (pstRingPoolInfo->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(786, record_beg_offset >= pstRingPoolInfo->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolInfo->stConfig.u32SizeOfPool);

        if (pstInternalRecord->bContentClosed)
            break;

        pstRingPoolInfo->u32EndOffset = record_beg_offset;
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_list);
        MI_SYS_POISON_MEM(792, pstInternalRecord);
        pstInternalRecord->bAllocated = FALSE;
        bWakeUp = TRUE;
    }

    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    if (bWakeUp)
        CamOsTcondSignalAll(&pstRingPoolInfo->wait_queue);

    return MI_SUCCESS;
}

MI_S32 mi_sys_ringpool_ReleaseTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR)
{
    mi_internal_ringpool_info *pstRingPoolInfo = (mi_internal_ringpool_info *)handle;
    mi_sys_internal_record_t *pstInternalRecord;
    MI_U32 record_beg_offset;
    MI_BOOL bWakeUp = FALSE;

    MI_SYS_BUG_ON(821, !pstRingPoolInfo);
    MI_SYS_BUG_ON(822, pstRingPoolInfo->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(823, (CAM_OS_OK!=CamOsInInterrupt() && bFromISR) ||(CAM_OS_OK==CamOsInInterrupt() && !bFromISR));

    if (bFromISR)
        CamOsSpinLock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);

    if (!CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, mi_sys_internal_record_t, rec_list);
        MI_SYS_BUG_ON(833, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
        MI_SYS_BUG_ON(834, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        record_beg_offset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        MI_SYS_BUG_ON(836, record_beg_offset & (pstRingPoolInfo->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(838, record_beg_offset >= pstRingPoolInfo->stConfig.u32SizeOfPool || record_beg_offset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolInfo->stConfig.u32SizeOfPool);

        pstRingPoolInfo->u32EndOffset = record_beg_offset;
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_list);
        MI_SYS_POISON_MEM(842, pstInternalRecord);
        pstInternalRecord->bAllocated = FALSE;
        bWakeUp = TRUE;
    }

    if (bFromISR)
        CamOsSpinUnlock(&pstRingPoolInfo->spinlock_of_recordlist);
    else
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);

    if (bWakeUp)
        CamOsTcondSignalAll(&pstRingPoolInfo->wait_queue);

    return MI_SUCCESS;
}
