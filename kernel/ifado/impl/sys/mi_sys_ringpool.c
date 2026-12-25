#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "../../interface/include/sys/mi_sys_impl.h"
#include "mi_sys_ringpool.h"
#include "mi_sys_local.h"

#define MI_SYS_RINGPOOL_MAGIC 0x524e4750

#define ALIGN_UP(x, align) (((x) + ((align)-1)) / (align) * (align))

MI_SYS_Ringpool_Info_t *MI_SYS_Ringpool_FindRingPoolByRecord(MI_SYS_Ringpool_Res_t *pstRingPoolRes, const MI_SYS_RingPool_Record_t *pNextContentRecord);
MI_S32 MI_SYS_Ringpool_RingPoolUnref(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_SYS_Ringpool_Res_t *pstRingPoolRes);

CamOsMemCache_t g_miSysRingpoolRecordCachep;

static void _MI_SYS_Ringpool_LockRes(CamOsSpinlock_t *pstLock, MI_BOOL bNonIsrUsageOnly, MI_BOOL bIsr)
{
    if (bIsr || bNonIsrUsageOnly)
    {
        CamOsSpinLock(pstLock);
    }
    else
    {
        CamOsSpinLockIrqSave(pstLock);
    }
}

static void _MI_SYS_Ringpool_UnLockRes(CamOsSpinlock_t *pstLock, MI_BOOL bNonIsrUsageOnly, MI_BOOL bIsr)
{
    if (bIsr || bNonIsrUsageOnly)
    {
        CamOsSpinUnlock(pstLock);
    }
    else
    {
        CamOsSpinUnlockIrqRestore(pstLock);
    }
}

