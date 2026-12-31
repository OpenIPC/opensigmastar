#include <linux/string.h>
#include "mi_ldc_dis.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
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
#include "mi_sensor_datatype.h"
#include "../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../sensor/hal/chip/iford/inc/hal_sensor_if.h"
#include "../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "sensor/mi_sensor_internal.h"
#include "mi_ldc_log.h"

static MI_S32 _MI_LDC_DIS_InitInstRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);



void MI_LDC_DIS_WaitTaskDone(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_DEV ldcDevId)
{
    MI_BOOL bVar1;
    MI_U32 MVar2;
    MI_SYS_DRV_HANDLE pvVar3;
    int iVar4;
    mi_ldc_DisEventPool_t *pmVar5;
    s8 cVar6;
    MI_LDC_IMPL_DisDevRes_t *pMVar7;

    pMVar7 = pstChnInfo->stDisInfo.pstDisDevRes;
    cVar6 = '\v';
    while ( 1 )
    {
        pmVar5 = pstChnInfo->pstDisPool;
        if ((pmVar5->s8WrSeqNum < pmVar5->s8SubmitNum) || ((int)((u32)(u8)(pmVar5->s8WrSeqNum ^ pmVar5->s8SubmitNum) << 0x18) < 0))
        {
            MVar2 = MI_LDC_DIS_NeedCmdqSize();
            pvVar3 = pMVar7->hDevSysHandle;
            if (MVar2 == 0)
            {
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pvVar3,0,-1,0);
                bVar1 = 0;
            }
            else
            {
                bVar1 = 0;
                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pvVar3,0,-1,1);
            }
        }
        else
            bVar1 = 1;
        iVar4 = CamOsAtomicRead(&pstChnInfo->stDisAtomAlgo);
        if (iVar4 != 0)
        {
            bVar1 = 0;
            CamOsConditionWakeUpAll(&pstChnInfo->stWaitDisCallBack);
        }
        MI_LDC_COMMON_ChannelLockOperate(pstChnInfo,0,0,1);
        if (bVar1)
            break;
        cVar6 = cVar6 + -1;
        CamOsUsSleep(30000);
        MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)ldcDevId,pstChnInfo->u16ChnId,0);
        if (cVar6 == 0)
        {
            pmVar5 = pstChnInfo->pstDisPool;
            DBG_INFO(160, "chn:%d dis-mode:%d fails to complete the task within %uus, submit:%d, wr:%d, rd:%d\n", (u32)pstChnInfo->u16ChnId, pstChnInfo->pstInternalChnParam[1].eInputBindType, 330000, (int)pmVar5->s8SubmitNum, (int)pmVar5->s8WrSeqNum, (int)pmVar5->s8RdSeqNum);
            return;
        }
    }
    MI_LDC_COMMON_ChannelLockOperate(NULL,(MI_U8)ldcDevId,pstChnInfo->u16ChnId,0);
}

static MI_S32 _MI_LDC_DIS_GyroInitHwRes(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    return 0;
}

static MI_S32 _MI_LDC_DIS_GyroDeInitHwRes(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    return _MI_LDC_DIS_GyroInitHwRes(pstDisDevRes);
}


static MI_LDC_IMPL_TaskStatus_e _MI_LDC_DIS_GyroCheckHwDone(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, MI_U16 u16CheckFence, MI_U16 u16DoneFence)
{
    return E_MI_LDC_TASK_DONE;
}

static MI_LDC_IMPL_TaskStatus_e _MI_LDC_DIS_GyroCheckAlgoDone(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, MI_U16 u16CheckFence, MI_U16 u16DoneFence, MI_S8 s8CurRdSeqNum)
{
    u32 uVar1;
    u32 uVar2;
    mi_ldc_DisEventPool_t *pmVar3;
    MI_BOOL bVar4;

    pmVar3 = pstChnInfo->pstDisPool;
    uVar1 = (u32)s8CurRdSeqNum;
    if (((int)uVar1 < (int)pmVar3->s8RdSeqNum) || ((int)(uVar1 ^ (u32)(u8)pmVar3->s8RdSeqNum << 0x18) < 0))
    {
        uVar1 = uVar1 & 0x7f;
        uVar2 = (u8)pmVar3->s8WrSeqNum & 0x7f;
        if ((pmVar3->s8WrSeqNum & 0x7fU) < (pmVar3->s8RdSeqNum & 0x7fU))
            uVar2 = uVar2 + 0x80;
        bVar4 = ((u8)pmVar3->s8WrSeqNum & 0x7f) < uVar1;
        if (bVar4)
            uVar1 = 0x80 - uVar1;
        if (!bVar4)
            uVar1 = -uVar1;
        if ((int)(uVar2 - ((u8)pmVar3->s8RdSeqNum & 0x7f)) < (int)(((u8)pmVar3->s8WrSeqNum & 0x7f) + uVar1))
        {
            if (pmVar3->stEventData[(u8)s8CurRdSeqNum & 7].s32AlgoResult != 0)
                return E_MI_LDC_TASK_DROP;
            return E_MI_LDC_TASK_DONE;
        }
    }
    return E_MI_LDC_TASK_BUSY;
}

