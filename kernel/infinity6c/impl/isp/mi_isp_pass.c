#ifdef MI_ISP_IMPL_C

#define MI_ISP_PASS_FLOW_DBG(line, ePassId) MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, line, "Pass %d flow \n", ePassId)

#define MI_ISP_PASS_CHECK_NULL(line, ptr, ret)          \
    do                                                  \
    {                                                   \
        if ((ptr) == NULL)                              \
        {                                               \
            DBG_ERR(line, "null pointer err\n");        \
            return ret;                                 \
        }                                               \
    } while (0)

#define MI_ISP_PASS_BUGON(line, cond)              \
    do                                             \
    {                                              \
        if (cond)                                  \
        {                                          \
            CamOsPrintf("[%d] BUGON!\n", line);    \
            BUG();                                 \
        }                                          \
    } while (0)

static inline MI_S32 _MI_ISP_PASS_CheckWorkingAtomOverRange(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_S32                     u32AtomTask      = 0;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_BOOL                    bOver            = FALSE;
    MI_ISP_IMPL_DevRes_t *     pstDevRes        = &g_stIspModRes.stDevRes[pstPassCommonRes->devId];

    if (g_bMultiCamMode)
    {
        u32AtomTask = CamOsAtomicRead(&pstDevRes->stDevAtom);
        if (u32AtomTask > pstPassCommonRes->u8InitAtomValue)
        {
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 40, "u32AtomTask = %d, Init %d, rewind\n", u32AtomTask,
                       pstPassCommonRes->u8InitAtomValue);
            bOver = TRUE;
        }
    }
    else
    {
        u32AtomTask = CamOsAtomicRead(&pstPassCommonRes->stAtomTask);
        if (u32AtomTask > pstPassCommonRes->u8InitAtomValue)
        {
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 50, "u32AtomTask = %d, Init %d, rewind\n", u32AtomTask,
                       pstPassCommonRes->u8InitAtomValue);
            bOver = TRUE;
        }
    }

    return bOver;
}

