#ifdef MI_VIF_IMPL_C

MI_U8 MI_VIF_DEBUG_GetDevDebugLevel(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP               u32GroupId     = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_U32                     u32DevPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_DevCtlAttr_t *pstDevCtlAttr  = &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId].stDevCtlAttr[u32DevPerGroup];

    return pstDevCtlAttr->u32DevDebugLevel;
}

void MI_VIF_DEBUG_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    struct file  *fp = NULL;
    mm_segment_t  fs;
    struct inode *inode;

    fp = filp_open((char *)pu8Name, O_RDWR | O_CREAT, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(56, "Open %s Faild fp=%ld\n", pu8Name, PTR_ERR(fp));
        return;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    inode     = fp->f_inode;
    u32Offset = inode->i_size;
    fp->f_op->llseek(fp, u32Offset, SEEK_SET);

    if (kernel_write(fp, (char *)pu8Buf, u32Len, &fp->f_pos) != u32Len)
    {
        DBG_ERR(70, "fwrite %s failed\n", pu8Name);
    }
    else
    {
        DBG_WRN(74, "dump file(%s) v1 ok len:%d offset %d\n", pu8Name, u32Len, u32Offset);
    }

    set_fs(fs);
    filp_close(fp, NULL);
}

void MI_VIF_DEBUG_DumpFrame(MI_VIF_IMPL_DevRes_t *pDevCtx, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskStatus_e eStatus)
{
    MI_U8                   aName[128];
    MI_U64                  u64Time      = 0;
    MI_U8                  *pBuffer      = NULL;
    MI_U8                   i            = 0;
    MI_U8                   u8Buffnum    = 0;
    MI_U32                  u32Stride    = 0;
    MI_U16                  u16Width     = 0;
    MI_U16                  u16Height    = 0;
    MI_SYS_PixelFormat_e    ePixel       = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    MI_U32                  u32BuffSize  = 0;
    MI_PHY                  phyaddr      = 0;
    MI_VIF_GROUP            groupId      = pDevCtx->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes  = &g_pstVifModRes->stGroupRes[groupId];
    MI_U32                  u32PortIndex = 0;
    MI_SYS_BufInfo_t       *pstBufInfo   = NULL;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        MI_VIF_IMPL_PortDbgInfo_t *pstPortDebugInfo = &pDevCtx->stPortRes[u32PortIndex].stPortDbgInfo;

        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];
        if (pstBufInfo == NULL || pstPortDebugInfo->u32DumpCnt == 0)
        {
            continue;
        }

        if (pstPortDebugInfo->bOnlyDumpDropFrame == TRUE)
        {
            if (eStatus != E_MI_SYS_TASK_DROP || pDevCtx->stPortRes[u32PortIndex].bEnable == FALSE)
            {
                continue;
            }
            DBG_KMSG("devid=%d bDumpDropFrame=%d fbaddr=%llx path=%s DumpCnt=%d\n", pDevCtx->u8DevId, pstPortDebugInfo->bOnlyDumpDropFrame,
                     pstBufInfo->stFrameData.phyAddr[0], pstPortDebugInfo->s8DumpPath, pstPortDebugInfo->u32DumpCnt);
        }

        pstPortDebugInfo->u32DumpCnt--;
        if (pstPortDebugInfo->u32DumpCnt == 0)
        {
            pstPortDebugInfo->bOnlyDumpDropFrame = FALSE;
        }

        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            phyaddr     = pstBufInfo->stFrameData.phyAddr[0];
            u32Stride   = pstBufInfo->stFrameData.u32Stride[0];
            u16Width    = pstBufInfo->stFrameData.u16Width;
            u16Height   = pstBufInfo->stFrameData.u16Height;
            u32BuffSize = pstBufInfo->stFrameData.u32BufSize;
            ePixel      = pstBufInfo->stFrameData.ePixelFormat;
            u8Buffnum   = 1;
        }
        else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            phyaddr     = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0];
            u32Stride   = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride[0];
            u16Width    = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Width;
            u16Height   = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
            u32BuffSize = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
            ePixel      = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePixelFormat;
            u8Buffnum   = pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
        }
        else
        {
            continue;
        }

        for (i = 0; i < u8Buffnum; i++)
        {
            CamOsTimespec_t stTime1;

            CamOsGetMonotonicTime(&stTime1);
            u64Time = (MI_U64)stTime1.nSec * 1000000 + (MI_U64)stTime1.nNanoSec / 1000;

            if (pstGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_OFF)
            {
                if (pstPortDebugInfo->u32DumpCnt == 0)
                {
                    CamOsSnprintf((char *)aName, sizeof(aName), "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_%llu.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride, u64Time);
                }
                else
                {
                    CamOsSnprintf((char *)aName, sizeof(aName), "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride);
                }
                pBuffer = mi_sys_Vmap(phyaddr, u32BuffSize, FALSE);
                MI_VIF_DEBUG_WriteFile(aName, pBuffer, u32BuffSize, 0);
                mi_sys_UnVmap(pBuffer);
            }
            else
            {
                MI_U32 u32Size = u32Stride * pDevCtx->stPortRes[u32PortIndex].stOutputPortAttr.stCapRect.u16Height;

                u16Height = u16Height / 2;
                if (pstPortDebugInfo->u32DumpCnt == 0)
                {
                    CamOsSnprintf((char *)aName, sizeof(aName), "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr1_%llu.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride, u64Time);
                }
                else
                {
                    CamOsSnprintf((char *)aName, sizeof(aName), "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr1.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride);
                }
                pBuffer = mi_sys_Vmap(phyaddr, u32BuffSize, FALSE);
                MI_VIF_DEBUG_WriteFile(aName, pBuffer, u32Size, 0);
                mi_sys_UnVmap(pBuffer);

                if (pstPortDebugInfo->u32DumpCnt == 0)
                {
                    CamOsSnprintf((char *)aName, sizeof(aName), "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr2_%llu.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride, u64Time);
                }
                else
                {
                    CamOsSnprintf((char *)aName, sizeof(aName), "%s/mi_vifDev%dPort%d_%dx%d_Pixel%d_stride%d_Hdr2.raw", pstPortDebugInfo->s8DumpPath,
                            pDevCtx->u8DevId, u32PortIndex, u16Width, u16Height, ePixel, u32Stride);
                }
                pBuffer = mi_sys_Vmap(phyaddr + u32Size, u32Size, FALSE);
                MI_VIF_DEBUG_WriteFile(aName, pBuffer, u32Size, 0);
                mi_sys_UnVmap(pBuffer);
            }
        }
    }
}

void MI_VIF_DEBUG_LimitChangeRange(MI_U32 *pu32ChangeSize, MI_U32 *pu32Offset, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32BuffSize = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32BufSize;
    MI_U32 u32stride   = pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32Stride[0];

    if (*pu32ChangeSize < u32stride * 2)
    {
        *pu32ChangeSize = u32stride * 2;
    }
    else if (*pu32ChangeSize > u32BuffSize / 2)
    {
        *pu32ChangeSize = u32BuffSize / 2;
    }

    if (*pu32Offset > u32BuffSize - u32stride * 2)
    {
        *pu32Offset     = u32BuffSize - u32stride * 2;
        *pu32ChangeSize = u32stride * 2;
    }
    else if (*pu32Offset + *pu32ChangeSize > u32BuffSize)
    {
        *pu32ChangeSize = u32BuffSize - *pu32Offset;
    }

    if (pstOutputTask->pastOutputPortBufInfo[0]->bCrcCheck)
    {
        if (*pu32Offset + *pu32ChangeSize > u32BuffSize - 16)
        {
            *pu32ChangeSize = u32BuffSize - *pu32Offset - 16;
        }
    }
}

void MI_VIF_DEBUG_ChangeBuf(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8          *pbuffer       = NULL;
    MI_U8          *pos           = NULL;
    MI_PHY          phyaddr       = 0;
    MI_U64          u64time       = 0;
    MI_U64          u64Random     = 0;
    MI_U32          u32PortIndex  = 0;
    MI_U32          u32BuffSize   = 0;
    MI_U32          u32ChangeSize = 0;
    MI_U32          u32Offset     = 0;
    MI_U8           u8value       = 0;
    CamOsTimespec_t stTime;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        MI_VIF_GROUP               u32VifGroup        = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_DEV                 u32VifDevIdInGroup = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr =
            &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32VifGroup].stDevCtlAttr[u32VifDevIdInGroup].stPortCtlAttr[u32PortIndex];
        MI_VIF_OutputPortAttr_t   *pstOutputPortAttr = &pstDevRes->stPortRes[u32PortIndex].stOutputPortAttr;
        MI_VIF_IMPL_PortDbgInfo_t *pstPortDebugInfo  = &pstDevRes->stPortRes[u32PortIndex].stPortDbgInfo;

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]
            && (pstPortCtlAttr->u8ChangeBufMode == E_MI_VIF_MODE_CONSTANT || pstPortCtlAttr->u8ChangeBufMode >= E_MI_VIF_MODE_CONSTANT_VFC
                || pstPortDebugInfo->u32ChangeBufCnt))
        {
            u32BuffSize = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.u32BufSize;
            phyaddr     = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.phyAddr[0];
            pbuffer     = mi_sys_Vmap(phyaddr, u32BuffSize, FALSE);
            if (!pbuffer)
            {
                DBG_ERR(296, "mi_sys_Vmap failed, no memory!!!");
                return;
            }

            CamOsGetMonotonicTime(&stTime);
            u64time = stTime.nNanoSec / ((stTime.nNanoSec & 0xfff) | 1);

            CamOsMathDivU64(u64time, u32BuffSize, &u64Random);
            u32ChangeSize = u64Random;

            if (pstPortCtlAttr->u8ChangeBufMode == E_MI_VIF_MODE_ONCE_VFC_PPS)
            {
                CamOsMathDivU64(u64time, 96, &u64Random);
            }
            else if (pstPortCtlAttr->u8ChangeBufMode == E_MI_VIF_MODE_CONSTANT_VFC)
            {
                CamOsMathDivU64(u64time, 192, &u64Random);
            }
            else
            {
                CamOsMathDivU64(u64time, u32BuffSize, &u64Random);
                if (pstOutputPortAttr->eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0 && u64Random < 96)
                {
                    u64Random = 96;
                }
            }
            u32Offset = u64Random;

            CamOsMathDivU64(u64time, 255, &u64Random);
            u8value = u64Random;

            MI_VIF_DEBUG_LimitChangeRange(&u32ChangeSize, &u32Offset, pstOutputTask);
            pos = pbuffer + u32Offset;
            memset(pos, u8value, u32ChangeSize);
            mi_sys_UnVmap(pbuffer);

            if (pstPortDebugInfo->u32ChangeBufCnt)
            {
                pstPortDebugInfo->u32ChangeBufCnt--;
            }

            DBG_KMSG("Change Buffer dev:%u: u32Offset:%u u32ChangeSize:%u u8value:%u pts:%llu\n", pstDevRes->u8DevId, u32Offset,
                     u32ChangeSize, u8value, pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts);
        }
    }
}