static MI_S32 _MI_LDC_DIS_GyroResetHw(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    return _MI_LDC_DIS_GyroInitHwRes(pstDisDevRes);
}


static MI_S32 _MI_LDC_DIS_GyroCreateInstance(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    int *piVar2;
    mi_ldc_DisEventPool_t *pmVar3;
    MI_S32 MVar4;
    MI_LDC_IMPL_DisDevRes_t *pMVar5;
    CamOsRwsem_t *p0;
    int iVar6;
    MI_SNR_INTERNAL_Info_t stSnrInfo;

    pMVar5 = pstChnInfo->stDisInfo.pstDisDevRes;
    piVar2 = pMVar5->pPrivateData;
    memset(&stSnrInfo,0,0x1c);
    DBG_ENTER(888, "");
    if (pstChnInfo->stDisInfo.bCreated == 0)
    {
        if ((pstChnInfo->pstInternalChnParam)->eWorkMode - MI_LDC_WORKMODE_DIS < 2)
        {
            p0 = &pMVar5->stRwLock;
            iVar6 = *piVar2;
            DBG_INFO(902, "get snr pad :%d, ispdev:%d ispchn:%d", iVar6, (u32)pstChnInfo->stBindInModeInfo.u8DevId, (u32)pstChnInfo->stBindInModeInfo.u16ChnId);
            CamOsRwsemDownWrite(p0);
            if ((g_mi_sensor_internal_apis.mi_sensor_GetSnrInfo != NULL) && (MVar4 = g_mi_sensor_internal_apis.mi_sensor_GetSnrInfo(iVar6 - 1,&stSnrInfo), MVar4 == 0))
            {
                ((pstChnInfo->pstDisPool)->stDisalgoAttr).stEisAlgoAttr.u16TotalLines = (MI_U16)stSnrInfo.u32FrameLengthLine;
                ((pstChnInfo->pstDisPool)->stDisalgoAttr).stEisAlgoAttr.u16VbLines = (MI_U16)stSnrInfo.u32FrameLengthLine - (short)stSnrInfo.u32FrameActiveLine;
                ((pstChnInfo->pstDisPool)->stDisalgoAttr).stEisAlgoAttr.u16CellWidth = (MI_U16)stSnrInfo.u32PixelSize;
                ((pstChnInfo->pstDisPool)->stDisalgoAttr).stEisAlgoAttr.u16CellHeight = (MI_U16)stSnrInfo.u32PixelSize;
                ((pstChnInfo->pstDisPool)->stDisalgoAttr).stEisAlgoAttr.u32RowTime = stSnrInfo.u32RowTime;
                ((pstChnInfo->pstDisPool)->stDisalgoAttr).stEisAlgoAttr.u32FocalLength_X = pstChnInfo->pstInternalChnParam[1].s32CenterXOffset;
                ((pstChnInfo->pstDisPool)->stDisalgoAttr).stEisAlgoAttr.u32FocalLength_Y = pstChnInfo->pstInternalChnParam[1].s32CenterYOffset;
                pmVar3 = pstChnInfo->pstDisPool;
                DBG_INFO(928, "eisInstid:0 totalLine:%d Acline:%d VbLine:%d CellW:%d CellH:%d RowTime:%d focallen(%d %d)", (u32)pmVar3->stDisalgoAttr.stEisAlgoAttr.u16TotalLines, stSnrInfo.u32FrameActiveLine, (u32)pmVar3->stDisalgoAttr.stEisAlgoAttr.u16VbLines, (u32)pmVar3->stDisalgoAttr.stEisAlgoAttr.u16CellWidth, (u32)pmVar3->stDisalgoAttr.stEisAlgoAttr.u16CellHeight, pmVar3->stDisalgoAttr.stEisAlgoAttr.u32RowTime, pmVar3->stDisalgoAttr.stEisAlgoAttr.u32FocalLength_X, pmVar3->stDisalgoAttr.stEisAlgoAttr.u32FocalLength_Y);
                pstChnInfo->stDisInfo.bCreated = 1;
                CamOsRwsemUpWrite(p0);
                MVar4 = 0;
                DBG_EXIT_OK(941, "");
                return MVar4;
            }
            MVar4 = MI_ERR_LDC_FAIL;
            DBG_ERR(912, "failed to get snr pad info\n");
            CamOsRwsemUpWrite(p0);
        }
        else
        {
            DBG_EXIT_OK(897, "");
            MVar4 = 0;
        }
    }
    else
    {
        MVar4 = 0;
        DBG_EXIT_OK(891, "");
    }
    DBG_EXIT_OK(947, "");
    return MVar4;
}

