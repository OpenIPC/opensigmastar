#ifdef MI_SCL_IMPL_C

#define MI_SCL_GET_FIELD_VALUE(value, startbit, bitcnt) (((value) >> (startbit)) & ((1ULL << (bitcnt)) - 1))
#define MI_SCL_SIDEBAND_MSG_TYPE(u64Msg)                MI_SCL_GET_FIELD_VALUE(u64Msg, 61, 3)
#define MI_SCL_SIDEBAND_MSG_ACKED                       (1ULL << 60)
#define MI_SCL_SIDEBAND_MSG_TYPE_PREFER_CROP_RECT       1
#define MI_SCL_SIDEBAND_MSG_TYPE_PREFER_ALIGN           3
#define MI_SCL_SIDEBAND_MSG_ENQUEUE(u32Enqueue)         ((4ULL << 61) | (u32Enqueue))
#define MI_SCL_SIDEBAND_MSG_ROOT_FRAME(bFrame)          ((5ULL << 61) | (bFrame))

#define MI_SCL_PASS_GET_CHNRES(DevId, ChnId) (g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId])

static inline MI_S32 _MI_SCL_PASS_ParseInPutPortSideBandMsg(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                                                            MI_SYS_PixelFormat_e eInputPixel)
{
    MI_U8 u8PortId = 0;
    MI_U64 *pu64SideBandMsg = NULL;
    MI_U64 u64SideBandMsgType = 0;

    for (u8PortId = 0; u8PortId < MI_SCL_INPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstInputTask->pastInputPortBufInfo[u8PortId] == NULL)
        {
            continue;
        }

        pu64SideBandMsg = &pstInputTask->pastInputPortBufInfo[u8PortId]->u64SidebandMsg;
        u64SideBandMsgType = MI_SCL_SIDEBAND_MSG_TYPE(*pu64SideBandMsg);
        if (u64SideBandMsgType == MI_SCL_SIDEBAND_MSG_TYPE_PREFER_CROP_RECT)
        {
            pstChnRes->stChnZoomCropWin.u16X = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 0, 13);
            pstChnRes->stChnZoomCropWin.u16Y = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 13, 12);
            pstChnRes->stChnZoomCropWin.u16Width = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 25, 13);
            pstChnRes->stChnZoomCropWin.u16Height = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 38, 12);
            *pu64SideBandMsg = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 60, 1);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_ParseOutPutPortSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_DevRes_t *pstDevRes,
                                                      MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_PORT portId = 0;
    MI_U64 u64SideBandMsg = 0;
    MI_U64 u64SideBandMsgType = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstChnRes->stChnDbgInfo;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstSclPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstSclPortRes->bEnable != TRUE)
        {
            continue;
        }

        mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstChnRes->chnId, 0, portId, &u64SideBandMsg);
        u64SideBandMsgType = MI_SCL_SIDEBAND_MSG_TYPE(u64SideBandMsg);
        MI_SCL_DBG(pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_SIDEBAND, 81, "Dev %d PassPortId %d sidebandmsg %llx, type %llx \n",
                   pstDevRes->devId, portId, u64SideBandMsg, u64SideBandMsgType);

        if (u64SideBandMsgType == MI_SCL_SIDEBAND_MSG_TYPE_PREFER_ALIGN)
        {
            MI_U8 u8Yuv420Walign = 1, u8Yuv420Halign = 1, u8Yuv422Walign = 1, u8Yuv422Halign = 1;
            MI_U8 u8WidthAlignt = 1, u8HeightAlignt = 1;
            MI_SYS_FrameBufExtraConfig_t stFrameBufAlignCfg;

            memset(&stFrameBufAlignCfg, 0, sizeof(stFrameBufAlignCfg));
            MI_SCL_BUGON(91, MI_SCL_SIDEBAND_MSG_TYPE(u64SideBandMsg) != MI_SCL_SIDEBAND_MSG_TYPE_PREFER_ALIGN);
            u8Yuv422Walign = MAX((MI_U8)MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 24, 8), 1);
            u8Yuv422Halign = MAX((MI_U8)MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 16, 8), 1);
            u8Yuv420Walign = MAX((MI_U8)MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 8, 8), 1);
            u8Yuv420Halign = MAX((MI_U8)MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 0, 8), 1);
            MI_SCL_DBG(pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_SIDEBAND, 98,
                       "port pixel%d 420W/H align(%dx%d), 422W/H align(%dx%d)\n", pstSclPortRes->stOutPutParam.ePixelFormat,
                       u8Yuv420Walign, u8Yuv420Halign, u8Yuv422Walign, u8Yuv422Halign);

            if (pstSclPortRes->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                u8WidthAlignt = u8Yuv420Walign;
                u8HeightAlignt = u8Yuv420Halign;
            }
            else if (pstSclPortRes->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
                u8WidthAlignt = u8Yuv422Walign;
                u8HeightAlignt = u8Yuv422Halign;
            }

            MI_SCL_CHECK_OutputSizeAlign(pstSclPortRes, u8WidthAlignt, u8HeightAlignt);
            stFrameBufAlignCfg.u16BufHAlignment = u8WidthAlignt;
            stFrameBufAlignCfg.u16BufVAlignment = u8HeightAlignt;
            stFrameBufAlignCfg.u16BufChromaAlignment = 1;
            stFrameBufAlignCfg.bClearPadding = FALSE;
            mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->chnId, 0, portId, &stFrameBufAlignCfg);

            if (pstOutputTask && pstOutputTask->pastOutputPortBufInfo[portId])
            {
                pstOutputTask->pastOutputPortBufInfo[portId]->u64SidebandMsg |= MI_SCL_SIDEBAND_MSG_ACKED;
            }
        }
    }

    return MI_SUCCESS;
}

static inline MI_BOOL _MI_SCL_PASS_CheckWorkingAtomOverRange(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 u32AtomTask = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_BOOL bOver = FALSE;

    u32AtomTask = CamOsAtomicRead(&pstChnRes->stAtomTask);
    if (u32AtomTask > pstDevRes->u8InitAtomValue)
    {
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_LOOP, 187, "u32AtomTask = %d, Init %d, rewind\n", u32AtomTask,
                   pstDevRes->u8InitAtomValue);
        bOver = TRUE;
    }

    return bOver;
}

