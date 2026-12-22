#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/sched.h>
#include <asm/neon.h>

#include "mi_sys_internal.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_fs_wrapper.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_bin_cfg.h"
#include "mhal_ldc.h"
#include "mi_mve.h"
#include "mi_eptz_linux.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_print.h"
#include "mi_ldc_impl.h"
#include "mi_ldc_eptz.h"

#define MI_LDC_IS_KERNEL_ADDR(addr) ((unsigned long)(addr) >= 0xC0000000)
#define MI_LDC_ABS_DIFF(a, b) ((a) > (b) ? (a) - (b) : (b) - (a))

#define LDC_GET_TIME_US(u64Time)                                                    \
    do                                                                              \
    {                                                                               \
        CamOsTimespec_t stTime1;                                                    \
        CamOsGetMonotonicTime(&stTime1);                                            \
        u64Time = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;        \
    } while (0)

static inline MHAL_LDC_IMG_FMT_E _MI_LDC_IMPL_ConvertSysFmt2HalFmt(MI_SYS_PixelFormat_e sysFmt);
static inline MHAL_LDC_WDMA_FMT_E _MI_LDC_IMPL_ConvertSysFmt2WdmaFmt(MI_SYS_PixelFormat_e sysFmt);
static inline char *_MI_LDC_IMPL_TransLdcMode2Str(MI_S32 mode);
static inline char *SCORE2CHAR(MI_LDC_IMPL_ViewResScore_e eScore);
static inline MI_LDC_IMPL_DevInfo_t *_MI_LDC_IMPL_GetLdcDevInfo(MI_U32 u32DevId, void *UserData);
static inline MI_LDC_IMPL_ChnInfo_t *_MI_LDC_IMPL_GetLdcChnInfo(MI_U32 u32DevId, MI_U32 u32ChnId);
MI_S32 MI_LDC_IMPL_Memcpy(void *pdst, void *psrc, MI_U32 u32Length, MI_BOOL bIsPhy);
inline MI_S32 MI_LDC_IMPL_FlushCache(void *pVirtAddr, MI_U32 u32Size);
inline void *MI_LDC_IMPL_Vmap(MI_PHY PhyAddr, MI_U32 u32Size, MS_BOOL bCache);
inline void MI_LDC_IMPL_UnVmap(void *pVirtAddr, MI_U32 u32Size);
static inline long unsigned int mi_ldc_time_diff(long unsigned int start, long unsigned int end);
static inline void _MI_LDC_IMPL_DebugGetBufCnt(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
static inline MI_S32 _MI_LDC_IMPL_InvalidViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewInfo_t *pstLdcViewInfo);
static inline MI_S32 _MI_LDC_IMPL_UpdateViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewInfo_t *pstLdcViewInfo, MI_LDC_BIN_Config_t *pVirViewBinAddr, MI_PHY phyViewBinAddr, MI_U32 u32ConfigSize);
static MI_S32 _MI_LDC_IMPL_InValidateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes);
static inline MI_S32 _MI_LDC_IMPL_InvalidateAllViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);
static inline MI_U32 _MI_LDC_IMPL_SetChannelViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes);
static MI_S32 _MI_LDC_IMPL_UpdateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstCfg, MI_U32 u32CfgNum, MI_BOOL bWorkRes);
MI_MVE_RET Init_Alpha_Map(MVE_HANDLE handle, MVE_SRC_IMAGE_S *input);
static inline MI_S32 _MI_LDC_IMPL_SetBlendingCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U16 u16BlendingWidth, MI_U16 u16BlendingHeight);
static inline MI_U32 _MI_LDC_IMPL_UpdateViewResScore(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64Pts);
static MI_LDC_IMPL_ViewRes_t *_MI_LDC_IMPL_GetAndSetViewResByConfig(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_SYS_WindowRect_t stConfig, MI_U64 u64Pts);
static MI_LDC_IMPL_ViewRes_t *_MI_LDC_IMPL_GetViewResByPts(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64CurPts);
static MI_LDC_IMPL_ViewRes_t *_MI_LDC_IMPL_GetNewViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);
static inline MI_S32 _MI_LDC_IMPL_DisGetMatrix(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U16 *pu16ViewNum, MI_S32 *pzMatrix, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64Pts);
static MI_S32 _MI_LDC_IMPL_HalWdmaSetting(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_BlkTask_t *pstTask, MHAL_LDC_WDMA_FMT_E eWdmaFmt);
static MI_S32 _MI_LDC_IMPL_HalLdcProcess(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_BlkTask_t *pstTask);
static MI_S32 _MI_LDC_IMPL_Process(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64Pts);
MI_S32 MI_LDC_IMPL_ReadFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset);
MI_S32 MI_LDC_IMPL_WriteFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset);
static inline mi_sys_ChnInputTaskInfo_t *_MI_LDC_IMPL_DebugGetInputTask(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask);
static inline MI_S32 _MI_LDC_IMPL_DebugPutInputTask(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_BOOL bDeInit);
static void _MI_LDC_IMPL_DebugWriteTaskFile(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
static void _MI_LDC_IMPL_IsrProc(MI_U32 nIrq, void *data);
static inline MI_U16 _MI_LDC_IMPL_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf);
static inline MI_BOOL _MI_LDC_IMPL_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence);
static inline void _MI_LDC_IMPL_DealWithSideBandMsg(mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
static mi_sys_TaskPrepareRes_e _MI_LDC_IMPL_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_IMPL_EnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_IMPL_CheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_IMPL_DequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_IMPL_CheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueuedvoid, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_AlphaBlending(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_IMPL_ViewRes_t *pstViewRes);
static mi_sys_TaskStatus_e _MI_LDC_IMPL_DequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_BOOL _MI_LDC_IMPL_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData);
static MI_BOOL _MI_LDC_IMPL_NeedCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
MI_S32 MI_LDC_IMPL_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pCfgViraddr, MI_U32 u32ConfigSize);
MI_S32 MI_LDC_IMPL_SetBatchViewConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_IMPL_MmaBuf_t *pstCfg, MI_U32 u32CfgNum);
static MI_S32 _MI_LDC_IMPL_UnSetChnAttr(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstTmpChnAttr);
static inline MI_S32 _MI_LDC_IMPL_TryInitAlgo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr);
static MI_S32 _MI_LDC_IMPL_SetChnAttr(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_ChnAttr_t *pstUsrChnAttr, MI_LDC_ChnParam_t *pstUsrChnParam);
static MI_S32 _MI_LDC_IMPL_StartChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_BOOL bExternal);
MI_S32 MI_LDC_IMPL_StartChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId);
static MI_S32 _MI_LDC_IMPL_StopChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_BOOL bExternal);
MI_S32 MI_LDC_IMPL_StopChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId);
MI_S32 MI_LDC_IMPL_GetInputRect(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_WindowRect_t *pstSrcRect);
static MI_S32 _MI_LDC_IMPL_ProcOnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcOnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcOnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcOnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcDumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcDumpViewTableBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcSetOutputAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcLoopInputBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcSetBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcEisSwitch(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_IgnoreBlk(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData);
static MI_S32 _MI_LDC_IMPL_ProcOnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData);
static inline MI_S32 _MI_LDC_IMPL_UnRegisterSysDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo);
static MI_S32 _MI_LDC_IMPL_RegisterSysDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32DevId);
static MI_S32 _MI_LDC_IMPL_UnRegisterMHalDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo);
static inline MI_S32 _MI_LDC_IMPL_RegisterMHalDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32DevId);
static MI_S32 _MI_LDC_IMPL_CreateDeviceWrap(MI_LDC_DEV devId, MI_BOOL bExternal);
inline MI_S32 MI_LDC_IMPL_CreateDeviceExternal(MI_LDC_DEV devId);
static MI_S32 _MI_LDC_IMPL_DestroyDeviceWrap(MI_LDC_DEV devId, MI_BOOL bExternal);
MI_S32 MI_LDC_IMPL_DestroyDeviceExternal(MI_LDC_DEV devId);
static MI_S32 _MI_LDC_IMPL_CreateChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId);
inline MI_S32 MI_LDC_IMPL_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId);
MI_S32 MI_LDC_IMPL_CreateChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId);
static MI_S32 _MI_LDC_IMPL_DestroyChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId);
MI_S32 MI_LDC_IMPL_DestroyChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId);
static MI_S32 _MI_LDC_IMPL_InitWrap(MI_BOOL bExternal);
MI_S32 MI_LDC_IMPL_InitExternal(void);
static MI_S32 _MI_LDC_IMPL_DeInitWrap(MI_BOOL bExternal);
MI_S32 MI_LDC_IMPL_DeInitExternal(void);

static inline MHAL_LDC_IMG_FMT_E _MI_LDC_IMPL_ConvertSysFmt2HalFmt(MI_SYS_PixelFormat_e sysFmt)
{
    switch (sysFmt)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            return MHAL_LDC_IMG_FMT_YUV420_SEMI_PLANAR;
        default:
            DBG_ERR(287, "invalid ldc pixel format %d \n", sysFmt);
            return MHAL_LDC_IMG_FMT_NUM;
    }
}

static inline MHAL_LDC_WDMA_FMT_E _MI_LDC_IMPL_ConvertSysFmt2WdmaFmt(MI_SYS_PixelFormat_e sysFmt)
{
    switch (sysFmt)
    {
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            return MHAL_LDC_WDMA_FMT_BGRA8888;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            return MHAL_LDC_WDMA_FMT_YUV422_PACK;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            return MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            return MHAL_LDC_WDMA_FMT_ARGB8888;
        default:
            DBG_ERR(305, "invalid ldc pixel format %d \n", sysFmt);
            return MHAL_LDC_WDMA_FMT_NUM;
    }
}

static inline char *_MI_LDC_IMPL_TransLdcMode2Str(MI_S32 mode)
{
    switch (mode)
    {
        case LDC_MODE_4R_CM:
            return "4R_CM";
        case LDC_MODE_4R_WM:
            return "4R_WM";
        case LDC_MODE_1R:
            return "1R";
        case LDC_MODE_2P_CM:
            return "2P_CM";
        case LDC_MODE_1P_CM:
            return "1P_CM";
        case LDC_MODE_1P_WM:
            return "1P_WM";
        case LDC_MODE_1O:
            return "1O";
        case LDC_MODE_1R_WM:
            return "1R_WM";
        case LDC_MODE_2P_DM:
            return "2P_DM";
        case LDC_MODE_RSC:
            return "RSC";
        case LDC_MODE_1P_DM:
            return "1P_DM";
        case LDC_MODE_CYLINDER:
            return "cylinder";
        case LDC_MODE_STITCH:
            return "stitch";
        case LDC_MODE_MAP2BIN:
            return "map2bin";
        case LDC_MODE_ST_STITCH:
            return "st_stitch";
        default:
            return "unknown";
    }
}

static inline char *SCORE2CHAR(MI_LDC_IMPL_ViewResScore_e eScore)
{
    switch (eScore)
    {
        case E_MI_LDC_VIEW_RES_SCORE_1:
            return "score_1";
        case E_MI_LDC_VIEW_RES_SCORE_2:
            return "score_2";
        default:
            return "invalid";
    }
}

static MI_LDC_IMPL_ModRes_t g_stLdcModRes;

MI_SYS_DRV_HANDLE gp_hMiLdcInternalSysHandle;

static MI_U32 g_threadPriority = 70;
module_param_named(thread_priority, g_threadPriority, uint, 0644);
MODULE_PARM_DESC(thread_priority, "set ldc work thread priority");

static MI_U32 g_cmdqBuffSize = 0x60000;
module_param_named(CMDQBUFFSIZE, g_cmdqBuffSize, uint, 0644);
MODULE_PARM_DESC(CMDQBUFFSIZE, "set Ldc cmdq buffer size");

static bool g_bYuyvOutput = FALSE;
module_param_named(yuyv_output, g_bYuyvOutput, bool, 0644);
MODULE_PARM_DESC(yuyv_output, "MI_LDC_SetOutputPortAttr: pixel format 0 selects YUYV output, not the NV12 default");

static inline MI_LDC_IMPL_DevInfo_t *_MI_LDC_IMPL_GetLdcDevInfo(MI_U32 u32DevId, void *UserData)
{
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;
    MI_LDC_IMPL_DevInfo_t *p, *n, *node = NULL;

    if (pstModRes->u32MagicNumber == __MI_LDC_MOD_EXT_MAGIC__)
        u32DevId = 0;
    else if (UserData)
        return (MI_LDC_IMPL_DevInfo_t *)UserData;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &pstModRes->listDevHead, node)
    {
        if (p->u32DevId == u32DevId && p->u32MagicNumber == __MI_LDC_DEV_MAGIC__ && p->bCreated == TRUE)
        {
            node = p;
            break;
        }
    }

    return node;
}

static inline MI_LDC_IMPL_ChnInfo_t *_MI_LDC_IMPL_GetLdcChnInfo(MI_U32 u32DevId, MI_U32 u32ChnId)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(u32DevId, NULL);
    MI_LDC_IMPL_ChnInfo_t *p, *n, *node = NULL;

    if (!pstDevInfo)
        return NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(p, n, &pstDevInfo->listChnHead, node)
    {
        if (p->u32ChnId == u32ChnId && p->u32MagicNumber == __MI_LDC_CHN_MAGIC__ && p->bCreated == TRUE)
        {
            node = p;
            break;
        }
    }

    return node;
}

MI_S32 MI_LDC_IMPL_Memcpy(void *pdst, void *psrc, MI_U32 u32Length, MI_BOOL bIsPhy)
{
    MI_S32 s32Ret = MI_ERR_LDC_FAIL;

    if (!u32Length)
        return s32Ret;

    if (!MI_LDC_IS_KERNEL_ADDR(psrc))
    {
        if (CamOsCopyFromUpperLayer(pdst, psrc, u32Length))
            return s32Ret;
    }
    else
        memcpy(pdst, psrc, u32Length);

    s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_MemFree(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_BOOL bCache)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = (MI_LDC_IMPL_DevInfo_t *)pstChnInfo->private_data;
    MI_SYS_DRV_HANDLE hMisysHandle = pstDevInfo->hDevSysHandle ? pstDevInfo->hDevSysHandle : gp_hMiLdcInternalSysHandle;

    if (pstBuf->pVirAddr)
    {
        MI_SYS_BUG_ON(523, pstBuf->u32BufSize == 0);
        if (bCache)
        {
            s32Ret = mi_sys_VFlushInvCache(pstBuf->pVirAddr, pstBuf->u32BufSize);
            if (s32Ret != MI_SUCCESS)
                DBG_ERR(529, "failed to flushInvalid mem, ret: %d\n", s32Ret);
        }
        mi_sys_UnVmap(pstBuf->pVirAddr);
    }

    if (pstBuf->phyAddr)
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(hMisysHandle, 0, pstBuf->phyAddr);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(539, "failed to free mem: %llx %llx %d\n", pstBuf->pVirAddr, pstBuf->phyAddr, pstBuf->u32BufSize);
    }

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_MemAlloc(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, char *pu8Name, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = (MI_LDC_IMPL_DevInfo_t *)pstChnInfo->private_data;
    MI_SYS_DRV_HANDLE hMisysHandle = pstDevInfo->hDevSysHandle ? pstDevInfo->hDevSysHandle : gp_hMiLdcInternalSysHandle;

    MI_SYS_BUG_ON(553, pstBuf == NULL);
    MI_SYS_BUG_ON(554, u32BufSize == 0);

    memset(pstBuf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));

    s32Ret = mi_sys_PrivateDevChnHeapAlloc(hMisysHandle, 0, NULL, (MI_U8 *)pu8Name, u32BufSize, &pstBuf->phyAddr, bCache);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(561, "failed to alloc buf:%d \n", u32BufSize);
        goto __exit_err;
    }

    pstBuf->u32BufSize = u32BufSize;
    pstBuf->pVirAddr = mi_sys_Vmap(pstBuf->phyAddr, u32BufSize, bCache);
    if (!pstBuf->pVirAddr)
    {
        DBG_ERR(570, "failed to map buf, phy:0x%llx size:%d \n", pstBuf->phyAddr, pstBuf->u32BufSize);
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_err;
    }

    return MI_SUCCESS;

__exit_err:
    MI_LDC_IMPL_MemFree(pstChnInfo, pstBuf, bCache);
    memset(pstBuf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));

    return s32Ret;
}

inline MI_S32 MI_LDC_IMPL_FlushCache(void *pVirtAddr, MI_U32 u32Size)
{
    MI_SYS_BUG_ON(584, NULL == pVirtAddr);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

inline void *MI_LDC_IMPL_Vmap(MI_PHY PhyAddr, MI_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(PhyAddr, u32Size, bCache);
}

inline void MI_LDC_IMPL_UnVmap(void *pVirtAddr, MI_U32 u32Size)
{
    MI_SYS_BUG_ON(596, NULL == pVirtAddr);
    MI_SYS_BUG_ON(597, 0 == u32Size);

    mi_sys_VFlushInvCache(pVirtAddr, u32Size);
    mi_sys_UnVmap(pVirtAddr);
}

inline void MI_LDC_IMPL_TraceTime(MI_LDC_IMPL_TimeTrace_t *pstTrace, MI_BOOL bEnd)
{
    MI_U64 u64PerfTime;

    MI_SYS_BUG_ON(608, pstTrace == NULL);

    LDC_GET_TIME_US(u64PerfTime);
    if (bEnd)
    {
        pstTrace->u64TraceEnd = (u64PerfTime < pstTrace->u64TraceStart) ? (pstTrace->u64TraceStart - u64PerfTime)
                                                                         : (u64PerfTime - pstTrace->u64TraceStart);
    }
    else
    {
        pstTrace->u64TraceStart = u64PerfTime;
    }
}

static inline long unsigned int mi_ldc_time_diff(long unsigned int start, long unsigned int end)
{
    if (start > end)
        return 0x3FFFFFFF - start + end - 1;

    return end - start;
}

static inline void _MI_LDC_IMPL_DebugGetBufCnt(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8 u8PortId;
    MI_LDC_IMPL_OutPortInfo_t *pstPortInfo;

    for (u8PortId = 0; u8PortId < MI_LDC_MAX_OUTPUTPORT_NUM; u8PortId++)
    {
        pstPortInfo = &pstChnInfo->stOutPortInfo[u8PortId];
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            pstPortInfo->u64FinishOutputBufferCnt++;
            pstPortInfo->u32FrameCntpers++;
            if (CamOsGetJiffies() - pstPortInfo->u32FrameCntJiffies > CamOsGetHz())
            {
                pstPortInfo->u8PortFps = pstPortInfo->u32FrameCntpers;
                pstPortInfo->u32FrameCntpers = 0;
                pstPortInfo->u32FrameCntJiffies = CamOsGetJiffies();
            }
        }
    }
}

static inline MI_S32 _MI_LDC_IMPL_InvalidViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewInfo_t *pstLdcViewInfo)
{
    MI_SYS_BUG_ON(678, pstLdcViewInfo == NULL);

    if (pstLdcViewInfo->stLdcViewBinInfo.pVirAddr)
        MI_LDC_IMPL_MemFree(pstChnInfo, &pstLdcViewInfo->stLdcViewBinInfo, TRUE);

    memset(&pstLdcViewInfo->stLdcViewBinInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));

    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_IMPL_UpdateViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewInfo_t *pstLdcViewInfo,
                                                 MI_LDC_BIN_Config_t *pVirViewBinAddr, MI_PHY phyViewBinAddr, MI_U32 u32ConfigSize)
{
    MI_SYS_BUG_ON(694, pstLdcViewInfo == NULL);
    MI_SYS_BUG_ON(695, pVirViewBinAddr == NULL);
    MI_SYS_BUG_ON(696, phyViewBinAddr == 0);
    MI_SYS_BUG_ON(697, u32ConfigSize == 0);

    if (pstLdcViewInfo->stLdcViewBinInfo.pVirAddr)
    {
        LDC_DEBUG(701, "ViewInfo has be assigned, invalid it first");
        _MI_LDC_IMPL_InvalidViewInfo(pstChnInfo, pstLdcViewInfo);
    }

    pstLdcViewInfo->stLdcViewBinInfo.u32BufSize = u32ConfigSize;
    pstLdcViewInfo->stLdcViewBinInfo.phyAddr = phyViewBinAddr;
    pstLdcViewInfo->stLdcViewBinInfo.pVirAddr = pVirViewBinAddr;

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_InValidateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_U32 u32Index;

    MI_SYS_BUG_ON(715, pstViewRes == NULL);

    for (u32Index = 0; u32Index < MI_LDC_MAX_VIEW_NUM; u32Index++)
        _MI_LDC_IMPL_InvalidViewInfo(pstChnInfo, &pstViewRes->stLdcViewInfo[u32Index]);

    memset(pstViewRes, 0, sizeof(MI_LDC_IMPL_ViewRes_t));

    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_IMPL_InvalidateAllViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_U32 u32Index;

    LDC_FLOW(730, "");
    MI_SYS_BUG_ON(731, pstChnInfo == NULL);

    LDC_CHN_VLOCK(733, pstChnInfo);
    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        _MI_LDC_IMPL_InValidateViewRes(pstChnInfo, &pstChnInfo->stLdcViewRes[u32Index]);
    }
    LDC_CHN_VUNLOCK(738, pstChnInfo);

    return MI_SUCCESS;
}

static inline MI_U32 _MI_LDC_IMPL_SetChannelViewInfo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_U32 u32Index;
    MI_LDC_BIN_Header_t *pstBinHead;

    pstBinHead = &((MI_LDC_BIN_Config_t *)pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr)->stHeader;
    pstChnInfo->stOutPortInfo[0].stPortMode.u16Width = pstBinHead->stSclOutImage.u16Width;
    pstChnInfo->stOutPortInfo[0].stPortMode.u16Height = pstBinHead->stSclOutImage.u16Height;

    if (pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
        && !pstChnInfo->stOutPortInfo[0].bYuyvOutput)
        pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;

    LDC_INFO(759, "set output fmt:%d ", pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt);

    u32Index = pstViewRes->s32ViewNum;
    pstChnInfo->u8LdcChnViewNum = u32Index;

    return u32Index;
}

#define LDC_DUMP_VIEW_RES(line, pstChnInfo)                                                                       \
    do                                                                                                            \
    {                                                                                                             \
        MI_U32 u32ViewIndex, u32BinIndex;                                                                         \
        MI_LDC_IMPL_ViewRes_t *pstViewRes;                                                                        \
        for (u32ViewIndex = 0; u32ViewIndex < MI_LDC_VIEW_RES_NUM; u32ViewIndex++)                                \
        {                                                                                                         \
            pstViewRes = &(pstChnInfo)->stLdcViewRes[u32ViewIndex];                                               \
            LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", line, " ResIndex:%d, %10s, ResPts:%llu Ref:%u Res:0x%x ", \
                      pstViewRes, SCORE2CHAR(pstViewRes->eScore), pstViewRes->u64Pts, pstViewRes->u32Ref, pstViewRes); \
            for (u32BinIndex = 0; u32BinIndex < MI_LDC_MAX_VIEW_NUM; u32BinIndex++)                               \
            {                                                                                                     \
                MI_LDC_BIN_Config_t *pstLdcViewBin = pstViewRes->stLdcViewInfo[u32BinIndex].stLdcViewBinInfo.pVirAddr; \
                if (pstLdcViewBin)                                                                                \
                    LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", line, "\t BinIndex:%d, (w:%4d h:%4d)",     \
                              u32BinIndex, pstLdcViewBin->stHeader.stLdcInputImage.u16Width,                     \
                              pstLdcViewBin->stHeader.stLdcInputImage.u16Height);                                \
            }                                                                                                     \
        }                                                                                                         \
    } while (0)

