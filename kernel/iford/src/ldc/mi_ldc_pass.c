#include "mi_ldc_dis.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "common/mi_common_rgnsub.h"
#include "mi_ldc_datatype.h"
#include "include/mi_ldc_dbgbin.h"
#include "include/iford/mi_eptz_linux.h"
#include "include/mi_ldc_share_datatype.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_modparam.h"
#include "hal/ldc/hal_common/drv_ldc.h"
#include "hal/dis/hal_common/drv_dis_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_debug.h"
#include "mi_ldc_common.h"
#include "mi_ldc_res_mgn.h"
#include "include/iford/mi_ldc_bin_cfg.h"
#include "mi_ldc_drv.h"
#include "mi_ldc_log.h"

#define LDC_PIXEL_NAME(p) ((p) == 0xb ? "420SP" : (p) == 0x52 ? "GRAY" : (p) == 1 ? "ARGB" : (p) == 3 ? "BGRA" : (p) == 2 ? "ABGR" : "ERR")

mi_sys_PassSkipMode_e MI_LDC_PASS_Skip(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData);
static mi_sys_TaskPrepareRes_e _MI_LDC_PASS_LdcOnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_PASS_LdcEnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_LDC_PASS_LdcBarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_PASS_LdcCheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_PASS_LdcDequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_PASS_LdcCheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueuedvoid, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_PASS_LdcDequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_BOOL _MI_LDC_PASS_LdcNeedCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData);
static MI_U32 _MI_LDC_PASS_LdcOnResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, void *pUsrData);
static MI_U32 _MI_LDC_PASS_LdcOnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);
static MI_U32 _MI_LDC_PASS_LdcOnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);
static MI_S32 _MI_LDC_PASS_LdcOnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData);
static MI_S32 _MI_LDC_PASS_LdcOnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData);
static MI_S32 _MI_LDC_PASS_LdcOnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static MI_S32 _MI_LDC_PASS_LdcOnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static MI_S32 _MI_LDC_PASS_LdcOnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_LDC_PASS_LdcOnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
static MI_S32 _MI_LDC_PASS_LdcOnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_LDC_PASS_LdcOnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
static mi_sys_PassSkipMode_e _MI_LDC_PASS_LdcCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData);
static mi_sys_TaskPrepareRes_e _MI_LDC_PASS_DisOnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_PASS_DisEnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_LDC_PASS_DisBarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_PASS_DisCheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_PASS_DisDequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_PASS_DisCheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueuedvoid, void *pUsrData);
static mi_sys_TaskStatus_e _MI_LDC_PASS_DisDequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
static MI_S32 _MI_LDC_PASS_DisOnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_LDC_PASS_DisOnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
static MI_S32 _MI_LDC_PASS_DisOnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
static MI_S32 _MI_LDC_PASS_DisOnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
static MI_S32 _MI_LDC_PASS_DisOnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static MI_S32 _MI_LDC_PASS_DisOnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData);
static mi_sys_PassSkipMode_e _MI_LDC_PASS_DisCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData);
static MI_BOOL _MI_LDC_PASS_DisNeedCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData);
static MI_U32 _MI_LDC_PASS_DisOnResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, void *pUsrData);




mi_sys_DevPassOpsInfo_t g_astDevPassOps[3] = {
    {
        .OnPreProcessInputTask = _MI_LDC_PASS_DisOnPreProcessInputTask,
        .EnqueueInputTask = _MI_LDC_PASS_DisEnqueueInputTask,
        .BarrierInputTask = _MI_LDC_PASS_DisBarrierInputTask,
        .CheckInputTaskStatus = _MI_LDC_PASS_DisCheckInputTaskStatus,
        .DequeueInputTask = _MI_LDC_PASS_DisDequeueInputTask,
        .CheckOutputTaskStatus = _MI_LDC_PASS_DisCheckOutputTaskStatus,
        .DequeueOutputTask = _MI_LDC_PASS_DisDequeueOutputTask,
        .RejectCmdq = _MI_LDC_PASS_DisNeedCmdq,
        .CheckPassSkipMode = _MI_LDC_PASS_DisCheckPassSkipMode,
        .OnGetInputPortBindCapability = _MI_LDC_PASS_DisOnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = _MI_LDC_PASS_DisOnGetOutputPortBindCapability,
        .OnBindInputPort = _MI_LDC_PASS_DisOnBindInputPort,
        .OnUnBindInputPort = _MI_LDC_PASS_DisOnUnBindInputPort,
        .OnBindOutputPort = _MI_LDC_PASS_DisOnBindOutputPort,
        .OnUnBindOutputPort = _MI_LDC_PASS_DisOnUnBindOutputPort,
        .OnResetDevPass = _MI_LDC_PASS_DisOnResetDevPass,
        .force_accept_multi_inputtsk_count = 16,
        .u16InputTaskTimeoutMS = 3300,
    },
    {
        .OnPreProcessInputTask = _MI_LDC_PASS_LdcOnPreProcessInputTask,
        .EnqueueInputTask = _MI_LDC_PASS_LdcEnqueueInputTask,
        .BarrierInputTask = _MI_LDC_PASS_LdcBarrierInputTask,
        .CheckInputTaskStatus = _MI_LDC_PASS_LdcCheckInputTaskStatus,
        .DequeueInputTask = _MI_LDC_PASS_LdcDequeueInputTask,
        .CheckOutputTaskStatus = _MI_LDC_PASS_LdcCheckOutputTaskStatus,
        .DequeueOutputTask = _MI_LDC_PASS_LdcDequeueOutputTask,
        .RejectCmdq = _MI_LDC_PASS_LdcNeedCmdq,
        .CheckPassSkipMode = _MI_LDC_PASS_LdcCheckPassSkipMode,
        .OnGetInputPortBindCapability = _MI_LDC_PASS_LdcOnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = _MI_LDC_PASS_LdcOnGetOutputPortBindCapability,
        .OnBindInputPort = _MI_LDC_PASS_LdcOnBindInputPort,
        .OnUnBindInputPort = _MI_LDC_PASS_LdcOnUnBindInputPort,
        .OnBindOutputPort = _MI_LDC_PASS_LdcOnBindOutputPort,
        .OnUnBindOutputPort = _MI_LDC_PASS_LdcOnUnBindOutputPort,
        .OnResetDevPass = _MI_LDC_PASS_LdcOnResetDevPass,
        .OnPmSuspendNotify = _MI_LDC_PASS_LdcOnPmSuspendNotify,
        .OnPmResumeNotify = _MI_LDC_PASS_LdcOnPmResumeNotify,
        .OnSuspend = _MI_LDC_PASS_LdcOnSuspend,
        .OnResume = _MI_LDC_PASS_LdcOnResume,
        .u16InputTaskTimeoutMS = 3300,
    },
    {.CheckPassSkipMode = MI_LDC_PASS_Skip},
};

static void _MI_LDC_PASS_PixelFmtSideBandMsg(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U32 u32PassId, MI_U64 u64SidebandMsg)
{
    u32 v2;
    MI_LDC_IMPL_DevInfo_t *pMVar1;
    int iVar4;
    u32 v3;
    u32 uVar5;

    pMVar1 = MI_LDC_COMMON_GetLdcDevInfo(0,pstChnInfo);
    if ((u32)(u64SidebandMsg >> 0x3c) != 9)
        MI_SYS_Proc_BugOn(0x24);
    uVar5 = (u32)u64SidebandMsg >> 8;
    v3 = (u32)u64SidebandMsg & 0xff;
    v2 = uVar5 & 0xf;
    if (((uVar5 & 8) == 0) && (v3 < 0x55))
    {
        g_mi_sys_internal_apis.mi_sys_SetInputPortSidebandMsg (pMVar1->hDevSysHandle,pstChnInfo->u16ChnId,(MI_U8)u32PassId,0,u64SidebandMsg);
        if (v3 == 0xb)
        {
            if (*(int *)((int)&pstChnInfo->stOutPortInfo[0].stPortMode + v2 * 8 + 4) != 0xb)
            {
                iVar4 = *(int *)((int)&pstChnInfo->stOutPortInfo[0].stPortMode + v2 * 8 + 4);
                DBG_INFO(57, "output pixel change %s -> %s", LDC_PIXEL_NAME(iVar4), LDC_PIXEL_NAME(0xb));
                *(u32 *)((int)&pstChnInfo->stOutPortInfo[0].stPortMode + v2 * 8 + 4) = 0xb;
            }
        }
        else
        {
            DBG_INFO(64, "pixel format not support:%s", LDC_PIXEL_NAME(v3));
        }
    }
    else
        DBG_WRN(39, "side band msg param err:%d, %d. ignore it\n", v2, v3);
}

void MI_LDC_PASS_DealWithOuputPortSideBandMsg(void *pChnInfo, MI_U32 u32PassId)
{
    MI_LDC_IMPL_DevInfo_t *pMVar1;
    MI_U64 u64SidebandMsg;

    u64SidebandMsg = 0;
    pMVar1 = MI_LDC_COMMON_GetLdcDevInfo(0,pChnInfo);
    g_mi_sys_internal_apis.mi_sys_GetOutputPortSidebandMsgWithClear (pMVar1->hDevSysHandle,*(MI_U16 *)((int)pChnInfo + 2),(MI_U8)u32PassId,0, &u64SidebandMsg);
    if ((u64SidebandMsg != 0) && (*(u32 *)((char *)&u64SidebandMsg + 4) >> 0x1c == 9) )
        _MI_LDC_PASS_PixelFmtSideBandMsg(pChnInfo,u32PassId,u64SidebandMsg);
    return;
}

static MI_S32 _MI_LDC_PASS_CheckInsertCmdqTimeOutEvent(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ)
{
    if (pstChnInfo->stDebug.bForceSetCmdqTimeOut[u8PassId] != 0)
    {
        (*pstDrvCMDQ->MHAL_CMDQ_CmdqAddWaitEventCmd)(pstDrvCMDQ,E_MHAL_CMDQEVE_JPD0_TRIG);
        pstChnInfo->stDebug.bForceSetCmdqTimeOut[u8PassId] = 0;
    }
    return 0;
}

mi_sys_PassSkipMode_e MI_LDC_PASS_Skip(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData)
{
    return E_MI_SYS_PASS_SKIP_PERSISTENT;
}

MI_S32 MI_LDC_PASS_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *pu8PassId, MI_U8 *pu8PortId, void *pUsrData)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pPrivate;

    *pu8PassId = 1;
    if (((g_stModParam.bByPassMode[2] == 0) || (g_stModParam.bByPassMode[1] == 0)) || (g_stModParam.bByPassMode[0] == 0))
    {
        MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)pstChnPort->u32DevId,(MI_U16)pstChnPort->u32ChnId,2);
        if (MVar2 == 0)
        {
            pPrivate = MI_LDC_COMMON_GetLdcChnInfo((MI_U8)pstChnPort->u32DevId,(MI_U16)pstChnPort->u32ChnId);
            if (pPrivate == NULL)
            {
                MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)pstChnPort->u32DevId,(MI_U16)pstChnPort->u32ChnId,3);
                DBG_WRN(147, "dev %d chn %d not created\n", pstChnPort->u32DevId, pstChnPort->u32ChnId);
            }
            else
            {
                if ((g_stModParam.bByPassMode[0] == 0) && ((pPrivate->pstInternalChnParam)->eWorkMode - MI_LDC_WORKMODE_DIS < 2))
                    *pu8PassId = 0;
                MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
            }
        }
    }
    else
        DBG_ERR(137, "invalid bypass mode:1,1,1\n");
    *pu8PortId = (MI_U8)pstChnPort->u32PortId;
    return 0;
}

MI_S32 MI_LDC_PASS_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *pu8PassId, MI_U8 *pu8PortId, void *pUsrData)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pPrivate;

    *pu8PassId = 1;
    if (((g_stModParam.bByPassMode[2] == 0) || (g_stModParam.bByPassMode[1] == 0)) || (g_stModParam.bByPassMode[0] == 0))
    {
        MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)pstChnPort->u32DevId,(MI_U16)pstChnPort->u32ChnId,2);
        if (MVar2 == 0)
        {
            pPrivate = MI_LDC_COMMON_GetLdcChnInfo((MI_U8)pstChnPort->u32DevId,(MI_U16)pstChnPort->u32ChnId);
            if (pPrivate == NULL)
            {
                MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)pstChnPort->u32DevId,(MI_U16)pstChnPort->u32ChnId,3);
                DBG_WRN(195, "dev %d chn %d not created\n", pstChnPort->u32DevId, pstChnPort->u32ChnId);
            }
            else
            {
                if ((g_stModParam.bByPassMode[1] != 0) && ((pPrivate->pstInternalChnParam)->eWorkMode - MI_LDC_WORKMODE_DIS < 2))
                    *pu8PassId = 0;
                MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
            }
        }
    }
    else
        DBG_ERR(185, "invalid bypass mode:1,1,1\n");
    *pu8PortId = (MI_U8)pstChnPort->u32PortId;
    return 0;
}

