#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/err.h>

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_vif_datatype.h"
#include "mi_vif_impl.h"
#include "mhal_vif_datatype.h"
#include "mi_vif_impl_datatype.h"
#include "mi_print.h"
#include "mhal_vif.h"
#include "mi_sys_debug.h"

#define MI_VIF_MAX_GROUP_NUM 4
#define MI_VIF_MAX_GROUP_DEV_NUM 4
#define MI_VIF_MAX_DEV_NUM (MI_VIF_MAX_GROUP_NUM * MI_VIF_MAX_GROUP_DEV_NUM)
#define MI_VIF_MAX_PORT_NUM 2
#define MI_VIF_MAX_PIPE_NUM 8
#define MI_VIF_MAX_BUFFER_NUM 4
#define MI_VIF_PIPE_ID_AUTO 0xff
#define MI_VIF_DEV_ID_NONE 0xff

#define MI_VIF_GET_GROUPID(u32DevId) ((u32DevId) / MI_VIF_MAX_GROUP_DEV_NUM)
#define MI_VIF_GET_DEVID_PER_GROUP(u32DevId) ((u32DevId) % MI_VIF_MAX_GROUP_DEV_NUM)

#define VIF_DBG_LEVEL_BUFF 0x1
#define VIF_DBG_LEVEL_DEV 0x2
#define VIF_DBG_LEVEL_ISR 0x4
#define VIF_DBG_LEVEL_FLOW 0x8

#define DBG_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DBG_EXIT(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)

#define VIF_DEV_DBG(devid, mask, line, fmt, args...)                                            \
    do                                                                                         \
    {                                                                                          \
        MI_U8 devLevel = g_u32DevDebugLevel[devid];                                            \
        if (devLevel & (mask))                                                                 \
            CamOsPrintf(KERN_DEBUG "[%s]:[%d]" fmt, __FUNCTION__, line, ##args);               \
    } while (0)

#define VIF_GET_TIME_US(u64Time)                                                               \
    do                                                                                         \
    {                                                                                          \
        CamOsTimespec_t stTime1;                                                               \
        CamOsGetMonotonicTime(&stTime1);                                                       \
        (u64Time) = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;                  \
    } while (0)

#define _VIF_DEV_MUTEX_RECORD(line, pstDevRes, Func, Line, Time)                                \
    do                                                                                         \
    {                                                                                          \
        (pstDevRes)->stDevMutexInfo[0].Func = (pstDevRes)->stDevMutexInfo[1].Func;             \
        (pstDevRes)->stDevMutexInfo[0].Line = (pstDevRes)->stDevMutexInfo[1].Line;             \
        (pstDevRes)->stDevMutexInfo[0].Time = (pstDevRes)->stDevMutexInfo[1].Time;             \
        (pstDevRes)->stDevMutexInfo[1].Func = (const MI_U8 *)__FUNCTION__;                     \
        (pstDevRes)->stDevMutexInfo[1].Line = line;                                            \
        VIF_GET_TIME_US((pstDevRes)->stDevMutexInfo[1].Time);                                  \
    } while (0)

#define MI_VIF_DEV_DOWN_READ(line, pstDevRes)                                                  \
    do                                                                                         \
    {                                                                                          \
        _VIF_DEV_MUTEX_RECORD(line, pstDevRes, s8DownFunction, u32DownLine, u64DownTime);      \
        CamOsRwsemDownRead(&(pstDevRes)->stDevMutex);                                          \
    } while (0)

#define MI_VIF_DEV_UP_READ(line, pstDevRes)                                                    \
    do                                                                                         \
    {                                                                                          \
        _VIF_DEV_MUTEX_RECORD(line, pstDevRes, s8UpFunction, u32UpLine, u64UpTime);            \
        CamOsRwsemUpRead(&(pstDevRes)->stDevMutex);                                            \
    } while (0)

#define MI_VIF_DEV_DOWN_WRITE(line, pstDevRes)                                                 \
    do                                                                                         \
    {                                                                                          \
        _VIF_DEV_MUTEX_RECORD(line, pstDevRes, s8DownFunction, u32DownLine, u64DownTime);      \
        CamOsRwsemDownWrite(&(pstDevRes)->stDevMutex);                                         \
    } while (0)

#define MI_VIF_DEV_UP_WRITE(line, pstDevRes)                                                   \
    do                                                                                         \
    {                                                                                          \
        _VIF_DEV_MUTEX_RECORD(line, pstDevRes, s8UpFunction, u32UpLine, u64UpTime);            \
        CamOsRwsemUpWrite(&(pstDevRes)->stDevMutex);                                           \
    } while (0)

static inline void _MI_VIF_IMPL_TransPixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel);
static inline MI_S32 _MI_VIF_IMPL_AdjustFuncRewindStatus(MI_U32 *pu32RewindCnt, MI_BOOL *pbOverCnt);
static inline MI_U32 _MI_VIF_IMPL_GetDevIdGroupIdFromModuleDevId(MI_U32 u32ModuleDevID, MI_U32 *pu32GroupId, MI_U32 *pu32GroupDevId);
static inline MI_S32 _MI_VIF_IMPL_GetFreePipeId(MI_U32 u32DevId, MI_U32 *pu32VifPipe);
static inline MI_S32 _MI_VIF_IMPL_CheckPixelSupport(MI_SYS_PixelFormat_e ePixel);
static inline MI_S32 _MI_VIF_IMPL_CheckGroupAttr(MI_VIF_GroupAttr_t *pstGroupAttr);
static inline MI_S32 _MI_VIF_IMPL_CheckDevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr);
static inline MI_S32 _MI_VIF_IMPL_CheckPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT u32PortId, MI_VIF_OutputPortAttr_t *pstAttr, MI_VIF_DevAttr_t *pstDevCfgAttr);
static MI_S32 _MI_VIF_IMPL_PerformCallBackList(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_CallBackList_t *pstCallBackList);
static inline void _MI_VIF_IMPL_FrameEndCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
static inline void _MI_VIF_IMPL_FrameStartCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
static inline void _MI_VIF_IMPL_FrameLineCountCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
static inline void _MI_VIF_IMPL_FifoFullCallback(MHal_VIF_DEV u32VifDev, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData);
static void _MI_VIF_IMPL_TimerFunc(long unsigned int data);
static inline void _MI_VIF_IMPL_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset);
static void _MI_VIF_IMPL_DumpFrame(MI_VIF_IMPL_DevRes_t *pDevCtx, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
static inline void _MI_VIF_IMPL_DebugGetBufCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
static inline MI_S32 _MI_VIF_IMPL_TransPixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode);
static inline MI_S32 _MI_VIF_IMPL_TransMIPixelFormatToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre);
static MI_S32 _MI_VIF_IMPL_TransPixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre);
static inline MI_S32 _MI_VIF_IMPL_PipeCfg(MI_U32 u32DevId);
static inline MI_S32 _MI_VIF_IMPL_PortCfg(MI_U32 u32DevId, MI_U32 u32PortId);
static MI_S32 _MI_VIF_IMPL_Unmask(MI_U32 u32DevId);
static mi_sys_TaskStatus_e _MI_VIF_IMPL_EnqueueOutputTaskDev(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VIF_IMPL_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_VIF_IMPL_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData);
static inline MI_S32 _MI_VIF_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_ProcDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_VIF_IMPL_SetDevInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_SetVifTimer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_VIF_IMPL_EraseBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_ProcMaskVif(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_ProcEnVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_ProcCfgVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_ProcHwReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_VIF_IMPL_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_VIF_IMPL_ProcFroceFifoFullCallBack(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MS_S32 _MI_VIF_IMPL_MiSysAlloc(MHal_VIF_DEV DevId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static MS_S32 _MI_VIF_IMPL_MiSysFree(MHal_VIF_DEV DevId, MS_PHYADDR phyAddr);
static inline MS_S32 _MI_VIF_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size);
static void *_MI_VIF_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static inline void _MI_VIF_IMPL_MiSysUnMap(void *pVirtAddr);
static inline MI_S32 _MI_VIF_IMPL_DisableAllOutputPort(MI_VIF_DEV DevId);

static inline void _MI_VIF_IMPL_TransPixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV: strcpy(sPixel, "YUV422YUYV"); break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY: strcpy(sPixel, "YUV422UYVY"); break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU: strcpy(sPixel, "YUV422YVYU"); break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY: strcpy(sPixel, "YUV422VYUY"); break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888: strcpy(sPixel, "ARGB8888"); break;
        case E_MI_SYS_PIXEL_FRAME_ABGR8888: strcpy(sPixel, "ABGR8888"); break;
        case E_MI_SYS_PIXEL_FRAME_BGRA8888: strcpy(sPixel, "BGRA8888"); break;
        case E_MI_SYS_PIXEL_FRAME_RGB565: strcpy(sPixel, "RGB565"); break;
        case E_MI_SYS_PIXEL_FRAME_ARGB1555: strcpy(sPixel, "ARGB1555"); break;
        case E_MI_SYS_PIXEL_FRAME_ARGB4444: strcpy(sPixel, "ARGB4444"); break;
        case E_MI_SYS_PIXEL_FRAME_I2: strcpy(sPixel, "I2"); break;
        case E_MI_SYS_PIXEL_FRAME_I4: strcpy(sPixel, "I4"); break;
        case E_MI_SYS_PIXEL_FRAME_I8: strcpy(sPixel, "I8"); break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422: strcpy(sPixel, "YUV422SP"); break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420: strcpy(sPixel, "YUV420SP"); break;
        case E_MI_SYS_PIXEL_FRAME_FORMAT_MAX: strcpy(sPixel, "MAX"); break;
        default:
            sprintf(sPixel, "%s_%s",
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_RG ? "RG" :
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_GR ? "GR" :
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_BG ? "BG" :
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_GB ? "GB" :
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_R0 ? "R0" :
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G0 ? "G0" :
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_B0 ? "B0" :
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G1 ? "G1" :
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G2 ? "G2" :
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_I0 ? "I0" :
                    (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G3 ? "G3" : "I1",
                    (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, 0)) ? "8BPP" :
                    (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, 0)) ? "10BPP" :
                    (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, 0)) ? "12BPP" :
                    (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, 0)) ? "14BPP" :
                    (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_MAX, 0)) ? "16BPP" :
                    (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_MAX, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_MAX, E_MI_SYS_PIXEL_BAYERID_MAX)) ? "MAX" : "ERROR");
            break;
    }
}

static MI_VIF_IMPL_ModRes_t g_stVifModRes;

static int g_threadPriority = 98;
module_param(g_threadPriority, int, 0644);
MODULE_PARM_DESC(g_threadPriority, "set vif work thread priority");

static bool g_bSupportIrq = 1;
module_param(g_bSupportIrq, bool, 0644);
MODULE_PARM_DESC(g_bSupportIrq, "0 (vif not support irq), 1 (vif support irq)");

static bool g_bFBCMode = 1;
static bool g_buseReset = 1;
module_param(g_bFBCMode, bool, 0644);
MODULE_PARM_DESC(g_bFBCMode, "0 (FBC OFF), 1 (FBC ON)");
module_param(g_buseReset, bool, 0644);
MODULE_PARM_DESC(g_buseReset, "0 use, 1 no use");

static int g_u32DevDebugLevel[MI_VIF_MAX_DEV_NUM];
static int g_u32DevNeedUsePipeId[MI_VIF_MAX_DEV_NUM] = {[0 ... MI_VIF_MAX_DEV_NUM - 1] = MI_VIF_PIPE_ID_AUTO};
static MI_U32 g_u32ParamNum = MI_VIF_MAX_DEV_NUM;
module_param_array(g_u32DevDebugLevel, int, &g_u32ParamNum, 0644);
MODULE_PARM_DESC(g_u32DevDebugLevel, "set vif dev debug level");
module_param_array(g_u32DevNeedUsePipeId, int, &g_u32ParamNum, 0644);
MODULE_PARM_DESC(g_u32DevNeedUsePipeId, "set vif dev need use pipeid");

#define MI_VIF_MAX_REWIND_CNT 100

static inline MI_S32 _MI_VIF_IMPL_AdjustFuncRewindStatus(MI_U32 *pu32RewindCnt, MI_BOOL *pbOverCnt)
{
    (*pu32RewindCnt)++;
    if (*pu32RewindCnt > MI_VIF_MAX_REWIND_CNT)
    {
        *pbOverCnt = TRUE;
        *pu32RewindCnt = 0;
        DBG_WRN(289, "rewind over cnt %d\n", MI_VIF_MAX_REWIND_CNT);
    }
    else
    {
        *pbOverCnt = FALSE;
    }

    return MI_SUCCESS;
}

static inline MI_U32 _MI_VIF_IMPL_GetDevIdGroupIdFromModuleDevId(MI_U32 u32ModuleDevID, MI_U32 *pu32GroupId,
                                                                 MI_U32 *pu32GroupDevId)
{
    *pu32GroupId = MI_VIF_GET_GROUPID(u32ModuleDevID);
    *pu32GroupDevId = MI_VIF_GET_DEVID_PER_GROUP(u32ModuleDevID);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VIF_IMPL_GetFreePipeId(MI_U32 u32DevId, MI_U32 *pu32VifPipe)
{
    MI_U32 u32GroupId = MI_VIF_GET_GROUPID(u32DevId), u32GroupDevId = MI_VIF_GET_DEVID_PER_GROUP(u32DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[u32GroupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[u32GroupDevId];
    MI_BOOL bFindPipeSuccess = FALSE;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32LowestPri = 0xffffffff;
    MI_U32 u32LowestPriPipeId = 0;

    if (pstDevRes->u8NeedUsePipeId == MI_VIF_PIPE_ID_AUTO)
    {
        MI_U8 u8PipeId = 0;

        for (u8PipeId = 0; u8PipeId < MI_VIF_MAX_PIPE_NUM; u8PipeId++)
        {
            MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[u8PipeId];

            if (pstPipeAttr->bUsed == FALSE && pstPipeAttr->u8CoreId == pstDevRes->u8CoreId)
            {
                if (pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                {
                    MI_VIF_IMPL_PipeAttr_t *pstHdrPipeAttr = NULL;

                    if (u8PipeId == MI_VIF_MAX_PIPE_NUM - 1)
                        continue;
                    pstHdrPipeAttr = &g_stVifModRes.stPipeAttr[u8PipeId + 1];
                    if (pstHdrPipeAttr->bUsed == TRUE || pstHdrPipeAttr->u8CoreId != pstPipeAttr->u8CoreId)
                        continue;
                }

                if (pstPipeAttr->u32Priority < u32LowestPri)
                {
                    if (pstPipeAttr->u8VifDevId == MI_VIF_DEV_ID_NONE || pstPipeAttr->u8VifDevId == u32DevId)
                    {
                        u32LowestPriPipeId = u8PipeId;
                        u32LowestPri = pstPipeAttr->u32Priority;
                        bFindPipeSuccess = TRUE;
                    }
                }
            }
        }

        if (bFindPipeSuccess == TRUE)
        {
            MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[u32LowestPriPipeId];

            pstPipeAttr->bUsed = TRUE;
            pstPipeAttr->u8VifDevId = u32DevId;
            *pu32VifPipe = u32LowestPriPipeId;
        }
        else
        {
            DBG_ERR(370, "VIF Dev%d, hdr %d find pipe fail \n", u32DevId, pstGroupRes->stGroupAttr.eHDRType);
            *pu32VifPipe = MI_VIF_PIPE_ID_AUTO;
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
    }
    else if (pstDevRes->u8NeedUsePipeId < MI_VIF_MAX_PIPE_NUM)
    {
        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[pstDevRes->u8NeedUsePipeId];

        if (pstPipeAttr->bUsed == TRUE)
        {
            DBG_ERR(380, "Dev%d, need use pipe %d, but have use by Dev%d \n", u32DevId, pstDevRes->u8NeedUsePipeId, pstPipeAttr->u8VifDevId);
            *pu32VifPipe = MI_VIF_PIPE_ID_AUTO;
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
        else
        {
            if (pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
            {
                if (pstDevRes->u8NeedUsePipeId < MI_VIF_MAX_PIPE_NUM - 1)
                {
                    MI_VIF_IMPL_PipeAttr_t *pstHdrPipeAttr = &g_stVifModRes.stPipeAttr[pstDevRes->u8NeedUsePipeId + 1];

                    if (pstHdrPipeAttr->bUsed == TRUE || pstHdrPipeAttr->u8CoreId != pstDevRes->u8CoreId)
                    {
                        DBG_ERR(394, "Dev%d, need use hdr pipe %d, but have use by Dev%d \n", u32DevId, pstDevRes->u8NeedUsePipeId + 1, pstHdrPipeAttr->u8VifDevId);
                        s32Ret = MI_ERR_VIF_INVALID_PARA;
                    }
                }
                else
                {
                    DBG_ERR(401, "Dev %d, need use pipe %d, hdr %d, can not find hdr pipe \n", u32DevId, pstDevRes->u8NeedUsePipeId, pstGroupRes->stGroupAttr.eHDRType);
                    s32Ret = MI_ERR_VIF_INVALID_PARA;
                }
            }

            pstPipeAttr->bUsed = TRUE;
            pstPipeAttr->u8VifDevId = u32DevId;
            *pu32VifPipe = pstDevRes->u8NeedUsePipeId;
        }
    }
    else
    {
        DBG_ERR(413, "VIF Dev%d, u8NeedUsePipeId %d over range %d \n", u32DevId, pstDevRes->u8NeedUsePipeId, MI_VIF_MAX_PIPE_NUM);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (s32Ret == MI_SUCCESS && pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
    {
        if (*pu32VifPipe == MI_VIF_MAX_PIPE_NUM - 1)
        {
            DBG_ERR(422, "vif Dev%d, hdr mode %d, get pipe %d err, retry \n", u32DevId, pstGroupRes->stGroupAttr.eHDRType, *pu32VifPipe);
            *pu32VifPipe = MI_VIF_PIPE_ID_AUTO;
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
        else
        {
            MI_U32 u32PipeHdr = *pu32VifPipe + 1;
            MI_VIF_IMPL_PipeAttr_t *pstPipeAttrHdr = &g_stVifModRes.stPipeAttr[u32PipeHdr];

            pstPipeAttrHdr->bUsed = TRUE;
            pstPipeAttrHdr->u8VifDevId = u32DevId;
            pstPipeAttrHdr->stPipePortCfg[0].u32Port_EN = TRUE;
            pstPipeAttrHdr->stPipecfg.u32PipeEnable = TRUE;
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_IMPL_CheckPixelSupport(MI_SYS_PixelFormat_e ePixel)
{
    if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
        || (ePixel >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE && ePixel <= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM))
        return MI_SUCCESS;

    return MI_ERR_VIF_INVALID_PARA;
}

#define MI_VIF_CHECK_PARA_RANGE(line, para, min, max, ret)                                     \
    do                                                                                         \
    {                                                                                          \
        if ((para) >= (max))                                                                   \
        {                                                                                      \
            DBG_ERR(line, "%d para too big! [%d %d]\n", para, min, max);                       \
            return ret;                                                                        \
        }                                                                                      \
    } while (0)

static inline MI_S32 _MI_VIF_IMPL_CheckGroupAttr(MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_CHECK_PARA_RANGE(460, pstGroupAttr->eIntfMode, 0, E_MI_VIF_MODE_MAX, E_MI_ERR_FAILED);
    MI_VIF_CHECK_PARA_RANGE(461, pstGroupAttr->eWorkMode, 0, E_MI_VIF_WORK_MODE_MAX, E_MI_ERR_FAILED);
    MI_VIF_CHECK_PARA_RANGE(463, pstGroupAttr->eClkEdge, 0, E_MI_VIF_CLK_EDGE_MAX, E_MI_ERR_FAILED);
    MI_VIF_CHECK_PARA_RANGE(465, pstGroupAttr->eHDRType, 0, E_MI_VIF_HDR_TYPE_MAX, E_MI_ERR_FAILED);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VIF_IMPL_CheckDevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_CHECK_PARA_RANGE(473, pstDevAttr->eField, 0, E_MI_SYS_FIELDTYPE_NUM, MI_ERR_VIF_INVALID_PARA);
    MI_VIF_CHECK_PARA_RANGE(475, pstDevAttr->bEnH2T1PMode, 0, 2, MI_ERR_VIF_INVALID_PARA);

    if (_MI_VIF_IMPL_CheckPixelSupport(pstDevAttr->eInputPixel) != MI_SUCCESS)
    {
        DBG_ERR(479, "Dev %d, inputpixel %d no support\n", DevId, pstDevAttr->eInputPixel);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (pstDevAttr->stInputRect.u16Width == 0 || pstDevAttr->stInputRect.u16Height == 0)
    {
        DBG_ERR(485, "Dev %d, input rect err (%d,%d,%d,%d)\n", DevId, pstDevAttr->stInputRect.u16X,
                pstDevAttr->stInputRect.u16Y, pstDevAttr->stInputRect.u16Width, pstDevAttr->stInputRect.u16Height);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if ((pstDevAttr->bEnH2T1PMode == TRUE || pstDevAttr->eField == E_MI_SYS_FIELDTYPE_BOTH)
        && pstDevAttr->eInputPixel != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
        && pstDevAttr->eInputPixel != E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        && pstDevAttr->eInputPixel != E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
        && pstDevAttr->eInputPixel != E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        DBG_ERR(496, "Dev %d, set bEnH2T1PMode %d, Field %d, inputpixel %d no suppot, bEnH2T1PMode/Field only support yuv in \n", DevId,
                pstDevAttr->bEnH2T1PMode, pstDevAttr->eField, pstDevAttr->eInputPixel);
        return MI_ERR_VIF_INVALID_PARA;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VIF_IMPL_CheckPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT u32PortId, MI_VIF_OutputPortAttr_t *pstAttr,
                                                MI_VIF_DevAttr_t *pstDevCfgAttr)
{
    MI_U32 u32InputW, u32InputH;

    MI_VIF_CHECK_PARA_RANGE(509, pstAttr->eFrameRate, 0, E_MI_VIF_FRAMERATE_MAX, MI_ERR_VIF_INVALID_PARA);

    if (_MI_VIF_IMPL_CheckPixelSupport(pstAttr->ePixFormat) != MI_SUCCESS)
    {
        DBG_ERR(513, "dev %d, port %d, outputpixel %d no support\n", DevId, u32PortId, pstAttr->ePixFormat);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (pstDevCfgAttr->bEnH2T1PMode == TRUE)
        u32InputW = pstDevCfgAttr->stInputRect.u16Width / 2;
    else
        u32InputW = pstDevCfgAttr->stInputRect.u16Width;

    u32InputH = pstDevCfgAttr->stInputRect.u16Height;
    if (pstAttr->stCapRect.u16Width < 2 || pstAttr->stCapRect.u16Height < 2)
    {
        DBG_ERR(529, "dev %d, port %d, cap w/h %dx%d invalid \n", DevId, u32PortId, pstAttr->stCapRect.u16Width,
                pstAttr->stCapRect.u16Height);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (pstDevCfgAttr->eField == E_MI_SYS_FIELDTYPE_BOTH)
    {
        if (u32PortId == 0)
        {
            pstAttr->ePixFormat = pstDevCfgAttr->eInputPixel;
        }
        else
        {
            DBG_ERR(542, "Dev%d Field is both, not support port1 out \n", DevId);
            return MI_ERR_VIF_INVALID_PARA;
        }
    }

    if (u32PortId == 0)
    {
        if (pstAttr->stCapRect.u16Height != u32InputH || pstAttr->stDestSize.u16Height != pstAttr->stCapRect.u16Height)
        {
            DBG_ERR(551, "dev%d Port 0 stCapRect.u32Height must equal stDestSize.u32Height!\n", DevId);
            return MI_ERR_VIF_INVALID_PARA;
        }

        if (pstAttr->stCapRect.u16Width != u32InputW || pstAttr->stCapRect.u16Width != pstAttr->stDestSize.u16Width)
        {
            DBG_ERR(557, "dev%d Port 0 stCapRect.u32Width must equal stDestSize.u32Width!\n", DevId);
            return MI_ERR_VIF_INVALID_PARA;
        }
    }
    else
    {
        if (u32InputW < pstAttr->stCapRect.u16X + pstAttr->stCapRect.u16Width
            || u32InputH < pstAttr->stCapRect.u16Y + pstAttr->stCapRect.u16Height)
        {
            DBG_ERR(566, "dev %d port%d, caprect(%d,%d,%d,%d) > srcwin(%dx%d)\n", DevId, u32PortId, pstAttr->stCapRect.u16X,
                    pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width, pstAttr->stCapRect.u16Height, u32InputW, u32InputH);
            pstAttr->stCapRect.u16X = 0;
            pstAttr->stCapRect.u16Y = 0;
            pstAttr->stCapRect.u16Width = u32InputW;
            pstAttr->stCapRect.u16Height = u32InputH;
            return MI_ERR_VIF_INVALID_PARA;
        }

        if (pstAttr->stDestSize.u16Width > pstAttr->stCapRect.u16Width)
        {
            DBG_ERR(578, "dev%d port 1 only support scaling down cap width %d, dest width %d!\n", DevId,
                    pstAttr->stCapRect.u16Width, pstAttr->stDestSize.u16Width);
            return MI_ERR_VIF_INVALID_PARA;
        }

        if (pstAttr->stCapRect.u16Height < pstAttr->stDestSize.u16Height)
        {
            DBG_ERR(585, "dev%d port 1 only support scaling down cap height %d, dest height %d!\n", DevId,
                    pstAttr->stCapRect.u16Height, pstAttr->stDestSize.u16Height);
            return MI_ERR_VIF_INVALID_PARA;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_PerformCallBackList(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_CallBackList_t *pstCallBackList)
{
    if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        struct CamOsListHead_t *pos;
        struct CamOsListHead_t *n;

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCallBackList->stCBListHead)
        {
            MI_VIF_IMPL_CallBackParam_t *pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_CallBackParam_t, stCallBackList);

            if (pstCallBackParam)
            {
                CamOsSpinLock(&pstCallBackList->stCBSpinLock);
                VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 609, "pfnCallBackFunc %p, data %llu \n",
                            pstCallBackParam->stCallBackParam.pfnCallBackFunc, pstCallBackParam->stCallBackParam.u64Data);
                pstCallBackParam->stCallBackParam.pfnCallBackFunc(pstCallBackParam->stCallBackParam.u64Data);
                CamOsSpinUnlock(&pstCallBackList->stCBSpinLock);
            }
        }
    }

    return MI_SUCCESS;
}

static inline void _MI_VIF_IMPL_FrameEndCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(pstDevRes->u32MainDevId);
        MI_VIF_DEV devIdInGroup = MI_VIF_GET_DEVID_PER_GROUP(pstDevRes->u32MainDevId);
        MI_VIF_IMPL_DevRes_t *pstMainDevRes = &g_stVifModRes.stGroupRes[groupId].stDevRes[devIdInGroup];

        mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, 0);
        _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMEEND]);
    }
}

static inline void _MI_VIF_IMPL_FrameStartCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;

    if (eType != E_VIF_EVENT_FRAME_START)
    {
        DBG_ERR(649, "VIF callback type %d, not frame start(%d) err \n", eType, E_VIF_EVENT_FRAME_START);
    }

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(pstDevRes->u32MainDevId);
        MI_VIF_DEV devIdInGroup = MI_VIF_GET_DEVID_PER_GROUP(pstDevRes->u32MainDevId);
        MI_VIF_IMPL_DevRes_t *pstMainDevRes = &g_stVifModRes.stGroupRes[groupId].stDevRes[devIdInGroup];

        pstDevRes->u32ISRNum++;
        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_ISR, 658, "DevId %d, isr num %d \n", pstDevRes->u8DevId, pstDevRes->u32ISRNum);
        mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, 0);
        _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMESTART]);
    }
}

static inline void _MI_VIF_IMPL_FrameLineCountCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_U64 time;

        VIF_GET_TIME_US(time);
        DBG_INFO(677, "callback ts %llu\n", time);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
        _MI_VIF_IMPL_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackList[E_MI_VIF_IRQ_LINEHIT]);
    }
}

static inline void _MI_VIF_IMPL_FifoFullCallback(MHal_VIF_DEV u32VifDev, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_U64 time;

        VIF_GET_TIME_US(time);
        DBG_INFO(696, "callback ts %llu\n", time);

        if (pstDevRes->stPortRes[0].stBindSetting.u32BindMode != E_MI_SYS_BIND_TYPE_REALTIME
            && g_buseReset)
        {
            g_stVifModRes.u16NeedVifResetCnt++;
            g_stVifModRes.u32RestVifDev = u32VifDev;
        }

        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
    }
}

static void _MI_VIF_IMPL_TimerFunc(long unsigned int data)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)data;

    if (pstDevRes && pstDevRes->bEnable)
    {
        pstDevRes->u32ISRNum++;
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
        if (pstDevRes->u32ISRNum < 6 || pstDevRes->bUseTimer == TRUE)
            CamOsTimerModify(&pstDevRes->vif_fake_isr, 10);
        else
            CamOsTimerDelete(&pstDevRes->vif_fake_isr);
    }
}