static inline MI_S32 _MI_ISP_PASS_GetInRdmaCropYCShift(MI_ISP_IMPL_PassInputRes_t *pstInputPortRes,
                                                       MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_BOOL bFbcMode           = pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT;
    MI_U8   u8StartXoffsetAlign = 0;
    MI_U32  u32PixelBit        = 8;
    MI_U16  u16HWStartX = 0, u16SWStartX = 0, u32TotalXOffset = 0;
    MI_U32  u32YShift = 0, u32CShift = 0;

    MI_ISP_TRANS_PixelToBit(pstInputBuffInfo->ePixelFormat, bFbcMode, &u8StartXoffsetAlign, &u32PixelBit);

    u32TotalXOffset = pstInputPortRes->stOrgInputRect.u16X + pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32PlaneXoffset;
    u16HWStartX     = u32TotalXOffset & 63;
    u16SWStartX     = u32TotalXOffset - u16HWStartX;
    u16HWStartX     = MI_ISP_ALIGN_DOWN(u16HWStartX, u8StartXoffsetAlign);

    u32YShift = pstInputPortRes->stOrgInputRect.u16Y * pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[0]
                + ((u16SWStartX * u32PixelBit) >> 3);

    pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32IspInYaddrShift = u32YShift;
    pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32IspInCaddrShift = u32CShift;
    pstSubChnRes->u16RdmaStartX                                                       = u16HWStartX;

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_PASS_StInputRectConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_PassInputRes_t *pstPassInputPortRes = &pstPassCommonRes->stInputPortRes[0];
    MI_ISP_IMPL_BuffInfo_t *    pstInputBuffInfo    = &pstPassInputPortRes->stInputBuffInfo;
    MI_ISP_IMPL_SubChnRes_t *   pstSubChnRes        = NULL;
    MI_S32                      s32Ret              = MI_SUCCESS;
    MI_U32                      u32PlaneIndex       = 0;

    if (!pstPassInputPortRes->bUserSetInputCrop)
    {
        pstPassInputPortRes->stOrgInputRect = pstInputBuffInfo->stBufferRect;
    }

    if (MI_ISP_PLATFORM_SupportInputCrop(pstPassCommonRes) == TRUE)
    {
        if (MI_ISP_CHECK_CropValid(&pstPassInputPortRes->stOrgInputRect, &pstInputBuffInfo->stBufferRect) != MI_SUCCESS)
        {
            DBG_WRN(120, "dev %d chn %d pass%d input crop invalid \n", pstChnRes->devId, pstChnRes->chnId, pstPassCommonRes->ePassId);
        }

        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            _MI_ISP_PASS_GetInRdmaCropYCShift(pstPassInputPortRes, pstInputBuffInfo, pstSubChnRes);
        }
    }
    else if (pstPassInputPortRes->bUserSetInputCrop == TRUE)
    {
        DBG_ERR(132, "dev %d chn %d pass%d set inputcrop(%d, %d, %d, %d), not support layouttype %d, compress %d \n", pstChnRes->devId,
                pstChnRes->chnId, pstPassCommonRes->ePassId, pstPassInputPortRes->stOrgInputRect.u16X,
                pstPassInputPortRes->stOrgInputRect.u16Y, pstPassInputPortRes->stOrgInputRect.u16Width,
                pstPassInputPortRes->stOrgInputRect.u16Height, pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eCompressMode);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_PASS_StOutputRectConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_PORT              portId         = 0;
    MI_SYS_WindowRect_t      stRotAfterSize = {0, 0, 0, 0};
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes   = &pstChnRes->stSubChnRes[0];
    MI_SYS_WindowRect_t *    pstInputRect   = &pstPassCommonRes->stInputPortRes[0].stOrgInputRect;
    MI_S32                   s32Ret         = MI_SUCCESS;

    if (pstSubChnRes->stOrgIspChnParam.eRot == E_MI_SYS_ROTATE_90 || pstSubChnRes->stOrgIspChnParam.eRot == E_MI_SYS_ROTATE_270)
    {
        stRotAfterSize.u16Width  = pstInputRect->u16Height;
        stRotAfterSize.u16Height = pstInputRect->u16Width;
    }
    else
    {
        stRotAfterSize.u16Width  = pstInputRect->u16Width;
        stRotAfterSize.u16Height = pstInputRect->u16Height;
    }

    for (portId = 0; portId < E_MI_ISP_OUTPUTPOR_MAXNUM; portId++)
    {
        MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        MI_SYS_WindowRect_t *        pstCropRect      = &pstOutputPortRes->stOrgOutPutParam.stCropRect;

        if (pstOutputPortRes->bEnable != TRUE)
        {
            continue;
        }

        if (portId == E_MI_ISP_OUTPUTPORT0_REALSCL)
        {
            if (pstCropRect->u16X != 0 || pstCropRect->u16Y != 0 || pstCropRect->u16Width != stRotAfterSize.u16Width
                || pstCropRect->u16Height != stRotAfterSize.u16Height)
            {
                DBG_WRN(178, "output port%d,set size(%d,%d,%d,%d), no support crop, adjust rect(%d,%d,%d,%d)\n", portId,
                        pstCropRect->u16X, pstCropRect->u16Y, pstCropRect->u16Width, pstCropRect->u16Height, 0, 0,
                        stRotAfterSize.u16Width, stRotAfterSize.u16Height);
                pstCropRect->u16X      = 0;
                pstCropRect->u16Y      = 0;
                pstCropRect->u16Width  = stRotAfterSize.u16Width;
                pstCropRect->u16Height = stRotAfterSize.u16Height;
            }
        }
        else if (portId == E_MI_ISP_OUTPUTPORT1)
        {
            MI_SYS_WindowSize_t stOutputAlign = {0, 0};

            if (!pstOutputPortRes->bUserSet)
            {
                pstCropRect->u16X      = 0;
                pstCropRect->u16Y      = 0;
                pstCropRect->u16Width  = stRotAfterSize.u16Width;
                pstCropRect->u16Height = stRotAfterSize.u16Height;
            }

            if (MI_ISP_CHECK_CropValid(pstCropRect, &stRotAfterSize) != MI_SUCCESS)
            {
                DBG_WRN(206, "chn %d pass%d port1 crop invalid \n", pstChnRes->chnId, pstPassCommonRes->ePassId);
            }

            MI_ISP_PLATFORM_GetOutputAlign(pstOutputPortRes->stOrgOutPutParam.ePixelFormat,
                                           pstOutputPortRes->stOrgOutPutParam.eCompressMode, &stOutputAlign);
            pstCropRect->u16Width  = MI_ISP_ALIGN_DOWN(pstCropRect->u16Width, stOutputAlign.u16Width);
            pstCropRect->u16Height = MI_ISP_ALIGN_DOWN(pstCropRect->u16Height, stOutputAlign.u16Height);
        }
        else
        {
            if (pstCropRect->u16X != 0 || pstCropRect->u16Y != 0 || pstCropRect->u16Width != stRotAfterSize.u16Width / 2
                || pstCropRect->u16Height != stRotAfterSize.u16Height / 2)
            {
                DBG_WRN(224,
                        "output port%d,set size(%d,%d,%d,%d), pixel %d, output w/h only support src 1/2, adjust rect(%d,%d,%d,%d)",
                        portId, pstCropRect->u16X, pstCropRect->u16Y, pstCropRect->u16Width, pstCropRect->u16Height,
                        pstOutputPortRes->stOrgOutPutParam.ePixelFormat, 0, 0, stRotAfterSize.u16Width / 2,
                        stRotAfterSize.u16Height / 2);
                pstCropRect->u16X      = 0;
                pstCropRect->u16Y      = 0;
                pstCropRect->u16Width  = stRotAfterSize.u16Width / 2;
                pstCropRect->u16Height = stRotAfterSize.u16Height / 2;
            }
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_PASS_CopySaveUserConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_PORT                  portId           = 0;
    MI_ISP_IMPL_SubChnRes_t *    pstSubChnRes     = NULL;
    MI_U32                       u32PlaneIndex    = 0;
    MI_ISP_IMPL_PassInputRes_t * pstInputPortRes  = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;

    if (pstChnRes->eFirstConfigPass == pstPassCommonRes->ePassId)
    {
        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            pstSubChnRes->stIspChnParam = pstSubChnRes->stOrgIspChnParam;
        }
    }

    pstInputPortRes              = &pstPassCommonRes->stInputPortRes[0];
    pstInputPortRes->stInputRect = pstInputPortRes->stOrgInputRect;

    for (portId = 0; portId < E_MI_ISP_OUTPUTPOR_MAXNUM; portId++)
    {
        pstOutputPortRes                = &pstPassCommonRes->stOutputPortRes[portId];
        pstOutputPortRes->stOutPutParam = pstOutputPortRes->stOrgOutPutParam;
        pstOutputPortRes->eIspBufLayout = pstOutputPortRes->eOrgIspBufLayout;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_PASS_OutPutBufferConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                     mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig)
{
    MI_ISP_PORT             portId = 0;
    MI_SYS_WindowRect_t     stDstSize;
    MI_ISP_IMPL_BufLayout_e eIspBufLayout = E_MI_ISP_BUF_LAYOUT_NORMAL;

    for (portId = 0; portId < E_MI_ISP_OUTPUTPOR_MAXNUM; portId++)
    {
        MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        MI_SYS_BufConf_t *           pstBufConf       = &pstBufConfig->astOutputPortPerfBufConfig[portId];

        if (pstOutputPortRes->bEnable == TRUE)
        {
            eIspBufLayout                                = pstOutputPortRes->eIspBufLayout;
            pstBufConf->u64TargetPts                     = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
            pstBufConf->bCrcCheck                        = pstOutputPortRes->stPortDebugInfo.bCrcCheck;
            pstBufConfig->bSupportInplaceProcess[portId] = FALSE;
            pstBufConfig->bNeedAllocOutputBuf[portId]    = TRUE;

            memset(&stDstSize, 0, sizeof(MI_SYS_WindowRect_t));
            MI_ISP_PASS_CalcOutputAllocSize(&pstOutputPortRes->stOutPutParam.stCropRect, &stDstSize, pstChnRes->u32MultidevTotalPlanenum,
                                            eIspBufLayout);

            switch (eIspBufLayout)
            {
                case E_MI_ISP_BUF_LAYOUT_NORMAL:
                case E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT:
                case E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM:
                    pstBufConf->eBufType                  = E_MI_SYS_BUFDATA_FRAME;
                    pstBufConf->stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                    pstBufConf->stFrameCfg.eFormat        = pstOutputPortRes->stOutPutParam.ePixelFormat;
                    pstBufConf->stFrameCfg.eCompressMode  = pstOutputPortRes->stOutPutParam.eCompressMode;
                    pstBufConf->stFrameCfg.u16Width       = stDstSize.u16Width;
                    pstBufConf->stFrameCfg.u16Height      = stDstSize.u16Height;
                    break;
                case E_MI_ISP_BUF_LAYOUT_MULTIPLANE:
                    pstBufConf->eBufType                                 = E_MI_SYS_BUFDATA_MULTIPLANE;
                    pstBufConf->stMultiPlaneCfg.u8SubPlaneNum            = pstChnRes->u32MultidevTotalPlanenum;
                    pstBufConf->stMultiPlaneCfg.stFrameCfg.eFormat       = pstOutputPortRes->stOutPutParam.ePixelFormat;
                    pstBufConf->stMultiPlaneCfg.stFrameCfg.eCompressMode = pstOutputPortRes->stOutPutParam.eCompressMode;
                    pstBufConf->stMultiPlaneCfg.stFrameCfg.u16Width      = stDstSize.u16Width;
                    pstBufConf->stMultiPlaneCfg.stFrameCfg.u16Height     = stDstSize.u16Height;
                    break;
                default:
                    DBG_ERR(354, "eIspBufLayout %d not support\n", eIspBufLayout);
                    return MI_ERR_ISP_NOT_SUPPORT;
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_PASS_GetDiParam(MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    pstSubChnRes->bDiEnable =
        (pstInputBuffInfo->eFrameScanMode == E_MI_SYS_FRAME_SCAN_MODE_INTERLACE && pstSubChnRes->stOrgIspChnParam.bY2bEnable) ? TRUE
                                                                                                                              : FALSE;
    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_PASS_GetWdmaId(MI_U64 u64MetaInfo, MHalVpeBindWdmaID_e *peWdmaId)
{
    *peWdmaId = ((u64MetaInfo >> 48) & 0xff) + E_MHAL_VPE_BIND_WDMA0;
    if (g_bMultiCamMode)
    {
        *peWdmaId = E_MHAL_VPE_BIND_WDMA_INVALID;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_PASS_IsNeedIspInputCfg(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                    MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_S32                     s32Ret            = MI_SUCCESS;
    MI_BOOL                    bChnParamChange   = FALSE;
    MI_BOOL                    bInputChanged     = FALSE;
    MHalVpeIspRotationType_e   eMhalIspRotType   = E_MHAL_ISP_ROTATION_Off;
    MI_BOOL                    bHWOffsetChanged  = pstSubChnRes->stMhalIspInputCfg.u32RdmaHwStartOffsetX != pstSubChnRes->u16RdmaStartX;
    MI_BOOL                    bY2bEnableChanged = FALSE;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo  = &pstPassCommonRes->stPassDbgInfo;
    MI_BOOL                    bDmaFbcEnable     = FALSE;

    if (pstPassDebugInfo->u64HalInputCfgCnt != 0 && MI_ISP_CHECK_InputModeChanged(pstPassCommonRes, pstSubChnRes) == TRUE)
    {
        DBG_ERR(403, "pass %d, FinishTaskCnt %d,InputModeChanged ,need recreate chn\n", pstPassCommonRes->ePassId,
                pstPassDebugInfo->u64FinishTaskCnt);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

    MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stOrgIspChnParam, &eMhalIspRotType);
    pstSubChnRes->eCompressMode = pstInputBuffInfo->eCompressMode;
    bDmaFbcEnable               = pstSubChnRes->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT;
    _MI_ISP_PASS_GetWdmaId(pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo, &pstSubChnRes->eWdmaId);

    bY2bEnableChanged = MI_ISP_CHECK_Y2BChange(pstSubChnRes, pstPassCommonRes);
    bChnParamChange   = MI_ISP_CHECK_ChnParamChange(pstSubChnRes, eMhalIspRotType);
    bInputChanged     = MI_ISP_CHECK_InputAttrChanged(pstSubChnRes, &pstPassCommonRes->stInputPortRes[0], pstInputBuffInfo);
    MI_ISP_DRVCFG_GetSensorMaxFps(pstSubChnRes->eSensorBindId, &pstSubChnRes->u32MaxFps);

    if (bInputChanged || bChnParamChange || bY2bEnableChanged || bHWOffsetChanged
        || pstSubChnRes->eWdmaId != pstSubChnRes->stMhalIspInputCfg.eBindWdma
        || bDmaFbcEnable != pstSubChnRes->stMhalIspInputCfg.u32DmaFbcEnable
        || pstSubChnRes->u32MaxFps != pstSubChnRes->stMhalIspRotCfg.u32MaxFps)
    {
        if (!pstSubChnRes->bHwReset && CamOsAtomicRead(&pstPassCommonRes->stAtomTask) != 0)
        {
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 450,
                       "dev %d chn %d pass %d MHalVpeIspInputConfig but atom !=0 drop input, layouttype %d\n",
                       pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstPassCommonRes->ePassId,
                       pstInputBuffInfo->ePhylayoutType);
            s32Ret = MI_ERR_ISP_BUSY;
            goto EXIT;
        }

        pstSubChnRes->bNeedIspInputCfg = TRUE;
        if (eMhalIspRotType != E_MHAL_ISP_ROTATION_Off && pstPassCommonRes->u32NeedDropFrameCnt == 0)
        {
            pstPassCommonRes->u32NeedDropFrameCnt = 1;
        }
    }

EXIT:
    return s32Ret;
}

static inline MI_S32 _MI_ISP_PASS_IsNeedForceAckChange(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;
    MI_S32                   s32Ret        = MI_SUCCESS;
    MI_BOOL                  bAckEnable    = FALSE;
    MI_U32                   u32PlaneIndex = 0;

    if (pstPassCommonRes->ePassId == pstChnRes->eFirstConfigPass)
    {
        bAckEnable =
            pstPassCommonRes->stOutputPortRes[E_MI_ISP_OUTPUTPORT0_REALSCL].stBindModeInfo.eModId != E_MI_MODULE_ID_SCL ? TRUE : FALSE;

        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            pstSubChnRes->bAckEnable = bAckEnable;
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_ISP_PASS_GetNextZoomIndex(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_U32 u32CurIndex, MI_U32 *pu32NextIndex)
{
    MI_ISP_ZoomAttr_t *     pstZoomAttr = &pstChnRes->stZoomInfo.stZoomAttr;
    MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo = &pstChnRes->stZoomInfo;

    if (pstZoomInfo->eZoomMode == E_MI_ISP_PORT_ZOOM_INCREASE_MODE)
    {
        if (pstZoomInfo->u32CurZoomIndex < pstZoomAttr->u32ToEntryIndex)
        {
            *pu32NextIndex = u32CurIndex < pstZoomAttr->u32ToEntryIndex ? u32CurIndex + 1 : u32CurIndex;
        }
    }
    else if (pstZoomInfo->eZoomMode == E_MI_ISP_PORT_ZOOM_DECLINE_MODE)
    {
        if (pstZoomInfo->u32CurZoomIndex > pstZoomAttr->u32ToEntryIndex)
        {
            *pu32NextIndex = u32CurIndex > pstZoomAttr->u32ToEntryIndex ? u32CurIndex - 1 : u32CurIndex;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_PASS_SetChnSmoothZoom(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                   mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_ISP_IMPL_ZoomInfo_t *   pstZoomInfo      = &pstChnRes->stZoomInfo;
    MI_U32                     u32Index         = pstZoomInfo->u32CurZoomIndex;
    MI_U32                     u32NextIndex     = pstZoomInfo->u32NextZoomIndex;
    MHalVpeSensorID_e          eSnrPadId        = pstChnRes->stSubChnRes[0].eSensorBindId;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_IMPL_BuffInfo_t *   pstInputBuffInfo = &pstPassCommonRes->stInputPortRes[0].stInputBuffInfo;
    MI_S32                     s32Ret           = MI_SUCCESS;

    if (pstZoomInfo->bStartFirst == TRUE)
    {
        MI_U32 u32FromIndex   = pstZoomInfo->stZoomAttr.u32FromEntryIndex;
        MI_U32 u32CurSensorId = 0;

        if (pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId == E_MI_MODULE_ID_VIF)
        {
            MI_ISP_DRVCFG_GetSwitchSensorId(eSnrPadId, pstPassCommonRes->stInputPortRes[0].stBindModeInfo.u32DevId, &u32CurSensorId);
            if (pstZoomInfo->pVirZoomTable[u32FromIndex].u8ZoomSensorId != u32CurSensorId)
            {
                pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR;
                pstChnRes->bStart        = FALSE;
            }
        }
        u32NextIndex             = u32FromIndex;
        pstZoomInfo->bStartFirst = FALSE;
    }

    if (pstZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR)
    {
        MI_ISP_ZoomEntry_t *pstZoomEntry = NULL;

        u32Index = u32NextIndex;
        if (pstZoomInfo->eZoomMode == E_MI_ISP_PORT_ZOOM_DIRECT_MODE)
        {
            u32NextIndex = pstZoomInfo->stZoomAttr.u32FromEntryIndex;
        }
        else
        {
            _MI_ISP_PASS_GetNextZoomIndex(pstChnRes, u32Index, &u32NextIndex);
        }

        pstZoomEntry = &pstZoomInfo->pVirZoomTable[u32Index];
        if (pstInputBuffInfo->stBufferRect.u16Width != pstZoomEntry->stSensorRes.u16Width
            || pstInputBuffInfo->stBufferRect.u16Height != pstZoomEntry->stSensorRes.u16Height
            || pstInputBuffInfo->ePixelFormat != pstZoomEntry->eSensorPixFormat)
        {
            DBG_WRN(571, "real buff(%d x %d) pixel=%d != user set (%d x %d) pixel=%d Drop!!!\n", pstInputBuffInfo->stBufferRect.u16Width,
                    pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->ePixelFormat, pstZoomEntry->stSensorRes.u16Width,
                    pstZoomEntry->stSensorRes.u16Height, pstZoomEntry->eSensorPixFormat);
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            goto EXIT;
        }

        if (u32Index < pstZoomInfo->u32EntryNum)
        {
            pstZoomInfo->stZoomCropWin = pstZoomEntry->stCropWin;
            pstChnRes->bStart          = TRUE;

            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 584, "curindex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32Index,
                       pstZoomInfo->pVirZoomTable[u32Index].stCropWin.u16X, pstZoomInfo->pVirZoomTable[u32Index].stCropWin.u16Y,
                       pstZoomInfo->pVirZoomTable[u32Index].stCropWin.u16Width, pstZoomInfo->pVirZoomTable[u32Index].stCropWin.u16Height,
                       pstZoomInfo->pVirZoomTable[u32Index].u8ZoomSensorId);
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 591, "u32NextIndex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32NextIndex,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16X, pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Y,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Width,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Height,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].u8ZoomSensorId);

            if (pstZoomInfo->pVirZoomTable[u32Index].u8ZoomSensorId != pstZoomInfo->pVirZoomTable[u32NextIndex].u8ZoomSensorId)
            {
                pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR;
            }
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 604, "ZOOM status %d \n", pstZoomInfo->eZoomStatus);
        }
        else
        {
            DBG_ERR(608, "zoom index %d over range entry num %d \n", u32Index, pstZoomInfo->u32EntryNum);
        }
    }

    if (pstZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR)
    {
        pstZoomInfo->u16ZoomChangeSnrTaskFence = pstInputTask->u16TaskFence;
        pstChnRes->bStart                      = FALSE;
    }

    pstZoomInfo->u32CurZoomIndex  = u32Index;
    pstZoomInfo->u32NextZoomIndex = u32NextIndex;

EXIT:
    return s32Ret;
}

static inline MI_S32 _MI_ISP_PASS_SetSwitchSensor(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                  MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ZoomInfo_t *   pstZoomInfo      = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;

    if (pstZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR
        && pstOutputTask->u16TaskFence >= pstZoomInfo->u16ZoomChangeSnrTaskFence && CamOsAtomicRead(&pstPassCommonRes->stAtomTask) == 1)
    {
        MI_U8                u8ZoomSensorId   = pstZoomInfo->pVirZoomTable[pstZoomInfo->u32NextZoomIndex].u8ZoomSensorId;
        MI_SYS_PixelFormat_e eSensorPixFormat = pstZoomInfo->pVirZoomTable[pstZoomInfo->u32NextZoomIndex].eSensorPixFormat;
        MI_SYS_WindowSize_t  stSensorRes      = pstZoomInfo->pVirZoomTable[pstZoomInfo->u32NextZoomIndex].stSensorRes;
        MHalVpeSensorID_e    eSensorBindId    = pstChnRes->stSubChnRes[0].eSensorBindId;
        MI_U32               u32BindVifDev    = 0;

        if (pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId != E_MI_MODULE_ID_VIF)
        {
            DBG_ERR(644, "zoom switch sensor, input bind moduleid %d, not vif, cannot do switch sensor id \n");
        }
        else
        {
            pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_CHANGING_SNR;
            u32BindVifDev            = pstPassCommonRes->stInputPortRes[0].stBindModeInfo.u32DevId;
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 651, "sensor bind %d vifdev %d u8SensorId %d, sensormask %d\n", eSensorBindId,
                       u32BindVifDev, u8ZoomSensorId, pstChnRes->stIspChnAttr.u32SensorBindId);
            MI_ISP_DRVCFG_SwitchSensor(eSensorBindId, u32BindVifDev, u8ZoomSensorId, eSensorPixFormat, stSensorRes);
            MI_ISP_PASS_SetEnqueueMsg(pstChnRes->devId, pstChnRes->chnId, pstChnRes->eFirstConfigPass, FALSE);
        }
        pstChnRes->bStart = TRUE;
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_PASS_SetZoomSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_ChnRes_t *pstChnRes,
                                                     MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo       = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_BuffInfo_t *pstOutputBuffInfo = NULL;
    MI_U32                  u32PortId         = 0;

    for (u32PortId = 0; u32PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u32PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            pstOutputBuffInfo = &pstPassCommonRes->stOutputPortRes[u32PortId].stOutputBuffInfo;

            pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64SidebandMsg =
                (MI_U64)(pstZoomInfo->stZoomCropWin.u16X & 0x1fff) | (MI_U64)(pstZoomInfo->stZoomCropWin.u16Y & 0xfff) << 13
                | (MI_U64)(pstZoomInfo->stZoomCropWin.u16Width & 0x1fff) << 25
                | (MI_U64)(pstZoomInfo->stZoomCropWin.u16Height & 0xfff) << 38
                | (MI_U64)(pstOutputBuffInfo->ePixelFormat & 0xff) << 50 | (MI_U64)1 << 61;
            pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64SidebandMsg |= (MI_U64)1 << 60;

            if (pstZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_CHANGING_SNR && pstPassCommonRes->u32NeedDropFrameCnt == 0)
            {
                pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_START;
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_PASS_SetRootIsFrameSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_ChnRes_t *pstChnRes,
                                                            MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_PassInputRes_t *pstPassInputPortRes = &pstPassCommonRes->stInputPortRes[0];
    MI_U32                      u32PortId           = 0;
    MI_BOOL                     bFrame              = TRUE;

    for (u32PortId = 0; u32PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u32PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId]
            && (pstPassInputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
                || pstChnRes->stSubChnRes[0].stIspChnParam.eRot != E_MI_SYS_ROTATE_NONE
                || pstChnRes->stSubChnRes[0].stIspChnParam.bFlip == TRUE))
        {
            pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64SidebandMsg = (MI_U64)bFrame | 0xA000000000000000ULL;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_PASS_CopyInputToOutputBufferInfo(mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                              mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u8PortId = 0;

    for (u8PortId = 0; u8PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop          = pstInputTask->pastInputPortBufInfo[0]->bDrop;
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_ISP_PASS_SetOutputTaskDropFlag(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8 u8PortId = 0;

    for (u8PortId = 0; u8PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            if (pstPassCommonRes->u32NeedDropFrameCnt)
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = TRUE;
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_BOOL _MI_ISP_PASS_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    MI_U32 u32Diff = 0;

    if (u16ReadFence >= u16SwFence)
    {
        u32Diff = u16ReadFence - u16SwFence;
    }
    else
    {
        u32Diff = 0x10000 - u16SwFence + u16ReadFence;
    }

    return u32Diff > 0x7fff ? FALSE : TRUE;
}

static MI_BOOL _MI_ISP_PASS_IsFrameDone(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U16 u16TaskFence, void *pTaskDrvPrivData,
                                        MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bDone        = FALSE;
    MI_U16  u16ReadFence = 0;

    if (pstMHALCMDQ)
    {
        u16ReadFence = MI_ISP_DRVCFG_ReadFence(pstMHALCMDQ);
        if (_MI_ISP_PASS_CheckFenceDone(u16ReadFence, u16TaskFence))
        {
            bDone = TRUE;
        }
    }
    else
    {
        if (pstDevRes->stIspIsrAttr.u32FrameDoneCnt > (MI_U32)pTaskDrvPrivData)
        {
            bDone = TRUE;
        }
        else
        {
            bDone = FALSE;
        }
    }

    MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 8, 797, "taskfence %d, task IsrNum %d, readfence %d, isp isrcnt %d \n",
               u16TaskFence, (MI_U32)pTaskDrvPrivData, u16ReadFence, pstDevRes->stIspIsrAttr.u32FrameDoneCnt);

    return bDone;
}

static inline MI_S32 _MI_ISP_PASS_NeedDropOutputBuff(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_DevRes_t *pstDevRes,
                                                     MI_ISP_IMPL_PassId_e ePassId)
{
    MI_ISP_PORT                  u32PortId        = 0;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u32ChnId];
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);

    for (u32PortId = 0; u32PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u32PortId++)
    {
        MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[u32PortId];

        if (pstOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            MI_SYS_WindowSize_t            stFrameSize    = {0, 0};
            MI_SYS_FrameData_PhySignalType ePhylayoutType = NORMAL_FRAME_DATA;
            MI_SYS_PixelFormat_e           ePixelFormat   = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;

            MI_ISP_TRANS_FrameInfo(pstOutputTask->pastOutputPortBufInfo[u32PortId], &stFrameSize, &ePhylayoutType, &ePixelFormat);

            if (ePhylayoutType == NORMAL_FRAME_DATA)
            {
                MI_U32                  u32AllocBuffWidth = 0, u32AllocBuffHeight = 0;
                MI_ISP_IMPL_BufLayout_e eIspBufLayout = pstOutputPortRes->eIspBufLayout;

                if (eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
                {
                    MI_U32 u32OverlapSize = 0;

                    MI_ISP_TRANS_OverlapToOffset(pstChnRes->eOverlap, &u32OverlapSize);
                    u32AllocBuffWidth = (pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width - u32OverlapSize)
                                        * pstChnRes->u32MultidevTotalPlanenum;
                    u32AllocBuffHeight = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height;
                }
                else if (eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
                {
                    u32AllocBuffWidth  = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width;
                    u32AllocBuffHeight = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height * pstChnRes->u32MultidevTotalPlanenum;
                }
                else
                {
                    u32AllocBuffWidth  = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width;
                    u32AllocBuffHeight = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height;
                }

                if (pstOutputPortRes->bEnable == FALSE)
                {
                    pstOutputTask->bRewindOutputPortBuf[u32PortId] = TRUE;
                    DBG_WRN(854, "Dev %d, chn %d output port %d,enabel %d,drop fifo frame\n", pstDevRes->devId, pstChnRes->chnId,
                            u32PortId, pstOutputPortRes->bEnable);
                }
                else if (u32AllocBuffWidth && u32AllocBuffHeight
                         && (u32AllocBuffWidth != stFrameSize.u16Width || u32AllocBuffHeight != stFrameSize.u16Height
                             || pstOutputPortRes->stOrgOutPutParam.ePixelFormat != ePixelFormat))
                {
                    pstOutputTask->bRewindOutputPortBuf[u32PortId] = TRUE;
                    DBG_WRN(866,
                            "Dev %d, chn %d output port %d, cur user config(%d,%d,%d),bufferinfo(%d,%d,%d),drop fifo frame\n",
                            pstDevRes->devId, pstChnRes->chnId, u32PortId, pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width,
                            pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height, pstOutputPortRes->stOrgOutPutParam.ePixelFormat,
                            stFrameSize.u16Width, stFrameSize.u16Height, ePixelFormat);
                    DBG_WRN(875, "u32AllocBuffWidth %u, u32AllocBuffHeight %u, TotalPlanenum %u\n", u32AllocBuffWidth, u32AllocBuffHeight,
                            pstChnRes->u32MultidevTotalPlanenum);
                }
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_BOOL _MI_ISP_PASS_NeedDropTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u32ChnId];
    MI_BOOL               bNeedDrop = FALSE;
    MI_U8                 u8PortId  = 0;

    if (pstChnRes->stCustSegAttr.eMode == E_MI_ISP_CUST_SEG_MODE_NONE)
    {
        if (pstMHALCMDQ)
        {
            MI_U8  u8NodeId     = 0;
            MI_U16 u16TaskFence = pstOutputTask->u16TaskFence;

            for (u8NodeId = 0; u8NodeId < 8; u8NodeId++)
            {
                if (pstDevRes->stIspDropFence[u8NodeId].bStatus == TRUE)
                {
                    if (u16TaskFence == pstDevRes->stIspDropFence[u8NodeId].u16DropFence
                        || u16TaskFence == pstDevRes->stIspDropFence[u8NodeId].u16DropFence + 1)
                    {
                        pstDevRes->stIspDropFence[u8NodeId].bStatus = FALSE;
                        bNeedDrop                                   = TRUE;
                    }
                    else if (u16TaskFence > pstDevRes->stIspDropFence[u8NodeId].u16DropFence)
                    {
                        DBG_WRN(914, "ISP DROP Fence %d missed, maybe picture is bad \n",
                                pstDevRes->stIspDropFence[u8NodeId].u16DropFence);
                        pstDevRes->stIspDropFence[u8NodeId].bStatus      = FALSE;
                        pstDevRes->stIspDropFence[u8NodeId].u16DropFence = 0;
                    }
                }
            }
        }
        else
        {
            if (pstDevRes->stIspIsrAttr.eIspIrqStatus & 2)
            {
                bNeedDrop = TRUE;
            }
        }
    }

    for (u8PortId = 0; u8PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] && pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop)
        {
            pstOutputTask->bRewindOutputPortBuf[u8PortId] = TRUE;
        }
    }

    if (pstChnRes->bStart == FALSE && pstChnRes->stZoomInfo.eZoomStatus != E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR)
    {
        bNeedDrop = TRUE;
    }

    return bNeedDrop;
}

static inline MI_BOOL _MI_ISP_PASS_HaveOutputBuffer(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                    MI_BOOL *pbAllFrameRateCtl)
{
    MI_ISP_PORT                portId           = 0;
    MI_BOOL                    bHaveBuffer      = FALSE;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;

    if (pstOutputTask == NULL)
    {
        MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 959, "output task %px \n", pstOutputTask);
        pstPassDebugInfo->u32EnqueOutTaskNullCnt++;
        return FALSE;
    }

    for (portId = 0; portId < E_MI_ISP_OUTPUTPOR_MAXNUM; portId++)
    {
        MI_ISP_IMPL_PassOutputRes_t *pstIspOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];

        if (pstOutputTask->pastOutputPortBufInfo[portId])
        {
            pstIspOutputPortRes->stPortDebugInfo.u64GetOutputBufferCnt++;
            bHaveBuffer = TRUE;
        }
        else if (pstIspOutputPortRes->bEnable == TRUE)
        {
            pstIspOutputPortRes->stPortDebugInfo.u64GetOutputBuffFailCnt++;
        }
    }

    return bHaveBuffer;
}

inline MI_S32 MI_ISP_PASS_Lock(MI_U32 devId, MI_U32 chnId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];

    if (chnId < MI_ISP_MAX_CHN_NUM)
    {
        CamOsRwsemDownRead(pstDevRes->pstIspChnnRwMutex[chnId]);
    }

    if (chnId >= MI_ISP_MAX_CHN_NUM || pstDevRes->pstChnRes[chnId] == NULL || pstDevRes->pstChnRes[chnId]->bCreate != TRUE)
    {
        DBG_WRN(1013, "dev %d chnid %d, no create \n", devId, chnId);
        if (chnId < MI_ISP_MAX_CHN_NUM)
        {
            CamOsRwsemUpRead(pstDevRes->pstIspChnnRwMutex[chnId]);
        }
        return MI_ERR_ISP_INVALID_CHNID;
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_ISP_PASS_UnLock(MI_U32 devId, MI_U32 chnId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];

    CamOsRwsemUpRead(pstDevRes->pstIspChnnRwMutex[chnId]);

    return MI_SUCCESS;
}

mi_sys_TaskPrepareRes_e MI_ISP_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                          mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_ISP_IMPL_PassId_e         ePassId            = E_MI_ISP_PRE_PASSID;
    mi_sys_TaskPrepareRes_e      ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    MI_ISP_IMPL_DevRes_t *       pstDevRes          = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr      = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes          = NULL;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo   = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes   = NULL;
    MI_ISP_IMPL_BuffInfo_t *     pstInputBuffInfo   = NULL;
    MI_U8                        u8IspSubChnId      = 0;

    MI_ISP_PASS_CHECK_NULL(1049, pstInputTask, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1050, pstBufConfig, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1051, pUsrData, MI_ERR_ISP_NULL_PTR);

    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_PASS_BUGON(1057, pstInputTask->s32PassId != E_MI_ISP_PRE_PASSID);
    MI_ISP_PASS_FLOW_DBG(1059, ePassId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstPassCommonRes = &pstChnRes->stIspPrePassRes.stPassCommonRes;
    pstInputBuffInfo = &pstPassCommonRes->stInputPortRes[0].stInputBuffInfo;
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stPrePareFuncDbg);

    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL || pstChnRes->bStart != TRUE)
    {
        MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 1074, "maxinputnum %d, inputbufinfo %px, status %d \n",
                   pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);
        goto DROP_EXIT;
    }

    if (_MI_ISP_PASS_CheckWorkingAtomOverRange(pstPassCommonRes))
    {
        if (g_bMultiCamMode)
        {
            DBG_WRN(1086, "chn %d atom over,drop\n", pstPassCommonRes->chnId);
            goto DROP_EXIT;
        }
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }

    if (MI_ISP_TRANS_SysInputTaskToCommonBufferInfo(pstChnRes, pstPassCommonRes, pstInputTask, pstInputBuffInfo) != MI_SUCCESS)
    {
        DBG_ERR(1099, "dev %d, chn %d, pass %d TransSysInputTaskToCommonBufferInfo FAIL\n", pstDevRes->devId, pstInputTask->u32ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    if (MI_ISP_CHECK_InputBuffValid(pstDevRes, pstPassCommonRes, pstInputBuffInfo) != MI_SUCCESS)
    {
        DBG_ERR(1107, "dev %d, chn %d, pass %d CheckInputBuffValid FAIL\n", pstDevRes->devId, pstInputTask->u32ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    for (u8IspSubChnId = 0; u8IspSubChnId < pstChnRes->u32TotalMultiChnNum; u8IspSubChnId++)
    {
        if (MI_ISP_CHECK_ChnParamValid(pstDevRes->devId, pstChnRes->chnId, &pstChnRes->stSubChnRes[u8IspSubChnId].stOrgIspChnParam)
            != MI_SUCCESS)
        {
            DBG_ERR(1121, "dev %d, chn %d, pass %d CheckInputBuffValid FAIL\n", pstDevRes->devId, pstInputTask->u32ChnId,
                    pstPassCommonRes->ePassId);
            goto DROP_EXIT;
        }
    }

    if (_MI_ISP_PASS_StInputRectConfig(pstChnRes, pstPassCommonRes) != MI_SUCCESS)
    {
        DBG_ERR(1130, "dev %d, chn %d, pass %d _MI_ISP_PASS_StInputRectConfig FAIL\n", pstDevRes->devId, pstInputTask->u32ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    _MI_ISP_PASS_StOutputRectConfig(pstChnRes, pstPassCommonRes);
    _MI_ISP_PASS_CopySaveUserConfig(pstChnRes, pstPassCommonRes);

    if (_MI_ISP_PASS_OutPutBufferConfig(pstChnRes, pstPassCommonRes, pstInputTask, pstBufConfig) != MI_SUCCESS)
    {
        DBG_ERR(1154, "dev %d, chn %d, pass %d _MI_ISP_PASS_OutPutBufferConfig FAIL\n", pstDevRes->devId, pstInputTask->u32ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    _MI_ISP_PASS_GetDiParam(pstInputBuffInfo, &pstChnRes->stSubChnRes[0]);

    if (pstChnRes->eFirstConfigPass == ePassId)
    {
        MI_U32                   u32PlaneIndex = 0;
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;

        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);

            if (_MI_ISP_PASS_IsNeedIspInputCfg(pstSubChnRes, pstPassCommonRes, pstInputBuffInfo) != MI_SUCCESS)
            {
                goto DROP_EXIT;
            }

            if (pstSubChnRes->bNeedIspInputCfg == TRUE && g_bMultiCamMode)
            {
                if (CamOsAtomicRead(&pstDevRes->stDevAtom) != 0)
                {
                    pstDevRes->bDualSnrDrop = TRUE;
                    DBG_WRN(1194, "DEV %d,chn %d, waiting devatom to 0,current devatom=%d\n", pstDevRes->devId, pstChnRes->chnId,
                            CamOsAtomicRead(&pstDevRes->stDevAtom));
                }
                else
                {
                    pstDevRes->bDualSnrDrop = FALSE;
                }
            }

            if (pstDevRes->bDualSnrDrop == TRUE)
            {
                DBG_WRN(1205, "dev %d, chn %d, pass %d bDualSnrDrop\n", pstDevRes->devId, pstInputTask->u32ChnId,
                        pstPassCommonRes->ePassId);
                goto DROP_EXIT;
            }
        }
    }

    if (pstChnRes->eLastPass == ePassId)
    {
        if (MI_ISP_CHECK_ZoomInfoValid(&pstChnRes->stZoomInfo) == MI_SUCCESS)
        {
            if (_MI_ISP_PASS_SetChnSmoothZoom(pstChnRes, pstPassCommonRes, pstInputTask) != MI_SUCCESS)
            {
                goto DROP_EXIT;
            }
        }
    }

    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
    goto EXIT;

DROP_EXIT:
    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;

EXIT:
    MI_ISP_DEBUG_PrepareInputTask(pstDevRes, pstPassCommonRes, pstInputTask, &ePrePareTaskStatus);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);
    return ePrePareTaskStatus;
}

mi_sys_TaskPrepareRes_e MI_ISP_PASS_OnPrepareOutputTaskMetaInfo(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                                mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskPrepareRes_e      eTaskPrepareRes  = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_PassInputRes_t * pstInputRes      = NULL;

    MI_ISP_PASS_CHECK_NULL(1254, pstInputTask, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1255, pUsrData, MI_ERR_ISP_NULL_PTR);

    ePassId       = pstInputTask->s32PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_PASS_FLOW_DBG(1261, ePassId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstInputRes      = &pstPassCommonRes->stInputPortRes[0];

    if (MI_ISP_DRVCFG_LdcPrepare(pstDevRes, pstInputRes, pstMHALCMDQ, pstInputTask, pstOutputTask) != MI_SUCCESS)
    {
        DBG_ERR(1272, "Dev %d, Chn %d, pass %d, mi_ldc_Prepare Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId);
        eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    if (MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo(pstChnRes, pstPassCommonRes, pstOutputTask) != MI_SUCCESS)
    {
        DBG_ERR(1279, "dev %d, chn %d, pass %d MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo FAIL\n", pstDevRes->devId,
                pstInputTask->u32ChnId, pstPassCommonRes->ePassId);
        eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    if (MI_ISP_CHECK_OutputBufferInfo(pstPassCommonRes, pstOutputTask) != MI_SUCCESS)
    {
        DBG_WRN(1287, "dev %d, chn %d, pass %d CheckOutputBuffInfo FAIL\n", pstDevRes->devId, pstInputTask->u32ChnId, ePassId);
        eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    _MI_ISP_PASS_IsNeedForceAckChange(pstChnRes, pstPassCommonRes);
    _MI_ISP_PASS_CopyInputToOutputBufferInfo(pstInputTask, pstOutputTask);
    _MI_ISP_PASS_SetOutputTaskDropFlag(pstPassCommonRes, pstOutputTask);

    if (pstChnRes->eFirstConfigPass == ePassId)
    {
        if (MI_ISP_CHECK_ZoomInfoValid(&pstChnRes->stZoomInfo) == MI_SUCCESS)
        {
            _MI_ISP_PASS_SetZoomSideBandMsg(pstOutputTask, pstChnRes, pstPassCommonRes);
        }
        else
        {
            _MI_ISP_PASS_SetRootIsFrameSideBandMsg(pstOutputTask, pstChnRes, pstPassCommonRes);
        }
    }

EXIT:
    MI_ISP_DEBUG_PrepareOutTaskMetaInfo(pstDevRes, pstPassCommonRes, pstOutputTask, &eTaskPrepareRes);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);
    return eTaskPrepareRes;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnEnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                   mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_BOOL                      bAllFrameRateCtl = FALSE;
    mi_sys_TaskStatus_e          eTaskStatus      = E_MI_SYS_TASK_DROP;
    MI_U8                        u8IspSubChnId    = 0;
    MI_U32                       u32PlaneIndex    = 0;
    MI_U32                       u32WaitDoneIndex = 0;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo = NULL;
    MI_ISP_IMPL_PassInputRes_t * pstInputRes      = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_BuffInfo_t *     pstInputBuffInfo = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;

    MI_ISP_PASS_CHECK_NULL(1346, pstInputTask, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1347, pUsrData, MI_ERR_ISP_NULL_PTR);

    ePassId       = pstInputTask->s32PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_PASS_FLOW_DBG(1353, ePassId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstInputRes      = &pstPassCommonRes->stInputPortRes[0];
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    pstInputBuffInfo = &pstInputRes->stInputBuffInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stEnqueFuncDbg);
    MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x80, 1366, "devid %d, chnid %d, enqueue time %llu, phyaddr %llu\n", pstDevRes->devId,
               pstInputTask->u32ChnId, pstPassDebugInfo->stEnqueFuncDbg.u64EnterTime,
               pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);

    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL
        || (pstChnRes->bStart != TRUE && ePassId == E_MI_ISP_USER_PASSID))
    {
        MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 1373, "maxValidinputNum %d, inputbufferinfo %px, chn bstart %d\n",
                   pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    pstDevRes->pstCmdQInf = pstMHALCMDQ;

    if (!_MI_ISP_PASS_HaveOutputBuffer(pstOutputTask, pstPassCommonRes, &bAllFrameRateCtl))
    {
        MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo = &pstChnRes->stZoomInfo;

        MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 1387, "Dev %d, Chn %d, pass %d, all output not get output buffer, drop \n",
                   pstChnRes->devId, pstChnRes->chnId, ePassId);
        eTaskStatus = E_MI_SYS_TASK_DROP;

        if (pstZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR)
        {
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 1404, "dev %u, chn %u, start %d, atom %u\n", pstChnRes->devId, pstChnRes->chnId,
                       pstChnRes->bStart, CamOsAtomicRead(&pstPassCommonRes->stAtomTask));
        }

        if (pstZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR && pstChnRes->bStart == FALSE)
        {
            pstChnRes->bStart = TRUE;
        }
        goto EXIT;
    }

    if (pstChnRes->eFirstConfigPass == ePassId)
    {
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;

        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);

            if (MI_ISP_DRVCFG_LdcProcess(pstDevRes, pstSubChnRes, pstInputRes, pstMHALCMDQ, pstInputTask, pstOutputTask) != MI_SUCCESS)
            {
                DBG_ERR(1432, "Dev %d, Chn %d, pass %d, subchn %d, mi_ldc_Process Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId,
                        u8IspSubChnId);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }

            if (pstSubChnRes->bNeedIspInputCfg == TRUE)
            {
                if (MI_ISP_DRVCFG_InputCfg(pstChnRes, pstSubChnRes, pstInputBuffInfo, pstInputRes) != MI_SUCCESS)
                {
                    DBG_ERR(1442, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_InputCfg Fail \n", pstChnRes->devId,
                            pstChnRes->chnId, ePassId, u8IspSubChnId);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }

                if (pstSubChnRes->stMhalIspRotCfg.enRotType != E_MHAL_ISP_ROTATION_Off && pstPassCommonRes->u32NeedDropFrameCnt == 0)
                {
                    pstPassCommonRes->u32NeedDropFrameCnt = 1;
                }

                pstSubChnRes->bNeedIspInputCfg = FALSE;
                pstSubChnRes->bHwReset         = FALSE;
                pstPassDebugInfo->u64HalInputCfgCnt++;
            }
        }
    }

    if (pstMHALCMDQ == NULL)
    {
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt;
    }

    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;

        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);

        if (pstChnRes->eFirstConfigPass == ePassId)
        {
            if (pstSubChnRes->stMhalIspInputCfg.bForceIspSclAckEnable != pstSubChnRes->bAckEnable)
            {
                if (MI_ISP_DRVCFG_SetAck(pstChnRes, pstSubChnRes, pstDevRes->pstCmdQInf) != MI_SUCCESS)
                {
                    DBG_ERR(1482, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetAck Fail \n", pstChnRes->devId, pstChnRes->chnId,
                            ePassId, u8IspSubChnId);
                }
            }

            if (MI_ISP_DRVCFG_NextFramePts(pstDevRes, pstInputTask, pstSubChnRes, pstMHALCMDQ) != MI_SUCCESS)
            {
                DBG_ERR(1490, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_NextFramePts Fail \n", pstChnRes->devId,
                        pstChnRes->chnId, ePassId, u8IspSubChnId);
            }
        }

        if (MI_ISP_DRVCFG_ProcessCfg(pstChnRes, pstSubChnRes, pstPassCommonRes, pstOutputTask, pstMHALCMDQ) != MI_SUCCESS)
        {
            DBG_ERR(1498, "Dev %d, Chn %d, pass %d, planeIdx %d, MI_ISP_DRVCFG_ProcessCfg Fail \n", pstChnRes->devId, pstChnRes->chnId,
                    ePassId, u32PlaneIndex);
            eTaskStatus = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }

        if (MI_ISP_CHECK_IsMultiPlane(pstChnRes->u32MultidevTotalPlanenum) && MI_ISP_CHECK_IsWaitDoneIndex(pstChnRes, u32PlaneIndex))
        {
            for (; u32WaitDoneIndex <= u32PlaneIndex; u32WaitDoneIndex++)
            {
                MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32WaitDoneIndex, &pstSubChnRes);

                if (MI_ISP_DRVCFG_WaitDone(pstDevRes, pstChnRes, pstSubChnRes, pstInputTask, pstPassCommonRes, pstMHALCMDQ)
                    != MI_SUCCESS)
                {
                    DBG_ERR(1516, "Dev %d, Chn %d, pass %d planeIdx %u,MI_ISP_DRVCFG_WaitDone Fail cmdq %px\n", pstChnRes->devId,
                            pstChnRes->chnId, ePassId, u32WaitDoneIndex, pstMHALCMDQ);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
            }
        }
    }

    if (pstInputTask->pastInputPortBufInfo[0] && pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME
        && pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
    {
        MI_ISP_PASS_SetEnqueueMsg(pstDevRes->devId, pstInputTask->u32ChnId, ePassId, TRUE);
    }

    eTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    if (eTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        CamOsAtomicIncReturn(&pstPassCommonRes->stAtomTask);
        CamOsAtomicIncReturn(&pstDevRes->stDevAtom);
    }

    MI_ISP_DEBUG_EnqueTask(pstDevRes, pstPassCommonRes, &eTaskStatus);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);
    return eTaskStatus;
}

MI_S32 MI_ISP_PASS_OnBarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                      mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_S32                       s32Ret           = MI_SUCCESS;

    MI_ISP_PASS_CHECK_NULL(1561, pUsrData, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1562, pstInputTask, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_BUGON(1565, pstInputTask->s32PassId != E_MI_ISP_PRE_PASSID);

    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_PASS_FLOW_DBG(1569, ePassId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstPassCommonRes = &pstChnRes->stIspPrePassRes.stPassCommonRes;
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stBarierFuncDbg);

    if (!MI_ISP_CHECK_IsMultiPlane(pstChnRes->u32MultidevTotalPlanenum))
    {
        if (MI_ISP_DRVCFG_WaitDone(pstDevRes, pstChnRes, &pstChnRes->stSubChnRes[0], pstInputTask, pstPassCommonRes, pstDevRes->pstCmdQInf)
            != MI_SUCCESS)
        {
            DBG_ERR(1586, "Dev %d, Chn %d, pass %d,MI_ISP_DRVCFG_WaitDone Fail cmdq %px\n", pstChnRes->devId, pstChnRes->chnId, ePassId,
                    pstDevRes->pstCmdQInf);
            goto EXIT;
        }
        MI_ISP_DRVCFG_LdcBarrier(pstDevRes, pstDevRes->pstCmdQInf, pstInputTask, pstOutputTask);
    }

    if (pstPassCommonRes->u32NeedDropFrameCnt)
    {
        pstPassCommonRes->u32NeedDropFrameCnt--;
    }

EXIT:
    MI_ISP_DEBUG_BarrierInputTask(pstDevRes, pstPassCommonRes);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);
    return s32Ret;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                       MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo = NULL;
    mi_sys_TaskStatus_e          eStatus          = E_MI_SYS_TASK_RUNING;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;

    MI_ISP_PASS_CHECK_NULL(1622, pUsrData, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1623, pstInputTask, MI_ERR_ISP_NULL_PTR);

    ePassId       = pstInputTask->s32PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_PASS_FLOW_DBG(1629, ePassId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stCheckInFuncDbg);

    if (_MI_ISP_PASS_IsFrameDone(pstMHALCMDQ, pstInputTask->u16TaskFence, pstInputTask->pInputTaskDrvPrivData, pstDevRes, pstPassCommonRes)
        == TRUE)
    {
        eStatus = E_MI_SYS_TASK_DONE;
    }

    MI_ISP_DEBUG_CheckInputTask(pstPassCommonRes, &eStatus);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);
    return eStatus;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnDequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                   void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    mi_sys_TaskStatus_e          eStatus          = E_MI_SYS_TASK_DONE;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    MI_U64                       u64IspEndTime    = 0;

    MI_ISP_PASS_CHECK_NULL(1666, pUsrData, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1667, pstInputTask, MI_ERR_ISP_NULL_PTR);

    ePassId       = pstInputTask->s32PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_PASS_FLOW_DBG(1675, ePassId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u32ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;

    MI_ISP_DEBUG_DequeInputTask(pstPassCommonRes, pstInputTask);
    MI_ISP_GET_TIME_US(u64IspEndTime);
    MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x80, 1687, "isp devid %d, chnid %d, dequeue time %llu, phyaddr %llu\n", pstDevRes->devId,
               pstInputTask->u32ChnId, u64IspEndTime, pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);
    return eStatus;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                        MI_U32 u32MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    mi_sys_TaskStatus_e          eStatus          = E_MI_SYS_TASK_RUNING;
    MI_BOOL                      bNeedDrop        = FALSE;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;

    MI_ISP_PASS_CHECK_NULL(1710, pUsrData, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1711, pstOutputTask, MI_ERR_ISP_NULL_PTR);

    ePassId       = pstOutputTask->s32PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_PASS_FLOW_DBG(1717, ePassId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstOutputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u32ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stCheckOutFuncDbg);

    if (_MI_ISP_PASS_IsFrameDone(pstMHALCMDQ, pstOutputTask->u16TaskFence, pstOutputTask->pOutputTaskDrvPrivData, pstDevRes,
                                 pstPassCommonRes)
        == TRUE)
    {
        eStatus = E_MI_SYS_TASK_DONE;
    }

    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        bNeedDrop = _MI_ISP_PASS_NeedDropTask(pstMHALCMDQ, pstOutputTask, pstDevRes, pstPassCommonRes);
        if (bNeedDrop)
        {
            eStatus = E_MI_SYS_TASK_DROP;
        }

        if (eStatus == E_MI_SYS_TASK_DONE)
        {
            if (pstChnRes->eLastPass == ePassId)
            {
                _MI_ISP_PASS_SetSwitchSensor(pstChnRes, pstOutputTask, pstPassCommonRes);
            }
            _MI_ISP_PASS_NeedDropOutputBuff(pstOutputTask, pstDevRes, ePassId);
        }
    }

    MI_ISP_DEBUG_CheckOutputTask(pstPassCommonRes, &eStatus, pstOutputTask);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstOutputTask->u32ChnId);
    return eStatus;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnDequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                    void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    mi_sys_TaskStatus_e          eTaskStatus      = E_MI_SYS_TASK_DONE;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;

    MI_ISP_PASS_CHECK_NULL(1780, pUsrData, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1781, pstOutputTask, MI_ERR_ISP_NULL_PTR);

    ePassId       = pstOutputTask->s32PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_PASS_FLOW_DBG(1787, ePassId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstOutputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u32ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stDequeFuncDbg);
    MI_ISP_DRVCFG_LdcNotifyDone(pstChnRes, pstOutputTask);

    if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) == 0)
    {
        eTaskStatus = E_MI_SYS_TASK_DROP;
        DBG_ERR(1802, "atom==0, no enque, drop task\n");
    }
    else
    {
        CamOsAtomicDecReturn(&pstPassCommonRes->stAtomTask);
        CamOsAtomicDecReturn(&pstDevRes->stDevAtom);
    }

    MI_ISP_DEBUG_DequeOutputTask(pstDevRes, pstPassCommonRes, pstOutputTask);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstOutputTask->u32ChnId);
    return eTaskStatus;
}

static inline mi_sys_PassSkipMode_e _MI_ISP_PASS_CheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData,
                                                                   MI_U8 u8PassId)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes     = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes     = pUsrData;
    mi_sys_PassSkipMode_e ePassSkipMode = E_MI_SYS_PASS_SKIP_NONE;

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[u32ChannelId];
    if (MI_ISP_PASS_IsSkip(pstChnRes, u8PassId))
    {
        ePassSkipMode = E_MI_SYS_PASS_SKIP_PERSISTENT;
    }

    return ePassSkipMode;
}

void MI_ISP_PASS_SetEnqueueMsg(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_IMPL_PassId_e ePassId, MI_BOOL bEnqueue)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes  = &g_stIspModRes.stDevRes[devId];
    MI_U32                u32Enqueue = bEnqueue ? 1 : 0;

    mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, chnId, ePassId, 0, (MI_U64)u32Enqueue | 0x8000000000000000ULL);
}

inline MI_ISP_IMPL_PassCommonRes_t *MI_ISP_PASS_GetPassCommonRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    switch (ePassId)
    {
        case E_MI_ISP_PRE_PASSID:
            pstPassCommonRes = &pstChnRes->stIspPrePassRes.stPassCommonRes;
            break;
        case E_MI_ISP_USER_PASSID:
            pstPassCommonRes = &pstChnRes->stIspUserPassRes.stPassCommonRes;
            break;
        case E_MI_ISP_POST_PASSID:
            pstPassCommonRes = &pstChnRes->stIspPostPassRes.stPassCommonRes;
            break;
        default:
            break;
    }

    return pstPassCommonRes;
}

inline MI_BOOL MI_ISP_PASS_IsSkip(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId)
{
    MI_BOOL bIsSkip = FALSE;

    if (pstChnRes->u32SkipPass & (1 << ePassId))
    {
        bIsSkip = TRUE;
    }

    return bIsSkip;
}

MI_S32 MI_ISP_PASS_GetPassOutPortRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_IMPL_PassOutputRes_t **pstPassOutputPortRes)
{
    MI_ISP_IMPL_PassId_e         ePassId          = pstChnRes->stOutPortRes[portId].ePassId;
    MI_U8                        u8PassPortId     = pstChnRes->stOutPortRes[portId].u8PassPortId;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_S32                       s32Ret           = MI_SUCCESS;

    if (portId >= E_MI_ISP_OUTPUTPOR_MAXNUM || ePassId != E_MI_ISP_PRE_PASSID)
    {
        *pstPassOutputPortRes = NULL;
        s32Ret                = MI_ERR_ISP_INVALID_PORTID;
        goto EXIT;
    }

    pstPassCommonRes      = &pstChnRes->stIspPrePassRes.stPassCommonRes;
    *pstPassOutputPortRes = &pstPassCommonRes->stOutputPortRes[u8PassPortId];
    if (*pstPassOutputPortRes == NULL)
    {
        DBG_ERR(1913, "dev %u, chn %u, port %u, pass %d, passport %d getispport fail\n", pstChnRes->devId, pstChnRes->chnId, portId,
                ePassId, u8PassPortId);
        s32Ret = MI_ERR_ISP_INVALID_PORTID;
    }

EXIT:
    return s32Ret;
}

