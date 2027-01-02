#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_debug.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_internal.h"
#include "mi_vpe_ldc_internal.h"

mi_sys_TaskPrepareRes_e mi_ldc_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    return _MI_LDC_OnPreProcessInputTask(pstMHALCMDQ, pstInputTask, pstBufConfig, pUsrData);
}

mi_sys_TaskStatus_e mi_ldc_EnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return _MI_LDC_EnqueueInputTask(pstMHALCMDQ, pstInputTask, pstOutputTask, pUsrData);
}

MI_S32 mi_ldc_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    return _MI_LDC_BarrierInputTask(pstMHALCMDQ, u32ChannelId, pUsrData);
}

mi_sys_TaskStatus_e mi_ldc_CheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    return _MI_LDC_CheckInputTaskStatus(pstMHALCMDQ, pstInputTask, u32MillsecAfterTaskEnqueued, pUsrData);
}

mi_sys_TaskStatus_e mi_ldc_DequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return _MI_LDC_DequeueInputTask(pstMHALCMDQ, pstInputTask, pUsrData);
}

mi_sys_TaskStatus_e mi_ldc_CheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    return _MI_LDC_CheckOutputTaskStatus(pstMHALCMDQ, pstOutputTask, u32MillsecAfterTaskEnqueuedvoid, pUsrData);
}

mi_sys_TaskStatus_e mi_ldc_DequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return _MI_LDC_DequeueOutputTask(pstMHALCMDQ, pstOutputTask, pUsrData);
}

MI_S32 mi_ldc_CreateOneChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_VPE_LdcAttr_t *pstLdcAttr, MI_LDC_ChnParam_t *pstLdcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_ChnAttr_t stChnAttr;

    memcpy(&stChnAttr, pstLdcAttr, sizeof(MI_LDC_ChnAttr_t));
    if (pstLdcAttr->eMode == E_MI_VPE_LDC_MODE_DIS)
    {
        stChnAttr.eMode = MI_LDC_WORKMODE_DIS_GYRO;
        if (pstLdcParam)
        {
            if (!pstLdcParam->pConfigAddr || !pstLdcParam->u32ConfigSize)
            {
                DBG_ERR(105, "invalid config buf, %llx, %d\n", pstLdcParam->pConfigAddr, pstLdcParam->u32ConfigSize);
                return -1;
            }
            pstLdcAttr->bUseProjection3x3Matrix = pstLdcParam->bUseProjection3x3Matrix;
            if (pstLdcParam->bUseProjection3x3Matrix)
            {
                memcpy(pstLdcAttr->as32Projection3x3Matrix, pstLdcParam->as32Projection3x3Matrix, sizeof(pstLdcAttr->as32Projection3x3Matrix));
            }
            if (pstLdcParam->u32FocalLengthX)
            {
                pstLdcAttr->u32FocalLengthX = pstLdcParam->u32FocalLengthX;
            }
            if (pstLdcParam->u32FocalLengthY)
            {
                pstLdcAttr->u32FocalLengthY = pstLdcParam->u32FocalLengthY;
            }
            pstLdcAttr->pConfigAddr = pstLdcParam->pConfigAddr;
            pstLdcAttr->u32ConfigSize = pstLdcParam->u32ConfigSize;
            if (pstLdcAttr->eInfoType == MI_LDC_MAPINFOTYPE_DISPMAP)
            {
                if (!pstLdcParam->stDispMapInfo.pXmapAddr || !pstLdcParam->stDispMapInfo.u32XmapSize)
                {
                    DBG_ERR(132, "Invalid Dispmap X map, %llx %d\n", pstLdcParam->stDispMapInfo.pXmapAddr, pstLdcParam->stDispMapInfo.u32XmapSize);
                    return -1;
                }
                if (!pstLdcParam->stDispMapInfo.pYmapAddr || !pstLdcParam->stDispMapInfo.u32YmapSize)
                {
                    DBG_ERR(138, "Invalid Dispmap Y map, %llx %d\n", pstLdcParam->stDispMapInfo.pYmapAddr, pstLdcParam->stDispMapInfo.u32YmapSize);
                    return -1;
                }
                pstLdcAttr->stDispMapInfo.pXmapAddr = pstLdcParam->stDispMapInfo.pXmapAddr;
                pstLdcAttr->stDispMapInfo.u32XmapSize = pstLdcParam->stDispMapInfo.u32XmapSize;
                pstLdcAttr->stDispMapInfo.pYmapAddr = pstLdcParam->stDispMapInfo.pYmapAddr;
                pstLdcAttr->stDispMapInfo.u32YmapSize = pstLdcParam->stDispMapInfo.u32YmapSize;
            }
            else if (pstLdcAttr->eInfoType == MI_LDC_MAPINFOTYPE_SENSORCALIB)
            {
                if (!pstLdcParam->stCalibInfo.pCalibPolyBinAddr || !pstLdcParam->stCalibInfo.u32CalibPolyBinSize)
                {
                    DBG_ERR(151, "Invalid Sensor Calib: %llx %d \n", pstLdcParam->stCalibInfo.pCalibPolyBinAddr, pstLdcParam->stCalibInfo.u32CalibPolyBinSize);
                    return -1;
                }
                pstLdcAttr->stCalibInfo.pCalibPolyBinAddr = pstLdcParam->stCalibInfo.pCalibPolyBinAddr;
                pstLdcAttr->stCalibInfo.u32CalibPolyBinSize = pstLdcParam->stCalibInfo.u32CalibPolyBinSize;
            }
        }
        if (!pstLdcAttr->pConfigAddr || !pstLdcAttr->u32ConfigSize)
        {
            DBG_ERR(164, "config, addr:%llx size:%d \n", pstLdcAttr->pConfigAddr, pstLdcAttr->u32ConfigSize);
            return -1;
        }
    }
    else
    {
        stChnAttr.eMode = MI_LDC_WORKMODE_LDC;
    }
    s32Ret = MI_LDC_IMPL_CreateDevice_External(devId);
    s32Ret |= MI_LDC_IMPL_CreateChannel_External(devId, chnId, &stChnAttr);

    return s32Ret;
}

