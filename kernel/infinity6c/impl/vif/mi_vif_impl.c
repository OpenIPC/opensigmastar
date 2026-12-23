#define MI_VIF_IMPL_C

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
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_vif_datatype.h"
#include "../../mhal/include/vif/mhal_vif_datatype.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_impl.h"
#include "mi_vif_debug.h"
#include "../sys/mi_sys_mprotect.h"
#include "../../mhal/include/vif/mhal_vif.h"
#include "../../interface/include/vif/mi_vif_internal.h"

#define DBG_ERR(line, fmt, args...)     MI_SYS_Proc_Print(1, 1, "", "\033[1;31m", fmt, IS_PRINT_MATCH_vif, "", "", line, ##args)
#define DBG_WRN(line, fmt, args...)     MI_SYS_Proc_Print(2, 2, "", "\033[1;33m", fmt, IS_PRINT_MATCH_vif, "", "", line, ##args)
#define DBG_ENTER(line, fmt, args...)   MI_SYS_Proc_Print(3, 8, "", "\033[1;36m", fmt, IS_PRINT_MATCH_vif, "", "", line, ##args)
#define DBG_EXIT_OK(line, fmt, args...) MI_SYS_Proc_Print(3, 9, "", "\033[1;36m", fmt, IS_PRINT_MATCH_vif, "", "", line, ##args)
#define DBG_KMSG(fmt, args...)          MI_SYS_Proc_Print(4, 0, KERN_CONT KERN_DEBUG, "\033[1;37m", fmt, IS_PRINT_MATCH_vif, "", "", "", ##args)

#define MI_VIF_DBG_BUFFER  0x1
#define MI_VIF_DBG_DEV     0x2
#define MI_VIF_DBG_ISR     0x4
#define MI_VIF_DBG_FLOW    0x8
#define MI_VIF_DBG_LATENCY 0x80

#define MI_VIF_DEV_DBG(dev, mask, line, fmt, args...)            \
    {                                                            \
        MI_U8 devLevel = MI_VIF_DEBUG_GetDevDebugLevel(dev);     \
        if (devLevel & (mask))                                   \
        {                                                        \
            DBG_KMSG("[%s]:[%d]" fmt, __FUNCTION__, line, ##args); \
        }                                                        \
    }

#define MI_VIF_CHECK_POINTER(line, p)         \
    if (NULL == (p))                          \
    {                                         \
        DBG_ERR(line, "NULL pointer!!!\n");   \
        return MI_ERR_VIF_INVALID_NULL_PTR;   \
    }

#define MI_VIF_CHECK_MAX(line, v, max)                                 \
    if ((v) >= (max))                                                  \
    {                                                                  \
        DBG_ERR(line, "%d para too big! [%d %d]\n", v, 0, max);        \
        return MI_ERR_VIF_INVALID_PARA;                                \
    }

#define MI_VIF_BUGON(line, cond)                \
    if (cond)                                   \
    {                                           \
        CamOsPrintf("[%d] BUGON!\n", line);     \
        BUG();                                  \
    }

#define MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)              \
    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)        \
        if ((pstGroupRes)->stGroupAttr.u32GroupStitchMask & (1 << groupId))

#define MI_VIF_GET_TIME_US(time)                                                              \
    {                                                                                         \
        CamOsTimespec_t stTime1;                                                              \
        CamOsGetMonotonicTime(&stTime1);                                                      \
        time = (MI_U64)stTime1.nSec * 1000000 + (MI_U64)stTime1.nNanoSec / 1000;              \
    }

#define MHAL_SUCCESS                    0
#define MI_VIF_MAX_GROUP_NUM            3
#define MI_VIF_MAX_DEV_PER_GROUP        4
#define MI_VIF_MAX_DEV_NUM              12
#define MI_VIF_MAX_PORT_NUM             1
#define MI_VIF_MAX_PIPE_NUM             4
#define MI_VIF_MAX_PIPE_PER_GROUP       2
#define MI_VIF_INVALID_PIPE_ID          0xff
#define MI_VIF_INVALID_DEV_ID           0xff
#define MI_VIF_MIN_WIDTH                16
#define MI_VIF_MIN_HEIGHT               16
#define MI_VIF_FIFO_SIZE                4
#define MI_VIF_MAX_SKIP_BUFFER          3
#define MI_VIF_MAX_REWIND_CNT           100
#define MI_VIF_DEV_ALREADY_DISABLE      4
#define MI_VIF_SIDEBAND_TYPE_SHIFT      61
#define MI_VIF_SIDEBAND_TYPE_ISP_ENQUEUE 4

#define MI_VIF_INTF_MODE_NAME(mode)                        \
    ((mode) == E_MI_VIF_MODE_BT656                ? "BT656"       \
     : (mode) == E_MI_VIF_MODE_DIGITAL_CAMERA     ? "DIG_CAM"     \
     : (mode) == E_MI_VIF_MODE_BT1120_STANDARD    ? "BT1120_ST"   \
     : (mode) == E_MI_VIF_MODE_BT1120_INTERLEAVED ? "BT1120_INTE" \
     : (mode) == E_MI_VIF_MODE_MIPI               ? "MIPI"        \
     : (mode) == E_MI_VIF_MODE_LVDS               ? "LVDS"        \
     : (mode) == E_MI_VIF_MODE_MAX                ? "MAX"         \
                                                  : "ERROR")

#define MI_VIF_WORK_MODE_NAME(mode)                          \
    ((mode) == E_MI_VIF_WORK_MODE_1MULTIPLEX   ? "1MULTIPLEX" \
     : (mode) == E_MI_VIF_WORK_MODE_2MULTIPLEX ? "2MULTIPLEX" \
     : (mode) == E_MI_VIF_WORK_MODE_4MULTIPLEX ? "4MULTIPLEX" \
     : (mode) == E_MI_VIF_WORK_MODE_MAX        ? "MAX"        \
                                               : "ERROR")

#define MI_VIF_BAYER_ID_NAME(id) \
    (((id) == E_MI_SYS_PIXEL_BAYERID_RG) ? "RG" \
      : ((id) == E_MI_SYS_PIXEL_BAYERID_GR) ? "GR" \
      : ((id) == E_MI_SYS_PIXEL_BAYERID_BG) ? "BG" \
      : ((id) == E_MI_SYS_PIXEL_BAYERID_GB) ? "GB" \
      : ((id) == E_MI_SYS_PIXEL_RGBIR_R0) ? "R0" \
      : ((id) == E_MI_SYS_PIXEL_RGBIR_G0) ? "G0" \
      : ((id) == E_MI_SYS_PIXEL_RGBIR_B0) ? "B0" \
      : ((id) == E_MI_SYS_PIXEL_RGBIR_G1) ? "G1" \
      : ((id) == E_MI_SYS_PIXEL_RGBIR_G2) ? "G2" \
      : ((id) == E_MI_SYS_PIXEL_RGBIR_I0) ? "I0" \
      : ((id) == E_MI_SYS_PIXEL_RGBIR_G3) ? "G3" : "I1")

#define MI_VIF_BAYER_PIXEL_BASE(prec) (E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE + (prec) * E_MI_SYS_PIXEL_BAYERID_MAX)
#define MI_VIF_IS_BAYER_PREC(pixel, prec) ((pixel) >= MI_VIF_BAYER_PIXEL_BASE(prec) && (pixel) < MI_VIF_BAYER_PIXEL_BASE((prec) + 1))

#define MI_VIF_BAYER_BPP_NAME(pixel) \
    ((MI_VIF_IS_BAYER_PREC(pixel, E_MI_SYS_DATA_PRECISION_8BPP)) ? "8BPP" \
      : (MI_VIF_IS_BAYER_PREC(pixel, E_MI_SYS_DATA_PRECISION_10BPP)) ? "10BPP" \
      : (MI_VIF_IS_BAYER_PREC(pixel, E_MI_SYS_DATA_PRECISION_12BPP)) ? "12BPP" \
      : (MI_VIF_IS_BAYER_PREC(pixel, E_MI_SYS_DATA_PRECISION_14BPP)) ? "14BPP" \
      : (MI_VIF_IS_BAYER_PREC(pixel, E_MI_SYS_DATA_PRECISION_16BPP)) ? "16BPP" \
      : (MI_VIF_IS_BAYER_PREC(pixel, E_MI_SYS_DATA_PRECISION_MAX)) ? "MAX" : "ERROR")

MI_BOOL         IS_PRINT_MATCH_vif(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_vif(void);
CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);