inline MI_S32 MI_ISP_PASS_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                       mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                       void *pUsrData)
{
    MI_ISP_PASS_BUGON(1986, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnCurInputPort->u32PassId == E_MI_ISP_PRE_PASSID && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VIF
        && pstChnPeerOutputPort->u32PortId == 0)
    {
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_ISP_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                        mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                        void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    MI_ISP_PASS_CHECK_NULL(2010, pstPortBindCaps, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2011, pUsrData, MI_ERR_ISP_NULL_PTR);

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstChnCurOutputPort->u32ChnId];
    if (pstChnCurOutputPort->u32PassId == pstChnRes->stOutPortRes[E_MI_ISP_OUTPUTPORT0_REALSCL].ePassId
        && pstChnCurOutputPort->u32PortId == E_MI_ISP_OUTPUTPORT0_REALSCL)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId,
                                                       MI_U32 *u8PortId, void *pUsrData)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    MI_ISP_PASS_CHECK_NULL(2036, u32PassId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2037, u8PortId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2038, pstChnPort, MI_ERR_ISP_NULL_PTR);

    if (MI_ISP_PASS_Lock(pstChnPort->u32DevId, pstChnPort->u32ChnId) != MI_SUCCESS)
    {
        return MI_ERR_ISP_BUSY;
    }

    pstDevRes  = &g_stIspModRes.stDevRes[pstChnPort->u32DevId];
    pstChnRes  = pstDevRes->pstChnRes[pstChnPort->u32ChnId];
    *u32PassId = pstChnRes->stInPortRes[pstChnPort->u32PortId].ePassId;
    *u8PortId  = pstChnRes->stInPortRes[pstChnPort->u32PortId].u8PassPortId;
    MI_ISP_PASS_UnLock(pstChnPort->u32DevId, pstChnPort->u32ChnId);

    return s32Ret;
}