MI_S32 mi_ldc_GetChannelParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_ChnParam_t *pstLdcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_LDC_ChnAttr_t stChnAttr;

    memset(&stChnAttr, 0, sizeof(MI_LDC_ChnAttr_t));
    s32Ret = MI_LDC_IMPL_GetChnAttr(devId, chnId, &stChnAttr);
    pstLdcParam->bBypass = stChnAttr.bBypass;
    pstLdcParam->bUseProjection3x3Matrix = stChnAttr.bUseProjection3x3Matrix;
    pstLdcParam->u32FocalLengthX = stChnAttr.u32FocalLengthX;
    pstLdcParam->u32FocalLengthY = stChnAttr.u32FocalLengthY;
    memcpy(pstLdcParam->as32Projection3x3Matrix, stChnAttr.as32Projection3x3Matrix, sizeof(pstLdcParam->as32Projection3x3Matrix));

    return s32Ret;
}

MI_S32 mi_ldc_DestroyOneChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_LDC_IMPL_DestroyChannel_External(devId, chnId);
    s32Ret |= MI_LDC_IMPL_DestroyDevice_External(devId);

    return s32Ret;
}

MI_S32 mi_ldc_StartChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_LDC_IMPL_StartChannel_External(devId, chnId);
}

MI_S32 mi_ldc_StopChannel(MI_LDC_DEV devId, MI_LDC_CHN chnId)
{
    return MI_LDC_IMPL_StopChannel_External(devId, chnId);
}

MI_S32 mi_ldc_SetConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, void *pCfgViraddr, MI_U32 u32Size)
{
    return MI_LDC_IMPL_SetConfig(devId, chnId, pCfgViraddr, u32Size);
}

