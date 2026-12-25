#ifdef MI_ISP_IMPL_C

static CAM_OS_LIST_HEAD(gDumpTaskList);

static void _MI_ISP_DEBUG_GetBufCnt(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32                       u32PortId        = 0;
    MI_U64                       u64Interval      = 0;
    MI_U32                       u32FrameCnt      = 0;
    MI_ISP_IMPL_PortDebugInfo_t *pstPortDebugInfo = NULL;

    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            pstPortDebugInfo = &pstPassCommonRes->stOutputPortRes[u32PortId].stPortDebugInfo;
            pstPortDebugInfo->u64FinishOutputBufferCnt++;
            if (pstPortDebugInfo->u64FinishOutputBufferCnt == 1)
            {
                g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(98, "Isp_FirstFrameDone");
            }

            pstPortDebugInfo->u32FrameCntpers++;
            MI_ISP_GET_TIME_US(pstPortDebugInfo->u64DoneFramePts);
            if (CamOsJiffiesDiff(pstPortDebugInfo->u64PerFramePts, pstPortDebugInfo->u64DoneFramePts) > 1000000)
            {
                u64Interval                      = pstPortDebugInfo->u64DoneFramePts - pstPortDebugInfo->u64PerFramePts;
                u32FrameCnt                      = pstPortDebugInfo->u32FrameCntpers * 1000000;
                pstPortDebugInfo->u64PerFramePts = pstPortDebugInfo->u64DoneFramePts;
                pstPortDebugInfo->u16PortFps     = u32FrameCnt / u64Interval;
                pstPortDebugInfo->u16FloatFps = ((MI_U64)u32FrameCnt - pstPortDebugInfo->u16PortFps * u64Interval) * 100 / u64Interval;
                pstPortDebugInfo->u32FrameCntpers = 0;
                if (pstPortDebugInfo->u16PortFps * 1000 + pstPortDebugInfo->u16FloatFps
                    < pstPortDebugInfo->u16FpsTh * 1000 + pstPortDebugInfo->u16FpsFloatTh)
                {
                    DBG_WRN(120, "chn%d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstOutputTask->u16ChnId, u32PortId,
                            pstPortDebugInfo->u16PortFps, pstPortDebugInfo->u16FloatFps, pstPortDebugInfo->u16FpsTh,
                            pstPortDebugInfo->u16FpsFloatTh);
                }
            }
        }
    }
}

static void _MI_ISP_DEBUG_WriteInTaskFile(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_ISP_IMPL_DumpTaskList_t *pstDumpTask = NULL;
    MI_SYS_BufInfo_t *          pstBufInfo  = NULL;
    MI_U64                      u64Ts       = 0;
    MI_PHY                      phyBuffer[MI_ISP_ARRAY_SIZE(pstBufInfo->stFrameDataMultiPlane.stSubPlanes)];
    MI_U32                      u32BufSize = 0;
    MI_U16                      u16Height  = 0;
    MI_U32                      u32Stride  = 0;
    MI_SYS_PixelFormat_e        ePixel     = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
    MI_U8                       u8PlaneNum = 0;
    MI_U8                       i          = 0;

    MI_ISP_GET_TIME_US(u64Ts);
    pstBufInfo = pstInputTask->pastInputPortBufInfo[0];
    if (pstBufInfo)
    {
        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            u16Height    = pstBufInfo->stFrameData.u16Height;
            ePixel       = pstBufInfo->stFrameData.ePixelFormat;
            u32BufSize   = pstBufInfo->stFrameData.u32BufSize;
            u32Stride    = pstBufInfo->stFrameData.u32Stride[0];
            phyBuffer[0] = pstBufInfo->stFrameData.phyAddr[0];
            u8PlaneNum   = 1;
        }
        else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            u16Height  = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
            ePixel     = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].ePixelFormat;
            u32BufSize = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
            u32Stride  = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride[0];
            u8PlaneNum = min_t(MI_U32, pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum, MI_ISP_ARRAY_SIZE(phyBuffer));
            for (i = 0; i < u8PlaneNum; i++)
            {
                phyBuffer[i] = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0];
            }
        }
        else
        {
            DBG_ERR(182, "buffer type %d not support \n", pstBufInfo->eBufType);
            goto EXIT;
        }

        for (i = 0; i < u8PlaneNum; i++)
        {
            pstDumpTask = CamOsMemAlloc(sizeof(MI_ISP_IMPL_DumpTaskList_t));
            if (!pstDumpTask)
            {
                DBG_ERR(191, "alloc tasklist fail \n");
                break;
            }
            CamOsMemset(pstDumpTask, 0, sizeof(MI_ISP_IMPL_DumpTaskList_t));
            CamOsSprintf((char *)pstDumpTask->FileName, "%s/isp_inport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv",
                         pstPassCommonRes->stPassDbgInfo.s8DumpFilePath, 0, i, u32Stride, u16Height, ePixel, pstInputTask->u16TaskFence,
                         u64Ts);
            pstDumpTask->u32BufSize = u32BufSize;
            if (MI_ISP_IMPL_MiSysAlloc(pstPassCommonRes->devId, (MS_U8 *)"mi_isp_dumptaskbuffer", pstDumpTask->u32BufSize,
                                       &pstDumpTask->phyBuffAddr)
                != MI_SUCCESS)
            {
                DBG_ERR(206, "alloc taskfile mempory fail \n");
                CamOsMemRelease(pstDumpTask);
                break;
            }
            g_mi_sys_internal_apis.mi_sys_MemcpyPa(pstDumpTask->phyBuffAddr, phyBuffer[i], pstDumpTask->u32BufSize);
            pstDumpTask->u8DevId = pstPassCommonRes->devId;
            CamOsTsemDown(&g_stIspModRes.stDumpTask_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstDumpTask->stDumpTaskList, &gDumpTaskList);
            CamOsTsemUp(&g_stIspModRes.stDumpTask_semlock);
        }
    }
    else
    {
        DBG_KMSG(151, "chn%d input0 buffer info %px \n", pstInputTask->u16ChnId, pstInputTask->pastInputPortBufInfo[0]);
    }

