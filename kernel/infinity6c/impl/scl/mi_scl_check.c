#ifdef MI_SCL_IMPL_C

#define MI_SCL_CHECK_MIN_SIZE         16
#define MI_SCL_CHECK_ADDR_ALIGN       16
#define MI_SCL_CHECK_FAKE_ADDR        0x46414b45ULL
#define MI_SCL_CHECK_SUPPORT_SRC_MASK \
    ((1 << E_MI_SCL_SRC_FROM_ISP_REALTIME) | (1 << E_MI_SCL_SRC_FROM_RDMA0) | (1 << E_MI_SCL_SRC_FROM_YUV_REALTIME))

inline MI_BOOL MI_SCL_CHECK_IsYUV422SampeRate(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bIsYuv422 = FALSE;

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_FBC_420)
    {
        bIsYuv422 = FALSE;
    }
    else
    {
        bIsYuv422 = TRUE;
    }

    return bIsYuv422;
}

MI_BOOL MI_SCL_CHECK_IsExternChn(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_BOOL isExternChn = FALSE;

    if (DevId == MI_SCL_DEV_RDMA0 && (ChnId == MI_SCL_EXTERN_CHN_START || ChnId == MI_SCL_EXTERN_CHN_START + 1))
    {
        isExternChn = TRUE;
    }

    return isExternChn;
}

static inline MI_S32 _MI_SCL_CHECK_GetPixelPlaneNum(MI_SYS_PixelFormat_e ePixelFormat, MI_U8 *pu8PlaneNum)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            *pu8PlaneNum = 1;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
            *pu8PlaneNum = 2;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            *pu8PlaneNum = 3;
            break;
        default:
            DBG_ERR(107, "no support pixel %d \n", ePixelFormat);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_BOOL MI_SCL_CHECK_AddrValid(MI_SYS_PixelFormat_e ePixelFormat, MI_PHY *phyBufferAddr, MI_U8 u8AddrPlaneNum, MI_BOOL bOutputAddr)
{
    MI_BOOL bAddrValid = TRUE;
    MI_U8 u8PixelPlaneNum = 0, i = 0;

    if (_MI_SCL_CHECK_GetPixelPlaneNum(ePixelFormat, &u8PixelPlaneNum) != MI_SUCCESS)
    {
        return bAddrValid;
    }
    if (u8PixelPlaneNum > u8AddrPlaneNum)
    {
        DBG_ERR(122, "%s pixel %d pixel plane %d > addr plane %d \n", bOutputAddr == TRUE ? "output" : "input", ePixelFormat,
                u8PixelPlaneNum, u8AddrPlaneNum);
        return FALSE;
    }

    for (i = 0; i < u8PixelPlaneNum; i++)
    {
        MI_U64 u64AddrSurplus = 0;
        MI_PHY phyAddr = phyBufferAddr[i];

        CamOsMathDivU64(phyAddr, MI_SCL_CHECK_ADDR_ALIGN, &u64AddrSurplus);
        if (phyAddr == 0)
        {
            bAddrValid = FALSE;
            DBG_ERR(136, "%s plane %d input addr 0x%llx,invalid\n", bOutputAddr == TRUE ? "output" : "input", i, phyAddr);
        }
        else if (phyAddr == MI_SCL_CHECK_FAKE_ADDR)
        {
            continue;
        }
        else if (u64AddrSurplus != 0)
        {
            bAddrValid = FALSE;
            if (bOutputAddr == TRUE)
            {
                DBG_ERR(174, "%s plane %d output addr 0x%llx, not align %d\n", "output", i, phyAddr, MI_SCL_CHECK_ADDR_ALIGN);
            }
            else
            {
                DBG_ERR(181, "%s plane %d output addr 0x%llx, not align %d\n", "input", i, phyAddr, MI_SCL_CHECK_ADDR_ALIGN);
            }
        }
    }

    return bAddrValid;
}

