#ifdef MI_ISP_IMPL_C

MI_S32 MI_ISP_TRANS_MiSegToMhal(MI_ISP_InternalSeg_e eMiSeg, MHalIspSegPos_e *peMhalSeg);
MI_S32 MI_ISP_TRANS_FindSnrFlagAndId(MI_U32 u32OrgSensorBindId, MI_U32 *pu32OrgSensorBindId, MI_U32 *pu32SnrFlag);
MI_S32 MI_ISP_TRANS_ImplBufLayout(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_BufferLayout_e eBufLayout,
                                  MI_ISP_IMPL_BufLayout_e *peImplBufLayout);
MI_S32 MI_ISP_TRANS_MiSegToMhal(MI_ISP_InternalSeg_e eMiSeg, MHalIspSegPos_e *peMhalSeg)
{
    MHalIspSegPos_e MVar1;

    switch (eMiSeg)
    {
        case E_MI_ISP_SEG_INVALID:
            *peMhalSeg = E_MHAL_ISP_SEG_NONE;
            return 0;
        case E_MI_ISP_SEG_HDR:
            MVar1 = E_MHAL_ISP_SEG_1;
            break;
        case E_MI_ISP_SEG_3DNR:
            MVar1 = E_MHAL_ISP_SEG_2;
            break;
        case E_MI_ISP_SEG_WDR:
            MVar1 = E_MHAL_ISP_SEG_3;
            break;
        case E_MI_ISP_SEG_RGB2YUV:
            MVar1 = E_MHAL_ISP_SEG_4;
            break;
        case E_MI_ISP_SEG_MAX:
            MVar1 = E_MHAL_ISP_SEG_MAX;
            break;
        default:
            DBG_ERR(48, "eMiSeg %d Over Range \n", eMiSeg);
            return -0x5ff87ffd;
    }
    *peMhalSeg = MVar1;
    return 0;
}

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
        DBG_WRN(0xfa, "prepass funcmask 0x%x, postpass funcmask 0x%x, not support funcnode 0x%x \n", pstPrePassCommonRes->u32PassSegFuncMask,
                pstPostPassCommonRes->u32PassSegFuncMask, eFuncNode);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    DBG_INFO(0xff, "prepass funcmask 0x%x, postpass funcmask 0x%x \n", pstPrePassCommonRes->u32PassSegFuncMask,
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
        DBG_ERR(0x2aa, "Not support this fmt! [%d]\n", pstOutputFrameData->ePixelFormat);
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
        DBG_WRN(0x189, "Not InputPort buff!\n");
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
            MI_BUG_ON(0x195, MI_ISP_SIDEBAND_TYPE(pstBufInfo->u64SidebandMsg) != 7);
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneIdx].u64MetaInfo = (MI_U32)pstBufInfo->u64SidebandMsg;
        }
        else if (u64Type == 8)
        {
            MI_BUG_ON(0x19a, MI_ISP_SIDEBAND_TYPE(pstBufInfo->u64SidebandMsg) != 8);
            pstInputBuffInfo->stPlaneBuffInfo[u8PlaneIdx].u64MetaInfo = pstBufInfo->u64SidebandMsg & 0x1ffffffffffffffULL;
        }

        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x20, 0x19f, "SidebandMsgType: %llu, SidebandMsgData: %llx, MetaInfo: %llx \n",
                   u64Type, pstBufInfo->u64SidebandMsg, pstInputBuffInfo->stPlaneBuffInfo[u8PlaneIdx].u64MetaInfo);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_SegToFuncNodeMaskAndSkipPass(MHalIspSegPos_e eFromSeg, MHalIspSegPos_e eToSeg, MI_ISP_CustSegMode_e eSegMode, MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_ISP_IMPL_PassCommonRes_t *pMVar1;
    MI_ISP_IMPL_PassCommonRes_t *pMVar2;
    MHalIspSegPos_e MVar5;
    MI_S32 MVar6;

    pMVar1 = MI_ISP_PASS_GetPassCommonRes(pstChnRes,E_MI_ISP_PRE_PASSID);
    pMVar2 = MI_ISP_PASS_GetPassCommonRes(pstChnRes,E_MI_ISP_POST_PASSID);
    if (eSegMode == E_MI_ISP_CUST_SEG_MODE_NONE)
    {
        pstChnRes->u32SkipPass = 6;
        pMVar1->u32PassSegFuncMask = 0x3ff;
    LAB_60003ade:
        MVar6 = 0;
        goto LAB_60003c1c;
    }
    if (eSegMode != E_MI_ISP_CUST_SEG_MODE_REPLACE)
    {
        if (eSegMode != E_MI_ISP_CUST_SEG_MODE_INSERT)
            goto LAB_60003ade;
        if (eFromSeg != E_MHAL_ISP_SEG_NONE || eToSeg != E_MHAL_ISP_SEG_NONE)
        {
            if (eToSeg - eFromSeg != 1)
            {
                DBG_ERR(151, "insert mode, from/to must be adjacent, can use replace \n");
                goto LAB_60003b12;
            }
            pstChnRes->u32SkipPass = 0;
            switch (eFromSeg)
            {
                case E_MHAL_ISP_SEG_NONE:
                    pstChnRes->u32SkipPass = 1;
                    pMVar1->u32PassSegFuncMask = 0;
                    pMVar1->stPassSeg.eFrom = E_MHAL_ISP_SEG_MAX;
                    pMVar1->stPassSeg.eTo = E_MHAL_ISP_SEG_MAX;
                    goto LAB_60003cf8;
                case E_MHAL_ISP_SEG_1:
                    pMVar1->u32PassSegFuncMask = 0;
                    pMVar1->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
                    pMVar1->stPassSeg.eTo = E_MHAL_ISP_SEG_1;
                    goto LAB_60003d1a;
                case E_MHAL_ISP_SEG_2:
                    pMVar1->u32PassSegFuncMask = 0;
                    pMVar1->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
                    MVar5 = E_MHAL_ISP_SEG_2;
                    break;
                case E_MHAL_ISP_SEG_3:
                    pMVar1->u32PassSegFuncMask = 0;
                    pMVar1->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
                    MVar5 = E_MHAL_ISP_SEG_3;
                    break;
                default:
                    MVar6 = -0x5ff87ffd;
                    DBG_ERR(183, "insert mode, from seg %d err, seg4 can not write data\n");
                    goto LAB_60003d1c;
            }
            pMVar1->stPassSeg.eTo = MVar5;
        LAB_60003d1a:
            MVar6 = 0;
        LAB_60003d1c:
            switch (eToSeg)
            {
                case E_MHAL_ISP_SEG_NONE:
                    goto code_r0x60003d88;
                default:
                LAB_60003cf8:
                    DBG_ERR(213, "insert mode, to seg %d err, seg1 cannot read data \n");
                    MVar6 = -0x5ff87ffd;
                    goto LAB_60003c1c;
                case E_MHAL_ISP_SEG_2:
                    pMVar2->u32PassSegFuncMask = 0;
                    break;
                case E_MHAL_ISP_SEG_3:
                    pMVar2->u32PassSegFuncMask = 0;
                    goto LAB_60003c0c;
                case E_MHAL_ISP_SEG_4:
                    pMVar2->u32PassSegFuncMask = 0;
                    goto LAB_60003c5a;
            }
            goto LAB_60003c00;
        }
        DBG_ERR(145, "insert from/to all invalid");
        goto LAB_60003b12;
    }
    if ((eFromSeg == E_MHAL_ISP_SEG_1) && (eToSeg == E_MHAL_ISP_SEG_4))
    {
        DBG_ERR(74, "replace mode from seg1 to seg4, replace all not support \n");
        goto LAB_60003b12;
    }
    pstChnRes->u32SkipPass = 0;
    switch (eFromSeg)
    {
        case E_MHAL_ISP_SEG_1:
            MVar6 = 0;
            pstChnRes->u32SkipPass = 1;
            pMVar1->u32PassSegFuncMask = 0;
            pMVar1->stPassSeg.eFrom = E_MHAL_ISP_SEG_MAX;
            pMVar1->stPassSeg.eTo = E_MHAL_ISP_SEG_MAX;
            break;
        case E_MHAL_ISP_SEG_2:
            pMVar1->u32PassSegFuncMask = 0;
            pMVar1->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
            pMVar1->stPassSeg.eTo = E_MHAL_ISP_SEG_1;
            goto LAB_60003bb0;
        case E_MHAL_ISP_SEG_3:
            pMVar1->u32PassSegFuncMask = 0;
            pMVar1->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
            MVar5 = E_MHAL_ISP_SEG_2;
            goto LAB_60003bc4;
        case E_MHAL_ISP_SEG_4:
            pMVar1->u32PassSegFuncMask = 0;
            pMVar1->stPassSeg.eFrom = E_MHAL_ISP_SEG_1;
            MVar5 = E_MHAL_ISP_SEG_3;
        LAB_60003bc4:
            pMVar1->stPassSeg.eTo = MVar5;
        LAB_60003bb0:
            MVar6 = 0;
            break;
        default:
            MVar6 = -0x5ff87ffd;
            DBG_ERR(105, "replace mode, from seg %d err \n");
    }
    switch (eToSeg)
    {
        case E_MHAL_ISP_SEG_1:
            pMVar2->u32PassSegFuncMask = 0;
        LAB_60003c00:
            MVar5 = E_MHAL_ISP_SEG_2;
            break;
        case E_MHAL_ISP_SEG_2:
            pMVar2->u32PassSegFuncMask = 0;
        LAB_60003c0c:
            MVar5 = E_MHAL_ISP_SEG_3;
            break;
        case E_MHAL_ISP_SEG_3:
            pMVar2->u32PassSegFuncMask = 0;
        LAB_60003c5a:
            MVar5 = E_MHAL_ISP_SEG_4;
            goto LAB_60003d9e;
        case E_MHAL_ISP_SEG_4:
        code_r0x60003d88:
            pstChnRes->u32SkipPass = pstChnRes->u32SkipPass | 4;
            pMVar2->u32PassSegFuncMask = 0;
            MVar5 = E_MHAL_ISP_SEG_MAX;
        LAB_60003d9e:
            pMVar2->stPassSeg.eFrom = MVar5;
            pMVar2->stPassSeg.eTo = MVar5;
            goto LAB_60003c1c;
        default:
            DBG_ERR(135, "replace mode, to seg %d err \n");
            MVar6 = -0x5ff87ffd;
            goto LAB_60003c1c;
    }
    pMVar2->stPassSeg.eFrom = MVar5;
    pMVar2->stPassSeg.eTo = E_MHAL_ISP_SEG_4;
LAB_60003c1c:
    if ((pMVar1->u32PassSegFuncMask & pMVar2->u32PassSegFuncMask) != 0)
    {
        DBG_ERR(221, "reason seg err, prepass funcmask %d, postpass funcmask %d overlay\n", pMVar1->u32PassSegFuncMask, pMVar2->u32PassSegFuncMask);
    LAB_60003b12:
        MVar6 = -0x5ff87ffd;
    }
    DBG_KMSG(227, "dev %d, chn %d, segmode %d, frome-to(%d-%d), skippass %d \n", pstChnRes->devId, pstChnRes->chnId, eSegMode, eFromSeg, eToSeg, pstChnRes->u32SkipPass);
    return MVar6;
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
        DBG_ERR(0x134, "ROT %d, mirror %d, flip %d err param \n", eRot, bMirror, bFlip);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_TRANS_PixelFormatToBayerBitId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId, MI_SYS_DataPrecision_e *peBitMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_ISP_PIXEL_IS_BAYER(eSysPixelFormat))
    {
        DBG_ERR(0x140, "sys Pixel %d err\n", eSysPixelFormat);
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
            DBG_ERR(0x16e, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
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
                DBG_WRN(0x383, "BitMode %d not support\n", eBitMode);
                break;
        }
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB101010)
    {
        u32PixelBit = 32;
    }
    else
    {
        DBG_WRN(0x38d, "not support format %u\n", ePixelFormat);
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
            DBG_ERR(0x3c0, "invalid eSensorBindId %d \n", eSensorBindId);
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
            DBG_ERR(0x3f8, "invalid eSensorBindId %d \n", eSnrBindId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_FindSnrFlagAndId(MI_U32 u32OrgSensorBindId, MI_U32 *pu32OrgSensorBindId, MI_U32 *pu32SnrFlag)
{
    MI_U32 MVar1;

    if ((int)u32OrgSensorBindId < 0)
    {
        MVar1 = 0x80000000;
    }
    else
        MVar1 = 0;
    *pu32SnrFlag = MVar1;
    *pu32OrgSensorBindId = u32OrgSensorBindId & 0xff;
    return 0;
}

MI_S32 MI_ISP_TRANS_PortToWaitDoneNote(MI_ISP_IMPL_OutputPortId_e ePortId, MHalIspSegPos_e eLastSegPos, MI_BOOL bForceSeg1HdrOut, CommonIspWaitDoneNode_e *peWaitDone)
{
    if (ePortId == E_MI_ISP_OUTPUTPORT0_REALSCL)
        goto LAB_00014ac2;
    if (ePortId != E_MI_ISP_OUTPUTPORT3_REALLDC)
    {
        if (ePortId == E_MI_ISP_OUTPUTPORT1)
        {
            if (eLastSegPos == E_MHAL_ISP_SEG_2)
            {
                ePortId = 0x10;
            }
            else if (eLastSegPos == E_MHAL_ISP_SEG_3)
            {
                ePortId = 0x20;
            }
            else if (eLastSegPos == E_MHAL_ISP_SEG_1)
            {
                if (bForceSeg1HdrOut == 0)
                {
                    ePortId = 8;
                }
                else
                    ePortId = E_MI_ISP_OUTPUTPOR_MAXNUM;
            }
            goto LAB_00014ac2;
        }
        if (ePortId == E_MI_ISP_OUTPUTPORT2_IR)
            goto LAB_00014ac2;
        DBG_ERR(1080, "invalid ePortId %d \n", ePortId);
    }
    ePortId = E_MI_ISP_OUTPUTPORT0_REALSCL;
LAB_00014ac2:
    *peWaitDone = ePortId;
    return 0;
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

MI_S32 MI_ISP_TRANS_SysInputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    u16 uVar1;
    u16 uVar2;
    MI_ISP_IMPL_BuffInfo_t *pMVar3;
    MI_BOOL MVar4;
    MI_S32 MVar6;
    u32 uVar7;
    MI_SYS_PixelFormat_e ePixelFormat;
    u32 uVar8;
    MI_U32 MVar9;
    int iVar10;
    int iVar11;
    MI_SYS_CompressMode_e eCompressMode;
    MI_ISP_HDRFusionType_e MVar12;
    u32 uVar13;
    MI_SYS_BufInfo_t *pMVar14;
    MI_U32 *p0;
    MI_PHY *p0_00;
    u32 b;
    MHalVpeIspRotationType_e eMhalIspRotType;
    MI_U32 u32OverlapOffset;

    pMVar14 = pstInputTask->pastInputPortBufInfo[0];
    b = pstChnRes->u32MultidevTotalPlanenum;
    eMhalIspRotType = E_MHAL_ISP_ROTATION_Off;
    if (pMVar14->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u32OverlapOffset = 0;
        if (b < 3)
        {
            if (pMVar14->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
            {
                MVar12 = pstChnRes->stSubChnRes[0].stOrgIspChnParam.eHDRFusionType;
                if (MVar12 == E_MI_ISP_HDR_FUSION_TYPE_3TO1)
                {
                    iVar11 = 3;
                }
                else if (MVar12 == E_MI_ISP_HDR_FUSION_TYPE_2TO1)
                {
                    iVar11 = 2;
                }
                else
                    iVar11 = 1;
            }
            else
                iVar11 = 1;
            iVar11 = ((int)((u32)pMVar14->stFrameData.stContentCropWindow.u16Height) / (int)(iVar11));
            MI_ISP_TRANS_OverlapToOffset(pstChnRes->eOverlap,&u32OverlapOffset);
            CamOsMemcpy(&pstInputBuffInfo->stBufferRect,(void *)((int)&pMVar14->stFrameData + 0x6c),8);
            pstInputBuffInfo->stBufferRect.u16Height = (MI_U16)iVar11;
            pstInputBuffInfo->ePixelFormat = pMVar14->stFrameData.ePixelFormat;
            pstInputBuffInfo->eCompressMode = pMVar14->stFrameData.eCompressMode;
            pstInputBuffInfo->ePhylayoutType = pMVar14->stFrameData.ePhylayoutType;
            pstInputBuffInfo->eFrameScanMode = pMVar14->stFrameData.eFrameScanMode;
            pstInputBuffInfo->u32SequenceNumber = pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber ;
            uVar7 = ((u32)((u32)pMVar14->stFrameData.stContentCropWindow.u16Width) / (u32)(b));
            pstInputBuffInfo->stBufferRect.u16Width = (short)uVar7 + (short)u32OverlapOffset;
            _MI_ISP_TRANS_ParseInPutPortSideBandMsg(pstChnRes,pstPassCommonRes,pstInputTask,pstInputBuffInfo);
            pMVar3 = pstInputBuffInfo;
            for (uVar7 = 0; p0 = pMVar3->stPlaneBuffInfo[0].u32Stride, b != uVar7; uVar7 = uVar7 + 1)
            {
                if (pstInputTask->pastInputPortBufInfo[0]->eDataSource == E_MI_MODULE_ID_VIF)
                {
                    pMVar3->stPlaneBuffInfo[0].u32MetaDataTypeMask = pMVar14->stFrameData.u32MetaDataTypeMask;
                    CamOsMemcpy(pMVar3->stPlaneBuffInfo[0].phyMetaDataAddr, (void *)((int)&pMVar14->stFrameData + 0x78),0x10);
                    CamOsMemcpy(pMVar3->stPlaneBuffInfo[0].u32MetaDataSize, (void *)((int)&pMVar14->stFrameData + 0x98),0x10);
                }
                CamOsMemcpy(p0,(void *)((int)&pMVar14->stFrameData + 0x50),0xc);
                CamOsMemcpy(pMVar3->stPlaneBuffInfo[0].phyAddr,(void *)((int)&pMVar14->stFrameData + 0x38),0x18 );
                MVar9 = 0;
                if ((uVar7 & 0xff) != 0)
                {
                    uVar8 = ((u32)((u32)pMVar14->stFrameData.stContentCropWindow.u16Width) / (u32)(b));
                    MVar9 = uVar8 - u32OverlapOffset;
                }
                pMVar3->stPlaneBuffInfo[0].u32PlaneXoffset = MVar9;
                pMVar3 = (MI_ISP_IMPL_BuffInfo_t *)p0;
            }
        LAB_60004c4e:
            pstInputBuffInfo->bCrcCheck = pstInputTask->pastInputPortBufInfo[0]->bCrcCheck;
            uVar13 = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg + 4);
            *(int *)&pstInputBuffInfo->u64SidebandMsg = (int)pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
            *(u32 *)((int)&pstInputBuffInfo->u64SidebandMsg + 4) = uVar13;
            MI_ISP_TRANS_RotToMhalType(&pstChnRes->stSubChnRes[0].stOrgIspChnParam,&eMhalIspRotType);
            uVar2 = pstInputTask->pastInputPortBufInfo[0]->u32IrFlag;
            if ((eMhalIspRotType & ~E_MHAL_ISP_MIRROR) == E_MHAL_ISP_ROTATION_Off)
            {
                pstInputBuffInfo->u16IrFlag = uVar2;
            }
            else
            {
                uVar1 = pstChnRes->u16IrFlagSave;
                pstInputBuffInfo->u16IrFlag = uVar1;
                pstInputTask->pastInputPortBufInfo[0]->u32IrFlag = (u32)uVar1;
                pstChnRes->u16IrFlagSave = uVar2;
            }
            eCompressMode = pstInputBuffInfo->eCompressMode;
            ePixelFormat = pstInputBuffInfo->ePixelFormat;
            pstInputBuffInfo->stInputWinAlign.u16Width = 2;
            pstInputBuffInfo->stInputWinAlign.u16Height = 2;
            MVar4 = MI_ISP_PLATFORM_GetStrideAlign(ePixelFormat,eCompressMode,&pstInputBuffInfo->u16InputStrideAlign);
            if (MVar4 == 1)
            {
                MVar6 = 0;
            }
            else
            {
                DBG_ERR(621, "SrcPixel %d CompressMode %d, Get the wrong strideAlign %d\n", pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, (u32)pstInputBuffInfo->u16InputStrideAlign);
                MVar6 = -0x5ff87ff8;
            }
            goto LAB_60004bbe;
        }
        DBG_ERR(446, "dev%d, chn%d passid%d input Buff Type %d, only support one channel, totalSubChnNum %d \n", pstChnRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId, pstInputTask->pastInputPortBufInfo[0]->eBufType, pstChnRes->u32MultidevTotalPlanenum);
    }
    else if (pMVar14->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        if (pMVar14->stFrameDataMultiPlane.u8SubPlaneNum == b)
        {
            if (pMVar14->stFrameDataMultiPlane.stSubPlanes[0].ePhySignalType == NORMAL_FRAME_DATA)
            {
                MVar12 = pstChnRes->stSubChnRes[0].stOrgIspChnParam.eHDRFusionType;
                if (MVar12 == E_MI_ISP_HDR_FUSION_TYPE_3TO1)
                {
                    iVar11 = 3;
                }
                else if (MVar12 == E_MI_ISP_HDR_FUSION_TYPE_2TO1)
                {
                    iVar11 = 2;
                }
                else
                    iVar11 = 1;
            }
            else
                iVar11 = 1;
            iVar11 = ((int)((u32)pMVar14->stFrameData.u16Height) / (int)(iVar11));
            pstInputBuffInfo->stBufferRect.u16X = 0;
            pstInputBuffInfo->stBufferRect.u16Y = 0;
            pstInputBuffInfo->stBufferRect.u16Width = pMVar14->stFrameData.u16Width;
            pstInputBuffInfo->stBufferRect.u16Height = (MI_U16)iVar11;
            pstInputBuffInfo->ePixelFormat = pMVar14->stFrameData.eCompressMode;
            pstInputBuffInfo->eCompressMode = pMVar14->stFrameData.eFrameScanMode;
            iVar11 = 0;
            pstInputBuffInfo->ePhylayoutType = pMVar14->stFrameDataMultiPlane.stSubPlanes[0].ePhySignalType;
            pstInputBuffInfo->eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
            p0_00 = pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr;
            do
            {
                iVar10 = iVar11 * 0x48;
                pMVar14 = pstInputTask->pastInputPortBufInfo[0];
                iVar11 = iVar11 + 1;
                uVar13 = *(u32 *)((int)&pMVar14->stFrameData + iVar10 + 0x14);
                *(u32 *)&((MI_ISP_IMPL_PlaneBuffInfo_t *)(p0_00 + -6))->u64MetaInfo = *(u32 *)((int)&pMVar14->stFrameData + iVar10 + 0x10);
                *(u32 *)((int)p0_00 + -0x2c) = uVar13;
                *(u32 *)(p0_00 + 3) = (u32)*(u16 *)((int)&pMVar14->stFrameData + iVar10 + 0x40);
                *(u32 *)((int)p0_00 + 0x1c) = (u32)*(u16 *)((int)&pMVar14->stFrameData + iVar10 + 0x42);
                CamOsMemcpy(p0_00,(void *)((int)&pMVar14->stFrameData + iVar10 + 0x30),0x10);
                *(MI_U32 *)((int)p0_00 + 0x2c) = 0;
                p0_00 = p0_00 + 0xd;
            } while (iVar11 != 8);
            if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1f) < 0)
                ISP_DBG_PRINT("[%s]:[%d]chn %d, buffertype %d, pixel %d, compress %d, width %d, height % d, phylayoutType % d, FrameScanMode %d \n ", __FUNCTION__, 0x245, (u32)pstInputTask->u16ChnId, pstInputTask->pastInputPortBufInfo[0]->eBufType, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, (u32)pstInputBuffInfo->stBufferRect.u16Width, (u32)pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eFrameScanMode);
            goto LAB_60004c4e;
        }
        DBG_ERR(544, "dev%d, chn%d passid%d input Buff Type %d, totalSubChn Num %d, Buffer plane Num %d \n", pstChnRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId, pstInputTask->pastInputPortBufInfo[0]->eBufType, pstChnRes->u32MultidevTotalPlanenum, (u32)pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane. u8SubPlaneNum);
    }
    else
        DBG_ERR(591, "dev%d chn %d passid%d, input buffer type %d err \n", pstChnRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId, pstInputTask->pastInputPortBufInfo[0]->eBufType);
    MVar6 = 3;
LAB_60004bbe:
    return MVar6;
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
            DBG_ERR(0x46d, "bind frame mode, pixel %d, no support \n", eInputPixel);
        }
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        *peInput = E_MHAL_ISP_INPUT_MODE_REALTIME_CAM_MODE;
    }
    else
    {
        DBG_ERR(0x476, "bind type %d no support \n", eBindType);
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
                    DBG_INFO(1294, "MetaDataTypeMask %d,isp not need config\n", u32MetaDataTypeMask);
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
            DBG_ERR(0x52c, "ePhylayoutType %d, err \n", ePhylayoutType);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_TRANS_FrameInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_SYS_BufInfo_t *pstBufInfo, MI_ISP_IMPL_BuffInfo_t *pstBuffInfo)
{
    MI_S32 MVar1;
    MI_U32 MVar2;
    u32 uVar3;
    MI_SYS_BufInfo_t *pMVar4;
    u32 u32PlaneIdx;
    MI_ISP_IMPL_BuffInfo_t *pMVar5;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;

    pstBuffInfo->eCompressMode = pstBufInfo->stFrameData.eCompressMode;
    u32PlaneIdx = 0;
    pstBuffInfo->eFrameScanMode = pstBufInfo->stFrameData.eFrameScanMode;
    pstSubChnRes = NULL;
    pstBuffInfo->ePhylayoutType = pstBufInfo->stFrameData.ePhylayoutType;
    pstBuffInfo->stBufferRect.u16Width = pstBufInfo->stFrameData.u16Width;
    pstBuffInfo->stBufferRect.u16Height = pstBufInfo->stFrameData.u16Height;
    pMVar4 = pstBufInfo;
    pMVar5 = pstBuffInfo;
    do
    {
        if (pstChnRes->u32MultidevTotalPlanenum <= u32PlaneIdx)
        {
            MVar1 = 0;
        LAB_6000ba7a:
            return MVar1;
        }
        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            pMVar5->stPlaneBuffInfo[0].ePixelFormat = pstBufInfo->stFrameData.ePixelFormat;
            pMVar5->stPlaneBuffInfo[0].u32BufSize = pstBufInfo->stFrameData.u32BufSize;
            pMVar5->stPlaneBuffInfo[0].u16RingBufRealTotalHeight = pstBufInfo->stFrameData.u16RingBufRealTotalHeight;
            CamOsMemcpy(pMVar5->stPlaneBuffInfo[0].phyAddr,(void *)((int)&pstBufInfo->stFrameData + 0x38), 0x18);
            CamOsMemcpy(pMVar5->stPlaneBuffInfo[0].u32Stride,(void *)((int)&pstBufInfo->stFrameData + 0x50), 0xc);
        }
        else
        {
            if (pstBufInfo->eBufType != E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                DBG_ERR(736, "%s eBufType %d not support\n", (char *)pstBufInfo->eBufType, (int)pstSubChnRes);
                MVar1 = -0x5ff87ff8;
                goto LAB_6000ba7a;
            }
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,u32PlaneIdx,&pstSubChnRes);
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].ePixelFormat = pMVar4->stFrameData.eCompressMode;
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].u32BufSize = pMVar4->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
            pstBuffInfo->ePhylayoutType = NORMAL_FRAME_DATA;
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].u16RingBufRealTotalHeight = pMVar4->stFrameData.u16Height;
            MVar2 = pstSubChnRes->u32PlaneIndexShift;
            uVar3 = *(u32 *) ((int)pMVar4->stFrameDataMultiPlane.stSubPlanes[0].phyAddr + 4);
            *(int *)pstBuffInfo->stPlaneBuffInfo[MVar2].phyAddr = (int)pMVar4->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0];
            *(u32 *)((int)pstBuffInfo->stPlaneBuffInfo[MVar2].phyAddr + 4) = uVar3;
            MVar2 = pstSubChnRes->u32PlaneIndexShift;
            uVar3 = *(u32 *) ((int)pMVar4->stFrameDataMultiPlane.stSubPlanes[0].phyAddr + 0xc);
            *(int *)(pstBuffInfo->stPlaneBuffInfo[MVar2].phyAddr + 1) = (int)pMVar4->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[1];
            *(u32 *)((int)pstBuffInfo->stPlaneBuffInfo[MVar2].phyAddr + 0xc) = uVar3;
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].u32Stride[0] = (u32)*(u16 *)((int)&pMVar4->stFrameData + 0x40);
            pstBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndexShift].u32Stride[1] = (u32)*(u16 *)((int)&pMVar4->stFrameData + 0x42);
        }
        u32PlaneIdx = u32PlaneIdx + 1;
        pMVar5 = (MI_ISP_IMPL_BuffInfo_t *)pMVar5->stPlaneBuffInfo[0].u32Stride;
        pMVar4 = (MI_SYS_BufInfo_t *) (pMVar4->stFrameDataMultiPlane.stSubPlanes[0].pVirAddr + 2);
    } while ( 1 );
}