static MI_BOOL _MI_LDC_IMPL_ViewBinIsValid(MI_LDC_BIN_Config_t *pstBin, MI_U32 u32BufSize)
{
    if (u32BufSize < sizeof(MI_LDC_BIN_Header_t) || pstBin->stHeader.u32Id >= MI_LDC_MAX_VIEW_NUM)
        return FALSE;

    return pstBin->stHeader.u32NumRuns <= (u32BufSize - sizeof(MI_LDC_BIN_Header_t)) / sizeof(MI_LDC_BIN_BlkConfig_t);
}

static MI_S32 _MI_LDC_IMPL_UpdateViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstCfg, MI_U32 u32CfgNum, MI_BOOL bWorkRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Index;
    MI_U8 u8ViewId;
    MI_LDC_IMPL_MmaBuf_t stViewBufInfo;
    MI_LDC_BIN_Config_t *pVirViewBinAddr;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pstNewViewRes = NULL;

    memset(&stViewBufInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));

    LDC_ENTER(784, "Update bWorkRes：%d ", bWorkRes);

    MI_SYS_BUG_ON(786, pstChnInfo == NULL);

    LDC_CHN_VLOCK(788, pstChnInfo);

    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        if (bWorkRes)
        {
            if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
            {
                pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
            else if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_1)
            {
                pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
            else if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_2)
            {
                pstNewViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
        }
        else
        {
            if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
            {
                pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
            else if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_2)
            {
                pstNewViewRes = &pstChnInfo->stLdcViewRes[u32Index];
            }
        }
    }

    if (pstNewViewRes && (bWorkRes || !pstNewViewRes->u32Ref))
    {
        if (!bWorkRes)
        {
            LDC_FLOW(845, "drop the new view res, no frame has used it");
            _MI_LDC_IMPL_InValidateViewRes(pstChnInfo, pstNewViewRes);
        }
        pstViewRes = pstNewViewRes;
        pstNewViewRes = NULL;
    }

    if (!pstViewRes || (pstViewRes->u32Ref && !bWorkRes) || pstNewViewRes)
    {
        s32Ret = MI_ERR_LDC_BUSY;
        goto failed;
    }

    LDC_FLOW(839, "view numid:%d", u32CfgNum);
    for (u32Index = 0; u32Index < u32CfgNum; u32Index++)
    {
        stViewBufInfo.phyAddr = 0;
        stViewBufInfo.pVirAddr = NULL;

        if (!pstCfg->pVirAddr || !pstCfg->u32BufSize)
        {
            DBG_ERR(847, "Invalid addr 0x%llx, size:%d \n", pstCfg->pVirAddr, pstCfg->u32BufSize);
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            goto failed;
        }

        stViewBufInfo.u32BufSize = pstCfg->u32BufSize;
        if (pstCfg->phyAddr)
        {
            stViewBufInfo.pVirAddr = pstCfg->pVirAddr;
            stViewBufInfo.phyAddr = pstCfg->phyAddr;

            pstCfg->pVirAddr = NULL;
            pstCfg->phyAddr = 0;
        }
        else
        {
            if (!MI_LDC_IS_KERNEL_ADDR(pstCfg->pVirAddr))
            {
                if (!access_ok(VERIFY_READ, pstCfg->pVirAddr, pstCfg->u32BufSize))
                {
                    DBG_ERR(869, "Invalid addr 0x%x, size:%d \n", pstCfg->pVirAddr, pstCfg->u32BufSize);
                    s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                    goto failed;
                }
            }

            s32Ret = MI_LDC_IMPL_MemAlloc(pstChnInfo, "ldc-loadbin", &stViewBufInfo, pstCfg->u32BufSize, TRUE);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(879, "Failed to alloc mem \n");
                s32Ret = MI_ERR_LDC_NULL_PTR;
                goto failed;
            }

            s32Ret = MI_LDC_IMPL_Memcpy(stViewBufInfo.pVirAddr, pstCfg->pVirAddr, pstCfg->u32BufSize, FALSE);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(887, "Failed to memcpy\n");
                s32Ret = MI_ERR_LDC_NULL_PTR;
                goto failed;
            }
        }

        MI_LDC_IMPL_FlushCache(stViewBufInfo.pVirAddr, stViewBufInfo.u32BufSize);

        pVirViewBinAddr = (MI_LDC_BIN_Config_t *)stViewBufInfo.pVirAddr;
        if (!_MI_LDC_IMPL_ViewBinIsValid(pVirViewBinAddr, stViewBufInfo.u32BufSize))
        {
            DBG_ERR(898, "invalid view bin, size:%d\n", stViewBufInfo.u32BufSize);
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            goto failed;
        }
        u8ViewId = pVirViewBinAddr->stHeader.u32Id;

        LDC_FLOW(900, "Set ViewBin: id:%d vaddr:%p sz:%d", u8ViewId, stViewBufInfo.pVirAddr, stViewBufInfo.u32BufSize);
        _MI_LDC_IMPL_UpdateViewInfo(pstChnInfo, &pstViewRes->stLdcViewInfo[u8ViewId], pVirViewBinAddr, stViewBufInfo.phyAddr,
                                    stViewBufInfo.u32BufSize);
        pstCfg++;
    }

    pstViewRes->s32ViewNum = 0;
    for (u32Index = 0; u32Index < MI_LDC_MAX_VIEW_NUM; u32Index++)
    {
        MI_LDC_IMPL_ViewInfo_t *pstViewInfo = &pstViewRes->stLdcViewInfo[u32Index];

        if (pstViewInfo->stLdcViewBinInfo.phyAddr)
            pstViewRes->s32ViewNum++;
    }

    if (!bWorkRes || pstViewRes->eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
        pstViewRes->eScore = E_MI_LDC_VIEW_RES_SCORE_2;

    LDC_CHN_VUNLOCK(922, pstChnInfo);
    LDC_EXIT(923, "Set Bin Successfully");

    return MI_SUCCESS;

failed:
    if (s32Ret != MI_ERR_LDC_BUSY)
        DBG_ERR(929, "va: 0x%x pa:0x%x s32Ret: 0x%x \n", stViewBufInfo.pVirAddr, stViewBufInfo.phyAddr, s32Ret);

    if (stViewBufInfo.phyAddr)
        MI_LDC_IMPL_MemFree(pstChnInfo, &stViewBufInfo, TRUE);

    if (pstViewRes && pstViewRes->eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
        _MI_LDC_IMPL_InValidateViewRes(pstChnInfo, pstViewRes);

    LDC_CHN_VUNLOCK(939, pstChnInfo);
    LDC_DEBUG(940, "Set Bin fail");

    return s32Ret;
}

uint8_t G_gaussian_array_36[36] = {0,   1,   2,   4,   7,   10,  14,  19,  24,  30,  37,  44,  52,  60,  69,  79,  89,  100,
                                   112, 124, 137, 151, 164, 177, 189, 200, 210, 219, 227, 234, 240, 245, 249, 252, 254, 255};

MI_MVE_RET Init_Alpha_Map(MVE_HANDLE handle, MVE_SRC_IMAGE_S *input)
{
    uint8_t tmp;
    int i, j, i2;
    MI_MVE_RET ret;
    MI_U32 u32BlendingWidth = input->u16Width;
    MI_U32 u32OverlapWidth;
    MVE_RESIZE_CTRL_S ctrl;
    MVE_SRC_IMAGE_S image_bak;
    MVE_SRC_IMAGE_S image_bak2;

    ctrl.enMode = MVE_RESIZE_TYPE_U8C1;

    image_bak = *input;
    image_bak.enType = MVE_IMAGE_TYPE_U8C1;

    image_bak.pu8Addr[0] = G_gaussian_array_36;
    image_bak.u16Stride[0] = image_bak.u16Width = 36;
    image_bak.u16Height = 1;

    image_bak2 = image_bak;
    image_bak2.pu8Addr[0] = CamOsMemAlloc(40);
    image_bak2.u16Stride[0] = image_bak2.u16Width = 40;

    MVE_SAFE_CALL(ret = MI_MVE_Resize(handle, &image_bak, &image_bak2, &ctrl, 1));

    u32OverlapWidth = (u32BlendingWidth - 40) / 2;
    memset(input->pu8Addr[0], 0, u32OverlapWidth);
    memcpy(input->pu8Addr[0] + u32OverlapWidth, image_bak2.pu8Addr[0], 40);
    memset(input->pu8Addr[0] + (u32BlendingWidth + 40) / 2, 0xff, u32OverlapWidth);

    for (i = input->u16Stride[0]; i < input->u16Stride[0] * input->u16Height; i += input->u16Stride[0])
    {
        memcpy(input->pu8Addr[0] + i, input->pu8Addr[0], input->u16Stride[0]);
    }

    image_bak = *input;
    image_bak.enType = MVE_IMAGE_TYPE_U8C1;

    for (i = 0, i2 = 0; i < input->u16Height * input->u16Stride[0] / 2; i += input->u16Stride[0], i2 += input->u16Stride[0] * 2)
    {
        for (j = 0; j < input->u16Width; j += 2)
        {
            tmp = input->pu8Addr[0][i2 + j];
            input->pu8Addr[1][i + j] = tmp;
            input->pu8Addr[1][i + j + 1] = tmp;
        }
    }

    image_bak.pu8Addr[0] = image_bak.pu8Addr[1];
    image_bak.u16Height = image_bak.u16Height / 2;

    CamOsMemRelease(image_bak2.pu8Addr[0]);

    return MI_MVE_RET_SUCCESS;
}

static inline MI_S32 _MI_LDC_IMPL_SetBlendingCfg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U16 u16BlendingWidth, MI_U16 u16BlendingHeight)
{
    MI_MVE_RET mret;
    MVE_HANDLE hMve;
    MVE_SRC_IMAGE_S *palpha0;
    MVE_IMG_INFO info;

    palpha0 = &pstChnInfo->stLdcBlendingInfo.alpha0;

    info.width = u16BlendingWidth;
    info.height = u16BlendingHeight;

    if (palpha0->u16Width || palpha0->u16Height)
    {
        MI_MVE_FreeImage(pstChnInfo->stLdcBlendingInfo.hMve, palpha0);
        palpha0->u16Width = 0;
        palpha0->u16Height = 0;
    }

    if (pstChnInfo->stLdcBlendingInfo.hMve)
    {
        MI_MVE_Uninit(pstChnInfo->stLdcBlendingInfo.hMve);
        pstChnInfo->stLdcBlendingInfo.hMve = NULL;
    }

    LDC_DEBUG(1220, "info w/h %dx%d \n", info.width, info.height);
    hMve = MI_MVE_Init(&info);
    pstChnInfo->stLdcBlendingInfo.hMve = hMve;

    if (!hMve)
    {
        DBG_ERR(1226, "Get MVE handle fail \n");
        return MI_ERR_LDC_FAIL;
    }

    mret = MI_MVE_AllocateImage(hMve, palpha0, MVE_IMAGE_TYPE_YUV420SP, u16BlendingWidth, u16BlendingWidth, u16BlendingHeight,
                                "MVE_Input1", MVE_MEM_ALLOC_TYPE_VIRTUAL);

    if (mret != MI_MVE_RET_SUCCESS)
    {
        DBG_ERR(1236, "Blending Can't allocate input buffer\n");
        return MI_ERR_LDC_NOMEM;
    }

    Init_Alpha_Map(hMve, palpha0);

    return MI_SUCCESS;
}

static inline MI_U32 _MI_LDC_IMPL_UpdateViewResScore(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64Pts)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Index;
    MI_LDC_IMPL_ViewRes_t *pstOldViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pstCurViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pstWorkViewRes = NULL;

    LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", 1284, "Cur Pts:%llu ", u64Pts);

    LDC_CHN_VLOCK(1286, pstChnInfo);
    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_1)
            pstOldViewRes = &pstChnInfo->stLdcViewRes[u32Index];
        else if (pstChnInfo->stLdcViewRes[u32Index].eScore == E_MI_LDC_VIEW_RES_SCORE_2)
            pstCurViewRes = &pstChnInfo->stLdcViewRes[u32Index];
    }

    pstWorkViewRes = (pstOldViewRes && pstOldViewRes->u32Ref) ? pstOldViewRes : pstCurViewRes;
    MI_SYS_BUG_ON(1300, pstWorkViewRes == NULL);
    MI_SYS_BUG_ON(1301, pstWorkViewRes->u32Ref < 1);
    pstWorkViewRes->u32Ref--;

    if (pstOldViewRes)
    {
        if (u64Pts >= pstOldViewRes->u64Pts && pstOldViewRes->u32Ref == 0 && pstCurViewRes)
        {
            _MI_LDC_IMPL_InValidateViewRes(pstChnInfo, pstOldViewRes);
            pstOldViewRes = NULL;
        }
    }

    if (!pstOldViewRes && pstCurViewRes)
        pstCurViewRes->eScore = E_MI_LDC_VIEW_RES_SCORE_1;

    LDC_CHN_VUNLOCK(1320, pstChnInfo);

    return s32Ret;
}

static void _MI_LDC_IMPL_DropViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64Pts)
{
    MI_U32 u32Index;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pstCurViewRes = NULL;

    LDC_CHN_VLOCK(1286, pstChnInfo);
    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        MI_LDC_IMPL_ViewRes_t *pstTmpViewRes = &pstChnInfo->stLdcViewRes[u32Index];

        if (pstTmpViewRes->eScore == E_MI_LDC_VIEW_RES_SCORE_2)
            pstCurViewRes = pstTmpViewRes;

        if (pstTmpViewRes->eScore == E_MI_LDC_VIEW_RES_SCORE_INV || !pstTmpViewRes->u32Ref || pstTmpViewRes->u64Pts < u64Pts)
            continue;

        if (!pstViewRes || pstTmpViewRes->u64Pts < pstViewRes->u64Pts
            || (pstTmpViewRes->u64Pts == pstViewRes->u64Pts && pstTmpViewRes->eScore > pstViewRes->eScore))
            pstViewRes = pstTmpViewRes;
    }

    if (pstViewRes)
    {
        pstViewRes->u32Ref--;
        if (!pstViewRes->u32Ref && pstViewRes->eScore == E_MI_LDC_VIEW_RES_SCORE_1 && pstCurViewRes)
        {
            _MI_LDC_IMPL_InValidateViewRes(pstChnInfo, pstViewRes);
            pstCurViewRes->eScore = E_MI_LDC_VIEW_RES_SCORE_1;
        }
    }
    LDC_CHN_VUNLOCK(1320, pstChnInfo);
}

static MI_LDC_IMPL_ViewRes_t *_MI_LDC_IMPL_GetAndSetViewResByConfig(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_SYS_WindowRect_t stConfig, MI_U64 u64Pts)
{
    MI_U32 u32ResIndex;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;
    MI_LDC_IMPL_ViewRes_t *pstViewResTmp = NULL;
    MI_LDC_BIN_Config_t *pstLdcViewBin = NULL;

    MI_SYS_BUG_ON(1331, 0 == pstChnInfo);
    MI_SYS_BUG_ON(1332, 0 == stConfig.u16Width || 0 == stConfig.u16Height);

    for (u32ResIndex = 0; u32ResIndex < MI_LDC_VIEW_RES_NUM; u32ResIndex++)
    {
        pstViewResTmp = &pstChnInfo->stLdcViewRes[u32ResIndex];
        if (pstViewResTmp->eScore == E_MI_LDC_VIEW_RES_SCORE_INV)
            continue;

        pstLdcViewBin = pstViewResTmp->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
        if (!pstLdcViewBin)
        {
            DBG_ERR(1343, "res:%d score is valid, but with no Bin Cfg\n", u32ResIndex);
            continue;
        }

        if (pstLdcViewBin->stHeader.stLdcInputImage.u16Width == stConfig.u16Width
            && (((pstLdcViewBin->stHeader.stPreHeader.mode == LDC_MODE_STITCH || pstLdcViewBin->stHeader.stPreHeader.mode == LDC_MODE_ST_STITCH)
                 && (MI_U16)(pstLdcViewBin->stHeader.stLdcInputImage.u16Height % stConfig.u16Height))
                || stConfig.u16Height == pstLdcViewBin->stHeader.stLdcInputImage.u16Height))
        {
            if (!pstViewRes || pstViewRes->eScore < pstViewResTmp->eScore)
                pstViewRes = pstViewResTmp;
        }
    }

    if (!pstViewRes)
    {
        if (pstLdcViewBin)
            DBG_ERR(1365, "addr:0x%x, Input: (w:%d h:%d) Config: (w:%d h:%d)\n", pstLdcViewBin, stConfig.u16Width,
                    stConfig.u16Height, pstLdcViewBin->stHeader.stLdcInputImage.u16Width,
                    pstLdcViewBin->stHeader.stLdcInputImage.u16Height);
        LDC_DUMP_VIEW_RES(1370, pstChnInfo);
        goto __exit_func;
    }

    {
        if (pstViewRes->u64Pts == 0)
        {
            pstLdcViewBin = pstViewRes->stLdcViewInfo[2].stLdcViewBinInfo.pVirAddr;
            if (pstLdcViewBin
                && (((MI_LDC_BIN_Config_t *)pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr)->stHeader.stPreHeader.mode == LDC_MODE_STITCH
                    || ((MI_LDC_BIN_Config_t *)pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr)->stHeader.stPreHeader.mode == LDC_MODE_ST_STITCH))
                _MI_LDC_IMPL_SetBlendingCfg(pstChnInfo, pstLdcViewBin->stHeader.stLdcOutputImage.u16Width,
                                            pstLdcViewBin->stHeader.stLdcOutputImage.u16Height);
        }
        _MI_LDC_IMPL_SetChannelViewInfo(pstChnInfo, pstViewRes);
        pstViewRes->u64Pts = u64Pts;
        pstViewRes->u32Ref++;
        LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", 1385, "Buf Pts:%llu Ref:%u (w:%04d h:%04d)Res: 0x%x", pstViewRes->u64Pts,
                  pstViewRes->u32Ref, stConfig.u16Width, stConfig.u16Height, pstViewRes);
    }

__exit_func:
    return pstViewRes;
}

static MI_LDC_IMPL_ViewRes_t *_MI_LDC_IMPL_GetViewResByPts(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U64 u64CurPts)
{
    MI_U32 u32Index;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;

    MI_SYS_BUG_ON(1397, 0 == pstChnInfo);

    LDC_CHN_VLOCK(1398, pstChnInfo);

    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        if (pstChnInfo->stLdcViewRes[u32Index].eScore != E_MI_LDC_VIEW_RES_SCORE_INV
            && pstChnInfo->stLdcViewRes[u32Index].u64Pts >= u64CurPts)
        {
            if (!pstViewRes || pstChnInfo->stLdcViewRes[u32Index].u64Pts < pstViewRes->u64Pts)
                pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
        }
    }

    if (!pstViewRes)
    {
        DBG_ERR(1416, "No Suitable Res: CurPts:%llu \n", u64CurPts);
        LDC_DUMP_VIEW_RES(1417, pstChnInfo);
        goto __exit_unlock;
    }

    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        if (u64CurPts == pstViewRes->u64Pts && u64CurPts == pstChnInfo->stLdcViewRes[u32Index].u64Pts
            && pstViewRes->eScore < pstChnInfo->stLdcViewRes[u32Index].eScore)
            pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
    }

    LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", 1431, "CurPts:%llu Buf Pts:%llu Res:0x%x", u64CurPts, pstViewRes->u64Pts, pstViewRes);

__exit_unlock:
    LDC_CHN_VUNLOCK(1433, pstChnInfo);

    return pstViewRes;
}

static MI_LDC_IMPL_ViewRes_t *_MI_LDC_IMPL_GetNewViewRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_U32 u32Index;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;

    MI_SYS_BUG_ON(1442, 0 == pstChnInfo);

    LDC_CHN_VLOCK(1443, pstChnInfo);

    for (u32Index = 0; u32Index < MI_LDC_VIEW_RES_NUM; u32Index++)
    {
        if (pstChnInfo->stLdcViewRes[u32Index].eScore != E_MI_LDC_VIEW_RES_SCORE_INV)
            pstViewRes = &pstChnInfo->stLdcViewRes[u32Index];
    }

    if (!pstViewRes)
    {
        LDC_INFO(1459, "Pls Set And Validate View Config First");
        goto __exit_unlock;
    }

__exit_unlock:
    LDC_CHN_VUNLOCK(1464, pstChnInfo);

    return pstViewRes;
}

