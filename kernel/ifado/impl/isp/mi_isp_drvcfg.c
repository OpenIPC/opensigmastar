#ifdef MI_ISP_IMPL_C

static MHalVpeIspExtDmaBufferConfig_t *_MI_ISP_DRVCFG_GetMhalExtDmaConfig(MHalVpeIspProcessConfig_t *pstIspProcessCfg,
                                                                                MHalIspSegPos_e eToSeg)
{
    MHalVpeIspExtDmaBufferConfig_t *pstExtDmaCfg = NULL;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;

    switch (eToSeg)
    {
        case E_MHAL_ISP_SEG_1:
            if (pstModuleDbgAttr->bSeg1Hdrout)
            {
                pstExtDmaCfg = &pstIspProcessCfg->stExtDmaCfgHdrOut;
            }
            else
            {
                pstExtDmaCfg = &pstIspProcessCfg->stExtDmaCfgDnr;
            }
            break;
        case E_MHAL_ISP_SEG_2:
            pstExtDmaCfg = &pstIspProcessCfg->stExtDmaCfgWdr;
            break;
        case E_MHAL_ISP_SEG_3:
            pstExtDmaCfg = &pstIspProcessCfg->stExtDmaCfgRgb2Yuv;
            break;
        case E_MHAL_ISP_SEG_NONE:
        case E_MHAL_ISP_SEG_4:
            pstExtDmaCfg = &pstIspProcessCfg->stExtDmaCfg;
            break;
        default:
            DBG_ERR(176, "Toseg %d Invalid \n", eToSeg);
            pstExtDmaCfg = &pstIspProcessCfg->stExtDmaCfg;
            break;
    }

    return pstExtDmaCfg;
}

static MI_S32 _MI_ISP_DRVCFG_ProcessOutCfg(MHalVpeIspProcessConfig_t *pstIspProcessCfg, MI_ISP_IMPL_ChnRes_t *pstChnRes,
                                    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                    mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *  pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MHalVpeIspExtDmaBufferConfig_t *pstExtDmaCfg;
    MI_ISP_IMPL_PassOutputRes_t *   pstOutputPortRes;
    MI_ISP_IMPL_BuffInfo_t *        pstOutputBuffInfo;
    CommonIspWaitDoneNode_e         eWaitNode = E_COMMON_ISP_EVENT_NODE_NONE;
    MI_SYS_PixelFormat_e            ePixelFormat;

    pstPassCommonRes->eWaitNode = E_COMMON_ISP_EVENT_NODE_NONE;
    pstExtDmaCfg                = _MI_ISP_DRVCFG_GetMhalExtDmaConfig(pstIspProcessCfg, pstPassCommonRes->stPassSeg.eTo);
    if (pstOutputTask->pastOutputPortBufInfo[E_MI_ISP_OUTPUTPORT1])
    {
        pstOutputPortRes  = &pstPassCommonRes->stOutputPortRes[E_MI_ISP_OUTPUTPORT1];
        pstOutputBuffInfo = &pstOutputPortRes->stOutputBuffInfo;

        pstExtDmaCfg->bDmaPortEn = TRUE;
        ePixelFormat             = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].ePixelFormat;
        MI_ISP_TRANS_PixelFormatToMhal(ePixelFormat, &pstExtDmaCfg->eDataPrec);
        pstExtDmaCfg->enFormat                       = ePixelFormat;
        pstExtDmaCfg->stCropInfo.bCropEn             = TRUE;
        pstExtDmaCfg->stCropInfo.stCropWin.u16X      = pstOutputPortRes->stOutPutParam.stCropRect.u16X + pstSubChnRes->u32OverlapOffset;
        pstExtDmaCfg->stCropInfo.stCropWin.u16Y      = pstOutputPortRes->stOutPutParam.stCropRect.u16Y;
        pstExtDmaCfg->stCropInfo.stCropWin.u16Width  = pstOutputPortRes->stOutPutParam.stCropRect.u16Width;
        pstExtDmaCfg->stCropInfo.stCropWin.u16Height = pstOutputPortRes->stOutPutParam.stCropRect.u16Height;
        pstExtDmaCfg->u32Stride[0]                   = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[0];
        pstExtDmaCfg->u32Stride[1]                   = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[1];
        pstExtDmaCfg->u32Stride[2]                   = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[2];
        pstExtDmaCfg->u64PhyAddr[0]                  = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[0];
        pstExtDmaCfg->u64PhyAddr[1]                  = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[1];
        pstExtDmaCfg->u64PhyAddr[2]                  = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[2];
        pstExtDmaCfg->u64MetaInfo                    = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo;
        pstExtDmaCfg->eCompressMode                  = pstOutputBuffInfo->eCompressMode;
        pstExtDmaCfg->eCrcMode    = pstOutputBuffInfo->bCrcCheck ? E_MHAL_VPE_ISP_CRC_AFTER_FRM : E_MHAL_VPE_ISP_CRC_NONE;
        pstExtDmaCfg->u32FrameIdx = pstOutputPortRes->stPortDebugInfo.u32BaseFrameIdx + pstOutputBuffInfo->u32SequenceNumber;
        MI_ISP_TRANS_LayOutToExtDmaType(pstOutputBuffInfo->ePhylayoutType, &pstExtDmaCfg->eWdmaType);
        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 298,
                   "chn %d ePassId %d subisp %d planeIdx %u output port: bcropen %d, crop(%d,%d,%d,%d), bporten %d, pixel (%d, %d), "
                   "phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx, ePixelFormat 0x%x\n",
                   pstOutputTask->u16ChnId, pstPassCommonRes->ePassId, pstSubChnRes->u32SubChnId, pstSubChnRes->u32PlaneIndex,
                   pstExtDmaCfg->stCropInfo.bCropEn, pstExtDmaCfg->stCropInfo.stCropWin.u16X, pstExtDmaCfg->stCropInfo.stCropWin.u16Y,
                   pstExtDmaCfg->stCropInfo.stCropWin.u16Width, pstExtDmaCfg->stCropInfo.stCropWin.u16Height, pstExtDmaCfg->bDmaPortEn,
                   pstExtDmaCfg->enFormat, pstExtDmaCfg->eDataPrec, pstExtDmaCfg->u64PhyAddr[0], pstExtDmaCfg->u64PhyAddr[1],
                   pstExtDmaCfg->u32Stride[0], pstExtDmaCfg->u32Stride[1], pstExtDmaCfg->u64MetaInfo, ePixelFormat);
        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 308, " Compress %d, Crc %d,frameindex %d,WdmaType %d \n",
                   pstExtDmaCfg->eCompressMode, pstExtDmaCfg->eCrcMode, pstExtDmaCfg->u32FrameIdx, pstExtDmaCfg->eWdmaType);
        MI_ISP_TRANS_PortToWaitDoneNote(E_MI_ISP_OUTPUTPORT1, pstPassCommonRes->stPassSeg.eTo, pstModuleDbgAttr->bSeg1Hdrout, &eWaitNode);
        pstPassCommonRes->eWaitNode |= eWaitNode;
    }
    else
    {
        pstExtDmaCfg->bDmaPortEn = FALSE;
    }

    if (pstOutputTask->pastOutputPortBufInfo[E_MI_ISP_OUTPUTPORT2_IR])
    {
        pstOutputPortRes                          = &pstPassCommonRes->stOutputPortRes[E_MI_ISP_OUTPUTPORT2_IR];
        pstOutputBuffInfo                         = &pstOutputPortRes->stOutputBuffInfo;
        pstIspProcessCfg->stIrDmaCfg.bDmaPortEn   = TRUE;
        pstIspProcessCfg->stIrDmaCfg.u32Stride[0] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
        pstIspProcessCfg->stIrDmaCfg.u32Stride[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[1];
        pstIspProcessCfg->stIrDmaCfg.u32Stride[2] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[2];
        pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[0] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
        pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1];
        pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[2] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[2];
        MI_ISP_TRANS_PortToWaitDoneNote(E_MI_ISP_OUTPUTPORT2_IR, pstPassCommonRes->stPassSeg.eTo, pstModuleDbgAttr->bSeg1Hdrout, &eWaitNode);
        pstPassCommonRes->eWaitNode |= eWaitNode;
        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 352,
                   "chn %d pass %d subisp%d ir port: bporten %d, phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx \n",
                   pstOutputTask->u16ChnId, pstPassCommonRes->ePassId, pstSubChnRes->u32SubChnId, pstIspProcessCfg->stIrDmaCfg.bDmaPortEn,
                   pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[0], pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[1],
                   pstIspProcessCfg->stIrDmaCfg.u32Stride[0], pstIspProcessCfg->stIrDmaCfg.u32Stride[1],
                   pstIspProcessCfg->stIrDmaCfg.u64MetaInfo);
    }
    else
    {
        pstIspProcessCfg->stIrDmaCfg.bDmaPortEn = FALSE;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DRVCFG_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, char *szName, void *pUserData)
{
    DBG_KMSG(81, "Irqnum %d, requeset %s irq , userdata %px\n", u32IrqNum, szName, pUserData);
    return CamOsIrqRequest(u32IrqNum, pfnIsr, szName, pUserData);
}

