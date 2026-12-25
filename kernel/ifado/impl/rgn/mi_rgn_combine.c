#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_local.h"
#include "mi_rgn_state.h"
#include "mi_rgn_sys.h"

#define MI_RGN_COMBINE_RECT_POOL_SIZE 0x8000

#define MI_RGN_COMBINE_IS_OVERLAP(pos1, size1, pos2, size2) \
    ((pos2) <= (size1) - 1 + (pos1) && (pos1) <= (size2) - 1 + (pos2))

#define MI_RGN_COMBINE_IS_LOWER(ld1, ld2)                                             \
    ((ld1)->stAttachedChnPortPara.u32Layer < (ld2)->stAttachedChnPortPara.u32Layer    \
     || ((ld1)->stAttachedChnPortPara.u32Layer == (ld2)->stAttachedChnPortPara.u32Layer \
         && (ld1)->u8Id < (ld2)->u8Id))

#define MI_RGN_COMBINE_MOVE_LIST(from, to) \
    do                                     \
    {                                      \
        CAM_OS_LIST_ADD_TAIL(to, from);    \
        CAM_OS_LIST_DEL(from);             \
    } while (0)

struct MI_RGN_COMBINE_BufInitOptData_s
{
    mi_rgn_BufInfo_t stBufInfo;
    MI_U32 u32InitVal;
};

typedef struct MI_RGN_COMBINE_BufInitOptData_s MI_RGN_COMBINE_BufInitOptData_t;

struct MI_RGN_COMBINE_BufBlitOptData_s
{
    mi_rgn_BufInfo_t stBufInfoTo;
    mi_rgn_BufInfo_t stBufInfoFrom;
    MI_RGN_Point_t stPoint;
};

typedef struct MI_RGN_COMBINE_BufBlitOptData_s MI_RGN_COMBINE_BufBlitOptData_t;

struct MI_RGN_COMBINE_BufFillRectOptData_s
{
    mi_rgn_BufInfo_t stBufInfoTo;
    MI_RGN_Rect_t stRect;
    MI_U32 u32ColorVal;
};

typedef struct MI_RGN_COMBINE_BufFillRectOptData_s MI_RGN_COMBINE_BufFillRectOptData_t;

struct MI_RGN_COMBINE_BufFillPolyOptData_s
{
    mi_rgn_BufInfo_t stBufInfoTo;
    MI_RGN_Poly_t stPoly;
    MI_U32 u32ColorVal;
};

typedef struct MI_RGN_COMBINE_BufFillPolyOptData_s MI_RGN_COMBINE_BufFillPolyOptData_t;

struct MI_RGN_COMBINE_BufDrawWorkData_s
{
    struct CamOsListHead_t stBufOptList;
    CamOsMutex_t *pstChnPortMutex;
    MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo;
    MI_BOOL *pbFlipCoverBuf;
};

typedef struct MI_RGN_COMBINE_BufDrawWorkData_s MI_RGN_COMBINE_BufDrawWorkData_t;

struct MI_RGN_COMBINE_BufDrawWork_s
{
    struct CamOsListHead_t stBufDrawWorkList;
    MI_RGN_COMBINE_BufDrawWorkData_t stDrawWorkData;
};

typedef struct MI_RGN_COMBINE_BufDrawWork_s MI_RGN_COMBINE_BufDrawWork_t;

struct MI_RGN_COMBINE_FrontBufDescListHeadData_s
{
    struct CamOsListHead_t stFrontBufDescList;
    struct CamOsListHead_t stBlendingList;
    MI_RGN_OsdInitParam_t stOsdInitParam;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_BOOL bShow;
    MI_U8 u8OsdCnt;
    MI_U8 u8BlendCnt;
};

typedef struct MI_RGN_COMBINE_FrontBufDescListHeadData_s MI_RGN_COMBINE_FrontBufDescListHeadData_t;

struct MI_RGN_COMBINE_FrontBufDescListData_s
{
    struct CamOsListHead_t stFrontBufDescList;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLd;
};

typedef struct MI_RGN_COMBINE_FrontBufDescListData_s MI_RGN_COMBINE_FrontBufDescListData_t;

struct MI_RGN_COMBINE_ValueHolder_s
{
    struct CamOsListHead_t stHolderList;
    void **ppLeftKey;
    void *pRightVal;
    void (*fpValueEqual)(void **, void *);
    void (*fpValueDiscard)(void *);
};

typedef struct MI_RGN_COMBINE_ValueHolder_s MI_RGN_COMBINE_ValueHolder_t;

struct MI_RGN_COMBINE_BufBlendOptData_s
{
    mi_rgn_BufInfo_t stBufInfoTo;
    MI_RGN_OsdAlphaAttr_t stAlphaAttrTo;
    mi_rgn_BufInfo_t stBufInfoTop;
    MI_RGN_Point_t stPointTop;
    MI_RGN_Rect_t stRectBtm;
};

typedef struct MI_RGN_COMBINE_BufBlendOptData_s MI_RGN_COMBINE_BufBlendOptData_t;

struct MI_RGN_COMBINE_RectListData_s
{
    struct CamOsListHead_t stRectList;
    MI_BOOL bRefer;
    MI_RGN_Rect_t stRect;
    mi_rgn_BufInfo_t stBufInfo;
};

typedef struct MI_RGN_COMBINE_RectListData_s MI_RGN_COMBINE_RectListData_t;

struct MI_RGN_COMBINE_OverlayMsg_s
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLdTop;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLdBtm;
};

typedef struct MI_RGN_COMBINE_OverlayMsg_s MI_RGN_COMBINE_OverlayMsg_t;

struct MI_RGN_COMBINE_Overlay_s
{
    struct CamOsListHead_t stBlendingList;
    MI_RGN_COMBINE_OverlayMsg_t stOverlayMsg;
};

typedef struct MI_RGN_COMBINE_Overlay_s MI_RGN_COMBINE_Overlay_t;

struct MI_RGN_COMBINE_BufOptData_s
{
    struct CamOsListHead_t stBufOptList;
    MI_RGN_COMBINE_BufOptType_e eOptType;
    union
    {
        MI_RGN_COMBINE_BufInitOptData_t stInitOpt;
        MI_RGN_COMBINE_BufBlitOptData_t stBlitOpt;
        MI_RGN_COMBINE_BufFillRectOptData_t stFillRectOpt;
        MI_RGN_COMBINE_BufFillPolyOptData_t stFillPolyOpt;
        MI_RGN_COMBINE_BufBlendOptData_t stBlendOpt;
    };
};

typedef struct MI_RGN_COMBINE_BufOptData_s MI_RGN_COMBINE_BufOptData_t;

static CAM_OS_LIST_HEAD(g_stBufWorkQ);
static CamOsRwsem_t gp_stBufWorkQSem;
static CamOsCondition_t g_stBufWorkQCond;
static CamOsTsem_t gp_stBufDoWorkSem;
static CamOsThread gp_stBufOptWorkThread;