static MI_S32 _MI_LDC_DIS_GyroDestroyInstance(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    return _MI_LDC_DIS_GyroInitHwRes((MI_LDC_IMPL_DisDevRes_t *)pstChnInfo);
}


static MI_S32 _MI_LDC_DIS_GyroSetAlgoInitParam(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    mi_ldc_DisEventPool_t *pmVar1;

    pmVar1 = pstChnInfo->pstDisPool;
    if (pmVar1->stDisalgoAttr.bReady == 0)
    {
        pmVar1->stDisalgoAttr.s32EisLogLevel = 1;
        CamOsSmpMemoryBarrier();
        ((pstChnInfo->pstDisPool)->stDisalgoAttr).bReady = 1;
        CamOsConditionWakeUpAll(&pstChnInfo->stWaitDisCallBack);
    }
    return 0;
}

static MI_S32 _MI_LDC_DIS_GyroSetParam(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_ldc_DisEventData_t *pstDisData, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_IMPL_DisParam_t *pstDisParam)
{
    MI_S32 MVar2;
    u16 uVar4;
    MI_U32 *pMVar5;
    mi_ldc_DisEventPool_t *pmVar6;
    u32 uVar7;
    MI_SYS_ModParaInfoArray_t stModParaInfo;

    pMVar5 = pstDisDevRes->pPrivateData;
    memset(&stModParaInfo,0,0xe4);
    DBG_ENTER(994, "");
    pmVar6 = pstChnInfo->pstDisPool;
    if (pstChnInfo->pstInternalChnParam[1].eInputBindType == 0)
    {
        uVar4 = 1;
    }
    else
        uVar4 = (u16)(pmVar6->stDisalgoAttr.bGMEBypass == 1);
    pmVar6->stDisalgoAttr.stEisAlgoAttr.u16SuspendMatrix = uVar4;
    MVar2 = g_mi_sys_internal_apis.mi_sys_GetModParaInfoArray (pstInputTask->pastInputPortBufInfo[0],&stModParaInfo);
    if ((MVar2 == 0) && (stModParaInfo.u8SnrNum != 0))
    {
        *pMVar5 = stModParaInfo.stParaInfos[0].u32SensorId;
        pMVar5[2] = stModParaInfo.stParaInfos[0].u32Fps;
        pMVar5[1] = stModParaInfo.stParaInfos[0].u32Shutter;
        MVar2 = _MI_LDC_DIS_InitInstRes(pstChnInfo);
        if (MVar2 == 0)
        {
            if (pstChnInfo->pstInternalChnParam[1].eInputBindType == 0)
            {
                uVar4 = 1;
            }
            else
                uVar4 = (u16)(((pstChnInfo->pstDisPool)->stDisalgoAttr).bGMEBypass == 1);
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u16SuspendMatrix = uVar4;
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u16InputWidth = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Width;
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u16InputHeight = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height;
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u16OutputWidth = pstChnInfo->stOutPortInfo[0].stPortMode.u16Width;
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u16OutputHeight = pstChnInfo->stOutPortInfo[0].stPortMode.u16Height;
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u32FocalLength_X = pstChnInfo->pstInternalChnParam[1].s32CenterXOffset;
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u32FocalLength_Y = pstChnInfo->pstInternalChnParam[1].s32CenterYOffset;
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u32UserSliceNum = *(MI_U32 *)((u8 *)&pstChnInfo->pstInternalChnParam[1].stCalibInfo + 0x1c);
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u32ShutterDuration = pMVar5[1];
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u16FrameRate = (MI_U16)pMVar5[2];
            pmVar6->stDisalgoAttr.stEisAlgoAttr.u16UserMatrixOn = 1;
            CamOsMemcpy(pmVar6->stDisalgoAttr.stEisAlgoAttr.as32UserMatrix, &pstChnInfo->pstInternalChnParam[1].eMountMode,0x24);
            uVar7 = *(u32 *)((int)&pstDisData->u64Pts + 4);
            *(int *)&pmVar6->stDisalgoAttr.stEisAlgoAttr.u64Pts = (int)pstDisData->u64Pts;
            *(u32 *)((int)&pmVar6->stDisalgoAttr.stEisAlgoAttr.u64Pts + 4) = uVar7;
            DBG_DEBUG(1055, "dis param: usermatrix:%d shutter%d fps:%d pts:%llu focallen:%d %d input:%d %d output:%d %d", (u32)pmVar6->stDisalgoAttr.stEisAlgoAttr.u16UserMatrixOn, pmVar6->stDisalgoAttr.stEisAlgoAttr.u32ShutterDuration, (u32)pmVar6->stDisalgoAttr.stEisAlgoAttr.u16FrameRate, pmVar6->stDisalgoAttr.stEisAlgoAttr.u64Pts, pmVar6->stDisalgoAttr.stEisAlgoAttr.u32FocalLength_X, pmVar6->stDisalgoAttr.stEisAlgoAttr.u32FocalLength_Y, (u32)pmVar6->stDisalgoAttr.stEisAlgoAttr.u16InputWidth, (u32)pmVar6->stDisalgoAttr.stEisAlgoAttr.u16InputHeight, (u32)pmVar6->stDisalgoAttr.stEisAlgoAttr.u16OutputWidth, (u32)pmVar6->stDisalgoAttr.stEisAlgoAttr.u16OutputHeight);
            pstDisParam->pstDisData = pstDisData;
            DBG_EXIT_OK(1068, "");
            return 0;
        }
        DBG_ERR(1021, "fail to create inst, ret:%d\n\n", MVar2);
    }
    else
    {
        DBG_ERR(1010, "eis mode no support none isp module, or port is not bind try later, ret[0x%x]\n\n", MVar2);
    }
    return MI_ERR_LDC_FAIL;
}