static MI_BOOL _MI_LDC_PASS_CheckViewSuitable(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_LDC_RES_ViewRes_t *pstLdcViewRes, MI_BOOL *pbNeedChange)
{
    MI_BOOL bVar2;
    char *pcVar3;
    u8 *puVar4;
    u32 uVar5;
    u32 v6;
    u32 uVar6;
    MI_SYS_BufDataType_e MVar7;
    u32 uVar8;
    u32 v5;
    MI_SYS_BufInfo_t *pMVar9;
    u32 v8;
    void *pvVar10;

    if (pstChnInfo == NULL)
        MI_SYS_Proc_BugOn(0xe4);
    pMVar9 = pstInputTask->pastInputPortBufInfo[0];
    MVar7 = pMVar9->eBufType;
    if (MVar7 == E_MI_SYS_BUFDATA_FRAME)
    {
        v6 = 0;
        uVar6 = (u32)pMVar9->stFrameData.u16Width;
        uVar8 = (u32)pMVar9->stFrameData.u16Height;
        v5 = 0;
    }
    else if (MVar7 == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        v6 = 0;
        uVar8 = (u32)pMVar9->stFrameData.u16Height;
        v5 = (u32)pMVar9->stFrameData.u16Width;
        uVar6 = 0;
        puVar4 = (u8 *)((int)&pMVar9->stFrameData + 8);
        for (uVar5 = 0; uVar5 < pMVar9->stFrameDataMultiPlane.u8SubPlaneNum; uVar5 = uVar5 + 1)
        {
            if (*(u16 *)(puVar4 + 0x10) != v5)
            {
                pcVar3 = "multiplane buff each plane width must be equal, but %u(plane0) != %u(plane%d) \n";
                uVar6 = (u32)*(u16 *)(puVar4 + 0x10);
                uVar8 = uVar5;
                DBG_ERR(247, "multiplane buff each plane width must be equal, but %u(plane0) != %u(plane%d) \n", (u32)pMVar9->stFrameData.u16Width, uVar6, uVar5);
                goto LAB_60009704;
            }
            uVar6 = (uVar6 + v5) & 0xffff;
            v6 = (v6 + uVar8) & 0xffff;
            if (*(u16 *)(puVar4 + 0x12) != uVar8)
            {
                uVar8 = (u32)*(u16 *)(puVar4 + 0x12);
                pcVar3 = "multiplane buff each plane height must be equal, but %u(plane0) != %u(plane%d) \n" ;
                uVar6 = uVar5;
                DBG_ERR(256, pcVar3, (u32)pMVar9->stFrameData.u16Height, uVar5, uVar8);
                goto LAB_60009704;
            }
            puVar4 = puVar4 + 0x48;
        }
    }
    else
    {
        v6 = 0;
        uVar6 = v6;
        uVar8 = v6;
        v5 = v6;
    }
    pvVar10 = pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
    if (pvVar10 == NULL)
    {
        DBG_ERR(268, "res is valid, but with no Bin Cfg\n");
    LAB_60009704:
        bVar2 = 0;
    }
    else
    {
        uVar5 = (u32)*(u16 *)((int)pvVar10 + 0x2c);
        v8 = (u32)*(u16 *)((int)pvVar10 + 0x2e);
        if (((uVar5 == uVar6) && (v8 == uVar8)) || ((uVar5 == v5 && (v8 == v6))))
        {
            bVar2 = 1;
            *pbNeedChange = 0;
        }
        else
        {
            if (MVar7 == E_MI_SYS_BUFDATA_FRAME)
            {
                DBG_ERR(293, "(frame Input)%dx%d != %dx%d(ldc bin)\n", uVar6, uVar8, uVar5, v8);
            }
            else if (MVar7 == E_MI_SYS_BUFDATA_MULTIPLANE)
                DBG_ERR(298, "multiplane(%d) input %dx%d(Horizontal) or %dx%d(Vertical) != %dx%d(ldc bin)\n", (u32)pstInputTask->pastInputPortBufInfo[0]-> stFrameDataMultiPlane.u8SubPlaneNum, uVar6, uVar8, v5, v6, uVar5, v8);
            bVar2 = 0;
            *pbNeedChange = 0;
        }
        DBG_TRACE(315, "in buff type:%d, %dx%d(Horizontal) %dx%d(Vertical) %dx%d(ldc bin) va:0x%px", pstInputTask->pastInputPortBufInfo[0]->eBufType, uVar6, uVar8, v5, v6, uVar5, v8, pvVar10);
        if (bVar2)
            DBG_INFO(322, "ViewRes ref:%u pts:%llu va:0x%px", pstLdcViewRes->u32Ref, pstLdcViewRes->u64Pts, pstLdcViewRes);
    }
    return bVar2;
}

static MI_S32 _MI_LDC_PASS_TryGetViewResByConfig(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_LDC_RES_ViewRes_t **ppstLdcViewRes)
{
    MI_BOOL MVar1;
    MI_S32 MVar2;
    u32 uVar3;
    u32 uVar4;
    MI_BOOL bNeedChange;
    MI_LDC_RES_ViewRes_t *pstLdcViewRes;

    pstLdcViewRes = NULL;
    bNeedChange = 0;
    if ((pstChnInfo->pstInternalChnParam)->eWorkMode - MI_LDC_WORKMODE_DIS < 2)
    {
        uVar3 = (u32)pstInputTask->pastInputPortBufInfo[0]->u64Pts;
        uVar4 = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64Pts + 4);
    }
    else
    {
        uVar3 = 0;
        uVar4 = 0;
    }
    MVar2 = MI_LDC_RES_GetSuitableViewRes(pstChnInfo,(void **)&pstLdcViewRes,(((u64)(u32)(uVar4) << 32) | (u32)(uVar3)));
    if (MVar2 == 0)
    {
        MVar1 = _MI_LDC_PASS_CheckViewSuitable(pstChnInfo,pstInputTask,pstLdcViewRes,&bNeedChange);
        if ((MVar1 == 0) || (bNeedChange != 0))
        {
            MVar2 = MI_ERR_LDC_FAIL;
            MI_LDC_RES_PutViewRes(pstChnInfo,pstLdcViewRes);
        }
        else
            *ppstLdcViewRes = pstLdcViewRes;
    }
    return MVar2;
}

static MI_S32 _MI_LDC_PASS_RefLdcTaskInfo(void **ppTaskInfoAddr, MI_U32 u32FrameDoneCnt, MI_LDC_RES_ViewRes_t *pstLdcViewRes)
{
    MI_U32 *pMVar1;

    if (*ppTaskInfoAddr == NULL)
    {
        pMVar1 = CamOsMemCacheAlloc(&g_stLdcModRes.stTaskCache);
        if (pMVar1 == NULL)
            return MI_ERR_LDC_NOMEM;
        *pMVar1 = u32FrameDoneCnt;
        pMVar1[1] = (MI_U32)pstLdcViewRes;
        CamOsAtomicSet((CamOsAtomic_t *)(pMVar1 + 2),1);
        *ppTaskInfoAddr = pMVar1;
    }
    else
        CamOsAtomicIncReturn((void *)((int)*ppTaskInfoAddr + 8));
    return 0;
}

static void _MI_LDC_PASS_DerefLdcTaskInfo(void **ppTaskInfoAddr)
{
    int iVar1;
    void *p0;
    void *p1;

    p1 = *ppTaskInfoAddr;
    if (p1 == NULL)
    {
        DBG_ERR(404, "\n");
    }
    else
    {
        p0 = (void *)((int)p1 + 8);
        iVar1 = CamOsAtomicRead(p0);
        if (iVar1 == 0)
            MI_SYS_Proc_BugOn(0x198);
        CamOsAtomicDecReturn(p0);
        iVar1 = CamOsAtomicRead(p0);
        if (iVar1 == 0)
        {
            CamOsMemCacheFree(&g_stLdcModRes.stTaskCache,p1);
            *ppTaskInfoAddr = NULL;
        }
    }
}

