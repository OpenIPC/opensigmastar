#ifdef MI_SCL_IMPL_C

MI_S32 MI_SCL_TRANS_GetSclRamSize(MI_U16 u16RingLineCnt, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_WindowSize_t *pstSCLOutputSize, MI_U32 u32InputStride,
                                  MI_SYS_FrameBufExtraConfig_t *pstOutputSizeBufAlign, MI_U32 *pu32RamSize)
{
    MI_U8 u8BytePerPixel = 0;
    MI_U32 u32Stride     = u32InputStride;
    MI_U16 u16LineCnt    = 0;
    MI_SYS_RAM_e eRam    = E_MI_SYS_NONE;

    if (u32Stride == 0)
    {
        if (pstSCLOutputSize->u16Width == 0)
        {
            DBG_ERR(50, "param error\n");
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        {
            u8BytePerPixel = 2;
        }
        else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            u8BytePerPixel = 1;
        }
        u32Stride = pstSCLOutputSize->u16Width * u8BytePerPixel;
    }
    HAL_SCL_PLATFORM_GetOutPutRealTimeRamType(&eRam);
    MI_SCL_DRVCFG_GetRingLineCnt(u16RingLineCnt, eRam, ePixelFormat, pstSCLOutputSize->u16Height, &u16LineCnt);
    if (pstOutputSizeBufAlign->u16BufHAlignment)
    {
        u32Stride = ALIGN_UP_DIV(u32Stride, pstOutputSizeBufAlign->u16BufHAlignment);
    }
    if (pstOutputSizeBufAlign->u16BufVAlignment)
    {
        u16LineCnt = ALIGN_UP_DIV(u16LineCnt, pstOutputSizeBufAlign->u16BufVAlignment);
    }

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
    {
        *pu32RamSize = u32Stride * u16LineCnt;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        *pu32RamSize = u32Stride * u16LineCnt * 3 / 2;
    }
    else
    {
        DBG_ERR(76, "pixel %d no support\n", ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_GetBuffStartAddr(MI_SYS_PixelFormat_e ePixelFormat, MI_PHY phyBaseAddr, MI_U32 u32BufferSize, MI_PHY *phyAddr)
{
    MI_U32 u32YBuffSize = 0;

    phyAddr[0] = phyBaseAddr;
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
    {
        phyAddr[1] = 0;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        u32YBuffSize = u32BufferSize * 2 / 3;
        phyAddr[1]   = phyBaseAddr + u32YBuffSize;
    }
    else
    {
        DBG_ERR(166, "pixel %d no support\n", ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_PixelToBit(MI_SYS_PixelFormat_e ePixel, MI_U32 u32Width, MI_U32 *pu32Bit)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_I2:
            *pu32Bit = u32Width * 2;
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            *pu32Bit = u32Width * 4;
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            *pu32Bit = u32Width * 8;
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            *pu32Bit = u32Width * 16;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            *pu32Bit = u32Width * 32;
            break;
        default:
            DBG_ERR(208, " pixel %d,not support\n", ePixel);
            *pu32Bit = 0;
            s32Ret   = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_StrideToWidth(MI_U32 u32Stride, MI_SYS_PixelFormat_e ePixel, MI_U32 *pu32Width)
{
    MI_U8 u8BytePerPixel = 1;

    if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        u8BytePerPixel = 2;
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
             || ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR
             || ePixel == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR || ePixel == E_MI_SYS_PIXEL_FRAME_FBC_420 || ePixel == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        u8BytePerPixel = 1;
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888 || ePixel == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        u8BytePerPixel = 4;
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_RGB565)
    {
        u8BytePerPixel = 2;
    }
    else
    {
        DBG_ERR(244, "pixel %d no support \n", ePixel);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    *pu32Width = u32Stride / u8BytePerPixel;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_MISclIdToMhalDmaPort(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SCL_HWSclId_e eMISclId, MHalVpeDmaPort_e *peMhalDmaPort)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eMISclId)
    {
        case E_MI_SCL_HWSCL0:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT0;
            break;
        case E_MI_SCL_HWSCL1:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT1;
            break;
        case E_MI_SCL_HWSCL2:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT2;
            break;
        case E_MI_SCL_HWSCL3:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT3;
            break;
        case E_MI_SCL_HWSCL4:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT4;
            break;
        case E_MI_SCL_HWSCL5:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT5;
            break;
        case E_MI_SCL_HWSCL6:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT6;
            break;
        case E_MI_SCL_HWSCL7:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT7;
            break;
        case E_MI_SCL_HWSCL8:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT8;
            break;
        default:
            if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT && (MI_U32)eMISclId == 0xffff)
            {
                *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORTROT;
                break;
            }
            DBG_ERR(286, "MI HW SclId %d invalid, find wdma id fail \n", eMISclId);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_MhalDmaPortToRgnSclId(MHalVpeDmaPort_e eDmaPort, MI_S32 *ps32RgnSclId)
{
    mi_rgn_ProcessSclId_e eRgnSclId = E_MI_RGN_SCL_MAX;

    switch (eDmaPort)
    {
        case E_MHAL_SCL_OUTPUT_PORT0:
            eRgnSclId = E_MI_RGN_SCL0;
            break;
        case E_MHAL_SCL_OUTPUT_PORT1:
            eRgnSclId = E_MI_RGN_SCL1;
            break;
        case E_MHAL_SCL_OUTPUT_PORT2:
            eRgnSclId = E_MI_RGN_SCL2;
            break;
        case E_MHAL_SCL_OUTPUT_PORT3:
            eRgnSclId = E_MI_RGN_SCL3;
            break;
        case E_MHAL_SCL_OUTPUT_PORT4:
            eRgnSclId = E_MI_RGN_SCL4;
            break;
        case E_MHAL_SCL_OUTPUT_PORT5:
            eRgnSclId = E_MI_RGN_SCL5;
            break;
        case E_MHAL_SCL_OUTPUT_PORT6:
            eRgnSclId = E_MI_RGN_SCL6;
            break;
        case E_MHAL_SCL_OUTPUT_PORT7:
            eRgnSclId = E_MI_RGN_SCL7;
            break;
        case E_MHAL_SCL_OUTPUT_PORT8:
            eRgnSclId = E_MI_RGN_SCL8;
            break;
        case E_MHAL_SCL_OUTPUT_PORTROT:
            eRgnSclId = E_MI_RGN_SCL_MAX;
            break;
        default:
            DBG_ERR(334, "mhal wdma id  %d invalid\n", eDmaPort);
            eRgnSclId = E_MI_RGN_SCL_MAX;
            break;
    }
    *ps32RgnSclId = eRgnSclId;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_SclSrcSelectToRgnSrcType(MI_SCL_IMPL_SourceSelect_e eSrcSelect, void *ptr)
{
    mi_rgn_ProcessSourceType_e *peSrcType = ptr;

    switch (eSrcSelect)
    {
        case E_MI_SCL_SRC_FROM_ISP_REALTIME:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_ISP0;
            break;
        case E_MI_SCL_SRC_FROM_ISP_REALTIME1:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_ISP1;
            break;
        case E_MI_SCL_SRC_FROM_RDMA0:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_RDMA0;
            break;
        case E_MI_SCL_SRC_FROM_RDMA1:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_RDMA1;
            break;
        case E_MI_SCL_SRC_FROM_RDMA2:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_RDMA2;
            break;
        case E_MI_SCL_SRC_FROM_RDMA_ROT:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_RDMA_ROT;
            break;
        case E_MI_SCL_SRC_FROM_RDMA_MAP:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_RDMA_MAP;
            break;
        case E_MI_SCL_SRC_FROM_YUV_REALTIME:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_VIF0;
            break;
        case E_MI_SCL_SRC_FROM_YUV_REALTIME1:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_VIF1;
            break;
        case E_MI_SCL_SRC_FROM_HVP_REALTIME0:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_HVP0;
            break;
        default:
            *peSrcType = E_MI_RGN_SRC_TYPE_MAX;
            break;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_SysPixelToRgnPixel(MI_SYS_PixelFormat_e eSysPixel, void *ptr)
{
    MI_S32 s32Ret             = MI_SUCCESS;
    mi_rgn_BufFmt_e *peRgnFmt = (mi_rgn_BufFmt_e *)ptr;

    switch (eSysPixel)
    {
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            *peRgnFmt = E_MI_RGN_BUF_FMT_ARGB1555;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            *peRgnFmt = E_MI_RGN_BUF_FMT_ARGB4444;
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            *peRgnFmt = E_MI_RGN_BUF_FMT_2BPP;
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            *peRgnFmt = E_MI_RGN_BUF_FMT_4BPP;
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            *peRgnFmt = E_MI_RGN_BUF_FMT_8BPP;
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            *peRgnFmt = E_MI_RGN_BUF_FMT_RGB565;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            *peRgnFmt = E_MI_RGN_BUF_FMT_ARGB8888;
            break;
        default:
            DBG_ERR(461, "sys pixel %d,rgn not support\n", eSysPixel);
            *peRgnFmt = E_MI_RGN_BUF_FMT_MAX;
            s32Ret      = MI_ERR_SCL_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_LayOutToBindMode(MI_SYS_FrameData_PhySignalType ePhylayoutType, MI_U32 *pu32BindMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePhylayoutType)
    {
        case REALTIME_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_REALTIME;
            break;
        case RINGBUF_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_HW_RING;
            break;
        case NORMAL_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            break;
        case AUTOSYNC_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
            break;
        default:
            DBG_ERR(493, "ePhylayoutType %d, err \n", ePhylayoutType);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_BindModeToDmaType(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo, MI_SYS_RAM_e eBuffRam, MI_U32 u32LowLatenyParam,
                                      MI_SYS_FrameData_PhySignalType ePhylayoutType, MI_SYS_BufDataType_e eBufType, MHalVpeWDMAType_e *peDmaType)
{
    MI_S32 s32Ret                                  = MI_SUCCESS;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;

    if (u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE && u32BindMode != E_MI_SYS_BIND_TYPE_REALTIME && u32BindMode != E_MI_SYS_BIND_TYPE_HW_AUTOSYNC
        && u32BindMode != E_MI_SYS_BIND_TYPE_HW_RING)
    {
        MI_SCL_TRANS_LayOutToBindMode(ePhylayoutType, &u32BindMode);
    }

    switch (u32BindMode)
    {
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            *peDmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
            break;
        case E_MI_SYS_BIND_TYPE_REALTIME:
            if (eBuffRam == E_MI_SYS_SRAM)
            {
                *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI;
            }
            else if (eBuffRam == E_MI_SYS_DRAM)
            {
                *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI;
            }
            break;
        case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
            if (pstBindModeInfo->eModId == E_MI_MODULE_ID_LDC)
            {
                *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC;
            }
            else
            {
                *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING;
            }
            break;
        case E_MI_SYS_BIND_TYPE_HW_RING:
            if (pstBindModeInfo->eModId == E_MI_MODULE_ID_VENC)
            {
                if (pstBindModeInfo->u8DevId == MI_SCL_VENC_JPE_DEV_ID)
                {
                    *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI;
                }
                else if (pstModuleDbgAttr->bEnableMultiRing == TRUE)
                {
                    *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING;
                }
                else
                {
                    *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING;
                }
            }
            if (eBufType == E_MI_SYS_BUFDATA_FBC)
            {
                *peDmaType = E_MHAL_VPE_WDMA_TYPE_MAP_INPLACE;
            }
            break;
        default:
            DBG_ERR(569, "bindmode %d, err \n", u32BindMode);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    if (u32LowLatenyParam)
    {
        if (u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            DBG_ERR(577, "Err setting !! low latency mode only support normal frame mode.force Low latency mode. Match line %d,bindType is %d\n",
                    u32LowLatenyParam, u32BindMode);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        *peDmaType = E_MHAL_VPE_WDMA_TYPE_LOW_LATENCY;
    }

    return s32Ret;
}

MHalSclEncDevice_e MI_SCL_TRANS_BindModuleDevidToMhalDevId(MI_U32 u8DevId, MI_ModuleId_e eModId)
{
    MHalSclEncDevice_e eEncNum = E_MHAL_SCL_ENC_DEVICE_0;

    if (eModId == E_MI_MODULE_ID_VENC)
    {
        switch (u8DevId)
        {
            case 0:
            case 8:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_0;
                break;
            case 1:
            case 9:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_1;
                break;
            default:
                DBG_ERR(616, "MI_VENC dev%d no support use default 0\n", u8DevId);
                break;
        }
    }
    else if (eModId == E_MI_MODULE_ID_JPD)
    {
        switch (u8DevId)
        {
            case 0:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_0;
                break;
            case 1:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_1;
                break;
            case 2:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_2;
                break;
            case 3:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_3;
                break;
            default:
                DBG_ERR(640, "MI_VENC dev%d no support use default 0\n", u8DevId);
                break;
        }
    }

    return eEncNum;
}

MI_S32 MI_SCL_TRANS_GetInputBufferValidStride(MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo, MI_U32 *pu32Stride)
{
    if (pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
    {
        *pu32Stride = pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0] * 4 / 3;
    }
    else
    {
        *pu32Stride = pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_TRANS_GetInputBufferValidWin(MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo, MI_SYS_WindowRect_t *pstInputBuffWin,
                                                   MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_S32 s32Ret        = MI_SUCCESS;
    MI_U32 u32VaildWidth = 0;
    MI_U16 u16WidthAlign  = pstInputBuffInfo->stPixelWHAlign.u16Width;
    MI_U16 u16HeightAlign = pstInputBuffInfo->stPixelWHAlign.u16Height;

    if (u16WidthAlign == 0 || u16HeightAlign == 0 || pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0] == 0)
    {
        DBG_ERR(676, "invalid parameter,stride %d, alignmentWH(%d,%d)\n", pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0], u16WidthAlign,
                u16HeightAlign);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (pstInputBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        MI_U32 u32Stride = 0;

        MI_SCL_TRANS_GetInputBufferValidStride(pstInputBuffInfo, &u32Stride);
        s32Ret = MI_SCL_TRANS_StrideToWidth(u32Stride, pstInputBuffInfo->ePixelFormat, &u32VaildWidth);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(692, "Input compress %d, pixel %d, stride %d transWidth err\n", pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat,
                    pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0]);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        pstInputBuffWin->u16Width  = ALIGN_DOWN_DIV(u32VaildWidth, u16WidthAlign);
        pstInputBuffWin->u16Height = ALIGN_DOWN_DIV((MI_U32)pstInputBuffWin->u16Height, (MI_U32)u16HeightAlign);
    }
    else
    {
        pstInputBuffWin->u16Width  = ALIGN_UP_DIV((MI_U32)pstInputBuffWin->u16Width, u16WidthAlign);
        pstInputBuffWin->u16Height = ALIGN_UP_DIV(pstInputBuffWin->u16Height, u16HeightAlign);
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                   MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MI_S32 s32Ret                              = MI_SUCCESS;
    MI_SYS_WindowRect_t *pstInputBuffRect      = &pstInputBuffInfo->stBufferRect;
    MI_SYS_WindowRect_t *pstContentCropRect    = &pstInputBuffInfo->stContentCropRect;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo  = &pstChnRes->stChnDbgInfo;
    MI_U32 u32BindMode                         = 0;

    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstInputTaskFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;

        pstInputBuffInfo->eBufType       = E_MI_SYS_BUFDATA_FRAME;
        pstInputBuffInfo->ePixelFormat   = pstInputTaskFrameData->ePixelFormat;
        pstInputBuffInfo->eCompressMode  = pstInputTaskFrameData->eCompressMode;
        pstInputBuffInfo->ePhylayoutType = pstInputTaskFrameData->ePhylayoutType;
        pstInputBuffInfo->u32BufSize     = pstInputTaskFrameData->u32BufSize;
        pstInputBuffRect->u16Height      = pstInputTaskFrameData->u16Height;
        pstInputBuffRect->u16Width       = pstInputTaskFrameData->u16Width;
        CamOsMemcpy(pstContentCropRect, &pstInputTaskFrameData->stContentCropWindow, sizeof(MI_SYS_WindowRect_t));
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstInputTaskFrameData->phyAddr, sizeof(pstInputTaskFrameData->phyAddr));
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstInputTaskFrameData->u32Stride, sizeof(pstInputTaskFrameData->u32Stride));
        if (pstInputTask->eRam != E_MI_SYS_NONE)
        {
            MI_SCL_TRANS_GetBuffStartAddr(pstInputBuffInfo->ePixelFormat, pstInputTask->phyRamAddr, pstInputTask->u32RamSize,
                                          pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr);
            pstInputBuffInfo->u32BufSize = pstInputTask->u32RamSize;
        }
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 747,
                   "chn %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", pstInputTask->u16ChnId,
                   pstInputBuffInfo->eBufType, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, pstInputBuffRect->u16Width,
                   pstInputBuffRect->u16Height, pstContentCropRect->u16X, pstContentCropRect->u16Y, pstContentCropRect->u16Width,
                   pstContentCropRect->u16Height);
    }
    else if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        MI_SYS_FbcData_t *pstInputTaskFbcData = &pstInputTask->pastInputPortBufInfo[0]->stFbcData;

        pstInputBuffInfo->eBufType             = E_MI_SYS_BUFDATA_FBC;
        pstInputBuffInfo->ePixelFormat         = pstInputTaskFbcData->ePixelFormat;
        pstInputBuffInfo->eCompressMode        = pstInputTaskFbcData->eCompressMode;
        pstInputBuffInfo->ePhylayoutType       = pstInputTaskFbcData->ePhylayoutType;
        pstInputBuffInfo->u16RingHeapTotalLines = pstInputTaskFbcData->u16RingHeapTotalLines;
        pstInputBuffRect->u16Height            = pstInputTaskFbcData->u16Height;
        pstInputBuffRect->u16Width             = pstInputTaskFbcData->u16Width;
        pstContentCropRect->u16X               = 0;
        pstContentCropRect->u16Y               = 0;
        pstContentCropRect->u16Width           = pstInputTaskFbcData->u16Width;
        pstContentCropRect->u16Height          = pstInputTaskFbcData->u16Height;
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstInputTaskFbcData->phyAddr, sizeof(pstInputTaskFbcData->phyAddr));
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstInputTaskFbcData->u32Stride, sizeof(pstInputTaskFbcData->u32Stride));
        CamOsMemcpy(pstInputBuffInfo->phyFbcTableAddr, pstInputTaskFbcData->phyFbcTableAddr, sizeof(pstInputTaskFbcData->phyFbcTableAddr));
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 774,
                   "chn %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", pstInputTask->u16ChnId,
                   pstInputBuffInfo->eBufType, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, pstInputBuffRect->u16Width,
                   pstInputBuffRect->u16Height, pstContentCropRect->u16X, pstContentCropRect->u16Y, pstContentCropRect->u16Width,
                   pstContentCropRect->u16Height);
    }
    else
    {
        DBG_ERR(783, "buffer type %d no support \n", pstInputTask->pastInputPortBufInfo[0]->eBufType);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    MI_SCL_TRANS_LayOutToBindMode(pstInputBuffInfo->ePhylayoutType, &u32BindMode);
    s32Ret = HAL_SCL_PLATFORM_GetBufferWinAlign(u32BindMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode,
                                                &pstInputBuffInfo->stBufferHValign);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    s32Ret = HAL_SCL_PLATFORM_GetInWidthPixelAlign(u32BindMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, pstChnRes->eSrcSelect,
                                                   &pstInputBuffInfo->stPixelWHAlign);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstInputBuffInfo->ePhylayoutType == NORMAL_FRAME_DATA)
    {
        s32Ret = _MI_SCL_TRANS_GetInputBufferValidWin(pstInputBuffInfo, pstInputBuffRect, pstChnRes->eSrcSelect);
        if (s32Ret != MI_SUCCESS)
        {
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    pstInputBuffInfo->eRam              = pstInputTask->eRam;
    pstInputBuffInfo->bCrcCheck         = pstInputTask->pastInputPortBufInfo[0]->bCrcCheck;
    pstInputBuffInfo->u32SequenceNumber = pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber;
    MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 822, "chn %d, eRam %d, bCrcCheck %d, u32SequenceNumber %d\n", pstInputTask->u16ChnId,
               pstInputBuffInfo->eRam, pstInputBuffInfo->bCrcCheck, pstInputBuffInfo->u32SequenceNumber);

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes)
{
    MI_S32 s32Ret                             = MI_SUCCESS;
    MI_U8 u8PortId                            = 0;
    MI_U32 u32SramSizeOffset                  = 0;
    MI_U32 u32SramSize                        = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_DEV DevId                          = pstChnRes->devId;

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBuffInfo = &pstOutputPortRes[u8PortId].stOutputBufferInfo;

        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] == NULL)
        {
            continue;
        }

        pstOutputBuffInfo->bCrcCheck = pstOutputTask->pastOutputPortBufInfo[u8PortId]->bCrcCheck;
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            MI_SYS_FrameData_t *pstOutputFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;

            pstOutputBuffInfo->eBufType                 = E_MI_SYS_BUFDATA_FRAME;
            pstOutputBuffInfo->eRam                     = E_MI_SYS_NONE;
            pstOutputBuffInfo->ePixelFormat             = pstOutputFrameData->ePixelFormat;
            pstOutputBuffInfo->eCompressMode            = pstOutputFrameData->eCompressMode;
            pstOutputBuffInfo->ePhylayoutType           = pstOutputFrameData->ePhylayoutType;
            pstOutputBuffInfo->u32BufSize               = pstOutputFrameData->u32BufSize;
            pstOutputBuffInfo->u16RingBufRealTotalHeight = pstOutputFrameData->u16RingBufRealTotalHeight;
            pstOutputBuffInfo->stBufferRect.u16Height   = pstOutputFrameData->u16Height;
            pstOutputBuffInfo->stBufferRect.u16Width    = pstOutputFrameData->u16Width;
            CamOsMemcpy(&pstOutputBuffInfo->stContentCropRect, &pstOutputFrameData->stContentCropWindow, sizeof(MI_SYS_WindowRect_t));
            CamOsMemcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstOutputFrameData->phyAddr, sizeof(pstOutputFrameData->phyAddr));
            CamOsMemcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstOutputFrameData->u32Stride, sizeof(pstOutputFrameData->u32Stride));
            MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 874,
                       "chn %d, port %d, buftype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", pstOutputTask->u16ChnId,
                       u8PortId, pstOutputBuffInfo->eBufType, pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->eCompressMode,
                       pstOutputBuffInfo->stBufferRect.u16Width, pstOutputBuffInfo->stBufferRect.u16Height, pstOutputBuffInfo->stContentCropRect.u16X,
                       pstOutputBuffInfo->stContentCropRect.u16Y, pstOutputBuffInfo->stContentCropRect.u16Width,
                       pstOutputBuffInfo->stContentCropRect.u16Height);
        }
        else if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_FBC)
        {
            MI_SYS_FbcData_t *pstOutputFbcData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFbcData;

            pstOutputBuffInfo->eBufType               = E_MI_SYS_BUFDATA_FBC;
            pstOutputBuffInfo->eRam                   = E_MI_SYS_NONE;
            pstOutputBuffInfo->ePixelFormat           = pstOutputFbcData->ePixelFormat;
            pstOutputBuffInfo->eCompressMode          = pstOutputFbcData->eCompressMode;
            pstOutputBuffInfo->ePhylayoutType         = pstOutputFbcData->ePhylayoutType;
            pstOutputBuffInfo->u32BufSize             = pstOutputFbcData->u32BufSize;
            pstOutputBuffInfo->u16RingHeapTotalLines  = pstOutputFbcData->u16RingHeapTotalLines;
            pstOutputBuffInfo->stBufferRect.u16Height = pstOutputFbcData->u16Height;
            pstOutputBuffInfo->stBufferRect.u16Width  = pstOutputFbcData->u16Width;
            CamOsMemcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstOutputFbcData->phyAddr, sizeof(pstOutputFbcData->phyAddr));
            CamOsMemcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstOutputFbcData->u32Stride, sizeof(pstOutputFbcData->u32Stride));
            CamOsMemcpy(pstOutputBuffInfo->phyFbcTableAddr, pstOutputFbcData->phyFbcTableAddr, sizeof(pstOutputFbcData->phyFbcTableAddr));
            CamOsMemcpy(pstOutputBuffInfo->u32FbcTableSize, pstOutputFbcData->u32FbcTableSize, sizeof(pstOutputFbcData->u32FbcTableSize));
            if (pstOutputFbcData->ePhylayoutType == RINGBUF_FRAME_DATA && pstOutputFbcData->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC
                && g_stSclModRes.stDevRes[DevId].phyLastRingPoolBaseAddr != 0
                && g_stSclModRes.stDevRes[DevId].phyLastRingPoolBaseAddr != pstOutputFbcData->phyAddr[0])
            {
                DBG_WRN(912, "IFC multi ring lastbase addr %llx, curbaseaddr %llx, different not support \n",
                        g_stSclModRes.stDevRes[DevId].phyLastRingPoolBaseAddr, pstOutputFbcData->phyAddr[0]);
            }
            g_stSclModRes.stDevRes[DevId].phyLastRingPoolBaseAddr = pstOutputFbcData->phyAddr[0];
            MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 918,
                       "chn %d, port %d, buffertype %d, pixel %d, compress %d, width %d, height %d \n", pstOutputTask->u16ChnId, u8PortId,
                       pstOutputBuffInfo->eBufType, pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->eCompressMode,
                       pstOutputBuffInfo->stBufferRect.u16Width, pstOutputBuffInfo->stBufferRect.u16Height);
        }
        else
        {
            DBG_ERR(926, "port %d, buftype %d no support \n", u8PortId, pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            continue;
        }

        if ((pstOutputTask->eRam == E_MI_SYS_SRAM || pstOutputTask->eRam == E_MI_SYS_DRAM)
            && MI_SCL_CHECK_IsOutputRealTimeJpeg(pstOutputPortRes[u8PortId].stBindSetting.u16BindMode, &pstOutputPortRes[u8PortId].stBindModeInfo))
        {
            MI_U32 u32AddrOffset = pstOutputTask->u32RamSize * 2 / 3;
            MI_SYS_WindowSize_t stOutputSize;

            pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0] = pstOutputTask->phyRamAddr + u32SramSizeOffset;
            pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0] + u32AddrOffset;
            pstOutputBuffInfo->u32BufSize                    = pstOutputTask->u32RamSize;
            pstOutputBuffInfo->eRam                          = pstOutputTask->eRam;
            MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 949,
                       "port %d, eram %d phyRamAddr %llx, sramsizeoffset %d, addroffset %d addr %llx, %llx, ramsize %d \n", u8PortId,
                       pstOutputBuffInfo->eRam, pstOutputTask->phyRamAddr, u32SramSizeOffset, u32AddrOffset,
                       pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0], pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1],
                       pstOutputBuffInfo->u32BufSize);
            CamOsMemset(&stOutputSize, 0, sizeof(MI_SYS_WindowSize_t));
            stOutputSize.u16Width  = 0;
            stOutputSize.u16Height = pstOutputBuffInfo->stBufferRect.u16Height;
            MI_SCL_TRANS_GetSclRamSize(pstOutputPortRes[u8PortId].u16RingLineCnt, pstOutputBuffInfo->ePixelFormat, &stOutputSize,
                                       pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[0], &pstOutputPortRes[u8PortId].stOutputSizeBufAlign,
                                       &u32SramSize);
            u32SramSizeOffset += u32SramSize;
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_MIFiltertypeToMhal(MI_SCL_FilterType_e eMiFilterType, MHalVpeSclFilter_e *peMhalFilterType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eMiFilterType)
    {
        case E_MI_SCL_FILTER_TYPE_AUTO:
            *peMhalFilterType = E_MHAL_VPE_SCL_FILTER_AUTO;
            break;
        case E_MI_SCL_FILTER_TYPE_BILINEAR:
            *peMhalFilterType = E_MHAL_VPE_SCL_FILTER_BILINEAR;
            break;
        case E_MI_SCL_FILTER_TYPE_BICUBIC:
            *peMhalFilterType = E_MHAL_VPE_SCL_FILTER_BICUBIC;
            break;
        case E_MI_SCL_FILTER_TYPE_SELFDEFINED:
            *peMhalFilterType = E_MHAL_VPE_SCL_FILTER_SELFDEFINED;
            break;
        default:
            DBG_ERR(991, "filter type %d no support \n", eMiFilterType);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_GetPlaneNum(MI_SYS_PixelFormat_e enFmt, MI_SYS_CompressMode_e enComp, MI_U16 *pu16PlaneNum)
{
    if (enComp == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        *pu16PlaneNum = 4;
    }
    else if (enFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || enFmt == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || enFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
             || enFmt == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *pu16PlaneNum = 1;
    }
    else if (enFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || enFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
             || enFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
    {
        *pu16PlaneNum = 2;
    }
    else if (enFmt == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || enFmt == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *pu16PlaneNum = 3;
    }
    else if (enFmt == E_MI_SYS_PIXEL_FRAME_ARGB8888 || enFmt == E_MI_SYS_PIXEL_FRAME_ABGR8888 || enFmt == E_MI_SYS_PIXEL_FRAME_BGRA8888
             || enFmt == E_MI_SYS_PIXEL_FRAME_RGB565)
    {
        *pu16PlaneNum = 1;
    }
    else if (enFmt == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        *pu16PlaneNum = 2;
    }
    else
    {
        *pu16PlaneNum = 0;
    }

    return MI_SUCCESS;
}

#endif
