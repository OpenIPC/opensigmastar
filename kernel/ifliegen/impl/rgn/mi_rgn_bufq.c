#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_sys.h"
#include "rgn_macros.h"

typedef struct MI_RGN_BUFQ_BufHeadListData_s
{
    struct CamOsListHead_t stList;
    mi_rgn_BufListHeadData_t stBufLhd;
    MI_U32 u32RefCnt;
} MI_RGN_BUFQ_BufHeadListData_t;

typedef struct MI_RGN_BUFQ_WaitEmpty_s
{
    CamOsCondition_t stCondWait;
    MI_U32 u32TimeoutMs;
} MI_RGN_BUFQ_WaitEmpty_t;

static MI_S32 _MI_RGN_BUFQ_GetBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufInitParam_t *pstInitParam, MI_U8 *pu8BufName, mi_rgn_BufListData_t **ppstBufLd);
static MI_S32 _MI_RGN_BUFQ_DiscardUserBuf(mi_rgn_BufListHeadData_t *pstBufLhd);
static MI_S32 _MI_RGN_BUFQ_SyncBuf(mi_rgn_BufListHeadData_t *pstBufLhd);
static MI_S32 _MI_RGN_BUFQ_UpdateBuf(mi_rgn_BufListHeadData_t *pstBufLhd);
static MI_S32 _MI_RGN_BUFQ_LimitBufNum(mi_rgn_BufListHeadData_t *pstBufLhd, MI_U16 u16LimitNum);
static MI_S32 _MI_RGN_BUFQ_DestroyUnusedBuf(mi_rgn_BufListHeadData_t *pstBufLhd);
static MI_S32 _MI_RGN_BUFQ_DelBufToLimit(mi_rgn_BufListHeadData_t *pstBufLhd, MI_U16 u16LimitNum);
static MI_S32 _MI_RGN_BUFQ_IncHwRef(mi_rgn_BufListHeadData_t *pstBufLhd);
static MI_S32 _MI_RGN_BUFQ_DecHwRef(mi_rgn_BufListHeadData_t *pstBufLhd);
static MI_S32 _MI_RGN_BUFQ_PriviewBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufInfo_t *pstBufInfo);
static MI_S32 _MI_RGN_BUFQ_HoldOnBuf(mi_rgn_BufListHeadData_t *pstBufLhd, MI_BOOL bUnGet, mi_rgn_BufListData_t **ppstBufLd);
static MI_S32 _MI_RGN_BUFQ_HoldOnTheBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufListData_t *pstTheBufLd, MI_BOOL bUnGet);
static MI_S32 _MI_RGN_BUFQ_DecHwUsingCnt(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufListData_t *pstBufLd);
static MI_S32 _MI_RGN_BUFQ_GiveUpBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufListData_t *pstBufLd);
static MI_S32 _MI_RGN_BUFQ_SetWaitEmpty(mi_rgn_BufListHeadData_t *pstBufLhd, MI_BOOL bEnable, MI_U32 u32TimeoutMs);

static CAM_OS_LIST_HEAD(g_stBufPool);
static CamOsMutex_t gp_stBufPoolSem;
static mi_rgn_BufListOps_t g_stBufListOps = {
    .fpGetBuf = _MI_RGN_BUFQ_GetBuf,
    .fpDiscardUserBuf = _MI_RGN_BUFQ_DiscardUserBuf,
    .fpSyncBuf = _MI_RGN_BUFQ_SyncBuf,
    .fpUpdateBuf = _MI_RGN_BUFQ_UpdateBuf,
    .fpLimitBufNum = _MI_RGN_BUFQ_LimitBufNum,
    .fpDestroyUnusedBuf = _MI_RGN_BUFQ_DestroyUnusedBuf,
    .fpDelBufToLimit = _MI_RGN_BUFQ_DelBufToLimit,
    .fpIncHwRef = _MI_RGN_BUFQ_IncHwRef,
    .fpDecHwRef = _MI_RGN_BUFQ_DecHwRef,
    .fpPreviewBuf = _MI_RGN_BUFQ_PriviewBuf,
    .fpHoldOnBuf = _MI_RGN_BUFQ_HoldOnBuf,
    .fpHoldOnTheBuf = _MI_RGN_BUFQ_HoldOnTheBuf,
    .fpDecHwUsingCnt = _MI_RGN_BUFQ_DecHwUsingCnt,
    .fpGiveUpBuf = _MI_RGN_BUFQ_GiveUpBuf,
    .fpSetWaitEmpty = _MI_RGN_BUFQ_SetWaitEmpty,
};

