
#ifdef MI_ISP_IMPL_C

#define MI_ISP_CHIP_IN(pstModuRes, from, to) \
    ((pstModuRes)->eCurrChipIdx >= E_MI_SYS_CHIP_IDX_##from && (pstModuRes)->eCurrChipIdx <= E_MI_SYS_CHIP_IDX_##to)

#define MI_ISP_PIXEL_IS_BAYER(ePixelFormat)                       \
    ((ePixelFormat) >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE        \
     && (ePixelFormat) <= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)

#endif

static MI_BOOL _MI_ISP_PLATFORM_DMA420OutputSupportPixel(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;

    bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR);

    return bSupport;
}

static MI_BOOL _MI_ISP_PLATFORM_IROutputSupportPixel(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;

    bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420);

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportInputCrop(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bSupport = FALSE;

    if (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA)
    {
        bSupport = (pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
                    && pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE);
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportRot(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_BOOL bY2bEnable)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if ((pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN || MI_ISP_CHIP_IN(pstModuRes, MARUKO, IFADO))
        && pstChnRes->stCustSegAttr.eMode == E_MI_ISP_CUST_SEG_MODE_NONE && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_ROT))
    {
        MI_SYS_PixelFormat_e eInputPixel = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;

        bSupport = TRUE;
        if (eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        {
            bSupport = bY2bEnable ? TRUE : FALSE;
        }
        else if (eInputPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
        {
            bSupport = MI_ISP_PIXEL_IS_BAYER(eInputPixel);
        }
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportRotType(MI_SYS_Rotate_e eRot)
{
    MI_BOOL bSupport = TRUE;

    if (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_IFADO)
    {
        bSupport = (eRot == E_MI_SYS_ROTATE_NONE || eRot == E_MI_SYS_ROTATE_90);
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportFlip(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if ((pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN || MI_ISP_CHIP_IN(pstModuRes, MARUKO, IFORD))
        && pstChnRes->stCustSegAttr.eMode == E_MI_ISP_CUST_SEG_MODE_NONE && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_FLIP))
    {
        MI_SYS_PixelFormat_e eInputPixel = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;

        bSupport = TRUE;
        if (eInputPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
        {
            bSupport = MI_ISP_PIXEL_IS_BAYER(eInputPixel);
        }
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportHdr(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_HDRType_e eHdrType)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_HDR)
    {
        MI_SYS_PixelFormat_e eInputPixel = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;

        if (pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN || pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MARUKO)
        {
            bSupport = (eHdrType == E_MI_ISP_HDR_TYPE_VC || eHdrType == E_MI_ISP_HDR_TYPE_DOL);
        }
        else if (MI_ISP_CHIP_IN(pstModuRes, OPERA, IFORD))
        {
            bSupport = (eHdrType == E_MI_ISP_HDR_TYPE_VC || eHdrType == E_MI_ISP_HDR_TYPE_DOL || eHdrType == E_MI_ISP_HDR_TYPE_COMP
                        || eHdrType == E_MI_ISP_HDR_TYPE_DCG);
        }

        if (eInputPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
        {
            bSupport = MI_ISP_PIXEL_IS_BAYER(eInputPixel) && bSupport;
        }
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportHDRFusionType(MI_ISP_HDRFusionType_e eHDRFusionType)
{
    MI_BOOL bSupport = TRUE;

    if (g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_SOUFFLE && eHDRFusionType >= E_MI_ISP_HDR_FUSION_TYPE_3TO1)
    {
        DBG_ERR(354, "chip %d,not support HDRExposureType %d \n", g_stIspModRes.eCurrChipIdx, eHDRFusionType);
        bSupport = FALSE;
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportHDRExposureType(MI_U16 u16HDRExposureTypeMask)
{
    MI_BOOL bSupport = TRUE;

    if (g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_SOUFFLE && (u16HDRExposureTypeMask & E_MI_ISP_HDR_EXPOSURE_TYPE_MEDIUM))
    {
        DBG_ERR(379, "chip %d,not support HDRExposureType %d \n", g_stIspModRes.eCurrChipIdx, u16HDRExposureTypeMask);
        bSupport = FALSE;
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportMirror(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if ((pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN || MI_ISP_CHIP_IN(pstModuRes, MARUKO, IFORD))
        && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_MIRROR))
    {
        MI_SYS_PixelFormat_e eInputPixel = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;

        bSupport = TRUE;
        if (eInputPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
        {
            bSupport = MI_ISP_PIXEL_IS_BAYER(eInputPixel);
        }
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_Support3DNR(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_3DNR_Level_e *pe3dnrLevel, MI_BOOL bY2bEnable)
{
    MI_BOOL bSupport = FALSE;

    if (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_3DNR)
    {
        MI_SYS_PixelFormat_e eInputPixel = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;

        bSupport = TRUE;
        if (eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        {
            if (g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_MOCHI)
            {
                bSupport = bY2bEnable ? TRUE : FALSE;
            }
        }
        else if (eInputPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
        {
            bSupport = MI_ISP_PIXEL_IS_BAYER(eInputPixel);
        }

        if (*pe3dnrLevel > E_MI_ISP_3DNR_LEVEL7)
        {
            DBG_WRN(440, "3dnr level %d, max %d, use max value \n", *pe3dnrLevel, E_MI_ISP_3DNR_LEVEL7);
            *pe3dnrLevel = E_MI_ISP_3DNR_LEVEL7;
        }
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportDMA420(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bSupport = FALSE;

    if (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_DMA420)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_RotFlipRelyOn3Dnr(MI_SYS_Rotate_e eRot, MI_BOOL bFlip, MI_ISP_3DNR_Level_e e3dnrLevel)
{
    MI_BOOL bSupport = TRUE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if (pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN || pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_OPERA)
    {
        if ((eRot != E_MI_SYS_ROTATE_NONE || bFlip == TRUE) && e3dnrLevel == E_MI_ISP_3DNR_LEVEL_OFF)
        {
            DBG_ERR(495, "rot %d,flip %d need 3dnr level %d > 0 \n", eRot, bFlip, e3dnrLevel);
            bSupport = FALSE;
        }
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportOutputCEMode(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_PORT portId, MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = FALSE;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            bSupport = TRUE;
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
            if (MI_ISP_CHIP_IN(&g_stIspModRes, MOCHI, IFADO) && MI_ISP_PLATFORM_SupportDMA420(pstPassCommonRes)
                && portId == E_MI_ISP_OUTPUTPORT1)
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(531, "chnip %d output %d not support compress %d \n", g_stIspModRes.eCurrChipIdx, portId, eCompressMode);
            }
            break;
        default:
            DBG_ERR(539, "output not support compress %d \n", eCompressMode);
            break;
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportInputCEMode(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            bSupport = TRUE;
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_8BIT:
            if ((pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN || MI_ISP_CHIP_IN(pstModuRes, MARUKO, IFADO))
                && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA))
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(574, "chnip %d input not support compress %d \n", pstModuRes->eCurrChipIdx, eCompressMode);
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
        case E_MI_SYS_COMPRESS_MODE_SFBC0:
            if (pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MOCHI && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA))
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(589, "chnip %d input not support compress %d \n", pstModuRes->eCurrChipIdx, eCompressMode);
            }
            break;
        default:
            DBG_ERR(596, "output not support compress %d \n", eCompressMode);
            break;
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_OutputCERelayOnPixel(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;

    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
    {
        bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420);
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportPhylayoutType(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_FrameData_PhySignalType ePhylayoutType)
{
    MI_BOOL bSupport = FALSE;

    if (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA)
    {
        bSupport = (ePhylayoutType == REALTIME_FRAME_DATA || ePhylayoutType == NORMAL_FRAME_DATA);
    }
    else
    {
        bSupport = (ePhylayoutType == NORMAL_FRAME_DATA);
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportCRC(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_BOOL bCrcCheck)
{
    MI_BOOL bSupport = FALSE;

    if ((pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA) || !bCrcCheck)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_GetStrideAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16StrideAlign)
{
    MI_BOOL bRet = TRUE;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
            {
                *pu16StrideAlign = 32;
            }
            else
            {
                *pu16StrideAlign = 16;
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
            if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                *pu16StrideAlign = 64;
            }
            else
            {
                *pu16StrideAlign = 1;
                bRet             = FALSE;
                DBG_ERR(720, " compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_8BIT:
            *pu16StrideAlign = 2;
            break;
        case E_MI_SYS_COMPRESS_MODE_SFBC0:
            if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
            {
                *pu16StrideAlign = 96;
            }
            else
            {
                *pu16StrideAlign = 1;
                bRet             = FALSE;
                DBG_ERR(737, " compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
            }
            break;
        default:
            *pu16StrideAlign = 1;
            bRet             = FALSE;
            DBG_ERR(744, "not support compress mode %d \n", eCompressMode);
            break;
    }

    return bRet;
}

MI_BOOL MI_ISP_PLATFORM_GetOutputAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SYS_WindowSize_t *pstOutputAlign)
{
    MI_BOOL bRet = TRUE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    pstOutputAlign->u16Width  = 2;
    pstOutputAlign->u16Height = 2;

    if ((MI_ISP_CHIP_IN(pstModuRes, MOCHI, OPERA) || MI_ISP_CHIP_IN(pstModuRes, IFORD, IFADO)) && eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT
        && ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        pstOutputAlign->u16Width = 16;
    }

    return bRet;
}

MI_BOOL MI_ISP_PLATFORM_SupportY2B(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;
    MI_BOOL bSupport = FALSE;

    if (pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA))
    {
        bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
                    || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY);
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_MultiDevIdSupport(MI_ISP_DEV MultiDevId)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModeRes = &g_stIspModRes;

    if (!(MultiDevId & MI_ISP_MULTI_DEV_MASK))
    {
        bSupport = TRUE;
    }
    else if (pstModeRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN)
    {
        bSupport = (MultiDevId == MI_ISP_CREATE_MULTI_DEV(MI_ISP_DEV0));
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_GetRotExtraBufferEn(MI_SYS_WindowRect_t *pstInputWinSize, MI_U32 u32MaxFps, MI_BOOL *pbExtraEn)
{
    MI_BOOL bRet = TRUE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = pstModuRes->pstModuleDbgAttr;

    if (pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MARUKO || MI_ISP_CHIP_IN(pstModuRes, SOUFFLE, IFADO))
    {
        if (pstModuleDbgAttr->s32RotExtraBuf == 0 || pstModuleDbgAttr->s32RotExtraBuf == 1)
        {
            *pbExtraEn = pstModuleDbgAttr->s32RotExtraBuf;
        }
        else
        {
            *pbExtraEn = (pstInputWinSize->u16Width * pstInputWinSize->u16Height * u32MaxFps >= 3840 * 2160 * 30);
        }
    }
    else
    {
        *pbExtraEn = FALSE;
    }

    return bRet;
}

MI_S32 MI_ISP_PLATFORM_GetInputMaxWidth(MI_U16 *pu16InputMaxWidth)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (g_stIspModRes.eCurrChipIdx)
    {
        case E_MI_SYS_CHIP_IDX_MUFFIN:
        case E_MI_SYS_CHIP_IDX_SOUFFLE:
            *pu16InputMaxWidth = 4680;
            break;
        case E_MI_SYS_CHIP_IDX_MOCHI:
        case E_MI_SYS_CHIP_IDX_MARUKO:
        case E_MI_SYS_CHIP_IDX_IFORD:
            *pu16InputMaxWidth = 3840;
            break;
        case E_MI_SYS_CHIP_IDX_OPERA:
            *pu16InputMaxWidth = 2688;
            break;
        case E_MI_SYS_CHIP_IDX_IFADO:
            *pu16InputMaxWidth = 2560;
            break;
        default:
            *pu16InputMaxWidth = 0;
            DBG_ERR(876, "Chip %d not support \n", g_stIspModRes.eCurrChipIdx);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_PLATFORM_GetInputMinWidth(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *pu16InputMinWidth, MI_BOOL bY2bEnable)
{
    MI_BOOL bYuv422 = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY);

    if (MI_ISP_PIXEL_IS_BAYER(ePixelFormat) || (bY2bEnable && bYuv422))
    {
        *pu16InputMinWidth = g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_SOUFFLE ? 128 : 320;
    }
    else if (!bY2bEnable && bYuv422)
    {
        *pu16InputMinWidth = g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN ? 40 : 16;
    }
    else
    {
        *pu16InputMinWidth = 0;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PLATFORM_GetInputMinHeight(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *pu16InputMinHeight, MI_BOOL bY2bEnable)
{
    MI_BOOL bYuv422 = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY);

    if (MI_ISP_PIXEL_IS_BAYER(ePixelFormat) || (bY2bEnable && bYuv422))
    {
        *pu16InputMinHeight = g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_SOUFFLE ? 120 : 256;
    }
    else if (!bY2bEnable && bYuv422)
    {
        *pu16InputMinHeight = 16;
    }
    else
    {
        *pu16InputMinHeight = 0;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PLATFORM_GetInputMaxHeight(MI_ISP_ChnParam_t *pstIspChnParam, MI_U16 *pu16InputMaxHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHalVpeIspRotationType_e eMhalIspRotType = E_MHAL_ISP_ROTATION_Off;

    MI_ISP_TRANS_RotToMhalType(pstIspChnParam, &eMhalIspRotType);

    switch (eMhalIspRotType)
    {
        case E_MHAL_ISP_ROTATION_Off:
        case E_MHAL_ISP_MIRROR:
            switch (g_stIspModRes.eCurrChipIdx)
            {
                case E_MI_SYS_CHIP_IDX_MUFFIN:
                case E_MI_SYS_CHIP_IDX_SOUFFLE:
                case E_MI_SYS_CHIP_IDX_MARUKO:
                    *pu16InputMaxHeight = 8064;
                    break;
                case E_MI_SYS_CHIP_IDX_MOCHI:
                    *pu16InputMaxHeight = 3068;
                    break;
                case E_MI_SYS_CHIP_IDX_OPERA:
                    *pu16InputMaxHeight = 2688;
                    break;
                case E_MI_SYS_CHIP_IDX_IFORD:
                    *pu16InputMaxHeight = 3840;
                    break;
                case E_MI_SYS_CHIP_IDX_IFADO:
                    *pu16InputMaxHeight = 2560;
                    break;
                default:
                    *pu16InputMaxHeight = 0;
                    DBG_ERR(923, "Chip %d not support \n", g_stIspModRes.eCurrChipIdx);
                    s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
                    break;
            }
            break;
        case E_MHAL_ISP_ROTATION_90:
        case E_MHAL_ISP_ROTATION_180:
        case E_MHAL_ISP_ROTATION_270:
        case E_MHAL_ISP_FLIP:
        case E_MHAL_ISP_ROTATION_90_MIRROR:
        case E_MHAL_ISP_ROTATION_270_MIRROR:
            switch (g_stIspModRes.eCurrChipIdx)
            {
                case E_MI_SYS_CHIP_IDX_MUFFIN:
                    *pu16InputMaxHeight = 3536;
                    break;
                case E_MI_SYS_CHIP_IDX_MARUKO:
                    *pu16InputMaxHeight = 2160;
                    break;
                case E_MI_SYS_CHIP_IDX_OPERA:
                    *pu16InputMaxHeight = 2688;
                    break;
                case E_MI_SYS_CHIP_IDX_IFORD:
                    *pu16InputMaxHeight = 3840;
                    break;
                case E_MI_SYS_CHIP_IDX_SOUFFLE:
                    *pu16InputMaxHeight = 3504;
                    break;
                case E_MI_SYS_CHIP_IDX_IFADO:
                    *pu16InputMaxHeight = 2560;
                    break;
                default:
                    *pu16InputMaxHeight = 0;
                    DBG_ERR(962, "Chip %d not support \n", g_stIspModRes.eCurrChipIdx);
                    s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
                    break;
            }
            break;
        default:
            DBG_ERR(969, "eMhalIspRotType %d not support \n", eMhalIspRotType);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

static MI_BOOL _MI_ISP_PLATFORM_SegInputSupportPixel(MHalIspSegPos_e eSeg, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (MI_ISP_PIXEL_IS_BAYER(ePixelFormat))
    {
        if (MI_ISP_TRANS_PixelFormatToBayerBitId(ePixelFormat, &eBayerId, &eBitMode) != MI_SUCCESS)
        {
            DBG_ERR(34, "Trans pixelformat %d To BayerId Fail\n", ePixelFormat);
        }
    }

    switch (eSeg)
    {
        case E_MHAL_ISP_SEG_NONE:
            bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
                        || MI_ISP_PIXEL_IS_BAYER(ePixelFormat));
            break;
        case E_MHAL_ISP_SEG_1:
            bSupport = MI_ISP_PIXEL_IS_BAYER(ePixelFormat);
            break;
        case E_MHAL_ISP_SEG_2:
            bSupport = (eBitMode == E_MI_SYS_DATA_PRECISION_12BPP || eBitMode == E_MI_SYS_DATA_PRECISION_16BPP);
            break;
        case E_MHAL_ISP_SEG_3:
            bSupport = (eBitMode == E_MI_SYS_DATA_PRECISION_16BPP);
            break;
        case E_MHAL_ISP_SEG_4:
            bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB101010 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888);
            break;
        default:
            DBG_ERR(77, "seg %d not support \n", eSeg);
            break;
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportInputPixel(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_PixelFormat_e eInputPixel)
{
    MI_BOOL bSupport = FALSE;
    MHalIspSegPos_e eSeg = pstPassCommonRes->stPassSeg.eFrom;

    bSupport = _MI_ISP_PLATFORM_SegInputSupportPixel(eSeg, eInputPixel);

    return bSupport;
}

static MI_BOOL _MI_ISP_PLATFORM_SegOutputSupportPixel(MHalIspSegPos_e eSeg, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (MI_ISP_PIXEL_IS_BAYER(ePixelFormat))
    {
        if (MI_ISP_TRANS_PixelFormatToBayerBitId(ePixelFormat, &eBayerId, &eBitMode) != MI_SUCCESS)
        {
            DBG_ERR(97, "Trans pixelformat %d To BayerId Fail\n", ePixelFormat);
        }
    }

    switch (eSeg)
    {
        case E_MHAL_ISP_SEG_NONE:
        case E_MHAL_ISP_SEG_4:
            bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21);
            break;
        case E_MHAL_ISP_SEG_1:
            bSupport = (eBitMode == E_MI_SYS_DATA_PRECISION_12BPP || eBitMode == E_MI_SYS_DATA_PRECISION_16BPP);
            break;
        case E_MHAL_ISP_SEG_2:
            bSupport = (eBitMode == E_MI_SYS_DATA_PRECISION_16BPP);
            break;
        case E_MHAL_ISP_SEG_3:
            bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB101010 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888);
            break;
        default:
            DBG_ERR(132, "seg %d not support \n", eSeg);
            break;
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportOutputPixel(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_PORT portId, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;
    MHalIspSegPos_e eSeg = pstPassCommonRes->stPassSeg.eTo;

    if (portId == E_MI_ISP_OUTPUTPORT0_REALSCL || portId == E_MI_ISP_OUTPUTPORT3_REALLDC)
    {
        bSupport = TRUE;
    }
    else if (portId == E_MI_ISP_OUTPUTPORT1)
    {
        if (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_DMA420)
        {
            bSupport = _MI_ISP_PLATFORM_DMA420OutputSupportPixel(ePixelFormat);
        }
        else
        {
            bSupport = _MI_ISP_PLATFORM_SegOutputSupportPixel(eSeg, ePixelFormat);
        }
    }
    else if (portId == E_MI_ISP_OUTPUTPORT2_IR)
    {
        bSupport = _MI_ISP_PLATFORM_IROutputSupportPixel(ePixelFormat);
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_InputCERelayOnPixel(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;

    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
    {
        MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
        MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

        if (MI_ISP_TRANS_PixelFormatToBayerBitId(ePixelFormat, &eBayerId, &eBitMode) == MI_SUCCESS)
        {
            bSupport = (eBitMode == E_MI_SYS_DATA_PRECISION_10BPP || eBitMode == E_MI_SYS_DATA_PRECISION_12BPP);
        }
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT || eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0)
    {
        bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY);
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