MI_BOOL MI_VIF_PLATFORM_OutputPortSupport(MI_VIF_PORT PortId);
MI_BOOL MI_VIF_PLATFORM_DevPixelSupport(MI_SYS_PixelFormat_e ePixel);
MI_BOOL MI_VIF_PLATFORM_OutputPortPixelSupport(MI_VIF_PORT PortId, MI_SYS_PixelFormat_e ePixel);
MI_BOOL MI_VIF_PLATFORM_SupportCompress(MI_SYS_CompressMode_e eCompressMode);
MI_BOOL MI_VIF_PLATFORM_CompressRelyOnPixel(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e eInputPixel, MI_SYS_PixelFormat_e eOutputPixel);
MI_BOOL MI_VIF_PLATFORM_SupportHdr(MI_VIF_HDRType_e eHdrType);
MI_BOOL MI_VIF_PLATFORM_InterfaceSupport(MI_VIF_IntfMode_e eIntfMode);
MI_BOOL MI_VIF_PLATFORM_SupportPipeRealtime(MI_U32 u32PipeId, MI_SYS_PixelFormat_e ePixel);
MI_BOOL MI_VIF_PLATFORM_SupportGetFreePipeId(MI_VIF_GroupAttr_t *pstGroupAttr);
MI_BOOL MI_VIF_PLATFORM_SupportYuv2Bayer(void);
MI_BOOL MI_VIF_PLATFORM_SupportHdn(void);
MI_BOOL MI_VIF_PLATFORM_SupportOutputCrop(MI_VIF_PORT PortId);
MI_BOOL MI_VIF_PLATFORM_SupportOutputScaling(MI_VIF_PORT PortId);
MI_U32 MI_VIF_PLATFORM_GetGroupMaxDevNum(MI_VIF_GROUP GroupId);
MI_BOOL MI_VIF_PLATFORM_NeedRegisterWdmaIRQ(MHal_VIF_FrameEventType_e eEventType);
MI_BOOL MI_VIF_PLATFORM_WdmaInactive(MHal_VIF_FrameInfo_t *pstMhalFrameInfo);
MI_BOOL MI_VIF_PLATFORM_WdmaDoneAll(MHal_VIF_FrameInfo_t *pstMhalFrameInfo);
MI_S32 MI_VIF_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel);
MI_S32 MI_VIF_TRANS_PixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode);
MI_S32 MI_VIF_TRANS_MIPixelFormatToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre);
MI_S32 MI_VIF_TRANS_PixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre);
MI_U32 MI_VIF_TRANS_GetDevIdGroupIdFromModuleDevId(MI_U32 u32ModuleDevID, MI_U32 *pu32GroupId, MI_U32 *pu32GroupDevId);
MI_U32 MI_VIF_TRANS_GetPipeIdGroupIdFromModulePipeId(MI_U32 u32PipeId, MI_U32 *pu32PipeGroupId, MI_U32 *pu32PipePerGroupId);
MI_U32 MI_VIF_TRANS_GroupStitchMaskToGroupNum(MI_U32 u32GroupStitchMask);
MI_S32 MI_VIF_TRANS_SysOutputTaskToCommonBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes);
MI_S32 MI_VIF_TRANS_WdmaTypeToInfo(MHal_VIF_FrameEventType_e eType, char *sEvent, MI_U32 *u32IrqCount, MI_VIF_IMPL_PortRes_t *pstPortRes);
MI_U8 MI_VIF_DEBUG_GetDevDebugLevel(MI_VIF_DEV DevId);
void MI_VIF_DEBUG_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset);
void MI_VIF_DEBUG_DumpFrame(MI_VIF_IMPL_DevRes_t *pDevCtx, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskStatus_e eStatus);
void MI_VIF_DEBUG_LimitChangeRange(MI_U32 *pu32ChangeSize, MI_U32 *pu32Offset, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
void MI_VIF_DEBUG_ChangeBuf(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
void MI_VIF_DEBUG_GetBufCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
MI_S32 MI_VIF_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VIF_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VIF_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VIF_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VIF_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_SetDevInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_EraseBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcMaskVif(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcEnVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcCfgVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcHwReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcFroceFifoFullCallBack(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcSetCrcMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcSetDevDebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcPatternGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcForceDeque(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcChangeBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcSwitchSnr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_PrepareOutTaskMetaInfo(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_TaskPrepareRes_e ePrePareTaskStatus);
MI_S32 MI_VIF_DEBUG_CheckOutputTaskStatusDev(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL bPortHaveFrameMode, mi_sys_TaskStatus_e eStatus);
MI_S32 MI_VIF_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_BOOL MI_VIF_CHECK_IsYuv422(MI_SYS_PixelFormat_e ePixelFormat);
MI_BOOL MI_VIF_CHECK_IsBayer(MI_SYS_PixelFormat_e ePixelFormat);
MI_S32 MI_VIF_CHECK_DevIdVaild(MI_VIF_DEV DevId);
MI_S32 MI_VIF_CHECK_GroupCreateDevSupport(MI_VIF_DEV DevId);
MI_S32 MI_VIF_CHECK_GroupCreateDevPortSupport(MI_VIF_DEV DevId, MI_VIF_PORT u32PortId);
MI_S32 MI_VIF_CHECK_GroupAttr(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId);
MI_S32 MI_VIF_CHECK_DestroyDevGroup(MI_VIF_GROUP GroupId);
MI_S32 MI_VIF_CHECK_DevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr);
MI_S32 MI_VIF_CHECK_EnableDev(MI_VIF_DEV DevId);
MI_S32 MI_VIF_CHECK_DisableDev(MI_VIF_DEV DevId, MI_BOOL *pbHavePortEnable);
MI_S32 MI_VIF_CHECK_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId);
MI_S32 MI_VIF_CHECK_PortAttr(MI_VIF_DEV DevId, MI_VIF_PORT u32PortId, MI_VIF_OutputPortAttr_t *pstAttr);
MI_S32 MI_VIF_CHECK_BufferListAvailable(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId, MI_PHY *phyAddr);
MI_S32 MI_VIF_CHECK_AllPortbEn(MI_VIF_DEV DevId, MI_BOOL bEn, MI_BOOL *pbEnStatus);
MI_S32 MI_VIF_CHECK_OutputBuffInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes);
MI_BOOL MI_VIF_CHECK_CanUnmask(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
MI_BOOL MI_VIF_CHECK_ParamChange(MI_VIF_IMPL_DevRes_t *pstDevRes);
MI_S32 MI_VIF_CHECK_EnqueueInfo(MI_VIF_IMPL_DevRes_t *pstDevRes);
MI_BOOL MI_VIF_CHECK_IsFrameMode(mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
MI_S32 MI_VIF_DRVCFG_GetInputMask(MI_U32 u32DevId, MI_BOOL *pbVifMask);
MI_S32 MI_VIF_DRVCFG_InputMask(MI_VIF_DEV DevId, MI_BOOL bVifMask);
MI_S32 MI_VIF_DRVCFG_PipeCfg(MI_VIF_DEV DevId, MI_BOOL bEnablePipe);
MI_S32 MI_VIF_DRVCFG_PortCfg(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_BOOL bEnablePort);
MI_S32 MI_VIF_DRVCFG_QueueFrameBuffer(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MHal_VIF_RingBufElm_t *ptFbInfo);
MI_S32 MI_VIF_DRVCFG_QueryFrameInfo(MI_VIF_IMPL_PortRes_t *pstDevPortRes, MI_U32 u32PipeId, MHal_VIF_FrameInfo_t *pstMhalFrameInfo);
MI_S32 MI_VIF_DRVCFG_PortStatQuery(MI_U32 u32VifPipe, MI_VIF_PORT u32PortId, MHal_VIF_PortStat_t *pstStat);
MI_S32 MI_VIF_DRVCFG_DevReset(MI_U32 u32DevId, MHal_VIF_ResetType_e eResetType);
MI_S32 MI_VIF_DRVCFG_FifoFullReset(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL *pbFinishReset);
MI_S32 MI_VIF_DRVCFG_GroupSetConfig(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId);
MI_S32 MI_VIF_DRVCFG_GroupEnable(MI_VIF_GROUP GroupId);
MI_S32 MI_VIF_DRVCFG_GroupDisable(MI_VIF_GROUP GroupId);
MI_S32 MI_VIF_DRVCFG_DevSetConfig(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr);
MI_S32 MI_VIF_DRVCFG_DevEnable(MI_VIF_DEV DevId);
MI_S32 MI_VIF_DRVCFG_DevDisable(MI_VIF_DEV DevId);
MI_S32 MI_VIF_DRVCFG_PatGen(MI_U32 u32Group);
MI_S32 MI_VIF_DRVCFG_DataGen(MI_U32 u32Group, MI_BOOL bEnable);
void MI_VIF_PASS_FifoFullForceDrop(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId);
MI_U32 MI_VIF_PASS_SetPipeGroupStatus(MI_U32 u32DevId, MI_U32 u32PipeId);
MI_BOOL MI_VIF_PASS_GetLowPriPipe(MI_U32 u32DevId, MI_U32 *pu32PipeId);
MI_BOOL MI_VIF_PASS_GetHdrPipe(MI_VIF_DEV DevId, MI_U32 u32PipeId, MI_U32 *pu32PipeHdr);
MI_S32 MI_VIF_PASS_GetHdrNextDev(MI_U32 u32DevId, MI_VIF_HDRType_e eHdrType, MI_U32 *pu32DevId);
MI_S32 MI_VIF_PASS_GetFreePipeId(MI_U32 u32DevId, MI_U32 *pu32VifPipe);
MI_S32 MI_VIF_PASS_Lock(MI_VIF_IMPL_DevRes_t *pstDevInfo);
MI_S32 MI_VIF_PASS_UnLock(MI_VIF_IMPL_DevRes_t *pstDevInfo);
MI_S32 MI_VIF_PASS_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData);
mi_sys_TaskPrepareRes_e MI_VIF_PASS_OnPrepareAsyncOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
mi_sys_TaskStatus_e MI_VIF_PASS_EnqueueOutputTaskDev(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
MI_S32 MI_VIF_PASS_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
mi_sys_TaskStatus_e MI_VIF_PASS_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
mi_sys_TaskStatus_e MI_VIF_PASS_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
MI_S32 MI_VIF_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
MI_S32 MI_VIF_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 MI_VIF_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
MI_S32 MI_VIF_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 MI_VIF_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
MI_S32 MI_VIF_MODPARAM_Init(void);
MI_S32 MI_VIF_MODPARAM_ModuleCtlDeInit(void);
MI_S32 MI_VIF_IMPL_RegisterWdmaEventCallback(MI_VIF_DEV DevId, MI_VIF_PORT PortId);
MI_S32 MI_VIF_IMPL_LockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo);
MI_S32 MI_VIF_IMPL_UnLockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo);
static inline MI_S32 _MI_VIF_IMPL_DisableAllOutputPort(MI_VIF_DEV DevId);

MI_VIF_IMPL_ModRes_t      *g_pstVifModRes = NULL;
MI_VIF_IMPL_CallBackList_t g_stCallBackList[MI_VIF_MAX_DEV_NUM][3];

bool g_bUserCurrentWrite = 1;
module_param(g_bUserCurrentWrite, bool, 0644);
MODULE_PARM_DESC(g_bUserCurrentWrite, "use wdma CurrentWrite address check buffer done");

bool g_b5MCaseOccupy = 1;
module_param(g_b5MCaseOccupy, bool, 0644);
MODULE_PARM_DESC(g_b5MCaseOccupy, "set b5MCaseOccupy");

bool g_bDualSnrRealMode = 0;
module_param(g_bDualSnrRealMode, bool, 0644);
MODULE_PARM_DESC(g_bDualSnrRealMode, "dual sensor realtime workmode");

MI_U8 g_u8DualSnrMap = 0;

#include "mi_vif_platform.c"
#include "mi_vif_trans.c"
#include "mi_vif_debug.c"
#include "mi_vif_check.c"
#include "mi_vif_drvcfg.c"
#include "mi_vif_pass.c"
#include "mi_vif_modparam.c"
#include "mi_vif_internal.c"

static inline void _MI_VIF_IMPL_WdmaExpectionHandle(MI_VIF_DEV DevId, MI_VIF_PORT PordId, MHal_VIF_FrameEventType_e eType)
{
    MI_VIF_GROUP                 groupId          = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV                   devIdInGroup     = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_DevRes_t        *pstDevRes        = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdInGroup];
    MI_VIF_IMPL_PortRes_t       *pstPortRes       = &pstDevRes->stPortRes[PordId];
    MHal_VIF_FrameInfo_t         stMhalFrameInfo;
    MI_U8                        u8Index          = 0;
    MI_PHY                       phyAddr          = 0;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = NULL;

    memset(&stMhalFrameInfo, 0, sizeof(MHal_VIF_FrameInfo_t));
    if (MI_VIF_DRVCFG_QueryFrameInfo(pstPortRes, pstDevRes->u32PipeId, &stMhalFrameInfo) != MI_SUCCESS)
    {
        return;
    }

    MI_VIF_DEV_DBG(DevId, MI_VIF_DBG_ISR, 131,
                   "DevId%d, port%d, donebase:0x%llx currentW:0x%llx fifodepths:%u wdmaInactive:%u\n", DevId, PordId,
                   stMhalFrameInfo.u64DoneBase, stMhalFrameInfo.u64CurrentWrite, stMhalFrameInfo.u8ValidCnt, stMhalFrameInfo.u8WdmaInactive);

    if (MI_VIF_PLATFORM_WdmaInactive(&stMhalFrameInfo) == TRUE)
    {
        return;
    }

    pstModuleCtlAttr = g_pstVifModRes->pstModuleCtlAttr;
    if (pstModuleCtlAttr->bUseCurrentWrite == TRUE)
    {
        phyAddr = stMhalFrameInfo.u64CurrentWrite;
    }
    else
    {
        if (eType == E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC)
        {
            phyAddr = stMhalFrameInfo.u64CurrentWrite;
            DBG_WRN(152, "happen doublevsync,switch to currentwrite\n");
            pstModuleCtlAttr->bUseCurrentWrite = TRUE;
        }
        else
        {
            phyAddr = stMhalFrameInfo.u64DoneBase;
        }
    }

    for (u8Index = 0; u8Index < MI_VIF_FIFO_SIZE; u8Index++)
    {
        if (pstPortRes->stDropFrameInfo[u8Index].bStatus == TRUE && pstPortRes->stDropFrameInfo[u8Index].phyAddr == phyAddr)
        {
            return;
        }
    }

    for (u8Index = 0; u8Index < MI_VIF_FIFO_SIZE; u8Index++)
    {
        if (pstPortRes->stDropFrameInfo[u8Index].bStatus == FALSE)
        {
            pstPortRes->stDropFrameInfo[u8Index].bStatus = TRUE;
            pstPortRes->stDropFrameInfo[u8Index].phyAddr = phyAddr;
            return;
        }
    }

    DBG_KMSG("DevId%d, port%d stDropFrameInfo list full!!!\n", DevId, PordId);
}

static void _MI_VIF_IMPL_FrameStartCallback(MHal_VIF_DEV nVifDev, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo,
                                            void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;

    if (eType != E_VIF_EVENT_FRAME_START)
    {
        DBG_ERR(280, "callbacktype %d, not FS(%d) err\n", eType, E_VIF_EVENT_FRAME_START);
    }

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_U64                u64VifStartTime = 0;
        MI_VIF_GROUP          groupId         = pstDevRes->u32MainDevId / MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_DEV            devIdInGroup    = pstDevRes->u32MainDevId % MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_IMPL_DevRes_t *pstMainDevRes   = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdInGroup];

        if (pstDevRes->stPortRes[0].stBindSetting.u32BindMode != E_MI_SYS_BIND_TYPE_REALTIME)
        {
            MI_U32 u32DevId = 0;

            for (u32DevId = 0; u32DevId < MI_VIF_MAX_DEV_NUM; u32DevId++)
            {
                MI_VIF_GROUP          groupId      = u32DevId / MI_VIF_MAX_DEV_PER_GROUP;
                MI_VIF_DEV            devIdInGroup = u32DevId % MI_VIF_MAX_DEV_PER_GROUP;
                MI_VIF_IMPL_DevRes_t *pstTmpDevRes = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdInGroup];

                if (pstTmpDevRes->bEnable == TRUE && pstTmpDevRes->u32FifoBindDevId != pstTmpDevRes->u8DevId
                    && pstTmpDevRes->u32FifoBindDevId == pstMainDevRes->u8DevId
                    && pstTmpDevRes->stPortRes[0].stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                {
                    pstTmpDevRes->u32FramestartNum++;
                    mi_sys_NotifyWakeupISREvent(pstTmpDevRes->hMiDev, 0);
                    return;
                }
            }
            pstDevRes->u32FramestartNum++;
            return;
        }

        if (pstDevRes->u32FifoBindDevId != pstDevRes->u8DevId)
        {
            return;
        }

        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 324, "DevId %d, Fs num %d \n", pstDevRes->u8DevId, pstDevRes->u32FramestartNum);

        if (g_bDualSnrRealMode && g_u8DualSnrMap)
        {
            MHal_VIF_DEV u8DevId   = 0;
            MI_U8        u8LoopNum = 0;

            Mhal_VIF_GetRealTimePipeSourceInfo(0, &u8DevId);
            if (pstDevRes->u8DevId == u8DevId)
            {
                u8DevId = pstDevRes->u8DevId + 1;
                for (u8LoopNum = 0; u8LoopNum < MI_VIF_MAX_DEV_NUM; u8LoopNum++)
                {
                    if (u8DevId == MI_VIF_MAX_DEV_NUM)
                    {
                        u8DevId = 0;
                    }
                    if (g_u8DualSnrMap & (1 << u8DevId))
                    {
                        break;
                    }
                    u8DevId++;
                }
                pstDevRes = &g_pstVifModRes->stGroupRes[u8DevId / MI_VIF_MAX_DEV_PER_GROUP].stDevRes[u8DevId % MI_VIF_MAX_DEV_PER_GROUP];
                pstDevRes->u32FramestartNum++;
                mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0);
            }
        }
        else
        {
            pstDevRes->u32FramestartNum++;
            mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, 0);
        }

        MI_VIF_GET_TIME_US(u64VifStartTime);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_LATENCY, 363, "vif dev%d, fs time %llu\n", pstDevRes->u8DevId, u64VifStartTime);
    }
}

