#include <linux/kernel.h>
#include <linux/math64.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_debug.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_rgn_datatype.h"
#include "../rgn/hal_common/mhal_rgn_datatype.h"
#include "rgn/mi_rgn_datatype_internal.h"
#include "hal_debug.h"

#define RGN_BANNER(handle, fmt, ...) DBG_BANNER_SIZE(handle, 139, 137, '-', fmt, ##__VA_ARGS__)

#define RGN_HELP(cmd, param) handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", cmd, param)

#define RGN_TIME_CNT_NUM 10

#define RGN_SUPPORT(flag) ((flag) ? "Support" : "Unsupport")

#define RGN_WIN_OPS (&(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger)

struct MI_RGN_Debug_DumpFrontBufferInfo_s
{
    MI_BOOL bShow;
    mi_rgn_BufInfo_t stFrontBuf;
    MI_RGN_OsdAlphaAttr_t stOsdAlphaAttr;
    MI_RGN_Point_t stPoint;
    MI_U8 u8PaletteIdx;
    MI_U8 u8MulListCnt;
    MI_U8 u8OsdCnt;
};

typedef struct MI_RGN_Debug_DumpFrontBufferInfo_s MI_RGN_Debug_DumpFrontBufferInfo_t;

struct MI_RGN_Debug_DumpColorInvertInfo_s
{
    MI_RGN_ColorInvertAttr_t stColorInvertAttr;
    mi_rgn_BufInfo_t stWriteBuf;
    mi_rgn_BufInfo_t stReadBuf;
    MI_U8 u8StorageMode;
    MI_U8 u8CalMode;
};

typedef struct MI_RGN_Debug_DumpColorInvertInfo_s MI_RGN_Debug_DumpColorInvertInfo_t;

struct MI_RGN_Debug_DumpChnPortListHead_s
{
    struct CamOsListHead_t stListHead;
    struct CamOsListHead_t stDumpList;
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_Debug_DumpFrontBufferInfo_t *pstFrontBuffer;
    MI_RGN_Debug_DumpColorInvertInfo_t stColorInvertInfo;
    MI_RGN_Size_t stScreenWindow;
    MI_U8 u8FrontBufferCount;
    MI_BOOL bRealtimeFlip;
    mi_rgn_TimeCntFifo_t stEnqueue;
    mi_rgn_TimeCntFifo_t stDequeue;
    MI_U32 u32EnqueueCnt;
    MI_U32 u32DequeueCnt;
    MI_U32 u32OsdRewind;
    MI_U32 u32MapRewind;
    MI_BOOL abMaskInfo[4];
};

typedef struct MI_RGN_Debug_DumpChnPortListHead_s MI_RGN_Debug_DumpChnPortListHead_t;

struct MI_RGN_Debug_DumpChnPort_s
{
    struct CamOsListHead_t stDumpList;
    MI_S32 hHandle;
    MI_RGN_Attr_t stRgnAttr;
    MI_RGN_CanvasInfo_t stBackgroundBuf;
    MI_RGN_ChnPortParam_t stChnPortPara;
};

typedef struct MI_RGN_Debug_DumpChnPort_s MI_RGN_Debug_DumpChnPort_t;

