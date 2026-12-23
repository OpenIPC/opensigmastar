#ifdef MI_VIF_IMPL_C

extern MI_VIF_IMPL_ModRes_t *g_pstVifModRes;

MI_BOOL MI_VIF_PLATFORM_OutputPortSupport(MI_VIF_PORT PortId)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    switch (PortId)
    {
        case 0:
            bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P
                        || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
            break;
        case 1:
            bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6);
            break;
        default:
            bSupport = FALSE;
            break;
    }

    return bSupport;
}

MI_BOOL MI_VIF_PLATFORM_DevPixelSupport(MI_SYS_PixelFormat_e ePixel)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    if (MI_VIF_CHECK_IsYuv422(ePixel) == TRUE)
    {
        bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P
                    || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
    }
    else if (MI_VIF_CHECK_IsBayer(ePixel) == TRUE)
    {
        bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
    }

    return bSupport;
}

MI_BOOL MI_VIF_PLATFORM_OutputPortPixelSupport(MI_VIF_PORT PortId, MI_SYS_PixelFormat_e ePixel)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;
    MHalPixelFormat_e     eMhalPixFormat  = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
    MHalDataPrecision_e   eMhalDataPrec   = E_MHAL_DATA_PRECISION_MAX;

    switch (PortId)
    {
        case 0:
            if (MI_VIF_CHECK_IsYuv422(ePixel) == TRUE)
            {
                bSupport =
                    (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P
                     || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
            }
            else if (MI_VIF_CHECK_IsBayer(ePixel) == TRUE)
            {
                bSupport =
                    (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
            }
            break;
        case 1:
            if (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6)
            {
                if (MI_VIF_TRANS_PixelFormatToMhal(ePixel, &eMhalPixFormat, &eMhalDataPrec) == MI_SUCCESS)
                {
                    bSupport = (eMhalPixFormat >= E_MHAL_PIXEL_FRAME_RGB_BAYER_RG && eMhalPixFormat <= E_MHAL_PIXEL_FRAME_RGB_BAYER_GB
                                && eMhalDataPrec == E_MHAL_DATA_PRECISION_12BPP);
                }
            }
            break;
        default:
            bSupport = FALSE;
            break;
    }

    return bSupport;
}

MI_BOOL MI_VIF_PLATFORM_SupportCompress(MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            bSupport = TRUE;
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_8BIT:
            bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
        case E_MI_SYS_COMPRESS_MODE_SFBC0:
            bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P);
            break;
        default:
            bSupport = FALSE;
            break;
    }

    if (bSupport == FALSE)
    {
        DBG_ERR(159, "vif chip %d not support compress %d \n", pstVifModuleRes->eCurrChipIdx, eCompressMode);
    }

    return bSupport;
}

inline MI_BOOL MI_VIF_PLATFORM_CompressRelyOnPixel(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e eInputPixel,
                                                   MI_SYS_PixelFormat_e eOutputPixel)
{
    MI_BOOL bSupport = FALSE;

    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT || eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0)
    {
        bSupport = (eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY);
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
    {
        MHalPixelFormat_e   eMhalPixel = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        MHalDataPrecision_e eMhalPre   = E_MHAL_DATA_PRECISION_MAX;

        if (MI_VIF_TRANS_PixelFormatToMhal(eOutputPixel, &eMhalPixel, &eMhalPre) == MI_SUCCESS)
        {
            bSupport = (eMhalPre == E_MHAL_DATA_PRECISION_10BPP || eMhalPre == E_MHAL_DATA_PRECISION_12BPP);
        }
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        bSupport = TRUE;
    }

    return bSupport;
}

inline MI_BOOL MI_VIF_PLATFORM_SupportHdr(MI_VIF_HDRType_e eHdrType)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    switch (eHdrType)
    {
        case E_MI_VIF_HDR_TYPE_OFF:
            bSupport = TRUE;
            break;
        case E_MI_VIF_HDR_TYPE_VC:
        case E_MI_VIF_HDR_TYPE_DOL:
            bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
            break;
        case E_MI_VIF_HDR_TYPE_EMBEDDED:
        case E_MI_VIF_HDR_TYPE_LI:
            bSupport = FALSE;
            break;
        default:
            DBG_ERR(230, "HdrType %d err\n", eHdrType);
            bSupport = FALSE;
            break;
    }

    return bSupport;
}

inline MI_BOOL MI_VIF_PLATFORM_InterfaceSupport(MI_VIF_IntfMode_e eIntfMode)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    switch (eIntfMode)
    {
        case E_MI_VIF_MODE_BT656:
        case E_MI_VIF_MODE_DIGITAL_CAMERA:
        case E_MI_VIF_MODE_MIPI:
            bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P
                        || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
            break;
        case E_MI_VIF_MODE_BT1120_STANDARD:
        case E_MI_VIF_MODE_BT1120_INTERLEAVED:
            bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P);
            break;
        case E_MI_VIF_MODE_LVDS:
            bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7);
            break;
        default:
            DBG_ERR(278, "IntfMode %d err\n", eIntfMode);
            bSupport = FALSE;
            break;
    }

    return bSupport;
}

