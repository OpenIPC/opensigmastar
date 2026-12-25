#ifdef MI_SCL_IMPL_C

#define MI_SCL_GET_FIELD_VALUE(value, startbit, bitcnt) (((value) >> (startbit)) & ((1ULL << (bitcnt)) - 1))
#define MI_SCL_SIDEBAND_MSG_TYPE(u64Msg)                ((u64Msg) >> 60)
#define MI_SCL_SIDEBAND_MSG_ACKED                       (1ULL << 59)
#define MI_SCL_SIDEBAND_MSG_TYPE_PREFER_CROP_RECT       1
#define MI_SCL_SIDEBAND_MSG_TYPE_PREFER_ALIGN           3
#define MI_SCL_SIDEBAND_MSG_ENQUEUE(bEnqueue)           ((4ULL << 60) | (bEnqueue))
#define MI_SCL_SIDEBAND_MSG_ROOT_FRAME(bFrame)          ((5ULL << 60) | (bFrame))

#define MI_SCL_PASS_GET_CHNRES(DevId, ChnId) (g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId])
#define MI_SCL_PASS_TIME_US(stTime)          ((MI_U64)(stTime).nSec * 1000000 + (stTime).nNanoSec / 1000)

#define MI_SCL_PASS_LEVEL_LOG(eLevel, line, fmt, args...)                                 \
    do                                                                                    \
    {                                                                                     \
        if ((eLevel) == MI_DBG_ERR)                                                       \
        {                                                                                 \
            MI_PRINT(MI_DBG_KMSG, MI_DBG_KMSG, "\001" "7", "\x1b[1;37m", line, fmt, ##args); \
        }                                                                                 \
        else if ((eLevel) == MI_DBG_KMSG)                                                 \
        {                                                                                 \
            MI_PRINT(MI_DBG_KMSG, MI_DBG_KMSG, "\001" "7", "\x1b[1;37m", line, fmt, ##args); \
        }                                                                                 \
    } while (0)

#define MI_SCL_PASS_SRC_IS_FRAME_MODE(eSrc)                                                                  \
    ((eSrc) == E_MI_SCL_SRC_FROM_RDMA0 || (eSrc) == E_MI_SCL_SRC_FROM_RDMA1 || (eSrc) == E_MI_SCL_SRC_FROM_RDMA2 \
     || (eSrc) == E_MI_SCL_SRC_FROM_RDMA_ROT || (eSrc) == E_MI_SCL_SRC_FROM_RDMA_MAP)

MI_SCL_IMPL_DebugfsOps_t *MI_SCL_PASS_GetDebugProcfsOps(void)
{
    return gp_stSclModDbgParams ? gp_stSclModDbgParams->pstSclDebugfsOps : NULL;
}

static MI_S32 _MI_SCL_PASS_ParseInPutPortSideBandMsg(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                                                     MI_SYS_PixelFormat_e eInputPixel)
{
    MI_U64 *pu64SideBandMsg;
    MI_SYS_PixelFormat_e eMsgPixel;
    MI_U8 u8PortId;

    for (u8PortId = 0; u8PortId < MI_SCL_INPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstInputTask->pastInputPortBufInfo[u8PortId])
        {
            pu64SideBandMsg = &pstInputTask->pastInputPortBufInfo[u8PortId]->u64SidebandMsg;
            if (MI_SCL_SIDEBAND_MSG_TYPE(*pu64SideBandMsg) == MI_SCL_SIDEBAND_MSG_TYPE_PREFER_CROP_RECT)
            {
                pstChnRes->stChnZoomCropWin.u16X = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 0, 13);
                pstChnRes->stChnZoomCropWin.u16Y = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 13, 12);
                pstChnRes->stChnZoomCropWin.u16Width = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 25, 13);
                pstChnRes->stChnZoomCropWin.u16Height = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 38, 12);
                eMsgPixel = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 50, 8);
                if (eInputPixel != eMsgPixel)
                {
                    DBG_WRN(101, "dev %d ,chn %d, InputPixel[%d] noteq SideBandMsgInputPixel[%d] \n", pstChnRes->devId, pstChnRes->chnId,
                            eInputPixel, eMsgPixel);
                }
                *pu64SideBandMsg = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 59, 1);
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_ParseOutPutPortSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_DevRes_t *pstDevRes,
                                                      MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_OutputRes_t *pstSclPortRes;
    MI_SYS_FrameBufExtraConfig_t stFrameBufAlignCfg;
    MI_U64 u64SideBandMsg = 0;
    MI_U64 u64SideBandMsgType;
    MI_SCL_PORT portId;
    MI_U8 u8Yuv420Walign;
    MI_U8 u8Yuv420Halign;
    MI_U8 u8Yuv422Walign;
    MI_U8 u8Yuv422Halign;
    MI_U8 u8RamWalign;
    MI_U8 u8RamHalign;
    MI_U8 u8WidthAlign;
    MI_U8 u8HeightAlign;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        pstSclPortRes = &pstChnRes->stOutputPortRes[portId];
        if (pstSclPortRes->bEnable == TRUE)
        {
            g_mi_sys_internal_apis.mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstChnRes->chnId, 0, portId, &u64SideBandMsg);
            u64SideBandMsgType = MI_SCL_SIDEBAND_MSG_TYPE(u64SideBandMsg);
            MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_SIDEBAND, 138, "Dev %d PassPortId %d sidebandmsg %llx, type %llx \n",
                       pstDevRes->devId, portId, u64SideBandMsg, u64SideBandMsgType);
            if (u64SideBandMsgType == MI_SCL_SIDEBAND_MSG_TYPE_PREFER_ALIGN)
            {
                u8WidthAlign = 1;
                u8HeightAlign = 1;
                CamOsMemset(&stFrameBufAlignCfg, 0, sizeof(stFrameBufAlignCfg));
                if (MI_SCL_SIDEBAND_MSG_TYPE(u64SideBandMsg) != MI_SCL_SIDEBAND_MSG_TYPE_PREFER_ALIGN)
                {
                    MI_SYS_Proc_BugOn(149);
                }
                u8Yuv422Walign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 24, 8);
                u8Yuv422Halign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 16, 8);
                u8Yuv420Walign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 8, 8);
                u8Yuv420Halign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 0, 8);
                u8RamWalign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 40, 8);
                u8RamHalign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 32, 8);
                u8Yuv422Walign = u8Yuv422Walign ? u8Yuv422Walign : 1;
                u8Yuv422Halign = u8Yuv422Halign ? u8Yuv422Halign : 1;
                u8Yuv420Walign = u8Yuv420Walign ? u8Yuv420Walign : 1;
                u8Yuv420Halign = u8Yuv420Halign ? u8Yuv420Halign : 1;
                u8RamWalign = u8RamWalign ? u8RamWalign : 1;
                u8RamHalign = u8RamHalign ? u8RamHalign : 1;
                MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_SIDEBAND, 158,
                           "port pixel%d 420W/H align(%dx%d), 422W/H align(%dx%d) RamBufAlign (%dx%d)\n",
                           pstSclPortRes->stOutPutParam.ePixelFormat, u8Yuv420Walign, u8Yuv420Halign, u8Yuv422Walign, u8Yuv422Halign, u8RamWalign,
                           u8RamHalign);
                if (pstSclPortRes->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    u8WidthAlign = u8Yuv420Walign;
                    u8HeightAlign = u8Yuv420Halign;
                }
                else if (pstSclPortRes->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                {
                    u8WidthAlign = u8Yuv422Walign;
                    u8HeightAlign = u8Yuv422Halign;
                }
                MI_SCL_CHECK_OutputSizeAlign(pstSclPortRes, u8WidthAlign, u8HeightAlign);
                pstSclPortRes->stOutputSizeBufAlign.u16BufHAlignment = u8RamWalign;
                pstSclPortRes->stOutputSizeBufAlign.u16BufVAlignment = u8RamHalign;
                if (pstOutputTask && pstOutputTask->pastOutputPortBufInfo[portId])
                {
                    pstOutputTask->pastOutputPortBufInfo[portId]->u64SidebandMsg |= MI_SCL_SIDEBAND_MSG_ACKED;
                }
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_CheckWorkingAtomOverRange(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_BOOL bFrameBind = FALSE;
    MI_S32 s32AtomTask;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstChnRes->stOutputPortRes[i].bEnable == TRUE && pstChnRes->stOutputPortRes[i].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            bFrameBind = TRUE;
            break;
        }
    }
    if (bFrameBind == TRUE)
    {
        s32AtomTask = CamOsAtomicRead(&pstChnRes->stAtomTask);
        if (s32AtomTask >= pstDevRes->u8InitAtomValue)
        {
            MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_LOOP, 234, "u32AtomTask = %d, Init %d, rewind\n", s32AtomTask,
                       pstDevRes->u8InitAtomValue);
            return TRUE;
        }
    }

    return FALSE;
}