MI_S32 MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 MVar1;
    u32 uVar3;
    u32 uVar4;
    u32 v6;
    MI_PHY *pMVar5;
    int iVar6;
    MI_PHY *pMVar7;
    MI_U32 MVar8;
    MI_PHY *pMVar9;
    MI_ISP_IMPL_BuffInfo_t *pstBuffInfo;
    u8 bVar10;
    MI_SYS_BufInfo_t *pMVar11;
    MI_U32 *pMVar12;
    MI_SYS_BufDataType_e MVar13;
    u32 uVar14;
    MI_SYS_BufDataType_e v5;
    MI_SYS_BufInfo_t **ppMVar15;
    MI_SYS_BufInfo_t **ppMVar16;
    u32 local_4c;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_U32 u32OutDmaYaddrShift;
    MI_U32 u32OutDmaCaddrShift;

    pstBuffInfo = &pstPassCommonRes->stOutputPortRes[0].stOutputBuffInfo;
    v6 = pstChnRes->u32MultidevTotalPlanenum;
    pMVar12 = &pstPassCommonRes->stPassDbgInfo.u32Dbglev;
    v5 = E_MI_SYS_BUFDATA_RAW;
    pstSubChnRes = NULL;
    ppMVar15 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        ppMVar16 = ppMVar15 + 1;
        if (*ppMVar15 != NULL)
        {
            pstBuffInfo->bCrcCheck = (*ppMVar15)->bCrcCheck;
            pstBuffInfo->u32SequenceNumber = (*ppMVar15)->u32SequenceNumber;
            for (bVar10 = 0; uVar14 = (u32)bVar10, uVar14 < v6; bVar10 = bVar10 + 1)
            {
                MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,uVar14,&pstSubChnRes);
                MI_ISP_PASS_GetRealPLaneShfit(pstChnRes,pstSubChnRes);
                if ((int)(*pMVar12 << 0x1f) < 0)
                {
                    ISP_DBG_PRINT("[%s]:[%d]FrameplaneMode curPlane: %d, shift: %d !\n", __FUNCTION__, 0x300, uVar14, pstSubChnRes->u32PlaneIndexShift);
                }
            }
            MI_ISP_TRANS_FrameInfo(pstChnRes,ppMVar16[-1],pstBuffInfo);
            pMVar11 = ppMVar16[-1];
            MVar13 = pMVar11->eBufType;
            if (MVar13 != E_MI_SYS_BUFDATA_FRAME)
            {
                if (MVar13 == E_MI_SYS_BUFDATA_MULTIPLANE)
                {
                    if (pMVar11->stFrameDataMultiPlane.u8SubPlaneNum == v6)
                    {
                        if ((int)(*pMVar12 << 0x1f) < 0)
                        {
                            ISP_DBG_PRINT("[%s]:[%d]chn %d, port %d buffertype %d, pixel %d, compress %d, width %d, height %d, phylayoutType %d, FrameScanMode %d \n ", __FUNCTION__, 0x350, ((u32)pstOutputTask->u16ChnId), v5, 3, pstBuffInfo->ePixelFormat, pstBuffInfo->eCompressMode, (u32)pstBuffInfo->stBufferRect.u16Width, (u32)pstBuffInfo->stBufferRect.u16Height, pstBuffInfo->ePhylayoutType, pstBuffInfo->eFrameScanMode);
                        }
                        goto LAB_6000c316;
                    }
                    DBG_ERR(840, "dev%u chn %u passid%d, port %u, plane num err. chn num %u, plane num %u\n", pstChnRes->devId, pstChnRes->chnId, pstPassCommonRes->ePassId, pstOutputTask->pastOutputPortBufInfo[v5]->eBufType, v6, (u32)pMVar11->stFrameDataMultiPlane.u8SubPlaneNum);
                }
                else
                    DBG_ERR(859, "dev%u chn %u passid%d, port %u output buffer type %d err \n", pstChnRes->devId, pstChnRes->chnId, pstPassCommonRes->ePassId, pstOutputTask->pastOutputPortBufInfo[v5]->eBufType);
                MVar1 = 3;
                goto LAB_6000c52e;
            }
            u32OutDmaYaddrShift = 0;
            u32OutDmaCaddrShift = 0;
            if (v5 == E_MI_SYS_BUFDATA_FRAME)
            {
                if ((*pMVar12 & 1) != 0)
                {
                    ISP_DBG_PRINT("[%s]:[%d]chn %d, port %d buffertype %d, pixel %d, compress %d, width %d, height %d, phylayoutType %d, FrameScanMode %d, SequenceNumber %d,crc %d\n ", __FUNCTION__, 0x30d, ((u32)pstOutputTask->u16ChnId), 1, 1, pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.ePixelFormat, pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.eCompressMode, (u32)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stBufferRect .u16Width, (u32)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stBufferRect .u16Height, pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.ePhylayoutType, pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.eFrameScanMode, pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.u32SequenceNumber, ((u32)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.bCrcCheck));
                }
                for (local_4c = 0; uVar14 = local_4c & 0xff, uVar14 < v6; local_4c = local_4c + 1)
                {
                    MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,uVar14,&pstSubChnRes);
                    _MI_ISP_TRANS_CalcOutputAddrShiftAddr(&pMVar11->stFrameData,pstChnRes->u32MultidevTotalPlanenum, pstSubChnRes->u32PlaneIndexShift, pstPassCommonRes->stOutputPortRes[1].eIspBufLayout,&u32OutDmaYaddrShift, &u32OutDmaCaddrShift);
                    pMVar5 = pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo[uVar14]. phyAddr;
                    uVar3 = (u32)pMVar11->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[1];
                    iVar6 = *(int *)((int)pMVar11->stFrameDataMultiPlane.stSubPlanes[0].phyAddr + 0xc);
                    *(u32 *)pMVar5 = uVar3 + u32OutDmaYaddrShift;
                    *(u32 *)((int)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo [uVar14].phyAddr + 4) = iVar6 + (u32)((u32)(uVar3) + (u32)(u32OutDmaYaddrShift) < (u32)(uVar3));
                    pMVar7 = pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo[uVar14]. phyAddr + 1;
                    uVar3 = *(u32 *)pMVar11->stFrameDataMultiPlane.stSubPlanes[0].u16Stride;
                    MVar8 = pMVar11->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
                    *(u32 *)pMVar7 = uVar3 + u32OutDmaCaddrShift;
                    *(MI_U32 *) ((int)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo[uVar14]. phyAddr + 0xc) = MVar8 + ((u32)(uVar3) + (u32)(u32OutDmaCaddrShift) < (u32)(uVar3));
                    pMVar9 = pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo[uVar14]. phyAddr + 2;
                    uVar4 = *(u32 *) ((u8 *)&pMVar11->stFrameDataMultiPlane.stSubPlanes[0] + 0x44);
                    *(MI_SYS_FrameData_PhySignalType *)pMVar9 = pMVar11->stFrameDataMultiPlane.stSubPlanes[0].ePhySignalType;
                    *(u32 *) ((int)pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo[uVar14]. phyAddr + 0x14) = uVar4;
                    pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo[uVar14].ePixelFormat = pMVar11->stFrameData.ePixelFormat;
                    CamOsMemcpy(pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo[uVar14]. u32Stride,(void *)((int)&pMVar11->stFrameData + 0x50),0xc);
                    if ((*pMVar12 & 1) != 0)
                    {
                        ISP_DBG_PRINT("[%s]:[%d]phyAddr[%llx.%llx,%llx],u32Stride[%llx,%llx,%llx]\n ", __FUNCTION__, 0x32a, *pMVar5, *pMVar7, *pMVar9, pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo[uVar14].u32Stride[0], pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo[uVar14].u32Stride[1], pstPassCommonRes->stOutputPortRes[1].stOutputBuffInfo.stPlaneBuffInfo[uVar14].u32Stride[2]);
                    }
                }
            }
            else if ((*pMVar12 & 1) != 0)
            {
                ISP_DBG_PRINT("[%s]:[%d]phyAddr[%llx.%llx,%llx],u32Stride[%llx,%llx,%llx]\n ", __FUNCTION__, 0x336, pstBuffInfo->stPlaneBuffInfo[0].phyAddr[0], pstBuffInfo->stPlaneBuffInfo[0].phyAddr[1], pstBuffInfo->stPlaneBuffInfo[0].phyAddr[2], pstBuffInfo->stPlaneBuffInfo[0].u32Stride[0], pstBuffInfo->stPlaneBuffInfo[0].u32Stride[1], pstBuffInfo->stPlaneBuffInfo[0].u32Stride[2]);
            }
        }
    LAB_6000c316:
        v5 = v5 + E_MI_SYS_BUFDATA_FRAME;
        pstBuffInfo = (MI_ISP_IMPL_BuffInfo_t *)(pstBuffInfo[1].stPlaneBuffInfo[2].u32Stride + 2);
        ppMVar15 = ppMVar16;
        if (v5 == E_MI_SYS_BUFDATA_FBC)
        {
            MVar1 = 0;
        LAB_6000c52e:
            return MVar1;
        }
    } while ( 1 );
}

