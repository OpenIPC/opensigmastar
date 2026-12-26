#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_inferGraph.h"
#include "mi_sys_modparam.h"
#include "mi_sys_frc.h"
#include "mi_sys_impl.h"
#include "mi_sys_ringpool.h"
#include "sys_macros.h"

#define MI_SYS_RINGPOOL_MAGIC 0x524e4750

#define ALIGN_UP(x, align) (((x) + ((align)-1)) / (align) * (align))

#define MI_SYS_RINGPOOL_BUG_ON_CONTEXT(line, bIsr)            \
    do                                                        \
    {                                                         \
        if (CAM_OS_OK != CamOsInInterrupt() && (bIsr))        \
        {                                                     \
            MI_SYS_PROC_BugOn(line);                          \
        }                                                     \
        else if (CAM_OS_OK == CamOsInInterrupt() && !(bIsr))  \
        {                                                     \
            MI_SYS_PROC_BugOn(line);                          \
        }                                                     \
    } while (0)

MI_SYS_RINGPOOL_Info_t *MI_SYS_RINGPOOL_FindRingPoolByRecord(MI_SYS_RINGPOOL_Res_t *pstRingPoolRes, const mi_sys_RingPoolRecord_t *pNextContentRecord);
MI_S32 MI_SYS_RINGPOOL_RingPoolUnref(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_SYS_RINGPOOL_Res_t *pstRingPoolRes);

CamOsMemCache_t gp_miSysRingpoolRecordCachep;

static void _MI_SYS_RINGPOOL_LockRes(CamOsSpinlock_t *pstSpinlock, MI_BOOL bNonIsrUsageOnly, MI_BOOL bFromISR)
{
    if (bFromISR || bNonIsrUsageOnly)
    {
        CamOsSpinLock(pstSpinlock);
    }
    else
    {
        CamOsSpinLockIrqSave(pstSpinlock);
    }
}

static void _MI_SYS_RINGPOOL_UnLockRes(CamOsSpinlock_t *pstSpinlock, MI_BOOL bNonIsrUsageOnly, MI_BOOL bFromISR)
{
    if (bFromISR || bNonIsrUsageOnly)
    {
        CamOsSpinUnlock(pstSpinlock);
    }
    else
    {
        CamOsSpinUnlockIrqRestore(pstSpinlock);
    }
}

MI_S32 MI_SYS_RINGPOOL_Create(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_U8 *strMMAHeapName, MI_U8 *strRingPoolName, mi_sys_RingPoolConfig_t *pstRingPoolConfig, MI_SYS_RINGPOOL_HANDLE *pHandle)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes;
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

    pstRingPoolRes = CamOsMemAlloc(sizeof(MI_SYS_RINGPOOL_Res_t));
    if (!pstRingPoolRes)
    {
        return MI_ERR_SYS_NOMEM;
    }
    CamOsMemset(pstRingPoolRes, 0, sizeof(MI_SYS_RINGPOOL_Res_t));

    pstRingPoolRes->u32MagicNumber = MI_SYS_RINGPOOL_MAGIC;
    pstRingPoolRes->u32RingPoolNum = pstRingPoolConfig->u32RingPoolNum;
    pstRingPoolRes->bByFrame = pstRingPoolConfig->bByFrame;
    pstRingPoolRes->s16ChnId = s16ChnId;
    pstRingPoolRes->u32TotalContentClosedNum = 0;
    pstRingPoolRes->u32UnReadContentClosedNum = 0;
    pstRingPoolRes->u32TotalSliceClosedNum = 0;
    pstRingPoolRes->u32UnReadSliceClosedNum = 0;
    pstRingPoolRes->u32UnReadRecordNum = 0;
    pstRingPoolRes->bNonIsrUsageOnly = pstRingPoolConfig->bNonIsrUsageOnly;
    CamOsConditionInit(&pstRingPoolRes->pstWaitQueue);
    CAM_OS_INIT_LIST_HEAD(&pstRingPoolRes->stRecInfoList);
    CamOsSpinInit(&pstRingPoolRes->pstSpinlockOfRecInfoList);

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

    ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(miSysDrvHandle, s16ChnId, NULL, strRingPoolName,
                                        pstRingPoolRes->stConfig.u32SizeOfPool * pstRingPoolConfig->u32RingPoolNum,
                                        &pstRingPoolRes->astRingPoolInfo[0].phyAddr, TRUE);
    if (ret != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SYS_NOMEM;
        goto ERR_FREE_POOL_INFO;
    }

    pstRingPoolRes->astRingPoolInfo[0].pVaInKernel =
        g_miSysInternalApis.mi_sys_Vmap(pstRingPoolRes->astRingPoolInfo[0].phyAddr,
                    pstRingPoolRes->stConfig.u32SizeOfPool * pstRingPoolConfig->u32RingPoolNum, FALSE);
    if (!pstRingPoolRes->astRingPoolInfo[0].pVaInKernel)
    {
        s32Ret = MI_ERR_SYS_NOVASAPCE;
        goto ERR_FREE_MMA_BUF;
    }

    for (index = 0; index < pstRingPoolConfig->u32RingPoolNum; index++)
    {
        if (index)
        {
            pstRingPoolRes->astRingPoolInfo[index].phyAddr =
                pstRingPoolRes->astRingPoolInfo[0].phyAddr + pstRingPoolRes->stConfig.u32SizeOfPool * index;
            pstRingPoolRes->astRingPoolInfo[index].pVaInKernel =
                pstRingPoolRes->astRingPoolInfo[0].pVaInKernel + pstRingPoolRes->stConfig.u32SizeOfPool * index;
        }
        pstRingPoolRes->astRingPoolInfo[index].u32EndOffset = 0;
        DBG_INFO(168, "pstRingPoolInfo[0x%px] PA[0x%llx] VA[0x%px] u32SizeOfPool[0x%x]\n", &pstRingPoolRes->astRingPoolInfo[index],
                 pstRingPoolRes->astRingPoolInfo[index].phyAddr, pstRingPoolRes->astRingPoolInfo[index].pVaInKernel, pstRingPoolRes->stConfig.u32SizeOfPool);
        CamOsAtomicSet(&pstRingPoolRes->astRingPoolInfo[index].stRefCnt, 1);
        CamOsSpinInit(&pstRingPoolRes->astRingPoolInfo[index].pstSpinlockOfRecordlist);
        CAM_OS_INIT_LIST_HEAD(&pstRingPoolRes->astRingPoolInfo[index].stListOfRecord);
    }

    *pHandle = pstRingPoolRes;
    return s32Ret;

