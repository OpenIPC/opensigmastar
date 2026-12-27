#include "isp_macros.h"

#include "mi_isp_internal.c"
#include "mi_isp_trans.c"
#include "mi_isp_debug.c"
#include "mi_isp_check.c"
#include "mi_isp_pass.c"
#include "mi_isp_modparam.c"

static mi_sys_ChipIdx_e _mi_sys_GetPlatFormIdx(void)
{
    mi_sys_ChipInfo_t astChipInfo[E_MI_SYS_CHIP_IDX_MAX] = {
        {E_MI_SYS_CHIP_IDX_PRETZEL, "PRETZEL"},   {E_MI_SYS_CHIP_IDX_MACARON, "MACARON"},
        {E_MI_SYS_CHIP_IDX_TAIYAKI, "TAIYAKI"},   {E_MI_SYS_CHIP_IDX_PUDDING, "PUDDING"},
        {E_MI_SYS_CHIP_IDX_ISPAHAN, "ISPAHAN"},   {E_MI_SYS_CHIP_IDX_TIRAMISU, "TIRAMISU"},
        {E_MI_SYS_CHIP_IDX_IKAYAKI, "IKAYAKI"},   {E_MI_SYS_CHIP_IDX_MUFFIN, "MUFFIN"},
        {E_MI_SYS_CHIP_IDX_MOCHI, "MOCHI"},       {E_MI_SYS_CHIP_IDX_MARUKO, "MARUKO"},
        {E_MI_SYS_CHIP_IDX_OPERA, "OPERA"},       {E_MI_SYS_CHIP_IDX_SOUFFLE, "SOUFFLE"},
        {E_MI_SYS_CHIP_IDX_IFORD, "IFORD"},       {E_MI_SYS_CHIP_IDX_IFADO, "IFADO"},
        {E_MI_SYS_CHIP_IDX_PCUPID, "PCUPID"},     {E_MI_SYS_CHIP_IDX_IFACKEL, "IFACKEL"},
        {E_MI_SYS_CHIP_IDX_IBOPPER, "IBOPPER"},   {E_MI_SYS_CHIP_IDX_JAGUAR1, "JAGUAR1"},
        {E_MI_SYS_CHIP_IDX_IFLIEGEN, "IFLIEGEN"},
    };
    char *szName = "IFLIEGEN";
    MI_U32 i;

    for (i = 0; i < E_MI_SYS_CHIP_IDX_MAX; i++)
    {
        if (!CamOsStrncasecmp(astChipInfo[i].szChipName, szName, CamOsStrlen(CamOsStrlen(astChipInfo[i].szChipName) > CamOsStrlen(szName) ? astChipInfo[i].szChipName : szName)))
        {
            return i;
        }
    }
    MI_SYS_PROC_Print(1, 1, "", "\x1b[1;31m", "can't find valid platform id\n", IS_PRINT_MATCH_isp, "mi_sys_internal.h", MI_SYS_PROC_FuncName(), 779);
    return E_MI_SYS_CHIP_IDX_MAX;
}

extern ISP_HwCapability_t g_stIspHwCap;

MI_S32 MI_ISP_IMPL_DestoryDevice(MI_ISP_DEV devId);
MI_S32 MI_ISP_IMPL_LockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo);
MI_S32 MI_ISP_IMPL_UnLockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo);
MI_S32 MI_ISP_IMPL_DestroyChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_BOOL bForce);
MI_S32 MI_ISP_IMPL_SetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam);
MI_S32 MI_ISP_IMPL_GetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam);
MI_S32 MI_ISP_IMPL_StartChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId);
MI_S32 MI_ISP_IMPL_StopChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId);
MI_S32 MI_ISP_IMPL_SetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam);
MI_S32 MI_ISP_IMPL_GetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam);
MI_S32 MI_ISP_IMPL_EnableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId);
MI_S32 MI_ISP_IMPL_DisableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId);
MI_S32 MI_ISP_IMPL_SkipFrame(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 u32FrameNum);
u32 DRV_ISP_ClkGetClkRate(u32 nDevId, void *m);
void DRV_ISP_ClkSetClkRate(u32 nDevId, u32 clock);
int DRV_ISP_ConfigDataGen(u32 dev, u32 chn, u32 enable);
int DRV_ISP_DbgRead(int dev, void *m);
s32 DRV_ISP_DbgStore(char *buf);
int DRV_ISP_IrqShowInts(u32 dev, char *pBuf, u32 len);
int DRV_ISP_ModuleDriverExit(void);
int DRV_ISP_ModuleDriverInit(void);
u32 HAL_ISP_MloadMemLayoutSize(HAL_ISP_HANDLE hnd);
int HAL_ISP_MloadRead(HAL_ISP_HANDLE hnd, u8 tableId, u32 sramOffset, u16 *pData);
int HAL_ISP_MloadReadFromDram(ISP_ChnData_t *pChnData, u8 tableId, u32 dramOffset, u16 *pData);
CamProcEntry_t * MI_DEVICE_GetSelfDir_isp(void);
static MI_S32 _MI_ISP_IMPL_WaitAiOff(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_BOOL isAibnr, MI_BOOL isRing, MI_BOOL isMulti, MI_BOOL isAov);
static mi_sys_ChipIdx_e _mi_sys_GetPlatFormIdx(void);
static MI_S32 _MI_ISP_IMPL_DisableFreeIrq(MI_ISP_DEV devId);

static struct CamOsHListHead_t g_mi_isp_IqApiParam_buf_hash[16];
MI_ISP_IMPL_ModuleRes_t g_stIspModRes;
MI_ISP_ModDbgParams_t *gp_stIspModDbgParams;

MI_S32 MI_ISP_IMPL_VifInputMaskRealtime(MI_U8 u8IspDevId, MI_BOOL bMask)
{
    u8IspDevId = g_miVifInternalApis.mi_vif_InputMaskRealtime(u8IspDevId, bMask);
    return (u32)u8IspDevId;
}

MI_S32 MI_ISP_IMPL_VifInputMask(MI_U8 u8IspDevId, MI_BOOL bMask)
{
    u8IspDevId = g_miVifInternalApis.mi_vif_InputMask((MI_U32)u8IspDevId, bMask);
    return (u32)u8IspDevId;
}

static MI_S32 _MI_ISP_IMPL_PerformCallBackList(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_CallBackList_t *pstCallBackList)
{
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;
    MI_ISP_IMPL_InternalCallBackParam_t *pstCallBackParam;

    if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCallBackList->stCBListHead)
        {
            pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_ISP_IMPL_InternalCallBackParam_t, stCallBackList);
            if (pstCallBackParam != NULL)
            {
                CamOsSpinLockIrqSave(&pstCallBackList->stCBSpinLock);
                if (pstDevDbgAttr->u32Dbglev & 4)
                {
                    ISP_DBG_PRINT(168, "pfnCallBackFunc %px, data %llu\n", pstCallBackParam->stCallBackParam.pfnCallBackFunc, pstCallBackParam->stCallBackParam.u64Data);
                }
                pstCallBackParam->stCallBackParam.pfnCallBackFunc(pstCallBackParam->stCallBackParam.u64Data);
                CamOsSpinUnlockIrqRestore(&pstCallBackList->stCBSpinLock);
            }
        }
    }
    return 0;
}

static MI_S32 _MI_ISP_IMPL_CalMaxBufSize(MI_S32 width, MI_S32 height, MI_S32 extraLine, MI_S32 lcm)
{
    MI_S32 bufSizeLcm;

    bufSizeLcm = lcm * ((lcm + height * width - 1) / lcm);
    if (bufSizeLcm - height * width <= extraLine * width)
    {
        bufSizeLcm = lcm * ((lcm + height * width - 1 + extraLine * width) / lcm);
    }
    return bufSizeLcm;
}

static void _MI_ISP_IMPL_Isr(MI_U32 irq, void *data)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = data;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_DevRes_t *pstMainDevRes = &g_stIspModRes.stDevRes[pstDevRes->mainDevId];
    ISP_IrqStatus_e eIrqStatus;
    ISP_IrqStatus_e eDropStatus = E_ISP_IRQ_STATUS_OVERFLOW | E_ISP_IRQ_STATUS_FIFOFULL | E_ISP_IRQ_STATUS_3DNRVFC_FAIL | E_ISP_IRQ_STATUS_RDMAVFC_FAIL | E_ISP_IRQ_STATUS_FRAMEDROP;
    ISP_IrqStatus_e eWakeupStatus = eDropStatus | E_ISP_IRQ_STATUS_FRAMEDONE;
    MI_U8 u8NodeId;
    MI_U64 u64Time;
    CamOsTimespec_t stTime1;

    CamOsMemset(&eIrqStatus, 0, sizeof(eIrqStatus));
    eIrqStatus = DRV_ISP_Isr(pstDevRes->devId, pstDevRes->stIspIsrAttr.u32IrqEnMode);
    CamOsGetMonotonicTime(&stTime1);
    if (pstDevDbgAttr->u32Dbglev & 4)
    {
        u64Time = stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
        ISP_DBG_PRINT(671, "dev%d irqstatus %d time %llu\n", pstDevRes->devId, eIrqStatus, u64Time);
    }
    if (eIrqStatus == E_ISP_IRQ_STATUS_NONE)
    {
        return;
    }
    if (eIrqStatus & 4)
    {
        pstDevRes->stIspIsrAttr.u32VsyncCnt++;
        _MI_ISP_IMPL_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackListHead[0]);
    }
    if (eIrqStatus & eDropStatus)
    {
        if (pstDevRes->pstCmdQInf)
        {
            for (u8NodeId = 0; u8NodeId < 8; u8NodeId++)
            {
                if (pstDevRes->stIspDropFence[u8NodeId].bStatus == FALSE)
                {
                    MI_U16 u16DropFence = 0;

                    pstDevRes->pstCmdQInf->MHAL_CMDQ_ReadDummyRegCmdq(pstDevRes->pstCmdQInf, &u16DropFence);
                    pstDevRes->stIspDropFence[u8NodeId].u16DropFence = u16DropFence;
                    pstDevRes->stIspDropFence[u8NodeId].bStatus = TRUE;
                    break;
                }
            }
            if (u8NodeId >= 8)
            {
                DBG_ERR(708, "drop list Full\n");
            }
        }
        pstDevRes->stIspIsrAttr.u32FrameDropCnt++;
    }
    if (eIrqStatus & 0x10)
    {
        pstDevRes->stIspIsrAttr.u32CrcFailCnt++;
    }
    if (eIrqStatus & 0x20)
    {
        pstDevRes->stIspIsrAttr.u32RDMAVFCFailCnt++;
    }
    if (eIrqStatus & 0x40)
    {
        pstDevRes->stIspIsrAttr.u323DNRVFCFailCnt++;
    }
    if (eIrqStatus & 0x80)
    {
        pstDevRes->stIspIsrAttr.u32FifoFullCnt++;
    }
    if (eIrqStatus & eWakeupStatus)
    {
        pstDevRes->stIspIsrAttr.u32FrameDoneCnt++;
        pstDevRes->stIspIsrAttr.eIspIrqStatus = eIrqStatus;
        CamOsGetMonotonicTime(&stTime1);
        pstDevRes->stIspIsrAttr.u64FrameDoneTime = stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
        _MI_ISP_IMPL_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackListHead[1]);
        if (pstDevDbgAttr->u32Dbglev & 4)
        {
            ISP_DBG_PRINT(740, "isr dma done cnt %d,status %d, time %llu \n", pstDevRes->stIspIsrAttr.u32FrameDoneCnt, eIrqStatus, pstDevRes->stIspIsrAttr.u64FrameDoneTime);
        }
        g_miSysInternalApis.mi_sys_GetCurPts(&pstDevRes->stIspIsrAttr.u64FrameDoneTime);
        if (pstDevRes->pstCmdQInf == NULL)
        {
            CamOsConditionWakeUpAll(&pstDevRes->stIspNoCmdqWaitDone);
        }
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstMainDevRes->hMiDev, 0, -1, FALSE);
    }
}

static mi_sys_DevPassOpsInfo_t g_astAllPassInfo[3] = {
    {
        .OnPreProcessInputTask = MI_ISP_PASS_OnPreProcessInputTask,
        .OnPrepareOutputTaskMetaInfo = MI_ISP_PASS_OnPrepareOutputTaskMetaInfo,
        .EnqueueInputTask = MI_ISP_PASS_OnEnqueueInputTask,
        .BarrierInputTask = MI_ISP_PASS_OnBarrierInputTask,
        .OnPrepareAsyncOutputTaskMetaInfo = NULL,
        .EnqueueAsyncOutputTask = NULL,
        .BarrierAsyncOutputTask = NULL,
        .CheckInputTaskStatus = MI_ISP_PASS_OnCheckInputTaskStatus,
        .DequeueInputTask = MI_ISP_PASS_OnDequeueInputTask,
        .CheckOutputTaskStatus = MI_ISP_PASS_OnCheckOutputTaskStatus,
        .DequeueOutputTask = MI_ISP_PASS_OnDequeueOutputTask,
        .OnPollingAsyncOutputTaskConfig = NULL,
        .NeedIndividualWorkThread = MI_ISP_PASS_OnNeedIndividualWorkThread,
        .RejectCmdq = MI_ISP_PASS_RejectCmdq,
        .BarrierByPass = NULL,
        .OnSyncDevConfig = NULL,
        .WakeUpBySelf = NULL,
        .CheckPassSkipMode = MI_ISP_PASS_OnCheckPassSkipMode,
        .OnGetInputPortBindCapability = MI_ISP_PASS_OnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = MI_ISP_PASS_OnGetOutputPortBindCapability,
        .OnBindInputPort = MI_ISP_PASS_OnBindInputPort,
        .OnBindInputPortPost = NULL,
        .OnUnBindInputPort = NULL,
        .OnUnBindInputPortPost = MI_ISP_PASS_OnUnBindInputPort,
        .OnBindOutputPort = MI_ISP_PASS_OnBindOutputPort,
        .OnBindOutputPortPost = NULL,
        .OnUnBindOutputPort = NULL,
        .OnUnBindOutputPortPost = MI_ISP_PASS_OnUnBindOutputPort,
        .OnOutputPortBufRelease = NULL,
        .OnGetPassInputPortNum = MI_ISP_PASS_OnGetInputPortNum,
        .OnGetPassOutputPortNum = MI_ISP_PASS_GetOutputPortNum,
        .OnGetCurPassInnerBindInputPortId = MI_ISP_PASS_OnGetCurPassInnerBindInputPort,
        .OnGetCurPassInnerBindOutputPortId = MI_ISP_PASS_OnGetCurPassInnerBindOutputPort,
        .OnSupportOutputTaskReorder = NULL,
        .OnInputPortFrcChanged = NULL,
        .OnOutputPortFrcChanged = NULL,
        .OnResetDevPass = MI_ISP_PASS_ResetDevPass,
        .OnCusFrcChanged = NULL,
        .OnPmSuspendNotify = MI_ISP_PASS_OnPmSuspendNotify,
        .OnPmResumeNotify = MI_ISP_PASS_OnPmResumeNotify,
        .OnSuspend = MI_ISP_PASS_OnSuspend,
        .OnResume = MI_ISP_PASS_OnResume,
        .s32SelfInernalBarrier = 0,
        .force_accept_multi_inputtsk_count = 0,
        .u16InputTaskTimeoutMS = 0,
        .u16OutputTaskTimeoutMS = 0,
        .u64PmTimeoutLatencyNS = 0,
        .as8DevPassName = {73, 83, 80, 45, 68, 69, 86, 80, 65, 83, 83, 48},
    },
    {
        .OnPreProcessInputTask = MI_ISP_PASS_OnPreProcessInputTask,
        .OnPrepareOutputTaskMetaInfo = MI_ISP_PASS_OnPrepareOutputTaskMetaInfo,
        .EnqueueInputTask = MI_ISP_PASS_OnEnqueueInputTask,
        .BarrierInputTask = MI_ISP_PASS_OnBarrierInputTask,
        .OnPrepareAsyncOutputTaskMetaInfo = NULL,
        .EnqueueAsyncOutputTask = NULL,
        .BarrierAsyncOutputTask = NULL,
        .CheckInputTaskStatus = MI_ISP_PASS_OnCheckInputTaskStatus,
        .DequeueInputTask = MI_ISP_PASS_OnDequeueInputTask,
        .CheckOutputTaskStatus = MI_ISP_PASS_OnCheckOutputTaskStatus,
        .DequeueOutputTask = MI_ISP_PASS_OnDequeueOutputTask,
        .OnPollingAsyncOutputTaskConfig = NULL,
        .NeedIndividualWorkThread = MI_ISP_PASS_OnNeedIndividualWorkThread,
        .RejectCmdq = MI_ISP_PASS_RejectCmdq,
        .BarrierByPass = NULL,
        .OnSyncDevConfig = NULL,
        .WakeUpBySelf = NULL,
        .CheckPassSkipMode = MI_ISP_PASS_OnCheckPassSkipMode,
        .OnGetInputPortBindCapability = MI_ISP_PASS_OnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = MI_ISP_PASS_OnGetOutputPortBindCapability,
        .OnBindInputPort = MI_ISP_PASS_OnBindInputPort,
        .OnBindInputPortPost = NULL,
        .OnUnBindInputPort = NULL,
        .OnUnBindInputPortPost = MI_ISP_PASS_OnUnBindInputPort,
        .OnBindOutputPort = MI_ISP_PASS_OnBindOutputPort,
        .OnBindOutputPortPost = NULL,
        .OnUnBindOutputPort = NULL,
        .OnUnBindOutputPortPost = MI_ISP_PASS_OnUnBindOutputPort,
        .OnOutputPortBufRelease = NULL,
        .OnGetPassInputPortNum = MI_ISP_PASS_OnGetInputPortNum,
        .OnGetPassOutputPortNum = MI_ISP_PASS_GetOutputPortNum,
        .OnGetCurPassInnerBindInputPortId = MI_ISP_PASS_OnGetCurPassInnerBindInputPort,
        .OnGetCurPassInnerBindOutputPortId = MI_ISP_PASS_OnGetCurPassInnerBindOutputPort,
        .OnSupportOutputTaskReorder = NULL,
        .OnInputPortFrcChanged = NULL,
        .OnOutputPortFrcChanged = NULL,
        .OnResetDevPass = MI_ISP_PASS_ResetDevPass,
        .OnCusFrcChanged = NULL,
        .OnPmSuspendNotify = MI_ISP_PASS_OnPmSuspendNotify,
        .OnPmResumeNotify = MI_ISP_PASS_OnPmResumeNotify,
        .OnSuspend = MI_ISP_PASS_OnSuspend,
        .OnResume = MI_ISP_PASS_OnResume,
        .s32SelfInernalBarrier = 0,
        .force_accept_multi_inputtsk_count = 0,
        .u16InputTaskTimeoutMS = 0,
        .u16OutputTaskTimeoutMS = 0,
        .u64PmTimeoutLatencyNS = 0,
        .as8DevPassName = {73, 83, 80, 45, 68, 69, 86, 80, 65, 83, 83, 49},
    },
    {
        .OnPreProcessInputTask = MI_ISP_PASS_OnPreProcessInputTask,
        .OnPrepareOutputTaskMetaInfo = MI_ISP_PASS_OnPrepareOutputTaskMetaInfo,
        .EnqueueInputTask = MI_ISP_PASS_OnEnqueueInputTask,
        .BarrierInputTask = MI_ISP_PASS_OnBarrierInputTask,
        .OnPrepareAsyncOutputTaskMetaInfo = NULL,
        .EnqueueAsyncOutputTask = NULL,
        .BarrierAsyncOutputTask = NULL,
        .CheckInputTaskStatus = MI_ISP_PASS_OnCheckInputTaskStatus,
        .DequeueInputTask = MI_ISP_PASS_OnDequeueInputTask,
        .CheckOutputTaskStatus = MI_ISP_PASS_OnCheckOutputTaskStatus,
        .DequeueOutputTask = MI_ISP_PASS_OnDequeueOutputTask,
        .OnPollingAsyncOutputTaskConfig = NULL,
        .NeedIndividualWorkThread = MI_ISP_PASS_OnNeedIndividualWorkThread,
        .RejectCmdq = MI_ISP_PASS_RejectCmdq,
        .BarrierByPass = NULL,
        .OnSyncDevConfig = NULL,
        .WakeUpBySelf = NULL,
        .CheckPassSkipMode = MI_ISP_PASS_OnCheckPassSkipMode,
        .OnGetInputPortBindCapability = MI_ISP_PASS_OnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = MI_ISP_PASS_OnGetOutputPortBindCapability,
        .OnBindInputPort = MI_ISP_PASS_OnBindInputPort,
        .OnBindInputPortPost = NULL,
        .OnUnBindInputPort = NULL,
        .OnUnBindInputPortPost = MI_ISP_PASS_OnUnBindInputPort,
        .OnBindOutputPort = MI_ISP_PASS_OnBindOutputPort,
        .OnBindOutputPortPost = NULL,
        .OnUnBindOutputPort = NULL,
        .OnUnBindOutputPortPost = MI_ISP_PASS_OnUnBindOutputPort,
        .OnOutputPortBufRelease = NULL,
        .OnGetPassInputPortNum = MI_ISP_PASS_OnGetInputPortNum,
        .OnGetPassOutputPortNum = MI_ISP_PASS_GetOutputPortNum,
        .OnGetCurPassInnerBindInputPortId = MI_ISP_PASS_OnGetCurPassInnerBindInputPort,
        .OnGetCurPassInnerBindOutputPortId = MI_ISP_PASS_OnGetCurPassInnerBindOutputPort,
        .OnSupportOutputTaskReorder = NULL,
        .OnInputPortFrcChanged = NULL,
        .OnOutputPortFrcChanged = NULL,
        .OnResetDevPass = MI_ISP_PASS_ResetDevPass,
        .OnCusFrcChanged = NULL,
        .OnPmSuspendNotify = MI_ISP_PASS_OnPmSuspendNotify,
        .OnPmResumeNotify = MI_ISP_PASS_OnPmResumeNotify,
        .OnSuspend = MI_ISP_PASS_OnSuspend,
        .OnResume = MI_ISP_PASS_OnResume,
        .s32SelfInernalBarrier = 0,
        .force_accept_multi_inputtsk_count = 0,
        .u16InputTaskTimeoutMS = 0,
        .u16OutputTaskTimeoutMS = 0,
        .u64PmTimeoutLatencyNS = 0,
        .as8DevPassName = {73, 83, 80, 45, 68, 69, 86, 80, 65, 83, 83, 50},
    },
};