static MI_S32 _MI_RGN_BUFQ_SysBufAlloc(mi_rgn_BufInfo_t *pstBufInfo, MI_U8 *pu8HeapName, MI_U8 *pu8BufName, mi_rgn_BufType_e eType, MI_BOOL bTailAlloc)
{
    MI_U32 u32Size;
    MI_S32 s32Error;

    u32Size = pstBufInfo->stSize.u32Height * pstBufInfo->u32Stride;
    MI_BUG_ON(85, !u32Size);
    pstBufInfo->phyAddr = 0;
    pstBufInfo->virtAddr = 0;
    s32Error = MI_RGN_SYS_BufAlloc(pstBufInfo, pu8HeapName, pu8BufName, bTailAlloc);
    if (s32Error != MI_SUCCESS)
    {
        goto ALLOC_ERROR;
    }
    mi_rgn_MemAllocCnt(pstBufInfo->phyAddr, u32Size, eType, 94);
    return MI_SUCCESS;
ALLOC_ERROR:
    return s32Error;
}

static MI_S32 _MI_RGN_BUFQ_SysBufDel(mi_rgn_BufInfo_t *pstBufInfo, mi_rgn_BufType_e eType)
{
    mi_rgn_MemFreeCnt(pstBufInfo->phyAddr, eType);
    if (MI_RGN_SYS_BufFree(pstBufInfo) != MI_SUCCESS)
    {
        return MI_ERR_RGN_BADADDR;
    }
    return MI_SUCCESS;
}

static mi_rgn_BufListData_t *_MI_RGN_BUFQ_FindFreeBuf(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_BufListData_t *pstBufLd = NULL;
    mi_rgn_BufListData_t *pstCurBufqd;
    mi_rgn_UserBufListData_t *pstUserBufLd;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstCurBufqd, &pstBufLhd->stBufList, stBufList)
    {
        if (pstCurBufqd->bNeedDel)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
        {
            if (pstUserBufLd->pstBufLd == pstCurBufqd)
            {
                break;
            }
        }
        if (&pstUserBufLd->stUserBufList != &pstBufLhd->stUserBufList)
        {
            continue;
        }
        if (!pstBufLd || pstBufLd->u8HwUsingCnt > pstCurBufqd->u8HwUsingCnt)
        {
            pstBufLd = pstCurBufqd;
        }
        if (!pstBufLd->u8HwUsingCnt)
        {
            return pstBufLd;
        }
    }
    if (CamOsAtomicRead(&pstBufLhd->stBufCnt) < pstBufLhd->u16MaxBufNum)
    {
        return NULL;
    }
    return pstBufLd;
}

static void _MI_RGN_BUFQ_NotifyBufEmpty(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    MI_RGN_BUFQ_WaitEmpty_t *pstWait = pstBufLhd->pWaitEmpty;

    if (pstWait && !CamOsAtomicRead(&pstBufLhd->stBufCnt))
    {
        CamOsConditionWakeUpAll(&pstWait->stCondWait);
    }
}

static void _MI_RGN_BUFQ_WaitBufEmpty(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    MI_RGN_BUFQ_WaitEmpty_t *pstWait = pstBufLhd->pWaitEmpty;

    if (pstWait)
    {
        if (!pstWait->u32TimeoutMs)
        {
            CamOsConditionWait(&pstWait->stCondWait, !CamOsAtomicRead(&pstBufLhd->stBufCnt));
        }
        else
        {
            CamOsConditionTimedWait(&pstWait->stCondWait, !CamOsAtomicRead(&pstBufLhd->stBufCnt), pstWait->u32TimeoutMs);
        }
    }
}

