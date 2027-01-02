#ifdef MI_ISP_IMPL_C

static CAM_OS_LIST_HEAD(gDumpTaskList);


static void _MI_ISP_DEBUG_GetBufCnt(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    s64 lVar1;
    u32 uVar2;
    int iVar3;
    int iVar4;
    MI_U64 *pMVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    int v3;
    MI_BOOL bVar9;
    s64 lVar10;
    u64 uVar11;
    MI_SYS_BufInfo_t **local_48;
    CamOsTimespec_t stTime1;

    pMVar5 = &pstPassCommonRes->stOutputPortRes[0].stPortDebugInfo.u64FinishOutputBufferCnt;
    v3 = 0;
    local_48 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        if (*local_48 != NULL)
        {
            iVar3 = (u32)*pMVar5 + 1;
            iVar4 = *(int *)((int)pMVar5 + 4) + (u32)(0xfffffffe < (u32)*pMVar5);
            *(int *)pMVar5 = iVar3;
            *(int *)((int)pMVar5 + 4) = iVar4;
            if (iVar4 == 0 && iVar3 == 1)
                g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(0x62,"Isp_FirstFrameDone");
            *(MI_U32 *)(pMVar5 + 1) = *(MI_U32 *)(pMVar5 + 1) + 1;
            CamOsGetMonotonicTime(&stTime1);
            lVar1 = (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000 + (int)((u64)(u32)stTime1.nSec * 1000000 >> 0x20)) << 32) | (u32)((int)((u64)(u32)stTime1.nSec * 1000000)));
            lVar10 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
            pMVar5[3] = lVar10 + lVar1;
            uVar11 = CamOsJiffiesDiff(pMVar5[2],lVar10 + lVar1);
            iVar3 = (int)(uVar11 >> 0x20);
            bVar9 = iVar3 == 0;
            if (iVar3 == 0)
                bVar9 = (u32)uVar11 < 0xf4241;
            if (!bVar9)
            {
                uVar2 = (u32)pMVar5[3];
                uVar6 = *(MI_U32 *)(pMVar5 + 1) * 1000000;
                uVar7 = uVar2 - (u32)pMVar5[2];
                iVar3 = (*(int *)((int)pMVar5 + 0x1c) - *(int *)((int)pMVar5 + 0x14)) - (u32)(uVar2 < (u32)pMVar5[2]);
                *(u32 *)(pMVar5 + 2) = uVar2;
                *(int *)((int)pMVar5 + 0x14) = *(int *)((int)pMVar5 + 0x1c);
                uVar11 = ((u64)((u64)uVar6) / (u64)((((u64)(u32)(iVar3) << 32) | (u32)(uVar7))));
                uVar8 = (u32)(u16)uVar11;
                *(u16 *)(pMVar5 + 4) = (u16)uVar11;
                uVar2 = (u32)((u64)uVar8 * (u64)uVar7);
                lVar1 = (u64)(uVar6 - uVar2) * 100;
                uVar11 = ((u64)((((u64)(u32)((-(u32)(uVar6 < uVar2) - (uVar8 * iVar3 + (int)((u64)uVar8 * (u64)uVar7 >> 0x20))) * 100 + (int)((u64)lVar1 >> 0x20)) << 32) | (u32)((int)lVar1))) / (u64)((((u64)(u32)(iVar3) << 32) | (u32)(uVar7))));
                *(MI_U32 *)(pMVar5 + 1) = 0;
                *(u16 *)((int)pMVar5 + 0x22) = (u16)uVar11;
                if (uVar8 * 1000 + (u32)(u16)uVar11 < (u32)*(MI_U16 *)((int)pMVar5 + 0x24) * 1000 + (u32)*(MI_U16 *)((int)pMVar5 + 0x26))
                    DBG_WRN(120, "chn%d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", (u32)pstOutputTask->u16ChnId, v3, (u32)*(u16 *)(pMVar5 + 4), (u32)*(MI_U16 *)((int)pMVar5 + 0x22), (u32)*(MI_U16 *)((int)pMVar5 + 0x24), (u32)*(MI_U16 *)((int)pMVar5 + 0x26));
            }
        }
        v3 = v3 + 1;
        pMVar5 = pMVar5 + 0x98;
        local_48 = local_48 + 1;
    } while (v3 != 3);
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

