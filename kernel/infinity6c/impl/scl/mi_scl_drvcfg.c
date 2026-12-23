#ifdef MI_SCL_IMPL_C

inline MI_S32 MI_SCL_DRVCFG_GetRingLineCnt(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *pu16RingBufHeight)
{
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        *pu16RingBufHeight = 16;
    }
    else
    {
        DBG_ERR(37, "pixel %d no support\n", ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

static inline void _MI_SCL_DRVCFG_CalcSwCropYCShift(MI_SYS_WindowRect_t *pstCropRect, MI_SCL_IMPL_CommonBuffInfo_t *pstBuffInfo,
                                                    MI_U32 *pu32YShift, MI_U32 *pu32CShift, MI_U32 *pu32C1Shift)
{
    MI_U32 *pu32Stride = pstBuffInfo->stPlaneBuffInfo[0].u32Stride;

    if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
        || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32CShift = pu32Stride[1] * (pstCropRect->u16Y / 2) + pstCropRect->u16X;
    }
    else if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32CShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
    }
    else if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
             || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
             || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
             || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X * 2;
        *pu32CShift = 0;
    }
    else if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888
             || pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X * 4;
        *pu32CShift = 0;
    }
    else if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32CShift = pu32Stride[1] * pstCropRect->u16Y + pstCropRect->u16X / 2;
        *pu32C1Shift = pu32Stride[2] * pstCropRect->u16Y + pstCropRect->u16X / 2;
    }
    else if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *pu32YShift = pu32Stride[0] * pstCropRect->u16Y + pstCropRect->u16X;
        *pu32CShift = pu32Stride[1] * (pstCropRect->u16Y / 2) + pstCropRect->u16X / 2;
        *pu32C1Shift = pu32Stride[2] * (pstCropRect->u16Y / 2) + pstCropRect->u16X / 2;
    }
}

static inline int _MI_SCL_DRVCFG_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, char *szName, void *pUserData)
{
    int ret = 0;

    ret = CamOsIrqRequest(u32IrqNum, pfnIsr, szName, pUserData);

    return ret;
}

static inline void _MI_SCL_DRVCFG_FreeIrq(MI_U32 u32IrqNum, void *pUserData)
{
    CamOsIrqFree(u32IrqNum, pUserData);
}

MI_S32 MI_SCL_DRVCFG_RequestEnableIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect, CamOsIrqHandler pfnIsr)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MHalVpeSclIrq_t *pstMhalIrqCfg = &pstSclIsrAttr->stMhalIrqCfg;
    MHalVpeIrqEnableMode_e eIrqMode = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    if (eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_ISP;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_VIF;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_1;
        eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_ROT;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_MAP)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_MAP;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_0;
        eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME1)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_ISP;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_1;
        eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA2)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_RDMA;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_2;
        eIrqMode = E_MHAL_SCL_IRQ_FRAME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else if (eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME1)
    {
        pstMhalIrqCfg->enInputMode = E_MHAL_SCL_INPUT_MODE_VIF;
        pstMhalIrqCfg->enInputDevNum = E_MHAL_SCL_INPUT_DEVICE_1;
        eIrqMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
    }
    else
    {
        DBG_ERR(192, "Source select %d, no support \n", eSrcSelect);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstMhalIrqCfg->enIrqMode = pstDevDbgAttr->u32IrqMode ? pstDevDbgAttr->u32IrqMode : eIrqMode;
    pstMhalIrqCfg->u8En = TRUE;
    pstMhalIrqCfg->enOutputPort = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    if (pstSclIsrAttr->u32IrqNum == 0)
    {
        s32Ret = MHalVpeSclGetIrqNum(&pstSclIsrAttr->u32IrqNum, pstMhalIrqCfg);
        pstSclIsrAttr->devId = pstDevRes->devId;
        if (_MI_SCL_DRVCFG_RequestIrq(pstSclIsrAttr->u32IrqNum, pfnIsr, "SCL-IRQ", pstSclIsrAttr) < 0)
        {
            DBG_ERR(209, "SCL Fail to request_irq: %d.\n", pstSclIsrAttr->u32IrqNum);
        }
    }
    ExecFunc(216, MHalVpeSclEnableIrq(pstMhalIrqCfg), TRUE);

    return s32Ret;
}