static inline void _MI_VIF_IMPL_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    struct file *fp;
    mm_segment_t fs;
    struct inode *inode;

    fp = filp_open((char *)pu8Name, O_RDWR | O_CREAT, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(742, "Open %s Faild  PTR_ERR_fp=%ld\n", pu8Name, PTR_ERR(fp));
        return;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);

    inode = file_inode(fp);
    u32Offset = inode->i_size;

    fp->f_op->llseek(fp, u32Offset, SEEK_SET);

    if (vfs_write(fp, (char *)pu8Buf, u32Len, &fp->f_pos) != u32Len)
    {
        DBG_ERR(756, "fwrite %s failed\n", pu8Name);
    }
    else
    {
        DBG_WRN(760, "dump file(%s) v1 ok ....[len:%d] offset %d\n", pu8Name, u32Len, u32Offset);
    }

    set_fs(fs);
    filp_close(fp, NULL);
}

static void _MI_VIF_IMPL_DumpFrame(MI_VIF_IMPL_DevRes_t *pDevCtx, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8 aName[128];
    MI_U64 u64Time = 0;
    MI_U8 *pBuffer = NULL;
    MI_U8 i = 0, u8Buffnum = 0;
    MI_U32 u32Stride = 0;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;
    MI_SYS_PixelFormat_e ePixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    MI_U32 u32BuffSize = 0;
    MI_PHY phyaddr = 0;
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(pDevCtx->u8DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_U32 u32PortIndex = 0;
    MI_SYS_BufInfo_t *pstBufInfo = NULL;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        MI_VIF_IMPL_PortDbgInfo_t *pstPortDebugInfo = &pDevCtx->stPortRes[u32PortIndex].stPortDbgInfo;

        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];
        if (!pstBufInfo || !pstPortDebugInfo->u32DumpCnt)
        {
            continue;
        }

        pstPortDebugInfo->u32DumpCnt--;

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            u32Stride = pstBufInfo->stFrameData.u32Stride[0];
            u16Width = pstBufInfo->stFrameData.u16Width;
            u16Height = pstBufInfo->stFrameData.u16Height;
            u32BuffSize = pstBufInfo->stFrameData.u32BufSize;
            ePixel = pstBufInfo->stFrameData.ePixelFormat;
            phyaddr = pstBufInfo->stFrameData.phyAddr[0];
            u8Buffnum = 1;
        }
        else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            u32Stride = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride[0];
            u16Width = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Width;
            u16Height = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
            u32BuffSize = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
            ePixel = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePixelFormat;
            phyaddr = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0];
            u8Buffnum = pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
        }

        for (i = 0; i < u8Buffnum; i++)
        {
            VIF_GET_TIME_US(u64Time);

            if (pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_OFF)
            {
                if (pstPortDebugInfo->u32DumpCnt)
                {
                    sprintf((char *)aName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride);
                }
                else
                {
                    sprintf((char *)aName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_%llu.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride, u64Time);
                }

                pBuffer = (MI_U8 *)mi_sys_Vmap(phyaddr, u32BuffSize, FALSE);
                _MI_VIF_IMPL_DebugWriteFile(aName, pBuffer, u32BuffSize, 0);
                mi_sys_UnVmap(pBuffer);
            }
            else
            {
                MI_U32 u32Size = u32Stride * pDevCtx->stPortRes[u32PortIndex].stOutputPortAttr.stCapRect.u16Height;

                u16Height = u16Height / 2;
                if (pstPortDebugInfo->u32DumpCnt)
                {
                    sprintf((char *)aName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr1.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride);
                }
                else
                {
                    sprintf((char *)aName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr1_%llu.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride, u64Time);
                }

                pBuffer = (MI_U8 *)mi_sys_Vmap(phyaddr, u32BuffSize, FALSE);
                _MI_VIF_IMPL_DebugWriteFile(aName, pBuffer, u32Size, 0);
                mi_sys_UnVmap(pBuffer);

                if (pstPortDebugInfo->u32DumpCnt)
                {
                    sprintf((char *)aName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr2.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride);
                }
                else
                {
                    sprintf((char *)aName, "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr2_%llu.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride, u64Time);
                }

                pBuffer = (MI_U8 *)mi_sys_Vmap(phyaddr + u32Size, u32Size, FALSE);
                _MI_VIF_IMPL_DebugWriteFile(aName, pBuffer, u32Size, 0);
                mi_sys_UnVmap(pBuffer);
            }
        }
    }
}

static inline void _MI_VIF_IMPL_DebugGetBufCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32PortIndex = 0;
    MI_U64 u64PtsInterVal = 0;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL)
        {
            MI_VIF_IMPL_PortDbgInfo_t *pstPortDebugInfo = &pstDevRes->stPortRes[u32PortIndex].stPortDbgInfo;

            pstPortDebugInfo->u32FinishCnt++;
            if (pstPortDebugInfo->u32FinishCnt == 1)
            {
                mi_sys_RecodeTimeStamp(897, "VIF_FirstFrameDone");
            }

            pstPortDebugInfo->u32FrameCntpers++;
            VIF_GET_TIME_US(pstPortDebugInfo->u64DoneFramePts);
            if (CamOsJiffiesDiff(pstPortDebugInfo->u64PerFramePts, pstPortDebugInfo->u64DoneFramePts) > 1000000)
            {
                u64PtsInterVal = pstPortDebugInfo->u64DoneFramePts - pstPortDebugInfo->u64PerFramePts;
                pstPortDebugInfo->u64PerFramePts = pstPortDebugInfo->u64DoneFramePts;
                pstPortDebugInfo->u8PortFps = pstPortDebugInfo->u32FrameCntpers * 1000000 / u64PtsInterVal;
                pstPortDebugInfo->u8FloatFps =
                    (pstPortDebugInfo->u32FrameCntpers * 1000000 - pstPortDebugInfo->u8PortFps * u64PtsInterVal) * 100
                    / u64PtsInterVal;
                pstPortDebugInfo->u32FrameCntpers = 0;

                if (pstPortDebugInfo->u8PortFps * 1000 + pstPortDebugInfo->u8FloatFps
                    < pstPortDebugInfo->u8FpsTh * 1000 + pstPortDebugInfo->u8FpsFloatTh)
                {
                    DBG_WRN(919, "chn%d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstOutputTask->u32ChnId,
                            u32PortIndex, pstPortDebugInfo->u8PortFps, pstPortDebugInfo->u8FloatFps,
                            pstPortDebugInfo->u8FpsTh, pstPortDebugInfo->u8FpsFloatTh);
                }
            }
        }
    }
}

