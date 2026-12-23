#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/sched.h>

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_sys_internal.h"
#include "cam_os_util_hash.h"
#include "cam_os_condition.h"
#include "mi_common_datatype.h"
#include "mhal_common.h"
#include "mi_sys_datatype.h"
#include "mi_isp_datatype.h"
#include "mhal_cmdq.h"
#include "mhal_vpe_isp.h"
#include "mi_isp_impl_datatype.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_print.h"
#include "mi_isp.h"
#include "mi_isp_impl.h"
#include "mi_sys_debug.h"
#include "mi_isp_api_id.h"

#define MI_ISP_MAX_DEVICE_NUM 1
#define MI_ISP_MAX_CHANNEL_NUM 32
#define MI_ISP_MAX_INPUTPORT_NUM 1
#define MI_ISP_MAX_OUTPUTPORT_NUM 3
#define MI_ISP_MAX_SENSOR_NUM 8
#define MI_ISP_MAX_DROP_FENCE_NUM 8

MS_S32 MHal_SNR_GetSwitchSensorId(MHal_SNR_PAD_ID_e ePADId, MS_U32 *pu32SensorId);

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

#define DBG_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DBG_EXIT_OK(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)

#define MI_ISP_DBG(u32Dbglev, mask, line, fmt, args...)                                   \
    do                                                                                    \
    {                                                                                     \
        if ((u32Dbglev) & (mask))                                                         \
            CamOsPrintf(KERN_DEBUG "[%s]:[%d]" fmt, __FUNCTION__, line, ##args);          \
    } while (0)

#define ExecFunc(line, _func_, _ret_)                     \
    do                                                    \
    {                                                     \
        if ((_func_) != (_ret_))                          \
        {                                                 \
            DBG_ERR(line, "exec function failed\n");     \
        }                                                 \
        else                                              \
        {                                                 \
            DBG_INFO(line, "exec function pass\n");      \
        }                                                 \
    } while (0)

#define MI_ISP_SIDEBAND_MSG_ENQUEUE(bEnqueue) ((4ULL << 61) | ((bEnqueue) ? 1 : 0))

#define ALIGN_UP(x, align) (((x) + ((align) - 1)) / (align) * (align))

#define MI_ISP_CHN_MUTEX_RECORD(pstInfo, idx, Function, Line, Time, line)                        \
    do                                                                                          \
    {                                                                                           \
        CamOsTimespec_t stTime1;                                                                \
        (pstInfo)[(idx) - 1].Function = (pstInfo)[idx].Function;                                \
        (pstInfo)[(idx) - 1].Line = (pstInfo)[idx].Line;                                        \
        (pstInfo)[(idx) - 1].Time = (pstInfo)[idx].Time;                                        \
        (pstInfo)[idx].Function = (const MI_U8 *)__FUNCTION__;                                  \
        (pstInfo)[idx].Line = line;                                                             \
        CamOsGetMonotonicTime(&stTime1);                                                        \
        (pstInfo)[idx].Time = (MI_U64)stTime1.nSec * 1000000 + (MI_U64)stTime1.nNanoSec / 1000; \
    } while (0)

#define MI_ISP_CHN_DOWN_WRITE(pstChnRes, line)                                                                 \
    do                                                                                                         \
    {                                                                                                          \
        CamOsRwsemDownWrite(&g_stIspChnnRwMutex[(pstChnRes)->devId * 32 + (pstChnRes)->chnId]);                \
        MI_ISP_CHN_MUTEX_RECORD((pstChnRes)->stChnMutexInfo, 1, s8DownFunction, u32DownLine, u64DownTime, line); \
    } while (0)

#define MI_ISP_CHN_UP_WRITE(pstChnRes, line)                                                             \
    do                                                                                                   \
    {                                                                                                    \
        MI_ISP_CHN_MUTEX_RECORD((pstChnRes)->stChnMutexInfo, 1, s8UpFunction, u32UpLine, u64UpTime, line); \
        CamOsRwsemUpWrite(&g_stIspChnnRwMutex[(pstChnRes)->devId * 32 + (pstChnRes)->chnId]);            \
    } while (0)

static inline void _MI_ISP_IMPL_TransPixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel);
static MS_S32 _MI_ISP_IMPL_MiSysAlloc(MHAL_ISP_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static inline MS_S32 _MI_ISP_IMPL_MiSysFree(MHAL_ISP_DEV devId, MS_PHYADDR phyAddr);
static inline MS_S32 _MI_ISP_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size);
static inline void *_MI_ISP_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static inline void _MI_ISP_IMPL_MiSysUnMap(void *pVirtAddr);
static inline void _MI_ISP_IMPL_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset);
static inline void _MI_ISP_IMPL_WriteInTaskFile(MI_ISP_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask);
static inline void _MI_ISP_IMPL_WriteOutTaskFile(MI_ISP_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask);
static int _MI_ISP_IMPL_DumpTaskThread(void *param);
static inline void _MI_ISP_IMPL_DebugGetBufCnt(MI_ISP_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask);
static inline MI_S32 _MI_ISP_IMPL_GetNextZoomIndex(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_U32 u32CurIndex, MI_U32 *pu32NextIndex);
static inline MI_S32 _MI_ISP_IMPL_SetAECrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t stCropWin);
static inline MI_S32 _MI_ISP_IMPL_SetPortSmoothZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_sys_ChnInputTaskInfo_t *pstInputTask);
static MI_U16 _MI_ISP_IMPL_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf);
static inline MI_BOOL _MI_ISP_IMPL_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence);
static inline MI_S32 _MI_ISP_IMPL_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, char *szName, void *pUserData);
static inline MI_S32 _MI_ISP_IMPL_ProtectOutBuffer(MI_SYS_BufInfo_t *pstOutputPortBufInfo, MI_ISP_IMPL_PortDebugInfo_t *pstPortDbgInfo, MI_BOOL bProtect);
static MI_S32 _MI_ISP_IMPL_PerformCallBackList(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_CallBackList_t *pstCallBackList);
static inline MI_S32 _MI_ISP_IMPL_TransPixelFormatToBayerBitId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode);
static inline MI_S32 _MI_ISP_IMPL_TransMIBayerBitToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre);
static inline MI_S32 _MI_ISP_IMPL_TransPixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre);
static MI_S32 _MI_ISP_IMPL_TransRotToMhalType(MI_ISP_ChnParam_t *pstIspChnParam, MHalVpeIspRotationType_e *peMhalIspRotType);
static inline MI_S32 _MI_ISP_IMPL_HWInputSizeWorkAround(MI_ISP_ChnParam_t *pstIspChnParam, MI_SYS_WindowRect_t *pstInputRect);
static inline MI_S32 _MI_ISP_IMPL_GetInputMode(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e eInputPixel, MHalIspTopInputMode_e *peInput);
static MI_S32 _MI_ISP_IMPL_CheckCropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstBuffSize);
static inline MI_BOOL _MI_ISP_IMPL_CheckInputAttrChanged(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT InputPortId, MI_ISP_IMPL_InBuffInfo_t *pstInputBuffInfo);
static inline MI_BOOL _MI_ISP_IMPL_IsY2bYuv422(MI_SYS_PixelFormat_e ePixelFormat);
static inline MI_BOOL _MI_ISP_IMPL_CheckChnParamChange(MI_ISP_IMPL_ChnRes_t *pstChnRes, MHalVpeIspRotationType_e eMhalIspRotType);
static inline MI_S32 _MI_ISP_IMPL_IsNeedIspInputCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_InBuffInfo_t *pstInputBuffInfo);
static inline MI_U32 _MI_ISP_IMPL_GetTranPixelToBit(MI_SYS_PixelFormat_e ePixelFormat, MI_U32 u32FbcEnable, MI_U8 *pu8XOffsetAlign, MI_U32 *pu32PixelBit);
static MI_S32 _MI_ISP_IMPL_TransSysInputTaskToCommonBufferInfo(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_InBuffInfo_t *pstInputBuffInfo, MI_ISP_DEV devId);
static inline MI_S32 _MI_ISP_IMPL_GetInRdmaCropYCShift(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_InBuffInfo_t *pstInputBuffInfo, MI_U32 *pu32YShift, MI_U32 *pu32CShift, MI_U16 *pu16StartX);
static inline MI_BOOL _MI_ISP_IMPL_NeedDropTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_DevRes_t *pstDevRes);
static mi_sys_TaskPrepareRes_e _MI_ISP_IMPL_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);
static mi_sys_TaskPrepareRes_e _MI_ISP_IMPL_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_ISP_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_ISP_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_ISP_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);
static inline MI_U32 _MI_ISP_IMPL_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData);
static mi_sys_TaskStatus_e _MI_ISP_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_ISP_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static inline MI_BOOL _MI_ISP_IMPL_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData);
static inline MI_S32 _MI_ISP_IMPL_FreeIrq(MI_U32 u32IrqNum, void *pUserData);
static void _MI_ISP_IMPL_Isr(MI_U32 irq, void *data);
static inline MI_S32 _MI_ISP_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static inline MI_S32 _MI_ISP_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
static MI_U32 _MI_ISP_IMPL_OnGetPassInputPortNum(void);
static MI_U32 _MI_ISP_IMPL_GetPassOutputPortNum(void);
static MI_S32 _MI_ISP_IMPL_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugMutexInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugStopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_ISP_IMPL_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugSendOneFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugSkipFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugSetProtectPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static inline MI_S32 _MI_ISP_IMPL_ProcClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugPortZoom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugSet3DNROnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_ISP_IMPL_DebugResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_ISP_IMPL_Init(void);
MI_S32 MI_ISP_IMPL_DeInit(void);
static inline MI_S32 _MI_ISP_IMPL_DevInitParam(MI_U8 u8DevId);
MI_S32 MI_ISP_IMPL_CreateDevice(MI_ISP_DEV devId, MI_ISP_DevAttr_t *pstDevAttr);
MI_S32 MI_ISP_IMPL_DestoryDevice(MI_ISP_DEV devId);
MI_S32 MI_ISP_IMPL_CreateChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChannelAttr_t *pstChAttr);
MI_S32 MI_ISP_IMPL_DestroyChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId);
MI_S32 MI_ISP_IMPL_SetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo);
MI_S32 MI_ISP_IMPL_GetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo);
MI_S32 MI_ISP_IMPL_SetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam);
MI_S32 MI_ISP_IMPL_GetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam);
MI_S32 MI_ISP_IMPL_StartChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId);
MI_S32 MI_ISP_IMPL_StopChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId);
MI_S32 MI_ISP_IMPL_SetOutputPortParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam);
MI_S32 MI_ISP_IMPL_GetOutputPortParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam);
MI_S32 MI_ISP_IMPL_EnableOutputPort(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId);
MI_S32 MI_ISP_IMPL_DisableOutputPort(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId);
MI_S32 MI_ISP_IMPL_AllocIQDataBuf(MI_U32 u32Size, void **pUserVirAddr);
MI_S32 MI_ISP_IMPL_FreeIQDataBuf(void *pUserBuf);
static void *_MI_ISP_IMPL_TransIspUserBufToKernel(void *puser);
MI_S32 MI_ISP_IMPL_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_IMPL_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData);
MI_S32 MI_ISP_IMPL_CallBackTaskRegister(MI_ISP_DEV DevId, MI_ISP_IMPL_CallBackParam_t *pstCallBackParam);
MI_S32 MI_ISP_IMPL_CallBackTaskUnregister(MI_ISP_DEV DevId, MI_ISP_IMPL_CallBackParam_t *pCallBackParam);
MI_S32 MI_ISP_IMPL_SkipFrame(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32FrameNum);
MI_S32 MI_ISP_IMPL_LoadPortZoomTable(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomEntry_t *pVirTableAddr, MI_U32 u32EntryNum);
MI_S32 MI_ISP_IMPL_StartPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomAttr_t *pstZoomAttr);
MI_S32 MI_ISP_IMPL_StopPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId);
MI_S32 MI_ISP_IMPL_GetPortCurZoomAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomAttr_t *pstZoomAttr);

MS_S32 MHal_VIF_InputMask(MS_U32 u32VifDev, MS_BOOL bMask);
MS_S32 MHal_SNR_SwitchSensor(MHal_SNR_PAD_ID_e ePADId, MS_U8 u8SensorId);

#define MI_ISP_GET_TIME_US(u64Time)                                                \
    do                                                                             \
    {                                                                              \
        CamOsTimespec_t stTime1;                                                   \
        CamOsGetMonotonicTime(&stTime1);                                           \
        (u64Time) = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;      \
    } while (0)

#define MI_ISP_TIME_DIFF(a, b) (((a) > (b)) ? ((a) - (b)) : ((b) - (a)))

#define MI_ISP_CHN_DOWN_READ(devId, chnId, line, ret)                                                    \
    do                                                                                                   \
    {                                                                                                    \
        MI_ISP_IMPL_ChnRes_t *pstChnnInfo = NULL;                                                        \
        CamOsRwsemDownRead(&g_stIspChnnRwMutex[chnId]);                                                  \
        if ((chnId) >= 32 || (pstChnnInfo = g_stIspModRes.stDevRes[devId].pstChnRes[chnId]) == NULL     \
            || pstChnnInfo->bCreate != TRUE)                                                             \
        {                                                                                                \
            DBG_ERR(line, "dev %d chnid %d, no create \n", devId, chnId);                                \
            CamOsRwsemUpRead(&g_stIspChnnRwMutex[(devId) * 32 + (chnId)]);                               \
            return ret;                                                                                  \
        }                                                                                                \
        pstChnnInfo->stChnMutexInfo[2].s8DownFunction = pstChnnInfo->stChnMutexInfo[3].s8DownFunction;  \
        pstChnnInfo->stChnMutexInfo[2].u32DownLine = pstChnnInfo->stChnMutexInfo[3].u32DownLine;        \
        pstChnnInfo->stChnMutexInfo[2].u64DownTime = pstChnnInfo->stChnMutexInfo[3].u64DownTime;        \
        pstChnnInfo->stChnMutexInfo[3].s8DownFunction = (const MI_U8 *)__FUNCTION__;                     \
        pstChnnInfo->stChnMutexInfo[3].u32DownLine = line;                                               \
        MI_ISP_GET_TIME_US(pstChnnInfo->stChnMutexInfo[3].u64DownTime);                                  \
    } while (0)

#define MI_ISP_CHN_UP_READ(devId, chnId, line)                                                           \
    do                                                                                                   \
    {                                                                                                    \
        MI_ISP_IMPL_ChnRes_t *pstChnnInfo = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];              \
        pstChnnInfo->stChnMutexInfo[2].s8UpFunction = pstChnnInfo->stChnMutexInfo[3].s8UpFunction;      \
        pstChnnInfo->stChnMutexInfo[2].u32UpLine = pstChnnInfo->stChnMutexInfo[3].u32UpLine;            \
        pstChnnInfo->stChnMutexInfo[2].u64UpTime = pstChnnInfo->stChnMutexInfo[3].u64UpTime;            \
        pstChnnInfo->stChnMutexInfo[3].s8UpFunction = (const MI_U8 *)__FUNCTION__;                       \
        pstChnnInfo->stChnMutexInfo[3].u32UpLine = line;                                                 \
        MI_ISP_GET_TIME_US(pstChnnInfo->stChnMutexInfo[3].u64UpTime);                                    \
        CamOsRwsemUpRead(&g_stIspChnnRwMutex[(devId) * 32 + (chnId)]);                                   \
    } while (0)

static CAM_OS_DEFINE_HASHTABLE(g_mi_isp_IqApiParam_buf_hash, 4);
static CAM_OS_LIST_HEAD(gDumpTaskList);
static MI_ISP_IMPL_ModuleRes_t g_stIspModRes;
CamOsRwsem_t g_stIspChnnRwMutex[32];

static int g_threadPriority = 98;
static int g_ispMaxChn = 16;

module_param(g_threadPriority, int, 0644);
MODULE_PARM_DESC(g_threadPriority, "set isp work thread priority");

module_param(g_ispMaxChn, int, 0644);
MODULE_PARM_DESC(g_ispMaxChn, "set isp max chn");

static int g_u32DefaultDropNum = 10;

module_param(g_u32DefaultDropNum, int, 0644);
MODULE_PARM_DESC(g_u32DefaultDropNum, "isp Default drop frame num");

static bool g_bUseHwReset = 0;

module_param(g_bUseHwReset, bool, 0644);
MODULE_PARM_DESC(g_bUseHwReset, "set isp default hw reset 0:not use, 1:use");

static int g_forceOverlap = -1;

module_param(g_forceOverlap, int, 0644);
MODULE_PARM_DESC(g_forceOverlap, "force overlap value. can set 0, 128, 256, ......");

static inline void _MI_ISP_IMPL_TransPixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            strcpy(sPixel, "YUV422YUYV");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            strcpy(sPixel, "YUV422UYVY");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            strcpy(sPixel, "YUV422YVYU");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            strcpy(sPixel, "YUV422VYUY");
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            strcpy(sPixel, "ARGB8888");
            break;
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            strcpy(sPixel, "ABGR8888");
            break;
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            strcpy(sPixel, "BGRA8888");
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            strcpy(sPixel, "RGB565");
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            strcpy(sPixel, "ARGB1555");
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            strcpy(sPixel, "ARGB4444");
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            strcpy(sPixel, "I2");
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            strcpy(sPixel, "I4");
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            strcpy(sPixel, "I8");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            strcpy(sPixel, "YUV422SP");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            strcpy(sPixel, "YUV420SP");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            strcpy(sPixel, "NV21");
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
            strcpy(sPixel, "TILE420");
            break;
        case E_MI_SYS_PIXEL_FRAME_FORMAT_MAX:
            strcpy(sPixel, "MAX");
            break;
        default:
            sprintf(sPixel, "%s_%s",
                    ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 0)    ? "RG"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 1)  ? "GR"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 2)  ? "BG"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 3)  ? "GB"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 4)  ? "R0"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 5)  ? "G0"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 6)  ? "B0"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 7)  ? "G1"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 8)  ? "G2"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 9)  ? "I0"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == 10) ? "G3"
                                                                                                          : "I1",
                    ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_DATA_PRECISION_8BPP)    ? "8BPP"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_DATA_PRECISION_10BPP) ? "10BPP"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_DATA_PRECISION_12BPP) ? "12BPP"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_DATA_PRECISION_14BPP) ? "14BPP"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_DATA_PRECISION_16BPP) ? "16BPP"
                    : ((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_DATA_PRECISION_MAX)   ? "MAX"
                                                                                                                                        : "ERROR");
            break;
    }
}

static MS_S32 _MI_ISP_IMPL_MiSysAlloc(MHAL_ISP_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;

    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(296, "dev%d use > max %d err \n", devId, MI_ISP_MAX_DEVICE_NUM);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    MI_SYS_BUG_ON(301, NULL == phyAddr);

    s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstDevRes->hMiDev, 0, NULL, pu8Name ? pu8Name : (MS_U8 *)"isp-mhal", u32Size, phyAddr, FALSE);

    if (pstDevRes->stDevDbgAttr.bProtectBuff == TRUE && pu8Name != NULL
        && !strcmp((char *)pu8Name, (char *)pstDevRes->stDevDbgAttr.s8ProtectBuffName))
    {
        MS_PHYADDR phyprotect = *phyAddr;

        mi_sys_SetMiuProtect(0, 3, pstDevRes->stDevDbgAttr.s8IPClientId, ALIGN(phyprotect, 0x2000),
                             ALIGN_DOWN(phyprotect + u32Size, 0x2000), 1);
        pstDevRes->stDevDbgAttr.u32ProtectBuffSize = u32Size;
        pstDevRes->stDevDbgAttr.phyProtectBuff = phyprotect;
    }

    return s32Ret;
}

static inline MS_S32 _MI_ISP_IMPL_MiSysFree(MHAL_ISP_DEV devId, MS_PHYADDR phyAddr)
{
    MS_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;

    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(338, "dev%d use > max %d err \n", devId, MI_ISP_MAX_DEVICE_NUM);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    if (pstDevRes->stDevDbgAttr.bProtectBuff == TRUE && phyAddr == pstDevRes->stDevDbgAttr.phyProtectBuff)
    {
        mi_sys_SetMiuProtect(0, 3, pstDevRes->stDevDbgAttr.s8IPClientId, ALIGN(phyAddr, 0x2000),
                             ALIGN_DOWN(phyAddr + pstDevRes->stDevDbgAttr.u32ProtectBuffSize, 0x2000), 0);
    }

    s32Ret = mi_sys_PrivateDevChnHeapFree(pstDevRes->hMiDev, 0, phyAddr);

    return s32Ret;
}

static inline MS_S32 _MI_ISP_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_SYS_BUG_ON(364, NULL == pVirtAddr);
    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static inline void *_MI_ISP_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static inline void _MI_ISP_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_SYS_BUG_ON(376, NULL == pVirtAddr);
    mi_sys_UnVmap(pVirtAddr);
}

static inline void _MI_ISP_IMPL_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    struct file *fp = NULL;
    mm_segment_t fs;

    fp = filp_open((char *)pu8Name, O_RDWR | O_CREAT, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(389, "Open %s Faild  PTR_ERR_fp=%ld\n", pu8Name, PTR_ERR(fp));
        return;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    fp->f_op->llseek(fp, u32Offset, SEEK_SET);
    if (vfs_write(fp, (char *)pu8Buf, u32Len, &fp->f_pos) != u32Len)
    {
        DBG_ERR(399, "fwrite %s failed\n", pu8Name);
    }
    else
    {
        DBG_WRN(403, "dump file(%s) v1 ok ..............[len:%d]\n", pu8Name, u32Len);
    }
    set_fs(fs);
    filp_close(fp, NULL);
}

static inline void _MI_ISP_IMPL_WriteInTaskFile(MI_ISP_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_U8 u8PortId = 0;
    MI_U64 u64Ts = 0;
    MI_U32 u32BuffSize = 0;
    MI_U32 u32Stride = 0;
    MI_U16 u16Height = 0;
    MI_SYS_PixelFormat_e ePixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8BufferNum = 0, i = 0;
    MI_SYS_BufInfo_t *pstInputBufInfo = NULL;
    MI_PHY phyBuffer[4];
    MI_ISP_IMPL_ModuleRes_t *pstIspModeRes = &g_stIspModRes;
    MI_ISP_IMPL_DevRes_t *pstDevRest = &pstIspModeRes->stDevRes[devId];
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo = pstIspModeRes->stDevRes[pstDevRest->devId].pstChnRes[pstInputTask->u32ChnId];
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnnInfo->stChnDbgInfo;

    MI_ISP_GET_TIME_US(u64Ts);

    pstInputBufInfo = pstInputTask->pastInputPortBufInfo[0];
    if (pstInputBufInfo == NULL)
    {
        DBG_KMSG(432, "chn%d input0 buffer info %p \n", pstInputTask->u32ChnId, pstInputTask->pastInputPortBufInfo[0]);
    }
    else
    {
        if (pstInputBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            MI_SYS_FrameData_t *pstFrameData = &pstInputBufInfo->stFrameData;

            u16Height = pstFrameData->u16Height;
            u32BuffSize = pstFrameData->u32BufSize;
            ePixel = pstFrameData->ePixelFormat;
            u32Stride = pstFrameData->u32Stride[0];
            phyBuffer[0] = pstFrameData->phyAddr[0];
            u8BufferNum = 1;
        }
        else if (pstInputBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlaneFrameData = &pstInputBufInfo->stFrameDataMultiPlane.stSubPlanes[0];

            u16Height = pstSubPlaneFrameData->u16Height;
            u32BuffSize = pstSubPlaneFrameData->u32BufSize;
            ePixel = pstSubPlaneFrameData->ePixelFormat;
            u32Stride = pstSubPlaneFrameData->u16Stride[0];
            u8BufferNum = pstInputBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
            for (i = 0; i < u8BufferNum; i++)
            {
                phyBuffer[i] = pstInputBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0];
            }
        }
        else
        {
            DBG_ERR(463, "buffer type %d not support \n", pstInputBufInfo->eBufType);
        }

        for (i = 0; i < u8BufferNum; i++)
        {
            MI_ISP_IMPL_DumpTaskList_t *pstDumpTaskList = NULL;

            pstDumpTaskList = CamOsMemAlloc(sizeof(MI_ISP_IMPL_DumpTaskList_t));
            if (pstDumpTaskList == NULL)
            {
                DBG_ERR(472, "alloc tasklist fail \n");
                break;
            }

            sprintf((char *)pstDumpTaskList->FileName, "%s/isp_inport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv",
                    pstChnDebugInfo->s8DumpFilePath, u8PortId, i, u32Stride, u16Height, ePixel,
                    pstInputTask->u16TaskFence, u64Ts);
            pstDumpTaskList->u32BufSize = u32BuffSize;
            s32Ret = _MI_ISP_IMPL_MiSysAlloc(devId, (MS_U8 *)"mi_isp_dumptaskbuffer", u32BuffSize,
                                             &pstDumpTaskList->phyBuffAddr);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(486, "alloc taskfile mempory fail \n");
                CamOsMemRelease(pstDumpTaskList);
                break;
            }

            mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, phyBuffer[i], u32BuffSize);
            pstDumpTaskList->u32DevId = devId;
            CamOsTsemDown(&pstIspModeRes->stDumpTask_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
            CamOsTsemUp(&pstIspModeRes->stDumpTask_semlock);
        }
    }

    pstChnDebugInfo->u16DumpTaskFileNum--;
}

static inline void _MI_ISP_IMPL_WriteOutTaskFile(MI_ISP_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_U8 u8PortId = 0;
    MI_BOOL bDump = FALSE;
    MI_U64 u64Ts = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstIspModeRes = &g_stIspModRes;
    MI_ISP_IMPL_DevRes_t *pstDevRest = &pstIspModeRes->stDevRes[devId];
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo = pstIspModeRes->stDevRes[pstDevRest->devId].pstChnRes[pstChnTask->u32ChnId];
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnnInfo->stChnDbgInfo;

    MI_ISP_GET_TIME_US(u64Ts);

    for (u8PortId = 0; u8PortId < MI_ISP_MAX_OUTPUTPORT_NUM; u8PortId++)
    {
        if (pstChnTask->pastOutputPortBufInfo[u8PortId] != NULL
            && pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[0] != 0
            && pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
        {
            MI_U32 u32BuffSize = 0;
            MI_U32 u32Stride = 0;
            MI_U16 u16Height = 0;
            MI_SYS_PixelFormat_e ePixel;
            MI_ISP_IMPL_PortDebugInfo_t *pstOutputPortDebugInfo = &pstChnnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;

            u16Height = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16Height;
            if ((pstChnDebugInfo->bOnlyDumpResChange == FALSE
                 || pstOutputPortDebugInfo->u16DumpLastW != pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16Width
                 || pstOutputPortDebugInfo->u16DumpLastH != u16Height)
                && (pstChnDebugInfo->bDumpPort == 0xff || pstChnDebugInfo->bDumpPort == u8PortId))
            {
                MI_ISP_IMPL_DumpTaskList_t *pstDumpTaskList = NULL;

                u32Stride = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u32Stride[0];
                ePixel = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePixelFormat;
                u32BuffSize = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u32BufSize;
                pstDumpTaskList = CamOsMemAlloc(sizeof(MI_ISP_IMPL_DumpTaskList_t));
                pstOutputPortDebugInfo->u16DumpLastW = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16Width;
                pstOutputPortDebugInfo->u16DumpLastH = u16Height;
                if (pstDumpTaskList == NULL)
                {
                    DBG_ERR(554, "alloc tasklist fail \n");
                    return;
                }

                sprintf((char *)pstDumpTaskList->FileName, "%s/isp_outport%d_%dx%d_pixel%d_fence%d_%llu.yuv",
                        pstChnDebugInfo->s8DumpFilePath, u8PortId, u32Stride, u16Height, ePixel,
                        pstChnTask->u16TaskFence, u64Ts);
                pstDumpTaskList->u32BufSize = u32BuffSize;
                s32Ret = _MI_ISP_IMPL_MiSysAlloc(devId, (MS_U8 *)"mi_isp_dumptaskbuffer", u32BuffSize,
                                                 &pstDumpTaskList->phyBuffAddr);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(567, "alloc taskfile mempory fail \n");
                    CamOsMemRelease(pstDumpTaskList);
                    return;
                }

                mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[0],
                                u32BuffSize);
                pstDumpTaskList->u32DevId = devId;
                CamOsTsemDown(&pstIspModeRes->stDumpTask_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
                CamOsTsemUp(&pstIspModeRes->stDumpTask_semlock);
                bDump = TRUE;
            }
        }
    }

    if (bDump)
    {
        pstChnDebugInfo->u16DumpTaskFileNum--;
    }

    if (pstChnDebugInfo->u16DumpTaskFileNum == 0)
    {
        pstChnDebugInfo->bOnlyDumpResChange = FALSE;
        pstChnDebugInfo->bDumpPort = 0xff;
    }
}

