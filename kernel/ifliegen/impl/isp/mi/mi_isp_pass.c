extern MI_ISP_IMPL_ModuleRes_t g_stIspModRes;

void MI_ISP_PASS_SetDropFrameCnt(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, ISP_RotType_e eMhalIspRotType);
void MI_ISP_PASS_SetEnqueueMsg(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_IMPL_PassId_e ePassId, MI_BOOL bEnqueue);
MI_ISP_IMPL_PassCommonRes_t * MI_ISP_PASS_GetPassCommonRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId);
MI_U32 MI_ISP_PASS_SetSkipPass(MI_ISP_IMPL_ChnRes_t *pstChnRes);
MI_BOOL MI_ISP_PASS_GetFirstValidPass(MI_U32 u32SkipPass);
MI_S32 MI_ISP_PASS_GetSubChnResFromPlaneIndex(MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes, MI_U32 u32PlaneIdx, MI_ISP_IMPL_SubChnRes_t **pstSubChnRes);
MI_S32 MI_ISP_PASS_CalcOutputAllocSize(MI_SYS_WindowRect_t *pstOrgRect, MI_SYS_WindowRect_t *pstDstRect, MI_U32 u32MultiNum, MI_ISP_IMPL_BufLayout_e eIspBufLayout);
MI_S32 MI_ISP_PASS_EffectOverlap(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassInputRes_t *pstInputPortRes, MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes);
MI_S32 MI_ISP_IMPL_GetSwitchSensorId(MI_U32 eSnrPadId, MI_U32 *pu32CurSnrId, MI_U8 u8ZoomSnrId);
MI_S32 MI_ISP_IMPL_LockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo);
MI_S32 MI_ISP_IMPL_SetModParamsToSys(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
MI_S32 MI_ISP_IMPL_SwitchSensor(MI_U32 eSnrBindId, MI_U32 u32ZoomSnrId);
MI_S32 MI_ISP_IMPL_UnLockChn(MI_ISP_IMPL_ChnRes_t *pstChnnInfo);
MI_S32 MI_ISP_IMPL_VifInputMask(MI_U8 u8IspDevId, MI_BOOL bMask);
MI_S32 MI_ISP_IMPL_VifInputMaskRealtime(MI_U8 u8IspDevId, MI_BOOL bMask);
mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueuedvoid, void *pUsrData);
mi_sys_TaskStatus_e MI_ISP_PASS_OnEnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
mi_sys_TaskPrepareRes_e MI_ISP_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);

static MI_S32 _MI_ISP_PASS_IsNeedIspInputCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL ldcEnable;
    MI_U32 hdrExposureMask;
    ISP_RotType_e eMhalIspRotType;
    ISP_InputMode_e eTargetInput;
    MI_SYS_DataPrecision_e eDataPrecision;
    MI_U32 vifChn;
    SensorPlaneInfo_t planeInfo;
    u16 height;
    u16 rdmaStartX;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr;
    MI_BOOL y2bEnable;
    ISP_HDRType_e eHDRType;
    ISP_CompressMode_e eCompressMode;
    ISP_HDRFusionType_e eHDRFusionType;
    MI_ISP_3DNR_Level_e e3DNRLevel;
    MI_S32 rotExtraBuf;
    ISP_CrcMode_e crcMode;
    MI_ISP_3DNR_Level_e level;

    pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    eMhalIspRotType = E_ISP_ROT_TYPE_OFF;
    eTargetInput = E_ISP_INPUT_MODE_INVALID;
    eDataPrecision = E_MI_SYS_DATA_PRECISION_8BPP;
    MI_ISP_TRANS_GetMhalInputMode(pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode, pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat, &eTargetInput);
    if (DRV_ISP_IsSensorBindValid(pstSubChnRes->ispCfg.snrCfg.bindId))
    {
        vifChn = DRV_ISP_VifSnrPad2VifChn(pstSubChnRes->ispCfg.snrCfg.bindId);
        pstSubChnRes->ispCfg.snrCfg.vifChnId = vifChn;
        if (pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode != 4)
        {
            vifChn = (u8)(pstSubChnRes->ispCfg.inBufCfg.metaInfo >> 48);
        }
        DBG_INFO(795, "vif chn from meta: %u\n", vifChn);
    }
    else
    {
        vifChn = 255;
        pstSubChnRes->ispCfg.snrCfg.vifChnId = 255;
    }
    rdmaStartX = pstSubChnRes->u16RdmaStartX;
    if (pstSubChnRes->ispCfg.inCfg.format != (int)pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat || pstSubChnRes->ispCfg.inCfg.compressMode != (int)pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.eCompressMode || pstSubChnRes->ispCfg.inCfg.rect.x != rdmaStartX || (pstSubChnRes->ispCfg.inCfg.rect.w != (u32)pstPassCommonRes->stInputPortRes[0].stInputRect.u16Width + (u32)rdmaStartX || pstSubChnRes->ispCfg.inCfg.rect.h != pstPassCommonRes->stInputPortRes[0].stInputRect.u16Height || pstSubChnRes->ispCfg.inputMode != eTargetInput))
    {
        pstSubChnRes->ispCfg.needUpdate = true;
        pstSubChnRes->ispCfg.inCfg.format = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;
        eCompressMode = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.eCompressMode;
        pstSubChnRes->ispCfg.inCfg.rect.x = rdmaStartX;
        pstSubChnRes->ispCfg.inCfg.compressMode = eCompressMode;
        pstSubChnRes->ispCfg.inCfg.rect.w = rdmaStartX + pstPassCommonRes->stInputPortRes[0].stInputRect.u16Width;
        height = pstPassCommonRes->stInputPortRes[0].stInputRect.u16Height;
        pstSubChnRes->ispCfg.inputMode = eTargetInput;
        pstSubChnRes->ispCfg.inCfg.rect.h = height;
        MI_ISP_TRANS_PixelFormatToPrecision(pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat, &eDataPrecision);
        pstSubChnRes->ispCfg.inCfg.precision = eDataPrecision;
        if (pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.bCrcCheck == 0)
        {
            crcMode = E_ISP_CRC_MODE_OFF;
        }
        else
        {
            crcMode = E_ISP_CRC_MODE_OUTSIDE;
        }
        pstSubChnRes->ispCfg.inCfg.crcMode = crcMode;
        pstSubChnRes->ispCfg.inCfg.vifStaEn = pstModuleDbgAttr->bUseVifSta != 0;
    }
    if (!pstSubChnRes->ispCfg.needUpdate && pstSubChnRes->ispCfg.snrCfg.vifChnId != vifChn && vifChn != 255)
    {
        memset(&planeInfo, 0, sizeof(planeInfo));
        DRV_ISP_SensorGetPlaneInfoByChn(vifChn, &planeInfo);
        pstSubChnRes->ispCfg.snrCfg.vifChnId = vifChn;
        pstSubChnRes->ispCfg.snrCfg.bindId = planeInfo.nSNRPadID;
        pstSubChnRes->ispCfg.needUpdate = true;
    }
    if (MI_ISP_CHECK_Y2BChange(pstSubChnRes, pstPassCommonRes) != 0)
    {
        y2bEnable = pstSubChnRes->stIspChnParam.bY2bEnable;
        pstSubChnRes->ispCfg.y2bCfg.needUpdate = true;
        pstSubChnRes->ispCfg.needUpdate = true;
        pstSubChnRes->ispCfg.y2bCfg.bY2bEnable = y2bEnable != 0;
    }
    ldcEnable = pstSubChnRes->stIspChnParam.bLdcEnable;
    if (pstSubChnRes->ispCfg.ldcCfg.bLdcEnable != ldcEnable)
    {
        pstSubChnRes->ispCfg.ldcCfg.needUpdate = true;
        pstSubChnRes->ispCfg.ldcCfg.bLdcEnable = ldcEnable != 0;
    }
    eHDRType = pstSubChnRes->stIspChnParam.eHDRType;
    eHDRFusionType = pstSubChnRes->stIspChnParam.eHDRFusionType;
    hdrExposureMask = pstSubChnRes->stIspChnParam.u16HDRExposureMask;
    if (pstSubChnRes->ispCfg.hdrCfg.type != eHDRType || pstSubChnRes->ispCfg.hdrCfg.fusion != eHDRFusionType || pstSubChnRes->ispCfg.hdrCfg.exposureMask != hdrExposureMask)
    {
        pstSubChnRes->ispCfg.hdrCfg.exposureMask = hdrExposureMask;
        pstSubChnRes->ispCfg.hdrCfg.needUpdate = true;
        pstSubChnRes->ispCfg.hdrCfg.type = eHDRType;
        pstSubChnRes->ispCfg.hdrCfg.fusion = eHDRFusionType;
        pstSubChnRes->ispCfg.hdrCfg.ringBufRatio = pstModuleDbgAttr->s32HdrRingBufRatio;
    }
    level = pstSubChnRes->ispCfg.dnrCfg.level;
    if ((pstSubChnRes->ispCfg.aiCfg.aiBnrNeedUpdate || pstSubChnRes->ispCfg.aiCfg.aiWdrNeedUpdate) && level != E_MI_ISP_3DNR_LEVEL_OFF)
    {
        pstSubChnRes->ispCfg.dnrCfg.needUpdate = true;
    }
    e3DNRLevel = pstSubChnRes->stIspChnParam.e3DNRLevel;
    if (level != e3DNRLevel)
    {
        pstSubChnRes->ispCfg.dnrCfg.level = e3DNRLevel;
        pstSubChnRes->ispCfg.dnrCfg.needUpdate = true;
        pstSubChnRes->ispCfg.dnrCfg.bnRatio = pstModuleDbgAttr->u32DnrBnRatio;
        if (pstSubChnRes->ispCfg.aiCfg.aiBnrType != E_ISP_AI_BNR_SOURCE_TYPE_NONE)
        {
            pstSubChnRes->ispCfg.aiCfg.aiBnrNeedUpdate = true;
        }
        if (pstSubChnRes->ispCfg.aiCfg.aiWdrType != 0)
        {
            pstSubChnRes->ispCfg.aiCfg.aiWdrNeedUpdate = true;
        }
    }
    MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stOrgIspChnParam, &eMhalIspRotType);
    if (pstSubChnRes->ispCfg.rotCfg.type != eMhalIspRotType)
    {
        pstSubChnRes->ispCfg.rotCfg.type = eMhalIspRotType;
        pstSubChnRes->ispCfg.rotCfg.needUpdate = true;
        rotExtraBuf = pstModuleDbgAttr->s32RotExtraBuf;
        pstSubChnRes->ispCfg.dnrCfg.needUpdate = true;
        pstSubChnRes->ispCfg.rotCfg.extraBuffer = rotExtraBuf;
    }
    if (!pstSubChnRes->ispCfg.needUpdate)
    {
        if (!pstSubChnRes->ispCfg.hdrCfg.needUpdate && !pstSubChnRes->ispCfg.dnrCfg.needUpdate && !pstSubChnRes->ispCfg.rotCfg.needUpdate && !pstSubChnRes->ispCfg.aiCfg.aiBnrNeedUpdate && !pstSubChnRes->ispCfg.aiCfg.aiWdrNeedUpdate && !pstSubChnRes->ispCfg.y2bCfg.needUpdate && !pstSubChnRes->ispCfg.ldcCfg.needUpdate)
        {
            pstSubChnRes->bNeedIspInputCfg = 0;
            if (pstSubChnRes->bDropNumUpdate != 0 && pstPassCommonRes->u32NeedDropFrameCnt == 0)
            {
                if (pstSubChnRes->ispCfg.rotCfg.needUpdate && (pstSubChnRes->ispCfg.rotCfg.type & ~E_ISP_ROT_TYPE_MIRROR) != E_ISP_ROT_TYPE_OFF)
                {
                    pstPassCommonRes->u32NeedDropFrameCnt = 1;
                }
                if (pstModuleDbgAttr->bFixedDropNum != 0)
                {
                    pstPassCommonRes->u32NeedDropFrameCnt = pstModuleDbgAttr->u32DefaultDropNum;
                }
            }
            DBG_KMSG(945, "DropFrameCnt %u", pstPassCommonRes->u32NeedDropFrameCnt);
            pstSubChnRes->bDropNumUpdate = 0;
            MI_ISP_PASS_SetDropFrameCnt(pstChnRes, pstSubChnRes, pstPassCommonRes, eMhalIspRotType);
            return 0;
        }
    }
    else
    {
        pstSubChnRes->ispCfg.hdrCfg.needUpdate = true;
        pstSubChnRes->ispCfg.dnrCfg.needUpdate = true;
        pstSubChnRes->ispCfg.rotCfg.needUpdate = true;
        pstSubChnRes->ispCfg.aiCfg.aiBnrNeedUpdate = true;
        pstSubChnRes->ispCfg.aiCfg.aiWdrNeedUpdate = true;
        pstSubChnRes->ispCfg.ldcCfg.needUpdate = true;
        pstSubChnRes->ispCfg.y2bCfg.needUpdate = true;
    }
    pstSubChnRes->bNeedIspInputCfg = 1;
    pstSubChnRes->ispCfg.needUpdate = true;
    if (pstSubChnRes->bDropNumUpdate != 0 && pstPassCommonRes->u32NeedDropFrameCnt == 0)
    {
        if (pstSubChnRes->ispCfg.rotCfg.needUpdate && (pstSubChnRes->ispCfg.rotCfg.type & ~E_ISP_ROT_TYPE_MIRROR) != E_ISP_ROT_TYPE_OFF)
        {
            pstPassCommonRes->u32NeedDropFrameCnt = 1;
        }
        if (pstModuleDbgAttr->bFixedDropNum != 0)
        {
            pstPassCommonRes->u32NeedDropFrameCnt = pstModuleDbgAttr->u32DefaultDropNum;
        }
    }
    DBG_KMSG(945, "DropFrameCnt %u", pstPassCommonRes->u32NeedDropFrameCnt);
    pstSubChnRes->bDropNumUpdate = 0;
    MI_ISP_PASS_SetDropFrameCnt(pstChnRes, pstSubChnRes, pstPassCommonRes, eMhalIspRotType);
    return 0;
}

static MI_S32 _MI_ISP_PASS_CopyInputToOutputBufferInfo(mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BufInfo_t *pPastOutputPortBufInfo;

    pPastOutputPortBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    if (pPastOutputPortBufInfo != NULL)
    {
        pPastOutputPortBufInfo->bDrop = pstInputTask->pastInputPortBufInfo[0]->bDrop;
        pstOutputTask->pastOutputPortBufInfo[0]->u64SidebandMsg = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
    }
    pPastOutputPortBufInfo = pstOutputTask->pastOutputPortBufInfo[1];
    if (pPastOutputPortBufInfo != NULL)
    {
        pPastOutputPortBufInfo->bDrop = pstInputTask->pastInputPortBufInfo[0]->bDrop;
        pstOutputTask->pastOutputPortBufInfo[1]->u64SidebandMsg = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
    }
    return 0;
}

static MI_BOOL _MI_ISP_PASS_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    MI_U32 u32Diff;

    if (u16ReadFence >= u16SwFence)
    {
        u32Diff = u16ReadFence - u16SwFence;
    }
    else
    {
        u32Diff = 0x10000 - u16SwFence + u16ReadFence;
    }
    return u32Diff < 0x8000;
}

static MI_BOOL _MI_ISP_PASS_IsFrameDone(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U16 u16TaskFence, void *pTaskDrvPrivData, MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bDone;
    MI_U16 u16ReadFence = 0;

    if (pstMHALCMDQ != NULL)
    {
        pstMHALCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstMHALCMDQ, &u16ReadFence);
        bDone = _MI_ISP_PASS_CheckFenceDone(u16ReadFence, u16TaskFence);
    }
    else
    {
        bDone = pstDevRes->stIspIsrAttr.u32FrameDoneCnt > (MI_U32)pTaskDrvPrivData;
    }
    if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 8)
    {
        ISP_DBG_PRINT(1338, "taskfence %d, task IsrNum %d, readfence %d, isp isrcnt %d \n", u16TaskFence, (MI_U32)pTaskDrvPrivData, u16ReadFence, pstDevRes->stIspIsrAttr.u32FrameDoneCnt);
    }
    return bDone;
}

void MI_ISP_PASS_SetDropFrameCnt(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, ISP_RotType_e eMhalIspRotType)
{
    if (pstChnRes == NULL || pstSubChnRes == NULL || pstPassCommonRes == NULL)
    {
        DBG_WRN(1653, "invalid parameter\n");
        return;
    }
    if (pstChnRes->u8RertyFirstFrame == 0)
    {
        return;
    }
    if (eMhalIspRotType != E_ISP_ROT_TYPE_OFF)
    {
        pstChnRes->u8RertyFirstFrame += 1;
    }
    pstPassCommonRes->u32NeedDropFrameCnt += pstChnRes->u8RertyFirstFrame;
    DBG_WRN(1664, "chn %d, u8RertyFirstFrame %d, Drop u32NeedDropFrameCnt:%d\n", pstSubChnRes->u32MhalChnId, pstChnRes->u8RertyFirstFrame, pstPassCommonRes->u32NeedDropFrameCnt);
}

MI_BOOL MI_ISP_PASS_AwbDoneWait(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    if (pstChnRes == NULL || pstPassCommonRes == NULL || pstInputTask == NULL)
    {
        DBG_WRN(1675, "invalid parameter\n");
    }
    else if (pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == 1)
    {
        if (pstChnRes->u8RertyFirstFrame == 0)
        {
            if (pstChnRes->bWaitFirstAwbDone != 0)
            {
                if (!DRV_ISP_GetFirstAwbDone(pstChnRes->devId, pstChnRes->chnId))
                {
                    DBG_WRN(1693, "Chn %d, should wait first awb done done\n", pstInputTask->u16ChnId);
                    return 0;
                }
                pstChnRes->bWaitFirstAwbDone = 0;
            }
        }
        else if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) != 0)
        {
            DBG_WRN(1685, "Chn %d, should wait previous buf done\n", pstInputTask->u16ChnId);
            return 0;
        }
    }
    else
    {
        pstChnRes->u8RertyFirstFrame = 0;
    }
    return 1;
}