MI_S32 MI_SCL_DRVCFG_DisableFreeIrq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MHalVpeSclIrq_t *pstMhalIrqCfg = &pstSclIsrAttr->stMhalIrqCfg;

    pstMhalIrqCfg->u8En = FALSE;
    ExecFunc(232, MHalVpeSclEnableIrq(pstMhalIrqCfg), TRUE);
    _MI_SCL_DRVCFG_FreeIrq(pstSclIsrAttr->u32IrqNum, pstSclIsrAttr);
    pstSclIsrAttr->u32IrqNum = 0;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ChnAttachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[eSrcSelect];
    MHalVpeSclAttach_t stSclAttachCfg;
    MHalVpeSclIrq_t *pstMhalSclIrqRes = &pstSclIsrAttr->stMhalIrqCfg;

    stSclAttachCfg.enInputPortMode = pstMhalSclIrqRes->enInputMode;
    stSclAttachCfg.enInputDevNum = pstMhalSclIrqRes->enInputDevNum;
    stSclAttachCfg.enOutmode = pstChnRes->u32NeedUseHWOutPortMask;
    stSclAttachCfg.stDefaultSize.u16Width = 1280;
    stSclAttachCfg.stDefaultSize.u16Height = 720;
    ExecFunc(258, MHalVpeSclInstanceAttach(pstChnRes->pSclCtx, &stSclAttachCfg), TRUE);
    pstChnRes->bAttach = TRUE;

    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_DRVCFG_ChnDetachScl(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U8 u8PortId = 0;

    if (pstChnRes->bAttach == TRUE)
    {
        ExecFunc(270, MHalVpeSclInstanceDetach(pstChnRes->pSclCtx), TRUE);
        pstChnRes->bAttach = FALSE;
        memset(&pstChnRes->stInputPortRes[0].stMhalSclInputDmaCfg, 0, sizeof(MHalVpeSclDmaConfig_t));
        memset(&pstChnRes->stInputPortRes[0].stMhalSclRotCfg, 0, sizeof(MHalVpeSclRotationConfig_t));
        memset(&pstChnRes->stInputPortRes[0].stMhalSclInputSizeCfg, 0, sizeof(MHalVpeSclPortSizeConfig_t));
        pstChnRes->stInputPortRes[0].stMhalSclInputDmaCfg.enFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
        {
            memset(&pstChnRes->stOutputPortRes[u8PortId].stMhalSclDmaConfig, 0, sizeof(MHalVpeSclDmaConfig_t));
            memset(&pstChnRes->stOutputPortRes[u8PortId].stMhalPreCropCfg, 0, sizeof(MHalVpeSclPreCropConfig_t));
            memset(&pstChnRes->stOutputPortRes[u8PortId].stMhalSclPortMirrorFlipCfg, 0, sizeof(MHalVpeSclPortMirrorFlipConfig_t));
            memset(&pstChnRes->stOutputPortRes[u8PortId].stMhalSclPortSizeCfg, 0, sizeof(MHalVpeSclPortSizeConfig_t));
            pstChnRes->stOutputPortRes[u8PortId].stMhalSclDmaConfig.enFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        }
    }
    else
    {
        DBG_ERR(292, "chn%d, not attach \n", pstChnRes->chnId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ChangeMultiChnSrc(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_CompressMode_e eCompressMode, MI_SYS_Rotate_e eRot)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_SourceSelect_e eSrcSelect = E_MI_SCL_SRC_FROM_RDMA1;
    MHalVpeDmaPort_e eMhalDmaPortId = pstChnRes->stOutputPortRes[0].eMhalDmaPortId;

    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC2 && eRot != E_MI_SYS_ROTATE_NONE)
    {
        DBG_ERR(307, "Dev %d chn %d, can not support rot %d, compress %d, sametime \n", pstChnRes->devId, pstChnRes->chnId,
                pstChnRes->stSclChnParam.eRot, eCompressMode);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (eRot != E_MI_SYS_ROTATE_NONE)
    {
        eSrcSelect = E_MI_SCL_SRC_FROM_RDMA_ROT;
        eMhalDmaPortId = E_MHAL_SCL_OUTPUT_PORTROT;
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC2)
    {
        eSrcSelect = E_MI_SCL_SRC_FROM_RDMA_MAP;
    }
    else
    {
        eSrcSelect = E_MI_SCL_SRC_FROM_RDMA1;
        eMhalDmaPortId = E_MHAL_SCL_OUTPUT_PORT3;
    }

    if (CamOsAtomicRead(&pstChnRes->stAtomTask) != 0)
    {
        DBG_WRN(330, "Dev %d, chn %d, changeSrc atom %d, have buffer no done \n", pstChnRes->devId, pstChnRes->chnId,
                CamOsAtomicRead(&pstChnRes->stAtomTask));
    }
    MI_SCL_DRVCFG_ChnDetachScl(pstChnRes);
    pstChnRes->eSrcSelect = eSrcSelect;
    pstChnRes->stOutputPortRes[0].eMhalDmaPortId = eMhalDmaPortId;
    MI_SCL_DRVCFG_ChnAttachScl(pstChnRes, eSrcSelect);

    return s32Ret;
}

MI_S32 MI_SCL_DRVCFG_InputConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MHalVpeSclCrcMode_e eInputMhalCrcMode = pstInputBuffInfo->bCrcCheck ? E_MHAL_VPE_SCL_CRC_AFTER_FRM : E_MHAL_VPE_SCL_CRC_NONE;
    MI_SCL_IMPL_InputRes_t *pstInputRes = &pstChnRes->stInputPortRes[0];
    MHalVpeWDMAType_e eInputdmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SCL_TRANS_BindModeToDmaType(pstInputRes->stBindSetting.u32BindMode, &pstInputRes->stBindModeInfo, pstInputBuffInfo->eRam, 0,
                                            pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eBufType, &eInputdmaType);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(356, "Dev %d, chn %d, Inport %d, bindmode %d, eRam %d,GetDmaType ERR \n", pstChnRes->devId, pstChnRes->chnId, 0,
                pstInputRes->stBindSetting.u32BindMode, pstInputBuffInfo->eRam);
    }

    if (MI_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect) == TRUE
        && ((MHalPixelFormat_e)pstInputBuffInfo->ePixelFormat != pstInputRes->stMhalSclInputDmaCfg.enFormat
            || (MHalPixelCompressMode_e)pstInputBuffInfo->eCompressMode != pstInputRes->stMhalSclInputDmaCfg.enCompress
            || eInputdmaType != pstInputRes->stMhalSclInputDmaCfg.enWdmaType || eInputMhalCrcMode != pstInputRes->stMhalSclInputDmaCfg.enCrc))
    {
        pstInputRes->stMhalSclInputDmaCfg.enPort = E_MHAL_SCL_INPUT_PORT;
        pstInputRes->stMhalSclInputDmaCfg.enFormat = (MHalPixelFormat_e)pstInputBuffInfo->ePixelFormat;
        pstInputRes->stMhalSclInputDmaCfg.enCompress = (MHalPixelCompressMode_e)pstInputBuffInfo->eCompressMode;
        pstInputRes->stMhalSclInputDmaCfg.enWdmaType = eInputdmaType;
        pstInputRes->stMhalSclInputDmaCfg.enEncDevNum =
            MI_SCL_TRANS_BindModuleDevidToMhalDevId(pstInputRes->stBindModeInfo.u32DevId, pstInputRes->stBindModeInfo.eModId);
        pstInputRes->stMhalSclInputDmaCfg.enCrc = eInputMhalCrcMode;
        if (MHalVpeSclDmaPortConfig(pstChnRes->pSclCtx, &pstInputRes->stMhalSclInputDmaCfg) != TRUE)
        {
            DBG_ERR(384,
                    "dev%d chn %d input MHalVpeSclDmaPortConfig: eCompressMode: %d, ePixelFormat: %d, dmatype %d, enEncDevNum %d, enCrc %d, "
                    "ret fail\n",
                    pstChnRes->devId, pstChnRes->chnId, pstInputRes->stMhalSclInputDmaCfg.enCompress, pstInputRes->stMhalSclInputDmaCfg.enFormat,
                    pstInputRes->stMhalSclInputDmaCfg.enWdmaType, pstInputRes->stMhalSclInputDmaCfg.enEncDevNum,
                    pstInputRes->stMhalSclInputDmaCfg.enCrc);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    if (pstInputRes->stInputRect.u16Width != pstInputRes->stMhalSclInputSizeCfg.u16Width
        || pstInputRes->stInputRect.u16Height != pstInputRes->stMhalSclInputSizeCfg.u16Height)
    {
        pstInputRes->stMhalSclInputSizeCfg.enPort = E_MHAL_SCL_INPUT_PORT;
        pstInputRes->stMhalSclInputSizeCfg.u16Width = pstInputRes->stInputRect.u16Width;
        pstInputRes->stMhalSclInputSizeCfg.u16Height = pstInputRes->stInputRect.u16Height;
        pstInputRes->stMhalSclInputSizeCfg.stCfg.enType = E_MHAL_VPE_SCL_FILTER_AUTO;
        if (MHalVpeSclPortSizeConfig(pstChnRes->pSclCtx, &pstInputRes->stMhalSclInputSizeCfg) != TRUE)
        {
            DBG_ERR(408, "dev%d chn %d MHalVpeSclPortSizeConfig input:  res: %u*%u, filter type: %d ret fail\n", pstChnRes->devId,
                    pstChnRes->chnId, pstInputRes->stMhalSclInputSizeCfg.u16Width, pstInputRes->stMhalSclInputSizeCfg.u16Height,
                    pstInputRes->stMhalSclInputSizeCfg.stCfg.enType);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_OutputAttrConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes,
                                      mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stSclModRes.pstModuleDbgAttr;
    MHalVpeDmaPort_e eMhalPort = pstOutputPortRes->eMhalDmaPortId;
    MI_U32 u32Width = 0, u32Height = 0;
    MI_SCL_PORT portId = pstOutputPortRes->OutputPortId;
    MI_SCL_IMPL_CommonBuffInfo_t *pstCommonBufferInfo = &pstOutputPortRes->stOutputBufferInfo;
    MHalVpeWDMAType_e eWdmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    MI_SCL_IMPL_InputRes_t *pstInputRes = &pstChnRes->stInputPortRes[0];
    MHalVpeSclCrcMode_e eOutputMhalCrcMode = E_MHAL_VPE_SCL_CRC_NONE;
    MHalPixelFormat_e eOutputMhalPixel = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
    MHalVpeSclDmaConfig_t *pstMhalSclDmaConfig = &pstOutputPortRes->stMhalSclDmaConfig;
    MHalVpeSclPreCropConfig_t *pstMhalPreCropCfg = &pstOutputPortRes->stMhalPreCropCfg;
    MHalVpeSclPortSizeConfig_t *pstMhalSclPortSizeCfg = &pstOutputPortRes->stMhalSclPortSizeCfg;
    MHalVpeSclPortMirrorFlipConfig_t *pstMhalSclPortMirrorFlipCfg = &pstOutputPortRes->stMhalSclPortMirrorFlipCfg;
    MI_SCL_IMPL_ByteWriteInfo_t *pByteWriteInfo = &pstOutputPortRes->stByteWriteInfo;

    u32Width = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width;
    u32Height = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height;
    if (pstOutputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING && !pstModuleDbgAttr->bEnableMultiRing)
    {
        u32Height = pstCommonBufferInfo->u16RingBufRealTotalHeight;
    }

    s32Ret = MI_SCL_TRANS_BindModeToDmaType(pstOutputPortRes->stBindSetting.u32BindMode, &pstOutputPortRes->stBindModeInfo, pstOutputTask->eRam,
                                            pstOutputTask->au32LowLatenyParam[portId], pstCommonBufferInfo->ePhylayoutType,
                                            E_MI_SYS_BUFDATA_FRAME, &eWdmaType);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(488, "Dev%d, chn%d, outport%d, bindmode %d, eRAM %d, lowlatency %d, get dmatype err \n", pstChnRes->devId,
                pstOutputTask->u32ChnId, portId, pstOutputPortRes->stBindSetting.u32BindMode, pstOutputTask->eRam,
                pstOutputTask->au32LowLatenyParam[portId]);
    }

    eOutputMhalCrcMode = pstCommonBufferInfo->bCrcCheck ? E_MHAL_VPE_SCL_CRC_AFTER_FRM : E_MHAL_VPE_SCL_CRC_NONE;
    MI_SCL_TRANS_MIPixelToMHal(pstOutputPortRes, pstCommonBufferInfo->ePixelFormat, &eOutputMhalPixel);
    if (pstMhalSclDmaConfig->enFormat != eOutputMhalPixel || pstMhalSclDmaConfig->enWdmaType != eWdmaType
        || pstMhalSclDmaConfig->u16MatchLine != pstOutputTask->au32LowLatenyParam[portId]
        || pstMhalSclDmaConfig->enCompress != (MHalPixelCompressMode_e)pstCommonBufferInfo->eCompressMode
        || pstMhalSclDmaConfig->enCrc != eOutputMhalCrcMode)
    {
        if (pstOutputTask->au32LowLatenyParam[portId] > u32Height)
        {
            DBG_ERR(505, "port%d MatchLine is %d >  height %d\n", portId, pstOutputTask->au32LowLatenyParam[portId], u32Height);
            return MI_SUCCESS;
        }
        pstMhalSclDmaConfig->u16MatchLine = pstOutputTask->au32LowLatenyParam[portId];
        pstMhalSclDmaConfig->enPort = eMhalPort;
        pstMhalSclDmaConfig->enWdmaType = eWdmaType;
        pstMhalSclDmaConfig->enCompress = (MHalPixelCompressMode_e)pstCommonBufferInfo->eCompressMode;
        pstMhalSclDmaConfig->enCrc = eOutputMhalCrcMode;
        if (pstOutputPortRes->bEnableTileMode == TRUE && pstCommonBufferInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            pstMhalSclDmaConfig->enFormat = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE;
        }
        else
        {
            pstMhalSclDmaConfig->enFormat = (MHalPixelFormat_e)pstCommonBufferInfo->ePixelFormat;
        }
        pstMhalSclDmaConfig->enEncDevNum =
            MI_SCL_TRANS_BindModuleDevidToMhalDevId(pstOutputPortRes->stBindModeInfo.u32DevId, pstOutputPortRes->stBindModeInfo.eModId);
        if (MHalVpeSclDmaPortConfig(pstChnRes->pSclCtx, pstMhalSclDmaConfig) != TRUE)
        {
            DBG_ERR(535, "Ch: %d sclport %d set SclDmaPortConfig fail.\n", pstChnRes->chnId, eMhalPort);
        }
    }

    if (pstMhalSclPortSizeCfg->u16Width != u32Width || pstMhalSclPortSizeCfg->u16Height != u32Height
        || pstMhalSclPortSizeCfg->u16HStart != pByteWriteInfo->u16PixelOffset || pstMhalSclPortSizeCfg->bByteWriteEn != pByteWriteInfo->u8Enable
        || pstMhalSclPortSizeCfg->stCfg.enType != pstOutputPortRes->eMhalFilterType)
    {
        pstMhalSclPortSizeCfg->enPort = eMhalPort;
        pstMhalSclPortSizeCfg->u16Width = u32Width;
        pstMhalSclPortSizeCfg->u16Height = u32Height;
        pstMhalSclPortSizeCfg->u16HStart = pByteWriteInfo->u16PixelOffset;
        pstMhalSclPortSizeCfg->bByteWriteEn = pByteWriteInfo->u8Enable;
        pstMhalSclPortSizeCfg->stCfg.enType = pstOutputPortRes->eMhalFilterType;
        ExecFunc(557, MHalVpeSclPortSizeConfig(pstChnRes->pSclCtx, pstMhalSclPortSizeCfg), TRUE);
    }

    if (eMhalPort != E_MHAL_SCL_OUTPUT_PORTROT
        && (pstMhalPreCropCfg->stCropInfo.stCropWin.u16X != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16X
            || pstMhalPreCropCfg->stCropInfo.stCropWin.u16Y != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Y
            || pstMhalPreCropCfg->stCropInfo.stCropWin.u16Width != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Width
            || pstMhalPreCropCfg->stCropInfo.stCropWin.u16Height != pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Height
            || pstMhalPreCropCfg->stCropInfo.bCropEn == FALSE))
    {
        pstMhalPreCropCfg->enPort = eMhalPort;
        pstMhalPreCropCfg->stCropInfo.bCropEn = TRUE;
        pstMhalPreCropCfg->stCropInfo.stCropWin.u16X = pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16X;
        pstMhalPreCropCfg->stCropInfo.stCropWin.u16Y = pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Y;
        pstMhalPreCropCfg->stCropInfo.stCropWin.u16Width = pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Width;
        pstMhalPreCropCfg->stCropInfo.stCropWin.u16Height = pstOutputPortRes->stOutPutParam.stSCLOutCropRect.u16Height;
        ExecFunc(579, MHalVpeSclPreCropConfig(pstChnRes->pSclCtx, pstMhalPreCropCfg), TRUE);
    }

    if (pstMhalSclPortMirrorFlipCfg->bMirror != pstOutputPortRes->stOutPutParam.bMirror
        || pstMhalSclPortMirrorFlipCfg->bFlip != pstOutputPortRes->stOutPutParam.bFlip)
    {
        pstMhalSclPortMirrorFlipCfg->enOutPort = eMhalPort;
        pstMhalSclPortMirrorFlipCfg->bMirror = pstOutputPortRes->stOutPutParam.bMirror;
        pstMhalSclPortMirrorFlipCfg->bFlip = pstOutputPortRes->stOutPutParam.bFlip;
        ExecFunc(592, MHalVpeSclPortMirrorFlipConfig(pstChnRes->pSclCtx, pstMhalSclPortMirrorFlipCfg), TRUE);
    }

    if (pstMhalPreCropCfg->stCropInfo.bCropEn == TRUE)
    {
        pstOutputPortRes->stHVSPInSize.u16Width = pstMhalPreCropCfg->stCropInfo.stCropWin.u16Width;
        pstOutputPortRes->stHVSPInSize.u16Height = pstMhalPreCropCfg->stCropInfo.stCropWin.u16Height;
    }
    else
    {
        pstOutputPortRes->stHVSPInSize.u16Width = pstInputRes->stMhalSclInputSizeCfg.u16Width;
        pstOutputPortRes->stHVSPInSize.u16Height = pstInputRes->stMhalSclInputSizeCfg.u16Height;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_InputBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_InputRes_t *pstInputRes = &pstChnRes->stInputPortRes[0];

    if (MI_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect) == TRUE && pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_MAP)
    {
        MHalVpeSclOutputPortBufferConfig_t *pstMhalInputCfg = &pstChnRes->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT];
        MI_U32 u32YaddrShift = 0, u32CaddrShift = 0, u32CaddrShift1 = 0;

        if (pstInputRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            _MI_SCL_DRVCFG_CalcSwCropYCShift(&pstInputRes->stInputRect, pstInputBuffInfo, &u32YaddrShift, &u32CaddrShift, &u32CaddrShift1);
        }
        else if (pstInputRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pstMhalInputCfg->stBufferInfo.u16RingBufHeight = pstInputBuffInfo->u32BufSize / pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
        }
        else
        {
            DBG_ERR(679, "Dev %d, chnId %d, SrcSelect %d  bindmode %d, nosupport \n", pstChnRes->devId, pstChnRes->chnId,
                    pstChnRes->eSrcSelect, pstInputRes->stBindSetting.u32BindMode);
        }

        pstMhalInputCfg->bEn = TRUE;
        pstMhalInputCfg->stBufferInfo.u64PhyAddr[0] = pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[0] + u32YaddrShift;
        pstMhalInputCfg->stBufferInfo.u64PhyAddr[1] = pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[1] + u32CaddrShift;
        pstMhalInputCfg->stBufferInfo.u64PhyAddr[2] = pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[2] + u32CaddrShift1;
        pstMhalInputCfg->stBufferInfo.u32Stride[0] = pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
        pstMhalInputCfg->stBufferInfo.u32Stride[1] = pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[1];
        pstMhalInputCfg->stBufferInfo.u32Stride[2] = pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[2];
    }

    return s32Ret;
}

MI_S32 MI_SCL_DRVCFG_RgnProcess(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ)
{
    MI_SCL_PORT portId = 0;
    MI_SCL_IMPL_DevRes_t *pstCurDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[portId] != NULL && !pstOutputTask->bRewindOutputPortBuf[portId])
        {
            MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[portId];
            mi_rgn_ProcessCmdInfo_t stRgnCmd;
            mi_rgn_PathContext_t stRgnCtx;

            memset(&stRgnCmd, 0, sizeof(mi_rgn_ProcessCmdInfo_t));
            stRgnCmd.stChnPortAttr.bEnable = TRUE;
            stRgnCmd.stChnPortAttr.stScreenSize.u32Width = pstOutputPortRes->stMhalSclPortSizeCfg.u16Width;
            stRgnCmd.stChnPortAttr.stScreenSize.u32Height = pstOutputPortRes->stMhalSclPortSizeCfg.u16Height;
            stRgnCmd.stChnPortAttr.stWindowSize.u32Width = stRgnCmd.stChnPortAttr.stScreenSize.u32Width;
            stRgnCmd.stChnPortAttr.stWindowSize.u32Height = stRgnCmd.stChnPortAttr.stScreenSize.u32Height;
            MI_SCL_TRANS_MhalDmaPortToRgnSclId(pstOutputPortRes->eMhalDmaPortId, &stRgnCmd.stChnPortAttr.s32ProcessSourceId);
            stRgnCmd.stChnPort.eModId = E_MI_MODULE_ID_SCL;
            stRgnCmd.stChnPort.s32DevId = pstCurDevRes->mainDevId;
            stRgnCmd.stChnPort.s32ChnId = pstChnRes->chnId;
            stRgnCmd.stChnPort.s32PortId = portId;
            if (mi_rgn_Online(&stRgnCmd.stChnPort, E_MI_RGN_SRC_TYPE_SCL, stRgnCmd.stChnPortAttr.s32ProcessSourceId, pstMHALCMDQ) != MI_SUCCESS)
            {
                DBG_ERR(736, " mi_rgn_Online failed.\n");
            }
            memset(&stRgnCtx, 0, sizeof(mi_rgn_PathContext_t));
            stRgnCtx.pTask = pstOutputTask;
            if (mi_rgn_Process(&stRgnCmd, pstMHALCMDQ, &stRgnCtx) != MI_SUCCESS)
            {
                DBG_ERR(743, "mi_rgn_VpeProcess failed.\n");
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RgnBarrier(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ)
{
    MI_U8 u8PortId = 0;
    MI_RGN_ChnPort_t stRgnChnPort;
    MI_S32 s32ProcessSourceId = 0;
    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = NULL;
    MI_SCL_IMPL_DevRes_t *pstCurDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] != NULL && !pstOutputTask->bRewindOutputPortBuf[u8PortId])
        {
            pstOutputPortRes = &pstChnRes->stOutputPortRes[u8PortId];
            stRgnChnPort.eModId = E_MI_MODULE_ID_SCL;
            stRgnChnPort.s32DevId = pstCurDevRes->mainDevId;
            stRgnChnPort.s32ChnId = pstOutputTask->u32ChnId;
            stRgnChnPort.s32PortId = u8PortId;
            MI_SCL_TRANS_MhalDmaPortToRgnSclId(pstOutputPortRes->eMhalDmaPortId, &s32ProcessSourceId);
            if (mi_rgn_Offline(&stRgnChnPort, E_MI_RGN_SRC_TYPE_SCL, s32ProcessSourceId, pstMHALCMDQ) != MI_SUCCESS)
            {
                DBG_ERR(778, " mi_rgn_Offline failed.\n");
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_RgnNotifyDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8 u8PortId = 0;
    MI_RGN_ChnPort_t stRgnChnPort;
    mi_rgn_PathContext_t stRgnCtx;
    MI_SCL_IMPL_DevRes_t *pstCurDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] != NULL && !pstOutputTask->bRewindOutputPortBuf[u8PortId])
        {
            stRgnChnPort.eModId = E_MI_MODULE_ID_SCL;
            stRgnChnPort.s32DevId = pstCurDevRes->mainDevId;
            stRgnChnPort.s32ChnId = pstOutputTask->u32ChnId;
            stRgnChnPort.s32PortId = u8PortId;
            memset(&stRgnCtx, 0, sizeof(mi_rgn_PathContext_t));
            stRgnCtx.pTask = pstOutputTask;
            if (mi_rgn_NotifyFrameDone(&stRgnChnPort, &stRgnCtx) != MI_SUCCESS)
            {
                DBG_ERR(813, " mi_rgn_NotifyFenceDone failed.\n");
            }
        }
    }

    return MI_SUCCESS;
}

