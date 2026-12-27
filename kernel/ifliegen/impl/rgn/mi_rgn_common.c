#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_debug.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_pass.h"
#include "mi_rgn_state.h"
#include "rgn_macros.h"

struct MI_RGN_COMMON_HashMapHeadListData_s
{
    struct CamOsListHead_t stList;
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead;
};

typedef struct MI_RGN_COMMON_HashMapHeadListData_s MI_RGN_COMMON_HashMapHeadListData_t;

#define MI_RGN_COMMON_MATCH_CHNPORT(chnport, head)                                                 \
    ((chnport)->eModId == (head)->stChnPort.eModId && (chnport)->s32DevId == (head)->stChnPort.s32DevId \
     && (chnport)->s32ChnId == (head)->stChnPort.s32ChnId                                          \
     && ((chnport)->eModId != E_MI_MODULE_ID_SCL                                                   \
         || ((chnport)->s32PortId == (head)->stChnPort.s32PortId                                   \
             && (chnport)->bInputPort == (head)->stChnPort.bInputPort)))

static CamOsRwsem_t gp_stHeadDataSem;
static CAM_OS_DEFINE_HASHTABLE(g_rgnChnHashMap, 8);

static MI_S32 _MI_RGN_COMMON_GetModTypeCapability(MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead)
{
    MHAL_RGN_TargetType_e eMhalTargetType;
    MHAL_RGN_GopPixelFormat_e eMhalPixelFmt;
    MI_U8 i;
    MI_U8 u8MffGroupId;
    MI_U16 u16WinNum;
    mi_rgn_DrvModTypeCapability_t *pstModTypeCap = &pstHashMapHead->stChnPortHeadData.stModCap;

    _MI_RGN_HAL_MapModToMhal(&eMhalTargetType, pstHashMapHead->stChnPort);
    CamOsMemset(pstModTypeCap, 0, sizeof(mi_rgn_DrvModTypeCapability_t));
    if (eMhalTargetType == E_MHAL_RGN_TARGET_TYPE_MAX)
    {
        return MI_SUCCESS;
    }
    if (g_stMhalChipCapOps.fpGetGopGwinCnt)
    {
        pstModTypeCap->u8OsdHwLayerCnt = g_stMhalChipCapOps.fpGetGopGwinCnt(eMhalTargetType);
    }
    if (pstModTypeCap->u8OsdHwLayerCnt)
    {
        pstModTypeCap->bSupportOsd = TRUE;
        pstModTypeCap->bSupportOverlap = TRUE;
        pstModTypeCap->bSupportXPosOverlap = TRUE;
        if (g_stMhalChipCapOps.fpIsSupportGopFmt)
        {
            for (i = 0; i < 7; i++)
            {
                _MI_RGN_HAL_MapPixformatToMhal(&eMhalPixelFmt, i);
                pstModTypeCap->baSupportOsdFmt[i] = g_stMhalChipCapOps.fpIsSupportGopFmt(eMhalTargetType, eMhalPixelFmt);
            }
        }
        pstModTypeCap->u8GopXPosAlign = 1;
        pstModTypeCap->u8GopYPosAlign = 1;
        pstModTypeCap->u8GopWidthAlign = 1;
        pstModTypeCap->u8GopHeightAlign = 1;
        pstModTypeCap->u8GopStrideAlign = 1;
        if (g_stMhalChipCapOps.fpGetGopXPosAlign)
        {
            pstModTypeCap->u8GopXPosAlign = g_stMhalChipCapOps.fpGetGopXPosAlign();
        }
        if (g_stMhalChipCapOps.fpGetGopYPosAlign)
        {
            pstModTypeCap->u8GopYPosAlign = g_stMhalChipCapOps.fpGetGopYPosAlign();
        }
        if (g_stMhalChipCapOps.fpGetGopHAlign)
        {
            pstModTypeCap->u8GopWidthAlign = g_stMhalChipCapOps.fpGetGopHAlign(eMhalTargetType);
        }
        if (g_stMhalChipCapOps.fpGetGopVAlign)
        {
            pstModTypeCap->u8GopHeightAlign = g_stMhalChipCapOps.fpGetGopVAlign(eMhalTargetType);
        }
        if (g_stMhalChipCapOps.fpGetGopPitchAlign)
        {
            pstModTypeCap->u8GopStrideAlign = g_stMhalChipCapOps.fpGetGopPitchAlign();
        }
        if (g_stMhalChipCapOps.fpIsSupportGopColorkey)
        {
            pstModTypeCap->bGopSupportColorKey = g_stMhalChipCapOps.fpIsSupportGopColorkey(eMhalTargetType);
        }
    }
    if (g_stMhalChipCapOps.fpGetMffGroupNum)
    {
        pstModTypeCap->u8MffGroupNum = g_stMhalChipCapOps.fpGetMffGroupNum(eMhalTargetType);
        if (g_stMhalChipCapOps.fpGetMffWinBufferSize)
        {
            pstModTypeCap->u32MffWinBufSize = g_stMhalChipCapOps.fpGetMffWinBufferSize(eMhalTargetType);
        }
        if (g_stMhalChipCapOps.fpGetMffGroupId && g_stMhalChipCapOps.fpGetMffWinCnt)
        {
            for (i = 0; i < E_MHAL_RGN_MFF_TYPE_MAX; i++)
            {
                u8MffGroupId = g_stMhalChipCapOps.fpGetMffGroupId(eMhalTargetType, i);
                pstModTypeCap->au8MffGroupId[i] = u8MffGroupId;
                if (u8MffGroupId < pstModTypeCap->u8MffGroupNum)
                {
                    u16WinNum = g_stMhalChipCapOps.fpGetMffWinCnt(eMhalTargetType, u8MffGroupId);
                    if (u16WinNum)
                    {
                        switch (i)
                        {
                            case E_MHAL_RGN_MFF_TYPE_COVER:
                                pstModTypeCap->u8CoverHwLayerCnt = u16WinNum;
                                pstModTypeCap->bSupportCover = TRUE;
                                if (g_stMhalChipCapOps.fpIsSupportMffMap)
                                {
                                    pstModTypeCap->bSupportCoverPoly = g_stMhalChipCapOps.fpIsSupportMffMap(eMhalTargetType, u8MffGroupId);
                                }
                                if (g_stMhalChipCapOps.fpIsSupportMffRotate && g_stMhalChipCapOps.fpIsSupportMffRotate(eMhalTargetType, u8MffGroupId))
                                {
                                    pstModTypeCap->bSupportSolidLine = TRUE;
                                    pstModTypeCap->u8SolidLineHwLayerCnt = pstModTypeCap->u8CoverHwLayerCnt;
                                }
                                break;
                            case E_MHAL_RGN_MFF_TYPE_FRAME:
                                pstModTypeCap->u8FrameHwLayerCnt = u16WinNum;
                                pstModTypeCap->bSupportFrame = TRUE;
                                if (g_stMhalChipCapOps.fpIsSupportMffRotate && g_stMhalChipCapOps.fpIsSupportMffRotate(eMhalTargetType, u8MffGroupId))
                                {
                                    pstModTypeCap->bSupportHollowLine = TRUE;
                                    pstModTypeCap->u8HollowLineHwLayerCnt = pstModTypeCap->u8FrameHwLayerCnt;
                                }
                                if (g_stMhalChipCapOps.fpGetMffFrameMaxBorderSize)
                                {
                                    pstModTypeCap->u16FrameBorderMax = g_stMhalChipCapOps.fpGetMffFrameMaxBorderSize(eMhalTargetType);
                                }
                                break;
                            default:
                                break;
                        }
                    }
                }
            }
        }
    }
    return MI_SUCCESS;
}