MS_S32 MI_ISP_IMPL_MiSysAlloc(MS_U32 devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_S32 s32Ret;
    MI_ISP_IMPL_DevRes_t *pstDevRes;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_ISP_IMPL_DevDbgAttr_t *pstMainDevDbgAttr;
    MS_PHYADDR phyprotect;

    if (devId != 0)
    {
        DBG_ERR(865, "dev%d max %d err \n", devId, 1);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstDevRes = &g_stIspModRes.stDevRes[devId];
    pstMainDevRes = &g_stIspModRes.stDevRes[pstDevRes->mainDevId];
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    pstMainDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstMainDevRes->devId];
    if (phyAddr == NULL)
    {
        MI_SYS_PROC_BugOn(875);
    }
    s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(pstMainDevRes->hMiDev, 0, NULL, pu8Name != NULL ? pu8Name : (MI_U8 *)"isp-mhal", u32Size, phyAddr, 0);
    if (pstDevDbgAttr->bProtectBuff == 1 && pu8Name != NULL && CamOsStrncmp((char *)pu8Name, pstMainDevDbgAttr->s8ProtectBuffName, 128) == 0)
    {
        phyprotect = *phyAddr;
        g_miSysInternalApis.mi_sys_SetMiuProtect(0, 3, pstMainDevDbgAttr->s8IPClientId, (phyprotect + 0x1fff) & ~0x1fffULL, (phyprotect + u32Size) & ~0x1fffULL, 1);
        pstMainDevDbgAttr->phyProtectBuff = phyprotect;
        pstMainDevDbgAttr->u32ProtectBuffSize = u32Size;
    }
    return s32Ret;
}

MS_S32 MI_ISP_IMPL_MiSysFree(MS_U32 devId, MS_PHYADDR phyAddr)
{
    MI_ISP_IMPL_DevRes_t *pstMainDevRes;
    MI_ISP_IMPL_DevDbgAttr_t *pstMainDevDbgAttr;

    if (devId != 0)
    {
        DBG_ERR(915, "dev%d max %d err\n", devId, 1);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstMainDevRes = &g_stIspModRes.stDevRes[g_stIspModRes.stDevRes[devId].mainDevId];
    pstMainDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstMainDevRes->devId];
    if (pstMainDevDbgAttr->bProtectBuff == 1 && phyAddr == pstMainDevDbgAttr->phyProtectBuff)
    {
        g_miSysInternalApis.mi_sys_SetMiuProtect(0, 3, pstMainDevDbgAttr->s8IPClientId, (phyAddr + 0x1fff) & ~0x1fffULL, (phyAddr + pstMainDevDbgAttr->u32ProtectBuffSize) & ~0x1fffULL, 0);
    }
    return g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstMainDevRes->hMiDev, 0, phyAddr);
}

MS_S32 MI_ISP_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    if (pVirtAddr == NULL)
    {
        MI_SYS_PROC_BugOn(943);
    }
    return g_miSysInternalApis.mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

void * MI_ISP_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return g_miSysInternalApis.mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

void MI_ISP_IMPL_MiSysUnMap(void *pVirtAddr)
{
    if (pVirtAddr == NULL)
    {
        MI_SYS_PROC_BugOn(955);
    }
    g_miSysInternalApis.mi_sys_UnVmap(pVirtAddr);
}

MS_S32 MI_ISP_IMPL_MiSysMemcpyPa(MI_PHY paDst, MI_PHY paSrc, MI_U32 u32Lenth)
{
    return g_miSysInternalApis.mi_sys_MemcpyPa(paDst, paSrc, u32Lenth);
}

