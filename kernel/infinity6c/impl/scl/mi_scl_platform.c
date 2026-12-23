#ifdef MI_SCL_IMPL_C

#define MI_SCL_CHIP_IS_M6P_OR_I6C(pstModeRes) \
    ((pstModeRes)->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P || (pstModeRes)->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C)

MI_BOOL MI_SCL_PLATFORM_SupportRdmaCrop(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U32 u32BindMode, MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = FALSE;

    if ((eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1 || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA2
         || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
        && u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE && eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

inline MI_BOOL MI_SCL_PLATFORM_SupportOutputCrop(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = TRUE;

    if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        bSupport = FALSE;
    }

    return bSupport;
}

inline MI_BOOL MI_SCL_PLATFORM_DevSupportRot(MI_U32 u32SclSrcMask)
{
    MI_BOOL bSupport = FALSE;

    if (u32SclSrcMask & (1 << E_MI_SCL_SRC_FROM_RDMA_ROT))
    {
        bSupport = TRUE;
    }

    return bSupport;
}

MI_BOOL MI_SCL_PLATFORM_DevSupportInputCE(MI_U32 u32SclSrcMask, MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = FALSE;
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            if (u32SclSrcMask != (1 << E_MI_SCL_SRC_FROM_RDMA_MAP))
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(73, "scl input SrcMask %d only have MAP dev, not support compress %d \n", u32SclSrcMask, eCompressMode);
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
            if (MI_SCL_CHIP_IS_M6P_OR_I6C(pstModeRes) && (u32SclSrcMask & (1 << E_MI_SCL_SRC_FROM_RDMA0)))
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(92, "scl chip %d,input SrcMask %d not support compress %d \n", pstModeRes->eCurrChipIdx, u32SclSrcMask,
                        eCompressMode);
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_SFBC2:
            if (u32SclSrcMask & (1 << E_MI_SCL_SRC_FROM_RDMA_MAP))
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(106, "scl input SrcMask %d not support compress %d \n", u32SclSrcMask, eCompressMode);
            }
            break;
        default:
            DBG_ERR(113, "scl input not support compress %d \n", eCompressMode);
            break;
    }

    return bSupport;
}

MI_BOOL MI_SCL_PLATFORM_SupportInputCE(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = FALSE;
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            if (eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_MAP)
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(132, "scl input Src %d, not support compress %d \n", eSrcSelect, eCompressMode);
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
            if (MI_SCL_CHIP_IS_M6P_OR_I6C(pstModeRes) && eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0)
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(150, "scl chip %d,input Src %d not support compress %d \n", pstModeRes->eCurrChipIdx, eSrcSelect,
                        eCompressMode);
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_SFBC2:
            if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_MAP)
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(164, "scl input Src %d not support compress %d \n", eSrcSelect, eCompressMode);
            }
            break;
        default:
            DBG_ERR(171, "scl input not support compress %d \n", eCompressMode);
            break;
    }

    return bSupport;
}

inline MI_BOOL MI_SCL_PLATFORM_SupportOutputCE(MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = FALSE;
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            bSupport = TRUE;
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
            if (MI_SCL_CHIP_IS_M6P_OR_I6C(pstModeRes))
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(199, "scl chip %d output not support compress %d \n", pstModeRes->eCurrChipIdx, eCompressMode);
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_IFC:
            if (pstModeRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C)
            {
                bSupport = TRUE;
            }
            break;
        default:
            DBG_ERR(214, "scl output not support compress %d \n", eCompressMode);
            break;
    }

    return bSupport;
}

MI_BOOL MI_SCL_PLATFORM_SupportInputBufferConfig(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = FALSE;

    if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1 || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA2
        || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_MAP)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

MI_BOOL MI_SCL_PLATFORM_SupportInputImiEmiMode(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = FALSE;

    if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1 || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA2)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

MI_BOOL MI_SCL_PLATFORM_SupportInputIspRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = FALSE;

    if (eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME || eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME1)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

MI_BOOL MI_SCL_PLATFORM_SupportInputYuvRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = FALSE;

    if (eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME || eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME1)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

