extern MI_ISP_IMPL_ModuleRes_t g_stIspModRes;

MI_BOOL MI_ISP_TRANS_GetStrideAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16StrideAlign);
MI_BOOL MI_ISP_CHECK_InputYuvPixel(MI_SYS_PixelFormat_e eSysPixelFormat);
MI_ISP_IMPL_PassCommonRes_t * MI_ISP_PASS_GetPassCommonRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId);
void MI_ISP_PASS_GetRealPLaneShfit(MI_ISP_IMPL_ChnRes_t *pChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes);
MI_S32 MI_ISP_PASS_GetSubChnResFromPlaneIndex(MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes, MI_U32 u32PlaneIdx, MI_ISP_IMPL_SubChnRes_t **pstSubChnRes);
MI_S32 MI_ISP_TRANS_SysInputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo);
MI_S32 MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_ISP_TRANS_FuncToPassId(MI_U32 eFuncNode, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e *pePassId)
{
    *pePassId = E_MI_ISP_PRE_PASSID;
    return 0;
}

MI_S32 MI_ISP_TRANS_RotToMhalType(MI_ISP_ChnParam_t *pstIspChnParam, ISP_RotType_e *peMhalIspRotType)
{
    MI_BOOL bMirror = pstIspChnParam->bMirror;
    MI_BOOL bFlip = pstIspChnParam->bFlip;
    MI_SYS_Rotate_e eRot = pstIspChnParam->eRot;

    if (bMirror <= 1 && bFlip <= 1)
    {
        switch (eRot)
        {
            case E_MI_SYS_ROTATE_NONE:
                if (bMirror)
                {
                    *peMhalIspRotType = bFlip ? E_ISP_ROT_TYPE_180 : E_ISP_ROT_TYPE_MIRROR;
                }
                else
                {
                    *peMhalIspRotType = bFlip ? E_ISP_ROT_TYPE_FLIP : E_ISP_ROT_TYPE_OFF;
                }
                return 0;
            case E_MI_SYS_ROTATE_90:
                if (bMirror)
                {
                    *peMhalIspRotType = bFlip ? E_ISP_ROT_TYPE_270 : E_ISP_ROT_TYPE_90_MIRROR;
                }
                else
                {
                    *peMhalIspRotType = bFlip ? E_ISP_ROT_TYPE_270_MIRROR : E_ISP_ROT_TYPE_90;
                }
                return 0;
            case E_MI_SYS_ROTATE_180:
                if (bMirror)
                {
                    *peMhalIspRotType = bFlip ? E_ISP_ROT_TYPE_OFF : E_ISP_ROT_TYPE_FLIP;
                }
                else
                {
                    *peMhalIspRotType = bFlip ? E_ISP_ROT_TYPE_MIRROR : E_ISP_ROT_TYPE_180;
                }
                return 0;
            case E_MI_SYS_ROTATE_270:
                if (bMirror)
                {
                    *peMhalIspRotType = bFlip ? E_ISP_ROT_TYPE_90 : E_ISP_ROT_TYPE_270_MIRROR;
                }
                else
                {
                    *peMhalIspRotType = bFlip ? E_ISP_ROT_TYPE_90_MIRROR : E_ISP_ROT_TYPE_270;
                }
                return 0;
            default:
                break;
        }
    }
    DBG_ERR(103, "ROT %d, mirror %d, flip %d err param \n", eRot, bMirror, bFlip);
    return 0;
}

