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

static MI_S32 _MI_ISP_DRVCFG_ProcessOutCfg(MHalVpeIspProcessConfig_t *pstIspProcessCfg, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar1;
    MHalVpeIspExtDmaBufferConfig_t *pMVar2;
    u32 uVar3;
    MHalVpeIspCrcMode_e MVar4;
    MI_SYS_PixelFormat_e eSysPixelFormat;
    CommonIspWaitDoneNode_e eWaitNode;

    pMVar1 = g_stIspModRes.pstModuleDbgAttr;
    pstPassCommonRes->eWaitNode = E_MHAL_ISP_EVENT_NODE_NONE;
    eWaitNode = E_COMMON_ISP_EVENT_NODE_NONE;
    pMVar2 = _MI_ISP_DRVCFG_GetMhalExtDmaConfig(pstIspProcessCfg,pstPassCommonRes->stPassSeg.eTo);
    if (pstOutputTask->pastOutputPortBufInfo[1] == NULL)
    {
        pMVar2->bDmaPortEn = 0;
    }
    else
    {
        pMVar2->bDmaPortEn = 1;
        eSysPixelFormat = pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [pstSubChnRes->u32PlaneIndex].ePixelFormat;
        MI_ISP_TRANS_PixelFormatToMhal(eSysPixelFormat,&pMVar2->eDataPrec);
        pMVar2->stCropInfo.bCropEn = 1;
        pMVar2->enFormat = eSysPixelFormat;
        pMVar2->stCropInfo.stCropWin.u16X = (short)pstSubChnRes->u32OverlapOffset + pstPassCommonRes->stOutputPortRes[1].stOutPutParam.stCropRect.u16X;
        pMVar2->stCropInfo.stCropWin.u16Y = pstPassCommonRes->stOutputPortRes[1].stOutPutParam.stCropRect.u16Y;
        pMVar2->stCropInfo.stCropWin.u16Width = pstPassCommonRes->stOutputPortRes[1].stOutPutParam.stCropRect.u16Width;
        pMVar2->stCropInfo.stCropWin.u16Height = pstPassCommonRes->stOutputPortRes[1].stOutPutParam.stCropRect.u16Height;
        pMVar2->u32Stride[0] = pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [pstSubChnRes->u32PlaneIndex].u32Stride[0];
        pMVar2->u32Stride[1] = pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [pstSubChnRes->u32PlaneIndex].u32Stride[1];
        pMVar2->u32Stride[2] = pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [pstSubChnRes->u32PlaneIndex].u32Stride[2];
        uVar3 = *(u32 *) ((int)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [pstSubChnRes->u32PlaneIndex].phyAddr + 4);
        *(int *)pMVar2->u64PhyAddr = (int)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [pstSubChnRes->u32PlaneIndex].phyAddr[0];
        *(u32 *)((int)pMVar2->u64PhyAddr + 4) = uVar3;
        uVar3 = *(u32 *) ((int)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [pstSubChnRes->u32PlaneIndex].phyAddr + 0xc);
        *(int *)(pMVar2->u64PhyAddr + 1) = (int)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [pstSubChnRes->u32PlaneIndex].phyAddr[1];
        *(u32 *)((int)pMVar2->u64PhyAddr + 0xc) = uVar3;
        uVar3 = *(u32 *) ((int)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [pstSubChnRes->u32PlaneIndex].phyAddr + 0x14);
        *(int *)(pMVar2->u64PhyAddr + 2) = (int)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [pstSubChnRes->u32PlaneIndex].phyAddr[2];
        *(u32 *)((int)pMVar2->u64PhyAddr + 0x14) = uVar3;
        uVar3 = *(u32 *) ((int)&pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo + 4);
        *(int *)&pMVar2->u64MetaInfo = (int)pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo;
        *(u32 *)((int)&pMVar2->u64MetaInfo + 4) = uVar3;
        pMVar2->eCompressMode = pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.eCompressMode;
        if (pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.bCrcCheck == 0)
        {
            MVar4 = E_MHAL_VPE_ISP_CRC_NONE;
        }
        else
            MVar4 = E_MHAL_VPE_ISP_CRC_AFTER_FRM;
        pMVar2->eCrcMode = MVar4;
        pMVar2->u32FrameIdx = pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.u32SequenceNumber + pstPassCommonRes->stOutputPortRes[1].stPortDebugInfo.u32BaseFrameIdx;
        MI_ISP_TRANS_LayOutToExtDmaType(pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.ePhylayoutType, &pMVar2->eWdmaType);
        if ((pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1) != 0)
        {
            ISP_DBG_PRINT("[%s]:[%d]chn %d ePassId %d subisp %d planeIdx %u output port: bcropen %d, crop(%d,%d,%d,%d), bporten %d, pixel (%d, %d), phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx, ePixelFormat 0x%x\n", __FUNCTION__, 0x12a, (u32)pstOutputTask->u16ChnId, pstPassCommonRes->ePassId, pstSubChnRes->u32SubChnId, pstSubChnRes->u32PlaneIndex, (u32)pMVar2->stCropInfo.bCropEn, (u32)pMVar2->stCropInfo.stCropWin.u16X, (u32)pMVar2->stCropInfo.stCropWin.u16Y, (u32)pMVar2->stCropInfo.stCropWin.u16Width, (u32)pMVar2->stCropInfo.stCropWin.u16Height, (u32)pMVar2->bDmaPortEn, pMVar2->enFormat, pMVar2->eDataPrec, pMVar2->u64PhyAddr[0], pMVar2->u64PhyAddr[1], pMVar2->u32Stride[0], pMVar2->u32Stride[1], pMVar2->u64MetaInfo, eSysPixelFormat);
            if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1f) < 0)
                ISP_DBG_PRINT("[%s]:[%d] Compress %d, Crc %d,frameindex %d,WdmaType %d \n", __FUNCTION__, 0x134, pMVar2->eCompressMode, pMVar2->eCrcMode, pMVar2->u32FrameIdx, pMVar2->eWdmaType);
        }
        MI_ISP_TRANS_PortToWaitDoneNote(E_MI_ISP_OUTPUTPORT1,pstPassCommonRes->stPassSeg.eTo,pMVar1->bSeg1Hdrout,&eWaitNode );
        pstPassCommonRes->eWaitNode = pstPassCommonRes->eWaitNode | eWaitNode;
    }
    if (pstOutputTask->pastOutputPortBufInfo[2] == NULL)
    {
        pstIspProcessCfg->stIrDmaCfg.bDmaPortEn = 0;
    }
    else
    {
        pstIspProcessCfg->stIrDmaCfg.bDmaPortEn = 1;
        pstIspProcessCfg->stIrDmaCfg.u32Stride[0] = pstPassCommonRes->stOutputPortRes[2].stOutputBuffInfo.stPlaneBuffInfo[0].u32Stride[0];
        pstIspProcessCfg->stIrDmaCfg.u32Stride[1] = pstPassCommonRes->stOutputPortRes[2].stOutputBuffInfo.stPlaneBuffInfo[0].u32Stride[1];
        pstIspProcessCfg->stIrDmaCfg.u32Stride[2] = pstPassCommonRes->stOutputPortRes[2].stOutputBuffInfo.stPlaneBuffInfo[0].u32Stride[2];
        uVar3 = *(u32 *) ((int)pstPassCommonRes->stOutputPortRes[2].stOutputBuffInfo.stPlaneBuffInfo[0].phyAddr + 4);
        *(int *)pstIspProcessCfg->stIrDmaCfg.u64PhyAddr = (int)pstPassCommonRes->stOutputPortRes[2].stOutputBuffInfo.stPlaneBuffInfo[0].phyAddr[0];
        *(u32 *)((int)pstIspProcessCfg->stIrDmaCfg.u64PhyAddr + 4) = uVar3;
        uVar3 = *(u32 *) ((int)pstPassCommonRes->stOutputPortRes[2].stOutputBuffInfo.stPlaneBuffInfo[0].phyAddr + 0xc);
        *(int *)(pstIspProcessCfg->stIrDmaCfg.u64PhyAddr + 1) = (int)pstPassCommonRes->stOutputPortRes[2].stOutputBuffInfo.stPlaneBuffInfo[0].phyAddr[1];
        *(u32 *)((int)pstIspProcessCfg->stIrDmaCfg.u64PhyAddr + 0xc) = uVar3;
        uVar3 = *(u32 *) ((int)pstPassCommonRes->stOutputPortRes[2].stOutputBuffInfo.stPlaneBuffInfo[0].phyAddr + 0x14);
        *(int *)(pstIspProcessCfg->stIrDmaCfg.u64PhyAddr + 2) = (int)pstPassCommonRes->stOutputPortRes[2].stOutputBuffInfo.stPlaneBuffInfo[0].phyAddr[2];
        *(u32 *)((int)pstIspProcessCfg->stIrDmaCfg.u64PhyAddr + 0x14) = uVar3;
        MI_ISP_TRANS_PortToWaitDoneNote(E_MI_ISP_OUTPUTPORT2_IR,pstPassCommonRes->stPassSeg.eTo,pMVar1->bSeg1Hdrout, &eWaitNode);
        pstPassCommonRes->eWaitNode = pstPassCommonRes->eWaitNode | eWaitNode;
        if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1f) < 0)
            ISP_DBG_PRINT("[%s]:[%d]chn %d pass %d subisp%d ir port: bporten %d, phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx \n", __FUNCTION__, 0x160, (u32)pstOutputTask->u16ChnId, pstPassCommonRes->ePassId, pstSubChnRes->u32SubChnId, (u32)pstIspProcessCfg->stIrDmaCfg.bDmaPortEn, pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[0], pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[1], pstIspProcessCfg->stIrDmaCfg.u32Stride[0], pstIspProcessCfg->stIrDmaCfg.u32Stride[1], pstIspProcessCfg->stIrDmaCfg.u64MetaInfo);
    }
    return 0;
}