MI_BOOL MI_ISP_PASS_AwbRetry(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    if (pstChnRes == NULL || pstInputTask == NULL)
    {
        DBG_WRN(1712, "invalid parameter\n");
        return 0;
    }
    if (pstChnRes->u8RertyFirstFrame == 0)
    {
        return 0;
    }
    pstChnRes->u8RertyFirstFrame += 255;
    DBG_WRN(1719, "Chn %d, u8RertyFirstFrame %d, retry later\n", pstInputTask->u16ChnId, pstChnRes->u8RertyFirstFrame);
    if (pstChnRes->u8RertyFirstFrame == 0)
    {
        pstChnRes->bWaitFirstAwbDone = 1;
    }
    return 1;
}

MI_S32 MI_ISP_PASS_LdcPrepare(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassInputRes_t *pstInputRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret;
    MI_U32 u8DevId;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_LDC_PREPARE pPfnLdcPrepare;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    u8DevId = pstDevRes->devId;
    pPfnLdcPrepare = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcPrepare;
    if (pPfnLdcPrepare == NULL)
    {
        return 0;
    }
    if (g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1770, "Dev[%d],chn[%d], pfnLdcPrepare[%px] ==>\n", u8DevId, pstInputTask->u16ChnId, pPfnLdcPrepare);
    }
    s32Ret = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcPrepare(pstDevRes->devId, (MI_U32)pstInputTask->u16ChnId, pstMHALCMDQ, pstInputTask, pstOutputTask, &pstInputRes->stInputRect);
    if (pModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1775, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_PASS_LdcProcess(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassInputRes_t *pstInputRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret;
    MI_U32 u8DevId;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    mi_isp_LdcChnParam_t stLdcChnParam;

    u8DevId = pstDevRes->devId;
    if (g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcProcess == NULL)
    {
        return MI_ERR_ISP_EXIST;
    }
    memset(&stLdcChnParam, 0, sizeof(stLdcChnParam));
    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stIspChnParam, &stLdcChnParam.eRotType);
    stLdcChnParam.stInputRect.u16X = pstInputRes->stInputRect.u16X;
    stLdcChnParam.stInputRect.u16Y = pstInputRes->stInputRect.u16Y;
    stLdcChnParam.stInputRect.u16Width = pstInputRes->stInputRect.u16Width;
    stLdcChnParam.stInputRect.u16Height = pstInputRes->stInputRect.u16Height;
    stLdcChnParam.u32PlaneIndex = pstSubChnRes->u32PlaneIndexShift;
    if (pModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1800, "Dev[%d],chn[%d],pfnLdcProcess[%px] stLdcChnParam[%d,{%d,%d,%d,%d},%d] ==>\n", u8DevId, pstInputTask->u16ChnId, g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcProcess, stLdcChnParam.eRotType, stLdcChnParam.stInputRect.u16X, stLdcChnParam.stInputRect.u16Y, stLdcChnParam.stInputRect.u16Width, stLdcChnParam.stInputRect.u16Height, stLdcChnParam.u32PlaneIndex);
    }
    s32Ret = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcProcess(pstDevRes->devId, (MI_U32)pstInputTask->u16ChnId, pstMHALCMDQ, pstInputTask, pstOutputTask, &stLdcChnParam);
    if (pModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1808, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_PASS_LdcReset(MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret;
    MI_U32 u8DevId;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_LDC_RESET pPfnLdcRest;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    u8DevId = pstDevRes->devId;
    pPfnLdcRest = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcRest;
    if (pPfnLdcRest == NULL)
    {
        return 0;
    }
    if (g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1829, "Dev[%d], pfnLdcRest[%px] ==>\n", u8DevId, pPfnLdcRest);
    }
    s32Ret = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcRest(pstDevRes->devId);
    if (pModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1833, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_PASS_LdcBarrier(MI_ISP_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_S32 s32Ret;
    MI_U32 u8DevId;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_LDC_BARRIER pPfnLdcBarrier;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    u8DevId = pstDevRes->devId;
    pPfnLdcBarrier = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcBarrier;
    if (pPfnLdcBarrier == NULL)
    {
        return 0;
    }
    if (g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1850, "Dev[%d], pfnLdcBarrier[%px] ==>\n", u8DevId, pPfnLdcBarrier);
    }
    s32Ret = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcBarrier(pstDevRes->devId, pstMHALCMDQ);
    if (pModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1854, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_PASS_LdcNotifyDone(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask)
{
    MI_S32 s32Ret;
    MI_U32 u8DevId;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_LDC_NOTIFY_FRAME_DONE pPfnLdcNotifyFD;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    u8DevId = pstChnRes->devId;
    pPfnLdcNotifyFD = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcNotifyFD;
    if (pPfnLdcNotifyFD == NULL)
    {
        return 0;
    }
    if (g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1872, "Dev[%d],chn[%d], pfnLdcNotifyFD[%px] ==>\n", u8DevId, pstChnRes->chnId, pPfnLdcNotifyFD);
    }
    s32Ret = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcNotifyFD(pstChnRes->devId, pstChnRes->chnId, pstChnOutputTask);
    if (pModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1877, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_PASS_LdcStitchBarrier(MI_ISP_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_S32 s32Ret;
    MI_U32 u8DevId;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_LDC_BARRIER pPfnLdcStitchBarrier;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    u8DevId = pstDevRes->devId;
    pPfnLdcStitchBarrier = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcStitchBarrier;
    if (pPfnLdcStitchBarrier == NULL)
    {
        return 0;
    }
    if (g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1894, "Dev[%d], pfnLdcStitchBarrier[%px] ==>\n", u8DevId, pPfnLdcStitchBarrier);
    }
    s32Ret = g_stIspModRes.stLdcFuncCB[u8DevId].pfnLdcStitchBarrier(pstDevRes->devId, pstMHALCMDQ);
    if (pModuleDbgAttr->stDevDbgAttr[u8DevId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(1898, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_PASS_Lock(MI_U32 devId, MI_U32 chnId)
{
    MI_ISP_IMPL_ChnRes_t *pChnRes;

    if (chnId < 4)
    {
        CamOsRwsemDownRead(g_stIspModRes.stDevRes[devId].pstIspChnnRwMutex[chnId]);
        pChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
        if (pChnRes != NULL && pChnRes->bCreate == 1)
        {
            return 0;
        }
    }
    DBG_WRN(1914, "dev %d chnid %d, no create \n", devId, chnId);
    if (chnId < 4)
    {
        CamOsRwsemUpRead(g_stIspModRes.stDevRes[devId].pstIspChnnRwMutex[chnId]);
    }
    return MI_ERR_ISP_INVALID_CHNID;
}

MI_S32 MI_ISP_PASS_UnLock(MI_U32 devId, MI_U32 chnId)
{
    CamOsRwsemUpRead(g_stIspModRes.stDevRes[devId].pstIspChnnRwMutex[chnId]);
    return 0;
}

void MI_ISP_PASS_GetRealPLaneShfit(MI_ISP_IMPL_ChnRes_t *pChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    u8 i;

    if (pstSubChnRes->eSensorBindId == 0 || (pChnRes->u8SensorPadMap[0] == 0 && pChnRes->u8SensorPadMap[1] == 0))
    {
        pstSubChnRes->u32PlaneIndexShift = (u8)pstSubChnRes->u32PlaneIndex;
        return;
    }
    for (i = 0; i < pChnRes->u32TotalMultiChnNum; i++)
    {
        if (pChnRes->u8SensorPadMap[i] == (u8)(pstSubChnRes->eSensorBindId - 1))
        {
            pstSubChnRes->u32PlaneIndexShift = i;
            return;
        }
    }
    DBG_ERR(1964, "SensorMap err! use def map!\n");
    pstSubChnRes->u32PlaneIndexShift = (u8)pstSubChnRes->u32PlaneIndex;
}

MI_S32 MI_ISP_PASS_ParseOutPutPortSideBandMsg(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_PassOutputRes_t *pstOutputRes = &pstPassCommonRes->stOutputPortRes[1];
    MI_SYS_PixelFormat_e ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    MI_U32 u32PlaneNum = pstChnRes->u32MultidevTotalPlanenum;
    MI_U32 u32PlaneId;
    MI_U64 u64SideBandMsg = 0;

    g_miSysInternalApis.mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstChnRes->chnId, 0, 1, &u64SideBandMsg);
    for (u32PlaneId = 0; u32PlaneId < u32PlaneNum; u32PlaneId++)
    {
        ePixelFormat = pstOutputRes->stOutPutParam.ePixelFormat;
        pstOutputRes->stOutputBuffInfo.stPlaneBuffInfo[u32PlaneId].ePixelFormat = ePixelFormat;
    }
    if ((u64SideBandMsg >> 60) == 9)
    {
        ePixelFormat = u64SideBandMsg & 0xff;
        u32PlaneId = (u64SideBandMsg >> 8) & 0xf;
        if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX && u32PlaneId < u32PlaneNum)
        {
            pstOutputRes->stOutputBuffInfo.stPlaneBuffInfo[u32PlaneId].ePixelFormat = ePixelFormat;
        }
    }
    if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 0x20)
    {
        ISP_DBG_PRINT(1999, "SideBandMsgType: %llx, SideBandMsgData: %llx u32PlaneId: %d, ePixelFormat: %d\n", u64SideBandMsg >> 60, u64SideBandMsg, u32PlaneId, ePixelFormat);
    }
    return 0;
}

MI_BOOL MI_ISP_PASS_OnNeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    return 1;
}

static MI_S32 _MI_ISP_PASS_CheckWorkingAtomOverRange(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_S32 u32AtomTask;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_BOOL bOver = 0;

    u32AtomTask = CamOsAtomicRead(&pstPassCommonRes->stAtomTask);
    if (u32AtomTask >= pstPassCommonRes->u8InitAtomValue)
    {
        bOver = 1;
        if (pstPassDebugInfo->u32Dbglev & 2)
        {
            ISP_DBG_PRINT(293, "u32AtomTask = %d, Init %d, rewind\n", u32AtomTask, pstPassCommonRes->u8InitAtomValue);
        }
    }
    return bOver;
}

static MI_S32 _MI_ISP_PASS_CheckPassWorkingAtomOverRange(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_S32 u32AtomTask;
    MI_S32 passId;
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[pstPassCommonRes->devId];

    if (pstChnRes->u32SkipPass == 0)
    {
        for (passId = 0; passId < 3; passId++)
        {
            u32AtomTask = CamOsAtomicRead(&pstDevRes->stDevPassTaskAtom[passId]);
            if (u32AtomTask >= pstDevRes->u8DevPassInitAtom[passId])
            {
                return 1;
            }
        }
    }
    return 0;
}

static MI_S32 _MI_ISP_PASS_CheckRealTimeAtomOverRange(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_S32 u32AtomTask;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_BOOL bOver = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[pstPassCommonRes->devId];
    u32 chnId;
    u32 startChnNum = 0;

    for (chnId = 0; chnId < 4; chnId++)
    {
        MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];

        if (pstChnRes != NULL && pstChnRes->bCreate == 1 && pstChnRes->bStart)
        {
            startChnNum++;
        }
    }
    u32AtomTask = CamOsAtomicRead(&pstDevRes->stDevTaskAtom);
    if (pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == 4)
    {
        if ((startChnNum > 1 && CamOsAtomicRead(&pstPassCommonRes->stAtomTask) > 0) || u32AtomTask >= pstDevRes->u8DevInitAtom)
        {
            bOver = 1;
            if (pstPassDebugInfo->u32Dbglev & 2)
            {
                ISP_DBG_PRINT(353, "u32AtomDevTask = %d InitAtom = %d, rewind\n", u32AtomTask, pstDevRes->u8DevInitAtom);
            }
        }
    }
    return bOver;
}

static MI_S32 _MI_ISP_PASS_GetInRdmaCropYCShift(MI_ISP_IMPL_PassInputRes_t *pstInputPortRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_BOOL bFbcMode = pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT;
    MI_U8 u8StartXoffsetAlign = 0;
    MI_U32 u32PixelBit = 8;
    MI_U16 u16HWStartX;
    MI_U16 u16SWStartX;
    MI_U16 u32TotalXOffset;
    MI_U32 u32YShift;
    MI_U32 u32CShift = 0;

    MI_ISP_TRANS_PixelToBit(pstInputBuffInfo->ePixelFormat, bFbcMode, &u8StartXoffsetAlign, &u32PixelBit);
    u32TotalXOffset = pstInputPortRes->stOrgInputRect.u16X + pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32PlaneXoffset;
    u16HWStartX = u32TotalXOffset % 64;
    u16SWStartX = u32TotalXOffset - u16HWStartX;
    u16HWStartX = u16HWStartX / u8StartXoffsetAlign * u8StartXoffsetAlign;
    u32YShift = pstInputPortRes->stOrgInputRect.u16Y * pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[0] + u16SWStartX * u32PixelBit / 8;
    pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32IspInYaddrShift = u32YShift;
    pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32IspInCaddrShift = u32CShift;
    pstSubChnRes->u16RdmaStartX = u16HWStartX;
    DBG_INFO(394, "crop(%u,%u,%u,%u), u16HWStartX %u, u16SWStartX %u, u32YShift %u, u32CShift %u, u32Stride %u\n",
             pstInputPortRes->stOrgInputRect.u16X, pstInputPortRes->stOrgInputRect.u16Y, pstInputPortRes->stOrgInputRect.u16Width,
             pstInputPortRes->stOrgInputRect.u16Height, u16HWStartX, u16SWStartX, u32YShift, u32CShift, pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0]);
    return 0;
}

static MI_S32 _MI_ISP_PASS_StInputRectConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_PassInputRes_t *pstPassInputPortRes = &pstPassCommonRes->stInputPortRes[0];
    MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo = &pstPassInputPortRes->stInputBuffInfo;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_S32 s32Ret = 0;
    MI_U32 u32PlaneIndex;
    MI_BOOL bUserSetInputCrop = pstPassInputPortRes->bUserSetInputCrop;

    if (!bUserSetInputCrop)
    {
        pstPassInputPortRes->stOrgInputRect.u16X = pstInputBuffInfo->stBufferRect.u16X;
        pstPassInputPortRes->stOrgInputRect.u16Y = pstInputBuffInfo->stBufferRect.u16Y;
        pstPassInputPortRes->stOrgInputRect.u16Width = pstInputBuffInfo->stBufferRect.u16Width;
        pstPassInputPortRes->stOrgInputRect.u16Height = pstInputBuffInfo->stBufferRect.u16Height;
    }
    if (MI_ISP_CHECK_SupportInputCrop(pstPassCommonRes) == 1)
    {
        if (MI_ISP_CHECK_CropValid(&pstPassInputPortRes->stOrgInputRect, &pstInputBuffInfo->stBufferRect) != 0)
        {
            DBG_WRN(423, "dev %d chn %d pass%d input crop invalid \n", pstChnRes->devId, pstChnRes->chnId, pstPassCommonRes->ePassId);
        }
        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            _MI_ISP_PASS_GetInRdmaCropYCShift(pstPassInputPortRes, pstInputBuffInfo, pstSubChnRes);
        }
    }
    else if (bUserSetInputCrop == 1)
    {
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        DBG_ERR(435, "dev %d chn %d pass%d set inputcrop(%d, %d, %d, %d), not support layouttype %d, compress %d \n", pstChnRes->devId,
                pstChnRes->chnId, pstPassCommonRes->ePassId, pstPassInputPortRes->stOrgInputRect.u16X, pstPassInputPortRes->stOrgInputRect.u16Y,
                pstPassInputPortRes->stOrgInputRect.u16Width, pstPassInputPortRes->stOrgInputRect.u16Height, pstInputBuffInfo->ePhylayoutType,
                pstInputBuffInfo->eCompressMode);
    }
    if (MI_ISP_CHECK_InputSizeValid(pstChnRes, pstPassCommonRes) != 0)
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        DBG_WRN(445, "dev %d, chn %d, pass %d MI_ISP_CHECK_InputSizeValid fail, drop \n", pstChnRes->devId, pstChnRes->chnId, pstPassCommonRes->ePassId);
    }
    return s32Ret;
}