MI_S32 MI_SYS_Ringpool_Create(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, MI_SYS_RingPool_Config_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 ret;
    int index;

    if (!pHandle || !pstRingPoolConfig || !pstRingPoolConfig->u32RingPoolNum
        || pstRingPoolConfig->u32RingPoolNum > sizeof(pstRingPoolRes->astRingPoolInfo) / sizeof(pstRingPoolRes->astRingPoolInfo[0])
        || pstRingPoolConfig->u32SizeOfPool > 0x40000000 / pstRingPoolConfig->u32RingPoolNum
        || pstRingPoolConfig->u32SizeOfPool <= pstRingPoolConfig->u32Alignment
        || (pstRingPoolConfig->u32Alignment & (pstRingPoolConfig->u32Alignment - 1))
        || pstRingPoolConfig->u32MinAllocSize >= pstRingPoolConfig->u32SizeOfPool)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstRingPoolRes = CamOsMemAlloc(sizeof(MI_SYS_Ringpool_Res_t));
    if (!pstRingPoolRes)
    {
        return MI_ERR_SYS_NOMEM;
    }
    CamOsMemset(pstRingPoolRes, 0, sizeof(MI_SYS_Ringpool_Res_t));

    pstRingPoolRes->u32MagicNumber = MI_SYS_RINGPOOL_MAGIC;
    pstRingPoolRes->u32RingPoolNum = pstRingPoolConfig->u32RingPoolNum;
    pstRingPoolRes->s16ChnId = s16ChnId;
    pstRingPoolRes->bByFrame = pstRingPoolConfig->bByFrame;
    pstRingPoolRes->bNonIsrUsageOnly = pstRingPoolConfig->bNonIsrUsageOnly;
    pstRingPoolRes->s32TotalContentClosedNum = 0;
    pstRingPoolRes->s32UnReadContentClosedNum = 0;
    pstRingPoolRes->s32UnReadRecordNum = 0;
    CamOsConditionInit(&pstRingPoolRes->wait_queue);
    CAM_OS_INIT_LIST_HEAD(&pstRingPoolRes->rec_info_list);
    CamOsSpinInit(&pstRingPoolRes->spinlock_of_rec_info_list);

    CamOsMemcpy(&pstRingPoolRes->stConfig, pstRingPoolConfig, sizeof(pstRingPoolRes->stConfig));
    if (!pstRingPoolRes->stConfig.u32Alignment)
    {
        pstRingPoolRes->stConfig.u32Alignment = 32;
    }
    pstRingPoolRes->stConfig.u32SizeOfPool =
        CAM_OS_ALIGN_UP(ALIGN_UP(pstRingPoolRes->stConfig.u32SizeOfPool, pstRingPoolRes->stConfig.u32Alignment), 4096);
    if (!pstRingPoolRes->stConfig.u32MinAllocSize)
    {
        pstRingPoolRes->stConfig.u32MinAllocSize = pstRingPoolRes->stConfig.u32Alignment;
    }
    pstRingPoolRes->stConfig.u32MinAllocSize =
        ALIGN_UP(pstRingPoolRes->stConfig.u32MinAllocSize, pstRingPoolRes->stConfig.u32Alignment);

    ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(miSysDrvHandle, s16ChnId, NULL, strRingPoolName,
                                        pstRingPoolRes->stConfig.u32SizeOfPool * pstRingPoolConfig->u32RingPoolNum,
                                        &pstRingPoolRes->astRingPoolInfo[0].PA, TRUE);
    if (ret != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SYS_NOMEM;
        goto ERR_FREE_POOL_INFO;
    }

    pstRingPoolRes->astRingPoolInfo[0].VA_In_Kernel =
        g_mi_sys_internal_apis.mi_sys_Vmap(pstRingPoolRes->astRingPoolInfo[0].PA,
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
        DBG_INFO(167, "pstRingPoolInfo[0x%px] PA[0x%llx] VA[0x%px] u32SizeOfPool[0x%x]\n", &pstRingPoolRes->astRingPoolInfo[index],
                 pstRingPoolRes->astRingPoolInfo[index].PA, pstRingPoolRes->astRingPoolInfo[index].VA_In_Kernel, pstRingPoolRes->stConfig.u32SizeOfPool);
        CamOsAtomicSet(&pstRingPoolRes->astRingPoolInfo[index].refCnt, 1);
        CamOsSpinInit(&pstRingPoolRes->astRingPoolInfo[index].spinlock_of_recordlist);
        CAM_OS_INIT_LIST_HEAD(&pstRingPoolRes->astRingPoolInfo[index].list_of_record);
    }

    *pHandle = pstRingPoolRes;
    return s32Ret;

ERR_FREE_MMA_BUF:
    g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(miSysDrvHandle, s16ChnId, pstRingPoolRes->astRingPoolInfo[0].PA);
ERR_FREE_POOL_INFO:
    CamOsMemRelease(pstRingPoolRes);
    return s32Ret;
}

MI_SYS_Ringpool_Info_t *MI_SYS_Ringpool_FindRingPoolByRecord(MI_SYS_Ringpool_Res_t *pstRingPoolRes, const MI_SYS_RingPool_Record_t *pNextContentRecord)
{
    int index = (pNextContentRecord->PA - pstRingPoolRes->astRingPoolInfo[0].PA) / pstRingPoolRes->stConfig.u32SizeOfPool;

    MI_SYS_BUG_ON(190, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
    return &pstRingPoolRes->astRingPoolInfo[index];
}

MI_S32 MI_SYS_Ringpool_RingPoolUnref(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_SYS_Ringpool_Res_t *pstRingPoolRes)
{
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_SYS_Ringpool_Record_t *pstTempInternalRecord;
    MI_S32 refcnt = 0;
    int i;

    for (i = 0; i < pstRingPoolRes->u32RingPoolNum; i++)
    {
        refcnt += CamOsAtomicDecReturn(&pstRingPoolRes->astRingPoolInfo[i].refCnt);
    }

    MI_SYS_BUG_ON(207, refcnt < 0);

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
                CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
            }
            CamOsSpinUnlockIrqRestore(&pstRingPoolRes->astRingPoolInfo[i].spinlock_of_recordlist);
            DBG_INFO(227, "pstRingPoolInfo[0x%px] PA[0x%llx] VA[0x%px] u32SizeOfPool[0x%x]\n", &pstRingPoolRes->astRingPoolInfo[i],
                     pstRingPoolRes->astRingPoolInfo[i].PA, pstRingPoolRes->astRingPoolInfo[i].VA_In_Kernel, pstRingPoolRes->stConfig.u32SizeOfPool);
        }
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);

        for (i = 0; i < pstRingPoolRes->u32RingPoolNum; i++)
        {
            CamOsSpinDeinit(&pstRingPoolRes->astRingPoolInfo[i].spinlock_of_recordlist);
        }
        CamOsSpinDeinit(&pstRingPoolRes->spinlock_of_rec_info_list);

        g_mi_sys_internal_apis.mi_sys_UnVmap(pstRingPoolRes->astRingPoolInfo[0].VA_In_Kernel);
        g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(miSysDrvHandle, s16ChnId, pstRingPoolRes->astRingPoolInfo[0].PA);
        CamOsMemRelease(pstRingPoolRes);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_Destory(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_SYS_RINGPOOL_HANDLE handle)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    MI_SYS_BUG_ON(250, !pstRingPoolRes);
    MI_SYS_BUG_ON(251, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    CamOsConditionDeinit(&pstRingPoolRes->wait_queue);

    return MI_SYS_Ringpool_RingPoolUnref(miSysDrvHandle, s16ChnId, pstRingPoolRes);
}