static void _MI_RGN_COMMON_DestroyChnPortListHead(MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;

    if (pstChnPortListHead->pstOsdInfo && pstChnPortListHead->pstOsdInfo->pstOps)
    {
        pstChnPortListHead->pstOsdInfo->pstOps->fpDestroy(pstChnPortListHead);
    }
    if (pstChnPortListHead->pstMffInfo && pstChnPortListHead->pstMffInfo->pstOps)
    {
        pstChnPortListHead->pstMffInfo->pstOps->fpDestroy(pstChnPortListHead);
    }
    if (pstChnPortListHead->pstColorInvertInfo && pstChnPortListHead->pstColorInvertInfo->pstOps)
    {
        pstChnPortListHead->pstColorInvertInfo->pstOps->fpDestroy(pstChnPortListHead);
    }
}

MI_S32 MI_RGN_COMMON_GetChnPortListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_COMMON_ChnPortHeadData_t **ppststChnPortListHead)
{
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead;

    *ppststChnPortListHead = NULL;
    CamOsRwsemDownRead(&gp_stHeadDataSem);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_rgnChnHashMap, pstHashMapHead, stHlistNode, pstChnPort->s32ChnId)
    {
        if (MI_RGN_COMMON_MATCH_CHNPORT(pstChnPort, pstHashMapHead))
        {
            *ppststChnPortListHead = &pstHashMapHead->stChnPortHeadData;
            CamOsRwsemUpRead(&gp_stHeadDataSem);
            return MI_SUCCESS;
        }
    }
    CamOsRwsemUpRead(&gp_stHeadDataSem);
    CamOsRwsemDownWrite(&gp_stHeadDataSem);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_rgnChnHashMap, pstHashMapHead, stHlistNode, pstChnPort->s32ChnId)
    {
        if (MI_RGN_COMMON_MATCH_CHNPORT(pstChnPort, pstHashMapHead))
        {
            *ppststChnPortListHead = &pstHashMapHead->stChnPortHeadData;
            CamOsRwsemUpWrite(&gp_stHeadDataSem);
            return MI_SUCCESS;
        }
    }
    pstHashMapHead = CamOsMemAlloc(sizeof(MI_RGN_COMMON_HashMapHeadData_t));
    if (!pstHashMapHead)
    {
        CamOsRwsemUpWrite(&gp_stHeadDataSem);
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMemset(pstHashMapHead, 0, sizeof(MI_RGN_COMMON_HashMapHeadData_t));
    CamOsMutexInit(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
    pstHashMapHead->stChnPort = *pstChnPort;
    if (pstHashMapHead->stChnPort.eModId != E_MI_MODULE_ID_SCL && pstHashMapHead->stChnPort.bInputPort)
    {
        pstHashMapHead->stChnPort.bInputPort = FALSE;
    }
    pstHashMapHead->stChnPortHeadData.stDebugInfo.stChnPort = pstHashMapHead->stChnPort;
    MI_RGN_PASS_InitBufManager(&pstHashMapHead->stChnPortHeadData.stPassBufManager);
    _MI_RGN_COMMON_GetModTypeCapability(pstHashMapHead);
    CAM_OS_HASH_ADD(g_rgnChnHashMap, &pstHashMapHead->stHlistNode, pstChnPort->s32ChnId);
    *ppststChnPortListHead = &pstHashMapHead->stChnPortHeadData;
    CamOsRwsemUpWrite(&gp_stHeadDataSem);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMMON_ResetChnPortListHead(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_U32 u32Val = 0;

    pstChnPortListHead->fpNotifyVsync       = NULL;
    pstChnPortListHead->pVsyncCbPrivateData = NULL;
    if (pstChnPortListHead->pstOsdInfo && pstChnPortListHead->pstOsdInfo->pstOps)
    {
        u32Val |= pstChnPortListHead->pstOsdInfo->pstOps->fpReset(pstChnPortListHead);
    }
    if (pstChnPortListHead->pstMffInfo && pstChnPortListHead->pstMffInfo->pstOps)
    {
        u32Val |= pstChnPortListHead->pstMffInfo->pstOps->fpReset(pstChnPortListHead);
    }
    if (pstChnPortListHead->pstColorInvertInfo && pstChnPortListHead->pstColorInvertInfo->pstOps)
    {
        u32Val |= pstChnPortListHead->pstColorInvertInfo->pstOps->fpReset(pstChnPortListHead);
    }
    MI_BUG_ON(321, u32Val);
    CamOsMemset(&pstChnPortListHead->stScreenWin, 0, sizeof(MI_RGN_Size_t));
    CamOsMemset(&pstChnPortListHead->stWindowWin, 0, sizeof(MI_RGN_Size_t));
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMMON_ForEachHashMapHead(MI_S32 (*fpDoHashMapHeadNormal)(MI_RGN_COMMON_HashMapHeadData_t *), MI_S32 (*fpDoHashMapHeadTimeout)(MI_RGN_COMMON_HashMapHeadData_t *))
{
    MI_U32 i;
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead;
    MI_RGN_COMMON_HashMapHeadListData_t *pstTempListData;
    MI_RGN_COMMON_HashMapHeadListData_t *pos;
    MI_RGN_COMMON_HashMapHeadListData_t *posN;
    struct CamOsListHead_t stTempListHead;

    MI_BUG_ON(340, !fpDoHashMapHeadNormal);
    CAM_OS_INIT_LIST_HEAD(&stTempListHead);
    CamOsRwsemDownRead(&gp_stHeadDataSem);
    CAM_OS_HASH_FOR_EACH(g_rgnChnHashMap, i, pstHashMapHead, stHlistNode)
    {
        pstTempListData = CamOsMemAlloc(sizeof(MI_RGN_COMMON_HashMapHeadListData_t));
        mi_rgn_MemAllocCnt((MI_U32)pstTempListData, sizeof(MI_RGN_COMMON_HashMapHeadListData_t), E_MI_RGN_BUF_TYPE_MAX,
                           347);
        MI_BUG_ON(348, !pstTempListData);
        CamOsMemset(pstTempListData, 0, sizeof(MI_RGN_COMMON_HashMapHeadListData_t));
        pstTempListData->pstHashMapHead = pstHashMapHead;
        CAM_OS_LIST_ADD_TAIL(&pstTempListData->stList, &stTempListHead);
    }
    CamOsRwsemUpRead(&gp_stHeadDataSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &stTempListHead, stList)
    {
        if (fpDoHashMapHeadNormal(pos->pstHashMapHead) == MI_SUCCESS)
        {
            CAM_OS_LIST_DEL(&pos->stList);
            mi_rgn_MemFreeCnt((MI_U32)pos, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pos);
        }
    }
    if (!CAM_OS_LIST_EMPTY(&stTempListHead))
    {
        CamOsMsSleep(500);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &stTempListHead, stList)
        {
            if (fpDoHashMapHeadTimeout)
            {
                fpDoHashMapHeadTimeout(pos->pstHashMapHead);
            }
            CAM_OS_LIST_DEL(&pos->stList);
            mi_rgn_MemFreeCnt((MI_U32)pos, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pos);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMMON_WindowWaitForBufferReady(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortSwBufInfo_t *pstChnPortSwBufInfo)
{
    MI_RGN_CHECK_POINTER_BUG(384, pstChnPortListHead);
    MI_RGN_CHECK_POINTER_BUG(385, pstChnPortSwBufInfo);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortSwBufInfo->eState & E_MI_RGN_STATE_REBUILD)
    {
        MI_RGN_STATE_CHECKOUT(392, pstChnPortSwBufInfo->eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_PENDING);
    }
    if (!(pstChnPortSwBufInfo->eState & E_MI_RGN_STATE_DRAW_WORK))
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_SUCCESS;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    MI_RGN_COMBINE_FlushWork(pstChnPortSwBufInfo);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMMON_SetEnv(void)
{
    CamOsRwsemInit(&gp_stHeadDataSem);
    CAM_OS_HASH_INIT(g_rgnChnHashMap);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_COMMON_Rmmod(void)
{
    MI_U32 i;
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead;
    struct CamOsHListNode_t *posN;

    CamOsRwsemDownWrite(&gp_stHeadDataSem);
    for (i = 0; i < CAM_OS_HASH_SIZE(g_rgnChnHashMap); i++)
    {
        CAM_OS_HLIST_FOR_EACH_ENTRY_SAFE(pstHashMapHead, posN, &g_rgnChnHashMap[i], stHlistNode)
        {
            _MI_RGN_COMMON_DestroyChnPortListHead(pstHashMapHead);
            CAM_OS_HLIST_DEL(&pstHashMapHead->stHlistNode);
            CamOsMutexDestroy(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
            CamOsMemRelease(pstHashMapHead);
        }
    }
    CamOsRwsemUpWrite(&gp_stHeadDataSem);
    CamOsRwsemDeinit(&gp_stHeadDataSem);
    return MI_SUCCESS;
}
