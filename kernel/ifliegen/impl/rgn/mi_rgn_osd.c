#include "mi_rgn_osd.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "mhal_cmdq.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_pass.h"
#include "mi_rgn_state.h"
#include "rgn_macros.h"

#define MI_RGN_OSD_CNT_MAX        128
#define MI_RGN_OSD_GWIN_MAX       8
#define MI_RGN_OSD_FB_HEIGHT_MAX  8192
#define MI_RGN_OSD_FB_WIDTH_MAX   16384

#define MI_RGN_OSD_CHECK_RANGE(line, para, min, max)                                                                        \
    do                                                                                                                      \
    {                                                                                                                       \
        if ((para) < (min) || (para) > (max))                                                                               \
        {                                                                                                                   \
            DBG_EXIT_ERR(line, " parameter is out of range.[MIN %d MAX %d PARA %d]\n", min, max, para);                     \
            return MI_ERR_RGN_ILLEGAL_PARAM;                                                                                \
        }                                                                                                                   \
    } while (0)

#define MI_RGN_OSD_PIXEL_TO_BIT(line, fmt, pixel, bit) \
    do                                                 \
    {                                                  \
        switch (fmt)                                   \
        {                                              \
            case E_MI_RGN_BUF_FMT_ARGB1555:            \
            case E_MI_RGN_BUF_FMT_ARGB4444:            \
            case E_MI_RGN_BUF_FMT_RGB565:              \
                bit = (pixel)*16;                      \
                break;                                 \
            case E_MI_RGN_BUF_FMT_2BPP:                \
                bit = (pixel)*2;                       \
                break;                                 \
            case E_MI_RGN_BUF_FMT_4BPP:                \
                bit = (pixel)*4;                       \
                break;                                 \
            case E_MI_RGN_BUF_FMT_8BPP:                \
                bit = (pixel)*8;                       \
                break;                                 \
            case E_MI_RGN_BUF_FMT_ARGB8888:            \
                bit = (pixel)*32;                      \
                break;                                 \
            default:                                   \
                bit = 0;                               \
                DBG_ERR(line, "Err format!!\n");       \
                break;                                 \
        }                                              \
    } while (0)

struct MI_RGN_FbSort_s
{
    struct CamOsListHead_t stList;
    MI_RGN_HAL_FrontBufInfo_t stFbInfo;
    MI_U32 u32Layer;
    MI_U8 u8MultiListCnt;
    MI_U8 u8OsdCnt;
    mi_rgn_BufListHeadData_t *pstBufLhd;
};

MHAL_RGN_GopPaletteEntry_t g_astRgnGopPlaletteEntry[MI_RGN_MAX_PALETTE_TABLE_NUM];

static MI_S32 _MI_RGN_OSD_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr);
static MI_S32 _MI_RGN_OSD_WindowDestroy(MI_RGN_WIN_HANDLER hHandle);
static MI_U32 _MI_RGN_OSD_ResetOsdInfo(void *pData);
static void _MI_RGN_OSD_DestroyOsdInfo(void *pData);

static MI_RGN_COMBINE_ChnPortManger_t g_stOsdChnPortManager = {
    .fpSetAttr = _MI_RGN_OSD_WindowSetAttr,
    .fpDestroy = _MI_RGN_OSD_WindowDestroy,
};
static MI_RGN_COMMON_ChnPortInfoOps_t g_stOsdCHnPortInfoOps = {
    .fpReset = _MI_RGN_OSD_ResetOsdInfo,
    .fpDestroy = _MI_RGN_OSD_DestroyOsdInfo,
};

static MI_U32 _MI_RGN_OSD_ResetOsdInfo(void *pData)
{
    MI_U32 u32Val = 0;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;

    if (pstChnPortListHead && pstChnPortListHead->pstOsdInfo)
    {
        u32Val |= MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData);
        u32Val |= MI_RGN_DEV_POLY_CNT_GET(pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData);
        pstChnPortListHead->pstOsdInfo->bEnableColorKey = pstChnPortListHead->stModCap.bGopSupportColorKey;
        pstChnPortListHead->pstOsdInfo->u32ColorKeyVal = g_u32ColorKeyMask;
    }
    return u32Val;
}

static void _MI_RGN_OSD_DestroyOsdInfo(void *pData)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;
    MI_U32 i;

    if (pstChnPortListHead && pstChnPortListHead->pstOsdInfo)
    {
        for (i = 0; i < pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt; i++)
        {
            MI_RGN_BUFQ_DestroyBufListHead(pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd);
        }
        if (pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData)
        {
            CamOsMemRelease(pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData);
        }
        if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo)
        {
            CamOsMemRelease(pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo);
        }
        if (pstChnPortListHead->pstOsdInfo->pastGwinInfo)
        {
            CamOsMemRelease(pstChnPortListHead->pstOsdInfo->pastGwinInfo);
        }
        CamOsMemRelease(pstChnPortListHead->pstOsdInfo);
        pstChnPortListHead->pstOsdInfo = NULL;
    }
}