static inline MI_S32 _MI_SCL_PASS_NotUserCropConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_WindowRect_t *pstCropWin)
{
    MI_SCL_IMPL_InputRes_t *pstInputPortRes = &pstChnRes->stInputPortRes[0];
    MI_U8 u8OutPutPortId = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_SCL_PLATFORM_SupportRdmaCrop(pstChnRes->eSrcSelect, pstInputPortRes->stBindSetting.u32BindMode,
                                        pstInputPortRes->stInputBuffInfo.eCompressMode)
            == TRUE
        && pstInputPortRes->bSetInputCrop == FALSE)
    {
        pstInputPortRes->stInputRect = *pstCropWin;
    }
    else if (pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        for (u8OutPutPortId = 0; u8OutPutPortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8OutPutPortId++)
        {
            MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[u8OutPutPortId];

            if (pstOutputPortRes->bEnable == TRUE)
            {
                if (pstOutputPortRes->bUserSetOutPortCrop == FALSE)
                {
                    pstOutputPortRes->stOutPutParam.stSCLOutCropRect = *pstCropWin;
                }
                else
                {
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
            }
        }
    }
    else
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

static inline void _MI_SCL_PASS_StInputRectConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_InputRes_t *pstInputPortRes = &pstChnRes->stInputPortRes[0];
    MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo = &pstInputPortRes->stInputBuffInfo;

    if (pstInputPortRes->bSetInputCrop == TRUE)
    {
        if (MI_SCL_PLATFORM_SupportRdmaCrop(pstChnRes->eSrcSelect, pstInputPortRes->stBindSetting.u32BindMode,
                                            pstInputBuffInfo->eCompressMode)
            == TRUE)
        {
            pstInputPortRes->stInputRect = pstInputPortRes->stOrgInputRect;
        }
        else
        {
            DBG_WRN(257, "Dev%d chn%d inbindmode%d compress%d no support incrop\n", pstChnRes->devId, pstChnRes->chnId,
                    pstChnRes->eSrcSelect, pstInputPortRes->stBindSetting.u32BindMode, pstInputBuffInfo->eCompressMode);
        }
    }
    else if (pstChnRes->stChnZoomCropWin.u16Width && pstChnRes->stChnZoomCropWin.u16Height)
    {
        if (_MI_SCL_PASS_NotUserCropConfig(pstChnRes, &pstChnRes->stChnZoomCropWin) != MI_SUCCESS)
        {
            DBG_WRN(267, "Dev%d chn%d, zoomcrop(%d,%d,%d,%d) no support\n", pstChnRes->devId, pstChnRes->chnId,
                    pstChnRes->stChnZoomCropWin.u16X, pstChnRes->stChnZoomCropWin.u16Y, pstChnRes->stChnZoomCropWin.u16Width,
                    pstChnRes->stChnZoomCropWin.u16Height);
        }
    }
    else if (pstInputBuffInfo->stContentCropRect.u16X != pstInputBuffInfo->stBufferRect.u16X
             || pstInputBuffInfo->stContentCropRect.u16Y != pstInputBuffInfo->stBufferRect.u16Y
             || pstInputBuffInfo->stContentCropRect.u16Width != pstInputBuffInfo->stBufferRect.u16Width
             || pstInputBuffInfo->stContentCropRect.u16Height != pstInputBuffInfo->stBufferRect.u16Height)
    {
        _MI_SCL_PASS_NotUserCropConfig(pstChnRes, &pstInputBuffInfo->stContentCropRect);
    }
    else
    {
        pstInputPortRes->stInputRect.u16X = 0;
        pstInputPortRes->stInputRect.u16Y = 0;
        pstInputPortRes->stInputRect.u16Width = pstInputBuffInfo->stBufferRect.u16Width;
        pstInputPortRes->stInputRect.u16Height = pstInputBuffInfo->stBufferRect.u16Height;
    }

    if (MI_SCL_CHECK_CropValid(&pstInputPortRes->stInputRect, &pstInputBuffInfo->stBufferRect) != MI_SUCCESS)
    {
        DBG_WRN(299, "chn%d incrop win invalid \n", pstChnRes->chnId);
    }
}

static inline void _MI_SCL_PASS_StOutputRectConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_WindowRect_t stSwOutCrop)
{
    MI_SCL_PORT portId = 0;
    MI_SYS_WindowRect_t *pstInputRect = &pstChnRes->stInputPortRes[0].stInputRect;
    MI_SYS_WindowRect_t *pstInputRectOrg = &pstChnRes->stInputPortRes[0].stOrgInputRect;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstOutputPortRes->bEnable != TRUE)
        {
            continue;
        }

        if (pstOutputPortRes->bUserSetOutPortCrop == FALSE)
        {
            if (stSwOutCrop.u16Width && stSwOutCrop.u16Height)
            {
                pstOutputPortRes->stOutPutParam.stSCLOutCropRect = stSwOutCrop;
            }
        }
        else
        {
            MI_SYS_WindowRect_t *pstOutputRect = &pstOutputPortRes->stOutPutParam.stSCLOutCropRect;
            MI_SYS_WindowRect_t *pstOrigOutputRect = &pstOutputPortRes->stOrigOutPutParam.stSCLOutCropRect;

            pstOutputRect->u16X = pstInputRectOrg->u16X - pstInputRect->u16X + pstOrigOutputRect->u16X;
            pstOutputRect->u16Y = pstInputRectOrg->u16Y - pstInputRect->u16Y + pstOrigOutputRect->u16Y;
        }

        if (MI_SCL_CHECK_CropValid(&pstOutputPortRes->stOutPutParam.stSCLOutCropRect, pstInputRect) != MI_SUCCESS)
        {
            DBG_WRN(343, "chn%d port%d crop invalid \n", pstChnRes->chnId, portId);
        }
    }
}

static inline void _MI_SCL_PASS_CopySaveUserConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_InputRes_t *pstInputPortRes = &pstChnRes->stInputPortRes[0];
    MI_SCL_PORT portId = 0;

    pstInputPortRes->stInputRect = pstInputPortRes->stOrgInputRect;
    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[portId];

        pstOutputPortRes->stOutPutParam = pstOutputPortRes->stOrigOutPutParam;
    }
}

