#ifdef MI_ISP_IMPL_C

MI_S32 MI_ISP_TRANS_MiSegToMhal(MI_ISP_InternalSeg_e eMiSeg, MHalIspSegPos_e *peMhalSeg)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eMiSeg)
    {
        case E_MI_ISP_SEG_INVALID:
            *peMhalSeg = E_MHAL_ISP_SEG_NONE;
            break;
        case E_MI_ISP_SEG_HDR:
            *peMhalSeg = E_MHAL_ISP_SEG_1;
            break;
        case E_MI_ISP_SEG_3DNR:
            *peMhalSeg = E_MHAL_ISP_SEG_2;
            break;
        case E_MI_ISP_SEG_WDR:
            *peMhalSeg = E_MHAL_ISP_SEG_3;
            break;
        case E_MI_ISP_SEG_RGB2YUV:
            *peMhalSeg = E_MHAL_ISP_SEG_4;
            break;
        case E_MI_ISP_SEG_MAX:
            *peMhalSeg = E_MHAL_ISP_SEG_MAX;
            break;
        default:
            DBG_ERR(48, "eMiSeg %d Over Range \n", eMiSeg);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_SegToFuncNodeMaskAndSkipPass(MHalIspSegPos_e eFromSeg, MHalIspSegPos_e eToSeg, MI_ISP_CustSegMode_e eSegMode, MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPrePassCommonRes = &pstChnRes->stIspPrePassRes.stPassCommonRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPostPassCommonRes = &pstChnRes->stIspPostPassRes.stPassCommonRes;
    MI_S32 s32Ret = MI_SUCCESS;

    if (eSegMode == E_MI_ISP_CUST_SEG_MODE_NONE)
    {
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = &pstChnRes->stIspPrePassRes.stPassCommonRes;

        pstChnRes->u32SkipPass = (1 << E_MI_ISP_USER_PASSID) | (1 << E_MI_ISP_POST_PASSID);
        pstPassCommonRes->u32PassSegFuncMask = 0x3ff;
    }
    else if (eSegMode == E_MI_ISP_CUST_SEG_MODE_REPLACE)
    {
        if (eFromSeg == E_MHAL_ISP_SEG_1 && eToSeg == E_MHAL_ISP_SEG_4)
        {
            DBG_ERR(74, "replace mode from seg1 to seg4, replace all not support \n");
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }

        pstChnRes->u32SkipPass = 0;
        switch (eFromSeg)
        {
            case E_MHAL_ISP_SEG_1:
                pstChnRes->u32SkipPass |= 1 << E_MI_ISP_PRE_PASSID;
                pstPrePassCommonRes->u32PassSegFuncMask = 0;
                pstPrePassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_MAX;
                pstPrePassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_MAX;
                break;
            case E_MHAL_ISP_SEG_2:
                pstPrePassCommonRes->u32PassSegFuncMask = 0;
                pstPrePassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
                pstPrePassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_1;
                break;
            case E_MHAL_ISP_SEG_3:
                pstPrePassCommonRes->u32PassSegFuncMask = 0;
                pstPrePassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
                pstPrePassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_2;
                break;
            case E_MHAL_ISP_SEG_4:
                pstPrePassCommonRes->u32PassSegFuncMask = 0;
                pstPrePassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
                pstPrePassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_3;
                break;
            default:
                DBG_ERR(105, "replace mode, from seg %d err \n");
                s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
                break;
        }

        switch (eToSeg)
        {
            case E_MHAL_ISP_SEG_1:
                pstPostPassCommonRes->u32PassSegFuncMask = 0;
                pstPostPassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_2;
                pstPostPassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_4;
                break;
            case E_MHAL_ISP_SEG_2:
                pstPostPassCommonRes->u32PassSegFuncMask = 0;
                pstPostPassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_3;
                pstPostPassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_4;
                break;
            case E_MHAL_ISP_SEG_3:
                pstPostPassCommonRes->u32PassSegFuncMask = 0;
                pstPostPassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_4;
                pstPostPassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_4;
                break;
            case E_MHAL_ISP_SEG_4:
                pstChnRes->u32SkipPass |= 1 << E_MI_ISP_POST_PASSID;
                pstPostPassCommonRes->u32PassSegFuncMask = 0;
                pstPostPassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_MAX;
                pstPostPassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_MAX;
                break;
            default:
                DBG_ERR(135, "replace mode, to seg %d err \n");
                s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
                break;
        }
    }
    else if (eSegMode == E_MI_ISP_CUST_SEG_MODE_INSERT)
    {
        if (eFromSeg == E_MHAL_ISP_SEG_NONE && eToSeg == E_MHAL_ISP_SEG_NONE)
        {
            DBG_ERR(145, "insert from/to all invalid");
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }

        if (eToSeg - eFromSeg != 1)
        {
            DBG_ERR(151, "insert mode, from/to must be adjacent, can use replace \n");
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }

        pstChnRes->u32SkipPass = 0;
        switch (eFromSeg)
        {
            case E_MHAL_ISP_SEG_NONE:
                pstChnRes->u32SkipPass |= 1 << E_MI_ISP_PRE_PASSID;
                pstPrePassCommonRes->u32PassSegFuncMask = 0;
                pstPrePassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_MAX;
                pstPrePassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_MAX;
                break;
            case E_MHAL_ISP_SEG_1:
                pstPrePassCommonRes->u32PassSegFuncMask = 0;
                pstPrePassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
                pstPrePassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_1;
                break;
            case E_MHAL_ISP_SEG_2:
                pstPrePassCommonRes->u32PassSegFuncMask = 0;
                pstPrePassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
                pstPrePassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_2;
                break;
            case E_MHAL_ISP_SEG_3:
                pstPrePassCommonRes->u32PassSegFuncMask = 0;
                pstPrePassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
                pstPrePassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_3;
                break;
            default:
                DBG_ERR(183, "insert mode, from seg %d err, seg4 can not write data\n");
                s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
                break;
        }

        switch (eToSeg)
        {
            case E_MHAL_ISP_SEG_NONE:
                pstChnRes->u32SkipPass |= 1 << E_MI_ISP_POST_PASSID;
                pstPostPassCommonRes->u32PassSegFuncMask = 0;
                pstPostPassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_MAX;
                pstPostPassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_MAX;
                break;
            case E_MHAL_ISP_SEG_2:
                pstPostPassCommonRes->u32PassSegFuncMask = 0;
                pstPostPassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_2;
                pstPostPassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_4;
                break;
            case E_MHAL_ISP_SEG_3:
                pstPostPassCommonRes->u32PassSegFuncMask = 0;
                pstPostPassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_3;
                pstPostPassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_4;
                break;
            case E_MHAL_ISP_SEG_4:
                pstPostPassCommonRes->u32PassSegFuncMask = 0;
                pstPostPassCommonRes->stPassSeg.eFrom = E_MHAL_ISP_SEG_4;
                pstPostPassCommonRes->stPassSeg.eTo = E_MHAL_ISP_SEG_4;
                break;
            default:
                DBG_ERR(213, "insert mode, to seg %d err, seg1 cannot read data \n");
                s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
                break;
        }
    }

    if (pstPrePassCommonRes->u32PassSegFuncMask & pstPostPassCommonRes->u32PassSegFuncMask)
    {
        DBG_ERR(221, "reason seg err, prepass funcmask %d, postpass funcmask %d overlay\n",
                pstPrePassCommonRes->u32PassSegFuncMask, pstPostPassCommonRes->u32PassSegFuncMask);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_FuncToPassId(MI_ISP_IMPL_FuncNode_e eFuncNode, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e *pePassId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_PassCommonRes_t *pstPrePassCommonRes = &pstChnRes->stIspPrePassRes.stPassCommonRes;
    MI_ISP_IMPL_PassCommonRes_t *pstPostPassCommonRes = &pstChnRes->stIspPostPassRes.stPassCommonRes;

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
        DBG_WRN(250, "prepass funcmask 0x%x, postpass funcmask 0x%x, not support funcnode 0x%x \n",
                pstPrePassCommonRes->u32PassSegFuncMask, pstPostPassCommonRes->u32PassSegFuncMask, eFuncNode);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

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
        DBG_ERR(308, "ROT %d, mirror %d, flip %d err param \n", eRot, bMirror, bFlip);
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_ISP_TRANS_PixelFormatToBayerBitId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_ISP_PIXEL_IS_BAYER(eSysPixelFormat))
    {
        DBG_ERR(320, "sys Pixel %d err\n", eSysPixelFormat);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    *peBitMode = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
    *peBayerId = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_MIBayerBitToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eBayerId)
    {
        case E_MI_SYS_PIXEL_BAYERID_RG:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG;
            break;
        case E_MI_SYS_PIXEL_BAYERID_GR:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_GR;
            break;
        case E_MI_SYS_PIXEL_BAYERID_BG:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_BG;
            break;
        case E_MI_SYS_PIXEL_BAYERID_GB:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_GB;
            break;
        case E_MI_SYS_PIXEL_RGBIR_R0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_R0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_B0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_B0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G1:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G1;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G2:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G2;
            break;
        case E_MI_SYS_PIXEL_RGBIR_I0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_I0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G3:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G3;
            break;
        case E_MI_SYS_PIXEL_RGBIR_I1:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_I1;
            break;
        default:
            DBG_ERR(373, "sys pixel format %d err\n", eBayerId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            break;
    }

    switch (eBitMode)
    {
        case E_MI_SYS_DATA_PRECISION_8BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_8BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_10BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_10BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_12BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_12BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_14BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_14BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_16BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
            break;
        default:
            DBG_ERR(396, "sys eBitMode %d err\n", eBitMode);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_PixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
    {
        *peMhalPixel = (MHalPixelFormat_e)eSysPixelFormat;
        *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
    }
    else if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
             || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *peMhalPixel = (MHalPixelFormat_e)eSysPixelFormat;
        *peMhalPre = E_MHAL_DATA_PRECISION_12BPP;
    }
    else if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888)
    {
        *peMhalPixel = E_MHAL_PIXEL_FRAME_ARGB8888;
        *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
    }
    else if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_RGB101010)
    {
        *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB101010;
        *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
    }
    else
    {
        if (MI_ISP_TRANS_PixelFormatToBayerBitId(eSysPixelFormat, &eBayerId, &eBitMode) != MI_SUCCESS)
        {
            DBG_ERR(440, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        }

        if (MI_ISP_TRANS_MIBayerBitToMhal(eBayerId, eBitMode, peMhalPixel, peMhalPre) != MI_SUCCESS)
        {
            DBG_ERR(446, "Trans bayerid %d, bitmode %d To mhal Fail\n", eBayerId, eBitMode);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_SysInputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                   mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32PlaneNum = pstChnRes->u32MultidevTotalPlanenum;
    MI_U8 u8PlaneId = 0;

    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = &pstChnRes->stSubChnRes[0];
        MI_U16 u16Height = (pstFrameData->ePhylayoutType == NORMAL_FRAME_DATA
                            && pstSubChnRes->stOrgIspChnParam.eHDRType != E_MI_ISP_HDR_TYPE_OFF)
                               ? pstFrameData->stContentCropWindow.u16Height / 2
                               : pstFrameData->stContentCropWindow.u16Height;
        MI_U32 u32OverlapOffset = 0;

        if (u32PlaneNum > 2)
        {
            DBG_ERR(476, "dev%d, chn%d passid%d input Buff Type %d, only support one channel, totalSubChnNum %d \n",
                    pstChnRes->devId, pstInputTask->u32ChnId, pstPassCommonRes->ePassId,
                    pstInputTask->pastInputPortBufInfo[0]->eBufType, u32PlaneNum);
            return E_MI_SYS_TASK_DROP;
        }

        MI_ISP_TRANS_OverlapToOffset(pstChnRes->eOverlap, &u32OverlapOffset);
        pstInputBuffInfo->stBufferRect = pstFrameData->stContentCropWindow;
        pstInputBuffInfo->stBufferRect.u16Height = u16Height;
        pstInputBuffInfo->ePixelFormat = pstFrameData->ePixelFormat;
        pstInputBuffInfo->eCompressMode = pstFrameData->eCompressMode;
        pstInputBuffInfo->ePhylayoutType = pstFrameData->ePhylayoutType;
        pstInputBuffInfo->eFrameScanMode = pstFrameData->eFrameScanMode;
        pstInputBuffInfo->stBufferRect.u16Width = pstFrameData->stContentCropWindow.u16Width / u32PlaneNum + u32OverlapOffset;

        for (u8PlaneId = 0; u8PlaneId < u32PlaneNum; u8PlaneId++)
        {
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].u64MetaInfo =
                pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg & ~(1ULL << 60);
            memcpy(pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].u32Stride, pstFrameData->u32Stride, sizeof(pstFrameData->u32Stride));
            memcpy(pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].phyAddr, pstFrameData->phyAddr, sizeof(pstFrameData->phyAddr));
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].u32PlaneXoffset =
                u8PlaneId ? pstFrameData->stContentCropWindow.u16Width / u32PlaneNum - u32OverlapOffset : 0;
        }

        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 514,
                   "chn %d, buffertype %d, pixel %d, compress %d, width %d, height % d, phylayoutType % d, FrameScanMode %d \n ",
                   pstInputTask->u32ChnId, pstInputTask->pastInputPortBufInfo[0]->eBufType, pstInputBuffInfo->ePixelFormat,
                   pstInputBuffInfo->eCompressMode, pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stBufferRect.u16Height,
                   pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eFrameScanMode);
    }
    else if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_FrameDataSubPlane_t *pstFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[0];
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = &pstChnRes->stSubChnRes[0];
        MI_U16 u16Height = pstSubChnRes->stOrgIspChnParam.eHDRType != E_MI_ISP_HDR_TYPE_OFF ? pstFrameData->u16Height / 2
                                                                                            : pstFrameData->u16Height;

        if (pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.u8SubPlaneNum != u32PlaneNum)
        {
            DBG_ERR(533, "dev%d, chn%d passid%d input Buff Type %d, totalSubChn Num %d, Buffer plane Num %d \n", pstChnRes->devId,
                    pstInputTask->u32ChnId, pstPassCommonRes->ePassId, pstInputTask->pastInputPortBufInfo[0]->eBufType, u32PlaneNum,
                    pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.u8SubPlaneNum);
            return E_MI_SYS_TASK_DROP;
        }

        pstInputBuffInfo->stBufferRect.u16X = 0;
        pstInputBuffInfo->stBufferRect.u16Y = 0;
        pstInputBuffInfo->stBufferRect.u16Width = pstFrameData->u16Width;
        pstInputBuffInfo->stBufferRect.u16Height = u16Height;
        pstInputBuffInfo->ePixelFormat = pstFrameData->ePixelFormat;
        pstInputBuffInfo->eCompressMode = pstFrameData->eCompressMode;
        pstInputBuffInfo->ePhylayoutType = NORMAL_FRAME_DATA;
        pstInputBuffInfo->eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;

        for (u8PlaneId = 0; u8PlaneId < MI_SYS_MAX_SUB_PLANE_CNT; u8PlaneId++)
        {
            MI_SYS_FrameDataSubPlane_t *pstFrameData =
                &pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[u8PlaneId];

            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].u64MetaInfo = pstFrameData->u64FrameId;
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].u32Stride[0] = pstFrameData->u16Stride[0];
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].u32Stride[1] = pstFrameData->u16Stride[1];
            memcpy(pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].phyAddr, pstFrameData->phyAddr, sizeof(pstFrameData->phyAddr));
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneId].u32PlaneXoffset = 0;
        }

        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 561,
                   "chn %d, buffertype %d, pixel %d, compress %d, width %d, height % d, phylayoutType % d, FrameScanMode %d \n ",
                   pstInputTask->u32ChnId, pstInputTask->pastInputPortBufInfo[0]->eBufType, pstInputBuffInfo->ePixelFormat,
                   pstInputBuffInfo->eCompressMode, pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stBufferRect.u16Height,
                   pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eFrameScanMode);
    }
    else
    {
        DBG_ERR(571, "dev%d chn %d passid%d, input buffer type %d err \n", pstChnRes->devId, pstInputTask->u32ChnId,
                pstPassCommonRes->ePassId, pstInputTask->pastInputPortBufInfo[0]->eBufType);
        return E_MI_SYS_TASK_DROP;
    }

    pstInputBuffInfo->bCrcCheck = pstInputTask->pastInputPortBufInfo[0]->bCrcCheck;
    pstInputBuffInfo->stInputWinAlign.u16Width = 2;
    pstInputBuffInfo->stInputWinAlign.u16Height = 2;

    if (MI_ISP_PLATFORM_GetStrideAlign(pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, &pstInputBuffInfo->u16InputStrideAlign)
        != TRUE)
    {
        DBG_ERR(585, "SrcPixel %d CompressMode %d, Get the wrong strideAlign %d\n", pstInputBuffInfo->ePixelFormat,
                pstInputBuffInfo->eCompressMode, pstInputBuffInfo->u16InputStrideAlign);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_TRANS_CalcOutputAddrShift(MI_SYS_FrameData_t *pstOutputFrameData, MI_U32 u32MultiNum, MI_U32 u32PlaneIndex,
                                                       MI_ISP_IMPL_BufLayout_e eBufLayout, MI_U32 *pu32YaddrShift, MI_U32 *pu32CaddrShift)
{
    MI_U32 u32Stride = pstOutputFrameData->u32Stride[0];
    MI_U32 u16Width, u16Height;

    if (eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
    {
        u16Width = pstOutputFrameData->u16Width / u32MultiNum;
        u16Height = pstOutputFrameData->u16Height;
    }
    else if (eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
    {
        u16Width = pstOutputFrameData->u16Width;
        u16Height = pstOutputFrameData->u16Height / u32MultiNum;
    }
    else
    {
        *pu32YaddrShift = 0;
        *pu32CaddrShift = 0;
        return MI_SUCCESS;
    }

    if (pstOutputFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        *pu32YaddrShift = eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT ? u32PlaneIndex * u16Width
                                                                            : u32PlaneIndex * u32Stride * u16Height;
        *pu32CaddrShift = eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT ? u32PlaneIndex * u16Width
                                                                            : u32PlaneIndex * u32Stride * (u16Height / 2);
    }
    else if (pstOutputFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        *pu32YaddrShift = eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT ? u32PlaneIndex * u16Width
                                                                            : u32PlaneIndex * u32Stride * u16Height;
        *pu32CaddrShift = *pu32YaddrShift;
    }
    else if (pstOutputFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        *pu32YaddrShift = eBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT ? u32PlaneIndex * u16Width
                                                                            : u32PlaneIndex * u32Stride * u16Height;
        *pu32CaddrShift = 0;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                    mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32PlaneNum = pstChnRes->u32MultidevTotalPlanenum;
    MI_U8 u8PlaneId = 0;
    MI_U8 u8PortId = 0;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;

    for (u8PortId = 0; u8PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[u8PortId];
            MI_ISP_IMPL_BuffInfo_t *pstOutputBuffInfo = &pstOutputPortRes->stOutputBuffInfo;

            pstOutputBuffInfo->bCrcCheck = pstOutputTask->pastOutputPortBufInfo[u8PortId]->bCrcCheck;
            if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                MI_SYS_FrameData_t *pstOutputPortFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;
                MI_U32 u32OutDmaYaddrShift = 0, u32OutDmaCaddrShift = 0;

                pstOutputBuffInfo->eCompressMode = pstOutputPortFrameData->eCompressMode;
                pstOutputBuffInfo->eFrameScanMode = pstOutputPortFrameData->eFrameScanMode;
                pstOutputBuffInfo->ePhylayoutType = pstOutputPortFrameData->ePhylayoutType;
                pstOutputBuffInfo->ePixelFormat = pstOutputPortFrameData->ePixelFormat;
                pstOutputBuffInfo->stBufferRect.u16Width = pstOutputPortFrameData->u16Width;
                pstOutputBuffInfo->stBufferRect.u16Height = pstOutputPortFrameData->u16Height;

                if (u8PortId == E_MI_ISP_OUTPUTPORT1)
                {
                    for (u8PlaneId = 0; u8PlaneId < u32PlaneNum; u8PlaneId++)
                    {
                        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u8PlaneId, &pstSubChnRes);
                        _MI_ISP_TRANS_CalcOutputAddrShift(pstOutputPortFrameData, pstChnRes->u32MultidevTotalPlanenum, u8PlaneId,
                                                          pstOutputPortRes->eIspBufLayout, &u32OutDmaYaddrShift, &u32OutDmaCaddrShift);
                        pstOutputBuffInfo->stPlaneBuffInfo[u8PlaneId].phyAddr[0] = pstOutputPortFrameData->phyAddr[0] + u32OutDmaYaddrShift;
                        pstOutputBuffInfo->stPlaneBuffInfo[u8PlaneId].phyAddr[1] = pstOutputPortFrameData->phyAddr[1] + u32OutDmaCaddrShift;
                        pstOutputBuffInfo->stPlaneBuffInfo[u8PlaneId].phyAddr[2] = pstOutputPortFrameData->phyAddr[2];
                        memcpy(pstOutputBuffInfo->stPlaneBuffInfo[u8PlaneId].u32Stride, pstOutputPortFrameData->u32Stride,
                               sizeof(pstOutputPortFrameData->u32Stride));
                    }
                }
                else
                {
                    memcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstOutputPortFrameData->phyAddr, sizeof(pstOutputPortFrameData->phyAddr));
                    memcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstOutputPortFrameData->u32Stride,
                           sizeof(pstOutputPortFrameData->u32Stride));
                }

                MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 701,
                           "chn %d, port %d buffertype %d, pixel %d, compress %d, width %d, height %d, phylayoutType %d, FrameScanMode %d \n ",
                           pstOutputTask->u32ChnId, u8PortId, pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType,
                           pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->eCompressMode, pstOutputBuffInfo->stBufferRect.u16Width,
                           pstOutputBuffInfo->stBufferRect.u16Height, pstOutputBuffInfo->ePhylayoutType, pstOutputBuffInfo->eFrameScanMode);
            }
            else if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                MI_SYS_FrameDataMultiPlane_t *pstMutliPlaneData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameDataMultiPlane;

                if (pstMutliPlaneData->u8SubPlaneNum != u32PlaneNum)
                {
                    DBG_ERR(718, "dev%u chn %u passid%d, port %u, plane num err. chn num %u, plane num %u\n", pstChnRes->devId, pstChnRes->chnId,
                            pstPassCommonRes->ePassId, pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType, u32PlaneNum,
                            pstMutliPlaneData->u8SubPlaneNum);
                    return E_MI_SYS_TASK_DROP;
                }

                pstOutputBuffInfo->eCompressMode = pstMutliPlaneData->stSubPlanes[0].eCompressMode;
                pstOutputBuffInfo->eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                pstOutputBuffInfo->ePhylayoutType = NORMAL_FRAME_DATA;
                pstOutputBuffInfo->ePixelFormat = pstMutliPlaneData->stSubPlanes[0].ePixelFormat;
                pstOutputBuffInfo->stBufferRect.u16Height = pstMutliPlaneData->stSubPlanes[0].u16Height;
                pstOutputBuffInfo->stBufferRect.u16Width = pstMutliPlaneData->stSubPlanes[0].u16Width;

                for (u8PlaneId = 0; u8PlaneId < u32PlaneNum; u8PlaneId++)
                {
                    memcpy(pstOutputBuffInfo->stPlaneBuffInfo[u8PlaneId].phyAddr, pstMutliPlaneData->stSubPlanes[u8PlaneId].phyAddr,
                           sizeof(pstMutliPlaneData->stSubPlanes[u8PlaneId].phyAddr));
                    pstOutputBuffInfo->stPlaneBuffInfo[u8PlaneId].u32Stride[0] = pstMutliPlaneData->stSubPlanes[u8PlaneId].u16Stride[0];
                    pstOutputBuffInfo->stPlaneBuffInfo[u8PlaneId].u32Stride[1] = pstMutliPlaneData->stSubPlanes[u8PlaneId].u16Stride[1];
                }

                MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 742,
                           "chn %d, port %d buffertype %d, pixel %d, compress %d, width %d, height %d, phylayoutType %d, FrameScanMode %d \n ",
                           pstOutputTask->u32ChnId, u8PortId, pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType,
                           pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->eCompressMode, pstOutputBuffInfo->stBufferRect.u16Width,
                           pstOutputBuffInfo->stBufferRect.u16Height, pstOutputBuffInfo->ePhylayoutType, pstOutputBuffInfo->eFrameScanMode);
            }
            else
            {
                DBG_ERR(753, "dev%u chn %u passid%d, port %u output buffer type %d err \n", pstChnRes->devId, pstChnRes->chnId,
                        pstPassCommonRes->ePassId, pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType);
                return E_MI_SYS_TASK_DROP;
            }
        }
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
            case E_MI_SYS_DATA_PRECISION_14BPP:
                DBG_WRN(791, "E_MI_SYS_DATA_PRECISION_14BPP not support\n");
                break;
            case E_MI_SYS_DATA_PRECISION_16BPP:
                u32PixelBit = 16;
                break;
            default:
                break;
        }
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB101010)
    {
        u32PixelBit = 32;
    }
    else
    {
        DBG_WRN(807, "not support format %u\n", ePixelFormat);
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

inline void MI_ISP_TRANS_BayerIdToString(MI_SYS_BayerId_e eBayerId, char *sBayerId)
{
    strcpy(sBayerId, eBayerId == E_MI_SYS_PIXEL_BAYERID_RG    ? "RG"
                     : eBayerId == E_MI_SYS_PIXEL_BAYERID_GR  ? "GR"
                     : eBayerId == E_MI_SYS_PIXEL_BAYERID_BG  ? "BG"
                     : eBayerId == E_MI_SYS_PIXEL_BAYERID_GB  ? "GB"
                     : eBayerId == E_MI_SYS_PIXEL_RGBIR_R0    ? "R0"
                     : eBayerId == E_MI_SYS_PIXEL_RGBIR_G0    ? "G0"
                     : eBayerId == E_MI_SYS_PIXEL_RGBIR_B0    ? "B0"
                     : eBayerId == E_MI_SYS_PIXEL_RGBIR_G1    ? "G1"
                     : eBayerId == E_MI_SYS_PIXEL_RGBIR_G2    ? "G2"
                     : eBayerId == E_MI_SYS_PIXEL_RGBIR_I0    ? "I0"
                     : eBayerId == E_MI_SYS_PIXEL_RGBIR_G3    ? "G3"
                     : eBayerId == E_MI_SYS_PIXEL_RGBIR_I1    ? "I1"
                     : eBayerId == E_MI_SYS_PIXEL_BAYERID_MAX ? "MAX"
                                                              : "ERROR");
}

inline void MI_ISP_TRANS_PixelDataPrecToString(MI_SYS_DataPrecision_e eDataPre, char *sDataPre)
{
    strcpy(sDataPre, eDataPre == E_MI_SYS_DATA_PRECISION_8BPP    ? "8BPP"
                     : eDataPre == E_MI_SYS_DATA_PRECISION_10BPP ? "10BPP"
                     : eDataPre == E_MI_SYS_DATA_PRECISION_12BPP ? "12BPP"
                     : eDataPre == E_MI_SYS_DATA_PRECISION_14BPP ? "14BPP"
                     : eDataPre == E_MI_SYS_DATA_PRECISION_16BPP ? "16BPP"
                     : eDataPre == E_MI_SYS_DATA_PRECISION_MAX   ? "MAX"
                                                                 : "ERROR");
}

void MI_ISP_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    MI_S8 sBayerId[128] = {0};
    MI_S8 sDataPre[128] = {0};

    if (MI_ISP_PIXEL_IS_BAYER(ePixel))
    {
        MI_ISP_TRANS_BayerIdToString((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX, (char *)sBayerId);
        MI_ISP_TRANS_PixelDataPrecToString((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX, (char *)sDataPre);
    }

    if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        strcpy(sPixel, "YUV422YUYV");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        strcpy(sPixel, "YUV422UYVY");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
        strcpy(sPixel, "YUV422YVYU");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
        strcpy(sPixel, "YUV422VYUY");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB8888)
        strcpy(sPixel, "ARGB8888");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888)
        strcpy(sPixel, "ABGR8888");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_BGRA8888)
        strcpy(sPixel, "BGRA8888");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_RGB565)
        strcpy(sPixel, "RGB565");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB1555)
        strcpy(sPixel, "ARGB1555");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB4444)
        strcpy(sPixel, "ARGB4444");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_RGB101010)
        strcpy(sPixel, "RGB101010");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I2)
        strcpy(sPixel, "I2");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I4)
        strcpy(sPixel, "I4");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I8)
        strcpy(sPixel, "I8");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
        strcpy(sPixel, "YUV422SP");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        strcpy(sPixel, "YUV420SP");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
        strcpy(sPixel, "NV21");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420)
        strcpy(sPixel, "TILE420");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
        strcpy(sPixel, "YUV422P");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
        strcpy(sPixel, "YUV420P");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
        strcpy(sPixel, "MAX");
    else
        sprintf(sPixel, "%s_%s", sBayerId, sDataPre);
}