MI_S32 MI_ISP_PASS_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId,
                                                        MI_U32 *u8PortId, void *pUsrData)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = NULL;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    MI_ISP_PASS_CHECK_NULL(2060, u32PassId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2061, u8PortId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2062, pstChnPort, MI_ERR_ISP_NULL_PTR);

    if (MI_ISP_PASS_Lock(pstChnPort->u32DevId, pstChnPort->u32ChnId) != MI_SUCCESS)
    {
        return MI_ERR_ISP_BUSY;
    }

    pstDevRes  = &g_stIspModRes.stDevRes[pstChnPort->u32DevId];
    pstChnRes  = pstDevRes->pstChnRes[pstChnPort->u32ChnId];
    *u32PassId = pstChnRes->stOutPortRes[pstChnPort->u32PortId].ePassId;
    *u8PortId  = pstChnRes->stOutPortRes[pstChnPort->u32PortId].u8PassPortId;
    MI_ISP_PASS_UnLock(pstChnPort->u32DevId, pstChnPort->u32ChnId);

    return s32Ret;
}

#define MI_ISP_PASS_PORT_VALID(pstBindPort, maxPort)                                                                    \
    ((pstBindPort)->u32DevId < MI_ISP_MAX_DEVICE_NUM && g_stIspModRes.stDevRes[(pstBindPort)->u32DevId].bCreate == TRUE \
     && (pstBindPort)->u32ChnId < MI_ISP_MAX_CHN_NUM                                                                    \
     && g_stIspModRes.stDevRes[(pstBindPort)->u32DevId].pstChnRes[(pstBindPort)->u32ChnId] != NULL                      \
     && g_stIspModRes.stDevRes[(pstBindPort)->u32DevId].pstChnRes[(pstBindPort)->u32ChnId]->bCreate == TRUE             \
     && (pstBindPort)->u32PortId < (maxPort))