static inline MI_S32 _MI_LDC_IMPL_DisGetMatrix(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U16 *pu16ViewNum, MI_S32 *pzMatrix,
                                               mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64Pts)
{
    *pu16ViewNum = pstChnInfo->stInternalChnAttr.u16UserSliceNum;
    LDC_INFO(1598, "disalgo is no enable, use default cfg value: sliceNum:%d \n");
    LDC_DEBUG(1599, KERN_DEBUG "final userslice: %d slice:%d", pstChnInfo->stInternalChnAttr.u16UserSliceNum, *pu16ViewNum);

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_HalWdmaSetting(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_BlkTask_t *pstTask, MHAL_LDC_WDMA_FMT_E eWdmaFmt)
{
    MI_LDC_IMPL_ChnAttr_t *pstChnAttr = &pstChnInfo->stInternalChnAttr;
    MI_LDC_BIN_BlkConfig_t *pstBlkCfg = pstTask->pstBlkCfg;
    MI_LDC_BIN_Header_t *pstBinHead = pstTask->pstBinHead;
    MHAL_LDC_WDMA_CONFIG_T stLdcWdmaCfg;
    MI_BOOL bMirror = FALSE;
    MI_BOOL bFlip = FALSE;
    MI_U32 u32Pitch = pstTask->pstOutputFrame->u32Stride[0];
    MI_U32 u32PixelBytes = (eWdmaFmt == MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR) ? 1 : ((eWdmaFmt == MHAL_LDC_WDMA_FMT_YUV422_PACK) ? 2 : 4);
    MI_U32 u32LineOffset = u32Pitch / u32PixelBytes;
    MI_U32 u32YAddrOffset;
    MI_U32 u32UVAddrOffset;

    memset(&stLdcWdmaCfg, 0, sizeof(MHAL_LDC_WDMA_CONFIG_T));

    u32UVAddrOffset = pstBlkCfg->stSclBlock.u16StartX;
    if (pstChnAttr->eMode == MI_LDC_WORKMODE_LDC || pstChnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        bFlip = (pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_VERICAL || pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_HORIZONTAL_VERICAL);
        if (pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_HORIZONTAL || pstBinHead->eFlipMode == E_MI_LDC_FLIP_MODE_HORIZONTAL_VERICAL)
        {
            bMirror = TRUE;
            u32UVAddrOffset = pstBinHead->stLdcOutputImage.u16StartX * 2 + pstBinHead->stLdcOutputImage.u16Width - 1
                              - u32UVAddrOffset;
        }
        else
        {
            bMirror = FALSE;
        }
    }

    if (bFlip)
    {
        u32YAddrOffset = u32LineOffset
                             * (pstBinHead->stLdcOutputImage.u16StartY * 2 - pstBlkCfg->stSclBlock.u16StartY
                                + pstBinHead->stLdcOutputImage.u16Height - 1)
                         + u32UVAddrOffset;
        u32UVAddrOffset = u32LineOffset
                              * ((pstBinHead->stLdcOutputImage.u16StartY * 2 - pstBlkCfg->stSclBlock.u16StartY
                                  + pstBinHead->stLdcOutputImage.u16Height)
                                     / 2
                                 - 1)
                          + u32UVAddrOffset;
    }
    else
    {
        u32YAddrOffset = u32LineOffset * pstBlkCfg->stSclBlock.u16StartY + u32UVAddrOffset;
        if (eWdmaFmt == MHAL_LDC_WDMA_FMT_YUV422_SEMI_PLANAR)
            u32UVAddrOffset = u32YAddrOffset;
        else
            u32UVAddrOffset = u32LineOffset * pstBlkCfg->stSclBlock.u16StartY / 2 + u32UVAddrOffset;
    }

    if (eWdmaFmt != MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR)
    {
        u32YAddrOffset = u32YAddrOffset * u32PixelBytes;
        u32UVAddrOffset = 0;
    }

    stLdcWdmaCfg.eFmt = eWdmaFmt;
    stLdcWdmaCfg.tPhyAddr[0] = pstTask->pstOutputFrame->phyAddr[0] + u32YAddrOffset;
    stLdcWdmaCfg.tPhyAddr[1] =
        (eWdmaFmt == MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR) ? pstTask->pstOutputFrame->phyAddr[1] + u32UVAddrOffset : 0;
    stLdcWdmaCfg.u32Pitch[0] = u32Pitch;
    stLdcWdmaCfg.u32Pitch[1] = (eWdmaFmt == MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR) ? u32Pitch : 0;
    stLdcWdmaCfg.u8PlaneNum = (eWdmaFmt == MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR) ? 2 : 3;
    stLdcWdmaCfg.u32Width = pstBlkCfg->stSclBlock.u16Width;
    stLdcWdmaCfg.u32Height = pstBlkCfg->stSclBlock.u16Height;
    stLdcWdmaCfg.stMirFlip.bMirror = bMirror;
    stLdcWdmaCfg.stMirFlip.bFlip = bFlip;

    LDC_DEBUG(1690, "wdma OutPut: 0x%llx 0x%llx offset: %d", stLdcWdmaCfg.tPhyAddr[0], stLdcWdmaCfg.tPhyAddr[1],
              stLdcWdmaCfg.tPhyAddr[1] - stLdcWdmaCfg.tPhyAddr[0]);
    LDC_DEBUG(1692, "yOffset:%d uvOffset: %d", u32YAddrOffset, u32UVAddrOffset);

    return MHAL_LDC_SetWDmaAttr(pstChnInfo->hLdcInst, &stLdcWdmaCfg, pstTask->pCmdqIntf);
}

static MI_S32 _MI_LDC_IMPL_HalLdcProcess(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_BlkTask_t *pstTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnAttr_t *pstChnAttr = &pstChnInfo->stInternalChnAttr;
    MI_LDC_BIN_BlkConfig_t *pstBlkCfg = pstTask->pstBlkCfg;
    MI_LDC_BIN_Header_t *pstBinHead = pstTask->pstBinHead;
    MI_U32 u32YViewOffset = 0, u32UVViewOffset = 0;
    MHAL_LDC_BLK_CONFIG_T stBlkConf;
    MHAL_LDC_IN_FRM_CONFIG_T stFrmConf;
    MHAL_LDC_IMG_FMT_E eBinHalFmt;
    MHAL_LDC_WDMA_FMT_E eWdmaFmt;

    memset(&stBlkConf, 0, sizeof(MHAL_LDC_BLK_CONFIG_T));
    memset(&stFrmConf, 0, sizeof(MHAL_LDC_IN_FRM_CONFIG_T));

    if (pstChnAttr->eMode == MI_LDC_WORKMODE_LDC || pstChnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        u32YViewOffset = pstBinHead->stLdcInputImage.u16Width * pstBinHead->stLdcInputImage.u16StartY + pstBinHead->stLdcInputImage.u16StartX;
        u32UVViewOffset = pstBinHead->stLdcInputImage.u16Width * (pstBinHead->stLdcInputImage.u16StartY / 2) + pstBinHead->stLdcInputImage.u16StartX;
        LDC_DEBUG(1767, "fmtYoffset:%d fmtUVOffset:%d ", u32YViewOffset, u32UVViewOffset);
    }

    if ((eWdmaFmt = _MI_LDC_IMPL_ConvertSysFmt2WdmaFmt(pstTask->pstOutputFrame->ePixelFormat)) == MHAL_LDC_WDMA_FMT_NUM
        || (eBinHalFmt = _MI_LDC_IMPL_ConvertSysFmt2HalFmt(pstTask->pstInputFrame->ePixelFormat)) == MHAL_LDC_IMG_FMT_NUM)
    {
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    pstBinHead->eImgFmt = (MI_LDC_BIN_ImgFmt_e)eBinHalFmt;
    stFrmConf.eImgFmt = eBinHalFmt;
    stFrmConf.eOpMode = (MHAL_LDC_OP_MODE_E)pstBinHead->eOpMode;
    stFrmConf.u8PlaneNum = 2;
    stFrmConf.tPhyImgAddr[0] = pstTask->pstInputFrame->phyAddr[0] + u32YViewOffset;
    stFrmConf.tPhyImgAddr[1] = pstTask->pstInputFrame->phyAddr[1] + u32UVViewOffset;
    stFrmConf.tPhyImgAddr[2] = 0;
    stFrmConf.u32ImgPitch[0] = pstBinHead->stLdcInputImage.u16Width;
    stFrmConf.u32ImgPitch[1] = pstBinHead->stLdcInputImage.u16Width;
    stFrmConf.u32ImgPitch[2] = 0;
    stFrmConf.u32FrmInCnt = pstChnInfo->u64GetInputBufferTodoCnt;
    stFrmConf.u32BlockNum = pstBinHead->u32NumRuns;
    LDC_DEBUG(1825, "fmtInput: 0x%llx 0x%llx offset: %d", stFrmConf.tPhyImgAddr[0], stFrmConf.tPhyImgAddr[1],
              stFrmConf.tPhyImgAddr[1] - stFrmConf.tPhyImgAddr[0]);

    stBlkConf.stInBlock.u16StartX = pstBlkCfg->stInBlock.u16StartX;
    stBlkConf.stInBlock.u16StartY = pstBlkCfg->stInBlock.u16StartY;
    stBlkConf.stInBlock.u16Width = pstBlkCfg->stInBlock.u16Width;
    stBlkConf.stInBlock.u16Height = pstBlkCfg->stInBlock.u16Height;
    stBlkConf.stOutBlock.u16StartX = pstBlkCfg->stOutBlock.u16StartX;
    stBlkConf.stOutBlock.u16StartY = pstBlkCfg->stOutBlock.u16StartY;
    stBlkConf.stOutBlock.u16Width = pstBlkCfg->stOutBlock.u16Width;
    stBlkConf.stOutBlock.u16Height = pstBlkCfg->stOutBlock.u16Height;
    stBlkConf.stSclBlock.u16StartX = pstBlkCfg->stSclBlock.u16StartX;
    stBlkConf.stSclBlock.u16StartY = pstBlkCfg->stSclBlock.u16StartY;
    stBlkConf.stSclBlock.u16Width = pstBlkCfg->stSclBlock.u16Width;
    stBlkConf.stSclBlock.u16Height = pstBlkCfg->stSclBlock.u16Height;
    stBlkConf.stScale.u8XScale = pstBlkCfg->stScale.u8XScale;
    stBlkConf.stScale.u8YScale = pstBlkCfg->stScale.u8YScale;
    stBlkConf.stDeltaBase.u8DeltaBaseX = pstBlkCfg->stDeltaBase.u8DeltaBaseX;
    stBlkConf.stDeltaBase.u8DeltaBaseY = pstBlkCfg->stDeltaBase.u8DeltaBaseY;
    stBlkConf.bOutCropEn = pstBlkCfg->bOutCropEn;
    LDC_DEBUG(1908, "block%d scale:%d %d in%d %d %d %d, out:%d %d %d %d,scl:%d %d %d %d\n", pstTask->u32BlockIndex,
              stBlkConf.stScale.u8XScale, stBlkConf.stScale.u8YScale, stBlkConf.stInBlock.u16StartX, stBlkConf.stInBlock.u16StartY,
              stBlkConf.stInBlock.u16Width, stBlkConf.stInBlock.u16Height, stBlkConf.stOutBlock.u16StartX,
              stBlkConf.stOutBlock.u16StartY, stBlkConf.stOutBlock.u16Width, stBlkConf.stOutBlock.u16Height,
              stBlkConf.stSclBlock.u16StartX, stBlkConf.stSclBlock.u16StartY, stBlkConf.stSclBlock.u16Width,
              stBlkConf.stSclBlock.u16Height);

    if (pstChnInfo->stInternalChnAttr.eMode != MI_LDC_WORKMODE_DIS_GYRO || !pstChnInfo->stDebug.bUseHardEIS)
    {
        stBlkConf.tPhyPosTblAddr = pstTask->OtTask.phyTBlBaseAddr + offsetof(MI_LDC_BIN_Config_t, stBlkConf)
                                   + pstTask->u32BlockIndex * sizeof(MI_LDC_BIN_BlkConfig_t) + offsetof(MI_LDC_BIN_BlkConfig_t, stPosXTbl);
        stBlkConf.tPhyDeltaTblAddr = pstTask->OtTask.phyTBlBaseAddr + offsetof(MI_LDC_BIN_Config_t, stBlkConf)
                                     + pstTask->u32BlockIndex * sizeof(MI_LDC_BIN_BlkConfig_t) + offsetof(MI_LDC_BIN_BlkConfig_t, stDeltaTbl);
        stBlkConf.tPhyMaskTblAddr = pstTask->OtTask.phyTBlBaseAddr + offsetof(MI_LDC_BIN_Config_t, stBlkConf)
                                    + pstTask->u32BlockIndex * sizeof(MI_LDC_BIN_BlkConfig_t) + offsetof(MI_LDC_BIN_BlkConfig_t, stMaskTbl);
    }

    stFrmConf.bFrmStart = (pstTask->u32BlockIndex == 0);

    MHAL_LDC_SetFrmAttr(pstChnInfo->hLdcInst, &stFrmConf, pstTask->pCmdqIntf);
    MHAL_LDC_SetBlkAttr(pstChnInfo->hLdcInst, &stBlkConf, pstTask->pCmdqIntf);

    _MI_LDC_IMPL_HalWdmaSetting(pstChnInfo, pstTask, eWdmaFmt);

    MHAL_LDC_SetBlkFence(pstChnInfo->hLdcInst, pstTask->u32BlockIndex);

    s32Ret = MHAL_LDC_Trigger(pstChnInfo->hLdcInst, pstTask->pCmdqIntf);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1940, "MHAL_LDC_Trigger Error\n");
        return s32Ret;
    }

    if (!pstTask->pCmdqIntf)
    {
        s32Ret = CamOsConditionTimedWait(&pstDevInfo->stCompletion, pstDevInfo->bIsrTrigger, 500);
        if (s32Ret != CAM_OS_OK)
        {
            DBG_ERR(1950, "wait completion timeout[%d]\n", pstTask->pCmdqIntf);
            pstDevInfo->u32BlockDoneCnt++;
        }
        pstDevInfo->bIsrTrigger = FALSE;
    }

    return s32Ret;
}

#define LDC_IGNORE_EN(mask) ((mask) >> 63)
#define LDC_IGNORE_MATCH(mask, id)                                    \
    (((((mask) >> 56) & 0x7f) == (MI_U8)((MI_S8)(id) / 56))           \
     && ((mask) & 0x00ffffffffffffffULL & (1 << (MI_U8)((MI_S8)(id) % 56))))

static MI_S32 _MI_LDC_IMPL_Process(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                   mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64Pts)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId);
    MI_S32 index;
    MI_U8 u8ViewId;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;
    MI_LDC_IMPL_AlgoParam_t *pstAlgoParam = NULL;
    MI_LDC_BIN_Config_t *pstLdcViewBin = NULL;

    pstDevInfo->u32BlockDoneCnt = 0;

    if (!pstChnInfo)
        return -1;

    pstAlgoParam = CamOsMemCalloc(1, sizeof(MI_LDC_IMPL_AlgoParam_t));
    if (!pstAlgoParam)
    {
        DBG_ERR(1983, "faild to CamOsMemAlloc pstParam\n");
        return -1;
    }

    if (pstChnInfo->stInternalChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        MI_LDC_IMPL_MmaBuf_t *pstConfig = NULL;

        _MI_LDC_IMPL_DisGetMatrix(pstChnInfo, &pstAlgoParam->u16UserSliceNum, pstAlgoParam->as32Projection3x3Matrix, pstInputTask,
                                  pstOutputTask, u64Pts);

        if (CamOsTsemTryDown(&pstChnInfo->stCfgMutex) == CAM_OS_OK)
        {
            s32Ret = MI_LDC_EPTZ_GetBin(pstChnInfo, NULL, NULL, pstAlgoParam, &pstConfig);
            CamOsTsemUp(&pstChnInfo->stCfgMutex);
        }
        if (pstConfig)
        {
            do
            {
                s32Ret = _MI_LDC_IMPL_UpdateViewRes(pstChnInfo, pstConfig, pstAlgoParam->u16UserSliceNum, TRUE);
            } while (s32Ret == MI_ERR_LDC_BUSY);
            MI_LDC_EPTZ_PutBin(pstChnInfo, &pstConfig, pstAlgoParam->u16UserSliceNum);
        }
    }

    pstLdcViewRes = _MI_LDC_IMPL_GetViewResByPts(pstChnInfo, u64Pts);
    MI_SYS_BUG_ON(2006, pstLdcViewRes == NULL);

    pstLdcViewBin = pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
    if (pstChnInfo->stOutPortInfo[0].stPortMode.u16Width != pstLdcViewBin->stHeader.stSclOutImage.u16Width
        || pstChnInfo->stOutPortInfo[0].stPortMode.u16Height != pstLdcViewBin->stHeader.stSclOutImage.u16Height)
    {
        LDC_INFO(2013, "ldc cfg has been update, pre (w:%d h:%d), cur(w:%d h:%d)", pstChnInfo->stOutPortInfo[0].stPortMode.u16Width,
                 pstChnInfo->stOutPortInfo[0].stPortMode.u16Height, pstLdcViewBin->stHeader.stSclOutImage.u16Width,
                 pstLdcViewBin->stHeader.stSclOutImage.u16Height);
        s32Ret = MI_ERR_LDC_BUSY;
        goto __exit_func;
    }

    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stLdcDoneTime, FALSE);
    for (u8ViewId = 0; u8ViewId < MI_LDC_MAX_VIEW_NUM; u8ViewId++)
    {
        MI_LDC_IMPL_ViewInfo_t *pstViewInfo = &pstLdcViewRes->stLdcViewInfo[u8ViewId];
        MI_LDC_BIN_Config_t *pstLdcViewBin = pstViewInfo->stLdcViewBinInfo.pVirAddr;

        if (pstLdcViewBin)
        {
            MI_LDC_BIN_Header_t *pstBinHead = &pstLdcViewBin->stHeader;

            LDC_DEBUG(2052, "%llx", pstChnInfo->stDebug.u64IgnView & 0x7fffffffffffffffULL);
            LDC_DEBUG(2053, "%llx %d %d", pstChnInfo->stDebug.u64IgnView, LDC_IGNORE_EN(pstChnInfo->stDebug.u64IgnView),
                      LDC_IGNORE_MATCH(pstChnInfo->stDebug.u64IgnView, u8ViewId));

            if (LDC_IGNORE_EN(pstChnInfo->stDebug.u64IgnView)
                && LDC_IGNORE_MATCH(pstChnInfo->stDebug.u64IgnView, u8ViewId))
            {
                LDC_INFO(2059, "Ignore Ldc View:%d \n", u8ViewId);
                pstDevInfo->u32IsrCnt += pstBinHead->u32NumRuns;
                pstDevInfo->u32BlockDoneCnt += pstBinHead->u32NumRuns;
                continue;
            }

            MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stViewTime[u8ViewId], FALSE);
            LDC_INFO(2067, "process u8ViewId: %d in(x:%d,y:%d,w:%d,h:%d) scl(x:%d,y:%d,w:%d,h:%d) out(x:%d,y:%d,w:%d,h:%d)", u8ViewId,
                     pstBinHead->stLdcInputImage.u16StartX, pstBinHead->stLdcInputImage.u16StartY, pstBinHead->stLdcInputImage.u16Width,
                     pstBinHead->stLdcInputImage.u16Height, pstBinHead->stSclOutImage.u16StartX, pstBinHead->stSclOutImage.u16StartY,
                     pstBinHead->stSclOutImage.u16Width, pstBinHead->stSclOutImage.u16Height, pstBinHead->stLdcOutputImage.u16StartX,
                     pstBinHead->stLdcOutputImage.u16StartY, pstBinHead->stLdcOutputImage.u16Width,
                     pstBinHead->stLdcOutputImage.u16Height);

            for (index = 0; index < pstBinHead->u32NumRuns; index++)
            {
                MI_LDC_IMPL_BlkTask_t stLdcTask;
                MI_LDC_IMPL_TimeTrace_t *pstTrigTrace;

                memset(&stLdcTask, 0, sizeof(MI_LDC_IMPL_BlkTask_t));

                if (LDC_IGNORE_EN(pstChnInfo->stDebug.u64IgnBlk) && LDC_IGNORE_MATCH(pstChnInfo->stDebug.u64IgnBlk, u8ViewId))
                {
                    LDC_INFO(2081, "Ignore Ldc View:%d Blk:%d\n", u8ViewId, index);
                    pstDevInfo->u32IsrCnt++;
                    pstDevInfo->u32BlockDoneCnt++;
                    continue;
                }

                stLdcTask.pstBin = pstLdcViewBin;
                stLdcTask.pstBinHead = pstBinHead;
                stLdcTask.pstBlkCfg = &pstLdcViewBin->stBlkConf[index];
                stLdcTask.u32BlockIndex = index;
                stLdcTask.pCmdqIntf = pstDevInfo->pstLdcCmdQInf;

                if (pstChnInfo->stInternalChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO && pstChnInfo->stDebug.bUseHardEIS)
                    stLdcTask.EisTask.ps32Matrix = &pstAlgoParam->as32Projection3x3Matrix[u8ViewId * LDC_MAXTRIX_NUM];
                else
                    stLdcTask.OtTask.phyTBlBaseAddr = pstViewInfo->stLdcViewBinInfo.phyAddr;

                stLdcTask.pstInputFrame = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;
                stLdcTask.pstOutputFrame = &pstOutputTask->pastOutputPortBufInfo[0]->stFrameData;

                pstTrigTrace = &pstChnInfo->stDebug.stTrigToDoneTime[u8ViewId][min_t(MI_S32, index, LDC_TRACE_BLK_NUM - 1)];
                MI_LDC_IMPL_TraceTime(pstTrigTrace, FALSE);
                s32Ret = _MI_LDC_IMPL_HalLdcProcess(pstDevInfo, pstChnInfo, &stLdcTask);
                if (s32Ret != MI_SUCCESS)
                {
                    MI_LDC_IMPL_TraceTime(pstTrigTrace, TRUE);
                    break;
                }
                MI_LDC_IMPL_TraceTime(pstTrigTrace, TRUE);
            }
            MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stViewTime[u8ViewId], TRUE);
        }
    }

__exit_func:
    CamOsMemRelease(pstAlgoParam);

    return s32Ret;
}

inline MI_S32 MI_LDC_IMPL_GetFileSize(char *pName)
{
    MI_S32 s32Size;
    CamFsFd tFd;

    if (CamFsOpen(&tFd, pName, O_RDONLY, 0644) != CAM_FS_OK)
    {
        DBG_ERR(2136, "Open %s FAIL\n\n", pName);
        return MI_ERR_LDC_FAIL;
    }

    s32Size = CamFsSeek(tFd, 0, SEEK_END);
    CamFsClose(tFd);

    return s32Size;
}

MI_S32 MI_LDC_IMPL_ReadFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CamFsFd tFd;

    if (CamFsOpen(&tFd, pName, O_RDWR | O_CREAT, 0777) != CAM_FS_OK)
    {
        DBG_ERR(2152, "Open %s FAIL\n\n", pName);
        return MI_ERR_LDC_FAIL;
    }

    CamFsSeek(tFd, u32Offset, SEEK_SET);

    if (CamFsRead(tFd, pBuf, u32Len) < u32Len)
    {
        DBG_ERR(2160, "CamFsRead %s failed\n", pName);
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_func;
    }

    LDC_INFO(2166, "read file(%s) v1 ok ..............[len:%d]", pName, u32Len);

__exit_func:
    CamFsClose(tFd);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_WriteFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset)
{
    MI_S32 s32Ret = MI_SUCCESS;
    CamFsFd tFd;

    if (CamFsOpen(&tFd, pName, O_RDWR | O_CREAT, 0777) != CAM_FS_OK)
    {
        DBG_ERR(2182, "Open %s FAIL\n\n", pName);
        return MI_ERR_LDC_FAIL;
    }

    CamFsSeek(tFd, u32Offset, SEEK_SET);

    if (CamFsWrite(tFd, pBuf, u32Len) != u32Len)
    {
        DBG_ERR(2190, "CamFsWrite %s failed\n", pName);
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_func;
    }

    DBG_WRN(2196, "read file(%s) v1 ok ..............[len:%d]\n", pName, u32Len);

__exit_func:
    CamFsClose(tFd);

    return s32Ret;
}


static void _MI_LDC_IMPL_DebugWriteTaskFile(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    char as8FileName[256] = {0};
    void *pBuffer;
    MI_U32 u32BuffSize;
    MI_U32 u32Stride;
    MI_U16 u16Height;
    MI_SYS_PixelFormat_e ePixel;

    if (!pstOutputTask->pastOutputPortBufInfo[0] || !pstChnInfo)
    {
        DBG_WRN(2318, "DumpTask Failed: chn 0x%x outTask 0x%x\n", pstChnInfo, pstOutputTask);
        return;
    }

    u32BuffSize = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32BufSize;
    u32Stride = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32Stride[0];
    u16Height = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u16Height;
    ePixel = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.ePixelFormat;

    pBuffer = MI_LDC_IMPL_Vmap(pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0], u32BuffSize, FALSE);
    sprintf(as8FileName, "%s/ldc_chn%d_%dx%d_pixel_%d_%llu.yuv", pstChnInfo->stDebug.s8DumpOutStrmPath, pstChnInfo->u32ChnId,
            u32Stride, u16Height, ePixel, pstOutputTask->pastOutputPortBufInfo[0]->u64Pts);

    MI_LDC_IMPL_WriteFile(as8FileName, pBuffer, u32BuffSize, 0);
    MI_LDC_IMPL_UnVmap(pBuffer, u32BuffSize);
}