MI_S32 MI_ISP_TRANS_MIHdrTypeToMhal(MI_ISP_HDRType_e eMIHdrType, MHalHDRType_e *peMhalHdrType)
{
    MHalHDRType_e MVar1;

    switch (eMIHdrType)
    {
        case E_MI_ISP_HDR_TYPE_OFF:
            *peMhalHdrType = E_MHAL_HDR_TYPE_OFF;
            return 0;
        case E_MI_ISP_HDR_TYPE_VC:
            MVar1 = E_MHAL_HDR_TYPE_VC;
            break;
        case E_MI_ISP_HDR_TYPE_DOL:
            MVar1 = E_MHAL_HDR_TYPE_DOL;
            break;
        case E_MI_ISP_HDR_TYPE_COMP:
            MVar1 = E_MHAL_HDR_TYPE_COMP;
            break;
        case E_MI_ISP_HDR_TYPE_LI:
            MVar1 = E_MHAL_HDR_TYPE_LI;
            break;
        case E_MI_ISP_HDR_TYPE_COMPVS:
            MVar1 = E_MHAL_HDR_TYPE_COMP_VS;
            break;
        case E_MI_ISP_HDR_TYPE_DCG:
            MVar1 = E_MHAL_HDR_TYPE_DCG;
            break;
        default:
            DBG_ERR(1254, "HDR type %d, not support \n", eMIHdrType);
            return -0x5ff87ffd;
    }
    *peMhalHdrType = MVar1;
    return 0;
}