MI_S32 MI_SCL_PASS_FindSclJpegSramMaxSize(MI_SCL_DEV DevId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_CHANNEL chnId = 0;

    for (chnId = 0; chnId < MI_SCL_CHN_MAX_NUM; chnId++)
    {
        if (DevId < MI_SCL_DEV_MAX_NUM && MI_SCL_CHN_CREATED(DevId, chnId))
        {
            MI_SCL_IMPL_OutputRes_t *pstPortRes = &pstDevRes->pstChnRes[chnId]->stOutputPortRes[PortId];

            if (pstPortRes->bEnable == TRUE && pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                MI_U32 u32SramSize = 0;

                MI_SCL_TRANS_GetSclSramSize(pstPortRes->stOrigOutPutParam.ePixelFormat,
                                            pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width, 0, &u32SramSize);
                if (pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId] < u32SramSize)
                {
                    pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId] = u32SramSize;
                }
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_UpdataSclJpegSramMaxSize(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_OutputRes_t *pstPortRes = &pstDevRes->pstChnRes[ChnId]->stOutputPortRes[PortId];

    if (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_VENC
        && pstPortRes->stBindModeInfo.u32DevId == MI_SCL_VENC_JPE_DEV_ID)
    {
        MI_U32 u32SramSize = 0;

        MI_SCL_TRANS_GetSclSramSize(pstPortRes->stOutPutParam.ePixelFormat, pstPortRes->stOutPutParam.stSCLOutputSize.u16Width, 0,
                                    &u32SramSize);
        if (pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId] < u32SramSize)
        {
            pstDevRes->u32MaxSclSramSize[pstPortRes->u8SclId] = u32SramSize;
        }
    }

    return MI_SUCCESS;
}

static inline MI_S32 _MI_SCL_PASS_OutPutBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                     mi_sys_ChnTaskOutBufConfig_t *pstBufConfig)
{
    MI_SCL_PORT portId = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstOutputPortRes->bEnable != TRUE)
        {
            continue;
        }

        MI_SCL_PASS_UpdataSclJpegSramMaxSize(pstChnRes->devId, pstChnRes->chnId, portId);
        pstBufConfig->astOutputPortPerfBufConfig[portId].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
        pstBufConfig->astOutputPortPerfBufConfig[portId].bCrcCheck = pstOutputPortRes->stPortDebugInfo.bCrcCheck;
        pstBufConfig->bNeedAllocOutputBuf[portId] = TRUE;
        pstBufConfig->bSupportInplaceProcess[portId] = FALSE;

        if (pstOutputPortRes->stOutPutParam.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            pstBufConfig->astOutputPortPerfBufConfig[portId].eBufType = E_MI_SYS_BUFDATA_FBC;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFbcCfg.ePixelFormat = pstOutputPortRes->stOutPutParam.ePixelFormat;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFbcCfg.eCompressMode = pstOutputPortRes->stOutPutParam.eCompressMode;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFbcCfg.u16Width = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFbcCfg.u16Height = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height;
        }
        else
        {
            pstBufConfig->astOutputPortPerfBufConfig[portId].eBufType = E_MI_SYS_BUFDATA_FRAME;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eFormat = pstOutputPortRes->stOutPutParam.ePixelFormat;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.eCompressMode = pstOutputPortRes->stOutPutParam.eCompressMode;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Width = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width;
            pstBufConfig->astOutputPortPerfBufConfig[portId].stFrameCfg.u16Height = pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height;
        }
    }

    return s32Ret;
}

static inline void _MI_SCL_PASS_SetOutputBufferInfoGradient(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                                                            MI_BOOL bUseLastGardient)
{
    MI_U32 u8PortId = 0;

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[u8PortId];

        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] == NULL)
        {
            continue;
        }

        if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;

            pstFrameData->stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
            pstFrameData->stFrameIspInfo.uIspInfo.u32GlobalGradient =
                bUseLastGardient ? pstOutputPortRes->u32LastQpHistogram : pstOutputPortRes->u32QpHistogram;
        }
        else if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_FBC)
        {
            MI_SYS_FbcData_t *pstFbcData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFbcData;

            pstFbcData->stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
            pstFbcData->stFrameIspInfo.uIspInfo.u32GlobalGradient =
                bUseLastGardient ? pstOutputPortRes->u32LastQpHistogram : pstOutputPortRes->u32QpHistogram;
        }
    }
}

static inline void _MI_SCL_PASS_NotifyRingHeight(mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u8PortId = 0;
    MI_U16 u16RingBufHeight = 0;

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId]
            && pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;

            if (pstFrameData->ePhylayoutType == REALTIME_FRAME_DATA)
            {
                MI_SCL_DRVCFG_GetRingLineCnt(pstFrameData->ePixelFormat, &u16RingBufHeight);
                pstFrameData->u16RingBufRealTotalHeight = u16RingBufHeight;
            }
        }
    }
}

static inline void _MI_SCL_PASS_CopyInputToOutputBufferInfo(mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u8PortId = 0;

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = pstInputTask->pastInputPortBufInfo[0]->bDrop;
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
        }
    }
}

static inline MI_BOOL _MI_SCL_PASS_HaveOutputBuffer(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                    MI_BOOL *pbAllFrameRateCtl)
{
    MI_BOOL bHasOutBuf = FALSE;
    MI_SCL_PORT portId = 0;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstSclOutputPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstOutputTask->pastOutputPortBufInfo[portId])
        {
            bHasOutBuf = TRUE;
            pstSclOutputPortRes->stPortDebugInfo.u64GetOutputBufferCnt++;
        }
        else if (pstSclOutputPortRes->bEnable == TRUE)
        {
            pstSclOutputPortRes->stPortDebugInfo.u64GetOutputBuffFailCnt++;
        }
    }

    return bHasOutBuf;
}

static inline void _MI_SCL_PASS_Process(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo,
                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[chnId];
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstChnRes->stChnDbgInfo;

    memset(pstChnRes->pstSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));
    MI_SCL_DRVCFG_RgnProcess(pstChnRes, pstOutputTask, pstDevRes->pstCmdQInf);
    MI_SCL_DRVCFG_InputBufferConfig(pstChnRes, pstInputBuffInfo);
    MI_SCL_DRVCFG_OutputBufferConfig(pstChnRes, pstOutputTask);

    if (pstChnRes->bUseDMA == TRUE)
    {
        MI_U64 u64SclProcessBegTime = 0, u64SclProcessEndTime = 0, u64SclProcessCostTime = 0;

        MI_SCL_GET_TIME_US(u64SclProcessBegTime);
        MHalVpeSclProcess(pstChnRes->pSclCtx, pstDevRes->pstCmdQInf, pstChnRes->pstSclOutBuffConfig);
        MI_SCL_GET_TIME_US(u64SclProcessEndTime);
        u64SclProcessCostTime = u64SclProcessEndTime > u64SclProcessBegTime ? u64SclProcessEndTime - u64SclProcessBegTime
                                                                          : u64SclProcessBegTime - u64SclProcessEndTime;
        if (u64SclProcessCostTime > pstChnDbgInfo->u64SclProcessMaxTime)
        {
            pstChnDbgInfo->u64SclProcessMaxTime = u64SclProcessCostTime;
        }
        MI_SCL_DBG(pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_FUNC_TIME, 689, "mhal scl Process cost time %llu, maxtime %llu \n",
                   u64SclProcessCostTime, pstChnDbgInfo->u64SclProcessMaxTime);
    }
}

static inline MI_BOOL _MI_SCL_PASS_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    if (u16ReadFence >= u16SwFence)
    {
        return (u16ReadFence - u16SwFence) < 0x8000;
    }

    return (u16ReadFence + 0x10000 - u16SwFence) < 0x8000;
}

