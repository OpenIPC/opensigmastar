#ifdef MI_ISP_IMPL_C

#define MI_ISP_CHIP_IN(pstModuRes, from, to) \
    ((pstModuRes)->eCurrChipIdx >= E_MI_SYS_CHIP_IDX_##from && (pstModuRes)->eCurrChipIdx <= E_MI_SYS_CHIP_IDX_##to)

#define MI_ISP_PIXEL_IS_BAYER(ePixelFormat)                       \
    ((ePixelFormat) >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE        \
     && (ePixelFormat) <= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)

MI_ISP_IMPL_ModuleRes_t g_stIspModRes;

static MI_BOOL _MI_ISP_PLATFORM_DMA420OutputSupportPixel(MI_SYS_PixelFormat_e ePixelFormat)
{
    if ((ePixelFormat < E_MI_SYS_PIXEL_FRAME_FBC_420) && ((int)((0x7dc0fU >> (ePixelFormat & 0xff)) << 0x1f) < 0))
        return 1;
    return ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8;
}

static MI_BOOL _MI_ISP_PLATFORM_IROutputSupportPixel(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;

    bSupport = (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420);

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportInputCrop(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL MVar1;
    u32 uVar2;

    uVar2 = pstPassCommonRes->u32PassSegFuncMask & 1;
    MVar1 = (MI_BOOL)uVar2;
    if (uVar2 != 0)
    {
        if (pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == 1)
            return pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE;
        MVar1 = 0;
    }
    return MVar1;
}

MI_BOOL MI_ISP_PLATFORM_SupportRot(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_BOOL bY2bEnable)
{
    MI_BOOL bSupport = FALSE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    if ((pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN || MI_ISP_CHIP_IN(pstModuRes, MARUKO, IFORD))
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
    u32 uVar1;
    MI_SYS_PixelFormat_e MVar2;
    MI_BOOL MVar3;

    uVar1 = pstPassCommonRes->u32PassSegFuncMask & 4;
    MVar3 = (MI_BOOL)uVar1;
    if (uVar1 != 0)
    {
        MVar2 = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;
        if ((g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN) || (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MARUKO))
        {
            if (eHdrType - E_MI_ISP_HDR_TYPE_VC < 2)
            {
                MVar3 = 1;
            }
            else
                MVar3 = 0;
        }
        else if (g_stIspModRes.eCurrChipIdx - E_MI_SYS_CHIP_IDX_OPERA < 3)
        {
            if (eHdrType - E_MI_ISP_HDR_TYPE_VC < 3)
            {
                MVar3 = 1;
            }
            else
                MVar3 = eHdrType == E_MI_ISP_HDR_TYPE_DCG;
        }
        else
            MVar3 = 0;
        if ((MVar2 != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX) && (0x3b < MVar2 - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE))
            MVar3 = 0;
    }
    return MVar3;
}

MI_BOOL MI_ISP_PLATFORM_SupportHDRFusionType(MI_ISP_HDRFusionType_e eHDRFusionType)
{
    MI_BOOL bSupport = TRUE;

    if (g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_SOUFFLE && eHDRFusionType >= E_MI_ISP_HDR_FUSION_TYPE_3TO1)
    {
        DBG_ERR(0x14b, "chip %d,not support HDRExposureType %d \n", g_stIspModRes.eCurrChipIdx, eHDRFusionType);
        bSupport = FALSE;
    }

    return bSupport;
}

MI_BOOL MI_ISP_PLATFORM_SupportHDRExposureType(MI_U16 u16HDRExposureTypeMask)
{
    MI_BOOL bSupport = TRUE;

    if (g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_SOUFFLE && (u16HDRExposureTypeMask & E_MI_ISP_HDR_EXPOSURE_TYPE_MEDIUM))
    {
        DBG_ERR(0x164, "chip %d,not support HDRExposureType %d \n", g_stIspModRes.eCurrChipIdx, u16HDRExposureTypeMask);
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
    MI_BOOL bVar1;
    MI_SYS_PixelFormat_e MVar2;

    if ((pstPassCommonRes->u32PassSegFuncMask & 0x20) == 0)
        return 0;
    MVar2 = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;
    if ((MVar2 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (MVar2 == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY))
    {
        if (g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_MOCHI)
        {
            bVar1 = 0;
            if (bY2bEnable != 0)
                bVar1 = 1;
            goto LAB_600033ce;
        }
    }
    else if (MVar2 != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
    {
        bVar1 = MVar2 - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE < 0x3c;
        goto LAB_600033ce;
    }
    bVar1 = 1;
LAB_600033ce:
    if (E_MI_ISP_3DNR_LEVEL6 < *pe3dnrLevel)
    {
        DBG_WRN(417, "3dnr level %d, max %d, use max value \n", *pe3dnrLevel, 6);
        *pe3dnrLevel = E_MI_ISP_3DNR_LEVEL6;
    }
    return bVar1;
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
            DBG_ERR(0x1d6, "rot %d,flip %d need 3dnr level %d > 0 \n", eRot, bFlip, e3dnrLevel);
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
            if (MI_ISP_CHIP_IN(&g_stIspModRes, MOCHI, IFORD) && MI_ISP_PLATFORM_SupportDMA420(pstPassCommonRes)
                && portId == E_MI_ISP_OUTPUTPORT1)
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(0x1f9, "chnip %d output %d not support compress %d \n", g_stIspModRes.eCurrChipIdx, portId, eCompressMode);
            }
            break;
        default:
            DBG_ERR(0x201, "output not support compress %d \n", eCompressMode);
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
            if ((pstModuRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN || MI_ISP_CHIP_IN(pstModuRes, MARUKO, IFORD))
                && (pstPassCommonRes->u32PassSegFuncMask & E_MI_ISP_FUNC_RDMA))
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(0x223, "chnip %d input not support compress %d \n", pstModuRes->eCurrChipIdx, eCompressMode);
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
                DBG_ERR(0x232, "chnip %d input not support compress %d \n", pstModuRes->eCurrChipIdx, eCompressMode);
            }
            break;
        default:
            DBG_ERR(0x239, "output not support compress %d \n", eCompressMode);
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
    MI_U16 MVar2;

    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        if (ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR < 2)
        {
            MVar2 = 0x20;
        }
        else
            MVar2 = 0x10;
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
    {
        if ((E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < ePixelFormat) || (-1 < (int)((0x4801U >> (ePixelFormat & 0xff)) << 0x1f)))
        {
            *pu16StrideAlign = 1;
            DBG_ERR(693, " compress mode %d not support pixelformat %d \n", 5, ePixelFormat);
            return 0;
        }
        MVar2 = 0x40;
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
    {
        MVar2 = 2;
    }
    else
    {
        if (eCompressMode != E_MI_SYS_COMPRESS_MODE_SFBC0)
        {
            *pu16StrideAlign = 1;
            DBG_ERR(717, "not support compress mode %d \n", eCompressMode);
            return 0;
        }
        if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        {
            *pu16StrideAlign = 1;
            DBG_ERR(710, " compress mode %d not support pixelformat %d \n", 7, ePixelFormat);
            return 0;
        }
        MVar2 = 0x60;
    }
    *pu16StrideAlign = MVar2;
    return 1;
}

MI_BOOL MI_ISP_PLATFORM_GetOutputAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SYS_WindowSize_t *pstOutputAlign)
{
    MI_BOOL bRet = TRUE;
    MI_ISP_IMPL_ModuleRes_t *pstModuRes = &g_stIspModRes;

    pstOutputAlign->u16Width  = 2;
    pstOutputAlign->u16Height = 2;

    if ((MI_ISP_CHIP_IN(pstModuRes, MOCHI, OPERA) || MI_ISP_CHIP_IN(pstModuRes, IFORD, IFORD)) && eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT
        && ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        pstOutputAlign->u16Width = 16;
    }

    return bRet;
}

MI_BOOL MI_ISP_PLATFORM_SupportY2B(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL MVar1;
    u32 uVar2;

    if (g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_MUFFIN)
        return 0;
    uVar2 = pstPassCommonRes->u32PassSegFuncMask & 1;
    MVar1 = (MI_BOOL)uVar2;
    if (uVar2 != 0)
    {
        if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            return ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3;
        MVar1 = 1;
    }
    return MVar1;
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
    u32 uVar1;

    if ((g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MARUKO) || (g_stIspModRes.eCurrChipIdx - E_MI_SYS_CHIP_IDX_SOUFFLE < 2))
    {
        uVar1 = (g_stIspModRes.pstModuleDbgAttr)->s32RotExtraBuf;
        if (uVar1 < 2)
            goto LAB_600038f8;
        if (0x76a6ffff < (u32)pstInputWinSize->u16Width * (u32)pstInputWinSize->u16Height * u32MaxFps * 0xb)
        {
            uVar1 = 1;
            goto LAB_600038f8;
        }
    }
    uVar1 = 0;
LAB_600038f8:
    *pbExtraEn = (MI_BOOL)uVar1;
    return 1;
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
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
                        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8);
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

MI_BOOL MI_ISP_PLATFORM_SupportRgbIr(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL MVar1;
    MI_SYS_PixelFormat_e MVar3;
    u32 uVar2;

    if ((g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_MUFFIN) && (3 < g_stIspModRes.eCurrChipIdx - E_MI_SYS_CHIP_IDX_MARUKO))
        return 0;
    uVar2 = pstPassCommonRes->u32PassSegFuncMask & 0x40;
    MVar1 = (MI_BOOL)uVar2;
    if (uVar2 != 0)
    {
        MVar3 = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;
        if (MVar3 != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
            return MVar3 - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE < 0x3c;
        MVar1 = 1;
    }
    return MVar1;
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

MI_S32 MI_ISP_PLATFORM_GetInputMaxWidth(MI_U16 *pu16InputMaxWidth)
{
    MI_U16 MVar1;

    if ((g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN) || (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_SOUFFLE))
    {
        MVar1 = 0x1248;
    }
    else
    {
        if (1 < g_stIspModRes.eCurrChipIdx - E_MI_SYS_CHIP_IDX_MOCHI)
        {
            if (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_OPERA)
            {
                *pu16InputMaxWidth = 0xa80;
                return 0;
            }
            if (g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_IFORD)
            {
                *pu16InputMaxWidth = 0;
                DBG_ERR(844, "Chip %d not support \n", g_stIspModRes.eCurrChipIdx);
                return -0x5ff87ffd;
            }
        }
        MVar1 = 0xf00;
    }
    *pu16InputMaxWidth = MVar1;
    return 0;
}

MI_S32 MI_ISP_PLATFORM_GetInputMaxHeight(MI_ISP_ChnParam_t *pstIspChnParam, MI_U16 *pu16InputMaxHeight)
{
    MI_S32 MVar1;
    MI_U16 MVar3;
    MHalVpeIspRotationType_e eMhalIspRotType;

    eMhalIspRotType = E_MHAL_ISP_ROTATION_Off;
    MI_ISP_TRANS_RotToMhalType(pstIspChnParam,&eMhalIspRotType);
    switch (eMhalIspRotType)
    {
        case E_MHAL_ISP_ROTATION_Off:
        case E_MHAL_ISP_MIRROR:
            if ((g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN) || (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_SOUFFLE))
            {
            LAB_600040ba:
                MVar3 = 0x1f80;
            }
            else if (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MOCHI)
            {
                MVar3 = 0xbfc;
            }
            else
            {
                if (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MARUKO)
                    goto LAB_600040ba;
                if (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_OPERA)
                    goto LAB_600040e2;
                if (g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_IFORD)
                {
                    *pu16InputMaxHeight = 0;
                    DBG_ERR(887, "Chip %d not support \n", g_stIspModRes.eCurrChipIdx);
                    MVar1 = -0x5ff87ffd;
                    goto LAB_600040c2;
                }
            LAB_600040ec:
                MVar3 = 0xf00;
            }
            break;
        case E_MHAL_ISP_ROTATION_90:
        case E_MHAL_ISP_ROTATION_180:
        case E_MHAL_ISP_ROTATION_270:
        case E_MHAL_ISP_FLIP:
        case E_MHAL_ISP_ROTATION_90_MIRROR:
        case E_MHAL_ISP_ROTATION_270_MIRROR:
            if (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MUFFIN)
            {
                MVar3 = 0xdd0;
            }
            else if (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_MARUKO)
            {
                MVar3 = 0x870;
            }
            else
            {
                if (g_stIspModRes.eCurrChipIdx != E_MI_SYS_CHIP_IDX_OPERA)
                {
                    if (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_IFORD)
                        goto LAB_600040ec;
                    MVar1 = 0;
                    if (g_stIspModRes.eCurrChipIdx == E_MI_SYS_CHIP_IDX_SOUFFLE)
                    {
                        *pu16InputMaxHeight = 0xdb0;
                        goto LAB_600040c2;
                    }
                    *pu16InputMaxHeight = 0;
                    DBG_ERR(922, "Chip %d not support \n", g_stIspModRes.eCurrChipIdx);
                    MVar1 = -0x5ff87ffd;
                    goto LAB_600040c2;
                }
            LAB_600040e2:
                MVar3 = 0xa80;
            }
            break;
        default:
            DBG_ERR(929, "eMhalIspRotType %d not support \n", eMhalIspRotType);
            MVar1 = -0x5ff87ffd;
            goto LAB_600040c2;
    }
    MVar1 = 0;
    *pu16InputMaxHeight = MVar3;
LAB_600040c2:
    return MVar1;
}

#endif