static inline MI_S32 _MI_VIF_IMPL_TransPixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId,
                                                            MI_SYS_DataPrecision_e *peBitMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eSysPixelFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE)
    {
        *peBitMode = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
        *peBayerId = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;
    }
    else
    {
        DBG_ERR(934, "sys Pixel %d err\n", eSysPixelFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_IMPL_TransMIPixelFormatToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode,
                                                           MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eBayerId)
    {
        case E_MI_SYS_PIXEL_BAYERID_RG:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG;
            break;
        case E_MI_SYS_PIXEL_BAYERID_GR:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_GR;
            break;
        case E_MI_SYS_PIXEL_BAYERID_BG:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_BG;
            break;
        case E_MI_SYS_PIXEL_BAYERID_GB:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_GB;
            break;
        case E_MI_SYS_PIXEL_RGBIR_R0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_R0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_B0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_B0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G1:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G1;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G2:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G2;
            break;
        case E_MI_SYS_PIXEL_RGBIR_I0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_I0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G3:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G3;
            break;
        case E_MI_SYS_PIXEL_RGBIR_I1:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_I1;
            break;
        default:
            DBG_ERR(987, "sys pixel format %d err\n", eBayerId);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
            break;
    }

    switch (eBitMode)
    {
        case E_MI_SYS_DATA_PRECISION_8BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_8BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_10BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_10BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_12BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_12BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_14BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_14BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_16BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
            break;
        default:
            DBG_ERR(1010, "sys eBitMode %d err\n", eBitMode);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_TransPixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel,
                                                  MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *peMhalPixel = (MHalPixelFormat_e)eSysPixelFormat;
        *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
    }
    else
    {
        s32Ret = _MI_VIF_IMPL_TransPixelFormatToBayerId(eSysPixelFormat, &eBayerId, &eBitMode);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1037, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
        }

        s32Ret = _MI_VIF_IMPL_TransMIPixelFormatToMhal(eBayerId, eBitMode, peMhalPixel, peMhalPre);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1043, "Trans bayerid %d, bitmode %d To mhal Fail\n", eBayerId, eBitMode);
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_IMPL_PipeCfg(MI_U32 u32DevId)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(u32DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(u32DevId);
    MI_VIF_IMPL_GroupRes_t *pstVifGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstVifGroupRes->stDevRes[devIdPerGroup];
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstDevRes->u32PipeId >= MI_VIF_MAX_PIPE_NUM)
    {
        CamOsMutexLock(&g_stVifModRes.stMutex);
        if (_MI_VIF_IMPL_GetFreePipeId(u32DevId, &pstDevRes->u32PipeId) != MI_SUCCESS)
        {
            DBG_ERR(1064, "Dev %d, getfree pipeid fail \n", u32DevId);
            s32Ret = -1;
        }
        CamOsMutexUnlock(&g_stVifModRes.stMutex);
    }

    if (pstDevRes->u32PipeId < MI_VIF_MAX_PIPE_NUM)
    {
        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[pstDevRes->u32PipeId];
        MHal_VIF_PipeCfg_t *pstPipeCfg = &pstPipeAttr->stPipecfg;

        if (pstPipeCfg->u32PipeEnable == FALSE)
        {
            pstPipeCfg->u32H_DNSample_EN = pstDevRes->stDevAttr.bEnH2T1PMode;
            pstPipeCfg->u32PipeEnable = TRUE;
            DBG_KMSG(1079, "u32DevId %d, pipe %d, MHal_VIF_PipeSetConfig H_DNSample_EN %d, PipeEnable %d \n", u32DevId,
                     pstDevRes->u32PipeId, pstPipeCfg->u32H_DNSample_EN, pstPipeCfg->u32PipeEnable);
            s32Ret = MHal_VIF_PipeSetConfig(u32DevId, pstDevRes->u32PipeId, pstPipeCfg);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1085, "u32DevId %d, MHal_VIF_PipeSetConfig ret %d, fail \n", u32DevId, s32Ret);
                pstPipeAttr->u8VifDevId = MI_VIF_DEV_ID_NONE;
                pstPipeAttr->bUsed = FALSE;
                pstDevRes->u32PipeId = MI_VIF_PIPE_ID_AUTO;
                pstPipeCfg->u32PipeEnable = FALSE;
            }
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_IMPL_PortCfg(MI_U32 u32DevId, MI_U32 u32PortId)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(u32DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(u32DevId);
    MI_VIF_IMPL_GroupRes_t *pstVifGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstVifGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32PortId];
    MHal_VIF_WorkMode_e eVifWorkMode =
        (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME) ? E_MHAL_VIF_WORK_MODE_REALTIME : E_MHAL_VIF_WORK_MODE_FRAMEMODE;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstDevRes->u32PipeId < MI_VIF_MAX_PIPE_NUM)
    {
        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[pstDevRes->u32PipeId];
        MHal_VIF_PortCfg_t *pstPipePortCfg = &pstPipeAttr->stPipePortCfg[u32PortId];

        if (pstPortRes->bEnable == TRUE)
        {
            if (pstPipePortCfg->u32Port_EN == FALSE)
            {
                MI_BOOL bVifMask = FALSE;

                MHal_VIF_GetInputMask(u32DevId, &bVifMask);
                if (bVifMask == FALSE)
                {
                    DBG_KMSG(1127, "MHal_VIF_InputMask:vif u32DevId %d  TRUE\n", u32DevId);
                    if (MHal_VIF_InputMask(u32DevId, TRUE) != MI_SUCCESS)
                        DBG_ERR(1130, "vif u32DevId %d, mask fail\n", u32DevId);
                }
                MHal_VIF_GetInputMask(u32DevId, &bVifMask);

                pstPipePortCfg->eWorkMode = eVifWorkMode;
                pstPipePortCfg->u32DmaFbcEnable = pstPortRes->stMhalPortCfg.u32DmaFbcEnable;
                pstPipePortCfg->u32Port_EN = TRUE;
                pstPipePortCfg->eOutPixFormat = pstPortRes->eMhalPixFormat;
                memcpy(&pstPipePortCfg->stInputCropWind, &pstPortRes->stOutputPortAttr.stCapRect, sizeof(MHalWindowRect_t));
                pstPipePortCfg->u32OutputWidth = pstPortRes->stOutputPortAttr.stDestSize.u16Width;
                if (pstDevRes->stDevAttr.eField == E_MI_SYS_FIELDTYPE_BOTH)
                {
                    pstPipePortCfg->u32OutputHeight = pstPortRes->stOutputPortAttr.stDestSize.u16Height >> 1;
                    pstPipePortCfg->stInputCropWind.u16Height = pstPipePortCfg->stInputCropWind.u16Height >> 1;
                    pstPipePortCfg->u32FieldCombine_En = TRUE;
                }
                else
                {
                    pstPipePortCfg->u32OutputHeight = pstPortRes->stOutputPortAttr.stDestSize.u16Height;
                    pstPipePortCfg->u32FieldCombine_En = FALSE;
                }

                DBG_KMSG(1155, "u32DevId%d pipe %d, port %d, MHal_VIF_PortSetConfig crop(%d,%d,%d,%d), out(%dx%d), pixel %d, fbcen %d, portworkmode %d,FieldCombine %d\n",
                         u32DevId, pstDevRes->u32PipeId, u32PortId, pstPipePortCfg->stInputCropWind.u16X, pstPipePortCfg->stInputCropWind.u16Y,
                         pstPipePortCfg->stInputCropWind.u16Width, pstPipePortCfg->stInputCropWind.u16Height, pstPipePortCfg->u32OutputWidth,
                         pstPipePortCfg->u32OutputHeight, pstPipePortCfg->eOutPixFormat, pstPipePortCfg->u32DmaFbcEnable, pstPipePortCfg->eWorkMode,
                         pstPipePortCfg->u32FieldCombine_En);

                s32Ret = MHal_VIF_PortSetConfig(pstDevRes->u32PipeId, u32PortId, pstPipePortCfg);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(1167, "u32DevId %d, port %d MHal_VIF_PortSetConfig ret %d, fail \n", u32DevId, u32PortId, s32Ret);
                    pstPortRes->bEnable = FALSE;
                    s32Ret = -1;
                }

                if (bVifMask == TRUE)
                {
                    pstDevRes->bNeedVifUnmask = TRUE;
                }
            }
            else if (pstPipePortCfg->eWorkMode != eVifWorkMode)
            {
                DBG_WRN(1179, "u32DevId%d port%d workmode change, before %d, now %d no support\n", u32DevId, u32PortId, pstPipePortCfg->eWorkMode, eVifWorkMode);
            }
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_Unmask(MI_U32 u32DevId)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(u32DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(u32DevId);
    MI_VIF_IMPL_GroupRes_t *pstVifGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstVifGroupRes->stDevRes[devIdPerGroup];
    MI_S32 s32Ret = -1;
    MI_BOOL bVifMask = FALSE;

    if (pstDevRes->bNeedVifUnmask == TRUE)
    {
        if (g_stVifModRes.bAllPipeNeedUnmaskTogether == TRUE)
        {
            MI_U8 u8GroupId = 0;
            MI_U8 u8DevId = 0;
            MI_U8 u8PortId = 0;
            MI_BOOL bHavePortNoEnable = FALSE;

            for (u8GroupId = 0; u8GroupId < MI_VIF_MAX_GROUP_NUM; u8GroupId++)
            {
                for (u8DevId = 0; u8DevId < MI_VIF_MAX_GROUP_DEV_NUM; u8DevId++)
                {
                    for (u8PortId = 0; u8PortId < MI_VIF_MAX_PORT_NUM; u8PortId++)
                    {
                        MI_VIF_IMPL_PortRes_t *pstPortRes = &g_stVifModRes.stGroupRes[u8GroupId].stDevRes[u8DevId].stPortRes[u8PortId];
                        MI_U32 u32PipeId = g_stVifModRes.stGroupRes[u8GroupId].stDevRes[u8DevId].u32PipeId;

                        if (pstPortRes->bEnable == TRUE)
                        {
                            if (u32PipeId < MI_VIF_MAX_PIPE_NUM)
                            {
                                MHal_VIF_PortCfg_t *pstPipePortCfg = &g_stVifModRes.stPipeAttr[u32PipeId].stPipePortCfg[u8PortId];

                                if (pstPipePortCfg->u32Port_EN == 0)
                                {
                                    bHavePortNoEnable = TRUE;
                                }
                            }
                            else
                            {
                                bHavePortNoEnable = TRUE;
                            }
                        }
                    }
                }
            }

            if (!bHavePortNoEnable)
            {
                for (u8GroupId = 0; u8GroupId < MI_VIF_MAX_GROUP_NUM; u8GroupId++)
                {
                    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[u8GroupId];

                    for (u8DevId = 0; u8DevId < MI_VIF_MAX_GROUP_DEV_NUM; u8DevId++)
                    {
                        MI_U32 u32MhalDevId = u8GroupId * MI_VIF_MAX_GROUP_DEV_NUM + u8DevId;
                        MI_U32 u32PipeId = pstGroupRes->stDevRes[u8DevId].u32PipeId;

                        if (u32PipeId < MI_VIF_MAX_PIPE_NUM)
                        {
                            MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[u32PipeId];
                            MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[u8DevId];

                            if (pstPipeAttr->stPipecfg.u32PipeEnable == TRUE && pstDevRes->bNeedVifUnmask == TRUE)
                            {
                                MHal_VIF_GetInputMask(u32MhalDevId, &bVifMask);

                                if (bVifMask == TRUE)
                                {
                                    DBG_KMSG(1258, "MHal_VIF_InputMask:vif u32DevId %d  FALSE\n", u32MhalDevId);
                                    if (MI_SUCCESS != MHal_VIF_InputMask(u32MhalDevId, FALSE))
                                    {
                                        DBG_ERR(1262, "vif u32DevId %d, unmask fail\n", u32MhalDevId);
                                    }
                                    else
                                    {
                                        pstDevRes->bNeedVifUnmask = FALSE;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        else
        {
            MHal_VIF_GetInputMask(u32DevId, &bVifMask);

            if (bVifMask == TRUE)
            {
                DBG_KMSG(1284, "MHal_VIF_InputMask:vif u32DevId %d  FALSE\n", u32DevId);
                if (MI_SUCCESS != MHal_VIF_InputMask(u32DevId, FALSE))
                {
                    DBG_ERR(1287, "vif chn %d, unmask fail\n", u32DevId);
                    return s32Ret;
                }

                pstDevRes->bNeedVifUnmask = FALSE;
            }
        }

        s32Ret = MI_SUCCESS;
    }

    return s32Ret;
}

static MI_BOOL _MI_VIF_IMPL_RealtimePeerReady(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    MI_U64 u64SidebandMsg = 0;

    if (pstBufInfo == NULL || pstBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME
        || pstBufInfo->stFrameData.ePhylayoutType != REALTIME_FRAME_DATA)
    {
        return TRUE;
    }

    mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstOutputTask->u32ChnId, 0, 0, &u64SidebandMsg);

    return ((u64SidebandMsg >> 61) == 4 && (u64SidebandMsg & 1)) ? TRUE : FALSE;
}

static mi_sys_TaskStatus_e _MI_VIF_IMPL_EnqueueOutputTaskDev(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                             void *pUsrData)
{
    MI_U32 u32PortIndex = 0;
    MI_VIF_GROUP groupId = 0;
    MI_U32 u32BufCnt = 0;
    MI_U8 u8DevId = 0;
    MI_U8 u8BufferId = 0;
    MI_BOOL bHasBuff = FALSE;
    MI_VIF_DEV devIdPerGroup = 0;
    MI_BOOL bAllFrameRateCtl = TRUE;
    mi_sys_TaskStatus_e eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;

    if (pstDevRes == NULL)
    {
        DBG_ERR(1321, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstGroupRes = &g_stVifModRes.stGroupRes[MI_VIF_GET_GROUPID(pstDevRes->u8DevId)];
    devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(pstDevRes->u8DevId);

    pstDevRes->u32EnqueCnt++;
    VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 1330, "flow dev %d, enquecnt %d \n", pstDevRes->u8DevId, pstDevRes->u32EnqueCnt);

    if (pstOutputTask == NULL)
    {
        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1335, "dev %d, output task null \n", pstDevRes->u8DevId);
        return E_MI_SYS_TASK_RETRY_LATER;
    }

    pstDevRes->u32AsyncLastIsrNum = pstDevRes->u32ISRNum;

    MI_VIF_DEV_DOWN_READ(1341, pstDevRes);

    if (pstDevRes->bEnable == FALSE)
    {
        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1346, "dev %d enable %d \n", pstDevRes->u8DevId, pstDevRes->bEnable);
        goto EXIT;
    }

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32PortIndex];

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL)
        {
            bHasBuff = TRUE;
        }
        else if (pstPortRes->bEnable == TRUE)
        {
            pstPortRes->stPortDbgInfo.u32GetFailCount++;
            bAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex];
        }

        if (pstPortRes->stBindSetting.u32BindMode != 0 && pstPortRes->bFrc == FALSE)
        {
            pstPortRes->bFrc = pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex];
        }
    }

    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_stVifModRes.stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32 u32SubDevId = groupId * MI_VIF_MAX_GROUP_DEV_NUM + devIdPerGroup;
        MI_BOOL bWrokAroundUnMask = TRUE;

        if (!(pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << groupId)))
            continue;

        if (_MI_VIF_IMPL_PipeCfg(u32SubDevId) != MI_SUCCESS)
        {
            DBG_ERR(1389, "dev %d,pipeport cfg fail, retry later \n", u8DevId);
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto EXIT;
        }

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[u32PortIndex];
            MI_VIF_IMPL_PortRes_t *pstMainDevPortRes = &pstDevRes->stPortRes[u32PortIndex];
            MI_U16 u16BuffWidth = 0;
            MI_U16 u16Buffheight = 0;
            MI_U16 u16BuffStride[3] = {0};
            MI_PHY phyAddr[3] = {0};
            MI_U32 u32BufferSize = 0;
            MI_SYS_PixelFormat_e eBuffPixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            MHal_VIF_RingBufElm_t stFbInfo;
            MHal_VIF_WorkMode_e eVifWorkMode =
                (pstMainDevPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME) ? E_MHAL_VIF_WORK_MODE_REALTIME : E_MHAL_VIF_WORK_MODE_FRAMEMODE;
            MS_S32 s32MhalRet = 0;

            memset(&stFbInfo, 0, sizeof(MHal_VIF_RingBufElm_t));

            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL)
            {
                MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];

                if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    u16BuffWidth = pstBufInfo->stFrameData.u16Width;
                    if (eVifWorkMode != E_MHAL_VIF_WORK_MODE_REALTIME
                        && pstSubGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                    {
                        u16Buffheight = pstBufInfo->stFrameData.u16Height - pstSubDevPortRes->u32OutputExtHeight * 2;
                    }
                    else
                    {
                        u16Buffheight = pstBufInfo->stFrameData.u16Height - pstSubDevPortRes->u32OutputExtHeight;
                    }
                    u16BuffStride[0] = pstBufInfo->stFrameData.u32Stride[0];
                    u16BuffStride[1] = pstBufInfo->stFrameData.u32Stride[1];
                    phyAddr[0] = pstBufInfo->stFrameData.phyAddr[0];
                    phyAddr[1] = pstBufInfo->stFrameData.phyAddr[1];
                    eBuffPixel = pstBufInfo->stFrameData.ePixelFormat;

                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16X = 0;
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16Y = 0;
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16Width = u16BuffWidth;
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16Height = u16Buffheight;
                }
                else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
                {
                    u16BuffWidth = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Width;
                    if (eVifWorkMode != E_MHAL_VIF_WORK_MODE_REALTIME
                        && pstSubGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                    {
                        u16Buffheight = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Height - pstSubDevPortRes->u32OutputExtHeight * 2;
                    }
                    else
                    {
                        u16Buffheight = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Height - pstSubDevPortRes->u32OutputExtHeight;
                    }
                    u16BuffStride[0] = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Stride[0];
                    u16BuffStride[1] = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Stride[1];
                    phyAddr[0] = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferId].phyAddr[0];
                    phyAddr[1] = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferId].phyAddr[1];
                    eBuffPixel = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferId].ePixelFormat;
                }

                u32BufferSize = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u32BufSize;

                if (eVifWorkMode != E_MHAL_VIF_WORK_MODE_REALTIME
                    && pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                {
                    if (pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Height != (u16Buffheight >> 1))
                    {
                        DBG_WRN(1491, "Dev%d, port %d HDR FRAME mode Invalid output buffer height config %d, buff %d !!!\n", pstSubDevRes->u8DevId,
                                u32PortIndex, pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Height, u16Buffheight);
                        if (u32PortIndex == 0)
                        {
                            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                            goto EXIT;
                        }
                        pstOutputTask->bRewindOutputPortBuf[u32PortIndex] = TRUE;
                        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
                        goto EXIT;
                    }
                }
                else
                {
                    if (pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Height != u16Buffheight)
                    {
                        DBG_WRN(1508, "Dev%d, port %d Invalid output buffer height config %d, buff %d!!!\n", pstSubDevRes->u8DevId, u32PortIndex,
                                pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Height, u16Buffheight);
                        if (u32PortIndex == 0)
                        {
                            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                            goto EXIT;
                        }
                        pstOutputTask->bRewindOutputPortBuf[u32PortIndex] = TRUE;
                        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
                        goto EXIT;
                    }
                }

                if (pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Width != u16BuffWidth
                    || pstSubDevPortRes->stOutputPortAttr.ePixFormat != eBuffPixel)
                {
                    DBG_WRN(1526, "Dev%d, port %d Invalid output buffer width/height for VIF output buf!!!\n", pstSubDevRes->u8DevId, u32PortIndex);
                    if (u32PortIndex == 0)
                    {
                        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                        goto EXIT;
                    }
                    pstOutputTask->bRewindOutputPortBuf[u32PortIndex] = TRUE;
                    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
                    goto EXIT;
                }
            }

            if (_MI_VIF_IMPL_PortCfg(u32SubDevId, u32PortIndex) != MI_SUCCESS)
            {
                DBG_ERR(1543, "dev %d, port cfg fail, retry later \n", u8DevId);
                if (u32PortIndex == 0)
                {
                    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                    goto EXIT;
                }
                pstOutputTask->bRewindOutputPortBuf[u32PortIndex] = TRUE;
                eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
                goto EXIT;
            }

            if (pstDevRes->bNeedVifUnmask == TRUE && _MI_VIF_IMPL_RealtimePeerReady(pstDevRes, pstOutputTask) != TRUE)
            {
                VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1594, "dev %d, realtime peer has not enqueued \n", pstDevRes->u8DevId);
                if (u32PortIndex == 0)
                {
                    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                    goto EXIT;
                }
                pstOutputTask->bRewindOutputPortBuf[u32PortIndex] = TRUE;
                eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
                goto EXIT;
            }

            if (eVifWorkMode != E_MHAL_VIF_WORK_MODE_REALTIME
                && pstSubDevPortRes->bEnable == TRUE
                && (phyAddr[0] != 0
                    || (pstSubDevPortRes->stBindModeInfo.eModId < E_MI_MODULE_ID_MAX
                        && pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex] == TRUE)))
            {
                stFbInfo.u64PhyAddr[0] = phyAddr[0];
                stFbInfo.u64PhyAddr[1] = phyAddr[1];
                stFbInfo.u32Stride[0] = u16BuffStride[0];
                stFbInfo.u32Stride[1] = u16BuffStride[1];
                stFbInfo.nCropX = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16X;
                stFbInfo.nCropY = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16Y;
                stFbInfo.nCropW = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16Width;
                stFbInfo.nCropH = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16Height;
                stFbInfo.nMiPriv = (u32)pstOutputTask->pastOutputPortBufInfo[u32PortIndex];
                stFbInfo.nStatus = E_VIF_BUF_INVALID;
                stFbInfo.ePixelFormat = pstSubDevPortRes->eMhalPixFormat;
                stFbInfo.eDataPrec = pstSubDevPortRes->eMhalDataPrec;
                stFbInfo.eFieldType = pstSubDevRes->stDevAttr.eField;

                if (phyAddr[0] == 0)
                {
                    pstSubDevPortRes->u64Addr0Cnt++;
                }

                VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 1593,
                            "MHal_VIF_QueueFrameBuffer:DevID %d, port %d, crop(%d,%d,%d,%d),status %d, eFieldType %d, ePixelFormat %d, eDataPrec %d, MiPriv %x, fbaddr %llx, bFrc %d, bEraseBuffer %d\n",
                            u32SubDevId, u32PortIndex, stFbInfo.nCropX, stFbInfo.nCropY, stFbInfo.nCropW, stFbInfo.nCropH, stFbInfo.nStatus,
                            stFbInfo.eFieldType, stFbInfo.ePixelFormat, stFbInfo.eDataPrec, stFbInfo.nMiPriv, stFbInfo.u64PhyAddr[0],
                            pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex], pstSubDevPortRes->stPortDbgInfo.bEraseBuffer);

                if (pstSubDevPortRes->stPortDbgInfo.bEraseBuffer == TRUE && phyAddr[0] != 0 && u32BufferSize != 0)
                {
                    void *pbuffer = NULL;

                    pbuffer = mi_sys_Vmap(phyAddr[0], u32BufferSize, FALSE);
                    if (pbuffer != NULL)
                    {
                        memset(pbuffer, 0, u32BufferSize);
                        mi_sys_UnVmap(pbuffer);
                    }
                }

                s32MhalRet = MHal_VIF_QueueFrameBuffer(u32SubDevId, u32PortIndex, &stFbInfo);
                if (s32MhalRet != MI_SUCCESS)
                {
                    DBG_WRN(1618, "MHal_VIF_QueueFrameBuffer s32MhalRet %d, chn%d port %d\n", s32MhalRet, u32SubDevId, u32PortIndex);
                    if (u32PortIndex == 0)
                    {
                        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
                        goto EXIT;
                    }
                    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
                    goto EXIT;
                }
            }

            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL && pstDevRes->u8DevId == u32SubDevId)
            {
                CamOsAtomicIncReturn(&pstMainDevPortRes->stAtomTask);
            }

            if (pstSubDevPortRes->bEnable == TRUE && CamOsAtomicRead(&pstSubDevPortRes->stAtomTask) < 2)
            {
                bWrokAroundUnMask = FALSE;
            }
        }

        if (pstSubDevRes->bNeedVifUnmask == TRUE && bWrokAroundUnMask == TRUE)
        {
            _MI_VIF_IMPL_Unmask(u32SubDevId);
        }

        u8BufferId++;
        u32BufCnt++;

        if (u8BufferId >= MI_VIF_MAX_BUFFER_NUM)
        {
            DBG_WRN(1653, "bufferid %d max %d \n", u8BufferId, MI_VIF_MAX_BUFFER_NUM);
            u8BufferId = 0;
        }
    }

    if (pstGroupRes->u32GroupMapCnt != u32BufCnt)
    {
        DBG_WRN(1660, "u32GroupMapCnt %d, BufCnt %d \n", pstGroupRes->u32GroupMapCnt, u32BufCnt);
    }

    if (bHasBuff == FALSE)
    {
        if (bAllFrameRateCtl == TRUE)
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        else
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1674, "dev %d getbuff allbuffer fail \n", pstDevRes->u8DevId);
        goto EXIT;
    }

    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    MI_VIF_DEV_UP_READ(1683, pstDevRes);

    if (bHasBuff == FALSE && eEnqueueOutputTaskStatus != E_MI_SYS_TASK_RETRY_LATER)
    {
        MI_BOOL bOverCnt = FALSE;

        _MI_VIF_IMPL_AdjustFuncRewindStatus(&pstDevRes->u32RewindCnt, &bOverCnt);
        if (bOverCnt == TRUE)
        {
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            DBG_WRN(1692, "Dev %d, force sleep \n", pstDevRes->u8DevId);
        }
    }
    else
    {
        pstDevRes->u32RewindCnt = 0;
    }

    if (eEnqueueOutputTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        pstDevRes->u32EnqRunCnt++;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->u32EnqRunCnt;
    }

    VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 1706, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eEnqueueOutputTaskStatus);

    return eEnqueueOutputTaskStatus;
}