inline MI_S32 MI_SCL_CHECK_DevChnCreate(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_SCL_MAIN_DEV_CREATED(DevId) || !MI_SCL_CHN_CREATED(DevId, ChnId))
    {
        DBG_ERR(197, "dev%d chn %d, no create \n", DevId, ChnId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_DevChnCreateOutPortSupport(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_SCL_DEV_CREATED(DevId))
    {
        DBG_ERR(209, "DevId %d, no create \n", DevId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (DevId >= MI_SCL_DEV_MAX_NUM || !MI_SCL_CHN_CREATED(DevId, ChnId))
    {
        DBG_ERR(215, "dev %d chnid %d, no create \n", DevId, ChnId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        DBG_ERR(221, "dev %d chnid %d, port %d no support \n", DevId, ChnId, PortId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_CHECK_InputPhylayoutTypeVaild(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_FrameData_PhySignalType ePhylayoutType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePhylayoutType)
    {
        case NORMAL_FRAME_DATA:
            if (MI_SCL_PLATFORM_SupportInputBufferConfig(eSrcSelect) != TRUE)
            {
                DBG_ERR(242, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            }
            break;
        case RINGBUF_FRAME_DATA:
            if (MI_SCL_PLATFORM_SupportInputRingMode(eSrcSelect) != TRUE)
            {
                DBG_ERR(254, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            }
            break;
        case REALTIME_FRAME_DATA:
            break;
        default:
            DBG_ERR(264, "scl input not support PhylayoutType %d \n", ePhylayoutType);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_CHECK_CropSizeValid(MI_SYS_WindowRect_t *pstCropRect)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstCropRect->u16Width != 0 && pstCropRect->u16Height != 0
        && (pstCropRect->u16Width < MI_SCL_CHECK_MIN_SIZE || pstCropRect->u16Height < MI_SCL_CHECK_MIN_SIZE))
    {
        DBG_WRN(279, "Crop size(%u, %u) larger than min size(%u, %u) \n", pstCropRect->u16Width, pstCropRect->u16Height,
                MI_SCL_CHECK_MIN_SIZE, MI_SCL_CHECK_MIN_SIZE);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_CropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstSrcBuffRect)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstCropRect->u16Width == 0 || pstCropRect->u16Height == 0)
    {
        pstCropRect->u16X = 0;
        pstCropRect->u16Y = 0;
        pstCropRect->u16Width = pstSrcBuffRect->u16Width;
        pstCropRect->u16Height = pstSrcBuffRect->u16Height;
    }

    if (pstCropRect->u16X + pstCropRect->u16Width > pstSrcBuffRect->u16Width)
    {
        DBG_WRN(300, "Crop x %d, width %d > src width %d \n", pstCropRect->u16X, pstCropRect->u16Width, pstSrcBuffRect->u16Width);
        pstCropRect->u16X = 0;
        pstCropRect->u16Width = pstSrcBuffRect->u16Width;
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (pstCropRect->u16Y + pstCropRect->u16Height > pstSrcBuffRect->u16Height)
    {
        DBG_WRN(311, "Crop y %d, height %d > src height %d \n", pstCropRect->u16Y, pstCropRect->u16Height, pstSrcBuffRect->u16Height);
        pstCropRect->u16Y = 0;
        pstCropRect->u16Height = pstSrcBuffRect->u16Height;
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (_MI_SCL_CHECK_CropSizeValid(pstCropRect) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_CHECK_OutputPixelValid(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            switch (ePixelFormat)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                    break;
                default:
                    DBG_ERR(351, "scl output compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                    break;
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
            if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                DBG_ERR(363, "scl output compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_IFC:
            if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                DBG_ERR(375, "scl output compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            }
            break;
        default:
            DBG_ERR(381, "scl output not support compress mode %d\n", eCompressMode);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_InputPixelValid(MI_SYS_Rotate_e eRotate, MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            switch (ePixelFormat)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                    break;
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                    if (eRotate != E_MI_SYS_ROTATE_NONE)
                    {
                        DBG_ERR(420, "scl rotate enable, not support pixelformat %d \n", ePixelFormat);
                        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                    }
                    break;
                default:
                    DBG_ERR(427, "scl input compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                    break;
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
            if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                DBG_ERR(440, "scl input compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            }
            break;
        case E_MI_SYS_COMPRESS_MODE_SFBC2:
            if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                DBG_ERR(452, "scl input compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            }
            break;
        default:
            DBG_ERR(458, "scl input not support compress mode %d \n", eCompressMode);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_MirrorFlipVaild(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstOutPortParam->bMirror > TRUE || pstOutPortParam->bFlip > TRUE)
    {
        DBG_ERR(563, "mirror flip param invaild, mirror %d flip %d \n", pstOutPortParam->bMirror, pstOutPortParam->bFlip);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT && (pstOutPortParam->bMirror == TRUE || pstOutPortParam->bFlip == TRUE))
    {
        DBG_ERR(571, "Src %d,only support rotation,Mirror %d,Flip %d\n", eSrcSelect, pstOutPortParam->bMirror, pstOutPortParam->bFlip);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    if (!MI_SCL_PLATFORM_SupportMirrorPixel(pstOutPortParam->bMirror, pstOutPortParam->ePixelFormat))
    {
        DBG_ERR(578, "pixel %d,not support Mirror enable\n", pstOutPortParam->ePixelFormat);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    if (pstOutPortParam->bMirror == TRUE
        && (pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT || pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC))
    {
        DBG_ERR(586, "Src %d, mirror %d, compress %d not support\n", eSrcSelect, pstOutPortParam->bMirror, pstOutPortParam->eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    if (pstOutPortParam->bFlip == TRUE && pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        DBG_ERR(593, "Src %d, Flip %d, compress %d no support\n", eSrcSelect, pstOutPortParam->bFlip, pstOutPortParam->eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_InputSizeValid(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_WindowRect_t *pstInputRect)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16InputMaxWidth = pstInputRect->u16Width;

    if (pstInputRect->u16Width < MI_SCL_CHECK_MIN_SIZE || pstInputRect->u16Height < MI_SCL_CHECK_MIN_SIZE)
    {
        DBG_ERR(611, "Src %d,pixel %d,input size (%u,%u) must be larger than (%u,%u) \n", eSrcSelect, ePixelFormat, pstInputRect->u16Width,
                pstInputRect->u16Height, MI_SCL_CHECK_MIN_SIZE, MI_SCL_CHECK_MIN_SIZE);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (MI_SCL_CHECK_IsYUV422SampeRate(ePixelFormat) == TRUE)
    {
        return MI_SUCCESS;
    }

    MI_SCL_PLATFORM_GetInputMaxWidth(eSrcSelect, &u16InputMaxWidth);
    if (pstInputRect->u16Width > u16InputMaxWidth)
    {
        DBG_ERR(626, "Src %d,pixel %d,inputwidth %d must be smaller than %d \n", eSrcSelect, ePixelFormat, pstInputRect->u16Width,
                u16InputMaxWidth);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputSizeValid(MI_SCL_HWSclId_e eHWSclId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16OutputMaxWidth = 0;

    if (pstOutPortParam->stSCLOutputSize.u16Width < MI_SCL_CHECK_MIN_SIZE
        || pstOutPortParam->stSCLOutputSize.u16Height < MI_SCL_CHECK_MIN_SIZE)
    {
        DBG_ERR(644, "dest w/h(%d,%d) must larger than (%u,%u)\n", pstOutPortParam->stSCLOutputSize.u16Width,
                pstOutPortParam->stSCLOutputSize.u16Height, MI_SCL_CHECK_MIN_SIZE, MI_SCL_CHECK_MIN_SIZE);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (MI_SCL_CHECK_IsYUV422SampeRate(pstOutPortParam->ePixelFormat) == TRUE)
    {
        return MI_SUCCESS;
    }

    MI_SCL_PLATFORM_GetOutputMaxWidth(eHWSclId, &u16OutputMaxWidth);
    if (pstOutPortParam->stSCLOutputSize.u16Width > u16OutputMaxWidth)
    {
        DBG_ERR(660, "HWscl %d,pixel %d,inputwidth %d must be smaller than %d \n", eHWSclId, pstOutPortParam->ePixelFormat,
                pstOutPortParam->stSCLOutputSize.u16Width, u16OutputMaxWidth);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static inline MI_S32 _MI_SCL_CHECK_DevSourceConfig(MI_SCL_DEV DevId, MI_U32 u32NeedUseHWOutPortMask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32HWSrcMask = 0;
    MI_U32 u32OtherDevUseHWOutPortMask = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;

    u32OtherDevUseHWOutPortMask = pstModRes->u32HaveUsedHWScl ^ pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask;
    MI_SCL_PLATFORM_GetDevSrcSelectMask(DevId, &u32HWSrcMask);
    if ((u32HWSrcMask & MI_SCL_CHECK_SUPPORT_SRC_MASK) == 0)
    {
        DBG_ERR(684, "DevId %d,HWSrc 0x%x err, Support Src 0x%x\n", DevId, u32HWSrcMask, MI_SCL_CHECK_SUPPORT_SRC_MASK);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (u32NeedUseHWOutPortMask == E_MI_SCL_HWSCLID_INVALID || u32NeedUseHWOutPortMask >= E_MI_SCL_HWSCL_MAX)
    {
        DBG_ERR(691, "Dev%d, u32NeedUseHWOutPortMask %d err \n", DevId, u32NeedUseHWOutPortMask);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (u32NeedUseHWOutPortMask & u32OtherDevUseHWOutPortMask)
    {
        DBG_ERR(706,
                "scl module have use sclmask 0x%x, dev%d user set use sclmask 0x%x, scl other src have been used sclmask 0x%x\n",
                pstModRes->u32HaveUsedHWScl, DevId, u32NeedUseHWOutPortMask, u32OtherDevUseHWOutPortMask);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (pstDevRes->bCreate == TRUE)
    {
        if (pstDevRes->mainDevId == DevId)
        {
            CamOsPrintf("MI_SCL Dev%d have Create\n", DevId);
            s32Ret = MI_ERR_SCL_EXIST;
        }
        else
        {
            DBG_ERR(719, "Dev %d, have create use sclmask 0x%x, current cfg 0x%x, is diffrent err. main dev id %u \n", DevId,
                    pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask, u32NeedUseHWOutPortMask, pstDevRes->mainDevId);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_CHECK_DevAttr(MI_SCL_DEV DevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (DevId >= MI_SCL_DEV_MAX_NUM)
    {
        DBG_ERR(747, "DevId %d, no support \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    s32Ret = _MI_SCL_CHECK_DevSourceConfig(DevId, pstSclDevAttr->u32NeedUseHWOutPortMask);
    if (s32Ret != MI_SUCCESS && s32Ret != MI_ERR_SCL_EXIST)
    {
        DBG_ERR(756, "Dev %d, u32NeedUseHWOutPortMask %d, _MI_SCL_IMPL_CheckDevSourceConfig Fail \n", DevId,
                pstSclDevAttr->u32NeedUseHWOutPortMask);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_CHECK_DestroyDev(MI_SCL_DEV DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;

    if (!MI_SCL_MAIN_DEV_CREATED(DevId))
    {
        DBG_ERR(772, "Dev%d, check dev create fail \n", DevId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    pstDevRes = &g_stSclModRes.stDevRes[DevId];
    if (pstDevRes->u32CreateRefCnt == 1 && pstDevRes->u32CreateChnNum != 0)
    {
        DBG_ERR(790, "Dev%d, have channel count %d not destroy, can not destroy dev \n", DevId, pstDevRes->u32CreateChnNum);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    pstDevRes->u32CreateRefCnt--;
    if (pstDevRes->u32CreateRefCnt != 0)
    {
        CamOsPrintf("MI_SCL Dev%d refcnt %d not destroy\n", DevId, pstDevRes->u32CreateRefCnt);
        return MI_ERR_SCL_EXIST;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_ChnAttr(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_SCL_MAIN_DEV_CREATED(DevId))
    {
        DBG_ERR(807, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(814, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (MI_SCL_CHN_CREATED(DevId, ChnId))
    {
        DBG_ERR(821, "dev %d chnid %d, have create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_ChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];

    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        DBG_ERR(838, "DevId %d, Chn %d no support \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    if (pstChnParam->eRot != E_MI_SYS_ROTATE_NONE)
    {
        if (pstChnParam->eRot >= E_MI_SYS_ROTATE_NUM)
        {
            DBG_ERR(847, "%d para too small or big [%d %d]!\n", pstChnParam->eRot, E_MI_SYS_ROTATE_NONE, E_MI_SYS_ROTATE_NUM);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (!MI_SCL_PLATFORM_DevSupportRot(pstDevRes->u32SclSrcMask))
        {
            DBG_ERR(851, "Dev %d, chn%d ,SclSrcMask 0x%x, not support rot \n", DevId, ChnId, pstDevRes->u32SclSrcMask);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputCEValid(MI_SCL_IMPL_OutputRes_t *pstPortRes, MI_SYS_CompressMode_e eCompressMode)
{
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_SCL_PLATFORM_SupportOutputCE(eCompressMode))
    {
        DBG_ERR(870, "port %d no support CompressMode %d\n", pstPortRes->OutputPortId, eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC && pstModRes->u32IFCSclId != MI_SCL_INVALID_SCL_ID
        && pstModRes->u32IFCSclId != pstPortRes->u8SclId)
    {
        DBG_ERR(878, "port %d sclid %d, use IFC, but IFC have used by scl %d, IFC only support one scl\n", pstPortRes->OutputPortId,
                pstPortRes->u8SclId, pstModRes->u32IFCSclId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;

    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, portId) != MI_SUCCESS)
    {
        DBG_ERR(896, "DevId %d, chn %d, port %d no support \n", DevId, ChnId, portId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    pstPortRes = &pstChnRes->stOutputPortRes[portId];
    if (pstPortRes->u8SclId >= MI_SCL_HWSCL_MAX_NUM)
    {
        DBG_ERR(906, "dev %d chnid %d, port %d bind sclid %d max err \n", DevId, ChnId, portId, pstPortRes->u8SclId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (MI_SCL_CHECK_OutputPixelValid(pstOutPortParam->eCompressMode, pstOutPortParam->ePixelFormat) != MI_SUCCESS)
    {
        DBG_ERR(913, "Dev %d, chn %d, port %d, checkoutput pixel err \n", DevId, ChnId, portId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (MI_SCL_CHECK_MirrorFlipVaild(pstChnRes->eSrcSelect, pstOutPortParam) != MI_SUCCESS)
    {
        DBG_ERR(919, "Dev %d, chn %d, port %d, checkoutput mirror/flip err \n", DevId, ChnId, portId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (MI_SCL_CHECK_OutputCEValid(pstPortRes, pstOutPortParam->eCompressMode) != MI_SUCCESS)
    {
        DBG_ERR(925, "dev %d chnid %d, port %d no support CompressMode %d\n", DevId, ChnId, portId, pstOutPortParam->eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (MI_SCL_CHECK_OutputSizeValid(pstPortRes->eHWSclId, pstOutPortParam) != MI_SUCCESS)
    {
        DBG_ERR(932, "Dev %d, chn %d, port %d, checkoutput size err\n", DevId, ChnId, portId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (_MI_SCL_CHECK_CropSizeValid(&pstOutPortParam->stSCLOutCropRect) != MI_SUCCESS)
    {
        DBG_ERR(938, "Dev %d, chn %d, port %d, check crop size err\n", DevId, ChnId, portId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static inline MI_BOOL _MI_SCL_CHECK_AlignValid(MI_U16 u16Param, MI_U16 u16ParamAlign)
{
    MI_BOOL bValid = TRUE;

    if (u16Param == 0 || u16ParamAlign == 0)
    {
        DBG_ERR(952, "invalid parameter, param %d , alignment %d\n", u16Param, u16ParamAlign);
        if (u16ParamAlign == 0)
        {
            return FALSE;
        }
    }

    if (u16Param % u16ParamAlign != 0)
    {
        DBG_WRN(963, " u16Param %d does not satisfy alignment %d\n", u16Param, u16ParamAlign);
        bValid = FALSE;
    }

    return bValid;
}

MI_S32 MI_SCL_CHECK_StretchParam(MI_SCL_DEV DevId, MI_SCL_DirectBuf_t *pstSrcBuf, MI_SCL_DirectBuf_t *pstDstBuf, MI_SYS_WindowRect_t *pstSrcCrop,
                                 MI_SYS_BindType_e eInBindType, MI_SYS_CompressMode_e eInCompreass, MI_SYS_CompressMode_e eOutCompreass)
{
    MI_SYS_WindowSize_t stSrcPixelAlign = {0};
    MI_SYS_WindowSize_t stDstPixelAlign = {0};
    MI_SYS_WindowSize_t stSrcBufferAlign = {0};
    MI_SYS_WindowSize_t stDstBufferAlign = {0};
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_WindowRect_t stSrcBufferRect = {0};

    if (!MI_SCL_DEV_CREATED(DevId))
    {
        DBG_ERR(990, "need use Device%d, need first create \n", DevId);
        return MI_ERR_SCL_INVALID_DEVID;
    }

    if (pstSrcBuf->u32BuffSize == 0 || pstDstBuf->u32BuffSize == 0 || pstSrcBuf->u32Stride[0] == 0 || pstDstBuf->u32Stride[0] == 0)
    {
        DBG_ERR(997, "srcBuf addr 0x%llx size %d stride %d, destBuff addr 0x%llx size %d stride %d invalid \n", pstSrcBuf->phyAddr[0],
                pstSrcBuf->u32BuffSize, pstSrcBuf->u32Stride[0], pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0]);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (MI_SCL_CHECK_InputPixelValid(E_MI_SYS_ROTATE_NONE, eInCompreass, pstSrcBuf->ePixelFormat) != MI_SUCCESS)
    {
        DBG_ERR(1005, "rot %d, compress %d,not support pixel format %d\n", E_MI_SYS_ROTATE_NONE, eInCompreass, pstSrcBuf->ePixelFormat);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (MI_SCL_CHECK_OutputPixelValid(eOutCompreass, pstDstBuf->ePixelFormat) != MI_SUCCESS)
    {
        DBG_ERR(1013, "checkoutput pixel err \n");
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrValid(pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr, 2, FALSE))
    {
        DBG_ERR(1019, "srcBuf addr 0x%llx  invalid \n", pstSrcBuf->phyAddr[0]);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrValid(pstDstBuf->ePixelFormat, pstDstBuf->phyAddr, 2, TRUE))
    {
        DBG_ERR(1025, "dstBuf addr 0x%llx  invalid \n", pstDstBuf->phyAddr[0]);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (eInCompreass != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        if (MI_SCL_PLATFORM_GetInputWHAlign(eInBindType, pstSrcBuf->ePixelFormat, eInCompreass, &stSrcPixelAlign) != MI_SUCCESS)
        {
            DBG_ERR(1040, "SrcPixel %d CompressMode %d, Get the wrong InputWHAlign %dx%d \n", pstSrcBuf->ePixelFormat, eInCompreass,
                    stSrcPixelAlign.u16Width, stSrcPixelAlign.u16Height);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        stSrcPixelAlign.u16Width = 2;
        stSrcPixelAlign.u16Height = 2;
    }
    if (MI_SCL_PLATFORM_GetBufferWinAlign(eInBindType, pstSrcBuf->ePixelFormat, eInCompreass, &stSrcBufferAlign) != MI_SUCCESS)
    {
        DBG_ERR(1049, "SrcPixel %d CompressMode %d, Get the wrong strideAlign %d \n", pstDstBuf->ePixelFormat, eOutCompreass,
                stSrcBufferAlign.u16Width);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    stDstPixelAlign.u16Width = 2;
    stDstPixelAlign.u16Height = 2;
    if (MI_SCL_PLATFORM_GetBufferWinAlign(E_MI_SYS_BIND_TYPE_FRAME_BASE, pstDstBuf->ePixelFormat, eOutCompreass, &stDstBufferAlign)
        != MI_SUCCESS)
    {
        DBG_ERR(1060, "Dst Pixel %d CompressMode %d, Get the wrong strideAlign %d \n", pstDstBuf->ePixelFormat, eOutCompreass,
                stDstBufferAlign.u16Width);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    if (!_MI_SCL_CHECK_AlignValid(pstSrcBuf->u32Width, stSrcPixelAlign.u16Width)
        || !_MI_SCL_CHECK_AlignValid(pstSrcBuf->u32Height, stSrcPixelAlign.u16Height)
        || !_MI_SCL_CHECK_AlignValid(pstSrcBuf->u32Stride[0], stSrcBufferAlign.u16Width)
        || !_MI_SCL_CHECK_AlignValid(pstDstBuf->u32Width, stDstPixelAlign.u16Width)
        || !_MI_SCL_CHECK_AlignValid(pstDstBuf->u32Height, stDstPixelAlign.u16Height)
        || !_MI_SCL_CHECK_AlignValid(pstDstBuf->u32Stride[0], stDstBufferAlign.u16Width))
    {
        DBG_ERR(1072,
                "SrcBuf stride %d, DstBuf stride %d, need align %d,%d, src WH %dX%d,need align %d,%d, dest WH %dX%d, need align %d,%d\n",
                pstSrcBuf->u32Stride[0], pstDstBuf->u32Stride[0], stSrcBufferAlign.u16Width, stDstBufferAlign.u16Width, pstSrcBuf->u32Width,
                pstSrcBuf->u32Height, stSrcPixelAlign.u16Width, stSrcPixelAlign.u16Height, pstDstBuf->u32Width, pstDstBuf->u32Height,
                stDstPixelAlign.u16Width, stDstPixelAlign.u16Height);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    stSrcBufferRect.u16Width = pstSrcBuf->u32Width;
    stSrcBufferRect.u16Height = pstSrcBuf->u32Height;
    if (MI_SCL_CHECK_CropValid(pstSrcCrop, &stSrcBufferRect) != MI_SUCCESS)
    {
        DBG_ERR(1087, "crop over range \n");
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    pstDevRes = &g_stSclModRes.stDevRes[DevId];
    if (!MI_SCL_PLATFORM_DevSupportInputCE(pstDevRes->u32SclSrcMask, eInCompreass))
    {
        DBG_ERR(1093, "Check Input Compress %d err \n", eInCompreass);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_PLATFORM_SupportOutputCE(eOutCompreass))
    {
        DBG_ERR(1099, "Check output Compress %d err \n", eOutCompreass);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_InputBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MI_BOOL bValid = TRUE;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];

    if (!MI_SCL_CHECK_AddrValid(pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr, 3, FALSE))
    {
        DBG_ERR(1115, "dev%d, chn %d ,input addr 0x%llx ,invalid\n", pstDevRes->devId, pstChnRes->chnId,
                pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[0]);
        bValid = FALSE;
    }
    if (MI_SCL_CHECK_InputPixelValid(pstChnRes->stSclChnParam.eRot, pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat)
        != MI_SUCCESS)
    {
        DBG_ERR(1125, "dev%d, chn %d ,rot %d compress %d,not support pixel format %d\n", pstDevRes->devId, pstChnRes->chnId,
                pstChnRes->stSclChnParam.eRot, pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat);
        bValid = FALSE;
    }
    if (!MI_SCL_PLATFORM_SupportInputCE(pstChnRes->eSrcSelect, pstInputBuffInfo->eCompressMode))
    {
        DBG_ERR(1133, "dev%d, chn %d ,SclSrc %d, not support Compress %d  \n", pstDevRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect,
                pstInputBuffInfo->eCompressMode);
        bValid = FALSE;
    }
    if (pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE
        && !_MI_SCL_CHECK_AlignValid(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0], pstInputBuffInfo->stBufferHValign.u16Width))
    {
        MI_SYS_FrameBufExtraConfig_t stFrameBufExtConfig;

        memset(&stFrameBufExtConfig, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
        stFrameBufExtConfig.u16BufHAlignment = pstInputBuffInfo->stBufferHValign.u16Width;
        stFrameBufExtConfig.u16BufVAlignment = pstInputBuffInfo->stBufferHValign.u16Height;
        stFrameBufExtConfig.u16BufChromaAlignment = 1;
        mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->chnId, 0, 0, &stFrameBufExtConfig);
        DBG_WRN(1152, "dev%d, chn %d ,compress %d input pixel %d, not align %d, set align \n", pstDevRes->devId, pstChnRes->chnId,
                pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->stBufferHValign.u16Width);
        bValid = FALSE;
    }
    if (!_MI_SCL_CHECK_AlignValid(pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stPixelWHAlign.u16Width)
        || !_MI_SCL_CHECK_AlignValid(pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->stPixelWHAlign.u16Height))
    {
        DBG_ERR(1166, "dev%d, chn %d ,BuffWin %dx%d, not alignment %dx%d\n", pstDevRes->devId, pstChnRes->chnId,
                pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->stPixelWHAlign.u16Width,
                pstInputBuffInfo->stPixelWHAlign.u16Height);
        bValid = FALSE;
    }
    if (MI_SCL_CHECK_InputPhylayoutTypeVaild(pstChnRes->eSrcSelect, pstInputBuffInfo->ePhylayoutType) != MI_SUCCESS)
    {
        DBG_ERR(1175, "dev%d, chn %d ,SclSrc %d, not support PhylayoutType %d  \n", pstDevRes->devId, pstChnRes->chnId,
                pstChnRes->eSrcSelect, pstInputBuffInfo->ePhylayoutType);
        bValid = FALSE;
    }

    return bValid;
}

MI_S32 MI_SCL_CHECK_OutputBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 portId = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstSclOutputPortRes = &pstChnRes->stOutputPortRes[portId];
        MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBuffInfo = &pstSclOutputPortRes->stOutputBufferInfo;

        if (pstOutputTask->pastOutputPortBufInfo[portId] == NULL)
        {
            continue;
        }
        if (!MI_SCL_CHECK_AddrValid(pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr, 3, TRUE))
        {
            DBG_WRN(1201, "dev%d, chn %d ,output addr 0x%llx ,invalid,drop\n", pstDevRes->devId, pstChnRes->chnId,
                    pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0]);
            pstOutputTask->bRewindOutputPortBuf[portId] = TRUE;
        }
        if (pstOutputBuffInfo->stBufferRect.u16Width != pstSclOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width
            || (pstOutputBuffInfo->stBufferRect.u16Height != pstSclOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height
                && pstOutputBuffInfo->u16RingBufRealTotalHeight != pstSclOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height))
        {
            DBG_WRN(1214, "Dev %d, chn %d, port %d, buffersize %dx%d, configsize %dx%d, invalid,drop \n", pstDevRes->devId,
                    pstChnRes->chnId, portId, pstOutputBuffInfo->stBufferRect.u16Width, pstOutputBuffInfo->stBufferRect.u16Height,
                    pstSclOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width, pstSclOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height);
            pstOutputTask->bRewindOutputPortBuf[portId] = TRUE;
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputTaskAllRewind(mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 portId = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32Buffercnt = 0;
    MI_U32 u32RewindBufCnt = 0;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[portId] != NULL)
        {
            u32Buffercnt++;
        }
        if (pstOutputTask->bRewindOutputPortBuf[portId] == TRUE)
        {
            u32RewindBufCnt++;
        }
    }
    if (u32Buffercnt != 0 && u32Buffercnt == u32RewindBufCnt)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_CHECK_OutputSizeAlign(MI_SCL_IMPL_OutputRes_t *pstSclPortRes, MI_U16 u16WidthAlign, MI_U16 u16HeightAlign)
{
    MI_U16 u16WidthAlignLcm = 0;
    MI_U16 u16HeightAlignLcm = 0;

    if (pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width % u16WidthAlign != 0)
    {
        u16WidthAlignLcm = MI_SCL_DRVCFG_CalcLcm(pstSclPortRes->stOutputSizeAlign.u16Width, u16WidthAlign);
        pstSclPortRes->stOutputSizeAlign.u16Width = u16WidthAlignLcm;
        pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width =
            (pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width - 1 + u16WidthAlignLcm) / u16WidthAlignLcm * u16WidthAlignLcm;
    }
    if (pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height % u16HeightAlign != 0)
    {
        u16HeightAlignLcm = MI_SCL_DRVCFG_CalcLcm(pstSclPortRes->stOutputSizeAlign.u16Height, u16HeightAlign);
        pstSclPortRes->stOutputSizeAlign.u16Height = u16HeightAlignLcm;
        pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height =
            (pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height - 1 + u16HeightAlignLcm) / u16HeightAlignLcm * u16HeightAlignLcm;
    }

    return MI_SUCCESS;
}

#endif