static int _MI_ISP_IMPL_DumpTaskThread(void *param)
{
    struct CamOsListHead_t *pos = NULL;
    struct CamOsListHead_t *n = NULL;
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
        {
            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &gDumpTaskList)
            {
                MI_ISP_IMPL_DumpTaskList_t *pstDumpTaskList = CAM_OS_LIST_ENTRY(pos, MI_ISP_IMPL_DumpTaskList_t, stDumpTaskList);
                MI_U8 *pBuffer = NULL;

                pBuffer = _MI_ISP_IMPL_MiSysMap(pstDumpTaskList->phyBuffAddr, pstDumpTaskList->u32BufSize, FALSE);
                _MI_ISP_IMPL_DebugWriteFile(pstDumpTaskList->FileName, pBuffer, pstDumpTaskList->u32BufSize, 0);
                _MI_ISP_IMPL_MiSysUnMap(pBuffer);
                CamOsTsemDown(&pstModuAttr->stDumpTask_semlock);
                CAM_OS_LIST_DEL(pos);
                CamOsTsemUp(&pstModuAttr->stDumpTask_semlock);
                _MI_ISP_IMPL_MiSysFree(pstDumpTaskList->u32DevId, pstDumpTaskList->phyBuffAddr);
                CamOsMemRelease(pstDumpTaskList);
            }
        }
        CamOsMsSleep(100);
    }

    if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &gDumpTaskList)
        {
            MI_ISP_IMPL_DumpTaskList_t *pstDumpTaskList = CAM_OS_LIST_ENTRY(pos, MI_ISP_IMPL_DumpTaskList_t, stDumpTaskList);

            CAM_OS_LIST_DEL(pos);
            _MI_ISP_IMPL_MiSysFree(pstDumpTaskList->u32DevId, pstDumpTaskList->phyBuffAddr);
            CamOsMemRelease(pstDumpTaskList);
        }
    }

    return 0;
}

static inline void _MI_ISP_IMPL_DebugGetBufCnt(MI_ISP_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_U8 u8PortId = 0;
    MI_U64 u64PtsInterVal = 0;
    MI_U64 u64updatefpsinterval = 1000000;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = g_stIspModRes.stDevRes[devId].pstChnRes[pstChnTask->u32ChnId];

    for (u8PortId = 0; u8PortId < MI_ISP_MAX_OUTPUTPORT_NUM; u8PortId++)
    {
        if (pstChnTask->pastOutputPortBufInfo[u8PortId] != NULL)
        {
            MI_ISP_IMPL_PortDebugInfo_t *pstPortDebugInfo = &pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;

            pstPortDebugInfo->u64FinishOutputBufferCnt++;
            if (pstPortDebugInfo->u64FinishOutputBufferCnt == 1)
            {
                mi_sys_RecodeTimeStamp(658, "Isp_FirstFrameDone");
            }

            pstPortDebugInfo->u32FrameCntpers++;
            MI_ISP_GET_TIME_US(pstPortDebugInfo->u64DoneFramePts);

            if (CamOsJiffiesDiff(pstPortDebugInfo->u64PerFramePts, pstPortDebugInfo->u64DoneFramePts) > u64updatefpsinterval)
            {
                u64PtsInterVal = pstPortDebugInfo->u64DoneFramePts - pstPortDebugInfo->u64PerFramePts;
                pstPortDebugInfo->u64PerFramePts = pstPortDebugInfo->u64DoneFramePts;
                pstPortDebugInfo->u8PortFps = (MI_U32)(pstPortDebugInfo->u32FrameCntpers * 1000000) / u64PtsInterVal;
                pstPortDebugInfo->u8FloatFps =
                    ((MI_U32)(pstPortDebugInfo->u32FrameCntpers * 1000000) - pstPortDebugInfo->u8PortFps * u64PtsInterVal) * 100
                    / u64PtsInterVal;
                pstPortDebugInfo->u32FrameCntpers = 0;
                if (pstPortDebugInfo->u8PortFps * 1000 + pstPortDebugInfo->u8FloatFps
                    < pstPortDebugInfo->u8FpsTh * 1000 + pstPortDebugInfo->u16FpsFloatTh)
                {
                    DBG_WRN(680, "chn%d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstChnTask->u32ChnId, u8PortId,
                            pstPortDebugInfo->u8PortFps, pstPortDebugInfo->u8FloatFps, pstPortDebugInfo->u8FpsTh,
                            pstPortDebugInfo->u16FpsFloatTh);
                }
            }
        }
    }
}

static inline MI_S32 _MI_ISP_IMPL_GetNextZoomIndex(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_U32 u32CurIndex, MI_U32 *pu32NextIndex)
{
    MI_ISP_ZoomAttr_t *pstZoomAttr = &pstChnRes->stZoomAttr;

    if (pstChnRes->eZoomMode == E_MI_ISP_PORT_ZOOM_INCREASE_MODE)
    {
        if (pstChnRes->u32CurZoomIndex < pstZoomAttr->u32ToEntryIndex && u32CurIndex < pstZoomAttr->u32ToEntryIndex)
        {
            *pu32NextIndex = u32CurIndex + 1;
        }
    }
    else if (pstChnRes->eZoomMode == E_MI_ISP_PORT_ZOOM_DECLINE_MODE)
    {
        if (pstChnRes->u32CurZoomIndex > pstZoomAttr->u32ToEntryIndex && u32CurIndex > pstZoomAttr->u32ToEntryIndex)
        {
            *pu32NextIndex = u32CurIndex - 1;
        }
    }
    else if (pstChnRes->eZoomMode == E_MI_ISP_PORT_ZOOM_DIRECT_MODE)
    {
        *pu32NextIndex = pstZoomAttr->u32FromEntryIndex;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_SetAECrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t stCropWin)
{
    return MHalIspApiSet(devId, chnId, ID_API_CUS_AE_CROP_SIZE, sizeof(MI_SYS_WindowRect_t), &stCropWin);
}

static inline MI_S32 _MI_ISP_IMPL_SetPortSmoothZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];
    MI_U32 u32Index = pstChnRes->u32CurZoomIndex;
    MI_U32 u32NextIndex = 0;
    MI_U8 u8SensorId = 0;

    for (u8SensorId = 0; u8SensorId < MI_ISP_MAX_SENSOR_NUM; u8SensorId++)
    {
        if ((1 << u8SensorId) & pstChnRes->stIspChnAttr.u32SensorBindId)
        {
            break;
        }
    }

    if (pstChnRes->bStartFirst == TRUE)
    {
        MI_U32 u32FromIndex = pstChnRes->stZoomAttr.u32FromEntryIndex;
        MI_U32 u32CurSensorId = 0;

        MHal_SNR_GetSwitchSensorId(u8SensorId, &u32CurSensorId);
        if (pstChnRes->pVirZoomTable[u32FromIndex].u8ZoomSensorId != u32CurSensorId)
        {
            pstChnRes->bStart = FALSE;
            pstChnRes->eZoomStatus = E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR;
        }
        pstChnRes->bStartFirst = FALSE;
        u32NextIndex = u32FromIndex;
    }
    else
    {
        u32NextIndex = pstChnRes->u32NextZoomIndex;
    }

    if (pstChnRes->eZoomStatus != E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR)
    {
        u32Index = u32NextIndex;
        _MI_ISP_IMPL_GetNextZoomIndex(pstChnRes, u32Index, &u32NextIndex);
        if (u32Index < pstChnRes->u32EntryNum)
        {
            pstChnRes->stZoomCropWin = pstChnRes->pVirZoomTable[u32Index].stCropWin;
            pstChnRes->bStart = TRUE;
            MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x40, 789, "curindex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32Index,
                       pstChnRes->pVirZoomTable[u32Index].stCropWin.u16X, pstChnRes->pVirZoomTable[u32Index].stCropWin.u16Y,
                       pstChnRes->pVirZoomTable[u32Index].stCropWin.u16Width, pstChnRes->pVirZoomTable[u32Index].stCropWin.u16Height,
                       pstChnRes->pVirZoomTable[u32Index].u8ZoomSensorId);
            MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x40, 797, "u32NextIndex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32NextIndex,
                       pstChnRes->pVirZoomTable[u32NextIndex].stCropWin.u16X, pstChnRes->pVirZoomTable[u32NextIndex].stCropWin.u16Y,
                       pstChnRes->pVirZoomTable[u32NextIndex].stCropWin.u16Width,
                       pstChnRes->pVirZoomTable[u32NextIndex].stCropWin.u16Height,
                       pstChnRes->pVirZoomTable[u32NextIndex].u8ZoomSensorId);
            if (pstChnRes->pVirZoomTable[u32Index].u8ZoomSensorId != pstChnRes->pVirZoomTable[u32NextIndex].u8ZoomSensorId)
            {
                pstChnRes->eZoomStatus = E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR;
            }
            MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x40, 811, "ZOOM status %d \n", pstChnRes->eZoomStatus);
        }
        else
        {
            DBG_ERR(815, "zoom index %d over range entry num %d \n", u32Index, pstChnRes->u32EntryNum);
        }
    }

    if (pstChnRes->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR)
    {
        pstChnRes->u16ZoomChangeSnrTaskFence = pstInputTask->u16TaskFence;
        pstChnRes->bStart = FALSE;
    }

    pstChnRes->u32CurZoomIndex = u32Index;
    pstChnRes->u32NextZoomIndex = u32NextIndex;

    return MI_SUCCESS;
}

static MI_U16 _MI_ISP_IMPL_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value;

    cmdinf->MHAL_CMDQ_ReadDummyRegCmdq(cmdinf, &u16Value);
    return u16Value;
}

static inline MI_BOOL _MI_ISP_IMPL_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    if (u16ReadFence >= u16SwFence)
    {
        return (u16ReadFence - u16SwFence) < 0x8000;
    }

    return (0x10000 - u16SwFence + u16ReadFence) < 0x8000;
}

static inline MI_S32 _MI_ISP_IMPL_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, char *szName, void *pUserData)
{
    int ret;

    ret = CamOsIrqRequest(u32IrqNum, pfnIsr, szName, pUserData);
    return ret;
}

static inline MI_S32 _MI_ISP_IMPL_ProtectOutBuffer(MI_SYS_BufInfo_t *pstOutputPortBufInfo, MI_ISP_IMPL_PortDebugInfo_t *pstPortDbgInfo, MI_BOOL bProtect)
{
    if (pstPortDbgInfo->bProtectBuff && pstOutputPortBufInfo != NULL)
    {
        char *pu8ProtectId = pstPortDbgInfo->sIPClientId;
        MI_PHY phyStartAddr = mi_sys_Miu2Cpu_BusAddr(pstOutputPortBufInfo->stFrameData.phyAddr[0]);
        MI_U32 u32Size = pstOutputPortBufInfo->stFrameData.u32BufSize;

        mi_sys_SetMiuProtect(0, 3, pu8ProtectId, ALIGN(phyStartAddr, 0x2000), ALIGN_DOWN(phyStartAddr + u32Size, 0x2000),
                             bProtect);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_PerformCallBackList(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_CallBackList_t *pstCallBackList)
{
    if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        struct CamOsListHead_t *pos = NULL;
        struct CamOsListHead_t *n = NULL;

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCallBackList->stCBListHead)
        {
            MI_ISP_IMPL_CallBackParam_t *pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_ISP_IMPL_CallBackParam_t, stCallBackList);

            if (pstCallBackParam != NULL)
            {
                CamOsSpinLock(&pstCallBackList->stCBSpinLock);
                MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x4, 897, "pfnCallBackFunc %p, data %llu \n",
                           pstCallBackParam->stCallBackParam.pfnCallBackFunc, pstCallBackParam->stCallBackParam.u64Data);
                pstCallBackParam->stCallBackParam.pfnCallBackFunc(pstCallBackParam->stCallBackParam.u64Data);
                CamOsSpinUnlock(&pstCallBackList->stCBSpinLock);
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_TransPixelFormatToBayerBitId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eSysPixelFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE)
    {
        *peBayerId = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;
        *peBitMode = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
    }
    else
    {
        DBG_ERR(914, "sys Pixel %d err\n", eSysPixelFormat);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_IMPL_TransMIBayerBitToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre)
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
            DBG_ERR(967, "sys pixel format %d err\n", eBayerId);
            *peMhalPixel = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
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
            DBG_ERR(990, "sys eBitMode %d err\n", eBitMode);
            *peMhalPre = E_MHAL_DATA_PRECISION_MAX;
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_IMPL_TransPixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *peMhalPixel = (MHalPixelFormat_e)eSysPixelFormat;
        *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
    }
    else
    {
        s32Ret = _MI_ISP_IMPL_TransPixelFormatToBayerBitId(eSysPixelFormat, &eBayerId, &eBitMode);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1016, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
        }

        s32Ret = _MI_ISP_IMPL_TransMIBayerBitToMhal(eBayerId, eBitMode, peMhalPixel, peMhalPre);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1022, "Trans bayerid %d, bitmode %d To mhal Fail\n", eBayerId, eBitMode);
        }
    }

    return s32Ret;
}

static MI_S32 _MI_ISP_IMPL_TransRotToMhalType(MI_ISP_ChnParam_t *pstIspChnParam, MHalVpeIspRotationType_e *peMhalIspRotType)
{
    MI_BOOL bMirror = pstIspChnParam->bMirror;
    MI_BOOL bFlip = pstIspChnParam->bFlip;
    MI_SYS_Rotate_e eRot = pstIspChnParam->eRot;

    if (eRot == E_MI_SYS_ROTATE_NONE)
    {
        if (bMirror == FALSE && bFlip == FALSE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_Off;
        }
        else if (bMirror == TRUE && bFlip == FALSE)
        {
            *peMhalIspRotType = E_MHAL_ISP_MIRROR;
        }
        else if (bMirror == FALSE && bFlip == TRUE)
        {
            *peMhalIspRotType = E_MHAL_ISP_FLIP;
        }
        else if (bMirror == TRUE && bFlip == TRUE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_180;
        }
        else
        {
            goto ERR_PARAM;
        }
    }
    else if (eRot == E_MI_SYS_ROTATE_90)
    {
        if (bMirror == FALSE && bFlip == FALSE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_90;
        }
        else if (bMirror == TRUE && bFlip == FALSE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_90_MIRROR;
        }
        else if (bMirror == FALSE && bFlip == TRUE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_270_MIRROR;
        }
        else if (bMirror == TRUE && bFlip == TRUE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_270;
        }
        else
        {
            goto ERR_PARAM;
        }
    }
    else if (eRot == E_MI_SYS_ROTATE_180)
    {
        if (bMirror == FALSE && bFlip == FALSE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_180;
        }
        else if (bMirror == TRUE && bFlip == FALSE)
        {
            *peMhalIspRotType = E_MHAL_ISP_FLIP;
        }
        else if (bMirror == FALSE && bFlip == TRUE)
        {
            *peMhalIspRotType = E_MHAL_ISP_MIRROR;
        }
        else if (bMirror == TRUE && bFlip == TRUE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_Off;
        }
        else
        {
            goto ERR_PARAM;
        }
    }
    else if (eRot == E_MI_SYS_ROTATE_270)
    {
        if (bMirror == FALSE && bFlip == FALSE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_270;
        }
        else if (bMirror == TRUE && bFlip == FALSE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_270_MIRROR;
        }
        else if (bMirror == FALSE && bFlip == TRUE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_90_MIRROR;
        }
        else if (bMirror == TRUE && bFlip == TRUE)
        {
            *peMhalIspRotType = E_MHAL_ISP_ROTATION_90;
        }
        else
        {
            goto ERR_PARAM;
        }
    }
    else
    {
        goto ERR_PARAM;
    }

    return MI_SUCCESS;

ERR_PARAM:
    DBG_ERR(1078, "ROT %d, mirror %d, flip %d err param \n", eRot, bMirror, bFlip);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_HWInputSizeWorkAround(MI_ISP_ChnParam_t *pstIspChnParam, MI_SYS_WindowRect_t *pstInputRect)
{
    MI_U16 u16Width = 0;
    MI_U16 u16Temp = 0;
    MI_U16 u16WidthMsb = 0;
    MI_U16 u16WidthLsb = 0;

    if (pstIspChnParam->e3DNRLevel != E_MI_ISP_3DNR_LEVEL_OFF)
    {
        u16Width = pstInputRect->u16Width;
        u16WidthMsb = u16Width >> 8;
        u16WidthLsb = u16Width & 0xff;
        u16Temp = u16WidthLsb >> 3;
        if (u16Temp == 0x1f)
        {
            u16Width = (u16Width & ~0x7) - 2;
            DBG_WRN(1103, "Isp InputSize(%d,%d) no support, adjust (%d,%d)\n", pstInputRect->u16Width, pstInputRect->u16Height,
                    u16Width, pstInputRect->u16Height);
            pstInputRect->u16Width = u16Width;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_GetInputMode(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e eInputPixel, MHalIspTopInputMode_e *peInput)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        switch (eInputPixel)
        {
            case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                *peInput = E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DVR_MODE;
                break;
            default:
                if (eInputPixel >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE && eInputPixel < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
                {
                    *peInput = E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE;
                }
                else
                {
                    DBG_ERR(1131, "bind frame mode, pixel %d, no support \n", eInputPixel);
                    s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                }
                break;
        }
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        *peInput = E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE;
    }
    else
    {
        DBG_ERR(1140, "bind type %d no support \n", eBindType);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_ISP_IMPL_CheckCropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstBuffSize)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstCropRect->u16Width == 0 || pstCropRect->u16Height == 0)
    {
        pstCropRect->u16X = 0;
        pstCropRect->u16Y = 0;
        pstCropRect->u16Width = pstBuffSize->u16Width;
        pstCropRect->u16Height = pstBuffSize->u16Height;
    }

    if (pstCropRect->u16X + pstCropRect->u16Width > pstBuffSize->u16Width)
    {
        DBG_ERR(1159, "Crop x %d, width %d > src width %d \n", pstCropRect->u16X, pstCropRect->u16Width, pstBuffSize->u16Width);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        pstCropRect->u16X = 0;
        pstCropRect->u16Width = pstBuffSize->u16Width;
    }

    if (pstCropRect->u16Y + pstCropRect->u16Height > pstBuffSize->u16Height)
    {
        DBG_ERR(1170, "Crop y %d, height %d > src height %d \n", pstCropRect->u16Y, pstCropRect->u16Height, pstBuffSize->u16Height);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        pstCropRect->u16Y = 0;
        pstCropRect->u16Height = pstBuffSize->u16Height;
    }

    return s32Ret;
}

static inline MI_BOOL _MI_ISP_IMPL_CheckInputAttrChanged(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT InputPortId, MI_ISP_IMPL_InBuffInfo_t *pstInputBuffInfo)
{
    MI_BOOL bRet = FALSE;
    MI_ISP_IMPL_InputRes_t *pstInputPortRes = &pstChnRes->stInputPortRes[InputPortId];

    if (pstInputPortRes->stInputRect.u16Width != pstChnRes->stMhalIspInputCfg.u32Width
        || pstInputPortRes->stInputRect.u16Height != pstChnRes->stMhalIspInputCfg.u32Height)
    {
        DBG_KMSG(1190, "channel %d input size change,src(%dx%d) org size(%d, %d), cur size(%d, %d) \n", pstChnRes->chnId,
                 pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stBufferRect.u16Height,
                 pstChnRes->stMhalIspInputCfg.u32Width, pstChnRes->stMhalIspInputCfg.u32Height, pstInputPortRes->stInputRect.u16Width,
                 pstInputPortRes->stInputRect.u16Height);
        bRet = TRUE;
    }

    if (pstInputPortRes->eInputPixel != pstInputBuffInfo->ePixelFormat)
    {
        DBG_KMSG(1200, "channel %d input org pixel %d cur pixel %d \n", pstChnRes->chnId, pstInputPortRes->eInputPixel,
                 pstInputBuffInfo->ePixelFormat);
        bRet = TRUE;
        pstInputPortRes->eInputPixel = pstInputBuffInfo->ePixelFormat;
    }

    return bRet;
}

static inline MI_BOOL _MI_ISP_IMPL_IsY2bYuv422(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL isYuv = FALSE;

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        isYuv = TRUE;
    }

    return isYuv;
}

static inline MI_BOOL _MI_ISP_IMPL_CheckChnParamChange(MI_ISP_IMPL_ChnRes_t *pstChnRes, MHalVpeIspRotationType_e eMhalIspRotType)
{
    MI_BOOL bRet = FALSE;

    if (eMhalIspRotType != pstChnRes->stMhalIspRotCfg.enRotType
        || pstChnRes->stIspChnParam.eHDRType != (MI_ISP_HDRType_e)pstChnRes->stMhalIspInputCfg.eHDRMode
        || pstChnRes->stIspChnParam.e3DNRLevel != pstChnRes->stMhalIspInputCfg.u323DNRLevel)
    {
        DBG_KMSG(1235, "chn%d isp Rot org/cur(%d,%d), hdrtype (%d,%d), 3dnrlevel(%d,%d) \n", pstChnRes->chnId,
                 pstChnRes->stMhalIspRotCfg.enRotType, eMhalIspRotType, pstChnRes->stMhalIspInputCfg.eHDRMode,
                 pstChnRes->stIspChnParam.eHDRType, pstChnRes->stMhalIspInputCfg.u323DNRLevel, pstChnRes->stIspChnParam.e3DNRLevel);
        bRet = TRUE;
    }

    return bRet;
}

static inline MI_S32 _MI_ISP_IMPL_IsNeedIspInputCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_InBuffInfo_t *pstInputBuffInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bChnParamChange = FALSE;
    MI_BOOL bInputChanged = FALSE;
    MHalVpeIspRotationType_e eMhalIspRotType = E_MHAL_ISP_ROTATION_Off;
    MHalVpeBindWdmaID_e eWdmaId;
    MI_BOOL bFbcMode = FALSE;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    _MI_ISP_IMPL_TransRotToMhalType(&pstChnRes->stIspChnParam, &eMhalIspRotType);
    bInputChanged = _MI_ISP_IMPL_CheckInputAttrChanged(pstChnRes, 0, pstInputBuffInfo);
    bChnParamChange = _MI_ISP_IMPL_CheckChnParamChange(pstChnRes, eMhalIspRotType);
    eWdmaId = ((pstInputBuffInfo->u64MetaInfo >> 56) & 0xf) + E_MHAL_VPE_BIND_WDMA0;
    bFbcMode = (pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT);

    if (bInputChanged || bChnParamChange || eWdmaId != pstChnRes->stMhalIspInputCfg.eBindWdma
        || bFbcMode != pstChnRes->stMhalIspInputCfg.u32DmaFbcEnable)
    {
        DBG_KMSG(1275, "bInputChanged %d, bChnParamChange %d, wdmaid(%d,%d)\n", bInputChanged, bChnParamChange, eWdmaId,
                 pstChnRes->stMhalIspInputCfg.eBindWdma);
        if (CamOsAtomicRead(&pstChnRes->stAtomTask) != 0)
        {
            MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 1281, "chn %d MHalVpeIspInputConfig but atom !=0 drop input, layouttype %d\n",
                       pstChnRes->chnId, pstInputBuffInfo->ePhylayoutType);
            s32Ret = MI_ERR_ISP_BUSY;
        }
        else
        {
            pstChnRes->bNeedIspInputCfg = TRUE;
        }
    }

    return s32Ret;
}