static MI_S32 _MI_LDC_DIS_GyroTrigger(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_DisParam_t *pstDisParam)
{
    return 0;
}

static MI_S32 _MI_LDC_DIS_DemoInitHwRes(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    return _MI_LDC_DIS_GyroInitHwRes(pstDisDevRes);
}


static MI_S32 _MI_LDC_DIS_DemoDeInitHwRes(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    return _MI_LDC_DIS_GyroInitHwRes(pstDisDevRes);
}


static MI_LDC_IMPL_TaskStatus_e _MI_LDC_DIS_DemoCheckHwDone(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, MI_U16 u16CheckFence, MI_U16 u16DoneFence)
{
    return _MI_LDC_DIS_GyroCheckHwDone(pstDisDevRes, pstChnInfo, pstDrvCMDQ, u16CheckFence, u16DoneFence);
}


static MI_LDC_IMPL_TaskStatus_e _MI_LDC_DIS_DemoCheckAlgoDone(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, MI_U16 u16CheckFence, MI_U16 u16DoneFence, MI_S8 s8CurRdSeqNum)
{
    return _MI_LDC_DIS_GyroCheckAlgoDone(pstDisDevRes,pstChnInfo,pstDrvCMDQ,u16CheckFence,u16DoneFence,s8CurRdSeqNum);
}

static MI_S32 _MI_LDC_DIS_DemoResetHw(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    return _MI_LDC_DIS_GyroInitHwRes(pstDisDevRes);
}


static MI_S32 _MI_LDC_DIS_DemoCreateInstance(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    return _MI_LDC_DIS_GyroInitHwRes((MI_LDC_IMPL_DisDevRes_t *)pstChnInfo);
}


static MI_S32 _MI_LDC_DIS_DemoDestroyInstance(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    return _MI_LDC_DIS_GyroInitHwRes((MI_LDC_IMPL_DisDevRes_t *)pstChnInfo);
}


static MI_S32 _MI_LDC_DIS_DemoSetAlgoInitParam(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    mi_ldc_DisEventPool_t *pmVar1;

    pmVar1 = pstChnInfo->pstDisPool;
    if (pmVar1->stDisalgoAttr.bReady == 0)
    {
        pmVar1->stDisalgoAttr.u16SrcFrameHeight = pstChnInfo->stSrcWin.u16Height;
        ((pstChnInfo->pstDisPool)->stDisalgoAttr).u16SrcFrameWidth = pstChnInfo->stSrcWin.u16Width;
        ((pstChnInfo->pstDisPool)->stDisalgoAttr).u8CropRatio = (MI_U8)pstChnInfo->pstInternalChnParam[1].s32FisheyeRadius;
        ((pstChnInfo->pstDisPool)->stDisalgoAttr).eSceneType = MI_LDC_DIS_FIX_SCENE;
        ((pstChnInfo->pstDisPool)->stDisalgoAttr).bOnlySclCrop = 1;
        CamOsSmpMemoryBarrier();
        ((pstChnInfo->pstDisPool)->stDisalgoAttr).bReady = 1;
        CamOsConditionWakeUpAll(&pstChnInfo->stWaitDisCallBack);
    }
    return 0;
}

static MI_S32 _MI_LDC_DIS_DemoSetParam(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_ldc_DisEventData_t *pstDisData, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_IMPL_DisParam_t *pstDisParam)
{
    _MI_LDC_DIS_InitInstRes(pstChnInfo);
    ((pstChnInfo->pstDisPool)->stDisalgoAttr).u8CropRatio = (MI_U8)pstChnInfo->pstInternalChnParam[1].s32FisheyeRadius;
    return 0;
}

static MI_S32 _MI_LDC_DIS_DemoTrigger(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_DisParam_t *pstDisParam)
{
    return _MI_LDC_DIS_GyroTrigger(pstDisDevRes, pstChnInfo, pstDisParam);
}