MI_S32 MI_ISP_TRANS_PixelFormatToPrecision(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_DataPrecision_e *peMiPre)
{
    switch (eSysPixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
        case E_MI_SYS_PIXEL_FRAME_RGB101010:
            *peMiPre = E_MI_SYS_DATA_PRECISION_16BPP;
            return 0;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            *peMiPre = E_MI_SYS_DATA_PRECISION_12BPP;
            return 0;
        case E_MI_SYS_PIXEL_FRAME_GRAY8:
            *peMiPre = E_MI_SYS_DATA_PRECISION_8BPP;
            return 0;
        default:
            break;
    }
    if (eSysPixelFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE || eSysPixelFormat > E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
    {
        DBG_ERR(162, "sys Pixel %d err\n", eSysPixelFormat);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    *peMiPre = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / 12;
    return 0;
}

static MI_U32 _MI_ISP_TRANS_GetHdrFrameNum(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_SYS_FrameData_PhySignalType ePhySignalType)
{
    MI_ISP_HDRFusionType_e eHDRFusionType;

    if (ePhySignalType != NORMAL_FRAME_DATA)
    {
        return 1;
    }
    eHDRFusionType = pstChnRes->stSubChnRes[0].stOrgIspChnParam.eHDRFusionType;
    if (eHDRFusionType == E_MI_ISP_HDR_FUSION_TYPE_3TO1)
    {
        return 3;
    }
    if (eHDRFusionType == E_MI_ISP_HDR_FUSION_TYPE_2TO1)
    {
        return 2;
    }
    return 1;
}

static void _MI_ISP_TRANS_InputSidebandMsg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_U32 u32PlaneNum = pstChnRes->u32MultidevTotalPlanenum;
    MI_SYS_BufInfo_t *pstBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_U32 u32MsgType;
    MI_U8 u8PlaneId;

    if (pstBufInfo == NULL)
    {
        DBG_WRN(188, "Not InputPort buff!\n");
        return;
    }
    if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        return;
    }
    u32MsgType = pstBufInfo->u64SidebandMsg >> 60;
    for (u8PlaneId = 0; u8PlaneId < u32PlaneNum; u8PlaneId++)
    {
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u8PlaneId, &pstSubChnRes);
        if (u32MsgType == 7)
        {
            if (pstBufInfo->u64SidebandMsg >> 60 != 7)
            {
                MI_SYS_PROC_BugOn(201);
            }
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].u64MetaInfo = (MI_U32)pstBufInfo->u64SidebandMsg;
            pstSubChnRes->bAovLastFrame = (pstBufInfo->u64SidebandMsg >> 32) & 1;
        }
        else if (u32MsgType == 8)
        {
            if (pstBufInfo->u64SidebandMsg >> 60 != 8)
            {
                MI_SYS_PROC_BugOn(207);
            }
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].u64MetaInfo = pstBufInfo->u64SidebandMsg & 0x3ffffffffffffffULL;
            pstSubChnRes->bAovLastFrame = (pstBufInfo->u64SidebandMsg >> 57) & 1;
        }
        if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 0x20)
        {
            ISP_DBG_PRINT(214, "SidebandMsgType: %llu, SidebandMsgData: %llx, MetaInfo: %llx \n", (MI_U64)u32MsgType, pstBufInfo->u64SidebandMsg, pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].u64MetaInfo);
        }
    }
}

