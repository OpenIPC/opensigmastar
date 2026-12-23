#ifdef MI_ISP_IMPL_C

#define MI_ISP_DEBUG_BUGON(line, cond)             \
    do                                             \
    {                                              \
        if (cond)                                  \
        {                                          \
            CamOsPrintf("[%d] BUGON!\n", line);    \
            BUG();                                 \
        }                                          \
    } while (0)

#define MI_ISP_DEBUG_STRTOUL(str) CamOsStrtoul((const char *)(str), NULL, 10)

#define MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo)                                             \
    ((chnId) < MI_ISP_MAX_CHN_NUM                                                                        \
     && ((pstChnInfo) = g_stIspModRes.stDevRes[(pstDevRes)->devId].pstChnRes[(chnId)]) != NULL           \
     && (pstChnInfo)->bCreate == TRUE)

static CAM_OS_LIST_HEAD(gDumpTaskList);

static inline void _MI_ISP_DEBUG_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    struct file *fp = NULL;
    mm_segment_t old_fs;

    fp = filp_open((const char *)pu8Name, O_RDWR | O_CREAT, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(51, "Open %s Faild PTR_ERR_fp=%ld\n", pu8Name, PTR_ERR(fp));
        return;
    }

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    fp->f_op->llseek(fp, u32Offset, 0);
    if (kernel_write(fp, pu8Buf, u32Len, &fp->f_pos) != u32Len)
    {
        DBG_ERR(61, "fwrite %s failed\n", pu8Name);
    }
    else
    {
        DBG_WRN(65, "dump file(%s) v1 ok [len:%d]\n", pu8Name, u32Len);
    }
    set_fs(old_fs);
    filp_close(fp, NULL);
}

static inline void _MI_ISP_DEBUG_GetBufCnt(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32PortId = 0;

    for (u32PortId = 0; u32PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u32PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            MI_ISP_IMPL_PortDebugInfo_t *pstPortDebugInfo = &pstPassCommonRes->stOutputPortRes[u32PortId].stPortDebugInfo;

            pstPortDebugInfo->u64FinishOutputBufferCnt++;
            if (pstPortDebugInfo->u64FinishOutputBufferCnt == 1)
            {
                mi_sys_RecodeTimeStamp(97, "Isp_FirstFrameDone");
            }

            pstPortDebugInfo->u32FrameCntpers++;
            MI_ISP_GET_TIME_US(pstPortDebugInfo->u64DoneFramePts);
            if (CamOsJiffiesDiff((MI_U32)pstPortDebugInfo->u64PerFramePts, (MI_U32)pstPortDebugInfo->u64DoneFramePts) > 1000000)
            {
                MI_U64 u64Interval = pstPortDebugInfo->u64DoneFramePts - pstPortDebugInfo->u64PerFramePts;
                MI_U32 u32FrameCnt = pstPortDebugInfo->u32FrameCntpers * 1000000;

                pstPortDebugInfo->u64PerFramePts = pstPortDebugInfo->u64DoneFramePts;
                pstPortDebugInfo->u16PortFps = (MI_U64)u32FrameCnt / u64Interval;
                pstPortDebugInfo->u16FloatFps =
                    ((MI_U64)u32FrameCnt - pstPortDebugInfo->u16PortFps * u64Interval) * 100 / u64Interval;
                pstPortDebugInfo->u32FrameCntpers = 0;

                if (pstPortDebugInfo->u16PortFps * 1000 + pstPortDebugInfo->u16FloatFps
                    < pstPortDebugInfo->u16FpsTh * 1000 + pstPortDebugInfo->u16FpsFloatTh)
                {
                    DBG_WRN(119, "chn%d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstOutputTask->u32ChnId, u32PortId,
                            pstPortDebugInfo->u16PortFps, pstPortDebugInfo->u16FloatFps, pstPortDebugInfo->u16FpsTh,
                            pstPortDebugInfo->u16FpsFloatTh);
                }
            }
        }
    }
}

static inline void _MI_ISP_DEBUG_WriteInTaskFile(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_ISP_IMPL_DumpTaskList_t *pstDumpTask = NULL;
    MI_SYS_BufInfo_t *          pstBufInfo  = NULL;
    MI_U64                      u64Ts       = 0;
    MI_PHY                      phyBuffer[MI_SYS_MAX_SUB_PLANE_CNT];
    MI_U32                      u32BufSize = 0;
    MI_U16                      u16Height  = 0;
    MI_U32                      u32Stride  = 0;
    MI_SYS_PixelFormat_e        ePixel     = 0;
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
            u8PlaneNum = pstBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
            if (u8PlaneNum > MI_SYS_MAX_SUB_PLANE_CNT)
            {
                u8PlaneNum = MI_SYS_MAX_SUB_PLANE_CNT;
            }
            for (i = 0; i < u8PlaneNum; i++)
            {
                phyBuffer[i] = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0];
            }
        }
        else
        {
            DBG_ERR(181, "buffer type %d not support \n", pstBufInfo->eBufType);
            goto EXIT;
        }

        for (i = 0; i < u8PlaneNum; i++)
        {
            pstDumpTask = CamOsMemAlloc(sizeof(MI_ISP_IMPL_DumpTaskList_t));
            if (!pstDumpTask)
            {
                DBG_ERR(190, "alloc tasklist fail \n");
                break;
            }
            memset(pstDumpTask, 0, sizeof(MI_ISP_IMPL_DumpTaskList_t));
            sprintf((char *)pstDumpTask->FileName, "%s/isp_inport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv",
                    pstPassCommonRes->stPassDbgInfo.s8DumpFilePath, 0, i, u32Stride, u16Height, ePixel, pstInputTask->u16TaskFence,
                    u64Ts);
            pstDumpTask->u32BufSize = u32BufSize;
            if (MI_ISP_IMPL_MiSysAlloc(pstPassCommonRes->devId, (MS_U8 *)"mi_isp_dumptaskbuffer", pstDumpTask->u32BufSize,
                                       &pstDumpTask->phyBuffAddr)
                != MI_SUCCESS)
            {
                DBG_ERR(205, "alloc taskfile mempory fail \n");
                CamOsMemRelease(pstDumpTask);
                break;
            }
            mi_sys_MemcpyPa(pstDumpTask->phyBuffAddr, phyBuffer[i], pstDumpTask->u32BufSize);
            pstDumpTask->u32DevId = pstPassCommonRes->devId;
            CamOsTsemDown(&g_stIspModRes.stDumpTask_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstDumpTask->stDumpTaskList, &gDumpTaskList);
            CamOsTsemUp(&g_stIspModRes.stDumpTask_semlock);
        }
    }

EXIT:
    pstPassCommonRes->stPassDbgInfo.u16DumpTaskFileNum--;
}