#define MI_RGN_COMBINE_ADD_VALUE_HOLDER(line, left, right, equal, discard, head)                                    \
    do                                                                                                              \
    {                                                                                                               \
        MI_RGN_COMBINE_ValueHolder_t *pstHolder = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_ValueHolder_t));              \
        mi_rgn_MemAllocCnt((MI_U32)pstHolder, sizeof(MI_RGN_COMBINE_ValueHolder_t), E_MI_RGN_BUF_TYPE_MAX, line);   \
        MI_BUG_ON(line, !pstHolder);                                                                                \
        pstHolder->ppLeftKey      = (void **)(left);                                                                \
        pstHolder->pRightVal      = (void *)(right);                                                                \
        pstHolder->fpValueEqual   = equal;                                                                          \
        pstHolder->fpValueDiscard = discard;                                                                        \
        CAM_OS_LIST_ADD_TAIL(&pstHolder->stHolderList, head);                                                       \
    } while (0)

MI_BOOL MI_RGN_COMBINE_CheckBlend(MI_BOOL bOverlay, struct CamOsListHead_t *pstListHead)
{
    return FALSE;
}

static MI_S32 _MI_RGN_COMBINE_EnqueueBufInitOpt(mi_rgn_BufInfo_t *pstBufInfo, MI_U32 u32InitVal, struct CamOsListHead_t *pstBufOptListHead)
{
    MI_RGN_COMBINE_BufOptData_t *pstBufOptData = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_BufOptData_t));

    mi_rgn_MemAllocCnt((MI_U32)pstBufOptData, sizeof(MI_RGN_COMBINE_BufOptData_t), E_MI_RGN_BUF_TYPE_MAX, 707);
    MI_BUG_ON(708, !pstBufOptData);
    pstBufOptData->eOptType = E_MI_RGN_COMBINE_BUF_OPTTYPE_INIT;
    CamOsMemcpy(&pstBufOptData->stInitOpt.stBufInfo, pstBufInfo, sizeof(mi_rgn_BufInfo_t));
    pstBufOptData->stInitOpt.u32InitVal = u32InitVal;
    DBG_INFO(713, "[%d, %d] phyAddr:0x%llx initVal:0x%x\n", pstBufInfo->stSize.u32Width, pstBufInfo->stSize.u32Height,
             pstBufInfo->phyAddr, u32InitVal);
    CAM_OS_LIST_ADD_TAIL(&pstBufOptData->stBufOptList, pstBufOptListHead);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_EnqueueBufBlitOpt(mi_rgn_BufInfo_t *pstBufInfoTo, mi_rgn_BufInfo_t *pstBufInfoFrom, MI_RGN_Point_t *pstPoint, struct CamOsListHead_t *pstBufOptListHead)
{
    MI_RGN_COMBINE_BufOptData_t *pstBufOptData = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_BufOptData_t));

    mi_rgn_MemAllocCnt((MI_U32)pstBufOptData, sizeof(MI_RGN_COMBINE_BufOptData_t), E_MI_RGN_BUF_TYPE_MAX, 731);
    MI_BUG_ON(732, !pstBufOptData);
    pstBufOptData->eOptType = E_MI_RGN_COMBINE_BUF_OPTTYPE_BLIT;
    CamOsMemcpy(&pstBufOptData->stBlitOpt.stBufInfoTo, pstBufInfoTo, sizeof(mi_rgn_BufInfo_t));
    CamOsMemcpy(&pstBufOptData->stBlitOpt.stBufInfoFrom, pstBufInfoFrom, sizeof(mi_rgn_BufInfo_t));
    CamOsMemcpy(&pstBufOptData->stBlitOpt.stPoint, pstPoint, sizeof(MI_RGN_Point_t));
    DBG_INFO(738, "[%d, %d, %d, %d] to phyAddr:0x%llx\n", pstPoint->u32X, pstPoint->u32Y,
             pstBufInfoFrom->stSize.u32Width, pstBufInfoFrom->stSize.u32Height, pstBufInfoTo->phyAddr);
    CAM_OS_LIST_ADD_TAIL(&pstBufOptData->stBufOptList, pstBufOptListHead);
    return MI_SUCCESS;
}

static void _MI_RGN_COMBINE_EnqueueBufOpts(mi_rgn_BufListData_t *pstBufLd, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd, MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork)
{
    struct CamOsListHead_t                 stRectListHead = {NULL, NULL};
    MI_RGN_Point_t                         stPoint        = {0, 0};
    mi_rgn_BufInfo_t                       stBufInfo;
    MI_RGN_COMBINE_FrontBufDescListData_t *pstFrontBufDescLd;
    MI_RGN_COMBINE_RectListData_t         *pstRectLd;
    MI_RGN_COMBINE_RectListData_t         *pstRectLdNext;
    void                                  *pRectPool;

    if (!CAM_OS_LIST_EMPTY(&pstBufLd->stBufList))
    {
        _MI_RGN_COMBINE_EnqueueBufInitOpt(&pstBufLd->stBufInfo, g_u32ColorKeyMask,
                                          &pstBufDrawWork->stDrawWorkData.stBufOptList);
    }
    CAM_OS_INIT_LIST_HEAD(&stRectListHead);
    pRectPool = CamOsMemAlloc(MI_RGN_COMBINE_RECT_POOL_SIZE);
    mi_rgn_MemAllocCnt((MI_U32)pRectPool, MI_RGN_COMBINE_RECT_POOL_SIZE, E_MI_RGN_BUF_TYPE_MAX, 764);
    CamOsMemset(pRectPool, 0, MI_RGN_COMBINE_RECT_POOL_SIZE);
    if (CAM_OS_LIST_EMPTY(&pstFrontBufDescLhd->stBlendingList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstFrontBufDescLd, &pstFrontBufDescLhd->stFrontBufDescList, stFrontBufDescList)
        {
            if (pstFrontBufDescLd->pstChnPortLd->pstBufLhd->stBufListOps.fpPreviewBuf(
                    pstFrontBufDescLd->pstChnPortLd->pstBufLhd, &stBufInfo)
                == MI_SUCCESS)
            {
                stPoint.u32X = pstFrontBufDescLd->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32X
                               - pstFrontBufDescLhd->stPoint.u32X;
                stPoint.u32Y = pstFrontBufDescLd->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32Y
                               - pstFrontBufDescLhd->stPoint.u32Y;
                _MI_RGN_COMBINE_EnqueueBufBlitOpt(&pstBufLd->stBufInfo, &stBufInfo, &stPoint,
                                                  &pstBufDrawWork->stDrawWorkData.stBufOptList);
            }
        }
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRectLd, pstRectLdNext, &stRectListHead, stRectList)
    {
        stPoint.u32X = pstRectLd->stRect.s32X - pstFrontBufDescLhd->stPoint.u32X;
        stPoint.u32Y = pstRectLd->stRect.s32Y - pstFrontBufDescLhd->stPoint.u32Y;
        _MI_RGN_COMBINE_EnqueueBufBlitOpt(&pstBufLd->stBufInfo, &pstRectLd->stBufInfo, &stPoint,
                                          &pstBufDrawWork->stDrawWorkData.stBufOptList);
        CAM_OS_LIST_DEL(&pstRectLd->stRectList);
    }
    mi_rgn_MemFreeCnt((MI_U32)pRectPool, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pRectPool);
}