static mi_sys_TaskPrepareRes_e _MI_LDC_PASS_LdcOnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    int iVar1;
    MI_LDC_IMPL_OutPortInfo_t *pMVar2;
    u8 bVar5;
    MI_S32 MVar6;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    char *pcVar7;
    MI_LDC_IMPL_DevInfo_t *pMVar8;
    int iVar9;
    void *pvVar10;
    mi_ldc_ChnParam_t *pmVar11;
    MI_U8 devId;
    u8 bVar12;
    MI_U32 MVar13;
    MI_LDC_BIN_Header_t *pstBinHead;
    u16 uVar14;
    u32 uVar15;
    MI_SYS_BufDataType_e v4;
    MI_SYS_PixelFormat_e MVar16;
    u16 uVar17;
    MI_SYS_BufInfo_t *pMVar18;
    u32 uVar19;
    MI_SYS_CompressMode_e MVar20;
    mi_sys_ChnTaskOutBufConfig_t *pmVar21;
    u32 uVar22;
    MI_LDC_IMPL_ChnInfo_t *pMVar23;
    int v3;
    u16 uVar24;
    u32 uVar26;
    mi_sys_TaskPrepareRes_e local_4c;
    MI_LDC_RES_ViewRes_t *pstLdcViewRes;

    uVar22 = (u32)pUsrData & 0xff;
    pstLdcViewRes = NULL;
    if (pstBufConfig == NULL)
        MI_SYS_Proc_BugOn(0x1b2);
    if (pstInputTask == NULL)
        MI_SYS_Proc_BugOn(0x1b3);
    devId = (MI_U8)(MI_U32)pUsrData;
    MVar6 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstInputTask->u16ChnId,2);
    if (MVar6 == 0)
    {
        pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId,pstInputTask->u16ChnId);
        if (pstChnInfo != NULL)
        {
            pMVar8 = MI_LDC_COMMON_GetLdcDevInfo(0,pstChnInfo);
            if ((((pstInputTask->u16MaxValidInputPortNum == 1) && (pMVar18 = pstInputTask->pastInputPortBufInfo[0], pMVar18 != NULL)) && (pstChnInfo->bCreated != 0)) && ((pstChnInfo->eStatus == E_MI_LDC_CHANNEL_STATUS_START && (pstChnInfo->bNeedDropTask != 1))))
            {
                local_4c = E_MI_SYS_TASK_PREPARE_DROP;
                if (pMVar18->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    if (pMVar18->stFrameData.eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
                    {
                        MVar20 = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eCompressMode;
                        DBG_KMSG(467, "invalid compress mode %d", pstInputTask->pastInputPortBufInfo[0]->stFrameData.eCompressMode);
                        goto LAB_6000bd66;
                    }
                }
                else if (pMVar18->eBufType != E_MI_SYS_BUFDATA_MULTIPLANE)
                    goto LAB_6000bce8;
                uVar19 = 0;
            LAB_6000bc96:
                uVar15 = uVar19;
                if ((uVar15 & 0xff) < (u32)pMVar18->stFrameDataMultiPlane.u8SubPlaneNum)
                    goto LAB_6000bd7e;
                MI_LDC_PASS_DealWithOuputPortSideBandMsg(pstChnInfo,1);
                if (pstDrvCMDQ == NULL)
                {
                    iVar9 = CamOsAtomicRead(&pstChnInfo->stAtomTask);
                    if (0 < iVar9)
                    {
                        iVar9 = CamOsAtomicRead(&pstChnInfo->stAtomTask);
                        DBG_KMSG(494, "riu mode atom %d drop task ", iVar9);
                        local_4c = E_MI_SYS_TASK_PREPARE_BUSY;
                        goto LAB_6000bd66;
                    }
                }
                MVar6 = _MI_LDC_PASS_TryGetViewResByConfig(pstChnInfo,pstInputTask,&pstLdcViewRes);
                if (MVar6 == 0)
                {
                    MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stPrepareDoneTime + 1,0);
                    if (pstDrvCMDQ == NULL)
                    {
                        MVar13 = 0;
                        for (uVar22 = 0; (int)(uVar22 & 0xff) < pstLdcViewRes->s32ViewNum; uVar22 = uVar22 + 1)
                        {
                            pvVar10 = pstLdcViewRes->stLdcViewInfo[uVar22 & 0xff].stLdcViewBinInfo.pVirAddr;
                            if ((pvVar10 != NULL) && (*(int *)((int)pvVar10 + 0x24) != 0))
                                MVar13 = MVar13 + 1;
                        }
                        pMVar8->u32LdcTotalBlkNum = MVar13;
                    }
                    uVar22 = (u32)pstChnInfo->u64GetInputBufferCnt;
                    iVar9 = *(int *)((int)&pstChnInfo->u64GetInputBufferCnt + 4);
                    *(u32 *)&pstChnInfo->u64GetInputBufferCnt = uVar22 + 1;
                    *(u32 *)((int)&pstChnInfo->u64GetInputBufferCnt + 4) = iVar9 + (u32)(0xfffffffe < uVar22);
                    uVar26 = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64Pts + 4);
                    *(int *)&pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts = (int)pstInputTask->pastInputPortBufInfo[0]->u64Pts;
                    *(u32 *)((int)&pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts + 4) = uVar26;
                    pmVar11 = pstChnInfo->pstInternalChnParam;
                    if ((pmVar11->bCustom != 0) && (1 < pmVar11->u8PlaneNum))
                    {
                        pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_MULTIPLANE;
                        iVar9 = 0;
                        pstBufConfig->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.u8SubPlaneNum = pmVar11->u8PlaneNum;
                        for (bVar12 = 0; uVar22 = (u32)bVar12, uVar22 < pmVar11->u8PlaneNum; bVar12 = bVar12 + 1)
                        {
                            v3 = 0;
                            uVar14 = 0;
                            *(MI_SYS_PixelFormat_e *) ((int)&pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg + uVar22 * 0x24 + 0xc) = pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt;
                            *(MI_SYS_FrameScanMode_e *) ((int)&pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg + uVar22 * 0x24 + 8) = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
                            uVar24 = 0;
                            while (v3 != *(int *)((int)&pmVar11->u32RegionNumArry + uVar22 * 4))
                            {
                                pvVar10 = pstLdcViewRes->stLdcViewInfo[iVar9].stLdcViewBinInfo.pVirAddr;
                                if (*(int *)((int)pvVar10 + 0x24) == 0)
                                {
                                    iVar9 = 2;
                                    pcVar7 = "\x1b[1;33m";
                                    DBG_WRN(560, "custom map bin is empty\n");
                                    goto LAB_6000bd66;
                                }
                                iVar1 = iVar9 * 0x1800;
                                if (*(int *)((int)pvVar10 + 0x34) != *(int *)((int)pmVar11 + iVar1 + 0x188c))
                                {
                                    DBG_WRN(567, "multi plane:%d bin%d, size %dx%d not match view%d param %dx%d\n", uVar22, v3, (u32)*(u16 *)((int)pvVar10 + 0x34), (u32)*(u16 *)((int)pvVar10 + 0x36), iVar9, (u32)*(u16 *)((int)pmVar11 + iVar1 + 0x188c), (u32)*(u16 *)((int)pmVar11 + iVar1 + 0x188e));
                                    goto LAB_6000bd66;
                                }
                                iVar9 = iVar9 + 1;
                                v3 = v3 + 1;
                                uVar17 = *(short *)((int)pvVar10 + 0x30) + *(short *)((int)pvVar10 + 0x34);
                                if (uVar14 < uVar17)
                                    uVar14 = uVar17;
                                uVar17 = *(short *)((int)pvVar10 + 0x32) + *(short *)((int)pvVar10 + 0x36);
                                if (uVar24 < uVar17)
                                    uVar24 = uVar17;
                            }
                            *(u16 *) ((int)&pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg + uVar22 * 0x24 + 6) = uVar24;
                            *(u16 *) ((int)&pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg + uVar22 * 0x24 + 4) = uVar14;
                        }
                    LAB_6000be50:
                        pstBufConfig->bSupportInplaceProcess[0] = 0;
                        pstBufConfig->bNeedAllocOutputBuf[0] = 1;
                        MVar6 = _MI_LDC_PASS_RefLdcTaskInfo(&pstInputTask->pInputTaskDrvPrivData,pMVar8->u32FrameDoneCnt, pstLdcViewRes);
                        if (MVar6 == 0)
                        {
                            MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
                            local_4c = E_MI_SYS_TASK_PREPARE_SUCCESS;
                            goto LAB_6000c252;
                        }
                        iVar9 = 1;
                        pcVar7 = "\x1b[1;31m";
                        DBG_ERR(695, "failed to get taskInfo\n");
                        goto LAB_6000bd66;
                    }
                    if (pmVar11->eWorkMode == MI_LDC_WORKMODE_STITCH)
                    {
                        if (pstLdcViewRes->stPrivateRes[0].pVirAddr == NULL)
                        {
                        LAB_6000bfee:
                            pvVar10 = pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
                            pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
                            pMVar18 = pstInputTask->pastInputPortBufInfo[0];
                            if (pMVar18->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
                            {
                                MVar20 = pMVar18->stFrameData.eCompressMode;
                            }
                            else
                                MVar20 = pMVar18->stFrameData.ePixelFormat;
                            if (MVar20 == 0x52)
                                pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt = E_MI_SYS_PIXEL_FRAME_GRAY8;
                            pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = pstChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt;
                            pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
                            pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width = *(MI_U16 *)((int)pvVar10 + 0x3c);
                            pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height = *(MI_U16 *)((int)pvVar10 + 0x3e);
                            DBG_INFO(682, "frame out port %d, %dx%d, pixel %s", 0, pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width, pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height, LDC_PIXEL_NAME(pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat));
                            goto LAB_6000be50;
                        }
                    }
                    else if (pmVar11->eWorkMode != MI_LDC_WORKMODE_NIR)
                        goto LAB_6000bfee;
                    iVar9 = 0;
                    pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_MULTIPLANE;
                    pstBufConfig->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.u8SubPlaneNum = 2 ;
                    pMVar23 = pstChnInfo;
                    pmVar21 = pstBufConfig;
                    while ( 1 )
                    {
                        pMVar18 = pstInputTask->pastInputPortBufInfo[0];
                        if (pMVar18->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
                        {
                            MVar16 = *(MI_SYS_PixelFormat_e *)((int)&pMVar18->stFrameData + iVar9 * 0x48 + 8);
                        }
                        else
                            MVar16 = pMVar18->stFrameData.ePixelFormat;
                        if (MVar16 == E_MI_SYS_PIXEL_FRAME_GRAY8)
                            pMVar23->stOutPortInfo[0].stPortMode.ePixelFmt = E_MI_SYS_PIXEL_FRAME_GRAY8;
                        pMVar2 = pMVar23->stOutPortInfo;
                        pMVar23 = (MI_LDC_IMPL_ChnInfo_t *)&pMVar23->bAttached;
                        pmVar21->astOutputPortPerfBufConfig[0].stFrameCfg.eCompressMode = pMVar2->stPortMode.ePixelFmt;
                        pmVar21->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
                        if (iVar9 != 0)
                            break;
                        iVar9 = 1;
                        pmVar21 = (mi_sys_ChnTaskOutBufConfig_t *) &pmVar21->astOutputPortPerfBufConfig[0].u32Flags;
                    }
                    pvVar10 = pstLdcViewRes->stLdcViewInfo[0].stLdcViewBinInfo.pVirAddr;
                    if (*(s8 *)((int)pvVar10 + 6) == 1)
                    {
                        pstBufConfig->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[0]. u16Width = *(MI_U16 *)((int)pvVar10 + 0x34);
                        pstBufConfig->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[0]. u16Height = *(MI_U16 *)((int)pvVar10 + 0x36);
                        pstBufConfig->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[1]. u16Width = *(MI_U16 *)((int)pvVar10 + 0x3c);
                        pstBufConfig->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[1]. u16Height = *(MI_U16 *)((int)pvVar10 + 0x3e);
                    LAB_6000c0f4:
                        iVar9 = 0;
                        pstChnInfo->stOutPortInfo[0].u32PlaneNum = 2;
                        pmVar21 = pstBufConfig;
                        pMVar23 = pstChnInfo;
                        while ( 1 )
                        {
                            pMVar23->stOutPortInfo[0].stPortMode.u16Width = pmVar21->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[0]. u16Width;
                            pMVar23->stOutPortInfo[0].stPortMode.u16Height = pmVar21->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[0]. u16Height;
                            DBG_INFO(658, "multiplane out frame%d port0, %dx%d, pixel %s", iVar9, pmVar21->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[0].u16Width, pmVar21->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[0].u16Height, LDC_PIXEL_NAME(pmVar21->astOutputPortPerfBufConfig[0].stFrameCfg.eCompressMode));
                            pmVar21 = (mi_sys_ChnTaskOutBufConfig_t *) &pmVar21->astOutputPortPerfBufConfig[0].u32Flags;
                            pMVar23 = (MI_LDC_IMPL_ChnInfo_t *)&pMVar23->bAttached;
                            if (iVar9 != 0)
                                break;
                            iVar9 = 1;
                        }
                        goto LAB_6000be50;
                    }
                    bVar12 = 0;
                    while ( 1 )
                    {
                        if (pstLdcViewRes->s32ViewNum <= (int)(u32)bVar12)
                            goto LAB_6000c0f4;
                        pstBinHead = pstLdcViewRes->stLdcViewInfo[bVar12].stLdcViewBinInfo.pVirAddr;
                        if (pstBinHead->u32NumRuns != 0)
                            break;
                    LAB_6000c18a:
                        bVar12 = bVar12 + 1;
                    }
                    bVar5 = MI_LDC_DRV_BinId2FrameId(pstChnInfo,pstBinHead);
                    uVar19 = (u32)bVar5;
                    if (uVar19 < 2)
                    {
                        *(MI_U16 *) ((int)&pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg + uVar19 * 0x24 + 4) = pstBinHead->stLdcOutputImage.u16Width;
                        *(MI_U16 *) ((int)&pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg + uVar19 * 0x24 + 6) = pstBinHead->stLdcOutputImage.u16Height;
                        goto LAB_6000c18a;
                    }
                    uVar22 = 2;
                    DBG_ERR(641, "max plane:%u <= bin plane:%u\n", 2, uVar19);
                }
                else
                {
                    uVar19 = (u32)pstInputTask->u16ChnId;
                    DBG_ERR(503, "dev:%d chn:%d failed to get view res\n", uVar22, (u32)pstInputTask->u16ChnId);
                }
            }
            else
            {
            LAB_6000bce8:
                pcVar7 = MI_SYS_Proc_FuncName();
                pMVar18 = pstInputTask->pastInputPortBufInfo[0];
                if (pMVar18 == NULL)
                {
                    v4 = ~E_MI_SYS_BUFDATA_RAW;
                    MI_SYS_Proc_Print(4,4,"","\x1b[0;37m", "maxinputnum %d, inputbufinfo 0x%px buftype:%d chnstatus:%d drop:%d", IS_PRINT_MATCH_ldc, __FILE__ ,pcVar7,0x1c6,(u32)pstInputTask->u16MaxValidInputPortNum,pMVar18,v4, pstChnInfo->eStatus,(u32)pstChnInfo->bNeedDropTask);
                }
                else
                {
                    v4 = pMVar18->eBufType;
                    MI_SYS_Proc_Print(4, 4, "", "\x1b[0;37m", "maxinputnum %d, inputbufinfo 0x%px buftype:%d chnstatus:%d drop:%d", IS_PRINT_MATCH_ldc, __FILE__, pcVar7, 0x1c6, (u32)pstInputTask->u16MaxValidInputPortNum, pMVar18, pMVar18->eBufType, pstChnInfo->eStatus, (u32)pstChnInfo->bNeedDropTask);
                }
                pstChnInfo->bNeedDropTask = 0;
                local_4c = E_MI_SYS_TASK_PREPARE_DROP;
            }
            goto LAB_6000bd66;
        }
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstInputTask->u16ChnId,3);
        DBG_ERR(442, "Cannot find devid:%d chn:%d ChnInfo\n", uVar22, (u32)pstInputTask->u16ChnId);
    }
    local_4c = E_MI_SYS_TASK_PREPARE_DROP;
LAB_6000c252:
    return local_4c;
LAB_6000bd7e:
    uVar19 = uVar15 + 1;
    if (*(int *)((int)&pMVar18->stFrameData + uVar15 * 0x48 + 0xc) != 0)
        goto code_r0x6000bd8c;
    goto LAB_6000bc96;
code_r0x6000bd8c:
    MVar20 = *(MI_SYS_CompressMode_e *) ((int)&pstInputTask->pastInputPortBufInfo[0]->stFrameData + uVar15 * 0x48 + 0xc);
    DBG_KMSG(479, "invalid compress mode %d", MVar20);
LAB_6000bd66:
    if (pstLdcViewRes != NULL)
        MI_LDC_RES_PutViewRes(pstChnInfo,pstLdcViewRes);
    MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
    goto LAB_6000c252;
}

static void _MI_LDC_PASS_DealWithIputPortSideBandMsg(mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BufInfo_t **ppMVar1;
    MI_SYS_BufInfo_t *pMVar2;
    MI_SYS_BufInfo_t **ppMVar3;
    MI_SYS_BufInfo_t *pMVar5;
    u32 uVar6;
    MI_SYS_BufInfo_t **ppMVar4;

    ppMVar1 = pstOutputTask->pastOutputPortBufInfo;
    ppMVar3 = pstInputTask->pastInputPortBufInfo;
    do
    {
        ppMVar4 = ppMVar3 + 1;
        pMVar5 = *ppMVar3;
        if ((pMVar5 != NULL) && (pMVar2 = *ppMVar1, pMVar2 != NULL))
        {
            uVar6 = *(u32 *)((int)&pMVar5->u64SidebandMsg + 4);
            if (uVar6 >> 0x1c == 1)
            {
                *(int *)&pMVar2->u64SidebandMsg = (int)pMVar5->u64SidebandMsg;
                *(u32 *)((int)&pMVar2->u64SidebandMsg + 4) = uVar6;
                *(u32 *)((int)&(*ppMVar1)->u64SidebandMsg + 4) = *(u32 *)((int)&(*ppMVar1)->u64SidebandMsg + 4) | 0x8000000;
                pMVar5 = *ppMVar3;
                *(u32 *)&pMVar5->u64SidebandMsg = (*(u32 *)((int)&pMVar5->u64SidebandMsg + 4) & 0xfffffff) >> 0x1b;
                *(u32 *)((int)&pMVar5->u64SidebandMsg + 4) = 0;
            }
            (*ppMVar1)->u32SequenceNumber = (*ppMVar3)->u32SequenceNumber;
            (*ppMVar1)->bDrop = (*ppMVar3)->bDrop;
        }
        ppMVar1 = ppMVar1 + 1;
        ppMVar3 = ppMVar4;
    } while (ppMVar4 != (MI_SYS_BufInfo_t **)&pstInputTask->u16TaskFence);
}