static MI_BOOL _MI_SCL_PASS_IsFrameDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U16 u16TaskFence,
                                        void *pTaskDrvPrivData)
{
    MI_BOOL bDone = FALSE;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_U16 u16ReadFence = 0;
    MI_SCL_IMPL_DevRes_t *pstMainDevRes = NULL;
    MI_SCL_IMPL_DevRes_t *pstSubDevRes = NULL;
    MI_SCL_IMPL_DevRes_t *pstCurDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];
    MI_U32 u32SubIndex = 0;

    if (pstMHALCMDQ)
    {
        pstMainDevRes = &g_stSclModRes.stDevRes[pstCurDevRes->mainDevId];
        for (u32SubIndex = 0; u32SubIndex < pstMainDevRes->u32MultiDevNum; u32SubIndex++)
        {
            pstSubDevRes = &g_stSclModRes.stDevRes[pstMainDevRes->au32SubDevId[u32SubIndex]];
            u16ReadFence = MI_SCL_DRVCFG_ReadFence(pstSubDevRes->pstCmdQInf);
            bDone = _MI_SCL_PASS_CheckFenceDone(u16ReadFence, u16TaskFence);
            if (!bDone)
            {
                break;
            }
        }
    }
    else
    {
        bDone = (MI_U32)pTaskDrvPrivData < pstSclIsrAttr->u32FrameDoneCnt;
    }

    MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_FENCE, 753, "TaskFence %d, Task IsrNumber %d, readfence %d, isrcnt %d \n",
               u16TaskFence, (MI_U32)pTaskDrvPrivData, u16ReadFence, pstSclIsrAttr->u32FrameDoneCnt);

    return bDone;
}

static inline MI_BOOL _MI_SCL_PASS_IsLowLatencyDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_PORT portId = 0;
    MI_BOOL bPortLowLatencyDone = FALSE;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        if (pstSclIsrAttr->eSclIrqStatus & (E_MHAL_SCL_IRQ_MATCHLINE_0 << portId))
        {
            memset(pstChnRes->pstSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));
            MHalVpeSclGetActiveBuf(pstChnRes->pstSclOutBuffConfig);
            if (pstChnRes->pstSclOutBuffConfig->stCfg[portId].stBufferInfo.u64PhyAddr[0]
                == pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.phyAddr[0])
            {
                pstOutputTask->bOutputPortBufPartialDone[portId] = TRUE;
                pstOutputTask->pastOutputPortBufInfo[portId]->u64Pts = pstSclIsrAttr->u64FrameDoneTime;
                bPortLowLatencyDone = TRUE;
            }
        }
    }

    return bPortLowLatencyDone;
}

MI_U32 MI_SCL_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_U32 u32Ret = 0;

    MI_SCL_DEBUG_DumpCmdqTimeOutInfo(pstDevRes);
    if (pstDevDbgAttr->bUseHwReset == TRUE)
    {
        u32Ret = MI_SCL_DRVCFG_ResetDev(pstDevRes, pstMHALCMDQ);
        pstDevDbgAttr->u32Resetcnt++;
    }

    return u32Ret;
}

void MI_SCL_PASS_SetEnqueueMsg(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId, MI_BOOL bEnqueue)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[devId];
    MI_U32 u32Enqueue = bEnqueue ? 1 : 0;

    mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, chnId, 0, 0, MI_SCL_SIDEBAND_MSG_ENQUEUE(u32Enqueue));
}

static inline MI_S32 _MI_SCL_PASS_SetPts(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_PORT u8PortId = 0;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_S32 s32Ret = MI_SUCCESS;

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] && pstOutputTask->bRewindOutputPortBuf[u8PortId] == FALSE
            && pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts == (MI_U64)-1)
        {
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts = pstSclIsrAttr->u64FrameDoneTime;
        }
    }

    MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_PTS, 832, "ChnID %d,sclreal pass PTS = %llu\n", pstChnRes->chnId,
               pstSclIsrAttr->u64FrameDoneTime);

    return s32Ret;
}

static inline void _MI_SCL_PASS_NeedDropOutputBuff(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                                                   mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_PORT u32PortId = 0;

    for (u32PortId = 0; u32PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u32PortId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstPortRes = &pstChnRes->stOutputPortRes[u32PortId];

        if (pstOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u32PortId]->stFrameData;

            if (pstFrameData->ePhylayoutType == NORMAL_FRAME_DATA)
            {
                MI_U32 u32OrigOutputWidth = pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width;
                MI_U32 u32OrigOutputHeight = 0;

                if (pstPortRes->stOutputSizeAlign.u16Width)
                {
                    u32OrigOutputWidth =
                        (pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Width + pstPortRes->stOutputSizeAlign.u16Width - 1)
                        / pstPortRes->stOutputSizeAlign.u16Width * pstPortRes->stOutputSizeAlign.u16Width;
                }
                u32OrigOutputHeight = pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Height;
                if (pstPortRes->stOutputSizeAlign.u16Height)
                {
                    u32OrigOutputHeight =
                        (pstPortRes->stOrigOutPutParam.stSCLOutputSize.u16Height + pstPortRes->stOutputSizeAlign.u16Height - 1)
                        / pstPortRes->stOutputSizeAlign.u16Height * pstPortRes->stOutputSizeAlign.u16Height;
                }

                if (pstPortRes->bEnable == FALSE || pstPortRes->stOrigOutPutParam.ePixelFormat != pstFrameData->ePixelFormat
                    || pstFrameData->u16Width != u32OrigOutputWidth || pstFrameData->u16Height != u32OrigOutputHeight)
                {
                    pstOutputTask->bRewindOutputPortBuf[u32PortId] = TRUE;
                }
            }
        }
    }
}

static inline MI_BOOL _MI_SCL_PASS_NeedDropTask(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u8PortId = 0;
    MI_BOOL bNeedDrop = FALSE;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = NULL;

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] && pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop)
        {
            return TRUE;
        }
    }

    bNeedDrop = !pstChnRes->bStart;

    if (pstDevRes->pstCmdQInf)
    {
        MI_U8 u8NodeId = 0;
        MI_U16 u16TaskFence = pstOutputTask->u16TaskFence;

        for (u8NodeId = 0; u8NodeId < MI_SCL_DROP_FENCE_MAX_NUM; u8NodeId++)
        {
            if (pstDevRes->stSclDropFence[u8NodeId].bStatus == TRUE)
            {
                if (u16TaskFence == pstDevRes->stSclDropFence[u8NodeId].u16DropFence
                    || u16TaskFence == pstDevRes->stSclDropFence[u8NodeId].u16DropFence + 1)
                {
                    pstDevRes->stSclDropFence[u8NodeId].bStatus = FALSE;
                    return TRUE;
                }
                if (u16TaskFence > pstDevRes->stSclDropFence[u8NodeId].u16DropFence)
                {
                    DBG_WRN(924, "DROP Fence %d missed, maybe picture is bad\n", pstDevRes->stSclDropFence[u8NodeId].u16DropFence);
                    pstDevRes->stSclDropFence[u8NodeId].bStatus = FALSE;
                    pstDevRes->stSclDropFence[u8NodeId].u16DropFence = 0;
                }
            }
        }
    }
    else
    {
        pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
        if ((pstSclIsrAttr->eSclIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP)
            || pstSclIsrAttr->eSclIrqStatus == (E_MHAL_SCL_IRQ_VSYNC | E_MHAL_SCL_IRQ_FRAMEDONE))
        {
            return TRUE;
        }
    }

    return bNeedDrop;
}

