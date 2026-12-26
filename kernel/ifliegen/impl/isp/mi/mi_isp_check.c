extern MI_ISP_IMPL_ModuleRes_t g_stIspModRes;

MI_S32 MI_ISP_CHECK_OutputSizeValid(MI_ISP_OutPortParam_t *pstOutPortParam);
MI_ISP_IMPL_PassCommonRes_t * MI_ISP_PASS_GetPassCommonRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId);

ISP_HwCapability_t g_stIspHwCap;

MI_BOOL MI_ISP_CHECK_InputYuvPixel(MI_SYS_PixelFormat_e eSysPixelFormat)
{
    return g_stIspHwCap.ops.check_input_yuv_format(eSysPixelFormat);
}

MI_S32 MI_ISP_CHECK_ChnParamValid(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret;

    s32Ret = 0;
    if (pstChnParam->eHDRType != E_MI_ISP_HDR_TYPE_OFF)
    {
        if (g_stIspHwCap.hdrCap)
        {
            s32Ret = 0;
        }
        else
        {
            s32Ret = MI_ERR_ISP_UNEXIST;
            DBG_ERR(40, "dev %d, chn %d, hw not support hdr\n", DevId, ChnId);
        }
        if (!g_stIspHwCap.ops.check_hdr(pstChnParam->eHDRType, pstChnParam->eHDRFusionType, pstChnParam->u16HDRExposureMask))
        {
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            DBG_ERR(49, "dev %d, chn %d, hdr type:%d or fusion:%d or mask:%d invalid\n", DevId, ChnId, pstChnParam->eHDRType, pstChnParam->eHDRFusionType, pstChnParam->u16HDRExposureMask);
        }
    }
    if (pstChnParam->eRot != E_MI_SYS_ROTATE_NONE)
    {
        if (!g_stIspHwCap.rotCap)
        {
            s32Ret = MI_ERR_ISP_UNEXIST;
            DBG_ERR(59, "dev %d, chn %d, hw not support rot\n", DevId, ChnId);
        }
        if (!g_stIspHwCap.ops.check_rot(pstChnParam->eRot))
        {
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            DBG_ERR(65, "dev %d, chn %d, rot:%d invalid\n", DevId, ChnId, pstChnParam->eRot);
        }
    }
    if (pstChnParam->bFlip == 1 && !g_stIspHwCap.flipCap)
    {
        s32Ret = MI_ERR_ISP_UNEXIST;
        DBG_ERR(72, "dev %d, chn %d, hw not support flip\n", DevId, ChnId);
    }
    if (pstChnParam->bMirror == 1 && !g_stIspHwCap.mirrCap)
    {
        s32Ret = MI_ERR_ISP_UNEXIST;
        DBG_ERR(78, "dev %d, chn %d, hw not support mirror\n", DevId, ChnId);
    }
    if (pstChnParam->e3DNRLevel != E_MI_ISP_3DNR_LEVEL_OFF && g_stIspHwCap.dnrMaxLevel < pstChnParam->e3DNRLevel)
    {
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        DBG_ERR(84, "dev %d, chn %d, dnr level:%d greater than hw:%d\n", DevId, ChnId, pstChnParam->e3DNRLevel, g_stIspHwCap.dnrMaxLevel);
    }
    if (pstChnParam->bLdcEnable == 1 && !g_stIspHwCap.ldcCap)
    {
        s32Ret = MI_ERR_ISP_UNEXIST;
        DBG_ERR(91, "dev %d, chn %d, hw not support inside ldc\n", DevId, ChnId);
    }
    if (pstChnParam->bY2bEnable == 1 && !g_stIspHwCap.y2bCap)
    {
        s32Ret = MI_ERR_ISP_UNEXIST;
        DBG_ERR(97, "dev %d, chn %d, hw not support yuv2bayer\n", DevId, ChnId);
    }
    return s32Ret;
}

static MI_BOOL _MI_ISP_CHECK_IsChnCreated(MI_ISP_CHANNEL ChnId)
{
    MI_ISP_IMPL_ChnRes_t *pChnRes;

    if (ChnId >= 4)
    {
        return 0;
    }
    pChnRes = g_stIspModRes.stDevRes[0].pstChnRes[ChnId];
    return pChnRes != NULL && pChnRes->bCreate == 1;
}