static mi_sys_TaskStatus_e _MI_LDC_PASS_LdcEnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    char *pcVar1;
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo;
    MS_S32 MVar3;
    MI_U8 devId;
    MI_SYS_BufDataType_e v4;
    int iVar4;
    MI_LDC_IMPL_TimeTrace_t *pstTrace;
    MI_SYS_BufInfo_t *pMVar5;
    u32 uVar6;
    mi_sys_ChnOutputTaskInfo_t *p0;
    short sVar7;
    mi_sys_TaskStatus_e mVar8;
    u64 uVar9;
    MI_BOOL bIdleVal;

    DBG_TRACE(759, "");
    if (pstInputTask == NULL)
        MI_SYS_Proc_BugOn(0x2f9);
    devId = (MI_U8)(MI_U32)pUsrData;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstInputTask->u16ChnId,2);
    if (MVar2 == 0)
    {
        pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId,pstInputTask->u16ChnId);
        if (pstChnInfo == NULL)
        {
            MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstInputTask->u16ChnId,3);
            DBG_ERR(768, "Cannot find devid:%d chn:%d ChnInfo\n", (u32)pUsrData & 0xff, (u32)pstInputTask->u16ChnId);
        }
        else
        {
            pstDevInfo = MI_LDC_COMMON_GetLdcDevInfo(0,pstChnInfo);
            pstTrace = pstChnInfo->stDebug.stPrepareDoneTime + 1;
            if ((((pstInputTask->u16MaxValidInputPortNum == 1) && (pstInputTask->pastInputPortBufInfo[0] != NULL)) && (pstOutputTask != NULL)) && ((pstChnInfo->bCreated != 0 && (pstChnInfo->eStatus == E_MI_LDC_CHANNEL_STATUS_START))))
            {
                if (pstOutputTask->bOutputPortMaskedByFrmrateCtrl[0] == 0)
                {
                LAB_6000acd8:
                    if (pstOutputTask->pastOutputPortBufInfo[0] != NULL)
                    {
                        uVar6 = (u32)pstChnInfo->stOutPortInfo[0].u64GetOutputBufferCnt;
                        iVar4 = *(int *)((int)&pstChnInfo->stOutPortInfo[0].u64GetOutputBufferCnt + 4);
                        *(u32 *)&pstChnInfo->stOutPortInfo[0].u64GetOutputBufferCnt = uVar6 + 1;
                        *(u32 *)((int)&pstChnInfo->stOutPortInfo[0].u64GetOutputBufferCnt + 4) = iVar4 + (u32)(0xfffffffe < uVar6);
                        if (g_stModParam.bClearInputPadding != 0)
                            MI_LDC_DRV_InBufClearPadding(pstInputTask,0);
                        _MI_LDC_PASS_DealWithIputPortSideBandMsg(pstInputTask,pstOutputTask);
                        if ((0 < pstChnInfo->stDebug.s32DumpInStrmCnt[1]) && ((pstChnInfo->pstInternalChnParam)->eInputBindType != E_MI_SYS_BIND_TYPE_HW_AUTOSYNC))
                        {
                            MI_LDC_DEBUG_PassWriteInTaskFile(pstChnInfo,pstInputTask);
                            pstChnInfo->stDebug.s32DumpInStrmCnt[1] = pstChnInfo->stDebug.s32DumpInStrmCnt[1] + -1;
                        }
                        uVar6 = (u32)pstChnInfo->u64GetInputBufferTodoCnt;
                        iVar4 = *(int *)((int)&pstChnInfo->u64GetInputBufferTodoCnt + 4);
                        *(u32 *)&pstChnInfo->u64GetInputBufferTodoCnt = uVar6 + 1;
                        *(u32 *)((int)&pstChnInfo->u64GetInputBufferTodoCnt + 4) = iVar4 + (u32)(0xfffffffe < uVar6);
                        pstChnInfo->stSrcWin.ePixelFormat = pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePixelFormat;
                        pstChnInfo->stSrcWin.u32Stride[0] = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32Stride[0];
                        pstDevInfo->pstLdcCmdQInf = pstDrvCMDQ;
                        MI_LDC_COMMON_TraceTime(pstTrace,1);
                        MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stFrameDoneTime + 1,0);
                        uVar9 = CamOsGetJiffies();
                        pstChnInfo->u64Last_jiffies = uVar9;
                        MVar2 = _MI_LDC_PASS_RefLdcTaskInfo(&pstOutputTask->pOutputTaskDrvPrivData,pstDevInfo->u32FrameDoneCnt, *(MI_LDC_RES_ViewRes_t **) ((int)pstInputTask->pInputTaskDrvPrivData + 4));
                        if (MVar2 == 0)
                        {
                            if ((pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME) && (pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA))
                            {
                                p0 = &pstChnInfo->stChnOutputTask;
                                pMVar5 = &pstChnInfo->stOutputPortBufInfo;
                                CamOsMemcpy(&pstChnInfo->stChnInputTask,pstInputTask,0x40);
                                CamOsMemcpy(p0,pstOutputTask,0x98);
                                CamOsMemcpy(pMVar5,pstOutputTask->pastOutputPortBufInfo[0],0x270);
                                DBG_DEBUG(843, "set InputTask: 0x%pX OutputTask: 0x%pX BufInfo: 0x%pX", &pstChnInfo->stChnInputTask, p0, pMVar5);
                                CamOsAtomicIncReturn(&pstChnInfo->stAtomTask);
                                MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
                                mVar8 = E_MI_SYS_TASK_RUNING;
                                goto LAB_6000ae1e;
                            }
                            MVar2 = MI_LDC_DRV_LdcProcess(pstDevInfo,pstInputTask,pstOutputTask,NULL );
                            if (MVar2 == 0)
                            {
                                CamOsAtomicIncReturn(&pstChnInfo->stAtomTask);
                                MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
                                _MI_LDC_PASS_CheckInsertCmdqTimeOutEvent(pstChnInfo,1,pstDrvCMDQ);
                                mVar8 = E_MI_SYS_TASK_RUNING;
                                goto LAB_6000ae1e;
                            }
                            bIdleVal = 0;
                            if (MVar2 != MI_ERR_LDC_BUSY)
                            {
                                DBG_ERR(860, "kick fail \n");
                                if (pstDrvCMDQ != NULL)
                                {
                                    sVar7 = 0x1f;
                                    do
                                    {
                                        sVar7 = sVar7 + -1;
                                        (*pstDrvCMDQ->MHAL_CMDQ_IsCmdqEmptyIdle)(pstDrvCMDQ,&bIdleVal);
                                        CamOsMsSleepInterruptible(1);
                                        if (sVar7 == 0)
                                        {
                                            DBG_ERR(870, "kick fail,wait cmdq idle 30ms reset engine\n");
                                            break;
                                        }
                                    } while (bIdleVal == 0);
                                    if (bIdleVal == 1)
                                    {
                                        DBG_WRN(877, "kick fail reset cmdq engine\n");
                                        MVar3 = (*pstDrvCMDQ->MHAL_CMDQ_CmdqResetEngine)(pstDrvCMDQ);
                                        if (MVar3 != 0)
                                        {
                                            DBG_ERR(880, "reset cmdq Fail \n");
                                            MI_SYS_Proc_BugOn(0x371);
                                        }
                                    }
                                }
                                DBG_WRN(886, "channel %d, drop task\n", (u32)pstInputTask->u16ChnId);
                            }
                        }
                        else
                            DBG_ERR(832, "failed to get taskInfo\n");
                        goto LAB_6000ac5e;
                    }
                }
                else if (pstOutputTask->pastOutputPortBufInfo[0] != NULL)
                {
                    MI_SYS_Proc_BugOn(0x312);
                    goto LAB_6000acd8;
                }
                uVar6 = (u32)pstChnInfo->stOutPortInfo[0].u64GetOutputBuffFailCnt;
                iVar4 = *(int *)((int)&pstChnInfo->stOutPortInfo[0].u64GetOutputBuffFailCnt + 4);
                *(u32 *)&pstChnInfo->stOutPortInfo[0].u64GetOutputBuffFailCnt = uVar6 + 1;
                *(u32 *)((int)&pstChnInfo->stOutPortInfo[0].u64GetOutputBuffFailCnt + 4) = iVar4 + (u32)(0xfffffffe < uVar6);
            }
            else
            {
                pcVar1 = MI_SYS_Proc_FuncName();
                pMVar5 = pstInputTask->pastInputPortBufInfo[0];
                if (pMVar5 == NULL)
                {
                    v4 = ~E_MI_SYS_BUFDATA_RAW;
                    MI_SYS_Proc_Print(4,4,"","\x1b[0;37m", "maxValidinputNum %d, inputbufferinfo 0x%px, buftype %d pstOutputTask:%px chnstatus:%d" ,IS_PRINT_MATCH_ldc, __FILE__ ,pcVar1,0x308,(u32)pstInputTask->u16MaxValidInputPortNum,pMVar5,v4, pstOutputTask,pstChnInfo->eStatus);
                }
                else
                {
                    v4 = pMVar5->eBufType;
                    MI_SYS_Proc_Print(4, 4, "", "\x1b[0;37m", "maxValidinputNum %d, inputbufferinfo 0x%px, buftype %d pstOutputTask:%px chnstatus:%d", IS_PRINT_MATCH_ldc, __FILE__, pcVar1, 0x308, (u32)pstInputTask->u16MaxValidInputPortNum, pMVar5, pMVar5->eBufType, pstOutputTask, pstChnInfo->eStatus);
                }
            }
        LAB_6000ac5e:
            MI_LDC_COMMON_TraceTime(pstTrace,1);
            MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stFrameDoneTime + 1,1);
            MI_LDC_RES_PutViewRes(pstChnInfo,*(void **)((int)pstInputTask->pInputTaskDrvPrivData + 4));
            _MI_LDC_PASS_DerefLdcTaskInfo(&pstInputTask->pInputTaskDrvPrivData);
            if ((pstOutputTask != NULL) && (pstOutputTask->pOutputTaskDrvPrivData != NULL))
                _MI_LDC_PASS_DerefLdcTaskInfo(&pstOutputTask->pOutputTaskDrvPrivData);
            MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
            DBG_TRACE(913, "");
        }
    }
    mVar8 = E_MI_SYS_TASK_DROP;
LAB_6000ae1e:
    return mVar8;
}

static MI_S32 _MI_LDC_PASS_LdcBarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    DBG_TRACE(923, "");
    return 0;
}

static MI_U16 _MI_LDC_PASS_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value = 0;

    (*cmdinf->MHAL_CMDQ_ReadDummyRegCmdq)(cmdinf,&u16Value);
    return u16Value;
}

static MI_BOOL _MI_LDC_PASS_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    u32 uVar1;

    uVar1 = (u32)u16ReadFence - (u32)u16SwFence;
    if ((u32)u16ReadFence < (u32)u16SwFence)
        uVar1 = uVar1 + 0x10000;
    return uVar1 < 0x8000;
}

static mi_sys_TaskStatus_e _MI_LDC_PASS_LdcCheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_BOOL MVar1;
    MI_U16 u16ReadFence;
    MI_S32 MVar3;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_IMPL_DevInfo_t *pMVar4;
    u32 uVar5;
    int iVar6;
    MI_BOOL bVar7;
    u64 p1;
    u64 uVar8;

    DBG_TRACE(958, "");
    if (pstInputTask == NULL)
        MI_SYS_Proc_BugOn(0x3c1);
    MVar3 = MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)(MI_U32)pUsrData,pstInputTask->u16ChnId,2);
    if (MVar3 == 0)
    {
        pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo((MI_U8)(MI_U32)pUsrData,pstInputTask->u16ChnId);
        if (pstChnInfo != NULL)
        {
            pMVar4 = MI_LDC_COMMON_GetLdcDevInfo(0,pstChnInfo);
            if (pstDrvCMDQ == NULL)
            {
                uVar8 = pstChnInfo->u64Last_jiffies;
                p1 = CamOsGetJiffies();
                uVar8 = CamOsJiffiesDiff(uVar8,p1);
                iVar6 = (int)(uVar8 >> 0x20);
                uVar5 = CamOsGetHz();
                bVar7 = iVar6 == 0;
                if (iVar6 == 0)
                    bVar7 = (u32)uVar8 <= uVar5 << 1;
                if (!bVar7)
                    DBG_KMSG(989, "LDC NO ISR for more than 2 seconds!!!, force drop input task.");
                bVar7 = *(MI_U32 *)pstInputTask->pInputTaskDrvPrivData != pMVar4->u32FrameDoneCnt;
            }
            else
            {
                u16ReadFence = _MI_LDC_PASS_ReadFence(pstDrvCMDQ);
                MVar1 = _MI_LDC_PASS_CheckFenceDone(u16ReadFence,pstInputTask->u16TaskFence);
                bVar7 = MVar1 == 1;
            }
            MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
            DBG_TRACE(1000, "");
            return (u32)bVar7;
        }
        MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)(MI_U32)pUsrData,pstInputTask->u16ChnId,3);
        DBG_ERR(968, "Cannot find devid:%d chn:%d ChnInfo\n", (u32)pUsrData & 0xff, (u32)pstInputTask->u16ChnId);
    }
    return E_MI_SYS_TASK_DROP;
}

static mi_sys_TaskStatus_e _MI_LDC_PASS_LdcDequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_U8 devId;

    DBG_TRACE(1012, "");
    if (pstInputTask == NULL)
        MI_SYS_Proc_BugOn(0x3f7);
    _MI_LDC_PASS_DerefLdcTaskInfo(&pstInputTask->pInputTaskDrvPrivData);
    devId = (MI_U8)(MI_U32)pUsrData;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstInputTask->u16ChnId,2);
    if (MVar2 == 0)
    {
        pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId,pstInputTask->u16ChnId);
        if (pstChnInfo != NULL)
        {
            if ((0 < pstChnInfo->stDebug.s32DumpInStrmCnt[1]) && ((pstChnInfo->pstInternalChnParam)->eInputBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC))
            {
                MI_LDC_DEBUG_PassWriteInTaskFile(pstChnInfo,pstInputTask);
                pstChnInfo->stDebug.s32DumpInStrmCnt[1] = pstChnInfo->stDebug.s32DumpInStrmCnt[1] + -1;
            }
            MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
            return E_MI_SYS_TASK_DONE;
        }
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstInputTask->u16ChnId,3);
        DBG_ERR(1024, "Cannot find devid:%d chn:%d ChnInfo\n", (u32)pUsrData & 0xff, (u32)pstInputTask->u16ChnId);
    }
    return E_MI_SYS_TASK_DROP;
}