static MI_S32 _MI_RGN_BUFQ_SetWaitEmpty(mi_rgn_BufListHeadData_t *pstBufLhd, MI_BOOL bOpen, MI_U32 u32TimeoutMs)
{
    MI_RGN_BUFQ_WaitEmpty_t *pstWait;

    CamOsMutexLock(&pstBufLhd->stBufListSem);
    if (bOpen)
    {
        if (!pstBufLhd->pWaitEmpty)
        {
            pstWait = CamOsMemAlloc(sizeof(MI_RGN_BUFQ_WaitEmpty_t));
            if (!pstWait)
            {
                DBG_ERR(196, "Alloc fail.\n");
                CamOsMutexUnlock(&pstBufLhd->stBufListSem);
                return MI_ERR_RGN_NOMEM;
            }
            CamOsMemset(pstWait, 0, sizeof(MI_RGN_BUFQ_WaitEmpty_t));
            CamOsConditionInit(&pstWait->stCondWait);
            pstBufLhd->pWaitEmpty = pstWait;
        }
        ((MI_RGN_BUFQ_WaitEmpty_t *)pstBufLhd->pWaitEmpty)->u32TimeoutMs = u32TimeoutMs;
    }
    else if (pstBufLhd->pWaitEmpty)
    {
        pstWait = pstBufLhd->pWaitEmpty;
        CamOsConditionDeinit(&pstWait->stCondWait);
        CamOsMemRelease(pstWait);
        pstBufLhd->pWaitEmpty = NULL;
    }
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_AllocBuf(mi_rgn_BufInitParam_t *pstInitParam, MI_U8 *pu8BufName, mi_rgn_BufType_e eType,
                                    mi_rgn_BufListData_t **ppstBufLd)
{
    mi_rgn_BufListData_t *pstNewBufLd;
    MI_S32 s32Ret;

    pstNewBufLd = CamOsMemAlloc(sizeof(mi_rgn_BufListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstNewBufLd, sizeof(mi_rgn_BufListData_t), E_MI_RGN_BUF_TYPE_MAX, 225);
    if (!pstNewBufLd)
    {
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMemset(pstNewBufLd, 0, sizeof(mi_rgn_BufListData_t));
    CAM_OS_INIT_LIST_HEAD(&pstNewBufLd->stBufList);
    pstNewBufLd->stBufInfo.stSize.u32Width = pstInitParam->stSize.u32Width;
    pstNewBufLd->stBufInfo.stSize.u32Height = pstInitParam->stSize.u32Height;
    pstNewBufLd->stBufInfo.u32Stride = pstInitParam->u32Stride;
    pstNewBufLd->stBufInfo.eFmt = pstInitParam->eFmt;
    s32Ret = _MI_RGN_BUFQ_SysBufAlloc(&pstNewBufLd->stBufInfo, (MI_U8 *)"mma_heap_name0", pu8BufName, eType, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        mi_rgn_MemFreeCnt((MI_U32)pstNewBufLd, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstNewBufLd);
        return s32Ret;
    }
    MI_RGN_SYS_InitBuf(&pstNewBufLd->stBufInfo, pstInitParam->u32InitVal);
    *ppstBufLd = pstNewBufLd;
    return s32Ret;
}

static MI_S32 _MI_RGN_BUFQ_DelBuf(mi_rgn_BufListData_t *pstBufLd, mi_rgn_BufType_e eType)
{
    CAM_OS_LIST_DEL(&pstBufLd->stBufList);
    _MI_RGN_BUFQ_SysBufDel(&pstBufLd->stBufInfo, eType);
    mi_rgn_MemFreeCnt((MI_U32)pstBufLd, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstBufLd);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_GetBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufInitParam_t *pstInitParam, MI_U8 *pu8BufName, mi_rgn_BufListData_t **ppstBufLd)
{
    mi_rgn_BufListData_t *pstBufLd = NULL;
    mi_rgn_UserBufListData_t *pstUserBufLd;

    CamOsMutexLock(&pstBufLhd->stBufListSem);
    if (!CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList) && pstBufLhd->u8UserBufDepth <= 1)
    {
        CamOsMutexUnlock(&pstBufLhd->stBufListSem);
        *ppstBufLd = NULL;
        return MI_ERR_RGN_EXIST;
    }
    if (CamOsAtomicRead(&pstBufLhd->stBufCnt) >= pstBufLhd->u16MaxBufNum || CamOsAtomicRead(&pstBufLhd->stBufCnt) > 1)
    {
        pstBufLd = _MI_RGN_BUFQ_FindFreeBuf(pstBufLhd);
        if (!pstBufLd)
        {
            goto ALLOC_BUF;
        }
        if (pstBufLhd->u16MaxBufNum != 1 && CamOsAtomicRead(&pstBufLhd->stBufCnt) >= pstBufLhd->u16MaxBufNum && pstBufLd->u8HwUsingCnt)
        {
            CamOsMutexUnlock(&pstBufLhd->stBufListSem);
            *ppstBufLd = NULL;
            return MI_ERR_RGN_BUSY;
        }
        if (pstBufLd->stBufInfo.stSize.u32Width == pstInitParam->stSize.u32Width
            && pstBufLd->stBufInfo.stSize.u32Height == pstInitParam->stSize.u32Height
            && pstBufLd->stBufInfo.u32Stride == pstInitParam->u32Stride)
        {
            pstUserBufLd = CamOsMemAlloc(sizeof(mi_rgn_UserBufListData_t));
            mi_rgn_MemAllocCnt((MI_U32)pstUserBufLd, sizeof(mi_rgn_UserBufListData_t), E_MI_RGN_BUF_TYPE_MAX, 294);
            if (!pstUserBufLd)
            {
                CamOsMutexUnlock(&pstBufLhd->stBufListSem);
                *ppstBufLd = NULL;
                return MI_ERR_RGN_NOMEM;
            }
            CamOsMemset(pstUserBufLd, 0, sizeof(mi_rgn_UserBufListData_t));
            pstUserBufLd->bNeedSync = TRUE;
            if (CAM_OS_LIST_IS_LAST(&pstBufLd->stBufList, &pstBufLhd->stBufList))
            {
                CAM_OS_LIST_DEL(&pstBufLd->stBufList);
                CAM_OS_LIST_ADD(&pstBufLd->stBufList, &pstBufLhd->stBufList);
                pstUserBufLd->bNeedSync = FALSE;
            }
            pstUserBufLd->pstBufLd = pstBufLd;
            CAM_OS_LIST_ADD_TAIL(&pstUserBufLd->stUserBufList, &pstBufLhd->stUserBufList);
            pstBufLhd->u8UserBufCnt++;
            CamOsMutexUnlock(&pstBufLhd->stBufListSem);
            *ppstBufLd = pstBufLd;
            return MI_SUCCESS;
        }
        pstBufLd->bNeedDel = TRUE;
        if (!pstBufLd->u8SwUsingCnt)
        {
            _MI_RGN_BUFQ_DelBuf(pstBufLd, pstBufLhd->eBufType);
            CamOsAtomicDecReturn(&pstBufLhd->stBufCnt);
            _MI_RGN_BUFQ_NotifyBufEmpty(pstBufLhd);
        }
    }
ALLOC_BUF:
    if (_MI_RGN_BUFQ_AllocBuf(pstInitParam, pu8BufName, pstBufLhd->eBufType, &pstBufLd) != MI_SUCCESS)
    {
        CamOsMutexUnlock(&pstBufLhd->stBufListSem);
        *ppstBufLd = NULL;
        return MI_ERR_RGN_NOBUF;
    }
    pstUserBufLd = CamOsMemAlloc(sizeof(mi_rgn_UserBufListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstUserBufLd, sizeof(mi_rgn_UserBufListData_t), E_MI_RGN_BUF_TYPE_MAX, 325);
    if (!pstUserBufLd)
    {
        _MI_RGN_BUFQ_DelBuf(pstBufLd, pstBufLhd->eBufType);
        CamOsMutexUnlock(&pstBufLhd->stBufListSem);
        *ppstBufLd = NULL;
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMemset(pstUserBufLd, 0, sizeof(mi_rgn_UserBufListData_t));
    pstUserBufLd->pstBufLd = pstBufLd;
    pstUserBufLd->bNeedSync = TRUE;
    CAM_OS_LIST_ADD_TAIL(&pstUserBufLd->stUserBufList, &pstBufLhd->stUserBufList);
    pstBufLhd->u8UserBufCnt++;
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    *ppstBufLd = pstBufLd;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_DiscardUserBuf(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_UserBufListData_t *pstUserBufLd;

    CamOsMutexLock(&pstBufLhd->stBufListSem);
    if (!CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
    {
        pstUserBufLd = CAM_OS_LIST_LAST_ENTRY(&pstBufLhd->stUserBufList, mi_rgn_UserBufListData_t, stUserBufList);
        CAM_OS_LIST_DEL(&pstUserBufLd->stUserBufList);
        if (CAM_OS_LIST_EMPTY(&pstUserBufLd->pstBufLd->stBufList))
        {
            _MI_RGN_BUFQ_SysBufDel(&pstUserBufLd->pstBufLd->stBufInfo, pstBufLhd->eBufType);
            mi_rgn_MemFreeCnt((MI_U32)pstUserBufLd->pstBufLd, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstUserBufLd->pstBufLd);
        }
        mi_rgn_MemFreeCnt((MI_U32)pstUserBufLd, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstUserBufLd);
        pstBufLhd->u8UserBufCnt--;
    }
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_SyncBuf(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_BufListData_t *pstOldBufLd = NULL;
    mi_rgn_BufListData_t *pstNewBufLd = NULL;
    mi_rgn_UserBufListData_t *pstUserBufLd;
    MI_RGN_Point_t stPoint = {0, 0};

    CamOsMutexLock(&pstBufLhd->stBufListSem);
    if (!CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
    {
        if (CAM_OS_LIST_EMPTY(&pstBufLhd->stBufList))
        {
            CamOsMutexUnlock(&pstBufLhd->stBufListSem);
            return MI_SUCCESS;
        }
        pstUserBufLd = CAM_OS_LIST_LAST_ENTRY(&pstBufLhd->stUserBufList, mi_rgn_UserBufListData_t, stUserBufList);
        if (!pstUserBufLd->bNeedSync)
        {
            CamOsMutexUnlock(&pstBufLhd->stBufListSem);
            return MI_SUCCESS;
        }
        pstNewBufLd = pstUserBufLd->pstBufLd;
        pstOldBufLd = CAM_OS_LIST_LAST_ENTRY(&pstBufLhd->stBufList, mi_rgn_BufListData_t, stBufList);
        pstUserBufLd->bNeedSync = FALSE;
    }
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    if (pstNewBufLd)
    {
        if (pstOldBufLd == pstNewBufLd || !MI_RGN_SYS_CheckBufSizeAlike(&pstNewBufLd->stBufInfo, &pstOldBufLd->stBufInfo))
        {
            DBG_INFO(390, "Buf size not match!\n");
            return MI_ERR_RGN_NOT_SUPPORT;
        }
        DBG_INFO(393, "Old phyAddr:%llx to New phyAddr:%llx\n", pstOldBufLd->stBufInfo.phyAddr, pstNewBufLd->stBufInfo.phyAddr);
        MI_RGN_SYS_BlitBuf(&pstNewBufLd->stBufInfo, &pstOldBufLd->stBufInfo, &stPoint);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_UpdateBuf(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_UserBufListData_t *pstUserBufLd;

    CamOsMutexLock(&pstBufLhd->stBufListSem);
    if (CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
    {
        CamOsMutexUnlock(&pstBufLhd->stBufListSem);
        return MI_ERR_RGN_BUF_EMPTY;
    }
    pstUserBufLd = CAM_OS_LIST_FIRST_ENTRY(&pstBufLhd->stUserBufList, mi_rgn_UserBufListData_t, stUserBufList);
    if (!CAM_OS_LIST_IS_LAST(&pstUserBufLd->pstBufLd->stBufList, &pstBufLhd->stBufList))
    {
        if (!CAM_OS_LIST_EMPTY(&pstUserBufLd->pstBufLd->stBufList))
        {
            CAM_OS_LIST_DEL(&pstUserBufLd->pstBufLd->stBufList);
        }
        else
        {
            CamOsAtomicIncReturn(&pstBufLhd->stBufCnt);
        }
        CAM_OS_LIST_ADD_TAIL(&pstUserBufLd->pstBufLd->stBufList, &pstBufLhd->stBufList);
    }
    pstBufLhd->u8UserBufCnt--;
    CAM_OS_LIST_DEL(&pstUserBufLd->stUserBufList);
    mi_rgn_MemFreeCnt((MI_U32)pstUserBufLd, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstUserBufLd);
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_DelBufToLimit(mi_rgn_BufListHeadData_t *pstBufLhd, MI_U16 u16LimitNum)
{
    mi_rgn_BufListData_t *pos;
    mi_rgn_BufListData_t *posN;
    mi_rgn_UserBufListData_t *pstUserBufLd;
    MI_U16 u16BufCnt = CamOsAtomicRead(&pstBufLhd->stBufCnt);

    CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
    {
        if (CAM_OS_LIST_EMPTY(&pstUserBufLd->pstBufLd->stBufList))
        {
            u16BufCnt++;
        }
    }
    if (u16BufCnt <= u16LimitNum)
    {
        return MI_SUCCESS;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstBufLhd->stBufList, stBufList)
    {
        if (!pos->u8SwUsingCnt)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
            {
                if (pstUserBufLd->pstBufLd == pos)
                {
                    break;
                }
            }
            if (&pstUserBufLd->stUserBufList == &pstBufLhd->stUserBufList)
            {
                _MI_RGN_BUFQ_DelBuf(pos, pstBufLhd->eBufType);
                CamOsAtomicDecReturn(&pstBufLhd->stBufCnt);
                _MI_RGN_BUFQ_NotifyBufEmpty(pstBufLhd);
            }
            else
            {
                pos->bNeedDel = TRUE;
            }
        }
        else
        {
            pos->bNeedDel = TRUE;
        }
        u16BufCnt--;
        if (u16BufCnt == u16LimitNum)
        {
            break;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_LimitBufNum(mi_rgn_BufListHeadData_t *pstBufLhd, MI_U16 u16LimitNum)
{
    if (!u16LimitNum)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    CamOsMutexLock(&pstBufLhd->stBufListSem);
    _MI_RGN_BUFQ_DelBufToLimit(pstBufLhd, u16LimitNum);
    pstBufLhd->u16MaxBufNum = u16LimitNum;
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_DestroyUnusedBuf(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_UserBufListData_t *pos;
    mi_rgn_UserBufListData_t *posN;

    CamOsMutexLock(&pstBufLhd->stBufListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstBufLhd->stUserBufList, stUserBufList)
    {
        if (CAM_OS_LIST_EMPTY(&pos->pstBufLd->stBufList))
        {
            _MI_RGN_BUFQ_SysBufDel(&pos->pstBufLd->stBufInfo, pstBufLhd->eBufType);
            mi_rgn_MemFreeCnt((MI_U32)pos->pstBufLd, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pos->pstBufLd);
            CAM_OS_LIST_DEL(&pos->stUserBufList);
            pstBufLhd->u8UserBufCnt--;
            mi_rgn_MemFreeCnt((MI_U32)pos, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pos);
        }
    }
    _MI_RGN_BUFQ_DelBufToLimit(pstBufLhd, 0);
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    _MI_RGN_BUFQ_WaitBufEmpty(pstBufLhd);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_IncHwRef(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    CamOsMutexLock(&pstBufLhd->stBufListSem);
    pstBufLhd->u8HwRefCnt++;
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_DecHwRef(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    CamOsMutexLock(&pstBufLhd->stBufListSem);
    pstBufLhd->u8HwRefCnt--;
    if (!pstBufLhd->u8HwRefCnt)
    {
        _MI_RGN_BUFQ_DelBufToLimit(pstBufLhd, 1);
    }
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_PriviewBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufInfo_t *pstBufInfo)
{
    mi_rgn_BufListData_t *pstBufLd;

    MI_BUG_ON(588, !pstBufLhd);
    MI_BUG_ON(589, !pstBufInfo);
    CamOsMutexLock(&pstBufLhd->stBufListSem);
    if (CAM_OS_LIST_EMPTY(&pstBufLhd->stBufList))
    {
        CamOsMutexUnlock(&pstBufLhd->stBufListSem);
        return MI_ERR_RGN_UNEXIST;
    }
    pstBufLd = CAM_OS_LIST_LAST_ENTRY(&pstBufLhd->stBufList, mi_rgn_BufListData_t, stBufList);
    *pstBufInfo = pstBufLd->stBufInfo;
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_HoldOnBuf(mi_rgn_BufListHeadData_t *pstBufLhd, MI_BOOL bUnGet, mi_rgn_BufListData_t **ppstBufLd)
{
    mi_rgn_BufListData_t *pstBufLd;

    CamOsMutexLock(&pstBufLhd->stBufListSem);
    if (CAM_OS_LIST_EMPTY(&pstBufLhd->stBufList))
    {
        CamOsMutexUnlock(&pstBufLhd->stBufListSem);
        *ppstBufLd = NULL;
        return MI_ERR_RGN_NOBUF;
    }
    pstBufLd = CAM_OS_LIST_LAST_ENTRY(&pstBufLhd->stBufList, mi_rgn_BufListData_t, stBufList);
    if (bUnGet && !CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
    {
        mi_rgn_UserBufListData_t *pstUserBufLd;

        CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
        {
            if (pstUserBufLd->pstBufLd == pstBufLd)
            {
                CamOsMutexUnlock(&pstBufLhd->stBufListSem);
                *ppstBufLd = NULL;
                return MI_ERR_RGN_BUSY;
            }
        }
    }
    MI_BUG_ON(633, !pstBufLd);
    pstBufLd->u8HwUsingCnt++;
    pstBufLd->u8SwUsingCnt++;
    *ppstBufLd = pstBufLd;
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_HoldOnTheBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufListData_t *pstBufLd, MI_BOOL bUnGet)
{
    mi_rgn_BufListData_t *pos;

    CamOsMutexLock(&pstBufLhd->stBufListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstBufLhd->stBufList, stBufList)
    {
        if (pos == pstBufLd)
        {
            if (bUnGet && !CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
            {
                mi_rgn_UserBufListData_t *pstUserBufLd;

                CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
                {
                    if (pstUserBufLd->pstBufLd == pstBufLd)
                    {
                        CamOsMutexUnlock(&pstBufLhd->stBufListSem);
                        return MI_ERR_RGN_BUSY;
                    }
                }
            }
            pstBufLd->u8HwUsingCnt++;
            pstBufLd->u8SwUsingCnt++;
            CamOsMutexUnlock(&pstBufLhd->stBufListSem);
            return MI_SUCCESS;
        }
    }
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_ERR_RGN_NOBUF;
}

static MI_S32 _MI_RGN_BUFQ_DecHwUsingCnt(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufListData_t *pstBufLd)
{
    if (!pstBufLhd || !pstBufLd)
    {
        return MI_ERR_RGN_NULL_PTR;
    }
    CamOsMutexLock(&pstBufLhd->stBufListSem);
    pstBufLd->u8HwUsingCnt--;
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_GiveUpBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufListData_t *pstBufLd)
{
    mi_rgn_UserBufListData_t *pstUserBufLd;

    if (!pstBufLhd || !pstBufLd)
    {
        return MI_ERR_RGN_NULL_PTR;
    }
    CamOsMutexLock(&pstBufLhd->stBufListSem);
    pstBufLd->u8SwUsingCnt--;
    if (!pstBufLd->u8SwUsingCnt && pstBufLd->bNeedDel)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
        {
            if (pstUserBufLd->pstBufLd == pstBufLd)
            {
                CAM_OS_LIST_DEL(&pstUserBufLd->stUserBufList);
                pstBufLhd->u8UserBufCnt--;
                mi_rgn_MemFreeCnt((MI_U32)pstUserBufLd, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pstUserBufLd);
                break;
            }
        }
        _MI_RGN_BUFQ_DelBuf(pstBufLd, pstBufLhd->eBufType);
        CamOsAtomicDecReturn(&pstBufLhd->stBufCnt);
        _MI_RGN_BUFQ_NotifyBufEmpty(pstBufLhd);
    }
    CamOsMutexUnlock(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

mi_rgn_BufListHeadData_t *MI_RGN_BUFQ_CreateBufListHead(mi_rgn_BufType_e eType, MI_U16 u16GetDepth, MI_U16 u16MaxCanvasNum)
{
    MI_RGN_BUFQ_BufHeadListData_t *pstBufHeadListData = CamOsMemAlloc(sizeof(MI_RGN_BUFQ_BufHeadListData_t));

    if (!pstBufHeadListData)
    {
        DBG_ERR(728, "Alloc fail.\n");
        return NULL;
    }
    CamOsMemset(pstBufHeadListData, 0, sizeof(MI_RGN_BUFQ_BufHeadListData_t));
    CAM_OS_INIT_LIST_HEAD(&pstBufHeadListData->stBufLhd.stBufList);
    CAM_OS_INIT_LIST_HEAD(&pstBufHeadListData->stBufLhd.stUserBufList);
    MI_BUG_ON(734, eType >= E_MI_RGN_BUF_TYPE_MAX);
    CamOsAtomicSet(&pstBufHeadListData->stBufLhd.stBufCnt, 0);
    pstBufHeadListData->stBufLhd.eBufType = eType;
    pstBufHeadListData->stBufLhd.u16MaxBufNum = !u16MaxCanvasNum ? 0xFFFF : u16MaxCanvasNum;
    pstBufHeadListData->stBufLhd.u8UserBufDepth = u16GetDepth;
    CamOsMutexInit(&pstBufHeadListData->stBufLhd.stBufListSem);
    CamOsMutexLock(&gp_stBufPoolSem);
    CAM_OS_LIST_ADD_TAIL(&pstBufHeadListData->stList, &g_stBufPool);
    pstBufHeadListData->u32RefCnt = 1;
    pstBufHeadListData->stBufLhd.pstBufListOps = &g_stBufListOps;
    CamOsMutexUnlock(&gp_stBufPoolSem);
    return &pstBufHeadListData->stBufLhd;
}

mi_rgn_BufListHeadData_t *MI_RGN_BUFQ_MoveBufListHead(mi_rgn_BufListHeadData_t *pstDstBufLhd, mi_rgn_BufListHeadData_t *pstSrcBufLhd)
{
    MI_RGN_BUFQ_BufHeadListData_t *pstBufHeadListData;

    if (pstDstBufLhd == pstSrcBufLhd)
    {
        return pstSrcBufLhd;
    }
    CamOsMutexLock(&gp_stBufPoolSem);
    if (pstDstBufLhd)
    {
        pstBufHeadListData = CAM_OS_CONTAINER_OF(pstDstBufLhd, MI_RGN_BUFQ_BufHeadListData_t, stBufLhd);
        pstBufHeadListData->u32RefCnt--;
        if (!pstBufHeadListData->u32RefCnt)
        {
            CAM_OS_LIST_DEL(&pstBufHeadListData->stList);
            _MI_RGN_BUFQ_SetWaitEmpty(pstDstBufLhd, FALSE, 0);
            CamOsMutexDestroy(&pstDstBufLhd->stBufListSem);
            CamOsMemRelease(pstBufHeadListData);
        }
    }
    if (pstSrcBufLhd)
    {
        pstBufHeadListData = CAM_OS_CONTAINER_OF(pstSrcBufLhd, MI_RGN_BUFQ_BufHeadListData_t, stBufLhd);
        pstBufHeadListData->u32RefCnt++;
    }
    CamOsMutexUnlock(&gp_stBufPoolSem);
    return pstSrcBufLhd;
}

void MI_RGN_BUFQ_DestroyBufListHead(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    MI_RGN_BUFQ_MoveBufListHead(pstBufLhd, NULL);
}

MI_S32 MI_RGN_BUFQ_SetEnv(void)
{
    CamOsMutexInit(&gp_stBufPoolSem);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_BUFQ_Rmmod(void)
{
    CamOsMutexDestroy(&gp_stBufPoolSem);
    return MI_SUCCESS;
}