MI_S32 MI_ISP_TRANS_SysInputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_U32 u32TotalPlaneNum = pstChnRes->u32MultidevTotalPlanenum;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_U32 u32FrameNum;
    MI_U32 i;

    if (pstPassCommonRes->ePassId != pstChnRes->eFirstPass)
    {
        MI_ISP_IMPL_PassId_e eLastPass = pstChnRes->eLastPass;

        pstBufInfo = pstInputTask->pastInputPortBufInfo[0];
        pstInputBuffInfo->stPlaneBuffInfo[0].u32MetaDataTypeMask = pstBufInfo->stFrameData.u32MetaDataTypeMask;
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].phyMetaDataAddr, pstBufInfo->stFrameData.phyMetaDataAddr, sizeof(pstBufInfo->stFrameData.phyMetaDataAddr));
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].u32MetaDataSize, pstBufInfo->stFrameData.u32MetaDataSize, sizeof(pstBufInfo->stFrameData.u32MetaDataSize));
        if (pstInputBuffInfo->stPlaneBuffInfo[0].u64MetaInfo != 0)
        {
            MI_ISP_PASS_GetPassCommonRes(pstChnRes, eLastPass)->stInputPortRes[0].stInputBuffInfo.stPlaneBuffInfo[0].u64MetaInfo = pstInputBuffInfo->stPlaneBuffInfo[0].u64MetaInfo;
        }
    }
    pstBufInfo = pstInputTask->pastInputPortBufInfo[0];
    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_U16 u16CropHeight = pstBufInfo->stFrameData.stContentCropWindow.u16Height;

        if (u32TotalPlaneNum > 2)
        {
            DBG_ERR(262, "dev%d, chn%d passid%d input Buff Type %d, only support one channel, totalSubChnNum %d \n", pstChnRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId, pstInputTask->pastInputPortBufInfo[0]->eBufType, pstChnRes->u32MultidevTotalPlanenum);
            return 3;
        }
        u32FrameNum = _MI_ISP_TRANS_GetHdrFrameNum(pstChnRes, pstBufInfo->stFrameData.ePhylayoutType);
        CamOsMemcpy(&pstInputBuffInfo->stBufferRect, &pstBufInfo->stFrameData.stContentCropWindow, sizeof(MI_SYS_WindowRect_t));
        pstInputBuffInfo->stBufferRect.u16Height = u16CropHeight / u32FrameNum;
        pstInputBuffInfo->ePixelFormat = pstBufInfo->stFrameData.ePixelFormat;
        pstInputBuffInfo->eCompressMode = pstBufInfo->stFrameData.eCompressMode;
        pstInputBuffInfo->ePhylayoutType = pstBufInfo->stFrameData.ePhylayoutType;
        pstInputBuffInfo->eFrameScanMode = pstBufInfo->stFrameData.eFrameScanMode;
        pstInputBuffInfo->u32SequenceNumber = pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber;
        pstInputBuffInfo->u32GlobalSequenceNumber = pstInputTask->pastInputPortBufInfo[0]->u32GlobalSequenceNumber;
        pstInputBuffInfo->stBufferRect.u16Width = pstBufInfo->stFrameData.stContentCropWindow.u16Width / u32TotalPlaneNum;
        _MI_ISP_TRANS_InputSidebandMsg(pstChnRes, pstPassCommonRes, pstInputTask, pstInputBuffInfo);
        for (i = 0; i != u32TotalPlaneNum; i++)
        {
            if (pstInputTask->pastInputPortBufInfo[0]->eDataSource == E_MI_MODULE_ID_VIF)
            {
                pstInputBuffInfo->stPlaneBuffInfo[i].u32MetaDataTypeMask = pstBufInfo->stFrameData.u32MetaDataTypeMask;
                CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[i].phyMetaDataAddr, pstBufInfo->stFrameData.phyMetaDataAddr, sizeof(pstBufInfo->stFrameData.phyMetaDataAddr));
                CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[i].u32MetaDataSize, pstBufInfo->stFrameData.u32MetaDataSize, sizeof(pstBufInfo->stFrameData.u32MetaDataSize));
            }
            CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[i].u32Stride, pstBufInfo->stFrameData.u32Stride, sizeof(pstBufInfo->stFrameData.u32Stride));
            CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[i].phyAddr, pstBufInfo->stFrameData.phyAddr, sizeof(pstBufInfo->stFrameData.phyAddr));
            pstInputBuffInfo->stPlaneBuffInfo[i].u32PlaneXoffset = i ? pstBufInfo->stFrameData.stContentCropWindow.u16Width / u32TotalPlaneNum : 0;
        }
    }
    else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_U16 u16Height;

        if (pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum != u32TotalPlaneNum)
        {
            DBG_ERR(361, "dev%d, chn%d passid%d input Buff Type %d, totalSubChn Num %d, Buffer plane Num %d \n", pstChnRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId, pstInputTask->pastInputPortBufInfo[0]->eBufType, pstChnRes->u32MultidevTotalPlanenum, pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.u8SubPlaneNum);
            return 3;
        }
        u32FrameNum = _MI_ISP_TRANS_GetHdrFrameNum(pstChnRes, pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePhySignalType);
        u16Height = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
        pstInputBuffInfo->stBufferRect.u16X = 0;
        pstInputBuffInfo->stBufferRect.u16Y = 0;
        pstInputBuffInfo->stBufferRect.u16Width = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Width;
        pstInputBuffInfo->stBufferRect.u16Height = u16Height / u32FrameNum;
        pstInputBuffInfo->ePixelFormat = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePixelFormat;
        pstInputBuffInfo->eCompressMode = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].eCompressMode;
        pstInputBuffInfo->ePhylayoutType = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePhySignalType;
        pstInputBuffInfo->eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        for (i = 0; i < 4; i++)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[i];

            pstInputBuffInfo->stPlaneBuffInfo[i].u64MetaInfo = pstSubPlane->u64FrameId;
            pstInputBuffInfo->stPlaneBuffInfo[i].u32Stride[0] = pstSubPlane->u16Stride[0];
            pstInputBuffInfo->stPlaneBuffInfo[i].u32Stride[1] = pstSubPlane->u16Stride[1];
            CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[i].phyAddr, pstSubPlane->phyAddr, sizeof(pstSubPlane->phyAddr));
            pstInputBuffInfo->stPlaneBuffInfo[i].u32PlaneXoffset = 0;
        }
        if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1)
        {
            ISP_DBG_PRINT(399, "chn %d, buffertype %d, pixel %d, compress %d, width %d, height % d, phylayoutType % d, FrameScanMode %d \n ", pstInputTask->u16ChnId, pstInputTask->pastInputPortBufInfo[0]->eBufType, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eFrameScanMode);
        }
    }
    else
    {
        DBG_ERR(409, "dev%d chn %d passid%d, input buffer type %d err \n", pstChnRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId, pstInputTask->pastInputPortBufInfo[0]->eBufType);
        return 3;
    }
    pstInputBuffInfo->bCrcCheck = pstInputTask->pastInputPortBufInfo[0]->bCrcCheck;
    pstInputBuffInfo->u64SidebandMsg = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
    pstInputBuffInfo->u16IrFlag = pstInputTask->pastInputPortBufInfo[0]->u32IrFlag;
    pstInputBuffInfo->stInputWinAlign.u16Width = 2;
    pstInputBuffInfo->stInputWinAlign.u16Height = 2;
    if (MI_ISP_TRANS_GetStrideAlign(pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, &pstInputBuffInfo->u16InputStrideAlign) != 1)
    {
        DBG_ERR(425, "SrcPixel %d CompressMode %d, Get the wrong strideAlign %d\n", pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, pstInputBuffInfo->u16InputStrideAlign);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    return 0;
}

