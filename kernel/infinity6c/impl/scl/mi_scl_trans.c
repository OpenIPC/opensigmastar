#ifdef MI_SCL_IMPL_C

inline MI_S32 MI_SCL_TRANS_GetSclSramSize(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 u16Width, MI_U32 u32InputStride, MI_U32 *pu32SramSize)
{
    MI_U8 u8BytePerPixel = 0;
    MI_U32 u32Stride = u32InputStride;

    if (u32Stride == 0)
    {
        if (u16Width == 0)
        {
            DBG_ERR(48, "param error\n");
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
        u32Stride = u16Width * u8BytePerPixel;
    }

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
    {
        *pu32SramSize = u32Stride * 16;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        *pu32SramSize = u32Stride * 16 * 3 / 2;
    }
    else
    {
        DBG_ERR(62, "pixel %d no support\n", ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_PixelStorage(MI_SYS_PixelFormat_e ePixelFormat, MI_SCL_IMPL_PixelStorageType_e *pePixelStorageType)
{
    switch (ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_YUV_PACKED;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_YUV_PLANAR;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_YUV_SEMIPLANAR;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_ARGB_8888;
            break;
        default:
            *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_INVALID;
            break;
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_TRANS_GetBuffStartAddr(MI_SYS_PixelFormat_e ePixelFormat, MI_PHY phyBaseAddr, MI_U32 u32BufferSize, MI_PHY *phyAddr)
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
        phyAddr[1] = phyBaseAddr + u32YBuffSize;
    }
    else
    {
        DBG_ERR(150, "pixel %d no support\n", ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_TRANS_BindTypeToString(MI_SYS_BindType_e eBindType, char *sBindType)
{
    strcpy(sBindType, eBindType == E_MI_SYS_BIND_TYPE_REALTIME      ? "Real"
                      : eBindType == E_MI_SYS_BIND_TYPE_HW_RING     ? "Ring"
                      : eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE  ? "Frame"
                      : eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC ? "HWASYNC"
                                                                    : "ERROR");

    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    strcpy(sPixel, ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV               ? "YUV422YUYV"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY             ? "YUV422UYVY"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU             ? "YUV422YVYU"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY             ? "YUV422VYUY"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_ARGB8888                ? "ARGB8888"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888                ? "ABGR8888"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_BGRA8888                ? "BGRA8888"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_RGB565                  ? "RGB565"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_ARGB1555                ? "ARGB1555"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_ARGB4444                ? "ARGB4444"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_I2                      ? "I2"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_I4                      ? "I4"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_I8                      ? "I8"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422      ? "YUV422SP"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420      ? "YUV420SP"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 ? "NV21"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420            ? "TILE420"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR           ? "YUV422P"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR           ? "YUV420P"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_FBC_420                 ? "FBC420"
                   : ePixel == E_MI_SYS_PIXEL_FRAME_FORMAT_MAX              ? "MAX"
                                                                            : "ERR");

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
            DBG_ERR(237, " pixel %d,not support\n", ePixel);
            *pu32Bit = 0;
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_TRANS_MIPixelToMHal(MI_SCL_IMPL_OutputRes_t *pstOutputPortRes, MI_SYS_PixelFormat_e ePixel, MHalPixelFormat_e *peMhalPixel)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            *peMhalPixel = (MHalPixelFormat_e)ePixel;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            if (pstOutputPortRes->bEnableTileMode == TRUE)
            {
                *peMhalPixel = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE;
            }
            else
            {
                *peMhalPixel = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420;
            }
            break;
        default:
            DBG_ERR(282, " pixel %d,not support\n", ePixel);
            *peMhalPixel = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_TRANS_StrideToWidth(MI_U32 u32Stride, MI_SYS_PixelFormat_e ePixel, MI_U32 *pu32Width)
{
    MI_U8 u8BytePerPixel = 1;
    MI_S32 s32Ret = MI_SUCCESS;

    if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        u8BytePerPixel = 2;
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
             || ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR
             || ePixel == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR || ePixel == E_MI_SYS_PIXEL_FRAME_FBC_420)
    {
        u8BytePerPixel = 1;
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888
             || ePixel == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        u8BytePerPixel = 4;
    }
    else
    {
        DBG_ERR(313, "pixel %d no support \n", ePixel);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    *pu32Width = u32Stride / u8BytePerPixel;

    return s32Ret;
}

inline MI_S32 MI_SCL_TRANS_MISclIdToMhalDmaPort(MI_SCL_HWSclId_e eMISclId, MHalVpeDmaPort_e *peMhalDmaPort)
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
            DBG_ERR(354, "MI HW SclId %d invalid, find wdma id fail \n", eMISclId);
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
            DBG_ERR(398, "mhal wdma id  %d invalid\n", eDmaPort);
            eRgnSclId = E_MI_RGN_SCL_MAX;
            break;
    }
    *ps32RgnSclId = eRgnSclId;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_SysPixelToRgnPixel(MI_SYS_PixelFormat_e eSysPixel, void *ptr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_RGN_PixelFormat_e *peRgnPixel = (MI_RGN_PixelFormat_e *)ptr;

    switch (eSysPixel)
    {
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            *peRgnPixel = E_MI_RGN_PIXEL_FORMAT_ARGB1555;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            *peRgnPixel = E_MI_RGN_PIXEL_FORMAT_ARGB4444;
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            *peRgnPixel = E_MI_RGN_PIXEL_FORMAT_I2;
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            *peRgnPixel = E_MI_RGN_PIXEL_FORMAT_I4;
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            *peRgnPixel = E_MI_RGN_PIXEL_FORMAT_I8;
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            *peRgnPixel = E_MI_RGN_PIXEL_FORMAT_RGB565;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            *peRgnPixel = E_MI_RGN_PIXEL_FORMAT_ARGB8888;
            break;
        default:
            DBG_ERR(457, "sys pixel %d,rgn not support\n", eSysPixel);
            *peRgnPixel = E_MI_RGN_PIXEL_FORMAT_MAX;
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_TRANS_LayOutToBindMode(MI_SYS_FrameData_PhySignalType ePhylayoutType, MI_U32 *pu32BindMode)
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
        default:
            DBG_ERR(486, "ePhylayoutType %d, err \n", ePhylayoutType);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_BindModeToDmaType(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo, MI_SYS_RAM_e eBuffRam, MI_U32 u32LowLatenyParam,
                                      MI_SYS_FrameData_PhySignalType ePhylayoutType, MI_SYS_BufDataType_e eBufType, MHalVpeWDMAType_e *peDmaType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stSclModRes.pstModuleDbgAttr;

    if (u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE && u32BindMode != E_MI_SYS_BIND_TYPE_REALTIME
        && u32BindMode != E_MI_SYS_BIND_TYPE_HW_AUTOSYNC && u32BindMode != E_MI_SYS_BIND_TYPE_HW_RING)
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
            *peDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING;
            break;
        case E_MI_SYS_BIND_TYPE_HW_RING:
            if (pstBindModeInfo->eModId == E_MI_MODULE_ID_VENC)
            {
                if (pstBindModeInfo->u32DevId == MI_SCL_VENC_JPE_DEV_ID)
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
            DBG_ERR(554, "bindmode %d, err \n", u32BindMode);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    if (u32LowLatenyParam)
    {
        if (u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            DBG_ERR(562,
                    "Err setting !! low latency mode only support normal frame mode.force Low latency mode. Match line %d,bindType is %d\n",
                    u32LowLatenyParam, u32BindMode);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        *peDmaType = E_MHAL_VPE_WDMA_TYPE_LOW_LATENCY;
    }

    return s32Ret;
}

inline MHalSclEncDevice_e MI_SCL_TRANS_BindModuleDevidToMhalDevId(MI_U32 u32DevId, MI_ModuleId_e eModId)
{
    MHalSclEncDevice_e eEncNum = E_MHAL_SCL_ENC_DEVICE_0;

    if (eModId == E_MI_MODULE_ID_VENC)
    {
        switch (u32DevId)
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
                DBG_ERR(601, "MI_VENC dev%d no support use default 0\n", u32DevId);
                break;
        }
    }
    else if (eModId == E_MI_MODULE_ID_JPD)
    {
        switch (u32DevId)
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
                DBG_ERR(625, "MI_VENC dev%d no support use default 0\n", u32DevId);
                break;
        }
    }

    return eEncNum;
}

static inline MI_S32 _MI_SCL_TRANS_GetInputBufferValidWin(const MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo,
                                                          MI_SYS_WindowRect_t *const pstInputBuffWin)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32VaildWidth = 0;
    MI_U16 u16WidthAlign = pstInputBuffInfo->stPixelWHAlign.u16Width;
    MI_U16 u16HeightAlign = pstInputBuffInfo->stPixelWHAlign.u16Height;

    if (u16WidthAlign == 0 || u16HeightAlign == 0 || pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0] == 0)
    {
        DBG_ERR(644, "invalid parameter,stride %d, alignmentWH(%d,%d)\n", pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0], u16WidthAlign,
                u16HeightAlign);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        s32Ret = MI_SCL_TRANS_StrideToWidth(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0], pstInputBuffInfo->ePixelFormat, &u32VaildWidth);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(657, "Input compress %d, pixel %d, stride %d transWidth err\n", pstInputBuffInfo->eCompressMode,
                    pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0]);
            return s32Ret;
        }
        pstInputBuffWin->u16Width = MI_SCL_ALIGN_DOWN(u32VaildWidth, u16WidthAlign);
        pstInputBuffWin->u16Height = MI_SCL_ALIGN_DOWN(pstInputBuffWin->u16Height, u16HeightAlign);
    }
    else
    {
        pstInputBuffWin->u16Width = MI_SCL_ALIGN_UP(pstInputBuffWin->u16Width, u16WidthAlign);
        pstInputBuffWin->u16Height = MI_SCL_ALIGN_UP(pstInputBuffWin->u16Height, u16HeightAlign);
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                   MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_WindowRect_t *pstInputBuffRect = &pstInputBuffInfo->stBufferRect;
    MI_SYS_WindowRect_t *pstContentCropRect = &pstInputBuffInfo->stContentCropRect;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_U32 u32BindMode = 0;

    pstInputBuffInfo->eRam = pstInputTask->eRam;
    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstInputTaskFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;

        pstInputBuffInfo->eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstInputBuffInfo->ePixelFormat = pstInputTaskFrameData->ePixelFormat;
        pstInputBuffInfo->eCompressMode = pstInputTaskFrameData->eCompressMode;
        pstInputBuffInfo->ePhylayoutType = pstInputTaskFrameData->ePhylayoutType;
        pstInputBuffInfo->u32BufSize = pstInputTaskFrameData->u32BufSize;
        pstInputBuffRect->u16Height = pstInputTaskFrameData->u16Height;
        pstInputBuffRect->u16Width = pstInputTaskFrameData->u16Width;
        *pstContentCropRect = pstInputTaskFrameData->stContentCropWindow;
        memcpy(pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstInputTaskFrameData->phyAddr, sizeof(pstInputTaskFrameData->phyAddr));
        memcpy(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstInputTaskFrameData->u32Stride, sizeof(pstInputTaskFrameData->u32Stride));
        if (pstInputTask->eRam != E_MI_SYS_NONE)
        {
            MI_SCL_TRANS_GetBuffStartAddr(pstInputBuffInfo->ePixelFormat, pstInputTask->phyRamAddr, pstInputTask->u32RamSize,
                                          pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr);
            pstInputBuffInfo->u32BufSize = pstInputTask->u32RamSize;
        }
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 713,
                   "chn %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", pstInputTask->u32ChnId,
                   pstInputBuffInfo->eBufType, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, pstInputBuffRect->u16Width,
                   pstInputBuffRect->u16Height, pstContentCropRect->u16X, pstContentCropRect->u16Y, pstContentCropRect->u16Width,
                   pstContentCropRect->u16Height);
    }
    else if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        MI_SYS_FbcData_t *pstInputTaskFbcData = &pstInputTask->pastInputPortBufInfo[0]->stFbcData;

        pstInputBuffInfo->eBufType = E_MI_SYS_BUFDATA_FBC;
        pstInputBuffInfo->ePixelFormat = pstInputTaskFbcData->ePixelFormat;
        pstInputBuffInfo->eCompressMode = pstInputTaskFbcData->eCompressMode;
        pstInputBuffInfo->ePhylayoutType = pstInputTaskFbcData->ePhylayoutType;
        pstInputBuffInfo->u16RingBufStartLine = pstInputTaskFbcData->u16RingBufStartLine;
        pstInputBuffInfo->u16RingHeapTotalLines = pstInputTaskFbcData->u16RingHeapTotalLines;
        pstInputBuffRect->u16Height = pstInputTaskFbcData->u16Height;
        pstInputBuffRect->u16Width = pstInputTaskFbcData->u16Width;
        pstContentCropRect->u16X = 0;
        pstContentCropRect->u16Y = 0;
        pstContentCropRect->u16Width = pstInputTaskFbcData->u16Width;
        pstContentCropRect->u16Height = pstInputTaskFbcData->u16Height;
        memcpy(pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstInputTaskFbcData->phyAddr, sizeof(pstInputTaskFbcData->phyAddr));
        memcpy(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstInputTaskFbcData->u32Stride, sizeof(pstInputTaskFbcData->u32Stride));
        memcpy(pstInputBuffInfo->phyFbcTableAddr, pstInputTaskFbcData->phyFbcTableAddr, sizeof(pstInputTaskFbcData->phyFbcTableAddr));
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 741,
                   "chn %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", pstInputTask->u32ChnId,
                   pstInputBuffInfo->eBufType, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, pstInputBuffRect->u16Width,
                   pstInputBuffRect->u16Height, pstContentCropRect->u16X, pstContentCropRect->u16Y, pstContentCropRect->u16Width,
                   pstContentCropRect->u16Height);
    }
    else
    {
        DBG_ERR(750, "buffer type %d no support \n", pstInputTask->pastInputPortBufInfo[0]->eBufType);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    MI_SCL_TRANS_LayOutToBindMode(pstInputBuffInfo->ePhylayoutType, &u32BindMode);
    s32Ret = MI_SCL_PLATFORM_GetBufferWinAlign(u32BindMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode,
                                               &pstInputBuffInfo->stBufferHValign);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(761, "SrcPixel %d CompressMode %d, Get the wrong strideAlign %d,%d\n", pstInputBuffInfo->ePixelFormat,
                pstInputBuffInfo->eCompressMode, pstInputBuffInfo->stBufferHValign.u16Width, pstInputBuffInfo->stBufferHValign.u16Height);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    s32Ret = MI_SCL_PLATFORM_GetInputWHAlign(u32BindMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode,
                                             &pstInputBuffInfo->stPixelWHAlign);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(773, "SrcPixel %d CompressMode %d, Get the wrong InputWAlign %d\n", pstInputBuffInfo->ePixelFormat,
                pstInputBuffInfo->eCompressMode, pstInputBuffInfo->stPixelWHAlign.u16Width);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    if (pstInputBuffInfo->ePhylayoutType == NORMAL_FRAME_DATA)
    {
        s32Ret = _MI_SCL_TRANS_GetInputBufferValidWin(pstInputBuffInfo, pstInputBuffRect);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(785, "get fail buffer vaild win\n");
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    pstInputBuffInfo->bCrcCheck = pstInputTask->pastInputPortBufInfo[0]->bCrcCheck;

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8PortId = 0;
    MI_U32 u32SramSizeOffset = 0;
    MI_U32 u32SramSize = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];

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

            pstOutputBuffInfo->eBufType = E_MI_SYS_BUFDATA_FRAME;
            pstOutputBuffInfo->eRam = E_MI_SYS_NONE;
            pstOutputBuffInfo->ePixelFormat = pstOutputFrameData->ePixelFormat;
            pstOutputBuffInfo->eCompressMode = pstOutputFrameData->eCompressMode;
            pstOutputBuffInfo->ePhylayoutType = pstOutputFrameData->ePhylayoutType;
            pstOutputBuffInfo->u32BufSize = pstOutputFrameData->u32BufSize;
            pstOutputBuffInfo->u16RingBufStartLine = pstOutputFrameData->u16RingBufStartLine;
            pstOutputBuffInfo->u16RingBufRealTotalHeight = pstOutputFrameData->u16RingBufRealTotalHeight;
            pstOutputBuffInfo->stBufferRect.u16Height = pstOutputFrameData->u16Height;
            pstOutputBuffInfo->stBufferRect.u16Width = pstOutputFrameData->u16Width;
            pstOutputBuffInfo->stContentCropRect = pstOutputFrameData->stContentCropWindow;
            memcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstOutputFrameData->phyAddr, sizeof(pstOutputFrameData->phyAddr));
            memcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstOutputFrameData->u32Stride, sizeof(pstOutputFrameData->u32Stride));
            MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 840,
                       "chn %d, port %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n",
                       pstOutputTask->u32ChnId, u8PortId, pstOutputBuffInfo->eBufType, pstOutputBuffInfo->ePixelFormat,
                       pstOutputBuffInfo->eCompressMode, pstOutputBuffInfo->stBufferRect.u16Width, pstOutputBuffInfo->stBufferRect.u16Height,
                       pstOutputBuffInfo->stContentCropRect.u16X, pstOutputBuffInfo->stContentCropRect.u16Y,
                       pstOutputBuffInfo->stContentCropRect.u16Width, pstOutputBuffInfo->stContentCropRect.u16Height);
            MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 848, "port %d, buffer type %d addr %llx, %llx, %llx \n", u8PortId,
                       pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType, pstOutputFrameData->phyAddr[0],
                       pstOutputFrameData->phyAddr[1], pstOutputFrameData->phyAddr[2]);
        }
        else if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_FBC)
        {
            MI_SYS_FbcData_t *pstOutputFbcData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFbcData;

            pstOutputBuffInfo->eBufType = E_MI_SYS_BUFDATA_FBC;
            pstOutputBuffInfo->eRam = E_MI_SYS_NONE;
            pstOutputBuffInfo->ePixelFormat = pstOutputFbcData->ePixelFormat;
            pstOutputBuffInfo->eCompressMode = pstOutputFbcData->eCompressMode;
            pstOutputBuffInfo->ePhylayoutType = pstOutputFbcData->ePhylayoutType;
            pstOutputBuffInfo->u32BufSize = pstOutputFbcData->u32BufSize;
            pstOutputBuffInfo->u16RingBufStartLine = pstOutputFbcData->u16RingBufStartLine;
            pstOutputBuffInfo->u16RingBufEndLine = pstOutputFbcData->u16RingBufEndLine;
            pstOutputBuffInfo->u16RingHeapTotalLines = pstOutputFbcData->u16RingHeapTotalLines;
            pstOutputBuffInfo->stBufferRect.u16Height = pstOutputFbcData->u16Height;
            pstOutputBuffInfo->stBufferRect.u16Width = pstOutputFbcData->u16Width;
            memcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstOutputFbcData->phyAddr, sizeof(pstOutputFbcData->phyAddr));
            memcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstOutputFbcData->u32Stride, sizeof(pstOutputFbcData->u32Stride));
            pstOutputBuffInfo->u32BufSize = pstOutputFbcData->u32BufSize;
            memcpy(pstOutputBuffInfo->phyFbcTableAddr, pstOutputFbcData->phyFbcTableAddr, sizeof(pstOutputFbcData->phyFbcTableAddr));
            memcpy(pstOutputBuffInfo->u32FbcTableSize, pstOutputFbcData->u32FbcTableSize, sizeof(pstOutputFbcData->u32FbcTableSize));
            if (pstOutputFbcData->ePhylayoutType == RINGBUF_FRAME_DATA && pstOutputFbcData->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC
                && pstDevRes->phyLastRingPoolBaseAddr != 0 && pstDevRes->phyLastRingPoolBaseAddr != pstOutputFbcData->phyAddr[0])
            {
                DBG_WRN(883, "IFC multi ring lastbase addr %llx, curbaseaddr %llx, different not support \n",
                        pstDevRes->phyLastRingPoolBaseAddr, pstOutputFbcData->phyAddr[0]);
            }
            pstDevRes->phyLastRingPoolBaseAddr = pstOutputFbcData->phyAddr[0];
            MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 889,
                       "chn %d, port %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n",
                       pstOutputTask->u32ChnId, u8PortId, pstOutputBuffInfo->eBufType, pstOutputBuffInfo->ePixelFormat,
                       pstOutputBuffInfo->eCompressMode, pstOutputBuffInfo->stBufferRect.u16Width, pstOutputBuffInfo->stBufferRect.u16Height,
                       pstOutputBuffInfo->stContentCropRect.u16X, pstOutputBuffInfo->stContentCropRect.u16Y,
                       pstOutputBuffInfo->stContentCropRect.u16Width, pstOutputBuffInfo->stContentCropRect.u16Height);
            MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 897, "port %d, buffer type %d addr %llx, %llx, %llx \n", u8PortId,
                       pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType, pstOutputFbcData->phyAddr[0], pstOutputFbcData->phyAddr[1],
                       *(MI_PHY *)pstOutputFbcData->u32Stride);
        }
        else
        {
            DBG_ERR(903, "port %d, buffer type %d no support \n", u8PortId, pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            continue;
        }

        if ((pstOutputTask->eRam == E_MI_SYS_SRAM || pstOutputTask->eRam == E_MI_SYS_DRAM)
            && pstOutputPortRes[u8PortId].stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME
            && pstOutputPortRes[u8PortId].stBindModeInfo.eModId == E_MI_MODULE_ID_VENC
            && pstOutputPortRes[u8PortId].stBindModeInfo.u32DevId == MI_SCL_VENC_JPE_DEV_ID)
        {
            MI_U32 u32AddrOffset = pstOutputTask->u32RamSize * 2 / 3;

            pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0] = pstOutputTask->phyRamAddr + u32SramSizeOffset;
            pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0] + u32AddrOffset;
            pstOutputBuffInfo->u32BufSize = pstOutputTask->u32RamSize;
            pstOutputBuffInfo->eRam = pstOutputTask->eRam;
            MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 926,
                       "port %d, eram %d phyRamAddr %llx, sramsizeoffset %d, addroffset %d addr %llx, %llx \n", u8PortId, pstOutputTask->eRam,
                       pstOutputTask->phyRamAddr, u32SramSizeOffset, u32AddrOffset, pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0],
                       pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1]);
            MI_SCL_TRANS_GetSclSramSize(pstOutputBuffInfo->ePixelFormat, 0, pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride[0], &u32SramSize);
            u32SramSizeOffset += u32SramSize;
        }
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_TRANS_MIFiltertypeToMhal(MI_SCL_FilterType_e eMiFilterType, MHalVpeSclFilter_e *peMhalFilterType)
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
            DBG_ERR(962, "filter type %d no support \n", eMiFilterType);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

#endif