MI_S32 MI_ISP_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                   mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_ISP_PASS_PORT_VALID(pstChnCurInputPort, 1))
    {
        MI_ISP_IMPL_DevRes_t *       pstDevRes = &g_stIspModRes.stDevRes[pstChnCurInputPort->u32DevId];
        MI_ISP_IMPL_ChnRes_t *       pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u32ChnId];
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnCurInputPort->u32PassId);

        MI_ISP_IMPL_LockChn(pstChnRes);
        if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF || pstDevRes->bInputHaveRealtimeBind == TRUE)
            {
                s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
                DBG_ERR(2101, "isp dev%d,chn %d, pass %d, only Support realtime bind from vif, bInputHaveRealtimeBind %d \n",
                        pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PassId,
                        pstDevRes->bInputHaveRealtimeBind);
                goto EXIT;
            }
            pstPassCommonRes->u8InitAtomValue = 1;
            if (!g_bMultiCamMode)
            {
                pstDevRes->bInputHaveRealtimeBind = TRUE;
            }
        }
        memcpy(&pstPassCommonRes->stInputPortRes[0].stBindModeInfo, pstChnPeerOutputPort, sizeof(mi_sys_BindChnPort_t));
        memcpy(&pstPassCommonRes->stInputPortRes[0].stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));

    EXIT:
        MI_ISP_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(2125, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId,
                pstChnCurInputPort->u32PassId, pstChnCurInputPort->u32PortId);
    }

    return s32Ret;
}

