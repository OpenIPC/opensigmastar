#include "mi_rgn_osd.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "hal_common/mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_combine.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_local.h"
#include "mi_rgn_pass.h"
#include "mi_rgn_state.h"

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

#define MI_RGN_OSD_CONVERT_BUF_TO_MHAL_FMT(fmt, mhalfmt)    \
    do                                                      \
    {                                                       \
        switch (fmt)                                        \
        {                                                   \
            case E_MI_RGN_BUF_FMT_ARGB1555:                 \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB1555; \
                break;                                      \
            case E_MI_RGN_BUF_FMT_ARGB4444:                 \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB4444; \
                break;                                      \
            case E_MI_RGN_BUF_FMT_2BPP:                     \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_I2;       \
                break;                                      \
            case E_MI_RGN_BUF_FMT_4BPP:                     \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_I4;       \
                break;                                      \
            case E_MI_RGN_BUF_FMT_8BPP:                     \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_I8;       \
                break;                                      \
            case E_MI_RGN_BUF_FMT_RGB565:                   \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_RGB565;   \
                break;                                      \
            case E_MI_RGN_BUF_FMT_ARGB8888:                 \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB8888; \
                break;                                      \
            default:                                        \
                mhalfmt = E_MHAL_GOP_PIXEL_FORMAT_MAX;      \
                break;                                      \
        }                                                   \
    } while (0)

struct MI_RGN_OSD_FrontListData_s
{
    struct CamOsListHead_t stFrontList;
    MI_RGN_HAL_FrontBufInfo_t stFront;
    MI_U32 u32Layer;
    MI_U8 u8UpdateMultiListCnt;
    MI_U8 u8UpdateOsdCnt;
    mi_rgn_BufListHeadData_t *pstBufLhd;
};

typedef struct MI_RGN_OSD_FrontListData_s MI_RGN_OSD_FrontListData_t;

extern MI_BOOL g_bSupportOsdBlending;

MHAL_RGN_GopPaletteEntry_t g_astRgnGopPlaletteEntry[MI_RGN_MAX_PALETTE_TABLE_NUM];

static MI_U32 _MI_RGN_OSD_ResetOsdInfo(void *pData)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U32 u32Ret;

    u32Ret = MI_RGN_DEV_CNT_GET(pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData) | MI_RGN_DEV_POLY_CNT_GET(pstChnPortListHead->pstOsdInfo->stOverlayList.pDevCntData);
    MI_RGN_CONVERT_MODULE_TARGET(0x35, MI_RGN_HEAD_CHNPORT(pstChnPortListHead), eMhalTargetType);
    if (g_stMhalChipCapOps.fpGetGopGwinCnt)
    {
        pstChnPortListHead->pstOsdInfo->bEnableColorKey = g_stMhalChipCapOps.fpIsSupportGopColorkey(eMhalTargetType);
        pstChnPortListHead->pstOsdInfo->u32ColorKeyVal = g_u32ColorKeyMask;
    }
    return u32Ret;
}

static void _MI_RGN_OSD_DestroyOsdInfo(void *pData)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = (MI_RGN_COMMON_ChnPortHeadData_t *)pData;
    MI_U32 i;

    for (i = 0; pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo && i < pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt; i++)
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

