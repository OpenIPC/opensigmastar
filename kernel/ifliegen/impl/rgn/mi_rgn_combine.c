#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_state.h"
#include "mi_rgn_sys.h"
#include "rgn_macros.h"

#define MI_RGN_COMBINE_IS_OVERLAP(pos1, size1, pos2, size2) \
    ((pos2) <= (size1) - 1 + (pos1) && (pos1) <= (size2) - 1 + (pos2))

#define MI_RGN_COMBINE_IS_LOWER(ld1, ld2)                                             \
    ((ld1)->stAttachedChnPortPara.u32Layer < (ld2)->stAttachedChnPortPara.u32Layer    \
     || ((ld1)->stAttachedChnPortPara.u32Layer == (ld2)->stAttachedChnPortPara.u32Layer \
         && (ld1)->u8Id < (ld2)->u8Id))

#define MI_RGN_COMBINE_DISTANCE(a, b) ((a) > (b) ? (a) - (b) : (b) - (a))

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

struct MI_RGN_COMBINE_OverlayMsg_s
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLdTop;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLdBtm;
    MI_RGN_Rect_t stRect;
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
static CamOsMutex_t gp_stBufDoWorkSem;
static CamOsCondition_t gp_stBufWorkQCond;
static CamOsThread gp_stBufOptWorkThread;

#define MI_RGN_COMBINE_ADD_VALUE_HOLDER(line, left, right, equal, discard, head)                                    \
    do                                                                                                              \
    {                                                                                                               \
        MI_RGN_COMBINE_ValueHolder_t *pstHolder = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_ValueHolder_t));              \
        mi_rgn_MemAllocCnt((MI_U32)pstHolder, sizeof(MI_RGN_COMBINE_ValueHolder_t), E_MI_RGN_BUF_TYPE_MAX, line);   \
        MI_BUG_ON(line, !pstHolder);                                                                                \
        pstHolder->ppLeftKey = (void **)(left);                                                                \
        pstHolder->pRightVal = (void *)(right);                                                                \
        pstHolder->fpValueEqual = equal;                                                                          \
        pstHolder->fpValueDiscard = discard;                                                                        \
        CAM_OS_LIST_ADD_TAIL(&pstHolder->stHolderList, head);                                                       \
    } while (0)

MI_BOOL MI_RGN_COMBINE_CheckBlend(MI_BOOL bOverlay, struct CamOsListHead_t *pstListHead)
{
    return FALSE;
}

static MI_S32 _MI_RGN_COMBINE_EnqueueBufInitOpt(mi_rgn_BufInfo_t *pstBufInfo, MI_U32 u32InitVal, struct CamOsListHead_t *pstBufOptListHead, MI_RGN_DEBUG_WinInfo_t *pstDebugInfo)
{
    MI_RGN_COMBINE_BufOptData_t *pstBufOptData = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_BufOptData_t));

    mi_rgn_MemAllocCnt((MI_U32)pstBufOptData, sizeof(MI_RGN_COMBINE_BufOptData_t), E_MI_RGN_BUF_TYPE_MAX, 746);
    MI_BUG_ON(747, !pstBufOptData);
    pstBufOptData->eOptType = E_MI_RGN_COMBINE_BUF_OPTTYPE_INIT;
    CamOsMemcpy(&pstBufOptData->stInitOpt.stBufInfo, pstBufInfo, sizeof(mi_rgn_BufInfo_t));
    pstBufOptData->stInitOpt.u32InitVal = u32InitVal;
    CAM_OS_LIST_ADD_TAIL(&pstBufOptData->stBufOptList, pstBufOptListHead);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_EnqueueBufBlitOpt(mi_rgn_BufInfo_t *pstBufInfoTo, mi_rgn_BufInfo_t *pstBufInfoFrom, MI_RGN_Point_t *pstPoint, struct CamOsListHead_t *pstBufOptListHead, MI_RGN_DEBUG_WinInfo_t *pstDebugInfo)
{
    MI_RGN_COMBINE_BufOptData_t *pstBufOptData = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_BufOptData_t));

    mi_rgn_MemAllocCnt((MI_U32)pstBufOptData, sizeof(MI_RGN_COMBINE_BufOptData_t), E_MI_RGN_BUF_TYPE_MAX, 771);
    MI_BUG_ON(772, !pstBufOptData);
    pstBufOptData->eOptType = E_MI_RGN_COMBINE_BUF_OPTTYPE_BLIT;
    CamOsMemcpy(&pstBufOptData->stBlitOpt.stBufInfoTo, pstBufInfoTo, sizeof(mi_rgn_BufInfo_t));
    CamOsMemcpy(&pstBufOptData->stBlitOpt.stBufInfoFrom, pstBufInfoFrom, sizeof(mi_rgn_BufInfo_t));
    CamOsMemcpy(&pstBufOptData->stBlitOpt.stPoint, pstPoint, sizeof(MI_RGN_Point_t));
    DBG_INFO(778, "Blit\n");
    CAM_OS_LIST_ADD_TAIL(&pstBufOptData->stBufOptList, pstBufOptListHead);
    return MI_SUCCESS;
}