EXIT:
    pstPassCommonRes->stPassDbgInfo.u16DumpTaskFileNum--;
}

static void _MI_ISP_DEBUG_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    CamFsFd tFd;

    if (CamFsOpen(&tFd, (const char *)pu8Name, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777) != CAM_FS_OK)
    {
        DBG_ERR(55, "Open %s Faild\n", pu8Name);
        return;
    }

    CamFsSeek(tFd, u32Offset, CAM_FS_SEEK_SET);
    if (CamFsWrite(tFd, pu8Buf, u32Len) != u32Len)
    {
        DBG_ERR(63, "fwrite %s failed\n", pu8Name);
    }
    else
    {
        DBG_WRN(67, "dump file(%s) v1 ok [len:%d]\n", pu8Name, u32Len);
    }
    CamFsClose(tFd);
}

void *MI_ISP_DEBUG_DumpTaskThread(void *param)
{
    struct CamOsListHead_t *pstPos = NULL, *pstNext = NULL;
    MI_U8 *                 pBuffer = NULL;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
        {
            CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, &gDumpTaskList)
            {
                MI_ISP_IMPL_DumpTaskList_t *pstDumpTask = CAM_OS_LIST_ENTRY(pstPos, MI_ISP_IMPL_DumpTaskList_t, stDumpTaskList);

                pBuffer = MI_ISP_IMPL_MiSysMap(pstDumpTask->phyBuffAddr, pstDumpTask->u32BufSize, FALSE);
                if (pBuffer)
                {
                    _MI_ISP_DEBUG_WriteFile(pstDumpTask->FileName, pBuffer, pstDumpTask->u32BufSize, 0);
                    MI_ISP_IMPL_MiSysUnMap(pBuffer);
                }
                CamOsTsemDown(&g_stIspModRes.stDumpTask_semlock);
                CAM_OS_LIST_DEL(&pstDumpTask->stDumpTaskList);
                CamOsTsemUp(&g_stIspModRes.stDumpTask_semlock);
                MI_ISP_IMPL_MiSysFree(pstDumpTask->u8DevId, pstDumpTask->phyBuffAddr);
                CamOsMemRelease(pstDumpTask);
            }
        }
        CamOsMsSleepInterruptible(100);
    }

    if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, &gDumpTaskList)
        {
            MI_ISP_IMPL_DumpTaskList_t *pstDumpTask = CAM_OS_LIST_ENTRY(pstPos, MI_ISP_IMPL_DumpTaskList_t, stDumpTaskList);

            CAM_OS_LIST_DEL(&pstDumpTask->stDumpTaskList);
            MI_ISP_IMPL_MiSysFree(pstDumpTask->u8DevId, pstDumpTask->phyBuffAddr);
            CamOsMemRelease(pstDumpTask);
        }
    }

    return NULL;
}

