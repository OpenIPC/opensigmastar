#include "mi_rgn_impl.h"
#include "mhal_rgn_internal.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "mi_sys_internal.h"
#include "mhal_cmdq.h"
#include "cam_os_util.h"
#include "cam_os_util_list.h"
#include "cam_os_wrapper.h"
#include "mhal_rgn_datatype.h"
#include "mi_common_datatype.h"
#include "mi_rgn_bufq.h"
#include "mi_rgn_common.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_drv.h"
#include "mi_rgn_hal.h"
#include "mi_rgn_sys.h"
#include "mi_sys_datatype.h"
#include "rgn_macros.h"

#define MI_RGN_IMPL_CHECK_RANGE(line, para, min, max)                                                       \
    do                                                                                                      \
    {                                                                                                       \
        if ((para) < (min) || (para) > (max))                                                               \
        {                                                                                                   \
            DBG_EXIT_ERR(line, " parameter is out of range.[MIN %d MAX %d PARA %d]\n", min, max, para);     \
            return MI_ERR_RGN_ILLEGAL_PARAM;                                                                \
        }                                                                                                   \
    } while (0)

#define MI_RGN_IMPL_CHECK_HANDLE(line, hHandle)                \
    do                                                         \
    {                                                          \
        if ((hHandle) >= MI_RGN_MAX_HANDLE)                    \
        {                                                      \
            DBG_EXIT_ERR(line, "Handle num out of range.\n");  \
            return MI_ERR_RGN_INVALID_HANDLE;                  \
        }                                                      \
    } while (0)

#define MI_RGN_IMPL_CHECK_INIT(line)                                                    \
    do                                                                                  \
    {                                                                                   \
        if (!g_stRegionList.bUsrInitFlag)                                               \
        {                                                                               \
            DBG_EXIT_ERR(line, "RGN did not init\n");                                   \
            return MI_ERR_RGN_NOTREADY;                                                 \
        }                                                                               \
    } while (0)

#define MI_RGN_IMPL_BUF_FMT_TO_BIT(line, fmt, pixel, bit) \
    do                                                    \
    {                                                     \
        switch (fmt)                                      \
        {                                                 \
            case E_MI_RGN_BUF_FMT_ARGB1555:               \
            case E_MI_RGN_BUF_FMT_ARGB4444:               \
            case E_MI_RGN_BUF_FMT_RGB565:                 \
                bit = (pixel)*16;                         \
                break;                                    \
            case E_MI_RGN_BUF_FMT_2BPP:                   \
                bit = (pixel)*2;                          \
                break;                                    \
            case E_MI_RGN_BUF_FMT_4BPP:                   \
                bit = (pixel)*4;                          \
                break;                                    \
            case E_MI_RGN_BUF_FMT_8BPP:                   \
                bit = (pixel)*8;                          \
                break;                                    \
            case E_MI_RGN_BUF_FMT_ARGB8888:               \
                bit = (pixel)*32;                         \
                break;                                    \
            default:                                      \
                bit = 0;                                  \
                DBG_ERR(line, "Err format!!\n");          \
                break;                                    \
        }                                                 \
    } while (0)

#define MI_RGN_IMPL_BUF_FMT_TO_PIXEL_FMT(buffmt, fmt) \
    do                                                \
    {                                                 \
        switch (buffmt)                               \
        {                                             \
            case E_MI_RGN_BUF_FMT_ARGB1555:           \
                fmt = E_MI_RGN_PIXEL_FORMAT_ARGB1555; \
                break;                                \
            case E_MI_RGN_BUF_FMT_ARGB4444:           \
                fmt = E_MI_RGN_PIXEL_FORMAT_ARGB4444; \
                break;                                \
            case E_MI_RGN_BUF_FMT_2BPP:               \
                fmt = E_MI_RGN_PIXEL_FORMAT_I2;       \
                break;                                \
            case E_MI_RGN_BUF_FMT_4BPP:               \
                fmt = E_MI_RGN_PIXEL_FORMAT_I4;       \
                break;                                \
            case E_MI_RGN_BUF_FMT_8BPP:               \
                fmt = E_MI_RGN_PIXEL_FORMAT_I8;       \
                break;                                \
            case E_MI_RGN_BUF_FMT_RGB565:             \
                fmt = E_MI_RGN_PIXEL_FORMAT_RGB565;   \
                break;                                \
            case E_MI_RGN_BUF_FMT_ARGB8888:           \
                fmt = E_MI_RGN_PIXEL_FORMAT_ARGB8888; \
                break;                                \
            default:                                  \
                fmt = E_MI_RGN_PIXEL_FORMAT_MAX;      \
                break;                                \
        }                                             \
    } while (0)

#define MI_RGN_IMPL_HOLD_FRONT_BUFFER(pstLd, pstWh, s32ErrorCode, release)                                                    \
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &(pstLd)->handleToWinHandler, handleToWinHandler)                                       \
    {                                                                                                                         \
        if (g_stRegionList.stWinManger.fpHoldFrontBuffer)                                                                     \
        {                                                                                                                     \
            s32ErrorCode = g_stRegionList.stWinManger.fpHoldFrontBuffer(pstWh->hWinHandler);                                  \
            if (s32ErrorCode)                                                                                                 \
            {                                                                                                                 \
                mi_rgn_WindowHandler_t *pos;                                                                                  \
                                                                                                                              \
                CAM_OS_LIST_FOR_EACH_ENTRY(pos, &(pstLd)->handleToWinHandler, handleToWinHandler)                             \
                {                                                                                                             \
                    if (pstWh == pos)                                                                                         \
                    {                                                                                                         \
                        break;                                                                                                \
                    }                                                                                                         \
                    if (g_stRegionList.stWinManger.fpUnholdFrontBuffer)                                                       \
                    {                                                                                                         \
                        g_stRegionList.stWinManger.fpUnholdFrontBuffer(pos->hWinHandler);                                     \
                    }                                                                                                         \
                }                                                                                                             \
                release;                                                                                                      \
                (pstLd)->pstBufListHeadData->pstBufListOps->fpDiscardUserBuf((pstLd)->pstBufListHeadData);                    \
                goto ERROR_CODE;                                                                                              \
            }                                                                                                                 \
        }                                                                                                                     \
    }

struct MI_RGN_IMPL_BufCntData_s
{
    struct CamOsListHead_t listBufCnt;
    MI_U32 u32Line;
    mi_rgn_BufType_e eType;
    MI_U32 u32Size;
    MI_PHY pAddr;
};

typedef struct MI_RGN_IMPL_BufCntData_s MI_RGN_IMPL_BufCntData_t;

CamOsAtomic_t g_atInitDrvRefCnt;
static CamOsAtomic_t g_atImplInitRefCnt;
static CamOsMutex_t gp_stRgnListSem;
static CamOsMutex_t gp_stBufCntSem;
static mi_rgn_BufCntHead_t g_stBufCntHead = {.listBufCnt = CAM_OS_LIST_HEAD_INIT(g_stBufCntHead.listBufCnt)};
static mi_rgn_HandleListHead_t g_stRegionList = {.handleList = CAM_OS_LIST_HEAD_INIT(g_stRegionList.handleList)};
static mi_rgn_DrvCapability_t g_stCapablity;
static mi_rgn_ModRefOpsParam_t g_stRgnModDbgPams;

#define MI_RGN_IMPL_CHECK_ALIGN(line, value, align, pLogString) \
    do                                                          \
    {                                                           \
        if ((value) & ((align)-1))                              \
        {                                                       \
            DBG_EXIT_ERR(line, "Check ALIGN false!\n");         \
            DBG_ERR(line, "%s", pLogString);                    \
            return MI_ERR_RGN_ILLEGAL_PARAM;                    \
        }                                                       \
    } while (0)