static inline MI_S32 _MI_SCL_PASS_CalcRdmaSwCrop(MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo, MI_SCL_IMPL_InputRes_t *pstSclInputRes,
                                                 MI_SYS_WindowRect_t *pstOutputCropWin)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_WindowRect_t stSwCropWin;
    MI_U16 u16InputWAlign = pstInputBuffInfo->stPixelWHAlign.u16Width;
    MI_SYS_WindowRect_t *pstOrgInputRect =
        pstSclInputRes->bSetInputCrop == TRUE ? &pstSclInputRes->stOrgInputRect : &pstSclInputRes->stInputRect;

    stSwCropWin = *pstOrgInputRect;
    stSwCropWin.u16X = MI_SCL_ALIGN_DOWN(stSwCropWin.u16X, u16InputWAlign);
    stSwCropWin.u16Y = MI_SCL_ALIGN_DOWN(stSwCropWin.u16Y, 2);
    stSwCropWin.u16Width =
        (pstOrgInputRect->u16X + stSwCropWin.u16Width - 1 + u16InputWAlign - stSwCropWin.u16X) / u16InputWAlign * u16InputWAlign;
    stSwCropWin.u16Height = (pstOrgInputRect->u16Y + stSwCropWin.u16Height + 1 - stSwCropWin.u16Y) / 2 * 2;
    s32Ret = MI_SCL_CHECK_CropValid(&stSwCropWin, &pstInputBuffInfo->stBufferRect);

    pstOutputCropWin->u16X = pstOrgInputRect->u16X - stSwCropWin.u16X;
    pstOutputCropWin->u16Y = pstOrgInputRect->u16Y - stSwCropWin.u16Y;
    pstOutputCropWin->u16Width = pstOrgInputRect->u16Width;
    pstOutputCropWin->u16Height = pstOrgInputRect->u16Height;
    pstSclInputRes->stInputRect = stSwCropWin;

    return s32Ret;
}

static inline void _MI_SCL_PASS_SaveTaskPrivateData(mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                    MI_BOOL bHasCmdq, MI_U32 u32CurSubIndex, MI_U32 u32FrameDoneCnt)
{
    if (bHasCmdq)
    {
        pstInputTask->pInputTaskDrvPrivData = (void *)u32CurSubIndex;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)u32CurSubIndex;
    }
    else
    {
        pstInputTask->pInputTaskDrvPrivData = (void *)u32FrameDoneCnt;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)u32FrameDoneCnt;
    }
}

static inline void _MI_SCL_PASS_SetRootIsFrameSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 u32PortId = 0;
    MI_BOOL bFrame = MI_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect);

    for (u32PortId = 0; u32PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u32PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId] && bFrame)
        {
            pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64SidebandMsg = MI_SCL_SIDEBAND_MSG_ROOT_FRAME(1);
        }
    }
}

inline MI_S32 MI_SCL_PASS_Lock(MI_U32 devId, MI_U32 chnId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[devId];

    if (devId < MI_SCL_DEV_MAX_NUM && MI_SCL_CHN_CREATED(devId, chnId))
    {
        CamOsRwsemDownRead(pstDevRes->pstChnnRwMutex[chnId]);
        return MI_SUCCESS;
    }

    DBG_ERR(1152, "dev%d chn%d nocreate\n", devId, chnId);
    return MI_ERR_SCL_INVALID_CHNID;
}

inline MI_S32 MI_SCL_PASS_UnLock(MI_U32 devId, MI_U32 chnId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[devId];

    if (devId < MI_SCL_DEV_MAX_NUM && MI_SCL_CHN_CREATED(devId, chnId))
    {
        CamOsRwsemUpRead(pstDevRes->pstChnnRwMutex[chnId]);
        return MI_SUCCESS;
    }

    DBG_ERR(1165, "dev%d chn%d nocreate\n", devId, chnId);
    return MI_ERR_SCL_INVALID_CHNID;
}