static mi_sys_TaskStatus_e _MI_LDC_PASS_LdcCheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    MI_BOOL MVar1;
    MI_U16 u16ReadFence;
    char *pcVar2;
    MI_S32 MVar3;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_IMPL_DevInfo_t *pMVar4;
    int iVar5;
    MI_U32 u32Rgb888Color;
    mi_ldc_ChnParam_t *pmVar6;
    mi_sys_TaskStatus_e mVar7;
    u32 uVar8;
    MI_LDC_IMPL_TimeTrace_t *pstTrace;
    MI_BOOL bVar9;
    u64 uVar10;
    u64 uVar11;

    DBG_TRACE(1050, "");
    if (pstOutputTask == NULL)
        MI_SYS_Proc_BugOn(0x41d);
    MVar3 = MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)(MI_U32)pUsrData,pstOutputTask->u16ChnId,2);
    if (MVar3 != 0)
        return E_MI_SYS_TASK_DROP;
    pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo((MI_U8)(MI_U32)pUsrData,pstOutputTask->u16ChnId);
    if ((pstChnInfo == NULL) || (pstChnInfo->bCreated == 0))
    {
        pcVar2 = MI_SYS_Proc_FuncName();
        uVar8 = 0;
        if (pstChnInfo != NULL)
        {
            uVar8 = (u32)pstChnInfo->bCreated;
            MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "Cannot find devid:%d chn:%d ChnInfo, Created:%d\n", IS_PRINT_MATCH_ldc, __FILE__, pcVar2, 0x423, (u32)pUsrData & 0xff, (u32)pstOutputTask->u16ChnId, (u32)pstChnInfo->bCreated);
        }
        else
            MI_SYS_Proc_Print(1,1,"","\x1b[1;31m","Cannot find devid:%d chn:%d ChnInfo, Created:%d\n", IS_PRINT_MATCH_ldc, __FILE__ ,pcVar2,0x423,(u32)pUsrData & 0xff,(u32)pstOutputTask->u16ChnId,uVar8);
        if (pstChnInfo != NULL)
        {
        LAB_6000a830:
            MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stProcessTime + 1,1);
            MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stFrameDoneTime + 1,1);
        }
        mVar7 = E_MI_SYS_TASK_DROP;
    }
    else
    {
        pMVar4 = MI_LDC_COMMON_GetLdcDevInfo(0,pstChnInfo);
        if (pstDrvCMDQ == NULL)
        {
            uVar11 = pstChnInfo->u64Last_jiffies;
            uVar10 = CamOsGetJiffies();
            uVar11 = CamOsJiffiesDiff(uVar11,uVar10);
            iVar5 = (int)(uVar11 >> 0x20);
            uVar8 = CamOsGetHz();
            bVar9 = iVar5 == 0;
            if (iVar5 == 0)
                bVar9 = (u32)uVar11 <= uVar8 << 1;
            if (!bVar9)
            {
                DBG_KMSG(1085, "LDC NO ISR for more than 2 seconds!!!, force drop input task.");
                uVar11 = pstChnInfo->u64Last_jiffies;
                DBG_ERR(1086, "%llu %llu %d\n", pstChnInfo->u64Last_jiffies, CamOsGetJiffies(), CamOsGetHz());
            }
            if (*(MI_U32 *)pstOutputTask->pOutputTaskDrvPrivData != pMVar4->u32FrameDoneCnt)
                goto LAB_6000a8d6;
        }
        else
        {
            u16ReadFence = _MI_LDC_PASS_ReadFence(pstDrvCMDQ);
            MVar1 = _MI_LDC_PASS_CheckFenceDone(u16ReadFence,pstOutputTask->u16TaskFence);
            if (MVar1 == 1)
            {
                DBG_KMSG(1073, "readfence %d, swfence %d, framedone cnt %d, isrcnt %d .", (u32)u16ReadFence, (u32)pstOutputTask->u16TaskFence, pMVar4->u32FrameDoneCnt, pMVar4->u32IsrCnt);
            LAB_6000a8d6:
                MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stProcessTime + 1,1);
                if ((pstOutputTask->pastOutputPortBufInfo[0] == NULL) || (-1 < (int)(pstOutputTask->pastOutputPortBufInfo[0]->bDrop << 0x1f)))
                {
                    pstTrace = pstChnInfo->stDebug.stLdcClearPadding + 1;
                    MI_LDC_COMMON_TraceTime(pstTrace,0);
                    pmVar6 = pstChnInfo->pstInternalChnParam;
                    u32Rgb888Color = 0;
                    if (pmVar6->bBgColor != 0)
                        u32Rgb888Color = pmVar6->u32BgColor;
                    MVar3 = MI_LDC_DRV_OutBufClearPadding(*(MI_LDC_RES_ViewRes_t **) ((int)pstOutputTask->pOutputTaskDrvPrivData + 4),pstOutputTask, u32Rgb888Color);
                    if (MVar3 == 0)
                    {
                        mVar7 = E_MI_SYS_TASK_DONE;
                    }
                    else
                    {
                        mVar7 = E_MI_SYS_TASK_DROP;
                        DBG_ERR(1114, "clear buf padding fail\n\n");
                    }
                    MI_LDC_COMMON_TraceTime(pstTrace,1);
                    if (mVar7 != E_MI_SYS_TASK_DROP)
                        goto LAB_6000a86e;
                }
                else
                    DBG_KMSG(1102, "drop framefence %d\n", (u32)pstOutputTask->u16TaskFence);
                goto LAB_6000a830;
            }
        }
        mVar7 = E_MI_SYS_TASK_RUNING;
    }
LAB_6000a86e:
    MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
    DBG_TRACE(1127, "");
    return mVar7;
}

static mi_sys_TaskStatus_e _MI_LDC_PASS_LdcDequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    int iVar3;
    MI_U8 devId;

    DBG_TRACE(1141, "");
    if (pstOutputTask == NULL)
        MI_SYS_Proc_BugOn(0x478);
    devId = (MI_U8)(MI_U32)pUsrData;
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstOutputTask->u16ChnId,2);
    if (MVar2 == 0)
    {
        pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId,pstOutputTask->u16ChnId);
        if (pstChnInfo != NULL)
        {
            iVar3 = CamOsAtomicRead(&pstChnInfo->stAtomTask);
            if (iVar3 == 0)
                MI_SYS_Proc_BugOn(0x484);
            if (0 < pstChnInfo->stDebug.s32DumpOutStrmCnt[1])
            {
                MI_LDC_DEBUG_PassWriteOutTaskFile(pstChnInfo,pstOutputTask);
                pstChnInfo->stDebug.s32DumpOutStrmCnt[1] = pstChnInfo->stDebug.s32DumpOutStrmCnt[1] + -1 ;
            }
            MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stFrameDoneTime + 1,1);
            MI_LDC_DEBUG_PassGetBufCnt(pstChnInfo,pstOutputTask);
            MI_LDC_RES_PutViewRes(pstChnInfo,*(void **)((int)pstOutputTask->pOutputTaskDrvPrivData + 4));
            CamOsAtomicDecReturn(&pstChnInfo->stAtomTask);
            MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
            _MI_LDC_PASS_DerefLdcTaskInfo(&pstOutputTask->pOutputTaskDrvPrivData);
            DBG_TRACE(1199, "");
            return E_MI_SYS_TASK_DONE;
        }
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstOutputTask->u16ChnId,3);
        DBG_ERR(1152, "Cannot find devid:%d chn:%d ChnInfo\n", (u32)pUsrData & 0xff, (u32)pstOutputTask->u16ChnId);
    }
    return E_MI_SYS_TASK_DROP;
}

static MI_BOOL _MI_LDC_PASS_LdcNeedCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    if (g_stModParam.au32CmdqBuffSize[1] != 0)
    {
        *pu32CmdqSize = g_stModParam.au32CmdqBuffSize[1];
        return 0;
    }
    return 1;
}

static MI_U32 _MI_LDC_PASS_LdcOnResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pMVar1;
    u32 v2;
    MI_U32 MVar3;

    v2 = (u32)pUsrData & 0xff;
    if (g_stLdcModRes.u8InitCnt != 0)
        CamOsTsemDown(g_stLdcModRes.stDevLock + v2);
    pMVar1 = MI_LDC_COMMON_GetLdcDevInfo((MI_U8)(MI_U32)pUsrData,NULL);
    if (pMVar1 == NULL)
    {
        MVar3 = MI_ERR_LDC_DEV_NOT_CREATE;
        DBG_ERR(1240, "dev%d not created\n", v2);
    }
    else
    {
        MVar3 = DRV_LDC_Reset(pMVar1->hLdcHandle);
        if (MVar3 == 0)
        {
            DBG_WRN(1251, "reset ldc %d\n", v2);
        }
        else
            DBG_ERR(1248, "DRV_LDC_Reset Error\n");
    }
    if (g_stLdcModRes.u8InitCnt != 0)
        CamOsTsemUp(g_stLdcModRes.stDevLock + v2);
    return MVar3;
}

static MI_U32 _MI_LDC_PASS_LdcOnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_U8 u8DevId;
    MI_S32 MVar3;
    MI_LDC_IMPL_ChnInfo_t *pMVar4;
    int iVar5;
    MI_U16 chnId;
    MI_U32 MVar6;
    s8 cVar7;
    int iVar8;
    MI_LDC_IMPL_DevInfo_t *pMVar2;

    if (u8PassId == 1)
    {
        u8DevId = (MI_U8)(MI_U32)pUsrData;
        pMVar2 = MI_LDC_COMMON_GetLdcDevInfo(u8DevId,NULL);
        if (pMVar2 == NULL)
        {
            MVar6 = MI_ERR_LDC_DEV_NOT_CREATE;
            DBG_ERR(1278, "dev%d not created\n", (u32)pUsrData & 0xff);
        }
        else
        {
            iVar8 = 0;
            do
            {
                chnId = (MI_U16)iVar8;
                MVar3 = MI_LDC_COMMON_ChannelLockOperate(NULL,u8DevId,chnId,0);
                if (MVar3 != 0)
                    return MI_ERR_LDC_DEV_NOT_CREATE;
                pMVar4 = MI_LDC_COMMON_GetLdcChnInfo(u8DevId,chnId);
                if (pMVar4 != NULL)
                {
                    cVar7 = 26;
                    while (iVar5 = CamOsAtomicRead(&pMVar4->stAtomTask), iVar5 != 0)
                    {
                        cVar7 = cVar7 + -1;
                        if (cVar7 == 0)
                        {
                            DBG_WRN(1302, "LDC task is\'t done\n");
                            MI_LDC_COMMON_ChannelLockOperate(NULL,u8DevId,chnId,1);
                            goto LAB_60009db8;
                        }
                        MI_LDC_COMMON_ChannelLockOperate(NULL,u8DevId,chnId,1);
                        CamOsMsSleep(10);
                        MVar3 = MI_LDC_COMMON_ChannelLockOperate(NULL,u8DevId,chnId,0);
                        if (MVar3 != 0)
                            return MI_ERR_LDC_DEV_NOT_CREATE;
                    }
                }
                iVar8 = iVar8 + 1;
                MI_LDC_COMMON_ChannelLockOperate(NULL,u8DevId,chnId,1);
            } while (iVar8 != 0x10);
            MVar6 = 0;
        }
    }
    else
    {
        DBG_ERR(1270, "%hhu is don\'t match %d\n", (u32)u8PassId, 1);
    LAB_60009db8:
        MVar6 = MI_ERR_LDC_FAIL;
    }
    return MVar6;
}

static MI_U32 _MI_LDC_PASS_LdcOnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_U32 MVar1;

    if (u8PassId == 1)
    {
        MVar1 = 0;
    }
    else
    {
        DBG_ERR(1328, "%hhu is don\'t match %d\n", (u32)u8PassId, 1);
        MVar1 = MI_ERR_LDC_FAIL;
    }
    return MVar1;
}

static MI_S32 _MI_LDC_PASS_LdcOnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pMVar2;
    MI_S32 v2;

    if ((u8PassId == 1) && (ePmMode == E_MI_SYS_NORMAL_STR))
    {
        pMVar2 = MI_LDC_COMMON_GetLdcDevInfo((MI_U8)(MI_U32)pUsrData,NULL);
        if (pMVar2 == NULL)
        {
            DBG_ERR(1358, "dev%d not created\n", (u32)pUsrData & 0xff);
            return MI_ERR_LDC_DEV_NOT_CREATE;
        }
        v2 = DRV_LDC_DisableClock(pMVar2->hLdcHandle);
        if (v2 == 0)
            return 0;
        DBG_ERR(1366, "disable clock fail %d\n", v2);
    }
    else
        DBG_ERR(1350, "%hhu is\'t support %d\n", (u32)u8PassId, ePmMode);
    return MI_ERR_LDC_FAIL;
}

static MI_S32 _MI_LDC_PASS_LdcOnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_LDC_IMPL_DevInfo_t *pMVar2;
    MI_S32 v2;

    if ((u8PassId == 1) && (ePmMode == E_MI_SYS_NORMAL_STR))
    {
        pMVar2 = MI_LDC_COMMON_GetLdcDevInfo((MI_U8)(MI_U32)pUsrData,NULL);
        if (pMVar2 == NULL)
        {
            DBG_ERR(1396, "dev%d not created\n", (u32)pUsrData & 0xff);
            return MI_ERR_LDC_DEV_NOT_CREATE;
        }
        v2 = DRV_LDC_EnableClock(pMVar2->hLdcHandle);
        if (v2 == 0)
            return 0;
        DBG_ERR(1405, "enable clock fail %d\n", v2);
    }
    else
        DBG_ERR(1388, "%hhu is\'t support %d\n", (u32)u8PassId, ePmMode);
    return MI_ERR_LDC_FAIL;
}

static MI_S32 _MI_LDC_PASS_LdcOnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_U16 MVar1;

    if (pstPortBindCaps == NULL)
    {
        MI_SYS_Proc_BugOn(0x591);
        MI_SYS_Proc_BugOn(0x592);
    }
    pstPortBindCaps->u16ExtSupportedBindMode = 1;
    if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_ISP)
    {
        if (pstChnPeerOutputPort->u8PortId == 1)
        {
            MVar1 = 9;
        }
        else
        {
            if (pstChnPeerOutputPort->u8PortId != 3)
                return 0;
            MVar1 = 4;
        }
        pstPortBindCaps->u16ExtSupportedBindMode = MVar1;
    }
    return 0;
}

static MI_S32 _MI_LDC_PASS_LdcOnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    if (pstPortBindCaps == NULL)
        MI_SYS_Proc_BugOn(0x5ac);
    pstPortBindCaps->u16ExtSupportedBindMode = 1;
    if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_SCL)
        pstPortBindCaps->u16ExtSupportedBindMode = 9;
    return 0;
}

static MI_S32 _MI_LDC_PASS_LdcOnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    MI_S32 MVar2;

    if (pstChnCurInputPort->u16ChnId < 0x11)
    {
        if ((pstChnCurInputPort->eModId == E_MI_MODULE_ID_LDC) && (MVar2 = MI_LDC_COMMON_ChannelLockOperate (NULL,pstChnCurInputPort->u8DevId,pstChnCurInputPort->u16ChnId,0 ), MVar2 == 0))
        {
            pPrivate = MI_LDC_COMMON_GetLdcChnInfo(pstChnCurInputPort->u8DevId,pstChnCurInputPort->u16ChnId);
            if (pPrivate != NULL)
            {
                MVar2 = 0;
                if ((pPrivate->pstInternalChnParam)->eInputBindType != (u32)pstBindSetting->u16BindMode)
                {
                    MVar2 = 0x1f;
                    DBG_ERR(1503, "sys bindtype %d not match with ldc bindtype %d\n", (u32)pstBindSetting->u16BindMode, (pPrivate->pstInternalChnParam)->eInputBindType);
                }
                CamOsMemcpy(&pPrivate->stBindInModeInfo,pstChnPeerOutputPort,0xc);
                DBG_INFO(1508, "%d %d %d ", pPrivate->stBindInModeInfo.eModId, (u32)pPrivate->stBindInModeInfo.u8DevId, (u32)pPrivate->stBindInModeInfo.u16ChnId);
                MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,1);
                return MVar2;
            }
            MI_LDC_COMMON_ChannelLockOperate(NULL,pstChnCurInputPort->u8DevId,pstChnCurInputPort->u16ChnId,1);
            DBG_ERR(1491, "Cannot find devid:%d chn:%d ChnInfo\n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId);
        }
        MVar2 = 0x12;
    }
    else
    {
        MVar2 = MI_ERR_LDC_INVALID_CHNID;
        DBG_ERR(1476, "Chn %d, overrange >= %d\n", (u32)pstChnCurInputPort->u16ChnId, 0x10);
    }
    return MVar2;
}