MI_S32 MI_ISP_DEBUG_CallBackEnterFuncDbg(MI_ISP_IMPL_DbgCBFunc_t *pstPerfStatInfo)
{
    MI_U64 u64Interval = 0;

    pstPerfStatInfo->u64Cnt++;
    if (pstPerfStatInfo->u64CntJiffiesLast == 0)
    {
        pstPerfStatInfo->u64CntJiffiesLast = CamOsGetJiffies();
        MI_ISP_GET_TIME_US(pstPerfStatInfo->u64LastEnterTime);
        pstPerfStatInfo->u64MinIntervalEnterTime[1] = 0xffffffff;
        pstPerfStatInfo->u64MaxIntervalEnterTime[1] = 0;
    }
    else
    {
        MI_ISP_GET_TIME_US(pstPerfStatInfo->u64EnterTime);
        u64Interval = pstPerfStatInfo->u64EnterTime - pstPerfStatInfo->u64LastEnterTime;
        pstPerfStatInfo->u64MaxIntervalEnterTime[1] = pstPerfStatInfo->u64MaxIntervalEnterTime[1] < u64Interval
                                                          ? u64Interval
                                                          : pstPerfStatInfo->u64MaxIntervalEnterTime[1];
        pstPerfStatInfo->u64MinIntervalEnterTime[1] = u64Interval;
        pstPerfStatInfo->u64LastEnterTime           = pstPerfStatInfo->u64EnterTime;

        if (CamOsJiffiesDiff(pstPerfStatInfo->u64CntJiffiesLast, CamOsGetJiffies()) >= CamOsGetHz())
        {
            pstPerfStatInfo->u64CntJiffiesLast          = CamOsGetJiffies();
            pstPerfStatInfo->u64MinIntervalEnterTime[0] = pstPerfStatInfo->u64MinIntervalEnterTime[1];
            pstPerfStatInfo->u64MaxIntervalEnterTime[0] = pstPerfStatInfo->u64MaxIntervalEnterTime[1];
            pstPerfStatInfo->u64MinIntervalEnterTime[1] = 0xffffffff;
            pstPerfStatInfo->u64MaxIntervalEnterTime[1] = 0;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_PrepareInputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                     mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    MI_ISP_IMPL_ModuleRes_t *  pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t * pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg    = &pstPassCommonRes->stPassDbgInfo;
    MI_U32                     u32Size       = 0;
    void *                     pBuffer       = NULL;

    if (pstPassDbg->bClearBindQ == TRUE)
    {
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 467, "bClearBindQ %d Drop input\n", pstPassDbg->bClearBindQ);
        *pePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    }

    MI_ISP_GET_TIME_US(pstPassDbg->stPrePareFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 473, "Prepare CostTime %llu, Isr->Prepare time %llu \n",
               MI_ISP_TIME_DIFF(pstPassDbg->stPrePareFuncDbg.u64DoneTime, pstPassDbg->stPrePareFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstPassDbg->stPrePareFuncDbg.u64EnterTime, pstDevRes->stIspIsrAttr.u64FrameDoneTime));

    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS
        && pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
        && pstPassDbg->bClearInputBuffer == TRUE)
    {
        u32Size = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize >> 2;
        pBuffer = g_mi_sys_internal_apis.mi_sys_Vmap(pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0], u32Size, FALSE);
        if (pBuffer)
        {
            CamOsMemset(pBuffer, 0xff, u32Size);
            g_mi_sys_internal_apis.mi_sys_UnVmap(pBuffer);
        }
    }

    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstPassDbg->u64DropTaskCnt++;
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 494, "drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }

    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 497, "pass %d flow \n", pstPassCommonRes->ePassId);
    if (pstInputTask->pastInputPortBufInfo[0])
    {
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 4, 503, "[ISP Input PTS] DevId = %d, ChnId=%d, PortId = %d, PTS = %llu \n", pstDevRes->devId,
                   pstInputTask->u16ChnId, 0, pstInputTask->pastInputPortBufInfo[0]->u64Pts);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_PrepareOutTaskMetaInfo(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                           mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    MI_ISP_IMPL_ModuleRes_t *  pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t * pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg    = &pstPassCommonRes->stPassDbgInfo;

    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstPassDbg->u64DropTaskCnt++;
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 534, "drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 537, "pass %d flow \n", pstPassCommonRes->ePassId);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_EnqueTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                              mi_sys_TaskStatus_e *peTaskStatus)
{
    MI_ISP_IMPL_ModuleRes_t *  pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t * pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg    = &pstPassCommonRes->stPassDbgInfo;

    MI_ISP_GET_TIME_US(pstPassDbg->stEnqueFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 559, "enque CostTime %llu, Prepare->Enque time %llu \n",
               MI_ISP_TIME_DIFF(pstPassDbg->stEnqueFuncDbg.u64DoneTime, pstPassDbg->stEnqueFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstPassDbg->stEnqueFuncDbg.u64EnterTime, pstPassDbg->stPrePareFuncDbg.u64DoneTime));

    if (*peTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDbg->u64DropTaskCnt++;
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 567, "drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 570, "pass %d flow \n", pstPassCommonRes->ePassId);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_BarrierInputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ModuleRes_t *  pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg    = &pstPassCommonRes->stPassDbgInfo;

    MI_ISP_GET_TIME_US(pstPassDbg->stBarierFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 590, "Barrier CostTime %llu, Enque->Barrier time %llu \n",
               MI_ISP_TIME_DIFF(pstPassDbg->stBarierFuncDbg.u64DoneTime, pstPassDbg->stBarierFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstPassDbg->stBarierFuncDbg.u64EnterTime, pstPassDbg->stEnqueFuncDbg.u64DoneTime));

    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 595, "pass %d flow \n", pstPassCommonRes->ePassId);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_CheckInputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus)
{
    if (pstPassCommonRes->stPassDbgInfo.bSendOneFrame == TRUE && *peTaskStatus == E_MI_SYS_TASK_DONE)
    {
        *peTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DequeInputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    if (pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
        && pstPassCommonRes->stPassDbgInfo.u16DumpTaskFileNum)
    {
        _MI_ISP_DEBUG_WriteInTaskFile(pstPassCommonRes, pstInputTask);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DequeOutputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                    mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_ISP_IMPL_ModuleRes_t *    pstModuAttr      = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDbg       = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_IMPL_PortDebugInfo_t *pstPortDebugInfo = NULL;
    MI_SYS_BufInfo_t *           pstBufInfo       = NULL;
    MI_U32                       u32PortId        = 0;
    MI_U64                       u64Interval      = 0;
    CamOsTimespec_t              stTime;

    if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) == 0)
    {
        pstPassDbg->u32Atom0Cnt++;
    }

    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        pstPortDebugInfo = &pstPassCommonRes->stOutputPortRes[u32PortId].stPortDebugInfo;
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId]
            && pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts == (MI_U64)-1)
        {
            pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts = pstDevRes->stIspIsrAttr.u64FrameDoneTime;
            u64Interval = pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts - pstPortDebugInfo->u64LastPts;
            if ((pstPortDebugInfo->u64PtsIntervalMaxUs && u64Interval > pstPortDebugInfo->u64PtsIntervalMaxUs)
                || u64Interval < pstPortDebugInfo->u64PtsIntervalMinUs)
            {
                DBG_WRN(707, "Dev %d ePassId %d chn%d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n", pstDevRes->devId,
                        pstOutputTask->u16ChnId, pstPassCommonRes->ePassId, u32PortId, pstPortDebugInfo->u64PtsIntervalMaxUs,
                        pstPortDebugInfo->u64PtsIntervalMinUs, u64Interval);
            }
            pstPortDebugInfo->u64LastPts = pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts;
        }
    }

    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            CamOsGetMonotonicTime(&stTime);
            MI_ISP_DBG(pstPassDbg->u32Dbglev, 4, 720, "[ISP Output PTS] DevId = %d, ChnId=%d, PortId = %d, PTS = %llu \n",
                       pstDevRes->devId, pstOutputTask->u16ChnId, u32PortId, pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64Pts);
            pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortId];
            MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x80, 724, "isp devid %d, chnid %d, port%d dequeue time %llu, phyaddr %llu\n",
                       pstDevRes->devId, pstOutputTask->u16ChnId, u32PortId,
                       (MI_U64)(stTime.nSec * 1000000 + stTime.nNanoSec / 1000),
                       pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE
                           ? pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0]
                           : pstBufInfo->stFrameData.phyAddr[0]);
        }
    }

    _MI_ISP_DEBUG_GetBufCnt(pstPassCommonRes, pstOutputTask);
    MI_ISP_GET_TIME_US(pstPassDbg->stDequeFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 737, "pass %d flow \n", pstPassCommonRes->ePassId);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 739, "deque output CostTime %llu, Barrier->Deque time %llu \n",
               MI_ISP_TIME_DIFF(pstPassDbg->stDequeFuncDbg.u64DoneTime, pstPassDbg->stDequeFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstPassDbg->stDequeFuncDbg.u64EnterTime, pstPassDbg->stBarierFuncDbg.u64DoneTime));

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DumpCmdqTimeOutInfo(MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_U8                     u8CmdIndex    = 0;
    MI_ISP_IMPL_ModuleRes_t * pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];

    for (u8CmdIndex = 0; u8CmdIndex < 1; u8CmdIndex++)
    {
        MI_ISP_IMPL_CallusermodeCfg_t *pstCfg = &pstDevDbgAttr->stCmdqTimeoutDbgCfg[u8CmdIndex];

        if (pstCfg->bEnable == TRUE)
        {
            char s8TempKeyword[128] = {0};
            char s8TempCmdLine[128] = {0};
            char *argv[]             = {s8TempKeyword, "-c", s8TempCmdLine, NULL};
            char *envp[]             = {"HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};

            CamOsSnprintf(s8TempKeyword, sizeof(s8TempKeyword), "%s", "/bin/sh");
            CamOsSnprintf(s8TempCmdLine, sizeof(s8TempCmdLine), "%s %s %s %s", pstCfg->s8KeyWord, pstCfg->s8CmdLine, ">>",
                          pstCfg->s8DumpInfoPath);
            s8TempCmdLine[strlen(s8TempCmdLine) + 1] = 0;
            s8TempKeyword[strlen(s8TempKeyword) + 1] = 0;
            MI_ISP_KMSG("[%s][%d] Dev %d, cmdindex%d[%s %s %s], dump info... \n", __FUNCTION__, 726, pstDevRes->devId, u8CmdIndex,
                     argv[0], argv[1], argv[2]);
            s32Ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_EXEC);
            MI_ISP_KMSG("[%s][%d] Dev %d, cmdindex%d[%s %s %s], result %d, dump end \n", __FUNCTION__, 731, pstDevRes->devId, u8CmdIndex,
                     argv[0], argv[1], argv[2], s32Ret);
        }
    }

    return s32Ret;
}

