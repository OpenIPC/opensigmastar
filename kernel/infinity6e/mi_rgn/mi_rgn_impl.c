#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/uaccess.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "mi_print.h"
#include "mi_rgn_internal.h"
#include "mi_rgn_impl.h"
#include "mi_rgn_debug.h"

#define MI_RGN_INIT_CHECK(line, err)                                           \
    do                                                                         \
    {                                                                          \
        if (_stRegionlist.bUsrInitFlag == FALSE)                               \
        {                                                                      \
            DBG_EXIT_ERR(line, "RGN did not init\n", __FUNCTION__, line);      \
            err;                                                               \
        }                                                                      \
    } while (0)

#define MI_RGN_HANDLE_CHECK(line, handle, err)                                 \
    do                                                                         \
    {                                                                          \
        if ((handle) >= MI_RGN_MAX_HANDLE)                                     \
        {                                                                      \
            DBG_EXIT_ERR(line, "Handle num out of range.\n");                  \
            err;                                                               \
        }                                                                      \
    } while (0)

#define MI_RGN_ALIGN_CHECK(line, value, align, err)                            \
    do                                                                         \
    {                                                                          \
        if ((value) % (align))                                                 \
        {                                                                      \
            DBG_EXIT_ERR(line, "Check ALIGN false!\n");                        \
            err;                                                               \
        }                                                                      \
    } while (0)

#define MI_RGN_MODID_STR(eModId)                           \
    ((eModId) == E_MI_RGN_MODID_VPE    ? (MI_U8 *)"Vpe"    \
     : (eModId) == E_MI_RGN_MODID_DIVP ? (MI_U8 *)"Divp"   \
     : (eModId) == E_MI_RGN_MODID_LDC  ? (MI_U8 *)"Ldc"    \
                                       : (MI_U8 *)"Unknown")

#define MI_RGN_PIXEL_BITS(line, fmt, width, bits)                              \
    do                                                                         \
    {                                                                          \
        switch (fmt)                                                           \
        {                                                                      \
            case E_MI_RGN_PIXEL_FORMAT_ARGB1555:                               \
            case E_MI_RGN_PIXEL_FORMAT_ARGB4444:                               \
            case E_MI_RGN_PIXEL_FORMAT_RGB565:                                 \
                bits = (width) * 16;                                           \
                break;                                                         \
            case E_MI_RGN_PIXEL_FORMAT_I2:                                     \
                bits = (width) * 2;                                            \
                break;                                                         \
            case E_MI_RGN_PIXEL_FORMAT_I4:                                     \
                bits = (width) * 4;                                            \
                break;                                                         \
            case E_MI_RGN_PIXEL_FORMAT_I8:                                     \
                bits = (width) * 8;                                            \
                break;                                                         \
            case E_MI_RGN_PIXEL_FORMAT_ARGB8888:                               \
                bits = (width) * 32;                                           \
                break;                                                         \
            default:                                                           \
                DBG_ERR(line, "Err format!!\n");                               \
                bits = 0;                                                      \
                break;                                                         \
        }                                                                      \
    } while (0)

struct MI_RGN_WinowHandler_s
{
    struct CamOsListHead_t handleToWinHandler;
    MI_RGN_WIN_HANDLER hWinHandler;
};

typedef struct MI_RGN_WinowHandler_s MI_RGN_WinowHandler_t;

struct MI_RGN_HandleListData_s
{
    struct CamOsListHead_t handleList;
    struct CamOsListHead_t handleToWinHandler;
    MI_S32 hHandle;
    MI_RGN_Attr_t stRegAttr;
    MI_RGN_CanvasInfo_t stCanvasInfo;
    MI_BOOL bGetCanvas;
};

typedef struct MI_RGN_HandleListData_s MI_RGN_HandleListData_t;

struct MI_RGN_HandleListHead_s
{
    struct CamOsListHead_t handleList;
    mi_rgn_WindowManger_t stWinManger;
    mi_rgn_BufferManager_t stBufManger;
    MI_BOOL bRegistManger;
    MI_BOOL bUsrInitFlag;
};

typedef struct MI_RGN_HandleListHead_s MI_RGN_HandleListHead_t;

struct mi_rgn_BufCntHead_s
{
    struct CamOsListHead_t listBufCnt;
    MI_U32 u32BufferCntKmalloc;
    MI_U32 u32BufferCntMma;
};

typedef struct mi_rgn_BufCntHead_s mi_rgn_BufCntHead_t;

struct mi_rgn_BufCntData_s
{
    struct CamOsListHead_t listBufCnt;
    MI_U32 u32Size;
    void *pAddr;
};

typedef struct mi_rgn_BufCntData_s mi_rgn_BufCntData_t;

struct MI_RGN_DumpFrontBufferInfo_s
{
    MI_BOOL bShow;
    MI_RGN_CanvasInfo_t stFrontBuf;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_U8 u8MulListCnt;
    MI_U8 u8OsdCnt;
};

typedef struct MI_RGN_DumpFrontBufferInfo_s MI_RGN_DumpFrontBufferInfo_t;

struct MI_RGN_DumpChnPortListHead_s
{
    struct CamOsListHead_t stListHead;
    struct CamOsListHead_t stDumpList;
    MI_U32 u32MagicNumber;
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_DumpFrontBufferInfo_t *pstFrontBuffer;
    MI_RGN_Size_t stCanvasWindow;
    MI_RGN_Size_t stScreenWindow;
    MI_U8 u8FrontBufferCount;
    MI_U16 u16BlitTimeoutCnt;
    MI_BOOL bRealtimeFlip;
};

typedef struct MI_RGN_DumpChnPortListHead_s MI_RGN_DumpChnPortListHead_t;

struct MI_RGN_DumpChnPort_s
{
    struct CamOsListHead_t stDumpList;
    MI_S32 hHandle;
    MI_RGN_Attr_t stRgnAttr;
    MI_RGN_CanvasInfo_t stBackgroundBuf;
    MI_RGN_ChnPortParam_t stChnPortPara;
};

typedef struct MI_RGN_DumpChnPort_s MI_RGN_DumpChnPort_t;

struct MI_RGN_DumpColortInv_s
{
    MI_U16 u16Th1;
    MI_U16 u16Th2;
    MI_U16 u16Th3;
    MI_U16 u16X;
    MI_U16 u16Y;
    MI_U16 u16W;
    MI_U16 u16H;
    MI_U16 u16BlkNumX;
    MI_U16 u16BlkNumY;
};

typedef struct MI_RGN_DumpColortInv_s MI_RGN_DumpColortInv_t;