MI_BOOL MI_VIF_PLATFORM_SupportPipeRealtime(MI_U32 u32PipeId, MI_SYS_PixelFormat_e ePixel)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    switch (u32PipeId)
    {
        case 0:
            if (MI_VIF_CHECK_IsBayer(ePixel) == TRUE)
            {
                bSupport =
                    (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
            }
            else if (MI_VIF_CHECK_IsYuv422(ePixel) == TRUE)
            {
                bSupport =
                    (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P
                     || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
            }
            break;
        case 2:
            if (MI_VIF_CHECK_IsYuv422(ePixel) == TRUE)
            {
                bSupport =
                    (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);
            }
            break;
        case MI_VIF_INVALID_PIPE_ID:
            if (MI_VIF_CHECK_IsBayer(ePixel) == TRUE || MI_VIF_CHECK_IsYuv422(ePixel) == TRUE)
            {
                bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7);
            }
            break;
        default:
            DBG_ERR(342, "Pipeid %d not support realtime bind\n", u32PipeId);
            break;
    }

    return bSupport;
}

MI_BOOL MI_VIF_PLATFORM_SupportGetFreePipeId(MI_VIF_GroupAttr_t *pstGroupAttr)
{
    MI_BOOL               bSupport        = TRUE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    if (pstGroupAttr->eIntfMode == E_MI_VIF_MODE_BT656 || pstGroupAttr->eIntfMode == E_MI_VIF_MODE_BT1120_STANDARD
        || pstGroupAttr->eIntfMode == E_MI_VIF_MODE_BT1120_INTERLEAVED
        || (pstGroupAttr->eIntfMode == E_MI_VIF_MODE_MIPI && pstGroupAttr->eWorkMode == E_MI_VIF_WORK_MODE_2MULTIPLEX))
    {
        if (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P)
        {
            bSupport = FALSE;
        }
    }

    return bSupport;
}

MI_BOOL MI_VIF_PLATFORM_SupportYuv2Bayer(void)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7);

    return bSupport;
}

MI_BOOL MI_VIF_PLATFORM_SupportHdn(void)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7 || pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P);

    return bSupport;
}

inline MI_BOOL MI_VIF_PLATFORM_SupportOutputCrop(MI_VIF_PORT PortId)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    if (PortId == 1)
    {
        bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6);
    }

    return bSupport;
}

inline MI_BOOL MI_VIF_PLATFORM_SupportOutputScaling(MI_VIF_PORT PortId)
{
    MI_BOOL               bSupport        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    if (PortId == 1)
    {
        bSupport = (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6);
    }

    return bSupport;
}

inline MI_U32 MI_VIF_PLATFORM_GetGroupMaxDevNum(MI_VIF_GROUP GroupId)
{
    MI_U32 u32GroupMaxDev = MI_VIF_MAX_DEV_PER_GROUP;

    return u32GroupMaxDev;
}

MI_BOOL MI_VIF_PLATFORM_NeedRegisterWdmaIRQ(MHal_VIF_FrameEventType_e eEventType)
{
    MI_BOOL               bNeed           = TRUE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    if (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6P)
    {
        bNeed = (eEventType != E_VIF_FRAME_EVENT_WDMA_FRAME_START);
    }
    else
    {
        bNeed = (eEventType != E_VIF_FRAME_EVENT_WDMA_LINE_CNT);
    }

    return bNeed;
}

MI_BOOL MI_VIF_PLATFORM_WdmaInactive(MHal_VIF_FrameInfo_t *pstMhalFrameInfo)
{
    MI_BOOL               bInactive       = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    if (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7)
    {
        bInactive = (pstMhalFrameInfo->u8ValidCnt == 0);
    }
    else
    {
        bInactive = (pstMhalFrameInfo->u8WdmaInactive == 1);
    }

    return bInactive;
}

inline MI_BOOL MI_VIF_PLATFORM_WdmaDoneAll(MHal_VIF_FrameInfo_t *pstMhalFrameInfo)
{
    MI_BOOL               bAllDone        = FALSE;
    MI_VIF_IMPL_ModRes_t *pstVifModuleRes = g_pstVifModRes;

    if (pstVifModuleRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I7)
    {
        bAllDone = (pstMhalFrameInfo->u8ValidCnt == 0);
    }
    else
    {
        if (pstMhalFrameInfo->u8ValidCnt == 0 && pstMhalFrameInfo->u8WdmaInactive == 1)
        {
            bAllDone = TRUE;
        }
        else if (pstMhalFrameInfo->u8ValidCnt == 0 && pstMhalFrameInfo->u8WdmaInactive == 0 && pstMhalFrameInfo->u64CurrentWrite == 0)
        {
            bAllDone = TRUE;
        }
    }

    return bAllDone;
}

#endif