static inline void _MI_SCL_DRVCFG_SetProcessHandShakeCfg(MHalVideoBufferInfo_t *pVideoBufIno, MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBuffInfo,
                                                         u16 u16FrameIdx, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_PlaneBuffInfo_t *pstPlaneBuffInfo = &pstOutputBuffInfo->stPlaneBuffInfo[0];
    MI_U32 u32YBufferSize = pstPlaneBuffInfo->phyAddr[1] - pstPlaneBuffInfo->phyAddr[0];
    MI_U32 u32UVBufferSize = pstOutputBuffInfo->u32BufSize - u32YBufferSize;

    pVideoBufIno->u16FrameIdx = u16FrameIdx;
    pVideoBufIno->u16RingBufHeight = pstOutputBuffInfo->stBufferRect.u16Height;
    pVideoBufIno->u16RingBufStartLine = pstOutputBuffInfo->u16RingBufStartLine;
    pVideoBufIno->u64PhyRingStartAddr[0] = pstPlaneBuffInfo->phyAddr[0];
    pVideoBufIno->u64PhyEndAddr[0] = pstPlaneBuffInfo->phyAddr[0] + u32YBufferSize;
    pVideoBufIno->u64PhyRingStartAddr[1] = pstPlaneBuffInfo->phyAddr[1];
    pVideoBufIno->u64PhyEndAddr[1] = pstPlaneBuffInfo->phyAddr[1] + u32UVBufferSize;
    pVideoBufIno->u16ChnIdx = pstChnRes->chnId;
    pVideoBufIno->u64HeaderBaseAddr[0] = pstOutputBuffInfo->phyFbcTableAddr[0];
    pVideoBufIno->u64HeaderBaseAddr[1] = pstOutputBuffInfo->phyFbcTableAddr[1];
    pVideoBufIno->u64HeaderBaseAddr[2] = 0;
    pVideoBufIno->u64HeaderSize[0] = pstOutputBuffInfo->u32FbcTableSize[0];
    pVideoBufIno->u64HeaderSize[1] = pstOutputBuffInfo->u32FbcTableSize[1];
    pVideoBufIno->u64HeaderSize[2] = 0;
}