MI_S32 MI_LDC_DIS_InitHwRes(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    MI_S32 MVar1;

    if ((pstDisDevRes != NULL) && (pstDisDevRes->stDevOps.initHwRes != NULL))
    {
        MVar1 = pstDisDevRes->stDevOps.initHwRes(pstDisDevRes);
        return MVar1;
    }
    DBG_ERR(1217, "Don\'t support this operation!\n\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_DIS_DeInitHwRes(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    MI_S32 MVar1;

    if ((pstDisDevRes != NULL) && (pstDisDevRes->stDevOps.deInitHwRes != NULL))
    {
        MVar1 = pstDisDevRes->stDevOps.deInitHwRes(pstDisDevRes);
        return MVar1;
    }
    DBG_ERR(1225, "Don\'t support this operation!\n\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

static MI_S32 _MI_LDC_DIS_InitInstRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_S32 MVar1;
    MI_LDC_IMPL_DisDevRes_t *pMVar2;

    pMVar2 = pstChnInfo->stDisInfo.pstDisDevRes;
    if ((pMVar2 != NULL) && (pMVar2->stDevOps.initInstRes != NULL))
    {
        MVar1 = pMVar2->stDevOps.initInstRes(pstChnInfo);
        return MVar1;
    }
    DBG_ERR(1232, "Don\'t support this operation!\n\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

static MI_S32 _MI_LDC_DIS_DeInitInstRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_S32 MVar1;
    MI_LDC_IMPL_DisDevRes_t *pMVar2;

    pMVar2 = pstChnInfo->stDisInfo.pstDisDevRes;
    if ((pMVar2 != NULL) && (pMVar2->stDevOps.deInitInstRes != NULL))
    {
        MVar1 = pMVar2->stDevOps.deInitInstRes(pstChnInfo);
        return MVar1;
    }
    DBG_ERR(1241, "Don\'t support this operation!\n\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_LDC_IMPL_TaskStatus_e MI_LDC_DIS_CheckHwDone(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, MI_U16 u16CheckFence, MI_U16 u16DoneFence)
{
    MI_LDC_IMPL_TaskStatus_e MVar1;

    if ((pstDisDevRes != NULL) && (pstDisDevRes->stDevOps.checkHwDone != NULL))
    {
        MVar1 = pstDisDevRes->stDevOps.checkHwDone(pstDisDevRes,pstChnInfo,pstDrvCMDQ,u16CheckFence,u16DoneFence);
        return MVar1;
    }
    DBG_ERR(1255, "Don\'t support this operation!\n\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_LDC_IMPL_TaskStatus_e MI_LDC_DIS_CheckAlgoDone(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, struct MHAL_CMDQ_CmdqInterface_s *pstDrvCMDQ, MI_U16 u16CheckFence, MI_U16 u16DoneFence, MI_S8 s8CurRdSeqNum)
{
    int iVar1;
    MI_LDC_IMPL_TaskStatus_e MVar3;

    iVar1 = CamOsAtomicRead(&pstChnInfo->stDisAtomAlgo);
    if (iVar1 == 0)
    {
        DBG_WRN(1270, "chn[%u] stDisAtomAlgo == 0, possible abnormal timing\n\n", (u32)pstChnInfo->u16ChnId);
    }
    else
    {
        if ((pstDisDevRes != NULL) && (pstDisDevRes->stDevOps.checkAlgoDone != NULL))
        {
            MVar3 = pstDisDevRes->stDevOps.checkAlgoDone (pstDisDevRes,pstChnInfo,pstDrvCMDQ,u16CheckFence,u16DoneFence,s8CurRdSeqNum );
            return MVar3;
        }
        DBG_ERR(1274, "Don\'t support this operation!\n\n");
    }
    return E_MI_LDC_TASK_DROP;
}

MI_S32 MI_LDC_DIS_SetHwProcessParam(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_ldc_DisEventData_t *pstDisData, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_IMPL_DisParam_t *pstDisParam)
{
    MI_S32 MVar1;

    if ((pstDisDevRes != NULL) && (pstDisDevRes->stDevOps.setHwProcessParam != NULL))
    {
        MVar1 = pstDisDevRes->stDevOps.setHwProcessParam (pstDisDevRes,pstChnInfo,pstDisData,pstInputTask,pstOutputTask,pstDisParam);
        return MVar1;
    }
    DBG_ERR(1288, "Don\'t support this operation!\n\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_DIS_TriggerHw(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_DisParam_t *pstDisParam)
{
    MI_S32 MVar1;

    if ((pstDisDevRes != NULL) && (pstDisDevRes->stDevOps.triggerHw != NULL))
    {
        MVar1 = pstDisDevRes->stDevOps.triggerHw(pstDisDevRes,pstChnInfo,pstDisParam);
        return MVar1;
    }
    DBG_ERR(1299, "Don\'t support this operation!\n\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_DIS_GetHwExpInfo(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    MI_S32 MVar1;
    void (*p_Var2)(MI_LDC_IMPL_DisDevRes_t *);

    if ((pstDisDevRes == NULL) || (p_Var2 = pstDisDevRes->stDevOps.getHwExpInfo, p_Var2 == NULL))
    {
        DBG_ERR(1307, "Don\'t support this operation!\n\n");
        MVar1 = MI_ERR_LDC_NOT_SUPPORT;
    }
    else
    {
        (*p_Var2)(pstDisDevRes);
        MVar1 = 0;
    }
    return MVar1;
}

MI_S32 MI_LDC_DIS_ResetHw(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    MI_S32 MVar1;

    if ((pstDisDevRes != NULL) && (pstDisDevRes->stDevOps.resetHw != NULL))
    {
        MVar1 = pstDisDevRes->stDevOps.resetHw(pstDisDevRes);
        return MVar1;
    }
    DBG_ERR(1316, "Don\'t support this operation!\n\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_DIS_DumpDebugFile(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_ldc_DisEventData_t *pstDisData, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_S8 *pPath)
{
    MI_S32 MVar1;

    if (((pstDisDevRes != NULL) && (pstDisDevRes->stDevOps.dumpFile != NULL)) && (pPath != NULL))
    {
        MVar1 = pstDisDevRes->stDevOps.dumpFile(pstChnInfo,pstDisData,pstInputTask,pPath);
        return MVar1;
    }
    DBG_ERR(1327, "Don\'t support this operation!\n\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

MI_S32 MI_LDC_DIS_SetAlgoInitParam(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_S32 MVar1;

    if ((pstDisDevRes != NULL) && (pstDisDevRes->stDevOps.setAlgoInitParam != NULL))
    {
        MVar1 = pstDisDevRes->stDevOps.setAlgoInitParam(pstDisDevRes,pstChnInfo);
        return MVar1;
    }
    DBG_ERR(1336, "Don\'t support this operation!\n\n");
    return MI_ERR_LDC_NOT_SUPPORT;
}

static MI_S32 _MI_LDC_DIS_RegisterRes(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes, MI_LDC_DISMode_e eDisMode)
{
    void *pvVar1;
    u32 v3;

    if (eDisMode == MI_LDC_DIS_GYRO)
    {
        pvVar1 = CamOsMemCalloc(1,0xc);
        pstDisDevRes->pPrivateData = pvVar1;
        if (pvVar1 == NULL)
        {
            DBG_ERR(1353, "Can\'t alloc buffer for eis private data\n\n");
            return MI_ERR_LDC_NOMEM;
        }
        pstDisDevRes->stDevOps.dumpFile = (void *)0x0;
        pstDisDevRes->stDevOps.getHwExpInfo = NULL;
        pstDisDevRes->stDevOps.initHwRes = _MI_LDC_DIS_GyroInitHwRes;
        pstDisDevRes->stDevOps.deInitHwRes = _MI_LDC_DIS_GyroDeInitHwRes;
        pstDisDevRes->stDevOps.initInstRes = _MI_LDC_DIS_GyroCreateInstance;
        pstDisDevRes->stDevOps.deInitInstRes = _MI_LDC_DIS_GyroDestroyInstance;
        pstDisDevRes->stDevOps.checkHwDone = _MI_LDC_DIS_GyroCheckHwDone;
        pstDisDevRes->stDevOps.checkAlgoDone = _MI_LDC_DIS_GyroCheckAlgoDone;
        pstDisDevRes->stDevOps.resetHw = _MI_LDC_DIS_GyroResetHw;
        pstDisDevRes->stDevOps.setHwProcessParam = _MI_LDC_DIS_GyroSetParam;
        pstDisDevRes->stDevOps.triggerHw = _MI_LDC_DIS_GyroTrigger;
        pstDisDevRes->stDevOps.setAlgoInitParam = _MI_LDC_DIS_GyroSetAlgoInitParam;
    }
    else if (1 < eDisMode - MI_LDC_DIS_GME_6DOF)
    {
        if (eDisMode == MI_LDC_DIS_NONE)
        {
            pstDisDevRes->pPrivateData = NULL;
            pstDisDevRes->stDevOps.getHwExpInfo = NULL;
            pstDisDevRes->stDevOps.initHwRes = _MI_LDC_DIS_DemoInitHwRes;
            pstDisDevRes->stDevOps.deInitHwRes = _MI_LDC_DIS_DemoDeInitHwRes;
            pstDisDevRes->stDevOps.initInstRes = _MI_LDC_DIS_DemoCreateInstance;
            pstDisDevRes->stDevOps.deInitInstRes = _MI_LDC_DIS_DemoDestroyInstance;
            pstDisDevRes->stDevOps.checkHwDone = _MI_LDC_DIS_DemoCheckHwDone;
            pstDisDevRes->stDevOps.checkAlgoDone = _MI_LDC_DIS_DemoCheckAlgoDone;
            pstDisDevRes->stDevOps.resetHw = _MI_LDC_DIS_DemoResetHw;
            pstDisDevRes->stDevOps.setHwProcessParam = _MI_LDC_DIS_DemoSetParam;
            pstDisDevRes->stDevOps.triggerHw = _MI_LDC_DIS_DemoTrigger;
            pstDisDevRes->stDevOps.dumpFile = (void *)0x0;
            pstDisDevRes->stDevOps.setAlgoInitParam = _MI_LDC_DIS_DemoSetAlgoInitParam;
            v3 = 0;
        }
        else
        {
            pstDisDevRes->pPrivateData = NULL;
            v3 = MI_ERR_LDC_NOT_SUPPORT;
            CamOsMemset(&pstDisDevRes->stDevOps,0,0x30);
        }
        goto LAB_600040d6;
    }
    v3 = 0;
LAB_600040d6:
    DBG_KMSG(1422, "dis type[%u] s32Ret[0x%x]\n", eDisMode, v3);
    return v3;
}

static void _MI_LDC_DIS_UnRegisterRes(MI_LDC_IMPL_DisDevRes_t *pstDisDevRes)
{
    CamOsMemset(&pstDisDevRes->stDevOps,0,0x30);
    if (pstDisDevRes->pPrivateData != NULL)
    {
        CamOsMemRelease(pstDisDevRes->pPrivateData);
        return;
    }
}

void MI_LDC_DIS_SetTSMRes(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_BOOL bStart)
{
    u8 bVar1;
    u8 bVar2;
    MI_LDC_IMPL_DisDevRes_t *pMVar3;

    pMVar3 = pstChnInfo->stDisInfo.pstDisDevRes;
    bVar2 = pMVar3->u8BMCheckChnStart;
    bVar1 = (u8)(1 << (pstChnInfo->u16ChnId & 0xff));
    if (bStart == 1)
    {
        bVar2 = bVar2 | bVar1;
    }
    else
        bVar2 = bVar2 & ~bVar1;
    pMVar3->u8BMCheckChnStart = bVar2;
}

MI_S32 MI_LDC_DIS_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, const MI_LDC_IMPL_DevInfo_t *const pstLdcDevInfo)
{
    MI_LDC_IMPL_ModRes_t *pMVar2;
    MI_S32 v2;
    MI_LDC_IMPL_DisDevRes_t *pstDisDevRes;

    DBG_ENTER(1452, "\n");
    pMVar2 = MI_LDC_COMMON_GetLdcModRes();
    ((pstChnInfo->pstDisPool)->stDisalgoAttr).eDisMode = pstChnInfo->pstInternalChnParam[1].eInputBindType;
    pstDisDevRes = pMVar2->stDisDevRes;
    if (pMVar2->stDisDevRes[0].u32MagicNumber == 0x56566667)
    {
        if (pstChnInfo->stDisInfo.pstDisDevRes == NULL)
            pstChnInfo->stDisInfo.pstDisDevRes = pstDisDevRes;
        v2 = 0;
        pMVar2->stDisDevRes[0].u8BMCheckChnStart = (u8)(1 << (pstChnInfo->u16ChnId & 0xff)) | pMVar2->stDisDevRes[0].u8BMCheckChnStart;
        MI_LDC_DIS_SetAlgoInitParam(pstDisDevRes,pstChnInfo);
        DBG_EXIT_OK(1472, "Dis[%d] hw already init", pMVar2->stDisDevRes[0].eDisMode);
    }
    else
    {
        pMVar2->stDisDevRes[0].eDisMode = pstChnInfo->pstInternalChnParam[1].eInputBindType;
        v2 = _MI_LDC_DIS_RegisterRes(pstDisDevRes,pstChnInfo->pstInternalChnParam[1].eInputBindType);
        if (v2 == 0)
        {
            v2 = MI_LDC_DIS_InitHwRes(pstDisDevRes);
            if (v2 == 0)
            {
                MI_LDC_DIS_SetAlgoInitParam(pstDisDevRes,pstChnInfo);
                CamOsRwsemInit(&pMVar2->stDisDevRes[0].stRwLock);
                CamOsAtomicSet(&pstChnInfo->stDisAtomHw,0);
                CamOsAtomicSet(&pstChnInfo->stDisAtomAlgo,0);
                pMVar2->stDisDevRes[0].u32MagicNumber = 0x56566667;
                pMVar2->stDisDevRes[0].u8BMCheckChnStart = (u8)(1 << (pstChnInfo->u16ChnId & 0xff)) | pMVar2->stDisDevRes[0].u8BMCheckChnStart;
                pstChnInfo->stDisInfo.pstDisDevRes = pstDisDevRes;
                pMVar2->stDisDevRes[0].hDevSysHandle = pstLdcDevInfo->hDevSysHandle;
                DBG_EXIT_OK(1501, "Init dis type[%u] success\n", pMVar2->stDisDevRes[0].eDisMode);
                return 0;
            }
            DBG_ERR(1488, "failed to init dis hw resource, ret[%d]\n\n", v2);
            _MI_LDC_DIS_UnRegisterRes(pstDisDevRes);
        }
        else
            DBG_ERR(1481, "failed to register dis hw resource, ret[%d]\n\n", v2);
        DBG_EXIT_OK(1507, "\n");
    }
    return v2;
}

MI_S32 MI_LDC_DIS_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo)
{
    MI_LDC_IMPL_ModRes_t *pMVar2;
    MI_S32 v2;
    MI_LDC_IMPL_DisDevRes_t *pstDisDevRes;

    DBG_ENTER(1516, "\n");
    pMVar2 = MI_LDC_COMMON_GetLdcModRes();
    pstDisDevRes = pMVar2->stDisDevRes;
    if (pMVar2->stDisDevRes[0].u32MagicNumber == 0x56566667)
    {
        _MI_LDC_DIS_DeInitInstRes(pstChnInfo);
        if (pMVar2->stDisDevRes[0].u8BMCheckChnStart == 0)
        {
            v2 = MI_LDC_DIS_DeInitHwRes(pstDisDevRes);
            if (v2 != 0)
                DBG_ERR(1547, "failed to deinit dis hw resource, ret[%d]\n", v2);
            _MI_LDC_DIS_UnRegisterRes(pstDisDevRes);
            CamOsRwsemDeinit(&pMVar2->stDisDevRes[0].stRwLock);
            CamOsMemset(pstDisDevRes,0,100);
            DBG_EXIT_OK(1554, "\n");
        }
        else
        {
            DBG_KMSG(1539, "DIS HW resource have been used, bitmap[0x%x]\n", (u32)pMVar2->stDisDevRes[0].u8BMCheckChnStart);
            DBG_EXIT_OK(1540, "\n");
        }
    }
    else
        DBG_EXIT_OK(1529, "no created");
    return 0;
}

MI_S32 MI_LDC_DIS_Process(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_ldc_DisEventData_t *pstDisData)
{
    MI_LDC_IMPL_ChnInfo_t *pstChnInfo;
    MI_S32 MVar4;
    u32 uVar6;
    MI_LDC_IMPL_TimeTrace_t *pstTrace;
    MI_LDC_IMPL_DisDevRes_t *pstDisDevRes;
    MI_LDC_IMPL_DisParam_t stDisParam;

    pstChnInfo = MI_LDC_COMMON_GetLdcChnInfo(pstDevInfo->u8DevId,pstInputTask->u16ChnId);
    stDisParam.pstDisData = NULL;
    stDisParam.pPrivateData = NULL;
    DBG_INFO(1570, "dealing Pts:%llu ", pstInputTask->pastInputPortBufInfo[0]->u64Pts);
    if (pstChnInfo == NULL)
    {
        DBG_ERR(1574, "Can\'t find the channel info(dev[%u] chn[%u])\n\n", (u32)pstDevInfo->u8DevId, (u32)pstInputTask->u16ChnId);
        return MI_ERR_LDC_CHN_CREATED;
    }
    pstTrace = pstChnInfo->stDebug.stProcessTime;
    MI_LDC_COMMON_TraceTime(pstTrace,0);
    pstDisDevRes = pstChnInfo->stDisInfo.pstDisDevRes;
    uVar6 = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64Pts + 4);
    *(int *)&pstDisData->u64Pts = (int)pstInputTask->pastInputPortBufInfo[0]->u64Pts;
    *(u32 *)((int)&pstDisData->u64Pts + 4) = uVar6;
    MVar4 = MI_LDC_DIS_SetHwProcessParam(pstDisDevRes,pstChnInfo,pstDisData,pstInputTask,pstOutputTask,&stDisParam);
    if (MVar4 == 0)
    {
        MVar4 = MI_LDC_DIS_TriggerHw(pstDisDevRes,pstChnInfo,&stDisParam);
        if (MVar4 == 0)
            goto LAB_60004fe4;
        DBG_ERR(1599, "dev:%d chn:%d dis trigger fail, ret:%d\n\n", (u32)pstDevInfo->u8DevId, (u32)pstInputTask->u16ChnId, MVar4);
    }
    else
    {
        DBG_ERR(1590, "dev:%d chn:%d dis set param fail, ret:%d\n\n", (u32)pstDevInfo->u8DevId, (u32)pstInputTask->u16ChnId, MVar4);
    }
LAB_60004fe4:
    MI_LDC_COMMON_TraceTime(pstTrace,1);
    return MVar4;
}

void MI_LDC_DIS_InitDbgOps(MI_LDC_IMPL_DisDbgOps_t *pstDisDbgOps)
{
}
