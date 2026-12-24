#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/wait.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_ringpool.h"
#include "mi_sys_common.h"

#define MI_SYS_RINGPOOL_MAGIC 0x524e4750

#define ALIGN_UP(x, align) (((x) + ((align)-1)) / (align) * (align))

#define RINGPOOL_LOCK(bIsr, pstLock)                       \
    do                                                     \
    {                                                      \
        if ((bIsr) || pstRingPoolRes->bNonIsrUsageOnly)    \
        {                                                  \
            CamOsSpinLock(pstLock);                        \
        }                                                  \
        else                                               \
        {                                                  \
            CamOsSpinLockIrqSave(pstLock);                 \
        }                                                  \
    } while (0)

#define RINGPOOL_UNLOCK(bIsr, pstLock)                     \
    do                                                     \
    {                                                      \
        if ((bIsr) || pstRingPoolRes->bNonIsrUsageOnly)    \
        {                                                  \
            CamOsSpinUnlock(pstLock);                      \
        }                                                  \
        else                                               \
        {                                                  \
            CamOsSpinUnlockIrqRestore(pstLock);            \
        }                                                  \
    } while (0)

inline MI_SYS_Ringpool_Info_t *MI_SYS_Ringpool_FindRingPoolByRecord(MI_SYS_Ringpool_Res_t *pstRingPoolRes, const MI_SYS_RingPool_Record_t *pNextContentRecord);
inline MI_S32 MI_SYS_Ringpool_RingPoolUnref(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_SYS_Ringpool_Res_t *pstRingPoolRes);

CamOsMemCache_t g_miSysRingpoolRecordCachep;

MI_S32 MI_SYS_Ringpool_Create(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 ret;
    int index;

    if (!pHandle || !pstRingPoolConfig
        || pstRingPoolConfig->u32Alignment >= pstRingPoolConfig->u32SizeOfPool
        || (pstRingPoolConfig->u32Alignment & (pstRingPoolConfig->u32Alignment - 1))
        || pstRingPoolConfig->u32MinAllocSize >= pstRingPoolConfig->u32SizeOfPool
        || pstRingPoolConfig->u32RingPoolNum > CAM_OS_ARRAY_SIZE(pstRingPoolRes->astRingPoolInfo))
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstRingPoolRes = CamOsMemAlloc(sizeof(MI_SYS_Ringpool_Res_t));
    if (!pstRingPoolRes)
    {
        return MI_ERR_SYS_NOMEM;
    }
    memset(pstRingPoolRes, 0, sizeof(MI_SYS_Ringpool_Res_t));

    pstRingPoolRes->u32MagicNumber = MI_SYS_RINGPOOL_MAGIC;
    pstRingPoolRes->u32RingPoolNum = pstRingPoolConfig->u32RingPoolNum;
    pstRingPoolRes->s32ChnId = s32ChnId;
    pstRingPoolRes->bByFrame = pstRingPoolConfig->bByFrame;
    pstRingPoolRes->bNonIsrUsageOnly = pstRingPoolConfig->bNonIsrUsageOnly;
    CamOsConditionInit(&pstRingPoolRes->wait_queue);
    CAM_OS_INIT_LIST_HEAD(&pstRingPoolRes->rec_info_list);
    CamOsSpinInit(&pstRingPoolRes->spinlock_of_rec_info_list);

    pstRingPoolRes->stConfig = *pstRingPoolConfig;
    if (!pstRingPoolRes->stConfig.u32Alignment)
    {
        pstRingPoolRes->stConfig.u32Alignment = 32;
    }
    pstRingPoolRes->stConfig.u32SizeOfPool =
        ALIGN_UP(ALIGN_UP(pstRingPoolRes->stConfig.u32SizeOfPool, pstRingPoolRes->stConfig.u32Alignment), 4096);
    if (!pstRingPoolRes->stConfig.u32MinAllocSize)
    {
        pstRingPoolRes->stConfig.u32MinAllocSize = pstRingPoolRes->stConfig.u32Alignment;
    }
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
        CamOsAtomicSet(&pstRingPoolRes->astRingPoolInfo[index].refCnt, 1);
        CamOsSpinInit(&pstRingPoolRes->astRingPoolInfo[index].spinlock_of_recordlist);
        CAM_OS_INIT_LIST_HEAD(&pstRingPoolRes->astRingPoolInfo[index].list_of_record);
    }

    *pHandle = pstRingPoolRes;
    return s32Ret;