inline void MI_ISP_TRANS_BindTypeToString(MI_SYS_BindType_e eBindType, char *sBindType)
{
    strcpy(sBindType, eBindType == E_MI_SYS_BIND_TYPE_REALTIME      ? "Real"
                      : eBindType == E_MI_SYS_BIND_TYPE_HW_RING     ? "Ring"
                      : eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE  ? "Frame"
                      : eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC ? "HWASYNC"
                                                                    : "ERROR");
}

inline MI_S32 MI_ISP_TRANS_SensorBindIdToMhal(MI_ISP_BindSnrId_e eSensorBindId, MHalVpeSensorID_e *peMhalSnrBindId)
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
            DBG_ERR(935, "invalid eSensorBindId %d \n", eSensorBindId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

inline MI_S32 MI_ISP_TRANS_GetMhalInputSensorBind(MI_U32 u32SnrFlag, MHalVpeSensorID_e eSensorBindId, MHalVpeSensorID_e *peSensorBind)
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

inline MI_S32 MI_ISP_TRANS_MhalIspSensorBindIdToMhalSensor(MHalVpeSensorID_e eSnrBindId, MHal_SNR_PAD_ID_e *peMhalSnrBindId)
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
            DBG_ERR(991, "invalid eSensorBindId %d \n", eSnrBindId);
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

inline MI_S32 MI_ISP_TRANS_PortToWaitDoneNote(MI_ISP_IMPL_OutputPortId_e ePortId, MHalIspSegPos_e eLastSegPos, MI_BOOL bForceSeg1HdrOut,
                                              MHalIspWaitDoneNode_e *peWaitDone)
{
    MHalIspWaitDoneNode_e eWaitNode = E_MHAL_ISP_EVENT_NODE_NONE;

    switch (ePortId)
    {
        case E_MI_ISP_OUTPUTPORT0_REALSCL:
            eWaitNode = E_MHAL_ISP_EVENT_NODE_NONE;
            break;
        case E_MI_ISP_OUTPUTPORT1:
            if (eLastSegPos == E_MHAL_ISP_SEG_1)
            {
                eWaitNode = bForceSeg1HdrOut ? E_MHAL_ISP_EVENT_NODE_HDROUT : E_MHAL_ISP_EVENT_NODE_BF_3DNR;
            }
            else if (eLastSegPos == E_MHAL_ISP_SEG_2)
            {
                eWaitNode = E_MHAL_ISP_EVENT_NODE_BF_WDR;
            }
            else if (eLastSegPos == E_MHAL_ISP_SEG_3)
            {
                eWaitNode = E_MHAL_ISP_EVENT_NODE_BF_RGB2YUV;
            }
            else
            {
                eWaitNode = E_MHAL_ISP_EVENT_NODE_ISPOUT;
            }
            break;
        case E_MI_ISP_OUTPUTPORT2_IR:
            eWaitNode = E_MHAL_ISP_EVENT_NODE_IR;
            break;
        default:
            DBG_ERR(1055, "invalid ePortId %d \n", ePortId);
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
            DBG_ERR(1108, "bind frame mode, pixel %d, no support \n", eInputPixel);
        }
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        *peInput = E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE;
    }
    else
    {
        DBG_ERR(1117, "bind type %d no support \n", eBindType);
    }

    if (g_bMultiCamMode)
    {
        *peInput = E_MHAL_ISP_INPUT_MODE_REALTIME_MULTICAM_MODE;
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_ISP_TRANS_FrameInfo(MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_WindowSize_t *pstSize, MI_SYS_FrameData_PhySignalType *pSignalType,
                                     MI_SYS_PixelFormat_e *pePixelFormat)
{
    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstSize->u16Width = pstBufInfo->stFrameData.u16Width;
        pstSize->u16Height = pstBufInfo->stFrameData.u16Height;
        *pSignalType = pstBufInfo->stFrameData.ePhylayoutType;
        *pePixelFormat = pstBufInfo->stFrameData.ePixelFormat;
    }
    else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        pstSize->u16Width = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Width;
        pstSize->u16Height = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
        *pSignalType = NORMAL_FRAME_DATA;
        *pePixelFormat = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePixelFormat;
    }
    else
    {
        DBG_ERR(1148, "%s eBufType %d not support\n", pstBufInfo->eBufType);
        return MI_ERR_ISP_NOT_SUPPORT;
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
                DBG_KMSG("[WRN!!!]dev %d,chn %d,port %d,Planenum %d,ModparamBufLayout %d invalid,default use %d\n", pstChnRes->devId,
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

MI_S32 MI_ISP_TRANS_BindTypeToFrameType(MI_U32 u32BindMode, MI_SYS_FrameData_PhySignalType *pePhylayoutType)
{
    if (u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING || u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        *pePhylayoutType = RINGBUF_FRAME_DATA;
    }
    else if (u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        *pePhylayoutType = REALTIME_FRAME_DATA;
    }
    else
    {
        *pePhylayoutType = NORMAL_FRAME_DATA;
    }

    return MI_SUCCESS;
}

#endif
