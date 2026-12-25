#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_local.h"
#include "mi_rgn_sys.h"

struct mi_rgn_BufListHeadNode_s
{
    struct CamOsListHead_t   stNode;
    mi_rgn_BufListHeadData_t stBufLhd;
};
typedef struct mi_rgn_BufListHeadNode_s mi_rgn_BufListHeadNode_t;

static CAM_OS_LIST_HEAD(g_stBufLhdList);
static CamOsTsem_t g_stBufLhdListSem;

static MI_S32 _MI_RGN_BUFQ_SysBufAlloc(mi_rgn_BufInfo_t *pstBufInfo, MI_U8 *pu8BufName, mi_rgn_BufType_e eType)
{
    MI_S32 s32Ret;
    MI_U32 u32Size = pstBufInfo->u32Stride * pstBufInfo->stSize.u32Height;

    MI_BUG_ON(50, !u32Size);
    pstBufInfo->phyAddr  = 0;
    pstBufInfo->virtAddr = 0;
    s32Ret               = MI_RGN_SYS_BufAlloc(pstBufInfo, (MI_U8 *)"mma_heap_name0", pu8BufName, FALSE);
    if (s32Ret == MI_SUCCESS)
    {
        mi_rgn_MemAllocCnt(pstBufInfo->phyAddr, u32Size, eType, 59);
    }
    return s32Ret;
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

static void _MI_RGN_BUFQ_WakeUpEmpty(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_BufWaitEmpty_t *pstWaitEmpty = pstBufLhd->pstWaitEmpty;

    if (pstWaitEmpty && !CamOsAtomicRead(&pstBufLhd->stBufCnt))
    {
        CamOsConditionWakeUpAll(&pstWaitEmpty->stCondition);
    }
}

static void _MI_RGN_BUFQ_WaitEmpty(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_BufWaitEmpty_t *pstWaitEmpty = pstBufLhd->pstWaitEmpty;

    if (pstWaitEmpty)
    {
        if (!pstWaitEmpty->u32TimeoutMs)
        {
            CamOsConditionWait(&pstWaitEmpty->stCondition, !CamOsAtomicRead(&pstBufLhd->stBufCnt));
        }
        else
        {
            CamOsConditionTimedWait(&pstWaitEmpty->stCondition, !CamOsAtomicRead(&pstBufLhd->stBufCnt),
                                    pstWaitEmpty->u32TimeoutMs);
        }
    }
}

static MI_S32 _MI_RGN_BUFQ_SetWaitEmpty(mi_rgn_BufListHeadData_t *pstBufLhd, MI_BOOL bEnable, MI_U32 u32TimeoutMs)
{
    mi_rgn_BufWaitEmpty_t *pstWaitEmpty;

    CamOsTsemDown(&pstBufLhd->stBufListSem);
    pstWaitEmpty = pstBufLhd->pstWaitEmpty;
    if (bEnable)
    {
        if (!pstWaitEmpty)
        {
            pstWaitEmpty = CamOsMemAlloc(sizeof(mi_rgn_BufWaitEmpty_t));
            if (!pstWaitEmpty)
            {
                CamOsTsemUp(&pstBufLhd->stBufListSem);
                return MI_ERR_RGN_NOMEM;
            }
            CamOsMemset(pstWaitEmpty, 0, sizeof(mi_rgn_BufWaitEmpty_t));
            CamOsConditionInit(&pstWaitEmpty->stCondition);
            pstBufLhd->pstWaitEmpty = pstWaitEmpty;
        }
        pstBufLhd->pstWaitEmpty->u32TimeoutMs = u32TimeoutMs;
    }
    else if (pstWaitEmpty)
    {
        CamOsConditionDeinit(&pstWaitEmpty->stCondition);
        CamOsMemRelease(pstWaitEmpty);
        pstBufLhd->pstWaitEmpty = NULL;
    }
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_AllocBuf(mi_rgn_BufInitParam_t *pstInitParam, MI_U8 *pu8BufName, mi_rgn_BufType_e eType,
                                    mi_rgn_BufListData_t **ppstBufLd)
{
    MI_S32                s32Ret;
    mi_rgn_BufListData_t *pstBufLd;

    pstBufLd = CamOsMemAlloc(sizeof(mi_rgn_BufListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstBufLd, sizeof(mi_rgn_BufListData_t), E_MI_RGN_BUF_TYPE_MAX, 187);
    if (!pstBufLd)
    {
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMemset(pstBufLd, 0, sizeof(mi_rgn_BufListData_t));
    CAM_OS_INIT_LIST_HEAD(&pstBufLd->stBufList);
    pstBufLd->stBufInfo.stSize.u32Width  = pstInitParam->stSize.u32Width;
    pstBufLd->stBufInfo.stSize.u32Height = pstInitParam->stSize.u32Height;
    pstBufLd->stBufInfo.u32Stride        = pstInitParam->u32Stride;
    pstBufLd->stBufInfo.eFmt             = pstInitParam->eFmt;
    s32Ret                               = _MI_RGN_BUFQ_SysBufAlloc(&pstBufLd->stBufInfo, pu8BufName, eType);
    if (s32Ret != MI_SUCCESS)
    {
        mi_rgn_MemFreeCnt((MI_U32)pstBufLd, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstBufLd);
        return s32Ret;
    }
    MI_RGN_SYS_InitBuf(&pstBufLd->stBufInfo, pstInitParam->u32InitVal);
    *ppstBufLd = pstBufLd;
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

static mi_rgn_BufListData_t *_MI_RGN_BUFQ_FindIdleBuf(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_BufListData_t     *pstBufLd;
    mi_rgn_UserBufListData_t *pstUserBufLd;
    mi_rgn_BufListData_t     *pstIdleBufLd = NULL;
    MI_BOOL                   bUserBuf;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstBufLd, &pstBufLhd->stBufList, stBufList)
    {
        if (pstBufLd->bNeedDel)
        {
            continue;
        }
        bUserBuf = FALSE;
        if (!CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
            {
                if (pstUserBufLd->pstBufLd == pstBufLd)
                {
                    bUserBuf = TRUE;
                    break;
                }
            }
        }
        if (bUserBuf)
        {
            continue;
        }
        if (!pstIdleBufLd || pstIdleBufLd->u16UsingCnt > pstBufLd->u16UsingCnt)
        {
            pstIdleBufLd = pstBufLd;
        }
        if (!pstIdleBufLd->u16UsingCnt)
        {
            return pstIdleBufLd;
        }
    }
    if (CamOsAtomicRead(&pstBufLhd->stBufCnt) < pstBufLhd->u16MaxBufNum)
    {
        return NULL;
    }
    return pstIdleBufLd;
}

static MI_S32 _MI_RGN_BUFQ_GetBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufInitParam_t *pstInitParam,
                                  MI_U8 *pu8BufName, mi_rgn_BufListData_t **ppstBufLd)
{
    MI_S32                    s32Ret;
    mi_rgn_UserBufListData_t *pstUserBufLd;
    mi_rgn_BufListData_t     *pstBufLd = NULL;

    CamOsTsemDown(&pstBufLhd->stBufListSem);
    if (!CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList) && pstBufLhd->u16UserBufDepth <= 1)
    {
        CamOsTsemUp(&pstBufLhd->stBufListSem);
        *ppstBufLd = NULL;
        return MI_ERR_RGN_EXIST;
    }
    if (CamOsAtomicRead(&pstBufLhd->stBufCnt) >= pstBufLhd->u16MaxBufNum || CamOsAtomicRead(&pstBufLhd->stBufCnt) > 1)
    {
        pstBufLd = _MI_RGN_BUFQ_FindIdleBuf(pstBufLhd);
        if (pstBufLd)
        {
            if (pstBufLhd->u16MaxBufNum != 1 && CamOsAtomicRead(&pstBufLhd->stBufCnt) >= pstBufLhd->u16MaxBufNum
                && pstBufLd->u16UsingCnt)
            {
                CamOsTsemUp(&pstBufLhd->stBufListSem);
                *ppstBufLd = NULL;
                return MI_ERR_RGN_BUSY;
            }
            if (pstBufLd->stBufInfo.stSize.u32Width == pstInitParam->stSize.u32Width
                && pstBufLd->stBufInfo.stSize.u32Height == pstInitParam->stSize.u32Height
                && pstBufLd->stBufInfo.u32Stride == pstInitParam->u32Stride)
            {
                pstUserBufLd = CamOsMemAlloc(sizeof(mi_rgn_UserBufListData_t));
                mi_rgn_MemAllocCnt((MI_U32)pstUserBufLd, sizeof(mi_rgn_UserBufListData_t), E_MI_RGN_BUF_TYPE_MAX, 256);
                if (!pstUserBufLd)
                {
                    CamOsTsemUp(&pstBufLhd->stBufListSem);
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
                pstBufLhd->u16UserBufCnt++;
                CamOsTsemUp(&pstBufLhd->stBufListSem);
                *ppstBufLd = pstBufLd;
                return MI_SUCCESS;
            }
            pstBufLd->bNeedDel = TRUE;
            if (!pstBufLd->u16UsingCnt)
            {
                _MI_RGN_BUFQ_DelBuf(pstBufLd, pstBufLhd->eBufType);
                CamOsAtomicDecReturn(&pstBufLhd->stBufCnt);
                _MI_RGN_BUFQ_WakeUpEmpty(pstBufLhd);
            }
            pstBufLd = NULL;
        }
    }
    s32Ret = _MI_RGN_BUFQ_AllocBuf(pstInitParam, pu8BufName, pstBufLhd->eBufType, &pstBufLd);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsTsemUp(&pstBufLhd->stBufListSem);
        *ppstBufLd = NULL;
        return MI_ERR_RGN_NOBUF;
    }
    pstUserBufLd = CamOsMemAlloc(sizeof(mi_rgn_UserBufListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstUserBufLd, sizeof(mi_rgn_UserBufListData_t), E_MI_RGN_BUF_TYPE_MAX, 287);
    if (!pstUserBufLd)
    {
        _MI_RGN_BUFQ_DelBuf(pstBufLd, pstBufLhd->eBufType);
        CamOsTsemUp(&pstBufLhd->stBufListSem);
        *ppstBufLd = NULL;
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMemset(pstUserBufLd, 0, sizeof(mi_rgn_UserBufListData_t));
    pstUserBufLd->pstBufLd  = pstBufLd;
    pstUserBufLd->bNeedSync = TRUE;
    CAM_OS_LIST_ADD_TAIL(&pstUserBufLd->stUserBufList, &pstBufLhd->stUserBufList);
    pstBufLhd->u16UserBufCnt++;
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    *ppstBufLd = pstBufLd;
    return s32Ret;
}

static MI_S32 _MI_RGN_BUFQ_DiscardUserBuf(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_UserBufListData_t *pstUserBufLd;

    CamOsTsemDown(&pstBufLhd->stBufListSem);
    if (CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
    {
        CamOsTsemUp(&pstBufLhd->stBufListSem);
        return MI_ERR_RGN_BUF_EMPTY;
    }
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
    pstBufLhd->u16UserBufCnt--;
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_SyncBuf(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_UserBufListData_t *pstUserBufLd;
    mi_rgn_BufListData_t     *pstOldBufLd;
    mi_rgn_BufListData_t     *pstNewBufLd;
    MI_RGN_Point_t            stPoint = {0, 0};

    CamOsTsemDown(&pstBufLhd->stBufListSem);
    if (CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
    {
        CamOsTsemUp(&pstBufLhd->stBufListSem);
        return MI_ERR_RGN_BUF_EMPTY;
    }
    if (CAM_OS_LIST_EMPTY(&pstBufLhd->stBufList))
    {
        CamOsTsemUp(&pstBufLhd->stBufListSem);
        return MI_SUCCESS;
    }
    pstUserBufLd = CAM_OS_LIST_LAST_ENTRY(&pstBufLhd->stUserBufList, mi_rgn_UserBufListData_t, stUserBufList);
    if (!pstUserBufLd->bNeedSync)
    {
        CamOsTsemUp(&pstBufLhd->stBufListSem);
        return MI_SUCCESS;
    }
    pstOldBufLd             = CAM_OS_LIST_LAST_ENTRY(&pstBufLhd->stBufList, mi_rgn_BufListData_t, stBufList);
    pstNewBufLd             = pstUserBufLd->pstBufLd;
    pstUserBufLd->bNeedSync = FALSE;
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    if (pstOldBufLd == pstNewBufLd || !MI_RGN_SYS_CheckBufSizeAlike(&pstNewBufLd->stBufInfo, &pstOldBufLd->stBufInfo))
    {
        DBG_INFO(354, "Buf size not match!\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    DBG_INFO(357, "Old phyAddr:%llx to New phyAddr:%llx\n", pstOldBufLd->stBufInfo.phyAddr,
             pstNewBufLd->stBufInfo.phyAddr);
    MI_RGN_SYS_BlitBuf(&pstNewBufLd->stBufInfo, &pstOldBufLd->stBufInfo, &stPoint);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_UpdateBuf(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_UserBufListData_t *pstUserBufLd;

    CamOsTsemDown(&pstBufLhd->stBufListSem);
    if (CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
    {
        CamOsTsemUp(&pstBufLhd->stBufListSem);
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
    pstBufLhd->u16UserBufCnt--;
    CAM_OS_LIST_DEL(&pstUserBufLd->stUserBufList);
    mi_rgn_MemFreeCnt((MI_U32)pstUserBufLd, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstUserBufLd);
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_DelBufToLimit(mi_rgn_BufListHeadData_t *pstBufLhd, MI_U16 u16LimitNum)
{
    mi_rgn_BufListData_t     *pstBufLd;
    mi_rgn_BufListData_t     *pstBufLdNext;
    mi_rgn_UserBufListData_t *pstUserBufLd;
    MI_BOOL                   bUserBuf;
    MI_U16                    u16BufCnt = CamOsAtomicRead(&pstBufLhd->stBufCnt);

    if (!CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
        {
            if (CAM_OS_LIST_EMPTY(&pstUserBufLd->pstBufLd->stBufList))
            {
                u16BufCnt++;
            }
        }
    }
    if (u16BufCnt <= u16LimitNum)
    {
        return MI_SUCCESS;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufLd, pstBufLdNext, &pstBufLhd->stBufList, stBufList)
    {
        bUserBuf = FALSE;
        if (!pstBufLd->u16UsingCnt)
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
            {
                if (pstUserBufLd->pstBufLd == pstBufLd)
                {
                    bUserBuf = TRUE;
                    break;
                }
            }
        }
        if (pstBufLd->u16UsingCnt || bUserBuf)
        {
            pstBufLd->bNeedDel = TRUE;
        }
        else
        {
            _MI_RGN_BUFQ_DelBuf(pstBufLd, pstBufLhd->eBufType);
            CamOsAtomicDecReturn(&pstBufLhd->stBufCnt);
            _MI_RGN_BUFQ_WakeUpEmpty(pstBufLhd);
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
    CamOsTsemDown(&pstBufLhd->stBufListSem);
    _MI_RGN_BUFQ_DelBufToLimit(pstBufLhd, u16LimitNum);
    pstBufLhd->u16MaxBufNum = u16LimitNum;
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_DestroyUnusedBuf(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    mi_rgn_UserBufListData_t *pstUserBufLd;
    mi_rgn_UserBufListData_t *pstUserBufLdNext;

    CamOsTsemDown(&pstBufLhd->stBufListSem);
    if (!CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstUserBufLd, pstUserBufLdNext, &pstBufLhd->stUserBufList, stUserBufList)
        {
            if (CAM_OS_LIST_EMPTY(&pstUserBufLd->pstBufLd->stBufList))
            {
                _MI_RGN_BUFQ_SysBufDel(&pstUserBufLd->pstBufLd->stBufInfo, pstBufLhd->eBufType);
                mi_rgn_MemFreeCnt((MI_U32)pstUserBufLd->pstBufLd, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pstUserBufLd->pstBufLd);
            }
            CAM_OS_LIST_DEL(&pstUserBufLd->stUserBufList);
            pstBufLhd->u16UserBufCnt--;
            mi_rgn_MemFreeCnt((MI_U32)pstUserBufLd, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstUserBufLd);
        }
    }
    _MI_RGN_BUFQ_DelBufToLimit(pstBufLhd, 0);
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    _MI_RGN_BUFQ_WaitEmpty(pstBufLhd);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_IncHwRef(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    CamOsTsemDown(&pstBufLhd->stBufListSem);
    pstBufLhd->u16HwRefCnt++;
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_DecHwRef(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    CamOsTsemDown(&pstBufLhd->stBufListSem);
    pstBufLhd->u16HwRefCnt--;
    if (!pstBufLhd->u16HwRefCnt)
    {
        _MI_RGN_BUFQ_DelBufToLimit(pstBufLhd, 1);
    }
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_PriviewBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufInfo_t *pstBufInfo)
{
    mi_rgn_BufListData_t *pstBufLd;

    MI_BUG_ON(554, !pstBufLhd);
    MI_BUG_ON(555, !pstBufInfo);
    CamOsTsemDown(&pstBufLhd->stBufListSem);
    if (CAM_OS_LIST_EMPTY(&pstBufLhd->stBufList))
    {
        CamOsTsemUp(&pstBufLhd->stBufListSem);
        return MI_ERR_RGN_UNEXIST;
    }
    pstBufLd    = CAM_OS_LIST_LAST_ENTRY(&pstBufLhd->stBufList, mi_rgn_BufListData_t, stBufList);
    *pstBufInfo = pstBufLd->stBufInfo;
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_HoldOnBuf(mi_rgn_BufListHeadData_t *pstBufLhd, MI_BOOL bUnGet,
                                     mi_rgn_BufListData_t **ppstBufLd)
{
    mi_rgn_BufListData_t     *pstBufLd;
    mi_rgn_UserBufListData_t *pstUserBufLd;

    CamOsTsemDown(&pstBufLhd->stBufListSem);
    if (CAM_OS_LIST_EMPTY(&pstBufLhd->stBufList))
    {
        CamOsTsemUp(&pstBufLhd->stBufListSem);
        *ppstBufLd = NULL;
        return MI_ERR_RGN_NOBUF;
    }
    pstBufLd = CAM_OS_LIST_LAST_ENTRY(&pstBufLhd->stBufList, mi_rgn_BufListData_t, stBufList);
    if (bUnGet && !CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
        {
            if (pstUserBufLd->pstBufLd == pstBufLd)
            {
                CamOsTsemUp(&pstBufLhd->stBufListSem);
                *ppstBufLd = NULL;
                return MI_ERR_RGN_BUSY;
            }
        }
    }
    MI_BUG_ON(599, !pstBufLd);
    pstBufLd->u16UsingCnt++;
    *ppstBufLd = pstBufLd;
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_BUFQ_HoldOnTheBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufListData_t *pstTheBufLd,
                                        MI_BOOL bUnGet)
{
    mi_rgn_BufListData_t     *pstBufLd;
    mi_rgn_UserBufListData_t *pstUserBufLd;

    CamOsTsemDown(&pstBufLhd->stBufListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstBufLd, &pstBufLhd->stBufList, stBufList)
    {
        if (pstBufLd == pstTheBufLd)
        {
            if (bUnGet && !CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
            {
                CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
                {
                    if (pstUserBufLd->pstBufLd == pstTheBufLd)
                    {
                        CamOsTsemUp(&pstBufLhd->stBufListSem);
                        return MI_ERR_RGN_BUSY;
                    }
                }
            }
            pstTheBufLd->u16UsingCnt++;
            CamOsTsemUp(&pstBufLhd->stBufListSem);
            return MI_SUCCESS;
        }
    }
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    return MI_ERR_RGN_NOBUF;
}

static MI_S32 _MI_RGN_BUFQ_GiveUpBuf(mi_rgn_BufListHeadData_t *pstBufLhd, mi_rgn_BufListData_t *pstBufLd)
{
    mi_rgn_UserBufListData_t *pstUserBufLd;

    if (!pstBufLhd || !pstBufLd)
    {
        return MI_ERR_RGN_NULL_PTR;
    }
    CamOsTsemDown(&pstBufLhd->stBufListSem);
    pstBufLd->u16UsingCnt--;
    if (!pstBufLd->u16UsingCnt && pstBufLd->bNeedDel)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstUserBufLd, &pstBufLhd->stUserBufList, stUserBufList)
        {
            if (pstUserBufLd->pstBufLd == pstBufLd)
            {
                CAM_OS_LIST_DEL(&pstUserBufLd->stUserBufList);
                pstBufLhd->u16UserBufCnt--;
                mi_rgn_MemFreeCnt((MI_U32)pstUserBufLd, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pstUserBufLd);
                break;
            }
        }
        _MI_RGN_BUFQ_DelBuf(pstBufLd, pstBufLhd->eBufType);
        CamOsAtomicDecReturn(&pstBufLhd->stBufCnt);
        _MI_RGN_BUFQ_WakeUpEmpty(pstBufLhd);
    }
    CamOsTsemUp(&pstBufLhd->stBufListSem);
    return MI_SUCCESS;
}

static void _MI_RGN_BUFQ_GetOps(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    pstBufLhd->stBufListOps.fpGetBuf           = _MI_RGN_BUFQ_GetBuf;
    pstBufLhd->stBufListOps.fpUpdateBuf        = _MI_RGN_BUFQ_UpdateBuf;
    pstBufLhd->stBufListOps.fpDiscardUserBuf   = _MI_RGN_BUFQ_DiscardUserBuf;
    pstBufLhd->stBufListOps.fpSyncBuf          = _MI_RGN_BUFQ_SyncBuf;
    pstBufLhd->stBufListOps.fpDelBufToLimit    = _MI_RGN_BUFQ_DelBufToLimit;
    pstBufLhd->stBufListOps.fpIncHwRef         = _MI_RGN_BUFQ_IncHwRef;
    pstBufLhd->stBufListOps.fpDecHwRef         = _MI_RGN_BUFQ_DecHwRef;
    pstBufLhd->stBufListOps.fpLimitBufNum      = _MI_RGN_BUFQ_LimitBufNum;
    pstBufLhd->stBufListOps.fpDestroyUnusedBuf = _MI_RGN_BUFQ_DestroyUnusedBuf;
    pstBufLhd->stBufListOps.fpPreviewBuf       = _MI_RGN_BUFQ_PriviewBuf;
    pstBufLhd->stBufListOps.fpHoldOnBuf        = _MI_RGN_BUFQ_HoldOnBuf;
    pstBufLhd->stBufListOps.fpHoldOnTheBuf     = _MI_RGN_BUFQ_HoldOnTheBuf;
    pstBufLhd->stBufListOps.fpGiveUpBuf        = _MI_RGN_BUFQ_GiveUpBuf;
    pstBufLhd->stBufListOps.fpSetWaitEmpty     = _MI_RGN_BUFQ_SetWaitEmpty;
}

MI_S32 MI_RGN_BUFQ_ExchangeBuf(mi_rgn_BufListHeadData_t *pstDstBufLhd, mi_rgn_BufListHeadData_t *pstSrcBufLhd,
                               mi_rgn_BufListData_t *pstSrcBufLd)
{
    mi_rgn_BufListData_t *pstIdleBufLd;

    if (!pstSrcBufLhd || !pstSrcBufLd)
    {
        return MI_ERR_RGN_NOBUF;
    }
    CamOsTsemDown(&pstSrcBufLhd->stBufListSem);
    CAM_OS_LIST_DEL(&pstSrcBufLd->stBufList);
    CamOsAtomicDecReturn(&pstSrcBufLhd->stBufCnt);
    CamOsTsemUp(&pstSrcBufLhd->stBufListSem);
    CamOsTsemDown(&pstDstBufLhd->stBufListSem);
    pstIdleBufLd = _MI_RGN_BUFQ_FindIdleBuf(pstDstBufLhd);
    if (pstIdleBufLd && !pstIdleBufLd->u16UsingCnt)
    {
        CAM_OS_LIST_DEL(&pstIdleBufLd->stBufList);
        CamOsAtomicDecReturn(&pstDstBufLhd->stBufCnt);
    }
    CAM_OS_LIST_ADD_TAIL(&pstSrcBufLd->stBufList, &pstDstBufLhd->stBufList);
    CamOsAtomicIncReturn(&pstDstBufLhd->stBufCnt);
    CamOsTsemUp(&pstDstBufLhd->stBufListSem);
    if (pstIdleBufLd && !pstIdleBufLd->u16UsingCnt)
    {
        MI_RGN_SYS_InitBuf(&pstIdleBufLd->stBufInfo, 0);
        CamOsTsemDown(&pstSrcBufLhd->stBufListSem);
        CAM_OS_LIST_ADD(&pstIdleBufLd->stBufList, &pstSrcBufLhd->stBufList);
        CamOsAtomicIncReturn(&pstSrcBufLhd->stBufCnt);
        CamOsTsemUp(&pstSrcBufLhd->stBufListSem);
    }
    _MI_RGN_BUFQ_WakeUpEmpty(pstSrcBufLhd);
    return MI_SUCCESS;
}

mi_rgn_BufListHeadData_t *MI_RGN_BUFQ_CreateBufListHead(mi_rgn_BufType_e eType, MI_U16 u16GetDepth,
                                                        MI_U16 u16MaxCanvasNum)
{
    mi_rgn_BufListHeadNode_t *pstNode   = CamOsMemAlloc(sizeof(mi_rgn_BufListHeadNode_t));
    mi_rgn_BufListHeadData_t *pstBufLhd;

    if (!pstNode)
    {
        return NULL;
    }
    pstBufLhd = &pstNode->stBufLhd;
    CamOsMemset(pstNode, 0, sizeof(mi_rgn_BufListHeadNode_t));
    CAM_OS_INIT_LIST_HEAD(&pstBufLhd->stBufList);
    CAM_OS_INIT_LIST_HEAD(&pstBufLhd->stUserBufList);
    MI_BUG_ON(700, eType >= E_MI_RGN_BUF_TYPE_MAX);
    CamOsAtomicSet(&pstBufLhd->stBufCnt, 0);
    pstBufLhd->eBufType        = eType;
    pstBufLhd->u16MaxBufNum    = u16MaxCanvasNum ? u16MaxCanvasNum : 0xFFFF;
    pstBufLhd->u16UserBufDepth = u16GetDepth;
    CamOsTsemInit(&pstBufLhd->stBufListSem, 1);
    CamOsTsemDown(&g_stBufLhdListSem);
    CAM_OS_LIST_ADD_TAIL(&pstNode->stNode, &g_stBufLhdList);
    pstBufLhd->u32RefCnt = 1;
    _MI_RGN_BUFQ_GetOps(pstBufLhd);
    CamOsTsemUp(&g_stBufLhdListSem);
    return pstBufLhd;
}

mi_rgn_BufListHeadData_t *MI_RGN_BUFQ_MoveBufListHead(mi_rgn_BufListHeadData_t *pstDstBufLhd,
                                                      mi_rgn_BufListHeadData_t *pstSrcBufLhd)
{
    mi_rgn_BufListHeadNode_t *pstNode;

    if (pstDstBufLhd == pstSrcBufLhd)
    {
        return pstSrcBufLhd;
    }
    CamOsTsemDown(&g_stBufLhdListSem);
    if (pstDstBufLhd)
    {
        pstDstBufLhd->u32RefCnt--;
        if (!pstDstBufLhd->u32RefCnt)
        {
            pstNode = CAM_OS_CONTAINER_OF(pstDstBufLhd, mi_rgn_BufListHeadNode_t, stBufLhd);
            CAM_OS_LIST_DEL(&pstNode->stNode);
            _MI_RGN_BUFQ_SetWaitEmpty(pstDstBufLhd, FALSE, 0);
            CamOsTsemDeinit(&pstDstBufLhd->stBufListSem);
            CamOsMemRelease(pstNode);
        }
    }
    if (pstSrcBufLhd)
    {
        pstSrcBufLhd->u32RefCnt++;
    }
    CamOsTsemUp(&g_stBufLhdListSem);
    return pstSrcBufLhd;
}

void MI_RGN_BUFQ_DestroyBufListHead(mi_rgn_BufListHeadData_t *pstBufLhd)
{
    MI_RGN_BUFQ_MoveBufListHead(pstBufLhd, NULL);
}

MI_S32 MI_RGN_BUFQ_SetEnv(void)
{
    CamOsTsemInit(&g_stBufLhdListSem, 1);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_BUFQ_Rmmod(void)
{
    CamOsTsemDeinit(&g_stBufLhdListSem);
    return MI_SUCCESS;
}