static MI_S32 _MI_RGN_OSD_CreateOsdInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U8 i;
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo = NULL;
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead = CAM_OS_CONTAINER_OF(pstChnPortListHead, MI_RGN_COMMON_HashMapHeadData_t, stChnPortHeadData);

    if (pstChnPortListHead->pstOsdInfo)
    {
        return MI_SUCCESS;
    }
    _MI_RGN_HAL_MapModToMhal(&eMhalTargetType, pstHashMapHead->stChnPort);
    if (!pstChnPortListHead->stModCap.bSupportOsd)
    {
        DBG_EXIT_ERR(99, "The channel does not support OSD.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstChnPortListHead->pstOsdInfo = CamOsMemAlloc(sizeof(MI_RGN_COMMON_OsdInfo_t));
    if (!pstChnPortListHead->pstOsdInfo)
    {
        goto NO_MEM;
    }
    CamOsMemset(pstChnPortListHead->pstOsdInfo, 0, sizeof(MI_RGN_COMMON_OsdInfo_t));
    pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    pstOsdInfo->u8GopHwGwinCnt = pstChnPortListHead->stModCap.u8OsdHwLayerCnt;
    pstOsdInfo->bGopSupportDiffFmt = g_stMhalChipCapOps.fpIsSupportGopDiffFmt(eMhalTargetType);
    if (!pstOsdInfo->bGopSupportDiffFmt)
    {
        pstOsdInfo->eGopCommonPixelFmt = E_MI_RGN_PIXEL_FORMAT_MAX;
    }
    pstOsdInfo->stOverlayList.pDevCntData = CamOsMemAlloc(sizeof(MI_RGN_HAL_DevCntData_t));
    if (!pstOsdInfo->stOverlayList.pDevCntData)
    {
        goto NO_MEM;
    }
    CamOsMemset(pstOsdInfo->stOverlayList.pDevCntData, 0, sizeof(MI_RGN_HAL_DevCntData_t));
    ((MI_RGN_HAL_DevCntData_t *)pstOsdInfo->stOverlayList.pDevCntData)->u16MaxCnt = MI_RGN_OSD_CNT_MAX;
    pstOsdInfo->stOverlayList.pPaletteEntry = g_astRgnGopPlaletteEntry;
    pstOsdInfo->stOverlayList.u16PaletteNum = MI_RGN_MAX_PALETTE_TABLE_NUM;
    pstOsdInfo->bEnableColorKey = pstChnPortListHead->stModCap.bGopSupportColorKey;
    pstOsdInfo->u32ColorKeyVal = g_u32ColorKeyMask;
    pstOsdInfo->bOverlay = g_bSupportOsdBlending;
    pstOsdInfo->pastGwinInfo = CamOsMemAlloc(pstOsdInfo->u8GopHwGwinCnt * sizeof(MI_RGN_HAL_GwinInfo_t));
    if (!pstOsdInfo->pastGwinInfo)
    {
        goto NO_MEM;
    }
    CamOsMemset(pstOsdInfo->pastGwinInfo, 0, pstOsdInfo->u8GopHwGwinCnt * sizeof(MI_RGN_HAL_GwinInfo_t));
    pstOsdInfo->stOsdChnPortSwBufInfo.u8Num = pstOsdInfo->u8GopHwGwinCnt;
    pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo = CamOsMemAlloc(pstOsdInfo->u8GopHwGwinCnt * sizeof(MI_RGN_COMBINE_SwBufInfo_t));
    if (!pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo)
    {
        goto NO_MEM;
    }
    CamOsMemset(pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo, 0, pstOsdInfo->u8GopHwGwinCnt * sizeof(MI_RGN_COMBINE_SwBufInfo_t));
    for (i = 0; i < pstOsdInfo->u8GopHwGwinCnt; i++)
    {
        pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd = MI_RGN_BUFQ_CreateBufListHead(i, 1, 0xffff);
        if (!pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd)
        {
            goto NO_MEM;
        }
    }
    CAM_OS_INIT_LIST_HEAD(&pstOsdInfo->stOverlayList.stChnPortList);
    pstOsdInfo->stOsdChnPortSwBufInfo.eState = E_MI_RGN_STATE_HW_MODE;
    pstOsdInfo->stOsdChnPortSwBufInfo.pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstOsdInfo->pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstChnPortListHead->pstOsdInfo->pstOps = &g_stOsdCHnPortInfoOps;
    return MI_SUCCESS;

NO_MEM:
    if (pstChnPortListHead->pstOsdInfo)
    {
        if (pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData)
        {
            CamOsMemRelease(pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData);
        }
        if (pstOsdInfo->pastGwinInfo)
        {
            CamOsMemRelease(pstChnPortListHead->pstOsdInfo->pastGwinInfo);
        }
        if (pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo)
        {
            for (i = 0; i < pstOsdInfo->u8GopHwGwinCnt; i++)
            {
                MI_RGN_BUFQ_DestroyBufListHead(pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd);
            }
            CamOsMemRelease(pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo);
        }
        CamOsMemRelease(pstChnPortListHead->pstOsdInfo);
        pstChnPortListHead->pstOsdInfo = NULL;
    }
    DBG_ERR(184, "Out-of-memory\n");
    return MI_ERR_RGN_NOMEM;
}

static MI_S32 _MI_RGN_OSD_WindowGetPalette(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_U16 i;

    MI_RGN_CHECK_POINTER_RET(193, pstPaletteTable, MI_ERR_RGN_NULL_PTR);
    for (i = 0; i < MI_RGN_MAX_PALETTE_TABLE_NUM; i++)
    {
        pstPaletteTable->astElement[i].u8Alpha = g_astRgnGopPlaletteEntry[i].u8A;
        pstPaletteTable->astElement[i].u8Red = g_astRgnGopPlaletteEntry[i].u8R;
        pstPaletteTable->astElement[i].u8Green = g_astRgnGopPlaletteEntry[i].u8G;
        pstPaletteTable->astElement[i].u8Blue = g_astRgnGopPlaletteEntry[i].u8B;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_SetPalette(MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead;

    MI_BUG_ON(210, pstHashMapHead == NULL);
    pstChnPortListHead = &pstHashMapHead->stChnPortHeadData;
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstOsdInfo)
    {
        pstChnPortListHead->pstOsdInfo->bUpdatePalette = TRUE;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_WindowSetPalette(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_U16 i;

    MI_RGN_CHECK_POINTER_RET(230, pstPaletteTable, MI_ERR_RGN_NULL_PTR);
    g_astRgnGopPlaletteEntry[0].u8A = 0;
    g_astRgnGopPlaletteEntry[0].u8R = g_u32ColorKeyMask;
    g_astRgnGopPlaletteEntry[0].u8G = g_u32ColorKeyMask;
    g_astRgnGopPlaletteEntry[0].u8B = g_u32ColorKeyMask;
    for (i = 1; i < MI_RGN_MAX_PALETTE_TABLE_NUM; i++)
    {
        g_astRgnGopPlaletteEntry[i].u8A = pstPaletteTable->astElement[i].u8Alpha;
        g_astRgnGopPlaletteEntry[i].u8R = pstPaletteTable->astElement[i].u8Red;
        g_astRgnGopPlaletteEntry[i].u8G = pstPaletteTable->astElement[i].u8Green;
        g_astRgnGopPlaletteEntry[i].u8B = pstPaletteTable->astElement[i].u8Blue;
    }
    MI_RGN_COMMON_ForEachHashMapHead(_MI_RGN_OSD_SetPalette, NULL);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_RebuildFrontBuffer(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_RGN_COMBINE_InitData_t stInitData = {0};
    MI_RGN_COMMON_HashMapHeadData_t *pstHashMapHead = CAM_OS_CONTAINER_OF(pstChnPortListHead, MI_RGN_COMMON_HashMapHeadData_t, stChnPortHeadData);

    if (!(pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_REBUILD))
    {
        return MI_SUCCESS;
    }
    stInitData.eType = E_MI_RGN_COMBINE_TYPE_FRONT_BUF;
    stInitData.pstChnPortMutex = &pstChnPortListHead->gstBlankinglock;
    stInitData.pstListHead = &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList;
    stInitData.stChnPort = pstHashMapHead->stChnPort;
    stInitData.stFrontBufInitData.u8FbUseCnt = pstChnPortListHead->pstOsdInfo->u8FbUseCnt;
    stInitData.stFrontBufInitData.u16OsdCnt = MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData);
    stInitData.stFrontBufInitData.bOverlay = pstChnPortListHead->pstOsdInfo->bOverlay;
    stInitData.stFrontBufInitData.u8HwGwinCnt = pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt;
    pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.bFlipOsdBuf = pstChnPortListHead->pstOsdInfo->bFlipOsdBuf;
    return MI_RGN_COMBINE_Start(&stInitData, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
}

static MI_S32 _MI_RGN_OSD_BufFlip(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_S32 s32ErrorCode;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (!pstChnPortListHead->pstOsdInfo || !pstChnPortListHead->pstOsdInfo->bFlipOsdBuf)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_SUCCESS;
    }
    s32ErrorCode = _MI_RGN_OSD_RebuildFrontBuffer(pstChnPortListHead);
    if (s32ErrorCode)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32ErrorCode;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    MI_RGN_COMBINE_FlushWork(&pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_CheckOsdPara(MI_RGN_COMMON_OsdInfo_t *pstOsdInfo, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    if (pstChnAttr->bShow == TRUE)
    {
        if (MI_RGN_DEV_CNT_IS_FULL(pstOsdInfo->stOverlayList.pDevCntData))
        {
            DBG_EXIT_ERR(316, "Number of OSD is full.\n");
            return MI_ERR_RGN_NOT_SUPPORT;
        }
        if (!pstOsdInfo->bGopSupportDiffFmt && MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData)
            && pstOsdInfo->eGopCommonPixelFmt != pstChnPortListData->stRgnAttr.stOsdInitParam.ePixelFmt)
        {
            DBG_EXIT_ERR(324, "Not support diff format osd in this chn.\n");
            return MI_ERR_RGN_NOT_SUPPORT;
        }
        MI_RGN_DEV_CNT_INC(pstOsdInfo->stOverlayList.pDevCntData);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_WindowSetAttr(MI_RGN_WIN_HANDLER hHandle, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo;
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    MI_RGN_COMMON_WindowWaitForBufferReady(pstChnPortListHead, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    if (pstChnPortListData->stAttachedChnPortPara.bShow == TRUE)
    {
        MI_RGN_DEV_CNT_DEC(pstOsdInfo->stOverlayList.pDevCntData);
    }
    s32ErrorCode = _MI_RGN_OSD_CheckOsdPara(pstChnPortListHead->pstOsdInfo, pstChnPortListData, pstChnAttr);
    if (s32ErrorCode)
    {
        if (pstChnPortListData->stAttachedChnPortPara.bShow == TRUE)
        {
            MI_RGN_DEV_CNT_INC(pstOsdInfo->stOverlayList.pDevCntData);
        }
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMemcpy(&pstChnPortListData->stAttachedChnPortPara, pstChnAttr, sizeof(MI_RGN_ChnPortParam_t));
    if (!(pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HW_MODE))
    {
        MI_RGN_STATE_TO_REBUILD(383, pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        if (pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD)
        {
            MI_RGN_STATE_CHECKOUT(386, pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_PENDING);
        }
    }
    else if (MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData) + pstChnPortListHead->pstOsdInfo->u8FbUseCnt > pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt || MI_RGN_COMBINE_CheckBlend(pstOsdInfo->bOverlay, &pstOsdInfo->stOverlayList.stChnPortList))
    {
        MI_RGN_STATE_TO_REBUILD(395, pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        if (pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD)
        {
            MI_RGN_STATE_CHECKOUT(398, pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_PENDING);
        }
    }
    if (pstChnPortListData->pstSwBufInfo)
    {
        pstChnPortListData->pstSwBufInfo->stSwGwinInfo.bUpdate |= TRUE;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_OSD_BufFlip(pstChnPortListHead);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;
    MI_RGN_COMBINE_ChnPortListData_t *pos;
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    MI_RGN_COMMON_WindowWaitForBufferReady(pstChnPortListHead, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    pstAttachHead = &pstOsdInfo->stOverlayList;
    if (!pstChnPortListData->pstSwBufInfo)
    {
        pstChnPortListData->pstBufLhd->pstBufListOps->fpDecHwRef(pstChnPortListData->pstBufLhd);
    }
    if (!(pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HW_MODE) || MI_RGN_COMBINE_CheckBlend(pstOsdInfo->bOverlay, &pstAttachHead->stChnPortList))
    {
        if ((pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD) && !CAM_OS_LIST_EMPTY(&pstChnPortListData->pstBufLhd->stUserBufList))
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstAttachHead->stChnPortList, stChnPortList)
            {
                if (pos != pstChnPortListData && !CAM_OS_LIST_EMPTY(&pos->pstBufLhd->stUserBufList))
                {
                    goto CHECKOUT;
                }
            }
            MI_RGN_STATE_UNHOLD(465, pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        }
CHECKOUT:
        MI_RGN_STATE_TO_REBUILD(469, pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        if (pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD)
        {
            MI_RGN_STATE_CHECKOUT(472, pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_PENDING);
        }
    }
    if (pstChnPortListData->stAttachedChnPortPara.bShow == TRUE)
    {
        MI_RGN_DEV_CNT_DEC(pstAttachHead->pDevCntData);
    }
    MI_RGN_BUFQ_DestroyBufListHead(pstChnPortListData->pstBufLhd);
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_OSD_BufFlip(pstChnPortListHead);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_RewindFrontBufferInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd)
{
    mi_rgn_BufListData_t *pstBufLd = NULL;
    MI_RGN_PASS_BufToRefCntListData_t *pstLastBufToRefCntLd;
    MI_U8 u8FbIdx;

    if (pstChnPortListHead->stPassBufManager.pstBufManagerOps->fpGetRewindBufToRefCntLd(&pstChnPortListHead->stPassBufManager, pstBufToRefCntLd, &pstLastBufToRefCntLd))
    {
        return MI_ERR_RGN_NOBUF;
    }
    for (u8FbIdx = 0; u8FbIdx < pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt; u8FbIdx++)
    {
        if (pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8FbIdx].stFront.bBufSetbyFb)
        {
            continue;
        }
        if (!pstLastBufToRefCntLd->astBuf[u8FbIdx].pstBufLhd)
        {
            pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8FbIdx].stFront.bShow = FALSE;
            continue;
        }
        if (pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8FbIdx].u8UpdateOsdCnt > 1)
        {
            if (MI_RGN_PASS_RewindBufToRefCnt(pstBufToRefCntLd, u8FbIdx, pstLastBufToRefCntLd, FALSE))
            {
                pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8FbIdx].stFront.bShow = FALSE;
                continue;
            }
            pstBufLd = pstLastBufToRefCntLd->astBuf[u8FbIdx].pstBufLd;
        }
        else
        {
            MI_RGN_PASS_HoldOnBufToRefCnt(pstBufToRefCntLd, u8FbIdx, pstLastBufToRefCntLd->astBuf[u8FbIdx].pstBufLhd, FALSE, &pstBufLd);
            if (!pstBufLd)
            {
                pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8FbIdx].stFront.bShow = FALSE;
                continue;
            }
        }
        pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8FbIdx].stFront.stBufInfo = pstBufLd->stBufInfo;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_UpdateFrontBufferInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd)
{
    mi_rgn_BufListData_t *pstBufLd = NULL;
    struct CamOsListHead_t stSortListHead;
    struct MI_RGN_FbSort_s stFbSort[MI_RGN_OSD_GWIN_MAX];
    MI_BOOL abSwGwinHolded[MI_RGN_OSD_GWIN_MAX];
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLd;
    struct MI_RGN_FbSort_s *pstFbSortPos;
    MI_S8 i = 0;
    MI_S32 s32Index;

    CamOsMemset(stFbSort, 0, sizeof(stFbSort));
    CamOsMemset(abSwGwinHolded, 0, sizeof(abSwGwinHolded));
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortLd, &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList, stChnPortList)
    {
        if (i + pstChnPortListHead->pstOsdInfo->u8FbUseCnt >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
        {
            break;
        }
        pstBufLd = NULL;
        if (pstChnPortLd->pstSwBufInfo)
        {
            s32Index = pstChnPortLd->pstSwBufInfo - pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo;
            if (s32Index >= 0 && !abSwGwinHolded[s32Index] && pstChnPortLd->pstSwBufInfo->stSwGwinInfo.bShow == TRUE)
            {
                stFbSort[i].stFbInfo.bShow = TRUE;
                stFbSort[i].stFbInfo.stOsdAlphaAttr = pstChnPortLd->pstSwBufInfo->stSwGwinInfo.stOsdAlphaAttr;
                stFbSort[i].stFbInfo.stPoint = pstChnPortLd->pstSwBufInfo->stSwGwinInfo.stPoint;
                stFbSort[i].stFbInfo.u8PaletteIdx = 0;
                stFbSort[i].u32Layer = 0;
                stFbSort[i].u8MultiListCnt = CamOsAtomicRead(&pstChnPortLd->pstSwBufInfo->pstBufLhd->stBufCnt);
                stFbSort[i].u8OsdCnt = pstChnPortLd->pstSwBufInfo->stSwGwinInfo.u8OsdCnt;
                stFbSort[i].pstBufLhd = pstChnPortLd->pstSwBufInfo->pstBufLhd;
                abSwGwinHolded[s32Index] = TRUE;
                i++;
            }
        }
        else if (pstChnPortLd->stAttachedChnPortPara.bShow == TRUE)
        {
            stFbSort[i].stFbInfo.bShow = TRUE;
            stFbSort[i].stFbInfo.stOsdAlphaAttr = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stOsdAlphaAttr;
            stFbSort[i].stFbInfo.u8PaletteIdx = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.u8PaletteIdx;
            stFbSort[i].stFbInfo.stPoint = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint;
            stFbSort[i].u32Layer = pstChnPortLd->stAttachedChnPortPara.u32Layer;
            stFbSort[i].u8MultiListCnt = 0;
            stFbSort[i].u8OsdCnt = 1;
            stFbSort[i].pstBufLhd = pstChnPortLd->pstBufLhd;
            i++;
        }
    }
    CAM_OS_INIT_LIST_HEAD(&stSortListHead);
    for (i = i - 1; i >= 0; i--)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstFbSortPos, &stSortListHead, stList)
        {
            if (pstFbSortPos->u32Layer < stFbSort[i].u32Layer)
            {
                break;
            }
        }
        CAM_OS_LIST_ADD_TAIL(&stFbSort[i].stList, &pstFbSortPos->stList);
    }
    i = 0;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstFbSortPos, &stSortListHead, stList)
    {
        while (i < pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt && pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront.bBufSetbyFb)
        {
            i++;
        }
        if (i >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
        {
            break;
        }
        MI_RGN_PASS_HoldOnBufToRefCnt(pstBufToRefCntLd, i, pstFbSortPos->pstBufLhd, FALSE, &pstBufLd);
        if (pstBufLd)
        {
            pstFbSortPos->stFbInfo.stBufInfo = pstBufLd->stBufInfo;
            pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront = pstFbSortPos->stFbInfo;
            pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].u8UpdateMultiListCnt = pstFbSortPos->u8MultiListCnt;
            pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].u8UpdateOsdCnt = pstFbSortPos->u8OsdCnt;
            i++;
            pstChnPortListHead->stPassBufManager.u8PendingThreshold = 1;
        }
    }
    for (; i < pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt; i++)
    {
        if (!pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront.bBufSetbyFb)
        {
            CamOsMemset(&pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront, 0, sizeof(MI_RGN_HAL_FrontBufInfo_t));
        }
        pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].u8UpdateMultiListCnt = 0;
        pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].u8UpdateOsdCnt = 0;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_TryUpdateFrontBufferInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd)
{
    if (!pstChnPortListHead->pstOsdInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & (E_MI_RGN_STATE_REBUILD | E_MI_RGN_STATE_DRAW_WORK | E_MI_RGN_STATE_PENDING))
    {
        _MI_RGN_OSD_RewindFrontBufferInfo(pstChnPortListHead, pstBufToRefCntLd);
        pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.u32RewindCnt++;
    }
    else
    {
        _MI_RGN_OSD_UpdateFrontBufferInfo(pstChnPortListHead, pstBufToRefCntLd);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_HalConfigGop(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_U8 i;
    MS_U32 u32GwinId = 0;
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    void *pGopHalIns = pstOsdInfo->pGopHalIns;

    if (pstCmdInfo->stChnPortAttr.bEnable && (MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData) || pstOsdInfo->u8FbUseCnt))
    {
        MI_RGN_HAL_SetResolution(&pstCmdInfo->stChnPortAttr.stScreenSize, pGopHalIns);
        MI_RGN_HAL_SetGopEncMode(pstCmdInfo, pGopHalIns);
        MI_RGN_HAL_SetGopBaseWin(&pstCmdInfo->stChnPortAttr.stScreenSize, pGopHalIns);
        if (pstOsdInfo->bUpdatePalette)
        {
            MI_RGN_HAL_GopSetPalette(pstOsdInfo->stOverlayList.pPaletteEntry, pstOsdInfo->stOverlayList.u16PaletteNum, pGopHalIns);
            pstOsdInfo->bUpdatePalette = FALSE;
        }
        for (i = 0; i < pstOsdInfo->u8GopHwGwinCnt; i++)
        {
            if (MI_RGN_HAL_ConfigGopGwin(u32GwinId, &pstOsdInfo->pastGwinInfo[i], pstCmdInfo, pGopHalIns) == MI_SUCCESS)
            {
                if (pstOsdInfo->pastGwinInfo[i].stFront.stOsdAlphaAttr.eAlphaMode == E_MI_RGN_CONSTANT_ALPHA)
                {
                    MI_RGN_HAL_SetGopColorKey(pstOsdInfo->pastGwinInfo[i].stFront.stBufInfo.eFmt, pstOsdInfo->bEnableColorKey, pstOsdInfo->u32ColorKeyVal, pGopHalIns);
                }
                u32GwinId++;
            }
        }
    }
    pstOsdInfo->u8GwinUsedCnt = u32GwinId;
    MI_RGN_HAL_DisableGopGwin(u32GwinId, pstOsdInfo->u8GopHwGwinCnt, pGopHalIns);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_HalGopUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    void *pGopHalIns = NULL;
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo = pstChnPortListHead->pstOsdInfo;

    if (!pstOsdInfo && pstCmdInfo->stChnPortAttr.bForceUpdate)
    {
        _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
        pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    }
    if (!pstChnPortListHead->abMaskRgn[E_MI_RGN_TYPE_OSD] && pstOsdInfo
        && (MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData) || pstOsdInfo->u8FbUseCnt || pstCmdInfo->stChnPortAttr.bForceUpdate))
    {
        if (!pstOsdInfo->pGopHalIns)
        {
            MI_RGN_HAL_GetStrongInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_GOP, &pstOsdInfo->pGopHalIns);
            if (!pstOsdInfo->pGopHalIns)
            {
                return MI_SUCCESS;
            }
            pstOsdInfo->bUpdatePalette = TRUE;
        }
        _MI_RGN_OSD_HalConfigGop(pstChnPortListHead, pstCmdInfo);
        MI_RGN_HAL_Process(pstCmdqInt, &pstChnPortListHead->stMhalCmdBuf, pstOsdInfo->pGopHalIns);
    }
    else
    {
        MI_RGN_HAL_GetWeakInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_GOP, &pGopHalIns);
        if (pGopHalIns)
        {
            if (pstChnPortListHead->stModCap.u8OsdHwLayerCnt)
            {
                MI_RGN_HAL_DisableGopGwin(0, pstChnPortListHead->stModCap.u8OsdHwLayerCnt, pGopHalIns);
                MI_RGN_HAL_Process(pstCmdqInt, &pstChnPortListHead->stMhalCmdBuf, pGopHalIns);
            }
            if (pstOsdInfo && pstOsdInfo->pGopHalIns)
            {
                pstChnPortListHead->pstOsdInfo->u8GwinUsedCnt = 0;
                MI_RGN_HAL_WeakenInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_GOP);
                pstOsdInfo->pGopHalIns = NULL;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_WindowBlitosdFrontBuffer(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pos;
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & (E_MI_RGN_STATE_SW_MODE | E_MI_RGN_STATE_PENDING))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList, stChnPortList)
        {
            if (pos != pstChnPortListData && !CAM_OS_LIST_EMPTY(&pos->pstBufLhd->stUserBufList))
            {
                goto ERROR_CODE;
            }
        }
        MI_RGN_STATE_UNHOLD(866, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        MI_RGN_STATE_TO_REBUILD(867, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
    }
    else
    {
        MI_RGN_STATE_CHECKOUT(872, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_HW_MODE);
    }

ERROR_CODE:
    if (pstChnPortListData->pstSwBufInfo)
    {
        pstChnPortListData->pstSwBufInfo->stSwGwinInfo.bUpdate |= TRUE;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_OSD_BufFlip(pstChnPortListHead);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_WindowHoldFrontBuffer(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    MI_RGN_COMMON_WindowWaitForBufferReady(pstChnPortListHead, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HW_MODE)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32ErrorCode;
    }
    if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_ERR(914, "This path has a OSD getcanvas already.\n");
        DBG_WRN(915, "One path only one OSD getcanvas if OSD count more than GWIN count.\n");
        return MI_ERR_RGN_EXIST;
    }
    MI_RGN_STATE_HOLD(919, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_WindowUnholdFrontBuffer(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pos;
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (!CAM_OS_LIST_EMPTY(&pstChnPortListData->pstBufLhd->stUserBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList, stChnPortList)
        {
            if (pos != pstChnPortListData && !CAM_OS_LIST_EMPTY(&pos->pstBufLhd->stUserBufList))
            {
                goto ERROR_CODE;
            }
        }
        MI_RGN_STATE_UNHOLD(959, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_PENDING)
        {
            MI_RGN_STATE_TO_REBUILD(963, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        }
    }

ERROR_CODE:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_GetFrontBufferInfo(MI_U8 idx, MI_RGN_ChnPort_t *pstChnPort, mi_rgn_BufInfo_t *pstFrontBufInfo, MI_RGN_Point_t *pstPoint, MI_BOOL *bShow, MI_RGN_OsdAlphaAttr_t *pstOsdAlphaAttr, MI_U8 *pu8PaletteIdx, MI_U8 *pu8MulListCnt, MI_U8 *pu8OsdCnt)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_HAL_GwinInfo_t *pstGwinInfo;
    MI_S32 s32ErrorCode;

    MI_BUG_ON(983, !pstChnPort || !pstFrontBufInfo || !pstPoint || !bShow || !pstOsdAlphaAttr || !pu8PaletteIdx || !pu8MulListCnt || !pu8OsdCnt);
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (!pstChnPortListHead->pstOsdInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (idx >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_EXIT_ERR(996, "Index illegal.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pstGwinInfo = &pstChnPortListHead->pstOsdInfo->pastGwinInfo[idx];
    CamOsMemcpy(pstFrontBufInfo, &pstGwinInfo->stFront.stBufInfo, sizeof(mi_rgn_BufInfo_t));
    CamOsMemcpy(pstPoint, &pstGwinInfo->stFront.stPoint, sizeof(MI_RGN_Point_t));
    CamOsMemcpy(pstOsdAlphaAttr, &pstGwinInfo->stFront.stOsdAlphaAttr, sizeof(MI_RGN_OsdAlphaAttr_t));
    *bShow = pstGwinInfo->stFront.bShow;
    *pu8PaletteIdx = pstGwinInfo->stFront.u8PaletteIdx;
    *pu8MulListCnt = pstGwinInfo->u8UpdateMultiListCnt;
    *pu8OsdCnt = pstGwinInfo->u8UpdateOsdCnt;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_SetDispOnOff(MI_RGN_ChnPort_t *pstChnPort, MI_U8 u8Idx, MI_BOOL bOff)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    MI_BUG_ON(1018, pstChnPort == NULL);
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    s32ErrorCode = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_EXIT_ERR(1030, "Not support OSD.\n");
        return s32ErrorCode;
    }
    if (u8Idx >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_ERR(1036, "Idx error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8Idx].bOff = bOff;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_UpdateFrontBuffer(MI_U8 u8Idx, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortPara, mi_rgn_BufInfo_t *pstFrontBufInfo)
{
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_HAL_GwinInfo_t *pstGwinInfo;
    MI_RGN_PixelFormat_e ePixelFmt;
    MI_U32 u32Bits;

    MI_RGN_CHECK_POINTER_BUG(1057, pstChnPort);
    MI_RGN_CHECK_POINTER_BUG(1058, pstChnPortPara);
    MI_RGN_CHECK_POINTER_BUG(1059, pstFrontBufInfo);
    MI_RGN_OSD_CHECK_RANGE(1061, pstFrontBufInfo->stSize.u32Height, 1, MI_RGN_OSD_FB_HEIGHT_MAX);
    MI_RGN_OSD_CHECK_RANGE(1063, pstFrontBufInfo->stSize.u32Width, 1, MI_RGN_OSD_FB_WIDTH_MAX);
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    MI_RGN_OSD_PIXEL_TO_BIT(1073, pstFrontBufInfo->eFmt, pstFrontBufInfo->stSize.u32Width, u32Bits);
    if (pstFrontBufInfo->u32Stride < (u32Bits + 7) / 8 || pstFrontBufInfo->u32Stride % 16)
    {
        DBG_EXIT_ERR(1077, "Stride error.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    _MI_RGN_HAL_MapBufFormatToPixelFormat(&ePixelFmt, pstFrontBufInfo->eFmt);
    if (!pstChnPortListHead->stModCap.baSupportOsdFmt[ePixelFmt])
    {
        DBG_EXIT_ERR(1085, "Not support this pixel format.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    s32ErrorCode = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (u8Idx >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_EXIT_ERR(1108, "Idx error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pstGwinInfo = &pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8Idx];
    pstGwinInfo->stFront.bShow = pstChnPortPara->bShow;
    pstGwinInfo->stFront.stBufInfo = *pstFrontBufInfo;
    pstGwinInfo->stFront.stOsdAlphaAttr = pstChnPortPara->stOsdChnPort.stOsdAlphaAttr;
    pstGwinInfo->stFront.stPoint = pstChnPortPara->stOsdChnPort.stPoint;
    if (!pstGwinInfo->stFront.bBufSetbyFb)
    {
        CamOsPrintf("%s[%d] u8FbUseCnt:%d\n", __FUNCTION__, 1118, pstChnPortListHead->pstOsdInfo->u8FbUseCnt);
        pstChnPortListHead->pstOsdInfo->u8FbUseCnt++;
        pstGwinInfo->stFront.bBufSetbyFb = TRUE;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_ClearFrontBuffer(MI_U8 u8Idx, MI_RGN_ChnPort_t *pstChnPort)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    MI_RGN_CHECK_POINTER_BUG(1135, pstChnPort);
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (!pstChnPortListHead->pstOsdInfo)
    {
        DBG_EXIT_ERR(1143, "Not support OSD.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (u8Idx >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_EXIT_ERR(1150, "Idx error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8Idx].stFront.bBufSetbyFb)
    {
        pstChnPortListHead->pstOsdInfo->u8FbUseCnt--;
        CamOsMemset(&pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8Idx].stFront, 0, sizeof(MI_RGN_HAL_FrontBufInfo_t));
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_SetColorKey(MI_RGN_ChnPort_t *pstChnPort, MI_BOOL bEn, MI_U32 u32ColorKey)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    MI_RGN_CHECK_POINTER_BUG(1171, pstChnPort);
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (!pstChnPortListHead->stModCap.bGopSupportColorKey)
    {
        DBG_ERR(1181, "Not support colorkey\n");
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    s32ErrorCode = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32ErrorCode;
    }
    pstChnPortListHead->pstOsdInfo->bEnableColorKey = bEn;
    pstChnPortListHead->pstOsdInfo->u32ColorKeyVal = u32ColorKey;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_WindowSetRealtimeFilp(MI_RGN_ChnPort_t *pstChnPort, MI_BOOL bOnOff)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    MI_BUG_ON(1206, pstChnPort == NULL);
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    s32ErrorCode = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32ErrorCode;
    }
    pstChnPortListHead->pstOsdInfo->bFlipOsdBuf = bOnOff;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_SetMaxCanvasNum(MI_RGN_ChnPort_t *pstChnPort, MI_U16 u16LimitNum)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    mi_rgn_BufListHeadData_t *pstBufLhd;
    MI_S32 s32ErrorCode;
    MI_U8 i;

    MI_BUG_ON(1233, pstChnPort == NULL);
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    s32ErrorCode = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32ErrorCode;
    }
    for (i = 0; i < pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt; i++)
    {
        pstBufLhd = pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd;
        s32ErrorCode = pstBufLhd->pstBufListOps->fpLimitBufNum(pstBufLhd, u16LimitNum);
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_SetOverlayBlending(MI_RGN_ChnPort_t *pstChnPort, MI_BOOL bSupport)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32ErrorCode;

    MI_BUG_ON(1264, pstChnPort == NULL);
    s32ErrorCode = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32ErrorCode)
    {
        return s32ErrorCode;
    }
    if (pstChnPortListHead->pstOsdInfo)
    {
        MI_RGN_COMMON_WindowWaitForBufferReady(pstChnPortListHead, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    s32ErrorCode = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32ErrorCode;
    }
    if (pstChnPortListHead->pstOsdInfo->bOverlay != bSupport)
    {
        pstChnPortListHead->pstOsdInfo->bOverlay = bSupport;
        MI_RGN_STATE_TO_REBUILD(1286, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_OSD_BufFlip(pstChnPortListHead);
    return s32ErrorCode;
}

MI_S32 MI_RGN_OSD_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, mi_rgn_BufListHeadData_t *pstBufLhd)
{
    MI_S32 s32ErrorCode;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstAttachHead;
    MI_U8 u8PixelFomatCnt = 0;
    MI_U8 u8LoopIex;
    MI_BOOL bPixelFomat[E_MI_RGN_PIXEL_FORMAT_MAX] = {0};
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLd;

    if (pstChnPortListHead->pstOsdInfo)
    {
        MI_RGN_COMMON_WindowWaitForBufferReady(pstChnPortListHead, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    s32ErrorCode = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32ErrorCode)
    {
        goto ERROR_CODE;
    }
    pstAttachHead = &pstChnPortListHead->pstOsdInfo->stOverlayList;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortLd, &pstAttachHead->stChnPortList, stChnPortList)
    {
        bPixelFomat[pstChnPortLd->stRgnAttr.stOsdInitParam.ePixelFmt] = TRUE;
    }
    bPixelFomat[pstChnPortListData->stRgnAttr.stOsdInitParam.ePixelFmt] = TRUE;
    for (u8LoopIex = 0; u8LoopIex < E_MI_RGN_PIXEL_FORMAT_MAX; u8LoopIex++)
    {
        if (bPixelFomat[u8LoopIex] == TRUE)
        {
            u8PixelFomatCnt++;
        }
    }
    if (pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt < u8PixelFomatCnt)
    {
        DBG_EXIT_ERR(1347, "The number of format %d > hw GWIN count %d.\n", u8PixelFomatCnt, pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt);
        s32ErrorCode = MI_ERR_RGN_NOT_SUPPORT;
        goto ERROR_CODE;
    }
    if (_MI_RGN_OSD_CheckOsdPara(pstChnPortListHead->pstOsdInfo, pstChnPortListData, &pstChnPortListData->stAttachedChnPortPara))
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        goto ERROR_CODE;
    }
    pstChnPortListHead->pstOsdInfo->eGopCommonPixelFmt = pstChnPortListData->stRgnAttr.stOsdInitParam.ePixelFmt;
    pstBufLhd->pstBufListOps->fpIncHwRef(pstBufLhd);
    CAM_OS_LIST_ADD_TAIL(&pstChnPortListData->stChnPortList, &pstAttachHead->stChnPortList);
    pstChnPortListData->u8Id = MI_RGN_DEV_CNT_GET(pstAttachHead->pDevCntData);
    pstChnPortListData->pstBufLhd = MI_RGN_BUFQ_MoveBufListHead(pstChnPortListData->pstBufLhd, pstBufLhd);
    pstChnPortListData->pstSwBufInfo = NULL;
    if (MI_RGN_DEV_CNT_GET(pstAttachHead->pDevCntData) + pstChnPortListHead->pstOsdInfo->u8FbUseCnt > pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt
        || MI_RGN_COMBINE_CheckBlend(pstChnPortListHead->pstOsdInfo->bOverlay, &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList))
    {
        MI_RGN_STATE_TO_REBUILD(1372, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD)
        {
            MI_RGN_STATE_CHECKOUT(1375, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_PENDING);
        }
    }
    pstChnPortListData->pstFpOps = &g_stOsdChnPortManager;

ERROR_CODE:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_OSD_BufFlip(pstChnPortListHead);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_OSD_WindowUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    if (!MI_RGN_HAL_CheckInstanceExist(pstChnPortListHead->eMhalTargetType, E_MHAL_RGN_DEV_TYPE_GOP))
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    _MI_RGN_OSD_TryUpdateFrontBufferInfo(pstChnPortListHead, pstBufToRefCntLd);
    _MI_RGN_OSD_HalGopUpdate(pstChnPortListHead, pstCmdInfo, pstCmdqInt);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_WindowDone(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_U8 i = 0;
    MI_RGN_COMBINE_ChnPortListData_t *pstChPortLd;

    if (!MI_RGN_HAL_CheckInstanceExist(pstChnPortListHead->eMhalTargetType, E_MHAL_RGN_DEV_TYPE_GOP) || !pstChnPortListHead->pstOsdInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    _MI_RGN_OSD_RebuildFrontBuffer(pstChnPortListHead);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChPortLd, &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList, stChnPortList)
    {
        pstChPortLd->u8Id = i++;
    }
    return MI_SUCCESS;
}

static void _MI_RGN_OSD_DisableHalAll(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    if (pstChnPortListHead && pstChnPortListHead->pstOsdInfo && pstChnPortListHead->pstOsdInfo->pGopHalIns)
    {
        MI_RGN_HAL_Active(pstChnPortListHead->pstOsdInfo->pGopHalIns);
        MI_RGN_HAL_DisableGopGwin(0, pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt, pstChnPortListHead->pstOsdInfo->pGopHalIns);
        MI_RGN_HAL_Process(pstCmdqInt, &pstChnPortListHead->stMhalCmdBuf, pstChnPortListHead->pstOsdInfo->pGopHalIns);
        MI_RGN_HAL_Deactive(pstChnPortListHead->pstOsdInfo->pGopHalIns);
    }
}

static MI_S32 _MI_RGN_OSD_BufDeinit(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_U8 i;
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo = pstChnPortListHead->pstOsdInfo;

    if (!pstOsdInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    MI_RGN_STATE_CHECKOUT(1451, pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_HW_MODE);
    pstOsdInfo->stOsdChnPortSwBufInfo.u32RewindCnt = 0;
    for (i = 0; i < pstOsdInfo->u8GopHwGwinCnt; i++)
    {
        mi_rgn_BufListHeadData_t *pstBufLhd = pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd;

        pstBufLhd->pstBufListOps->fpDestroyUnusedBuf(pstBufLhd);
        CamOsMemset(&pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].stSwGwinInfo.stOsdAlphaAttr, 0, sizeof(MI_RGN_OsdAlphaAttr_t));
        CamOsMemset(&pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].stSwGwinInfo.stPoint, 0, sizeof(MI_RGN_Point_t));
        pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].stSwGwinInfo.bShow = FALSE;
        pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].stSwGwinInfo.u8OsdCnt = 0;
        pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].stSwGwinInfo.bUpdate = FALSE;
    }
    if (pstOsdInfo->u8GopHwGwinCnt)
    {
        CamOsMemset(pstOsdInfo->pastGwinInfo, 0, pstOsdInfo->u8GopHwGwinCnt * sizeof(MI_RGN_HAL_GwinInfo_t));
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_PassDeinit(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo = pstChnPortListHead->pstOsdInfo;

    if (!pstOsdInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (pstOsdInfo->pGopHalIns)
    {
        MI_RGN_HAL_WeakenInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_GOP);
        pstOsdInfo->pGopHalIns = NULL;
    }
    return MI_SUCCESS;
}

static void _MI_RGN_OSD_GetInstance(mi_rgn_WindowManger_t *pstWm)
{
    pstWm->fpBlitOsdFrontBuffer = _MI_RGN_OSD_WindowBlitosdFrontBuffer;
    pstWm->fpHoldFrontBuffer = _MI_RGN_OSD_WindowHoldFrontBuffer;
    pstWm->fpUnholdFrontBuffer = _MI_RGN_OSD_WindowUnholdFrontBuffer;
    pstWm->fpGetFrontBuffer = _MI_RGN_OSD_GetFrontBufferInfo;
    pstWm->fpDisplayOnOff = _MI_RGN_OSD_SetDispOnOff;
    pstWm->fpUpdateFbInfo = _MI_RGN_OSD_UpdateFrontBuffer;
    pstWm->fpClearFbInfo = _MI_RGN_OSD_ClearFrontBuffer;
    pstWm->fpSetColorKey = _MI_RGN_OSD_SetColorKey;
    pstWm->fpSetRealtimeFilp = _MI_RGN_OSD_WindowSetRealtimeFilp;
    pstWm->fpSetMaxCanvasNum = _MI_RGN_OSD_SetMaxCanvasNum;
    pstWm->fpSetPalette = _MI_RGN_OSD_WindowSetPalette;
    pstWm->fpGetPalette = _MI_RGN_OSD_WindowGetPalette;
    pstWm->fpSetOverlayBlending = _MI_RGN_OSD_SetOverlayBlending;
}

void MI_RGN_OSD_SetEnv(MI_RGN_COMMON_WindowOps_t *pstOps)
{
    pstOps->fpWindowUpdate = _MI_RGN_OSD_WindowUpdate;
    pstOps->fpWindowDone = _MI_RGN_OSD_WindowDone;
    pstOps->fpDisableHalAll = _MI_RGN_OSD_DisableHalAll;
    pstOps->fpBufDeinit = _MI_RGN_OSD_BufDeinit;
    pstOps->fpPassDeinit = _MI_RGN_OSD_PassDeinit;
    pstOps->fpGetInstance = _MI_RGN_OSD_GetInstance;
}