void *_MI_ISP_IMPL_TransIspUserBufToKernel(void *puser)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry;
    struct CamOsHListNode_t *pNode;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    for (pNode = g_mi_isp_IqApiParam_buf_hash[(u32)((int)puser * 0x61c88647) >> 28].pFirst; pNode != NULL; pNode = pNode->pNext)
    {
        pHashEntry = CAM_OS_CONTAINER_OF(pNode, MI_ISP_IMPL_IqApiBuffHashEntry_t, hentry);
        if (pHashEntry->user_ptr == puser)
        {
            CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
            return pHashEntry->kern_ptr;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
    return NULL;
}

MI_ISP_IMPL_IqApiBuffHashEntry_t *_MI_ISP_IMPL_FindIqApiBuffHashEntry(void *puser)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry;
    struct CamOsHListNode_t *pNode;

    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    for (pNode = g_mi_isp_IqApiParam_buf_hash[(u32)((int)puser * 0x61c88647) >> 28].pFirst; pNode != NULL; pNode = pNode->pNext)
    {
        pHashEntry = CAM_OS_CONTAINER_OF(pNode, MI_ISP_IMPL_IqApiBuffHashEntry_t, hentry);
        if (pHashEntry->user_ptr == puser)
        {
            CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
            return pHashEntry;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
    return NULL;
}

MI_S32 MI_ISP_IMPL_Insmod(void)
{
    MI_ISP_CHANNEL i;
    MI_U32 u32ClkRate;
    char ispRootPath[128];
    MI_ISP_ModDbgBuf_t *pstDbgBuf;

    u32ClkRate = 0;
    ispRootPath[0] = 0;
    ispRootPath[1] = 0;
    ispRootPath[2] = 0;
    ispRootPath[3] = 0;
    memset(ispRootPath + 4, 0, 124);
    CamOsMemset(&g_stIspModRes, 0, sizeof(g_stIspModRes));
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "isp_clk", E_MI_MODPARAMTYPE_MI_U32, &u32ClkRate);
    if (u32ClkRate != 0)
    {
        DRV_ISP_ClkSetPreClkRate(0, u32ClkRate);
    }
    if (DRV_ISP_InitModule() != 0)
    {
        DBG_ERR(__LINE__, "init isp module fail\n");
        return MI_ERR_ISP_NOMEM;
    }
    if (DRV_ISP_ModuleDriverInit() != 0)
    {
        DBG_ERR(__LINE__, "init isp driver fail\n");
        DRV_ISP_DeinitModule();
        return MI_ERR_ISP_NOTREADY;
    }
    DRV_ISP_Sync3aGroupInit();
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_ISP", "rootPath", 128, ispRootPath);
    if (CamOsStrlen(ispRootPath) != 0)
    {
        ispRootPath[127] = 0;
        DRV_ISP_ModuleSetIspRoot(0, ispRootPath);
    }
    for (i = 0; i < 8; i++)
    {
        CamOsTsemInit(&g_stIspModRes.stDevRes[0].stSetIqApiData[i].stIspApiDataMutex, 1);
        CamOsTsemInit(&g_stIspModRes.stDevRes[0].stGetIqApiData[i].stIspApiDataMutex, 1);
    }
    pstDbgBuf = ISP_SYS_MemAlloc(sizeof(MI_ISP_ModDbgBuf_t));
    if (pstDbgBuf == NULL)
    {
        gp_stIspModDbgParams = NULL;
        DBG_ERR(1048, "alloc fail \n");
        DRV_ISP_Sync3aGroupDeinit();
        DRV_ISP_ModuleDriverExit();
        DRV_ISP_DeinitModule();
        return MI_ERR_ISP_NOMEM;
    }
    gp_stIspModDbgParams = &pstDbgBuf->stParams;
    CamOsMemset(pstDbgBuf, 0, sizeof(MI_ISP_ModDbgBuf_t));
    pstDbgBuf->stParams.pstIspModRes = &g_stIspModRes;
    pstDbgBuf->stParams.pstIspProcfsOps = &pstDbgBuf->stOps;
    pstDbgBuf->stParams.pIspDev = gp_ispModule->ispHwDev;
    pstDbgBuf->stOps.OnISP_PASS_IsSkip = MI_ISP_PASS_IsSkip;
    pstDbgBuf->stOps.OnISP_PASS_GetPassCommonRes = MI_ISP_PASS_GetPassCommonRes;
    pstDbgBuf->stOps.OnISP_IMPL_StopChannel = MI_ISP_IMPL_StopChannel;
    pstDbgBuf->stOps.OnISP_IMPL_StartChannel = MI_ISP_IMPL_StartChannel;
    pstDbgBuf->stOps.OnISP_IMPL_EnableOutputPort = MI_ISP_IMPL_EnableOutputPort;
    pstDbgBuf->stOps.OnISP_IMPL_DisableOutputPort = MI_ISP_IMPL_DisableOutputPort;
    pstDbgBuf->stOps.OnISP_IMPL_GetChnParam = MI_ISP_IMPL_GetChnParam;
    pstDbgBuf->stOps.OnISP_IMPL_SkipFrame = MI_ISP_IMPL_SkipFrame;
    pstDbgBuf->stOps.OnISP_IMPL_SetChnParam = MI_ISP_IMPL_SetChnParam;
    pstDbgBuf->stOps.OnISP_IMPL_GetOutputPortParam = MI_ISP_IMPL_GetOutputPortParam;
    pstDbgBuf->stOps.OnISP_IMPL_SetOutputPortParam = MI_ISP_IMPL_SetOutputPortParam;
    pstDbgBuf->stOps.OnISP_TRANS_FuncToPassId = MI_ISP_TRANS_FuncToPassId;
    pstDbgBuf->stOps.OnISP_IMPL_LockChn = MI_ISP_IMPL_LockChn;
    pstDbgBuf->stOps.OnISP_IMPL_UnLockChn = MI_ISP_IMPL_UnLockChn;
    pstDbgBuf->stOps.OnDRV_ISP_IrqShowInts = DRV_ISP_IrqShowInts;
    pstDbgBuf->stOps.OnDRV_ISP_AllocLocalBuffer = DRV_ISP_AllocLocalBuffer;
    pstDbgBuf->stOps.OnDRV_ISP_FreeLocalBuffer = DRV_ISP_FreeLocalBuffer;
    pstDbgBuf->stOps.OnDRV_ISP_ClkGetClkRate = DRV_ISP_ClkGetClkRate;
    pstDbgBuf->stOps.OnDRV_ISP_ClkSetClkRate = DRV_ISP_ClkSetClkRate;
    pstDbgBuf->stOps.OnDRV_ISP_DbgStore = DRV_ISP_DbgStore;
    pstDbgBuf->stOps.OnDRV_ISP_DbgRead = DRV_ISP_DbgRead;
    pstDbgBuf->stOps.OnDRV_ISP_ResetChannel = DRV_ISP_ResetChannel;
    pstDbgBuf->stOps.OnDRV_ISP_ConfigDataGen = DRV_ISP_ConfigDataGen;
    pstDbgBuf->stOps.OnHAL_ISP_MloadMemLayoutSize = HAL_ISP_MloadMemLayoutSize;
    pstDbgBuf->stOps.OnHAL_ISP_MloadGetShadIdMax = HAL_ISP_MloadGetShadIdMax;
    pstDbgBuf->stOps.OnHAL_ISP_MloadGetTableItemInfo = HAL_ISP_MloadGetTableItemInfo;
    pstDbgBuf->stOps.OnHAL_ISP_MloadApply = HAL_ISP_MloadApply;
    pstDbgBuf->stOps.OnHAL_ISP_MloadRead = HAL_ISP_MloadRead;
    pstDbgBuf->stOps.OnHAL_ISP_MloadReadFromDram = HAL_ISP_MloadReadFromDram;
    g_miSysInternalApis.mi_sys_DebugInitMod(E_MI_MODULE_ID_ISP, &pstDbgBuf->stParams);
    ISP_SYS_SetAllocCount(0);
    return 0;
}

MI_S32 MI_ISP_IMPL_Rmmod(void)
{
    MI_ISP_CHANNEL i;

    DRV_ISP_Sync3aGroupDeinit();
    DRV_ISP_ModuleDriverExit();
    DRV_ISP_DeinitModule();
    ISP_SYS_MemRelease(&gp_stIspModDbgParams);
    gp_stIspModDbgParams = NULL;
    for (i = 0; i < 8; i++)
    {
        CamOsTsemDeinit(&g_stIspModRes.stDevRes[0].stSetIqApiData[i].stIspApiDataMutex);
        CamOsTsemDeinit(&g_stIspModRes.stDevRes[0].stGetIqApiData[i].stIspApiDataMutex);
    }
    return 0;
}

MI_S32 MI_ISP_IMPL_Init(void)
{
    struct CamOsListHead_t *pstCBListHead;
    MI_U32 i;
    CamOsThreadAttrb_t stDumpTaskThreadAttr;

    memset(&stDumpTaskThreadAttr, 0, sizeof(stDumpTaskThreadAttr));
    CamOsMemset(&stDumpTaskThreadAttr, 0, sizeof(stDumpTaskThreadAttr));
    DBG_ENTER(1139, "");
    if (g_stIspModRes.u32InitCnt != 0)
    {
        g_stIspModRes.u32InitCnt++;
        DBG_WRN(1145, "Already Initialized\n");
        return 0;
    }
    if (gp_ispModule == NULL)
    {
        DBG_ERR(__LINE__, "isp module not init\n");
        return MI_ERR_ISP_NOTREADY;
    }
    g_stIspModRes.u32InitCnt++;
    g_stIspModRes.u32ChipRevision = CamOsChipRevision();
    g_stIspModRes.eCurrChipIdx = _mi_sys_GetPlatFormIdx();
    CamOsPrintf("chipidx %d, revision %d \n", g_stIspModRes.eCurrChipIdx, g_stIspModRes.u32ChipRevision);
    for (i = 0; i < 2; i++)
    {
        pstCBListHead = &g_stIspModRes.stDevRes[0].stCallBackListHead[i].stCBListHead;
        if (pstCBListHead->pNext == NULL || pstCBListHead->pPrev == NULL)
        {
            CAM_OS_INIT_LIST_HEAD(pstCBListHead);
        }
    }
    CamOsTsemInit(&g_stIspModRes.stIqApiData_hash_semphore, 1);
    CamOsTsemInit(&g_stIspModRes.stDumpTask_semlock, 1);
    stDumpTaskThreadAttr.szName = "Isp_DumpTaskThread";
    stDumpTaskThreadAttr.nPriority = 95;
    stDumpTaskThreadAttr.nStackSize = 0x800;
    if (CamOsThreadCreate(&g_stIspModRes.hDumptaskThread, &stDumpTaskThreadAttr, MI_ISP_DEBUG_DumpTaskThread, NULL) != (int)CAM_OS_OK)
    {
        DBG_ERR(1177, "create dumptask Thread Fail.\n");
    }
    if (MI_ISP_MODPARAM_ModuleDbgInit() != 0)
    {
        DBG_ERR(1183, "ModuleDbg init fail\n");
        CamOsThreadStop(g_stIspModRes.hDumptaskThread);
        CamOsTsemDeinit(&g_stIspModRes.stDumpTask_semlock);
        CamOsTsemDeinit(&g_stIspModRes.stIqApiData_hash_semphore);
        g_stIspModRes.u32InitCnt--;
        return MI_ERR_ISP_NOMEM;
    }
    DBG_EXIT_OK(1186, "");
    return 0;
}

static void _MI_ISP_IMPL_FreeIqApiBuf(MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_ISP_CHANNEL chnId;

    for (chnId = 0; chnId < 8; chnId++)
    {
        ISP_SYS_MemRelease(&pstDevRes->stSetIqApiData[chnId].pvirIQApiData);
        ISP_SYS_MemRelease(&pstDevRes->stGetIqApiData[chnId].pvirIQApiData);
    }
}

MI_S32 MI_ISP_IMPL_DeInit(void)
{
    MI_ISP_DEV devId;
    MI_ISP_CHANNEL chnId;
    MI_ISP_PORT portId;
    MI_ISP_IMPL_ModuleRes_t *pstModeRes = &g_stIspModRes;
    MI_ISP_IMPL_DevRes_t *pstDevRes;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(1199, "");
    if (pstModeRes->u32InitCnt == 0)
    {
        DBG_ERR(1203, "already DeInit\n");
        return MI_SUCCESS;
    }
    pstModeRes->u32InitCnt--;
    if (pstModeRes->u32InitCnt)
    {
        DBG_WRN(1209, "have another bin connect not Deinit\n");
        return MI_SUCCESS;
    }
    for (devId = 0; devId < 1; devId++)
    {
        pstDevRes = &pstModeRes->stDevRes[devId];
        for (chnId = 0; chnId < 4; chnId++)
        {
            pstChnRes = pstModeRes->stDevRes[pstDevRes->devId].pstChnRes[chnId];
            if (pstChnRes != NULL && pstChnRes->bCreate == TRUE)
            {
                MI_SYS_ChnPort_t stDstChnPort;

                pstChnRes = pstDevRes->pstChnRes[chnId];
                stDstChnPort.eModId = E_MI_MODULE_ID_ISP;
                stDstChnPort.u32DevId = devId;
                stDstChnPort.u32ChnId = chnId;
                stDstChnPort.u32PortId = 0;
                g_miSysInternalApis.mi_sys_UnBindChnPort(NULL, &stDstChnPort);
                for (portId = 0; portId < 2; portId++)
                {
                    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;

                    MI_ISP_PASS_GetPassOutPortRes(pstChnRes, portId, &pstOutputPortRes);
                    if (pstOutputPortRes->bEnable == TRUE)
                    {
                        MI_SYS_ChnPort_t stSrcChnPort;

                        stSrcChnPort.eModId = E_MI_MODULE_ID_ISP;
                        stSrcChnPort.u32DevId = devId;
                        stSrcChnPort.u32ChnId = chnId;
                        stSrcChnPort.u32PortId = portId;
                        g_miSysInternalApis.mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                        MI_ISP_IMPL_DisableOutputPort(devId, chnId, portId);
                    }
                }
                if (pstChnRes->bStart == TRUE)
                {
                    MI_ISP_IMPL_StopChannel(devId, chnId);
                }
                MI_ISP_IMPL_DestroyChannel(devId, chnId, FALSE);
            }
        }
        if (pstDevRes->bCreate == TRUE)
        {
            while (pstDevRes->u32CreateRefCnt)
            {
                MI_ISP_IMPL_DestoryDevice(devId);
            }
        }
        _MI_ISP_IMPL_FreeIqApiBuf(pstDevRes);
    }
    CamOsThreadStop(pstModeRes->hDumptaskThread);
    CamOsTsemDeinit(&pstModeRes->stDumpTask_semlock);
    CamOsTsemDeinit(&pstModeRes->stIqApiData_hash_semphore);
    MI_ISP_MODPARAM_ModuleDbgDeInit();
    CamOsMemset(&pstModeRes->pstModuleDbgAttr, 0, sizeof(MI_ISP_IMPL_ModuleRes_t) - offsetof(MI_ISP_IMPL_ModuleRes_t, pstModuleDbgAttr));
    if (pstModeRes->u32InitCnt == 0 && ISP_SYS_GetAllocCount() != 0)
    {
        DBG_ERR(1276, "ISP alloc count %d != 0, possible memory leak.\n", ISP_SYS_GetAllocCount());
        ISP_SYS_SetAllocCount(0);
    }
    DBG_EXIT_OK(1281, "");
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_IMPL_RequestEnableIrq(MI_ISP_DEV devId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];
    MI_S32 s32Ret;

    pstDevRes->stIspIsrAttr.u32IrqNum = DRV_ISP_ModuleGetIrqNum(devId);
    s32Ret = CamOsIrqRequest(pstDevRes->stIspIsrAttr.u32IrqNum, _MI_ISP_IMPL_Isr, "ISP-IRQ", pstDevRes);
    if (s32Ret < 0)
    {
        DBG_ERR(116, "isp Fail to request_irq: %d.\n", pstDevRes->stIspIsrAttr.u32IrqNum);
        return s32Ret;
    }
    pstDevRes->stIspIsrAttr.bEnIrq = TRUE;
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_CreateDevice(MI_ISP_DEV MultiDevId, MI_ISP_DevAttr_t *pstDevAttr)
{
    mi_sys_ModuleDevInfo_t *pstModInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32PassId;
    MI_ISP_CHANNEL chnId;
    ISP_MemAllocator_t stMhalAlloc = {0};
    MI_BOOL bAwake = FALSE;
    MI_BOOL bIrq = FALSE;
    MI_BOOL bInit = FALSE;

    if (pstDevAttr == NULL)
    {
        DBG_ERR(1300, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (g_stIspModRes.pstModuleDbgAttr == NULL)
    {
        DBG_ERR(__LINE__, "isp not init\n");
        return MI_ERR_ISP_NOTREADY;
    }
    if (!MI_ISP_CHECK_MultiDevIdSupport(MultiDevId))
    {
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        DBG_ERR(1305, "MultiDevId %d not support \n", MultiDevId);
        goto EXIT;
    }
    pstModInfo = ISP_SYS_MemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (pstModInfo == NULL)
    {
        DBG_ERR(1319, "DEV %d, alloc fail \n", MultiDevId);
        s32Ret = MI_ERR_ISP_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    s32Ret = MI_ISP_CHECK_DevAttr(MultiDevId, pstDevAttr);
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_ISP_EXIST)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(1329, "devId %d, no support \n", MultiDevId);
        goto EXIT;
    }
    DBG_ENTER(1333, "Dev 0x%x, Device stitch mask %d \n", MultiDevId, pstDevAttr->u32DevStitchMask);
    pstDevRes = &g_stIspModRes.stDevRes[MultiDevId];
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[MultiDevId];
    if (s32Ret == MI_SUCCESS)
    {
        pstModInfo->eModuleId = E_MI_MODULE_ID_ISP;
        pstModInfo->u8DevId = MultiDevId;
        pstModInfo->u8DevInputPortNum = 1;
        pstModInfo->u8DevOutputPortNum = 2;
        pstModInfo->u16DevChnNum = 4;
        pstModInfo->u8DevPassNum = 3;
        pstModInfo->u8ThreadPriority = pstDevDbgAttr->u32threadPriority;
        pstModInfo->u16CpuMaskAffinity = pstDevDbgAttr->u16CpuMaskAffinity;
        DBG_KMSG(1348, "dev:%u, ThreadPriority:%u, CpuMaskAffinity:%u\n", pstModInfo->u8DevId, pstModInfo->u8ThreadPriority, pstModInfo->u16CpuMaskAffinity);
        pstModInfo->astModuleDevOps.onGetInterBindInputPortPassId = MI_ISP_PASS_ModuleonGetInterBindInputPortPassId;
        pstModInfo->astModuleDevOps.onGetInterBindOutputPortPassId = MI_ISP_PASS_ModuleonGetInterBindOutputPortPassId;
        for (s32PassId = 0; s32PassId < 3; s32PassId++)
        {
            CamOsMemcpy(&pstModInfo->astDevPassOps[s32PassId], &g_astAllPassInfo[s32PassId], sizeof(g_astAllPassInfo[0]));
            pstModInfo->astDevPassOps[s32PassId].force_accept_multi_inputtsk_count = 16;
            pstModInfo->astDevPassOps[s32PassId].u64PmTimeoutLatencyNS = pstDevDbgAttr->u64PmTimeoutLatencyNS;
            CamOsAtomicSet(&pstDevRes->stDevPassTaskAtom[s32PassId], 0);
        }
        pstDevRes->hMiDev = g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, pstDevRes, gp_stIspModDbgParams, MI_DEVICE_GetSelfDir_isp());
        if (pstDevRes->hMiDev == NULL)
        {
            DBG_ERR(1374, "Fail to register dev[%d].", MultiDevId);
            s32Ret = MI_ERR_ISP_NOTREADY;
            goto EXIT;
        }
        g_miSysInternalApis.mi_sys_PmTryWake(pstDevRes->hMiDev, 0);
        bAwake = TRUE;
        stMhalAlloc.alloc = MI_ISP_IMPL_MiSysAlloc;
        stMhalAlloc.free = MI_ISP_IMPL_MiSysFree;
        stMhalAlloc.map = MI_ISP_IMPL_MiSysMap;
        stMhalAlloc.unmap = MI_ISP_IMPL_MiSysUnMap;
        stMhalAlloc.flush_cache = MI_ISP_IMPL_MiSysFlashCache;
        stMhalAlloc.sys_memcpypa = MI_ISP_IMPL_MiSysMemcpyPa;
        MI_PRINT(6, 6, "", "\x1b[1;32m", 1397, "MI_ISP_IMPL_MiSysAlloc addr:0x%px, MI_ISP_IMPL_MiSysFree addr:%0x%px\n", MI_ISP_IMPL_MiSysAlloc, MI_ISP_IMPL_MiSysFree);
        if (_MI_ISP_IMPL_RequestEnableIrq(MultiDevId) != MI_SUCCESS)
        {
            DBG_ERR(1402, "Dev %d, request enableirq fail \n", MultiDevId);
            s32Ret = MI_ERR_ISP_NOTREADY;
            goto FAIL;
        }
        bIrq = TRUE;
        if (DRV_ISP_InitDevice(MultiDevId, stMhalAlloc, pstDevRes->hMiDev) != 0)
        {
            DBG_ERR(1409, "Dev %d DRV_ISP_InitDevice fail\n", MultiDevId);
            s32Ret = MI_ERR_ISP_NOTREADY;
            goto FAIL;
        }
        bInit = TRUE;
        g_miSysInternalApis.mi_sys_PmTrySleep(pstDevRes->hMiDev, 0);
        bAwake = FALSE;
        CamOsConditionInit(&pstDevRes->stIspNoCmdqWaitDone);
        for (chnId = 0; chnId < 4; chnId++)
        {
            pstDevRes->pstIspChnnRwMutex[chnId] = ISP_SYS_MemAlloc(sizeof(CamOsRwsem_t));
            if (pstDevRes->pstIspChnnRwMutex[chnId] == NULL)
            {
                DBG_ERR(1422, "dev %d chnid %d, Alloc fail\n", MultiDevId, chnId);
                s32Ret = MI_ERR_ISP_NOMEM;
                goto FAIL;
            }
            CamOsRwsemInit(pstDevRes->pstIspChnnRwMutex[chnId]);
        }
        pstDevRes->bCreate = TRUE;
        pstDevRes->devId = MultiDevId;
        pstDevRes->mainDevId = MultiDevId;
        pstDevRes->u32MultiDevNum = 1;
        pstDevRes->au32SubDevId[0] = MultiDevId;
        DBG_KMSG(1443, "MultiDev 0x%x, subDevID %u, u32SubDevIndex %u, pstDevRes->au32SubDevId[i] %u\n", MultiDevId, MultiDevId, 0, pstDevRes->au32SubDevId[0]);
        CamOsMemcpy(&pstDevRes->stIspDevAttr, pstDevAttr, sizeof(MI_ISP_DevAttr_t));
    }
    if (DRV_ISP_GetHwCapability(MultiDevId, &g_stIspHwCap) != 0)
    {
        DBG_ERR(1452, "dev %d, get isp hw info fail\n", MultiDevId);
    }
    CamOsAtomicSet(&pstDevRes->stDevTaskAtom, 0);
    pstDevRes->u32CreateRefCnt++;
    s32Ret = MI_SUCCESS;
    CamOsMemset(pstDevRes->u16AiStatus, 0, sizeof(pstDevRes->u16AiStatus));
    DBG_EXIT_OK(1460, "");
    goto EXIT;

FAIL:
    for (chnId = 0; chnId < 4; chnId++)
    {
        if (pstDevRes->pstIspChnnRwMutex[chnId] != NULL)
        {
            CamOsRwsemDeinit(pstDevRes->pstIspChnnRwMutex[chnId]);
            ISP_SYS_MemRelease(&pstDevRes->pstIspChnnRwMutex[chnId]);
        }
    }
    if (bInit)
    {
        if (!bAwake)
        {
            g_miSysInternalApis.mi_sys_PmTryWake(pstDevRes->hMiDev, 0);
            bAwake = TRUE;
        }
        CamOsConditionDeinit(&pstDevRes->stIspNoCmdqWaitDone);
    }
    if (bIrq)
    {
        _MI_ISP_IMPL_DisableFreeIrq(MultiDevId);
    }
    if (bInit)
    {
        DRV_ISP_DeInitDevice(MultiDevId);
    }
    if (bAwake)
    {
        g_miSysInternalApis.mi_sys_PmTrySleep(pstDevRes->hMiDev, 0);
    }
    g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    pstDevRes->hMiDev = NULL;

EXIT:
    if (pstModInfo != NULL)
    {
        ISP_SYS_MemRelease(&pstModInfo);
    }
    return s32Ret;
}

static MI_S32 _MI_ISP_IMPL_DisableFreeIrq(MI_ISP_DEV devId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];
    MI_U32 u32IrqNum = pstDevRes->stIspIsrAttr.u32IrqNum;

    if (u32IrqNum == 0)
    {
        DBG_ERR(136, "free irqnum %d invalid \n", u32IrqNum);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    DBG_KMSG(141, "Irqnum %d, userdata %px \n", u32IrqNum, pstDevRes);
    CamOsIrqFree(u32IrqNum, pstDevRes);
    pstDevRes->stIspIsrAttr.bEnIrq = FALSE;
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_DestoryDevice(MI_ISP_DEV devId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_CHANNEL chnId;

    DBG_ENTER(1479, "Dev%d, Destroy\n", devId);
    if (MI_ISP_CHECK_DestroyDev(devId) != MI_SUCCESS)
    {
        DBG_WRN(1483, "devId %d,  MI_ISP_CHECK_DestroyDev err\n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstDevRes = &g_stIspModRes.stDevRes[devId];
    pstDevRes->u32CreateRefCnt--;
    if (pstDevRes->u32CreateRefCnt)
    {
        CamOsPrintf("MI_ISP Dev%d refcnt %d not destroy\n", devId, pstDevRes->u32CreateRefCnt);
        return MI_SUCCESS;
    }
    if (pstDevRes->u8CreateChnlNum != 0)
    {
        DBG_WRN(1498, "devId %d, still have channel not destroy, can not destroy device \n", devId);
        pstDevRes->u32CreateRefCnt++;
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (pstDevRes->bCreate == FALSE)
    {
        DBG_ENTER(1506, "MI_ISP Dev%d have destroy\n", devId);
        return MI_SUCCESS;
    }
    if (DRV_ISP_DeInitDevice(pstDevRes->devId) != 0)
    {
        DBG_ERR(1514, "Dev %d, DRV_ISP_DeInitDevice err \n", pstDevRes->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    g_miSysInternalApis.mi_sys_PmTryWake(pstDevRes->hMiDev, 0);
    if (_MI_ISP_IMPL_DisableFreeIrq(pstDevRes->devId) != MI_SUCCESS)
    {
        DBG_ERR(1522, "devId %d disableFree irq fail \n", pstDevRes->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    g_miSysInternalApis.mi_sys_PmTrySleep(pstDevRes->hMiDev, 0);
    CamOsConditionDeinit(&pstDevRes->stIspNoCmdqWaitDone);
    DBG_KMSG(1532, "mi_sys_unregisterdev handle %px \n", pstDevRes->hMiDev);
    if (g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevRes->hMiDev) != MI_SUCCESS)
    {
        DBG_ERR(1535, "mi_sys_UnRegisterDev %d %X\n", devId, s32Ret);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    _MI_ISP_IMPL_FreeIqApiBuf(pstDevRes);
    for (chnId = 0; chnId < 4; chnId++)
    {
        if (pstDevRes->pstIspChnnRwMutex[chnId])
        {
            CamOsRwsemDeinit(pstDevRes->pstIspChnnRwMutex[chnId]);
            ISP_SYS_MemRelease(&pstDevRes->pstIspChnnRwMutex[chnId]);
            pstDevRes->pstIspChnnRwMutex[chnId] = NULL;
        }
    }
    CamOsMemset(&pstDevRes->bCreate, 0, sizeof(MI_ISP_IMPL_DevRes_t) - offsetof(MI_ISP_IMPL_DevRes_t, bCreate));
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_GetSubChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MainChnId, MI_ISP_BindSnrId_e eSensorBindId, MI_U32 *pu32SubChnId)
{
    MI_U32 i;
    MI_S32 s32Ret;

    DBG_ENTER(1585, "isp devId %d, MainChnid %d, SensorBindId %d, pSubChnId %px\n", DevId, MainChnId, eSensorBindId, pu32SubChnId);
    s32Ret = MI_ISP_CHECK_SubDevChnCreate(DevId, MainChnId);
    if (s32Ret != 0)
    {
        DBG_ERR(1590, "Dev%d chn%d not create\n", DevId, MainChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    for (i = 0; i < 8; i++)
    {
        if (g_stIspModRes.stDevRes[DevId].stMhalIspChnRes[i].bUsed == 1 && g_stIspModRes.stDevRes[DevId].stMhalIspChnRes[i].MainChnId == MainChnId && g_stIspModRes.stDevRes[DevId].stMhalIspChnRes[i].eMhalSnrBindId == eSensorBindId)
        {
            *pu32SubChnId = i;
            DBG_EXIT_OK(1603, "MainChnid %d, SensorBindId %d, SubChnId %d\n", MainChnId, eSensorBindId, *pu32SubChnId);
            return 0;
        }
    }
    DBG_WRN(1610, "MainChnid %d, SensorBindId %d no find SubChnId\n", MainChnId, eSensorBindId);
    return MI_ERR_ISP_ILLEGAL_PARAM;
}

static MI_S32 _MI_ISP_IMPL_FreeChannelMem(MI_ISP_DEV mainDevId, MI_ISP_CHANNEL chnId)
{
    MI_ISP_IMPL_ChnRes_t *pChnRes;

    pChnRes = g_stIspModRes.stDevRes[mainDevId].pstChnRes[chnId];
    if (pChnRes != NULL)
    {
        CamOsMemset(pChnRes, 0, sizeof(MI_ISP_IMPL_ChnRes_t));
        ISP_SYS_MemRelease(g_stIspModRes.stDevRes[mainDevId].pstChnRes + chnId);
        g_stIspModRes.stDevRes[mainDevId].pstChnRes[chnId] = NULL;
    }
    return 0;
}

MI_S32 MI_ISP_IMPL_LockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo)
{
    CamOsRwsemDownWrite(g_stIspModRes.stDevRes[pstChnnInfo->devId].pstIspChnnRwMutex[pstChnnInfo->chnId]);
    return 0;
}

MI_S32 MI_ISP_IMPL_UnLockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo)
{
    CamOsRwsemUpWrite(g_stIspModRes.stDevRes[pstChnnInfo->devId].pstIspChnnRwMutex[pstChnnInfo->chnId]);
    return 0;
}

static MI_S32 _MI_ISP_IMPL_AllocChannelMem(MI_ISP_DEV mainDevId, MI_ISP_CHANNEL chnId)
{
    MI_ISP_DEV subDevId;
    MI_ISP_IMPL_DevRes_t *pstDevRes;
    MI_ISP_IMPL_ChnRes_t *pstSubChnRes;

    pstDevRes = &g_stIspModRes.stDevRes[mainDevId];
    subDevId = pstDevRes->devId;
    pstSubChnRes = ISP_SYS_MemAlloc(sizeof(MI_ISP_IMPL_ChnRes_t));
    pstDevRes->pstChnRes[chnId] = pstSubChnRes;
    if (pstSubChnRes == NULL)
    {
        DBG_ERR(1636, "dev %d chnid %d, Alloc fail\n", subDevId, chnId);
        return MI_ERR_ISP_NOMEM;
    }
    CamOsMemset(pstSubChnRes, 0, sizeof(MI_ISP_IMPL_ChnRes_t));
    pstSubChnRes->chnId = chnId;
    pstSubChnRes->devId = subDevId;
    return 0;
}

static MI_S32 _MI_ISP_IMPL_SetSubChnSensorId(MI_U8 *pu8SensorIdIndex, MI_U32 u32SensorMask, MI_U32 *peMhalSnrBindId)
{
    MI_U8 u8SensorId;

    if (u32SensorMask == 0)
    {
        *peMhalSnrBindId = 0;
        return 0;
    }
    u8SensorId = *pu8SensorIdIndex;
    do
    {
        u8SensorId++;
        if (u8SensorId >= 8)
        {
            u8SensorId = 0;
        }
    } while (!(u32SensorMask & (1 << u8SensorId)));
    *peMhalSnrBindId = u8SensorId + 1;
    *pu8SensorIdIndex = u8SensorId;
    return 0;
}

static MI_S32 _MI_ISP_IMPL_GetMhalChnId(MI_ISP_DEV DevId, MI_ISP_CHANNEL MiChnId, MI_U32 eMhalSnrBindId, MI_U32 *pu32MhalChnId)
{
    MI_U32 u32SubChnId;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes;

    pstMainDevRes = &g_stIspModRes.stDevRes[DevId];
    if (pstMainDevRes->stMhalIspChnRes[MiChnId].bUsed == 0)
    {
        *pu32MhalChnId = MiChnId;
        pstMainDevRes->stMhalIspChnRes[MiChnId].bUsed = 1;
        pstMainDevRes->stMhalIspChnRes[MiChnId].MainChnId = MiChnId;
        pstMainDevRes->stMhalIspChnRes[MiChnId].eMhalSnrBindId = eMhalSnrBindId;
        return 0;
    }
    for (u32SubChnId = 4; u32SubChnId < 8; u32SubChnId++)
    {
        if (pstMainDevRes->stMhalIspChnRes[u32SubChnId].bUsed == 0)
        {
            *pu32MhalChnId = u32SubChnId;
            pstMainDevRes->stMhalIspChnRes[u32SubChnId].bUsed = 1;
            pstMainDevRes->stMhalIspChnRes[u32SubChnId].MainChnId = MiChnId;
            pstMainDevRes->stMhalIspChnRes[u32SubChnId].eMhalSnrBindId = eMhalSnrBindId;
            break;
        }
    }
    return 0;
}

static MI_S32 _MI_ISP_IMPL_MapChnInportToPassPortId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT InportId, MI_ISP_IMPL_PassId_e ePassId, MI_U8 u8PassPortId)
{
    pstChnRes->stInPortRes[InportId].ePassId = ePassId;
    pstChnRes->stInPortRes[InportId].u8PassPortId = u8PassPortId;
    return 0;
}

static MI_S32 _MI_ISP_IMPL_MapChnOutportToPassPortId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT OutportId, MI_U8 u8PassPortId)
{
    pstChnRes->stOutPortRes[OutportId].u8PassPortId = u8PassPortId;
    pstChnRes->stOutPortRes[OutportId].ePassId = pstChnRes->eLastPass;
    return 0;
}

static MI_S32 _MI_ISP_IMPL_CalLcm(MI_S32 width0, MI_S32 width1)
{
    MI_S32 a;
    MI_S32 b;
    MI_S32 gcd;
    MI_S32 temp;

    a = width0;
    b = width1;
    gcd = 0;
    while (b != 0)
    {
        temp = a % b;
        a = b;
        gcd = b;
        b = temp;
    }
    return width0 * width1 / gcd;
}

static MI_S32 _MI_ISP_IMPL_SetChnRingUserData(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr;
    ISP_AiUserConfig_t *aiUserCfg;
    MI_U32 chn;
    MI_U32 chn1;
    MI_S32 s32EnableCount;
    MI_BOOL bSameResolution;
    MI_S32 width[4];
    MI_S32 height[4];
    MI_S32 fps[4];
    MI_S32 maxWidth;
    MI_S32 maxAiWidth;
    MI_S32 maxAiHeight;
    MI_S32 lcm;
    MI_S32 hdrLcm;

    pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    aiUserCfg = &pstSubChnRes->ispCfg.aiCfg.aiUserCfg;
    memset(width, 0, sizeof(width));
    memset(height, 0, sizeof(height));
    memset(fps, 0, sizeof(fps));
    aiUserCfg->aibnrEn = pstModuleDbgAttr->bEnableAiBnr[pstSubChnRes->u32MhalChnId] != 0;
    aiUserCfg->extraLine[0] = pstModuleDbgAttr->s32AibnrExtraBuf[0];
    aiUserCfg->extraLine[1] = (pstModuleDbgAttr->s32AibnrExtraBuf[0] + 3) / 4;
    aiUserCfg->extraLine[2] = pstModuleDbgAttr->s32AibnrExtraBuf[1];
    if (pstModuleDbgAttr->s32UserChnCount <= 1)
    {
        return 0;
    }
    s32EnableCount = 0;
    bSameResolution = 1;
    maxWidth = 0;
    maxAiWidth = 0;
    maxAiHeight = 0;
    lcm = 1;
    hdrLcm = 1;
    for (chn = 0; chn < pstModuleDbgAttr->s32UserChnCount; chn++)
    {
        width[chn] = pstModuleDbgAttr->s32Resolution[chn][0];
        height[chn] = pstModuleDbgAttr->s32Resolution[chn][1];
        fps[chn] = pstModuleDbgAttr->s32Resolution[chn][2];
        s32EnableCount += pstModuleDbgAttr->bEnableAiBnr[chn];
        maxWidth = IQ_MAX(maxWidth, width[chn]);
        if (pstModuleDbgAttr->bEnableAiBnr[chn])
        {
            maxAiWidth = IQ_MAX(maxAiWidth, width[chn]);
            maxAiHeight = IQ_MAX(maxAiHeight, height[chn]);
        }
        lcm = _MI_ISP_IMPL_CalLcm(lcm, width[chn]);
        hdrLcm = _MI_ISP_IMPL_CalLcm(lcm, (width[chn] + 3) / 4);
        for (chn1 = chn + 1; chn1 < pstModuleDbgAttr->s32UserChnCount; chn1++)
        {
            if (width[chn] != pstModuleDbgAttr->s32Resolution[chn1][0] || height[chn] != pstModuleDbgAttr->s32Resolution[chn1][1] || fps[chn] != pstModuleDbgAttr->s32Resolution[chn1][2])
            {
                bSameResolution = 0;
            }
        }
    }
    if (s32EnableCount == 0 || (s32EnableCount == 1 && bSameResolution))
    {
        return 0;
    }
    aiUserCfg->width = width[pstSubChnRes->u32MhalChnId];
    aiUserCfg->height = height[pstSubChnRes->u32MhalChnId];
    aiUserCfg->fps = fps[pstSubChnRes->u32MhalChnId];
    if (s32EnableCount != 1)
    {
        maxAiWidth = maxWidth;
        if (s32EnableCount > 1)
        {
            aiUserCfg->maxLineSize[0] = (maxWidth + 15) / 16;
            aiUserCfg->maxLineSize[1] = ((maxWidth + 3) / 4 + 15) / 16;
            aiUserCfg->maxLineSize[2] = (maxWidth + 15) / 16;
        }
    }
    aiUserCfg->maxBufSize[0] = _MI_ISP_IMPL_CalMaxBufSize(maxAiWidth, (((maxAiHeight >> 1) + 47) >> 4) * 48 + (64 - maxAiHeight / 2), aiUserCfg->maxBufSize[0], lcm);
    aiUserCfg->maxBufSize[1] = _MI_ISP_IMPL_CalMaxBufSize((maxAiWidth + 3) / 4, ((maxAiHeight + 3) / 8 + 47) / 16 * 48 + (16 - (maxAiHeight + 3) / 8), aiUserCfg->maxBufSize[1], hdrLcm);
    aiUserCfg->maxBufSize[2] = _MI_ISP_IMPL_CalMaxBufSize(maxAiWidth, maxAiHeight + 16, aiUserCfg->maxBufSize[2], lcm);
    DBG_INFO(543, "aibnr=%d, lcm=%d, line=%d, buf=%d\n", aiUserCfg->aibnrEn, lcm, aiUserCfg->maxLineSize[0], aiUserCfg->maxBufSize[0]);
    return 0;
}

static MI_S32 _MI_ISP_IMPL_SetChnInitParam(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_PORT portId;
    MI_ISP_CHANNEL u32IspChnId;
    MI_ISP_IMPL_PassId_e ePassId;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_ISP_IMPL_HWOutPortDbgAttr_t *pstHWOutPortDbgAttr;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;

    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstChnRes->devId];
    pstChnRes->u32SkipPass = 3;
    pstChnRes->eFirstPass = E_MI_ISP_PRE_PASSID;
    pstChnRes->eLastPass = E_MI_ISP_POST_PASSID;
    if (pstDevDbgAttr->au8SensorPadMap[pstChnRes->chnId][0] != 0 || pstDevDbgAttr->au8SensorPadMap[pstChnRes->chnId][1] != 0)
    {
        CamOsMemcpy(pstChnRes->u8SensorPadMap, pstDevDbgAttr->au8SensorPadMap[pstChnRes->chnId], sizeof(pstChnRes->u8SensorPadMap));
    }
    if (pstChnRes->chnId == pstDevDbgAttr->u32ChnDbgLv[pstChnRes->chnId][0])
    {
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstDevDbgAttr->u32ChnDbgLv[pstChnRes->chnId][1]);
        pstPassCommonRes->stPassDbgInfo.u32Dbglev = pstDevDbgAttr->u32ChnDbgLv[pstChnRes->chnId][2];
    }
    CamOsMemset(pstChnRes->stInPortRes, 0, sizeof(pstChnRes->stInPortRes));
    _MI_ISP_IMPL_MapChnInportToPassPortId(pstChnRes, 0, pstChnRes->eFirstPass, 0);
    for (portId = 0; portId < 2; portId++)
    {
        CamOsMemset(&pstChnRes->stOutPortRes[portId], 0, sizeof(MI_ISP_IMPL_PortRes_t));
        _MI_ISP_IMPL_MapChnOutportToPassPortId(pstChnRes, portId, portId);
    }
    for (u32IspChnId = 0; u32IspChnId < pstChnRes->u32TotalMultiChnNum; u32IspChnId++)
    {
        pstSubChnRes = &pstChnRes->stSubChnRes[u32IspChnId];
        pstSubChnRes->u32SubChnId = u32IspChnId;
        pstSubChnRes->ispCfg.inCfg.format = E_ISP_PIXEL_FRAME_FORMAT_MAX;
        _MI_ISP_IMPL_SetChnRingUserData(pstSubChnRes);
    }
    for (ePassId = E_MI_ISP_PRE_PASSID; ePassId < E_MI_ISP_PASS_MAXNUM; ePassId++)
    {
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        CamOsAtomicSet(&pstPassCommonRes->stAtomTask, 0);
        pstPassCommonRes->ePassId = ePassId;
        pstPassCommonRes->stPassDbgInfo.bDumpPort = 255;
        pstPassCommonRes->chnId = pstChnRes->chnId;
        pstPassCommonRes->devId = pstChnRes->devId;
        pstPassCommonRes->u8InitAtomValue = pstDevDbgAttr->au8ChnMaxEnqTasks[pstChnRes->chnId];
        pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
        pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
        for (portId = 0; portId < 2; portId++)
        {
            pstHWOutPortDbgAttr = &pstModuleDbgAttr->stHWOutPortDbgAttr[portId];
            pstPassCommonRes->stOutputPortRes[portId].stBindSetting.u16BindMode = portId == 0 ? 0 : E_MI_SYS_BIND_TYPE_FRAME_BASE;
            pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
            pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.bCrcCheck = pstHWOutPortDbgAttr->bCrcCheck;
            pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.u32BaseFrameIdx = pstHWOutPortDbgAttr->u32BaseFrameIdx;
            pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.u32MetaDataTypeMask = pstDevDbgAttr->au8ChnMetaDataTypeMask[pstChnRes->chnId];
        }
        if (ePassId == pstChnRes->eLastPass)
        {
            pstPassCommonRes->u32NeedDropFrameCnt = pstModuleDbgAttr->u32DefaultDropNum;
        }
        else
        {
            pstPassCommonRes->stOutputPortRes[0].bEnable = 1;
        }
    }
    pstChnRes->u8RertyFirstFrame = pstDevDbgAttr->au8RetryFirstFrame[pstChnRes->chnId];
    return 0;
}

MI_S32 MI_ISP_IMPL_CreateChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MI_ISP_DEV u32MhalDevId;
    MI_U8 u8SensorId;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr;
    MI_ISP_IMPL_DevRes_t *pstDevRes;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_ChnRes_t *pstSubDevChnRes;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_S32 s32Ret;
    MI_SYS_FrameBufExtraConfig_t stIspInputAlign;
    MI_U32 u32SensorBindId;
    MI_U32 u32PlaneIndex;
    MI_U32 u32MhalChnId;
    MI_U32 eIspChGroup;
    MI_U32 u32InstanceNum;

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    pstSubChnRes = NULL;
    eIspChGroup = 255;
    u32InstanceNum = 0;
    if (pstChAttr == NULL)
    {
        DBG_ERR(1711, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(1713, "Dev%d, chn%d, sensorbindid %d, sync3a %d, ispinit version %d, size %d \n", devId, chnId, pstChAttr->u32SensorBindId, pstChAttr->u32Sync3AType, pstChAttr->stIspCustIqParam.stVersion.u32Revision, pstChAttr->stIspCustIqParam.stVersion.u32Size);
    s32Ret = MI_ISP_CHECK_ChnAttr(devId, chnId, pstChAttr);
    if (s32Ret != 0)
    {
        if (s32Ret != MI_ERR_ISP_EXIST)
        {
            DBG_ERR(1721, "Dev %d, chn %d, check chnattr fail \n", devId, chnId);
            return MI_ERR_ISP_NOT_SUPPORT;
        }
        DBG_EXIT_OK(1728, "");
        return 0;
    }
    s32Ret = _MI_ISP_IMPL_AllocChannelMem(devId, chnId);
    if (s32Ret != 0)
    {
        _MI_ISP_IMPL_FreeChannelMem(devId, chnId);
        return s32Ret;
    }
    pstMainChnRes = pstDevRes->pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    pstMainChnRes->u32SnrFlag = pstChAttr->u32SensorBindId & 0x80000000;
    u32SensorBindId = (u8)pstChAttr->u32SensorBindId;
    MI_ISP_PASS_AllotPlaneIndex(pstDevRes, chnId, u32SensorBindId);
    CamOsPrintf("chn%d, sub channel num %d \n", chnId, pstMainChnRes->u32MultidevTotalPlanenum);
    if (pstMainChnRes->u32MultidevTotalPlanenum > 1 || pstChAttr->u32Sync3AType != 0)
    {
        if (DRV_ISP_Sync3aGetFreeGroup(pstChAttr->u32Sync3AType, &eIspChGroup) != 0)
        {
            DBG_ERR(1766, "Dev%d chn%d, plane num %d,sync3aType %d, eIspChGroup %d, not enough use \n", devId, chnId, pstMainChnRes->u32MultidevTotalPlanenum, pstChAttr->u32Sync3AType, eIspChGroup);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto exit;
        }
    }
    u8SensorId = 8;
    CamOsPrintf("isp chn%d, multi channel num %d \n", chnId, pstMainChnRes->u32TotalMultiChnNum);
    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        if (MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes) != 0)
        {
            DBG_ERR(1782, "dev %u, chn %u u32PlaneIndex %u,  FindSucChnResFromPlaneIndex failed\n", devId, chnId, u32PlaneIndex);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto exit;
        }
        u32MhalChnId = 0;
        u32MhalDevId = pstDevRes->devId;
        _MI_ISP_IMPL_SetSubChnSensorId(&u8SensorId, u32SensorBindId, &pstSubChnRes->eSensorBindId);
        _MI_ISP_IMPL_GetMhalChnId(pstDevRes->devId, chnId, pstSubChnRes->eSensorBindId, &u32MhalChnId);
        pstSubChnRes->u32PlaneIndex = u32PlaneIndex;
        pstSubChnRes->u32PlaneIndexShift = u32PlaneIndex;
        pstSubChnRes->u32MhalDevId = u32MhalDevId;
        pstSubChnRes->u32MhalChnId = u32MhalChnId;
        CamOsMemset(&pstSubChnRes->ispCfg, 0, sizeof(ISP_ChnConfig_t));
        if (pstMainChnRes->u32SnrFlag & 0x80000000)
        {
            pstSubChnRes->ispCfg.snrCfg.bindId = -1;
            pstSubChnRes->ispCfg.snrCfg.snrFlag = 0x80000000;
        }
        else
        {
            pstSubChnRes->ispCfg.snrCfg.bindId = pstSubChnRes->eSensorBindId - 1;
            pstSubChnRes->ispCfg.snrCfg.snrFlag = 0;
        }
        pstSubChnRes->ispCfg.groupId = eIspChGroup;
        if (DRV_ISP_CreateInstance(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg) != 0)
        {
            DBG_ERR(1824, "Dev %d, chn %d u32SnrFlag %u, CreateMhalInstance fail \n", u32MhalDevId, u32MhalChnId, pstMainChnRes->u32SnrFlag);
            g_stIspModRes.stDevRes[pstDevRes->devId].stMhalIspChnRes[u32MhalChnId].bUsed = 0;
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto exit;
        }
        u32InstanceNum++;
        if (pstChAttr->stIspCustIqParam.stVersion.u32Size != 0)
        {
            pstModuleDbgAttr->u32DefaultDropNum = 0;
        }
    }
    pstSubDevChnRes = pstDevRes->pstChnRes[chnId];
    CamOsMemcpy(&pstSubDevChnRes->stIspChnAttr, pstChAttr, sizeof(MI_ISP_ChannelAttr_t));
    pstDevRes->u8CreateChnlNum++;
    pstSubDevChnRes->bCreate = 1;
    _MI_ISP_IMPL_SetChnInitParam(pstSubDevChnRes);
    CamOsMemset(&stIspInputAlign, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    stIspInputAlign.u16BufHAlignment = 16;
    stIspInputAlign.u16BufVAlignment = 2;
    stIspInputAlign.u16BufChromaAlignment = 1;
    stIspInputAlign.bClearPadding = 0;
    g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, chnId, E_MI_ISP_PRE_PASSID, 0, &stIspInputAlign);
    g_miSysInternalApis.mi_sys_SetMaxEnqueueTasks(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID, chnId, pstModuleDbgAttr->stDevDbgAttr[devId].au8ChnMaxEnqTasks[chnId]);
    DBG_EXIT_OK(1856, "");
exit:
    if (s32Ret != 0)
    {
        for (u32PlaneIndex = 0; u32PlaneIndex < u32InstanceNum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
            g_miSysInternalApis.mi_sys_PmTryWake(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
            DRV_ISP_DestroyInstance(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId);
            g_miSysInternalApis.mi_sys_PmTrySleep(pstDevRes->hMiDev, E_MI_ISP_PRE_PASSID);
            pstDevRes->stMhalIspChnRes[pstSubChnRes->u32MhalChnId].bUsed = 0;
        }
    }
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    if (s32Ret != 0)
    {
        _MI_ISP_IMPL_FreeChannelMem(devId, chnId);
    }
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_DestroyChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_BOOL bForce)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_S32 s32Ret;
    MI_ISP_IMPL_ChnRes_t *pstSubDevChnRes;
    MI_U32 u32PlaneIndex;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_ISP_PORT portId;
    MI_SYS_ChnPort_t stSrcChnPort;

    pstSubDevChnRes = NULL;
    DBG_ENTER(1882, "dev %d, chn %d destroy \n", devId, chnId);
    s32Ret = MI_ISP_CHECK_DevChnCreate(devId, chnId);
    if (s32Ret != 0)
    {
        DBG_ERR(1886, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    if (bForce == 1)
    {
        for (portId = 0; portId < 2; portId++)
        {
            if (pstMainChnRes->stOutPortRes[portId].bEnable == 1)
            {
                stSrcChnPort.eModId = E_MI_MODULE_ID_ISP;
                stSrcChnPort.u32DevId = devId;
                stSrcChnPort.u32ChnId = chnId;
                stSrcChnPort.u32PortId = portId;
                g_miSysInternalApis.mi_sys_UnBindChnPort(&stSrcChnPort, NULL);
                MI_ISP_IMPL_DisableOutputPort(devId, chnId, portId);
            }
        }
        if (pstMainChnRes->bStart == 1)
        {
            MI_ISP_IMPL_StopChannel(devId, chnId);
        }
    }
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (pstMainChnRes->bStart == 1)
    {
        DBG_ERR(1920, "dev %d chnid %d bstart %d,Please Stop Channel First\n", devId, chnId, pstMainChnRes->bStart);
    }
    else
    {
        s32Ret = MI_ISP_CHECK_AllOutputUnbind(pstMainChnRes);
        if (s32Ret == 0)
        {
            s32Ret = 0;
            for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
            {
                pstSubChnRes = NULL;
                MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
                if (pstSubChnRes->ispCfg.inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE)
                {
                    MI_ISP_IMPL_VifInputMaskRealtime(devId, 1);
                }
                g_miSysInternalApis.mi_sys_PmTryWake(g_stIspModRes.stDevRes[devId].hMiDev, 0);
                s32Ret = DRV_ISP_DestroyInstance(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId);
                if (s32Ret != 0)
                {
                    DBG_ERR(1954, "Dev %d, chn %d, DRV_ISP_DestroyInstance fail\n", pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId);
                }
                g_miSysInternalApis.mi_sys_PmTrySleep(g_stIspModRes.stDevRes[devId].hMiDev, 0);
                g_stIspModRes.stDevRes[devId].stMhalIspChnRes[pstSubChnRes->u32MhalChnId].bUsed = 0;
            }
            pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
            pstSubDevChnRes = pstMainChnRes;
            if (pstMainChnRes->stZoomInfo.pVirZoomTable != NULL)
            {
                ISP_SYS_MemRelease(&pstMainChnRes->stZoomInfo.pVirZoomTable);
                pstMainChnRes->stZoomInfo.pVirZoomTable = NULL;
            }
            CamOsMemset(pstSubDevChnRes, 0, sizeof(MI_ISP_IMPL_ChnRes_t));
            ISP_SYS_MemRelease(&pstSubDevChnRes);
            g_stIspModRes.stDevRes[devId].pstChnRes[chnId] = NULL;
            g_stIspModRes.stDevRes[devId].u8CreateChnlNum += 255;
            DBG_EXIT_OK(1975, "");
            CamOsRwsemUpWrite(g_stIspModRes.stDevRes[devId].pstIspChnnRwMutex[chnId]);
            return s32Ret;
        }
        DBG_ERR(1927, "Dev %d, chn %d, not unbind output, please unbind output first \n", devId, chnId);
    }
    CamOsRwsemUpWrite(g_stIspModRes.stDevRes[devId].pstIspChnnRwMutex[chnId]);
    return MI_ERR_ISP_ILLEGAL_PARAM;
}

MI_S32 MI_ISP_IMPL_SetInputPortCrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_S32 s32Ret;
    MI_U32 u8PassId;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;

    if (pstCropInfo == NULL)
    {
        DBG_ERR(1991, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(1992, "dev %d, chn %d, inputcrop(%d,%d,%d,%d) \n", devId, chnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);
    s32Ret = MI_ISP_CHECK_DevChnCreate(devId, chnId);
    if (s32Ret != 0)
    {
        DBG_ERR(1997, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (pstCropInfo->u16Width == 0)
    {
        if (pstCropInfo->u16Height == 0)
        {
            CamOsPrintf("Dev%d, chn%d, crop(%d,%d,%d %d), internal adaptation \n", devId, chnId, pstCropInfo->u16X, pstCropInfo->u16Y, 0, 0);
            DBG_EXIT_OK(2040, "\n");
            MI_ISP_IMPL_UnLockChn(pstMainChnRes);
            return 0;
        }
    }
    else if (pstCropInfo->u16Height != 0)
    {
        for (u8PassId = E_MI_ISP_PRE_PASSID; u8PassId != E_MI_ISP_PASS_MAXNUM; u8PassId++)
        {
            pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstMainChnRes, u8PassId);
            if (MI_ISP_CHECK_SupportInputCrop(pstPassCommonRes) == 0)
            {
                DBG_ERR(2014, "input crop use passid %d, not support input crop \n", u8PassId);
                MI_ISP_IMPL_UnLockChn(pstMainChnRes);
                return MI_ERR_ISP_NOT_SUPPORT;
            }
            pstPassCommonRes->stInputPortRes[0].stOrgInputRect.u16X = (pstCropInfo->u16X + 1) & 0xfffe;
            pstPassCommonRes->stInputPortRes[0].stOrgInputRect.u16Y = (pstCropInfo->u16Y + 1) & 0xfffe;
            pstPassCommonRes->stInputPortRes[0].stOrgInputRect.u16Width = pstCropInfo->u16Width & 0xfffe;
            pstPassCommonRes->stInputPortRes[0].bUserSetInputCrop = 1;
            pstPassCommonRes->stInputPortRes[0].stOrgInputRect.u16Height = pstCropInfo->u16Height & 0xfffe;
        }
        DBG_EXIT_OK(2040, "\n");
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);
        return 0;
    }
    DBG_ERR(2034, "Dev%d, chn%d, crop(%d,%d,%d %d), invalid size \n", devId, chnId, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return MI_ERR_ISP_ILLEGAL_PARAM;
}

MI_S32 MI_ISP_IMPL_GetInputPortCrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;

    if (pstCropInfo == NULL)
    {
        DBG_ERR(2055, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(2056, "dev %d, chn %d\n", devId, chnId);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2060, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    CamOsMemcpy(pstCropInfo, &pstMainChnRes->stIspPrePassRes.stPassCommonRes.stInputPortRes[0].stOrgInputRect, sizeof(MI_SYS_WindowRect_t));
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    DBG_EXIT_OK(2077, "get inputcrop(%d,%d,%d,%d)\n", pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);
    return 0;
}

MI_S32 MI_ISP_IMPL_SetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_U32 u32PlaneIndex;
    MI_U8 devInitAtom;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_ISP_IMPL_DevRes_t *pDevRes;

    pDevRes = &g_stIspModRes.stDevRes[devId];
    pstSubChnRes = NULL;
    if (pstChnParam == NULL)
    {
        DBG_ERR(2093, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(2094, "dev %d, chn %d, hdr %d, 3dnr %d, mirror %d, flip %d, rot %d, bY2b %d, HDRFusionType %d, HDRExposureMask %d, bLdcEnable %d \n", devId, chnId, pstChnParam->eHDRType, pstChnParam->e3DNRLevel, pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot, pstChnParam->bY2bEnable, pstChnParam->eHDRFusionType, pstChnParam->u16HDRExposureMask, pstChnParam->bLdcEnable);
    s32Ret = MI_ISP_CHECK_DevChnCreate(devId, chnId);
    if (s32Ret != 0)
    {
        DBG_ERR(2103, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    s32Ret = MI_ISP_CHECK_ChnParamValid(devId, chnId, pstChnParam);
    if (s32Ret != 0)
    {
        DBG_ERR(2110, "dev %d chnid %d, param invaild\n", devId, chnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstMainChnRes = pDevRes->pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (pstMainChnRes->bStart == 1)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(2120, "dev %d chnid %d, need stopchannel before SetChnParm \n", devId, chnId);
    }
    else
    {
        if (pstChnParam->eHDRType == E_MI_ISP_HDR_TYPE_OFF)
        {
            devInitAtom = 2;
        }
        else
        {
            devInitAtom = 3;
        }
        pDevRes->u8DevInitAtom = devInitAtom;
        pDevRes->u8DevPassInitAtom[0] = 2;
        pDevRes->u8DevPassInitAtom[1] = 2;
        pDevRes->u8DevPassInitAtom[2] = 2;
        for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
            CamOsMemcpy(&pstSubChnRes->stOrgIspChnParam, pstChnParam, sizeof(MI_ISP_ChnParam_t));
        }
        DBG_EXIT_OK(2206, "\n");
        s32Ret = 0;
    }
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;

    if (pstChnParam == NULL)
    {
        DBG_ERR(2221, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(2222, "dev %d, chn %d\n", devId, chnId);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2226, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    CamOsMemcpy(pstChnParam, &pstMainChnRes->stSubChnRes[0].stOrgIspChnParam, sizeof(MI_ISP_ChnParam_t));
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    DBG_EXIT_OK(2238, "get chnparam hdr %d, 3dnr %d, mirror %d, flip %d, rot %d\n", pstChnParam->eHDRType, pstChnParam->e3DNRLevel, pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot);
    return 0;
}

MI_S32 MI_ISP_IMPL_SetInsideLdcParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_LdcAttr_t stLdcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_U32 u32PlaneIndex;

    s32Ret = MI_ISP_CHECK_DevChnCreate(devId, chnId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2253, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (pstMainChnRes->bStart == TRUE)
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(2269, "dev %d chnid %d, need stopchannel before SetChnParm \n", devId, chnId);
    }
    else
    {
        for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
            CamOsMemcpy(&pstSubChnRes->ispCfg.ldcCfg.ldcAttr, &stLdcParam, sizeof(MI_ISP_LdcAttr_t));
            DRV_ISP_LdcConfig(devId, chnId, pstSubChnRes->ispCfg.ldcCfg.ldcAttr);
        }
    }
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

static MI_BOOL _MI_ISP_IMPL_WaitRunMode(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_U32 u32PlaneIndex;

    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
        if (DRV_ISP_GetRunMode(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId) == 1)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static MI_BOOL _MI_ISP_IMPL_WaitFrameDone(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_U8 ePassId;

    for (ePassId = E_MI_ISP_PRE_PASSID; ePassId < E_MI_ISP_PASS_MAXNUM; ePassId++)
    {
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) != 0)
        {
            return FALSE;
        }
    }
    return TRUE;
}

static MI_BOOL _MI_ISP_IMPL_WaitAiDone(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_U32 u32PlaneIndex;

    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
        if (DRV_ISP_AiGetIpuStatus(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId) == 0)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static MI_S32 _MI_ISP_IMPL_WaitAiOff(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_BOOL isAibnr, MI_BOOL isRing, MI_BOOL isMulti, MI_BOOL isAov)
{
    int count = 100;
    MI_BOOL waitDone = FALSE;
    MI_U64 time[2];
    CamOsTimespec_t stTime1;

    CamOsGetMonotonicTime(&stTime1);
    time[0] = stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_WAIT_AI_OFF))
    {
        ISP_INF(2373, "[chn=%d]aibnr=%d, ring=%d, multi=%d, aov=%d\n", pstChnRes->chnId, isAibnr, isRing, isMulti, isAov);
    }
    while (count--)
    {
        if (!pstChnRes->bCreate || !pstChnRes->bStart)
        {
            waitDone = TRUE;
            break;
        }
        if (isAibnr && isRing && !isMulti && !isAov)
        {
            waitDone = _MI_ISP_IMPL_WaitRunMode(pstChnRes);
        }
        else if (isAov)
        {
            waitDone = _MI_ISP_IMPL_WaitFrameDone(pstChnRes);
        }
        else
        {
            waitDone = _MI_ISP_IMPL_WaitAiDone(pstChnRes);
        }
        if (waitDone)
        {
            break;
        }
        CamOsMsSleep(10);
    }
    CamOsGetMonotonicTime(&stTime1);
    time[1] = stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_WAIT_AI_OFF))
    {
        ISP_INF(2415, "[chn=%d]wait ai off: %llu(us), count %d\n", pstChnRes->chnId, time[1] - time[0], count);
    }
    if (count <= 0 && !waitDone)
    {
        DBG_WRN(2419, "[chn=%d]wait ai off timeout: %llu(us)\n", pstChnRes->chnId, time[1] - time[0]);
    }
    return waitDone ? MI_SUCCESS : MI_ERR_ISP_NOT_SUPPORT;
}

MI_S32 MI_ISP_IMPL_SetAiBnrAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiBnrAttr_t stAiParam)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_U32 u32PlaneIndex;
    MI_ISP_AiBnrAttr_t *pstAiBnrAttr = &stAiParam.aiBnrAttr;
    MI_BOOL bAibnrOntoOff = 0;
    MI_BOOL isMulti = 0;
    MI_BOOL isAov = 0;
    MI_ISP_CHANNEL chn;
    MI_U32 snrPmStatus = 0;

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2441, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (pstAiBnrAttr->eAiSourceType != E_MI_ISP_AI_BNR_SOURCE_TYPE_NONE && !MI_ISP_CHECK_AiOpenSupport(pstDevRes->u16AiStatus, E_ISP_AI_TYPE_AIBNR))
    {
        DBG_ERR(2450, "cannot run %d different AI features simultaneously. Please disable one before starting the other.\n", 2);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = pstDevRes->pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_SET_AIBNR))
    {
        ISP_INF(2460, "dev %d, chn %d, aibnrtype: %d, modelid: 0x%x --> 0x%x\n", devId, chnId, pstAiBnrAttr->eAiSourceType, pstMainChnRes->u32CurModelId, pstAiBnrAttr->u32ModelId);
    }
    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
        if (pstSubChnRes->ispCfg.aiCfg.aiBnrType != (ISP_AiBnrSourceType_e)pstAiBnrAttr->eAiSourceType || pstMainChnRes->u32CurModelId != pstAiBnrAttr->u32ModelId)
        {
            pstMainChnRes->u32CurModelId = pstAiBnrAttr->u32ModelId;
            CamOsMemcpy(pstMainChnRes->u32ModelParam, stAiParam.aiBnrModelParams, sizeof(stAiParam.aiBnrModelParams));
            pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.aiBnrOB = stAiParam.aiBnrModelParams[2];
            pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.ipuChnId = pstAiBnrAttr->u32ModelId & 0xff;
            pstSubChnRes->ispCfg.aiCfg.aiBnrNeedUpdate = !pstMainChnRes->bStart || !pstSubChnRes->ispCfg.aiCfg.aiBnrRing;
            isAov = pstSubChnRes->bAovLastFrame;
            if (DRV_ISP_IsSensorBindValid(pstSubChnRes->ispCfg.snrCfg.bindId))
            {
                DRV_ISP_SensorGetPmStatus(pstSubChnRes->ispCfg.snrCfg.bindId, &snrPmStatus);
                isAov = isAov && snrPmStatus;
            }
            if (pstSubChnRes->ispCfg.aiCfg.aiBnrType != E_ISP_AI_BNR_SOURCE_TYPE_NONE && pstAiBnrAttr->eAiSourceType == E_MI_ISP_AI_BNR_SOURCE_TYPE_NONE)
            {
                bAibnrOntoOff = 1;
                pstSubChnRes->ispCfg.aiCfg.aiBnrNeedUpdate |= pstSubChnRes->bAovLastFrame != 0;
            }
            pstSubChnRes->ispCfg.aiCfg.aiBnrType = pstAiBnrAttr->eAiSourceType;
            pstSubChnRes->ispCfg.aiCfg.aiBnrBufMethod = E_ISP_AI_BNR_BUF_METHOD_NONE;
            pstMainChnRes->bIsNeedKeepSysBuffer = 0;
            DBG_INFO(2496, "modelId: 0x%x isomin:%d isomax: %d ob: %d\n", pstMainChnRes->u32CurModelId, pstMainChnRes->u32ModelParam[0], pstMainChnRes->u32ModelParam[1], pstMainChnRes->u32ModelParam[2]);
            if (pstSubChnRes->ispCfg.aiCfg.aiBnrType != E_ISP_AI_BNR_SOURCE_TYPE_NONE)
            {
                pstSubChnRes->ispCfg.aiCfg.aiBnrRing = pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.chnDesc.isRingMode != 0;
                pstSubChnRes->ispCfg.aiCfg.aiBnrBufMethod = E_ISP_AI_BNR_BUF_METHOD_3;
                if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_SET_AIBNR))
                {
                    ISP_INF(2505, "dev %d, chn %d, aibnrtype: %d, ring: %d\n", devId, chnId, pstAiBnrAttr->eAiSourceType, pstSubChnRes->ispCfg.aiCfg.aiBnrRing);
                }
                if (pstSubChnRes->ispCfg.aiCfg.aiBnrType == E_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG)
                {
                    pstMainChnRes->bIsNeedKeepSysBuffer = 1;
                }
            }
            else if (!pstMainChnRes->bStart)
            {
                pstMainChnRes->u32SkipPass = 3;
            }
        }
        else
        {
            DBG_WRN(2520, "aibnr source %d --> %d , model id 0x%x --> 0x%x\n", pstSubChnRes->ispCfg.aiCfg.aiBnrType, pstAiBnrAttr->eAiSourceType, pstMainChnRes->u32CurModelId, pstAiBnrAttr->u32ModelId);
        }
    }
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    for (chn = 0; chn < 4; chn++)
    {
        MI_ISP_IMPL_ChnRes_t *pstChn = pstDevRes->pstChnRes[chn];

        if (pstChn != NULL)
        {
            MI_ISP_IMPL_LockChn(pstChn);
            if (chn != chnId && pstChn->bCreate && pstChn->bStart && pstChn->stSubChnRes[0].ispCfg.aiCfg.aiBnrType != E_ISP_AI_BNR_SOURCE_TYPE_NONE)
            {
                isMulti = 1;
            }
            MI_ISP_IMPL_UnLockChn(pstChn);
        }
    }
    if (bAibnrOntoOff)
    {
        _MI_ISP_IMPL_WaitAiOff(pstMainChnRes, 1, pstSubChnRes->ispCfg.aiCfg.aiBnrRing, isMulti, isAov);
    }
    if (pstAiBnrAttr->eAiSourceType != E_MI_ISP_AI_BNR_SOURCE_TYPE_NONE)
    {
        pstDevRes->u16AiStatus[0] |= 1 << chnId;
    }
    else
    {
        pstDevRes->u16AiStatus[0] &= ~(1 << chnId);
    }
    DBG_EXIT_OK(2559, "\n");
    return 0;
}

MI_S32 MI_ISP_IMPL_GetAiBnrAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiBnrAttr_t *pstAiParam)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;

    if (pstAiParam == NULL)
    {
        DBG_ERR(2571, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(2572, "dev %d, chn %d\n", devId, chnId);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2575, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    pstAiParam->aiBnrAttr.eAiSourceType = pstMainChnRes->stSubChnRes[0].ispCfg.aiCfg.aiBnrType;
    pstAiParam->aiBnrAttr.u32ModelId = pstMainChnRes->u32CurModelId;
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    DBG_EXIT_OK(2588, "get aiparam type: %d modelid 0x%x\n", pstAiParam->aiBnrAttr.eAiSourceType, pstAiParam->aiBnrAttr.u32ModelId);
    return 0;
}

MI_S32 MI_ISP_IMPL_SetAiBnrExtAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiDesc_t stAiDesc)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_U32 u32PlaneIndex;
    MI_U32 i;

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2603, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    DBG_ENTER(2611, "dev %d, chn %d\n", devId, chnId);
    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
        pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.chnDesc.aiIspType = stAiDesc.ChnDesc.u32AiispType;
        pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.chnDesc.aiIspTrainingMethod = stAiDesc.ChnDesc.u32AiispTrainingMethod;
        pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.chnDesc.isRingMode = stAiDesc.ChnDesc.u32RingMode;
        pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.inOutDesc.inCount = stAiDesc.InOutDesc.u32InputTensorCount;
        pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.inOutDesc.outCount = stAiDesc.InOutDesc.u32OutputTensorCount;
        pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.inOutDesc.isSharedBuf = stAiDesc.InOutDesc.s32IsSharedBuf;
        pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.inOutDesc.eCtrlParamFormat = stAiDesc.InOutDesc.u32ctrlParamFormat;
        pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.inOutDesc.ctrlParamNum = stAiDesc.InOutDesc.u32ctrlParamNum;
        for (i = 0; i < stAiDesc.InOutDesc.u32InputTensorCount + stAiDesc.InOutDesc.u32OutputTensorCount; i++)
        {
            pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.inOutDesc.desc[i].alignBufSize = stAiDesc.InOutDesc.stTensorDescs[i].u32AlignedBufSize;
        }
    }
    DBG_EXIT_OK(2634, "\n");
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return 0;
}

MI_S32 MI_ISP_IMPL_GetAiBnrExtAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiDesc_t *pstAiDesc)
{
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2646, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    return 0;
}