static void _MI_LDC_IMPL_IsrProc(MI_U32 nIrq, void *data)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = (MI_LDC_IMPL_DevInfo_t *)data;
    MHAL_LDC_DEV_HANDLE hHandle = pstDevInfo->hLdcHandle;
    MI_S32 ret;

    MI_SYS_BUG_ON(2341, pstDevInfo->u32LdcIrqNum != nIrq);

    ret = MHAL_LDC_IsrProc(hHandle);
    if (ret != MI_SUCCESS)
    {
        DBG_ERR(2346, "Mhal Isr Trigger Failed, ret:%d\n", ret);
        return;
    }

    pstDevInfo->u32IsrCnt++;
    pstDevInfo->u32BlockDoneCnt++;

    LDC_GET_TIME_US(pstDevInfo->u64IsrDoneTime);
    if (!pstDevInfo->pstLdcCmdQInf)
    {
        pstDevInfo->bIsrTrigger = TRUE;
        CamOsConditionWakeUpAll(&pstDevInfo->stCompletion);
    }

    if (pstDevInfo->u32BlockDoneCnt >= pstDevInfo->u32LdcTotalBlkNum)
    {
        pstDevInfo->u32BlockDoneCnt = 0;
        pstDevInfo->u32FrameDoneCnt++;

        if (pstDevInfo->hDevSysHandle)
        {
            mi_sys_NotifyWakeupISREvent(pstDevInfo->hDevSysHandle, 0);
        }
    }

    LDC_FLOW(2371, "ret %d, syshandle 0x%x, callback func 0x%x, isrCnt:%d FrameCnt:%d doneCnt:%d totalblkCnt:%d", ret,
             pstDevInfo->hDevSysHandle, pstDevInfo->u32IsrCnt, pstDevInfo->u32FrameDoneCnt, pstDevInfo->u32BlockDoneCnt,
             pstDevInfo->u32LdcTotalBlkNum);
}

static inline MI_U16 _MI_LDC_IMPL_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value = 0;
    cmdinf->MHAL_CMDQ_ReadDummyRegCmdq(cmdinf, &u16Value);
    return u16Value;
}

static inline MI_BOOL _MI_LDC_IMPL_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    if (u16ReadFence >= u16SwFence)
        return ((MI_U32)(u16ReadFence - u16SwFence) <= 0x7FFF) ? TRUE : FALSE;

    return ((MI_U32)(u16ReadFence + 0x10000 - u16SwFence) <= 0x7FFF) ? TRUE : FALSE;
}

static inline void _MI_LDC_IMPL_DealWithSideBandMsg(mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8 u8PortId;
    MI_U64 u64SideBandMsgType;

    if (pstInputTask->pastInputPortBufInfo[0])
    {
        u64SideBandMsgType = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg >> 61;
        for (u8PortId = 0; u8PortId < MI_LDC_MAX_OUTPUTPORT_NUM; u8PortId++)
        {
            if (!pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u8PortId] && u64SideBandMsgType == 1)
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg |= (1ULL << 60);
                pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg = (pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg >> 60) & 0x1;
            }
        }
    }
}

#define LDC_HOLD_BUF_DEC(line, p)                       \
    do                                                  \
    {                                                   \
        if ((p)->u8HoldBufferCnt)                       \
            (p)->u8HoldBufferCnt--;                     \
        else                                            \
        {                                               \
            DBG_ERR(line, "HOLD BUF CNT err \n");       \
            (p)->u8HoldBufferCnt = 0;                   \
        }                                               \
    } while (0)

static mi_sys_TaskPrepareRes_e _MI_LDC_IMPL_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                  mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U8 u8ViewId;
    mi_sys_TaskPrepareRes_e ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;
    MI_SYS_WindowRect_t stConfig = {0};

    MI_SYS_BUG_ON(2428, !pstBufConfig);
    MI_SYS_BUG_ON(2429, !pstInputTask);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2434, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    LDC_CHN_RLOCK(2438, pstChnInfo);
    if (pstInputTask->u32MaxValidInputPortNum != 1 || !pstInputTask->pastInputPortBufInfo[0]
        || pstInputTask->pastInputPortBufInfo[0]->eBufType != E_MI_SYS_BUFDATA_FRAME || !pstChnInfo->bCreated
        || pstChnInfo->eStatus != E_MI_LDC_CHANNEL_STATUS_START || pstChnInfo->bNeedDropTask == TRUE)
    {
        LDC_KMSG(2443, "maxinputnum %d, inputbufinfo %p chnstatus:%d drop:%d", pstInputTask->u32MaxValidInputPortNum,
                 pstInputTask->pastInputPortBufInfo[0], pstChnInfo->eStatus, pstChnInfo->bNeedDropTask);
        pstChnInfo->bNeedDropTask = FALSE;
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto __exit_unlock;
    }

    if (!pstMHALCMDQ)
    {
        if (CamOsAtomicRead(&pstChnInfo->stAtomTask) > 0)
        {
            LDC_KMSG(2456, "riu mode atom %d drop task ", CamOsAtomicRead(&pstChnInfo->stAtomTask));
            ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
            goto __exit_unlock;
        }
    }

    LDC_CHN_VLOCK(2462, pstChnInfo);
    stConfig.u16Width = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width;
    stConfig.u16Height = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height;

    pstLdcViewRes = _MI_LDC_IMPL_GetAndSetViewResByConfig(pstChnInfo, stConfig, pstInputTask->pastInputPortBufInfo[0]->u64Pts);
    if (!pstLdcViewRes)
    {
        DBG_ERR(2470, "failed to get view res\n");
        LDC_CHN_VUNLOCK(2471, pstChnInfo);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto __exit_unlock;
    }

    if (!pstMHALCMDQ)
    {
        MI_U32 u32LdcTotalBlkNum = 0;

        for (u8ViewId = 0; u8ViewId < MI_LDC_MAX_VIEW_NUM; u8ViewId++)
        {
            MI_LDC_BIN_Config_t *pstViewInfo = pstLdcViewRes->stLdcViewInfo[u8ViewId].stLdcViewBinInfo.pVirAddr;

            if (pstViewInfo)
            {
                u32LdcTotalBlkNum += pstViewInfo->stHeader.u32NumRuns;
            }
        }
        pstDevInfo->u32LdcTotalBlkNum = u32LdcTotalBlkNum;
    }
    LDC_CHN_VUNLOCK(2488, pstChnInfo);

    pstChnInfo->u64GetInputBufferCnt++;
    pstChnInfo->u8HoldBufferCnt++;
    pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
    pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt;
    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode =
        pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width = pstChnInfo->stOutPortInfo[0].stPortMode.u16Width;
    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height = pstChnInfo->stOutPortInfo[0].stPortMode.u16Height;
    pstBufConfig->bSupportInplaceProcess[0] = FALSE;
    pstBufConfig->bNeedAllocOutputBuf[0] = TRUE;

    LDC_INFO(2504, "port %d, width %d, height %d, pixel %d ", 0, pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width,
             pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height,
             pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat);

    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;

__exit_unlock:
    LDC_CHN_RUNLOCK(2513, pstChnInfo);

    return ePrePareTaskStatus;
}

static inline mi_sys_ChnInputTaskInfo_t *_MI_LDC_IMPL_DebugGetInputTask(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_S32 s32Ret;
    MI_SYS_BufInfo_t *pstSrcBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_SYS_BufInfo_t *pstDstBufInfo = pstChnInfo->stDebug.pstInBufInfo;
    mi_sys_ChnInputTaskInfo_t *pstPrePareInputTask = pstChnInfo->stDebug.pstInputTask;

    if (pstChnInfo->stDebug.s32LoopBufCnt <= 0 || pstChnInfo->stDebug.s32LoopCurCnt >= pstChnInfo->stDebug.s32LoopBufCnt)
        return pstInputTask;

    if (!pstDstBufInfo)
    {
        pstDstBufInfo = CamOsMemAlloc(sizeof(MI_SYS_BufInfo_t));
        if (!pstDstBufInfo)
            goto __exit_func;

        pstPrePareInputTask = CamOsMemAlloc(sizeof(mi_sys_ChnInputTaskInfo_t));
        if (!pstPrePareInputTask)
            goto __exit_func;

        s32Ret = MI_LDC_IMPL_MemAlloc(pstChnInfo, "ldc-loopbuf", &pstChnInfo->stDebug.stBufInfo, pstSrcBufInfo->stFrameData.u32BufSize, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2236, "Failed to Malloc Buf\n\n");
            goto __exit_func;
        }

        pstChnInfo->stDebug.phyAddr[1] =
            pstChnInfo->stDebug.stBufInfo.phyAddr + pstSrcBufInfo->stFrameData.u32Stride[0] * pstSrcBufInfo->stFrameData.u16Height;
        pstChnInfo->stDebug.pVirAddr[1] =
            pstChnInfo->stDebug.pVirAddr[0] + pstSrcBufInfo->stFrameData.u32Stride[0] * pstSrcBufInfo->stFrameData.u16Height;

        mi_sys_MemcpyPa(pstChnInfo->stDebug.stBufInfo.phyAddr, pstSrcBufInfo->stFrameData.phyAddr[0], pstSrcBufInfo->stFrameData.u32BufSize);

        pstChnInfo->stDebug.pstInBufInfo = pstDstBufInfo;
        pstChnInfo->stDebug.pstInputTask = pstPrePareInputTask;
    }

    memcpy(pstDstBufInfo, pstSrcBufInfo, sizeof(MI_SYS_BufInfo_t));
    pstDstBufInfo->stFrameData.phyAddr[0] = pstChnInfo->stDebug.phyAddr[0];
    pstDstBufInfo->stFrameData.phyAddr[1] = pstChnInfo->stDebug.phyAddr[1];
    pstDstBufInfo->stFrameData.pVirAddr[0] = pstChnInfo->stDebug.pVirAddr[0];
    pstDstBufInfo->stFrameData.pVirAddr[1] = pstChnInfo->stDebug.pVirAddr[1];

    memcpy(pstPrePareInputTask, pstInputTask, sizeof(mi_sys_ChnInputTaskInfo_t));
    pstPrePareInputTask->pastInputPortBufInfo[0] = pstDstBufInfo;

    pstChnInfo->stDebug.s32LoopCurCnt++;

    return pstPrePareInputTask;

__exit_func:
    if (pstDstBufInfo)
        CamOsMemRelease(pstDstBufInfo);

    if (pstPrePareInputTask)
        CamOsMemRelease(pstPrePareInputTask);

    return pstInputTask;
}

static inline MI_S32 _MI_LDC_IMPL_DebugPutInputTask(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_BOOL bDeInit)
{
    if (!pstChnInfo->stDebug.stBufInfo.u32BufSize)
        return MI_SUCCESS;

    if (bDeInit || pstChnInfo->stDebug.s32LoopCurCnt >= pstChnInfo->stDebug.s32LoopBufCnt)
    {
        if (pstChnInfo->stDebug.stBufInfo.phyAddr)
        {
            MI_LDC_IMPL_MemFree(pstChnInfo, &pstChnInfo->stDebug.stBufInfo, FALSE);
            memset(&pstChnInfo->stDebug.stBufInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
        }

        if (pstChnInfo->stDebug.pstInputTask)
        {
            CamOsMemRelease(pstChnInfo->stDebug.pstInputTask);
            pstChnInfo->stDebug.pstInputTask = NULL;
        }

        if (pstChnInfo->stDebug.pstInBufInfo)
        {
            CamOsMemRelease(pstChnInfo->stDebug.pstInBufInfo);
            pstChnInfo->stDebug.pstInBufInfo = NULL;
        }

        pstChnInfo->stDebug.s32LoopCurCnt = 0;
    }

    return MI_SUCCESS;
}

static void _MI_LDC_IMPL_DropTask(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_LDC_IMPL_ChnInfo_t *pstChnInfo,
                                  mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    if (pstInputTask->pInputTaskDrvPrivData)
    {
        CamOsMemCacheFree(&pstDevInfo->stTaskInfoMemCach, pstInputTask->pInputTaskDrvPrivData);
        pstInputTask->pInputTaskDrvPrivData = NULL;
    }

    if (pstOutputTask && pstOutputTask->pOutputTaskDrvPrivData)
    {
        CamOsMemCacheFree(&pstDevInfo->stTaskInfoMemCach, pstOutputTask->pOutputTaskDrvPrivData);
        pstOutputTask->pOutputTaskDrvPrivData = NULL;
    }

    LDC_HOLD_BUF_DEC(2648, pstChnInfo);
    if (pstInputTask->pastInputPortBufInfo[0])
        _MI_LDC_IMPL_DropViewRes(pstChnInfo, pstInputTask->pastInputPortBufInfo[0]->u64Pts);
}

static mi_sys_TaskStatus_e _MI_LDC_IMPL_EnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_TaskInfo_t stLdcTaskInfo;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DROP;
    mi_sys_ChnInputTaskInfo_t *pstPrePareInputTask = NULL;

    LDC_FLOW(2529, "");

    MI_SYS_BUG_ON(2531, !pstInputTask);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2536, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    LDC_CHN_RLOCK(2540, pstChnInfo);
    if (pstInputTask->u32MaxValidInputPortNum != 1 || !pstInputTask->pastInputPortBufInfo[0]
        || pstInputTask->pastInputPortBufInfo[0]->eBufType != E_MI_SYS_BUFDATA_FRAME || !pstOutputTask
        || !pstChnInfo->bCreated || pstChnInfo->eStatus != E_MI_LDC_CHANNEL_STATUS_START)
    {
        LDC_KMSG(2545, "maxValidinputNum %d, inputbufferinfo %p, pstOutputTask:%p chnstatus:%d",
                 pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstOutputTask,
                 pstChnInfo->eStatus);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto __exit_unlock;
    }

    MI_SYS_BUG_ON(2555, pstOutputTask->bOutputPortMaskedByFrmrateCtrl[0] && pstOutputTask->pastOutputPortBufInfo[0]);

    if (pstOutputTask->pastOutputPortBufInfo[0])
    {
        pstChnInfo->stOutPortInfo[0].u64GetOutputBufferCnt++;
    }
    else
    {
        pstChnInfo->stOutPortInfo[0].u64GetOutputBuffFailCnt++;
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto __exit_unlock;
    }

    _MI_LDC_IMPL_DealWithSideBandMsg(pstInputTask, pstOutputTask);

    pstChnInfo->u64GetInputBufferTodoCnt++;
    pstChnInfo->stSrcWin.u16Width = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width;
    pstChnInfo->stSrcWin.u16Height = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height;
    pstChnInfo->stSrcWin.ePixelFormat = pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePixelFormat;
    pstChnInfo->stSrcWin.u32Stride[0] = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32Stride[0];
    pstDevInfo->pstLdcCmdQInf = pstMHALCMDQ;

    stLdcTaskInfo.u32TaskIsrCnt = pstDevInfo->u32FrameDoneCnt;
    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stFrameDoneTime, FALSE);

    pstChnInfo->last_jiffies = CamOsGetJiffies();
    pstOutputTask->pOutputTaskDrvPrivData = CamOsMemCacheAlloc(&pstDevInfo->stTaskInfoMemCach);
    pstInputTask->pInputTaskDrvPrivData = CamOsMemCacheAlloc(&pstDevInfo->stTaskInfoMemCach);

    if (pstOutputTask->pOutputTaskDrvPrivData && pstInputTask->pInputTaskDrvPrivData)
    {
        *(MI_LDC_IMPL_TaskInfo_t *)pstOutputTask->pOutputTaskDrvPrivData = stLdcTaskInfo;
        *(MI_LDC_IMPL_TaskInfo_t *)pstInputTask->pInputTaskDrvPrivData = stLdcTaskInfo;
    }
    else
    {
        DBG_ERR(2597, "memcache alloc fail \n");
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto __exit_unlock;
    }

    LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", 2600, "process start buf: 0x%x pts:%llu", pstInputTask->pastInputPortBufInfo[0],
              pstInputTask->pastInputPortBufInfo[0]->u64Pts);

    pstPrePareInputTask = _MI_LDC_IMPL_DebugGetInputTask(pstChnInfo, pstInputTask);

    s32Ret = _MI_LDC_IMPL_Process(pstDevInfo, pstPrePareInputTask, pstOutputTask, pstInputTask->pastInputPortBufInfo[0]->u64Pts);
    if (s32Ret != MI_SUCCESS)
    {
        MI_BOOL bIdleVal = FALSE;
        MI_U16 u16cnt;

        if (s32Ret == MI_ERR_LDC_BUSY)
        {
            eTaskStatus = E_MI_SYS_TASK_DROP;
            goto __exit_unlock;
        }

        DBG_ERR(2620, "kick fail \n");
        if (pstMHALCMDQ)
        {
            u16cnt = 31;
            do
            {
                u16cnt--;
                pstMHALCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle(pstMHALCMDQ, &bIdleVal);
                CamOsMsSleep(1);
                if (u16cnt == 0)
                {
                    DBG_ERR(2630, "kick fail,wait cmdq idle 30ms reset engine\n");
                    break;
                }
            } while (!bIdleVal);

            if (bIdleVal == TRUE)
            {
                DBG_WRN(2637, "kick fail reset cmdq engine\n");
                if (pstMHALCMDQ->MHAL_CMDQ_CmdqResetEngine(pstMHALCMDQ) != MI_SUCCESS)
                {
                    DBG_ERR(2640, "reset cmdq Fail \n");
                    MI_SYS_BUG(2641);
                }
            }
        }

        DBG_WRN(2649, "channel %d, drop task\n", pstInputTask->u32ChnId);
        eTaskStatus = E_MI_SYS_TASK_DROP;
    }
    else
    {
        CamOsAtomicIncReturn(&pstChnInfo->stAtomTask);
        eTaskStatus = E_MI_SYS_TASK_RUNING;
    }

__exit_unlock:
    if (eTaskStatus == E_MI_SYS_TASK_DROP)
        _MI_LDC_IMPL_DropTask(pstDevInfo, pstChnInfo, pstInputTask, pstOutputTask);

    LDC_FLOW(2658, "");
    LDC_CHN_RUNLOCK(2660, pstChnInfo);

    return eTaskStatus;
}

static MI_S32 _MI_LDC_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                            mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    LDC_FLOW(2669, "");

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_LDC_IMPL_CheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                             MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_TaskInfo_t *pstLdcInputTaskInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_U64 u64CheckOutputTaskTime;

    LDC_FLOW(2687, "");

    MI_SYS_BUG_ON(2690, !pstInputTask);
    MI_SYS_BUG_ON(2691, !pstInputTask->pInputTaskDrvPrivData);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2696, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_DONE;
    }

    LDC_GET_TIME_US(u64CheckOutputTaskTime);

    LDC_CHN_RLOCK(2702, pstChnInfo);
    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_LDC_IMPL_ReadFence(pstMHALCMDQ);

        if (_MI_LDC_IMPL_CheckFenceDone(u16ReadFence, pstInputTask->u16TaskFence))
            eStatus = E_MI_SYS_TASK_DONE;
        else
            eStatus = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        pstLdcInputTaskInfo = (MI_LDC_IMPL_TaskInfo_t *)pstInputTask->pInputTaskDrvPrivData;

        if (mi_ldc_time_diff(pstChnInfo->last_jiffies, CamOsGetJiffies()) > CamOsGetHz() * 2)
        {
            LDC_KMSG(2721, "LDC NO ISR for more than 2 seconds!!!, force drop input task.");
            eStatus = E_MI_SYS_TASK_DONE;
        }
        else if (pstLdcInputTaskInfo->u32TaskIsrCnt != pstDevInfo->u32FrameDoneCnt)
            eStatus = E_MI_SYS_TASK_DONE;
        else
            eStatus = E_MI_SYS_TASK_RUNING;
    }

    LDC_FLOW(2730, "");

    if (eStatus != E_MI_SYS_TASK_DONE)
    {
        if (MI_LDC_ABS_DIFF(u64CheckOutputTaskTime, pstDevInfo->u64IsrDoneTime) > 50000
            && MI_LDC_ABS_DIFF(u64CheckOutputTaskTime, pstChnInfo->u64ReTrigTime) > 50000)
        {
            DBG_ERR(2736, "LDC ReTrig [%llu] [%llu], diff time %llu.\n", pstDevInfo->u64IsrDoneTime, u64CheckOutputTaskTime,
                    MI_LDC_ABS_DIFF(u64CheckOutputTaskTime, pstDevInfo->u64IsrDoneTime));
            MHAL_LDC_ReTrigger(pstChnInfo->hLdcInst);
            pstChnInfo->stOutPortInfo[0].u64OverTimeCnt++;
            pstChnInfo->bNeedDropTask = TRUE;
            LDC_GET_TIME_US(pstChnInfo->u64ReTrigTime);
        }
    }

    LDC_CHN_RUNLOCK(2745, pstChnInfo);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_LDC_IMPL_DequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    LDC_FLOW(2756, "");

    MI_SYS_BUG_ON(2759, !pstInputTask);
    MI_SYS_BUG_ON(2760, !pstInputTask->pInputTaskDrvPrivData);

    CamOsMemCacheFree(&pstDevInfo->stTaskInfoMemCach, pstInputTask->pInputTaskDrvPrivData);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstInputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2767, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_DONE;
    }

    LDC_CHN_RLOCK(2770, pstChnInfo);
    _MI_LDC_IMPL_DebugPutInputTask(pstChnInfo, FALSE);
    LDC_CHN_RUNLOCK(2772, pstChnInfo);

    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_LDC_IMPL_CheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                              MI_U32 u32MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_TaskInfo_t *pLdcOutTaskInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    LDC_FLOW(2785, "");

    MI_SYS_BUG_ON(2788, !pstOutputTask);
    MI_SYS_BUG_ON(2789, !pstOutputTask->pOutputTaskDrvPrivData);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstOutputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2794, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstOutputTask->u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    LDC_CHN_RLOCK(2798, pstChnInfo);
    if (!pstChnInfo->bCreated)
    {
        DBG_WRN(2801, "channel %d have destroyed, drop task\n", pstOutputTask->u32ChnId);
        LDC_HOLD_BUF_DEC(2802, pstChnInfo);
        eStatus = E_MI_SYS_TASK_DROP;
        goto __exit_unlock;
    }

    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_LDC_IMPL_ReadFence(pstMHALCMDQ);

        if (!_MI_LDC_IMPL_CheckFenceDone(u16ReadFence, pstOutputTask->u16TaskFence))
        {
            eStatus = E_MI_SYS_TASK_RUNING;
            goto __exit_unlock;
        }
        LDC_KMSG(2814, "readfence %d, swfence %d, framedone cnt %d, isrcnt %d .", u16ReadFence, pstOutputTask->u16TaskFence,
                 pstDevInfo->u32FrameDoneCnt, pstDevInfo->u32IsrCnt);
    }
    else
    {
        pLdcOutTaskInfo = (MI_LDC_IMPL_TaskInfo_t *)pstOutputTask->pOutputTaskDrvPrivData;

        if (mi_ldc_time_diff(pstChnInfo->last_jiffies, CamOsGetJiffies()) > CamOsGetHz() * 2)
        {
            LDC_KMSG(2828, "LDC NO ISR for more than 2 seconds!!!, force drop input task.");
            eStatus = E_MI_SYS_TASK_DROP;
            goto __exit_unlock;
        }

        if (pLdcOutTaskInfo->u32TaskIsrCnt == pstDevInfo->u32FrameDoneCnt)
        {
            eStatus = E_MI_SYS_TASK_RUNING;
            goto __exit_unlock;
        }
    }

    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stLdcDoneTime, TRUE);
    eStatus = E_MI_SYS_TASK_DONE;