static inline MI_U32 _MI_ISP_IMPL_GetTranPixelToBit(MI_SYS_PixelFormat_e ePixelFormat, MI_U32 u32FbcEnable, MI_U8 *pu8XOffsetAlign, MI_U32 *pu32PixelBit)
{
    MI_SYS_DataPrecision_e eBitMode;
    MI_U32 u32PixelBit = 8;

    if (_MI_ISP_IMPL_IsY2bYuv422(ePixelFormat))
    {
        u32PixelBit = 16;
    }
    else if (ePixelFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE && ePixelFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
    {
        eBitMode = (ePixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
        switch (eBitMode)
        {
            case E_MI_SYS_DATA_PRECISION_8BPP:
                u32PixelBit = 8;
                break;
            case E_MI_SYS_DATA_PRECISION_10BPP:
                u32PixelBit = 10;
                break;
            case E_MI_SYS_DATA_PRECISION_12BPP:
                u32PixelBit = 12;
                break;
            case E_MI_SYS_DATA_PRECISION_14BPP:
                DBG_WRN(1318, "E_MI_SYS_DATA_PRECISION_14BPP not support\n");
                u32PixelBit = 8;
                break;
            case E_MI_SYS_DATA_PRECISION_16BPP:
                u32PixelBit = 16;
                break;
            default:
                u32PixelBit = 8;
                break;
        }
    }
    else
    {
        DBG_WRN(1330, "not support format %u\n", ePixelFormat);
        u32PixelBit = 8;
    }

    if (u32FbcEnable)
    {
        u32PixelBit = 8;
    }

    *pu32PixelBit = u32PixelBit;

    return MI_SUCCESS;
}

static inline MI_U32 _MI_ISP_IMPL_GetOverlapOffset(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    if (pstChnRes->bSplit != TRUE)
        return 0;

    if (pstChnRes->eOverlap == E_MI_ISP_OVERLAP_NONE)
        return 0;

    if (g_forceOverlap >= 0)
        return g_forceOverlap;

    return (pstChnRes->eOverlap == E_MI_ISP_OVERLAP_128) ? 128 : 256;
}

static inline void _MI_ISP_IMPL_GetOutputLayout(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_U32 *pu32Columns, MI_U32 *pu32Rows)
{
    *pu32Columns = 1;
    *pu32Rows = 1;

    if (portId == 0)
        return;

    if (pstChnRes->bSplit == TRUE)
        *pu32Columns = pstChnRes->u32TotalMultiChnNum;
    else
        *pu32Rows = pstChnRes->u32TotalMultiChnNum;
}

static MI_S32 _MI_ISP_IMPL_TransSysInputTaskToCommonBufferInfo(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_InBuffInfo_t *pstInputBuffInfo, MI_ISP_DEV devId)
{
    MI_S32 s32Ret = E_MI_ERR_ILLEGAL_PARAM;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[pstInputTask->u32ChnId];

    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;
        MI_U16 u16Height = pstFrameData->stContentCropWindow.u16Height;

        if (pstFrameData->ePhylayoutType == NORMAL_FRAME_DATA && pstChnRes->stIspChnParam.eHDRType != E_MI_ISP_HDR_TYPE_OFF)
        {
            u16Height = u16Height / 2;
        }

        if (pstChnRes->u32TotalMultiChnNum == 1 || (pstChnRes->bSplit == TRUE && pstFrameData->ePhylayoutType == NORMAL_FRAME_DATA))
        {
            pstInputBuffInfo->stBufferRect.u16X = pstFrameData->stContentCropWindow.u16X;
            pstInputBuffInfo->stBufferRect.u16Y = pstFrameData->stContentCropWindow.u16Y;
            pstInputBuffInfo->stBufferRect.u16Width = pstFrameData->stContentCropWindow.u16Width;
            pstInputBuffInfo->stBufferRect.u16Height = u16Height;
            pstInputBuffInfo->ePixelFormat = pstFrameData->ePixelFormat;
            pstInputBuffInfo->u64MetaInfo = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg & ~(1ULL << 60);
            if ((pstInputBuffInfo->u64MetaInfo >> 61) == (MI_ISP_SIDEBAND_MSG_ENQUEUE(0) >> 61))
            {
                pstInputBuffInfo->u64MetaInfo = 0;
            }
            pstInputBuffInfo->eCompressMode = pstFrameData->eCompressMode;
            pstInputBuffInfo->ePhylayoutType = pstFrameData->ePhylayoutType;
            memcpy(pstInputBuffInfo->u32Stride, pstFrameData->u32Stride, sizeof(pstFrameData->u32Stride));
            memcpy(pstInputBuffInfo->phyAddr, pstFrameData->phyAddr, sizeof(pstFrameData->phyAddr));

            if (pstChnRes->bSplit == TRUE)
            {
                MI_U32 u32HalfWidth = pstFrameData->stContentCropWindow.u16Width / MI_ISP_SPLIT_SUB_CHN_NUM;
                MI_U32 u32Overlap = _MI_ISP_IMPL_GetOverlapOffset(pstChnRes);

                if (u32Overlap > u32HalfWidth)
                {
                    DBG_ERR(1378, "dev%d, chn%d overlap %d over half of input width %d \n", devId, pstInputTask->u32ChnId, u32Overlap,
                            pstFrameData->stContentCropWindow.u16Width);
                    return s32Ret;
                }
                pstInputBuffInfo->stBufferRect.u16Width = u32HalfWidth + u32Overlap;
            }

            return MI_SUCCESS;
        }

        DBG_ERR(1364, "dev%d, chn%d input Buff Type %d, only support one channel, totalmultichnnum %d \n", devId,
                pstInputTask->u32ChnId, pstInputTask->pastInputPortBufInfo[0]->eBufType, pstChnRes->u32TotalMultiChnNum);
    }
    else if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_FrameDataSubPlane_t *pstFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[0];
        MI_U16 u16Height = pstFrameData->u16Height;

        if (pstChnRes->stIspChnParam.eHDRType != E_MI_ISP_HDR_TYPE_OFF)
        {
            u16Height = u16Height / 2;
        }

        if (pstChnRes->u32TotalMultiChnNum == pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.u8SubPlaneNum)
        {
            pstInputBuffInfo->stBufferRect.u16X = 0;
            pstInputBuffInfo->stBufferRect.u16Y = 0;
            pstInputBuffInfo->stBufferRect.u16Width = pstFrameData->u16Width;
            pstInputBuffInfo->stBufferRect.u16Height = u16Height;
            pstInputBuffInfo->ePixelFormat = pstFrameData->ePixelFormat;
            pstInputBuffInfo->u64MetaInfo = pstFrameData->u64FrameId;
            pstInputBuffInfo->eCompressMode = pstFrameData->eCompressMode;
            pstInputBuffInfo->u32Stride[0] = pstFrameData->u16Stride[0];
            pstInputBuffInfo->u32Stride[1] = pstFrameData->u16Stride[1];
            pstInputBuffInfo->ePhylayoutType = NORMAL_FRAME_DATA;
            memcpy(pstInputBuffInfo->phyAddr, pstFrameData->phyAddr, sizeof(pstFrameData->phyAddr));
            return MI_SUCCESS;
        }

        DBG_ERR(1395, "input Buff Type %d, Channel Num %d, Buffer plane Num %d \n", pstInputTask->pastInputPortBufInfo[0]->eBufType,
                pstChnRes->u32TotalMultiChnNum, pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.u8SubPlaneNum);
    }
    else
    {
        DBG_ERR(1417, "dev%d chn %d, input buffer type %d err \n", devId, pstInputTask->u32ChnId,
                pstInputTask->pastInputPortBufInfo[0]->eBufType);
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_IMPL_GetInRdmaCropYCShift(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_InBuffInfo_t *pstInputBuffInfo, MI_U32 *pu32YShift, MI_U32 *pu32CShift, MI_U16 *pu16StartX)
{
    MI_BOOL bFbcMode = FALSE;
    MI_U8 u8StartXoffsetAlign = 0;
    MI_U32 u32PixelBit = 0;
    MI_U16 u16HWStartX = 0, u16SWStartX = 0;
    MI_U16 u16StartY = pstChnRes->stInputPortRes[0].stInputRect.u16Y & ~1;
    MI_U32 u32XUnit = 2;
    MI_U32 u32YShift = 0, u32CShift = 0;

    bFbcMode = (pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT);
    _MI_ISP_IMPL_GetTranPixelToBit(pstInputBuffInfo->ePixelFormat, bFbcMode, &u8StartXoffsetAlign, &u32PixelBit);

    while ((u32XUnit * u32PixelBit) % 128)
    {
        u32XUnit *= 2;
    }

    u16HWStartX = 0;
    u16SWStartX = ALIGN_DOWN(pstChnRes->stInputPortRes[0].stInputRect.u16X - u16HWStartX, u32XUnit);
    u32YShift = pstInputBuffInfo->u32Stride[0] * u16StartY + (u16SWStartX * u32PixelBit) / 8;
    u32CShift = 0;

    *pu32YShift = u32YShift;
    *pu32CShift = u32CShift;
    *pu16StartX = u16HWStartX;

    DBG_INFO(1454, "crop(%u,%u,%u,%u), u16HWStartX %u, u16SWStartX %u, u32YShift %u, u32CShift %u, u32Stride %u\n",
             pstChnRes->stInputPortRes[0].stInputRect.u16X, pstChnRes->stInputPortRes[0].stInputRect.u16Y,
             pstChnRes->stInputPortRes[0].stInputRect.u16Width, pstChnRes->stInputPortRes[0].stInputRect.u16Height, u16HWStartX,
             u16SWStartX, u32YShift, u32CShift, pstInputBuffInfo->u32Stride[0]);

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_GetSplitInputShift(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_InBuffInfo_t *pstInputBuffInfo, MI_U8 u8SubChn, MI_U32 *pu32Shift)
{
    MI_SYS_WindowRect_t *pstInputRect = &pstChnRes->stInputPortRes[0].stInputRect;
    MI_BOOL bFbcMode = (pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT);
    MI_U32 u32X = pstInputRect->u16X;
    MI_U32 u32PixelBit = 0;
    MI_U8 u8XOffsetAlign = 0;

    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME && u8SubChn)
    {
        u32X += pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Width / MI_ISP_SPLIT_SUB_CHN_NUM
                - _MI_ISP_IMPL_GetOverlapOffset(pstChnRes);
    }

    _MI_ISP_IMPL_GetTranPixelToBit(pstInputBuffInfo->ePixelFormat, bFbcMode, &u8XOffsetAlign, &u32PixelBit);
    *pu32Shift = pstInputBuffInfo->u32Stride[0] * pstInputRect->u16Y + u32X * u32PixelBit / 8;

    if ((u32X * u32PixelBit) % 128 || (pstInputBuffInfo->phyAddr[0] + *pu32Shift) % 16)
    {
        DBG_ERR(1470, "chn %d subisp %d, x %d of a %d bit input is not a multiple of 16 bytes \n", pstChnRes->chnId, u8SubChn, u32X,
                u32PixelBit);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static void _MI_ISP_IMPL_GetSplitOutputShift(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_SYS_FrameData_t *pstFrameData, MI_U8 u8SubChn, MI_U32 *pu32YShift, MI_U32 *pu32CShift)
{
    MI_U32 u32X = u8SubChn * (pstFrameData->u16Width / pstChnRes->u32TotalMultiChnNum);

    *pu32YShift = 0;
    *pu32CShift = 0;

    switch (pstFrameData->ePixelFormat)
    {
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        *pu32YShift = u32X;
        *pu32CShift = u32X;
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
    case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
    case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
    case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        *pu32YShift = u32X * 2;
        break;
    default:
        break;
    }
}

static inline MI_BOOL _MI_ISP_IMPL_NeedDropTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[pstOutputTask->u32ChnId];
    MI_BOOL bNeedDrop = FALSE;

    if (pstMHALCMDQ)
    {
        MI_U8 u8NodeId = 0;
        MI_U16 u16TaskFence = pstOutputTask->u16TaskFence;

        for (u8NodeId = 0; u8NodeId < MI_ISP_MAX_DROP_FENCE_NUM; u8NodeId++)
        {
            if (pstDevRes->stIspDropFence[u8NodeId].bStatus == TRUE)
            {
                if (u16TaskFence == pstDevRes->stIspDropFence[u8NodeId].u16DropFence
                    || u16TaskFence == pstDevRes->stIspDropFence[u8NodeId].u16DropFence + 1)
                {
                    bNeedDrop = TRUE;
                    pstDevRes->stIspDropFence[u8NodeId].bStatus = FALSE;
                }
                else if (u16TaskFence > pstDevRes->stIspDropFence[u8NodeId].u16DropFence)
                {
                    DBG_WRN(1485, "ISP DROP Fence %d missed, maybe picture is bad \n", pstDevRes->stIspDropFence[u8NodeId].u16DropFence);
                    pstDevRes->stIspDropFence[u8NodeId].bStatus = FALSE;
                    pstDevRes->stIspDropFence[u8NodeId].u16DropFence = 0;
                }
            }
        }
    }
    else
    {
        if (pstDevRes->stIspIsrAttr.eIspIrqStatus & E_MHAL_ISP_IRQ_FRAMEDROP)
        {
            bNeedDrop = TRUE;
        }
    }

    if (pstChnRes->stChnDbgInfo.u64ChnFrameCnt < pstChnRes->u32DropFrameCnt)
    {
        bNeedDrop = TRUE;
    }

    return bNeedDrop;
}

static mi_sys_TaskPrepareRes_e _MI_ISP_IMPL_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_S32 u32AtomTask = 0;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;
    MI_BOOL bNeedBuff = FALSE;
    MI_ISP_PORT portId = 0;
    mi_sys_TaskPrepareRes_e ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_ISP_IMPL_InputRes_t *pstInputPortRes = NULL;
    MI_ISP_IMPL_InBuffInfo_t stInputBuffInfo;

    memset(&stInputBuffInfo, 0, sizeof(MI_ISP_IMPL_InBuffInfo_t));
    MI_SYS_BUG_ON(1531, !pstBufConfig);
    MI_SYS_BUG_ON(1532, !pstInputTask);
    if (pUsrData == NULL)
    {
        DBG_ERR(1533, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 1536, "flow \n");
    if (pstDevRes->devId >= MI_ISP_MAX_DEVICE_NUM || pstInputTask->u32ChnId >= MI_ISP_MAX_CHANNEL_NUM)
    {
        DBG_ERR(1539, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, MI_ISP_MAX_DEVICE_NUM,
                pstInputTask->u32ChnId, MI_ISP_MAX_CHANNEL_NUM);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    MI_ISP_CHN_DOWN_READ(pstDevRes->devId, pstInputTask->u32ChnId, 1543, E_MI_SYS_TASK_PREPARE_DROP);
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    pstInputPortRes = &pstChnRes->stInputPortRes[0];
    pstChnDebugInfo->stPrePareFuncDbg.u64Cnt++;

    if (pstInputTask->u32MaxValidInputPortNum == 1 && pstInputTask->pastInputPortBufInfo[0] != NULL && pstChnRes->bStart == TRUE)
    {
        MI_ISP_GET_TIME_US(pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime);

        if (pstChnDebugInfo->bClearBindQ == TRUE)
        {
            MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 1564, "bClearBindQ %d Drop input\n", pstChnDebugInfo->bClearBindQ);
            goto DROP_TASK;
        }

        u32AtomTask = CamOsAtomicRead(&pstChnRes->stAtomTask);
        if (u32AtomTask > pstDevRes->u8InitAtomValue)
        {
            MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 1575, "u32AtomTask = %d, Init %d, rewind\n", u32AtomTask,
                       pstDevRes->u8InitAtomValue);
            ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
            goto EXIT;
        }

        pstChnRes->stIspChnParam = pstChnRes->stOrgIspChnParam;
        if (_MI_ISP_IMPL_TransSysInputTaskToCommonBufferInfo(pstInputTask, &stInputBuffInfo, pstDevRes->devId) != MI_SUCCESS)
        {
            DBG_ERR(1586, "TransSysInputTaskToCommonBufferInfo FAIL \n");
            goto DROP_TASK;
        }

        if (pstInputPortRes->bUserSetInputCrop == TRUE && stInputBuffInfo.ePhylayoutType == NORMAL_FRAME_DATA)
        {
            pstInputPortRes->stInputRect.u16X = ALIGN(pstInputPortRes->stOrgInputRect.u16X, 2);
            pstInputPortRes->stInputRect.u16Y = ALIGN(pstInputPortRes->stOrgInputRect.u16Y, 2);
            pstInputPortRes->stInputRect.u16Width = ALIGN_DOWN(pstInputPortRes->stOrgInputRect.u16Width, 2);
            pstInputPortRes->stInputRect.u16Height = ALIGN_DOWN(pstInputPortRes->stOrgInputRect.u16Height, 2);
            if (_MI_ISP_IMPL_CheckCropValid(&pstInputPortRes->stInputRect, &stInputBuffInfo.stBufferRect) != MI_SUCCESS)
            {
                DBG_WRN(1600, "chn %d input crop invalid \n", pstInputTask->u32ChnId);
            }
        }
        else
        {
            pstInputPortRes->stInputRect = stInputBuffInfo.stBufferRect;
        }

        _MI_ISP_IMPL_HWInputSizeWorkAround(&pstChnRes->stIspChnParam, &pstInputPortRes->stInputRect);
        pstInputPortRes->stOrgInputRect = pstInputPortRes->stInputRect;

        u16Width = pstInputPortRes->stInputRect.u16Width;
        u16Height = pstInputPortRes->stInputRect.u16Height;
        if (pstChnRes->stIspChnParam.eRot == E_MI_SYS_ROTATE_90 || pstChnRes->stIspChnParam.eRot == E_MI_SYS_ROTATE_270)
        {
            MI_U16 u16temp = u16Width;

            u16Width = u16Height;
            u16Height = u16temp;
        }

        for (portId = 0; portId < MI_ISP_MAX_OUTPUTPORT_NUM; portId++)
        {
            MI_ISP_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[portId];
            MI_U32 u32AllocBuffHeight = 0;
            MI_U32 u32Columns, u32Rows;

            if (pstOutputPortRes->bEnable != TRUE)
            {
                continue;
            }

            pstOutputPortRes->stOutPutParam = pstOutputPortRes->stOrgOutPutParam;
            if (portId == 0)
            {
                if (pstOutputPortRes->stOutPutParam.stCropRect.u16X != 0 || pstOutputPortRes->stOutPutParam.stCropRect.u16Y != 0
                    || pstOutputPortRes->stOutPutParam.stCropRect.u16Width != u16Width
                    || pstOutputPortRes->stOutPutParam.stCropRect.u16Height != u16Height)
                {
                    DBG_WRN(1643, "output port%d,set size(%d,%d,%d,%d), no support crop, adjust rect(%d,%d,%d,%d)\n", 0,
                            pstOutputPortRes->stOutPutParam.stCropRect.u16X, pstOutputPortRes->stOutPutParam.stCropRect.u16Y,
                            pstOutputPortRes->stOutPutParam.stCropRect.u16Width, pstOutputPortRes->stOutPutParam.stCropRect.u16Height,
                            0, 0, u16Width, u16Height);
                    pstOutputPortRes->stOutPutParam.stCropRect.u16X = 0;
                    pstOutputPortRes->stOutPutParam.stCropRect.u16Y = 0;
                    pstOutputPortRes->stOutPutParam.stCropRect.u16Width = u16Width;
                    pstOutputPortRes->stOutPutParam.stCropRect.u16Height = u16Height;
                }
                pstOutputPortRes->stOutPutParam.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
            }
            else if (portId == 1)
            {
                MI_SYS_WindowRect_t stCropSrcWinSize;

                stCropSrcWinSize.u16X = 0;
                stCropSrcWinSize.u16Y = 0;
                stCropSrcWinSize.u16Width = u16Width;
                stCropSrcWinSize.u16Height = u16Height;
                if (pstOutputPortRes->bUserSet == FALSE || pstOutputPortRes->stOutPutParam.stCropRect.u16Height == 0
                    || pstOutputPortRes->stOutPutParam.stCropRect.u16Width == 0)
                {
                    pstOutputPortRes->stOutPutParam.stCropRect.u16X = 0;
                    pstOutputPortRes->stOutPutParam.stCropRect.u16Y = 0;
                    pstOutputPortRes->stOutPutParam.stCropRect.u16Width = ALIGN_DOWN(u16Width, 2);
                    pstOutputPortRes->stOutPutParam.stCropRect.u16Height = u16Height;
                }
                if (_MI_ISP_IMPL_CheckCropValid(&pstOutputPortRes->stOutPutParam.stCropRect, &stCropSrcWinSize) != MI_SUCCESS)
                {
                    DBG_WRN(1677, "chn %d port1 crop invalid \n", pstInputTask->u32ChnId);
                }
                if (pstChnRes->bSplit == TRUE)
                {
                    MI_SYS_WindowRect_t *pstCropRect = &pstOutputPortRes->stOutPutParam.stCropRect;
                    MI_U32 u32Overlap = _MI_ISP_IMPL_GetOverlapOffset(pstChnRes);

                    if (pstCropRect->u16X + pstCropRect->u16Width + u32Overlap > pstInputPortRes->stInputRect.u16Width)
                    {
                        if (pstCropRect->u16X + u32Overlap >= pstInputPortRes->stInputRect.u16Width)
                        {
                            DBG_ERR(1679, "chn %d port1 crop x %d, overlap %d, input width %d \n", pstInputTask->u32ChnId,
                                    pstCropRect->u16X, u32Overlap, pstInputPortRes->stInputRect.u16Width);
                            goto DROP_TASK;
                        }
                        pstCropRect->u16Width = pstInputPortRes->stInputRect.u16Width - pstCropRect->u16X - u32Overlap;
                    }
                    pstChnRes->u32SubOutputX = u32Overlap;
                }
            }
            else
            {
                if (pstOutputPortRes->stOutPutParam.stCropRect.u16X != 0 || pstOutputPortRes->stOutPutParam.stCropRect.u16Y != 0
                    || pstOutputPortRes->stOutPutParam.stCropRect.u16Width != u16Width / 2
                    || pstOutputPortRes->stOutPutParam.stCropRect.u16Height != u16Height / 2
                    || pstOutputPortRes->stOutPutParam.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    DBG_WRN(1691,
                            "output port%d,set size(%d,%d,%d,%d), pixel %d, output w/h only support src 1/2, adjust rect(%d,%d,%d,%d)",
                            2, pstOutputPortRes->stOutPutParam.stCropRect.u16X, pstOutputPortRes->stOutPutParam.stCropRect.u16Y,
                            pstOutputPortRes->stOutPutParam.stCropRect.u16Width, pstOutputPortRes->stOutPutParam.stCropRect.u16Height,
                            pstOutputPortRes->stOutPutParam.ePixelFormat, 0, 0, u16Width / 2, u16Height / 2,
                            E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420);
                    pstOutputPortRes->stOutPutParam.stCropRect.u16X = 0;
                    pstOutputPortRes->stOutPutParam.stCropRect.u16Y = 0;
                    pstOutputPortRes->stOutPutParam.stCropRect.u16Width = u16Width / 2;
                    pstOutputPortRes->stOutPutParam.stCropRect.u16Height = u16Height / 2;
                    pstOutputPortRes->stOutPutParam.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
                }
            }

            _MI_ISP_IMPL_GetOutputLayout(pstChnRes, portId, &u32Columns, &u32Rows);
            u32AllocBuffHeight = pstOutputPortRes->stOutPutParam.stCropRect.u16Height * u32Rows;
            pstOutputPortRes->stOrgOutPutParam = pstOutputPortRes->stOutPutParam;
            bNeedBuff = TRUE;
            pstBufConfig->astOutputPortPerfBufConfig[portId].eBufType = E_MI_SYS_BUFDATA_FRAME;
            pstBufConfig->astOutputPortPerfBufConfig[portId].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFormat = pstOutputPortRes->stOutPutParam.ePixelFormat;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Width = pstOutputPortRes->stOutPutParam.stCropRect.u16Width * u32Columns;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Height = u32AllocBuffHeight;
            pstBufConfig->bSupportInplaceProcess[portId] = FALSE;
            pstBufConfig->bNeedAllocOutputBuf[portId] = TRUE;
            DBG_INFO(1730, "port %d, width %d, height %d, pixel %d \n", portId,
                     pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Width,
                     pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Height,
                     pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFormat);
        }

        if (pstChnRes->bSplit == TRUE)
        {
            MI_U32 u32SubChn, u32Shift;

            for (u32SubChn = 0; u32SubChn < pstChnRes->u32TotalMultiChnNum; u32SubChn++)
            {
                if (_MI_ISP_IMPL_GetSplitInputShift(pstChnRes, pstInputTask, &stInputBuffInfo, u32SubChn, &u32Shift) != MI_SUCCESS)
                {
                    goto DROP_TASK;
                }
            }
        }

        if (_MI_ISP_IMPL_IsNeedIspInputCfg(pstChnRes, &stInputBuffInfo) != MI_SUCCESS)
        {
            MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 1740, "chn %d IsNeedIspInputCfg Fail drop input\n", pstChnRes->chnId);
            goto DROP_TASK;
        }

        MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 1745, "flow \n");
        if (bNeedBuff)
        {
            ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
            goto EXIT;
        }

        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 1749, "all port disable, drop input\n");
    }
    else
    {
        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 1552, "maxinputnum %d, inputbufinfo %p, status %d \n",
                   pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);
    }

DROP_TASK:
    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
EXIT:
    MI_ISP_GET_TIME_US(pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x10, 1760, "Prepare CostTime %llu, Isr->Prepare time %llu \n",
               MI_ISP_TIME_DIFF(pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime, pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstDevRes->stIspIsrAttr.u64FrameDoneTime, pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime));

    if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS)
    {
        if (pstInputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE && pstChnDebugInfo->bClearInputBuffer == TRUE)
        {
            void *pBuffer = NULL;
            MI_U32 u32BuffSize = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize / 2;

            pBuffer = mi_sys_Vmap(pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0], u32BuffSize, FALSE);
            memset(pBuffer, 0xaa, u32BuffSize);
            mi_sys_UnVmap(pBuffer);
        }

        if (pstChnRes->pVirZoomTable != NULL && pstChnRes->u32EntryNum != 0 && pstChnRes->eZoomStatus == E_MI_ISP_ZOOM_STATUS_START)
        {
            _MI_ISP_IMPL_SetPortSmoothZoom(pstDevRes->devId, pstChnRes->chnId, pstInputTask);
        }
    }
    else if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 1787, "drop task cnt %llu \n", pstChnDebugInfo->u64DropTaskCnt);
    }

    MI_ISP_CHN_UP_READ(pstDevRes->devId, pstInputTask->u32ChnId, 1790);

    return ePrePareTaskStatus;
}

static mi_sys_TaskPrepareRes_e _MI_ISP_IMPL_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U32 u8PortId = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 1804, "flow \n");
    if (pstDevRes->devId >= MI_ISP_MAX_DEVICE_NUM || pstInputTask->u32ChnId >= MI_ISP_MAX_CHANNEL_NUM)
    {
        DBG_ERR(1807, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, MI_ISP_MAX_DEVICE_NUM,
                pstInputTask->u32ChnId, MI_ISP_MAX_CHANNEL_NUM);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    MI_ISP_CHN_DOWN_READ(pstDevRes->devId, pstInputTask->u32ChnId, 1811, E_MI_SYS_TASK_PREPARE_DROP);
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];

    for (u8PortId = 0; u8PortId < MI_ISP_MAX_OUTPUTPORT_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] != NULL)
        {
            if (pstChnRes->stChnDbgInfo.u64ChnFrameCnt < pstChnRes->u32DropFrameCnt)
            {
                DBG_KMSG(1820, "%s isp port %u, drop\n", __func__, u8PortId);
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = TRUE;
            }
            else
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = FALSE;
            }

            if (pstChnRes->pVirZoomTable != NULL && pstChnRes->u32EntryNum != 0 && pstChnRes->eZoomStatus == E_MI_ISP_ZOOM_STATUS_START)
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg =
                    ((MI_U64)(pstChnRes->stZoomCropWin.u16X & 0x1fff)) | ((MI_U64)(pstChnRes->stZoomCropWin.u16Y & 0xfff) << 13)
                    | ((MI_U64)(pstChnRes->stZoomCropWin.u16Width & 0x1fff) << 25)
                    | ((MI_U64)(pstChnRes->stZoomCropWin.u16Height & 0xfff) << 38)
                    | ((MI_U64)(pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePixelFormat & 0xff) << 50) | (1ULL << 61);
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg |= (1ULL << 60);
            }
        }
    }

    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 1840, "flow \n");
    MI_ISP_CHN_UP_READ(pstDevRes->devId, pstInputTask->u32ChnId, 1842);

    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}
static MHalVpeIspChGroup_e _MI_ISP_IMPL_GetFreeChGroup(MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_U32 u32Used = 0;
    MI_U32 i;

    for (i = 0; i < 32; i++)
    {
        if (pstDevRes->pstChnRes[i] && pstDevRes->pstChnRes[i]->bCreate == TRUE)
            u32Used |= 1 << pstDevRes->pstChnRes[i]->stMhalIspInputCfg.eChGroupID;
    }

    for (i = E_ISP_GROUP_ID0; i < E_ISP_GROUP_MAX; i++)
    {
        if (!(u32Used & (1 << i)))
            break;
    }

    return (MHalVpeIspChGroup_e)i;
}