static MI_S32 _MI_ISP_PASS_StOutputRectConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_PORT portId;
    MI_SYS_WindowRect_t stRotAfterSize;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = &pstChnRes->stSubChnRes[0];
    MI_SYS_WindowRect_t *pstInputRect = &pstPassCommonRes->stInputPortRes[0].stOrgInputRect;

    CamOsMemset(&stRotAfterSize, 0, sizeof(stRotAfterSize));
    if (pstSubChnRes->stOrgIspChnParam.eRot == E_MI_SYS_ROTATE_90 || pstSubChnRes->stOrgIspChnParam.eRot == E_MI_SYS_ROTATE_270)
    {
        stRotAfterSize.u16Width = pstInputRect->u16Height;
        stRotAfterSize.u16Height = pstInputRect->u16Width;
    }
    else
    {
        stRotAfterSize.u16Width = pstInputRect->u16Width;
        stRotAfterSize.u16Height = pstInputRect->u16Height;
    }
    if (pstPassCommonRes->ePassId != pstChnRes->eLastPass)
    {
        MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[0];

        pstOutputPortRes->stOrgOutPutParam.stCropRect.u16X = 0;
        pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Y = 0;
        pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width = stRotAfterSize.u16Width;
        pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height = stRotAfterSize.u16Height;
        return 0;
    }
    for (portId = 0; portId < 2; portId++)
    {
        MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        MI_SYS_WindowRect_t *pstCropRect = &pstOutputPortRes->stOrgOutPutParam.stCropRect;

        if (pstOutputPortRes->bEnable != 1)
        {
            continue;
        }
        if (portId == 0)
        {
            if (pstCropRect->u16X != 0 || pstCropRect->u16Y != 0 || pstCropRect->u16Width != stRotAfterSize.u16Width || pstCropRect->u16Height != stRotAfterSize.u16Height)
            {
                DBG_WRN(499, "output port%d,set size(%d,%d,%d,%d), no support crop, adjust rect(%d,%d,%d,%d)\n", portId, pstCropRect->u16X,
                        pstCropRect->u16Y, pstCropRect->u16Width, pstCropRect->u16Height, 0, 0, stRotAfterSize.u16Width, stRotAfterSize.u16Height);
                pstCropRect->u16X = 0;
                pstCropRect->u16Y = 0;
                pstCropRect->u16Width = stRotAfterSize.u16Width;
                pstCropRect->u16Height = stRotAfterSize.u16Height;
            }
        }
        else if (portId == 1)
        {
            MI_SYS_WindowSize_t stOutputAlign;

            CamOsMemset(&stOutputAlign, 0, sizeof(stOutputAlign));
            if (!pstOutputPortRes->bUserSet)
            {
                pstCropRect->u16X = 0;
                pstCropRect->u16Y = 0;
                pstCropRect->u16Width = stRotAfterSize.u16Width;
                pstCropRect->u16Height = stRotAfterSize.u16Height;
            }
            if (MI_ISP_CHECK_CropValid(pstCropRect, &stRotAfterSize) != 0)
            {
                DBG_WRN(527, "chn %d pass%d port1 crop invalid \n", pstChnRes->chnId, pstPassCommonRes->ePassId);
            }
            MI_ISP_CHECK_GetOutputAlign(pstOutputPortRes->stOrgOutPutParam.ePixelFormat, pstOutputPortRes->stOrgOutPutParam.eCompressMode, &stOutputAlign);
            pstCropRect->u16Width = pstCropRect->u16Width / stOutputAlign.u16Width * stOutputAlign.u16Width;
            pstCropRect->u16Height = pstCropRect->u16Height / stOutputAlign.u16Height * stOutputAlign.u16Height;
        }
        if (MI_ISP_CHECK_OutputSizeValid(&pstOutputPortRes->stOrgOutPutParam) != 0)
        {
            DBG_WRN(564, "dev %u, chn %u, port %u, MI_ISP_CHECK_OutputSizeValid failed\n", pstPassCommonRes->devId, pstPassCommonRes->chnId, portId);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    return 0;
}

static MI_S32 _MI_ISP_PASS_CopySaveUserConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_PORT portId;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_U32 u32PlaneIndex;
    MI_ISP_IMPL_PassInputRes_t *pstInputPortRes;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes;

    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
        CamOsMemcpy(&pstSubChnRes->stIspChnParam, &pstSubChnRes->stOrgIspChnParam, sizeof(pstSubChnRes->stIspChnParam));
    }
    pstInputPortRes = &pstPassCommonRes->stInputPortRes[0];
    CamOsMemcpy(&pstInputPortRes->stInputRect, &pstInputPortRes->stOrgInputRect, sizeof(MI_SYS_WindowRect_t));
    for (portId = 0; portId < 2; portId++)
    {
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        CamOsMemcpy(&pstOutputPortRes->stOutPutParam, &pstOutputPortRes->stOrgOutPutParam, sizeof(MI_ISP_OutPortParam_t));
        pstOutputPortRes->eIspBufLayout = pstOutputPortRes->eOrgIspBufLayout;
    }
    return 0;
}

static MI_S32 _MI_ISP_PASS_OutPutBufferConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig)
{
    MI_U8 u8FrameCnt;
    MI_ISP_PORT portId;
    MI_SYS_WindowRect_t stDstSize;
    MI_ISP_IMPL_BufLayout_e eIspBufLayout;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = &pstChnRes->stSubChnRes[0];
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes;

    for (portId = 0; portId < 2; portId++)
    {
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        if (pstOutputPortRes->bEnable != 1)
        {
            continue;
        }
        eIspBufLayout = pstOutputPortRes->eIspBufLayout;
        pstBufConfig->astOutputPortPerfBufConfig[portId].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
        pstBufConfig->astOutputPortPerfBufConfig[portId].bCrcCheck = pstOutputPortRes->stPortDebugInfo.bCrcCheck;
        pstBufConfig->bSupportInplaceProcess[portId] = 0;
        pstBufConfig->bNeedAllocOutputBuf[portId] = 1;
        pstBufConfig->bAllocModParaInfo = 1;
        CamOsMemset(&stDstSize, 0, sizeof(stDstSize));
        MI_ISP_PASS_CalcOutputAllocSize(&pstOutputPortRes->stOutPutParam.stCropRect, &stDstSize, pstChnRes->u32MultidevTotalPlanenum, eIspBufLayout);
        switch (eIspBufLayout)
        {
            case E_MI_ISP_BUF_LAYOUT_NORMAL:
            case E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT:
            case E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM:
                pstBufConfig->astOutputPortPerfBufConfig[portId].eBufType = E_MI_SYS_BUFDATA_FRAME;
                pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFormat = pstOutputPortRes->stOutPutParam.ePixelFormat;
                pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eCompressMode = pstOutputPortRes->stOutPutParam.eCompressMode;
                pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Width = stDstSize.u16Width;
                pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Height = stDstSize.u16Height;
                if (pstPassDebugInfo->u64HalInputCfgCnt != 0 && (pstOutputPortRes->stPortDebugInfo.u32MetaDataTypeMask & 1) && pstSubChnRes->stIspChnParam.e3DNRLevel != E_MI_ISP_3DNR_LEVEL_OFF)
                {
                    MI_U32 u32MotionMapBufSize = 0;

                    pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u32MetaDataTypeMask = pstOutputPortRes->stPortDebugInfo.u32MetaDataTypeMask;
                    DRV_ISP_GetMotionMapSize(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &u32MotionMapBufSize);
                    pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u32MetaDataSize[0] = u32MotionMapBufSize;
                }
                DBG_INFO(665, "port %d, width %d, height %d, pixel %d ,compress %d ,Crc %d, MetaType (%x,%d)\n", portId,
                         pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Width,
                         pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Height,
                         pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFormat,
                         pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eCompressMode,
                         pstBufConfig->astOutputPortPerfBufConfig[portId].bCrcCheck,
                         pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u32MetaDataTypeMask,
                         pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u32MetaDataSize[0]);
                break;
            case E_MI_ISP_BUF_LAYOUT_MULTIPLANE:
                pstBufConfig->astOutputPortPerfBufConfig[portId].eBufType = E_MI_SYS_BUFDATA_MULTIPLANE;
                pstBufConfig->astOutputPortPerfBufConfig[portId].stMultiPlaneCfg.u8SubPlaneNum = pstChnRes->u32MultidevTotalPlanenum;
                for (u8FrameCnt = 0; u8FrameCnt < pstChnRes->u32MultidevTotalPlanenum; u8FrameCnt++)
                {
                    pstBufConfig->astOutputPortPerfBufConfig[portId].stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].eFormat = pstPassCommonRes->stOutputPortRes[portId].stOutputBuffInfo.stPlaneBuffInfo[u8FrameCnt].ePixelFormat;
                    pstBufConfig->astOutputPortPerfBufConfig[portId].stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].eCompressMode = pstOutputPortRes->stOutPutParam.eCompressMode;
                    pstBufConfig->astOutputPortPerfBufConfig[portId].stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].u16Width = stDstSize.u16Width;
                    pstBufConfig->astOutputPortPerfBufConfig[portId].stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].u16Height = stDstSize.u16Height;
                    DBG_INFO(692, "port %d, width %d, height %d, pixel %d ,compress %d ,Crc %d\n", portId,
                             pstBufConfig->astOutputPortPerfBufConfig[portId].stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].u16Width,
                             pstBufConfig->astOutputPortPerfBufConfig[portId].stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].u16Height,
                             pstBufConfig->astOutputPortPerfBufConfig[portId].stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].eFormat,
                             pstBufConfig->astOutputPortPerfBufConfig[portId].stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].eCompressMode,
                             pstBufConfig->astOutputPortPerfBufConfig[portId].bCrcCheck);
                }
                break;
            default:
                DBG_ERR(710, "eIspBufLayout %d not support\n", eIspBufLayout);
                return MI_ERR_ISP_NOT_SUPPORT;
        }
    }
    return 0;
}

static MI_S32 _MI_ISP_PASS_GetDiParam(MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    pstSubChnRes->bDiEnable = pstInputBuffInfo->eFrameScanMode == E_MI_SYS_FRAME_SCAN_MODE_INTERLACE && pstSubChnRes->stOrgIspChnParam.bY2bEnable;
    return 0;
}

static MI_S32 _MI_ISP_PASS_IsNeedForceMetaDataChange(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_S32 s32Ret = 0;
    ISP_StaConfig_t replaceStaCfg = {{0}};
    MI_ISP_IMPL_PlaneBuffInfo_t *pstPlaneBuffInfo = &pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex];

    MI_ISP_TRANS_VifMetaInfoToDrvType(pstPlaneBuffInfo->u32MetaDataTypeMask, &replaceStaCfg);
    if (replaceStaCfg.vifStaCfg.staModeMask != pstSubChnRes->ispCfg.staCfg.vifStaCfg.staModeMask)
    {
        CamOsMemcpy(&pstSubChnRes->ispCfg.staCfg, &replaceStaCfg, sizeof(replaceStaCfg));
    }
    return s32Ret;
}

static MI_S32 _MI_ISP_PASS_CheckNeedDropByColorTrans(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_BOOL bNeedDrop = 0;
    ISP_RotType_e eMhalIspRotType = E_ISP_ROT_TYPE_OFF;
    ISP_InputMode_e eTargetInput = E_ISP_INPUT_MODE_INVALID;
    ISP_PixelFormat_e targetPixelFormat;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;

    if (!DRV_ISP_IsSensorBindValid(pstSubChnRes->ispCfg.snrCfg.bindId))
    {
        return 0;
    }
    MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stOrgIspChnParam, &eMhalIspRotType);
    MI_ISP_TRANS_GetMhalInputMode(pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode, pstInputBuffInfo->ePixelFormat, &eTargetInput);
    if (pstSubChnRes->ispCfg.aiCfg.aiBnrType != E_ISP_AI_BNR_SOURCE_TYPE_NONE || pstSubChnRes->ispCfg.aiCfg.aiWdrType != 0 || pstModuleDbgAttr->s32UserChnCount > 1)
    {
        targetPixelFormat = DRV_ISP_AiCfaGetCorrectPixelFormat(pstInputBuffInfo->ePixelFormat, eMhalIspRotType);
        if (eTargetInput == E_ISP_INPUT_MODE_FRAMEBUF_RAW_MODE && pstSubChnRes->ispCfg.aiCfg.aiBnrType == E_ISP_AI_BNR_SOURCE_TYPE_HDR_LONG)
        {
            targetPixelFormat = DRV_ISP_AiCfaGetCorrectPixelFormat(pstInputBuffInfo->ePixelFormat, E_ISP_ROT_TYPE_OFF);
            eMhalIspRotType = E_ISP_ROT_TYPE_OFF;
            DBG_KMSG(1601, "AI BNR Long  targetTaskPixel %d \n", targetPixelFormat);
        }
        if ((int)pstInputBuffInfo->ePixelFormat != (int)targetPixelFormat)
        {
            DRV_ISP_VifSetFormat(pstPassCommonRes->stInputPortRes[0].stBindModeInfo.u8DevId, targetPixelFormat);
            bNeedDrop = 1;
        }
        else
        {
            DRV_ISP_VifSetFormat(pstPassCommonRes->stInputPortRes[0].stBindModeInfo.u8DevId, targetPixelFormat);
        }
        DBG_KMSG(1617, "subChn:%d inputTaskPixel %d, targetTaskPixel %d rotType: %d  inputmode %d \n", pstSubChnRes->u32SubChnId, pstInputBuffInfo->ePixelFormat, targetPixelFormat, eMhalIspRotType, eTargetInput);
    }
    return bNeedDrop;
}

static MI_S32 _MI_ISP_PASS_GetNextZoomIndex(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_U32 u32CurIndex, MI_U32 *pu32NextIndex)
{
    MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo = &pstChnRes->stZoomInfo;
    MI_ISP_ZoomAttr_t *pstZoomAttr = &pstZoomInfo->stZoomAttr;

    if (pstZoomInfo->eZoomMode == E_MI_ISP_PORT_ZOOM_INCREASE_MODE && pstZoomInfo->u32CurZoomIndex < pstZoomAttr->u32ToEntryIndex)
    {
        *pu32NextIndex = u32CurIndex < pstZoomAttr->u32ToEntryIndex ? u32CurIndex + 1 : u32CurIndex;
    }
    if (pstZoomInfo->eZoomMode == E_MI_ISP_PORT_ZOOM_DECLINE_MODE && pstZoomInfo->u32CurZoomIndex > pstZoomAttr->u32ToEntryIndex)
    {
        *pu32NextIndex = u32CurIndex > pstZoomAttr->u32ToEntryIndex ? u32CurIndex - 1 : u32CurIndex;
    }
    return 0;
}

static MI_S32 _MI_ISP_PASS_SetChnSmoothZoom(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo = &pstChnRes->stZoomInfo;
    MI_U32 u32Index = pstZoomInfo->u32CurZoomIndex;
    MI_U32 u32NextIndex = pstZoomInfo->u32NextZoomIndex;
    MI_U32 eSnrPadId = pstChnRes->stSubChnRes[0].eSensorBindId;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;

    if (pstZoomInfo->bStartFirst == 1)
    {
        MI_U32 u32FromIndex = pstZoomInfo->stZoomAttr.u32FromEntryIndex;
        MI_U32 u32CurSensorId = 0;

        MI_ISP_IMPL_GetSwitchSensorId(eSnrPadId, &u32CurSensorId, pstZoomInfo->pVirZoomTable[u32FromIndex].u8ZoomSensorId);
        if (pstZoomInfo->pVirZoomTable[u32FromIndex].u8ZoomSensorId != u32CurSensorId)
        {
            pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR;
            pstChnRes->bStart = 0;
        }
        u32NextIndex = u32FromIndex;
        pstZoomInfo->bStartFirst = 0;
    }
    if (pstZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR)
    {
        u32Index = u32NextIndex;
        _MI_ISP_PASS_GetNextZoomIndex(pstChnRes, u32Index, &u32NextIndex);
        if (pstZoomInfo->eZoomMode == E_MI_ISP_PORT_ZOOM_DIRECT_MODE)
        {
            u32NextIndex = pstZoomInfo->stZoomAttr.u32FromEntryIndex;
        }
        if (u32Index < pstZoomInfo->u32EntryNum)
        {
            CamOsMemcpy(&pstZoomInfo->stZoomCropWin, &pstZoomInfo->pVirZoomTable[u32Index].stCropWin, sizeof(MI_SYS_WindowRect_t));
            pstChnRes->bStart = 1;
            if (pstPassDebugInfo->u32Dbglev & 0x40)
            {
                ISP_DBG_PRINT(1089, "curindex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32Index, pstZoomInfo->pVirZoomTable[u32Index].stCropWin.u16X,
                              pstZoomInfo->pVirZoomTable[u32Index].stCropWin.u16Y, pstZoomInfo->pVirZoomTable[u32Index].stCropWin.u16Width,
                              pstZoomInfo->pVirZoomTable[u32Index].stCropWin.u16Height, pstZoomInfo->pVirZoomTable[u32Index].u8ZoomSensorId);
            }
            if (pstPassDebugInfo->u32Dbglev & 0x40)
            {
                ISP_DBG_PRINT(1096, "u32NextIndex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32NextIndex, pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16X,
                              pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Y, pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Width,
                              pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Height, pstZoomInfo->pVirZoomTable[u32NextIndex].u8ZoomSensorId);
            }
            if (pstZoomInfo->pVirZoomTable[u32Index].u8ZoomSensorId != pstZoomInfo->pVirZoomTable[u32NextIndex].u8ZoomSensorId)
            {
                pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR;
            }
            if (pstPassDebugInfo->u32Dbglev & 0x40)
            {
                ISP_DBG_PRINT(1109, "ZOOM status %d \n", pstZoomInfo->eZoomStatus);
            }
        }
        else
        {
            DBG_ERR(1113, "zoom index %d over range entry num %d \n", u32Index, pstZoomInfo->u32EntryNum);
        }
    }
    if (pstZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR)
    {
        pstZoomInfo->u16ZoomChangeSnrTaskFence = pstInputTask->u16TaskFence;
        pstChnRes->bStart = 0;
    }
    pstZoomInfo->u32CurZoomIndex = u32Index;
    pstZoomInfo->u32NextZoomIndex = u32NextIndex;
    return 0;
}