static MI_S32 _MI_SCL_PASS_NotUserCropConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_WindowRect_t *pstCropWin)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;

    if (HAL_SCL_PLATFORM_SupportRdmaCrop(pstChnRes->eSrcSelect, pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode,
                                         pstChnRes->stInputPortRes[0].stInputBuffInfo.eCompressMode)
            == TRUE
        && !pstChnRes->stInputPortRes[0].bSetInputCrop)
    {
        CamOsMemcpy(&pstChnRes->stInputPortRes[0].stInputRect, pstCropWin, sizeof(MI_SYS_WindowRect_t));
    }
    else if (HAL_SCL_PLATFORM_SupportOutputCrop(pstChnRes->eSrcSelect))
    {
        for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
        {
            if (pstChnRes->stOutputPortRes[i].bEnable == TRUE)
            {
                if (!pstChnRes->stOutputPortRes[i].bUserSetOutPortCrop)
                {
                    CamOsMemcpy(&pstChnRes->stOutputPortRes[i].stOutPutParam.stSCLOutCropRect, pstCropWin, sizeof(MI_SYS_WindowRect_t));
                }
                else
                {
                    DBG_INFO(271, "chn %d output port %d, have use by user, cantnot use other crop", pstChnRes->chnId, i);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
            }
        }
    }
    else
    {
        DBG_INFO(280, "Dev%d chn%d Src%d inbindmode%d no support in/out crop\n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect,
                 pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_PASS_StInputRectConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_InputRes_t *pstInputRes = &pstChnRes->stInputPortRes[0];
    MI_SCL_IMPL_CommonBuffInfo_t *pstBuffInfo = &pstInputRes->stInputBuffInfo;

    if (pstInputRes->bSetInputCrop == TRUE)
    {
        if (HAL_SCL_PLATFORM_SupportRdmaCrop(pstChnRes->eSrcSelect, pstInputRes->stBindSetting.u16BindMode, pstBuffInfo->eCompressMode) == TRUE)
        {
            CamOsMemcpy(&pstInputRes->stInputRect, &pstInputRes->stOrgInputRect, sizeof(MI_SYS_WindowRect_t));
        }
        else
        {
            DBG_WRN(305, "Dev%d chn%d src%d inbindmode%d compress%d no support incrop\n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect,
                    pstInputRes->stBindSetting.u16BindMode, pstBuffInfo->eCompressMode);
        }
    }
    else if (pstChnRes->stChnZoomCropWin.u16Width && pstChnRes->stChnZoomCropWin.u16Height)
    {
        if (_MI_SCL_PASS_NotUserCropConfig(pstChnRes, &pstChnRes->stChnZoomCropWin) != MI_SUCCESS)
        {
            DBG_WRN(315, "Dev%d chn%d, zoomcrop(%d,%d,%d,%d) no support\n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->stChnZoomCropWin.u16X,
                    pstChnRes->stChnZoomCropWin.u16Y, pstChnRes->stChnZoomCropWin.u16Width, pstChnRes->stChnZoomCropWin.u16Height);
        }
    }
    else if (pstBuffInfo->stContentCropRect.u16X != pstBuffInfo->stBufferRect.u16X
             || pstBuffInfo->stContentCropRect.u16Y != pstBuffInfo->stBufferRect.u16Y
             || pstBuffInfo->stContentCropRect.u16Width != pstBuffInfo->stBufferRect.u16Width
             || pstBuffInfo->stContentCropRect.u16Height != pstBuffInfo->stBufferRect.u16Height)
    {
        if (_MI_SCL_PASS_NotUserCropConfig(pstChnRes, &pstBuffInfo->stContentCropRect) != MI_SUCCESS)
        {
            DBG_INFO(328, "Dev %d, chn %d, setcontentcrop(%d,%d,%d,%d), bufferrect(%d,%d,%d,%d) no support crop \n", pstChnRes->devId,
                     pstChnRes->chnId, pstBuffInfo->stContentCropRect.u16X, pstBuffInfo->stContentCropRect.u16Y,
                     pstBuffInfo->stContentCropRect.u16Width, pstBuffInfo->stContentCropRect.u16Height, pstBuffInfo->stBufferRect.u16X,
                     pstBuffInfo->stBufferRect.u16Y, pstBuffInfo->stBufferRect.u16Width, pstBuffInfo->stBufferRect.u16Height);
        }
    }
    else
    {
        pstInputRes->stInputRect.u16X = 0;
        pstInputRes->stInputRect.u16Y = 0;
        pstInputRes->stInputRect.u16Width = pstBuffInfo->stBufferRect.u16Width;
        pstInputRes->stInputRect.u16Height = pstBuffInfo->stBufferRect.u16Height;
    }
    MI_SCL_CHECK_CropValid(&pstInputRes->stInputRect, &pstBuffInfo->stBufferRect);

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_StOutputRectConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_WindowRect_t stSwOutCrop)
{
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_U16 u16Align = 0;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstOutputRes = &pstChnRes->stOutputPortRes[i];
        if (pstOutputRes->bEnable == TRUE)
        {
            HAL_SCL_PLATFORM_GetHvspInWidthPixelAlign(&u16Align);
            if (!pstOutputRes->bUserSetOutPortCrop)
            {
                if (stSwOutCrop.u16Width && stSwOutCrop.u16Height)
                {
                    CamOsMemcpy(&pstOutputRes->stOutPutParam.stSCLOutCropRect, &stSwOutCrop, sizeof(MI_SYS_WindowRect_t));
                }
            }
            else
            {
                pstOutputRes->stOutPutParam.stSCLOutCropRect.u16X =
                    pstOutputRes->stOrigOutPutParam.stSCLOutCropRect.u16X
                    + (pstChnRes->stInputPortRes[0].stOrgInputRect.u16X - pstChnRes->stInputPortRes[0].stInputRect.u16X);
                pstOutputRes->stOutPutParam.stSCLOutCropRect.u16Y =
                    pstOutputRes->stOrigOutPutParam.stSCLOutCropRect.u16Y
                    + (pstChnRes->stInputPortRes[0].stOrgInputRect.u16Y - pstChnRes->stInputPortRes[0].stInputRect.u16Y);
            }
            pstOutputRes->stOutPutParam.stSCLOutCropRect.u16Width =
                ALIGN_UP_DIV(pstOutputRes->stOutPutParam.stSCLOutCropRect.u16Width, u16Align);
            MI_SCL_CHECK_CropValid(&pstOutputRes->stOutPutParam.stSCLOutCropRect, &pstChnRes->stInputPortRes[0].stInputRect);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_CopySaveUserConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 i;

    CamOsMemcpy(&pstChnRes->stInputPortRes[0].stInputRect, &pstChnRes->stInputPortRes[0].stOrgInputRect, sizeof(MI_SYS_WindowRect_t));
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        CamOsMemcpy(&pstChnRes->stOutputPortRes[i].stOutPutParam, &pstChnRes->stOutputPortRes[i].stOrigOutPutParam, sizeof(MI_SCL_OutPortParam_t));
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_FindSclJpegRamMaxSize(MI_SCL_DEV DevId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_U32 u32RamSize;
    MI_U32 ChnId;

    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(DevId) && MI_SCL_CHN_CREATED(DevId, ChnId))
        {
            pstOutputRes = &MI_SCL_PASS_GET_CHNRES(DevId, ChnId)->stOutputPortRes[PortId];
            if (pstOutputRes->bEnable == TRUE
                && MI_SCL_CHECK_IsOutputRealTimeJpeg(pstOutputRes->stBindSetting.u16BindMode, &pstOutputRes->stBindModeInfo))
            {
                u32RamSize = 0;
                MI_SCL_TRANS_GetSclRamSize(pstOutputRes->u16RingLineCnt, pstOutputRes->stOrigOutPutParam.ePixelFormat,
                                           &pstOutputRes->stOrigOutPutParam.stSCLOutputSize, 0, &pstOutputRes->stOutputSizeBufAlign, &u32RamSize);
                if (g_stSclModRes.stDevRes[DevId].u32MaxSclRamSize[pstOutputRes->u8SclId] < u32RamSize)
                {
                    g_stSclModRes.stDevRes[DevId].u32MaxSclRamSize[pstOutputRes->u8SclId] = u32RamSize;
                }
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_UpdataSclJpegRamMaxSize(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_OutputRes_t *pstOutputRes = &MI_SCL_PASS_GET_CHNRES(DevId, ChnId)->stOutputPortRes[PortId];
    MI_U32 u32RamSize = 0;

    if (MI_SCL_CHECK_IsOutputRealTimeJpeg(pstOutputRes->stBindSetting.u16BindMode, &pstOutputRes->stBindModeInfo))
    {
        MI_SCL_TRANS_GetSclRamSize(pstOutputRes->u16RingLineCnt, pstOutputRes->stOutPutParam.ePixelFormat,
                                   &pstOutputRes->stOutPutParam.stSCLOutputSize, 0, &pstOutputRes->stOutputSizeBufAlign, &u32RamSize);
        if (g_stSclModRes.stDevRes[DevId].u32MaxSclRamSize[pstOutputRes->u8SclId] < u32RamSize)
        {
            g_stSclModRes.stDevRes[DevId].u32MaxSclRamSize[pstOutputRes->u8SclId] = u32RamSize;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_OutPutBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                              mi_sys_ChnTaskOutBufConfig_t *pstBufConfig)
{
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstOutputRes = &pstChnRes->stOutputPortRes[i];
        if (pstOutputRes->bEnable == TRUE)
        {
            MI_SCL_PASS_UpdataSclJpegRamMaxSize(pstChnRes->devId, pstChnRes->chnId, i);
            pstBufConfig->astOutputPortPerfBufConfig[i].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
            pstBufConfig->astOutputPortPerfBufConfig[i].bCrcCheck = pstOutputRes->stPortDebugInfo.bCrcCheck;
            pstBufConfig->bNeedAllocOutputBuf[i] = TRUE;
            pstBufConfig->bSupportInplaceProcess[i] = FALSE;
            if (pstOutputRes->stOutPutParam.eCompressMode != E_MI_SYS_COMPRESS_MODE_IFC)
            {
                pstBufConfig->astOutputPortPerfBufConfig[i].eBufType = E_MI_SYS_BUFDATA_FRAME;
                pstBufConfig->astOutputPortPerfBufConfig[i].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                pstBufConfig->astOutputPortPerfBufConfig[i].stFrameCfg.eFormat = pstOutputRes->stOutPutParam.ePixelFormat;
                pstBufConfig->astOutputPortPerfBufConfig[i].stFrameCfg.eCompressMode = pstOutputRes->stOutPutParam.eCompressMode;
                pstBufConfig->astOutputPortPerfBufConfig[i].stFrameCfg.u16Width = pstOutputRes->stOutPutParam.stSCLOutputSize.u16Width;
                pstBufConfig->astOutputPortPerfBufConfig[i].stFrameCfg.u16Height = pstOutputRes->stOutPutParam.stSCLOutputSize.u16Height;
                DBG_INFO(523, "port %d, width %d, height %d, pixel %d , compress %d, crc %d\n", i, pstBufConfig->astOutputPortPerfBufConfig[i].stFrameCfg.u16Width,
                         pstBufConfig->astOutputPortPerfBufConfig[i].stFrameCfg.u16Height, pstBufConfig->astOutputPortPerfBufConfig[i].stFrameCfg.eFormat, pstBufConfig->astOutputPortPerfBufConfig[i].stFrameCfg.eCompressMode,
                         pstBufConfig->astOutputPortPerfBufConfig[i].bCrcCheck);
            }
            else
            {
                pstBufConfig->astOutputPortPerfBufConfig[i].eBufType = E_MI_SYS_BUFDATA_FBC;
                pstBufConfig->astOutputPortPerfBufConfig[i].stFbcCfg.ePixelFormat = pstOutputRes->stOutPutParam.ePixelFormat;
                pstBufConfig->astOutputPortPerfBufConfig[i].stFbcCfg.eCompressMode = pstOutputRes->stOutPutParam.eCompressMode;
                pstBufConfig->astOutputPortPerfBufConfig[i].stFbcCfg.u16Width = pstOutputRes->stOutPutParam.stSCLOutputSize.u16Width;
                pstBufConfig->astOutputPortPerfBufConfig[i].stFbcCfg.u16Height = pstOutputRes->stOutPutParam.stSCLOutputSize.u16Height;
                DBG_INFO(541, "port %d, width %d, height %d, pixel %d , compress %d, crc %d\n", i, pstBufConfig->astOutputPortPerfBufConfig[i].stFbcCfg.u16Width,
                         pstBufConfig->astOutputPortPerfBufConfig[i].stFbcCfg.u16Height, pstBufConfig->astOutputPortPerfBufConfig[i].stFbcCfg.ePixelFormat, pstBufConfig->astOutputPortPerfBufConfig[i].stFbcCfg.eCompressMode,
                         pstBufConfig->astOutputPortPerfBufConfig[i].bCrcCheck);
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_OutPutBufferExtConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_U32 i;

    CamOsMemset(&stBufExtraConf, 0, sizeof(stBufExtraConf));
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstOutputRes = &pstChnRes->stOutputPortRes[i];
        if (pstOutputRes->bEnable == TRUE)
        {
            g_mi_sys_internal_apis.mi_sys_GetOutputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->chnId, 0, i, &stBufExtraConf);
            if (stBufExtraConf.u16BufHAlignment != pstOutputRes->stOutputSizeBufAlign.u16BufHAlignment
                || stBufExtraConf.u16BufVAlignment != pstOutputRes->stOutputSizeBufAlign.u16BufVAlignment
                || stBufExtraConf.u16BufChromaAlignment != pstOutputRes->stOutputSizeBufAlign.u16BufChromaAlignment
                || stBufExtraConf.bClearPadding != pstOutputRes->stOutputSizeBufAlign.bClearPadding)
            {
                stBufExtraConf.u16BufHAlignment = pstOutputRes->stOutputSizeBufAlign.u16BufHAlignment;
                stBufExtraConf.u16BufVAlignment = pstOutputRes->stOutputSizeBufAlign.u16BufVAlignment;
                stBufExtraConf.u16BufChromaAlignment = pstOutputRes->stOutputSizeBufAlign.u16BufChromaAlignment;
                stBufExtraConf.bClearPadding = pstOutputRes->stOutputSizeBufAlign.bClearPadding;
                g_mi_sys_internal_apis.mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->chnId, 0, i, &stBufExtraConf);
                DBG_INFO(587, "port %d, outputbuffer align HAlignment %d, VAlignment %d, ChromaAlignment %d, bClearPadding %d\n", i,
                         stBufExtraConf.u16BufHAlignment, stBufExtraConf.u16BufVAlignment, stBufExtraConf.u16BufChromaAlignment,
                         stBufExtraConf.bClearPadding);
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_NotifyRingHeight(MI_SCL_DEV DevId, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_U16 u16RingLineCnt = 0;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[i];
        if (pstBufInfo && pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && pstBufInfo->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
        {
            pstOutputRes = &MI_SCL_PASS_GET_CHNRES(DevId, pstOutputTask->u16ChnId)->stOutputPortRes[i];
            MI_SCL_DRVCFG_GetRingLineCnt(pstOutputRes->u16RingLineCnt, pstOutputTask->eRam, pstBufInfo->stFrameData.ePixelFormat,
                                         pstBufInfo->stFrameData.u16Height, &u16RingLineCnt);
            pstBufInfo->stFrameData.u16RingBufRealTotalHeight = ALIGN_UP_DIV(u16RingLineCnt, pstOutputRes->stOutputSizeBufAlign.u16BufVAlignment);
            DBG_INFO(651, "port %d,scl %d,RingBufHeight %d BufVAlignment %d RingBufRealTotalHeight %d\n", i, pstOutputRes->u8SclId, u16RingLineCnt,
                     pstOutputRes->stOutputSizeBufAlign.u16BufVAlignment, pstBufInfo->stFrameData.u16RingBufRealTotalHeight);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_CopyInputToOutputBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                       mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            pstOutputTask->pastOutputPortBufInfo[i]->bDrop = pstInputTask->pastInputPortBufInfo[0]->bDrop;
            pstOutputTask->pastOutputPortBufInfo[i]->u64SidebandMsg = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
            MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_SIDEBAND, 681,
                       "Dev %d,chn %d,PortId %d, In/Out sidebandmsg %llx / %llx \n", pstChnRes->devId, pstChnRes->chnId, i,
                       pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg, pstOutputTask->pastOutputPortBufInfo[i]->u64SidebandMsg);
        }
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_SCL_PASS_HaveOutputBuffer(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL *pbAllFrameRateCtl)
{
    CamOsTimespec_t stTime;
    MI_BOOL bHaveBuffer = FALSE;
    MI_U64 u64Time;
    MI_U32 i;

    if (!pstOutputTask)
    {
        MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_LOOP, 702, "output task %px \n", pstOutputTask);
        pstChnRes->stChnDbgInfo.u32EnqueOutTaskNullCnt++;
        *pbAllFrameRateCtl = FALSE;
        return FALSE;
    }
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            CamOsGetMonotonicTime(&stTime);
            u64Time = MI_SCL_PASS_TIME_US(stTime);
            MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_TASK_TIME, 713,
                       "scl devid %d, chnid %d, haveOutputBuf time %llu, phyaddr %llu\n", pstChnRes->devId, pstChnRes->chnId, u64Time,
                       pstOutputTask->pastOutputPortBufInfo[i]->stFrameData.phyAddr[0]);
            bHaveBuffer = TRUE;
            pstChnRes->stOutputPortRes[i].stPortDebugInfo.u64GetOutputBufferCnt++;
        }
        else if (pstChnRes->stOutputPortRes[i].bEnable == TRUE)
        {
            pstChnRes->stOutputPortRes[i].stPortDebugInfo.u64GetOutputBuffFailCnt++;
            *pbAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[i];
        }
    }
    if (!bHaveBuffer)
    {
        *pbAllFrameRateCtl = FALSE;
    }

    return bHaveBuffer;
}

static MI_S32 _MI_SCL_PASS_Process(MI_SCL_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo,
                                   mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_CHANNEL chnId = pstInputTask->u16ChnId;
    MI_SCL_IMPL_ChnRes_t *pstChnRes = MI_SCL_PASS_GET_CHNRES(devId, chnId);
    CamOsTimespec_t stTime;
    MI_U64 u64StartTime;
    MI_U64 u64EndTime;
    MI_S32 s32Ret;
    MI_U32 i;

    CamOsMemset(pstChnRes->pstSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));
    MI_SCL_DRVCFG_RgnProcess(pstChnRes, pstInputTask, pstOutputTask, g_stSclModRes.stDevRes[devId].pstCmdQInf);
    MI_SCL_DRVCFG_InputBufferConfig(pstChnRes, pstInputBuffInfo);
    MI_SCL_DRVCFG_OutputBufferConfig(pstChnRes, pstOutputTask);
    if (pstChnRes->bUseDMA == TRUE)
    {
        CamOsGetMonotonicTime(&stTime);
        u64StartTime = MI_SCL_PASS_TIME_US(stTime);
        s32Ret = MI_SCL_DRVCFG_Process(pstChnRes, TRUE);
        CamOsGetMonotonicTime(&stTime);
        u64EndTime = MI_SCL_PASS_TIME_US(stTime);
        pstChnRes->stChnDbgInfo.u64SclProcessCurTime = u64EndTime > u64StartTime ? u64EndTime - u64StartTime : u64StartTime - u64EndTime;
        if (pstChnRes->stChnDbgInfo.u64SclProcessCurTime > pstChnRes->stChnDbgInfo.u64SclProcessMaxTime)
        {
            pstChnRes->stChnDbgInfo.u64SclProcessMaxTime = pstChnRes->stChnDbgInfo.u64SclProcessCurTime;
        }
        if (s32Ret != MI_SUCCESS || (pstChnRes->stChnDbgInfo.u32Dbglev & MI_SCL_CHN_DBG_BUFFER))
        {
            MI_DBG_LEVEL_e eDbgLevel = s32Ret != MI_SUCCESS ? MI_DBG_ERR : MI_DBG_KMSG;

            MI_SCL_PASS_LEVEL_LOG(eDbgLevel, 783, "Dev %d chn %d \n", devId, chnId);
            for (i = 0; i < E_MHAL_SCL_PORT_MAX; i++)
            {
                MI_SCL_PASS_LEVEL_LOG(eDbgLevel, 786, "scl[%d] address(0x%llx,0x%llx,0x%llx), strid(%u, %u, %u) bEn %d, sramsize %d\n", i,
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyAddr[0],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyAddr[1],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyAddr[2],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u32Stride[0],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u32Stride[1],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u32Stride[2],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].bEn, pstOutputTask->u32RamSize);
                MI_SCL_PASS_LEVEL_LOG(eDbgLevel, 795, "scl[%d] u16FrameIdx: %u, ringbuf(%u, %u, 0x%llx, 0x%llx,0x%llx,0x%llx)\n", i,
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u16FrameIdx,
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u16RingBufHeight,
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u16RingBufStartLine,
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyEndAddr[0],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyEndAddr[1],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyRingStartAddr[0],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64PhyRingStartAddr[1]);
                MI_SCL_PASS_LEVEL_LOG(eDbgLevel, 804, "scl[%d] chnindex %d, Headeraddr(0x%llx, 0x%llx, 0x%llx), HeaderSize(%llx,%llx,%llx) \n", i,
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u16ChnIdx,
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64HeaderBaseAddr[0],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64HeaderBaseAddr[1],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64HeaderBaseAddr[2],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64HeaderSize[0],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64HeaderSize[1],
                                      pstChnRes->pstSclOutBuffConfig->stCfg[i].stBufferInfo.u64HeaderSize[2]);
            }
        }
        MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_FUNC_TIME, 816, "mhal scl Process current time %llu, maxtime %llu \n",
                   pstChnRes->stChnDbgInfo.u64SclProcessCurTime, pstChnRes->stChnDbgInfo.u64SclProcessMaxTime);
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_SCL_PASS_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    MI_U32 u32FenceDiff = u16ReadFence >= u16SwFence ? u16ReadFence - u16SwFence : 0x10000 + u16ReadFence - u16SwFence;

    return u32FenceDiff < 0x8000;
}

static MI_BOOL _MI_SCL_PASS_IsFrameDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U16 u16TaskFence,
                                        void *pTaskDrvPrivData)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    MI_SCL_IMPL_DevRes_t *pstMainDevRes;
    MI_BOOL bFrameDone = FALSE;
    MI_U16 u16ReadFence = 0;
    MI_U32 i;

    if (pstMHALCMDQ)
    {
        pstMainDevRes = &g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[pstChnRes->devId].mainDevId];
        for (i = 0; i < pstMainDevRes->u32MultiDevNum; i++)
        {
            u16ReadFence = MI_SCL_DRVCFG_ReadFence(g_stSclModRes.stDevRes[pstMainDevRes->au32SubDevId[i]].pstCmdQInf);
            if (_MI_SCL_PASS_CheckFenceDone(u16ReadFence, u16TaskFence) == TRUE)
            {
                bFrameDone = TRUE;
            }
            else
            {
                bFrameDone = FALSE;
                break;
            }
        }
    }
    else
    {
        bFrameDone = pstSclIsrAttr->u32FrameDoneCnt > (MI_U32)pTaskDrvPrivData;
    }
    MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_FENCE, 880, "TaskFence %d, Task IsrNumber %d, readfence %d, isrcnt %d \n",
               u16TaskFence, (MI_U32)pTaskDrvPrivData, u16ReadFence, pstSclIsrAttr->u32FrameDoneCnt);

    return bFrameDone;
}

static MI_BOOL _MI_SCL_PASS_IsLowLatencyDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    MHalVpeDmaPort_e eMhalPort;
    MI_BOOL bDone = FALSE;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i] && (pstSclIsrAttr->eSclIrqStatus & (E_MHAL_SCL_IRQ_MATCHLINE_0 << i)))
        {
            eMhalPort = pstChnRes->stOutputPortRes[i].eMhalDmaPortId;
            CamOsMemset(pstChnRes->pstSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));
            MI_SCL_DRVCFG_GetActiveBuff(pstChnRes->pstSclOutBuffConfig);
            if (pstChnRes->pstSclOutBuffConfig->stCfg[eMhalPort].stBufferInfo.u64PhyAddr[0]
                == pstOutputTask->pastOutputPortBufInfo[i]->stFrameData.phyAddr[0])
            {
                pstOutputTask->bOutputPortBufPartialDone[i] = TRUE;
                pstOutputTask->pastOutputPortBufInfo[i]->u64Pts = pstSclIsrAttr->u64FrameDoneTime;
                bDone = TRUE;
            }
        }
    }

    return bDone;
}