static inline void _MI_ISP_DEBUG_WriteOutTaskFile(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_ISP_IMPL_DumpTaskList_t *pstDumpTask = NULL;
    MI_U64                      u64Ts       = 0;
    MI_BOOL                     bDump       = FALSE;
    MI_U32                      u32PortId   = 0;

    MI_ISP_GET_TIME_US(u64Ts);

    for (u32PortId = 0; u32PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u32PortId++)
    {
        MI_SYS_BufInfo_t *           pstBufInfo       = pstChnTask->pastOutputPortBufInfo[u32PortId];
        MI_ISP_IMPL_PortDebugInfo_t *pstPortDebugInfo = &pstPassCommonRes->stOutputPortRes[u32PortId].stPortDebugInfo;

        if (pstBufInfo && pstBufInfo->stFrameData.phyAddr[0] && pstBufInfo->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
        {
            if ((!pstPassCommonRes->stPassDbgInfo.bOnlyDumpResChange
                 || pstPortDebugInfo->u16DumpLastW != pstBufInfo->stFrameData.u16Width
                 || pstPortDebugInfo->u16DumpLastH != pstBufInfo->stFrameData.u16Height)
                && (pstPassCommonRes->stPassDbgInfo.bDumpPort == 0xff || u32PortId == pstPassCommonRes->stPassDbgInfo.bDumpPort))
            {
                pstDumpTask = CamOsMemAlloc(sizeof(MI_ISP_IMPL_DumpTaskList_t));

                pstPortDebugInfo->u16DumpLastW = pstBufInfo->stFrameData.u16Width;
                pstPortDebugInfo->u16DumpLastH = pstBufInfo->stFrameData.u16Height;
                if (!pstDumpTask)
                {
                    DBG_ERR(275, "alloc tasklist fail \n");
                    return;
                }
                memset(pstDumpTask, 0, sizeof(MI_ISP_IMPL_DumpTaskList_t));
                sprintf((char *)pstDumpTask->FileName, "%s/isp_pass%d_outport%d_%dx%d_pixel%d_fence%d_%llu.yuv",
                        pstPassCommonRes->stPassDbgInfo.s8DumpFilePath, pstPassCommonRes->ePassId, u32PortId,
                        pstBufInfo->stFrameData.u32Stride[0], pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.ePixelFormat,
                        pstChnTask->u16TaskFence, u64Ts);
                pstDumpTask->u32BufSize = pstBufInfo->stFrameData.u32BufSize;
                if (MI_ISP_IMPL_MiSysAlloc(pstPassCommonRes->devId, (MS_U8 *)"mi_isp_dumptaskbuffer", pstDumpTask->u32BufSize,
                                           &pstDumpTask->phyBuffAddr)
                    != MI_SUCCESS)
                {
                    DBG_ERR(289, "alloc taskfile mempory fail \n");
                    CamOsMemRelease(pstDumpTask);
                    return;
                }
                mi_sys_MemcpyPa(pstDumpTask->phyBuffAddr, pstBufInfo->stFrameData.phyAddr[0], pstDumpTask->u32BufSize);
                pstDumpTask->u32DevId = pstPassCommonRes->devId;
                CamOsTsemDown(&g_stIspModRes.stDumpTask_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstDumpTask->stDumpTaskList, &gDumpTaskList);
                CamOsTsemUp(&g_stIspModRes.stDumpTask_semlock);
                bDump = TRUE;
            }
        }
    }

    if (bDump)
    {
        pstPassCommonRes->stPassDbgInfo.u16DumpTaskFileNum--;
    }

    if (pstPassCommonRes->stPassDbgInfo.u16DumpTaskFileNum == 0)
    {
        pstPassCommonRes->stPassDbgInfo.bDumpPort          = 0xff;
        pstPassCommonRes->stPassDbgInfo.bOnlyDumpResChange = FALSE;
    }
}

int MI_ISP_DEBUG_DumpTaskThread(void *param)
{
    struct CamOsListHead_t *pstPos = NULL, *pstNext = NULL;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
        {
            CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, &gDumpTaskList)
            {
                MI_ISP_IMPL_DumpTaskList_t *pstDumpTask = CAM_OS_LIST_ENTRY(pstPos, MI_ISP_IMPL_DumpTaskList_t, stDumpTaskList);
                void *pBuffer = MI_ISP_IMPL_MiSysMap(pstDumpTask->phyBuffAddr, pstDumpTask->u32BufSize, FALSE);

                _MI_ISP_DEBUG_WriteFile(pstDumpTask->FileName, pBuffer, pstDumpTask->u32BufSize, 0);
                MI_ISP_IMPL_MiSysUnMap(pBuffer);
                CamOsTsemDown(&g_stIspModRes.stDumpTask_semlock);
                CAM_OS_LIST_DEL(&pstDumpTask->stDumpTaskList);
                CamOsTsemUp(&g_stIspModRes.stDumpTask_semlock);
                MI_ISP_IMPL_MiSysFree(pstDumpTask->u32DevId, pstDumpTask->phyBuffAddr);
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
            MI_ISP_IMPL_MiSysFree(pstDumpTask->u32DevId, pstDumpTask->phyBuffAddr);
            CamOsMemRelease(pstDumpTask);
        }
    }

    return 0;
}

inline MI_S32 MI_ISP_DEBUG_CallBackEnterFuncDbg(MI_ISP_IMPL_DbgCBFunc_t *pstPerfStatInfo)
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

        if (CamOsJiffiesDiff((MI_U32)pstPerfStatInfo->u64CntJiffiesLast, CamOsGetJiffies()) >= CamOsGetHz())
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

    if (pstPassDbg->bClearBindQ == TRUE)
    {
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 447, "bClearBindQ %d Drop input\n", pstPassDbg->bClearBindQ);
        *pePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    }

    MI_ISP_GET_TIME_US(pstPassDbg->stPrePareFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 453, "Prepare CostTime %llu, Isr->Prepare time %llu \n",
               MI_ISP_TIME_DIFF(pstPassDbg->stPrePareFuncDbg.u64DoneTime, pstPassDbg->stPrePareFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstPassDbg->stPrePareFuncDbg.u64EnterTime, pstDevRes->stIspIsrAttr.u64FrameDoneTime));

    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS
        && pstPassCommonRes->stInputPortRes[0].stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
        && pstPassDbg->bClearInputBuffer == TRUE)
    {
        MI_U32 u32Size = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize >> 2;
        void * pBuffer = MI_ISP_IMPL_MiSysMap(pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0], u32Size, FALSE);

        memset(pBuffer, 0xff, u32Size);
        mi_sys_UnVmap(pBuffer);
    }

    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstPassDbg->u64DropTaskCnt++;
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 474, "drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }

    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 477, "pass %d flow \n", pstPassCommonRes->ePassId);

    return MI_SUCCESS;
}

inline MI_S32 MI_ISP_DEBUG_PrepareOutTaskMetaInfo(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                  mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    MI_ISP_IMPL_ModuleRes_t *  pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t * pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg    = &pstPassCommonRes->stPassDbgInfo;

    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstPassDbg->u64DropTaskCnt++;
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 504, "drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }

    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 507, "pass %d flow \n", pstPassCommonRes->ePassId);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_EnqueTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                              mi_sys_TaskStatus_e *peTaskStatus)
{
    MI_ISP_IMPL_ModuleRes_t *  pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t * pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg    = &pstPassCommonRes->stPassDbgInfo;

    MI_ISP_GET_TIME_US(pstPassDbg->stEnqueFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 529, "enque CostTime %llu, Prepare->Enque time %llu \n",
               MI_ISP_TIME_DIFF(pstPassDbg->stEnqueFuncDbg.u64DoneTime, pstPassDbg->stEnqueFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstPassDbg->stEnqueFuncDbg.u64EnterTime, pstPassDbg->stPrePareFuncDbg.u64DoneTime));

    if (*peTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDbg->u64DropTaskCnt++;
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 537, "drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }

    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 540, "pass %d flow \n", pstPassCommonRes->ePassId);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_BarrierInputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ModuleRes_t *  pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t * pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg    = &pstPassCommonRes->stPassDbgInfo;

    MI_ISP_GET_TIME_US(pstPassDbg->stBarierFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 560, "Barrier CostTime %llu, Enque->Barrier time %llu \n",
               MI_ISP_TIME_DIFF(pstPassDbg->stBarierFuncDbg.u64DoneTime, pstPassDbg->stBarierFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstPassDbg->stBarierFuncDbg.u64EnterTime, pstPassDbg->stEnqueFuncDbg.u64DoneTime));

    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 565, "pass %d flow \n", pstPassCommonRes->ePassId);

    return MI_SUCCESS;
}