static void _MI_VIF_IMPL_FifoFullCallback(MHal_VIF_DEV u32VifDev, MHal_VIF_EventType_e eType, MHal_VIF_RingBufElm_t *pstFbInfo,
                                          void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_VIF_GROUP          groupId       = pstDevRes->u32MainDevId / MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_DEV            devIdInGroup  = pstDevRes->u32MainDevId % MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_IMPL_DevRes_t *pstMainDevRes = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdInGroup];
        MI_U64                time          = 0;

        MI_VIF_GET_TIME_US(time);
        if (pstDevRes->stPortRes[0].stBindSetting.u32BindMode != E_MI_SYS_BIND_TYPE_REALTIME
            && g_pstVifModRes->pstModuleCtlAttr->bUseReset == TRUE)
        {
            CamOsSpinLockIrqSave(&pstDevRes->stSpinlock);
            pstDevRes->bNeedDevReset = TRUE;
            CamOsSpinUnlockIrqRestore(&pstDevRes->stSpinlock);
        }

        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 397, "DevId %d, fifo full need reset:%d!!!\n", pstDevRes->u8DevId,
                       pstDevRes->bNeedDevReset);
        mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, 0);
    }
}

static void _MI_VIF_IMPL_WdmaEventCallback(MHal_VIF_PIPE nVifPipe, MHal_VIF_PORT nVifPort, MHal_VIF_FrameEventType_e eType,
                                           void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;

    if (eType >= E_VIF_FRAME_EVENT_MAX)
    {
        DBG_ERR(412, "callback type %d err \n", eType);
        return;
    }

    if (nVifPipe >= MI_VIF_MAX_PIPE_NUM || nVifPort >= MI_VIF_MAX_PORT_NUM)
    {
        DBG_ERR(418, "pipe:%d, port:%d out of range!! \n", nVifPipe, nVifPort);
        return;
    }

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_U64                       u64VifStartTime  = 0;
        MI_VIF_GROUP                 groupId          = pstDevRes->u32MainDevId / MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_DEV                   devIdInGroup     = pstDevRes->u32MainDevId % MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_IMPL_DevRes_t        *pstMainDevRes    = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdInGroup];
        MI_VIF_IMPL_PortRes_t       *pstPortRes       = &pstDevRes->stPortRes[nVifPort];
        MI_U32                       u32IrqCount      = 0;
        MI_S8                        s8Event[128];
        MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = NULL;

        memset(s8Event, 0, sizeof(s8Event));
        MI_VIF_TRANS_WdmaTypeToInfo(eType, s8Event, &u32IrqCount, pstPortRes);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_ISR, 437, "DevId %d port %d, Wdma %s num %d\n", pstDevRes->u8DevId, nVifPort, s8Event,
                       u32IrqCount);

        pstModuleCtlAttr = g_pstVifModRes->pstModuleCtlAttr;
        if (pstModuleCtlAttr->bUseCurrentWrite == TRUE && g_bUserCurrentWrite == 0 && eType == E_VIF_FRAME_EVENT_WDMA_DONE)
        {
            DBG_WRN(444, "doublevsync process completed,switch back to use donebase\n");
            pstModuleCtlAttr->bUseCurrentWrite = FALSE;
        }
        else if (eType == E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE || eType == E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC)
        {
            _MI_VIF_IMPL_WdmaExpectionHandle(pstDevRes->u8DevId, nVifPort, eType);
        }

        if ((pstModuleCtlAttr->bUseCurrentWrite == TRUE && eType == E_VIF_FRAME_EVENT_WDMA_FRAME_START)
            || (pstModuleCtlAttr->bUseCurrentWrite == FALSE && eType == E_VIF_FRAME_EVENT_WDMA_DONE)
            || eType == E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE || eType == E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC)
        {
            mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, 0);
        }

        if (eType == E_VIF_FRAME_EVENT_WDMA_FRAME_START || eType == E_VIF_FRAME_EVENT_WDMA_LINE_CNT)
        {
            MI_VIF_GET_TIME_US(u64VifStartTime);
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_LATENCY, 463, "vif dev%d, Wdma %s time %llu\n", pstDevRes->u8DevId, s8Event,
                           u64VifStartTime);
        }
    }
}

static inline void _MI_VIF_IMPL_WakeUpSys(MHal_VIF_DEV u32VifDev, void *pPrivateData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pPrivateData;
    MI_U8                 u8PortId  = 0;

    if (pstDevRes && pstDevRes->bEnable)
    {
        MI_VIF_GROUP          groupId       = pstDevRes->u32MainDevId / MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_DEV            devIdInGroup  = pstDevRes->u32MainDevId % MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_IMPL_DevRes_t *pstMainDevRes = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdInGroup];

        for (u8PortId = 0; u8PortId < MI_VIF_MAX_PORT_NUM; u8PortId++)
        {
            if (pstDevRes->stPortRes[u8PortId].stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                pstDevRes->u32FramestartNum++;
            }
        }
        mi_sys_NotifyWakeupISREvent(pstMainDevRes->hMiDev, 0);
    }
}