MI_S32 MI_ISP_CHECK_DevChnCreate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    if (g_stIspModRes.stDevRes[0].bCreate != 1 || DevId != 0 || g_stIspModRes.stDevRes[0].mainDevId != 0)
    {
        DBG_ERR(109, "devId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (!_MI_ISP_CHECK_IsChnCreated(ChnId))
    {
        DBG_ERR(116, "dev %d chnid %d, not created \n", 0, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    return 0;
}

MI_S32 MI_ISP_CHECK_SubDevChnCreate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    if (DevId != 0 || g_stIspModRes.stDevRes[0].bCreate != 1)
    {
        DBG_ERR(131, "devId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (!_MI_ISP_CHECK_IsChnCreated(ChnId))
    {
        DBG_ERR(138, "dev %d chnid %d, not created \n", 0, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    return 0;
}

MI_S32 MI_ISP_CHECK_DevChnCreateOutputPortSupport(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId)
{
    if (DevId != 0 || g_stIspModRes.stDevRes[0].bCreate != 1)
    {
        DBG_ERR(153, "devId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (!_MI_ISP_CHECK_IsChnCreated(ChnId))
    {
        DBG_ERR(160, "dev %d chnid %d, not created \n", 0, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (portId >= 2)
    {
        DBG_ERR(167, "dev %d chnid %d, port %d no support \n", 0, ChnId, portId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    return 0;
}

MI_S32 MI_ISP_CHECK_DevAttr(MI_ISP_DEV devId, MI_ISP_DevAttr_t *pstDevAttr)
{

    if (devId != 0)
    {
        DBG_ERR(183, "devId %d, no support \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (!(pstDevAttr->u32DevStitchMask & 1))
    {
        CamOsPrintf("dev%d, stitchmask %d err use equal devid \n", 0, pstDevAttr->u32DevStitchMask);
        pstDevAttr->u32DevStitchMask = 1;
    }
    if (g_stIspModRes.stDevRes[0].bCreate != 1)
    {
        return 0;
    }
    if (g_stIspModRes.stDevRes[0].mainDevId == 0)
    {
        CamOsPrintf("MI_ISP Dev%d have Create\n", 0);
        return MI_ERR_ISP_EXIST;
    }
    DBG_ERR(200, "Dev %d, main dev id %u error\n", g_stIspModRes.stDevRes[0].mainDevId, 0);
    return MI_ERR_ISP_ILLEGAL_PARAM;
}

MI_S32 MI_ISP_CHECK_ChnAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    if (g_stIspModRes.stDevRes[0].bCreate != 1 || g_stIspModRes.stDevRes[0].mainDevId != 0 || devId != 0)
    {
        DBG_ERR(220, "devId %d, no create \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (chnId >= 4)
    {
        DBG_ERR(227, "dev %d chnid %d, no support \n", 0, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (_MI_ISP_CHECK_IsChnCreated(chnId))
    {
        DBG_WRN(234, "Dev %d, chn %d, have create \n", 0, chnId);
        return MI_ERR_ISP_EXIST;
    }
    return 0;
}

MI_S32 MI_ISP_CHECK_DestroyDev(MI_ISP_DEV devId)
{
    if (g_stIspModRes.stDevRes[0].bCreate != 1 || g_stIspModRes.stDevRes[0].mainDevId != 0 || devId != 0)
    {
        DBG_ERR(250, "devId %d, no create \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    return 0;
}

MI_S32 MI_ISP_CHECK_AllOutputUnbind(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    mi_sys_BindChnPort_t *pstBindInfo;
    MI_U32 ePassId;
    MI_U32 u32PortId;

    for (ePassId = E_MI_ISP_PRE_PASSID; ePassId < E_MI_ISP_PASS_MAXNUM; ePassId++)
    {
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        for (u32PortId = 0; u32PortId < 2; u32PortId++)
        {
            pstBindInfo = &pstPassCommonRes->stOutputPortRes[u32PortId].stBindModeInfo;
            if (pstBindInfo->eModId >= E_MI_MODULE_ID_VDF && pstBindInfo->eModId <= E_MI_MODULE_ID_VGE)
            {
                DBG_ERR(275, "Dev %d, chn %d, pass %d, output %d still bind(%d-%d-%d-%d), destroy fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, u32PortId, pstBindInfo->eModId, pstBindInfo->u8DevId, pstBindInfo->u16ChnId, pstBindInfo->u8PortId);
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }
        }
    }
    return 0;
}

MI_S32 MI_ISP_CHECK_ModuleOutputParamValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    if (!g_stIspHwCap.ops.check_output_compress(pstOutPortParam->eCompressMode))
    {
        DBG_ERR(299, "dev %d, chn %d, Compress mode %d not support\n", pstChnRes->devId, pstChnRes->chnId, pstOutPortParam->eCompressMode);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (!g_stIspHwCap.ops.check_output_format(pstOutPortParam->ePixelFormat))
    {
        DBG_ERR(307, "dev %d, chn %d, Pixel %d not support\n", pstChnRes->devId, pstChnRes->chnId, pstOutPortParam->ePixelFormat);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && pstOutPortParam->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        DBG_ERR(318, "dev %d, chn %d, ePixelFormat %d  Compress mode %d not support\n", pstChnRes->devId, pstChnRes->chnId, pstOutPortParam->ePixelFormat, pstOutPortParam->eCompressMode);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (pstOutPortParam->stCropRect.u16Width != 0 && pstOutPortParam->stCropRect.u16Height != 0 && MI_ISP_CHECK_OutputSizeValid(pstOutPortParam) != 0)
    {
        DBG_ERR(328, "dev %d, chn %d, port %d  size (%u, %u) invaild\n", pstChnRes->devId, pstChnRes->chnId, portId, pstOutPortParam->stCropRect.u16Width, pstOutPortParam->stCropRect.u16Height);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (pstOutPortParam->eBufLayout < E_MI_ISP_BUFFER_LAYOUT_MAX && (pstOutPortParam->eBufLayout != E_MI_ISP_BUFFER_LAYOUT_MULTI_PLANE || (portId == 1 && pstChnRes->u32MultidevTotalPlanenum > 1)))
    {
        return 0;
    }
    DBG_ERR(340, "dev %d, chn %d, port %d  eBufLayout %d invaild\n", pstChnRes->devId, pstChnRes->chnId, portId, pstOutPortParam->eBufLayout);
    return MI_ERR_ISP_NOT_SUPPORT;
}

MI_S32 MI_ISP_CHECK_InputBuffValid(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtConfig;
    MI_SYS_WindowRect_t *pstRect = &pstInputBuffInfo->stBufferRect;
    MI_S32 s32Ret = 0;

    if (!g_stIspHwCap.ops.check_input_bayer_format(pstInputBuffInfo->ePixelFormat) && !g_stIspHwCap.ops.check_input_yuv_format(pstInputBuffInfo->ePixelFormat))
    {
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        DBG_ERR(358, "pass %d InputBuffpixel %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->ePixelFormat);
    }
    if (pstInputBuffInfo->eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE && !g_stIspHwCap.ops.check_input_compress(pstInputBuffInfo->eCompressMode))
    {
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        DBG_ERR(366, "pass %d compress %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->eCompressMode);
    }
    if (pstInputBuffInfo->ePhylayoutType == REALTIME_FRAME_DATA && (pstInputBuffInfo->eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE || pstInputBuffInfo->bCrcCheck != 0))
    {
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        DBG_ERR(373, "pass %d compress %d CRC %d  realtime no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->eCompressMode, pstInputBuffInfo->bCrcCheck);
    }
    if (pstInputBuffInfo->ePhylayoutType != NORMAL_FRAME_DATA)
    {
        return s32Ret;
    }
    pstRect->u16X = (pstRect->u16X + 1) & 0xfffe;
    pstRect->u16Y = (pstRect->u16Y + 1) & 0xfffe;
    pstRect->u16Width -= pstRect->u16Width % pstInputBuffInfo->stInputWinAlign.u16Width;
    pstRect->u16Height -= pstRect->u16Height % pstInputBuffInfo->stInputWinAlign.u16Height;
    if (pstInputBuffInfo->eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE || pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0] % pstInputBuffInfo->u16InputStrideAlign == 0)
    {
        return s32Ret;
    }
    CamOsMemset(&stFrameBufExtConfig, 0, sizeof(stFrameBufExtConfig));
    stFrameBufExtConfig.u16BufHAlignment = pstInputBuffInfo->u16InputStrideAlign;
    stFrameBufExtConfig.u16BufChromaAlignment = 1;
    stFrameBufExtConfig.u16BufVAlignment = 2;
    g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, (MI_U16)pstPassCommonRes->chnId, (s8)pstPassCommonRes->ePassId, 0, &stFrameBufExtConfig);
    DBG_WRN(400, "dev%d, chn %d ,compress %d input pixel %d, not align %d, set align \n", pstDevRes->devId, pstPassCommonRes->chnId, pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->u16InputStrideAlign);
    return s32Ret;
}

MI_S32 MI_ISP_CHECK_InputSizeValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_SYS_PixelFormat_e ePixelFormat = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;
    MI_SYS_WindowRect_t *pstInputRect = &pstPassCommonRes->stInputPortRes[0].stOrgInputRect;
    MI_U32 minWidth = g_stIspHwCap.inMinWidth;
    MI_U32 minHeight = g_stIspHwCap.inMinHeight;

    if (MI_ISP_CHECK_InputYuvPixel(ePixelFormat) == 1)
    {
        minWidth = g_stIspHwCap.inYuvMinWidth;
        minHeight = g_stIspHwCap.inYuvMinHeight;
    }
    if (pstInputRect->u16Width < minWidth || pstInputRect->u16Height < minHeight || pstInputRect->u16Width > g_stIspHwCap.inMaxWidth || pstInputRect->u16Height > g_stIspHwCap.inMaxHeight)
    {
        DBG_ERR(435, "isp pixel %d,input size (%u,%u) must be larger than (%u,%u), and smaller than (%u, %u) \n", ePixelFormat, pstInputRect->u16Width, pstInputRect->u16Height, g_stIspHwCap.inMinWidth, g_stIspHwCap.inMinHeight, g_stIspHwCap.inMaxWidth, g_stIspHwCap.inMaxHeight);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    return 0;
}

MI_S32 MI_ISP_CHECK_OutputSizeValid(MI_ISP_OutPortParam_t *pstOutPortParam)
{
    if (pstOutPortParam->stCropRect.u16Width >= g_stIspHwCap.outMinWidth && pstOutPortParam->stCropRect.u16Height >= g_stIspHwCap.outMinHeight)
    {
        return 0;
    }
    DBG_WRN(452, "dest w/h(%u,%u) must larger than (%u,%u)\n", pstOutPortParam->stCropRect.u16Width, pstOutPortParam->stCropRect.u16Height, g_stIspHwCap.outMinWidth, g_stIspHwCap.outMinHeight);
    return MI_ERR_ISP_ILLEGAL_PARAM;
}

MI_S32 MI_ISP_CHECK_CropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstBuffSize)
{
    MI_S32 s32Ret;

    if (pstCropRect->u16Width == 0 || pstCropRect->u16Height == 0)
    {
        pstCropRect->u16X = 0;
        pstCropRect->u16Y = 0;
        pstCropRect->u16Width = pstBuffSize->u16Width;
        pstCropRect->u16Height = pstBuffSize->u16Height;
    }
    if (pstBuffSize->u16Width < (u32)pstCropRect->u16X + (u32)pstCropRect->u16Width)
    {
        DBG_WRN(475, "Crop x %d, width %d > src width %d \n", pstCropRect->u16X, pstCropRect->u16Width, pstBuffSize->u16Width);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        pstCropRect->u16X = 0;
        pstCropRect->u16Width = pstBuffSize->u16Width;
    }
    else
    {
        s32Ret = 0;
    }
    if (pstBuffSize->u16Height >= (u32)pstCropRect->u16Y + (u32)pstCropRect->u16Height)
    {
        return s32Ret;
    }
    DBG_WRN(486, "Crop y %d, height %d > src height %d \n", pstCropRect->u16Y, pstCropRect->u16Height, pstBuffSize->u16Height);
    pstCropRect->u16Y = 0;
    pstCropRect->u16Height = pstBuffSize->u16Height;
    return MI_ERR_ISP_ILLEGAL_PARAM;
}

MI_BOOL MI_ISP_CHECK_Y2BChange(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bY2bChange;
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_BOOL y2bEnable;

    ePixelFormat = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;
    bY2bChange = MI_ISP_CHECK_InputYuvPixel(ePixelFormat);
    y2bEnable = pstSubChnRes->stIspChnParam.bY2bEnable;
    if (bY2bChange != 1)
    {
        if (y2bEnable == 1)
        {
            DBG_WRN(514, "Can't enable yuv2bayer if input format(%d) is not YUV!!\n", ePixelFormat);
        }
        return 0;
    }
    bY2bChange = 0;
    if (pstSubChnRes->ispCfg.y2bCfg.bY2bEnable == y2bEnable)
    {
        return bY2bChange;
    }
    return 1;
}

MI_S32 MI_ISP_CHECK_ZoomInfoValid(MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo)
{
    MI_S32 s32Ret;

    if (pstZoomInfo->pVirZoomTable == NULL || pstZoomInfo->u32EntryNum == 0)
    {
        return MI_ERR_ISP_NOTREADY;
    }
    s32Ret = MI_ERR_ISP_NOTREADY;
    if (pstZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_START)
    {
        s32Ret = 0;
    }
    return s32Ret;
}

MI_S32 MI_ISP_CHECK_OutputPortBindType(MI_ISP_IMPL_PassOutputRes_t *pstOutputRes, MI_U8 u8PortId)
{
    MI_SYS_FrameData_PhySignalType ePhylayoutType = pstOutputRes->stOutputBuffInfo.ePhylayoutType;

    switch (u8PortId)
    {
        case 0:
        case 3:
            if (ePhylayoutType != REALTIME_FRAME_DATA)
            {
                DBG_ERR(545, "portId %d, only support realtimemode bind\n", u8PortId);
                return MI_ERR_ISP_NOT_SUPPORT;
            }
            break;
        case 1:
            if (ePhylayoutType != NORMAL_FRAME_DATA && ePhylayoutType != AUTOSYNC_FRAME_DATA)
            {
                DBG_ERR(553, "portId %d, only support framemode/autosyncmode bind\n", u8PortId);
                return MI_ERR_ISP_NOT_SUPPORT;
            }
            break;
        case 2:
            if (ePhylayoutType != NORMAL_FRAME_DATA)
            {
                DBG_ERR(560, "portId %d, only support framemode bind\n", u8PortId);
                return MI_ERR_ISP_NOT_SUPPORT;
            }
            break;
        default:
            DBG_ERR(565, "CheckOutputPortBindType portId %d err\n", u8PortId);
            return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

MI_S32 MI_ISP_CHECK_OutputBufferInfo(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32PortId;

    MI_ISP_IMPL_PassOutputRes_t * pstOutputPortRes;
    MI_SYS_FrameData_PhySignalType eOnBindPhylayoutType = NORMAL_FRAME_DATA;

    for (u32PortId = 0; u32PortId < 2; u32PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId] == NULL)
        {
            continue;
        }
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[u32PortId];
        if (MI_ISP_CHECK_OutputPortBindType(pstOutputPortRes, u32PortId) != 0)
        {
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
        MI_ISP_TRANS_BindTypeToFrameType(pstOutputPortRes->stBindSetting.u16BindMode, &eOnBindPhylayoutType);
        if (pstOutputPortRes->stOutputBuffInfo.ePhylayoutType != eOnBindPhylayoutType)
        {
            DBG_WRN(595, "dev %d, chn %d, pass %d port %u eOnBindPhylayoutType %d, ePhylayoutType %d, FAIL\n", pstPassCommonRes->devId, pstPassCommonRes->chnId, pstPassCommonRes->ePassId, u32PortId, eOnBindPhylayoutType, pstOutputPortRes->stOutputBuffInfo.ePhylayoutType);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    return 0;
}

MI_BOOL MI_ISP_CHECK_IsMultiPlane(MI_U32 u32TotalPlanenum)
{
    return u32TotalPlanenum > 1;
}

MI_BOOL MI_ISP_CHECK_IsWaitDoneIndex(MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes, MI_U32 u32PlaneIdx)
{
    if (u32PlaneIdx < 4)
    {
        return pstMainDevChnRes->stPlaneRes[u32PlaneIdx].bNeedWaitDone != 0;
    }
    return 0;
}

MI_BOOL MI_ISP_CHECK_InputModeChanged(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_BOOL bRet;
    ISP_InputMode_e eCurInput;
    ISP_InputMode_e inputMode;

    bRet = 0;
    eCurInput = E_ISP_INPUT_MODE_INVALID;
    MI_ISP_TRANS_GetMhalInputMode(pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode, pstPassCommonRes->stInputPortRes[0].eInputPixel, &eCurInput);
    inputMode = pstSubChnRes->ispCfg.inputMode;
    if (inputMode != eCurInput)
    {
        bRet = 0;
        if (inputMode != E_ISP_INPUT_MODE_INVALID)
        {
            DBG_INFO(646, "Isp subchn %d,devchn(%d %d),curInputparam(%d,%d),change Inputmode(%d->%d), need recreate chn\n", pstSubChnRes->u32SubChnId, pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode, pstPassCommonRes->stInputPortRes[0].eInputPixel, pstSubChnRes->ispCfg.inputMode, eCurInput);
            bRet = 1;
        }
    }
    return bRet;
}

MI_BOOL MI_ISP_CHECK_SensorPadIsValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_ModuleId_e eModId;

    eModId = pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId;
    if (eModId == E_MI_MODULE_ID_VIF && pstChnRes->stIspChnAttr.u32SensorBindId != 0)
    {
        DBG_KMSG(688, "u8SensorPadId: %d, SensorbindId: %d\n", 255, pstSubChnRes->eSensorBindId);
        return 0;
    }
    if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1)
    {
        ISP_DBG_PRINT(666, "isp not bind vif; modId:%d\n", eModId);
    }
    pstSubChnRes->eSensorBindId = 0;
    return 1;
}

MI_BOOL MI_ISP_CHECK_SupportInputCrop(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    if (g_stIspHwCap.rdmaCap && pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == 1)
    {
        return pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE;
    }
    return 0;
}

MI_BOOL MI_ISP_CHECK_GetOutputAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SYS_WindowSize_t *pstOutputAlign)
{
    pstOutputAlign->u16Width = 2;
    pstOutputAlign->u16Height = 2;
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT && ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        pstOutputAlign->u16Width = 16;
    }
    return 1;
}

MI_BOOL MI_ISP_CHECK_MultiDevIdSupport(MI_ISP_DEV MultiDevId)
{
    if (!(MultiDevId & 0x8000))
    {
        return 1;
    }
    if (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN)
    {
        return MultiDevId == 0x8001;
    }
    return 0;
}

MI_BOOL MI_ISP_CHECK_AiOpenSupport(MI_U16 *aiStatus, ISP_AiType_e eAiType)
{
    ISP_AiType_e eType;
    u8 aiSupportNum = 0;
    u8 aiUsingNum = 0;

    if (!g_stIspHwCap.ops.check_ai(eAiType))
    {
        return FALSE;
    }
    for (eType = E_ISP_AI_TYPE_AIBNR; eType <= E_ISP_AI_TYPE_AIWDR; eType++)
    {
        aiSupportNum += g_stIspHwCap.ops.check_ai(eType);
        if (aiStatus[eType] != 0 && eType != eAiType)
        {
            aiUsingNum++;
            DBG_INFO(755, "AIType%d is using %d\n", eType, aiStatus[eType]);
        }
    }
    return aiSupportNum < 2 || aiUsingNum == 0;
}