static inline MI_S32 _MI_RGN_IMPL_CheckRgnOsdAttr(MI_RGN_OsdInitParam_t *pstOsdInitPara);
static MI_S32 _MI_RGN_IMPL_GetHandleListData(MI_RGN_HANDLE hHandle, MI_RGN_HandleListData_t **ppHandleListData);
static inline MI_S32 _MI_RGN_IMPL_CheckCanvasBufAttr(MI_RGN_CanvasInfo_t *pstCanvasInfo);
static MI_S32 _MI_RGN_IMPL_CheckCoverAttr(MI_RGN_Point_t *pstPonit, MI_RGN_CoverChnPortParam_t *pstCoverPara);
static MI_S32 _MI_RGN_IMPL_CheckOsdPosAttr(MI_RGN_Point_t *pstPonit, MI_RGN_PixelFormat_e ePixelFmt);
static MI_S32 _MI_RGN_IMPL_CheckOsdAlphaAttr(MI_RGN_OsdAlphaAttr_t *pstAttr);
static MI_S32 _MI_RGN_IMPL_CheckOsdColorInvAttr(MI_RGN_OsdInvertColorAttr_t *pstAttr, MI_RGN_Size_t *pstSize);
static MI_S32 _MI_RGN_IMPL_GetWindowListData(MI_RGN_HandleListData_t *pHandleListData, MI_RGN_ChnPort_t *pstChPort, MI_RGN_WinowHandler_t **ppstWinHandler);
static inline MI_S32 _MI_RGN_IMPL_ClearRgnBuffer(void);
static MI_S32 _MI_RGN_IMPL_GetCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpRegionAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_GetDumpListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_DumpChnPortListHead_t **ppstDumpListHead);
static MI_S32 _MI_RGN_IMPL_DumpInfoToFile(const MI_U8 *pszFileName, const MI_U8 *pszBuffer, MI_U32 u32Length);
static MI_S32 _MI_RGN_IMPL_DumpFrontBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpRgnBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpBufUsedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpChannelPortInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpPalette(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpDrawWorkPts(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpColorInvertAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_SetRgnScale(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_SetDispOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_SetFbListMaxCnt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_SetColorKeyMask(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DebugRgnWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_ForceUpdate(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_SetRealtimeFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
MI_S32 mi_rgn_MemAllocCnt(void *pAddr, MI_U32 u32Size, MI_BOOL bMode);
MI_S32 mi_rgn_MemCntPrint(void);
MI_S32 mi_rgn_MemFreeCnt(void *pAddr, MI_BOOL bMode);
MI_S32 mi_rgn_NotifyFrameDone(MI_RGN_ChnPort_t *pstChnPort);
MI_S32 mi_rgn_Init(MI_RGN_PaletteTable_t *pstPaletteTable);
MI_S32 mi_rgn_Deinit(void);
MI_S32 mi_rgn_Process(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdinf);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

MI_SYS_DRV_HANDLE hSysDrvHandle;

CamOsAtomic_t _gatInitDrvRefCnt;
static CamOsAtomic_t _gatImplInitRefCnt;
static CamOsTsem_t _gStBufCntSem;
static CamOsTsem_t _gstRgnListSem;
static CamOsTsem_t _gStRgnStateSem;
static mi_rgn_BufCntHead_t _gstBufCntHead = {
    .listBufCnt = CAM_OS_LIST_HEAD_INIT(_gstBufCntHead.listBufCnt),
};
static MI_RGN_HandleListHead_t _stRegionlist = {
    .handleList = CAM_OS_LIST_HEAD_INIT(_stRegionlist.handleList),
};
static mi_rgn_DrvCapability_t _gstCapablity;

static inline MI_S32 _MI_RGN_IMPL_CheckRgnOsdAttr(MI_RGN_OsdInitParam_t *pstOsdInitPara)
{
    MI_RGN_RANGE_CHECK(90, pstOsdInitPara->stSize.u32Height, _gstCapablity.u16OsdMinHeight, _gstCapablity.u16OsdMaxHeight,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(91, pstOsdInitPara->stSize.u32Width, _gstCapablity.u16OsdMinWidth, _gstCapablity.u16OsdMaxWidth,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    if (pstOsdInitPara->ePixelFmt >= E_MI_RGN_PIXEL_FORMAT_MAX || !_gstCapablity.bSupportFormat[pstOsdInitPara->ePixelFmt])
        return MI_ERR_RGN_ILLEGAL_PARAM;
    switch (pstOsdInitPara->ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            MI_RGN_ALIGN_CHECK(100, pstOsdInitPara->stSize.u32Width, 4,
                               DBG_ERR(100, "I2 format need to align up to 1 byte a pixel\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            MI_RGN_ALIGN_CHECK(103, pstOsdInitPara->stSize.u32Width, 2,
                               DBG_ERR(103, "I4 format need to align up to 1 byte a pixel\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
            break;
        default:
            break;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetHandleListData(MI_RGN_HANDLE hHandle, MI_RGN_HandleListData_t **ppHandleListData)
{
    MI_RGN_HandleListData_t *pstLd;

    MI_RGN_PTR_CHECK(120, ppHandleListData, MI_SYS_BUG(120));
    *ppHandleListData = NULL;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstLd, &_stRegionlist.handleList, handleList)
    {
        if (pstLd->hHandle == hHandle)
        {
            *ppHandleListData = pstLd;
            break;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_IMPL_CheckCanvasBufAttr(MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    MI_RGN_RANGE_CHECK(134, pstCanvasInfo->stSize.u32Height, _gstCapablity.u16OsdMinHeight, _gstCapablity.u16OsdMaxHeight,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(135, pstCanvasInfo->stSize.u32Width, _gstCapablity.u16OsdMinWidth, _gstCapablity.u16OsdMaxWidth,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    if (pstCanvasInfo->ePixelFmt >= E_MI_RGN_PIXEL_FORMAT_MAX)
        return MI_ERR_RGN_ILLEGAL_PARAM;
    switch (pstCanvasInfo->ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            MI_RGN_ALIGN_CHECK(142, pstCanvasInfo->stSize.u32Width, 4,
                               DBG_ERR(142, "I2 format need to align up to 1 byte a pixel\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            MI_RGN_ALIGN_CHECK(145, pstCanvasInfo->stSize.u32Width, 2,
                               DBG_ERR(145, "I4 format need to align up to 1 byte a pixel\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
            break;
        default:
            break;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckCoverAttr(MI_RGN_Point_t *pstPonit, MI_RGN_CoverChnPortParam_t *pstCoverPara)
{
    MI_SYS_BUG_ON(155, !pstCoverPara);
    MI_SYS_BUG_ON(156, !pstPonit);
    MI_RGN_RANGE_CHECK(158, pstCoverPara->stSize.u32Height, _gstCapablity.u16CoverMinHeight, _gstCapablity.u16CoverMaxHeight,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(159, pstCoverPara->stSize.u32Width, _gstCapablity.u16CoverMinWidth, _gstCapablity.u16CoverMaxWidth,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(160, pstPonit->u32Y, 0, _gstCapablity.u16CoverMaxHeight - 1, return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(161, pstPonit->u32X, 0, _gstCapablity.u16CoverMaxWidth - 1, return MI_ERR_RGN_ILLEGAL_PARAM);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckOsdPosAttr(MI_RGN_Point_t *pstPonit, MI_RGN_PixelFormat_e ePixelFmt)
{
    MI_SYS_BUG_ON(167, !pstPonit);
    if (ePixelFmt >= E_MI_RGN_PIXEL_FORMAT_MAX)
        return MI_ERR_RGN_ILLEGAL_PARAM;
    MI_RGN_RANGE_CHECK(172, pstPonit->u32X, 0, _gstCapablity.u16OsdMaxWidth - 1, return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(173, pstPonit->u32Y, 0, _gstCapablity.u16OsdMaxHeight - 1, return MI_ERR_RGN_ILLEGAL_PARAM);
    switch (ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_I2:
            MI_RGN_ALIGN_CHECK(177, pstPonit->u32X, 4,
                               DBG_ERR(177, "I2 format need to align by 4 pixels\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
            break;
        case E_MI_RGN_PIXEL_FORMAT_I4:
            MI_RGN_ALIGN_CHECK(180, pstPonit->u32X, 2,
                               DBG_ERR(180, "I4 format need to align by 2 pixels\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
            break;
        default:
            break;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckOsdAlphaAttr(MI_RGN_OsdAlphaAttr_t *pstAttr)
{
    MI_SYS_BUG_ON(190, !pstAttr);
    if (pstAttr->eAlphaMode != E_MI_RGN_PIXEL_ALPHA && pstAttr->eAlphaMode != E_MI_RGN_CONSTANT_ALPHA)
    {
        DBG_ERR(198, "Alpha mode error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckOsdColorInvAttr(MI_RGN_OsdInvertColorAttr_t *pstAttr, MI_RGN_Size_t *pstSize)
{
    MI_SYS_BUG_ON(206, !pstAttr);
    MI_SYS_BUG_ON(207, !pstSize);
    if (pstAttr->bEnableColorInv)
    {
        DBG_INFO(211, "attachChn: WDiv=%d HDiv=%d\n", pstAttr->u16WDivNum, pstAttr->u16HDivNum);
        MI_RGN_RANGE_CHECK(212, pstAttr->u16WDivNum, (pstSize->u32Width + 63) / 64,
                           (pstSize->u32Width > 255 ? 256 : pstSize->u32Width), return MI_ERR_RGN_ILLEGAL_PARAM);
        MI_RGN_RANGE_CHECK(213, pstAttr->u16HDivNum, (pstSize->u32Height + 63) / 64,
                           (pstSize->u32Height > 255 ? 256 : pstSize->u32Height), return MI_ERR_RGN_ILLEGAL_PARAM);
        MI_RGN_RANGE_CHECK(214, (MI_U32)pstAttr->u16WDivNum * pstAttr->u16HDivNum, 1, 2048, return MI_ERR_RGN_ILLEGAL_PARAM);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetWindowListData(MI_RGN_HandleListData_t *pHandleListData, MI_RGN_ChnPort_t *pstChPort, MI_RGN_WinowHandler_t **ppstWinHandler)
{
    MI_RGN_WinowHandler_t *pos;
    MI_RGN_ChnPort_t stChnPortTmp;

    MI_RGN_PTR_CHECK(224, pHandleListData, MI_SYS_BUG(224));
    MI_RGN_PTR_CHECK(225, pstChPort, MI_SYS_BUG(225));
    *ppstWinHandler = NULL;
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pHandleListData->handleToWinHandler, handleToWinHandler)
    {
        _stRegionlist.stWinManger.fpGetChPort(pos->hWinHandler, &stChnPortTmp);
        if (stChnPortTmp.s32ChnId == pstChPort->s32ChnId && stChnPortTmp.s32DevId == pstChPort->s32DevId
            && stChnPortTmp.s32OutputPortId == pstChPort->s32OutputPortId && stChnPortTmp.eModId == pstChPort->eModId)
        {
            *ppstWinHandler = pos;
            break;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_IMPL_ClearRgnBuffer(void)
{
    MI_RGN_HandleListData_t *pstHl;
    MI_RGN_HandleListData_t *pstHlN;
    MI_RGN_WinowHandler_t *pstWl;
    MI_RGN_WinowHandler_t *pstWlN;

    CamOsTsemDown(&_gstRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHl, pstHlN, &_stRegionlist.handleList, handleList)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstWl, pstWlN, &pstHl->handleToWinHandler, handleToWinHandler)
        {
            _stRegionlist.stWinManger.fpDestroy(pstWl->hWinHandler);
            CAM_OS_LIST_DEL(&pstWl->handleToWinHandler);
            CamOsPrintf("\033[1;31mApps need check buffer clear flow. Driver clear window handler buffer %lx.\n\033[0m", pstWl->hWinHandler);
            mi_rgn_MemFreeCnt(pstWl, TRUE);
            CamOsMemRelease(pstWl);
        }
        if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            _stRegionlist.stBufManger.fpBufferDel(&pstHl->stCanvasInfo);
        }
        CAM_OS_LIST_DEL(&pstHl->handleList);
        CamOsPrintf("\033[1;31mApps need check buffer clear flow. Driver clear region handler %d.\n\033[0m", pstHl->hHandle);
        mi_rgn_MemFreeCnt(pstHl, TRUE);
        CamOsMemRelease(pstHl);
    }
    CamOsTsemUp(&_gstRgnListSem);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 i;

    handle.OnPrintOut(handle, "\n----------- Start dump region capability info ----------\n");
    handle.OnPrintOut(handle, "Module name : REGION\n");
    handle.OnPrintOut(handle, "\nLimitation :\n");
    for (i = 0; i < E_MI_RGN_PIXEL_FORMAT_MAX; i++)
    {
        handle.OnPrintOut(handle, "%-13s : fmt%4d %-11s\n", "Osd supported format", i,
                          _gstCapablity.bSupportFormat[i] ? "Support" : "Unsupport");
    }
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "Region handle", MI_RGN_MAX_HANDLE, MI_RGN_MAX_HANDLE - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "Vpe channel", _gstCapablity.u8VpeMaxChannelNum, _gstCapablity.u8VpeMaxChannelNum - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "Vpe port", _gstCapablity.u8VpeMaxPortNum, _gstCapablity.u8VpeMaxPortNum - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "Divp channel", _gstCapablity.u8DivpMaxChannelNum, _gstCapablity.u8DivpMaxChannelNum - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "Divp port", _gstCapablity.u8DivpMaxPortNum, _gstCapablity.u8DivpMaxPortNum - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "Ldc channel", _gstCapablity.u8LdcMaxChannelNum, _gstCapablity.u8LdcMaxChannelNum - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "Ldc port", _gstCapablity.u8LdcMaxPortNum, _gstCapablity.u8LdcMaxPortNum - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (each channel port)\n", "Osd attach", _gstCapablity.u8AttachedOsdCnt);
    handle.OnPrintOut(handle, "%-13s : %4d (each channel port)\n", "Cover attach", _gstCapablity.u8AttachedCoverCnt);
    handle.OnPrintOut(handle, "\nOsd support :\n");
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Width", _gstCapablity.u16OsdMinWidth, _gstCapablity.u16OsdMaxWidth);
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Height", _gstCapablity.u16OsdMinHeight, _gstCapablity.u16OsdMaxHeight);
    handle.OnPrintOut(handle, "  %-7s : %d frontbuffs\n", "HW mode", _gstCapablity.u8OsdHwModeCnt);
    handle.OnPrintOut(handle, "  %-7s : 0x%x \n", "Color key value", _gstCapablity.u32ColorKeyValue);
    handle.OnPrintOut(handle, "  %-7s : %-11s\n", "X pos overlap", _gstCapablity.bSupportXposOverlap ? "Support" : "Unsupport");
    handle.OnPrintOut(handle, "  %-7s : %-11s\n", "Overlap", _gstCapablity.bSupportOverlap ? "Support" : "Unsupport");
    handle.OnPrintOut(handle, "\nCover support :\n");
    handle.OnPrintOut(handle, "Size :\n");
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Width", _gstCapablity.u16CoverMinWidth, _gstCapablity.u16CoverMaxWidth);
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Height", _gstCapablity.u16CoverMinHeight, _gstCapablity.u16CoverMaxHeight);
    handle.OnPrintOut(handle, "  %-7s : Support\n", "Overlap");
    handle.OnPrintOut(handle, "-----------End dump region capability info ----------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpRegionAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_HandleListData_t *pstHl;

    handle.OnPrintOut(handle, "\n---------------------------------------------- Start dump region attr ----------------------------------------------\n");
    handle.OnPrintOut(handle, "%8s%13s%13s%13s%13s%13s%13s%13s\n", "Handle", "Type", "Width", "Height", "Stride", "Format", "VirAddr", "PhyAddr");
    CamOsTsemDown(&_gstRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHl, &_stRegionlist.handleList, handleList)
    {
        switch (pstHl->stRegAttr.eType)
        {
        case E_MI_RGN_TYPE_OSD:
            handle.OnPrintOut(handle, "%8d%13s%13d%13d%13d%13d%13x%13x\n", pstHl->hHandle, "OSD", pstHl->stRegAttr.stOsdInitParam.stSize.u32Width,
                              pstHl->stRegAttr.stOsdInitParam.stSize.u32Height, pstHl->stCanvasInfo.u32Stride,
                              pstHl->stRegAttr.stOsdInitParam.ePixelFmt, pstHl->stCanvasInfo.virtAddr, pstHl->stCanvasInfo.phyAddr);
            break;
        case E_MI_RGN_TYPE_COVER:
            handle.OnPrintOut(handle, "%8d%13s\n", pstHl->hHandle, "COVER");
            break;
        default:
            break;
        }
    }
    CamOsTsemUp(&_gstRgnListSem);
    handle.OnPrintOut(handle, "----------------------------------------------- End dump region attr -----------------------------------------------\n");

    return MI_SUCCESS;
}

static struct CamOsListHead_t _gDumpListHead = CAM_OS_LIST_HEAD_INIT(_gDumpListHead);

static MI_S32 _MI_RGN_IMPL_GetDumpListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_DumpChnPortListHead_t **ppstDumpListHead)
{
    MI_RGN_DumpChnPortListHead_t *pos;
    MI_RGN_DumpChnPortListHead_t *pstList;
    MI_U32 u32MagicNumber;
    MI_U32 u32Port;
    MI_U32 u32Chn;
    MI_U32 u32Mod;
    MI_U8 i;

    u32Mod = (MI_U8)pstChnPort->eModId;
    u32Chn = (MI_U8)pstChnPort->s32ChnId;
    u32Port = pstChnPort->s32OutputPortId;
    u32MagicNumber = (u32Mod << 16) | (u32Chn << 8) | u32Port;
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &_gDumpListHead, stListHead)
    {
        if (pos->u32MagicNumber == u32MagicNumber)
        {
            *ppstDumpListHead = pos;
            return MI_SUCCESS;
        }
        if (pos->u32MagicNumber > u32MagicNumber)
            break;
    }
    pstList = CamOsMemAlloc(sizeof(MI_RGN_DumpChnPortListHead_t));
    mi_rgn_MemAllocCnt(pstList, sizeof(MI_RGN_DumpChnPortListHead_t), TRUE);
    MI_SYS_BUG_ON(419, !pstList);
    pstList->u32MagicNumber = u32MagicNumber;
    memcpy(&pstList->stChnPort, pstChnPort, sizeof(MI_RGN_ChnPort_t));
    pstList->u8FrontBufferCount = _gstCapablity.u8OsdHwModeCnt;
    pstList->pstFrontBuffer = CamOsMemAlloc(sizeof(MI_RGN_DumpFrontBufferInfo_t) * pstList->u8FrontBufferCount);
    mi_rgn_MemAllocCnt(pstList->pstFrontBuffer, sizeof(MI_RGN_DumpFrontBufferInfo_t) * pstList->u8FrontBufferCount, TRUE);
    MI_SYS_BUG_ON(424, !pstList->pstFrontBuffer);
    for (i = 0; i < pstList->u8FrontBufferCount; i++)
    {
        _stRegionlist.stWinManger.fpGetFrontBuffer(i, &pstList->stChnPort, &pstList->pstFrontBuffer[i].stFrontBuf,
                                                   &pstList->pstFrontBuffer[i].stPoint, &pstList->pstFrontBuffer[i].bShow,
                                                   &pstList->pstFrontBuffer[i].stOsdAlphaAttr, &pstList->pstFrontBuffer[i].u8MulListCnt,
                                                   &pstList->pstFrontBuffer[i].u8OsdCnt);
    }
    _stRegionlist.stWinManger.fpGetChnPortInfo(&pstList->stChnPort, &pstList->stCanvasWindow, &pstList->stScreenWindow,
                                               &pstList->u16BlitTimeoutCnt, &pstList->bRealtimeFlip);
    CAM_OS_INIT_LIST_HEAD(&pstList->stDumpList);
    CAM_OS_LIST_ADD_TAIL(&pstList->stListHead, &pos->stListHead);
    *ppstDumpListHead = pstList;

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpInfoToFile(const MI_U8 *pszFileName, const MI_U8 *pszBuffer, MI_U32 u32Length)
{
    struct file *pFile;
    mm_segment_t stSeg;
    loff_t pos = 0;
    ssize_t writeBytes;

    pFile = filp_open((const char *)pszFileName, O_RDWR | O_CREAT, 0644);
    if (IS_ERR(pFile))
    {
        printk("Create file:%s error.\n", pszFileName);
        return -1;
    }
    stSeg = get_fs();
    set_fs(KERNEL_DS);
    writeBytes = vfs_write(pFile, (const char __user *)pszBuffer, u32Length, &pos);
    filp_close(pFile, NULL);
    set_fs(stSeg);

    return writeBytes;
}

static MI_S32 _MI_RGN_IMPL_DumpFrontBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 i;
    MI_RGN_ChnPort_t stChPort;
    MI_RGN_CanvasInfo_t stFrontBuff;
    MI_RGN_Point_t stPoint;
    MI_BOOL bShow = TRUE;
    MI_RGN_OsdAlphaAttr_t stAlphaAttr;
    MI_U8 u8BufCnt;
    MI_U8 u8OsdCnt;
    MI_U8 *pFileName;
    char *ps8After = NULL;
    MI_U8 *u8DumpAddr;

    pFileName = CamOsMemAlloc(256);
    mi_rgn_MemAllocCnt(pFileName, 256, TRUE);
    memset(pFileName, 0, 256);
    memset(&stChPort, 0, sizeof(MI_RGN_ChnPort_t));
    stChPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChPort.s32OutputPortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    stPoint.u32X = 0;
    stPoint.u32Y = 0;
    CamOsTsemDown(&_gstRgnListSem);
    for (i = 0; i < _gstCapablity.u8OsdHwModeCnt; i++)
    {
        memset(&stFrontBuff, 0, sizeof(MI_RGN_CanvasInfo_t));
        _stRegionlist.stWinManger.fpGetFrontBuffer(i, &stChPort, &stFrontBuff, &stPoint, &bShow, &stAlphaAttr, &u8BufCnt, &u8OsdCnt);
        if (stFrontBuff.phyAddr || stFrontBuff.stSize.u32Width || stFrontBuff.stSize.u32Height || stFrontBuff.u32Stride)
        {
            u8DumpAddr = mi_sys_Vmap(stFrontBuff.phyAddr, stFrontBuff.stSize.u32Height * stFrontBuff.u32Stride, TRUE);
            if (!u8DumpAddr)
            {
                DBG_EXIT_ERR(505, "Map error.\n");
                continue;
            }
            sprintf((char *)pFileName, "%s/Mod%d_Dev%d_Chn%d_Port%d_frontBuf%d_fmt%d_%dX%d_stride%d", argv[5], stChPort.eModId,
                    stChPort.s32DevId, stChPort.s32ChnId, stChPort.s32OutputPortId, i, stFrontBuff.ePixelFmt, stFrontBuff.stSize.u32Width,
                    stFrontBuff.stSize.u32Height, stFrontBuff.u32Stride);
            _MI_RGN_IMPL_DumpInfoToFile(pFileName, u8DumpAddr, stFrontBuff.stSize.u32Height * stFrontBuff.u32Stride);
            mi_sys_UnVmap(u8DumpAddr);
            handle.OnPrintOut(handle, "dump Mod %d Dev %d chn %d port %d frontbuff info to %s\n", stChPort.eModId, stChPort.s32DevId,
                              stChPort.s32ChnId, stChPort.s32OutputPortId, pFileName);
        }
    }
    CamOsTsemUp(&_gstRgnListSem);
    mi_rgn_MemFreeCnt(pFileName, TRUE);
    CamOsMemRelease(pFileName);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpRgnBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 *pFileName;
    MI_RGN_HandleListData_t *pstHl = NULL;
    char *ps8After = NULL;
    MI_HANDLE hHandle;
    MI_U8 *u8DumpAddr;

    hHandle = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    pFileName = CamOsMemAlloc(256);
    mi_rgn_MemAllocCnt(pFileName, 256, TRUE);
    MI_SYS_BUG_ON(530, !pFileName);
    memset(pFileName, 0, 256);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHl);
    if (pstHl && pstHl->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
    {
        u8DumpAddr = mi_sys_Vmap(pstHl->stCanvasInfo.phyAddr, pstHl->stCanvasInfo.u32Stride * pstHl->stCanvasInfo.stSize.u32Height, TRUE);
        if (!u8DumpAddr)
        {
            DBG_EXIT_ERR(542, "Map error.\n");
            CamOsTsemUp(&_gstRgnListSem);
            mi_rgn_MemFreeCnt(pFileName, TRUE);
            CamOsMemRelease(pFileName);
            return MI_ERR_RGN_NOBUF;
        }
        sprintf((char *)pFileName, "%s/Rgn%d_canvasInfo_fmt%d_%dX%d_stride%d", argv[2], hHandle, pstHl->stCanvasInfo.ePixelFmt,
                pstHl->stCanvasInfo.stSize.u32Width, pstHl->stCanvasInfo.stSize.u32Height, pstHl->stCanvasInfo.u32Stride);
        _MI_RGN_IMPL_DumpInfoToFile(pFileName, u8DumpAddr, pstHl->stCanvasInfo.stSize.u32Height * pstHl->stCanvasInfo.u32Stride);
        mi_sys_UnVmap(u8DumpAddr);
        handle.OnPrintOut(handle, "dump rgn %d canvas info to %s\n", hHandle, pFileName);
    }
    CamOsTsemUp(&_gstRgnListSem);
    mi_rgn_MemFreeCnt(pFileName, TRUE);
    CamOsMemRelease(pFileName);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpBufUsedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    handle.OnPrintOut(handle, "\n---------------------------------------- Start dump info of buffers in used ----------------------------------------\n");
    CamOsTsemDown(&_gStBufCntSem);
    handle.OnPrintOut(handle, "Memory used:\n");
    handle.OnPrintOut(handle, "%-10s : %d bytes\n", "kmalloc", _gstBufCntHead.u32BufferCntKmalloc);
    handle.OnPrintOut(handle, "%-10s : %d bytes\n", "mma malloc", _gstBufCntHead.u32BufferCntMma);
    CamOsTsemUp(&_gStBufCntSem);
    handle.OnPrintOut(handle, "---------------------------------------- End dump info of buffers in used ------------------------------------------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpChannelPortInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 i;
    MI_RGN_ChnPort_t stChPort;
    MI_RGN_ChnPortParam_t stChnPortPara;
    MI_RGN_DumpChnPortListHead_t *pstDumpListHead = NULL;
    MI_RGN_HandleListData_t *pstHl;
    MI_RGN_WinowHandler_t *pstWl;
    MI_RGN_DumpChnPort_t *pstChnPort;
    MI_RGN_DumpChnPort_t *pstChnPortN;
    MI_RGN_DumpChnPortListHead_t *pos;
    MI_RGN_DumpChnPortListHead_t *posN;

    CamOsTsemDown(&_gstRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHl, &_stRegionlist.handleList, handleList)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstWl, &pstHl->handleToWinHandler, handleToWinHandler)
        {
            _stRegionlist.stWinManger.fpGetChPort(pstWl->hWinHandler, &stChPort);
            _stRegionlist.stWinManger.fpGetAttr(pstWl->hWinHandler, &stChnPortPara);
            pstChnPort = CamOsMemAlloc(sizeof(MI_RGN_DumpChnPort_t));
            mi_rgn_MemAllocCnt(pstChnPort, sizeof(MI_RGN_DumpChnPort_t), TRUE);
            MI_SYS_BUG_ON(603, !pstChnPort);
            pstChnPort->hHandle = pstHl->hHandle;
            memcpy(&pstChnPort->stRgnAttr, &pstHl->stRegAttr, sizeof(MI_RGN_Attr_t));
            memcpy(&pstChnPort->stBackgroundBuf, &pstHl->stCanvasInfo, sizeof(MI_RGN_CanvasInfo_t));
            memcpy(&pstChnPort->stChnPortPara, &stChnPortPara, sizeof(MI_RGN_ChnPortParam_t));
            _MI_RGN_IMPL_GetDumpListHead(&stChPort, &pstDumpListHead);
            CAM_OS_LIST_ADD_TAIL(&pstChnPort->stDumpList, &pstDumpListHead->stDumpList);
        }
    }
    CamOsTsemUp(&_gstRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &_gDumpListHead, stListHead)
    {
        handle.OnPrintOut(handle, "\n--------------------------------------- Start dump %s Channel %d port %d info -------------------------------------------------------\n",
                          MI_RGN_MODID_STR(pos->stChnPort.eModId), pos->stChnPort.s32ChnId, pos->stChnPort.s32OutputPortId);
        handle.OnPrintOut(handle, "--------------------------------------------------- ChnPort Info --------------------------------------------------------------------\n");
        handle.OnPrintOut(handle, "%17s%17s%17s%17s%17s%17s\n%17d%17d%17d%17d%17d%17s\n", "CanvasWidth", "CanvasHeight", "ScreenWidth",
                          "ScreenHeight", "BlitTimeouCnt", "RealtimeFlip", pos->stCanvasWindow.u32Width, pos->stCanvasWindow.u32Height,
                          pos->stScreenWindow.u32Width, pos->stScreenWindow.u32Height, pos->u16BlitTimeoutCnt,
                          pos->bRealtimeFlip ? "Enable" : "Disable");
        handle.OnPrintOut(handle, "-------------------------------------------------- frontbuff info ------------------------------------------------------------------\n");
        handle.OnPrintOut(handle, "%6s%6s%9s%9s%6s%8s%9s%9s%9s%9s%10s%9s%8s%8s%7s%7s\n", "Index", "bShow", "OffsetX", "OffsetY", "Width",
                          "Height", "Stride", "Format", "VirAddr", "PhyAddr", "AlphaMode", "AlphaVal", "BgAlpha", "FgAlpha", "BufCnt", "OsdCnt");
        for (i = 0; i < pos->u8FrontBufferCount; i++)
        {
            if (pos->pstFrontBuffer[i].stOsdAlphaAttr.eAlphaMode == E_MI_RGN_PIXEL_ALPHA)
            {
                handle.OnPrintOut(handle, "%6d%6d%9d%9d%6d%8d%9d%9d%9x%9llx%10s%9s%8d%8d%7d%7d\n", i, pos->pstFrontBuffer[i].bShow,
                                  pos->pstFrontBuffer[i].stPoint.u32X, pos->pstFrontBuffer[i].stPoint.u32Y,
                                  pos->pstFrontBuffer[i].stFrontBuf.stSize.u32Width, pos->pstFrontBuffer[i].stFrontBuf.stSize.u32Height,
                                  pos->pstFrontBuffer[i].stFrontBuf.u32Stride, pos->pstFrontBuffer[i].stFrontBuf.ePixelFmt,
                                  pos->pstFrontBuffer[i].stFrontBuf.virtAddr, pos->pstFrontBuffer[i].stFrontBuf.phyAddr, "Pixel", "",
                                  pos->pstFrontBuffer[i].stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha,
                                  pos->pstFrontBuffer[i].stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha,
                                  pos->pstFrontBuffer[i].u8MulListCnt, pos->pstFrontBuffer[i].u8OsdCnt);
            }
            else if (pos->pstFrontBuffer[i].stOsdAlphaAttr.eAlphaMode == E_MI_RGN_CONSTANT_ALPHA)
            {
                handle.OnPrintOut(handle, "%6d%6d%9d%9d%6d%8d%9d%9d%9x%9llx%10s%9d%8s%8s%7d%7d\n", i, pos->pstFrontBuffer[i].bShow,
                                  pos->pstFrontBuffer[i].stPoint.u32X, pos->pstFrontBuffer[i].stPoint.u32Y,
                                  pos->pstFrontBuffer[i].stFrontBuf.stSize.u32Width, pos->pstFrontBuffer[i].stFrontBuf.stSize.u32Height,
                                  pos->pstFrontBuffer[i].stFrontBuf.u32Stride, pos->pstFrontBuffer[i].stFrontBuf.ePixelFmt,
                                  pos->pstFrontBuffer[i].stFrontBuf.virtAddr, pos->pstFrontBuffer[i].stFrontBuf.phyAddr, "Constant",
                                  pos->pstFrontBuffer[i].stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha, "", "",
                                  pos->pstFrontBuffer[i].u8MulListCnt, pos->pstFrontBuffer[i].u8OsdCnt);
            }
            else
            {
                MI_SYS_BUG(646);
            }
        }
        mi_rgn_MemFreeCnt(pos->pstFrontBuffer, TRUE);
        CamOsMemRelease(pos->pstFrontBuffer);
        handle.OnPrintOut(handle, "--------------------------------------------------- region info --------------------------------------------------------------------\n");
        handle.OnPrintOut(handle, "%8s%7s%7s%7s%9s%7s%7s%7s%10s%10s%8s%9s%9s%10s%8s%8s\n", "Handle", "Type", "bShow", "Layer", "Color", "Width",
                          "Height", "Stride", "PositionX", "PositionY", "Format", "VirAddr", "PhyAddr", "AlphaMode", "BgAlpha", "FgAlpha");
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnPort, pstChnPortN, &pos->stDumpList, stDumpList)
        {
            if (pstChnPort->stRgnAttr.eType == E_MI_RGN_TYPE_OSD)
            {
                if (pstChnPort->stChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr.eAlphaMode == E_MI_RGN_PIXEL_ALPHA)
                {
                    handle.OnPrintOut(handle, "%8d%7s%7d%7d%9s%7d%7d%7d%10d%10d%8d%9x%9llx%10s%8d%8d\n", pstChnPort->hHandle, "OSD",
                                      pstChnPort->stChnPortPara.bShow, pstChnPort->stChnPortPara.unPara.stOsdChnPort.u32Layer, "",
                                      pstChnPort->stRgnAttr.stOsdInitParam.stSize.u32Width, pstChnPort->stRgnAttr.stOsdInitParam.stSize.u32Height,
                                      pstChnPort->stBackgroundBuf.u32Stride, pstChnPort->stChnPortPara.stPoint.u32X,
                                      pstChnPort->stChnPortPara.stPoint.u32Y, pstChnPort->stRgnAttr.stOsdInitParam.ePixelFmt,
                                      pstChnPort->stBackgroundBuf.virtAddr, pstChnPort->stBackgroundBuf.phyAddr, "Pixel",
                                      pstChnPort->stChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha,
                                      pstChnPort->stChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha);
                }
                else if (pstChnPort->stChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr.eAlphaMode == E_MI_RGN_CONSTANT_ALPHA)
                {
                    handle.OnPrintOut(handle, "%8d%7s%7d%7d%9s%7d%7d%7d%10d%10d%8d%9x%9llx%10s%8d\n", pstChnPort->hHandle, "OSD",
                                      pstChnPort->stChnPortPara.bShow, pstChnPort->stChnPortPara.unPara.stOsdChnPort.u32Layer, "",
                                      pstChnPort->stRgnAttr.stOsdInitParam.stSize.u32Width, pstChnPort->stRgnAttr.stOsdInitParam.stSize.u32Height,
                                      pstChnPort->stBackgroundBuf.u32Stride, pstChnPort->stChnPortPara.stPoint.u32X,
                                      pstChnPort->stChnPortPara.stPoint.u32Y, pstChnPort->stRgnAttr.stOsdInitParam.ePixelFmt,
                                      pstChnPort->stBackgroundBuf.virtAddr, pstChnPort->stBackgroundBuf.phyAddr, "Constant",
                                      pstChnPort->stChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha);
                }
                else
                {
                    MI_SYS_BUG(678);
                }
            }
            else if (pstChnPort->stRgnAttr.eType == E_MI_RGN_TYPE_COVER)
            {
                handle.OnPrintOut(handle, "%8d%7s%7d%7d%9x%7d%7d%7s%10d%10d%8s%9s%9s\n", pstChnPort->hHandle, "COVER",
                                  pstChnPort->stChnPortPara.bShow, pstChnPort->stChnPortPara.unPara.stCoverChnPort.u32Layer,
                                  pstChnPort->stChnPortPara.unPara.stCoverChnPort.u32Color,
                                  pstChnPort->stChnPortPara.unPara.stCoverChnPort.stSize.u32Width,
                                  pstChnPort->stChnPortPara.unPara.stCoverChnPort.stSize.u32Height, "",
                                  pstChnPort->stChnPortPara.stPoint.u32X, pstChnPort->stChnPortPara.stPoint.u32Y, "", "", "");
            }
            CAM_OS_LIST_DEL(&pstChnPort->stDumpList);
            mi_rgn_MemFreeCnt(pstChnPort, TRUE);
            CamOsMemRelease(pstChnPort);
        }
        handle.OnPrintOut(handle, "--------------------------------------- End dump Mod %d Dev %d Channel %d port %d info --------------------------------------------------------\n",
                          pos->stChnPort.eModId == E_MI_RGN_MODID_VPE ? "Vpe" : "Divp", pos->stChnPort.s32DevId, pos->stChnPort.s32ChnId, pos->stChnPort.s32OutputPortId);
        CAM_OS_LIST_DEL(&pos->stListHead);
        mi_rgn_MemFreeCnt(pos, TRUE);
        CamOsMemRelease(pos);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpPalette(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_PaletteTable_t *pstPalette;
    MI_U16 u16Idx;

    pstPalette = CamOsMemAlloc(sizeof(MI_RGN_PaletteTable_t));
    mi_rgn_MemAllocCnt(pstPalette, sizeof(MI_RGN_PaletteTable_t), TRUE);
    MI_SYS_BUG_ON(713, !pstPalette);
    handle.OnPrintOut(handle, "\n------------------------------------- Start dump palette--------------------------------------------------------------\n");
    handle.OnPrintOut(handle, "%8s%8s%8s%8s%8s\n", "Index", "Alpha", "Red", "Green", "Blue");
    _stRegionlist.stWinManger.fpGetPalette(pstPalette);
    for (u16Idx = 0; u16Idx < MI_RGN_MAX_PALETTE_TABLE_NUM; u16Idx++)
    {
        handle.OnPrintOut(handle, "%8d%8x%8x%8x%8x\n", u16Idx, pstPalette->astElement[u16Idx].u8Alpha, pstPalette->astElement[u16Idx].u8Red,
                          pstPalette->astElement[u16Idx].u8Green, pstPalette->astElement[u16Idx].u8Blue);
    }
    handle.OnPrintOut(handle, "------------------------------------- End dump palette--------------------------------------------------------------\n");
    mi_rgn_MemFreeCnt(pstPalette, TRUE);
    CamOsMemRelease(pstPalette);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpDrawWorkPts(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 i;
    mi_rgn_DrawWorkInfo_t stDrawWorkInfo[20];

    _stRegionlist.stWinManger.fpGetDrawWorkPts(stDrawWorkInfo);
    handle.OnPrintOut(handle, "| %3s | %3s | %3s | %3s | %3s | %20s | %20s | %20s | %9s | %9s |\n", "Idx", "Mod", "Dev", "Chn", "Por",
                      "EnqueuePts(ns)", "BlitStartPts(ns)", "BlitEndPts(ns)", "Bs-Eq(ns)", "Be-Bs(ns)");
    handle.OnPrintOut(handle, "| %3s | %3s | %3s | %3s | %3s | %20s | %20s | %20s | %9s | %9s |\n", "---", "---", "---", "---", "---",
                      "--------------------", "--------------------", "--------------------", "---------", "---------");
    for (i = 0; i < 20; i++)
    {
        handle.OnPrintOut(handle, "| %3d | %3u | %3u | %3u | %3u | %20llu | %20llu | %20llu | %9llu | %9llu |\n", i,
                          stDrawWorkInfo[i].stChnPort.eModId, stDrawWorkInfo[i].stChnPort.s32DevId, stDrawWorkInfo[i].stChnPort.s32ChnId,
                          stDrawWorkInfo[i].stChnPort.s32OutputPortId, stDrawWorkInfo[i].stDrawWorkPts.u64EnqDrawWorkPts,
                          stDrawWorkInfo[i].stDrawWorkPts.u64BlitStartPts, stDrawWorkInfo[i].stDrawWorkPts.u64BlitEndPts,
                          stDrawWorkInfo[i].stDrawWorkPts.u64BlitStartPts - stDrawWorkInfo[i].stDrawWorkPts.u64EnqDrawWorkPts,
                          stDrawWorkInfo[i].stDrawWorkPts.u64BlitEndPts - stDrawWorkInfo[i].stDrawWorkPts.u64BlitStartPts);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpColorInvertAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChPort;
    MI_RGN_ChnPortParam_t stChnPortPara;
    MI_RGN_DumpChnPortListHead_t *pstDumpListHead = NULL;
    MI_RGN_HandleListData_t *pstHl;
    MI_RGN_WinowHandler_t *pstWl;
    MI_RGN_DumpChnPort_t *pstChnPort;
    MI_RGN_DumpChnPort_t *pstChnPortN;
    MI_RGN_DumpChnPortListHead_t *pos;
    MI_RGN_DumpChnPortListHead_t *posN;
    MI_RGN_DumpColortInv_t stColInvCfg;
    MI_U8 u8AreaId = 0;
    MI_RGN_OsdChnPortParam_t *pstOsdParam;

    CamOsTsemDown(&_gstRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHl, &_stRegionlist.handleList, handleList)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstWl, &pstHl->handleToWinHandler, handleToWinHandler)
        {
            _stRegionlist.stWinManger.fpGetChPort(pstWl->hWinHandler, &stChPort);
            _stRegionlist.stWinManger.fpGetAttr(pstWl->hWinHandler, &stChnPortPara);
            pstChnPort = CamOsMemAlloc(sizeof(MI_RGN_DumpChnPort_t));
            mi_rgn_MemAllocCnt(pstChnPort, sizeof(MI_RGN_DumpChnPort_t), TRUE);
            MI_SYS_BUG_ON(779, !pstChnPort);
            pstChnPort->hHandle = pstHl->hHandle;
            memcpy(&pstChnPort->stRgnAttr, &pstHl->stRegAttr, sizeof(MI_RGN_Attr_t));
            memcpy(&pstChnPort->stBackgroundBuf, &pstHl->stCanvasInfo, sizeof(MI_RGN_CanvasInfo_t));
            memcpy(&pstChnPort->stChnPortPara, &stChnPortPara, sizeof(MI_RGN_ChnPortParam_t));
            _MI_RGN_IMPL_GetDumpListHead(&stChPort, &pstDumpListHead);
            CAM_OS_LIST_ADD_TAIL(&pstChnPort->stDumpList, &pstDumpListHead->stDumpList);
        }
    }
    CamOsTsemUp(&_gstRgnListSem);
    handle.OnPrintOut(handle, "\n---------------------------------------------- Start dump color invert info ----------------------------------------------\n");
    handle.OnPrintOut(handle, "%8s%10s%7s%8s%11s%6s%6s%7s%8s%9s%11s%5s%5s%5s%6s%6s\n", "Handle", "OsdLayer", "bShow", "AreaId", "BColorInv",
                      "PosX", "PosY", "Width", "Height", "InvMode", "Threshold", "Th1", "Th2", "Th3", "DivW", "DivH");
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &_gDumpListHead, stListHead)
    {
        mi_rgn_MemFreeCnt(pos->pstFrontBuffer, TRUE);
        CamOsMemRelease(pos->pstFrontBuffer);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnPort, pstChnPortN, &pos->stDumpList, stDumpList)
        {
            if (pstChnPort->stRgnAttr.eType == E_MI_RGN_TYPE_OSD)
            {
                pstOsdParam = &pstChnPort->stChnPortPara.unPara.stOsdChnPort;
                memset(&stColInvCfg, 0, sizeof(MI_RGN_DumpColortInv_t));
                switch (pstOsdParam->stColorInvertAttr.eInvertColorMode)
                {
                    case E_MI_RGN_ABOVE_LUMA_THRESHOLD:
                        stColInvCfg.u16Th1 = (256 + pstOsdParam->stColorInvertAttr.u16LumaThreshold) >> 1;
                        stColInvCfg.u16Th2 = (256 - pstOsdParam->stColorInvertAttr.u16LumaThreshold) >> 1;
                        break;
                    case E_MI_RGN_BELOW_LUMA_THRESHOLD:
                        stColInvCfg.u16Th1 = pstOsdParam->stColorInvertAttr.u16LumaThreshold >> 1;
                        stColInvCfg.u16Th2 = pstOsdParam->stColorInvertAttr.u16LumaThreshold >> 1;
                        break;
                    default:
                        DBG_ERR(821, "Error invert Color mode!\n");
                        break;
                }
                stColInvCfg.u16Th3 = 0;
                if (pstOsdParam->stColorInvertAttr.bEnableColorInv)
                {
                    stColInvCfg.u16X = pstChnPort->stChnPortPara.stPoint.u32X;
                    stColInvCfg.u16Y = pstChnPort->stChnPortPara.stPoint.u32Y;
                    stColInvCfg.u16W = pstChnPort->stRgnAttr.stOsdInitParam.stSize.u32Width;
                    stColInvCfg.u16H = pstChnPort->stRgnAttr.stOsdInitParam.stSize.u32Height;
                    stColInvCfg.u16BlkNumX = pstOsdParam->stColorInvertAttr.u16WDivNum;
                    stColInvCfg.u16BlkNumY = pstOsdParam->stColorInvertAttr.u16HDivNum;
                }
                handle.OnPrintOut(handle, "%8d%10d%7d%8d%11d%6d%6d%7d%8d%9d%11d%5d%5d%5d%6d%6d\n", pstChnPort->hHandle, pstOsdParam->u32Layer,
                                  pstChnPort->stChnPortPara.bShow, u8AreaId, pstOsdParam->stColorInvertAttr.bEnableColorInv, stColInvCfg.u16X,
                                  stColInvCfg.u16Y, stColInvCfg.u16W, stColInvCfg.u16H, pstOsdParam->stColorInvertAttr.eInvertColorMode,
                                  pstOsdParam->stColorInvertAttr.u16LumaThreshold, stColInvCfg.u16Th1, stColInvCfg.u16Th2, stColInvCfg.u16Th3,
                                  stColInvCfg.u16BlkNumX, stColInvCfg.u16BlkNumY);
                u8AreaId++;
            }
            CAM_OS_LIST_DEL(&pstChnPort->stDumpList);
            mi_rgn_MemFreeCnt(pstChnPort, TRUE);
            CamOsMemRelease(pstChnPort);
        }
        CAM_OS_LIST_DEL(&pos->stListHead);
        mi_rgn_MemFreeCnt(pos, TRUE);
        CamOsMemRelease(pos);
    }
    handle.OnPrintOut(handle, "---------------------------------------------- End dump color invert info ------------------------------------------------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_SetRgnScale(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_Size_t stSrcSize;
    MI_RGN_Point_t stSrcPoint;
    MI_RGN_Size_t stDstSize;
    MI_RGN_Point_t stDstPoint;
    char *ps8After = NULL;

    stChnPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChnPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChnPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChnPort.s32OutputPortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    stSrcSize.u32Width = CamOsStrtoul((const char *)argv[5], &ps8After, 10);
    stSrcSize.u32Height = CamOsStrtoul((const char *)argv[6], &ps8After, 10);
    stSrcPoint.u32X = CamOsStrtoul((const char *)argv[7], &ps8After, 10);
    stSrcPoint.u32Y = CamOsStrtoul((const char *)argv[8], &ps8After, 10);
    stDstSize.u32Width = CamOsStrtoul((const char *)argv[9], &ps8After, 10);
    stDstSize.u32Height = CamOsStrtoul((const char *)argv[10], &ps8After, 10);
    stDstPoint.u32X = CamOsStrtoul((const char *)argv[11], &ps8After, 10);
    stDstPoint.u32Y = CamOsStrtoul((const char *)argv[12], &ps8After, 10);
    CamOsTsemDown(&_gStRgnStateSem);
    _stRegionlist.stWinManger.fpScaleRect(&stChnPort, &stSrcSize, &stSrcPoint, &stDstSize, &stDstPoint);
    CamOsTsemUp(&_gStRgnStateSem);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_SetDispOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_U8 u8Idx;
    MI_BOOL bOff;
    char *ps8After = NULL;

    memset(&stChnPort, 0, sizeof(MI_RGN_ChnPort_t));
    stChnPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChnPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChnPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChnPort.s32OutputPortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    u8Idx = CamOsStrtoul((const char *)argv[5], &ps8After, 10);
    bOff = CamOsStrtoul((const char *)argv[6], &ps8After, 10);
    _stRegionlist.stWinManger.fpDisplayOnOff(&stChnPort, u8Idx, !bOff);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_SetFbListMaxCnt(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_BOOL bSetByUsr;
    MI_U8 u8SetVal;
    char *ps8After = NULL;

    memset(&stChnPort, 0, sizeof(MI_RGN_ChnPort_t));
    stChnPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChnPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChnPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChnPort.s32OutputPortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    bSetByUsr = CamOsStrtoul((const char *)argv[5], &ps8After, 10);
    u8SetVal = CamOsStrtoul((const char *)argv[6], &ps8After, 10);
    _stRegionlist.stWinManger.fpSetFbListCnt(&stChnPort, bSetByUsr, u8SetVal);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_SetColorKeyMask(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32ColorKeyMask;
    MI_U8 *pu8Str;

    pu8Str = argv[1];
    if (pu8Str)
    {
        if (pu8Str[0] == '0' && (pu8Str[1] == 'x' || pu8Str[1] == 'X'))
            pu8Str += 2;
        sscanf((const char *)pu8Str, "%x", &u32ColorKeyMask);
        _stRegionlist.stBufManger.fpBufferSetColorKeyMask(u32ColorKeyMask);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DebugRgnWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    char *ps8After = NULL;

    stChnPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChnPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChnPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChnPort.s32OutputPortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    CamOsTsemDown(&_gStRgnStateSem);
    _stRegionlist.stWinManger.fpDebugRgnWin(&stChnPort);
    CamOsTsemUp(&_gStRgnStateSem);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_ForceUpdate(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_HandleListData_t *pstLd = NULL;
    MI_RGN_WinowHandler_t *pstWh;
    char *ps8After = NULL;
    MI_HANDLE hHandle;

    hHandle = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    MI_RGN_INIT_CHECK(968, return MI_ERR_RGN_NOTREADY);
    MI_RGN_HANDLE_CHECK(969, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(975, "Handle not found.\n");
        goto EXIT;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(982, "Region is not osd.\n");
        goto EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        _stRegionlist.stWinManger.fpCheckFrontBufferBusy(pstWh->hWinHandler);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        _stRegionlist.stWinManger.fpBlitOsdFrontBuffer(pstWh->hWinHandler);
    }
EXIT:
    CamOsTsemUp(&_gstRgnListSem);

    return s32ErrorCode;
}

static MI_S32 _MI_RGN_IMPL_SetRealtimeFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_BOOL bOnOff;
    char *ps8After = NULL;

    stChnPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChnPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChnPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChnPort.s32OutputPortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    bOnOff = CamOsStrtoul((const char *)argv[5], &ps8After, 10);
    CamOsTsemDown(&_gStRgnStateSem);
    _stRegionlist.stWinManger.fpSetRealtimeFilp(&stChnPort, bOnOff);
    CamOsTsemUp(&_gStRgnStateSem);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    _MI_RGN_IMPL_GetCapability(handle, u32DevId, 0, NULL, pUsrData);
    _MI_RGN_IMPL_DumpRegionAttr(handle, u32DevId, 0, NULL, pUsrData);
    _MI_RGN_IMPL_DumpChannelPortInfo(handle, u32DevId, 0, NULL, pUsrData);
    _MI_RGN_IMPL_DumpColorInvertAttr(handle, u32DevId, 0, NULL, pUsrData);
    _MI_RGN_IMPL_DumpBufUsedInfo(handle, u32DevId, 0, NULL, pUsrData);

    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32Data = 6;

    handle.OnPrintOut(handle, "Hello %d %s %x %p %u %ld %lu %lx %llx\n", u32Data, "haha", u32Data, &u32Data, u32Data, u32Data, u32Data,
                      u32Data, (MI_U64)u32Data);

    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Init(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;
    MI_RGN_PaletteTable_t *pstUsrPaletteTable = pstPaletteTable;
    MI_RGN_PaletteTable_t *pstPaletteTableAlloc;

    MI_RGN_PTR_CHECK(1050, pstUsrPaletteTable, return MI_ERR_RGN_NULL_PTR);
    if (_stRegionlist.bUsrInitFlag == TRUE)
        return MI_ERR_RGN_BUSY;
    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_RGN;
    pstModuleProcfsOps.OnDumpDevAttr = _MI_RGN_IMPL_OnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = NULL;
    pstModuleProcfsOps.OnDumpInputPortAttr = NULL;
    pstModuleProcfsOps.OnDumpOutPortAttr = NULL;
    pstModuleProcfsOps.OnHelp = _MI_RGN_IMPL_OnHelp;
    hSysDrvHandle = mi_sys_RegisterDev(&stModInfo, NULL, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!hSysDrvHandle)
    {
        DBG_EXIT_ERR(1085, "mi_sys_RegisterDev error.\n");
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    mi_sys_RegistCommand((MI_U8 *)"getcap", 0, _MI_RGN_IMPL_GetCapability, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"dumprgn", 0, _MI_RGN_IMPL_DumpRegionAttr, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"dumpchport", 0, _MI_RGN_IMPL_DumpChannelPortInfo, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"bufcnt", 0, _MI_RGN_IMPL_DumpBufUsedInfo, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"dumpRgnBuf", 2, _MI_RGN_IMPL_DumpRgnBufToFile, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"dumpFrontBuf", 5, _MI_RGN_IMPL_DumpFrontBufToFile, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"dumpPalette", 0, _MI_RGN_IMPL_DumpPalette, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"dumpDrawWorkPts", 0, _MI_RGN_IMPL_DumpDrawWorkPts, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"setDispOnOff", 6, _MI_RGN_IMPL_SetDispOnOff, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"setFbListMaxCnt", 6, _MI_RGN_IMPL_SetFbListMaxCnt, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"forceUpdate", 1, _MI_RGN_IMPL_ForceUpdate, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"dumpColorInvert", 0, _MI_RGN_IMPL_DumpColorInvertAttr, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"setRgnScale", 12, _MI_RGN_IMPL_SetRgnScale, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"setcolorkeymask", 1, _MI_RGN_IMPL_SetColorKeyMask, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"debugRgnWin", 4, _MI_RGN_IMPL_DebugRgnWin, hSysDrvHandle);
    mi_sys_RegistCommand((MI_U8 *)"setRealtimeFlip", 5, _MI_RGN_IMPL_SetRealtimeFlip, hSysDrvHandle);
    if (!access_ok(VERIFY_READ, pstUsrPaletteTable, sizeof(MI_RGN_PaletteTable_t)))
    {
        DBG_ERR(1111, "palette point error!\n");
        return MI_ERR_RGN_NULL_PTR;
    }
    pstPaletteTableAlloc = CamOsMemAlloc(sizeof(MI_RGN_PaletteTable_t));
    mi_rgn_MemAllocCnt(pstPaletteTableAlloc, sizeof(MI_RGN_PaletteTable_t), TRUE);
    MI_SYS_BUG_ON(1116, !pstPaletteTableAlloc);
    CamOsCopyFromUpperLayer(pstPaletteTableAlloc, pstUsrPaletteTable, sizeof(MI_RGN_PaletteTable_t));
    mi_rgn_DrvInit();
    mi_rgn_DrvInitBufWork();
    mi_rgn_Init(pstPaletteTableAlloc);
    memset(&_gstCapablity, 0, sizeof(mi_rgn_DrvCapability_t));
    _stRegionlist.stWinManger.fpGetCapability(&_gstCapablity);
    mi_rgn_MemFreeCnt(pstPaletteTableAlloc, TRUE);
    CamOsMemRelease(pstPaletteTableAlloc);
    _stRegionlist.bUsrInitFlag = TRUE;

    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_DeInit(void)
{
    if (_stRegionlist.bUsrInitFlag == FALSE)
        return MI_ERR_RGN_BUSY;
    _stRegionlist.bUsrInitFlag = FALSE;
    _MI_RGN_IMPL_ClearRgnBuffer();
    mi_rgn_Deinit();
    mi_rgn_DrvdeinitBufWork();
    mi_rgn_DrvDeinit();
    mi_rgn_MemCntPrint();
    if (hSysDrvHandle)
    {
        mi_sys_UnRegisterDev(hSysDrvHandle);
    }

    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Create(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_RGN_HandleListData_t *pstLd = NULL;
    MI_U8 au8BufName[30];

    DBG_ENTER(1163);
    MI_RGN_PTR_CHECK(1164, pstRegion, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_HANDLE_CHECK(1165, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    MI_RGN_INIT_CHECK(1166, return MI_ERR_RGN_NOTREADY);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (pstLd)
    {
        DBG_EXIT_ERR(1173, "Handle is exist.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    pstLd = CamOsMemAlloc(sizeof(MI_RGN_HandleListData_t));
    mi_rgn_MemAllocCnt(pstLd, sizeof(MI_RGN_HandleListData_t), TRUE);
    MI_RGN_PTR_CHECK(1181, pstLd, goto EXIT);
    memset(pstLd, 0, sizeof(MI_RGN_HandleListData_t));
    CAM_OS_INIT_LIST_HEAD(&pstLd->handleToWinHandler);
    switch (pstRegion->eType)
    {
        case E_MI_RGN_TYPE_OSD:
            if (_MI_RGN_IMPL_CheckRgnOsdAttr(&pstRegion->stOsdInitParam) != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1199, "Check osd attr error!\n");
                goto FREE;
            }
            pstLd->stCanvasInfo.ePixelFmt = pstRegion->stOsdInitParam.ePixelFmt;
            pstLd->stCanvasInfo.stSize.u32Height = pstRegion->stOsdInitParam.stSize.u32Height;
            pstLd->stCanvasInfo.stSize.u32Width = pstRegion->stOsdInitParam.stSize.u32Width;
            memset(au8BufName, 0, sizeof(au8BufName));
            CamOsSnprintf((char *)au8BufName, sizeof(au8BufName), "rgn-bb_%d", hHandle);
            if (_stRegionlist.stBufManger.fpBufferAlloc(&pstLd->stCanvasInfo, NULL, au8BufName, TRUE) != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1212, "MiSys alloc buffer error!\n");
                mi_rgn_MemFreeCnt(pstLd, TRUE);
                CamOsMemRelease(pstLd);
                goto EXIT;
            }
            DBG_INFO(1218, "Canvas pa alloc %llx\n", pstLd->stCanvasInfo.phyAddr);
            break;
        case E_MI_RGN_TYPE_COVER:
            break;
        default:
            DBG_EXIT_ERR(1231, "Region type error!\n");
            goto FREE;
    }
    pstLd->hHandle = hHandle;
    memcpy(&pstLd->stRegAttr, pstRegion, sizeof(MI_RGN_Attr_t));
    DBG_INFO(1241, "handle %d\n", pstLd->hHandle);
    CAM_OS_LIST_ADD_TAIL(&pstLd->handleList, &_stRegionlist.handleList);
    CamOsTsemUp(&_gstRgnListSem);
    DBG_EXIT_OK(1245);

    return MI_SUCCESS;
FREE:
    mi_rgn_MemFreeCnt(pstLd, TRUE);
    CamOsMemRelease(pstLd);
    CamOsTsemUp(&_gstRgnListSem);

    return MI_ERR_RGN_ILLEGAL_PARAM;
EXIT:
    CamOsTsemUp(&_gstRgnListSem);

    return MI_ERR_RGN_NOMEM;
}

MI_S32 MI_RGN_IMPL_Destroy(MI_RGN_HANDLE hHandle)
{
    MI_RGN_HandleListData_t *pstLd = NULL;
    MI_RGN_WinowHandler_t *pstWh;
    MI_RGN_WinowHandler_t *pstWhN;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_RGN_INIT_CHECK(1257, return MI_ERR_RGN_NOTREADY);
    MI_RGN_HANDLE_CHECK(1258, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1265, "Handle not found.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstWh, pstWhN, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        _stRegionlist.stWinManger.fpDestroy(pstWh->hWinHandler);
        CAM_OS_LIST_DEL(&pstWh->handleToWinHandler);
        mi_rgn_MemFreeCnt(pstWh, TRUE);
        CamOsMemRelease(pstWh);
    }
    switch (pstLd->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            _stRegionlist.stBufManger.fpBufferDel(&pstLd->stCanvasInfo);
            break;
        case E_MI_RGN_TYPE_COVER:
            break;
        default:
            MI_SYS_BUG(1288);
    }
    CAM_OS_LIST_DEL(&pstLd->handleList);
    mi_rgn_MemFreeCnt(pstLd, TRUE);
    CamOsMemRelease(pstLd);
    CamOsTsemUp(&_gstRgnListSem);

    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_GetAttr(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_HandleListData_t *pstLd = NULL;

    MI_RGN_INIT_CHECK(1305, return MI_ERR_RGN_NOTREADY);
    MI_RGN_HANDLE_CHECK(1306, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    MI_RGN_PTR_CHECK(1307, pstRegion, return MI_ERR_RGN_NULL_PTR);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (pstLd)
    {
        memcpy(pstRegion, &pstLd->stRegAttr, sizeof(MI_RGN_Attr_t));
    }
    else
    {
        DBG_EXIT_ERR(1318, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
    }
    CamOsTsemUp(&_gstRgnListSem);

    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_SetBitMap(MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
    MI_S32 s32ErrorCode;
    MI_RGN_CanvasInfo_t stCanvasInfo;
    MI_RGN_HandleListData_t *pstLd = NULL;
    MI_RGN_WinowHandler_t *pstWh;
    MI_U32 u32Height;
    MI_U32 u32Width;
    MI_U32 u32Bits;
    MI_U32 u32CopyByte;
    MI_U8 *pAddr;
    void *pUsrData;
    MI_U16 i;

    MI_RGN_INIT_CHECK(1348, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1349, pstBitmap, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_PTR_CHECK(1350, pstBitmap->pData, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_HANDLE_CHECK(1351, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    CamOsTsemDown(&_gstRgnListSem);
    s32ErrorCode = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1358, "Handle not found.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(1366, "Reg type error.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstLd->bGetCanvas)
    {
        DBG_WRN(1373, "Warning! GetCavas by another process, so ignore SetBitMap\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_SUCCESS;
    }
    stCanvasInfo.ePixelFmt = pstBitmap->ePixelFormat;
    stCanvasInfo.stSize.u32Width = pstBitmap->stSize.u32Width;
    stCanvasInfo.stSize.u32Height = pstBitmap->stSize.u32Height;
    MI_RGN_PIXEL_BITS(1382, stCanvasInfo.ePixelFmt, stCanvasInfo.stSize.u32Width, u32Bits);
    if (!u32Bits)
    {
        DBG_EXIT_ERR(1385, "ePixelFmt not support %d!\n", pstBitmap->ePixelFormat);
        CamOsTsemUp(&_gstRgnListSem);
        return s32ErrorCode;
    }
    u32CopyByte = (u32Bits + 7) / 8;
    if (_MI_RGN_IMPL_CheckCanvasBufAttr(&stCanvasInfo) != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1393, "ePixelFmt error!\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstBitmap->ePixelFormat != pstLd->stCanvasInfo.ePixelFmt)
    {
        DBG_EXIT_ERR(1399, "Pix fmt not match.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    u32Width = (pstBitmap->stSize.u32Width < pstLd->stCanvasInfo.stSize.u32Width) ? pstBitmap->stSize.u32Width : pstLd->stCanvasInfo.stSize.u32Width;
    u32Height = (pstBitmap->stSize.u32Height < pstLd->stCanvasInfo.stSize.u32Height) ? pstBitmap->stSize.u32Height : pstLd->stCanvasInfo.stSize.u32Height;
    MI_RGN_PIXEL_BITS(1396, pstBitmap->ePixelFormat, u32Width, u32Bits);
    if (!u32Bits)
    {
        DBG_EXIT_ERR(1411, "internal ePixelFmt error %d!\n", pstLd->stCanvasInfo.ePixelFmt);
        CamOsTsemUp(&_gstRgnListSem);
        MI_SYS_BUG(1414);
    }
    pUsrData = pstBitmap->pData;
    if (!access_ok(VERIFY_READ, pUsrData, u32Height * u32CopyByte))
    {
        DBG_EXIT_ERR(1423, "User data error.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        _stRegionlist.stWinManger.fpCheckFrontBufferBusy(pstWh->hWinHandler);
    }
    pstLd->stCanvasInfo.virtAddr = (MI_VIRT)mi_sys_Vmap(pstLd->stCanvasInfo.phyAddr, pstLd->stCanvasInfo.u32Stride * u32Height, TRUE);
    pAddr = (MI_U8 *)pstLd->stCanvasInfo.virtAddr;
    if (!pAddr)
    {
        DBG_EXIT_ERR(1437, "User data error.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_NOMEM;
    }
    for (i = 0; i < u32Height; i++)
    {
        CamOsCopyFromUpperLayer(pAddr, pUsrData, (u32Bits + 7) / 8);
        pAddr += pstLd->stCanvasInfo.u32Stride;
        pUsrData += u32CopyByte;
    }
    mi_sys_VFlushInvCache((void *)pstLd->stCanvasInfo.virtAddr, pstLd->stCanvasInfo.u32Stride * u32Height);
    mi_sys_UnVmap((void *)pstLd->stCanvasInfo.virtAddr);
    pstLd->stCanvasInfo.virtAddr = 0;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        _stRegionlist.stWinManger.fpBlitOsdFrontBuffer(pstWh->hWinHandler);
    }
    CamOsTsemUp(&_gstRgnListSem);

    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_GetCanvasInfo(MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_HandleListData_t *pstLd = NULL;
    MI_RGN_WinowHandler_t *pstWh;

    MI_RGN_INIT_CHECK(1479, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1480, pstCanvasInfo, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_HANDLE_CHECK(1481, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1487, "Handle not found.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(1495, "Region is not osd.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        _stRegionlist.stWinManger.fpCheckFrontBufferBusy(pstWh->hWinHandler);
    }
    memcpy(pstCanvasInfo, &pstLd->stCanvasInfo, sizeof(MI_RGN_CanvasInfo_t));
    pstLd->bGetCanvas = TRUE;
    CamOsTsemUp(&_gstRgnListSem);

    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_UpdateCanvas(MI_RGN_HANDLE hHandle)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_HandleListData_t *pstLd = NULL;
    MI_RGN_WinowHandler_t *pstWh;

    MI_RGN_INIT_CHECK(1520, return MI_ERR_RGN_NOTREADY);
    MI_RGN_HANDLE_CHECK(1521, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1527, "Handle not found.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(1534, "Region is not osd.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    if (!pstLd->bGetCanvas)
    {
        DBG_EXIT_ERR(1541, "Canvas didn't get.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_NOT_PERM;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        _stRegionlist.stWinManger.fpBlitOsdFrontBuffer(pstWh->hWinHandler);
    }
    pstLd->bGetCanvas = FALSE;
    CamOsTsemUp(&_gstRgnListSem);

    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_ScaleRect(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Size_t *pstCanvasSize, MI_RGN_Size_t *pstScreenSize)
{
    MI_S32 s32ErrorCode;
    MI_RGN_Point_t stPoint;

    MI_RGN_INIT_CHECK(1566, return MI_ERR_RGN_NOTREADY);
    stPoint.u32X = 0;
    stPoint.u32Y = 0;
    CamOsTsemDown(&_gStRgnStateSem);
    s32ErrorCode = _stRegionlist.stWinManger.fpScaleRect(pstChnPort, pstCanvasSize, &stPoint, pstScreenSize, &stPoint);
    CamOsTsemUp(&_gStRgnStateSem);

    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_AttachToChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32ErrorCode;
    MI_RGN_HandleListData_t *pstLd = NULL;
    MI_RGN_WinowHandler_t *pstWh = NULL;

    MI_RGN_INIT_CHECK(1585, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1586, pstChnPort, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_PTR_CHECK(1587, pstChnAttr, return MI_ERR_RGN_NULL_PTR);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1594, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWh);
    if (s32ErrorCode != MI_SUCCESS || pstWh)
    {
        DBG_EXIT_ERR(1602, "Channel port had been attached.\n");
        s32ErrorCode = MI_ERR_RGN_BUSY;
        goto EXIT;
    }
    switch (pstLd->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdColorInvAttr(&pstChnAttr->unPara.stOsdChnPort.stColorInvertAttr, &pstLd->stRegAttr.stOsdInitParam.stSize);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1615, "Osd color invert error\n");
                goto EXIT;
            }
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdAlphaAttr(&pstChnAttr->unPara.stOsdChnPort.stOsdAlphaAttr);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1621, "Osd alpha para error\n");
                goto EXIT;
            }
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdPosAttr(&pstChnAttr->stPoint, pstLd->stRegAttr.stOsdInitParam.ePixelFmt);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1627, "Osd pos error\n");
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
            s32ErrorCode = _MI_RGN_IMPL_CheckCoverAttr(&pstChnAttr->stPoint, &pstChnAttr->unPara.stCoverChnPort);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1637, "Cover attr error!\n");
                goto EXIT;
            }
            break;
        default:
            MI_SYS_BUG(1644);
    }
    pstWh = CamOsMemAlloc(sizeof(MI_RGN_WinowHandler_t));
    mi_rgn_MemAllocCnt(pstWh, sizeof(MI_RGN_WinowHandler_t), TRUE);
    MI_RGN_PTR_CHECK(1651, pstWh, s32ErrorCode = MI_ERR_RGN_NOMEM; goto EXIT);
    memset(pstWh, 0, sizeof(MI_RGN_WinowHandler_t));
    s32ErrorCode = _stRegionlist.stWinManger.fpCreate(&pstWh->hWinHandler, pstChnPort, pstChnAttr, &pstLd->stRegAttr, &pstLd->stCanvasInfo);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1658, "Window create error.\n");
        mi_rgn_MemFreeCnt(pstWh, TRUE);
        CamOsMemRelease(pstWh);
        goto EXIT;
    }
    CAM_OS_LIST_ADD_TAIL(&pstWh->handleToWinHandler, &pstLd->handleToWinHandler);
    DBG_INFO(1664, "Handle %d attached to mode %d channel %d port %d x %d y %d success\n", hHandle, pstChnPort->eModId, pstChnPort->s32ChnId,
             pstChnPort->s32OutputPortId, pstChnAttr->stPoint.u32X, pstChnAttr->stPoint.u32Y);
EXIT:
    CamOsTsemUp(&_gstRgnListSem);

    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_DetachFromChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort)
{
    MI_S32 s32ErrorCode;
    MI_RGN_HandleListData_t *pstLd = NULL;
    MI_RGN_WinowHandler_t *pstWh = NULL;

    MI_RGN_INIT_CHECK(1680, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1681, pstChnPort, return MI_ERR_RGN_NULL_PTR);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1688, "Handle not found.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWh);
    if (s32ErrorCode != MI_SUCCESS || !pstWh)
    {
        DBG_EXIT_ERR(1696, "pstChnPort and handle not matched.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_BUSY;
    }
    _stRegionlist.stWinManger.fpDestroy(pstWh->hWinHandler);
    CAM_OS_LIST_DEL(&pstWh->handleToWinHandler);
    mi_rgn_MemFreeCnt(pstWh, TRUE);
    CamOsMemRelease(pstWh);
    DBG_INFO(1704, "Handle %d detached success mode %d channel %d port %d\n", hHandle, pstChnPort->eModId, pstChnPort->s32ChnId,
             pstChnPort->s32OutputPortId);
    CamOsTsemUp(&_gstRgnListSem);

    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_SetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    MI_S32 s32ErrorCode;
    MI_RGN_HandleListData_t *pstLd = NULL;
    MI_RGN_WinowHandler_t *pstWh = NULL;

    MI_RGN_INIT_CHECK(1720, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1721, pstChnPortAttr, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_PTR_CHECK(1722, pstChnPort, return MI_ERR_RGN_NULL_PTR);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1729, "Handle not found.\n");
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        goto EXIT;
    }
    switch (pstLd->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdColorInvAttr(&pstChnPortAttr->unPara.stOsdChnPort.stColorInvertAttr, &pstLd->stRegAttr.stOsdInitParam.stSize);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1740, "Osd color invert error\n");
                goto EXIT;
            }
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdAlphaAttr(&pstChnPortAttr->unPara.stOsdChnPort.stOsdAlphaAttr);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1746, "Osd alpha para error\n");
                goto EXIT;
            }
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdPosAttr(&pstChnPortAttr->stPoint, pstLd->stRegAttr.stOsdInitParam.ePixelFmt);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1752, "Osd pos error\n");
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
            s32ErrorCode = _MI_RGN_IMPL_CheckCoverAttr(&pstChnPortAttr->stPoint, &pstChnPortAttr->unPara.stCoverChnPort);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1762, "Cover attr error!\n");
                goto EXIT;
            }
            break;
        default:
            MI_SYS_BUG(1769);
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWh);
    if (s32ErrorCode != MI_SUCCESS || !pstWh)
    {
        DBG_EXIT_ERR(1776, "pstChnPort and handle not matched.\n");
        s32ErrorCode = MI_ERR_RGN_BUSY;
        goto EXIT;
    }
    s32ErrorCode = _stRegionlist.stWinManger.fpSetAttr(pstWh->hWinHandler, pstChnPortAttr);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1784, "Set chn attr error.\n");
    }
EXIT:
    CamOsTsemUp(&_gstRgnListSem);

    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_GetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    MI_S32 s32ErrorCode;
    MI_RGN_HandleListData_t *pstLd = NULL;
    MI_RGN_WinowHandler_t *pstWh = NULL;

    MI_RGN_INIT_CHECK(1801, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1802, pstChnPortAttr, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_PTR_CHECK(1803, pstChnPort, return MI_ERR_RGN_NULL_PTR);
    CamOsTsemDown(&_gstRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        DBG_EXIT_ERR(1811, "Handle not found.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWh);
    if (s32ErrorCode != MI_SUCCESS || !pstWh)
    {
        DBG_EXIT_ERR(1819, "pstChnPort and handle not matched.\n");
        CamOsTsemUp(&_gstRgnListSem);
        return MI_ERR_RGN_BUSY;
    }
    s32ErrorCode = _stRegionlist.stWinManger.fpGetAttr(pstWh->hWinHandler, pstChnPortAttr);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1827, "Get chn attr error.\n");
    }
    CamOsTsemUp(&_gstRgnListSem);

    return s32ErrorCode;
}

MI_S32 mi_rgn_MemAllocCnt(void *pAddr, MI_U32 u32Size, MI_BOOL bMode)
{
    mi_rgn_BufCntData_t *pstBufCnt;

    MI_SYS_BUG_ON(1844, !pAddr);
    CamOsTsemDown(&_gStBufCntSem);
    pstBufCnt = CamOsMemAlloc(sizeof(mi_rgn_BufCntData_t));
    MI_SYS_BUG_ON(1847, !pstBufCnt);
    pstBufCnt->pAddr = pAddr;
    _gstBufCntHead.u32BufferCntKmalloc += sizeof(mi_rgn_BufCntData_t);
    if (bMode)
    {
        _gstBufCntHead.u32BufferCntKmalloc += u32Size;
    }
    else
    {
        _gstBufCntHead.u32BufferCntMma += u32Size;
    }
    pstBufCnt->u32Size = u32Size;
    CAM_OS_LIST_ADD_TAIL(&pstBufCnt->listBufCnt, &_gstBufCntHead.listBufCnt);
    CamOsTsemUp(&_gStBufCntSem);

    return MI_SUCCESS;
}

MI_S32 mi_rgn_MemCntPrint(void)
{
    mi_rgn_BufCntData_t *pos;
    mi_rgn_BufCntData_t *posN;

    if (CamOsAtomicRead(&_gatImplInitRefCnt))
        return MI_ERR_RGN_NOTREADY;
    CamOsTsemDown(&_gStBufCntSem);
    if (!_gstBufCntHead.u32BufferCntKmalloc && !_gstBufCntHead.u32BufferCntMma)
    {
        CamOsPrintf("\033[5;36mRegion Buffer Clear ready!!!!\n\033[0m");
    }
    else
    {
        CamOsPrintf("\033[1;31mOops!!!!! Region buffer not clearly!! kmalloc %d mma %d\n\033[0m", _gstBufCntHead.u32BufferCntKmalloc,
                    _gstBufCntHead.u32BufferCntMma);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &_gstBufCntHead.listBufCnt, listBufCnt)
        {
            DBG_ERR(1886, "No free addr is 0x%x.\n", pos->pAddr);
        }
    }
    CamOsTsemUp(&_gStBufCntSem);

    return MI_SUCCESS;
}

MI_S32 mi_rgn_MemFreeCnt(void *pAddr, MI_BOOL bMode)
{
    mi_rgn_BufCntData_t *pos;
    mi_rgn_BufCntData_t *posN;

    CamOsTsemDown(&_gStBufCntSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &_gstBufCntHead.listBufCnt, listBufCnt)
    {
        if (pos->pAddr == pAddr)
        {
            CAM_OS_LIST_DEL(&pos->listBufCnt);
            _gstBufCntHead.u32BufferCntKmalloc -= sizeof(mi_rgn_BufCntData_t);
            if (bMode)
            {
                _gstBufCntHead.u32BufferCntKmalloc -= pos->u32Size;
            }
            else
            {
                _gstBufCntHead.u32BufferCntMma -= pos->u32Size;
            }
            CamOsMemRelease(pos);
            CamOsTsemUp(&_gStBufCntSem);
            return MI_SUCCESS;
        }
    }
    CamOsTsemUp(&_gStBufCntSem);
    DBG_ERR(1919, "Free buf error Bad addr is %x.\n", pAddr);
    MI_SYS_BUG(1920);

    return MI_SUCCESS;
}

MI_S32 mi_rgn_NotifyFrameDone(MI_RGN_ChnPort_t *pstChnPort)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_SYS_BUG_ON(1928, !pstChnPort);
    CamOsTsemDown(&_gStRgnStateSem);
    if (_stRegionlist.bRegistManger)
    {
        s32ErrorCode = _stRegionlist.stWinManger.fpDone(pstChnPort);
        if (s32ErrorCode != MI_SUCCESS)
        {
            DBG_EXIT_ERR(1939, "stWinManger done error.\n");
            s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    CamOsTsemUp(&_gStRgnStateSem);

    return s32ErrorCode;
}

MI_S32 mi_rgn_SetEnv(void)
{
    CamOsTsemInit(&_gstRgnListSem, 1);
    CamOsTsemInit(&_gStBufCntSem, 1);
    CamOsTsemInit(&_gStRgnStateSem, 1);
    CamOsAtomicSet(&_gatImplInitRefCnt, 0);
    CamOsAtomicSet(&_gatInitDrvRefCnt, 0);

    return MI_SUCCESS;
}

MI_S32 mi_rgn_Init(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    CamOsTsemDown(&_gStRgnStateSem);
    if (!_stRegionlist.bRegistManger)
    {
        mi_rgn_DrvGetInstance(&_stRegionlist.stWinManger, &_stRegionlist.stBufManger);
        _stRegionlist.bRegistManger = TRUE;
    }
    CamOsTsemUp(&_gStRgnStateSem);
    if (pstPaletteTable)
    {
        _stRegionlist.stWinManger.fpSetPalette(pstPaletteTable);
    }
    CamOsAtomicIncReturn(&_gatImplInitRefCnt);

    return MI_SUCCESS;
}

MI_S32 mi_rgn_Deinit(void)
{
    MI_S32 s32Ref;

    s32Ref = CamOsAtomicRead(&_gatImplInitRefCnt);
    if (!s32Ref)
        return MI_ERR_RGN_BUSY;
    s32Ref = CamOsAtomicDecReturn(&_gatImplInitRefCnt);
    if (s32Ref)
        return MI_ERR_RGN_BUSY;
    CamOsTsemDown(&_gStRgnStateSem);
    memset(&_stRegionlist.stWinManger, 0, sizeof(mi_rgn_WindowManger_t));
    memset(&_stRegionlist.stBufManger, 0, sizeof(mi_rgn_BufferManager_t));
    _stRegionlist.bRegistManger = FALSE;
    CamOsTsemUp(&_gStRgnStateSem);

    return MI_SUCCESS;
}

MI_S32 mi_rgn_Process(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_SYS_BUG_ON(2003, !pstCmdInfo);
    CamOsTsemDown(&_gStRgnStateSem);
    if (_stRegionlist.bRegistManger)
    {
        s32ErrorCode = _stRegionlist.stWinManger.fpUpdate(pstCmdInfo, cmdinf);
        if (s32ErrorCode != MI_SUCCESS)
        {
            DBG_EXIT_ERR(2013, "_MI_RGN_IMPL_UpdateChPortListData error.\n");
            s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        }
    }
    CamOsTsemUp(&_gStRgnStateSem);

    return s32ErrorCode;
}

EXPORT_SYMBOL(mi_rgn_Process);
EXPORT_SYMBOL(mi_rgn_NotifyFrameDone);
EXPORT_SYMBOL(mi_rgn_Init);
EXPORT_SYMBOL(mi_rgn_Deinit);
EXPORT_SYMBOL(mi_rgn_SetEnv);
EXPORT_SYMBOL(mi_rgn_MemCntPrint);