static inline void _MI_VIF_IMPL_PipeParamInit(void)
{
    MI_U32                u32PipeId        = 0;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes  = g_pstVifModRes;
    MI_U16                u16Core0LowestPri = MI_VIF_MAX_PIPE_NUM;

    for (u32PipeId = 0; u32PipeId < MI_VIF_MAX_PIPE_NUM; u32PipeId++)
    {
        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr        = &pstVifModuleRes->stPipeAttr[u32PipeId];
        MI_VIF_IMPL_PipeAttr_t *pstPipeAttrReserve = &pstVifModuleRes->stPipeAttr[1];

        pstPipeAttr->u8VifDevId = MI_VIF_INVALID_DEV_ID;
        if (u32PipeId == 0)
        {
            pstPipeAttr->u32Priority        = u16Core0LowestPri--;
            pstPipeAttrReserve->u32Priority = u16Core0LowestPri--;
        }
        else if (u32PipeId == 2)
        {
            pstPipeAttr->u32Priority = u16Core0LowestPri--;
        }
        else if (u32PipeId == 1)
        {
            if (pstPipeAttr->u32Priority == 0)
            {
                pstPipeAttr->u32Priority = 1;
            }
        }
        DBG_KMSG("pipe %d, pri %d dev %d \n", u32PipeId, pstPipeAttr->u32Priority, pstPipeAttr->u8VifDevId);
    }

    for (u32PipeId = 0; u32PipeId < MI_VIF_MAX_PIPE_NUM; u32PipeId++)
    {
        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &pstVifModuleRes->stPipeAttr[u32PipeId];

        pstPipeAttr->u8CoreId = 0;
    }
}

static inline void _MI_VIF_IMPL_DevParamInit(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId)
{
    MI_U8                   groupId     = 0;
    MI_U32                  u32DevId    = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_pstVifModRes->stGroupRes[GroupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];

        for (u32DevId = 0; u32DevId < MI_VIF_MAX_DEV_PER_GROUP; u32DevId++)
        {
            MI_U32                    u32VifDevId   = groupId * MI_VIF_MAX_DEV_PER_GROUP + u32DevId;
            MI_VIF_IMPL_DevRes_t     *pstSubDevRes  = &pstSubGroupRes->stDevRes[u32DevId];
            MI_VIF_IMPL_DevCtlAttr_t *pstDevCtlAttr = &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[groupId].stDevCtlAttr[u32DevId];

            memset(pstSubDevRes, 0, sizeof(MI_VIF_IMPL_DevRes_t));
            if (pstDevCtlAttr->u8DevNeedUsePipeId < MI_VIF_MAX_PIPE_NUM)
            {
                pstSubDevRes->u8NeedUsePipeId = pstDevCtlAttr->u8DevNeedUsePipeId;
            }
            else if (MI_VIF_PLATFORM_SupportGetFreePipeId(pstGroupAttr) == FALSE)
            {
                pstSubDevRes->u8NeedUsePipeId = u32VifDevId;
            }
            else
            {
                pstSubDevRes->u8NeedUsePipeId = MI_VIF_INVALID_PIPE_ID;
            }
            pstSubDevRes->u32PipeId = MI_VIF_INVALID_PIPE_ID;
            pstSubDevRes->u8CoreId  = 0;
            CamOsRwsemInit(&pstSubDevRes->stDevMutex);
            CamOsSpinInit(&pstSubDevRes->stSpinlock);
        }
    }
}

static inline void _MI_VIF_IMPL_PortParamInit(MI_VIF_GROUP GroupId)
{
    MI_U8                   groupId     = 0;
    MI_U32                  u32DevId    = 0;
    MI_U32                  u32VifPort  = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_pstVifModRes->stGroupRes[GroupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];

        for (u32DevId = 0; u32DevId < MI_VIF_MAX_DEV_PER_GROUP; u32DevId++)
        {
            MI_VIF_IMPL_DevRes_t *pstSubDevRes = &pstSubGroupRes->stDevRes[u32DevId];

            for (u32VifPort = 0; u32VifPort < MI_VIF_MAX_PORT_NUM; u32VifPort++)
            {
                MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[u32VifPort];

                pstSubDevPortRes->u16InitAtom               = 1;
                pstSubDevPortRes->stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                pstSubDevPortRes->stBindModeInfo.eModId     = E_MI_MODULE_ID_MAX;
                pstSubDevPortRes->u8LastPhylayoutType       = 0xff;
                CamOsSpinInit(&pstSubDevPortRes->stBufferSpinlock);
            }
        }
    }
}

static inline MI_S32 _MI_VIF_IMPL_RegisterCallback(MI_VIF_DEV DevId)
{
    MI_S32                  s32Ret            = MI_SUCCESS;
    MI_VIF_GROUP            groupId           = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup     = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes       = &g_pstVifModRes->stGroupRes[groupId];
    MHal_VIF_EventType_e    eCallBackEvenType = E_VIF_EVENT_FRAME_START;

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32                  u32SubDevId    = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;

        if (pstSubDevRes->bEnable == TRUE)
        {
            continue;
        }

        DBG_ENTER(706, "MHal_VIF_RegisterEventCallback:DevId %d, eCallBackEvenType %d\n", u32SubDevId, eCallBackEvenType);
        eCallBackEvenType = E_VIF_EVENT_FRAME_START;
        if (MHal_VIF_RegisterEventCallback(u32SubDevId, eCallBackEvenType, _MI_VIF_IMPL_FrameStartCallback, 0, pstSubDevRes) != MHAL_SUCCESS)
        {
            DBG_ERR(713, "Dev%u eCallBackEvenType %u RegisterCallback failed!\n", u32SubDevId, eCallBackEvenType);
            return E_MI_ERR_FAILED;
        }

        eCallBackEvenType = E_VIF_EVENT_FIFO_FULL;
        DBG_ENTER(738, "MHal_VIF_RegisterEventCallback:vif DevId %d, eCallBackEvenType %d\n", DevId, eCallBackEvenType);
        if (MHal_VIF_RegisterEventCallback(u32SubDevId, eCallBackEvenType, _MI_VIF_IMPL_FifoFullCallback, 0, pstSubDevRes) != MHAL_SUCCESS)
        {
            DBG_ERR(744, "Dev%u FifoFull RegisterCallback failed!\n", u32SubDevId);
            return E_MI_ERR_FAILED;
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_RegisterWdmaEventCallback(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_VIF_GROUP              groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV                devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t   *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MHal_VIF_FrameEventType_e eEventType    = E_VIF_FRAME_EVENT_MAX;

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes     = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t  *pstSubDevPortRes = &pstSubDevRes->stPortRes[PortId];
        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr      = NULL;
        MHal_VIF_PortCfg_t     *pstPipePortCfg   = NULL;

        if (!pstSubDevPortRes->bEnable || pstSubDevRes->u32PipeId >= MI_VIF_MAX_PIPE_NUM)
        {
            continue;
        }

        pstPipeAttr    = &g_pstVifModRes->stPipeAttr[pstSubDevRes->u32PipeId];
        pstPipePortCfg = &pstPipeAttr->stPipePortCfg[PortId];
        if (pstPipePortCfg->u32Port_EN == TRUE)
        {
            continue;
        }

        for (eEventType = E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE; eEventType < E_VIF_FRAME_EVENT_MAX; eEventType++)
        {
            if (MI_VIF_PLATFORM_NeedRegisterWdmaIRQ(eEventType))
            {
                if (MHal_VIF_RegisterFrameEventCallback(pstSubDevRes->u32PipeId, PortId, eEventType, _MI_VIF_IMPL_WdmaEventCallback, 0,
                                                        pstSubDevRes)
                    != MHAL_SUCCESS)
                {
                    DBG_ERR(795, "PipeId%u port:%d RegisterCallback type:%d failed!\n", pstSubDevRes->u32PipeId, PortId, eEventType);
                    return E_MI_ERR_FAILED;
                }
                DBG_ENTER(801, "MHal_VIF_RegisterFrameEventCallback:PipeId %d, port %d, eCallBackEvenType %d\n", pstSubDevRes->u32PipeId, PortId,
                          eEventType);
            }
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VIF_IMPL_WaitPortAllFrameDone(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t    *pstSubGroupRes    = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t      *pstSubDevRes      = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t     *pstSubPortRes     = &pstSubDevRes->stPortRes[PortId];
        MI_VIF_IMPL_PortDbgInfo_t *pstSubPortDbgInfo = &pstSubPortRes->stPortDbgInfo;
        MI_U8                      u8AtomCnt         = 0;

        while (CamOsAtomicRead(&pstSubPortRes->stAtomTask))
        {
            _MI_VIF_IMPL_WakeUpSys(pstSubDevRes->u8DevId, pstSubDevRes);
            if (u8AtomCnt >= 50)
            {
                u8AtomCnt = 0;
                DBG_WRN(836, "group%d Dev %d port %d try 50 not return %d buffer\n", groupId, devIdPerGroup, PortId,
                        CamOsAtomicRead(&pstSubPortRes->stAtomTask));
            }
            else
            {
                u8AtomCnt++;
                CamOsMsSleep(20);
            }
        }

        pstSubPortDbgInfo->u16PortFps  = 0;
        pstSubPortDbgInfo->u16FloatFps = 0;
        memset(pstSubPortRes->stDropFrameInfo, 0, sizeof(pstSubPortRes->stDropFrameInfo));
        memset(&pstSubPortRes->stMhalFrameInfoSave, 0, sizeof(MHal_VIF_FrameInfo_t));

        if (!CAM_OS_LIST_EMPTY(&pstSubPortRes->stBufferListHead))
        {
            struct CamOsListHead_t *pos = NULL;
            struct CamOsListHead_t *n   = NULL;

            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstSubPortRes->stBufferListHead)
            {
                MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);

                if (pstVifBufferInfo)
                {
                    if (pstVifBufferInfo->bSkipFrame != TRUE)
                    {
                        DBG_WRN(864, "group%d Dev %d port %d disable, still have buffer:0x%x\n", groupId, devIdPerGroup, PortId,
                                pstVifBufferInfo->phyAddr[0]);
                    }
                    CAM_OS_LIST_DEL(&pstVifBufferInfo->stBufferListNode);
                    CamOsMemCacheFree(&pstSubDevRes->stDevCachePool, pstVifBufferInfo);
                }
            }
        }
    }

    return MI_SUCCESS;
}

static inline void _MI_VIF_IMPL_DeInitAllGroupDevPort(void)
{
    MI_VIF_PORT  u32VifPort = 0;
    MI_VIF_DEV   u32VifDev  = 0;
    MI_VIF_GROUP groupId    = 0;

    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];

        if (!pstGroupRes->bCreate)
        {
            continue;
        }

        for (u32VifDev = MI_VIF_MAX_DEV_PER_GROUP; u32VifDev > 0; u32VifDev--)
        {
            MI_VIF_IMPL_DevRes_t *pstDevRes         = &pstGroupRes->stDevRes[u32VifDev - 1];
            MI_U32                u32VifModuleDevId = groupId * MI_VIF_MAX_DEV_PER_GROUP + u32VifDev - 1;

            if (!pstDevRes->bEnable)
            {
                continue;
            }

            for (u32VifPort = 0; u32VifPort < MI_VIF_MAX_PORT_NUM; u32VifPort++)
            {
                MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32VifPort];
                MI_SYS_ChnPort_t       stSrcChnPort;

                if (!pstPortRes->bEnable)
                {
                    continue;
                }
                stSrcChnPort.eModId    = E_MI_MODULE_ID_VIF;
                stSrcChnPort.u32DevId  = u32VifModuleDevId;
                stSrcChnPort.u32ChnId  = 0;
                stSrcChnPort.u32PortId = u32VifPort;
                mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                MI_VIF_IMPL_DisableOutputPort(u32VifModuleDevId, u32VifPort);
            }
            MI_VIF_IMPL_DisableDev(u32VifModuleDevId);
        }
        MI_VIF_IMPL_DestroyDevGroup(groupId, FALSE);
    }
}

