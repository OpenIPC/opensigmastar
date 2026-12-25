#include <linux/kernel.h>
#include <linux/math64.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../rgn/hal_common/mhal_rgn_datatype.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "hal_debug.h"

#define RGN_FILE_NAME_LEN 256
#define RGN_PALETTE_NUM   256
#define RGN_DEV_MAX       63
#define RGN_CHN_MAX       255
#define RGN_PORT_MAX      31
#define RGN_GWIN_MAX      31
#define RGN_WAIT_MS_MAX   10000
#define RGN_PATH_ARGS     5

#define RGN_BANNER(handle, fmt, ...) DBG_BANNER_WIDTH(handle, 139, '-', fmt, ##__VA_ARGS__)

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
    MI_U32 u32FrontBufferCount;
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

mi_rgn_ModRefOpsParam_t **gp_stRgnModRefDbgParam;

static const char *const g_apcRgnType[] = {
    [E_MI_RGN_TYPE_OSD]   = "OSD",
    [E_MI_RGN_TYPE_COVER] = "COVER",
    [E_MI_RGN_TYPE_FRAME] = "FRAME",
    [E_MI_RGN_TYPE_LINE]  = "LINE",
};

static mi_rgn_WindowManger_t *_MI_RGN_DEBUG_GetWin(void)
{
    return &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
}

static struct CamOsListHead_t *_MI_RGN_DEBUG_GetList(void)
{
    return &(*gp_stRgnModRefDbgParam)->pRegionList->handleList;
}

static void _MI_RGN_DEBUG_Lock(void)
{
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
}

static void _MI_RGN_DEBUG_Unlock(void)
{
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
}

static MI_BOOL _MI_RGN_DEBUG_IsInit(MI_SYS_DEBUG_HANDLE_t handle)
{
    if (!(*gp_stRgnModRefDbgParam)->pRegionList->bUsrInitFlag)
    {
        handle.OnPrintOut(handle, "RGN did not init\n");
        return FALSE;
    }
    return TRUE;
}

static mi_rgn_HandleListData_t *_MI_RGN_DEBUG_FindRegion(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Handle, MI_RGN_Type_e eType)
{
    mi_rgn_HandleListData_t *pstHandle;
    struct CamOsListHead_t *pstPos;

    CAM_OS_LIST_FOR_EACH(pstPos, _MI_RGN_DEBUG_GetList())
    {
        pstHandle = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        if (pstHandle->hHandle != u32Handle)
        {
            continue;
        }
        if (pstHandle->stRegAttr.eType == eType)
        {
            return pstHandle;
        }
        handle.OnPrintOut(handle, "Region %u is not of type %s.\n", u32Handle, g_apcRgnType[eType]);
        return NULL;
    }
    handle.OnPrintOut(handle, "Handle %u not found.\n", u32Handle);
    return NULL;
}

static MI_BOOL _MI_RGN_DEBUG_ParsePath(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 **argv, MI_RGN_ChnPort_t *pstChnPort)
{
    static const MI_U32 au32Max[RGN_PATH_ARGS] = {E_MI_MODULE_ID_MAX - 1, RGN_DEV_MAX, RGN_CHN_MAX, RGN_PORT_MAX, 1};
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];

    if (!_MI_RGN_DEBUG_IsInit(handle) || !MI_DEBUG_ParseNums(argv, ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return FALSE;
    }
    if (au32Val[0] != E_MI_MODULE_ID_SCL && au32Val[0] != E_MI_MODULE_ID_VENC && au32Val[0] != E_MI_MODULE_ID_LDC
        && au32Val[0] != E_MI_MODULE_ID_DISP)
    {
        handle.OnPrintOut(handle, "Module %u has no regions.\n", au32Val[0]);
        return FALSE;
    }
    CamOsMemset(pstChnPort, 0, sizeof(*pstChnPort));
    pstChnPort->eModId     = au32Val[0];
    pstChnPort->s32DevId   = au32Val[1];
    pstChnPort->s32ChnId   = au32Val[2];
    pstChnPort->s32PortId  = au32Val[3];
    pstChnPort->bInputPort = au32Val[4];
    return TRUE;
}

static MI_U32 _MI_RGN_DEBUG_GetPixelFmt(mi_rgn_BufFmt_e eFmt)
{
    static const MI_U8 au8Fmt[] = {0, 1, 7, 2, 3, 4, 5, 6};

    return eFmt < ARRAY_SIZE(au8Fmt) ? au8Fmt[eFmt] : 7;
}

static void _MI_RGN_DEBUG_GetAverageTime(const mi_rgn_TimeCntFifo_t *pstFifo, MI_S64 *ps64Cost, MI_S64 *ps64Interval)
{
    const mi_rgn_TimeCntData_t *pstCur;
    const mi_rgn_TimeCntData_t *pstNext;
    MI_S64 s64Cost = 0;
    MI_S64 s64Interval = 0;
    MI_U8 u8Idx;
    MI_U8 i;

    *ps64Cost = 0;
    *ps64Interval = 0;
    if (pstFifo->u64Cnt == 0 || pstFifo->u8Front == ARRAY_SIZE(pstFifo->astTimeCnt))
    {
        return;
    }
    for (i = 0;; i++)
    {
        u8Idx = pstFifo->u8Front + i;
        pstCur = &pstFifo->astTimeCnt[u8Idx % ARRAY_SIZE(pstFifo->astTimeCnt)];
        s64Cost += CamOsTimeDiff((CamOsTimespec_t *)&pstCur->stStart, (CamOsTimespec_t *)&pstCur->stEnd, CAM_OS_TIME_DIFF_US);
        if (u8Idx % ARRAY_SIZE(pstFifo->astTimeCnt) == pstFifo->u8Last)
        {
            break;
        }
        pstNext = &pstFifo->astTimeCnt[(u8Idx + 1) % ARRAY_SIZE(pstFifo->astTimeCnt)];
        s64Interval += CamOsTimeDiff((CamOsTimespec_t *)&pstCur->stEnd, (CamOsTimespec_t *)&pstNext->stStart, CAM_OS_TIME_DIFF_MS);
    }
    if (i != 0)
    {
        *ps64Cost = div64_s64(s64Cost, i + 1);
        *ps64Interval = div64_s64(s64Interval, i);
    }
}