mi_sys_TaskPrepareRes_e MI_SCL_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                          mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    mi_sys_TaskPrepareRes_e ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_SCL_IMPL_InputRes_t *pstInputPortRes = NULL;
    MI_SYS_WindowRect_t stOutputCropWin = {0, 0, 0, 0};
    MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo = NULL;

    MI_SCL_BUGON(1191, !pstBufConfig);
    MI_SCL_BUGON(1192, !pstInputTask);
    if (pUsrData == NULL)
    {
        DBG_ERR(1193, "null pointer err\n");
        return MI_ERR_SCL_NULL_PTR;
    }

    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1195, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u32ChnId);
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_DEBUG_CallBackEnterFuncDbg(&pstChnDebugInfo->stPrePareFuncDbg);

    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL || pstChnRes->bStart != TRUE)
    {
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_LOOP, 1211, "maxinputnum %d, inputbufinfo %px, bStart %d \n",
                   pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    if (_MI_SCL_PASS_CheckWorkingAtomOverRange(pstDevRes, pstChnRes))
    {
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }

    pstInputPortRes = &pstChnRes->stInputPortRes[0];
    pstInputBuffInfo = &pstInputPortRes->stInputBuffInfo;
    if (MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(pstChnRes, pstInputTask, pstInputBuffInfo) != MI_SUCCESS)
    {
        DBG_ERR(1227, "Dev%d chn%d TransInTaskToCommonBufferInfo FAIL\n", pstDevRes->devId, pstInputTask->u32ChnId);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    if (MI_SCL_CHECK_InputBufferInfo(pstChnRes, pstInputBuffInfo) == FALSE)
    {
        DBG_WRN(1236, "Dev%d chn%d inport%d check InBuffInfo fail\n", pstDevRes->devId, pstInputTask->u32ChnId, pstInputPortRes->InputPortId);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    _MI_SCL_PASS_CopySaveUserConfig(pstChnRes);
    _MI_SCL_PASS_ParseInPutPortSideBandMsg(pstInputTask, pstChnRes, pstInputBuffInfo->ePixelFormat);
    _MI_SCL_PASS_ParseOutPutPortSideBandMsg(NULL, pstDevRes, pstChnRes);
    _MI_SCL_PASS_StInputRectConfig(pstChnRes);

    if (MI_SCL_PLATFORM_SupportRdmaCrop(pstChnRes->eSrcSelect, pstInputPortRes->stBindSetting.u32BindMode, pstInputBuffInfo->eCompressMode)
        == TRUE)
    {
        if (_MI_SCL_PASS_CalcRdmaSwCrop(pstInputBuffInfo, pstInputPortRes, &stOutputCropWin) != MI_SUCCESS)
        {
            DBG_WRN(1263, "chn%d contentcropwin  param invalid \n", pstInputTask->u32ChnId);
        }
    }

    if (MI_SCL_CHECK_InputSizeValid(pstChnRes->eSrcSelect, pstInputBuffInfo->ePixelFormat, &pstInputPortRes->stInputRect) != MI_SUCCESS)
    {
        DBG_ERR(1272, "Dev%d chn%d inport%d InputSize check fail \n", pstDevRes->devId, pstInputTask->u32ChnId, pstInputPortRes->InputPortId);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    _MI_SCL_PASS_StOutputRectConfig(pstChnRes, stOutputCropWin);
    _MI_SCL_PASS_OutPutBufferConfig(pstChnRes, pstInputTask, pstBufConfig);
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1291, "flow \n");
    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;

EXIT:
    MI_SCL_DEBUG_PrepareInputTask(pstChnRes, pstInputTask, &ePrePareTaskStatus);
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);

    return ePrePareTaskStatus;
}

mi_sys_TaskPrepareRes_e MI_SCL_PASS_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                                mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    mi_sys_TaskPrepareRes_e eTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;

    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1317, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u32ChnId);
    MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo(pstChnRes, pstOutputTask, pstChnRes->stOutputPortRes);
    _MI_SCL_PASS_ParseOutPutPortSideBandMsg(pstOutputTask, pstDevRes, pstChnRes);

    if (MI_SCL_CHECK_OutputBufferInfo(pstOutputTask, pstDevRes, pstChnRes) != MI_SUCCESS)
    {
        eTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    }
    else
    {
        _MI_SCL_PASS_SetOutputBufferInfoGradient(pstOutputTask, pstChnRes, TRUE);
        _MI_SCL_PASS_NotifyRingHeight(pstOutputTask);
        _MI_SCL_PASS_CopyInputToOutputBufferInfo(pstInputTask, pstOutputTask);
        _MI_SCL_PASS_SetRootIsFrameSideBandMsg(pstOutputTask, pstChnRes);
    }

    if (eTaskStatus != E_MI_SYS_TASK_PREPARE_DROP && MI_SCL_CHECK_OutputTaskAllRewind(pstOutputTask))
    {
        eTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        DBG_WRN(1351, "dev%d chn%d fence%d OutTask allrewind drop \n", pstChnRes->devId, pstChnRes->chnId, pstOutputTask->u16TaskFence);
    }

    MI_SCL_DEBUG_PrepareOutTaskMetaInfo(pstChnRes, pstOutputTask, &eTaskStatus);
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1358, "flow \n");
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);

    return eTaskStatus;
}

mi_sys_TaskStatus_e MI_SCL_PASS_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                 mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_SCL_PORT portId = 0;
    MI_BOOL bAllFrameRateCtl = FALSE;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_SCL_IMPL_InputRes_t *pstInputRes = NULL;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = NULL;
    MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo = NULL;

    MI_SCL_BUGON(1382, !pstInputTask);
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1384, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u32ChnId);
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    MI_SCL_DEBUG_CallBackEnterFuncDbg(&pstChnDebugInfo->stEnqueFuncDbg);
    MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_TASK_TIME, 1394,
               "scl devid %d, chnid %d, enqueue time %llu, phyaddr %llu\n", pstDevRes->devId, pstInputTask->u32ChnId,
               pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime, pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);
    pstDevRes->pstCmdQInf = pstMHALCMDQ;

    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL)
    {
        DBG_ERR(1405, "maxinNum%d inbufinfo%px chn bstart %d\n", pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0],
                pstChnRes->bStart);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    pstInputRes = &pstChnRes->stInputPortRes[0];
    pstInputBuffInfo = &pstInputRes->stInputBuffInfo;
    if (MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(pstChnRes, pstInputTask, pstInputBuffInfo) != MI_SUCCESS)
    {
        DBG_ERR(1416, "Dev%d chn%d TransInTaskToCommonBufInfo FAIL\n", pstDevRes->devId, pstInputTask->u32ChnId);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (MI_SCL_DRVCFG_InputConfig(pstChnRes, pstInputBuffInfo) != MI_SUCCESS)
    {
        DBG_ERR(1424, "Dev%d chn%d InputConfig fail \n", pstDevRes->devId, pstChnRes->chnId);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (pstOutputTask == NULL)
    {
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_LOOP, 1439, "output task %px \n", pstOutputTask);
        pstChnDebugInfo->u32EnqueOutTaskNullCnt++;
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    _MI_SCL_PASS_SaveTaskPrivateData(pstInputTask, pstOutputTask, pstMHALCMDQ != NULL, 0, pstSclIsrAttr->u32FrameDoneCnt);

    if (!_MI_SCL_PASS_HaveOutputBuffer(pstChnRes, pstOutputTask, &bAllFrameRateCtl))
    {
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_LOOP, 1451, "all output not get output buffer, drop \n");
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstSclOutputPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstOutputTask->pastOutputPortBufInfo[portId])
        {
            MI_SCL_DRVCFG_OutputAttrConfig(pstChnRes, pstSclOutputPortRes, pstOutputTask);
        }
    }

    _MI_SCL_PASS_Process(pstDevRes->devId, pstInputTask->u32ChnId, pstInputBuffInfo, pstOutputTask);

    if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME1)
    {
        MI_SCL_PASS_SetEnqueueMsg(pstDevRes->devId, pstChnRes->chnId, TRUE);
    }

    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1484, "flow \n");
    CamOsAtomicIncReturn(&pstChnRes->stAtomTask);
    eTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    MI_SCL_DEBUG_EnqueOutputTask(pstChnRes, eTaskStatus);
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);

    return eTaskStatus;
}

MI_S32 MI_SCL_PASS_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                    mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_U32 u32ChannelId = pstInputTask->u32ChnId;

    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1513, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, u32ChannelId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, u32ChannelId);
    pstChnDbgInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_DEBUG_CallBackEnterFuncDbg(&pstChnDbgInfo->stBarierFuncDbg);

    if (pstChnRes->bUseDMA == TRUE)
    {
        MI_SCL_DRVCFG_WaitDone(pstChnRes, pstMHALCMDQ);
        MI_SCL_DRVCFG_RgnBarrier(pstChnRes, pstOutputTask, pstMHALCMDQ);
        pstChnRes->bUseDMA = FALSE;
    }
    else
    {
        DBG_WRN(1530, "no Scl port enable\n");
    }

    MI_SCL_DEBUG_BarrierInputTask(pstChnRes);
    MI_SCL_PASS_UnLock(pstDevRes->devId, u32ChannelId);

    return MI_SUCCESS;
}