static MI_S32 _MI_VIF_IMPL_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_S32 s32Ret = MI_ERR_VIF_NOT_SUPPORT;

    if (pstDevRes == NULL)
    {
        DBG_ERR(1719, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDevRes->u32BarrierCnt++;
    MI_VIF_DEV_DOWN_READ(1724, pstDevRes);
    if (pstDevRes->bEnable)
    {
        s32Ret = MI_SUCCESS;
    }
    MI_VIF_DEV_UP_READ(1732, pstDevRes);

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VIF_IMPL_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                                 mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                                 MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_U32 u32PortIndex = 0;
    MS_S32 s32MhalRet = MI_SUCCESS;
    MI_U8 u8BufferID = 0;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_BOOL bPortHaveFrameMode = FALSE;
    MI_U32 u32WaitFrameDoneCntPerTask = 0, u32FrameDoneCnt = 0, u32DequeFrameCnt = 0;
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(pstDevRes->u8DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(pstDevRes->u8DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_BOOL bNeedDrop = FALSE;

    pstDevRes->u32CheckCnt++;
    MI_VIF_DEV_DOWN_READ(1754, pstDevRes);

    VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 1758, "flow dev %d, checkcnt %d \n", pstDevRes->u8DevId,
                pstDevRes->u32CheckCnt);

    if (g_stVifModRes.u16NeedVifResetCnt > 0 && g_stVifModRes.u32RestVifDev == pstDevRes->u8DevId)
    {
        CamOsMutexLock(&g_stVifModRes.stMutex);
        if (g_stVifModRes.u16NeedVifResetCnt > 0)
        {
            MI_VIF_DEV u32VifDev;

            for (u32VifDev = 0; u32VifDev < MI_VIF_MAX_DEV_NUM; u32VifDev++)
            {
                MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(u32VifDev);
                MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(u32VifDev);
                MI_VIF_IMPL_DevRes_t *pstDevRes = &g_stVifModRes.stGroupRes[groupId].stDevRes[devIdPerGroup];

                if (pstDevRes->bEnable == TRUE)
                {
                    DBG_WRN(1774, "recovery set vif %d mask\n", u32VifDev);
                    MHal_VIF_InputMask(u32VifDev, TRUE);
                }
            }

            MHal_VIF_DevReset(g_stVifModRes.u32RestVifDev, E_VIF_RESET_FIFO_WDMA_GROUP);

            for (u32VifDev = 0; u32VifDev < MI_VIF_MAX_DEV_NUM; u32VifDev++)
            {
                MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(u32VifDev);
                MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(u32VifDev);
                MI_VIF_IMPL_DevRes_t *pstDevRes = &g_stVifModRes.stGroupRes[groupId].stDevRes[devIdPerGroup];
                MI_BOOL bAllPortEn = FALSE;

                for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
                {
                    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32PortIndex];

                    if (pstDevRes->u32PipeId < MI_VIF_MAX_PIPE_NUM)
                    {
                        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[pstDevRes->u32PipeId];
                        MHal_VIF_PortCfg_t *pstPipePortCfg = &pstPipeAttr->stPipePortCfg[u32PortIndex];

                        if (pstPortRes->bEnable == TRUE)
                        {
                            if (pstPipePortCfg->u32Port_EN)
                            {
                                bAllPortEn = TRUE;
                            }
                            else
                            {
                                bAllPortEn = FALSE;
                                break;
                            }
                        }
                    }
                    else
                    {
                        bAllPortEn = FALSE;
                        break;
                    }
                }

                if (pstDevRes->bEnable == TRUE && bAllPortEn == TRUE)
                {
                    DBG_WRN(1813, "recovery set vif %d unmask\n", u32VifDev);
                    MHal_VIF_InputMask(u32VifDev, FALSE);
                }
            }

            DBG_WRN(1817, "recovery set vif 0,4 fifo, taskchn%d, reset cnt %d\n", pstOutputTask->u32ChnId,
                    g_stVifModRes.u16NeedVifResetCnt);
            g_stVifModRes.u16NeedVifResetCnt--;
        }
        eStatus = E_MI_SYS_TASK_RUNING;
        CamOsMutexUnlock(&g_stVifModRes.stMutex);
        goto EXIT;
    }

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];

        if (pstBufInfo != NULL && pstOutputTask->bRewindOutputPortBuf[u32PortIndex] == FALSE)
        {
            if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                u32WaitFrameDoneCntPerTask += pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
                bPortHaveFrameMode = TRUE;
            }
            else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                if (pstBufInfo->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
                {
                    u32WaitFrameDoneCntPerTask++;
                    bPortHaveFrameMode = TRUE;
                }
            }
        }
    }

    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_stVifModRes.stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32 u32SubDevId = groupId * MI_VIF_MAX_GROUP_DEV_NUM + devIdPerGroup;

        if (!(pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << groupId)))
        {
            continue;
        }

        if (pstSubDevRes->bNeedVifUnmask == TRUE && _MI_VIF_IMPL_RealtimePeerReady(pstDevRes, pstOutputTask) == TRUE)
        {
            _MI_VIF_IMPL_Unmask(u32SubDevId);
        }

        if (bPortHaveFrameMode == FALSE)
        {
            if ((MI_U32)pstOutputTask->pOutputTaskDrvPrivData == pstDevRes->u32ISRNum)
            {
                VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 1867, "privdata %d,  isr num %d \n",
                            (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDevRes->u32ISRNum);
                eStatus = E_MI_SYS_TASK_RUNING;
            }
            else
            {
                eStatus = E_MI_SYS_TASK_DONE;
            }
            goto EXIT;
        }

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_U32 u32BufferNum = 0;
            MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[u32PortIndex];
            MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];

            if (pstBufInfo != NULL
                && (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE
                    || pstBufInfo->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA))
            {
                if (pstSubDevPortRes->bEnable == TRUE)
                {
                    s32MhalRet = MHal_VIF_QueryFrames(u32SubDevId, u32PortIndex, &u32BufferNum);
                    VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 1893,
                                "MHal_VIF_QueryFrames DevId%d, port%d, buffer num %d ret %d atom %d\n",
                                pstSubDevRes->u8DevId, u32PortIndex, u32BufferNum, s32MhalRet,
                                CamOsAtomicRead(&pstSubDevPortRes->stAtomTask));
                    if (s32MhalRet != MI_SUCCESS || u32BufferNum == 0)
                    {
                        continue;
                    }
                    pstSubDevPortRes->u32QueryFrameNum = u32BufferNum;
                }
                else
                {
                    bNeedDrop = TRUE;
                }
                u32FrameDoneCnt++;
            }
        }
    }

    if (u32WaitFrameDoneCntPerTask == u32FrameDoneCnt)
    {
        for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
        {
            MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_stVifModRes.stGroupRes[groupId];
            MI_VIF_IMPL_DevRes_t *pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];
            MI_U32 u32SubDevId = groupId * MI_VIF_MAX_GROUP_DEV_NUM + devIdPerGroup;

            if (!(pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << groupId)))
            {
                continue;
            }

            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                MHal_VIF_RingBufElm_t stFbInfo;
                MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[u32PortIndex];

                memset(&stFbInfo, 0, sizeof(MHal_VIF_RingBufElm_t));

                if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL
                    && (pstSubDevPortRes->u32QueryFrameNum != 0 || pstSubDevPortRes->bEnable == FALSE))
                {
                    MI_U64 u64PtsInterval;

                    s32MhalRet = MHal_VIF_DequeueFrameBuffer(u32SubDevId, u32PortIndex, &stFbInfo);
                    VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 1940,
                                "MHal_VIF_DequeueFrameBuffer:DevID %d, port%d, crop(%d,%d,%d,%d),status %d, eFieldType %d, ePixelFormat %d, eDataPrec %d, fbaddr %llx, taskaddr %llx, buffinfo %p\n",
                                pstSubDevRes->u8DevId, u32PortIndex, stFbInfo.nCropX, stFbInfo.nCropY, stFbInfo.nCropW,
                                stFbInfo.nCropH, stFbInfo.nStatus, stFbInfo.eFieldType, stFbInfo.ePixelFormat,
                                stFbInfo.eDataPrec, stFbInfo.u64PhyAddr[0],
                                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.phyAddr[0],
                                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]);

                    if (stFbInfo.u32DropFrame)
                    {
                        bNeedDrop = TRUE;
                        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_BUFF, 1952, "Dev%d, port%d dropframe %d \n",
                                    u32SubDevId, u32PortIndex, stFbInfo.u32DropFrame);
                    }

                    if (s32MhalRet != MI_SUCCESS)
                    {
                        DBG_WRN(1958, "MHal_VIF_DequeueFrameBuffer port:%u,  Dequeue failed\n", u32PortIndex);
                    }
                    else
                    {
                        pstSubDevPortRes->u32QueryFrameNum--;

                        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != (MI_SYS_BufInfo_t *)stFbInfo.nMiPriv
                            && pstSubDevPortRes->bEnable == TRUE)
                        {
                            DBG_ERR(1966,
                                    "dev:%u chn:%u port%d buffer not mach  (mi:%x, mhal:%x),addr(mi %llx, mhal %llx)\n",
                                    pstSubDevRes->u8DevId, pstOutputTask->u32ChnId, u32PortIndex,
                                    (MI_U32)pstOutputTask->pastOutputPortBufInfo[u32PortIndex], stFbInfo.nMiPriv,
                                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.phyAddr[0],
                                    stFbInfo.u64PhyAddr[0]);
                        }
                        else
                        {
                            pstSubDevPortRes->u64MetaInfo = stFbInfo.u64MetaInfo;

                            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts = stFbInfo.nPTS;
                            u64PtsInterval = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts
                                             - pstSubDevPortRes->stPortDbgInfo.u64LastPts;

                            if ((pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMaxUs != 0
                                 && u64PtsInterval > pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMaxUs)
                                || u64PtsInterval < pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMinUs)
                            {
                                DBG_WRN(1983, "Dev %d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n",
                                        pstDevRes->u8DevId, u32PortIndex,
                                        pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMaxUs,
                                        pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMinUs, u64PtsInterval);
                            }

                            pstSubDevPortRes->stPortDbgInfo.u64LastPts =
                                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts;

                            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_FRAME)
                            {
                                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.eFieldType =
                                    stFbInfo.eFieldType;
                            }

                            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType
                                == E_MI_SYS_BUFDATA_MULTIPLANE)
                            {
                                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]
                                    ->stFrameDataMultiPlane.stSubPlanes[u8BufferID]
                                    .u64FrameId = pstSubDevPortRes->u64MetaInfo;
                                u8BufferID++;
                            }
                            else
                            {
                                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64SidebandMsg =
                                    pstDevRes->stPortRes[u32PortIndex].u64MetaInfo;
                                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64SidebandMsg |=
                                    0x1000000000000000ULL;
                            }

                            u32DequeFrameCnt++;
                        }
                    }
                }
                else
                {
                    DBG_KMSG(2014, "chn%d port%d QueryFrameNum %d\n", pstOutputTask->u32ChnId, u32PortIndex,
                             pstSubDevPortRes->u32QueryFrameNum);
                }
            }
        }
    }

    if (u32WaitFrameDoneCntPerTask == u32FrameDoneCnt && u32FrameDoneCnt == u32DequeFrameCnt)
    {
        if (pstDevRes->bEnable && bNeedDrop != TRUE)
        {
            _MI_VIF_IMPL_DebugGetBufCnt(pstDevRes, pstOutputTask);
            _MI_VIF_IMPL_DumpFrame(pstDevRes, pstOutputTask);
            eStatus = E_MI_SYS_TASK_DONE;
            goto EXIT;
        }
    }
    else if (u32WaitFrameDoneCntPerTask > u32FrameDoneCnt || u32FrameDoneCnt > u32DequeFrameCnt)
    {
        eStatus = E_MI_SYS_TASK_RUNING;
        goto EXIT;
    }
    else
    {
        DBG_ERR(2041, "DEV %d, DevMapCnt %d, Wait/FrameDone/dequeCntPerTask Cnt (%d,%d,%d) \n", pstDevRes->u8DevId,
                pstGroupRes->u32GroupMapCnt, u32WaitFrameDoneCntPerTask, u32FrameDoneCnt, u32DequeFrameCnt);
    }

    eStatus = E_MI_SYS_TASK_DROP;
    pstDevRes->u32DropTaskCnt++;

EXIT:
    if (bPortHaveFrameMode)
    {
        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 2055,
                    "flow dev %d, ret %d, wait/framedone/deque cnt(%d,%d,%d)\n", pstDevRes->u8DevId, eStatus,
                    u32WaitFrameDoneCntPerTask, u32FrameDoneCnt, u32DequeFrameCnt);
    }
    else
    {
        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 2060, "flow dev %d, ret %d, privdata/isrnum(%d,%d)\n",
                    pstDevRes->u8DevId, eStatus, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDevRes->u32ISRNum);
    }
    MI_VIF_DEV_UP_READ(2063, pstDevRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_VIF_IMPL_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                             mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_U32 u32PortIndex = 0;
    MI_VIF_IMPL_PortRes_t *pPortCtx = NULL;
    mi_sys_TaskStatus_e eDequeueOutputTaskStatus = E_MI_SYS_TASK_DONE;

    pstDevRes->u32DequeCnt++;
    MI_VIF_DEV_DOWN_READ(2077, pstDevRes);

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] != NULL)
        {
            pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
            if (CamOsAtomicRead(&pPortCtx->stAtomTask) <= 0)
            {
                DBG_WRN(2087, "dev%d port%d atom<=0 \n", pstDevRes->u8DevId, u32PortIndex);
                eDequeueOutputTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
            CamOsAtomicDecReturn(&pPortCtx->stAtomTask);
        }
    }

    eDequeueOutputTaskStatus = E_MI_SYS_TASK_DONE;
EXIT:
    MI_VIF_DEV_UP_READ(2100, pstDevRes);

    return eDequeueOutputTaskStatus;
}

static MI_S32 _MI_VIF_IMPL_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                             mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig,
                                                             MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_U32 u32PortId = 0;
    MI_VIF_GROUP groupId;
    MI_BOOL bNeedAllocBuf = FALSE;
    MI_S32 ePollingAsyncOutputTaskkStatus = MI_SUCCESS;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_VIF_IMPL_PortRes_t *pstPortRes = NULL;

    if (pUsrData == NULL)
    {
        DBG_ERR(2117, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (pstOutBufConfig == NULL)
    {
        DBG_ERR(2118, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    groupId = MI_VIF_GET_GROUPID(pstDevRes->u8DevId);
    pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    pstDevRes->u32AsyncOutPutTaskCnt++;
    VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 2126, "flow dev %d, pollingcnt %d \n", pstDevRes->u8DevId,
                pstDevRes->u32AsyncOutPutTaskCnt);

    if (pstDevRes->bEnable == FALSE || pstOutBufConfig->u32ChnId != 0)
    {
        VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 2131, "dev %d, dev enable %d, chnid %d\n", pstDevRes->u8DevId,
                    pstDevRes->bEnable, pstOutBufConfig->u32ChnId);
        return E_MI_ERR_CHN_NO_CONTENT;
    }

    MI_VIF_DEV_DOWN_READ(2135, pstDevRes);

    for (u32PortId = 0; u32PortId < MI_VIF_MAX_PORT_NUM; u32PortId++)
    {
        MHal_VIF_WorkMode_e eVifWorkMode;
        MHalPixelFormat_e eMhalPixFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        MHalDataPrecision_e eMhalDataPrec = E_MHAL_DATA_PRECISION_MAX;
        MI_SYS_BufConf_t *pstBufConf = &pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId];

        pstPortRes = &pstDevRes->stPortRes[u32PortId];
        eVifWorkMode = pstPortRes->stBindSetting.u32BindMode;

        memcpy(&pstPortRes->stOutputPortAttr, &pstPortRes->stOrgOutputPortAttr, sizeof(MI_VIF_OutputPortAttr_t));
        _MI_VIF_IMPL_TransPixelFormatToMhal(pstPortRes->stOutputPortAttr.ePixFormat, &eMhalPixFormat, &eMhalDataPrec);

        if (pstPortRes->bEnable == FALSE)
        {
            VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 2152, "Dev%d, port%d, porten %d", pstDevRes->u8DevId,
                        u32PortId, pstPortRes->bEnable);
            continue;
        }

        if (CamOsAtomicRead(&pstPortRes->stAtomTask) > pstPortRes->u16InitAtom)
        {
            VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_DEV, 2159, "dev %d port%d bindmode %d, atom %d, initatom %d \n",
                        pstDevRes->u8DevId, u32PortId, pstPortRes->stBindSetting.u32BindMode,
                        CamOsAtomicRead(&pstPortRes->stAtomTask), pstPortRes->u16InitAtom);
            pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
        }
        else if (pstDevRes->u32ISRNum > pstDevRes->u32AsyncLastIsrNum || pstPortRes->bFrc == FALSE)
        {
            pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
            bNeedAllocBuf = TRUE;
        }
        else
        {
            pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
        }

        for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
        {
            MI_VIF_IMPL_PortRes_t *pstSubPortRes;
            MI_U16 u16DevIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(pstDevRes->u8DevId);
            MI_VIF_IMPL_DevRes_t *pstSubDevRes;

            if (!(pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << groupId)))
            {
                continue;
            }

            pstSubDevRes = &g_stVifModRes.stGroupRes[groupId].stDevRes[u16DevIdPerGroup];
            pstSubPortRes = &pstSubDevRes->stPortRes[u32PortId];

            if (g_bFBCMode)
            {
                if ((MI_U32)eVifWorkMode == E_MI_SYS_BIND_TYPE_REALTIME)
                {
                    pstSubPortRes->stMhalPortCfg.u32DmaFbcEnable = FALSE;
                }
                else if (eMhalDataPrec == E_MHAL_DATA_PRECISION_10BPP || eMhalDataPrec == E_MHAL_DATA_PRECISION_12BPP)
                {
                    pstSubPortRes->stMhalPortCfg.u32DmaFbcEnable = TRUE;
                }
                else
                {
                    pstSubPortRes->stMhalPortCfg.u32DmaFbcEnable = FALSE;
                }
            }
            else
            {
                pstSubPortRes->stMhalPortCfg.u32DmaFbcEnable = FALSE;
            }

            memcpy(&pstSubPortRes->stOutputPortAttr, &pstPortRes->stOrgOutputPortAttr, sizeof(MI_VIF_OutputPortAttr_t));
        }

        pstBufConf->eBufType = (pstGroupRes->u32GroupMapCnt == 1) ? E_MI_SYS_BUFDATA_FRAME : E_MI_SYS_BUFDATA_MULTIPLANE;
        pstBufConf->u32Flags = 0;
        if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            pstBufConf->stFrameCfg.eFormat = pstPortRes->stOutputPortAttr.ePixFormat;
            pstBufConf->stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
            pstBufConf->stFrameCfg.u16Width = pstPortRes->stOutputPortAttr.stDestSize.u16Width;
            pstBufConf->stFrameCfg.eCompressMode =
                (pstPortRes->stMhalPortCfg.u32DmaFbcEnable == TRUE) ? E_MI_SYS_COMPRESS_MODE_TO_8BIT : E_MI_SYS_COMPRESS_MODE_NONE;
            if (pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF
                && eVifWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
            {
                pstBufConf->stFrameCfg.u16Height =
                    (pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight) * 2;
            }
            else
            {
                pstBufConf->stFrameCfg.u16Height =
                    pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight;
            }
        }
        else
        {
            pstBufConf->stMultiPlaneCfg.u8SubPlaneNum = pstGroupRes->u32GroupMapCnt;
            pstBufConf->stMultiPlaneCfg.stFrameCfg.eFormat = pstPortRes->stOutputPortAttr.ePixFormat;
            pstBufConf->stMultiPlaneCfg.stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
            pstBufConf->stMultiPlaneCfg.stFrameCfg.u16Width = pstPortRes->stOutputPortAttr.stDestSize.u16Width;
            pstBufConf->stMultiPlaneCfg.stFrameCfg.eCompressMode =
                (pstPortRes->stMhalPortCfg.u32DmaFbcEnable == TRUE) ? E_MI_SYS_COMPRESS_MODE_TO_8BIT : E_MI_SYS_COMPRESS_MODE_NONE;
            if (pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF
                && eVifWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE)
            {
                pstBufConf->stMultiPlaneCfg.stFrameCfg.u16Height =
                    (pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight) * 2;
            }
            else
            {
                pstBufConf->stMultiPlaneCfg.stFrameCfg.u16Height =
                    pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight;
            }
        }
    }

    if (pstDevRes->u32ISRNum > pstDevRes->u32AsyncLastIsrNum)
    {
        pstDevRes->u32AsyncLastIsrNum++;
    }

    if (bNeedAllocBuf)
    {
        MI_BOOL bOverCnt = FALSE;

        _MI_VIF_IMPL_AdjustFuncRewindStatus(&pstDevRes->u32RewindCnt, &bOverCnt);
        if (bOverCnt != TRUE)
        {
            goto EXIT;
        }
        DBG_WRN(2284, "Dev %d, force sleep \n", pstDevRes->u8DevId);
    }
    else
    {
        pstDevRes->u32RewindCnt = 0;
    }
    ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;

EXIT:
    VIF_DEV_DBG(pstDevRes->u8DevId, VIF_DBG_LEVEL_FLOW, 2292, "flow dev %d, ret %d, bNeedAlloc(%d,%d)\n",
                pstDevRes->u8DevId, ePollingAsyncOutputTaskkStatus, pstOutBufConfig->bNeedAllocOutputBuf[0],
                pstOutBufConfig->bNeedAllocOutputBuf[1]);
    MI_VIF_DEV_UP_READ(2295, pstDevRes);

    return ePollingAsyncOutputTaskkStatus;
}