MI_S32 MI_ISP_TRANS_FrameInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstBufInfo, MI_ISP_IMPL_BuffInfo_t *pstBuffInfo)
{
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_ISP_IMPL_PlaneBuffInfo_t *pstPlaneInfo;
    MI_SYS_FrameDataSubPlane_t *pstSubPlane;
    MI_U32 u32PlaneId;

    pstBuffInfo->eCompressMode = pstBufInfo->stFrameData.eCompressMode;
    pstBuffInfo->eFrameScanMode = pstBufInfo->stFrameData.eFrameScanMode;
    pstBuffInfo->ePhylayoutType = pstBufInfo->stFrameData.ePhylayoutType;
    pstBuffInfo->stBufferRect.u16Width = pstBufInfo->stFrameData.u16Width;
    pstBuffInfo->stBufferRect.u16Height = pstBufInfo->stFrameData.u16Height;
    for (u32PlaneId = 0; u32PlaneId < pstChnRes->u32MultidevTotalPlanenum; u32PlaneId++)
    {
        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            pstPlaneInfo = &pstBuffInfo->stPlaneBuffInfo[u32PlaneId];
            pstPlaneInfo->ePixelFormat = pstBufInfo->stFrameData.ePixelFormat;
            pstPlaneInfo->u32BufSize = pstBufInfo->stFrameData.u32BufSize;
            pstPlaneInfo->u16RingBufRealTotalHeight = pstBufInfo->stFrameData.u16RingBufRealTotalHeight;
            CamOsMemcpy(pstPlaneInfo->phyAddr, pstBufInfo->stFrameData.phyAddr, sizeof(pstPlaneInfo->phyAddr));
            CamOsMemcpy(pstPlaneInfo->u32Stride, pstBufInfo->stFrameData.u32Stride, sizeof(pstPlaneInfo->u32Stride));
        }
        else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneId, &pstSubChnRes);
            pstPlaneInfo = &pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift];
            pstSubPlane = &pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u32PlaneId];
            pstPlaneInfo->ePixelFormat = pstSubPlane->ePixelFormat;
            pstPlaneInfo->u32BufSize = pstSubPlane->u32BufSize;
            pstBuffInfo->ePhylayoutType = NORMAL_FRAME_DATA;
            pstPlaneInfo->u16RingBufRealTotalHeight = pstSubPlane->u16Height;
            pstPlaneInfo->phyAddr[0] = pstSubPlane->phyAddr[0];
            pstPlaneInfo->phyAddr[1] = pstSubPlane->phyAddr[1];
            pstPlaneInfo->u32Stride[0] = pstSubPlane->u16Stride[0];
            pstPlaneInfo->u32Stride[1] = pstSubPlane->u16Stride[1];
        }
        else
        {
            DBG_ERR(540, "eBufType %d not support\n", pstBufInfo->eBufType);
            return MI_ERR_ISP_NOT_SUPPORT;
        }
    }
    return 0;
}