static MI_S32 _MI_LDC_PASS_LdcOnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    MI_S32 MVar2;

    if (pstChnCurInputPort->u16ChnId < 0x11)
    {
        if ((pstChnCurInputPort->eModId == E_MI_MODULE_ID_LDC) && (MVar2 = MI_LDC_COMMON_ChannelLockOperate (NULL,pstChnCurInputPort->u8DevId,pstChnCurInputPort->u16ChnId,0 ), MVar2 == 0))
        {
            pPrivate = MI_LDC_COMMON_GetLdcChnInfo(pstChnCurInputPort->u8DevId,pstChnCurInputPort->u16ChnId);
            if (pPrivate != NULL)
            {
                CamOsMemset(&pPrivate->stBindInModeInfo,0,0xc);
                MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,1);
                return 0;
            }
            MI_LDC_COMMON_ChannelLockOperate(NULL,pstChnCurInputPort->u8DevId,pstChnCurInputPort->u16ChnId,1);
            DBG_ERR(1545, "Cannot find devid:%d chn:%d ChnInfo\n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId);
        }
        MVar2 = 0x12;
    }
    else
    {
        MVar2 = MI_ERR_LDC_INVALID_CHNID;
        DBG_ERR(1530, "Chn %d, overrange >= %d\n", (u32)pstChnCurInputPort->u16ChnId, 0x10);
    }
    return MVar2;
}

static MI_S32 _MI_LDC_PASS_LdcOnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    MI_S32 MVar2;

    if (pstChnCurOutputPort->u16ChnId < 0x11)
    {
        if (((pstChnCurOutputPort->eModId == E_MI_MODULE_ID_LDC) && (pstChnCurOutputPort->u8PortId == 0)) && (MVar2 = MI_LDC_COMMON_ChannelLockOperate (NULL,pstChnCurOutputPort->u8DevId,pstChnCurOutputPort->u16ChnId, 2), MVar2 == 0))
        {
            pPrivate = MI_LDC_COMMON_GetLdcChnInfo(pstChnCurOutputPort->u8DevId,pstChnCurOutputPort->u16ChnId);
            if (pPrivate != NULL)
            {
                MVar2 = 0;
                if (((pPrivate->pstInternalChnParam)->eInputBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC) && (pstBindSetting->u16BindMode != 8))
                {
                    MVar2 = 0x1f;
                    DBG_ERR(1601, "sys bindtype %d not match with ldc bindtype %d\n", (u32)pstBindSetting->u16BindMode, (pPrivate->pstInternalChnParam)->eInputBindType);
                }
                if ((pstBindSetting->u16BindMode == 8) && ((pPrivate->pstInternalChnParam)->eInputBindType != E_MI_SYS_BIND_TYPE_HW_AUTOSYNC))
                {
                    MVar2 = 0x1f;
                    DBG_ERR(1609, "sys bindtype %d not match with ldc bindtype %d\n", (u32)pstBindSetting->u16BindMode, (pPrivate->pstInternalChnParam)->eInputBindType);
                }
                MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
                return MVar2;
            }
            MI_LDC_COMMON_ChannelLockOperate(NULL,pstChnCurOutputPort->u8DevId,pstChnCurOutputPort->u16ChnId,3);
            DBG_ERR(1590, "Cannot find devid:%d chn:%d ChnInfo\n", (u32)pstChnCurOutputPort->u8DevId, (u32)pstChnCurOutputPort->u16ChnId);
        }
        MVar2 = 0x12;
    }
    else
    {
        MVar2 = MI_ERR_LDC_INVALID_CHNID;
        DBG_ERR(1573, "Chn %d, overrange >= %d\n", (u32)pstChnCurOutputPort->u16ChnId, 0x10);
    }
    return MVar2;
}

static MI_S32 _MI_LDC_PASS_LdcOnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_S32 MVar1;

    if (pstChnCurOutputPort->u16ChnId < 0x11)
    {
        if (pstChnCurOutputPort->eModId == E_MI_MODULE_ID_LDC)
        {
            if (pstChnCurOutputPort->u8PortId == 0)
            {
                MVar1 = 0;
            }
            else
                MVar1 = 0x12;
        }
        else
            MVar1 = 0x12;
    }
    else
    {
        DBG_ERR(1631, "Chn %d, overrange >= %d\n", (u32)pstChnCurOutputPort->u16ChnId, 0x10);
        MVar1 = MI_ERR_LDC_INVALID_CHNID;
    }
    return MVar1;
}

static mi_sys_PassSkipMode_e _MI_LDC_PASS_LdcCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData)
{
    mi_sys_PassSkipMode_e mVar1;

    mVar1 = E_MI_SYS_PASS_SKIP_NONE;
    if (g_stModParam.bByPassMode[1] != 0)
        mVar1 = E_MI_SYS_PASS_SKIP_PERSISTENT;
    return mVar1;
}

static mi_sys_TaskPrepareRes_e _MI_LDC_PASS_DisOnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_BOOL MVar1;
    char *pcVar3;
    MI_S32 MVar4;
    MI_LDC_IMPL_ChnInfo_t *pChnInfo;
    int v4;
    MI_U8 devId;
    MI_SYS_BufDataType_e MVar5;
    u32 uVar6;
    MI_SYS_BufInfo_t *pMVar7;
    u8 bVar9;
    mi_sys_TaskPrepareRes_e mVar10;
    u32 v2;
    MI_LDC_DISMode_e v2_00;
    u32 v2_01;
    MI_SYS_BufInfo_t **ppMVar11;
    MI_SYS_BufInfo_t **local_30;

    v2_01 = (u32)pUsrData & 0xff;
    DBG_TRACE(1676, "dev:%d chn:%d", v2_01, (u32)pstInputTask->u16ChnId);
    if (pstBufConfig == NULL)
        MI_SYS_Proc_BugOn(0x68e);
    if (pstInputTask == NULL)
        MI_SYS_Proc_BugOn(0x68f);
    devId = (MI_U8)(MI_U32)pUsrData;
    MVar4 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstInputTask->u16ChnId,2);
    if (MVar4 == 0)
    {
        pChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId,pstInputTask->u16ChnId);
        if (pChnInfo != NULL)
        {
            MI_LDC_PASS_DealWithOuputPortSideBandMsg(pChnInfo,0);
            if (pChnInfo->pstInternalChnParam[1].eInputBindType - E_MI_SYS_BIND_TYPE_FRAME_BASE < 2)
            {
                uVar6 = 3;
            }
            else
                uVar6 = 1;
            if (pstInputTask->u16MaxValidInputPortNum < uVar6)
            {
                pChnInfo->u8OnPreProcessRetry = pChnInfo->u8OnPreProcessRetry + 1 ;
                mVar10 = E_MI_SYS_TASK_PREPARE_BUSY;
                DBG_INFO(1713, "dev:%d chn:%d maxinputnum %d, waitting %d, retry %d", v2_01, (u32)pstInputTask->u16ChnId, (u32)pstInputTask->u16MaxValidInputPortNum, pstInputTask->u16MaxValidInputPortNum + 1, (u32)pChnInfo->u8OnPreProcessRetry);
            }
            else
            {
                MVar1 = pChnInfo->bCreated;
                pChnInfo->u8OnPreProcessRetry = 0;
                if ((MVar1 == 0) || (pChnInfo->eStatus != E_MI_LDC_CHANNEL_STATUS_START))
                {
                    pcVar3 = MI_SYS_Proc_FuncName();
                    pMVar7 = pstInputTask->pastInputPortBufInfo[0];
                    if (pMVar7 == NULL)
                    {
                        MVar5 = ~E_MI_SYS_BUFDATA_RAW;
                        MI_SYS_Proc_Print(4,4,"","\x1b[0;37m", "maxinputnum %d, inputbufinfo 0x%px buftype:%d chnstatus:%d drop:%d", IS_PRINT_MATCH_ldc, __FILE__ ,pcVar3,0x6be,(u32)pstInputTask->u16MaxValidInputPortNum,pMVar7,MVar5, pChnInfo->eStatus,(u32)pChnInfo->bNeedDropTask);
                    }
                    else
                    {
                        MVar5 = pMVar7->eBufType;
                        MI_SYS_Proc_Print(4, 4, "", "\x1b[0;37m", "maxinputnum %d, inputbufinfo 0x%px buftype:%d chnstatus:%d drop:%d", IS_PRINT_MATCH_ldc, __FILE__, pcVar3, 0x6be, (u32)pstInputTask->u16MaxValidInputPortNum, pMVar7, pMVar7->eBufType, pChnInfo->eStatus, (u32)pChnInfo->bNeedDropTask);
                    }
                    pChnInfo->bNeedDropTask = 0;
                }
                else
                {
                    ppMVar11 = pstInputTask->pastInputPortBufInfo;
                    mVar10 = E_MI_SYS_TASK_PREPARE_SUCCESS;
                    v2 = 0;
                    local_30 = ppMVar11;
                    do
                    {
                        if ((*local_30 == NULL) || ((*local_30)->eBufType != E_MI_SYS_BUFDATA_FRAME))
                        {
                            pcVar3 = MI_SYS_Proc_FuncName();
                            pMVar7 = *local_30;
                            if (pMVar7 == NULL)
                            {
                                MVar5 = ~E_MI_SYS_BUFDATA_RAW;
                                mVar10 = E_MI_SYS_TASK_PREPARE_DROP;
                                MI_SYS_Proc_Print(4,4,"","\x1b[0;37m","port %d, inputbufinfo 0x%px buftype:%d", IS_PRINT_MATCH_ldc, __FILE__ ,pcVar3,0x6cc,v2,pMVar7,MVar5);
                            }
                            else
                            {
                                MVar5 = pMVar7->eBufType;
                                mVar10 = E_MI_SYS_TASK_PREPARE_DROP;
                                MI_SYS_Proc_Print(4, 4, "", "\x1b[0;37m", "port %d, inputbufinfo 0x%px buftype:%d", IS_PRINT_MATCH_ldc, __FILE__, pcVar3, 0x6cc, v2, pMVar7, pMVar7->eBufType);
                            }
                            pChnInfo->bNeedDropTask = 0;
                        }
                        v2 = v2 + 1;
                        local_30 = local_30 + 1;
                    } while ((v2 & 0xff) < uVar6);
                    if (mVar10 == E_MI_SYS_TASK_PREPARE_DROP)
                        goto LAB_6000c37a;
                    bVar9 = 1;
                    do
                    {
                        if (uVar6 <= bVar9)
                        {
                            if (((pstDrvCMDQ == NULL) || (1 < pChnInfo->pstInternalChnParam[1].eInputBindType - E_MI_SYS_BIND_TYPE_FRAME_BASE)) && ((pChnInfo->stDisInfo.pstDisDevRes)->bHwWorking == 1))
                            {
                                v2_00 = (pChnInfo->stDisInfo.pstDisDevRes)->eDisMode;
                                v4 = CamOsAtomicRead(&pChnInfo->stDisAtomHw);
                                DBG_KMSG(1770, "dis[%u] dev is using,  chn[%u] riu mode atom %d waiting for previous task done(wr:%u, rd:%u, submit:%u)", v2_00, (u32)pChnInfo->u16ChnId, v4, (u32)(u8)pChnInfo->pstDisPool->s8WrSeqNum, (u32)(u8)pChnInfo->pstDisPool->s8RdSeqNum, (u32)(u8)pChnInfo->pstDisPool->s8SubmitNum);
                                mVar10 = E_MI_SYS_TASK_PREPARE_BUSY;
                            }
                            else
                            {
                                MI_LDC_COMMON_TraceTime(pChnInfo->stDebug.stPrepareDoneTime,0);
                                pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
                                mVar10 = E_MI_SYS_TASK_PREPARE_SUCCESS;
                                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = pChnInfo->stOutPortInfo[0].stPortMode.ePixelFmt;
                                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
                                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width = pChnInfo->stOutPortInfo[0].stPortMode.u16Width;
                                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height = pChnInfo->stOutPortInfo[0].stPortMode.u16Height;
                                (pChnInfo->stDisInfo.pstDisDevRes)->bHwWorking = 1;
                                pstBufConfig->bSupportInplaceProcess[0] = 1;
                                pstBufConfig->bNeedAllocOutputBuf[0] = 1;
                            }
                            goto LAB_6000c37a;
                        }
                        pMVar7 = *ppMVar11;
                        bVar9 = bVar9 + 1;
                        ppMVar11 = ppMVar11 + 1;
                    } while (*(int *)((int)&pMVar7->u64Pts + 4) == *(int *)((int)&(*ppMVar11)->u64Pts + 4) && (int)pMVar7->u64Pts == (int)(*ppMVar11)->u64Pts);
                    DBG_WRN(1760, "pts not match, drop\n");
                }
                mVar10 = E_MI_SYS_TASK_PREPARE_DROP;
            }
        LAB_6000c37a:
            MI_LDC_COMMON_ChannelLockOperate(pChnInfo,0,0,3);
            DBG_TRACE(1802, "dev:%d chn:%d", v2_01, (u32)pstInputTask->u16ChnId);
            return mVar10;
        }
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstInputTask->u16ChnId,3);
        DBG_ERR(1687, "Cannot find devid:%d chn:%d ChnInfo\n", v2_01, (u32)pstInputTask->u16ChnId);
    }
    return E_MI_SYS_TASK_PREPARE_DROP;
}

