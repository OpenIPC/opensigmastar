#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_local.h"
#include "mi_rgn_pass.h"

static MI_S32 _MI_RGN_PASS_EnqueueRefBuf(MI_RGN_PASS_BufManager_t *pstBufManager, mi_rgn_PathContext_t *pstCtx,
                                         MI_RGN_PASS_BufToRefCntListData_t **ppstBufToRefLd)
{
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd;

    MI_BUG_ON(23, !pstBufManager);
    pstBufManager->u32EnqueueCnt++;
    if (CAM_OS_LIST_EMPTY(&pstBufManager->stBufToRefCntFreeList))
    {
        return MI_ERR_RGN_BUSY;
    }
    pstBufToRefLd = CAM_OS_LIST_FIRST_ENTRY(&pstBufManager->stBufToRefCntFreeList, MI_RGN_PASS_BufToRefCntListData_t,
                                            stBufToRefCntList);
    MI_BUG_ON(34, !pstBufToRefLd);
    pstBufToRefLd->pTask = pstCtx->pTask;
    CAM_OS_LIST_DEL(&pstBufToRefLd->stBufToRefCntList);
    CamOsMemset(pstBufToRefLd->astBuf, 0, sizeof(pstBufToRefLd->astBuf));
    CAM_OS_LIST_ADD_TAIL(&pstBufToRefLd->stBufToRefCntList, &pstBufManager->stBufToRefCntBusyList);
    pstBufManager->u8PendingThreshold = 1;
    *ppstBufToRefLd                   = pstBufToRefLd;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_PASS_DequeueRefBuf(MI_RGN_PASS_BufManager_t *pstBufManager, mi_rgn_PathContext_t *pstCtx,
                                         MI_RGN_PASS_BufToRefCntListData_t **ppstBufToRefLd)
{
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd = NULL;
    MI_RGN_PASS_BufToRefCntListData_t *pstPos;

    pstBufManager->u32DequeueCnt++;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstBufManager->stBufToRefCntBusyList, stBufToRefCntList)
    {
        if (pstPos->pTask == pstCtx->pTask)
        {
            pstBufToRefLd = pstPos;
            break;
        }
    }
    if (!pstBufToRefLd)
    {
        return MI_ERR_RGN_NOTREADY;
    }
    CAM_OS_LIST_DEL(&pstBufToRefLd->stBufToRefCntList);
    CAM_OS_LIST_ADD_TAIL(&pstBufToRefLd->stBufToRefCntList, &pstBufManager->stBufToRefCntPendingList);
    pstBufManager->u8PendingCnt++;
    if (pstBufManager->u8PendingCnt <= pstBufManager->u8PendingThreshold + pstCtx->u8TaskDepth)
    {
        return MI_ERR_RGN_NOTREADY;
    }
    pstBufToRefLd = CAM_OS_LIST_FIRST_ENTRY(&pstBufManager->stBufToRefCntPendingList,
                                            MI_RGN_PASS_BufToRefCntListData_t, stBufToRefCntList);
    MI_BUG_ON(81, !pstBufToRefLd);
    CAM_OS_LIST_DEL(&pstBufToRefLd->stBufToRefCntList);
    CAM_OS_LIST_ADD_TAIL(&pstBufToRefLd->stBufToRefCntList, &pstBufManager->stBufToRefCntFreeList);
    pstBufManager->u8PendingCnt--;
    *ppstBufToRefLd = pstBufToRefLd;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_PASS_CheckBufRefLdFree(MI_RGN_PASS_BufManager_t *pstBufManager)
{
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd;
    MI_U32                             i;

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
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd;
    MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLdNext;
    MI_U32                             i;

    MI_BUG_ON(114, !pstBufManager);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufToRefLd, pstBufToRefLdNext, &pstBufManager->stBufToRefCntBusyList,
                                    stBufToRefCntList)
    {
        CAM_OS_LIST_DEL(&pstBufToRefLd->stBufToRefCntList);
        CAM_OS_LIST_ADD_TAIL(&pstBufToRefLd->stBufToRefCntList, &pstBufManager->stBufToRefCntPendingList);
        pstBufManager->u8PendingCnt++;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufToRefLd, pstBufToRefLdNext, &pstBufManager->stBufToRefCntPendingList,
                                    stBufToRefCntList)
    {
        CAM_OS_LIST_DEL(&pstBufToRefLd->stBufToRefCntList);
        CAM_OS_LIST_ADD_TAIL(&pstBufToRefLd->stBufToRefCntList, &pstBufManager->stBufToRefCntFreeList);
        pstBufManager->u8PendingCnt--;
        for (i = 0; i < E_MI_RGN_BUF_TYPE_MAX; i++)
        {
            if (pstBufToRefLd->astBuf[i].pstBufLd)
            {
                MI_BUG_ON(138, !pstBufToRefLd->astBuf[i].pstBufLd->bNeedDel);
                MI_RGN_PASS_GiveUpBufToRefCnt(pstBufToRefLd, i);
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_PASS_GetRewindBufToRefCntLd(MI_RGN_PASS_BufManager_t           *pstBufManager,
                                                  MI_RGN_PASS_BufToRefCntListData_t  *pstBufToRefLd,
                                                  MI_RGN_PASS_BufToRefCntListData_t **ppstLastBufToRefLd)
{
    if (pstBufToRefLd->stBufToRefCntList.pPrev != &pstBufManager->stBufToRefCntBusyList)
    {
        *ppstLastBufToRefLd = CAM_OS_LIST_PREV_ENTRY(pstBufToRefLd, stBufToRefCntList);
        return MI_SUCCESS;
    }
    if (CAM_OS_LIST_EMPTY(&pstBufManager->stBufToRefCntPendingList))
    {
        return MI_ERR_RGN_NOBUF;
    }
    *ppstLastBufToRefLd = CAM_OS_LIST_LAST_ENTRY(&pstBufManager->stBufToRefCntPendingList,
                                                 MI_RGN_PASS_BufToRefCntListData_t, stBufToRefCntList);
    return MI_SUCCESS;
}

static void _MI_RGN_PASS_BufManagerGetOps(MI_RGN_PASS_BufManager_t *pstBufManager)
{
    pstBufManager->stBufManagerOps.fpEnqueueRefBuf         = _MI_RGN_PASS_EnqueueRefBuf;
    pstBufManager->stBufManagerOps.fpDequeueRefBuf         = _MI_RGN_PASS_DequeueRefBuf;
    pstBufManager->stBufManagerOps.fpCheckBufRefLdFree     = _MI_RGN_PASS_CheckBufRefLdFree;
    pstBufManager->stBufManagerOps.fpForceClearBuf         = _MI_RGN_PASS_ForceClearBuf;
    pstBufManager->stBufManagerOps.fpGetRewindBufToRefCntLd = _MI_RGN_PASS_GetRewindBufToRefCntLd;
}

MI_S32 MI_RGN_PASS_HoldOnBufToRefCnt(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, mi_rgn_BufType_e eBufType,
                                     mi_rgn_BufListHeadData_t *pstBufLhd, MI_BOOL bUnGet,
                                     mi_rgn_BufListData_t **ppstBufLd)
{
    MI_S32                s32Ret;
    mi_rgn_BufListData_t *pstBufLd = NULL;

    MI_BUG_ON(175, !pstBufToRefLd);
    MI_BUG_ON(176, !pstBufLhd);
    s32Ret = pstBufLhd->stBufListOps.fpHoldOnBuf(pstBufLhd, bUnGet, &pstBufLd);
    if (s32Ret != MI_SUCCESS)
    {
        *ppstBufLd = NULL;
        return s32Ret;
    }
    MI_BUG_ON(185, !pstBufLd);
    pstBufToRefLd->astBuf[eBufType].pstBufLhd =
        MI_RGN_BUFQ_MoveBufListHead(pstBufToRefLd->astBuf[eBufType].pstBufLhd, pstBufLhd);
    pstBufToRefLd->astBuf[eBufType].pstBufLd = pstBufLd;
    *ppstBufLd                               = pstBufLd;
    return s32Ret;
}

MI_S32 MI_RGN_PASS_RewindBufToRefCnt(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, mi_rgn_BufType_e eBufType,
                                     MI_RGN_PASS_BufToRefCntListData_t *pstLastBufToRefLd, MI_BOOL bUnGet)
{
    MI_S32 s32Ret;

    MI_BUG_ON(200, !pstBufToRefLd);
    MI_BUG_ON(201, !pstLastBufToRefLd);
    if (!pstLastBufToRefLd->astBuf[eBufType].pstBufLhd || !pstLastBufToRefLd->astBuf[eBufType].pstBufLd)
    {
        return MI_ERR_RGN_NULL_PTR;
    }
    s32Ret = pstLastBufToRefLd->astBuf[eBufType].pstBufLhd->stBufListOps.fpHoldOnTheBuf(
        pstLastBufToRefLd->astBuf[eBufType].pstBufLhd, pstLastBufToRefLd->astBuf[eBufType].pstBufLd, bUnGet);
    if (s32Ret == MI_SUCCESS)
    {
        pstBufToRefLd->astBuf[eBufType].pstBufLhd = MI_RGN_BUFQ_MoveBufListHead(
            pstBufToRefLd->astBuf[eBufType].pstBufLhd, pstLastBufToRefLd->astBuf[eBufType].pstBufLhd);
        pstBufToRefLd->astBuf[eBufType].pstBufLd = pstLastBufToRefLd->astBuf[eBufType].pstBufLd;
    }
    return s32Ret;
}

MI_S32 MI_RGN_PASS_GiveUpBufToRefCnt(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, mi_rgn_BufType_e eBufType)
{
    if (!pstBufToRefLd)
    {
        return MI_ERR_RGN_NULL_PTR;
    }
    if (pstBufToRefLd->astBuf[eBufType].pstBufLhd)
    {
        pstBufToRefLd->astBuf[eBufType].pstBufLhd->stBufListOps.fpGiveUpBuf(pstBufToRefLd->astBuf[eBufType].pstBufLhd,
                                                                            pstBufToRefLd->astBuf[eBufType].pstBufLd);
        pstBufToRefLd->astBuf[eBufType].pstBufLhd =
            MI_RGN_BUFQ_MoveBufListHead(pstBufToRefLd->astBuf[eBufType].pstBufLhd, NULL);
        pstBufToRefLd->astBuf[eBufType].pstBufLd = NULL;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_PASS_ExchangeBuf(MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefLd, mi_rgn_BufListHeadData_t *pstDstBufLhd,
                               mi_rgn_BufType_e eBufType)
{
    mi_rgn_BufListData_t     *pstSrcBufLd;
    mi_rgn_BufListHeadData_t *pstSrcBufLhd;

    MI_BUG_ON(252, !pstDstBufLhd);
    if (!pstBufToRefLd)
    {
        return MI_ERR_RGN_NULL_PTR;
    }
    pstSrcBufLhd = pstBufToRefLd->astBuf[eBufType].pstBufLhd;
    pstSrcBufLd  = pstBufToRefLd->astBuf[eBufType].pstBufLd;
    if (!pstSrcBufLhd || !pstSrcBufLd)
    {
        return MI_ERR_RGN_NOBUF;
    }
    MI_RGN_BUFQ_ExchangeBuf(pstDstBufLhd, pstSrcBufLhd, pstSrcBufLd);
    pstDstBufLhd->stBufListOps.fpGiveUpBuf(pstDstBufLhd, pstSrcBufLd);
    pstBufToRefLd->astBuf[eBufType].pstBufLhd =
        MI_RGN_BUFQ_MoveBufListHead(pstBufToRefLd->astBuf[eBufType].pstBufLhd, NULL);
    pstBufToRefLd->astBuf[eBufType].pstBufLd = NULL;
    return MI_SUCCESS;
}

MI_S32 MI_RGN_PASS_InitBufManager(MI_RGN_PASS_BufManager_t *pstBufManager)
{
    MI_U32 i;

    CamOsMemset(pstBufManager, 0, sizeof(MI_RGN_PASS_BufManager_t));
    CAM_OS_INIT_LIST_HEAD(&pstBufManager->stBufToRefCntBusyList);
    CAM_OS_INIT_LIST_HEAD(&pstBufManager->stBufToRefCntFreeList);
    CAM_OS_INIT_LIST_HEAD(&pstBufManager->stBufToRefCntPendingList);
    for (i = 0; i < 8; i++)
    {
        CAM_OS_LIST_ADD_TAIL(&pstBufManager->astBufToRefCnt[i].stBufToRefCntList,
                             &pstBufManager->stBufToRefCntFreeList);
    }
    _MI_RGN_PASS_BufManagerGetOps(pstBufManager);
    return MI_SUCCESS;
}