MI_S32 MI_ISP_IMPL_SetAiWdrAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_AiWdrAttr_t stAiParam)
{
    MI_U32 chn;
    MI_BOOL isAov;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_U32 u32PlaneIndex;
    MI_BOOL isMulti;
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_BOOL bAiWdrOntoOff;
    u32 aiWdrType;
    MI_U32 snrPmStatus;
    MI_ISP_IMPL_DevRes_t *pstDevRes;

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    aiWdrType = stAiParam.u32AiWdrType;
    pstSubChnRes = NULL;
    snrPmStatus = 0;
    if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_SET_AIWDR))
    {
        ISP_INF(2667, "Dev %d, chn %d, type:%d\n", devId, chnId, aiWdrType);
    }
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2671, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (aiWdrType != 0 && !MI_ISP_CHECK_AiOpenSupport(pstDevRes->u16AiStatus, E_ISP_AI_TYPE_AIWDR))
    {
        DBG_ERR(2680, "cannot run %d different AI features simultaneously. Please disable one before starting the other.\n", 2);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    isAov = 0;
    pstMainChnRes = pstDevRes->pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    bAiWdrOntoOff = 0;
    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
        if (pstSubChnRes->ispCfg.aiCfg.aiWdrType != aiWdrType)
        {
            pstSubChnRes->ispCfg.aiCfg.aiWdrType = aiWdrType;
            pstSubChnRes->ispCfg.aiCfg.aiWdrNeedUpdate = true;
            isAov = pstSubChnRes->bAovLastFrame;
            if (DRV_ISP_IsSensorBindValid(pstSubChnRes->ispCfg.snrCfg.bindId))
            {
                DRV_ISP_SensorGetPmStatus(pstSubChnRes->ispCfg.snrCfg.bindId, &snrPmStatus);
                isAov = isAov && snrPmStatus;
            }
            if (aiWdrType == 0)
            {
                bAiWdrOntoOff = 1;
            }
        }
    }
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    isMulti = 0;
    for (chn = 0; chn < 4; chn++)
    {
        pstChn = pstDevRes->pstChnRes[chn];
        if (pstChn != NULL)
        {
            MI_ISP_IMPL_LockChn(pstChn);
            if (chnId != chn && pstChn->bCreate != 0 && pstChn->bStart != 0 && pstChn->stSubChnRes[0].ispCfg.aiCfg.aiWdrType != 0)
            {
                isMulti = 1;
            }
            MI_ISP_IMPL_UnLockChn(pstChn);
        }
    }
    if (bAiWdrOntoOff)
    {
        _MI_ISP_IMPL_WaitAiOff(pstMainChnRes, 0, 0, isMulti, isAov);
    }
    if (aiWdrType != 0)
    {
        pstDevRes->u16AiStatus[1] |= 1 << chnId;
    }
    else
    {
        pstDevRes->u16AiStatus[1] &= ~(1 << chnId);
    }
    DBG_EXIT_OK(2745, "\n");
    return 0;
}

