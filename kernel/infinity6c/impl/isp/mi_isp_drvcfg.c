#ifdef MI_ISP_IMPL_C

static inline MI_S32 _MI_ISP_DRVCFG_GetIrqNum(MI_ISP_DEV DevId, MI_U32 *pu32IrqNum)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(42, MHalVpeIspGetIrqNum(DevId, pu32IrqNum), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    return s32Ret;
}

static inline MI_S32 _MI_ISP_DRVCFG_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, char *szName, void *pUserData)
{
    int ret = 0;

    ret = CamOsIrqRequest(u32IrqNum, pfnIsr, szName, pUserData);

    return ret;
}

static inline MI_S32 _MI_ISP_DRVCFG_EnableIrq(MI_ISP_DEV DevId, MI_U32 u32IrqEnMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(63, MHalVpeIspEnableIrq(DevId, u32IrqEnMode, 1), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    return s32Ret;
}

static inline MI_S32 _MI_ISP_DRVCFG_DisableIrq(MI_ISP_DEV DevId, MI_U32 u32IrqEnMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(72, MHalVpeIspEnableIrq(DevId, u32IrqEnMode, 0), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    return s32Ret;
}

static inline MI_S32 _MI_ISP_DRVCFG_FreeIrq(MI_U32 u32IrqNum, void *pUserData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (u32IrqNum == 0)
    {
        DBG_ERR(82, "free irqnum %d invalid \n", u32IrqNum);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    else
    {
        CamOsIrqFree(u32IrqNum, pUserData);
    }

    return s32Ret;
}

static inline MHalVpeIspExtDmaBufferConfig_t *_MI_ISP_DRVCFG_GetMhalExtDmaConfig(MHalVpeIspProcessConfig_t *pstIspProcessCfg,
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
            DBG_ERR(123, "Toseg %d Invalid \n", eToSeg);
            pstExtDmaCfg = &pstIspProcessCfg->stExtDmaCfg;
            break;
    }

    return pstExtDmaCfg;
}

static inline MI_S32 _MI_ISP_DRVCFG_ProcessInCfg(MHalVpeIspProcessConfig_t *pstIspProcessCfg, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo,
                                                 MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    pstIspProcessCfg->stVidInfo.u32Stride[0] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[0];
    pstIspProcessCfg->stVidInfo.u32Stride[1] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[1];
    pstIspProcessCfg->stVidInfo.u32Stride[2] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[2];
    pstIspProcessCfg->stVidInfo.u64PhyAddr[0] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[0]
                                                + pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32IspInYaddrShift;
    pstIspProcessCfg->stVidInfo.u64PhyAddr[1] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[1]
                                                + pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32IspInCaddrShift;
    pstIspProcessCfg->stVidInfo.u64PhyAddr[2] = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[2];
    pstIspProcessCfg->stVidInfo.u64MetaInfo = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo;
    pstIspProcessCfg->stVidInfo.eMHalCompressMode = (MHalPixelCompressMode_e)pstInputBuffInfo->eCompressMode;
    pstIspProcessCfg->stVidInfo.eCrcMode = pstInputBuffInfo->bCrcCheck ? E_MHAL_CRC_AFTER_FRM : E_MHAL_CRC_OFF;
    MI_ISP_TRANS_PixelFormatToMhal(pstInputBuffInfo->ePixelFormat, &pstIspProcessCfg->stVidInfo.eInDataFmt,
                                   &pstIspProcessCfg->stVidInfo.eInDataPrec);
    pstIspProcessCfg->stVidInfo.eSegStart = pstPassCommonRes->stPassSeg.eFrom;
    pstIspProcessCfg->stVidInfo.eSegEnd = pstPassCommonRes->stPassSeg.eTo;

    MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 159,
               "chn %d subisp %d planeIdx %d pass %d isp input buffer:  u64PhyAddr: %llu_%llu_%llu, u32Stride: %u_%u_%u, u64MetaInfo: %llx, "
               "pixel (%d, %d), compress %d, Crc %d, eSegStart %d, eSegEnd %d\n",
               pstPassCommonRes->chnId, pstSubChnRes->u32SubChnId, pstSubChnRes->u32PlaneIndex, pstPassCommonRes->ePassId,
               pstIspProcessCfg->stVidInfo.u64PhyAddr[0], pstIspProcessCfg->stVidInfo.u64PhyAddr[1], pstIspProcessCfg->stVidInfo.u64PhyAddr[2],
               pstIspProcessCfg->stVidInfo.u32Stride[0], pstIspProcessCfg->stVidInfo.u32Stride[1], pstIspProcessCfg->stVidInfo.u32Stride[2],
               pstIspProcessCfg->stVidInfo.u64MetaInfo, pstIspProcessCfg->stVidInfo.eInDataFmt, pstIspProcessCfg->stVidInfo.eInDataPrec,
               pstIspProcessCfg->stVidInfo.eMHalCompressMode, pstIspProcessCfg->stVidInfo.eCrcMode, pstIspProcessCfg->stVidInfo.eSegStart,
               pstIspProcessCfg->stVidInfo.eSegEnd);

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_DRVCFG_ProcessOutCfg(MHalVpeIspProcessConfig_t *pstIspProcessCfg, MI_ISP_IMPL_ChnRes_t *pstChnRes,
                                                  MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                  mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MHalVpeIspExtDmaBufferConfig_t *pstExtDmaCfg = NULL;
    MHalIspWaitDoneNode_e eWaitNode = E_MHAL_ISP_EVENT_NODE_NONE;
    MI_ISP_IMPL_BuffInfo_t *pstOutputBuffInfo = NULL;

    pstPassCommonRes->eWaitNode = E_MHAL_ISP_EVENT_NODE_NONE;
    pstExtDmaCfg = _MI_ISP_DRVCFG_GetMhalExtDmaConfig(pstIspProcessCfg, pstPassCommonRes->stPassSeg.eTo);

    if (pstOutputTask->pastOutputPortBufInfo[E_MI_ISP_OUTPUTPORT1])
    {
        MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[E_MI_ISP_OUTPUTPORT1];
        MI_SYS_WindowRect_t *pstOutputCropRect = &pstOutputPortRes->stOutPutParam.stCropRect;

        pstOutputBuffInfo = &pstOutputPortRes->stOutputBuffInfo;
        pstExtDmaCfg->bDmaPortEn = TRUE;
        MI_ISP_TRANS_PixelFormatToMhal(pstOutputPortRes->stOutPutParam.ePixelFormat, &pstExtDmaCfg->enFormat, &pstExtDmaCfg->eDataPrec);
        pstExtDmaCfg->stCropInfo.bCropEn = TRUE;
        pstExtDmaCfg->stCropInfo.stCropWin.u16X = pstOutputCropRect->u16X + pstSubChnRes->u32OverlapOffset;
        pstExtDmaCfg->stCropInfo.stCropWin.u16Y = pstOutputCropRect->u16Y;
        pstExtDmaCfg->stCropInfo.stCropWin.u16Width = pstOutputCropRect->u16Width;
        pstExtDmaCfg->stCropInfo.stCropWin.u16Height = pstOutputCropRect->u16Height;
        pstExtDmaCfg->u32Stride[0] = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[0];
        pstExtDmaCfg->u32Stride[1] = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[1];
        pstExtDmaCfg->u32Stride[2] = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[2];
        pstExtDmaCfg->u64PhyAddr[0] = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[0];
        pstExtDmaCfg->u64PhyAddr[1] = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[1];
        pstExtDmaCfg->u64PhyAddr[2] = pstOutputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].phyAddr[2];
        pstExtDmaCfg->u64MetaInfo = pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo;
        pstExtDmaCfg->eCompressMode = (MHalPixelCompressMode_e)pstOutputBuffInfo->eCompressMode;
        pstExtDmaCfg->eCrcMode = pstOutputBuffInfo->bCrcCheck ? E_MHAL_CRC_AFTER_FRM : E_MHAL_CRC_OFF;

        MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x1, 218,
                   "chn %d ePassId %d subisp %d planeIdx %u output port: bcropen %d, crop(%d,%d,%d,%d), bporten %d, pixel (%d, %d), "
                   "phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx , Compress %d, Crc %d\n",
                   pstOutputTask->u32ChnId, pstPassCommonRes->ePassId, pstSubChnRes->u32SubChnId, pstSubChnRes->u32PlaneIndex,
                   pstExtDmaCfg->stCropInfo.bCropEn, pstExtDmaCfg->stCropInfo.stCropWin.u16X, pstExtDmaCfg->stCropInfo.stCropWin.u16Y,
                   pstExtDmaCfg->stCropInfo.stCropWin.u16Width, pstExtDmaCfg->stCropInfo.stCropWin.u16Height, pstExtDmaCfg->bDmaPortEn,
                   pstExtDmaCfg->enFormat, pstExtDmaCfg->eDataPrec, pstExtDmaCfg->u64PhyAddr[0], pstExtDmaCfg->u64PhyAddr[1],
                   pstExtDmaCfg->u32Stride[0], pstExtDmaCfg->u32Stride[1], pstExtDmaCfg->u64MetaInfo, pstExtDmaCfg->eCompressMode,
                   pstExtDmaCfg->eCrcMode);

        MI_ISP_TRANS_PortToWaitDoneNote(E_MI_ISP_OUTPUTPORT1, pstPassCommonRes->stPassSeg.eTo, pstModuleDbgAttr->bSeg1Hdrout, &eWaitNode);
        pstPassCommonRes->eWaitNode |= eWaitNode;
    }
    else
    {
        pstExtDmaCfg->bDmaPortEn = FALSE;
    }

    if (pstOutputTask->pastOutputPortBufInfo[E_MI_ISP_OUTPUTPORT2_IR])
    {
        MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[E_MI_ISP_OUTPUTPORT2_IR];

        pstOutputBuffInfo = &pstOutputPortRes->stOutputBuffInfo;
        pstIspProcessCfg->stIrDmaCfg.bDmaPortEn = TRUE;
        pstIspProcessCfg->stIrDmaCfg.u32Stride[0] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
        pstIspProcessCfg->stIrDmaCfg.u32Stride[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[1];
        pstIspProcessCfg->stIrDmaCfg.u32Stride[2] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[2];
        pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[0] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
        pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1];
        pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[2] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[2];

        MI_ISP_TRANS_PortToWaitDoneNote(E_MI_ISP_OUTPUTPORT2_IR, pstPassCommonRes->stPassSeg.eTo, pstModuleDbgAttr->bSeg1Hdrout, &eWaitNode);
        pstPassCommonRes->eWaitNode |= eWaitNode;

        MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x1, 271,
                   "chn %d pass %d subisp%d ir port: bporten %d, phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx \n",
                   pstOutputTask->u32ChnId, pstPassCommonRes->ePassId, pstSubChnRes->u32SubChnId, pstIspProcessCfg->stIrDmaCfg.bDmaPortEn,
                   pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[0], pstIspProcessCfg->stIrDmaCfg.u64PhyAddr[1],
                   pstIspProcessCfg->stIrDmaCfg.u32Stride[0], pstIspProcessCfg->stIrDmaCfg.u32Stride[1], pstIspProcessCfg->stIrDmaCfg.u64MetaInfo);
    }
    else
    {
        pstIspProcessCfg->stIrDmaCfg.bDmaPortEn = FALSE;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DRVCFG_RequestEnableIrq(MI_ISP_DEV DevId, CamOsIrqHandler pfnIsr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[DevId];

    if (_MI_ISP_DRVCFG_GetIrqNum(DevId, &pstDevRes->stIspIsrAttr.u32IrqNum) != MI_SUCCESS)
    {
        DBG_ERR(294, "dev%d get isp irq num fail \n", pstDevRes->devId);
        return MI_ERR_ISP_NOTREADY;
    }

    if (_MI_ISP_DRVCFG_RequestIrq(pstDevRes->stIspIsrAttr.u32IrqNum, pfnIsr, "ISP-IRQ", pstDevRes) < 0)
    {
        DBG_ERR(301, "isp Fail to request_irq: %d.\n", pstDevRes->stIspIsrAttr.u32IrqNum);
        return MI_ERR_ISP_NOTREADY;
    }

    pstDevRes->stIspIsrAttr.u32IrqEnMode = E_MHAL_ISP_IRQ_WDMA420;
    if (_MI_ISP_DRVCFG_EnableIrq(DevId, pstDevRes->stIspIsrAttr.u32IrqEnMode) != MI_SUCCESS)
    {
        DBG_ERR(309, "isp dev %d, irqmode %d enable fail \n", DevId, pstDevRes->stIspIsrAttr.u32IrqEnMode);
        _MI_ISP_DRVCFG_FreeIrq(pstDevRes->stIspIsrAttr.u32IrqNum, pstDevRes);
        return MI_ERR_ISP_NOTREADY;
    }
    pstDevRes->stIspIsrAttr.bEnIrq = TRUE;

    return s32Ret;
}

inline MI_S32 MI_ISP_DRVCFG_Init(MI_ISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(323, MHalVpeIspInit(DevId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_DisableFreeIrq(MI_ISP_DEV DevId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[DevId];
    MI_S32 s32Ret = MI_SUCCESS;

    if (_MI_ISP_DRVCFG_DisableIrq(DevId, pstDevRes->stIspIsrAttr.u32IrqEnMode) != MI_SUCCESS)
    {
        DBG_ERR(334, "Dev%d disableirq faile \n", DevId);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (_MI_ISP_DRVCFG_FreeIrq(pstDevRes->stIspIsrAttr.u32IrqNum, pstDevRes) != MI_SUCCESS)
    {
        DBG_ERR(340, "Dev%d freeirq faile \n", DevId);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    pstDevRes->stIspIsrAttr.bEnIrq = FALSE;

    return s32Ret;
}

inline MI_S32 MI_ISP_DRVCFG_DeInit(MI_ISP_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(352, MHalVpeIspDeInit(DevId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    return s32Ret;
}

inline MI_S32 MI_ISP_DRVCFG_SetAECrop(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_SYS_WindowRect_t stCropWin)
{
    return MI_SUCCESS;
}

inline MI_S32 MI_ISP_DRVCFG_GetSwitchSensorId(MHalVpeSensorID_e eSnrPadId, MI_U32 u32VifDevId, MI_U32 *pu32ZoomSnrId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHal_SNR_PAD_ID_e eMhalSnrBindId = E_MHAL_SNR_PAD_ID_MAX;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;

    if (pstModuleDbgAttr->u32SnrSwitchType == 0)
    {
        ExecFunc(414, mi_vif_GetSwitchSnrId(u32VifDevId, (MI_VIF_SNRPad_e *)pu32ZoomSnrId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    }
    else if (eSnrPadId != E_MHAL_VPE_SENSOR_INVALID)
    {
        MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(eSnrPadId, &eMhalSnrBindId);
        ExecFunc(421, mi_sensor_GetSwitchSensorId(eMhalSnrBindId, pu32ZoomSnrId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    }

    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_GetSensorMaxFps(MHalVpeSensorID_e eSnrPadId, MI_U32 *pu32MaxFps)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8CurResIdx = 0;
    MHal_SNR_Res_t stCurRes;
    MHal_SNR_PAD_ID_e eMhalSnrBindId = E_MHAL_SNR_PAD_ID_MAX;

    memset(&stCurRes, 0, sizeof(stCurRes));
    MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(eSnrPadId, &eMhalSnrBindId);
    if (eMhalSnrBindId < E_MHAL_SNR_PAD_ID_MAX)
    {
        ExecFunc(447, mi_sensor_GetCurRes(eMhalSnrBindId, &u8CurResIdx, &stCurRes), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
        *pu32MaxFps = stCurRes.max_fps;
    }
    else
    {
        *pu32MaxFps = 30;
    }

    return s32Ret;
}

inline MI_S32 MI_ISP_DRVCFG_SetAck(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstSubChnRes->stMhalIspInputCfg.bForceIspSclAckEnable = pstSubChnRes->bAckEnable;
    ExecFunc(470, MHalVpeIspConfigAckTie1(pstSubChnRes->pIspCtx, pstCmdQInfo, pstSubChnRes->bAckEnable), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_InputCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo,
                              MI_ISP_IMPL_PassInputRes_t *pstInputRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHalPixelFormat_e eMhalPixel = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
    MHalDataPrecision_e eMhalPre = E_MHAL_DATA_PRECISION_MAX;
    MHalVpeIspRotationType_e eMhalIspRotType = E_MHAL_ISP_ROTATION_Off;

    MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stIspChnParam, &eMhalIspRotType);
    pstSubChnRes->stMhalIspRotCfg.enRotType = eMhalIspRotType;
    pstSubChnRes->stMhalIspRotCfg.u32MaxFps = pstSubChnRes->u32MaxFps;
    MI_ISP_PLATFORM_GetRotExtraBufferEn(&pstInputRes->stInputRect, pstSubChnRes->u32MaxFps, (MI_BOOL *)&pstSubChnRes->stMhalIspRotCfg.u32ExtraEn);
    MHalVpeIspRotationConfig(pstSubChnRes->pIspCtx, &pstSubChnRes->stMhalIspRotCfg);

    MI_ISP_TRANS_PixelFormatToMhal(pstInputBuffInfo->ePixelFormat, &eMhalPixel, &eMhalPre);
    pstSubChnRes->stMhalIspInputCfg.ePixelFormat = eMhalPixel;
    pstSubChnRes->stMhalIspInputCfg.eDataPrecision = eMhalPre;
    pstSubChnRes->stMhalIspInputCfg.eCompressMode = E_MHAL_COMPRESS_MODE_NONE;
    pstSubChnRes->stMhalIspInputCfg.u32DmaFbcEnable = pstSubChnRes->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT ? 1 : 0;
    pstSubChnRes->stMhalIspInputCfg.u32RdmaHwStartOffsetX = pstSubChnRes->u16RdmaStartX;
    pstSubChnRes->stMhalIspInputCfg.u32Width = pstInputRes->stInputRect.u16Width + pstSubChnRes->u16RdmaStartX;
    pstSubChnRes->stMhalIspInputCfg.u32Height = pstInputRes->stInputRect.u16Height;
    pstSubChnRes->stMhalIspInputCfg.eHDRMode = (MHalHDRType_e)pstSubChnRes->stIspChnParam.eHDRType;
    pstSubChnRes->stMhalIspInputCfg.u323DNRLevel = pstSubChnRes->stIspChnParam.e3DNRLevel;
    pstSubChnRes->stMhalIspInputCfg.eBindWdma = pstSubChnRes->eWdmaId;
    pstSubChnRes->stMhalIspInputCfg.bForceIspSclAckEnable = pstSubChnRes->bAckEnable;
    pstSubChnRes->stMhalIspInputCfg.tRdmaY2bCfg.bY2bEnable = pstSubChnRes->stIspChnParam.bY2bEnable;
    pstSubChnRes->stMhalIspInputCfg.tRdmaY2bCfg.bDiEnable = pstSubChnRes->bDiEnable;
    MI_ISP_TRANS_GetMhalInputMode(pstChnRes->stCustSegAttr.eMode, pstInputRes->stBindSetting.u32BindMode, pstInputRes->eInputPixel,
                                  &pstSubChnRes->stMhalIspInputCfg.eInput);
    ExecFunc(537, MHalVpeIspInputConfig(pstSubChnRes->pIspCtx, &pstSubChnRes->stMhalIspInputCfg), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    return s32Ret;
}

inline MI_S32 MI_ISP_DRVCFG_NextFramePts(MI_ISP_IMPL_DevRes_t *pstDevRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                         MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHalFrameInfo_t stFrameInfo;

    memset(&stFrameInfo, 0, sizeof(stFrameInfo));
    if (pstInputTask->pastInputPortBufInfo[0] && pstInputTask->pastInputPortBufInfo[0]->u64Pts != (MI_U64)-1)
    {
        stFrameInfo.u64NextPTS = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
    }
    else
    {
        stFrameInfo.u64NextPTS = pstDevRes->stIspIsrAttr.u64FrameDoneTime;
    }

    ExecFunc(560, MHalVpeIspNextFramePTS(pstSubChnRes->pIspCtx, pstMHALCMDQ, &stFrameInfo), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_ProcessCfg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes,
                                MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MHalVpeIspProcessConfig_t stIspProcessCfg;
    MI_ISP_IMPL_PassInputRes_t *pstInputRes = &pstPassCommonRes->stInputPortRes[0];
    MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo = &pstInputRes->stInputBuffInfo;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_U64 u64IspProcessCostTime = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    memset(&stIspProcessCfg, 0, sizeof(stIspProcessCfg));
    _MI_ISP_DRVCFG_ProcessOutCfg(&stIspProcessCfg, pstChnRes, pstSubChnRes, pstPassCommonRes, pstOutputTask, pstInputBuffInfo);

    if (pstInputRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        _MI_ISP_DRVCFG_ProcessInCfg(&stIspProcessCfg, pstInputBuffInfo, pstSubChnRes, pstPassCommonRes);
    }

    if (pstMHALCMDQ)
    {
        MI_U32 u32idleCmdqBuffNum = pstMHALCMDQ->MHAL_CMDQ_CheckBufAvailable(pstMHALCMDQ, 0);

        if (u32idleCmdqBuffNum <= MI_ISP_CMDQ_MIN_IDLE_NUM)
        {
            s32Ret = MI_ERR_ISP_NOMEM;
            DBG_WRN(604, "idle cmdq buffer num %d \n", u32idleCmdqBuffNum);
            return s32Ret;
        }
    }

    {
        MI_U64 u64IspProcessBegTime = 0, u64IspProcessEndTime = 0;

        MI_ISP_GET_TIME_US(u64IspProcessBegTime);
        ExecFunc(612, MHalVpeIspProcess(pstSubChnRes->pIspCtx, pstMHALCMDQ, &stIspProcessCfg), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
        MI_ISP_GET_TIME_US(u64IspProcessEndTime);
        u64IspProcessCostTime = MI_ISP_TIME_DIFF(u64IspProcessEndTime, u64IspProcessBegTime);
        if (pstPassDebugInfo->u64IspProcessMaxTime < u64IspProcessCostTime)
        {
            pstPassDebugInfo->u64IspProcessMaxTime = u64IspProcessCostTime;
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_WaitDone(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes,
                              mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                              MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MHalVpeIspProcWaitDoneInfo_t stIspWaitDoneInfo;

    stIspWaitDoneInfo.eWaitNode = pstPassCommonRes->eWaitNode;
    stIspWaitDoneInfo.eSegStart = pstPassCommonRes->stPassSeg.eFrom;
    stIspWaitDoneInfo.eSegEnd = pstPassCommonRes->stPassSeg.eTo;
    ExecFunc(640, MHalVpeIspProcessWaitDone(pstSubChnRes->pIspCtx, pstMHALCMDQ, &stIspWaitDoneInfo), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x1, 642,
               "dev%d mhalchn %d planeIndex %d MHalVpeIspProcessWaitDone eWaitNode %d, eSegStart %d, eSegEnd %d\n", pstChnRes->devId,
               pstChnRes->chnId, pstSubChnRes->u32PlaneIndex, stIspWaitDoneInfo.eWaitNode, stIspWaitDoneInfo.eSegStart,
               stIspWaitDoneInfo.eSegEnd);

    if (pstMHALCMDQ == NULL)
    {
        if (CamOsConditionTimedWait(&pstDevRes->stIspNoCmdqWaitDone,
                                    (MI_U32)pstInputTask->pInputTaskDrvPrivData != pstDevRes->stIspIsrAttr.u32FrameDoneCnt, 2000)
            == CAM_OS_TIMEOUT)
        {
            DBG_ERR(654, "wait Isp Done timeout\n");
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

    ExecFunc(675, mi_vif_InputMask(u32VifDevId, bMask), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    return s32Ret;
}

inline MI_S32 MI_ISP_DRVCFG_SwitchSensor(MHalVpeSensorID_e eSnrBindId, MI_U32 u32VifDevId, MI_U32 u32ZoomSnrId,
                                         MI_SYS_PixelFormat_e eSensorPixFormat, MI_SYS_WindowSize_t stSensorRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;

    if (pstModuleDbgAttr->u32SnrSwitchType == 0)
    {
        ExecFunc(693, mi_vif_SwitchSnr(u32ZoomSnrId, u32VifDevId, eSensorPixFormat, stSensorRes), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    }
    else
    {
        MHal_SNR_PAD_ID_e eMhalSnrBindId = E_MHAL_SNR_PAD_ID_MAX;

        MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(eSnrBindId, &eMhalSnrBindId);
        ExecFunc(700, mi_vif_InputMask(u32VifDevId, TRUE), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
        ExecFunc(701, mi_sensor_SwitchSensor(eMhalSnrBindId, u32ZoomSnrId), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
        ExecFunc(702, mi_vif_InputMask(u32VifDevId, FALSE), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);
    }

    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_CreateInstance(MI_U32 u32MhalDevId, MI_U32 u32MhalChnId, MI_ISP_ChannelAttr_t *pstChAttr,
                                    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_ChnRes_t *pstSubDevChnRes)
{
    MhalVpeIspCreate_t stISPCreat;
    MhalVpeIspSensorEarlyInitParam_t stMhalVpeIspSensorEarlyInitParam;
    MHalIspAllocPhyMem_t stMhalAlloc;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;

    memset(&stISPCreat, 0, sizeof(stISPCreat));
    memset(&stMhalVpeIspSensorEarlyInitParam, 0, sizeof(stMhalVpeIspSensorEarlyInitParam));
    memset(&stMhalAlloc, 0, sizeof(stMhalAlloc));

    stISPCreat.DevId = u32MhalDevId;
    stISPCreat.eIspCh = u32MhalChnId;
    stISPCreat.eChGroupID = pstSubDevChnRes->eIspChGroup;
    stISPCreat.eChSync3AType = pstChAttr->u32Sync3AType;
    MI_ISP_TRANS_GetMhalInputSensorBind(pstSubDevChnRes->u32SnrFlag, pstSubChnRes->eSensorBindId, &stISPCreat.eSensorBind);
    stMhalAlloc.alloc = MI_ISP_IMPL_MiSysAlloc;
    stMhalAlloc.free = MI_ISP_IMPL_MiSysFree;
    stMhalAlloc.map = MI_ISP_IMPL_MiSysMap;
    stMhalAlloc.unmap = MI_ISP_IMPL_MiSysUnMap;
    stMhalAlloc.flush_cache = MI_ISP_IMPL_MiSysFlashCache;

    if (pstChAttr->stIspCustIqParam.stVersion.u32Size > sizeof(stMhalVpeIspSensorEarlyInitParam.u8Data))
    {
        DBG_ERR(740, "cust iq param size %u over limit \n", pstChAttr->stIspCustIqParam.stVersion.u32Size);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (!MHalVpeCreateIspInstance(&stMhalAlloc, &stISPCreat, &pstSubChnRes->pIspCtx))
    {
        DBG_ERR(746, "MHAL Dev %d, chn %d MHalVpeCreateIspInstance Fail.\n", u32MhalDevId, u32MhalChnId);
        if (pstSubChnRes->pIspCtx)
        {
            MHalVpeDestroyIspInstance(pstSubChnRes->pIspCtx);
            pstSubChnRes->pIspCtx = NULL;
        }
        return MI_ERR_ISP_EXIST;
    }

    if (pstChAttr->stIspCustIqParam.stVersion.u32Size)
    {
        stMhalVpeIspSensorEarlyInitParam.u32Revision = pstChAttr->stIspCustIqParam.stVersion.u32Revision;
        stMhalVpeIspSensorEarlyInitParam.u32Size = pstChAttr->stIspCustIqParam.stVersion.u32Size;
        memcpy(stMhalVpeIspSensorEarlyInitParam.u8Data, pstChAttr->stIspCustIqParam.stVersion.u8Data,
               pstChAttr->stIspCustIqParam.stVersion.u32Size);
        if (!MHalVpeIspSnrEarlyInitParam(pstSubChnRes->pIspCtx, &stMhalVpeIspSensorEarlyInitParam))
        {
            DBG_ERR(763, "MHAL Dev %d, chn %dMHalVpeIspSnrEarlyInitParam Fail.\n", u32MhalDevId, u32MhalChnId);
            MHalVpeDestroyIspInstance(pstSubChnRes->pIspCtx);
            pstSubChnRes->pIspCtx = NULL;
            return MI_ERR_ISP_EXIST;
        }
        pstModuleDbgAttr->u32DefaultDropNum = 0;
    }

    return s32Ret;
}

inline MI_S32 MI_ISP_DRVCFG_DestroyInstance(void *pCtx)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(779, MHalVpeDestroyIspInstance(pCtx), TRUE, MI_ERR_ISP_ILLEGAL_PARAM);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DRVCFG_LdcPrepare(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassInputRes_t *pstInputRes,
                                MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes = &g_stIspModRes;
    MI_U32 u32DevId = pstDevRes->devId;

    if (pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcPrepare)
    {
        s32Ret = pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcPrepare(pstDevRes->devId, pstInputTask->u32ChnId, pstMHALCMDQ, pstInputTask,
                                                                   pstOutputTask, &pstInputRes->stInputRect);
    }

    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcProcess(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes,
                                MI_ISP_IMPL_PassInputRes_t *pstInputRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes = &g_stIspModRes;
    MI_U32 u32DevId = pstDevRes->devId;

    if (pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcProcess)
    {
        mi_isp_LdcChnParam_t stLdcChnParam;

        memset(&stLdcChnParam, 0, sizeof(stLdcChnParam));
        MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stIspChnParam, &stLdcChnParam.eRotType);
        stLdcChnParam.stInputRect = pstInputRes->stInputRect;
        if (pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcProcess(pstDevRes->devId, pstInputTask->u32ChnId, pstMHALCMDQ, pstInputTask, pstOutputTask,
                                                              &stLdcChnParam)
            == E_MI_SYS_TASK_DROP)
        {
            s32Ret = E_MI_SYS_TASK_DROP;
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcReset(MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes = &g_stIspModRes;
    MI_U32 u32DevId = pstDevRes->devId;

    if (pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcRest)
    {
        s32Ret = pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcRest(pstDevRes->devId);
    }

    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcBarrier(MI_ISP_IMPL_DevRes_t *pstDevRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes = &g_stIspModRes;
    MI_U32 u32DevId = pstDevRes->devId;

    if (pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcBarrier)
    {
        s32Ret = pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcBarrier(pstDevRes->devId, pstInputTask->u32ChnId, pstMHALCMDQ, pstInputTask,
                                                                   pstOutputTask);
    }

    return s32Ret;
}

MI_S32 MI_ISP_DRVCFG_LdcNotifyDone(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstChnOutputTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes = &g_stIspModRes;
    MI_U32 u32DevId = pstChnRes->devId;

    if (pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcNotifyFD)
    {
        pstModuleRes->stLdcFuncCB[u32DevId].pfnLdcNotifyFD(pstChnRes->devId, pstChnRes->chnId, pstChnOutputTask);
    }

    return s32Ret;
}

#endif