static MI_S32 _MI_RGN_DEBUG_GetCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    mi_rgn_DrvCapability_t stCap;

    CamOsMemset(&stCap, 0, sizeof(stCap));
    if (pstWin->fpGetCapability)
    {
        pstWin->fpGetCapability(&stCap);
    }
    RGN_BANNER(handle, "Start dump region capability info");
    handle.OnPrintOut(handle, "Module name : REGION\n");
    handle.OnPrintOut(handle, "\nLimitation :\n");
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "Region handle", 1024, 1023);
    handle.OnPrintOut(handle, "%-13s : %4d (0 ~ %4d)\n", "channel", stCap.u8MaxChannelNum, stCap.u8MaxChannelNum - 1);
    handle.OnPrintOut(handle, "%-13s : %4d (each channel port)\n", "Osd attach", stCap.u8AttachedOsdCnt);
    handle.OnPrintOut(handle, "\nOsd support :\n");
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Width", stCap.u16OsdMinWidth, stCap.u16OsdMaxWidth);
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Height", stCap.u16OsdMinHeight, stCap.u16OsdMaxHeight);
    handle.OnPrintOut(handle, "  %-7s : 0x%x \n", "Color key value", stCap.u32ColorKeyValue);
    handle.OnPrintOut(handle, "\nMff support :\n");
    handle.OnPrintOut(handle, "Size :\n");
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Width", stCap.u16MffMinWidth, stCap.u16MffMaxWidth);
    handle.OnPrintOut(handle, "  %-7s : %d ~ %4d\n", "Height", stCap.u16MffMinHeight, stCap.u16MffMaxHeight);
    handle.OnPrintOut(handle, "\nLine support :\n");
    handle.OnPrintOut(handle, "Size :\n");
    handle.OnPrintOut(handle, "  %-7s : %6d ~ %6d\n", "Pos", stCap.s32LineMinPos, stCap.s32LineMaxPos);
    handle.OnPrintOut(handle, "  %-7s : %6d ~ %6d\n", "Width", stCap.u32LineMinWidth, stCap.u32LineMaxWidth);
    handle.OnPrintOut(handle, "  %-7s : Support\n", "Overlap");
    RGN_BANNER(handle, "End dump region capability info");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DEBUG_DumpBufUsedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    RGN_BANNER(handle, "Start dump info of buffers in used");
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstBufCntSem);
    handle.OnPrintOut(handle, "Memory used:\n");
    handle.OnPrintOut(handle, "%-10s : %d bytes\n", "kmalloc", (*gp_stRgnModRefDbgParam)->pBufCntHead->u32BufferCntKmalloc);
    handle.OnPrintOut(handle, "%-10s : %d bytes\n", "mma malloc", (*gp_stRgnModRefDbgParam)->pBufCntHead->u32BufferCntMma);
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstBufCntSem);
    RGN_BANNER(handle, "End dump info of buffers in used");
    return MI_SUCCESS;
}

static void _MI_RGN_DEBUG_DumpCanvasList(MI_SYS_DEBUG_HANDLE_t handle, mi_rgn_HandleListData_t *pstHandle)
{
    mi_rgn_BufListHeadData_t *pstBufHead = pstHandle->pstBufListHeadData;
    mi_rgn_BufListData_t *pstBuf;
    struct CamOsListHead_t *pstPos;

    CamOsTsemDown(&pstBufHead->stBufListSem);
    handle.OnPrintOut(handle, "%8d%8s%8s%8d%8d%8d%8s\n", pstHandle->hHandle, "OSD", CAM_OS_LIST_EMPTY(&pstBufHead->stUserBufList) ? "N" : "Y",
                      CamOsAtomicRead(&pstBufHead->stBufCnt), pstBufHead->u16MaxBufNum, pstBufHead->u16HwRefCnt,
                      pstBufHead->pstWaitEmpty ? "True" : "False");
    handle.OnPrintOut(handle, "\t%8s%8s%8s%8s%13s%13s%13s\n", "Width", "Height", "Stride", "Format", "PhyAddr", "VirAddr", "UsingCnt");
    CAM_OS_LIST_FOR_EACH(pstPos, &pstBufHead->stBufList)
    {
        pstBuf = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_BufListData_t, stBufList);
        handle.OnPrintOut(handle, "\t%8d%8d%8d%8d%13llx%13lx%13d\n", pstBuf->stBufInfo.stSize.u32Width, pstBuf->stBufInfo.stSize.u32Height,
                          pstBuf->stBufInfo.u32Stride, _MI_RGN_DEBUG_GetPixelFmt(pstBuf->stBufInfo.eFmt), pstBuf->stBufInfo.phyAddr,
                          pstBuf->stBufInfo.virtAddr, pstBuf->u16UsingCnt);
    }
    CamOsTsemUp(&pstBufHead->stBufListSem);
}

static MI_S32 _MI_RGN_DEBUG_DumpRegionAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct CamOsListHead_t *pstPos;
    mi_rgn_HandleListData_t *pstHandle;

    RGN_BANNER(handle, "Start dump region attr");
    handle.OnPrintOut(handle, "%8s%8s%8s%8s%8s%8s%8s\n", "Handle", "Type", "User", "CvsCnt", "MaxCvs", "RefCnt", "WaitFr");
    _MI_RGN_DEBUG_Lock();
    CAM_OS_LIST_FOR_EACH(pstPos, _MI_RGN_DEBUG_GetList())
    {
        pstHandle = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        if (pstHandle->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            _MI_RGN_DEBUG_DumpCanvasList(handle, pstHandle);
            continue;
        }
        handle.OnPrintOut(handle, "%8d%8s\n", pstHandle->hHandle, MI_DEBUG_NAME(g_apcRgnType, pstHandle->stRegAttr.eType));
    }
    _MI_RGN_DEBUG_Unlock();
    RGN_BANNER(handle, "End dump region attr");
    return MI_SUCCESS;
}

static void _MI_RGN_DEBUG_PrintOperateTime(MI_SYS_DEBUG_HANDLE_t handle, mi_rgn_HandleListData_t *pstHandle)
{
    mi_rgn_TimeCntFifo_t *pstCvs = &pstHandle->stUpdateCvs;
    mi_rgn_TimeCntFifo_t *pstAttr = &pstHandle->stSetDispAttr;
    MI_S64 s64CvsCost;
    MI_S64 s64CvsInterval;
    MI_S64 s64AttrCost;
    MI_S64 s64AttrInterval;

    _MI_RGN_DEBUG_GetAverageTime(pstCvs, &s64CvsCost, &s64CvsInterval);
    _MI_RGN_DEBUG_GetAverageTime(pstAttr, &s64AttrCost, &s64AttrInterval);
    switch (pstHandle->stRegAttr.eType)
    {
        case E_MI_RGN_TYPE_OSD:
            handle.OnPrintOut(handle, "%8d%13s%21lld%23lld%21lld%21lld (avg)\n", pstHandle->hHandle, "OSD", s64CvsCost, s64CvsInterval, s64AttrCost, s64AttrInterval);
            handle.OnPrintOut(handle, "%8s%13s%21lld%23lld%21lld%21lld (max)\n", "", "", pstCvs->s64CostMax, pstCvs->s64FpsMax, pstAttr->s64CostMax, pstAttr->s64FpsMax);
            handle.OnPrintOut(handle, "%8s%13s%21lld%23lld%21lld%21lld (min)\n", "", "", pstCvs->s64CostMin, pstCvs->s64FpsMin, pstAttr->s64CostMin, pstAttr->s64FpsMin);
            break;
        case E_MI_RGN_TYPE_COVER:
        case E_MI_RGN_TYPE_FRAME:
        case E_MI_RGN_TYPE_LINE:
            handle.OnPrintOut(handle, "%8d%13s%21s%23s%21lld%21lld (avg)\n", pstHandle->hHandle, g_apcRgnType[pstHandle->stRegAttr.eType], "", "", s64AttrCost, s64AttrInterval);
            handle.OnPrintOut(handle, "%8s%13s%21s%23s%21lld%21lld (max)\n", "", "", "", "", pstAttr->s64CostMax, pstAttr->s64FpsMax);
            handle.OnPrintOut(handle, "%8s%13s%21s%23s%21lld%21lld (min)\n", "", "", "", "", pstAttr->s64CostMin, pstAttr->s64FpsMin);
            break;
        default:
            return;
    }
    handle.OnPrintOut(handle, "%8s%13s%21lld%23lls%21lld%21lls (cnt)\n", "", "", pstCvs->u64Cnt, "", pstAttr->u64Cnt, "");
}