static void _MI_ISP_DEBUG_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len)
{
    CamFsFd tFd;

    if (CamFsOpen(&tFd, (const char *)pu8Name, CAM_FS_O_RDWR | CAM_FS_O_CREAT, 0777) != CAM_FS_OK)
    {
        DBG_ERR(55, "Open %s Faild\n", pu8Name);
        return;
    }

    CamFsSeek(tFd, 0, CAM_FS_SEEK_SET);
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
                    _MI_ISP_DEBUG_WriteFile(pstDumpTask->FileName, pBuffer, pstDumpTask->u32BufSize);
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
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 0x1d8, "bClearBindQ %d Drop input\n", pstPassDbg->bClearBindQ);
        *pePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    }

    MI_ISP_GET_TIME_US(pstPassDbg->stPrePareFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 0x1de, "Prepare CostTime %llu, Isr->Prepare time %llu \n",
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
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 0x1f3, "drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }

    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 0x1f6, "pass %d flow \n", pstPassCommonRes->ePassId);
    if (pstInputTask->pastInputPortBufInfo[0])
    {
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 4, 0x1fc, "[ISP Input PTS] DevId = %d, ChnId=%d, PortId = %d, PTS = %llu \n", pstDevRes->devId,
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
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 0x21b, "drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 0x21e, "pass %d flow \n", pstPassCommonRes->ePassId);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_EnqueTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                              mi_sys_TaskStatus_e *peTaskStatus)
{
    MI_ISP_IMPL_ModuleRes_t *  pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t * pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg    = &pstPassCommonRes->stPassDbgInfo;

    MI_ISP_GET_TIME_US(pstPassDbg->stEnqueFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 0x234, "enque CostTime %llu, Prepare->Enque time %llu \n",
               MI_ISP_TIME_DIFF(pstPassDbg->stEnqueFuncDbg.u64DoneTime, pstPassDbg->stEnqueFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstPassDbg->stEnqueFuncDbg.u64EnterTime, pstPassDbg->stPrePareFuncDbg.u64DoneTime));

    if (*peTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDbg->u64DropTaskCnt++;
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 0x23c, "drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 0x23f, "pass %d flow \n", pstPassCommonRes->ePassId);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_DEBUG_BarrierInputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ModuleRes_t *  pstModuAttr   = &g_stIspModRes;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &pstModuAttr->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbg    = &pstPassCommonRes->stPassDbgInfo;

    MI_ISP_GET_TIME_US(pstPassDbg->stBarierFuncDbg.u64DoneTime);
    MI_ISP_DBG(pstPassDbg->u32Dbglev, 0x10, 0x253, "Barrier CostTime %llu, Enque->Barrier time %llu \n",
               MI_ISP_TIME_DIFF(pstPassDbg->stBarierFuncDbg.u64DoneTime, pstPassDbg->stBarierFuncDbg.u64EnterTime),
               MI_ISP_TIME_DIFF(pstPassDbg->stBarierFuncDbg.u64EnterTime, pstPassDbg->stEnqueFuncDbg.u64DoneTime));

    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 0x258, "pass %d flow \n", pstPassCommonRes->ePassId);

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
    if ((pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == 1) && (pstPassCommonRes->stPassDbgInfo.u16DumpTaskFileNum != 0))
        _MI_ISP_DEBUG_WriteInTaskFile(pstPassCommonRes,pstInputTask);
    return 0;
}

MI_S32 MI_ISP_DEBUG_DequeOutputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    u16 uVar1;
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar2;
    u32 uVar3;
    int iVar4;
    u32 uVar5;
    MI_ISP_DEV MVar6;
    int iVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    u32 uVar11;
    u32 uVar12;
    int iVar13;
    MI_U64 *pMVar14;
    int iVar15;
    MI_SYS_BufInfo_t **ppMVar16;
    u32 uVar17;
    MI_SYS_BufInfo_t *pMVar18;
    MI_BOOL bVar19;
    s64 lVar20;
    CamOsTimespec_t stTime1;

    pMVar2 = g_stIspModRes.pstModuleDbgAttr;
    MVar6 = pstDevRes->devId;
    iVar4 = CamOsAtomicRead(&pstPassCommonRes->stAtomTask);
    if (iVar4 == 0)
        pstPassCommonRes->stPassDbgInfo.u32Atom0Cnt = pstPassCommonRes->stPassDbgInfo.u32Atom0Cnt + 1;
    pMVar14 = &pstPassCommonRes->stOutputPortRes[0].stPortDebugInfo.u64LastPts;
    iVar4 = 0;
    ppMVar16 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        pMVar18 = *ppMVar16;
        if (pMVar18 != NULL)
        {
            iVar15 = (int)pMVar18->u64Pts;
            iVar7 = *(int *)((int)&pMVar18->u64Pts + 4);
            if (iVar7 == -1 && iVar15 == -1)
            {
                uVar8 = *(u32 *)((int)&pstDevRes->stIspIsrAttr.u64FrameDoneTime + 4);
                *(int *)&pMVar18->u64Pts = (int)pstDevRes->stIspIsrAttr.u64FrameDoneTime;
                *(u32 *)((int)&pMVar18->u64Pts + 4) = uVar8;
            }
            else
            {
                if (iVar7 != 0 || iVar15 != -2)
                    goto LAB_60005dfa;
                uVar8 = *(u32 *)((int)&pstDevRes->stIspIsrAttr.u64LastFrameDoneTime + 4);
                *(int *)&pMVar18->u64Pts = (int)pstDevRes->stIspIsrAttr.u64LastFrameDoneTime;
                *(u32 *)((int)&pMVar18->u64Pts + 4) = uVar8;
                uVar8 = *(u32 *)((int)&pstDevRes->stIspIsrAttr.u64FrameDoneTime + 4);
                *(int *)&pstDevRes->stIspIsrAttr.u64LastFrameDoneTime = (int)pstDevRes->stIspIsrAttr.u64FrameDoneTime;
                *(u32 *)((int)&pstDevRes->stIspIsrAttr.u64LastFrameDoneTime + 4) = uVar8;
            }
            uVar10 = (u32)(*ppMVar16)->u64Pts;
            uVar9 = uVar10 - (u32)*pMVar14;
            uVar10 = (*(int *)((int)&(*ppMVar16)->u64Pts + 4) - *(int *)((int)pMVar14 + 4)) - (u32)(uVar10 < (u32)*pMVar14);
            uVar11 = *(u32 *)((int)pMVar14 + 0xc);
            if ((u32)pMVar14[1] == 0 && uVar11 == 0)
            {
            LAB_60005d92:
                bVar19 = *(u32 *)((int)pMVar14 + 0x14) <= uVar10;
                if (uVar10 == *(u32 *)((int)pMVar14 + 0x14))
                    bVar19 = (u32)pMVar14[2] <= uVar9;
                if (!bVar19)
                    goto LAB_60005da2;
            }
            else
            {
                bVar19 = uVar10 <= uVar11;
                if (uVar11 == uVar10)
                    bVar19 = uVar9 <= (u32)pMVar14[1];
                if (bVar19)
                    goto LAB_60005d92;
            LAB_60005da2:
                DBG_WRN(724, "Dev %d ePassId %d chn%d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n", pstDevRes->devId, (u32)pstOutputTask->u16ChnId, pstPassCommonRes->ePassId, iVar4, pMVar14[1], pMVar14[2], (((u64)(u32)(uVar10) << 32) | (u32)(uVar9)));
            }
            uVar8 = *(u32 *)((int)&(*ppMVar16)->u64Pts + 4);
            *(int *)pMVar14 = (int)(*ppMVar16)->u64Pts;
            *(u32 *)((int)pMVar14 + 4) = uVar8;
        }
    LAB_60005dfa:
        iVar4 = iVar4 + 1;
        pMVar14 = pMVar14 + 0x98;
        ppMVar16 = ppMVar16 + 1;
        if (iVar4 == 3)
        {
            iVar4 = 0;
            ppMVar16 = pstOutputTask->pastOutputPortBufInfo;
            do
            {
                if (*ppMVar16 != NULL)
                {
                    CamOsGetMonotonicTime(&stTime1);
                    uVar3 = *(u32 *)((char *)&stTime1.nNanoSec + 4);
                    uVar8 = (u32)stTime1.nNanoSec;
                    iVar15 = *(u32 *)((char *)&stTime1.nSec + 4);
                    uVar10 = (u32)stTime1.nSec;
                    if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1d) < 0)
                        ISP_DBG_PRINT("[%s]:[%d][ISP Output PTS] DevId = %d, ChnId=%d, PortId = %d, PTS = %llu \n", __FUNCTION__, 0x2e1, pstDevRes->devId, (u32)pstOutputTask->u16ChnId, iVar4, (*ppMVar16)->u64Pts);
                    if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x18) < 0)
                    {
                        uVar1 = pstOutputTask->u16ChnId;
                        pMVar18 = *ppMVar16;
                        if (pMVar18->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
                        {
                            uVar5 = (u32) pMVar18->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0];
                            uVar12 = *(u32 *) ((int)pMVar18->stFrameDataMultiPlane.stSubPlanes[0].phyAddr + 4);
                        }
                        else
                        {
                            uVar5 = (u32) pMVar18->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[1];
                            uVar12 = *(u32 *) ((int)pMVar18->stFrameDataMultiPlane.stSubPlanes[0].phyAddr + 0xc );
                        }
                        lVar20 = ((s64)((((u64)(u32)(uVar3) << 32) | (u32)(uVar8))) / (s64)(1000));
                        ISP_DBG_PRINT("[%s]:[%d]isp devid %d, chnid %d, port%d dequeue time %llu, phyaddr %llu\n", __FUNCTION__, 0x2e5, pstDevRes->devId, (u32)uVar1, iVar4, lVar20 + (((u64)(u32)(iVar15 * 1000000 + (int)((u64)uVar10 * 1000000 >> 0x20)) << 32) | (u32)((int)((u64)uVar10 * 1000000))), (((u64)(u32)(uVar12) << 32) | (u32)(uVar5)));
                    }
                }
                iVar4 = iVar4 + 1;
                ppMVar16 = ppMVar16 + 1;
            } while (iVar4 != 3);
            _MI_ISP_DEBUG_GetBufCnt(pstPassCommonRes,pstOutputTask);
            CamOsGetMonotonicTime(&stTime1);
            lVar20 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
            pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg.u64DoneTime = lVar20 + (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000 + (int)((u64)(u32)stTime1.nSec * 1000000 >> 0x20)) << 32) | (u32)((int)((u64)(u32)stTime1.nSec * 1000000)));
            if ((int)(pMVar2->stDevDbgAttr[MVar6].u32Dbglev << 0x1e) < 0)
            {
                ISP_DBG_PRINT("[%s]:[%d]pass %d flow \n", __FUNCTION__, 0x2f2, pstPassCommonRes->ePassId);
            }
            if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1b) < 0)
            {
                uVar10 = (u32)pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg.u64DoneTime;
                uVar9 = *(u32 *)((int)&pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg.u64DoneTime + 4);
                uVar11 = (u32)pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg.u64EnterTime;
                uVar17 = *(u32 *)((int)&pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg.u64EnterTime + 4);
                bVar19 = uVar9 <= uVar17;
                if (uVar17 == uVar9)
                    bVar19 = uVar10 <= uVar11;
                if (bVar19)
                {
                    iVar15 = uVar11 - uVar10;
                    iVar4 = (uVar17 - uVar9) - (u32)(uVar11 < uVar10);
                }
                else
                {
                    iVar15 = uVar10 - uVar11;
                    iVar4 = (uVar9 - uVar17) - (u32)(uVar10 < uVar11);
                }
                uVar10 = (u32)pstPassCommonRes->stPassDbgInfo.stBarierFuncDbg.u64DoneTime;
                uVar9 = *(u32 *)((int)&pstPassCommonRes->stPassDbgInfo.stBarierFuncDbg.u64DoneTime + 4);
                bVar19 = uVar17 <= uVar9;
                if (uVar9 == uVar17)
                    bVar19 = uVar11 <= uVar10;
                if (bVar19)
                {
                    iVar7 = uVar10 - uVar11;
                    iVar13 = (uVar9 - uVar17) - (u32)(uVar10 < uVar11);
                }
                else
                {
                    iVar7 = uVar11 - uVar10;
                    iVar13 = (uVar17 - uVar9) - (u32)(uVar11 < uVar10);
                }
                ISP_DBG_PRINT("[%s]:[%d]deque output CostTime %llu, Barrier->Deque time %llu \n", __FUNCTION__, 0x2f4, (((u64)(u32)(iVar4) << 32) | (u32)(iVar15)), (((u64)(u32)(iVar13) << 32) | (u32)(iVar7)));
            }
            return 0;
        }
    } while ( 1 );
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
            s8TempCmdLine[CamOsStrlen(s8TempCmdLine) + 1] = 0;
            s8TempKeyword[CamOsStrlen(s8TempKeyword) + 1] = 0;
            MI_ISP_KMSG("[%s][%d] Dev %d, cmdindex%d[%s %s %s], dump info... \n", __FUNCTION__, 793, pstDevRes->devId, u8CmdIndex,
                     argv[0], argv[1], argv[2]);
            s32Ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_EXEC);
            MI_ISP_KMSG("[%s][%d] Dev %d, cmdindex%d[%s %s %s], result %d, dump end \n", __FUNCTION__, 798, pstDevRes->devId, u8CmdIndex,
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
    MI_ISP_IMPL_BuffInfo_t *     pstBuffInfo      = NULL;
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
    pstBuffInfo = CamOsMemAlloc(sizeof(MI_ISP_IMPL_BuffInfo_t));

    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        pstPortDebugInfo = &pstPassCommonRes->stOutputPortRes[u32PortId].stPortDebugInfo;
        if (pstChnTask->pastOutputPortBufInfo[u32PortId]
            && (pstPassCommonRes->stPassDbgInfo.bDumpPort == 0xff || u32PortId == pstPassCommonRes->stPassDbgInfo.bDumpPort))
        {
            CamOsMemset(pstBuffInfo, 0, sizeof(MI_ISP_IMPL_BuffInfo_t));
            MI_ISP_TRANS_FrameInfo(pstChnRes, pstChnTask->pastOutputPortBufInfo[u32PortId], pstBuffInfo);
            for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
            {
                pstPlaneBuffInfo = &pstBuffInfo->stPlaneBuffInfo[u32PlaneIndex];
                u32Height        = pstBuffInfo->stBufferRect.u16Height;
                if (pstBuffInfo->ePhylayoutType == RINGBUF_FRAME_DATA)
                {
                    u32Height = pstPlaneBuffInfo->u16RingBufRealTotalHeight;
                }
                if (pstBuffInfo->ePhylayoutType != REALTIME_FRAME_DATA && pstPlaneBuffInfo->phyAddr[0]
                    && (!pstPassCommonRes->stPassDbgInfo.bOnlyDumpResChange
                        || pstPortDebugInfo->u16DumpLastW != pstBuffInfo->stBufferRect.u16Width || pstPortDebugInfo->u16DumpLastH != u32Height))
                {
                    pstDumpTask                    = CamOsMemAlloc(sizeof(MI_ISP_IMPL_DumpTaskList_t));
                    pstPortDebugInfo->u16DumpLastW = pstBuffInfo->stBufferRect.u16Width;
                    pstPortDebugInfo->u16DumpLastH = u32Height;
                    if (!pstDumpTask)
                    {
                        DBG_ERR(0x126, "alloc tasklist fail \n");
                        goto EXIT;
                    }
                    CamOsMemset(pstDumpTask, 0, sizeof(MI_ISP_IMPL_DumpTaskList_t));
                    CamOsSprintf((char *)pstDumpTask->FileName, "%s/isp_pass%d_outport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv",
                                 pstPassCommonRes->stPassDbgInfo.s8DumpFilePath, pstPassCommonRes->ePassId, u32PortId, u32PlaneIndex,
                                 pstPlaneBuffInfo->u32Stride[0], pstBuffInfo->stBufferRect.u16Height, pstPlaneBuffInfo->ePixelFormat,
                                 pstChnTask->u16TaskFence, u64Ts);
                    pstDumpTask->u32BufSize = pstPlaneBuffInfo->u32BufSize;
                    if (MI_ISP_IMPL_MiSysAlloc(pstPassCommonRes->devId, (MS_U8 *)"mi_isp_dumptaskbuffer", pstDumpTask->u32BufSize,
                                               &pstDumpTask->phyBuffAddr)
                        != MI_SUCCESS)
                    {
                        DBG_ERR(0x136, "alloc taskfile mma fail \n");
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
    if (pstBuffInfo != NULL)
        CamOsMemRelease(pstBuffInfo);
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
        MI_ISP_DBG(pstPassDbg->u32Dbglev, 2, 0x29f, "Drop task cnt %llu \n", pstPassDbg->u64DropTaskCnt);
    }

    return MI_SUCCESS;
}

#endif