void MI_VIF_DEBUG_GetBufCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32PortIndex   = 0;
    MI_U64 u64PtsInterVal = 0;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            MI_VIF_IMPL_PortDbgInfo_t *pstPortDebugInfo = &pstDevRes->stPortRes[u32PortIndex].stPortDbgInfo;

            pstPortDebugInfo->u32FinishCnt++;
            if (pstPortDebugInfo->u32FinishCnt == 1)
            {
                mi_sys_RecodeTimeStamp(364, "VIF_FirstFrameDone");
            }
            pstPortDebugInfo->u32FrameCntpers++;
            {
                CamOsTimespec_t stTime1;

                CamOsGetMonotonicTime(&stTime1);
                pstPortDebugInfo->u64DoneFramePts = (MI_U64)stTime1.nSec * 1000000 + (MI_U64)stTime1.nNanoSec / 1000;
            }

            if (CamOsJiffiesDiff(pstPortDebugInfo->u64PerFramePts, pstPortDebugInfo->u64DoneFramePts) > 1000000)
            {
                u64PtsInterVal               = pstPortDebugInfo->u64DoneFramePts - pstPortDebugInfo->u64PerFramePts;
                pstPortDebugInfo->u16PortFps = (MI_U64)(pstPortDebugInfo->u32FrameCntpers * 1000000) / u64PtsInterVal;
                pstPortDebugInfo->u16FloatFps =
                    ((MI_U64)(pstPortDebugInfo->u32FrameCntpers * 1000000) - pstPortDebugInfo->u16PortFps * u64PtsInterVal) * 100
                    / u64PtsInterVal;
                pstPortDebugInfo->u32FrameCntpers = 0;
                pstPortDebugInfo->u64PerFramePts  = pstPortDebugInfo->u64DoneFramePts;

                if (pstPortDebugInfo->u16PortFps * 1000 + pstPortDebugInfo->u16FloatFps
                    < pstPortDebugInfo->u16FpsTh * 1000 + pstPortDebugInfo->u16FpsFloatTh)
                {
                    DBG_WRN(386, "chn%d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstOutputTask->u32ChnId, u32PortIndex,
                            pstPortDebugInfo->u16PortFps, pstPortDebugInfo->u16FloatFps, pstPortDebugInfo->u16FpsTh,
                            pstPortDebugInfo->u16FpsFloatTh);
                }
            }
        }
    }
}