static MI_S32 _MI_ISP_DRVCFG_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, void *pUserData)
{
    u32 uVar1;

    DBG_KMSG(81, "Irqnum %d, requeset %s irq , userdata %px\n", u32IrqNum, "ISP-IRQ", pUserData);
    uVar1 = CamOsIrqRequest(u32IrqNum,pfnIsr,"ISP-IRQ",pUserData);
    return uVar1;
}

static MI_S32 _MI_ISP_DRVCFG_GetSensorId(MI_U64 u64MetaInfo, MI_U32 u32PlaneIndex, MI_U8 *pu8SensorPadId)
{
    *pu8SensorPadId = (u8)(0xf << ((u32PlaneIndex & 0x3f) << 2)) & (u8)u64MetaInfo;
    return 0;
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
    MS_BOOL MVar1;
    MI_S32 MVar3;

    MVar1 = COMMON_ISP_MODULE_GetIrqNum(DevId,&g_stIspModRes.stDevRes[DevId].stIspIsrAttr.u32IrqNum);
    if (MVar1 == 0)
    {
        MVar3 = _MI_ISP_DRVCFG_RequestIrq(g_stIspModRes.stDevRes[DevId].stIspIsrAttr.u32IrqNum,pfnIsr, g_stIspModRes.stDevRes + DevId);
        if (-1 < MVar3)
        {
            g_stIspModRes.stDevRes[DevId].stIspIsrAttr.u32IrqEnMode = 1;
            g_stIspModRes.stDevRes[DevId].stIspIsrAttr.bEnIrq = 1;
            return 0;
        }
        DBG_ERR(391, "isp Fail to request_irq: %d.\n", g_stIspModRes.stDevRes[DevId].stIspIsrAttr.u32IrqNum);
    }
    else
        DBG_ERR(383, "dev%d get isp irq num fail \n", g_stIspModRes.stDevRes[DevId].devId);
    return -0x5ff87ff0;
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
    MI_S32 MVar1;
    MHal_SNR_PAD_ID_e eMhalSnrBindId;

    eMhalSnrBindId = E_MHAL_SNR_PAD_ID_MAX;
    if (eSnrPadId == E_MHAL_VPE_SENSOR_INVALID)
    {
        *pu32CurSnrId = (u32)u8ZoomSnrId;
    }
    else
    {
        MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(eSnrPadId,&eMhalSnrBindId);
        MVar1 = g_mi_sensor_internal_apis.mi_sensor_GetSwitchSensorId(eMhalSnrBindId,pu32CurSnrId);
        if (MVar1 != 1)
        {
            DBG_ERR(497, "exec function failed\n");
            MVar1 = -0x5ff87ffd;
            goto LAB_60007c08;
        }
        DBG_INFO(497, "exec function pass\n");
    }
    MVar1 = 0;
LAB_60007c08:
    return MVar1;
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

    DBG_KMSG(0x224, "dev%d mhalchn %d subisp %d COMMON_ISP_PROC_ConfigAckTie1 bAck %d\n", pstChnRes->devId, pstSubChnRes->u32MhalChnId,
             pstSubChnRes->u32SubChnId, pstSubChnRes->u8MhalAcktieMask);
    ExecFunc(0x226, COMMON_ISP_PROC_ConfigAckTie1(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstCmdQInfo, pstSubChnRes->u8MhalAcktieMask),
             TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_SetSTA(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_KMSG(0x233, "dev%d mhalchn %d subisp %d MhalVpeIspSTAConfig bEn %d, STAModeMask %d, cmdq %p \n", pstChnRes->devId,
             pstSubChnRes->u32MhalChnId, pstSubChnRes->u32SubChnId, pstSubChnRes->stMhalIspSTACfg.bEnable,
             pstSubChnRes->stMhalIspSTACfg.u8STAModeMask, pstCmdQInfo);
    ExecFunc(0x236, MHalVpeIspSTAConfig(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstCmdQInfo, &pstSubChnRes->stMhalIspSTACfg), TRUE,
             MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_SetPDAF(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_KMSG(0x241, "dev%d mhalchn %d subisp %d MHalVpeIspPdafConfig bMode %d, cmdq %p \n", pstChnRes->devId, pstSubChnRes->u32MhalChnId,
             pstSubChnRes->u32SubChnId, pstSubChnRes->stMhalIspPDAFCfg.enMHalIspPdafMode, pstCmdQInfo);
    ExecFunc(0x244, MHalVpeIspPdafConfig(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstCmdQInfo, &pstSubChnRes->stMhalIspPDAFCfg),
             TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_SetHDRCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MS_BOOL MVar1;
    MI_S32 MVar3;

    pstSubChnRes->stMhalIspHdrCfg.eHDRMode = pstSubChnRes->stIspChnParam.eHDRType;
    pstSubChnRes->stMhalIspHdrCfg.eHDRFusionType = pstSubChnRes->stIspChnParam.eHDRFusionType;
    pstSubChnRes->stMhalIspHdrCfg.u16HDRExposureMask = pstSubChnRes->stIspChnParam.u16HDRExposureMask;
    DBG_KMSG(595, "dev%d mhalchn %d subisp %d MHalVpeIspHdrConfig HdrCfg (%d,%d,%d), cmdq %p \n", pstChnRes->devId, pstSubChnRes->u32MhalChnId, pstSubChnRes->u32SubChnId, pstSubChnRes->stMhalIspHdrCfg.eHDRMode, pstSubChnRes->stMhalIspHdrCfg.eHDRFusionType, (u32)pstSubChnRes->stMhalIspHdrCfg.u16HDRExposureMask, pstCmdQInfo);
    MVar1 = MHalVpeIspHdrConfig(pstSubChnRes->u32MhalDevId,pstSubChnRes->u32MhalChnId,pstCmdQInfo, &pstSubChnRes->stMhalIspHdrCfg);
    if (MVar1 == 1)
    {
        DBG_INFO(599, "exec function pass\n");
        MVar3 = 0;
    }
    else
    {
        DBG_ERR(599, "exec function failed\n");
        MVar3 = -0x5ff87ffd;
    }
    return MVar3;
}

MI_S32 MI_ISP_DRVCFG_InputCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_ISP_IMPL_PassInputRes_t *pstInputRes)
{
    MI_S32                    s32Ret           = MI_SUCCESS;
    MHalVpeIspInputConfig_t * pstMhalInputCfg  = &pstSubChnRes->stMhalIspInputCfg;
    MI_SYS_DataPrecision_e    eDataPrecision   = E_MI_SYS_DATA_PRECISION_MAX;
    MHalVpeIspRotationType_e  enRotType        = E_MHAL_ISP_ROTATION_Off;

    MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stIspChnParam, &enRotType);
    pstSubChnRes->stMhalIspRotCfg.enRotType = enRotType;
    pstSubChnRes->stMhalIspRotCfg.u32MaxFps = pstSubChnRes->u32MaxFps;
    MI_ISP_PLATFORM_GetRotExtraBufferEn(&pstInputRes->stInputRect, pstSubChnRes->u32MaxFps, (MI_BOOL *)&pstSubChnRes->stMhalIspRotCfg.u32ExtraEn);
    DBG_KMSG(0x269, "Dev %d mhalchn %d subisp %d MHalVpeIspRotationConfig rotate:%d, maxfps %d, ExtraEn %d\n", pstChnRes->devId,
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
    DBG_KMSG(0x293,
             "dev%d mhalchn %d subisp %d MHalVpeIspInputConfig  res:%u * %u, ePixFmt:%d, dataPre %d, eInput: %d, HDRCfg(%d,%d,%d),  "
             "u323DNRLevel: %u, FBC %d, intype %d, bindwdma %d, bY2bEnable %d, bDiEnable %d\n",
             pstChnRes->devId, pstSubChnRes->u32MhalChnId, pstSubChnRes->u32SubChnId, pstMhalInputCfg->u32Width, pstMhalInputCfg->u32Height,
             pstMhalInputCfg->ePixelFormat, pstMhalInputCfg->eDataPrecision, pstMhalInputCfg->eInput, pstMhalInputCfg->stHdrCfg.eHDRMode,
             pstMhalInputCfg->stHdrCfg.eHDRFusionType, pstMhalInputCfg->stHdrCfg.u16HDRExposureMask, pstMhalInputCfg->u323DNRLevel,
             pstMhalInputCfg->u32DmaFbcEnable, pstMhalInputCfg->enInType, pstMhalInputCfg->eBindWdma, pstMhalInputCfg->tRdmaY2bCfg.bY2bEnable,
             pstMhalInputCfg->tRdmaY2bCfg.bDiEnable);
    DBG_KMSG(0x2a1, "StartOffsetX %u, AckTieMask %d", pstMhalInputCfg->u32RdmaHwStartOffsetX, pstMhalInputCfg->u8ForceIspAckTieMask);

    if (pstMhalInputCfg->eInput == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
    {
        MI_ISP_DRVCFG_VifInputMaskRealtime(pstChnRes->devId, TRUE);
    }
    ExecFunc(0x2ac, COMMON_ISP_Open(pstSubChnRes), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    if (pstMhalInputCfg->eInput == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
    {
        MI_ISP_DRVCFG_VifInputMaskRealtime(pstChnRes->devId, FALSE);
    }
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
    DBG_INFO(0x2e1, "dev%d mhalchn %d CommonIspNextFramePTS %llu \n", pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, u64Pts);
    ExecFunc(0x2e3, COMMON_ISP_PROC_FrameMetaDataInfoSetNextPts(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, u64Pts), TRUE,
             MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_ProcessCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    u64 uVar1;
    MS_BOOL MVar2;
    MI_S32 MVar3;
    u32 uVar5;
    int iVar6;
    MS_S32 v10;
    MI_ISP_IMPL_PassId_e MVar8;
    MI_U32 MVar9;
    MI_ISP_CHANNEL MVar10;
    MI_U32 MVar11;
    u32 uVar12;
    MI_ISP_DEV v4;
    MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo;
    MI_BOOL bVar13;
    s64 lVar14;
    s64 lVar15;
    u32 uStack_2d0;
    u32 local_2c8;
    u32 local_2c4;
    u32 uStack_2c0;
    u32 uStack_2bc;
    CamOsTimespec_t stTime1;
    MHalVpeIspProcessConfig_t stIspProcessCfg;

    pstInputBuffInfo = &pstPassCommonRes->stInputPortRes[0].stInputBuffInfo;
    CamOsMemset(&stIspProcessCfg,0,0x260);
    MVar3 = _MI_ISP_DRVCFG_ProcessOutCfg(&stIspProcessCfg,pstSubChnRes,pstPassCommonRes,pstOutputTask,pstInputBuffInfo);
    if (MVar3 != 0)
        DBG_ERR(762, "Dev %d, Chn %d, subchn %d, MI_ISP_DRVCFG_ProcessOutCfg Fail \n", pstChnRes->devId, pstChnRes->chnId, pstSubChnRes->u32SubChnId);
    if ((pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == 1) && (MVar3 = _MI_ISP_DRVCFG_ProcessInCfg (&stIspProcessCfg,pstInputBuffInfo,pstSubChnRes,pstPassCommonRes), MVar3 != 0))
        DBG_ERR(771, "Dev %d, Chn %d, subchn %d, MI_ISP_DRVCFG_ProcessInCfg Fail \n", pstChnRes->devId, pstChnRes->chnId, pstSubChnRes->u32SubChnId);
    if (pstMHALCMDQ != NULL)
    {
        uVar5 = (*pstMHALCMDQ->MHAL_CMDQ_CheckBufAvailable)(pstMHALCMDQ,0);
        if ((pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1) != 0)
        {
            MVar9 = pstSubChnRes->u32PlaneIndex;
            MVar8 = pstPassCommonRes->ePassId;
            MVar10 = pstChnRes->chnId;
            MVar11 = pstSubChnRes->u32SubChnId;
            iVar6 = CamOsAtomicRead(&pstPassCommonRes->stAtomTask);
            ISP_DBG_PRINT("[%s]:[%d]dev %d,chn %d subisp %d planeIdx %d pass %d,cmdq 0x%px,idle cmdq buffer num %d ,atomic %d fence %d\n", __FUNCTION__, 0x30e, pstChnRes->devId, MVar10, MVar11, MVar9, MVar8, pstMHALCMDQ, uVar5, iVar6 + 1, (u32)pstOutputTask->u16TaskFence);
        }
        if (uVar5 < 0x975)
        {
            DBG_WRN(791, "idle cmdq buffer num %d \n", uVar5);
            return -0x5ff87ff4;
        }
    }
    CamOsGetMonotonicTime(&stTime1);
    uVar1 = (u64)(u32)stTime1.nSec;
    iVar6 = *(u32 *)((char *)&stTime1.nSec + 4) * 1000000;
    lVar14 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
    lVar14 = lVar14 + (((u64)(u32)(iVar6 + (int)(uVar1 * 1000000 >> 0x20)) << 32) | (u32)((int)(uVar1 * 1000000)));
    MVar2 = COMMON_ISP_PROC_ContextSwitch(pstSubChnRes->u32MhalDevId,pstSubChnRes->u32MhalChnId,pstMHALCMDQ, &stIspProcessCfg);
    if (MVar2 == 1)
    {
        iVar6 = 5;
        DBG_INFO(800, "exec function pass\n");
    }
    else
    {
        iVar6 = 1;
        DBG_ERR(800, "exec function failed\n");
    }
    MVar2 = COMMON_ISP_PROC_ProcessOutDma(pstSubChnRes->u32MhalDevId,pstSubChnRes->u32MhalChnId,pstMHALCMDQ, &stIspProcessCfg);
    if (MVar2 == 1)
    {
        iVar6 = 5;
        DBG_INFO(803, "exec function pass\n");
    }
    else
    {
        iVar6 = 1;
        DBG_ERR(803, "exec function failed\n");
    }
    MVar2 = COMMON_ISP_PROC_ProcessInDma(pstSubChnRes->u32MhalDevId,pstSubChnRes->u32MhalChnId,pstMHALCMDQ, &stIspProcessCfg);
    if (MVar2 == 1)
    {
        DBG_INFO(806, "exec function pass\n");
        MVar3 = 0;
    }
    else
    {
        DBG_ERR(806, "exec function failed\n");
        MVar3 = -0x5ff87ffd;
    }
    CamOsGetMonotonicTime(&stTime1);
    lVar15 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
    lVar15 = lVar15 + (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000 + (int)((u64)(u32)stTime1.nSec * 1000000 >> 0x20)) << 32) | (u32)((int)((u64)(u32)stTime1.nSec * 1000000)));
    uStack_2c0 = (u32)lVar15;
    uStack_2bc = (u32)((u64)lVar15 >> 0x20);
    local_2c8 = (u32)lVar14;
    local_2c4 = (u32)((u64)lVar14 >> 0x20);
    bVar13 = uStack_2bc <= local_2c4;
    if (local_2c4 == uStack_2bc)
        bVar13 = uStack_2c0 <= local_2c8;
    if (bVar13)
    {
        bVar13 = uStack_2c0 <= local_2c8;
        uStack_2d0 = local_2c8 - uStack_2c0;
        uVar5 = uStack_2bc;
        uStack_2bc = local_2c4;
    }
    else
    {
        bVar13 = local_2c8 <= uStack_2c0;
        uStack_2d0 = uStack_2c0 - local_2c8;
        uVar5 = local_2c4;
    }
    uVar5 = (uStack_2bc - uVar5) - (u32)!bVar13;
    *(u32 *)&pstPassCommonRes->stPassDbgInfo.u64IspProcessCurTime = uStack_2d0;
    *(u32 *)((int)&pstPassCommonRes->stPassDbgInfo.u64IspProcessCurTime + 4) = uVar5;
    uVar12 = *(u32 *)((int)&pstPassCommonRes->stPassDbgInfo.u64IspProcessMaxTime + 4);
    bVar13 = uVar5 <= uVar12;
    if (uVar12 == uVar5)
        bVar13 = uStack_2d0 <= (u32)pstPassCommonRes->stPassDbgInfo.u64IspProcessMaxTime;
    if (!bVar13)
    {
        *(u32 *)&pstPassCommonRes->stPassDbgInfo.u64IspProcessMaxTime = uStack_2d0;
        *(u32 *)((int)&pstPassCommonRes->stPassDbgInfo.u64IspProcessMaxTime + 4) = uVar5;
    }
    if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1b) < 0)
        ISP_DBG_PRINT("[%s]:[%d]mhal ISP Process current time %llu, maxtime %llu \n", __FUNCTION__, 0x333, (((u64)(u32)(uVar5) << 32) | (u32)(uStack_2d0)), pstPassCommonRes->stPassDbgInfo.u64IspProcessMaxTime);
    if (((pstMHALCMDQ != NULL) && ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1f) < 0)) && (v10 = (*pstMHALCMDQ->MHAL_CMDQ_CheckBufAvailable)(pstMHALCMDQ,0), (int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1f) < 0))
    {
        MVar8 = pstPassCommonRes->ePassId;
        MVar10 = pstChnRes->chnId;
        v4 = pstChnRes->devId;
        MVar11 = pstSubChnRes->u32SubChnId;
        MVar9 = pstSubChnRes->u32PlaneIndex;
        iVar6 = CamOsAtomicRead(&pstPassCommonRes->stAtomTask);
        ISP_DBG_PRINT("[%s]:[%d]dev %d,chn %d subisp %d planeIdx %d pass %d,cmdq 0x%px,idle cmdq buffer num %d ,atomic %d \n", __FUNCTION__, 0x33b, v4, MVar10, MVar11, MVar9, MVar8, pstMHALCMDQ, v10, iVar6 + 1);
    }
    return MVar3;
}

MI_S32 MI_ISP_DRVCFG_IspNotifyDone(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(0x34c, COMMON_ISP_PROC_ContextSwitchDone(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_WaitDone(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MS_BOOL MVar1;
    void *p0;
    int iVar3;
    u32 p1;
    MI_S32 MVar4;
    u64 uVar5;
    u64 uVar6;
    CommonIspProcWaitDoneInfo_t stIspWaitDoneInfo;

    CamOsMemset(&stIspWaitDoneInfo,0,4);
    stIspWaitDoneInfo.eWaitNode = pstPassCommonRes->eWaitNode;
    MVar1 = COMMON_ISP_PROC_ProcessWaitDone(pstSubChnRes->u32MhalDevId,pstSubChnRes->u32MhalChnId,pstMHALCMDQ, &stIspWaitDoneInfo);
    if (MVar1 == 1)
    {
        MVar4 = 0;
        DBG_INFO(877, "exec function pass\n");
    }
    else
    {
        MVar4 = -0x5ff87ffd;
        DBG_ERR(877, "exec function failed\n");
    }
    if (pstMHALCMDQ == NULL)
    {
        uVar5 = CamOsGetTimeInMs();
        p1 = 2000;
        p0 = _CamOsConditionTokenAlloc(&pstDevRes->stIspNoCmdqWaitDone);
        do
        {
            if (pstInputTask->pInputTaskDrvPrivData != (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt)
                goto LAB_6000885c;
            iVar3 = _CamOsConditionTokenTimedWait(p0,p1);
            if (iVar3 != 0)
                break;
            uVar6 = CamOsGetTimeInMs();
            p1 = ((int)uVar5 + 2000) - (int)uVar6;
        } while (p1 < 0x7d1);
        p1 = 0;
        if (pstInputTask->pInputTaskDrvPrivData != (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt)
            p1 = 1;
    LAB_6000885c:
        _CamOsConditionTokenFree(&pstDevRes->stIspNoCmdqWaitDone,p0);
        if (p1 == 0)
        {
            MVar4 = -0x5ff87fee;
            DBG_ERR(889, "wait Isp Done timeout\n");
        }
    }
    return MVar4;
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

    ExecFunc(0x390, g_mi_vif_internal_apis.mi_vif_InputMask(u32VifDevId, bMask), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_SwitchSensor(MHalVpeSensorID_e eSnrBindId, MI_U32 u32ZoomSnrId)
{
    MI_S32 MVar1;
    MHal_SNR_PAD_ID_e eMhalSnrBindId;

    eMhalSnrBindId = E_MHAL_SNR_PAD_ID_MAX;
    MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(eSnrBindId,&eMhalSnrBindId);
    MVar1 = g_mi_sensor_internal_apis.mi_sensor_SwitchSensor(eMhalSnrBindId,u32ZoomSnrId);
    if (MVar1 == 1)
    {
        DBG_INFO(930, "exec function pass\n");
        MVar1 = 0;
    }
    else
    {
        DBG_ERR(930, "exec function failed\n");
        MVar1 = -0x5ff87ffd;
    }
    return MVar1;
}

MI_S32 MI_ISP_DRVCFG_CreateInstance(MI_U32 u32MhalDevId, MI_U32 u32MhalChnId, MI_ISP_ChannelAttr_t *pstChAttr, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_U32 u32SnrFlag)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar1;
    MS_BOOL MVar2;
    MI_S32 MVar4;
    MHalIspAllocPhyMem_t stMhalAlloc;

    pMVar1 = g_stIspModRes.pstModuleDbgAttr;
    CamOsMemset(&stMhalAlloc,0,0x14);
    MI_ISP_TRANS_GetMhalInputSensorBind(u32SnrFlag,pstSubChnRes->eSensorBindId,&pstSubChnRes->stMhalIspInputCfg.eSensorBind);
    DBG_KMSG(967, "COMMON_ISP_Create:dev%d chn %d, eSensorBind %d\n", pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstSubChnRes->stMhalIspInputCfg.eSensorBind);
    pstSubChnRes->u32MhalDevId = u32MhalDevId;
    pstSubChnRes->u32MhalChnId = u32MhalChnId;
    stMhalAlloc.alloc = MI_ISP_IMPL_MiSysAlloc;
    stMhalAlloc.free = MI_ISP_IMPL_MiSysFree;
    stMhalAlloc.map = MI_ISP_IMPL_MiSysMap;
    stMhalAlloc.unmap = MI_ISP_IMPL_MiSysUnMap;
    stMhalAlloc.flush_cache = MI_ISP_IMPL_MiSysFlashCache;
    MVar2 = COMMON_ISP_Create(pstChnRes,pstSubChnRes,pstChAttr);
    if (MVar2 == 1)
    {
        DBG_INFO(1007, "exec function pass\n");
        CamOsMemcpy(&pstSubChnRes->stMhalIspAlloc,&stMhalAlloc,0x14);
        MVar4 = 0;
        if (pstChAttr->stIspCustIqParam.stVersion.u32Size != 0)
        {
            pMVar1->u32DefaultDropNum = 0;
            MVar4 = 0;
        }
    }
    else
    {
        DBG_ERR(1007, "exec function failed\n");
        DBG_ERR(1010, "Dev %d, chn %d COMMON_ISP_Create Fail.\n", u32MhalDevId, u32MhalChnId);
        MVar4 = -0x5ff87ffc;
    }
    return MVar4;
}

MI_S32 MI_ISP_DRVCFG_DestroyInstance(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(0x410, COMMON_ISP_Close(pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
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
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 0x423, "Dev[%d],chn[%d], pfnLdcPrepare[%px] ==>\n", u32DevId, pstInputTask->u16ChnId,
                   pstLdcFuncCB->pfnLdcPrepare);
        s32Ret = pstLdcFuncCB->pfnLdcPrepare(pstDevRes->devId, pstInputTask->u16ChnId, pstMHALCMDQ, pstInputTask, pstOutputTask,
                                             &pstInputRes->stInputRect);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 0x428, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcProcess(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassInputRes_t *pstInputRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar1;
    mi_sys_TaskStatus_e v4;
    MI_ISP_DEV v4_00;
    mi_isp_LdcChnParam_t stLdcChnParam;

    v4_00 = pstDevRes->devId;
    if (g_stIspModRes.stLdcFuncCB[v4_00].pfnLdcProcess == (MI_ISP_LDC_PROCESS)0x0)
    {
        v4 = (int)0xa0078004;
    }
    else
    {
        memset(&stLdcChnParam,0,0x10);
        pMVar1 = g_stIspModRes.pstModuleDbgAttr;
        MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stIspChnParam,&stLdcChnParam.eRotType);
        stLdcChnParam.stInputRect.u16X = pstInputRes->stInputRect.u16X;
        stLdcChnParam.stInputRect.u16Y = pstInputRes->stInputRect.u16Y;
        stLdcChnParam.stInputRect.u16Width = pstInputRes->stInputRect.u16Width;
        stLdcChnParam.stInputRect.u16Height = pstInputRes->stInputRect.u16Height;
        stLdcChnParam.u32PlaneIndex = pstSubChnRes->u32PlaneIndexShift;
        if ((pMVar1->stDevDbgAttr[v4_00].u32Dbglev & 2) != 0)
            ISP_DBG_PRINT("[%s]:[%d]Dev[%d],chn[%d],pfnLdcProcess[%px] stLdcChnParam[%d,{%d,%d,%d,%d},%d] ==>\n", __FUNCTION__, 0x441, v4_00, (u32)pstInputTask->u16ChnId, g_stIspModRes.stLdcFuncCB[v4_00].pfnLdcProcess, stLdcChnParam.eRotType, *(u32 *)&stLdcChnParam.stInputRect & 0xffff, (u32)*(u32 *)&stLdcChnParam.stInputRect >> 0x10, *(u32 *)((char *)&stLdcChnParam.stInputRect + 4) & 0xffff, (u32)*(u32 *)((char *)&stLdcChnParam.stInputRect + 4) >> 0x10, stLdcChnParam.u32PlaneIndex);
        v4 = (*g_stIspModRes.stLdcFuncCB[v4_00].pfnLdcProcess) (pstDevRes->devId,(MI_U32)pstInputTask->u16ChnId,pstMHALCMDQ,pstInputTask, pstOutputTask,&stLdcChnParam);
        if ((int)(pMVar1->stDevDbgAttr[v4_00].u32Dbglev << 0x1e) < 0)
            ISP_DBG_PRINT("[%s]:[%d]<==  s32Ret %d\n", __FUNCTION__, 0x449, v4);
    }
    return v4;
}

MI_S32 MI_ISP_DRVCFG_LdcReset(MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_U32                    u32DevId      = pstDevRes->devId;
    MI_ISP_IMPL_LdcFuncCB_t * pstLdcFuncCB  = &g_stIspModRes.stLdcFuncCB[u32DevId];
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[u32DevId];

    if (pstLdcFuncCB->pfnLdcRest)
    {
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 0x45e, "Dev[%d], pfnLdcRest[%px] ==>\n", u32DevId, pstLdcFuncCB->pfnLdcRest);
        s32Ret = pstLdcFuncCB->pfnLdcRest(pstDevRes->devId);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 0x462, "<==  s32Ret %d\n", s32Ret);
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
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 0x473, "Dev[%d], pfnLdcBarrier[%px] ==>\n", u32DevId, pstLdcFuncCB->pfnLdcBarrier);
        s32Ret = pstLdcFuncCB->pfnLdcBarrier(pstDevRes->devId, pstMHALCMDQ);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 0x477, "<==  s32Ret %d\n", s32Ret);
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
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 0x489, "Dev[%d],chn[%d], pfnLdcNotifyFD[%px] ==>\n", u32DevId, pstChnRes->chnId,
                   pstLdcFuncCB->pfnLdcNotifyFD);
        s32Ret = pstLdcFuncCB->pfnLdcNotifyFD(pstChnRes->devId, pstChnRes->chnId, pstChnOutputTask);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 0x48e, "<==  s32Ret %d\n", s32Ret);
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
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 0x49f, "Dev[%d], pfnLdcStitchBarrier[%px] ==>\n", u32DevId, pstLdcFuncCB->pfnLdcStitchBarrier);
        s32Ret = pstLdcFuncCB->pfnLdcStitchBarrier(pstDevRes->devId, pstMHALCMDQ);
        MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 0x2, 0x4a3, "<==  s32Ret %d\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_VifInputMaskRealtime(MI_U8 u8IspDevId, MI_BOOL bMask)
{
    return g_mi_vif_internal_apis.mi_vif_InputMaskRealtime(u8IspDevId, bMask);
}

MI_S32 MI_ISP_DRVCFG_SetModParamsToSys(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MS_BOOL MVar1;
    int v5;
    MI_S32 v2;
    MI_SYS_BufInfo_t **ppMVar3;
    MI_U32 *pMVar4;
    MI_U32 u32PlaneIdx;
    MI_U32 MVar5;
    MI_U32 v11;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MhalVpeIspCus3AParams_t stCus3AParams;
    MI_SYS_ModParaInfoArray_t stModParaInfo;

    v5 = 0;
    MVar5 = pstChnRes->u32TotalMultiChnNum;
    pMVar4 = &pstPassCommonRes->stPassDbgInfo.u32Dbglev;
    v2 = 0;
    pstSubChnRes = NULL;
    ppMVar3 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        if (*ppMVar3 != NULL)
        {
            CamOsMemset(&stModParaInfo,0,0xe4);
            CamOsMemset(&stCus3AParams,0,0x18);
            stModParaInfo.u8SnrNum = (u8)MVar5;
            for (u32PlaneIdx = 0; u32PlaneIdx != MVar5; u32PlaneIdx = u32PlaneIdx + 1)
            {
                MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,u32PlaneIdx,&pstSubChnRes);
                if (pstSubChnRes->eSensorBindId == E_MHAL_VPE_SENSOR_INVALID)
                {
                    if (-1 < (int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1f))
                        return v2;
                    ISP_DBG_PRINT("[%s]:[%d]not bind vif or invalid sensor!\n", __FUNCTION__, 0x4cf);
                    return v2;
                }
                MVar1 = MHalVpeIspGetCus3AParams(pstSubChnRes->u32MhalDevId,pstSubChnRes->u32MhalChnId,&stCus3AParams);
                if (MVar1 == 0)
                {
                    DBG_ERR(1237, "dev%d chn%d Get Cus3AParam ERR! NeedIspInputCfg: %d, wdmaId: %d \n", pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, (u32)pstSubChnRes->bNeedIspInputCfg, pstSubChnRes->eWdmaId);
                    return v2;
                }
                v11 = pstSubChnRes->u32PlaneIndexShift;
                stModParaInfo.stParaInfos[v11].u32SensorId = pstSubChnRes->eSensorBindId;
                stModParaInfo.stParaInfos[v11].u32IspGain = stCus3AParams.u32IspGain;
                stModParaInfo.stParaInfos[v11].u32Fps = stCus3AParams.u32CurFPS;
                stModParaInfo.stParaInfos[v11].u32IsoGain = stCus3AParams.u32IsoGain;
                stModParaInfo.stParaInfos[v11].u32SensorGain = stCus3AParams.u32SensorGain;
                stModParaInfo.stParaInfos[v11].u32Shutter = stCus3AParams.u32Shutter;
                if ((int)(*pMVar4 << 0x1f) < 0)
                    ISP_DBG_PRINT("[%s]:[%d]wdmaid: %d, senorid: %d, gain[iso: %u isp: %u snr:%u], fps: %u shutter: %u, shift: %d\n", __FUNCTION__, 0x4e0, pstSubChnRes->eWdmaId, pstSubChnRes->eSensorBindId, stCus3AParams.u32IsoGain, stCus3AParams.u32IspGain, stCus3AParams.u32SensorGain, stCus3AParams.u32CurFPS, stCus3AParams.u32Shutter, v11);
            }
            if ((int)(*pMVar4 << 0x1f) < 0)
                ISP_DBG_PRINT("[%s]:[%d]u8SnrNum: %d; portId: %d  u64Pts: %llu\n", __FUNCTION__, 0x4e6, (u32)stModParaInfo.u8SnrNum, v5, (*ppMVar3)->u64Pts);
            v2 = g_mi_sys_internal_apis.mi_sys_PutModParaInfoArray(*ppMVar3,&stModParaInfo);
            if (v2 != 0)
                DBG_ERR(1259, "isp put ModPara ERR! ret: %d\n", v2);
        }
        v5 = v5 + 1;
        ppMVar3 = ppMVar3 + 1;
        if (v5 == 4)
            return v2;
    } while ( 1 );
}

MI_S32 MI_ISP_DRVCFG_GetSensorId(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_U8 *pu8SensorPadId)
{
    MS_BOOL MVar1;
    MhalVpeIspGetSnrPadInfo_t stSnrPadInfo;

    CamOsMemset(&stSnrPadInfo,0,8);
    MI_ISP_TRANS_GetMhalInputMode(pstChnRes->stCustSegAttr.eMode, (u32)pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode, pstPassCommonRes->stInputPortRes[0].eInputPixel,&stSnrPadInfo.eInput);
    stSnrPadInfo.eWdmaId = pstSubChnRes->eWdmaId;
    if (stSnrPadInfo.eInput == E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE)
    {
        _MI_ISP_DRVCFG_GetSensorId(pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo, pstSubChnRes->u32PlaneIndex,pu8SensorPadId);
    }
    else
    {
        DBG_KMSG(1293, "Dev %d mhalchn %d subisp %d MHalVpeIspGetSensorPad eInput:%d, eWdmaId %d\n", pstChnRes->devId, pstSubChnRes->u32MhalChnId, pstSubChnRes->u32SubChnId, stSnrPadInfo.eInput, stSnrPadInfo.eWdmaId);
        MVar1 = MHalVpeIspGetSensorPad(pstSubChnRes->u32MhalDevId,pstSubChnRes->u32MhalChnId,&stSnrPadInfo, pu8SensorPadId);
        if (MVar1 != 1)
        {
            DBG_ERR(1295, "exec function failed\n");
            return -0x5ff87ffd;
        }
        DBG_INFO(1295, "exec function pass\n");
    }
    return 0;
}

#endif