static MI_S32 _MI_RGN_DEBUG_DumpOperateCount(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct CamOsListHead_t *pstPos;
    mi_rgn_HandleListData_t *pstHandle;
    mi_rgn_OperateRefCnt_t *pstCnt;

    RGN_BANNER(handle, "Start dump Operate count info");
    handle.OnPrintOut(handle, "%8s%13s%13s%13s%13s%13s%13s%16s\n", "Handle", "Type", "AttachCnt", "DetachCnt", "SetAttrCnt", "SetBitMap", "GetCanvasCnt", "UpdateCanvasCnt");
    _MI_RGN_DEBUG_Lock();
    CAM_OS_LIST_FOR_EACH(pstPos, _MI_RGN_DEBUG_GetList())
    {
        pstHandle = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        pstCnt = &pstHandle->stOperateRefCnt;
        handle.OnPrintOut(handle, "%8d%13s%13d%13d%13d", pstHandle->hHandle, MI_DEBUG_NAME(g_apcRgnType, pstHandle->stRegAttr.eType),
                          pstCnt->u32AttachCnt, pstCnt->u32DetachCnt, pstCnt->u32SetAttrCnt);
        if (pstHandle->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            handle.OnPrintOut(handle, "%13d%13d%13d", pstCnt->u32SitBitMap, pstCnt->u32GetCanvasCnt, pstCnt->u32UpdateCanvasCnt);
        }
        handle.OnPrintOut(handle, "\n");
    }
    _MI_RGN_DEBUG_Unlock();
    RGN_BANNER(handle, "End dump Operate count info");
    RGN_BANNER(handle, "Start dump Operate time info");
    handle.OnPrintOut(handle, "%8s%13s%21s%23s%21s%21s\n", "Handle", "Type", "UpdateCvsCost(us)", "UpdateCvsInterval(ms)", "SetAttrCost(us)", "SetAttrInterval(ms)");
    _MI_RGN_DEBUG_Lock();
    CAM_OS_LIST_FOR_EACH(pstPos, _MI_RGN_DEBUG_GetList())
    {
        _MI_RGN_DEBUG_PrintOperateTime(handle, CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList));
    }
    _MI_RGN_DEBUG_Unlock();
    RGN_BANNER(handle, "End dump Operate time info");
    return MI_SUCCESS;
}

static void _MI_RGN_DEBUG_PrintAlpha(MI_SYS_DEBUG_HANDLE_t handle, const MI_RGN_OsdAlphaAttr_t *pstAttr, MI_U32 u32PaletteIdx)
{
    if (pstAttr->eAlphaMode == E_MI_RGN_CONSTANT_ALPHA)
    {
        handle.OnPrintOut(handle, "%10s%9d%8s%8s%11d", "Constant", pstAttr->stAlphaPara.u8ConstantAlpha, "", "", u32PaletteIdx);
        return;
    }
    handle.OnPrintOut(handle, "%10s%9s%8d%8d%11d", "Pixel", "", pstAttr->stAlphaPara.stArgb1555Alpha.u8BgAlpha,
                      pstAttr->stAlphaPara.stArgb1555Alpha.u8FgAlpha, u32PaletteIdx);
}

static void _MI_RGN_DEBUG_PrintFrontBuffers(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32Num, const MI_RGN_Debug_DumpFrontBufferInfo_t *pstInfo)
{
    const mi_rgn_BufInfo_t *pstBuf;
    MI_U32 i;

    RGN_BANNER(handle, "frontbuff Info");
    handle.OnPrintOut(handle, "%6s%6s%9s%9s%6s%8s%9s%9s%10s%10s%9s%8s%8s%11s%7s%7s\n", "Index", "bShow", "OffsetX", "OffsetY", "Width",
                      "Height", "Stride", "Format", "PhyAddr", "AlphaMode", "AlphaVal", "BgAlpha", "FgAlpha", "paletteIdx", "BufCnt",
                      "OsdCnt");
    for (i = 0; i < u32Num; i++, pstInfo++)
    {
        pstBuf = &pstInfo->stFrontBuf;
        handle.OnPrintOut(handle, "%6d%6d%9d%9d%6d%8d%9d%9d%10llx", i, pstInfo->bShow, pstInfo->stPoint.u32X, pstInfo->stPoint.u32Y,
                          pstBuf->stSize.u32Width, pstBuf->stSize.u32Height, pstBuf->u32Stride, _MI_RGN_DEBUG_GetPixelFmt(pstBuf->eFmt),
                          pstBuf->phyAddr);
        _MI_RGN_DEBUG_PrintAlpha(handle, &pstInfo->stOsdAlphaAttr, pstInfo->u8PaletteIdx);
        handle.OnPrintOut(handle, "%7d%7d\n", pstInfo->u8MulListCnt, pstInfo->u8OsdCnt);
    }
}

static MI_RGN_Debug_DumpFrontBufferInfo_t *_MI_RGN_DEBUG_GetFrontBuffers(MI_RGN_ChnPort_t *pstChnPort, MI_U32 *pu32Num)
{
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    mi_rgn_DrvModTypeCapability_t stCap;
    MI_RGN_Debug_DumpFrontBufferInfo_t *pstInfo;
    MI_U32 i;

    *pu32Num = 0;
    CamOsMemset(&stCap, 0, sizeof(stCap));
    if (pstWin->fpGetModTypeCapability)
    {
        pstWin->fpGetModTypeCapability(pstChnPort, &stCap);
    }
    if (!stCap.u8OsdHwLayerCnt || !pstWin->fpGetFrontBuffer)
    {
        return NULL;
    }
    pstInfo = CamOsMemCalloc(stCap.u8OsdHwLayerCnt, sizeof(*pstInfo));
    if (!pstInfo)
    {
        return NULL;
    }
    *pu32Num = stCap.u8OsdHwLayerCnt;
    for (i = 0; i < stCap.u8OsdHwLayerCnt; i++)
    {
        pstWin->fpGetFrontBuffer(i, pstChnPort, &pstInfo[i].stFrontBuf, &pstInfo[i].stPoint, &pstInfo[i].bShow, &pstInfo[i].stOsdAlphaAttr,
                                 &pstInfo[i].u8PaletteIdx, &pstInfo[i].u8MulListCnt, &pstInfo[i].u8OsdCnt);
    }
    return pstInfo;
}

static MI_BOOL _MI_RGN_DEBUG_IsSamePath(const MI_RGN_ChnPort_t *pstA, const MI_RGN_ChnPort_t *pstB)
{
    return pstA->eModId == pstB->eModId && pstA->s32DevId == pstB->s32DevId && pstA->s32ChnId == pstB->s32ChnId
           && pstA->s32PortId == pstB->s32PortId && pstA->bInputPort == pstB->bInputPort;
}

static MI_RGN_Debug_DumpChnPortListHead_t *_MI_RGN_DEBUG_GetPath(struct CamOsListHead_t *pstPaths, MI_RGN_ChnPort_t *pstChnPort)
{
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    MI_RGN_Debug_DumpChnPortListHead_t *pstPath;
    struct CamOsListHead_t *pstPos;

    CAM_OS_LIST_FOR_EACH(pstPos, pstPaths)
    {
        pstPath = CAM_OS_CONTAINER_OF(pstPos, MI_RGN_Debug_DumpChnPortListHead_t, stListHead);
        if (_MI_RGN_DEBUG_IsSamePath(&pstPath->stChnPort, pstChnPort))
        {
            return pstPath;
        }
    }
    pstPath = CamOsMemCalloc(1, sizeof(*pstPath));
    if (!pstPath)
    {
        return NULL;
    }
    pstPath->stChnPort      = *pstChnPort;
    pstPath->pstFrontBuffer = _MI_RGN_DEBUG_GetFrontBuffers(&pstPath->stChnPort, &pstPath->u32FrontBufferCount);
    if (pstWin->fpGetChnPortInfo)
    {
        pstWin->fpGetChnPortInfo(&pstPath->stChnPort, &pstPath->stScreenWindow, &pstPath->bRealtimeFlip, &pstPath->u32EnqueueCnt,
                                 &pstPath->u32DequeueCnt, &pstPath->u32OsdRewind, &pstPath->u32MapRewind, pstPath->abMaskInfo);
    }
    if (pstWin->fpGetChnportTimeCnt)
    {
        pstWin->fpGetChnportTimeCnt(&pstPath->stChnPort, &pstPath->stEnqueue, &pstPath->stDequeue);
    }
    CAM_OS_INIT_LIST_HEAD(&pstPath->stDumpList);
    CAM_OS_LIST_ADD_TAIL(&pstPath->stListHead, pstPaths);
    return pstPath;
}