static mi_sys_TaskStatus_e _MI_LDC_PASS_DisEnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    u8 bVar1;
    char *pcVar2;
    MI_S32 MVar3;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_IMPL_DevInfo_t *pstDevInfo;
    int iVar4;
    MI_U8 devId;
    MI_SYS_BufDataType_e v4;
    MI_LDC_IMPL_DisDevRes_t *pMVar5;
    MI_SYS_BufInfo_t *v3;
    mi_ldc_DisEventPool_t *pmVar6;
    u32 v2;
    u32 v2_00;
    u32 uVar7;

    v2 = (u32)pUsrData & 0xff;
    DBG_TRACE(1824, "dev:%d chn:%d", v2, (u32)pstInputTask->u16ChnId);
    if (pstInputTask == NULL)
        MI_SYS_Proc_BugOn(0x722);
    devId = (MI_U8)(MI_U32)pUsrData;
    MVar3 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstInputTask->u16ChnId,2);
    if (MVar3 != 0)
        return E_MI_SYS_TASK_DROP;
    pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(devId,pstInputTask->u16ChnId);
    if (pstChnInfo == NULL)
    {
        MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstInputTask->u16ChnId,3);
        DBG_ERR(1834, "Cannot find devid:%d chn:%d ChnInfo\n", v2, (u32)pstInputTask->u16ChnId);
        goto LAB_6000b674;
    }
    pstDevInfo = MI_LDC_COMMON_GetLdcDevInfo(0,pstChnInfo);
    pMVar5 = pstChnInfo->stDisInfo.pstDisDevRes;
    if (pstChnInfo->pstInternalChnParam[1].eInputBindType - E_MI_SYS_BIND_TYPE_FRAME_BASE < 2)
    {
        uVar7 = 3;
    }
    else
        uVar7 = 1;
    if (((pstInputTask->u16MaxValidInputPortNum == uVar7) && (pstOutputTask != NULL)) && (pstChnInfo->bCreated != 0))
    {
        if (pstChnInfo->eStatus == E_MI_LDC_CHANNEL_STATUS_START)
        {
            iVar4 = 0;
            v2_00 = 0;
            do
            {
                if (pstInputTask->pastInputPortBufInfo[v2_00] == NULL)
                {
                    pcVar2 = MI_SYS_Proc_FuncName();
                    v3 = pstInputTask->pastInputPortBufInfo[v2_00];
                    if (v3 == NULL)
                    {
                        v4 = ~E_MI_SYS_BUFDATA_RAW;
                        MI_SYS_Proc_Print(4,4,"","\x1b[0;37m","port %d, inputbufferinfo 0x%px, buftype %d", IS_PRINT_MATCH_ldc, __FILE__ ,pcVar2,0x745,v2_00,v3,v4);
                    }
                    else
                    {
                        v4 = v3->eBufType;
                        MI_SYS_Proc_Print(4, 4, "", "\x1b[0;37m", "port %d, inputbufferinfo 0x%px, buftype %d", IS_PRINT_MATCH_ldc, __FILE__, pcVar2, 0x745, v2_00, v3, v3->eBufType);
                    }
                    iVar4 = 3;
                }
                v2_00 = (v2_00 + 1) & 0xff;
            } while (v2_00 < uVar7);
            pmVar6 = pstChnInfo->pstDisPool;
            uVar7 = (u8)pmVar6->s8SubmitNum & 0x7f;
            if ((pmVar6->s8SubmitNum & 0x7fU) < (pmVar6->s8RdSeqNum & 0x7fU))
                uVar7 = uVar7 + 0x80;
            if ((int)(uVar7 - ((u8)pmVar6->s8RdSeqNum & 0x7f)) < 8)
            {
                uVar7 = (u8)pmVar6->s8WrSeqNum & 0x7f;
                if ((pmVar6->s8WrSeqNum & 0x7fU) < (pmVar6->s8RdSeqNum & 0x7fU))
                    uVar7 = uVar7 + 0x80;
                if ((int)(uVar7 - ((u8)pmVar6->s8RdSeqNum & 0x7f)) < 8)
                {
                    if (iVar4 != 3)
                    {
                        MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stPrepareDoneTime,1);
                        MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stFrameDoneTime,0);
                        _MI_LDC_PASS_DealWithIputPortSideBandMsg(pstInputTask,pstOutputTask);
                        if (0 < pstChnInfo->stDebug.s32DumpInStrmCnt[0])
                        {
                            MI_LDC_DEBUG_PassWriteInTaskFile(pstChnInfo,pstInputTask);
                            pstChnInfo->stDebug.s32DumpInStrmCnt[0] = pstChnInfo->stDebug.s32DumpInStrmCnt[0] + -1;
                        }
                        pmVar6 = pstChnInfo->pstDisPool;
                        bVar1 = pmVar6->s8SubmitNum;
                        pMVar5->pstDisCmdQInf = pstDrvCMDQ;
                        MVar3 = MI_LDC_DIS_Process(pstDevInfo,pstInputTask,pstOutputTask, pmVar6->stEventData + (bVar1 & 7));
                        if (MVar3 == 0)
                        {
                            if (pstChnInfo->pstInternalChnParam[1].eInputBindType - E_MI_SYS_BIND_TYPE_FRAME_BASE < 2)
                            {
                                CamOsMemcpy(pstChnInfo->astInputPortBufInfo + 1, pstInputTask->pastInputPortBufInfo[1],0x270);
                                CamOsMemcpy(pstChnInfo->astInputPortBufInfo + 2, pstInputTask->pastInputPortBufInfo[2],0x270);
                                DBG_INFO(1914, "set pre-frame 0x%llx 0x%llx", pstChnInfo->astInputPortBufInfo[1].stFrameData .phyAddr[0], pstChnInfo->astInputPortBufInfo[2].stFrameData .phyAddr[0]);
                            }
                            CamOsAtomicIncReturn(&pstChnInfo->stDisAtomHw);
                            CamOsAtomicIncReturn(&pstChnInfo->stDisAtomAlgo);
                            pmVar6 = pstChnInfo->pstDisPool;
                            pmVar6->s8SubmitNum = pmVar6->s8SubmitNum + 1;
                            pstInputTask->pInputTaskDrvPrivData = (void *)(u32)bVar1;
                            pstOutputTask->pOutputTaskDrvPrivData = (void *)(u32)bVar1;
                            MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
                            DBG_TRACE(1925, "dev:%d chn:%d", v2, (u32)pstInputTask->u16ChnId);
                            _MI_LDC_PASS_CheckInsertCmdqTimeOutEvent(pstChnInfo,0,pstDrvCMDQ);
                            return E_MI_SYS_TASK_RUNING;
                        }
                        DBG_WRN(1902, "dev:%d chn:%d, drop task\n", v2, (u32)pstInputTask->u16ChnId);
                    }
                    goto LAB_6000b724;
                }
            }
            pmVar6 = pstChnInfo->pstDisPool;
            DBG_KMSG(1873, "dev:%d chn:%d update to max tasknum, drop task, wr:%d rd:%d submit:%d", v2, (u32)pstInputTask->u16ChnId, (u32)(u8)pmVar6->s8WrSeqNum, (u32)(u8)pmVar6->s8RdSeqNum, (u32)(u8)pmVar6->s8SubmitNum);
        }
        else
            DBG_WRN(1852, "dev:%d chn:%d not start, chnstatus:%d\n", v2, (u32)pstInputTask->u16ChnId, pstChnInfo->eStatus);
    }
    else
        DBG_ERR(1844, "dev:%d chn:%d maxinputnum %d pstOutputTask:%llx\n", v2, (u32)pstInputTask->u16ChnId, (u32)pstInputTask->u16MaxValidInputPortNum, pstOutputTask);
LAB_6000b724:
    if (pMVar5 != NULL)
        pMVar5->bHwWorking = 0;
LAB_6000b674:
    MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stPrepareDoneTime,1);
    MI_LDC_COMMON_TraceTime(pstChnInfo->stDebug.stFrameDoneTime,1);
    MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
    DBG_TRACE(1939, "dev:%d chn:%d", v2, (u32)pstInputTask->u16ChnId);
    return E_MI_SYS_TASK_DROP;
}

static MI_S32 _MI_LDC_PASS_DisBarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    DBG_TRACE(1950, "");
    return 0;
}

static mi_sys_TaskStatus_e _MI_LDC_PASS_DisCheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_U16 u16DoneFence;
    MI_S32 MVar2;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_IMPL_TaskStatus_e MVar4;
    int iVar5;
    mi_ldc_DisEventPool_t *pmVar6;
    MI_LDC_IMPL_DisDevRes_t *pstDisDevRes;
    u32 v2;
    mi_sys_TaskStatus_e v8;
    CamOsAtomic_t *p0;
    u16 uVar7;

    v2 = (u32)pUsrData & 0xff;
    if (pstInputTask == NULL)
        MI_SYS_Proc_BugOn(0x7b7);
    DBG_TRACE(1977, "dev:%d chn:%d", v2, (u32)pstInputTask->u16ChnId);
    MVar2 = MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)(MI_U32)pUsrData,pstInputTask->u16ChnId,2);
    if (MVar2 != 0)
        return E_MI_SYS_TASK_DROP;
    pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo((MI_U8)(MI_U32)pUsrData,pstInputTask->u16ChnId);
    if (pstChnInfo == NULL)
    {
        MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)(MI_U32)pUsrData,pstInputTask->u16ChnId,3);
        if (g_stLdcModRes.eDisChnStatus[pstInputTask->u16ChnId] == E_MI_LDC_CHANNEL_STATUS_DESTROYED)
        {
            uVar7 = pstInputTask->u16ChnId;
            iVar5 = 4;
            DBG_KMSG(1990, "Cannot find devid:%d chn:%d ChnInfo", v2, (u32)pstInputTask->u16ChnId);
        }
        else
        {
            uVar7 = pstInputTask->u16ChnId;
            iVar5 = 1;
            DBG_ERR(1986, "Cannot find devid:%d chn:%d ChnInfo\n", v2, (u32)pstInputTask->u16ChnId);
        }
        return E_MI_SYS_TASK_DROP;
    }
    if (pstDrvCMDQ == NULL)
    {
        u16DoneFence = 0;
        uVar7 = 0;
    }
    else
    {
        uVar7 = pstInputTask->u16TaskFence;
        u16DoneFence = _MI_LDC_PASS_ReadFence(pstDrvCMDQ);
        DBG_INFO(1999, "Fence Info check[%d], done[%d]\n", (u32)uVar7, (u32)u16DoneFence);
    }
    pstDisDevRes = pstChnInfo->stDisInfo.pstDisDevRes;
    MVar4 = MI_LDC_DIS_CheckHwDone(pstDisDevRes,pstChnInfo,pstDrvCMDQ,uVar7,u16DoneFence);
    if (MVar4 == E_MI_LDC_TASK_DONE)
    {
        pmVar6 = pstChnInfo->pstDisPool;
        v8 = E_MI_SYS_TASK_DONE;
        pmVar6->s8WrSeqNum = pmVar6->s8WrSeqNum + 1;
        CamOsConditionWakeUpAll(&pstChnInfo->stWaitDisCallBack);
    }
    else
    {
        if (MVar4 == E_MI_LDC_TASK_BUSY)
        {
            v8 = E_MI_SYS_TASK_RUNING;
            goto LAB_6000b4ee;
        }
        pmVar6 = pstChnInfo->pstDisPool;
        v8 = E_MI_SYS_TASK_DROP;
        if (pmVar6->s8WrSeqNum != pmVar6->s8SubmitNum)
            pmVar6->s8SubmitNum = pmVar6->s8SubmitNum + -1;
        CamOsMemset(pstChnInfo->astInputPortBufInfo + 1,0,0x270);
        CamOsMemset(pstChnInfo->astInputPortBufInfo + 2,0,0x270);
        DBG_WRN(2023, "dev:%d channel:%d will drop task\n\n", v2, (u32)pstInputTask->u16ChnId);
    }
    p0 = &pstChnInfo->stDisAtomHw;
    iVar5 = CamOsAtomicRead(p0);
    if (iVar5 == 0)
        MI_SYS_Proc_BugOn(0x7ec);
    pstDisDevRes->bHwWorking = 0;
    CamOsAtomicDecReturn(p0);
LAB_6000b4ee:
    MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
    pmVar6 = pstChnInfo->pstDisPool;
    DBG_TRACE(2034, "dev:%d chn:%d pool:%px wait rdseq:%d wrseq:%d submit:%d statuts:%d", v2, (u32)pstInputTask->u16ChnId, pmVar6, (u32)(u8)pmVar6->s8RdSeqNum, (u32)(u8)pmVar6->s8WrSeqNum, (u32)(u8)pmVar6->s8SubmitNum, v8);
    return v8;
}

