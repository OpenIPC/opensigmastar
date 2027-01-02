#ifdef MI_SCL_IMPL_C

#define MI_SCL_CROP_MIN_WIDTH  16
#define MI_SCL_CROP_MIN_HEIGHT 16

MI_BOOL MI_SCL_CHECK_IsOutputRealTimeJpeg(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo)
{
    return (u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstBindModeInfo->eModId == E_MI_MODULE_ID_VENC
            && pstBindModeInfo->u8DevId == MI_SCL_VENC_JPE_DEV_ID);
}

MI_BOOL MI_SCL_CHECK_IsOutputHWRingH26x(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo)
{
    return (u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING && pstBindModeInfo->u8DevId == 0);
}

MI_BOOL MI_SCL_CHECK_IsYUV422SampeRate(MI_SYS_PixelFormat_e ePixelFormat)
{
    return !(ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
             || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR
             || ePixelFormat == E_MI_SYS_PIXEL_FRAME_FBC_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8);
}

MI_BOOL MI_SCL_CHECK_IsExternChn(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    return (DevId == MI_SCL_EXTERN_CHN_DEV_ID && (ChnId == MI_SCL_USER_CHN_NUM || ChnId == MI_SCL_USER_CHN_NUM + 1));
}

MI_BOOL MI_SCL_CHECK_DoOsdStridePatch(MI_SCL_DirectOsdBuf_t *pstSrcOsdBuf)
{
    MI_U32 u32OsdHwLimitStride = 0;
    MI_U8 i;

    HAL_SCL_PLATFORM_GetOsdHwLimitStride(&u32OsdHwLimitStride);
    for (i = 0; i < pstSrcOsdBuf->u8OsdBufCnt; i++)
    {
        if (pstSrcOsdBuf->astOsdBuf[i].u32Stride > u32OsdHwLimitStride)
        {
            return TRUE;
        }
    }

    return FALSE;
}

MI_BOOL MI_SCL_CHECK_InputAddrValid(MI_PHY phyAddr)
{
    MI_BOOL MVar1;
    MI_U64 u64AddrSurplus;

    u64AddrSurplus = 0;
    CamOsMathDivU64(phyAddr,0x10,&u64AddrSurplus);
    if (phyAddr == 0)
    {
        DBG_ERR(116, "input addr 0x%llx,invalid\n", phyAddr);
    }
    else
    {
        if ((phyAddr == 0x46414b45) || (u64AddrSurplus == 0))
        {
            MVar1 = 1;
            goto LAB_60005774;
        }
        DBG_INFO(126, "input addr 0x%llx,not align %d\n", phyAddr, 0x10);
    }
    MVar1 = 0;
LAB_60005774:
    return MVar1;
}

MI_BOOL MI_SCL_CHECK_OutputAddrValid(MI_SYS_PixelFormat_e ePixelFormat, MI_PHY phyAddr)
{
    MI_BOOL MVar1;
    MI_U32 u32HwLimitByteAlign;
    MI_U64 u64AddrSurplus;
    MI_U64 u64ByteWriteSurplus;

    u64AddrSurplus = 0;
    CamOsMathDivU64(phyAddr,0x10,&u64AddrSurplus);
    if (phyAddr == 0)
    {
        DBG_ERR(141, "output addr 0x%llx,invalid\n", phyAddr);
    }
    else
    {
        MVar1 = 1;
        if (u64AddrSurplus == 0)
            goto LAB_60005852;
        u32HwLimitByteAlign = 1;
        *(u32 *)&u64ByteWriteSurplus = 1;
        *(u32 *)((char *)&u64ByteWriteSurplus + 4) = 0;
        HAL_SCL_PLATFORM_GetOutputByteWriteAlign(ePixelFormat,&u32HwLimitByteAlign);
        CamOsMathDivU64(u64AddrSurplus, (u64)u32HwLimitByteAlign,&u64ByteWriteSurplus);
        if (u64ByteWriteSurplus == 0)
            goto LAB_60005852;
        DBG_INFO(157, "output addr 0x%llx, bytewrite not align %d\n", phyAddr, u32HwLimitByteAlign);
    }
    MVar1 = 0;
LAB_60005852:
    return MVar1;
}