MI_S32 MI_SCL_DRVCFG_OutputBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_PORT portId = 0;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[portId];
        MI_U8 u8SclId = pstOutputPortRes->eMhalDmaPortId;
        MI_U32 u32FrameIndex = 0;
        MI_U16 u16RingBufHeight = 0;

        if (pstOutputTask->pastOutputPortBufInfo[portId] != NULL && !pstOutputTask->bRewindOutputPortBuf[portId])
        {
            MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBuffInfo = &pstOutputPortRes->stOutputBufferInfo;

            pstChnRes->bUseDMA = TRUE;
            MI_SCL_BUGON(1036, u8SclId >= E_MHAL_SCL_PORT_MAX);
            MI_SCL_PLATFORM_GetFrameIndex(pstOutputPortRes->stMhalSclDmaConfig.enWdmaType,
                                          pstOutputTask->pastOutputPortBufInfo[portId]->u32SequenceNumber, &u32FrameIndex);
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].bEn = TRUE;
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16FrameIdx = u32FrameIndex;
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[0] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[1];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u32Stride[2] = pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[2];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[0] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1];
            pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u64PhyAddr[2] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[2];
            if (pstOutputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                MI_SCL_DRVCFG_GetRingLineCnt(pstOutputBuffInfo->ePixelFormat, &u16RingBufHeight);
                pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16RingBufHeight = u16RingBufHeight;
                if (pstOutputTask->eRam == E_MI_SYS_NONE)
                {
                    DBG_ERR(1063, "scl %d, realtime mode not sram addr \n", portId);
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].bEn = FALSE;
                }
            }
            else
            {
                if (pstOutputPortRes->stMhalSclDmaConfig.enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
                {
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16RingBufStartLine = 0;
                    pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo.u16RingBufHeight = pstOutputBuffInfo->stBufferRect.u16Height;
                }
                _MI_SCL_DRVCFG_SetProcessHandShakeCfg(&pstChnRes->pstSclOutBuffConfig->stCfg[u8SclId].stBufferInfo, pstOutputBuffInfo,
                                                      u32FrameIndex, pstChnRes);
            }
        }
        else if (!pstOutputPortRes->bEnable && pstOutputPortRes->stMhalPreCropCfg.stCropInfo.bCropEn == TRUE)
        {
            pstOutputPortRes->stMhalPreCropCfg.stCropInfo.bCropEn = FALSE;
            ExecFunc(1097, MHalVpeSclPreCropConfig(pstChnRes->pSclCtx, &pstOutputPortRes->stMhalPreCropCfg), TRUE);
        }
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_DRVCFG_SetDevSquenceNumber(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_DRVCFG_SendMsg(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, MHalVpeSclMessageType_e eMsgType)
{
    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_DRVCFG_WaitDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ)
{
    ExecFunc(1173, MHalVpeSclSetWaitDone(pstChnRes->pSclCtx, pstMHALCMDQ, E_MHAL_VPE_WAITDONE_DMADONE), TRUE);

    return MI_SUCCESS;
}

MI_U16 MI_SCL_DRVCFG_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value = 0;

    cmdinf->MHAL_CMDQ_ReadDummyRegCmdq(cmdinf, &u16Value);

    return u16Value;
}