mi_sys_TaskPrepareRes_e MI_ISP_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_ISP_IMPL_PassId_e ePassId;
    mi_sys_TaskPrepareRes_e ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo;
    MI_U8 u8IspSubChnId;

    if (pstInputTask == NULL)
    {
        DBG_ERR(2031, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstBufConfig == NULL)
    {
        DBG_ERR(2032, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pUsrData == NULL)
    {
        DBG_ERR(2033, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    ePassId = pstInputTask->u8PassId;
    pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    if (ePassId > E_MI_ISP_POST_PASSID)
    {
        MI_SYS_PROC_BugOn(2039);
    }
    if (pstDevDbgAttr->u32Dbglev & 2)
    {
        ISP_DBG_PRINT(2041, "Chn %d Pass %d flow \n", pstInputTask->u16ChnId, ePassId);
    }
    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != 0)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstInputBuffInfo = &pstPassCommonRes->stInputPortRes[0].stInputBuffInfo;
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stPrePareFuncDbg);
    if (pstInputTask->u16MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL || pstChnRes->bStart != 1)
    {
        if (pstPassDebugInfo->u32Dbglev & 2)
        {
            ISP_DBG_PRINT(2066, "maxinputnum %d, inputbufinfo %px, status %d \n", pstInputTask->u16MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);
        }
        goto DROP_EXIT;
    }
    if (!MI_ISP_PASS_AwbDoneWait(pstChnRes, pstPassCommonRes, pstInputTask))
    {
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }
    if (_MI_ISP_PASS_CheckRealTimeAtomOverRange(&pstChnRes->stIspPrePassRes.stPassCommonRes) == 1)
    {
        DBG_WRN(2082, "dev %d, chn %d, pass %d MI_ISP_PASS_CheckRealTimeAtomOverRange \n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }
    if (_MI_ISP_PASS_CheckPassWorkingAtomOverRange(pstChnRes, pstPassCommonRes) == 1 || _MI_ISP_PASS_CheckWorkingAtomOverRange(pstPassCommonRes) == 1)
    {
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }
    if (MI_ISP_TRANS_SysInputTaskToCommonBufferInfo(pstChnRes, pstPassCommonRes, pstInputTask, pstInputBuffInfo) != 0)
    {
        DBG_ERR(2103, "dev %d, chn %d, pass %d TransSysInputTaskToCommonBufferInfo FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }
    if (MI_ISP_CHECK_InputBuffValid(pstDevRes, pstPassCommonRes, pstInputBuffInfo) != 0)
    {
        DBG_ERR(2113, "dev %d, chn %d, pass %d CheckInputBuffValid FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }
    for (u8IspSubChnId = 0; u8IspSubChnId < pstChnRes->u32TotalMultiChnNum; u8IspSubChnId++)
    {
        if (MI_ISP_CHECK_ChnParamValid(pstDevRes->devId, pstChnRes->chnId, &pstChnRes->stSubChnRes[u8IspSubChnId].stOrgIspChnParam) != 0)
        {
            DBG_ERR(2127, "dev %d, chn %d, pass %d CheckChnParamValid FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
            goto DROP_EXIT;
        }
    }
    if (_MI_ISP_PASS_StInputRectConfig(pstChnRes, pstPassCommonRes) != 0)
    {
        DBG_ERR(2136, "dev %d, chn %d, pass %d _MI_ISP_PASS_StInputRectConfig FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }
    if (_MI_ISP_PASS_StOutputRectConfig(pstChnRes, pstPassCommonRes) != 0)
    {
        DBG_ERR(2144, "dev %d, chn %d, pass %d _MI_ISP_PASS_StOutputRectConfig FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }
    _MI_ISP_PASS_CopySaveUserConfig(pstChnRes, pstPassCommonRes);
    MI_ISP_PASS_EffectOverlap(pstChnRes, &pstPassCommonRes->stInputPortRes[0], &pstPassCommonRes->stOutputPortRes[1]);
    MI_ISP_PASS_ParseOutPutPortSideBandMsg(pstDevRes, pstChnRes, pstPassCommonRes);
    if (_MI_ISP_PASS_OutPutBufferConfig(pstChnRes, pstPassCommonRes, pstInputTask, pstBufConfig) != 0)
    {
        DBG_ERR(2161, "dev %d, chn %d, pass %d _MI_ISP_PASS_OutPutBufferConfig FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }
    _MI_ISP_PASS_GetDiParam(pstInputBuffInfo, &pstChnRes->stSubChnRes[0]);
    if (pstChnRes->eFirstPass == ePassId)
    {
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
        MI_U32 u32PlaneIndex;

        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            _MI_ISP_PASS_IsNeedForceMetaDataChange(pstSubChnRes, pstInputBuffInfo);
            if (_MI_ISP_PASS_CheckNeedDropByColorTrans(pstSubChnRes, pstInputBuffInfo, pstPassCommonRes, pstInputTask))
            {
                DBG_KMSG(2201, "dev %d, chn %d, pass %d _MI_ISP_PASS_CheckNeedDropByColorTrans need drop\n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                goto DROP_EXIT;
            }
            if (_MI_ISP_PASS_IsNeedIspInputCfg(pstChnRes, pstSubChnRes, pstPassCommonRes) != 0)
            {
                DBG_KMSG(2210, "dev %d, chn %d, pass %d _MI_ISP_PASS_IsNeedIspInputCfg FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                goto DROP_EXIT;
            }
            if (pstSubChnRes->bNeedIspInputCfg && CamOsAtomicRead(&pstChnRes->stIspPostPassRes.stPassCommonRes.stAtomTask) != 0)
            {
                DBG_KMSG(2223, "Dev %d, Chn %d, pass %d, subchn %d, Reopen wait for total task number to 0!\n", pstChnRes->devId, pstChnRes->chnId, ePassId, u8IspSubChnId);
                goto DROP_EXIT;
            }
        }
    }
    if (pstChnRes->eLastPass == ePassId)
    {
        if (MI_ISP_CHECK_ZoomInfoValid(&pstChnRes->stZoomInfo) == 0)
        {
            _MI_ISP_PASS_SetChnSmoothZoom(pstChnRes, pstPassCommonRes, pstInputTask);
        }
    }
    if (pstChnRes->eLastPass != ePassId)
    {
        pstBufConfig->bSupportInplaceProcess[0] = 1;
    }
    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
    goto EXIT;

DROP_EXIT:
    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
EXIT:
    if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP && pstChnRes->eFirstPass != ePassId)
    {
        DBG_ERR(2263, "Dev %d Chn %d Pass %d Drop when run 3 pass!\n", pstChnRes->devId, pstChnRes->chnId, ePassId);
    }
    MI_ISP_DEBUG_PrepareInputTask(pstDevRes, pstPassCommonRes, pstInputTask, &ePrePareTaskStatus);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return ePrePareTaskStatus;
}

static MI_S32 _MI_ISP_PASS_IsNeedForceAckChange(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_U32 u32PlaneIndex;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_U8 u8ReplaceAckTieMask = 0;

    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
        pstSubChnRes->bNeedIspAckTieCfg = 1;
        if (pstPassCommonRes->stOutputPortRes[0].stBindModeInfo.eModId == E_MI_MODULE_ID_SCL)
        {
            u8ReplaceAckTieMask |= pstSubChnRes->u8MhalAcktieMask | 1;
        }
        else
        {
            u8ReplaceAckTieMask |= pstSubChnRes->u8MhalAcktieMask & ~1;
        }
        pstSubChnRes->u8MhalAcktieMask = u8ReplaceAckTieMask;
    }
    return 0;
}

static MI_S32 _MI_ISP_PASS_SetOutputTaskDropFlag(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8 u8PortId;

    for (u8PortId = 0; u8PortId < 2; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] != NULL && pstPassCommonRes->u32NeedDropFrameCnt != 0)
        {
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = 1;
            pstOutputTask->bRewindOutputPortBuf[u8PortId] = 1;
        }
    }
    return 0;
}

static MI_S32 _MI_ISP_PASS_SetZoomSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo;
    MI_U32 u8PortId;

    pstZoomInfo = &pstChnRes->stZoomInfo;
    for (u8PortId = 0; u8PortId < 2; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] != NULL)
        {
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg = (MI_U64)(pstZoomInfo->stZoomCropWin.u16X & 0x1fff) | ((MI_U64)(pstZoomInfo->stZoomCropWin.u16Y & 0xfff) << 13) | ((MI_U64)(pstZoomInfo->stZoomCropWin.u16Width & 0x1fff) << 25) | ((MI_U64)(pstZoomInfo->stZoomCropWin.u16Height & 0xfff) << 38) | ((MI_U64)(pstZoomInfo->u16SCLOutputPortMask & 0xff) << 50) | ((MI_U64)1 << 60);
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg |= (MI_U64)1 << 59;
        }
    }
    return 0;
}

static MI_BOOL _MI_ISP_PASS_RootIsFrame(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassInputRes_t *pstPassInputPortRes)
{
    return pstPassInputPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE || pstChnRes->stSubChnRes[0].stIspChnParam.eRot != E_MI_SYS_ROTATE_NONE || pstChnRes->stSubChnRes[0].stIspChnParam.bFlip == 1 || pstChnRes->stSubChnRes[0].ispCfg.aiCfg.aiBnrType != E_ISP_AI_BNR_SOURCE_TYPE_NONE || pstChnRes->u32SkipPass == 0 || pstChnRes->stSubChnRes[0].ispCfg.aiCfg.aiWdrType != 0;
}

static MI_S32 _MI_ISP_PASS_SetRootIsFrameSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_U32 u8PortId;
    MI_BOOL bFrame = 1;

    for (u8PortId = 0; u8PortId < 2; u8PortId++)
    {
        if (pstPassCommonRes->ePassId == E_MI_ISP_PRE_PASSID && pstOutputTask->pastOutputPortBufInfo[u8PortId] != NULL && _MI_ISP_PASS_RootIsFrame(pstChnRes, &pstPassCommonRes->stInputPortRes[0]))
        {
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg = (MI_U64)bFrame | ((MI_U64)5 << 60);
        }
    }
    return 0;
}

mi_sys_TaskPrepareRes_e MI_ISP_PASS_OnPrepareOutputTaskMetaInfo(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskPrepareRes_e eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_IMPL_PassCommonRes_t *pstLastPassRes;
    MI_ISP_IMPL_PassInputRes_t *pstInputRes;
    MI_ISP_IMPL_PassId_e ePassId;

    if (pstInputTask == NULL)
    {
        DBG_ERR(2288, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstDevRes == NULL)
    {
        DBG_ERR(2289, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    ePassId = pstInputTask->u8PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    if (pstDevDbgAttr->u32Dbglev & 2)
    {
        ISP_DBG_PRINT(2295, "Chn %d Pass %d flow \n", pstInputTask->u16ChnId, ePassId);
    }
    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != 0)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstInputRes = &pstPassCommonRes->stInputPortRes[0];
    if (ePassId == pstChnRes->eLastPass)
    {
        MI_ISP_PASS_LdcPrepare(pstDevRes, pstInputRes, pstMHALCMDQ, pstInputTask, pstOutputTask);
        if (MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo(pstChnRes, pstPassCommonRes, pstOutputTask) != 0)
        {
            DBG_ERR(2336, "dev %d, chn %d, pass %d MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
            eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
            goto exit;
        }
        if (MI_ISP_CHECK_OutputBufferInfo(pstPassCommonRes, pstOutputTask) != 0)
        {
            DBG_WRN(2344, "dev %d, chn %d, pass %d CheckOutputBuffInfo FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, ePassId);
            eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
            goto exit;
        }
        _MI_ISP_PASS_IsNeedForceAckChange(pstChnRes, pstPassCommonRes);
        _MI_ISP_PASS_CopyInputToOutputBufferInfo(pstInputTask, pstOutputTask);
        _MI_ISP_PASS_SetOutputTaskDropFlag(pstPassCommonRes, pstOutputTask);
        MI_ISP_IMPL_SetModParamsToSys(pstChnRes, pstPassCommonRes, pstOutputTask);
    }
    else
    {
        pstLastPassRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnRes->eLastPass);
        pstLastPassRes->u32NeedDropFrameCnt += pstPassCommonRes->u32NeedDropFrameCnt;
        pstPassCommonRes->u32NeedDropFrameCnt = 0;
        if (pstInputRes->stInputBuffInfo.stPlaneBuffInfo[0].u64MetaInfo != 0)
        {
            pstLastPassRes->stInputPortRes[0].stInputBuffInfo.stPlaneBuffInfo[0].u64MetaInfo = pstInputRes->stInputBuffInfo.stPlaneBuffInfo[0].u64MetaInfo;
        }
        _MI_ISP_PASS_CopyInputToOutputBufferInfo(pstInputTask, pstOutputTask);
    }
    if (MI_ISP_CHECK_ZoomInfoValid(&pstChnRes->stZoomInfo) == 0)
    {
        _MI_ISP_PASS_SetZoomSideBandMsg(pstOutputTask, pstChnRes, pstPassCommonRes);
    }
    else
    {
        _MI_ISP_PASS_SetRootIsFrameSideBandMsg(pstOutputTask, pstChnRes, pstPassCommonRes);
    }
exit:
    MI_ISP_DEBUG_PrepareOutTaskMetaInfo(pstDevRes, pstPassCommonRes, pstOutputTask, &eTaskPrepareRes);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return eTaskPrepareRes;
}

#ifndef MI_ISP_GET_TIME_US
#define MI_ISP_GET_TIME_US(u64Time)                                                    \
    do                                                                                 \
    {                                                                                  \
        CamOsTimespec_t stTime1;                                                       \
        CamOsGetMonotonicTime(&stTime1);                                               \
        (u64Time) = (MI_U64)stTime1.nSec * 1000000 + (MI_S64)stTime1.nNanoSec / 1000;  \
    } while (0)
#endif

static MI_S32 _MI_ISP_PASS_ProcessCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_U32 idx = pstSubChnRes->u32PlaneIndex;
    MI_ISP_IMPL_PassInputRes_t *pstInputRes = &pstPassCommonRes->stInputPortRes[0];
    MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo = &pstInputRes->stInputBuffInfo;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes;
    MI_ISP_IMPL_BuffInfo_t *pstOutputBuffInfo;
    MI_SYS_WindowRect_t *pstOutputCropRect;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    ISP_InBufConfig_t *pstIspInBufCfg = &pstSubChnRes->ispCfg.inBufCfg;
    ISP_OutConfig_t *pstIspOutCfg;
    MI_S32 s32Ret = 0;
    MI_U32 portId;
    MI_U64 u64IspProcessBegTime = 0;
    MI_U64 u64IspProcessEndTime = 0;
    MI_U32 u32SkipPass;

    pstPassCommonRes->eWaitNode = E_ISP_WAIT_NODE_NONE;
    if (pstInputRes->stBindSetting.u16BindMode == 1)
    {
        pstIspInBufCfg->stride[0] = pstInputBuffInfo->stPlaneBuffInfo[idx].u32Stride[0];
        pstIspInBufCfg->stride[1] = pstInputBuffInfo->stPlaneBuffInfo[idx].u32Stride[1];
        pstIspInBufCfg->stride[2] = pstInputBuffInfo->stPlaneBuffInfo[idx].u32Stride[2];
        pstIspInBufCfg->buffHeight = pstInputBuffInfo->stBufferRect.u16Height;
        pstIspInBufCfg->phyAddr[0] = pstInputBuffInfo->stPlaneBuffInfo[idx].phyAddr[0] + pstInputBuffInfo->stPlaneBuffInfo[idx].u32IspInYaddrShift;
        pstIspInBufCfg->phyAddr[1] = pstInputBuffInfo->stPlaneBuffInfo[idx].phyAddr[1] + pstInputBuffInfo->stPlaneBuffInfo[idx].u32IspInCaddrShift;
        pstIspInBufCfg->phyAddr[2] = pstInputBuffInfo->stPlaneBuffInfo[idx].phyAddr[2];
        pstIspInBufCfg->metaInfo = pstInputBuffInfo->stPlaneBuffInfo[idx].u64MetaInfo;
        pstSubChnRes->ispCfg.staCfg.vifStaCfg.pPhyMetaDataAddr = pstInputBuffInfo->stPlaneBuffInfo[idx].phyMetaDataAddr;
        pstSubChnRes->ispCfg.staCfg.vifStaCfg.pMetaDataSize = pstInputBuffInfo->stPlaneBuffInfo[idx].u32MetaDataSize;
        if (pstChnRes->u32MultidevTotalPlanenum > 1
            && (pstSubChnRes->stIspChnParam.eRot == E_MI_SYS_ROTATE_180 || pstSubChnRes->stIspChnParam.eRot == E_MI_SYS_ROTATE_270 || pstSubChnRes->stIspChnParam.bMirror))
        {
            u32 addIdx = pstChnRes->u32MultidevTotalPlanenum - 1 - pstSubChnRes->u32PlaneIndexShift;

            pstIspInBufCfg->phyAddr[0] = pstInputBuffInfo->stPlaneBuffInfo[addIdx].phyAddr[0] + pstInputBuffInfo->stPlaneBuffInfo[addIdx].u32IspInYaddrShift;
            pstIspInBufCfg->phyAddr[1] = pstInputBuffInfo->stPlaneBuffInfo[addIdx].phyAddr[1] + pstInputBuffInfo->stPlaneBuffInfo[addIdx].u32IspInCaddrShift;
            pstIspInBufCfg->phyAddr[2] = pstInputBuffInfo->stPlaneBuffInfo[addIdx].phyAddr[2];
        }
    }
    for (portId = 1; portId < 3; portId++)
    {
        pstIspOutCfg = &pstSubChnRes->ispCfg.outCfg[portId];
        CamOsMemset(pstIspOutCfg, 0, sizeof(*pstIspOutCfg));
        if (pstOutputTask->pastOutputPortBufInfo[portId] == NULL)
        {
            continue;
        }
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        pstOutputBuffInfo = &pstOutputPortRes->stOutputBuffInfo;
        pstOutputCropRect = &pstOutputPortRes->stOutPutParam.stCropRect;
        pstIspOutCfg->portEnable = 1;
        if (pstOutputPortRes->stPortDebugInfo.u32MetaDataTypeMask & 1)
        {
            pstIspOutCfg->motOutputEn = 1;
            pstIspOutCfg->motPhyAddr = pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.phyMetaDataAddr[0];
        }
        if (portId == 1)
        {
            pstIspOutCfg->format = pstOutputBuffInfo->stPlaneBuffInfo[idx].ePixelFormat;
            pstIspOutCfg->compressMode = pstOutputBuffInfo->eCompressMode;
            pstIspOutCfg->crcMode = pstOutputBuffInfo->bCrcCheck ? E_ISP_CRC_MODE_OUTSIDE : E_ISP_CRC_MODE_OFF;
            pstIspOutCfg->cropEnable = 1;
            pstIspOutCfg->rectCrop.x = pstOutputCropRect->u16X;
            pstIspOutCfg->rectCrop.y = pstOutputCropRect->u16Y;
            pstIspOutCfg->rectCrop.w = pstOutputCropRect->u16Width;
            pstIspOutCfg->rectCrop.h = pstOutputCropRect->u16Height;
            if (pstChnRes->u32MultidevTotalPlanenum > 1)
            {
                if (pstOutputPortRes->eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
                {
                    pstIspOutCfg->rectCrop.x = pstOutputCropRect->u16X + pstSubChnRes->u32OverlapOffset;
                }
                else if (pstOutputPortRes->eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
                {
                    pstIspOutCfg->rectCrop.y = pstOutputCropRect->u16Y + pstSubChnRes->u32OverlapOffset;
                }
            }
        }
        else
        {
            idx = 0;
        }
        pstIspOutCfg->stride[0] = pstOutputBuffInfo->stPlaneBuffInfo[idx].u32Stride[0];
        pstIspOutCfg->stride[1] = pstOutputBuffInfo->stPlaneBuffInfo[idx].u32Stride[1];
        pstIspOutCfg->stride[2] = pstOutputBuffInfo->stPlaneBuffInfo[idx].u32Stride[2];
        pstIspOutCfg->phyAddr[0] = pstOutputBuffInfo->stPlaneBuffInfo[idx].phyAddr[0];
        pstIspOutCfg->phyAddr[1] = pstOutputBuffInfo->stPlaneBuffInfo[idx].phyAddr[1];
        pstIspOutCfg->phyAddr[2] = pstOutputBuffInfo->stPlaneBuffInfo[idx].phyAddr[2];
        pstIspOutCfg->metaInfo = pstInputBuffInfo->stPlaneBuffInfo[idx].u64MetaInfo;
        pstIspOutCfg->frameIdx = pstOutputBuffInfo->u32SequenceNumber + pstOutputPortRes->stPortDebugInfo.u32BaseFrameIdx;
        MI_ISP_TRANS_LayOutToExtDmaType(pstOutputBuffInfo->ePhylayoutType, &pstIspOutCfg->wdmaType);
        pstPassCommonRes->eWaitNode |= portId;
    }
    if (pstMHALCMDQ != NULL)
    {
        MI_U32 u32idleCmdqBuffNum = pstMHALCMDQ->MHAL_CMDQ_CheckBufAvailable(pstMHALCMDQ, 0);

        if (pstPassDebugInfo->u32Dbglev & 1)
        {
            ISP_DBG_PRINT(175, "dev %d,chn %d subisp %d planeIdx %d pass %d,cmdq 0x%px,idle cmdq buffer num %d ,atomic %d fence %d\n", pstChnRes->devId, pstChnRes->chnId,
                          pstSubChnRes->u32SubChnId, pstSubChnRes->u32PlaneIndex, pstPassCommonRes->ePassId, pstMHALCMDQ, u32idleCmdqBuffNum,
                          CamOsAtomicRead(&pstPassCommonRes->stAtomTask) + 1, pstOutputTask->u16TaskFence);
        }
        if (u32idleCmdqBuffNum < 0x975)
        {
            DBG_WRN(184, "idle cmdq buffer num %d \n", u32idleCmdqBuffNum);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    pstSubChnRes->ispCfg.sequenceNum = pstInputBuffInfo->u32GlobalSequenceNumber;
    u32SkipPass = (MI_U32)pstOutputTask->pOutputTaskDrvPrivData;
    if (u32SkipPass != 0)
    {
        MI_ISP_GET_TIME_US(u64IspProcessBegTime);
        s32Ret = DRV_ISP_ProcessChannel(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstMHALCMDQ);
        if (s32Ret != 0)
        {
            DBG_ERR(199, "DRV_ISP_ProcessChannel error, ret:%d\n", s32Ret);
        }
        MI_ISP_GET_TIME_US(u64IspProcessEndTime);
    }
    else
    {
        switch (pstPassCommonRes->ePassId)
        {
            case E_MI_ISP_PRE_PASSID:
            {
                MI_U32 temp;

                pstIspInBufCfg->rect.x = pstSubChnRes->ispCfg.inCfg.rect.x;
                pstIspInBufCfg->rect.y = pstSubChnRes->ispCfg.inCfg.rect.y;
                temp = pstIspInBufCfg->rect.x > 63 ? 0 : pstIspInBufCfg->rect.x;
                pstIspInBufCfg->rect.w = pstSubChnRes->ispCfg.inCfg.rect.w > temp ? pstSubChnRes->ispCfg.inCfg.rect.w - temp : 0;
                pstIspInBufCfg->rect.h = pstSubChnRes->ispCfg.inCfg.rect.h;
                s32Ret = DRV_ISP_SwitchSegFe(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstMHALCMDQ);
                if (s32Ret != 0)
                {
                    DBG_ERR(224, "SwitchSegFe, ret:%d\n", s32Ret);
                }
                s32Ret = DRV_ISP_ProcessInDma(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstIspInBufCfg, pstMHALCMDQ);
                if (s32Ret != 0)
                {
                    DBG_ERR(230, "ProcessInDma, ret:%d\n", s32Ret);
                }
                break;
            }
            case E_MI_ISP_AI_PASSID:
                s32Ret = DRV_ISP_SwitchSegIpu(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstMHALCMDQ);
                if (s32Ret != 0)
                {
                    DBG_ERR(238, "SwitchSegIpu, ret:%d\n", s32Ret);
                }
                break;
            case E_MI_ISP_POST_PASSID:
                s32Ret = DRV_ISP_ProcessOutDma(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstSubChnRes->ispCfg.outCfg, pstMHALCMDQ);
                if (s32Ret != 0)
                {
                    DBG_ERR(246, "ProcessOutDma, ret:%d\n", s32Ret);
                }
                s32Ret = DRV_ISP_SwitchSegBe(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstMHALCMDQ);
                if (s32Ret != 0)
                {
                    DBG_ERR(252, "SwitchSegBe, ret:%d\n", s32Ret);
                }
                break;
            default:
                break;
        }
    }
    pstPassDebugInfo->u64IspProcessCurTime = u64IspProcessEndTime > u64IspProcessBegTime ? u64IspProcessEndTime - u64IspProcessBegTime : u64IspProcessBegTime - u64IspProcessEndTime;
    pstPassDebugInfo->u64IspProcessMaxTime = pstPassDebugInfo->u64IspProcessCurTime > pstPassDebugInfo->u64IspProcessMaxTime ? pstPassDebugInfo->u64IspProcessCurTime : pstPassDebugInfo->u64IspProcessMaxTime;
    if (pstPassDebugInfo->u32Dbglev & 0x10)
    {
        ISP_DBG_PRINT(265, "mhal ISP Process current time %llu, maxtime %llu \n", pstPassDebugInfo->u64IspProcessCurTime, pstPassDebugInfo->u64IspProcessMaxTime);
    }
    if (pstMHALCMDQ != NULL && (pstPassDebugInfo->u32Dbglev & 1))
    {
        MI_U32 u32idleCmdqBuffNum = pstMHALCMDQ->MHAL_CMDQ_CheckBufAvailable(pstMHALCMDQ, 0);

        if (pstPassDebugInfo->u32Dbglev & 1)
        {
            ISP_DBG_PRINT(272, "dev %d,chn %d subisp %d planeIdx %d pass %d,cmdq 0x%px,idle cmdq buffer num %d ,atomic %d \n", pstChnRes->devId, pstChnRes->chnId,
                          pstSubChnRes->u32SubChnId, pstSubChnRes->u32PlaneIndex, pstPassCommonRes->ePassId, pstMHALCMDQ, u32idleCmdqBuffNum,
                          CamOsAtomicRead(&pstPassCommonRes->stAtomTask) + 1);
        }
    }
    return s32Ret;
}

static MI_BOOL _MI_ISP_PASS_HaveOutputBuffer(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_BOOL *pbAllFrameRateCtl)
{
    MI_ISP_PORT portId;
    MI_BOOL bHaveBuffer = 0;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;

    if (pstOutputTask == NULL)
    {
        if (pstPassDebugInfo->u32Dbglev & 2)
        {
            ISP_DBG_PRINT(1518, "output task %px \n", pstOutputTask);
        }
        pstPassDebugInfo->u32EnqueOutTaskNullCnt++;
        return 0;
    }
    for (portId = 0; portId < 2; portId++)
    {
        MI_ISP_IMPL_PassOutputRes_t *pstIspOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];

        if (pstOutputTask->pastOutputPortBufInfo[portId] != NULL)
        {
            pstIspOutputPortRes->stPortDebugInfo.u64GetOutputBufferCnt++;
            if (pstPassDebugInfo->u32Dbglev & 0x80)
            {
                ISP_DBG_PRINT(1533, "devid %d, chnid %d, port%d, enqueue time %llu, phyaddr %llu\n", pstPassCommonRes->devId, pstOutputTask->u16ChnId, portId,
                              pstPassDebugInfo->stEnqueFuncDbg.u64EnterTime, pstIspOutputPortRes->stOutputBuffInfo.stPlaneBuffInfo[0].phyAddr[0]);
            }
            bHaveBuffer = 1;
        }
        else if (pstIspOutputPortRes->bEnable == 1)
        {
            pstIspOutputPortRes->stPortDebugInfo.u64GetOutputBuffFailCnt++;
        }
    }
    return bHaveBuffer;
}

static mi_sys_TaskStatus_e _MI_ISP_PASS_GetLastEnqueStatus(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    u64 u64SideBandMsg = 0;
    mi_sys_TaskStatus_e eLastPassStatus = E_MI_SYS_TASK_RUNING;
    MI_ISP_IMPL_PassId_e ePassId = pstPassCommonRes->ePassId;

    if (ePassId != pstChnRes->eLastPass)
    {
        g_miSysInternalApis.mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstPassCommonRes->chnId, ePassId, 0, &u64SideBandMsg);
        if ((u64SideBandMsg >> 60) != 0xb)
        {
            MI_SYS_PROC_BugOn(1636);
        }
        eLastPassStatus = u64SideBandMsg & 0xffff;
        if (ePassId != pstChnRes->eFirstPass)
        {
            g_miSysInternalApis.mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, pstPassCommonRes->chnId, ePassId, 0, (0xbULL << 60) | eLastPassStatus);
        }
    }
    return eLastPassStatus;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnEnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_BOOL bAllFrameRateCtl = 1;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DROP;
    MI_U8 u8IspSubChnId = 0;
    MI_U8 u8AckMask;
    MI_U32 u32PlaneIndex;
    MI_U32 u32WaitDoneIndex = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo;
    MI_ISP_IMPL_PassInputRes_t *pstInputRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_IMPL_PassId_e ePassId;

    if (pstInputTask == NULL)
    {
        DBG_ERR(2404, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pUsrData == NULL)
    {
        DBG_ERR(2405, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    ePassId = pstInputTask->u8PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    if (pstDevDbgAttr->u32Dbglev & 2)
    {
        ISP_DBG_PRINT(2411, "Chn %d Pass %d flow \n", pstInputTask->u16ChnId, ePassId);
    }
    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != 0)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstInputRes = &pstPassCommonRes->stInputPortRes[0];
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    eTaskStatus = _MI_ISP_PASS_GetLastEnqueStatus(pstDevRes, pstChnRes, pstPassCommonRes);
    if (eTaskStatus != E_MI_SYS_TASK_RUNING)
    {
        goto EXIT;
    }
    if (pstChnRes->eLastPass == ePassId)
    {
        MI_ISP_PASS_SetSkipPass(pstChnRes);
    }
    pstInputTask->pInputTaskDrvPrivData = (void *)pstChnRes->u32SkipPass;
    if (pstOutputTask != NULL)
    {
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstChnRes->u32SkipPass;
    }
    if (pstChnRes->u32SkipPass & (1 << ePassId))
    {
        if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) > 0)
        {
            g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, ePassId, -1, 0);
        }
        eTaskStatus = E_MI_SYS_TASK_RUNING;
        goto EXIT;
    }
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stEnqueFuncDbg);
    if (pstPassDebugInfo->u32Dbglev & 0x80)
    {
        ISP_DBG_PRINT(2452, "devid %d, chnid %d, enqueue time %llu, phyaddr %llu\n", pstDevRes->devId, pstInputTask->u16ChnId, pstPassDebugInfo->stEnqueFuncDbg.u64EnterTime,
                      pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);
    }
    if (pstInputTask->u16MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL || pstChnRes->bStart != 1)
    {
        if (pstPassDebugInfo->u32Dbglev & 2)
        {
            ISP_DBG_PRINT(2468, "maxValidinputNum %d, inputbufferinfo %px, chn bstart %d\n", pstInputTask->u16MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);
        }
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    pstDevRes->pstCmdQInf = pstMHALCMDQ;
    {
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;

        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            if (pstSubChnRes->bNeedIspInputCfg == 1)
            {
                if (pstSubChnRes->ispCfg.inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE)
                {
                    MI_ISP_IMPL_VifInputMaskRealtime(pstChnRes->devId, 1);
                }
                MI_ISP_TRANS_OverlapToOffset(pstChnRes->eOverlap, &pstSubChnRes->ispCfg.inCfg.overlap);
                if (DRV_ISP_ConfigChannel(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg) != 0)
                {
                    DBG_ERR(2492, "Dev %d, Chn %d, pass %d, subchn %d, DRV_ISP_ConfigChannel Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, u8IspSubChnId);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                if (pstSubChnRes->ispCfg.inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE)
                {
                    MI_ISP_IMPL_VifInputMaskRealtime(pstChnRes->devId, 0);
                }
                else if (pstChnRes->u32CurModelId != 0)
                {
                    ISP_ModParaInfoCus3aParam_t stCus3AParams = {0};

                    if (DRV_ISP_Cus3aGetAeStable(pstDevRes->devId, pstInputTask->u16ChnId))
                    {
                        if (DRV_ISP_GetModParaInfoCus3aParam(pstDevRes->devId, pstInputTask->u16ChnId, &stCus3AParams) == 0
                            && (stCus3AParams.isoGain > pstChnRes->u32ModelParam[1] || stCus3AParams.isoGain < pstChnRes->u32ModelParam[0]))
                        {
                            DBG_WRN(2514, "Model suggested parameters: (%d~%d) cur: %d\n", pstChnRes->u32ModelParam[0], pstChnRes->u32ModelParam[1], stCus3AParams.isoGain);
                        }
                    }
                }
                if (pstSubChnRes->ispCfg.rotCfg.type != E_ISP_ROT_TYPE_OFF && pstPassCommonRes->u32NeedDropFrameCnt == 0)
                {
                    pstPassCommonRes->u32NeedDropFrameCnt = 1;
                }
                pstSubChnRes->bNeedIspInputCfg = 0;
                pstSubChnRes->bHwReset = 0;
                pstPassDebugInfo->u64HalInputCfgCnt++;
            }
            if (pstSubChnRes->bNeedIspAckTieCfg == 1)
            {
                if (DRV_ISP_ConfigAcktie(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstSubChnRes->u8MhalAcktieMask, pstDevRes->pstCmdQInf) != 0)
                {
                    DBG_ERR(2538, "Dev %d, Chn %d, pass %d, subchn %d, DRV_ISP_ConfigAcktie Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, u8IspSubChnId);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                pstSubChnRes->bNeedIspAckTieCfg = 0;
            }
        }
    }
    if (!_MI_ISP_PASS_HaveOutputBuffer(pstOutputTask, pstPassCommonRes, &bAllFrameRateCtl))
    {
        if (pstPassDebugInfo->u32Dbglev & 2)
        {
            ISP_DBG_PRINT(2559, "Dev %d, Chn %d, pass %d, all output not get output buffer, drop \n", pstChnRes->devId, pstChnRes->chnId, ePassId);
        }
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstMHALCMDQ == NULL)
    {
        pstInputTask->pInputTaskDrvPrivData = (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt;
    }
    else
    {
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstChnRes->u32SkipPass;
    }
    pstDevRes->u16TaskFence = pstOutputTask->u16TaskFence;
    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;

        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
        if (MI_ISP_PASS_LdcProcess(pstDevRes, pstSubChnRes, pstInputRes, pstMHALCMDQ, pstInputTask, pstOutputTask) == 0)
        {
            u8AckMask = pstSubChnRes->u8MhalAcktieMask | 2;
        }
        else
        {
            u8AckMask = pstSubChnRes->u8MhalAcktieMask & ~2;
        }
        if (pstSubChnRes->u8MhalAcktieMask != u8AckMask)
        {
            pstSubChnRes->u8MhalAcktieMask = u8AckMask;
            if (DRV_ISP_ConfigAcktie(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstSubChnRes->u8MhalAcktieMask, pstDevRes->pstCmdQInf) != 0)
            {
                DBG_ERR(2611, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetAck Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, u8IspSubChnId);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
        }
        if (_MI_ISP_PASS_ProcessCfg(pstChnRes, pstSubChnRes, pstPassCommonRes, pstOutputTask, pstMHALCMDQ) != 0)
        {
            DBG_ERR(2621, "Dev %d, Chn %d, pass %d, planeIdx %d, MI_ISP_DRVCFG_ProcessCfg Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, u32PlaneIndex);
            eTaskStatus = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }
        if (pstChnRes->u32MultidevTotalPlanenum > 1 && MI_ISP_CHECK_IsWaitDoneIndex(pstChnRes, u32PlaneIndex))
        {
            for (; u32WaitDoneIndex <= u32PlaneIndex; u32WaitDoneIndex++)
            {
                MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32WaitDoneIndex, &pstSubChnRes);
                pstSubChnRes->ispCfg.waitNode = pstPassCommonRes->eWaitNode;
                if (DRV_ISP_ProcessWaitDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstMHALCMDQ) != 0)
                {
                    DBG_ERR(2640, "Dev %d, Chn %d, pass %d planeIdx %u,DRV_ISP_ProcessWaitDone Fail cmdq %px\n", pstChnRes->devId, pstChnRes->chnId, ePassId, u32WaitDoneIndex, pstMHALCMDQ);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                MI_ISP_PASS_LdcStitchBarrier(pstDevRes, pstDevRes->pstCmdQInf);
            }
        }
    }
    eTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    if (eTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        if (pstInputTask->pastInputPortBufInfo[0] != NULL && pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME
            && pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA && ePassId == E_MI_ISP_PRE_PASSID)
        {
            DBG_KMSG(2662, "enq msg, pass:%d\n", ePassId);
            MI_ISP_PASS_SetEnqueueMsg(pstDevRes->devId, pstInputTask->u16ChnId, ePassId, 1);
        }
        CamOsAtomicIncReturn(&pstPassCommonRes->stAtomTask);
        if (ePassId == MI_ISP_PASS_GetFirstValidPass(pstChnRes->u32SkipPass))
        {
            CamOsAtomicIncReturn(&pstDevRes->stDevTaskAtom);
        }
        CamOsAtomicIncReturn(&pstDevRes->stDevPassTaskAtom[ePassId]);
    }
    if (ePassId == E_MI_ISP_POST_PASSID)
    {
        g_miSysInternalApis.mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, pstInputTask->u16ChnId, ePassId, 0, (0xbULL << 60) | (eTaskStatus & 0xffff));
    }
    MI_ISP_DEBUG_EnqueTask(pstDevRes, pstPassCommonRes, &eTaskStatus);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return eTaskStatus;
}

MI_S32 MI_ISP_PASS_OnBarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_IMPL_PassId_e ePassId;
    void *pInputTaskDrvPrivData;
    MI_S32 s32Ret = 0;

    if (pstDevRes == NULL)
    {
        DBG_ERR(2702, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstInputTask == NULL)
    {
        DBG_ERR(2703, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    ePassId = pstInputTask->u8PassId;
    pInputTaskDrvPrivData = pstInputTask->pInputTaskDrvPrivData;
    if (ePassId >= E_MI_ISP_PASS_MAXNUM)
    {
        MI_SYS_PROC_BugOn(2707);
    }
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    if (pstDevDbgAttr->u32Dbglev & 2)
    {
        ISP_DBG_PRINT(2711, "Chn %d Pass %d flow \n", pstInputTask->u16ChnId, ePassId);
    }
    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != 0)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stBarierFuncDbg);
    if (!MI_ISP_CHECK_IsMultiPlane(pstChnRes->u32MultidevTotalPlanenum))
    {
        pstSubChnRes = &pstChnRes->stSubChnRes[0];
        pstSubChnRes->ispCfg.waitNode = pstPassCommonRes->eWaitNode;
        if (pInputTaskDrvPrivData != NULL)
        {
            if (ePassId == pstChnRes->eLastPass)
            {
                s32Ret = DRV_ISP_ProcessWaitDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstMHALCMDQ);
            }
            else
            {
                s32Ret = DRV_ISP_ProcessWaitDoneEx(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstMHALCMDQ, ePassId);
            }
        }
        else if (ePassId == E_MI_ISP_PRE_PASSID)
        {
            s32Ret = DRV_ISP_ProcessSegFeWaitDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstMHALCMDQ);
        }
        else if (ePassId == E_MI_ISP_AI_PASSID)
        {
            s32Ret = DRV_ISP_ProcessSegIpuWaitDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstMHALCMDQ);
        }
        else if (ePassId == E_MI_ISP_POST_PASSID)
        {
            s32Ret = DRV_ISP_ProcessSegBeWaitDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg, pstMHALCMDQ);
        }
        if (s32Ret != 0)
        {
            DBG_ERR(2764, "Dev %d, Chn %d, pass %d,WaitDone Fail cmdq %px\n", pstChnRes->devId, pstChnRes->chnId, ePassId, pstDevRes->pstCmdQInf);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto exit;
        }
        if (ePassId == pstChnRes->eLastPass)
        {
            DRV_ISP_SwitchChannelEnd(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId);
            MI_ISP_PASS_LdcBarrier(pstDevRes, pstDevRes->pstCmdQInf);
        }
    }
    if (pstPassCommonRes->u32NeedDropFrameCnt != 0)
    {
        pstPassCommonRes->u32NeedDropFrameCnt--;
    }
exit:
    MI_ISP_DEBUG_BarrierInputTask(pstDevRes, pstPassCommonRes);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return s32Ret;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    mi_sys_TaskStatus_e eStatus;
    u8 passId;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;

    eStatus = E_MI_SYS_TASK_RUNING;
    if (pstDevRes == NULL)
    {
        DBG_ERR(2805, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstInputTask == NULL)
    {
        DBG_ERR(2806, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    passId = pstInputTask->u8PassId;
    if (g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(2812, "Chn %d Pass %d flow \n", pstInputTask->u16ChnId, passId);
    }
    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != 0)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId], passId);
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stCheckInFuncDbg);
    if (_MI_ISP_PASS_IsFrameDone(pstMHALCMDQ, pstInputTask->u16TaskFence, pstInputTask->pInputTaskDrvPrivData, pstDevRes, pstPassCommonRes) == 1)
    {
        eStatus = E_MI_SYS_TASK_DONE;
    }
    MI_ISP_DEBUG_CheckInputTask(pstPassCommonRes, &eStatus);
    CamOsRwsemUpRead(g_stIspModRes.stDevRes[pstDevRes->devId].pstIspChnnRwMutex[pstInputTask->u16ChnId]);
    return eStatus;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnDequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    mi_sys_TaskStatus_e eStatus;
    MI_ISP_IMPL_PassId_e ePassId;
    CamOsTimespec_t stTime1;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    void *pInputTaskDrvPrivData;
    MI_U64 u64IspEndTime;

    if (pstDevRes == NULL)
    {
        DBG_ERR(2851, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstInputTask == NULL)
    {
        DBG_ERR(2852, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    pInputTaskDrvPrivData = pstInputTask->pInputTaskDrvPrivData;
    ePassId = pstInputTask->u8PassId;
    if (g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(2861, "Chn %d Pass %d flow \n", pstInputTask->u16ChnId, ePassId);
    }
    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != 0)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    MI_ISP_DEBUG_DequeInputTask(pstPassCommonRes, pstInputTask);
    if (MI_ISP_PASS_AwbRetry(pstChnRes, pstInputTask) == 0)
    {
        CamOsAtomicDecReturn(pstDevRes->stDevPassTaskAtom + ePassId);
        if (pstChnRes->eLastPass == ePassId && pInputTaskDrvPrivData == NULL)
        {
            g_miSysInternalApis.mi_sys_NotifyWakeupForceCheck(pstDevRes->hMiDev, (s8)pstChnRes->eFirstPass, -1);
        }
        eStatus = E_MI_SYS_TASK_DONE;
    }
    else
    {
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
    }
    CamOsGetMonotonicTime(&stTime1);
    if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 0x80)
    {
        u64IspEndTime = stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
        ISP_DBG_PRINT(2888, "isp devid %d, chnid %d, dequeue time %llu, phyaddr %llu\n", pstDevRes->devId, pstInputTask->u16ChnId, u64IspEndTime, pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[1]);
    }
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return eStatus;
}

static MI_BOOL _MI_ISP_PASS_NeedDropTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
    MI_BOOL bNeedDrop = FALSE;
    MI_U8 u8PortId;
    MI_U8 u8NodeId;
    MI_U16 u16TaskFence;

    if (pstMHALCMDQ)
    {
        u16TaskFence = pstOutputTask->u16TaskFence;
        for (u8NodeId = 0; u8NodeId < 8; u8NodeId++)
        {
            if (pstDevRes->stIspDropFence[u8NodeId].bStatus == TRUE)
            {
                if (u16TaskFence == pstDevRes->stIspDropFence[u8NodeId].u16DropFence || u16TaskFence == pstDevRes->stIspDropFence[u8NodeId].u16DropFence + 1)
                {
                    pstDevRes->stIspDropFence[u8NodeId].bStatus = FALSE;
                    bNeedDrop = TRUE;
                }
                else if (u16TaskFence > pstDevRes->stIspDropFence[u8NodeId].u16DropFence)
                {
                    DBG_WRN(1474, "ISP DROP Fence %d missed, maybe picture is bad \n", pstDevRes->stIspDropFence[u8NodeId].u16DropFence);
                    pstDevRes->stIspDropFence[u8NodeId].bStatus = FALSE;
                    pstDevRes->stIspDropFence[u8NodeId].u16DropFence = 0;
                }
            }
        }
    }
    else if (pstDevRes->stIspIsrAttr.eIspIrqStatus & E_ISP_IRQ_STATUS_FRAMEDROP)
    {
        bNeedDrop = TRUE;
    }
    for (u8PortId = 0; u8PortId < 4; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] && pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop)
        {
            pstOutputTask->bRewindOutputPortBuf[u8PortId] = TRUE;
        }
    }
    if (pstChnRes->bStart == FALSE)
    {
        bNeedDrop = TRUE;
    }
    return bNeedDrop;
}

static MI_S32 _MI_ISP_PASS_SetSwitchSensor(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_PassInputRes_t *pstInputPortRes = &pstPassCommonRes->stInputPortRes[0];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_U8 u8ZoomSensorId;
    MI_U32 eSensorBindId;
    MI_U32 u32BindVifDev;

    if (pstZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR && pstOutputTask->u16TaskFence >= pstZoomInfo->u16ZoomChangeSnrTaskFence)
    {
        if (pstInputPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_VIF)
        {
            u32BindVifDev = pstInputPortRes->stBindModeInfo.u8DevId;
            u8ZoomSensorId = pstZoomInfo->pVirZoomTable[pstZoomInfo->u32NextZoomIndex].u8ZoomSensorId;
            eSensorBindId = pstChnRes->stSubChnRes[0].eSensorBindId;
            MI_ISP_IMPL_VifInputMask(u32BindVifDev, TRUE);
            if (pstPassDebugInfo->u32Dbglev & 0x40)
            {
                ISP_DBG_PRINT(1150, "sensor bind %d u8SensorId %d, sensormask %d\n", eSensorBindId, u8ZoomSensorId, pstChnRes->stIspChnAttr.u32SensorBindId);
            }
            MI_ISP_IMPL_SwitchSensor(eSensorBindId, u8ZoomSensorId);
            MI_ISP_IMPL_VifInputMask(u32BindVifDev, FALSE);
        }
        else
        {
            DBG_ERR(1143, "zoom switch sensor, input bind moduleid %d, not vif, cannot do switch sensor id \n", pstInputPortRes->stBindModeInfo.eModId);
        }
        pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_START;
        pstChnRes->bStart = TRUE;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_NeedDropOutputBuff(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassId_e ePassId)
{
    MI_ISP_PORT u8PortId;
    MI_U32 u32PlaneId;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    MI_ISP_IMPL_BuffInfo_t *stBuffInfo;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes;
    MI_U32 u32AllocBuffWidth;
    MI_U32 u32AllocBuffHeight;

    stBuffInfo = ISP_SYS_MemAlloc(sizeof(MI_ISP_IMPL_BuffInfo_t));
    if (stBuffInfo == NULL)
    {
        DBG_WRN(1356, "alloc buffer failed!\n");
        return MI_ERR_ISP_NOMEM;
    }
    for (u8PortId = 0; u8PortId < 2; u8PortId++)
    {
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[u8PortId];
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] == NULL)
        {
            continue;
        }
        CamOsMemset(stBuffInfo, 0, sizeof(MI_ISP_IMPL_BuffInfo_t));
        MI_ISP_TRANS_FrameInfo(pstChnRes, pstOutputTask->pastOutputPortBufInfo[u8PortId], stBuffInfo);
        for (u32PlaneId = 0; u32PlaneId < pstChnRes->u32MultidevTotalPlanenum; u32PlaneId++)
        {
            if (stBuffInfo->ePhylayoutType != NORMAL_FRAME_DATA || !g_stIspModRes.pstModuleDbgAttr->bDefaultDropFifoBuffer)
            {
                continue;
            }
            u32AllocBuffWidth = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width;
            u32AllocBuffHeight = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height;
            if (pstOutputPortRes->eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
            {
                u32AllocBuffWidth = pstChnRes->u32MultidevTotalPlanenum * u32AllocBuffWidth;
            }
            else if (pstOutputPortRes->eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
            {
                u32AllocBuffHeight = pstChnRes->u32MultidevTotalPlanenum * u32AllocBuffHeight;
            }
            if (pstOutputPortRes->bEnable == FALSE)
            {
                pstOutputTask->bRewindOutputPortBuf[u8PortId] = TRUE;
                DBG_WRN(1402, "Dev %d, chn %d output port %d,enabel %d,drop fifo frame\n", pstDevRes->devId, pstChnRes->chnId, u8PortId, pstOutputPortRes->bEnable);
            }
            else if (u32AllocBuffWidth && u32AllocBuffHeight
                     && (stBuffInfo->stBufferRect.u16Width != u32AllocBuffWidth || stBuffInfo->stBufferRect.u16Height != u32AllocBuffHeight
                         || stBuffInfo->stPlaneBuffInfo[u32PlaneId].ePixelFormat != pstOutputPortRes->stOutputBuffInfo.stPlaneBuffInfo[u32PlaneId].ePixelFormat))
            {
                pstOutputTask->bRewindOutputPortBuf[u8PortId] = TRUE;
                DBG_WRN(1416, "Dev %d, chn %d pass %d output port %d, cur user config(%d,%d,%d),bufferinfo(%d,%d,%d),drop fifo frame\n", pstDevRes->devId, pstChnRes->chnId, ePassId, u8PortId,
                        pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width, pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height, pstOutputPortRes->stOutputBuffInfo.stPlaneBuffInfo[u32PlaneId].ePixelFormat,
                        stBuffInfo->stBufferRect.u16Width, stBuffInfo->stBufferRect.u16Height, stBuffInfo->stPlaneBuffInfo[u32PlaneId].ePixelFormat);
                DBG_WRN(1427, "u32AllocBuffWidth %u, u32AllocBuffHeight %u, TotalPlanenum %u\n", u32AllocBuffWidth, u32AllocBuffHeight, pstChnRes->u32MultidevTotalPlanenum);
            }
        }
    }
    if (stBuffInfo != NULL)
    {
        ISP_SYS_MemRelease(&stBuffInfo);
    }
    return MI_SUCCESS;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_IMPL_PassId_e ePassId;

    if (pstDevRes == NULL)
    {
        DBG_ERR(2911, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstOutputTask == NULL)
    {
        DBG_ERR(2912, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    ePassId = pstOutputTask->u8PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    if (pstDevDbgAttr->u32Dbglev & 2)
    {
        ISP_DBG_PRINT(2918, "Chn %d Pass %d flow \n", pstOutputTask->u16ChnId, ePassId);
    }
    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstOutputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stCheckOutFuncDbg);
    if (_MI_ISP_PASS_IsFrameDone(pstMHALCMDQ, pstOutputTask->u16TaskFence, pstOutputTask->pOutputTaskDrvPrivData, pstDevRes, pstPassCommonRes) == TRUE)
    {
        eStatus = E_MI_SYS_TASK_DONE;
    }
    if (eStatus == E_MI_SYS_TASK_DONE && pstChnRes->eLastPass == ePassId)
    {
        if (_MI_ISP_PASS_NeedDropTask(pstMHALCMDQ, pstOutputTask, pstDevRes) == TRUE)
        {
            DBG_KMSG(2941, "isp irq status %d, chnId:%d, FrameCnt(Cur/End)(%llu, %u) drop framefence %d, bstart %d\n", pstDevRes->stIspIsrAttr.eIspIrqStatus, pstOutputTask->u16ChnId,
                     pstPassDebugInfo->u64FinishTaskCnt, pstPassCommonRes->u32NeedDropFrameCnt, pstOutputTask->u16TaskFence, pstChnRes->bStart);
            eStatus = E_MI_SYS_TASK_DROP;
        }
    }
    if (eStatus == E_MI_SYS_TASK_DONE && pstChnRes->eLastPass == ePassId)
    {
        _MI_ISP_PASS_SetSwitchSensor(pstChnRes, pstOutputTask, pstPassCommonRes);
    }
    if (eStatus == E_MI_SYS_TASK_DONE && pstChnRes->eLastPass == ePassId)
    {
        _MI_ISP_PASS_NeedDropOutputBuff(pstOutputTask, pstDevRes, ePassId);
    }
    if (pstChnRes->eLastPass == ePassId)
    {
        MI_ISP_DEBUG_CheckOutputTask(pstPassCommonRes, &eStatus, pstOutputTask);
    }
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstOutputTask->u16ChnId);
    return eStatus;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnDequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U32 u32PlaneIndex;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    mi_sys_TaskStatus_e eTaskStatus;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    u32 u32SkipPass;
    MI_ISP_IMPL_PassId_e ePassId;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;

    if (pstDevRes == NULL)
    {
        DBG_ERR(2989, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstOutputTask == NULL)
    {
        DBG_ERR(2990, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    u32SkipPass = (u32)pstOutputTask->pOutputTaskDrvPrivData;
    ePassId = pstOutputTask->u8PassId;
    if (g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(2997, "Chn %d Pass %d flow \n", pstOutputTask->u16ChnId, ePassId);
    }
    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstOutputTask->u16ChnId) != 0)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    if (((1 << ePassId) & u32SkipPass) == 0)
    {
        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            pstSubChnRes = NULL;
            if (MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes) == 0)
            {
                if (u32SkipPass == 0)
                {
                    if (ePassId == E_MI_ISP_AI_PASSID)
                    {
                        DRV_ISP_SwitchSegIpuDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId);
                    }
                    else if (ePassId == E_MI_ISP_POST_PASSID)
                    {
                        DRV_ISP_SwitchSegBeDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId);
                    }
                    else if (ePassId == E_MI_ISP_PRE_PASSID)
                    {
                        DRV_ISP_SwitchSegFeDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId);
                    }
                }
                else
                {
                    DRV_ISP_SwitchChannelDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId);
                }
                if (pstChnRes->eLastPass == ePassId)
                {
                    DRV_ISP_SwitchChannelFinal(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &pstSubChnRes->ispCfg);
                }
            }
        }
        MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg);
        MI_ISP_PASS_LdcNotifyDone(pstChnRes, pstOutputTask);
        if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) == 0)
        {
            eTaskStatus = E_MI_SYS_TASK_DROP;
            DBG_ERR(3056, "atom==0, no enque, drop task\n");
        }
        else
        {
            eTaskStatus = E_MI_SYS_TASK_DONE;
            CamOsAtomicDecReturn(&pstPassCommonRes->stAtomTask);
        }
    }
    else
    {
        if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) != 0)
        {
            CamOsAtomicDecReturn(&pstPassCommonRes->stAtomTask);
        }
        eTaskStatus = E_MI_SYS_TASK_DONE;
    }
    if (ePassId == MI_ISP_PASS_GetFirstValidPass(u32SkipPass))
    {
        CamOsAtomicDecReturn(&pstDevRes->stDevTaskAtom);
    }
    MI_ISP_DEBUG_DequeOutputTask(pstDevRes, pstPassCommonRes, pstOutputTask);
    CamOsRwsemUpRead(g_stIspModRes.stDevRes[pstDevRes->devId].pstIspChnnRwMutex[pstOutputTask->u16ChnId]);
    return eTaskStatus;
}