static MI_S32 _MI_RGN_COMBINE_DiscardDrawWork(MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork)
{
    MI_RGN_COMBINE_BufOptData_t *pstBufOptData;
    MI_RGN_COMBINE_BufOptData_t *pstBufOptDataNext;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufOptData, pstBufOptDataNext, &pstBufDrawWork->stDrawWorkData.stBufOptList,
                                    stBufOptList)
    {
        CAM_OS_LIST_DEL(&pstBufOptData->stBufOptList);
        mi_rgn_MemFreeCnt((MI_U32)pstBufOptData, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstBufOptData);
    }
    mi_rgn_MemFreeCnt((MI_U32)pstBufDrawWork, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstBufDrawWork);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_CreateDrawWork(MI_RGN_COMBINE_BufDrawWork_t **ppstBufDrawWork)
{
    MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_BufDrawWork_t));

    mi_rgn_MemAllocCnt((MI_U32)pstBufDrawWork, sizeof(MI_RGN_COMBINE_BufDrawWork_t), E_MI_RGN_BUF_TYPE_MAX, 884);
    MI_BUG_ON(885, !pstBufDrawWork);
    CamOsMemset(pstBufDrawWork, 0, sizeof(MI_RGN_COMBINE_BufDrawWork_t));
    CAM_OS_INIT_LIST_HEAD(&pstBufDrawWork->stDrawWorkData.stBufOptList);
    *ppstBufDrawWork = pstBufDrawWork;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_EnqueueDrawWork(MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo, CamOsMutex_t *pstChnPortMutex)
{
    MI_BUG_ON(897, !pstChnPortMutex);
    pstBufDrawWork->stDrawWorkData.pstChnPortMutex     = pstChnPortMutex;
    pstBufDrawWork->stDrawWorkData.pstChnPortSwBufInfo = pstChnPortSwBufInfo;
    CamOsRwsemDownWrite(&gp_stBufWorkQSem);
    CAM_OS_LIST_ADD_TAIL(&pstBufDrawWork->stBufDrawWorkList, &g_stBufWorkQ);
    CamOsRwsemUpWrite(&gp_stBufWorkQSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_DoDrawWork(MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo, MI_RGN_COMBINE_BufDrawWorkData_t *pstBufDrawWorkData)
{
    MI_RGN_COMBINE_BufOptData_t *pstBufOptData;
    MI_RGN_COMBINE_BufOptData_t *pstBufOptDataNext;
    mi_rgn_BufListHeadData_t    *pstBufLhd;
    MI_U8                        i;

    if (pstChnPortSwBufInfo && pstBufDrawWorkData->pstChnPortSwBufInfo != pstChnPortSwBufInfo)
    {
        return MI_ERR_RGN_BUSY;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufOptData, pstBufOptDataNext, &pstBufDrawWorkData->stBufOptList, stBufOptList)
    {
        switch (pstBufOptData->eOptType)
        {
            case E_MI_RGN_COMBINE_BUF_OPTTYPE_INIT:
                MI_RGN_SYS_InitBuf(&pstBufOptData->stInitOpt.stBufInfo, pstBufOptData->stInitOpt.u32InitVal);
                DBG_INFO(929, "Init\n");
                break;
            case E_MI_RGN_COMBINE_BUF_OPTTYPE_BLIT:
                MI_RGN_SYS_BlitBuf(&pstBufOptData->stBlitOpt.stBufInfoTo, &pstBufOptData->stBlitOpt.stBufInfoFrom,
                                   &pstBufOptData->stBlitOpt.stPoint);
                DBG_INFO(935, "Blit\n");
                break;
            case E_MI_RGN_COMBINE_BUF_OPTTYPE_FILL_RECT:
                if (pstBufOptData->stFillRectOpt.stBufInfoTo.eFmt != E_MI_RGN_BUF_FMT_1BPP)
                {
                    MI_RGN_SYS_FillRectBuf(&pstBufOptData->stFillRectOpt.stBufInfoTo,
                                           &pstBufOptData->stFillRectOpt.stRect,
                                           pstBufOptData->stFillRectOpt.u32ColorVal);
                }
                DBG_INFO(953, "Fill\n");
                break;
            default:
                MI_SYS_Proc_BugOn(975);
                break;
        }
        CAM_OS_LIST_DEL(&pstBufOptData->stBufOptList);
        mi_rgn_MemFreeCnt((MI_U32)pstBufOptData, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstBufOptData);
    }
    CamOsMutexLock(pstBufDrawWorkData->pstChnPortMutex);
    for (i = 0; i < pstBufDrawWorkData->pstChnPortSwBufInfo->u8Num; i++)
    {
        pstBufLhd = pstBufDrawWorkData->pstChnPortSwBufInfo->pastSwBufInfo[i].pstBufLhd;
        if (pstBufLhd && !CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
        {
            MI_RGN_SYS_UnVmap(
                &CAM_OS_LIST_FIRST_ENTRY(&pstBufLhd->stUserBufList, mi_rgn_UserBufListData_t, stUserBufList)
                     ->pstBufLd->stBufInfo);
        }
        pstBufLhd->stBufListOps.fpUpdateBuf(pstBufLhd);
    }
    MI_RGN_STATE_CHECKOUT(993, pstBufDrawWorkData->pstChnPortSwBufInfo->eState,
                          E_MI_RGN_STATE_REBUILD | E_MI_RGN_STATE_DRAW_WORK, E_MI_RGN_STATE_SW_MODE);
    if (pstBufDrawWorkData->pbFlipCoverBuf)
    {
        *pstBufDrawWorkData->pbFlipCoverBuf = TRUE;
    }
    CamOsMutexUnlock(pstBufDrawWorkData->pstChnPortMutex);
    return MI_SUCCESS;
}

static void *_MI_RGN_COMBINE_BufWorkThread(void *arg)
{
    do
    {
        CamOsConditionTimedWait(&g_stBufWorkQCond, !CAM_OS_LIST_EMPTY(&g_stBufWorkQ), 100);
        MI_RGN_COMBINE_FlushWork(NULL);
    } while (CamOsThreadShouldStop() != CAM_OS_OK);
    return NULL;
}

static MI_S32 _MI_RGN_COMBINE_CalculatePosDistance(MI_S32 s32XposLt, MI_S32 s32YposLt, MI_U32 u32Width, MI_U32 u32Height, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd, MI_U32 *pu32Distance)
{
    MI_RGN_COMBINE_FrontBufDescListData_t *pstFrontBufDescLd;
    MI_U32                                 u32CenterX = s32XposLt + u32Width / 2;
    MI_U32                                 u32CenterY = s32YposLt + u32Height / 2;
    MI_U32                                 u32CenterXCmp;
    MI_U32                                 u32CenterYCmp;
    MI_U32                                 u32DiffX;
    MI_U32                                 u32DiffY;
    MI_U32                                 u32Distance;
    MI_U32                                 u32MinDistance = 0xFFFFFFFF;

    *pu32Distance = u32MinDistance;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstFrontBufDescLd, &pstFrontBufDescLhd->stFrontBufDescList, stFrontBufDescList)
    {
        if (!pstFrontBufDescLd->pstChnPortLd)
        {
            DBG_ERR(1291, "Front buf desc list data:%x\n", pstFrontBufDescLd);
            DBG_ERR(1292, "pstChnPortLd is NULL\n");
            MI_SYS_Proc_BugOn(1293);
        }
        u32CenterXCmp = pstFrontBufDescLd->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32X
                        + pstFrontBufDescLd->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Width / 2;
        u32CenterYCmp = pstFrontBufDescLd->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32Y
                        + pstFrontBufDescLd->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Height / 2;
        u32DiffX       = u32CenterX > u32CenterXCmp ? u32CenterX - u32CenterXCmp : u32CenterXCmp - u32CenterX;
        u32DiffY       = u32CenterY > u32CenterYCmp ? u32CenterY - u32CenterYCmp : u32CenterYCmp - u32CenterY;
        u32Distance    = u32DiffX * u32DiffX + u32DiffY * u32DiffY;
        u32MinDistance = u32MinDistance < u32Distance ? u32MinDistance : u32Distance;
    }
    *pu32Distance = u32MinDistance;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_CalculateFrontBufferSize(MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd)
{
    MI_RGN_COMBINE_FrontBufDescListData_t *pstFrontBufDescLd;
    MI_RGN_COMBINE_ChnPortListData_t      *pstChnPortLd;
    MI_RGN_Point_t                         stPointMin;
    MI_RGN_OsdAlphaAttr_t                  stOsdAlphaAttr;
    MHAL_RGN_GopPixelFormat_e              eMhalPixelFmt;
    MI_RGN_PixelFormat_e                   ePixelFmt = 0;
    MI_U32                                 u32MaxX   = 0;
    MI_U32                                 u32MaxY   = 0;
    MI_BOOL                                bInit     = FALSE;
    MI_BOOL                                bShow     = FALSE;
    MI_U32                                 u32OffsetX;

    if (CAM_OS_LIST_EMPTY(&pstFrontBufDescLhd->stFrontBufDescList))
    {
        DBG_INFO(1328, "Empty front buffer!\n");
        return MI_SUCCESS;
    }
    CamOsMemset(&stPointMin, 0, sizeof(stPointMin));
    CAM_OS_LIST_FOR_EACH_ENTRY(pstFrontBufDescLd, &pstFrontBufDescLhd->stFrontBufDescList, stFrontBufDescList)
    {
        pstChnPortLd = pstFrontBufDescLd->pstChnPortLd;
        if (!bInit)
        {
            ePixelFmt = pstChnPortLd->stRgnAttr.stOsdInitParam.ePixelFmt;
            u32MaxX   = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32X
                      + pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Width;
            u32MaxY = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32Y
                      + pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Height;
            stPointMin     = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint;
            stOsdAlphaAttr = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stOsdAlphaAttr;
            bInit          = TRUE;
        }
        else
        {
            if (pstChnPortLd->stRgnAttr.stOsdInitParam.ePixelFmt != ePixelFmt)
            {
                DBG_ERR(1351, "Only support one format!\n");
                return MI_ERR_RGN_NOT_SUPPORT;
            }
            u32MaxX = MI_RGN_MAX(u32MaxX, pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32X
                                       + pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Width);
            u32MaxY = MI_RGN_MAX(u32MaxY, pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32Y
                                       + pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Height);
            stPointMin.u32X = MI_RGN_MIN((MI_S32)stPointMin.u32X,
                                  (MI_S32)pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32X);
            stPointMin.u32Y = MI_RGN_MIN((MI_S32)stPointMin.u32Y,
                                  (MI_S32)pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32Y);
        }
        bShow |= pstChnPortLd->stAttachedChnPortPara.bShow;
    }
    u32MaxY = MI_RGN_MIN(u32MaxY, 0x2000);
    u32MaxX = MI_RGN_MIN(u32MaxX, 0x4000);
    MI_RGN_CONVERT_PIXEL_FORMAT(1368, ePixelFmt, eMhalPixelFmt);
    pstFrontBufDescLhd->stPoint.u32X =
        stPointMin.u32X / g_stMhalChipCapOps.fpGetGopXPosAlign(eMhalPixelFmt)
        * g_stMhalChipCapOps.fpGetGopXPosAlign(eMhalPixelFmt);
    pstFrontBufDescLhd->stPoint.u32Y = stPointMin.u32Y;
    u32OffsetX                       = stPointMin.u32X - pstFrontBufDescLhd->stPoint.u32X;
    pstFrontBufDescLhd->stOsdInitParam.stSize.u32Width =
        (u32MaxX - 1 + g_stMhalChipCapOps.fpGetGopWidthAlign(eMhalPixelFmt) - pstFrontBufDescLhd->stPoint.u32X
         + u32OffsetX)
        / g_stMhalChipCapOps.fpGetGopWidthAlign(eMhalPixelFmt) * g_stMhalChipCapOps.fpGetGopWidthAlign(eMhalPixelFmt);
    pstFrontBufDescLhd->stOsdInitParam.stSize.u32Height = u32MaxY - stPointMin.u32Y;
    pstFrontBufDescLhd->stOsdInitParam.ePixelFmt        = ePixelFmt;
    pstFrontBufDescLhd->stOsdAlphaAttr                  = stOsdAlphaAttr;
    pstFrontBufDescLhd->bShow                           = bShow;
    DBG_INFO(1381, "Calculate frontbuffer max width %d heitght %d start pos x: %d y: %d\n",
             pstFrontBufDescLhd->stOsdInitParam.stSize.u32Width, pstFrontBufDescLhd->stOsdInitParam.stSize.u32Height,
             pstFrontBufDescLhd->stPoint.u32X, pstFrontBufDescLhd->stPoint.u32Y);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_CalFrontBuf(MI_U32 u32FreeGwinCnt, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd)
{
    MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstTargetLhd = NULL;
    MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstTmpLhd;
    MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstSwapLhd;
    MI_RGN_COMBINE_FrontBufDescListData_t     *pstFrontBufDescLd;
    MI_RGN_COMBINE_FrontBufDescListData_t     *pstFrontBufDescLdPos;
    MI_RGN_COMBINE_FrontBufDescListData_t     *pstFrontBufDescLdNext;
    MI_RGN_COMBINE_FrontBufDescListData_t     *pstNewLd;
    MI_U32                                     u32Distance    = 0;
    MI_U32                                     u32MinDistance = 0xFFFFFFFF;
    MI_BOOL                                    bOverlapX;
    MI_BOOL                                    bOverlapY;
    MI_U8                                      i;

    DBG_ENTER(1399, "");
    if (pstChnPortListData->stAttachedChnPortPara.bShow != TRUE)
    {
        if (pstChnPortListData->pstSwBufInfo)
        {
            pstChnPortListData->pstBufLhd->stBufListOps.fpIncHwRef(pstChnPortListData->pstBufLhd);
            pstChnPortListData->pstSwBufInfo = NULL;
        }
        DBG_INFO(1411, "bShow = %d\n", pstChnPortListData->stAttachedChnPortPara.bShow);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    DBG_INFO(1415, "Start to cal osd x %d y %d w %d h %d\n",
             pstChnPortListData->stAttachedChnPortPara.stOsdChnPort.stPoint.u32X,
             pstChnPortListData->stAttachedChnPortPara.stOsdChnPort.stPoint.u32Y,
             pstChnPortListData->stRgnAttr.stOsdInitParam.stSize.u32Width,
             pstChnPortListData->stRgnAttr.stOsdInitParam.stSize.u32Height);
    for (i = 0; i < u32FreeGwinCnt; i++)
    {
        pstTmpLhd = &pstFrontBufDescLhd[i];
        if (CAM_OS_LIST_EMPTY(&pstTmpLhd->stFrontBufDescList))
        {
            pstTargetLhd = pstTmpLhd;
            break;
        }
        if (pstChnPortListData->stRgnAttr.stOsdInitParam.ePixelFmt == pstTmpLhd->stOsdInitParam.ePixelFmt)
        {
            _MI_RGN_COMBINE_CalculatePosDistance(pstChnPortListData->stAttachedChnPortPara.stOsdChnPort.stPoint.u32X,
                                                 pstChnPortListData->stAttachedChnPortPara.stOsdChnPort.stPoint.u32Y,
                                                 pstChnPortListData->stRgnAttr.stOsdInitParam.stSize.u32Width,
                                                 pstChnPortListData->stRgnAttr.stOsdInitParam.stSize.u32Height,
                                                 pstTmpLhd, &u32Distance);
            if (u32Distance < u32MinDistance)
            {
                u32MinDistance = u32Distance;
                pstTargetLhd   = pstTmpLhd;
            }
        }
    }
    if (!pstTargetLhd)
    {
        DBG_WRN(1447, "[%d-%d-%d-%d-%d] Too many different format OSD\n");
        return MI_ERR_RGN_EXIST;
    }
    DBG_INFO(1450, "Reason > Buffer Empty ? %c, Idx %d\n",
             CAM_OS_LIST_EMPTY(&pstTargetLhd->stFrontBufDescList) ? 'Y' : 'N', pstTargetLhd - pstFrontBufDescLhd);
    pstNewLd = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_FrontBufDescListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstNewLd, sizeof(MI_RGN_COMBINE_FrontBufDescListData_t), E_MI_RGN_BUF_TYPE_MAX, 1453);
    MI_BUG_ON(1454, !pstNewLd);
    CamOsMemset(pstNewLd, 0, sizeof(MI_RGN_COMBINE_FrontBufDescListData_t));
    pstNewLd->pstChnPortLd = pstChnPortListData;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstFrontBufDescLd, &pstTargetLhd->stFrontBufDescList, stFrontBufDescList)
    {
        if (MI_RGN_COMBINE_IS_LOWER(pstChnPortListData, pstFrontBufDescLd->pstChnPortLd))
        {
            break;
        }
    }
    CAM_OS_LIST_ADD_TAIL(&pstNewLd->stFrontBufDescList, &pstFrontBufDescLd->stFrontBufDescList);
    pstTargetLhd->u8OsdCnt++;
    _MI_RGN_COMBINE_CalculateFrontBufferSize(pstTargetLhd);
    i = 0;
    while (i < u32FreeGwinCnt)
    {
        pstTmpLhd = &pstFrontBufDescLhd[i];
        if (pstTargetLhd == pstTmpLhd || CAM_OS_LIST_EMPTY(&pstTmpLhd->stFrontBufDescList))
        {
            i++;
            continue;
        }
        bOverlapX = MI_RGN_COMBINE_IS_OVERLAP(pstTargetLhd->stPoint.u32X, pstTargetLhd->stOsdInitParam.stSize.u32Width,
                                              pstTmpLhd->stPoint.u32X, pstTmpLhd->stOsdInitParam.stSize.u32Width);
        bOverlapY = MI_RGN_COMBINE_IS_OVERLAP(pstTargetLhd->stPoint.u32Y, pstTargetLhd->stOsdInitParam.stSize.u32Height,
                                              pstTmpLhd->stPoint.u32Y, pstTmpLhd->stOsdInitParam.stSize.u32Height);
        if (!bOverlapY || !bOverlapX)
        {
            i++;
            continue;
        }
        if (pstTargetLhd <= pstTmpLhd)
        {
            pstSwapLhd   = pstTargetLhd;
            pstTargetLhd = pstTmpLhd;
            pstTmpLhd    = pstSwapLhd;
        }
        if (pstTmpLhd->stOsdInitParam.ePixelFmt != pstTargetLhd->stOsdInitParam.ePixelFmt)
        {
            return MI_SUCCESS;
        }
        pstFrontBufDescLdPos = CAM_OS_LIST_FIRST_ENTRY(&pstTmpLhd->stFrontBufDescList,
                                                       MI_RGN_COMBINE_FrontBufDescListData_t, stFrontBufDescList);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFrontBufDescLd, pstFrontBufDescLdNext, &pstTargetLhd->stFrontBufDescList,
                                        stFrontBufDescList)
        {
            for (; &pstFrontBufDescLdPos->stFrontBufDescList != &pstTmpLhd->stFrontBufDescList;
                 pstFrontBufDescLdPos = CAM_OS_LIST_NEXT_ENTRY(pstFrontBufDescLdPos, stFrontBufDescList))
            {
                if (MI_RGN_COMBINE_IS_LOWER(pstFrontBufDescLd->pstChnPortLd, pstFrontBufDescLdPos->pstChnPortLd))
                {
                    break;
                }
            }
            CAM_OS_LIST_DEL(&pstFrontBufDescLd->stFrontBufDescList);
            CAM_OS_LIST_ADD_TAIL(&pstFrontBufDescLd->stFrontBufDescList, &pstFrontBufDescLdPos->stFrontBufDescList);
            pstTargetLhd->u8OsdCnt--;
            pstTmpLhd->u8OsdCnt++;
        }
        pstTargetLhd = pstTmpLhd;
        _MI_RGN_COMBINE_CalculateFrontBufferSize(pstTargetLhd);
        i = 0;
    }
    return MI_SUCCESS;
}

static void _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinInfo(void **ppLeftKey, void *pVal)
{
    MI_RGN_COMBINE_SwBufInfo_t                *pstSwBufInfo       = (MI_RGN_COMBINE_SwBufInfo_t *)ppLeftKey;
    MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd = pVal;

    MI_BUG_ON(1543, !ppLeftKey);
    MI_BUG_ON(1544, !pVal);
    pstSwBufInfo->stSwGwinInfo.stOsdAlphaAttr = pstFrontBufDescLhd->stOsdAlphaAttr;
    pstSwBufInfo->stSwGwinInfo.stPoint        = pstFrontBufDescLhd->stPoint;
    pstSwBufInfo->stSwGwinInfo.bShow          = pstFrontBufDescLhd->bShow;
    pstSwBufInfo->stSwGwinInfo.u8OsdCnt       = pstFrontBufDescLhd->u8OsdCnt;
    pstSwBufInfo->stSwGwinInfo.bUpdate        = FALSE;
    if (pstSwBufInfo->stSwGwinInfo.u8OsdCnt <= 1)
    {
        pstSwBufInfo->pstBufLhd->stBufListOps.fpDestroyUnusedBuf(pstSwBufInfo->pstBufLhd);
    }
}

static void _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinPointer(void **ppLeftKey, void *pVal)
{
    MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd = (MI_RGN_COMBINE_FrontBufDescListHeadData_t *)ppLeftKey;
    MI_RGN_COMBINE_FrontBufDescListData_t     *pstFrontBufDescLd;
    MI_RGN_COMBINE_FrontBufDescListData_t     *pstFrontBufDescLdNext;

    MI_BUG_ON(1564, !ppLeftKey);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFrontBufDescLd, pstFrontBufDescLdNext, &pstFrontBufDescLhd->stFrontBufDescList,
                                    stFrontBufDescList)
    {
        if (!pstFrontBufDescLd->pstChnPortLd && pVal)
        {
            pstFrontBufDescLd->pstChnPortLd->pstBufLhd->stBufListOps.fpDecHwRef(
                pstFrontBufDescLd->pstChnPortLd->pstBufLhd);
        }
        else if (pstFrontBufDescLd->pstChnPortLd->pstSwBufInfo && !pVal)
        {
            pstFrontBufDescLd->pstChnPortLd->pstBufLhd->stBufListOps.fpIncHwRef(
                pstFrontBufDescLd->pstChnPortLd->pstBufLhd);
        }
        pstFrontBufDescLd->pstChnPortLd->pstSwBufInfo = pVal;
    }
}

static void _MI_RGN_COMBINE_ValHolderDoDiscardCanvasListHead(void *pVal)
{
    MI_RGN_COMBINE_SwBufInfo_t *pstSwBufInfo = pVal;

    MI_BUG_ON(1583, !pVal);
    pstSwBufInfo->pstBufLhd->stBufListOps.fpDiscardUserBuf(pstSwBufInfo->pstBufLhd);
}

static void _MI_RGN_COMBINE_ClearFrontBufferDescs(MI_RGN_COMBINE_FrontBufDescListHeadData_t *astFrontBufDescLhd, MI_U32 u32Size)
{
    MI_RGN_COMBINE_FrontBufDescListData_t *pstFrontBufDescLd;
    MI_RGN_COMBINE_FrontBufDescListData_t *pstFrontBufDescLdNext;
    MI_RGN_COMBINE_Overlay_t              *pstOverlay;
    MI_RGN_COMBINE_Overlay_t              *pstOverlayNext;
    MI_U32                                 i;

    for (i = 0; i < u32Size; i++)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstFrontBufDescLd, pstFrontBufDescLdNext,
                                        &astFrontBufDescLhd[i].stFrontBufDescList, stFrontBufDescList)
        {
            astFrontBufDescLhd[i].u8OsdCnt--;
            CAM_OS_LIST_DEL(&pstFrontBufDescLd->stFrontBufDescList);
            mi_rgn_MemFreeCnt((MI_U32)pstFrontBufDescLd, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstFrontBufDescLd);
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOverlay, pstOverlayNext, &astFrontBufDescLhd[i].stBlendingList,
                                        stBlendingList)
        {
            astFrontBufDescLhd[i].u8BlendCnt--;
            CAM_OS_LIST_DEL(&pstOverlay->stBlendingList);
            mi_rgn_MemFreeCnt((MI_U32)pstOverlay, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstOverlay);
        }
    }
}