static mi_sys_TaskStatus_e _MI_ISP_IMPL_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_BOOL bHasOutBuf = FALSE;
    MI_U8 i = 0;
    MI_BOOL bAllFrameRateCtl = TRUE;
    MI_BOOL bForceIspSclAckEnable = FALSE;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DROP;
    MI_U64 u64IspProcessCostTime = 0;
    MI_U32 u32DevId = 0;
    MI_U8 u8IspChnId = 0;
    MI_ISP_PORT portId = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_ISP_IMPL_InputRes_t *pstInputRes = NULL;
    MI_ISP_IMPL_InBuffInfo_t stInputBuffInfo;

    memset(&stInputBuffInfo, 0, sizeof(MI_ISP_IMPL_InBuffInfo_t));

    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 1870, "flow \n");

    MI_SYS_BUG_ON(1872, !pstInputTask);
    if (pstDevRes->devId >= 1 || pstInputTask->u32ChnId >= 32)
    {
        DBG_ERR(1875, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, 1,
                pstInputTask->u32ChnId, 32);
        return E_MI_SYS_TASK_DROP;
    }

    MI_ISP_CHN_DOWN_READ(pstDevRes->devId, pstInputTask->u32ChnId, 1879, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    pstInputRes = &pstChnRes->stInputPortRes[0];

    pstChnDebugInfo->stEnqueFuncDbg.u64Cnt++;

    if (pstInputRes->stBindSetting.u32BindMode == 0)
    {
        pstInputRes->stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }

    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL)
    {
        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 1897, "maxValidinputNum %d, inputbufferinfo %p, chn bstart %d\n",
                   pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);

        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (pstOutputTask == NULL)
    {
        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 1908, "output task %p \n", pstOutputTask);

        eTaskStatus = E_MI_SYS_TASK_DROP;
        pstChnDebugInfo->u32EnqueOutTaskNullCnt++;
        goto EXIT;
    }

    if (_MI_ISP_IMPL_TransSysInputTaskToCommonBufferInfo(pstInputTask, &stInputBuffInfo, pstDevRes->devId) != MI_SUCCESS)
    {
        DBG_ERR(1919, "TransSysInputTaskToCommonBufferInfo FAIL \n");
        eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    MI_ISP_GET_TIME_US(pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime);

    if (pstMHALCMDQ == NULL)
    {
        pstInputTask->pInputTaskDrvPrivData = (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt;
    }

    pstDevRes->pstCmdQInf = pstMHALCMDQ;
    bForceIspSclAckEnable = (pstChnRes->stOutputPortRes[0].stBindModeInfo.eModId != E_MI_MODULE_ID_SCL) ? TRUE : FALSE;

    if (pstChnRes->bNeedIspInputCfg == TRUE)
    {
        MI_U8 u8SensorId = 0;

        for (i = 0; i < pstChnRes->u32TotalMultiChnNum; i++)
        {
            MHalPixelFormat_e eMhalPixel;
            MHalDataPrecision_e eMhalPre;
            MHalVpeIspRotationType_e eMhalIspRotType = E_MHAL_ISP_ROTATION_Off;
            MHalVpeBindWdmaID_e eWdmaId = E_MHAL_VPE_BIND_WDMA_INVALID;
            MI_BOOL bFbcMode;

            if (pstInputRes->stBindModeInfo.eModId == E_MI_MODULE_ID_VIF)
            {
                eWdmaId = ((stInputBuffInfo.u64MetaInfo >> 56) & 0xF) + E_MHAL_VPE_BIND_WDMA0;
            }

            bFbcMode = (stInputBuffInfo.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT) ? TRUE : FALSE;

            _MI_ISP_IMPL_TransRotToMhalType(&pstChnRes->stIspChnParam, &eMhalIspRotType);
            _MI_ISP_IMPL_TransPixelFormatToMhal(stInputBuffInfo.ePixelFormat, &eMhalPixel, &eMhalPre);

            if (eMhalIspRotType != E_MHAL_ISP_ROTATION_Off
                && (eMhalPixel < E_MHAL_PIXEL_FRAME_RGB_BAYER_RG || eMhalPixel > E_MHAL_PIXEL_FRAME_RGBIR_I1))
            {
                DBG_ERR(1962, "isp chn%d rot%d input only support bayer pixel, cur mhal pixel %d \n", pstChnRes->chnId,
                        eMhalIspRotType, eMhalPixel);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }

            pstChnRes->stMhalIspRotCfg.enRotType = eMhalIspRotType;
            DBG_KMSG(1968, "chn %d subisp %d MHalVpeIspRotationConfig rotate:%d\n", pstInputTask->u32ChnId, i,
                     pstChnRes->stMhalIspRotCfg.enRotType);
            MHalVpeIspRotationConfig(pstChnRes->pIspCtx[i], &pstChnRes->stMhalIspRotCfg);

            pstChnRes->stMhalIspInputCfg.u32DmaFbcEnable = bFbcMode;

            if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                MI_SYS_FrameDataSubPlane_t *pstFrameData =
                    &pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[i];

                if (pstInputRes->stBindModeInfo.eModId == E_MI_MODULE_ID_VIF)
                {
                    eWdmaId = ((pstFrameData->u64FrameId >> 56) & 0xF) + E_MHAL_VPE_BIND_WDMA0;
                }
                else
                {
                    eWdmaId = E_MHAL_VPE_BIND_WDMA_INVALID;
                }
            }

            pstChnRes->stMhalIspInputCfg.u32Width = pstInputRes->stInputRect.u16Width;
            pstChnRes->stMhalIspInputCfg.u32Height = pstInputRes->stInputRect.u16Height;
            pstChnRes->stMhalIspInputCfg.ePixelFormat = eMhalPixel;
            pstChnRes->stMhalIspInputCfg.eDataPrecision = eMhalPre;
            pstChnRes->stMhalIspInputCfg.eCompressMode = E_MHAL_COMPRESS_MODE_NONE;
            pstChnRes->stMhalIspInputCfg.eHDRMode = pstChnRes->stIspChnParam.eHDRType;
            pstChnRes->stMhalIspInputCfg.u323DNRLevel = pstChnRes->stIspChnParam.e3DNRLevel;
            pstChnRes->stMhalIspInputCfg.eBindWdma = eWdmaId;
            pstChnRes->stMhalIspInputCfg.bForceIspSclAckEnable = bForceIspSclAckEnable;
            if (pstChnRes->u32TotalMultiChnNum > 1 && pstChnRes->stMhalIspInputCfg.eChGroupID == E_ISP_GROUP_NONE)
            {
                pstDevRes->eCurUseIspChGroup = _MI_ISP_IMPL_GetFreeChGroup(pstDevRes);
                if (pstDevRes->eCurUseIspChGroup < E_ISP_GROUP_MAX)
                    pstChnRes->stMhalIspInputCfg.eChGroupID = pstDevRes->eCurUseIspChGroup;
            }
            pstChnRes->stMhalIspInputCfg.eChSync3AType = pstChnRes->stIspChnAttr.u32Sync3AType;

            if (pstChnRes->u32TotalMultiChnNum > 1 && pstChnRes->stMhalIspInputCfg.eChGroupID == E_ISP_GROUP_NONE)
            {
                DBG_ERR(2003, "Dev %d, chn %d isp group %d over max %d \n", u32DevId, pstChnRes->chnId,
                        pstDevRes->eCurUseIspChGroup, E_ISP_GROUP_MAX);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }

            if (pstChnRes->bSplit == TRUE)
            {
                u8SensorId = 0;
            }

            while (u8SensorId < E_MI_ISP_SENSOR_MAX)
            {
                if ((1 << u8SensorId++) & pstChnRes->stIspChnAttr.u32SensorBindId)
                {
                    pstChnRes->stMhalIspInputCfg.eSensorBind = (MHalVpeSensorID_e)u8SensorId;
                    break;
                }
                pstChnRes->stMhalIspInputCfg.eSensorBind = E_MHAL_VPE_SENSOR_INVALID;
            }

            _MI_ISP_IMPL_GetInputMode(pstInputRes->stBindSetting.u32BindMode, pstInputRes->eInputPixel,
                                      &pstChnRes->stMhalIspInputCfg.eInput);

            DBG_KMSG(2025, "chn %d subisp %d MHalVpeIspInputConfig  res:%u * %u, ePixFmt:%d, dataPre %d, eInput: %d, eHDRMode: %d, u323DNRLevel: %u, FBC %d, intype %d, bindwdma %d, sensorbind %d\n",
                     pstInputTask->u32ChnId, i, pstChnRes->stMhalIspInputCfg.u32Width,
                     pstChnRes->stMhalIspInputCfg.u32Height, pstChnRes->stMhalIspInputCfg.ePixelFormat,
                     pstChnRes->stMhalIspInputCfg.eDataPrecision, pstChnRes->stMhalIspInputCfg.eInput,
                     pstChnRes->stMhalIspInputCfg.eHDRMode, pstChnRes->stMhalIspInputCfg.u323DNRLevel,
                     pstChnRes->stMhalIspInputCfg.u32DmaFbcEnable, pstChnRes->stMhalIspInputCfg.enInType,
                     pstChnRes->stMhalIspInputCfg.eBindWdma, pstChnRes->stMhalIspInputCfg.eSensorBind);
            DBG_KMSG(2035, "groupid %d, sensorbind %d sync3a %d, AckEnable %d", pstChnRes->stMhalIspInputCfg.eChGroupID,
                     pstChnRes->stMhalIspInputCfg.eSensorBind, pstChnRes->stMhalIspInputCfg.eChSync3AType,
                     pstChnRes->stMhalIspInputCfg.bForceIspSclAckEnable);

            if (MHalVpeIspInputConfig(pstChnRes->pIspCtx[i], &pstChnRes->stMhalIspInputCfg) != TRUE)
            {
                DBG_ERR(2039, "chn %d subisp %d MHalVpeIspInputConfig fail \n", pstInputTask->u32ChnId, i);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
            pstChnRes->stMhalIspInputCfg.eBindWdma =
                ((stInputBuffInfo.u64MetaInfo >> 56) & 0xF) + E_MHAL_VPE_BIND_WDMA0;
        }
        pstChnRes->bNeedIspInputCfg = FALSE;
    }

    if (pstChnRes->stMhalIspInputCfg.bForceIspSclAckEnable != bForceIspSclAckEnable)
    {
        for (i = 0; i < pstChnRes->u32TotalMultiChnNum; i++)
        {
            if (MHalVpeIspConfigAckTie1(pstChnRes->pIspCtx[i], bForceIspSclAckEnable) != TRUE)
            {
                DBG_ERR(2047, "chn %d subisp %d MHalVpeIspConfigAckTie1 fail \n", pstInputTask->u32ChnId, i);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
        }
        pstChnRes->stMhalIspInputCfg.bForceIspSclAckEnable = bForceIspSclAckEnable;
    }

    for (portId = 0; portId < 3; portId++)
    {
        MI_ISP_IMPL_OutputRes_t *pstIspOutputPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstOutputTask->pastOutputPortBufInfo[portId] != NULL)
        {
            pstIspOutputPortRes->stPortDebugInfo.u64GetOutputBufferCnt++;
            bHasOutBuf = TRUE;
        }
        else if (pstIspOutputPortRes->bEnable == TRUE)
        {
            pstIspOutputPortRes->stPortDebugInfo.u64GetOutputBuffFailCnt++;
            bAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[portId];
        }
    }

    {
        MI_BOOL bonlyIrPortBuffer = (pstChnRes->stOutputPortRes[2].bEnable
                                     && pstOutputTask->pastOutputPortBufInfo[1] == NULL
                                     && pstOutputTask->pastOutputPortBufInfo[0] == NULL)
                                        ? TRUE
                                        : FALSE;

        if (bonlyIrPortBuffer)
        {
            MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 2076, "Only IR output get buffer, drop \n");
            eTaskStatus = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }
    }

    if (!bHasOutBuf)
    {
        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 2083, "all output not get output buffer, drop \n");
        eTaskStatus = (bAllFrameRateCtl || pstInputRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                          ? E_MI_SYS_TASK_DROP
                          : E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    for (u8IspChnId = 0; u8IspChnId < pstChnRes->u32TotalMultiChnNum; u8IspChnId++)
    {
        MI_U32 IspInYaddrShift = 0, IspInCaddrShift = 0;
        MI_U32 u32SplitInShift = 0;
        MI_U16 u16IspRdmaStartX = 0;
        MI_U32 u32OutDmaYaddrShift = 0, u32OutDmaCaddrShift = 0;
        MHalVpeIspProcessConfig_t stIspProcessCfg;
        MHalFrameInfo_t stFrameInfo;

        memset(&stIspProcessCfg, 0, sizeof(MHalVpeIspProcessConfig_t));
        memset(&stFrameInfo, 0, sizeof(MHalFrameInfo_t));

        if (u8IspChnId >= 4)
        {
            DBG_WRN(2110, "ispchnid %d >= max %d \n", u8IspChnId, 4);
            goto EXIT;
        }

        if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            MI_SYS_FrameDataSubPlane_t *pstFrameData =
                &pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[u8IspChnId];

            stInputBuffInfo.u64MetaInfo = pstFrameData->u64FrameId;
        }

        for (i = 0; i < pstOutputTask->u32MaxValidOutputPortNum; i++)
        {
            if (pstOutputTask->pastOutputPortBufInfo[i] != NULL)
            {
                if (pstOutputTask->pastOutputPortBufInfo[i]->u64Pts == (MI_U64)-1)
                {
                    stFrameInfo.u64NextPTS = pstDevRes->stIspIsrAttr.u64FrameDoneTime;
                }
                else
                {
                    stFrameInfo.u64NextPTS = pstOutputTask->pastOutputPortBufInfo[i]->u64Pts;
                }
                break;
            }
        }

        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x4, 2138, "chn %d MHalVpeIspNextFramePTS %llu \n",
                   pstInputTask->u32ChnId, stFrameInfo.u64NextPTS);

        MHalVpeIspNextFramePTS(pstChnRes->pIspCtx[u8IspChnId], pstMHALCMDQ, &stFrameInfo);

        if (pstChnRes->bSplit != TRUE && pstInputRes->stBindSetting.u32BindMode != E_MI_SYS_BIND_TYPE_REALTIME
            && stInputBuffInfo.ePhylayoutType != REALTIME_FRAME_DATA && pstInputRes->stInputRect.u16Width
            && pstInputRes->stInputRect.u16Height)
        {
            _MI_ISP_IMPL_GetInRdmaCropYCShift(pstChnRes, &stInputBuffInfo, &IspInYaddrShift, &IspInCaddrShift,
                                              &u16IspRdmaStartX);
        }

        if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            MI_SYS_FrameDataSubPlane_t *pstFrameData =
                &pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[u8IspChnId];

            for (i = 0; i < 2; i++)
            {
                stInputBuffInfo.phyAddr[i] = pstFrameData->phyAddr[i];
            }
        }

        if (pstChnRes->bSplit == TRUE
            && _MI_ISP_IMPL_GetSplitInputShift(pstChnRes, pstInputTask, &stInputBuffInfo, u8IspChnId, &u32SplitInShift) != MI_SUCCESS)
        {
            eTaskStatus = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }

        if (pstOutputTask->pastOutputPortBufInfo[1] != NULL)
        {
            MI_ISP_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[1];
            MI_SYS_WindowRect_t *pstOutputCropRect = &pstOutputPortRes->stOutPutParam.stCropRect;
            MI_ISP_IMPL_PortDebugInfo_t *pstIspPortDebugInfo = &pstOutputPortRes->stPortDebugInfo;
            MI_SYS_FrameData_t *pstOutputPort1FrameData = &pstOutputTask->pastOutputPortBufInfo[1]->stFrameData;
            MI_SYS_WindowRect_t stOutputBuff;

            stOutputBuff.u16X = 0;
            stOutputBuff.u16Y = 0;
            stOutputBuff.u16Width = pstOutputPort1FrameData->u32Stride[0];
            stOutputBuff.u16Height = pstOutputPort1FrameData->u16Height / pstChnRes->u32TotalMultiChnNum;

            if (pstChnRes->bSplit == TRUE)
            {
                _MI_ISP_IMPL_GetSplitOutputShift(pstChnRes, pstOutputPort1FrameData, u8IspChnId, &u32OutDmaYaddrShift,
                                                 &u32OutDmaCaddrShift);
            }
            else if (pstOutputPort1FrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                u32OutDmaYaddrShift = u8IspChnId * (stOutputBuff.u16Width * stOutputBuff.u16Height);
                u32OutDmaCaddrShift = u8IspChnId * (stOutputBuff.u16Width * (stOutputBuff.u16Height / 2));
            }
            else if (pstOutputPort1FrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
            {
                u32OutDmaYaddrShift = u8IspChnId * (stOutputBuff.u16Width * stOutputBuff.u16Height);
                u32OutDmaCaddrShift = u32OutDmaYaddrShift;
            }
            else if (pstOutputPort1FrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
                u32OutDmaYaddrShift = u8IspChnId * (stOutputBuff.u16Width * stOutputBuff.u16Height);
            }

            stIspProcessCfg.stExtDmaCfg.bDmaPortEn = TRUE;
            stIspProcessCfg.stExtDmaCfg.enFormat = pstOutputPortRes->stOutPutParam.ePixelFormat;
            stIspProcessCfg.stExtDmaCfg.stCropInfo.bCropEn = TRUE;
            stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16X = pstOutputCropRect->u16X
                                                                   + (u8IspChnId ? pstChnRes->u32SubOutputX : 0);
            stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Y = pstOutputCropRect->u16Y;
            stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Width = pstOutputCropRect->u16Width;
            stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Height = pstOutputCropRect->u16Height;
            stIspProcessCfg.stExtDmaCfg.u32Stride[0] = pstOutputPort1FrameData->u32Stride[0];
            stIspProcessCfg.stExtDmaCfg.u32Stride[1] = pstOutputPort1FrameData->u32Stride[1];
            stIspProcessCfg.stExtDmaCfg.u32Stride[2] = pstOutputPort1FrameData->u32Stride[2];
            stIspProcessCfg.stExtDmaCfg.u64PhyAddr[0] = pstOutputPort1FrameData->phyAddr[0] + u32OutDmaYaddrShift;
            stIspProcessCfg.stExtDmaCfg.u64PhyAddr[1] = pstOutputPort1FrameData->phyAddr[1] + u32OutDmaCaddrShift;
            stIspProcessCfg.stExtDmaCfg.u64PhyAddr[2] = pstOutputPort1FrameData->phyAddr[2];
            stIspProcessCfg.stExtDmaCfg.u64MetaInfo = stInputBuffInfo.u64MetaInfo;

            MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x1, 2202,
                       "chn %d isp output port: bcropen %d, crop(%d,%d,%d,%d), bporten %d, pixel %d, phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx \n",
                       pstOutputTask->u32ChnId, stIspProcessCfg.stExtDmaCfg.stCropInfo.bCropEn,
                       stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16X,
                       stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Y,
                       stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Width,
                       stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Height,
                       stIspProcessCfg.stExtDmaCfg.bDmaPortEn, stIspProcessCfg.stExtDmaCfg.enFormat,
                       stIspProcessCfg.stExtDmaCfg.u64PhyAddr[0], stIspProcessCfg.stExtDmaCfg.u64PhyAddr[1],
                       stIspProcessCfg.stExtDmaCfg.u32Stride[0], stIspProcessCfg.stExtDmaCfg.u32Stride[1],
                       stIspProcessCfg.stExtDmaCfg.u64MetaInfo);

            pstOutputPortRes->u32OutputBuffStride = stIspProcessCfg.stExtDmaCfg.u32Stride[0];

            _MI_ISP_IMPL_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[1], pstIspPortDebugInfo, TRUE);
        }
        else
        {
            stIspProcessCfg.stExtDmaCfg.bDmaPortEn = FALSE;
        }

        if (pstOutputTask->pastOutputPortBufInfo[2] != NULL)
        {
            MI_ISP_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[2];

            stIspProcessCfg.stIrDmaCfg.bDmaPortEn = TRUE;
            stIspProcessCfg.stIrDmaCfg.u32Stride[0] =
                pstOutputTask->pastOutputPortBufInfo[2]->stFrameData.u32Stride[0];
            stIspProcessCfg.stIrDmaCfg.u32Stride[1] =
                pstOutputTask->pastOutputPortBufInfo[2]->stFrameData.u32Stride[1];
            stIspProcessCfg.stIrDmaCfg.u32Stride[2] =
                pstOutputTask->pastOutputPortBufInfo[2]->stFrameData.u32Stride[2];
            stIspProcessCfg.stIrDmaCfg.u64PhyAddr[0] =
                pstOutputTask->pastOutputPortBufInfo[2]->stFrameData.phyAddr[0];
            stIspProcessCfg.stIrDmaCfg.u64PhyAddr[1] =
                pstOutputTask->pastOutputPortBufInfo[2]->stFrameData.phyAddr[1];
            stIspProcessCfg.stIrDmaCfg.u64PhyAddr[2] =
                pstOutputTask->pastOutputPortBufInfo[2]->stFrameData.phyAddr[2];

            pstOutputPortRes->u32OutputBuffStride = stIspProcessCfg.stIrDmaCfg.u32Stride[0];

            _MI_ISP_IMPL_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[2], &pstOutputPortRes->stPortDebugInfo,
                                          TRUE);
        }
        else
        {
            stIspProcessCfg.stIrDmaCfg.bDmaPortEn = FALSE;
        }

        stIspProcessCfg.stVidInfo.u32Stride[0] = stInputBuffInfo.u32Stride[0];
        stIspProcessCfg.stVidInfo.u32Stride[1] = stInputBuffInfo.u32Stride[1];
        stIspProcessCfg.stVidInfo.u32Stride[2] = stInputBuffInfo.u32Stride[2];
        stIspProcessCfg.stVidInfo.u64PhyAddr[0] = stInputBuffInfo.phyAddr[0] + IspInYaddrShift + u32SplitInShift;
        stIspProcessCfg.stVidInfo.u64PhyAddr[1] = stInputBuffInfo.phyAddr[1] + IspInCaddrShift;
        stIspProcessCfg.stVidInfo.u64PhyAddr[2] = stInputBuffInfo.phyAddr[2];
        stIspProcessCfg.stVidInfo.u32StartOffsetX[0] = u16IspRdmaStartX;
        stIspProcessCfg.stVidInfo.u32StartOffsetX[1] = u16IspRdmaStartX;
        stIspProcessCfg.stVidInfo.u32StartOffsetX[2] = u16IspRdmaStartX;
        stIspProcessCfg.stVidInfo.u64MetaInfo = stInputBuffInfo.u64MetaInfo;

        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x1, 2264,
                   "chn %d isp%d ir port: bporten %d, phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx \n",
                   pstOutputTask->u32ChnId, u8IspChnId, stIspProcessCfg.stIrDmaCfg.bDmaPortEn,
                   stIspProcessCfg.stIrDmaCfg.u64PhyAddr[0], stIspProcessCfg.stIrDmaCfg.u64PhyAddr[1],
                   stIspProcessCfg.stIrDmaCfg.u32Stride[0], stIspProcessCfg.stIrDmaCfg.u32Stride[1],
                   stIspProcessCfg.stIrDmaCfg.u64MetaInfo);

        if (pstInputRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x1, 2273,
                       "chn %d subisp %d isp input buffer:  u64PhyAddr: %llu_%llu_%llu(sys buffer  %llu_%llu_%llu), u32Stride: %u_%u_%u, u64MetaInfo: %llx, startx %d_%d_%d\n",
                       pstInputTask->u32ChnId, u8IspChnId, stIspProcessCfg.stVidInfo.u64PhyAddr[0],
                       stIspProcessCfg.stVidInfo.u64PhyAddr[1], stIspProcessCfg.stVidInfo.u64PhyAddr[2],
                       stInputBuffInfo.phyAddr[0], stInputBuffInfo.phyAddr[1], stInputBuffInfo.phyAddr[2],
                       stIspProcessCfg.stVidInfo.u32Stride[0], stIspProcessCfg.stVidInfo.u32Stride[1],
                       stIspProcessCfg.stVidInfo.u32Stride[2], stIspProcessCfg.stVidInfo.u64MetaInfo,
                       stIspProcessCfg.stVidInfo.u32StartOffsetX[0], stIspProcessCfg.stVidInfo.u32StartOffsetX[1],
                       stIspProcessCfg.stVidInfo.u32StartOffsetX[2]);
        }

        if (pstMHALCMDQ)
        {
            MI_U32 u32idleCmdqBuffNum = pstMHALCMDQ->MHAL_CMDQ_CheckBufAvailable(pstMHALCMDQ, 0);

            if (u32idleCmdqBuffNum <= 0x974)
            {
                DBG_WRN(2293, "idle cmdq buffer num %d \n", u32idleCmdqBuffNum);
                goto EXIT;
            }
        }

        {
            MI_U64 u64IspProcessBegTime, u64IspProcessEndTime;

            MI_ISP_GET_TIME_US(u64IspProcessBegTime);
            if (MHalVpeIspProcess(pstChnRes->pIspCtx[u8IspChnId], pstMHALCMDQ, &stIspProcessCfg) != TRUE)
            {
                DBG_ERR(2301, "chn %d subisp %d MHalVpeIspProcess fail \n", pstInputTask->u32ChnId, u8IspChnId);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
            MI_ISP_GET_TIME_US(u64IspProcessEndTime);

            u64IspProcessCostTime = MI_ISP_TIME_DIFF(u64IspProcessEndTime, u64IspProcessBegTime);
            if (u64IspProcessCostTime > pstChnDebugInfo->u64IspProcessMaxTime)
            {
                pstChnDebugInfo->u64IspProcessMaxTime = u64IspProcessCostTime;
            }
        }
    }

    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME
        && pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
    {
        mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, pstInputTask->u32ChnId, 0, 0, MI_ISP_SIDEBAND_MSG_ENQUEUE(TRUE));
    }

    eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 2312, "flow \n");

EXIT:
    MI_ISP_GET_TIME_US(pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x10, 2319,
               "enque/ispprocess CostTime (%llu, %llu), Prepare->Enque time %llu \n",
               MI_ISP_TIME_DIFF(pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime, pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime),
               u64IspProcessCostTime,
               MI_ISP_TIME_DIFF(pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime, pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime));

    if (eTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 2328, "drop task cnt %llu \n", pstChnDebugInfo->u64DropTaskCnt);
    }
    else if (eTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        CamOsAtomicIncReturn(&pstChnRes->stAtomTask);
    }

    MI_ISP_CHN_UP_READ(pstDevRes->devId, pstInputTask->u32ChnId, 2336);

    return eTaskStatus;
}

static MI_S32 _MI_ISP_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;

    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 2349, "flow \n");

    if (pstDevRes->devId >= 1 || pstInputTask->u32ChnId >= 32)
    {
        DBG_ERR(2353, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, 1,
                pstInputTask->u32ChnId, 32);
        return E_MI_SYS_TASK_DROP;
    }

    MI_ISP_CHN_DOWN_READ(pstDevRes->devId, pstInputTask->u32ChnId, 2357, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    pstChnDebugInfo->stBarierFuncDbg.u64Cnt++;
    MI_ISP_GET_TIME_US(pstChnDebugInfo->stBarierFuncDbg.u64EnterTime);

    if (pstMHALCMDQ == NULL && pstInputTask->pInputTaskDrvPrivData == (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt)
    {
        if (CAM_OS_TIMEOUT == CamOsConditionTimedWait(&pstDevRes->stIspNoCmdqWaitDone,
                                                     pstInputTask->pInputTaskDrvPrivData != (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt,
                                                     2000))
        {
            DBG_ERR(2372, "wait Isp Done timeout\n");
        }
    }

    MI_ISP_GET_TIME_US(pstChnDebugInfo->stBarierFuncDbg.u64DoneTime);

    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 2379, "flow \n");
    MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x10, 2381, "Barrier CostTime %llu, Enque->Barrier time %llu \n",
               MI_ISP_TIME_DIFF(pstChnDebugInfo->stBarierFuncDbg.u64DoneTime, pstChnDebugInfo->stBarierFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime, pstChnDebugInfo->stBarierFuncDbg.u64EnterTime));

    MI_ISP_CHN_UP_READ(pstDevRes->devId, pstInputTask->u32ChnId, 2385);

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_ISP_IMPL_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 2399, "flow \n");

    MI_SYS_BUG_ON(2401, !pstInputTask);
    if (pstDevRes->devId >= 1 || pstInputTask->u32ChnId >= 32)
    {
        DBG_ERR(2404, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, 1,
                pstInputTask->u32ChnId, 32);
        return E_MI_SYS_TASK_DROP;
    }

    MI_ISP_CHN_DOWN_READ(pstDevRes->devId, pstInputTask->u32ChnId, 2408, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    pstChnDebugInfo->stCheckInCnt.u64Cnt++;

    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_ISP_IMPL_ReadFence(pstMHALCMDQ);

        if (_MI_ISP_IMPL_CheckFenceDone(u16ReadFence, pstInputTask->u16TaskFence))
        {
            eStatus = E_MI_SYS_TASK_DONE;
        }
        else
        {
            eStatus = E_MI_SYS_TASK_RUNING;
        }
    }
    else
    {
        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x8, 2431, "u32IsrNum %d, isp isrcnt %d \n",
                   pstInputTask->pInputTaskDrvPrivData, pstDevRes->stIspIsrAttr.u32FrameDoneCnt);

        if ((MI_U32)pstInputTask->pInputTaskDrvPrivData < pstDevRes->stIspIsrAttr.u32FrameDoneCnt)
        {
            eStatus = E_MI_SYS_TASK_DONE;
        }
        else
        {
            eStatus = E_MI_SYS_TASK_RUNING;
        }
    }

    MI_ISP_CHN_UP_READ(pstDevRes->devId, pstInputTask->u32ChnId, 2443);

    if (pstChnDebugInfo->bSendOneFrame == TRUE && eStatus == E_MI_SYS_TASK_DONE)
    {
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
    }

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_ISP_IMPL_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_DONE;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_ISP_IMPL_InputRes_t *pstInputPortRes = NULL;

    MI_SYS_BUG_ON(2466, !pstInputTask);

    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 2469, "flow \n");

    if (pstDevRes->devId >= 1 || pstInputTask->u32ChnId >= 32)
    {
        DBG_ERR(2472, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, 1,
                pstInputTask->u32ChnId, 32);
        return E_MI_SYS_TASK_DROP;
    }

    MI_ISP_CHN_DOWN_READ(pstDevRes->devId, pstInputTask->u32ChnId, 2476, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    pstInputPortRes = &pstChnRes->stInputPortRes[0];

    if (pstInputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE && pstChnDebugInfo->u16DumpTaskFileNum > 0)
    {
        _MI_ISP_IMPL_WriteInTaskFile(pstDevRes->devId, pstInputTask);
    }

    MI_ISP_CHN_UP_READ(pstDevRes->devId, pstInputTask->u32ChnId, 2492);

    return eStatus;
}

static inline MI_U32 _MI_ISP_IMPL_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData)
{
    if (g_bUseHwReset)
    {
        MI_ISP_CHANNEL chnId = 0;
        MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;

        for (chnId = 0; chnId < 32; chnId++)
        {
            MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];

            if (pstChnRes && pstChnRes->bCreate == TRUE)
            {
                MI_U32 i;

                for (i = 0; i < pstChnRes->u32TotalMultiChnNum; i++)
                {
                    if (pstChnRes->pIspCtx[i])
                        MHalVpeIspInputClose(pstChnRes->pIspCtx[i]);
                }
                pstChnRes->stMhalIspInputCfg.u32Width = 0;
                pstChnRes->stMhalIspInputCfg.u32Height = 0;
            }
        }
    }

    return MI_SUCCESS;
}

static void _MI_ISP_IMPL_RewindStaleOutput(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_ISP_PORT portId;

    for (portId = 0; portId < MI_ISP_MAX_OUTPUTPORT_NUM; portId++)
    {
        MI_ISP_IMPL_OutputRes_t *pstPortRes = &pstChnRes->stOutputPortRes[portId];
        MI_ISP_OutPortParam_t *pstParam = &pstPortRes->stOrgOutPutParam;
        MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[portId];
        MI_U32 u32Width, u32Height;

        if (pstBufInfo == NULL || pstBufInfo->stFrameData.ePhylayoutType != NORMAL_FRAME_DATA)
        {
            continue;
        }

        _MI_ISP_IMPL_GetOutputLayout(pstChnRes, portId, &u32Width, &u32Height);
        u32Width *= pstParam->stCropRect.u16Width;
        u32Height *= pstParam->stCropRect.u16Height;

        if (pstPortRes->bEnable != TRUE || pstBufInfo->stFrameData.u16Width != u32Width
            || pstBufInfo->stFrameData.u16Height != u32Height || pstBufInfo->stFrameData.ePixelFormat != pstParam->ePixelFormat)
        {
            DBG_WRN(1642, "chn %d port %d enable %d, config %dx%d pixel %d, buffer %dx%d pixel %d, rewind \n", pstChnRes->chnId, portId,
                    pstPortRes->bEnable, u32Width, u32Height, pstParam->ePixelFormat, pstBufInfo->stFrameData.u16Width,
                    pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.ePixelFormat);
            pstOutputTask->bRewindOutputPortBuf[portId] = TRUE;
        }
    }
}