ERR_FREE_MMA_BUF:
    mi_sys_PrivateDevChnHeapFree(miSysDrvHandle, s32ChnId, pstRingPoolRes->astRingPoolInfo[0].PA);
ERR_FREE_POOL_INFO:
    MI_SYS_FILL_LINE_NUM(147, pstRingPoolRes, sizeof(*pstRingPoolRes));
    CamOsMemRelease(pstRingPoolRes);
    return s32Ret;
}

inline MI_SYS_Ringpool_Info_t *MI_SYS_Ringpool_FindRingPoolByRecord(MI_SYS_Ringpool_Res_t *pstRingPoolRes, const MI_SYS_RingPool_Record_t *pNextContentRecord)
{
    int index = (pNextContentRecord->PA - pstRingPoolRes->astRingPoolInfo[0].PA) / pstRingPoolRes->stConfig.u32SizeOfPool;

    MI_SYS_BUG_ON(157, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
    return &pstRingPoolRes->astRingPoolInfo[index];
}

inline MI_S32 MI_SYS_Ringpool_RingPoolUnref(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_SYS_Ringpool_Res_t *pstRingPoolRes)
{
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_SYS_Ringpool_Record_t *pstTempInternalRecord;
    MI_S32 refcnt = 0;
    int i;

    for (i = 0; i < pstRingPoolRes->u32RingPoolNum; i++)
    {
        refcnt += CamOsAtomicDecReturn(&pstRingPoolRes->astRingPoolInfo[i].refCnt);
    }

    MI_SYS_BUG_ON(174, refcnt < 0);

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
                MI_SYS_FILL_LINE_NUM(191, pstInternalRecord, sizeof(*pstInternalRecord));
                CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
            }
            CamOsSpinUnlockIrqRestore(&pstRingPoolRes->astRingPoolInfo[i].spinlock_of_recordlist);
            CamOsSpinDeinit(&pstRingPoolRes->astRingPoolInfo[i].spinlock_of_recordlist);
        }
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);
        CamOsSpinDeinit(&pstRingPoolRes->spinlock_of_rec_info_list);

        mi_sys_UnVmap(pstRingPoolRes->astRingPoolInfo[0].VA_In_Kernel);
        mi_sys_PrivateDevChnHeapFree(miSysDrvHandle, s32ChnId, pstRingPoolRes->astRingPoolInfo[0].PA);
        MI_SYS_FILL_LINE_NUM(204, pstRingPoolRes, sizeof(*pstRingPoolRes));
        CamOsMemRelease(pstRingPoolRes);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_Destory(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S32 s32ChnId, MI_SYS_RINGPOOL_HANDLE handle)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    MI_SYS_BUG_ON(216, !pstRingPoolRes);
    MI_SYS_BUG_ON(217, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    return MI_SYS_Ringpool_RingPoolUnref(miSysDrvHandle, s32ChnId, pstRingPoolRes);
}