MI_S32 MI_ISP_TRANS_MhalChnIdToSubChnId(MI_ISP_IMPL_ChnRes_t *pstMainChnRes, MI_U32 u32MhalDevId, MI_U32 u32MhalChnId, MI_U32 *pu32SubChnId)
{
    MI_S32 MVar1;
    u32 u32PlaneIdx;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;

    u32PlaneIdx = 0;
    do
    {
        if (pstMainChnRes->u32MultidevTotalPlanenum <= u32PlaneIdx)
        {
            MVar1 = 0;
        LAB_6000c65e:
            return MVar1;
        }
        MVar1 = MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstMainChnRes,u32PlaneIdx,&pstSubChnRes);
        if (MVar1 != 0)
        {
            DBG_ERR(1343, "32PlaneIndex %u,  FindSucChnResFromPlaneIndex failed\n", u32PlaneIdx);
            MVar1 = -0x5ff87ffd;
            goto LAB_6000c65e;
        }
        if ((pstSubChnRes->u32MhalChnId == u32MhalChnId) && (pstSubChnRes->u32MhalDevId == u32MhalDevId) )
        {
            *pu32SubChnId = pstSubChnRes->u32SubChnId;
            MVar1 = 0;
            goto LAB_6000c65e;
        }
        u32PlaneIdx = u32PlaneIdx + 1;
    } while ( 1 );
}

#endif