MI_U32 MI_SCL_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstDebugfsOps && pstDebugfsOps->fpDumpCmdqTimeOutInfo)
    {
        pstDebugfsOps->fpDumpCmdqTimeOutInfo(pstDevRes);
    }
    if (pstDevDbgAttr->bUseHwReset == TRUE)
    {
        s32Ret = MI_SCL_DRVCFG_ResetDev(pstDevRes, pstMHALCMDQ);
        pstDevDbgAttr->u32Resetcnt++;
    }

    return s32Ret;
}

MI_U32 MI_SCL_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16RetryCnt;
    MI_U32 ChnId;

    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 949, "flow \n");
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, ChnId);
            if (pstChnRes->bStart == TRUE)
            {
                u16RetryCnt = MI_SCL_STOP_RETRY_NUM;
                while (CamOsAtomicRead(&pstChnRes->stAtomTask))
                {
                    u16RetryCnt--;
                    if (!u16RetryCnt)
                    {
                        DBG_ERR(967, "dev%d chn%d suspend notify timeout, atom %d != 0\n", pstDevRes->devId, ChnId,
                                CamOsAtomicRead(&pstChnRes->stAtomTask));
                        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                        break;
                    }
                    CamOsMsSleep(20);
                }
            }
        }
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 977, "flow Ret %d \n", s32Ret);

    return s32Ret;
}