static inline MI_S32 _MI_VIF_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                                mi_sys_BindChnPort_t *pstChnPeerInputPort,
                                                                mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(2307, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    if (pstChnCurOutputPort->u32PortId == 0
        && (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_ISP || pstChnPeerInputPort->eModId == E_MI_MODULE_ID_SCL))
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                           mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting,
                                           void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                             mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                            mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting,
                                            void *pUsrData)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(pstChnCurOutputPort->u32DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(pstChnCurOutputPort->u32DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = &g_stVifModRes.stGroupRes[groupId].stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[pstChnCurOutputPort->u32PortId];

    DBG_ENTER(2351, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), bindtype %d \n", pstChnCurOutputPort->eModId,
              pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PassId,
              pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId,
              pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PassId, pstChnPeerInputPort->u32PortId,
              pstBindSetting->u32BindMode);

    if (pstChnCurOutputPort->u32PortId == 0 && pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstPortRes->u16InitAtom = 0;

        if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_ISP)
        {
            if (pstDevRes->u8CoreId == 0)
            {
                pstDevRes->u8NeedUsePipeId = 0;
                g_stVifModRes.stPipeAttr[pstDevRes->u8NeedUsePipeId].u8VifDevId = pstChnCurOutputPort->u32DevId;
            }
        }
        else if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_SCL)
        {
            if (pstDevRes->u8CoreId == 0)
            {
                pstDevRes->u8NeedUsePipeId = 2;
                g_stVifModRes.stPipeAttr[pstDevRes->u8NeedUsePipeId].u8VifDevId = pstChnCurOutputPort->u32DevId;
            }
        }
        else
        {
            DBG_ERR(2395, "realtime bind vpe, only support bind vpe input port 0/2 \n");
        }
    }

    memcpy(&pstPortRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
    memcpy(&pstPortRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                              mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(pstChnCurOutputPort->u32DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(pstChnCurOutputPort->u32DevId);
    MI_VIF_IMPL_DevRes_t *pstDevRes = &g_stVifModRes.stGroupRes[groupId].stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[pstChnCurOutputPort->u32PortId];

    DBG_ENTER(2417, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), unbind\n", pstChnCurOutputPort->eModId,
              pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PassId,
              pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId,
              pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PassId, pstChnPeerInputPort->u32PortId);

    pstPortRes->bFrc = FALSE;
    pstPortRes->stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32GroupId = 0;
    MI_U32 u32VifDevIdx = 0;
    MI_VIF_DevAttr_t *pstDevAttr = NULL;
    MI_S8 s8Pixel[128];

    memset(s8Pixel, 0, sizeof(s8Pixel));

    MI_SYS_BUG_ON(2437, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\n----------------------------------dump Group Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%11s%9s%5s\n", "groupId", "Intf", "Work", "Clkedge", "Hdr");
    for (u32GroupId = 0; u32GroupId < MI_VIF_MAX_GROUP_NUM; u32GroupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[u32GroupId];

        if (pstGroupRes->bCreate == TRUE)
        {
            handle.OnPrintOut(handle, "%9d", u32GroupId);
            handle.OnPrintOut(handle, "%6s",
                              pstGroupRes->stGroupAttr.eIntfMode == E_MI_VIF_MODE_BT656 ? "BT656" :
                              pstGroupRes->stGroupAttr.eIntfMode == E_MI_VIF_MODE_DIGITAL_CAMERA ? "DIG_CAM" :
                              pstGroupRes->stGroupAttr.eIntfMode == E_MI_VIF_MODE_BT1120_STANDARD ? "BT1120_ST" :
                              pstGroupRes->stGroupAttr.eIntfMode == E_MI_VIF_MODE_BT1120_INTERLEAVED ? "BT1120_INTE" :
                              pstGroupRes->stGroupAttr.eIntfMode == E_MI_VIF_MODE_MIPI ? "MIPI" :
                              pstGroupRes->stGroupAttr.eIntfMode == E_MI_VIF_MODE_MAX ? "MAX" : "ERROR");
            handle.OnPrintOut(handle, "%11s",
                              pstGroupRes->stGroupAttr.eWorkMode == E_MI_VIF_WORK_MODE_1MULTIPLEX ? "1MULTIPLEX" :
                              pstGroupRes->stGroupAttr.eWorkMode == E_MI_VIF_WORK_MODE_2MULTIPLEX ? "2MULTIPLEX" :
                              pstGroupRes->stGroupAttr.eWorkMode == E_MI_VIF_WORK_MODE_4MULTIPLEX ? "4MULTIPLEX" :
                              pstGroupRes->stGroupAttr.eWorkMode == E_MI_VIF_WORK_MODE_MAX ? "MAX" : "ERROR");
            handle.OnPrintOut(handle, "%9d", pstGroupRes->stGroupAttr.eClkEdge);
            handle.OnPrintOut(handle, "%5d\n", pstGroupRes->stGroupAttr.eHDRType);
        }
    }

    handle.OnPrintOut(handle, "\n----------------------------------dump Dev Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%8s%15s%12s%8s%10s%8s%8s%10s%9s%9s\n", "Dev", "IsrCnt", "incrop", "infmt", "capsel", "AsyncCnt",
                      "EnqCnt", "BarCnt", "CheckCnt", "DequCnt", "DropCnt");
    for (u32VifDevIdx = 0; u32VifDevIdx < MI_VIF_MAX_DEV_NUM; u32VifDevIdx++)
    {
        MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(u32VifDevIdx);
        MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(u32VifDevIdx);
        MI_VIF_IMPL_DevRes_t *pstDevRes = &g_stVifModRes.stGroupRes[groupId].stDevRes[devIdPerGroup];

        if (pstDevRes->bEnable)
        {
            pstDevAttr = &pstDevRes->stDevAttr;
            _MI_VIF_IMPL_TransPixelToString(pstDevAttr->eInputPixel, (char *)s8Pixel);
            handle.OnPrintOut(handle, "%5d", u32VifDevIdx);
            handle.OnPrintOut(handle, "%8d", pstDevRes->u32ISRNum);
            handle.OnPrintOut(handle, "(%d,%d,%4d,%4d)", pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y,
                              pstDevAttr->stInputRect.u16Width, pstDevAttr->stInputRect.u16Height);
            handle.OnPrintOut(handle, "%12s", s8Pixel);
            handle.OnPrintOut(handle, "%8d", pstDevAttr->eField);
            handle.OnPrintOut(handle, "%10d", pstDevRes->u32AsyncOutPutTaskCnt);
            handle.OnPrintOut(handle, "%8d", pstDevRes->u32EnqueCnt);
            handle.OnPrintOut(handle, "%8d", pstDevRes->u32BarrierCnt);
            handle.OnPrintOut(handle, "%10d", pstDevRes->u32CheckCnt);
            handle.OnPrintOut(handle, "%9d", pstDevRes->u32DequeCnt);
            handle.OnPrintOut(handle, "%9d\n", pstDevRes->u32DropTaskCnt);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U8 u8PipeId = 0;
    MI_U8 u8PortId = 0;

    handle.OnPrintOut(handle, "\n-------------------------------------dump pipe attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%6s%8s%7s%5s%15s%11s%7s%8s%5s\n", "PipeId", "PortId", "DevId", "Hdn", "crop", "Dest", "Pixel",
                      "wkmode", "Fbc");

    for (u8PipeId = 0; u8PipeId < MI_VIF_MAX_PIPE_NUM; u8PipeId++)
    {
        MI_VIF_IMPL_PipeAttr_t *pstVifPipeAttr = &g_stVifModRes.stPipeAttr[u8PipeId];

        if (pstVifPipeAttr->bUsed == TRUE && pstVifPipeAttr->stPipecfg.u32PipeEnable == 1)
        {
            for (u8PortId = 0; u8PortId < MI_VIF_MAX_PORT_NUM; u8PortId++)
            {
                MHal_VIF_PortCfg_t *pstPortCfg = &pstVifPipeAttr->stPipePortCfg[u8PortId];

                if (pstPortCfg->u32Port_EN == 1)
                {
                    handle.OnPrintOut(handle, "%6d", u8PipeId);
                    handle.OnPrintOut(handle, "%8d", u8PortId);
                    handle.OnPrintOut(handle, "%7d", pstVifPipeAttr->u8VifDevId);
                    handle.OnPrintOut(handle, "%5d", pstVifPipeAttr->stPipecfg.u32H_DNSample_EN);
                    handle.OnPrintOut(handle, "(%d,%d,%4d,%4d)", pstPortCfg->stInputCropWind.u16X, pstPortCfg->stInputCropWind.u16Y,
                                      pstPortCfg->stInputCropWind.u16Width, pstPortCfg->stInputCropWind.u16Height);
                    handle.OnPrintOut(handle, "(%4dx%4d)", pstPortCfg->u32OutputWidth, pstPortCfg->u32OutputHeight);
                    handle.OnPrintOut(handle, "%7d", pstPortCfg->eOutPixFormat);
                    handle.OnPrintOut(handle, "%8d", pstPortCfg->eWorkMode);
                    handle.OnPrintOut(handle, "%5d\n", pstPortCfg->u32DmaFbcEnable);
                }
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_VIF_GROUP u32GroupIndex = 0;
    MI_VIF_PORT u32PortIndex = 0;
    MI_VIF_IMPL_PortRes_t *pPortCtx = NULL;
    MI_U8 u8VifDevIdx = 0;
    MI_S8 s8Pixel[32][20];

    memset(s8Pixel, 0, sizeof(s8Pixel));

    MI_SYS_BUG_ON(2556, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\n-------------------------------------dump outport attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%6s%15s%11s%10s%6s%6s%15s%10s%10s%11s%5s\n", "Dev", "Port", "Cap_size", "Dest_size", "Fmt", "Rate",
                      "Atom", "MetaInfo", "OutCount", "Addr0Cnt", "FailCount", "Fps");

    for (u32GroupIndex = 0; u32GroupIndex < MI_VIF_MAX_GROUP_NUM; u32GroupIndex++)
    {
        for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_MAX_GROUP_DEV_NUM; u8VifDevIdx++)
        {
            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                MI_VIF_IMPL_DevRes_t *pstDevRes = &g_stVifModRes.stGroupRes[u32GroupIndex].stDevRes[u8VifDevIdx];

                pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
                if (pPortCtx->bEnable == TRUE)
                {
                    handle.OnPrintOut(handle, "%5d%6d", pstDevRes->u8DevId, u32PortIndex);
                    handle.OnPrintOut(handle, "(%u,%u,%4u,%4u)", pPortCtx->stOutputPortAttr.stCapRect.u16X,
                                      pPortCtx->stOutputPortAttr.stCapRect.u16Y, pPortCtx->stOutputPortAttr.stCapRect.u16Width,
                                      pPortCtx->stOutputPortAttr.stCapRect.u16Height);
                    handle.OnPrintOut(handle, "(%4u,%4u)", pPortCtx->stOutputPortAttr.stDestSize.u16Width,
                                      pPortCtx->stOutputPortAttr.stDestSize.u16Height);
                    _MI_VIF_IMPL_TransPixelToString(pPortCtx->stOutputPortAttr.ePixFormat,
                                                    (char *)s8Pixel[u32GroupIndex * MI_VIF_MAX_GROUP_DEV_NUM * MI_VIF_MAX_PORT_NUM + u32PortIndex]);
                    handle.OnPrintOut(handle, "%10s",
                                      s8Pixel[u32GroupIndex * MI_VIF_MAX_GROUP_DEV_NUM * MI_VIF_MAX_PORT_NUM + u32PortIndex]);
                    handle.OnPrintOut(handle, "%6d", pPortCtx->stOutputPortAttr.eFrameRate);
                    handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pPortCtx->stAtomTask));
                    handle.OnPrintOut(handle, "%15llx ", pPortCtx->u64MetaInfo);
                    handle.OnPrintOut(handle, "%10x", pPortCtx->stPortDbgInfo.u32FinishCnt);
                    handle.OnPrintOut(handle, "%10llx", pPortCtx->u64Addr0Cnt);
                    handle.OnPrintOut(handle, "%11x", pPortCtx->stPortDbgInfo.u32GetFailCount);
                    handle.OnPrintOut(handle, "%6d.%02d\n", pPortCtx->stPortDbgInfo.u8PortFps, pPortCtx->stPortDbgInfo.u8FloatFps);
                }
            }
        }
    }

    handle.OnPrintOut(handle, "\n%5s%6s%12s%12s%12s%9s%10s%10s%15s%14s%8s%14s%18s\n", "Dev", "Port", "Recv_size", "Out_size",
                      "SubOut_size", "ReadIdx", "WriteIdx", "DequeIdx", "FrameStartCnt", "FrameDoneCnt", "VbFail", "DropFrameCnt",
                      "RingBufStatus");

    for (u32GroupIndex = 0; u32GroupIndex < MI_VIF_MAX_GROUP_NUM; u32GroupIndex++)
    {
        for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_MAX_GROUP_DEV_NUM; u8VifDevIdx++)
        {
            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                MI_VIF_IMPL_DevRes_t *pstDevRes = &g_stVifModRes.stGroupRes[u32GroupIndex].stDevRes[u8VifDevIdx];

                pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
                if (pPortCtx->bEnable == TRUE)
                {
                    MHal_VIF_PortStat_t stMhalPortStat;

                    memset(&stMhalPortStat, 0, sizeof(MHal_VIF_PortStat_t));

                    MHal_VIF_PortStatQuery(pstDevRes->u32PipeId, u32PortIndex, &stMhalPortStat);

                    handle.OnPrintOut(handle, "%5d%6d ", pstDevRes->u8DevId, u32PortIndex);
                    handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalPortStat.nReceiveWidth, stMhalPortStat.nReceiveHeight);
                    handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalPortStat.nOutputWidth, stMhalPortStat.nOutputHeight);
                    handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalPortStat.nSubOutputWidth, stMhalPortStat.nSubOutputHeight);
                    handle.OnPrintOut(handle, "%8u%10u%10u", stMhalPortStat.nReadIdx, stMhalPortStat.nWriteIdx,
                                      stMhalPortStat.nDequeueIdx);
                    handle.OnPrintOut(handle, "%15x%14x%8x%14x ", stMhalPortStat.nFrameStartCnt, stMhalPortStat.nFrameDoneCnt,
                                      stMhalPortStat.u32VbFail, stMhalPortStat.nDropFrameCnt);
                    handle.OnPrintOut(handle, "(%u,%u,%u,%u,%u,%u,%u,%u)\n", stMhalPortStat.eStatus[0], stMhalPortStat.eStatus[1],
                                      stMhalPortStat.eStatus[2], stMhalPortStat.eStatus[3], stMhalPortStat.eStatus[4],
                                      stMhalPortStat.eStatus[5], stMhalPortStat.eStatus[6], stMhalPortStat.eStatus[7]);
                }
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_BUG_ON(2650, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "\r\n dump        \t[devid portid /path];\n");
    handle.OnPrintOut(handle, "\r\n initatom    \t[devid InitAtom];\n");
    handle.OnPrintOut(handle, "\r\n usetimer    \t[devid bUseTimer];\n");
    handle.OnPrintOut(handle, "\r\n erasebuffer \t[devid portid bEraseBuffer];\n");
    handle.OnPrintOut(handle, "\r\n devmask     \t[devid bMask];\n");
    handle.OnPrintOut(handle, "\r\n enport      \t[devid portid bEn];\n");
    handle.OnPrintOut(handle, "\r\n cfgport     \t[devid portid crop(x,y,width,height) dest(width,height) pixel];\n");
    handle.OnPrintOut(handle, "\r\n resethw     \t[devid eResetType(0:FIFO 1:wdma 2:AFIFO_WDMA_GROUP 3:FIFO_WDMA_DEV)];\n");
    handle.OnPrintOut(handle, "\r\n fpsth     \t[devid portid FpsTh FpsFloatTh];\n");
    handle.OnPrintOut(handle, "\r\n ptsth     \t[devid portid ptsmax ptsmin];\n");
    handle.OnPrintOut(handle, "\r\n fifofull  \t[devid cnt];\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_ProcDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_PORT u32PortIndex = 0;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_GROUP u32VifGroup = 0;
    MI_VIF_DEV u32VifDevIdInGroup = 0;
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MI_VIF_IMPL_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(2679, handle.OnPrintOut == NULL);

    if (argc > 3)
    {
        u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
        u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);

        u32VifGroup = MI_VIF_GET_GROUPID(u32VifDev);
        u32VifDevIdInGroup = MI_VIF_GET_DEVID_PER_GROUP(u32VifDev);
        pstDevRes = &g_stVifModRes.stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup];
        pstPortRes = &pstDevRes->stPortRes[u32PortIndex];

        strcpy((char *)pstPortRes->stPortDbgInfo.s8DumpPath, (char *)argv[3]);

        if (argc > 4)
        {
            pstPortRes->stPortDbgInfo.u32DumpCnt = CamOsStrtoul((char *)argv[4], NULL, 10);
        }
        else
        {
            pstPortRes->stPortDbgInfo.u32DumpCnt = 1;
        }

        handle.OnPrintOut(handle, "dump dev%d port%d %s cnt %d\n", u32VifDev, u32PortIndex, pstPortRes->stPortDbgInfo.s8DumpPath,
                          pstPortRes->stPortDbgInfo.u32DumpCnt);
    }

    return s32Ret;
}

static inline MI_S32 _MI_VIF_IMPL_SetDevInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                                 void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_PORT u32PortIndex = 0;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_GROUP u32VifGroup = 0;
    MI_VIF_DEV u32VifDevIdInGroup = 0;
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MI_VIF_IMPL_PortRes_t *pstPortRes = NULL;
    MI_U16 u16InitAtom = 0;

    MI_SYS_BUG_ON(2725, handle.OnPrintOut == NULL);

    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    u16InitAtom = CamOsStrtoul((char *)argv[3], NULL, 10);

    u32VifGroup = MI_VIF_GET_GROUPID(u32VifDev);
    u32VifDevIdInGroup = MI_VIF_GET_DEVID_PER_GROUP(u32VifDev);
    pstDevRes = &g_stVifModRes.stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup];
    pstPortRes = &pstDevRes->stPortRes[u32PortIndex];

    pstPortRes->u16InitAtom = u16InitAtom;

    handle.OnPrintOut(handle, "Dev %d,port%d initatom %d \n", u32VifDev, u32PortIndex, u16InitAtom);

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_SetVifTimer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MI_VIF_GROUP u32VifGroup = 0;
    MI_VIF_DEV u32VifDevIdInGroup = 0;

    MI_SYS_BUG_ON(2753, handle.OnPrintOut == NULL);

    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32VifGroup = MI_VIF_GET_GROUPID(u32VifDev);
    u32VifDevIdInGroup = MI_VIF_GET_DEVID_PER_GROUP(u32VifDev);
    pstDevRes = &g_stVifModRes.stGroupRes[u32VifGroup].stDevRes[u32VifDev];
    pstDevRes->bUseTimer = CamOsStrtoul((char *)argv[2], NULL, 10);
    if (pstDevRes->bUseTimer)
    {
        CamOsTimerInit(&pstDevRes->vif_fake_isr);
        CamOsTimerAdd(&pstDevRes->vif_fake_isr, 10, (void *)pstDevRes, _MI_VIF_IMPL_TimerFunc);
    }
    else
    {
        CamOsTimerDelete(&pstDevRes->vif_fake_isr);
    }

    handle.OnPrintOut(handle, "Dev %d, bUseTimer %d \n", u32VifDev, pstDevRes->bUseTimer);

    return s32Ret;
}

static inline MI_S32 _MI_VIF_IMPL_EraseBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                              void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_PORT u32PortIndex = 0;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MI_VIF_IMPL_PortRes_t *pstPortRes = NULL;
    MI_BOOL bErase = FALSE;
    MI_VIF_GROUP u32VifGroup = 0;
    MI_VIF_DEV u32VifDevIdInGroup = 0;

    MI_SYS_BUG_ON(2790, handle.OnPrintOut == NULL);

    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    bErase = CamOsStrtoul((char *)argv[3], NULL, 10);

    u32VifGroup = MI_VIF_GET_GROUPID(u32VifDev);
    u32VifDevIdInGroup = MI_VIF_GET_DEVID_PER_GROUP(u32VifDev);
    pstDevRes = &g_stVifModRes.stGroupRes[u32VifGroup].stDevRes[u32VifDev];
    pstPortRes = &pstDevRes->stPortRes[u32PortIndex];

    pstPortRes->stPortDbgInfo.bEraseBuffer = bErase;

    handle.OnPrintOut(handle, "Dev %d,port%d EraseBuffer %d \n", u32VifDev, u32PortIndex, bErase);

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_ProcMaskVif(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV u32VifDev = 0;
    MI_BOOL bMask = FALSE;

    MI_SYS_BUG_ON(2818, handle.OnPrintOut == NULL);

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "debug mask vif, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    bMask = CamOsStrtoul((char *)argv[2], NULL, 10);

    handle.OnPrintOut(handle, "Dev %d, set mask %d \n", u32VifDev, bMask);
    if (MI_SUCCESS != MHal_VIF_InputMask(u32VifDev, bMask))
    {
        DBG_ERR(2834, "vif DEV %d, mask %d fail\n", u32VifDev, bMask);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_ProcEnVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_PORT u32PortIndex = 0;
    MI_BOOL bEn = FALSE;

    MI_SYS_BUG_ON(2846, handle.OnPrintOut == NULL);

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "debug enable vif port, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    bEn = CamOsStrtoul((char *)argv[3], NULL, 10);

    handle.OnPrintOut(handle, "Dev %d,port %d set ben %d \n", u32VifDev, u32PortIndex, bEn);

    if (bEn == TRUE)
    {
        MI_VIF_IMPL_EnableOutputPort(u32VifDev, u32PortIndex);
    }
    else
    {
        MI_VIF_IMPL_DisableOutputPort(u32VifDev, u32PortIndex);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_ProcCfgVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_PORT u32PortIndex = 0;
    MI_VIF_OutputPortAttr_t stVifOutPortAttr;

    memset(&stVifOutPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));
    MI_SYS_BUG_ON(2881, handle.OnPrintOut == NULL);

    if (argc < 9)
    {
        handle.OnPrintOut(handle, "debug cfg vif port, argc %d < %d\n", argc, 9);
        return MI_SUCCESS;
    }

    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    stVifOutPortAttr.stCapRect.u16X = CamOsStrtoul((char *)argv[3], NULL, 10);
    stVifOutPortAttr.stCapRect.u16Y = CamOsStrtoul((char *)argv[4], NULL, 10);
    stVifOutPortAttr.stCapRect.u16Width = CamOsStrtoul((char *)argv[5], NULL, 10);
    stVifOutPortAttr.stCapRect.u16Height = CamOsStrtoul((char *)argv[6], NULL, 10);
    stVifOutPortAttr.stDestSize.u16Width = CamOsStrtoul((char *)argv[7], NULL, 10);
    stVifOutPortAttr.stDestSize.u16Height = CamOsStrtoul((char *)argv[8], NULL, 10);
    stVifOutPortAttr.ePixFormat = CamOsStrtoul((char *)argv[9], NULL, 10);

    handle.OnPrintOut(handle, "Dev %d,port %d crop(%d,%d,%d,%d),dest(%d,%d) pixel %d\n", u32VifDev, u32PortIndex,
                      stVifOutPortAttr.stCapRect.u16X, stVifOutPortAttr.stCapRect.u16Y, stVifOutPortAttr.stCapRect.u16Width,
                      stVifOutPortAttr.stCapRect.u16Height, stVifOutPortAttr.stDestSize.u16Width,
                      stVifOutPortAttr.stDestSize.u16Height, stVifOutPortAttr.ePixFormat);

    MI_VIF_IMPL_DisableOutputPort(u32VifDev, u32PortIndex);
    MI_VIF_IMPL_SetOutputPortAttr(u32VifDev, u32PortIndex, &stVifOutPortAttr);
    MI_VIF_IMPL_EnableOutputPort(u32VifDev, u32PortIndex);

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_ProcHwReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV u32VifDev = 0;
    MI_U8 u8ResetPos = 0;

    MI_SYS_BUG_ON(2920, handle.OnPrintOut == NULL);

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "debug vif Hw reset, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8ResetPos = CamOsStrtoul((char *)argv[2], NULL, 10);

    handle.OnPrintOut(handle, "Dev %d, set reset pos %u \n", u32VifDev, u8ResetPos);
    if (u8ResetPos == 0)
    {
        MHal_VIF_DevReset(u32VifDev, E_VIF_RESET_FIFO);
    }
    else if (u8ResetPos == 1)
    {
        MHal_VIF_DevReset(u32VifDev, E_VIF_RESET_WDMA);
    }
    else if (u8ResetPos == 2)
    {
        MHal_VIF_DevReset(u32VifDev, E_VIF_RESET_FIFO_WDMA_GROUP);
    }
    else if (u8ResetPos == 3)
    {
        MHal_VIF_DevReset(u32VifDev, E_VIF_RESET_WDMA);
        MHal_VIF_DevReset(u32VifDev, E_VIF_RESET_FIFO);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                               void *pUsrData)
{
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_PORT u32VifPort = 0;
    MI_U8 u8FpsTh = 0;
    MI_U8 u8FpsFloatTh = 0;
    MI_U8 u8VifGroup = 0;
    MI_U8 u8VifDevIdInGroup = 0;
    MI_U32 u32VifGroup = 0;
    MI_U32 u32VifDevIdInGroup = 0;

    MI_SYS_BUG_ON(2964, handle.OnPrintOut == NULL);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "debug setfpsth, argc %d < 5\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32VifPort = CamOsStrtoul((char *)argv[2], NULL, 10);
    u8FpsTh = CamOsStrtoul((char *)argv[3], NULL, 10);
    u8FpsFloatTh = CamOsStrtoul((char *)argv[4], NULL, 10);

    _MI_VIF_IMPL_GetDevIdGroupIdFromModuleDevId(u32VifDev, &u32VifGroup, &u32VifDevIdInGroup);
    u8VifGroup = u32VifGroup;
    u8VifDevIdInGroup = u32VifDevIdInGroup;

    g_stVifModRes.stGroupRes[u8VifGroup].stDevRes[u8VifDevIdInGroup].stPortRes[u32VifPort].stPortDbgInfo.u8FpsTh = u8FpsTh;
    g_stVifModRes.stGroupRes[u8VifGroup].stDevRes[u8VifDevIdInGroup].stPortRes[u32VifPort].stPortDbgInfo.u8FpsFloatTh = u8FpsFloatTh;

    handle.OnPrintOut(handle, "Dev %d, port %d set FpsTh %u FpsFloatTh %u\n", u32VifDev, u32VifPort, u8FpsTh, u8FpsFloatTh);

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_IMPL_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                               void *pUsrData)
{
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_PORT u32VifPort = 0;
    MI_U64 u64MaxPtsInterval = 0;
    MI_U64 u64MinPtsInterval = 0;
    MI_U8 u8VifGroup = 0;
    MI_U8 u8VifDevIdInGroup = 0;
    MI_U32 u32VifGroup = 0;
    MI_U32 u32VifDevIdInGroup = 0;

    MI_SYS_BUG_ON(3000, handle.OnPrintOut == NULL);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "debug set pts th, argc %d < 5\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32VifPort = CamOsStrtoul((char *)argv[2], NULL, 10);
    u64MinPtsInterval = CamOsStrtoul((char *)argv[3], NULL, 10);
    u64MaxPtsInterval = CamOsStrtoul((char *)argv[4], NULL, 10);

    _MI_VIF_IMPL_GetDevIdGroupIdFromModuleDevId(u32VifDev, &u32VifGroup, &u32VifDevIdInGroup);
    u8VifGroup = u32VifGroup;
    u8VifDevIdInGroup = u32VifDevIdInGroup;

    g_stVifModRes.stGroupRes[u8VifGroup].stDevRes[u8VifDevIdInGroup].stPortRes[u32VifPort].stPortDbgInfo.u64PtsIntervalMaxUs =
        u64MaxPtsInterval;
    g_stVifModRes.stGroupRes[u8VifGroup].stDevRes[u8VifDevIdInGroup].stPortRes[u32VifPort].stPortDbgInfo.u64PtsIntervalMinUs =
        u64MinPtsInterval;

    handle.OnPrintOut(handle, "Dev %d, port %d set pts max %llu, min %llu \n", u32VifDev, u32VifPort, u64MaxPtsInterval,
                      u64MinPtsInterval);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_VIF_IMPL_ProcFroceFifoFullCallBack(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc,
                                                            MI_U8 **argv, void *pUsrData)
{
    MI_SYS_BUG_ON(3034, handle.OnPrintOut == NULL);

    if (argc < 2)
    {
        handle.OnPrintOut(handle, "debug set force fifofull devid %d, cnt %d \n");
        return MI_SUCCESS;
    }

    g_stVifModRes.u32RestVifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    g_stVifModRes.u16NeedVifResetCnt = CamOsStrtoul((char *)argv[2], NULL, 10);

    handle.OnPrintOut(handle, "Dev %d, cnt %d \n", g_stVifModRes.u32RestVifDev, g_stVifModRes.u16NeedVifResetCnt);

    return MI_SUCCESS;
}

static inline MS_S32 _MI_VIF_IMPL_MiSysAlloc(MHal_VIF_DEV DevId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_U8 u8GroupId = MI_VIF_GET_GROUPID(DevId);
    MI_U8 u8DevIdInGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);

    MI_SYS_BUG_ON(3059, NULL == phyAddr);

    return mi_sys_PrivateDevChnHeapAlloc(g_stVifModRes.stGroupRes[u8GroupId].stDevRes[u8DevIdInGroup].hMiDev, 0, NULL,
                                         pu8Name ? pu8Name : (MS_U8 *)"vif-mhal", u32Size, phyAddr, FALSE);
}

static MS_S32 _MI_VIF_IMPL_MiSysFree(MHal_VIF_DEV DevId, MS_PHYADDR phyAddr)
{
    MI_U8 u8GroupId = MI_VIF_GET_GROUPID(DevId);
    MI_U8 u8DevIdInGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);

    return mi_sys_PrivateDevChnHeapFree(g_stVifModRes.stGroupRes[u8GroupId].stDevRes[u8DevIdInGroup].hMiDev, 0, phyAddr);
}

static inline MS_S32 _MI_VIF_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_SYS_BUG_ON(3083, NULL == pVirtAddr);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static void *_MI_VIF_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static inline void _MI_VIF_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_SYS_BUG_ON(3095, NULL == pVirtAddr);

    mi_sys_UnVmap(pVirtAddr);
}