mi_sys_TaskStatus_e MI_SCL_PASS_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                     MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    MI_SCL_BUGON(1562, !pstInputTask);
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1564, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u32ChnId);
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_DEBUG_CallBackEnterFuncDbg(&pstChnDebugInfo->stCheckInFuncDbg);

    if (_MI_SCL_PASS_IsFrameDone(pstChnRes, pstMHALCMDQ, pstInputTask->u16TaskFence, pstInputTask->pInputTaskDrvPrivData) == TRUE)
    {
        eStatus = E_MI_SYS_TASK_DONE;
    }

    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);

    return eStatus;
}

mi_sys_TaskStatus_e MI_SCL_PASS_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                 void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_DONE;
    MI_U64 u64SclEndTime = 0;

    MI_SCL_BUGON(1600, !pstInputTask);
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1602, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u32ChnId);
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_DEBUG_DequeInputTask(pstChnRes, pstInputTask);
    MI_SCL_GET_TIME_US(u64SclEndTime);
    MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_TASK_TIME, 1614,
               "scl devid %d, chnid %d, dequeue time %llu, phyaddr %llu\n", pstDevRes->devId, pstInputTask->u32ChnId, u64SclEndTime,
               pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u32ChnId);

    return eStatus;
}

mi_sys_TaskStatus_e MI_SCL_PASS_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                      MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;

    MI_SCL_BUGON(1636, !pstOutputTask);
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1638, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstOutputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstOutputTask->u32ChnId);
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_DEBUG_CallBackEnterFuncDbg(&pstChnDebugInfo->stCheckOutFuncDbg);

    if (_MI_SCL_PASS_IsLowLatencyDone(pstChnRes, pstOutputTask))
    {
        eStatus = E_MI_SYS_TASK_PARTIAL_DONE;
    }
    else if (_MI_SCL_PASS_IsFrameDone(pstChnRes, pstMHALCMDQ, pstOutputTask->u16TaskFence, pstOutputTask->pOutputTaskDrvPrivData) == TRUE)
    {
        MI_SCL_DRVCFG_RgnNotifyDone(pstChnRes, pstOutputTask);
        if (_MI_SCL_PASS_NeedDropTask(pstDevRes, pstChnRes, pstOutputTask))
        {
            eStatus = E_MI_SYS_TASK_DROP;
        }
        else
        {
            _MI_SCL_PASS_NeedDropOutputBuff(pstDevRes, pstChnRes, pstOutputTask);
            eStatus = E_MI_SYS_TASK_DONE;
        }
    }

    MI_SCL_DEBUG_CheckOutputTask(pstChnRes, pstOutputTask, eStatus);
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstOutputTask->u32ChnId);

    return eStatus;
}

mi_sys_TaskStatus_e MI_SCL_PASS_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                  void *pUsrData)
{
    MI_SCL_IMPL_ChnRes_t *pstChnRes = NULL;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DONE;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = NULL;
    MI_U32 u8PortId = 0;

    MI_SCL_BUGON(1711, !pstOutputTask);
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1713, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstOutputTask->u32ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstOutputTask->u32ChnId);
    pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_DEBUG_CallBackEnterFuncDbg(&pstChnDebugInfo->stDequeFuncDbg);

    if (CamOsAtomicRead(&pstChnRes->stAtomTask) == 0)
    {
        DBG_ERR(1724, "atom==0 drop task\n");
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    CamOsAtomicDecReturn(&pstChnRes->stAtomTask);
    if (CamOsAtomicRead(&pstChnRes->stAtomTask) == 0)
    {
        pstChnDebugInfo->u32Atom0Cnt++;
    }

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            MI_SCL_DRVCFG_GetQpHistogram(pstChnRes, u8PortId);
        }
    }
    _MI_SCL_PASS_SetOutputBufferInfoGradient(pstOutputTask, pstChnRes, FALSE);
    _MI_SCL_PASS_SetPts(pstChnRes, pstOutputTask);

EXIT:
    MI_SCL_DEBUG_DequeOutputTask(pstChnRes, pstOutputTask);
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstOutputTask->u32ChnId);

    return eTaskStatus;
}