MI_U32 MI_SCL_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 991, "flow Ret %d \n", s32Ret);

    return s32Ret;
}

MI_S32 MI_SCL_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                             void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1009, "flow \n");
    if (ePmMode == E_MI_SYS_RUNTIME_PM)
    {
        DBG_ERR(1013, "scl no support rtpm \n");
        return s32Ret;
    }
    CamOsTsemDown(&g_stSclModRes.u32DevCreateCnt_semlock);
    MI_SCL_DRVCFG_RgnSuspend(pstDevRes);
    if (g_stSclModRes.u32DevCreateCnt == 1)
    {
        MI_SCL_DRVCFG_Suspend(pstDevRes);
    }
    g_stSclModRes.u32DevCreateCnt--;
    CamOsTsemUp(&g_stSclModRes.u32DevCreateCnt_semlock);
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1027, "flow Ret %d \n", s32Ret);

    return s32Ret;
}

MI_S32 MI_SCL_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                            void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1044, "flow \n");
    if (ePmMode == E_MI_SYS_RUNTIME_PM)
    {
        DBG_ERR(1048, "scl no support rtpm \n");
        return s32Ret;
    }
    CamOsTsemDown(&g_stSclModRes.u32DevCreateCnt_semlock);
    if (g_stSclModRes.u32DevCreateCnt == 0)
    {
        MI_SCL_DRVCFG_Resume(pstDevRes);
    }
    MI_SCL_DRVCFG_RgnResume(pstDevRes);
    g_stSclModRes.u32DevCreateCnt++;
    CamOsTsemUp(&g_stSclModRes.u32DevCreateCnt_semlock);
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1061, "flow Ret %d \n", s32Ret);

    return s32Ret;
}

void MI_SCL_PASS_SetEnqueueMsg(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId, MI_BOOL bEnqueue)
{
    MI_U64 u64SideBandMsg = MI_SCL_SIDEBAND_MSG_ENQUEUE(!!bEnqueue);

    g_mi_sys_internal_apis.mi_sys_SetInputPortSidebandMsg(g_stSclModRes.stDevRes[devId].hMiDev, chnId, 0, 0, u64SideBandMsg);
}