MI_S32 MI_VIF_IMPL_Insmod(void)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32PipeId = 0;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = &g_stVifModRes;
    MI_U16 u16LowestPri = MI_VIF_MAX_PIPE_NUM;

    DBG_ENTER(3112, "");

    mi_sys_RecodeTimeStamp(3114, (char *)__FUNCTION__);
    if (pstVifModuleRes->u8InitCnt != 0)
    {
        pstVifModuleRes->u8InitCnt++;
        DBG_ERR(3117, "MI_VIF already Inited, return ok !\n");
        return MI_SUCCESS;
    }

    pstVifModuleRes->u8InitCnt++;
    memset(pstVifModuleRes->stPipeAttr, 0, sizeof(pstVifModuleRes->stPipeAttr));
    CamOsMutexInit(&pstVifModuleRes->stMutex);
    pstVifModuleRes->eCurrChipIdx = mi_sys_GetPlatFormIdx();
    pstVifModuleRes->u32ChipRevision = CamOsChipRevision();

    MI_COMMON_Print("vif chipidx %d, version %d \n", pstVifModuleRes->eCurrChipIdx, pstVifModuleRes->u32ChipRevision);

    for (u32PipeId = 0; u32PipeId < MI_VIF_MAX_PIPE_NUM; u32PipeId++)
    {
        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &pstVifModuleRes->stPipeAttr[u32PipeId];

        if (u32PipeId == 0 || u32PipeId == 2)
        {
            pstPipeAttr->u32Priority = u16LowestPri;
            u16LowestPri--;
        }
        else if (u32PipeId == 1)
        {
            pstPipeAttr->u32Priority = u16LowestPri;
            u16LowestPri--;
        }

        pstPipeAttr->u8CoreId = 0;
        pstPipeAttr->u8VifDevId = MI_VIF_DEV_ID_NONE;
    }

    DBG_ENTER(3150, "MHal_VIF_Init\n");
    if (MHal_VIF_Init() != MI_SUCCESS)
    {
        DBG_ERR(3153, " MHalVifInit failed!\n");
        MI_SYS_BUG(3154);
    }

    DBG_ENTER(3156, "MHal_VIF_RegisterGetPtsCallback\n");
    MHal_VIF_RegisterGetPtsCallback(mi_sys_GetCurPts);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DeInit(void)
{
    MI_VIF_GROUP groupId = 0;
    MI_VIF_DEV u32VifDev = 0;
    MI_VIF_PORT u32VifPort = 0;

    DBG_ENTER(3168, "");

    if (g_stVifModRes.u8InitCnt == 0)
    {
        DBG_ERR(3172, "-------------------MI_VIF already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }

    g_stVifModRes.u8InitCnt--;
    if (g_stVifModRes.u8InitCnt != 0)
    {
        DBG_WRN(3178, "have another bin connect MI_VIF not Deinit\n");
        return MI_SUCCESS;
    }

    DBG_INFO(3181, "MI_VIF_IMPL_DeInit !\n");

    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];

        if (pstGroupRes->bCreate)
        {
            for (u32VifDev = MI_VIF_MAX_GROUP_DEV_NUM; u32VifDev > 0; u32VifDev--)
            {
                MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[u32VifDev - 1];
                MI_U32 u32VifModuleDevId = groupId * MI_VIF_MAX_GROUP_DEV_NUM + u32VifDev - 1;

                if (pstDevRes->bEnable)
                {
                    for (u32VifPort = 0; u32VifPort < MI_VIF_MAX_PORT_NUM; u32VifPort++)
                    {
                        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32VifPort];
                        MI_SYS_ChnPort_t stSrcChnPort;

                        if (pstPortRes->bEnable)
                        {
                            stSrcChnPort.eModId = E_MI_MODULE_ID_VIF;
                            stSrcChnPort.u32DevId = u32VifModuleDevId;
                            stSrcChnPort.u32ChnId = 0;
                            stSrcChnPort.u32PortId = u32VifPort;
                            mi_sys_UnBindChnPort(&stSrcChnPort, NULL);

                            MI_VIF_IMPL_DisableOutputPort(u32VifModuleDevId, u32VifPort);
                        }
                    }

                    MI_VIF_IMPL_DisableDev(u32VifModuleDevId);
                }
            }

            MI_VIF_IMPL_DestroyDevGroup(groupId);
        }
    }

    DBG_ENTER(3226, "MHal_VIF_Deinit");
    if (MHal_VIF_Deinit() != MI_SUCCESS)
    {
        DBG_ERR(3229, "create MHal_VIF_Deinit failed!\n");
        MI_SYS_BUG(3230);
    }

    CamOsMutexDestroy(&g_stVifModRes.stMutex);
    g_stVifModRes.bAllPipeNeedUnmaskTogether = FALSE;

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_CreateDevGroup(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MI_VIF_DEV u32DevId = 0;
    MI_VIF_PORT u32VifPort = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i = 0, u32NoRestSize = 0;
    MI_U8 u8GroupId = 0;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    if (!pstGroupAttr)
    {
        DBG_ERR(3253, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    DBG_ENTER(3254, "groupid %d, intfmode %d workmode %d, hdrtype %d, clkedge %d, Mclk %d groupmask %d ", GroupId,
              pstGroupAttr->eIntfMode, pstGroupAttr->eWorkMode, pstGroupAttr->eHDRType, pstGroupAttr->eClkEdge,
              pstGroupAttr->eMclk, pstGroupAttr->u32GroupStitchMask);

    MI_VIF_CHECK_PARA_RANGE(3258, GroupId, 0, MI_VIF_MAX_GROUP_NUM, MI_ERR_VIF_INVALID_PARA);

    if (pstGroupAttr->u32GroupStitchMask == 0)
    {
        pstGroupAttr->u32GroupStitchMask = 1 << GroupId;
    }

    pstGroupRes = &g_stVifModRes.stGroupRes[GroupId];
    if (pstGroupRes->bCreate == TRUE)
    {
        DBG_WRN(3269, "group %d, have create \n", GroupId);
        return MI_SUCCESS;
    }

    s32Ret = _MI_VIF_IMPL_CheckGroupAttr(pstGroupAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    for (u32DevId = 0; u32DevId < MI_VIF_MAX_GROUP_DEV_NUM; u32DevId++)
    {
        MI_U32 u32VifDevId = GroupId * MI_VIF_MAX_GROUP_DEV_NUM + u32DevId;
        MI_U32 u32ModuleDevId = u32VifDevId;
        extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
        extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

        pstDevRes = &pstGroupRes->stDevRes[u32DevId];
        u32NoRestSize = sizeof(pstDevRes->stCallBackList);
        memset((MI_U8 *)pstDevRes + u32NoRestSize, 0, sizeof(MI_VIF_IMPL_DevRes_t) - u32NoRestSize);

        if (g_u32DevNeedUsePipeId[u32ModuleDevId] >= MI_VIF_MAX_PIPE_NUM)
            pstDevRes->u8NeedUsePipeId = MI_VIF_PIPE_ID_AUTO;
        else
            pstDevRes->u8NeedUsePipeId = g_u32DevNeedUsePipeId[u32ModuleDevId];

        pstDevRes->u32PipeId = MI_VIF_PIPE_ID_AUTO;

        CamOsRwsemInit(&pstDevRes->stDevMutex);

        for (u32VifPort = 0; u32VifPort < MI_VIF_MAX_PORT_NUM; u32VifPort++) pstDevRes->stPortRes[u32VifPort].u16InitAtom = 1;

        memset(&stModInfo, 0x0, sizeof(mi_sys_ModuleDevInfo_t));
        stModInfo.eModuleId = E_MI_MODULE_ID_VIF;
        stModInfo.u32DevId = u32VifDevId;
        stModInfo.u32DevInputPortNum = 0;
        stModInfo.u32DevOutputPortNum = MI_VIF_MAX_PORT_NUM;
        stModInfo.u32DevChnNum = 1;
        stModInfo.u32DevPassNum = 1;
        stModInfo.astDevPassOps[0].EnqueueAsyncOutputTask = _MI_VIF_IMPL_EnqueueOutputTaskDev;
        stModInfo.astDevPassOps[0].BarrierAsyncOutputTask = _MI_VIF_IMPL_BarrierOutputTaskDev;
        stModInfo.astDevPassOps[0].CheckOutputTaskStatus = _MI_VIF_IMPL_CheckOutputTaskStatusDev;
        stModInfo.astDevPassOps[0].DequeueOutputTask = _MI_VIF_IMPL_DequeueOutputTaskDev;
        stModInfo.astDevPassOps[0].OnPollingAsyncOutputTaskConfig = _MI_VIF_IMPL_OnPollingAsyncOutputTaskConfigDev;

        stModInfo.astDevPassOps[0].OnGetOutputPortBindCapability = _MI_VIF_IMPL_OnGetOutputPortBindCapability;
        stModInfo.astDevPassOps[0].OnBindInputPort = _MI_VIF_IMPL_OnBindInputPort;
        stModInfo.astDevPassOps[0].OnUnBindInputPortPost = _MI_VIF_IMPL_OnUnBindInputPort;
        stModInfo.astDevPassOps[0].OnBindOutputPort = _MI_VIF_IMPL_OnBindOutputPort;
        stModInfo.astDevPassOps[0].OnUnBindOutputPortPost = _MI_VIF_IMPL_OnUnBindOutputPort;

        stModInfo.u32ThreadPriority = g_threadPriority;

        stModuleProcfsOps.OnDumpDevAttr = _MI_VIF_IMPL_OnDumpDevAttr;
        stModuleProcfsOps.OnDumpChannelAttr = _MI_VIF_IMPL_OnDumpChannelAttr;
        stModuleProcfsOps.OnDumpInputPortAttr = _MI_VIF_IMPL_OnDumpInputPortAttr;
        stModuleProcfsOps.OnDumpOutPortAttr = _MI_VIF_IMPL_OnDumpOutPortAttr;
        stModuleProcfsOps.OnHelp = _MI_VIF_IMPL_OnHelp;

        pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps,
                                               MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
        if (!pstDevRes->hMiDev)
        {
            DBG_ERR(3352, "Fail to register dev[%d].", u32DevId);
            return E_MI_ERR_FAILED;
        }

        mi_sys_RegistCommand("dump", 4, _MI_VIF_IMPL_ProcDumpFrame, pstDevRes->hMiDev);
        mi_sys_RegistCommand("initatom", 3, _MI_VIF_IMPL_SetDevInitAtom, pstDevRes->hMiDev);
        mi_sys_RegistCommand("usetimer", 2, _MI_VIF_IMPL_SetVifTimer, pstDevRes->hMiDev);
        mi_sys_RegistCommand("erasebuffer", 3, _MI_VIF_IMPL_EraseBuffer, pstDevRes->hMiDev);
        mi_sys_RegistCommand("devmask", 2, _MI_VIF_IMPL_ProcMaskVif, pstDevRes->hMiDev);
        mi_sys_RegistCommand("enport", 3, _MI_VIF_IMPL_ProcEnVifPort, pstDevRes->hMiDev);
        mi_sys_RegistCommand("cfgport", 9, _MI_VIF_IMPL_ProcCfgVifPort, pstDevRes->hMiDev);
        mi_sys_RegistCommand("resethw", 2, _MI_VIF_IMPL_ProcHwReset, pstDevRes->hMiDev);
        mi_sys_RegistCommand("fpsth", 4, _MI_VIF_IMPL_ProcSetFpsThreshold, pstDevRes->hMiDev);
        mi_sys_RegistCommand("ptsth", 4, _MI_VIF_IMPL_ProcSetPtsThreshold, pstDevRes->hMiDev);
        mi_sys_RegistCommand("fifofull", 2, _MI_VIF_IMPL_ProcFroceFifoFullCallBack, pstDevRes->hMiDev);

        for (i = 0; i < E_MI_VIF_IRQ_MAX; i++)
        {
            if (!pstDevRes->stCallBackList[i].stCBListHead.pNext
                || !pstDevRes->stCallBackList[i].stCBListHead.pPrev)
            {
                CAM_OS_INIT_LIST_HEAD(&pstDevRes->stCallBackList[i].stCBListHead);
            }
        }

        if (!g_bSupportIrq)
        {
            pstDevRes->bUseTimer = TRUE;
        }

        pstDevRes->u8CoreId = 0;
    }

    for (u8GroupId = 0; u8GroupId < MI_VIF_MAX_GROUP_NUM; u8GroupId++)
    {
        MI_U32 u32SubDevId = u8GroupId;
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = &g_stVifModRes.stGroupRes[u32SubDevId].stDevRes[0];
        MHal_VIF_GroupCfg_t stMhalGroupCfgAttr;
        MHalAllocPhyMem_t stAlloc;

        if (pstGroupAttr->u32GroupStitchMask & (1 << u32SubDevId))
        {
            memset(&stMhalGroupCfgAttr, 0, sizeof(MHal_VIF_GroupCfg_t));
            stMhalGroupCfgAttr.eClkEdge = (MHal_VIF_ClkEdge_e)pstGroupAttr->eClkEdge;
            stMhalGroupCfgAttr.eHDRMode = (MHalHDRType_e)pstGroupAttr->eHDRType;
            stMhalGroupCfgAttr.eIntfMode = (MHal_VIF_IntfMode_e)pstGroupAttr->eIntfMode;
            stMhalGroupCfgAttr.eMclk = (MHal_VIF_MclkSource_e)pstGroupAttr->eMclk;
            stMhalGroupCfgAttr.eMultiplexMode = (MHal_VIF_MultiplexMode_e)pstGroupAttr->eWorkMode;
            stMhalGroupCfgAttr.eScanMode = (MHalFrameScanMode_e)pstGroupAttr->eScanMode;

            stAlloc.alloc = _MI_VIF_IMPL_MiSysAlloc;
            stAlloc.free = _MI_VIF_IMPL_MiSysFree;
            stAlloc.map = _MI_VIF_IMPL_MiSysMap;
            stAlloc.unmap = _MI_VIF_IMPL_MiSysUnMap;
            stAlloc.flush_cache = _MI_VIF_IMPL_MiSysFlashCache;

            DBG_KMSG(3426, "group%d, MHal_VIF_GroupSetConfig clkedge%d, hdrmode %d, intfmode %d, mclk %d, eMultiplexMode %d, scanmaode %d \n",
                     u32SubDevId, stMhalGroupCfgAttr.eClkEdge, stMhalGroupCfgAttr.eHDRMode, stMhalGroupCfgAttr.eIntfMode,
                     stMhalGroupCfgAttr.eMclk, stMhalGroupCfgAttr.eMultiplexMode, stMhalGroupCfgAttr.eScanMode);
            MHal_VIF_GroupSetConfig(u32SubDevId, &stMhalGroupCfgAttr, &stAlloc);

            DBG_KMSG(3434, "group%d, MHal_VIF_GroupEnable \n", u32SubDevId);
            MHal_VIF_GroupEnable(u32SubDevId);

            if (g_u32DevNeedUsePipeId[u32SubDevId * MI_VIF_MAX_GROUP_DEV_NUM] >= MI_VIF_MAX_PIPE_NUM)
                pstSubDevRes->u8NeedUsePipeId = MI_VIF_PIPE_ID_AUTO;
            else
                pstSubDevRes->u8NeedUsePipeId = g_u32DevNeedUsePipeId[u32SubDevId * MI_VIF_MAX_GROUP_DEV_NUM];

            pstSubDevRes->u32PipeId = MI_VIF_PIPE_ID_AUTO;

            if (u32SubDevId != GroupId)
            {
                for (i = 0; i < E_MI_VIF_IRQ_MAX; i++)
                {
                    if (!pstSubDevRes->stCallBackList[i].stCBListHead.pNext
                        || !pstSubDevRes->stCallBackList[i].stCBListHead.pPrev)
                    {
                        CAM_OS_INIT_LIST_HEAD(&pstSubDevRes->stCallBackList[i].stCBListHead);
                    }
                }
            }

            pstGroupRes->u32GroupMapCnt++;
        }
    }

    pstGroupRes->u8GroupId = GroupId;
    pstGroupRes->bCreate = TRUE;
    pstGroupRes->bEnable = TRUE;
    memcpy(&pstGroupRes->stGroupAttr, pstGroupAttr, sizeof(MI_VIF_GroupAttr_t));

    DBG_EXIT(3476, "");

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_CreateDevGroupExt(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GroupExtAttr_t *pstGroupOptionExtAttr)
{
    MHal_VIFDev2SnrPadMux_t stMhalVifGroup2SnrPad;
    MI_VIF_DEV vifDevIdPerGroup = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    memset(&stMhalVifGroup2SnrPad, 0x0, sizeof(MHal_VIFDev2SnrPadMux_t));

    MI_VIF_CHECK_PARA_RANGE(3492, GroupId, 0, MI_VIF_MAX_GROUP_NUM, MI_ERR_VIF_INVALID_PARA);
    if (!pstGroupOptionExtAttr)
    {
        DBG_ERR(3493, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    stMhalVifGroup2SnrPad.eSnrPad = (MHal_SNR_PAD_ID_e)pstGroupOptionExtAttr->eSensorPadID;
    for (vifDevIdPerGroup = 0; vifDevIdPerGroup < MI_VIF_MAX_GROUP_DEV_CNT; vifDevIdPerGroup++)
    {
        stMhalVifGroup2SnrPad.nPlaneId[vifDevIdPerGroup] = pstGroupOptionExtAttr->u32PlaneID[vifDevIdPerGroup];
    }
    MHal_VIF_SetVIFDev2SensorPadMux(GroupId, &stMhalVifGroup2SnrPad);

    s32Ret = MI_VIF_IMPL_CreateDevGroup(GroupId, pstGroupAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DestroyDevGroup(MI_VIF_GROUP GroupId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_DEV u32DevId = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MI_U32 u32NoRestSize = 0;
    MI_U8 u8GroupId = 0;

    DBG_ENTER(3516, "group id %d \n", GroupId);

    MI_VIF_CHECK_PARA_RANGE(3518, GroupId, 0, MI_VIF_MAX_GROUP_NUM, MI_ERR_VIF_INVALID_PARA);

    pstGroupRes = &g_stVifModRes.stGroupRes[GroupId];
    if (pstGroupRes->bCreate == FALSE)
    {
        DBG_WRN(3524, "group %d, NOT create \n", GroupId);
        return MI_SUCCESS;
    }

    for (u32DevId = 0; u32DevId < MI_VIF_MAX_GROUP_DEV_NUM; u32DevId++)
    {
        pstDevRes = &pstGroupRes->stDevRes[u32DevId];
        if (pstDevRes->bEnable == TRUE)
        {
            DBG_ERR(3533, "group %d, DevInGroup %d, still enable, need first disable all dev by MI_VIF_IMPL_DisableDev \n", GroupId, u32DevId);
            return MI_ERR_VIF_FAILED_DEVNOTDISABLE;
        }
    }

    for (u8GroupId = 0; u8GroupId < MI_VIF_MAX_GROUP_NUM; u8GroupId++)
    {
        if ((pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << u8GroupId)) && pstGroupRes->bEnable == TRUE)
        {
            DBG_KMSG(3548, "group%d, MHal_VIF_GroupDisable \n", u8GroupId);
            MHal_VIF_GroupReset(u8GroupId, E_VIF_GROUP_RESET_AFIFO);
            MHal_VIF_GroupDisable(u8GroupId);
        }
    }

    for (u32DevId = 0; u32DevId < MI_VIF_MAX_GROUP_DEV_NUM; u32DevId++)
    {
        MI_U32 u32PipeId;

        pstDevRes = &pstGroupRes->stDevRes[u32DevId];
        u32PipeId = pstDevRes->u32PipeId;
        if (u32PipeId < MI_VIF_MAX_PIPE_NUM)
        {
            MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[u32PipeId];

            pstPipeAttr->u8VifDevId = MI_VIF_DEV_ID_NONE;
            pstPipeAttr->bUsed = FALSE;
            pstDevRes->u32PipeId = MI_VIF_PIPE_ID_AUTO;
        }

        s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3576, "mi_sys_UnRegisterDev :d%d %X\n", u32DevId, s32Ret);
        }

        CamOsRwsemDeinit(&pstDevRes->stDevMutex);
        u32NoRestSize = sizeof(pstDevRes->stCallBackList);
        memset((MI_U8 *)pstDevRes + u32NoRestSize, 0, sizeof(MI_VIF_IMPL_DevRes_t) - u32NoRestSize);
        pstDevRes->hMiDev = NULL;
    }

    pstGroupRes->u8GroupId = 0xff;
    pstGroupRes->bCreate = FALSE;
    pstGroupRes->eBindSnrPadId = E_MI_VIF_SNRPAD_ID_NA;
    pstGroupRes->bEnable = FALSE;
    memset(&pstGroupRes->stGroupAttr, 0x0, sizeof(MI_VIF_GroupAttr_t));
    pstGroupRes->u32GroupMapCnt = 0;

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;

    DBG_ENTER(3601, "groupId %d \n", GroupId);

    MI_VIF_CHECK_PARA_RANGE(3603, GroupId, 0, MI_VIF_MAX_GROUP_NUM, MI_ERR_VIF_INVALID_PARA);
    if (!pstGroupAttr)
    {
        DBG_ERR(3604, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstGroupRes = &g_stVifModRes.stGroupRes[GroupId];
    memcpy(pstGroupAttr, &pstGroupRes->stGroupAttr, sizeof(MI_VIF_GroupAttr_t));

    DBG_EXIT(3610, "groupid %d, intfmode %d workmode %d, hdrtype %d, clkedge %d, Mclk %d ", GroupId, pstGroupAttr->eIntfMode,
             pstGroupAttr->eWorkMode, pstGroupAttr->eHDRType, pstGroupAttr->eClkEdge, pstGroupAttr->eMclk);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MHalPixelFormat_e eMhalPixFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
    MHalDataPrecision_e eMhalDataPrec = E_MHAL_DATA_PRECISION_MAX;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstDevAttr)
    {
        DBG_ERR(3627, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    DBG_ENTER(3629, "dev %d, inputpixel %d, inputrect(%d,%d,%d,%d), H2T1P %d, eField %d\n", DevId, pstDevAttr->eInputPixel,
              pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y, pstDevAttr->stInputRect.u16Width,
              pstDevAttr->stInputRect.u16Height, pstDevAttr->bEnH2T1PMode, pstDevAttr->eField);

    MI_VIF_CHECK_PARA_RANGE(3633, DevId, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_DEVID);

    pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];

    MI_VIF_DEV_DOWN_WRITE(3638, pstDevRes);

    if (pstGroupRes->bCreate != TRUE)
    {
        DBG_ERR(3642, "Group %d not create\n", groupId);
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTDISABLE;
        goto EXIT;
    }

    if (pstDevRes->bEnable == TRUE)
    {
        DBG_ERR(3649, "Device is enable status, cannot change DevAttr, need MI_VIF_DisableDevfirst \n");
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTDISABLE;
        goto EXIT;
    }

    s32Ret = _MI_VIF_IMPL_CheckDevAttr(DevId, pstDevAttr);
    if (s32Ret != MI_SUCCESS)
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        goto EXIT;
    }

    s32Ret = _MI_VIF_IMPL_TransPixelFormatToMhal(pstDevAttr->eInputPixel, &eMhalPixFormat, &eMhalDataPrec);
    if (s32Ret != MI_SUCCESS)
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        goto EXIT;
    }

    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = NULL;
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = NULL;
        MI_U32 u32SubDevId = 0;
        MHal_VIF_DevCfg_t stMhalDevCfg;

        for (u32SubDevId = 0; u32SubDevId < MI_VIF_MAX_GROUP_NUM; u32SubDevId++)
        {
            pstSubGroupRes = &g_stVifModRes.stGroupRes[u32SubDevId];
            pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];

            if (pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << u32SubDevId))
            {
                MI_U32 u32VifDevId = u32SubDevId * MI_VIF_MAX_GROUP_DEV_NUM + devIdPerGroup;

                memcpy(&pstSubDevRes->stDevAttr, pstDevAttr, sizeof(MI_VIF_DevAttr_t));
                pstSubDevRes->stDevAttr.stInputRect.u16X = ALIGN_DOWN(pstDevAttr->stInputRect.u16X, 2);
                pstSubDevRes->stDevAttr.stInputRect.u16Y = ALIGN_DOWN(pstDevAttr->stInputRect.u16Y, 2);
                pstSubDevRes->stDevAttr.stInputRect.u16Width = ALIGN_DOWN(pstDevAttr->stInputRect.u16Width, 2);
                pstSubDevRes->stDevAttr.stInputRect.u16Height = ALIGN_DOWN(pstDevAttr->stInputRect.u16Height, 2);

                memset(&stMhalDevCfg, 0x0, sizeof(MHal_VIF_DevCfg_t));
                stMhalDevCfg.stCapRect.u16X = pstSubDevRes->stDevAttr.stInputRect.u16X;
                stMhalDevCfg.stCapRect.u16Y = pstSubDevRes->stDevAttr.stInputRect.u16Y;
                stMhalDevCfg.stCapRect.u16Width = pstSubDevRes->stDevAttr.stInputRect.u16Width;
                if (pstDevAttr->eField == E_MI_SYS_FIELDTYPE_BOTH)
                {
                    stMhalDevCfg.stCapRect.u16Height = pstSubDevRes->stDevAttr.stInputRect.u16Height / 2;
                }
                else
                {
                    stMhalDevCfg.stCapRect.u16Height = pstSubDevRes->stDevAttr.stInputRect.u16Height;
                }

                stMhalDevCfg.ePixFormat = eMhalPixFormat;
                stMhalDevCfg.eDataPrec = eMhalDataPrec;
                if (pstDevAttr->eField == E_MI_SYS_FIELDTYPE_TOP || pstDevAttr->eField == E_MI_SYS_FIELDTYPE_BOTTOM)
                {
                    stMhalDevCfg.eFrameRate = E_MHAL_VIF_FRAMERATE_HALF;
                }

                DBG_KMSG(3704, "MHal_VIF_DevSetConfig Dev%d, cap(%d,%d,%d,%d), MhalPixel %d, dataprec %d,framerate %d \n", u32VifDevId,
                         stMhalDevCfg.stCapRect.u16X, stMhalDevCfg.stCapRect.u16Y, stMhalDevCfg.stCapRect.u16Width,
                         stMhalDevCfg.stCapRect.u16Height, stMhalDevCfg.ePixFormat, stMhalDevCfg.eDataPrec, stMhalDevCfg.eFrameRate);

                MHal_VIF_DevSetConfig(u32VifDevId, &stMhalDevCfg);

                memcpy(&pstSubDevRes->stMhalDevAttr, &stMhalDevCfg, offsetof(MHal_VIF_DevCfg_t, u32FrameModeLineCount));
                pstSubDevRes->u8DevId = u32VifDevId;
            }
        }
    }

EXIT:
    MI_VIF_DEV_UP_WRITE(3715, pstDevRes);

    DBG_EXIT(3717, "");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);

    DBG_ENTER(3726, "dev %d\n", DevId);

    MI_VIF_CHECK_PARA_RANGE(3728, DevId, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_DEVID);
    if (!pstDevAttr)
    {
        DBG_ERR(3729, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDevRes = &g_stVifModRes.stGroupRes[groupId].stDevRes[devIdPerGroup];

    MI_VIF_DEV_DOWN_WRITE(3732, pstDevRes);
    memcpy(pstDevAttr, &pstDevRes->stDevAttr, sizeof(MI_VIF_DevAttr_t));
    DBG_EXIT(3735, "dev %d, inputpixel %d, inputrect(%d,%d,%d,%d), fieldtype %d, H2T1Pmode %d\n", DevId, pstDevAttr->eInputPixel,
             pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y, pstDevAttr->stInputRect.u16Width,
             pstDevAttr->stInputRect.u16Height, pstDevAttr->eField, pstDevAttr->bEnH2T1PMode);
    MI_VIF_DEV_UP_WRITE(3739, pstDevRes);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_VIF_IMPL_DevRes_t *pstDevRes = NULL;
    MHal_VIF_EventType_e eCallBackEvenType = E_VIF_EVENT_FRAME_START;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_PARA_RANGE(3753, DevId, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_DEVID);

    pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(3754, "Dev%d is not created\n", DevId);
        return MI_ERR_VIF_INVALID_DEVID;
    }

    MI_VIF_DEV_DOWN_WRITE(3757, pstDevRes);

    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = NULL;
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = NULL;
        MI_U32 u32SubDevId = 0;

        for (u32SubDevId = 0; u32SubDevId < MI_VIF_MAX_GROUP_NUM; u32SubDevId++)
        {
            MI_U32 u32VifDevId = u32SubDevId * MI_VIF_MAX_GROUP_DEV_NUM + devIdPerGroup;

            pstSubGroupRes = &g_stVifModRes.stGroupRes[u32SubDevId];
            pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];

            if (!(pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << u32SubDevId)))
            {
                continue;
            }

            if (pstSubDevRes->bEnable == TRUE)
            {
                continue;
            }

            if (pstSubDevRes->stDevAttr.stInputRect.u16Width == 0 || pstSubDevRes->stDevAttr.stInputRect.u16Height == 0)
            {
                DBG_ERR(3777, "dev%d DevAttr input width %d, height %d, invalid, need MI_VIF_SetDevAttr first\n", u32VifDevId,
                        pstSubDevRes->stDevAttr.stInputRect.u16Width, pstSubDevRes->stDevAttr.stInputRect.u16Height);
                s32Ret = MI_ERR_VIF_FAILED_NOTCONFIG;
                goto EXIT;
            }

            DBG_KMSG(3783, "MHal_VIF_DevEnable Dev%d\n", u32VifDevId);
            if (MHal_VIF_DevEnable(u32VifDevId) != MI_SUCCESS)
            {
                DBG_ERR(3786, "MHal_VIF_DevEnable dev%d failed!\n", u32VifDevId);
                s32Ret = E_MI_ERR_FAILED;
                goto EXIT;
            }

            eCallBackEvenType = E_VIF_EVENT_FRAME_START;
            DBG_ENTER(3791, "MHal_VIF_RegisterEventCallback:DevId %d, eCallBackEvenType %d\n", u32VifDevId, eCallBackEvenType);
            MHal_VIF_RegisterEventCallback(u32VifDevId, eCallBackEvenType, _MI_VIF_IMPL_FrameStartCallback, 0, pstSubDevRes);

            MHal_VIF_RegisterEventCallback(u32VifDevId, E_VIF_EVENT_FRAME_END, _MI_VIF_IMPL_FrameEndCallback, 0, pstSubDevRes);

            MHal_VIF_RegisterEventCallback(u32VifDevId, E_VIF_EVENT_LINE_COUNT_HIT0, _MI_VIF_IMPL_FrameLineCountCallback, 0, pstSubDevRes);

            eCallBackEvenType = E_VIF_EVENT_FIFO_FULL;
            DBG_ENTER(3800, "MHal_VIF_RegisterEventCallback:vif DevId %d, eCallBackEvenType %d\n", DevId, eCallBackEvenType);
            MHal_VIF_RegisterEventCallback(u32VifDevId, eCallBackEvenType, _MI_VIF_IMPL_FifoFullCallback, 0, pstSubDevRes);

            pstSubDevRes->bEnable = TRUE;
            pstSubDevRes->u32MainDevId = DevId;
        }
    }

    MI_SYS_BUG_ON(3808, MI_SUCCESS != mi_sys_EnableChannel(pstDevRes->hMiDev, 0));