MI_S32 MI_VIF_IMPL_Insmod(void)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_Init(void)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_ModRes_t        *pstVifModuleRes  = NULL;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = NULL;

    if (g_pstVifModRes == NULL)
    {
        g_pstVifModRes = CamOsMemAlloc(sizeof(MI_VIF_IMPL_ModRes_t));
        if (g_pstVifModRes == NULL)
        {
            DBG_ERR(951, "g_pstVifModRes alloc fail \n");
            return 0x86;
        }
    }

    pstVifModuleRes = g_pstVifModRes;
    DBG_ENTER(956, "");
    mi_sys_RecodeTimeStamp(958, "MI_VIF_IMPL_Init");

    if (pstVifModuleRes->u8InitCnt++)
    {
        DBG_WRN(961, "MI_VIF already Inited, return ok !\n");
        return MI_SUCCESS;
    }

    memset(pstVifModuleRes->stPipeAttr, 0, sizeof(pstVifModuleRes->stPipeAttr));
    CamOsMutexInit(&pstVifModuleRes->stMutex);
    pstVifModuleRes->eCurrChipIdx    = mi_sys_GetPlatFormIdx();
    pstVifModuleRes->u32ChipRevision = CamOsChipRevision();
    CamOsPrintf("vif chipidx %d, version %d \n", pstVifModuleRes->eCurrChipIdx, pstVifModuleRes->u32ChipRevision);

    _MI_VIF_IMPL_PipeParamInit();

    DBG_ENTER(975, "MHal_VIF_Init\n");
    if (MHal_VIF_Init() != MHAL_SUCCESS)
    {
        DBG_ERR(978, "MHalVifInit failed!\n");
        MI_VIF_BUGON(979, TRUE);
        return E_MI_ERR_FAILED;
    }

    DBG_ENTER(984, "MHal_VIF_RegisterGetPtsCallback\n");
    if (MHal_VIF_RegisterGetPtsCallback(mi_sys_GetCurPts) != MHAL_SUCCESS)
    {
        DBG_ERR(987, "MHal_VIF_RegisterGetPtsCallback failed!\n");
        return E_MI_ERR_FAILED;
    }

    MI_VIF_MODPARAM_Init();
    pstModuleCtlAttr                   = g_pstVifModRes->pstModuleCtlAttr;
    pstModuleCtlAttr->bUseCurrentWrite = g_bUserCurrentWrite;
    CamOsPrintf("bUseCurrentWrite=%d\n", pstModuleCtlAttr->bUseCurrentWrite);
    pstModuleCtlAttr->b5MCaseOccupy = g_b5MCaseOccupy;
    CamOsPrintf("b5MCaseOccupy=%d\n", pstModuleCtlAttr->b5MCaseOccupy);
    CamOsPrintf("g_bDualSnrRealMode=%d\n", g_bDualSnrRealMode);

    return s32Ret;
}

static void _MI_VIF_IMPL_UnRegisterAllCallback(void)
{
    MI_VIF_DEV                DevId      = 0;
    MI_U32                    u32PipeId  = 0;
    MHal_VIF_FrameEventType_e eEventType = E_VIF_FRAME_EVENT_MAX;

    for (DevId = 0; DevId < MI_VIF_MAX_DEV_NUM; DevId++)
    {
        MHal_VIF_RegisterEventCallback(DevId, E_VIF_EVENT_FRAME_START, NULL, 0, NULL);
        MHal_VIF_RegisterEventCallback(DevId, E_VIF_EVENT_FIFO_FULL, NULL, 0, NULL);
    }

    for (u32PipeId = 0; u32PipeId < MI_VIF_MAX_PIPE_NUM; u32PipeId++)
    {
        for (eEventType = E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE; eEventType < E_VIF_FRAME_EVENT_MAX; eEventType++)
        {
            MHal_VIF_RegisterFrameEventCallback(u32PipeId, 0, eEventType, NULL, 0, NULL);
        }
    }
}