ERR_FREE_MMA_BUF:
    g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(miSysDrvHandle, s16ChnId, pstRingPoolRes->astRingPoolInfo[0].phyAddr);
ERR_FREE_POOL_INFO:
    CamOsConditionDeinit(&pstRingPoolRes->pstWaitQueue);
    CamOsSpinDeinit(&pstRingPoolRes->pstSpinlockOfRecInfoList);
    CamOsMemRelease(pstRingPoolRes);
    return s32Ret;
}

MI_SYS_RINGPOOL_Info_t *MI_SYS_RINGPOOL_FindRingPoolByRecord(MI_SYS_RINGPOOL_Res_t *pstRingPoolRes, const mi_sys_RingPoolRecord_t *pNextContentRecord)
{
    int index;

    MI_SYS_BUG_ON(193, pNextContentRecord->PA < pstRingPoolRes->astRingPoolInfo[0].phyAddr);
    index = (pNextContentRecord->PA - pstRingPoolRes->astRingPoolInfo[0].phyAddr) / pstRingPoolRes->stConfig.u32SizeOfPool;
    MI_SYS_BUG_ON(196, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
    return &pstRingPoolRes->astRingPoolInfo[index];
}

MI_S32 MI_SYS_RINGPOOL_RingPoolUnref(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_SYS_RINGPOOL_Res_t *pstRingPoolRes)
{
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_SYS_RINGPOOL_Record_t *pstTempInternalRecord;
    int i;
    MI_S32 refcnt = 0;

    for (i = 0; i < pstRingPoolRes->u32RingPoolNum; i++)
    {
        refcnt += CamOsAtomicDecReturn(&pstRingPoolRes->astRingPoolInfo[i].stRefCnt);
    }

    MI_SYS_BUG_ON(218, refcnt < 0);

    if (refcnt == 0)
    {
        CamOsSpinLockIrqSave(&pstRingPoolRes->pstSpinlockOfRecInfoList);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInternalRecord, pstTempInternalRecord, &pstRingPoolRes->stRecInfoList, stRecQueueNode)
        {
            CAM_OS_LIST_DEL(&pstInternalRecord->stRecQueueNode);
        }

        for (i = 0; i < pstRingPoolRes->u32RingPoolNum; i++)
        {
            CamOsSpinLockIrqSave(&pstRingPoolRes->astRingPoolInfo[i].pstSpinlockOfRecordlist);
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstInternalRecord, pstTempInternalRecord, &pstRingPoolRes->astRingPoolInfo[i].stListOfRecord, stRecNode)
            {
                CAM_OS_LIST_DEL(&pstInternalRecord->stRecNode);
                CamOsMemCacheFree(&gp_miSysRingpoolRecordCachep, pstInternalRecord);
            }
            CamOsSpinUnlockIrqRestore(&pstRingPoolRes->astRingPoolInfo[i].pstSpinlockOfRecordlist);
            DBG_INFO(238, "pstRingPoolInfo[0x%px] PA[0x%llx] VA[0x%px] u32SizeOfPool[0x%x]\n", &pstRingPoolRes->astRingPoolInfo[i],
                     pstRingPoolRes->astRingPoolInfo[i].phyAddr, pstRingPoolRes->astRingPoolInfo[i].pVaInKernel, pstRingPoolRes->stConfig.u32SizeOfPool);
        }
        CamOsSpinUnlockIrqRestore(&pstRingPoolRes->pstSpinlockOfRecInfoList);

        for (i = 0; i < pstRingPoolRes->u32RingPoolNum; i++)
        {
            CamOsSpinDeinit(&pstRingPoolRes->astRingPoolInfo[i].pstSpinlockOfRecordlist);
        }
        CamOsSpinDeinit(&pstRingPoolRes->pstSpinlockOfRecInfoList);

        g_miSysInternalApis.mi_sys_UnVmap(pstRingPoolRes->astRingPoolInfo[0].pVaInKernel);
        g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(miSysDrvHandle, s16ChnId, pstRingPoolRes->astRingPoolInfo[0].phyAddr);
        CamOsMemRelease(pstRingPoolRes);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_RINGPOOL_Destory(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_S16 s16ChnId, MI_SYS_RINGPOOL_HANDLE handle)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;

    MI_SYS_BUG_ON(261, !pstRingPoolRes);
    MI_SYS_BUG_ON(262, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    CamOsConditionDeinit(&pstRingPoolRes->pstWaitQueue);

    return MI_SYS_RINGPOOL_RingPoolUnref(miSysDrvHandle, s16ChnId, pstRingPoolRes);
}

static MI_S32 _MI_SYS_RINGPOOL_GetRingPoolFreeSpace(MI_SYS_RINGPOOL_Res_t *pstRingPoolRes, MI_SYS_RINGPOOL_Info_t *pstRingPoolInfo, mi_sys_RingPoolRecord_t *pNextFreeSpace, MI_BOOL bPosRest)
{
    MI_U32 recordBegOffset, recordEndOffset;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;

    MI_SYS_BUG_ON(274, !pstRingPoolInfo);
    if (!pNextFreeSpace)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (!bPosRest)
    {
        if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->stListOfRecord))
        {
            recordEndOffset = pstRingPoolInfo->u32EndOffset;
            MI_SYS_BUG_ON(286, pstRingPoolRes->stConfig.u32Alignment > 1 && (recordEndOffset & (pstRingPoolRes->stConfig.u32Alignment - 1)));
            MI_SYS_BUG_ON(288, recordEndOffset > pstRingPoolRes->stConfig.u32SizeOfPool);
            if (pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset >= pstRingPoolRes->stConfig.u32MinAllocSize)
            {
                pNextFreeSpace->PA = pstRingPoolInfo->phyAddr + recordEndOffset;
                pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset;
                pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->pVaInKernel + recordEndOffset;
                pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
                return MI_SUCCESS;
            }
            else
            {
                pNextFreeSpace->PA = pstRingPoolInfo->phyAddr;
                pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool;
                pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->pVaInKernel;
                pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
                return MI_SUCCESS;
            }
        }
    }
    else if (CAM_OS_LIST_EMPTY(&pstRingPoolInfo->stListOfRecord))
    {
        pNextFreeSpace->PA = pstRingPoolInfo->phyAddr;
        pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool;
        pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->pVaInKernel;
        pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
        return MI_SUCCESS;
    }

    pstInternalRecord = CAM_OS_LIST_FIRST_ENTRY(&pstRingPoolInfo->stListOfRecord, MI_SYS_RINGPOOL_Record_t, stRecNode);
    MI_SYS_BUG_ON(318, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->phyAddr);
    MI_SYS_BUG_ON(319, !pstInternalRecord->stContentRecord.u32Length);
    recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->phyAddr;
    MI_SYS_BUG_ON(321, pstRingPoolRes->stConfig.u32Alignment > 1 && (recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1)));
    MI_SYS_BUG_ON(323, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->stListOfRecord, MI_SYS_RINGPOOL_Record_t, stRecNode);
    MI_SYS_BUG_ON(328, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->phyAddr);
    MI_SYS_BUG_ON(329, !pstInternalRecord->stContentRecord.u32Length);
    recordEndOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->phyAddr;
    MI_SYS_BUG_ON(331, recordEndOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(332, recordEndOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordEndOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    recordEndOffset += pstInternalRecord->stContentRecord.u32Length;
    recordEndOffset = ALIGN_UP(recordEndOffset, pstRingPoolRes->stConfig.u32Alignment);
    MI_SYS_BUG_ON(337, recordEndOffset > pstRingPoolRes->stConfig.u32SizeOfPool);

    if (recordBegOffset < recordEndOffset)
    {
        if (pstRingPoolRes->stConfig.u32MinAllocSize <= pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset)
        {
            pNextFreeSpace->PA = pstRingPoolInfo->phyAddr + recordEndOffset;
            pNextFreeSpace->u32Length = pstRingPoolRes->stConfig.u32SizeOfPool - recordEndOffset;
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->pVaInKernel + recordEndOffset;
            pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
            return MI_SUCCESS;
        }
        else if (pstRingPoolRes->stConfig.u32MinAllocSize <= recordBegOffset)
        {
            pNextFreeSpace->PA = pstRingPoolInfo->phyAddr;
            pNextFreeSpace->u32Length = recordBegOffset;
            pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->pVaInKernel;
            pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
            return MI_SUCCESS;
        }
    }
    else if (pstRingPoolRes->stConfig.u32MinAllocSize <= recordBegOffset - recordEndOffset)
    {
        pNextFreeSpace->PA = pstRingPoolInfo->phyAddr + recordEndOffset;
        pNextFreeSpace->u32Length = recordBegOffset - recordEndOffset;
        pNextFreeSpace->VA_In_Kernel = pstRingPoolInfo->pVaInKernel + recordEndOffset;
        pNextFreeSpace->phyStreamStartPa = pNextFreeSpace->PA;
        return MI_SUCCESS;
    }

    return MI_ERR_SYS_NOMEM;
}

MI_S32 MI_SYS_RINGPOOL_GetTotalSpace(MI_SYS_RINGPOOL_HANDLE handle, mi_sys_RingPoolRecord_t *pNextFreeSpace)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;

    MI_SYS_BUG_ON(375, !pstRingPoolRes);
    MI_SYS_BUG_ON(376, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!pNextFreeSpace)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    CamOsMemset(pNextFreeSpace, 0, sizeof(mi_sys_RingPoolRecord_t));
    pNextFreeSpace->PA = pstRingPoolRes->astRingPoolInfo[0].phyAddr;
    pNextFreeSpace->VA_In_Kernel = pstRingPoolRes->astRingPoolInfo[0].pVaInKernel;
    pNextFreeSpace->u32Length = pstRingPoolRes->u32RingPoolNum * pstRingPoolRes->stConfig.u32SizeOfPool;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_RINGPOOL_EnsureTailSpace(MI_SYS_RINGPOOL_HANDLE handle, mi_sys_RingPoolRecord_t *pNextFreeSpace, mi_sys_RingPoolRecord_t *pPrevFreeSpace, MI_BOOL bPosRest, MI_BOOL bIsr)
{
    MI_S32 ret = MI_SUCCESS;
    int index;
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Info_t *pstRingPoolInfo = NULL;
    MI_SYS_RINGPOOL_Info_t *pstTmpRingPoolInfo;

    MI_SYS_BUG_ON(399, !pstRingPoolRes);
    MI_SYS_BUG_ON(400, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (bIsr)
    {
        MI_SYS_BUG_ON(403, CamOsInInterrupt() != CAM_OS_OK);
    }
    else
    {
        MI_SYS_BUG_ON(407, CamOsInInterrupt() == CAM_OS_OK);
    }

    if (!pNextFreeSpace)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    if (pPrevFreeSpace)
    {
        pstRingPoolInfo = MI_SYS_RINGPOOL_FindRingPoolByRecord(pstRingPoolRes, pPrevFreeSpace);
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

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolInfo->pstSpinlockOfRecordlist, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    ret = _MI_SYS_RINGPOOL_GetRingPoolFreeSpace(pstRingPoolRes, pstRingPoolInfo, pNextFreeSpace, bPosRest);
    if (ret != MI_SUCCESS)
    {
        goto out;
    }

    pstRingPoolInfo->bBufLock = TRUE;

out:
    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolInfo->pstSpinlockOfRecordlist, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    return ret;
}

MI_S32 MI_SYS_RINGPOOL_EnsureTailSpaceInISR(MI_SYS_RINGPOOL_HANDLE handle, mi_sys_RingPoolRecord_t *pNextFreeSpace, mi_sys_RingPoolRecord_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    return MI_SYS_RINGPOOL_EnsureTailSpace(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest, TRUE);
}

MI_S32 MI_SYS_RINGPOOL_EnsureTailSpaceTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MaxMsToWait, mi_sys_RingPoolRecord_t *pNextFreeSpace, mi_sys_RingPoolRecord_t *pPrevFreeSpace, MI_BOOL bPosRest)
{
    MI_S32 ret;
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;

    ret = MI_SYS_RINGPOOL_EnsureTailSpace(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest, FALSE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->pstWaitQueue,
                                (ret = MI_SYS_RINGPOOL_EnsureTailSpace(handle, pNextFreeSpace, pPrevFreeSpace, bPosRest, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

static MI_S32 _MI_SYS_RINGPOOL_DumpRecordInfo(MI_SYS_RINGPOOL_Res_t *pstRingPoolRes, MI_SYS_RINGPOOL_Info_t *pstRingPoolInfo)
{
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    int index = 0;

    CamOsPrintf("pstRingPoolInfo[0x%px] PA[0x%llx] VA[0x%px] Size[0x%x] MinSize[0x%x] Align[%u] bBufLock[%u]\n",
                    pstRingPoolInfo, pstRingPoolInfo->phyAddr, pstRingPoolInfo->pVaInKernel,
                    pstRingPoolRes->stConfig.u32SizeOfPool, pstRingPoolRes->stConfig.u32MinAllocSize,
                    pstRingPoolRes->stConfig.u32Alignment, pstRingPoolInfo->bBufLock);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->stListOfRecord, stRecNode)
    {
        CamOsPrintf("pstInternalRecord[0x%px] index[%d] bContentClosed[%u] bContentRead[%u] PA[0x%llx] VA[0x%px] length[0x%x] extFlags[0x%llx] pts[0x%llx] seqNum[0x%llx] bEOS[%llu]\n",
                        pstInternalRecord, index, pstInternalRecord->bContentClosed, pstInternalRecord->bContentRead,
                        pstInternalRecord->stContentRecord.PA, pstInternalRecord->stContentRecord.VA_In_Kernel,
                        pstInternalRecord->stContentRecord.u32Length, pstInternalRecord->stContentRecord.u64ExtFlags,
                        pstInternalRecord->stContentRecord.u64Pts, pstInternalRecord->stContentRecord.u64SeqNum,
                        pstInternalRecord->stContentRecord.bEndOfStream);
        index++;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_RINGPOOL_DumpRecordInfo(MI_SYS_RINGPOOL_HANDLE handle)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Info_t *pstRingPoolInfo;
    int index;

    for (index = 0; index < pstRingPoolRes->u32RingPoolNum; index++)
    {
        pstRingPoolInfo = &pstRingPoolRes->astRingPoolInfo[index];
        CamOsSpinLockIrqSave(&pstRingPoolInfo->pstSpinlockOfRecordlist);
        ret = _MI_SYS_RINGPOOL_DumpRecordInfo(pstRingPoolRes, pstRingPoolInfo);
        CamOsSpinUnlockIrqRestore(&pstRingPoolInfo->pstSpinlockOfRecordlist);
    }

    return ret;
}

static void _MI_SYS_RINGPOOL_GetRecordBegOffset(const MI_SYS_RINGPOOL_Res_t *pstRingPoolRes, const MI_SYS_RINGPOOL_Record_t *pstInternalRecord, MI_S32 *ps32RecordBegOffset)
{
    int index;

    MI_SYS_BUG_ON(528, pstInternalRecord->stContentRecord.PA < pstRingPoolRes->astRingPoolInfo[0].phyAddr);
    index = (pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[0].phyAddr) / pstRingPoolRes->stConfig.u32SizeOfPool;
    MI_SYS_BUG_ON(533, (index >= pstRingPoolRes->u32RingPoolNum) || (index < 0));
    MI_SYS_BUG_ON(534, !pstInternalRecord->stContentRecord.VA_In_Kernel);
    *ps32RecordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolRes->astRingPoolInfo[index].phyAddr;
    MI_SYS_BUG_ON(538, *ps32RecordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(539, *ps32RecordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || *ps32RecordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);
}

static MI_SYS_RINGPOOL_Record_t *_MI_SYS_RINGPOOL_FindRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_U64 PA, MI_BOOL bReadFlag, MI_BOOL bIsr, MI_BOOL bPutBack)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_S32 recordBegOffset;

    MI_SYS_BUG_ON(551, !pstRingPoolRes);
    MI_SYS_BUG_ON(552, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_RINGPOOL_BUG_ON_CONTEXT(553, bIsr);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->stRecInfoList, stRecQueueNode)
    {
        if ((bPutBack ? pstInternalRecord->bContentRead : !pstInternalRecord->bContentRead)
            && pstInternalRecord->stContentRecord.eRecordStatus != E_MI_SYS_RECORDSTATUS_DROP
            && (!PA || PA == pstInternalRecord->stContentRecord.PA)
            && pstInternalRecord->s16ChnId == s16ChnId)
        {
            _MI_SYS_RINGPOOL_GetRecordBegOffset(pstRingPoolRes, pstInternalRecord, &recordBegOffset);
            if (!bPutBack)
            {
                if (bReadFlag)
                {
                    pstInternalRecord->bContentRead = TRUE;
                    pstRingPoolRes->u32UnReadRecordNum--;
                    if (pstInternalRecord->bContentClosed)
                    {
                        pstRingPoolRes->u32UnReadContentClosedNum--;
                    }
                    if (pstInternalRecord->bSliceClosed)
                    {
                        pstRingPoolRes->u32UnReadSliceClosedNum--;
                    }
                }
            }
            else
            {
                pstInternalRecord->bContentRead = FALSE;
                pstRingPoolRes->u32UnReadRecordNum++;
                if (pstInternalRecord->bContentClosed)
                {
                    pstRingPoolRes->u32UnReadContentClosedNum++;
                }
                if (pstInternalRecord->bSliceClosed)
                {
                    pstRingPoolRes->u32UnReadSliceClosedNum++;
                }
            }
            _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bIsr);
            return pstInternalRecord;
        }
    }

    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bIsr);
    return NULL;
}

static MI_S32 _MI_SYS_RINGPOOL_GetHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, mi_sys_RingPoolRecord_t *pNextContentRecord, MI_BOOL bReadFlag, MI_BOOL bIsr, MI_BOOL bPutBack)
{
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;

    if (!pNextContentRecord)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstInternalRecord = _MI_SYS_RINGPOOL_FindRecord(handle, s16ChnId, 0, bReadFlag, bIsr, bPutBack);
    if (pstInternalRecord)
    {
        CamOsMemcpy(pNextContentRecord, &pstInternalRecord->stContentRecord, sizeof(*pNextContentRecord));
        return MI_SUCCESS;
    }
    return MI_ERR_SYS_FAILED;
}

static MI_S32 _MI_SYS_RINGPOOL_GetHeadRecordWithPA(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_U64 PA, MI_BOOL bReadFlag, MI_BOOL bIsr, MI_BOOL bPutBack)
{
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    pstInternalRecord = _MI_SYS_RINGPOOL_FindRecord(handle, s16ChnId, PA, bReadFlag, bIsr, bPutBack);
    return pstInternalRecord ? MI_SUCCESS : MI_ERR_SYS_FAILED;
}

static MI_S32 _MI_SYS_RINGPOOL_GetHeadUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, mi_sys_RingPoolRecord_t *pNextContentRecord, MI_BOOL bReadFlag, MI_BOOL bIsr)
{
    MI_S32 ret = MI_SUCCESS;
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_S32 recordBegOffset;

    MI_SYS_BUG_ON(653, !pstRingPoolRes);
    MI_SYS_BUG_ON(654, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_RINGPOOL_BUG_ON_CONTEXT(655, bIsr);

    if (!pNextContentRecord)
    {
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bIsr);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->stRecInfoList, stRecQueueNode)
    {
        if (pstInternalRecord->s16ChnId == s16ChnId)
        {
            _MI_SYS_RINGPOOL_GetRecordBegOffset(pstRingPoolRes, pstInternalRecord, &recordBegOffset);
            CamOsMemcpy(pNextContentRecord, &pstInternalRecord->stContentRecord, sizeof(*pNextContentRecord));
            goto OUT;
        }
    }
    ret = MI_ERR_SYS_FAILED;

OUT:
    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bIsr);
    return ret;
}