static MI_S32 _MI_SCL_PASS_SetPts(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U64 u64Pts = g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect].u64FrameDoneTime;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i] && !pstOutputTask->bRewindOutputPortBuf[i]
            && pstOutputTask->pastOutputPortBufInfo[i]->u64Pts == (MI_U64)-1)
        {
            pstOutputTask->pastOutputPortBufInfo[i]->u64Pts = u64Pts;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_NeedDropOutputBuff(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                                              mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstOutputRes = &pstChnRes->stOutputPortRes[i];
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[i];
        if (pstBufInfo && pstBufInfo->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
        {
            u32Width = pstOutputRes->stOutputSizeAlign.u16Width
                           ? ALIGN_UP_DIV(pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Width, pstOutputRes->stOutputSizeAlign.u16Width)
                           : pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Width;
            u32Height = pstOutputRes->stOutputSizeAlign.u16Height
                            ? ALIGN_UP_DIV(pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Height, pstOutputRes->stOutputSizeAlign.u16Height)
                            : pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Height;
            if (pstModuleDbgAttr->bDefaultDropFifoBuffer == TRUE
                && (!pstOutputRes->bEnable || pstOutputRes->stOrigOutPutParam.ePixelFormat != pstBufInfo->stFrameData.ePixelFormat
                    || pstBufInfo->stFrameData.u16Width != u32Width || pstBufInfo->stFrameData.u16Height != u32Height))
            {
                DBG_KMSG(1128,
                         "Dev %d, chn %d output port %d,enabel %d, cur user config(%d,%d,%d), bufferinfo(%d,%d,%d), drop fifo frame \n",
                         pstDevRes->devId, pstChnRes->chnId, i, pstOutputRes->bEnable, u32Width, u32Height,
                         pstOutputRes->stOrigOutPutParam.ePixelFormat, pstBufInfo->stFrameData.u16Width, pstBufInfo->stFrameData.u16Height,
                         pstBufInfo->stFrameData.ePixelFormat);
                pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
            }
        }
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_SCL_PASS_NeedDropTask(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr;
    MI_BOOL bDrop = FALSE;
    MI_S16 s16Diff;
    MI_U32 i;

    if (pstChnRes->u32ResetDropCnt)
    {
        pstChnRes->u32ResetDropCnt--;
        return TRUE;
    }
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i] && pstOutputTask->pastOutputPortBufInfo[i]->bDrop)
        {
            DBG_KMSG(1167, "SCL chn %d output %d drop output \n", pstChnRes->chnId, i);
            return TRUE;
        }
    }
    if (!pstChnRes->bStart)
    {
        bDrop = TRUE;
    }
    if (pstDevRes->pstCmdQInf)
    {
        for (i = 0; i < MI_SCL_DROP_FENCE_MAX_NUM; i++)
        {
            if (pstDevRes->stSclDropFence[i].bStatus == TRUE)
            {
                s16Diff = pstOutputTask->u16TaskFence - pstDevRes->stSclDropFence[i].u16DropFence;
                if (s16Diff == 0 || s16Diff == 1)
                {
                    pstDevRes->stSclDropFence[i].bStatus = FALSE;
                    return TRUE;
                }
                else if (s16Diff > 0)
                {
                    DBG_WRN(1196, "DROP Fence %d missed, maybe picture is bad\n", pstDevRes->stSclDropFence[i].u16DropFence);
                    pstDevRes->stSclDropFence[i].bStatus = FALSE;
                    pstDevRes->stSclDropFence[i].u16DropFence = 0;
                }
            }
        }
    }
    else
    {
        pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
        if (pstSclIsrAttr->eSclIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP)
        {
            return TRUE;
        }
        if (pstSclIsrAttr->eSclIrqStatus == (E_MHAL_SCL_IRQ_VSYNC | E_MHAL_SCL_IRQ_FRAMEDONE)
            && gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstSclIsrAttr->devId].bDoubleVsyncDrop == TRUE)
        {
            bDrop = TRUE;
        }
    }

    return bDrop;
}

static MI_S32 _MI_SCL_PASS_CalcRdmaSwCrop(MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo, MI_SCL_IMPL_InputRes_t *pstSclInputRes,
                                          MI_SYS_WindowRect_t *pstOutputCropWin)
{
    MI_SYS_WindowRect_t *pstOrgRect = pstSclInputRes->bSetInputCrop == TRUE ? &pstSclInputRes->stOrgInputRect : &pstSclInputRes->stInputRect;
    MI_SYS_WindowRect_t stInputCrop;
    MI_U16 u16WidthAlign = pstInputBuffInfo->stPixelWHAlign.u16Width;
    MI_U16 u16HvspAlign = 0;
    MI_S32 s32Ret;

    CamOsMemcpy(&stInputCrop, pstOrgRect, sizeof(MI_SYS_WindowRect_t));
    stInputCrop.u16X = ALIGN_DOWN_DIV(stInputCrop.u16X, u16WidthAlign);
    stInputCrop.u16Y = ALIGN_DOWN_DIV(stInputCrop.u16Y, 2);
    stInputCrop.u16Width = ALIGN_UP_DIV(stInputCrop.u16Width + (pstOrgRect->u16X - stInputCrop.u16X), u16WidthAlign);
    stInputCrop.u16Height = ALIGN_UP_DIV(stInputCrop.u16Height + (pstOrgRect->u16Y - stInputCrop.u16Y), 2);
    s32Ret = MI_SCL_CHECK_CropValid(&stInputCrop, &pstInputBuffInfo->stBufferRect);
    HAL_SCL_PLATFORM_GetHvspInWidthPixelAlign(&u16HvspAlign);
    pstOutputCropWin->u16X = pstOrgRect->u16X - stInputCrop.u16X;
    pstOutputCropWin->u16Y = pstOrgRect->u16Y - stInputCrop.u16Y;
    pstOutputCropWin->u16Width = ALIGN_UP_DIV(pstOrgRect->u16Width, u16HvspAlign);
    pstOutputCropWin->u16Height = pstOrgRect->u16Height;
    DBG_INFO(1356, "orginput crop rect(%d,%d,%d,%d), input crop(%d,%d,%d,%d), output crop(%d,%d,%d,%d) \n", pstOrgRect->u16X, pstOrgRect->u16Y,
             pstOrgRect->u16Width, pstOrgRect->u16Height, stInputCrop.u16X, stInputCrop.u16Y, stInputCrop.u16Width, stInputCrop.u16Height,
             pstOutputCropWin->u16X, pstOutputCropWin->u16Y, pstOutputCropWin->u16Width, pstOutputCropWin->u16Height);
    CamOsMemcpy(&pstSclInputRes->stInputRect, &stInputCrop, sizeof(MI_SYS_WindowRect_t));

    return s32Ret;
}

static void _MI_SCL_PASS_SaveTaskPrivateData(mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL bHasCmdq,
                                             MI_U32 u32FrameDoneCnt)
{
    if (bHasCmdq)
    {
        pstInputTask->pInputTaskDrvPrivData = NULL;
        pstOutputTask->pOutputTaskDrvPrivData = NULL;
    }
    else
    {
        pstInputTask->pInputTaskDrvPrivData = (void *)u32FrameDoneCnt;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)u32FrameDoneCnt;
    }
}

static MI_S32 _MI_SCL_PASS_SetRootIsFrameSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_BOOL bRealTime = !MI_SCL_PASS_SRC_IS_FRAME_MODE(pstChnRes->eSrcSelect);
    MI_BOOL bFrame = TRUE;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[i];
        if (pstBufInfo && !bRealTime
            && ((pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME
                 && (pstBufInfo->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA || pstBufInfo->stFrameData.ePhylayoutType == RINGBUF_FRAME_DATA))
                || (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FBC && pstBufInfo->stFbcData.ePhylayoutType == RINGBUF_FRAME_DATA)))
        {
            pstBufInfo->u64SidebandMsg = MI_SCL_SIDEBAND_MSG_ROOT_FRAME(bFrame);
            MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_SIDEBAND, 1425,
                       "Dev %d,chn %d,PortId %d, Out set frame %d,sidebandmsg %llx \n", pstChnRes->devId, pstChnRes->chnId, i, bFrame,
                       pstBufInfo->u64SidebandMsg);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_Lock(MI_U32 devId, MI_U32 chnId)
{
    if (MI_SCL_DEV_CREATED(devId) && MI_SCL_CHN_CREATED(devId, chnId))
    {
        CamOsRwsemDownRead(g_stSclModRes.stDevRes[devId].pstChnnRwMutex[chnId]);
        if (MI_SCL_CHN_CREATED(devId, chnId))
        {
            return MI_SUCCESS;
        }
        CamOsRwsemUpRead(g_stSclModRes.stDevRes[devId].pstChnnRwMutex[chnId]);
    }
    DBG_ERR(1441, "dev%d chn%d nocreate\n", devId, chnId);

    return MI_ERR_SCL_INVALID_CHNID;
}

MI_S32 MI_SCL_PASS_UnLock(MI_U32 devId, MI_U32 chnId)
{
    if (MI_SCL_DEV_CREATED(devId) && MI_SCL_CHN_CREATED(devId, chnId))
    {
        CamOsRwsemUpRead(g_stSclModRes.stDevRes[devId].pstChnnRwMutex[chnId]);
        return MI_SUCCESS;
    }
    DBG_ERR(1454, "dev%d chn%d nocreate\n", devId, chnId);

    return MI_ERR_SCL_INVALID_CHNID;
}

static void _MI_SCL_PASS_OutputBufAlignInit(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SYS_WindowSize_t stAlign;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstChnRes->stOutputPortRes[i].bEnable)
        {
            CamOsMemset(&stAlign, 0, sizeof(stAlign));
            pstChnRes->stOutputPortRes[i].stOutputSizeAlign.u16Width = 2;
            pstChnRes->stOutputPortRes[i].stOutputSizeAlign.u16Height = 2;
            HAL_SCL_PLATFORM_GetBufferWinAlign(pstChnRes->stOutputPortRes[i].stBindSetting.u16BindMode,
                                               pstChnRes->stOutputPortRes[i].stOrigOutPutParam.ePixelFormat,
                                               pstChnRes->stOutputPortRes[i].stOrigOutPutParam.eCompressMode, &stAlign);
            pstChnRes->stOutputPortRes[i].stOutputSizeBufAlign.bClearPadding = FALSE;
            pstChnRes->stOutputPortRes[i].stOutputSizeBufAlign.u16BufHAlignment = stAlign.u16Width;
            pstChnRes->stOutputPortRes[i].stOutputSizeBufAlign.u16BufVAlignment = stAlign.u16Height;
            pstChnRes->stOutputPortRes[i].stOutputSizeBufAlign.u16BufChromaAlignment = 1;
        }
    }
}

