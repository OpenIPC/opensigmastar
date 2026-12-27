#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_pass.h"
#include "rgn_macros.h"

static MI_S32 _MI_RGN_PASS_EnqueueRefBuf(MI_RGN_PASS_BufManager_t *pstBufManager, mi_rgn_PathContext_t *pstCtx, MI_RGN_PASS_BufToRefCntListData_t **ppstBufToRefLd);
static MI_S32 _MI_RGN_PASS_DequeueRefBuf(MI_RGN_PASS_BufManager_t *pstBufManager, mi_rgn_PathContext_t *pstCtx, MI_RGN_PASS_BufToRefCntListData_t **ppstBufToRefLd);
static MI_S32 _MI_RGN_PASS_CheckBufRefLdFree(MI_RGN_PASS_BufManager_t *pstBufManager);
static MI_S32 _MI_RGN_PASS_ForceClearBuf(MI_RGN_PASS_BufManager_t *pstBufManager);
static MI_S32 _MI_RGN_PASS_GetRewindBufToRefCntLd(MI_RGN_PASS_BufManager_t *pstBufManager, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, MI_RGN_PASS_BufToRefCntListData_t **ppstLastBufToRefLd);

static MI_RGN_PASS_BufManagerOps_t g_stBufManagerOps = {
    .fpEnqueueRefBuf = _MI_RGN_PASS_EnqueueRefBuf,
    .fpDequeueRefBuf = _MI_RGN_PASS_DequeueRefBuf,
    .fpCheckBufRefLdFree = _MI_RGN_PASS_CheckBufRefLdFree,
    .fpForceClearBuf = _MI_RGN_PASS_ForceClearBuf,
    .fpGetRewindBufToRefCntLd = _MI_RGN_PASS_GetRewindBufToRefCntLd,
};