static mi_sys_TaskStatus_e _MI_ISP_IMPL_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_BOOL bNeedDrop = FALSE;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;

    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 2532, "flow \n");

    MI_SYS_BUG_ON(2534, !pstOutputTask);
    if (pstDevRes->devId >= 1 || pstOutputTask->u32ChnId >= 32)
    {
        DBG_ERR(2537, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, 1,
                pstOutputTask->u32ChnId, 32);
        return E_MI_SYS_TASK_DROP;
    }

    MI_ISP_CHN_DOWN_READ(pstDevRes->devId, pstOutputTask->u32ChnId, 2541, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u32ChnId];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    pstChnDebugInfo->stCheckOutCnt.u64Cnt++;

    bNeedDrop = _MI_ISP_IMPL_NeedDropTask(pstMHALCMDQ, pstOutputTask, pstDevRes);

    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_ISP_IMPL_ReadFence(pstMHALCMDQ);

        if (_MI_ISP_IMPL_CheckFenceDone(u16ReadFence, pstOutputTask->u16TaskFence))
        {
            if (bNeedDrop == TRUE)
            {
                DBG_KMSG(2557, "isp irq status %d, chnId:%d, FrameCnt(Cur/End)(%llu, %u) drop framefence %d \n",
                         pstDevRes->stIspIsrAttr.eIspIrqStatus, pstOutputTask->u32ChnId,
                         pstChnDebugInfo->u64ChnFrameCnt, pstChnRes->u32DropFrameCnt, pstOutputTask->u16TaskFence);
                eStatus = E_MI_SYS_TASK_DROP;
            }
            else
            {
                eStatus = E_MI_SYS_TASK_DONE;
            }
        }
        else
        {
            eStatus = E_MI_SYS_TASK_RUNING;
        }

        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x8, 2574, "readfence %d, taskfence %d, isp irqcnt %d \n",
                   u16ReadFence, pstOutputTask->u16TaskFence, pstDevRes->stIspIsrAttr.u32FrameDoneCnt);
    }
    else
    {
        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x8, 2579, "u32IsrNum %d, isp isrcnt %d \n",
                   pstOutputTask->pOutputTaskDrvPrivData, pstDevRes->stIspIsrAttr.u32FrameDoneCnt);

        if ((MI_U32)pstOutputTask->pOutputTaskDrvPrivData < pstDevRes->stIspIsrAttr.u32FrameDoneCnt)
        {
            eStatus = E_MI_SYS_TASK_DONE;
        }

        if (bNeedDrop == TRUE)
        {
            DBG_KMSG(2592, "isp irq status %d, chnId:%d, FrameCnt(Cur/End)(%llu, %u) drop framefence %d \n",
                     pstDevRes->stIspIsrAttr.eIspIrqStatus, pstOutputTask->u32ChnId,
                     pstChnDebugInfo->u64ChnFrameCnt, pstChnRes->u32DropFrameCnt, pstOutputTask->u16TaskFence);
            eStatus = E_MI_SYS_TASK_DROP;
        }
    }

    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        if (pstChnDebugInfo->u16DumpTaskFileNum)
        {
            _MI_ISP_IMPL_WriteOutTaskFile(pstDevRes->devId, pstOutputTask);
        }

        if (pstChnRes->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR
            && pstChnRes->u16ZoomChangeSnrTaskFence <= pstOutputTask->u16TaskFence)
        {
            MI_U8 u8ZoomSensorId = pstChnRes->pVirZoomTable[pstChnRes->u32NextZoomIndex].u8ZoomSensorId;
            MHal_SNR_PAD_ID_e eSensorBindId;
            MI_U32 u32BindVifDev;

            eSensorBindId = (pstChnRes->stIspChnAttr.u32SensorBindId & E_MI_ISP_SENSOR0) ? E_MHAL_SNR_PAD_ID_1
                            : (pstChnRes->stIspChnAttr.u32SensorBindId & E_MI_ISP_SENSOR1) ? E_MHAL_SNR_PAD_ID_2
                            : (pstChnRes->stIspChnAttr.u32SensorBindId & E_MI_ISP_SENSOR2) ? E_MHAL_SNR_PAD_ID_3
                                                                                          : E_MHAL_SNR_PAD_ID_MAX;

            if (pstChnRes->stInputPortRes[0].stBindModeInfo.eModId != E_MI_MODULE_ID_VIF)
            {
                DBG_ERR(2626, "zoom switch sensor, input bind moduleid %d, not vif, cannot do switch sensor id \n");
            }
            else
            {
                u32BindVifDev = pstChnRes->stInputPortRes[0].stBindModeInfo.u32DevId;
                MHal_VIF_InputMask(u32BindVifDev, TRUE);
                MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x40, 2633, "sensor bind %d u8SensorId %d, sensormask %d\n",
                           eSensorBindId, u8ZoomSensorId, pstChnRes->stIspChnAttr.u32SensorBindId);
                MHal_SNR_SwitchSensor(eSensorBindId, u8ZoomSensorId);
                MHal_VIF_InputMask(u32BindVifDev, FALSE);
            }

            pstChnRes->eZoomStatus = E_MI_ISP_ZOOM_STATUS_START;
            pstChnRes->bStart = TRUE;
        }

        _MI_ISP_IMPL_RewindStaleOutput(pstChnRes, pstOutputTask);
    }
    else if (eStatus == E_MI_SYS_TASK_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x2, 2654, "Drop task cnt %llu \n", pstChnDebugInfo->u64DropTaskCnt);
    }

    if (eStatus != E_MI_SYS_TASK_RUNING)
    {
        pstChnDebugInfo->u64ChnFrameCnt++;
    }

    MI_ISP_CHN_UP_READ(pstDevRes->devId, pstOutputTask->u32ChnId, 2662);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_ISP_IMPL_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DONE;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_ISP_IMPL_PortDebugInfo_t *pstPortDebugInfo = NULL;
    MI_ISP_PORT u32PortId = 0;

    MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x2, 2677, "flow \n");

    MI_SYS_BUG_ON(2680, !pstOutputTask);
    if (pstDevRes->devId >= 1 || pstOutputTask->u32ChnId >= 32)
    {
        DBG_ERR(2683, "devid %d Max devid %d,chnid %d Max chnid %d, no support \n", pstDevRes->devId, 1,
                pstOutputTask->u32ChnId, 32);
        return E_MI_SYS_TASK_DROP;
    }

    MI_ISP_CHN_DOWN_READ(pstDevRes->devId, pstOutputTask->u32ChnId, 2687, E_MI_SYS_TASK_DROP);

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u32ChnId];
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    if (CamOsAtomicRead(&pstChnRes->stAtomTask) == 0)
    {
        DBG_ERR(2694, "%s atom==0, no enque, drop task\n", __FUNCTION__);
        eTaskStatus = E_MI_SYS_TASK_DROP;
    }
    else
    {
        pstChnDebugInfo->stDequeFuncDbg.u64Cnt++;
        MI_ISP_GET_TIME_US(pstChnDebugInfo->stDequeFuncDbg.u64EnterTime);

        _MI_ISP_IMPL_DebugGetBufCnt(pstDevRes->devId, pstOutputTask);

        CamOsAtomicDecReturn(&pstChnRes->stAtomTask);
        if (CamOsAtomicRead(&pstChnRes->stAtomTask) == 0)
        {
            pstChnDebugInfo->u32Atom0Cnt++;
        }

        for (u32PortId = 0; u32PortId < 3; u32PortId++)
        {
            pstPortDebugInfo = &pstChnRes->stOutputPortRes[u32PortId].stPortDebugInfo;
            if (pstOutputTask->pastOutputPortBufInfo[u32PortId] != NULL
                && pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts == (MI_U64)-1)
            {
                MI_U64 u64PtsInterval;

                pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts = pstDevRes->stIspIsrAttr.u64FrameDoneTime;
                u64PtsInterval = pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts - pstPortDebugInfo->u64LastPts;
                if ((pstPortDebugInfo->u64PtsIntervalMaxUs && u64PtsInterval > pstPortDebugInfo->u64PtsIntervalMaxUs)
                    || u64PtsInterval < pstPortDebugInfo->u64PtsIntervalMinUs)
                {
                    DBG_WRN(2724, "Dev %d chn%d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n",
                            pstDevRes->devId, pstOutputTask->u32ChnId, u32PortId, pstPortDebugInfo->u64PtsIntervalMaxUs,
                            pstPortDebugInfo->u64PtsIntervalMinUs, u64PtsInterval);
                }
                pstPortDebugInfo->u64LastPts = pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts;
            }
        }

        eTaskStatus = E_MI_SYS_TASK_DONE;
    }

    MI_ISP_GET_TIME_US(pstChnDebugInfo->stDequeFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstChnDebugInfo->u32Dbglev, 0x10, 2736, "deque output CostTime %llu, Barrier->Deque time %llu \n",
               MI_ISP_TIME_DIFF(pstChnDebugInfo->stDequeFuncDbg.u64DoneTime, pstChnDebugInfo->stDequeFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstChnDebugInfo->stBarierFuncDbg.u64DoneTime, pstChnDebugInfo->stDequeFuncDbg.u64EnterTime));

    MI_ISP_CHN_UP_READ(pstDevRes->devId, pstOutputTask->u32ChnId, 2740);

    return eTaskStatus;
}

static inline MI_BOOL _MI_ISP_IMPL_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_BOOL bRejectCmdq = TRUE;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;

    if (pstDevRes->stDevDbgAttr.bUseCmdq == TRUE)
    {
        bRejectCmdq = FALSE;
        *pu32CmdqSize = g_ispMaxChn * 0x154C0 + 0x16400;
    }

    return bRejectCmdq;
}

static inline MI_S32 _MI_ISP_IMPL_FreeIrq(MI_U32 u32IrqNum, void *pUserData)
{
    CamOsIrqFree(u32IrqNum, pUserData);
    return MI_SUCCESS;
}

static void _MI_ISP_IMPL_Isr(MI_U32 irq, void *data)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)data;
    MHalVpeIspIrqStatus_e eIrqStatus;
    MI_U8 u8NodeId = 0;

    eIrqStatus = MHalVpeIspCheckIrq(pstDevRes->devId, pstDevRes->stIspIsrAttr.u32IrqEnMode);
    if (eIrqStatus == E_MHAL_ISP_IRQ_NONE)
    {
        return;
    }

    MHalVpeIspClearIrq(pstDevRes->devId, pstDevRes->stIspIsrAttr.u32IrqEnMode);

    if (eIrqStatus & E_MHAL_ISP_IRQ_VSYNC)
    {
        pstDevRes->stIspIsrAttr.u32VsyncCnt++;
        _MI_ISP_IMPL_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackListHead[0]);
    }

    if (eIrqStatus & E_MHAL_ISP_IRQ_FRAMEDROP)
    {
        if (pstDevRes->pstCmdQInf)
        {
            for (u8NodeId = 0; u8NodeId < 8; u8NodeId++)
            {
                if (pstDevRes->stIspDropFence[u8NodeId].bStatus == FALSE)
                {
                    MI_U16 u16DropFence = _MI_ISP_IMPL_ReadFence(pstDevRes->pstCmdQInf);

                    pstDevRes->stIspDropFence[u8NodeId].u16DropFence = u16DropFence;
                    pstDevRes->stIspDropFence[u8NodeId].bStatus = TRUE;
                    break;
                }
            }

            if (u8NodeId == 8)
            {
                DBG_ERR(2808, "ISP drop list Full \n");
            }
        }

        pstDevRes->stIspIsrAttr.u32FrameDropCnt++;
    }

    if (eIrqStatus & (E_MHAL_ISP_IRQ_FRAMEDONE | E_MHAL_ISP_IRQ_FRAMEDROP))
    {
        pstDevRes->stIspIsrAttr.u32FrameDoneCnt++;
        pstDevRes->stIspIsrAttr.eIspIrqStatus = eIrqStatus;
        MI_ISP_GET_TIME_US(pstDevRes->stIspIsrAttr.u64FrameDoneTime);
        _MI_ISP_IMPL_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackListHead[1]);

        MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x4, 2823, "isr dma done cnt %d,status %d, time %llu \n",
                   pstDevRes->stIspIsrAttr.u32FrameDoneCnt, eIrqStatus, pstDevRes->stIspIsrAttr.u64FrameDoneTime);

        mi_sys_GetCurPts(&pstDevRes->stIspIsrAttr.u64FrameDoneTime);

        if (pstDevRes->pstCmdQInf == NULL)
        {
            CamOsConditionWakeUpAll(&pstDevRes->stIspNoCmdqWaitDone);
        }

        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
    }
}

static inline MI_S32 _MI_ISP_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(2846, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VIF && pstChnPeerOutputPort->u32PortId == 0)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(2866, pstPortBindCaps == NULL);

    if (pstChnCurOutputPort->u32PortId == 0)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(2886, "input(%d-%d-%d-%d), output(%d-%d-%d-%d), bindtype %d\n", pstChnCurInputPort->eModId,
             pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId,
             pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId,
             pstChnPeerOutputPort->u32PortId, pstBindSetting->u32BindMode);

    if (pstChnCurInputPort->u32DevId < 1 && g_stIspModRes.stDevRes[pstChnCurInputPort->u32DevId].bCreate == TRUE
        && pstChnCurInputPort->u32ChnId < 32
        && g_stIspModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId]
        && g_stIspModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId]->bCreate == TRUE
        && pstChnCurInputPort->u32PortId < 1)
    {
        MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[pstChnCurInputPort->u32DevId];
        MI_ISP_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u32ChnId];

        if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF || pstDevRes->bInputHaveRealtimeBind == TRUE)
            {
                DBG_ERR(2901, "VPE chn %d, only Support realtime bind from vif, bInputHaveRealtimeBind %d \n",
                        pstChnCurInputPort->u32ChnId, pstDevRes->bInputHaveRealtimeBind);
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }
            pstDevRes->u8InitAtomValue = 2;
            pstDevRes->bInputHaveRealtimeBind = TRUE;
        }

        pstChnRes->stInputPortRes[0].stBindModeInfo = *pstChnPeerOutputPort;
        pstChnRes->stInputPortRes[0].stBindSetting = *pstBindSetting;
    }
    else
    {
        DBG_ERR(2916, "isp dev%d chn %d, port %d not support \n", pstChnCurInputPort->u32DevId,
                pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    DBG_KMSG(2928, "input(%d-%d-%d-%d), output(%d-%d-%d-%d)\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u32DevId,
             pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId, pstChnPeerOutputPort->eModId,
             pstChnPeerOutputPort->u32DevId, pstChnPeerOutputPort->u32ChnId, pstChnPeerOutputPort->u32PortId);

    if (pstChnCurInputPort->u32DevId < 1 && g_stIspModRes.stDevRes[pstChnCurInputPort->u32DevId].bCreate == TRUE
        && pstChnCurInputPort->u32ChnId < 32
        && g_stIspModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId]
        && g_stIspModRes.stDevRes[pstChnCurInputPort->u32DevId].pstChnRes[pstChnCurInputPort->u32ChnId]->bCreate == TRUE
        && pstChnCurInputPort->u32PortId < 1)
    {
        MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[pstChnCurInputPort->u32DevId];
        MI_ISP_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u32ChnId];

        pstDevRes->u8InitAtomValue = 4;
        pstDevRes->bInputHaveRealtimeBind = FALSE;
        memset(&pstChnRes->stInputPortRes[0].stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
        memset(&pstChnRes->stInputPortRes[0].stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
    }
    else
    {
        DBG_WRN(2947, "isp dev%d chn %d, port %d not support or created\n", pstChnCurInputPort->u32DevId,
                pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(2958, "input(%d-%d-%d-%d), output(%d-%d-%d-%d), bindtype %d\n", pstChnPeerInputPort->eModId,
             pstChnPeerInputPort->u32DevId, pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PortId,
             pstChnCurOutputPort->eModId, pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
             pstChnCurOutputPort->u32PortId, pstBindSetting->u32BindMode);

    if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (pstChnCurOutputPort->u32PortId != 0 || pstChnPeerInputPort->eModId != E_MI_MODULE_ID_SCL)
        {
            DBG_ERR(2970, "only output port0 support realtime bind MI_SCL \n");
        }
    }
    else if (pstBindSetting->u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        DBG_ERR(2975, "bindmode %d, no support \n", pstBindSetting->u32BindMode);
    }

    if (pstChnCurOutputPort->u32DevId < 1 && g_stIspModRes.stDevRes[pstChnCurOutputPort->u32DevId].bCreate == TRUE
        && pstChnCurOutputPort->u32ChnId < 32
        && g_stIspModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId]
        && g_stIspModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId]->bCreate == TRUE
        && pstChnCurOutputPort->u32PortId < 3)
    {
        MI_ISP_IMPL_OutputRes_t *pstOutputPortRes =
            &g_stIspModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId]
                 ->stOutputPortRes[pstChnCurOutputPort->u32PortId];

        pstOutputPortRes->stBindModeInfo = *pstChnPeerInputPort;
        pstOutputPortRes->stBindSetting = *pstBindSetting;
    }
    else
    {
        DBG_ERR(2989, "isp dev%d chn %d, port %d not support or created\n", pstChnCurOutputPort->u32DevId,
                pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    DBG_KMSG(2999, "input(%d-%d-%d-%d), output(%d-%d-%d-%d)\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId,
             pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PortId, pstChnCurOutputPort->eModId,
             pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId);

    if (pstChnCurOutputPort->u32DevId < 1 && g_stIspModRes.stDevRes[pstChnCurOutputPort->u32DevId].bCreate == TRUE
        && pstChnCurOutputPort->u32ChnId < 32
        && g_stIspModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId]
        && g_stIspModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId]->bCreate == TRUE
        && pstChnCurOutputPort->u32PortId < 3)
    {
        MI_ISP_IMPL_OutputRes_t *pstOutputPortRes =
            &g_stIspModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId]
                 ->stOutputPortRes[pstChnCurOutputPort->u32PortId];

        memset(&pstOutputPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
        memset(&pstOutputPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
    }
    else
    {
        DBG_WRN(3016, "isp dev%d chn %d, port %d not support or created\n", pstChnCurOutputPort->u32DevId,
                pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId);
    }

    return MI_SUCCESS;
}
static MI_U32 _MI_ISP_IMPL_OnGetPassInputPortNum(void)
{
    return 1;
}

static MI_U32 _MI_ISP_IMPL_GetPassOutputPortNum(void)
{
    return 3;
}