MI_S32 MI_ISP_IMPL_GetAiWdrAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_AiWdrAttr_t *pstAiParam)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;

    if (pstAiParam == NULL)
    {
        DBG_ERR(2756, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(2757, "dev %d, chn %d\n", devId, chnId);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2760, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    pstAiParam->u32AiWdrType = pstMainChnRes->stSubChnRes[0].ispCfg.aiCfg.aiWdrType;
    pstAiParam->u32ModelId = pstMainChnRes->stSubChnRes[0].ispCfg.aiCfg.modelId;
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    DBG_EXIT_OK(2773, "get ai wdr type: %d modelid %d\n", pstAiParam->u32AiWdrType, pstAiParam->u32ModelId);
    return 0;
}

MI_S32 MI_ISP_IMPL_SetAiWdrExtAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiDesc_t stAiDesc, MI_ISP_IMPL_AiWdrinfo_t stAiWdrInfo)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_U32 u32PlaneIndex;
    MI_U32 i;

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2789, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    DBG_ENTER(2797, "dev %d, chn %d\n", devId, chnId);
    pstMainChnRes->stAiWdrInfo.u32IpuChnId = stAiWdrInfo.u32IpuChnId;
    pstMainChnRes->stAiWdrInfo.bIsLoadModel = stAiWdrInfo.bIsLoadModel;
    CamOsPrintf("[%s] ipuchn:%d load: %d\n", __FUNCTION__, stAiWdrInfo.u32IpuChnId, stAiWdrInfo.bIsLoadModel);
    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
        pstSubChnRes->ispCfg.aiCfg.aiWdrDesc.ipuChnId = stAiWdrInfo.u32IpuChnId;
        pstSubChnRes->ispCfg.aiCfg.aiWdrDesc.chnDesc.aiIspType = stAiDesc.ChnDesc.u32AiispType;
        pstSubChnRes->ispCfg.aiCfg.aiWdrDesc.chnDesc.aiIspTrainingMethod = stAiDesc.ChnDesc.u32AiispTrainingMethod;
        pstSubChnRes->ispCfg.aiCfg.aiWdrDesc.chnDesc.isRingMode = stAiDesc.ChnDesc.u32RingMode;
        CamOsPrintf("[%s] aiIspType: %d aiIspTrainingMethod: %d isRingMode: %d\n", __FUNCTION__, stAiDesc.ChnDesc.u32AiispType, stAiDesc.ChnDesc.u32AiispTrainingMethod, stAiDesc.ChnDesc.u32RingMode);
        pstSubChnRes->ispCfg.aiCfg.aiWdrDesc.inOutDesc.inCount = stAiDesc.InOutDesc.u32InputTensorCount;
        pstSubChnRes->ispCfg.aiCfg.aiWdrDesc.inOutDesc.outCount = stAiDesc.InOutDesc.u32OutputTensorCount;
        pstSubChnRes->ispCfg.aiCfg.aiWdrDesc.inOutDesc.isSharedBuf = stAiDesc.InOutDesc.s32IsSharedBuf;
        pstSubChnRes->ispCfg.aiCfg.aiWdrDesc.inOutDesc.eCtrlParamFormat = stAiDesc.InOutDesc.u32ctrlParamFormat;
        pstSubChnRes->ispCfg.aiCfg.aiBnrDesc.inOutDesc.ctrlParamNum = stAiDesc.InOutDesc.u32ctrlParamNum;
        for (i = 0; i < stAiDesc.InOutDesc.u32InputTensorCount + stAiDesc.InOutDesc.u32OutputTensorCount; i++)
        {
            pstSubChnRes->ispCfg.aiCfg.aiWdrDesc.inOutDesc.desc[i].alignBufSize = stAiDesc.InOutDesc.stTensorDescs[i].u32AlignedBufSize;
        }
    }
    DBG_EXIT_OK(2828, "\n");
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return 0;
}