inline MI_BOOL MI_SCL_PLATFORM_SupportInputRingMode(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = FALSE;

    if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_MAP)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

MI_BOOL MI_SCL_PLATFORM_SupportOutputTileMode(MI_SCL_HWSclId_e eHWSclId)
{
    MI_BOOL bSupport = FALSE;
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;

    switch (eHWSclId)
    {
        case E_MI_SCL_HWSCL2:
        case E_MI_SCL_HWSCL6:
        case E_MI_SCL_HWSCL8:
            if (pstModeRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7)
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(298, "scl chip %d HWSclId %d not support tilemode \n", pstModeRes->eCurrChipIdx, eHWSclId);
            }
            break;
        default:
            DBG_ERR(305, "scl HWSclId %d not support tilemode\n", eHWSclId);
            break;
    }

    return bSupport;
}

MI_BOOL MI_SCL_PLATFORM_SupportMirrorPixel(MI_BOOL bMirror, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = TRUE;
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;

    if (MI_SCL_CHIP_IS_M6P_OR_I6C(pstModRes) && bMirror == TRUE)
    {
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
        {
            bSupport = FALSE;
            DBG_ERR(345, "chip %d,pixel %d,not support Mirror enable\n", pstModRes->eCurrChipIdx, ePixelFormat);
        }
    }

    return bSupport;
}