static void _MI_ISP_DEBUG_WriteOutTaskFile(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_DumpTaskList_t * pstDumpTask      = NULL;
    MI_ISP_IMPL_PortDebugInfo_t *pstPortDebugInfo = NULL;
    MI_ISP_IMPL_PlaneBuffInfo_t *pstPlaneBuffInfo = NULL;
    MI_U64                       u64Ts            = 0;
    MI_BOOL                      bDump            = FALSE;
    MI_U32                       u32PortId        = 0;
    MI_U32                       u32PlaneIndex    = 0;
    MI_U32                       u32Height        = 0;

    pstChnRes = g_stIspModRes.stDevRes[pstPassCommonRes->devId].pstChnRes[pstChnTask->u16ChnId];
    MI_ISP_GET_TIME_US(u64Ts);
    if (pstChnRes == NULL)
    {
        DBG_ERR(249, "pstChnRes NULL \n");
        goto EXIT;
    }

    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        pstPortDebugInfo = &pstPassCommonRes->stOutputPortRes[u32PortId].stPortDebugInfo;
        if (pstChnTask->pastOutputPortBufInfo[u32PortId]
            && (pstPassCommonRes->stPassDbgInfo.bDumpPort == 0xff || u32PortId == pstPassCommonRes->stPassDbgInfo.bDumpPort))
        {
            MI_ISP_IMPL_BuffInfo_t stBuffInfo;

            CamOsMemset(&stBuffInfo, 0, sizeof(MI_ISP_IMPL_BuffInfo_t));
            MI_ISP_TRANS_FrameInfo(pstChnRes, pstChnTask->pastOutputPortBufInfo[u32PortId], &stBuffInfo);
            for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
            {
                pstPlaneBuffInfo = &stBuffInfo.stPlaneBuffInfo[u32PlaneIndex];
                u32Height        = stBuffInfo.stBufferRect.u16Height;
                if (stBuffInfo.ePhylayoutType == RINGBUF_FRAME_DATA)
                {
                    u32Height = pstPlaneBuffInfo->u16RingBufRealTotalHeight;
                }
                if (stBuffInfo.ePhylayoutType != REALTIME_FRAME_DATA && pstPlaneBuffInfo->phyAddr[0]
                    && (!pstPassCommonRes->stPassDbgInfo.bOnlyDumpResChange
                        || pstPortDebugInfo->u16DumpLastW != stBuffInfo.stBufferRect.u16Width || pstPortDebugInfo->u16DumpLastH != u32Height))
                {
                    pstDumpTask                    = CamOsMemAlloc(sizeof(MI_ISP_IMPL_DumpTaskList_t));
                    pstPortDebugInfo->u16DumpLastW = stBuffInfo.stBufferRect.u16Width;
                    pstPortDebugInfo->u16DumpLastH = u32Height;
                    if (!pstDumpTask)
                    {
                        DBG_ERR(292, "alloc tasklist fail \n");
                        goto EXIT;
                    }
                    CamOsMemset(pstDumpTask, 0, sizeof(MI_ISP_IMPL_DumpTaskList_t));
                    CamOsSprintf((char *)pstDumpTask->FileName, "%s/isp_pass%d_outport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv",
                                 pstPassCommonRes->stPassDbgInfo.s8DumpFilePath, pstPassCommonRes->ePassId, u32PortId, u32PlaneIndex,
                                 pstPlaneBuffInfo->u32Stride[0], stBuffInfo.stBufferRect.u16Height, pstPlaneBuffInfo->ePixelFormat,
                                 pstChnTask->u16TaskFence, u64Ts);
                    pstDumpTask->u32BufSize = pstPlaneBuffInfo->u32BufSize;
                    if (MI_ISP_IMPL_MiSysAlloc(pstPassCommonRes->devId, (MS_U8 *)"mi_isp_dumptaskbuffer", pstDumpTask->u32BufSize,
                                               &pstDumpTask->phyBuffAddr)
                        != MI_SUCCESS)
                    {
                        DBG_ERR(308, "alloc taskfile mma fail \n");
                        CamOsMemRelease(pstDumpTask);
                        goto EXIT;
                    }
                    g_mi_sys_internal_apis.mi_sys_MemcpyPa(pstDumpTask->phyBuffAddr, pstPlaneBuffInfo->phyAddr[0], pstDumpTask->u32BufSize);
                    pstDumpTask->u8DevId = pstPassCommonRes->devId;
                    CamOsTsemDown(&g_stIspModRes.stDumpTask_semlock);
                    CAM_OS_LIST_ADD_TAIL(&pstDumpTask->stDumpTaskList, &gDumpTaskList);
                    CamOsTsemUp(&g_stIspModRes.stDumpTask_semlock);
                    bDump = TRUE;
                }
            }
        }
    }

    if (bDump)
    {
        pstPassCommonRes->stPassDbgInfo.u16DumpTaskFileNum--;
    }

EXIT:
    if (pstPassCommonRes->stPassDbgInfo.u16DumpTaskFileNum == 0)
    {
        pstPassCommonRes->stPassDbgInfo.bDumpPort          = 0xff;
        pstPassCommonRes->stPassDbgInfo.bOnlyDumpResChange = FALSE;
    }
}

MI_S32 MI_ISP_DEBUG_CheckOutputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus,
                                    mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg = &pstPassCommonRes->stPassDbgInfo;

    if (*peTaskStatus == E_MI_SYS_TASK_DONE)
    {
        if (pstPassDbg->u16DumpTaskFileNum)
        {
            _MI_ISP_DEBUG_WriteOutTaskFile(pstPassCommonRes, pstOutputTask);
        }
        pstPassDbg->u64FinishTaskCnt++;
    }

    if (*peTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDbg->u64DropTaskCnt++;
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 666, "Drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }

    return MI_SUCCESS;
}

#endif