static void _MI_RGN_COMBINE_EnqueueBufOpts(mi_rgn_BufListData_t *pstBufLd, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd, MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork)
{
    MI_RGN_Point_t stPos = {0, 0};
    mi_rgn_BufInfo_t stBufInfo;
    MI_RGN_COMBINE_FrontBufDescListData_t *pstFrontBufDescLd;

    if (!CAM_OS_LIST_EMPTY(&pstBufLd->stBufList))
    {
        _MI_RGN_COMBINE_EnqueueBufInitOpt(&pstBufLd->stBufInfo, g_u32ColorKeyMask,
                                          &pstBufDrawWork->stDrawWorkData.stBufOptList, pstBufDrawWork->stDrawWorkData.pstChnPortSwBufInfo->pstDebugInfo);
    }
    if (CAM_OS_LIST_EMPTY(&pstFrontBufDescLhd->stBlendingList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstFrontBufDescLd, &pstFrontBufDescLhd->stFrontBufDescList, stFrontBufDescList)
        {
            if (pstFrontBufDescLd->pstChnPortLd->pstBufLhd->pstBufListOps->fpPreviewBuf(
                    pstFrontBufDescLd->pstChnPortLd->pstBufLhd, &stBufInfo)
                == MI_SUCCESS)
            {
                stPos.s32X = pstFrontBufDescLd->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.s32X
                               - pstFrontBufDescLhd->stPoint.s32X;
                stPos.s32Y = pstFrontBufDescLd->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.s32Y
                               - pstFrontBufDescLhd->stPoint.s32Y;
                _MI_RGN_COMBINE_EnqueueBufBlitOpt(&pstBufLd->stBufInfo, &stBufInfo, &stPos,
                                                  &pstBufDrawWork->stDrawWorkData.stBufOptList, pstBufDrawWork->stDrawWorkData.pstChnPortSwBufInfo->pstDebugInfo);
            }
        }
    }
}