inline MI_BOOL MI_SCL_PLATFORM_SupportOutputRing(MHalVpeDmaPort_e eSclId)
{
    MI_BOOL bSupport = FALSE;
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = pstModeRes->pstModuleDbgAttr;

    if (pstModuleDbgAttr->bEnableMultiRing != TRUE)
    {
        bSupport = TRUE;
    }
    else if (pstModeRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C && eSclId == E_MHAL_SCL_OUTPUT_PORT0)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

MI_BOOL MI_SCL_PLATFORM_SupportOutputImi(MI_SYS_PixelFormat_e ePixelFmt)
{
    MI_BOOL bSupport = TRUE;
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;

    if (MI_SCL_CHIP_IS_M6P_OR_I6C(pstModRes) && ePixelFmt != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        bSupport = FALSE;
    }

    return bSupport;
}

inline MI_S32 MI_SCL_PLATFORM_GetFrameIndex(MHalVpeWDMAType_e enWdmaType, MI_U32 u32SequenceNumber, MI_U32 *pu32FrameIndex)
{
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;

    if (pstModeRes->eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
    {
        *pu32FrameIndex = (u32SequenceNumber & 0x3) + 1;
    }
    else
    {
        MI_U8 u8newFrameIndex = 1 << (u32SequenceNumber % 3);

        if (pstModeRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C && enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
        {
            MI_U8 u8OldFrameIndex = u32SequenceNumber & 0xff;

            *pu32FrameIndex = (u8newFrameIndex << 8) | u8OldFrameIndex;
        }
        else
        {
            *pu32FrameIndex = u8newFrameIndex;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PLATFORM_GetInputWHAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode,
                                       MI_SYS_WindowSize_t *pstWinAlign)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        switch (eCompressMode)
        {
            case E_MI_SYS_COMPRESS_MODE_NONE:
                switch (ePixelFormat)
                {
                    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                        pstWinAlign->u16Width = 8;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                    case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                    case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                        pstWinAlign->u16Width = 4;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                        pstWinAlign->u16Width = 16;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                    case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                        pstWinAlign->u16Width = 32;
                        break;
                    default:
                        pstWinAlign->u16Width = 1;
                        DBG_ERR(501, "scl layout %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode,
                                ePixelFormat);
                        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                        break;
                }
                break;
            case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                {
                    pstWinAlign->u16Width = 32;
                }
                else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstWinAlign->u16Width = 64;
                }
                else
                {
                    pstWinAlign->u16Width = 1;
                    DBG_ERR(520, "scl layout %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
                break;
            case E_MI_SYS_COMPRESS_MODE_SFBC2:
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstWinAlign->u16Width = 2;
                }
                else
                {
                    pstWinAlign->u16Width = 1;
                    DBG_ERR(534, "scl layout %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
                break;
            default:
                pstWinAlign->u16Width = 1;
                DBG_ERR(542, "scl layout %d not support compress mode %d \n", eBindType, eCompressMode);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                break;
        }
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        if (eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC2)
        {
            if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                pstWinAlign->u16Width = 2;
            }
            else
            {
                pstWinAlign->u16Width = 1;
                DBG_ERR(557, "scl RDMA compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            }
        }
        else
        {
            pstWinAlign->u16Width = 1;
            DBG_ERR(564, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        pstWinAlign->u16Width = 2;
    }
    pstWinAlign->u16Height = 2;

    return s32Ret;
}

inline MI_S32 MI_SCL_PLATFORM_GetBufferWinAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode,
                                                MI_SYS_WindowSize_t *pstBufferWinAlign)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        switch (eCompressMode)
        {
            case E_MI_SYS_COMPRESS_MODE_NONE:
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
                {
                    pstBufferWinAlign->u16Width = 32;
                }
                else
                {
                    pstBufferWinAlign->u16Width = 16;
                }
                pstBufferWinAlign->u16Height = 2;
                break;
            case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                {
                    pstBufferWinAlign->u16Width = 32;
                    pstBufferWinAlign->u16Height = 2;
                }
                else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstBufferWinAlign->u16Width = 64;
                    pstBufferWinAlign->u16Height = 2;
                }
                else
                {
                    pstBufferWinAlign->u16Width = 1;
                    pstBufferWinAlign->u16Height = 1;
                    DBG_ERR(614, "scl eBindType %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
                break;
            case E_MI_SYS_COMPRESS_MODE_SFBC2:
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstBufferWinAlign->u16Width = 16;
                    pstBufferWinAlign->u16Height = 2;
                }
                else
                {
                    pstBufferWinAlign->u16Width = 1;
                    pstBufferWinAlign->u16Height = 1;
                    DBG_ERR(630, "scl eBindType %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
                break;
            case E_MI_SYS_COMPRESS_MODE_IFC:
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstBufferWinAlign->u16Width = 128;
                    pstBufferWinAlign->u16Height = 8;
                }
                else
                {
                    pstBufferWinAlign->u16Width = 1;
                    pstBufferWinAlign->u16Height = 1;
                    DBG_ERR(647, "scl eBindType %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
                break;
            default:
                pstBufferWinAlign->u16Width = 1;
                pstBufferWinAlign->u16Height = 1;
                DBG_ERR(656, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                break;
        }
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        switch (eCompressMode)
        {
            case E_MI_SYS_COMPRESS_MODE_SFBC2:
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstBufferWinAlign->u16Width = 16;
                    pstBufferWinAlign->u16Height = 2;
                }
                else
                {
                    pstBufferWinAlign->u16Width = 1;
                    pstBufferWinAlign->u16Height = 1;
                    DBG_ERR(673, "scl eBindType %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
                break;
            case E_MI_SYS_COMPRESS_MODE_IFC:
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstBufferWinAlign->u16Width = 128;
                    pstBufferWinAlign->u16Height = 8;
                }
                else
                {
                    pstBufferWinAlign->u16Width = 1;
                    pstBufferWinAlign->u16Height = 1;
                    DBG_ERR(690, "scl eBindType %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
                break;
            case E_MI_SYS_COMPRESS_MODE_NONE:
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
                {
                    pstBufferWinAlign->u16Width = 32;
                }
                else
                {
                    pstBufferWinAlign->u16Width = 16;
                }
                pstBufferWinAlign->u16Height = 2;
                break;
            default:
                pstBufferWinAlign->u16Width = 1;
                pstBufferWinAlign->u16Height = 1;
                DBG_ERR(713, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                break;
        }
    }
    else
    {
        pstBufferWinAlign->u16Width = 2;
        pstBufferWinAlign->u16Height = 2;
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_PLATFORM_GetDevSrcSelectMask(MI_SCL_DEV devId, MI_U32 *pu32SrcSelectMask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;

    switch (devId)
    {
        case MI_SCL_DEV_ISP_REALTIME0:
            *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_ISP_REALTIME;
            break;
        case MI_SCL_DEV_RDMA0:
            *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_RDMA0;
            break;
        case MI_SCL_DEV_VIF_REALTIME0:
            *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_YUV_REALTIME;
            break;
        case MI_SCL_DEV_RDMA1:
            if (pstModRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7)
            {
                *pu32SrcSelectMask = (1 << E_MI_SCL_SRC_FROM_RDMA1) | (1 << E_MI_SCL_SRC_FROM_RDMA_ROT) | (1 << E_MI_SCL_SRC_FROM_RDMA_MAP);
            }
            else
            {
                DBG_ERR(753, "Dev %d,CurrChipIdx %d not support \n", devId, pstModRes->eCurrChipIdx);
                s32Ret = MI_ERR_SCL_INVALID_DEVID;
            }
            break;
        case MI_SCL_DEV_ISP_REALTIME1:
            *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_ISP_REALTIME1;
            break;
        case MI_SCL_DEV_DIPR0:
            *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_RDMA2;
            break;
        case MI_SCL_DEV_VIF_REALTIME1:
            *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_YUV_REALTIME1;
            break;
        default:
            DBG_ERR(767, "Dev %d err, max %d not support \n", devId, MI_SCL_DEV_MAX_NUM);
            s32Ret = MI_ERR_SCL_INVALID_DEVID;
            break;
    }

    return s32Ret;
}

inline MI_U32 MI_SCL_PLATFORM_CalcSubDevSclHw(MI_U32 u32SubDevIndex, MI_SCL_DevAttr_t *pstOrgSclDevAttr, MI_SCL_DevAttr_t *pstSubDevSclDevAttr)
{
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;
    MI_U32 u32Ret = MI_SUCCESS;

    if (u32SubDevIndex == 0)
    {
        pstSubDevSclDevAttr->u32NeedUseHWOutPortMask = pstOrgSclDevAttr->u32NeedUseHWOutPortMask;
        return u32Ret;
    }

    switch (pstModeRes->eCurrChipIdx)
    {
        case E_MI_SYS_CHIP_IDX_I7:
            pstSubDevSclDevAttr->u32NeedUseHWOutPortMask =
                ((pstOrgSclDevAttr->u32NeedUseHWOutPortMask & 0xf) << 4) | ((pstOrgSclDevAttr->u32NeedUseHWOutPortMask & 0xf0) >> 4);
        /* fall through */
        default:
            DBG_ERR(791, "chip %d,not support subdev %d\n", pstModeRes->eCurrChipIdx, u32SubDevIndex);
            u32Ret = MI_ERR_SCL_INVALID_DEVID;
            break;
    }

    return u32Ret;
}

inline MI_BOOL MI_SCL_PLATFORM_MultiDevIdSupport(MI_SCL_DEV MultiDevId)
{
    MI_BOOL bSupport = TRUE;
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;

    if (MultiDevId & MI_SCL_MULTI_DEV_MASK)
    {
        bSupport = FALSE;
        if (pstModeRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 && MultiDevId == MI_SCL_CREATE_MULTI_DEV(MI_SCL_DEV_RDMA0))
        {
            bSupport = TRUE;
        }
    }

    return bSupport;
}

inline MI_S32 MI_SCL_PLATFORM_GetInputMaxWidth(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U16 *pu16InputMaxWidth)
{
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;

    switch (eSrcSelect)
    {
        case E_MI_SCL_SRC_FROM_ISP_REALTIME:
        case E_MI_SCL_SRC_FROM_ISP_REALTIME1:
        case E_MI_SCL_SRC_FROM_YUV_REALTIME:
        case E_MI_SCL_SRC_FROM_YUV_REALTIME1:
            break;
        case E_MI_SCL_SRC_FROM_RDMA0:
        case E_MI_SCL_SRC_FROM_RDMA1:
        case E_MI_SCL_SRC_FROM_RDMA_ROT:
        case E_MI_SCL_SRC_FROM_RDMA_MAP:
            switch (pstModeRes->eCurrChipIdx)
            {
                case E_MI_SYS_CHIP_IDX_I7:
                    *pu16InputMaxWidth = 7680;
                    break;
                case E_MI_SYS_CHIP_IDX_M6P:
                    *pu16InputMaxWidth = 4096;
                    break;
                case E_MI_SYS_CHIP_IDX_I6C:
                    *pu16InputMaxWidth = 3840;
                    break;
                default:
                    *pu16InputMaxWidth = 0;
                    DBG_ERR(851, "Chip %d not support \n", pstModeRes->eCurrChipIdx);
                    break;
            }
            break;
        case E_MI_SCL_SRC_FROM_RDMA2:
            *pu16InputMaxWidth = 8192;
            break;
        default:
            *pu16InputMaxWidth = 0;
            DBG_ERR(862, "Src %d not support \n", eSrcSelect);
            break;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PLATFORM_GetOutputMaxWidth(MI_SCL_HWSclId_e eHWSclId, MI_U16 *pu16OutputMaxWidth)
{
    MI_SCL_IMPL_ModuleRes_t *pstModeRes = &g_stSclModRes;

    switch (pstModeRes->eCurrChipIdx)
    {
        case E_MI_SYS_CHIP_IDX_I7:
            switch (eHWSclId)
            {
                case E_MI_SCL_HWSCL0:
                case E_MI_SCL_HWSCL1:
                case E_MI_SCL_HWSCL4:
                case E_MI_SCL_HWSCL5:
                    *pu16OutputMaxWidth = 7680;
                    break;
                case E_MI_SCL_HWSCL2:
                case E_MI_SCL_HWSCL6:
                    *pu16OutputMaxWidth = 3840;
                    break;
                case E_MI_SCL_HWSCL3:
                case E_MI_SCL_HWSCL7:
                    *pu16OutputMaxWidth = 1920;
                    break;
                case E_MI_SCL_HWSCL8:
                    *pu16OutputMaxWidth = 8192;
                    break;
                default:
                    *pu16OutputMaxWidth = 0;
                    DBG_ERR(903, "Chip %d HWscl %d,not support \n", pstModeRes->eCurrChipIdx, eHWSclId);
                    break;
            }
            break;
        case E_MI_SYS_CHIP_IDX_M6P:
            switch (eHWSclId)
            {
                case E_MI_SCL_HWSCL0:
                case E_MI_SCL_HWSCL1:
                case E_MI_SCL_HWSCL6:
                    *pu16OutputMaxWidth = 4096;
                    break;
                case E_MI_SCL_HWSCL2:
                    *pu16OutputMaxWidth = 3840;
                    break;
                case E_MI_SCL_HWSCL3:
                    *pu16OutputMaxWidth = 1920;
                    break;
                case E_MI_SCL_HWSCL4:
                case E_MI_SCL_HWSCL5:
                    *pu16OutputMaxWidth = 1280;
                    break;
                default:
                    *pu16OutputMaxWidth = 0;
                    DBG_ERR(935, "Chip %d HWscl %d,not support \n", pstModeRes->eCurrChipIdx, eHWSclId);
                    break;
            }
            break;
        case E_MI_SYS_CHIP_IDX_I6C:
            switch (eHWSclId)
            {
                case E_MI_SCL_HWSCL0:
                case E_MI_SCL_HWSCL1:
                    *pu16OutputMaxWidth = 3840;
                    break;
                case E_MI_SCL_HWSCL2:
                case E_MI_SCL_HWSCL3:
                    *pu16OutputMaxWidth = 1920;
                    break;
                default:
                    *pu16OutputMaxWidth = 0;
                    DBG_ERR(956, "Chip %d HWscl %d,not support \n", pstModeRes->eCurrChipIdx, eHWSclId);
                    break;
            }
            break;
        default:
            *pu16OutputMaxWidth = 0;
            DBG_ERR(962, "Chip %d not support \n", pstModeRes->eCurrChipIdx);
            break;
    }

    return MI_SUCCESS;
}

#endif