MI_S32 mi_ldc_SetChnParam(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_VPE_LdcAttr_t *pstLdcAttr, MI_LDC_ChnParam_t *pstLdcParam)
{
    MI_LDC_ChnParam_t stChnParam;

    memset(&stChnParam, 0, sizeof(MI_LDC_ChnParam_t));
    if (pstLdcAttr->eMode != E_MI_VPE_LDC_MODE_DIS)
    {
        return -1;
    }
    if (pstLdcParam->pConfigAddr)
    {
        stChnParam.pConfigAddr = pstLdcParam->pConfigAddr;
        pstLdcAttr->pConfigAddr = pstLdcParam->pConfigAddr;
    }
    if (pstLdcParam->u32ConfigSize)
    {
        stChnParam.u32ConfigSize = pstLdcParam->u32ConfigSize;
        pstLdcAttr->u32ConfigSize = pstLdcParam->u32ConfigSize;
    }
    stChnParam.bBypass = pstLdcParam->bBypass;
    if (pstLdcParam->bUseProjection3x3Matrix)
    {
        stChnParam.bUseProjection3x3Matrix = pstLdcParam->bUseProjection3x3Matrix;
        pstLdcAttr->bUseProjection3x3Matrix = pstLdcParam->bUseProjection3x3Matrix;
        if (pstLdcParam->bUseProjection3x3Matrix)
        {
            memcpy(stChnParam.as32Projection3x3Matrix, pstLdcParam->as32Projection3x3Matrix, sizeof(stChnParam.as32Projection3x3Matrix));
            memcpy(pstLdcAttr->as32Projection3x3Matrix, pstLdcParam->as32Projection3x3Matrix, sizeof(pstLdcAttr->as32Projection3x3Matrix));
        }
    }
    if (pstLdcParam->u32FocalLengthX)
    {
        stChnParam.u32FocalLengthX = pstLdcParam->u32FocalLengthX;
        pstLdcAttr->u32FocalLengthX = pstLdcParam->u32FocalLengthX;
    }
    if (pstLdcParam->u32FocalLengthY)
    {
        stChnParam.u32FocalLengthY = pstLdcParam->u32FocalLengthY;
        pstLdcAttr->u32FocalLengthY = pstLdcParam->u32FocalLengthY;
    }
    if (pstLdcAttr->eInfoType == MI_LDC_MAPINFOTYPE_DISPMAP)
    {
        if (pstLdcParam->stDispMapInfo.pXmapAddr)
        {
            stChnParam.stDispMapInfo.pXmapAddr = pstLdcParam->stDispMapInfo.pXmapAddr;
            pstLdcAttr->stDispMapInfo.pXmapAddr = pstLdcParam->stDispMapInfo.pXmapAddr;
        }
        if (pstLdcParam->stDispMapInfo.u32XmapSize)
        {
            stChnParam.stDispMapInfo.u32XmapSize = pstLdcParam->stDispMapInfo.u32XmapSize;
            pstLdcAttr->stDispMapInfo.u32XmapSize = pstLdcParam->stDispMapInfo.u32XmapSize;
        }
        if (pstLdcParam->stDispMapInfo.pYmapAddr)
        {
            stChnParam.stDispMapInfo.pYmapAddr = pstLdcParam->stDispMapInfo.pYmapAddr;
            pstLdcAttr->stDispMapInfo.pYmapAddr = pstLdcParam->stDispMapInfo.pYmapAddr;
        }
        if (pstLdcParam->stDispMapInfo.u32YmapSize)
        {
            stChnParam.stDispMapInfo.u32YmapSize = pstLdcParam->stDispMapInfo.u32YmapSize;
            pstLdcAttr->stDispMapInfo.u32YmapSize = pstLdcParam->stDispMapInfo.u32YmapSize;
        }
    }
    else if (pstLdcAttr->eInfoType == MI_LDC_MAPINFOTYPE_SENSORCALIB)
    {
        if (pstLdcParam->stCalibInfo.pCalibPolyBinAddr)
        {
            stChnParam.stCalibInfo.pCalibPolyBinAddr = pstLdcParam->stCalibInfo.pCalibPolyBinAddr;
            pstLdcAttr->stCalibInfo.pCalibPolyBinAddr = pstLdcParam->stCalibInfo.pCalibPolyBinAddr;
        }
        if (pstLdcParam->stCalibInfo.u32CalibPolyBinSize)
        {
            stChnParam.stCalibInfo.u32CalibPolyBinSize = pstLdcParam->stCalibInfo.u32CalibPolyBinSize;
            pstLdcAttr->stCalibInfo.u32CalibPolyBinSize = pstLdcParam->stCalibInfo.u32CalibPolyBinSize;
        }
    }

    return MI_LDC_IMPL_SetChnParam(devId, chnId, &stChnParam);
}

MI_S32 mi_ldc_SetBatchViewConfig(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_Config_t *pCfg, MI_U32 u32CfgNum)
{
    return MI_LDC_IMPL_SetBatchViewConfig(devId, chnId, pCfg, u32CfgNum);
}

MI_S32 mi_ldc_GetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstGetOutputAttr)
{
    return MI_LDC_IMPL_GetOutputPortAttr(devId, chnId, pstGetOutputAttr);
}

MI_S32 mi_ldc_SetOutputPortAttr(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_LDC_OutputPortAttr_t *pstSetOutputAttr)
{
    return MI_LDC_IMPL_SetOutputPortAttr(devId, chnId, pstSetOutputAttr);
}

MI_S32 mi_ldc_RegisterIsrCallBk(LDC_ISR_CALLBK_FUNC LdcIsrCallBk)
{
    return MI_LDC_IMPL_RegisterLdcIsrCallBk(LdcIsrCallBk);
}

MI_S32 mi_ldc_ShowProcfs(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret |= _MI_Ldc_ProcOnDumpDevAttr(handle, u32DevId, pUsrData);
    s32Ret |= _MI_Ldc_ProcOnDumpChannelAttr(handle, u32DevId, pUsrData);
    s32Ret |= _MI_Ldc_ProcOnDumpInputPortAttr(handle, u32DevId, pUsrData);
    s32Ret |= _MI_Ldc_ProcOnDumpOutPortAttr(handle, u32DevId, pUsrData);

    return s32Ret;
}

MI_S32 mi_ldc_GetInputRect(MI_LDC_DEV devId, MI_LDC_CHN chnId, MI_SYS_WindowRect_t *pstSrcRect)
{
    return MI_LDC_IMPL_GetInputRect(devId, chnId, pstSrcRect);
}

MI_S32 mi_Ldc_ProcLdcBinDebug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return _MI_Ldc_ProcBinDebug(handle, u32DevId, argc, argv, pUsrData);
}

MI_S32 mi_Ldc_ProcDumpViewTableBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return _MI_Ldc_ProcDumpViewTableBin(handle, u32DevId, argc, argv, pUsrData);
}