static MI_BOOL _MI_RGN_COMBINE_AdjustEnqueueBuf(MI_RGN_COMBINE_SwBufInfo_t *pstSwBufInfo, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhdNew)
{
    MI_RGN_COMBINE_FrontBufDescListData_t *pstFrontBufDescLd;

    if (pstSwBufInfo->stSwGwinInfo.u8OsdCnt != pstFrontBufDescLhdNew->u8OsdCnt)
    {
        DBG_INFO(1624, "OSD cnt [ %d ] -> [ %d ] | Need enqueue draw work\n", pstSwBufInfo->stSwGwinInfo.u8OsdCnt,
                 pstFrontBufDescLhdNew->u8OsdCnt);
        return TRUE;
    }
    if (pstSwBufInfo->stSwGwinInfo.bUpdate)
    {
        DBG_INFO(1630, "SwGwin Update == TRUE | Need enqueue draw work\n");
        return TRUE;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstFrontBufDescLd, &pstFrontBufDescLhdNew->stFrontBufDescList, stFrontBufDescList)
    {
        if (pstFrontBufDescLd->pstChnPortLd->pstSwBufInfo != pstSwBufInfo)
        {
            DBG_INFO(1637, "SwGwin member change | Need enqueue draw work\n");
            return TRUE;
        }
    }
    DBG_INFO(1641, "Nothing to do!!\n");
    return FALSE;
}