MI_S32 MI_VIF_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32            u32GroupId   = 0;
    MI_U32            u32VifDevIdx = 0;
    MI_VIF_DevAttr_t *pstDevAttr   = NULL;
    MI_S8             s8Pixel[128];

    memset(s8Pixel, 0, sizeof(s8Pixel));

    MI_VIF_BUGON(404, !handle.OnPrintOut);

    handle.OnPrintOut(
        handle, "\n----------------------------------dump Group Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%11s%9s%5s\n", "groupId", "Intf", "Work", "Clkedge", "Hdr");
    for (u32GroupId = 0; u32GroupId < MI_VIF_MAX_GROUP_NUM; u32GroupId++)
    {
        MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_pstVifModRes->stGroupRes[u32GroupId];

        if (pstGroupRes->bCreate == TRUE)
        {
            handle.OnPrintOut(handle, "%9d", u32GroupId);
            handle.OnPrintOut(handle, "%6s", MI_VIF_INTF_MODE_NAME(pstGroupRes->stGroupAttr.eIntfMode));
            handle.OnPrintOut(handle, "%11s", MI_VIF_WORK_MODE_NAME(pstGroupRes->stGroupAttr.eWorkMode));
            handle.OnPrintOut(handle, "%9d", pstGroupRes->stGroupAttr.eClkEdge);
            handle.OnPrintOut(handle, "%5d\n", pstGroupRes->stGroupAttr.eHDRType);
        }
    }

    handle.OnPrintOut(handle, "\n----------------------------------dump Dev Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%7s%7s%15s%12s%8s%10s\n", "Dev", "FsCnt", "FdCnt", "incrop", "infmt", "capsel", "rstcnt");
    for (u32VifDevIdx = 0; u32VifDevIdx < MI_VIF_MAX_DEV_NUM; u32VifDevIdx++)
    {
        MI_VIF_GROUP          groupId       = u32VifDevIdx / MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_DEV            devIdPerGroup = u32VifDevIdx % MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_IMPL_DevRes_t *pstDevRes     = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdPerGroup];

        if (pstDevRes->bEnable)
        {
            pstDevAttr = &pstDevRes->stDevAttr;
            MI_VIF_TRANS_PixelToString(pstDevAttr->eInputPixel, s8Pixel);
            handle.OnPrintOut(handle, "%5d", u32VifDevIdx);
            handle.OnPrintOut(handle, "%7d", pstDevRes->u32FramestartNum);
            handle.OnPrintOut(handle, "%7d", pstDevRes->u32FramedoneNum);
            handle.OnPrintOut(handle, "(%d,%d,%4d,%4d)", pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y,
                              pstDevAttr->stInputRect.u16Width, pstDevAttr->stInputRect.u16Height);
            handle.OnPrintOut(handle, "%12s", s8Pixel);
            handle.OnPrintOut(handle, "%8d", pstDevAttr->eField);
            handle.OnPrintOut(handle, "(%2d,%2d,%2d)\n", pstDevRes->u32ResetDevCnt[0], pstDevRes->u32ResetDevCnt[1],
                              pstDevRes->u32ResetDevCnt[2]);
        }
    }

    handle.OnPrintOut(handle, "%5s%12s%12s%12s%12s%12s%12s\n", "Dev", "AsyncCnt", "EnqCnt", "BarCnt", "CheckCnt", "DequCnt", "DropCnt");
    for (u32VifDevIdx = 0; u32VifDevIdx < MI_VIF_MAX_DEV_NUM; u32VifDevIdx++)
    {
        MI_VIF_GROUP          groupId       = u32VifDevIdx / MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_DEV            devIdPerGroup = u32VifDevIdx % MI_VIF_MAX_DEV_PER_GROUP;
        MI_VIF_IMPL_DevRes_t *pstDevRes     = &g_pstVifModRes->stGroupRes[groupId].stDevRes[devIdPerGroup];

        if (pstDevRes->bEnable)
        {
            handle.OnPrintOut(handle, "%5d", u32VifDevIdx);
            handle.OnPrintOut(handle, "%12d", pstDevRes->u32AsyncOutPutTaskCnt);
            handle.OnPrintOut(handle, "%12d", pstDevRes->u32EnqueCnt);
            handle.OnPrintOut(handle, "%12d", pstDevRes->u32BarrierCnt);
            handle.OnPrintOut(handle, "%12d", pstDevRes->u32CheckCnt);
            handle.OnPrintOut(handle, "%12d", pstDevRes->u32DequeCnt);
            handle.OnPrintOut(handle, "%12d\n", pstDevRes->u32DropTaskCnt);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U8 u8PipeId = 0;
    MI_U8 u8PortId = 0;

    handle.OnPrintOut(handle,
                      "\n-------------------------------------dump pipe attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%6s%8s%7s%5s%15s%11s%7s%8s%10s\n", "PipeId", "PortId", "DevId", "Hdn", "crop", "Dest", "Pixel", "wkmode",
                      "Compress");
    for (u8PipeId = 0; u8PipeId < MI_VIF_MAX_PIPE_NUM; u8PipeId++)
    {
        MI_VIF_IMPL_PipeAttr_t *pstVifPipeAttr = &g_pstVifModRes->stPipeAttr[u8PipeId];

        if (pstVifPipeAttr->bUsed == TRUE && pstVifPipeAttr->stPipecfg.u32PipeEnable == TRUE)
        {
            for (u8PortId = 0; u8PortId < MI_VIF_MAX_PORT_NUM; u8PortId++)
            {
                MHal_VIF_PortCfg_t *pstPortCfg = &pstVifPipeAttr->stPipePortCfg[u8PortId];

                if (pstPortCfg->u32Port_EN == TRUE)
                {
                    handle.OnPrintOut(handle, "%6d", u8PipeId);
                    handle.OnPrintOut(handle, "%8d", u8PortId);
                    handle.OnPrintOut(handle, "%7d", pstVifPipeAttr->u8VifDevId);
                    handle.OnPrintOut(handle, "%5d", pstVifPipeAttr->stPipecfg.u32H_DNSample_EN);
                    handle.OnPrintOut(handle, "(%d,%d,%4d,%4d)", pstPortCfg->stInputCropWind.u16X, pstPortCfg->stInputCropWind.u16Y,
                                      pstPortCfg->stInputCropWind.u16Width, pstPortCfg->stInputCropWind.u16Height);
                    handle.OnPrintOut(handle, "(%4dx%4d)", pstPortCfg->u32OutputWidth, pstPortCfg->u32OutputHeight);
                    handle.OnPrintOut(handle, "%7d", pstPortCfg->eOutPixFormat);
                    handle.OnPrintOut(handle, "%8d", pstPortCfg->eWorkMode);
                    handle.OnPrintOut(handle, "%10d\n", pstPortCfg->ePixelCompressMode);
                }
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_VIF_GROUP           u32GroupIndex = 0;
    MI_VIF_PORT            u32PortIndex  = 0;
    MI_VIF_IMPL_PortRes_t *pPortCtx      = NULL;
    MI_U8                  u8VifDevIdx   = 0;
    MI_S8                  s8Pixel[MI_VIF_MAX_DEV_NUM][20];

    memset(s8Pixel, 0, sizeof(s8Pixel));

    MI_VIF_BUGON(545, !handle.OnPrintOut);

    handle.OnPrintOut(
        handle, "\n-------------------------------------dump outport attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%6s%8s%8s%10s%7s%7s\n", "Dev", "Port", "wFsNum", "wLCNum", "wDoneNum", "Dvcnt", "Oscnt");
    for (u32GroupIndex = 0; u32GroupIndex < MI_VIF_MAX_GROUP_NUM; u32GroupIndex++)
    {
        for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_MAX_DEV_PER_GROUP; u8VifDevIdx++)
        {
            MI_VIF_IMPL_DevRes_t *pstDevRes = &g_pstVifModRes->stGroupRes[u32GroupIndex].stDevRes[u8VifDevIdx];

            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
                if (pPortCtx->bEnable == TRUE)
                {
                    handle.OnPrintOut(handle, "%5d%6d", pstDevRes->u8DevId, u32PortIndex);
                    handle.OnPrintOut(handle, "%8d", pPortCtx->u32WdmaFsNum);
                    handle.OnPrintOut(handle, "%8d", pPortCtx->u32WdmaLCNum);
                    handle.OnPrintOut(handle, "%10d", pPortCtx->u32WdmaDoneNum);
                    handle.OnPrintOut(handle, "%7d", pPortCtx->u32WdmaDvCnt);
                    handle.OnPrintOut(handle, "%7d", pPortCtx->u32WdmaOsCnt);
                    handle.OnPrintOut(handle, "\n");
                }
            }
        }
    }

    handle.OnPrintOut(handle, "\n%5s%6s%15s%11s%10s%6s%5s%6s%15s%10s%10s%11s%14s%5s\n", "Dev", "Port", "Cap_size", "Dest_size", "Fmt",
                      "Rate", "CRC", "Atom", "MetaInfo", "OutCount", "Addr0Cnt", "FailCount", "EnqFailCount", "Fps");
    for (u32GroupIndex = 0; u32GroupIndex < MI_VIF_MAX_GROUP_NUM; u32GroupIndex++)
    {
        for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_MAX_DEV_PER_GROUP; u8VifDevIdx++)
        {
            MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr =
                g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupIndex].stDevCtlAttr[u8VifDevIdx].stPortCtlAttr;
            MI_VIF_IMPL_DevRes_t *pstDevRes = &g_pstVifModRes->stGroupRes[u32GroupIndex].stDevRes[u8VifDevIdx];

            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
                if (pPortCtx->bEnable == TRUE)
                {
                    handle.OnPrintOut(handle, "%5d%6d", pstDevRes->u8DevId, u32PortIndex);
                    handle.OnPrintOut(handle, "(%u,%u,%4u,%4u)", pPortCtx->stOutputPortAttr.stCapRect.u16X,
                                      pPortCtx->stOutputPortAttr.stCapRect.u16Y, pPortCtx->stOutputPortAttr.stCapRect.u16Width,
                                      pPortCtx->stOutputPortAttr.stCapRect.u16Height);
                    handle.OnPrintOut(handle, "(%4u,%4u)", pPortCtx->stOutputPortAttr.stDestSize.u16Width,
                                      pPortCtx->stOutputPortAttr.stDestSize.u16Height);
                    MI_VIF_TRANS_PixelToString(pPortCtx->stOutputPortAttr.ePixFormat,
                                               s8Pixel[u32GroupIndex * MI_VIF_MAX_DEV_PER_GROUP + u32PortIndex]);
                    handle.OnPrintOut(handle, "%10s", s8Pixel[u32GroupIndex * MI_VIF_MAX_DEV_PER_GROUP + u32PortIndex]);
                    handle.OnPrintOut(handle, "%6d", pPortCtx->stOutputPortAttr.eFrameRate);
                    handle.OnPrintOut(handle, "%5d", pstPortCtlAttr[u32PortIndex].bCrcEnable);
                    handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pPortCtx->stAtomTask));
                    handle.OnPrintOut(handle, "%15llx", pPortCtx->u64MetaInfo);
                    handle.OnPrintOut(handle, "%10x", pPortCtx->stPortDbgInfo.u32FinishCnt);
                    handle.OnPrintOut(handle, "%10llx", pPortCtx->u64Addr0Cnt);
                    handle.OnPrintOut(handle, "%11x", pPortCtx->stPortDbgInfo.u32GetFailCount);
                    handle.OnPrintOut(handle, "%14x", pPortCtx->stPortDbgInfo.u32EnqFailCount);
                    handle.OnPrintOut(handle, "%6d.%02d\n", pPortCtx->stPortDbgInfo.u16PortFps, pPortCtx->stPortDbgInfo.u16FloatFps);
                }
            }
        }
    }

    handle.OnPrintOut(handle, "\n%5s%6s%12s%12s%12s%11s%11s\n", "Dev", "Port", "Recv_size", "Out_size", "SubOut_size", "FifoDepth",
                      "WInactive");
    for (u32GroupIndex = 0; u32GroupIndex < MI_VIF_MAX_GROUP_NUM; u32GroupIndex++)
    {
        for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_MAX_DEV_PER_GROUP; u8VifDevIdx++)
        {
            MI_VIF_IMPL_DevRes_t *pstDevRes = &g_pstVifModRes->stGroupRes[u32GroupIndex].stDevRes[u8VifDevIdx];

            for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
            {
                MHal_VIF_PortStat_t  stMhalPortStat;
                MHal_VIF_FrameInfo_t stMhalFrameInfo;

                pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
                if (pPortCtx->bEnable == TRUE)
                {
                    memset(&stMhalPortStat, 0, sizeof(MHal_VIF_PortStat_t));
                    memset(&stMhalFrameInfo, 0, sizeof(MHal_VIF_FrameInfo_t));
                    if (pstDevRes->u32PipeId < MI_VIF_MAX_PIPE_NUM)
                    {
                        MI_VIF_DRVCFG_PortStatQuery(pstDevRes->u32PipeId, u32PortIndex, &stMhalPortStat);
                        MI_VIF_DRVCFG_QueryFrameInfo(pPortCtx, pstDevRes->u32PipeId, &stMhalFrameInfo);
                        handle.OnPrintOut(handle, "%5d%6d ", pstDevRes->u8DevId, u32PortIndex);
                        handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalPortStat.nReceiveWidth, stMhalPortStat.nReceiveHeight);
                        handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalPortStat.nOutputWidth, stMhalPortStat.nOutputHeight);
                        handle.OnPrintOut(handle, "(%4u,%4u) ", stMhalPortStat.nSubOutputWidth, stMhalPortStat.nSubOutputHeight);
                        handle.OnPrintOut(handle, "%10u", stMhalFrameInfo.u8ValidCnt);
                        handle.OnPrintOut(handle, "%11u", stMhalFrameInfo.u8WdmaInactive);
                        handle.OnPrintOut(handle, "\n");
                    }
                }
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_VIF_BUGON(668, !handle.OnPrintOut);

    handle.OnPrintOut(handle, "\r\n dump        \t[devid portid /path cnt DumpDrop];\n");
    handle.OnPrintOut(handle, "\r\n initatom    \t[devid InitAtom];\n");
    handle.OnPrintOut(handle, "\r\n erasebuffer \t[devid portid bEraseBuffer];\n");
    handle.OnPrintOut(handle, "\r\n devmask     \t[devid bMask];\n");
    handle.OnPrintOut(handle, "\r\n enport      \t[devid portid bEn];\n");
    handle.OnPrintOut(handle, "\r\n cfgport     \t[devid portid crop(x,y,width,height) dest(width,height) pixel];\n");
    handle.OnPrintOut(handle, "\r\n resethw     \t[devid eResetType(0:FIFO 1:wdma 2:AFIFO_WDMA_GROUP 3:FIFO_WDMA_DEV)];\n");
    handle.OnPrintOut(handle, "\r\n fpsth     \t[devid portid FpsTh FpsFloatTh];\n");
    handle.OnPrintOut(handle, "\r\n ptsth     \t[devid portid ptsmax ptsmin];\n");
    handle.OnPrintOut(handle, "\r\n fifofull  \t[devid cnt];\n");
    handle.OnPrintOut(handle, "\r\n crc       \t[devid enable];\n");
    handle.OnPrintOut(handle, "\r\n patgen    \t[grouid w h fps fmt chn fieldEn En];\n");
    handle.OnPrintOut(handle, "\r\n datagen    \t[grouid En];\n");
    handle.OnPrintOut(handle, "\r\n forcedeque  \t[devid portid curwrite validcnt wdmainactive], curwrite !=0, will use validcnt/wdmainactive param;\n");
    handle.OnPrintOut(handle, "\r\n debuglv    \t[devid level] buffer debug(0x1), check_loop(0x2), check_isr(0x4), check_flow(0x8), check_latency(0x80);\n");
    handle.OnPrintOut(handle, "\r\n changebuf  \t[devid portid changecnt (bdump, mode) ];once(0), once_vfs_pps(1), constant(2), constant_vfs_pps(3) \n");
    handle.OnPrintOut(handle, "\r\n switchsnr    \t[snrpadid vifdevid];\n");

    return MI_SUCCESS;
}

