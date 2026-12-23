#ifdef MI_VIF_IMPL_C

inline MI_S32 MI_VIF_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        strcpy(sPixel, "YUV422YUYV");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
    {
        strcpy(sPixel, "YUV422UYVY");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
    {
        strcpy(sPixel, "YUV422YVYU");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        strcpy(sPixel, "YUV422VYUY");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB8888)
    {
        strcpy(sPixel, "ARGB8888");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888)
    {
        strcpy(sPixel, "ABGR8888");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        strcpy(sPixel, "BGRA8888");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_RGB565)
    {
        strcpy(sPixel, "RGB565");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB1555)
    {
        strcpy(sPixel, "ARGB1555");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB4444)
    {
        strcpy(sPixel, "ARGB4444");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I2)
    {
        strcpy(sPixel, "I2");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I4)
    {
        strcpy(sPixel, "I4");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I8)
    {
        strcpy(sPixel, "I8");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        strcpy(sPixel, "YUV422SP");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        strcpy(sPixel, "YUV420SP");
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
    {
        strcpy(sPixel, "MAX");
    }
    else
    {
        sprintf(sPixel, "%s_%s", MI_VIF_BAYER_ID_NAME((ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX),
                MI_VIF_BAYER_BPP_NAME(ePixel));
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_VIF_TRANS_PixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId,
                                                MI_SYS_DataPrecision_e *peBitMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eSysPixelFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE)
    {
        DBG_ERR(55, "sys Pixel %d err\n", eSysPixelFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    else
    {
        *peBitMode = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
        *peBayerId = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;
    }

    return s32Ret;
}

MI_S32 MI_VIF_TRANS_MIPixelFormatToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode, MHalPixelFormat_e *peMhalPixel,
                                        MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eBayerId)
    {
        case E_MI_SYS_PIXEL_BAYERID_RG:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG;
            break;
        case E_MI_SYS_PIXEL_BAYERID_GR:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_GR;
            break;
        case E_MI_SYS_PIXEL_BAYERID_BG:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_BG;
            break;
        case E_MI_SYS_PIXEL_BAYERID_GB:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_GB;
            break;
        case E_MI_SYS_PIXEL_RGBIR_R0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_R0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_B0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_B0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G1:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G1;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G2:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G2;
            break;
        case E_MI_SYS_PIXEL_RGBIR_I0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_I0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G3:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G3;
            break;
        case E_MI_SYS_PIXEL_RGBIR_I1:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_I1;
            break;
        default:
            DBG_ERR(109, "sys pixel format %d err\n", eBayerId);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
            break;
    }

    switch (eBitMode)
    {
        case E_MI_SYS_DATA_PRECISION_8BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_8BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_10BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_10BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_12BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_12BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_14BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_14BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_16BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
            break;
        default:
            DBG_ERR(132, "sys eBitMode %d err\n", eBitMode);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_S32 MI_VIF_TRANS_PixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel, MHalDataPrecision_e *peMhalPre)
{
    MI_S32                 s32Ret   = MI_SUCCESS;
    MI_SYS_BayerId_e       eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (MI_VIF_CHECK_IsYuv422(eSysPixelFormat) == TRUE)
    {
        *peMhalPixel = (MHalPixelFormat_e)eSysPixelFormat;
        *peMhalPre   = E_MHAL_DATA_PRECISION_16BPP;
    }
    else
    {
        if (MI_VIF_TRANS_PixelFormatToBayerId(eSysPixelFormat, &eBayerId, &eBitMode) != MI_SUCCESS)
        {
            DBG_ERR(156, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        }

        if (MI_VIF_TRANS_MIPixelFormatToMhal(eBayerId, eBitMode, peMhalPixel, peMhalPre) != MI_SUCCESS)
        {
            DBG_ERR(162, "Trans bayerid %d, bitmode %d To mhal Fail\n", eBayerId, eBitMode);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        }
    }

    return s32Ret;
}

inline MI_U32 MI_VIF_TRANS_GetDevIdGroupIdFromModuleDevId(MI_U32 u32ModuleDevID, MI_U32 *pu32GroupId, MI_U32 *pu32GroupDevId)
{
    *pu32GroupId    = u32ModuleDevID / MI_VIF_MAX_DEV_PER_GROUP;
    *pu32GroupDevId = u32ModuleDevID % MI_VIF_MAX_DEV_PER_GROUP;

    return MI_SUCCESS;
}

inline MI_U32 MI_VIF_TRANS_GetPipeIdGroupIdFromModulePipeId(MI_U32 u32PipeId, MI_U32 *pu32PipeGroupId, MI_U32 *pu32PipePerGroupId)
{
    *pu32PipeGroupId    = u32PipeId / MI_VIF_MAX_PIPE_PER_GROUP;
    *pu32PipePerGroupId = u32PipeId % MI_VIF_MAX_PIPE_PER_GROUP;

    return MI_SUCCESS;
}

MI_U32 MI_VIF_TRANS_GroupStitchMaskToGroupNum(MI_U32 u32GroupStitchMask)
{
    MI_VIF_GROUP groupId;
    MI_U32       u32GroupMapCnt = 0;

    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
    {
        if (u32GroupStitchMask & (1 << groupId))
        {
            u32GroupMapCnt++;
        }
    }

    return u32GroupMapCnt;
}

MI_S32 MI_VIF_TRANS_SysOutputTaskToCommonBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_S32                  s32Ret     = MI_SUCCESS;
    MI_U8                   u8BufferId = 0;
    MI_U32                  u32PortIndex;
    MI_VIF_GROUP            groupId;
    MI_VIF_DEV              devIdPerGroup;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;

    MI_VIF_CHECK_POINTER(223, pstOutputTask);
    MI_VIF_CHECK_POINTER(224, pstDevRes);

    devIdPerGroup = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    pstGroupRes   = &g_pstVifModRes->stGroupRes[pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP];

    for (groupId = 0; groupId < MI_VIF_MAX_GROUP_NUM; groupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes;
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes;

        if (!(pstGroupRes->stGroupAttr.u32GroupStitchMask & (1 << groupId)))
        {
            continue;
        }

        pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_VIF_IMPL_PortRes_t        *pstSubDevPortRes  = &pstSubDevRes->stPortRes[u32PortIndex];
            MI_VIF_IMPL_CommonBuffInfo_t *pstOutputBuffInfo = &pstSubDevPortRes->stOutputBufferInfo;

            memset(pstOutputBuffInfo, 0, sizeof(MI_VIF_IMPL_CommonBuffInfo_t));

            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
            {
                MHal_VIF_WorkMode_e eVifWorkMode = (pstSubDevPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                                                       ? E_MHAL_VIF_WORK_MODE_REALTIME
                                                       : E_MHAL_VIF_WORK_MODE_FRAMEMODE;

                if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    pstOutputBuffInfo->u16BuffWidth = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u16Width;
                    if (eVifWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE && pstSubGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                    {
                        pstOutputBuffInfo->u16BuffHeight = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u16Height
                                                           - pstSubDevPortRes->u32OutputExtHeight * 2;
                    }
                    else
                    {
                        pstOutputBuffInfo->u16BuffHeight = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u16Height
                                                           - pstSubDevPortRes->u32OutputExtHeight;
                    }
                    pstOutputBuffInfo->u16BuffStride[0] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u32Stride[0];
                    pstOutputBuffInfo->u16BuffStride[1] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u32Stride[1];
                    pstOutputBuffInfo->u16BuffStride[2] = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u32Stride[2];
                    pstOutputBuffInfo->phyAddr[0]       = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.phyAddr[0];
                    pstOutputBuffInfo->phyAddr[1]       = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.phyAddr[1];
                    pstOutputBuffInfo->phyAddr[2]       = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.phyAddr[2];
                    pstOutputBuffInfo->eBuffPixel       = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.ePixelFormat;
                    pstOutputBuffInfo->eCompressMode    = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.eCompressMode;
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16X = 0;
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16Y = 0;
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16Width =
                        pstOutputBuffInfo->u16BuffWidth;
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.stContentCropWindow.u16Height =
                        pstOutputBuffInfo->u16BuffHeight;
                    pstOutputBuffInfo->ePhylayoutType = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.ePhylayoutType;
                    pstOutputBuffInfo->u32BufferSize  = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u32BufSize;
                }
                else if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
                {
                    if (pstGroupRes->u32GroupMapCnt
                        != pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.u8SubPlaneNum)
                    {
                        DBG_WRN(301, "u32GroupMapCnt %d, SubPlaneNum %d not the same\n", pstGroupRes->u32GroupMapCnt,
                                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.u8SubPlaneNum);
                    }

                    pstOutputBuffInfo->u16BuffWidth =
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Width;
                    if (eVifWorkMode == E_MHAL_VIF_WORK_MODE_FRAMEMODE && pstSubGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                    {
                        pstOutputBuffInfo->u16BuffHeight =
                            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Height
                            - pstSubDevPortRes->u32OutputExtHeight * 2;
                    }
                    else
                    {
                        pstOutputBuffInfo->u16BuffHeight =
                            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Height
                            - pstSubDevPortRes->u32OutputExtHeight;
                    }
                    pstOutputBuffInfo->u16BuffStride[0] =
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Stride[0];
                    pstOutputBuffInfo->u16BuffStride[1] =
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u16Stride[1];
                    pstOutputBuffInfo->phyAddr[0] =
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].phyAddr[0];
                    pstOutputBuffInfo->phyAddr[1] =
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].phyAddr[1];
                    pstOutputBuffInfo->eBuffPixel =
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].ePixelFormat;
                    pstOutputBuffInfo->eCompressMode =
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].eCompressMode;
                    pstOutputBuffInfo->u32BufferSize =
                        pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferId].u32BufSize;
                    pstOutputBuffInfo->ePhylayoutType = NORMAL_FRAME_DATA;
                    u8BufferId++;
                }
                else
                {
                    DBG_ERR(360, "buffer type %d no support \n", pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType);
                    s32Ret = MI_ERR_VIF_NOT_SUPPORT;
                    continue;
                }

                if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->bCrcCheck)
                {
                    pstOutputBuffInfo->eCrcMode = E_MHAL_CRC_AFTER_FRM;
                }
            }
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_TRANS_WdmaTypeToInfo(MHal_VIF_FrameEventType_e eType, char *sEvent, MI_U32 *u32IrqCount, MI_VIF_IMPL_PortRes_t *pstPortRes)
{
    MI_VIF_CHECK_POINTER(382, sEvent);
    MI_VIF_CHECK_POINTER(383, u32IrqCount);
    MI_VIF_CHECK_POINTER(384, pstPortRes);

    switch (eType)
    {
        case E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE:
            pstPortRes->u32WdmaOsCnt++;
            *u32IrqCount = pstPortRes->u32WdmaOsCnt;
            strcpy(sEvent, "oversize");
            break;
        case E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC:
            pstPortRes->u32WdmaDvCnt++;
            *u32IrqCount = pstPortRes->u32WdmaDvCnt;
            strcpy(sEvent, "double vsync");
            break;
        case E_VIF_FRAME_EVENT_WDMA_FRAME_START:
            pstPortRes->u32WdmaFsNum++;
            *u32IrqCount = pstPortRes->u32WdmaFsNum;
            strcpy(sEvent, "FS");
            break;
        case E_VIF_FRAME_EVENT_WDMA_DONE:
            pstPortRes->u32WdmaDoneNum++;
            *u32IrqCount = pstPortRes->u32WdmaDoneNum;
            strcpy(sEvent, "done");
            break;
        case E_VIF_FRAME_EVENT_WDMA_LINE_CNT:
            pstPortRes->u32WdmaLCNum++;
            *u32IrqCount = pstPortRes->u32WdmaLCNum;
            strcpy(sEvent, "Line Cnt");
            break;
        default:
            *u32IrqCount = 0;
            strcpy(sEvent, "NULL Event");
            break;
    }

    return MI_SUCCESS;
}

#endif