void MI_ISP_PASS_SetEnqueueMsg(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_IMPL_PassId_e ePassId, MI_BOOL bEnqueue)
{
    g_miSysInternalApis.mi_sys_SetInputPortSidebandMsg(g_stIspModRes.stDevRes[devId].hMiDev, (MI_U16)chnId, (MI_U8)ePassId, 0, ((u64)0x40000000 << 32) | (u32)(bEnqueue != 0));
}

MI_ISP_IMPL_PassCommonRes_t * MI_ISP_PASS_GetPassCommonRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId)
{
    if (ePassId == E_MI_ISP_AI_PASSID)
    {
        return &pstChnRes->stIspAiPassRes.stPassCommonRes;
    }
    if (ePassId == E_MI_ISP_POST_PASSID)
    {
        return &pstChnRes->stIspPostPassRes.stPassCommonRes;
    }
    if (ePassId == E_MI_ISP_PRE_PASSID)
    {
        return &pstChnRes->stIspPrePassRes.stPassCommonRes;
    }
    return NULL;
}

MI_BOOL MI_ISP_PASS_IsSkipByFrame(MI_U32 u32SkipPass, MI_ISP_IMPL_PassId_e ePassId)
{
    return ((1 << ePassId) & u32SkipPass) != 0;
}

