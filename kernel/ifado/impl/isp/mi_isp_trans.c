#ifdef MI_ISP_IMPL_C

MI_S32 MI_ISP_TRANS_MiSegToMhal(MI_ISP_InternalSeg_e eMiSeg, MHalIspSegPos_e *peMhalSeg);
MI_S32 MI_ISP_TRANS_FindSnrFlagAndId(MI_U32 u32OrgSensorBindId, MI_U32 *pu32OrgSensorBindId, MI_U32 *pu32SnrFlag);
MI_S32 MI_ISP_TRANS_ImplBufLayout(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_BufferLayout_e eBufLayout,
                                  MI_ISP_IMPL_BufLayout_e *peImplBufLayout);
MI_S32 MI_ISP_TRANS_FuncToPassId(MI_ISP_IMPL_FuncNode_e eFuncNode, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e *pePassId)
{
    MI_S32                       s32Ret               = MI_SUCCESS;
    MI_ISP_IMPL_PassCommonRes_t *pstPrePassCommonRes  = MI_ISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_PRE_PASSID);
    MI_ISP_IMPL_PassCommonRes_t *pstPostPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_POST_PASSID);

    if (pstPrePassCommonRes->u32PassSegFuncMask & eFuncNode)
    {
        *pePassId = E_MI_ISP_PRE_PASSID;
    }
    else if (pstPostPassCommonRes->u32PassSegFuncMask & eFuncNode)
    {
        *pePassId = E_MI_ISP_POST_PASSID;
    }
    else
    {
        DBG_WRN(256, "prepass funcmask 0x%x, postpass funcmask 0x%x, not support funcnode 0x%x \n", pstPrePassCommonRes->u32PassSegFuncMask,
                pstPostPassCommonRes->u32PassSegFuncMask, eFuncNode);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    DBG_INFO(261, "prepass funcmask 0x%x, postpass funcmask 0x%x \n", pstPrePassCommonRes->u32PassSegFuncMask,
             pstPostPassCommonRes->u32PassSegFuncMask);
    return s32Ret;
}

