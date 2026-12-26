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

MI_S32 MI_SCL_CHECK_GetPixelPlaneNum(MI_SYS_PixelFormat_e ePixelFormat, MI_U8 *pu8PlaneNum)
{
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB565
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY || ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        *pu8PlaneNum = 1;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
             || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420)
    {
        *pu8PlaneNum = 2;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *pu8PlaneNum = 3;
    }
    else
    {
        DBG_ERR(135, "no support pixel %d \n", ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_BOOL MI_SCL_CHECK_AddrValid(MI_SYS_PixelFormat_e ePixelFormat, MI_PHY *phyAddr, MI_U32 u32PlaneNum, MI_BOOL bOutput)
{
    MI_BOOL bValid  = TRUE;
    MI_U8 u8PlaneNum = 0;
    MI_U8 i;

    MI_SCL_CHECK_GetPixelPlaneNum(ePixelFormat, &u8PlaneNum);
    if (u8PlaneNum > u32PlaneNum)
    {
        DBG_ERR(150, "%s pixel %d pixel plane %d > addr plane %d \n", bOutput == TRUE ? "output" : "input", ePixelFormat, u8PlaneNum, u32PlaneNum);
        return FALSE;
    }

    for (i = 0; i < u8PlaneNum; i++)
    {
        MI_U64 u64Remainder = 0;
        MI_PHY phyTmpAddr   = phyAddr[i];

        CamOsMathDivU64(phyTmpAddr, MI_SCL_ADDR_ALIGN, &u64Remainder);
        if (phyTmpAddr == 0)
        {
            DBG_ERR(164, "%s plane %d addr 0x%llx,invalid\n", bOutput == TRUE ? "output" : "input", i, phyTmpAddr);
            bValid = FALSE;
        }
        else if (phyTmpAddr == MI_SCL_FAKE_ADDR)
        {
            continue;
        }
        else if (u64Remainder)
        {
            if (bOutput == TRUE)
            {
                DBG_KMSG(199, "%s plane %d addr 0x%llx, not align %d\n", "output", i, phyTmpAddr, MI_SCL_ADDR_ALIGN);
            }
            else
            {
                DBG_ERR(206, "%s plane %d addr 0x%llx, not align %d\n", "input", i, phyTmpAddr, MI_SCL_ADDR_ALIGN);
            }
            bValid = FALSE;
        }
    }

    return bValid;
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
        DBG_ERR(234, "DevId %d, no create \n", DevId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!(MI_SCL_DEV_CREATED(DevId) && MI_SCL_CHN_CREATED(DevId, ChnId)))
    {
        DBG_ERR(240, "dev %d chnid %d, no create \n", DevId, ChnId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        DBG_ERR(246, "dev %d chnid %d, port %d no support \n", DevId, ChnId, PortId);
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
            DBG_ERR(267, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else if (ePhylayoutType == RINGBUF_FRAME_DATA)
    {
        if (HAL_SCL_PLATFORM_SupportInputRingMode(eSrcSelect) != TRUE)
        {
            DBG_ERR(279, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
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
            DBG_ERR(295, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        DBG_ERR(301, "scl input not support PhylayoutType %d \n", ePhylayoutType);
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
            DBG_WRN(316, "Crop size(%u, %u) smaller than min size(%u, %u) \n", pstCropRect->u16Width, pstCropRect->u16Height, MI_SCL_CROP_MIN_WIDTH,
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
        DBG_WRN(337, "Crop x %d, width %d > src width %d \n", pstCropRect->u16X, pstCropRect->u16Width, pstSrcBuffRect->u16Width);
        pstCropRect->u16X     = 0;
        pstCropRect->u16Width = pstSrcBuffRect->u16Width;
        s32Ret                = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (pstCropRect->u16Y + pstCropRect->u16Height > pstSrcBuffRect->u16Height)
    {
        DBG_WRN(348, "Crop y %d, height %d > src height %d \n", pstCropRect->u16Y, pstCropRect->u16Height, pstSrcBuffRect->u16Height);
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

MI_S32 MI_SCL_CHECK_MirrorFlipVaild(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstOutPortParam->bMirror > TRUE || pstOutPortParam->bFlip > TRUE)
    {
        DBG_ERR(463, "mirror flip param invaild, mirror %d flip %d \n", pstOutPortParam->bMirror, pstOutPortParam->bFlip);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT && (pstOutPortParam->bMirror == TRUE || pstOutPortParam->bFlip == TRUE))
    {
        DBG_ERR(472, "Src %d,only support rotation,Mirror %d,Flip %d\n", eSrcSelect, pstOutPortParam->bMirror, pstOutPortParam->bFlip);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!HAL_SCL_PLATFORM_SupportMirrorPixel(pstOutPortParam->bMirror, pstOutPortParam->ePixelFormat))
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstOutPortParam->bMirror == TRUE
        && (pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT || pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC))
    {
        DBG_ERR(486, "Src %d, mirror %d, compress %d not support\n", eSrcSelect, pstOutPortParam->bMirror, pstOutPortParam->eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstOutPortParam->bFlip == TRUE && pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        DBG_ERR(493, "Src %d, Flip %d, compress %d no support\n", eSrcSelect, pstOutPortParam->bFlip, pstOutPortParam->eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_InputSizeValid(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_WindowRect_t *pstInputRect)
{
    MI_S32 s32Ret           = MI_SUCCESS;
    MI_U16 u16InputMaxWidth = pstInputRect->u16Width;
    MI_U16 u16MinWidth      = 0;
    MI_U16 u16MinHeight     = 0;

    HAL_SCL_PLATFORM_GetInputMinSize(&u16MinWidth, &u16MinHeight);
    if (pstInputRect->u16Width < u16MinWidth || pstInputRect->u16Height < u16MinHeight)
    {
        DBG_ERR(514, "Src %d,pixel %d,input size (%u,%u) must be larger than (%u,%u) \n", eSrcSelect, ePixelFormat, pstInputRect->u16Width,
                pstInputRect->u16Height, u16MinWidth, u16MinHeight);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (MI_SCL_CHECK_IsYUV422SampeRate(ePixelFormat) == TRUE)
    {
        return s32Ret;
    }
    HAL_SCL_PLATFORM_GetInputMaxWidth(eSrcSelect, &u16InputMaxWidth);
    if (pstInputRect->u16Width > u16InputMaxWidth)
    {
        DBG_ERR(529, "Src %d,pixel %d,inputwidth %d must be smaller than %d \n", eSrcSelect, ePixelFormat, pstInputRect->u16Width, u16InputMaxWidth);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputSizeValid(MI_SCL_HWSclId_e eHWSclId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_U16 u16OutputMaxWidth = 0;
    MI_U16 u16MinWidth       = 0;
    MI_U16 u16MinHeight      = 0;

    HAL_SCL_PLATFORM_GetOutputMinSize(&u16MinWidth, &u16MinHeight);
    if (pstOutPortParam->stSCLOutputSize.u16Width < u16MinWidth || pstOutPortParam->stSCLOutputSize.u16Height < u16MinHeight)
    {
        DBG_ERR(550, "dest w/h(%d,%d) must larger than (%u,%u)\n", pstOutPortParam->stSCLOutputSize.u16Width, pstOutPortParam->stSCLOutputSize.u16Height,
                u16MinWidth, u16MinHeight);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (MI_SCL_CHECK_IsYUV422SampeRate(pstOutPortParam->ePixelFormat) == TRUE)
    {
        return MI_SUCCESS;
    }
    HAL_SCL_PLATFORM_GetOutputMaxWidth(eHWSclId, pstOutPortParam->eCompressMode, &u16OutputMaxWidth);
    if (pstOutPortParam->stSCLOutputSize.u16Width > u16OutputMaxWidth)
    {
        DBG_ERR(566, "HWscl %d,pixel %d,inputwidth %d must be smaller than %d \n", eHWSclId, pstOutPortParam->ePixelFormat,
                pstOutPortParam->stSCLOutputSize.u16Width, u16OutputMaxWidth);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_CHECK_DevSourceConfig(MI_SCL_DEV DevId, MI_U32 u32NeedUseHWOutPortMask)
{
    MI_U32 u32SrcSelectMask                     = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes             = &g_stSclModRes.stDevRes[DevId];
    MI_U32 u32OtherDevUsedSclMask               = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask ^ g_stSclModRes.u32HaveUsedHWScl;

    HAL_SCL_PLATFORM_GetDevSrcSelectMask(DevId, &u32SrcSelectMask);
    if (!(u32SrcSelectMask & MI_SCL_SUPPORT_SRC_MASK))
    {
        DBG_ERR(590, "DevId %d,HWSrc 0x%x err, Support Src 0x%x\n", DevId, u32SrcSelectMask, MI_SCL_SUPPORT_SRC_MASK);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (u32NeedUseHWOutPortMask == 0 || u32NeedUseHWOutPortMask >= 0xffff)
    {
        DBG_ERR(597, "Dev%d, u32NeedUseHWOutPortMask %d err \n", DevId, u32NeedUseHWOutPortMask);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (DevId == 3 && u32NeedUseHWOutPortMask != 0)
    {
        DBG_ERR(604, "Dev %d, use HWSclid %d, Dev3 only support use HWSCL%d \n", DevId, u32NeedUseHWOutPortMask, 0);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (DevId == 7 && u32NeedUseHWOutPortMask != 0xffff)
    {
        DBG_ERR(612, "Dev %d, use HWSclid %d, ROT rdma only support use HWSCL%d \n", DevId, u32NeedUseHWOutPortMask, 0xffff);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (DevId == 1 && u32NeedUseHWOutPortMask != E_MI_SCL_HWSCL2)
    {
        DBG_ERR(620, "Dev %d, use HWSclid 0x%x, dip only support use HWSCL 0x%x \n", DevId, u32NeedUseHWOutPortMask, E_MI_SCL_HWSCL2);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (u32NeedUseHWOutPortMask & u32OtherDevUsedSclMask)
    {
        DBG_ERR(628, "scl module have use sclmask 0x%x, dev%d user set use sclmask 0x%x, scl other src have been used sclmask 0x%x\n",
                g_stSclModRes.u32HaveUsedHWScl, DevId, u32NeedUseHWOutPortMask, u32OtherDevUsedSclMask);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (pstDevRes->bCreate == TRUE)
    {
        if (pstDevRes->mainDevId != DevId)
        {
            DBG_ERR(641, "Dev %d, have create use sclmask 0x%x, current cfg 0x%x, is diffrent err. main dev id %u \n", DevId,
                    pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask, u32NeedUseHWOutPortMask, pstDevRes->mainDevId);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        CamOsPrintf("MI_SCL Dev%d have Create\n", DevId);
        return MI_ERR_SCL_EXIST;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_DevAttr(MI_SCL_DEV DevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (DevId >= MI_SCL_DEV_MAX_NUM)
    {
        DBG_ERR(669, "DevId %d, no support \n", DevId);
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
        DBG_ERR(692, "Dev%d, check dev create fail \n", DevId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    pstDevRes = &g_stSclModRes.stDevRes[DevId];
    if (pstDevRes->u32CreateRefCnt > 1)
    {
        pstDevRes->u32CreateRefCnt--;
        CamOsPrintf("MI_SCL Dev%d refcnt %d not destroy\n", DevId, pstDevRes->u32CreateRefCnt);
        return MI_ERR_SCL_EXIST;
    }
    if (pstDevRes->u32CreateChnNum)
    {
        DBG_ERR(710, "Dev%d, have channel count %d not destroy, can not destroy dev \n", DevId, pstDevRes->u32CreateChnNum);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    pstDevRes->u32CreateRefCnt = 0;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_ChnAttr(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr)
{
    if (!MI_SCL_MAIN_DEV_CREATED(DevId))
    {
        DBG_ERR(728, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(735, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] != NULL && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate == TRUE)
    {
        DBG_ERR(742, "dev %d chnid %d, have create \n", DevId, ChnId);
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
            DBG_ERR(767, "%d out of range [%d,%d]\n", pstChnParam->eRot, E_MI_SYS_ROTATE_NONE, E_MI_SYS_ROTATE_NUM);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (!HAL_SCL_PLATFORM_DevSupportRot(g_stSclModRes.stDevRes[DevId].u32SclSrcMask))
        {
            DBG_ERR(771, "Dev %d, chn%d ,SclSrcMask 0x%x, not support rot \n", DevId, ChnId, g_stSclModRes.stDevRes[DevId].u32SclSrcMask);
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
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC && g_stSclModRes.u32IFCSclId != MI_SCL_INVALID_SCL_ID
        && g_stSclModRes.u32IFCSclId != pstPortRes->u8SclId)
    {
        DBG_ERR(798, "port %d sclid %d, use IFC, but IFC have used by scl %d, IFC only support one scl\n", pstPortRes->OutputPortId, pstPortRes->u8SclId,
                g_stSclModRes.u32IFCSclId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret                       = MI_SUCCESS;
    MI_SCL_IMPL_ChnRes_t *pstChnRes     = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;

    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, portId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes  = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    pstPortRes = &pstChnRes->stOutputPortRes[portId];
    if (pstPortRes->u8SclId >= MI_SCL_HWSCL_MAX_NUM)
    {
        DBG_ERR(825, "dev %d chnid %d, port %d bind sclid %d max err \n", DevId, ChnId, portId, pstPortRes->u8SclId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (HAL_SCL_PLATFORM_SupportOutputPixel(pstPortRes->eHWSclId, pstOutPortParam->eCompressMode, pstOutPortParam->ePixelFormat) != TRUE)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (MI_SCL_CHECK_MirrorFlipVaild(pstChnRes->eSrcSelect, pstOutPortParam) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (MI_SCL_CHECK_OutputCEValid(pstPortRes, pstOutPortParam->eCompressMode) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (MI_SCL_CHECK_OutputSizeValid(pstPortRes->eHWSclId, pstOutPortParam) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (_MI_SCL_CHECK_CropSizeValid(&pstOutPortParam->stSCLOutCropRect) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static MI_BOOL _MI_SCL_CHECK_AlignValid(MI_U16 u16Param, MI_U16 u16ParamAlign)
{
    if (u16Param == 0 || u16ParamAlign == 0)
    {
        DBG_ERR(867, "invalid parameter, param %d , alignment %d\n", u16Param, u16ParamAlign);
        return FALSE;
    }
    if (u16Param % u16ParamAlign)
    {
        DBG_WRN(878, " u16Param %d does not satisfy alignment %d\n", u16Param, u16ParamAlign);
        return FALSE;
    }

    return TRUE;
}

MI_S32 MI_SCL_CHECK_StretchParam(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_DirectBuf_t *pstSrcBuf, MI_SCL_DirectBuf_t *pstDstBuf,
                                 MI_SYS_WindowRect_t *pstSrcCrop, MI_SYS_BindType_e eInBindType, MI_SYS_CompressMode_e eInCompreass,
                                 MI_SYS_CompressMode_e eOutCompreass)
{
    MI_S32 s32Ret    = MI_SUCCESS;
    MI_SCL_DEV DevId = pstChnRes->devId;
    MI_SYS_WindowSize_t stSrcPixelAlign;
    MI_SYS_WindowSize_t stDstPixelAlign;
    MI_SYS_WindowSize_t stSrcBufferAlign;
    MI_SYS_WindowSize_t stDstBufferAlign;
    MI_SYS_WindowRect_t stSrcBufferRect;
    MI_SCL_OutPortParam_t stOutPortParam;

    CamOsMemset(&stOutPortParam, 0, sizeof(MI_SCL_OutPortParam_t));
    CamOsMemset(&stSrcBufferRect, 0, sizeof(MI_SYS_WindowRect_t));
    CamOsMemset(&stSrcPixelAlign, 0, sizeof(MI_SYS_WindowSize_t));
    CamOsMemset(&stDstPixelAlign, 0, sizeof(MI_SYS_WindowSize_t));
    CamOsMemset(&stSrcBufferAlign, 0, sizeof(MI_SYS_WindowSize_t));
    CamOsMemset(&stDstBufferAlign, 0, sizeof(MI_SYS_WindowSize_t));

    if (!MI_SCL_DEV_CREATED(pstChnRes->devId))
    {
        DBG_ERR(911, "need use Device%d, need first create \n", pstChnRes->devId);
        return MI_ERR_SCL_INVALID_DEVID;
    }
    if (pstSrcBuf->u32BuffSize == 0 || pstDstBuf->u32BuffSize == 0 || pstSrcBuf->u32Stride[0] == 0 || pstDstBuf->u32Stride[0] == 0)
    {
        DBG_ERR(918, "srcBuf addr 0x%llx size %d stride %d, destBuff addr 0x%llx size %d stride %d invalid \n", pstSrcBuf->phyAddr[0],
                pstSrcBuf->u32BuffSize, pstSrcBuf->u32Stride[0], pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0]);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (HAL_SCL_PLATFORM_SupportInputPixel(pstChnRes->devId, E_MI_SYS_ROTATE_NONE, eInCompreass, pstSrcBuf->ePixelFormat) != TRUE)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (HAL_SCL_PLATFORM_SupportOutputPixel(pstChnRes->stOutputPortRes[0].eHWSclId, eOutCompreass, pstDstBuf->ePixelFormat) != TRUE)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrValid(pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr, 2, FALSE))
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrValid(pstDstBuf->ePixelFormat, pstDstBuf->phyAddr, 2, TRUE))
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    stOutPortParam.stSCLOutputSize.u16Width  = pstDstBuf->u32Width;
    stOutPortParam.stSCLOutputSize.u16Height = pstDstBuf->u32Height;
    stOutPortParam.ePixelFormat              = pstDstBuf->ePixelFormat;
    if (MI_SCL_CHECK_OutputSizeValid(E_MI_SCL_HWSCL2, &stOutPortParam) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (eInCompreass != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        if (HAL_SCL_PLATFORM_GetInWidthPixelAlign(eInBindType, pstSrcBuf->ePixelFormat, eInCompreass, pstChnRes->eSrcSelect, &stSrcPixelAlign)
            != MI_SUCCESS)
        {
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        stSrcPixelAlign.u16Width  = 2;
        stSrcPixelAlign.u16Height = 2;
    }
    if (HAL_SCL_PLATFORM_GetBufferWinAlign(eInBindType, pstSrcBuf->ePixelFormat, eInCompreass, &stSrcBufferAlign) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    stDstPixelAlign.u16Width  = 2;
    stDstPixelAlign.u16Height = 2;
    if (HAL_SCL_PLATFORM_GetBufferWinAlign(E_MI_SYS_BIND_TYPE_FRAME_BASE, pstDstBuf->ePixelFormat, eOutCompreass, &stDstBufferAlign) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!_MI_SCL_CHECK_AlignValid(pstSrcBuf->u32Width, stSrcPixelAlign.u16Width) || !_MI_SCL_CHECK_AlignValid(pstSrcBuf->u32Height, stSrcPixelAlign.u16Height)
        || !_MI_SCL_CHECK_AlignValid(pstSrcBuf->u32Stride[0], stSrcBufferAlign.u16Width)
        || !_MI_SCL_CHECK_AlignValid(pstDstBuf->u32Width, stDstPixelAlign.u16Width)
        || !_MI_SCL_CHECK_AlignValid(pstDstBuf->u32Height, stDstPixelAlign.u16Height)
        || !_MI_SCL_CHECK_AlignValid(pstDstBuf->u32Stride[0], stDstBufferAlign.u16Width))
    {
        DBG_ERR(995, "SrcBuf stride %d, DstBuf stride %d, need align %d,%d, src WH %dX%d,need align %d,%d, dest WH %dX%d, need align %d,%d\n",
                pstSrcBuf->u32Stride[0], pstDstBuf->u32Stride[0], stSrcBufferAlign.u16Width, stDstBufferAlign.u16Width, pstSrcBuf->u32Width,
                pstSrcBuf->u32Height, stSrcPixelAlign.u16Width, stSrcPixelAlign.u16Height, pstDstBuf->u32Width, pstDstBuf->u32Height,
                stDstPixelAlign.u16Width, stDstPixelAlign.u16Height);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    stSrcBufferRect.u16Width  = pstSrcBuf->u32Width;
    stSrcBufferRect.u16Height = pstSrcBuf->u32Height;
    if (MI_SCL_CHECK_CropValid(pstSrcCrop, &stSrcBufferRect) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!HAL_SCL_PLATFORM_DevSupportInputCE(g_stSclModRes.stDevRes[DevId].u32SclSrcMask, eInCompreass))
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!HAL_SCL_PLATFORM_SupportOutputCE(eOutCompreass))
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_BOOL MI_SCL_CHECK_InputBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MI_BOOL bValid                  = TRUE;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];

    if (!MI_SCL_CHECK_AddrValid(pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr, 3, FALSE))
    {
        DBG_ERR(1040, "dev%d, chn %d ,input addr 0x%llx ,invalid\n", pstDevRes->devId, pstChnRes->chnId, pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[0]);
        bValid = FALSE;
    }
    if (!HAL_SCL_PLATFORM_SupportInputPixel(pstChnRes->devId, pstChnRes->stSclChnParam.eRot, pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat))
    {
        bValid = FALSE;
    }
    if (!HAL_SCL_PLATFORM_SupportInputCE(pstChnRes->eSrcSelect, pstInputBuffInfo->eCompressMode))
    {
        bValid = FALSE;
    }
    if (pstInputBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_U32 u32Stride = 0;

        MI_SCL_TRANS_GetInputBufferValidStride(pstInputBuffInfo, &u32Stride);
        if (!_MI_SCL_CHECK_AlignValid(u32Stride, pstInputBuffInfo->stBufferHValign.u16Width))
        {
            MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

            CamOsMemset(&stBufExtraConf, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
            stBufExtraConf.u16BufHAlignment     = pstInputBuffInfo->stBufferHValign.u16Width;
            stBufExtraConf.u16BufVAlignment     = pstInputBuffInfo->stBufferHValign.u16Height;
            stBufExtraConf.u16BufChromaAlignment = 1;
            g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->chnId, 0, 0, &stBufExtraConf);
            DBG_WRN(1074, "dev%d, chn %d ,compress %d input pixel %d, not align %d, set align \n", pstDevRes->devId, pstChnRes->chnId,
                    pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->stBufferHValign.u16Width);
            bValid = FALSE;
        }
    }
    if (!_MI_SCL_CHECK_AlignValid(pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stPixelWHAlign.u16Width)
        || !_MI_SCL_CHECK_AlignValid(pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->stPixelWHAlign.u16Height))
    {
        DBG_ERR(1089, "dev%d, chn %d ,BuffWin %dx%d, not alignment %dx%d\n", pstDevRes->devId, pstChnRes->chnId, pstInputBuffInfo->stBufferRect.u16Width,
                pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->stPixelWHAlign.u16Width, pstInputBuffInfo->stPixelWHAlign.u16Height);
        bValid = FALSE;
    }
    if (MI_SCL_CHECK_InputPhylayoutTypeVaild(pstChnRes->eSrcSelect, pstInputBuffInfo->ePhylayoutType) != MI_SUCCESS)
    {
        DBG_ERR(1098, "dev%d, chn %d ,SclSrc %d, not support PhylayoutType %d  \n", pstDevRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect,
                pstInputBuffInfo->ePhylayoutType);
        bValid = FALSE;
    }

    return bValid;
}

static MI_S32 _MI_SCL_CHECK_MultiRingOutPutParam(MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!HAL_SCL_PLATFORM_SupportMultiRingMirror(pstOutPortParam->bMirror))
    {
        DBG_WRN(1113, "MultiRing not support mirror[%d]\n", pstOutPortParam->bMirror);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!HAL_SCL_PLATFORM_SupportMultiRingFlip(pstOutPortParam->bFlip))
    {
        DBG_WRN(1119, "MultiRing not support Flip[%d]\n", pstOutPortParam->bFlip);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!HAL_SCL_PLATFORM_SupportMultiRingPixel(pstOutPortParam->ePixelFormat))
    {
        DBG_WRN(1125, "MultiRing not support Pixel[%d]\n", pstOutPortParam->ePixelFormat);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        MI_U32 u32BindMode                       = 0;
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[i];
        MI_SCL_IMPL_CommonBuffInfo_t *pstBuffInfo = &pstOutputPortRes->stOutputBufferInfo;

        if (pstOutputTask->pastOutputPortBufInfo[i] == NULL)
        {
            continue;
        }
        if (!MI_SCL_CHECK_AddrValid(pstBuffInfo->ePixelFormat, pstBuffInfo->stPlaneBuffInfo[0].phyAddr, 3, TRUE))
        {
            DBG_WRN(1154, "dev%d, chn %d ,output addr 0x%llx ,invalid,drop\n", pstDevRes->devId, pstChnRes->chnId, pstBuffInfo->stPlaneBuffInfo[0].phyAddr[0]);
            pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
        }
        if (pstBuffInfo->stBufferRect.u16Width != pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width
            || (pstBuffInfo->stBufferRect.u16Height != pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height
                && pstBuffInfo->u16RingBufRealTotalHeight != pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height))
        {
            DBG_WRN(1167, "Dev %d, chn %d, port %d, buffersize %dx%d, configsize %dx%d, invalid,drop \n", pstDevRes->devId, pstChnRes->chnId, i,
                    pstBuffInfo->stBufferRect.u16Width, pstBuffInfo->stBufferRect.u16Height, pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width,
                    pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height);
            pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
        }
        MI_SCL_TRANS_LayOutToBindMode(pstBuffInfo->ePhylayoutType, &u32BindMode);
        if (pstOutputPortRes->stBindSetting.u16BindMode != u32BindMode)
        {
            DBG_WRN(1180, "Dev %d, chn %d, port %d, PhylayoutType %d, bindmode %d, fail \n", pstDevRes->devId, pstChnRes->chnId, i,
                    pstBuffInfo->ePhylayoutType, pstOutputPortRes->stBindSetting.u16BindMode);
            pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
        }
        if (MI_SCL_CHECK_IsOutputHWRingH26x(u32BindMode, &pstOutputPortRes->stBindModeInfo)
            && _MI_SCL_CHECK_MultiRingOutPutParam(&pstOutputPortRes->stOutPutParam) != MI_SUCCESS)
        {
            pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
            s32Ret                                 = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8 && pstOutputPortRes->stBindSetting.u16BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            DBG_WRN(1197, "Dev %d, chn %d, port %d, bindmode %d not support Yonly\n", pstDevRes->devId, pstChnRes->chnId, i,
                    pstOutputPortRes->stBindSetting.u16BindMode);
            pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
            s32Ret                                 = MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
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
    return (eInModeType == E_HAL_SCL_COMMON_INMODE_ISP || eInModeType == E_HAL_SCL_COMMON_INMODE_RDMA);
}

MI_S32 MI_SCL_CHECK_LockJpeRealTimePixel(MI_U8 u8SclId, MI_SYS_PixelFormat_e eJpePixel)
{
    if (HAL_SCL_PLATFORM_SupportJpeRealTimePixel(g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel, eJpePixel))
    {
        g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel = eJpePixel;
        return MI_SUCCESS;
    }
    DBG_ERR(1290, "SclId %d not support pixel %d,lockpixel %d \n", u8SclId, eJpePixel, g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel);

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

MI_S32 MI_SCL_CHECK_ScalingDownMultiples(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret          = MI_SUCCESS;
    MI_U16 u16MaxMultiples = 0;
    MI_U32 i;

    HAL_SCL_PLATFORM_GetScalingdownMaxMultiples(&u16MaxMultiples);
    if (u16MaxMultiples == 0xffff)
    {
        return MI_SUCCESS;
    }
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        MI_SCL_OutPortParam_t *pstOutPutParam = &pstChnRes->stOutputPortRes[i].stOutPutParam;
        MI_U16 u16CropW;
        MI_U16 u16CropH;
        MI_U16 u16OutW;
        MI_U16 u16OutH;
        MI_U32 u32MaxFactor;
        MI_U32 u32WFactor;
        MI_U32 u32HFactor;

        if (pstChnRes->stOutputPortRes[i].bEnable != TRUE)
        {
            continue;
        }
        u16CropW     = pstOutPutParam->stSCLOutCropRect.u16Width;
        u16CropH     = pstOutPutParam->stSCLOutCropRect.u16Height;
        u16OutW      = pstOutPutParam->stSCLOutputSize.u16Width;
        u16OutH      = pstOutPutParam->stSCLOutputSize.u16Height;
        u32MaxFactor = u16MaxMultiples * 100;
        u32WFactor   = (u16CropW > u16OutW) ? (MI_U32)u16CropW * 100 / u16OutW : 0;
        u32HFactor   = (u16CropH > u16OutH) ? (MI_U32)u16CropH * 100 / u16OutH : 0;
        if (u32WFactor > u32MaxFactor || u32HFactor > u32MaxFactor)
        {
            DBG_ERR(1360, "scalingdown multiples larger than Max Multiples %d, Factor[%d, %d, %d] \n", u16MaxMultiples, u32WFactor, u32HFactor, u32MaxFactor);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutWidthPixelAlign(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U16 u16WidthAlign = 0;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[i];

        if (pstOutputPortRes->bEnable != TRUE)
        {
            continue;
        }
        if (HAL_SCL_PLATFORM_GetOutWidthPixelAlign(pstOutputPortRes->eHWSclId, pstOutputPortRes->stOutPutParam.ePixelFormat, &u16WidthAlign) != MI_SUCCESS)
        {
            return MI_ERR_SCL_NOT_SUPPORT;
        }
        if (_MI_SCL_CHECK_AlignValid(pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width, u16WidthAlign) != TRUE)
        {
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }

    return MI_SUCCESS;
}

MI_BOOL MI_SCL_CHECK_InputOuputPixelCorresponding(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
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