static MI_S32 _MI_RGN_COMBINE_DiscardDrawWork(MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork)
{
    MI_RGN_COMBINE_BufOptData_t *pos;
    MI_RGN_COMBINE_BufOptData_t *posN;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstBufDrawWork->stDrawWorkData.stBufOptList,
                                    stBufOptList)
    {
        CAM_OS_LIST_DEL(&pos->stBufOptList);
        mi_rgn_MemFreeCnt((MI_U32)pos, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pos);
    }
    mi_rgn_MemFreeCnt((MI_U32)pstBufDrawWork, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstBufDrawWork);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_CreateDrawWork(MI_RGN_COMBINE_BufDrawWork_t **ppstBufDrawWork, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo)
{
    MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_BufDrawWork_t));

    mi_rgn_MemAllocCnt((MI_U32)pstBufDrawWork, sizeof(MI_RGN_COMBINE_BufDrawWork_t), E_MI_RGN_BUF_TYPE_MAX, 948);
    MI_BUG_ON(949, !pstBufDrawWork);
    CamOsMemset(pstBufDrawWork, 0, sizeof(MI_RGN_COMBINE_BufDrawWork_t));
    pstBufDrawWork->stDrawWorkData.pstChnPortSwBufInfo = pstChnPortSwBufInfo;
    CAM_OS_INIT_LIST_HEAD(&pstBufDrawWork->stDrawWorkData.stBufOptList);
    *ppstBufDrawWork = pstBufDrawWork;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_EnqueueDrawWork(MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork, CamOsMutex_t *pstChnPortMutex)
{
    MI_BUG_ON(962, !pstChnPortMutex);
    pstBufDrawWork->stDrawWorkData.pstChnPortMutex = pstChnPortMutex;
    CamOsRwsemDownWrite(&gp_stBufWorkQSem);
    CAM_OS_LIST_ADD_TAIL(&pstBufDrawWork->stBufDrawWorkList, &g_stBufWorkQ);
    CamOsRwsemUpWrite(&gp_stBufWorkQSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_DoDrawWork(MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo, MI_RGN_COMBINE_BufDrawWorkData_t *pstBufDrawWorkData)
{
    MI_RGN_COMBINE_BufOptData_t *pos;
    MI_RGN_COMBINE_BufOptData_t *posN;
    MI_U8 i;

    if (pstChnPortSwBufInfo && pstBufDrawWorkData->pstChnPortSwBufInfo != pstChnPortSwBufInfo)
    {
        return MI_ERR_RGN_BUSY;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstBufDrawWorkData->stBufOptList, stBufOptList)
    {
        switch (pos->eOptType)
        {
            case E_MI_RGN_COMBINE_BUF_OPTTYPE_INIT:
                MI_RGN_SYS_InitBuf(&pos->stInitOpt.stBufInfo, pos->stInitOpt.u32InitVal);
                DBG_INFO(993, "Init\n");
                break;
            case E_MI_RGN_COMBINE_BUF_OPTTYPE_BLIT:
                MI_RGN_SYS_BlitBuf(&pos->stBlitOpt.stBufInfoTo, &pos->stBlitOpt.stBufInfoFrom, &pos->stBlitOpt.stPoint);
                DBG_INFO(999, "Blit\n");
                break;
            default:
                MI_SYS_PROC_BugOn(1037);
                break;
        }
        CAM_OS_LIST_DEL(&pos->stBufOptList);
        mi_rgn_MemFreeCnt((MI_U32)pos, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pos);
    }
    CamOsMutexLock(pstBufDrawWorkData->pstChnPortMutex);
    for (i = 0; i < pstBufDrawWorkData->pstChnPortSwBufInfo->u8Num; i++)
    {
        mi_rgn_BufListHeadData_t *pstBufLhd = pstBufDrawWorkData->pstChnPortSwBufInfo->pastSwBufInfo[i].pstBufLhd;

        if (pstBufLhd && !CAM_OS_LIST_EMPTY(&pstBufLhd->stUserBufList))
        {
            mi_rgn_UserBufListData_t *pstUserBufLd = CAM_OS_LIST_FIRST_ENTRY(&pstBufLhd->stUserBufList, mi_rgn_UserBufListData_t, stUserBufList);

            MI_RGN_SYS_UnVmap(&pstUserBufLd->pstBufLd->stBufInfo);
        }
        if (pstBufLhd && pstBufLhd->pstBufListOps && pstBufLhd->pstBufListOps->fpUpdateBuf)
        {
            pstBufLhd->pstBufListOps->fpUpdateBuf(pstBufLhd);
        }
    }
    MI_RGN_STATE_CHECKOUT(1058, pstBufDrawWorkData->pstChnPortSwBufInfo->eState, E_MI_RGN_STATE_REBUILD | E_MI_RGN_STATE_DRAW_WORK, E_MI_RGN_STATE_SW_MODE);
    if (pstBufDrawWorkData->pbFlipCoverBuf)
    {
        *pstBufDrawWorkData->pbFlipCoverBuf = TRUE;
    }
    CamOsMutexUnlock(pstBufDrawWorkData->pstChnPortMutex);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_QueueWork(void);

static void *_MI_RGN_COMBINE_BufWorkThread(void *arg)
{
    do
    {
        CamOsConditionTimedWait(&gp_stBufWorkQCond, !CAM_OS_LIST_EMPTY(&g_stBufWorkQ), 100);
        MI_RGN_COMBINE_FlushWork(NULL);
    } while (CamOsThreadShouldStop() != CAM_OS_OK);
    return NULL;
}

static MI_S32 _MI_RGN_COMBINE_CalculatePosDistance(MI_S32 s32XposLt, MI_S32 s32YposLt, MI_U32 u32Width, MI_U32 u32Height, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd, MI_U32 *pu32Distance)
{
    MI_RGN_COMBINE_FrontBufDescListData_t *pos;
    MI_U32 u32Distance;
    MI_U32 u32DistanceRet = 0xFFFFFFFF;
    MI_U32 u32DisW, u32DisH;

    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstFrontBufDescLhd->stFrontBufDescList, stFrontBufDescList)
    {
        MI_BUG_ON(1342, !pos->pstChnPortLd);
        u32DisW = MI_RGN_COMBINE_DISTANCE(s32XposLt + u32Width / 2, pos->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.s32X + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Width / 2);
        u32DisH = MI_RGN_COMBINE_DISTANCE(s32YposLt + u32Height / 2, pos->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.s32Y + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Height / 2);
        u32Distance = u32DisW * u32DisW + u32DisH * u32DisH;
        u32DistanceRet = MI_RGN_MIN(u32DistanceRet, u32Distance);
    }
    *pu32Distance = u32DistanceRet;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_CalculateFrontBufferSize(MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd, MI_RGN_DEBUG_WinInfo_t *pstDebugInfo)
{
    MI_RGN_COMBINE_FrontBufDescListData_t *pos;
    MI_BOOL bCheck = FALSE;
    MI_U32 u32MaxWidth = 0, u32MaxHeight = 0;
    MI_RGN_Point_t stPos;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_PixelFormat_e eFormat = 0;
    MHAL_RGN_GopPixelFormat_e eMhalPixelFmt;
    MI_BOOL bShow = FALSE;
    MHAL_RGN_TargetType_e eMhalTargetType = E_MHAL_RGN_TARGET_TYPE_MAX;

    if (CAM_OS_LIST_EMPTY(&pstFrontBufDescLhd->stFrontBufDescList))
    {
        return MI_SUCCESS;
    }
    CamOsMemset(&stPos, 0, sizeof(stPos));
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstFrontBufDescLhd->stFrontBufDescList, stFrontBufDescList)
    {
        if (!bCheck)
        {
            eFormat = pos->pstChnPortLd->stRgnAttr.stOsdInitParam.ePixelFmt;
            u32MaxWidth = pos->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.s32X
                      + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Width;
            u32MaxHeight = pos->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.s32Y
                      + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Height;
            stPos = pos->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint;
            stOsdAlphaAttr = pos->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stOsdAlphaAttr;
            bCheck = TRUE;
        }
        else
        {
            if (pos->pstChnPortLd->stRgnAttr.stOsdInitParam.ePixelFmt != eFormat)
            {
                return MI_ERR_RGN_NOT_SUPPORT;
            }
            u32MaxWidth = MI_RGN_MAX(u32MaxWidth, pos->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.s32X
                                       + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Width);
            u32MaxHeight = MI_RGN_MAX(u32MaxHeight, pos->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.s32Y
                                       + pos->pstChnPortLd->stRgnAttr.stOsdInitParam.stSize.u32Height);
            stPos.s32X = MI_RGN_MIN(stPos.s32X,
                                  pos->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.s32X);
            stPos.s32Y = MI_RGN_MIN(stPos.s32Y,
                                  pos->pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint.s32Y);
        }
        bShow |= pos->pstChnPortLd->stAttachedChnPortPara.bShow;
    }
    u32MaxHeight = MI_RGN_MIN(u32MaxHeight, 0x2000);
    u32MaxWidth = MI_RGN_MIN(u32MaxWidth, 0x4000);
    _MI_RGN_HAL_MapPixformatToMhal(&eMhalPixelFmt, eFormat);
    MI_BUG_ON(1420, eMhalPixelFmt == E_MHAL_GOP_PIXEL_FORMAT_MAX);
    pstFrontBufDescLhd->stPoint.s32X =
        stPos.s32X / g_stMhalChipCapOps.fpGetGopXPosAlign()
        * g_stMhalChipCapOps.fpGetGopXPosAlign();
    pstFrontBufDescLhd->stPoint.s32Y = stPos.s32Y;
    pstFrontBufDescLhd->stOsdInitParam.stSize.u32Width =
        (u32MaxWidth - 1 + g_stMhalChipCapOps.fpGetGopHAlign(eMhalTargetType) - pstFrontBufDescLhd->stPoint.s32X
         + (stPos.s32X - pstFrontBufDescLhd->stPoint.s32X))
        / g_stMhalChipCapOps.fpGetGopHAlign(eMhalTargetType) * g_stMhalChipCapOps.fpGetGopHAlign(eMhalTargetType);
    pstFrontBufDescLhd->stOsdInitParam.stSize.u32Height = u32MaxHeight - stPos.s32Y;
    pstFrontBufDescLhd->stOsdInitParam.ePixelFmt = eFormat;
    pstFrontBufDescLhd->stOsdAlphaAttr = stOsdAlphaAttr;
    pstFrontBufDescLhd->bShow = bShow;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_CalFrontBuf(MI_U32 u32FreeGwinCnt, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd, MI_RGN_DEBUG_WinInfo_t *pstDebugInfo)
{
    MI_RGN_COMBINE_FrontBufDescListData_t *posTarget, *posSource, *posN;
    MI_BOOL bXposOverLap, bYposOverLap;
    MI_U8 i;
    MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstSource, *pstCurr = NULL, *pstTarget;
    MI_RGN_COMBINE_FrontBufDescListData_t *pstFrontBufDescLd;
    MI_U32 u32CurDistance = 0;
    MI_U32 u32Distance = 0xFFFFFFFF;

    DBG_ENTER(1454, "");
    if (pstChnPortListData->stAttachedChnPortPara.bShow != TRUE)
    {
        if (pstChnPortListData->pstSwBufInfo)
        {
            pstChnPortListData->pstBufLhd->pstBufListOps->fpIncHwRef(pstChnPortListData->pstBufLhd);
            pstChnPortListData->pstSwBufInfo = NULL;
        }
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    for (i = 0; i < u32FreeGwinCnt; i++)
    {
        if (CAM_OS_LIST_EMPTY(&pstFrontBufDescLhd[i].stFrontBufDescList))
        {
            pstCurr = &pstFrontBufDescLhd[i];
            break;
        }
        if (pstChnPortListData->stRgnAttr.stOsdInitParam.ePixelFmt == pstFrontBufDescLhd[i].stOsdInitParam.ePixelFmt)
        {
            _MI_RGN_COMBINE_CalculatePosDistance(pstChnPortListData->stAttachedChnPortPara.stOsdChnPort.stPoint.s32X,
                                                 pstChnPortListData->stAttachedChnPortPara.stOsdChnPort.stPoint.s32Y,
                                                 pstChnPortListData->stRgnAttr.stOsdInitParam.stSize.u32Width,
                                                 pstChnPortListData->stRgnAttr.stOsdInitParam.stSize.u32Height,
                                                 &pstFrontBufDescLhd[i], &u32CurDistance);
            if (u32CurDistance < u32Distance)
            {
                u32Distance = u32CurDistance;
                pstCurr = &pstFrontBufDescLhd[i];
            }
        }
    }
    if (!pstCurr)
    {
        return MI_ERR_RGN_EXIST;
    }
    pstFrontBufDescLd = CamOsMemAlloc(sizeof(MI_RGN_COMBINE_FrontBufDescListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstFrontBufDescLd, sizeof(MI_RGN_COMBINE_FrontBufDescListData_t), E_MI_RGN_BUF_TYPE_MAX, 1511);
    MI_BUG_ON(1512, !pstFrontBufDescLd);
    CamOsMemset(pstFrontBufDescLd, 0, sizeof(MI_RGN_COMBINE_FrontBufDescListData_t));
    pstFrontBufDescLd->pstChnPortLd = pstChnPortListData;
    CAM_OS_LIST_FOR_EACH_ENTRY(posTarget, &pstCurr->stFrontBufDescList, stFrontBufDescList)
    {
        if (MI_RGN_COMBINE_IS_LOWER(pstFrontBufDescLd->pstChnPortLd, posTarget->pstChnPortLd))
        {
            break;
        }
    }
    CAM_OS_LIST_ADD_TAIL(&pstFrontBufDescLd->stFrontBufDescList, &posTarget->stFrontBufDescList);
    pstCurr->u8OsdCnt++;
    _MI_RGN_COMBINE_CalculateFrontBufferSize(pstCurr, pstDebugInfo);
    i = 0;
    while (i < u32FreeGwinCnt)
    {
        if (pstCurr == &pstFrontBufDescLhd[i] || CAM_OS_LIST_EMPTY(&pstFrontBufDescLhd[i].stFrontBufDescList))
        {
            i++;
            continue;
        }
        bXposOverLap = MI_RGN_COMBINE_IS_OVERLAP(pstCurr->stPoint.s32X, pstCurr->stOsdInitParam.stSize.u32Width,
                                                 pstFrontBufDescLhd[i].stPoint.s32X, pstFrontBufDescLhd[i].stOsdInitParam.stSize.u32Width);
        bYposOverLap = MI_RGN_COMBINE_IS_OVERLAP(pstCurr->stPoint.s32Y, pstCurr->stOsdInitParam.stSize.u32Height,
                                                 pstFrontBufDescLhd[i].stPoint.s32Y, pstFrontBufDescLhd[i].stOsdInitParam.stSize.u32Height);
        if (!bYposOverLap || !bXposOverLap)
        {
            i++;
            continue;
        }
        if (pstCurr > &pstFrontBufDescLhd[i])
        {
            pstTarget = &pstFrontBufDescLhd[i];
            pstSource = pstCurr;
        }
        else
        {
            pstTarget = pstCurr;
            pstSource = &pstFrontBufDescLhd[i];
        }
        if (pstTarget->stOsdInitParam.ePixelFmt != pstSource->stOsdInitParam.ePixelFmt)
        {
            break;
        }
        posTarget = CAM_OS_LIST_FIRST_ENTRY(&pstTarget->stFrontBufDescList, MI_RGN_COMBINE_FrontBufDescListData_t, stFrontBufDescList);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(posSource, posN, &pstSource->stFrontBufDescList, stFrontBufDescList)
        {
            for (; &posTarget->stFrontBufDescList != &pstTarget->stFrontBufDescList; posTarget = CAM_OS_LIST_NEXT_ENTRY(posTarget, stFrontBufDescList))
            {
                if (MI_RGN_COMBINE_IS_LOWER(posSource->pstChnPortLd, posTarget->pstChnPortLd))
                {
                    break;
                }
            }
            CAM_OS_LIST_DEL(&posSource->stFrontBufDescList);
            CAM_OS_LIST_ADD_TAIL(&posSource->stFrontBufDescList, &posTarget->stFrontBufDescList);
            pstSource->u8OsdCnt--;
            pstTarget->u8OsdCnt++;
        }
        pstCurr = pstTarget;
        _MI_RGN_COMBINE_CalculateFrontBufferSize(pstCurr, pstDebugInfo);
        i = 0;
    }
    return MI_SUCCESS;
}

static void _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinInfo(void **ppLeftKey, void *pVal)
{
    MI_RGN_COMBINE_SwBufInfo_t *pstSwBufInfo = (MI_RGN_COMBINE_SwBufInfo_t *)ppLeftKey;
    MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd = pVal;

    MI_BUG_ON(1601, !ppLeftKey);
    MI_BUG_ON(1602, !pVal);
    pstSwBufInfo->stSwGwinInfo.stOsdAlphaAttr = pstFrontBufDescLhd->stOsdAlphaAttr;
    pstSwBufInfo->stSwGwinInfo.stPoint = pstFrontBufDescLhd->stPoint;
    pstSwBufInfo->stSwGwinInfo.bShow = pstFrontBufDescLhd->bShow;
    pstSwBufInfo->stSwGwinInfo.u8OsdCnt = pstFrontBufDescLhd->u8OsdCnt;
    pstSwBufInfo->stSwGwinInfo.bUpdate = FALSE;
    if (pstSwBufInfo->stSwGwinInfo.u8OsdCnt <= 1)
    {
        pstSwBufInfo->pstBufLhd->pstBufListOps->fpDestroyUnusedBuf(pstSwBufInfo->pstBufLhd);
    }
}

static void _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinPointer(void **ppLeftKey, void *pVal)
{
    MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd = (MI_RGN_COMBINE_FrontBufDescListHeadData_t *)ppLeftKey;
    MI_RGN_COMBINE_FrontBufDescListData_t *pos;
    MI_RGN_COMBINE_FrontBufDescListData_t *posN;

    MI_BUG_ON(1622, !ppLeftKey);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &pstFrontBufDescLhd->stFrontBufDescList,
                                    stFrontBufDescList)
    {
        if (!pos->pstChnPortLd->pstSwBufInfo && pVal)
        {
            pos->pstChnPortLd->pstBufLhd->pstBufListOps->fpDecHwRef(
                pos->pstChnPortLd->pstBufLhd);
        }
        else if (pos->pstChnPortLd->pstSwBufInfo && !pVal)
        {
            pos->pstChnPortLd->pstBufLhd->pstBufListOps->fpIncHwRef(
                pos->pstChnPortLd->pstBufLhd);
        }
        pos->pstChnPortLd->pstSwBufInfo = pVal;
    }
}

static void _MI_RGN_COMBINE_ValHolderDoDiscardCanvasListHead(void *pVal)
{
    MI_RGN_COMBINE_SwBufInfo_t *pstSwBufInfo = pVal;

    MI_BUG_ON(1641, !pVal);
    pstSwBufInfo->pstBufLhd->pstBufListOps->fpDiscardUserBuf(pstSwBufInfo->pstBufLhd);
}

static void _MI_RGN_COMBINE_ClearFrontBufferDescs(MI_RGN_COMBINE_FrontBufDescListHeadData_t *astFrontBufDescLhd, MI_U32 u32Size)
{
    MI_RGN_COMBINE_FrontBufDescListData_t *pos;
    MI_RGN_COMBINE_FrontBufDescListData_t *posN;
    MI_RGN_COMBINE_Overlay_t *pOverlayPos;
    MI_RGN_COMBINE_Overlay_t *pOverlayPosN;
    MI_U32 i;

    for (i = 0; i < u32Size; i++)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN,
                                        &astFrontBufDescLhd[i].stFrontBufDescList, stFrontBufDescList)
        {
            astFrontBufDescLhd[i].u8OsdCnt--;
            CAM_OS_LIST_DEL(&pos->stFrontBufDescList);
            mi_rgn_MemFreeCnt((MI_U32)pos, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pos);
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pOverlayPos, pOverlayPosN, &astFrontBufDescLhd[i].stBlendingList,
                                        stBlendingList)
        {
            astFrontBufDescLhd[i].u8BlendCnt--;
            CAM_OS_LIST_DEL(&pOverlayPos->stBlendingList);
            mi_rgn_MemFreeCnt((MI_U32)pOverlayPos, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pOverlayPos);
        }
    }
}

static MI_BOOL _MI_RGN_COMBINE_AdjustEnqueueBuf(MI_RGN_COMBINE_SwBufInfo_t *pstSwBufInfo, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhdNew, MI_RGN_DEBUG_WinInfo_t *pstDebugInfo)
{
    MI_RGN_COMBINE_FrontBufDescListData_t *pos;

    if (pstSwBufInfo->stSwGwinInfo.u8OsdCnt != pstFrontBufDescLhdNew->u8OsdCnt)
    {
        return TRUE;
    }
    if (pstSwBufInfo->stSwGwinInfo.bUpdate)
    {
        return TRUE;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstFrontBufDescLhdNew->stFrontBufDescList, stFrontBufDescList)
    {
        if (pos->pstChnPortLd->pstSwBufInfo != pstSwBufInfo)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static MI_S32 _MI_RGN_COMBINE_DoOsdCombineAlgorithm(MI_U32 u32FreeGwinCnt, struct CamOsListHead_t *pstListHead, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd, MI_RGN_DEBUG_WinInfo_t *pstDebugInfo)
{
    MI_U32 u32ShortDistance = 0xFFFFFFFF, u32LongDistance = 0;
    MI_U32 u32CurDis;
    MI_RGN_COMBINE_ChnPortListData_t *pstChPortListData;
    MI_RGN_COMBINE_ChnPortListData_t *pNear = NULL, *pFar = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pstChPortListSave[7] = {NULL};

    MI_BUG_ON(1717, !pstListHead);
    MI_BUG_ON(1718, !pstFrontBufDescLhd);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, pstListHead, stChnPortList)
    {
        u32CurDis = pstChPortListData->stAttachedChnPortPara.stOsdChnPort.stPoint.s32X
                          * pstChPortListData->stAttachedChnPortPara.stOsdChnPort.stPoint.s32X
                      + pstChPortListData->stAttachedChnPortPara.stOsdChnPort.stPoint.s32Y
                            * pstChPortListData->stAttachedChnPortPara.stOsdChnPort.stPoint.s32Y;
        if (u32CurDis < u32ShortDistance)
        {
            u32ShortDistance = u32CurDis;
            pNear = pstChPortListData;
        }
        if (u32CurDis > u32LongDistance)
        {
            u32LongDistance = u32CurDis;
            pFar = pstChPortListData;
        }
    }
    if (pNear)
    {
        pstChPortListSave[pNear->stRgnAttr.stOsdInitParam.ePixelFmt] = pNear;
    }
    if (pFar)
    {
        pstChPortListSave[pFar->stRgnAttr.stOsdInitParam.ePixelFmt] = pFar;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, pstListHead, stChnPortList)
    {
        if (!pstChPortListSave[pstChPortListData->stRgnAttr.stOsdInitParam.ePixelFmt]
            && _MI_RGN_COMBINE_CalFrontBuf(u32FreeGwinCnt, pstChPortListData, pstFrontBufDescLhd, pstDebugInfo) == MI_SUCCESS)
        {
            pstChPortListSave[pstChPortListData->stRgnAttr.stOsdInitParam.ePixelFmt] = pstChPortListData;
        }
    }
    if (pNear == pFar)
    {
        if (pNear)
        {
            _MI_RGN_COMBINE_CalFrontBuf(u32FreeGwinCnt, pNear, pstFrontBufDescLhd, pstDebugInfo);
        }
    }
    else
    {
        if (pNear)
        {
            _MI_RGN_COMBINE_CalFrontBuf(u32FreeGwinCnt, pNear, pstFrontBufDescLhd, pstDebugInfo);
        }
        if (pFar)
        {
            _MI_RGN_COMBINE_CalFrontBuf(u32FreeGwinCnt, pFar, pstFrontBufDescLhd, pstDebugInfo);
        }
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortListData, pstListHead, stChnPortList)
    {
        if (pstChPortListData != pNear && pstChPortListData != pFar
            && pstChPortListSave[pstChPortListData->stRgnAttr.stOsdInitParam.ePixelFmt] != pstChPortListData)
        {
            _MI_RGN_COMBINE_CalFrontBuf(u32FreeGwinCnt, pstChPortListData, pstFrontBufDescLhd, pstDebugInfo);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_COMBINE_DoOsdCombineWork(MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo, MI_U32 u32FreeGwinCnt, MI_RGN_ChnPort_t *pstChnPort, CamOsMutex_t *pstChnPortMutex, MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhd)
{
    MI_RGN_COMBINE_BufDrawWork_t *pstBufDrawWork = NULL;
    struct CamOsListHead_t stValHolderHead;
    MI_U8 i;
    MI_S32 s32Ret;
    MI_U8 au8BufName[32] = {0};
    MI_RGN_COMBINE_ValueHolder_t *pstPosHolder;
    MI_RGN_COMBINE_ValueHolder_t *pstPosHolderN;

    _MI_RGN_COMBINE_CreateDrawWork(&pstBufDrawWork, pstChnPortSwBufInfo);
    DBG_INFO(1808,
             "############################START Mod %d Dev %d Chn %d %s Port %d############################\n",
             pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->bInputPort ? "In" : "Out",
             pstChnPort->s32PortId);
    CAM_OS_INIT_LIST_HEAD(&stValHolderHead);
    for (i = 0; i < u32FreeGwinCnt; i++)
    {
        if (CAM_OS_LIST_EMPTY(&pstFrontBufDescLhd[i].stFrontBufDescList) || pstFrontBufDescLhd[i].u8OsdCnt == 1)
        {
            MI_RGN_COMBINE_ADD_VALUE_HOLDER(1819, &pstChnPortSwBufInfo->pastSwBufInfo[i], &pstFrontBufDescLhd[i],
                                            _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinInfo, NULL, &stValHolderHead);
            MI_RGN_COMBINE_ADD_VALUE_HOLDER(1821, &pstFrontBufDescLhd[i], NULL,
                                            _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinPointer, NULL, &stValHolderHead);
        }
        else if (pstFrontBufDescLhd[i].u8OsdCnt > 1)
        {
            mi_rgn_BufListData_t *pstBufLd = NULL;
            mi_rgn_BufInitParam_t stInitParam = {0};
            mi_rgn_BufListHeadData_t *pstBufLhd = pstChnPortSwBufInfo->pastSwBufInfo[i].pstBufLhd;

            if (!_MI_RGN_COMBINE_AdjustEnqueueBuf(&pstChnPortSwBufInfo->pastSwBufInfo[i], &pstFrontBufDescLhd[i], pstChnPortSwBufInfo->pstDebugInfo))
            {
                MI_RGN_COMBINE_ADD_VALUE_HOLDER(1834, &pstChnPortSwBufInfo->pastSwBufInfo[i], &pstFrontBufDescLhd[i],
                                                _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinInfo, NULL, &stValHolderHead);
                continue;
            }
            CamOsSprintf((char *)au8BufName, "fb%02d%02d%02d%02d%d_%d", pstChnPort->eModId, pstChnPort->s32DevId,
                         pstChnPort->s32ChnId, pstChnPort->s32PortId, pstChnPort->bInputPort, i);
            MI_RGN_HAL_CalOsdBufInitPara(&stInitParam, pstFrontBufDescLhd[i].stOsdInitParam.ePixelFmt,
                                         &pstFrontBufDescLhd[i].stOsdInitParam.stSize);
            s32Ret = pstBufLhd->pstBufListOps->fpGetBuf(pstBufLhd, &stInitParam, au8BufName, &pstBufLd);
            if (s32Ret != MI_SUCCESS)
            {
                goto ERROR_CODE;
            }
            _MI_RGN_COMBINE_EnqueueBufOpts(pstBufLd, &pstFrontBufDescLhd[i], pstBufDrawWork);
            MI_RGN_COMBINE_ADD_VALUE_HOLDER(1852, &pstChnPortSwBufInfo->pastSwBufInfo[i], &pstFrontBufDescLhd[i],
                                            _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinInfo, NULL, &stValHolderHead);
            MI_RGN_COMBINE_ADD_VALUE_HOLDER(1854, &pstFrontBufDescLhd[i], &pstChnPortSwBufInfo->pastSwBufInfo[i],
                                            _MI_RGN_COMBINE_ValHolderDoUpdateSwGwinPointer,
                                            _MI_RGN_COMBINE_ValHolderDoDiscardCanvasListHead, &stValHolderHead);
        }
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPosHolder, pstPosHolderN, &stValHolderHead, stHolderList)
    {
        if (pstPosHolder->fpValueEqual)
        {
            pstPosHolder->fpValueEqual(pstPosHolder->ppLeftKey, pstPosHolder->pRightVal);
        }
        else
        {
            *pstPosHolder->ppLeftKey = pstPosHolder->pRightVal;
        }
        CAM_OS_LIST_DEL(&pstPosHolder->stHolderList);
        mi_rgn_MemFreeCnt((MI_U32)pstPosHolder, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstPosHolder);
    }
    _MI_RGN_COMBINE_EnqueueDrawWork(pstBufDrawWork, pstChnPortMutex);
    MI_RGN_STATE_CHECKOUT(1862, pstChnPortSwBufInfo->eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_DRAW_WORK);
    _MI_RGN_COMBINE_ClearFrontBufferDescs(pstFrontBufDescLhd, u32FreeGwinCnt);
    DBG_INFO(1867, "############################End Mod %d Dev %d Chn %d %s Port %d############################\n",
             pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->bInputPort ? "In" : "Out",
             pstChnPort->s32PortId);
    return MI_SUCCESS;
ERROR_CODE:
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPosHolder, pstPosHolderN, &stValHolderHead, stHolderList)
    {
        if (pstPosHolder->fpValueDiscard)
        {
            pstPosHolder->fpValueDiscard(pstPosHolder->pRightVal);
        }
        CAM_OS_LIST_DEL(&pstPosHolder->stHolderList);
        mi_rgn_MemFreeCnt((MI_U32)pstPosHolder, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstPosHolder);
    }
    _MI_RGN_COMBINE_DiscardDrawWork(pstBufDrawWork);
    _MI_RGN_COMBINE_ClearFrontBufferDescs(pstFrontBufDescLhd, u32FreeGwinCnt);
    return s32Ret;
}

static MI_S32 _MI_RGN_COMBINE_RebuildFrontBuf(MI_RGN_COMBINE_InitData_t *pstInitData, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo)
{
    MI_RGN_COMBINE_FrontBufDescListHeadData_t *pstFrontBufDescLhdOut;
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData;
    MI_U8 i;
    MI_U32 u32FreeGwinCnt;
    MI_BOOL bOverlay;

    bOverlay = MI_RGN_COMBINE_CheckBlend(pstInitData->stFrontBufInitData.bOverlay, pstInitData->pstListHead);
    u32FreeGwinCnt = pstInitData->stFrontBufInitData.u8HwGwinCnt - pstInitData->stFrontBufInitData.u8FbUseCnt;
    if (!bOverlay
        && pstInitData->stFrontBufInitData.u8FbUseCnt + pstInitData->stFrontBufInitData.u16OsdCnt
               <= pstInitData->stFrontBufInitData.u8HwGwinCnt)
    {
        for (i = 0; i < pstInitData->stFrontBufInitData.u8HwGwinCnt; i++)
        {
            mi_rgn_BufListHeadData_t *pstBufLhd = pstChnPortSwBufInfo->pastSwBufInfo[i].pstBufLhd;

            pstBufLhd->pstBufListOps->fpDestroyUnusedBuf(pstBufLhd);
            CamOsMemset(&pstChnPortSwBufInfo->pastSwBufInfo[i].stSwGwinInfo.stOsdAlphaAttr, 0,
                        sizeof(MI_RGN_OsdAlphaAttr_t));
            CamOsMemset(&pstChnPortSwBufInfo->pastSwBufInfo[i].stSwGwinInfo.stPoint, 0, sizeof(MI_RGN_Point_t));
            pstChnPortSwBufInfo->pastSwBufInfo[i].stSwGwinInfo.bShow = FALSE;
            pstChnPortSwBufInfo->pastSwBufInfo[i].stSwGwinInfo.u8OsdCnt = 0;
            pstChnPortSwBufInfo->pastSwBufInfo[i].stSwGwinInfo.bUpdate = FALSE;
        }
        MI_RGN_STATE_CHECKOUT(1908, pstChnPortSwBufInfo->eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_HW_MODE);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortListData, pstInitData->pstListHead, stChnPortList)
        {
            if (pstChnPortListData->pstSwBufInfo)
            {
                pstChnPortListData->pstBufLhd->pstBufListOps->fpIncHwRef(pstChnPortListData->pstBufLhd);
                pstChnPortListData->pstSwBufInfo = NULL;
            }
        }
        return MI_SUCCESS;
    }
    pstFrontBufDescLhdOut = CamOsMemAlloc(u32FreeGwinCnt * sizeof(MI_RGN_COMBINE_FrontBufDescListHeadData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstFrontBufDescLhdOut, u32FreeGwinCnt * sizeof(MI_RGN_COMBINE_FrontBufDescListHeadData_t),
                       E_MI_RGN_BUF_TYPE_MAX, 1919);
    MI_BUG_ON(1920, !pstFrontBufDescLhdOut);
    CamOsMemset(pstFrontBufDescLhdOut, 0, u32FreeGwinCnt * sizeof(MI_RGN_COMBINE_FrontBufDescListHeadData_t));
    for (i = 0; i < u32FreeGwinCnt; i++)
    {
        CAM_OS_INIT_LIST_HEAD(&pstFrontBufDescLhdOut[i].stFrontBufDescList);
        CAM_OS_INIT_LIST_HEAD(&pstFrontBufDescLhdOut[i].stBlendingList);
    }
    _MI_RGN_COMBINE_DoOsdCombineAlgorithm(
        pstInitData->stFrontBufInitData.u8HwGwinCnt - pstInitData->stFrontBufInitData.u8FbUseCnt,
        pstInitData->pstListHead, pstFrontBufDescLhdOut, pstChnPortSwBufInfo->pstDebugInfo);
    _MI_RGN_COMBINE_DoOsdCombineWork(
        pstChnPortSwBufInfo,
        pstInitData->stFrontBufInitData.u8HwGwinCnt - pstInitData->stFrontBufInitData.u8FbUseCnt,
        &pstInitData->stChnPort, pstInitData->pstChnPortMutex, pstFrontBufDescLhdOut);
    mi_rgn_MemFreeCnt((MI_U32)pstFrontBufDescLhdOut, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstFrontBufDescLhdOut);
    if (!pstChnPortSwBufInfo->bFlipOsdBuf)
    {
        MI_RGN_COMBINE_QueueWork();
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_Start(MI_RGN_COMBINE_InitData_t *pstInitData, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (pstInitData->eType)
    {
        case E_MI_RGN_COMBINE_TYPE_FRONT_BUF:
            s32Ret = _MI_RGN_COMBINE_RebuildFrontBuf(pstInitData, pstChnPortSwBufInfo);
            break;
        default:
            MI_SYS_PROC_BugOn(1982);
            break;
    }
    return s32Ret;
}

MI_S32 MI_RGN_COMBINE_QueueWork(void)
{
    CamOsRwsemDownRead(&gp_stBufWorkQSem);
    if (!CAM_OS_LIST_EMPTY(&g_stBufWorkQ))
    {
        CamOsConditionWakeUpAll(&gp_stBufWorkQCond);
    }
    CamOsRwsemUpRead(&gp_stBufWorkQSem);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_FlushWork(MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo)
{
    MI_RGN_COMBINE_BufDrawWork_t *pos;
    MI_RGN_COMBINE_BufDrawWork_t *posN;
    struct CamOsListHead_t tmpBufWorkList;
    struct CamOsListHead_t tmpBufWorkListUndo;

    CamOsMutexLock(&gp_stBufDoWorkSem);
    CamOsRwsemDownWrite(&gp_stBufWorkQSem);
    CAM_OS_INIT_LIST_HEAD(&tmpBufWorkList);
    CAM_OS_INIT_LIST_HEAD(&tmpBufWorkListUndo);
    MI_RGN_COMBINE_MOVE_LIST(&g_stBufWorkQ, &tmpBufWorkList);
    CAM_OS_INIT_LIST_HEAD(&g_stBufWorkQ);
    CamOsRwsemUpWrite(&gp_stBufWorkQSem);
    do
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &tmpBufWorkList, stBufDrawWorkList)
        {
            CAM_OS_LIST_DEL(&pos->stBufDrawWorkList);
            if (_MI_RGN_COMBINE_DoDrawWork(pstChnPortSwBufInfo, &pos->stDrawWorkData) != MI_SUCCESS)
            {
                DBG_INFO(2025, "pstBufDrawWork:%x  i:0  pstBufLhd:%x\n", pos,
                         pos->stDrawWorkData.pstChnPortSwBufInfo->pastSwBufInfo[0].pstBufLhd);
                CAM_OS_LIST_ADD_TAIL(&pos->stBufDrawWorkList, &tmpBufWorkListUndo);
            }
            else
            {
                mi_rgn_MemFreeCnt((MI_U32)pos, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pos);
            }
        }
        CamOsRwsemDownWrite(&gp_stBufWorkQSem);
        CAM_OS_INIT_LIST_HEAD(&tmpBufWorkList);
        MI_RGN_COMBINE_MOVE_LIST(&g_stBufWorkQ, &tmpBufWorkList);
        CAM_OS_INIT_LIST_HEAD(&g_stBufWorkQ);
        CamOsRwsemUpWrite(&gp_stBufWorkQSem);
    } while (!CAM_OS_LIST_EMPTY(&tmpBufWorkList));
    CamOsRwsemDownWrite(&gp_stBufWorkQSem);
    MI_RGN_COMBINE_MOVE_LIST(&g_stBufWorkQ, &tmpBufWorkList);
    CAM_OS_INIT_LIST_HEAD(&g_stBufWorkQ);
    MI_RGN_COMBINE_MOVE_LIST(&tmpBufWorkListUndo, &g_stBufWorkQ);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &tmpBufWorkList, stBufDrawWorkList)
    {
        CAM_OS_LIST_DEL(&pos->stBufDrawWorkList);
        CAM_OS_LIST_ADD_TAIL(&pos->stBufDrawWorkList, &g_stBufWorkQ);
    }
    CamOsRwsemUpWrite(&gp_stBufWorkQSem);
    CamOsMutexUnlock(&gp_stBufDoWorkSem);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_Init(void)
{
    CamOsThreadAttrb_t stAttr = {0};

    CamOsMutexInit(&gp_stBufDoWorkSem);
    CamOsMemset(&stAttr, 0, sizeof(stAttr));
    stAttr.nPriority = 98;
    stAttr.nStackSize = 3072;
    stAttr.szName = "RGN BUF WQ";
    gp_stBufOptWorkThread = NULL;
    CamOsThreadCreate(&gp_stBufOptWorkThread, &stAttr, _MI_RGN_COMBINE_BufWorkThread, NULL);
    if (!gp_stBufOptWorkThread)
    {
        DBG_EXIT_ERR(2079, "create thread error.\n");
        CamOsMutexDestroy(&gp_stBufDoWorkSem);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_Deinit(void)
{
    CamOsThreadStop(gp_stBufOptWorkThread);
    CamOsMutexDestroy(&gp_stBufDoWorkSem);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_SetEnv(void)
{
    CamOsRwsemInit(&gp_stBufWorkQSem);
    CamOsConditionInit(&gp_stBufWorkQCond);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMBINE_Rmmod(void)
{
    CamOsConditionDeinit(&gp_stBufWorkQCond);
    CamOsRwsemDeinit(&gp_stBufWorkQSem);
    return MI_SUCCESS;
}