MI_BOOL MI_ISP_PASS_IsSkip(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId)
{
    return ((1 << ePassId) & pstChnRes->u32SkipPass) != 0;
}

MI_U32 MI_ISP_PASS_SetSkipPass(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    ISP_AiConfig_t *pAiConfig;
    MI_U32 chnId;
    bool aiBnrRing;
    MI_U32 u32PlaneIndex;
    int lastMode;
    int curMode;
    u32 flag;
    MI_ISP_IMPL_ChnRes_t *pstChn;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;

    flag = 0;
    pstSubChnRes = NULL;
    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        if (MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes) == 0)
        {
            lastMode = pstChnRes->switchMode;
            curMode = DRV_ISP_GetRunMode(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId);
            pAiConfig = &pstSubChnRes->ispCfg.aiCfg;
            if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_SET_SKIP))
            {
                ISP_INF(3149, "[ in%d]lastMode: %d, curMode: %d, skip: 0x%x, aibnr=%d, ring=%d, aiwdr=%d\n", pstSubChnRes->u32MhalChnId, lastMode, curMode, pstChnRes->u32SkipPass, pAiConfig->aiBnrType, pAiConfig->aiBnrRing, pAiConfig->aiWdrType);
            }
            if (curMode == E_ISP_AI_BNR_RUN_MODE_BYPASS)
            {
                if (DRV_ISP_CanSwitchToLegacy(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId))
                {
                    flag |= 3;
                    curMode = E_ISP_AI_BNR_RUN_MODE_LEGACY;
                }
                else
                {
                    flag |= 1;
                }
                if ((pstSubChnRes->ispCfg.rotCfg.type & ~E_ISP_ROT_TYPE_MIRROR) != E_ISP_ROT_TYPE_OFF)
                {
                    curMode = E_ISP_AI_BNR_RUN_MODE_LEGACY;
                }
            }
            for (chnId = 0; chnId < 4; chnId++)
            {
                pstChn = g_stIspModRes.stDevRes[pstChnRes->devId].pstChnRes[chnId];
                if (pstChn != NULL && pstChn->bCreate != 0 && pstChn->bStart != 0 && pstChnRes->chnId != chnId && pstChn->switchMode != curMode && pstChn->switchMode == E_ISP_AI_BNR_RUN_MODE_RING)
                {
                    flag |= 4;
                    curMode = E_ISP_AI_BNR_RUN_MODE_BYPASS;
                }
            }
            if (pAiConfig->aiWdrType != 0)
            {
                flag |= 8;
                curMode = E_ISP_AI_BNR_RUN_MODE_LEGACY;
            }
            if (pAiConfig->aiBnrType != E_ISP_AI_BNR_SOURCE_TYPE_NONE && pAiConfig->aiBnrRing)
            {
                flag |= 16;
                curMode = E_ISP_AI_BNR_RUN_MODE_RING;
            }
            pstChnRes->switchMode = curMode;
            aiBnrRing = curMode == E_ISP_AI_BNR_RUN_MODE_BYPASS || curMode == E_ISP_AI_BNR_RUN_MODE_RING;
            pstChnRes->u32SkipPass = aiBnrRing ? 0 : 3;
            pAiConfig->aiBnrRing = aiBnrRing;
            if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_SET_SKIP))
            {
                ISP_INF(3214, "[out%d]lastMode: %d, curMode: %d, skip: 0x%x, aibnr=%d, ring=%d, aiwdr=%d, flag=0x%x\n", pstSubChnRes->u32MhalChnId, lastMode, curMode, pstChnRes->u32SkipPass, pAiConfig->aiBnrType, pAiConfig->aiBnrRing, pAiConfig->aiWdrType, flag);
            }
        }
    }
    return pstChnRes->u32SkipPass;
}