static void _MI_SCL_PASS_SaveCmdqHandler(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    pstDevRes->pstCmdQInf = pstMHALCMDQ;
}

static MI_S32 _MI_SCL_PASS_PreSetOutputDma(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            MI_SCL_DRVCFG_PreOutputDmaConfig(pstChnRes, &pstChnRes->stOutputPortRes[i], pstOutputTask);
        }
    }

    return MI_SUCCESS;
}

mi_sys_TaskPrepareRes_e MI_SCL_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                          mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    mi_sys_TaskPrepareRes_e eRet = E_MI_SYS_TASK_PREPARE_DROP;
    MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo;
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps;
    MI_SCL_IMPL_InputRes_t *pstSclInputRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SYS_WindowRect_t stSwOutCrop;

    CamOsMemset(&stSwOutCrop, 0, sizeof(stSwOutCrop));
    if (!pstBufConfig)
    {
        MI_SYS_Proc_BugOn(1794);
    }
    if (!pstInputTask)
    {
        MI_SYS_Proc_BugOn(1795);
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1797, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }
    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u16ChnId);
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpCallBackEnterFuncDbg)
    {
        pstDebugfsOps->fpCallBackEnterFuncDbg(&pstChnRes->stChnDbgInfo.stPrePareFuncDbg);
    }
    if (pstInputTask->u16MaxValidInputPortNum != 1 || !pstInputTask->pastInputPortBufInfo[0] || pstChnRes->bStart != TRUE)
    {
        MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_LOOP, 1813, "maxinputnum %d, inputbufinfo %px, bStart %d \n",
                   pstInputTask->u16MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);
        eRet = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    if (_MI_SCL_PASS_CheckWorkingAtomOverRange(pstDevRes, pstChnRes) == TRUE)
    {
        eRet = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }
    pstSclInputRes = &pstChnRes->stInputPortRes[0];
    pstInputBuffInfo = &pstSclInputRes->stInputBuffInfo;
    if (MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(pstChnRes, pstInputTask, pstInputBuffInfo) != MI_SUCCESS)
    {
        DBG_ERR(1828, "Dev%d chn%d TransInTaskToCommonBufferInfo FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId);
        eRet = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    if (!MI_SCL_CHECK_InputBufferInfo(pstChnRes, pstInputBuffInfo))
    {
        DBG_ERR(1859, "Dev %d, chn %d input port %d, param check fail,drop \n", pstDevRes->devId, pstInputTask->u16ChnId,
                pstSclInputRes->InputPortId);
        eRet = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    _MI_SCL_PASS_CopySaveUserConfig(pstChnRes);
    _MI_SCL_PASS_OutputBufAlignInit(pstChnRes);
    if (!MI_SCL_CHECK_InputOuputPixelCorresponding(pstChnRes, pstInputBuffInfo))
    {
        DBG_ERR(1872, "Dev %d, chn %d input Yonly, output not, drop\n", pstDevRes->devId, pstInputTask->u16ChnId);
        eRet = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    _MI_SCL_PASS_ParseInPutPortSideBandMsg(pstInputTask, pstChnRes, pstInputBuffInfo->ePixelFormat);
    _MI_SCL_PASS_ParseOutPutPortSideBandMsg(NULL, pstDevRes, pstChnRes);
    _MI_SCL_PASS_StInputRectConfig(pstChnRes);
    if (HAL_SCL_PLATFORM_SupportRdmaCrop(pstChnRes->eSrcSelect, pstSclInputRes->stBindSetting.u16BindMode, pstInputBuffInfo->eCompressMode) == TRUE)
    {
        if (_MI_SCL_PASS_CalcRdmaSwCrop(pstInputBuffInfo, pstSclInputRes, &stSwOutCrop) != MI_SUCCESS)
        {
            DBG_WRN(1899, "chn%d contentcropwin  param invalid \n", pstInputTask->u16ChnId);
            eRet = E_MI_SYS_TASK_PREPARE_DROP;
            goto EXIT;
        }
    }
    if (MI_SCL_CHECK_InputSizeValid(pstChnRes->eSrcSelect, pstInputBuffInfo->ePixelFormat, &pstSclInputRes->stInputRect) != MI_SUCCESS)
    {
        eRet = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    _MI_SCL_PASS_StOutputRectConfig(pstChnRes, stSwOutCrop);
    _MI_SCL_PASS_OutPutBufferExtConfig(pstChnRes, pstDevRes);
    if (MI_SCL_CHECK_ScalingDownMultiples(pstChnRes) != MI_SUCCESS)
    {
        eRet = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    if (MI_SCL_CHECK_OutWidthPixelAlign(pstChnRes) != MI_SUCCESS)
    {
        eRet = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    if (_MI_SCL_PASS_OutPutBufferConfig(pstChnRes, pstInputTask, pstBufConfig) != MI_SUCCESS)
    {
        eRet = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1935, "flow \n");
    eRet = E_MI_SYS_TASK_PREPARE_SUCCESS;

EXIT:
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpPrepareInputTask)
    {
        pstDebugfsOps->fpPrepareInputTask(pstChnRes, pstInputTask, &eRet);
    }
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);

    return eRet;
}

mi_sys_TaskPrepareRes_e MI_SCL_PASS_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                                mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    mi_sys_TaskPrepareRes_e eRet = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 1970, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }
    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u16ChnId);
    MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo(pstChnRes, pstOutputTask, pstChnRes->stOutputPortRes);
    _MI_SCL_PASS_ParseOutPutPortSideBandMsg(pstOutputTask, pstDevRes, pstChnRes);
    if (MI_SCL_CHECK_OutputBufferInfo(pstOutputTask, pstDevRes, pstChnRes) != MI_SUCCESS)
    {
        eRet = E_MI_SYS_TASK_PREPARE_DROP;
    }
    else
    {
        _MI_SCL_PASS_NotifyRingHeight(pstDevRes->devId, pstOutputTask);
        _MI_SCL_PASS_CopyInputToOutputBufferInfo(pstChnRes, pstInputTask, pstOutputTask);
        _MI_SCL_PASS_SetRootIsFrameSideBandMsg(pstOutputTask, pstChnRes);
    }
    if (eRet != E_MI_SYS_TASK_PREPARE_DROP && MI_SCL_CHECK_OutputTaskAllRewind(pstOutputTask) != MI_SUCCESS)
    {
        eRet = E_MI_SYS_TASK_PREPARE_DROP;
        DBG_WRN(2023, "dev%d chn%d fence%d OutTask allrewind drop \n", pstChnRes->devId, pstChnRes->chnId, pstOutputTask->u16TaskFence);
    }
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpPrepareOutTaskMetaInfo)
    {
        pstDebugfsOps->fpPrepareOutTaskMetaInfo(pstChnRes, pstOutputTask, &eRet);
    }
    if (eRet != E_MI_SYS_TASK_PREPARE_DROP)
    {
        _MI_SCL_PASS_SaveCmdqHandler(pstMHALCMDQ, pstDevRes);
        _MI_SCL_PASS_PreSetOutputDma(pstChnRes, pstOutputTask);
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 2044, "flow \n");
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);

    return eRet;
}

mi_sys_TaskStatus_e MI_SCL_PASS_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                 mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_BOOL bAllFrameRateCtl = TRUE;
    MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo;
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    mi_sys_TaskStatus_e eRet;
    MI_U32 i;

    if (!pstInputTask)
    {
        MI_SYS_Proc_BugOn(2068);
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 2070, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u16ChnId);
    pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpCallBackEnterFuncDbg)
    {
        pstDebugfsOps->fpCallBackEnterFuncDbg(&pstChnRes->stChnDbgInfo.stEnqueFuncDbg);
    }
    MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_TASK_TIME, 2082, "scl devid %d, chnid %d, enqueue time %llu, phyaddr %llu\n",
               pstDevRes->devId, pstInputTask->u16ChnId, pstChnRes->stChnDbgInfo.stEnqueFuncDbg.u64EnterTime,
               pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);
    if (pstInputTask->u16MaxValidInputPortNum != 1 || !pstInputTask->pastInputPortBufInfo[0])
    {
        DBG_ERR(2090, "maxinNum%d inbufinfo%px chn bstart %d\n", pstInputTask->u16MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0],
                pstChnRes->bStart);
        eRet = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    pstInputBuffInfo = &pstChnRes->stInputPortRes[0].stInputBuffInfo;
    if (MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(pstChnRes, pstInputTask, pstInputBuffInfo) != MI_SUCCESS)
    {
        eRet = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (MI_SCL_DRVCFG_InputConfig(pstChnRes, pstInputBuffInfo) != MI_SUCCESS)
    {
        eRet = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstOutputTask)
    {
        _MI_SCL_PASS_SaveTaskPrivateData(pstInputTask, pstOutputTask, pstMHALCMDQ != NULL, pstSclIsrAttr->u32FrameDoneCnt);
    }
    if (!_MI_SCL_PASS_HaveOutputBuffer(pstChnRes, pstOutputTask, &bAllFrameRateCtl))
    {
        MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_LOOP, 2127, "all output not get output buffer, drop \n");
        if (bAllFrameRateCtl == TRUE)
        {
            eRet = E_MI_SYS_TASK_DROP;
        }
        else if (pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        {
            eRet = E_MI_SYS_TASK_RETRY_LATER;
        }
        else
        {
            eRet = E_MI_SYS_TASK_DROP;
        }
        if (pstChnRes->stChnDbgInfo.s32OutbufFailRet > 0)
        {
            eRet = pstChnRes->stChnDbgInfo.s32OutbufFailRet;
        }
        goto EXIT;
    }
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            MI_SCL_DRVCFG_OutputAttrConfig(pstChnRes, &pstChnRes->stOutputPortRes[i], pstOutputTask);
        }
    }
    _MI_SCL_PASS_Process(pstDevRes->devId, pstInputTask, pstInputBuffInfo, pstOutputTask);
    if (pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME1
        || (HAL_SCL_PLATFORM_SupportInputImiEmiMode(pstChnRes->eSrcSelect) == TRUE
            && pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME))
    {
        MI_SCL_PASS_SetEnqueueMsg(pstDevRes->devId, pstChnRes->chnId, TRUE);
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 2177, "flow \n");
    CamOsAtomicIncReturn(&pstChnRes->stAtomTask);
    eRet = E_MI_SYS_TASK_RUNING;