MI_S32 MI_SCL_DRVCFG_GetActiveBuff(MHalVpeSclOutputBufferConfig_t *pstSclOutBuffConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;

    ExecFunc(1189, MHalVpeSclGetActiveBuf(pstSclOutBuffConfig), TRUE);

    return s32Ret;
}

MI_S32 MI_SCL_DRVCFG_ResetDev(MI_SCL_IMPL_DevRes_t *pstDevRes, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ)
{
    MI_SCL_CHANNEL u32ChnId = 0;
    MI_SCL_IMPL_SourceSelect_e eSrcSelect = E_MI_SCL_SRC_FROM_INVALID;

    for (u32ChnId = 0; u32ChnId < MI_SCL_CHN_MAX_NUM; u32ChnId++)
    {
        MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[u32ChnId];

        if (pstChnRes != NULL && pstChnRes->pSclCtx != NULL && pstChnRes->eSrcSelect != eSrcSelect)
        {
            DBG_WRN(1236, "Dev%d srcselect %d reset\n", pstDevRes->devId, pstChnRes->eSrcSelect);
            if (pstMHALCMDQ != NULL)
            {
                pstMHALCMDQ->MHAL_CMDQ_CmdqResetEngine(pstMHALCMDQ);
            }
            ExecFunc(1242, MHalVpeSclReset(pstChnRes->pSclCtx), TRUE);
            eSrcSelect = pstChnRes->eSrcSelect;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_GetQpHistogram(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_PORT portId)
{
    MI_U32 u32Histogram = 0;
    MI_U32 u32QPHsize = 0, u32QPVsize = 0;
    MI_U32 u32DestSize = 0;
    MI_SCL_IMPL_OutputRes_t *pstSclPortRes = &pstChnRes->stOutputPortRes[portId];

    MHalVpeSclGetQpHistogram(pstChnRes->pSclCtx, pstSclPortRes->eMhalDmaPortId, &u32Histogram);
    u32QPHsize = pstSclPortRes->stHVSPInSize.u16Width * pstSclPortRes->stHVSPInSize.u16Height;
    if (pstSclPortRes->stMhalSclPortSizeCfg.u16Height < pstSclPortRes->stHVSPInSize.u16Height)
    {
        u32QPVsize = (pstSclPortRes->stMhalSclPortSizeCfg.u16Height - 1) * pstSclPortRes->stMhalSclPortSizeCfg.u16Width;
    }
    else
    {
        u32QPVsize = (pstSclPortRes->stHVSPInSize.u16Height - 1) * pstSclPortRes->stMhalSclPortSizeCfg.u16Width;
    }
    u32DestSize = u32QPHsize + u32QPVsize;
    if (u32DestSize == 0)
    {
        DBG_ERR(1282, "SclId %d, HVSP In (%dx%d), out (%dx%d), QPH %d, QPV %d, destsize ==0\n", pstSclPortRes->eMhalDmaPortId,
                pstSclPortRes->stHVSPInSize.u16Width, pstSclPortRes->stHVSPInSize.u16Height, pstSclPortRes->stMhalSclPortSizeCfg.u16Width,
                pstSclPortRes->stMhalSclPortSizeCfg.u16Height, u32QPHsize, u32QPVsize);
    }
    else
    {
        pstSclPortRes->u32LastQpHistogram = pstSclPortRes->u32QpHistogram;
        pstSclPortRes->u32QpHistogram = div_u64((MI_U64)u32Histogram << 10, u32DestSize);
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_DRVCFG_GetCMDQ(MI_SCL_DEV SubDevId, MI_BOOL bUseCmdq, MI_U32 u32CmdqBufSize, MI_S32 *ps32CmdqId, MHAL_CMDQ_CmdqInterface_t **pstCmdqInfo)
{
    *ps32CmdqId = 0;
    *pstCmdqInfo = NULL;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_ReleaseCMDQ(MI_S32 s32CmdqId)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DRVCFG_UpdateAndKickOffPriCmdq(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_U16 u16TaskFence)
{
    return MI_SUCCESS;
}

inline MI_U16 MI_SCL_DRVCFG_CalcLcm(MI_U16 value1, MI_U16 value2)
{
    MI_U32 r, num1, num2;

    if (value1 == value2)
    {
        return value1;
    }
    if (value1 == 0)
    {
        return value2;
    }
    if (value2 == 0)
    {
        return value1;
    }

    num1 = MAX(value1, value2);
    num2 = MIN(value1, value2);
    while ((r = num1 % num2) != 0)
    {
        num1 = num2;
        num2 = r;
    }

    return CamOsMathDivU64((MI_U64)value1 * value2, num2, NULL);
}

#endif