EXIT:
    MI_VIF_DEV_UP_WRITE(3811, pstDevRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MI_U8 u8PortId = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bHavePortEnable = FALSE;

    MI_VIF_CHECK_PARA_RANGE(3825, DevId, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_DEVID);
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(3826, "Dev%d is not created\n", DevId);
        return MI_ERR_VIF_INVALID_DEVID;
    }

    for (u8PortId = 0; u8PortId < MI_VIF_MAX_PORT_NUM; u8PortId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u8PortId];

        if (pstPortRes->bEnable == TRUE)
            bHavePortEnable = TRUE;
    }

    if (bHavePortEnable == TRUE)
        _MI_VIF_IMPL_DisableAllOutputPort(DevId);

    MI_VIF_DEV_DOWN_WRITE(3845, pstDevRes);
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = NULL;
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = NULL;
        MI_U32 u32SubDevId = 0;

        for (u32SubDevId = 0; u32SubDevId < MI_VIF_MAX_GROUP_NUM; u32SubDevId++)
        {
            pstSubGroupRes = &g_stVifModRes.stGroupRes[u32SubDevId];
            pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];

            if (pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << u32SubDevId))
            {
                DBG_ENTER(3857, "VifDev:%d bEnable:%d\n", DevId, pstSubDevRes->bEnable);
                if (pstSubDevRes->bEnable == TRUE)
                {
                    MI_U32 u32PipeId = pstSubDevRes->u32PipeId;
                    MI_U32 u32MhalDevId = u32SubDevId * MI_VIF_MAX_GROUP_DEV_NUM + devIdPerGroup;

                    DBG_KMSG(3862, "MHal_VIF_InputMask:group%d u8DevId %d  TRUE\n", u32SubDevId, u32MhalDevId);
                    if (MI_SUCCESS != MHal_VIF_InputMask(u32MhalDevId, TRUE))
                    {
                        DBG_ERR(3865, "VIF Dev %d, mask fail \n", u32MhalDevId);
                    }

                    if (u32PipeId < MI_VIF_MAX_PIPE_NUM)
                    {
                        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[u32PipeId];
                        MHal_VIF_PipeCfg_t *pstPipeCfg = &pstPipeAttr->stPipecfg;

                        if (pstPipeCfg->u32PipeEnable == TRUE)
                        {
                            pstPipeCfg->u32PipeEnable = FALSE;
                            pstPipeCfg->u32H_DNSample_EN = FALSE;
                            DBG_KMSG(3879, "MHal_VIF_PipeSetConfig Dev%d, pipe %d, setcfg pipeen %d, DNsample %d \n", u32MhalDevId,
                                     u32PipeId, pstPipeCfg->u32PipeEnable, pstPipeCfg->u32H_DNSample_EN);
                            if (MI_SUCCESS != MHal_VIF_PipeSetConfig(u32MhalDevId, u32PipeId, pstPipeCfg))
                            {
                                DBG_ERR(3883, "MHal_VIF_PipeSetConfig failed!\n");
                                MI_SYS_BUG(3884);
                            }

                            pstPipeAttr->u8VifDevId = MI_VIF_DEV_ID_NONE;
                            pstPipeAttr->bUsed = FALSE;
                            pstSubDevRes->u32PipeId = MI_VIF_PIPE_ID_AUTO;

                            if (pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                            {
                                if (u32PipeId == MI_VIF_MAX_PIPE_NUM - 1)
                                {
                                    DBG_ERR(3896, "group%d Dev%d, pipe %d, HDRType %d,\n", u32SubDevId, u32MhalDevId, u32PipeId,
                                            pstGroupRes->stGroupAttr.eHDRType);
                                }
                                else
                                {
                                    MI_U32 u32PipeHdr = u32PipeId + 1;
                                    MI_VIF_IMPL_PipeAttr_t *pstPipeAttrHdr = &g_stVifModRes.stPipeAttr[u32PipeHdr];

                                    if (pstPipeAttrHdr->u8VifDevId == u32MhalDevId)
                                    {
                                        pstPipeAttrHdr->u8VifDevId = MI_VIF_DEV_ID_NONE;
                                        pstPipeAttrHdr->bUsed = FALSE;
                                        pstPipeAttrHdr->stPipecfg.u32PipeEnable = FALSE;
                                        pstPipeAttrHdr->stPipePortCfg[0].u32Port_EN = FALSE;
                                    }
                                }
                            }
                        }
                    }

                    DBG_KMSG(3915, "MHal_VIF_DevDisable:dev %d\n", u32MhalDevId);
                    if (MI_SUCCESS != MHal_VIF_DevDisable(u32MhalDevId))
                    {
                        DBG_ERR(3918, "DisableDev failed!\n");
                        s32Ret = E_MI_ERR_FAILED;
                        goto EXIT;
                    }

                    pstSubDevRes->bEnable = FALSE;
                }
            }
        }
    }

    MI_SYS_BUG_ON(3926, MI_SUCCESS != mi_sys_DisableChannel(pstDevRes->hMiDev, 0));
    DBG_EXIT(3927, "DevId: %d isEnable: %d\n", DevId, pstDevRes->bEnable);

EXIT:
    MI_VIF_DEV_UP_WRITE(3930, pstDevRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_SetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_S32 s32Ret = MI_SUCCESS;
    MHalPixelFormat_e eMhalPixFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
    MHalDataPrecision_e eMhalDataPrec = E_MHAL_DATA_PRECISION_MAX;
    MI_VIF_OutputPortAttr_t stOutPutPortAttr;

    memset(&stOutPutPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));

    if (!pstAttr)
    {
        DBG_ERR(3948, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    DBG_ENTER(3950, "Dev:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),pixel %d,framerate %d\n", DevId, PortId,
              pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width, pstAttr->stCapRect.u16Height,
              pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height, pstAttr->ePixFormat, pstAttr->eFrameRate);

    MI_VIF_CHECK_PARA_RANGE(3955, DevId, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_CHNID);
    MI_VIF_CHECK_PARA_RANGE(3956, PortId, 0, MI_VIF_MAX_PORT_NUM, MI_ERR_VIF_INVALID_PORTID);

    pstPortRes->eUserPixel = pstAttr->ePixFormat;

    MI_VIF_DEV_DOWN_WRITE(3964, pstDevRes);

    if (!pstDevRes->bEnable)
    {
        DBG_ERR(3968, "dev %d not enabled!\n", DevId);
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
        goto EXIT;
    }

    if (pstPortRes->bEnable == TRUE)
    {
        DBG_ERR(3975, "Port is enable status, cannot change PortAttr, need MI_VIF_DisableOutputPort first \n");
        s32Ret = MI_ERR_VIF_FAILED_PORTNOTDISABLE;
        goto EXIT;
    }

    memcpy(&stOutPutPortAttr, pstAttr, sizeof(MI_VIF_OutputPortAttr_t));
    stOutPutPortAttr.stCapRect.u16Height = pstAttr->stCapRect.u16Height & ~0x1;
    stOutPutPortAttr.stDestSize.u16Height = pstAttr->stDestSize.u16Height & ~0x1;

    if (MI_SUCCESS != _MI_VIF_IMPL_CheckPortAttr(DevId, PortId, &stOutPutPortAttr, &pstDevRes->stDevAttr))
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        goto EXIT;
    }

    s32Ret = _MI_VIF_IMPL_TransPixelFormatToMhal(stOutPutPortAttr.ePixFormat, &eMhalPixFormat, &eMhalDataPrec);
    if (s32Ret != MI_SUCCESS)
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        goto EXIT;
    }

    if (PortId == 1)
    {
        if (!(eMhalPixFormat >= E_MHAL_PIXEL_FRAME_RGB_BAYER_RG && eMhalPixFormat <= E_MHAL_PIXEL_FRAME_RGB_BAYER_GB)
            || eMhalDataPrec != E_MHAL_DATA_PRECISION_12BPP)
        {
            DBG_ERR(4003, "port1 only support bayer 12bit format \n");
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
            goto EXIT;
        }
    }

    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_stVifModRes.stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[PortId];

        if (pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << groupId))
        {
            memcpy(&pstSubDevPortRes->stOrgOutputPortAttr, &stOutPutPortAttr, sizeof(MI_VIF_OutputPortAttr_t));
            pstSubDevPortRes->eMhalPixFormat = eMhalPixFormat;
            pstSubDevPortRes->eMhalDataPrec = eMhalDataPrec;
            pstSubDevPortRes->u8PortId = PortId;
        }
    }

    DBG_EXIT(4031, "");