EXIT:
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpEnqueOutputTask)
    {
        pstDebugfsOps->fpEnqueOutputTask(pstChnRes, eRet);
    }
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);

    return eRet;
}

MI_S32 MI_SCL_PASS_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                    mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MI_SCL_CHANNEL chnId = pstInputTask->u16ChnId;
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;

    MI_SCL_DBG(pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId].u32Dbglev, MI_SCL_DEV_DBG_FLOW, 2215, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, chnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, chnId);
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpCallBackEnterFuncDbg)
    {
        pstDebugfsOps->fpCallBackEnterFuncDbg(&pstChnRes->stChnDbgInfo.stBarierFuncDbg);
    }
    if (pstChnRes->bUseDMA == TRUE)
    {
        MI_SCL_DRVCFG_WaitDone(pstChnRes);
        MI_SCL_DRVCFG_RgnBarrier(pstChnRes, pstInputTask, pstOutputTask, pstMHALCMDQ);
        pstChnRes->bUseDMA = FALSE;
    }
    else
    {
        DBG_WRN(2232, "no Scl port enable\n");
    }
    if (pstModuleDbgAttr->u32CMDQDelayTimeNs && pstMHALCMDQ)
    {
        pstMHALCMDQ->MHAL_CMDQ_CmdDelay(pstMHALCMDQ, pstModuleDbgAttr->u32CMDQDelayTimeNs);
    }
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpBarrierInputTask)
    {
        pstDebugfsOps->fpBarrierInputTask(pstChnRes);
    }
    MI_SCL_PASS_UnLock(pstDevRes->devId, chnId);

    return MI_SUCCESS;
}

mi_sys_TaskStatus_e MI_SCL_PASS_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                     MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    mi_sys_TaskStatus_e eRet;

    if (!pstInputTask)
    {
        MI_SYS_Proc_BugOn(2279);
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 2281, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u16ChnId);
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpCallBackEnterFuncDbg)
    {
        pstDebugfsOps->fpCallBackEnterFuncDbg(&pstChnRes->stChnDbgInfo.stCheckInFuncDbg);
    }
    if (_MI_SCL_PASS_IsFrameDone(pstChnRes, pstMHALCMDQ, pstInputTask->u16TaskFence, pstInputTask->pInputTaskDrvPrivData) == TRUE)
    {
        MI_SCL_DRVCFG_RgnNotifyDone(pstChnRes, pstInputTask, NULL);
        eRet = E_MI_SYS_TASK_DONE;
    }
    else
    {
        eRet = E_MI_SYS_TASK_RUNING;
    }
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);

    return eRet;
}

mi_sys_TaskStatus_e MI_SCL_PASS_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    CamOsTimespec_t stTime;
    MI_U64 u64Time;

    if (!pstInputTask)
    {
        MI_SYS_Proc_BugOn(2319);
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 2321, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u16ChnId);
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpDequeInputTask)
    {
        pstDebugfsOps->fpDequeInputTask(pstChnRes, pstInputTask);
    }
    CamOsGetMonotonicTime(&stTime);
    u64Time = MI_SCL_PASS_TIME_US(stTime);
    MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_TASK_TIME, 2333, "scl devid %d, chnid %d, dequeue time %llu, phyaddr %llu\n",
               pstDevRes->devId, pstInputTask->u16ChnId, u64Time, pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);

    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e MI_SCL_PASS_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                      MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps;
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    mi_sys_TaskStatus_e eRet;

    if (!pstOutputTask)
    {
        MI_SYS_Proc_BugOn(2355);
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 2357, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstOutputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstOutputTask->u16ChnId);
    pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpCallBackEnterFuncDbg)
    {
        pstDebugfsOps->fpCallBackEnterFuncDbg(&pstChnRes->stChnDbgInfo.stCheckOutFuncDbg);
    }
    if (_MI_SCL_PASS_IsLowLatencyDone(pstChnRes, pstOutputTask) == TRUE)
    {
        eRet = E_MI_SYS_TASK_PARTIAL_DONE;
    }
    else if (_MI_SCL_PASS_IsFrameDone(pstChnRes, pstMHALCMDQ, pstOutputTask->u16TaskFence, pstOutputTask->pOutputTaskDrvPrivData) == TRUE)
    {
        MI_SCL_DRVCFG_RgnNotifyDone(pstChnRes, NULL, pstOutputTask);
        if (_MI_SCL_PASS_NeedDropTask(pstDevRes, pstChnRes, pstOutputTask) == TRUE)
        {
            eRet = E_MI_SYS_TASK_DROP;
            DBG_KMSG(2388, "scl irq status %d, drop framefence %d bstart %d\n", pstSclIsrAttr->eSclIrqStatus, pstOutputTask->u16TaskFence,
                     pstChnRes->bStart);
        }
        else
        {
            _MI_SCL_PASS_NeedDropOutputBuff(pstDevRes, pstChnRes, pstOutputTask);
            eRet = E_MI_SYS_TASK_DONE;
        }
    }
    else
    {
        eRet = E_MI_SYS_TASK_RUNING;
    }
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpCheckOutputTask)
    {
        pstDebugfsOps->fpCheckOutputTask(pstChnRes, pstOutputTask, eRet);
    }
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstOutputTask->u16ChnId);

    return eRet;
}

mi_sys_TaskStatus_e MI_SCL_PASS_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    mi_sys_TaskStatus_e eRet;

    if (!pstOutputTask)
    {
        MI_SYS_Proc_BugOn(2432);
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 2434, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstOutputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstOutputTask->u16ChnId);
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpCallBackEnterFuncDbg)
    {
        pstDebugfsOps->fpCallBackEnterFuncDbg(&pstChnRes->stChnDbgInfo.stDequeFuncDbg);
    }
    if (CamOsAtomicRead(&pstChnRes->stAtomTask) == 0)
    {
        DBG_ERR(2444, "atom==0 drop task\n");
        eRet = E_MI_SYS_TASK_DROP;
    }
    else
    {
        CamOsAtomicDecReturn(&pstChnRes->stAtomTask);
        if (CamOsAtomicRead(&pstChnRes->stAtomTask) == 0)
        {
            pstChnRes->stChnDbgInfo.u32Atom0Cnt++;
        }
        _MI_SCL_PASS_SetPts(pstChnRes, pstOutputTask);
        eRet = E_MI_SYS_TASK_DONE;
    }
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpDequeOutputTask)
    {
        pstDebugfsOps->fpDequeOutputTask(pstChnRes, pstOutputTask);
    }
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstOutputTask->u16ChnId);

    return eRet;
}