MI_BOOL MI_ISP_PASS_IsRunThreePass(MI_U32 u32SkipPass)
{
    return u32SkipPass == 0;
}

MI_BOOL MI_ISP_PASS_GetFirstValidPass(MI_U32 u32SkipPass)
{
    MI_ISP_IMPL_PassId_e pass;

    for (pass = E_MI_ISP_PRE_PASSID; pass < E_MI_ISP_PASS_MAXNUM; pass++)
    {
        if (!MI_ISP_PASS_IsSkipByFrame(u32SkipPass, pass))
        {
            return pass;
        }
    }
    return E_MI_ISP_PRE_PASSID;
}

MI_S32 MI_ISP_PASS_GetPassOutPortRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_IMPL_PassOutputRes_t **pstPassOutputPortRes)
{
    MI_ISP_IMPL_PassId_e ePassId = pstChnRes->stOutPortRes[portId].ePassId;
    MI_U8 u8PassPortId = pstChnRes->stOutPortRes[portId].u8PassPortId;

    if (portId >= 4 || ePassId >= E_MI_ISP_PASS_MAXNUM)
    {
        *pstPassOutputPortRes = NULL;
        return MI_ERR_ISP_INVALID_PORTID;
    }
    *pstPassOutputPortRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId)->stOutputPortRes + u8PassPortId;
    if (*pstPassOutputPortRes == NULL)
    {
        DBG_ERR(3263, "dev %u, chn %u, port %u, pass %d, passport %d getispport fail\n", pstChnRes->devId, pstChnRes->chnId, portId, ePassId, u8PassPortId);
        return MI_ERR_ISP_INVALID_PORTID;
    }
    return 0;
}

static MI_BOOL _MI_ISP_PASS_IsInternalBind(mi_sys_BindChnPort_t *pstChnCurPort, mi_sys_BindChnPort_t *pstChnPeerPort)
{
    return pstChnCurPort->eModId == pstChnPeerPort->eModId && pstChnCurPort->u8DevId == pstChnPeerPort->u8DevId && pstChnCurPort->u16ChnId == pstChnPeerPort->u16ChnId;
}

MI_S32 MI_ISP_PASS_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    if (pstPortBindCaps == NULL)
    {
        MI_SYS_PROC_BugOn(3279);
    }
    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (_MI_ISP_PASS_IsInternalBind(pstChnCurInputPort, pstChnPeerOutputPort))
    {
        pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VIF && pstChnPeerOutputPort->u8PortId == 0)
    {
        pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME;
    }
    return 0;
}