EXIT:
    MI_VIF_DEV_UP_WRITE(4035, pstDevRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];

    DBG_ENTER(4047, "Dev:%d,Port:%d\n", DevId, PortId);

    MI_VIF_CHECK_PARA_RANGE(4049, DevId, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_CHNID);
    MI_VIF_CHECK_PARA_RANGE(4050, PortId, 0, MI_VIF_MAX_PORT_NUM, MI_ERR_VIF_INVALID_PORTID);
    if (!pstAttr)
    {
        DBG_ERR(4051, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    MI_VIF_DEV_DOWN_WRITE(4056, pstDevRes);
    memcpy(pstAttr, &pstPortRes->stOrgOutputPortAttr, sizeof(MI_VIF_OutputPortAttr_t));
    pstAttr->ePixFormat = pstPortRes->eUserPixel;
    MI_VIF_DEV_UP_WRITE(4059, pstDevRes);

    DBG_EXIT(4061, "Dev:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),pixel %d,framerate %d\n", DevId, PortId,
             pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width, pstAttr->stCapRect.u16Height,
             pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height, pstAttr->ePixFormat, pstAttr->eFrameRate);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_FrameBufExtraConfig_t stPortExtAlignCfg;

    memset(&stPortExtAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));

    DBG_ENTER(4079, "Dev:%d,Port:%d\n", DevId, PortId);

    MI_VIF_CHECK_PARA_RANGE(4081, DevId, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_CHNID);
    MI_VIF_CHECK_PARA_RANGE(4082, PortId, 0, MI_VIF_MAX_PORT_NUM, MI_ERR_VIF_INVALID_PORTID);
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(4083, "Dev%d is not created\n", DevId);
        return MI_ERR_VIF_INVALID_DEVID;
    }

    MI_VIF_DEV_DOWN_WRITE(4087, pstDevRes);

    if (!pstGroupRes->bCreate || !pstDevRes->bEnable)
    {
        DBG_ERR(4091, "Group %d dev %d not enabled!\n", groupId, DevId);
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
        goto EXIT;
    }

    if (pstPortRes->bEnable == TRUE)
    {
        DBG_WRN(4098, "Dev %d, port %d have enable \n", DevId, PortId);
        s32Ret = MI_SUCCESS;
        goto EXIT;
    }

    if (pstPortRes->stOrgOutputPortAttr.stDestSize.u16Width == 0
        || pstPortRes->stOrgOutputPortAttr.stDestSize.u16Height == 0)
    {
        DBG_ERR(4106, "Dev %d port %d not set output attr!\n", DevId, PortId);
        s32Ret = MI_ERR_VIF_FAILED_NOTCONFIG;
        goto EXIT;
    }

    if (PortId == 1
        && g_stVifModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6 && g_stVifModRes.u32ChipRevision == 0)
    {
        g_stVifModRes.bAllPipeNeedUnmaskTogether = TRUE;
    }

    MI_SYS_BUG_ON(4119, MI_SUCCESS != mi_sys_EnableOutputPort(pstDevRes->hMiDev, 0, 0, PortId));

    stPortExtAlignCfg.u16BufHAlignment = 16;
    stPortExtAlignCfg.u16BufVAlignment = 2;
    stPortExtAlignCfg.u16BufChromaAlignment = 1;
    stPortExtAlignCfg.bClearPadding = FALSE;
    mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, 0, 0, PortId, &stPortExtAlignCfg);

    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_stVifModRes.stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[PortId];

        if (pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << groupId))
        {
            CamOsAtomicSet(&pstSubDevPortRes->stAtomTask, 0);
            pstSubDevPortRes->bEnable = TRUE;
        }
    }

    _MI_VIF_IMPL_FrameStartCallback(DevId, E_VIF_EVENT_FRAME_START, NULL, pstDevRes);
    s32Ret = MI_SUCCESS;

EXIT:
    MI_VIF_DEV_UP_WRITE(4146, pstDevRes);

    DBG_EXIT(4148, "");

    return s32Ret;
}

static inline MI_S32 _MI_VIF_IMPL_DisableAllOutputPort(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VIF_PORT portId = 0;

    DBG_ENTER(4163, "Dev%d, disable all port \n", DevId);

    MI_VIF_DEV_DOWN_WRITE(4168, pstDevRes);
    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_stVifModRes.stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];

        if (pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << groupId))
        {
            DBG_KMSG(4180, "MHal_VIF_InputMask:group%d u8DevId %d  TRUE\n", groupId, pstSubDevRes->u8DevId);
            if (MI_SUCCESS != MHal_VIF_InputMask(pstSubDevRes->u8DevId, TRUE))
            {
                DBG_ERR(4183, "VIF Dev %d, mask fail \n", pstSubDevRes->u8DevId);
            }

            for (portId = 0; portId < MI_VIF_MAX_PORT_NUM; portId++)
            {
                MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[portId];

                if (pstSubDevPortRes->bEnable)
                {
                    pstSubDevPortRes->bEnable = FALSE;

                    if (pstSubDevRes->u32PipeId < MI_VIF_MAX_PIPE_NUM)
                    {
                        MI_U32 u32PipeId = pstSubDevRes->u32PipeId;
                        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[u32PipeId];
                        MHal_VIF_PortCfg_t *pstPipePortCfg = &pstPipeAttr->stPipePortCfg[portId];

                        if (pstPipePortCfg->u32Port_EN == TRUE)
                        {
                            pstPipePortCfg->u32Port_EN = FALSE;
                            DBG_KMSG(4208, "MHal_VIF_PortSetConfig:vif port %d, set disable\n", portId);
                            if (MI_SUCCESS != MHal_VIF_PortSetConfig(u32PipeId, portId, pstPipePortCfg))
                            {
                                DBG_ERR(4211, "MHal_VIF_PortSetConfig failed!\n");
                                MI_SYS_BUG(4212);
                            }
                        }
                    }
                    else
                    {
                        DBG_WRN(4220, "dev %d pipe %d, over range max %d, not pipeport disable\n", DevId,
                                pstSubDevRes->u32PipeId, MI_VIF_MAX_PIPE_NUM);
                    }
                }
            }
        }
    }
    MI_VIF_DEV_UP_WRITE(4227, pstDevRes);

    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = NULL;
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = NULL;
        MI_U32 u32SubDevId = 0;

        for (u32SubDevId = 0; u32SubDevId < MI_VIF_MAX_GROUP_NUM; u32SubDevId++)
        {
            pstSubGroupRes = &g_stVifModRes.stGroupRes[u32SubDevId];
            pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];

            if (pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << u32SubDevId))
            {
                for (portId = 0; portId < MI_VIF_MAX_PORT_NUM; portId++)
                {
                    MI_VIF_IMPL_PortRes_t *pstSubPortRes = &pstSubDevRes->stPortRes[portId];
                    MI_VIF_IMPL_PortDbgInfo_t *pstSubPortDbgInfo = &pstSubPortRes->stPortDbgInfo;
                    MI_U8 u8AtomCnt = 51;

                    while (CamOsAtomicRead(&pstSubPortRes->stAtomTask))
                    {
                        u8AtomCnt--;
                        _MI_VIF_IMPL_FrameStartCallback(u32SubDevId * MI_VIF_MAX_GROUP_DEV_NUM + devIdPerGroup, E_VIF_EVENT_FRAME_START,
                                                        NULL, pstSubDevRes);
                        if (u8AtomCnt == 0)
                        {
                            DBG_WRN(4256, "group%d Dev %d port %d try 50, mhal not return %d buffer\n", u32SubDevId, devIdPerGroup,
                                    portId, CamOsAtomicRead(&pstSubPortRes->stAtomTask));
                            break;
                        }
                        CamOsMsSleep(20);
                    }

                    pstSubPortDbgInfo->u8PortFps = 0;
                    pstSubPortDbgInfo->u8FloatFps = 0;
                    pstSubPortRes->u32QueryFrameNum = 0;
                    pstSubPortRes->bFrc = FALSE;

                    MI_SYS_BUG_ON(4267, MI_SUCCESS != mi_sys_DisableOutputPort(pstDevRes->hMiDev, 0, 0, portId));
                }
            }
        }
    }

    DBG_EXIT(4271, "");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_PARA_RANGE(4282, DevId, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_DEVID);
    MI_VIF_CHECK_PARA_RANGE(4283, PortId, 0, MI_VIF_MAX_PORT_NUM, MI_ERR_VIF_INVALID_PORTID);
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(4284, "Dev%d is not created, port %d\n", DevId, PortId);
        return MI_ERR_VIF_INVALID_DEVID;
    }

    DBG_ENTER(4285, "Dev%d, port %d \n", DevId, PortId);

    MI_VIF_DEV_DOWN_WRITE(4290, pstDevRes);
    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_stVifModRes.stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[PortId];

        if (pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << groupId))
        {
            if (pstSubDevPortRes->bEnable)
            {
                pstSubDevPortRes->bEnable = FALSE;

                if (pstSubDevRes->u32PipeId < MI_VIF_MAX_PIPE_NUM)
                {
                    MI_U32 u32PipeId = pstSubDevRes->u32PipeId;
                    MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_stVifModRes.stPipeAttr[u32PipeId];
                    MHal_VIF_PortCfg_t *pstPipePortCfg = &pstPipeAttr->stPipePortCfg[PortId];
                    MI_U8 u8PortIndex = 0;
                    MI_BOOL bHavePortEn = FALSE;

                    if (pstPipePortCfg->u32Port_EN == TRUE)
                    {
                        for (u8PortIndex = 0; u8PortIndex < MI_VIF_MAX_PORT_NUM; u8PortIndex++)
                        {
                            if (pstSubDevRes->stPortRes[u8PortIndex].bEnable == TRUE)
                            {
                                bHavePortEn = TRUE;
                                break;
                            }
                        }

                        DBG_KMSG(4329, "MHal_VIF_InputMask:group%d u8DevId %d  TRUE\n", groupId, pstSubDevRes->u8DevId);
                        if (MI_SUCCESS != MHal_VIF_InputMask(pstSubDevRes->u8DevId, TRUE))
                        {
                            DBG_ERR(4332, "VIF Dev %d, mask fail \n", pstSubDevRes->u8DevId);
                        }

                        pstSubDevRes->bNeedVifUnmask = bHavePortEn;
                        pstPipePortCfg->u32Port_EN = FALSE;
                        DBG_KMSG(4350, "MHal_VIF_PortSetConfig:vif port %d, set disable\n", PortId);
                        if (MI_SUCCESS != MHal_VIF_PortSetConfig(u32PipeId, PortId, pstPipePortCfg))
                        {
                            DBG_ERR(4353, "MHal_VIF_PortSetConfig failed!\n");
                            MI_SYS_BUG(4354);
                        }
                    }
                }
                else
                {
                    DBG_WRN(4362, "dev %d pipe %d, over range max %d, not pipeport disable\n", DevId, pstSubDevRes->u32PipeId,
                            MI_VIF_MAX_PIPE_NUM);
                }
            }
        }
    }
    MI_VIF_DEV_UP_WRITE(4368, pstDevRes);

    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = NULL;
        MI_VIF_IMPL_DevRes_t *pstSubDevRes = NULL;
        MI_VIF_IMPL_PortRes_t *pstSubPortRes = NULL;
        MI_VIF_IMPL_PortDbgInfo_t *pstSubPortDbgInfo = NULL;
        MI_U32 u32SubDevId = 0;
        MI_U8 u8AtomCnt = 0;

        for (u32SubDevId = 0; u32SubDevId < MI_VIF_MAX_GROUP_NUM; u32SubDevId++)
        {
            pstSubGroupRes = &g_stVifModRes.stGroupRes[u32SubDevId];
            pstSubDevRes = &pstSubGroupRes->stDevRes[devIdPerGroup];
            pstSubPortRes = &pstSubDevRes->stPortRes[PortId];
            pstSubPortDbgInfo = &pstSubPortRes->stPortDbgInfo;

            if (pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << u32SubDevId))
            {
                u8AtomCnt = 51;
                while (CamOsAtomicRead(&pstSubPortRes->stAtomTask))
                {
                    u8AtomCnt--;
                    _MI_VIF_IMPL_FrameStartCallback(u32SubDevId * MI_VIF_MAX_GROUP_DEV_NUM + devIdPerGroup, E_VIF_EVENT_FRAME_START, NULL,
                                                    pstSubDevRes);
                    if (u8AtomCnt == 0)
                    {
                        DBG_WRN(4394, "group%d Dev %d port %d try 50, mhal not return %d buffer\n", u32SubDevId, devIdPerGroup, PortId,
                                CamOsAtomicRead(&pstSubPortRes->stAtomTask));
                        break;
                    }
                    CamOsMsSleep(20);
                }

                pstSubPortDbgInfo->u8PortFps = 0;
                pstSubPortDbgInfo->u8FloatFps = 0;
                pstSubPortRes->u32QueryFrameNum = 0;
                pstSubPortRes->bFrc = FALSE;
            }
        }
    }

    MI_SYS_BUG_ON(4406, MI_SUCCESS != mi_sys_DisableOutputPort(pstDevRes->hMiDev, 0, 0, PortId));

    DBG_EXIT(4408, "");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_Query(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_DevPortStat_t *pstStat)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_S32 s32Ret = MI_SUCCESS;
    MHal_VIF_PortStat_t stMhalPortStat;

    memset(&stMhalPortStat, 0, sizeof(MHal_VIF_PortStat_t));
    MI_VIF_CHECK_PARA_RANGE(4422, DevId, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_DEVID);
    MI_VIF_CHECK_PARA_RANGE(4423, PortId, 0, MI_VIF_MAX_PORT_NUM, MI_ERR_VIF_INVALID_PORTID);
    if (!pstStat)
    {
        DBG_ERR(4424, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    if (!pstDevRes->bEnable || !pstPortRes->bEnable)
    {
        DBG_ERR(4432, "Dev %d, port %d not enable \n", DevId, PortId);
        return s32Ret;
    }

    MI_VIF_DEV_DOWN_WRITE(4436, pstDevRes);

    pstStat->bEnable = pstPortRes->bEnable;
    pstStat->u32PicHeight = pstPortRes->stOrgOutputPortAttr.stDestSize.u16Height;
    pstStat->u32PicWidth = pstPortRes->stOrgOutputPortAttr.stDestSize.u16Width;
    pstStat->u32FrameRate = pstPortRes->stPortDbgInfo.u8PortFps;
    pstStat->u32IntCnt = pstDevRes->u32ISRNum;

    if (pstDevRes->u32PipeId < MI_VIF_MAX_PIPE_NUM)
    {
        if (MI_SUCCESS == MHal_VIF_PortStatQuery(pstDevRes->u32PipeId, PortId, &stMhalPortStat))
        {
            pstStat->u32VbFail = stMhalPortStat.u32VbFail;
            pstStat->u32LostInt = stMhalPortStat.nDropFrameCnt;
        }
        else
        {
            pstStat->u32VbFail = 0;
            pstStat->u32LostInt = 0;
            DBG_ERR(4460, "pipe%d port %d get vbfail lostin cnt err \n");
        }
    }

    MI_VIF_DEV_UP_WRITE(4466, pstDevRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevStatus(MI_VIF_DEV DevId, MI_VIF_DevStatus_t *pstVifDevStatus)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MHal_VIFDev2SnrPadMux_t stMhalVifDev2SnrPadMux;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];

    MI_VIF_CHECK_PARA_RANGE(4478, DevId, 0, MI_VIF_MAX_DEV_NUM, MI_ERR_VIF_INVALID_DEVID);
    if (!pstVifDevStatus)
    {
        DBG_ERR(4479, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    DBG_ENTER(4481, "Devid %d\n", DevId);
    memset(pstVifDevStatus, 0, sizeof(MI_VIF_DevStatus_t));
    MHal_VIF_GetVIFDev2SensorPadMux(groupId, &stMhalVifDev2SnrPadMux);

    pstVifDevStatus->eSensorPadID = stMhalVifDev2SnrPadMux.eSnrPad;
    pstVifDevStatus->u32PlaneID = stMhalVifDev2SnrPadMux.nPlaneId[devIdPerGroup];
    pstVifDevStatus->GroupId = groupId;
    pstVifDevStatus->bGroupCreated = pstGroupRes->bCreate;

    if (pstDevRes->bEnable)
    {
        pstVifDevStatus->bDevEn = TRUE;
    }
    else
    {
        MI_VIF_DEV devId = 0;

        for (devId = 0; devId < MI_VIF_MAX_DEV_NUM; devId++)
        {
            MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(devId);
            MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(devId);
            MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_stVifModRes.stGroupRes[groupId];

            MHal_VIF_GetVIFDev2SensorPadMux(groupId, &stMhalVifDev2SnrPadMux);

            if (pstVifDevStatus->eSensorPadID == (MI_VIF_SNRPad_e)stMhalVifDev2SnrPadMux.eSnrPad
                && pstSubGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
            {
                pstVifDevStatus->bDevEn = TRUE;
                break;
            }
        }
    }

    DBG_EXIT(4518, "Devid %d, sensorPadId %d, planeid %d\n", DevId, pstVifDevStatus->eSensorPadID, pstVifDevStatus->u32PlaneID);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_CallBackTaskRegister(MI_VIF_DEV DevId, MI_VIF_IMPL_CallBackParam_t *pstCallBackParam)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_S32 s32Ret = MI_SUCCESS;
    struct CamOsListHead_t *pstCBListHead = NULL;
    CamOsSpinlock_t *pstCBSpinLock = NULL;
    MI_VIF_IMPL_CallBackParam_t *pCallBackListNode = NULL;

    if (!pstCallBackParam)
    {
        DBG_ERR(4533, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    DBG_ENTER(4538, "CallbackMode %d, IsrType %d, CallbackFunc %p, Data %lld \n", pstCallBackParam->stCallBackParam.eCallBackMode,
              pstCallBackParam->stCallBackParam.eIrqType, pstCallBackParam->stCallBackParam.pfnCallBackFunc,
              pstCallBackParam->stCallBackParam.u64Data);

    pCallBackListNode = CamOsMemAlloc(sizeof(MI_VIF_IMPL_CallBackParam_t));
    memcpy(pCallBackListNode, pstCallBackParam, sizeof(MI_VIF_IMPL_CallBackParam_t));

    if (pCallBackListNode->stCallBackParam.eCallBackMode == E_MI_VIF_CALLBACK_ISR)
    {
        switch (pCallBackListNode->stCallBackParam.eIrqType)
        {
            case E_MI_VIF_IRQ_FRAMESTART:
                pstCBListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMESTART].stCBListHead;
                pstCBSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMESTART].stCBSpinLock;
                break;
            case E_MI_VIF_IRQ_FRAMEEND:
                pstCBListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMEEND].stCBListHead;
                pstCBSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMEEND].stCBSpinLock;
                break;
            case E_MI_VIF_IRQ_LINEHIT:
                pstCBListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_LINEHIT].stCBListHead;
                pstCBSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_LINEHIT].stCBSpinLock;
                break;
            default:
                DBG_ERR(4565, "isrtype %d no support \n", pCallBackListNode->stCallBackParam.eIrqType);
                s32Ret = MI_ERR_VIF_INVALID_PARA;
                break;
        }

        if (s32Ret == MI_SUCCESS)
        {
            if (pstCBListHead->pNext == NULL || pstCBListHead->pPrev == NULL)
            {
                CAM_OS_INIT_LIST_HEAD(pstCBListHead);
            }

            if (CAM_OS_LIST_EMPTY(pstCBListHead))
            {
                CamOsSpinInit(pstCBSpinLock);
            }

            CamOsSpinLock(pstCBSpinLock);
            CAM_OS_LIST_ADD_TAIL(&pCallBackListNode->stCallBackList, pstCBListHead);
            CamOsSpinUnlock(pstCBSpinLock);
        }
    }
    else
    {
        DBG_ERR(4586, "CallBackmode %d no support \n", pCallBackListNode->stCallBackParam.eCallBackMode);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    if (s32Ret != MI_SUCCESS)
        CamOsMemRelease(pCallBackListNode);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_CallBackTaskUnRegister(MI_VIF_DEV DevId, MI_VIF_IMPL_CallBackParam_t *pCallBackParam)
{
    MI_VIF_GROUP groupId = MI_VIF_GET_GROUPID(DevId);
    MI_VIF_DEV devIdPerGroup = MI_VIF_GET_DEVID_PER_GROUP(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_stVifModRes.stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t *pstDevRes = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_S32 s32Ret = MI_SUCCESS;
    struct CamOsListHead_t *pos = NULL;
    struct CamOsListHead_t *n = NULL;
    struct CamOsListHead_t *pListHead = NULL;
    CamOsSpinlock_t *pstCallBackSpinLock = NULL;

    if (!pCallBackParam)
    {
        DBG_ERR(4608, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    DBG_ENTER(4610, "CallbackMode %d, IsrType %d, CallbackFunc %p, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode,
              pCallBackParam->stCallBackParam.eIrqType, pCallBackParam->stCallBackParam.pfnCallBackFunc,
              pCallBackParam->stCallBackParam.u64Data);

    if (pCallBackParam->stCallBackParam.eCallBackMode == E_MI_VIF_CALLBACK_ISR)
    {
        switch (pCallBackParam->stCallBackParam.eIrqType)
        {
            case E_MI_VIF_IRQ_FRAMESTART:
                pListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMESTART].stCBListHead;
                pstCallBackSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMESTART].stCBSpinLock;
                break;
            case E_MI_VIF_IRQ_FRAMEEND:
                pListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMEEND].stCBListHead;
                pstCallBackSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_FRAMEEND].stCBSpinLock;
                break;
            case E_MI_VIF_IRQ_LINEHIT:
                pListHead = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_LINEHIT].stCBListHead;
                pstCallBackSpinLock = &pstDevRes->stCallBackList[E_MI_VIF_IRQ_LINEHIT].stCBSpinLock;
                break;
            default:
                DBG_ERR(4636, "isrtype %d no support \n", pCallBackParam->stCallBackParam.eIrqType);
                return MI_ERR_VIF_INVALID_PARA;
        }
    }
    else
    {
        DBG_ERR(4643, "CallBackmode %d no support \n", pCallBackParam->stCallBackParam.eCallBackMode);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (!CAM_OS_LIST_EMPTY(pListHead))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, pListHead)
        {
            MI_VIF_IMPL_CallBackParam_t *pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_CallBackParam_t, stCallBackList);

            if (pstCallBackParam)
            {
                DBG_ENTER(4657, "List CallBack func %p, Set func %p \n", pstCallBackParam->stCallBackParam.pfnCallBackFunc,
                          pstCallBackParam->stCallBackParam.pfnCallBackFunc);
                if (pstCallBackParam->stCallBackParam.pfnCallBackFunc == pCallBackParam->stCallBackParam.pfnCallBackFunc)
                {
                    CamOsSpinLock(pstCallBackSpinLock);
                    CAM_OS_LIST_DEL(&pstCallBackParam->stCallBackList);
                    CamOsSpinUnlock(pstCallBackSpinLock);
                    CamOsMemRelease(pstCallBackParam);
                }
            }
        }
    }

    if (CAM_OS_LIST_EMPTY(pListHead))
    {
        memset(pstCallBackSpinLock, 0, sizeof(CamOsSpinlock_t));
    }

    return s32Ret;
}