static MI_S32 _MI_RGN_PASS_EnqueueRefBuf(MI_RGN_PASS_BufManager_t *pstBufManager, mi_rgn_PathContext_t *pstCtx,
                                         MI_RGN_PASS_BufToRefCntListData_t **ppstBufToRefLd)
{
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd;

    MI_BUG_ON(40, !pstBufManager);
    pstBufManager->u32EnqueueCnt++;
    if (CAM_OS_LIST_EMPTY(&pstBufManager->stBufToRefCntFreeList))
    {
        return MI_ERR_RGN_BUSY;
    }
    pstBufToRefLd = CAM_OS_LIST_FIRST_ENTRY(&pstBufManager->stBufToRefCntFreeList, MI_RGN_PASS_BufToRefCntListData_t,
                                            stBufToRefCntList);
    MI_BUG_ON(51, !pstBufToRefLd);
    pstBufToRefLd->pTask = pstCtx->pTask;
    CAM_OS_LIST_DEL(&pstBufToRefLd->stBufToRefCntList);
    CamOsMemset(pstBufToRefLd->astBuf, 0, sizeof(pstBufToRefLd->astBuf));
    CAM_OS_LIST_ADD_TAIL(&pstBufToRefLd->stBufToRefCntList, &pstBufManager->stBufToRefCntBusyList);
    pstBufManager->u8PendingThreshold = 1;
    *ppstBufToRefLd = pstBufToRefLd;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_PASS_DequeueRefBuf(MI_RGN_PASS_BufManager_t *pstBufManager, mi_rgn_PathContext_t *pstCtx,
                                         MI_RGN_PASS_BufToRefCntListData_t **ppstBufToRefLd)
{
    MI_RGN_PASS_BufToRefCntListData_t *pos;
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd = NULL;
    MI_U8 i;

    pstBufManager->u32DequeueCnt++;
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstBufManager->stBufToRefCntBusyList, stBufToRefCntList)
    {
        if (pos->pTask == pstCtx->pTask)
        {
            pstBufToRefLd = pos;
            break;
        }
    }
    if (!pstBufToRefLd)
    {
        return MI_ERR_RGN_NOTREADY;
    }
    CAM_OS_LIST_DEL(&pstBufToRefLd->stBufToRefCntList);
    CAM_OS_LIST_ADD_TAIL(&pstBufToRefLd->stBufToRefCntList, &pstBufManager->stBufToRefCntPendingList);
    for (i = 0; i < E_MI_RGN_BUF_TYPE_MAX; i++)
    {
        mi_rgn_BufListHeadData_t *pstBufLhd = pstBufToRefLd->astBuf[i].pstBufLhd;
        mi_rgn_BufListData_t *pstBufLd = pstBufToRefLd->astBuf[i].pstBufLd;

        if (pstBufLhd && pstBufLd)
        {
            pstBufLhd->pstBufListOps->fpDecHwUsingCnt(pstBufLhd, pstBufLd);
        }
    }
    pstBufManager->u8PendingCnt++;
    if (pstBufManager->u8PendingCnt <= pstBufManager->u8PendingThreshold + pstCtx->u8TaskDepth)
    {
        return MI_ERR_RGN_NOTREADY;
    }
    pstBufToRefLd = CAM_OS_LIST_FIRST_ENTRY(&pstBufManager->stBufToRefCntPendingList, MI_RGN_PASS_BufToRefCntListData_t, stBufToRefCntList);
    CAM_OS_LIST_DEL(&pstBufToRefLd->stBufToRefCntList);
    CAM_OS_LIST_ADD_TAIL(&pstBufToRefLd->stBufToRefCntList, &pstBufManager->stBufToRefCntFreeList);
    pstBufManager->u8PendingCnt--;
    *ppstBufToRefLd = pstBufToRefLd;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_PASS_CheckBufRefLdFree(MI_RGN_PASS_BufManager_t *pstBufManager)
{
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd;
    MI_U8 i;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstBufToRefLd, &pstBufManager->stBufToRefCntBusyList, stBufToRefCntList)
    {
        for (i = 0; i < E_MI_RGN_BUF_TYPE_MAX; i++)
        {
            if (pstBufToRefLd->astBuf[i].pstBufLd)
            {
                return MI_ERR_RGN_BUSY;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_PASS_ForceClearBuf(MI_RGN_PASS_BufManager_t *pstBufManager)
{
    MI_U8 i;
    mi_rgn_BufListHeadData_t *pstBufLhd;
    mi_rgn_BufListData_t *pstBufLd;
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd;
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLdN;

    MI_BUG_ON(141, !pstBufManager);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufToRefLd, pstBufToRefLdN, &pstBufManager->stBufToRefCntBusyList,
                                    stBufToRefCntList)
    {
        CAM_OS_LIST_DEL(&pstBufToRefLd->stBufToRefCntList);
        CAM_OS_LIST_ADD_TAIL(&pstBufToRefLd->stBufToRefCntList, &pstBufManager->stBufToRefCntPendingList);
        for (i = 0; i < E_MI_RGN_BUF_TYPE_MAX; i++)
        {
            pstBufLhd = pstBufToRefLd->astBuf[i].pstBufLhd;
            pstBufLd = pstBufToRefLd->astBuf[i].pstBufLd;
            if (pstBufLhd && pstBufLd)
            {
                MI_BUG_ON(157, !pstBufLd->bNeedDel);
                pstBufLhd->pstBufListOps->fpDecHwUsingCnt(pstBufLhd, pstBufLd);
            }
        }
        pstBufManager->u8PendingCnt++;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufToRefLd, pstBufToRefLdN, &pstBufManager->stBufToRefCntPendingList,
                                    stBufToRefCntList)
    {
        CAM_OS_LIST_DEL(&pstBufToRefLd->stBufToRefCntList);
        CAM_OS_LIST_ADD_TAIL(&pstBufToRefLd->stBufToRefCntList, &pstBufManager->stBufToRefCntFreeList);
        pstBufManager->u8PendingCnt--;
        for (i = 0; i < E_MI_RGN_BUF_TYPE_MAX; i++)
        {
            pstBufLhd = pstBufToRefLd->astBuf[i].pstBufLhd;
            pstBufLd = pstBufToRefLd->astBuf[i].pstBufLd;
            if (pstBufLhd && pstBufLd)
            {
                MI_BUG_ON(177, !pstBufLd->bNeedDel);
                MI_RGN_PASS_GiveUpBufToRefCnt(pstBufToRefLd, i, FALSE);
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_PASS_GetRewindBufToRefCntLd(MI_RGN_PASS_BufManager_t *pstBufManager, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd,
                                                  MI_RGN_PASS_BufToRefCntListData_t **ppstLastBufToRefLd)
{
    MI_RGN_PASS_BufToRefCntListData_t *pstLastBufToRefLd;

    if (pstBufToRefLd->stBufToRefCntList.pPrev == &pstBufManager->stBufToRefCntBusyList)
    {
        if (CAM_OS_LIST_EMPTY(&pstBufManager->stBufToRefCntPendingList))
        {
            return MI_ERR_RGN_NOBUF;
        }
        pstLastBufToRefLd = CAM_OS_LIST_LAST_ENTRY(&pstBufManager->stBufToRefCntPendingList, MI_RGN_PASS_BufToRefCntListData_t, stBufToRefCntList);
    }
    else
    {
        pstLastBufToRefLd = CAM_OS_LIST_PREV_ENTRY(pstBufToRefLd, stBufToRefCntList);
    }
    *ppstLastBufToRefLd = pstLastBufToRefLd;
    return MI_SUCCESS;
}

MI_S32 MI_RGN_PASS_HoldOnBufToRefCnt(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, mi_rgn_BufType_e eBufType,
                                     mi_rgn_BufListHeadData_t *pstBufLhd, MI_BOOL bUnGet,
                                     mi_rgn_BufListData_t **ppstBufLd)
{
    MI_S32 s32ErrorCode;
    mi_rgn_BufListData_t *pstBufLd = NULL;

    MI_BUG_ON(214, !pstBufToRefLd);
    MI_BUG_ON(215, !pstBufLhd);
    s32ErrorCode = pstBufLhd->pstBufListOps->fpHoldOnBuf(pstBufLhd, bUnGet, &pstBufLd);
    if (s32ErrorCode != MI_SUCCESS)
    {
        *ppstBufLd = NULL;
        return s32ErrorCode;
    }
    MI_BUG_ON(224, !pstBufLd);
    pstBufToRefLd->astBuf[eBufType].pstBufLhd =
        MI_RGN_BUFQ_MoveBufListHead(pstBufToRefLd->astBuf[eBufType].pstBufLhd, pstBufLhd);
    pstBufToRefLd->astBuf[eBufType].pstBufLd = pstBufLd;
    *ppstBufLd = pstBufLd;
    return s32ErrorCode;
}

MI_S32 MI_RGN_PASS_RewindBufToRefCnt(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, mi_rgn_BufType_e eBufType,
                                     MI_RGN_PASS_BufToRefCntListData_t *pstLastBufToRefLd, MI_BOOL bUnGet)
{
    MI_S32 s32ErrorCode;

    MI_BUG_ON(239, !pstBufToRefLd);
    MI_BUG_ON(240, !pstLastBufToRefLd);
    if (!pstLastBufToRefLd->astBuf[eBufType].pstBufLhd || !pstLastBufToRefLd->astBuf[eBufType].pstBufLd)
    {
        return MI_ERR_RGN_NULL_PTR;
    }
    s32ErrorCode = pstLastBufToRefLd->astBuf[eBufType].pstBufLhd->pstBufListOps->fpHoldOnTheBuf(
        pstLastBufToRefLd->astBuf[eBufType].pstBufLhd, pstLastBufToRefLd->astBuf[eBufType].pstBufLd, bUnGet);
    if (s32ErrorCode == MI_SUCCESS)
    {
        pstBufToRefLd->astBuf[eBufType].pstBufLhd = MI_RGN_BUFQ_MoveBufListHead(
            pstBufToRefLd->astBuf[eBufType].pstBufLhd, pstLastBufToRefLd->astBuf[eBufType].pstBufLhd);
        pstBufToRefLd->astBuf[eBufType].pstBufLd = pstLastBufToRefLd->astBuf[eBufType].pstBufLd;
    }
    return s32ErrorCode;
}

MI_S32 MI_RGN_PASS_GiveUpBufToRefCnt(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, mi_rgn_BufType_e eBufType, MI_BOOL bBothDec)
{
    mi_rgn_BufListHeadData_t *pstBufLhd;
    mi_rgn_BufListData_t *pstBufLd;

    if (!pstBufToRefLd)
    {
        return MI_ERR_RGN_NULL_PTR;
    }
    pstBufLhd = pstBufToRefLd->astBuf[eBufType].pstBufLhd;
    pstBufLd = pstBufToRefLd->astBuf[eBufType].pstBufLd;
    if (pstBufLhd && pstBufLd)
    {
        if (bBothDec)
        {
            pstBufLhd->pstBufListOps->fpDecHwUsingCnt(pstBufLhd, pstBufLd);
        }
        pstBufLhd->pstBufListOps->fpGiveUpBuf(pstBufLhd, pstBufLd);
        pstBufToRefLd->astBuf[eBufType].pstBufLhd = MI_RGN_BUFQ_MoveBufListHead(pstBufToRefLd->astBuf[eBufType].pstBufLhd, NULL);
        pstBufToRefLd->astBuf[eBufType].pstBufLd = NULL;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_PASS_InitBufManager(MI_RGN_PASS_BufManager_t *pstBufManager)
{
    MI_U8 u8Idx;

    CamOsMemset(pstBufManager, 0, sizeof(MI_RGN_PASS_BufManager_t));
    CAM_OS_INIT_LIST_HEAD(&pstBufManager->stBufToRefCntBusyList);
    CAM_OS_INIT_LIST_HEAD(&pstBufManager->stBufToRefCntFreeList);
    CAM_OS_INIT_LIST_HEAD(&pstBufManager->stBufToRefCntPendingList);
    for (u8Idx = 0; u8Idx < 8; u8Idx++)
    {
        CAM_OS_LIST_ADD_TAIL(&pstBufManager->astBufToRefCnt[u8Idx].stBufToRefCntList,
                             &pstBufManager->stBufToRefCntFreeList);
    }
    pstBufManager->pstBufManagerOps = &g_stBufManagerOps;
    return MI_SUCCESS;
}