static MI_S32 _MI_ISP_IMPL_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId, void *pUsrData)
{
    if (u32PassId == NULL)
    {
        DBG_ERR(3040, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (u8PortId == NULL)
    {
        DBG_ERR(3041, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstChnPort == NULL)
    {
        DBG_ERR(3042, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    *u32PassId = 0;
    *u8PortId = 0;

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId, void *pUsrData)
{
    if (u32PassId == NULL)
    {
        DBG_ERR(3057, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (u8PortId == NULL)
    {
        DBG_ERR(3058, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstChnPort == NULL)
    {
        DBG_ERR(3059, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    *u32PassId = 0;
    *u8PortId = pstChnPort->u32PortId;

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;
    MI_ISP_IMPL_DevRes_t *pstDev = NULL;
    MI_ISP_DEV devId = 0;

    MI_SYS_BUG_ON(3074, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP module info --------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%9s\n", "InitCnt", "chip", "version");
    handle.OnPrintOut(handle, "%9d", pstModuRes->u32InitCnt);
    handle.OnPrintOut(handle, "%6d", pstModuRes->eCurrChipIdx);
    handle.OnPrintOut(handle, "%9d", pstModuRes->u32ChipRevision);
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP module info --------------------------------\n");

    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP Dev info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%11s%9s%11s%4s%6s%5s%10s%14s%9s\n", "devId", "CreChnNum", "Devmask", "cmdq", "En", "Mode", "num",
                      "VsyncCnt", "FrameDoneCnt", "DropCnt");
    pstDev = &pstModuRes->stDevRes[devId];
    if (pstDev->bCreate == TRUE)
    {
        handle.OnPrintOut(handle, "%7d", u32DevId);
        handle.OnPrintOut(handle, "%11d", pstDev->u8CreateChnlNum);
        handle.OnPrintOut(handle, "%9d", pstDev->stIspDevAttr.u32DevStitchMask);
        handle.OnPrintOut(handle, "%11p", pstDev->pstCmdQInf);
        handle.OnPrintOut(handle, "%4d", pstDev->stIspIsrAttr.bEnIrq);
        handle.OnPrintOut(handle, "%6d", pstDev->stIspIsrAttr.u32IrqEnMode);
        handle.OnPrintOut(handle, "%5d", pstDev->stIspIsrAttr.u32IrqNum);
        handle.OnPrintOut(handle, "%10d", pstDev->stIspIsrAttr.u32VsyncCnt);
        handle.OnPrintOut(handle, "%14d", pstDev->stIspIsrAttr.u32FrameDoneCnt);
        handle.OnPrintOut(handle, "%9d\n", pstDev->stIspIsrAttr.u32FrameDropCnt);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP dev %d info --------------------------------\n", u32DevId);

    return s32Ret;
}

static MI_S32 _MI_ISP_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_ISP_DEV devId;
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_S8 s8Pixel[128];

    memset(s8Pixel, 0, sizeof(s8Pixel));
    MI_SYS_BUG_ON(3126, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%7s%7s%8s%8s%21s%11s%10s%8s%6s%7s\n", "devId", "chnId", "start", "SnrId", "sync3A", "chnNum", "Crop",
                      "InSize", "pixel", "Stride", "Atom", "Atom0");
    for (devId = 0; devId < 1; devId++)
    {
        pstDevRes = &g_stIspModRes.stDevRes[devId];
        if (pstDevRes->bCreate != TRUE)
        {
            continue;
        }

        for (chnId = 0; chnId < 32; chnId++)
        {
            pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
            if (pstChnInfo != NULL && pstChnInfo->bCreate == TRUE)
            {
                handle.OnPrintOut(handle, "%7d", devId);
                handle.OnPrintOut(handle, "%7d", chnId);
                handle.OnPrintOut(handle, "%7d", pstChnInfo->bStart);
                handle.OnPrintOut(handle, "%7d", pstChnInfo->stIspChnAttr.u32SensorBindId);
                handle.OnPrintOut(handle, "%8d", pstChnInfo->stIspChnAttr.u32Sync3AType);
                handle.OnPrintOut(handle, "%8d", pstChnInfo->u32TotalMultiChnNum);
                handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstChnInfo->stInputPortRes[0].stInputRect.u16X,
                                  pstChnInfo->stInputPortRes[0].stInputRect.u16Y, pstChnInfo->stInputPortRes[0].stInputRect.u16Width,
                                  pstChnInfo->stInputPortRes[0].stInputRect.u16Height);
                handle.OnPrintOut(handle, "(%4d,%4d)", pstChnInfo->stMhalIspInputCfg.u32Width, pstChnInfo->stMhalIspInputCfg.u32Height);
                _MI_ISP_IMPL_TransPixelToString(pstChnInfo->stInputPortRes[0].eInputPixel, (char *)s8Pixel);
                handle.OnPrintOut(handle, "%10s", s8Pixel);
                handle.OnPrintOut(handle, "%8d", pstChnInfo->stInputPortRes[0].u32InputBuffStride);
                handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstChnInfo->stAtomTask));
                handle.OnPrintOut(handle, "%7d\n", pstChnInfo->stChnDbgInfo.u32Atom0Cnt);
            }
        }
    }

    handle.OnPrintOut(handle, "\r\n%7s%7s%5s%12s%11s%9s\n", "devId", "chnId", "Rot", "bMirr/flip", "3DNRLevel", "HdrMode");
    for (devId = 0; devId < 1; devId++)
    {
        pstDevRes = &g_stIspModRes.stDevRes[devId];
        if (pstDevRes->bCreate != TRUE)
        {
            continue;
        }

        for (chnId = 0; chnId < 32; chnId++)
        {
            pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
            if (pstChnInfo != NULL && pstChnInfo->bCreate == TRUE)
            {
                handle.OnPrintOut(handle, "%7d", devId);
                handle.OnPrintOut(handle, "%7d", chnId);
                handle.OnPrintOut(handle, "%5d", pstChnInfo->stIspChnParam.eRot);
                handle.OnPrintOut(handle, "(%4d,%5d)", pstChnInfo->stIspChnParam.bMirror, pstChnInfo->stIspChnParam.bFlip);
                handle.OnPrintOut(handle, "%11d", pstChnInfo->stIspChnParam.e3DNRLevel);
                handle.OnPrintOut(handle, "%9d\n", pstChnInfo->stIspChnParam.eHDRType);
            }
        }
    }

    handle.OnPrintOut(handle, "\r\n %7s%7s%8s%8s%8s%9s%10s%8s%9s%11s\n", "devId", "chnId", "PreCnt", "EnqCnt", "BarCnt", "checkin",
                      "checkout", "DeqCnt", "DropCnt", "EnqOTNull");
    for (devId = 0; devId < 1; devId++)
    {
        pstDevRes = &g_stIspModRes.stDevRes[devId];
        if (pstDevRes->bCreate != TRUE)
        {
            continue;
        }

        for (chnId = 0; chnId < 32; chnId++)
        {
            pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
            if (pstChnInfo != NULL && pstChnInfo->bCreate == TRUE)
            {
                pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;
                handle.OnPrintOut(handle, "%7d", devId);
                handle.OnPrintOut(handle, "%7d", chnId);
                handle.OnPrintOut(handle, "%8llu", pstChnDbgInfo->stPrePareFuncDbg.u64Cnt);
                handle.OnPrintOut(handle, "%8llu", pstChnDbgInfo->stEnqueFuncDbg.u64Cnt);
                handle.OnPrintOut(handle, "%8llu", pstChnDbgInfo->stBarierFuncDbg.u64Cnt);
                handle.OnPrintOut(handle, "%9llu", pstChnDbgInfo->stCheckInCnt.u64Cnt);
                handle.OnPrintOut(handle, "%10llu", pstChnDbgInfo->stCheckOutCnt.u64Cnt);
                handle.OnPrintOut(handle, "%8llu", pstChnDbgInfo->stDequeFuncDbg.u64Cnt);
                handle.OnPrintOut(handle, "%9llu", pstChnDbgInfo->u64DropTaskCnt);
                handle.OnPrintOut(handle, "%11d\n", pstChnDbgInfo->u32EnqueOutTaskNullCnt);
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP CHN info -------------------------------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_ISP_DEV devId;
    MI_ISP_CHANNEL chnId;
    MI_ISP_PORT portId;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_OutputRes_t *pstPortInfo = NULL;
    MI_ISP_IMPL_PortDebugInfo_t *pstPortDbgInfo = NULL;
    MI_S8 s8Pixel[128];
    char *pszBindType;

    memset(s8Pixel, 0, sizeof(s8Pixel));
    MI_SYS_BUG_ON(3247, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%8s%10s%8s%10s%21s%8s%8s%9s%11s%5s\n", "devId", "chnId", "portId", "bindtype", "Enable", "Pixel",
                      "PortCrop", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps");
    for (devId = 0; devId < 1; devId++)
    {
        pstDevRes = &g_stIspModRes.stDevRes[devId];
        if (pstDevRes->bCreate != TRUE)
        {
            continue;
        }

        for (chnId = 0; chnId < 32; chnId++)
        {
            if (g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId] == NULL
                || g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId]->bCreate != TRUE)
            {
                continue;
            }

            for (portId = 0; portId < 3; portId++)
            {
                pstChnInfo = pstDevRes->pstChnRes[chnId];
                pstPortInfo = &pstChnInfo->stOutputPortRes[portId];
                pstPortDbgInfo = &pstPortInfo->stPortDebugInfo;

                handle.OnPrintOut(handle, "%7d", devId);
                handle.OnPrintOut(handle, "%7d", chnId);
                handle.OnPrintOut(handle, "%8d", portId);
                if (pstPortInfo->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                {
                    pszBindType = "Real";
                }
                else if (pstPortInfo->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING)
                {
                    pszBindType = "Ring";
                }
                else if (pstPortInfo->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
                {
                    pszBindType = "Frame";
                }
                else if (pstPortInfo->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
                {
                    pszBindType = "HWASYNC";
                }
                else
                {
                    pszBindType = "ERROR";
                }
                handle.OnPrintOut(handle, "%10s", pszBindType);
                handle.OnPrintOut(handle, "%8d", pstPortInfo->bEnable);
                _MI_ISP_IMPL_TransPixelToString(pstPortInfo->stOutPutParam.ePixelFormat, (char *)s8Pixel);
                handle.OnPrintOut(handle, "%10s", s8Pixel);
                handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstPortInfo->stOutPutParam.stCropRect.u16X, pstPortInfo->stOutPutParam.stCropRect.u16Y,
                                  pstPortInfo->stOutPutParam.stCropRect.u16Width, pstPortInfo->stOutPutParam.stCropRect.u16Height);
                handle.OnPrintOut(handle, "%8d", pstPortInfo->u32OutputBuffStride);
                handle.OnPrintOut(handle, "%8llu", pstPortDbgInfo->u64GetOutputBufferCnt);
                handle.OnPrintOut(handle, "%9llu", pstPortDbgInfo->u64GetOutputBuffFailCnt);
                handle.OnPrintOut(handle, "%11llu", pstPortDbgInfo->u64FinishOutputBufferCnt);
                handle.OnPrintOut(handle, "%6d.%02d\n", pstPortDbgInfo->u8PortFps, pstPortDbgInfo->u8FloatFps);
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP OUTPUT PORT info -------------------------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_BUG_ON(3299, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n debugmutex       [/];\n");
    handle.OnPrintOut(handle, "\r\n stopchnl         [chnid, ON/OFF];\n");
    handle.OnPrintOut(handle, "\r\n dumptaskfile     [chnid, Cnt, /path/, bOnlyDumpResChange, bdumpport];\n");
    handle.OnPrintOut(handle, "\r\n setatom          [AtomValue];\n");
    handle.OnPrintOut(handle, "\r\n clearbuf         [chnid, portid bClearInput, bclearoutput, bcleardonebuff];\n");
    handle.OnPrintOut(handle, "\r\n debuglv          [level](1:isp api,2:flow,4:check irq done) \n");
    handle.OnPrintOut(handle, "                      [chnid][level] (1:check buffer,2:check loop,4:check frame pts,8:check fence done,16:check func time,32:check sidebandmsg)\n");
    handle.OnPrintOut(handle, "\r\n enableport       [chnid, portid, bEn];\n");
    handle.OnPrintOut(handle, "\r\n skipframe        [chnid, skipnum];\n");
    handle.OnPrintOut(handle, "\r\n protectport      [chnid portid clientid ben];\n");
    handle.OnPrintOut(handle, "                      clientid:isp:0x23, LDC:0x0e, scl(0,1,2):0x19, 0x1c, 0x1d\n");
    handle.OnPrintOut(handle, "\r\n clearbindq       [chnid bclear];\n");
    handle.OnPrintOut(handle, "\r\n fpsth            [chnid portid fpsint fpsfloat];\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DebugMutexInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(3328, handle.OnPrintOut == NULL);

    for (chnId = 0; chnId < 32; chnId++)
    {
        pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        if (pstChnInfo != NULL && pstChnInfo->bCreate == TRUE)
        {
            handle.OnPrintOut(handle, "chnid %d write predown  function %s, line %d, time %llu\n", chnId, pstChnInfo->stChnMutexInfo[0].s8DownFunction,
                              pstChnInfo->stChnMutexInfo[0].u32DownLine, pstChnInfo->stChnMutexInfo[0].u64DownTime);
            handle.OnPrintOut(handle, "chnid %d write preup    function %s, line %d, time %llu\n", chnId, pstChnInfo->stChnMutexInfo[0].s8UpFunction,
                              pstChnInfo->stChnMutexInfo[0].u32UpLine, pstChnInfo->stChnMutexInfo[0].u64UpTime);
            handle.OnPrintOut(handle, "chnid %d write crudown  function %s, line %d, time %llu\n", chnId, pstChnInfo->stChnMutexInfo[1].s8DownFunction,
                              pstChnInfo->stChnMutexInfo[1].u32DownLine, pstChnInfo->stChnMutexInfo[1].u64DownTime);
            handle.OnPrintOut(handle, "chnid %d write cruup    function %s, line %d, time %llu\n", chnId, pstChnInfo->stChnMutexInfo[1].s8UpFunction,
                              pstChnInfo->stChnMutexInfo[1].u32UpLine, pstChnInfo->stChnMutexInfo[1].u64UpTime);
            handle.OnPrintOut(handle, "chnid %d read predown  function %s, line %d, time %llu\n", chnId, pstChnInfo->stChnMutexInfo[2].s8DownFunction,
                              pstChnInfo->stChnMutexInfo[0].u32DownLine, pstChnInfo->stChnMutexInfo[2].u64DownTime);
            handle.OnPrintOut(handle, "chnid %d read preup    function %s, line %d, time %llu\n", chnId, pstChnInfo->stChnMutexInfo[2].s8UpFunction,
                              pstChnInfo->stChnMutexInfo[0].u32UpLine, pstChnInfo->stChnMutexInfo[2].u64UpTime);
            handle.OnPrintOut(handle, "chnid %d read crudown  function %s, line %d, time %llu\n", chnId, pstChnInfo->stChnMutexInfo[3].s8DownFunction,
                              pstChnInfo->stChnMutexInfo[1].u32DownLine, pstChnInfo->stChnMutexInfo[3].u64DownTime);
            handle.OnPrintOut(handle, "chnid %d read cruup    function %s, line %d, time %llu\n", chnId, pstChnInfo->stChnMutexInfo[3].s8UpFunction,
                              pstChnInfo->stChnMutexInfo[1].u32UpLine, pstChnInfo->stChnMutexInfo[3].u64UpTime);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DebugStopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(3376, handle.OnPrintOut == NULL);

    if (argc > 2)
    {
        chnId = (MI_U8)CamOsStrtoul((const char *)argv[1], NULL, 10);
        if (chnId < 32 && g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId] != NULL
            && g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId]->bCreate == TRUE)
        {
            if (strcmp((const char *)argv[2], "ON") == 0)
            {
                MI_ISP_IMPL_StopChannel(pstDevRes->devId, chnId);
            }
            else if (strcmp((const char *)argv[2], "OFF") == 0)
            {
                MI_ISP_IMPL_StartChannel(pstDevRes->devId, chnId);
            }
            handle.OnPrintOut(handle, "Chn %d set stop %s \r\n", chnId, argv[2]);
        }
        else
        {
            handle.OnPrintOut(handle, "chn %d, not created \n", chnId);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE stop chn ON/OFF \n");
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_U16 u16DumpTaskFileNum = 0;

    MI_SYS_BUG_ON(3418, handle.OnPrintOut == NULL);

    if (argc > 3)
    {
        chnId = (MI_U8)CamOsStrtoul((const char *)argv[1], NULL, 10);
        pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        if (chnId >= 32 || pstChnInfo == NULL || pstChnInfo->bCreate != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;
        u16DumpTaskFileNum = (MI_U16)CamOsStrtoul((const char *)argv[2], NULL, 10);
        if (u16DumpTaskFileNum <= 0 || u16DumpTaskFileNum >= 65535)
        {
            handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", u16DumpTaskFileNum);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        pstChnDbgInfo->u16DumpTaskFileNum = u16DumpTaskFileNum;
        if (strlen((const char *)argv[3]) <= 32)
        {
            strcpy((char *)pstChnDbgInfo->s8DumpFilePath, (const char *)argv[3]);
        }
        else
        {
            handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[3], 32);
        }

        if (argc != 4)
        {
            pstChnDbgInfo->bOnlyDumpResChange = ((MI_U16)CamOsStrtoul((const char *)argv[4], NULL, 10) != 0);
            handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", pstChnDbgInfo->bOnlyDumpResChange);
            if (argc != 5)
            {
                pstChnDbgInfo->bDumpPort = (MI_S16)CamOsStrtoul((const char *)argv[5], NULL, 10);
                handle.OnPrintOut(handle, "bDumpPort = %d\n", pstChnDbgInfo->bDumpPort);
            }
        }
        handle.OnPrintOut(handle, "ChanID %d u16DumpTaskFileNum %d filepath %s \r\n", chnId, u16DumpTaskFileNum, pstChnDbgInfo->s8DumpFilePath);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE DumpTaskFile chnid  num filepath.\n");
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 u8InitAtomValue = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(3492, handle.OnPrintOut == NULL);

    if (argc > 1)
    {
        u8InitAtomValue = (MI_U8)CamOsStrtoul((const char *)argv[1], NULL, 10);
        pstDevRes->u8InitAtomValue = u8InitAtomValue;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DebugClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BOOL bClearInpuBuf;
    MI_BOOL bClearOutpuBuf;
    MI_BOOL bClearDoneBuf;
    MI_ISP_CHANNEL chnId;
    MI_ISP_PORT portId;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(3520, handle.OnPrintOut == NULL);

    if (argc > 5)
    {
        chnId = (MI_U8)CamOsStrtoul((const char *)argv[1], NULL, 10);
        portId = (MI_U8)CamOsStrtoul((const char *)argv[2], NULL, 10);
        bClearInpuBuf = (MI_BOOL)CamOsStrtoul((const char *)argv[3], NULL, 10);
        bClearOutpuBuf = (MI_BOOL)CamOsStrtoul((const char *)argv[4], NULL, 10);
        bClearDoneBuf = (MI_BOOL)CamOsStrtoul((const char *)argv[5], NULL, 10);
        pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        if (chnId >= 32 || pstChnInfo == NULL || pstChnInfo->bCreate != TRUE || portId > 2)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;
        pstChnDbgInfo->bClearInputBuffer = bClearInpuBuf;
        pstChnDbgInfo->bClearDoneBuffer = bClearDoneBuf;
        mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, chnId, 0, portId, bClearOutpuBuf);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_U32 logLv;

    MI_SYS_BUG_ON(3562, handle.OnPrintOut == NULL);

    if (argc > 2)
    {
        chnId = CamOsStrtoul((const char *)argv[1], NULL, 10);
        logLv = CamOsStrtoul((const char *)argv[2], NULL, 10);
        pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        if (chnId >= 32 || pstChnInfo == NULL || pstChnInfo->bCreate != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;
        pstChnDbgInfo->u32Dbglev = logLv;
        handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %u \r\n", chnId, logLv);
    }
    else if (argc == 2)
    {
        logLv = CamOsStrtoul((const char *)argv[1], NULL, 10);
        pstDevRes->stDevDbgAttr.u32Dbglev = logLv;
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", logLv);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "isp set loglevel: chn, loglevel \n");
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DebugEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_ISP_PORT portId;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_U16 u16Enable;

    MI_SYS_BUG_ON(3609, handle.OnPrintOut == NULL);

    if (argc > 3)
    {
        chnId = (MI_U8)CamOsStrtoul((const char *)argv[1], NULL, 10);
        portId = (MI_U8)CamOsStrtoul((const char *)argv[2], NULL, 10);
        u16Enable = (MI_U16)CamOsStrtoul((const char *)argv[3], NULL, 10);
        pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        if (chnId >= 32 || pstChnInfo == NULL || pstChnInfo->bCreate != TRUE || portId >= 3)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        if (u16Enable == TRUE)
        {
            MI_ISP_EnableOutputPort(pstDevRes->devId, chnId, portId);
        }
        else
        {
            MI_ISP_DisableOutputPort(pstDevRes->devId, chnId, portId);
        }
        handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", chnId, portId, u16Enable);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set portenable, channel port bEnable\n");
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DebugSendOneFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_BOOL bSendOneFrame;

    MI_SYS_BUG_ON(3656, handle.OnPrintOut == NULL);

    if (argc > 2)
    {
        chnId = (MI_U8)CamOsStrtoul((const char *)argv[1], NULL, 10);
        bSendOneFrame = (MI_BOOL)CamOsStrtoul((const char *)argv[2], NULL, 10);
        pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        if (chnId >= 32 || pstChnInfo == NULL || pstChnInfo->bCreate != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        pstChnInfo->stChnDbgInfo.bSendOneFrame = bSendOneFrame;
        handle.OnPrintOut(handle, "ChanID %d, bSendOneFrame %d \r\n", chnId, bSendOneFrame);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set send oneframe, channel bsend\n");
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DebugSkipFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_U32 u32SkipFrameNum;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(3695, handle.OnPrintOut == NULL);

    if (argc > 2)
    {
        chnId = (MI_U8)CamOsStrtoul((const char *)argv[1], NULL, 10);
        u32SkipFrameNum = (MI_U8)CamOsStrtoul((const char *)argv[2], NULL, 10);
        if (chnId >= 32 || g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId] == NULL
            || g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId]->bCreate != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        MI_ISP_IMPL_SkipFrame(pstDevRes->devId, chnId, u32SkipFrameNum);
        handle.OnPrintOut(handle, "ChanID %d skip Frame %d \r\n", chnId, u32SkipFrameNum);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "Isp set skipframe, channel skipcnt\n");
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DebugSetProtectPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevInfo = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_CHANNEL chnId;
    MI_U8 u8PortId;
    MI_BOOL bProtect;

    MI_SYS_BUG_ON(3729, handle.OnPrintOut == NULL);

    if (argc > 4)
    {
        chnId = (MI_U8)CamOsStrtoul((const char *)argv[1], NULL, 10);
        u8PortId = (MI_U8)CamOsStrtoul((const char *)argv[2], NULL, 10);
        bProtect = (MI_BOOL)CamOsStrtoul((const char *)argv[4], NULL, 10);
        pstChnInfo = g_stIspModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
        if (chnId >= 32 || pstChnInfo == NULL || pstChnInfo->bCreate != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        strcpy(pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo.sIPClientId, (const char *)argv[3]);
        pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo.bProcSetProtect = bProtect;
        handle.OnPrintOut(handle, "ProtectPort channel %d, port %d, client %s, ben %d  \r\n", chnId, u8PortId, argv[3], bProtect);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "ISP set ProtectPort, channel port clientid bEnable\n");
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_ProcClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_BOOL bClearBindQ;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(3770, handle.OnPrintOut == NULL);

    if (argc > 2)
    {
        chnId = CamOsStrtoul((const char *)argv[1], NULL, 10);
        bClearBindQ = (MI_BOOL)CamOsStrtoul((const char *)argv[2], NULL, 10);
        pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        if (chnId >= 32 || pstChnInfo == NULL || pstChnInfo->bCreate != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        pstChnInfo->stChnDbgInfo.bClearBindQ = bClearBindQ;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_PORT u8PortId;
    MI_U8 u8FpsTh;
    MI_U16 u16FpsFloatTh;

    MI_SYS_BUG_ON(3804, handle.OnPrintOut == NULL);

    if (argc > 4)
    {
        chnId = CamOsStrtoul((const char *)argv[1], NULL, 10);
        u8PortId = CamOsStrtoul((const char *)argv[2], NULL, 10);
        u8FpsTh = (MI_U8)CamOsStrtoul((const char *)argv[3], NULL, 10);
        u16FpsFloatTh = (MI_U16)CamOsStrtoul((const char *)argv[4], NULL, 10);
        pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        if (chnId >= 32 || pstChnInfo == NULL || pstChnInfo->bCreate != TRUE || u8PortId >= 3)
        {
            handle.OnPrintOut(handle, "channelID[%d] port[%d] is not Supported or not Create.\n", chnId, u8PortId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo.u8FpsTh = u8FpsTh;
        pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo.u16FpsFloatTh = u16FpsFloatTh;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_ISP_PORT u8PortId;
    MI_U64 u64MaxPtsInterval;
    MI_U64 u64MinPtsInterval;

    MI_SYS_BUG_ON(3839, handle.OnPrintOut == NULL);

    if (argc > 4)
    {
        chnId = CamOsStrtoul((const char *)argv[1], NULL, 10);
        u8PortId = CamOsStrtoul((const char *)argv[2], NULL, 10);
        u64MinPtsInterval = CamOsStrtoul((const char *)argv[3], NULL, 10);
        u64MaxPtsInterval = CamOsStrtoul((const char *)argv[4], NULL, 10);
        pstChnInfo = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        if (chnId >= 32 || pstChnInfo == NULL || pstChnInfo->bCreate != TRUE || u8PortId >= 3)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }

        pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo.u64PtsIntervalMaxUs = u64MaxPtsInterval;
        pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo.u64PtsIntervalMinUs = u64MinPtsInterval;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DebugPortZoom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_ISP_NOT_SUPPORT;
    MI_ISP_CHANNEL chnId;
    MI_BOOL bStart;
    MI_ISP_IMPL_DevRes_t *pstDevInfo = (MI_ISP_IMPL_DevRes_t *)pUsrData;
    MI_U32 u32FromEntry, u32ToEntry;

    MI_SYS_BUG_ON(3873, handle.OnPrintOut == NULL);

    if (argc > 4)
    {
        chnId = CamOsStrtoul((const char *)argv[1], NULL, 10);
        bStart = (MI_BOOL)CamOsStrtoul((const char *)argv[2], NULL, 10);
        u32FromEntry = CamOsStrtoul((const char *)argv[3], NULL, 10);
        u32ToEntry = CamOsStrtoul((const char *)argv[4], NULL, 10);
        if (chnId >= 32 || g_stIspModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId] == NULL
            || g_stIspModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId]->bCreate != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return s32Ret;
        }

        if (bStart == TRUE)
        {
            MI_ISP_ZoomAttr_t stZoomAttr;

            stZoomAttr.u32FromEntryIndex = u32FromEntry;
            stZoomAttr.u32ToEntryIndex = u32ToEntry;
            stZoomAttr.u32CurEntryIndex = 0;
            MI_ISP_IMPL_StartPortZoom(pstDevInfo->devId, chnId, &stZoomAttr);
        }
        else
        {
            MI_ISP_IMPL_StopPortZoom(pstDevInfo->devId, chnId);
        }
        handle.OnPrintOut(handle, "ChanID %d bZoomStart %d, fromindex %d, ToIndex %d \r\n", chnId, bStart, u32FromEntry, u32ToEntry);
        s32Ret = MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "SCL set port zoom, channel port bEnable\n");
    }

    return s32Ret;
}

static MI_S32 _MI_ISP_IMPL_DebugSet3DNROnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_U8 u83dnrlevel;
    MI_ISP_ChnParam_t stIspChnParam;
    MI_ISP_IMPL_DevRes_t *pstDevInfo = (MI_ISP_IMPL_DevRes_t *)pUsrData;

    memset(&stIspChnParam, 0, sizeof(MI_ISP_ChnParam_t));
    chnId = CamOsStrtoul((const char *)argv[1], NULL, 10);
    u83dnrlevel = (MI_U8)CamOsStrtoul((const char *)argv[2], NULL, 10);
    MI_ISP_IMPL_GetChnParam(pstDevInfo->devId, chnId, &stIspChnParam);
    stIspChnParam.e3DNRLevel = u83dnrlevel;
    MI_ISP_IMPL_StopChannel(pstDevInfo->devId, chnId);
    MI_ISP_IMPL_SetChnParam(pstDevInfo->devId, chnId, &stIspChnParam);
    MI_ISP_IMPL_StartChannel(pstDevInfo->devId, chnId);

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_DebugResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_DevRes_t *pstDevInfo = (MI_ISP_IMPL_DevRes_t *)pUsrData;

    for (chnId = 0; chnId < 32; chnId++)
    {
        MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];

        if (pstChnRes != NULL && pstChnRes->bCreate == TRUE)
        {
            MI_U32 i;

            for (i = 0; i < pstChnRes->u32TotalMultiChnNum; i++)
            {
                if (pstChnRes->pIspCtx[i] != NULL)
                    MHalVpeIspInputClose(pstChnRes->pIspCtx[i]);
            }
            pstChnRes->stMhalIspInputCfg.u32Width = 0;
            pstChnRes->stMhalIspInputCfg.u32Height = 0;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_Init(void)
{
    MI_ISP_DEV devId;
    MI_ISP_CHANNEL chnId;
    MI_U32 i;
    CamOsThreadAttrb_t stDumpTaskThreadAttr;
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;

    memset(&stDumpTaskThreadAttr, 0, sizeof(CamOsThreadAttrb_t));
    DBG_ENTER(3979, "");

    if (pstModuAttr->u32InitCnt > 0)
    {
        pstModuAttr->u32InitCnt++;
        DBG_WRN(3985, "Already Initialized\n");
        return MI_SUCCESS;
    }

    pstModuAttr->u32InitCnt++;
    pstModuAttr->u32ChipRevision = CamOsChipRevision();
    pstModuAttr->eCurrChipIdx = mi_sys_GetPlatFormIdx();
    MI_COMMON_Print("chipidx %d, revision %d \n", pstModuAttr->eCurrChipIdx, pstModuAttr->u32ChipRevision);

    for (devId = 0; devId < 1; devId++)
    {
        MI_ISP_IMPL_DevRes_t *pstIspDevRes = &pstModuAttr->stDevRes[devId];

        for (i = 0; i < E_MI_ISP_IRQ_MAX; i++)
        {
            if (pstIspDevRes->stCallBackListHead[i].stCBListHead.pNext == NULL
                || pstIspDevRes->stCallBackListHead[i].stCBListHead.pPrev == NULL)
            {
                CAM_OS_INIT_LIST_HEAD(&pstIspDevRes->stCallBackListHead[i].stCBListHead);
                CamOsSpinInit(&pstIspDevRes->stCallBackListHead[i].stCBSpinLock);
            }
        }
    }

    for (chnId = 0; chnId < 32; chnId++)
    {
        CamOsRwsemInit(&g_stIspChnnRwMutex[chnId]);
    }

    CamOsTsemInit(&pstModuAttr->stIqApiData_hash_semphore, 1);
    CamOsTsemInit(&pstModuAttr->stDumpTask_semlock, 1);

    stDumpTaskThreadAttr.nPriority = 30;
    stDumpTaskThreadAttr.nStackSize = 1024;
    stDumpTaskThreadAttr.szName = "Isp_DumpTaskThread";
    if (CamOsThreadCreate(&pstModuAttr->hDumptaskThread, &stDumpTaskThreadAttr, (void *)_MI_ISP_IMPL_DumpTaskThread, NULL) != CAM_OS_OK)
    {
        DBG_ERR(4022, "Fail to create dumptask Thread.\n");
    }

    DBG_EXIT_OK(4025, "");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_DeInit(void)
{
    MI_ISP_DEV devId;
    MI_ISP_CHANNEL chnId;
    MI_ISP_PORT portId;
    MI_U32 u32NoRestSize;
    MI_ISP_IMPL_ModuleRes_t *pstModeRes = &g_stIspModRes;

    DBG_ENTER(4037, "");

    if (pstModeRes->u32InitCnt == 0)
    {
        DBG_ERR(4041, "-------------------MI_ISP already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }

    pstModeRes->u32InitCnt--;
    if (pstModeRes->u32InitCnt > 0)
    {
        DBG_WRN(4047, "have another bin connect MI_ISP not Deinit\n");
        return MI_SUCCESS;
    }

    for (devId = 0; devId < 1; devId++)
    {
        MI_ISP_IMPL_DevRes_t *pstDevRes = &pstModeRes->stDevRes[devId];

        for (chnId = 0; chnId < 32; chnId++)
        {
            if (g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId] != NULL
                && g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId]->bCreate == TRUE)
            {
                MI_ISP_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[chnId];
                MI_SYS_ChnPort_t stDstChnPort;
                MI_SYS_ChnPort_t stSrcChnPort;

                stDstChnPort.eModId = E_MI_MODULE_ID_ISP;
                stDstChnPort.u32DevId = devId;
                stDstChnPort.u32ChnId = chnId;
                stDstChnPort.u32PortId = 0;
                mi_sys_UnBindChnPort(NULL, &stDstChnPort);

                for (portId = 0; portId < 3; portId++)
                {
                    MI_ISP_IMPL_OutputRes_t *pstOutputPortRes = &pstDevRes->pstChnRes[chnId]->stOutputPortRes[portId];

                    if (pstOutputPortRes->bEnable == TRUE)
                    {
                        stSrcChnPort.eModId = E_MI_MODULE_ID_ISP;
                        stSrcChnPort.u32DevId = devId;
                        stSrcChnPort.u32ChnId = chnId;
                        stSrcChnPort.u32PortId = portId;
                        mi_sys_UnBindChnPort(&stSrcChnPort, NULL);

                        MI_ISP_IMPL_DisableOutputPort(devId, chnId, portId);
                    }
                }

                if (pstChnRes->bStart == TRUE)
                {
                    MI_ISP_IMPL_StopChannel(devId, chnId);
                }

                MI_ISP_IMPL_DestroyChannel(devId, chnId);
            }

            CamOsRwsemDeinit(&g_stIspChnnRwMutex[chnId]);
        }

        if (pstDevRes->bCreate == TRUE)
        {
            MI_ISP_IMPL_DestoryDevice(devId);
        }
    }

    CamOsThreadStop(pstModeRes->hDumptaskThread);
    CamOsTsemDeinit(&pstModeRes->stDumpTask_semlock);

    u32NoRestSize = sizeof(MI_ISP_IMPL_ModuleRes_t) - sizeof(pstModeRes->stDevRes);
    memset(&pstModeRes->u32InitCnt, 0, u32NoRestSize);

    DBG_EXIT_OK(4105, "");

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_IMPL_DevInitParam(MI_U8 u8DevId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[u8DevId];
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &pstDevRes->stDevDbgAttr;

    pstDevDbgAttr->bUseCmdq = TRUE;

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_CreateDevice(MI_ISP_DEV devId, MI_ISP_DevAttr_t *pstDevAttr)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_DEV u32DevId;
    MI_ISP_CHANNEL chnId;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    memset(&stModInfo, 0x0, sizeof(mi_sys_ModuleDevInfo_t));

    if (pstDevAttr == NULL)
    {
        DBG_ERR(4131, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (devId >= 1)
    {
        DBG_ERR(4134, "devId %d, no support \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    DBG_ENTER(4138, "Dev%d, Device stitch mask %d \n", devId, pstDevAttr->u32DevStitchMask);

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    if (pstDevRes->bCreate == TRUE)
    {
        DBG_ENTER(4143, "MI_ISP Dev%d have Create\n", devId);
        return MI_SUCCESS;
    }

    _MI_ISP_IMPL_DevInitParam(devId);

    stModInfo.eModuleId = E_MI_MODULE_ID_ISP;
    stModInfo.u32DevId = devId;
    stModInfo.u32DevInputPortNum = 1;
    stModInfo.u32DevOutputPortNum = 3;
    stModInfo.u32DevChnNum = 32;
    stModInfo.u32DevPassNum = 1;
    stModInfo.u32ThreadPriority = g_threadPriority;
    stModInfo.astModuleDevOps.onGetInterBindInputPortPassId = _MI_ISP_IMPL_ModuleonGetInterBindInputPortPassId;
    stModInfo.astModuleDevOps.onGetInterBindOutputPortPassId = _MI_ISP_IMPL_ModuleonGetInterBindOutputPortPassId;

    stModInfo.astDevPassOps[0].OnPreProcessInputTask = _MI_ISP_IMPL_OnPreProcessInputTask;
    stModInfo.astDevPassOps[0].OnPrepareOutputTaskMetaInfo = _MI_ISP_IMPL_OnPrepareOutputTaskMetaInfo;
    stModInfo.astDevPassOps[0].EnqueueInputTask = _MI_ISP_IMPL_EnqueueInputTask;
    stModInfo.astDevPassOps[0].BarrierInputTask = _MI_ISP_IMPL_BarrierInputTask;
    stModInfo.astDevPassOps[0].CheckInputTaskStatus = _MI_ISP_IMPL_CheckInputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueInputTask = _MI_ISP_IMPL_DequeueInputTask;
    stModInfo.astDevPassOps[0].CheckOutputTaskStatus = _MI_ISP_IMPL_CheckOutputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueOutputTask = _MI_ISP_IMPL_DequeueOutputTask;

    stModInfo.astDevPassOps[0].OnGetInputPortBindCapability = _MI_ISP_IMPL_OnGetInputPortBindCapability;
    stModInfo.astDevPassOps[0].OnGetOutputPortBindCapability = _MI_ISP_IMPL_OnGetOutputPortBindCapability;
    stModInfo.astDevPassOps[0].OnBindInputPort = _MI_ISP_IMPL_OnBindInputPort;
    stModInfo.astDevPassOps[0].OnUnBindInputPortPost = _MI_ISP_IMPL_OnUnBindInputPort;
    stModInfo.astDevPassOps[0].OnBindOutputPort = _MI_ISP_IMPL_OnBindOutputPort;
    stModInfo.astDevPassOps[0].OnUnBindOutputPortPost = _MI_ISP_IMPL_OnUnBindOutputPort;

    stModInfo.astDevPassOps[0].OnGetPassInputPortNum = _MI_ISP_IMPL_OnGetPassInputPortNum;
    stModInfo.astDevPassOps[0].OnGetPassOutputPortNum = _MI_ISP_IMPL_GetPassOutputPortNum;
    stModInfo.astDevPassOps[0].RejectCmdq = _MI_ISP_IMPL_RejectCmdq;

    stModInfo.astDevPassOps[0].force_accept_multi_inputtsk_count = 128;

    stModInfo.astDevPassOps[0].OnResetDevPass = _MI_ISP_IMPL_ResetDevPass;

    stModuleProcfsOps.OnDumpDevAttr = _MI_ISP_IMPL_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_ISP_IMPL_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_ISP_IMPL_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_ISP_IMPL_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_ISP_IMPL_OnHelp;

    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (pstDevRes->hMiDev == NULL)
    {
        DBG_ERR(4213, "Fail to register dev[%d].", devId);
        return MI_ERR_ISP_NOTREADY;
    }

    mi_sys_RegistCommand((MI_U8 *)"debugmutex", 0, _MI_ISP_IMPL_DebugMutexInfo, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"stopchnl", 2, _MI_ISP_IMPL_DebugStopChnl, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"dumptaskfile", 6, _MI_ISP_IMPL_DumpTaskFile, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"setatom", 2, _MI_ISP_IMPL_SetInitAtom, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"clearbuf", 5, _MI_ISP_IMPL_DebugClearBuf, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"debuglv", 3, _MI_ISP_IMPL_DebugLv, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"skipframe", 2, _MI_ISP_IMPL_DebugSkipFrame, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"protectport", 4, _MI_ISP_IMPL_DebugSetProtectPort, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"clearbindq", 3, _MI_ISP_IMPL_ProcClearBindQ, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"fpsth", 4, _MI_ISP_IMPL_ProcSetFpsThreshold, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"ptsth", 4, _MI_ISP_IMPL_ProcSetPtsThreshold, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"enableport", 4, _MI_ISP_IMPL_DebugEnablePort, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"sendoneframe", 3, _MI_ISP_IMPL_DebugSendOneFrame, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"dnrlevel", 2, _MI_ISP_IMPL_DebugSet3DNROnOff, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"resethw", 0, _MI_ISP_IMPL_DebugResetDev, pstDevRes->hMiDev);
    mi_sys_RegistCommand((MI_U8 *)"startzoom", 4, _MI_ISP_IMPL_DebugPortZoom, pstDevRes->hMiDev);

    if (!MHalVpeIspInit())
    {
        DBG_ERR(4238, "MHalVpeIspInit init fail \n");
    }

    pstDevRes->stIspIsrAttr.u32IrqEnMode = E_MHAL_ISP_IRQ_WDMA420;
    if (MHalVpeIspGetIrqNum(devId, &pstDevRes->stIspIsrAttr.u32IrqNum) != TRUE)
    {
        DBG_ERR(4246, "dev%d get isp irq num fail \n", pstDevRes->devId);
        return MI_ERR_ISP_NOTREADY;
    }

    s32Ret = _MI_ISP_IMPL_RequestIrq(pstDevRes->stIspIsrAttr.u32IrqNum, _MI_ISP_IMPL_Isr, "ISP-IRQ", pstDevRes);
    if (s32Ret < 0)
    {
        DBG_ERR(4253, "isp Fail to request_irq: %d.\n", pstDevRes->stIspIsrAttr.u32IrqNum);
        return MI_ERR_ISP_NOTREADY;
    }

    DBG_KMSG(4257, "MHalVpeIspIrqMode_e: irqmode %d, enable \n", pstDevRes->stIspIsrAttr.u32IrqEnMode);
    ExecFunc(4258, MHalVpeIspEnableIrq(pstDevRes->devId, pstDevRes->stIspIsrAttr.u32IrqEnMode, TRUE), TRUE);
    pstDevRes->stIspIsrAttr.bEnIrq = TRUE;

    pstDevRes->bCreate = TRUE;
    pstDevRes->devId = devId;
    memcpy(&pstDevRes->stIspDevAttr, pstDevAttr, sizeof(MI_ISP_DevAttr_t));
    pstDevRes->u8InitAtomValue = 4;

    for (u32DevId = 0; u32DevId < 1; u32DevId++)
    {
        if (pstDevAttr->u32DevStitchMask & (1 << u32DevId))
        {
            pstDevRes->u8MultiDevNum++;
        }
    }

    for (chnId = 0; chnId < 32; chnId++)
    {
        CamOsTsemInit(&pstDevRes->stSetIqApiData[chnId].stIspApiDataMutex, 1);
        CamOsTsemInit(&pstDevRes->stGetIqApiData[chnId].stIspApiDataMutex, 1);
    }

    CamOsConditionInit(&pstDevRes->stIspNoCmdqWaitDone);

    DBG_EXIT_OK(4283, "");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_DestoryDevice(MI_ISP_DEV devId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32NoRestSize;
    MI_ISP_CHANNEL chnId;

    DBG_ENTER(4294, "Dev%d, Destroy\n", devId);

    if (devId >= 1)
    {
        DBG_ERR(4298, "devId %d, no support \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    if (pstDevRes->bCreate != TRUE)
    {
        DBG_ERR(4304, "devId %d, no create \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (pstDevRes->u8CreateChnlNum != 0)
    {
        DBG_ERR(4311, "devId %d, still have channel not destroy, can not destroy device \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    ExecFunc(4321, MHalVpeIspEnableIrq(pstDevRes->devId, pstDevRes->stIspIsrAttr.u32IrqEnMode, FALSE), TRUE);

    pstDevRes->stIspIsrAttr.bEnIrq = FALSE;

    if (pstDevRes->stIspIsrAttr.u32IrqNum)
    {
        _MI_ISP_IMPL_FreeIrq(pstDevRes->stIspIsrAttr.u32IrqNum, pstDevRes);
    }

    DBG_KMSG(4330, "MHalDeInit \n");
    ExecFunc(4331, MHalVpeIspDeInit(), TRUE);

    DBG_KMSG(4335, "mi_sys_unregisterdev handle %p \n", pstDevRes->hMiDev);
    s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4339, "mi_sys_UnRegisterDev :d%d %X\n", devId, s32Ret);
    }

    for (chnId = 0; chnId < 32; chnId++)
    {
        if (pstDevRes->stSetIqApiData[chnId].pvirIQApiData)
        {
            CamOsMemRelease(pstDevRes->stSetIqApiData[chnId].pvirIQApiData);
        }
        if (pstDevRes->stGetIqApiData[chnId].pvirIQApiData)
        {
            CamOsMemRelease(pstDevRes->stGetIqApiData[chnId].pvirIQApiData);
        }

        CamOsTsemDeinit(&pstDevRes->stSetIqApiData[chnId].stIspApiDataMutex);
        CamOsTsemDeinit(&pstDevRes->stGetIqApiData[chnId].stIspApiDataMutex);
    }

    u32NoRestSize = sizeof(MI_ISP_IMPL_DevRes_t) - offsetof(MI_ISP_IMPL_DevRes_t, bCreate);
    memset(&pstDevRes->bCreate, 0, u32NoRestSize);

    return s32Ret;
}
MI_S32 MI_ISP_IMPL_CreateChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MI_ISP_DEV u32DevId = 0;
    MI_ISP_CHANNEL u32IspChnId = 0;
    MI_U32 u32SensorId = 0;
    MI_U32 u32IspChnNum = 0;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_FrameBufExtraConfig_t stIspInputAlign;
    MI_ISP_PORT portId = 0;
    MI_BOOL bSplit = (ChnId & MI_ISP_SPLIT_CHN_MASK) ? TRUE : FALSE;

    ChnId &= ~MI_ISP_SPLIT_CHN_MASK;

    if (!pstChAttr)
    {
        DBG_ERR(4374, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(4376, "Dev%d, chn%d, sensorbindid %d, sync3a %d, ispinit version %d, size %d \n", DevId, ChnId,
              pstChAttr->u32SensorBindId, pstChAttr->u32Sync3AType, pstChAttr->stIspCustIqParam.stVersion.u32Revision,
              pstChAttr->stIspCustIqParam.stVersion.u32Size);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(4382, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32)
    {
        DBG_ERR(4388, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (pstMainDevRes->pstChnRes[ChnId] && pstMainDevRes->pstChnRes[ChnId]->bCreate == TRUE)
    {
        DBG_WRN(4394, "Dev %d, chn %d, have create \n", DevId, ChnId);
        return MI_SUCCESS;
    }

    pstMainDevRes->pstChnRes[ChnId] = CamOsMemAlloc(sizeof(MI_ISP_IMPL_ChnRes_t));
    pstMainChnRes = pstMainDevRes->pstChnRes[ChnId];
    if (!pstMainChnRes)
    {
        DBG_ERR(4402, "dev %d chnid %d, Alloc fail \n", DevId, ChnId);
        return MI_ERR_ISP_NOMEM;
    }

    pstMainChnRes->chnId = ChnId;
    pstMainChnRes->devId = DevId;

    MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 4410);

    for (u32SensorId = 0; u32SensorId < 8; u32SensorId++)
    {
        if (pstChAttr->u32SensorBindId & (1 << u32SensorId))
        {
            u32IspChnNum++;
        }
        else if (pstChAttr->u32SensorBindId == 0)
        {
            u32IspChnNum = 1;
        }
    }

    bSplit = (bSplit == TRUE && u32IspChnNum <= 1) ? TRUE : FALSE;
    if (bSplit == TRUE)
    {
        u32IspChnNum = MI_ISP_SPLIT_SUB_CHN_NUM;
    }

    pstMainChnRes->bSplit = bSplit;
    pstMainChnRes->eOverlap = E_MI_ISP_OVERLAP_NONE;
    pstMainChnRes->u32SubOutputX = 0;
    pstMainChnRes->u32TotalMultiChnNum = u32IspChnNum;
    MI_COMMON_Print("isp chn%d, multi channel num %d \n", ChnId, u32IspChnNum);

    for (u32SensorId = 0; u32SensorId < u32IspChnNum; u32SensorId++)
    {
        MhalVpeIspCreate_t stISPCreat;
        MhalVpeIspSensorEarlyInitParam_t stMhalVpeIspSensorEarlyInitParam;
        MHalIspAllocPhyMem_t stMhalAlloc;

        memset(&stMhalAlloc, 0, sizeof(MHalIspAllocPhyMem_t));
        memset(&stIspInputAlign, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
        memset(&stMhalVpeIspSensorEarlyInitParam, 0, sizeof(MhalVpeIspSensorEarlyInitParam_t));

        u32DevId = DevId;
        u32IspChnId = ChnId + u32SensorId;
        stISPCreat.DevId = u32DevId;
        stISPCreat.eIspCh = u32IspChnId;

        if (u32IspChnId < 32 && pstMainDevRes->pstChnRes[u32IspChnId] && pstMainDevRes->pstChnRes[u32IspChnId]->bCreate == TRUE)
        {
            DBG_ERR(4444, "dev %d chnid %d, have create \n", DevId, ChnId);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }

        DBG_KMSG(4449, "MHalVpeCreateIspInstance:dev%d ispChn %d\n", stISPCreat.DevId, stISPCreat.eIspCh);

        stMhalAlloc.alloc = _MI_ISP_IMPL_MiSysAlloc;
        stMhalAlloc.free = _MI_ISP_IMPL_MiSysFree;
        stMhalAlloc.map = _MI_ISP_IMPL_MiSysMap;
        stMhalAlloc.unmap = _MI_ISP_IMPL_MiSysUnMap;
        stMhalAlloc.flush_cache = _MI_ISP_IMPL_MiSysFlashCache;

        if (!MHalVpeCreateIspInstance(&stMhalAlloc, &stISPCreat, &pstMainChnRes->pIspCtx[u32SensorId]))
        {
            DBG_ERR(4459, "isp Channel id, Subid %d MHalVpeCreateIspInstance Fail.\n", ChnId, u32SensorId);
            s32Ret = MI_ERR_ISP_EXIST;
            goto EXIT;
        }

        if (pstChAttr->stIspCustIqParam.stVersion.u32Size)
        {
            DBG_KMSG(4466, "MHalVpeIspSnrEarlyInitParam: version: %d, size: %d, data: %p \n",
                     pstChAttr->stIspCustIqParam.stVersion.u32Revision, pstChAttr->stIspCustIqParam.stVersion.u32Size,
                     pstChAttr->stIspCustIqParam.stVersion.u8Data);
            stMhalVpeIspSensorEarlyInitParam.u32Revision = pstChAttr->stIspCustIqParam.stVersion.u32Revision;
            stMhalVpeIspSensorEarlyInitParam.u32Size = pstChAttr->stIspCustIqParam.stVersion.u32Size;
            memcpy(stMhalVpeIspSensorEarlyInitParam.u8Data, pstChAttr->stIspCustIqParam.stVersion.u8Data,
                   stMhalVpeIspSensorEarlyInitParam.u32Size);
            if (!MHalVpeIspSnrEarlyInitParam(pstMainChnRes->pIspCtx[u32SensorId], &stMhalVpeIspSensorEarlyInitParam))
            {
                DBG_ERR(4478, "isp Channel id, Subid %d MHalVpeIspSnrEarlyInitParam Fail.\n", ChnId, u32SensorId);
            }
            g_u32DefaultDropNum = 0;
        }
    }

    stIspInputAlign.u16BufHAlignment = 16;
    stIspInputAlign.u16BufVAlignment = 2;
    stIspInputAlign.bClearPadding = FALSE;
    stIspInputAlign.u16BufChromaAlignment = 1;
    mi_sys_SetInputPortBufExtConf(pstMainDevRes->hMiDev, ChnId, 0, 0, &stIspInputAlign);

    pstMainChnRes->bCreate = TRUE;
    memcpy(&pstMainChnRes->stIspChnAttr, pstChAttr, sizeof(MI_ISP_ChannelAttr_t));
    pstMainChnRes->u32DropFrameCnt = pstMainChnRes->stChnDbgInfo.u64ChnFrameCnt + g_u32DefaultDropNum;
    CamOsAtomicSet(&pstMainChnRes->stAtomTask, 0);
    pstMainDevRes->u8CreateChnlNum++;
    pstMainChnRes->stChnDbgInfo.bDumpPort = 0xff;
    pstMainChnRes->stMhalIspInputCfg.ePixelFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;

    pstMainChnRes->stInputPortRes[0].stBindSetting.u32BindMode = 1;
    pstMainChnRes->stInputPortRes[0].stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;

    for (portId = 0; portId < 3; portId++)
    {
        pstMainChnRes->stOutputPortRes[portId].stBindSetting.u32BindMode = (portId == 0) ? 0 : 1;

        pstMainChnRes->stOutputPortRes[portId].stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
    }

    DBG_EXIT_OK(4512, "");

EXIT:
    MI_ISP_CHN_UP_WRITE(pstMainChnRes, 4515);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_DestroyChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_ISP_CHANNEL u32IspChnId = 0;
    MI_ISP_PORT u32PortId = 0;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(4527, "dev %d, chn %d destroy \n", DevId, ChnId);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(4531, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32)
    {
        DBG_ERR(4537, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = pstMainDevRes->pstChnRes[ChnId];
    if (!pstMainChnRes || pstMainChnRes->bCreate != TRUE)
    {
        DBG_WRN(4543, "Dev %d, chn %d, have destroy \n", DevId, ChnId);
        return MI_SUCCESS;
    }

    MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 4550);

    for (u32PortId = 0; u32PortId < 3; u32PortId++)
    {
        if (pstMainChnRes->stOutputPortRes[u32PortId].stBindModeInfo.eModId >= E_MI_MODULE_ID_VDF
            && pstMainChnRes->stOutputPortRes[u32PortId].stBindModeInfo.eModId < E_MI_MODULE_ID_MAX)
        {
            DBG_ERR(4557, "Dev %d, chn %d, output %d still bind(%d-%d-%d-%d), destroy fail \n", DevId, ChnId, u32PortId,
                    pstMainChnRes->stOutputPortRes[u32PortId].stBindModeInfo.eModId,
                    pstMainChnRes->stOutputPortRes[u32PortId].stBindModeInfo.u32DevId,
                    pstMainChnRes->stOutputPortRes[u32PortId].stBindModeInfo.u32ChnId,
                    pstMainChnRes->stOutputPortRes[u32PortId].stBindModeInfo.u32PortId);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }
    }

    if (pstMainChnRes->bStart == TRUE)
    {
        DBG_ERR(4567, "dev %d chnid %d bstart %d,Please Stop Channel First\n", DevId, ChnId, pstMainChnRes->bStart);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        goto EXIT;
    }

    for (u32IspChnId = 0; u32IspChnId < pstMainChnRes->u32TotalMultiChnNum; u32IspChnId++)
    {
        DBG_KMSG(4574, "MHalVpeDestroyIspInstance ctx %p \n", pstMainChnRes->pIspCtx[u32IspChnId]);
        ExecFunc(4575, MHalVpeDestroyIspInstance(pstMainChnRes->pIspCtx[u32IspChnId]), TRUE);
    }

    pstMainDevRes->u8CreateChnlNum--;

    DBG_EXIT_OK(4580, "");
    memset(pstMainChnRes, 0, sizeof(MI_ISP_IMPL_ChnRes_t));
    CamOsMemRelease(pstMainChnRes);
    pstMainDevRes->pstChnRes[ChnId] = NULL;

EXIT:
    CamOsRwsemUpWrite(&g_stIspChnnRwMutex[DevId * 32 + ChnId]);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_SetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstCropInfo)
    {
        DBG_ERR(4600, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(4601, "dev %d, chn %d, inputcrop(%d,%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y,
              pstCropInfo->u16Width, pstCropInfo->u16Height);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(4606, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= 32 || !g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId] || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(4612, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId];

    MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 4617);

    if (pstCropInfo->u16Width && pstCropInfo->u16Height)
    {
        pstMainChnRes->stInputPortRes[0].stOrgInputRect = *pstCropInfo;
        pstMainChnRes->stInputPortRes[0].bUserSetInputCrop = TRUE;
        DBG_EXIT_OK(4631, "\n");
    }
    else
    {
        DBG_ERR(4625, "Dev%d, chn%d, crop(%d,%d,%d) \n", DevId, ChnId, pstCropInfo->u16X, pstCropInfo->u16Y,
                pstCropInfo->u16Width, pstCropInfo->u16Height);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    MI_ISP_CHN_UP_WRITE(pstMainChnRes, 4634);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetInputPortCrop(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;

    if (!pstCropInfo)
    {
        DBG_ERR(4643, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(4644, "dev %d, chn %d\n", DevId, ChnId);

    if (DevId != 0)
    {
        DBG_ERR(4648, "DevId %d, no support \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= 32)
    {
        DBG_ERR(4654, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId];
    if (pstMainChnRes && pstMainChnRes->bCreate == TRUE)
    {
        MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 4666);
        *pstCropInfo = pstMainChnRes->stInputPortRes[0].stOrgInputRect;
        MI_ISP_CHN_UP_WRITE(pstMainChnRes, 4668);
    }
    else
    {
        DBG_WRN(4660, "dev %d chnid %d, not created \n", DevId, ChnId);
    }

    DBG_EXIT_OK(4671, "get inputcrop(%d,%d,%d,%d)\n", pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width,
                pstCropInfo->u16Height);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_SetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_U8 u8IspChnId = 0;

    if (!pstChnParam)
    {
        DBG_ERR(4683, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(4684, "dev %d, chn %d, hdr %d, 3dnr %d, mirror %d, flip %d, rot %d\n", DevId, ChnId, pstChnParam->eHDRType,
              pstChnParam->e3DNRLevel, pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(4690, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32 || !pstDevRes->pstChnRes[ChnId] || pstDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(4696, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = pstDevRes->pstChnRes[ChnId];

    if (pstChnParam->eRot > E_MI_SYS_ROTATE_270 || pstChnParam->eHDRType > E_MI_ISP_HDR_TYPE_LI
        || pstChnParam->e3DNRLevel >= E_MI_ISP_3DNR_LEVEL_NUM || pstChnParam->bMirror > TRUE || pstChnParam->bFlip > TRUE)
    {
        DBG_ERR(4700, "Dev%d chn %d rot %d, hdr %d, 3dnr %d, mirror %d, flip %d not valid \n", DevId, ChnId, pstChnParam->eRot,
                pstChnParam->eHDRType, pstChnParam->e3DNRLevel, pstChnParam->bMirror, pstChnParam->bFlip);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if ((pstChnParam->eRot != E_MI_SYS_ROTATE_NONE || pstChnParam->bFlip == TRUE) && pstChnParam->e3DNRLevel == E_MI_ISP_3DNR_LEVEL_OFF)
    {
        DBG_ERR(4703, "Dev%d chn %d rot %d,flip %d need 3dnr level %d > 0 \n", DevId, ChnId, pstChnParam->eRot, pstChnParam->bFlip,
                pstChnParam->e3DNRLevel);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 4711);

    if (pstMainChnRes->bStart == TRUE)
    {
        DBG_ERR(4715, "dev %d chnid %d, need stopchannel before SetChnParm \n", DevId, ChnId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
    }
    else
    {
        if ((pstMainChnRes->stIspChnParam.eRot != pstChnParam->eRot || pstMainChnRes->stIspChnParam.bMirror != pstChnParam->bMirror
             || pstMainChnRes->stIspChnParam.bFlip != pstChnParam->bFlip)
            && pstMainChnRes->stChnDbgInfo.u64ChnFrameCnt != 0)
        {
            pstMainChnRes->u32DropFrameCnt = pstMainChnRes->stChnDbgInfo.u64ChnFrameCnt + 1;
        }

        if ((pstMainChnRes->stMhalIspInputCfg.u323DNRLevel != 0 && pstChnParam->e3DNRLevel == E_MI_ISP_3DNR_LEVEL_OFF)
            || (pstMainChnRes->stMhalIspRotCfg.enRotType != E_MHAL_ISP_ROTATION_Off && pstChnParam->bMirror == FALSE
                && pstChnParam->bFlip == FALSE && pstChnParam->eRot == E_MI_SYS_ROTATE_NONE))
        {
            for (u8IspChnId = 0; u8IspChnId < pstMainChnRes->u32TotalMultiChnNum; u8IspChnId++)
            {
                pstMainChnRes->stMhalIspRotCfg.enRotType = E_MHAL_ISP_ROTATION_Off;
                DBG_KMSG(4737, "chn %d subisp %d MHalVpeIspRotationConfig rotate:%d\n", ChnId, u8IspChnId,
                         pstMainChnRes->stMhalIspRotCfg.enRotType);
                MHalVpeIspRotationConfig(pstMainChnRes->pIspCtx[u8IspChnId], &pstMainChnRes->stMhalIspRotCfg);

                pstMainChnRes->stMhalIspInputCfg.u323DNRLevel = pstChnParam->e3DNRLevel;
                DBG_KMSG(4742,
                         "chn %d subisp %d MHalVpeIspInputConfig  res:%u * %u, ePixFmt:%d, dataPre %d, eInput: %d, eHDRMode: %d, "
                         "u323DNRLevel: %u, FBC %d, intype %d, bindwdma %d, sensorbind %d\n",
                         ChnId, u8IspChnId, pstMainChnRes->stMhalIspInputCfg.u32Width, pstMainChnRes->stMhalIspInputCfg.u32Height,
                         pstMainChnRes->stMhalIspInputCfg.ePixelFormat, pstMainChnRes->stMhalIspInputCfg.eDataPrecision,
                         pstMainChnRes->stMhalIspInputCfg.eInput, pstMainChnRes->stMhalIspInputCfg.eHDRMode,
                         pstMainChnRes->stMhalIspInputCfg.u323DNRLevel, pstMainChnRes->stMhalIspInputCfg.u32DmaFbcEnable,
                         pstMainChnRes->stMhalIspInputCfg.enInType, pstMainChnRes->stMhalIspInputCfg.eBindWdma,
                         pstMainChnRes->stMhalIspInputCfg.eSensorBind);
                DBG_KMSG(4752, "groupid %d, sensorbind %d sync3a %d, AckEnable %d", pstMainChnRes->stMhalIspInputCfg.eChGroupID,
                         pstMainChnRes->stMhalIspInputCfg.eSensorBind, pstMainChnRes->stMhalIspInputCfg.eChSync3AType,
                         pstMainChnRes->stMhalIspInputCfg.bForceIspSclAckEnable);
                ExecFunc(4755, MHalVpeIspInputConfig(pstMainChnRes->pIspCtx[u8IspChnId], &pstMainChnRes->stMhalIspInputCfg), TRUE);
            }
        }

        memcpy(&pstMainChnRes->stOrgIspChnParam, pstChnParam, sizeof(MI_ISP_ChnParam_t));
        DBG_EXIT_OK(4761, "\n");
    }

    MI_ISP_CHN_UP_WRITE(pstMainChnRes, 4764);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetChnParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;

    if (!pstChnParam)
    {
        DBG_ERR(4773, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(4774, "dev %d, chn %d\n", DevId, ChnId);

    if (DevId != 0)
    {
        DBG_ERR(4778, "DevId %d, no support \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= 32)
    {
        DBG_ERR(4784, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId];
    if (pstMainChnRes && pstMainChnRes->bCreate == TRUE)
    {
        MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 4796);
        memcpy(pstChnParam, &pstMainChnRes->stOrgIspChnParam, sizeof(MI_ISP_ChnParam_t));
        MI_ISP_CHN_UP_WRITE(pstMainChnRes, 4798);
    }
    else
    {
        DBG_WRN(4790, "dev %d chnid %d, not created \n", DevId, ChnId);
    }

    DBG_EXIT_OK(4801, "get chnparam hdr %d, 3dnr %d, mirror %d, flip %d, rot %d\n", pstChnParam->eHDRType, pstChnParam->e3DNRLevel,
                pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_StartChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = NULL;

    DBG_ENTER(4812, "dev %d, chn %d start\n", DevId, ChnId);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(4816, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32 || !pstMainDevRes->pstChnRes[ChnId] || pstMainDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(4822, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = pstMainDevRes->pstChnRes[ChnId];

    MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 4828);

    if (pstMainChnRes->bStart == FALSE)
    {
        pstMainChnRes->bStart = TRUE;
        MI_SYS_BUG_ON(4834, MI_SUCCESS != mi_sys_EnableInputPort(pstMainDevRes->hMiDev, ChnId, 0, 0));
        MI_SYS_BUG_ON(4835, MI_SUCCESS != mi_sys_EnableChannel(pstMainDevRes->hMiDev, ChnId));
        mi_sys_SetInputPortSidebandMsg(pstMainDevRes->hMiDev, ChnId, 0, 0, MI_ISP_SIDEBAND_MSG_ENQUEUE(FALSE));
    }
    else
    {
        DBG_WRN(4839, "Dev %d, chn %d have start \n", DevId, ChnId);
    }

    MI_ISP_CHN_UP_WRITE(pstMainChnRes, 4842);

    DBG_EXIT_OK(4843, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_StopChannel(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = NULL;
    MI_U32 u32RetryCnt = 50;

    DBG_ENTER(4854, "dev %d, chn %d stop\n", DevId, ChnId);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(4858, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32 || !pstMainDevRes->pstChnRes[ChnId] || pstMainDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(4864, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = pstMainDevRes->pstChnRes[ChnId];

    if (pstMainChnRes->bStart == TRUE)
    {
        MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 4873);
        pstMainChnRes->bStart = FALSE;
        mi_sys_SetInputPortSidebandMsg(pstMainDevRes->hMiDev, ChnId, 0, 0, MI_ISP_SIDEBAND_MSG_ENQUEUE(FALSE));
        MI_ISP_CHN_UP_WRITE(pstMainChnRes, 4877);

        if (MI_SUCCESS != mi_sys_BlockingDisableInputPort(pstMainDevRes->hMiDev, ChnId, 0, 0, 1000))
        {
            DBG_WRN(4874, "dev%d, chn%d, input buffers still in use after 1s\n", DevId, ChnId);
            MI_SYS_BUG_ON(4874, MI_SUCCESS != mi_sys_DisableInputPort(pstMainDevRes->hMiDev, ChnId, 0, 0));
        }
        MI_SYS_BUG_ON(4875, MI_SUCCESS != mi_sys_DisableChannel(pstMainDevRes->hMiDev, ChnId));

        while (CamOsAtomicRead(&pstMainChnRes->stAtomTask) != 0)
        {
            u32RetryCnt--;
            if (u32RetryCnt == 0)
            {
                DBG_WRN(4888, "dev%d, chn%d, try 1s, atom not ==0\n", DevId, ChnId, CamOsAtomicRead(&pstMainChnRes->stAtomTask));
                break;
            }
            CamOsMsSleep(20);
        }
    }
    else
    {
        DBG_WRN(4896, "Dev %d, chn %d have stop \n", DevId, ChnId);
    }

    DBG_EXIT_OK(4899, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_SetOutputPortParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_ISP_IMPL_OutputRes_t *pstPortRes = NULL;

    if (!pstOutPortParam)
    {
        DBG_ERR(4909, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(4910, "dev %d, chn %d, port%d, croprect(%d,%d,%d,%d), pixel %d\n", DevId, ChnId, portId, pstOutPortParam->stCropRect.u16X,
              pstOutPortParam->stCropRect.u16Y, pstOutPortParam->stCropRect.u16Width, pstOutPortParam->stCropRect.u16Height,
              pstOutPortParam->ePixelFormat);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(4916, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= 32 || !g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId] || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(4922, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (portId >= 3)
    {
        DBG_ERR(4928, "dev %d chnid %d, port %d no support \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId];

    MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 4933);

    pstPortRes = &g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->stOutputPortRes[portId];
    pstPortRes->stOrgOutPutParam.stCropRect.u16X = ALIGN_UP(pstOutPortParam->stCropRect.u16X, 2);
    pstPortRes->stOrgOutPutParam.stCropRect.u16Y = ALIGN_UP(pstOutPortParam->stCropRect.u16Y, 2);
    pstPortRes->stOrgOutPutParam.stCropRect.u16Width = ALIGN_DOWN(pstOutPortParam->stCropRect.u16Width, 2);
    pstPortRes->stOrgOutPutParam.stCropRect.u16Height = ALIGN_DOWN(pstOutPortParam->stCropRect.u16Height, 2);

    if (pstPortRes->stOrgOutPutParam.stCropRect.u16Width && pstPortRes->stOrgOutPutParam.stCropRect.u16Height)
    {
        pstPortRes->bUserSet = TRUE;
    }
    else
    {
        pstPortRes->bUserSet = FALSE;
    }

    if (pstOutPortParam->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || pstOutPortParam->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || pstOutPortParam->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || pstOutPortParam->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
        || pstOutPortParam->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422
        || pstOutPortParam->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
        || pstOutPortParam->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
    {
        pstPortRes->stOrgOutPutParam.ePixelFormat = pstOutPortParam->ePixelFormat;
    }

    pstPortRes->OutputPortId = portId;

    MI_ISP_CHN_UP_WRITE(pstMainChnRes, 4964);

    DBG_EXIT_OK(4966, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_GetOutputPortParam(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_ISP_IMPL_OutputRes_t *pstPortRes = NULL;

    if (!pstOutPortParam)
    {
        DBG_ERR(4976, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }

    DBG_ENTER(4977, "dev %d, chn %d, port%d\n", DevId, ChnId, portId);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(4981, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= 32 || !g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId] || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(4987, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (portId >= 3)
    {
        DBG_ERR(4993, "dev %d chnid %d, port %d no support \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId];

    MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 4998);
    pstPortRes = &g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->stOutputPortRes[portId];
    memcpy(pstOutPortParam, &pstPortRes->stOrgOutPutParam, sizeof(MI_ISP_OutPortParam_t));
    MI_ISP_CHN_UP_WRITE(pstMainChnRes, 5002);

    DBG_EXIT_OK(5004, "getoutput param crop(%d,%d,%d,%d), pixel %d\n", pstOutPortParam->stCropRect.u16X, pstOutPortParam->stCropRect.u16Y,
                pstOutPortParam->stCropRect.u16Width, pstOutPortParam->stCropRect.u16Height, pstOutPortParam->ePixelFormat);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_EnableOutputPort(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId)
{
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_ISP_IMPL_OutputRes_t *pstPortRes = NULL;
    MI_SYS_FrameBufExtraConfig_t stPortExtAlignCfg;
    MI_S32 s32Ret = MI_SUCCESS;

    memset(&stPortExtAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));

    DBG_ENTER(5020, "dev %d, chn %d, port%d Enable\n", DevId, ChnId, portId);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5024, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32 || !pstMainDevRes->pstChnRes[ChnId] || pstMainDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5030, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (portId >= 3)
    {
        DBG_ERR(5036, "dev %d chnid %d, port %d no support \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = pstMainDevRes->pstChnRes[ChnId];

    MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 5042);

    pstPortRes = &pstMainDevRes->pstChnRes[ChnId]->stOutputPortRes[portId];
    if (pstMainChnRes->bSplit == TRUE && portId != 1)
    {
        DBG_ERR(5046, "dev %d chnid %d, port %d can not join the halves of a split channel, use port 1 \n", DevId, ChnId, portId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    if (pstPortRes->bEnable == FALSE)
    {
        if (portId == 2)
        {
            if (pstMainChnRes->stOutputPortRes[0].bEnable == FALSE && pstMainChnRes->stOutputPortRes[1].bEnable == FALSE)
            {
                DBG_ERR(5052, "can not only enable port 4 (IR port) \n");
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                goto EXIT;
            }
            mi_sys_SetOutputPortBufClearConf(pstMainDevRes->hMiDev, ChnId, 0, portId, TRUE);
        }

        MI_SYS_BUG_ON(5059, MI_SUCCESS != mi_sys_EnableOutputPort(pstMainDevRes->hMiDev, ChnId, 0, portId));

        if (portId != 0)
        {
            stPortExtAlignCfg.u16BufHAlignment = 16;
            stPortExtAlignCfg.u16BufVAlignment = 2;
            stPortExtAlignCfg.u16BufChromaAlignment = 1;
            stPortExtAlignCfg.bClearPadding = FALSE;
            mi_sys_SetOutputPortBufExtConf(pstMainDevRes->hMiDev, ChnId, 0, portId, &stPortExtAlignCfg);
        }

        pstPortRes->OutputPortId = portId;
        pstPortRes->bEnable = TRUE;
    }
    else
    {
        DBG_WRN(5075, "Dev %d, Chn %d, port %d, have enable \n", DevId, ChnId, portId);
    }

    DBG_EXIT_OK(5078, "\n");

EXIT:
    MI_ISP_CHN_UP_WRITE(pstMainChnRes, 5081);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_DisableOutputPort(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId)
{
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes = NULL;
    MI_ISP_IMPL_OutputRes_t *pstPortRes = NULL;

    DBG_ENTER(5091, "dev %d, chn %d, port%d Disable\n", DevId, ChnId, portId);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5095, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32 || !pstMainDevRes->pstChnRes[ChnId] || pstMainDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5101, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (portId >= 3)
    {
        DBG_ERR(5107, "dev %d chnid %d, port %d no support \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstMainChnRes = pstMainDevRes->pstChnRes[ChnId];

    MI_ISP_CHN_DOWN_WRITE(pstMainChnRes, 5113);

    pstPortRes = &pstMainDevRes->pstChnRes[ChnId]->stOutputPortRes[portId];
    if (pstPortRes->bEnable == TRUE)
    {
        pstPortRes->bEnable = FALSE;
        MI_ISP_CHN_UP_WRITE(pstMainChnRes, 5127);

        if (MI_SUCCESS != mi_sys_BlockingDisableOutputPort(pstMainDevRes->hMiDev, ChnId, 0, portId, 1000))
        {
            DBG_WRN(5118, "dev%d, chn%d, port%d, output buffers still in use after 1s\n", DevId, ChnId, portId);
            MI_SYS_BUG_ON(5118, MI_SUCCESS != mi_sys_DisableOutputPort(pstMainDevRes->hMiDev, ChnId, 0, portId));
        }
    }
    else
    {
        MI_ISP_CHN_UP_WRITE(pstMainChnRes, 5127);
        DBG_WRN(5124, "Dev %d, Chn %d, port %d, have disable \n", DevId, ChnId, portId);
    }

    DBG_EXIT_OK(5128, "\n");

    return MI_SUCCESS;
}
MI_S32 MI_ISP_IMPL_AllocIQDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    void *puser = NULL;
    void *pkern = NULL;
    MI_PHY phyaddr = 0;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry = NULL;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry2 = NULL;

    pHashEntry = CamOsMemAlloc(sizeof(MI_ISP_IMPL_IqApiBuffHashEntry_t));
    DBG_ENTER(5141, "size %d \n", u32Size);

    mi_sys_MMA_Alloc((MI_U8 *)"mma_heap_name0", (MI_U8 *)"IspApiDataBuf", u32Size, &phyaddr);
    if (!phyaddr)
    {
        DBG_ERR(5146, "ALLOC fail, size %d \n", u32Size);
        goto alloc_fail;
    }

    mi_sys_Mmap(phyaddr, u32Size, &puser, FALSE);
    if (!puser)
    {
        DBG_ERR(5154, "map user fail \n");
        goto map_user_fail;
    }

    pkern = mi_sys_Vmap(phyaddr, u32Size, FALSE);
    if (!pkern)
    {
        DBG_ERR(5163, "unvmap pkern fail \n");
        goto map_kern_fail;
    }

    if (!pHashEntry)
    {
        DBG_ERR(5173, "HASH entry is null \n");
        goto hash_entry_fail;
    }

    pHashEntry->user_ptr = puser;
    pHashEntry->kern_ptr = pkern;
    pHashEntry->phyaddr = phyaddr;
    pHashEntry->u32size = u32Size;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_isp_IqApiParam_buf_hash, pHashEntry2, hentry, (unsigned long)puser)
    {
        if (pHashEntry2->user_ptr == puser)
        {
            MI_SYS_BUG_ON(5191, 1);
        }
    }
    CAM_OS_HASH_ADD(g_mi_isp_IqApiParam_buf_hash, &pHashEntry->hentry, (unsigned long)pHashEntry->user_ptr);
    *pUserVirAddr = puser;
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);

    DBG_EXIT_OK(5199, "user addr %p \n", *pUserVirAddr);
    return MI_SUCCESS;

hash_entry_fail:
    mi_sys_UnVmap(pkern);
map_kern_fail:
    mi_sys_Munmap(puser, u32Size);
map_user_fail:
    mi_sys_MMA_Free(phyaddr);
alloc_fail:
    CamOsMemRelease(pHashEntry);
    return MI_ERR_ISP_EXIST;
}

MI_S32 MI_ISP_IMPL_FreeIQDataBuf(void *pUserBuf)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry = NULL;

    DBG_ENTER(5207, "user addr %p \n", pUserBuf);

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_isp_IqApiParam_buf_hash, pHashEntry, hentry, (unsigned long)pUserBuf)
    {
        if (pHashEntry->user_ptr == pUserBuf)
        {
            mi_sys_UnVmap(pHashEntry->kern_ptr);
            mi_sys_Munmap(pHashEntry->user_ptr, pHashEntry->u32size);
            mi_sys_MMA_Free(pHashEntry->phyaddr);
            pHashEntry->user_ptr = NULL;
            pHashEntry->kern_ptr = NULL;
            CAM_OS_HASH_DEL(&pHashEntry->hentry);
            CamOsMemRelease(pHashEntry);
            break;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);

    DBG_EXIT_OK(5229, "");
    return MI_SUCCESS;
}

static void *_MI_ISP_IMPL_TransIspUserBufToKernel(void *puser)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry = NULL;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_isp_IqApiParam_buf_hash, pHashEntry, hentry, (unsigned long)puser)
    {
        if (pHashEntry->user_ptr == puser)
        {
            CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
            return pHashEntry->kern_ptr;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);

    return NULL;
}

MI_S32 MI_ISP_IMPL_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    void *pIspDataKernelViraddr = NULL;
    MI_ISP_DEV devId = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];

    if (pstIspDataHeader)
    {
        MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x1, 5264, "Set ispdata %p data viraddr %p, chn %d, len %d, ctrlid %d\n",
                   pstIspDataHeader, pVirData, pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen,
                   pstIspDataHeader->u32CtrlID);

        if (pstIspDataHeader->u32Channel < 32)
        {
            MI_ISP_IMPL_IqApiData_t *pstSetIqApiData = &pstDevRes->stSetIqApiData[pstIspDataHeader->u32Channel];

            CamOsTsemDown(&pstSetIqApiData->stIspApiDataMutex);
            pIspDataKernelViraddr = _MI_ISP_IMPL_TransIspUserBufToKernel(pVirData);
            if (!pIspDataKernelViraddr)
            {
                if (pstIspDataHeader->u32DataLen > 0x14000)
                {
                    CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
                    return MI_ERR_ISP_ILLEGAL_PARAM;
                }
                if (!pstSetIqApiData->pvirIQApiData)
                {
                    pstSetIqApiData->pvirIQApiData = CamOsMemAlloc(0x14000);
                    if (!pstSetIqApiData->pvirIQApiData)
                    {
                        DBG_ERR(5281, "CamOsMemAlloc %d fail \n", 0x14000);
                        CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
                        return MI_ERR_ISP_NOMEM;
                    }
                }
                memset(pstSetIqApiData->pvirIQApiData, 0, sizeof(pstSetIqApiData->pvirIQApiData));
                copy_from_user(pstSetIqApiData->pvirIQApiData, pVirData, pstIspDataHeader->u32DataLen);
                pIspDataKernelViraddr = pstSetIqApiData->pvirIQApiData;
            }

            s32Ret = MHalIspApiSet(pstIspDataHeader->u32DevId, pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID,
                                   pstIspDataHeader->u32DataLen, pIspDataKernelViraddr);
            CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);

            return s32Ret;
        }
        else
        {
            DBG_ERR(5301, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, 32);
        }
    }
    else
    {
        DBG_ERR(5307, "pstIspData null \n");
    }

    return MI_ERR_ISP_EXIST;
}

MI_S32 MI_ISP_IMPL_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    void *pIspDataKernelViraddr = NULL;
    MI_ISP_DEV devId = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];

    if (pstIspDataHeader)
    {
        MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x1, 5323, "Get ispdata %p data viraddr %p, chn %d, len %d, ctrlid %d\n",
                   pstIspDataHeader, pVirData, pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen,
                   pstIspDataHeader->u32CtrlID);

        if (pstIspDataHeader->u32Channel < 32)
        {
            MI_ISP_IMPL_IqApiData_t *pstGetIqApiData = &pstDevRes->stGetIqApiData[pstIspDataHeader->u32Channel];

            CamOsTsemDown(&pstGetIqApiData->stIspApiDataMutex);
            pIspDataKernelViraddr = _MI_ISP_IMPL_TransIspUserBufToKernel(pVirData);
            if (!pIspDataKernelViraddr)
            {
                if (pstIspDataHeader->u32DataLen > 0x14000)
                {
                    CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
                    return MI_ERR_ISP_ILLEGAL_PARAM;
                }
                if (!pstGetIqApiData->pvirIQApiData)
                {
                    pstGetIqApiData->pvirIQApiData = CamOsMemAlloc(0x14000);
                    if (!pstGetIqApiData->pvirIQApiData)
                    {
                        DBG_ERR(5340, "CamOsMemAlloc %d fail \n", 0x14000);
                        CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
                        return MI_ERR_ISP_NOMEM;
                    }
                }
                memset(pstGetIqApiData->pvirIQApiData, 0, sizeof(pstGetIqApiData->pvirIQApiData));
                copy_from_user(pstGetIqApiData->pvirIQApiData, pVirData, pstIspDataHeader->u32DataLen);
                pIspDataKernelViraddr = pstGetIqApiData->pvirIQApiData;
            }

            s32Ret = MHalIspApiGet(pstIspDataHeader->u32DevId, pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID,
                                   pstIspDataHeader->u32DataLen, pIspDataKernelViraddr);
            mi_sys_VFlushInvCache(pIspDataKernelViraddr, pstIspDataHeader->u32DataLen);
            if (pstGetIqApiData->pvirIQApiData == pIspDataKernelViraddr)
            {
                copy_to_user(pVirData, pIspDataKernelViraddr, pstIspDataHeader->u32DataLen);
            }
            CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);

            return s32Ret;
        }
        else
        {
            DBG_ERR(5377, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, 32);
        }
    }
    else
    {
        DBG_ERR(5383, "pstIspData null \n");
    }

    return MI_ERR_ISP_EXIST;
}

MI_S32 MI_ISP_IMPL_CallBackTaskRegister(MI_ISP_DEV DevId, MI_ISP_IMPL_CallBackParam_t *pstCallBackParam)
{
    MI_ISP_IMPL_CallBackParam_t *pCallBackListNode = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    struct CamOsListHead_t *pstCBListHead = NULL;
    CamOsSpinlock_t *pstCBSpinLock = NULL;

    if (!pstCallBackParam)
    {
        DBG_ERR(5397, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (DevId != 0)
    {
        DBG_ERR(5400, "DevId %d, no SUPPORT \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[DevId];

    DBG_ENTER(5406, "CallbackMode %d, IsrType %d, CallbackFunc %p, Data %lld \n", pstCallBackParam->stCallBackParam.eCallBackMode,
              pstCallBackParam->stCallBackParam.eIrqType, pstCallBackParam->stCallBackParam.pfnCallBackFunc,
              pstCallBackParam->stCallBackParam.u64Data);

    pCallBackListNode = CamOsMemAlloc(sizeof(MI_ISP_IMPL_CallBackParam_t));
    memcpy(pCallBackListNode, pstCallBackParam, sizeof(MI_ISP_IMPL_CallBackParam_t));

    if (pCallBackListNode->stCallBackParam.eCallBackMode == E_MI_ISP_CALLBACK_ISR)
    {
        if (pCallBackListNode->stCallBackParam.eIrqType == E_MI_ISP_IRQ_ISPVSYNC)
        {
            pstCBListHead = &pstDevRes->stCallBackListHead[0].stCBListHead;
            pstCBSpinLock = &pstDevRes->stCallBackListHead[0].stCBSpinLock;
        }
        else if (pCallBackListNode->stCallBackParam.eIrqType == E_MI_ISP_IRQ_ISPFRAMEDONE)
        {
            pstCBListHead = &pstDevRes->stCallBackListHead[1].stCBListHead;
            pstCBSpinLock = &pstDevRes->stCallBackListHead[1].stCBSpinLock;
        }
        else
        {
            DBG_ERR(5427, "isrtype %d no support \n", pCallBackListNode->stCallBackParam.eIrqType);
            CamOsMemRelease(pCallBackListNode);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }

        if (pstCBListHead->pNext == NULL || pstCBListHead->pPrev == NULL)
        {
            CAM_OS_INIT_LIST_HEAD(pstCBListHead);
            CamOsSpinInit(pstCBSpinLock);
        }

        CamOsSpinLock(pstCBSpinLock);
        CAM_OS_LIST_ADD_TAIL(&pCallBackListNode->stCallBackList, pstCBListHead);
        CamOsSpinUnlock(pstCBSpinLock);
    }
    else
    {
        DBG_ERR(5449, "CallBackmode %d no support \n", pCallBackListNode->stCallBackParam.eCallBackMode);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        CamOsMemRelease(pCallBackListNode);
        return s32Ret;
    }

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_CallBackTaskUnregister(MI_ISP_DEV DevId, MI_ISP_IMPL_CallBackParam_t *pCallBackParam)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    struct CamOsListHead_t *pos = NULL;
    struct CamOsListHead_t *n = NULL;
    struct CamOsListHead_t *pListHead = NULL;
    CamOsSpinlock_t *pstCallBackSpinLock = NULL;

    if (!pCallBackParam)
    {
        DBG_ERR(5469, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (DevId != 0)
    {
        DBG_ERR(5472, "DevId %d, no SUPPORT \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[DevId];

    DBG_ENTER(5478, "CallbackMode %d, IsrType %d, CallbackFunc %p, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode,
              pCallBackParam->stCallBackParam.eIrqType, pCallBackParam->stCallBackParam.pfnCallBackFunc,
              pCallBackParam->stCallBackParam.u64Data);

    if (pCallBackParam->stCallBackParam.eCallBackMode == E_MI_ISP_CALLBACK_ISR)
    {
        if (pCallBackParam->stCallBackParam.eIrqType == E_MI_ISP_IRQ_ISPVSYNC)
        {
            pListHead = &pstDevRes->stCallBackListHead[0].stCBListHead;
            pstCallBackSpinLock = &pstDevRes->stCallBackListHead[0].stCBSpinLock;
        }
        else if (pCallBackParam->stCallBackParam.eIrqType == E_MI_ISP_IRQ_ISPFRAMEDONE)
        {
            pListHead = &pstDevRes->stCallBackListHead[1].stCBListHead;
            pstCallBackSpinLock = &pstDevRes->stCallBackListHead[1].stCBSpinLock;
        }
        else
        {
            DBG_ERR(5496, "isrtype %d no support \n", pCallBackParam->stCallBackParam.eIrqType);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_ERR(5503, "CallBackmode %d no support \n", pCallBackParam->stCallBackParam.eCallBackMode);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (!CAM_OS_LIST_EMPTY(pListHead))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, pListHead)
        {
            MI_ISP_IMPL_CallBackParam_t *pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_ISP_IMPL_CallBackParam_t, stCallBackList);

            if (pstCallBackParam)
            {
                DBG_ENTER(5517, "List CallBack func %p, Set func %p \n", pstCallBackParam->stCallBackParam.pfnCallBackFunc,
                          pCallBackParam->stCallBackParam.pfnCallBackFunc);
                if (pstCallBackParam->stCallBackParam.pfnCallBackFunc == pCallBackParam->stCallBackParam.pfnCallBackFunc)
                {
                    CamOsSpinLock(pstCallBackSpinLock);
                    CAM_OS_LIST_DEL(pos);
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

MI_S32 MI_ISP_IMPL_SkipFrame(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32FrameNum)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(5546, "dev%d, chnl%d, SkipFrameNum %d \n", DevId, ChnId, u32FrameNum);

    if (DevId != 0)
    {
        DBG_ERR(5551, "DevId %d, no support \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (ChnId >= 32)
    {
        DBG_ERR(5557, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[DevId];
    pstChnRes = pstDevRes->pstChnRes[ChnId];
    if (pstChnRes && pstChnRes->bCreate == TRUE)
    {
        MI_ISP_CHN_DOWN_WRITE(pstChnRes, 5570);
        pstChnRes->u32DropFrameCnt = pstChnRes->stChnDbgInfo.u64ChnFrameCnt + u32FrameNum;
        MI_ISP_CHN_UP_WRITE(pstChnRes, 5572);
    }
    else
    {
        DBG_WRN(5563, "dev %d chnid %d, not created \n", DevId, ChnId);
    }

    DBG_EXIT_OK(5576, "");
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_LoadPortZoomTable(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomEntry_t *pVirTableAddr, MI_U32 u32EntryNum)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32TableSize = u32EntryNum * sizeof(MI_ISP_ZoomEntry_t);

    DBG_ENTER(5588, "Dev%d chn %d, zoomtable pointer %p, EntryNum %d \n", DevId, ChnId, pVirTableAddr, u32EntryNum);

    if (!pVirTableAddr)
    {
        DBG_ERR(5590, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5593, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32 || !pstDevRes->pstChnRes[ChnId] || pstDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5599, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];

    MI_ISP_CHN_DOWN_WRITE(pstChnRes, 5606);

    if (pstChnRes->eZoomStatus == E_MI_ISP_ZOOM_STATUS_INVALID || pstChnRes->eZoomStatus == E_MI_ISP_ZOOM_STATUS_STOP)
    {
        if (pstChnRes->pVirZoomTable)
        {
            _MI_ISP_IMPL_MiSysUnMap(pstChnRes->pVirZoomTable);
            _MI_ISP_IMPL_MiSysFree(DevId, pstChnRes->phyZoomTableAddr);
            pstChnRes->pVirZoomTable = NULL;
            pstChnRes->phyZoomTableAddr = 0;
        }

        _MI_ISP_IMPL_MiSysAlloc(DevId, (MS_U8 *)"ISPZoomTable", u32TableSize, &pstChnRes->phyZoomTableAddr);
        if (!pstChnRes->phyZoomTableAddr)
        {
            DBG_ERR(5625, "alloc zoom table buffer fail size %d \n", u32TableSize);
            goto exit;
        }

        pstChnRes->pVirZoomTable = _MI_ISP_IMPL_MiSysMap(pstChnRes->phyZoomTableAddr, u32TableSize, FALSE);
        if (!pstChnRes->pVirZoomTable)
        {
            DBG_ERR(5634, "Map zoom table buffer fail size %d phyaddr %llx \n", u32TableSize, pstChnRes->phyZoomTableAddr);
            goto free_buffer;
        }

        s32Ret = CamOsCopyFromUpperLayer(pstChnRes->pVirZoomTable, pVirTableAddr, u32TableSize);
        if (s32Ret)
        {
            DBG_ERR(5643, "copy from user Fail ret %d\n", s32Ret);
            goto unmap_buffer;
        }

        pstChnRes->u32EntryNum = u32EntryNum;
        pstChnRes->u32CurZoomIndex = 0;

        MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x40, 5655, "u32ZoomGroupNum %d \n", u32EntryNum);
        {
            MI_U32 i = 0;

            for (i = 0; i < pstChnRes->u32EntryNum; i++)
            {
                MI_ISP_DBG(pstDevRes->stDevDbgAttr.u32Dbglev, 0x40, 5658, "index %d, crop(%d, %d, %d, %d), snrid %d \n", i,
                           pstChnRes->pVirZoomTable[i].stCropWin.u16X, pstChnRes->pVirZoomTable[i].stCropWin.u16Y,
                           pstChnRes->pVirZoomTable[i].stCropWin.u16Width, pstChnRes->pVirZoomTable[i].stCropWin.u16Height,
                           pstChnRes->pVirZoomTable[i].u8ZoomSensorId);
            }
        }

        goto unlock;
    }
    else
    {
        DBG_ERR(5609, "zoom table is running, can't change, need use MI_ISP_StopPortZoom stop \n");
        goto exit;
    }

unmap_buffer:
    _MI_ISP_IMPL_MiSysUnMap(pstChnRes->pVirZoomTable);
free_buffer:
    _MI_ISP_IMPL_MiSysFree(DevId, pstChnRes->phyZoomTableAddr);
    pstChnRes->pVirZoomTable = NULL;
    pstChnRes->phyZoomTableAddr = 0;
exit:
    s32Ret = MI_ERR_ISP_NOT_SUPPORT;
unlock:
    MI_ISP_CHN_UP_WRITE(pstChnRes, 5665);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_StartPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(5675, "DevId%d chn %d fromindex %d, toindex %d, curindex %d \n", DevId, ChnId, pstZoomAttr->u32FromEntryIndex,
              pstZoomAttr->u32ToEntryIndex, pstZoomAttr->u32CurEntryIndex);

    if (!pstZoomAttr)
    {
        DBG_ERR(5679, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5682, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32 || !pstDevRes->pstChnRes[ChnId] || pstDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5688, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];

    MI_ISP_CHN_DOWN_WRITE(pstChnRes, 5695);

    if (pstChnRes->eZoomStatus == E_MI_ISP_ZOOM_STATUS_INVALID || pstChnRes->eZoomStatus == E_MI_ISP_ZOOM_STATUS_STOP)
    {
        if (pstZoomAttr->u32FromEntryIndex < pstChnRes->u32EntryNum && pstZoomAttr->u32ToEntryIndex < pstChnRes->u32EntryNum)
        {
            memcpy(&pstChnRes->stZoomAttr, pstZoomAttr, sizeof(MI_ISP_ZoomAttr_t));
            pstChnRes->eZoomStatus = E_MI_ISP_ZOOM_STATUS_START;
            pstChnRes->bStartFirst = TRUE;
            if (pstZoomAttr->u32FromEntryIndex < pstZoomAttr->u32ToEntryIndex)
            {
                pstChnRes->eZoomMode = E_MI_ISP_PORT_ZOOM_INCREASE_MODE;
            }
            else if (pstZoomAttr->u32FromEntryIndex > pstZoomAttr->u32ToEntryIndex)
            {
                pstChnRes->eZoomMode = E_MI_ISP_PORT_ZOOM_DECLINE_MODE;
            }
            else
            {
                pstChnRes->eZoomMode = E_MI_ISP_PORT_ZOOM_DIRECT_MODE;
            }
        }
        else
        {
            DBG_ERR(5706, "zoom FromIndex %d ToIndex %d >= max %d \n", pstZoomAttr->u32FromEntryIndex, pstZoomAttr->u32ToEntryIndex,
                    pstChnRes->u32EntryNum);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    else
    {
        DBG_ERR(5698, "zoom table is running, can't restart, need use MI_ISP_StopPortZoom stop \n");
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
    }

    MI_ISP_CHN_UP_WRITE(pstChnRes, 5723);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_StopPortZoom(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(5733, "DevId%d chn %d \n", DevId, ChnId);

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5738, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32 || !pstDevRes->pstChnRes[ChnId] || pstDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5744, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];

    MI_ISP_CHN_DOWN_WRITE(pstChnRes, 5751);

    if (pstChnRes->eZoomStatus == E_MI_ISP_ZOOM_STATUS_START)
    {
        pstChnRes->eZoomStatus = E_MI_ISP_ZOOM_STATUS_STOP;
    }
    else
    {
        DBG_ERR(5754, "zoom table not start \n");
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
    }

    MI_ISP_CHN_UP_WRITE(pstChnRes, 5762);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetPortCurZoomAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(5772, "chn %d, port %d \n", DevId, ChnId);

    if (!pstZoomAttr)
    {
        DBG_ERR(5775, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(5778, "DevId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[DevId];
    if (ChnId >= 32 || !pstDevRes->pstChnRes[ChnId] || pstDevRes->pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(5784, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstChnRes = pstDevRes->pstChnRes[ChnId];

    MI_ISP_CHN_DOWN_WRITE(pstChnRes, 5791);
    memcpy(pstZoomAttr, &pstChnRes->stZoomAttr, sizeof(MI_ISP_ZoomAttr_t));
    pstZoomAttr->u32CurEntryIndex = pstChnRes->u32CurZoomIndex;
    MI_ISP_CHN_UP_WRITE(pstChnRes, 5794);

    DBG_EXIT_OK(5797, "cur from to index(%d,%d,%d)\n", pstZoomAttr->u32CurEntryIndex, pstZoomAttr->u32FromEntryIndex,
                pstZoomAttr->u32ToEntryIndex);
    return s32Ret;
}

static MI_ISP_IMPL_ChnRes_t *_MI_ISP_IMPL_GetCreatedChnRes(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    if (DevId != 0 || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
        return NULL;

    if (ChnId < 32)
        pstChnRes = g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId];

    return (pstChnRes && pstChnRes->bCreate == TRUE) ? pstChnRes : NULL;
}

MI_S32 MI_ISP_IMPL_SetOverlapAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32Overlap)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = _MI_ISP_IMPL_GetCreatedChnRes(DevId, ChnId);
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstChnRes)
    {
        DBG_ERR(5820, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (pstChnRes->bSplit != TRUE && u32Overlap == E_MI_ISP_OVERLAP_NONE)
    {
        return MI_SUCCESS;
    }

    if (pstChnRes->bSplit != TRUE || u32Overlap >= E_MI_ISP_OVERLAP_MAX)
    {
        DBG_ERR(5826, "dev %d chnid %d, overlap %d not support \n", DevId, ChnId, u32Overlap);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    MI_ISP_CHN_DOWN_WRITE(pstChnRes, 5828);

    if (pstChnRes->bStart == TRUE)
    {
        DBG_ERR(5830, "dev %d chnid %d, stop the channel before setting the overlap \n", DevId, ChnId);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
    }
    else
    {
        pstChnRes->eOverlap = u32Overlap;
    }

    MI_ISP_CHN_UP_WRITE(pstChnRes, 5834);

    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetOverlapAttr(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 *pu32Overlap)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = _MI_ISP_IMPL_GetCreatedChnRes(DevId, ChnId);

    if (!pstChnRes)
    {
        DBG_ERR(5838, "dev %d chnid %d, no create \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    *pu32Overlap = pstChnRes->eOverlap;

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_GetAllSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_U32 *pu32SubChnNum, MI_U32 *pau32SubChnId)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = _MI_ISP_IMPL_GetCreatedChnRes(DevId, MainChnId);
    MI_U32 i;

    if (!pstChnRes)
    {
        DBG_ERR(5852, "dev %d chnid %d, no create \n", DevId, MainChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (*pu32SubChnNum < pstChnRes->u32TotalMultiChnNum)
    {
        DBG_ERR(5858, "dev %d chnid %d, room for %d of %d sub channels \n", DevId, MainChnId, *pu32SubChnNum,
                pstChnRes->u32TotalMultiChnNum);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    for (i = 0; i < pstChnRes->u32TotalMultiChnNum; i++)
        pau32SubChnId[i] = MainChnId + i;
    *pu32SubChnNum = pstChnRes->u32TotalMultiChnNum;

    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_GetSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_U32 u32SensorBindId, MI_U32 *pu32SubChnId)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = _MI_ISP_IMPL_GetCreatedChnRes(DevId, MainChnId);
    MI_U32 u32BindMask, u32SubChn = 0, i;

    if (!pstChnRes)
    {
        DBG_ERR(5878, "dev %d chnid %d, no create \n", DevId, MainChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    u32BindMask = pstChnRes->stIspChnAttr.u32SensorBindId;
    if (!u32SensorBindId && !u32BindMask)
    {
        *pu32SubChnId = MainChnId;
        return MI_SUCCESS;
    }

    for (i = 0; i < 8; i++)
    {
        if (!(u32BindMask & (1 << i)))
            continue;

        if (u32SensorBindId == (1 << i))
        {
            *pu32SubChnId = MainChnId + u32SubChn;
            return MI_SUCCESS;
        }
        u32SubChn++;
    }

    DBG_ERR(5902, "dev %d chnid %d, sensor bind id %d is not one of %d \n", DevId, MainChnId, u32SensorBindId, u32BindMask);

    return MI_ERR_ISP_ILLEGAL_PARAM;
}