static MI_BOOL _MI_VIF_DEBUG_CheckDevPort(MI_SYS_DEBUG_HANDLE_t handle, MI_VIF_DEV u32VifDev, MI_VIF_PORT u32VifPort)
{
    if (u32VifDev >= MI_VIF_MAX_DEV_NUM || u32VifPort >= MI_VIF_MAX_PORT_NUM)
    {
        handle.OnPrintOut(handle, "dev %d port %d not support\n", u32VifDev, u32VifPort);
        return FALSE;
    }

    return TRUE;
}

MI_S32 MI_VIF_DEBUG_ProcDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                 s32Ret             = MI_SUCCESS;
    MI_VIF_PORT            u32PortIndex       = 0;
    MI_VIF_DEV             u32VifDev          = 0;
    MI_VIF_GROUP           u32VifGroup        = 0;
    MI_VIF_DEV             u32VifDevIdInGroup = 0;
    MI_VIF_IMPL_DevRes_t  *pstDevRes          = NULL;
    MI_VIF_IMPL_PortRes_t *pstPortRes         = NULL;

    MI_VIF_BUGON(703, !handle.OnPrintOut);

    if (argc > 3)
    {
        u32VifDev          = CamOsStrtoul((char *)argv[1], NULL, 10);
        u32PortIndex       = CamOsStrtoul((char *)argv[2], NULL, 10);
        if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, u32PortIndex))
        {
            return s32Ret;
        }
        u32VifGroup        = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
        u32VifDevIdInGroup = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;
        pstDevRes          = &g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup];
        pstPortRes         = &pstDevRes->stPortRes[u32PortIndex];
        CamOsSnprintf((char *)pstPortRes->stPortDbgInfo.s8DumpPath, sizeof(pstPortRes->stPortDbgInfo.s8DumpPath), "%s", (char *)argv[3]);

        if (argc > 4)
        {
            pstPortRes->stPortDbgInfo.u32DumpCnt = CamOsStrtoul((char *)argv[4], NULL, 10);
        }
        else
        {
            pstPortRes->stPortDbgInfo.u32DumpCnt = 1;
        }

        if (argc > 5)
        {
            pstPortRes->stPortDbgInfo.bOnlyDumpDropFrame = CamOsStrtoul((char *)argv[5], NULL, 10);
        }
        else
        {
            pstPortRes->stPortDbgInfo.bOnlyDumpDropFrame = FALSE;
        }
    }

    if (pstPortRes)
    {
        handle.OnPrintOut(handle, "dump dev%d port%d path:%s cnt:%d DumpDrop:%d\n", u32VifDev, u32PortIndex,
                          pstPortRes->stPortDbgInfo.s8DumpPath, pstPortRes->stPortDbgInfo.u32DumpCnt,
                          pstPortRes->stPortDbgInfo.bOnlyDumpDropFrame);
    }

    return s32Ret;
}