MI_S32 MI_ISP_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    if (MI_ISP_PASS_PORT_VALID(pstChnCurInputPort, 1))
    {
        MI_ISP_IMPL_DevRes_t *       pstDevRes = &g_stIspModRes.stDevRes[pstChnCurInputPort->u32DevId];
        MI_ISP_IMPL_ChnRes_t *       pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u32ChnId];
        MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnCurInputPort->u32PassId);

        MI_ISP_IMPL_LockChn(pstChnRes);
        pstDevRes->bInputHaveRealtimeBind = FALSE;
        pstPassCommonRes->u8InitAtomValue = 4;
        memset(&pstPassCommonRes->stInputPortRes[0].stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
        memset(&pstPassCommonRes->stInputPortRes[0].stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
        pstPassCommonRes->stInputPortRes[0].stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId     = E_MI_MODULE_ID_MAX;
        MI_ISP_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(2163, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId,
                pstChnCurInputPort->u32PassId, pstChnCurInputPort->u32PortId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    MI_ISP_PASS_CHECK_NULL(2177, pstChnCurOutputPort, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2178, pstChnPeerInputPort, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2179, pUsrData, MI_ERR_ISP_NULL_PTR);

    if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstChnCurOutputPort->u32ChnId];
        if (pstChnCurOutputPort->u32PortId != E_MI_ISP_OUTPUTPORT0_REALSCL
            || pstChnCurOutputPort->u32PassId != pstChnRes->stOutPortRes[E_MI_ISP_OUTPUTPORT0_REALSCL].ePassId
            || pstChnPeerInputPort->eModId != E_MI_MODULE_ID_SCL)
        {
            DBG_ERR(2196, "only output port0 support realtime bind MI_SCL \n");
        }
    }
    else if (pstBindSetting->u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        DBG_ERR(2201, "bindmode %d, no support \n", pstBindSetting->u32BindMode);
    }

    if (MI_ISP_PASS_PORT_VALID(pstChnCurOutputPort, E_MI_ISP_OUTPUTPOR_MAXNUM))
    {
        MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId];
        MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;

        MI_ISP_IMPL_LockChn(pstChnRes);
        MI_ISP_PASS_GetPassOutPortRes(pstChnRes, pstChnCurOutputPort->u32PortId, &pstOutputPortRes);
        memcpy(&pstOutputPortRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
        memcpy(&pstOutputPortRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
        MI_ISP_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(2219, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
                pstChnCurOutputPort->u32PassId, pstChnCurOutputPort->u32PortId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    if (MI_ISP_PASS_PORT_VALID(pstChnCurOutputPort, E_MI_ISP_OUTPUTPOR_MAXNUM))
    {
        MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[pstChnCurOutputPort->u32DevId].pstChnRes[pstChnCurOutputPort->u32ChnId];
        MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;

        MI_ISP_IMPL_LockChn(pstChnRes);
        MI_ISP_PASS_GetPassOutPortRes(pstChnRes, pstChnCurOutputPort->u32PortId, &pstOutputPortRes);
        memset(&pstOutputPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
        memset(&pstOutputPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
        pstOutputPortRes->stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        pstOutputPortRes->stBindModeInfo.eModId     = E_MI_MODULE_ID_MAX;
        MI_ISP_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(2253, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
                pstChnCurOutputPort->u32PassId, pstChnCurOutputPort->u32PortId);
    }

    return MI_SUCCESS;
}

MI_U32 MI_ISP_PASS_OnGetInputPortNum(void)
{
    return 1;
}

MI_U32 MI_ISP_PASS_GetOutputPortNum(void)
{
    return E_MI_ISP_OUTPUTPOR_MAXNUM;
}

MI_U32 MI_ISP_PASS_OnGetCurPassInnerBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32CurPassId,
                                                  MI_U32 u32PrevOutputPassId, void *pUsrData)
{
    MI_U32 u32CurPassInputPortId = 0xffff;

    if (u32CurPassId - u32PrevOutputPassId == 1)
    {
        u32CurPassInputPortId = 0;
    }

    return u32CurPassInputPortId;
}

MI_U32 MI_ISP_PASS_OnGetCurPassInnerBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32CurPassId,
                                                   MI_U32 u32NextInputPassId, void *pUsrData)
{
    MI_U32 u32PortId = 0xffff;

    if (u32CurPassId == E_MI_ISP_PRE_PASSID)
    {
        if (u32NextInputPassId == E_MI_ISP_USER_PASSID)
        {
            u32PortId = E_MI_ISP_OUTPUTPORT1;
        }
    }
    else if (u32CurPassId == E_MI_ISP_USER_PASSID)
    {
        if (u32NextInputPassId == E_MI_ISP_POST_PASSID)
        {
            u32PortId = 0;
        }
    }

    return u32PortId;
}

MI_BOOL MI_ISP_PASS_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_BOOL                   bRejectCmdq      = TRUE;
    MI_ISP_IMPL_DevRes_t *    pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr    = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_ChnRes_t *    pstChnRes        = NULL;
    MI_U32                    u32Chnid         = 0;
    MI_BOOL                   bHaveRealtimeChn = FALSE;

    if (pstDevDbgAttr->bPassUseCmdq[u32PassId] == TRUE)
    {
        bRejectCmdq = FALSE;
        if (u32PassId == E_MI_ISP_PRE_PASSID)
        {
            for (u32Chnid = 0; u32Chnid < MI_ISP_MAX_CHN_NUM; u32Chnid++)
            {
                pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[u32Chnid];
                if (pstChnRes
                    && pstChnRes->stIspPrePassRes.stPassCommonRes.stInputPortRes[0].stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                {
                    bHaveRealtimeChn = TRUE;
                    break;
                }
            }

            if (bHaveRealtimeChn)
            {
                *pu32CmdqSize = 0x176c0;
            }
            else
            {
                *pu32CmdqSize = pstDevDbgAttr->u32ChnMaxNumber * 0xaa60 + 0x16400;
            }
        }
        else
        {
            *pu32CmdqSize = pstDevDbgAttr->u32ChnMaxNumber * 0xaa60 + 0x16400;
        }
    }

    return bRejectCmdq;
}

MI_U32 MI_ISP_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *    pstDevInfo    = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevInfo->devId];

    MI_ISP_DEBUG_DumpCmdqTimeOutInfo(pstDevInfo);

    if (pstDevDbgAttr->bUseHwReset)
    {
        MI_ISP_CHANNEL        chn         = 0;
        MI_U32                u32SubChnId = 0;
        MI_ISP_IMPL_ChnRes_t *pstChnRes   = NULL;

        DBG_WRN(2396, "Dev %d reset \n", pstDevInfo->devId);

        for (chn = 0; chn < MI_ISP_MAX_CHN_NUM; chn++)
        {
            pstChnRes = g_stIspModRes.stDevRes[pstDevInfo->devId].pstChnRes[chn];
            if (pstChnRes != NULL && pstChnRes->bCreate == TRUE)
            {
                if (MI_ISP_PASS_Lock(pstDevInfo->devId, chn) != MI_SUCCESS)
                {
                    return E_MI_SYS_TASK_PREPARE_DROP;
                }

                pstChnRes = g_stIspModRes.stDevRes[pstDevInfo->devId].pstChnRes[chn];
                for (u32SubChnId = 0; u32SubChnId < MI_ISP_MAX_PLANE_NUM; u32SubChnId++)
                {
                    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = &pstChnRes->stSubChnRes[u32SubChnId];

                    if (pstSubChnRes->pIspCtx)
                    {
                        MHalVpeIspInputClose(pstSubChnRes->pIspCtx);
                        pstSubChnRes->stMhalIspInputCfg.u32Width  = 0;
                        pstSubChnRes->stMhalIspInputCfg.u32Height = 0;
                        pstSubChnRes->bHwReset                    = TRUE;
                    }
                }
                MI_ISP_PASS_UnLock(pstDevInfo->devId, chn);
            }
        }

        MI_ISP_DRVCFG_LdcReset(pstDevInfo);
        pstDevDbgAttr->u32DevResetCnt++;
    }

    return MI_SUCCESS;
}

mi_sys_PassSkipMode_e MI_ISP_PASS_PostPassOnCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData)
{
    return _MI_ISP_PASS_CheckPassSkipMode(hDrvHandle, u32ChannelId, pUsrData, E_MI_ISP_POST_PASSID);
}