__exit_unlock:
    LDC_FLOW(2843, "");
    LDC_CHN_RUNLOCK(2845, pstChnInfo);

    return eStatus;
}

static MI_S32 _MI_LDC_IMPL_AlphaBlending(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_IMPL_ViewRes_t *pstViewRes)
{
    MI_S32 ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstOutputTask->u32ChnId);
    MVE_SRC_IMAGE_S src0;
    MVE_DST_IMAGE_S dst0;
    void *pVirBufferPoint[2];
    MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[0]->stFrameData;
    MI_LDC_BIN_Config_t *pstBin0 = pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
    MI_LDC_BIN_Config_t *pstBin1 = pstViewRes->stLdcViewInfo[1].stLdcViewBinInfo.pVirAddr;
    MI_LDC_BIN_Config_t *pstBin2 = pstViewRes->stLdcViewInfo[2].stLdcViewBinInfo.pVirAddr;

    memset(&src0, 0, sizeof(MVE_SRC_IMAGE_S));
    memset(&dst0, 0, sizeof(MVE_DST_IMAGE_S));

    if (pstFrameData->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        DBG_ERR(2866, "output pixel %d no support, only support yuv420nv12 blending\n", pstFrameData->ePixelFormat);
        return ret;
    }

    pVirBufferPoint[0] = MI_LDC_IMPL_Vmap(pstFrameData->phyAddr[0], pstFrameData->u32BufSize, TRUE);
    pVirBufferPoint[1] = (MI_U8 *)pVirBufferPoint[0] + pstFrameData->u32Stride[0] * pstFrameData->u16Height;

    src0.enType = MVE_IMAGE_TYPE_YUV420SP;
    src0.pu8Addr[0] = (MI_U8 *)pVirBufferPoint[0] + pstBin2->stHeader.stLdcOutputImage.u16StartX;
    src0.pu8Addr[1] = (MI_U8 *)pVirBufferPoint[1] + pstBin2->stHeader.stLdcOutputImage.u16StartX;
    src0.u16Stride[0] = src0.u16Stride[1] = pstFrameData->u32Stride[0];
    src0.u16Width = pstBin2->stHeader.stLdcOutputImage.u16Width;
    src0.u16Height = pstBin2->stHeader.stLdcOutputImage.u16Height;

    dst0.enType = MVE_IMAGE_TYPE_YUV420SP;
    dst0.pu8Addr[0] = (MI_U8 *)pVirBufferPoint[0] + (pstBin1->stHeader.stLdcOutputImage.u16StartX - src0.u16Width);
    dst0.pu8Addr[1] = (MI_U8 *)pVirBufferPoint[1] + (pstBin1->stHeader.stLdcOutputImage.u16StartX - src0.u16Width);
    dst0.u16Stride[0] = dst0.u16Stride[1] = pstFrameData->u32Stride[0];
    dst0.u16Width = src0.u16Width;
    dst0.u16Height = src0.u16Height;

    LDC_INFO(2893, "src: w:%d h:%d stride:%d dst: w%d h%d stride:%d alpha: w:%d h:%d stride:%d", src0.u16Width, src0.u16Height,
             src0.u16Stride[0], dst0.u16Width, dst0.u16Height, dst0.u16Stride[0], pstChnInfo->stLdcBlendingInfo.alpha0.u16Width,
             pstChnInfo->stLdcBlendingInfo.alpha0.u16Height, pstChnInfo->stLdcBlendingInfo.alpha0.u16Stride[0]);

    MVE_SAFE_CALL(ret = MI_MVE_AlphaBlending(pstChnInfo->stLdcBlendingInfo.hMve, &src0, &dst0, &pstChnInfo->stLdcBlendingInfo.alpha0,
                                             &dst0, 1));

    if (ret != MI_MVE_RET_SUCCESS)
        DBG_ERR(2902, "MI_MVE_AlphaBlending() return ERROR 0x%X\n", ret);

    pstFrameData->stContentCropWindow.u16X = 0;
    pstFrameData->stContentCropWindow.u16Y = 0;
    pstFrameData->stContentCropWindow.u16Width = pstBin0->stHeader.stLdcOutputImage.u16Width + pstBin1->stHeader.stLdcOutputImage.u16Width;
    pstFrameData->stContentCropWindow.u16Height = pstBin1->stHeader.stLdcOutputImage.u16Height;

    MI_LDC_IMPL_UnVmap(pVirBufferPoint[0], pstFrameData->u32BufSize);

    return ret;
}

static mi_sys_TaskStatus_e _MI_LDC_IMPL_DequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                          void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstViewRes = NULL;

    LDC_FLOW(2929, "");

    MI_SYS_BUG_ON(2932, !pstOutputTask);
    MI_SYS_BUG_ON(2933, !pstOutputTask->pOutputTaskDrvPrivData);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, pstOutputTask->u32ChnId);
    if (!pstChnInfo)
    {
        DBG_ERR(2937, "Cannot find devid:%d chn:%d ChnInfo\n", pstDevInfo->u32DevId, pstOutputTask->u32ChnId);
        CamOsMemCacheFree(&pstDevInfo->stTaskInfoMemCach, pstOutputTask->pOutputTaskDrvPrivData);
        return E_MI_SYS_TASK_DONE;
    }

    LDC_CHN_RLOCK(2942, pstChnInfo);
    MI_SYS_BUG_ON(2944, CamOsAtomicRead(&pstChnInfo->stAtomTask) == 0);
    CamOsAtomicDecReturn(&pstChnInfo->stAtomTask);

    if (pstChnInfo->stDebug.s32DumpOutStrmCnt)
    {
        _MI_LDC_IMPL_DebugWriteTaskFile(pstChnInfo, pstOutputTask);
        pstChnInfo->stDebug.s32DumpOutStrmCnt--;
    }

    MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stFrameDoneTime, TRUE);

    CamOsMemCacheFree(&pstDevInfo->stTaskInfoMemCach, pstOutputTask->pOutputTaskDrvPrivData);

    _MI_LDC_IMPL_DebugGetBufCnt(pstChnInfo, pstOutputTask);

    LDC_HOLD_BUF_DEC(2959, pstChnInfo);
    pstViewRes = _MI_LDC_IMPL_GetViewResByPts(pstChnInfo, pstOutputTask->pastOutputPortBufInfo[0]->u64Pts);
    if (pstViewRes
        && (((MI_LDC_BIN_Config_t *)pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr)->stHeader.stPreHeader.mode == LDC_MODE_STITCH
            || ((MI_LDC_BIN_Config_t *)pstViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr)->stHeader.stPreHeader.mode == LDC_MODE_ST_STITCH))
    {
        MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stBlendingTime, FALSE);
        _MI_LDC_IMPL_AlphaBlending(pstDevInfo, pstOutputTask, pstViewRes);
        MI_LDC_IMPL_TraceTime(&pstChnInfo->stDebug.stBlendingTime, TRUE);
    }

    _MI_LDC_IMPL_UpdateViewResScore(pstChnInfo, pstOutputTask->pastOutputPortBufInfo[0]->u64Pts);

    LDC_FLOW(2969, "");
    LDC_CHN_RUNLOCK(2970, pstChnInfo);

    return E_MI_SYS_TASK_DONE;
}

static MI_BOOL _MI_LDC_IMPL_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(2981, pstDevInfo == NULL);

    return TRUE;
}

static MI_BOOL _MI_LDC_IMPL_NeedCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(2993, pstDevInfo == NULL);
    if (!g_cmdqBuffSize)
    {
        return TRUE;
    }

    *pu32CmdqSize = g_cmdqBuffSize;
    return FALSE;
}

static MI_S32 _MI_LDC_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                        mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                        void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(3016, pstDevInfo == NULL);
    MI_SYS_BUG_ON(3017, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                         mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                         void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(3034, pstDevInfo == NULL);
    MI_SYS_BUG_ON(3035, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                           mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(3050, pstDevInfo->u32MagicNumber != __MI_LDC_DEV_MAGIC__);

    if (pstChnCurInputPort->u32ChnId >= MI_LDC_MAX_CHN_NUM)
    {
        DBG_ERR(3052, "Chn %d, overrange >= %d\n", pstChnCurInputPort->u32ChnId, MI_LDC_MAX_INPUTPORT_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }
    s32Ret = (pstChnCurInputPort->eModId != E_MI_MODULE_ID_LDC);

    return s32Ret;
}

static MI_S32 _MI_LDC_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                             mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_S32 s32Ret;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(3073, pstDevInfo->u32MagicNumber != __MI_LDC_DEV_MAGIC__);

    if (pstChnCurInputPort->u32ChnId >= MI_LDC_MAX_CHN_NUM)
    {
        DBG_ERR(3075, "Chn %d, overrange >= %d\n", pstChnCurInputPort->u32ChnId, MI_LDC_MAX_INPUTPORT_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }
    s32Ret = (pstChnCurInputPort->eModId != E_MI_MODULE_ID_LDC);

    return s32Ret;
}

static MI_S32 _MI_LDC_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                            mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(3098, pstDevInfo->u32MagicNumber != __MI_LDC_DEV_MAGIC__);

    if (pstChnCurOutputPort->u32ChnId >= MI_LDC_MAX_CHN_NUM)
    {
        DBG_ERR(3100, "Chn %d, overrange >= %d\n", pstChnCurOutputPort->u32ChnId, MI_LDC_MAX_OUTPUTPORT_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }

    if (pstChnCurOutputPort->eModId == E_MI_MODULE_ID_LDC)
    {
        return (pstChnCurOutputPort->u32PortId >= MI_LDC_MAX_OUTPUTPORT_NUM);
    }

    return 1;
}

static MI_S32 _MI_LDC_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                              mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(0, pUsrData);

    MI_SYS_BUG_ON(3123, pstDevInfo->u32MagicNumber != __MI_LDC_DEV_MAGIC__);

    if (pstChnCurOutputPort->u32ChnId >= MI_LDC_MAX_CHN_NUM)
    {
        DBG_ERR(3125, "Chn %d, overrange >= %d\n", pstChnCurOutputPort->u32ChnId, MI_LDC_MAX_OUTPUTPORT_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }

    if (pstChnCurOutputPort->eModId == E_MI_MODULE_ID_LDC)
    {
        return (pstChnCurOutputPort->u32PortId >= MI_LDC_MAX_OUTPUTPORT_NUM);
    }

    return 1;
}

#define LDC_SET_CFG_RETRY_CNT 100

MI_S32 MI_LDC_IMPL_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pCfgViraddr, MI_U32 u32ConfigSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_MmaBuf_t stCfg;
    MI_S32 s32RetryCnt;

    memset(&stCfg, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));

    LDC_ENTER(3153, "Devid %d, chnid %d", devId, chnId);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3158, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    s32RetryCnt = LDC_SET_CFG_RETRY_CNT + 1;
    stCfg.u32BufSize = u32ConfigSize;
    stCfg.pVirAddr = pCfgViraddr;
retry:
    LDC_CHN_WLOCK(3165, pstChnInfo);

    s32Ret = _MI_LDC_IMPL_UpdateViewRes(pstChnInfo, &stCfg, 1, TRUE);
    if (s32Ret == MI_ERR_LDC_BUSY && --s32RetryCnt)
    {
        LDC_CHN_WUNLOCK(3170, pstChnInfo);
        CamOsMsSleep(2);
        goto retry;
    }

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3176, "Failed to Set Config Retry: %dms Ret: 0x%x\n", LDC_SET_CFG_RETRY_CNT * 2, s32Ret);
    }

    LDC_CHN_WUNLOCK(3181, pstChnInfo);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_SetBatchViewConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_IMPL_MmaBuf_t *pstCfg, MI_U32 u32CfgNum)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_S32 s32RetryCnt;

    LDC_ENTER(3194, "Devid %d, chnid %d", devId, chnId);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3199, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    s32RetryCnt = LDC_SET_CFG_RETRY_CNT + 1;
retry:
    LDC_CHN_WLOCK(3204, pstChnInfo);

    s32Ret = _MI_LDC_IMPL_UpdateViewRes(pstChnInfo, pstCfg, u32CfgNum, FALSE);
    if (s32Ret == MI_ERR_LDC_BUSY && --s32RetryCnt)
    {
        LDC_CHN_WUNLOCK(3209, pstChnInfo);
        CamOsMsSleep(2);
        goto retry;
    }

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3215, "Set Config ERR,Retry: %dms Ret: 0x%x\n", LDC_SET_CFG_RETRY_CNT * 2, s32Ret);
    }

    LDC_CHN_WUNLOCK(3220, pstChnInfo);

    return s32Ret;
}

#define LDC_FREE_MMA_BUF(line, chn, buf)                                       \
    while ((buf)->phyAddr && (buf)->pVirAddr)                                   \
    {                                                                           \
        LDC_FLOW(line, "free mem:%s", #buf);                                    \
        MI_LDC_IMPL_MemFree(chn, buf, TRUE);                                    \
        memset(buf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));                           \
    }

static MI_S32 _MI_LDC_IMPL_UnSetChnAttr(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstTmpChnAttr)
{
    MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr = NULL;

    LDC_ENTER(3228, "");

    if (pstTmpChnAttr)
        pstInerChnAttr = pstTmpChnAttr;
    else
        pstInerChnAttr = &pstChnInfo->stInternalChnAttr;

    LDC_FREE_MMA_BUF(3247, pstChnInfo, &pstInerChnAttr->stConfigBuf);
    if (pstInerChnAttr->eInfoType == MI_LDC_MAPINFOTYPE_DISPMAP)
    {
        LDC_FREE_MMA_BUF(3251, pstChnInfo, &pstInerChnAttr->stDispMapInfo_X);
        LDC_FREE_MMA_BUF(3252, pstChnInfo, &pstInerChnAttr->stDispMapInfo_Y);
    }
    else if (pstInerChnAttr->eInfoType == MI_LDC_MAPINFOTYPE_SENSORCALIB)
    {
        LDC_FREE_MMA_BUF(3255, pstChnInfo, &pstInerChnAttr->stCalibInfo);
    }

    memset(pstInerChnAttr, 0, sizeof(MI_LDC_IMPL_ChnAttr_t));

    if (!pstTmpChnAttr)
    {
        MI_LDC_EPTZ_FreeCfg(pstChnInfo);
        _MI_LDC_IMPL_InvalidateAllViewRes(pstChnInfo);
    }

    LDC_ENTER(3269, "");

    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_IMPL_TryInitAlgo(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ChnAttr_t *pstInerChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bUpdateScreen = FALSE;
    MI_LDC_IMPL_AlgoParam_t *pstParam = NULL;
    MI_LDC_IMPL_MmaBuf_t *pstConfig = NULL;
    MI_S32 s32RetryCnt;

    LDC_ENTER(3281, "");

    MI_SYS_BUG_ON(3283, pstInerChnAttr->eMode == MI_LDC_WORKMODE_LUT);

    pstParam = CamOsMemCalloc(1, sizeof(MI_LDC_IMPL_AlgoParam_t));
    if (!pstParam)
    {
        DBG_ERR(3288, "faild to CamOsMemAlloc pstParam\n");
        return MI_ERR_LDC_NOMEM;
    }

    if (pstInerChnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        pstParam->u16UserSliceNum = pstInerChnAttr->u16UserSliceNum;
    }

    s32Ret = MI_LDC_EPTZ_UpdateCfg(pstChnInfo, pstInerChnAttr, pstParam, &pstConfig, &bUpdateScreen);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3300, "failed to Update Cfg\n");
        goto __exit_func;
    }

    s32RetryCnt = LDC_SET_CFG_RETRY_CNT + 1;
retry:
    LDC_CHN_WLOCK(3305, pstChnInfo);

    if (pstInerChnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = _MI_LDC_IMPL_GetNewViewRes(pstChnInfo);
        if (pstLdcViewRes)
        {
            LDC_CHN_WUNLOCK(3312, pstChnInfo);
            goto __exit_bin;
        }
    }

    s32Ret = _MI_LDC_IMPL_UpdateViewRes(pstChnInfo, pstConfig, pstParam->u16UserSliceNum, !bUpdateScreen);
    if (s32Ret == MI_ERR_LDC_BUSY && --s32RetryCnt)
    {
        LDC_CHN_WUNLOCK(3321, pstChnInfo);
        CamOsMsSleep(2);
        goto retry;
    }

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3327, "Failed to Set Config Retry: %dms Ret: 0x%x\n", LDC_SET_CFG_RETRY_CNT * 2, s32Ret);
    }
    LDC_CHN_WUNLOCK(3329, pstChnInfo);

__exit_bin:
    MI_LDC_EPTZ_PutBin(pstChnInfo, &pstConfig, pstParam->u16UserSliceNum);

__exit_func:
    CamOsMemRelease(pstParam);

    LDC_EXIT(3339, "ret:0x%x", s32Ret);

    return s32Ret;
}