MI_S32 MI_ISP_IMPL_GetAiWdrExtAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, mi_isp_AiDesc_t *pstAiDesc, MI_ISP_IMPL_AiWdrinfo_t *stAiWdrInfo)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    u8 isLoadModel;
    u32 ipuChnId;

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2842, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    ipuChnId = pstMainChnRes->stAiWdrInfo.u32IpuChnId;
    stAiWdrInfo->u32IpuChnId = ipuChnId;
    isLoadModel = pstMainChnRes->stAiWdrInfo.bIsLoadModel;
    stAiWdrInfo->bIsLoadModel = isLoadModel;
    CamOsPrintf("[%s] ipuchn:%d load: %d\n", "MI_ISP_IMPL_GetAiWdrExtAttr", ipuChnId, isLoadModel);
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return 0;
}

MI_S32 MI_ISP_IMPL_SetSubChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_SUB_CHANNEL subChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_U32 u32TransToSubChnId;

    u32TransToSubChnId = 0;
    if (pstChnParam == NULL)
    {
        DBG_ERR(2869, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(2870, "dev %d, chn %d, subChn %u, hdr %d, 3dnr %d, mirror %d, flip %d, rot %d, bY2b %d, bLdc %d\n", devId, chnId, subChnId, pstChnParam->eHDRType, pstChnParam->e3DNRLevel, pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot, pstChnParam->bY2bEnable, pstChnParam->bLdcEnable);
    if (MI_ISP_CHECK_SubDevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2876, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    s32Ret = MI_ISP_CHECK_ChnParamValid(devId, chnId, pstChnParam);
    if (s32Ret != 0)
    {
        DBG_ERR(2883, "dev %d chnid %d, param invaild\n", devId, chnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (subChnId > 7)
    {
        DBG_WRN(2889, "dev %d chnid %d, subChnId %u, sub channel not invaild\n", devId, chnId, subChnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[g_stIspModRes.stDevRes[devId].mainDevId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (pstMainChnRes->bStart == 1)
    {
        DBG_ERR(2901, "dev %d chnid %d, need stopchannel before SetChnParm \n", devId, chnId);
    }
    else
    {
        s32Ret = MI_ISP_TRANS_MhalChnIdToSubChnId(pstMainChnRes, devId, subChnId, &u32TransToSubChnId);
        if (s32Ret == 0)
        {
            CamOsMemcpy(&pstMainChnRes->stSubChnRes[u32TransToSubChnId].stOrgIspChnParam, pstChnParam, sizeof(MI_ISP_ChnParam_t));
            DBG_EXIT_OK(2917, "\n");
            MI_ISP_IMPL_UnLockChn(pstMainChnRes);
            return s32Ret;
        }
        DBG_ERR(2909, "dev %d chnid %d, subChnID %d, trans fail \n", devId, chnId, subChnId);
    }
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return MI_ERR_ISP_NOT_SUPPORT;
}

MI_S32 MI_ISP_IMPL_GetSubChnParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_SUB_CHANNEL subChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_U32 u32TransToSubChnId;

    u32TransToSubChnId = 0;
    if (pstChnParam == NULL)
    {
        DBG_ERR(2935, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(2936, "dev %d, chn %d, subChnId %u\n", devId, chnId, subChnId);
    if (MI_ISP_CHECK_SubDevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2940, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (subChnId > 7)
    {
        DBG_WRN(2947, "dev %d chnid %d, subChnId %u, sub channel not invaild\n", devId, chnId, subChnId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[g_stIspModRes.stDevRes[devId].mainDevId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    if (MI_ISP_TRANS_MhalChnIdToSubChnId(pstMainChnRes, devId, subChnId, &u32TransToSubChnId) != 0)
    {
        DBG_ERR(2961, "dev %d chnid %d, subChnID %d, trans fail \n", devId, chnId, subChnId);
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    CamOsMemcpy(pstChnParam, &pstMainChnRes->stSubChnRes[u32TransToSubChnId].stOrgIspChnParam, sizeof(MI_ISP_ChnParam_t));
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    DBG_EXIT_OK(2973, "get chnparam hdr %d, 3dnr %d, mirror %d, flip %d, rot %d\n", pstChnParam->eHDRType, pstChnParam->e3DNRLevel, pstChnParam->bMirror, pstChnParam->bFlip, pstChnParam->eRot);
    return 0;
}

MI_S32 MI_ISP_IMPL_StartChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_U32 u32PlaneIndex;
    int i;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_ISP_IMPL_DevRes_t *pDevRes;

    pDevRes = &g_stIspModRes.stDevRes[devId];
    pstSubChnRes = NULL;
    DBG_ENTER(2988, "dev %d, chn %d start\n", devId, chnId);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(2992, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = pDevRes->pstChnRes[chnId];
    if (pstMainChnRes->bIsNeedKeepSysBuffer != 0)
    {
        DBG_WRN(3001, "keep sys buffer~\n");
        g_miSysInternalApis.mi_sys_EnsureInportBkRefFifoDepth(pDevRes->hMiDev, chnId, 0, 0, 1);
    }
    if (pstMainChnRes->bStart == 0)
    {
        MI_ISP_IMPL_LockChn(pstMainChnRes);
        pstMainChnRes->bStart = 1;
        MI_ISP_PASS_SetEnqueueMsg(devId, chnId, pstMainChnRes->eFirstPass, 0);
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);
        for (i = 0; i < 3; i++)
        {
            if (g_miSysInternalApis.mi_sys_EnableOutputPort(pDevRes->hMiDev, chnId, (MI_U8)i, 0) != 0)
            {
                MI_SYS_PROC_BugOn(3014);
            }
            if (g_miSysInternalApis.mi_sys_EnableInputPort(pDevRes->hMiDev, chnId, (MI_U8)i, 0) != 0)
            {
                MI_SYS_PROC_BugOn(3015);
            }
        }
        if (g_miSysInternalApis.mi_sys_EnableChannel(pDevRes->hMiDev, chnId) != 0)
        {
            MI_SYS_PROC_BugOn(3018);
        }
    }
    else
    {
        DBG_WRN(3022, "Dev %d, chn %d have start \n", devId, chnId);
    }
    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes);
        pstSubChnRes->bDropNumUpdate = 1;
    }
    DBG_EXIT_OK(3031, "\n");
    return 0;
}

static void _MI_ISP_IMPL_CheckChnAllTaskDone(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_U8 ePassId;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_BOOL bHavePassNotDone = FALSE;

    for (ePassId = E_MI_ISP_PRE_PASSID; ePassId < E_MI_ISP_PASS_MAXNUM; ePassId++)
    {
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) != 0)
        {
            bHavePassNotDone = TRUE;
            g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, ePassId, -1, FALSE);
        }
    }
    if (bHavePassNotDone)
    {
        DBG_WRN(397, "dev%d, chn%d, atom not == 0.\n", pstDevRes->devId, pstChnRes->chnId);
        for (ePassId = E_MI_ISP_PRE_PASSID; ePassId < E_MI_ISP_PASS_MAXNUM; ePassId++)
        {
            pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
            DBG_WRN(401, "pass:%d, atom:%d\n", ePassId, CamOsAtomicRead(&pstPassCommonRes->stAtomTask));
        }
    }
}

MI_S32 MI_ISP_IMPL_StopChannel(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_DevRes_t *pstMainDevRes;
    MI_S32 s32Ret;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgParam = g_stIspModRes.pstModuleDbgAttr;
    MI_U64 u64Time[4] = {0};
    MI_U8 u8PassId;
    CamOsTimespec_t stTime1;

    DBG_ENTER(3044, "dev %d, chn %d stop\n", devId, chnId);
    CamOsGetMonotonicTime(&stTime1);
    u64Time[0] = stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(3049, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainDevRes = &g_stIspModRes.stDevRes[devId];
    pstMainChnRes = pstMainDevRes->pstChnRes[chnId];
    if (pstMainChnRes->bStart == TRUE)
    {
        MI_ISP_IMPL_LockChn(pstMainChnRes);
        if (pstModuleDbgParam->bFlushBuffer == FALSE)
        {
            MI_U32 u32SWDummyRegAddr;

            pstMainDevRes->pstCmdQInf->MHAL_CMDQ_CmdqResetEngine(pstMainDevRes->pstCmdQInf);
            u32SWDummyRegAddr = pstMainDevRes->pstCmdQInf->MHAL_CMDQ_CmdqGetSWDummyRegAddr(pstMainDevRes->pstCmdQInf);
            MHAL_CMDQ_GetApis()->mhal_cmdq_WriteRegCmdqMaskWithInt(pstMainDevRes->pstCmdQInf, u32SWDummyRegAddr, pstMainDevRes->u16TaskFence + 1, 0xffff, 0);
            pstMainDevRes->pstCmdQInf->MHAL_CMDQ_KickOffCmdq(pstMainDevRes->pstCmdQInf);
        }
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstMainDevRes->hMiDev, 0, -1, FALSE);
        CamOsGetMonotonicTime(&stTime1);
        u64Time[1] = stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
        _MI_ISP_IMPL_CheckChnAllTaskDone(pstMainDevRes, pstMainChnRes);
        CamOsGetMonotonicTime(&stTime1);
        u64Time[2] = stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
        for (u8PassId = 0; u8PassId < E_MI_ISP_PASS_MAXNUM; u8PassId++)
        {
            s32Ret = g_miSysInternalApis.mi_sys_DisableInputPort(pstMainDevRes->hMiDev, chnId, u8PassId, 0, 1000);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(3082, "Dev %d, Chn %d, mi_sys_DisableInputPort timeout\n", devId, chnId);
            }
            s32Ret = g_miSysInternalApis.mi_sys_DisableOutputPort(pstMainDevRes->hMiDev, chnId, u8PassId, 0, 1000);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_WRN(3087, "Dev %d, chnId %d, port %d, mi_sys_DisableOutputPort timeout\n", devId, chnId, 0);
            }
        }
        s32Ret = g_miSysInternalApis.mi_sys_DisableChannel(pstMainDevRes->hMiDev, chnId);
        if (s32Ret != MI_SUCCESS)
        {
            MI_SYS_PROC_BugOn(3091);
        }
        MI_ISP_IMPL_LockChn(pstMainChnRes);
        pstMainChnRes->bStart = FALSE;
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);
        MI_ISP_PASS_SetEnqueueMsg(devId, chnId, pstMainChnRes->eFirstPass, 0);
        CamOsGetMonotonicTime(&stTime1);
        u64Time[3] = stTime1.nSec * 1000000ULL + stTime1.nNanoSec / 1000;
    }
    else
    {
        DBG_WRN(3117, "Dev %d, chn %d have stop \n", devId, chnId);
    }
    if (pstMainChnRes->bIsNeedKeepSysBuffer)
    {
        DBG_WRN(3122, "release sys buffer~\n");
        g_miSysInternalApis.mi_sys_EnsureInportBkRefFifoDepth(pstMainDevRes->hMiDev, chnId, 0, 0, 0);
    }
    DBG_EXIT_OK(3126, "stop total %llu, reset %llu, checkalldone %llu, sysdisable %llu \n", u64Time[3] - u64Time[0], u64Time[1] - u64Time[0], u64Time[2] - u64Time[1], u64Time[3] - u64Time[2]);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_IMPL_SetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes;
    MI_SYS_WindowSize_t stOutputAlign;
    MI_U16 width;
    MI_BOOL userSet;
    MI_U16 height;
    MI_ISP_BufferLayout_e eBufLayout;

    pstPassOutputPortRes = NULL;
    CamOsMemset(&stOutputAlign, 0, sizeof(stOutputAlign));
    if (pstOutPortParam == NULL)
    {
        DBG_ERR(3141, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(3142, "dev %d, chn %d, port%d, croprect(%d,%d,%d,%d), pixel %d Compress %d, layout %d\n", devId, chnId, portId, pstOutPortParam->stCropRect.u16X, pstOutPortParam->stCropRect.u16Y, pstOutPortParam->stCropRect.u16Width, pstOutPortParam->stCropRect.u16Height, pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode, pstOutPortParam->eBufLayout);
    s32Ret = MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId);
    if (s32Ret == 0)
    {
        pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
        s32Ret = MI_ISP_CHECK_ModuleOutputParamValid(pstMainChnRes, portId, pstOutPortParam);
        if (s32Ret == 0)
        {
            MI_ISP_IMPL_LockChn(pstMainChnRes);
            s32Ret = MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes);
            if (s32Ret != 0)
            {
                DBG_ERR(3166, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
                MI_ISP_IMPL_UnLockChn(pstMainChnRes);
                return MI_ERR_ISP_NOT_SUPPORT;
            }
            MI_ISP_CHECK_GetOutputAlign(pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode, &stOutputAlign);
            pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16X = (pstOutPortParam->stCropRect.u16X + 1) & 0xfffe;
            pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Y = (pstOutPortParam->stCropRect.u16Y + 1) & 0xfffe;
            width = pstOutPortParam->stCropRect.u16Width / stOutputAlign.u16Width * stOutputAlign.u16Width;
            pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Width = width;
            height = pstOutPortParam->stCropRect.u16Height / stOutputAlign.u16Height * stOutputAlign.u16Height;
            pstPassOutputPortRes->stOrgOutPutParam.stCropRect.u16Height = height;
            if (width == 0)
            {
                userSet = 0;
            }
            else
            {
                userSet = 0;
                if (height != 0)
                {
                    userSet = 1;
                }
            }
            pstPassOutputPortRes->bUserSet = userSet;
            pstPassOutputPortRes->stOrgOutPutParam.ePixelFormat = pstOutPortParam->ePixelFormat;
            pstPassOutputPortRes->stOrgOutPutParam.eCompressMode = pstOutPortParam->eCompressMode;
            eBufLayout = pstOutPortParam->eBufLayout;
            pstPassOutputPortRes->OutputPortId = portId;
            pstPassOutputPortRes->stOrgOutPutParam.eBufLayout = eBufLayout;
            MI_ISP_TRANS_ImplBufLayout(pstMainChnRes, portId, pstOutPortParam->eBufLayout, &pstPassOutputPortRes->eOrgIspBufLayout);
            DBG_EXIT_OK(3196, "IspBufLayout %d\n", pstPassOutputPortRes->eOrgIspBufLayout);
            MI_ISP_IMPL_UnLockChn(pstMainChnRes);
            return 0;
        }
        DBG_WRN(3158, "dev %d chnid %d, port %d param invaild \n", devId, chnId, portId);
    }
    else
    {
        DBG_ERR(3149, "Dev %d, chn %d, not create \n", devId, chnId);
    }
    return MI_ERR_ISP_NOT_SUPPORT;
}

MI_S32 MI_ISP_IMPL_GetOutputPortParam(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes;

    pstPassOutputPortRes = NULL;
    if (pstOutPortParam == NULL)
    {
        DBG_ERR(3210, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(3211, "dev %d, chn %d, port%d\n", devId, chnId, portId);
    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) == 0)
    {
        pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
        MI_ISP_IMPL_LockChn(pstMainChnRes);
        if (MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes) == 0)
        {
            CamOsMemcpy(pstOutPortParam, &pstPassOutputPortRes->stOrgOutPutParam, sizeof(MI_ISP_OutPortParam_t));
            MI_ISP_IMPL_UnLockChn(pstMainChnRes);
            DBG_EXIT_OK(3234, "getoutput param crop(%d,%d,%d,%d), pixel %d, compress %d, layout %d\n", pstOutPortParam->stCropRect.u16X, pstOutPortParam->stCropRect.u16Y, pstOutPortParam->stCropRect.u16Width, pstOutPortParam->stCropRect.u16Height, pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode, pstOutPortParam->eBufLayout);
            return 0;
        }
        DBG_ERR(3225, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    }
    else
    {
        DBG_ERR(3215, "Dev %d, chn %d, not create \n", devId, chnId);
    }
    return MI_ERR_ISP_NOT_SUPPORT;
}

MI_S32 MI_ISP_IMPL_EnableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId)
{
    MI_S32 s32Ret;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes;
    MI_SYS_FrameBufExtraConfig_t stPortExtAlignCfg;
    MI_U16 u16StrideAlign;
    u8 ePassId;
    MI_ISP_IMPL_DevRes_t *pDevRes;

    pDevRes = &g_stIspModRes.stDevRes[devId];
    pstPassOutputPortRes = NULL;
    u16StrideAlign = 1;
    CamOsMemset(&stPortExtAlignCfg, 0, sizeof(stPortExtAlignCfg));
    DBG_ENTER(3255, "dev %d, chn %d, port%d Enable\n", devId, chnId, portId);
    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != 0)
    {
        DBG_ERR(3259, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = pDevRes->pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    s32Ret = MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes);
    if (s32Ret == 0)
    {
        if (pstPassOutputPortRes->bEnable == 0)
        {
            ePassId = pstMainChnRes->stOutPortRes[portId].ePassId;
            if (portId == 2)
            {
                g_miSysInternalApis.mi_sys_SetOutputPortBufClearConf(pDevRes->hMiDev, chnId, ePassId, 2, 1);
            }
            s32Ret = g_miSysInternalApis.mi_sys_EnableOutputPort(pDevRes->hMiDev, chnId, ePassId, (MI_U8)portId);
            if (s32Ret != 0)
            {
                MI_SYS_PROC_BugOn(3292);
            }
            if (portId != 0 && portId != 3)
            {
                MI_ISP_TRANS_GetStrideAlign(pstPassOutputPortRes->stOrgOutPutParam.ePixelFormat, pstPassOutputPortRes->stOrgOutPutParam.eCompressMode, &u16StrideAlign);
                stPortExtAlignCfg.u16BufHAlignment = u16StrideAlign;
                stPortExtAlignCfg.u16BufVAlignment = 2;
                stPortExtAlignCfg.u16BufChromaAlignment = 1;
                stPortExtAlignCfg.bClearPadding = 0;
                g_miSysInternalApis.mi_sys_SetOutputPortBufExtConf(pDevRes->hMiDev, chnId, ePassId, (MI_U8)portId, &stPortExtAlignCfg);
            }
            pstPassOutputPortRes->bEnable = 1;
            pstPassOutputPortRes->OutputPortId = portId;
        }
        else
        {
            DBG_WRN(3312, "Dev %d, Chn %d, port %d, have enable \n", devId, chnId, portId);
        }
        DBG_EXIT_OK(3315, "\n");
        s32Ret = 0;
    }
    else
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(3271, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
    }
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_DisableOutputPort(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_PORT portId)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes;

    pstPassOutputPortRes = NULL;
    DBG_ENTER(3329, "dev %d, chn %d, port%d Disable\n", devId, chnId, portId);
    if (MI_ISP_CHECK_DevChnCreateOutputPortSupport(devId, chnId, portId) != 0)
    {
        DBG_ERR(3333, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    if (MI_ISP_PASS_GetPassOutPortRes(pstMainChnRes, portId, &pstPassOutputPortRes) != 0)
    {
        DBG_ERR(3343, "dev %d chnid %d, port %d get pass port failed\n", devId, chnId, portId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (pstPassOutputPortRes->bEnable == 0)
    {
        DBG_WRN(3349, "Dev %d, Chn %d, port %d, have disable \n", devId, chnId, portId);
        return 0;
    }
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    pstPassOutputPortRes->bEnable = 0;
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    if (g_miSysInternalApis.mi_sys_DisableOutputPort(g_stIspModRes.stDevRes[devId].hMiDev, (MI_U16)chnId, 0, (MI_U8)portId, 1000) != 0)
    {
        DBG_WRN(3361, "Dev %d, chnId %d, port %d, mi_sys_DisableOutputPort timeout\n", devId, chnId, portId);
    }
    DBG_EXIT_OK(3364, "\n");
    return 0;
}

MI_S32 MI_ISP_IMPL_AllocIQDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    MI_PHY phyaddr = 0;
    void *puser = NULL;
    void *pkern;
    MI_U32 u32AlignSize;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry2;

    if (g_stIspModRes.pstModuleDbgAttr == NULL)
    {
        DBG_ERR(__LINE__, "isp not init\n");
        return MI_ERR_ISP_NOTREADY;
    }
    pHashEntry = ISP_SYS_MemAlloc(sizeof(MI_ISP_IMPL_IqApiBuffHashEntry_t));
    u32AlignSize = (u32Size + 63) & ~63;
    DBG_ENTER(3380, "size %d, align size %d\n", u32Size, u32AlignSize);
    g_miSysInternalApis.mi_sys_MmaAlloc((MI_U8 *)"mma_heap_name0", (MI_U8 *)"IspApiDataBuf", u32AlignSize, &phyaddr);
    if (phyaddr == 0)
    {
        DBG_ERR(3385, "ALLOC fail, size %d \n", u32AlignSize);
        goto alloc_fail;
    }
    g_miSysInternalApis.mi_sys_Mmap(phyaddr, u32AlignSize, &puser, 0);
    if (puser == NULL)
    {
        DBG_ERR(3393, "map user fail \n");
        goto map_user_fail;
    }
    pkern = g_miSysInternalApis.mi_sys_Vmap(phyaddr, u32AlignSize, 0);
    if (pkern == NULL)
    {
        DBG_ERR(3402, "unvmap pkern fail \n");
        goto map_kern_fail;
    }
    if (pHashEntry == NULL)
    {
        DBG_ERR(3412, "HASH entry is null \n");
        goto hash_entry_fail;
    }
    CamOsMemset(pHashEntry, 0, sizeof(MI_ISP_IMPL_IqApiBuffHashEntry_t));
    pHashEntry->user_ptr = puser;
    pHashEntry->kern_ptr = pkern;
    pHashEntry->phyaddr = phyaddr;
    pHashEntry->u32size = u32AlignSize;
    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_isp_IqApiParam_buf_hash, pHashEntry2, hentry, (unsigned long)puser)
    {
        if (pHashEntry2->user_ptr == puser)
        {
            MI_SYS_PROC_BugOn(3431);
        }
    }
    CAM_OS_HASH_ADD(g_mi_isp_IqApiParam_buf_hash, &pHashEntry->hentry, (unsigned long)pHashEntry->user_ptr);
    *pUserVirAddr = puser;
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
    DBG_EXIT_OK(3439, "user addr %px \n", *pUserVirAddr);
    return 0;

hash_entry_fail:
    g_miSysInternalApis.mi_sys_UnVmap(pkern);
map_kern_fail:
    g_miSysInternalApis.mi_sys_Munmap(puser, u32AlignSize);
map_user_fail:
    g_miSysInternalApis.mi_sys_MmaFree(phyaddr);
alloc_fail:
    ISP_SYS_MemRelease(&pHashEntry);
    return MI_ERR_ISP_EXIST;
}

MI_S32 MI_ISP_IMPL_FreeIQDataBuf(void *pUserBuf)
{
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry;
    struct CamOsHListNode_t *n;

    DBG_ENTER(3448, "user addr %px \n", pUserBuf);
    if (g_stIspModRes.pstModuleDbgAttr == NULL)
    {
        DBG_ERR(__LINE__, "isp not init\n");
        return MI_ERR_ISP_NOTREADY;
    }
    CamOsTsemDown(&g_stIspModRes.stIqApiData_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE_SAFE(g_mi_isp_IqApiParam_buf_hash, pHashEntry, n, hentry, (unsigned long)pUserBuf)
    {
        if (pHashEntry->user_ptr == pUserBuf)
        {
            g_miSysInternalApis.mi_sys_UnVmap(pHashEntry->kern_ptr);
            g_miSysInternalApis.mi_sys_Munmap(pHashEntry->user_ptr, pHashEntry->u32size);
            g_miSysInternalApis.mi_sys_MmaFree(pHashEntry->phyaddr);
            pHashEntry->user_ptr = NULL;
            pHashEntry->kern_ptr = NULL;
            CAM_OS_HASH_DEL(&pHashEntry->hentry);
            ISP_SYS_MemRelease(&pHashEntry);
            break;
        }
    }
    CamOsTsemUp(&g_stIspModRes.stIqApiData_hash_semphore);
    DBG_EXIT_OK(3470, "");
    return 0;
}

MI_S32 MI_ISP_IMPL_SetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    void *pIspDataKernelViraddr = NULL;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry;
    MI_U32 u32BufSize = MI_ISP_IQ_API_DATA_SIZE;
    MI_S32 s32Ret = MI_ERR_ISP_EXIST;
    MI_ISP_IMPL_IqApiData_t *pstSetIqApiData;

    if (pstIspDataHeader == NULL || pstIspDataHeader->u32DevId != 0)
    {
        DBG_ERR(3556, "pstIspData null \n");
        return MI_ERR_ISP_EXIST;
    }
    if (g_stIspModRes.pstModuleDbgAttr == NULL)
    {
        DBG_ERR(__LINE__, "isp not init\n");
        return MI_ERR_ISP_NOTREADY;
    }
    pstDevRes = &g_stIspModRes.stDevRes[pstIspDataHeader->u32DevId];
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    if (pstDevDbgAttr->u32Dbglev & 1)
    {
        ISP_DBG_PRINT(3489, "Set ispdata %px data viraddr %px, chn %d, len %d, ctrlid %d\n", pstIspDataHeader, pVirData, pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen, pstIspDataHeader->u32CtrlID);
    }
    if (pstIspDataHeader->u32DevId != 0 || pstIspDataHeader->u32Channel >= 8)
    {
        DBG_ERR(3550, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, 4);
        return MI_ERR_ISP_EXIST;
    }
    pstSetIqApiData = &pstDevRes->stSetIqApiData[pstIspDataHeader->u32Channel];
    CamOsTsemDown(&pstSetIqApiData->stIspApiDataMutex);
    pHashEntry = _MI_ISP_IMPL_FindIqApiBuffHashEntry(pVirData);
    if (pHashEntry != NULL)
    {
        pIspDataKernelViraddr = pHashEntry->kern_ptr;
        u32BufSize = pHashEntry->u32size;
    }
    if (pstIspDataHeader->u32DataLen > u32BufSize)
    {
        DBG_ERR(3494, "data len %u over buffer size %u \n", pstIspDataHeader->u32DataLen, u32BufSize);
        CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (pIspDataKernelViraddr == NULL)
    {
        if (pstSetIqApiData->pvirIQApiData == NULL)
        {
            pstSetIqApiData->pvirIQApiData = ISP_SYS_MemAlloc(MI_ISP_IQ_API_DATA_SIZE);
            if (pstSetIqApiData->pvirIQApiData == NULL)
            {
                DBG_ERR(3507, "ISP_SYS_MemAlloc %d fail \n", MI_ISP_IQ_API_DATA_SIZE);
                CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
                return MI_ERR_ISP_NOMEM;
            }
        }
        CamOsMemset(pstSetIqApiData->pvirIQApiData, 0, MI_ISP_IQ_API_DATA_SIZE);
        s32Ret = CamOsCopyFromUpperLayer(pstSetIqApiData->pvirIQApiData, pVirData, pstIspDataHeader->u32DataLen);
        if (s32Ret != 0)
        {
            DBG_ERR(3524, "CamOsCopyFromUpperLayer fail,%d\n", s32Ret);
            CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
            return MI_ERR_ISP_EXIST;
        }
        pIspDataKernelViraddr = pstSetIqApiData->pvirIQApiData;
    }
    if (DRV_ISP_ApiSet(pstIspDataHeader->u32DevId, pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID, pstIspDataHeader->u32DataLen, pIspDataKernelViraddr) != 0)
    {
        DBG_WRN(3543, "api set fail chn:%d, ctrlId:%d\n", pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID);
        s32Ret = MI_ERR_ISP_EXIST;
    }
    else
    {
        s32Ret = 0;
    }
    CamOsTsemUp(&pstSetIqApiData->stIspApiDataMutex);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetIQApiData(MI_ISP_IQApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_U32 u32LeftSize;
    MI_S32 s32Ret = MI_ERR_ISP_EXIST;
    void *pIspDataKernelViraddr = NULL;
    MI_ISP_IMPL_IqApiBuffHashEntry_t *pHashEntry;
    MI_U32 u32BufSize = MI_ISP_IQ_API_DATA_SIZE;
    MI_BOOL bFlushCache;
    MI_ISP_IMPL_IqApiData_t *pstGetIqApiData;

    if (pstIspDataHeader == NULL || pstIspDataHeader->u32DevId != 0)
    {
        DBG_ERR(3658, "pstIspData null \n");
        return MI_ERR_ISP_EXIST;
    }
    if (g_stIspModRes.pstModuleDbgAttr == NULL)
    {
        DBG_ERR(__LINE__, "isp not init\n");
        return MI_ERR_ISP_NOTREADY;
    }
    pstDevRes = &g_stIspModRes.stDevRes[pstIspDataHeader->u32DevId];
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    if (pstDevDbgAttr->u32Dbglev & 1)
    {
        ISP_DBG_PRINT(3576, "Get ispdata %px data viraddr %px, chn %d, len %d, ctrlid %d\n", pstIspDataHeader, pVirData, pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen, pstIspDataHeader->u32CtrlID);
    }
    if (pstIspDataHeader->u32DevId != 0 || pstIspDataHeader->u32Channel >= 8)
    {
        DBG_ERR(3652, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, 4);
        return MI_ERR_ISP_EXIST;
    }
    pstGetIqApiData = &pstDevRes->stGetIqApiData[pstIspDataHeader->u32Channel];
    bFlushCache = 1;
    CamOsTsemDown(&pstGetIqApiData->stIspApiDataMutex);
    pHashEntry = _MI_ISP_IMPL_FindIqApiBuffHashEntry(pVirData);
    if (pHashEntry != NULL)
    {
        pIspDataKernelViraddr = pHashEntry->kern_ptr;
        u32BufSize = pHashEntry->u32size;
    }
    if (pstIspDataHeader->u32DataLen > u32BufSize)
    {
        DBG_ERR(3581, "data len %u over buffer size %u \n", pstIspDataHeader->u32DataLen, u32BufSize);
        CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (pIspDataKernelViraddr == NULL)
    {
        if (pstGetIqApiData->pvirIQApiData == NULL)
        {
            pstGetIqApiData->pvirIQApiData = ISP_SYS_MemAlloc(MI_ISP_IQ_API_DATA_SIZE);
            if (pstGetIqApiData->pvirIQApiData == NULL)
            {
                DBG_ERR(3594, "ISP_SYS_MemAlloc %d fail \n", MI_ISP_IQ_API_DATA_SIZE);
                CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
                return MI_ERR_ISP_NOMEM;
            }
        }
        CamOsMemset(pstGetIqApiData->pvirIQApiData, 0, MI_ISP_IQ_API_DATA_SIZE);
        s32Ret = CamOsCopyFromUpperLayer(pstGetIqApiData->pvirIQApiData, pVirData, pstIspDataHeader->u32DataLen);
        if (s32Ret != 0)
        {
            DBG_ERR(3612, "CamOsCopyFromUpperLayer fail,%d\n", s32Ret);
            CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
            return MI_ERR_ISP_EXIST;
        }
        pIspDataKernelViraddr = pstGetIqApiData->pvirIQApiData;
        bFlushCache = 0;
    }
    if (DRV_ISP_ApiGet(pstIspDataHeader->u32DevId, pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID, pstIspDataHeader->u32DataLen, pIspDataKernelViraddr) != 0)
    {
        DBG_WRN(3633, "api get fail chn:%d, ctrlId:%d\n", pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID);
        s32Ret = MI_ERR_ISP_EXIST;
    }
    else
    {
        s32Ret = 0;
    }
    if (bFlushCache)
    {
        g_miSysInternalApis.mi_sys_VFlushInvCache(pIspDataKernelViraddr, u32BufSize);
    }
    if (pstGetIqApiData->pvirIQApiData == pIspDataKernelViraddr)
    {
        u32LeftSize = CamOsCopyToUpperLayer(pVirData, pIspDataKernelViraddr, pstIspDataHeader->u32DataLen);
        if (u32LeftSize != 0)
        {
            DBG_ERR(3644, "CamOsCopyToUpperLayer fail,%d\n", u32LeftSize);
            s32Ret = MI_ERR_ISP_EXIST;
        }
    }
    CamOsTsemUp(&pstGetIqApiData->stIspApiDataMutex);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_CallBackTaskRegister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pstCallBackParam)
{
    MI_ISP_IMPL_InternalCallBackParam_t *pCallBackListNode = NULL;
    MI_ISP_IMPL_CallBackList_t *pstCallBackList;

    if (pstCallBackParam == NULL)
    {
        DBG_ERR(3672, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (devId != 0)
    {
        DBG_ERR(3675, "devId %d, no SUPPORT \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    DBG_ENTER(3681, "CallbackMode %d, IsrType %d, CallbackFunc %px, Data %lld \n", pstCallBackParam->stCallBackParam.eCallBackMode, pstCallBackParam->stCallBackParam.eIrqType, pstCallBackParam->stCallBackParam.pfnCallBackFunc, pstCallBackParam->stCallBackParam.u64Data);
    pCallBackListNode = ISP_SYS_MemAlloc(sizeof(MI_ISP_IMPL_InternalCallBackParam_t));
    if (pCallBackListNode == NULL)
    {
        DBG_ERR(3689, "Dev %d pCallBackListNode malloc fail ", devId);
        return MI_ERR_ISP_NOMEM;
    }
    CamOsMemset(pCallBackListNode, 0, sizeof(MI_ISP_IMPL_InternalCallBackParam_t));
    CamOsMemcpy(pCallBackListNode, pstCallBackParam, sizeof(MI_ISP_IMPL_InternalCallBackParam_t));
    if (pCallBackListNode->stCallBackParam.eCallBackMode != E_MI_ISP_CALLBACK_ISR)
    {
        DBG_ERR(3732, "CallBackmode %d no support \n", pCallBackListNode->stCallBackParam.eCallBackMode);
        ISP_SYS_MemRelease(&pCallBackListNode);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    switch (pCallBackListNode->stCallBackParam.eIrqType)
    {
        case E_MI_ISP_IRQ_ISPVSYNC:
            pstCallBackList = &g_stIspModRes.stDevRes[devId].stCallBackListHead[0];
            break;
        case E_MI_ISP_IRQ_ISPFRAMEDONE:
            pstCallBackList = &g_stIspModRes.stDevRes[devId].stCallBackListHead[1];
            break;
        default:
            DBG_ERR(3710, "isrtype %d no support \n", pCallBackListNode->stCallBackParam.eIrqType);
            ISP_SYS_MemRelease(&pCallBackListNode);
            return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (pstCallBackList->stCBListHead.pNext == NULL || pstCallBackList->stCBListHead.pPrev == NULL)
    {
        CAM_OS_INIT_LIST_HEAD(&pstCallBackList->stCBListHead);
        CamOsSpinInit(&pstCallBackList->stCBSpinLock);
    }
    else if (CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        CamOsSpinInit(&pstCallBackList->stCBSpinLock);
    }
    CamOsSpinLockIrqSave(&pstCallBackList->stCBSpinLock);
    CAM_OS_LIST_ADD_TAIL(&pCallBackListNode->stCallBackList, &pstCallBackList->stCBListHead);
    CamOsSpinUnlockIrqRestore(&pstCallBackList->stCBSpinLock);
    return 0;
}

MI_S32 MI_ISP_IMPL_CallBackTaskUnregister(MI_ISP_DEV devId, MI_ISP_IMPL_InternalCallBackParam_t *pCallBackParam)
{
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;
    MI_ISP_IMPL_CallBackList_t *pstCallBackList;
    MI_ISP_IMPL_InternalCallBackParam_t *pstCallBackParam;

    if (pCallBackParam == NULL)
    {
        DBG_ERR(3752, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (devId != 0)
    {
        DBG_ERR(3755, "devId %d, no SUPPORT \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    DBG_ENTER(3761, "CallbackMode %d, IsrType %d, CallbackFunc %px, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode, pCallBackParam->stCallBackParam.eIrqType, pCallBackParam->stCallBackParam.pfnCallBackFunc, pCallBackParam->stCallBackParam.u64Data);
    if (pCallBackParam->stCallBackParam.eCallBackMode != E_MI_ISP_CALLBACK_ISR)
    {
        DBG_ERR(3786, "CallBackmode %d no support \n", pCallBackParam->stCallBackParam.eCallBackMode);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    switch (pCallBackParam->stCallBackParam.eIrqType)
    {
        case E_MI_ISP_IRQ_ISPVSYNC:
            pstCallBackList = &g_stIspModRes.stDevRes[devId].stCallBackListHead[0];
            break;
        case E_MI_ISP_IRQ_ISPFRAMEDONE:
            pstCallBackList = &g_stIspModRes.stDevRes[devId].stCallBackListHead[1];
            break;
        default:
            DBG_ERR(3779, "isrtype %d no support \n", pCallBackParam->stCallBackParam.eIrqType);
            return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (pstCallBackList->stCBListHead.pNext == NULL || pstCallBackList->stCBListHead.pPrev == NULL)
    {
        DBG_ERR(3793, "dev %d, not register isr cannot unregister \n", devId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCallBackList->stCBListHead)
        {
            pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_ISP_IMPL_InternalCallBackParam_t, stCallBackList);
            if (pstCallBackParam != NULL)
            {
                DBG_ENTER(3807, "List CallBack func %px, Set func %px \n", pstCallBackParam->stCallBackParam.pfnCallBackFunc, pCallBackParam->stCallBackParam.pfnCallBackFunc);
                if (pstCallBackParam->stCallBackParam.pfnCallBackFunc == pCallBackParam->stCallBackParam.pfnCallBackFunc)
                {
                    CamOsSpinLockIrqSave(&pstCallBackList->stCBSpinLock);
                    CAM_OS_LIST_DEL(&pstCallBackParam->stCallBackList);
                    CamOsSpinUnlockIrqRestore(&pstCallBackList->stCBSpinLock);
                    ISP_SYS_MemRelease(&pstCallBackParam);
                }
            }
        }
        if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
        {
            return 0;
        }
    }
    CamOsSpinDeinit(&pstCallBackList->stCBSpinLock);
    return 0;
}

MI_S32 MI_ISP_IMPL_SkipFrame(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 u32FrameNum)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(3836, "dev%d, chnl%d, SkipFrameNum %d \n", devId, chnId, u32FrameNum);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(3840, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnRes->eLastPass)->u32NeedDropFrameCnt = u32FrameNum;
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(3851, "");
    return 0;
}

static void _MI_ISP_IMPL_FreeZoomTable(MI_ISP_DEV DevId, MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_IMPL_ZoomInfo_t *pstChnZoomInfo;

    pstChnZoomInfo = &pstChnRes->stZoomInfo;
    if (pstChnZoomInfo->pVirZoomTable != NULL)
    {
        ISP_SYS_MemRelease(&pstChnZoomInfo->pVirZoomTable);
        pstChnZoomInfo->pVirZoomTable = NULL;
    }
    pstChnZoomInfo->u32EntryNum = 0;
}

MI_S32 MI_ISP_IMPL_LoadPortZoomTable(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomEntry_t *pVirTableAddr, MI_U32 u32EntryNum, MI_U16 u16SCLOutputPortMask)
{
    MI_S32 s32Ret;
    MI_ISP_IMPL_DevRes_t *pstDevRes;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_ZoomInfo_t *pstChnZoomInfo;
    MI_U32 u32TableSize;
    MI_U32 i;

    u32TableSize = u32EntryNum * sizeof(MI_ISP_ZoomEntry_t);
    DBG_ENTER(3879, "Dev%d chn %d, zoomtable pointer %px, EntryNum %d, tableSize:%d, SCLOutputPortMask 0x%x\n", devId, chnId, pVirTableAddr, u32EntryNum, u32TableSize, u16SCLOutputPortMask);
    if (pVirTableAddr == NULL)
    {
        DBG_ERR(3882, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (u32EntryNum > 0xffffffff / sizeof(MI_ISP_ZoomEntry_t))
    {
        DBG_ERR(3883, "zoom entry num %u over limit\n", u32EntryNum);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(3885, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstDevRes = &g_stIspModRes.stDevRes[devId];
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    pstChnRes = pstDevRes->pstChnRes[chnId];
    pstChnZoomInfo = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_LockChn(pstChnRes);
    if (pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_INVALID && pstChnZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_STOP)
    {
        DBG_ERR(3899, "zoom table is running, can't change, need use MI_ISP_StopPortZoom stop \n");
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto exit;
    }
    _MI_ISP_IMPL_FreeZoomTable(devId, pstChnRes);
    pstChnZoomInfo->pVirZoomTable = ISP_SYS_MemAlloc(u32TableSize);
    if (pstChnZoomInfo->pVirZoomTable == NULL)
    {
        DBG_ERR(3909, "alloc zoom table buffer fail size %d \n", u32TableSize);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto exit;
    }
    s32Ret = CamOsCopyFromUpperLayer(pstChnZoomInfo->pVirZoomTable, pVirTableAddr, u32TableSize);
    if (s32Ret != 0)
    {
        DBG_ERR(3920, "copy from user Fail ret %d\n", s32Ret);
        _MI_ISP_IMPL_FreeZoomTable(devId, pstChnRes);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto exit;
    }
    pstChnZoomInfo->u32EntryNum = u32EntryNum;
    pstChnZoomInfo->u32CurZoomIndex = 0;
    pstChnZoomInfo->u16SCLOutputPortMask = u16SCLOutputPortMask;
    if (pstDevDbgAttr->u32Dbglev & 0x40)
    {
        ISP_DBG_PRINT(3932, "u32ZoomGroupNum %d \n", u32EntryNum);
    }
    for (i = 0; i < pstChnZoomInfo->u32EntryNum; i++)
    {
        if (pstDevDbgAttr->u32Dbglev & 0x40)
        {
            ISP_DBG_PRINT(3935, "index %d, crop(%d, %d, %d, %d), snrid %d \n", i, pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16X, pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16Y, pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16Width, pstChnZoomInfo->pVirZoomTable[i].stCropWin.u16Height, pstChnZoomInfo->pVirZoomTable[i].u8ZoomSensorId);
        }
    }
exit:
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_StartPortZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_PortZoomStatus_e eZoomStatus;
    u32 entryNum;
    MI_ISP_IMPL_PortZoomMode_e eZoomMode;

    if (pstZoomAttr == NULL)
    {
        DBG_ERR(3956, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(3953, "DevId%d chn %d fromindex %d, toindex %d, curindex %d \n", devId, chnId, pstZoomAttr->u32FromEntryIndex, pstZoomAttr->u32ToEntryIndex, pstZoomAttr->u32CurEntryIndex);
    s32Ret = MI_ISP_CHECK_DevChnCreate(devId, chnId);
    if (s32Ret != 0)
    {
        DBG_ERR(3959, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    eZoomStatus = pstChnRes->stZoomInfo.eZoomStatus;
    if (eZoomStatus == E_MI_ISP_ZOOM_STATUS_INVALID || eZoomStatus == E_MI_ISP_ZOOM_STATUS_STOP)
    {
        entryNum = pstChnRes->stZoomInfo.u32EntryNum;
        if (pstZoomAttr->u32FromEntryIndex < entryNum && pstZoomAttr->u32ToEntryIndex < entryNum)
        {
            CamOsMemcpy(&pstChnRes->stZoomInfo.stZoomAttr, pstZoomAttr, sizeof(MI_ISP_ZoomAttr_t));
            eZoomMode = E_MI_ISP_PORT_ZOOM_INCREASE_MODE;
            pstChnRes->stZoomInfo.eZoomStatus = E_MI_ISP_ZOOM_STATUS_START;
            pstChnRes->stZoomInfo.bStartFirst = 1;
            if (pstZoomAttr->u32ToEntryIndex < pstZoomAttr->u32FromEntryIndex)
            {
                eZoomMode = E_MI_ISP_PORT_ZOOM_DECLINE_MODE;
            }
            else if (pstZoomAttr->u32ToEntryIndex <= pstZoomAttr->u32FromEntryIndex)
            {
                eZoomMode = E_MI_ISP_PORT_ZOOM_DIRECT_MODE;
            }
            pstChnRes->stZoomInfo.eZoomMode = eZoomMode;
            s32Ret = 0;
        }
        else
        {
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            DBG_ERR(3979, "zoom FromIndex %d ToIndex %d >= max %d \n", pstZoomAttr->u32FromEntryIndex, pstZoomAttr->u32ToEntryIndex, pstChnRes->stZoomInfo.u32EntryNum);
        }
    }
    else
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(3971, "zoom table is running, can't restart, need use MI_ISP_StopPortZoom stop \n");
    }
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_StopPortZoom(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId)
{
    MI_S32 s32Ret;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(4006, "DevId%d chn %d \n", devId, chnId);
    s32Ret = MI_ISP_CHECK_DevChnCreate(devId, chnId);
    if (s32Ret != 0)
    {
        DBG_ERR(4010, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    if (pstChnRes->stZoomInfo.eZoomStatus == E_MI_ISP_ZOOM_STATUS_START)
    {
        pstChnRes->stZoomInfo.eZoomStatus = E_MI_ISP_ZOOM_STATUS_STOP;
        s32Ret = 0;
    }
    else
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        DBG_ERR(4021, "zoom table not start \n");
    }
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_GetPortCurZoomAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ZoomAttr_t *pstZoomAttr)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes;

    DBG_ENTER(4039, "chn %d, port %d \n", devId, chnId);
    if (pstZoomAttr == NULL)
    {
        DBG_ERR(4041, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(4044, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnRes);
    CamOsMemcpy(pstZoomAttr, &pstChnRes->stZoomInfo.stZoomAttr, sizeof(MI_ISP_ZoomAttr_t));
    pstZoomAttr->u32CurEntryIndex = pstChnRes->stZoomInfo.u32CurZoomIndex;
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    DBG_EXIT_OK(4058, "cur from to index(%d,%d,%d)\n", pstZoomAttr->u32CurEntryIndex, pstZoomAttr->u32FromEntryIndex, pstZoomAttr->u32ToEntryIndex);
    return 0;
}

MI_S32 MI_ISP_IMPL_GetSwitchSensorId(MI_U32 eSnrPadId, MI_U32 *pu32CurSnrId, MI_U8 u8ZoomSnrId)
{
    MI_S32 s32Ret;

    if (eSnrPadId == 0)
    {
        *pu32CurSnrId = u8ZoomSnrId;
        return 0;
    }
    s32Ret = g_mi_sensor_internal_apis.mi_sensor_GetSwitchSensorId(eSnrPadId - 1, pu32CurSnrId);
    if (s32Ret != 0)
    {
        DBG_ERR(4082, "get switch snr err:%d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_IMPL_SwitchSensor(MI_U32 eSnrBindId, MI_U32 u32ZoomSnrId)
{
    if (eSnrBindId == 0)
    {
        return 0;
    }
    eSnrBindId = g_mi_sensor_internal_apis.mi_sensor_SwitchSensor(eSnrBindId - 1, u32ZoomSnrId);
    if (eSnrBindId != 0)
    {
        DBG_ERR(4108, "switch snr err:%d\n", eSnrBindId);
    }
    return eSnrBindId;
}

MI_S32 MI_ISP_IMPL_SetOverlapAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_Overlap_e eOverlap)
{
    MI_S32 s32Ret;
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;

    DBG_ENTER(4163, "dev %d, chn %d, eOverlap %d\n", devId, chnId, eOverlap);
    s32Ret = MI_ISP_CHECK_DevChnCreate(devId, chnId);
    if (s32Ret != 0)
    {
        DBG_ERR(4167, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    if (eOverlap < E_MI_ISP_OVERLAP_MAX)
    {
        MI_ISP_IMPL_LockChn(pstMainChnRes);
        if (pstMainChnRes->bStart != 1)
        {
            pstMainChnRes->eOverlap = eOverlap;
            DBG_EXIT_OK(4191, "");
            MI_ISP_IMPL_UnLockChn(pstMainChnRes);
            return 0;
        }
        DBG_ERR(4184, "dev %d chnid %d, need stopchannel before SetOverlap \n", devId, chnId);
    }
    else
    {
        DBG_ERR(4176, "dev %d chnid %d, Not Support Overlap %u\n", devId, chnId, eOverlap);
    }
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    return MI_ERR_ISP_NOT_SUPPORT;
}

MI_S32 MI_ISP_IMPL_GetOverlapAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_Overlap_e *peOverlap)
{
    MI_ISP_IMPL_ChnRes_t *pstMainChnRes;

    DBG_ENTER(4203, "dev %d, chn %d\n", devId, chnId);
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != 0)
    {
        DBG_ERR(4207, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    pstMainChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstMainChnRes);
    *peOverlap = pstMainChnRes->eOverlap;
    MI_ISP_IMPL_UnLockChn(pstMainChnRes);
    DBG_EXIT_OK(4218, "");
    return 0;
}

MI_S32 MI_ISP_IMPL_GetAllMhalChnId(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_U32 *pu32MhalChnNum, MI_U32 *pau32MhalChnId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[0];
    MI_ISP_IMPL_ChnRes_t *pChnRes = NULL;
    MI_U32 u32MaxMhalChnNum;
    MI_U32 u32MhalChnIdx = 0;
    MI_U32 i;

    if (pu32MhalChnNum == NULL)
    {
        DBG_ERR(4230, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pau32MhalChnId == NULL)
    {
        DBG_ERR(4231, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_ENTER(4233, "Dev%u, ChnId %u\n", devId, chnId);
    if (devId != 0 || pstDevRes->bCreate != 1)
    {
        DBG_ERR(4237, "Dev %d, check fail \n", devId);
        return MI_ERR_ISP_EXIST;
    }
    if (chnId < 4)
    {
        pChnRes = pstDevRes->pstChnRes[chnId];
    }
    if (pChnRes == NULL || pChnRes->bCreate != 1)
    {
        DBG_ERR(4244, "Dev %u, ChnId %u, check fail \n", 0, chnId);
        return MI_ERR_ISP_EXIST;
    }
    u32MaxMhalChnNum = *pu32MhalChnNum;
    for (i = 0; i < 8; i++)
    {
        if (pstDevRes->stMhalIspChnRes[i].bUsed != 1 || pstDevRes->stMhalIspChnRes[i].MainChnId != chnId)
        {
            continue;
        }
        if (u32MhalChnIdx >= u32MaxMhalChnNum)
        {
            DBG_ERR(4264, "Dev%u, ChnId %u, sub chn num larger than max %d\n", 0, chnId, u32MaxMhalChnNum);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
        pau32MhalChnId[u32MhalChnIdx] = i;
        u32MhalChnIdx++;
    }
    *pu32MhalChnNum = u32MhalChnIdx;
    DBG_EXIT_OK(4273, "u32SubChnNum %u\n", u32MhalChnIdx);
    return 0;
}

MI_S32 MI_ISP_IMPL_InitCus3a(MI_ISP_DEV devId)
{
    return 0;
}

MI_S32 MI_ISP_IMPL_ReleaseCus3a(MI_ISP_DEV devId)
{
    return 0;
}

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAE(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn)
{
    return 0;
}

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAWB(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn)
{
    return 0;
}

MI_S32 MI_ISP_IMPL_Cus3aEnUsrAF(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_BOOL bEn)
{
    return 0;
}

MI_S32 MI_ISP_IMPL_Cus3aCondUpdate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable)
{
    return 0;
}

MI_S32 MI_ISP_IMPL_Cus3aCondWait(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable, MI_U32 u32TimeWait)
{
    return 0;
}

MI_S32 MI_ISP_IMPL_Cus3aTriggerEvent(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_U32 u32AlgoType, MI_U8 bEnable)
{
    return 0;
}

MI_S32 MI_ISP_IMPL_SetModParamsToSys(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret;
    MI_U32 u32PlaneId;
    ISP_ModParaInfoCus3aParam_t stCus3AParams;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_U32 u32PlaneNum;
    MI_U8 u8PortId;
    mi_sys_ModParaInfoArray_t stModParaInfo;

    memset(&stModParaInfo, 0, sizeof(stModParaInfo));
    memset(&stCus3AParams, 0, sizeof(stCus3AParams));
    u32PlaneNum = pstChnRes->u32TotalMultiChnNum;
    s32Ret = 0;
    pstSubChnRes = NULL;
    for (u8PortId = 0; u8PortId < 4; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] != NULL)
        {
            CamOsMemset(&stModParaInfo, 0, sizeof(stModParaInfo));
            s32Ret = g_miSysInternalApis.mi_sys_GetModParaInfoArray(pstOutputTask->pastOutputPortBufInfo[u8PortId], &stModParaInfo);
            if (s32Ret != 0)
            {
                DBG_ERR(4449, "isp get ModPara ERR ! ret:%d\n", s32Ret);
            }
            CamOsMemset(&stCus3AParams, 0, sizeof(stCus3AParams));
            stModParaInfo.u8SnrNum = (u8)u32PlaneNum;
            for (u32PlaneId = 0; u32PlaneId != u32PlaneNum; u32PlaneId++)
            {
                MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneId, &pstSubChnRes);
                if (pstSubChnRes->eSensorBindId == 0)
                {
                    if (!(pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1))
                    {
                        return s32Ret;
                    }
                    ISP_DBG_PRINT(4458, "not bind vif or invalid sensor!\n");
                    return s32Ret;
                }
                if (DRV_ISP_GetModParaInfoCus3aParam(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &stCus3AParams) != 0)
                {
                    DBG_ERR(4465, "dev%d chn%d Get Cus3AParam ERR! NeedIspInputCfg: %d\n", pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstSubChnRes->bNeedIspInputCfg);
                    return s32Ret;
                }
                stModParaInfo.stParaInfos[pstSubChnRes->u32PlaneIndexShift].u32SensorId = pstSubChnRes->eSensorBindId;
                stModParaInfo.stParaInfos[pstSubChnRes->u32PlaneIndexShift].u32IspGain = stCus3AParams.ispGain;
                stModParaInfo.stParaInfos[pstSubChnRes->u32PlaneIndexShift].u32IsoGain = stCus3AParams.isoGain;
                stModParaInfo.stParaInfos[pstSubChnRes->u32PlaneIndexShift].u32SensorGain = stCus3AParams.snrGain;
                stModParaInfo.stParaInfos[pstSubChnRes->u32PlaneIndexShift].u32Fps = stCus3AParams.curFps;
                stModParaInfo.stParaInfos[pstSubChnRes->u32PlaneIndexShift].u32Shutter = stCus3AParams.snrShutter;
                stModParaInfo.stParaInfos[pstSubChnRes->u32PlaneIndexShift].u32HistDelayIndex = stCus3AParams.histDelayIndex;
                if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1)
                {
                    ISP_DBG_PRINT(4477, "senorid: %d, gain[iso: %u isp: %u snr:%u], fps: %u shutter: %u, histDelayIndex: %u, shift: %d\n", pstSubChnRes->eSensorBindId, stCus3AParams.isoGain, stCus3AParams.ispGain, stCus3AParams.snrGain, stCus3AParams.curFps, stCus3AParams.snrShutter, stCus3AParams.histDelayIndex, pstSubChnRes->u32PlaneIndexShift);
                }
            }
            if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1)
            {
                ISP_DBG_PRINT(4483, "u8SnrNum: %d; portId: %d  u64Pts: %llu\n", stModParaInfo.u8SnrNum, u8PortId, pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts);
            }
            s32Ret = g_miSysInternalApis.mi_sys_PutModParaInfoArray(pstOutputTask->pastOutputPortBufInfo[u8PortId], &stModParaInfo);
            if (s32Ret != 0)
            {
                DBG_ERR(4488, "isp put ModPara ERR! ret: %d\n", s32Ret);
            }
        }
    }
    return s32Ret;
}