static MI_S32 _MI_ISP_DRVCFG_GetSensorId(MI_U64 u64MetaInfo, MI_U32 u32PlaneIndex, MI_U8 *pu8SensorPadId)
{
    *pu8SensorPadId = u64MetaInfo & (0xf << (u32PlaneIndex * 4));
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DRVCFG_FreeIrq(MI_U32 u32IrqNum, void *pUserData)
{
    if (u32IrqNum == 0)
    {
        DBG_ERR(135, "free irqnum %d invalid \n", u32IrqNum);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    DBG_KMSG(140, "Irqnum %d, userdata %px \n", u32IrqNum, pUserData);
    CamOsIrqFree(u32IrqNum, pUserData);
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_DRVCFG_ProcessInCfg(MHalVpeIspProcessConfig_t *pstIspProcessCfg, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo,
                                   MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MHalVpeIspVideoInfo_t *pstVidInfo = &pstIspProcessCfg->stVidInfo;

    pstVidInfo->u32Stride[0] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[0];
    pstVidInfo->u32Stride[1] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[1];
    pstVidInfo->u32Stride[2] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[2];
    pstVidInfo->u64PhyAddr[0] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[0]
                                + pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32IspInYaddrShift;
    pstVidInfo->u64PhyAddr[1] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[1]
                                + pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32IspInCaddrShift;
    pstVidInfo->u64PhyAddr[2]     = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[2];
    pstVidInfo->u64MetaInfo       = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo;
    pstVidInfo->eMHalCompressMode = pstInputBuffInfo->eCompressMode;
    pstVidInfo->eCrcMode          = pstInputBuffInfo->bCrcCheck ? E_MHAL_VPE_ISP_CRC_AFTER_FRM : E_MHAL_VPE_ISP_CRC_NONE;
    pstVidInfo->eInDataFmt        = pstInputBuffInfo->ePixelFormat;
    MI_ISP_TRANS_PixelFormatToMhal(pstInputBuffInfo->ePixelFormat, &pstVidInfo->eInDataPrec);
    pstVidInfo->eSegStart = pstPassCommonRes->stPassSeg.eFrom;
    pstVidInfo->eSegEnd   = pstPassCommonRes->stPassSeg.eTo;
    CamOsMemcpy(pstVidInfo->u32MetaDataSize, pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32MetaDataSize,
                sizeof(pstVidInfo->u32MetaDataSize));
    CamOsMemcpy(pstVidInfo->phyMetaDataAddr, pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyMetaDataAddr,
                sizeof(pstVidInfo->phyMetaDataAddr));
    pstVidInfo->u16CustomFlag = pstInputBuffInfo->u16IrFlag & 0x3;

    MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 224,
               "chn %d subisp %d planeIdx %d pass %d isp input buffer:  u64PhyAddr: %llu_%llu_%llu, u32Stride: %u_%u_%u, u64MetaInfo: "
               "%llx, pixel (%d, %d),compress %d, CusFlag: %#x\n",
               pstPassCommonRes->chnId, pstSubChnRes->u32SubChnId, pstSubChnRes->u32PlaneIndex, pstPassCommonRes->ePassId,
               pstVidInfo->u64PhyAddr[0], pstVidInfo->u64PhyAddr[1], pstVidInfo->u64PhyAddr[2], pstVidInfo->u32Stride[0],
               pstVidInfo->u32Stride[1], pstVidInfo->u32Stride[2], pstVidInfo->u64MetaInfo, pstVidInfo->eInDataFmt, pstVidInfo->eInDataPrec,
               pstVidInfo->eMHalCompressMode, pstVidInfo->u16CustomFlag);
    MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 235,
               "Crc %d, eSegStart %d, eSegEnd %d,MetaDataSize(%d,%d,%d,%d),phyMetaDataAddr(%llu,%llu,%llu,%llu)\n", pstVidInfo->eCrcMode,
               pstVidInfo->eSegStart, pstVidInfo->eSegEnd, pstVidInfo->u32MetaDataSize[0], pstVidInfo->u32MetaDataSize[1],
               pstVidInfo->u32MetaDataSize[2], pstVidInfo->u32MetaDataSize[3], pstVidInfo->phyMetaDataAddr[0], pstVidInfo->phyMetaDataAddr[1],
               pstVidInfo->phyMetaDataAddr[2], pstVidInfo->phyMetaDataAddr[3]);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DRVCFG_RequestEnableIrq(MI_ISP_DEV DevId, CamOsIrqHandler pfnIsr)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[DevId];

    if (COMMON_ISP_MODULE_GetIrqNum(DevId, &pstDevRes->stIspIsrAttr.u32IrqNum) != TRUE)
    {
        DBG_ERR(383, "dev%d get isp irq num fail \n", pstDevRes->devId);
        return MI_ERR_ISP_NOTREADY;
    }
    if (_MI_ISP_DRVCFG_RequestIrq(pstDevRes->stIspIsrAttr.u32IrqNum, pfnIsr, "ISP-IRQ", pstDevRes) < 0)
    {
        DBG_ERR(391, "isp Fail to request_irq: %d.\n", pstDevRes->stIspIsrAttr.u32IrqNum);
        return MI_ERR_ISP_NOTREADY;
    }
    pstDevRes->stIspIsrAttr.u32IrqEnMode = 1;
    pstDevRes->stIspIsrAttr.bEnIrq       = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DRVCFG_Init(MI_ISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_KMSG(414, "MHalVpeIspInit \n");
    ExecFunc(418, CommonIspInit(DevId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_DisableFreeIrq(MI_ISP_DEV DevId)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[DevId];

    if (_MI_ISP_DRVCFG_FreeIrq(pstDevRes->stIspIsrAttr.u32IrqNum, pstDevRes) != MI_SUCCESS)
    {
        DBG_ERR(438, "Dev%d freeirq faile \n", DevId);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstDevRes->stIspIsrAttr.bEnIrq = FALSE;
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_DeInit(MI_ISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_KMSG(449, "MHalDeInit \n");
    ExecFunc(453, CommonIspDeInit(DevId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_SetAECrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t stCropWin)
{
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DRVCFG_GetSwitchSensorId(MHalVpeSensorID_e eSnrPadId, MI_U32 *pu32CurSnrId, MI_U8 u8ZoomSnrId)
{
    MI_S32            s32Ret      = MI_SUCCESS;
    MHal_SNR_PAD_ID_e eSensorPadId = E_MHAL_SNR_PAD_ID_MAX;

    if (eSnrPadId == E_MHAL_VPE_SENSOR_INVALID)
    {
        *pu32CurSnrId = u8ZoomSnrId;
    }
    else
    {
        MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(eSnrPadId, &eSensorPadId);
        if (g_mi_sensor_internal_apis.mi_sensor_GetSwitchSensorId(eSensorPadId, pu32CurSnrId) != MI_SUCCESS)
        {
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_GetSensorMaxFps(MHalVpeSensorID_e eSnrPadId, MI_U32 *pu32MaxFps)
{
    MI_S32            s32Ret       = MI_SUCCESS;
    MHal_SNR_PAD_ID_e eSensorPadId = E_MHAL_SNR_PAD_ID_MAX;
    MI_U8             u8CurResIdx  = 0;
    MI_SNR_Res_t      stCurRes;

    CamOsMemset(&stCurRes, 0, sizeof(MI_SNR_Res_t));
    MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(eSnrPadId, &eSensorPadId);
    if (eSensorPadId >= E_MHAL_SNR_PAD_ID_MAX)
    {
        *pu32MaxFps = 30;
    }
    else
    {
        s32Ret      = g_mi_sensor_internal_apis.mi_sensor_GetCurRes(eSensorPadId, &u8CurResIdx, &stCurRes);
        *pu32MaxFps = stCurRes.u32MaxFps;
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_SetAck(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_KMSG(551, "dev%d mhalchn %d subisp %d COMMON_ISP_PROC_ConfigAckTie1 bAck %d\n", pstChnRes->devId, pstSubChnRes->u32MhalChnId,
             pstSubChnRes->u32SubChnId, pstSubChnRes->u8MhalAcktieMask);
    ExecFunc(553, COMMON_ISP_PROC_ConfigAckTie1(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstCmdQInfo, pstSubChnRes->u8MhalAcktieMask),
             TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_SetSTA(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_KMSG(566, "dev%d mhalchn %d subisp %d MhalVpeIspSTAConfig bEn %d, STAModeMask %d, cmdq %p \n", pstChnRes->devId,
             pstSubChnRes->u32MhalChnId, pstSubChnRes->u32SubChnId, pstSubChnRes->stMhalIspSTACfg.bEnable,
             pstSubChnRes->stMhalIspSTACfg.u8STAModeMask, pstCmdQInfo);
    ExecFunc(569, MHalVpeIspSTAConfig(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstCmdQInfo, &pstSubChnRes->stMhalIspSTACfg), TRUE,
             MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_SetPDAF(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_KMSG(580, "dev%d mhalchn %d subisp %d MHalVpeIspPdafConfig bMode %d, cmdq %p \n", pstChnRes->devId, pstSubChnRes->u32MhalChnId,
             pstSubChnRes->u32SubChnId, pstSubChnRes->stMhalIspPDAFCfg.enMHalIspPdafMode, pstCmdQInfo);
    ExecFunc(583, MHalVpeIspPdafConfig(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstCmdQInfo, &pstSubChnRes->stMhalIspPDAFCfg),
             TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_NextFramePts(MI_ISP_IMPL_DevRes_t *pstDevRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U64 u64Pts;

    if (pstInputTask->pastInputPortBufInfo[0] && pstInputTask->pastInputPortBufInfo[0]->u64Pts != (MI_U64)-1)
    {
        u64Pts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
    }
    else
    {
        u64Pts = pstDevRes->stIspIsrAttr.u64FrameDoneTime;
    }
    DBG_INFO(741, "dev%d mhalchn %d CommonIspNextFramePTS %llu \n", pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, u64Pts);
    ExecFunc(743, COMMON_ISP_PROC_FrameMetaDataInfoSetNextPts(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, u64Pts), TRUE,
             MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_ProcessCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes,
                                MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_S32                     s32Ret           = MI_SUCCESS;
    MI_ISP_IMPL_BuffInfo_t *   pstInputBuffInfo = &pstPassCommonRes->stInputPortRes[0].stInputBuffInfo;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbgInfo   = &pstPassCommonRes->stPassDbgInfo;
    MI_U32                     u32CmdqBufNum    = 0;
    MI_U64                     u64StartTime     = 0;
    MI_U64                     u64EndTime       = 0;
    CamOsTimespec_t            stTime;
    MHalVpeIspProcessConfig_t  stIspProcessCfg;

    CamOsMemset(&stIspProcessCfg, 0, sizeof(MHalVpeIspProcessConfig_t));
    if (_MI_ISP_DRVCFG_ProcessOutCfg(&stIspProcessCfg, pstChnRes, pstSubChnRes, pstPassCommonRes, pstOutputTask, pstInputBuffInfo) != MI_SUCCESS)
    {
        DBG_ERR(766, "Dev %d, Chn %d, subchn %d, MI_ISP_DRVCFG_ProcessOutCfg Fail \n", pstChnRes->devId, pstChnRes->chnId,
                pstSubChnRes->u32SubChnId);
    }
    if (pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
        && _MI_ISP_DRVCFG_ProcessInCfg(&stIspProcessCfg, pstInputBuffInfo, pstSubChnRes, pstPassCommonRes) != MI_SUCCESS)
    {
        DBG_ERR(775, "Dev %d, Chn %d, subchn %d, MI_ISP_DRVCFG_ProcessInCfg Fail \n", pstChnRes->devId, pstChnRes->chnId,
                pstSubChnRes->u32SubChnId);
    }

    if (pstMHALCMDQ)
    {
        u32CmdqBufNum = pstMHALCMDQ->MHAL_CMDQ_CheckBufAvailable(pstMHALCMDQ, 0);
        MI_ISP_DBG(pstPassDbgInfo->u32Dbglev, 0x1, 786,
                   "dev %d,chn %d subisp %d planeIdx %d pass %d,cmdq 0x%px,idle cmdq buffer num %d ,atomic %d fence %d\n", pstChnRes->devId,
                   pstChnRes->chnId, pstSubChnRes->u32SubChnId, pstSubChnRes->u32PlaneIndex, pstPassCommonRes->ePassId, pstMHALCMDQ,
                   u32CmdqBufNum, CamOsAtomicRead(&pstPassCommonRes->stAtomTask) + 1, pstOutputTask->u16TaskFence);
        if (u32CmdqBufNum <= MI_ISP_CMDQ_MIN_IDLE_NUM)
        {
            DBG_WRN(795, "idle cmdq buffer num %d \n", u32CmdqBufNum);
            return MI_ERR_ISP_NOMEM;
        }
    }

    CamOsGetMonotonicTime(&stTime);
    u64StartTime = stTime.nSec * 1000000ULL + stTime.nNanoSec / 1000;
    ExecFunc(804, COMMON_ISP_PROC_ContextSwitch(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstMHALCMDQ, &stIspProcessCfg), TRUE,
             MI_ERR_ISP_ILLEGAL_PARAM);
    ExecFunc(807, COMMON_ISP_PROC_ProcessOutDma(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstMHALCMDQ, &stIspProcessCfg), TRUE,
             MI_ERR_ISP_ILLEGAL_PARAM);
    ExecFunc(810, COMMON_ISP_PROC_ProcessInDma(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstMHALCMDQ, &stIspProcessCfg), TRUE,
             MI_ERR_ISP_ILLEGAL_PARAM);
    CamOsGetMonotonicTime(&stTime);
    u64EndTime = stTime.nSec * 1000000ULL + stTime.nNanoSec / 1000;

    pstPassDbgInfo->u64IspProcessCurTime = u64EndTime > u64StartTime ? u64EndTime - u64StartTime : u64StartTime - u64EndTime;
    if (pstPassDbgInfo->u64IspProcessCurTime > pstPassDbgInfo->u64IspProcessMaxTime)
    {
        pstPassDbgInfo->u64IspProcessMaxTime = pstPassDbgInfo->u64IspProcessCurTime;
    }
    MI_ISP_DBG(pstPassDbgInfo->u32Dbglev, 0x10, 823, "mhal ISP Process current time %llu, maxtime %llu \n", pstPassDbgInfo->u64IspProcessCurTime,
               pstPassDbgInfo->u64IspProcessMaxTime);
    if (pstMHALCMDQ && (pstPassDbgInfo->u32Dbglev & 0x1))
    {
        u32CmdqBufNum = pstMHALCMDQ->MHAL_CMDQ_CheckBufAvailable(pstMHALCMDQ, 0);
        MI_ISP_DBG(pstPassDbgInfo->u32Dbglev, 0x1, 831,
                   "dev %d,chn %d subisp %d planeIdx %d pass %d,cmdq 0x%px,idle cmdq buffer num %d ,atomic %d \n", pstChnRes->devId,
                   pstChnRes->chnId, pstSubChnRes->u32SubChnId, pstSubChnRes->u32PlaneIndex, pstPassCommonRes->ePassId, pstMHALCMDQ,
                   u32CmdqBufNum, CamOsAtomicRead(&pstPassCommonRes->stAtomTask) + 1);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_IspNotifyDone(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(848, COMMON_ISP_PROC_ContextSwitchDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_WaitDone(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes,
                              mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                              MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_S32                        s32Ret           = MI_SUCCESS;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    CommonIspProcWaitDoneInfo_t   stIspWaitDoneInfo;

    CamOsMemset(&stIspWaitDoneInfo, 0, sizeof(CommonIspProcWaitDoneInfo_t));
    stIspWaitDoneInfo.eWaitNode = pstPassCommonRes->eWaitNode;
    ExecFunc(883,
             COMMON_ISP_PROC_ProcessWaitDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstMHALCMDQ, &stIspWaitDoneInfo,
                                             pstModuleDbgAttr->bEnableIspPerframeMask),
             TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    if (pstMHALCMDQ == NULL)
    {
        if (CamOsConditionTimedWait(&pstDevRes->stIspNoCmdqWaitDone,
                                    (MI_U32)pstInputTask->pInputTaskDrvPrivData != pstDevRes->stIspIsrAttr.u32FrameDoneCnt, 2000)
            == CAM_OS_TIMEOUT)
        {
            DBG_ERR(895, "wait Isp Done timeout\n");
            s32Ret = MI_ERR_ISP_BUSY;
        }
    }
    return s32Ret;
}

MI_U16 MI_ISP_DRVCFG_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value = 0;

    cmdinf->MHAL_CMDQ_ReadDummyRegCmdq(cmdinf, &u16Value);

    return u16Value;
}

MI_S32 MI_ISP_DRVCFG_VifMask(MI_U32 u32VifDevId, MI_BOOL bMask)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(918, g_mi_vif_internal_apis.mi_vif_InputMask(u32VifDevId, bMask), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_SwitchSensor(MHalVpeSensorID_e eSnrBindId, MI_U32 u32ZoomSnrId)
{
    MI_S32            s32Ret       = MI_SUCCESS;
    MHal_SNR_PAD_ID_e eSensorPadId = E_MHAL_SNR_PAD_ID_MAX;

    MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(eSnrBindId, &eSensorPadId);
    if (g_mi_sensor_internal_apis.mi_sensor_SwitchSensor(eSensorPadId, u32ZoomSnrId) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_CreateInstance(MI_U32 u32MhalDevId, MI_U32 u32MhalChnId, MI_ISP_ChannelAttr_t *pstChAttr, MI_ISP_IMPL_ChnRes_t *pstChnRes,
                                    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_U32 u32SnrFlag)
{
    MI_S32                        s32Ret           = MI_SUCCESS;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MHalIspAllocPhyMem_t          stMhalAlloc;

    CamOsMemset(&stMhalAlloc, 0, sizeof(MHalIspAllocPhyMem_t));
    MI_ISP_TRANS_GetMhalInputSensorBind(u32SnrFlag, pstSubChnRes->eSensorBindId, &pstSubChnRes->stMhalIspInputCfg.eSensorBind);
    DBG_KMSG(976, "COMMON_ISP_Create:dev%d chn %d, eSensorBind %d\n", pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId,
             pstSubChnRes->stMhalIspInputCfg.eSensorBind);
    pstSubChnRes->u32MhalDevId = u32MhalDevId;
    pstSubChnRes->u32MhalChnId = u32MhalChnId;
    stMhalAlloc.alloc          = MI_ISP_IMPL_MiSysAlloc;
    stMhalAlloc.free           = MI_ISP_IMPL_MiSysFree;
    stMhalAlloc.map            = MI_ISP_IMPL_MiSysMap;
    stMhalAlloc.unmap          = MI_ISP_IMPL_MiSysUnMap;
    stMhalAlloc.flush_cache    = MI_ISP_IMPL_MiSysFlashCache;
    ExecFunc(1016, COMMON_ISP_Create(pstChnRes, pstSubChnRes, pstChAttr), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1019, "Dev %d, chn %d COMMON_ISP_Create Fail.\n", u32MhalDevId, u32MhalChnId);
        return MI_ERR_ISP_EXIST;
    }
    CamOsMemcpy(&pstSubChnRes->stMhalIspAlloc, &stMhalAlloc, sizeof(MHalIspAllocPhyMem_t));
    if (pstChAttr->stIspCustIqParam.stVersion.u32Size)
    {
        pstModuleDbgAttr->u32DefaultDropNum = 0;
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_DestroyInstance(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(1050, COMMON_ISP_Close(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcPrepare(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassInputRes_t *pstInputRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32                    s32Ret       = MI_SUCCESS;
    MI_U32                    u32DevId     = pstDevRes->devId;
    MI_ISP_IMPL_LdcFuncCB_t * pstLdcFuncCB = &g_stIspModRes.stLdcFuncCB[u32DevId];
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u32DevId];

    if (pstLdcFuncCB->pfnLdcPrepare)
    {
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1071, "Dev[%d],chn[%d], pfnLdcPrepare[%px] ==>\n", u32DevId, pstInputTask->u16ChnId,
                   pstLdcFuncCB->pfnLdcPrepare);
        s32Ret = pstLdcFuncCB->pfnLdcPrepare(pstDevRes->devId, pstInputTask->u16ChnId, pstMHALCMDQ, pstInputTask, pstOutputTask,
                                             &pstInputRes->stInputRect);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1076, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcProcess(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassInputRes_t *pstInputRes,
                                MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32                    s32Ret        = MI_ERR_ISP_EXIST;
    MI_U32                    u32DevId      = pstDevRes->devId;
    MI_ISP_IMPL_LdcFuncCB_t * pstLdcFuncCB  = &g_stIspModRes.stLdcFuncCB[u32DevId];
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u32DevId];

    if (pstLdcFuncCB->pfnLdcProcess)
    {
        mi_isp_LdcChnParam_t stLdcChnParam = {0};

        MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stIspChnParam, &stLdcChnParam.eRotType);
        stLdcChnParam.stInputRect   = pstInputRes->stInputRect;
        stLdcChnParam.u32PlaneIndex = pstSubChnRes->u32PlaneIndexShift;
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1101,
                   "Dev[%d],chn[%d],pfnLdcProcess[%px] stLdcChnParam[%d,{%d,%d,%d,%d},%d] ==>\n", u32DevId, pstInputTask->u16ChnId,
                   pstLdcFuncCB->pfnLdcProcess, stLdcChnParam.eRotType, stLdcChnParam.stInputRect.u16X, stLdcChnParam.stInputRect.u16Y,
                   stLdcChnParam.stInputRect.u16Width, stLdcChnParam.stInputRect.u16Height, stLdcChnParam.u32PlaneIndex);
        s32Ret = pstLdcFuncCB->pfnLdcProcess(pstDevRes->devId, pstInputTask->u16ChnId, pstMHALCMDQ, pstInputTask, pstOutputTask, &stLdcChnParam);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1109, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcReset(MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_U32                    u32DevId      = pstDevRes->devId;
    MI_ISP_IMPL_LdcFuncCB_t * pstLdcFuncCB  = &g_stIspModRes.stLdcFuncCB[u32DevId];
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u32DevId];

    if (pstLdcFuncCB->pfnLdcRest)
    {
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1130, "Dev[%d], pfnLdcRest[%px] ==>\n", u32DevId, pstLdcFuncCB->pfnLdcRest);
        s32Ret = pstLdcFuncCB->pfnLdcRest(pstDevRes->devId);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1134, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcBarrier(MI_ISP_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_U32                    u32DevId      = pstDevRes->devId;
    MI_ISP_IMPL_LdcFuncCB_t * pstLdcFuncCB  = &g_stIspModRes.stLdcFuncCB[u32DevId];
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u32DevId];

    if (pstLdcFuncCB->pfnLdcBarrier)
    {
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1151, "Dev[%d], pfnLdcBarrier[%px] ==>\n", u32DevId, pstLdcFuncCB->pfnLdcBarrier);
        s32Ret = pstLdcFuncCB->pfnLdcBarrier(pstDevRes->devId, pstMHALCMDQ);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1155, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcNotifyDone(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_U32                    u32DevId      = pstChnRes->devId;
    MI_ISP_IMPL_LdcFuncCB_t * pstLdcFuncCB  = &g_stIspModRes.stLdcFuncCB[u32DevId];
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u32DevId];

    if (pstLdcFuncCB->pfnLdcNotifyFD)
    {
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1173, "Dev[%d],chn[%d], pfnLdcNotifyFD[%px] ==>\n", u32DevId, pstChnRes->chnId,
                   pstLdcFuncCB->pfnLdcNotifyFD);
        s32Ret = pstLdcFuncCB->pfnLdcNotifyFD(pstChnRes->devId, pstChnRes->chnId, pstChnOutputTask);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1178, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcStitchBarrier(MI_ISP_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_U32                    u32DevId      = pstDevRes->devId;
    MI_ISP_IMPL_LdcFuncCB_t * pstLdcFuncCB  = &g_stIspModRes.stLdcFuncCB[u32DevId];
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u32DevId];

    if (pstLdcFuncCB->pfnLdcStitchBarrier)
    {
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1195, "Dev[%d], pfnLdcStitchBarrier[%px] ==>\n", u32DevId, pstLdcFuncCB->pfnLdcStitchBarrier);
        s32Ret = pstLdcFuncCB->pfnLdcStitchBarrier(pstDevRes->devId, pstMHALCMDQ);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 1199, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_VifInputMaskRealtime(MI_U8 u8IspDevId, MI_BOOL bMask)
{
    return g_mi_vif_internal_apis.mi_vif_InputMaskRealtime(u8IspDevId, bMask);
}

MI_S32 MI_ISP_DRVCFG_InputCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo,
                              MI_ISP_IMPL_PassInputRes_t *pstInputRes)
{
    MI_S32                    s32Ret           = MI_SUCCESS;
    MHalVpeIspInputConfig_t * pstMhalInputCfg  = &pstSubChnRes->stMhalIspInputCfg;
    MI_SYS_DataPrecision_e    eDataPrecision   = E_MI_SYS_DATA_PRECISION_MAX;
    MHalVpeIspRotationType_e  enRotType        = E_MHAL_ISP_ROTATION_Off;

    MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stIspChnParam, &enRotType);
    pstSubChnRes->stMhalIspRotCfg.enRotType = enRotType;
    pstSubChnRes->stMhalIspRotCfg.u32MaxFps = pstSubChnRes->u32MaxFps;
    MI_ISP_PLATFORM_GetRotExtraBufferEn(&pstInputRes->stInputRect, pstSubChnRes->u32MaxFps, (MI_BOOL *)&pstSubChnRes->stMhalIspRotCfg.u32ExtraEn);
    DBG_KMSG(623, "Dev %d mhalchn %d subisp %d MHalVpeIspRotationConfig rotate:%d, maxfps %d, ExtraEn %d\n", pstChnRes->devId,
             pstSubChnRes->u32MhalChnId, pstSubChnRes->u32SubChnId, pstSubChnRes->stMhalIspRotCfg.enRotType,
             pstSubChnRes->stMhalIspRotCfg.u32MaxFps, pstSubChnRes->stMhalIspRotCfg.u32ExtraEn);

    MI_ISP_TRANS_PixelFormatToMhal(pstInputBuffInfo->ePixelFormat, &eDataPrecision);
    pstMhalInputCfg->stHdrCfg.eHDRMode           = pstSubChnRes->stIspChnParam.eHDRType;
    pstMhalInputCfg->stHdrCfg.eHDRFusionType     = pstSubChnRes->stIspChnParam.eHDRFusionType;
    pstMhalInputCfg->stHdrCfg.u16HDRExposureMask = pstSubChnRes->stIspChnParam.u16HDRExposureMask;
    pstMhalInputCfg->u32DmaFbcEnable             = pstSubChnRes->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT ? 1 : 0;
    pstMhalInputCfg->tRdmaY2bCfg.bDiEnable       = pstSubChnRes->bDiEnable;
    pstMhalInputCfg->tRdmaY2bCfg.bY2bEnable      = pstSubChnRes->stIspChnParam.bY2bEnable;
    pstMhalInputCfg->u32RdmaHwStartOffsetX       = pstSubChnRes->u16RdmaStartX;
    pstMhalInputCfg->u32Width                    = pstInputRes->stInputRect.u16Width + pstSubChnRes->u16RdmaStartX;
    pstMhalInputCfg->u32Height                   = pstInputRes->stInputRect.u16Height;
    pstMhalInputCfg->ePixelFormat                = pstInputBuffInfo->ePixelFormat;
    pstMhalInputCfg->eDataPrecision              = eDataPrecision;
    pstMhalInputCfg->eCompressMode               = E_MI_SYS_COMPRESS_MODE_NONE;
    pstMhalInputCfg->u323DNRLevel                = pstSubChnRes->stIspChnParam.e3DNRLevel;
    pstMhalInputCfg->eBindWdma                   = pstSubChnRes->eWdmaId;
    pstMhalInputCfg->u8ForceIspAckTieMask        = pstSubChnRes->u8MhalAcktieMask;
    pstSubChnRes->bLdcEnable                     = pstSubChnRes->stIspChnParam.bLdcEnable;
    MI_ISP_TRANS_GetMhalInputMode(pstChnRes->stCustSegAttr.eMode, pstInputRes->stBindSetting.u16BindMode, pstInputRes->eInputPixel,
                                  &pstMhalInputCfg->eInput);
    pstMhalInputCfg->enInType = pstSubChnRes->eMhalInputType;
    DBG_KMSG(665,
             "dev%d mhalchn %d subisp %d MHalVpeIspInputConfig  res:%u * %u, ePixFmt:%d, dataPre %d, eInput: %d, HDRCfg(%d,%d,%d),  "
             "u323DNRLevel: %u, FBC %d, intype %d, bindwdma %d, bY2bEnable %d, bDiEnable %d\n",
             pstChnRes->devId, pstSubChnRes->u32MhalChnId, pstSubChnRes->u32SubChnId, pstMhalInputCfg->u32Width, pstMhalInputCfg->u32Height,
             pstMhalInputCfg->ePixelFormat, pstMhalInputCfg->eDataPrecision, pstMhalInputCfg->eInput, pstMhalInputCfg->stHdrCfg.eHDRMode,
             pstMhalInputCfg->stHdrCfg.eHDRFusionType, pstMhalInputCfg->stHdrCfg.u16HDRExposureMask, pstMhalInputCfg->u323DNRLevel,
             pstMhalInputCfg->u32DmaFbcEnable, pstMhalInputCfg->enInType, pstMhalInputCfg->eBindWdma, pstMhalInputCfg->tRdmaY2bCfg.bY2bEnable,
             pstMhalInputCfg->tRdmaY2bCfg.bDiEnable);
    DBG_KMSG(679, "StartOffsetX %u, AckTieMask %d", pstMhalInputCfg->u32RdmaHwStartOffsetX, pstMhalInputCfg->u8ForceIspAckTieMask);

    if (pstMhalInputCfg->eInput == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
    {
        MI_ISP_DRVCFG_VifInputMaskRealtime(pstChnRes->devId, TRUE);
    }
    ExecFunc(691, COMMON_ISP_Open(pstSubChnRes), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    if (pstMhalInputCfg->eInput == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
    {
        MI_ISP_DRVCFG_VifInputMaskRealtime(pstChnRes->devId, FALSE);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_GetSensorId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes,
                                 MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_U8 *pu8SensorPadId)
{
    MI_S32                    s32Ret = MI_SUCCESS;
    MhalVpeIspGetSnrPadInfo_t stSnrPadInfo;

    CamOsMemset(&stSnrPadInfo, 0, sizeof(MhalVpeIspGetSnrPadInfo_t));
    MI_ISP_TRANS_GetMhalInputMode(pstChnRes->stCustSegAttr.eMode, pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode,
                                  pstPassCommonRes->stInputPortRes[0].eInputPixel, &stSnrPadInfo.eInput);
    stSnrPadInfo.eWdmaId = pstSubChnRes->eWdmaId;
    if (stSnrPadInfo.eInput == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
    {
        _MI_ISP_DRVCFG_GetSensorId(pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo, pstSubChnRes->u32PlaneIndex,
                                   pu8SensorPadId);
    }
    else
    {
        DBG_KMSG(1310, "Dev %d mhalchn %d subisp %d MHalVpeIspGetSensorPad eInput:%d, eWdmaId %d\n", pstChnRes->devId,
                 pstSubChnRes->u32MhalChnId, pstSubChnRes->u32SubChnId, stSnrPadInfo.eInput, stSnrPadInfo.eWdmaId);
        ExecFunc(1312, MHalVpeIspGetSensorPad(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &stSnrPadInfo, pu8SensorPadId), TRUE,
                 MI_ERR_ISP_ILLEGAL_PARAM);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_SetModParamsToSys(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                       mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32                    s32Ret       = MI_SUCCESS;
    MI_U32                    u32PlaneNum  = pstChnRes->u32TotalMultiChnNum;
    MI_U32                    u32PlaneIdx  = 0;
    MI_U32                    u32PortId    = 0;
    MI_ISP_IMPL_SubChnRes_t * pstSubChnRes = NULL;
    MI_SYS_ModParaInfo_t *    pstParaInfo  = NULL;
    MhalVpeIspCus3AParams_t   stCus3AParams;
    MI_SYS_ModParaInfoArray_t stModParaInfoArray;

    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId] == NULL)
        {
            continue;
        }
        CamOsMemset(&stModParaInfoArray, 0, sizeof(MI_SYS_ModParaInfoArray_t));
        CamOsMemset(&stCus3AParams, 0, sizeof(MhalVpeIspCus3AParams_t));
        stModParaInfoArray.u8SnrNum = u32PlaneNum;
        for (u32PlaneIdx = 0; u32PlaneIdx < u32PlaneNum; u32PlaneIdx++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIdx, &pstSubChnRes);
            if (pstSubChnRes->eSensorBindId == E_MHAL_VPE_SENSOR_INVALID)
            {
                MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 1243, "not bind vif or invalid sensor!\n");
                return s32Ret;
            }
            if (!MHalVpeIspGetCus3AParams(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, &stCus3AParams))
            {
                DBG_ERR(1249, "dev%d chn%d Get Cus3AParam ERR! NeedIspInputCfg: %d, wdmaId: %d \n", pstSubChnRes->u32MhalDevId,
                        pstSubChnRes->u32MhalChnId, pstSubChnRes->bNeedIspInputCfg, pstSubChnRes->eWdmaId);
                return s32Ret;
            }
            pstParaInfo                  = &stModParaInfoArray.stParaInfos[pstSubChnRes->u32PlaneIndexShift];
            pstParaInfo->u32SensorId     = pstSubChnRes->eSensorBindId;
            pstParaInfo->u32Fps          = stCus3AParams.u32CurFPS;
            pstParaInfo->u32Shutter      = stCus3AParams.u32Shutter;
            pstParaInfo->u32IspGain      = stCus3AParams.u32IspGain;
            pstParaInfo->u32IsoGain      = stCus3AParams.u32IsoGain;
            pstParaInfo->u32SensorGain   = stCus3AParams.u32SensorGain;
            pstParaInfo->u32Reserved0    = stCus3AParams.u32Reserved;
            pstParaInfo->u32Reserved1[0] = stCus3AParams.u32Reserved1[0];
            pstParaInfo->u32Reserved1[1] = stCus3AParams.u32Reserved1[1];
            pstParaInfo->u32HistDelayIdx = stCus3AParams.u32HistDelayIdx;
            MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 1265,
                       "wdmaid: %d, senorid: %d, gain[iso: %u isp: %u snr:%u], fps: %u shutter: %u, shift: %d\n", pstSubChnRes->eWdmaId,
                       pstSubChnRes->eSensorBindId, stCus3AParams.u32IsoGain, stCus3AParams.u32IspGain, stCus3AParams.u32SensorGain,
                       stCus3AParams.u32CurFPS, stCus3AParams.u32Shutter, pstSubChnRes->u32PlaneIndexShift);
        }
        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 1271, "u8SnrNum: %d; portId: %d  u64Pts: %llu\n", stModParaInfoArray.u8SnrNum,
                   u32PortId, pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts);
        s32Ret = g_mi_sys_internal_apis.mi_sys_PutModParaInfoArray(pstOutputTask->pastOutputPortBufInfo[u32PortId], &stModParaInfoArray);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1276, "isp put ModPara ERR! ret: %d\n", s32Ret);
        }
    }
    return s32Ret;
}

#endif