static mi_sys_TaskStatus_e _MI_LDC_PASS_DisDequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    DBG_TRACE(2046, "");
    if (pstInputTask == NULL)
        MI_SYS_Proc_BugOn(0x802);
    DBG_TRACE(2052, "");
    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_LDC_PASS_DisCheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    MI_U16 u16DoneFence;
    char *pcVar5;
    MI_S32 MVar6;
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_LDC_IMPL_TaskStatus_e MVar8;
    MI_SYS_BufInfo_t *p0;
    mi_ldc_DisEventPool_t *pmVar9;
    u32 v2;
    mi_sys_TaskStatus_e v8;
    MI_LDC_IMPL_DisDevRes_t *pstDisDevRes;
    MI_SYS_BufInfo_t *p0_01;
    MI_U16 u16CheckFence;

    v2 = (u32)pUsrData & 0xff;
    if (pstOutputTask == NULL)
        MI_SYS_Proc_BugOn(0x818);
    DBG_TRACE(2074, "dev:%d chn:%d", v2, (u32)pstOutputTask->u16ChnId);
    MVar6 = MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)(MI_U32)pUsrData,pstOutputTask->u16ChnId,2);
    if (MVar6 != 0)
        return E_MI_SYS_TASK_DROP;
    pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo((MI_U8)(MI_U32)pUsrData,pstOutputTask->u16ChnId);
    if (pstChnInfo == NULL)
    {
        MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)(MI_U32)pUsrData,pstOutputTask->u16ChnId,3);
        if (g_stLdcModRes.eDisChnStatus[pstOutputTask->u16ChnId] == E_MI_LDC_CHANNEL_STATUS_DESTROYED)
        {
            pcVar5 = "\x1b[0;37m";
            DBG_KMSG(2087, "Cannot find devid:%d chn:%d ChnInfo", v2, (u32)pstOutputTask->u16ChnId);
        }
        else
        {
            pcVar5 = "\x1b[1;31m";
            DBG_ERR(2083, "Cannot find devid:%d chn:%d ChnInfo\n", v2, (u32)pstOutputTask->u16ChnId);
        }
        return E_MI_SYS_TASK_DROP;
    }
    if (pstDrvCMDQ == NULL)
    {
        u16DoneFence = 0;
        u16CheckFence = 0;
    }
    else
    {
        u16CheckFence = pstOutputTask->u16TaskFence;
        u16DoneFence = _MI_LDC_PASS_ReadFence(pstDrvCMDQ);
    }
    pstDisDevRes = pstChnInfo->stDisInfo.pstDisDevRes;
    MVar8 = MI_LDC_DIS_CheckAlgoDone(pstDisDevRes,pstChnInfo,pstDrvCMDQ,u16CheckFence,u16DoneFence, *(MI_S8 *)&pstOutputTask->pOutputTaskDrvPrivData);
    if (MVar8 == E_MI_LDC_TASK_DONE)
    {
        v8 = E_MI_SYS_TASK_DONE;
        pstDisDevRes->u32FrameDoneCnt = pstDisDevRes->u32FrameDoneCnt + 1;
    }
    else
    {
        if (MVar8 == E_MI_LDC_TASK_BUSY)
        {
            v8 = E_MI_SYS_TASK_RUNING;
            goto LAB_6000b23a;
        }
        p0 = pstChnInfo->astInputPortBufInfo + 1;
        p0_01 = pstChnInfo->astInputPortBufInfo + 2;
        if (MVar8 == E_MI_LDC_TASK_DROP)
        {
            CamOsMemset(p0,0,0x270);
            CamOsMemset(p0_01,0,0x270);
            pmVar9 = pstChnInfo->pstDisPool;
            pcVar5 = "dev:%d channel:%d will drop task status:%d(algo process fail,wr:%d rd:%d submit:%d)\n\n";
            v8 = E_MI_SYS_TASK_DROP;
            DBG_WRN(2117, "dev:%d channel:%d will drop task status:%d(algo process fail,wr:%d rd:%d submit:%d)\n\n", v2, (u32)pstOutputTask->u16ChnId, MVar8, (u32)pstChnInfo->pstDisPool->s8WrSeqNum, (u32)pstChnInfo->pstDisPool->s8RdSeqNum, (u32)pstChnInfo->pstDisPool->s8SubmitNum);
        }
        else
        {
            pmVar9 = pstChnInfo->pstDisPool;
            if (pmVar9->s8RdSeqNum != pmVar9->s8WrSeqNum)
            {
                pmVar9->s8WrSeqNum = pmVar9->s8WrSeqNum + -1;
                pmVar9 = pstChnInfo->pstDisPool;
                pmVar9->s8RdSeqNum = pmVar9->s8WrSeqNum;
                pmVar9 = pstChnInfo->pstDisPool;
                pmVar9->s8SubmitNum = pmVar9->s8RdSeqNum;
                CamOsMemset(p0,0,0x270);
                CamOsMemset(p0_01,0,0x270);
                pmVar9 = pstChnInfo->pstDisPool;
                pcVar5 = "dev:%d channel:%d will drop task status:%d(cmdq timeout, wr:%d rd:%d submit:%d)\n\n" ;
                v8 = E_MI_SYS_TASK_DROP;
                DBG_WRN(2134, pcVar5, v2, (u32)pstOutputTask->u16ChnId, MVar8, (u32)pstChnInfo->pstDisPool->s8WrSeqNum, (u32)pstChnInfo->pstDisPool->s8RdSeqNum, (u32)pstChnInfo->pstDisPool->s8SubmitNum);
            }
            else
            {
                pmVar9 = pstChnInfo->pstDisPool;
                pmVar9->s8RdSeqNum = pmVar9->s8WrSeqNum;
                pmVar9 = pstChnInfo->pstDisPool;
                pmVar9->s8SubmitNum = pmVar9->s8RdSeqNum;
                CamOsMemset(p0,0,0x270);
                CamOsMemset(p0_01,0,0x270);
                pmVar9 = pstChnInfo->pstDisPool;
                pcVar5 = "dev:%d channel:%d will drop task status:%d(cmdq timeout, wr:%d rd:%d submit:%d)\n\n" ;
                v8 = E_MI_SYS_TASK_DROP;
                DBG_WRN(2134, pcVar5, v2, (u32)pstOutputTask->u16ChnId, MVar8, (u32)pstChnInfo->pstDisPool->s8WrSeqNum, (u32)pstChnInfo->pstDisPool->s8RdSeqNum, (u32)pstChnInfo->pstDisPool->s8SubmitNum);
            }
        }
    }
    if (0 < pstChnInfo->stDebug.s32DumpOutStrmCnt[0])
    {
        MI_LDC_DEBUG_PassWriteOutTaskFile(pstChnInfo,pstOutputTask);
        pstChnInfo->stDebug.s32DumpOutStrmCnt[0] = pstChnInfo->stDebug.s32DumpOutStrmCnt[0] + -1;
    }
LAB_6000b23a:
    MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,3);
    pmVar9 = pstChnInfo->pstDisPool;
    DBG_TRACE(2150, "dev:%d chn:%d pool:%px wait rdseq:%d wrseq:%d, submit:%d, status:%d\n", v2, (u32)pstChnInfo->u16ChnId, pmVar9, (u32)(u8)pmVar9->s8RdSeqNum, (u32)(u8)pmVar9->s8WrSeqNum, (u32)(u8)pmVar9->s8SubmitNum, v8);
    return v8;
}

static mi_sys_TaskStatus_e _MI_LDC_PASS_DisDequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 MVar3;
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    MI_U8 devId;
    int iVar5;
    CamOsAtomic_t *p0;

    DBG_TRACE(2165, "");
    if (pstOutputTask == NULL)
        MI_SYS_Proc_BugOn(0x878);
    devId = (MI_U8)(MI_U32)pUsrData;
    MVar3 = MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstOutputTask->u16ChnId,2);
    if (MVar3 == 0)
    {
        pPrivate = MI_LDC_COMMON_GetLdcChnInfo(devId,pstOutputTask->u16ChnId);
        if (pPrivate == NULL)
        {
            MI_LDC_COMMON_ChannelLockOperate(NULL,devId,pstOutputTask->u16ChnId,3);
            if (g_stLdcModRes.eDisChnStatus[pstOutputTask->u16ChnId] == E_MI_LDC_CHANNEL_STATUS_DESTROYED)
            {
                iVar5 = 4;
                DBG_KMSG(2181, "Cannot find devid:%d chn:%d ChnInfo", (u32)pUsrData & 0xff, (u32)pstOutputTask->u16ChnId);
            }
            else
            {
                iVar5 = 2;
                DBG_WRN(2177, "Cannot find devid:%d chn:%d ChnInfo\n", (u32)pUsrData & 0xff, (u32)pstOutputTask->u16ChnId);
            }
        }
        else
        {
            p0 = &pPrivate->stDisAtomAlgo;
            iVar5 = CamOsAtomicRead(p0);
            if (iVar5 != 0)
            {
                CamOsAtomicDecReturn(p0);
                MI_LDC_COMMON_TraceTime(pPrivate->stDebug.stFrameDoneTime,1);
                MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
                return E_MI_SYS_TASK_DONE;
            }
            DBG_WRN(2188, "chn[%u] stDisAtomAlgo == 0, there is no task enque corresponding to the current channel,the previously tasks in the channel will be directly dropped\n\n", (u32)pPrivate->u16ChnId);
            MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
        }
    }
    return E_MI_SYS_TASK_DROP;
}

static MI_S32 _MI_LDC_PASS_DisOnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 MVar1;
    MI_LDC_IMPL_ChnInfo_t *pPrivate;

    MVar1 = MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)(MI_U32)pUsrData,pstChnCurInputPort->u16ChnId,0);
    if (MVar1 == 0)
    {
        pPrivate = MI_LDC_COMMON_GetLdcChnInfo(pstChnCurInputPort->u8DevId,pstChnCurInputPort->u16ChnId) ;
        if (pPrivate != NULL)
        {
            CamOsMemcpy(&pPrivate->stBindInModeInfo,pstChnPeerOutputPort,0xc);
            DBG_INFO(2228, "%d %d %d ", pPrivate->stBindInModeInfo.eModId, (u32)pPrivate->stBindInModeInfo.u8DevId, (u32)pPrivate->stBindInModeInfo.u16ChnId);
            MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,1);
            return 0;
        }
        DBG_ERR(2222, "ldc dev%d chn %d, pass %d port %d not created \n\n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId, (u32)pstChnCurInputPort->u8PassId);
        MI_LDC_COMMON_ChannelLockOperate(NULL,0,0,1);
    }
    return 0x12;
}

static MI_S32 _MI_LDC_PASS_DisOnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 MVar1;

    if (pstChnCurOutputPort->u16ChnId < 0x11)
    {
        if (pstChnCurOutputPort->eModId == E_MI_MODULE_ID_LDC)
        {
            if (pstChnCurOutputPort->u8PortId == 0)
            {
                MVar1 = 0;
            }
            else
                MVar1 = 0x12;
        }
        else
            MVar1 = 0x12;
    }
    else
    {
        DBG_ERR(2249, "Chn %d, overrange >= %d\n", (u32)pstChnCurOutputPort->u16ChnId, 0x10);
        MVar1 = MI_ERR_LDC_INVALID_CHNID;
    }
    return MVar1;
}

static MI_S32 _MI_LDC_PASS_DisOnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_S32 MVar1;
    MI_LDC_IMPL_ChnInfo_t *pPrivate;

    MVar1 = MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)(MI_U32)pUsrData,pstChnCurInputPort->u16ChnId,0);
    if (MVar1 == 0)
    {
        pPrivate = MI_LDC_COMMON_GetLdcChnInfo(pstChnCurInputPort->u8DevId,pstChnCurInputPort->u16ChnId) ;
        if (pPrivate != NULL)
        {
            CamOsMemset(&pPrivate->stBindInModeInfo,0,0xc);
            MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,1);
            return 0;
        }
        DBG_ERR(2285, "ldc dev%d chn %d, pass %d port %d not created \n\n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId, (u32)pstChnCurInputPort->u8PassId);
        MI_LDC_COMMON_ChannelLockOperate(NULL,0,0,1);
    }
    return 0x12;
}

static MI_S32 _MI_LDC_PASS_DisOnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_S32 MVar1;

    if (pstChnCurOutputPort->u16ChnId < 0x11)
    {
        if (pstChnCurOutputPort->eModId == E_MI_MODULE_ID_LDC)
        {
            if (pstChnCurOutputPort->u8PortId == 0)
            {
                MVar1 = 0;
            }
            else
                MVar1 = 0x12;
        }
        else
            MVar1 = 0x12;
    }
    else
    {
        DBG_ERR(2308, "Chn %d, overrange >= %d\n", (u32)pstChnCurOutputPort->u16ChnId, 0x10);
        MVar1 = MI_ERR_LDC_INVALID_CHNID;
    }
    return MVar1;
}

static MI_S32 _MI_LDC_PASS_DisOnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    if (pstPortBindCaps == NULL)
    {
        MI_SYS_Proc_BugOn(0x91e);
        MI_SYS_Proc_BugOn(0x91f);
    }
    pstPortBindCaps->u16ExtSupportedBindMode = 1;
    return 0;
}

static MI_S32 _MI_LDC_PASS_DisOnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    if (pstPortBindCaps == NULL)
        MI_SYS_Proc_BugOn(0x92f);
    pstPortBindCaps->u16ExtSupportedBindMode = 1;
    return 0;
}

static mi_sys_PassSkipMode_e _MI_LDC_PASS_DisCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData)
{
    MI_LDC_IMPL_ChnInfo_t *pMVar1;

    pMVar1 = MI_LDC_COMMON_GetLdcChnInfo((MI_U8)(MI_U32)pUsrData,u16ChannelId);
    if (pMVar1 == NULL)
    {
        DBG_WRN(2371, "dev %d chn %d not created\n", (u32)pUsrData & 0xff, (u32)u16ChannelId);
    }
    else if (g_stModParam.bByPassMode[0] == 0)
    {
        if ((pMVar1->pstInternalChnParam)->eWorkMode - MI_LDC_WORKMODE_DIS < 2)
            return E_MI_SYS_PASS_SKIP_NONE;
        return E_MI_SYS_PASS_SKIP_PERSISTENT;
    }
    return E_MI_SYS_PASS_SKIP_PERSISTENT;
}

static MI_BOOL _MI_LDC_PASS_DisNeedCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_U32 MVar1;

    MVar1 = MI_LDC_DIS_NeedCmdqSize();
    if (MVar1 != 0)
        *pu32CmdqSize = MVar1;
    return MVar1 == 0;
}

static MI_U32 _MI_LDC_PASS_DisOnResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, void *pUsrData)
{
    char *pcVar1;
    MI_LDC_IMPL_ChnInfo_t *pPrivate;
    int iVar2;
    MI_LDC_IMPL_DisDevRes_t *pstDisDevRes;

    iVar2 = 0;
    DBG_TRACE(2423, "");
    while ( 1 )
    {
        MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)(MI_U32)pUsrData,(MI_U16)iVar2,2);
        pPrivate = MI_LDC_COMMON_GetLdcChnInfo((MI_U8)(MI_U32)pUsrData,(MI_U16)iVar2);
        if ((pPrivate != NULL) && (pPrivate->pstInternalChnParam[1].eInputBindType != (E_MI_SYS_BIND_TYPE_SW_LOW_LATENCY|E_MI_SYS_BIND_TYPE_FRAME_BASE)))
            break;
        iVar2 = iVar2 + 1;
        MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
        if (iVar2 == 4)
        {
        LAB_6000b096:
            pstDisDevRes = NULL;
        LAB_6000b098:
            pcVar1 = MI_SYS_Proc_FuncName();
            if (pstDisDevRes == NULL)
            {
                MI_SYS_Proc_Print(2, 2, "", "\x1b[1;33m", "ill param: pstChnInfo[%px], pstDisDevRes[%px], pPrivateData[%px]\n\n", IS_PRINT_MATCH_ldc, __FILE__, pcVar1, 0x991, pPrivate, pstDisDevRes, NULL);
            }
            else
                MI_SYS_Proc_Print(2, 2, "", "\x1b[1;33m", "ill param: pstChnInfo[%px], pstDisDevRes[%px], pPrivateData[%px]\n\n", IS_PRINT_MATCH_ldc, __FILE__, pcVar1, 0x991, pPrivate, pstDisDevRes, pstDisDevRes->pPrivateData);
            return 0;
        }
    }
    pstDisDevRes = pPrivate->stDisInfo.pstDisDevRes;
    if (pstDisDevRes != NULL)
    {
        if (pstDisDevRes->pPrivateData != NULL)
        {
            MI_LDC_DIS_GetHwExpInfo(pstDisDevRes);
            MI_LDC_DIS_ResetHw(pstDisDevRes);
            MI_LDC_COMMON_ChannelLockOperate(pPrivate,0,0,3);
            return 0;
        }
        goto LAB_6000b098;
    }
    goto LAB_6000b096;
}