#define LDC_SET_IF_VALID(line, dst, src)            \
    do                                              \
    {                                               \
        LDC_DEBUG(line, #src ": %d", src);          \
        if (src)                                    \
            dst = src;                              \
    } while (0)

#define LDC_ALLOC_AND_COPY(line, chn, name, vaddr, size, buf, ext)                                   \
    if ((vaddr) && (size))                                                                          \
    {                                                                                               \
        LDC_FLOW(line, "try alloc mem:%s, vaddr:%p sz:%d", name, vaddr, size);                      \
        if ((size) + (ext) < (size))                                                                \
        {                                                                                           \
            memset(buf, 0, sizeof(*(buf)));                                                         \
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;                                                      \
            goto __exit_buf;                                                                        \
        }                                                                                           \
        s32Ret = MI_LDC_IMPL_MemAlloc(chn, name, buf, (size) + (ext), TRUE);                        \
        if (s32Ret != MI_SUCCESS)                                                                   \
        {                                                                                           \
            DBG_ERR(line, "failed to alloc mem:%s\n", name);                                        \
            goto __exit_buf;                                                                        \
        }                                                                                           \
        s32Ret = MI_LDC_IMPL_Memcpy((buf)->pVirAddr, vaddr, size, FALSE);                           \
        if (s32Ret != MI_SUCCESS)                                                                   \
        {                                                                                           \
            DBG_ERR(line, "failed to copy mem:%s\n", name);                                         \
            goto __exit_buf;                                                                        \
        }                                                                                           \
        if (ext)                                                                                    \
            ((MI_U8 *)(buf)->pVirAddr)[size] = 0;                                                   \
        LDC_FLOW(line, "alloc mem:%s, vaddr:%p", name, (buf)->pVirAddr);                            \
    }

#define LDC_ALLOC_AND_COPY_MAP(line, chn, name, vaddr, size, buf)                                    \
    if ((vaddr) && (size))                                                                          \
    {                                                                                               \
        LDC_FLOW(line, "try alloc mem:%s, vaddr:%p sz:%d", name, vaddr, size);                      \
        s32Ret = MI_LDC_IMPL_MemAlloc(chn, name, buf, size, TRUE);                                  \
        if (s32Ret != MI_SUCCESS)                                                                   \
        {                                                                                           \
            DBG_ERR(line, "failed to alloc mem:%s\n", name);                                        \
            goto __exit_buf;                                                                        \
        }                                                                                           \
        s32Ret = MI_LDC_IMPL_Memcpy((buf)->pVirAddr, vaddr, size, FALSE);                           \
        if (s32Ret != MI_SUCCESS)                                                                   \
        {                                                                                           \
            DBG_ERR(line, "failed to copy mem:%s\n", name);                                         \
            goto __exit_buf;                                                                        \
        }                                                                                           \
        LDC_FLOW(line, "alloc mem:%s, vaddr:%p", name, (buf)->pVirAddr);                            \
    }

static MI_S32 _MI_LDC_IMPL_SetChnAttr(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_ChnAttr_t *pstUsrChnAttr, MI_LDC_ChnParam_t *pstUsrChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnAttr_t *pstTmpInerChnAttr = NULL;
    MI_LDC_IMPL_ChnAttr_t *pstCurInerChnAttr = &pstChnInfo->stInternalChnAttr;
    MI_LDC_DisplacementMapInfo_t *pstDispMapInfo = NULL;
    MI_LDC_SensorCalibInfo_t *pstCalibInfo = NULL;
    void *pConfigAddr = NULL;
    MI_U32 u32ConfigSize = 0;
    MI_BOOL bUnSetCur = FALSE;

    if (!pstChnInfo || (!pstUsrChnAttr && !pstUsrChnParam))
    {
        DBG_ERR(3362, "Invalid Param: 0x%x 0x%x 0x%x\n", pstChnInfo, pstUsrChnAttr, pstUsrChnParam);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    pstTmpInerChnAttr = CamOsMemCalloc(1, sizeof(MI_LDC_IMPL_ChnAttr_t));
    if (!pstTmpInerChnAttr)
    {
        DBG_ERR(3369, "failed to alloc A pstTmpInerChnAttr\n");
        return MI_ERR_LDC_NOMEM;
    }
    memcpy(pstTmpInerChnAttr, pstCurInerChnAttr, sizeof(MI_LDC_IMPL_ChnAttr_t));

    if (pstUsrChnAttr)
    {
        LDC_FLOW(3386, "Set ChnAttr");
        LDC_SET_IF_VALID(3387, pstTmpInerChnAttr->eMode, pstUsrChnAttr->eMode);
        if (pstTmpInerChnAttr->eMode == MI_LDC_WORKMODE_LUT)
            goto __exit_func;

        if (pstTmpInerChnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
        {
            if (pstUsrChnAttr->u16UserSliceNum == 0 || pstUsrChnAttr->u16UserSliceNum > MI_LDC_MAX_VIEW_NUM)
            {
                DBG_ERR(3397, "Invalid SliceNum:%d \n", pstUsrChnAttr->u16UserSliceNum);
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                goto __exit_func;
            }

            if (pstUsrChnAttr->bUseProjection3x3Matrix)
                memcpy(pstTmpInerChnAttr->as32Projection3x3Matrix, pstUsrChnAttr->as32Projection3x3Matrix,
                       sizeof(pstTmpInerChnAttr->as32Projection3x3Matrix));
        }
        LDC_SET_IF_VALID(3407, pstTmpInerChnAttr->bUseProjection3x3Matrix, pstUsrChnAttr->bUseProjection3x3Matrix);
        LDC_SET_IF_VALID(3408, pstTmpInerChnAttr->u16UserSliceNum, pstUsrChnAttr->u16UserSliceNum);
        LDC_SET_IF_VALID(3409, pstTmpInerChnAttr->u16FocalLength, pstUsrChnAttr->u16FocalLength);

        pstChnInfo->stDebug.bUseHardEIS = FALSE;

        LDC_SET_IF_VALID(3416, pstTmpInerChnAttr->eInfoType, pstUsrChnAttr->eInfoType);
        pstDispMapInfo = &pstUsrChnAttr->stDispMapInfo;
        pstCalibInfo = &pstUsrChnAttr->stCalibInfo;
        pConfigAddr = pstUsrChnAttr->pConfigAddr;
        u32ConfigSize = pstUsrChnAttr->u32ConfigSize;
    }
    else
    {
        LDC_FLOW(3436, "Set ChnParam");
        if (pstTmpInerChnAttr->eMode == MI_LDC_WORKMODE_LUT)
            goto __exit_func;

        if (pstTmpInerChnAttr->eMode == MI_LDC_WORKMODE_DIS_GYRO)
        {
            if (pstTmpInerChnAttr->u16UserSliceNum == 0 || pstTmpInerChnAttr->u16UserSliceNum > MI_LDC_MAX_VIEW_NUM)
            {
                DBG_ERR(3446, "Invalid SliceNum:%d \n", pstTmpInerChnAttr->u16UserSliceNum);
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                goto __exit_func;
            }

            if (pstUsrChnParam->bUseProjection3x3Matrix)
                memcpy(pstTmpInerChnAttr->as32Projection3x3Matrix, pstUsrChnParam->as32Projection3x3Matrix,
                       sizeof(pstTmpInerChnAttr->as32Projection3x3Matrix));
            LDC_SET_IF_VALID(3456, pstTmpInerChnAttr->bUseProjection3x3Matrix, pstUsrChnParam->bUseProjection3x3Matrix);
        }
        pstDispMapInfo = &pstUsrChnParam->stDispMapInfo;
        pstCalibInfo = &pstUsrChnParam->stCalibInfo;
        pConfigAddr = pstUsrChnParam->pConfigAddr;
        u32ConfigSize = pstUsrChnParam->u32ConfigSize;
    }

    LDC_ALLOC_AND_COPY(3490, pstChnInfo, "config_buf", pConfigAddr, u32ConfigSize, &pstTmpInerChnAttr->stConfigBuf, 1);
    switch (pstTmpInerChnAttr->eInfoType)
    {
        case MI_LDC_MAPINFOTYPE_DISPMAP:
            memset(&pstTmpInerChnAttr->stCalibInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
            LDC_ALLOC_AND_COPY_MAP(3495, pstChnInfo, "dispmap_x", pstDispMapInfo->pXmapAddr, pstDispMapInfo->u32XmapSize,
                                   &pstTmpInerChnAttr->stDispMapInfo_X);
            LDC_ALLOC_AND_COPY_MAP(3497, pstChnInfo, "dispmap_y", pstDispMapInfo->pYmapAddr, pstDispMapInfo->u32YmapSize,
                                   &pstTmpInerChnAttr->stDispMapInfo_Y);
            break;
        case MI_LDC_MAPINFOTYPE_SENSORCALIB:
            memset(&pstTmpInerChnAttr->stDispMapInfo_X, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
            memset(&pstTmpInerChnAttr->stDispMapInfo_Y, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
            LDC_ALLOC_AND_COPY_MAP(3501, pstChnInfo, "sensorcalib", pstCalibInfo->pCalibPolyBinAddr, pstCalibInfo->u32CalibPolyBinSize,
                                   &pstTmpInerChnAttr->stCalibInfo);
            break;
        default:
            DBG_ERR(3505, "no support such map mode:%d\n", pstTmpInerChnAttr->eInfoType);
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            goto __exit_buf;
    }

    s32Ret = _MI_LDC_IMPL_TryInitAlgo(pstChnInfo, pstTmpInerChnAttr);

__exit_buf:
    if (s32Ret != MI_SUCCESS)
    {
        if (!pConfigAddr || !u32ConfigSize
            || !memcmp(&pstTmpInerChnAttr->stConfigBuf, &pstCurInerChnAttr->stConfigBuf, sizeof(MI_LDC_IMPL_MmaBuf_t)))
            memset(&pstTmpInerChnAttr->stConfigBuf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));

        switch (pstTmpInerChnAttr->eInfoType)
        {
            case MI_LDC_MAPINFOTYPE_DISPMAP:
                if (!pstDispMapInfo->pXmapAddr || !pstDispMapInfo->u32XmapSize
                || !memcmp(&pstTmpInerChnAttr->stDispMapInfo_X, &pstCurInerChnAttr->stDispMapInfo_X, sizeof(MI_LDC_IMPL_MmaBuf_t)))
                    memset(&pstTmpInerChnAttr->stDispMapInfo_X, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
                if (!pstDispMapInfo->pYmapAddr || !pstDispMapInfo->u32YmapSize
                || !memcmp(&pstTmpInerChnAttr->stDispMapInfo_Y, &pstCurInerChnAttr->stDispMapInfo_Y, sizeof(MI_LDC_IMPL_MmaBuf_t)))
                    memset(&pstTmpInerChnAttr->stDispMapInfo_Y, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
                break;
            case MI_LDC_MAPINFOTYPE_SENSORCALIB:
                if (!pstCalibInfo->pCalibPolyBinAddr || !pstCalibInfo->u32CalibPolyBinSize
                || !memcmp(&pstTmpInerChnAttr->stCalibInfo, &pstCurInerChnAttr->stCalibInfo, sizeof(MI_LDC_IMPL_MmaBuf_t)))
                    memset(&pstTmpInerChnAttr->stCalibInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
                break;
            default:
                DBG_ERR(3542, "no support such map mode:%d\n", pstTmpInerChnAttr->eInfoType);
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                break;
        }

        LDC_FLOW(3546, "unset Tmp ChnAttr");
        _MI_LDC_IMPL_UnSetChnAttr(pstChnInfo, pstTmpInerChnAttr);
        goto __exit_func;
    }

    if (!pConfigAddr || !u32ConfigSize)
        memset(&pstCurInerChnAttr->stConfigBuf, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));

    switch (pstCurInerChnAttr->eInfoType)
    {
        case MI_LDC_MAPINFOTYPE_DISPMAP:
            if (!pstDispMapInfo->pXmapAddr || !pstDispMapInfo->u32XmapSize)
                memset(&pstCurInerChnAttr->stDispMapInfo_X, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
            if (!pstDispMapInfo->pYmapAddr || !pstDispMapInfo->u32YmapSize)
                memset(&pstCurInerChnAttr->stDispMapInfo_Y, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
            break;
        case MI_LDC_MAPINFOTYPE_SENSORCALIB:
            if (!pstCalibInfo->pCalibPolyBinAddr || !pstCalibInfo->u32CalibPolyBinSize)
                memset(&pstCurInerChnAttr->stCalibInfo, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));
            break;
        default:
            DBG_ERR(3576, "no support such map mode:%d\n", pstCurInerChnAttr->eInfoType);
            s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
            break;
    }

    bUnSetCur = TRUE;

__exit_func:
    if (s32Ret == MI_SUCCESS)
    {
        LDC_CHN_WLOCK(3580, pstChnInfo);
        if (bUnSetCur)
            _MI_LDC_IMPL_UnSetChnAttr(pstChnInfo, pstCurInerChnAttr);
        memcpy(pstCurInerChnAttr, pstTmpInerChnAttr, sizeof(MI_LDC_IMPL_ChnAttr_t));
        LDC_CHN_WUNLOCK(3580, pstChnInfo);
    }
    CamOsMemRelease(pstTmpInerChnAttr);

    LDC_EXIT(3594, "ret:0x%x", s32Ret);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_GetChnAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnAttr)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    MI_LDC_IMPL_ChnAttr_t *pstInerChannel = NULL;

    if (!pstChnInfo)
    {
        DBG_ERR(3606, "Dev%d Channel:%d No Create.\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    LDC_CHN_RLOCK(3609, pstChnInfo);
    pstInerChannel = &pstChnInfo->stInternalChnAttr;
    pstChnAttr->eMode = pstInerChannel->eMode;
    pstChnAttr->bUseProjection3x3Matrix = pstInerChannel->bUseProjection3x3Matrix;
    memcpy(pstChnAttr->as32Projection3x3Matrix, pstInerChannel->as32Projection3x3Matrix, sizeof(pstChnAttr->as32Projection3x3Matrix));
    pstChnAttr->u16UserSliceNum = pstInerChannel->u16UserSliceNum;
    pstChnAttr->u16FocalLength = pstInerChannel->u16FocalLength;
    pstChnAttr->eInfoType = pstInerChannel->eInfoType;
    LDC_CHN_RUNLOCK(3617, pstChnInfo);

    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_SetChnParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    LDC_ENTER(3626, "dev:%d chn%d", devId, chnId);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3631, "Dev%d Channel:%d No Create.\n", devId, chnId);
        return MI_ERR_LDC_FAIL;
    }

    CamOsTsemDown(&pstChnInfo->stCfgMutex);
    s32Ret = _MI_LDC_IMPL_SetChnAttr(pstChnInfo, NULL, pstChnParam);
    CamOsTsemUp(&pstChnInfo->stCfgMutex);

    LDC_EXIT(3637, "");

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_DoLutDirectTask(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_LutTaskAttr_t *pstLutTask)
{
    DBG_ERR(3758, "No Support This Function\n");

    return MI_ERR_LDC_BUSY;
}

static MI_S32 _MI_LDC_IMPL_StartChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_BOOL bExternal)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32PassId = 0, u32PortId = 0;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_SYS_FrameBufExtraConfig_t stLdcBufExtCfg = {0};

    LDC_ENTER(3771, "dev %d chn %d", devId, chnId);

    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        DBG_ERR(3776, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3783, "Invalid channel id: %d.\n", chnId);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    LDC_CHN_WLOCK(3787, pstChnInfo);
    if (pstChnInfo->eStatus == E_MI_LDC_CHANNEL_STATUS_START)
    {
        DBG_WRN(3790, "channel %d, have start \n", chnId);
        LDC_CHN_WUNLOCK(3791, pstChnInfo);
        return MI_SUCCESS;
    }
    pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_START;
    LDC_CHN_WUNLOCK(3795, pstChnInfo);

    if (!bExternal)
    {
        mi_sys_EnableInputPort(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId);
        mi_sys_EnableOutputPort(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId);
        mi_sys_EnableChannel(pstDevInfo->hDevSysHandle, chnId);

        stLdcBufExtCfg.u16BufHAlignment = 32;
        stLdcBufExtCfg.u16BufVAlignment = 2;
        stLdcBufExtCfg.u16BufChromaAlignment = 1;
        stLdcBufExtCfg.bClearPadding = FALSE;
        mi_sys_SetInputPortBufExtConf(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId, &stLdcBufExtCfg);

        stLdcBufExtCfg.u16BufHAlignment = 16;
        stLdcBufExtCfg.u16BufVAlignment = 2;
        stLdcBufExtCfg.u16BufChromaAlignment = 1;
        stLdcBufExtCfg.bClearPadding = TRUE;
        mi_sys_SetOutputPortBufExtConf(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId, &stLdcBufExtCfg);
        mi_sys_SetOutputPortBufClearConf(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId, TRUE);
    }

    LDC_EXIT(3820, "ret: 0x%x ", s32Ret);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_StartChannelWrap(devId, chnId, FALSE);
}

MI_S32 MI_LDC_IMPL_StartChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_StartChannelWrap(devId, chnId, TRUE);
}

static MI_S32 _MI_LDC_IMPL_StopChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_BOOL bExternal)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32PassId = 0, u32PortId = 0;
    MI_U8 u8AtomCnt = 51;

    LDC_ENTER(3841, "chn%d", chnId);

    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        DBG_ERR(3846, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3853, "chn %d not created.\n", chnId);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    LDC_CHN_WLOCK(3857, pstChnInfo);
    if (pstChnInfo->eStatus != E_MI_LDC_CHANNEL_STATUS_START)
    {
        DBG_WRN(3860, "channel %d, not start \n", chnId);
        LDC_CHN_WUNLOCK(3861, pstChnInfo);
        return s32Ret;
    }

    pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_STOP;

    while (CamOsAtomicRead(&pstChnInfo->stAtomTask))
    {
        if (--u8AtomCnt == 0)
        {
            DBG_WRN(3875, "try 50, mhal not return buffer, or maybe LDC always can get buffer\n");
            break;
        }

        LDC_CHN_WUNLOCK(3878, pstChnInfo);
        CamOsMsSleep(5);
        LDC_CHN_WLOCK(3880, pstChnInfo);
    }
    LDC_CHN_WUNLOCK(3882, pstChnInfo);

    if (!bExternal)
    {
        mi_sys_DisableChannel(pstDevInfo->hDevSysHandle, chnId);
        mi_sys_DisableOutputPort(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId);
        mi_sys_DisableInputPort(pstDevInfo->hDevSysHandle, chnId, u32PassId, u32PortId);
    }

    LDC_EXIT(3892, "");

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_StopChannelWrap(devId, chnId, FALSE);
}

MI_S32 MI_LDC_IMPL_StopChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_StopChannelWrap(devId, chnId, TRUE);
}

MI_S32 MI_LDC_IMPL_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstGetOutputAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8Port = 0;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;

    LDC_ENTER(3913, "");

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3918, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(3922, pstChnInfo);
    pstLdcViewRes = _MI_LDC_IMPL_GetNewViewRes(pstChnInfo);
    if (!pstLdcViewRes || !pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr)
    {
        DBG_ERR(3926, "Ldc on mode, not load table, cant get output attr, %p\n", pstLdcViewRes);
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_unlock;
    }
    else
    {
        MI_LDC_BIN_Config_t *pstViewInfo = pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
        MI_LDC_IMPL_OutPortInfo_t *pstOutPortInfo = &pstChnInfo->stOutPortInfo[u8Port];

        pstGetOutputAttr->u16Width = pstViewInfo->stHeader.stSclOutImage.u16Width;
        pstGetOutputAttr->u16Height = pstViewInfo->stHeader.stSclOutImage.u16Height;
        pstGetOutputAttr->ePixelFmt = pstOutPortInfo->stPortMode.ePixelFmt;
    }

    LDC_EXIT(3940, "chn %d, portattr(%d,%d,%d) ", chnId, pstGetOutputAttr->u16Width, pstGetOutputAttr->u16Height,
             pstGetOutputAttr->ePixelFmt);

__exit_unlock:
    LDC_CHN_RUNLOCK(3944, pstChnInfo);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstSetOutputAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8Port;
    MI_LDC_IMPL_OutPortInfo_t *pstOutPortInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    LDC_ENTER(3954, "chn %d, portattr(%d, %d, %d) ", chnId, pstSetOutputAttr->u16Width, pstSetOutputAttr->u16Height,
              pstSetOutputAttr->ePixelFmt);

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(3960, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_WLOCK(3964, pstChnInfo);
    if (pstChnInfo->stInternalChnAttr.eMode != MI_LDC_WORKMODE_LUT)
    {
        for (u8Port = 0; u8Port < MI_LDC_MAX_OUTPUTPORT_NUM; u8Port++)
        {
            pstOutPortInfo = &pstChnInfo->stOutPortInfo[u8Port];
            if (_MI_LDC_IMPL_ConvertSysFmt2WdmaFmt(pstSetOutputAttr->ePixelFmt) == MHAL_LDC_WDMA_FMT_NUM)
            {
                s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
                break;
            }
            LDC_INFO(3971, "set output fmt:%d ", pstSetOutputAttr->ePixelFmt);
            pstOutPortInfo->bYuyvOutput = (pstSetOutputAttr->ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && g_bYuyvOutput);
            if (pstSetOutputAttr->ePixelFmt != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || g_bYuyvOutput)
                pstOutPortInfo->stPortMode.ePixelFmt = pstSetOutputAttr->ePixelFmt;
        }
    }
    LDC_CHN_WUNLOCK(3988, pstChnInfo);

    LDC_EXIT(3990, "");

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_GetInputRect(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_WindowRect_t *pstSrcRect)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;
    MI_LDC_BIN_Config_t *pstLdcViewBin = NULL;

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        DBG_ERR(4004, "dev %d chn %d not created\n", devId, chnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(4008, pstChnInfo);
    pstLdcViewRes = _MI_LDC_IMPL_GetNewViewRes(pstChnInfo);
    if (!pstLdcViewRes)
        goto __exit_err;

    pstLdcViewBin = pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
    if (!pstLdcViewBin)
    {
        DBG_ERR(4019, "chn %d, viewid 0, table info null \n", chnId);
        goto __exit_err;
    }

    if (!pstSrcRect)
    {
        DBG_ERR(4026, "chn %d, param null \n", chnId);
        goto __exit_err;
    }

    pstSrcRect->u16X = pstLdcViewBin->stHeader.stLdcInputImage.u16StartX;
    pstSrcRect->u16Y = pstLdcViewBin->stHeader.stLdcInputImage.u16StartY;
    pstSrcRect->u16Width = pstLdcViewBin->stHeader.stLdcInputImage.u16Width;
    pstSrcRect->u16Height = pstLdcViewBin->stHeader.stLdcInputImage.u16Height;

    LDC_TRACE(pstChnInfo, LDC_TRACE_VIEW_RES, "trace", 4036, "input: %d %d %d %d ", pstSrcRect->u16X, pstSrcRect->u16Y, pstSrcRect->u16Width,
              pstSrcRect->u16Height);
    goto __exit_unlock;

__exit_err:
    s32Ret = MI_ERR_LDC_NULL_PTR;

__exit_unlock:
    LDC_CHN_RUNLOCK(4039, pstChnInfo);

    return s32Ret;
}

static MI_S32 _MI_LDC_IMPL_ProcOnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(u32DevId, pUsrData);
    MHAL_LDC_PARAM_INIT_T stParam;

    memset(&stParam, 0, sizeof(MHAL_LDC_PARAM_INIT_T));

    MI_SYS_BUG_ON(4050, handle.OnPrintOut == NULL);
    MI_SYS_BUG_ON(4051, pstDevInfo == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC DEV info --------------------------------\n");

    handle.OnPrintOut(handle, "%7s%12s%8s%8s%11s%12s%10s\n", "DevID", "IRQ_Enable", "IsrCnt", "IsrNum", "TotBlkNum", "FramDonCnt", "cmdqif");

    handle.OnPrintOut(handle, "%7d", u32DevId);
    handle.OnPrintOut(handle, "%12d", pstDevInfo->bEnbaleIrq);
    handle.OnPrintOut(handle, "%8d", pstDevInfo->u32IsrCnt);
    handle.OnPrintOut(handle, "%8d", pstDevInfo->u32LdcIrqNum);
    handle.OnPrintOut(handle, "%11d", pstDevInfo->u32LdcTotalBlkNum);
    handle.OnPrintOut(handle, "%12d", pstDevInfo->u32FrameDoneCnt);
    handle.OnPrintOut(handle, "%10p", pstDevInfo->pstLdcCmdQInf);

    stParam.stVerCtl.u32Size = sizeof(MHAL_LDC_PARAM_INIT_T);
    stParam.stVerCtl.u32Version = 1;

    handle.OnPrintOut(handle, "\n%14s%14s%14s%14s%14s\n", "HalInFrmCnt", "HalDoneFrmCnt", "HalDoneBlkCnt", "HalIsrDoneCnt", "HalIsrErrCnt");

    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 2, &stParam);
    handle.OnPrintOut(handle, "%14d", stParam.u32Val);

    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 3, &stParam);
    handle.OnPrintOut(handle, "%14d", stParam.u32Val);

    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 4, &stParam);
    handle.OnPrintOut(handle, "%14d", stParam.u32Val);

    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 6, &stParam);
    handle.OnPrintOut(handle, "%14d", stParam.u32Val);

    MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 7, &stParam);
    handle.OnPrintOut(handle, "%14d", stParam.u32Val);

    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC dev %d info --------------------------------\n", u32DevId);

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_ProcOnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32ChnId;
    MI_U32 u32ViewId;
    MI_U8 u8BlkId;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;
    MI_LDC_BIN_Config_t *pstViewInfo = NULL;

    MI_SYS_BUG_ON(4103, pUsrData == NULL);
    MI_SYS_BUG_ON(4104, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC CHN info --------------------------------\n");

    handle.OnPrintOut(handle, "%7s%10s%8s%11s%7s%7s%10s%11s%6s\n", "ChnId", "workmode", "status", "InputWH", "pixel", "stride", "InBufCnt",
                      "InTodoCnt", "atom");

    for (u32ChnId = 0; u32ChnId < MI_LDC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
        if (!pstChnInfo)
            continue;

        LDC_CHN_RLOCK(4117, pstChnInfo);
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%10s", (pstChnInfo->stInternalChnAttr.eMode == MI_LDC_WORKMODE_LDC)
                                              ? "ldc"
                                              : ((pstChnInfo->stInternalChnAttr.eMode == MI_LDC_WORKMODE_LUT)
                                                     ? "lut"
                                                     : ((pstChnInfo->stInternalChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO) ? "dis-gyro" : "Unknown")));
        handle.OnPrintOut(handle, "%8d", pstChnInfo->eStatus);
        handle.OnPrintOut(handle, "(%4dx%4d)", pstChnInfo->stSrcWin.u16Width, pstChnInfo->stSrcWin.u16Height);
        handle.OnPrintOut(handle, "%7d", pstChnInfo->stSrcWin.ePixelFormat);
        handle.OnPrintOut(handle, "%7d", pstChnInfo->stSrcWin.u32Stride[0]);
        handle.OnPrintOut(handle, "%10llu", pstChnInfo->u64GetInputBufferCnt);
        handle.OnPrintOut(handle, "%11llu", pstChnInfo->u64GetInputBufferTodoCnt);
        handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstChnInfo->stAtomTask));
        handle.OnPrintOut(handle, "\n");
        LDC_CHN_RUNLOCK(4128, pstChnInfo);
    }

    handle.OnPrintOut(handle, "%11s%11s%11s%11s%11s%11s%10s\n", "EptzInit", "OneBinSz", "OneBin", "TotalBin", "LdcDone", "EnqTDeq", "BlendT");

    for (u32ChnId = 0; u32ChnId < MI_LDC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
        if (!pstChnInfo)
            continue;

        LDC_CHN_RLOCK(4140, pstChnInfo);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stEptzInit.u64TraceEnd);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stOneBincalcSize.u64TraceEnd);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stOneBinGenTime.u64TraceEnd);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stBinGenTotalTime.u64TraceEnd);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stLdcDoneTime.u64TraceEnd);
        handle.OnPrintOut(handle, "%9lluus", pstChnInfo->stDebug.stFrameDoneTime.u64TraceEnd);
        handle.OnPrintOut(handle, "%8lluus", pstChnInfo->stDebug.stBlendingTime.u64TraceEnd);
        handle.OnPrintOut(handle, "\n");
        LDC_CHN_RUNLOCK(4149, pstChnInfo);
    }

    handle.OnPrintOut(handle, "\nLDC Table Info:\n");
    for (u32ChnId = 0; u32ChnId < MI_LDC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
        if (!pstChnInfo)
            continue;

        LDC_CHN_RLOCK(4161, pstChnInfo);
        for (u32ViewId = 0; u32ViewId < MI_LDC_MAX_VIEW_NUM; u32ViewId++)
        {
            pstLdcViewRes = _MI_LDC_IMPL_GetNewViewRes(pstChnInfo);
            if (!pstLdcViewRes || !(pstViewInfo = pstLdcViewRes->stLdcViewInfo[u32ViewId].stLdcViewBinInfo.pVirAddr))
                continue;

            handle.OnPrintOut(handle, "%7s%8s%8s%9s%8s%8s%6s\n", "ChnId", "viewId", "mode", "NumRuns", "ImgFmt", "OpMode", "flip");

            handle.OnPrintOut(handle, "%7d", u32ChnId);
            handle.OnPrintOut(handle, "%8d", pstViewInfo->stHeader.u32Id);
            handle.OnPrintOut(handle, "%8s", _MI_LDC_IMPL_TransLdcMode2Str(pstViewInfo->stHeader.stPreHeader.mode));
            handle.OnPrintOut(handle, "%9d", pstViewInfo->stHeader.u32NumRuns);
            handle.OnPrintOut(handle, "%8d", pstViewInfo->stHeader.eImgFmt);
            handle.OnPrintOut(handle, "%8d", pstViewInfo->stHeader.eOpMode);
            handle.OnPrintOut(handle, "%6d", pstViewInfo->stHeader.eFlipMode);

            handle.OnPrintOut(handle, "\n%20s%20s%20s%13s\n", "InSize", "ViewSize", "OutSize", "ViewTime");
            handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stHeader.stLdcInputImage.u16StartX,
                              pstViewInfo->stHeader.stLdcInputImage.u16StartY, pstViewInfo->stHeader.stLdcInputImage.u16Width,
                              pstViewInfo->stHeader.stLdcInputImage.u16Height);
            handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stHeader.stLdcOutputImage.u16StartX,
                              pstViewInfo->stHeader.stLdcOutputImage.u16StartY, pstViewInfo->stHeader.stLdcOutputImage.u16Width,
                              pstViewInfo->stHeader.stLdcOutputImage.u16Height);
            handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stHeader.stSclOutImage.u16StartX,
                              pstViewInfo->stHeader.stSclOutImage.u16StartY, pstViewInfo->stHeader.stSclOutImage.u16Width,
                              pstViewInfo->stHeader.stSclOutImage.u16Height);
            handle.OnPrintOut(handle, "(%10lluus)", pstChnInfo->stDebug.stViewTime[u32ViewId].u64TraceEnd);

            handle.OnPrintOut(handle, "\n");
            if (pstViewInfo->stHeader.u32NumRuns > 200)
            {
                handle.OnPrintOut(handle, "chn %d, view %d, blk num %d too much, procfs no support \n", u32ChnId, u32ViewId,
                                  pstViewInfo->stHeader.u32NumRuns);
                continue;
            }

            handle.OnPrintOut(handle, "\n%20s%20s%20s%12s%12s%10s%9s\n", "InBlk", "OutBlk", "SclBlk", "XYScale", "DeltaXY", "Crop-En", "BlkTime");
            for (u8BlkId = 0; u8BlkId < pstViewInfo->stHeader.u32NumRuns; u8BlkId++)
            {
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stBlkConf[u8BlkId].stInBlock.u16StartX,
                                  pstViewInfo->stBlkConf[u8BlkId].stInBlock.u16StartY, pstViewInfo->stBlkConf[u8BlkId].stInBlock.u16Width,
                                  pstViewInfo->stBlkConf[u8BlkId].stInBlock.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stBlkConf[u8BlkId].stOutBlock.u16StartX,
                                  pstViewInfo->stBlkConf[u8BlkId].stOutBlock.u16StartY, pstViewInfo->stBlkConf[u8BlkId].stOutBlock.u16Width,
                                  pstViewInfo->stBlkConf[u8BlkId].stOutBlock.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d,%04d,%04d)", pstViewInfo->stBlkConf[u8BlkId].stSclBlock.u16StartX,
                                  pstViewInfo->stBlkConf[u8BlkId].stSclBlock.u16StartY, pstViewInfo->stBlkConf[u8BlkId].stSclBlock.u16Width,
                                  pstViewInfo->stBlkConf[u8BlkId].stSclBlock.u16Height);
                handle.OnPrintOut(handle, "(%04d,%04d)", pstViewInfo->stBlkConf[u8BlkId].stScale.u8XScale,
                                  pstViewInfo->stBlkConf[u8BlkId].stScale.u8YScale);
                handle.OnPrintOut(handle, "(%04d,%04d)", pstViewInfo->stBlkConf[u8BlkId].stDeltaBase.u8DeltaBaseX,
                                  pstViewInfo->stBlkConf[u8BlkId].stDeltaBase.u8DeltaBaseY);
                handle.OnPrintOut(handle, "(%04d)", pstViewInfo->stBlkConf[u8BlkId].bOutCropEn);
                handle.OnPrintOut(handle, "(%07lluus)", pstChnInfo->stDebug.stTrigToDoneTime[u32ViewId][u8BlkId].u64TraceEnd);
                handle.OnPrintOut(handle, "\n");
            }
        }
        LDC_CHN_RUNLOCK(4233, pstChnInfo);
    }

    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC CHN info -------------------------------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_ProcOnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(u32DevId, pUsrData);

    MI_SYS_BUG_ON(4246, pstDevInfo == NULL);
    MI_SYS_BUG_ON(4247, pUsrData == NULL);
    MI_SYS_BUG_ON(4248, handle.OnPrintOut == NULL);

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_ProcOnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32ChnId;
    MI_U8 u8PortId;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_OutPortInfo_t *pstOutPortInfo = NULL;

    MI_SYS_BUG_ON(4259, pUsrData == NULL);
    MI_SYS_BUG_ON(4260, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump LDC OUTPUT PORT info -----------------------\n");

    handle.OnPrintOut(handle, "%7s%8s%7s%9s%9s%15s%13s%18s%5s%8s\n", "ChnId", "PortId", "Pixel", "OutputW", "OutputH", "GetOputBufCnt",
                      "FailOBufCnt", "FinishOputBufCnt", "fps", "OVTcnt");

    for (u32ChnId = 0; u32ChnId < MI_LDC_MAX_CHN_NUM; u32ChnId++)
    {
        for (u8PortId = 0; u8PortId < MI_LDC_MAX_OUTPUTPORT_NUM; u8PortId++)
        {
            pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
            if (!pstChnInfo)
                break;

            LDC_CHN_RLOCK(4274, pstChnInfo);
            pstOutPortInfo = &pstChnInfo->stOutPortInfo[u8PortId];
            handle.OnPrintOut(handle, "%7d", u32ChnId);
            handle.OnPrintOut(handle, "%8d", u8PortId);
            handle.OnPrintOut(handle, "%7d", pstOutPortInfo->stPortMode.ePixelFmt);
            handle.OnPrintOut(handle, "%9d", pstOutPortInfo->stPortMode.u16Width);
            handle.OnPrintOut(handle, "%9d", pstOutPortInfo->stPortMode.u16Height);
            handle.OnPrintOut(handle, "%15llu", pstOutPortInfo->u64GetOutputBufferCnt);
            handle.OnPrintOut(handle, "%13llu", pstOutPortInfo->u64GetOutputBuffFailCnt);
            handle.OnPrintOut(handle, "%18llu", pstOutPortInfo->u64FinishOutputBufferCnt);
            handle.OnPrintOut(handle, "%5d", pstOutPortInfo->u8PortFps);
            handle.OnPrintOut(handle, "%8llu", pstOutPortInfo->u64OverTimeCnt);
            LDC_CHN_RUNLOCK(4287, pstChnInfo);
        }
    }

    handle.OnPrintOut(handle, "\r\n-------------------------- End dump LDC OUTPUT PORT info -------------------------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_ProcDumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(u32DevId, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32ChnId;
    MI_U16 u16DumpCnt;

    MI_SYS_BUG_ON(4307, pstDevInfo == NULL);
    MI_SYS_BUG_ON(4308, pUsrData == NULL);

    if (argc != 4)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u32ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, u32ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u32ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(4324, pstChnInfo);
    u16DumpCnt = CamOsStrtoul((char *)args[2], NULL, 10);
    if (u16DumpCnt == 0xFFFF)
    {
        handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", u16DumpCnt);
        LDC_CHN_RUNLOCK(4333, pstChnInfo);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstChnInfo->stDebug.s32DumpOutStrmCnt = u16DumpCnt;

    if (strlen((char *)args[3]) + 30 > sizeof(pstChnInfo->stDebug.s8DumpOutStrmPath))
    {
        handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", args[3] + 30, sizeof(pstChnInfo->stDebug.s8DumpOutStrmPath));
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
    }
    else
    {
        handle.OnPrintOut(handle, "ChanID %d DumpTaskFileNum %d filepath %s \n", u32ChnId, u16DumpCnt,
                          strcpy((char *)pstChnInfo->stDebug.s8DumpOutStrmPath, (char *)args[3]));
        s32Ret = MI_SUCCESS;
    }
    LDC_CHN_RUNLOCK(4349, pstChnInfo);

    return s32Ret;
}

static MI_S32 _MI_LDC_IMPL_ProcDumpViewTableBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    char as8FileName[128] = {0};
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(u32DevId, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_ViewRes_t *pstLdcViewRes = NULL;
    MI_U32 u32ChnId;
    MI_U8 u8ViewId;
    MI_U32 u32Index;
    MI_U32 u32PathLen, u32NameLen;

    MI_SYS_BUG_ON(4365, pstDevInfo == NULL);
    MI_SYS_BUG_ON(4366, pUsrData == NULL);

    if (argc != 4)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    if (!strcasecmp((char *)args[2], "all"))
        u8ViewId = 0xFF;
    else
        u8ViewId = CamOsStrtoul((char *)args[2], NULL, 10);

    sprintf(as8FileName, "/ldc_chn%d_view%02d_table.bin", 0, MI_LDC_MAX_VIEW_NUM);
    u32PathLen = strlen((char *)args[3]);
    u32NameLen = strlen(as8FileName);
    if (u32PathLen + u32NameLen > sizeof(as8FileName))
    {
        handle.OnPrintOut(handle, "File Name Invalid: len (%d %d %d).\n", u32NameLen, u32PathLen, u32NameLen);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u32ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, u32ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u32ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(4403, pstChnInfo);
    pstLdcViewRes = _MI_LDC_IMPL_GetNewViewRes(pstChnInfo);
    if (!pstLdcViewRes)
    {
        LDC_CHN_RUNLOCK(4407, pstChnInfo);
        handle.OnPrintOut(handle, "Ldc Chn%d Cannot Find ViewCfg.\n", u32ChnId);
        return MI_ERR_LDC_FAIL;
    }

    for (u32Index = 0; u32Index < MI_LDC_MAX_VIEW_NUM; u32Index++)
    {
        if (u8ViewId == u32Index || u8ViewId == 0xFF)
        {
            if (pstLdcViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.pVirAddr)
            {
                sprintf(as8FileName, "%s/ldc_chn%d_view%d_table.bin", args[3], u32ChnId, u32Index);
                MI_LDC_IMPL_WriteFile(as8FileName, pstLdcViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.pVirAddr,
                                      pstLdcViewRes->stLdcViewInfo[u32Index].stLdcViewBinInfo.u32BufSize, 0);
            }
            else if (u8ViewId == u32Index)
            {
                handle.OnPrintOut(handle, "Ldc Chn%d Cannot find view %d\n", u32ChnId, u8ViewId);
            }
        }
    }
    LDC_CHN_RUNLOCK(4434, pstChnInfo);

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_ProcSetOutputAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(u32DevId, pUsrData);
    MI_U8 u8ChnId;
    MI_LDC_OutputPortAttr_t stOutputAttr = {0};

    MI_SYS_BUG_ON(4445, handle.OnPrintOut == NULL);
    MI_SYS_BUG_ON(4447, argc == 0);
    MI_SYS_BUG_ON(4448, pstDevInfo == NULL);
    MI_SYS_BUG_ON(4449, pUsrData == NULL);
    u8ChnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    stOutputAttr.u16Width = CamOsStrtoul((char *)argv[2], NULL, 10);
    stOutputAttr.u16Height = CamOsStrtoul((char *)argv[3], NULL, 10);
    stOutputAttr.ePixelFmt = CamOsStrtoul((char *)argv[4], NULL, 10);

    MI_LDC_IMPL_SetOutputPortAttr(0, u8ChnId, &stOutputAttr);

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_ProcLoopInputBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(u32DevId, pUsrData);
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32ChnId;
    MI_U16 u16LoopCnt;

    MI_SYS_BUG_ON(4469, pstDevInfo == NULL);
    MI_SYS_BUG_ON(4470, pUsrData == NULL);
    if (argc != 3)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u32ChnId = CamOsStrtoul((char *)argv[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(pstDevInfo->u32DevId, u32ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u32ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(4485, pstChnInfo);
    u16LoopCnt = CamOsStrtoul((char *)argv[2], NULL, 10);
    if (u16LoopCnt == 0xFFFF)
    {
        handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", u16LoopCnt);
        LDC_CHN_RUNLOCK(4494, pstChnInfo);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstChnInfo->stDebug.s32LoopBufCnt = u16LoopCnt;
    LDC_CHN_RUNLOCK(4497, pstChnInfo);

    handle.OnPrintOut(handle, "ChanID %d loopbuf Cnt: %d \n", u32ChnId, pstChnInfo->stDebug.s32LoopBufCnt);

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_ProcSetBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_LDC_IMPL_MmaBuf_t stCfg;
    MI_U32 u32ChnId;
    MI_S32 s32Size;
    void *pBuf = NULL;
    MI_S32 s32RetryCnt;

    memset(&stCfg, 0, sizeof(MI_LDC_IMPL_MmaBuf_t));

    MI_SYS_BUG_ON(4515, pUsrData == NULL);
    if (argc != 3)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u32ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u32ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    s32Size = MI_LDC_IMPL_GetFileSize((char *)args[2]);
    if (s32Size <= 0)
    {
        handle.OnPrintOut(handle, "Chn %d illegal param path:%s size:%d .\n", u32ChnId, args[2], s32Size);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    handle.OnPrintOut(handle, "Chn %d size:%d .\n", u32ChnId, s32Size);

    pBuf = CamOsMemAlloc(s32Size);
    if (!pBuf)
    {
        handle.OnPrintOut(handle, "Chn %d no mem.\n", u32ChnId);
        return MI_ERR_LDC_NOMEM;
    }

    if (MI_LDC_IMPL_ReadFile((char *)args[2], pBuf, s32Size, 0) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_LDC_ILLEGAL_PARAM;
        goto __exit_func;
    }

    stCfg.u32BufSize = s32Size;
    stCfg.pVirAddr = pBuf;
    s32RetryCnt = LDC_SET_CFG_RETRY_CNT + 1;
retry:
    LDC_CHN_WLOCK(4554, pstChnInfo);
    s32Ret = _MI_LDC_IMPL_UpdateViewRes(pstChnInfo, &stCfg, 1, TRUE);
    if (s32Ret == MI_ERR_LDC_BUSY && --s32RetryCnt)
    {
        LDC_CHN_WUNLOCK(4558, pstChnInfo);
        CamOsMsSleep(2);
        goto retry;
    }

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4564, "Failed to Set Config Retry: %dms Ret: 0x%x\n", LDC_SET_CFG_RETRY_CNT * 2, s32Ret);
    }
    LDC_CHN_WUNLOCK(4566, pstChnInfo);

    handle.OnPrintOut(handle, "chn%d setBin: %s\n", u32ChnId, args[2]);

__exit_func:
    CamOsMemRelease(pBuf);

    return s32Ret;
}

static MI_S32 _MI_LDC_IMPL_ProcEisSwitch(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32ChnId;

    MI_SYS_BUG_ON(4586, pUsrData == NULL);
    if (argc != 2)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u32ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u32ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_WLOCK(4601, pstChnInfo);
    LDC_CHN_WUNLOCK(4605, pstChnInfo);

    handle.OnPrintOut(handle, "chn%d use:%s eis\n", u32ChnId, pstChnInfo->stDebug.bUseHardEIS ? "hard" : "soft");

    return s32Ret;
}

static MI_S32 _MI_LDC_IMPL_IgnoreBlk(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32ChnId;
    MI_U64 u64Mask;
    MI_BOOL bEnable;

    MI_SYS_BUG_ON(4621, pUsrData == NULL);
    if (argc != 5)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u32ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u32ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    u64Mask = CamOsStrtoull((char *)args[3], NULL, 10);
    bEnable = CamOsStrtoull((char *)args[4], NULL, 10) ? TRUE : FALSE;
    if ((MI_S64)u64Mask < 0)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%llu.\n", u64Mask);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    LDC_CHN_RLOCK(4645, pstChnInfo);
    if (!strcasecmp((char *)args[2], "view"))
    {
        pstChnInfo->stDebug.u64IgnView = u64Mask | ((MI_U64)bEnable << 63);
        handle.OnPrintOut(handle, "ChanID %d: view val:%llx \n", u32ChnId, pstChnInfo->stDebug.u64IgnView);
    }
    else if (!strcasecmp((char *)args[2], "blk"))
    {
        pstChnInfo->stDebug.u64IgnBlk = u64Mask | ((MI_U64)bEnable << 63);
        handle.OnPrintOut(handle, "ChanID %d: blk val:%llx\n", u32ChnId, pstChnInfo->stDebug.u64IgnBlk);
    }
    LDC_CHN_RUNLOCK(4656, pstChnInfo);

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_ProcDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **args, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32ChnId;
    MI_U64 u64Value;

    MI_SYS_BUG_ON(4670, pUsrData == NULL);
    if (argc != 3)
    {
        handle.OnPrintOut(handle, "Invalid Param, argc:%d.\n", argc);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    u32ChnId = CamOsStrtoul((char *)args[1], NULL, 10);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(u32DevId, u32ChnId);
    if (!pstChnInfo)
    {
        handle.OnPrintOut(handle, "Chn %d not created.\n", u32ChnId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    LDC_CHN_RLOCK(4686, pstChnInfo);
    u64Value = CamOsStrtoull((char *)args[2], NULL, 10);

    handle.OnPrintOut(handle, "chn%d value:%llu str:%s\n", u32ChnId, u64Value, args[2]);
    if (!(u64Value > 0 && u64Value < 0xFFFFFFFF))
    {
        if (!strcasecmp((char *)args[2], "off"))
            u64Value = 1;
        else if (!strcasecmp((char *)args[2], "ViewRes"))
            u64Value = 2;
        else if (!strcasecmp((char *)args[2], "ViewLock"))
            u64Value = 3;
        else if (!strcasecmp((char *)args[2], "ChnRdLock"))
            u64Value = 4;
        else if (!strcasecmp((char *)args[2], "ChnWrLock"))
            u64Value = 5;
        else if (!strcasecmp((char *)args[2], "DisGyro"))
            u64Value = 6;
        else if (!strcasecmp((char *)args[2], "Eptz"))
        {
            MI_LDC_EPTZ_Debug(pstChnInfo, &handle);
            u64Value = 7;
        }
        else
        {
            handle.OnPrintOut(handle, "argv[2] is %s match %d error.\n", args[2], -1);
            LDC_CHN_RUNLOCK(4733, pstChnInfo);
            return MI_ERR_LDC_ILLEGAL_PARAM;
        }
    }

    pstChnInfo->stDebug.u32TraceLevel ^= (1 << u64Value);
    LDC_CHN_RUNLOCK(4736, pstChnInfo);

    handle.OnPrintOut(handle, "ChanID %d tracelevel: 0x%x Mask:%lld \n", u32ChnId, pstChnInfo->stDebug.u32TraceLevel, u64Value);

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_ProcOnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_BUG_ON(4748, pUsrData == NULL);
    MI_SYS_BUG_ON(4749, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "Support Command:\n");
    handle.OnPrintOut(handle, " Dump OutPut File:\n");
    handle.OnPrintOut(handle, "\t echo writeoutfile [chnid, cnt, path] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);
    handle.OnPrintOut(handle, " Dump ViewTable:\n");
    handle.OnPrintOut(handle, "\t echo dumptablebin [chnid, viewid/all, path] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);

    handle.OnPrintOut(handle, " Change OutPutPort Attr:\n");
    handle.OnPrintOut(handle, "\t echo setout [chnid, width, height, pixel] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);

    handle.OnPrintOut(handle, " LoopBuf on/off(cnt == 0):\n");
    handle.OnPrintOut(handle, "\t echo loopbuf [chnid, cnt] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);
    handle.OnPrintOut(handle, " Set Channel DebugLevel:\n");
    handle.OnPrintOut(handle, " echo debug [chnid, str] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);
    handle.OnPrintOut(handle, "\t str: off, ViewRes, Viewlock, ChnRdLock, ChnWrLock, DisGyro, Eptz\n");
    handle.OnPrintOut(handle, " Switch between hardeis with softeis:\n");
    handle.OnPrintOut(handle, "\t echo eisswitch [chnid] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);
    handle.OnPrintOut(handle, " Set Ldc Bin Cfg:\n");
    handle.OnPrintOut(handle, "\t echo SetBin [chnid] [path (file/folder)] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);

    handle.OnPrintOut(handle, " ignore view/blk bin cfg:\n");
    handle.OnPrintOut(handle, "\t echo ignore [chnid view/blk mask enable] > /proc/mi_modules/mi_ldc/mi_ldc%d\n", u32DevId);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_LDC_IMPL_UnRegisterSysDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo)
{
    return mi_sys_UnRegisterDev(pstDevInfo->hDevSysHandle);
}

static MI_S32 _MI_LDC_IMPL_RegisterSysDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32DevId)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));

    stModInfo.eModuleId = E_MI_MODULE_ID_LDC;
    stModInfo.u32DevId = u32DevId;
    stModInfo.u32DevChnNum = MI_LDC_MAX_CHN_NUM;
    stModInfo.u32DevInputPortNum = MI_LDC_MAX_INPUTPORT_NUM;
    stModInfo.u32DevOutputPortNum = MI_LDC_MAX_OUTPUTPORT_NUM;
    stModInfo.u32DevPassNum = 1;
    stModInfo.u32ThreadPriority = g_threadPriority;
    stModInfo.astDevPassOps[0].OnPreProcessInputTask = _MI_LDC_IMPL_OnPreProcessInputTask;
    stModInfo.astDevPassOps[0].EnqueueInputTask = _MI_LDC_IMPL_EnqueueInputTask;
    stModInfo.astDevPassOps[0].BarrierInputTask = _MI_LDC_IMPL_BarrierInputTask;
    stModInfo.astDevPassOps[0].CheckInputTaskStatus = _MI_LDC_IMPL_CheckInputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueInputTask = _MI_LDC_IMPL_DequeueInputTask;
    stModInfo.astDevPassOps[0].CheckOutputTaskStatus = _MI_LDC_IMPL_CheckOutputTaskStatus;
    stModInfo.astDevPassOps[0].DequeueOutputTask = _MI_LDC_IMPL_DequeueOutputTask;
    stModInfo.astDevPassOps[0].OnBindInputPort = _MI_LDC_IMPL_OnBindInputPort;
    stModInfo.astDevPassOps[0].OnBindOutputPort = _MI_LDC_IMPL_OnBindOutputPort;
    stModInfo.astDevPassOps[0].OnUnBindInputPort = _MI_LDC_IMPL_OnUnBindInputPort;
    stModInfo.astDevPassOps[0].OnUnBindOutputPort = _MI_LDC_IMPL_OnUnBindOutputPort;
    stModInfo.astDevPassOps[0].OnGetInputPortBindCapability = _MI_LDC_IMPL_OnGetInputPortBindCapability;
    stModInfo.astDevPassOps[0].OnGetOutputPortBindCapability = _MI_LDC_IMPL_OnGetOutputPortBindCapability;
    stModInfo.astDevPassOps[0].NeedIndividualWorkThread = _MI_LDC_IMPL_NeedIndividualWorkThread;
    stModInfo.astDevPassOps[0].RejectCmdq = _MI_LDC_IMPL_NeedCmdq;
    stModInfo.astDevPassOps[0].u16InputTaskTimeoutMS = 50;

    pstModuleProcfsOps.OnDumpDevAttr = _MI_LDC_IMPL_ProcOnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = _MI_LDC_IMPL_ProcOnDumpChannelAttr;
    pstModuleProcfsOps.OnDumpInputPortAttr = _MI_LDC_IMPL_ProcOnDumpInputPortAttr;
    pstModuleProcfsOps.OnDumpOutPortAttr = _MI_LDC_IMPL_ProcOnDumpOutPortAttr;
    pstModuleProcfsOps.OnHelp = _MI_LDC_IMPL_ProcOnHelp;

    pstDevInfo->hDevSysHandle = mi_sys_RegisterDev(&stModInfo, pstDevInfo, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!pstDevInfo->hDevSysHandle)
    {
        return MI_ERR_LDC_FAIL;
    }

    mi_sys_RegistCommand((MI_U8 *)"writeoutfile", 3, _MI_LDC_IMPL_ProcDumpTaskFile, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"dumptablebin", 3, _MI_LDC_IMPL_ProcDumpViewTableBin, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"setout", 4, _MI_LDC_IMPL_ProcSetOutputAttr, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"loopbuf", 2, _MI_LDC_IMPL_ProcLoopInputBuf, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"debug", 2, _MI_LDC_IMPL_ProcDebug, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"eisswitch", 1, _MI_LDC_IMPL_ProcEisSwitch, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"setbin", 2, _MI_LDC_IMPL_ProcSetBin, pstDevInfo->hDevSysHandle);
    mi_sys_RegistCommand((MI_U8 *)"ignore", 4, _MI_LDC_IMPL_IgnoreBlk, pstDevInfo->hDevSysHandle);

    return MI_SUCCESS;
}

static MI_S32 _MI_LDC_IMPL_UnRegisterMHalDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstDevInfo->bEnbaleIrq)
    {
        pstDevInfo->bEnbaleIrq = FALSE;
        CamOsIrqFree(pstDevInfo->u32LdcIrqNum, pstDevInfo);
        CamOsMemCacheDestroy(&pstDevInfo->stTaskInfoMemCach);
        s32Ret = MHAL_LDC_DestroyDevice(pstDevInfo->hLdcHandle);
    }

    return s32Ret;
}

static inline MI_S32 _MI_LDC_IMPL_RegisterMHalDev(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32DevId)
{
    MI_S32 s32Ret;
    MHAL_LDC_PARAM_INIT_T stParam;

    memset(&stParam, 0, sizeof(MHAL_LDC_PARAM_INIT_T));

    s32Ret = MHAL_LDC_CreateDevice(u32DevId, &pstDevInfo->hLdcHandle);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4876, "Create mhal_ldc dev %d failed\n", u32DevId);
        return MI_ERR_LDC_FAIL;
    }

    stParam.stVerCtl.u32Size = sizeof(MHAL_LDC_PARAM_INIT_T);
    stParam.stVerCtl.u32Version = 1;

    s32Ret = MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 1, &stParam);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4889, "MHAL_LDC_GetDevConfig Get CmdqLen Fail\n");
        goto __exit_dev;
    }
    LDC_KMSG(4893, "Mhal Need CmdqBuf %d", stParam.u32Val);

    s32Ret = MHAL_LDC_GetDevConfig(pstDevInfo->hLdcHandle, 0, &stParam);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4898, "MHAL_LDC_GetDevConfig Get IrqNum Fail\n");
        goto __exit_dev;
    }
    pstDevInfo->u32LdcIrqNum = stParam.u32Val;

    LDC_KMSG(4904, "Requeset irq %d", pstDevInfo->u32LdcIrqNum);
    if (CamOsIrqRequest(pstDevInfo->u32LdcIrqNum, _MI_LDC_IMPL_IsrProc, "_LdcIsr", pstDevInfo) != CAM_OS_OK)
    {
        DBG_ERR(4908, "Request irq %d failed\n", pstDevInfo->u32LdcIrqNum);
        goto __exit_dev;
    }

    CamOsConditionInit(&pstDevInfo->stCompletion);
    pstDevInfo->bEnbaleIrq = TRUE;

    return MI_SUCCESS;

__exit_dev:
    MHAL_LDC_DestroyDevice(pstDevInfo->hLdcHandle);
    return MI_ERR_LDC_FAIL;
}

#define LDC_MOD_IS_INITED(p) ((p)->u32InitCnt && ((p)->u32MagicNumber == __MI_LDC_MOD_EXT_MAGIC__ || (p)->u32MagicNumber == __MI_LDC_MOD_MAGIC__))

static MI_S32 _MI_LDC_IMPL_CreateDeviceWrap(MI_LDC_DEV devId, MI_BOOL bExternal)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;

    LDC_ENTER(4928, "devid %d ", devId);

    if (!LDC_MOD_IS_INITED(pstModRes))
    {
        DBG_ERR(4930, "Mod is No Init: Cnt:%d magic: 0x%x\n", pstModRes->u32InitCnt, pstModRes->u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }
    if (devId >= MI_LDC_MAX_DEVICE_NUM)
    {
        DBG_ERR(4931, "DEV %d, overrange >= %d\n", devId, MI_LDC_MAX_DEVICE_NUM);
        return MI_ERR_LDC_INVALID_DEVID;
    }

    CamOsTsemDown(&pstModRes->stModLock);
    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (pstDevInfo)
    {
        DBG_WRN(4937, "Dev:%d has been created.\n", devId);
        goto __exit_unlock;
    }

    pstDevInfo = CamOsMemAlloc(sizeof(MI_LDC_IMPL_DevInfo_t));
    if (!pstDevInfo)
    {
        s32Ret = MI_ERR_LDC_NOMEM;
        goto __exit_unlock;
    }
    memset(pstDevInfo, 0, sizeof(MI_LDC_IMPL_DevInfo_t));
    pstDevInfo->u32DevId = devId;
    pstDevInfo->u32MagicNumber = __MI_LDC_DEV_MAGIC__;
    CAM_OS_INIT_LIST_HEAD(&pstDevInfo->listChnHead);

    if (!bExternal && _MI_LDC_IMPL_RegisterSysDev(pstDevInfo, devId) != MI_SUCCESS)
    {
        DBG_ERR(4952, "Fail to register sys dev.\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_release_mem;
    }

    if (_MI_LDC_IMPL_RegisterMHalDev(pstDevInfo, devId) != MI_SUCCESS)
    {
        DBG_ERR(4959, "Fail to register mhal dev.\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_unreg_sysdev;
    }

    CamOsTsemInit(&pstDevInfo->stDevLock, 1);
    if (CamOsMemCacheCreate(&pstDevInfo->stTaskInfoMemCach, "mi_ldc_taskinfo", sizeof(MI_LDC_IMPL_TaskInfo_t), TRUE) != CAM_OS_OK)
    {
        DBG_ERR(4967, "Fail to Create Task Cache Info.\n");
        s32Ret = MI_ERR_LDC_NOMEM;
        goto __exit_unreg_haldev;
    }

    pstDevInfo->bCreated = TRUE;
    CAM_OS_LIST_ADD_TAIL(&pstDevInfo->node, &pstModRes->listDevHead);

    CamOsTsemUp(&pstModRes->stModLock);
    LDC_INFO(4975, "success to register dev%d.", pstDevInfo->u32DevId);

    return s32Ret;

__exit_unreg_haldev:
    _MI_LDC_IMPL_UnRegisterMHalDev(pstDevInfo);
__exit_unreg_sysdev:
    _MI_LDC_IMPL_UnRegisterSysDev(pstDevInfo);
__exit_release_mem:
    if (pstDevInfo)
        CamOsMemRelease(pstDevInfo);
__exit_unlock:
    CamOsTsemUp(&pstModRes->stModLock);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_CreateDevice(MI_LDC_DEV devId)
{
    return _MI_LDC_IMPL_CreateDeviceWrap(devId, FALSE);
}

inline MI_S32 MI_LDC_IMPL_CreateDeviceExternal(MI_LDC_DEV devId)
{
    MI_S32 s32Ret;

    s32Ret = MI_LDC_IMPL_InitExternal();
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    return _MI_LDC_IMPL_CreateDeviceWrap(devId, TRUE);
}

static MI_S32 _MI_LDC_IMPL_DestroyDeviceWrap(MI_LDC_DEV devId, MI_BOOL bExternal)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U32 u32ChnId;

    LDC_ENTER(5020, "devid %d ", devId);

    if (!LDC_MOD_IS_INITED(pstModRes))
    {
        DBG_ERR(5022, "Mod is No Init: Cnt:%d magic: 0x%x\n", pstModRes->u32InitCnt, pstModRes->u32MagicNumber);
        return MI_ERR_LDC_MOD_NOT_INIT;
    }

    CamOsTsemDown(&pstModRes->stModLock);
    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        LDC_INFO(5028, "Dev%d has been destroyed", devId);
        goto __exit_unlock;
    }

    for (u32ChnId = 0; u32ChnId < MI_LDC_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, u32ChnId);
        if (pstChnInfo)
        {
            if (!bExternal)
                MI_LDC_IMPL_StopChannel(devId, u32ChnId);
            else
                MI_LDC_IMPL_StopChannelExternal(devId, u32ChnId);
            MI_LDC_IMPL_DestroyChannel(devId, u32ChnId);
        }
    }

    pstDevInfo->bCreated = FALSE;
    CAM_OS_LIST_DEL(&pstDevInfo->node);

    if (_MI_LDC_IMPL_UnRegisterMHalDev(pstDevInfo) != MI_SUCCESS)
    {
        DBG_ERR(5058, "mi UnRegister Mhal dev %d failed\n", devId);
        s32Ret = MI_ERR_LDC_FAIL;
    }

    if (!bExternal && _MI_LDC_IMPL_UnRegisterSysDev(pstDevInfo) != MI_SUCCESS)
    {
        DBG_ERR(5064, "mi UnRegister Sys dev %d failed\n", devId);
        s32Ret = MI_ERR_LDC_FAIL;
    }

    CamOsTsemDeinit(&pstDevInfo->stDevLock);
    CamOsMemRelease(pstDevInfo);

__exit_unlock:
    CamOsTsemUp(&pstModRes->stModLock);

    return s32Ret;
}

MI_S32 MI_LDC_IMPL_DestroyDevice(MI_LDC_DEV devId)
{
    return _MI_LDC_IMPL_DestroyDeviceWrap(devId, FALSE);
}

MI_S32 MI_LDC_IMPL_DestroyDeviceExternal(MI_LDC_DEV devId)
{
    MI_S32 s32Ret;

    s32Ret = _MI_LDC_IMPL_DestroyDeviceWrap(devId, TRUE);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    return MI_LDC_IMPL_DeInit();
}

MI_S32 MI_LDC_IMPL_CreateChannelV3(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnAttr_t *pstChnnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    LDC_ENTER(5101, "");

    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        DBG_ERR(5106, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    s32Ret = MI_LDC_IMPL_CreateChannel(devId, chnId);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    MI_SYS_BUG_ON(5118, !pstChnInfo);

    CamOsTsemDown(&pstChnInfo->stCfgMutex);
    s32Ret = _MI_LDC_IMPL_SetChnAttr(pstChnInfo, pstChnnAttr, NULL);
    CamOsTsemUp(&pstChnInfo->stCfgMutex);
    if (s32Ret != MI_SUCCESS)
        goto __exit_faild;

    if (pstChnInfo->stInternalChnAttr.eMode == MI_LDC_WORKMODE_DIS_GYRO)
    {
        LDC_CHN_WLOCK(5129, pstChnInfo);
        LDC_CHN_WUNLOCK(5131, pstChnInfo);
    }

    LDC_EXIT(5138, "");

    return s32Ret;

__exit_faild:
    LDC_EXIT(5142, "");
    MI_LDC_IMPL_DestroyChannel(devId, chnId);

    return s32Ret;
}

static MI_S32 _MI_LDC_IMPL_CreateChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;

    LDC_ENTER(5154, "chn%d", chnId);
    if (chnId >= MI_LDC_MAX_CHN_NUM)
    {
        DBG_ERR(5155, "Chn %d, overrange >= %d\n", chnId, MI_LDC_MAX_DEVICE_NUM);
        return MI_ERR_LDC_INVALID_CHNID;
    }

    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        DBG_ERR(5160, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    CamOsTsemDown(&pstDevInfo->stDevLock);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (pstChnInfo)
    {
        DBG_WRN(5169, "dev %d chn %d has been created\n", devId, chnId);
        goto __exit_err_unlock;
    }

    pstChnInfo = CamOsMemAlloc(sizeof(MI_LDC_IMPL_ChnInfo_t));
    if (!pstChnInfo)
    {
        DBG_ERR(5176, "alloc chninfo failed\n");
        s32Ret = MI_ERR_LDC_NOMEM;
        goto __exit_err_unlock;
    }
    memset(pstChnInfo, 0, sizeof(MI_LDC_IMPL_ChnInfo_t));

    s32Ret = MHAL_LDC_CreateInstance(pstDevInfo->hLdcHandle, &pstChnInfo->hLdcInst);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(5185, "MHAL_LDC_CreateInstance Failed, ret: %d.\n", s32Ret);
        s32Ret = MI_ERR_LDC_FAIL;
        goto __exit_err_exit;
    }

    CamOsAtomicSet(&pstChnInfo->stAtomTask, 0);
    pstChnInfo->bCreated = TRUE;
    pstChnInfo->u32ChnId = chnId;
    pstChnInfo->u32MagicNumber = __MI_LDC_CHN_MAGIC__;
    pstChnInfo->private_data = pstDevInfo;
    CamOsRwsemInit(&pstChnInfo->stChnRwLock);
    CamOsTsemInit(&pstChnInfo->stViewResMutex, 1);
    CamOsTsemInit(&pstChnInfo->stCfgMutex, 1);
    CamOsAtomicSet(&pstChnInfo->stDebug.stAtomicLockCnt, 0);
    CAM_OS_LIST_ADD_TAIL(&pstChnInfo->node, &pstDevInfo->listChnHead);

    LDC_EXIT(5202, "");
    goto __exit_err_unlock;

__exit_err_exit:
    CamOsMemRelease(pstChnInfo);

__exit_err_unlock:
    CamOsTsemUp(&pstDevInfo->stDevLock);

    return s32Ret;
}

inline MI_S32 MI_LDC_IMPL_CreateChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_CreateChannelWrap(devId, chnId);
}

MI_S32 MI_LDC_IMPL_CreateChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_CreateChannelWrap(devId, chnId);
}

static MI_S32 _MI_LDC_IMPL_DestroyChannelWrap(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_LDC_IMPL_DevInfo_t *pstDevInfo = NULL;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo = NULL;
    MI_U8 u8TryCnt = 30;

    LDC_ENTER(5233, "chn%d", chnId);

    pstDevInfo = _MI_LDC_IMPL_GetLdcDevInfo(devId, NULL);
    if (!pstDevInfo)
    {
        DBG_ERR(5238, "dev %d not created\n", devId);
        return MI_ERR_LDC_DEV_NOT_CREATE;
    }

    CamOsTsemDown(&pstDevInfo->stDevLock);
    pstChnInfo = _MI_LDC_IMPL_GetLdcChnInfo(devId, chnId);
    if (!pstChnInfo)
    {
        CamOsTsemUp(&pstDevInfo->stDevLock);
        DBG_ERR(5248, "chn %d not created\n", devId);
        return MI_ERR_LDC_CHN_NOT_CREATE;
    }

    while (CamOsAtomicRead(&pstChnInfo->stAtomTask) && u8TryCnt)
    {
        CamOsTsemUp(&pstDevInfo->stDevLock);
        CamOsMsSleep(1000 / CamOsGetHz());
        u8TryCnt--;
        CamOsTsemDown(&pstDevInfo->stDevLock);
    }

    if (!u8TryCnt)
    {
        CamOsTsemUp(&pstDevInfo->stDevLock);
        DBG_ERR(5265, "wait 3s, atom=%d, mhal not return buffer\n", CamOsAtomicRead(&pstChnInfo->stAtomTask));
        return MI_ERR_LDC_FAIL;
    }

    CamOsTsemDown(&pstChnInfo->stCfgMutex);
    CAM_OS_LIST_DEL(&pstChnInfo->node);
    LDC_CHN_WLOCK(5270, pstChnInfo);
    pstChnInfo->bCreated = FALSE;

    if (pstChnInfo->stLdcBlendingInfo.alpha0.u16Width || pstChnInfo->stLdcBlendingInfo.alpha0.u16Height)
    {
        MI_MVE_FreeImage(pstChnInfo->stLdcBlendingInfo.hMve, &pstChnInfo->stLdcBlendingInfo.alpha0);
        pstChnInfo->stLdcBlendingInfo.alpha0.u16Width = 0;
        pstChnInfo->stLdcBlendingInfo.alpha0.u16Height = 0;
    }

    if (pstChnInfo->stLdcBlendingInfo.hMve)
    {
        MI_MVE_Uninit(pstChnInfo->stLdcBlendingInfo.hMve);
        pstChnInfo->stLdcBlendingInfo.hMve = NULL;
    }

    pstChnInfo->u8LdcChnViewNum = 0;
    _MI_LDC_IMPL_DebugPutInputTask(pstChnInfo, TRUE);

    _MI_LDC_IMPL_UnSetChnAttr(pstChnInfo, NULL);

    if (MHAL_LDC_DestroyInstance(pstChnInfo->hLdcInst) != MI_SUCCESS)
        DBG_ERR(5306, "Ldc Destroy instance Fail\n");

    if (pstChnInfo->stLdcBlendingInfo.alpha0.u16Width || pstChnInfo->stLdcBlendingInfo.alpha0.u16Height)
    {
        MI_MVE_FreeImage(pstChnInfo->stLdcBlendingInfo.hMve, &pstChnInfo->stLdcBlendingInfo.alpha0);
        pstChnInfo->stLdcBlendingInfo.alpha0.u16Width = 0;
        pstChnInfo->stLdcBlendingInfo.alpha0.u16Height = 0;
    }

    if (pstChnInfo->stLdcBlendingInfo.hMve)
    {
        MI_MVE_Uninit(pstChnInfo->stLdcBlendingInfo.hMve);
        pstChnInfo->stLdcBlendingInfo.hMve = NULL;
    }

    pstChnInfo->eStatus = E_MI_LDC_CHANNEL_STATUS_DESTROYED;
    LDC_CHN_WUNLOCK(5324, pstChnInfo);
    CamOsTsemUp(&pstChnInfo->stCfgMutex);
    CamOsTsemUp(&pstDevInfo->stDevLock);

    CamOsRwsemDeinit(&pstChnInfo->stChnRwLock);
    CamOsTsemDeinit(&pstChnInfo->stViewResMutex);
    CamOsTsemDeinit(&pstChnInfo->stCfgMutex);
    CamOsMemRelease(pstChnInfo);

    LDC_EXIT(5331, "");

    return MI_SUCCESS;
}

inline MI_S32 MI_LDC_IMPL_DestroyChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_DestroyChannelWrap(devId, chnId);
}