static MI_S32 _MI_RGN_IMPL_CheckOsdFmtSize(MI_RGN_PixelFormat_e ePixelFmt, MI_RGN_Size_t *pstSize)
{
    char *pLogString = "Index format need to align up to 1 byte\n";

    if (ePixelFmt >= E_MI_RGN_PIXEL_FORMAT_MAX)
    {
        DBG_ERR(74, "Illegal pixel fmt\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    switch (ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            MI_RGN_IMPL_CHECK_ALIGN(80, pstSize->u32Width, 4, pLogString);
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            MI_RGN_IMPL_CHECK_ALIGN(83, pstSize->u32Width, 2, pLogString);
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckRgnOsdAttr(MI_RGN_OsdInitParam_t *pstOsdInitPara)
{
    MI_RGN_IMPL_CHECK_RANGE(93, pstOsdInitPara->stSize.u32Height, g_stCapablity.u16OsdMinHeight, g_stCapablity.u16OsdMaxHeight);
    MI_RGN_IMPL_CHECK_RANGE(95, pstOsdInitPara->stSize.u32Width, g_stCapablity.u16OsdMinWidth, g_stCapablity.u16OsdMaxWidth);
    return _MI_RGN_IMPL_CheckOsdFmtSize(pstOsdInitPara->ePixelFmt, &pstOsdInitPara->stSize);
}

static MI_S32 _MI_RGN_IMPL_CheckRgnOsdPixelFmt(MI_RGN_PixelFormat_e ePixelFmt, mi_rgn_DrvModTypeCapability_t *pstModTypeCap)
{
    if (!pstModTypeCap->baSupportOsdFmt[(MI_U8)ePixelFmt])
    {
        DBG_ERR(108, "Pixel format does not support\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckRgnOsdPaletteIdx(MI_RGN_PixelFormat_e ePixelFmt, MI_U8 u8PaletteIdx)
{
    switch (ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            if (u8PaletteIdx >= MI_RGN_MAX_PALETTE_TABLE_NUM / 4)
            {
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            if (u8PaletteIdx >= MI_RGN_MAX_PALETTE_TABLE_NUM / 16)
            {
                return MI_ERR_RGN_ILLEGAL_PARAM;
            }
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetHandleListData(MI_RGN_HANDLE hHandle, mi_rgn_HandleListData_t **ppHandleListData)
{
    mi_rgn_HandleListData_t *pstPos;

    *ppHandleListData = NULL;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &g_stRegionList.handleList, handleList)
    {
        if (pstPos->hHandle == hHandle)
        {
            *ppHandleListData = pstPos;
            break;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckBufAttr(mi_rgn_BufInfo_t *pstBufInfo)
{
    MI_RGN_PixelFormat_e ePixelFmt;

    MI_RGN_IMPL_CHECK_RANGE(161, pstBufInfo->stSize.u32Height, g_stCapablity.u16OsdMinHeight, g_stCapablity.u16OsdMaxHeight);
    MI_RGN_IMPL_CHECK_RANGE(163, pstBufInfo->stSize.u32Width, g_stCapablity.u16OsdMinWidth, g_stCapablity.u16OsdMaxWidth);
    MI_RGN_IMPL_BUF_FMT_TO_PIXEL_FMT(pstBufInfo->eFmt, ePixelFmt);
    return _MI_RGN_IMPL_CheckOsdFmtSize(ePixelFmt, &pstBufInfo->stSize);
}

static MI_S32 _MI_RGN_IMPL_CheckMffAttr(MI_RGN_Rect_t *pstRect)
{
    MI_RGN_IMPL_CHECK_RANGE(171, pstRect->u32Height, g_stCapablity.u16MffMinHeight, g_stCapablity.u16MffMaxHeight);
    MI_RGN_IMPL_CHECK_RANGE(173, pstRect->u32Width, g_stCapablity.u16MffMinWidth, g_stCapablity.u16MffMaxWidth);
    MI_RGN_IMPL_CHECK_RANGE(175, pstRect->s32Y, 0, g_stCapablity.u16MffMaxHeight - 1);
    MI_RGN_IMPL_CHECK_RANGE(176, pstRect->s32X, 0, g_stCapablity.u16MffMaxWidth - 1);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckMffLineAttr(MI_RGN_LineChnPortParam_t *pstLineChnPortPara)
{
    MI_RGN_IMPL_CHECK_RANGE(182, pstLineChnPortPara->stPointFrom.s32X, g_stCapablity.s32LineMinPos, g_stCapablity.s32LineMaxPos);
    MI_RGN_IMPL_CHECK_RANGE(184, pstLineChnPortPara->stPointFrom.s32Y, g_stCapablity.s32LineMinPos, g_stCapablity.s32LineMaxPos);
    MI_RGN_IMPL_CHECK_RANGE(186, pstLineChnPortPara->stPointTo.s32X, g_stCapablity.s32LineMinPos, g_stCapablity.s32LineMaxPos);
    MI_RGN_IMPL_CHECK_RANGE(188, pstLineChnPortPara->stPointTo.s32Y, g_stCapablity.s32LineMinPos, g_stCapablity.s32LineMaxPos);
    MI_RGN_IMPL_CHECK_RANGE(190, pstLineChnPortPara->u32LineWidth, g_stCapablity.u32LineMinWidth, g_stCapablity.u32LineMaxWidth);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckPolyAttr(mi_rgn_DrvModTypeCapability_t *pstModTypeCap, MI_RGN_Poly_t *pstPoly)
{
    DBG_ERR(257, "Not support poly area.\n");
    return MI_ERR_RGN_NOT_SUPPORT;
}

static MI_S32 _MI_RGN_IMPL_CheckOsdPosAttr(MI_RGN_Point_t *pstPonit, MI_RGN_PixelFormat_e ePixelFmt)
{
    MI_RGN_Size_t stSize;

    MI_RGN_IMPL_CHECK_RANGE(264, pstPonit->s32X, 0, g_stCapablity.u16OsdMaxWidth - 1);
    MI_RGN_IMPL_CHECK_RANGE(265, pstPonit->s32Y, 0, g_stCapablity.u16OsdMaxHeight - 1);
    stSize.u32Width = pstPonit->s32X;
    stSize.u32Height = pstPonit->s32Y;
    return _MI_RGN_IMPL_CheckOsdFmtSize(ePixelFmt, &stSize);
}

static MI_S32 _MI_RGN_IMPL_CheckOsdAlphaAttr(MI_RGN_OsdAlphaAttr_t *pstAttr)
{
    if (pstAttr->eAlphaMode != E_MI_RGN_PIXEL_ALPHA && pstAttr->eAlphaMode != E_MI_RGN_CONSTANT_ALPHA)
    {
        DBG_ERR(279, "Alpha mode error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetWindowListData(mi_rgn_HandleListData_t *pHandleListData, MI_RGN_ChnPort_t *pstChPort, mi_rgn_WindowHandler_t **ppstWinHandler)
{
    mi_rgn_WindowHandler_t *pos;
    MI_RGN_ChnPort_t stChnPortTmp;

    *ppstWinHandler = NULL;
    if (!g_stRegionList.stWinManger.fpGetChPort)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pHandleListData->handleToWinHandler, handleToWinHandler)
    {
        g_stRegionList.stWinManger.fpGetChPort(pos->hWinHandler, &stChnPortTmp);
        if (stChnPortTmp.s32ChnId == pstChPort->s32ChnId && stChnPortTmp.s32DevId == pstChPort->s32DevId && stChnPortTmp.eModId == pstChPort->eModId)
        {
            if (stChnPortTmp.eModId != E_MI_MODULE_ID_SCL || (stChnPortTmp.s32PortId == pstChPort->s32PortId && stChnPortTmp.bInputPort == pstChPort->bInputPort))
            {
                *ppstWinHandler = pos;
                break;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_ClearRgnBuffer(void)
{
    mi_rgn_HandleListData_t *pstHandlePos;
    mi_rgn_HandleListData_t *pstHandleNext;
    mi_rgn_WindowHandler_t *pstWinPos;
    mi_rgn_WindowHandler_t *pstWinNext;

    CamOsMutexLock(&gp_stRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHandlePos, pstHandleNext, &g_stRegionList.handleList, handleList)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstWinPos, pstWinNext, &pstHandlePos->handleToWinHandler, handleToWinHandler)
        {
            if (g_stRegionList.stWinManger.fpDestroy)
            {
                g_stRegionList.stWinManger.fpDestroy(pstWinPos->hWinHandler);
            }
            CAM_OS_LIST_DEL(&pstWinPos->handleToWinHandler);
            CamOsPrintf("\x1b[1;31mApps need check buffer clear flow. Driver clear window handler buffer %lx.\n\x1b[0m", pstWinPos->hWinHandler);
            mi_rgn_MemFreeCnt((MI_U32)pstWinPos, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstWinPos);
        }
        if (pstHandlePos->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            if (pstHandlePos->pstBufInfo)
            {
                MI_RGN_SYS_Munmap(pstHandlePos->pstBufInfo);
                pstHandlePos->pstBufListHeadData->pstBufListOps->fpDiscardUserBuf(pstHandlePos->pstBufListHeadData);
            }
            pstHandlePos->pstBufListHeadData->pstBufListOps->fpDestroyUnusedBuf(pstHandlePos->pstBufListHeadData);
            MI_RGN_BUFQ_DestroyBufListHead(pstHandlePos->pstBufListHeadData);
        }
        CAM_OS_LIST_DEL(&pstHandlePos->handleList);
        CamOsPrintf("\x1b[1;31mApps need check buffer clear flow. Driver clear region handler %d.\n\x1b[0m", pstHandlePos->hHandle);
        mi_rgn_MemFreeCnt((MI_U32)pstHandlePos, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstHandlePos);
    }
    CamOsMutexUnlock(&gp_stRgnListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_MemCntPrint(void)
{
    MI_RGN_IMPL_BufCntData_t *pstPos;
    MI_RGN_IMPL_BufCntData_t *next;

    if (CamOsAtomicRead(&g_atImplInitRefCnt))
    {
        return MI_ERR_RGN_NOTREADY;
    }
    CamOsMutexLock(&gp_stBufCntSem);
    if (!g_stBufCntHead.u32BufferCntKmalloc && !g_stBufCntHead.u32BufferCntMma)
    {
        CamOsPrintf("\x1b[5;36mRegion Buffer Clear ready!!!!\n\x1b[0m");
    }
    else
    {
        CamOsPrintf("\x1b[1;31mOops!!!!! Region buffer not clearly!! kmalloc %d mma %d\n\x1b[0m", g_stBufCntHead.u32BufferCntKmalloc, g_stBufCntHead.u32BufferCntMma);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, next, &g_stBufCntHead.listBufCnt, listBufCnt)
        {
            DBG_ERR(373, "No free addr is %llx. Type:%d, size is %u, alloc at line[%d]\n", pstPos->pAddr, pstPos->eType, pstPos->u32Size, pstPos->u32Line);
        }
    }
    CamOsMutexUnlock(&gp_stBufCntSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_AccessDevice(void)
{
    if (MI_RGN_DRV_Init())
    {
        return MI_ERR_RGN_BUSY;
    }
    return MI_RGN_SYS_Init(&g_stRgnModDbgPams);
}

static MI_S32 _MI_RGN_IMPL_LeaveDevice(void)
{
    if (MI_RGN_DRV_Deinit())
    {
        return MI_ERR_RGN_BUSY;
    }
    _MI_RGN_IMPL_MemCntPrint();
    MI_RGN_SYS_Deinit();
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Init(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    if (g_stRegionList.bUsrInitFlag)
    {
        MI_S32 s32Ret;
        MI_RGN_PaletteTable_t *pstOldPaletteTable;

        pstOldPaletteTable = CamOsMemAlloc(sizeof(MI_RGN_PaletteTable_t));
        mi_rgn_MemAllocCnt((MI_U32)pstOldPaletteTable, sizeof(MI_RGN_PaletteTable_t), E_MI_RGN_BUF_TYPE_MAX, 411);
        if (!pstOldPaletteTable)
        {
            return MI_ERR_RGN_NOMEM;
        }
        CamOsMemset(pstOldPaletteTable, 0, sizeof(MI_RGN_PaletteTable_t));
        if (g_stRegionList.stWinManger.fpGetPalette)
        {
            g_stRegionList.stWinManger.fpGetPalette(pstOldPaletteTable);
        }
        s32Ret = CamOsMemcmp(&pstOldPaletteTable->astElement[1], &pstPaletteTable->astElement[1], sizeof(MI_RGN_PaletteTable_t) - sizeof(MI_RGN_PaletteElement_t));
        if (s32Ret)
        {
            DBG_ERR(422, "Multi INIT with diff param.\n");
            mi_rgn_MemFreeCnt((MI_U32)pstOldPaletteTable, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstOldPaletteTable);
            return MI_ERR_RGN_BUSY;
        }
        mi_rgn_MemFreeCnt((MI_U32)pstOldPaletteTable, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstOldPaletteTable);
    }
    CamOsAtomicIncReturn(&g_stRegionList.stInitCnt);
    if (!g_stRegionList.bUsrInitFlag)
    {
        MI_S32 s32Ret;

        s32Ret = _MI_RGN_IMPL_AccessDevice();
        if (s32Ret == MI_SUCCESS)
        {
            s32Ret = MI_RGN_DRV_InitBufWork();
        }
        if (s32Ret != MI_SUCCESS)
        {
            _MI_RGN_IMPL_LeaveDevice();
            CamOsAtomicDecReturn(&g_stRegionList.stInitCnt);
            return s32Ret;
        }
        if (g_stRegionList.stWinManger.fpSetPalette)
        {
            g_stRegionList.stWinManger.fpSetPalette(pstPaletteTable);
        }
        CamOsMemset(&g_stCapablity, 0, sizeof(g_stCapablity));
        if (g_stRegionList.stWinManger.fpGetCapability)
        {
            g_stRegionList.stWinManger.fpGetCapability(&g_stCapablity);
        }
        g_stRegionList.bUsrInitFlag = TRUE;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_DeInit(void)
{
    MI_RGN_IMPL_CHECK_INIT(453);
    if (CamOsAtomicDecReturn(&g_stRegionList.stInitCnt) == 0)
    {
        g_stRegionList.bUsrInitFlag = FALSE;
        _MI_RGN_IMPL_ClearRgnBuffer();
        MI_RGN_DRV_DeinitBufWork();
        _MI_RGN_IMPL_LeaveDevice();
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Create(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    mi_rgn_HandleListData_t *pstLd = NULL;
    MI_S32 s32ErrorCode;

    MI_RGN_IMPL_CHECK_HANDLE(472, hHandle);
    MI_RGN_CHECK_POINTER_RET(473, pstRegion, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(474);
    CamOsMutexLock(&gp_stRgnListSem);
    s32ErrorCode = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (pstLd)
    {
        DBG_EXIT_ERR(480, "Handle is exist.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    pstLd = CamOsMemAlloc(sizeof(mi_rgn_HandleListData_t));
    mi_rgn_MemAllocCnt((MI_U32)pstLd, sizeof(mi_rgn_HandleListData_t), E_MI_RGN_BUF_TYPE_MAX, 485);
    if (!pstLd)
    {
        DBG_EXIT_ERR(486, "parameter pointer is null.[%s,%d]\n", __FUNCTION__, 486);
        s32ErrorCode = MI_ERR_RGN_NOMEM;
        goto ERROR_CODE;
    }
    CamOsMemset(pstLd, 0, sizeof(mi_rgn_HandleListData_t));
    CAM_OS_INIT_LIST_HEAD(&pstLd->handleToWinHandler);
    switch (pstRegion->eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32ErrorCode = _MI_RGN_IMPL_CheckRgnOsdAttr(&pstRegion->stOsdInitParam);
            if (s32ErrorCode)
            {
                mi_rgn_MemFreeCnt((MI_U32)pstLd, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pstLd);
                s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
                goto ERROR_CODE;
            }
            pstLd->pstBufListHeadData = MI_RGN_BUFQ_CreateBufListHead(E_MI_RGN_BUF_TYPE_OSD, 1, pstRegion->stOsdInitParam.u16MaxCanvasNum);
            if (!pstLd->pstBufListHeadData)
            {
                DBG_EXIT_ERR(503, "parameter pointer is null.[%s,%d]\n", __FUNCTION__, 503);
                mi_rgn_MemFreeCnt((MI_U32)pstLd, E_MI_RGN_BUF_TYPE_MAX);
                CamOsMemRelease(pstLd);
                s32ErrorCode = MI_ERR_RGN_NOMEM;
                goto ERROR_CODE;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
        case E_MI_RGN_TYPE_FRAME:
        case E_MI_RGN_TYPE_LINE:
            break;
        default:
            DBG_EXIT_ERR(515, "Region type error!\n");
            mi_rgn_MemFreeCnt((MI_U32)pstLd, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstLd);
            s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
            goto ERROR_CODE;
    }
    pstLd->hHandle = hHandle;
    CamOsMemcpy(&pstLd->stRegAttr, pstRegion, sizeof(MI_RGN_Attr_t));
    CAM_OS_LIST_ADD_TAIL(&pstLd->handleList, &g_stRegionList.handleList);
    DBG_INFO(526, "handle %d type:%d\n", pstLd->hHandle, pstLd->stRegAttr.eType);

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_Destroy(MI_RGN_HANDLE hHandle)
{
    mi_rgn_HandleListData_t *pstLd = NULL;
    mi_rgn_WindowHandler_t *pstPos;
    mi_rgn_WindowHandler_t *next;
    MI_S32 s32ErrorCode;

    MI_RGN_IMPL_CHECK_HANDLE(539, hHandle);
    MI_RGN_IMPL_CHECK_INIT(540);
    CamOsMutexLock(&gp_stRgnListSem);
    s32ErrorCode = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(547, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    if (pstLd->pstBufInfo)
    {
        MI_RGN_SYS_Munmap(pstLd->pstBufInfo);
        pstLd->pstBufListHeadData->pstBufListOps->fpDiscardUserBuf(pstLd->pstBufListHeadData);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstPos, next, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpDestroy)
        {
            g_stRegionList.stWinManger.fpDestroy(pstPos->hWinHandler);
        }
        CAM_OS_LIST_DEL(&pstPos->handleToWinHandler);
        mi_rgn_MemFreeCnt((MI_U32)pstPos, E_MI_RGN_BUF_TYPE_MAX);
        CamOsMemRelease(pstPos);
    }
    switch (pstLd->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            pstLd->pstBufListHeadData->pstBufListOps->fpDestroyUnusedBuf(pstLd->pstBufListHeadData);
            MI_RGN_BUFQ_DestroyBufListHead(pstLd->pstBufListHeadData);
            break;
        case E_MI_RGN_TYPE_COVER:
        case E_MI_RGN_TYPE_FRAME:
        case E_MI_RGN_TYPE_LINE:
            break;
        default:
            MI_SYS_PROC_BugOn(580);
            break;
    }
    CAM_OS_LIST_DEL(&pstLd->handleList);
    mi_rgn_MemFreeCnt((MI_U32)pstLd, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstLd);
    DBG_INFO(585, "handle %d\n", hHandle);

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_GetAttr(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    mi_rgn_HandleListData_t *pstLd = NULL;
    MI_S32 s32ErrorCode;

    MI_RGN_IMPL_CHECK_HANDLE(597, hHandle);
    MI_RGN_IMPL_CHECK_INIT(598);
    CamOsMutexLock(&gp_stRgnListSem);
    s32ErrorCode = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(605, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    CamOsMemcpy(pstRegion, &pstLd->stRegAttr, sizeof(MI_RGN_Attr_t));

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_SetBitMap(MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    mi_rgn_BufInfo_t stBufInfoFrom = {0};
    mi_rgn_BufInfo_t stBufInfoTo = {0};
    mi_rgn_BufListData_t *pstBufLd = NULL;
    mi_rgn_HandleListData_t *pstLd = NULL;
    mi_rgn_WindowHandler_t *pstWh;
    mi_rgn_BufInitParam_t stInitParam = {0};
    mi_rgn_BufFmt_e eFmt;
    MI_U32 u32Height;
    MI_U32 u32Width;
    MI_U32 u32Bits;
    MI_U32 u32CopyByte;
    MI_U32 u32SrcOffset = 0, u32DstOffset = 0;
    MI_U16 i;
    MI_U8 au8BufNamePrefix[16] = {0};
    CamOsTimespec_t stStart, stEnd;

    MI_RGN_IMPL_CHECK_HANDLE(638, hHandle);
    MI_RGN_CHECK_POINTER_RET(639, pstBitmap->pData, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(640);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_SETBITMAP)
    {
        DBG_WRN(644, "SetBitMap have be masked\n");
        return s32ErrorCode;
    }
    CamOsMutexLock(&gp_stRgnListSem);
    CamOsGetMonotonicTime(&stStart);
    s32ErrorCode = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(655, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(661, "Reg type error.\n");
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        goto ERROR_CODE;
    }
    if (pstLd->pstBufInfo)
    {
        DBG_WRN(667, "Warning! GetCavas by another process, so ignore SetBitMap\n");
        s32ErrorCode = MI_ERR_RGN_EXIST;
        goto ERROR_CODE;
    }
    MI_RGN_CONVERT_BUF_FORMAT(pstBitmap->ePixelFormat, eFmt);
    MI_RGN_IMPL_BUF_FMT_TO_BIT(682, eFmt, pstBitmap->stSize.u32Width, u32Bits);
    if (!u32Bits)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        goto ERROR_CODE;
    }
    stBufInfoFrom.u32Stride = (u32Bits + 7) / 8;
    stBufInfoFrom.eFmt = eFmt;
    stBufInfoFrom.stSize.u32Height = pstBitmap->stSize.u32Height;
    stBufInfoFrom.stSize.u32Width = pstBitmap->stSize.u32Width;
    stBufInfoFrom.virtAddr = (MI_VIRT)pstBitmap->pData;
    s32ErrorCode = _MI_RGN_IMPL_CheckBufAttr(&stBufInfoFrom);
    if (s32ErrorCode)
    {
        DBG_EXIT_ERR(695, "pstBitmap error!\n");
        goto ERROR_CODE;
    }
    if (!CamOsAccessOk(pstBitmap->pData, stBufInfoFrom.u32Stride * stBufInfoFrom.stSize.u32Height))
    {
        DBG_EXIT_ERR(675, "User data error.\n");
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        goto ERROR_CODE;
    }
    CamOsSprintf((char *)au8BufNamePrefix, "rgn_cvs_%d", pstLd->hHandle);
    MI_RGN_HAL_CalOsdBufInitPara(&stInitParam, pstLd->stRegAttr.stOsdInitParam.ePixelFmt, &pstLd->stRegAttr.stOsdInitParam.stSize);
    s32ErrorCode = pstLd->pstBufListHeadData->pstBufListOps->fpGetBuf(pstLd->pstBufListHeadData, &stInitParam, au8BufNamePrefix, &pstBufLd);
    if (s32ErrorCode == MI_ERR_RGN_BUSY)
    {
        goto ERROR_CODE;
    }
    if (s32ErrorCode)
    {
        DBG_EXIT_ERR(709, "Canvas has been get already.\n");
        goto ERROR_CODE;
    }
    stBufInfoTo = pstBufLd->stBufInfo;
    if (stBufInfoTo.eFmt != stBufInfoFrom.eFmt)
    {
        DBG_EXIT_ERR(715, "Pixel format not match.\n");
        pstLd->pstBufListHeadData->pstBufListOps->fpDiscardUserBuf(pstLd->pstBufListHeadData);
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        goto ERROR_CODE;
    }
    u32Height = MI_RGN_MIN(stBufInfoFrom.stSize.u32Height, stBufInfoTo.stSize.u32Height);
    u32Width = MI_RGN_MIN(stBufInfoFrom.stSize.u32Width, stBufInfoTo.stSize.u32Width);
    MI_RGN_IMPL_BUF_FMT_TO_BIT(723, stBufInfoTo.eFmt, u32Width, u32Bits);
    if (!u32Bits)
    {
        pstLd->pstBufListHeadData->pstBufListOps->fpDiscardUserBuf(pstLd->pstBufListHeadData);
        MI_SYS_PROC_BugOn(728);
    }
    u32CopyByte = (u32Bits + 7) / 8;
    s32ErrorCode = MI_RGN_SYS_Vmap(&stBufInfoTo);
    if (s32ErrorCode)
    {
        pstLd->pstBufListHeadData->pstBufListOps->fpDiscardUserBuf(pstLd->pstBufListHeadData);
        goto ERROR_CODE;
    }
    if (stBufInfoTo.stSize.u32Height > u32Height || stBufInfoTo.stSize.u32Width > u32Width)
    {
        pstLd->pstBufListHeadData->pstBufListOps->fpSyncBuf(pstLd->pstBufListHeadData);
    }
    MI_RGN_IMPL_HOLD_FRONT_BUFFER(pstLd, pstWh, s32ErrorCode, MI_RGN_SYS_UnVmap(&stBufInfoTo));
    for (i = 0; i < u32Height; i++)
    {
        if (CamOsCopyFromUpperLayer((void *)(stBufInfoTo.virtAddr + u32DstOffset), (void *)(stBufInfoFrom.virtAddr + u32SrcOffset), u32CopyByte))
        {
            s32ErrorCode = MI_ERR_RGN_BADADDR;
            break;
        }
        u32SrcOffset += stBufInfoFrom.u32Stride;
        u32DstOffset += stBufInfoTo.u32Stride;
    }
    MI_RGN_SYS_UnVmap(&stBufInfoTo);
    if (s32ErrorCode)
    {
        DBG_EXIT_ERR(675, "User data error.\n");
        CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
        {
            if (g_stRegionList.stWinManger.fpUnholdFrontBuffer)
            {
                g_stRegionList.stWinManger.fpUnholdFrontBuffer(pstWh->hWinHandler);
            }
        }
        pstLd->pstBufListHeadData->pstBufListOps->fpDiscardUserBuf(pstLd->pstBufListHeadData);
        goto ERROR_CODE;
    }
    pstLd->pstBufListHeadData->pstBufListOps->fpUpdateBuf(pstLd->pstBufListHeadData);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpBlitOsdFrontBuffer)
        {
            g_stRegionList.stWinManger.fpBlitOsdFrontBuffer(pstWh->hWinHandler);
        }
    }
    CamOsGetMonotonicTime(&stEnd);
    pstLd->stOperateRefCnt.u32SitBitMap++;

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_GetCanvasInfo(MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    mi_rgn_HandleListData_t *pstLd = NULL;
    mi_rgn_WindowHandler_t *pstWh;
    MI_U8 au8BufNamePrefix[16] = {0};
    mi_rgn_BufListData_t *pstBufLd = NULL;
    mi_rgn_BufInitParam_t stInitParam = {0};

    MI_RGN_IMPL_CHECK_HANDLE(807, hHandle);
    MI_RGN_CHECK_POINTER_RET(808, pstCanvasInfo, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(809);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_GETCANVAS)
    {
        DBG_WRN(813, "GetCanvas have be masked\n");
        return s32ErrorCode;
    }
    CamOsMutexLock(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(822, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(828, "Region is not osd.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    CamOsSprintf((char *)au8BufNamePrefix, "rgn_cvs_%d", pstLd->hHandle);
    MI_RGN_HAL_CalOsdBufInitPara(&stInitParam, pstLd->stRegAttr.stOsdInitParam.ePixelFmt, &pstLd->stRegAttr.stOsdInitParam.stSize);
    s32ErrorCode = pstLd->pstBufListHeadData->pstBufListOps->fpGetBuf(pstLd->pstBufListHeadData, &stInitParam, au8BufNamePrefix, &pstBufLd);
    if (s32ErrorCode == MI_ERR_RGN_BUSY)
    {
        goto ERROR_CODE;
    }
    if (s32ErrorCode)
    {
        DBG_EXIT_ERR(843, "Canvas has been get already.\n");
        goto ERROR_CODE;
    }
    pstLd->pstBufListHeadData->pstBufListOps->fpSyncBuf(pstLd->pstBufListHeadData);
    s32ErrorCode = MI_RGN_SYS_Mmap(&pstBufLd->stBufInfo);
    if (s32ErrorCode)
    {
        pstLd->pstBufListHeadData->pstBufListOps->fpDiscardUserBuf(pstLd->pstBufListHeadData);
        goto ERROR_CODE;
    }
    MI_RGN_IMPL_HOLD_FRONT_BUFFER(pstLd, pstWh, s32ErrorCode, MI_RGN_SYS_Munmap(&pstBufLd->stBufInfo));
    MI_RGN_IMPL_BUF_FMT_TO_PIXEL_FMT(pstBufLd->stBufInfo.eFmt, pstCanvasInfo->ePixelFmt);
    pstCanvasInfo->stSize = pstBufLd->stBufInfo.stSize;
    pstCanvasInfo->u32Stride = pstBufLd->stBufInfo.u32Stride;
    pstCanvasInfo->phyAddr = pstBufLd->stBufInfo.phyAddr;
    pstCanvasInfo->virtAddr = pstBufLd->stBufInfo.virtAddr;
    pstLd->pstBufInfo = &pstBufLd->stBufInfo;
    CamOsGetMonotonicTime(&pstLd->stTempStart);
    pstLd->stOperateRefCnt.u32GetCanvasCnt++;

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_GetCanvasVirtAddr(MI_RGN_HANDLE hHandle, MI_VIRT *pVirtAddr, MI_U32 *pu32Length)
{
    mi_rgn_HandleListData_t *pstLd = NULL;
    MI_S32 s32ErrorCode;

    MI_RGN_IMPL_CHECK_HANDLE(904, hHandle);
    MI_RGN_CHECK_POINTER_RET(905, pVirtAddr, MI_ERR_RGN_NULL_PTR);
    MI_RGN_CHECK_POINTER_RET(906, pu32Length, MI_ERR_RGN_NULL_PTR);
    MI_RGN_IMPL_CHECK_INIT(907);
    CamOsMutexLock(&gp_stRgnListSem);
    s32ErrorCode = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(914, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(920, "Region is not osd.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    if (!pstLd->pstBufInfo)
    {
        DBG_EXIT_ERR(926, "Haven't got canvas.\n");
        s32ErrorCode = MI_ERR_RGN_NOT_PERM;
        goto ERROR_CODE;
    }
    *pVirtAddr = pstLd->pstBufInfo->virtAddr;
    *pu32Length = pstLd->pstBufInfo->stSize.u32Height * pstLd->pstBufInfo->u32Stride;

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_UpdateCanvas(MI_RGN_HANDLE hHandle)
{
    mi_rgn_HandleListData_t *pstLd = NULL;
    mi_rgn_WindowHandler_t *pstPos;
    CamOsTimespec_t stEnd;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(946, hHandle);
    MI_RGN_IMPL_CHECK_INIT(947);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_UPDATECANVAS)
    {
        DBG_WRN(951, "UpdateCanvas have be masked\n");
        return s32ErrorCode;
    }
    CamOsMutexLock(&gp_stRgnListSem);
    s32ErrorCode = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(960, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(966, "Region is not osd.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    if (!pstLd->pstBufInfo)
    {
        DBG_EXIT_ERR(972, "Haven't got canvas.\n");
        s32ErrorCode = MI_ERR_RGN_NOT_PERM;
        goto ERROR_CODE;
    }
    MI_RGN_SYS_Munmap(pstLd->pstBufInfo);
    pstLd->pstBufListHeadData->pstBufListOps->fpUpdateBuf(pstLd->pstBufListHeadData);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstPos, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        if (g_stRegionList.stWinManger.fpBlitOsdFrontBuffer)
        {
            g_stRegionList.stWinManger.fpBlitOsdFrontBuffer(pstPos->hWinHandler);
        }
    }
    pstLd->pstBufInfo = NULL;
    CamOsGetMonotonicTime(&stEnd);
    pstLd->stOperateRefCnt.u32UpdateCanvasCnt++;

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_IMPL_CheckChnPortParam(mi_rgn_HandleListData_t *pstLd, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    mi_rgn_DrvModTypeCapability_t stModTypeCap;

    CamOsMemset(&stModTypeCap, 0, sizeof(mi_rgn_DrvModTypeCapability_t));
    if (g_stRegionList.stWinManger.fpGetModTypeCapability)
    {
        g_stRegionList.stWinManger.fpGetModTypeCapability(pstChnPort, &stModTypeCap);
    }
    switch (pstLd->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdAlphaAttr(&pstChnAttr->stOsdChnPort.stOsdAlphaAttr);
            if (s32ErrorCode)
            {
                goto ERROR_CODE;
            }
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdPosAttr(&pstChnAttr->stOsdChnPort.stPoint, pstLd->stRegAttr.stOsdInitParam.ePixelFmt);
            if (s32ErrorCode)
            {
                goto ERROR_CODE;
            }
            s32ErrorCode = _MI_RGN_IMPL_CheckRgnOsdPixelFmt(pstLd->stRegAttr.stOsdInitParam.ePixelFmt, &stModTypeCap);
            if (s32ErrorCode)
            {
                goto ERROR_CODE;
            }
            s32ErrorCode = _MI_RGN_IMPL_CheckRgnOsdPaletteIdx(pstLd->stRegAttr.stOsdInitParam.ePixelFmt, pstChnAttr->stOsdChnPort.u8PaletteIdx);
            if (s32ErrorCode)
            {
                DBG_EXIT_ERR(1037, "Illegal palette index\n");
                goto ERROR_CODE;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
            switch (pstChnAttr->stCoverChnPort.eAreaType)
            {
                case E_MI_RGN_AREA_TYPE_RECT:
                    s32ErrorCode = _MI_RGN_IMPL_CheckMffAttr(&pstChnAttr->stCoverChnPort.stRect);
                    if (s32ErrorCode)
                    {
                        goto ERROR_CODE;
                    }
                    break;
                case E_MI_RGN_AREA_TYPE_POLY:
                    s32ErrorCode = _MI_RGN_IMPL_CheckPolyAttr(&stModTypeCap, &pstChnAttr->stCoverChnPort.stPoly);
                    if (s32ErrorCode)
                    {
                        goto ERROR_CODE;
                    }
                    break;
                default:
                    DBG_EXIT_ERR(1066, "Illegal cover area mode.\n");
                    s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
                    goto ERROR_CODE;
            }
            break;
        case E_MI_RGN_TYPE_FRAME:
            s32ErrorCode = _MI_RGN_IMPL_CheckMffAttr(&pstChnAttr->stFrameChnPort.stRect);
            if (s32ErrorCode)
            {
                goto ERROR_CODE;
            }
            break;
        case E_MI_RGN_TYPE_LINE:
            s32ErrorCode = _MI_RGN_IMPL_CheckMffLineAttr(&pstChnAttr->stLineChnPort);
            if (s32ErrorCode)
            {
                goto ERROR_CODE;
            }
            break;
        default:
            MI_SYS_PROC_BugOn(1093);
            break;
    }

ERROR_CODE:
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_AttachToChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    mi_rgn_HandleListData_t *pstLd = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(1108, hHandle);
    MI_RGN_IMPL_CHECK_INIT(1109);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_ATTACH)
    {
        DBG_WRN(1113, "Attach have be masked\n");
        return s32ErrorCode;
    }
    CamOsMutexLock(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1122, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWinHandler);
    if (s32ErrorCode || pstWinHandler)
    {
        DBG_EXIT_ERR(1129, "The handle has been attached on the channel.\n");
        s32ErrorCode = MI_ERR_RGN_BUSY;
        goto ERROR_CODE;
    }
    s32ErrorCode = _MI_RGN_IMPL_CheckChnPortParam(pstLd, pstChnPort, pstChnAttr);
    if (s32ErrorCode)
    {
        goto ERROR_CODE;
    }
    pstWinHandler = CamOsMemAlloc(sizeof(mi_rgn_WindowHandler_t));
    mi_rgn_MemAllocCnt((MI_U32)pstWinHandler, sizeof(mi_rgn_WindowHandler_t), E_MI_RGN_BUF_TYPE_MAX, 1139);
    if (!pstWinHandler)
    {
        DBG_EXIT_ERR(1140, "parameter pointer is null.[%s,%d]\n", __FUNCTION__, 1140);
        s32ErrorCode = MI_ERR_RGN_NOMEM;
        goto ERROR_CODE;
    }
    CamOsMemset(pstWinHandler, 0, sizeof(mi_rgn_WindowHandler_t));
    if (g_stRegionList.stWinManger.fpCreate)
    {
        s32ErrorCode = g_stRegionList.stWinManger.fpCreate(&pstWinHandler->hWinHandler, pstChnPort, pstChnAttr, &pstLd->stRegAttr, pstLd->pstBufListHeadData);
        if (s32ErrorCode)
        {
            DBG_EXIT_ERR(1149, "Window create error.\n");
            mi_rgn_MemFreeCnt((MI_U32)pstWinHandler, E_MI_RGN_BUF_TYPE_MAX);
            CamOsMemRelease(pstWinHandler);
            goto ERROR_CODE;
        }
    }
    CAM_OS_LIST_ADD_TAIL(&pstWinHandler->handleToWinHandler, &pstLd->handleToWinHandler);
    DBG_INFO(1155, "Handle %d attached to [%d-%d-%d-%d-%d] success\n", hHandle, pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->s32PortId, pstChnPort->bInputPort);
    pstLd->stOperateRefCnt.u32AttachCnt++;

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_DetachFromChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort)
{
    mi_rgn_HandleListData_t *pstLd = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(1171, hHandle);
    MI_RGN_IMPL_CHECK_INIT(1172);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_DETACH)
    {
        DBG_WRN(1176, "Detach have be masked\n");
        return s32ErrorCode;
    }
    CamOsMutexLock(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1185, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWinHandler);
    if (s32ErrorCode || !pstWinHandler)
    {
        DBG_EXIT_ERR(1192, "The handle has not attached the channel.\n");
        s32ErrorCode = MI_ERR_RGN_BUSY;
        goto ERROR_CODE;
    }
    if (g_stRegionList.stWinManger.fpDestroy)
    {
        g_stRegionList.stWinManger.fpDestroy(pstWinHandler->hWinHandler);
    }
    CAM_OS_LIST_DEL(&pstWinHandler->handleToWinHandler);
    mi_rgn_MemFreeCnt((MI_U32)pstWinHandler, E_MI_RGN_BUF_TYPE_MAX);
    CamOsMemRelease(pstWinHandler);
    DBG_INFO(1202, "Handle %d detached success [%d-%d-%d-%d-%d]\n", hHandle, pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId, pstChnPort->s32PortId, pstChnPort->bInputPort);
    pstLd->stOperateRefCnt.u32DetachCnt++;

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_SetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    mi_rgn_HandleListData_t *pstLd = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_RGN_IMPL_CHECK_HANDLE(1219, hHandle);
    MI_RGN_IMPL_CHECK_INIT(1220);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_SETATTR)
    {
        DBG_WRN(1224, "SetDisplayAttr have be masked\n");
        return s32ErrorCode;
    }
    CamOsMutexLock(&gp_stRgnListSem);
    CamOsGetMonotonicTime(&stStart);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1235, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    s32ErrorCode = _MI_RGN_IMPL_CheckChnPortParam(pstLd, pstChnPort, pstChnPortAttr);
    if (s32ErrorCode)
    {
        goto ERROR_CODE;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWinHandler);
    if (s32ErrorCode || !pstWinHandler)
    {
        DBG_EXIT_ERR(1247, "The handle has not attached the channel.\n");
        s32ErrorCode = MI_ERR_RGN_BUSY;
        goto ERROR_CODE;
    }
    if (g_stRegionList.stWinManger.fpSetAttr)
    {
        s32ErrorCode = g_stRegionList.stWinManger.fpSetAttr(pstWinHandler->hWinHandler, pstChnPortAttr);
        if (s32ErrorCode)
        {
            DBG_EXIT_ERR(1257, "Set chn attr error.\n");
            goto ERROR_CODE;
        }
    }
    CamOsGetMonotonicTime(&stEnd);
    pstLd->stOperateRefCnt.u32SetAttrCnt++;

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_GetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    mi_rgn_HandleListData_t *pstLd = NULL;
    mi_rgn_WindowHandler_t *pstWinHandler = NULL;
    MI_S32 s32ErrorCode;

    MI_RGN_IMPL_CHECK_HANDLE(1278, hHandle);
    MI_RGN_IMPL_CHECK_INIT(1279);
    CamOsMutexLock(&gp_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1286, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto ERROR_CODE;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWinHandler);
    if (s32ErrorCode || !pstWinHandler)
    {
        DBG_EXIT_ERR(1293, "The handle has not attached the channel.\n");
        s32ErrorCode = MI_ERR_RGN_BUSY;
        goto ERROR_CODE;
    }
    if (g_stRegionList.stWinManger.fpGetAttr)
    {
        s32ErrorCode = g_stRegionList.stWinManger.fpGetAttr(pstWinHandler->hWinHandler, pstChnPortAttr);
    }

ERROR_CODE:
    CamOsMutexUnlock(&gp_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_GetLumaVirtAddr(MI_RGN_ChnPort_t *pstChnPort, MI_VIRT *pvirtAddr, MI_U32 *pu32Length)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_IMPL_SetColorInvertAttr(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ColorInvertAttr_t *pstColorInvertAttr)
{
    MI_RGN_IMPL_CHECK_INIT(1371);
    if (pstColorInvertAttr->bEnable)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_GetColorInvertAttr(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ColorInvertAttr_t *pstColorInvertAttr)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_IMPL_GetLuma(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_LumaInfo_t *pstLuma)
{
    return MI_ERR_RGN_NOT_SUPPORT;
}

MI_S32 MI_RGN_IMPL_SetEnv(void)
{
    CamOsMutexInit(&gp_stRgnListSem);
    CamOsMutexInit(&gp_stBufCntSem);
    CamOsAtomicSet(&g_atImplInitRefCnt, 0);
    CamOsAtomicSet(&g_atInitDrvRefCnt, 0);
    CamOsAtomicSet(&g_stRegionList.stInitCnt, 0);
    CamOsMemset(&g_stRgnModDbgPams, 0, sizeof(g_stRgnModDbgPams));
    g_stRgnModDbgPams.pRegionList = &g_stRegionList;
    g_stRgnModDbgPams.pBufCntHead = &g_stBufCntHead;
    g_stRgnModDbgPams.pstRgnListSem = &gp_stRgnListSem;
    g_stRgnModDbgPams.pstBufCntSem = &gp_stBufCntSem;
    g_stRgnModDbgPams.pstMhalInternalApi = MHAL_RGN_GetInternalApis();
    g_miSysInternalApis.mi_sys_DebugInitMod(E_MI_MODULE_ID_RGN, &g_stRgnModDbgPams);
    MI_RGN_DRV_SetEnv();
    MI_RGN_DRV_GetInstance(&g_stRegionList.stWinManger);
    return MI_SUCCESS;
}

void MI_RGN_IMPL_Rmmod(void)
{
    MI_RGN_DRV_Rmmod();
    CamOsMutexDestroy(&gp_stBufCntSem);
    CamOsMutexDestroy(&gp_stRgnListSem);
}

MI_BOOL MI_RGN_IMPL_GetInitState(void)
{
    return g_stRegionList.bUsrInitFlag;
}

MI_S32 mi_rgn_MemAllocCnt(MI_PHY pAddr, MI_U32 u32Size, mi_rgn_BufType_e eType, MI_U32 u32Line)
{
    MI_RGN_IMPL_BufCntData_t *pstBufCnt;

    if (!pAddr)
    {
        return MI_ERR_RGN_NOMEM;
    }
    CamOsMutexLock(&gp_stBufCntSem);
    pstBufCnt = CamOsMemAlloc(sizeof(MI_RGN_IMPL_BufCntData_t));
    if (!pstBufCnt)
    {
        CamOsMutexUnlock(&gp_stBufCntSem);
        return MI_ERR_RGN_NOMEM;
    }
    pstBufCnt->pAddr = pAddr;
    pstBufCnt->eType = eType;
    pstBufCnt->u32Line = u32Line;
    pstBufCnt->u32Size = u32Size;
    g_stBufCntHead.u32BufferCntKmalloc += sizeof(MI_RGN_IMPL_BufCntData_t);
    if (eType < E_MI_RGN_BUF_TYPE_MAX)
    {
        g_stBufCntHead.u32BufferCntMma += u32Size;
    }
    else
    {
        g_stBufCntHead.u32BufferCntKmalloc += u32Size;
    }
    DBG_TRACE(1499, "Alloc phy:%llx type:%d size:%d line:%d\n", pstBufCnt->pAddr, pstBufCnt->eType, pstBufCnt->u32Size, pstBufCnt->u32Line);
    CAM_OS_LIST_ADD_TAIL(&pstBufCnt->listBufCnt, &g_stBufCntHead.listBufCnt);
    CamOsMutexUnlock(&gp_stBufCntSem);
    return MI_SUCCESS;
}

MI_S32 mi_rgn_MemFreeCnt(MI_PHY addr, MI_U32 u32Line)
{
    MI_RGN_IMPL_BufCntData_t *pos;
    MI_RGN_IMPL_BufCntData_t *posN;

    CamOsMutexLock(&gp_stBufCntSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_stBufCntHead.listBufCnt, listBufCnt)
    {
        if (pos->pAddr == addr)
        {
            CAM_OS_LIST_DEL(&pos->listBufCnt);
            DBG_TRACE(1523, "Free phy:%llx type:%d size:%d line:%d, allocLine:%d\n", pos->pAddr, pos->eType, pos->u32Size, u32Line, pos->u32Line);
            g_stBufCntHead.u32BufferCntKmalloc -= sizeof(MI_RGN_IMPL_BufCntData_t);
            if (pos->eType < E_MI_RGN_BUF_TYPE_MAX)
            {
                g_stBufCntHead.u32BufferCntMma -= pos->u32Size;
            }
            else
            {
                g_stBufCntHead.u32BufferCntKmalloc -= pos->u32Size;
            }
            CamOsMemRelease(pos);
            CamOsMutexUnlock(&gp_stBufCntSem);
            return MI_SUCCESS;
        }
    }
    CamOsMutexUnlock(&gp_stBufCntSem);
    DBG_ERR(1543, "Free buf error Bad addr is %llx.\n", addr);
    return MI_ERR_RGN_BADADDR;
}

static MI_S32 _MI_RGN_IMPL_NotifyFrameDone(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, mi_rgn_PathContext_t *pstCtx)
{
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_BUG_ON(1556, pstCmdInfo == NULL);
    MI_BUG_ON(1557, pstCtx == NULL);
    if (!MI_RGN_HAL_CheckAnyInstanceExist(pstCmdInfo->stChnPortAttr.enType))
    {
        return MI_SUCCESS;
    }
    DBG_INFO(1566, "Done > Task [ %lu ], Depth [ %u ], mod:%d dev:%d chn:%d port:%d bInputPort:%d s32ProcessSourceId:%d\n", (MI_VIRT)pstCtx->pTask, pstCtx->u8TaskDepth,
             pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId, pstCmdInfo->stChnPort.s32ChnId, pstCmdInfo->stChnPort.s32PortId, pstCmdInfo->stChnPort.bInputPort,
             pstCmdInfo->stChnPortAttr.s32ProcessSourceId);
    CamOsGetMonotonicTime(&stStart);
    if (g_stRegionList.stWinManger.fpDone)
    {
        s32ErrorCode = g_stRegionList.stWinManger.fpDone(pstCmdInfo, pstCtx);
    }
    CamOsGetMonotonicTime(&stEnd);
    DBG_INFO(1582, "Done < Cost [ %llu ]\n", CamOsTimeDiff(&stStart, &stEnd, CAM_OS_TIME_DIFF_US));
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_IMPL_Process(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdinf, mi_rgn_PathContext_t *pstCtx)
{
    CamOsTimespec_t stStart;
    CamOsTimespec_t stEnd;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_BUG_ON(1593, pstCmdInfo == NULL);
    MI_BUG_ON(1594, pstCtx == NULL);
    if (!MI_RGN_HAL_CheckAnyInstanceExist(pstCmdInfo->stChnPortAttr.enType))
    {
        return MI_SUCCESS;
    }
    DBG_INFO(1603, "Process > Task [ %lu ], Depth [ %u ], mod:%d dev:%d chn:%d port:%d bInputPort:%d s32ProcessSourceId:%d\n", (MI_VIRT)pstCtx->pTask, pstCtx->u8TaskDepth,
             pstCmdInfo->stChnPort.eModId, pstCmdInfo->stChnPort.s32DevId, pstCmdInfo->stChnPort.s32ChnId, pstCmdInfo->stChnPort.s32PortId, pstCmdInfo->stChnPort.bInputPort,
             pstCmdInfo->stChnPortAttr.s32ProcessSourceId);
    CamOsGetMonotonicTime(&stStart);
    if (g_stRegionList.stWinManger.fpUpdate)
    {
        s32ErrorCode = g_stRegionList.stWinManger.fpUpdate(pstCmdInfo, cmdinf, pstCtx);
    }
    CamOsGetMonotonicTime(&stEnd);
    DBG_INFO(1622, "Process < Cost [ %llu ]\n", CamOsTimeDiff(&stStart, &stEnd, CAM_OS_TIME_DIFF_US));
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_IMPL_Online(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_BUG_ON(1632, pstChnPort == NULL);
    if (!MI_RGN_HAL_CheckAnyInstanceExist(enType))
    {
        return MI_SUCCESS;
    }
    if (g_stRegionList.stWinManger.fpOnline)
    {
        s32ErrorCode = g_stRegionList.stWinManger.fpOnline(pstChnPort, enType, s32ProcessSourceId, cmdinf);
    }
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_IMPL_Offline(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_BUG_ON(1653, pstChnPort == NULL);
    if (!MI_RGN_HAL_CheckAnyInstanceExist(enType))
    {
        return MI_SUCCESS;
    }
    if (g_stRegionList.stWinManger.fpOffline)
    {
        s32ErrorCode = g_stRegionList.stWinManger.fpOffline(pstChnPort, enType, s32ProcessSourceId, cmdinf);
    }
    return s32ErrorCode;
}

static MS_S32 _MI_RGN_IMPL_Suspend(mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId)
{
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_HAL_Suspend(enType, s32ProcessSourceId);
    if (s32ErrorCode)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        goto ERROR_CODE;
    }

ERROR_CODE:
    return s32ErrorCode;
}

static MS_S32 _MI_RGN_IMPL_Resume(mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId)
{
    MI_S32 s32ErrorCode;

    s32ErrorCode = MI_RGN_HAL_Resume(enType, s32ProcessSourceId);
    if (s32ErrorCode)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        goto ERROR_CODE;
    }

ERROR_CODE:
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_IMPL_GetWinInstance(mi_rgn_WindowManger_t *pstWm)
{
    if (!pstWm)
    {
        return MI_ERR_RGN_BADADDR;
    }
    *pstWm = g_stRegionList.stWinManger;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_PassDeinit(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdqInt)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_BUG_ON(1712, pstCmdInfo == NULL);
    if (!MI_RGN_HAL_CheckAnyInstanceExist(pstCmdInfo->stChnPortAttr.enType))
    {
        return MI_SUCCESS;
    }
    if (g_stRegionList.stWinManger.fpPassDeinit)
    {
        s32ErrorCode = g_stRegionList.stWinManger.fpPassDeinit(pstCmdInfo, pstCmdqInt);
    }
    return s32ErrorCode;
}

static MI_BOOL _MI_RGN_IMPL_HasAnyRegion(MI_RGN_ChnPort_t *pstChnPort)
{
    MI_BUG_ON(1729, pstChnPort == NULL);
    if (g_stRegionList.stWinManger.fpHasAnyRegion)
    {
        return g_stRegionList.stWinManger.fpHasAnyRegion(pstChnPort);
    }
    return FALSE;
}

static MI_U32 _MI_RGN_IMPL_GetcmdqSize(mi_rgn_ProcessSourceType_e eType)
{
    if (g_stRegionList.stWinManger.fpGetCmdqSize)
    {
        return g_stRegionList.stWinManger.fpGetCmdqSize(eType);
    }
    return MI_ERR_RGN_NOT_SUPPORT;
}

mi_rgn_InternalApis_t g_miRgnInternalApis = {
    .fpOnline = _MI_RGN_IMPL_Online,
    .fpOffline = _MI_RGN_IMPL_Offline,
    .fpProcess = _MI_RGN_IMPL_Process,
    .fpNotifyFrameDone = _MI_RGN_IMPL_NotifyFrameDone,
    .fpSuspend = _MI_RGN_IMPL_Suspend,
    .fpResume = _MI_RGN_IMPL_Resume,
    .fpPassDeinit = _MI_RGN_IMPL_PassDeinit,
    .fpHasAnyRegion = _MI_RGN_IMPL_HasAnyRegion,
    .fpGetCmdqSize = _MI_RGN_IMPL_GetcmdqSize,
    .fpAccessDevice = _MI_RGN_IMPL_AccessDevice,
    .fpLeaveDevice = _MI_RGN_IMPL_LeaveDevice,
    .fpGetWinInstance = _MI_RGN_IMPL_GetWinInstance,
};

void *mi_rgn_GetInternalApis(void)
{
    return &g_miRgnInternalApis;
}