static MI_S32 _MI_ISP_TRANS_CalcOutputAddrShiftAddr(MI_SYS_FrameData_t *pstOutputFrameData, MI_U32 u32MultiNum, MI_U32 u32PlaneShfit,
                                                    MI_ISP_IMPL_BufLayout_e eBufLayout, MI_U32 *pu32YaddrShift, MI_U32 *pu32CaddrShift)
{
    MI_U32 u32Width  = 0;
    MI_U32 u32Height = 0;
    MI_U32 u32Stride = 0;

    if (eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
    {
        u32Width  = pstOutputFrameData->u16Width / u32MultiNum;
        u32Height = pstOutputFrameData->u16Height;
    }
    else if (eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
    {
        u32Width  = pstOutputFrameData->u16Width;
        u32Height = pstOutputFrameData->u16Height / u32MultiNum;
    }
    else
    {
        *pu32YaddrShift = 0;
        *pu32CaddrShift = 0;
        return MI_SUCCESS;
    }

    u32Stride = pstOutputFrameData->u32Stride[0];

    if (pstOutputFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        *pu32YaddrShift = eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT ? u32PlaneShfit * u32Width : u32PlaneShfit * u32Stride * u32Height;
        *pu32CaddrShift = eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT ? u32PlaneShfit * u32Width : u32PlaneShfit * u32Stride * (u32Height / 2);
    }
    else if (pstOutputFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        *pu32YaddrShift = eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT ? u32PlaneShfit * u32Width : u32PlaneShfit * u32Stride * u32Height;
        *pu32CaddrShift = eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT ? u32PlaneShfit * u32Width : u32PlaneShfit * u32Stride * u32Height;
    }
    else if (pstOutputFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || pstOutputFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
             || pstOutputFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || pstOutputFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *pu32YaddrShift = eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT ? u32PlaneShfit * u32Width * 2 : u32PlaneShfit * u32Stride * u32Height;
        *pu32CaddrShift = 0;
    }
    else
    {
        DBG_ERR(674, "Not support this fmt! [%d]\n", pstOutputFrameData->ePixelFormat);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_TRANS_ParseInPutPortSideBandMsg(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                      mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_SYS_BufInfo_t *pstBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_U32 u32PlaneNum = 0;
    MI_U64 u64Type     = 0;
    MI_U8  u8PlaneIdx  = 0;

    if (!pstBufInfo)
    {
        DBG_WRN(400, "Not InputPort buff!\n");
        return MI_SUCCESS;
    }

    if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        return MI_SUCCESS;
    }

    u32PlaneNum = pstChnRes->u32MultidevTotalPlanenum;
    u64Type     = MI_ISP_SIDEBAND_TYPE(pstBufInfo->u64SidebandMsg);

    for (u8PlaneIdx = 0; u8PlaneIdx < u32PlaneNum; u8PlaneIdx++)
    {
        if (u64Type == 7)
        {
            MI_BUG_ON(412, MI_ISP_SIDEBAND_TYPE(pstBufInfo->u64SidebandMsg) != 7);
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneIdx].u64MetaInfo = (MI_U32)pstBufInfo->u64SidebandMsg;
        }
        else if (u64Type == 8)
        {
            MI_BUG_ON(417, MI_ISP_SIDEBAND_TYPE(pstBufInfo->u64SidebandMsg) != 8);
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneIdx].u64MetaInfo = pstBufInfo->u64SidebandMsg & 0x1ffffffffffffffULL;
        }

        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x20, 422, "SidebandMsgType: %llu, SidebandMsgData: %llx, MetaInfo: %llx \n",
                   u64Type, pstBufInfo->u64SidebandMsg, pstInputBuffInfo->stPlaneBuffInfo[u8PlaneIdx].u64MetaInfo);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_SegToFuncNodeMaskAndSkipPass(MHalIspSegPos_e eFromSeg, MHalIspSegPos_e eToSeg, MI_ISP_CustSegMode_e eSegMode,
                                                 MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32                       s32Ret               = MI_SUCCESS;
    MI_ISP_IMPL_PassCommonRes_t *pstPrePassCommonRes  = MI_ISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_PRE_PASSID);
    MI_ISP_IMPL_PassCommonRes_t *pstPostPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, E_MI_ISP_POST_PASSID);

    if (eSegMode == E_MI_ISP_CUST_SEG_MODE_NONE)
    {
        pstChnRes->u32SkipPass                  = (1 << E_MI_ISP_USER_PASSID) | (1 << E_MI_ISP_POST_PASSID);
        pstPrePassCommonRes->u32PassSegFuncMask = E_MI_ISP_FUNC_RDMA | E_MI_ISP_FUNC_ROT | E_MI_ISP_FUNC_3DNR | E_MI_ISP_FUNC_WDR
                                                  | E_MI_ISP_FUNC_RGB2YUV | E_MI_ISP_FUNC_DMA420;
    }
    if (pstPrePassCommonRes->u32PassSegFuncMask & pstPostPassCommonRes->u32PassSegFuncMask)
    {
        DBG_ERR(226, "reason seg err, prepass funcmask %d, postpass funcmask %d overlay\n", pstPrePassCommonRes->u32PassSegFuncMask,
                pstPostPassCommonRes->u32PassSegFuncMask);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    DBG_KMSG(233, "dev %d, chn %d, segmode %d, frome-to(%d-%d), skippass %d \n", pstChnRes->devId, pstChnRes->chnId, eSegMode, eFromSeg, eToSeg,
             pstChnRes->u32SkipPass);
    return s32Ret;
}

MI_S32 MI_ISP_TRANS_RotToMhalType(MI_ISP_ChnParam_t *pstIspChnParam, MHalVpeIspRotationType_e *peMhalIspRotType)
{
    MI_BOOL bMirror = pstIspChnParam->bMirror;
    MI_BOOL bFlip = pstIspChnParam->bFlip;
    MI_SYS_Rotate_e eRot = pstIspChnParam->eRot;

    if ((eRot == E_MI_SYS_ROTATE_NONE && bMirror == FALSE && bFlip == FALSE)
        || (eRot == E_MI_SYS_ROTATE_180 && bMirror == TRUE && bFlip == TRUE))
    {
        *peMhalIspRotType = E_MHAL_ISP_ROTATION_Off;
    }
    else if ((eRot == E_MI_SYS_ROTATE_90 && bMirror == FALSE && bFlip == FALSE)
             || (eRot == E_MI_SYS_ROTATE_270 && bMirror == TRUE && bFlip == TRUE))
    {
        *peMhalIspRotType = E_MHAL_ISP_ROTATION_90;
    }
    else if ((eRot == E_MI_SYS_ROTATE_180 && bMirror == FALSE && bFlip == FALSE)
             || (eRot == E_MI_SYS_ROTATE_NONE && bMirror == TRUE && bFlip == TRUE))
    {
        *peMhalIspRotType = E_MHAL_ISP_ROTATION_180;
    }
    else if ((eRot == E_MI_SYS_ROTATE_270 && bMirror == FALSE && bFlip == FALSE)
             || (eRot == E_MI_SYS_ROTATE_90 && bMirror == TRUE && bFlip == TRUE))
    {
        *peMhalIspRotType = E_MHAL_ISP_ROTATION_270;
    }
    else if ((eRot == E_MI_SYS_ROTATE_NONE && bMirror == TRUE && bFlip == FALSE)
             || (eRot == E_MI_SYS_ROTATE_180 && bMirror == FALSE && bFlip == TRUE))
    {
        *peMhalIspRotType = E_MHAL_ISP_MIRROR;
    }
    else if ((eRot == E_MI_SYS_ROTATE_NONE && bMirror == FALSE && bFlip == TRUE)
             || (eRot == E_MI_SYS_ROTATE_180 && bMirror == TRUE && bFlip == FALSE))
    {
        *peMhalIspRotType = E_MHAL_ISP_FLIP;
    }
    else if ((eRot == E_MI_SYS_ROTATE_90 && bMirror == TRUE && bFlip == FALSE)
             || (eRot == E_MI_SYS_ROTATE_270 && bMirror == FALSE && bFlip == TRUE))
    {
        *peMhalIspRotType = E_MHAL_ISP_ROTATION_90_MIRROR;
    }
    else if ((eRot == E_MI_SYS_ROTATE_270 && bMirror == TRUE && bFlip == FALSE)
             || (eRot == E_MI_SYS_ROTATE_90 && bMirror == FALSE && bFlip == TRUE))
    {
        *peMhalIspRotType = E_MHAL_ISP_ROTATION_270_MIRROR;
    }
    else
    {
        DBG_ERR(314, "ROT %d, mirror %d, flip %d err param \n", eRot, bMirror, bFlip);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_PixelFormatToBayerBitId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_ISP_PIXEL_IS_BAYER(eSysPixelFormat))
    {
        DBG_ERR(326, "sys Pixel %d err\n", eSysPixelFormat);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    *peBitMode = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
    *peBayerId = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_PixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_DataPrecision_e *peMiPre)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
    {
        *peMiPre = E_MI_SYS_DATA_PRECISION_16BPP;
    }
    else if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
             || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *peMiPre = E_MI_SYS_DATA_PRECISION_12BPP;
    }
    else if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888
             || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        *peMiPre = E_MI_SYS_DATA_PRECISION_16BPP;
    }
    else if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_RGB101010)
    {
        *peMiPre = E_MI_SYS_DATA_PRECISION_16BPP;
    }
    else if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        *peMiPre = E_MI_SYS_DATA_PRECISION_8BPP;
    }
    else
    {
        if (MI_ISP_TRANS_PixelFormatToBayerBitId(eSysPixelFormat, &eBayerId, &eBitMode) != MI_SUCCESS)
        {
            DBG_ERR(372, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        }
        *peMiPre = eBitMode;
    }

    return s32Ret;
}