static void _MI_ISP_TRANS_CalcOutputAddrShiftAddr(MI_SYS_FrameData_t *pstFrameData, MI_U32 u32PlaneNum, MI_U32 u32PlaneIdx, MI_ISP_IMPL_BufLayout_e eBufLayout, MI_U32 *pu32OutDmaYaddrShift, MI_U32 *pu32OutDmaCaddrShift)
{
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32Stride;

    if (eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
    {
        u32Width = pstFrameData->u16Width / u32PlaneNum;
        u32Height = pstFrameData->u16Height;
    }
    else if (eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
    {
        u32Width = pstFrameData->u16Width;
        u32Height = pstFrameData->u16Height / u32PlaneNum;
    }
    else
    {
        *pu32OutDmaYaddrShift = 0;
        *pu32OutDmaCaddrShift = 0;
        return;
    }
    u32Stride = pstFrameData->u32Stride[0];
    switch (pstFrameData->ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            if (eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
            {
                *pu32OutDmaYaddrShift = u32Width * u32PlaneIdx;
                *pu32OutDmaCaddrShift = u32Width * u32PlaneIdx;
            }
            else
            {
                *pu32OutDmaYaddrShift = u32Stride * u32PlaneIdx * u32Height;
                *pu32OutDmaCaddrShift = u32Stride * u32PlaneIdx * (u32Height / 2);
            }
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            if (eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
            {
                *pu32OutDmaYaddrShift = u32Width * u32PlaneIdx;
                *pu32OutDmaCaddrShift = u32Width * u32PlaneIdx;
            }
            else
            {
                *pu32OutDmaYaddrShift = u32Stride * u32PlaneIdx * u32Height;
                *pu32OutDmaCaddrShift = u32Stride * u32PlaneIdx * u32Height;
            }
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            if (eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
            {
                *pu32OutDmaYaddrShift = u32Width * u32PlaneIdx * 2;
            }
            else
            {
                *pu32OutDmaYaddrShift = u32Stride * u32PlaneIdx * u32Height;
            }
            *pu32OutDmaCaddrShift = 0;
            break;
        default:
            DBG_ERR(486, "Not support this fmt! [%d]\n", pstFrameData->ePixelFormat);
            break;
    }
}

MI_S32 MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32PlaneNum = pstChnRes->u32MultidevTotalPlanenum;
    MI_U8 u8PlaneId;
    MI_U32 u32PortId;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes;
    MI_ISP_IMPL_BuffInfo_t *pstOutputBuffInfo;
    MI_ISP_IMPL_PlaneBuffInfo_t *pstPlaneBuff;
    MI_SYS_BufInfo_t *pstBufInfo;

    for (u32PortId = 0; u32PortId < 4; u32PortId++)
    {
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortId];
        if (pstBufInfo == NULL)
        {
            continue;
        }
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[u32PortId];
        pstOutputBuffInfo = &pstOutputPortRes->stOutputBuffInfo;
        pstOutputBuffInfo->bCrcCheck = pstBufInfo->bCrcCheck;
        pstOutputBuffInfo->u32SequenceNumber = pstBufInfo->u32SequenceNumber;
        for (u8PlaneId = 0; u8PlaneId < u32PlaneNum; u8PlaneId++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u8PlaneId, &pstSubChnRes);
            MI_ISP_PASS_GetRealPLaneShfit(pstChnRes, pstSubChnRes);
            if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1)
            {
                ISP_DBG_PRINT(572, "FrameplaneMode curPlane: %d, shift: %d !\n", u8PlaneId, pstSubChnRes->u32PlaneIndexShift);
            }
        }
        MI_ISP_TRANS_FrameInfo(pstChnRes, pstOutputTask->pastOutputPortBufInfo[u32PortId], pstOutputBuffInfo);
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortId];
        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            MI_SYS_FrameData_t *pstFrameData = &pstBufInfo->stFrameData;
            MI_U32 u32OutDmaYaddrShift = 0;
            MI_U32 u32OutDmaCaddrShift = 0;

            if (u32PortId == 1)
            {
                if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1)
                {
                    ISP_DBG_PRINT(585, "chn %d, port %d buffertype %d, pixel %d, compress %d, width %d, height %d, phylayoutType %d, FrameScanMode %d, SequenceNumber %d,crc %d\n ", pstOutputTask->u16ChnId, u32PortId, pstBufInfo->eBufType, pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->eCompressMode, pstOutputBuffInfo->stBufferRect.u16Width, pstOutputBuffInfo->stBufferRect.u16Height, pstOutputBuffInfo->ePhylayoutType, pstOutputBuffInfo->eFrameScanMode, pstOutputBuffInfo->u32SequenceNumber, pstOutputBuffInfo->bCrcCheck);
                }
                for (u8PlaneId = 0; u8PlaneId < u32PlaneNum; u8PlaneId++)
                {
                    pstPlaneBuff = &pstOutputBuffInfo->stPlaneBuffInfo[u8PlaneId];
                    MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u8PlaneId, &pstSubChnRes);
                    _MI_ISP_TRANS_CalcOutputAddrShiftAddr(pstFrameData, pstChnRes->u32MultidevTotalPlanenum, pstSubChnRes->u32PlaneIndexShift, pstOutputPortRes->eIspBufLayout, &u32OutDmaYaddrShift, &u32OutDmaCaddrShift);
                    pstPlaneBuff->phyAddr[0] = pstFrameData->phyAddr[0] + u32OutDmaYaddrShift;
                    pstPlaneBuff->phyAddr[1] = pstFrameData->phyAddr[1] + u32OutDmaCaddrShift;
                    pstPlaneBuff->phyAddr[2] = pstFrameData->phyAddr[2];
                    pstPlaneBuff->ePixelFormat = pstFrameData->ePixelFormat;
                    CamOsMemcpy(pstPlaneBuff->u32Stride, pstFrameData->u32Stride, sizeof(pstPlaneBuff->u32Stride));
                    if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1)
                    {
                        ISP_DBG_PRINT(614, "phyAddr[%llx.%llx,%llx],u32Stride[%x,%x,%x]\n ", pstPlaneBuff->phyAddr[0], pstPlaneBuff->phyAddr[1], pstPlaneBuff->phyAddr[2], pstPlaneBuff->u32Stride[0], pstPlaneBuff->u32Stride[1], pstPlaneBuff->u32Stride[2]);
                    }
                }
            }
            else if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1)
            {
                pstPlaneBuff = &pstOutputBuffInfo->stPlaneBuffInfo[0];
                ISP_DBG_PRINT(626, "phyAddr[%llx.%llx,%llx],u32Stride[%x,%x,%x]\n ", pstPlaneBuff->phyAddr[0], pstPlaneBuff->phyAddr[1], pstPlaneBuff->phyAddr[2], pstPlaneBuff->u32Stride[0], pstPlaneBuff->u32Stride[1], pstPlaneBuff->u32Stride[2]);
            }
        }
        else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            if (pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum != u32PlaneNum)
            {
                DBG_ERR(644, "dev%u chn %u passid%d, port %u, plane num err. chn num %u, plane num %u\n", pstChnRes->devId, pstChnRes->chnId, pstPassCommonRes->ePassId, u32PortId, u32PlaneNum, pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum);
                return 3;
            }
            if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 1)
            {
                ISP_DBG_PRINT(652, "chn %d, port %d buffertype %d, pixel %d, compress %d, width %d, height %d, phylayoutType %d, FrameScanMode %d \n ", pstOutputTask->u16ChnId, u32PortId, pstBufInfo->eBufType, pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->eCompressMode, pstOutputBuffInfo->stBufferRect.u16Width, pstOutputBuffInfo->stBufferRect.u16Height, pstOutputBuffInfo->ePhylayoutType, pstOutputBuffInfo->eFrameScanMode);
            }
        }
        else
        {
            DBG_ERR(663, "dev%u chn %u passid%d, port %u output buffer type %d err \n", pstChnRes->devId, pstChnRes->chnId, pstPassCommonRes->ePassId, u32PortId, pstOutputTask->pastOutputPortBufInfo[u32PortId]->eBufType);
            return 3;
        }
    }
    return 0;
}