MI_S32 MI_VIF_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(1015, "");
    if (g_pstVifModRes->u8InitCnt == 0)
    {
        DBG_WRN(1019, "already DeInit\n");
        return s32Ret;
    }

    if (--g_pstVifModRes->u8InitCnt)
    {
        DBG_WRN(1025, "have another bin connect MI_VIF not Deinit\n");
        return s32Ret;
    }

    _MI_VIF_IMPL_DeInitAllGroupDevPort();
    _MI_VIF_IMPL_UnRegisterAllCallback();

    DBG_ENTER(1031, "MHal_VIF_Deinit");
    if (MHal_VIF_Deinit() != MHAL_SUCCESS)
    {
        DBG_ERR(1034, "MHal_VIF_Deinit failed!\n");
        MI_VIF_BUGON(1035, TRUE);
    }

    CamOsMutexDestroy(&g_pstVifModRes->stMutex);
    MI_VIF_MODPARAM_ModuleCtlDeInit();
    CamOsMemRelease(g_pstVifModRes);
    g_pstVifModRes = NULL;

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_LockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    pstDevInfo->stDevMutexInfo[0].s8DownFunction = pstDevInfo->stDevMutexInfo[1].s8DownFunction;
    pstDevInfo->stDevMutexInfo[0].u32DownLine    = pstDevInfo->stDevMutexInfo[1].u32DownLine;
    pstDevInfo->stDevMutexInfo[0].u64DownTime    = pstDevInfo->stDevMutexInfo[1].u64DownTime;
    pstDevInfo->stDevMutexInfo[1].s8DownFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32DownLine    = 1055;
    MI_VIF_GET_TIME_US(pstDevInfo->stDevMutexInfo[1].u64DownTime);

    CamOsRwsemDownWrite(&pstDevInfo->stDevMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_UnLockDev(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    pstDevInfo->stDevMutexInfo[0].s8UpFunction = pstDevInfo->stDevMutexInfo[1].s8UpFunction;
    pstDevInfo->stDevMutexInfo[0].u32UpLine    = pstDevInfo->stDevMutexInfo[1].u32UpLine;
    pstDevInfo->stDevMutexInfo[0].u64UpTime    = pstDevInfo->stDevMutexInfo[1].u64UpTime;
    pstDevInfo->stDevMutexInfo[1].s8UpFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32UpLine    = 1068;
    MI_VIF_GET_TIME_US(pstDevInfo->stDevMutexInfo[1].u64UpTime);

    CamOsRwsemUpWrite(&pstDevInfo->stDevMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_CreateDevGroup(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_IMPL_GroupRes_t      *pstGroupRes = NULL;
    MI_VIF_IMPL_DevRes_t        *pstDevRes   = NULL;
    MI_VIF_DEV                   u32DevId    = 0;
    MI_S32                       s32Ret      = MI_SUCCESS;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    MI_VIF_CHECK_POINTER(1086, pstGroupAttr);
    DBG_ENTER(1087, "groupid %d, intfmode %d workmode %d, hdrtype %d, clkedge %d, Mclk %d groupmask %d ", GroupId, pstGroupAttr->eIntfMode,
              pstGroupAttr->eWorkMode, pstGroupAttr->eHDRType, pstGroupAttr->eClkEdge, pstGroupAttr->eMclk, pstGroupAttr->u32GroupStitchMask);

    if (pstGroupAttr->u32GroupStitchMask == 0)
    {
        pstGroupAttr->u32GroupStitchMask = 1 << GroupId;
    }

    s32Ret = MI_VIF_CHECK_GroupAttr(pstGroupAttr, GroupId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1099, "groupid %d, check groupattr fail", GroupId);
        goto EXIT;
    }

    pstGroupRes                                 = &g_pstVifModRes->stGroupRes[GroupId];
    pstGroupRes->stGroupAttr.u32GroupStitchMask = pstGroupAttr->u32GroupStitchMask;
    if (GroupId < MI_VIF_MAX_GROUP_NUM && pstGroupRes->bCreate == TRUE)
    {
        DBG_WRN(1108, "group %d, have create \n", GroupId);
        goto EXIT;
    }

    _MI_VIF_IMPL_DevParamInit(pstGroupAttr, GroupId);
    _MI_VIF_IMPL_PortParamInit(GroupId);

    for (u32DevId = 0; u32DevId < MI_VIF_MAX_DEV_PER_GROUP; u32DevId++)
    {
        mi_sys_ModuleDevInfo_t *pstModInfo     = NULL;
        MI_U32                  u32ModuleDevId = GroupId * MI_VIF_MAX_DEV_PER_GROUP + u32DevId;

        pstDevRes  = &pstGroupRes->stDevRes[u32DevId];
        pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
        if (pstModInfo == NULL)
        {
            DBG_ERR(1126, "Group %d, dev %d alloc sys moduleinfo fail \n", GroupId, u32DevId);
            s32Ret = MI_ERR_VIF_NOMEM;
            goto UNREGISTER;
        }

        memset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
        pstModInfo->eModuleId                                        = E_MI_MODULE_ID_VIF;
        pstModInfo->u32DevId                                         = u32ModuleDevId;
        pstModInfo->u32DevOutputPortNum                              = MI_VIF_MAX_PORT_NUM;
        pstModInfo->u32DevChnNum                                     = 1;
        pstModInfo->u32DevPassNum                                    = 1;
        pstModInfo->astDevPassOps[0].OnPrepareAsyncOutputTaskMetaInfo = MI_VIF_PASS_OnPrepareAsyncOutputTaskMetaInfo;
        pstModInfo->astDevPassOps[0].EnqueueAsyncOutputTask          = MI_VIF_PASS_EnqueueOutputTaskDev;
        pstModInfo->astDevPassOps[0].BarrierAsyncOutputTask          = MI_VIF_PASS_BarrierOutputTaskDev;
        pstModInfo->astDevPassOps[0].CheckOutputTaskStatus           = MI_VIF_PASS_CheckOutputTaskStatusDev;
        pstModInfo->astDevPassOps[0].DequeueOutputTask               = MI_VIF_PASS_DequeueOutputTaskDev;
        pstModInfo->astDevPassOps[0].OnPollingAsyncOutputTaskConfig  = MI_VIF_PASS_OnPollingAsyncOutputTaskConfigDev;
        pstModInfo->astDevPassOps[0].OnGetOutputPortBindCapability   = MI_VIF_PASS_OnGetOutputPortBindCapability;
        pstModInfo->astDevPassOps[0].OnBindInputPort                 = MI_VIF_PASS_OnBindInputPort;
        pstModInfo->astDevPassOps[0].OnUnBindInputPortPost           = MI_VIF_PASS_OnUnBindInputPort;
        pstModInfo->astDevPassOps[0].OnBindOutputPort                = MI_VIF_PASS_OnBindOutputPort;
        pstModInfo->astDevPassOps[0].OnUnBindOutputPortPost          = MI_VIF_PASS_OnUnBindOutputPort;
        pstModInfo->u32ThreadPriority                                = g_pstVifModRes->pstModuleCtlAttr->u32threadPriority;
        pstModInfo->u16CpuMaskAffinity                               = g_pstVifModRes->pstModuleCtlAttr->u32CpuMaskAffinity;

        stModuleProcfsOps.OnDumpDevAttr       = MI_VIF_DEBUG_OnDumpDevAttr;
        stModuleProcfsOps.OnDumpChannelAttr   = MI_VIF_DEBUG_OnDumpChannelAttr;
        stModuleProcfsOps.OnDumpInputPortAttr = MI_VIF_DEBUG_OnDumpInputPortAttr;
        stModuleProcfsOps.OnDumpOutPortAttr   = MI_VIF_DEBUG_OnDumpOutPortAttr;
        stModuleProcfsOps.OnExecCmd           = MI_VIF_DEBUG_ProcOnExecCmd;
        stModuleProcfsOps.OnHelp              = MI_VIF_DEBUG_OnHelp;

        pstDevRes->hMiDev = mi_sys_RegisterDev(pstModInfo, pstDevRes, &stModuleProcfsOps,
                                               MI_SYS_Proc_CommonRealGetSelfDir(MI_DEVICE_GetSelfDir_vif()));
        if (pstDevRes->hMiDev == NULL)
        {
            DBG_ERR(1176, "register dev%d Fail\n", u32DevId);
            CamOsMemRelease(pstModInfo);
            s32Ret = MI_ERR_VIF_SYS_NOTREADY;
            goto UNREGISTER;
        }
        else if (g_pstVifModRes->pstModuleCtlAttr->bSupportIrq == FALSE)
        {
            pstDevRes->bUseTimer = TRUE;
        }
        CamOsMemRelease(pstModInfo);
    }

    s32Ret = MI_VIF_DRVCFG_GroupSetConfig(pstGroupAttr, GroupId);
    if (s32Ret != MI_SUCCESS)
    {
        goto UNREGISTER;
    }

    s32Ret = MI_VIF_DRVCFG_GroupEnable(GroupId);
    if (s32Ret != MI_SUCCESS)
    {
        goto UNREGISTER;
    }

    pstGroupRes->u32GroupMapCnt = MI_VIF_TRANS_GroupStitchMaskToGroupNum(pstGroupAttr->u32GroupStitchMask);
    pstGroupRes->u8GroupId      = GroupId;
    pstGroupRes->bCreate        = TRUE;
    pstGroupRes->bEnable        = TRUE;
    memcpy(&pstGroupRes->stGroupAttr, pstGroupAttr, sizeof(MI_VIF_GroupAttr_t));
    goto EXIT;

UNREGISTER:
    for (u32DevId = 0; u32DevId < MI_VIF_MAX_DEV_PER_GROUP; u32DevId++)
    {
        pstDevRes = &pstGroupRes->stDevRes[u32DevId];
        if (pstDevRes->hMiDev)
        {
            mi_sys_UnRegisterDev(pstDevRes->hMiDev);
            pstDevRes->hMiDev = NULL;
        }
    }

EXIT:
    DBG_EXIT_OK(1216, "");
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DestroyDevGroup(MI_VIF_GROUP GroupId, MI_BOOL bForce)
{
    MI_S32                  s32Ret            = MI_SUCCESS;
    MI_VIF_DEV              u32DevId          = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes       = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes         = NULL;
    MI_U8                   groupId           = 0;
    MI_U32                  u32VifModuleDevId = 0;
    MI_VIF_PORT             u32VifPort        = 0;

    DBG_ENTER(1231, "group id %d \n", GroupId);
    pstGroupRes = &g_pstVifModRes->stGroupRes[GroupId];

    if (bForce == TRUE)
    {
        for (u32DevId = 0; u32DevId < MI_VIF_MAX_DEV_PER_GROUP; u32DevId++)
        {
            pstDevRes         = &pstGroupRes->stDevRes[u32DevId];
            u32VifModuleDevId = GroupId * MI_VIF_MAX_DEV_PER_GROUP + u32DevId;
            if (pstDevRes->bEnable != TRUE)
            {
                continue;
            }

            for (u32VifPort = 0; u32VifPort < MI_VIF_MAX_PORT_NUM; u32VifPort++)
            {
                MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32VifPort];
                MI_SYS_ChnPort_t       stSrcChnPort;

                if (!pstPortRes->bEnable)
                {
                    continue;
                }
                stSrcChnPort.eModId    = E_MI_MODULE_ID_VIF;
                stSrcChnPort.u32DevId  = u32VifModuleDevId;
                stSrcChnPort.u32ChnId  = 0;
                stSrcChnPort.u32PortId = u32VifPort;
                mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                MI_VIF_IMPL_DisableOutputPort(u32VifModuleDevId, u32VifPort);
            }
            MI_VIF_IMPL_DisableDev(u32VifModuleDevId);
        }
    }

    s32Ret = MI_VIF_CHECK_DestroyDevGroup(GroupId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1269, "groupid %d, check DestroyDevGroup fail", GroupId);
        return s32Ret;
    }

    if (!pstGroupRes->bCreate)
    {
        DBG_WRN(1275, "group %d, NOT create \n", GroupId);
        return s32Ret;
    }

    s32Ret = MI_VIF_DRVCFG_GroupDisable(GroupId);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];

        if (pstGroupRes->bEnable != TRUE)
        {
            continue;
        }

        for (u32DevId = 0; u32DevId < MI_VIF_MAX_DEV_PER_GROUP; u32DevId++)
        {
            MI_VIF_IMPL_DevRes_t *pstSubDevRes = &pstSubGroupRes->stDevRes[u32DevId];
            MI_U32                u32VifPort   = 0;

            for (u32VifPort = 0; u32VifPort < MI_VIF_MAX_PORT_NUM; u32VifPort++)
            {
                MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[u32VifPort];

                CamOsSpinDeinit(&pstSubDevPortRes->stBufferSpinlock);
            }
            CamOsSpinDeinit(&pstSubDevRes->stSpinlock);
        }
    }

    for (u32DevId = 0; u32DevId < MI_VIF_MAX_DEV_PER_GROUP; u32DevId++)
    {
        MI_U32 u32PipeId = 0;

        pstDevRes = &pstGroupRes->stDevRes[u32DevId];
        u32PipeId = pstDevRes->u32PipeId;
        if (u32PipeId < MI_VIF_MAX_PIPE_NUM)
        {
            MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_pstVifModRes->stPipeAttr[u32PipeId];

            pstPipeAttr->u8VifDevId = MI_VIF_INVALID_DEV_ID;
            pstPipeAttr->bUsed      = FALSE;
            pstDevRes->u32PipeId    = MI_VIF_INVALID_PIPE_ID;
        }

        MI_VIF_CHECK_POINTER(1334, pstDevRes->hMiDev);
        s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1339, "mi_sys_UnRegisterDev dev%d ret%X\n", u32DevId, s32Ret);
        }
        CamOsRwsemDeinit(&pstDevRes->stDevMutex);
        memset(pstDevRes, 0, sizeof(MI_VIF_IMPL_DevRes_t));
        pstDevRes->hMiDev = NULL;
    }

    pstGroupRes->u8GroupId     = 0xff;
    pstGroupRes->bCreate       = FALSE;
    pstGroupRes->bEnable       = FALSE;
    pstGroupRes->eBindSnrPadId = E_MI_VIF_SNRPAD_ID_NA;
    memset(&pstGroupRes->stGroupAttr, 0, sizeof(MI_VIF_GroupAttr_t));
    pstGroupRes->u32GroupMapCnt = 0;

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevGroupAttr(MI_VIF_GROUP GroupId, MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_S32                  s32Ret      = MI_SUCCESS;

    DBG_ENTER(1366, "groupId %d \n", GroupId);
    MI_VIF_CHECK_POINTER(1368, pstGroupAttr);
    if (GroupId >= MI_VIF_MAX_GROUP_NUM || g_pstVifModRes->stGroupRes[GroupId].bCreate != TRUE)
    {
        DBG_ERR(1371, "group %d, no support \n", GroupId);
        return MI_ERR_VIF_INVALID_PARA;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[GroupId];
    memcpy(pstGroupAttr, &pstGroupRes->stGroupAttr, sizeof(MI_VIF_GroupAttr_t));
    DBG_EXIT_OK(1380, "groupid %d, intfmode %d workmode %d, hdrtype %d, clkedge %d, Mclk %d ", GroupId, pstGroupAttr->eIntfMode,
                pstGroupAttr->eWorkMode, pstGroupAttr->eHDRType, pstGroupAttr->eClkEdge, pstGroupAttr->eMclk);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_SetDevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = NULL;
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_S32                  s32Ret        = MI_SUCCESS;
    MI_VIF_DevAttr_t        stDevAttr;

    memset(&stDevAttr, 0, sizeof(MI_VIF_DevAttr_t));
    MI_VIF_CHECK_POINTER(1398, pstDevAttr);
    DBG_ENTER(1399, "dev %d, inputpixel %d, inputrect(%d,%d,%d,%d), H2T1P %d, eField %d\n", DevId, pstDevAttr->eInputPixel,
              pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y, pstDevAttr->stInputRect.u16Width,
              pstDevAttr->stInputRect.u16Height, pstDevAttr->bEnH2T1PMode, pstDevAttr->eField);

    memcpy(&stDevAttr, pstDevAttr, sizeof(MI_VIF_DevAttr_t));
    s32Ret = MI_VIF_CHECK_DevAttr(DevId, &stDevAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1409, "dev %d check devattr fail\n", DevId);
        return s32Ret;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstDevRes->bEnable == TRUE)
    {
        DBG_ERR(1420, "Device is enable status, cannot change DevAttr, need MI_VIF_DisableDevfirst \n");
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTDISABLE;
        goto EXIT;
    }

    if (MI_VIF_DRVCFG_DevSetConfig(DevId, &stDevAttr) != MI_SUCCESS)
    {
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }

    if (MI_VIF_DRVCFG_PatGen(groupId) != MI_SUCCESS)
    {
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32                  u32SubDevId    = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;

        memcpy(&pstSubDevRes->stDevAttr, &stDevAttr, sizeof(MI_VIF_DevAttr_t));
        pstSubDevRes->u8DevId          = u32SubDevId;
        pstSubDevRes->u32FifoBindDevId = u32SubDevId;
    }

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    DBG_EXIT_OK(1453, "");
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes     = NULL;
    MI_VIF_GROUP          groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV            devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_S32                s32Ret        = MI_SUCCESS;

    DBG_ENTER(1463, "dev %d\n", DevId);
    MI_VIF_CHECK_POINTER(1465, pstDevAttr);
    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId) != MI_SUCCESS)
    {
        DBG_ERR(1469, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdPerGroup];
    MI_VIF_IMPL_LockDev(pstDevRes);
    memcpy(pstDevAttr, &pstDevRes->stDevAttr, sizeof(MI_VIF_DevAttr_t));
    DBG_EXIT_OK(1477, "dev %d, inputpixel %d, inputrect(%d,%d,%d,%d), fieldtype %d, H2T1Pmode %d\n", DevId, pstDevAttr->eInputPixel,
                pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y, pstDevAttr->stInputRect.u16Width,
                pstDevAttr->stInputRect.u16Height, pstDevAttr->eField, pstDevAttr->bEnH2T1PMode);
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_EnableDev(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = NULL;
    MI_S32                  s32Ret        = MI_SUCCESS;

    DBG_ENTER(1495, "dev %d\n", DevId);
    s32Ret = MI_VIF_CHECK_EnableDev(DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1500, "DevId %d, check EnableDev fail \n", DevId);
        return s32Ret;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_LockDev(pstDevRes);

    if (MI_VIF_DRVCFG_DevEnable(DevId) != MI_SUCCESS)
    {
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }

    if (_MI_VIF_IMPL_RegisterCallback(DevId) != MI_SUCCESS)
    {
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32                  u32SubDevId    = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;

        if (pstSubDevRes->bEnable == FALSE)
        {
            CamOsMemCacheCreate(&pstSubDevRes->stDevCachePool, "mi_vif_internal_cachep", sizeof(MI_VIF_IMPL_BufferInfo_t), TRUE);
            pstSubDevRes->u8DevId          = u32SubDevId;
            pstSubDevRes->bEnable          = TRUE;
            pstSubDevRes->u32MainDevId     = DevId;
            pstSubDevRes->u32FifoBindDevId = u32SubDevId;
            if (g_bDualSnrRealMode)
            {
                pstSubDevRes->bNeedVifUnmask = TRUE;
            }
        }
    }

    if (pstDevRes->hMiDev == NULL)
    {
        DBG_ERR(1545, "NULL pointer!!!\n");
        s32Ret = MI_ERR_VIF_INVALID_NULL_PTR;
        goto EXIT;
    }
    MI_VIF_BUGON(1546, mi_sys_EnableChannel(pstDevRes->hMiDev, 0) != MI_SUCCESS);

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    DBG_EXIT_OK(1551, "");
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableDev(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP            groupId         = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup   = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes     = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes       = NULL;
    MI_S32                  s32Ret          = MI_SUCCESS;
    MI_BOOL                 bHavePortEnable = FALSE;

    DBG_ENTER(1565, "dev %d\n", DevId);
    s32Ret = MI_VIF_CHECK_DisableDev(DevId, &bHavePortEnable);
    if (s32Ret == MI_VIF_DEV_ALREADY_DISABLE)
    {
        return MI_SUCCESS;
    }
    else if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1576, "DevId %d check DisableDev fail", DevId);
        return s32Ret;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[devIdPerGroup];

    if (bHavePortEnable == TRUE)
    {
        _MI_VIF_IMPL_DisableAllOutputPort(DevId);
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    MI_VIF_DRVCFG_InputMask(DevId, TRUE);

    s32Ret = MI_VIF_DRVCFG_PipeCfg(DevId, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }

    s32Ret = MI_VIF_DRVCFG_DevDisable(DevId);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];

        if (pstSubDevRes->bEnable == TRUE)
        {
            CamOsMemCacheDestroy(&pstSubDevRes->stDevCachePool);
            pstSubDevRes->bEnable = FALSE;
        }
    }

    if (pstDevRes->hMiDev == NULL)
    {
        DBG_ERR(1618, "NULL pointer!!!\n");
        s32Ret = MI_ERR_VIF_INVALID_NULL_PTR;
        goto EXIT;
    }
    MI_VIF_BUGON(1619, mi_sys_DisableChannel(pstDevRes->hMiDev, 0) != MI_SUCCESS);
    DBG_EXIT_OK(1620, "DevId: %d isEnable: %d\n", DevId, pstDevRes->bEnable);

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_SetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_VIF_GROUP            groupId        = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup  = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes    = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes      = NULL;
    MI_VIF_IMPL_PortRes_t  *pstPortRes     = NULL;
    MHalPixelFormat_e       eMhalPixFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
    MHalDataPrecision_e     eMhalDataPrec  = E_MHAL_DATA_PRECISION_MAX;
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_VIF_OutputPortAttr_t stOutPutPortAttr;

    memset(&stOutPutPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));
    MI_VIF_CHECK_POINTER(1642, pstAttr);
    DBG_ENTER(1644, "Dev:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),pixel %d,framerate %d, compress:%d\n", DevId, PortId,
              pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width, pstAttr->stCapRect.u16Height,
              pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height, pstAttr->ePixFormat, pstAttr->eFrameRate, pstAttr->eCompressMode);

    memcpy(&stOutPutPortAttr, pstAttr, sizeof(MI_VIF_OutputPortAttr_t));
    s32Ret = MI_VIF_CHECK_PortAttr(DevId, PortId, &stOutPutPortAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1656, "devid %d port %d check portattr fail", DevId, PortId);
        return s32Ret;
    }

    pstGroupRes            = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes              = &pstGroupRes->stDevRes[devIdPerGroup];
    pstPortRes             = &pstDevRes->stPortRes[PortId];
    pstPortRes->eUserPixel = pstAttr->ePixFormat;

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (!pstDevRes->bEnable)
    {
        DBG_ERR(1670, "dev %d not enabled!\n", DevId);
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
        goto EXIT;
    }

    if (pstPortRes->bEnable == TRUE)
    {
        DBG_ERR(1677, "Port is enable status, cannot change PortAttr, need MI_VIF_DisableOutputPort first \n");
        s32Ret = MI_ERR_VIF_FAILED_PORTNOTDISABLE;
        goto EXIT;
    }

    if (MI_VIF_TRANS_PixelFormatToMhal(stOutPutPortAttr.ePixFormat, &eMhalPixFormat, &eMhalDataPrec) != MI_SUCCESS)
    {
        DBG_ERR(1684, "output pixel %d convert to mhal pixel failed!!\n", stOutPutPortAttr.ePixFormat);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        goto EXIT;
    }

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes     = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t  *pstSubDevPortRes = &pstSubDevRes->stPortRes[PortId];

        memcpy(&pstSubDevPortRes->stOrgOutputPortAttr, &stOutPutPortAttr, sizeof(MI_VIF_OutputPortAttr_t));
        pstSubDevPortRes->eMhalPixFormat = eMhalPixFormat;
        pstSubDevPortRes->eMhalDataPrec  = eMhalDataPrec;
        pstSubDevPortRes->u8PortId       = PortId;
    }

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    DBG_EXIT_OK(1705, "");
    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetOutputPortAttr(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = NULL;
    MI_VIF_IMPL_PortRes_t  *pstPortRes    = NULL;
    MI_S32                  s32Ret        = MI_SUCCESS;

    DBG_ENTER(1719, "Dev:%d,Port:%d\n", DevId, PortId);
    MI_VIF_CHECK_POINTER(1721, pstAttr);
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(DevId, PortId) != MI_SUCCESS)
    {
        DBG_ERR(1724, "DevId %d, PortId %d no support \n", DevId, PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[devIdPerGroup];
    pstPortRes  = &pstDevRes->stPortRes[PortId];

    MI_VIF_IMPL_LockDev(pstDevRes);
    memcpy(pstAttr, &pstPortRes->stOrgOutputPortAttr, sizeof(MI_VIF_OutputPortAttr_t));
    pstAttr->ePixFormat = pstPortRes->eUserPixel;
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    DBG_EXIT_OK(1736, "Dev:%d,Port:%d,cap(%d,%d,%d,%d),destsize(%d,%d),pixel %d,framerate %d, compress %d\n", DevId, PortId,
                pstAttr->stCapRect.u16X, pstAttr->stCapRect.u16Y, pstAttr->stCapRect.u16Width, pstAttr->stCapRect.u16Height,
                pstAttr->stDestSize.u16Width, pstAttr->stDestSize.u16Height, pstAttr->ePixFormat, pstAttr->eFrameRate, pstAttr->eCompressMode);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_GROUP                 groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV                   devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t      *pstGroupRes   = NULL;
    MI_VIF_IMPL_DevRes_t        *pstDevRes     = NULL;
    MI_VIF_IMPL_PortRes_t       *pstPortRes    = NULL;
    MI_S32                       s32Ret        = MI_SUCCESS;
    MI_SYS_FrameBufExtraConfig_t stPortExtAlignCfg;

    memset(&stPortExtAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    DBG_ENTER(1755, "Dev:%d,Port:%d\n", DevId, PortId);
    s32Ret = MI_VIF_CHECK_EnableOutputPort(DevId, PortId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1760, "DevId %d, PortId %d check EnableOutputPort fail \n", DevId, PortId);
        return s32Ret;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[devIdPerGroup];
    pstPortRes  = &pstDevRes->stPortRes[PortId];

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstPortRes->bEnable == TRUE)
    {
        DBG_WRN(1772, "Dev %d, port %d have enable \n", DevId, PortId);
        goto EXIT;
    }

    if (pstDevRes->hMiDev == NULL)
    {
        DBG_ERR(1777, "NULL pointer!!!\n");
        s32Ret = MI_ERR_VIF_INVALID_NULL_PTR;
        goto EXIT;
    }
    MI_VIF_BUGON(1778, mi_sys_EnableOutputPort(pstDevRes->hMiDev, 0, 0, PortId) != MI_SUCCESS);

    stPortExtAlignCfg.u16BufHAlignment     = 16;
    stPortExtAlignCfg.u16BufVAlignment     = 2;
    stPortExtAlignCfg.u16BufChromaAlignment = 1;
    stPortExtAlignCfg.bClearPadding        = FALSE;
    mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, 0, 0, PortId, &stPortExtAlignCfg);

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes     = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t  *pstSubDevPortRes = &pstSubDevRes->stPortRes[PortId];

        CAM_OS_INIT_LIST_HEAD(&pstSubDevPortRes->stBufferListHead);
        CamOsAtomicSet(&pstSubDevPortRes->stAtomTask, 0);
        pstSubDevPortRes->bEnable = TRUE;
    }

    _MI_VIF_IMPL_WakeUpSys(DevId, pstDevRes);

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    DBG_EXIT_OK(1802, "");
    return s32Ret;
}

