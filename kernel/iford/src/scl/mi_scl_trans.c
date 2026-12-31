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

MI_S32 MI_SCL_TRANS_PixelStorage(MI_SYS_PixelFormat_e ePixelFormat, MI_SCL_IMPL_PixelStorageType_e *pePixelStorageType)
{
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_YUV_PACKED;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_YUV_PLANAR;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
             || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
    {
        *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_YUV_SEMIPLANAR;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888
             || ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_ARGB_8888;
    }
    else
    {
        *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_INVALID;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_ByteWritePixelOffsetByte(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *pPixelOffsetByte)
{
    MI_SCL_IMPL_PixelStorageType_e ePixelStorageType = E_MI_SCL_PIXEL_STORAGE_INVALID;

    MI_SCL_TRANS_PixelStorage(ePixelFormat, &ePixelStorageType);
    switch (ePixelStorageType)
    {
        case E_MI_SCL_PIXEL_STORAGE_YUV_PACKED:
            *pPixelOffsetByte = 2;
            break;
        case E_MI_SCL_PIXEL_STORAGE_YUV_SEMIPLANAR:
        case E_MI_SCL_PIXEL_STORAGE_YUV_PLANAR:
            *pPixelOffsetByte = 1;
            break;
        case E_MI_SCL_PIXEL_STORAGE_ARGB_8888:
            *pPixelOffsetByte = 4;
            break;
        default:
            *pPixelOffsetByte = 1;
            DBG_ERR(143, "pixel %d storage type %d,no support\n", ePixelFormat, ePixelStorageType);
            break;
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
        case E_MI_SYS_PIXEL_FRAME_RGB565:
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            *pu32Bit = u32Width * 16;
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            *pu32Bit = u32Width * 2;
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            *pu32Bit = u32Width * 4;
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            *pu32Bit = u32Width * 8;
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

MI_S32 MI_SCL_TRANS_MIPixelToMHal(MI_SCL_IMPL_OutputRes_t *pstOutputPortRes, MI_SYS_PixelFormat_e ePixel, MHalPixelFormat_e *peMhalPixel)
{
    MHalPixelFormat_e MVar1;

    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            *peMhalPixel = ePixel;
            break;
        default:
            DBG_ERR(253, " pixel %d,not support\n", ePixel);
            *peMhalPixel = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
            return MI_ERR_SCL_ILLEGAL_PARAM;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            if (pstOutputPortRes->bEnableTileMode == 1)
            {
                MVar1 = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE;
            }
            else
                MVar1 = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420;
            *peMhalPixel = MVar1;
    }
    return 0;
}

MI_S32 MI_SCL_TRANS_StrideToWidth(MI_U32 u32Stride, MI_SYS_PixelFormat_e ePixel, MI_U32 *pu32Width)
{
    u32 uVar2;

    if ((ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (ePixel - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3))
    {
        uVar2 = 2;
    }
    else if (((ePixel - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 < 3) || (ePixel - E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR < 3)) || (ePixel == E_MI_SYS_PIXEL_FRAME_GRAY8))
    {
        uVar2 = 1;
    }
    else
    {
        if (2 < ePixel - E_MI_SYS_PIXEL_FRAME_ARGB8888)
        {
            DBG_ERR(285, "pixel %d no support \n", ePixel);
            return -0x5fdddffd;
        }
        uVar2 = 4;
    }
    uVar2 = ((u32)(u32Stride) / (u32)(uVar2));
    *pu32Width = uVar2;
    return 0;
}

MI_S32 MI_SCL_TRANS_MISclIdToMhalDmaPort(MI_SCL_HWSclId_e eMISclId, MHalVpeDmaPort_e *peMhalDmaPort)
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
            DBG_ERR(326, "MI HW SclId %d invalid, find wdma id fail \n", eMISclId);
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
            DBG_ERR(0x172, "mhal wdma id  %d invalid\n", eDmaPort);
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
            DBG_ERR(0x1f1, "sys pixel %d,rgn not support\n", eSysPixel);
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
            DBG_ERR(0x211, "ePhylayoutType %d, err \n", ePhylayoutType);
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
            DBG_ERR(605, "bindmode %d, err \n", u32BindMode);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    if (u32LowLatenyParam)
    {
        if (u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            DBG_ERR(613, "Err setting !! low latency mode only support normal frame mode.force Low latency mode. Match line %d,bindType is %d\n",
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
                DBG_ERR(0x28c, "MI_VENC dev%d no support use default 0\n", u8DevId);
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
                DBG_ERR(0x2a4, "MI_VENC dev%d no support use default 0\n", u8DevId);
                break;
        }
    }

    return eEncNum;
}

MI_S32 MI_SCL_TRANS_GetInputBufferValidStride(const MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo, MI_U32 *pu32Stride)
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

static MI_S32 _MI_SCL_TRANS_GetInputBufferValidWin(const MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo, MI_SYS_WindowRect_t *const pstInputBuffWin, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_S32 s32Ret        = MI_SUCCESS;
    MI_U32 u32VaildWidth = 0;
    MI_U16 u16WidthAlign  = pstInputBuffInfo->stPixelWHAlign.u16Width;
    MI_U16 u16HeightAlign = pstInputBuffInfo->stPixelWHAlign.u16Height;

    if (u16WidthAlign == 0 || u16HeightAlign == 0 || pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0] == 0)
    {
        DBG_ERR(0x2c8, "invalid parameter,stride %d, alignmentWH(%d,%d)\n", pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0], u16WidthAlign,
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
            DBG_ERR(0x2d8, "Input compress %d, pixel %d, stride %d transWidth err\n", pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat,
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

MI_S32 MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    u16 uVar5;
    u16 uVar6;
    u16 uVar7;
    u16 uVar8;
    MI_U16 MVar9;
    MI_S32 MVar11;
    MI_U32 v8;
    MI_SYS_RAM_e v6;
    MI_SYS_CompressMode_e v7;
    MI_SYS_PixelFormat_e v6_00;
    MI_SYS_BufDataType_e v5;
    int v3;
    MI_SYS_BufInfo_t *pMVar13;
    MI_U32 u16BindMode;

    pMVar13 = pstInputTask->pastInputPortBufInfo[0];
    u16BindMode = 0;
    if (pMVar13->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstInputBuffInfo->eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstInputBuffInfo->ePixelFormat = pMVar13->stFrameData.ePixelFormat;
        pstInputBuffInfo->eCompressMode = pMVar13->stFrameData.eCompressMode;
        pstInputBuffInfo->ePhylayoutType = pMVar13->stFrameData.ePhylayoutType;
        pstInputBuffInfo->u32BufSize = pMVar13->stFrameData.u32BufSize;
        pstInputBuffInfo->stBufferRect.u16Height = pMVar13->stFrameData.u16Height;
        pstInputBuffInfo->stBufferRect.u16Width = pMVar13->stFrameData.u16Width;
        CamOsMemcpy(&pstInputBuffInfo->stContentCropRect,(void *)((int)&pMVar13->stFrameData + 0x6c),8);
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo,(void *)((int)&pMVar13->stFrameData + 0x38),0x18);
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride, (void *)((int)&pMVar13->stFrameData + 0x50),0xc);
        if (pstInputTask->eRam != E_MI_SYS_NONE)
        {
            MI_SCL_TRANS_GetBuffStartAddr(pstInputBuffInfo->ePixelFormat,pstInputTask->phyRamAddr,pstInputTask->u32RamSize, pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr);
            pstInputBuffInfo->u32BufSize = pstInputTask->u32RamSize;
        }
        if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1f) < 0)
        {
            uVar2 = pstInputBuffInfo->stContentCropRect.u16Height;
            uVar3 = pstInputBuffInfo->stContentCropRect.u16Width;
            uVar4 = pstInputBuffInfo->stContentCropRect.u16Y;
            uVar5 = pstInputBuffInfo->stContentCropRect.u16X;
            uVar6 = pstInputBuffInfo->stBufferRect.u16Height;
            uVar7 = pstInputBuffInfo->stBufferRect.u16Width;
            v7 = pstInputBuffInfo->eCompressMode;
            v6_00 = pstInputBuffInfo->ePixelFormat;
            v5 = pstInputBuffInfo->eBufType;
            uVar8 = pstInputTask->u16ChnId;
            v3 = 0x310;
        LAB_6000b014:
            SCL_DBG_PRINT("[%s]:[%d]chn %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", __FUNCTION__, v3, (u32)uVar8, v5, v6_00, v7, (u32)uVar7, (u32)uVar6, (u32)uVar5, (u32)uVar4, (u32)uVar3, (u32)uVar2);
        }
    LAB_6000b036:
        MI_SCL_TRANS_LayOutToBindMode(pstInputBuffInfo->ePhylayoutType,&u16BindMode);
        MVar11 = HAL_SCL_PLATFORM_GetBufferWinAlign(u16BindMode,pstInputBuffInfo->ePixelFormat,pstInputBuffInfo->eCompressMode, &pstInputBuffInfo->stBufferHValign);
        if (MVar11 == 0)
        {
            MVar11 = HAL_SCL_PLATFORM_GetInputWHAlign(u16BindMode,pstInputBuffInfo->ePixelFormat,pstInputBuffInfo->eCompressMode ,pstChnRes->eSrcSelect,&pstInputBuffInfo->stPixelWHAlign);
            if (MVar11 == 0)
            {
                if ((pstInputBuffInfo->ePhylayoutType != NORMAL_FRAME_DATA) || (MVar11 = _MI_SCL_TRANS_GetInputBufferValidWin (pstInputBuffInfo,&pstInputBuffInfo->stBufferRect, pstChnRes->eSrcSelect), MVar11 == 0))
                {
                    uVar2 = pstInputTask->u16TaskFence;
                    pstInputBuffInfo->u16TaskFence = uVar2;
                    v6 = pstInputTask->eRam;
                    pstInputBuffInfo->eRam = v6;
                    pstInputBuffInfo->bCrcCheck = pstInputTask->pastInputPortBufInfo[0]->bCrcCheck;
                    v8 = pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber;
                    pstInputBuffInfo->u32SequenceNumber = v8;
                    MVar11 = 0;
                    if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1f) < 0)
                        SCL_DBG_PRINT("[%s]:[%d]chn %d, fence %d, eRam %d, bCrcCheck %d, u32SequenceNumber %d\n", __FUNCTION__, 0x365, (u32)pstInputTask->u16ChnId, (u32)uVar2, v6, pstInputTask->pastInputPortBufInfo[0]->bCrcCheck, v8);
                    goto LAB_6000b148;
                }
                DBG_ERR(857, "get fail buffer vaild win\n");
            }
            else
                DBG_ERR(844, "SrcPixel %d CompressMode %d, Get the wrong InputWAlign %d\n", pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, (u32)pstInputBuffInfo->stPixelWHAlign.u16Width);
        }
        else
            DBG_ERR(831, "SrcPixel %d CompressMode %d, Get the wrong strideAlign %d,%d\n", pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, (u32)pstInputBuffInfo->stBufferHValign.u16Width, (u32)pstInputBuffInfo->stBufferHValign.u16Height);
    }
    else
    {
        if (pMVar13->eBufType == E_MI_SYS_BUFDATA_FBC)
        {
            pstInputBuffInfo->eBufType = E_MI_SYS_BUFDATA_FBC;
            pstInputBuffInfo->ePixelFormat = pMVar13->stFrameData.ePixelFormat;
            pstInputBuffInfo->eCompressMode = pMVar13->stFrameData.eCompressMode;
            pstInputBuffInfo->ePhylayoutType = pMVar13->stFrameData.eFrameScanMode;
            pstInputBuffInfo->u16RingHeapTotalLines = pMVar13->stFbcData.u16RingHeapTotalLines;
            pstInputBuffInfo->stBufferRect.u16Height = pMVar13->stFbcData.u16Height;
            MVar9 = pMVar13->stFbcData.u16Width;
            pstInputBuffInfo->stContentCropRect.u16X = 0;
            pstInputBuffInfo->stContentCropRect.u16Y = 0;
            pstInputBuffInfo->stBufferRect.u16Width = MVar9;
            pstInputBuffInfo->stContentCropRect.u16Width = pMVar13->stFbcData.u16Width;
            pstInputBuffInfo->stContentCropRect.u16Height = pMVar13->stFbcData.u16Height;
            CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo,(void *)((int)&pMVar13->stFrameData + 0x28),0x10);
            CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride, (void *)((int)&pMVar13->stFrameData + 0x38),8);
            CamOsMemcpy(pstInputBuffInfo->phyFbcTableAddr,(void *)((int)&pMVar13->stFrameData + 0x50),0x10);
            if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1f) < 0)
            {
                uVar2 = pstInputBuffInfo->stContentCropRect.u16Height;
                uVar3 = pstInputBuffInfo->stContentCropRect.u16Width;
                uVar4 = pstInputBuffInfo->stContentCropRect.u16Y;
                uVar5 = pstInputBuffInfo->stContentCropRect.u16X;
                uVar6 = pstInputBuffInfo->stBufferRect.u16Height;
                uVar7 = pstInputBuffInfo->stBufferRect.u16Width;
                v7 = pstInputBuffInfo->eCompressMode;
                v6_00 = pstInputBuffInfo->ePixelFormat;
                v5 = pstInputBuffInfo->eBufType;
                uVar8 = pstInputTask->u16ChnId;
                v3 = 0x32b;
                goto LAB_6000b014;
            }
            goto LAB_6000b036;
        }
        DBG_ERR(820, "buffer type %d no support \n", pstInputTask->pastInputPortBufInfo[0]->eBufType);
    }
    MVar11 = MI_ERR_SCL_NOT_SUPPORT;
