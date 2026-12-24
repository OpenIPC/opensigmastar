#include <linux/err.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_rgn_drv.h"
#include "mi_rgn_impl.h"

#define MI_RGN_MAX_HANDLE_NUM 1024
#define MI_RGN_FILE_NAME_LEN  256

#define DBG_ERR(line, fmt, args...) \
    MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_rgn, "", "", line, ##args)
#define DBG_WRN(line, fmt, args...) \
    MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_rgn, "", "", line, ##args)
#define DBG_ENTER(line)   MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", "", IS_PRINT_MATCH_rgn, "", "", line)
#define DBG_EXIT_OK(line) MI_SYS_Proc_Print(3, 9, "", "\033[1;36m", "", IS_PRINT_MATCH_rgn, "", "", line)
#define DBG_EXIT_ERR(line, fmt, args...) \
    MI_SYS_Proc_Print(1, 10, "", "\033[1;31m", fmt, IS_PRINT_MATCH_rgn, "", "", line, ##args)

#define MI_RGN_BUG(line)                      \
    do                                        \
    {                                         \
        CamOsPrintf("[%d] BUGON!\n", (line)); \
        BUG();                                \
    } while (0)

#define MI_RGN_ARGC_CHECK(line, argc, num)            \
    do                                                \
    {                                                 \
        if ((argc) < (num))                           \
        {                                             \
            DBG_EXIT_ERR(line, "Param count err\n");  \
            return MI_ERR_RGN_ILLEGAL_PARAM;          \
        }                                             \
    } while (0)

#define MI_RGN_BUG_ON(line, cond) \
    do                            \
    {                             \
        if (cond)                 \
            MI_RGN_BUG(line);     \
    } while (0)

#define MI_RGN_PTR_CHECK(line, pointer, err)                                          \
    do                                                                                \
    {                                                                                 \
        if ((pointer) == NULL)                                                        \
        {                                                                             \
            DBG_EXIT_ERR(line, "parameter pointer is null.[%s,%d]\n", "", line);      \
            err;                                                                      \
        }                                                                             \
    } while (0)

#define MI_RGN_HANDLE_CHECK(line, handle, err)                       \
    do                                                               \
    {                                                                \
        if ((MI_U32)(handle) >= MI_RGN_MAX_HANDLE_NUM)               \
        {                                                            \
            DBG_EXIT_ERR(line, "Handle num out of range.\n");        \
            err;                                                     \
        }                                                            \
    } while (0)

#define MI_RGN_INIT_CHECK(line, err)                                 \
    do                                                               \
    {                                                                \
        if (!g_stRegionList.bUsrInitFlag)                            \
        {                                                            \
            DBG_EXIT_ERR(line, "RGN did not init\n", "", line);      \
            err;                                                     \
        }                                                            \
    } while (0)

#define MI_RGN_RANGE_CHECK(line, para, min, max, err)                                                              \
    do                                                                                                             \
    {                                                                                                              \
        if ((para) < (min) || (para) > (max))                                                                      \
        {                                                                                                          \
            DBG_EXIT_ERR(line, " parameter is out of range.[%s,%d][MIN %d MAX %d PARA %d]\n", "", line, min, max,  \
                         para);                                                                                    \
            err;                                                                                                   \
        }                                                                                                          \
    } while (0)

#define MI_RGN_MAX_CHECK(line, para, max, err)                                                                     \
    do                                                                                                             \
    {                                                                                                              \
        if ((para) > (max))                                                                                        \
        {                                                                                                          \
            DBG_EXIT_ERR(line, " parameter is out of range.[%s,%d][MIN %d MAX %d PARA %d]\n", "", line, 0, max,    \
                         para);                                                                                    \
            err;                                                                                                   \
        }                                                                                                          \
    } while (0)

#define MI_RGN_ALIGN_CHECK(line, para, align, err)          \
    do                                                      \
    {                                                       \
        if ((para) & ((align)-1))                           \
        {                                                   \
            DBG_EXIT_ERR(line, "Check ALIGN false!\n");     \
            err;                                            \
        }                                                   \
    } while (0)

#define MI_RGN_PIXEL_BITS(line, fmt, width, bits)  \
    do                                             \
    {                                              \
        switch (fmt)                               \
        {                                          \
            case E_MI_RGN_PIXEL_FORMAT_ARGB1555:   \
            case E_MI_RGN_PIXEL_FORMAT_ARGB4444:   \
            case E_MI_RGN_PIXEL_FORMAT_RGB565:     \
                bits = (width)*16;                 \
                break;                             \
            case E_MI_RGN_PIXEL_FORMAT_I2:         \
                bits = (width)*2;                  \
                break;                             \
            case E_MI_RGN_PIXEL_FORMAT_I4:         \
                bits = (width)*4;                  \
                break;                             \
            case E_MI_RGN_PIXEL_FORMAT_I8:         \
                bits = (width)*8;                  \
                break;                             \
            case E_MI_RGN_PIXEL_FORMAT_ARGB8888:   \
                bits = (width)*32;                 \
                break;                             \
            default:                               \
                DBG_ERR(line, "Err format!!\n");   \
                bits = 0;                          \
                break;                             \
        }                                          \
    } while (0)

typedef enum
{
    E_MI_RGN_OPS_MASK_ATTACH = 1,
    E_MI_RGN_OPS_MASK_DETACH = 2,
    E_MI_RGN_OPS_MASK_SETATTR = 4,
    E_MI_RGN_OPS_MASK_GETCANVAS = 8,
    E_MI_RGN_OPS_MASK_UPDATECANVAS = 16,
    E_MI_RGN_OPS_MASK_SETBITMAP = 32,
    E_MI_RGN_OPS_MASK_MAX = 65535,
} MI_RGN_IMPL_OperateMask_e;

struct MI_RGN_IMPL_OperateRefCnt_s
{
    MI_U32 u32AttachCnt;
    MI_U32 u32DetachCnt;
    MI_U32 u32GetCanvasCnt;
    MI_U32 u32UpdateCanvasCnt;
    MI_U32 u32SitBitMap;
    MI_U32 u32SetAttrCnt;
};

typedef struct MI_RGN_IMPL_OperateRefCnt_s MI_RGN_IMPL_OperateRefCnt_t;

struct MI_RGN_IMPL_WindowHandler_s
{
    struct CamOsListHead_t handleToWinHandler;
    MI_RGN_WIN_HANDLER hWinHandler;
};

typedef struct MI_RGN_IMPL_WindowHandler_s MI_RGN_IMPL_WindowHandler_t;

struct MI_RGN_IMPL_HandleListData_s
{
    struct CamOsListHead_t handleList;
    struct CamOsListHead_t handleToWinHandler;
    mi_rgn_CanvasListHeadData_t *pstCanvasListHeadData;
    MI_RGN_IMPL_OperateRefCnt_t stOperateRefCnt;
    MI_S32 hHandle;
    MI_RGN_Attr_t stRegAttr;
    MI_VIRT virtAddr;
    MI_U32 u32Size;
};

typedef struct MI_RGN_IMPL_HandleListData_s MI_RGN_IMPL_HandleListData_t;

struct MI_RGN_IMPL_HandleListHead_s
{
    struct CamOsListHead_t handleList;
    mi_rgn_WindowManger_t stWinManger;
    mi_rgn_BufferManager_t stBufManger;
    mi_rgn_CanvasManager_t stCvsManger;
    MI_U16 u16OperateMask;
    MI_BOOL bUsrInitFlag;
};

typedef struct MI_RGN_IMPL_HandleListHead_s MI_RGN_IMPL_HandleListHead_t;

struct MI_RGN_IMPL_BufCntHead_s
{
    struct CamOsListHead_t listBufCnt;
    MI_U32 u32BufferCntKmalloc;
    MI_U32 u32BufferCntMma;
};

typedef struct MI_RGN_IMPL_BufCntHead_s MI_RGN_IMPL_BufCntHead_t;

struct MI_RGN_IMPL_BufCntData_s
{
    struct CamOsListHead_t listBufCnt;
    MI_U32 u32Size;
    MI_PHY pAddr;
};

typedef struct MI_RGN_IMPL_BufCntData_s MI_RGN_IMPL_BufCntData_t;

struct MI_RGN_IMPL_DumpFrontBufferInfo_s
{
    MI_BOOL bShow;
    MI_RGN_CanvasInfo_t stFrontBuf;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_U8 u8MulListCnt;
    MI_U8 u8OsdCnt;
};

typedef struct MI_RGN_IMPL_DumpFrontBufferInfo_s MI_RGN_IMPL_DumpFrontBufferInfo_t;

struct MI_RGN_IMPL_DumpChnPortListHead_s
{
    struct CamOsListHead_t stListHead;
    struct CamOsListHead_t stDumpList;
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_IMPL_DumpFrontBufferInfo_t *pstFrontBuffer;
    MI_RGN_Size_t stScreenWindow;
    MI_U8 u8FrontBufferCount;
    MI_U32 u32RefCvsOutCnt;
    MI_BOOL bRealtimeFlip;
};

typedef struct MI_RGN_IMPL_DumpChnPortListHead_s MI_RGN_IMPL_DumpChnPortListHead_t;

struct MI_RGN_IMPL_DumpChnPort_s
{
    struct CamOsListHead_t stDumpList;
    MI_S32 hHandle;
    MI_RGN_Attr_t stRgnAttr;
    MI_RGN_CanvasInfo_t stBackgroundBuf;
    MI_RGN_ChnPortParam_t stChnPortPara;
};

typedef struct MI_RGN_IMPL_DumpChnPort_s MI_RGN_IMPL_DumpChnPort_t;

static inline MI_S32 _MI_RGN_IMPL_CheckRgnOsdAttr(MI_RGN_OsdInitParam_t *pstOsdInitPara);
static inline MI_S32 _MI_RGN_IMPL_CheckRgnOsdModCap(MI_RGN_PixelFormat_e ePixelFmt, MI_ModuleId_e eModId);
static inline MI_S32 _MI_RGN_IMPL_GetHandleListData(MI_RGN_HANDLE hHandle, MI_RGN_IMPL_HandleListData_t **ppHandleListData);
static inline MI_S32 _MI_RGN_IMPL_CheckCanvasBufAttr(MI_RGN_CanvasInfo_t *pstCanvasInfo);
static MI_S32 _MI_RGN_IMPL_CheckCoverAttr(MI_RGN_Point_t *pstPonit, MI_RGN_CoverChnPortParam_t *pstCoverPara);
static MI_S32 _MI_RGN_IMPL_CheckOsdPosAttr(MI_RGN_Point_t *pstPonit, MI_RGN_PixelFormat_e ePixelFmt);
static inline MI_S32 _MI_RGN_IMPL_CheckOsdAlphaAttr(MI_RGN_OsdAlphaAttr_t *pstAttr);
static MI_S32 _MI_RGN_IMPL_GetWindowListData(MI_RGN_IMPL_HandleListData_t *pHandleListData, MI_RGN_ChnPort_t *pstChPort, MI_RGN_IMPL_WindowHandler_t **ppstWinHandler);
static inline MI_S32 _MI_RGN_IMPL_ClearRgnBuffer(void);
static inline MI_S32 _MI_RGN_IMPL_MemCntPrint(void);
static MI_S32 _MI_RGN_IMPL_GetCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_GetModTypeCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpRegionAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpOperateCount(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_RGN_IMPL_GetDumpListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_IMPL_DumpChnPortListHead_t **ppstDumpListHead);
static MI_S32 _MI_RGN_IMPL_DumpInfoToFile(const MI_U8 *pszFileName, const MI_U8 *pszBuffer, MI_U32 u32Length);
static MI_S32 _MI_RGN_IMPL_DumpFrontBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpRgnBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpBufUsedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpChannelPortInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DumpPalette(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_SetDispOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_SetColorKeyMask(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_DebugRgnWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_ForceUpdate(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_SetRealtimeFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_SetMaxCanvasForHandle(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_SetMaxCanvasForPath(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_MaskOperate(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_RGN_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t h, MI_U32 u32DevId, void *pUsrData);
inline MI_S32 mi_rgn_MemAllocCnt(MI_PHY pAddr, MI_U32 u32Size, MI_BOOL bMode);
inline MI_S32 mi_rgn_MemFreeCnt(MI_PHY addr, MI_BOOL bMode);
MI_S32 mi_rgn_NotifyFrameDone(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_PathContext_t *pstCtx);
MI_S32 mi_rgn_Process(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdinf, mi_rgn_PathContext_t *pstCtx);
MI_S32 mi_rgn_Online(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf);
MI_S32 mi_rgn_Offline(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf);
MI_S32 MI_RGN_IMPL_DebugProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 mi_rgn_AccessDevice(void);
MI_S32 mi_rgn_LeaveDevice(void);
MI_S32 mi_rgn_GetWinInstance(mi_rgn_WindowManger_t *pstWm);
MI_S32 mi_rgn_CloseGwin(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdInf);
MI_U32 mi_rgn_GetCmdqSize(mi_rgn_ProcessSourceType_e eType);

MI_BOOL IS_PRINT_MATCH_rgn(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_rgn(void);
CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *pstEntry);

MI_SYS_DRV_HANDLE g_hSysDrvHandle;

CamOsAtomic_t g_atInitDrvRefCnt;
static CamOsAtomic_t g_atImplInitRefCnt;
static CamOsTsem_t g_stRgnListSem;
static CamOsTsem_t g_stRgnHalInsUpdateSem;
static CamOsTsem_t g_stBufCntSem;
static MI_RGN_IMPL_BufCntHead_t g_stBufCntHead = {
    .listBufCnt = CAM_OS_LIST_HEAD_INIT(g_stBufCntHead.listBufCnt),
};
static MI_RGN_IMPL_HandleListHead_t g_stRegionList = {
    .handleList = CAM_OS_LIST_HEAD_INIT(g_stRegionList.handleList),
};
static mi_rgn_DrvCapability_t g_stCapablity;

static inline MI_S32 _MI_RGN_IMPL_CheckRgnOsdAttr(MI_RGN_OsdInitParam_t *pstOsdInitPara)
{
    MI_RGN_RANGE_CHECK(114, pstOsdInitPara->stSize.u32Height, g_stCapablity.u16OsdMinHeight, g_stCapablity.u16OsdMaxHeight,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(116, pstOsdInitPara->stSize.u32Width, g_stCapablity.u16OsdMinWidth, g_stCapablity.u16OsdMaxWidth,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    if (pstOsdInitPara->ePixelFmt >= E_MI_RGN_PIXEL_FORMAT_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstOsdInitPara->ePixelFmt == E_MI_RGN_PIXEL_FORMAT_I2)
    {
        MI_RGN_ALIGN_CHECK(127, pstOsdInitPara->stSize.u32Width, 4,
                           DBG_ERR(128, "I2 format need to align up to 1 byte a pixel\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
    }
    else if (pstOsdInitPara->ePixelFmt == E_MI_RGN_PIXEL_FORMAT_I4)
    {
        MI_RGN_ALIGN_CHECK(132, pstOsdInitPara->stSize.u32Width, 2,
                           DBG_ERR(133, "I4 format need to align up to 1 byte a pixel\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_IMPL_CheckRgnOsdModCap(MI_RGN_PixelFormat_e ePixelFmt, MI_ModuleId_e eModId)
{
    mi_rgn_DrvModTypeCapability_t stModTypeCap;

    memset(&stModTypeCap, 0, sizeof(mi_rgn_DrvModTypeCapability_t));
    g_stRegionList.stWinManger.fpGetModTypeCapability(eModId, &stModTypeCap);
    return stModTypeCap.bSupportOsdFmt[(MI_U8)ePixelFmt] ? MI_SUCCESS : MI_ERR_RGN_ILLEGAL_PARAM;
}

static inline MI_S32 _MI_RGN_IMPL_GetHandleListData(MI_RGN_HANDLE hHandle, MI_RGN_IMPL_HandleListData_t **ppHandleListData)
{
    MI_RGN_IMPL_HandleListData_t *pstLd;

    *ppHandleListData = NULL;
    CAM_OS_LIST_FOR_EACH_ENTRY(pstLd, &g_stRegionList.handleList, handleList)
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
    MI_RGN_RANGE_CHECK(178, pstCanvasInfo->stSize.u32Height, g_stCapablity.u16OsdMinHeight, g_stCapablity.u16OsdMaxHeight,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(180, pstCanvasInfo->stSize.u32Width, g_stCapablity.u16OsdMinWidth, g_stCapablity.u16OsdMaxWidth,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    if (pstCanvasInfo->ePixelFmt >= E_MI_RGN_PIXEL_FORMAT_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (pstCanvasInfo->ePixelFmt == E_MI_RGN_PIXEL_FORMAT_I2)
    {
        MI_RGN_ALIGN_CHECK(190, pstCanvasInfo->stSize.u32Width, 4,
                           DBG_ERR(191, "I2 format need to align up to 1 byte a pixel\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
    }
    else if (pstCanvasInfo->ePixelFmt == E_MI_RGN_PIXEL_FORMAT_I4)
    {
        MI_RGN_ALIGN_CHECK(195, pstCanvasInfo->stSize.u32Width, 2,
                           DBG_ERR(196, "I4 format need to align up to 1 byte a pixel\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckCoverAttr(MI_RGN_Point_t *pstPonit, MI_RGN_CoverChnPortParam_t *pstCoverPara)
{
    MI_RGN_BUG_ON(207, !pstCoverPara);
    MI_RGN_BUG_ON(208, !pstPonit);
    MI_RGN_RANGE_CHECK(210, pstCoverPara->stSize.u32Height, g_stCapablity.u16CoverMinHeight, g_stCapablity.u16CoverMaxHeight,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_RANGE_CHECK(212, pstCoverPara->stSize.u32Width, g_stCapablity.u16CoverMinWidth, g_stCapablity.u16CoverMaxWidth,
                       return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_MAX_CHECK(214, pstPonit->u32Y, g_stCapablity.u16CoverMaxHeight - 1, return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_MAX_CHECK(215, pstPonit->u32X, g_stCapablity.u16CoverMaxWidth - 1, return MI_ERR_RGN_ILLEGAL_PARAM);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_CheckOsdPosAttr(MI_RGN_Point_t *pstPonit, MI_RGN_PixelFormat_e ePixelFmt)
{
    MI_RGN_BUG_ON(221, !pstPonit);
    if (ePixelFmt >= E_MI_RGN_PIXEL_FORMAT_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    MI_RGN_MAX_CHECK(228, pstPonit->u32X, g_stCapablity.u16OsdMaxWidth - 1, return MI_ERR_RGN_ILLEGAL_PARAM);
    MI_RGN_MAX_CHECK(229, pstPonit->u32Y, g_stCapablity.u16OsdMaxHeight - 1, return MI_ERR_RGN_ILLEGAL_PARAM);
    if (ePixelFmt == E_MI_RGN_PIXEL_FORMAT_I2)
    {
        MI_RGN_ALIGN_CHECK(233, pstPonit->u32X, 4,
                           DBG_ERR(233, "I2 format need to align by 4 pixels\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
    }
    else if (ePixelFmt == E_MI_RGN_PIXEL_FORMAT_I4)
    {
        MI_RGN_ALIGN_CHECK(237, pstPonit->u32X, 2,
                           DBG_ERR(237, "I4 format need to align by 2 pixels\n"); return MI_ERR_RGN_ILLEGAL_PARAM);
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_IMPL_CheckOsdAlphaAttr(MI_RGN_OsdAlphaAttr_t *pstAttr)
{
    MI_RGN_BUG_ON(248, !pstAttr);
    if (pstAttr->eAlphaMode != E_MI_RGN_PIXEL_ALPHA && pstAttr->eAlphaMode != E_MI_RGN_CONSTANT_ALPHA)
    {
        DBG_ERR(256, "Alpha mode error!\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetWindowListData(MI_RGN_IMPL_HandleListData_t *pHandleListData, MI_RGN_ChnPort_t *pstChPort, MI_RGN_IMPL_WindowHandler_t **ppstWinHandler)
{
    MI_RGN_IMPL_WindowHandler_t *pos;
    MI_RGN_ChnPort_t stChnPortTmp;

    MI_RGN_PTR_CHECK(268, pHandleListData, MI_RGN_BUG(268));
    MI_RGN_PTR_CHECK(269, pstChPort, MI_RGN_BUG(269));
    *ppstWinHandler = NULL;
    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &pHandleListData->handleToWinHandler, handleToWinHandler)
    {
        g_stRegionList.stWinManger.fpGetChPort(pos->hWinHandler, &stChnPortTmp);
        if (stChnPortTmp.s32ChnId == pstChPort->s32ChnId && stChnPortTmp.s32DevId == pstChPort->s32DevId
            && stChnPortTmp.s32PortId == pstChPort->s32PortId && stChnPortTmp.eModId == pstChPort->eModId)
        {
            *ppstWinHandler = pos;
            break;
        }
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_IMPL_ClearRgnBuffer(void)
{
    MI_RGN_IMPL_HandleListData_t *pstHl;
    MI_RGN_IMPL_HandleListData_t *pstHlN;
    MI_RGN_IMPL_WindowHandler_t *pstWl;
    MI_RGN_IMPL_WindowHandler_t *pstWlN;

    CamOsTsemDown(&g_stRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstHl, pstHlN, &g_stRegionList.handleList, handleList)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstWl, pstWlN, &pstHl->handleToWinHandler, handleToWinHandler)
        {
            g_stRegionList.stWinManger.fpDestroy(pstWl->hWinHandler);
            CAM_OS_LIST_DEL(&pstWl->handleToWinHandler);
            CamOsPrintf("\033[1;31mApps need check buffer clear flow. Driver clear window handler buffer %lx.\n\033[0m", pstWl->hWinHandler);
            mi_rgn_MemFreeCnt((MI_VIRT)pstWl, TRUE);
            CamOsMemRelease(pstWl);
        }
        if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            g_stRegionList.stCvsManger.fpDestroyUnusedCanvas(pstHl->pstCanvasListHeadData);
        }
        CAM_OS_LIST_DEL(&pstHl->handleList);
        CamOsPrintf("\033[1;31mApps need check buffer clear flow. Driver clear region handler %d.\n\033[0m", pstHl->hHandle);
        mi_rgn_MemFreeCnt((MI_VIRT)pstHl, TRUE);
        CamOsMemRelease(pstHl);
    }
    CamOsTsemUp(&g_stRgnListSem);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_RGN_IMPL_MemCntPrint(void)
{
    MI_RGN_IMPL_BufCntData_t *pos;
    MI_RGN_IMPL_BufCntData_t *posN;

    CamOsTsemDown(&g_stBufCntSem);
    if (g_stBufCntHead.u32BufferCntKmalloc == 0 && g_stBufCntHead.u32BufferCntMma == 0)
    {
        CamOsPrintf("\033[5;36mRegion Buffer Clear ready!!!!\n\033[0m");
    }
    else
    {
        CamOsPrintf("\033[1;31mOops!!!!! Region buffer not clearly!! kmalloc %d mma %d\n\033[0m",
                    g_stBufCntHead.u32BufferCntKmalloc, g_stBufCntHead.u32BufferCntMma);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_stBufCntHead.listBufCnt, listBufCnt)
        {
            DBG_ERR(336, "No free addr is %llx. size is %u\n", pos->pAddr, pos->u32Size);
        }
    }
    CamOsTsemUp(&g_stBufCntSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    handle.OnPrintOut(handle, "\n----------- Start dump region capability info ----------\n");
    handle.OnPrintOut(handle, "Module name : REGION\n");
    handle.OnPrintOut(handle, "\nLimitation :\n");
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "Region handle", MI_RGN_MAX_HANDLE_NUM, MI_RGN_MAX_HANDLE_NUM - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "channel", g_stCapablity.u8MaxChannelNum, g_stCapablity.u8MaxChannelNum - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (each channel port)\n", "Osd attach", g_stCapablity.u8AttachedOsdCnt);
    handle.OnPrintOut(handle, "\nOsd support :\n");
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Width", g_stCapablity.u16OsdMinWidth, g_stCapablity.u16OsdMaxWidth);
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Height", g_stCapablity.u16OsdMinHeight, g_stCapablity.u16OsdMaxHeight);
    handle.OnPrintOut(handle, "  %-7s : 0x%x \n", "Color key value", g_stCapablity.u32ColorKeyValue);
    handle.OnPrintOut(handle, "\nCover support :\n");
    handle.OnPrintOut(handle, "Size :\n");
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Width", g_stCapablity.u16CoverMinWidth, g_stCapablity.u16CoverMaxWidth);
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Height", g_stCapablity.u16CoverMinHeight, g_stCapablity.u16CoverMaxHeight);
    handle.OnPrintOut(handle, "  %-7s : Support\n", "Overlap");
    handle.OnPrintOut(handle, "-----------End dump region capability info ----------\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_GetModTypeCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_rgn_DrvModTypeCapability_t stModTypeCap;
    MI_ModuleId_e eModId;
    char *ps8After = NULL;
    MI_U8 i;

    MI_RGN_ARGC_CHECK(505, argc, 2);
    eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    memset(&stModTypeCap, 0, sizeof(mi_rgn_DrvModTypeCapability_t));
    g_stRegionList.stWinManger.fpGetModTypeCapability(eModId, &stModTypeCap);
    handle.OnPrintOut(handle, "\n----------- Start dump region capability info ----------\n");
    handle.OnPrintOut(handle, "  %-7s : %-11s\n", "Osd", stModTypeCap.bSupportOsd ? "Support" : "Unsupport");
    handle.OnPrintOut(handle, "  %-7s : %-11s\n", "Cover", stModTypeCap.bSupportCover ? "Support" : "Unsupport");
    handle.OnPrintOut(handle, "  %-7s : %d frontbuffs\n", "osd", stModTypeCap.u8OsdHwLayerCnt);
    handle.OnPrintOut(handle, "  %-7s : %d windows\n", "cover", stModTypeCap.u8CoverHwLayerCnt);
    handle.OnPrintOut(handle, "  %-7s : %-11s\n", "X pos overlap", stModTypeCap.bSupportXPosOverlap ? "Support" : "Unsupport");
    handle.OnPrintOut(handle, "  %-7s : %-11s\n", "Overlap", stModTypeCap.bSupportOverlap ? "Support" : "Unsupport");
    for (i = 0; i < E_MI_RGN_PIXEL_FORMAT_MAX; i++)
    {
        handle.OnPrintOut(handle, "%-13s : fmt%4d %-11s\n", "Osd supported format", i,
                          stModTypeCap.bSupportOsdFmt[i] ? "Support" : "Unsupport");
    }
    handle.OnPrintOut(handle, "-----------End dump region capability info ----------\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpRegionAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_IMPL_HandleListData_t *pstHl;
    mi_rgn_CanvasListData_t *pstCld;

    handle.OnPrintOut(handle, "\n---------------------------------------------- Start dump region attr ----------------------------------------------\n");
    handle.OnPrintOut(handle, "%8s%8s%8s%8s%8s%8s\n", "Handle", "Type", "User", "CvsCnt", "MaxCvs", "RefCnt");
    CamOsTsemDown(&g_stRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHl, &g_stRegionList.handleList, handleList)
    {
        if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            CamOsTsemDown(&pstHl->pstCanvasListHeadData->stCanvasListSem);
            handle.OnPrintOut(handle, "%8d%8s%8s%8d%8d%8d\n", pstHl->hHandle, "OSD",
                              pstHl->pstCanvasListHeadData->pstUserCanvasData ? "Y" : "N",
                              pstHl->pstCanvasListHeadData->u16CanvasCnt, pstHl->pstCanvasListHeadData->u16MaxCanvasNum,
                              pstHl->pstCanvasListHeadData->u16GwInRefCnt);
            handle.OnPrintOut(handle, "\t%8s%8s%8s%8s%13s%13s%13s\n", "Width", "Height", "Stride", "Format", "PhyAddr", "VirAddr", "UsingCnt");
            CAM_OS_LIST_FOR_EACH_ENTRY(pstCld, &pstHl->pstCanvasListHeadData->canvasList, canvasList)
            {
                handle.OnPrintOut(handle, "\t%8d%8d%8d%8d%13llx%13lx%13d\n", pstCld->stCanvasInfo.stSize.u32Width,
                                  pstCld->stCanvasInfo.stSize.u32Height, pstCld->stCanvasInfo.u32Stride,
                                  pstCld->stCanvasInfo.ePixelFmt, pstCld->stCanvasInfo.phyAddr, pstCld->stCanvasInfo.virtAddr,
                                  pstCld->u16HwUsingCnt);
            }
            CamOsTsemUp(&pstHl->pstCanvasListHeadData->stCanvasListSem);
        }
        else if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_COVER)
        {
            handle.OnPrintOut(handle, "%8d%13s\n", pstHl->hHandle, "COVER");
        }
    }
    CamOsTsemUp(&g_stRgnListSem);
    handle.OnPrintOut(handle, "----------------------------------------------- End dump region attr -----------------------------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpOperateCount(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_IMPL_HandleListData_t *pstHl;

    handle.OnPrintOut(handle, "\n------------------------------------------ Start dump Operate count info -------------------------------------------\n");
    handle.OnPrintOut(handle, "%8s%13s%13s%13s%13s%13s%13s%16s\n", "Handle", "Type", "AttachCnt", "DetachCnt", "SetAttrCnt", "SetBitMap",
                      "GetCanvasCnt", "UpdateCanvasCnt");
    CamOsTsemDown(&g_stRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHl, &g_stRegionList.handleList, handleList)
    {
        if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            handle.OnPrintOut(handle, "%8d%13s%13d%13d%13d%13d%13d%13d\n", pstHl->hHandle, "OSD", pstHl->stOperateRefCnt.u32AttachCnt,
                              pstHl->stOperateRefCnt.u32DetachCnt, pstHl->stOperateRefCnt.u32SetAttrCnt,
                              pstHl->stOperateRefCnt.u32SitBitMap, pstHl->stOperateRefCnt.u32GetCanvasCnt,
                              pstHl->stOperateRefCnt.u32UpdateCanvasCnt);
        }
        else if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_COVER)
        {
            handle.OnPrintOut(handle, "%8d%13s%13d%13d%13d\n", pstHl->hHandle, "COVER", pstHl->stOperateRefCnt.u32AttachCnt,
                              pstHl->stOperateRefCnt.u32DetachCnt, pstHl->stOperateRefCnt.u32SetAttrCnt);
        }
    }
    CamOsTsemUp(&g_stRgnListSem);
    handle.OnPrintOut(handle, "------------------------------------------- End dump Operate count info --------------------------------------------\n");
    return MI_SUCCESS;
}

static struct CamOsListHead_t g_DumpListHead = CAM_OS_LIST_HEAD_INIT(g_DumpListHead);

static inline MI_S32 _MI_RGN_IMPL_GetDumpListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_IMPL_DumpChnPortListHead_t **ppstDumpListHead)
{
    MI_RGN_IMPL_DumpChnPortListHead_t *pos;
    MI_RGN_IMPL_DumpChnPortListHead_t *pstList;
    mi_rgn_DrvModTypeCapability_t stModTypeCap;
    MI_U8 i;

    CAM_OS_LIST_FOR_EACH_ENTRY(pos, &g_DumpListHead, stListHead)
    {
        if (pos->stChnPort.s32PortId == pstChnPort->s32PortId && pos->stChnPort.s32DevId == pstChnPort->s32DevId
            && pos->stChnPort.s32ChnId == pstChnPort->s32ChnId && pos->stChnPort.eModId == pstChnPort->eModId)
        {
            *ppstDumpListHead = pos;
            return MI_SUCCESS;
        }
    }
    pstList = CamOsMemAlloc(sizeof(MI_RGN_IMPL_DumpChnPortListHead_t));
    mi_rgn_MemAllocCnt((MI_VIRT)pstList, sizeof(MI_RGN_IMPL_DumpChnPortListHead_t), TRUE);
    MI_RGN_BUG_ON(579, !pstList);
    memset(pstList, 0, sizeof(MI_RGN_IMPL_DumpChnPortListHead_t));
    pstList->stChnPort = *pstChnPort;
    memset(&stModTypeCap, 0, sizeof(mi_rgn_DrvModTypeCapability_t));
    g_stRegionList.stWinManger.fpGetModTypeCapability(pstList->stChnPort.eModId, &stModTypeCap);
    pstList->u8FrontBufferCount = stModTypeCap.u8OsdHwLayerCnt;
    pstList->pstFrontBuffer = CamOsMemAlloc(sizeof(MI_RGN_IMPL_DumpFrontBufferInfo_t) * pstList->u8FrontBufferCount);
    mi_rgn_MemAllocCnt((MI_VIRT)pstList->pstFrontBuffer, sizeof(MI_RGN_IMPL_DumpFrontBufferInfo_t) * pstList->u8FrontBufferCount, TRUE);
    MI_RGN_BUG_ON(586, !pstList->pstFrontBuffer);
    for (i = 0; i < pstList->u8FrontBufferCount; i++)
    {
        g_stRegionList.stWinManger.fpGetFrontBuffer(i, &pstList->stChnPort, &pstList->pstFrontBuffer[i].stFrontBuf,
                                                    &pstList->pstFrontBuffer[i].stPoint, &pstList->pstFrontBuffer[i].bShow,
                                                    &pstList->pstFrontBuffer[i].stOsdAlphaAttr, &pstList->pstFrontBuffer[i].u8MulListCnt,
                                                    &pstList->pstFrontBuffer[i].u8OsdCnt);
    }
    g_stRegionList.stWinManger.fpGetChnPortInfo(&pstList->stChnPort, &pstList->stScreenWindow, &pstList->bRealtimeFlip,
                                                &pstList->u32RefCvsOutCnt);
    CAM_OS_INIT_LIST_HEAD(&pstList->stDumpList);
    CAM_OS_LIST_ADD_TAIL(&pstList->stListHead, &g_DumpListHead);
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
    writeBytes = kernel_write(pFile, pszBuffer, u32Length, &pos);
    filp_close(pFile, NULL);
    set_fs(stSeg);
    return writeBytes;
}

static MI_S32 _MI_RGN_IMPL_DumpFrontBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 i;
    MI_BOOL bShow = TRUE;
    MI_U8 *pFileName;
    MI_RGN_ChnPort_t stChPort;
    MI_RGN_Point_t stPoint;
    MI_RGN_CanvasInfo_t stFrontBuff;
    char *ps8After = NULL;
    MI_U8 *u8DumpAddr;
    MI_RGN_OsdAlphaAttr_t stAlphaAttr;
    MI_U8 u8BufCnt;
    MI_U8 u8OsdCnt;
    mi_rgn_DrvModTypeCapability_t stModTypeCap;

    MI_RGN_ARGC_CHECK(682, argc, 6);
    pFileName = CamOsMemAlloc(MI_RGN_FILE_NAME_LEN);
    MI_RGN_PTR_CHECK(664, pFileName, return MI_ERR_RGN_NOMEM);
    mi_rgn_MemAllocCnt((MI_VIRT)pFileName, MI_RGN_FILE_NAME_LEN, TRUE);
    memset(pFileName, 0, MI_RGN_FILE_NAME_LEN);
    memset(&stChPort, 0, sizeof(MI_RGN_ChnPort_t));
    stChPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChPort.s32PortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    stPoint.u32X = 0;
    stPoint.u32Y = 0;
    CamOsTsemDown(&g_stRgnListSem);
    memset(&stModTypeCap, 0, sizeof(mi_rgn_DrvModTypeCapability_t));
    g_stRegionList.stWinManger.fpGetModTypeCapability(stChPort.eModId, &stModTypeCap);
    for (i = 0; i < stModTypeCap.u8OsdHwLayerCnt; i++)
    {
        memset(&stFrontBuff, 0, sizeof(MI_RGN_CanvasInfo_t));
        g_stRegionList.stWinManger.fpGetFrontBuffer(i, &stChPort, &stFrontBuff, &stPoint, &bShow, &stAlphaAttr, &u8BufCnt, &u8OsdCnt);
        if (stFrontBuff.phyAddr || stFrontBuff.stSize.u32Width || stFrontBuff.stSize.u32Height || stFrontBuff.u32Stride)
        {
            u8DumpAddr = mi_sys_Vmap(stFrontBuff.phyAddr, stFrontBuff.stSize.u32Height * stFrontBuff.u32Stride, TRUE);
            if (!u8DumpAddr)
            {
                DBG_EXIT_ERR(684, "Map error.\n");
                continue;
            }
            snprintf((char *)pFileName, MI_RGN_FILE_NAME_LEN, "%s/Mod%d_Dev%d_Chn%d_Port%d_frontBuf%d_fmt%d_%dX%d_stride%d", argv[5], stChPort.eModId,
                    stChPort.s32DevId, stChPort.s32ChnId, stChPort.s32PortId, i, stFrontBuff.ePixelFmt, stFrontBuff.stSize.u32Width,
                    stFrontBuff.stSize.u32Height, stFrontBuff.u32Stride);
            _MI_RGN_IMPL_DumpInfoToFile(pFileName, u8DumpAddr, stFrontBuff.stSize.u32Height * stFrontBuff.u32Stride);
            mi_sys_UnVmap(u8DumpAddr);
            handle.OnPrintOut(handle, "dump Mod %d Dev %d chn %d port %d frontbuff info to %s\n", stChPort.eModId, stChPort.s32DevId,
                              stChPort.s32ChnId, stChPort.s32PortId, pFileName);
        }
    }
    CamOsTsemUp(&g_stRgnListSem);
    mi_rgn_MemFreeCnt((MI_VIRT)pFileName, TRUE);
    CamOsMemRelease(pFileName);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpRgnBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_rgn_CanvasListData_t *pstCld;
    MI_U8 *pFileName;
    MI_RGN_IMPL_HandleListData_t *pstHl = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    char *ps8After = NULL;
    MI_HANDLE hHandle;
    MI_U8 *u8DumpAddr;

    MI_RGN_ARGC_CHECK(737, argc, 3);
    hHandle = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    pFileName = CamOsMemAlloc(MI_RGN_FILE_NAME_LEN);
    MI_RGN_PTR_CHECK(719, pFileName, return MI_ERR_RGN_NOMEM);
    mi_rgn_MemAllocCnt((MI_VIRT)pFileName, MI_RGN_FILE_NAME_LEN, TRUE);
    memset(pFileName, 0, MI_RGN_FILE_NAME_LEN);
    CamOsTsemDown(&g_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHl);
    if (pstHl && pstHl->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
    {
        CamOsTsemDown(&pstHl->pstCanvasListHeadData->stCanvasListSem);
        if (CAM_OS_LIST_EMPTY(&pstHl->pstCanvasListHeadData->canvasList))
        {
            DBG_EXIT_ERR(731, "Canvas List is empty.\n");
            CamOsTsemUp(&pstHl->pstCanvasListHeadData->stCanvasListSem);
            s32ErrorCode = MI_ERR_RGN_NOBUF;
            goto EXIT;
        }
        pstCld = CAM_OS_CONTAINER_OF(pstHl->pstCanvasListHeadData->canvasList.pPrev, mi_rgn_CanvasListData_t, canvasList);
        CamOsTsemUp(&pstHl->pstCanvasListHeadData->stCanvasListSem);
        u8DumpAddr = mi_sys_Vmap(pstCld->stCanvasInfo.phyAddr, pstCld->stCanvasInfo.stSize.u32Height * pstCld->stCanvasInfo.u32Stride, TRUE);
        if (!u8DumpAddr)
        {
            DBG_EXIT_ERR(743, "Map error.\n");
            s32ErrorCode = MI_ERR_RGN_NOBUF;
            goto EXIT;
        }
        snprintf((char *)pFileName, MI_RGN_FILE_NAME_LEN, "%s/Rgn%ld_canvasInfo_fmt%d_%dX%d_stride%d", argv[2], (long)hHandle, pstCld->stCanvasInfo.ePixelFmt,
                pstCld->stCanvasInfo.stSize.u32Width, pstCld->stCanvasInfo.stSize.u32Height, pstCld->stCanvasInfo.u32Stride);
        _MI_RGN_IMPL_DumpInfoToFile(pFileName, u8DumpAddr, pstCld->stCanvasInfo.stSize.u32Height * pstCld->stCanvasInfo.u32Stride);
        mi_sys_UnVmap(u8DumpAddr);
        handle.OnPrintOut(handle, "dump rgn %d canvas info to %s\n", hHandle, pFileName);
    }
EXIT:
    CamOsTsemUp(&g_stRgnListSem);
    mi_rgn_MemFreeCnt((MI_VIRT)pFileName, TRUE);
    CamOsMemRelease(pFileName);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_IMPL_DumpBufUsedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    handle.OnPrintOut(handle, "\n---------------------------------------- Start dump info of buffers in used ----------------------------------------\n");
    CamOsTsemDown(&g_stBufCntSem);
    handle.OnPrintOut(handle, "Memory used:\n");
    handle.OnPrintOut(handle, "%-10s : %d bytes\n", "kmalloc", g_stBufCntHead.u32BufferCntKmalloc);
    handle.OnPrintOut(handle, "%-10s : %d bytes\n", "mma malloc", g_stBufCntHead.u32BufferCntMma);
    CamOsTsemUp(&g_stBufCntSem);
    handle.OnPrintOut(handle, "---------------------------------------- End dump info of buffers in used ------------------------------------------\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpChannelPortInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 i;
    MI_RGN_IMPL_DumpChnPortListHead_t *pstDumpListHead = NULL;
    MI_RGN_ChnPort_t stChPort;
    MI_RGN_ChnPortParam_t stChnPortPara;
    MI_RGN_IMPL_HandleListData_t *pstHl;
    MI_RGN_IMPL_WindowHandler_t *pstWl;
    MI_RGN_IMPL_DumpChnPort_t *pstChnPort;
    MI_RGN_IMPL_DumpChnPort_t *pstChnPortN;
    MI_RGN_IMPL_DumpChnPortListHead_t *pos;
    MI_RGN_IMPL_DumpChnPortListHead_t *posN;

    CamOsTsemDown(&g_stRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstHl, &g_stRegionList.handleList, handleList)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstWl, &pstHl->handleToWinHandler, handleToWinHandler)
        {
            memset(&stChPort, 0, sizeof(stChPort));
            memset(&stChnPortPara, 0, sizeof(stChnPortPara));
            g_stRegionList.stWinManger.fpGetChPort(pstWl->hWinHandler, &stChPort);
            g_stRegionList.stWinManger.fpGetAttr(pstWl->hWinHandler, &stChnPortPara);
            pstChnPort = CamOsMemAlloc(sizeof(MI_RGN_IMPL_DumpChnPort_t));
            mi_rgn_MemAllocCnt((MI_VIRT)pstChnPort, sizeof(MI_RGN_IMPL_DumpChnPort_t), TRUE);
            MI_RGN_BUG_ON(820, !pstChnPort);
            pstChnPort->hHandle = pstHl->hHandle;
            pstChnPort->stRgnAttr = pstHl->stRegAttr;
            pstChnPort->stChnPortPara = stChnPortPara;
            _MI_RGN_IMPL_GetDumpListHead(&stChPort, &pstDumpListHead);
            CAM_OS_LIST_ADD_TAIL(&pstChnPort->stDumpList, &pstDumpListHead->stDumpList);
        }
    }
    CamOsTsemUp(&g_stRgnListSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_DumpListHead, stListHead)
    {
        handle.OnPrintOut(handle, "\n---------------------------------- Start dump Mod %d device %d Channel %d port %d info --------------------------------------------------\n",
                          pos->stChnPort.eModId, pos->stChnPort.s32DevId, pos->stChnPort.s32ChnId, pos->stChnPort.s32PortId);
        handle.OnPrintOut(handle, "--------------------------------------------------- ChnPort Info --------------------------------------------------------------------\n");
        handle.OnPrintOut(handle, "%17s%17s%17s%17s\n%17d%17d%17d%17s\n", "ScreenWidth", "ScreenHeight", "EqOutRangeCnt", "RealtimeFlip",
                          pos->stScreenWindow.u32Width, pos->stScreenWindow.u32Height, pos->u32RefCvsOutCnt,
                          pos->bRealtimeFlip ? "Enable" : "Disable");
        handle.OnPrintOut(handle, "-------------------------------------------------- frontbuff info ------------------------------------------------------------------\n");
        handle.OnPrintOut(handle, "%6s%6s%9s%9s%6s%8s%9s%9s%9s%9s%10s%9s%8s%8s%7s%7s\n", "Index", "bShow", "OffsetX", "OffsetY", "Width",
                          "Height", "Stride", "Format", "VirAddr", "PhyAddr", "AlphaMode", "AlphaVal", "BgAlpha", "FgAlpha", "BufCnt", "OsdCnt");
        for (i = 0; i < pos->u8FrontBufferCount; i++)
        {
            switch (pos->pstFrontBuffer[i].stOsdAlphaAttr.eAlphaMode)
            {
                case E_MI_RGN_PIXEL_ALPHA:
                    handle.OnPrintOut(handle, "%6d%6d%9d%9d%6d%8d%9d%9d%9x%9llx%10s%9s%8d%8d%7d%7d\n", i, pos->pstFrontBuffer[i].bShow,
                                      pos->pstFrontBuffer[i].stPoint.u32X, pos->pstFrontBuffer[i].stPoint.u32Y,
                                      pos->pstFrontBuffer[i].stFrontBuf.stSize.u32Width, pos->pstFrontBuffer[i].stFrontBuf.stSize.u32Height,
                                      pos->pstFrontBuffer[i].stFrontBuf.u32Stride, pos->pstFrontBuffer[i].stFrontBuf.ePixelFmt,
                                      pos->pstFrontBuffer[i].stFrontBuf.virtAddr, pos->pstFrontBuffer[i].stFrontBuf.phyAddr, "Pixel", "",
                                      pos->pstFrontBuffer[i].stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha,
                                      pos->pstFrontBuffer[i].stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha,
                                      pos->pstFrontBuffer[i].u8MulListCnt, pos->pstFrontBuffer[i].u8OsdCnt);
                    break;
                case E_MI_RGN_CONSTANT_ALPHA:
                    handle.OnPrintOut(handle, "%6d%6d%9d%9d%6d%8d%9d%9d%9x%9llx%10s%9d%8s%8s%7d%7d\n", i, pos->pstFrontBuffer[i].bShow,
                                      pos->pstFrontBuffer[i].stPoint.u32X, pos->pstFrontBuffer[i].stPoint.u32Y,
                                      pos->pstFrontBuffer[i].stFrontBuf.stSize.u32Width, pos->pstFrontBuffer[i].stFrontBuf.stSize.u32Height,
                                      pos->pstFrontBuffer[i].stFrontBuf.u32Stride, pos->pstFrontBuffer[i].stFrontBuf.ePixelFmt,
                                      pos->pstFrontBuffer[i].stFrontBuf.virtAddr, pos->pstFrontBuffer[i].stFrontBuf.phyAddr, "Constant",
                                      pos->pstFrontBuffer[i].stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha, "", "",
                                      pos->pstFrontBuffer[i].u8MulListCnt, pos->pstFrontBuffer[i].u8OsdCnt);
                    break;
                default:
                    MI_RGN_BUG(878);
                    break;
            }
        }
        mi_rgn_MemFreeCnt((MI_VIRT)pos->pstFrontBuffer, TRUE);
        CamOsMemRelease(pos->pstFrontBuffer);
        handle.OnPrintOut(handle, "--------------------------------------------------- region info --------------------------------------------------------------------\n");
        handle.OnPrintOut(handle, "%8s%7s%7s%7s%9s%7s%7s%7s%10s%10s%8s%9s%9s%10s%8s%8s\n", "Handle", "Type", "bShow", "Layer", "Color", "Width",
                          "Height", "Stride", "PositionX", "PositionY", "Format", "VirAddr", "PhyAddr", "AlphaMode", "BgAlpha", "FgAlpha");
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnPort, pstChnPortN, &pos->stDumpList, stDumpList)
        {
            if (pstChnPort->stRgnAttr.eType == E_MI_RGN_TYPE_OSD)
            {
                switch (pstChnPort->stChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr.eAlphaMode)
                {
                    case E_MI_RGN_PIXEL_ALPHA:
                        handle.OnPrintOut(handle, "%8d%7s%7d%7d%9s%7d%7d%7d%10d%10d%8d%9x%9llx%10s%8d%8d\n", pstChnPort->hHandle, "OSD",
                                          pstChnPort->stChnPortPara.bShow, pstChnPort->stChnPortPara.unPara.stOsdChnPort.u32Layer, "",
                                          pstChnPort->stRgnAttr.stOsdInitParam.stSize.u32Width,
                                          pstChnPort->stRgnAttr.stOsdInitParam.stSize.u32Height, pstChnPort->stBackgroundBuf.u32Stride,
                                          pstChnPort->stChnPortPara.stPoint.u32X, pstChnPort->stChnPortPara.stPoint.u32Y,
                                          pstChnPort->stRgnAttr.stOsdInitParam.ePixelFmt, pstChnPort->stBackgroundBuf.virtAddr,
                                          pstChnPort->stBackgroundBuf.phyAddr, "Pixel",
                                          pstChnPort->stChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8BgAlpha,
                                          pstChnPort->stChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha);
                        break;
                    case E_MI_RGN_CONSTANT_ALPHA:
                        handle.OnPrintOut(handle, "%8d%7s%7d%7d%9s%7d%7d%7d%10d%10d%8d%9x%9llx%10s%8d\n", pstChnPort->hHandle, "OSD",
                                          pstChnPort->stChnPortPara.bShow, pstChnPort->stChnPortPara.unPara.stOsdChnPort.u32Layer, "",
                                          pstChnPort->stRgnAttr.stOsdInitParam.stSize.u32Width,
                                          pstChnPort->stRgnAttr.stOsdInitParam.stSize.u32Height, pstChnPort->stBackgroundBuf.u32Stride,
                                          pstChnPort->stChnPortPara.stPoint.u32X, pstChnPort->stChnPortPara.stPoint.u32Y,
                                          pstChnPort->stRgnAttr.stOsdInitParam.ePixelFmt, pstChnPort->stBackgroundBuf.virtAddr,
                                          pstChnPort->stBackgroundBuf.phyAddr, "Constant",
                                          pstChnPort->stChnPortPara.unPara.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.u8ConstantAlpha);
                        break;
                    default:
                        MI_RGN_BUG(925);
                        break;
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
            mi_rgn_MemFreeCnt((MI_VIRT)pstChnPort, TRUE);
            CamOsMemRelease(pstChnPort);
        }
        handle.OnPrintOut(handle, "--------------------------------------- End dump Mod %d Dev %d Channel %d port %d info --------------------------------------------------------\n",
                          pos->stChnPort.eModId, pos->stChnPort.s32DevId, pos->stChnPort.s32ChnId, pos->stChnPort.s32PortId);
        CAM_OS_LIST_DEL(&pos->stListHead);
        mi_rgn_MemFreeCnt((MI_VIRT)pos, TRUE);
        CamOsMemRelease(pos);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DumpPalette(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_PaletteTable_t *pstPalette;
    MI_U16 u16Idx;

    pstPalette = CamOsMemAlloc(sizeof(MI_RGN_PaletteTable_t));
    mi_rgn_MemAllocCnt((MI_VIRT)pstPalette, sizeof(MI_RGN_PaletteTable_t), TRUE);
    MI_RGN_BUG_ON(970, !pstPalette);
    handle.OnPrintOut(handle, "\n------------------------------------- Start dump palette--------------------------------------------------------------\n");
    handle.OnPrintOut(handle, "%8s%8s%8s%8s%8s\n", "Index", "Alpha", "Red", "Green", "Blue");
    g_stRegionList.stWinManger.fpGetPalette(pstPalette);
    for (u16Idx = 0; u16Idx < MI_RGN_MAX_PALETTE_TABLE_NUM; u16Idx++)
    {
        handle.OnPrintOut(handle, "%8d%8x%8x%8x%8x\n", u16Idx, pstPalette->astElement[u16Idx].u8Alpha, pstPalette->astElement[u16Idx].u8Red,
                          pstPalette->astElement[u16Idx].u8Green, pstPalette->astElement[u16Idx].u8Blue);
    }
    handle.OnPrintOut(handle, "------------------------------------- End dump palette--------------------------------------------------------------\n");
    mi_rgn_MemFreeCnt((MI_VIRT)pstPalette, TRUE);
    CamOsMemRelease(pstPalette);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_SetDispOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_U8 u8Idx;
    MI_BOOL bOff;
    char *ps8After = NULL;

    MI_RGN_ARGC_CHECK(948, argc, 7);
    memset(&stChnPort, 0, sizeof(MI_RGN_ChnPort_t));
    stChnPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChnPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChnPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChnPort.s32PortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    u8Idx = CamOsStrtoul((const char *)argv[5], &ps8After, 10);
    bOff = CamOsStrtoul((const char *)argv[6], &ps8After, 10);
    bOff = !bOff;
    g_stRegionList.stWinManger.fpDisplayOnOff(&stChnPort, u8Idx, bOff);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_SetColorKeyMask(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32ColorKeyMask;
    MI_U8 *pu8Str = argc > 1 ? argv[1] : NULL;

    if (pu8Str)
    {
        if (pu8Str[0] == '0' && (pu8Str[1] == 'x' || pu8Str[1] == 'X'))
        {
            pu8Str += 2;
        }
        if (sscanf((const char *)pu8Str, "%x", &u32ColorKeyMask) != 1)
        {
            return MI_ERR_RGN_ILLEGAL_PARAM;
        }
        g_stRegionList.stBufManger.fpBufferSetColorKeyMask(u32ColorKeyMask);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_DebugRgnWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    char *ps8After = NULL;

    MI_RGN_ARGC_CHECK(984, argc, 5);
    stChnPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChnPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChnPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChnPort.s32PortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    g_stRegionList.stWinManger.fpDebugRgnWin(&stChnPort);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_ForceUpdate(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;
    MI_RGN_IMPL_WindowHandler_t *pstWh = NULL;
    char *ps8After = NULL;
    MI_HANDLE hHandle;

    MI_RGN_ARGC_CHECK(997, argc, 2);
    hHandle = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    MI_RGN_INIT_CHECK(1070, return MI_ERR_RGN_NOTREADY);
    MI_RGN_HANDLE_CHECK(1071, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    CamOsTsemDown(&g_stRgnListSem);
    s32ErrorCode = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1077, "Handle not found.\n");
        goto EXIT;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1084, "Region is not osd.\n");
        goto EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        g_stRegionList.stWinManger.fpCheckFrontBufferBusy(pstWh->hWinHandler);
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        g_stRegionList.stWinManger.fpBlitOsdFrontBuffer(pstWh->hWinHandler);
    }
EXIT:
    CamOsTsemUp(&g_stRgnListSem);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_IMPL_SetRealtimeFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_BOOL bOnOff;
    char *ps8After = NULL;

    MI_RGN_ARGC_CHECK(1035, argc, 6);
    stChnPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChnPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChnPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChnPort.s32PortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    bOnOff = CamOsStrtoul((const char *)argv[5], &ps8After, 10);
    g_stRegionList.stWinManger.fpSetRealtimeFilp(&stChnPort, bOnOff);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_SetMaxCanvasForHandle(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_HANDLE hHandle;
    MI_U16 u16LimitNum;
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_IMPL_HandleListData_t *pstHld = NULL;
    char *ps8After = NULL;

    MI_RGN_ARGC_CHECK(1050, argc, 3);
    hHandle = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    u16LimitNum = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    CamOsTsemDown(&g_stRgnListSem);
    s32ErrorCode = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstHld);
    if (!pstHld)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1142, "Handle not found.\n");
        CamOsTsemUp(&g_stRgnListSem);
        return s32ErrorCode;
    }
    g_stRegionList.stCvsManger.fpLimitCanvasNum(pstHld->pstCanvasListHeadData, u16LimitNum);
    CamOsTsemUp(&g_stRgnListSem);
    handle.OnPrintOut(handle, "LIMIT handle %d max canvas list number %d\n", hHandle, u16LimitNum);
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_IMPL_SetMaxCanvasForPath(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_U16 u16LimitNum;
    char *ps8After = NULL;

    MI_RGN_ARGC_CHECK(1075, argc, 6);
    stChnPort.eModId = CamOsStrtoul((const char *)argv[1], &ps8After, 10);
    stChnPort.s32DevId = CamOsStrtoul((const char *)argv[2], &ps8After, 10);
    stChnPort.s32ChnId = CamOsStrtoul((const char *)argv[3], &ps8After, 10);
    stChnPort.s32PortId = CamOsStrtoul((const char *)argv[4], &ps8After, 10);
    u16LimitNum = CamOsStrtoul((const char *)argv[5], &ps8After, 10);
    g_stRegionList.stWinManger.fpSetMaxCanvasNum(&stChnPort, u16LimitNum);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_MaskOperate(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_IMPL_OperateMask_e eOperateMask;

    if (argc != 3)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(1189, "Param count err\n");
        return s32ErrorCode;
    }
    if (strcmp((const char *)argv[1], "attach") && strcmp((const char *)argv[1], "detach") && strcmp((const char *)argv[1], "bitmap")
        && strcmp((const char *)argv[1], "setattr") && strcmp((const char *)argv[1], "getcanvas")
        && strcmp((const char *)argv[1], "updatecanvas"))
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(1197, "Param [%s] Illegal\n", argv[1]);
        return s32ErrorCode;
    }
    switch (argv[1][0])
    {
        case 'a':
            eOperateMask = E_MI_RGN_OPS_MASK_ATTACH;
            break;
        case 'd':
            eOperateMask = E_MI_RGN_OPS_MASK_DETACH;
            break;
        case 'b':
            eOperateMask = E_MI_RGN_OPS_MASK_SETBITMAP;
            break;
        case 's':
            eOperateMask = E_MI_RGN_OPS_MASK_SETATTR;
            break;
        case 'g':
            eOperateMask = E_MI_RGN_OPS_MASK_GETCANVAS;
            break;
        case 'u':
            eOperateMask = E_MI_RGN_OPS_MASK_UPDATECANVAS;
            break;
        default:
            eOperateMask = E_MI_RGN_OPS_MASK_MAX;
            break;
    }
    if (!strcmp((const char *)argv[2], "on"))
    {
        g_stRegionList.u16OperateMask |= eOperateMask;
    }
    else if (!strcmp((const char *)argv[2], "off"))
    {
        g_stRegionList.u16OperateMask &= ~eOperateMask;
    }
    else
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(1232, "Param [%s] Illegal\n", argv[2]);
    }
    return s32ErrorCode;
}

static MI_S32 _MI_RGN_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    _MI_RGN_IMPL_GetCapability(handle, u32DevId, 0, NULL, pUsrData);
    _MI_RGN_IMPL_DumpRegionAttr(handle, u32DevId, 0, NULL, pUsrData);
    _MI_RGN_IMPL_DumpOperateCount(handle, u32DevId, 0, NULL, pUsrData);
    _MI_RGN_IMPL_DumpChannelPortInfo(handle, u32DevId, 0, NULL, pUsrData);
    _MI_RGN_IMPL_DumpBufUsedInfo(handle, u32DevId, 0, NULL, pUsrData);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t h, MI_U32 u32DevId, void *pUsrData)
{
    h.OnPrintOut(h, "┌─────────────────────────────Region private debug command───────────────────────────┐\n");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "getcap", "");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "dumprgn", "");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "dumpchport", "");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "bufcnt", "");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "dumpRgnBuf", "[handle] [path]");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "dumpFrontBuf", "[modId] [devId] [chnId] [PortId] [path]");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "dumpPalette", "");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "setDispOnOff", "[ModId] [DevId] [ChnID] [PortID] [Idx] [OnOff]");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "forceUpdate", "[handle]");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "setcolorkeymask", "[colorkeymask]");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "setRealtimeFlip", "[modId] [devId] [chnId] [PortId] [OnOff]");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "setMaxCanvasForHandle", "[handle] [limitNum]");
    h.OnPrintOut(h, "│ %-30s│ %-50s │\n", "setMaxCanvasForPath", "[modId] [devId] [chnId] [PortId] [limitNum]");
    h.OnPrintOut(h, "└────────────────────────────────────────────────────────────────────────────────────┘\n");
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Init(MI_RGN_PaletteTable_t *pstPaletteTable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (g_stRegionList.bUsrInitFlag == TRUE)
    {
        return MI_ERR_RGN_BUSY;
    }
    MI_RGN_PTR_CHECK(1282, pstPaletteTable, return MI_ERR_RGN_NULL_PTR);
    s32Ret = mi_rgn_AccessDevice();
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    s32Ret = MI_RGN_DRV_InitBufWork();
    if (s32Ret != MI_SUCCESS)
    {
        mi_rgn_LeaveDevice();
        return s32Ret;
    }
    g_stRegionList.stWinManger.fpSetPalette(pstPaletteTable);
    memset(&g_stCapablity, 0, sizeof(mi_rgn_DrvCapability_t));
    g_stRegionList.stWinManger.fpGetCapability(&g_stCapablity);
    g_stRegionList.bUsrInitFlag = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_DeInit(void)
{
    if (!g_stRegionList.bUsrInitFlag)
    {
        return MI_ERR_RGN_BUSY;
    }
    g_stRegionList.bUsrInitFlag = FALSE;
    _MI_RGN_IMPL_ClearRgnBuffer();
    MI_RGN_DRV_DeinitBufWork();
    mi_rgn_LeaveDevice();
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Create(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    DBG_ENTER(1318);
    MI_RGN_PTR_CHECK(1319, pstRegion, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_HANDLE_CHECK(1320, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    MI_RGN_INIT_CHECK(1321, return MI_ERR_RGN_NOTREADY);
    CamOsTsemDown(&g_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (pstLd)
    {
        DBG_EXIT_ERR(1328, "Handle is exist.\n");
        CamOsTsemUp(&g_stRgnListSem);
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    pstLd = CamOsMemAlloc(sizeof(MI_RGN_IMPL_HandleListData_t));
    mi_rgn_MemAllocCnt((MI_VIRT)pstLd, sizeof(MI_RGN_IMPL_HandleListData_t), TRUE);
    MI_RGN_PTR_CHECK(1336, pstLd, CamOsTsemUp(&g_stRgnListSem); return MI_ERR_RGN_NOMEM);
    memset(pstLd, 0, sizeof(MI_RGN_IMPL_HandleListData_t));
    CAM_OS_INIT_LIST_HEAD(&pstLd->handleToWinHandler);
    switch (pstRegion->eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32ErrorCode = _MI_RGN_IMPL_CheckRgnOsdAttr(&pstRegion->stOsdInitParam);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1352, "Check osd attr error!\n");
                mi_rgn_MemFreeCnt((MI_VIRT)pstLd, TRUE);
                CamOsMemRelease(pstLd);
                CamOsTsemUp(&g_stRgnListSem);
                return s32ErrorCode;
            }
            pstLd->pstCanvasListHeadData = g_stRegionList.stCvsManger.fpCreateCanvasHead();
            MI_RGN_PTR_CHECK(1359, pstLd->pstCanvasListHeadData, mi_rgn_MemFreeCnt((MI_VIRT)pstLd, TRUE); CamOsMemRelease(pstLd);
                             CamOsTsemUp(&g_stRgnListSem); return MI_ERR_RGN_NOMEM);
            break;
        case E_MI_RGN_TYPE_COVER:
            break;
        default:
            DBG_EXIT_ERR(1373, "Region type error!\n");
            mi_rgn_MemFreeCnt((MI_VIRT)pstLd, TRUE);
            CamOsMemRelease(pstLd);
            CamOsTsemUp(&g_stRgnListSem);
            return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pstLd->hHandle = hHandle;
    pstLd->stRegAttr = *pstRegion;
    CAM_OS_LIST_ADD_TAIL(&pstLd->handleList, &g_stRegionList.handleList);
    CamOsTsemUp(&g_stRgnListSem);
    DBG_EXIT_OK(1387);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_IMPL_Destroy(MI_RGN_HANDLE hHandle)
{
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;
    MI_RGN_IMPL_WindowHandler_t *pstWh;
    MI_RGN_IMPL_WindowHandler_t *pstWhN;
    MI_S32 s32ErrorCode = MI_SUCCESS;

    MI_RGN_INIT_CHECK(1399, return MI_ERR_RGN_NOTREADY);
    MI_RGN_HANDLE_CHECK(1400, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    CamOsTsemDown(&g_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1407, "Handle not found.\n");
        CamOsTsemUp(&g_stRgnListSem);
        return s32ErrorCode;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstWh, pstWhN, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        g_stRegionList.stWinManger.fpDestroy(pstWh->hWinHandler);
        CAM_OS_LIST_DEL(&pstWh->handleToWinHandler);
        mi_rgn_MemFreeCnt((MI_VIRT)pstWh, TRUE);
        CamOsMemRelease(pstWh);
    }
    switch (pstLd->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            g_stRegionList.stCvsManger.fpDestroyUnusedCanvas(pstLd->pstCanvasListHeadData);
            g_stRegionList.stCvsManger.fpDestroyCanvasHead(pstLd->pstCanvasListHeadData);
            break;
        case E_MI_RGN_TYPE_COVER:
            break;
        default:
            MI_RGN_BUG(1431);
            break;
    }
    CAM_OS_LIST_DEL(&pstLd->handleList);
    mi_rgn_MemFreeCnt((MI_VIRT)pstLd, TRUE);
    CamOsMemRelease(pstLd);
    CamOsTsemUp(&g_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_GetAttr(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;

    MI_RGN_INIT_CHECK(1448, return MI_ERR_RGN_NOTREADY);
    MI_RGN_HANDLE_CHECK(1449, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    MI_RGN_PTR_CHECK(1450, pstRegion, return MI_ERR_RGN_NULL_PTR);
    CamOsTsemDown(&g_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1461, "Handle not found.\n");
        CamOsTsemUp(&g_stRgnListSem);
        return s32ErrorCode;
    }
    *pstRegion = pstLd->stRegAttr;
    CamOsTsemUp(&g_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_SetBitMap(MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_CanvasInfo_t stCanvasInfoFrom;
    MI_RGN_CanvasInfo_t stCanvasInfoTo;
    mi_rgn_CanvasListData_t *pstCanvasLd = NULL;
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;
    MI_RGN_IMPL_WindowHandler_t *pstWh = NULL;
    MI_U32 u32Height;
    MI_U32 u32Width;
    MI_U32 u32Bits;
    MI_U32 u32CopyByte;
    MI_U8 *pAddr;
    void *pVirt;
    void *pUsrData;
    MI_U16 i;
    MI_U8 au8BufNamePrefix[16] = {0};

    MI_RGN_INIT_CHECK(1493, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1494, pstBitmap, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_PTR_CHECK(1495, pstBitmap->pData, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_HANDLE_CHECK(1496, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_SETBITMAP)
    {
        DBG_WRN(1500, "SetBitMap have be masked\n");
        return MI_SUCCESS;
    }
    CamOsTsemDown(&g_stRgnListSem);
    s32ErrorCode = _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1509, "Handle not found.\n");
        goto EXIT;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(1516, "Reg type error.\n");
        goto EXIT;
    }
    if (pstLd->virtAddr)
    {
        s32ErrorCode = MI_SUCCESS;
        DBG_WRN(1523, "Warning! GetCavas by another process, so ignore SetBitMap\n");
        goto EXIT;
    }
    stCanvasInfoFrom.ePixelFmt = pstBitmap->ePixelFormat;
    stCanvasInfoFrom.stSize = pstBitmap->stSize;
    MI_RGN_PIXEL_BITS(1532, stCanvasInfoFrom.ePixelFmt, stCanvasInfoFrom.stSize.u32Width, u32Bits);
    if (u32Bits == 0)
    {
        DBG_EXIT_ERR(1535, "ePixelFmt not support %d!\n", pstBitmap->ePixelFormat);
        goto EXIT;
    }
    stCanvasInfoFrom.u32Stride = (u32Bits + 7) / 8;
    if (_MI_RGN_IMPL_CheckCanvasBufAttr(&stCanvasInfoFrom) != MI_SUCCESS)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(1543, "ePixelFmt error!\n");
        goto EXIT;
    }
    pUsrData = pstBitmap->pData;
    sprintf((char *)au8BufNamePrefix, "rgn_cvs_%d", pstLd->hHandle);
    s32ErrorCode = g_stRegionList.stCvsManger.fpGetCanvas(pstLd->pstCanvasListHeadData, pstLd->stRegAttr.stOsdInitParam, au8BufNamePrefix,
                                                          &pstCanvasLd);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1552, "Get canvas err, canvas has been get already.\n");
        goto EXIT;
    }
    stCanvasInfoTo = pstCanvasLd->stCanvasInfo;
    if (stCanvasInfoFrom.ePixelFmt != stCanvasInfoTo.ePixelFmt)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(1559, "Pix fmt not match.\n");
        g_stRegionList.stCvsManger.fpDiscardUserCanvas(pstLd->pstCanvasListHeadData);
        goto EXIT;
    }
    u32Width = stCanvasInfoFrom.stSize.u32Width < stCanvasInfoTo.stSize.u32Width ? stCanvasInfoFrom.stSize.u32Width : stCanvasInfoTo.stSize.u32Width;
    u32Height = stCanvasInfoFrom.stSize.u32Height < stCanvasInfoTo.stSize.u32Height ? stCanvasInfoFrom.stSize.u32Height : stCanvasInfoTo.stSize.u32Height;
    MI_RGN_PIXEL_BITS(1569, stCanvasInfoTo.ePixelFmt, u32Width, u32Bits);
    if (u32Bits == 0)
    {
        DBG_EXIT_ERR(1572, "internal ePixelFmt error %d!\n", stCanvasInfoTo.ePixelFmt);
        g_stRegionList.stCvsManger.fpDiscardUserCanvas(pstLd->pstCanvasListHeadData);
        CamOsTsemUp(&g_stRgnListSem);
        MI_RGN_BUG(1576);
    }
    u32CopyByte = (u32Bits + 7) / 8;
    if (!access_ok(pUsrData, u32Height * stCanvasInfoFrom.u32Stride))
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(1589, "User data error.\n");
        g_stRegionList.stCvsManger.fpDiscardUserCanvas(pstLd->pstCanvasListHeadData);
        goto EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        g_stRegionList.stWinManger.fpCheckFrontBufferBusy(pstWh->hWinHandler);
    }
    pVirt = mi_sys_Vmap(stCanvasInfoTo.phyAddr, u32Height * stCanvasInfoTo.u32Stride, TRUE);
    if (!pVirt)
    {
        s32ErrorCode = MI_ERR_RGN_NOMEM;
        DBG_EXIT_ERR(1604, "User data error.\n");
        g_stRegionList.stCvsManger.fpDiscardUserCanvas(pstLd->pstCanvasListHeadData);
        goto EXIT;
    }
    if (u32Height < stCanvasInfoTo.stSize.u32Height || u32Width < stCanvasInfoTo.stSize.u32Width)
    {
        g_stRegionList.stCvsManger.fpSyncCanvas(pstLd->pstCanvasListHeadData);
    }
    pAddr = pVirt;
    for (i = 0; i < u32Height; i++)
    {
        CamOsCopyFromUpperLayer(pAddr, pUsrData, u32CopyByte);
        pUsrData += stCanvasInfoFrom.u32Stride;
        pAddr += stCanvasInfoTo.u32Stride;
    }
    mi_sys_VFlushInvCache(pVirt, u32Height * stCanvasInfoTo.u32Stride);
    mi_sys_UnVmap(pVirt);
    g_stRegionList.stCvsManger.fpUpdateCanvas(pstLd->pstCanvasListHeadData);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        g_stRegionList.stWinManger.fpBlitOsdFrontBuffer(pstWh->hWinHandler);
    }
    pstLd->stOperateRefCnt.u32SitBitMap++;
EXIT:
    CamOsTsemUp(&g_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_GetCanvasInfo(MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    mi_rgn_CanvasListData_t *pstCanvasLd = NULL;
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;
    MI_RGN_IMPL_WindowHandler_t *pstWh = NULL;
    MI_U8 au8BufNamePrefix[16] = {0};

    MI_RGN_INIT_CHECK(1653, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1654, pstCanvasInfo, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_HANDLE_CHECK(1655, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_GETCANVAS)
    {
        DBG_WRN(1659, "GetCanvas have be masked\n");
        return MI_SUCCESS;
    }
    CamOsTsemDown(&g_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1667, "Handle not found.\n");
        goto EXIT;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1674, "Region is not osd.\n");
        goto EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        g_stRegionList.stWinManger.fpCheckFrontBufferBusy(pstWh->hWinHandler);
    }
    sprintf((char *)au8BufNamePrefix, "rgn_cvs_%d", pstLd->hHandle);
    s32ErrorCode = g_stRegionList.stCvsManger.fpGetCanvas(pstLd->pstCanvasListHeadData, pstLd->stRegAttr.stOsdInitParam, au8BufNamePrefix,
                                                          &pstCanvasLd);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1687, "Get canvas err, canvas has been get already.\n");
        goto EXIT;
    }
    g_stRegionList.stCvsManger.fpSyncCanvas(pstLd->pstCanvasListHeadData);
    pstLd->u32Size = pstCanvasLd->stCanvasInfo.u32Stride * pstCanvasLd->stCanvasInfo.stSize.u32Height;
    s32ErrorCode = mi_sys_Mmap(pstCanvasLd->stCanvasInfo.phyAddr, pstLd->u32Size, (void **)&pstLd->virtAddr, TRUE);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1695, "mmap failed.\n");
        if (CAM_OS_LIST_EMPTY(&pstCanvasLd->canvasList))
        {
            g_stRegionList.stCvsManger.fpDiscardUserCanvas(pstLd->pstCanvasListHeadData);
        }
        else
        {
            g_stRegionList.stCvsManger.fpUpdateCanvas(pstLd->pstCanvasListHeadData);
        }
        pstLd->virtAddr = 0;
        goto EXIT;
    }
    mi_sys_VFlushInvCache((void *)pstLd->virtAddr, pstLd->u32Size);
    *pstCanvasInfo = pstCanvasLd->stCanvasInfo;
    pstCanvasInfo->virtAddr = pstLd->virtAddr;
    pstLd->stOperateRefCnt.u32GetCanvasCnt++;
EXIT:
    CamOsTsemUp(&g_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_UpdateCanvas(MI_RGN_HANDLE hHandle)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;
    MI_RGN_IMPL_WindowHandler_t *pstWh = NULL;

    MI_RGN_INIT_CHECK(1714, return MI_ERR_RGN_NOTREADY);
    MI_RGN_HANDLE_CHECK(1715, hHandle, return MI_ERR_RGN_INVALID_HANDLE);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_UPDATECANVAS)
    {
        DBG_WRN(1719, "UpdateCanvas have be masked\n");
        return MI_SUCCESS;
    }
    CamOsTsemDown(&g_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1728, "Handle not found.\n");
        goto EXIT;
    }
    if (pstLd->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1735, "Region is not osd.\n");
        goto EXIT;
    }
    if (!pstLd->virtAddr)
    {
        s32ErrorCode = MI_ERR_RGN_NOT_PERM;
        DBG_EXIT_ERR(1742, "Canvas didn't get.\n");
        goto EXIT;
    }
    mi_sys_VFlushInvCache((void *)pstLd->virtAddr, pstLd->u32Size);
    mi_sys_Munmap((void *)pstLd->virtAddr, pstLd->u32Size);
    g_stRegionList.stCvsManger.fpUpdateCanvas(pstLd->pstCanvasListHeadData);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstWh, &pstLd->handleToWinHandler, handleToWinHandler)
    {
        g_stRegionList.stWinManger.fpBlitOsdFrontBuffer(pstWh->hWinHandler);
    }
    pstLd->virtAddr = 0;
    pstLd->u32Size = 0;
    pstLd->stOperateRefCnt.u32UpdateCanvasCnt++;
EXIT:
    CamOsTsemUp(&g_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_AttachToChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;
    MI_RGN_IMPL_WindowHandler_t *pstWh = NULL;

    MI_RGN_INIT_CHECK(1775, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1776, pstChnPort, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_PTR_CHECK(1777, pstChnAttr, return MI_ERR_RGN_NULL_PTR);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_ATTACH)
    {
        DBG_WRN(1781, "Attach have be masked\n");
        return MI_SUCCESS;
    }
    CamOsTsemDown(&g_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1790, "Handle not found.\n");
        goto EXIT;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWh);
    if (s32ErrorCode != MI_SUCCESS || pstWh)
    {
        s32ErrorCode = MI_ERR_RGN_BUSY;
        DBG_EXIT_ERR(1798, "Channel port had been attached.\n");
        goto EXIT;
    }
    switch (pstLd->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdAlphaAttr(&pstChnAttr->unPara.stOsdChnPort.stOsdAlphaAttr);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1810, "Osd alpha para error\n");
                goto EXIT;
            }
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdPosAttr(&pstChnAttr->stPoint, pstLd->stRegAttr.stOsdInitParam.ePixelFmt);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1817, "Osd pos error\n");
                goto EXIT;
            }
            s32ErrorCode = _MI_RGN_IMPL_CheckRgnOsdModCap(pstLd->stRegAttr.stOsdInitParam.ePixelFmt, pstChnPort->eModId);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1824, "Osd format not support\n");
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
            s32ErrorCode = _MI_RGN_IMPL_CheckCoverAttr(&pstChnAttr->stPoint, &pstChnAttr->unPara.stCoverChnPort);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1834, "Cover attr error!\n");
                goto EXIT;
            }
            break;
        default:
            MI_RGN_BUG(1841);
            break;
    }
    pstWh = CamOsMemAlloc(sizeof(MI_RGN_IMPL_WindowHandler_t));
    mi_rgn_MemAllocCnt((MI_VIRT)pstWh, sizeof(MI_RGN_IMPL_WindowHandler_t), TRUE);
    MI_RGN_PTR_CHECK(1848, pstWh, s32ErrorCode = MI_ERR_RGN_NOMEM; goto EXIT);
    memset(pstWh, 0, sizeof(MI_RGN_IMPL_WindowHandler_t));
    s32ErrorCode = g_stRegionList.stWinManger.fpCreate(&pstWh->hWinHandler, pstChnPort, pstChnAttr, &pstLd->stRegAttr,
                                                       pstLd->pstCanvasListHeadData);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1856, "Window create error.\n");
        mi_rgn_MemFreeCnt((MI_VIRT)pstWh, TRUE);
        CamOsMemRelease(pstWh);
        goto EXIT;
    }
    CAM_OS_LIST_ADD_TAIL(&pstWh->handleToWinHandler, &pstLd->handleToWinHandler);
    pstLd->stOperateRefCnt.u32AttachCnt++;
EXIT:
    CamOsTsemUp(&g_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_DetachFromChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;
    MI_RGN_IMPL_WindowHandler_t *pstWh = NULL;

    MI_RGN_INIT_CHECK(1879, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1880, pstChnPort, return MI_ERR_RGN_NULL_PTR);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_DETACH)
    {
        DBG_WRN(1884, "Detach have be masked\n");
        return MI_SUCCESS;
    }
    CamOsTsemDown(&g_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1893, "Handle not found.\n");
        CamOsTsemUp(&g_stRgnListSem);
        return s32ErrorCode;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWh);
    if (s32ErrorCode != MI_SUCCESS || !pstWh)
    {
        s32ErrorCode = MI_ERR_RGN_BUSY;
        DBG_EXIT_ERR(1901, "pstChnPort and handle not matched.\n");
        CamOsTsemUp(&g_stRgnListSem);
        return s32ErrorCode;
    }
    g_stRegionList.stWinManger.fpDestroy(pstWh->hWinHandler);
    CAM_OS_LIST_DEL(&pstWh->handleToWinHandler);
    mi_rgn_MemFreeCnt((MI_VIRT)pstWh, TRUE);
    CamOsMemRelease(pstWh);
    pstLd->stOperateRefCnt.u32DetachCnt++;
    CamOsTsemUp(&g_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_SetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;
    MI_RGN_IMPL_WindowHandler_t *pstWh = NULL;

    MI_RGN_INIT_CHECK(1926, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(1927, pstChnPortAttr, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_PTR_CHECK(1928, pstChnPort, return MI_ERR_RGN_NULL_PTR);
    if (g_stRegionList.u16OperateMask & E_MI_RGN_OPS_MASK_SETATTR)
    {
        DBG_WRN(1932, "SetDisplayAttr have be masked\n");
        return MI_SUCCESS;
    }
    CamOsTsemDown(&g_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(1941, "Handle not found.\n");
        goto EXIT;
    }
    switch (pstLd->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdAlphaAttr(&pstChnPortAttr->unPara.stOsdChnPort.stOsdAlphaAttr);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1952, "Osd alpha para error\n");
                goto EXIT;
            }
            s32ErrorCode = _MI_RGN_IMPL_CheckOsdPosAttr(&pstChnPortAttr->stPoint, pstLd->stRegAttr.stOsdInitParam.ePixelFmt);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1959, "Osd pos error\n");
                goto EXIT;
            }
            break;
        case E_MI_RGN_TYPE_COVER:
            s32ErrorCode = _MI_RGN_IMPL_CheckCoverAttr(&pstChnPortAttr->stPoint, &pstChnPortAttr->unPara.stCoverChnPort);
            if (s32ErrorCode != MI_SUCCESS)
            {
                DBG_EXIT_ERR(1970, "Cover attr error!\n");
                goto EXIT;
            }
            break;
        default:
            MI_RGN_BUG(1977);
            break;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWh);
    if (s32ErrorCode != MI_SUCCESS || !pstWh)
    {
        s32ErrorCode = MI_ERR_RGN_BUSY;
        DBG_EXIT_ERR(1984, "pstChnPort and handle not matched.\n");
        goto EXIT;
    }
    s32ErrorCode = g_stRegionList.stWinManger.fpSetAttr(pstWh->hWinHandler, pstChnPortAttr);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(1992, "Set chn attr error.\n");
        goto EXIT;
    }
    pstLd->stOperateRefCnt.u32SetAttrCnt++;
EXIT:
    CamOsTsemUp(&g_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_GetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_RGN_IMPL_HandleListData_t *pstLd = NULL;
    MI_RGN_IMPL_WindowHandler_t *pstWh = NULL;

    MI_RGN_INIT_CHECK(2009, return MI_ERR_RGN_NOTREADY);
    MI_RGN_PTR_CHECK(2010, pstChnPortAttr, return MI_ERR_RGN_NULL_PTR);
    MI_RGN_PTR_CHECK(2011, pstChnPort, return MI_ERR_RGN_NULL_PTR);
    CamOsTsemDown(&g_stRgnListSem);
    _MI_RGN_IMPL_GetHandleListData(hHandle, &pstLd);
    if (!pstLd)
    {
        s32ErrorCode = MI_ERR_RGN_INVALID_HANDLE;
        DBG_EXIT_ERR(2018, "Handle not found.\n");
        goto EXIT;
    }
    s32ErrorCode = _MI_RGN_IMPL_GetWindowListData(pstLd, pstChnPort, &pstWh);
    if (s32ErrorCode != MI_SUCCESS || !pstWh)
    {
        s32ErrorCode = MI_ERR_RGN_BUSY;
        DBG_EXIT_ERR(2026, "pstChnPort and handle not matched.\n");
        goto EXIT;
    }
    s32ErrorCode = g_stRegionList.stWinManger.fpGetAttr(pstWh->hWinHandler, pstChnPortAttr);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_EXIT_ERR(2034, "Get chn attr error.\n");
        goto EXIT;
    }
EXIT:
    CamOsTsemUp(&g_stRgnListSem);
    return s32ErrorCode;
}

MI_S32 MI_RGN_IMPL_SetEnv(void)
{
    CamOsTsemInit(&g_stRgnListSem, 1);
    CamOsTsemInit(&g_stRgnHalInsUpdateSem, 1);
    CamOsTsemInit(&g_stBufCntSem, 1);
    CamOsAtomicSet(&g_atImplInitRefCnt, 0);
    CamOsAtomicSet(&g_atInitDrvRefCnt, 0);
    MI_RGN_DRV_SetEnv();
    MI_RGN_DRV_GetInstance(&g_stRegionList.stWinManger, &g_stRegionList.stBufManger, &g_stRegionList.stCvsManger);
    return MI_SUCCESS;
}

inline MI_S32 mi_rgn_MemAllocCnt(MI_PHY pAddr, MI_U32 u32Size, MI_BOOL bMode)
{
    MI_RGN_IMPL_BufCntData_t *pstBufCnt;

    if (!pAddr)
    {
        return MI_ERR_RGN_NOMEM;
    }
    CamOsTsemDown(&g_stBufCntSem);
    pstBufCnt = CamOsMemAlloc(sizeof(MI_RGN_IMPL_BufCntData_t));
    if (!pstBufCnt)
    {
        CamOsTsemUp(&g_stBufCntSem);
        return MI_ERR_RGN_NOMEM;
    }
    g_stBufCntHead.u32BufferCntKmalloc += sizeof(MI_RGN_IMPL_BufCntData_t);
    pstBufCnt->pAddr = pAddr;
    pstBufCnt->u32Size = u32Size;
    if (bMode)
    {
        g_stBufCntHead.u32BufferCntKmalloc += u32Size;
    }
    else
    {
        g_stBufCntHead.u32BufferCntMma += u32Size;
    }
    CAM_OS_LIST_ADD_TAIL(&pstBufCnt->listBufCnt, &g_stBufCntHead.listBufCnt);
    CamOsTsemUp(&g_stBufCntSem);
    return MI_SUCCESS;
}

inline MI_S32 mi_rgn_MemFreeCnt(MI_PHY addr, MI_BOOL bMode)
{
    MI_RGN_IMPL_BufCntData_t *pos;
    MI_RGN_IMPL_BufCntData_t *posN;

    CamOsTsemDown(&g_stBufCntSem);
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, posN, &g_stBufCntHead.listBufCnt, listBufCnt)
    {
        if (pos->pAddr == addr)
        {
            CAM_OS_LIST_DEL(&pos->listBufCnt);
            g_stBufCntHead.u32BufferCntKmalloc -= sizeof(MI_RGN_IMPL_BufCntData_t);
            if (bMode)
            {
                g_stBufCntHead.u32BufferCntKmalloc -= pos->u32Size;
            }
            else
            {
                g_stBufCntHead.u32BufferCntMma -= pos->u32Size;
            }
            CamOsMemRelease(pos);
            CamOsTsemUp(&g_stBufCntSem);
            return MI_SUCCESS;
        }
    }
    CamOsTsemUp(&g_stBufCntSem);
    DBG_ERR(2113, "Free buf error Bad addr is %px.\n", addr);
    return MI_ERR_RGN_ILLEGAL_PARAM;
}

MI_S32 mi_rgn_NotifyFrameDone(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_PathContext_t *pstCtx)
{
    MI_U64 u64TimeMs;

    MI_RGN_BUG_ON(2123, !pstChnPort);
    MI_RGN_BUG_ON(2124, !pstCtx);
    u64TimeMs = CamOsGetTimeInMs();
    (void)u64TimeMs;
    if (g_stRegionList.stWinManger.fpDone(pstChnPort, pstCtx) != MI_SUCCESS)
    {
        DBG_EXIT_ERR(2131, "stWinManger done error.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

MI_S32 mi_rgn_Process(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdinf, mi_rgn_PathContext_t *pstCtx)
{
    MI_S32 s32ErrorCode = MI_SUCCESS;
    MI_U64 u64TimeMs;

    MI_RGN_BUG_ON(2146, !pstCmdInfo);
    MI_RGN_BUG_ON(2147, !pstCtx);
    u64TimeMs = CamOsGetTimeInMs();
    (void)u64TimeMs;
    CamOsTsemDown(&g_stRgnHalInsUpdateSem);
    if (g_stRegionList.stWinManger.fpUpdate(pstCmdInfo, cmdinf, pstCtx) != MI_SUCCESS)
    {
        s32ErrorCode = MI_ERR_RGN_ILLEGAL_PARAM;
        DBG_EXIT_ERR(2155, "Process error.\n");
    }
    CamOsTsemUp(&g_stRgnHalInsUpdateSem);
    return s32ErrorCode;
}

MI_S32 mi_rgn_Online(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_RGN_BUG_ON(2170, !pstChnPort);
    if (g_stRegionList.stWinManger.fpOnline(pstChnPort, enType, s32ProcessSourceId, cmdinf) != MI_SUCCESS)
    {
        DBG_EXIT_ERR(2174, "Offline error.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

MI_S32 mi_rgn_Offline(MI_RGN_ChnPort_t *pstChnPort, mi_rgn_ProcessSourceType_e enType, MI_S32 s32ProcessSourceId, MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_RGN_BUG_ON(2187, !pstChnPort);
    if (g_stRegionList.stWinManger.fpOffline(pstChnPort, enType, s32ProcessSourceId, cmdinf) != MI_SUCCESS)
    {
        DBG_EXIT_ERR(2191, "Offline error.\n");
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static const MI_ModuleDev_Proc_DbgFsCmd_t g_astRgnDbgFsCmds[] = {
    {"getcap", _MI_RGN_IMPL_GetCapability},
    {"getmodcap", _MI_RGN_IMPL_GetModTypeCapability},
    {"dumprgn", _MI_RGN_IMPL_DumpRegionAttr},
    {"dumpOperateCnt", _MI_RGN_IMPL_DumpOperateCount},
    {"dumpchport", _MI_RGN_IMPL_DumpChannelPortInfo},
    {"bufcnt", _MI_RGN_IMPL_DumpBufUsedInfo},
    {"dumpRgnBuf", _MI_RGN_IMPL_DumpRgnBufToFile},
    {"dumpFrontBuf", _MI_RGN_IMPL_DumpFrontBufToFile},
    {"dumpPalette", _MI_RGN_IMPL_DumpPalette},
    {"setDispOnOff", _MI_RGN_IMPL_SetDispOnOff},
    {"forceUpdate", _MI_RGN_IMPL_ForceUpdate},
    {"setcolorkeymask", _MI_RGN_IMPL_SetColorKeyMask},
    {"debugRgnWin", _MI_RGN_IMPL_DebugRgnWin},
    {"setRealtimeFlip", _MI_RGN_IMPL_SetRealtimeFlip},
    {"setMaxCanvasForHandle", _MI_RGN_IMPL_SetMaxCanvasForHandle},
    {"setMaxCanvasForPath", _MI_RGN_IMPL_SetMaxCanvasForPath},
    {"maskOperate", _MI_RGN_IMPL_MaskOperate},
};

MI_S32 MI_RGN_IMPL_DebugProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 i;

    for (i = 0; i < ARRAY_SIZE(g_astRgnDbgFsCmds); i++)
    {
        if (g_astRgnDbgFsCmds[i].fpExecCmd && !strcmp((const char *)argv[0], g_astRgnDbgFsCmds[i].pu8Cmd))
        {
            g_astRgnDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
        }
    }
    return MI_SUCCESS;
}

MI_S32 mi_rgn_AccessDevice(void)
{
    mi_sys_ModuleDevInfo_t *pstModuleInfo;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    if (MI_RGN_DRV_Init() != MI_SUCCESS)
    {
        return MI_ERR_RGN_BUSY;
    }
    pstModuleInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    MI_RGN_BUG_ON(2251, !pstModuleInfo);
    memset(pstModuleInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModuleInfo->eModuleId = E_MI_MODULE_ID_RGN;
    stModuleProcfsOps.OnDumpDevAttr = _MI_RGN_IMPL_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = NULL;
    stModuleProcfsOps.OnDumpInputPortAttr = NULL;
    stModuleProcfsOps.OnDumpOutPortAttr = NULL;
    stModuleProcfsOps.OnHelp = _MI_RGN_IMPL_OnHelp;
    stModuleProcfsOps.OnExecCmd = MI_RGN_IMPL_DebugProcOnExecCmd;
    g_hSysDrvHandle = mi_sys_RegisterDev(pstModuleInfo, NULL, &stModuleProcfsOps, MI_SYS_Proc_CommonRealGetSelfDir(MI_DEVICE_GetSelfDir_rgn()));
    CamOsMemRelease(pstModuleInfo);
    if (!g_hSysDrvHandle)
    {
        DBG_EXIT_ERR(2285, "mi_sys_RegisterDev error.\n");
        MI_RGN_DRV_Deinit();
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    return MI_SUCCESS;
}

MI_S32 mi_rgn_LeaveDevice(void)
{
    CamOsTsemDown(&g_stRgnHalInsUpdateSem);
    if (MI_RGN_DRV_Deinit() != MI_SUCCESS)
    {
        CamOsTsemUp(&g_stRgnHalInsUpdateSem);
        return MI_ERR_RGN_BUSY;
    }
    CamOsTsemUp(&g_stRgnHalInsUpdateSem);
    if (CamOsAtomicRead(&g_atImplInitRefCnt) == 0)
    {
        _MI_RGN_IMPL_MemCntPrint();
    }
    if (g_hSysDrvHandle)
    {
        mi_sys_UnRegisterDev(g_hSysDrvHandle);
    }
    return MI_SUCCESS;
}

MI_S32 mi_rgn_GetWinInstance(mi_rgn_WindowManger_t *pstWm)
{
    if (!pstWm)
    {
        return MI_ERR_RGN_BADADDR;
    }
    memcpy(pstWm, &g_stRegionList.stWinManger, sizeof(mi_rgn_WindowManger_t));
    return MI_SUCCESS;
}

MI_S32 mi_rgn_CloseGwin(mi_rgn_ProcessCmdInfo_t *pstCmdInfo, MHAL_CMDQ_CmdqInterface_t *cmdInf)
{
    if (g_stRegionList.stWinManger.fpCloseGwin(&pstCmdInfo->stChnPort, pstCmdInfo->stChnPortAttr.enType,
                                               pstCmdInfo->stChnPortAttr.s32ProcessSourceId, cmdInf)
        != MI_SUCCESS)
    {
        DBG_EXIT_ERR(2325, "Close Gwin err\n");
        return MI_ERR_RGN_BADADDR;
    }
    return MI_SUCCESS;
}

MI_U32 mi_rgn_GetCmdqSize(mi_rgn_ProcessSourceType_e eType)
{
    return g_stRegionList.stWinManger.fpGetCmdqSize(eType);
}
