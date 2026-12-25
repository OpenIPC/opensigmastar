#include <linux/kernel.h>
#include <linux/math64.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_debug.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_rgn_datatype.h"
#include "../rgn/hal_common/mhal_rgn_datatype.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "hal_debug.h"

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

static MI_S32 _MI_RGN_Debug_SetWaitBufRelease(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_SetRecorder(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpRecorderToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_GetDumpListHead(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_Debug_DumpChnPortListHead_t **ppstDumpListHead);
static MI_S32 _MI_RGN_Debug_GetCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpRegionAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpOperateCount(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static void _MI_RGN_Debug_ShowFrontBufferInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8FrontBufferCount, MI_RGN_Debug_DumpFrontBufferInfo_t *pstFrontBuffer);
static MI_S32 _MI_RGN_Debug_DumpChannelPortInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_DumpBufUsedInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_RGN_Debug_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
static MI_S32 _MI_RGN_Debug_GetHandleListData(MI_RGN_HANDLE hHandle, mi_rgn_HandleListData_t **ppHandleListData);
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
static MI_S32 _MI_RGN_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
void MI_DEBUG_Rgn_Init(void);
void MI_DEBUG_Rgn_DeInit(void);
static MI_U32 _MI_RGN_Debug_BufFmtToPixelFmt(mi_rgn_BufFmt_e eFmt);
static void _MI_RGN_Debug_GetAverageTime(const mi_rgn_TimeCntFifo_t *pstFifo, MI_S64 *ps64Cost, MI_S64 *ps64Interval);
static void _MI_RGN_Debug_PrintOperateTime(MI_SYS_DEBUG_HANDLE_t handle, mi_rgn_HandleListData_t *pstHandle);
static void _MI_RGN_Debug_PrintOsd(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPort_t *pstDump);
static void _MI_RGN_Debug_PrintCover(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPort_t *pstDump);
static void _MI_RGN_Debug_PrintRegions(MI_SYS_DEBUG_HANDLE_t handle, struct CamOsListHead_t *pstList);
static void _MI_RGN_Debug_PrintChnPort(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPortListHead_t *pstHead);
static void _MI_RGN_Debug_ParseChnPort(MI_U8 **argv, MI_RGN_ChnPort_t *pstChnPort);

#define RGN_BANNER(handle, fmt, ...) DBG_BANNER_WIDTH(handle, 139, '-', fmt, ##__VA_ARGS__)

static struct CamOsListHead_t g_DumpListHead = {&g_DumpListHead, &g_DumpListHead};

mi_rgn_ModRefOpsParam_t **gp_stRgnModRefDbgParam;

mi_rgn_DrvCapability_t g_stRgnCapablity;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astRgnDbgFsCmds[] = {
    {"getcap", _MI_RGN_Debug_GetCapability},
    {"dumprgn", _MI_RGN_Debug_DumpRegionAttr},
    {"dumpOperateCnt", _MI_RGN_Debug_DumpOperateCount},
    {"dumpFrontBufInfo", _MI_RGN_Debug_DumpFrontBufferInfo},
    {"dumpchport", _MI_RGN_Debug_DumpChannelPortInfo},
    {"bufcnt", _MI_RGN_Debug_DumpBufUsedInfo},
    {"getmodcap", _MI_RGN_Debug_GetModTypeCapability},
    {"dumpRgnBuf", _MI_RGN_Debug_DumpRgnBufToFile},
    {"dumpFrontBuf", _MI_RGN_Debug_DumpFrontBufToFile},
    {"dumpPalette", _MI_RGN_Debug_DumpPalette},
    {"setDispOnOff", _MI_RGN_Debug_SetDispOnOff},
    {"forceUpdate", _MI_RGN_Debug_ForceUpdate},
    {"setcolorkeymask", _MI_RGN_Debug_SetColorKeyMask},
    {"debugRgnWin", _MI_RGN_Debug_DebugRgnWin},
    {"setRealtimeFlip", _MI_RGN_Debug_SetRealtimeFlip},
    {"setMaxCanvasForPath", _MI_RGN_Debug_SetMaxCanvasForPath},
    {"maskOperate", _MI_RGN_Debug_MaskOperate},
    {"updateFrontBufInfo", _MI_RGN_Debug_UpdataFrontBuffer},
    {"setOverlayBlending", _MI_RGN_Debug_SetOverlayBlending},
    {"setRgnOnOff", _MI_RGN_Debug_SetRgnOnOffByType},
    {"waitBufFree", _MI_RGN_Debug_SetWaitBufRelease},
    {"setRecorder", _MI_RGN_Debug_SetRecorder},
    {"dumpRecorder", _MI_RGN_Debug_DumpRecorderToFile},
    {"help", _MI_RGN_Debug_OnHelp},
};


static MI_S32 _MI_RGN_Debug_GetHandleListData(MI_RGN_HANDLE hHandle, mi_rgn_HandleListData_t **ppHandleListData)
{
    mi_rgn_HandleListData_t *pVal;

    *ppHandleListData = (mi_rgn_HandleListData_t *)0;
    pVal = (mi_rgn_HandleListData_t *)(((mi_rgn_HandleListData_t *)(*gp_stRgnModRefDbgParam)->pRegionList)->handleList).pNext;
    while (true)
    {
        if ((mi_rgn_HandleListData_t *)(*gp_stRgnModRefDbgParam)->pRegionList == pVal)
        {
            return 0;
        }
        if (pVal->hHandle == hHandle)
            break;
        pVal = (mi_rgn_HandleListData_t *)(pVal->handleList).pNext;
    }
    *ppHandleListData = pVal;
    return 0;
}




static MI_S32 _MI_RGN_Debug_SetRgnOnOffByType(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    MI_RGN_Type_e stRGNTypee;
    u8 *pu8Val;
    MI_S32 stS32;
    char *pcVal;
    char *pcVal2;
    MI_RGN_ChnPort_t stRGNChnPort;

    pcVal2 = (char *)0;
    if (argc == 8)
    {
        CamOsMemset(&stRGNChnPort, 0, 0x14);
        stRGNChnPort.eModId = CamOsStrtoul((char *)argv[1], &pcVal2, 10);
        stRGNChnPort.s32DevId = CamOsStrtoul((char *)argv[2], &pcVal2, 10);
        stRGNChnPort.s32ChnId = CamOsStrtoul((char *)argv[3], &pcVal2, 10);
        stRGNChnPort.s32PortId = CamOsStrtoul((char *)argv[4], &pcVal2, 10);
        u32Val = CamOsStrtoul((char *)argv[5], &pcVal2, 10);
        stRGNChnPort.bInputPort = u32Val != 0;
        stRGNTypee = CamOsStrtoul((char *)argv[6], &pcVal2, 10);
        u32Val = CamOsStrtoul((char *)argv[7], &pcVal2, 10);
        stS32 = (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpMaskChnPortRgn)(&stRGNChnPort, stRGNTypee, u32Val == 0);
        if (stS32 == 0)
        {
            if (stRGNTypee == E_MI_RGN_TYPE_OSD)
            {
                pcVal = "OSD";
            }
            else if (stRGNTypee == E_MI_RGN_TYPE_COVER)
            {
                pcVal = "COVER";
            }
            else if (stRGNTypee == E_MI_RGN_TYPE_FRAME)
            {
                pcVal = "FRAME";
            }
            else
            {
                pcVal = "LINE";
            }
            pu8Val = "hide";
            if (u32Val != 0)
            {
                pu8Val = "show";
            }
            handle.OnPrintOut(handle, "Path [%d-%d-%d-%d-%d] %s set to %s\n", stRGNChnPort.eModId, stRGNChnPort.s32DevId, stRGNChnPort.s32ChnId, stRGNChnPort.s32PortId, (u32)stRGNChnPort.bInputPort, pcVal, pu8Val);
            stS32 = 0;
        }
        else
        {
            stS32 = 0;
        }
    }
    else
    {
        stS32 = 0x1f;
        DBG_WRN(1579, "The number of input parameters is %u!\n", (u32)argc);
    }
    return stS32;
}

static MI_S32 _MI_RGN_Debug_SetOverlayBlending(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    MI_S32 stS32;
    char *pcVal;
    MI_S32 stS322;
    char *pcVal2;
    MI_RGN_ChnPort_t stRGNChnPort;

    stS322 = 0;
    pcVal2 = (char *)0;
    if (argc == 6)
    {
        CamOsMemset(&stRGNChnPort, 0, 0x14);
        stRGNChnPort.eModId = CamOsStrtoul((char *)argv[1], &pcVal2, 10);
        stRGNChnPort.s32DevId = CamOsStrtoul((char *)argv[2], &pcVal2, 10);
        stRGNChnPort.s32ChnId = CamOsStrtoul((char *)argv[3], &pcVal2, 10);
        stRGNChnPort.s32PortId = CamOsStrtoul((char *)argv[4], &pcVal2, 10);
        u32Val = CamOsStrtoul((char *)argv[5], &pcVal2, 10);
        if (((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpSetOverlayBlending == (void *)0)
        {
            DBG_EXIT_ERR(1555, "fpSetOverlayBlending null\n");
            stS322 = 0;
        }
        else
        {
            stS32 = (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpSetOverlayBlending)(&stRGNChnPort, u32Val != 0);
            if (stS32 == 0)
            {
                if (u32Val == 0)
                {
                    pcVal = "unsupport";
                }
                else
                {
                    pcVal = "support";
                }
                handle.OnPrintOut(handle, "Path [%d-%d-%d-%d] %s osd blending\n", stRGNChnPort.eModId, stRGNChnPort.s32DevId, stRGNChnPort.s32ChnId, stRGNChnPort.s32PortId, pcVal);
                stS322 = 0;
            }
        }
    }
    else
    {
        stS322 = 0x1f;
        DBG_WRN(1539, "The number of input parameters is %u!\n", (u32)argc);
    }
    return stS322;
}

static MI_S32 _MI_RGN_Debug_SetMaxCanvasForPath(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    MI_S32 stS32;
    char *pcVal;
    MI_RGN_ChnPort_t stRGNChnPort;

    stS32 = 0;
    pcVal = (char *)0;
    if (argc == 7)
    {
        CamOsMemset(&stRGNChnPort, 0, 0x14);
        stRGNChnPort.eModId = CamOsStrtoul((char *)argv[1], &pcVal, 10);
        stRGNChnPort.s32DevId = CamOsStrtoul((char *)argv[2], &pcVal, 10);
        stRGNChnPort.s32ChnId = CamOsStrtoul((char *)argv[3], &pcVal, 10);
        stRGNChnPort.s32PortId = CamOsStrtoul((char *)argv[4], &pcVal, 10);
        u32Val = CamOsStrtoul((char *)argv[5], &pcVal, 10);
        stRGNChnPort.bInputPort = u32Val != 0;
        u32Val = CamOsStrtoul((char *)argv[6], &pcVal, 10);
        if (((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpSetMaxCanvasNum == (void *)0)
        {
            stS32 = 0;
        }
        else
        {
            (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpSetMaxCanvasNum)(&stRGNChnPort, (MI_U16)u32Val);
        }
    }
    else
    {
        DBG_WRN(1214, "The number of input parameters is %u!\n", (u32)argc);
        stS32 = 0x1f;
    }
    return stS32;
}

static MI_S32 _MI_RGN_Debug_SetRealtimeFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    MI_S32 stS32;
    char *pcVal;
    MI_RGN_ChnPort_t stRGNChnPort;

    stS32 = 0;
    pcVal = (char *)0;
    if (argc == 7)
    {
        CamOsMemset(&stRGNChnPort, 0, 0x14);
        stRGNChnPort.eModId = CamOsStrtoul((char *)argv[1], &pcVal, 10);
        stRGNChnPort.s32DevId = CamOsStrtoul((char *)argv[2], &pcVal, 10);
        stRGNChnPort.s32ChnId = CamOsStrtoul((char *)argv[3], &pcVal, 10);
        stRGNChnPort.s32PortId = CamOsStrtoul((char *)argv[4], &pcVal, 10);
        u32Val = CamOsStrtoul((char *)argv[5], &pcVal, 10);
        stRGNChnPort.bInputPort = u32Val != 0;
        u32Val = CamOsStrtoul((char *)argv[6], &pcVal, 10);
        if (((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpSetRealtimeFilp == (void *)0)
        {
            stS32 = 0;
        }
        else
        {
            (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpSetRealtimeFilp)(&stRGNChnPort, u32Val != 0);
        }
    }
    else
    {
        DBG_WRN(1245, "The number of input parameters is %u!\n", (u32)argc);
        stS32 = 0x1f;
    }
    return stS32;
}

static MI_S32 _MI_RGN_Debug_DebugRgnWin(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MI_S32 stS32;
    char *pcVal;
    MI_RGN_ChnPort_t stRGNChnPort;

    stS32 = 0;
    pcVal = (char *)0;
    if (argc == 9)
    {
        stRGNChnPort.eModId = CamOsStrtoul((char *)argv[1], &pcVal, 10);
        stRGNChnPort.s32DevId = CamOsStrtoul((char *)argv[2], &pcVal, 10);
        stRGNChnPort.s32ChnId = CamOsStrtoul((char *)argv[3], &pcVal, 10);
        stRGNChnPort.s32PortId = CamOsStrtoul((char *)argv[4], &pcVal, 10);
        u32Val = CamOsStrtoul((char *)argv[5], &pcVal, 10);
        stRGNChnPort.bInputPort = u32Val != 0;
        u32Val = CamOsStrtoul((char *)argv[6], &pcVal, 0x10);
        u32Val2 = CamOsStrtoul((char *)argv[7], &pcVal, 10);
        u32Val3 = CamOsStrtoul((char *)argv[8], &pcVal, 10);
        if (((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpDebugRgnWin == (void *)0)
        {
            stS32 = 0;
        }
        else
        {
            (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpDebugRgnWin)(&stRGNChnPort, u32Val, u32Val2 != 0, u32Val3);
        }
    }
    else
    {
        DBG_WRN(966, "The number of input parameters is %u!\n", (u32)argc);
        stS32 = 0x1f;
    }
    return stS32;
}

static MI_S32 _MI_RGN_Debug_SetColorKeyMask(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    void *pVal;
    MI_S32 stS32;
    char *pcVal;

    pVal = handle.file;
    stS32 = 0;
    pcVal = (char *)0;
    if (argc == 2)
    {
        u32Val = CamOsStrtoul((char *)argv[1], &pcVal, 0x10);
        if (((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpBufferSetColorKeyMask == (void *)0)
        {
            DBG_EXIT_ERR(949, "fpBufferSetColorKeyMask null\n");
            stS32 = 0;
        }
        else
        {
            (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpBufferSetColorKeyMask)(u32Val);
        }
    }
    else
    {
        DBG_WRN(939, "The number of input parameters is %u!\n", (u32)argc);
        stS32 = 0x1f;
    }
    return stS32;
}

static MI_S32 _MI_RGN_Debug_ForceUpdate(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 hHandle;
    CamOsTsem_t *ptTsem;
    struct CamOsListHead_t *pVal;
    mi_rgn_HandleListData_t *pVal2;
    char *pcVal;

    pVal2 = (mi_rgn_HandleListData_t *)0;
    pcVal = (char *)0;
    hHandle = CamOsStrtoul((char *)argv[1], &pcVal, 10);
    if (argc != 2)
    {
        DBG_WRN(1276, "The number of input parameters is %u!\n", (u32)argc);
        return 0x1f;
    }
    if ((*gp_stRgnModRefDbgParam)->pRegionList->bUsrInitFlag == 0)
    {
        DBG_EXIT_ERR(1280, "RGN did not init\n");
        return -0x5ffcdff0;
    }
    if (hHandle > 0x3ff)
    {
        DBG_EXIT_ERR(1281, "Handle num out of range.\n");
        return -0x5ffcdfff;
    }
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    _MI_RGN_Debug_GetHandleListData(hHandle, &pVal2);
    if (pVal2 == (mi_rgn_HandleListData_t *)0)
    {
        DBG_EXIT_ERR(1287, "Handle not found.\n");
    }
    else
    {
        if ((pVal2->stRegAttr).eType == E_MI_RGN_TYPE_OSD)
        {
            for (pVal = (pVal2->handleToWinHandler).pNext; pVal != &pVal2->handleToWinHandler; pVal = pVal->pNext)
            {
                if (((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpHoldFrontBuffer == (void *)0)
                {
                    DBG_EXIT_ERR(1305, "fpHoldFrontBuffer null\n");
                }
                else
                {
                    (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpHoldFrontBuffer)((MI_RGN_WIN_HANDLER)pVal[1].pNext);
                }
            }
            for (pVal = (pVal2->handleToWinHandler).pNext; pVal != &pVal2->handleToWinHandler; pVal = pVal->pNext)
            {
                if (((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpBlitOsdFrontBuffer == (void *)0)
                {
                    DBG_EXIT_ERR(1316, "fpBlitOsdFrontBuffer null\n");
                }
                else
                {
                    (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpBlitOsdFrontBuffer)((MI_RGN_WIN_HANDLER)pVal[1].pNext);
                }
            }
            ptTsem = (*gp_stRgnModRefDbgParam)->pstRgnListSem;
            CamOsTsemUp(ptTsem);
            return 0;
        }
        DBG_EXIT_ERR(1293, "Region is not osd.\n");
    }
    ptTsem = (*gp_stRgnModRefDbgParam)->pstRgnListSem;
    CamOsTsemUp(ptTsem);
    return 0;
}

static MI_S32 _MI_RGN_Debug_SetDispOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    MI_S32 stS32;
    char *pcVal;
    MI_RGN_ChnPort_t stRGNChnPort;

    stS32 = 0;
    pcVal = (char *)0;
    if (argc == 8)
    {
        CamOsMemset(&stRGNChnPort, 0, 0x14);
        stRGNChnPort.eModId = CamOsStrtoul((char *)argv[1], &pcVal, 10);
        stRGNChnPort.s32DevId = CamOsStrtoul((char *)argv[2], &pcVal, 10);
        stRGNChnPort.s32ChnId = CamOsStrtoul((char *)argv[3], &pcVal, 10);
        stRGNChnPort.s32PortId = CamOsStrtoul((char *)argv[4], &pcVal, 10);
        u32Val = CamOsStrtoul((char *)argv[5], &pcVal, 10);
        stRGNChnPort.bInputPort = u32Val != 0;
        u32Val = CamOsStrtoul((char *)argv[6], &pcVal, 10);
        u32Val2 = CamOsStrtoul((char *)argv[7], &pcVal, 10);
        if (((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpDisplayOnOff == (void *)0)
        {
            stS32 = 0;
        }
        else
        {
            (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpDisplayOnOff)(&stRGNChnPort, (MI_U8)u32Val, u32Val2 == 0);
        }
    }
    else
    {
        DBG_WRN(1338, "The number of input parameters is %u!\n", (u32)argc);
        stS32 = 0x1f;
    }
    return stS32;
}



static MI_S32 _MI_RGN_Debug_DumpPalette(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    void *pVal;
    MI_S32 stS32;
    MI_RGN_PaletteElement_t *pPtr;
    char *pcVal;
    MI_RGN_PaletteElement_t *pVal2;
    int s32Val;
    int s32Val2;
    char cVals[141];

    pVal = handle.file;
    if (argc == 1)
    {
        pPtr = CamOsMemAlloc(0x400);
        if (pPtr == (MI_RGN_PaletteElement_t *)0)
        {
            MI_SYS_Proc_BugOn(0x38d);
        }
        CamOsMemset(cVals, 0x2d, 0x8b);
        pcVal = (char *)CamOsSnprintf(cVals, 0x89, "Start dump palette");
        if (pcVal + -1 < (char *)0x8a)
        {
            cVals[(int)pcVal] = '-';
            pcVal[(int)(cVals + (0x8b - (int)pcVal) / 2)] = 0;
            handle.OnPrintOut(handle, "\n%s%s\n", cVals + (int)pcVal, cVals);
        }
        handle.OnPrintOut(handle, "%8s%8s%8s%8s%8s\n", "Index", "Alpha", "Red", "Green", "Blue");
        if (((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpGetPalette != (void *)0)
        {
            (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpGetPalette)((MI_RGN_PaletteTable_t *)pPtr);
        }
        pVal2 = pPtr;
        s32Val = 0;
        do
        {
            s32Val2 = s32Val + 1;
            handle.OnPrintOut(handle, "%8d%8x%8x%8x%8x\n", s32Val, (u32)((MI_RGN_PaletteElement_t *)&pVal2->u8Alpha)->u8Alpha, (u32)pVal2->u8Red, (u32)pVal2->u8Green, (char *)(u32)pVal2->u8Blue);
            pVal2++;
            s32Val = s32Val2;
        } while (s32Val2 != 0x100);
        CamOsMemset(cVals, 0x2d, 0x8b);
        pcVal = (char *)CamOsSnprintf(cVals, 0x89, "End dump palette");
        if (pcVal + -1 < (char *)0x8a)
        {
            cVals[(int)pcVal] = '-';
            pcVal[(int)(cVals + (0x8b - (int)pcVal) / 2)] = 0;
            handle.OnPrintOut(handle, "\n%s%s\n", cVals + (int)pcVal, cVals);
        }
        CamOsMemRelease(pPtr);
        stS32 = 0;
    }
    else
    {
        DBG_WRN(904, "The number of input parameters is %u!\n", (u32)argc);
        stS32 = 0x1f;
    }
    return stS32;
}

static MI_S32 _MI_RGN_Debug_GetModTypeCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    void *pVal;
    MI_S32 stS32;
    u32 u32Val;
    char *pcVal;
    char *pcVal2;
    char *pcVal3;
    int s32Val;
    int s32Val2;
    MI_BOOL *pVal2;
    char cVal;
    MI_BOOL *pVal3;
    char *pcVal4;
    MI_RGN_ChnPort_t stRGNChnPort;
    mi_rgn_DrvModTypeCapability_t stmirgnDrvModTypeCapab;
    char cVals[141];

    pVal = handle.file;
    pcVal4 = (char *)0;
    if (argc == 6)
    {
        CamOsMemset(&stmirgnDrvModTypeCapab, 0, 0x26);
        stRGNChnPort.eModId = CamOsStrtoul((char *)argv[1], &pcVal4, 10);
        stRGNChnPort.s32DevId = CamOsStrtoul((char *)argv[2], &pcVal4, 10);
        stRGNChnPort.s32ChnId = CamOsStrtoul((char *)argv[3], &pcVal4, 10);
        stRGNChnPort.s32PortId = CamOsStrtoul((char *)argv[4], &pcVal4, 10);
        u32Val = CamOsStrtoul((char *)argv[5], &pcVal4, 10);
        stRGNChnPort.bInputPort = u32Val != 0;
        if (((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpGetModTypeCapability != (void *)0)
        {
            (*((*gp_stRgnModRefDbgParam)->pRegionList->stWinManger).fpGetModTypeCapability)(&stRGNChnPort, &stmirgnDrvModTypeCapab);
        }
        CamOsMemset(cVals, 0x2d, 0x8b);
        pcVal = (char *)CamOsSnprintf(cVals, 0x89, "Start dump region capability info");
        if (pcVal + -1 < (char *)0x8a)
        {
            cVals[(int)pcVal] = '-';
            pcVal[(int)(cVals + (0x8b - (int)pcVal) / 2)] = 0;
            handle.OnPrintOut(handle, "\n%s%s\n", cVals + (int)pcVal, cVals);
        }
        cVal = 0;
        if (stmirgnDrvModTypeCapab.bSupportOsd == 0)
        {
            pcVal3 = "Unsupport";
        }
        else
        {
            pcVal3 = "Support";
        }
        handle.OnPrintOut(handle, "  %-18s : %-11s\n", "Osd", pcVal3);
        if (stmirgnDrvModTypeCapab.bSupportColorInvert == 0)
        {
            pcVal3 = "Unsupport";
        }
        else
        {
            pcVal3 = "Support";
        }
        handle.OnPrintOut(handle, "  %-18s : %-11s\n", "CI", pcVal3);
        handle.OnPrintOut(handle, "  %-18s :\n", "Mff");
        handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Mff type", "rect", "poly");
        if (stmirgnDrvModTypeCapab.bSupportCover == 0)
        {
            pcVal3 = "Unsupport";
        }
        else
        {
            pcVal3 = "Support";
        }
        if (stmirgnDrvModTypeCapab.bSupportCoverPoly == 0)
        {
            pcVal2 = "Unsupport";
        }
        else
        {
            pcVal2 = "Support";
        }
        handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Cover color mode", pcVal3, pcVal2);
        if (stmirgnDrvModTypeCapab.bSupportMosaic == 0)
        {
            pcVal3 = "Unsupport";
        }
        else
        {
            pcVal3 = "Support";
        }
        if (stmirgnDrvModTypeCapab.bSupportMosaicPoly == 0)
        {
            pcVal2 = "Unsupport";
        }
        else
        {
            pcVal2 = "Support";
        }
        handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Cover mosaic mode", pcVal3, pcVal2);
        if (stmirgnDrvModTypeCapab.bSupportFrame == 0)
        {
            pcVal3 = "Unsupport";
        }
        else
        {
            pcVal3 = "Support";
        }
        handle.OnPrintOut(handle, "  %-18s : %-18s | %-11s | %11s |\n", "", "Frame", pcVal3, "Unsupport");
        handle.OnPrintOut(handle, "  %-18s : %d frontbuffs\n", "osd", (u32)stmirgnDrvModTypeCapab.u8OsdHwLayerCnt);
        handle.OnPrintOut(handle, "  %-18s : %d windows\n", "cover color mode", (u32)stmirgnDrvModTypeCapab.u8CoverHwLayerCnt);
        handle.OnPrintOut(handle, "  %-18s : %d windows\n", "cover mosaic mode", (u32)stmirgnDrvModTypeCapab.u8MosaicHwLayerCnt);
        handle.OnPrintOut(handle, "  %-18s : %d windows\n", "frame", (u32)stmirgnDrvModTypeCapab.u8FrameHwLayerCnt);
        handle.OnPrintOut(handle, "  %-18s : %d windows\n", "hollow line", (u32)stmirgnDrvModTypeCapab.u8HollowLineHwLayerCnt);
        handle.OnPrintOut(handle, "  %-18s : %d windows\n", "solid line", (u32)stmirgnDrvModTypeCapab.u8SolidLineHwLayerCnt);
        if (stmirgnDrvModTypeCapab.bSupportXPosOverlap == 0)
        {
            pcVal3 = "Unsupport";
        }
        else
        {
            pcVal3 = "Support";
        }
        handle.OnPrintOut(handle, "  %-18s : %-11s\n", "Osd X pos overlap", pcVal3);
        if (stmirgnDrvModTypeCapab.bSupportOverlap == 0)
        {
            pcVal3 = "Unsupport";
        }
        else
        {
            pcVal3 = "Support";
        }
        handle.OnPrintOut(handle, "  %-18s : %-11s\n", "Osd overlap", pcVal3);
        pcVal3 = "argb1555";
        pVal2 = stmirgnDrvModTypeCapab.baSupportOsdFmt;
        while (true)
        {
            pVal3 = pVal2 + 1;
            cVal += 0x01;
            if (*pVal2 == 0)
            {
                pcVal2 = "Unsupport";
            }
            else
            {
                pcVal2 = "Support";
            }
            handle.OnPrintOut(handle, "%-20s : fmt%10s %-11s\n", "Osd supported format", pcVal3, pcVal2);
            if (cVal == '\a')
                break;
            pVal2 = pVal3;
            if (cVal == 0x01)
            {
                pcVal3 = "argb4444";
            }
            else if (cVal == 0x02)
            {
                pcVal3 = "i2";
            }
            else if (cVal == 0x03)
            {
                pcVal3 = "i4";
            }
            else if (cVal == 0x04)
            {
                pcVal3 = "i8";
            }
            else
            {
                pcVal3 = "rgb565";
                if (cVal != 0x05)
                {
                    pcVal3 = "argb8888";
                }
            }
        }
        handle.OnPrintOut(handle, "%-20s | %12s | %12s | %12s\n", "Supported block size", "block size", "mosaic", "color invert");
        s32Val = 0;
        pVal2 = stmirgnDrvModTypeCapab.baSupportColorInvertBlkSize;
        do
        {
            if (pVal2[7] == 0)
            {
                pcVal3 = "Unsupport";
            }
            else
            {
                pcVal3 = "Support";
            }
            if (*pVal2 == 0)
            {
                pcVal2 = "Unsupport";
            }
            else
            {
                pcVal2 = "Support";
            }
            s32Val2 = s32Val + 1;
            handle.OnPrintOut(handle, "%-20s | %12d | %12s | %12s\n", "", s32Val, pcVal3, pcVal2);
            s32Val = s32Val2;
            pVal2++;
        } while (s32Val2 != 7);
        CamOsMemset(cVals, 0x2d, 0x8b);
        pcVal = (char *)CamOsSnprintf(cVals, 0x89, "End dump region capability info");
        if (pcVal + -1 < (char *)0x8a)
        {
            cVals[(int)pcVal] = '-';
            pcVal[(int)(cVals + (0x8b - (int)pcVal) / 2)] = 0;
            handle.OnPrintOut(handle, "\n%s%s\n", cVals + (int)pcVal, cVals);
        }
        stS32 = 0;
    }
    else
    {
        DBG_WRN(774, "The number of input parameters is %u!\n", (u32)argc);
        stS32 = 0x1f;
    }
    return stS32;
}



static MI_S32 _MI_RGN_Debug_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    char *pcVal;
    char cVals[141];

    CamOsMemset(cVals, 0x2d, 0x8b);
    pcVal = (char *)CamOsSnprintf(cVals, 0x89, "Region private debug command help");
    if (pcVal + -1 < (char *)0x8a)
    {
        cVals[(int)pcVal] = '-';
        pcVal[(int)(cVals + (0x8b - (int)pcVal) / 2)] = 0;
        handle.OnPrintOut(handle, "\n%s%s\n", cVals + (int)pcVal, cVals);
    }
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "bufcnt", "");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "getcap", "");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "dumprgn", "");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "dumpchport", "");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "dumpPalette", "");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "dumpOperateCnt", "");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "getmodcap", "[ModId]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "forceUpdate", "[handle]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "setcolorkeymask", "[colorkeymask]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "dumpRgnBuf", "[handle] [path]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "maskOperate", "[operate] [OnOff]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "debugRgnWin", "[modId] [devId] [chnId] [PortId] [bInputPort] [mask] [enCnt] [cnt]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "dumpFrontBuf", "[modId] [devId] [chnId] [PortId] [bInputPort] [path]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "setRealtimeFlip", "[modId] [devId] [chnId] [PortId] [bInputPort] [OnOff]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "dumpColorInvertMap", "[modId] [devId] [chnId] [PortId] [bInputPort] [path]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "setMaxCanvasForPath", "[modId] [devId] [chnId] [PortId] [bInputPort] [limitNum]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "setDispOnOff", "[modId] [devId] [chnId] [PortId] [bInputPort] [Idx] [OnOff]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "setColorInvertMode", "[modId] [devId] [chnId] [PortId] [bInputPort] [StorageMode] [CalMode]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "updateFrontBufInfo", "[modId] [devId] [chnId] [PortId] [bInputPort] [gwin] [show] [phyAddr] [bufFmt] [stride] [x] [y] [width] [height]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "dumpFrontBufInfo", "[modId] [devId] [chnId] [PortId] [bInputPort]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "setOverlayBlending", "[modId] [devId] [chnId] [PortId] [bInputPort] [OnOff]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "setRgnOnOff", "[modId] [devId] [chnId] [PortId] [bInputPort] [type] [OnOff]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "setRecorder", "[open] [start] [depth] [paraLen]");
    handle.OnPrintOut(handle, "\342\224\202 %-23s\342\224\202 %-55s \342\224\202\n", "dumpRecorder", "[path]");
    CamOsMemset(cVals, 0x2d, 0x8b);
    pcVal = (char *)CamOsSnprintf(cVals, 0x89, "Region private debug command help end");
    if (pcVal + -1 < (char *)0x8a)
    {
        cVals[(int)pcVal] = '-';
        pcVal[(int)(cVals + (0x8b - (int)pcVal) / 2)] = 0;
        handle.OnPrintOut(handle, "\n%s%s\n", cVals + (int)pcVal, cVals);
    }
    return 0;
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
    DBG_ERR(1817, "no parsed cmd\n");
    _MI_RGN_Debug_OnHelp(handle, u8DevId, argc, argv, pUsrData);
    return MI_SUCCESS;
}





static MI_S32 _MI_RGN_Debug_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    _MI_RGN_Debug_GetCapability(handle, u8DevId, 0x01, (MI_U8 **)0, pUsrData);
    _MI_RGN_Debug_DumpRegionAttr(handle, u8DevId, 0x01, (MI_U8 **)0, pUsrData);
    _MI_RGN_Debug_DumpOperateCount(handle, u8DevId, 0x01, (MI_U8 **)0, pUsrData);
    _MI_RGN_Debug_DumpChannelPortInfo(handle, u8DevId, 0x01, (MI_U8 **)0, pUsrData);
    _MI_RGN_Debug_DumpBufUsedInfo(handle, u8DevId, 0x01, (MI_U8 **)0, pUsrData);
    return 0;
}

void MI_DEBUG_Rgn_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 stS32;
    char *szFmt;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(1831, "fail to alloc mem\n");
        return;
    }
    CamOsMemset(pRegFunc, 0, 0x20);
    pRegFunc->OnDumpDevAttr = _MI_RGN_Debug_OnDumpDevAttr;
    pRegFunc->OnDumpChannelAttr = (void *)0;
    pRegFunc->OnDumpInputPortAttr = (void *)0;
    pRegFunc->OnDumpOutPortAttr = (void *)0;
    pRegFunc->OnExecCmd = _MI_RGN_Debug_OnExecCmd;
    pRegFunc->OnDbgHalInit = HAL_RGN_Debug_Init;
    pRegFunc->OnDbgHalDeInit = HAL_RGN_Debug_Deinit;
    stS32 = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_RGN, pRegFunc, (void ***)&gp_stRgnModRefDbgParam);
    CamOsMemRelease(pRegFunc);
    if (stS32 == 0)
    {
        szFmt = "mi RGN debug init success\n";
    }
    else
    {
        szFmt = "RGN debug ops register fail\n";
    }
    CamOsPrintf(szFmt);
    return;
}

void MI_DEBUG_Rgn_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_RGN);
    CamOsPrintf("mi RGN debug deinit success\n");
    return;
}

static MI_U32 _MI_RGN_Debug_BufFmtToPixelFmt(mi_rgn_BufFmt_e eFmt)
{
    static const MI_U8 au8Fmt[] = {0, 1, 7, 2, 3, 4, 5, 6};

    return eFmt < ARRAY_SIZE(au8Fmt) ? au8Fmt[eFmt] : 7;
}

static void _MI_RGN_Debug_GetAverageTime(const mi_rgn_TimeCntFifo_t *pstFifo, MI_S64 *ps64Cost, MI_S64 *ps64Interval)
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
        DBG_WRN(683, "The number of input parameters is %u!\n", argc);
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
    struct CamOsListHead_t *pstHead;
    struct CamOsListHead_t *pstPos;
    struct CamOsListHead_t *pstBufPos;
    mi_rgn_HandleListData_t *pstHandle;
    mi_rgn_BufListHeadData_t *pstBufHead;
    mi_rgn_BufListData_t *pstBuf;

    if (argc != 1)
    {
        DBG_WRN(221, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    RGN_BANNER(handle, "Start dump region attr");
    handle.OnPrintOut(handle, "%8s%8s%8s%8s%8s%8s%8s\n", "Handle", "Type", "User", "CvsCnt", "MaxCvs", "RefCnt", "WaitFr");
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    pstHead = &(*gp_stRgnModRefDbgParam)->pRegionList->handleList;
    CAM_OS_LIST_FOR_EACH(pstPos, pstHead)
    {
        pstHandle = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        if (pstHandle->stRegAttr.eType == E_MI_RGN_TYPE_COVER)
        {
            handle.OnPrintOut(handle, "%8d%8s\n", pstHandle->hHandle, "COVER");
        }
        else if (pstHandle->stRegAttr.eType == E_MI_RGN_TYPE_FRAME)
        {
            handle.OnPrintOut(handle, "%8d%8s\n", pstHandle->hHandle, "FRAME");
        }
        else if (pstHandle->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            pstBufHead = pstHandle->pstBufListHeadData;
            CamOsTsemDown(&pstBufHead->stBufListSem);
            handle.OnPrintOut(handle, "%8d%8s%8s%8d%8d%8d%8s\n", pstHandle->hHandle, "OSD", CAM_OS_LIST_EMPTY(&pstBufHead->stUserBufList) ? "N" : "Y", CamOsAtomicRead(&pstBufHead->stBufCnt), pstBufHead->u16MaxBufNum, pstBufHead->u16HwRefCnt, pstBufHead->pstWaitEmpty ? "True" : "False");
            handle.OnPrintOut(handle, "\t%8s%8s%8s%8s%13s%13s%13s\n", "Width", "Height", "Stride", "Format", "PhyAddr", "VirAddr", "UsingCnt");
            CAM_OS_LIST_FOR_EACH(pstBufPos, &pstBufHead->stBufList)
            {
                pstBuf = CAM_OS_CONTAINER_OF(pstBufPos, mi_rgn_BufListData_t, stBufList);
                handle.OnPrintOut(handle, "\t%8d%8d%8d%8d%13llx%13lx%13d\n", pstBuf->stBufInfo.stSize.u32Width, pstBuf->stBufInfo.stSize.u32Height, pstBuf->stBufInfo.u32Stride, _MI_RGN_Debug_BufFmtToPixelFmt(pstBuf->stBufInfo.eFmt), pstBuf->stBufInfo.phyAddr, pstBuf->stBufInfo.virtAddr, pstBuf->u16UsingCnt);
            }
            CamOsTsemUp(&pstBufHead->stBufListSem);
        }
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    RGN_BANNER(handle, "End dump region attr");
    return MI_SUCCESS;
}

static void _MI_RGN_Debug_PrintOperateTime(MI_SYS_DEBUG_HANDLE_t handle, mi_rgn_HandleListData_t *pstHandle)
{
    mi_rgn_TimeCntFifo_t *pstCvs = &pstHandle->stUpdateCvs;
    mi_rgn_TimeCntFifo_t *pstAttr = &pstHandle->stSetDispAttr;
    MI_S64 s64CvsCost;
    MI_S64 s64CvsInterval;
    MI_S64 s64AttrCost;
    MI_S64 s64AttrInterval;
    const char *szType;

    _MI_RGN_Debug_GetAverageTime(pstCvs, &s64CvsCost, &s64CvsInterval);
    _MI_RGN_Debug_GetAverageTime(pstAttr, &s64AttrCost, &s64AttrInterval);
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
            szType = pstHandle->stRegAttr.eType == E_MI_RGN_TYPE_COVER ? "COVER" : pstHandle->stRegAttr.eType == E_MI_RGN_TYPE_FRAME ? "FRAME" : "LINE";
            handle.OnPrintOut(handle, "%8d%13s%21s%23s%21lld%21lld (avg)\n", pstHandle->hHandle, szType, "", "", s64AttrCost, s64AttrInterval);
            handle.OnPrintOut(handle, "%8s%13s%21s%23s%21lld%21lld (max)\n", "", "", "", "", pstAttr->s64CostMax, pstAttr->s64FpsMax);
            handle.OnPrintOut(handle, "%8s%13s%21s%23s%21lld%21lld (min)\n", "", "", "", "", pstAttr->s64CostMin, pstAttr->s64FpsMin);
            break;
        default:
            return;
    }
    handle.OnPrintOut(handle, "%8s%13s%21lld%23lls%21lld%21lls (cnt)\n", "", "", pstCvs->u64Cnt, "", pstAttr->u64Cnt, "");
}

static MI_S32 _MI_RGN_Debug_DumpOperateCount(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    struct CamOsListHead_t *pstPos;
    mi_rgn_HandleListData_t *pstHandle;
    mi_rgn_OperateRefCnt_t *pstCnt;

    if (argc != 1)
    {
        DBG_WRN(284, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    RGN_BANNER(handle, "Start dump Operate count info");
    handle.OnPrintOut(handle, "%8s%13s%13s%13s%13s%13s%13s%16s\n", "Handle", "Type", "AttachCnt", "DetachCnt", "SetAttrCnt", "SetBitMap", "GetCanvasCnt", "UpdateCanvasCnt");
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CAM_OS_LIST_FOR_EACH(pstPos, &(*gp_stRgnModRefDbgParam)->pRegionList->handleList)
    {
        pstHandle = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        pstCnt = &pstHandle->stOperateRefCnt;
        if (pstHandle->stRegAttr.eType == E_MI_RGN_TYPE_COVER)
        {
            handle.OnPrintOut(handle, "%8d%13s%13d%13d%13d\n", pstHandle->hHandle, "COVER", pstCnt->u32AttachCnt, pstCnt->u32DetachCnt, pstCnt->u32SetAttrCnt);
        }
        else if (pstHandle->stRegAttr.eType == E_MI_RGN_TYPE_FRAME)
        {
            handle.OnPrintOut(handle, "%8d%13s%13d%13d%13d\n", pstHandle->hHandle, "FRAME", pstCnt->u32AttachCnt, pstCnt->u32DetachCnt, pstCnt->u32SetAttrCnt);
        }
        else if (pstHandle->stRegAttr.eType == E_MI_RGN_TYPE_OSD)
        {
            handle.OnPrintOut(handle, "%8d%13s%13d%13d%13d%13d%13d%13d\n", pstHandle->hHandle, "OSD", pstCnt->u32AttachCnt, pstCnt->u32DetachCnt, pstCnt->u32SetAttrCnt, pstCnt->u32SitBitMap, pstCnt->u32GetCanvasCnt, pstCnt->u32UpdateCanvasCnt);
        }
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    RGN_BANNER(handle, "End dump Operate count info");
    RGN_BANNER(handle, "Start dump Operate time info");
    handle.OnPrintOut(handle, "%8s%13s%21s%23s%21s%21s\n", "Handle", "Type", "UpdateCvsCost(us)", "UpdateCvsInterval(ms)", "SetAttrCost(us)", "SetAttrInterval(ms)");
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CAM_OS_LIST_FOR_EACH(pstPos, &(*gp_stRgnModRefDbgParam)->pRegionList->handleList)
    {
        _MI_RGN_Debug_PrintOperateTime(handle, CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList));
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
            MI_SYS_Proc_BugOn(414);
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

static void _MI_RGN_Debug_PrintOsd(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPort_t *pstDump)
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
        MI_SYS_Proc_BugOn(551);
    }
}

static void _MI_RGN_Debug_PrintCover(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPort_t *pstDump)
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

static void _MI_RGN_Debug_PrintRegions(MI_SYS_DEBUG_HANDLE_t handle, struct CamOsListHead_t *pstList)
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

static void _MI_RGN_Debug_PrintChnPort(MI_SYS_DEBUG_HANDLE_t handle, MI_RGN_Debug_DumpChnPortListHead_t *pstHead)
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
    _MI_RGN_Debug_GetAverageTime(pstEnq, &s64EnqCost, &s64EnqInterval);
    _MI_RGN_Debug_GetAverageTime(pstDeq, &s64DeqCost, &s64DeqInterval);
    handle.OnPrintOut(handle, "%20s%20s%20s%20s\n", "EnqueueCost(us)", "EnqueueInterval(ms)", "DequeueCost(us)", "DequeueInterval(ms)");
    handle.OnPrintOut(handle, "%20lld%20lld%20lld%20lld (avg)\n", s64EnqCost, s64EnqInterval, s64DeqCost, s64DeqInterval);
    handle.OnPrintOut(handle, "%20lld%20lld%20lld%20lld (max)\n", pstEnq->s64CostMax, pstEnq->s64FpsMax, pstDeq->s64CostMax, pstDeq->s64FpsMax);
    handle.OnPrintOut(handle, "%20lld%20lld%20lld%20lld (min)\n", pstEnq->s64CostMin, pstEnq->s64FpsMin, pstDeq->s64CostMin, pstDeq->s64FpsMin);
    handle.OnPrintOut(handle, "%20lld%20lls%20lld%20lls (cnt)\n", pstEnq->u64Cnt, "", pstDeq->u64Cnt, "");
    RGN_BANNER(handle, "ColorInvert Info");
    handle.OnPrintOut(handle, "%12s%12s%12s%12s%12s%12s%13s%13s%12s%12s\n", "Enable", "WorkMode", "BlkSzHori", "BlkSzVert", "ThreshHigh", "ThreshLow", "ReadPhyAddr", "WritePhyAddr", "StorageMode", "CalMode");
    handle.OnPrintOut(handle, "%12d%12d%12d%12d%12d%12d%13llx%13llx%12d%12d\n", pstInvert->stColorInvertAttr.bEnable, pstInvert->stColorInvertAttr.eWorkMode, pstInvert->stColorInvertAttr.eBlkSizeHori, pstInvert->stColorInvertAttr.eBlkSizeVert, pstInvert->stColorInvertAttr.u8ThresholdHigh, pstInvert->stColorInvertAttr.u8ThresholdLow, pstInvert->stReadBuf.phyAddr, pstInvert->stWriteBuf.phyAddr, pstInvert->u8StorageMode, pstInvert->u8CalMode);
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
        DBG_WRN(439, "The number of input parameters is %u!\n", argc);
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
            MI_BUG_ON(452, pstDump == NULL);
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

static void _MI_RGN_Debug_ParseChnPort(MI_U8 **argv, MI_RGN_ChnPort_t *pstChnPort)
{
    pstChnPort->eModId = CamOsStrtoul((char *)argv[1], NULL, 10);
    pstChnPort->s32DevId = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnPort->s32ChnId = CamOsStrtoul((char *)argv[3], NULL, 10);
    pstChnPort->s32PortId = CamOsStrtoul((char *)argv[4], NULL, 10);
    pstChnPort->bInputPort = CamOsStrtoul((char *)argv[5], NULL, 10) != 0;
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
        DBG_WRN(1162, "The number of input parameters is %u!\n", argc);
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
        DBG_WRN(1178, "This path unsupport gop\n");
        return MI_SUCCESS;
    }
    pstFrontBuffer = CamOsMemAlloc(stCapability.u8OsdHwLayerCnt * sizeof(*pstFrontBuffer));
    MI_BUG_ON(1182, pstFrontBuffer == NULL);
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
        DBG_WRN(1380, "The number of input parameters is %u!\n", argc);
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
            DBG_EXIT_ERR(1420, "Map error.\n");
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

    hHandle = CamOsStrtoul((char *)argv[1], NULL, 10);
    if (argc != 3)
    {
        DBG_WRN(844, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    pu8Name = CamOsMemAlloc(256);
    MI_BUG_ON(849, pu8Name == NULL);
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
        DBG_EXIT_ERR(861, "Canvas List is empty.\n");
        goto out;
    }
    pstBuf = &CAM_OS_CONTAINER_OF(pstBufHead->stBufList.pPrev, mi_rgn_BufListData_t, stBufList)->stBufInfo;
    CamOsTsemUp(&pstBufHead->stBufListSem);
    pu8Buf = g_mi_sys_internal_apis.mi_sys_Vmap(pstBuf->phyAddr, pstBuf->stSize.u32Height * pstBuf->u32Stride, TRUE);
    if (!pu8Buf)
    {
        DBG_EXIT_ERR(872, "Map error.\n");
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
    static const struct
    {
        const char *szName;
        MI_U16 u16Mask;
    } astOps[] = {
        {"attach", E_MI_RGN_OPS_MASK_ATTACH},
        {"detach", E_MI_RGN_OPS_MASK_DETACH},
        {"bitmap", E_MI_RGN_OPS_MASK_SETBITMAP},
        {"setattr", E_MI_RGN_OPS_MASK_SETATTR},
        {"getcanvas", E_MI_RGN_OPS_MASK_GETCANVAS},
        {"updatecanvas", E_MI_RGN_OPS_MASK_UPDATECANVAS},
    };
    MI_U32 i;

    if (argc != 3)
    {
        DBG_WRN(997, "The number of input parameters is %u!\n", argc);
        return MI_SUCCESS;
    }
    for (i = 0; i < ARRAY_SIZE(astOps); i++)
    {
        if (CamOsStrncmp((char *)argv[1], astOps[i].szName, CamOsStrlen(astOps[i].szName) + 1) == 0)
        {
            break;
        }
    }
    if (i == ARRAY_SIZE(astOps))
    {
        DBG_EXIT_ERR(1004, "Param [%s] Illegal\n", argv[1]);
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    if (CamOsStrncmp((char *)argv[2], "on", 3) == 0)
    {
        (*gp_stRgnModRefDbgParam)->pRegionList->u16OperateMask |= astOps[i].u16Mask;
    }
    else if (CamOsStrncmp((char *)argv[2], "off", 4) == 0)
    {
        (*gp_stRgnModRefDbgParam)->pRegionList->u16OperateMask &= ~astOps[i].u16Mask;
    }
    else
    {
        DBG_EXIT_ERR(1039, "Param [%s] Illegal\n", argv[2]);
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
        DBG_WRN(1463, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    CamOsMemset(&stParam, 0, sizeof(stParam));
    CamOsMemset(&stBuf, 0, sizeof(stBuf));
    _MI_RGN_Debug_ParseChnPort(argv, &stChnPort);
    u8Idx = CamOsStrtoul((char *)argv[6], NULL, 10);
    stParam.bShow = CamOsStrtoul((char *)argv[7], NULL, 10);
    if (stParam.bShow)
    {
        if (argc != 15)
        {
            DBG_WRN(1481, "The number of input parameters is %u!\n", argc);
            return E_MI_ERR_FAILED;
        }
        stParam.stOsdChnPort.stOsdAlphaAttr.stAlphaPara.stArgb1555Alpha.u8FgAlpha = 0xff;
        stBuf.phyAddr = CamOsStrtoull((char *)argv[8], NULL, 16);
        stBuf.eFmt = CamOsStrtoul((char *)argv[9], NULL, 10);
        stBuf.u32Stride = CamOsStrtoul((char *)argv[10], NULL, 10);
        stParam.stOsdChnPort.stPoint.u32X = CamOsStrtoul((char *)argv[11], NULL, 10);
        stParam.stOsdChnPort.stPoint.u32Y = CamOsStrtoul((char *)argv[12], NULL, 10);
        stBuf.stSize.u32Width = CamOsStrtoul((char *)argv[13], NULL, 10);
        stBuf.stSize.u32Height = CamOsStrtoul((char *)argv[14], NULL, 10);
        pstWin = &(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger;
        if (!pstWin->fpUpdateFbInfo)
        {
            DBG_EXIT_ERR(1498, "fpUpdateFbInfo null\n");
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
        DBG_EXIT_ERR(1513, "fpClearFbInfo null\n");
    }
    else if (pstWin->fpClearFbInfo(u8Idx, &stChnPort) == MI_SUCCESS)
    {
        return MI_SUCCESS;
    }
    handle.OnPrintOut(handle, "Clear front buffer failed.\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_SetWaitBufRelease(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    mi_rgn_HandleListData_t *pstHandle;
    mi_rgn_BufListHeadData_t *pstBufHead;
    struct CamOsListHead_t *pstPos;
    MI_S32 s32Handle;
    MI_BOOL bEnable;
    MI_U32 u32TimeoutMs;
    MI_S32 s32Ret;

    if (argc != 4)
    {
        DBG_WRN(1618, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    s32Handle = CamOsStrtoul((char *)argv[1], NULL, 10);
    bEnable = CamOsStrtoul((char *)argv[2], NULL, 10) != 0;
    u32TimeoutMs = CamOsStrtoul((char *)argv[3], NULL, 10);
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CAM_OS_LIST_FOR_EACH(pstPos, &(*gp_stRgnModRefDbgParam)->pRegionList->handleList)
    {
        pstHandle = CAM_OS_CONTAINER_OF(pstPos, mi_rgn_HandleListData_t, handleList);
        if (pstHandle->hHandle != s32Handle)
        {
            continue;
        }
        pstBufHead = pstHandle->pstBufListHeadData;
        s32Ret = pstBufHead->stBufListOps.fpSetWaitEmpty(pstBufHead, bEnable, u32TimeoutMs);
        CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
        if (s32Ret == MI_SUCCESS)
        {
            handle.OnPrintOut(handle, "Success set handle:%d wait buffer free %s, timeout:%d ms\n", s32Handle, bEnable ? "Open" : "Close", u32TimeoutMs);
        }
        else
        {
            DBG_WRN(1633, "Set failed\n");
        }
        return MI_SUCCESS;
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    DBG_WRN(1643, "Invalid handle\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_SetRecorder(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 (*fpSetRecorderInfo)(MI_BOOL, MI_BOOL, MI_U32, MI_U32);
    MI_BOOL bEnable;
    MI_BOOL bParam;
    MI_U32 u32Param0;
    MI_U32 u32Param1;

    if (argc != 5)
    {
        DBG_WRN(1659, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    bEnable = CamOsStrtoul((char *)argv[1], NULL, 10) != 0;
    bParam = CamOsStrtoul((char *)argv[2], NULL, 10) != 0;
    u32Param0 = CamOsStrtoul((char *)argv[3], NULL, 10);
    u32Param1 = CamOsStrtoul((char *)argv[4], NULL, 10);
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    fpSetRecorderInfo = (*gp_stRgnModRefDbgParam)->pRegionList->stWinManger.fpSetRecorderInfo;
    if (!(*gp_stRgnModRefDbgParam)->pRegionList->stWinManger.fpGetRecorderInfo)
    {
        DBG_ERR(1670, "Unsupport\n");
    }
    else if (fpSetRecorderInfo(bEnable, bParam, u32Param0, u32Param1) != MI_SUCCESS)
    {
        DBG_ERR(1675, "Set recorder failed\n");
    }
    else
    {
        handle.OnPrintOut(handle, "set rgn record :%s\n", bEnable ? "open" : "close");
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_RGN_Debug_DumpRecorderToFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 (*fpGetRecorderInfo)(MI_U8 **, MI_U32 *);
    MI_U8 *pu8Recorder = NULL;
    MI_U32 u32Size;
    MI_U8 *pu8Name;

    if (argc != 2)
    {
        DBG_WRN(1698, "The number of input parameters is %u!\n", argc);
        return E_MI_ERR_FAILED;
    }
    pu8Name = CamOsMemAlloc(256);
    MI_BUG_ON(1703, pu8Name == NULL);
    CamOsMemset(pu8Name, 0, 256);
    CamOsTsemDown((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    fpGetRecorderInfo = (*gp_stRgnModRefDbgParam)->pRegionList->stWinManger.fpGetRecorderInfo;
    if (!fpGetRecorderInfo)
    {
        DBG_ERR(1709, "Unsupport\n");
    }
    else if (fpGetRecorderInfo(&pu8Recorder, &u32Size) != MI_SUCCESS || !pu8Recorder || u32Size == 0)
    {
        DBG_ERR(1715, "No recorder\n");
    }
    else
    {
        CamOsSprintf((char *)pu8Name, "%s/RgnRecorder_%d", argv[1], u32Size);
        MI_SYS_Proc_Debug_WriteFile(pu8Name, pu8Recorder, u32Size, 0);
        handle.OnPrintOut(handle, "dump rgn record to %s\n", pu8Name);
    }
    CamOsTsemUp((*gp_stRgnModRefDbgParam)->pstRgnListSem);
    CamOsMemRelease(pu8Name);
    return MI_SUCCESS;
}