MI_U32 MI_ISP_TRANS_PixelToBit(MI_SYS_PixelFormat_e ePixelFormat, MI_U32 u32FbcEnable, MI_U8 *pu8XOffsetAlign, MI_U32 *pu32PixelBit)
{
    MI_U32 u32PixelBit = 8;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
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
                DBG_WRN(894, "BitMode %d not support\n", eBitMode);
                break;
        }
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB101010)
    {
        u32PixelBit = 32;
    }
    else
    {
        DBG_WRN(904, "not support format %u\n", ePixelFormat);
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

MI_S32 MI_ISP_TRANS_SensorBindIdToMhal(MI_ISP_BindSnrId_e eSensorBindId, MHalVpeSensorID_e *peMhalSnrBindId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eSensorBindId)
    {
        case E_MI_ISP_SENSOR_INVALID:
            *peMhalSnrBindId = E_MHAL_VPE_SENSOR_INVALID;
            break;
        case E_MI_ISP_SENSOR0:
            *peMhalSnrBindId = E_MHAL_VPE_SENSOR0;
            break;
        case E_MI_ISP_SENSOR1:
            *peMhalSnrBindId = E_MHAL_VPE_SENSOR1;
            break;
        case E_MI_ISP_SENSOR2:
            *peMhalSnrBindId = E_MHAL_VPE_SENSOR2;
            break;
        case E_MI_ISP_SENSOR3:
            *peMhalSnrBindId = E_MHAL_VPE_SENSOR3;
            break;
        case E_MI_ISP_SENSOR4:
            *peMhalSnrBindId = E_MHAL_VPE_SENSOR4;
            break;
        case E_MI_ISP_SENSOR5:
            *peMhalSnrBindId = E_MHAL_VPE_SENSOR5;
            break;
        case E_MI_ISP_SENSOR6:
            *peMhalSnrBindId = E_MHAL_VPE_SENSOR6;
            break;
        case E_MI_ISP_SENSOR7:
            *peMhalSnrBindId = E_MHAL_VPE_SENSOR7;
            break;
        default:
            DBG_ERR(955, "invalid eSensorBindId %d \n", eSensorBindId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_GetMhalInputSensorBind(MI_U32 u32SnrFlag, MHalVpeSensorID_e eSensorBindId, MHalVpeSensorID_e *peSensorBind)
{
    if (u32SnrFlag == MI_ISP_SNR_FLAG_3A_STATS_ONLY)
    {
        *peSensorBind = E_MHAL_VPE_SENSOR_3A_STATS_ONLY;
    }
    else
    {
        *peSensorBind = eSensorBindId;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(MHalVpeSensorID_e eSnrBindId, MHal_SNR_PAD_ID_e *peMhalSnrBindId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eSnrBindId)
    {
        case E_MHAL_VPE_SENSOR_INVALID:
            *peMhalSnrBindId = E_MHAL_SNR_PAD_ID_NA;
            break;
        case E_MHAL_VPE_SENSOR0:
            *peMhalSnrBindId = E_MHAL_SNR_PAD_ID_0;
            break;
        case E_MHAL_VPE_SENSOR1:
            *peMhalSnrBindId = E_MHAL_SNR_PAD_ID_1;
            break;
        case E_MHAL_VPE_SENSOR2:
            *peMhalSnrBindId = E_MHAL_SNR_PAD_ID_2;
            break;
        case E_MHAL_VPE_SENSOR3:
            *peMhalSnrBindId = E_MHAL_SNR_PAD_ID_3;
            break;
        case E_MHAL_VPE_SENSOR4:
            *peMhalSnrBindId = E_MHAL_SNR_PAD_ID_4;
            break;
        case E_MHAL_VPE_SENSOR5:
            *peMhalSnrBindId = E_MHAL_SNR_PAD_ID_5;
            break;
        case E_MHAL_VPE_SENSOR6:
            *peMhalSnrBindId = E_MHAL_SNR_PAD_ID_6;
            break;
        case E_MHAL_VPE_SENSOR7:
            *peMhalSnrBindId = E_MHAL_SNR_PAD_ID_7;
            break;
        default:
            DBG_ERR(1011, "invalid eSensorBindId %d \n", eSnrBindId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_FindSnrFlagAndId(MI_U32 u32OrgSensorBindId, MI_U32 *pu32OrgSensorBindId, MI_U32 *pu32SnrFlag)
{
    *pu32SnrFlag = (u32OrgSensorBindId & MI_ISP_SNR_FLAG_3A_STATS_ONLY) ? MI_ISP_SNR_FLAG_3A_STATS_ONLY : 0;
    *pu32OrgSensorBindId = u32OrgSensorBindId & 0xff;

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_PortToWaitDoneNote(MI_ISP_IMPL_OutputPortId_e ePortId, MHalIspSegPos_e eLastSegPos, MI_BOOL bForceSeg1HdrOut,
                                       CommonIspWaitDoneNode_e *peWaitDone)
{
    CommonIspWaitDoneNode_e eWaitNode = E_COMMON_ISP_EVENT_NODE_NONE;

    switch (ePortId)
    {
        case E_MI_ISP_OUTPUTPORT0_REALSCL:
        case E_MI_ISP_OUTPUTPORT3_REALLDC:
            eWaitNode = E_COMMON_ISP_EVENT_NODE_NONE;
            break;
        case E_MI_ISP_OUTPUTPORT1:
            if (eLastSegPos == E_MHAL_ISP_SEG_1)
            {
                eWaitNode = bForceSeg1HdrOut ? E_COMMON_ISP_EVENT_NODE_HDROUT : E_COMMON_ISP_EVENT_NODE_BF_3DNR;
            }
            else if (eLastSegPos == E_MHAL_ISP_SEG_2)
            {
                eWaitNode = E_COMMON_ISP_EVENT_NODE_BF_WDR;
            }
            else if (eLastSegPos == E_MHAL_ISP_SEG_3)
            {
                eWaitNode = E_COMMON_ISP_EVENT_NODE_BF_RGB2YUV;
            }
            else
            {
                eWaitNode = E_COMMON_ISP_EVENT_NODE_ISPOUT;
            }
            break;
        case E_MI_ISP_OUTPUTPORT2_IR:
            eWaitNode = E_COMMON_ISP_EVENT_NODE_IR;
            break;
        default:
            DBG_ERR(1075, "invalid ePortId %d \n", ePortId);
            break;
    }

    *peWaitDone = eWaitNode;

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_OverlapToOffset(MI_ISP_Overlap_e eOverlap, MI_U32 *pu32Offset)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;

    switch (eOverlap)
    {
        case E_MI_ISP_OVERLAP_128:
            *pu32Offset = 128;
            break;
        case E_MI_ISP_OVERLAP_256:
            *pu32Offset = 256;
            break;
        default:
            *pu32Offset = 0;
            break;
    }

    if (pstModuleDbgAttr->s32ForceOverlap >= 0)
    {
        *pu32Offset = pstModuleDbgAttr->s32ForceOverlap;
    }

    return MI_SUCCESS;
}

#define MI_ISP_HDR_FRAME_CNT(ePhyType, eFusionType)                                                           \
    ((ePhyType) != NORMAL_FRAME_DATA                 ? 1                                                      \
     : (eFusionType) == E_MI_ISP_HDR_FUSION_TYPE_3TO1 ? 3                                                     \
     : (eFusionType) == E_MI_ISP_HDR_FUSION_TYPE_2TO1 ? 2                                                     \
                                                      : 1)

MI_S32 MI_ISP_TRANS_SysInputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                   mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_U32                   u32PlaneNum  = pstChnRes->u32MultidevTotalPlanenum;
    MI_U8                    u8PlaneId    = 0;
    MI_U16                   u16Height    = 0;
    MI_U32                   u32OverlapOffset = 0;
    MI_U32                   i            = 0;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = &pstChnRes->stSubChnRes[0];
    MI_SYS_BufInfo_t *       pstBufInfo   = pstInputTask->pastInputPortBufInfo[0];

    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstBufInfo->stFrameData;

        if (u32PlaneNum > MI_ISP_MAX_PLANE_NUM)
        {
            DBG_ERR(452, "dev%d, chn%d passid%d input Buff Type %d, only support one channel, totalSubChnNum %d \n", pstChnRes->devId,
                    pstInputTask->u16ChnId, pstPassCommonRes->ePassId, pstInputTask->pastInputPortBufInfo[0]->eBufType,
                    pstChnRes->u32MultidevTotalPlanenum);
            return E_MI_SYS_TASK_DROP;
        }
        u16Height = pstFrameData->stContentCropWindow.u16Height
                    / MI_ISP_HDR_FRAME_CNT(pstFrameData->ePhylayoutType, pstSubChnRes->stOrgIspChnParam.eHDRFusionType);
        MI_ISP_TRANS_OverlapToOffset(pstChnRes->eOverlap, &u32OverlapOffset);
        CamOsMemcpy(&pstInputBuffInfo->stBufferRect, &pstFrameData->stContentCropWindow, sizeof(MI_SYS_WindowRect_t));
        pstInputBuffInfo->stBufferRect.u16Height = u16Height;
        pstInputBuffInfo->ePixelFormat           = pstFrameData->ePixelFormat;
        pstInputBuffInfo->eCompressMode          = pstFrameData->eCompressMode;
        pstInputBuffInfo->ePhylayoutType         = pstFrameData->ePhylayoutType;
        pstInputBuffInfo->eFrameScanMode         = pstFrameData->eFrameScanMode;
        pstInputBuffInfo->u32SequenceNumber      = pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber;
        pstInputBuffInfo->stBufferRect.u16Width  = pstFrameData->stContentCropWindow.u16Width / u32PlaneNum + u32OverlapOffset;
        _MI_ISP_TRANS_ParseInPutPortSideBandMsg(pstChnRes, pstPassCommonRes, pstInputTask, pstInputBuffInfo);

        for (u8PlaneId = 0; u8PlaneId < u32PlaneNum; u8PlaneId++)
        {
            MI_ISP_IMPL_PlaneBuffInfo_t *pstPlaneBuff = &pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId];

            if (pstInputTask->pastInputPortBufInfo[0]->eDataSource == E_MI_MODULE_ID_VIF)
            {
                pstPlaneBuff->u32MetaDataTypeMask = pstFrameData->u32MetaDataTypeMask;
                for (i = 0; i < MI_ISP_ARRAY_SIZE(pstPlaneBuff->phyMetaDataAddr); i++)
                {
                    pstPlaneBuff->phyMetaDataAddr[i] = pstFrameData->phyMetaDataAddr[i];
                }
                CamOsMemcpy(pstPlaneBuff->u32MetaDataSize, pstFrameData->u32MetaDataSize, sizeof(pstPlaneBuff->u32MetaDataSize));
            }
            CamOsMemcpy(pstPlaneBuff->u32Stride, pstFrameData->u32Stride, sizeof(pstPlaneBuff->u32Stride));
            CamOsMemcpy(pstPlaneBuff->phyAddr, pstFrameData->phyAddr, sizeof(pstPlaneBuff->phyAddr));
            pstPlaneBuff->u32PlaneXoffset = u8PlaneId ? pstFrameData->stContentCropWindow.u16Width / u32PlaneNum - u32OverlapOffset : 0;
        }
    }
    else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_FrameDataSubPlane_t *pstSubPlane = &pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0];

        if (pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum != u32PlaneNum)
        {
            DBG_ERR(550, "dev%d, chn%d passid%d input Buff Type %d, totalSubChn Num %d, Buffer plane Num %d \n", pstChnRes->devId,
                    pstInputTask->u16ChnId, pstPassCommonRes->ePassId, pstInputTask->pastInputPortBufInfo[0]->eBufType,
                    pstChnRes->u32MultidevTotalPlanenum, pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.u8SubPlaneNum);
            return E_MI_SYS_TASK_DROP;
        }
        u16Height =
            pstSubPlane->u16Height / MI_ISP_HDR_FRAME_CNT(pstSubPlane->ePhySignalType, pstSubChnRes->stOrgIspChnParam.eHDRFusionType);
        pstInputBuffInfo->stBufferRect.u16X      = 0;
        pstInputBuffInfo->stBufferRect.u16Y      = 0;
        pstInputBuffInfo->stBufferRect.u16Width  = pstSubPlane->u16Width;
        pstInputBuffInfo->stBufferRect.u16Height = u16Height;
        pstInputBuffInfo->ePixelFormat           = pstSubPlane->ePixelFormat;
        pstInputBuffInfo->eCompressMode          = pstSubPlane->eCompressMode;
        pstInputBuffInfo->ePhylayoutType         = pstSubPlane->ePhySignalType;
        pstInputBuffInfo->eFrameScanMode         = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        for (u8PlaneId = 0; u8PlaneId < MI_SYS_MAX_SUB_PLANE_CNT; u8PlaneId++)
        {
            MI_ISP_IMPL_PlaneBuffInfo_t *pstPlaneBuff = &pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId];

            pstSubPlane                   = &pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[u8PlaneId];
            pstPlaneBuff->u64MetaInfo     = pstSubPlane->u64FrameId;
            pstPlaneBuff->u32Stride[0]    = pstSubPlane->u16Stride[0];
            pstPlaneBuff->u32Stride[1]    = pstSubPlane->u16Stride[1];
            CamOsMemcpy(pstPlaneBuff->phyAddr, pstSubPlane->phyAddr, sizeof(pstSubPlane->phyAddr));
            pstPlaneBuff->u32PlaneXoffset = 0;
        }
        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 587,
                   "chn %d, buffertype %d, pixel %d, compress %d, width %d, height % d, phylayoutType % d, FrameScanMode %d \n ",
                   pstInputTask->u16ChnId, pstInputTask->pastInputPortBufInfo[0]->eBufType, pstInputBuffInfo->ePixelFormat,
                   pstInputBuffInfo->eCompressMode, pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stBufferRect.u16Height,
                   pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eFrameScanMode);
    }
    else
    {
        DBG_ERR(597, "dev%d chn %d passid%d, input buffer type %d err \n", pstChnRes->devId, pstInputTask->u16ChnId, pstPassCommonRes->ePassId,
                pstInputTask->pastInputPortBufInfo[0]->eBufType);
        return E_MI_SYS_TASK_DROP;
    }

    pstInputBuffInfo->bCrcCheck                 = pstInputTask->pastInputPortBufInfo[0]->bCrcCheck;
    pstInputBuffInfo->u64SidebandMsg            = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
    pstInputBuffInfo->u16IrFlag                 = pstInputTask->pastInputPortBufInfo[0]->u32IrFlag;
    pstInputBuffInfo->stInputWinAlign.u16Width  = 2;
    pstInputBuffInfo->stInputWinAlign.u16Height = 2;
    if (MI_ISP_PLATFORM_GetStrideAlign(pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, &pstInputBuffInfo->u16InputStrideAlign)
        != TRUE)
    {
        DBG_ERR(613, "SrcPixel %d CompressMode %d, Get the wrong strideAlign %d\n", pstInputBuffInfo->ePixelFormat,
                pstInputBuffInfo->eCompressMode, pstInputBuffInfo->u16InputStrideAlign);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_GetMhalInputMode(MI_ISP_CustSegMode_e eCustSegMode, MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e eInputPixel,
                                     MHalIspTopInputMode_e *peInput)
{
    if (eCustSegMode == E_MI_ISP_CUST_SEG_MODE_INSERT || eCustSegMode == E_MI_ISP_CUST_SEG_MODE_REPLACE)
    {
        *peInput = E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DSP_MODE;
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        if (eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
            || eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
        {
            *peInput = E_MHAL_ISP_INPUT_MODE_FRAMEBUF_DVR_MODE;
        }
        else if (eInputPixel > E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE && eInputPixel < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
        {
            *peInput = E_MHAL_ISP_INPUT_MODE_FRAMEBUF_CAM_MODE;
        }
        else
        {
            DBG_ERR(1128, "bind frame mode, pixel %d, no support \n", eInputPixel);
        }
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        *peInput = E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE;
    }
    else
    {
        DBG_ERR(1137, "bind type %d no support \n", eBindType);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_ImplBufLayout(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_BufferLayout_e eBufLayout,
                                  MI_ISP_IMPL_BufLayout_e *peImplBufLayout)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_IMPL_BufLayout_e eImplBufLayout = E_MI_ISP_BUF_LAYOUT_NORMAL;

    if (portId == E_MI_ISP_OUTPUTPORT1)
    {
        if (pstModuleDbgAttr->s32BufLayout > E_MI_ISP_BUF_LAYOUT_NORMAL && pstModuleDbgAttr->s32BufLayout < E_MI_ISP_BUF_LAYOUT_MAX)
        {
            if (pstChnRes->u32MultidevTotalPlanenum > 1)
            {
                eImplBufLayout = pstModuleDbgAttr->s32BufLayout;
            }
            else
            {
                MI_ISP_KMSG("[WRN!!!]dev %d,chn %d,port %d,Planenum %d,ModparamBufLayout %d invalid,default use %d\n", pstChnRes->devId,
                         pstChnRes->chnId, portId, pstChnRes->u32MultidevTotalPlanenum, pstModuleDbgAttr->s32BufLayout, eImplBufLayout);
            }
        }
        else
        {
            switch (eBufLayout)
            {
                case E_MI_ISP_BUFFER_LAYOUT_ONE_FRAME:
                    eImplBufLayout = pstChnRes->u32MultidevTotalPlanenum > 1 ? E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT : E_MI_ISP_BUF_LAYOUT_NORMAL;
                    break;
                case E_MI_ISP_BUFFER_LAYOUT_MULTI_PLANE:
                    eImplBufLayout = E_MI_ISP_BUF_LAYOUT_MULTIPLANE;
                    break;
                default:
                    eImplBufLayout = E_MI_ISP_BUF_LAYOUT_NORMAL;
                    break;
            }
        }
    }

    *peImplBufLayout = eImplBufLayout;

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_BindTypeToFrameType(MI_U16 u16BindMode, MI_SYS_FrameData_PhySignalType *pePhylayoutType)
{
    if (u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        *pePhylayoutType = AUTOSYNC_FRAME_DATA;
    }
    else if (u16BindMode == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        *pePhylayoutType = RINGBUF_FRAME_DATA;
    }
    else if (u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        *pePhylayoutType = REALTIME_FRAME_DATA;
    }
    else
    {
        *pePhylayoutType = NORMAL_FRAME_DATA;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_VifMateInfoToMhalType(MI_U32 u32MetaDataTypeMask, MHalVpeIspPdafMode_e *peMhalPDAFMode, MI_U8 *pu8MhalSTAModeMask)
{
    MI_U32 u32Idx = 0;

    *pu8MhalSTAModeMask = 0;
    *peMhalPDAFMode     = E_MHAL_ISP_PDAF_Off;

    for (u32Idx = 0; u32Idx < 4; u32Idx++)
    {
        if (u32MetaDataTypeMask & (1 << u32Idx))
        {
            switch (u32Idx)
            {
                case 0:
                    *peMhalPDAFMode = E_MHAL_ISP_PDAF_On;
                    break;
                case 2:
                    *pu8MhalSTAModeMask |= 2;
                    break;
                case 3:
                    *pu8MhalSTAModeMask |= 1;
                    break;
                default:
                    DBG_INFO(1291, "MetaDataTypeMask %d,isp not need config\n", u32MetaDataTypeMask);
                    break;
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_LayOutToExtDmaType(MI_SYS_FrameData_PhySignalType ePhylayoutType, MHalVpeIspWDMAType_e *peExtDmaType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePhylayoutType)
    {
        case NORMAL_FRAME_DATA:
            *peExtDmaType = E_MHAL_ISP_WDMA_TYPE_NORMAL;
            break;
        case AUTOSYNC_FRAME_DATA:
            *peExtDmaType = E_MHAL_ISP_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC;
            break;
        default:
            DBG_ERR(1321, "ePhylayoutType %d, err \n", ePhylayoutType);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_FrameInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstBufInfo, MI_ISP_IMPL_BuffInfo_t *pstBuffInfo)
{
    MI_U32                       u32PlaneIdx   = 0;
    MI_ISP_IMPL_SubChnRes_t *    pstSubChnRes  = NULL;
    MI_ISP_IMPL_PlaneBuffInfo_t *pstPlaneBuff  = NULL;
    MI_SYS_FrameDataSubPlane_t * pstSubPlane   = NULL;

    pstBuffInfo->eCompressMode          = pstBufInfo->stFrameData.eCompressMode;
    pstBuffInfo->eFrameScanMode         = pstBufInfo->stFrameData.eFrameScanMode;
    pstBuffInfo->ePhylayoutType         = pstBufInfo->stFrameData.ePhylayoutType;
    pstBuffInfo->stBufferRect.u16Width  = pstBufInfo->stFrameData.u16Width;
    pstBuffInfo->stBufferRect.u16Height = pstBufInfo->stFrameData.u16Height;

    for (u32PlaneIdx = 0; u32PlaneIdx < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIdx++)
    {
        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            pstPlaneBuff                           = &pstBuffInfo->stPlaneBuffInfo[u32PlaneIdx];
            pstPlaneBuff->ePixelFormat             = pstBufInfo->stFrameData.ePixelFormat;
            pstPlaneBuff->u32BufSize               = pstBufInfo->stFrameData.u32BufSize;
            pstPlaneBuff->u16RingBufRealTotalHeight = pstBufInfo->stFrameData.u16RingBufRealTotalHeight;
            CamOsMemcpy(pstPlaneBuff->phyAddr, pstBufInfo->stFrameData.phyAddr, sizeof(pstPlaneBuff->phyAddr));
            CamOsMemcpy(pstPlaneBuff->u32Stride, pstBufInfo->stFrameData.u32Stride, sizeof(pstPlaneBuff->u32Stride));
        }
        else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIdx, &pstSubChnRes);
            pstSubPlane = &pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u32PlaneIdx];
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].ePixelFormat              = pstSubPlane->ePixelFormat;
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].u32BufSize                = pstSubPlane->u32BufSize;
            pstBuffInfo->ePhylayoutType                                                              = NORMAL_FRAME_DATA;
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].u16RingBufRealTotalHeight = pstSubPlane->u16Height;
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].phyAddr[0]                = pstSubPlane->phyAddr[0];
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].phyAddr[1]                = pstSubPlane->phyAddr[1];
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].u32Stride[0]              = pstSubPlane->u16Stride[0];
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].u32Stride[1]              = pstSubPlane->u16Stride[1];
        }
        else
        {
            DBG_ERR(728, "%s eBufType %d not support\n", __FUNCTION__, pstBufInfo->eBufType);
            return MI_ERR_ISP_NOT_SUPPORT;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                    mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32                       u32PlaneNum  = pstChnRes->u32MultidevTotalPlanenum;
    MI_U8                        u8PlaneId    = 0;
    MI_U32                       u32PortId    = 0;
    MI_ISP_IMPL_SubChnRes_t *    pstSubChnRes = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes;
    MI_ISP_IMPL_BuffInfo_t *     pstOutputBuffInfo;
    MI_SYS_BufInfo_t *           pstBufInfo;

    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortId];
        if (pstBufInfo == NULL)
        {
            continue;
        }
        pstOutputPortRes                     = &pstPassCommonRes->stOutputPortRes[u32PortId];
        pstOutputBuffInfo                    = &pstOutputPortRes->stOutputBuffInfo;
        pstOutputBuffInfo->bCrcCheck         = pstBufInfo->bCrcCheck;
        pstOutputBuffInfo->u32SequenceNumber = pstBufInfo->u32SequenceNumber;
        for (u8PlaneId = 0; u8PlaneId < u32PlaneNum; u8PlaneId++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u8PlaneId, &pstSubChnRes);
            MI_ISP_PASS_GetRealPLaneShfit(pstChnRes, pstSubChnRes);
            MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 760, "FrameplaneMode curPlane: %d, shift: %d !\n", u8PlaneId,
                       pstSubChnRes->u32PlaneIndexShift);
        }
        MI_ISP_TRANS_FrameInfo(pstChnRes, pstBufInfo, pstOutputBuffInfo);

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            MI_SYS_FrameData_t *pstFrameData       = &pstBufInfo->stFrameData;
            MI_U32              u32OutDmaYaddrShift = 0;
            MI_U32              u32OutDmaCaddrShift = 0;

            pstOutputBuffInfo->ePixelFormat = pstFrameData->ePixelFormat;
            if (u32PortId == E_MI_ISP_OUTPUTPORT1)
            {
                MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 774,
                           "chn %d, port %d buffertype %d, pixel %d, compress %d, width %d, height %d, phylayoutType %d, FrameScanMode %d, "
                           "SequenceNumber %d,crc %d\n ",
                           pstOutputTask->u16ChnId, u32PortId, pstOutputTask->pastOutputPortBufInfo[u32PortId]->eBufType,
                           pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->eCompressMode, pstOutputBuffInfo->stBufferRect.u16Width,
                           pstOutputBuffInfo->stBufferRect.u16Height, pstOutputBuffInfo->ePhylayoutType, pstOutputBuffInfo->eFrameScanMode,
                           pstOutputBuffInfo->u32SequenceNumber, pstOutputBuffInfo->bCrcCheck);
                for (u8PlaneId = 0; u8PlaneId < u32PlaneNum; u8PlaneId++)
                {
                    MI_ISP_IMPL_PlaneBuffInfo_t *pstPlaneBuff = &pstOutputBuffInfo->stPlaneBuffInfo[u8PlaneId];

                    MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u8PlaneId, &pstSubChnRes);
                    _MI_ISP_TRANS_CalcOutputAddrShiftAddr(pstFrameData, pstChnRes->u32MultidevTotalPlanenum, pstSubChnRes->u32PlaneIndexShift,
                                                          pstOutputPortRes->eIspBufLayout, &u32OutDmaYaddrShift, &u32OutDmaCaddrShift);
                    pstPlaneBuff->phyAddr[0]   = pstFrameData->phyAddr[0] + u32OutDmaYaddrShift;
                    pstPlaneBuff->phyAddr[1]   = pstFrameData->phyAddr[1] + u32OutDmaCaddrShift;
                    pstPlaneBuff->phyAddr[2]   = pstFrameData->phyAddr[2];
                    pstPlaneBuff->ePixelFormat = pstFrameData->ePixelFormat;
                    CamOsMemcpy(pstPlaneBuff->u32Stride, pstFrameData->u32Stride, sizeof(pstPlaneBuff->u32Stride));
                    MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 815,
                               "phyAddr[%llx.%llx,%llx],u32Stride[%llx,%llx,%llx]\n ", pstPlaneBuff->phyAddr[0], pstPlaneBuff->phyAddr[1],
                               pstPlaneBuff->phyAddr[2], pstPlaneBuff->u32Stride[0], pstPlaneBuff->u32Stride[1], pstPlaneBuff->u32Stride[2]);
                }
            }
            else
            {
                MI_ISP_IMPL_PlaneBuffInfo_t *pstPlaneBuff = &pstOutputBuffInfo->stPlaneBuffInfo[0];

                MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 803, "phyAddr[%llx.%llx,%llx],u32Stride[%llx,%llx,%llx]\n ",
                           pstPlaneBuff->phyAddr[0], pstPlaneBuff->phyAddr[1], pstPlaneBuff->phyAddr[2], pstPlaneBuff->u32Stride[0],
                           pstPlaneBuff->u32Stride[1], pstPlaneBuff->u32Stride[2]);
            }
        }
        else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            MI_SYS_FrameDataMultiPlane_t *pstMutliPlaneData = &pstBufInfo->stFrameDataMultiPlane;

            pstOutputBuffInfo->ePixelFormat = pstMutliPlaneData->stSubPlanes[0].ePixelFormat;
            if (pstMutliPlaneData->u8SubPlaneNum != u32PlaneNum)
            {
                DBG_ERR(835, "dev%u chn %u passid%d, port %u, plane num err. chn num %u, plane num %u\n", pstChnRes->devId, pstChnRes->chnId,
                        pstPassCommonRes->ePassId, pstOutputTask->pastOutputPortBufInfo[u32PortId]->eBufType, u32PlaneNum,
                        pstMutliPlaneData->u8SubPlaneNum);
                return E_MI_SYS_TASK_DROP;
            }
            MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 843,
                       "chn %d, port %d buffertype %d, pixel %d, compress %d, width %d, height %d, phylayoutType %d, FrameScanMode %d \n ",
                       pstOutputTask->u16ChnId, u32PortId, pstOutputTask->pastOutputPortBufInfo[u32PortId]->eBufType,
                       pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->eCompressMode, pstOutputBuffInfo->stBufferRect.u16Width,
                       pstOutputBuffInfo->stBufferRect.u16Height, pstOutputBuffInfo->ePhylayoutType, pstOutputBuffInfo->eFrameScanMode);
        }
        else
        {
            DBG_ERR(854, "dev%u chn %u passid%d, port %u output buffer type %d err \n", pstChnRes->devId, pstChnRes->chnId,
                    pstPassCommonRes->ePassId, pstOutputTask->pastOutputPortBufInfo[u32PortId]->eBufType);
            return E_MI_SYS_TASK_DROP;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_MhalChnIdToSubChnId(MI_ISP_IMPL_ChnRes_t *pstMainChnRes, MI_U32 u32MhalDevId, MI_U32 u32MhalChnId, MI_U32 *pu32SubChnId)
{
    MI_U32 u32PlaneIdx = 0;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;

    for (u32PlaneIdx = 0; u32PlaneIdx < pstMainChnRes->u32MultidevTotalPlanenum; u32PlaneIdx++)
    {
        if (MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes, u32PlaneIdx, &pstSubChnRes) != MI_SUCCESS)
        {
            DBG_ERR(1340, "32PlaneIndex %u,  FindSucChnResFromPlaneIndex failed\n", u32PlaneIdx);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }

        if (pstSubChnRes->u32MhalChnId == u32MhalChnId && pstSubChnRes->u32MhalDevId == u32MhalDevId)
        {
            *pu32SubChnId = pstSubChnRes->u32SubChnId;
            break;
        }
    }

    return MI_SUCCESS;
}

#endif
