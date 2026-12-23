#ifdef MI_ISP_IMPL_C

#define MI_ISP_CHIP_IS_I7_OR_I6C(pstModuRes) \
    ((pstModuRes)->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || (pstModuRes)->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C)

#define MI_ISP_CHIP_IS_M6P_OR_I6C(pstModuRes) \
    ((pstModuRes)->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P || (pstModuRes)->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C)

#define MI_ISP_PIXEL_IS_BAYER(ePixelFormat)                       \
    ((ePixelFormat) >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE        \
     && (ePixelFormat) <= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)

static inline MI_BOOL _MI_ISP_PLATFORM_SegInputSupportPixel(MHalIspSegPos_e eSeg, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (MI_ISP_PIXEL_IS_BAYER(ePixelFormat))
    {
        if (MI_ISP_TRANS_PixelFormatToBayerBitId(ePixelFormat, &eBayerId, &eBitMode) != MI_SUCCESS)
        {
            DBG_ERR(33, "Trans pixelformat %d To BayerId Fail\n", ePixelFormat);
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
            DBG_ERR(76, "seg %d not support \n", eSeg);
            break;
    }

    return bSupport;
}

static inline MI_BOOL _MI_ISP_PLATFORM_SegOutputSupportPixel(MHalIspSegPos_e eSeg, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (MI_ISP_PIXEL_IS_BAYER(ePixelFormat))
    {
        if (MI_ISP_TRANS_PixelFormatToBayerBitId(ePixelFormat, &eBayerId, &eBitMode) != MI_SUCCESS)
        {
            DBG_ERR(96, "Trans pixelformat %d To BayerId Fail\n", ePixelFormat);
        }
    }

    switch (eSeg)
    {
        case E_MHAL_ISP_SEG_NONE:
        case E_MHAL_ISP_SEG_4:
            bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422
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
            DBG_ERR(131, "seg %d not support \n", eSeg);
            break;
    }

    return bSupport;
}

static inline MI_BOOL _MI_ISP_PLATFORM_DMA420OutputSupportPixel(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;

    bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR);

    return bSupport;
}

static inline MI_BOOL _MI_ISP_PLATFORM_IROutputSupportPixel(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;

    bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420);

    return bSupport;
}

inline MI_BOOL MI_ISP_PLATFORM_SupportInputCrop(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bSupport = FALSE;

    if (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA)
    {
        bSupport = (pstPassCommonRes->stInputPortRes[0].stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
                    && pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE);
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

MI_BOOL MI_ISP_PLATFORM_SupportOutputPixel(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_PORT portId, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;
    MHalIspSegPos_e eSeg = pstPassCommonRes->stPassSeg.eTo;

    switch (portId)
    {
        case E_MI_ISP_OUTPUTPORT0_REALSCL:
            bSupport = TRUE;
            break;
        case E_MI_ISP_OUTPUTPORT1:
            if (MI_ISP_PLATFORM_SupportDMA420(pstPassCommonRes))
            {
                bSupport = _MI_ISP_PLATFORM_DMA420OutputSupportPixel(ePixelFormat);
            }
            else
            {
                bSupport = _MI_ISP_PLATFORM_SegOutputSupportPixel(eSeg, ePixelFormat);
            }
            break;
        case E_MI_ISP_OUTPUTPORT2_IR:
            bSupport = _MI_ISP_PLATFORM_IROutputSupportPixel(ePixelFormat);
            break;
        default:
            break;
    }

    return bSupport;
}

inline MI_BOOL MI_ISP_PLATFORM_SupportRot(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if (MI_ISP_CHIP_IS_I7_OR_I6C(pstModuRes) && pstChnRes->stCustSegAttr.eMode == E_MI_ISP_CUST_SEG_MODE_NONE
        && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_ROT))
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

inline MI_BOOL MI_ISP_PLATFORM_SupportFlip(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if (MI_ISP_CHIP_IS_I7_OR_I6C(pstModuRes) && pstChnRes->stCustSegAttr.eMode == E_MI_ISP_CUST_SEG_MODE_NONE
        && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_ROT))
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

inline MI_BOOL MI_ISP_PLATFORM_SupportHdr(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_HDRType_e eHdrType)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if (MI_ISP_CHIP_IS_I7_OR_I6C(pstModuRes) && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_HDR))
    {
        MI_SYS_PixelFormat_e eInputPixel = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;

        bSupport = (eHdrType == E_MI_ISP_HDR_TYPE_VC || eHdrType == E_MI_ISP_HDR_TYPE_DOL);
        if (eInputPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
        {
            bSupport = MI_ISP_PIXEL_IS_BAYER(eInputPixel) && bSupport;
        }
    }

    return bSupport;
}

inline MI_BOOL MI_ISP_PLATFORM_SupportMirror(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if (MI_ISP_CHIP_IS_I7_OR_I6C(pstModuRes) && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_MIRROR))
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

inline MI_BOOL MI_ISP_PLATFORM_Support3DNR(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_3DNR_Level_e *pe3dnrLevel)
{
    MI_BOOL bSupport = FALSE;

    if (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_3DNR)
    {
        MI_SYS_PixelFormat_e eInputPixel = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;

        bSupport = TRUE;
        if (eInputPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
        {
            bSupport = MI_ISP_PIXEL_IS_BAYER(eInputPixel);
        }

        if (*pe3dnrLevel > E_MI_ISP_3DNR_LEVEL6)
        {
            DBG_WRN(327, "3dnr level %d, max %d, use max value \n", *pe3dnrLevel, E_MI_ISP_3DNR_LEVEL6);
            *pe3dnrLevel = E_MI_ISP_3DNR_LEVEL6;
        }
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportRgbIr(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if (MI_ISP_CHIP_IS_I7_OR_I6C(pstModuRes) && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RGBIR))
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

MI_BOOL MI_ISP_PLATFORM_SupportDMA420(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bSupport = FALSE;

    if (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_DMA420)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

inline MI_BOOL MI_ISP_PLATFORM_RotFlipRelyOn3Dnr(MI_SYS_Rotate_e eRot, MI_BOOL bFlip, MI_ISP_3DNR_Level_e e3dnrLevel)
{
    MI_BOOL bSupport = TRUE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if (pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7)
    {
        if ((eRot != E_MI_SYS_ROTATE_NONE || bFlip == TRUE) && e3dnrLevel == E_MI_ISP_3DNR_LEVEL_OFF)
        {
            DBG_ERR(377, "rot %d,flip %d need 3dnr level %d > 0 \n", eRot, bFlip, e3dnrLevel);
            bSupport = FALSE;
        }
    }

    return bSupport;
}

inline MI_BOOL MI_ISP_PLATFORM_SupportOutputCEMode(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_PORT portId, MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            bSupport = TRUE;
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
            if (MI_ISP_CHIP_IS_M6P_OR_I6C(pstModuRes) && MI_ISP_PLATFORM_SupportDMA420(pstPassCommonRes)
                && portId == E_MI_ISP_OUTPUTPORT1)
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(408, "chnip %d output %d not support compress %d \n", pstModuRes->eCurrChipIdx, portId, eCompressMode);
            }
            break;
        default:
            DBG_ERR(416, "output not support compress %d \n", eCompressMode);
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
            if (MI_ISP_CHIP_IS_I7_OR_I6C(pstModuRes) && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA))
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(446, "chnip %d input not support compress %d \n", pstModuRes->eCurrChipIdx, eCompressMode);
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
        case E_MI_SYS_COMPRESS_MODE_SFBC0:
            if (pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA))
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(461, "chnip %d input not support compress %d \n", pstModuRes->eCurrChipIdx, eCompressMode);
            }
            break;
        default:
            DBG_ERR(468, "output not support compress %d \n", eCompressMode);
            break;
    }

    return bSupport;
}