inline MI_S32 MI_VIF_DEBUG_SetDevInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                 s32Ret             = MI_SUCCESS;
    MI_VIF_PORT            u32PortIndex       = 0;
    MI_VIF_DEV             u32VifDev          = 0;
    MI_VIF_GROUP           u32VifGroup        = 0;
    MI_VIF_DEV             u32VifDevIdInGroup = 0;
    MI_VIF_IMPL_DevRes_t  *pstDevRes          = NULL;
    MI_VIF_IMPL_PortRes_t *pstPortRes         = NULL;
    MI_U16                 u16InitAtom        = 0;

    MI_VIF_BUGON(759, !handle.OnPrintOut);

    if (argc < 4)
    {
        handle.OnPrintOut(handle, "debug initatom, argc %d < 4\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev          = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex       = CamOsStrtoul((char *)argv[2], NULL, 10);
    u16InitAtom        = CamOsStrtoul((char *)argv[3], NULL, 10);
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, u32PortIndex))
    {
        return MI_SUCCESS;
    }
    u32VifGroup        = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
    u32VifDevIdInGroup = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;
    pstDevRes          = &g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup];
    pstPortRes         = &pstDevRes->stPortRes[u32PortIndex];

    pstPortRes->u16InitAtom = u16InitAtom;
    handle.OnPrintOut(handle, "Dev %d,port%d initatom %d \n", u32VifDev, u32PortIndex, u16InitAtom);

    return s32Ret;
}

inline MI_S32 MI_VIF_DEBUG_EraseBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                 s32Ret             = MI_SUCCESS;
    MI_VIF_PORT            u32PortIndex       = 0;
    MI_VIF_DEV             u32VifDev          = 0;
    MI_VIF_IMPL_DevRes_t  *pstDevRes          = NULL;
    MI_VIF_IMPL_PortRes_t *pstPortRes         = NULL;
    MI_BOOL                bErase             = FALSE;
    MI_VIF_GROUP           u32VifGroup        = 0;
    MI_VIF_DEV             u32VifDevIdInGroup = 0;

    MI_VIF_BUGON(823, !handle.OnPrintOut);

    if (argc < 4)
    {
        handle.OnPrintOut(handle, "debug erasebuffer, argc %d < 4\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev          = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex       = CamOsStrtoul((char *)argv[2], NULL, 10);
    bErase             = CamOsStrtoul((char *)argv[3], NULL, 10);
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, u32PortIndex))
    {
        return MI_SUCCESS;
    }
    u32VifGroup        = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
    u32VifDevIdInGroup = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;
    pstDevRes          = &g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup];
    pstPortRes         = &pstDevRes->stPortRes[u32PortIndex];

    pstPortRes->stPortDbgInfo.bEraseBuffer = bErase;
    handle.OnPrintOut(handle, "Dev %d,port%d EraseBuffer %d \n", u32VifDev, u32PortIndex, bErase);

    return s32Ret;
}