static MI_S32 _MI_SYS_Ringpool_GetRingPoolFreeSpace(MI_SYS_Ringpool_Res_t *pstRingPoolRes, MI_SYS_Ringpool_Info_t *pstRingPoolInfo, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_BOOL bPosRest)
{
    MI_S32 recordBegOffset;
    MI_S32 recordEndOffset;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;

    MI_SYS_BUG_ON(263, !pstRingPoolInfo);
    if (!pNextFreeSpace)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (bPosRest)
    {
        if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA;
            pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool;
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
            pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
            return MI_SUCCESS;
        }
    }
    else if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
    {
        recordEndOffset = pstRingPoolInfo->u32EndOffset;
        MI_SYS_BUG_ON(275, recordEndOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(276, recordEndOffset > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset >= pstRingPoolRes->stConfig.u32MinAllocSize)
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA + recordEndOffset;
            pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset;
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + recordEndOffset;
            pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
        }
        else
        {
            pNextFreeSpace->PA = pstRingPoolInfo->PA;
            pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool;
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
            pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
        }
        return MI_SUCCESS;
    }

    pstInternalRecord = CAM_OS_LIST_FIRST_ENTRY(&pstRingPoolInfo->list_of_record, MI_SYS_Ringpool_Record_t, rec_node);
    MI_SYS_BUG_ON(306, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(307, !pstInternalRecord->stContentRecord.u32Length);
    recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(309, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(310, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, MI_SYS_Ringpool_Record_t, rec_node);
    MI_SYS_BUG_ON(315, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(316, !pstInternalRecord->stContentRecord.u32Length);
    recordEndOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(318, recordEndOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(319, recordEndOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordEndOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    recordEndOffset = ALIGN_UP(recordEndOffset + pstInternalRecord->stContentRecord.u32Length, pstRingPoolRes->stConfig.u32Alignment);
    MI_SYS_BUG_ON(324, recordEndOffset > pstRingPoolRes->stConfig.u32SizeOfPool);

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
        pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
        return MI_SUCCESS;
    }

USE_HEAD:
    pNextFreeSpace->PA = pstRingPoolInfo->PA;
    pNextFreeSpace->u32Length = recordBegOffset;
    pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel;
    pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
    return MI_SUCCESS;

USE_TAIL:
    pNextFreeSpace->PA = pstRingPoolInfo->PA + recordEndOffset;
    pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset;
    pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->VA_In_Kernel + recordEndOffset;
    pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_GetTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    MI_SYS_BUG_ON(372, !pstRingPoolRes);
    MI_SYS_BUG_ON(373, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!pNextFreeSpace)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    CamOsMemset(pNextFreeSpace, 0, sizeof(MI_SYS_RingPool_Record_t));
    pNextFreeSpace->PA = pstRingPoolRes->astRingPoolInfo[0].PA;
    pNextFreeSpace->VA_In_Kernel = pstRingPoolRes->astRingPoolInfo[0].VA_In_Kernel;
    pNextFreeSpace->u32Length = pstRingPoolRes->u32RingPoolNum * pstRingPoolRes->stConfig.u32SizeOfPool;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_EnsureTailSpace(MI_SYS_RINGPOOL_HANDLE handle, MI_SYS_RingPool_Record_t *pNextFreeSpace, MI_SYS_RingPool_Record_t *pPrevFreeSpace, MI_BOOL bPosRest, MI_BOOL bIsr)
{
    MI_S32 ret = MI_SUCCESS;
    int index;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Info_t *pstRingPoolInfo = NULL;
    MI_SYS_Ringpool_Info_t *pstTmpRingPoolInfo;

    MI_SYS_BUG_ON(397, !pstRingPoolRes);
    MI_SYS_BUG_ON(398, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (bIsr)
    {
        MI_SYS_BUG_ON(401, CamOsInInterrupt() != CAM_OS_OK);
    }
    else
    {
        MI_SYS_BUG_ON(405, CamOsInInterrupt() == CAM_OS_OK);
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

    _MI_SYS_Ringpool_LockRes(&pstRingPoolInfo->spinlock_of_recordlist, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    ret = _MI_SYS_Ringpool_GetRingPoolFreeSpace(pstRingPoolRes, pstRingPoolInfo, pNextFreeSpace, bPosRest);
    if (ret != MI_SUCCESS)
    {
        goto out;
    }

    pstRingPoolInfo->bBufLock = TRUE;

out:
    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolInfo->spinlock_of_recordlist, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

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

static MI_S32 _MI_SYS_Ringpool_DumpRecordInfo(MI_SYS_Ringpool_Res_t *pstRingPoolRes, MI_SYS_Ringpool_Info_t *pstRingPoolInfo)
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
        ret = _MI_SYS_Ringpool_DumpRecordInfo(pstRingPoolRes, pstRingPoolInfo);
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->spinlock_of_recordlist);
    }

    return ret;
}

static MI_S32 _MI_SYS_Ringpool_GetHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_BOOL bIsr, MI_BOOL bPutBack)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_S32 recordBegOffset;

    MI_SYS_BUG_ON(592, !pstRingPoolRes);
    MI_SYS_BUG_ON(593, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(594, (CAM_OS_OK != CamOsInInterrupt() && bIsr) || (CAM_OS_OK == CamOsInInterrupt() && !bIsr));

    if (!pNextContentRecord)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    _MI_SYS_Ringpool_LockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if ((bPutBack ? pstInternalRecord->bContentRead : !pstInternalRecord->bContentRead)
            && pstInternalRecord->s16ChnId == s16ChnId)
        {
            {
                int index = (pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[0].PA) / pstRingPoolRes->stConfig.u32SizeOfPool;

                MI_SYS_BUG_ON(616, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
                MI_SYS_BUG_ON(617, pstInternalRecord->stContentRecord.PA < pstRingPoolRes->astRingPoolInfo[0].PA);
                MI_SYS_BUG_ON(618, !pstInternalRecord->stContentRecord.VA_In_Kernel);
                recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[index].PA;
                MI_SYS_BUG_ON(620, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
                MI_SYS_BUG_ON(621, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);
            }
            if (!bPutBack)
            {
                if (bReadFlag)
                {
                    pstInternalRecord->bContentRead = TRUE;
                    pstRingPoolRes->s32UnReadRecordNum--;
                    if (pstInternalRecord->bContentClosed)
                    {
                        pstRingPoolRes->s32UnReadContentClosedNum--;
                    }
                }
            }
            else
            {
                pstInternalRecord->bContentRead = FALSE;
                pstRingPoolRes->s32UnReadRecordNum++;
                if (pstInternalRecord->bContentClosed)
                {
                    pstRingPoolRes->s32UnReadContentClosedNum++;
                }
            }
            CamOsMemcpy(pNextContentRecord, &pstInternalRecord->stContentRecord, sizeof(*pNextContentRecord));
            goto OUT;
        }
    }
    ret = MI_ERR_SYS_FAILED;

OUT:
    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    return ret;
}

static MI_S32 _MI_SYS_Ringpool_GetHeadRecordWithPA(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_PHY PA, MI_BOOL bReadFlag)
{
    const MI_BOOL bIsr = FALSE;
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_S32 recordBegOffset;

    MI_SYS_BUG_ON(669, !pstRingPoolRes);
    MI_SYS_BUG_ON(670, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(671, (CAM_OS_OK != CamOsInInterrupt() && bIsr) || (CAM_OS_OK == CamOsInInterrupt() && !bIsr));

    _MI_SYS_Ringpool_LockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if (pstInternalRecord->bContentRead && pstInternalRecord->s16ChnId == s16ChnId && pstInternalRecord->stContentRecord.PA == PA)
        {
            {
                int index = (PA - pstRingPoolRes->astRingPoolInfo[0].PA) / pstRingPoolRes->stConfig.u32SizeOfPool;

                MI_SYS_BUG_ON(689, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
                MI_SYS_BUG_ON(690, pstInternalRecord->stContentRecord.PA < pstRingPoolRes->astRingPoolInfo[0].PA);
                MI_SYS_BUG_ON(691, !pstInternalRecord->stContentRecord.VA_In_Kernel);
                recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[index].PA;
                MI_SYS_BUG_ON(693, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
                MI_SYS_BUG_ON(694, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);
            }
            pstInternalRecord->bContentRead = FALSE;
            pstRingPoolRes->s32UnReadRecordNum++;
            if (pstInternalRecord->bContentClosed)
            {
                pstRingPoolRes->s32UnReadContentClosedNum++;
            }
            goto OUT;
        }
    }
    ret = MI_ERR_SYS_FAILED;

OUT:
    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    return ret;
}

static MI_S32 _MI_SYS_Ringpool_GetHeadUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag)
{
    const MI_BOOL bIsr = FALSE;
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_S32 recordBegOffset;

    MI_SYS_BUG_ON(740, !pstRingPoolRes);
    MI_SYS_BUG_ON(741, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(742, (CAM_OS_OK != CamOsInInterrupt() && bIsr) || (CAM_OS_OK == CamOsInInterrupt() && !bIsr));

    if (!pNextContentRecord)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    _MI_SYS_Ringpool_LockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if (pstInternalRecord->s16ChnId == s16ChnId)
        {
            {
                int index = (pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[0].PA) / pstRingPoolRes->stConfig.u32SizeOfPool;

                MI_SYS_BUG_ON(764, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
                MI_SYS_BUG_ON(765, pstInternalRecord->stContentRecord.PA < pstRingPoolRes->astRingPoolInfo[0].PA);
                MI_SYS_BUG_ON(766, !pstInternalRecord->stContentRecord.VA_In_Kernel);
                recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[index].PA;
                MI_SYS_BUG_ON(768, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
                MI_SYS_BUG_ON(769, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);
            }
            if (bReadFlag)
            {
                if (!pstInternalRecord->bContentRead)
                {
                    if (pstInternalRecord->bContentClosed)
                    {
                        pstRingPoolRes->s32UnReadContentClosedNum--;
                    }
                    pstRingPoolRes->s32UnReadRecordNum--;
                }
                pstInternalRecord->bContentRead = TRUE;
            }
            CamOsMemcpy(pNextContentRecord, &pstInternalRecord->stContentRecord, sizeof(*pNextContentRecord));
            goto OUT;
        }
    }
    ret = MI_ERR_SYS_FAILED;

OUT:
    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    return ret;
}

MI_S32 MI_SYS_Ringpool_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag)
{
    return _MI_SYS_Ringpool_GetHeadRecord(handle, s16ChnId, pNextContentRecord, bReadFlag, TRUE, FALSE);
}

MI_S32 MI_SYS_Ringpool_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    ret = _MI_SYS_Ringpool_GetHeadRecord(handle, s16ChnId, pNextContentRecord, bReadFlag, FALSE, FALSE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s16ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = _MI_SYS_Ringpool_GetHeadRecord(handle, s16ChnId, pNextContentRecord, bReadFlag, FALSE, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_Ringpool_PutHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    ret = _MI_SYS_Ringpool_GetHeadRecord(handle, s16ChnId, pNextContentRecord, bReadFlag, FALSE, TRUE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s16ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = _MI_SYS_Ringpool_GetHeadRecord(handle, s16ChnId, pNextContentRecord, bReadFlag, FALSE, TRUE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_Ringpool_PutHeadRecordWithPATimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_PHY PA, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    ret = _MI_SYS_Ringpool_GetHeadRecordWithPA(handle, s16ChnId, PA, bReadFlag);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s16ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = _MI_SYS_Ringpool_GetHeadRecordWithPA(handle, s16ChnId, PA, bReadFlag)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_Ringpool_GetHeadRecordUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_SYS_RingPool_Record_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    ret = _MI_SYS_Ringpool_GetHeadUnrelease(handle, s16ChnId, pNextContentRecord, FALSE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s16ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->wait_queue,
                                (ret = _MI_SYS_Ringpool_GetHeadRecord(handle, s16ChnId, pNextContentRecord, FALSE, FALSE, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_Ringpool_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_SYS_Ringpool_Info_t *pstRingPoolInfo;
    MI_U32 recordBegOffset;
    MI_BOOL bWakeUp = FALSE;
    MI_BOOL bFind = FALSE;

    MI_SYS_BUG_ON(909, !pstRingPoolRes);
    MI_SYS_BUG_ON(910, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(911, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    _MI_SYS_Ringpool_LockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if (pstInternalRecord->s16ChnId == s16ChnId)
        {
            bFind = TRUE;
            break;
        }
    }

    if (!bFind)
    {
        _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);

    _MI_SYS_Ringpool_LockRes(&pstRingPoolInfo->spinlock_of_recordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    MI_SYS_BUG_ON(935, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(936, !pstInternalRecord->stContentRecord.VA_In_Kernel);
    recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(938, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(939, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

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
    CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
    bWakeUp = TRUE;

    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolInfo->spinlock_of_recordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (bWakeUp)
    {
        CamOsConditionWakeUpAll(&pstRingPoolRes->wait_queue);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(977, !pstRingPoolRes);
    MI_SYS_BUG_ON(978, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(979, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    _MI_SYS_Ringpool_LockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (pstRingPoolRes->s16ChnId == -1)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
        {
            if (pstInternalRecord->s16ChnId == s16ChnId && pstInternalRecord->bContentClosed)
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

    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(1014, !pstRingPoolRes);
    MI_SYS_BUG_ON(1015, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1016, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    _MI_SYS_Ringpool_LockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (pstRingPoolRes->s16ChnId == -1)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
        {
            if ((!pstRingPoolRes->bByFrame || pstInternalRecord->bContentClosed)
                && !pstInternalRecord->bContentRead && pstInternalRecord->s16ChnId == s16ChnId)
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

    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_U32 u32Total = 0;
    MI_BOOL bFindClosed = FALSE;

    MI_SYS_BUG_ON(1058, !pstRingPoolRes);
    MI_SYS_BUG_ON(1059, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1060, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    _MI_SYS_Ringpool_LockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if ((bFromISR || !pstInternalRecord->bContentRead) && pstInternalRecord->s16ChnId == s16ChnId)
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

    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_SYS_RingPool_Record_t *pNextContentRecord)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Info_t *pstRingPoolInfo;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_S32 ret = MI_SUCCESS;
    MI_BOOL bWakeUp = FALSE;
    MI_SYS_Ringpool_Info_t *pstPrevRingPoolInfo;
    MI_SYS_Ringpool_Record_t *pstPrevInternalRecord;

    MI_SYS_BUG_ON(1110, !pstRingPoolRes);
    MI_SYS_BUG_ON(1111, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1112, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));
    MI_SYS_BUG_ON(1113, !pNextContentRecord);

    _MI_SYS_Ringpool_LockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (bFromISR || pstRingPoolRes->bNonIsrUsageOnly)
    {
        pstInternalRecord = CamOsMemCacheAllocAtomic(&g_miSysRingpoolRecordCachep);
    }
    else
    {
        pstInternalRecord = CamOsMemCacheAlloc(&g_miSysRingpoolRecordCachep);
    }

    if (!pstInternalRecord)
    {
        DBG_ERR(1128, "no mem error\n");
        ret = MI_ERR_SYS_NOMEM;
        goto UNLOCK_REC_INFO_RET;
    }

    pstRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, pNextContentRecord);
    MI_SYS_BUG_ON(1134, !pstRingPoolInfo);

    _MI_SYS_Ringpool_LockRes(&pstRingPoolInfo->spinlock_of_recordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (pNextContentRecord->PA < pstRingPoolInfo->PA || !pNextContentRecord->u32Length
        || (pNextContentRecord->PA + pNextContentRecord->u32Length > pstRingPoolInfo->PA + pstRingPoolRes->stConfig.u32SizeOfPool))
    {
        DBG_WRN(1146, "pNextContentRecord(%llx, %u)\n", pNextContentRecord->PA, pNextContentRecord->u32Length);
        DBG_WRN(1147, "pstRingPoolInfo(%llx, %u)\n", pstRingPoolInfo->PA, pstRingPoolRes->stConfig.u32SizeOfPool);
    }
    MI_SYS_BUG_ON(1149, pNextContentRecord->PA < pstRingPoolInfo->PA || !pNextContentRecord->u32Length || (pNextContentRecord->PA + pNextContentRecord->u32Length > pstRingPoolInfo->PA + pstRingPoolRes->stConfig.u32SizeOfPool));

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
    pstInternalRecord->s16ChnId = s16ChnId;
    CamOsMemcpy(&pstInternalRecord->stContentRecord, pNextContentRecord, sizeof(pstInternalRecord->stContentRecord));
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
        MI_SYS_BUG_ON(1196, !pstPrevRingPoolInfo);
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

    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolInfo->spinlock_of_recordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

UNLOCK_REC_INFO_RET:
    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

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

    MI_SYS_BUG_ON(1247, !pstRingPoolRes);
    MI_SYS_BUG_ON(1248, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1249, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    _MI_SYS_Ringpool_LockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    pstRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, pNextFreeSpace);

    _MI_SYS_Ringpool_LockRes(&pstRingPoolInfo->spinlock_of_recordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    pstRingPoolInfo->bBufLock = bLock;

    while (!CAM_OS_LIST_EMPTY(&pstRingPoolInfo->list_of_record))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->list_of_record, MI_SYS_Ringpool_Record_t, rec_node);
        MI_SYS_BUG_ON(1263, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
        MI_SYS_BUG_ON(1264, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        MI_SYS_BUG_ON(1266, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(1267, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstInternalRecord->bContentClosed || !pstInternalRecord->bPendingInRingPoolInfo)
        {
            break;
        }

        if (!pstInternalRecord->bContentRead)
        {
            pstRingPoolRes->s32UnReadRecordNum--;
        }
        pstRingPoolInfo->u32EndOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
        CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
        bWakeUp = TRUE;
    }

    while (!CAM_OS_LIST_EMPTY(&pstRingPoolRes->rec_info_list))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->rec_info_list, MI_SYS_Ringpool_Record_t, rec_queue_node);
        pstPrevRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);
        MI_SYS_BUG_ON(1300, !pstPrevRingPoolInfo);

        if (pstPrevRingPoolInfo != pstRingPoolInfo)
        {
            break;
        }

        MI_SYS_BUG_ON(1305, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
        MI_SYS_BUG_ON(1306, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        MI_SYS_BUG_ON(1308, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(1309, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstInternalRecord->bContentClosed || pstInternalRecord->bContentRead)
        {
            break;
        }

        pstRingPoolRes->s32UnReadRecordNum--;
        pstRingPoolInfo->u32EndOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_queue_node);
        CAM_OS_LIST_DEL(&pstInternalRecord->rec_node);
        CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
        bWakeUp = TRUE;
    }

    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolInfo->spinlock_of_recordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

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

    MI_SYS_BUG_ON(1347, !pstRingPoolRes);
    MI_SYS_BUG_ON(1348, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_BUG_ON(1349, (CAM_OS_OK != CamOsInInterrupt() && bFromISR) || (CAM_OS_OK == CamOsInInterrupt() && !bFromISR));

    _MI_SYS_Ringpool_LockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (CAM_OS_LIST_EMPTY(&pstRingPoolRes->rec_info_list))
    {
        DBG_INFO(1355, "pstRingPoolRes[0x%px] list is empty\n", pstRingPoolRes);
        _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->rec_info_list, MI_SYS_Ringpool_Record_t, rec_queue_node);
    pstRingPoolInfo = MI_SYS_Ringpool_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);
    _MI_SYS_Ringpool_LockRes(&pstRingPoolInfo->spinlock_of_recordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    MI_SYS_BUG_ON(1367, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->PA);
    MI_SYS_BUG_ON(1368, !pstInternalRecord->stContentRecord.VA_In_Kernel);
    recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
    MI_SYS_BUG_ON(1370, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(1371, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    pstRingPoolInfo->u32EndOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->PA;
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
    CamOsMemCacheFree(&g_miSysRingpoolRecordCachep, pstInternalRecord);
    bWakeUp = TRUE;

    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolInfo->spinlock_of_recordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
    _MI_SYS_Ringpool_UnLockRes(&pstRingPoolRes->spinlock_of_rec_info_list, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (bWakeUp)
    {
        CamOsConditionWakeUpAll(&pstRingPoolRes->wait_queue);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;

    MI_SYS_BUG_ON(1408, !pstRingPoolRes);
    MI_SYS_BUG_ON(1409, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!u32MinAllocSize || u32MinAllocSize >= pstRingPoolRes->stConfig.u32SizeOfPool)
    {
        DBG_ERR(1413, "u32MinAllocSize:0x%x is invalid\n", u32MinAllocSize);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstRingPoolRes->stConfig.u32MinAllocSize = ALIGN_UP(u32MinAllocSize, pstRingPoolRes->stConfig.u32Alignment);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_Ringpool_ModifyStreamStartPa(MI_SYS_RINGPOOL_HANDLE handle, MI_PHY phyStreamStartPa, MI_PHY phyNewPa)
{
    MI_SYS_Ringpool_Res_t *pstRingPoolRes = (MI_SYS_Ringpool_Res_t *)handle;
    MI_SYS_Ringpool_Record_t *pstInternalRecord;
    MI_S32 ret = MI_ERR_SYS_FAILED;

    MI_SYS_BUG_ON(1429, !pstRingPoolRes);
    MI_SYS_BUG_ON(1430, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    CamOsSpinLockIrqSave(&pstRingPoolRes->spinlock_of_rec_info_list);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->rec_info_list, rec_queue_node)
    {
        if (pstInternalRecord->stContentRecord.phyStreamStartPa == phyStreamStartPa)
        {
            if (phyNewPa < pstInternalRecord->stContentRecord.PA || phyNewPa >= pstInternalRecord->stContentRecord.PA + pstInternalRecord->stContentRecord.u32Length)
            {
                DBG_ERR(1441, "phyNewPa 0x%llx may set error, InternalRecord start at 0x%llx, and length 0x%x\n", phyNewPa, pstInternalRecord->stContentRecord.PA, pstInternalRecord->stContentRecord.u32Length);
                break;
            }
            pstInternalRecord->stContentRecord.phyStreamStartPa = phyNewPa;
            ret = MI_SUCCESS;
            break;
        }
    }
    CamOsSpinUnlockIrqRestore(&pstRingPoolRes->spinlock_of_rec_info_list);

    return ret;
}