MI_S32 MI_SCL_CHECK_DevChnCreate(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    if (!MI_SCL_MAIN_DEV_CREATED(DevId) || !MI_SCL_CHN_CREATED(DevId, ChnId))
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_DevChnCreateOutPortSupport(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_SCL_DEV_CREATED(DevId))
    {
        DBG_ERR(191, "DevId %d, no create \n", DevId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!(MI_SCL_DEV_CREATED(DevId) && MI_SCL_CHN_CREATED(DevId, ChnId)))
    {
        DBG_ERR(197, "dev %d chnid %d, no create \n", DevId, ChnId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        DBG_ERR(203, "dev %d chnid %d, port %d no support \n", DevId, ChnId, PortId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_InputPhylayoutTypeVaild(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_FrameData_PhySignalType ePhylayoutType)
{
    if (ePhylayoutType == NORMAL_FRAME_DATA)
    {
        if (HAL_SCL_PLATFORM_SupportInputBufferConfig(eSrcSelect) != TRUE)
        {
            DBG_ERR(0xe0, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else if (ePhylayoutType == RINGBUF_FRAME_DATA)
    {
        if (HAL_SCL_PLATFORM_SupportInputRingMode(eSrcSelect) != TRUE)
        {
            DBG_ERR(0xec, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else if (ePhylayoutType == REALTIME_FRAME_DATA)
    {
        return MI_SUCCESS;
    }
    else if (ePhylayoutType == AUTOSYNC_FRAME_DATA)
    {
        if (HAL_SCL_PLATFORM_SupportInputLowlatency(eSrcSelect) != TRUE)
        {
            DBG_ERR(0xfc, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        DBG_ERR(0x102, "scl input not support PhylayoutType %d \n", ePhylayoutType);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_CHECK_CropSizeValid(MI_SYS_WindowRect_t *pstCropRect)
{
    if (pstCropRect->u16Width && pstCropRect->u16Height)
    {
        if (pstCropRect->u16Width < MI_SCL_CROP_MIN_WIDTH || pstCropRect->u16Height < MI_SCL_CROP_MIN_HEIGHT)
        {
            DBG_WRN(0x111, "Crop size(%u, %u) less than min size(%u, %u) \n", pstCropRect->u16Width, pstCropRect->u16Height, MI_SCL_CROP_MIN_WIDTH,
                    MI_SCL_CROP_MIN_HEIGHT);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_CropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstSrcBuffRect)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstCropRect->u16Width == 0 || pstCropRect->u16Height == 0)
    {
        pstCropRect->u16X      = 0;
        pstCropRect->u16Y      = 0;
        pstCropRect->u16Width  = pstSrcBuffRect->u16Width;
        pstCropRect->u16Height = pstSrcBuffRect->u16Height;
    }
    if (pstCropRect->u16X + pstCropRect->u16Width > pstSrcBuffRect->u16Width)
    {
        DBG_WRN(0x126, "Crop x %d, width %d > src width %d \n", pstCropRect->u16X, pstCropRect->u16Width, pstSrcBuffRect->u16Width);
        pstCropRect->u16X     = 0;
        pstCropRect->u16Width = pstSrcBuffRect->u16Width;
        s32Ret                = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (pstCropRect->u16Y + pstCropRect->u16Height > pstSrcBuffRect->u16Height)
    {
        DBG_WRN(0x131, "Crop y %d, height %d > src height %d \n", pstCropRect->u16Y, pstCropRect->u16Height, pstSrcBuffRect->u16Height);
        pstCropRect->u16Y      = 0;
        pstCropRect->u16Height = pstSrcBuffRect->u16Height;
        s32Ret                 = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (_MI_SCL_CHECK_CropSizeValid(pstCropRect) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputPixelValid(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
{
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        if (ePixelFormat < E_MI_SYS_PIXEL_FRAME_FBC_420)
        {
            if ((1 << (ePixelFormat & 0xff) & 0x7dc0fU) != 0)
                return 0;
        }
        else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
            return 0;
        eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        DBG_ERR(346, "scl output compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
    {
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            return 0;
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            return 0;
        DBG_ERR(359, "scl output compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
    }
    else
    {
        if (eCompressMode != E_MI_SYS_COMPRESS_MODE_IFC)
        {
            DBG_ERR(377, "scl output not support compress mode %d\n", eCompressMode);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            return 0;
        DBG_ERR(371, "scl output compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
    }
    return MI_ERR_SCL_NOT_SUPPORT;
}

MI_S32 MI_SCL_CHECK_InputPixelValid(MI_SYS_Rotate_e eRotate, MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
{
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        if (ePixelFormat < E_MI_SYS_PIXEL_FRAME_FBC_420)
        {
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
                    goto LAB_600063a2;
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                    if (eRotate == E_MI_SYS_ROTATE_NONE)
                        return 0;
                    eCompressMode = ePixelFormat;
                    DBG_ERR(417, "scl rotate enable, not support pixelformat %d \n", eCompressMode);
                    return MI_ERR_SCL_NOT_SUPPORT;
                default:
                    break;
            }
        }
        else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
        {
        LAB_600063a2:
            return 0;
        }
        eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        DBG_ERR(424, "scl input compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
    {
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            return 0;
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            return 0;
        DBG_ERR(437, "scl input compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
    }
    else
    {
        if (eCompressMode != E_MI_SYS_COMPRESS_MODE_SFBC2)
        {
            DBG_ERR(455, "scl input not support compress mode %d \n", eCompressMode);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            return 0;
        DBG_ERR(449, "scl input compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
    }
    return MI_ERR_SCL_NOT_SUPPORT;
}

MI_S32 MI_SCL_CHECK_MirrorFlipVaild(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstOutPortParam->bMirror > TRUE || pstOutPortParam->bFlip > TRUE)
    {
        DBG_ERR(0x230, "mirror flip param invaild, mirror %d flip %d \n", pstOutPortParam->bMirror, pstOutPortParam->bFlip);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT && (pstOutPortParam->bMirror == TRUE || pstOutPortParam->bFlip == TRUE))
    {
        DBG_ERR(0x239, "Src %d,only support rotation,Mirror %d,Flip %d\n", eSrcSelect, pstOutPortParam->bMirror, pstOutPortParam->bFlip);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!HAL_SCL_PLATFORM_SupportMirrorPixel(pstOutPortParam->bMirror, pstOutPortParam->ePixelFormat))
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstOutPortParam->bMirror == TRUE
        && (pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT || pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC))
    {
        DBG_ERR(0x247, "Src %d, mirror %d, compress %d not support\n", eSrcSelect, pstOutPortParam->bMirror, pstOutPortParam->eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstOutPortParam->bFlip == TRUE && pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        DBG_ERR(0x24e, "Src %d, Flip %d, compress %d no support\n", eSrcSelect, pstOutPortParam->bFlip, pstOutPortParam->eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_InputSizeValid(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_WindowRect_t *pstInputRect)
{
    MI_BOOL MVar1;
    MI_S32 MVar3;
    MI_U16 u16InputMaxWidth;

    u16InputMaxWidth = pstInputRect->u16Width;
    if ((u16InputMaxWidth < 0x10) || (pstInputRect->u16Height < 0x10))
    {
        MVar3 = -0x5fdddffd;
        DBG_ERR(608, "Src %d,pixel %d,input size (%u,%u) must be larger than (%u,%u) \n", eSrcSelect, ePixelFormat, (u32)pstInputRect->u16Width, (u32)pstInputRect->u16Height, 0x10, 0x10);
    }
    else
        MVar3 = 0;
    MVar1 = MI_SCL_CHECK_IsYUV422SampeRate(ePixelFormat);
    if (MVar1 == 1)
    {
        MVar3 = 0;
    }
    else
    {
        HAL_SCL_PLATFORM_GetInputMaxWidth(eSrcSelect,&u16InputMaxWidth);
        if (u16InputMaxWidth < pstInputRect->u16Width)
        {
            MVar3 = -0x5fdddffd;
            DBG_ERR(623, "Src %d,pixel %d,inputwidth %d must be smaller than %d \n", eSrcSelect, ePixelFormat, (u32)pstInputRect->u16Width, (u32)u16InputMaxWidth);
        }
    }
    return MVar3;
}

MI_S32 MI_SCL_CHECK_OutputSizeValid(MI_SCL_HWSclId_e eHWSclId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_BOOL MVar1;
    MI_S32 MVar3;
    MI_SYS_PixelFormat_e MVar4;
    MI_U16 u16OutputMaxWidth;

    u16OutputMaxWidth = 0;
    if ((pstOutPortParam->stSCLOutputSize.u16Width < 0x10) || (pstOutPortParam->stSCLOutputSize.u16Height < 0x10))
    {
        MVar4 = (MI_SYS_PixelFormat_e)pstOutPortParam->stSCLOutputSize.u16Height;
        eHWSclId = (MI_SCL_HWSclId_e)pstOutPortParam->stSCLOutputSize.u16Width;
        DBG_ERR(641, "dest w/h(%d,%d) must larger than (%u,%u)\n", eHWSclId, MVar4, 0x10, 0x10);
    }
    else
    {
        MVar1 = MI_SCL_CHECK_IsYUV422SampeRate(pstOutPortParam->ePixelFormat);
        if ((MVar1 == 1) || (HAL_SCL_PLATFORM_GetOutputMaxWidth (eHWSclId,pstOutPortParam->eCompressMode,&u16OutputMaxWidth), pstOutPortParam->stSCLOutputSize.u16Width <= u16OutputMaxWidth))
        {
            MVar3 = 0;
            goto LAB_600066aa;
        }
        MVar4 = pstOutPortParam->ePixelFormat;
        DBG_ERR(657, "HWscl %d,pixel %d,inputwidth %d must be smaller than %d \n", eHWSclId, pstOutPortParam->ePixelFormat, (u32)pstOutPortParam->stSCLOutputSize.u16Width, (u32)u16OutputMaxWidth);
    }
    MVar3 = MI_ERR_SCL_ILLEGAL_PARAM;
LAB_600066aa:
    return MVar3;
}

static MI_S32 _MI_SCL_CHECK_DevSourceConfig(MI_SCL_DEV DevId, MI_U32 u32NeedUseHWOutPortMask)
{
    MI_S32 MVar2;
    char *pcVar3;
    MI_SCL_DEV MVar5;
    MI_U32 u32HWSrcMask;

    u32HWSrcMask = 0;
    MVar5 = g_stSclModRes.stDevRes[DevId].stSclDevAttr.u32NeedUseHWOutPortMask ^ g_stSclModRes.u32HaveUsedHWScl;
    HAL_SCL_PLATFORM_GetDevSrcSelectMask(DevId,&u32HWSrcMask);
    if ((u32HWSrcMask & 6) == 0)
    {
        pcVar3 = "DevId %d,HWSrc 0x%x err, Support Src 0x%x\n";
        u32NeedUseHWOutPortMask = u32HWSrcMask;
        DBG_ERR(681, "DevId %d,HWSrc 0x%x err, Support Src 0x%x\n", DevId, u32NeedUseHWOutPortMask, 6);
        goto LAB_p1;
    }
    if (u32NeedUseHWOutPortMask - 1 < 7)
    {
        if (DevId == 3)
        {
            if (u32NeedUseHWOutPortMask == 4)
            {
            LAB_600021b4:
                if ((MVar5 & u32NeedUseHWOutPortMask) == 0)
                {
                    MVar2 = 0;
                    if (g_stSclModRes.stDevRes[DevId].bCreate != 1)
                        goto LAB_60002158;
                    if (g_stSclModRes.stDevRes[DevId].mainDevId == DevId)
                    {
                        CamOsPrintf("MI_SCL Dev%d have Create\n", DevId);
                        MVar2 = MI_ERR_SCL_EXIST;
                        goto LAB_60002158;
                    }
                    else
                    {
                        MVar5 = g_stSclModRes.stDevRes[DevId].mainDevId;
                        pcVar3 = "Dev %d, have create use sclmask 0x%x, current cfg 0x%x, is diffrent err. main dev id %u \n" ;
                        DBG_ERR(725, pcVar3, DevId, g_stSclModRes.stDevRes[DevId].stSclDevAttr.u32NeedUseHWOutPortMask, u32NeedUseHWOutPortMask, g_stSclModRes.stDevRes[DevId].mainDevId);
                    }
                }
                else
                {
                    pcVar3 = "scl module have use sclmask 0x%x, dev%d user set use sclmask 0x%x, scl other src have been used sclmask 0x%x\n" ;
                    DBG_ERR(712, pcVar3, g_stSclModRes.u32HaveUsedHWScl, DevId, u32NeedUseHWOutPortMask, MVar5);
                }
                MVar2 = MI_ERR_SCL_ILLEGAL_PARAM;
                goto LAB_60002158;
            }
            DBG_ERR(696, "Dev %d, use HWSclid %d, Dev3 only support use HWSCL%d \n", DevId, u32NeedUseHWOutPortMask, 4);
        }
        else
        {
            if (DevId != 7)
                goto LAB_600021b4;
            DBG_ERR(704, "Dev %d, use HWSclid %d, ROT rdma only support use HWSCL%d \n", DevId, u32NeedUseHWOutPortMask, 0xffff);
        }
    LAB_p1: ;
    }
    else
        DBG_ERR(689, "Dev%d, u32NeedUseHWOutPortMask %d err \n", DevId, u32NeedUseHWOutPortMask);
    MVar2 = MI_ERR_SCL_NOT_SUPPORT;
LAB_60002158:
    return MVar2;
}

MI_S32 MI_SCL_CHECK_DevAttr(MI_SCL_DEV DevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (DevId >= MI_SCL_DEV_MAX_NUM)
    {
        DBG_ERR(0x2f1, "DevId %d, no support \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    s32Ret = _MI_SCL_CHECK_DevSourceConfig(DevId, pstSclDevAttr->u32NeedUseHWOutPortMask);
    if (s32Ret == MI_SUCCESS || s32Ret == MI_ERR_SCL_EXIST)
    {
        return s32Ret;
    }

    return MI_ERR_SCL_ILLEGAL_PARAM;
}

MI_S32 MI_SCL_CHECK_DestroyDev(MI_SCL_DEV DevId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;

    if (!MI_SCL_MAIN_DEV_CREATED(DevId))
    {
        DBG_ERR(0x308, "Dev%d, check dev create fail \n", DevId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    pstDevRes = &g_stSclModRes.stDevRes[DevId];
    pstDevRes->u32CreateRefCnt--;
    if (pstDevRes->u32CreateRefCnt)
    {
        CamOsPrintf("MI_SCL Dev%d refcnt %d not destroy\n", DevId, pstDevRes->u32CreateRefCnt);
        return MI_ERR_SCL_EXIST;
    }
    if (pstDevRes->u32CreateChnNum)
    {
        DBG_ERR(0x31a, "Dev%d, have channel count %d not destroy, can not destroy dev \n", DevId, pstDevRes->u32CreateChnNum);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_ChnAttr(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr)
{
    if (!MI_SCL_MAIN_DEV_CREATED(DevId))
    {
        DBG_ERR(0x32c, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(0x333, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] != NULL && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate == TRUE)
    {
        DBG_ERR(0x33a, "dev %d chnid %d, have create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_ChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstChnParam->eRot != E_MI_SYS_ROTATE_NONE)
    {
        if (pstChnParam->eRot >= E_MI_SYS_ROTATE_NUM)
        {
            DBG_ERR(0x353, "%d para too small or big [%d %d]!\n", pstChnParam->eRot, E_MI_SYS_ROTATE_NONE, E_MI_SYS_ROTATE_NUM);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (!HAL_SCL_PLATFORM_DevSupportRot(g_stSclModRes.stDevRes[DevId].u32SclSrcMask))
        {
            DBG_ERR(0x357, "Dev %d, chn%d ,SclSrcMask 0x%x, not support rot \n", DevId, ChnId, g_stSclModRes.stDevRes[DevId].u32SclSrcMask);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputCEValid(MI_SCL_IMPL_OutputRes_t *pstPortRes, MI_SYS_CompressMode_e eCompressMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!HAL_SCL_PLATFORM_SupportOutputCE(eCompressMode))
    {
        DBG_ERR(875, "port %d no support CompressMode %d\n", pstPortRes->OutputPortId, eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC && g_stSclModRes.u32IFCSclId != MI_SCL_INVALID_SCL_ID
        && g_stSclModRes.u32IFCSclId != pstPortRes->u8SclId)
    {
        DBG_ERR(883, "port %d sclid %d, use IFC, but IFC have used by scl %d, IFC only support one scl\n", pstPortRes->OutputPortId, pstPortRes->u8SclId,
                g_stSclModRes.u32IFCSclId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 MVar1;
    MI_S32 MVar2;
    MI_SCL_IMPL_ChnRes_t *pMVar3;

    MVar1 = MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId,ChnId,portId);
    if (MVar1 == 0)
    {
        pMVar3 = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
        if (pMVar3->stOutputPortRes[portId].u8SclId < 3)
        {
            MVar2 = MI_SCL_CHECK_OutputPixelValid(pstOutPortParam->eCompressMode,pstOutPortParam->ePixelFormat);
            MVar1 = 0;
            if (MVar2 != 0)
                MVar1 = MI_ERR_SCL_ILLEGAL_PARAM;
            MVar2 = MI_SCL_CHECK_MirrorFlipVaild(pMVar3->eSrcSelect,pstOutPortParam);
            if (MVar2 != 0)
                MVar1 = MI_ERR_SCL_ILLEGAL_PARAM;
            MVar2 = MI_SCL_CHECK_OutputCEValid(pMVar3->stOutputPortRes + portId,pstOutPortParam->eCompressMode);
            if (MVar2 != 0)
                MVar1 = MI_ERR_SCL_NOT_SUPPORT;
            MVar2 = MI_SCL_CHECK_OutputSizeValid(pMVar3->stOutputPortRes[portId].eHWSclId,pstOutPortParam) ;
            if (MVar2 != 0)
                MVar1 = MI_ERR_SCL_ILLEGAL_PARAM;
            MVar2 = _MI_SCL_CHECK_CropSizeValid(&pstOutPortParam->stSCLOutCropRect);
            if (MVar2 != 0)
                MVar1 = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        else
        {
            MVar1 = MI_ERR_SCL_ILLEGAL_PARAM;
            DBG_ERR(910, "dev %d chnid %d, port %d bind sclid %d max err \n", DevId, ChnId, portId, (u32)pMVar3->stOutputPortRes[portId].u8SclId);
        }
    }
    else
        MVar1 = MI_ERR_SCL_NOT_SUPPORT;
    return MVar1;
}

static MI_BOOL _MI_SCL_CHECK_AlignValid(MI_U16 u16Param, MI_U16 u16ParamAlign)
{
    MI_BOOL bValid = TRUE;

    if (u16Param == 0 || u16ParamAlign == 0)
    {
        DBG_WRN(950, "invalid parameter, param %d , alignment %d\n", u16Param, u16ParamAlign);
        bValid = FALSE;
    }
    else if (u16Param % u16ParamAlign)
    {
        DBG_WRN(961, " u16Param %d does not satisfy alignment %d\n", u16Param, u16ParamAlign);
        bValid = FALSE;
    }

    return bValid;
}

MI_S32 MI_SCL_CHECK_StretchParam(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_DirectBuf_t *pstSrcBuf, MI_SCL_DirectBuf_t *pstDstBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SYS_BindType_e eInBindType, MI_SYS_CompressMode_e eInCompreass, MI_SYS_CompressMode_e eOutCompreass)
{
    MI_BOOL MVar1;
    MI_S32 MVar3;
    MI_SCL_DEV MVar4;
    MI_S32 MVar5;
    MI_SYS_WindowSize_t stSrcPixelAlign;
    MI_SYS_WindowSize_t stDstPixelAlign;
    MI_SYS_WindowSize_t stSrcBufferAlign;
    MI_SYS_WindowSize_t stDstBufferAlign;
    MI_SYS_WindowRect_t stSrcBufferRect;
    MI_SCL_OutPortParam_t stOutPortParam;

    MVar4 = pstChnRes->devId;
    CamOsMemset(&stOutPortParam,0,0x18);
    CamOsMemset(&stSrcBufferRect,0,8);
    CamOsMemset(&stSrcPixelAlign,0,4);
    CamOsMemset(&stDstPixelAlign,0,4);
    CamOsMemset(&stSrcBufferAlign,0,4);
    CamOsMemset(&stDstBufferAlign,0,4);
    if ((pstChnRes->devId < 2) && (g_stSclModRes.stDevRes[pstChnRes->devId].bCreate == 1))
    {
        if ((((pstSrcBuf->u32BuffSize == 0) || (pstDstBuf->u32BuffSize == 0)) || (pstSrcBuf->u32Stride[0] == 0)) || (pstDstBuf->u32Stride[0] == 0))
        {
            MVar5 = MI_ERR_SCL_ILLEGAL_PARAM;
            DBG_ERR(999, "srcBuf addr 0x%llx size %d stride %d, destBuff addr 0x%llx size %d stride %d invalid \n", pstSrcBuf->phyAddr[0], pstSrcBuf->u32BuffSize, pstSrcBuf->u32Stride[0], pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0]);
        }
        else
            MVar5 = 0;
        MVar3 = MI_SCL_CHECK_InputPixelValid(E_MI_SYS_ROTATE_NONE,eInCompreass,pstSrcBuf->ePixelFormat);
        if (MVar3 != 0)
            MVar5 = MI_ERR_SCL_NOT_SUPPORT;
        MVar3 = MI_SCL_CHECK_OutputPixelValid(eOutCompreass,pstDstBuf->ePixelFormat);
        if (MVar3 != 0)
            MVar5 = MI_ERR_SCL_ILLEGAL_PARAM;
        MVar1 = MI_SCL_CHECK_InputAddrValid(pstSrcBuf->phyAddr[0]);
        if (MVar1 == 0)
            MVar5 = MI_ERR_SCL_ILLEGAL_PARAM;
        MVar1 = MI_SCL_CHECK_OutputAddrValid(pstDstBuf->ePixelFormat,pstDstBuf->phyAddr[0]);
        stOutPortParam.stSCLOutputSize.u16Width = (MI_U16)pstDstBuf->u32Width;
        stOutPortParam.stSCLOutputSize.u16Height = (MI_U16)pstDstBuf->u32Height;
        stOutPortParam.ePixelFormat = pstDstBuf->ePixelFormat;
        if (MVar1 == 0)
            MVar5 = MI_ERR_SCL_ILLEGAL_PARAM;
        MVar3 = MI_SCL_CHECK_OutputSizeValid(E_MI_SCL_HWSCL2,&stOutPortParam);
        if (MVar3 != 0)
            MVar5 = MI_ERR_SCL_ILLEGAL_PARAM;
        MVar3 = HAL_SCL_PLATFORM_GetInputWHAlign(eInBindType,pstSrcBuf->ePixelFormat,eInCompreass,pstChnRes->eSrcSelect, &stSrcPixelAlign);
        if (MVar3 != 0)
            MVar5 = MI_ERR_SCL_NOT_SUPPORT;
        MVar3 = HAL_SCL_PLATFORM_GetBufferWinAlign(eInBindType,pstSrcBuf->ePixelFormat,eInCompreass,&stSrcBufferAlign);
        if (MVar3 != 0)
            MVar5 = MI_ERR_SCL_NOT_SUPPORT;
        stDstPixelAlign.u16Width = 1;
        stDstPixelAlign.u16Height = 1;
        MVar3 = HAL_SCL_PLATFORM_GetBufferWinAlign(E_MI_SYS_BIND_TYPE_FRAME_BASE,pstDstBuf->ePixelFormat,eOutCompreass, &stDstBufferAlign);
        if (MVar3 != 0)
            MVar5 = MI_ERR_SCL_NOT_SUPPORT;
        MVar1 = _MI_SCL_CHECK_AlignValid((MI_U16)pstSrcBuf->u32Stride[0],stSrcBufferAlign.u16Width);
        if (((MVar1 == 0) || (MVar1 = _MI_SCL_CHECK_AlignValid((MI_U16)pstDstBuf->u32Width,stDstPixelAlign.u16Width), MVar1 == 0)) || ((MVar1 = _MI_SCL_CHECK_AlignValid((MI_U16)pstDstBuf->u32Height,stDstPixelAlign.u16Height), MVar1 == 0 || (MVar1 = _MI_SCL_CHECK_AlignValid((MI_U16)pstDstBuf->u32Stride[0],stDstBufferAlign.u16Width) , MVar1 == 0))))
        {
            MVar5 = MI_ERR_SCL_ILLEGAL_PARAM;
            DBG_ERR(1073, "SrcBuf stride %d, DstBuf stride %d, need align %d,%d, src WH %dX%d,need align %d,%d, dest WH %dX%d, need align %d,%d\n", pstSrcBuf->u32Stride[0], pstDstBuf->u32Stride[0], (u32)stSrcBufferAlign.u16Width, (u32)stDstBufferAlign.u16Width, pstSrcBuf->u32Width, pstSrcBuf->u32Height, (u32)stSrcPixelAlign.u16Width, (u32)stSrcPixelAlign.u16Height, pstDstBuf->u32Width, pstDstBuf->u32Height, (u32)stDstPixelAlign.u16Width, (u32)stDstPixelAlign.u16Height);
        }
        stSrcBufferRect.u16Width = (MI_U16)pstSrcBuf->u32Width;
        stSrcBufferRect.u16Height = (MI_U16)pstSrcBuf->u32Height;
        MVar3 = MI_SCL_CHECK_CropValid(pstSrcCrop,&stSrcBufferRect);
        if (MVar3 != 0)
            MVar5 = MI_ERR_SCL_ILLEGAL_PARAM;
        MVar1 = HAL_SCL_PLATFORM_DevSupportInputCE(g_stSclModRes.stDevRes[MVar4].u32SclSrcMask,eInCompreass);
        if (MVar1 == 0)
            MVar5 = MI_ERR_SCL_ILLEGAL_PARAM;
        MVar1 = HAL_SCL_PLATFORM_SupportOutputCE(eOutCompreass);
        if (MVar1 == 0)
            MVar5 = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    else
    {
        MVar5 = MI_ERR_SCL_INVALID_DEVID;
        DBG_ERR(992, "need use Device%d, need first create \n", pstChnRes->devId);
    }
    return MVar5;
}

MI_S32 MI_SCL_CHECK_InputBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo)
{
    MI_BOOL MVar1;
    MI_S32 MVar3;
    u32 uVar4;
    MI_SCL_DEV MVar5;
    MI_U32 u32ValidStride;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtConfig;

    MVar5 = pstChnRes->devId;
    MVar1 = MI_SCL_CHECK_InputAddrValid(pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[0]);
    if (MVar1 == 0)
        DBG_WRN(1112, "dev%d, chn %d ,input addr 0x%llx ,invalid\n", g_stSclModRes.stDevRes[MVar5].devId, pstChnRes->chnId, pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[0]);
    uVar4 = (u32)(MVar1 != 0);
    MVar3 = MI_SCL_CHECK_InputPixelValid(pstChnRes->stSclChnParam.eRot,pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat);
    if (MVar3 != 0)
    {
        uVar4 = 0;
        DBG_ERR(1122, "dev%d, chn %d ,rot %d compress %d,not support pixel format %d\n", g_stSclModRes.stDevRes[MVar5].devId, pstChnRes->chnId, pstChnRes->stSclChnParam.eRot, pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat);
    }
    MVar1 = HAL_SCL_PLATFORM_SupportInputCE(pstChnRes->eSrcSelect,pstInputBuffInfo->eCompressMode);
    if (MVar1 == 0)
    {
        DBG_ERR(1131, "dev%d, chn %d ,SclSrc %d, not support Compress %d  \n", g_stSclModRes.stDevRes[MVar5].devId, pstChnRes->chnId, pstChnRes->eSrcSelect, pstInputBuffInfo->eCompressMode);
        uVar4 = 0;
    }
    if (pstInputBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u32ValidStride = 0;
        MI_SCL_TRANS_GetInputBufferValidStride(pstInputBuffInfo,&u32ValidStride);
        MVar1 = _MI_SCL_CHECK_AlignValid((MI_U16)u32ValidStride,pstInputBuffInfo->stBufferHValign.u16Width);
        if (MVar1 == 0)
        {
            CamOsMemset(&stFrameBufExtConfig,0,0xc);
            stFrameBufExtConfig.u16BufHAlignment = pstInputBuffInfo->stBufferHValign.u16Width;
            stFrameBufExtConfig.u16BufVAlignment = pstInputBuffInfo->stBufferHValign.u16Height;
            stFrameBufExtConfig.u16BufChromaAlignment = 1;
            g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf (g_stSclModRes.stDevRes[MVar5].hMiDev,(MI_U16)pstChnRes->chnId,0,0, &stFrameBufExtConfig);
            DBG_WRN(1153, "dev%d, chn %d ,compress %d input pixel %d, not align %d, set align \n", g_stSclModRes.stDevRes[MVar5].devId, pstChnRes->chnId, pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat, (u32)pstInputBuffInfo->stBufferHValign.u16Width);
            uVar4 = 0;
        }
    }
    MVar1 = _MI_SCL_CHECK_AlignValid(pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stPixelWHAlign.u16Width);
    if ((MVar1 == 0) || (MVar1 = _MI_SCL_CHECK_AlignValid (pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->stPixelWHAlign.u16Height), MVar1 == 0))
    {
        uVar4 = 0;
        DBG_WRN(1168, "dev%d, chn %d ,BuffWin %dx%d, not alignment %dx%d\n", g_stSclModRes.stDevRes[MVar5].devId, pstChnRes->chnId, (u32)pstInputBuffInfo->stBufferRect.u16Width, (u32)pstInputBuffInfo->stBufferRect.u16Height, (u32)pstInputBuffInfo->stPixelWHAlign.u16Width, (u32)pstInputBuffInfo->stPixelWHAlign.u16Height);
    }
    MVar3 = MI_SCL_CHECK_InputPhylayoutTypeVaild(pstChnRes->eSrcSelect,pstInputBuffInfo->ePhylayoutType);
    if (MVar3 != 0)
    {
        uVar4 = 0;
        DBG_ERR(1177, "dev%d, chn %d ,SclSrc %d, not support PhylayoutType %d  \n", g_stSclModRes.stDevRes[MVar5].devId, pstChnRes->chnId, pstChnRes->eSrcSelect, pstInputBuffInfo->ePhylayoutType);
    }
    return uVar4;
}

MI_S32 _MI_SCL_CHECK_MultiRingOutPutParam(MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!HAL_SCL_PLATFORM_SupportMultiRingMirror(pstOutPortParam->bMirror))
    {
        DBG_WRN(0x4a8, "MultiRing not support mirror[%d]\n", pstOutPortParam->bMirror);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!HAL_SCL_PLATFORM_SupportMultiRingFlip(pstOutPortParam->bFlip))
    {
        DBG_WRN(0x4ae, "MultiRing not support Flip[%d]\n", pstOutPortParam->bFlip);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!HAL_SCL_PLATFORM_SupportMultiRingPixel(pstOutPortParam->ePixelFormat))
    {
        DBG_WRN(0x4b4, "MultiRing not support Pixel[%d]\n", pstOutPortParam->ePixelFormat);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U16 MVar1;
    MI_BOOL MVar2;
    MI_S32 MVar4;
    MI_SCL_IMPL_ChnRes_t *pMVar5;
    MI_BOOL *pMVar6;
    u32 v4;
    MI_S32 MVar7;
    MI_SYS_BufInfo_t **local_34;
    MI_U32 u32BindMode;

    MVar7 = 0;
    pMVar6 = pstOutputTask->bRewindOutputPortBuf;
    v4 = 0;
    pMVar5 = pstChnRes;
    local_34 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        u32BindMode = 0;
        if (*local_34 != NULL)
        {
            MVar2 = MI_SCL_CHECK_OutputAddrValid(pMVar5->stOutputPortRes[0].stOutputBufferInfo.ePixelFormat, pMVar5->stOutputPortRes[0].stOutputBufferInfo.stPlaneBuffInfo[0].phyAddr[0] );
            if (MVar2 == 0)
            {
                DBG_WRN(1229, "dev%d, chn %d ,output addr 0x%llx ,invalid,drop\n", pstDevRes->devId, pstChnRes->chnId, pMVar5->stOutputPortRes[0].stOutputBufferInfo.stPlaneBuffInfo[0].phyAddr [0]);
                *pMVar6 = 1;
            }
            if ((pMVar5->stOutputPortRes[0].stOutputBufferInfo.stBufferRect.u16Width != pMVar5->stOutputPortRes[0].stOutPutParam.stSCLOutputSize.u16Width) || ((MVar1 = pMVar5->stOutputPortRes[0].stOutPutParam.stSCLOutputSize.u16Height, pMVar5->stOutputPortRes[0].stOutputBufferInfo.stBufferRect.u16Height != MVar1 && (pMVar5->stOutputPortRes[0].stOutputBufferInfo.u16RingBufRealTotalHeight != MVar1))))
            {
                DBG_WRN(1242, "Dev %d, chn %d, port %d, buffersize %dx%d, configsize %dx%d, invalid,drop \n", pstDevRes->devId, pstChnRes->chnId, v4, (u32)pMVar5->stOutputPortRes[0].stOutputBufferInfo.stBufferRect.u16Width, (u32)pMVar5->stOutputPortRes[0].stOutputBufferInfo.stBufferRect.u16Height, (u32)pMVar5->stOutputPortRes[0].stOutPutParam.stSCLOutputSize.u16Width, (u32)pMVar5->stOutputPortRes[0].stOutPutParam.stSCLOutputSize.u16Height);
                *pMVar6 = 1;
            }
            MI_SCL_TRANS_LayOutToBindMode(pMVar5->stOutputPortRes[0].stOutputBufferInfo.ePhylayoutType,&u32BindMode);
            if (pMVar5->stOutputPortRes[0].stBindSetting.u16BindMode != u32BindMode)
            {
                DBG_WRN(1255, "Dev %d, chn %d, port %d, PhylayoutType %d, bindmode %d, fail \n", pstDevRes->devId, pstChnRes->chnId, v4, pMVar5->stOutputPortRes[0].stOutputBufferInfo.ePhylayoutType, (u32)pMVar5->stOutputPortRes[0].stBindSetting.u16BindMode);
                *pMVar6 = 1;
            }
            MVar2 = MI_SCL_CHECK_IsOutputHWRingH26x(u32BindMode,&pMVar5->stOutputPortRes[0].stBindModeInfo);
            if ((MVar2 != 0) && (MVar4 = _MI_SCL_CHECK_MultiRingOutPutParam(&pMVar5->stOutputPortRes[0].stOutPutParam), MVar4 != 0))
            {
                MVar7 = MI_ERR_SCL_ILLEGAL_PARAM;
                DBG_WRN(1265, "Dev %d, chn %d, port %d, bindmode %d not support OutPutParam\n", pstDevRes->devId, pstChnRes->chnId, v4, (u32)pMVar5->stOutputPortRes[0].stBindSetting.u16BindMode);
                *pMVar6 = 1;
            }
            if ((pMVar5->stOutputPortRes[0].stOutputBufferInfo.ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8) && (pMVar5->stOutputPortRes[0].stBindSetting.u16BindMode != 1))
            {
                MVar7 = MI_ERR_SCL_ILLEGAL_PARAM;
                DBG_WRN(1275, "Dev %d, chn %d, port %d, bindmode %d not support Yonly\n", pstDevRes->devId, pstChnRes->chnId, v4, (u32)pMVar5->stOutputPortRes[0].stBindSetting.u16BindMode);
                *pMVar6 = 1;
            }
        }
        v4 = v4 + 1;
        pMVar5 = (MI_SCL_IMPL_ChnRes_t *) (pMVar5->stOutputPortRes[0].stOutputBufferInfo.stPlaneBuffInfo[4].phyAddr + 2);
        pMVar6 = pMVar6 + 1;
        local_34 = local_34 + 1;
    } while (v4 != 3);
    return MVar7;
}

MI_S32 MI_SCL_CHECK_OutputTaskAllRewind(mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32BufCnt    = 0;
    MI_U32 u32RewindCnt = 0;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            u32BufCnt++;
        }
        if (pstOutputTask->bRewindOutputPortBuf[i] == TRUE)
        {
            u32RewindCnt++;
        }
    }
    if (u32BufCnt && u32BufCnt == u32RewindCnt)
    {
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_OutputSizeAlign(MI_SCL_IMPL_OutputRes_t *pstSclPortRes, MI_U16 u16WidthAlign, MI_U16 u16HeightAlign)
{
    if (pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width % u16WidthAlign || pstSclPortRes->stOutputSizeAlign.u16Width != u16WidthAlign)
    {
        pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width = ALIGN_UP_DIV(pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width, u16WidthAlign);
        pstSclPortRes->stOutputSizeAlign.u16Width             = u16WidthAlign;
    }
    if (pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height % u16HeightAlign || pstSclPortRes->stOutputSizeAlign.u16Height != u16HeightAlign)
    {
        pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height = ALIGN_UP_DIV(pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height, u16HeightAlign);
        pstSclPortRes->stOutputSizeAlign.u16Height             = u16HeightAlign;
    }

    return MI_SUCCESS;
}

MI_BOOL MI_SCL_CHECK_InputModeValid(HAL_SCL_COMMON_InModeType_e eInModeType)
{
    return eInModeType < E_HAL_SCL_COMMON_INMODE_RDMA1;
}

MI_S32 MI_SCL_CHECK_LockJpeRealTimePixel(MI_U8 u8SclId, MI_SYS_PixelFormat_e eJpePixel)
{
    if (HAL_SCL_PLATFORM_SupportJpeRealTimePixel(g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel, eJpePixel))
    {
        g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel = eJpePixel;
        return MI_SUCCESS;
    }
    DBG_ERR(0x54b, "SclId %d not support pixel %d,lockpixel %d \n", u8SclId, eJpePixel, g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel);

    return MI_ERR_SCL_NOT_SUPPORT;
}

MI_S32 MI_SCL_CHECK_UnLockJpeRealTimePixel(MI_U8 u8SclId)
{
    if (!g_stSclModRes.stJpeEmiLockAttr[u8SclId].u32BindRefCnt)
    {
        g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_InputOuputPixelCorresponding(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo)
{
    MI_U32 i;

    if (pstInputBuffInfo->ePixelFormat != E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        return TRUE;
    }
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstChnRes->stOutputPortRes[i].bEnable == TRUE && pstChnRes->stOutputPortRes[i].stOutPutParam.ePixelFormat != E_MI_SYS_PIXEL_FRAME_GRAY8)
        {
            return FALSE;
        }
    }

    return TRUE;
}

#endif
