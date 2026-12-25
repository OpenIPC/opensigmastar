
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

#endif

MI_S32 MI_ISP_CHECK_ModuleOutputParamValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam);
static MI_S32 _MI_ISP_CHECK_ExposureTypeMaskRelyonFusionType(MI_ISP_HDRFusionType_e eHDRFusionType, MI_U16 u16HDRExposureTypeMask)
{
    switch (eHDRFusionType)
    {
        case E_MI_ISP_HDR_FUSION_TYPE_NONE:
            return u16HDRExposureTypeMask == 0 ? MI_SUCCESS : MI_ERR_ISP_ILLEGAL_PARAM;
        case E_MI_ISP_HDR_FUSION_TYPE_2TO1:
            return u16HDRExposureTypeMask >= 1 && u16HDRExposureTypeMask <= 6 ? MI_SUCCESS : MI_ERR_ISP_ILLEGAL_PARAM;
        case E_MI_ISP_HDR_FUSION_TYPE_3TO1:
            return u16HDRExposureTypeMask >= 1 && u16HDRExposureTypeMask <= 7 ? MI_SUCCESS : MI_ERR_ISP_ILLEGAL_PARAM;
        default:
            return MI_ERR_ISP_ILLEGAL_PARAM;
    }
}

static MI_S32 _MI_ISP_CHECK_Y2BValid(MI_BOOL bY2bEnable)
{
    if (bY2bEnable)
    {
        DBG_ERR(30, "y2b not support \n");
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_CHECK_RotateValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_SYS_Rotate_e eRot, MI_BOOL bY2bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ISP_CHECK_PARAM_MAX(40, eRot, 0, E_MI_SYS_ROTATE_NUM);
    if (eRot != E_MI_SYS_ROTATE_NONE)
    {
        MI_ISP_IMPL_PassId_e         ePassId = E_MI_ISP_PRE_PASSID;
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;

        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_ROT, pstChnRes, &ePassId);
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        if (!MI_ISP_PLATFORM_SupportRot(pstChnRes, pstPassCommonRes, bY2bEnable))
        {
            DBG_ERR(51, "chn %d, rot %d not support \n", pstChnRes->chnId, eRot);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        }
        if (!MI_ISP_PLATFORM_SupportRotType(eRot))
        {
            DBG_ERR(56, "chn %d, rot %d not support \n", pstChnRes->chnId, eRot);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    return s32Ret;
}

static MI_S32 _MI_ISP_CHECK_FlipValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_BOOL bFlip)
{
    MI_ISP_CHECK_PARAM_MAX(67, bFlip, 0, 2);
    if (bFlip)
    {
        MI_ISP_IMPL_PassId_e         ePassId = E_MI_ISP_PRE_PASSID;
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;

        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_FLIP, pstChnRes, &ePassId);
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        if (!MI_ISP_PLATFORM_SupportFlip(pstChnRes, pstPassCommonRes))
        {
            DBG_ERR(78, "chn %d, bFlip %d not support \n", pstChnRes->chnId, bFlip);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_CHECK_HDRValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_HDRType_e eHDRType, MI_ISP_HDRFusionType_e eHDRFusionType,
                              MI_U16 u16HDRExposureTypeMask)
{
    MI_S32                       s32Ret  = MI_SUCCESS;
    MI_ISP_IMPL_PassId_e         ePassId = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;

    MI_ISP_CHECK_PARAM_MAX(114, eHDRType, 0, E_MI_ISP_HDR_TYPE_MAX);
    MI_ISP_CHECK_PARAM_MAX(115, eHDRFusionType, 0, E_MI_ISP_HDR_FUSION_TYPE_MAX);
    MI_ISP_CHECK_PARAM_MAX(116, u16HDRExposureTypeMask, 0, 8);
    if (eHDRType == E_MI_ISP_HDR_TYPE_OFF)
    {
        if (eHDRFusionType != E_MI_ISP_HDR_FUSION_TYPE_NONE || u16HDRExposureTypeMask != 0)
        {
            DBG_ERR(124, "chn %d, eHDRType disable,HDRFusionType %d, HDRExposureTypeMask %d,must be 0 \n", pstChnRes->chnId, eHDRType,
                    eHDRFusionType, u16HDRExposureTypeMask);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
        return MI_SUCCESS;
    }

    MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_HDR, pstChnRes, &ePassId);
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    if (!MI_ISP_PLATFORM_SupportHdr(pstPassCommonRes, eHDRType))
    {
        DBG_ERR(138, "chn %d, eHDRType %d not support \n", pstChnRes->chnId, eHDRType);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!MI_ISP_PLATFORM_SupportHDRFusionType(eHDRFusionType))
    {
        DBG_ERR(144, "chn %d, eHDRFusionType %d not support \n", pstChnRes->chnId, eHDRFusionType);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!MI_ISP_PLATFORM_SupportHDRExposureType(u16HDRExposureTypeMask))
    {
        DBG_ERR(150, "chn %d, HDRExposureTypeMask %d not support \n", pstChnRes->chnId, u16HDRExposureTypeMask);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_CHECK_ExposureTypeMaskRelyonFusionType(eHDRFusionType, u16HDRExposureTypeMask) != MI_SUCCESS)
    {
        DBG_ERR(156, "chn %d, eHDRFusionType %d,HDRExposureTypeMask %d not support \n", pstChnRes->chnId, eHDRFusionType,
                u16HDRExposureTypeMask);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    return s32Ret;
}

static MI_S32 _MI_ISP_CHECK_MirrorValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_BOOL bMirror)
{
    MI_ISP_CHECK_PARAM_MAX(190, bMirror, 0, 2);
    if (bMirror)
    {
        MI_ISP_IMPL_PassId_e         ePassId = E_MI_ISP_PRE_PASSID;
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;

        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_MIRROR, pstChnRes, &ePassId);
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        if (!MI_ISP_PLATFORM_SupportMirror(pstPassCommonRes))
        {
            DBG_ERR(201, "chn %d, bMirror %d not support \n", pstChnRes->chnId, bMirror);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_CHECK_3DnrValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_3DNR_Level_e e3DNRLevel, MI_BOOL bY2bEnable)
{
    MI_ISP_CHECK_PARAM_MAX(168, e3DNRLevel, 0, E_MI_ISP_3DNR_LEVEL_NUM);
    if (e3DNRLevel != E_MI_ISP_3DNR_LEVEL_OFF)
    {
        MI_ISP_IMPL_PassId_e         ePassId = E_MI_ISP_PRE_PASSID;
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;

        MI_ISP_TRANS_FuncToPassId(E_MI_ISP_FUNC_3DNR, pstChnRes, &ePassId);
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
        if (!MI_ISP_PLATFORM_Support3DNR(pstPassCommonRes, &e3DNRLevel, bY2bEnable))
        {
            DBG_ERR(179, "chn %d, e3DNRLevel %d not support \n", pstChnRes->chnId, e3DNRLevel);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_ISP_CHECK_ChnParamValid(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_ChnParam_t *pstChnParam)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId];

    if (_MI_ISP_CHECK_Y2BValid(pstChnParam->bY2bEnable) != MI_SUCCESS)
    {
        DBG_ERR(216, "dev %d, chn %d, bY2bEnable %d invaild\n", DevId, ChnId, pstChnParam->bY2bEnable);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_CHECK_RotateValid(pstChnRes, pstChnParam->eRot, pstChnParam->bY2bEnable) != MI_SUCCESS)
    {
        DBG_ERR(222, "dev %d, chn %d, rot %d bY2bEnable %d invaild\n", DevId, ChnId, pstChnParam->eRot, pstChnParam->bY2bEnable);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_CHECK_HDRValid(pstChnRes, pstChnParam->eHDRType, pstChnParam->eHDRFusionType, pstChnParam->u16HDRExposureMask) != MI_SUCCESS)
    {
        DBG_ERR(230, "dev %d, chn %d, hdr %d HDRFusionType %d, HDRExposureMask %d, invaild\n", DevId, ChnId, pstChnParam->eHDRType,
                pstChnParam->eHDRFusionType, pstChnParam->u16HDRExposureMask);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_CHECK_3DnrValid(pstChnRes, pstChnParam->e3DNRLevel, pstChnParam->bY2bEnable) != MI_SUCCESS)
    {
        DBG_ERR(236, "dev %d, chn %d, 3dnr %d bY2bEnable %d invaildn", DevId, ChnId, pstChnParam->e3DNRLevel, pstChnParam->bY2bEnable);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_CHECK_MirrorValid(pstChnRes, pstChnParam->bMirror) != MI_SUCCESS)
    {
        DBG_ERR(242, "dev %d, chn %d, mirror %d flip %d invaild\n", DevId, ChnId, pstChnParam->bMirror, pstChnParam->bFlip);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (_MI_ISP_CHECK_FlipValid(pstChnRes, pstChnParam->bFlip) != MI_SUCCESS)
    {
        DBG_ERR(249, "dev %d, chn %d, mirror %d flip %d invaild\n", DevId, ChnId, pstChnParam->bMirror, pstChnParam->bFlip);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!MI_ISP_PLATFORM_RotFlipRelyOn3Dnr(pstChnParam->eRot, pstChnParam->bFlip, pstChnParam->e3DNRLevel))
    {
        DBG_ERR(256, "Dev%d chn %d chnparam dependency not satisfied  \n", DevId, ChnId);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    return s32Ret;
}

MI_S32 MI_ISP_CHECK_DevChnCreate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (DevId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[DevId].bCreate != TRUE || g_stIspModRes.stDevRes[DevId].mainDevId != DevId)
    {
        DBG_ERR(268, "devId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= MI_ISP_MAX_CHN_NUM || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(275, "dev %d chnid %d, not created \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_SubDevChnCreate(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (DevId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(290, "devId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= MI_ISP_MAX_CHN_NUM || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(297, "dev %d chnid %d, not created \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_DevChnCreateOutputPortSupport(MI_ISP_DEV DevId, MI_ISP_CHANNEL ChnId, MI_ISP_PORT portId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (DevId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[DevId].bCreate != TRUE)
    {
        DBG_ERR(312, "devId %d, no create \n", DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (ChnId >= MI_ISP_MAX_CHN_NUM || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId] == NULL
        || g_stIspModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate != TRUE)
    {
        DBG_ERR(319, "dev %d chnid %d, not created \n", DevId, ChnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (portId >= MI_ISP_MAX_PORT_NUM)
    {
        DBG_ERR(326, "dev %d chnid %d, port %d no support \n", DevId, ChnId, portId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_DevAttr(MI_ISP_DEV devId, MI_ISP_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;

    if (devId >= MI_ISP_MAX_DEVICE_NUM)
    {
        DBG_ERR(342, "devId %d, no support \n", devId);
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
            DBG_ERR(359, "Dev %d, main dev id %u error\n", devId, pstDevRes->mainDevId);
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
        DBG_ERR(379, "devId %d, no create \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (chnId >= MI_ISP_MAX_CHN_NUM)
    {
        DBG_ERR(386, "dev %d chnid %d, no support \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    if (g_stIspModRes.stDevRes[devId].pstChnRes[chnId] && g_stIspModRes.stDevRes[devId].pstChnRes[chnId]->bCreate == TRUE)
    {
        DBG_WRN(393, "Dev %d, chn %d, have create \n", devId, chnId);
        return MI_ERR_ISP_EXIST;
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_DestroyDev(MI_ISP_DEV devId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;

    if (devId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[devId].bCreate != TRUE || g_stIspModRes.stDevRes[devId].mainDevId != devId)
    {
        DBG_ERR(409, "devId %d, no create \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    pstDevRes = &g_stIspModRes.stDevRes[devId];
    if (pstDevRes->u8CreateChnlNum)
    {
        DBG_WRN(417, "devId %d, still have channel not destroy, can not destroy device \n", devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_AllOutputUnbind(MI_ISP_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_PassId_e ePassId = E_MI_ISP_PRE_PASSID;
    MI_ISP_PORT portId = 0;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);

    for (portId = 0; portId < MI_ISP_MAX_PORT_NUM; portId++)
    {
        if (pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.eModId > E_MI_MODULE_ID_IVE
            && pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.eModId < E_MI_MODULE_ID_MAX)
        {
            DBG_ERR(442, "Dev %d, chn %d, pass %d, output %d still bind(%d-%d-%d-%d), destroy fail \n", pstChnRes->devId, pstChnRes->chnId,
                    ePassId, portId, pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.eModId,
                    pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.u8DevId,
                    pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.u16ChnId,
                    pstPassCommonRes->stOutputPortRes[portId].stBindModeInfo.u8PortId);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_CHECK_CustSegAttr(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_CustSegAttr_t *pstCustSegAttr)
{
    if (MI_ISP_CHECK_DevChnCreate(devId, chnId) != MI_SUCCESS)
    {
        DBG_ERR(512, "Dev %d, chn %d, not create \n", devId, chnId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    MI_ISP_CHECK_PARAM_MAX(517, pstCustSegAttr->eFrom, 0, E_MI_ISP_SEG_MAX);
    MI_ISP_CHECK_PARAM_MAX(518, pstCustSegAttr->eTo, 0, E_MI_ISP_SEG_MAX);
    MI_ISP_CHECK_PARAM_MAX(519, pstCustSegAttr->eMode, 0, E_MI_ISP_CUST_SEG_MODE_MAX);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_CHECK_InputBuffValid(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                   MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_ISP_PLATFORM_SupportInputPixel(pstPassCommonRes, pstInputBuffInfo->ePixelFormat))
    {
        DBG_ERR(531, "pass %d InputBuffpixel %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->ePixelFormat);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!MI_ISP_PLATFORM_SupportInputCEMode(pstPassCommonRes, pstInputBuffInfo->eCompressMode))
    {
        DBG_ERR(538, "pass %d compress %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->eCompressMode);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!MI_ISP_PLATFORM_InputCERelayOnPixel(pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat))
    {
        DBG_ERR(544, "pass %d compress %d pixel %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->eCompressMode,
                pstInputBuffInfo->ePixelFormat);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!MI_ISP_PLATFORM_SupportPhylayoutType(pstPassCommonRes, pstInputBuffInfo->ePhylayoutType))
    {
        DBG_ERR(551, "pass %d phylayout %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->ePhylayoutType);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (!MI_ISP_PLATFORM_SupportCRC(pstPassCommonRes, pstInputBuffInfo->bCrcCheck))
    {
        DBG_ERR(557, "pass %d bcrc %d no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->bCrcCheck);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (pstInputBuffInfo->ePhylayoutType == REALTIME_FRAME_DATA
        && (pstInputBuffInfo->eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE || pstInputBuffInfo->bCrcCheck))
    {
        DBG_ERR(564, "pass %d compress %d CRC %d  realtime no suppot\n", pstPassCommonRes->ePassId, pstInputBuffInfo->eCompressMode,
                pstInputBuffInfo->bCrcCheck);
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }
    if (pstInputBuffInfo->ePhylayoutType == NORMAL_FRAME_DATA)
    {
        pstInputBuffInfo->stBufferRect.u16X = MI_ISP_ALIGN_UP(pstInputBuffInfo->stBufferRect.u16X, 2);
        pstInputBuffInfo->stBufferRect.u16Y = MI_ISP_ALIGN_UP(pstInputBuffInfo->stBufferRect.u16Y, 2);
        pstInputBuffInfo->stBufferRect.u16Width =
            pstInputBuffInfo->stBufferRect.u16Width / pstInputBuffInfo->stInputWinAlign.u16Width * pstInputBuffInfo->stInputWinAlign.u16Width;
        pstInputBuffInfo->stBufferRect.u16Height =
            pstInputBuffInfo->stBufferRect.u16Height / pstInputBuffInfo->stInputWinAlign.u16Height * pstInputBuffInfo->stInputWinAlign.u16Height;
        if (pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE
            && pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0] % pstInputBuffInfo->u16InputStrideAlign)
        {
            MI_SYS_FrameBufExtraConfig_t stFrameBufExtConfig;

            CamOsMemset(&stFrameBufExtConfig, 0, sizeof(stFrameBufExtConfig));
            stFrameBufExtConfig.u16BufHAlignment      = pstInputBuffInfo->u16InputStrideAlign;
            stFrameBufExtConfig.u16BufVAlignment      = 2;
            stFrameBufExtConfig.u16BufChromaAlignment = 1;
            g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, pstPassCommonRes->chnId, pstPassCommonRes->ePassId, 0,
                                                                 &stFrameBufExtConfig);
            DBG_WRN(591, "dev%d, chn %d ,compress %d input pixel %d, not align %d, set align \n", pstDevRes->devId, pstPassCommonRes->chnId,
                    pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->u16InputStrideAlign);
        }
    }
    return s32Ret;
}

MI_S32 MI_ISP_CHECK_InputSizeValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_SYS_WindowRect_t *pstRect      = &pstPassCommonRes->stInputPortRes[0].stOrgInputRect;
    MI_SYS_PixelFormat_e ePixelFormat = pstPassCommonRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat;
    MI_U16               u16MaxWidth  = pstRect->u16Width;
    MI_U16               u16MinWidth  = pstRect->u16Width;
    MI_U16               u16MaxHeight = pstRect->u16Height;
    MI_U16               u16MinHeight = pstRect->u16Height;

    MI_ISP_PLATFORM_GetInputMinWidth(ePixelFormat, &u16MinWidth, pstChnRes->stSubChnRes[0].stOrgIspChnParam.bY2bEnable);
    MI_ISP_PLATFORM_GetInputMinHeight(ePixelFormat, &u16MinHeight, pstChnRes->stSubChnRes[0].stOrgIspChnParam.bY2bEnable);
    MI_ISP_PLATFORM_GetInputMaxWidth(&u16MaxWidth);
    MI_ISP_PLATFORM_GetInputMaxHeight(&pstChnRes->stSubChnRes[0].stOrgIspChnParam, &u16MaxHeight);
    if (pstRect->u16Width < u16MinWidth || pstRect->u16Height < u16MinHeight || pstRect->u16Width > u16MaxWidth
        || pstRect->u16Height > u16MaxHeight)
    {
        DBG_ERR(620, "isp pixel %d,input size (%u,%u) must be larger than (%u,%u), and smaller than (%u, %u) \n", ePixelFormat,
                pstRect->u16Width, pstRect->u16Height, u16MinWidth, u16MinHeight, u16MaxWidth, u16MaxHeight);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

MI_S32 MI_ISP_CHECK_OutputSizeValid(MI_ISP_OutPortParam_t *pstOutPortParam)
{
    if (pstOutPortParam->stCropRect.u16Width < 16 || pstOutPortParam->stCropRect.u16Height < 16)
    {
        DBG_WRN(637, "dest w/h(%u,%u) must larger than (%u,%u)\n", pstOutPortParam->stCropRect.u16Width, pstOutPortParam->stCropRect.u16Height,
                16, 16);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

MI_S32 MI_ISP_CHECK_ModuleOutputParamValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_OutPortParam_t *pstOutPortParam)
{
    MI_BOOL                      bRet             = TRUE;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnRes->eLastPass);

    if (!MI_ISP_PLATFORM_SupportOutputCEMode(pstPassCommonRes, portId, pstOutPortParam->eCompressMode))
    {
        DBG_ERR(466, "dev %d, chn %d, port %d, CompressMode %d invaild\n", pstChnRes->devId, pstChnRes->chnId, portId,
                pstOutPortParam->eCompressMode);
        bRet = FALSE;
    }
    if (!MI_ISP_PLATFORM_SupportOutputPixel(pstPassCommonRes, portId, pstOutPortParam->ePixelFormat))
    {
        DBG_ERR(473, "dev %d, chn %d, port %d, outputpixel %d \n", pstChnRes->devId, pstChnRes->chnId, portId, pstOutPortParam->ePixelFormat);
        bRet = FALSE;
    }
    if (!MI_ISP_PLATFORM_OutputCERelayOnPixel(pstOutPortParam->eCompressMode, pstOutPortParam->ePixelFormat))
    {
        DBG_ERR(480, "dev %d, chn %d, port %d  CompressMode %d outputpixel %d invaild\n", pstChnRes->devId, pstChnRes->chnId, portId,
                pstOutPortParam->eCompressMode, pstOutPortParam->ePixelFormat);
        bRet = FALSE;
    }
    if (pstOutPortParam->stCropRect.u16Width && pstOutPortParam->stCropRect.u16Height && MI_ISP_CHECK_OutputSizeValid(pstOutPortParam) != MI_SUCCESS)
    {
        DBG_ERR(488, "dev %d, chn %d, port %d  size (%u, %u) invaild\n", pstChnRes->devId, pstChnRes->chnId, portId,
                pstOutPortParam->stCropRect.u16Width, pstOutPortParam->stCropRect.u16Height);
        bRet = FALSE;
    }
    if (pstOutPortParam->eBufLayout > E_MI_ISP_BUFFER_LAYOUT_MULTI_PLANE
        || (pstOutPortParam->eBufLayout == E_MI_ISP_BUFFER_LAYOUT_MULTI_PLANE
            && (portId != E_MI_ISP_OUTPUTPORT1 || pstChnRes->u32MultidevTotalPlanenum <= 1)))
    {
        DBG_ERR(499, "dev %d, chn %d, port %d  eBufLayout %d invaild\n", pstChnRes->devId, pstChnRes->chnId, portId, pstOutPortParam->eBufLayout);
        bRet = FALSE;
    }
    return bRet;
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
        DBG_WRN(660, "Crop x %d, width %d > src width %d \n", pstCropRect->u16X, pstCropRect->u16Width, pstBuffSize->u16Width);
        pstCropRect->u16X = 0;
        pstCropRect->u16Width = pstBuffSize->u16Width;
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    if (pstCropRect->u16Y + pstCropRect->u16Height > pstBuffSize->u16Height)
    {
        DBG_WRN(671, "Crop y %d, height %d > src height %d \n", pstCropRect->u16Y, pstCropRect->u16Height, pstBuffSize->u16Height);
        pstCropRect->u16Y = 0;
        pstCropRect->u16Height = pstBuffSize->u16Height;
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_BOOL MI_ISP_CHECK_Y2BChange(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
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
                DBG_WRN(707, "format %d not support yuv2bayer\n", ePixelFormat);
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
    if (pstSubChnRes->stMhalIspRotCfg.enRotType != eMhalIspRotType
        || pstSubChnRes->stIspChnParam.eHDRType != (MI_ISP_HDRType_e)pstSubChnRes->stMhalIspInputCfg.stHdrCfg.eHDRMode
        || pstSubChnRes->stIspChnParam.e3DNRLevel != pstSubChnRes->stMhalIspInputCfg.u323DNRLevel
        || pstSubChnRes->stIspChnParam.bLdcEnable != pstSubChnRes->bLdcEnable)
    {
        DBG_KMSG(730, "chn%d isp Rot org/cur(%d,%d), hdrtype (%d,%d), 3dnrlevel(%d,%d), ldcEnable(%d,%d)\n", pstSubChnRes->u32MhalChnId,
                 pstSubChnRes->stMhalIspRotCfg.enRotType, eMhalIspRotType, pstSubChnRes->stMhalIspInputCfg.stHdrCfg.eHDRMode,
                 pstSubChnRes->stIspChnParam.eHDRType, pstSubChnRes->stMhalIspInputCfg.u323DNRLevel, pstSubChnRes->stIspChnParam.e3DNRLevel,
                 pstSubChnRes->bLdcEnable, pstSubChnRes->stIspChnParam.bLdcEnable);
        return TRUE;
    }
    return FALSE;
}

MI_S32 MI_ISP_CHECK_ZoomInfoValid(MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo)
{
    if (pstZoomInfo->pVirZoomTable == NULL || pstZoomInfo->u32EntryNum == 0 || pstZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_START)
    {
        return MI_ERR_ISP_NOTREADY;
    }
    return MI_SUCCESS;
}

MI_BOOL MI_ISP_CHECK_InputAttrChanged(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassInputRes_t *pstInputPortRes,
                                      MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_BOOL bRet = FALSE;

    if (pstInputPortRes->stInputRect.u16Width + pstSubChnRes->stMhalIspInputCfg.u32RdmaHwStartOffsetX != pstSubChnRes->stMhalIspInputCfg.u32Width
        || pstInputPortRes->stInputRect.u16Height != pstSubChnRes->stMhalIspInputCfg.u32Height)
    {
        DBG_KMSG(764, "channel %d input size change,src(%dx%d) org size(%d, %d), cur size(%d, %d) \n", pstSubChnRes->u32MhalChnId,
                 pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stBufferRect.u16Height, pstSubChnRes->stMhalIspInputCfg.u32Width,
                 pstSubChnRes->stMhalIspInputCfg.u32Height, pstInputPortRes->stInputRect.u16Width, pstInputPortRes->stInputRect.u16Height);
        bRet = TRUE;
    }
    if (pstInputPortRes->eInputPixel != pstInputBuffInfo->ePixelFormat)
    {
        DBG_KMSG(775, "channel %d input org pixel %d cur pixel %d \n", pstSubChnRes->u32MhalChnId, pstInputPortRes->eInputPixel,
                 pstInputBuffInfo->ePixelFormat);
        pstInputPortRes->eInputPixel = pstInputBuffInfo->ePixelFormat;
        bRet                         = TRUE;
    }
    return bRet;
}

MI_S32 MI_ISP_CHECK_OutputPortBindType(MI_ISP_IMPL_PassOutputRes_t *pstOutputRes, MI_U8 u8PortId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (u8PortId)
    {
        case E_MI_ISP_OUTPUTPORT0_REALSCL:
        case E_MI_ISP_OUTPUTPORT3_REALLDC:
            if (pstOutputRes->stOutputBuffInfo.ePhylayoutType != REALTIME_FRAME_DATA)
            {
                DBG_ERR(798, "portId %d, only support realtimemode bind\n", u8PortId);
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            }
            break;
        case E_MI_ISP_OUTPUTPORT1:
            if (pstOutputRes->stOutputBuffInfo.ePhylayoutType != NORMAL_FRAME_DATA
                && pstOutputRes->stOutputBuffInfo.ePhylayoutType != AUTOSYNC_FRAME_DATA)
            {
                DBG_ERR(806, "portId %d, only support framemode/autosyncmode bind\n", u8PortId);
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            }
            break;
        case E_MI_ISP_OUTPUTPORT2_IR:
            if (pstOutputRes->stOutputBuffInfo.ePhylayoutType != NORMAL_FRAME_DATA)
            {
                DBG_ERR(813, "portId %d, only support framemode bind\n", u8PortId);
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            }
            break;
        default:
            DBG_ERR(818, "CheckOutputPortBindType portId %d err\n", u8PortId);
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

    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[u32PortId];
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            if (MI_ISP_CHECK_OutputPortBindType(pstOutputPortRes, u32PortId) != MI_SUCCESS)
            {
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }

            MI_ISP_TRANS_BindTypeToFrameType(pstOutputPortRes->stBindSetting.u16BindMode, &eOnBindPhylayoutType);
            if (pstOutputPortRes->stOutputBuffInfo.ePhylayoutType != eOnBindPhylayoutType)
            {
                DBG_WRN(848, "dev %d, chn %d, pass %d port %u eOnBindPhylayoutType %d, ePhylayoutType %d, FAIL\n", pstPassCommonRes->devId,
                        pstPassCommonRes->chnId, pstPassCommonRes->ePassId, u32PortId, eOnBindPhylayoutType,
                        pstOutputPortRes->stOutputBuffInfo.ePhylayoutType);
                return MI_ERR_ISP_ILLEGAL_PARAM;
            }
        }
    }

    return s32Ret;
}

MI_BOOL MI_ISP_CHECK_IsMultiPlane(MI_U32 u32TotalPlanenum)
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
    MI_ISP_IMPL_ChnRes_t *      pstChnRes   = g_stIspModRes.stDevRes[pstPassCommonRes->devId].pstChnRes[pstPassCommonRes->chnId];
    MI_ISP_IMPL_PassInputRes_t *pstInputRes = &pstPassCommonRes->stInputPortRes[0];
    MHalIspTopInputMode_e       eCurInput   = E_MHAL_ISP_INPUT_MODE_INVALID;

    MI_ISP_TRANS_GetMhalInputMode(pstChnRes->stCustSegAttr.eMode, pstInputRes->stBindSetting.u16BindMode, pstInputRes->eInputPixel, &eCurInput);
    if (pstSubChnRes->stMhalIspInputCfg.eInput != eCurInput)
    {
        DBG_INFO(902, "Isp subchn %d,devchn(%d %d),curInputparam(%d,%d,%d),change Inputmode(%d->%d), need recreate chn\n",
                 pstSubChnRes->u32SubChnId, pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstChnRes->stCustSegAttr.eMode,
                 pstInputRes->stBindSetting.u16BindMode, pstInputRes->eInputPixel, pstSubChnRes->stMhalIspInputCfg.eInput, eCurInput);
        return TRUE;
    }
    return FALSE;
}

MI_BOOL MI_ISP_CHECK_SensorPadIsValid(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes,
                                      MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_BOOL bRet          = FALSE;
    MI_U8   u8SensorPadId = 0xff;

    if (pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId != E_MI_MODULE_ID_VIF || pstChnRes->stIspChnAttr.u32SensorBindId == 0)
    {
        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x1, 921, "isp not bind vif; modId:%d\n",
                   pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId);
        pstSubChnRes->eSensorBindId = E_MHAL_VPE_SENSOR_INVALID;
        return TRUE;
    }
    if (MI_ISP_DRVCFG_GetSensorId(pstChnRes, pstSubChnRes, pstPassCommonRes, pstInputBuffInfo, &u8SensorPadId) != MI_SUCCESS)
    {
        return FALSE;
    }
    if (pstChnRes->stIspChnAttr.u32SensorBindId & (1 << u8SensorPadId))
    {
        pstSubChnRes->eSensorBindId = E_MHAL_VPE_SENSOR0 + u8SensorPadId;
        bRet                        = TRUE;
    }
    DBG_KMSG(947, "eWdma %d, u8SensorPadId: %d, SensorbindId: %d\n", pstSubChnRes->eWdmaId, u8SensorPadId, pstSubChnRes->eSensorBindId);
    return bRet;
}