inline MI_BOOL MI_ISP_PLATFORM_InputCERelayOnPixel(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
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

inline MI_BOOL MI_ISP_PLATFORM_OutputCERelayOnPixel(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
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

inline MI_BOOL MI_ISP_PLATFORM_SupportPhylayoutType(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_FrameData_PhySignalType ePhylayoutType)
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

inline MI_BOOL MI_ISP_PLATFORM_GetStrideAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16StrideAlign)
{
    MI_BOOL bRet = TRUE;

    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
        {
            *pu16StrideAlign = 32;
        }
        else
        {
            *pu16StrideAlign = 16;
        }
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
    {
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
            || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        {
            *pu16StrideAlign = 64;
        }
        else
        {
            *pu16StrideAlign = 1;
            DBG_ERR(592, " compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
            bRet = FALSE;
        }
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
    {
        *pu16StrideAlign = 2;
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0)
    {
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        {
            *pu16StrideAlign = 96;
        }
        else
        {
            *pu16StrideAlign = 1;
            DBG_ERR(609, " compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
            bRet = FALSE;
        }
    }
    else
    {
        *pu16StrideAlign = 1;
        DBG_ERR(616, "not support compress mode %d \n", eCompressMode);
        bRet = FALSE;
    }

    return bRet;
}

MI_BOOL MI_ISP_PLATFORM_GetOutputAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SYS_WindowSize_t *pstOutputAlign)
{
    MI_BOOL bRet = TRUE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    pstOutputAlign->u16Width = 2;
    pstOutputAlign->u16Height = 2;

    if (MI_ISP_CHIP_IS_M6P_OR_I6C(pstModuRes) && eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT
        && ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        pstOutputAlign->u16Width = 16;
    }

    return bRet;
}

inline MI_BOOL MI_ISP_PLATFORM_SupportY2B(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;
    MI_BOOL bSupport = FALSE;

    if (pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA))
    {
        bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
                    || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY);
    }

    return bSupport;
}

inline MI_BOOL MI_ISP_PLATFORM_MultiDevIdSupport(MI_ISP_DEV MultiDevId)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModeRes = &g_stIspModRes;

    if (!(MultiDevId & MI_ISP_MULTI_DEV_MASK))
    {
        bSupport = TRUE;
    }
    else if (pstModeRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7)
    {
        bSupport = (MultiDevId == MI_ISP_CREATE_MULTI_DEV(MI_ISP_DEV0));
    }

    return bSupport;
}

inline MI_BOOL MI_ISP_PLATFORM_GetRotExtraBufferEn(MI_SYS_WindowRect_t *pstInputWinSize, MI_U32 u32MaxFps, MI_BOOL *pbExtraEn)
{
    MI_BOOL bRet = TRUE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = pstModuRes->pstModuleDbgAttr;

    if (pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C)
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

#endif
