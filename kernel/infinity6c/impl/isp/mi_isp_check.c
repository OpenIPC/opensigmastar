#ifdef MI_ISP_IMPL_C

#define MI_ISP_CHECK_PARAM_MAX(line, value, min, max)                      \
    do                                                                     \
    {                                                                      \
        if ((value) >= (max))                                              \
        {                                                                  \
            DBG_ERR(line, "%d para too big! [%d %d]\n", value, min, max);  \
            return MI_ERR_ISP_ILLEGAL_PARAM;                               \
        }                                                                  \
    } while (0)

static inline MI_S32 _MI_ISP_CHECK_RotateValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_SYS_Rotate_e eRot)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ISP_CHECK_PARAM_MAX(27, eRot, 0, E_MI_SYS_ROTATE_NUM);

    if (eRot != E_MI_SYS_ROTATE_NONE)
    {
        MI_ISP_IMPL_PassId_e ePassId = E_MI_ISP_PRE_PASSID;
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_ROT, pstChnRes, &ePassId);
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        if (!MI_ISP_PLATFORM_SupportRot(pstChnRes, pstPassCommonRes))
        {
            DBG_ERR(38, "chn %d, rot %d not support \n", pstChnRes->chnId, eRot);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_CHECK_FlipValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_BOOL bFlip)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ISP_CHECK_PARAM_MAX(49, bFlip, 0, 2);

    if (bFlip)
    {
        MI_U32 u32PassId = E_MI_ISP_PRE_PASSID;
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_FLIP, pstChnRes, (MI_ISP_IMPL_PassId_e *)&u32PassId);
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, u32PassId);
        if (!MI_ISP_PLATFORM_SupportFlip(pstChnRes, pstPassCommonRes))
        {
            DBG_ERR(60, "chn %d, bFlip %d not support \n", pstChnRes->chnId, bFlip);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_CHECK_HDRValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_HDRType_e eHDRType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ISP_CHECK_PARAM_MAX(71, eHDRType, 0, E_MI_ISP_HDR_TYPE_MAX);

    if (eHDRType != E_MI_ISP_HDR_TYPE_OFF)
    {
        MI_U32 u32PassId = E_MI_ISP_PRE_PASSID;
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_HDR, pstChnRes, (MI_ISP_IMPL_PassId_e *)&u32PassId);
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, u32PassId);
        if (!MI_ISP_PLATFORM_SupportHdr(pstPassCommonRes, eHDRType))
        {
            DBG_ERR(82, "chn %d, eHDRType %d not support \n", pstChnRes->chnId, eHDRType);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_CHECK_3DnrValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_3DNR_Level_e e3DNRLevel)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ISP_CHECK_PARAM_MAX(92, e3DNRLevel, 0, E_MI_ISP_3DNR_LEVEL_NUM);

    if (e3DNRLevel != E_MI_ISP_3DNR_LEVEL_OFF)
    {
        MI_U32 u32PassId = E_MI_ISP_PRE_PASSID;
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_3DNR, pstChnRes, (MI_ISP_IMPL_PassId_e *)&u32PassId);
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, u32PassId);
        if (!MI_ISP_PLATFORM_Support3DNR(pstPassCommonRes, &e3DNRLevel))
        {
            DBG_ERR(103, "chn %d, e3DNRLevel %d not support \n", pstChnRes->chnId, e3DNRLevel);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_CHECK_MirrorValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_BOOL bMirror)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ISP_CHECK_PARAM_MAX(114, bMirror, 0, 2);

    if (bMirror)
    {
        MI_U32 u32PassId = E_MI_ISP_PRE_PASSID;
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_MIRROR, pstChnRes, (MI_ISP_IMPL_PassId_e *)&u32PassId);
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, u32PassId);
        if (!MI_ISP_PLATFORM_SupportMirror(pstPassCommonRes))
        {
            DBG_ERR(125, "chn %d, bMirror %d not support \n", pstChnRes->chnId, bMirror);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_ChnParamValid(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId];

    if (_MI_ISP_CHECK_RotateValid(pstChnRes, pstChnParam->eRot) != MI_SUCCESS)
    {
        DBG_ERR(140, "dev %d, chn %d, rot %d invaild\n", DevId, ChnId, pstChnParam->eRot);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_CHECK_HDRValid(pstChnRes, pstChnParam->eHDRType) != MI_SUCCESS)
    {
        DBG_ERR(145, "dev %d, chn %d, hdr %d invaild\n", DevId, ChnId, pstChnParam->eHDRType);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_CHECK_3DnrValid(pstChnRes, pstChnParam->e3DNRLevel) != MI_SUCCESS)
    {
        DBG_ERR(150, "dev %d, chn %d, 3dnr %d invaildn", DevId, ChnId, pstChnParam->e3DNRLevel);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_CHECK_MirrorValid(pstChnRes, pstChnParam->bMirror) != MI_SUCCESS)
    {
        DBG_ERR(155, "dev %d, chn %d, mirror %d flip %d invaild\n", DevId, ChnId, pstChnParam->bMirror, pstChnParam->bFlip);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_CHECK_FlipValid(pstChnRes, pstChnParam->bFlip) != MI_SUCCESS)
    {
        DBG_ERR(162, "dev %d, chn %d, mirror %d flip %d invaild\n", DevId, ChnId, pstChnParam->bMirror, pstChnParam->bFlip);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!MI_ISP_PLATFORM_RotFlipRelyOn3Dnr(pstChnParam->eRot, pstChnParam->bFlip, pstChnParam->e3DNRLevel))
    {
        DBG_ERR(169, "Dev%d chn %d chnparam dependency not satisfied  \n", DevId, ChnId);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    return s32Ret;
}

inline MI_S32 MI_ISP_CHECK_DevChnCreate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (DevId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[DevId].bCreate != TRUE || g_stIspModRes.stDevRes[DevId].mainDevId != DevId)
    {
        DBG_ERR(181, "devId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= MI_ISP_MAX_CHN_NUM || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(188, "dev %d chnid %d, not created \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

inline MI_S32 MI_ISP_CHECK_SubDevChnCreate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (DevId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(203, "devId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= MI_ISP_MAX_CHN_NUM || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(210, "dev %d chnid %d, not created \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_DevChnCreateOutputPortSupport(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (DevId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(225, "devId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= MI_ISP_MAX_CHN_NUM || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(232, "dev %d chnid %d, not created \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (portId >= E_MI_ISP_OUTPUTPOR_MAXNUM)
    {
        DBG_ERR(239, "dev %d chnid %d, port %d no support \n", DevId, ChnId, portId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

inline MI_S32 MI_ISP_CHECK_DevAttr(MI_ISP_DEV devId, MI_ISP_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;

    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(255, "devId %d, no support \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (!(pstDevAttr->u32DevStitchMask & (1 << devId)))
    {
        CamOsPrintf("dev%d, stitchmask %d err use equal devid \n", devId, pstDevAttr->u32DevStitchMask);
        pstDevAttr->u32DevStitchMask = 1 << devId;
    }

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    if (pstDevRes->bCreate == TRUE)
    {
        if (pstDevRes->mainDevId != devId)
        {
            DBG_ERR(272, "Dev %d, main dev id %u error\n", pstDevRes->mainDevId);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        }
        else
        {
            CamOsPrintf("MI_ISP Dev%d have Create\n", devId);
            s32Ret = MI_ERR_ISP_EXIST;
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_ChnAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_ChannelAttr_t *pstChAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (devId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[devId].bCreate != TRUE || g_stIspModRes.stDevRes[devId].mainDevId != devId)
    {
        DBG_ERR(292, "devId %d, no create \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (chnId >= MI_ISP_MAX_CHN_NUM)
    {
        DBG_ERR(299, "dev %d chnid %d, no support \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (g_stIspModRes.stDevRes[devId].pstChnRes[chnId] && g_stIspModRes.stDevRes[devId].pstChnRes[chnId]->bCreate == TRUE)
    {
        DBG_WRN(306, "Dev %d, chn %d, have create \n", devId, chnId);
        return MI_ERR_ISP_EXIST;
    }

    return s32Ret;
}

inline MI_S32 MI_ISP_CHECK_DestroyDev(MI_ISP_DEV devId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;

    if (devId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[devId].bCreate != TRUE || g_stIspModRes.stDevRes[devId].mainDevId != devId)
    {
        DBG_ERR(322, "devId %d, no create \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    if (pstDevRes->u8CreateChnlNum)
    {
        DBG_WRN(330, "devId %d, still have channel not destroy, can not destroy device \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_AllOutputUnbind(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_PassId_e ePassId = E_MI_ISP_PRE_PASSID;
    MI_ISP_PORT portId = 0;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = &pstChnRes->stIspPrePassRes.stPassCommonRes;

    for (portId = 0; portId < E_MI_ISP_OUTPUTPOR_MAXNUM; portId++)
    {
        if (pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.eModId > E_MI_MODULE_ID_IVE
            && pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.eModId < E_MI_MODULE_ID_MAX)
        {
            DBG_ERR(355, "Dev %d, chn %d, pass %d, output %d still bind(%d-%d-%d-%d), destroy fail \n", pstChnRes->devId, pstChnRes->chnId,
                    ePassId, portId, pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.eModId,
                    pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.u32DevId,
                    pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.u32ChnId,
                    pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.u32PortId);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_ModuleOutputParamValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_BOOL bRet = TRUE;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnRes->eLastPass);

    if (!MI_ISP_PLATFORM_SupportOutputCEMode(pstPassCommonRes, portId, pstOutPortParam->eCompressMode))
    {
        DBG_ERR(379, "dev %d, chn %d, port %d, CompressMode %d invaild\n", pstChnRes->devId, pstChnRes->chnId, portId, pstOutPortParam->eCompressMode);
        bRet = FALSE;
    }

    if (!MI_ISP_PLATFORM_SupportOutputPixel(pstPassCommonRes, portId, pstOutPortParam->ePixelFormat))
    {
        DBG_ERR(386, "dev %d, chn %d, port %d, outputpixel %d \n", pstChnRes->devId, pstChnRes->chnId, portId, pstOutPortParam->ePixelFormat);
        bRet = FALSE;
    }

    if (!MI_ISP_PLATFORM_OutputCERelayOnPixel(pstOutPortParam->eCompressMode, pstOutPortParam->ePixelFormat))
    {
        DBG_ERR(393, "dev %d, chn %d, port %d  CompressMode %d outputpixel %d invaild\n", pstChnRes->devId, pstChnRes->chnId, portId,
                pstOutPortParam->eCompressMode, pstOutPortParam->ePixelFormat);
        bRet = FALSE;
    }

    if (pstOutPortParam->eBufLayout > E_MI_ISP_BUFFER_LAYOUT_MULTI_PLANE
        || (pstOutPortParam->eBufLayout == E_MI_ISP_BUFFER_LAYOUT_MULTI_PLANE
            && (portId != E_MI_ISP_OUTPUTPORT1 || pstChnRes->u32MultidevTotalPlanenum <= 1)))
    {
        DBG_ERR(404, "dev %d, chn %d, port %d  eBufLayout %d invaild\n", pstChnRes->devId, pstChnRes->chnId, portId, pstOutPortParam->eBufLayout);
        bRet = FALSE;
    }

    return bRet;
}

MI_S32 MI_ISP_CHECK_CustSegAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_CustSegAttr_t *pstCustSegAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(417, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    MI_ISP_CHECK_PARAM_MAX(422, pstCustSegAttr->eFrom, 0, E_MI_ISP_SEG_MAX);
    MI_ISP_CHECK_PARAM_MAX(423, pstCustSegAttr->eTo, 0, E_MI_ISP_SEG_MAX);
    MI_ISP_CHECK_PARAM_MAX(424, pstCustSegAttr->eMode, 0, E_MI_ISP_CUST_SEG_MODE_MAX);

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_InputBuffValid(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                   MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_ISP_PLATFORM_SupportInputPixel(pstPassCommonRes, pstInputBuffInfo->ePixelFormat))
    {
        DBG_ERR(436, "pass %d InputBuffpixel %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->ePixelFormat);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (!MI_ISP_PLATFORM_SupportInputCEMode(pstPassCommonRes, pstInputBuffInfo->eCompressMode))
    {
        DBG_ERR(443, "pass %d compress %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->eCompressMode);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (!MI_ISP_PLATFORM_InputCERelayOnPixel(pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat))
    {
        DBG_ERR(449, "pass %d compress %d pixel %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->eCompressMode,
                pstInputBuffInfo->ePixelFormat);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (!MI_ISP_PLATFORM_SupportPhylayoutType(pstPassCommonRes, pstInputBuffInfo->ePhylayoutType))
    {
        DBG_ERR(456, "pass %d phylayout %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->ePhylayoutType);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (!MI_ISP_PLATFORM_SupportCRC(pstPassCommonRes, pstInputBuffInfo->bCrcCheck))
    {
        DBG_ERR(462, "pass %d bcrc %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->bCrcCheck);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (pstInputBuffInfo->ePhylayoutType == REALTIME_FRAME_DATA
        && (pstInputBuffInfo->eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE || pstInputBuffInfo->bCrcCheck))
    {
        DBG_ERR(469, "pass %d compress %d CRC %d  realtime no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->eCompressMode,
                pstInputBuffInfo->bCrcCheck);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (pstInputBuffInfo->ePhylayoutType == NORMAL_FRAME_DATA)
    {
        pstInputBuffInfo->stBufferRect.u16X = MI_ISP_ALIGN_UP(pstInputBuffInfo->stBufferRect.u16X, 2);
        pstInputBuffInfo->stBufferRect.u16Y = MI_ISP_ALIGN_UP(pstInputBuffInfo->stBufferRect.u16Y, 2);
        pstInputBuffInfo->stBufferRect.u16Width =
            MI_ISP_ALIGN_DOWN(pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stInputWinAlign.u16Width);
        pstInputBuffInfo->stBufferRect.u16Height =
            MI_ISP_ALIGN_DOWN(pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->stInputWinAlign.u16Height);

        if (pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE
            && (pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0] % pstInputBuffInfo->u16InputStrideAlign))
        {
            MI_SYS_FrameBufExtraConfig_t stFrameBufExtConfig;

            memset(&stFrameBufExtConfig, 0, sizeof(stFrameBufExtConfig));
            stFrameBufExtConfig.u16BufHAlignment = pstInputBuffInfo->u16InputStrideAlign;
            stFrameBufExtConfig.u16BufVAlignment = 2;
            stFrameBufExtConfig.u16BufChromaAlignment = 1;
            mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, pstPassCommonRes->chnId, pstPassCommonRes->ePassId, 0, &stFrameBufExtConfig);
            DBG_WRN(496, "dev%d, chn %d ,compress %d input pixel %d, not align %d, set align \n", pstDevRes->devId, pstPassCommonRes->chnId,
                    pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->u16InputStrideAlign);
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_CropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstBuffSize)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstCropRect->u16Width == 0 || pstCropRect->u16Height == 0)
    {
        pstCropRect->u16X = 0;
        pstCropRect->u16Y = 0;
        pstCropRect->u16Width = pstBuffSize->u16Width;
        pstCropRect->u16Height = pstBuffSize->u16Height;
    }

    if (pstCropRect->u16X + pstCropRect->u16Width > pstBuffSize->u16Width)
    {
        DBG_WRN(519, "Crop x %d, width %d > src width %d \n", pstCropRect->u16X, pstCropRect->u16Width, pstBuffSize->u16Width);
        pstCropRect->u16X = 0;
        pstCropRect->u16Width = pstBuffSize->u16Width;
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (pstCropRect->u16Y + pstCropRect->u16Height > pstBuffSize->u16Height)
    {
        DBG_WRN(530, "Crop y %d, height %d > src height %d \n", pstCropRect->u16Y, pstCropRect->u16Height, pstBuffSize->u16Height);
        pstCropRect->u16Y = 0;
        pstCropRect->u16Height = pstBuffSize->u16Height;
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    return s32Ret;
}

inline MI_BOOL MI_ISP_CHECK_Y2BChange(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bY2bChange = FALSE;
    MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo = &pstPassCommonRes->stInputPortRes[0].stInputBuffInfo;
    MI_SYS_PixelFormat_e ePixelFormat = pstInputBuffInfo->ePixelFormat;

    if (MI_ISP_PLATFORM_SupportY2B(pstPassCommonRes, ePixelFormat))
    {
        if (pstSubChnRes->bDiEnable != pstSubChnRes->stMhalIspInputCfg.tRdmaY2bCfg.bDiEnable
            || pstSubChnRes->stIspChnParam.bY2bEnable != pstSubChnRes->stMhalIspInputCfg.tRdmaY2bCfg.bY2bEnable)
        {
            bY2bChange = TRUE;
        }
    }
    else
    {
        if (pstSubChnRes->stMhalIspInputCfg.tRdmaY2bCfg.bY2bEnable || pstSubChnRes->stMhalIspInputCfg.tRdmaY2bCfg.bDiEnable)
        {
            if (pstSubChnRes->stIspChnParam.bY2bEnable == TRUE)
            {
                DBG_WRN(566, "format %d not support yuv2bayer\n", ePixelFormat);
            }
            pstSubChnRes->stIspChnParam.bY2bEnable = FALSE;
            pstSubChnRes->bDiEnable = FALSE;
            bY2bChange = TRUE;
        }
    }

    return bY2bChange;
}

MI_BOOL MI_ISP_CHECK_ChnParamChange(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MHalVpeIspRotationType_e eMhalIspRotType)
{
    MI_BOOL bRet = FALSE;

    if (pstSubChnRes->stMhalIspRotCfg.enRotType != eMhalIspRotType
        || pstSubChnRes->stIspChnParam.eHDRType != (MI_ISP_HDRType_e)pstSubChnRes->stMhalIspInputCfg.eHDRMode
        || pstSubChnRes->stIspChnParam.e3DNRLevel != pstSubChnRes->stMhalIspInputCfg.u323DNRLevel)
    {
        bRet = TRUE;
    }

    return bRet;
}

MI_S32 MI_ISP_CHECK_ZoomInfoValid(MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstZoomInfo->pVirZoomTable == NULL || pstZoomInfo->u32EntryNum == 0 || pstZoomInfo->eZoomStatus <= E_MI_ISP_ZOOM_STATUS_INVALID
        || pstZoomInfo->eZoomStatus >= E_MI_ISP_ZOOM_STATUS_STOP)
    {
        s32Ret = MI_ERR_ISP_NOTREADY;
    }

    return s32Ret;
}

MI_BOOL MI_ISP_CHECK_InputAttrChanged(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassInputRes_t *pstInputPortRes,
                                      MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_BOOL bRet = FALSE;

    if (pstInputPortRes->stInputRect.u16Width + pstSubChnRes->stMhalIspInputCfg.u32RdmaHwStartOffsetX != pstSubChnRes->stMhalIspInputCfg.u32Width
        || pstInputPortRes->stInputRect.u16Height != pstSubChnRes->stMhalIspInputCfg.u32Height)
    {
        bRet = TRUE;
    }

    if (pstInputPortRes->eInputPixel != pstInputBuffInfo->ePixelFormat)
    {
        pstInputPortRes->eInputPixel = pstInputBuffInfo->ePixelFormat;
        bRet = TRUE;
    }

    return bRet;
}

MI_S32 MI_ISP_CHECK_OutputPortBindType(MI_ISP_IMPL_PassOutputRes_t *pstOutputRes, MI_U32 u32PortId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_FrameData_PhySignalType ePhylayoutType = pstOutputRes->stOutputBuffInfo.ePhylayoutType;

    switch (u32PortId)
    {
        case E_MI_ISP_OUTPUTPORT0_REALSCL:
            if (ePhylayoutType != REALTIME_FRAME_DATA)
            {
                DBG_ERR(652, "portId %d, only support realtimemode bind\n", u32PortId);
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            }
            break;
        case E_MI_ISP_OUTPUTPORT1:
            if (ePhylayoutType != NORMAL_FRAME_DATA)
            {
                DBG_ERR(660, "portId %d, only support framemode bind\n", u32PortId);
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            }
            break;
        case E_MI_ISP_OUTPUTPORT2_IR:
            if (ePhylayoutType != NORMAL_FRAME_DATA)
            {
                DBG_ERR(667, "portId %d, only support framemode bind\n", u32PortId);
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            }
            break;
        default:
            DBG_ERR(672, "CheckOutputPortBindType portId %d err\n", u32PortId);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_OutputBufferInfo(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32PortId = 0;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;
    MI_SYS_FrameData_PhySignalType eOnBindPhylayoutType = NORMAL_FRAME_DATA;

    for (u32PortId = 0; u32PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u32PortId++)
    {
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[u32PortId];
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            if (MI_ISP_CHECK_OutputPortBindType(pstOutputPortRes, u32PortId) != MI_SUCCESS)
            {
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }

            MI_ISP_TRANS_BindTypeToFrameType(pstOutputPortRes->stBindSetting.u32BindMode, &eOnBindPhylayoutType);
            if (pstOutputPortRes->stOutputBuffInfo.ePhylayoutType != eOnBindPhylayoutType)
            {
                DBG_WRN(702, "dev %d, chn %d, pass %d port %u eOnBindPhylayoutType %d, ePhylayoutType %d, FAIL\n", pstPassCommonRes->devId,
                        pstPassCommonRes->chnId, pstPassCommonRes->ePassId, u32PortId, eOnBindPhylayoutType,
                        pstOutputPortRes->stOutputBuffInfo.ePhylayoutType);
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }
        }
    }

    return s32Ret;
}

inline MI_BOOL MI_ISP_CHECK_IsMultiPlane(MI_U32 u32TotalPlanenum)
{
    MI_BOOL bIsMultiPlane = FALSE;

    if (u32TotalPlanenum > 1)
    {
        bIsMultiPlane = TRUE;
    }

    return bIsMultiPlane;
}

MI_BOOL MI_ISP_CHECK_IsWaitDoneIndex(MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes, MI_U32 u32PlaneIdx)
{
    MI_BOOL bWaitDone = FALSE;

    if (u32PlaneIdx < MI_ISP_MAX_PLANE_NUM && pstMainDevChnRes->stPlaneRes[u32PlaneIdx].bNeedWaitDone)
    {
        bWaitDone = TRUE;
    }

    return bWaitDone;
}

MI_BOOL MI_ISP_CHECK_InputModeChanged(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_BOOL bRet = FALSE;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[pstPassCommonRes->devId].pstChnRes[pstPassCommonRes->chnId];
    MI_ISP_IMPL_PassInputRes_t *pstInputRes = &pstPassCommonRes->stInputPortRes[0];
    MHalIspTopInputMode_e eCurInput = E_MHAL_ISP_INPUT_MODE_INVALID;

    MI_ISP_TRANS_GetMhalInputMode(pstChnRes->stCustSegAttr.eMode, pstInputRes->stBindSetting.u32BindMode, pstInputRes->eInputPixel, &eCurInput);
    if (pstSubChnRes->stMhalIspInputCfg.eInput != eCurInput)
    {
        bRet = TRUE;
    }

    return bRet;
}

#endif