static void _MI_RGN_DEBUG_PrintOsd(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPort_t *pstDump)
{
    MI_RGN_OsdInitParam_t *pstInit   = &pstDump->stRgnAttr.stOsdInitParam;
    MI_RGN_ChnPortParam_t *pstParam  = &pstDump->stChnPortPara;
    MI_RGN_OsdChnPortParam_t *pstOsd = &pstParam->stOsdChnPort;

    handle.OnPrintOut(handle, "%6d%7s%6d%6d%9s%6d%6d%6d%7d%9s%8s%10s%7d", pstDump->hHandle, "OSD", pstParam->bShow, pstParam->u32Layer, "",
                      pstOsd->stPoint.u32X, pstOsd->stPoint.u32Y, pstInit->stSize.u32Width, pstInit->stSize.u32Height, "", "", "",
                      pstInit->ePixelFmt);
    _MI_RGN_DEBUG_PrintAlpha(handle, &pstOsd->stOsdAlphaAttr, pstOsd->u8PaletteIdx);
    handle.OnPrintOut(handle, "\n");
}

static void _MI_RGN_DEBUG_PrintCover(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPort_t *pstDump)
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
    for (i = 1; i < pstCover->stPoly.u8VertexNum && i < ARRAY_SIZE(pstCover->stPoly.astCoord); i++)
    {
        handle.OnPrintOut(handle, "%6s%7s%6s%6s%9s%6d%6d\n", "", "", "", "", "", pstCover->stPoly.astCoord[i].u32X, pstCover->stPoly.astCoord[i].u32Y);
    }
}

static void _MI_RGN_DEBUG_PrintRegions(MI_SYS_DEBUG_HANDLE_t handle, struct CamOsListHead_t *pstList)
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
                _MI_RGN_DEBUG_PrintOsd(handle, pstDump);
                break;
            case E_MI_RGN_TYPE_COVER:
                _MI_RGN_DEBUG_PrintCover(handle, pstDump);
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
    handle.OnPrintOut(handle, "%6s%7s%6s%6s%6s%6s%6s%6s%7s%9s%8s%10s\n", "Handle", "Type", "bShow", "Layer", "FromX", "FromY", "ToX", "ToY", "Width", "Color", "Hollow", "thickness");
    CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, pstList)
    {
        pstDump = CAM_OS_CONTAINER_OF(pstPos, MI_RGN_Debug_DumpChnPort_t, stDumpList);
        pstParam = &pstDump->stChnPortPara;
        if (pstDump->stRgnAttr.eType == E_MI_RGN_TYPE_LINE)
        {
            handle.OnPrintOut(handle, "%6d%7s%6d%6d%6d%6d%6d%6d%7d%9x%8s%10d\n", pstDump->hHandle, "LINE", pstParam->bShow, pstParam->u32Layer, pstParam->stLineChnPort.stPointFrom.u32X, pstParam->stLineChnPort.stPointFrom.u32Y, pstParam->stLineChnPort.stPointTo.u32X, pstParam->stLineChnPort.stPointTo.u32Y, pstParam->stLineChnPort.u32LineWidth, pstParam->stLineChnPort.u32Color, pstParam->stLineChnPort.bHollow ? "hollow" : "solid", pstParam->stLineChnPort.u8BorderThickness);
        }
        CAM_OS_LIST_DEL(pstPos);
        CamOsMemRelease(pstDump);
    }
}

static void _MI_RGN_DEBUG_PrintChnPort(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPortListHead_t *pstHead)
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
    handle.OnPrintOut(handle, "%17s%17s%17s%17s\n", pstHead->abMaskInfo[0] ? "Off" : "On", pstHead->abMaskInfo[1] ? "Off" : "On", pstHead->abMaskInfo[2] ? "Off" : "On", pstHead->abMaskInfo[3] ? "Off" : "On");
    RGN_BANNER(handle, "ChnPort Time Info");
    _MI_RGN_DEBUG_GetAverageTime(pstEnq, &s64EnqCost, &s64EnqInterval);
    _MI_RGN_DEBUG_GetAverageTime(pstDeq, &s64DeqCost, &s64DeqInterval);
    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "EnqueueCost(us)", "EnqueueInterval(ms)", "DequeueCost(us)", "DequeueInterval(ms)");
    handle.OnPrintOut(handle, "%20lld%20lld%20lld%20lld (avg)\n", s64EnqCost, s64EnqInterval, s64DeqCost, s64DeqInterval);
    handle.OnPrintOut(handle, "%20lld%20lld%20lld%20lld (max)\n", pstEnq->s64CostMax, pstEnq->s64FpsMax, pstDeq->s64CostMax, pstDeq->s64FpsMax);
    handle.OnPrintOut(handle, "%20lld%20lld%20lld%20lld (min)\n", pstEnq->s64CostMin, pstEnq->s64FpsMin, pstDeq->s64CostMin, pstDeq->s64FpsMin);
    handle.OnPrintOut(handle, "%20lld%20lls%20lld%20lls (cnt)\n", pstEnq->u64Cnt, "", pstDeq->u64Cnt, "");
    RGN_BANNER(handle, "ColorInvert Info");
    handle.OnPrintOut(handle, "%12s%12s%12s%12s%12s%12s%13s%13s%12s%12s\n", "Enable", "WorkMode", "BlkSzHori", "BlkSzVert", "ThreshHigh", "ThreshLow", "ReadPhyAddr", "WritePhyAddr", "StorageMode", "CalMode");
    handle.OnPrintOut(handle, "%12d%12d%12d%12d%12d%12d%13llx%13llx%12d%12d\n", pstInvert->stColorInvertAttr.bEnable, pstInvert->stColorInvertAttr.eWorkMode, pstInvert->stColorInvertAttr.eBlkSizeHori, pstInvert->stColorInvertAttr.eBlkSizeVert, pstInvert->stColorInvertAttr.u8ThresholdHigh, pstInvert->stColorInvertAttr.u8ThresholdLow, pstInvert->stReadBuf.phyAddr, pstInvert->stWriteBuf.phyAddr, pstInvert->u8StorageMode, pstInvert->u8CalMode);
}

static void _MI_RGN_DEBUG_CollectPaths(struct CamOsListHead_t *pstPaths)
{
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    MI_RGN_Debug_DumpChnPortListHead_t *pstPath;
    MI_RGN_Debug_DumpChnPort_t *pstDump;
    mi_rgn_WindowHandler_t *pstWinHandler;
    mi_rgn_HandleListData_t *pstHandle;
    struct CamOsListHead_t *pstPos;
    struct CamOsListHead_t *pstWinPos;
    MI_RGN_ChnPort_t stChnPort;

    CAM_OS_LIST_FOR_EACH(pstPos, _MI_RGN_DEBUG_GetList())
    {
        pstHandle = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        CAM_OS_LIST_FOR_EACH(pstWinPos, &pstHandle->handleToWinHandler)
        {
            pstWinHandler = CAM_OS_CONTAINER_OF(pstWinPos, mi_rgn_WindowHandler_t, handleToWinHandler);
            pstWin->fpGetChPort(pstWinHandler->hWinHandler, &stChnPort);
            pstPath = _MI_RGN_DEBUG_GetPath(pstPaths, &stChnPort);
            pstDump = CamOsMemCalloc(1, sizeof(*pstDump));
            if (!pstPath || !pstDump)
            {
                CamOsPrintf("[MI DEBUG] no memory for the region list\n");
                CamOsMemRelease(pstDump);
                return;
            }
            pstDump->hHandle = pstHandle->hHandle;
            CamOsMemcpy(&pstDump->stRgnAttr, &pstHandle->stRegAttr, sizeof(pstDump->stRgnAttr));
            pstWin->fpGetAttr(pstWinHandler->hWinHandler, &pstDump->stChnPortPara);
            CAM_OS_LIST_ADD_TAIL(&pstDump->stDumpList, &pstPath->stDumpList);
        }
    }
}