MI_S32 MI_VIF_DEBUG_ProcMaskVif(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV u32VifDev = 0;
    MI_BOOL    bMask     = FALSE;

    MI_VIF_BUGON(850, !handle.OnPrintOut);

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "debug mask vif, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    bMask     = CamOsStrtoul((char *)argv[2], NULL, 10);
    handle.OnPrintOut(handle, "Dev %d, set mask %d \n", u32VifDev, bMask);
    if (MHal_VIF_InputMask(u32VifDev, bMask) != MHAL_SUCCESS)
    {
        DBG_WRN(866, "vif DEV %d, mask %d fail\n", u32VifDev, bMask);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcEnVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV  u32VifDev    = 0;
    MI_VIF_PORT u32PortIndex = 0;
    MI_BOOL     bEn          = FALSE;

    MI_VIF_BUGON(878, !handle.OnPrintOut);

    if (argc < 4)
    {
        handle.OnPrintOut(handle, "debug enable vif port, argc %d < 4\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev    = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    bEn          = CamOsStrtoul((char *)argv[3], NULL, 10);
    handle.OnPrintOut(handle, "Dev %d,port %d set ben %d \n", u32VifDev, u32PortIndex, bEn);

    if (bEn == TRUE)
    {
        MI_VIF_IMPL_EnableOutputPort(u32VifDev, u32PortIndex);
    }
    else
    {
        MI_VIF_IMPL_DisableOutputPort(u32VifDev, u32PortIndex);
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcCfgVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV              u32VifDev    = 0;
    MI_VIF_PORT             u32PortIndex = 0;
    MI_VIF_OutputPortAttr_t stVifOutPortAttr;

    memset(&stVifOutPortAttr, 0, sizeof(MI_VIF_OutputPortAttr_t));

    MI_VIF_BUGON(913, !handle.OnPrintOut);

    if (argc < 11)
    {
        handle.OnPrintOut(handle, "debug cfg vif port, argc %d < %d\n", argc, 11);
        return MI_SUCCESS;
    }

    u32VifDev                             = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex                          = CamOsStrtoul((char *)argv[2], NULL, 10);
    stVifOutPortAttr.stCapRect.u16X       = CamOsStrtoul((char *)argv[3], NULL, 10);
    stVifOutPortAttr.stCapRect.u16Y       = CamOsStrtoul((char *)argv[4], NULL, 10);
    stVifOutPortAttr.stCapRect.u16Width   = CamOsStrtoul((char *)argv[5], NULL, 10);
    stVifOutPortAttr.stCapRect.u16Height  = CamOsStrtoul((char *)argv[6], NULL, 10);
    stVifOutPortAttr.stDestSize.u16Width  = CamOsStrtoul((char *)argv[7], NULL, 10);
    stVifOutPortAttr.stDestSize.u16Height = CamOsStrtoul((char *)argv[8], NULL, 10);
    stVifOutPortAttr.ePixFormat           = CamOsStrtoul((char *)argv[9], NULL, 10);
    stVifOutPortAttr.eCompressMode        = CamOsStrtoul((char *)argv[10], NULL, 10);
    handle.OnPrintOut(handle, "Dev %d,port %d crop(%d,%d,%d,%d),dest(%d,%d) pixel %d compress %d\n", u32VifDev, u32PortIndex,
                      stVifOutPortAttr.stCapRect.u16X, stVifOutPortAttr.stCapRect.u16Y, stVifOutPortAttr.stCapRect.u16Width,
                      stVifOutPortAttr.stCapRect.u16Height, stVifOutPortAttr.stDestSize.u16Width, stVifOutPortAttr.stDestSize.u16Height,
                      stVifOutPortAttr.ePixFormat, stVifOutPortAttr.eCompressMode);

    MI_VIF_IMPL_DisableOutputPort(u32VifDev, u32PortIndex);
    MI_VIF_IMPL_SetOutputPortAttr(u32VifDev, u32PortIndex, &stVifOutPortAttr);
    MI_VIF_IMPL_EnableOutputPort(u32VifDev, u32PortIndex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcHwReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV            u32VifDev          = 0;
    MI_U8                 u8ResetPos         = 0;
    MI_VIF_GROUP          u32VifGroup        = 0;
    MI_VIF_DEV            u32VifDevIdInGroup = 0;
    MI_VIF_IMPL_DevRes_t *pstDevRes          = NULL;

    MI_VIF_BUGON(955, !handle.OnPrintOut);

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "debug vif Hw reset, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev          = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8ResetPos         = CamOsStrtoul((char *)argv[2], NULL, 10);
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, 0))
    {
        return MI_SUCCESS;
    }
    u32VifGroup        = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
    u32VifDevIdInGroup = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;
    pstDevRes          = &g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup];

    MI_VIF_IMPL_LockDev(pstDevRes);
    handle.OnPrintOut(handle, "Dev %d, set reset pos %u \n", u32VifDev, u8ResetPos);
    if (MHal_VIF_InputMask(u32VifDev, TRUE) != MHAL_SUCCESS)
    {
        DBG_WRN(978, "vif u32DevId %d, mask fail\n", u32VifDev);
    }

    if (u8ResetPos == 0)
    {
        MHal_VIF_DevReset(u32VifDev, E_VIF_RESET_FIFO);
        pstDevRes->u32ResetDevCnt[0]++;
    }
    else if (u8ResetPos == 1)
    {
        MHal_VIF_DevReset(u32VifDev, E_VIF_RESET_WDMA);
        pstDevRes->u32ResetDevCnt[1]++;
        MI_VIF_PASS_FifoFullForceDrop(u32VifDev, 0);
    }
    else if (u8ResetPos == 2)
    {
        MHal_VIF_DevReset(u32VifDev, E_VIF_RESET_FIFO_WDMA_GROUP);
        pstDevRes->u32ResetDevCnt[2]++;
    }
    else if (u8ResetPos == 3)
    {
        MHal_VIF_DevReset(u32VifDev, E_VIF_RESET_FIFO);
        MHal_VIF_DevReset(u32VifDev, E_VIF_RESET_WDMA);
        pstDevRes->u32ResetDevCnt[0]++;
        pstDevRes->u32ResetDevCnt[1]++;
        MI_VIF_PASS_FifoFullForceDrop(u32VifDev, 0);
    }

    pstDevRes->bNeedVifUnmask = TRUE;
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV  u32VifDev          = 0;
    MI_VIF_PORT u32VifPort         = 0;
    MI_U16      u16FpsTh           = 0;
    MI_U16      u16FpsFloatTh      = 0;
    MI_U32      u32VifGroup        = 0;
    MI_U32      u32VifDevIdInGroup = 0;

    MI_VIF_BUGON(1021, !handle.OnPrintOut);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "debug setfpsth, argc %d < 5\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev          = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32VifPort         = CamOsStrtoul((char *)argv[2], NULL, 10);
    u16FpsTh           = CamOsStrtoul((char *)argv[3], NULL, 10);
    u16FpsFloatTh      = CamOsStrtoul((char *)argv[4], NULL, 10);
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, u32VifPort))
    {
        return MI_SUCCESS;
    }
    u32VifGroup        = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
    u32VifDevIdInGroup = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;

    g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup].stPortRes[u32VifPort].stPortDbgInfo.u16FpsTh = u16FpsTh;
    g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup].stPortRes[u32VifPort].stPortDbgInfo.u16FpsFloatTh =
        u16FpsFloatTh;
    handle.OnPrintOut(handle, "Dev %d, port %d set FpsTh %u FpsFloatTh %u\n", u32VifDev, u32VifPort, u16FpsTh, u16FpsFloatTh);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV  u32VifDev          = 0;
    MI_VIF_PORT u32VifPort         = 0;
    MI_U64      u64MaxPtsInterval  = 0;
    MI_U64      u64MinPtsInterval  = 0;
    MI_U32      u32VifGroup        = 0;
    MI_U32      u32VifDevIdInGroup = 0;

    MI_VIF_BUGON(1057, !handle.OnPrintOut);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "debug set pts th, argc %d < 5\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev          = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32VifPort         = CamOsStrtoul((char *)argv[2], NULL, 10);
    u64MinPtsInterval  = CamOsStrtoul((char *)argv[3], NULL, 10);
    u64MaxPtsInterval  = CamOsStrtoul((char *)argv[4], NULL, 10);
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, u32VifPort))
    {
        return MI_SUCCESS;
    }
    u32VifGroup        = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
    u32VifDevIdInGroup = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;

    g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup].stPortRes[u32VifPort].stPortDbgInfo.u64PtsIntervalMinUs =
        u64MinPtsInterval;
    g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup].stPortRes[u32VifPort].stPortDbgInfo.u64PtsIntervalMaxUs =
        u64MaxPtsInterval;
    handle.OnPrintOut(handle, "Dev %d, port %d set pts max %llu, min %llu \n", u32VifDev, u32VifPort, u64MaxPtsInterval, u64MinPtsInterval);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcFroceFifoFullCallBack(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV u32VifDev          = 0;
    MI_U32     u32VifGroup        = 0;
    MI_U32     u32VifDevIdInGroup = 0;

    MI_VIF_BUGON(1095, !handle.OnPrintOut);

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "debug set force fifofull devid %d, cnt %d \n", argc);
        return MI_SUCCESS;
    }

    u32VifDev          = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32VifGroup        = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
    u32VifDevIdInGroup = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, 0))
    {
        return MI_SUCCESS;
    }

    CamOsSpinLockIrqSave(&g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup].stSpinlock);
    g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup].bNeedDevReset = CamOsStrtoul((char *)argv[2], NULL, 10);
    CamOsSpinUnlockIrqRestore(&g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup].stSpinlock);
    handle.OnPrintOut(handle, "Dev %d, reset flag %d \n", u32VifDev,
                      g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup].bNeedDevReset);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcSetCrcMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_GROUP               u32GroupId     = 0;
    MI_U32                     u32DevPerGroup = 0;
    MI_VIF_DEV                 u32VifDev      = 0;
    MI_VIF_PORT                u32VifPort     = 0;
    MI_BOOL                    bCrcEnable     = FALSE;
    MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr = NULL;

    MI_VIF_BUGON(1128, !handle.OnPrintOut);

    if (argc < 4)
    {
        handle.OnPrintOut(handle, "debug set CRC enable, argc %d < 4\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev      = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32VifPort     = CamOsStrtoul((char *)argv[2], NULL, 10);
    bCrcEnable     = CamOsStrtoul((char *)argv[3], NULL, 10);
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, u32VifPort))
    {
        return MI_SUCCESS;
    }
    u32GroupId     = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
    u32DevPerGroup = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;
    pstPortCtlAttr = &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId].stDevCtlAttr[u32DevPerGroup].stPortCtlAttr[u32VifPort];

    pstPortCtlAttr->bCrcEnable = bCrcEnable;
    handle.OnPrintOut(handle, "Dev %d, port %d, set CRC enable %d \n", u32VifDev, u32VifPort, bCrcEnable);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcSetDevDebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_GROUP              u32GroupId     = 0;
    MI_U32                    u32DevPerGroup = 0;
    MI_VIF_DEV                u32VifDev      = 0;
    MI_U32                    u32DevDebuglv  = 0;
    MI_VIF_IMPL_DevCtlAttr_t *pstDevCtlAttr  = NULL;

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "set dev debuglv, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev      = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32DevDebuglv  = CamOsStrtoul((char *)argv[2], NULL, 10);
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, 0))
    {
        return MI_SUCCESS;
    }
    u32GroupId     = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
    u32DevPerGroup = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;
    pstDevCtlAttr  = &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId].stDevCtlAttr[u32DevPerGroup];

    pstDevCtlAttr->u32DevDebugLevel = u32DevDebuglv;
    handle.OnPrintOut(handle, "Dev %u, set debuglv %u \n", u32VifDev, u32DevDebuglv);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcPatternGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_GROUP                u32VifGroup        = 0;
    MI_VIF_IMPL_GroupCtlAttr_t *pstVifGroupCtlAttr = NULL;
    MHal_VifPatGenCfg_t         stMhalVifPatGen;
    MI_VIF_DEV                  devIdPerGroup = 0;

    MI_VIF_BUGON(1189, !handle.OnPrintOut);

    if (argc < 9)
    {
        handle.OnPrintOut(handle, "debug set pattern, argc %d < 9\n", argc);
        return MI_SUCCESS;
    }

    memset(&stMhalVifPatGen, 0, sizeof(MHal_VifPatGenCfg_t));
    u32VifGroup                      = CamOsStrtoul((char *)argv[1], NULL, 10);
    stMhalVifPatGen.nWidth           = CamOsStrtoul((char *)argv[2], NULL, 10);
    stMhalVifPatGen.nHeight          = CamOsStrtoul((char *)argv[3], NULL, 10);
    stMhalVifPatGen.nFps             = CamOsStrtoul((char *)argv[4], NULL, 10);
    stMhalVifPatGen.eInputFmt        = CamOsStrtoul((char *)argv[5], NULL, 10);
    stMhalVifPatGen.nChn             = CamOsStrtoul((char *)argv[6], NULL, 10);
    stMhalVifPatGen.nFieldModeEnable = CamOsStrtoul((char *)argv[7], NULL, 10);
    stMhalVifPatGen.nEnable          = CamOsStrtoul((char *)argv[8], NULL, 10);
    handle.OnPrintOut(handle, "Group %d, pattern wxh(%u %u) fps:%u, fmt:%u, chn:%hhu, fieldmode:%u, nEnable:%d \n", u32VifGroup,
                      stMhalVifPatGen.nWidth, stMhalVifPatGen.nHeight, stMhalVifPatGen.nFps, stMhalVifPatGen.eInputFmt,
                      stMhalVifPatGen.nChn, stMhalVifPatGen.nFieldModeEnable, stMhalVifPatGen.nEnable);
    if (u32VifGroup >= MI_VIF_MAX_GROUP_NUM)
    {
        return MI_SUCCESS;
    }

    pstVifGroupCtlAttr = &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32VifGroup];
    memcpy(&pstVifGroupCtlAttr->stOrigVifPatGen, &stMhalVifPatGen, sizeof(MHal_VifPatGenCfg_t));

    for (devIdPerGroup = 0; devIdPerGroup < MI_VIF_MAX_DEV_PER_GROUP; devIdPerGroup++)
    {
        MI_VIF_DEV            u32VifDev = u32VifGroup * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;
        MI_VIF_IMPL_DevRes_t *pstDevRes = &g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[devIdPerGroup];

        if (pstDevRes->bEnable == TRUE)
        {
            MHal_VIF_InputMask(u32VifDev, TRUE);
        }
    }

    MI_VIF_DRVCFG_PatGen(u32VifGroup);

    for (devIdPerGroup = 0; devIdPerGroup < MI_VIF_MAX_DEV_PER_GROUP; devIdPerGroup++)
    {
        MI_VIF_DEV            u32VifDev = u32VifGroup * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;
        MI_VIF_IMPL_DevRes_t *pstDevRes = &g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[devIdPerGroup];

        if (pstDevRes->bEnable == TRUE)
        {
            MHal_VIF_InputMask(u32VifDev, FALSE);
        }
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_VIF_DEBUG_ProcDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_GROUP u32VifGroup = 0;
    MI_BOOL      bEnable     = FALSE;

    MI_VIF_BUGON(1249, !handle.OnPrintOut);

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "debug set datagen, argc %d < 9\n", argc);
        return MI_SUCCESS;
    }

    u32VifGroup = CamOsStrtoul((char *)argv[1], NULL, 10);
    bEnable     = CamOsStrtoul((char *)argv[2], NULL, 10);
    handle.OnPrintOut(handle, "Group %d, datagen bEn %d \n", u32VifGroup, bEnable);
    if (u32VifGroup >= MI_VIF_MAX_GROUP_NUM)
    {
        return MI_SUCCESS;
    }
    MI_VIF_DRVCFG_DataGen(u32VifGroup, bEnable);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcForceDeque(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                 s32Ret             = MI_SUCCESS;
    MI_VIF_PORT            u32PortIndex       = 0;
    MI_VIF_DEV             u32VifDev          = 0;
    MI_VIF_IMPL_DevRes_t  *pstDevRes          = NULL;
    MI_VIF_IMPL_PortRes_t *pstPortRes         = NULL;
    MI_VIF_GROUP           u32VifGroup        = 0;
    MI_VIF_DEV             u32VifDevIdInGroup = 0;
    MHal_VIF_FrameInfo_t   stMhalFrameInfo;

    memset(&stMhalFrameInfo, 0, sizeof(MHal_VIF_FrameInfo_t));

    MI_VIF_BUGON(1282, !handle.OnPrintOut);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "debug set mhalframeinfo, argc %d < 5\n", argc);
        return s32Ret;
    }

    u32VifDev                       = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex                    = CamOsStrtoul((char *)argv[2], NULL, 10);
    stMhalFrameInfo.u64CurrentWrite = CamOsStrtoul((char *)argv[3], NULL, 10);
    stMhalFrameInfo.u8ValidCnt      = CamOsStrtoul((char *)argv[4], NULL, 10);
    stMhalFrameInfo.u8WdmaInactive  = argc > 5 ? CamOsStrtoul((char *)argv[5], NULL, 10) : 0;
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, u32PortIndex))
    {
        return MI_SUCCESS;
    }
    u32VifGroup                     = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
    u32VifDevIdInGroup              = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;
    pstDevRes                       = &g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup];
    pstPortRes                      = &pstDevRes->stPortRes[u32PortIndex];

    memcpy(&pstPortRes->stPortDbgInfo.stForceMhalFrameInfo, &stMhalFrameInfo, sizeof(MHal_VIF_FrameInfo_t));
    handle.OnPrintOut(handle, "Dev %d,port%d mhalframeinfo curwrite %lld, validcnt %d, wdmainactive %d \n", u32VifDev, u32PortIndex,
                      stMhalFrameInfo.u64CurrentWrite, stMhalFrameInfo.u8ValidCnt, stMhalFrameInfo.u8WdmaInactive);

    return s32Ret;
}