inline MI_S32 MI_ISP_DEBUG_CheckInputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus)
{
    if (pstPassCommonRes->stPassDbgInfo.bSendOneFrame == TRUE && *peTaskStatus == E_MI_SYS_TASK_DONE)
    {
        *peTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_ISP_DEBUG_DequeInputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    if (pstPassCommonRes->stInputPortRes[0].stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
        && pstPassCommonRes->stPassDbgInfo.u16DumpTaskFileNum)
    {
        _MI_ISP_DEBUG_WriteInTaskFile(pstPassCommonRes, pstInputTask);
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_ISP_DEBUG_CheckOutputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus,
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
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 636, "Drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DequeOutputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                    mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_ISP_IMPL_ModuleRes_t *  pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t * pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg    = &pstPassCommonRes->stPassDbgInfo;
    MI_U32                     u32PortId     = 0;

    if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) == 0)
    {
        pstPassDbg->u32Atom0Cnt++;
    }

    for (u32PortId = 0; u32PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u32PortId++)
    {
        MI_SYS_BufInfo_t *           pstBufInfo       = pstOutputTask->pastOutputPortBufInfo[u32PortId];
        MI_ISP_IMPL_PortDebugInfo_t *pstPortDebugInfo = &pstPassCommonRes->stOutputPortRes[u32PortId].stPortDebugInfo;

        if (pstBufInfo && pstBufInfo->u64Pts == (MI_U64)-1)
        {
            MI_U64 u64Interval = 0;

            pstBufInfo->u64Pts = pstDevRes->stIspIsrAttr.u64FrameDoneTime;
            u64Interval        = pstBufInfo->u64Pts - pstPortDebugInfo->u64LastPts;
            if ((pstPortDebugInfo->u64PtsIntervalMaxUs && u64Interval > pstPortDebugInfo->u64PtsIntervalMaxUs)
                || u64Interval < pstPortDebugInfo->u64PtsIntervalMinUs)
            {
                DBG_WRN(676, "Dev %d ePassId %d chn%d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n",
                        pstDevRes->devId, pstOutputTask->u32ChnId, pstPassCommonRes->ePassId, u32PortId,
                        pstPortDebugInfo->u64PtsIntervalMaxUs, pstPortDebugInfo->u64PtsIntervalMinUs, u64Interval);
            }
            pstPortDebugInfo->u64LastPts = pstBufInfo->u64Pts;
        }
    }

    _MI_ISP_DEBUG_GetBufCnt(pstPassCommonRes, pstOutputTask);
    MI_ISP_GET_TIME_US(pstPassDbg->stDequeFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 687, "pass %d flow \n", pstPassCommonRes->ePassId);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 689, "deque output CostTime %llu, Barrier->Deque time %llu \n",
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
            char  s8TempKeyword[128] = {0};
            char  s8TempCmdLine[128] = {0};
            char *argv[]             = {s8TempKeyword, "-c", s8TempCmdLine, NULL};
            char *envp[]             = {"HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};

            CamOsSnprintf(s8TempKeyword, sizeof(s8TempKeyword), "%s", "/bin/sh");
            CamOsSnprintf(s8TempCmdLine, sizeof(s8TempCmdLine), "%s %s %s %s", pstCfg->s8KeyWord, pstCfg->s8CmdLine, ">>",
                          pstCfg->s8DumpInfoPath);
            s8TempCmdLine[strlen(s8TempCmdLine) + 1] = 0;
            s8TempKeyword[strlen(s8TempKeyword) + 1] = 0;
            DBG_KMSG("[%s][%d] Dev %d, cmdindex%d[%s %s %s], dump info... \n", __FUNCTION__, 726, pstDevRes->devId, u8CmdIndex,
                     argv[0], argv[1], argv[2]);
            s32Ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_EXEC);
            DBG_KMSG("[%s][%d] Dev %d, cmdindex%d[%s %s %s], result %d, dump end \n", __FUNCTION__, 731, pstDevRes->devId, u8CmdIndex,
                     argv[0], argv[1], argv[2], s32Ret);
        }
    }

    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;
    MI_ISP_IMPL_DevRes_t *   pstDevRes   = &pstModuAttr->stDevRes[0];

    MI_ISP_DEBUG_BUGON(751, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP module info --------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%9s\n", "InitCnt", "chip", "version");
    handle.OnPrintOut(handle, "%9d", pstModuAttr->u32InitCnt);
    handle.OnPrintOut(handle, "%6d", pstModuAttr->eCurrChipIdx);
    handle.OnPrintOut(handle, "%9d\n", pstModuAttr->u32ChipRevision);
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP module info --------------------------------\n");

    handle.OnPrintOut(handle, "\r\n-------------------------- end dump ISP Dev info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%11s%9s%8s%4s%6s%5s%10s%14s%9s%12s%15s%15s%13s%8s\n", "DevId", "CreChnNum", "Devmask", "cmdq", "En",
                      "Mode", "num", "VsyncCnt", "FrameDoneCnt", "DropCnt", "CrcFailCnt", "RdmaVfcFailCnt", "3dnrVfcFailCnt",
                      "fifofullcnt", "rstcnt");
    if (pstDevRes->bCreate == TRUE)
    {
        MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];

        handle.OnPrintOut(handle, "%7d", u32DevId);
        handle.OnPrintOut(handle, "%11d", pstDevRes->u8CreateChnlNum);
        handle.OnPrintOut(handle, "%9d", pstDevRes->stIspDevAttr.u32DevStitchMask);
        handle.OnPrintOut(handle, "%px", pstDevRes->pstCmdQInf);
        handle.OnPrintOut(handle, "%4d", pstDevRes->stIspIsrAttr.bEnIrq);
        handle.OnPrintOut(handle, "%6d", pstDevRes->stIspIsrAttr.u32IrqEnMode);
        handle.OnPrintOut(handle, "%5d", pstDevRes->stIspIsrAttr.u32IrqNum);
        handle.OnPrintOut(handle, "%10d", pstDevRes->stIspIsrAttr.u32VsyncCnt);
        handle.OnPrintOut(handle, "%14d", pstDevRes->stIspIsrAttr.u32FrameDoneCnt);
        handle.OnPrintOut(handle, "%9d", pstDevRes->stIspIsrAttr.u32FrameDropCnt);
        handle.OnPrintOut(handle, "%12d", pstDevRes->stIspIsrAttr.u32CrcFailCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stIspIsrAttr.u32RDMAVFCFailCnt);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stIspIsrAttr.u323DNRVFCFailCnt);
        handle.OnPrintOut(handle, "%13d", pstDevRes->stIspIsrAttr.u32FifoFullCnt);
        handle.OnPrintOut(handle, "%8d\n", pstDevDbgAttr->u32DevResetCnt);
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP dev %d info --------------------------------\n", u32DevId);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;
    MI_ISP_IMPL_DevRes_t *   pstDevRes   = &pstModuAttr->stDevRes[0];
    MI_ISP_IMPL_ChnRes_t *   pstChnInfo  = NULL;
    MI_U32                   u32ChnId    = 0;
    MI_U32                   u32PassId   = 0;
    char                     s8Pixel[128] = {0};

    MI_ISP_DEBUG_BUGON(819, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%9s%7s%7s%8s%8s%21s%11s%10s%10s%8s%6s%7s\n", "DevId", "ChnId", "PassId", "start", "SnrId",
                      "sync3A", "chnNum", "Crop", "InSize", "pixel", "Compress", "Stride", "Atom", "Atom0");
    if (pstDevRes->bCreate == TRUE)
    {
        for (u32ChnId = 0; u32ChnId < MI_ISP_MAX_CHN_NUM; u32ChnId++)
        {
            if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, u32ChnId, pstChnInfo))
            {
                continue;
            }
            for (u32PassId = E_MI_ISP_PRE_PASSID; u32PassId < E_MI_ISP_USER_PASSID; u32PassId++)
            {
                MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
                MI_ISP_IMPL_PassInputRes_t * pstInputPortRes  = NULL;

                if (MI_ISP_PASS_IsSkip(pstChnInfo, u32PassId))
                {
                    continue;
                }
                pstPassCommonRes = &pstChnInfo->stIspPrePassRes.stPassCommonRes;
                pstInputPortRes  = &pstPassCommonRes->stInputPortRes[0];

                handle.OnPrintOut(handle, "%7d", 0);
                handle.OnPrintOut(handle, "%7d", u32ChnId);
                handle.OnPrintOut(handle, "%9d", u32PassId);
                handle.OnPrintOut(handle, "%7d", pstChnInfo->bStart);
                handle.OnPrintOut(handle, "%7d", pstChnInfo->stIspChnAttr.u32SensorBindId);
                handle.OnPrintOut(handle, "%8d", pstChnInfo->stIspChnAttr.u32Sync3AType);
                handle.OnPrintOut(handle, "%8d", pstChnInfo->u32TotalMultiChnNum);
                handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstInputPortRes->stInputRect.u16X, pstInputPortRes->stInputRect.u16Y,
                                  pstInputPortRes->stInputRect.u16Width, pstInputPortRes->stInputRect.u16Height);
                handle.OnPrintOut(handle, "(%4d,%4d)", pstChnInfo->stSubChnRes[0].stMhalIspInputCfg.u32Width,
                                  pstChnInfo->stSubChnRes[0].stMhalIspInputCfg.u32Height);
                MI_ISP_TRANS_PixelToString(pstInputPortRes->eInputPixel, s8Pixel);
                handle.OnPrintOut(handle, "%10s", s8Pixel);
                handle.OnPrintOut(handle, "%10d", pstInputPortRes->stInputBuffInfo.eCompressMode);
                handle.OnPrintOut(handle, "%8d", pstInputPortRes->stInputBuffInfo.stPlaneBuffInfo[0].u32Stride[0]);
                handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstPassCommonRes->stAtomTask));
                handle.OnPrintOut(handle, "%7d\n", pstPassCommonRes->stPassDbgInfo.u32Atom0Cnt);
            }
        }
    }

    handle.OnPrintOut(handle, "\r\n%7s%7s%5s%12s%11s%9s%10s%10s%8s\n", "DevId", "ChnId", "Rot", "bMirr/flip", "3DNRLevel", "HdrMode",
                      "CustMode", "CustFrom", "CustTo");
    if (pstDevRes->bCreate == TRUE)
    {
        for (u32ChnId = 0; u32ChnId < MI_ISP_MAX_CHN_NUM; u32ChnId++)
        {
            MI_ISP_ChnParam_t *pstChnParam = NULL;

            if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, u32ChnId, pstChnInfo))
            {
                continue;
            }
            pstChnParam = &pstChnInfo->stSubChnRes[0].stIspChnParam;
            handle.OnPrintOut(handle, "%7d", 0);
            handle.OnPrintOut(handle, "%7d", u32ChnId);
            handle.OnPrintOut(handle, "%5d", pstChnParam->eRot);
            handle.OnPrintOut(handle, "(%4d,%5d)", pstChnParam->bMirror, pstChnParam->bFlip);
            handle.OnPrintOut(handle, "%11d", pstChnParam->e3DNRLevel);
            handle.OnPrintOut(handle, "%9d", pstChnParam->eHDRType);
            handle.OnPrintOut(handle, "%10d", pstChnInfo->stCustSegAttr.eMode);
            handle.OnPrintOut(handle, "%10d", pstChnInfo->stCustSegAttr.eFrom);
            handle.OnPrintOut(handle, "%8d\n", pstChnInfo->stCustSegAttr.eTo);
        }
    }

    handle.OnPrintOut(handle, "\r\n %7s%7s%9s%20s%20s%20s%21s%22s%20s%9s%11s\n", "DevId", "ChnId", "PassId", "PreCnt/MaxIv/MinIv",
                      "EnqCnt/MaxIv/MinIv", "BarCnt/MaxIv/MinIv", "checkin/MaxIv/MinIv", "checkout/MaxIv/MinIv", "DeqCnt/MaxIv/MinIv",
                      "DropCnt", "EnqOTNull");
    if (pstDevRes->bCreate == TRUE)
    {
        for (u32ChnId = 0; u32ChnId < MI_ISP_MAX_CHN_NUM; u32ChnId++)
        {
            if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, u32ChnId, pstChnInfo))
            {
                continue;
            }
            for (u32PassId = E_MI_ISP_PRE_PASSID; u32PassId < E_MI_ISP_USER_PASSID; u32PassId++)
            {
                MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg = NULL;

                if (MI_ISP_PASS_IsSkip(pstChnInfo, u32PassId))
                {
                    continue;
                }
                pstPassDbg = &pstChnInfo->stIspPrePassRes.stPassCommonRes.stPassDbgInfo;

                handle.OnPrintOut(handle, "%7d", 0);
                handle.OnPrintOut(handle, "%7d", u32ChnId);
                handle.OnPrintOut(handle, "%9d", u32PassId);
                handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstPassDbg->stPrePareFuncDbg.u64Cnt,
                                  pstPassDbg->stPrePareFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstPassDbg->stPrePareFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstPassDbg->stEnqueFuncDbg.u64Cnt,
                                  pstPassDbg->stEnqueFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstPassDbg->stEnqueFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstPassDbg->stBarierFuncDbg.u64Cnt,
                                  pstPassDbg->stBarierFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstPassDbg->stBarierFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%7llu/%6llu/%6llu", pstPassDbg->stCheckInFuncDbg.u64Cnt,
                                  pstPassDbg->stCheckInFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstPassDbg->stCheckInFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%8llu/%6llu/%6llu", pstPassDbg->stCheckOutFuncDbg.u64Cnt,
                                  pstPassDbg->stCheckOutFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstPassDbg->stCheckOutFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstPassDbg->stDequeFuncDbg.u64Cnt,
                                  pstPassDbg->stDequeFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstPassDbg->stDequeFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%9llu", pstPassDbg->u64DropTaskCnt);
                handle.OnPrintOut(handle, "%11d\n", pstPassDbg->u32EnqueOutTaskNullCnt);
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP CHN info -------------------------------\n");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;
    MI_ISP_IMPL_DevRes_t *   pstDevRes   = &pstModuAttr->stDevRes[0];
    MI_ISP_IMPL_ChnRes_t *   pstChnInfo  = NULL;
    MI_U32                   u32ChnId    = 0;
    MI_U32                   u32PassId   = 0;
    MI_U32                   u32PortId   = 0;
    char                     s8Pixel[128]    = {0};
    char                     s8BindType[128] = {0};

    MI_ISP_DEBUG_BUGON(996, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump ISP OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%9s%8s%10s%8s%10s%10s%21s%8s%8s%9s%11s%5s\n", "DevId", "ChnId", "PassId", "PortId", "bindtype",
                      "Enable", "Pixel", "Compress", "PortCrop", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps");
    if (pstDevRes->bCreate == TRUE)
    {
        for (u32ChnId = 0; u32ChnId < MI_ISP_MAX_CHN_NUM; u32ChnId++)
        {
            if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, u32ChnId, pstChnInfo))
            {
                continue;
            }
            pstChnInfo = pstDevRes->pstChnRes[u32ChnId];
            for (u32PassId = E_MI_ISP_PRE_PASSID; u32PassId < E_MI_ISP_USER_PASSID; u32PassId++)
            {
                if (MI_ISP_PASS_IsSkip(pstChnInfo, u32PassId))
                {
                    continue;
                }
                for (u32PortId = 0; u32PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u32PortId++)
                {
                    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes =
                        &pstChnInfo->stIspPrePassRes.stPassCommonRes.stOutputPortRes[u32PortId];

                    handle.OnPrintOut(handle, "%7d", 0);
                    handle.OnPrintOut(handle, "%7d", u32ChnId);
                    handle.OnPrintOut(handle, "%9d", u32PassId);
                    handle.OnPrintOut(handle, "%8d", u32PortId);
                    MI_ISP_TRANS_BindTypeToString(pstOutputPortRes->stBindSetting.u32BindMode, s8BindType);
                    handle.OnPrintOut(handle, "%10s", s8BindType);
                    handle.OnPrintOut(handle, "%8d", pstOutputPortRes->bEnable);
                    MI_ISP_TRANS_PixelToString(pstOutputPortRes->stOutPutParam.ePixelFormat, s8Pixel);
                    handle.OnPrintOut(handle, "%10s", s8Pixel);
                    handle.OnPrintOut(handle, "%10d", pstOutputPortRes->stOutPutParam.eCompressMode);
                    handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstOutputPortRes->stOutPutParam.stCropRect.u16X,
                                      pstOutputPortRes->stOutPutParam.stCropRect.u16Y,
                                      pstOutputPortRes->stOutPutParam.stCropRect.u16Width,
                                      pstOutputPortRes->stOutPutParam.stCropRect.u16Height);
                    handle.OnPrintOut(handle, "%8d", pstOutputPortRes->stOutputBuffInfo.stPlaneBuffInfo[0].u32Stride[0]);
                    handle.OnPrintOut(handle, "%8llu", pstOutputPortRes->stPortDebugInfo.u64GetOutputBufferCnt);
                    handle.OnPrintOut(handle, "%9llu", pstOutputPortRes->stPortDebugInfo.u64GetOutputBuffFailCnt);
                    handle.OnPrintOut(handle, "%11llu", pstOutputPortRes->stPortDebugInfo.u64FinishOutputBufferCnt);
                    handle.OnPrintOut(handle, "%6d.%02d\n", pstOutputPortRes->stPortDebugInfo.u16PortFps,
                                      pstOutputPortRes->stPortDebugInfo.u16FloatFps);
                }
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump ISP OUTPUT PORT info -------------------------\n");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_ISP_DEBUG_BUGON(1073, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n stopchnl         [chnid ON/OFF];\n");
    handle.OnPrintOut(handle, "\r\n dumptaskfile     [chnid Cnt /path/ passid bOnlyDumpResChange bdumpport];\n");
    handle.OnPrintOut(handle, "\r\n setatom          [chnid AtomValue];\n");
    handle.OnPrintOut(handle, "\r\n clearbuf         [chnid portid bClearInput bclearoutput bcleardonebuff passid];\n");
    handle.OnPrintOut(handle, "\r\n debuglv          [level](1:isp api,2:flow,4:check irq done) \n");
    handle.OnPrintOut(handle, "                      [chnid][level] (1:check buffer,2:check loop,4:check frame pts,8:check fence done,16:check func time,32:check sidebandmsg)\n");
    handle.OnPrintOut(handle, "\r\n enableport       [chnid portid bEn];\n");
    handle.OnPrintOut(handle, "\r\n skipframe        [chnid skipnum];\n");
    handle.OnPrintOut(handle, "\r\n clearbindq       [chnid bclear passid];\n");
    handle.OnPrintOut(handle, "\r\n fpsth            [chnid portid fpsint fpsfloat passid];\n");
    handle.OnPrintOut(handle, "\r\n ptsth            [chnid portid minptsinv maxptsinv passid];\n");
    handle.OnPrintOut(handle, "\r\n sendoneframe     [chnid bEn];\n");
    handle.OnPrintOut(handle, "\r\n dnrlevel         [chnid e3DNRLevel];\n");
    handle.OnPrintOut(handle, "\r\n resethw          ;\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [pixel chnid portid pixelmode];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [compress chnid portid compressmode];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [crop chnid portid cropX cropY cropW cropH];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [all chnid portid pixelmode compressmode cropX cropY cropW cropH];\n");
    handle.OnPrintOut(handle, "\r\n crcmode          [chnid crcmode](0:not used, 1: used);\n");
    handle.OnPrintOut(handle, "\r\n cmdqtimeout      [bEn keyword cmdline dumppath];\n");
    handle.OnPrintOut(handle, "\r\n datagen          [chnid, bEn];\n");
    handle.OnPrintOut(handle, "\r\n chnparam         [chnid 3dnrlevel hdr rot mirror flip y2bEn];\n");

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugStopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8                 chnId      = 0;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes  = pUsrData;

    MI_ISP_DEBUG_BUGON(1178, handle.OnPrintOut == NULL);

    if (argc >= 3)
    {
        chnId = MI_ISP_DEBUG_STRTOUL(argv[1]);
        if (MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo))
        {
            if (strcmp((char *)argv[2], "ON") == 0)
            {
                MI_ISP_IMPL_StopChannel(pstDevRes->devId, chnId);
            }
            else if (strcmp((char *)argv[2], "OFF") == 0)
            {
                MI_ISP_IMPL_StartChannel(pstDevRes->devId, chnId);
            }
            handle.OnPrintOut(handle, "Chn %d set stop %s \r\n", chnId, argv[2]);
        }
        else
        {
            handle.OnPrintOut(handle, "chn %d, not created \n", chnId);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE stop chn ON/OFF \n");
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_U8                        chnId            = 0;
    MI_U16                       u16DumpNum       = 0;
    MI_U8                        ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_ChnRes_t *       pstChnInfo       = NULL;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    MI_ISP_DEBUG_BUGON(1231, handle.OnPrintOut == NULL);

    if (argc >= 4)
    {
        chnId = MI_ISP_DEBUG_STRTOUL(argv[1]);
        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo))
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        if (argc != 4)
        {
            ePassId = MI_ISP_DEBUG_STRTOUL(argv[4]);
        }
        if (ePassId != E_MI_ISP_PRE_PASSID)
        {
            handle.OnPrintOut(handle, "argv[2] is %d error[0~2].\n", ePassId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnInfo, ePassId);

        u16DumpNum = MI_ISP_DEBUG_STRTOUL(argv[2]);
        if (u16DumpNum > 0 && u16DumpNum < 0xffff)
        {
            pstPassCommonRes->stPassDbgInfo.u16DumpTaskFileNum = u16DumpNum;
        }
        else
        {
            handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", u16DumpNum);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        if (strlen((char *)argv[3]) >= sizeof(pstPassCommonRes->stPassDbgInfo.s8DumpFilePath))
        {
            handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[3], sizeof(pstPassCommonRes->stPassDbgInfo.s8DumpFilePath));
        }
        else
        {
            strcpy((char *)pstPassCommonRes->stPassDbgInfo.s8DumpFilePath, (char *)argv[3]);
        }

        if (argc > 5)
        {
            pstPassCommonRes->stPassDbgInfo.bOnlyDumpResChange = (MI_U16)MI_ISP_DEBUG_STRTOUL(argv[5]) ? TRUE : FALSE;
            handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", pstPassCommonRes->stPassDbgInfo.bOnlyDumpResChange);
        }

        if (argc > 6)
        {
            pstPassCommonRes->stPassDbgInfo.bDumpPort = (MI_S16)MI_ISP_DEBUG_STRTOUL(argv[6]);
            handle.OnPrintOut(handle, "bDumpPort = %d\n", pstPassCommonRes->stPassDbgInfo.bDumpPort);
        }

        handle.OnPrintOut(handle, "ChanID %d u16DumpTaskFileNum %d filepath %s \r\n", chnId, u16DumpNum,
                          pstPassCommonRes->stPassDbgInfo.s8DumpFilePath);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE DumpTaskFile chnid  num filepath.\n");
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_U8                        chnId            = 0;
    MI_U8                        u8AtomValue      = 0;
    MI_U8                        ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_ChnRes_t *       pstChnInfo       = NULL;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    MI_ISP_DEBUG_BUGON(1332, handle.OnPrintOut == NULL);

    if (argc >= 3)
    {
        chnId = MI_ISP_DEBUG_STRTOUL(argv[1]);
        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo))
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        u8AtomValue = MI_ISP_DEBUG_STRTOUL(argv[2]);
        if (argc != 3)
        {
            ePassId = MI_ISP_DEBUG_STRTOUL(argv[3]);
        }
        if (ePassId != E_MI_ISP_PRE_PASSID)
        {
            handle.OnPrintOut(handle, "argv[2] is %d error[0~2].\n", ePassId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnInfo, ePassId);

        pstPassCommonRes->u8InitAtomValue = u8AtomValue;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_DebugClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_U8                        chnId            = 0;
    MI_U8                        portId           = 0;
    MI_BOOL                      bClearInput      = FALSE;
    MI_BOOL                      bClearOutput     = FALSE;
    MI_BOOL                      bClearDone       = FALSE;
    MI_U8                        ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_ChnRes_t *       pstChnInfo       = NULL;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    MI_ISP_DEBUG_BUGON(1397, handle.OnPrintOut == NULL);

    if (argc >= 6)
    {
        chnId        = MI_ISP_DEBUG_STRTOUL(argv[1]);
        portId       = MI_ISP_DEBUG_STRTOUL(argv[2]);
        bClearInput  = MI_ISP_DEBUG_STRTOUL(argv[3]);
        bClearOutput = MI_ISP_DEBUG_STRTOUL(argv[4]);
        bClearDone   = MI_ISP_DEBUG_STRTOUL(argv[5]);
        if (argc != 6)
        {
            ePassId = MI_ISP_DEBUG_STRTOUL(argv[6]);
        }

        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo) || portId >= E_MI_ISP_OUTPUTPOR_MAXNUM
            || ePassId != E_MI_ISP_PRE_PASSID)
        {
            handle.OnPrintOut(handle, "channelID[%d] passID[%d] is not Supported or not Create.\n", chnId, ePassId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        pstPassCommonRes = &pstChnInfo->stIspPrePassRes.stPassCommonRes;
        pstPassCommonRes->stPassDbgInfo.bClearInputBuffer = bClearInput;
        pstPassCommonRes->stPassDbgInfo.bClearDoneBuffer  = bClearDone;
        mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, chnId, ePassId, portId, bClearOutput);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_DebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret     = MI_SUCCESS;
    MI_ISP_CHANNEL        chnId      = 0;
    MI_U32                u32DbgLv   = 0;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes  = pUsrData;

    MI_ISP_DEBUG_BUGON(1457, handle.OnPrintOut == NULL);

    if (argc >= 3)
    {
        chnId    = MI_ISP_DEBUG_STRTOUL(argv[1]);
        u32DbgLv = MI_ISP_DEBUG_STRTOUL(argv[2]);
        if (MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo))
        {
            pstChnInfo->stIspPrePassRes.stPassCommonRes.stPassDbgInfo.u32Dbglev = u32DbgLv;
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }
        handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %u \r\n", chnId, u32DbgLv);
    }
    else if (argc == 2)
    {
        MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];

        pstDevDbgAttr->u32Dbglev = MI_ISP_DEBUG_STRTOUL(argv[1]);
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", pstDevDbgAttr->u32Dbglev);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "isp set loglevel: chn, loglevel \n");
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_DebugEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret     = MI_SUCCESS;
    MI_U8                 chnId      = 0;
    MI_U8                 portId     = 0;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes  = pUsrData;
    MI_U16                u16Enable  = 0;

    MI_ISP_DEBUG_BUGON(1518, handle.OnPrintOut == NULL);

    if (argc >= 4)
    {
        chnId     = MI_ISP_DEBUG_STRTOUL(argv[1]);
        portId    = MI_ISP_DEBUG_STRTOUL(argv[2]);
        u16Enable = MI_ISP_DEBUG_STRTOUL(argv[3]);

        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo) || portId >= E_MI_ISP_OUTPUTPOR_MAXNUM)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        if (u16Enable == 1)
        {
            MI_ISP_IMPL_EnableOutputPort(pstDevRes->devId, chnId, portId);
        }
        else
        {
            MI_ISP_IMPL_DisableOutputPort(pstDevRes->devId, chnId, portId);
        }
        handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", chnId, portId, u16Enable);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set portenable, channel port bEnable\n");
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_DebugSendOneFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_U8                        chnId            = 0;
    MI_ISP_IMPL_ChnRes_t *       pstChnInfo       = NULL;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_BOOL                      bSendOneFrame    = FALSE;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    MI_ISP_DEBUG_BUGON(1576, handle.OnPrintOut == NULL);

    if (argc >= 3)
    {
        chnId         = MI_ISP_DEBUG_STRTOUL(argv[1]);
        bSendOneFrame = MI_ISP_DEBUG_STRTOUL(argv[2]);

        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo))
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        pstPassCommonRes = &pstChnInfo->stIspPrePassRes.stPassCommonRes;
        pstPassCommonRes->stPassDbgInfo.bSendOneFrame = bSendOneFrame;
        handle.OnPrintOut(handle, "ChanID %d, bSendOneFrame %d \r\n", chnId, bSendOneFrame);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set send oneframe, channel bsend\n");
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_DebugSkipFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret     = MI_SUCCESS;
    MI_U8                 chnId      = 0;
    MI_U8                 u8SkipCnt  = 0;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes  = pUsrData;

    MI_ISP_DEBUG_BUGON(1628, handle.OnPrintOut == NULL);

    if (argc >= 3)
    {
        chnId     = MI_ISP_DEBUG_STRTOUL(argv[1]);
        u8SkipCnt = MI_ISP_DEBUG_STRTOUL(argv[2]);

        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo))
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }
        MI_ISP_IMPL_SkipFrame(pstDevRes->devId, chnId, u8SkipCnt);
        handle.OnPrintOut(handle, "ChanID %d skip Frame %d \r\n", chnId, u8SkipCnt);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "Isp set skipframe, channel skipcnt\n");
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_ProcClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret     = MI_SUCCESS;
    MI_ISP_CHANNEL        chnId      = 0;
    MI_BOOL               bClear     = FALSE;
    MI_U8                 ePassId    = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes  = pUsrData;

    MI_ISP_DEBUG_BUGON(1731, handle.OnPrintOut == NULL);

    if (argc >= 3)
    {
        chnId  = MI_ISP_DEBUG_STRTOUL(argv[1]);
        bClear = MI_ISP_DEBUG_STRTOUL(argv[2]);
        if (argc != 3)
        {
            ePassId = MI_ISP_DEBUG_STRTOUL(argv[3]);
        }

        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo) || ePassId != E_MI_ISP_PRE_PASSID)
        {
            handle.OnPrintOut(handle, "channelID[%d] pass[%d] is not Supported or not Create.\n", chnId, ePassId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }
        pstChnInfo->stIspPrePassRes.stPassCommonRes.stPassDbgInfo.bClearBindQ = bClear;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_ISP_CHANNEL               chnId            = 0;
    MI_ISP_PORT                  portId           = 0;
    MI_U16                       u16FpsTh         = 0;
    MI_U16                       u16FpsFloatTh    = 0;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_ChnRes_t *       pstChnInfo       = NULL;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    MI_ISP_DEBUG_BUGON(1782, handle.OnPrintOut == NULL);

    if (argc >= 5)
    {
        chnId         = MI_ISP_DEBUG_STRTOUL(argv[1]);
        portId        = MI_ISP_DEBUG_STRTOUL(argv[2]);
        u16FpsTh      = MI_ISP_DEBUG_STRTOUL(argv[3]);
        u16FpsFloatTh = MI_ISP_DEBUG_STRTOUL(argv[4]);
        if (argc != 5)
        {
            ePassId = MI_ISP_DEBUG_STRTOUL(argv[5]);
        }

        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo) || portId >= E_MI_ISP_OUTPUTPOR_MAXNUM
            || ePassId != E_MI_ISP_PRE_PASSID)
        {
            handle.OnPrintOut(handle, "channelID[%d] passId[%d] port[%d] is not Supported or not Create.\n", chnId, ePassId, portId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        ePassId          = pstChnInfo->stOutPortRes[portId].ePassId;
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnInfo, ePassId);
        pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.u16FpsTh      = u16FpsTh;
        pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.u16FpsFloatTh = u16FpsFloatTh;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_ISP_CHANNEL               chnId            = 0;
    MI_ISP_PORT                  portId           = 0;
    MI_U32                       u32MinPts        = 0;
    MI_U32                       u32MaxPts        = 0;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_ChnRes_t *       pstChnInfo       = NULL;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    MI_ISP_DEBUG_BUGON(1839, handle.OnPrintOut == NULL);

    if (argc >= 5)
    {
        chnId     = MI_ISP_DEBUG_STRTOUL(argv[1]);
        portId    = MI_ISP_DEBUG_STRTOUL(argv[2]);
        u32MinPts = MI_ISP_DEBUG_STRTOUL(argv[3]);
        u32MaxPts = MI_ISP_DEBUG_STRTOUL(argv[4]);
        if (argc != 5)
        {
            ePassId = MI_ISP_DEBUG_STRTOUL(argv[5]);
        }

        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo) || portId >= E_MI_ISP_OUTPUTPOR_MAXNUM
            || ePassId != E_MI_ISP_PRE_PASSID)
        {
            handle.OnPrintOut(handle, "channelID[%d] passId[%d] port[%d] is not Supported or not Create.\n", chnId, ePassId, portId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        ePassId          = pstChnInfo->stOutPortRes[portId].ePassId;
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnInfo, ePassId);
        pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.u64PtsIntervalMaxUs = u32MaxPts;
        pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.u64PtsIntervalMinUs = u32MinPts;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_DebugSet3DNROnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_ISP_CHANNEL        chnId     = 0;
    MI_U8                 u8Level   = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_ChnParam_t     stChnParam;

    memset(&stChnParam, 0, sizeof(MI_ISP_ChnParam_t));
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    chnId   = MI_ISP_DEBUG_STRTOUL(argv[1]);
    u8Level = MI_ISP_DEBUG_STRTOUL(argv[2]);

    MI_ISP_IMPL_GetChnParam(pstDevRes->devId, chnId, &stChnParam);
    stChnParam.e3DNRLevel = u8Level;

    MI_ISP_IMPL_StopChannel(pstDevRes->devId, chnId);
    MI_ISP_IMPL_SetChnParam(pstDevRes->devId, chnId, &stChnParam);
    MI_ISP_IMPL_StartChannel(pstDevRes->devId, chnId);

    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_DebugResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *         pstDevRes        = pUsrData;
    MI_ISP_DEV                     devId            = pstDevRes->devId;
    MI_ISP_IMPL_ModuleDbglAttr_t * pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_IMPL_ChnRes_t *         pstChnInfo       = NULL;
    MI_ISP_CHANNEL                 chnId            = 0;
    MI_U32                         i                = 0;

    handle.OnPrintOut(handle, "isp dev %d resethw.\n", devId);

    for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
    {
        if (MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo))
        {
            MI_ISP_IMPL_LockChn(pstChnInfo);
            for (i = 0; i < MI_ISP_MAX_PLANE_NUM; i++)
            {
                MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = &pstChnInfo->stSubChnRes[i];

                if (pstSubChnRes->pIspCtx)
                {
                    MHalVpeIspInputClose(pstSubChnRes->pIspCtx);
                    pstSubChnRes->stMhalIspInputCfg.u32Width  = 0;
                    pstSubChnRes->stMhalIspInputCfg.u32Height = 0;
                    pstSubChnRes->bHwReset                    = TRUE;
                }
            }
            MI_ISP_IMPL_UnLockChn(pstChnInfo);
        }
    }

    pstModuleDbgAttr->stDevDbgAttr[devId].u32DevResetCnt++;

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_DebugOutputParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    MI_ISP_DEBUG_BUGON(2027, handle.OnPrintOut == NULL);
    MI_ISP_DEBUG_BUGON(2028, pUsrData == NULL);

    if (argc >= 4)
    {
        MI_ISP_CHANNEL        chnId  = 0;
        MI_ISP_PORT           portId = 0;
        MI_ISP_OutPortParam_t stOutPortParam;

        memset(&stOutPortParam, 0, sizeof(MI_ISP_OutPortParam_t));
        chnId  = MI_ISP_DEBUG_STRTOUL(argv[2]);
        portId = MI_ISP_DEBUG_STRTOUL(argv[3]);

        MI_ISP_IMPL_GetOutputPortParam(pstDevRes->devId, chnId, portId, &stOutPortParam);

        if (strncmp((char *)argv[1], "pixel", 5) == 0 && argc > 4)
        {
            stOutPortParam.ePixelFormat = MI_ISP_DEBUG_STRTOUL(argv[4]);
        }
        else if (strncmp((char *)argv[1], "compress", 8) == 0 && argc > 4)
        {
            stOutPortParam.eCompressMode = MI_ISP_DEBUG_STRTOUL(argv[4]);
        }
        else if (strncmp((char *)argv[1], "crop", 4) == 0 && argc > 7)
        {
            stOutPortParam.stCropRect.u16X      = MI_ISP_DEBUG_STRTOUL(argv[4]);
            stOutPortParam.stCropRect.u16Y      = MI_ISP_DEBUG_STRTOUL(argv[5]);
            stOutPortParam.stCropRect.u16Width  = MI_ISP_DEBUG_STRTOUL(argv[6]);
            stOutPortParam.stCropRect.u16Height = MI_ISP_DEBUG_STRTOUL(argv[7]);
        }
        else if (strncmp((char *)argv[1], "all", 3) == 0 && argc > 9)
        {
            stOutPortParam.ePixelFormat         = MI_ISP_DEBUG_STRTOUL(argv[4]);
            stOutPortParam.eCompressMode        = MI_ISP_DEBUG_STRTOUL(argv[5]);
            stOutPortParam.stCropRect.u16X      = MI_ISP_DEBUG_STRTOUL(argv[6]);
            stOutPortParam.stCropRect.u16Y      = MI_ISP_DEBUG_STRTOUL(argv[7]);
            stOutPortParam.stCropRect.u16Width  = MI_ISP_DEBUG_STRTOUL(argv[8]);
            stOutPortParam.stCropRect.u16Height = MI_ISP_DEBUG_STRTOUL(argv[9]);
        }
        else
        {
            handle.OnPrintOut(handle, "cmd count: %d,function cmd : %s,unsupprot,only support pixel/compress/crop/all.\n", argc, argv[1]);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        MI_ISP_IMPL_DisableOutputPort(pstDevRes->devId, chnId, portId);
        MI_ISP_IMPL_SetOutputPortParam(pstDevRes->devId, chnId, portId, &stOutPortParam);
        MI_ISP_IMPL_EnableOutputPort(pstDevRes->devId, chnId, portId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d,need count: %d.\n", argc, 3);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_ProcSetOutputCRCEn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_ISP_CHANNEL               chnId            = 0;
    MI_ISP_PORT                  portId           = E_MI_ISP_OUTPUTPORT1;
    MI_ISP_IMPL_ChnRes_t *       pstChnInfo       = NULL;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    MI_ISP_DEBUG_BUGON(2113, handle.OnPrintOut == NULL);
    MI_ISP_DEBUG_BUGON(2114, pUsrData == NULL);

    if (argc >= 3)
    {
        chnId = MI_ISP_DEBUG_STRTOUL(argv[1]);
        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo))
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        MI_ISP_TRANS_FuncToPassId(0x200, pstChnInfo, &ePassId);
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnInfo, ePassId);
        pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.bCrcCheck = MI_ISP_DEBUG_STRTOUL(argv[2]);
        handle.OnPrintOut(handle, "set chn %d,port %d,crcmode %d\n", chnId, portId,
                          pstPassCommonRes->stOutputPortRes[portId].stPortDebugInfo.bCrcCheck);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_DebugDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_ISP_DEBUG_BUGON(2162, handle.OnPrintOut == NULL);

    if (argc >= 3)
    {
        MI_U8                 chnId      = 0;
        MI_BOOL               bEnable    = FALSE;
        MI_U32                i          = 0;
        MI_ISP_IMPL_ChnRes_t *pstChnInfo = NULL;
        MI_ISP_IMPL_DevRes_t *pstDevRes  = pUsrData;

        chnId   = MI_ISP_DEBUG_STRTOUL(argv[1]);
        bEnable = MI_ISP_DEBUG_STRTOUL(argv[2]);
        if (!MI_ISP_DEBUG_CHN_VALID(pstDevRes, chnId, pstChnInfo))
        {
            handle.OnPrintOut(handle, "dev[%d],channelID[%d] is not Supported or not Create.\n", pstDevRes->devId, chnId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }

        for (i = 0; i < MI_ISP_MAX_PLANE_NUM; i++)
        {
            MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = &pstChnInfo->stSubChnRes[i];

            if (pstSubChnRes->pIspCtx)
            {
                MHalVpeIspDatagenConfig_t stDatagenCfg = {0};

                stDatagenCfg.bEnable   = bEnable;
                stDatagenCfg.u32DevId  = pstDevRes->devId;
                stDatagenCfg.u32Channel = pstSubChnRes->u32SubChnId;
                stDatagenCfg.u32Width  = pstSubChnRes->stMhalIspInputCfg.u32Width;
                stDatagenCfg.u32Height = pstSubChnRes->stMhalIspInputCfg.u32Height;
                stDatagenCfg.ePixelFmt = pstSubChnRes->stMhalIspInputCfg.ePixelFormat;
                MHalVpeIspDatagenConfig(pstSubChnRes->pIspCtx, &stDatagenCfg);
            }
        }
        handle.OnPrintOut(handle, "Dev %d ChanID %d DataGen Set %d \r\n", pstDevRes->devId, chnId, bEnable);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_SetCmdqTimeOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                        s32Ret           = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *        pstDevRes        = pUsrData;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_DEV                    devId            = pstDevRes->devId;

    MI_ISP_DEBUG_BUGON(2232, handle.OnPrintOut == NULL);
    MI_ISP_DEBUG_BUGON(2233, pUsrData == NULL);

    if (argc >= 5)
    {
        if (devId < MI_ISP_MAX_DEVICE_NUM && g_stIspModRes.stDevRes[devId].bCreate == TRUE)
        {
            MI_ISP_IMPL_CallusermodeCfg_t *pstCfg = &pstModuleDbgAttr->stDevDbgAttr[devId].stCmdqTimeoutDbgCfg[0];

            pstCfg->bEnable = MI_ISP_DEBUG_STRTOUL(argv[1]);
            CamOsSnprintf(pstCfg->s8KeyWord, sizeof(pstCfg->s8KeyWord), "%s", argv[2]);
            CamOsSnprintf(pstCfg->s8CmdLine, sizeof(pstCfg->s8CmdLine), "%s", argv[3]);
            CamOsSnprintf(pstCfg->s8DumpInfoPath, sizeof(pstCfg->s8DumpInfoPath), "%s", argv[4]);
            handle.OnPrintOut(handle, "dev[%d] cmdqtimeout debug enable %d, cmd([%s]\t[%s]\t[%s]). \n", pstCfg->bEnable,
                              pstDevRes->devId, pstCfg->s8KeyWord, pstCfg->s8CmdLine, pstCfg->s8DumpInfoPath, pstCfg->bEnable);
        }
        else
        {
            handle.OnPrintOut(handle, "devID[%d] is not Supported or not Create.\n", devId);
            s32Ret = MI_ERR_ISP_NOT_SUPPORT;
            goto EXIT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_SetMiuBw(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret   = MI_SUCCESS;
    MI_U16 u16Level = 0;

    MI_ISP_DEBUG_BUGON(2281, handle.OnPrintOut == NULL);

    if (argc >= 2)
    {
        u16Level = MI_ISP_DEBUG_STRTOUL(argv[1]);
        MDrv_MIU_SetBW(u16Level);
        handle.OnPrintOut(handle, "setbw %d \n", u16Level);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d. [setbw] [level]\n", argc);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_DEBUG_DebugSetChnParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_ISP_CHANNEL        chnId     = 0;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_ChnParam_t     stChnParam;

    memset(&stChnParam, 0, sizeof(MI_ISP_ChnParam_t));

    if (argc >= 8)
    {
        chnId                 = MI_ISP_DEBUG_STRTOUL(argv[1]);
        stChnParam.e3DNRLevel = MI_ISP_DEBUG_STRTOUL(argv[2]);
        stChnParam.eHDRType   = MI_ISP_DEBUG_STRTOUL(argv[3]);
        stChnParam.eRot       = MI_ISP_DEBUG_STRTOUL(argv[4]);
        stChnParam.bMirror    = MI_ISP_DEBUG_STRTOUL(argv[5]);
        stChnParam.bFlip      = MI_ISP_DEBUG_STRTOUL(argv[6]);
        stChnParam.bY2bEnable = MI_ISP_DEBUG_STRTOUL(argv[7]);
        handle.OnPrintOut(handle, "chn %d, 3dnrlevel %d, hdr %d, rot %d, bmirror %d, bflip %d, by2bEn %d \n", chnId,
                          stChnParam.e3DNRLevel, stChnParam.eHDRType, stChnParam.eRot, stChnParam.bMirror, stChnParam.bFlip,
                          stChnParam.bY2bEnable);

        MI_ISP_IMPL_StopChannel(pstDevRes->devId, chnId);
        MI_ISP_IMPL_SetChnParam(pstDevRes->devId, chnId, &stChnParam);
        MI_ISP_IMPL_StartChannel(pstDevRes->devId, chnId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d. [chnparam] [chnid 3dnrlevel hdr rot mirror flip y2bEn]\n", argc);
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        goto EXIT;
    }

EXIT:
    return s32Ret;
}

static MI_ModuleDev_Proc_DbgFsCmd_t g_astIspDbgFsCmds[] = {
    {"stopchnl", MI_ISP_DEBUG_DebugStopChnl},
    {"dumptaskfile", MI_ISP_DEBUG_DumpTaskFile},
    {"setatom", MI_ISP_DEBUG_SetInitAtom},
    {"clearbuf", MI_ISP_DEBUG_DebugClearBuf},
    {"debuglv", MI_ISP_DEBUG_DebugLv},
    {"skipframe", MI_ISP_DEBUG_DebugSkipFrame},
    {"clearbindq", MI_ISP_DEBUG_ProcClearBindQ},
    {"fpsth", MI_ISP_DEBUG_ProcSetFpsThreshold},
    {"ptsth", MI_ISP_DEBUG_ProcSetPtsThreshold},
    {"enableport", MI_ISP_DEBUG_DebugEnablePort},
    {"sendoneframe", MI_ISP_DEBUG_DebugSendOneFrame},
    {"dnrlevel", MI_ISP_DEBUG_DebugSet3DNROnOff},
    {"resethw", MI_ISP_DEBUG_DebugResetDev},
    {"outputparam", MI_ISP_DEBUG_DebugOutputParam},
    {"crcmode", MI_ISP_DEBUG_ProcSetOutputCRCEn},
    {"datagen", MI_ISP_DEBUG_DebugDataGen},
    {"cmdqtimeout", MI_ISP_DEBUG_SetCmdqTimeOutInfo},
    {"chnparam", MI_ISP_DEBUG_DebugSetChnParam},
};

MI_S32 MI_ISP_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i = 0;

    for (i = 0; i < sizeof(g_astIspDbgFsCmds) / sizeof(g_astIspDbgFsCmds[0]); i++)
    {
        if (g_astIspDbgFsCmds[i].fpExecCmd && strcmp((char *)argv[0], g_astIspDbgFsCmds[i].pu8Cmd) == 0)
        {
            g_astIspDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
        }
    }

    return MI_SUCCESS;
}

#endif