static MI_S32 _MI_RGN_DEBUG_DumpChannelPortInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_Debug_DumpChnPortListHead_t *pstPath;
    MI_RGN_ChnPort_t *pstChnPort;
    struct CamOsListHead_t stPaths;
    struct CamOsListHead_t *pstPos;
    struct CamOsListHead_t *pstNext;
    const char *szPort;

    CAM_OS_INIT_LIST_HEAD(&stPaths);
    _MI_RGN_DEBUG_Lock();
    _MI_RGN_DEBUG_CollectPaths(&stPaths);
    _MI_RGN_DEBUG_Unlock();
    CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, &stPaths)
    {
        pstPath    = CAM_OS_CONTAINER_OF(pstPos, MI_RGN_Debug_DumpChnPortListHead_t, stListHead);
        pstChnPort = &pstPath->stChnPort;
        szPort     = pstChnPort->bInputPort ? "inport" : "outport";
        RGN_BANNER(handle, "Start dump Mod %d device %d Channel %d %s %d info", pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId,
                   szPort, pstChnPort->s32PortId);
        _MI_RGN_DEBUG_PrintChnPort(handle, pstPath);
        _MI_RGN_DEBUG_PrintFrontBuffers(handle, pstPath->u32FrontBufferCount, pstPath->pstFrontBuffer);
        CamOsMemRelease(pstPath->pstFrontBuffer);
        _MI_RGN_DEBUG_PrintRegions(handle, &pstPath->stDumpList);
        RGN_BANNER(handle, "End dump Mod %d device %d Channel %d %s %d info", pstChnPort->eModId, pstChnPort->s32DevId, pstChnPort->s32ChnId,
                   szPort, pstChnPort->s32PortId);
        CAM_OS_LIST_DEL(&pstPath->stListHead);
        CamOsMemRelease(pstPath);
    }
    return MI_SUCCESS;
}

static const char *_MI_RGN_DEBUG_Support(MI_BOOL bSupport)
{
    return bSupport ? "Support" : "Unsupport";
}