static MI_S32 _MI_RGN_OSD_CreateOsdInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_U8 i;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstOsdInfo)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_SUCCESS;
    }
    MI_RGN_CONVERT_MODULE_TARGET(0x69, MI_RGN_HEAD_CHNPORT(pstChnPortListHead), eMhalTargetType);
    if (!g_stMhalChipCapOps.fpGetGopGwinCnt || g_stMhalChipCapOps.fpGetGopGwinCnt(eMhalTargetType) == 0)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    pstChnPortListHead->pstOsdInfo = CamOsMemAlloc(sizeof(MI_RGN_COMMON_OsdInfo_t));
    if (!pstChnPortListHead->pstOsdInfo)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMemset(pstChnPortListHead->pstOsdInfo, 0, sizeof(MI_RGN_COMMON_OsdInfo_t));
    pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    pstOsdInfo->u8GopHwGwinCnt = g_stMhalChipCapOps.fpGetGopGwinCnt(eMhalTargetType);
    pstOsdInfo->bGopSupportDiffFmt = g_stMhalChipCapOps.fpIsSupportGopDiffFmt(eMhalTargetType);
    if (!pstOsdInfo->bGopSupportDiffFmt)
    {
        pstOsdInfo->eGopCommonPixelFmt = E_MI_RGN_PIXEL_FORMAT_MAX;
    }
    pstOsdInfo->stOverlayList.pDevCntData = CamOsMemAlloc(sizeof(MI_RGN_HAL_DevCntData_t));
    if (!pstOsdInfo->stOverlayList.pDevCntData)
    {
        goto EXIT_FREE;
    }
    CamOsMemset(pstOsdInfo->stOverlayList.pDevCntData, 0, sizeof(MI_RGN_HAL_DevCntData_t));
    ((MI_RGN_HAL_DevCntData_t *)pstOsdInfo->stOverlayList.pDevCntData)->u32MaxCnt = MI_RGN_OSD_CNT_MAX;
    pstOsdInfo->stOverlayList.pPaletteEntry = g_astRgnGopPlaletteEntry;
    pstOsdInfo->stOverlayList.u32PaletteNum = MI_RGN_MAX_PALETTE_TABLE_NUM;
    pstOsdInfo->bEnableColorKey = g_stMhalChipCapOps.fpIsSupportGopColorkey(eMhalTargetType);
    pstOsdInfo->u32ColorKeyVal = g_u32ColorKeyMask;
    pstOsdInfo->bOverlay = g_bSupportOsdBlending;
    pstOsdInfo->pastGwinInfo = CamOsMemAlloc(pstOsdInfo->u8GopHwGwinCnt * sizeof(MI_RGN_HAL_GwinInfo_t));
    if (!pstOsdInfo->pastGwinInfo)
    {
        goto EXIT_FREE;
    }
    CamOsMemset(pstOsdInfo->pastGwinInfo, 0, pstOsdInfo->u8GopHwGwinCnt * sizeof(MI_RGN_HAL_GwinInfo_t));
    pstOsdInfo->stOsdChnPortSwBufInfo.u8Num = pstOsdInfo->u8GopHwGwinCnt;
    pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo = CamOsMemAlloc(pstOsdInfo->u8GopHwGwinCnt * sizeof(MI_RGN_COMBINE_SwBufInfo_t));
    if (!pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo)
    {
        goto EXIT_FREE;
    }
    CamOsMemset(pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo, 0, pstOsdInfo->u8GopHwGwinCnt * sizeof(MI_RGN_COMBINE_SwBufInfo_t));
    for (i = 0; i < pstOsdInfo->u8GopHwGwinCnt; i++)
    {
        pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd = MI_RGN_BUFQ_CreateBufListHead(i, 1, 0xffff);
        if (!pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd)
        {
            goto EXIT_FREE;
        }
    }
    CAM_OS_INIT_LIST_HEAD(&pstOsdInfo->stOverlayList.stChnPortList);
    pstOsdInfo->stOsdChnPortSwBufInfo.eState = E_MI_RGN_STATE_HW_MODE;
    pstOsdInfo->pstDebugInfo = &pstChnPortListHead->stDebugInfo;
    pstChnPortListHead->stOsdInfoOps.fpReset = _MI_RGN_OSD_ResetOsdInfo;
    pstChnPortListHead->stOsdInfoOps.fpDestroy = _MI_RGN_OSD_DestroyOsdInfo;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_SUCCESS;

EXIT_FREE:
    _MI_RGN_OSD_DestroyOsdInfo(pstChnPortListHead);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return MI_ERR_RGN_NOMEM;
}