MI_S32 MI_ISP_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    if (pstPortBindCaps == NULL)
    {
        DBG_ERR(3313, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstDevRes == NULL)
    {
        DBG_ERR(3314, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (_MI_ISP_PASS_IsInternalBind(pstChnCurOutputPort, pstChnPeerInputPort))
    {
        pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
        return 0;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstChnCurOutputPort->u16ChnId];
    if (pstChnCurOutputPort->u8PassId == pstChnRes->stOutPortRes[0].ePassId && pstChnCurOutputPort->u8PortId == 0 && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_SCL)
    {
        pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
        return 0;
    }
    if (pstChnCurOutputPort->u8PassId == pstChnRes->stOutPortRes[3].ePassId && pstChnCurOutputPort->u8PortId == 3 && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_LDC)
    {
        pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
        return 0;
    }
    if (pstChnCurOutputPort->u8PassId == pstChnRes->stOutPortRes[1].ePassId && pstChnCurOutputPort->u8PortId == 1 && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_LDC)
    {
        pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
    }
    pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME;
    pstPortBindCaps->u16ExtSupportedParallelBindMode |= E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME;
    return 0;
}

MI_S32 MI_ISP_PASS_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *u8PassId, MI_U8 *u8PortId, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes;

    if (u8PassId == NULL)
    {
        DBG_ERR(3363, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (u8PortId == NULL)
    {
        DBG_ERR(3364, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstChnPort == NULL)
    {
        DBG_ERR(3365, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (MI_ISP_PASS_Lock(pstChnPort->u32DevId, pstChnPort->u32ChnId) != 0)
    {
        return MI_ERR_ISP_BUSY;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstChnPort->u32DevId].pstChnRes[pstChnPort->u32ChnId];
    *u8PassId = pstChnRes->stInPortRes[pstChnPort->u32PortId].ePassId;
    *u8PortId = pstChnRes->stInPortRes[pstChnPort->u32PortId].u8PassPortId;
    CamOsRwsemUpRead(g_stIspModRes.stDevRes[pstChnPort->u32DevId].pstIspChnnRwMutex[pstChnPort->u32ChnId]);
    return 0;
}

MI_S32 MI_ISP_PASS_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *u8PassId, MI_U8 *u8PortId, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes;

    if (u8PassId == NULL)
    {
        DBG_ERR(3385, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (u8PortId == NULL)
    {
        DBG_ERR(3386, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstChnPort == NULL)
    {
        DBG_ERR(3387, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (MI_ISP_PASS_Lock(pstChnPort->u32DevId, pstChnPort->u32ChnId) != 0)
    {
        return MI_ERR_ISP_BUSY;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstChnPort->u32DevId].pstChnRes[pstChnPort->u32ChnId];
    *u8PassId = pstChnRes->stOutPortRes[pstChnPort->u32PortId].ePassId;
    *u8PortId = pstChnRes->stOutPortRes[pstChnPort->u32PortId].u8PassPortId;
    CamOsRwsemUpRead(g_stIspModRes.stDevRes[pstChnPort->u32DevId].pstIspChnnRwMutex[pstChnPort->u32ChnId]);
    return 0;
}

MI_S32 MI_ISP_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    u8 passId;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo;

    DBG_KMSG(3405, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d), bindtype %d\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PassId, pstChnCurInputPort->u8PortId, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId, pstChnPeerOutputPort->u8PassId, pstChnPeerOutputPort->u8PortId, pstBindSetting->u16BindMode);
    if (!MI_ISP_PASS_PORT_VALID(pstChnCurInputPort, 1))
    {
        DBG_ERR(3458, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PassId, pstChnCurInputPort->u8PortId);
        return 0;
    }
    passId = pstChnCurInputPort->u8PassId;
    pstChnnInfo = g_stIspModRes.stDevRes[pstChnCurInputPort->u8DevId].pstChnRes[pstChnCurInputPort->u16ChnId];
    MI_ISP_IMPL_LockChn(pstChnnInfo);
    if (pstChnnInfo->eFirstPass == pstChnCurInputPort->u8PassId)
    {
        if (pstBindSetting->u16BindMode == 4)
        {
            if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF)
            {
                DBG_ERR(3433, "isp dev%d,chn %d, pass %d, only Support realtime bind from vif \n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PassId);
                MI_ISP_IMPL_UnLockChn(pstChnnInfo);
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }
        }
        else if (pstBindSetting->u16BindMode == 1 && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VIF)
        {
            DRV_ISP_NotifyVifStates(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, true);
        }
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnnInfo, passId);
        CamOsMemcpy(&pstPassCommonRes->stInputPortRes[0].stBindModeInfo, pstChnPeerOutputPort, sizeof(mi_sys_BindChnPort_t));
        CamOsMemcpy(&pstPassCommonRes->stInputPortRes[0].stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
    }
    else
    {
        DBG_KMSG(3425, "skip pass:%d\n", pstChnCurInputPort->u8PassId);
    }
    MI_ISP_IMPL_UnLockChn(pstChnnInfo);
    return 0;
}

MI_S32 MI_ISP_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    u8 passId;
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo;

    DBG_KMSG(3470, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d), bindtype %d\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PassId, pstChnCurInputPort->u8PortId, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId, pstChnPeerOutputPort->u8PassId, pstChnPeerOutputPort->u8PortId, 0);
    if (!MI_ISP_PASS_PORT_VALID(pstChnCurInputPort, 1))
    {
        DBG_ERR(3510, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PassId, pstChnCurInputPort->u8PortId);
        return 0;
    }
    passId = pstChnCurInputPort->u8PassId;
    pstChnnInfo = g_stIspModRes.stDevRes[pstChnCurInputPort->u8DevId].pstChnRes[pstChnCurInputPort->u16ChnId];
    MI_ISP_IMPL_LockChn(pstChnnInfo);
    if (pstChnnInfo->eFirstPass == pstChnCurInputPort->u8PassId)
    {
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnnInfo, passId);
        if (pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == 1 && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VIF)
        {
            DRV_ISP_NotifyVifStates(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, false);
        }
        CamOsMemset(&pstPassCommonRes->stInputPortRes[0].stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
        CamOsMemset(&pstPassCommonRes->stInputPortRes[0].stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
        pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode = 1;
        pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
    }
    MI_ISP_IMPL_UnLockChn(pstChnnInfo);
    return 0;
}

MI_S32 MI_ISP_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;

    if (pstChnCurOutputPort == NULL)
    {
        DBG_ERR(3524, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstChnPeerInputPort == NULL)
    {
        DBG_ERR(3525, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    if (pstDevRes == NULL)
    {
        DBG_ERR(3526, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    DBG_KMSG(3528, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d), bindtype %d\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u8DevId, pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PassId, pstChnPeerInputPort->u8PortId, pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId, pstBindSetting->u16BindMode);
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstChnCurOutputPort->u16ChnId];
    if (pstChnCurOutputPort->u8PassId != pstChnRes->eLastPass)
    {
        DBG_KMSG(3541, "skip pass:%d\n", pstChnCurOutputPort->u8PassId);
        return 0;
    }
    if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (pstChnCurOutputPort->u8PortId == 0)
        {
            if (pstChnCurOutputPort->u8PassId != pstChnRes->stOutPortRes[0].ePassId || pstChnPeerInputPort->eModId != E_MI_MODULE_ID_SCL)
            {
                DBG_ERR(3552, "current pass:%d outport pass:%d, only output port%d support realtime bind MI_SCL \n", pstChnCurOutputPort->u8PassId, pstChnRes->stOutPortRes[0].ePassId, pstChnCurOutputPort->u8PortId);
            }
        }
        else if (pstChnCurOutputPort->u8PortId == 3)
        {
            if (pstChnCurOutputPort->u8PassId != pstChnRes->stOutPortRes[3].ePassId || pstChnPeerInputPort->eModId != E_MI_MODULE_ID_LDC)
            {
                DBG_ERR(3562, "only output port%d support realtime bind MI_LDC \n", pstChnCurOutputPort->u8PortId);
            }
        }
        else
        {
            DBG_ERR(3567, "output port%d not support realtime\n", pstChnCurOutputPort->u8PortId);
        }
    }
    else if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        if (pstChnCurOutputPort->u8PortId != 1 || pstChnCurOutputPort->u8PassId != pstChnRes->stOutPortRes[1].ePassId || pstChnPeerInputPort->eModId != E_MI_MODULE_ID_LDC)
        {
            DBG_ERR(3576, "only output port1 support HW_AUTOSYNC bind MI_LDC \n");
        }
    }
    else if (pstBindSetting->u16BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        DBG_ERR(3581, "bindmode %d, no support \n", pstBindSetting->u16BindMode);
    }
    if (MI_ISP_PASS_PORT_VALID(pstChnCurOutputPort, 2))
    {
        pstChnRes = g_stIspModRes.stDevRes[pstChnCurOutputPort->u8DevId].pstChnRes[pstChnCurOutputPort->u16ChnId];
        MI_ISP_IMPL_LockChn(pstChnRes);
        MI_ISP_PASS_GetPassOutPortRes(pstChnRes, pstChnCurOutputPort->u8PortId, &pstOutputPortRes);
        CamOsMemcpy(&pstOutputPortRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
        CamOsMemcpy(&pstOutputPortRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
        pstOutputPortRes->u32BindCnt++;
        MI_ISP_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(3600, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId);
    }
    return 0;
}

MI_S32 MI_ISP_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes;
    u32 chnId;
    MI_ISP_IMPL_ChnRes_t *pstChnnInfo;

    DBG_KMSG(3613, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d)\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u8DevId, pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PassId, pstChnPeerInputPort->u8PortId, pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId);
    chnId = pstChnCurOutputPort->u16ChnId;
    if (g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId]->eLastPass != pstChnCurOutputPort->u8PassId)
    {
        return 0;
    }
    pstOutputPortRes = NULL;
    if (!MI_ISP_PASS_PORT_VALID(pstChnCurOutputPort, 2))
    {
        DBG_ERR(3648, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId);
        return 0;
    }
    pstChnnInfo = g_stIspModRes.stDevRes[pstChnCurOutputPort->u8DevId].pstChnRes[chnId];
    MI_ISP_IMPL_LockChn(pstChnnInfo);
    MI_ISP_PASS_GetPassOutPortRes(pstChnnInfo, pstChnCurOutputPort->u8PortId, &pstOutputPortRes);
    pstOutputPortRes->u32BindCnt--;
    if (pstOutputPortRes->u32BindCnt == 0)
    {
        CamOsMemset(&pstOutputPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
        CamOsMemset(&pstOutputPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
        pstOutputPortRes->stBindSetting.u16BindMode = 1;
        pstOutputPortRes->stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
    }
    MI_ISP_IMPL_UnLockChn(pstChnnInfo);
    return 0;
}

MI_U32 MI_ISP_PASS_OnGetInputPortNum(void)
{
    return 1;
}

MI_U32 MI_ISP_PASS_GetOutputPortNum(void)
{
    return 2;
}

MI_U8 MI_ISP_PASS_OnGetCurPassInnerBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChnId, MI_U8 u8CurPassId, MI_U8 u8PrevOutputPassId, void *pUsrData)
{
    if (u8CurPassId == 1)
    {
        if (u8PrevOutputPassId == 0)
        {
            DBG_KMSG(3684, "chn %d, u32CurPassId %d, u32PrevOutputPassId %d INportid %d \n", u16ChnId, u8CurPassId, u8PrevOutputPassId, 0);
            return (MI_U8)0;
        }
        DBG_KMSG(3684, "chn %d, u32CurPassId %d, u32PrevOutputPassId %d INportid %d \n", u16ChnId, u8CurPassId, u8PrevOutputPassId, 255);
        return (MI_U8)255;
    }
    if (u8CurPassId != 2)
    {
        DBG_KMSG(3684, "chn %d, u32CurPassId %d, u32PrevOutputPassId %d INportid %d \n", u16ChnId, u8CurPassId, u8PrevOutputPassId, 255);
        return (MI_U8)255;
    }
    if (u8PrevOutputPassId == 1)
    {
        DBG_KMSG(3684, "chn %d, u32CurPassId %d, u32PrevOutputPassId %d INportid %d \n", u16ChnId, u8CurPassId, u8PrevOutputPassId, 0);
        return (MI_U8)0;
    }
    DBG_KMSG(3684, "chn %d, u32CurPassId %d, u32PrevOutputPassId %d INportid %d \n", u16ChnId, u8CurPassId, u8PrevOutputPassId, 255);
    return (MI_U8)255;
}

MI_U8 MI_ISP_PASS_OnGetCurPassInnerBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChnId, MI_U8 u8CurPassId, MI_U8 u8NextInputPassId, void *pUsrData)
{
    if (u8CurPassId == 0)
    {
        if (u8NextInputPassId == 1)
        {
            DBG_KMSG(3709, "chn %d, u8CurPassId %d, u8NextInputPassId %d outportid %d \n", u16ChnId, u8CurPassId, u8NextInputPassId, 0);
            return (MI_U8)0;
        }
        DBG_KMSG(3709, "chn %d, u8CurPassId %d, u8NextInputPassId %d outportid %d \n", u16ChnId, u8CurPassId, u8NextInputPassId, 255);
        return (MI_U8)255;
    }
    if (u8CurPassId != 1)
    {
        DBG_KMSG(3709, "chn %d, u8CurPassId %d, u8NextInputPassId %d outportid %d \n", u16ChnId, u8CurPassId, u8NextInputPassId, 255);
        return (MI_U8)255;
    }
    if (u8NextInputPassId == 2)
    {
        DBG_KMSG(3709, "chn %d, u8CurPassId %d, u8NextInputPassId %d outportid %d \n", u16ChnId, u8CurPassId, u8NextInputPassId, 0);
        return (MI_U8)0;
    }
    DBG_KMSG(3709, "chn %d, u8CurPassId %d, u8NextInputPassId %d outportid %d \n", u16ChnId, u8CurPassId, u8NextInputPassId, 255);
    return (MI_U8)255;
}

MI_BOOL MI_ISP_PASS_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_BOOL bRejectCmdq;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_U32 u16ChnId;
    MI_U32 u32ValidChnCnt;
    MI_U32 u32BufSize[3] = {0};
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_DEV devId;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    devId = pstDevRes->devId;
    u32ValidChnCnt = 0;
    *pu32CmdqSize = 0;
    if (pModuleDbgAttr->stDevDbgAttr[devId].bPassUseCmdq[u8PassId] == 1)
    {
        for (u16ChnId = 0; u16ChnId < 4; u16ChnId++)
        {
            if (g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[u16ChnId] != NULL)
            {
                DRV_ISP_CmdqGetBufferSizePerFrame(u32BufSize, 3);
                u32ValidChnCnt++;
                *pu32CmdqSize += u32BufSize[u8PassId];
            }
        }
        bRejectCmdq = 0;
        *pu32CmdqSize = *pu32CmdqSize * 2 + 0x8970;
    }
    else
    {
        bRejectCmdq = 1;
    }
    if (pModuleDbgAttr->stDevDbgAttr[devId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(3780, "Dev %d, PassId %d, RejectCmdq %d, ChnNumber %d, CmdSize %d, \n", pstDevRes->devId, u8PassId, bRejectCmdq, u32ValidChnCnt, *pu32CmdqSize);
    }
    return bRejectCmdq;
}

MI_U32 MI_ISP_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData)
{
    MI_ISP_CHANNEL i;
    MI_ISP_IMPL_ChnRes_t *pChnRes;
    MI_ISP_IMPL_DevRes_t *pstDevInfo = pUsrData;
    MI_U32 u32SubChnId;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_DEV devId;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    devId = pstDevInfo->devId;
    MI_ISP_DEBUG_DumpCmdqTimeOutInfo(pstDevInfo);
    DBG_WRN(3799, "Dev %d reset \n", pstDevInfo->devId);
    for (i = 0; i < 4; i++)
    {
        pChnRes = g_stIspModRes.stDevRes[pstDevInfo->devId].pstChnRes[i];
        if (pChnRes != NULL && pChnRes->bCreate == 1)
        {
            if (MI_ISP_PASS_Lock(pstDevInfo->devId, i) != 0)
            {
                return 2;
            }
            pChnRes = g_stIspModRes.stDevRes[pstDevInfo->devId].pstChnRes[i];
            for (u32SubChnId = 0; u32SubChnId < pChnRes->u32TotalMultiChnNum; u32SubChnId++)
            {
                DRV_ISP_ResetChannel(pChnRes->stSubChnRes[u32SubChnId].u32MhalDevId, pChnRes->stSubChnRes[u32SubChnId].u32MhalChnId);
                pChnRes->stSubChnRes[u32SubChnId].ispCfg.needUpdate = true;
                pChnRes->stSubChnRes[u32SubChnId].bHwReset = 1;
            }
            CamOsRwsemUpRead(g_stIspModRes.stDevRes[pstDevInfo->devId].pstIspChnnRwMutex[i]);
        }
    }
    MI_ISP_PASS_LdcReset(pstDevInfo);
    pModuleDbgAttr->stDevDbgAttr[devId].u32DevResetCnt++;
    return 0;
}

MI_U32 MI_ISP_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_DEV devId;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    if (pstDevRes == NULL)
    {
        DBG_ERR(3863, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    devId = pstDevRes->devId;
    if (u8PassId > 2)
    {
        MI_SYS_PROC_BugOn(3867);
    }
    if (pModuleDbgAttr->stDevDbgAttr[devId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(3868, "dev%d Pass %d flow \n", u8PassId, pstDevRes->devId);
    }
    if (u8PassId == 0)
    {
        DRV_ISP_PmResumeNotify(pstDevRes->devId);
    }
    return 0;
}

MI_U32 MI_ISP_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_DEV devId;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    if (pstDevRes == NULL)
    {
        DBG_ERR(3893, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    devId = pstDevRes->devId;
    if (u8PassId > 2)
    {
        MI_SYS_PROC_BugOn(3897);
    }
    if (pModuleDbgAttr->stDevDbgAttr[devId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(3898, "dev%d Pass %d flow \n", u8PassId, pstDevRes->devId);
    }
    if (u8PassId != 0 || DRV_ISP_PmPreSuspend(pstDevRes->devId) == 0)
    {
        return 0;
    }
    DBG_ERR(3921, "isp dev%d SuspendNotify fail\n", pstDevRes->devId);
    DRV_ISP_PmExitSuspend(pstDevRes->devId);
    return 0xffffffff;
}

MI_S32 MI_ISP_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_DEV devId;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    if (pstDevRes == NULL)
    {
        DBG_ERR(3941, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    devId = pstDevRes->devId;
    if (u8PassId > 2)
    {
        MI_SYS_PROC_BugOn(3944);
    }
    if (pModuleDbgAttr->stDevDbgAttr[devId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(3945, "dev%d Pass %d flow \n", pstDevRes->devId, u8PassId);
    }
    if (pstDevRes->devId == 0 && g_stIspModRes.stDevRes[0].bCreate == 1)
    {
        if (u8PassId != 0 || DRV_ISP_PmSuspend(0) == 0)
        {
            return 0;
        }
        DBG_ERR(3958, "isp dev%d suspend fail\n", pstDevRes->devId);
    }
    else
    {
        DBG_ERR(3949, "devId %d no create \n", pstDevRes->devId);
    }
    return MI_ERR_ISP_NOT_SUPPORT;
}

MI_S32 MI_ISP_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_DEV devId;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    if (pstDevRes == NULL)
    {
        DBG_ERR(3977, "null pointer err\n");
        return MI_ERR_ISP_NULL_PTR;
    }
    devId = pstDevRes->devId;
    if (u8PassId > 2)
    {
        MI_SYS_PROC_BugOn(3980);
    }
    if (pModuleDbgAttr->stDevDbgAttr[devId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(3981, "dev%d Pass %d flow \n", u8PassId, pstDevRes->devId);
    }
    if (pstDevRes->devId == 0 && g_stIspModRes.stDevRes[0].bCreate == 1)
    {
        if (u8PassId != 0 || DRV_ISP_PmResume(0) == 0)
        {
            return 0;
        }
        DBG_ERR(3998, "isp dev%d resume fail\n", pstDevRes->devId);
    }
    else
    {
        DBG_ERR(3985, "devId %d no create \n", pstDevRes->devId);
    }
    return MI_ERR_ISP_NOT_SUPPORT;
}

mi_sys_PassSkipMode_e MI_ISP_PASS_OnCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[u16ChannelId];
    DBG_KMSG(4017, "chn %d, pass %d, skippass %d skipmode %d \n", pstChnRes->chnId, 0, pstChnRes->u32SkipPass, 0);
    return E_MI_SYS_PASS_SKIP_NONE;
}

MI_S32 MI_ISP_PASS_AllotPlaneIndex(MI_ISP_IMPL_DevRes_t *pstMainDevRes, MI_ISP_CHANNEL chnId, MI_U32 u32SensorBindId)
{
    MI_U32 u32SubDevIdx;
    MI_U32 u32SubChnIdx;
    MI_U32 u32MaxSubChnId;
    MI_U32 u32PlaneNum = 0;
    MI_U32 u32PlaneIndex = 0;
    MI_U32 u32SensorId;
    MI_ISP_IMPL_ChnRes_t *pstSubDevChnRes;
    MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;

    pstMainDevChnRes = pstMainDevRes->pstChnRes[chnId];
    pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[pstMainDevRes->devId];
    for (u32SensorId = 0; u32SensorId < 8; u32SensorId++)
    {
        if (u32SensorBindId & (1 << u32SensorId))
        {
            u32PlaneNum++;
        }
        else if (u32SensorBindId == 0)
        {
            u32PlaneNum = 1;
        }
    }
    if (pstDevDbgAttr->au8MultiChNum[chnId] > 1)
    {
        u32PlaneNum = pstDevDbgAttr->au8MultiChNum[chnId];
    }
    else if (pstModuleDbgAttr->s32ModuleTotalPlanenum > 0)
    {
        u32PlaneNum = pstModuleDbgAttr->s32ModuleTotalPlanenum;
    }
    else if (u32PlaneNum < pstMainDevRes->u32MultiDevNum)
    {
        u32PlaneNum = pstMainDevRes->u32MultiDevNum;
    }
    pstMainDevChnRes->u32MultidevTotalPlanenum = u32PlaneNum;
    u32MaxSubChnId = u32PlaneNum / pstMainDevRes->u32MultiDevNum;
    if (u32PlaneNum % pstMainDevRes->u32MultiDevNum != 0)
    {
        u32MaxSubChnId++;
    }
    if (pstMainDevRes->u32MultiDevNum != 0)
    {
        g_stIspModRes.stDevRes[pstMainDevRes->au32SubDevId[0]].pstChnRes[chnId]->u32TotalMultiChnNum = 0;
    }
    for (u32SubChnIdx = 0; u32SubChnIdx < u32MaxSubChnId; u32SubChnIdx++)
    {
        for (u32SubDevIdx = 0; u32SubDevIdx < pstMainDevRes->u32MultiDevNum; u32SubDevIdx++)
        {
            if (u32PlaneIndex < u32PlaneNum)
            {
                pstSubDevChnRes = g_stIspModRes.stDevRes[pstMainDevRes->au32SubDevId[u32SubDevIdx]].pstChnRes[chnId];
                pstSubDevChnRes->u32TotalMultiChnNum++;
                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubDevId = pstMainDevRes->au32SubDevId[u32SubDevIdx];
                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubDevChnId = chnId;
                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubChnId = u32SubChnIdx;
                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].bNeedWaitDone = u32SubDevIdx + 1 == pstMainDevRes->u32MultiDevNum || u32PlaneIndex + 1 == u32PlaneNum;
                DBG_KMSG(4106, "dev %u, chn %u subChn %u, u32TotalMultiChnNum %u, planeIndex %u, bWaitDone %u\n", pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubDevId, chnId, u32SubChnIdx, pstSubDevChnRes->u32TotalMultiChnNum, u32PlaneIndex, pstMainDevChnRes->stPlaneRes[u32PlaneIndex].bNeedWaitDone);
                u32PlaneIndex++;
            }
        }
    }
    DBG_KMSG(4115, "u32MultidevTotalPlanenum %u\n", pstMainDevChnRes->u32MultidevTotalPlanenum);
    return 0;
}

MI_S32 MI_ISP_PASS_GetSubChnResFromPlaneIndex(MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes, MI_U32 u32PlaneIdx, MI_ISP_IMPL_SubChnRes_t **pstSubChnRes)
{
    MI_ISP_IMPL_PlaneRes_t *pstPlaneRes = &pstMainDevChnRes->stPlaneRes[u32PlaneIdx];
    MI_ISP_IMPL_ChnRes_t *pChnRes;

    *pstSubChnRes = NULL;
    pChnRes = g_stIspModRes.stDevRes[pstPlaneRes->u32SubDevId].pstChnRes[pstPlaneRes->u32SubDevChnId];
    if (pChnRes == NULL)
    {
        return MI_ERR_ISP_UNEXIST;
    }
    *pstSubChnRes = &pChnRes->stSubChnRes[pstPlaneRes->u32SubChnId];
    return 0;
}

MI_S32 MI_ISP_PASS_CalcOutputAllocSize(MI_SYS_WindowRect_t *pstOrgRect, MI_SYS_WindowRect_t *pstDstRect, MI_U32 u32MultiNum, MI_ISP_IMPL_BufLayout_e eIspBufLayout)
{
    CamOsMemcpy(pstDstRect, pstOrgRect, sizeof(MI_SYS_WindowRect_t));
    if (eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
    {
        pstDstRect->u16Width = pstOrgRect->u16Width * (s16)u32MultiNum;
        return 0;
    }
    if (eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
    {
        pstDstRect->u16Height = pstOrgRect->u16Height * (s16)u32MultiNum;
    }
    return 0;
}

MI_S32 MI_ISP_PASS_EffectOverlap(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassInputRes_t *pstInputPortRes, MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes)
{
    MI_U32 u32PlaneIndex;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    u16 width;
    u16 cropX;

    pstSubChnRes = NULL;
    if (pstChnRes->u32MultidevTotalPlanenum <= 1)
    {
        return 0;
    }
    width = pstInputPortRes->stInputRect.u16Width;
    cropX = pstOutputPortRes->stOutPutParam.stCropRect.u16X;
    if ((pstChnRes->stSubChnRes[0].stOrgIspChnParam.eRot & ~E_MI_SYS_ROTATE_180) == E_MI_SYS_ROTATE_90)
    {
        if (width < (u32)pstOutputPortRes->stOutPutParam.stCropRect.u16Height + (u32)cropX)
        {
            pstOutputPortRes->stOutPutParam.stCropRect.u16Height = width - cropX;
        }
    }
    else if (width < (u32)pstOutputPortRes->stOutPutParam.stCropRect.u16Width + (u32)cropX)
    {
        pstOutputPortRes->stOutPutParam.stCropRect.u16Width = width - cropX;
    }
    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
        pstSubChnRes->u32OverlapOffset = 0;
    }
    return 0;
}