static MI_S32 _MI_RGN_DEBUG_CmdGetModCap(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const char *const apcFmt[] = {"argb1555", "argb4444", "i2", "i4", "i8", "rgb565", "argb8888"};
    mi_rgn_WindowManger_t *pstWin     = _MI_RGN_DEBUG_GetWin();
    mi_rgn_DrvModTypeCapability_t stCap;
    MI_RGN_ChnPort_t stChnPort;
    MI_U32 i;

    if (!_MI_RGN_DEBUG_ParsePath(handle, &argv[1], &stChnPort))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMemset(&stCap, 0, sizeof(stCap));
    if (pstWin->fpGetModTypeCapability)
    {
        pstWin->fpGetModTypeCapability(&stChnPort, &stCap);
    }
    RGN_BANNER(handle, "Start dump region capability info");
    handle.OnPrintOut(handle, "  %-18s : %-11s\n", "Osd", _MI_RGN_DEBUG_Support(stCap.bSupportOsd));
    handle.OnPrintOut(handle, "  %-18s : %-11s\n", "CI", _MI_RGN_DEBUG_Support(stCap.bSupportColorInvert));
    handle.OnPrintOut(handle, "  %-18s :\n", "Mff");
    handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Mff type", "rect", "poly");
    handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Cover color mode", _MI_RGN_DEBUG_Support(stCap.bSupportCover),
                      _MI_RGN_DEBUG_Support(stCap.bSupportCoverPoly));
    handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Cover mosaic mode", _MI_RGN_DEBUG_Support(stCap.bSupportMosaic),
                      _MI_RGN_DEBUG_Support(stCap.bSupportMosaicPoly));
    handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Frame", _MI_RGN_DEBUG_Support(stCap.bSupportFrame), "Unsupport");
    handle.OnPrintOut(handle, "  %-18s : %d frontbuffs\n", "osd", stCap.u8OsdHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %d windows\n", "cover color mode", stCap.u8CoverHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %d windows\n", "cover mosaic mode", stCap.u8MosaicHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %d windows\n", "frame", stCap.u8FrameHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %d windows\n", "hollow line", stCap.u8HollowLineHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %d windows\n", "solid line", stCap.u8SolidLineHwLayerCnt);
    handle.OnPrintOut(handle, "  %-18s : %-11s\n", "Osd X pos overlap", _MI_RGN_DEBUG_Support(stCap.bSupportXPosOverlap));
    handle.OnPrintOut(handle, "  %-18s : %-11s\n", "Osd overlap", _MI_RGN_DEBUG_Support(stCap.bSupportOverlap));
    for (i = 0; i < ARRAY_SIZE(apcFmt); i++)
    {
        handle.OnPrintOut(handle, "%-20s : fmt%10s %-11s\n", "Osd supported format", apcFmt[i],
                          _MI_RGN_DEBUG_Support(stCap.baSupportOsdFmt[i]));
    }
    handle.OnPrintOut(handle, "%-20s | %12s | %12s | %12s\n", "Supported block size", "block size", "mosaic", "color invert");
    for (i = 0; i < ARRAY_SIZE(stCap.baSupportColorInvertBlkSize); i++)
    {
        handle.OnPrintOut(handle, "%-20s | %12d | %12s | %12s\n", "", i, _MI_RGN_DEBUG_Support(stCap.baSupportMosaicBlkSize[i]),
                          _MI_RGN_DEBUG_Support(stCap.baSupportColorInvertBlkSize[i]));
    }
    RGN_BANNER(handle, "End dump region capability info");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DEBUG_CmdDumpFrontBufInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_Debug_DumpFrontBufferInfo_t *pstInfo;
    MI_RGN_ChnPort_t stChnPort;
    MI_U32 u32Num;

    if (!_MI_RGN_DEBUG_ParsePath(handle, &argv[1], &stChnPort))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    _MI_RGN_DEBUG_Lock();
    pstInfo = _MI_RGN_DEBUG_GetFrontBuffers(&stChnPort, &u32Num);
    _MI_RGN_DEBUG_Unlock();
    if (!pstInfo)
    {
        handle.OnPrintOut(handle, "This path has no front buffers\n");
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    _MI_RGN_DEBUG_PrintFrontBuffers(handle, u32Num, pstInfo);
    CamOsMemRelease(pstInfo);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DEBUG_WriteBuf(MI_SYS_DEBUG_HANDLE_t handle, const char *szPath, const char *szWhat, const mi_rgn_BufInfo_t *pstBuf)
{
    MI_U32 u32Size = pstBuf->u32Stride * pstBuf->stSize.u32Height;
    char *szName;
    MI_S32 s32Ret;
    void *pBuf;

    if (!pstBuf->phyAddr || !u32Size)
    {
        return MI_SUCCESS;
    }
    szName = CamOsMemAlloc(RGN_FILE_NAME_LEN);
    if (!szName)
    {
        return MI_ERR_RGN_NOMEM;
    }
    if (CamOsSnprintf(szName, RGN_FILE_NAME_LEN, "%s/%s_fmt%d_%dX%d_stride%d", szPath, szWhat, _MI_RGN_DEBUG_GetPixelFmt(pstBuf->eFmt),
                      pstBuf->stSize.u32Width, pstBuf->stSize.u32Height, pstBuf->u32Stride)
        >= RGN_FILE_NAME_LEN)
    {
        CamOsMemRelease(szName);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    pBuf = g_mi_sys_internal_apis.mi_sys_Vmap(pstBuf->phyAddr, u32Size, TRUE);
    if (!pBuf)
    {
        CamOsMemRelease(szName);
        return MI_ERR_RGN_NOMEM;
    }
    s32Ret = MI_SYS_Proc_Debug_WriteFile((MI_U8 *)szName, pBuf, u32Size, 0);
    g_mi_sys_internal_apis.mi_sys_UnVmap(pBuf);
    handle.OnPrintOut(handle, "dump %s to %s%s\n", szWhat, szName, s32Ret ? " failed" : "");
    CamOsMemRelease(szName);
    return s32Ret;
}

static MI_S32 _MI_RGN_DEBUG_CmdDumpFrontBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_RGN_Debug_DumpFrontBufferInfo_t *pstInfo;
    MI_RGN_ChnPort_t stChnPort;
    char szWhat[64];
    MI_U32 u32Num;
    MI_U32 i;

    if (!_MI_RGN_DEBUG_ParsePath(handle, &argv[1], &stChnPort))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    _MI_RGN_DEBUG_Lock();
    pstInfo = _MI_RGN_DEBUG_GetFrontBuffers(&stChnPort, &u32Num);
    for (i = 0; i < u32Num; i++)
    {
        CamOsSnprintf(szWhat, sizeof(szWhat), "Mod%d_Dev%d_Chn%d_%s%d_frontBuf%d", stChnPort.eModId, stChnPort.s32DevId, stChnPort.s32ChnId,
                      stChnPort.bInputPort ? "InPort" : "OutPort", stChnPort.s32PortId, i);
        _MI_RGN_DEBUG_WriteBuf(handle, (char *)argv[6], szWhat, &pstInfo[i].stFrontBuf);
    }
    _MI_RGN_DEBUG_Unlock();
    CamOsMemRelease(pstInfo);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DEBUG_CmdDumpRgnBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_rgn_BufListHeadData_t *pstBufHead;
    mi_rgn_HandleListData_t *pstHandle;
    mi_rgn_BufListData_t *pstBuf;
    char szWhat[32];
    MI_U32 u32Handle;

    if (!MI_DEBUG_ParseNum((char *)argv[1], MI_RGN_MAX_HANDLE - 1, &u32Handle))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsSnprintf(szWhat, sizeof(szWhat), "Rgn%d_canvasInfo", u32Handle);
    _MI_RGN_DEBUG_Lock();
    pstHandle = _MI_RGN_DEBUG_FindRegion(handle, u32Handle, E_MI_RGN_TYPE_OSD);
    if (pstHandle)
    {
        pstBufHead = pstHandle->pstBufListHeadData;
        CamOsTsemDown(&pstBufHead->stBufListSem);
        if (CAM_OS_LIST_EMPTY(&pstBufHead->stBufList))
        {
            handle.OnPrintOut(handle, "Canvas List is empty.\n");
        }
        else
        {
            pstBuf = CAM_OS_CONTAINER_OF(pstBufHead->stBufList.pPrev, mi_rgn_BufListData_t, stBufList);
            _MI_RGN_DEBUG_WriteBuf(handle, (char *)argv[2], szWhat, &pstBuf->stBufInfo);
        }
        CamOsTsemUp(&pstBufHead->stBufListSem);
    }
    _MI_RGN_DEBUG_Unlock();
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DEBUG_CmdDumpPalette(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    MI_RGN_PaletteTable_t *pstTable;
    MI_RGN_PaletteElement_t *pstElem;
    MI_U32 i;

    pstTable = CamOsMemCalloc(1, sizeof(*pstTable));
    if (!pstTable)
    {
        return MI_ERR_RGN_NOMEM;
    }
    if (pstWin->fpGetPalette)
    {
        pstWin->fpGetPalette(pstTable);
    }
    RGN_BANNER(handle, "Start dump palette");
    handle.OnPrintOut(handle, "%8s%8s%8s%8s%8s\n", "Index", "Alpha", "Red", "Green", "Blue");
    for (i = 0; i < RGN_PALETTE_NUM; i++)
    {
        pstElem = &pstTable->astElement[i];
        handle.OnPrintOut(handle, "%8d%8x%8x%8x%8x\n", i, pstElem->u8Alpha, pstElem->u8Red, pstElem->u8Green, pstElem->u8Blue);
    }
    RGN_BANNER(handle, "End dump palette");
    CamOsMemRelease(pstTable);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DEBUG_CmdSetDispOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {RGN_GWIN_MAX, 1};
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_RGN_ChnPort_t stChnPort;

    if (!_MI_RGN_DEBUG_ParsePath(handle, &argv[1], &stChnPort)
        || !MI_DEBUG_ParseNums(&argv[1 + RGN_PATH_ARGS], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (!pstWin->fpDisplayOnOff)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    return pstWin->fpDisplayOnOff(&stChnPort, au32Val[0], !au32Val[1]);
}

static MI_S32 _MI_RGN_DEBUG_CmdForceUpdate(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    mi_rgn_HandleListData_t *pstHandle;
    struct CamOsListHead_t *pstPos;
    MI_U32 u32Handle;

    if (!_MI_RGN_DEBUG_IsInit(handle) || !MI_DEBUG_ParseNum((char *)argv[1], MI_RGN_MAX_HANDLE - 1, &u32Handle))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (!pstWin->fpHoldFrontBuffer || !pstWin->fpBlitOsdFrontBuffer)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    _MI_RGN_DEBUG_Lock();
    pstHandle = _MI_RGN_DEBUG_FindRegion(handle, u32Handle, E_MI_RGN_TYPE_OSD);
    if (pstHandle)
    {
        CAM_OS_LIST_FOR_EACH(pstPos, &pstHandle->handleToWinHandler)
        {
            pstWin->fpHoldFrontBuffer(CAM_OS_CONTAINER_OF(pstPos, mi_rgn_WindowHandler_t, handleToWinHandler)->hWinHandler);
        }
        CAM_OS_LIST_FOR_EACH(pstPos, &pstHandle->handleToWinHandler)
        {
            pstWin->fpBlitOsdFrontBuffer(CAM_OS_CONTAINER_OF(pstPos, mi_rgn_WindowHandler_t, handleToWinHandler)->hWinHandler);
        }
    }
    _MI_RGN_DEBUG_Unlock();
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DEBUG_CmdSetColorKeyMask(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32Mask;

    if (!_MI_RGN_DEBUG_GetWin()->fpBufferSetColorKeyMask)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (!MI_DEBUG_ParseHex((char *)argv[1], U32_MAX, &u32Mask))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    _MI_RGN_DEBUG_GetWin()->fpBufferSetColorKeyMask(u32Mask);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DEBUG_CmdDebugRgnWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1, U32_MAX};
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_RGN_ChnPort_t stChnPort;
    MI_U32 u32Mask;

    if (!_MI_RGN_DEBUG_ParsePath(handle, &argv[1], &stChnPort) || !MI_DEBUG_ParseHex((char *)argv[6], U32_MAX, &u32Mask)
        || !MI_DEBUG_ParseNums(&argv[7], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (!pstWin->fpDebugRgnWin)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    return pstWin->fpDebugRgnWin(&stChnPort, u32Mask, au32Val[0], au32Val[1]);
}

static MI_S32 _MI_RGN_DEBUG_CmdSetRealtimeFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1};
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_RGN_ChnPort_t stChnPort;

    if (!_MI_RGN_DEBUG_ParsePath(handle, &argv[1], &stChnPort)
        || !MI_DEBUG_ParseNums(&argv[1 + RGN_PATH_ARGS], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (!pstWin->fpSetRealtimeFilp)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    return pstWin->fpSetRealtimeFilp(&stChnPort, au32Val[0]);
}

static MI_S32 _MI_RGN_DEBUG_CmdSetMaxCanvas(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {U16_MAX};
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_RGN_ChnPort_t stChnPort;

    if (!_MI_RGN_DEBUG_ParsePath(handle, &argv[1], &stChnPort)
        || !MI_DEBUG_ParseNums(&argv[1 + RGN_PATH_ARGS], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (!pstWin->fpSetMaxCanvasNum)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    return pstWin->fpSetMaxCanvasNum(&stChnPort, au32Val[0]);
}

static MI_S32 _MI_RGN_DEBUG_CmdMaskOperate(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const struct
    {
        const char *szName;
        MI_U16 u16Mask;
    } astOps[] = {
        {"attach", E_MI_RGN_OPS_MASK_ATTACH},       {"detach", E_MI_RGN_OPS_MASK_DETACH},
        {"bitmap", E_MI_RGN_OPS_MASK_SETBITMAP},    {"setattr", E_MI_RGN_OPS_MASK_SETATTR},
        {"getcanvas", E_MI_RGN_OPS_MASK_GETCANVAS}, {"updatecanvas", E_MI_RGN_OPS_MASK_UPDATECANVAS},
    };
    MI_U16 *pu16Mask = &(*gp_stRgnModRefDbgParam)->pRegionList->u16OperateMask;
    MI_BOOL bOn      = !strcmp((char *)argv[2], "on");
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(astOps) && strcmp((char *)argv[1], astOps[i].szName); i++)
    {
    }
    if (i == ARRAY_SIZE(astOps) || (!bOn && strcmp((char *)argv[2], "off")))
    {
        handle.OnPrintOut(handle, "Param [%s] [%s] Illegal\n", argv[1], argv[2]);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    *pu16Mask = bOn ? *pu16Mask | astOps[i].u16Mask : *pu16Mask & ~astOps[i].u16Mask;
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_DEBUG_CmdUpdateFrontBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32IdMax[]  = {RGN_GWIN_MAX, 1};
    static const MI_U32 au32BufMax[] = {E_MI_RGN_BUF_FMT_MAX - 1, U16_MAX, U16_MAX, U16_MAX, U16_MAX, U16_MAX};
    mi_rgn_WindowManger_t *pstWin    = _MI_RGN_DEBUG_GetWin();
    MI_U32 au32Id[ARRAY_SIZE(au32IdMax)];
    MI_U32 au32Buf[ARRAY_SIZE(au32BufMax)];
    MI_RGN_ChnPortParam_t stParam;
    MI_RGN_ChnPort_t stChnPort;
    mi_rgn_BufInfo_t stBuf;
    MI_U32 u32Phy;

    if (!pstWin->fpUpdateFbInfo || !pstWin->fpClearFbInfo)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (!_MI_RGN_DEBUG_ParsePath(handle, &argv[1], &stChnPort) || !MI_DEBUG_ParseNums(&argv[6], ARRAY_SIZE(au32IdMax), au32IdMax, au32Id))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (!au32Id[1])
    {
        return pstWin->fpClearFbInfo(au32Id[0], &stChnPort);
    }
    if (argc < 15 || !MI_DEBUG_ParseHex((char *)argv[8], U32_MAX, &u32Phy)
        || !MI_DEBUG_ParseNums(&argv[9], ARRAY_SIZE(au32BufMax), au32BufMax, au32Buf))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    CamOsMemset(&stParam, 0, sizeof(stParam));
    CamOsMemset(&stBuf, 0, sizeof(stBuf));
    stParam.bShow                                                            = TRUE;
    stParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha = 0xff;
    stBuf.phyAddr                                                            = u32Phy;
    stBuf.eFmt                                                               = au32Buf[0];
    stBuf.u32Stride                                                          = au32Buf[1];
    stParam.stOsdChnPort.stPoint.u32X                                        = au32Buf[2];
    stParam.stOsdChnPort.stPoint.u32Y                                        = au32Buf[3];
    stBuf.stSize.u32Width                                                    = au32Buf[4];
    stBuf.stSize.u32Height                                                   = au32Buf[5];
    return pstWin->fpUpdateFbInfo(au32Id[0], &stChnPort, &stParam, &stBuf);
}

static MI_S32 _MI_RGN_DEBUG_CmdSetBlending(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1};
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_RGN_ChnPort_t stChnPort;

    if (!_MI_RGN_DEBUG_ParsePath(handle, &argv[1], &stChnPort)
        || !MI_DEBUG_ParseNums(&argv[1 + RGN_PATH_ARGS], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (!pstWin->fpSetOverlayBlending)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    handle.OnPrintOut(handle, "Path [%d-%d-%d-%d] %s osd blending\n", stChnPort.eModId, stChnPort.s32DevId, stChnPort.s32ChnId,
                      stChnPort.s32PortId, au32Val[0] ? "support" : "unsupport");
    return pstWin->fpSetOverlayBlending(&stChnPort, au32Val[0]);
}

static MI_S32 _MI_RGN_DEBUG_CmdSetRgnOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {E_MI_RGN_TYPE_MAX - 1, 1};
    mi_rgn_WindowManger_t *pstWin = _MI_RGN_DEBUG_GetWin();
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_RGN_ChnPort_t stChnPort;

    if (!_MI_RGN_DEBUG_ParsePath(handle, &argv[1], &stChnPort)
        || !MI_DEBUG_ParseNums(&argv[1 + RGN_PATH_ARGS], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (!pstWin->fpMaskChnPortRgn)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    handle.OnPrintOut(handle, "Path [%d-%d-%d-%d-%d] %s set to %s\n", stChnPort.eModId, stChnPort.s32DevId, stChnPort.s32ChnId,
                      stChnPort.s32PortId, stChnPort.bInputPort, g_apcRgnType[au32Val[0]], au32Val[1] ? "show" : "hide");
    return pstWin->fpMaskChnPortRgn(&stChnPort, au32Val[0], !au32Val[1]);
}

static MI_S32 _MI_RGN_DEBUG_CmdWaitBufFree(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {MI_RGN_MAX_HANDLE - 1, 1, RGN_WAIT_MS_MAX};
    mi_rgn_BufListHeadData_t *pstBufHead;
    mi_rgn_HandleListData_t *pstHandle;
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_S32 s32Ret = MI_ERR_RGN_INVALID_HANDLE;

    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    _MI_RGN_DEBUG_Lock();
    pstHandle = _MI_RGN_DEBUG_FindRegion(handle, au32Val[0], E_MI_RGN_TYPE_OSD);
    if (pstHandle)
    {
        pstBufHead = pstHandle->pstBufListHeadData;
        s32Ret     = pstBufHead->stBufListOps.fpSetWaitEmpty(pstBufHead, au32Val[1], au32Val[2]);
    }
    _MI_RGN_DEBUG_Unlock();
    handle.OnPrintOut(handle, "%s set handle:%d wait buffer free %s, timeout:%d ms\n", s32Ret ? "Failed to" : "Success", au32Val[0],
                      au32Val[1] ? "Open" : "Close", au32Val[2]);
    return s32Ret;
}

static MI_S32 _MI_RGN_DEBUG_CmdSetRecorder(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    static const MI_U32 au32Max[] = {1, 1, U16_MAX, U16_MAX};
    MI_S32 (*pfnSetRecorder)(MI_BOOL, MI_BOOL, MI_U32, MI_U32);
    MI_U32 au32Val[ARRAY_SIZE(au32Max)];
    MI_S32 s32Ret;

    pfnSetRecorder = _MI_RGN_DEBUG_GetWin()->fpSetRecorderInfo;
    if (!pfnSetRecorder)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    if (!MI_DEBUG_ParseNums(&argv[1], ARRAY_SIZE(au32Max), au32Max, au32Val))
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    _MI_RGN_DEBUG_Lock();
    s32Ret = pfnSetRecorder(au32Val[0], au32Val[1], au32Val[2], au32Val[3]);
    _MI_RGN_DEBUG_Unlock();
    handle.OnPrintOut(handle, "set rgn record :%s%s\n", au32Val[0] ? "open" : "close", s32Ret ? " failed" : "");
    return s32Ret;
}

static MI_S32 _MI_RGN_DEBUG_CmdDumpRecorder(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 (*pfnGetRecorder)(MI_U8 **, MI_U32 *) = _MI_RGN_DEBUG_GetWin()->fpGetRecorderInfo;
    MI_U8 *pu8Recorder                           = NULL;
    MI_U32 u32Size                               = 0;
    MI_S32 s32Ret                                = MI_ERR_RGN_BUF_EMPTY;
    char *szName;

    if (!pfnGetRecorder)
    {
        return MI_ERR_RGN_NOT_SUPPORT;
    }
    szName = CamOsMemAlloc(RGN_FILE_NAME_LEN);
    if (!szName)
    {
        return MI_ERR_RGN_NOMEM;
    }
    _MI_RGN_DEBUG_Lock();
    if (pfnGetRecorder(&pu8Recorder, &u32Size) != MI_SUCCESS || !pu8Recorder || !u32Size)
    {
        handle.OnPrintOut(handle, "No recorder\n");
    }
    else if (CamOsSnprintf(szName, RGN_FILE_NAME_LEN, "%s/RgnRecorder_%d", argv[1], u32Size) < RGN_FILE_NAME_LEN)
    {
        s32Ret = MI_SYS_Proc_Debug_WriteFile((MI_U8 *)szName, pu8Recorder, u32Size, 0);
        handle.OnPrintOut(handle, "dump rgn record to %s%s\n", szName, s32Ret ? " failed" : "");
    }
    _MI_RGN_DEBUG_Unlock();
    CamOsMemRelease(szName);
    return s32Ret;
}

#define RGN_PATH_USAGE "[modId] [devId] [chnId] [PortId] [bInputPort]"

static const MI_DEBUG_Cmd_t g_astRgnCmd[] = {
    {"getcap", "", 0, _MI_RGN_DEBUG_GetCapability},
    {"dumprgn", "", 0, _MI_RGN_DEBUG_DumpRegionAttr},
    {"dumpOperateCnt", "", 0, _MI_RGN_DEBUG_DumpOperateCount},
    {"dumpFrontBufInfo", RGN_PATH_USAGE, 5, _MI_RGN_DEBUG_CmdDumpFrontBufInfo},
    {"dumpchport", "", 0, _MI_RGN_DEBUG_DumpChannelPortInfo},
    {"bufcnt", "", 0, _MI_RGN_DEBUG_DumpBufUsedInfo},
    {"getmodcap", RGN_PATH_USAGE, 5, _MI_RGN_DEBUG_CmdGetModCap},
    {"dumpRgnBuf", "[handle] [path]", 2, _MI_RGN_DEBUG_CmdDumpRgnBuf},
    {"dumpFrontBuf", RGN_PATH_USAGE " [path]", 6, _MI_RGN_DEBUG_CmdDumpFrontBuf},
    {"dumpPalette", "", 0, _MI_RGN_DEBUG_CmdDumpPalette},
    {"setDispOnOff", RGN_PATH_USAGE " [Idx] [OnOff]", 7, _MI_RGN_DEBUG_CmdSetDispOnOff},
    {"forceUpdate", "[handle]", 1, _MI_RGN_DEBUG_CmdForceUpdate},
    {"setcolorkeymask", "[colorkeymask]", 1, _MI_RGN_DEBUG_CmdSetColorKeyMask},
    {"debugRgnWin", RGN_PATH_USAGE " [mask] [enCnt] [cnt]", 8, _MI_RGN_DEBUG_CmdDebugRgnWin},
    {"setRealtimeFlip", RGN_PATH_USAGE " [OnOff]", 6, _MI_RGN_DEBUG_CmdSetRealtimeFlip},
    {"setMaxCanvasForPath", RGN_PATH_USAGE " [limitNum]", 6, _MI_RGN_DEBUG_CmdSetMaxCanvas},
    {"maskOperate", "[attach/detach/bitmap/setattr/getcanvas/updatecanvas] [on/off]", 2, _MI_RGN_DEBUG_CmdMaskOperate},
    {"updateFrontBufInfo", RGN_PATH_USAGE " [gwin] [show] [phyAddr] [bufFmt] [stride] [x] [y] [width] [height]", 7,
     _MI_RGN_DEBUG_CmdUpdateFrontBuf},
    {"setOverlayBlending", RGN_PATH_USAGE " [OnOff]", 6, _MI_RGN_DEBUG_CmdSetBlending},
    {"setRgnOnOff", RGN_PATH_USAGE " [type] [OnOff]", 7, _MI_RGN_DEBUG_CmdSetRgnOnOff},
    {"waitBufFree", "[handle] [OnOff] [timeout ms]", 3, _MI_RGN_DEBUG_CmdWaitBufFree},
    {"setRecorder", "[open] [start] [depth] [paraLen]", 4, _MI_RGN_DEBUG_CmdSetRecorder},
    {"dumpRecorder", "[path]", 1, _MI_RGN_DEBUG_CmdDumpRecorder},
};

static MI_S32 _MI_RGN_DEBUG_ExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_DEBUG_RunCmd(g_astRgnCmd, ARRAY_SIZE(g_astRgnCmd), handle, u8DevId, argc, argv, pUsrData);
}

static MI_S32 _MI_RGN_DEBUG_DumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    _MI_RGN_DEBUG_GetCapability(handle, u8DevId, 0, NULL, pUsrData);
    _MI_RGN_DEBUG_DumpRegionAttr(handle, u8DevId, 0, NULL, pUsrData);
    _MI_RGN_DEBUG_DumpOperateCount(handle, u8DevId, 0, NULL, pUsrData);
    _MI_RGN_DEBUG_DumpChannelPortInfo(handle, u8DevId, 0, NULL, pUsrData);
    _MI_RGN_DEBUG_DumpBufUsedInfo(handle, u8DevId, 0, NULL, pUsrData);
    return MI_SUCCESS;
}

static const mi_sys_ModuleDevProcfsOps_t g_stRgnOps = {
    .OnDumpDevAttr  = _MI_RGN_DEBUG_DumpDevAttr,
    .OnExecCmd      = _MI_RGN_DEBUG_ExecCmd,
    .OnDbgHalInit   = HAL_RGN_Debug_Init,
    .OnDbgHalDeInit = HAL_RGN_Debug_Deinit,
};

void MI_DEBUG_Rgn_Init(void)
{
    MI_DEBUG_RegisterModule(E_MI_MODULE_ID_RGN, "rgn", &g_stRgnOps, (void ***)&gp_stRgnModRefDbgParam);
}

void MI_DEBUG_Rgn_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_RGN);
}