static inline MI_S32 _MI_VIF_IMPL_DisableAllOutputPort(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP            groupId         = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup   = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes     = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes       = NULL;
    MI_S32                  s32Ret          = MI_SUCCESS;
    MI_VIF_PORT             portId          = 0;
    MI_BOOL                 bAllPortDisable = TRUE;

    DBG_ENTER(1817, "Dev%d, disable all port \n", DevId);
    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId) != MI_SUCCESS)
    {
        DBG_ERR(1821, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_CHECK_AllPortbEn(DevId, FALSE, &bAllPortDisable);
    if (!pstGroupRes->bEnable || !pstDevRes->bEnable || bAllPortDisable == TRUE)
    {
        DBG_WRN(1832, "Group %d isEnable %d ,devIdPerGroup %d isEnable %d, isAllPortDisable %d\n", groupId, pstGroupRes->bEnable,
                devIdPerGroup, pstDevRes->bEnable, bAllPortDisable);
        return MI_SUCCESS;
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];

        if (MHal_VIF_InputMask(pstSubDevRes->u8DevId, TRUE) != MHAL_SUCCESS)
        {
            DBG_WRN(1846, "VIF Dev %d, mask fail \n", pstSubDevRes->u8DevId);
        }

        for (portId = 0; portId < MI_VIF_MAX_PORT_NUM; portId++)
        {
            MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[portId];

            if (pstSubDevPortRes->bEnable)
            {
                MI_U32 u32PipeId = pstSubDevRes->u32PipeId;

                pstSubDevPortRes->bEnable = FALSE;
                if (u32PipeId < MI_VIF_MAX_PIPE_NUM)
                {
                    MI_VIF_IMPL_PipeAttr_t *pstPipeAttr    = &g_pstVifModRes->stPipeAttr[u32PipeId];
                    MHal_VIF_PortCfg_t     *pstPipePortCfg = &pstPipeAttr->stPipePortCfg[portId];

                    if (pstPipePortCfg->u32Port_EN == TRUE)
                    {
                        pstPipePortCfg->u32Port_EN = FALSE;
                        if (MHal_VIF_PortSetConfig(u32PipeId, portId, pstPipePortCfg) != MHAL_SUCCESS)
                        {
                            DBG_ERR(1874, "PipeId%u portId%u MHal_VIF_PortSetConfig failed!\n", u32PipeId, portId);
                            MI_VIF_BUGON(1875, TRUE);
                        }
                    }
                }
                else
                {
                    DBG_WRN(1883, "dev %d pipe %d, over range max %d, not pipeport disable\n", DevId, u32PipeId, MI_VIF_MAX_PIPE_NUM);
                }
            }
        }
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    for (portId = 0; portId < MI_VIF_MAX_PORT_NUM; portId++)
    {
        _MI_VIF_IMPL_WaitPortAllFrameDone(DevId, portId);
        MI_VIF_CHECK_POINTER(1897, pstDevRes->hMiDev);
        MI_VIF_BUGON(1898, mi_sys_DisableOutputPort(pstDevRes->hMiDev, 0, 0, portId) != MI_SUCCESS);
    }
    DBG_EXIT_OK(1901, "");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_DisableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = NULL;
    MI_VIF_IMPL_PortRes_t  *pstPortRes    = NULL;
    MI_S32                  s32Ret        = MI_SUCCESS;

    DBG_ENTER(1914, "Dev%d, port %d \n", DevId, PortId);
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(DevId, PortId) != MI_SUCCESS)
    {
        DBG_ERR(1918, "DevId %d, PortId %d no support \n", DevId, PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[devIdPerGroup];
    pstPortRes  = &pstDevRes->stPortRes[PortId];
    if (!pstGroupRes->bEnable || !pstDevRes->bEnable || !pstPortRes->bEnable)
    {
        DBG_WRN(1928, "Group %d isEnable %d ,devIdPerGroup %d isEnable %d,PortId %d isEnable=%d\n", groupId, pstGroupRes->bEnable,
                devIdPerGroup, pstDevRes->bEnable, PortId, pstPortRes->bEnable);
        return MI_SUCCESS;
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (MI_VIF_DRVCFG_PortCfg(DevId, PortId, FALSE) != MI_SUCCESS)
    {
        goto EXIT;
    }

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes     = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t  *pstSubDevPortRes = &pstSubDevRes->stPortRes[PortId];
        MI_BOOL                 bAllPortDisable  = FALSE;

        pstSubDevPortRes->bEnable = FALSE;
        MI_VIF_CHECK_AllPortbEn(pstSubDevRes->u8DevId, FALSE, &bAllPortDisable);
        if (bAllPortDisable == TRUE)
        {
            pstSubDevRes->bNeedVifUnmask = FALSE;
        }
        else
        {
            pstSubDevRes->bNeedVifUnmask = TRUE;
        }
        pstSubDevPortRes->u8LastPhylayoutType = 0xff;
    }

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    _MI_VIF_IMPL_WaitPortAllFrameDone(DevId, PortId);
    MI_VIF_CHECK_POINTER(1968, pstDevRes->hMiDev);
    MI_VIF_BUGON(1969, mi_sys_DisableOutputPort(pstDevRes->hMiDev, 0, 0, PortId) != MI_SUCCESS);
    DBG_EXIT_OK(1971, "");

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_Query(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_DevPortStat_t *pstStat)
{
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = NULL;
    MI_VIF_IMPL_PortRes_t  *pstPortRes    = NULL;
    MI_S32                  s32Ret        = MI_SUCCESS;
    MHal_VIF_PortStat_t     stMhalPortStat;

    memset(&stMhalPortStat, 0, sizeof(MHal_VIF_PortStat_t));
    MI_VIF_CHECK_POINTER(1986, pstStat);
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(DevId, PortId) != MI_SUCCESS)
    {
        DBG_ERR(1989, "DevId %d, PortId %d no support \n", DevId, PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[devIdPerGroup];
    pstPortRes  = &pstDevRes->stPortRes[PortId];
    if (!pstDevRes->bEnable || !pstPortRes->bEnable)
    {
        DBG_ERR(1999, "Dev %d, port %d not enable \n", DevId, PortId);
        return s32Ret;
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    pstStat->bEnable      = pstPortRes->bEnable;
    pstStat->u32FrameRate = pstPortRes->stPortDbgInfo.u16PortFps;
    pstStat->u32IntCnt    = pstDevRes->u32FramestartNum;
    if (pstDevRes->u32PipeId < MI_VIF_MAX_PIPE_NUM)
    {
        s32Ret = MI_VIF_DRVCFG_PortStatQuery(pstDevRes->u32PipeId, PortId, &stMhalPortStat);
        if (s32Ret == MI_SUCCESS)
        {
            pstStat->u32LostInt   = stMhalPortStat.nDropFrameCnt;
            pstStat->u32VbFail    = stMhalPortStat.u32VbFail;
            pstStat->u32PicWidth  = stMhalPortStat.nReceiveWidth;
            pstStat->u32PicHeight = stMhalPortStat.nReceiveHeight;
        }
        else
        {
            pstStat->u32LostInt   = 0;
            pstStat->u32VbFail    = 0;
            pstStat->u32PicWidth  = 0;
            pstStat->u32PicHeight = 0;
            DBG_ERR(2029, "pipe%d port %d get vbfail lostin cnt err \n", pstDevRes->u32PipeId, PortId);
        }
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return s32Ret;
}

MI_S32 MI_VIF_IMPL_GetDevStatus(MI_VIF_DEV DevId, MI_VIF_DevStatus_t *pstVifDevStatus)
{
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MHal_VIFDev2SnrPadMux_t stMhalVifDev2SnrPadMux;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes   = NULL;
    MI_S32                  s32Ret      = MI_SUCCESS;

    DBG_ENTER(2049, "Devid %d\n", DevId);
    MI_VIF_CHECK_POINTER(2051, pstVifDevStatus);
    if (MI_VIF_CHECK_DevIdVaild(DevId) != MI_SUCCESS)
    {
        DBG_ERR(2055, "dev %d check DevId valid fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    memset(pstVifDevStatus, 0, sizeof(MI_VIF_DevStatus_t));
    MHal_VIF_GetVIFDev2SensorPadMux(groupId, &stMhalVifDev2SnrPadMux);
    pstGroupRes                    = &g_pstVifModRes->stGroupRes[groupId];
    pstDevRes                      = &pstGroupRes->stDevRes[devIdPerGroup];
    pstVifDevStatus->GroupId       = groupId;
    pstVifDevStatus->eSensorPadID  = (MI_VIF_SNRPad_e)stMhalVifDev2SnrPadMux.eSnrPad;
    pstVifDevStatus->u32PlaneID    = stMhalVifDev2SnrPadMux.nPlaneId[devIdPerGroup];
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
            MI_VIF_GROUP            groupId        = devId / MI_VIF_MAX_DEV_PER_GROUP;
            MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];

            if (MHal_VIF_GetVIFDev2SensorPadMux(groupId, &stMhalVifDev2SnrPadMux) != MHAL_SUCCESS)
            {
                DBG_ERR(2084, "GroupId%u MHal_VIF_GetVIFDev2SensorPadMux failed!\n", groupId);
                s32Ret = E_MI_ERR_FAILED;
            }

            if (pstVifDevStatus->eSensorPadID == (MI_VIF_SNRPad_e)stMhalVifDev2SnrPadMux.eSnrPad
                && pstSubGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
            {
                pstVifDevStatus->bDevEn = TRUE;
                break;
            }
        }
    }

    DBG_EXIT_OK(2099, "Devid %d, sensorPadId %d, planeid %d\n", DevId, pstVifDevStatus->eSensorPadID, pstVifDevStatus->u32PlaneID);

    return s32Ret;
}

inline MI_S32 MI_VIF_IMPL_CallBackTaskRegister(MI_VIF_DEV DevId, MI_VIF_IMPL_InternalCallBackParam_t *pstCallBackParam)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_IMPL_CallBackTaskUnRegister(MI_VIF_DEV DevId, MI_VIF_IMPL_InternalCallBackParam_t *pCallBackParam)
{
    return MI_SUCCESS;
}