MI_S32 MI_VIF_DEBUG_ProcChangeBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_GROUP                 u32VifGroup        = 0;
    MI_VIF_DEV                   u32VifDevIdInGroup = 0;
    MI_VIF_DEV                   u32VifDev          = 0;
    MI_VIF_PORT                  u32PortIndex       = 0;
    MI_U32                       u32ChangeBufCnt    = 0;
    MI_BOOL                      bNeeddump          = FALSE;
    MI_VIF_DEBUG_ChangeBufMode_e eChangeBufMode     = E_MI_VIF_MODE_ONCE;
    MI_VIF_IMPL_DevRes_t        *pstDevRes          = NULL;
    MI_VIF_IMPL_PortRes_t       *pstPortRes         = NULL;
    MI_VIF_IMPL_PortCtlAttr_t   *pstPortCtlAttr     = NULL;

    MI_VIF_BUGON(1327, !handle.OnPrintOut);

    if (argc < 4)
    {
        handle.OnPrintOut(handle, "debug set Change buf, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }

    u32VifDev          = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex       = CamOsStrtoul((char *)argv[2], NULL, 10);
    u32ChangeBufCnt    = CamOsStrtoul((char *)argv[3], NULL, 10);
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, u32PortIndex))
    {
        return MI_SUCCESS;
    }
    u32VifGroup        = u32VifDev / MI_VIF_MAX_DEV_PER_GROUP;
    u32VifDevIdInGroup = u32VifDev % MI_VIF_MAX_DEV_PER_GROUP;
    pstDevRes          = &g_pstVifModRes->stGroupRes[u32VifGroup].stDevRes[u32VifDevIdInGroup];
    pstPortRes         = &pstDevRes->stPortRes[u32PortIndex];
    pstPortCtlAttr =
        &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32VifGroup].stDevCtlAttr[u32VifDevIdInGroup].stPortCtlAttr[u32PortIndex];

    if (argc > 4)
    {
        bNeeddump = CamOsStrtoul((char *)argv[4], NULL, 10);
        handle.OnPrintOut(handle, "Dev %d, Port %d, set dump Change buf\n", u32VifDev, u32PortIndex);
    }

    if (argc > 5)
    {
        eChangeBufMode                  = CamOsStrtoul((char *)argv[5], NULL, 10);
        pstPortCtlAttr->u8ChangeBufMode = eChangeBufMode;
        handle.OnPrintOut(handle, "Dev %d, Port %d, set Change buf mode:%d \n", u32VifDev, u32PortIndex, eChangeBufMode);
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    pstPortRes->stPortDbgInfo.u32ChangeBufCnt = u32ChangeBufCnt;
    if (bNeeddump == TRUE)
    {
        pstPortRes->stPortDbgInfo.u32DumpCnt = u32ChangeBufCnt;
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    handle.OnPrintOut(handle, "Dev %d, Port %d, set Change buf cnt:%d \n", u32VifDev, u32PortIndex, u32ChangeBufCnt);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcSwitchSnr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_SNRPad_e      ePadId           = 0;
    MI_U32               u32VifDev        = 0;
    MI_SYS_PixelFormat_e eSensorPixFormat = 0;
    MI_SYS_WindowSize_t  stSensorRes;

    MI_VIF_BUGON(1386, !handle.OnPrintOut);

    if (argc < 5)
    {
        handle.OnPrintOut(handle, "switchsnr argc %d < 2\n", argc);
        return MI_SUCCESS;
    }

    ePadId                = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32VifDev             = CamOsStrtoul((char *)argv[2], NULL, 10);
    eSensorPixFormat      = CamOsStrtoul((char *)argv[3], NULL, 10);
    stSensorRes.u16Width  = CamOsStrtoul((char *)argv[4], NULL, 10);
    stSensorRes.u16Height = argc > 5 ? CamOsStrtoul((char *)argv[5], NULL, 10) : 0;
    handle.OnPrintOut(handle, "pad %d, dev, piexl %d, width %d, height %d\n", ePadId, u32VifDev, eSensorPixFormat, stSensorRes.u16Width,
                      stSensorRes.u16Height);
    if (!_MI_VIF_DEBUG_CheckDevPort(handle, u32VifDev, 0))
    {
        return MI_SUCCESS;
    }
    mi_vif_SwitchSnr(ePadId, u32VifDev, eSensorPixFormat, stSensorRes);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_PrepareOutTaskMetaInfo(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_TaskPrepareRes_e ePrePareTaskStatus)
{
    MI_U32                  u32PortIndex  = 0;
    MI_VIF_GROUP            groupId       = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[u32PortIndex];

            if (pstSubDevPortRes->stPortDbgInfo.bEraseBuffer == TRUE && pstSubDevPortRes->stOutputBufferInfo.phyAddr[0]
                && pstSubDevPortRes->stOutputBufferInfo.u32BufferSize)
            {
                void *pbuffer = mi_sys_Vmap(pstSubDevPortRes->stOutputBufferInfo.phyAddr[0],
                                            pstSubDevPortRes->stOutputBufferInfo.u32BufferSize, FALSE);

                if (pbuffer)
                {
                    memset(pbuffer, 0, pstSubDevPortRes->stOutputBufferInfo.u32BufferSize);
                    mi_sys_UnVmap(pbuffer);
                }
            }
        }
    }

    if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstDevRes->u32DropTaskCnt++;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_CheckOutputTaskStatusDev(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                             MI_BOOL bPortHaveFrameMode, mi_sys_TaskStatus_e eStatus)
{
    MI_VIF_GROUP            groupId        = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup  = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes    = &g_pstVifModRes->stGroupRes[groupId];
    MI_U32                  u32PortIndex   = 0;
    MI_U64                  u64PtsInterval = 0;

    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        if (bPortHaveFrameMode == TRUE)
        {
            MI_VIF_DEBUG_ChangeBuf(pstDevRes, pstOutputTask);
        }
        MI_VIF_DEBUG_GetBufCnt(pstDevRes, pstOutputTask);
    }
    else if (eStatus == E_MI_SYS_TASK_DROP)
    {
        pstDevRes->u32DropTaskCnt++;
    }

    if ((eStatus == E_MI_SYS_TASK_DONE || eStatus == E_MI_SYS_TASK_DROP) && bPortHaveFrameMode == TRUE)
    {
        MI_VIF_DEBUG_DumpFrame(pstDevRes, pstOutputTask, eStatus);
    }

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_VIF_IMPL_PortRes_t *pstSubDevPortRes = &pstSubDevRes->stPortRes[u32PortIndex];

            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] && eStatus == E_MI_SYS_TASK_DONE)
            {
                u64PtsInterval =
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts - pstSubDevPortRes->stPortDbgInfo.u64LastPts;
                if ((pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMaxUs
                     && u64PtsInterval > pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMaxUs)
                    || u64PtsInterval < pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMinUs)
                {
                    DBG_WRN(1502, "Dev %d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n", pstDevRes->u8DevId, u32PortIndex,
                            pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMaxUs, pstSubDevPortRes->stPortDbgInfo.u64PtsIntervalMinUs,
                            u64PtsInterval);
                }
                pstSubDevPortRes->stPortDbgInfo.u64LastPts = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts;
            }
        }
    }

    return MI_SUCCESS;
}