MI_S32 MI_LDC_IMPL_DestroyChannelExternal(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return _MI_LDC_IMPL_DestroyChannelWrap(devId, chnId);
}

static MI_S32 _MI_LDC_IMPL_InitWrap(MI_BOOL bExternal)
{
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;

    LDC_ENTER(5350, "");

    if (LDC_MOD_IS_INITED(pstModRes))
    {
        pstModRes->u32InitCnt++;
        DBG_WRN(5355, "already inited, InitCnt: %d.\n", pstModRes->u32InitCnt);
        return MI_SUCCESS;
    }

    pstModRes->u32InitCnt = 1;
    CamOsTsemInit(&pstModRes->stModLock, 1);
    pstModRes->u32MagicNumber = bExternal ? __MI_LDC_MOD_EXT_MAGIC__ : __MI_LDC_MOD_MAGIC__;
    CAM_OS_INIT_LIST_HEAD(&pstModRes->listDevHead);

    LDC_EXIT(5373, "");

    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_Init(void)
{
    return _MI_LDC_IMPL_InitWrap(FALSE);
}

MI_S32 MI_LDC_IMPL_InitExternal(void)
{
    return _MI_LDC_IMPL_InitWrap(TRUE);
}

static MI_S32 _MI_LDC_IMPL_DeInitWrap(MI_BOOL bExternal)
{
    MI_LDC_IMPL_ModRes_t *pstModRes = &g_stLdcModRes;

    LDC_ENTER(5393, "");

    if (!pstModRes->u32InitCnt)
    {
        DBG_WRN(5397, "MI_LDC already DeInit, return ok !\n");
        return MI_SUCCESS;
    }

    if (pstModRes->u32MagicNumber == __MI_LDC_MOD_EXT_MAGIC__ || pstModRes->u32MagicNumber == __MI_LDC_MOD_MAGIC__)
    {
        if (pstModRes->u32InitCnt > 1)
        {
            pstModRes->u32InitCnt--;
            DBG_WRN(5403, "another one occupy the module, InitCnt:%d\n", pstModRes->u32InitCnt);
            return MI_SUCCESS;
        }
    }
    else
    {
        DBG_ERR(5408, "unknown err\n");
        return MI_ERR_LDC_FAIL;
    }

    if (!bExternal)
        MI_LDC_IMPL_DestroyDevice(0);
    else
        MI_LDC_IMPL_DestroyDeviceExternal(0);

    pstModRes->u32InitCnt = 0;
    CamOsTsemDeinit(&pstModRes->stModLock);

    LDC_EXIT(5428, "");

    return MI_SUCCESS;
}

MI_S32 MI_LDC_IMPL_DeInit(void)
{
    return _MI_LDC_IMPL_DeInitWrap(FALSE);
}

MI_S32 MI_LDC_IMPL_DeInitExternal(void)
{
    return _MI_LDC_IMPL_DeInitWrap(TRUE);
}

EXPORT_SYMBOL(MI_LDC_IMPL_StartChannelExternal);
EXPORT_SYMBOL(MI_LDC_IMPL_StopChannelExternal);
EXPORT_SYMBOL(MI_LDC_IMPL_SetOutputPortAttr);
EXPORT_SYMBOL(MI_LDC_IMPL_Init);
EXPORT_SYMBOL(MI_LDC_IMPL_DeInit);
EXPORT_SYMBOL(MI_LDC_IMPL_CreateDevice);
EXPORT_SYMBOL(MI_LDC_IMPL_CreateChannel);
EXPORT_SYMBOL(MI_LDC_IMPL_DestroyChannel);
EXPORT_SYMBOL(MI_LDC_IMPL_DestroyDevice);

EXPORT_SYMBOL(MI_LDC_IMPL_InitExternal);
EXPORT_SYMBOL(MI_LDC_IMPL_DeInitExternal);
EXPORT_SYMBOL(MI_LDC_IMPL_CreateDeviceExternal);
EXPORT_SYMBOL(MI_LDC_IMPL_CreateChannelExternal);
EXPORT_SYMBOL(MI_LDC_IMPL_DestroyChannelExternal);
EXPORT_SYMBOL(MI_LDC_IMPL_DestroyDeviceExternal);

EXPORT_SYMBOL(MI_LDC_IMPL_GetInputRect);
EXPORT_SYMBOL(MI_LDC_IMPL_CreateChannelV3);
EXPORT_SYMBOL(MI_LDC_IMPL_SetConfig);
EXPORT_SYMBOL(MI_LDC_IMPL_GetOutputPortAttr);
EXPORT_SYMBOL(MI_LDC_IMPL_SetBatchViewConfig);
EXPORT_SYMBOL(MI_LDC_IMPL_SetChnParam);
EXPORT_SYMBOL(MI_LDC_IMPL_GetChnAttr);