static MI_S32 _MI_RGN_OSD_WindowGetPalette(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_U32 i;

    MI_RGN_CHECK_POINTER_RET(0xa8, pstPaletteTable, MI_ERR_RGN_NULL_PTR);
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
    MI_BUG_ON(0xb9, pstHashMapHead == NULL);
    CamOsMutexLock(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
    if (pstHashMapHead->stChnPortHeadData.pstOsdInfo)
    {
        pstHashMapHead->stChnPortHeadData.pstOsdInfo->bUpdatePalette = TRUE;
    }
    CamOsMutexUnlock(&pstHashMapHead->stChnPortHeadData.gstBlankinglock);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_WindowSetPalette(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_U32 i;

    MI_RGN_CHECK_POINTER_RET(0xcd, pstPaletteTable, MI_ERR_RGN_NULL_PTR);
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
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo;
    MI_RGN_COMBINE_InitData_t stInitData = {0};

    pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    if (!(pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_REBUILD))
    {
        return MI_SUCCESS;
    }
    stInitData.eType = E_MI_RGN_COMBINE_TYPE_FRONT_BUF;
    stInitData.pstChnPortMutex = &pstChnPortListHead->gstBlankinglock;
    stInitData.pstListHead = &pstOsdInfo->stOverlayList.stChnPortList;
    stInitData.stChnPort = *MI_RGN_HEAD_CHNPORT(pstChnPortListHead);
    stInitData.stFrontBufInitData.u16FbUseCnt = pstOsdInfo->u16FbUseCnt;
    stInitData.stFrontBufInitData.u32OsdCnt = MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData);
    stInitData.stFrontBufInitData.bOverlay = pstOsdInfo->bOverlay;
    stInitData.stFrontBufInitData.u8HwGwinCnt = pstOsdInfo->u8GopHwGwinCnt;
    return MI_RGN_COMBINE_Start(&stInitData, &pstOsdInfo->stOsdChnPortSwBufInfo);
}

static MI_S32 _MI_RGN_OSD_BufFlip(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead)
{
    MI_S32 s32Ret;

    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (!pstChnPortListHead->pstOsdInfo->bFlipOsdBuf)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_SUCCESS;
    }
    s32Ret = _MI_RGN_OSD_RebuildFrontBuffer(pstChnPortListHead);
    if (s32Ret)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32Ret;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    MI_RGN_COMBINE_FlushWork(&pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_CheckAttachPara(MI_RGN_COMMON_OsdInfo_t *pstOsdInfo, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    if (pstChnAttr->bShow == TRUE)
    {
        if (MI_RGN_DEV_CNT_IS_FULL(pstOsdInfo->stOverlayList.pDevCntData))
        {
            DBG_EXIT_ERR(0x122, "Osd is full.\n");
            return MI_ERR_RGN_NOT_SUPPORT;
        }
        if (!pstOsdInfo->bGopSupportDiffFmt && MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData)
            && pstOsdInfo->eGopCommonPixelFmt != pstChnPortListData->stRgnAttr.stOsdInitParam.ePixelFmt)
        {
            DBG_EXIT_ERR(0x12a, "Unsupport diff pixel format osd in this channel.\n");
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
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x140, "Get ch port List fail.\n");
        return s32Ret;
    }
    MI_RGN_COMMON_WindowWaitForBufferReady(pstChnPortListHead, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    if (pstChnPortListData->stAttachedChnPortPara.bShow == TRUE)
    {
        MI_RGN_DEV_CNT_DEC(pstOsdInfo->stOverlayList.pDevCntData);
    }
    s32Ret = _MI_RGN_OSD_CheckAttachPara(pstChnPortListHead->pstOsdInfo, pstChnPortListData, pstChnAttr);
    if (s32Ret)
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
        MI_RGN_STATE_TO_REBUILD(0x166, pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        if (pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD)
        {
            MI_RGN_STATE_CHECKOUT(0x169, pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_FREEZE);
        }
    }
    else if (MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData) + pstChnPortListHead->pstOsdInfo->u16FbUseCnt > pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt || MI_RGN_COMBINE_CheckBlend(pstOsdInfo->bOverlay, &pstOsdInfo->stOverlayList.stChnPortList))
    {
        MI_RGN_STATE_TO_REBUILD(0x172, pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        if (pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD)
        {
            MI_RGN_STATE_CHECKOUT(0x175, pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_FREEZE);
        }
    }
    if (pstChnPortListData->pstSwBufInfo)
    {
        pstChnPortListData->pstSwBufInfo->stSwGwinInfo.bUpdate |= TRUE;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_OSD_BufFlip(pstChnPortListHead);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_WindowDestroy(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo;
    MI_RGN_COMMON_ChnPortAttachListHead_t *pstOverlayList;
    MI_RGN_COMBINE_ChnPortListData_t *pstPos;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x193, "Get ch port List fail.\n");
        return s32Ret;
    }
    MI_RGN_COMMON_WindowWaitForBufferReady(pstChnPortListHead, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    pstOverlayList = &pstOsdInfo->stOverlayList;
    if (!pstChnPortListData->pstSwBufInfo)
    {
        pstChnPortListData->pstBufLhd->stBufListOps.fpDecHwRef(pstChnPortListData->pstBufLhd);
    }
    if (!(pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HW_MODE) || MI_RGN_COMBINE_CheckBlend(pstOsdInfo->bOverlay, &pstOverlayList->stChnPortList))
    {
        if ((pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD) && !CAM_OS_LIST_EMPTY(&pstChnPortListData->pstBufLhd->stUserBufList))
        {
            CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstOverlayList->stChnPortList, stChnPortList)
            {
                if (pstPos != pstChnPortListData && !CAM_OS_LIST_EMPTY(&pstPos->pstBufLhd->stUserBufList))
                {
                    goto CHECKOUT;
                }
            }
            MI_RGN_STATE_UNHOLD(0x1b9, pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        }
CHECKOUT:
        MI_RGN_STATE_TO_REBUILD(0x1bd, pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        if (pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD)
        {
            MI_RGN_STATE_CHECKOUT(0x1c0, pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_FREEZE);
        }
    }
    if (pstChnPortListData->stAttachedChnPortPara.bShow == TRUE)
    {
        MI_RGN_DEV_CNT_DEC(pstOverlayList->pDevCntData);
    }
    MI_RGN_BUFQ_DestroyBufListHead(pstChnPortListData->pstBufLhd);
    CAM_OS_LIST_DEL(&pstChnPortListData->stChnPortList);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_OSD_BufFlip(pstChnPortListHead);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_RewindFrontBufferInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd)
{
    mi_rgn_BufListData_t *pstBufLd = NULL;
    MI_RGN_PASS_BufToRefCntListData_t *pstLastBufToRefCntLd;
    MI_S32 s32Ret;
    MI_U8 i;

    s32Ret = pstChnPortListHead->stPassBufManager.stBufManagerOps.fpGetRewindBufToRefCntLd(&pstChnPortListHead->stPassBufManager, pstBufToRefCntLd, &pstLastBufToRefCntLd);
    if (s32Ret)
    {
        return MI_ERR_RGN_NOBUF;
    }
    for (i = 0; i < pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt; i++)
    {
        if (pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront.bBufSetbyFb)
        {
            continue;
        }
        if (!pstLastBufToRefCntLd->astBuf[i].pstBufLhd)
        {
            pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront.bShow = FALSE;
            continue;
        }
        if (pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].u8UpdateOsdCnt > 1)
        {
            if (MI_RGN_PASS_RewindBufToRefCnt(pstBufToRefCntLd, i, pstLastBufToRefCntLd, FALSE))
            {
                pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront.bShow = FALSE;
                continue;
            }
            pstBufLd = pstLastBufToRefCntLd->astBuf[i].pstBufLd;
        }
        else
        {
            MI_RGN_PASS_HoldOnBufToRefCnt(pstBufToRefCntLd, i, pstLastBufToRefCntLd->astBuf[i].pstBufLhd, FALSE, &pstBufLd);
            if (!pstBufLd)
            {
                pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront.bShow = FALSE;
                continue;
            }
        }
        pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront.stBufInfo = pstBufLd->stBufInfo;
    }
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_UpdateFrontBufferInfo(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd)
{
    mi_rgn_BufListData_t *pstBufLd = NULL;
    struct CamOsListHead_t stFrontListHead;
    MI_RGN_OSD_FrontListData_t astFrontLd[MI_RGN_OSD_GWIN_MAX];
    MI_BOOL abSwBufUsed[MI_RGN_OSD_GWIN_MAX];
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLd;
    MI_RGN_OSD_FrontListData_t *pstFrontLd;
    MI_S8 i = 0;

    CamOsMemset(astFrontLd, 0, sizeof(astFrontLd));
    CamOsMemset(abSwBufUsed, 0, sizeof(abSwBufUsed));
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortLd, &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList, stChnPortList)
    {
        if (i + pstChnPortListHead->pstOsdInfo->u16FbUseCnt >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
        {
            break;
        }
        pstBufLd = NULL;
        if (pstChnPortLd->pstSwBufInfo)
        {
            if (!abSwBufUsed[pstChnPortLd->pstSwBufInfo - pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo]
                && pstChnPortLd->pstSwBufInfo->stSwGwinInfo.bShow == TRUE)
            {
                astFrontLd[i].stFront.bShow = TRUE;
                astFrontLd[i].stFront.stOsdAlphaAttr = pstChnPortLd->pstSwBufInfo->stSwGwinInfo.stOsdAlphaAttr;
                astFrontLd[i].stFront.stPoint = pstChnPortLd->pstSwBufInfo->stSwGwinInfo.stPoint;
                astFrontLd[i].stFront.u8PaletteIdx = 0;
                astFrontLd[i].u32Layer = 0;
                astFrontLd[i].u8UpdateMultiListCnt = CamOsAtomicRead(&pstChnPortLd->pstSwBufInfo->pstBufLhd->stBufCnt);
                astFrontLd[i].u8UpdateOsdCnt = pstChnPortLd->pstSwBufInfo->stSwGwinInfo.u8OsdCnt;
                astFrontLd[i].pstBufLhd = pstChnPortLd->pstSwBufInfo->pstBufLhd;
                abSwBufUsed[pstChnPortLd->pstSwBufInfo - pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo] = TRUE;
                i++;
            }
        }
        else if (pstChnPortLd->stAttachedChnPortPara.bShow == TRUE)
        {
            astFrontLd[i].stFront.bShow = TRUE;
            astFrontLd[i].stFront.stOsdAlphaAttr = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stOsdAlphaAttr;
            astFrontLd[i].stFront.u8PaletteIdx = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.u8PaletteIdx;
            astFrontLd[i].stFront.stPoint = pstChnPortLd->stAttachedChnPortPara.stOsdChnPort.stPoint;
            astFrontLd[i].u32Layer = pstChnPortLd->stAttachedChnPortPara.u32Layer;
            astFrontLd[i].u8UpdateMultiListCnt = 0;
            astFrontLd[i].u8UpdateOsdCnt = 1;
            astFrontLd[i].pstBufLhd = pstChnPortLd->pstBufLhd;
            i++;
        }
    }
    CAM_OS_INIT_LIST_HEAD(&stFrontListHead);
    for (i = i - 1; i >= 0; i--)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstFrontLd, &stFrontListHead, stFrontList)
        {
            if (pstFrontLd->u32Layer < astFrontLd[i].u32Layer)
            {
                break;
            }
        }
        CAM_OS_LIST_ADD_TAIL(&astFrontLd[i].stFrontList, &pstFrontLd->stFrontList);
    }
    i = 0;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstFrontLd, &stFrontListHead, stFrontList)
    {
        while (i < pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt && pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront.bBufSetbyFb)
        {
            i++;
        }
        if (i >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
        {
            break;
        }
        MI_RGN_PASS_HoldOnBufToRefCnt(pstBufToRefCntLd, i, pstFrontLd->pstBufLhd, FALSE, &pstBufLd);
        if (pstBufLd)
        {
            pstFrontLd->stFront.stBufInfo = pstBufLd->stBufInfo;
            pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].stFront = pstFrontLd->stFront;
            pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].u8UpdateMultiListCnt = pstFrontLd->u8UpdateMultiListCnt;
            pstChnPortListHead->pstOsdInfo->pastGwinInfo[i].u8UpdateOsdCnt = pstFrontLd->u8UpdateOsdCnt;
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
    if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & (E_MI_RGN_STATE_REBUILD | E_MI_RGN_STATE_DRAW_WORK | E_MI_RGN_STATE_FREEZE))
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

static MI_S32 _MI_RGN_OSD_HalConfigGop(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MI_BOOL *pbUseGwin)
{
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    void *pGopHalIns = pstOsdInfo->pGopHalIns;
    MI_U32 u32GwinId = 0;
    MI_U8 i;

    if (pstCmdInfo->stChnPortAttr.bEnable && (MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData) || pstOsdInfo->u16FbUseCnt))
    {
        MI_RGN_HAL_SetResolution(&pstCmdInfo->stChnPortAttr.stScreenSize, pGopHalIns);
        MI_RGN_HAL_SetGopBaseWin(&pstCmdInfo->stChnPortAttr.stScreenSize, pGopHalIns);
        MI_RGN_HAL_SetGopEncMode(pstCmdInfo, pGopHalIns);
        if (pstOsdInfo->bUpdatePalette && (MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData) || pstOsdInfo->u16FbUseCnt))
        {
            MI_RGN_HAL_GopSetPalette(pstOsdInfo->stOverlayList.pPaletteEntry, pstOsdInfo->stOverlayList.u32PaletteNum, pGopHalIns);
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
                *pbUseGwin |= TRUE;
                u32GwinId++;
            }
        }
    }
    MI_RGN_HAL_DisableGopGwin(u32GwinId, pstOsdInfo->u8GopHwGwinCnt, pGopHalIns);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_HalGopUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, MI_BOOL *pbUseGwin)
{
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    MHAL_RGN_TargetType_e eMhalTargetType;
    void *pGopHalIns = NULL;

    if (!pstChnPortListHead->abMaskRgn[E_MI_RGN_TYPE_OSD] && pstOsdInfo
        && (MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData) || pstOsdInfo->u16FbUseCnt || pstCmdInfo->stChnPortAttr.bForceUpdate))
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
        _MI_RGN_OSD_HalConfigGop(pstChnPortListHead, pstCmdInfo, pbUseGwin);
        MI_RGN_HAL_Process(pstCmdqInt, pstOsdInfo->pGopHalIns);
    }
    else
    {
        MI_RGN_HAL_GetWeakInstance(pstCmdInfo->stChnPortAttr.enType, pstCmdInfo->stChnPortAttr.s32ProcessSourceId, E_MHAL_RGN_DEV_TYPE_GOP, &pGopHalIns);
        if (pGopHalIns)
        {
            MI_RGN_CONVERT_TARGET_TYPE(pstCmdInfo->stChnPortAttr.enType, eMhalTargetType);
            if (g_stMhalChipCapOps.fpGetGopGwinCnt && g_stMhalChipCapOps.fpGetGopGwinCnt(eMhalTargetType))
            {
                MI_RGN_HAL_DisableGopGwin(0, g_stMhalChipCapOps.fpGetGopGwinCnt(eMhalTargetType), pGopHalIns);
                MI_RGN_HAL_Process(pstCmdqInt, pGopHalIns);
            }
            MI_RGN_HAL_Deactive(pGopHalIns);
            if (pstOsdInfo && pstOsdInfo->pGopHalIns)
            {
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
    MI_RGN_COMBINE_ChnPortListData_t *pstPos;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x336, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & (E_MI_RGN_STATE_SW_MODE | E_MI_RGN_STATE_FREEZE))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList, stChnPortList)
        {
            if (pstPos != pstChnPortListData && !CAM_OS_LIST_EMPTY(&pstPos->pstBufLhd->stUserBufList))
            {
                goto EXIT;
            }
        }
        MI_RGN_STATE_UNHOLD(0x34e, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        MI_RGN_STATE_TO_REBUILD(0x34f, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
    }
    else
    {
        MI_RGN_STATE_CHECKOUT(0x354, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_HW_MODE);
    }

EXIT:
    if (pstChnPortListData->pstSwBufInfo)
    {
        pstChnPortListData->pstSwBufInfo->stSwGwinInfo.bUpdate |= TRUE;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_OSD_BufFlip(pstChnPortListHead);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_WindowHoldFrontBuffer(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x36e, "Get ch port List fail.\n");
        return s32Ret;
    }
    MI_RGN_COMMON_WindowWaitForBufferReady(pstChnPortListHead, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HW_MODE)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return s32Ret;
    }
    if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_ERR(0x37f, "This path has a OSD getcanvas already.\n");
        DBG_WRN(0x380, "One path only one OSD getcanvas if OSD count more than GWIN count.\n");
        return MI_ERR_RGN_EXIST;
    }
    MI_RGN_STATE_HOLD(0x384, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_WindowUnholdFrontBuffer(MI_RGN_WIN_HANDLER hHandle)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData = (MI_RGN_COMBINE_ChnPortListData_t *)hHandle;
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_COMBINE_ChnPortListData_t *pstPos;
    MI_S32 s32Ret;

    s32Ret = MI_RGN_COMMON_GetChnPortListHead(&pstChnPortListData->stAttachedChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x399, "Get ch port List fail.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (!CAM_OS_LIST_EMPTY(&pstChnPortListData->pstBufLhd->stUserBufList))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList, stChnPortList)
        {
            if (pstPos != pstChnPortListData && !CAM_OS_LIST_EMPTY(&pstPos->pstBufLhd->stUserBufList))
            {
                goto EXIT;
            }
        }
        MI_RGN_STATE_UNHOLD(0x3ad, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_FREEZE)
        {
            MI_RGN_STATE_TO_REBUILD(0x3b1, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        }
    }

EXIT:
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_GetFrontBufferInfo(MI_U8 idx, MI_RGN_ChnPort_t *pstChnPort, mi_rgn_BufInfo_t *pstFrontBufInfo, MI_RGN_Point_t *pstPoint, MI_BOOL *bShow, MI_RGN_OsdAlphaAttr_t *pstOsdAlphaAttr, MI_U8 *pu8PaletteIdx, MI_U8 *pu8MulListCnt, MI_U8 *pu8OsdCnt)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_HAL_GwinInfo_t *pstGwinInfo;
    MI_S32 s32Ret;

    MI_BUG_ON(0x3c5, pstChnPort == NULL);
    MI_BUG_ON(0x3c6, pstFrontBufInfo == NULL);
    MI_BUG_ON(0x3c7, pstPoint == NULL);
    MI_BUG_ON(0x3c8, bShow == NULL);
    MI_BUG_ON(0x3c9, pstOsdAlphaAttr == NULL);
    MI_BUG_ON(0x3ca, pu8PaletteIdx == NULL);
    MI_BUG_ON(0x3cb, pu8MulListCnt == NULL);
    MI_BUG_ON(0x3cc, pu8OsdCnt == NULL);
    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x3d1, "Get ch port List fail.\n");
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
        DBG_EXIT_ERR(0x3d9, "Index illegal.\n");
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
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_SetDispOnOff(MI_RGN_ChnPort_t *pstChnPort, MI_U8 u8Idx, MI_BOOL bOff)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32Ret;

    MI_BUG_ON(0x3ef, pstChnPort == NULL);
    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x3f3, "Get ch port List fail.\n");
        return s32Ret;
    }
    s32Ret = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x3f9, "Unsupport OSD.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (u8Idx >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_ERR(0x401, "Idx error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8Idx].bOff = bOff;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_UpdateFrontBuffer(MI_U8 u8Idx, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortPara, mi_rgn_BufInfo_t *pstFrontBufInfo)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_RGN_HAL_GwinInfo_t *pstGwinInfo;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MHAL_RGN_GopPixelFormat_e eMhalFmt;
    MI_U32 u32Bit;
    MI_S32 s32Ret;

    MI_RGN_CHECK_POINTER_BUG(0x417, pstChnPort);
    MI_RGN_CHECK_POINTER_BUG(0x418, pstChnPortPara);
    MI_RGN_CHECK_POINTER_BUG(0x419, pstFrontBufInfo);
    MI_RGN_OSD_CHECK_RANGE(0x41b, pstFrontBufInfo->stSize.u32Height, 1, MI_RGN_OSD_FB_HEIGHT_MAX);
    MI_RGN_OSD_CHECK_RANGE(0x41d, pstFrontBufInfo->stSize.u32Width, 1, MI_RGN_OSD_FB_WIDTH_MAX);
    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x424, "Get ch port List fail.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    s32Ret = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x42b, "Unsupport OSD.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (!g_stMhalChipCapOps.fpGetGopPitchAlign)
    {
        DBG_EXIT_ERR(0x432, "Unsupport OSD.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    MI_RGN_OSD_PIXEL_TO_BIT(0x435, pstFrontBufInfo->eFmt, pstFrontBufInfo->stSize.u32Width, u32Bit);
    if (pstFrontBufInfo->u32Stride
        != ((u32Bit + 7) / 8 + g_stMhalChipCapOps.fpGetGopPitchAlign() - 1) / g_stMhalChipCapOps.fpGetGopPitchAlign() * g_stMhalChipCapOps.fpGetGopPitchAlign())
    {
        DBG_EXIT_ERR(0x439, "Frontbuf stride error.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    MI_RGN_OSD_CONVERT_BUF_TO_MHAL_FMT(pstFrontBufInfo->eFmt, eMhalFmt);
    MI_RGN_CONVERT_MODULE_TARGET(0x43e, pstChnPort, eMhalTargetType);
    if (g_stMhalChipCapOps.fpIsSupportGopFmt && !g_stMhalChipCapOps.fpIsSupportGopFmt(eMhalTargetType, eMhalFmt))
    {
        DBG_EXIT_ERR(0x442, "Unsupport osd pixel format.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (u8Idx >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_EXIT_ERR(0x452, "Idx error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pstGwinInfo = &pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8Idx];
    pstGwinInfo->stFront.bShow = pstChnPortPara->bShow;
    pstGwinInfo->stFront.stBufInfo = *pstFrontBufInfo;
    pstGwinInfo->stFront.stOsdAlphaAttr = pstChnPortPara->stOsdChnPort.stOsdAlphaAttr;
    pstGwinInfo->stFront.stPoint = pstChnPortPara->stOsdChnPort.stPoint;
    if (!pstGwinInfo->stFront.bBufSetbyFb)
    {
        CamOsPrintf("%s[%d] u16FbUseCnt:%d\n", __FUNCTION__, 0x45c, pstChnPortListHead->pstOsdInfo->u16FbUseCnt);
        pstChnPortListHead->pstOsdInfo->u16FbUseCnt++;
        pstGwinInfo->stFront.bBufSetbyFb = TRUE;
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_ClearFrontBuffer(MI_U8 u8Idx, MI_RGN_ChnPort_t *pstChnPort)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32Ret;

    MI_RGN_CHECK_POINTER_BUG(0x46d, pstChnPort);
    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x472, "Get ch port List fail.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (!pstChnPortListHead->pstOsdInfo)
    {
        DBG_EXIT_ERR(0x476, "Not support OSD.\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (u8Idx >= pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        DBG_EXIT_ERR(0x47d, "Idx error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8Idx].stFront.bBufSetbyFb)
    {
        pstChnPortListHead->pstOsdInfo->u16FbUseCnt--;
        CamOsMemset(&pstChnPortListHead->pstOsdInfo->pastGwinInfo[u8Idx].stFront, 0, sizeof(MI_RGN_HAL_FrontBufInfo_t));
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_SetColorKey(MI_RGN_ChnPort_t *pstChnPort, MI_BOOL bEn, MI_U32 u32ColorKey)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MHAL_RGN_TargetType_e eMhalTargetType;
    MI_S32 s32Ret;

    MI_RGN_CHECK_POINTER_BUG(0x493, pstChnPort);
    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x497, "Get ch port List fail.\n");
        return s32Ret;
    }
    s32Ret = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x49d, "Unsupport OSD.\n");
        return s32Ret;
    }
    MI_RGN_CONVERT_MODULE_TARGET(0x4a1, pstChnPort, eMhalTargetType);
    if (!g_stMhalChipCapOps.fpIsSupportGopColorkey(eMhalTargetType))
    {
        DBG_ERR(0x4a4, "ModId %d not support colorkey\n", pstChnPort->eModId);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstChnPortListHead->pstOsdInfo->bEnableColorKey = bEn;
    pstChnPortListHead->pstOsdInfo->u32ColorKeyVal = u32ColorKey;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_WindowSetRealtimeFilp(MI_RGN_ChnPort_t *pstChnPort, MI_BOOL bOnOff)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32Ret;

    MI_BUG_ON(0x4b8, pstChnPort == NULL);
    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x4bc, "Get ch port List fail.\n");
        return s32Ret;
    }
    s32Ret = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x4c2, "Unsupport OSD.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstChnPortListHead->pstOsdInfo->bFlipOsdBuf = bOnOff;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_SetMaxCanvasNum(MI_RGN_ChnPort_t *pstChnPort, MI_U16 u16LimitNum)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    mi_rgn_BufListHeadData_t *pstBufLhd;
    MI_S32 s32Ret;
    MI_U8 i;

    MI_BUG_ON(0x4d4, pstChnPort == NULL);
    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x4d8, "Get ch port List fail.\n");
        return s32Ret;
    }
    s32Ret = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x4de, "Unsupport OSD.\n");
        return s32Ret;
    }
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    for (i = 0; i < pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt; i++)
    {
        pstBufLhd = pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd;
        s32Ret = pstBufLhd->stBufListOps.fpLimitBufNum(pstBufLhd, u16LimitNum);
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_SetOverlayBlending(MI_RGN_ChnPort_t *pstChnPort, MI_BOOL bSupport)
{
    MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead = NULL;
    MI_S32 s32Ret;

    MI_BUG_ON(0x4f4, pstChnPort == NULL);
    s32Ret = MI_RGN_COMMON_GetChnPortListHead(pstChnPort, &pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x4f8, "Get ch port List fail.\n");
        return s32Ret;
    }
    s32Ret = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x4fe, "Unsupport OSD.\n");
        return s32Ret;
    }
    MI_RGN_COMMON_WindowWaitForBufferReady(pstChnPortListHead, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    if (pstChnPortListHead->pstOsdInfo->bOverlay != bSupport)
    {
        pstChnPortListHead->pstOsdInfo->bOverlay = bSupport;
        MI_RGN_STATE_TO_REBUILD(0x508, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
    }
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_OSD_BufFlip(pstChnPortListHead);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_WindowCreate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_COMBINE_ChnPortListData_t *pstChnPortListData, mi_rgn_BufListHeadData_t *pstBufLhd)
{
    MI_RGN_COMMON_OsdInfo_t *pstOsdInfo;
    MI_RGN_COMBINE_ChnPortListData_t *pstPos;
    MI_BOOL abPixelFmt[E_MI_RGN_PIXEL_FORMAT_MAX] = {0};
    MI_U8 u8FmtCnt = 0;
    MI_U32 u32OsdCnt;
    MI_S32 s32Ret;
    MI_U8 i;

    s32Ret = _MI_RGN_OSD_CreateOsdInfo(pstChnPortListHead);
    if (s32Ret)
    {
        DBG_EXIT_ERR(0x521, "Unsupport OSD.\n");
        return s32Ret;
    }
    MI_RGN_COMMON_WindowWaitForBufferReady(pstChnPortListHead, &pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo);
    CamOsMutexLock(&pstChnPortListHead->gstBlankinglock);
    pstOsdInfo = pstChnPortListHead->pstOsdInfo;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstOsdInfo->stOverlayList.stChnPortList, stChnPortList)
    {
        abPixelFmt[pstPos->stRgnAttr.stOsdInitParam.ePixelFmt] = TRUE;
    }
    abPixelFmt[pstChnPortListData->stRgnAttr.stOsdInitParam.ePixelFmt] = TRUE;
    for (i = 0; i < E_MI_RGN_PIXEL_FORMAT_MAX; i++)
    {
        if (abPixelFmt[i] == TRUE)
        {
            u8FmtCnt++;
        }
    }
    if (pstOsdInfo->u8GopHwGwinCnt < u8FmtCnt)
    {
        DBG_EXIT_ERR(0x544, "PixelFormat Cnt %d > Gwin Cnt %d Please check param\n", u8FmtCnt, pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt);
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    s32Ret = _MI_RGN_OSD_CheckAttachPara(pstOsdInfo, pstChnPortListData, &pstChnPortListData->stAttachedChnPortPara);
    if (s32Ret)
    {
        CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pstChnPortListHead->pstOsdInfo->eGopCommonPixelFmt = pstChnPortListData->stRgnAttr.stOsdInitParam.ePixelFmt;
    pstBufLhd->stBufListOps.fpIncHwRef(pstBufLhd);
    CAM_OS_LIST_ADD_TAIL(&pstChnPortListData->stChnPortList, &pstOsdInfo->stOverlayList.stChnPortList);
    u32OsdCnt = MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData);
    pstChnPortListData->u8Id = u32OsdCnt;
    pstChnPortListData->pstBufLhd = MI_RGN_BUFQ_MoveBufListHead(pstChnPortListData->pstBufLhd, pstBufLhd);
    pstChnPortListData->pstSwBufInfo = NULL;
    if (MI_RGN_DEV_CNT_GET(pstOsdInfo->stOverlayList.pDevCntData) + pstChnPortListHead->pstOsdInfo->u16FbUseCnt > pstChnPortListHead->pstOsdInfo->u8GopHwGwinCnt
        || MI_RGN_COMBINE_CheckBlend(pstChnPortListHead->pstOsdInfo->bOverlay, &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList))
    {
        MI_RGN_STATE_TO_REBUILD(0x55e, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState);
        if (pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState & E_MI_RGN_STATE_HOLD)
        {
            MI_RGN_STATE_CHECKOUT(0x561, pstChnPortListHead->pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_FREEZE);
        }
    }
    pstChnPortListData->stFpOps.fpSetAttr = _MI_RGN_OSD_WindowSetAttr;
    pstChnPortListData->stFpOps.fpDestroy = _MI_RGN_OSD_WindowDestroy;
    CamOsMutexUnlock(&pstChnPortListHead->gstBlankinglock);
    _MI_RGN_OSD_BufFlip(pstChnPortListHead);
    return s32Ret;
}

static MI_S32 _MI_RGN_OSD_WindowUpdate(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt, MI_BOOL *pbUseGwin)
{
    if (!MI_RGN_HAL_CheckInstanceExist(pstCmdInfo->stChnPortAttr.enType, E_MHAL_RGN_DEV_TYPE_GOP))
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    _MI_RGN_OSD_TryUpdateFrontBufferInfo(pstChnPortListHead, pstBufToRefCntLd);
    _MI_RGN_OSD_HalGopUpdate(pstChnPortListHead, pstCmdInfo, pstCmdqInt, pbUseGwin);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_OSD_WindowDone(MI_RGN_COMMON_ChnPortHeadData_t *pstChnPortListHead, MI_RGN_PASS_BufToRefCntListData_t *pstBufToRefCntLd, mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MI_BOOL bGiveUp)
{
    MI_RGN_COMBINE_ChnPortListData_t *pstChnPortLd;
    MI_U8 i = 0;

    if (!MI_RGN_HAL_CheckInstanceExist(pstCmdInfo->stChnPortAttr.enType, E_MHAL_RGN_DEV_TYPE_GOP) || !pstChnPortListHead->pstOsdInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (bGiveUp)
    {
        for (i = 0; i < MI_RGN_OSD_GWIN_MAX; i++)
        {
            MI_RGN_PASS_GiveUpBufToRefCnt(pstBufToRefCntLd, i);
        }
    }
    _MI_RGN_OSD_RebuildFrontBuffer(pstChnPortListHead);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstChnPortLd, &pstChnPortListHead->pstOsdInfo->stOverlayList.stChnPortList, stChnPortList)
    {
        pstChnPortLd->u8Id = i++;
    }
    return MI_SUCCESS;
}

static void _MI_RGN_OSD_DisableHalAll(MI_RGN_COMMON_OsdInfo_t *pstOsdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    if (pstOsdInfo && pstOsdInfo->pGopHalIns)
    {
        MI_RGN_HAL_Active(pstOsdInfo->pGopHalIns);
        MI_RGN_HAL_DisableGopGwin(0, pstOsdInfo->u8GopHwGwinCnt, pstOsdInfo->pGopHalIns);
        MI_RGN_HAL_Process(pstCmdqInt, pstOsdInfo->pGopHalIns);
        MI_RGN_HAL_Deactive(pstOsdInfo->pGopHalIns);
    }
}

static MI_S32 _MI_RGN_OSD_BufDeinit(MI_RGN_COMMON_OsdInfo_t *pstOsdInfo)
{
    MI_U8 i;

    if (!pstOsdInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    MI_RGN_STATE_CHECKOUT(0x5b0, pstOsdInfo->stOsdChnPortSwBufInfo.eState, E_MI_RGN_STATE_REBUILD, E_MI_RGN_STATE_HW_MODE);
    pstOsdInfo->stOsdChnPortSwBufInfo.u32RewindCnt = 0;
    for (i = 0; i < pstOsdInfo->u8GopHwGwinCnt; i++)
    {
        pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd->stBufListOps.fpDestroyUnusedBuf(pstOsdInfo->stOsdChnPortSwBufInfo.pastSwBufInfo[i].pstBufLhd);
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

static MI_S32 _MI_RGN_OSD_PassDeinit(MI_RGN_COMMON_OsdInfo_t *pstOsdInfo, mi_rgn_ProcessCmdInfo_t *pstCmdInfo)
{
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

void MI_RGN_OSD_SetEnv(MI_RGN_OSD_Ops_t *pstOps)
{
    pstOps->fpWindowUpdate = _MI_RGN_OSD_WindowUpdate;
    pstOps->fpWindowDone = _MI_RGN_OSD_WindowDone;
    pstOps->fpWindowCreate = _MI_RGN_OSD_WindowCreate;
    pstOps->fpDisableHalAll = _MI_RGN_OSD_DisableHalAll;
    pstOps->fpBufDeinit = _MI_RGN_OSD_BufDeinit;
    pstOps->fpPassDeinit = _MI_RGN_OSD_PassDeinit;
    pstOps->fpGetInstance = _MI_RGN_OSD_GetInstance;
}