MI_U32 MI_ISP_TRANS_PixelToBit(MI_SYS_PixelFormat_e ePixelFormat, MI_U32 u32FbcEnable, MI_U8 *pu8XOffsetAlign, MI_U32 *pu32PixelBit)
{
    MI_U32 u32PixelBit = 8;
    MI_SYS_DataPrecision_e eBitMode;

    if (MI_ISP_CHECK_InputYuvPixel(ePixelFormat))
    {
        u32PixelBit = 16;
    }
    else if (ePixelFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE && ePixelFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
    {
        eBitMode = (ePixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
        switch (eBitMode)
        {
            case E_MI_SYS_DATA_PRECISION_8BPP:
                u32PixelBit = 8;
                break;
            case E_MI_SYS_DATA_PRECISION_10BPP:
                u32PixelBit = 10;
                break;
            case E_MI_SYS_DATA_PRECISION_12BPP:
                u32PixelBit = 12;
                break;
            case E_MI_SYS_DATA_PRECISION_16BPP:
                u32PixelBit = 16;
                break;
            default:
                DBG_WRN(703, "BitMode %d not support\n", eBitMode);
                break;
        }
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB101010)
    {
        u32PixelBit = 32;
    }
    else
    {
        DBG_WRN(713, "not support format %u\n", ePixelFormat);
    }
    if (u32FbcEnable == 1)
    {
        u32PixelBit = 8;
        *pu8XOffsetAlign = 8;
    }
    else
    {
        *pu8XOffsetAlign = 2;
    }
    *pu32PixelBit = u32PixelBit;
    return u32PixelBit;
}

MI_S32 MI_ISP_TRANS_OverlapToOffset(MI_ISP_Overlap_e eOverlap, MI_U32 *pu32Offset)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;

    *pu32Offset = eOverlap << 7;
    *pu32Offset = pstModuleDbgAttr->s32ForceOverlap >= 0 ? pstModuleDbgAttr->s32ForceOverlap : *pu32Offset;
    return 0;
}

MI_S32 MI_ISP_TRANS_GetMhalInputMode(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e eInputPixel, ISP_InputMode_e *peInput)
{
    if (eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        if (eBindType != E_MI_SYS_BIND_TYPE_REALTIME)
        {
            DBG_ERR(769, "bind type %d no support \n", eBindType);
            return 0;
        }
        *peInput = E_ISP_INPUT_MODE_REALTIME_RAW_MODE;
        return 0;
    }
    if (eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eInputPixel - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY <= 2)
    {
        *peInput = E_ISP_INPUT_MODE_FRAMEBUF_YUV_MODE;
        return 0;
    }
    if (eInputPixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE < 59)
    {
        *peInput = E_ISP_INPUT_MODE_FRAMEBUF_RAW_MODE;
        return 0;
    }
    DBG_ERR(760, "bind frame mode, pixel %d, no support \n", eInputPixel);
    return 0;
}

MI_S32 MI_ISP_TRANS_ImplBufLayout(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_BufferLayout_e eBufLayout, MI_ISP_IMPL_BufLayout_e *peImplBufLayout)
{
    MI_ISP_IMPL_BufLayout_e eImplBufLayout;

    if (portId == 1)
    {
        eImplBufLayout = g_stIspModRes.pstModuleDbgAttr->s32BufLayout;
        if (eImplBufLayout - E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT > 2)
        {
            if (eBufLayout != E_MI_ISP_BUFFER_LAYOUT_ONE_FRAME)
            {
                if (eBufLayout == E_MI_ISP_BUFFER_LAYOUT_MULTI_PLANE)
                {
                    eImplBufLayout = E_MI_ISP_BUF_LAYOUT_MULTIPLANE;
                    *peImplBufLayout = eImplBufLayout;
                    return 0;
                }
                eImplBufLayout = E_MI_ISP_BUF_LAYOUT_NORMAL;
                *peImplBufLayout = eImplBufLayout;
                return 0;
            }
            eImplBufLayout = E_MI_ISP_BUF_LAYOUT_NORMAL;
            if (pstChnRes->u32MultidevTotalPlanenum <= 1)
            {
                *peImplBufLayout = eImplBufLayout;
                return 0;
            }
            if ((pstChnRes->stSubChnRes[0].stOrgIspChnParam.eRot & ~E_MI_SYS_ROTATE_180) == E_MI_SYS_ROTATE_90)
            {
                eImplBufLayout = E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM;
                *peImplBufLayout = eImplBufLayout;
                return 0;
            }
            eImplBufLayout = E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT;
            *peImplBufLayout = eImplBufLayout;
            return 0;
        }
        if (pstChnRes->u32MultidevTotalPlanenum > 1)
        {
            *peImplBufLayout = eImplBufLayout;
            return 0;
        }
        ISP_PROC_PRINT("[WRN!!!]dev %d,chn %d,port %d,Planenum %d,ModparamBufLayout %d invalid,default use %d\n", pstChnRes->devId, pstChnRes->chnId, 1, pstChnRes->u32MultidevTotalPlanenum, eImplBufLayout, 0);
    }
    eImplBufLayout = E_MI_ISP_BUF_LAYOUT_NORMAL;
    *peImplBufLayout = eImplBufLayout;
    return 0;
}

MI_S32 MI_ISP_TRANS_BindTypeToFrameType(MI_U16 u16BindMode, MI_SYS_FrameData_PhySignalType *pePhylayoutType)
{
    if (u16BindMode == 8)
    {
        *pePhylayoutType = AUTOSYNC_FRAME_DATA;
        return 0;
    }
    if (u16BindMode == 16)
    {
        *pePhylayoutType = RINGBUF_FRAME_DATA;
        return 0;
    }
    if (u16BindMode == 4)
    {
        *pePhylayoutType = REALTIME_FRAME_DATA;
        return 0;
    }
    *pePhylayoutType = NORMAL_FRAME_DATA;
    return 0;
}

MI_S32 MI_ISP_TRANS_LayOutToExtDmaType(MI_SYS_FrameData_PhySignalType ePhylayoutType, ISP_OutWdmaType_e *peExtDmaType)
{

    if (ePhylayoutType == NORMAL_FRAME_DATA)
    {
        *peExtDmaType = E_ISP_OUT_WDMA_TYPE_NORMAL;
        return 0;
    }
    if (ePhylayoutType == AUTOSYNC_FRAME_DATA)
    {
        *peExtDmaType = E_ISP_OUT_WDMA_TYPE_AUTOSYNC;
        return 0;
    }
    DBG_ERR(875, "ePhylayoutType %d, err \n", ePhylayoutType);
    return MI_ERR_ISP_ILLEGAL_PARAM;
}

MI_S32 MI_ISP_TRANS_MhalChnIdToSubChnId(MI_ISP_IMPL_ChnRes_t *pstMainChnRes, MI_U32 u32MhalDevId, MI_U32 u32MhalChnId, MI_U32 *pu32SubChnId)
{
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_U32 u32PlaneIndex;

    for (u32PlaneIndex = 0; u32PlaneIndex < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        if (MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIndex, &pstSubChnRes) != 0)
        {
            DBG_ERR(894, "32PlaneIndex %u,  FindSucChnResFromPlaneIndex failed\n", u32PlaneIndex);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
        if (pstSubChnRes->u32MhalChnId == u32MhalChnId && pstSubChnRes->u32MhalDevId == u32MhalDevId)
        {
            *pu32SubChnId = pstSubChnRes->u32SubChnId;
            return 0;
        }
    }
    return 0;
}

MI_BOOL MI_ISP_TRANS_GetStrideAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16StrideAlign)
{
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
        {
            *pu16StrideAlign = 32;
            return 1;
        }
        *pu16StrideAlign = 16;
        return 1;
    }
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
    {
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        {
            *pu16StrideAlign = 64;
            return 1;
        }
        *pu16StrideAlign = 1;
        DBG_ERR(937, " compress mode %d not support pixelformat %d \n", 5, ePixelFormat);
        return 0;
    }
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
    {
        *pu16StrideAlign = 2;
        return 1;
    }
    if (eCompressMode != E_MI_SYS_COMPRESS_MODE_SFBC0)
    {
        *pu16StrideAlign = 1;
        DBG_ERR(961, "not support compress mode %d \n", eCompressMode);
        return 0;
    }
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
    {
        *pu16StrideAlign = 96;
        return 1;
    }
    *pu16StrideAlign = 1;
    DBG_ERR(954, " compress mode %d not support pixelformat %d \n", 7, ePixelFormat);
    return 0;
}