static MI_S32 _MI_RGN_COMBINE_DoOsdCombineAlgorithm(MI_U32 u32FreeGwinCnt, struct CamOsListHead_t *pstListHead, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLd;
    MI_RGN_COMBINE_ChnPortListData_t *pstNearest = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pstFarest  = NULL;
    MI_U32                            u32Distance;
    MI_U32                            u32MinDistance                                 = 0xFFFFFFFF;
    MI_U32                            u32MaxDistance                                 = 0;
    MI_RGN_COMBINE_ChnPortListData_t *apstFmtChnPortLd[E_MI_RGN_PIXEL_FORMAT_MAX] = {NULL};

    MI_BUG_ON(1654, !pstListHead);
    MI_BUG_ON(1655, !pstFrontBufDescLhd);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortLd, pstListHead, stChnPortList)
    {
        u32Distance = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32X
                          * pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32X
                      + pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32Y
                            * pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.u32Y;
        if (u32Distance < u32MinDistance)
        {
            u32MinDistance = u32Distance;
            pstNearest     = pstChnPortLd;
        }
        if (u32Distance > u32MaxDistance)
        {
            u32MaxDistance = u32Distance;
            pstFarest      = pstChnPortLd;
        }
    }
    if (pstNearest)
    {
        apstFmtChnPortLd[pstNearest->stRgnAttr.stOsdInitParam.ePixelFmt] = pstNearest;
    }
    if (pstFarest)
    {
        apstFmtChnPortLd[pstFarest->stRgnAttr.stOsdInitParam.ePixelFmt] = pstFarest;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortLd, pstListHead, stChnPortList)
    {
        if (!apstFmtChnPortLd[pstChnPortLd->stRgnAttr.stOsdInitParam.ePixelFmt]
            && _MI_RGN_COMBINE_CalFrontBuf(u32FreeGwinCnt, pstChnPortLd, pstFrontBufDescLhd) == MI_SUCCESS)
        {
            apstFmtChnPortLd[pstChnPortLd->stRgnAttr.stOsdInitParam.ePixelFmt] = pstChnPortLd;
        }
    }
    if (pstNearest == pstFarest)
    {
        if (pstNearest)
        {
            _MI_RGN_COMBINE_CalFrontBuf(u32FreeGwinCnt, pstNearest, pstFrontBufDescLhd);
        }
    }
    else
    {
        if (pstNearest)
        {
            _MI_RGN_COMBINE_CalFrontBuf(u32FreeGwinCnt, pstNearest, pstFrontBufDescLhd);
        }
        if (pstFarest)
        {
            _MI_RGN_COMBINE_CalFrontBuf(u32FreeGwinCnt, pstFarest, pstFrontBufDescLhd);
        }
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortLd, pstListHead, stChnPortList)
    {
        if (pstChnPortLd != pstNearest && pstChnPortLd != pstFarest
            && apstFmtChnPortLd[pstChnPortLd->stRgnAttr.stOsdInitParam.ePixelFmt] != pstChnPortLd)
        {
            _MI_RGN_COMBINE_CalFrontBuf(u32FreeGwinCnt, pstChnPortLd, pstFrontBufDescLhd);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_DoOsdCombineWork(MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo, MI_U32 u32FreeGwinCnt, MI_RGN_ChnPort_t *pstChnPort, CamOsMutex_t *pstChnPortMutex, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd)
{
    MI_S32                        s32Ret;
    MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork = NULL;
    MI_U8                         szBufName[32]  = {0};
    struct CamOsListHead_t        stHolderList;
    MI_RGN_COMBINE_ValueHolder_t *pstValueHolder;
    MI_RGN_COMBINE_ValueHolder_t *pstValueHolderNext;
    MI_U8                         i;

    DBG_INFO(1739,
             "############################START Mod %d Dev %d Chn %d %s Port %d############################\n",
             pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->bInputPort ? "In" : "Out",
             pstChnPort->s32PortId);
    _MI_RGN_COMBINE_CreateDrawWork(&pstBufDrawWork);
    CAM_OS_INIT_LIST_HEAD(&stHolderList);
    for (i = 0; i < u32FreeGwinCnt; i++)
    {
        if (CAM_OS_LIST_EMPTY(&pstFrontBufDescLhd[i].stFrontBufDescList) || pstFrontBufDescLhd[i].u8OsdCnt == 1)
        {
            MI_RGN_COMBINE_ADD_VALUE_HOLDER(1750, &pstChnPortSwBufInfo->pastSwBufInfo[i], &pstFrontBufDescLhd[i],
                                            _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinInfo, NULL, &stHolderList);
            MI_RGN_COMBINE_ADD_VALUE_HOLDER(1752, &pstFrontBufDescLhd[i], NULL,
                                            _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinPointer, NULL, &stHolderList);
        }
        else if (pstFrontBufDescLhd[i].u8OsdCnt > 1)
        {
            mi_rgn_BufListData_t     *pstBufLd    = NULL;
            mi_rgn_BufInitParam_t     stInitParam = {0};
            mi_rgn_BufListHeadData_t *pstBufLhd   = pstChnPortSwBufInfo->pastSwBufInfo[i].pstBufLhd;

            if (!_MI_RGN_COMBINE_AdjustEnqueueBuf(&pstChnPortSwBufInfo->pastSwBufInfo[i], &pstFrontBufDescLhd[i]))
            {
                MI_RGN_COMBINE_ADD_VALUE_HOLDER(1764, &pstChnPortSwBufInfo->pastSwBufInfo[i], &pstFrontBufDescLhd[i],
                                                _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinInfo, NULL, &stHolderList);
                continue;
            }
            CamOsSprintf((char *)szBufName, "fb%02d%02d%02d%02d%d_%d", pstChnPort->eModId, pstChnPort->s32DevId,
                         pstChnPort->s32ChnId, pstChnPort->s32PortId, pstChnPort->bInputPort, i);
            MI_RGN_HAL_CalOsdBufInitPara(&stInitParam, pstFrontBufDescLhd[i].stOsdInitParam.ePixelFmt,
                                         &pstFrontBufDescLhd[i].stOsdInitParam.stSize);
            s32Ret = pstBufLhd->stBufListOps.fpGetBuf(pstBufLhd, &stInitParam, szBufName, &pstBufLd);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1775, "_MI_RGN_DRV_GetCanvas failed.\n");
                CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstValueHolder, pstValueHolderNext, &stHolderList, stHolderList)
                {
                    if (pstValueHolder->fpValueDiscard)
                    {
                        pstValueHolder->fpValueDiscard(pstValueHolder->pRightVal);
                    }
                    CAM_OS_LIST_DEL(&pstValueHolder->stHolderList);
                    mi_rgn_MemFreeCnt((MI_U32)pstValueHolder, E_MI_RGN_BUF_TYPE_MAX);
                    CamOsMemRelease(pstValueHolder);
                }
                _MI_RGN_COMBINE_DiscardDrawWork(pstBufDrawWork);
                _MI_RGN_COMBINE_ClearFrontBufferDescs(pstFrontBufDescLhd, u32FreeGwinCnt);
                return MI_ERR_RGN_NOBUF;
            }
            _MI_RGN_COMBINE_EnqueueBufOpts(pstBufLd, &pstFrontBufDescLhd[i], pstBufDrawWork);
            MI_RGN_COMBINE_ADD_VALUE_HOLDER(1780, &pstChnPortSwBufInfo->pastSwBufInfo[i], &pstFrontBufDescLhd[i],
                                            _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinInfo, NULL, &stHolderList);
            MI_RGN_COMBINE_ADD_VALUE_HOLDER(1782, &pstFrontBufDescLhd[i], &pstChnPortSwBufInfo->pastSwBufInfo[i],
                                            _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinPointer,
                                            _MI_RGN_COMBINE_ValHolderDoDiscardCanvasListHead, &stHolderList);
        }
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstValueHolder, pstValueHolderNext, &stHolderList, stHolderList)
    {
        if (pstValueHolder->fpValueEqual)
        {
            pstValueHolder->fpValueEqual(pstValueHolder->ppLeftKey, pstValueHolder->pRightVal);
        }
        else
        {
            *pstValueHolder->ppLeftKey = pstValueHolder->pRightVal;
        }
        CAM_OS_LIST_DEL(&pstValueHolder->stHolderList);
        mi_rgn_MemFreeCnt((MI_U32)pstValueHolder, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstValueHolder);
    }
    _MI_RGN_COMBINE_EnqueueDrawWork(pstBufDrawWork, pstChnPortSwBufInfo, pstChnPortMutex);
    MI_RGN_STATE_CHECKOUT(1790, pstChnPortSwBufInfo->eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_DRAW_WORK);
    _MI_RGN_COMBINE_ClearFrontBufferDescs(pstFrontBufDescLhd, u32FreeGwinCnt);
    DBG_INFO(1792, "############################End Mod %d Dev %d Chn %d &s Port %d############################\n",
             pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->bInputPort ? "In" : "Out",
             pstChnPort->s32PortId);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_RebuildFrontBuf(MI_RGN_COMBINE_InitData_t *pstInitData, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo)
{
    MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd;
    MI_RGN_COMBINE_ChnPortListData_t          *pstChnPortLd;
    MI_BOOL                                    bBlend;
    MI_U32                                     u32FreeGwinCnt;
    MI_U8                                      i;

    bBlend = MI_RGN_COMBINE_CheckBlend(pstInitData->stFrontBufInitData.bOverlay, pstInitData->pstListHead);
    u32FreeGwinCnt = pstInitData->stFrontBufInitData.u8HwGwinCnt - pstInitData->stFrontBufInitData.u16FbUseCnt;
    if (!bBlend
        && pstInitData->stFrontBufInitData.u16FbUseCnt + pstInitData->stFrontBufInitData.u32OsdCnt
               <= pstInitData->stFrontBufInitData.u8HwGwinCnt)
    {
        for (i = 0; i < pstInitData->stFrontBufInitData.u8HwGwinCnt; i++)
        {
            pstChnPortSwBufInfo->pastSwBufInfo[i].pstBufLhd->stBufListOps.fpDestroyUnusedBuf(
                pstChnPortSwBufInfo->pastSwBufInfo[i].pstBufLhd);
            CamOsMemset(&pstChnPortSwBufInfo->pastSwBufInfo[i].stSwGwinInfo.stOsdAlphaAttr, 0,
                        sizeof(MI_RGN_OsdAlphaAttr_t));
            CamOsMemset(&pstChnPortSwBufInfo->pastSwBufInfo[i].stSwGwinInfo.stPoint, 0, sizeof(MI_RGN_Point_t));
            pstChnPortSwBufInfo->pastSwBufInfo[i].stSwGwinInfo.bShow    = FALSE;
            pstChnPortSwBufInfo->pastSwBufInfo[i].stSwGwinInfo.u8OsdCnt = 0;
            pstChnPortSwBufInfo->pastSwBufInfo[i].stSwGwinInfo.bUpdate  = FALSE;
        }
        MI_RGN_STATE_CHECKOUT(1833, pstChnPortSwBufInfo->eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_HW_MODE);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortLd, pstInitData->pstListHead, stChnPortList)
        {
            if (pstChnPortLd->pstSwBufInfo)
            {
                pstChnPortLd->pstBufLhd->stBufListOps.fpIncHwRef(pstChnPortLd->pstBufLhd);
                pstChnPortLd->pstSwBufInfo = NULL;
            }
        }
        return MI_SUCCESS;
    }
    pstFrontBufDescLhd = CamOsMemAlloc(u32FreeGwinCnt * sizeof(MI_RGN_COMBINE_FrontBufDescListHeadData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstFrontBufDescLhd, u32FreeGwinCnt * sizeof(MI_RGN_COMBINE_FrontBufDescListHeadData_t),
                       E_MI_RGN_BUF_TYPE_MAX, 1844);
    MI_BUG_ON(1845, !pstFrontBufDescLhd);
    CamOsMemset(pstFrontBufDescLhd, 0, u32FreeGwinCnt * sizeof(MI_RGN_COMBINE_FrontBufDescListHeadData_t));
    for (i = 0; i < u32FreeGwinCnt; i++)
    {
        CAM_OS_INIT_LIST_HEAD(&pstFrontBufDescLhd[i].stFrontBufDescList);
        CAM_OS_INIT_LIST_HEAD(&pstFrontBufDescLhd[i].stBlendingList);
    }
    _MI_RGN_COMBINE_DoOsdCombineAlgorithm(
        pstInitData->stFrontBufInitData.u8HwGwinCnt - pstInitData->stFrontBufInitData.u16FbUseCnt,
        pstInitData->pstListHead, pstFrontBufDescLhd);
    _MI_RGN_COMBINE_DoOsdCombineWork(
        pstChnPortSwBufInfo,
        pstInitData->stFrontBufInitData.u8HwGwinCnt - pstInitData->stFrontBufInitData.u16FbUseCnt,
        &pstInitData->stChnPort, pstInitData->pstChnPortMutex, pstFrontBufDescLhd);
    mi_rgn_MemFreeCnt((MI_U32)pstFrontBufDescLhd, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstFrontBufDescLhd);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_Start(MI_RGN_COMBINE_InitData_t *pstInitData, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo)
{
    switch (pstInitData->eType)
    {
        case E_MI_RGN_COMBINE_TYPE_FRONT_BUF:
            return _MI_RGN_COMBINE_RebuildFrontBuf(pstInitData, pstChnPortSwBufInfo);
        default:
            MI_SYS_Proc_BugOn(1902);
            break;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_QueueWork(void)
{
    CamOsRwsemDownRead(&gp_stBufWorkQSem);
    if (!CAM_OS_LIST_EMPTY(&g_stBufWorkQ))
    {
        CamOsConditionWakeUpAll(&g_stBufWorkQCond);
    }
    CamOsRwsemUpRead(&gp_stBufWorkQSem);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_FlushWork(MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo)
{
    MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork;
    MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWorkNext;
    struct CamOsListHead_t        stDoWorkList;
    struct CamOsListHead_t        stKeepWorkList;

    CamOsTsemDown(&gp_stBufDoWorkSem);
    CamOsRwsemDownWrite(&gp_stBufWorkQSem);
    CAM_OS_INIT_LIST_HEAD(&stDoWorkList);
    CAM_OS_INIT_LIST_HEAD(&stKeepWorkList);
    MI_RGN_COMBINE_MOVE_LIST(&g_stBufWorkQ, &stDoWorkList);
    CAM_OS_INIT_LIST_HEAD(&g_stBufWorkQ);
    CamOsRwsemUpWrite(&gp_stBufWorkQSem);
    do
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufDrawWork, pstBufDrawWorkNext, &stDoWorkList, stBufDrawWorkList)
        {
            CAM_OS_LIST_DEL(&pstBufDrawWork->stBufDrawWorkList);
            if (_MI_RGN_COMBINE_DoDrawWork(pstChnPortSwBufInfo, &pstBufDrawWork->stDrawWorkData) != MI_SUCCESS)
            {
                DBG_INFO(1945, "pstBufDrawWork:%x  i:0  pstBufLhd:%x\n", pstBufDrawWork,
                         pstBufDrawWork->stDrawWorkData.pstChnPortSwBufInfo->pastSwBufInfo[0].pstBufLhd);
                CAM_OS_LIST_ADD_TAIL(&pstBufDrawWork->stBufDrawWorkList, &stKeepWorkList);
            }
            else
            {
                mi_rgn_MemFreeCnt((MI_U32)pstBufDrawWork, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pstBufDrawWork);
            }
        }
        CamOsRwsemDownWrite(&gp_stBufWorkQSem);
        CAM_OS_INIT_LIST_HEAD(&stDoWorkList);
        MI_RGN_COMBINE_MOVE_LIST(&g_stBufWorkQ, &stDoWorkList);
        CAM_OS_INIT_LIST_HEAD(&g_stBufWorkQ);
        CamOsRwsemUpWrite(&gp_stBufWorkQSem);
    } while (!CAM_OS_LIST_EMPTY(&stDoWorkList));
    CamOsRwsemDownWrite(&gp_stBufWorkQSem);
    MI_RGN_COMBINE_MOVE_LIST(&g_stBufWorkQ, &stDoWorkList);
    CAM_OS_INIT_LIST_HEAD(&g_stBufWorkQ);
    MI_RGN_COMBINE_MOVE_LIST(&stKeepWorkList, &g_stBufWorkQ);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstBufDrawWork, pstBufDrawWorkNext, &stDoWorkList, stBufDrawWorkList)
    {
        CAM_OS_LIST_DEL(&pstBufDrawWork->stBufDrawWorkList);
        CAM_OS_LIST_ADD_TAIL(&pstBufDrawWork->stBufDrawWorkList, &g_stBufWorkQ);
    }
    CamOsRwsemUpWrite(&gp_stBufWorkQSem);
    CamOsTsemUp(&gp_stBufDoWorkSem);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_Init(void)
{
    CamOsThreadAttrb_t stAttr = {0};

    CamOsTsemInit(&gp_stBufDoWorkSem, 1);
    CamOsMemset(&stAttr, 0, sizeof(stAttr));
    stAttr.nPriority  = 98;
    stAttr.nStackSize = 3072;
    stAttr.szName     = "RGN BUF WQ";
    CamOsThreadCreate(&gp_stBufOptWorkThread, &stAttr, _MI_RGN_COMBINE_BufWorkThread, NULL);
    if (!gp_stBufOptWorkThread)
    {
        DBG_EXIT_ERR(1999, "create_singlethread_workqueue error.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_Deinit(void)
{
    CamOsThreadStop(gp_stBufOptWorkThread);
    CamOsTsemDeinit(&gp_stBufDoWorkSem);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_SetEnv(void)
{
    CamOsRwsemInit(&gp_stBufWorkQSem);
    CamOsConditionInit(&g_stBufWorkQCond);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_Rmmod(void)
{
    CamOsConditionDeinit(&g_stBufWorkQCond);
    CamOsRwsemDeinit(&gp_stBufWorkQSem);
    return MI_SUCCESS;
}