static const MI_ModuleDev_Proc_DbgFsCmd_t g_astVifDbgFsCmds[] = {
    {"dump", MI_VIF_DEBUG_ProcDumpFrame},
    {"initatom", MI_VIF_DEBUG_SetDevInitAtom},
    {"erasebuffer", MI_VIF_DEBUG_EraseBuffer},
    {"devmask", MI_VIF_DEBUG_ProcMaskVif},
    {"enport", MI_VIF_DEBUG_ProcEnVifPort},
    {"cfgport", MI_VIF_DEBUG_ProcCfgVifPort},
    {"resethw", MI_VIF_DEBUG_ProcHwReset},
    {"fpsth", MI_VIF_DEBUG_ProcSetFpsThreshold},
    {"ptsth", MI_VIF_DEBUG_ProcSetPtsThreshold},
    {"fifofull", MI_VIF_DEBUG_ProcFroceFifoFullCallBack},
    {"crc", MI_VIF_DEBUG_ProcSetCrcMode},
    {"patgen", MI_VIF_DEBUG_ProcPatternGen},
    {"datagen", MI_VIF_DEBUG_ProcDataGen},
    {"forcedeque", MI_VIF_DEBUG_ProcForceDeque},
    {"debuglv", MI_VIF_DEBUG_ProcSetDevDebugLv},
    {"changebuf", MI_VIF_DEBUG_ProcChangeBuf},
    {"switchsnr", MI_VIF_DEBUG_ProcSwitchSnr},
};

MI_S32 MI_VIF_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i = 0;

    for (i = 0; i < sizeof(g_astVifDbgFsCmds) / sizeof(g_astVifDbgFsCmds[0]); i++)
    {
        if (g_astVifDbgFsCmds[i].fpExecCmd && strcmp((char *)argv[0], g_astVifDbgFsCmds[i].pu8Cmd) == 0)
        {
            g_astVifDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
        }
    }

    return MI_SUCCESS;
}

#endif