MI_S32 MI_ISP_TRANS_VifMetaInfoToDrvType(MI_U32 u32MetaDataTypeMask, ISP_StaConfig_t *pStaCfg)
{
    MI_U32 i;

    pStaCfg->vifStaCfg.staModeMask = 0;
    for (i = 0; i < 6; i++)
    {
        if (((1 << i) & u32MetaDataTypeMask) != 0)
        {
            switch (i)
            {
                case 2:
                    pStaCfg->vifStaCfg.staModeMask |= E_ISP_VIF_STA_MODE_AE;
                    pStaCfg->vifStaCfg.aeMetaIndex = 2;
                    break;
                case 3:
                    pStaCfg->vifStaCfg.staModeMask |= E_ISP_VIF_STA_MODE_AWB;
                    pStaCfg->vifStaCfg.awbMetaIndex = 3;
                    break;
                case 4:
                    pStaCfg->vifStaCfg.staModeMask |= E_ISP_VIF_STA_MODE_AF;
                    pStaCfg->vifStaCfg.afMetaIndex = 4;
                    break;
                case 5:
                    pStaCfg->vifStaCfg.staModeMask |= E_ISP_VIF_STA_MODE_HISTO;
                    pStaCfg->vifStaCfg.histoMetaIndex = 5;
                    break;
                default:
                    DBG_INFO(1008, "MetaDataTypeMask %d,isp not need config\n", u32MetaDataTypeMask);
            }
        }
    }
    return 0;
}