MI_S32 MI_SCL_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                   mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;

    DBG_KMSG(2488, "input(%d-%d-%d-%d), output(%d-%d-%d-%d), bindtype %d\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u8DevId,
             pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PortId, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8DevId,
             pstChnPeerOutputPort->u16ChnId, pstChnPeerOutputPort->u8PortId, pstBindSetting->u16BindMode);
    if (MI_SCL_CHECK_DevChnCreate(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId) == MI_SUCCESS && !pstChnCurInputPort->u8PortId)
    {
        pstDevRes = &g_stSclModRes.stDevRes[pstChnCurInputPort->u8DevId];
        pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u16ChnId];
        MI_SCL_IMPL_LockChn(pstChnRes);
        if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            if (HAL_SCL_PLATFORM_SupportInputImiEmiMode(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_JPD)
                {
                    DBG_ERR(2512, "Dev%d src%d inbindmodule%d only Support realtime bind from JPD \n", pstDevRes->devId, pstChnRes->eSrcSelect,
                            pstChnPeerOutputPort->eModId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
                pstDevRes->bUsePreDevSram = TRUE;
                pstDevRes->u32UsePreDevSramChnNum++;
            }
            else if (HAL_SCL_PLATFORM_SupportInputIspRealTime(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_ISP || pstChnPeerOutputPort->u8PortId)
                {
                    DBG_ERR(2526, "Dev%d src%d inbindmodule%d port%d only Support realtime bind from ISP port0 \n", pstDevRes->devId,
                            pstChnRes->eSrcSelect, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8PortId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
            }
            else if (HAL_SCL_PLATFORM_SupportInputYuvRealTime(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF)
                {
                    DBG_ERR(2538, "Dev%d src%d inbindmodule%d port%d only Support realtime bind from vif port0\n", pstDevRes->devId,
                            pstChnRes->eSrcSelect, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8PortId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
            }
            else if (HAL_SCL_PLATFORM_SupportInputHvpRealTime(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_HVP)
                {
                    DBG_ERR(2551, "Dev%d src%d inbindmodule%d port%d only Support realtime HVP\n", pstDevRes->devId, pstChnRes->eSrcSelect,
                            pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8PortId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
            }
            else
            {
                DBG_ERR(2561, "Dev%d src%d no support realtime bind \n", pstDevRes->devId, pstChnRes->eSrcSelect);
                s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                goto EXIT;
            }
            pstDevRes->bNeedIndividual = FALSE;
        }
        else if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            if (!HAL_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect))
            {
                DBG_ERR(2573, "Dev%d src%d no support framemode bind \n", pstDevRes->devId, pstChnRes->eSrcSelect);
                s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                goto EXIT;
            }
            pstDevRes->bNeedIndividual = TRUE;
        }
        else if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        {
            if (!HAL_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect))
            {
                DBG_ERR(2585, "Dev%d src%d no support framemode bind \n", pstDevRes->devId, pstChnRes->eSrcSelect);
                s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                goto EXIT;
            }
            if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_LDC)
            {
                DBG_ERR(2593, "Dev%d src%d inbindmodule%d only Support bindmode %d from module %d \n", pstDevRes->devId, pstChnRes->eSrcSelect,
                        pstChnPeerOutputPort->eModId, E_MI_SYS_BIND_TYPE_HW_AUTOSYNC, E_MI_MODULE_ID_LDC);
                s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                goto EXIT;
            }
            if (!g_stSclModRes.u32BindHwAutoSyncLdc)
            {
                MI_SCL_DRVCFG_SetHwAutoSyncLdcCfg(TRUE);
            }
            g_stSclModRes.u32BindHwAutoSyncLdc++;
            pstDevRes->bNeedIndividual = TRUE;
        }
        else
        {
            DBG_ERR(2611, "no support bind mode %d \n", pstBindSetting->u16BindMode);
        }
        for (i = 0; i < pstDevRes->u32MultiDevNum; i++)
        {
            pstSubChnRes =
                g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[i]].devId].pstChnRes[pstChnCurInputPort->u16ChnId];
            CamOsMemcpy(&pstSubChnRes->stInputPortRes[pstChnCurInputPort->u8PortId].stBindModeInfo, pstChnPeerOutputPort, sizeof(mi_sys_BindChnPort_t));
            CamOsMemcpy(&pstSubChnRes->stInputPortRes[pstChnCurInputPort->u8PortId].stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
        }

    EXIT:
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(2628, "dev%d chn%d port%d not support or created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
                pstChnCurInputPort->u8PortId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes;
    MI_U32 i;

    DBG_KMSG(2641, "input(%d-%d-%d-%d), output(%d-%d-%d-%d)\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u8DevId,
             pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PortId, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8DevId,
             pstChnPeerOutputPort->u16ChnId, pstChnPeerOutputPort->u8PortId);
    if (MI_SCL_CHECK_DevChnCreate(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId) == MI_SUCCESS && !pstChnCurInputPort->u8PortId)
    {
        pstDevRes = &g_stSclModRes.stDevRes[pstChnCurInputPort->u8DevId];
        pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u16ChnId];
        MI_SCL_IMPL_LockChn(pstChnRes);
        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_JPD)
        {
            if (pstDevRes->u32UsePreDevSramChnNum)
            {
                pstDevRes->u32UsePreDevSramChnNum--;
            }
            if (!pstDevRes->u32UsePreDevSramChnNum)
            {
                pstDevRes->bUsePreDevSram = FALSE;
            }
        }
        else if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_LDC
                 && pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        {
            g_stSclModRes.u32BindHwAutoSyncLdc--;
            if (!g_stSclModRes.u32BindHwAutoSyncLdc)
            {
                MI_SCL_DRVCFG_SetHwAutoSyncLdcCfg(FALSE);
            }
        }
        for (i = 0; i < pstDevRes->u32MultiDevNum; i++)
        {
            pstSubChnRes =
                g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[i]].devId].pstChnRes[pstChnCurInputPort->u16ChnId];
            CamOsMemset(&pstSubChnRes->stInputPortRes[0].stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
            CamOsMemset(&pstSubChnRes->stInputPortRes[0].stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
            pstSubChnRes->stInputPortRes[0].stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        }
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_WRN(2694, "dev%d chn%d port%d not support or created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
                pstChnCurInputPort->u8PortId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_BindLockAttr_t *pstLockAttr;
    MI_SCL_IMPL_DevRes_t *pstSubDevRes;
    MI_U32 i;

    DBG_KMSG(2708, "input(%d-%d-%d-%d), output(%d-%d-%d-%d), bindtype %d\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u8DevId,
             pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PortId, pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId,
             pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PortId, pstBindSetting->u16BindMode);
    if ((pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME || pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC
         || pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_HW_RING)
        && pstChnPeerInputPort->eModId != E_MI_MODULE_ID_VENC)
    {
        DBG_ERR(2721, "port%d peermodule %d only realtime connect to venc\n", pstChnCurOutputPort->u8PortId, pstChnPeerInputPort->eModId);
    }
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PortId)
        == MI_SUCCESS)
    {
        pstDevRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u8DevId];
        pstChnRes = pstDevRes->pstChnRes[pstChnCurOutputPort->u16ChnId];
        MI_SCL_IMPL_LockChn(pstChnRes);
        for (i = 0; i < pstDevRes->u32MultiDevNum; i++)
        {
            pstSubDevRes = &g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[i]];
            pstOutputRes =
                &g_stSclModRes.stDevRes[pstSubDevRes->devId].pstChnRes[pstChnCurOutputPort->u16ChnId]->stOutputPortRes[pstChnCurOutputPort->u8PortId];
            CamOsMemcpy(&pstOutputRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
            CamOsMemcpy(&pstOutputRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
            pstOutputRes->u32BindCnt++;
            if (MI_SCL_CHECK_IsOutputRealTimeJpeg(pstBindSetting->u16BindMode, pstChnPeerInputPort))
            {
                if (pstOutputRes->u8SclId >= MI_SCL_HWSCL_MAX_NUM)
                {
                    DBG_ERR(2752, "Dev%d chn%d port%d scl%d pixel %d err\n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId,
                            pstChnCurOutputPort->u8PortId, pstOutputRes->u8SclId, pstOutputRes->stOrigOutPutParam.ePixelFormat);
                }
                else
                {
                    pstLockAttr = &g_stSclModRes.stJpeEmiLockAttr[pstOutputRes->u8SclId];
                    if (pstOutputRes->stOrigOutPutParam.ePixelFormat != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX
                        || pstLockAttr->eLockPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
                    {
                        MI_SCL_CHECK_LockJpeRealTimePixel(pstOutputRes->u8SclId, pstOutputRes->stOrigOutPutParam.ePixelFormat);
                    }
                    pstLockAttr->u32BindRefCnt++;
                }
            }
            else if (MI_SCL_CHECK_IsOutputHWRingH26x(pstBindSetting->u16BindMode, pstChnPeerInputPort))
            {
                pstSubDevRes->u32BindMringH26x++;
                MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, TRUE);
            }
        }
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(2779, "dev%d chn%d port%d not support or created\n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId,
                pstChnCurOutputPort->u8PortId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_DevRes_t *pstSubDevRes;
    MI_U32 u32RamSize;
    MI_U32 i;

    DBG_KMSG(2792, "input(%d-%d-%d-%d), output(%d-%d-%d-%d)\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u8DevId,
             pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PortId, pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId,
             pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PortId);
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PortId)
        == MI_SUCCESS)
    {
        pstDevRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u8DevId];
        pstChnRes = pstDevRes->pstChnRes[pstChnCurOutputPort->u16ChnId];
        MI_SCL_IMPL_LockChn(pstChnRes);
        for (i = 0; i < pstDevRes->u32MultiDevNum; i++)
        {
            pstSubDevRes = &g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[i]];
            pstOutputRes =
                &g_stSclModRes.stDevRes[pstSubDevRes->devId].pstChnRes[pstChnCurOutputPort->u16ChnId]->stOutputPortRes[pstChnCurOutputPort->u8PortId];
            if (MI_SCL_CHECK_IsOutputRealTimeJpeg(pstOutputRes->stBindSetting.u16BindMode, &pstOutputRes->stBindModeInfo))
            {
                g_stSclModRes.stJpeEmiLockAttr[pstOutputRes->u8SclId].u32BindRefCnt--;
                MI_SCL_CHECK_UnLockJpeRealTimePixel(pstOutputRes->u8SclId);
                if (pstOutputRes->bEnable == TRUE)
                {
                    u32RamSize = 0;
                    MI_SCL_TRANS_GetSclRamSize(pstOutputRes->u16RingLineCnt, pstOutputRes->stOrigOutPutParam.ePixelFormat,
                                               &pstOutputRes->stOrigOutPutParam.stSCLOutputSize, 0, &pstOutputRes->stOutputSizeBufAlign, &u32RamSize);
                    if (pstSubDevRes->u32MaxSclRamSize[pstOutputRes->u8SclId] == u32RamSize)
                    {
                        pstSubDevRes->u32MaxSclRamSize[pstOutputRes->u8SclId] = 0;
                        pstOutputRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                        MI_SCL_PASS_FindSclJpegRamMaxSize(pstSubDevRes->devId, pstChnCurOutputPort->u8PortId);
                    }
                }
            }
            else if (MI_SCL_CHECK_IsOutputHWRingH26x(pstOutputRes->stBindSetting.u16BindMode, pstChnPeerInputPort))
            {
                pstSubDevRes->u32BindMringH26x--;
                MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, FALSE);
            }
            pstOutputRes->u32BindCnt--;
            if (!pstOutputRes->u32BindCnt)
            {
                CamOsMemset(&pstOutputRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
                CamOsMemset(&pstOutputRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
                pstOutputRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                pstOutputRes->stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
            }
        }
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_WRN(2863, "dev%d chn%d port%d not support or created \n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId,
                pstChnCurOutputPort->u8PortId);
    }

    return MI_SUCCESS;
}

#endif