static MI_S32 _MI_RGN_Debug_GetCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpRegionAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpOperateCount(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpChannelPortInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpBufUsedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_GetModTypeCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpRgnBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpPalette(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_SetColorKeyMask(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DebugRgnWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_MaskOperate(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpFrontBufferInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_SetMaxCanvasForPath(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_SetRealtimeFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_ForceUpdate(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_SetDispOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpFrontBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_UpdataFrontBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_SetOverlayBlending(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_SetRgnOnOffByType(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

static struct CamOsListHead_t g_DumpListHead = {.pNext = &g_DumpListHead, .pPrev = &g_DumpListHead};

mi_rgn_ModRefOpsParam_t **gp_stRgnModRefDbgParam;

mi_rgn_DrvCapability_t g_stRgnCapablity;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astRgnDbgFsCmds[21] = {
    {.pu8Cmd = "getcap", .fpExecCmd = _MI_RGN_Debug_GetCapability},
    {.pu8Cmd = "dumprgn", .fpExecCmd = _MI_RGN_Debug_DumpRegionAttr},
    {.pu8Cmd = "dumpOperateCnt", .fpExecCmd = _MI_RGN_Debug_DumpOperateCount},
    {.pu8Cmd = "dumpFrontBufInfo", .fpExecCmd = _MI_RGN_Debug_DumpFrontBufferInfo},
    {.pu8Cmd = "dumpchport", .fpExecCmd = _MI_RGN_Debug_DumpChannelPortInfo},
    {.pu8Cmd = "bufcnt", .fpExecCmd = _MI_RGN_Debug_DumpBufUsedInfo},
    {.pu8Cmd = "getmodcap", .fpExecCmd = _MI_RGN_Debug_GetModTypeCapability},
    {.pu8Cmd = "dumpRgnBuf", .fpExecCmd = _MI_RGN_Debug_DumpRgnBufToFile},
    {.pu8Cmd = "dumpFrontBuf", .fpExecCmd = _MI_RGN_Debug_DumpFrontBufToFile},
    {.pu8Cmd = "dumpPalette", .fpExecCmd = _MI_RGN_Debug_DumpPalette},
    {.pu8Cmd = "setDispOnOff", .fpExecCmd = _MI_RGN_Debug_SetDispOnOff},
    {.pu8Cmd = "forceUpdate", .fpExecCmd = _MI_RGN_Debug_ForceUpdate},
    {.pu8Cmd = "setcolorkeymask", .fpExecCmd = _MI_RGN_Debug_SetColorKeyMask},
    {.pu8Cmd = "debugRgnWin", .fpExecCmd = _MI_RGN_Debug_DebugRgnWin},
    {.pu8Cmd = "setRealtimeFlip", .fpExecCmd = _MI_RGN_Debug_SetRealtimeFlip},
    {.pu8Cmd = "setMaxCanvasForPath", .fpExecCmd = _MI_RGN_Debug_SetMaxCanvasForPath},
    {.pu8Cmd = "maskOperate", .fpExecCmd = _MI_RGN_Debug_MaskOperate},
    {.pu8Cmd = "updateFrontBufInfo", .fpExecCmd = _MI_RGN_Debug_UpdataFrontBuffer},
    {.pu8Cmd = "setOverlayBlending", .fpExecCmd = _MI_RGN_Debug_SetOverlayBlending},
    {.pu8Cmd = "setRgnOnOff", .fpExecCmd = _MI_RGN_Debug_SetRgnOnOffByType},
    {.pu8Cmd = "help", .fpExecCmd = _MI_RGN_Debug_OnHelp},
};

static __always_inline char *_MI_RGN_Debug_TypeName(MI_RGN_Type_e eType)
{
    switch (eType)
    {
        case E_MI_RGN_TYPE_OSD:
            return "OSD";
        case E_MI_RGN_TYPE_COVER:
            return "COVER";
        case E_MI_RGN_TYPE_FRAME:
            return "FRAME";
        default:
            return "LINE";
    }
}

static __always_inline char *_MI_RGN_Debug_PixelFmtName(MI_RGN_PixelFormat_e ePixelFmt)
{
    switch (ePixelFmt)
    {
        case E_MI_RGN_PIXEL_FORMAT_ARGB1555:
            return "argb1555";
        case E_MI_RGN_PIXEL_FORMAT_ARGB4444:
            return "argb4444";
        case E_MI_RGN_PIXEL_FORMAT_I2:
            return "i2";
        case E_MI_RGN_PIXEL_FORMAT_I4:
            return "i4";
        case E_MI_RGN_PIXEL_FORMAT_I8:
            return "i8";
        case E_MI_RGN_PIXEL_FORMAT_RGB565:
            return "rgb565";
        default:
            return "argb8888";
    }
}

static __always_inline void _MI_RGN_Debug_TimeCntAvg(mi_rgn_TimeCntFifo_t *pstFifo, MI_S64 *ps64CostAvg, MI_S64 *ps64IntervalAvg)
{
    MI_S64 s64CostSum = 0, s64IntervalSum = 0;
    MI_U8 i = 0, j, u8Next;

    *ps64CostAvg     = 0;
    *ps64IntervalAvg = 0;
    if (pstFifo->u8Front == RGN_TIME_CNT_NUM)
    {
        return;
    }
    while (1)
    {
        j      = pstFifo->u8Front + i;
        u8Next = (j + 1) % RGN_TIME_CNT_NUM;
        if (u8Next == pstFifo->u8Rear)
        {
            break;
        }
        j %= RGN_TIME_CNT_NUM;
        s64CostSum += CamOsTimeDiff(&pstFifo->astTimeCnt[j].stStart, &pstFifo->astTimeCnt[j].stEnd, CAM_OS_TIME_DIFF_US);
        s64IntervalSum += CamOsTimeDiff(&pstFifo->astTimeCnt[j].stEnd, &pstFifo->astTimeCnt[u8Next].stStart, CAM_OS_TIME_DIFF_MS);
        i++;
    }
    if (i)
    {
        *ps64CostAvg     = s64CostSum / i;
        *ps64IntervalAvg = s64IntervalSum / i;
    }
}

static __always_inline MI_U32 _MI_RGN_Debug_BufFmtToPixelFmt(mi_rgn_BufFmt_e eFmt)
{
    static const MI_U8 au8Fmt[] = {0, 1, 7, 2, 3, 4, 5, 6};

    return eFmt < ARRAY_SIZE(au8Fmt) ? au8Fmt[eFmt] : 7;
}

static __always_inline void _MI_RGN_Debug_GetAverageTime(mi_rgn_TimeCntFifo_t *pstFifo, MI_S64 *ps64Cost, MI_S64 *ps64Interval)
{
    mi_rgn_TimeCntData_t *pstCur;
    mi_rgn_TimeCntData_t *pstNext;
    MI_S64 s64Cost = 0;
    MI_S64 s64Interval = 0;
    MI_U8 u8Cnt = 0;
    MI_U8 u8Idx;

    if (pstFifo->u8Front != ARRAY_SIZE(pstFifo->astTimeCnt))
    {
        for (;; u8Cnt++)
        {
            u8Idx = pstFifo->u8Front + u8Cnt;
            if ((u8Idx + 1) % ARRAY_SIZE(pstFifo->astTimeCnt) == pstFifo->u8Rear)
            {
                break;
            }
            pstCur = &pstFifo->astTimeCnt[u8Idx % ARRAY_SIZE(pstFifo->astTimeCnt)];
            pstNext = &pstFifo->astTimeCnt[(u8Idx + 1) % ARRAY_SIZE(pstFifo->astTimeCnt)];
            s64Cost += CamOsTimeDiff(&pstCur->stStart, &pstCur->stEnd, CAM_OS_TIME_DIFF_US);
            s64Interval += CamOsTimeDiff(&pstCur->stEnd, &pstNext->stStart, CAM_OS_TIME_DIFF_MS);
        }
    }
    *ps64Cost = u8Cnt ? s64Cost / u8Cnt : 0;
    *ps64Interval = u8Cnt ? s64Interval / u8Cnt : 0;
}

static __always_inline void _MI_RGN_Debug_PrintOsd(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPort_t *pstDump)
{
    MI_RGN_OsdInitParam_t *pstInit = &pstDump->stRgnAttr.stOsdInitParam;
    MI_RGN_OsdChnPortParam_t *pstOsd = &pstDump->stChnPortPara.stOsdChnPort;
    MI_RGN_AlphaModePara_u *pstAlpha = &pstOsd->stOsdAlphaAttr.stAlphaPara;

    if (pstOsd->stOsdAlphaAttr.eAlphaMode == E_MI_RGN_PIXEL_ALPHA)
    {
        handle.OnPrintOut(handle, "%6d%7s%6d%6d%9s%6d%6d%6d%7d%9s%8s%10s%7d%10s%9s%8d%8d%11d\n", pstDump->hHandle, "OSD", pstDump->stChnPortPara.bShow, pstDump->stChnPortPara.u32Layer, "", pstOsd->stPoint.u32X, pstOsd->stPoint.u32Y, pstInit->stSize.u32Width, pstInit->stSize.u32Height, "", "", "", pstInit->ePixelFmt, "Pixel", "", pstAlpha->stArgb1555Alpha.u8BgAlpha, pstAlpha->stArgb1555Alpha.u8FgAlpha, pstOsd->u8PaletteIdx);
    }
    else if (pstOsd->stOsdAlphaAttr.eAlphaMode == E_MI_RGN_CONSTANT_ALPHA)
    {
        handle.OnPrintOut(handle, "%6d%7s%6d%6d%9s%6d%6d%6d%7d%9s%8s%10s%7d%10s%9d%8s%8s%11d\n", pstDump->hHandle, "OSD", pstDump->stChnPortPara.bShow, pstDump->stChnPortPara.u32Layer, "", pstOsd->stPoint.u32X, pstOsd->stPoint.u32Y, pstInit->stSize.u32Width, pstInit->stSize.u32Height, "", "", "", pstInit->ePixelFmt, "Constant", pstAlpha->u8ConstantAlpha, "", "", pstOsd->u8PaletteIdx);
    }
    else
    {
        MI_SYS_Proc_BugOn(550);
    }
}

static __always_inline void _MI_RGN_Debug_PrintCover(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPort_t *pstDump)
{
    MI_RGN_ChnPortParam_t *pstParam = &pstDump->stChnPortPara;
    MI_RGN_CoverChnPortParam_t *pstCover = &pstParam->stCoverChnPort;
    MI_U8 i;

    if (pstCover->eMode == E_MI_RGN_COVER_MODE_COLOR)
    {
        if (pstCover->eAreaType == E_MI_RGN_AREA_TYPE_RECT)
        {
            handle.OnPrintOut(handle, "%6d%7s%6d%6d%9d%6d%6d%6d%7d%9x\n", pstDump->hHandle, "COVER", pstParam->bShow, pstParam->u32Layer, 0, pstCover->stRect.s32X, pstCover->stRect.s32Y, pstCover->stRect.u32Width, pstCover->stRect.u32Height, pstCover->stColorAttr.u32Color);
            return;
        }
        handle.OnPrintOut(handle, "%6d%7s%6d%6d%9d%6d%6d%6s%7s%9x\n", pstDump->hHandle, "COVER", pstParam->bShow, pstParam->u32Layer, pstCover->eAreaType, pstCover->stPoly.astCoord[0].u32X, pstCover->stPoly.astCoord[0].u32Y, "", "", pstCover->stColorAttr.u32Color);
    }
    else
    {
        if (pstCover->eAreaType == E_MI_RGN_AREA_TYPE_RECT)
        {
            handle.OnPrintOut(handle, "%6d%7s%6d%6d%9d%6d%6d%6d%7d%9s%8d\n", pstDump->hHandle, "MOSAIC", pstParam->bShow, pstParam->u32Layer, 0, pstCover->stRect.s32X, pstCover->stRect.s32Y, pstCover->stRect.u32Width, pstCover->stRect.u32Height, "", pstCover->stMosaicAttr.eBlkSize);
            return;
        }
        handle.OnPrintOut(handle, "%6d%7s%6d%6d%9d%6d%6d%6s%7s%9s%8d\n", pstDump->hHandle, "MOSAIC", pstParam->bShow, pstParam->u32Layer, pstCover->eAreaType, pstCover->stPoly.astCoord[0].u32X, pstCover->stPoly.astCoord[0].u32Y, "", "", "", pstCover->stMosaicAttr.eBlkSize);
    }
    for (i = 1; i < pstCover->stPoly.u8VertexNum; i++)
    {
        handle.OnPrintOut(handle, "%6s%7s%6s%6s%9s%6d%6d\n", "", "", "", "", "", pstCover->stPoly.astCoord[i].u32X, pstCover->stPoly.astCoord[i].u32Y);
    }
}

static __always_inline void _MI_RGN_Debug_PrintRegions(MI_SYS_DEBUG_HANDLE_t handle, struct CamOsListHead_t *pstList)
{
    struct CamOsListHead_t *pstPos;
    struct CamOsListHead_t *pstNext;
    MI_RGN_Debug_DumpChnPort_t *pstDump;
    MI_RGN_ChnPortParam_t *pstParam;

    RGN_BANNER(handle, "region Info");
    handle.OnPrintOut(handle, "%6s%7s%6s%6s%9s%6s%6s%6s%7s%9s%8s%10s%7s%10s%9s%8s%8s%11s\n", "Handle", "Type", "bShow", "Layer", "areaType", "PosX", "PosY", "Width", "Height", "Color", "BlkSize", "thickness", "Format", "AlphaMode", "AlphaVal", "BgAlpha", "FgAlpha", "paletteIdx");
    CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, pstList)
    {
        pstDump = CAM_OS_CONTAINER_OF(pstPos, MI_RGN_Debug_DumpChnPort_t, stDumpList);
        pstParam = &pstDump->stChnPortPara;
        switch (pstDump->stRgnAttr.eType)
        {
            case E_MI_RGN_TYPE_OSD:
                _MI_RGN_Debug_PrintOsd(handle, pstDump);
                break;
            case E_MI_RGN_TYPE_COVER:
                _MI_RGN_Debug_PrintCover(handle, pstDump);
                break;
            case E_MI_RGN_TYPE_FRAME:
                handle.OnPrintOut(handle, "%6d%7s%6d%6d%9s%6d%6d%6d%7d%9x%8s%10d\n", pstDump->hHandle, "FRAME", pstParam->bShow, pstParam->u32Layer, "", pstParam->stFrameChnPort.stRect.s32X, pstParam->stFrameChnPort.stRect.s32Y, pstParam->stFrameChnPort.stRect.u32Width, pstParam->stFrameChnPort.stRect.u32Height, pstParam->stFrameChnPort.u32Color, "", pstParam->stFrameChnPort.u8Thickness);
                break;
            default:
                continue;
        }
        CAM_OS_LIST_DEL(pstPos);
        CamOsMemRelease(pstDump);
    }
}

static __always_inline void _MI_RGN_Debug_PrintChnPort(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPortListHead_t *pstHead)
{
    mi_rgn_TimeCntFifo_t *pstEnq = &pstHead->stEnqueue;
    mi_rgn_TimeCntFifo_t *pstDeq = &pstHead->stDequeue;
    MI_RGN_Debug_DumpColorInvertInfo_t *pstInvert = &pstHead->stColorInvertInfo;
    MI_S64 s64EnqCost;
    MI_S64 s64EnqInterval;
    MI_S64 s64DeqCost;
    MI_S64 s64DeqInterval;

    RGN_BANNER(handle, "ChnPort Info");
    handle.OnPrintOut(handle, "%17s%17s%17s%17s%17s%17s%17s\n", "ScreenWidth", "ScreenHeight", "RealtimeFlip", "EnqueueCnt", "DequeueCnt", "OsdRewindCnt", "MapRewindCnt");
    handle.OnPrintOut(handle, "%17d%17d%17s%17d%17d%17d%17d\n", pstHead->stScreenWindow.u32Width, pstHead->stScreenWindow.u32Height, pstHead->bRealtimeFlip ? "Enable" : "Disable", pstHead->u32EnqueueCnt, pstHead->u32DequeueCnt, pstHead->u32OsdRewind, pstHead->u32MapRewind);
    RGN_BANNER(handle, "Disp OnOff Info");
    handle.OnPrintOut(handle, "%17s%17s%17s%17s\n", "OSD", "COVER", "FRAME", "LINE");
    handle.OnPrintOut(handle, "%17s%17s%17s%17s\n", pstHead->abMaskInfo[0] ? "Off" : "On", pstHead->abMaskInfo[1] ? "Off" : "On", pstHead->abMaskInfo[2] ? "Off" : "On", "Off");
    RGN_BANNER(handle, "ChnPort Time Info");
    _MI_RGN_Debug_GetAverageTime(pstEnq, &s64EnqCost, &s64EnqInterval);
    _MI_RGN_Debug_GetAverageTime(pstDeq, &s64DeqCost, &s64DeqInterval);
    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "EnqueueCost(us)", "EnqueueInterval(ms)", "DequeueCost(us)", "DequeueInterval(ms)");
    handle.OnPrintOut(handle, "%20lld%20lld%20lld%20lld (avg)\n", s64EnqCost, s64EnqInterval, s64DeqCost, s64DeqInterval);
    handle.OnPrintOut(handle, "%20lld%20lld%20lld%20lld (max)\n", pstEnq->s64CostMax, pstEnq->s64FpsMax, pstDeq->s64CostMax, pstDeq->s64FpsMax);
    handle.OnPrintOut(handle, "%20lld%20lld%20lld%20lld (min)\n", pstEnq->s64CostMin, pstEnq->s64FpsMin, pstDeq->s64CostMin, pstDeq->s64FpsMin);
    RGN_BANNER(handle, "ColorInvert Info");
    handle.OnPrintOut(handle, "%12s%12s%12s%12s%12s%12s%13s%13s%12s%12s\n", "Enable", "WorkMode", "BlkSzHori", "BlkSzVert", "ThreshHigh", "ThreshLow", "ReadPhyAddr", "WritePhyAddr", "StorageMode", "CalMode");
    handle.OnPrintOut(handle, "%12d%12d%12d%12d%12d%12d%13llx%13llx%12d%12d\n", pstInvert->stColorInvertAttr.bEnable, pstInvert->stColorInvertAttr.eWorkMode, pstInvert->stColorInvertAttr.eBlkSizeHori, pstInvert->stColorInvertAttr.eBlkSizeVert, pstInvert->stColorInvertAttr.u8ThresholdHigh, pstInvert->stColorInvertAttr.u8ThresholdLow, pstInvert->stReadBuf.phyAddr, pstInvert->stWriteBuf.phyAddr, pstInvert->u8StorageMode, pstInvert->u8CalMode);
}

static __always_inline MI_U32 _MI_RGN_Debug_ParseU32(MI_U8 *pu8Str, MI_U32 u32Base)
{
    char *pcEnd = NULL;

    return CamOsStrtoul((char *)pu8Str, &pcEnd, u32Base);
}

static __always_inline MI_U64 _MI_RGN_Debug_ParseU64(MI_U8 *pu8Str, MI_U32 u32Base)
{
    char *pcEnd = NULL;

    return CamOsStrtoull((char *)pu8Str, &pcEnd, u32Base);
}

static __always_inline void _MI_RGN_Debug_ParseChnPort(MI_U8 **argv, MI_RGN_ChnPort_t *pstChnPort)
{
    pstChnPort->eModId     = _MI_RGN_Debug_ParseU32(argv[1], 10);
    pstChnPort->s32DevId   = _MI_RGN_Debug_ParseU32(argv[2], 10);
    pstChnPort->s32ChnId   = _MI_RGN_Debug_ParseU32(argv[3], 10);
    pstChnPort->s32PortId  = _MI_RGN_Debug_ParseU32(argv[4], 10);
    pstChnPort->bInputPort = _MI_RGN_Debug_ParseU32(argv[5], 10) != 0;
}

static __always_inline MI_U16 _MI_RGN_Debug_OperateMask(MI_U8 u8Cmd)
{
    switch (u8Cmd)
    {
        case 'a':
            return E_MI_RGN_OPS_MASK_ATTACH;
        case 'b':
            return E_MI_RGN_OPS_MASK_SETBITMAP;
        case 'd':
            return E_MI_RGN_OPS_MASK_DETACH;
        case 'g':
            return E_MI_RGN_OPS_MASK_GETCANVAS;
        case 's':
            return E_MI_RGN_OPS_MASK_SETATTR;
        case 'u':
            return E_MI_RGN_OPS_MASK_UPDATECANVAS;
        default:
            return E_MI_RGN_OPS_MASK_MAX;
    }
}

static MI_S32 _MI_RGN_Debug_GetHandleListData(MI_RGN_HANDLE hHandle, mi_rgn_HandleListData_t **ppHandleListData)
{
    struct CamOsListHead_t *pstPos;
    mi_rgn_HandleListData_t *pstHandle;

    *ppHandleListData = NULL;
    CAM_OS_LIST_FOR_EACH(pstPos, &(*gp_stRgnModRefDbgParam)->pRegionList->handleList)
    {
        pstHandle = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        if (pstHandle->hHandle == hHandle)
        {
            *ppHandleListData = pstHandle;
            break;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_SetRgnOnOffByType(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_RGN_Type_e eType;
    MI_U32 u32OnOff;

    if (argc != 8)
    {
        DBG_WRN(1558, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    _MI_RGN_Debug_ParseChnPort(argv, &stChnPort);
    eType    = _MI_RGN_Debug_ParseU32(argv[6], 10);
    u32OnOff = _MI_RGN_Debug_ParseU32(argv[7], 10);
    if (RGN_WIN_OPS->fpMaskChnPortRgn(&stChnPort, eType, u32OnOff == 0) == MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "Path [%d-%d-%d-%d-%d] %s set to %s\n", stChnPort.eModId, stChnPort.s32DevId, stChnPort.s32ChnId, stChnPort.s32PortId,
                          stChnPort.bInputPort, _MI_RGN_Debug_TypeName(eType), u32OnOff ? "show" : "hide");
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_SetOverlayBlending(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_U32 u32OnOff;

    if (argc != 6)
    {
        DBG_WRN(1518, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    stChnPort.eModId    = _MI_RGN_Debug_ParseU32(argv[1], 10);
    stChnPort.s32DevId  = _MI_RGN_Debug_ParseU32(argv[2], 10);
    stChnPort.s32ChnId  = _MI_RGN_Debug_ParseU32(argv[3], 10);
    stChnPort.s32PortId = _MI_RGN_Debug_ParseU32(argv[4], 10);
    u32OnOff            = _MI_RGN_Debug_ParseU32(argv[5], 10);
    if (!RGN_WIN_OPS->fpSetOverlayBlending)
    {
        DBG_EXIT_ERR(1534, "fpSetOverlayBlending null\n");
        return MI_SUCCESS;
    }
    if (RGN_WIN_OPS->fpSetOverlayBlending(&stChnPort, u32OnOff != 0) == MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "Path [%d-%d-%d-%d] %s osd blending\n", stChnPort.eModId, stChnPort.s32DevId, stChnPort.s32ChnId, stChnPort.s32PortId,
                          u32OnOff ? "support" : "unsupport");
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_SetMaxCanvasForPath(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_U32 u32Num;

    if (argc != 7)
    {
        DBG_WRN(1193, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    _MI_RGN_Debug_ParseChnPort(argv, &stChnPort);
    u32Num = _MI_RGN_Debug_ParseU32(argv[6], 10);
    if (RGN_WIN_OPS->fpSetMaxCanvasNum)
    {
        RGN_WIN_OPS->fpSetMaxCanvasNum(&stChnPort, u32Num);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_SetRealtimeFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_U32 u32OnOff;

    if (argc != 7)
    {
        DBG_WRN(1224, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    _MI_RGN_Debug_ParseChnPort(argv, &stChnPort);
    u32OnOff = _MI_RGN_Debug_ParseU32(argv[6], 10);
    if (RGN_WIN_OPS->fpSetRealtimeFilp)
    {
        RGN_WIN_OPS->fpSetRealtimeFilp(&stChnPort, u32OnOff != 0);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_DebugRgnWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_U32 u32Mask, u32EnCnt, u32Cnt;

    if (argc != 9)
    {
        DBG_WRN(945, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    _MI_RGN_Debug_ParseChnPort(argv, &stChnPort);
    u32Mask  = _MI_RGN_Debug_ParseU32(argv[6], 16);
    u32EnCnt = _MI_RGN_Debug_ParseU32(argv[7], 10);
    u32Cnt   = _MI_RGN_Debug_ParseU32(argv[8], 10);
    if (RGN_WIN_OPS->fpDebugRgnWin)
    {
        RGN_WIN_OPS->fpDebugRgnWin(&stChnPort, u32Mask, u32EnCnt != 0, u32Cnt);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_SetColorKeyMask(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Mask;

    if (argc != 2)
    {
        DBG_WRN(918, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    u32Mask = _MI_RGN_Debug_ParseU32(argv[1], 16);
    if (!RGN_WIN_OPS->fpBufferSetColorKeyMask)
    {
        DBG_EXIT_ERR(928, "fpBufferSetColorKeyMask null\n");
        return MI_SUCCESS;
    }
    RGN_WIN_OPS->fpBufferSetColorKeyMask(u32Mask);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_ForceUpdate(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_rgn_HandleListData_t *pstHandle = NULL;
    struct CamOsListHead_t *pstPos;
    MI_RGN_HANDLE hHandle;

    hHandle = _MI_RGN_Debug_ParseU32(argv[1], 10);
    if (argc != 2)
    {
        DBG_WRN(1255, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    if (!(*gp_stRgnModRefDbgParam)->pRegionList->bUsrInitFlag)
    {
        DBG_EXIT_ERR(1259, "RGN did not init\n", MI_SYS_Proc_FuncName(), 1259);
        return MI_ERR_RGN_NOTREADY;
    }
    if (hHandle >= 1024)
    {
        DBG_EXIT_ERR(1260, "Handle num out of range.\n");
        return MI_ERR_RGN_INVALID_HANDLE;
    }
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    _MI_RGN_Debug_GetHandleListData(hHandle, &pstHandle);
    if (!pstHandle)
    {
        DBG_EXIT_ERR(1266, "Handle not found.\n");
        goto exit;
    }
    if (pstHandle->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        DBG_EXIT_ERR(1272, "Region is not osd.\n");
        goto exit;
    }
    CAM_OS_LIST_FOR_EACH(pstPos, &pstHandle->handleToWinHandler)
    {
        if (!RGN_WIN_OPS->fpHoldFrontBuffer)
        {
            DBG_EXIT_ERR(1284, "fpHoldFrontBuffer null\n");
            continue;
        }
        RGN_WIN_OPS->fpHoldFrontBuffer(CAM_OS_CONTAINER_OF(pstPos, mi_rgn_WindowHandler_t, handleToWinHandler)->hWinHandler);
    }
    CAM_OS_LIST_FOR_EACH(pstPos, &pstHandle->handleToWinHandler)
    {
        if (!RGN_WIN_OPS->fpBlitOsdFrontBuffer)
        {
            DBG_EXIT_ERR(1295, "fpBlitOsdFrontBuffer null\n");
            continue;
        }
        RGN_WIN_OPS->fpBlitOsdFrontBuffer(CAM_OS_CONTAINER_OF(pstPos, mi_rgn_WindowHandler_t, handleToWinHandler)->hWinHandler);
    }
exit:
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_SetDispOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    MI_U32 u32Idx, u32OnOff;

    if (argc != 8)
    {
        DBG_WRN(1317, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    _MI_RGN_Debug_ParseChnPort(argv, &stChnPort);
    u32Idx   = _MI_RGN_Debug_ParseU32(argv[6], 10);
    u32OnOff = _MI_RGN_Debug_ParseU32(argv[7], 10);
    if (RGN_WIN_OPS->fpDisplayOnOff)
    {
        RGN_WIN_OPS->fpDisplayOnOff(&stChnPort, u32Idx, u32OnOff == 0);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_DumpPalette(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_PaletteTable_t *pstPalette;
    MI_RGN_PaletteElement_t *pstElement;
    int i;

    if (argc != 1)
    {
        DBG_WRN(883, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    pstPalette = CamOsMemAlloc(sizeof(*pstPalette));
    MI_BUG_ON(888, !pstPalette);
    RGN_BANNER(handle, "Start dump palette");
    handle.OnPrintOut(handle, "%8s%8s%8s%8s%8s\n", "Index", "Alpha", "Red", "Green", "Blue");
    if (RGN_WIN_OPS->fpGetPalette)
    {
        RGN_WIN_OPS->fpGetPalette(pstPalette);
    }
    for (i = 0; i < 256; i++)
    {
        pstElement = &pstPalette->astElement[i];
        handle.OnPrintOut(handle, "%8d%8x%8x%8x%8x\n", i, pstElement->u8Alpha, pstElement->u8Red, pstElement->u8Green, pstElement->u8Blue);
    }
    RGN_BANNER(handle, "End dump palette");
    CamOsMemRelease(pstPalette);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_GetModTypeCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPort_t stChnPort;
    mi_rgn_DrvModTypeCapability_t stCap;
    int i;

    if (argc != 6)
    {
        DBG_WRN(753, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    CamOsMemset(&stCap, 0, sizeof(stCap));
    _MI_RGN_Debug_ParseChnPort(argv, &stChnPort);
    if (RGN_WIN_OPS->fpGetModTypeCapability)
    {
        RGN_WIN_OPS->fpGetModTypeCapability(&stChnPort, &stCap);
    }
    RGN_BANNER(handle, "Start dump region capability info");
    handle.OnPrintOut(handle, "  %-18s : %-11s\n", "Osd", RGN_SUPPORT(stCap.bSupportOsd));
    handle.OnPrintOut(handle, "  %-18s : %-11s\n", "CI", RGN_SUPPORT(stCap.bSupportColorInvert));
    handle.OnPrintOut(handle, "  %-18s :\n", "Mff");
    handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Mff type", "rect", "poly");
    handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Cover color mode", RGN_SUPPORT(stCap.bSupportCover), RGN_SUPPORT(stCap.bSupportCoverPoly));
    handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Cover mosaic mode", RGN_SUPPORT(stCap.bSupportMosaic), RGN_SUPPORT(stCap.bSupportMosaicPoly));
    handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Frame", RGN_SUPPORT(stCap.bSupportFrame), "Unsupport");
    handle.OnPrintOut(handle, "  %-18s : %d frontbuffs\n", "osd", stCap.u8OsdHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %d windows\n", "cover color mode", stCap.u8CoverHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %d windows\n", "cover mosaic mode", stCap.u8MosaicHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %d windows\n", "frame", stCap.u8FrameHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %d windows\n", "hollow line", stCap.u8HollowLineHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %d windows\n", "solid line", stCap.u8SolidLineHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %-11s\n", "Osd X pos overlap", RGN_SUPPORT(stCap.bSupportXPosOverlap));
    handle.OnPrintOut(handle, "  %-18s : %-11s\n", "Osd overlap", RGN_SUPPORT(stCap.bSupportOverlap));
    for (i = 0; i < ARRAY_SIZE(stCap.baSupportOsdFmt); i++)
    {
        handle.OnPrintOut(handle, "%-20s : fmt%10s %-11s\n", "Osd supported format", _MI_RGN_Debug_PixelFmtName(i), RGN_SUPPORT(stCap.baSupportOsdFmt[i]));
    }
    handle.OnPrintOut(handle, "%-20s | %12s | %12s | %12s\n", "Supported block size", "block size", "mosaic", "color invert");
    for (i = 0; i < ARRAY_SIZE(stCap.baSupportMosaicBlkSize); i++)
    {
        handle.OnPrintOut(handle, "%-20s | %12d | %12s | %12s\n", "", i, RGN_SUPPORT(stCap.baSupportMosaicBlkSize[i]),
                          RGN_SUPPORT(stCap.baSupportColorInvertBlkSize[i]));
    }
    RGN_BANNER(handle, "End dump region capability info");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    RGN_BANNER(handle, "Region private debug command help");
    RGN_HELP("bufcnt", "");
    RGN_HELP("getcap", "");
    RGN_HELP("dumprgn", "");
    RGN_HELP("dumpchport", "");
    RGN_HELP("dumpPalette", "");
    RGN_HELP("dumpOperateCnt", "");
    RGN_HELP("getmodcap", "[ModId]");
    RGN_HELP("forceUpdate", "[handle]");
    RGN_HELP("setcolorkeymask", "[colorkeymask]");
    RGN_HELP("dumpRgnBuf", "[handle] [path]");
    RGN_HELP("maskOperate", "[operate] [OnOff]");
    RGN_HELP("debugRgnWin", "[modId] [devId] [chnId] [PortId] [bInputPort] [mask] [enCnt] [cnt]");
    RGN_HELP("dumpFrontBuf", "[modId] [devId] [chnId] [PortId] [bInputPort] [path]");
    RGN_HELP("setRealtimeFlip", "[modId] [devId] [chnId] [PortId] [bInputPort] [OnOff]");
    RGN_HELP("dumpColorInvertMap", "[modId] [devId] [chnId] [PortId] [bInputPort] [path]");
    RGN_HELP("setMaxCanvasForPath", "[modId] [devId] [chnId] [PortId] [bInputPort] [limitNum]");
    RGN_HELP("setDispOnOff", "[modId] [devId] [chnId] [PortId] [bInputPort] [Idx] [OnOff]");
    RGN_HELP("setColorInvertMode", "[modId] [devId] [chnId] [PortId] [bInputPort] [StorageMode] [CalMode]");
    RGN_HELP("updateFrontBufInfo", "[modId] [devId] [chnId] [PortId] [bInputPort] [gwin] [show] [phyAddr] [bufFmt] [stride] [x] [y] [width] [height]");
    RGN_HELP("dumpFrontBufInfo", "[modId] [devId] [chnId] [PortId] [bInputPort]");
    RGN_HELP("setOverlayBlending", "[modId] [devId] [chnId] [PortId] [bInputPort] [OnOff]");
    RGN_HELP("setRgnOnOff", "[modId] [devId] [chnId] [PortId] [bInputPort] [type] [OnOff]");
    RGN_BANNER(handle, "Region private debug command help end");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_astRgnDbgFsCmds); i++)
    {
        if (g_astRgnDbgFsCmds[i].fpExecCmd && CamOsStrncmp((char *)argv[0], g_astRgnDbgFsCmds[i].pu8Cmd, CamOsStrlen(g_astRgnDbgFsCmds[i].pu8Cmd) + 1) == 0)
        {
            g_astRgnDbgFsCmds[i].fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
            return MI_SUCCESS;
        }
    }
    DBG_ERR(1666, "no parsed cmd\n");
    _MI_RGN_Debug_OnHelp(handle, u8DevId, argc, argv, pUsrData);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    _MI_RGN_Debug_GetCapability(handle, u8DevId, 1, (MI_U8 **)0, pUsrData);
    _MI_RGN_Debug_DumpRegionAttr(handle, u8DevId, 1, (MI_U8 **)0, pUsrData);
    _MI_RGN_Debug_DumpOperateCount(handle, u8DevId, 1, (MI_U8 **)0, pUsrData);
    _MI_RGN_Debug_DumpChannelPortInfo(handle, u8DevId, 1, (MI_U8 **)0, pUsrData);
    _MI_RGN_Debug_DumpBufUsedInfo(handle, u8DevId, 1, (MI_U8 **)0, pUsrData);
    return 0;
}

void MI_DEBUG_Rgn_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 s32Res;
    char *szFmt;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(1680, "fail to alloc mem\n");
        return;
    }
    CamOsMemset(pRegFunc, 0, 0x20);
    pRegFunc->OnDumpDevAttr = _MI_RGN_Debug_OnDumpDevAttr;
    pRegFunc->OnDumpChannelAttr = NULL;
    pRegFunc->OnDumpInputPortAttr = NULL;
    pRegFunc->OnDumpOutPortAttr = NULL;
    pRegFunc->OnExecCmd = _MI_RGN_Debug_OnExecCmd;
    pRegFunc->OnDbgHalInit = HAL_RGN_Debug_Init;
    pRegFunc->OnDbgHalDeInit = HAL_RGN_Debug_Deinit;
    s32Res = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_RGN, pRegFunc, (void ***)&gp_stRgnModRefDbgParam);
    CamOsMemRelease(pRegFunc);
    if (s32Res == 0)
    {
        szFmt = "mi RGN debug init success\n";
    }
    else
    {
        szFmt = "RGN debug ops register fail\n";
    }
    CamOsPrintf(szFmt);
}

void MI_DEBUG_Rgn_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_RGN);
    CamOsPrintf("mi RGN debug deinit success\n");
}

static MI_S32 _MI_RGN_Debug_GetCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_rgn_WindowManger_t *pstWin;

    if (argc != 1)
    {
        DBG_WRN(168, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
    if (pstWin->fpGetCapability)
    {
        pstWin->fpGetCapability(&g_stRgnCapablity);
    }
    RGN_BANNER(handle, "Start dump region capability info");
    handle.OnPrintOut(handle, "Module name : REGION\n");
    handle.OnPrintOut(handle, "\nLimitation :\n");
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "Region handle", 1024, 1023);
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "channel", g_stRgnCapablity.u8MaxChannelNum, g_stRgnCapablity.u8MaxChannelNum - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (each channel port)\n", "Osd attach", g_stRgnCapablity.u8AttachedOsdCnt);
    handle.OnPrintOut(handle, "\nOsd support :\n");
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Width", g_stRgnCapablity.u16OsdMinWidth, g_stRgnCapablity.u16OsdMaxWidth);
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Height", g_stRgnCapablity.u16OsdMinHeight, g_stRgnCapablity.u16OsdMaxHeight);
    handle.OnPrintOut(handle, "  %-7s : 0x%x \n", "Color key value", g_stRgnCapablity.u32ColorKeyValue);
    handle.OnPrintOut(handle, "\nMff support :\n");
    handle.OnPrintOut(handle, "Size :\n");
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Width", g_stRgnCapablity.u16MffMinWidth, g_stRgnCapablity.u16MffMaxWidth);
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Height", g_stRgnCapablity.u16MffMinHeight, g_stRgnCapablity.u16MffMaxHeight);
    handle.OnPrintOut(handle, "\nLine support :\n");
    handle.OnPrintOut(handle, "Size :\n");
    handle.OnPrintOut(handle, "  %-7s : %6d ~ %6d\n", "Pos", g_stRgnCapablity.s32LineMinPos, g_stRgnCapablity.s32LineMaxPos);
    handle.OnPrintOut(handle, "  %-7s : %6d ~ %6d\n", "Width", g_stRgnCapablity.u32LineMinWidth, g_stRgnCapablity.u32LineMaxWidth);
    handle.OnPrintOut(handle, "  %-7s : Support\n", "Overlap");
    RGN_BANNER(handle, "End dump region capability info");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_DumpBufUsedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    if (argc != 1)
    {
        DBG_WRN(662, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    RGN_BANNER(handle, "Start dump info of buffers in used");
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstBufCntSem);
    handle.OnPrintOut(handle, "Memory used:\n");
    handle.OnPrintOut(handle, "%-10s : %d bytes\n", "kmalloc", (*gp_stRgnModRefDbgParam)->pBufCntHead->u32BufferCntKmalloc);
    handle.OnPrintOut(handle, "%-10s : %d bytes\n", "mma malloc", (*gp_stRgnModRefDbgParam)->pBufCntHead->u32BufferCntMma);
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstBufCntSem);
    RGN_BANNER(handle, "End dump info of buffers in used");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_DumpRegionAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct CamOsListHead_t *pstPos, *pstBufPos;
    mi_rgn_HandleListData_t *pstHl;
    mi_rgn_BufListData_t *pstBld;
    mi_rgn_BufListHeadData_t *pstBufHead;

    if (argc != 1)
    {
        DBG_WRN(221, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    RGN_BANNER(handle, "Start dump region attr");
    handle.OnPrintOut(handle, "%8s%8s%8s%8s%8s%8s\n", "Handle", "Type", "User", "CvsCnt", "MaxCvs", "RefCnt");
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CAM_OS_LIST_FOR_EACH(pstPos, &(*gp_stRgnModRefDbgParam)->pRegionList->handleList)
    {
        pstHl = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            CamOsTsemDown(&pstHl->pstBufListHeadData->stBufListSem);
            pstBufHead = pstHl->pstBufListHeadData;
            handle.OnPrintOut(handle, "%8d%8s%8s%8d%8d%8d\n", pstHl->hHandle, "OSD", CAM_OS_LIST_EMPTY(&pstBufHead->stUserBufList) ? "N" : "Y",
                              pstBufHead->u16BufCnt, pstBufHead->u16MaxBufNum, pstBufHead->u16HwRefCnt);
            handle.OnPrintOut(handle, "\t%8s%8s%8s%8s%13s%13s%13s\n", "Width", "Height", "Stride", "Format", "PhyAddr", "VirAddr", "UsingCnt");
            CAM_OS_LIST_FOR_EACH(pstBufPos, &pstHl->pstBufListHeadData->stBufList)
            {
                pstBld = CAM_OS_CONTAINER_OF(pstBufPos, mi_rgn_BufListData_t, stBufList);
                handle.OnPrintOut(handle, "\t%8d%8d%8d%8d%13llx%13lx%13d\n", pstBld->stBufInfo.stSize.u32Width, pstBld->stBufInfo.stSize.u32Height,
                                  pstBld->stBufInfo.u32Stride, _MI_RGN_Debug_BufFmtToPixelFmt(pstBld->stBufInfo.eFmt), pstBld->stBufInfo.phyAddr,
                                  (unsigned long)pstBld->stBufInfo.virtAddr, pstBld->u16UsingCnt);
            }
            CamOsTsemUp(&pstHl->pstBufListHeadData->stBufListSem);
        }
        else if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_COVER)
        {
            handle.OnPrintOut(handle, "%8d%8s\n", pstHl->hHandle, "COVER");
        }
        else if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_FRAME)
        {
            handle.OnPrintOut(handle, "%8d%8s\n", pstHl->hHandle, "FRAME");
        }
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    RGN_BANNER(handle, "End dump region attr");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_DumpOperateCount(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct CamOsListHead_t *pstPos;
    mi_rgn_HandleListData_t *pstHl;
    mi_rgn_OperateRefCnt_t *pstCnt;
    MI_S64 s64UpdateCvsCostAvg, s64UpdateCvsFpsAvg;
    MI_S64 s64SetDispAttrCostAvg, s64SetDispAttrFpsAvg;

    if (argc != 1)
    {
        DBG_WRN(283, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    RGN_BANNER(handle, "Start dump Operate count info");
    handle.OnPrintOut(handle, "%8s%13s%13s%13s%13s%13s%13s%16s\n", "Handle", "Type", "AttachCnt", "DetachCnt", "SetAttrCnt", "SetBitMap", "GetCanvasCnt",
                      "UpdateCanvasCnt");
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CAM_OS_LIST_FOR_EACH(pstPos, &(*gp_stRgnModRefDbgParam)->pRegionList->handleList)
    {
        pstHl  = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        pstCnt = &pstHl->stOperateRefCnt;
        if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            handle.OnPrintOut(handle, "%8d%13s%13d%13d%13d%13d%13d%13d\n", pstHl->hHandle, "OSD", pstCnt->u32AttachCnt, pstCnt->u32DetachCnt, pstCnt->u32SetAttrCnt,
                              pstCnt->u32SitBitMap, pstCnt->u32GetCanvasCnt, pstCnt->u32UpdateCanvasCnt);
        }
        else if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_COVER || pstHl->stRegAttr.eType == E_MI_RGN_TYPE_FRAME)
        {
            handle.OnPrintOut(handle, "%8d%13s%13d%13d%13d\n", pstHl->hHandle, _MI_RGN_Debug_TypeName(pstHl->stRegAttr.eType), pstCnt->u32AttachCnt, pstCnt->u32DetachCnt, pstCnt->u32SetAttrCnt);
        }
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    RGN_BANNER(handle, "End dump Operate count info");
    RGN_BANNER(handle, "Start dump Operate time info");
    handle.OnPrintOut(handle, "%8s%13s%21s%23s%21s%21s\n", "Handle", "Type", "UpdateCvsCost(us)", "UpdateCvsInterval(ms)", "SetAttrCost(us)",
                      "SetAttrInterval(ms)");
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CAM_OS_LIST_FOR_EACH(pstPos, &(*gp_stRgnModRefDbgParam)->pRegionList->handleList)
    {
        pstHl = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        _MI_RGN_Debug_TimeCntAvg(&pstHl->stUpdateCvs, &s64UpdateCvsCostAvg, &s64UpdateCvsFpsAvg);
        _MI_RGN_Debug_TimeCntAvg(&pstHl->stSetDispAttr, &s64SetDispAttrCostAvg, &s64SetDispAttrFpsAvg);
        if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            handle.OnPrintOut(handle, "%8d%13s%21lld%23lld%21lld%21lld (avg)\n", pstHl->hHandle, "OSD", s64UpdateCvsCostAvg, s64UpdateCvsFpsAvg,
                              s64SetDispAttrCostAvg, s64SetDispAttrFpsAvg);
            handle.OnPrintOut(handle, "%8s%13s%21lld%23lld%21lld%21lld (max)\n", "", "", pstHl->stUpdateCvs.s64CostMax, pstHl->stUpdateCvs.s64FpsMax,
                              pstHl->stSetDispAttr.s64CostMax, pstHl->stSetDispAttr.s64FpsMax);
            handle.OnPrintOut(handle, "%8s%13s%21lld%23lld%21lld%21lld (min)\n", "", "", pstHl->stUpdateCvs.s64CostMin, pstHl->stUpdateCvs.s64FpsMin,
                              pstHl->stSetDispAttr.s64CostMin, pstHl->stSetDispAttr.s64FpsMin);
        }
        else if (pstHl->stRegAttr.eType == E_MI_RGN_TYPE_COVER || pstHl->stRegAttr.eType == E_MI_RGN_TYPE_FRAME)
        {
            handle.OnPrintOut(handle, "%8d%13s%21s%23s%21lld%21lld (avg)\n", pstHl->hHandle, _MI_RGN_Debug_TypeName(pstHl->stRegAttr.eType), "", "",
                              s64SetDispAttrCostAvg, s64SetDispAttrFpsAvg);
            handle.OnPrintOut(handle, "%8s%13s%21s%23s%21lld%21lld (max)\n", "", "", "", "", pstHl->stSetDispAttr.s64CostMax,
                              pstHl->stSetDispAttr.s64FpsMax);
            handle.OnPrintOut(handle, "%8s%13s%21s%23s%21lld%21lld (min)\n", "", "", "", "", pstHl->stSetDispAttr.s64CostMin,
                              pstHl->stSetDispAttr.s64FpsMin);
        }
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    RGN_BANNER(handle, "End dump Operate time info");
    return MI_SUCCESS;
}

static void _MI_RGN_Debug_ShowFrontBufferInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8FrontBufferCount, MI_RGN_Debug_DumpFrontBufferInfo_t *pstFrontBuffer)
{
    MI_RGN_Debug_DumpFrontBufferInfo_t *pstInfo;
    mi_rgn_BufInfo_t *pstBuf;
    MI_RGN_AlphaModePara_u *pstAlpha;
    MI_U32 u32Fmt;
    int i;

    RGN_BANNER(handle, "frontbuff Info");
    handle.OnPrintOut(handle, "%6s%6s%9s%9s%6s%8s%9s%9s%10s%10s%9s%8s%8s%11s%7s%7s\n", "Index", "bShow", "OffsetX", "OffsetY", "Width", "Height", "Stride", "Format", "PhyAddr", "AlphaMode", "AlphaVal", "BgAlpha", "FgAlpha", "paletteIdx", "BufCnt", "OsdCnt");
    for (i = 0; i < u8FrontBufferCount; i++)
    {
        pstInfo = &pstFrontBuffer[i];
        pstBuf = &pstInfo->stFrontBuf;
        pstAlpha = &pstInfo->stOsdAlphaAttr.stAlphaPara;
        u32Fmt = _MI_RGN_Debug_BufFmtToPixelFmt(pstBuf->eFmt);
        if (pstInfo->stOsdAlphaAttr.eAlphaMode == E_MI_RGN_PIXEL_ALPHA)
        {
            handle.OnPrintOut(handle, "%6d%6d%9d%9d%6d%8d%9d%9d%10llx%10s%9s%8d%8d%11d%7d%7d\n", i, pstInfo->bShow, pstInfo->stPoint.u32X, pstInfo->stPoint.u32Y, pstBuf->stSize.u32Width, pstBuf->stSize.u32Height, pstBuf->u32Stride, u32Fmt, pstBuf->phyAddr, "Pixel", "", pstAlpha->stArgb1555Alpha.u8BgAlpha, pstAlpha->stArgb1555Alpha.u8FgAlpha, pstInfo->u8PaletteIdx, pstInfo->u8MulListCnt, pstInfo->u8OsdCnt);
        }
        else if (pstInfo->stOsdAlphaAttr.eAlphaMode == E_MI_RGN_CONSTANT_ALPHA)
        {
            handle.OnPrintOut(handle, "%6d%6d%9d%9d%6d%8d%9d%9x%10llx%10s%9d%8s%8s%11d%7d%7d\n", i, pstInfo->bShow, pstInfo->stPoint.u32X, pstInfo->stPoint.u32Y, pstBuf->stSize.u32Width, pstBuf->stSize.u32Height, pstBuf->u32Stride, u32Fmt, pstBuf->phyAddr, "Constant", pstAlpha->u8ConstantAlpha, "", "", pstInfo->u8PaletteIdx, pstInfo->u8MulListCnt, pstInfo->u8OsdCnt);
        }
        else
        {
            MI_BUG_ON(415, 1);
        }
    }
}

static MI_S32 _MI_RGN_Debug_GetDumpListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Debug_DumpChnPortListHead_t **ppstDumpListHead)
{
    mi_rgn_DrvModTypeCapability_t stCapability;
    MI_RGN_Debug_DumpChnPortListHead_t *pstHead;
    MI_RGN_Debug_DumpFrontBufferInfo_t *pstBuf;
    mi_rgn_WindowManger_t *pstWin;
    struct CamOsListHead_t *pstPos;
    MI_U8 i;

    CAM_OS_LIST_FOR_EACH(pstPos, &g_DumpListHead)
    {
        pstHead = CAM_OS_CONTAINER_OF(pstPos, MI_RGN_Debug_DumpChnPortListHead_t, stListHead);
        if (pstHead->stChnPort.s32PortId == pstChnPort->s32PortId && pstHead->stChnPort.s32DevId == pstChnPort->s32DevId && pstHead->stChnPort.s32ChnId == pstChnPort->s32ChnId && pstHead->stChnPort.eModId == pstChnPort->eModId && pstHead->stChnPort.bInputPort == pstChnPort->bInputPort)
        {
            *ppstDumpListHead = pstHead;
            return MI_SUCCESS;
        }
    }
    pstHead = CamOsMemAlloc(sizeof(*pstHead));
    MI_BUG_ON(109, pstHead == NULL);
    CamOsMemset(pstHead, 0, sizeof(*pstHead));
    CamOsMemcpy(&pstHead->stChnPort, pstChnPort, sizeof(pstHead->stChnPort));
    CamOsMemset(&stCapability, 0, sizeof(stCapability));
    pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
    if (pstWin->fpGetModTypeCapability)
    {
        pstWin->fpGetModTypeCapability(&pstHead->stChnPort, &stCapability);
    }
    pstHead->u8FrontBufferCount = stCapability.u8OsdHwLayerCnt;
    if (stCapability.u8OsdHwLayerCnt != 0)
    {
        pstHead->pstFrontBuffer = CamOsMemAlloc(stCapability.u8OsdHwLayerCnt * sizeof(*pstHead->pstFrontBuffer));
        MI_BUG_ON(121, pstHead->pstFrontBuffer == NULL);
        for (i = 0; i < pstHead->u8FrontBufferCount; i++)
        {
            pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
            if (pstWin->fpGetFrontBuffer)
            {
                pstBuf = &pstHead->pstFrontBuffer[i];
                pstWin->fpGetFrontBuffer(i, &pstHead->stChnPort, &pstBuf->stFrontBuf, &pstBuf->stPoint, &pstBuf->bShow, &pstBuf->stOsdAlphaAttr, &pstBuf->u8PaletteIdx, &pstBuf->u8MulListCnt, &pstBuf->u8OsdCnt);
            }
        }
    }
    pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
    if (pstWin->fpGetChnPortInfo)
    {
        pstWin->fpGetChnPortInfo(&pstHead->stChnPort, &pstHead->stScreenWindow, &pstHead->bRealtimeFlip, &pstHead->u32EnqueueCnt, &pstHead->u32DequeueCnt, &pstHead->u32OsdRewind, &pstHead->u32MapRewind, pstHead->abMaskInfo);
    }
    pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
    if (pstWin->fpGetChnportTimeCnt)
    {
        pstWin->fpGetChnportTimeCnt(&pstHead->stChnPort, &pstHead->stEnqueue, &pstHead->stDequeue);
    }
    CAM_OS_INIT_LIST_HEAD(&pstHead->stDumpList);
    CAM_OS_LIST_ADD_TAIL(&pstHead->stListHead, &g_DumpListHead);
    *ppstDumpListHead = pstHead;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_DumpChannelPortInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_Debug_DumpChnPortListHead_t *pstHead = NULL;
    MI_RGN_Debug_DumpChnPort_t *pstDump;
    mi_rgn_HandleListData_t *pstHandle;
    mi_rgn_WindowHandler_t *pstWinHandler;
    struct CamOsListHead_t *pstPos;
    struct CamOsListHead_t *pstWinPos;
    struct CamOsListHead_t *pstNext;
    MI_RGN_ChnPortParam_t stParam;
    MI_RGN_ChnPort_t stChnPort;

    if (argc != 1)
    {
        DBG_WRN(440, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CAM_OS_LIST_FOR_EACH(pstPos, &(*gp_stRgnModRefDbgParam)->pRegionList->handleList)
    {
        pstHandle = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        CAM_OS_LIST_FOR_EACH(pstWinPos, &pstHandle->handleToWinHandler)
        {
            pstWinHandler = CAM_OS_CONTAINER_OF(pstWinPos, mi_rgn_WindowHandler_t, handleToWinHandler);
            (*gp_stRgnModRefDbgParam)->pRegionList->stWinManger.fpGetChPort(pstWinHandler->hWinHandler, &stChnPort);
            (*gp_stRgnModRefDbgParam)->pRegionList->stWinManger.fpGetAttr(pstWinHandler->hWinHandler, &stParam);
            pstDump = CamOsMemAlloc(sizeof(*pstDump));
            MI_BUG_ON(453, pstDump == NULL);
            pstDump->hHandle = pstHandle->hHandle;
            CamOsMemcpy(&pstDump->stRgnAttr, &pstHandle->stRegAttr, sizeof(pstDump->stRgnAttr));
            CamOsMemcpy(&pstDump->stChnPortPara, &stParam, sizeof(pstDump->stChnPortPara));
            _MI_RGN_Debug_GetDumpListHead(&stChnPort, &pstHead);
            CAM_OS_LIST_ADD_TAIL(&pstDump->stDumpList, &pstHead->stDumpList);
        }
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, &g_DumpListHead)
    {
        pstHead = CAM_OS_CONTAINER_OF(pstPos, MI_RGN_Debug_DumpChnPortListHead_t, stListHead);
        if (pstHead->stChnPort.bInputPort)
        {
            RGN_BANNER(handle, "Start dump Mod %d device %d Channel %d inport %d info", pstHead->stChnPort.eModId, pstHead->stChnPort.s32DevId, pstHead->stChnPort.s32ChnId, pstHead->stChnPort.s32PortId);
        }
        else
        {
            RGN_BANNER(handle, "Start dump Mod %d device %d Channel %d outport %d info", pstHead->stChnPort.eModId, pstHead->stChnPort.s32DevId, pstHead->stChnPort.s32ChnId, pstHead->stChnPort.s32PortId);
        }
        _MI_RGN_Debug_PrintChnPort(handle, pstHead);
        _MI_RGN_Debug_ShowFrontBufferInfo(handle, pstHead->u8FrontBufferCount, pstHead->pstFrontBuffer);
        CamOsMemRelease(pstHead->pstFrontBuffer);
        _MI_RGN_Debug_PrintRegions(handle, &pstHead->stDumpList);
        if (pstHead->stChnPort.bInputPort)
        {
            RGN_BANNER(handle, "End dump Mod %d device %d Channel %d inport %d info", pstHead->stChnPort.eModId, pstHead->stChnPort.s32DevId, pstHead->stChnPort.s32ChnId, pstHead->stChnPort.s32PortId);
        }
        else
        {
            RGN_BANNER(handle, "End dump Mod %d device %d Channel %d outport %d info", pstHead->stChnPort.eModId, pstHead->stChnPort.s32DevId, pstHead->stChnPort.s32ChnId, pstHead->stChnPort.s32PortId);
        }
        CAM_OS_LIST_DEL(&pstHead->stListHead);
        CamOsMemRelease(pstHead);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_DumpFrontBufferInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_Debug_DumpFrontBufferInfo_t *pstFrontBuffer;
    MI_RGN_Debug_DumpFrontBufferInfo_t *pstBuf;
    mi_rgn_DrvModTypeCapability_t stCapability;
    mi_rgn_WindowManger_t *pstWin;
    MI_RGN_ChnPort_t stChnPort;
    MI_U8 i;

    if (argc != 6)
    {
        DBG_WRN(1141, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    CamOsMemset(&stCapability, 0, sizeof(stCapability));
    _MI_RGN_Debug_ParseChnPort(argv, &stChnPort);
    pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
    if (pstWin->fpGetModTypeCapability)
    {
        pstWin->fpGetModTypeCapability(&stChnPort, &stCapability);
    }
    if (stCapability.u8OsdHwLayerCnt == 0)
    {
        DBG_WRN(1157, "This path unsupport gop\n");
        return MI_SUCCESS;
    }
    pstFrontBuffer = CamOsMemAlloc(stCapability.u8OsdHwLayerCnt * sizeof(*pstFrontBuffer));
    MI_BUG_ON(1161, pstFrontBuffer == NULL);
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    for (i = 0; i < stCapability.u8OsdHwLayerCnt; i++)
    {
        pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
        if (pstWin->fpGetFrontBuffer)
        {
            pstBuf = &pstFrontBuffer[i];
            pstWin->fpGetFrontBuffer(i, &stChnPort, &pstBuf->stFrontBuf, &pstBuf->stPoint, &pstBuf->bShow, &pstBuf->stOsdAlphaAttr, &pstBuf->u8PaletteIdx, &pstBuf->u8MulListCnt, &pstBuf->u8OsdCnt);
        }
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    _MI_RGN_Debug_ShowFrontBufferInfo(handle, stCapability.u8OsdHwLayerCnt, pstFrontBuffer);
    CamOsMemRelease(pstFrontBuffer);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_DumpFrontBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL bShow = TRUE;
    MI_U8 u8PaletteIdx;
    MI_U8 u8MulListCnt;
    MI_U8 u8OsdCnt;
    MI_U8 *pu8Name;
    MI_U8 *pu8Buf;
    MI_RGN_Point_t stPoint;
    MI_RGN_OsdAlphaAttr_t stAlpha;
    MI_RGN_ChnPort_t stChnPort;
    mi_rgn_BufInfo_t stBuf;
    mi_rgn_DrvModTypeCapability_t stCapability;
    mi_rgn_WindowManger_t *pstWin;
    MI_U8 i;

    if (argc != 7)
    {
        DBG_WRN(1359, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    pu8Name = CamOsMemAlloc(256);
    CamOsMemset(pu8Name, 0, 256);
    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    _MI_RGN_Debug_ParseChnPort(argv, &stChnPort);
    stPoint.u32X = 0;
    stPoint.u32Y = 0;
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CamOsMemset(&stCapability, 0, sizeof(stCapability));
    pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
    if (pstWin->fpGetModTypeCapability)
    {
        pstWin->fpGetModTypeCapability(&stChnPort, &stCapability);
    }
    for (i = 0; i < stCapability.u8OsdHwLayerCnt; i++)
    {
        CamOsMemset(&stBuf, 0, sizeof(stBuf));
        pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
        if (pstWin->fpGetFrontBuffer)
        {
            pstWin->fpGetFrontBuffer(i, &stChnPort, &stBuf, &stPoint, &bShow, &stAlpha, &u8PaletteIdx, &u8MulListCnt, &u8OsdCnt);
        }
        if (stBuf.phyAddr == 0 && stBuf.stSize.u32Height == 0 && stBuf.u32Stride == 0 && stBuf.stSize.u32Width == 0)
        {
            continue;
        }
        pu8Buf = g_mi_sys_internal_apis.mi_sys_Vmap(stBuf.phyAddr, stBuf.u32Stride * stBuf.stSize.u32Height, TRUE);
        if (!pu8Buf)
        {
            DBG_EXIT_ERR(1399, "Map error.\n");
            continue;
        }
        CamOsSprintf((char *)pu8Name, stChnPort.bInputPort ? "%s/Mod%d_Dev%d_Chn%d_InPort%d_frontBuf%d_fmt%d_%dX%d_stride%d" : "%s/Mod%d_Dev%d_Chn%d_OutPort%d_frontBuf%d_fmt%d_%dX%d_stride%d", argv[6], stChnPort.eModId, stChnPort.s32DevId, stChnPort.s32ChnId, stChnPort.s32PortId, i, _MI_RGN_Debug_BufFmtToPixelFmt(stBuf.eFmt), stBuf.stSize.u32Width, stBuf.stSize.u32Height, stBuf.u32Stride);
        MI_SYS_Proc_Debug_WriteFile(pu8Name, pu8Buf, stBuf.stSize.u32Height * stBuf.u32Stride, 0);
        g_mi_sys_internal_apis.mi_sys_UnVmap(pu8Buf);
        handle.OnPrintOut(handle, "dump Mod %d Dev %d chn %d port %d frontbuff info to %s\n", stChnPort.eModId, stChnPort.s32DevId, stChnPort.s32ChnId, stChnPort.s32PortId, pu8Name);
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CamOsMemRelease(pu8Name);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_DumpRgnBufToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_rgn_HandleListData_t *pstHandle = NULL;
    mi_rgn_BufListHeadData_t *pstBufHead;
    mi_rgn_BufInfo_t *pstBuf;
    MI_RGN_HANDLE hHandle;
    MI_U8 *pu8Name;
    MI_U8 *pu8Buf;

    hHandle = _MI_RGN_Debug_ParseU32(argv[1], 10);
    if (argc != 3)
    {
        DBG_WRN(823, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    pu8Name = CamOsMemAlloc(256);
    MI_BUG_ON(828, pu8Name == NULL);
    CamOsMemset(pu8Name, 0, 256);
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    _MI_RGN_Debug_GetHandleListData(hHandle, &pstHandle);
    if (!pstHandle || pstHandle->stRegAttr.eType != E_MI_RGN_TYPE_OSD)
    {
        goto out;
    }
    pstBufHead = pstHandle->pstBufListHeadData;
    CamOsTsemDown(&pstBufHead->stBufListSem);
    if (CAM_OS_LIST_EMPTY(&pstBufHead->stBufList))
    {
        DBG_EXIT_ERR(840, "Canvas List is empty.\n");
        goto out;
    }
    pstBuf = &CAM_OS_CONTAINER_OF(pstBufHead->stBufList.pPrev, mi_rgn_BufListData_t, stBufList)->stBufInfo;
    CamOsTsemUp(&pstBufHead->stBufListSem);
    pu8Buf = g_mi_sys_internal_apis.mi_sys_Vmap(pstBuf->phyAddr, pstBuf->stSize.u32Height * pstBuf->u32Stride, TRUE);
    if (!pu8Buf)
    {
        DBG_EXIT_ERR(851, "Map error.\n");
        goto out;
    }
    CamOsSprintf((char *)pu8Name, "%s/Rgn%lld_canvasInfo_fmt%d_%dX%d_stride%d", argv[2], (MI_U64)hHandle, _MI_RGN_Debug_BufFmtToPixelFmt(pstBuf->eFmt), pstBuf->stSize.u32Width, pstBuf->stSize.u32Height, pstBuf->u32Stride);
    MI_SYS_Proc_Debug_WriteFile(pu8Name, pu8Buf, pstBuf->u32Stride * pstBuf->stSize.u32Height, 0);
    g_mi_sys_internal_apis.mi_sys_UnVmap(pu8Buf);
    handle.OnPrintOut(handle, "dump rgn %lld canvas info to %s\n", (MI_U64)hHandle, pu8Name);

out:
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CamOsMemRelease(pu8Name);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_MaskOperate(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U16 u16Mask;

    if (argc != 3)
    {
        DBG_WRN(976, "The number of input parameters is %u!\n", argc);
        return MI_SUCCESS;
    }
    if (CamOsStrncmp((char *)argv[1], "attach", 7) && CamOsStrncmp((char *)argv[1], "detach", 7) && CamOsStrncmp((char *)argv[1], "bitmap", 7)
        && CamOsStrncmp((char *)argv[1], "setattr", 8) && CamOsStrncmp((char *)argv[1], "getcanvas", 10)
        && CamOsStrncmp((char *)argv[1], "updatecanvas", 13))
    {
        DBG_EXIT_ERR(983, "Param [%s] Illegal\n", argv[1]);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    u16Mask = _MI_RGN_Debug_OperateMask(argv[1][0]);
    if (CamOsStrncmp((char *)argv[2], "on", 3) == 0)
    {
        (*gp_stRgnModRefDbgParam)->pRegionList->u16OperateMask |= u16Mask;
    }
    else if (CamOsStrncmp((char *)argv[2], "off", 4) == 0)
    {
        (*gp_stRgnModRefDbgParam)->pRegionList->u16OperateMask &= ~u16Mask;
    }
    else
    {
        DBG_EXIT_ERR(1018, "Param [%s] Illegal\n", argv[2]);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_UpdataFrontBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_ChnPortParam_t stParam;
    MI_RGN_ChnPort_t stChnPort;
    mi_rgn_BufInfo_t stBuf;
    mi_rgn_WindowManger_t *pstWin;
    MI_U8 u8Idx;

    if (argc < 8)
    {
        DBG_WRN(1442, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    CamOsMemset(&stParam, 0, sizeof(stParam));
    CamOsMemset(&stBuf, 0, sizeof(stBuf));
    _MI_RGN_Debug_ParseChnPort(argv, &stChnPort);
    u8Idx = _MI_RGN_Debug_ParseU32(argv[6], 10);
    stParam.bShow = _MI_RGN_Debug_ParseU32(argv[7], 10);
    if (stParam.bShow)
    {
        if (argc != 15)
        {
            DBG_WRN(1460, "The number of input parameters is %u!\n", argc);
            return E_MI_ERR_FAILED;
        }
        stParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha = 0xff;
        stBuf.phyAddr = _MI_RGN_Debug_ParseU64(argv[8], 16);
        stBuf.eFmt = _MI_RGN_Debug_ParseU32(argv[9], 10);
        stBuf.u32Stride = _MI_RGN_Debug_ParseU32(argv[10], 10);
        stParam.stOsdChnPort.stPoint.u32X = _MI_RGN_Debug_ParseU32(argv[11], 10);
        stParam.stOsdChnPort.stPoint.u32Y = _MI_RGN_Debug_ParseU32(argv[12], 10);
        stBuf.stSize.u32Width = _MI_RGN_Debug_ParseU32(argv[13], 10);
        stBuf.stSize.u32Height = _MI_RGN_Debug_ParseU32(argv[14], 10);
        pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
        if (!pstWin->fpUpdateFbInfo)
        {
            DBG_EXIT_ERR(1477, "fpUpdateFbInfo null\n");
        }
        else if (pstWin->fpUpdateFbInfo(u8Idx, &stChnPort, &stParam, &stBuf) == MI_SUCCESS)
        {
            return MI_SUCCESS;
        }
        handle.OnPrintOut(handle, "Update front buffer failed.\n");
        return MI_SUCCESS;
    }
    pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
    if (!pstWin->fpClearFbInfo)
    {
        DBG_EXIT_ERR(1492, "fpClearFbInfo null\n");
    }
    else if (pstWin->fpClearFbInfo(u8Idx, &stChnPort) == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }
    handle.OnPrintOut(handle, "Clear front buffer failed.\n");
    return MI_SUCCESS;
}