MI_S32 MI_SYS_RINGPOOL_GetHeadRecordInISR(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, mi_sys_RingPoolRecord_t *pNextContentRecord, MI_BOOL bReadFlag)
{
    return _MI_SYS_RINGPOOL_GetHeadRecord(handle, s16ChnId, pNextContentRecord, bReadFlag, TRUE, FALSE);
}

MI_S32 MI_SYS_RINGPOOL_GetHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, mi_sys_RingPoolRecord_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;

    ret = _MI_SYS_RINGPOOL_GetHeadRecord(handle, s16ChnId, pNextContentRecord, bReadFlag, FALSE, FALSE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s16ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->pstWaitQueue,
                                (ret = _MI_SYS_RINGPOOL_GetHeadRecord(handle, s16ChnId, pNextContentRecord, bReadFlag, FALSE, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_RINGPOOL_PutHeadRecordTimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, mi_sys_RingPoolRecord_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;

    ret = _MI_SYS_RINGPOOL_GetHeadRecord(handle, s16ChnId, pNextContentRecord, bReadFlag, FALSE, TRUE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s16ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->pstWaitQueue,
                                (ret = _MI_SYS_RINGPOOL_GetHeadRecord(handle, s16ChnId, pNextContentRecord, bReadFlag, FALSE, TRUE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_RINGPOOL_PutHeadRecordWithPATimeout(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_U64 PA, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;

    ret = _MI_SYS_RINGPOOL_GetHeadRecordWithPA(handle, s16ChnId, PA, bReadFlag, FALSE, TRUE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s16ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->pstWaitQueue,
                                (ret = _MI_SYS_RINGPOOL_GetHeadRecordWithPA(handle, s16ChnId, PA, bReadFlag, FALSE, TRUE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_RINGPOOL_GetHeadRecordUnrelease(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, mi_sys_RingPoolRecord_t *pNextContentRecord, MI_BOOL bReadFlag, MI_U32 u32MaxMsToWait)
{
    MI_S32 ret;
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;

    ret = _MI_SYS_RINGPOOL_GetHeadUnrelease(handle, s16ChnId, pNextContentRecord, FALSE, FALSE);
    if (ret == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }

    if (u32MaxMsToWait && pstRingPoolRes->s16ChnId != -1)
    {
        CamOsConditionTimedWait(&pstRingPoolRes->pstWaitQueue,
                                (ret = _MI_SYS_RINGPOOL_GetHeadRecord(handle, s16ChnId, pNextContentRecord, FALSE, FALSE, FALSE)) == MI_SUCCESS,
                                u32MaxMsToWait);
    }

    return ret;
}

MI_S32 MI_SYS_RINGPOOL_ReleaseHeadRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_SYS_RINGPOOL_Info_t *pstRingPoolInfo;
    MI_U32 recordBegOffset;
    MI_BOOL bFind = FALSE;

    MI_SYS_BUG_ON(796, !pstRingPoolRes);
    MI_SYS_BUG_ON(797, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_RINGPOOL_BUG_ON_CONTEXT(798, bFromISR);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->stRecInfoList, stRecQueueNode)
    {
        if (pstInternalRecord->s16ChnId == s16ChnId)
        {
            bFind = TRUE;
            break;
        }
    }

    if (!bFind)
    {
        _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstRingPoolInfo = MI_SYS_RINGPOOL_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolInfo->pstSpinlockOfRecordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    MI_SYS_BUG_ON(822, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->phyAddr);
    MI_SYS_BUG_ON(823, !pstInternalRecord->stContentRecord.VA_In_Kernel);
    recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->phyAddr;
    MI_SYS_BUG_ON(825, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(826, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    if (pstInternalRecord->bContentClosed)
    {
        if (!pstInternalRecord->bContentRead)
        {
            pstRingPoolRes->u32UnReadContentClosedNum--;
        }
        pstRingPoolRes->u32TotalContentClosedNum--;
    }
    if (pstInternalRecord->bSliceClosed)
    {
        if (!pstInternalRecord->bContentRead)
        {
            pstRingPoolRes->u32UnReadSliceClosedNum--;
        }
        pstRingPoolRes->u32TotalSliceClosedNum--;
    }
    if (!pstInternalRecord->bContentRead)
    {
        pstRingPoolRes->u32UnReadRecordNum--;
    }
    CAM_OS_LIST_DEL(&pstInternalRecord->stRecQueueNode);
    CAM_OS_LIST_DEL(&pstInternalRecord->stRecNode);
    CamOsMemCacheFree(&gp_miSysRingpoolRecordCachep, pstInternalRecord);

    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolInfo->pstSpinlockOfRecordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    CamOsConditionWakeUpAll(&pstRingPoolRes->pstWaitQueue);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_RINGPOOL_GetRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(872, !pstRingPoolRes);
    MI_SYS_BUG_ON(873, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_RINGPOOL_BUG_ON_CONTEXT(874, bFromISR);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (pstRingPoolRes->s16ChnId == -1)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->stRecInfoList, stRecQueueNode)
        {
            if (pstInternalRecord->s16ChnId == s16ChnId && pstInternalRecord->bContentClosed)
            {
                u32Total++;
            }
        }
        *pu32Num = u32Total;
    }
    else
    {
        *pu32Num = pstRingPoolRes->u32TotalContentClosedNum;
    }

    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_RINGPOOL_GetRecordUnreadNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_U32 u32Total = 0;

    MI_SYS_BUG_ON(909, !pstRingPoolRes);
    MI_SYS_BUG_ON(910, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_RINGPOOL_BUG_ON_CONTEXT(911, bFromISR);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (pstRingPoolRes->s16ChnId == -1)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->stRecInfoList, stRecQueueNode)
        {
            if (((pstRingPoolRes->bByFrame && pstInternalRecord->bContentClosed) || (!pstRingPoolRes->bByFrame && pstInternalRecord->bSliceClosed))
                && !pstInternalRecord->bContentRead && pstInternalRecord->s16ChnId == s16ChnId)
            {
                u32Total++;
            }
        }
        *pu32Num = u32Total;
    }
    else
    {
        *pu32Num = pstRingPoolRes->bByFrame ? pstRingPoolRes->u32UnReadContentClosedNum : pstRingPoolRes->u32UnReadSliceClosedNum;
    }

    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_RINGPOOL_GetHeadRecordTotalNum(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_U32 *pu32Num)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_U32 u32Total = 0;
    MI_U32 u32TotalSliceClose = 0;
    MI_BOOL bFindClosed = FALSE;

    MI_SYS_BUG_ON(955, !pstRingPoolRes);
    MI_SYS_BUG_ON(956, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_RINGPOOL_BUG_ON_CONTEXT(957, bFromISR);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->stRecInfoList, stRecQueueNode)
    {
        if ((bFromISR || !pstInternalRecord->bContentRead) && pstInternalRecord->s16ChnId == s16ChnId)
        {
            u32Total++;
            if (pstInternalRecord->bSliceClosed)
            {
                u32TotalSliceClose = u32Total;
            }
            if (pstInternalRecord->bContentClosed)
            {
                bFindClosed = TRUE;
                break;
            }
        }
    }

    if (pstRingPoolRes->bByFrame && !bFindClosed)
    {
        u32TotalSliceClose = 0;
    }
    *pu32Num = u32TotalSliceClose;

    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_RINGPOOL_AppendTailContentTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_S16 s16ChnId, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_BOOL bSliceClosed, mi_sys_RingPoolRecord_t *pNextContentRecord)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Info_t *pstRingPoolInfo;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_S32 ret;
    MI_BOOL bWakeUp = FALSE;
    MI_SYS_RINGPOOL_Info_t *pstPrevRingPoolInfo = NULL;
    MI_SYS_RINGPOOL_Record_t *pstPrevInternalRecord = NULL;

    MI_SYS_BUG_ON(1012, !pstRingPoolRes);
    MI_SYS_BUG_ON(1013, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_RINGPOOL_BUG_ON_CONTEXT(1014, bFromISR);
    MI_SYS_BUG_ON(1015, !pNextContentRecord);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (bFromISR || pstRingPoolRes->bNonIsrUsageOnly)
    {
        pstInternalRecord = CamOsMemCacheAllocAtomic(&gp_miSysRingpoolRecordCachep);
    }
    else
    {
        pstInternalRecord = CamOsMemCacheAlloc(&gp_miSysRingpoolRecordCachep);
    }

    if (!pstInternalRecord)
    {
        DBG_ERR(1030, "no mem error\n");
        ret = MI_ERR_SYS_NOMEM;
        goto UNLOCK_REC_INFO_RET;
    }

    pstRingPoolInfo = MI_SYS_RINGPOOL_FindRingPoolByRecord(pstRingPoolRes, pNextContentRecord);
    MI_SYS_BUG_ON(1036, !pstRingPoolInfo);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolInfo->pstSpinlockOfRecordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (pNextContentRecord->PA < pstRingPoolInfo->phyAddr || !pNextContentRecord->u32Length
        || (pNextContentRecord->PA + pNextContentRecord->u32Length > pstRingPoolInfo->phyAddr + pstRingPoolRes->stConfig.u32SizeOfPool))
    {
        DBG_WRN(1048, "pNextContentRecord(%llx, %u)\n", pNextContentRecord->PA, pNextContentRecord->u32Length);
        DBG_WRN(1049, "pstRingPoolInfo(%llx, %u)\n", pstRingPoolInfo->phyAddr, pstRingPoolRes->stConfig.u32SizeOfPool);
    }
    MI_SYS_BUG_ON(1051, pNextContentRecord->PA < pstRingPoolInfo->phyAddr || !pNextContentRecord->u32Length || (pNextContentRecord->PA + pNextContentRecord->u32Length > pstRingPoolInfo->phyAddr + pstRingPoolRes->stConfig.u32SizeOfPool));

    if (bContentClosed == TRUE)
    {
        bWakeUp = TRUE;
    }

    pstInternalRecord->s16ChnId = s16ChnId;
    pstInternalRecord->bContentClosed = bContentClosed;
    pstInternalRecord->bSliceClosed = bContentClosed ? bContentClosed : bSliceClosed;
    CamOsMemcpy(&pstInternalRecord->stContentRecord, pNextContentRecord, sizeof(pstInternalRecord->stContentRecord));
    CAM_OS_LIST_ADD_TAIL(&pstInternalRecord->stRecNode, &pstRingPoolInfo->stListOfRecord);
    pstInternalRecord->bContentRead = FALSE;
    pstInternalRecord->bPendingInRingPoolInfo = TRUE;

    pstRingPoolInfo->u32EndOffset = pNextContentRecord->PA
                                    + ALIGN_UP(pNextContentRecord->u32Length, pstRingPoolRes->stConfig.u32Alignment)
                                    - pstRingPoolInfo->phyAddr;
    pstRingPoolInfo->bBufLock = !bContentClosed;

    if (!CAM_OS_LIST_EMPTY(&pstRingPoolRes->stRecInfoList))
    {
        pstPrevInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->stRecInfoList, MI_SYS_RINGPOOL_Record_t, stRecQueueNode);
        pstPrevRingPoolInfo = MI_SYS_RINGPOOL_FindRingPoolByRecord(pstRingPoolRes, &pstPrevInternalRecord->stContentRecord);
        MI_SYS_BUG_ON(1102, !pstPrevRingPoolInfo);
    }

    if (!pstPrevInternalRecord || pstRingPoolInfo == pstPrevRingPoolInfo || pstPrevInternalRecord->bContentClosed)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolInfo->stListOfRecord, stRecNode)
        {
            if (pstInternalRecord->bPendingInRingPoolInfo)
            {
                CAM_OS_LIST_ADD_TAIL(&pstInternalRecord->stRecQueueNode, &pstRingPoolRes->stRecInfoList);
                pstInternalRecord->bPendingInRingPoolInfo = FALSE;
            }
        }
    }

    ret = MI_SUCCESS;
    pstRingPoolRes->u32UnReadRecordNum++;
    if (bContentClosed)
    {
        pstRingPoolRes->u32TotalContentClosedNum++;
        pstRingPoolRes->u32UnReadContentClosedNum++;
    }
    if (bSliceClosed)
    {
        pstRingPoolRes->u32TotalSliceClosedNum++;
        pstRingPoolRes->u32UnReadSliceClosedNum++;
    }

    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolInfo->pstSpinlockOfRecordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

UNLOCK_REC_INFO_RET:
    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (bWakeUp)
    {
        CamOsConditionWakeUpAll(&pstRingPoolRes->pstWaitQueue);
    }

    return ret;
}

MI_S32 MI_SYS_RINGPOOL_CancelUnFinishedTailRecord(MI_SYS_RINGPOOL_HANDLE handle, mi_sys_RingPoolRecord_t *pNextFreeSpace, MI_BOOL bFromISR, MI_BOOL bLock)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Info_t *pstRingPoolInfo;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_U32 recordBegOffset;
    MI_BOOL bWakeUp = FALSE;
    MI_SYS_RINGPOOL_Info_t *pstPrevRingPoolInfo;

    MI_SYS_BUG_ON(1159, !pstRingPoolRes);
    MI_SYS_BUG_ON(1160, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_RINGPOOL_BUG_ON_CONTEXT(1161, bFromISR);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    pstRingPoolInfo = MI_SYS_RINGPOOL_FindRingPoolByRecord(pstRingPoolRes, pNextFreeSpace);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolInfo->pstSpinlockOfRecordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    pstRingPoolInfo->bBufLock = bLock;

    while (!CAM_OS_LIST_EMPTY(&pstRingPoolInfo->stListOfRecord))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolInfo->stListOfRecord, MI_SYS_RINGPOOL_Record_t, stRecNode);
        MI_SYS_BUG_ON(1175, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->phyAddr);
        MI_SYS_BUG_ON(1176, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->phyAddr;
        MI_SYS_BUG_ON(1178, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(1179, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstInternalRecord->bContentClosed || !pstInternalRecord->bPendingInRingPoolInfo)
        {
            break;
        }

        if (!pstInternalRecord->bContentRead)
        {
            pstRingPoolRes->u32UnReadRecordNum--;
        }
        pstRingPoolInfo->u32EndOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->phyAddr;
        CAM_OS_LIST_DEL(&pstInternalRecord->stRecNode);
        CamOsMemCacheFree(&gp_miSysRingpoolRecordCachep, pstInternalRecord);
        bWakeUp = TRUE;
    }

    while (!CAM_OS_LIST_EMPTY(&pstRingPoolRes->stRecInfoList))
    {
        pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->stRecInfoList, MI_SYS_RINGPOOL_Record_t, stRecQueueNode);
        pstPrevRingPoolInfo = MI_SYS_RINGPOOL_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);
        MI_SYS_BUG_ON(1212, !pstPrevRingPoolInfo);

        if (pstPrevRingPoolInfo != pstRingPoolInfo)
        {
            break;
        }

        MI_SYS_BUG_ON(1217, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->phyAddr);
        MI_SYS_BUG_ON(1218, !pstInternalRecord->stContentRecord.VA_In_Kernel);
        recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->phyAddr;
        MI_SYS_BUG_ON(1220, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
        MI_SYS_BUG_ON(1221, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

        if (pstInternalRecord->bContentClosed || pstInternalRecord->bContentRead)
        {
            break;
        }

        pstRingPoolRes->u32UnReadRecordNum--;
        if (pstInternalRecord->bSliceClosed)
        {
            MI_SYS_BUG_ON(1230, !pstRingPoolRes->u32UnReadSliceClosedNum);
            MI_SYS_BUG_ON(1231, !pstRingPoolRes->u32TotalSliceClosedNum);
            pstRingPoolRes->u32UnReadSliceClosedNum--;
            pstRingPoolRes->u32TotalSliceClosedNum--;
        }
        pstRingPoolInfo->u32EndOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->phyAddr;
        CAM_OS_LIST_DEL(&pstInternalRecord->stRecQueueNode);
        CAM_OS_LIST_DEL(&pstInternalRecord->stRecNode);
        CamOsMemCacheFree(&gp_miSysRingpoolRecordCachep, pstInternalRecord);
        bWakeUp = TRUE;
    }

    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolInfo->pstSpinlockOfRecordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (bWakeUp)
    {
        CamOsConditionWakeUpAll(&pstRingPoolRes->pstWaitQueue);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SYS_RINGPOOL_ReleaseTailRecord(MI_SYS_RINGPOOL_HANDLE handle, MI_BOOL bFromISR)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_SYS_RINGPOOL_Info_t *pstRingPoolInfo;
    MI_U32 recordBegOffset;

    MI_SYS_BUG_ON(1266, !pstRingPoolRes);
    MI_SYS_BUG_ON(1267, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);
    MI_SYS_RINGPOOL_BUG_ON_CONTEXT(1268, bFromISR);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (CAM_OS_LIST_EMPTY(&pstRingPoolRes->stRecInfoList))
    {
        DBG_INFO(1274, "pstRingPoolRes[0x%px] list is empty\n", pstRingPoolRes);
        _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    pstInternalRecord = CAM_OS_LIST_LAST_ENTRY(&pstRingPoolRes->stRecInfoList, MI_SYS_RINGPOOL_Record_t, stRecQueueNode);
    pstRingPoolInfo = MI_SYS_RINGPOOL_FindRingPoolByRecord(pstRingPoolRes, &pstInternalRecord->stContentRecord);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolInfo->pstSpinlockOfRecordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    MI_SYS_BUG_ON(1286, pstInternalRecord->stContentRecord.PA < pstRingPoolInfo->phyAddr);
    MI_SYS_BUG_ON(1287, !pstInternalRecord->stContentRecord.VA_In_Kernel);
    recordBegOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->phyAddr;
    MI_SYS_BUG_ON(1289, recordBegOffset & (pstRingPoolRes->stConfig.u32Alignment - 1));
    MI_SYS_BUG_ON(1290, recordBegOffset >= pstRingPoolRes->stConfig.u32SizeOfPool || recordBegOffset + pstInternalRecord->stContentRecord.u32Length > pstRingPoolRes->stConfig.u32SizeOfPool);

    pstRingPoolInfo->u32EndOffset = pstInternalRecord->stContentRecord.PA - pstRingPoolInfo->phyAddr;
    if (pstInternalRecord->bContentClosed)
    {
        if (!pstInternalRecord->bContentRead)
        {
            pstRingPoolRes->u32UnReadContentClosedNum--;
        }
        pstRingPoolRes->u32TotalContentClosedNum--;
    }
    if (pstInternalRecord->bSliceClosed)
    {
        if (!pstInternalRecord->bContentRead)
        {
            pstRingPoolRes->u32UnReadSliceClosedNum--;
        }
        pstRingPoolRes->u32TotalSliceClosedNum--;
    }
    if (!pstInternalRecord->bContentRead)
    {
        pstRingPoolRes->u32UnReadRecordNum--;
    }
    CAM_OS_LIST_DEL(&pstInternalRecord->stRecQueueNode);
    CAM_OS_LIST_DEL(&pstInternalRecord->stRecNode);
    CamOsMemCacheFree(&gp_miSysRingpoolRecordCachep, pstInternalRecord);

    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolInfo->pstSpinlockOfRecordlist, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    CamOsConditionWakeUpAll(&pstRingPoolRes->pstWaitQueue);

    return MI_SUCCESS;
}

MI_S32 MI_SYS_RINGPOOL_SetRecordMinAllocSize(MI_SYS_RINGPOOL_HANDLE handle, MI_U32 u32MinAllocSize)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;

    MI_SYS_BUG_ON(1330, !pstRingPoolRes);
    MI_SYS_BUG_ON(1331, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    if (!u32MinAllocSize || u32MinAllocSize >= pstRingPoolRes->stConfig.u32SizeOfPool)
    {
        DBG_ERR(1335, "u32MinAllocSize:0x%x is invalid\n", u32MinAllocSize);
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }

    pstRingPoolRes->stConfig.u32MinAllocSize = ALIGN_UP(u32MinAllocSize, pstRingPoolRes->stConfig.u32Alignment);
    return MI_SUCCESS;
}

MI_S32 MI_SYS_RINGPOOL_ModifyStreamStartPa(MI_SYS_RINGPOOL_HANDLE handle, MI_PHY phyStreamStartPa, MI_PHY phyNewPa)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;
    MI_S32 ret = MI_ERR_SYS_FAILED;

    MI_SYS_BUG_ON(1352, !pstRingPoolRes);
    MI_SYS_BUG_ON(1353, pstRingPoolRes->u32MagicNumber != MI_SYS_RINGPOOL_MAGIC);

    CamOsSpinLockIrqSave(&pstRingPoolRes->pstSpinlockOfRecInfoList);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->stRecInfoList, stRecQueueNode)
    {
        if (pstInternalRecord->stContentRecord.phyStreamStartPa == phyStreamStartPa)
        {
            if (phyNewPa < pstInternalRecord->stContentRecord.PA || phyNewPa >= pstInternalRecord->stContentRecord.PA + pstInternalRecord->stContentRecord.u32Length)
            {
                DBG_ERR(1364, "phyNewPa 0x%llx may set error, InternalRecord start at 0x%llx, and length 0x%x\n", phyNewPa, pstInternalRecord->stContentRecord.PA, pstInternalRecord->stContentRecord.u32Length);
                break;
            }
            pstInternalRecord->stContentRecord.phyStreamStartPa = phyNewPa;
            ret = MI_SUCCESS;
            break;
        }
    }
    CamOsSpinUnlockIrqRestore(&pstRingPoolRes->pstSpinlockOfRecInfoList);

    return ret;
}

MI_S32 MI_SYS_RINGPOOL_ModifyAllUnreadRecordStatus(MI_SYS_RINGPOOL_HANDLE handle, mi_sys_RingPoolRecordStatus_e eRecordStatus, MI_BOOL bFromISR)
{
    MI_SYS_RINGPOOL_Res_t *pstRingPoolRes = (MI_SYS_RINGPOOL_Res_t *)handle;
    MI_SYS_RINGPOOL_Record_t *pstInternalRecord;

    MI_SYS_BUG_ON(1391, !pstRingPoolRes);

    _MI_SYS_RINGPOOL_LockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    if (CAM_OS_LIST_EMPTY(&pstRingPoolRes->stRecInfoList))
    {
        DBG_INFO(1397, "pstRingPoolRes[0x%px] list is empty\n", pstRingPoolRes);
        _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);
        return MI_ERR_SYS_BUF_EMPTY;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstInternalRecord, &pstRingPoolRes->stRecInfoList, stRecQueueNode)
    {
        if (!pstInternalRecord->bContentRead)
        {
            pstInternalRecord->stContentRecord.eRecordStatus = eRecordStatus;
        }
    }
    _MI_SYS_RINGPOOL_UnLockRes(&pstRingPoolRes->pstSpinlockOfRecInfoList, pstRingPoolRes->bNonIsrUsageOnly, bFromISR);

    return MI_SUCCESS;
}