LAB_6000b148:
    return MVar11;
}

MI_S32 MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes)
{
    MI_BOOL MVar1;
    u32 v8;
    u32 uVar4;
    u32 uVar6;
    int iVar7;
    MI_SCL_DEV MVar8;
    MI_U32 MVar9;
    MI_SCL_IMPL_PlaneBuffInfo_t *p0;
    MI_SYS_BufInfo_t *pMVar10;
    MI_SYS_RAM_e v5;
    char *v2;
    int iVar11;
    MI_SYS_BufInfo_t **ppMVar12;
    u32 local_48;
    MI_S32 local_3c;
    MI_U32 u32RamSize;
    MI_SYS_WindowSize_t stSCLOutputSize;

    MVar8 = pstChnRes->devId;
    v2 = NULL;
    u32RamSize = 0;
    local_48 = 0;
    p0 = pstOutputPortRes->stOutputBufferInfo.stPlaneBuffInfo;
    local_3c = 0;
    ppMVar12 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        if (*ppMVar12 != NULL)
        {
            *(u8 *)((int)(p0 + -1) + 0x24) = (*ppMVar12)->bCrcCheck;
            pMVar10 = *ppMVar12;
            if (pMVar10->eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                *(u32 *)((int)(p0 + -2) + 0x18) = 1;
                *(MI_SYS_RAM_e *)((int)(p0 + 8) + 0x18) = E_MI_SYS_NONE;
                *(MI_SYS_PixelFormat_e *)((int)(p0 + -2) + 0x1c) = pMVar10->stFrameData.ePixelFormat;
                *(MI_SYS_CompressMode_e *)((int)(p0 + -2) + 0x20) = pMVar10->stFrameData.eCompressMode;
                *(MI_SYS_FrameData_PhySignalType *)((int)(p0 + -1) + 0xc) = pMVar10->stFrameData.ePhylayoutType;
                *(MI_U32 *)((int)(p0 + -1) + 0x10) = pMVar10->stFrameData.u32BufSize;
                *(MI_U16 *)((int)(p0 + -1) + 0x16) = pMVar10->stFrameData.u16RingBufRealTotalHeight;
                *(MI_U16 *)((int)(p0 + -1) + 2) = pMVar10->stFrameData.u16Height;
                *(MI_U16 *)(p0 + -1) = pMVar10->stFrameData.u16Width;
                CamOsMemcpy((void *)((int)(p0 + -1) + 4),(void *)((int)&pMVar10->stFrameData + 0x6c),8);
                CamOsMemcpy(p0,(void *)((int)&pMVar10->stFrameData + 0x38),0x18);
                CamOsMemcpy(p0->u32Stride,(void *)((int)&pMVar10->stFrameData + 0x50),0xc);
                if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1f) < 0)
                {
                    SCL_DBG_PRINT("[%s]:[%d]chn %d, port %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", __FUNCTION__, 0x399, (u32)pstOutputTask->u16ChnId, (int)v2, *(int *)((int)(p0 + -2) + 0x18), *(int *)((int)(p0 + -2) + 0x1c), *(int *)((int)(p0 + -2) + 0x20), (u32)*(u16 *)(p0 + -1), (u32)*(MI_U16 *)((int)(p0 + -1) + 2), (u32)*(u16 *)((int)(p0 + -1) + 4), (u32)*(u16 *)((int)(p0 + -1) + 6), (u32)*(u16 *)((int)(p0 + -1) + 8), (u32)*(u16 *)((int)(p0 + -1) + 10));
                    if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1f) < 0)
                        SCL_DBG_PRINT("[%s]:[%d]port %d, buffer type %d addr %llx, %llx, %llx \n", __FUNCTION__, 0x3a1, (int)v2, (*ppMVar12)->eBufType, pMVar10->stFrameData.phyAddr[0], pMVar10->stFrameData.phyAddr[1], pMVar10->stFrameData.phyAddr[2]);
                }
            }
            else
            {
                if (pMVar10->eBufType != E_MI_SYS_BUFDATA_FBC)
                {
                    DBG_ERR(983, "port %d, buffer type %d no support \n", (int)v2, (*ppMVar12)->eBufType);
                    local_3c = MI_ERR_SCL_NOT_SUPPORT;
                    goto LAB_600080be;
                }
                *(u32 *)((int)(p0 + -2) + 0x18) = 4;
                *(MI_SYS_RAM_e *)((int)(p0 + 8) + 0x18) = E_MI_SYS_NONE;
                *(MI_SYS_PixelFormat_e *)((int)(p0 + -2) + 0x1c) = pMVar10->stFrameData.ePixelFormat;
                *(MI_SYS_CompressMode_e *)((int)(p0 + -2) + 0x20) = pMVar10->stFrameData.eCompressMode;
                *(MI_SYS_FrameScanMode_e *)((int)(p0 + -1) + 0xc) = pMVar10->stFrameData.eFrameScanMode;
                *(u32 *)((int)(p0 + -1) + 0x10) = *(u32 *)pMVar10->stFrameDataMultiPlane.stSubPlanes[0].u16Stride;
                *(MI_U16 *)((int)(p0 + -1) + 0x18) = pMVar10->stFbcData.u16RingHeapTotalLines;
                *(MI_U16 *)((int)(p0 + -1) + 2) = pMVar10->stFbcData.u16Height;
                *(MI_U16 *)(p0 + -1) = pMVar10->stFbcData.u16Width;
                CamOsMemcpy(p0,(void *)((int)&pMVar10->stFrameData + 0x28),0x10);
                CamOsMemcpy(p0->u32Stride,(void *)((int)&pMVar10->stFrameData + 0x38),8);
                *(u32 *)((int)(p0 + -1) + 0x10) = *(u32 *)pMVar10->stFrameDataMultiPlane.stSubPlanes[0].u16Stride;
                CamOsMemcpy(p0 + 8,(void *)((int)&pMVar10->stFrameData + 0x50),0x10);
                CamOsMemcpy((MI_U32 *)((int)(p0 + 8) + 0x10),(void *)((int)&pMVar10->stFrameData + 0x60),8);
                if ((pMVar10->stFrameData.eFrameScanMode == E_MI_SYS_FRAME_SCAN_MODE_INTERLACE) && (pMVar10->stFrameData.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC))
                {
                    if ((g_stSclModRes.stDevRes[MVar8].phyLastRingPoolBaseAddr != 0) && (g_stSclModRes.stDevRes[MVar8].phyLastRingPoolBaseAddr != pMVar10->stFbcData.phyAddr[0]))
                    {
                        DBG_WRN(963, "IFC multi ring lastbase addr %llx, curbaseaddr %llx, different not support \n", g_stSclModRes.stDevRes[MVar8].phyLastRingPoolBaseAddr, pMVar10->stFbcData.phyAddr[0]);
                    }
                }
                MVar9 = pstChnRes->stChnDbgInfo.u32Dbglev;
                g_stSclModRes.stDevRes[MVar8].phyLastRingPoolBaseAddr = pMVar10->stFbcData.phyAddr[0];
                if ((int)(MVar9 << 0x1f) < 0)
                {
                    SCL_DBG_PRINT("[%s]:[%d]chn %d, port %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", __FUNCTION__, 0x3c9, (u32)pstOutputTask->u16ChnId, (int)v2, *(int *)((int)(p0 + -2) + 0x18), *(int *)((int)(p0 + -2) + 0x1c), *(int *)((int)(p0 + -2) + 0x20), (u32)*(u16 *)(p0 + -1), (u32)*(MI_U16 *)((int)(p0 + -1) + 2), (u32)*(u16 *)((int)(p0 + -1) + 4), (u32)*(u16 *)((int)(p0 + -1) + 6), (u32)*(u16 *)((int)(p0 + -1) + 8), (u32)*(u16 *)((int)(p0 + -1) + 10));
                    if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1f) < 0)
                        SCL_DBG_PRINT("[%s]:[%d]port %d, buffer type %d addr %llx, %llx\n", __FUNCTION__, 0x3d1, (int)v2, (*ppMVar12)->eBufType, pMVar10->stFbcData.phyAddr[0], pMVar10->stFbcData.phyAddr[1]);
                }
            }
            if ((pstOutputTask->eRam < E_MI_SYS_NONE) && (MVar1 = MI_SCL_CHECK_IsOutputRealTimeJpeg ((u32)*(u16 *)((int)(p0 + 9) + 0x1e), (mi_sys_BindChnPort_t *)((int)(p0 + 9) + 0xc)), MVar1 != 0))
            {
                v8 = (pstOutputTask->u32RamSize << 1) / 3;
                uVar6 = (u32)pstOutputTask->phyRamAddr;
                uVar4 = uVar6 + local_48;
                iVar7 = *(int *)((int)&pstOutputTask->phyRamAddr + 4) + (u32)((u32)(uVar6) + (u32)(local_48) < (u32)(uVar6));
                iVar11 = iVar7 + (u32)((u32)(uVar4) + (u32)(v8) < (u32)(uVar4));
                *(u32 *)p0->phyAddr = uVar4;
                *(int *)((int)p0->phyAddr + 4) = iVar7;
                *(u32 *)(p0->phyAddr + 1) = uVar4 + v8;
                *(int *)((int)p0->phyAddr + 0xc) = iVar11;
                *(MI_U32 *)((int)(p0 + -1) + 0x10) = pstOutputTask->u32RamSize;
                v5 = pstOutputTask->eRam;
                *(MI_SYS_RAM_e *)((int)(p0 + 8) + 0x18) = v5;
                if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1f) < 0)
                    SCL_DBG_PRINT("[%s]:[%d]port %d, eram %d phyRamAddr %llx, sramsizeoffset %d, addroffset %d addr %llx, %llx \n", __FUNCTION__, 0x3ee, (int)v2, v5, pstOutputTask->phyRamAddr, local_48, v8, (((u64)(u32)(iVar7) << 32) | (u32)(uVar4)), (((u64)(u32)(iVar11) << 32) | (u32)(uVar4 + v8)));
                CamOsMemset(&stSCLOutputSize,0,4);
                stSCLOutputSize.u16Height = *(MI_U16 *)((int)(p0 + -1) + 2);
                stSCLOutputSize.u16Width = 0;
                MI_SCL_TRANS_GetSclRamSize(pstOutputPortRes->u16RingLineCnt,*(MI_SYS_PixelFormat_e *)((int)(p0 + -2) + 0x1c) ,&stSCLOutputSize,p0->u32Stride[0],&pstOutputPortRes->stOutputSizeBufAlign, &u32RamSize);
                local_48 = local_48 + u32RamSize;
            }
        }
    LAB_600080be:
        v2 = v2 + 1;
        p0 = (MI_SCL_IMPL_PlaneBuffInfo_t *)((int)(p0 + 0x14) + 0x10);
        ppMVar12 = ppMVar12 + 1;
        if (v2 == (char *)0x3)
            return local_3c;
    } while ( 1 );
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
            DBG_ERR(0x417, "filter type %d no support \n", eMiFilterType);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_GetPlaneNum(MI_SYS_PixelFormat_e enFmt, MI_SYS_CompressMode_e enComp, MI_U16 *pu16PlaneNum)
{
    MI_U16 MVar1;

    if (enComp == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        MVar1 = 4;
        goto LAB_0001b698;
    }
    if ((enFmt != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) && (2 < enFmt - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY))
    {
        if (enFmt - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 < 3)
        {
            MVar1 = 2;
            goto LAB_0001b698;
        }
        if (enFmt - E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR < 2)
        {
            MVar1 = 3;
            goto LAB_0001b698;
        }
        if (2 < enFmt - E_MI_SYS_PIXEL_FRAME_ARGB8888)
        {
            if (enFmt == E_MI_SYS_PIXEL_FRAME_GRAY8)
            {
                MVar1 = 2;
            }
            else
                MVar1 = 0;
            goto LAB_0001b698;
        }
    }
    MVar1 = 1;
LAB_0001b698:
    *pu16PlaneNum = MVar1;
    return 0;
}

#endif