mi_sys_PassSkipMode_e MI_ISP_PASS_PrePassOnCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData)
{
    return _MI_ISP_PASS_CheckPassSkipMode(hDrvHandle, u32ChannelId, pUsrData, E_MI_ISP_PRE_PASSID);
}

MI_S32 MI_ISP_PASS_AllotPlaneIndex(MI_ISP_IMPL_DevRes_t *pstMainDevRes, MI_ISP_CHANNEL chnId, MI_U32 u32SensorBindId)
{
    MI_U32                u32SubDevIdx = 0, u32SubChnIdx = 0, u32MaxSubChnId = 0;
    MI_U32                u32PlaneNum = 0, u32PlaneIndex = 0;
    MI_U32                u32SensorId      = 0;
    MI_ISP_IMPL_DevRes_t *pstSubDevRes     = NULL;
    MI_ISP_IMPL_ChnRes_t *pstSubDevChnRes  = NULL;
    MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes = pstMainDevRes->pstChnRes[chnId];

    for (u32SensorId = 0; u32SensorId < 8; u32SensorId++)
    {
        if (u32SensorBindId & (1 << u32SensorId))
        {
            u32PlaneNum++;
        }
        else if (u32SensorBindId == 0)
        {
            u32PlaneNum = 1;
        }
    }

    if (u32PlaneNum < pstMainDevRes->u32MultiDevNum)
    {
        u32PlaneNum = pstMainDevRes->u32MultiDevNum;
    }
    pstMainDevChnRes->u32MultidevTotalPlanenum = u32PlaneNum;

    u32MaxSubChnId = u32PlaneNum / pstMainDevRes->u32MultiDevNum;
    if (u32PlaneNum % pstMainDevRes->u32MultiDevNum)
    {
        u32MaxSubChnId++;
    }

    for (u32SubDevIdx = 0; u32SubDevIdx < pstMainDevRes->u32MultiDevNum; u32SubDevIdx++)
    {
        pstSubDevRes                          = &g_stIspModRes.stDevRes[pstMainDevRes->au32SubDevId[u32SubDevIdx]];
        pstSubDevChnRes                       = pstSubDevRes->pstChnRes[chnId];
        pstSubDevChnRes->u32TotalMultiChnNum = 0;
    }

    for (u32SubChnIdx = 0; u32SubChnIdx < u32MaxSubChnId; u32SubChnIdx++)
    {
        for (u32SubDevIdx = 0; u32SubDevIdx < pstMainDevRes->u32MultiDevNum; u32SubDevIdx++)
        {
            if (u32PlaneIndex < u32PlaneNum)
            {
                pstSubDevRes    = &g_stIspModRes.stDevRes[pstMainDevRes->au32SubDevId[u32SubDevIdx]];
                pstSubDevChnRes = pstSubDevRes->pstChnRes[chnId];
                pstSubDevChnRes->u32TotalMultiChnNum++;

                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubDevId    = pstMainDevRes->au32SubDevId[u32SubDevIdx];
                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubDevChnId = chnId;
                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubChnId    = u32SubChnIdx;
                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].bNeedWaitDone =
                    (u32SubDevIdx + 1 == pstMainDevRes->u32MultiDevNum || u32PlaneIndex + 1 == u32PlaneNum) ? TRUE : FALSE;
                u32PlaneIndex++;
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_GetSubChnResFromPlaneIndex(MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes, MI_U32 u32PlaneIdx,
                                              MI_ISP_IMPL_SubChnRes_t **pstSubChnRes)
{
    MI_U32                u32SubDevId    = pstMainDevChnRes->stPlaneRes[u32PlaneIdx].u32SubDevId;
    MI_S32                s32Ret         = MI_SUCCESS;
    MI_U32                u32SubDevChnId = pstMainDevChnRes->stPlaneRes[u32PlaneIdx].u32SubDevChnId;
    MI_U32                u32SubChnId    = pstMainDevChnRes->stPlaneRes[u32PlaneIdx].u32SubChnId;
    MI_ISP_IMPL_DevRes_t *pstSubDevRes   = &g_stIspModRes.stDevRes[u32SubDevId];

    *pstSubChnRes = NULL;
    if (pstSubDevRes->pstChnRes[u32SubDevChnId])
    {
        *pstSubChnRes = &pstSubDevRes->pstChnRes[u32SubDevChnId]->stSubChnRes[u32SubChnId];
    }

    if (*pstSubChnRes == NULL)
    {
        s32Ret = MI_ERR_ISP_UNEXIST;
    }

    return s32Ret;
}

MI_S32 MI_ISP_PASS_CalcOutputAllocSize(MI_SYS_WindowRect_t *pstOrgRect, MI_SYS_WindowRect_t *pstDstRect, MI_U32 u32MultiNum,
                                       MI_ISP_IMPL_BufLayout_e eIspBufLayout)
{
    *pstDstRect = *pstOrgRect;

    if (eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
    {
        pstDstRect->u16Width = pstOrgRect->u16Width * u32MultiNum;
    }
    else if (eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
    {
        pstDstRect->u16Height = pstOrgRect->u16Height * u32MultiNum;
    }

    return MI_SUCCESS;
}

#endif