static inline MI_S32 _MI_SYS_Ringpool_GetRingPoolFreeSpace(MI_SYS_Ringpool_Res_t *pstRingPoolRes, MI_SYS_Ringpool_Info_t *pstRingPoolInfo, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bPosRest)
{
    MI_S32 recordBegOffset;
    MI_S32 recordEndOffset;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;

    if (bPosRest)
    {
        if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA;
            pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool;
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
            return MI_SUCCESS;
        }
    }
    else if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
    {
        recordEndOffset = pstRingPoolInfo->u32EndOffset;
        MI_SYS_BUG_ON(241, recordEndOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(242, recordEndOffset > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset >= pstRingPoolRes->stConfig.u32MinAllocSize)
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA + recordEndOffset;
            pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset;
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + recordEndOffset;
        }
        else
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA;
            pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool;
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
        }
        return MI_SUCCESS;
    }

    pstInternalRecord = CAM_OS_LIST_FIRST_ENTRY(&pstRingPoolInfo->list_of_record, MI_SYS_Ringpool_Record_t, rec_node);
    MI_SYS_BUG_ON(269, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(270, !pstInternalRecord->stContentRecord.u32Length);
    recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(272, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(273, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, MI_SYS_Ringpool_Record_t, rec_node);
    MI_SYS_BUG_ON(278, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(279, !pstInternalRecord->stContentRecord.u32Length);
    recordEndOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(281, recordEndOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(282, recordEndOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordEndOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    recordEndOffset = ALIGN_UP(recordEndOffset + pstInternalRecord->stContentRecord.u32Length, pstRingPoolRes->stConfig.u32Alignment);
    MI_SYS_BUG_ON(287, recordEndOffset > pstRingPoolRes->stConfig.u32SizeOfPool);

    if (recordBegOffset < recordEndOffset)
    {
        if (recordBegOffset > (pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset) * 4)
        {
            if (recordBegOffset >= pstRingPoolRes->stConfig.u32MinAllocSize)
            {
                goto USE_HEAD;
            }
            if (pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset >= pstRingPoolRes->stConfig.u32MinAllocSize)
            {
                goto USE_TAIL;
            }
            return MI_ERR_SYS_NOMEM;
        }
        else
        {
            if (pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset >= pstRingPoolRes->stConfig.u32MinAllocSize)
            {
                goto USE_TAIL;
            }
            if (recordBegOffset >= pstRingPoolRes->stConfig.u32MinAllocSize)
            {
                goto USE_HEAD;
            }
            return MI_ERR_SYS_NOMEM;
        }
    }
    else
    {
        if (recordBegOffset - recordEndOffset < pstRingPoolRes->stConfig.u32MinAllocSize)
        {
            return MI_ERR_SYS_NOMEM;
        }
        pNextFreeSpace->PA = pstRingPoolInfo->PA + recordEndOffset;
        pNextFreeSpace->u32Length = recordBegOffset - recordEndOffset;
        pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + recordEndOffset;
        return MI_SUCCESS;
    }

USE_HEAD:
    pNextFreeSpace->PA = pstRingPoolInfo->PA;
    pNextFreeSpace->u32Length = recordBegOffset;
    pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
    return MI_SUCCESS;

USE_TAIL:
    pNextFreeSpace->PA = pstRingPoolInfo->PA + recordEndOffset;
    pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset;
    pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + recordEndOffset;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_GetTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    MI_SYS_BUG_ON(331, !pstRingPoolRes);
    MI_SYS_BUG_ON(332, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!pNextFreeSpace)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    memset(pNextFreeSpace, 0, sizeof(MI_SYS_RingPool_Record_t));
    pNextFreeSpace->PA = pstRingPoolRes->astRingPoolInfo[0].PA;
    pNextFreeSpace->VA_In_Kernel = pstRingPoolRes->astRingPoolInfo[0].VA_In_Kernel;
    pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool * pstRingPoolRes->u32RingPoolNum;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_EnsureTailSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest, MI_BOOL bIsr)
{
    MI_S32 ret = MI_SUCCESS;
    int index;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Info_t *pstRingPoolInfo = NULL;
    MI_SYS_Ringpool_Info_t *pstTmpRingPoolInfo;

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
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (pPrevFreeSpace)
    {
        pstRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, pPrevFreeSpace);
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
    {
        return MI_ERR_SYS_FAILED;
    }

    RINGPOOL_LOCK(bIsr, &pstRingPoolInfo->spinlock_of_recordlist);

    ret = _MI_SYS_Ringpool_GetRingPoolFreeSpace(pstRingPoolRes, pstRingPoolInfo, pNextFreeSpace, bPosRest);
    if (ret != MI_SUCCESS)
    {
        goto out;
    }

    pstRingPoolInfo->bBufLock = TRUE;

out:
    RINGPOOL_UNLOCK(bIsr, &pstRingPoolInfo->spinlock_of_recordlist);

    return ret;
}

MI_S32 MI_SYS_Ringpool_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    return MI_SYS_Ringpool_EnsureTailSpace(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest, TRUE);
}

MI_S32 MI_SYS_Ringpool_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    MI_S32 ret;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    ret = MI_SYS_Ringpool_EnsureTailSpace(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest, FALSE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = MI_SYS_Ringpool_EnsureTailSpace(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

static inline MI_S32 _MI_SYS_Ringpool_DumpRecordInfo(MI_SYS_Ringpool_Res_t *pstRingPoolRes, MI_SYS_Ringpool_Info_t *pstRingPoolInfo)
{
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    int index = 0;

    CamOsPrintf("pstRingPoolInfo[0x%px] PA[0x%llx] VA[0x%px] Size[0x%x] MinSize[0x%x] Align[%u] bBufLock[%u]\n",
                    pstRingPoolInfo, pstRingPoolInfo->PA, pstRingPoolInfo->VA_In_Kernel,
                    pstRingPoolRes->stConfig.u32SizeOfPool, pstRingPoolRes->stConfig.u32MinAllocSize,
                    pstRingPoolRes->stConfig.u32Alignment, pstRingPoolInfo->bBufLock);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->list_of_record, rec_node)
    {
        CamOsPrintf("pstInternalRecord[0x%px] index[%d] bContentClosed[%u] bContentRead[%u] PA[0x%llx] VA[0x%px] length[0x%x] extFlags[0x%llx] pts[0x%llx] seqNum[0x%llx] bEOS[%u]\n",
                        pstInternalRecord, index, pstInternalRecord->bContentClosed, pstInternalRecord->bContentRead,
                        pstInternalRecord->stContentRecord.PA, pstInternalRecord->stContentRecord.VA_In_Kernel,
                        pstInternalRecord->stContentRecord.u32Length, pstInternalRecord->stContentRecord.u64ExtFlags,
                        pstInternalRecord->stContentRecord.u64Pts, pstInternalRecord->stContentRecord.u64SeqNum,
                        pstInternalRecord->stContentRecord.bEndOfStream);
        index++;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Info_t *pstRingPoolInfo;
    int index;

    for (index = 0; index < pstRingPoolRes->u32RingPoolNum; index++)
    {
        pstRingPoolInfo = &pstRingPoolRes->astRingPoolInfo[index];
        CamOsSpinLockIrqSave(&pstRingPoolInfo->spinlock_of_recordlist);
        _MI_SYS_Ringpool_DumpRecordInfo(pstRingPoolRes, pstRingPoolInfo);
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);
    }

    return ret;
}

static MI_S32 _MI_SYS_Ringpool_GetHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_BOOL bIsr, MI_BOOL bPutBack)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_S32 recordBegOffset;

    MI_SYS_BUG_ON(563, !pstRingPoolRes);
    MI_SYS_BUG_ON(564, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(565, (CAM_OS_OK != CamOsInInterrupt() && bIsr) || (CAM_OS_OK == CamOsInInterrupt() && !bIsr));

    if (!pNextContentRecord)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    RINGPOOL_LOCK(bIsr, &pstRingPoolRes->spinlock_of_rec_info_list);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if ((bPutBack ? pstInternalRecord->bContentRead : !pstInternalRecord->bContentRead)
            && pstInternalRecord->s32ChnId == s32ChnId)
        {
            {
                int index = (pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[0].PA) / pstRingPoolRes->stConfig.u32SizeOfPool;

                MI_SYS_BUG_ON(594, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
                MI_SYS_BUG_ON(595, pstInternalRecord->stContentRecord.PA < pstRingPoolRes->astRingPoolInfo[0].PA);
                MI_SYS_BUG_ON(596, !pstInternalRecord->stContentRecord.VA_In_Kernel);
                recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[index].PA;
                MI_SYS_BUG_ON(598, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
                MI_SYS_BUG_ON(599, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);
            }
            if (bPutBack)
            {
                pstInternalRecord->bContentRead = FALSE;
                pstRingPoolRes->s32UnReadRecordNum++;
                if (pstInternalRecord->bContentClosed)
                {
                    pstRingPoolRes->s32UnReadContentClosedNum++;
                }
            }
            else if (bReadFlag)
            {
                pstInternalRecord->bContentRead = TRUE;
                pstRingPoolRes->s32UnReadRecordNum--;
                if (pstInternalRecord->bContentClosed)
                {
                    pstRingPoolRes->s32UnReadContentClosedNum--;
                }
            }
            *pNextContentRecord = pstInternalRecord->stContentRecord;
            goto OUT;
        }
    }
    ret = MI_ERR_SYS_FAILED;

OUT:
    RINGPOOL_UNLOCK(bIsr, &pstRingPoolRes->spinlock_of_rec_info_list);

    return ret;
}

static inline MI_S32 _MI_SYS_Ringpool_GetHeadUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_BOOL bIsr)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_S32 recordBegOffset;

    MI_SYS_BUG_ON(654, !pstRingPoolRes);
    MI_SYS_BUG_ON(655, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(656, (CAM_OS_OK != CamOsInInterrupt() && bIsr) || (CAM_OS_OK == CamOsInInterrupt() && !bIsr));

    if (!pNextContentRecord)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    RINGPOOL_LOCK(bIsr, &pstRingPoolRes->spinlock_of_rec_info_list);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if (pstInternalRecord->s32ChnId == s32ChnId)
        {
            {
                int index = (pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[0].PA) / pstRingPoolRes->stConfig.u32SizeOfPool;

                MI_SYS_BUG_ON(685, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
                MI_SYS_BUG_ON(686, pstInternalRecord->stContentRecord.PA < pstRingPoolRes->astRingPoolInfo[0].PA);
                MI_SYS_BUG_ON(687, !pstInternalRecord->stContentRecord.VA_In_Kernel);
                recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[index].PA;
                MI_SYS_BUG_ON(689, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
                MI_SYS_BUG_ON(690, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);
            }
            *pNextContentRecord = pstInternalRecord->stContentRecord;
            goto OUT;
        }
    }
    ret = MI_ERR_SYS_FAILED;

OUT:
    RINGPOOL_UNLOCK(bIsr, &pstRingPoolRes->spinlock_of_rec_info_list);

    return ret;
}

MI_S32 MI_SYS_Ringpool_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag)
{
    return _MI_SYS_Ringpool_GetHeadRecord(handle, s32ChnId, pNextContentRecord, bReadFlag, TRUE, FALSE);
}

MI_S32 MI_SYS_Ringpool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    ret = _MI_SYS_Ringpool_GetHeadRecord(handle, s32ChnId, pNextContentRecord, bReadFlag, FALSE, FALSE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s32ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = _MI_SYS_Ringpool_GetHeadRecord(handle, s32ChnId, pNextContentRecord, bReadFlag, FALSE, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_Ringpool_PutHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    ret = _MI_SYS_Ringpool_GetHeadRecord(handle, s32ChnId, pNextContentRecord, bReadFlag, FALSE, TRUE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s32ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = _MI_SYS_Ringpool_GetHeadRecord(handle, s32ChnId, pNextContentRecord, bReadFlag, FALSE, TRUE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_Ringpool_GetHeadRecordUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    ret = _MI_SYS_Ringpool_GetHeadUnrelease(handle, s32ChnId, pNextContentRecord, bReadFlag, FALSE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s32ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = _MI_SYS_Ringpool_GetHeadRecord(handle, s32ChnId, pNextContentRecord, FALSE, FALSE, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_Ringpool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_SYS_Ringpool_Info_t *pstRingPoolInfo;
    MI_U32 recordBegOffset;
    MI_BOOL bWakeUp = FALSE;
    MI_BOOL bFind = FALSE;

    MI_SYS_BUG_ON(815, !pstRingPoolRes);
    MI_SYS_BUG_ON(816, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(817, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    RINGPOOL_LOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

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
        RINGPOOL_UNLOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);

    RINGPOOL_LOCK(bFromISR, &pstRingPoolInfo->spinlock_of_recordlist);

    MI_SYS_BUG_ON(862, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(863, !pstInternalRecord->stContentRecord.VA_In_Kernel);
    recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(865, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(866, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    if (pstInternalRecord->bContentClosed)
    {
        if (!pstInternalRecord->bContentRead)
        {
            pstRingPoolRes->s32UnReadContentClosedNum--;
        }
        pstRingPoolRes->s32TotalContentClosedNum--;
    }
    if (!pstInternalRecord->bContentRead)
    {
        pstRingPoolRes->s32UnReadRecordNum--;
    }
    CAM_OS_LIST_DEL(&pstInternalRecord->rec_queue_node);
    CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
    MI_SYS_FILL_LINE_NUM(886, pstInternalRecord, sizeof(*pstInternalRecord));
    CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
    bWakeUp = TRUE;

    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolInfo->spinlock_of_recordlist);
    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    if (bWakeUp)
    {
        CamOsConditionWakeUpAll(&pstRingPoolRes->wait_queue);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(924, !pstRingPoolRes);
    MI_SYS_BUG_ON(925, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(926, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    RINGPOOL_LOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    if (pstRingPoolRes->s32ChnId == -1)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
        {
            if (pstInternalRecord->s32ChnId == s32ChnId && pstInternalRecord->bContentClosed)
            {
                u32Total++;
            }
        }
    }
    else
    {
        u32Total = pstRingPoolRes->s32TotalContentClosedNum;
    }
    *pu32Num = u32Total;

    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(974, !pstRingPoolRes);
    MI_SYS_BUG_ON(975, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(976, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    RINGPOOL_LOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    if (pstRingPoolRes->s32ChnId == -1)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
        {
            if ((!pstRingPoolRes->bByFrame || pstInternalRecord->bContentClosed)
                && !pstInternalRecord->bContentRead && pstInternalRecord->s32ChnId == s32ChnId)
            {
                u32Total++;
            }
        }
    }
    else
    {
        u32Total = pstRingPoolRes->bByFrame ? pstRingPoolRes->s32UnReadContentClosedNum : pstRingPoolRes->s32UnReadRecordNum;
    }
    *pu32Num = u32Total;

    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_U32 u32Total = 0;
    MI_BOOL bFindClosed = FALSE;

    MI_SYS_BUG_ON(1032, !pstRingPoolRes);
    MI_SYS_BUG_ON(1033, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1034, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    RINGPOOL_LOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if ((bFromISR || !pstInternalRecord->bContentRead) && pstInternalRecord->s32ChnId == s32ChnId)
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
    {
        u32Total = 0;
    }
    *pu32Num = u32Total;

    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S32 s32ChnId, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_SYS_RingPool_Record_t *pNextContentRecord)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Info_t *pstRingPoolInfo;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_S32 ret = MI_SUCCESS;
    MI_BOOL bWakeUp = FALSE;
    MI_SYS_Ringpool_Info_t *pstPrevRingPoolInfo;
    MI_SYS_Ringpool_Record_t *pstPrevInternalRecord;

    MI_SYS_BUG_ON(1098, !pstRingPoolRes);
    MI_SYS_BUG_ON(1099, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1100, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));
    MI_SYS_BUG_ON(1101, !pNextContentRecord);

    if (bFromISR || pstRingPoolRes->bNonIsrUsageOnly)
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
        DBG_ERR(1116, "no mem error\n");
        ret = MI_ERR_SYS_NOMEM;
        goto UNLOCK_REC_INFO_RET;
    }

    pstRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, pNextContentRecord);
    MI_SYS_BUG_ON(1122, !pstRingPoolInfo);

    RINGPOOL_LOCK(bFromISR, &pstRingPoolInfo->spinlock_of_recordlist);

    if (pNextContentRecord->PA < pstRingPoolInfo->PA
        || (pNextContentRecord->PA + pNextContentRecord->u32Length > pstRingPoolInfo->PA + pstRingPoolRes->stConfig.u32SizeOfPool))
    {
        DBG_WRN(1141, "pNextContentRecord(%llx, %u)\n", pNextContentRecord->PA, pNextContentRecord->u32Length);
        DBG_WRN(1142, "pstRingPoolInfo(%llx, %u)\n", pstRingPoolInfo->PA, pstRingPoolRes->stConfig.u32SizeOfPool);
    }
    MI_SYS_BUG_ON(1144, pNextContentRecord->PA < pstRingPoolInfo->PA || (pNextContentRecord->PA + pNextContentRecord->u32Length > pstRingPoolInfo->PA + pstRingPoolRes->stConfig.u32SizeOfPool));

    if (bContentClosed == TRUE)
    {
        bWakeUp = TRUE;
    }

    if (!pNextContentRecord->u32Length)
    {
        pstRingPoolInfo->bBufLock = !bContentClosed;
        if (!CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record) && bContentClosed)
        {
            CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, MI_SYS_Ringpool_Record_t, rec_node)->bContentClosed = TRUE;
        }
        CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
        goto UPDATE_RECORD_NUM;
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
        pstPrevInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->rec_info_list, MI_SYS_Ringpool_Record_t, rec_queue_node);
        pstPrevRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, &pstPrevInternalRecord->stContentRecord);
        MI_SYS_BUG_ON(1191, !pstPrevRingPoolInfo);
        if (pstPrevInternalRecord && pstPrevRingPoolInfo != pstRingPoolInfo && !pstPrevInternalRecord->bContentClosed)
        {
            goto UPDATE_RECORD_NUM;
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->list_of_record, rec_node)
    {
        if (pstInternalRecord->bPendingInRingPoolInfo)
        {
            CAM_OS_LIST_ADD_TAIL(&pstInternalRecord->rec_queue_node, &pstRingPoolRes->rec_info_list);
            pstInternalRecord->bPendingInRingPoolInfo = FALSE;
        }
    }

UPDATE_RECORD_NUM:
    pstRingPoolRes->s32UnReadRecordNum++;
    if (bContentClosed)
    {
        pstRingPoolRes->s32TotalContentClosedNum++;
        pstRingPoolRes->s32UnReadContentClosedNum++;
    }

    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolInfo->spinlock_of_recordlist);

UNLOCK_REC_INFO_RET:
    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    if (bWakeUp)
    {
        CamOsConditionWakeUpAll(&pstRingPoolRes->wait_queue);
    }

    return ret;
}

MI_S32 MI_SYS_Ringpool_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bFromISR, MI_BOOL bLock)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Info_t *pstRingPoolInfo;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_U32 recordBegOffset;
    MI_BOOL bWakeUp = FALSE;
    MI_SYS_Ringpool_Info_t *pstPrevRingPoolInfo;

    MI_SYS_BUG_ON(1256, !pstRingPoolRes);
    MI_SYS_BUG_ON(1257, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1258, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    RINGPOOL_LOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    pstRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, pNextFreeSpace);

    RINGPOOL_LOCK(bFromISR, &pstRingPoolInfo->spinlock_of_recordlist);

    pstRingPoolInfo->bBufLock = bLock;

    while (!CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, MI_SYS_Ringpool_Record_t, rec_node);
        MI_SYS_BUG_ON(1286, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
        MI_SYS_BUG_ON(1287, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        MI_SYS_BUG_ON(1289, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(1290, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstInternalRecord->bContentClosed || !pstInternalRecord->bPendingInRingPoolInfo)
        {
            break;
        }

        if (!pstInternalRecord->bContentRead)
        {
            pstRingPoolRes->s32UnReadRecordNum--;
        }
        pstRingPoolInfo->u32EndOffset = recordBegOffset;
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
        MI_SYS_FILL_LINE_NUM(1304, pstInternalRecord, sizeof(*pstInternalRecord));
        CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
        bWakeUp = TRUE;
    }

    while (!CAM_OS_LIST_EMPTY(&pstRingPoolRes->rec_info_list))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->rec_info_list, MI_SYS_Ringpool_Record_t, rec_queue_node);
        pstPrevRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);
        MI_SYS_BUG_ON(1324, !pstPrevRingPoolInfo);

        if (pstPrevRingPoolInfo != pstRingPoolInfo)
        {
            break;
        }

        MI_SYS_BUG_ON(1329, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
        MI_SYS_BUG_ON(1330, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        MI_SYS_BUG_ON(1332, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(1333, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstInternalRecord->bContentClosed || pstInternalRecord->bContentRead)
        {
            break;
        }

        pstRingPoolRes->s32UnReadRecordNum--;
        pstRingPoolInfo->u32EndOffset = recordBegOffset;
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_queue_node);
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
        MI_SYS_FILL_LINE_NUM(1343, pstInternalRecord, sizeof(*pstInternalRecord));
        CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
        bWakeUp = TRUE;
    }

    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolInfo->spinlock_of_recordlist);
    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    if (bWakeUp)
    {
        CamOsConditionWakeUpAll(&pstRingPoolRes->wait_queue);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_ReleaseTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_SYS_Ringpool_Info_t *pstRingPoolInfo = NULL;
    MI_U32 recordBegOffset;
    MI_BOOL bWakeUp = FALSE;

    MI_SYS_BUG_ON(1387, !pstRingPoolRes);
    MI_SYS_BUG_ON(1388, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1389, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    RINGPOOL_LOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    if (CAM_OS_LIST_EMPTY(&pstRingPoolRes->rec_info_list))
    {
        RINGPOOL_UNLOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->rec_info_list, MI_SYS_Ringpool_Record_t, rec_queue_node);
    pstRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);

    RINGPOOL_LOCK(bFromISR, &pstRingPoolInfo->spinlock_of_recordlist);

    MI_SYS_BUG_ON(1428, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(1429, !pstInternalRecord->stContentRecord.VA_In_Kernel);
    recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(1431, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(1432, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    pstRingPoolInfo->u32EndOffset = recordBegOffset;
    if (pstInternalRecord->bContentClosed)
    {
        if (!pstInternalRecord->bContentRead)
        {
            pstRingPoolRes->s32UnReadContentClosedNum--;
        }
        pstRingPoolRes->s32TotalContentClosedNum--;
    }
    if (!pstInternalRecord->bContentRead)
    {
        pstRingPoolRes->s32UnReadRecordNum--;
    }
    CAM_OS_LIST_DEL(&pstInternalRecord->rec_queue_node);
    CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
    MI_SYS_FILL_LINE_NUM(1452, pstInternalRecord, sizeof(*pstInternalRecord));
    CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
    bWakeUp = TRUE;

    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolInfo->spinlock_of_recordlist);
    RINGPOOL_UNLOCK(bFromISR, &pstRingPoolRes->spinlock_of_rec_info_list);

    if (bWakeUp)
    {
        CamOsConditionWakeUpAll(&pstRingPoolRes->wait_queue);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    MI_SYS_BUG_ON(1485, !pstRingPoolRes);
    MI_SYS_BUG_ON(1486, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!u32MinAllocSize || u32MinAllocSize >= pstRingPoolRes->stConfig.u32SizeOfPool)
    {
        DBG_ERR(1490, "u32MinAllocSize:0x%x is invalid\n", u32MinAllocSize);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstRingPoolRes->stConfig.u32MinAllocSize = ALIGN(u32MinAllocSize, pstRingPoolRes->stConfig.u32Alignment);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_GetConfig(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Config_t *pstRingPoolConfig)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    MI_SYS_BUG_ON(1503, !pstRingPoolRes);
    MI_SYS_BUG_ON(1504, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1505, !pstRingPoolConfig);

    *pstRingPoolConfig = pstRingPoolRes->stConfig;
    return MI_SUCCESS;
}