MI_S32 MI_SCL_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                   mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_SCL_CHECK_DevChnCreate(pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId) == MI_SUCCESS
        && pstChnCurInputPort->u32PortId < MI_SCL_INPUT_PORT_MAX_NUM)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId];
        MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u32ChnId];
        MI_SCL_IMPL_DevRes_t *pstSubDevRes = NULL;
        MI_SCL_IMPL_ChnRes_t *pstSubChnRes = NULL;
        MI_U32 u32SubDevIndex = 0;

        MI_SCL_IMPL_LockChn(pstChnRes);
        if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            if (MI_SCL_PLATFORM_SupportInputImiEmiMode(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_JPD)
                {
                    DBG_ERR(1783, "Dev%d src%d inbindmodule%d only Support realtime bind from JPD \n", pstDevRes->devId,
                            pstChnRes->eSrcSelect, pstChnPeerOutputPort->eModId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
                pstDevRes->bUsePreDevSram = TRUE;
                pstDevRes->u32UsePreDevSramChnNum++;
            }
            else if (MI_SCL_PLATFORM_SupportInputIspRealTime(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_ISP || pstChnPeerOutputPort->u32PortId != 0)
                {
                    DBG_ERR(1797, "Dev%d src%d inbindmodule%d port%d only Support realtime bind from ISP port0 \n", pstDevRes->devId,
                            pstChnRes->eSrcSelect, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32PortId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
            }
            else if (MI_SCL_PLATFORM_SupportInputYuvRealTime(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF)
                {
                    DBG_ERR(1809, "Dev%d src%d inbindmodule%d port%d only Support realtime bind from vif port0\n", pstDevRes->devId,
                            pstChnRes->eSrcSelect, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u32PortId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
            }
            else
            {
                DBG_ERR(1819, "Dev%d src%d no support realtime bind \n", pstDevRes->devId, pstChnRes->eSrcSelect);
                s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                goto EXIT;
            }
            pstDevRes->bNeedIndividual = FALSE;
        }
        else if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            if (!MI_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect))
            {
                DBG_ERR(1831, "Dev%d src%d no support framemode bind \n", pstDevRes->devId, pstChnRes->eSrcSelect);
                s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                goto EXIT;
            }
            pstDevRes->bNeedIndividual = TRUE;
        }
        else
        {
            DBG_ERR(1841, "no support bind mode %d \n", pstBindSetting->u32BindMode);
        }

        for (u32SubDevIndex = 0; u32SubDevIndex < pstDevRes->u32MultiDevNum; u32SubDevIndex++)
        {
            pstSubDevRes = &g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[u32SubDevIndex]];
            pstSubChnRes = g_stSclModRes.stDevRes[pstSubDevRes->devId].pstChnRes[pstChnCurInputPort->u32ChnId];
            memcpy(&pstSubChnRes->stInputPortRes[pstChnCurInputPort->u32PortId].stBindModeInfo, pstChnPeerOutputPort,
                   sizeof(mi_sys_BindChnPort_t));
            memcpy(&pstSubChnRes->stInputPortRes[pstChnCurInputPort->u32PortId].stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
        }

    EXIT:
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(1858, "dev%d chn%d port%d not support or created\n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId,
                pstChnCurInputPort->u32PortId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                            mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    if (MI_SCL_CHECK_DevChnCreate(pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId) == MI_SUCCESS
        && pstChnCurInputPort->u32PortId < MI_SCL_INPUT_PORT_MAX_NUM)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnCurInputPort->u32DevId];
        MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u32ChnId];
        MI_SCL_IMPL_DevRes_t *pstSubDevRes = NULL;
        MI_SCL_IMPL_ChnRes_t *pstSubChnRes = NULL;
        MI_U32 u32SubDevIndex = 0;

        MI_SCL_IMPL_LockChn(pstChnRes);
        pstDevRes->u8InitAtomValue = MI_SCL_DEFAULT_ATOM_VALUE;
        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_JPD)
        {
            if (pstDevRes->u32UsePreDevSramChnNum)
            {
                pstDevRes->u32UsePreDevSramChnNum--;
            }
            if (pstDevRes->u32UsePreDevSramChnNum == 0)
            {
                pstDevRes->bUsePreDevSram = FALSE;
            }
        }

        for (u32SubDevIndex = 0; u32SubDevIndex < pstDevRes->u32MultiDevNum; u32SubDevIndex++)
        {
            pstSubDevRes = &g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[u32SubDevIndex]];
            pstSubChnRes = g_stSclModRes.stDevRes[pstSubDevRes->devId].pstChnRes[pstChnCurInputPort->u32ChnId];
            memset(&pstSubChnRes->stInputPortRes[pstChnCurInputPort->u32PortId].stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
            memset(&pstSubChnRes->stInputPortRes[pstChnCurInputPort->u32PortId].stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
            pstSubChnRes->stInputPortRes[pstChnCurInputPort->u32PortId].stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        }
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_WRN(1914, "dev%d chn%d port%d not support or created\n", pstChnCurInputPort->u32DevId, pstChnCurInputPort->u32ChnId,
                pstChnCurInputPort->u32PortId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_U32 u32SubDevIndex = 0;

    switch (pstBindSetting->u32BindMode)
    {
        case E_MI_SYS_BIND_TYPE_REALTIME:
        case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
        case E_MI_SYS_BIND_TYPE_HW_RING:
            if (pstChnPeerInputPort->eModId != E_MI_MODULE_ID_VENC)
            {
                DBG_ERR(1939, "port%d peermodule %d only realtime connect to venc\n", pstChnCurOutputPort->u32PortId,
                        pstChnPeerInputPort->eModId);
            }
            break;
        default:
            break;
    }

    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId)
        == MI_SUCCESS)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId];
        MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[pstChnCurOutputPort->u32ChnId];
        MI_SCL_IMPL_DevRes_t *pstSubDevRes = NULL;
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = NULL;

        MI_SCL_IMPL_LockChn(pstChnRes);
        for (u32SubDevIndex = 0; u32SubDevIndex < pstDevRes->u32MultiDevNum; u32SubDevIndex++)
        {
            pstSubDevRes = &g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[u32SubDevIndex]];
            pstOutputPortRes = &g_stSclModRes.stDevRes[pstSubDevRes->devId]
                                    .pstChnRes[pstChnCurOutputPort->u32ChnId]
                                    ->stOutputPortRes[pstChnCurOutputPort->u32PortId];
            memcpy(&pstOutputPortRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
            memcpy(&pstOutputPortRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));

            if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
            {
                if (pstOutputPortRes->u8SclId < MI_SCL_HWSCL_MAX_NUM
                    && MI_SCL_PLATFORM_SupportOutputImi(pstOutputPortRes->stOrigOutPutParam.ePixelFormat))
                {
                    if (pstChnPeerInputPort->u32DevId == MI_SCL_VENC_JPE_DEV_ID)
                    {
                        pstSubDevRes->u8InitAtomValue = 1;
                    }
                }
                else
                {
                    DBG_ERR(1968, "Dev%d chn%d port%d scl%d pixel %d err\n", pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
                            pstChnCurOutputPort->u32PortId, pstOutputPortRes->u8SclId, pstOutputPortRes->stOrigOutPutParam.ePixelFormat);
                }
            }
        }
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(1983, "dev%d chn%d port%d not support or created\n", pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
                pstChnCurOutputPort->u32PortId);
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                             mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_U32 u32SubDevIndex = 0;

    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId)
        == MI_SUCCESS)
    {
        MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u32DevId];
        MI_SCL_IMPL_ChnRes_t *pstChnRes = pstDevRes->pstChnRes[pstChnCurOutputPort->u32ChnId];
        MI_SCL_IMPL_DevRes_t *pstSubDevRes = NULL;
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = NULL;

        MI_SCL_IMPL_LockChn(pstChnRes);
        for (u32SubDevIndex = 0; u32SubDevIndex < pstDevRes->u32MultiDevNum; u32SubDevIndex++)
        {
            pstSubDevRes = &g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[u32SubDevIndex]];
            pstOutputPortRes = &g_stSclModRes.stDevRes[pstSubDevRes->devId]
                                    .pstChnRes[pstChnCurOutputPort->u32ChnId]
                                    ->stOutputPortRes[pstChnCurOutputPort->u32PortId];
            if (pstOutputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME
                && pstOutputPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_VENC && pstOutputPortRes->bEnable == TRUE
                && pstOutputPortRes->stBindModeInfo.u32DevId == MI_SCL_VENC_JPE_DEV_ID)
            {
                pstSubDevRes->u32MaxSclSramSize[pstOutputPortRes->u8SclId] = 0;
                MI_SCL_PASS_FindSclJpegSramMaxSize(pstSubDevRes->devId, pstChnCurOutputPort->u32PortId);
            }
            pstSubDevRes->u8InitAtomValue = MI_SCL_DEFAULT_ATOM_VALUE;
            memset(&pstOutputPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
            memset(&pstOutputPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
            pstOutputPortRes->stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
            pstOutputPortRes->stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        }
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_WRN(2040, "dev%d chn%d port%d not support or created \n", pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId,
                pstChnCurOutputPort->u32PortId);
    }

    return MI_SUCCESS;
}

#endif
