extern MI_ISP_IMPL_ModuleRes_t g_stIspModRes;

MI_S32 MI_ISP_DEBUG_CheckOutputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
MI_S32 MI_ISP_DEBUG_DequeOutputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
void * MI_ISP_DEBUG_DumpTaskThread(void *param);
MS_S32 MI_ISP_IMPL_MiSysAlloc(MS_U32 devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
MS_S32 MI_ISP_IMPL_MiSysFree(MS_U32 devId, MS_PHYADDR phyAddr);
void * MI_ISP_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
void MI_ISP_IMPL_MiSysUnMap(void *pVirtAddr);
static void _MI_ISP_DEBUG_WriteInTaskFile(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask);

static struct CamOsListHead_t gDumpTaskList = {.pNext = &gDumpTaskList, .pPrev = &gDumpTaskList};
static const char *const g_apDataPreName[] = {"8BPP", "10BPP", "12BPP", "14BPP", "16BPP", "MAX"};
static const char *const g_apBayerIdName[] = {"RG", "GR", "BG", "GB", "R0", "G0", "B0", "G1", "G2", "I0", "G3", "I1"};

static MI_S32 _MI_ISP_DEBUG_GetExtInfo(ISP_ChnData_t *pChnData, MI_SYS_PixelFormat_e ePixel, MI_ISP_IMPL_ExtInfo_t *pstExtInfo)
{
    CusAEInfo_t *ptCusAeInfo = ISP_SYS_MemAlloc(sizeof(CusAEInfo_t));
    CusAWBInfo_t *ptCusAwbInfo = ISP_SYS_MemAlloc(sizeof(CusAWBInfo_t));
    int ret = 0;
    MI_SYS_DataPrecision_e eDataPre = (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / 12;
    MI_SYS_BayerId_e eBayerId = (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % 12;

    if (ptCusAeInfo == NULL || ptCusAwbInfo == NULL)
    {
        ISP_SYS_MemRelease(&ptCusAeInfo);
        ISP_SYS_MemRelease(&ptCusAwbInfo);
        return MI_ERR_ISP_NOMEM;
    }
    CamOsSprintf(pstExtInfo->sDataPre, "%s", eDataPre <= E_MI_SYS_DATA_PRECISION_MAX ? g_apDataPreName[eDataPre] : "ERROR");
    CamOsSprintf(pstExtInfo->sBayerId, "%s", g_apBayerIdName[eBayerId]);
    CamOsMemset(ptCusAeInfo, 0, sizeof(CusAEInfo_t));
    CamOsMemset(ptCusAwbInfo, 0, sizeof(CusAWBInfo_t));
    DRV_ISP_Cus3aGetAeStatus(pChnData, ptCusAeInfo);
    DRV_ISP_Cus3aGetAwbStatus(pChnData, ptCusAwbInfo);
    pstExtInfo->Shutter = ptCusAeInfo->Shutter[0];
    pstExtInfo->SensorGain = ptCusAeInfo->SensorGain[0];
    pstExtInfo->IspGain = ptCusAeInfo->IspGain[0];
    pstExtInfo->CurRGain = ptCusAwbInfo->CurRGain;
    pstExtInfo->CurGGain = ptCusAwbInfo->CurGGain;
    pstExtInfo->CurBGain = ptCusAwbInfo->CurBGain;
    ISP_SYS_MemRelease(&ptCusAeInfo);
    ISP_SYS_MemRelease(&ptCusAwbInfo);
    if (pChnData->hdrData.type == E_ISP_HDR_TYPE_OFF)
    {
        MI_ISP_IQ_DobcType_t *pstDObcType = ISP_SYS_MemAlloc(sizeof(MI_ISP_IQ_DobcType_t));

        if (pstDObcType == NULL)
        {
            return MI_ERR_ISP_NOMEM;
        }
        CamOsMemset(pstDObcType, 0, sizeof(MI_ISP_IQ_DobcType_t));
        ret = DRV_ISP_ApiGet(pChnData->dev, pChnData->chn, 0x1047, sizeof(MI_ISP_IQ_DobcType_t), (ISP_ApiData_u *)pstDObcType);
        if (pstDObcType->bEnable)
        {
            if (pstDObcType->enOpType == E_SS_IQ_OP_TYP_MANUAL)
            {
                pstExtInfo->u16ValR = pstDObcType->stManual.stParaAPI.u16ValR;
                pstExtInfo->u16ValGr = pstDObcType->stManual.stParaAPI.u16ValGr;
                pstExtInfo->u16ValGb = pstDObcType->stManual.stParaAPI.u16ValGb;
                pstExtInfo->u16ValB = pstDObcType->stManual.stParaAPI.u16ValB;
            }
            else if (pstDObcType->enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                MI_ISP_IQ_Index_e eISOInd = E_SS_IQ_INDEX_MAX;

                ret = DRV_ISP_ApiGet(pChnData->dev, pChnData->chn, 0x2802, sizeof(MI_ISP_IQ_Index_e), (ISP_ApiData_u *)&eISOInd);
                pstExtInfo->u16ValR = pstDObcType->stAuto.stParaAPI[eISOInd].u16ValR;
                pstExtInfo->u16ValGr = pstDObcType->stAuto.stParaAPI[eISOInd].u16ValGr;
                pstExtInfo->u16ValGb = pstDObcType->stAuto.stParaAPI[eISOInd].u16ValGb;
                pstExtInfo->u16ValB = pstDObcType->stAuto.stParaAPI[eISOInd].u16ValB;
            }
        }
        ISP_SYS_MemRelease(&pstDObcType);
    }
    else
    {
        MI_ISP_IQ_ObcType_t *pstObcType = ISP_SYS_MemAlloc(sizeof(MI_ISP_IQ_ObcType_t));

        if (pstObcType == NULL)
        {
            return MI_ERR_ISP_NOMEM;
        }
        CamOsMemset(pstObcType, 0, sizeof(MI_ISP_IQ_ObcType_t));
        ret = DRV_ISP_ApiGet(pChnData->dev, pChnData->chn, 0x1015, sizeof(MI_ISP_IQ_ObcType_t), (ISP_ApiData_u *)pstObcType);
        if (pstObcType->bEnable)
        {
            if (pstObcType->enOpType == E_SS_IQ_OP_TYP_MANUAL)
            {
                pstExtInfo->u16ValR = pstObcType->stManual.stParaAPI.u16ValR;
                pstExtInfo->u16ValGr = pstObcType->stManual.stParaAPI.u16ValGr;
                pstExtInfo->u16ValGb = pstObcType->stManual.stParaAPI.u16ValGb;
                pstExtInfo->u16ValB = pstObcType->stManual.stParaAPI.u16ValB;
            }
            else if (pstObcType->enOpType == E_SS_IQ_OP_TYP_AUTO)
            {
                MI_ISP_IQ_Index_e eISOInd = E_SS_IQ_INDEX_MAX;

                ret = DRV_ISP_ApiGet(pChnData->dev, pChnData->chn, 0x2802, sizeof(MI_ISP_IQ_Index_e), (ISP_ApiData_u *)&eISOInd);
                pstExtInfo->u16ValR = pstObcType->stAuto.stParaAPI[eISOInd].u16ValR;
                pstExtInfo->u16ValGr = pstObcType->stAuto.stParaAPI[eISOInd].u16ValGr;
                pstExtInfo->u16ValGb = pstObcType->stAuto.stParaAPI[eISOInd].u16ValGb;
                pstExtInfo->u16ValB = pstObcType->stAuto.stParaAPI[eISOInd].u16ValB;
            }
        }
        ISP_SYS_MemRelease(&pstObcType);
    }
    return ret;
}

static void _MI_ISP_DEBUG_WriteInTaskFile(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_U64 u64Ts;
    MI_U32 u32BuffSize;
    MI_U32 u32Stride;
    MI_U16 u16Height;
    MI_U16 u16Width;
    MI_SYS_PixelFormat_e ePixel;
    MI_S32 s32Ret;
    MI_U8 u8BufferNum;
    MI_U8 i;
    MI_SYS_BufInfo_t *pstInputBufInfo;
    MI_PHY phyBuffer[4];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    ISP_ChnData_t *pChnData;
    CamOsTimespec_t stTime1;
    MI_ISP_IMPL_DumpTaskList_t *pstDumpTaskList;

    CamOsGetMonotonicTime(&stTime1);
    u64Ts = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
    pstInputBufInfo = pstInputTask->pastInputPortBufInfo[0];
    if (pstInputBufInfo == NULL)
    {
        DBG_KMSG(269, "chn%d input0 buffer info %px \n", pstInputTask->u16ChnId, pstInputTask->pastInputPortBufInfo[0]);
        goto EXIT;
    }
    pChnData = gp_ispModule->ispHwDev[pstPassCommonRes->devId]->pChnData[pstPassCommonRes->chnId];
    if (pstInputBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstInputBufInfo->stFrameData;

        u16Height = pstFrameData->u16Height;
        u16Width = pstFrameData->u16Width;
        ePixel = pstFrameData->ePixelFormat;
        u32BuffSize = pstFrameData->u32BufSize;
        u32Stride = pstFrameData->u32Stride[0];
        phyBuffer[0] = pstFrameData->phyAddr[0];
        u8BufferNum = 1;
    }
    else if (pstInputBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_FrameDataSubPlane_t *pstSubPlaneFrameData = &pstInputBufInfo->stFrameDataMultiPlane.stSubPlanes[0];

        u16Height = pstSubPlaneFrameData->u16Height;
        u16Width = pstSubPlaneFrameData->u16Width;
        ePixel = pstSubPlaneFrameData->ePixelFormat;
        u32BuffSize = pstSubPlaneFrameData->u32BufSize;
        u32Stride = pstSubPlaneFrameData->u16Stride[0];
        u8BufferNum = pstInputBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
        for (i = 0; i < u8BufferNum; i++)
        {
            phyBuffer[i] = pstInputBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0];
        }
    }
    else
    {
        DBG_ERR(302, "buffer type %d not support \n", pstInputBufInfo->eBufType);
        goto EXIT;
    }
    for (i = 0; i < u8BufferNum; i++)
    {
        pstDumpTaskList = ISP_SYS_MemAlloc(sizeof(MI_ISP_IMPL_DumpTaskList_t));
        if (pstDumpTaskList == NULL)
        {
            DBG_ERR(311, "alloc tasklist fail \n");
            break;
        }
        CamOsMemset(pstDumpTaskList, 0, sizeof(MI_ISP_IMPL_DumpTaskList_t));
        if (pstPassDebugInfo->bExtInfoEN == 1)
        {
            MI_ISP_IMPL_ExtInfo_t stExtInfo = {0};
            MI_S32 ret;

            ret = _MI_ISP_DEBUG_GetExtInfo(pChnData, ePixel, &stExtInfo);
            if (ret < 0)
            {
                DBG_ERR(324, "GetExtInfo FAIL! ret %d\n", ret);
                ISP_SYS_MemRelease(&pstDumpTaskList);
                break;
            }
            CamOsSprintf((char *)pstDumpTaskList->FileName, "%s/isp_inport%dPlane%d_%dx%d@%s@%s_fence%d_%llu[Shutter=%d,SenserG=%d,IspG=%d,R=%d,G=%d,B=%d][bl_R=%d_Gr=%d_Gb=%d_B=%d].raw", pstPassDebugInfo->s8DumpFilePath, 0, i, u16Width, u16Height, stExtInfo.sDataPre, stExtInfo.sBayerId, pstInputTask->u16TaskFence, u64Ts, stExtInfo.Shutter, stExtInfo.SensorGain, stExtInfo.IspGain, stExtInfo.CurRGain, stExtInfo.CurGGain, stExtInfo.CurBGain, stExtInfo.u16ValR, stExtInfo.u16ValGr, stExtInfo.u16ValGb, stExtInfo.u16ValB);
            DBG_WRN(335, "start dump %s\n", pstDumpTaskList->FileName);
        }
        else
        {
            CamOsSprintf((char *)pstDumpTaskList->FileName, "%s/isp_inport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv", pstPassDebugInfo->s8DumpFilePath, 0, i, u32Stride, u16Height, ePixel, pstInputTask->u16TaskFence, u64Ts);
        }
        pstDumpTaskList->u32BufSize = u32BuffSize;
        s32Ret = MI_ISP_IMPL_MiSysAlloc(pstPassCommonRes->devId, (MS_U8 *)"mi_isp_dumptaskbuffer", pstDumpTaskList->u32BufSize, &pstDumpTaskList->phyBuffAddr);
        if (s32Ret != 0)
        {
            DBG_ERR(350, "alloc taskfile mempory fail \n");
            ISP_SYS_MemRelease(&pstDumpTaskList);
            break;
        }
        g_miSysInternalApis.mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, phyBuffer[i], pstDumpTaskList->u32BufSize);
        pstDumpTaskList->u8DevId = pstPassCommonRes->devId;
        CamOsTsemDown(&g_stIspModRes.stDumpTask_semlock);
        CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
        CamOsTsemUp(&g_stIspModRes.stDumpTask_semlock);
    }
EXIT:
    pstPassDebugInfo->u16DumpInTaskFileNum--;
}

static void _MI_ISP_DEBUG_WriteFile(MI_U8 *pFileName, void *pBuffer, MI_U32 u32Size)
{
    CamFsFd fd;
    int ret;

    if (CamFsOpen(&fd, (char *)pFileName, 0xc000c, 0777) != CAM_FS_OK)
    {
        DBG_ERR(60, "Open %s Faild\n", pFileName);
        return;
    }
    ret = CamFsSeek(fd, 0, 0xff000000);
    if (ret < 0)
    {
        DBG_ERR(67, "CamFsSeek err: %d\n", ret);
    }
    else if (CamFsWrite(fd, pBuffer, u32Size) != u32Size)
    {
        DBG_ERR(74, "fwrite %s failed\n", pFileName);
    }
    else
    {
        DBG_WRN(78, "dump file(%s) v1 ok [len:%d]\n", pFileName, u32Size);
    }
    CamFsClose(fd);
}

static MI_ISP_IMPL_DumpTaskList_t *_MI_ISP_DEBUG_PopDumpTask(void)
{
    MI_ISP_IMPL_DumpTaskList_t *pstDumpTask = NULL;

    CamOsTsemDown(&g_stIspModRes.stDumpTask_semlock);
    if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
    {
        pstDumpTask = CAM_OS_LIST_ENTRY(gDumpTaskList.pNext, MI_ISP_IMPL_DumpTaskList_t, stDumpTaskList);
        CAM_OS_LIST_DEL(&pstDumpTask->stDumpTaskList);
    }
    CamOsTsemUp(&g_stIspModRes.stDumpTask_semlock);
    return pstDumpTask;
}

static void _MI_ISP_DEBUG_FreeDumpTask(MI_ISP_IMPL_DumpTaskList_t *pstDumpTask)
{
    MI_ISP_IMPL_MiSysFree(pstDumpTask->u8DevId, pstDumpTask->phyBuffAddr);
    ISP_SYS_MemRelease(&pstDumpTask);
}

void *MI_ISP_DEBUG_DumpTaskThread(void *param)
{
    MI_ISP_IMPL_DumpTaskList_t *pstDumpTask;
    void *pBuffer;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        while ((pstDumpTask = _MI_ISP_DEBUG_PopDumpTask()) != NULL)
        {
            pBuffer = MI_ISP_IMPL_MiSysMap(pstDumpTask->phyBuffAddr, pstDumpTask->u32BufSize, 0);
            if (pBuffer != NULL)
            {
                _MI_ISP_DEBUG_WriteFile(pstDumpTask->FileName, pBuffer, pstDumpTask->u32BufSize);
                MI_ISP_IMPL_MiSysUnMap(pBuffer);
            }
            else
            {
                CamOsPrintf("[%s] MAPPING ERR!!!\n", __FUNCTION__);
            }
            _MI_ISP_DEBUG_FreeDumpTask(pstDumpTask);
        }
        CamOsMsSleepInterruptible(100);
    }
    while ((pstDumpTask = _MI_ISP_DEBUG_PopDumpTask()) != NULL)
    {
        _MI_ISP_DEBUG_FreeDumpTask(pstDumpTask);
    }
    return NULL;
}

MI_S32 MI_ISP_DEBUG_CallBackEnterFuncDbg(MI_ISP_IMPL_DbgCBFunc_t *pstPerfStatInfo)
{
    u64 jiffiesDiff;
    MI_U64 enterTime;
    MI_U64 interval;
    CamOsTimespec_t stTime1;

    pstPerfStatInfo->u64Cnt++;
    if (pstPerfStatInfo->u64CntJiffiesLast == 0)
    {
        pstPerfStatInfo->u64CntJiffiesLast = CamOsGetJiffies();
        CamOsGetMonotonicTime(&stTime1);
        pstPerfStatInfo->u64LastEnterTime = stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
        pstPerfStatInfo->u64MaxIntervalEnterTime[1] = 0;
        pstPerfStatInfo->u64MinIntervalEnterTime[1] = 0xffffffff;
        return 0;
    }
    CamOsGetMonotonicTime(&stTime1);
    enterTime = stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
    interval = enterTime - pstPerfStatInfo->u64LastEnterTime;
    pstPerfStatInfo->u64EnterTime = enterTime;
    pstPerfStatInfo->u64LastEnterTime = enterTime;
    pstPerfStatInfo->u64MinIntervalEnterTime[1] = interval;
    pstPerfStatInfo->u64MaxIntervalEnterTime[1] = IQ_MAX(pstPerfStatInfo->u64MaxIntervalEnterTime[1], interval);
    jiffiesDiff = CamOsJiffiesDiff(pstPerfStatInfo->u64CntJiffiesLast, CamOsGetJiffies());
    if (jiffiesDiff >= CamOsGetHz())
    {
        pstPerfStatInfo->u64CntJiffiesLast = CamOsGetJiffies();
        pstPerfStatInfo->u64MinIntervalEnterTime[0] = pstPerfStatInfo->u64MinIntervalEnterTime[1];
        pstPerfStatInfo->u64MaxIntervalEnterTime[0] = pstPerfStatInfo->u64MaxIntervalEnterTime[1];
        pstPerfStatInfo->u64MinIntervalEnterTime[1] = 0xffffffff;
        pstPerfStatInfo->u64MaxIntervalEnterTime[1] = 0;
    }
    return 0;
}

MI_S32 MI_ISP_DEBUG_PrepareInputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    void *pBuffer;
    MI_U32 u32BuffSize;
    CamOsTimespec_t stTime1;
    MI_SYS_BufInfo_t *pstInputBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbgInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];

    if (pstPassDbgInfo->bClearBindQ == 1)
    {
        if (pstPassDbgInfo->u32Dbglev & 2)
        {
            ISP_DBG_PRINT(628, "bClearBindQ %d Drop input\n", pstPassDbgInfo->bClearBindQ);
        }
        *pePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    }
    CamOsGetMonotonicTime(&stTime1);
    pstPassDbgInfo->stPrePareFuncDbg.u64DoneTime = stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
    if (pstPassDbgInfo->u32Dbglev & 0x10)
    {
        ISP_DBG_PRINT(634, "Prepare CostTime %llu, Isr->Prepare time %llu \n", IQ_ABS_DIFF(pstPassDbgInfo->stPrePareFuncDbg.u64DoneTime, pstPassDbgInfo->stPrePareFuncDbg.u64EnterTime), IQ_ABS_DIFF(pstPassDbgInfo->stPrePareFuncDbg.u64EnterTime, pstDevRes->stIspIsrAttr.u64FrameDoneTime));
    }
    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS && pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE && pstPassDbgInfo->bClearInputBuffer == 1)
    {
        u32BuffSize = pstInputBufInfo->stFrameData.u32BufSize >> 2;
        pBuffer = g_miSysInternalApis.mi_sys_Vmap(pstInputBufInfo->stFrameData.phyAddr[0], u32BuffSize, FALSE);
        if (pBuffer != NULL)
        {
            CamOsMemset(pBuffer, 0xff, u32BuffSize);
            g_miSysInternalApis.mi_sys_UnVmap(pBuffer);
        }
    }
    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstPassDbgInfo->u64DropTaskCnt++;
        if (pstPassDbgInfo->u32Dbglev & 2)
        {
            ISP_DBG_PRINT(655, "drop task cnt %llu \n", pstPassDbgInfo->u64DropTaskCnt);
        }
    }
    if (pstDevDbgAttr->u32Dbglev & 2)
    {
        ISP_DBG_PRINT(658, "Chn %d Pass %d flow \n", pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
    }
    if (pstInputBufInfo != NULL && pstPassDbgInfo->u32Dbglev & 4)
    {
        ISP_DBG_PRINT(665, "[ISP Input PTS] DevId = %d, ChnId=%d, PortId = %d, PTS = %llu \n", pstDevRes->devId, pstInputTask->u16ChnId, 0, pstInputBufInfo->u64Pts);
    }
    return 0;
}

MI_S32 MI_ISP_DEBUG_PrepareOutTaskMetaInfo(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_DEV devId;
    u64 dropTaskCnt;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    devId = pstDevRes->devId;
    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        dropTaskCnt = pstPassCommonRes->stPassDbgInfo.u64DropTaskCnt + 1;
        pstPassCommonRes->stPassDbgInfo.u64DropTaskCnt = dropTaskCnt;
        if (pstPassCommonRes->stPassDbgInfo.u32Dbglev & 2)
        {
            ISP_DBG_PRINT(696, "drop task cnt %llu \n", dropTaskCnt);
        }
    }
    if (pModuleDbgAttr->stDevDbgAttr[devId].u32Dbglev & 2)
    {
        ISP_DBG_PRINT(699, "Chn %d Pass %d flow \n", pstPassCommonRes->chnId, pstPassCommonRes->ePassId);
    }
    return 0;
}

MI_S32 MI_ISP_DEBUG_EnqueTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus)
{
    CamOsTimespec_t stTime1;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbgInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];

    CamOsGetMonotonicTime(&stTime1);
    pstPassDbgInfo->stEnqueFuncDbg.u64DoneTime = stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
    if (pstPassDbgInfo->u32Dbglev & 0x10)
    {
        ISP_DBG_PRINT(722, "enque CostTime %llu, Prepare->Enque time %llu \n", IQ_ABS_DIFF(pstPassDbgInfo->stEnqueFuncDbg.u64DoneTime, pstPassDbgInfo->stEnqueFuncDbg.u64EnterTime), IQ_ABS_DIFF(pstPassDbgInfo->stEnqueFuncDbg.u64EnterTime, pstPassDbgInfo->stPrePareFuncDbg.u64DoneTime));
    }
    if (*peTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDbgInfo->u64DropTaskCnt++;
        if (pstPassDbgInfo->u32Dbglev & 2)
        {
            ISP_DBG_PRINT(730, "drop task cnt %llu \n", pstPassDbgInfo->u64DropTaskCnt);
        }
    }
    if (pstDevDbgAttr->u32Dbglev & 2)
    {
        ISP_DBG_PRINT(733, "Chn %d Pass %d flow \n", pstPassCommonRes->chnId, pstPassCommonRes->ePassId);
    }
    return 0;
}

MI_S32 MI_ISP_DEBUG_BarrierInputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    CamOsTimespec_t stTime1;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDbgInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];

    CamOsGetMonotonicTime(&stTime1);
    pstPassDbgInfo->stBarierFuncDbg.u64DoneTime = stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
    if (pstPassDbgInfo->u32Dbglev & 0x10)
    {
        ISP_DBG_PRINT(754, "Barrier CostTime %llu, Enque->Barrier time %llu \n", IQ_ABS_DIFF(pstPassDbgInfo->stBarierFuncDbg.u64DoneTime, pstPassDbgInfo->stBarierFuncDbg.u64EnterTime), IQ_ABS_DIFF(pstPassDbgInfo->stBarierFuncDbg.u64EnterTime, pstPassDbgInfo->stEnqueFuncDbg.u64DoneTime));
    }
    if (pstDevDbgAttr->u32Dbglev & 2)
    {
        ISP_DBG_PRINT(759, "Chn %d Pass %d flow \n", pstPassCommonRes->chnId, pstPassCommonRes->ePassId);
    }
    return 0;
}

MI_S32 MI_ISP_DEBUG_CheckInputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus)
{
    if (pstPassCommonRes->stPassDbgInfo.bSendOneFrame == 1 && *peTaskStatus == E_MI_SYS_TASK_DONE)
    {
        *peTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    }
    return 0;
}

MI_S32 MI_ISP_DEBUG_DequeInputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    if (pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == 1)
    {
        DRV_ISP_GetInputDumpInfo(pstPassCommonRes->devId, pstPassCommonRes->chnId, &pstPassCommonRes->stPassDbgInfo.u16DumpInTaskFileNum, &pstPassCommonRes->stPassDbgInfo.bExtInfoEN, pstPassCommonRes->stPassDbgInfo.s8DumpFilePath, 32);
        if (pstPassCommonRes->stPassDbgInfo.u16DumpInTaskFileNum != 0)
        {
            _MI_ISP_DEBUG_WriteInTaskFile(pstPassCommonRes, pstInputTask);
        }
    }
    return 0;
}

static void _MI_ISP_DEBUG_WriteOutTaskFile(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_U8 u8PortId;
    MI_BOOL bDump = 0;
    MI_U64 u64Ts;
    MI_S32 s32Ret;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_U32 u32BuffSize;
    MI_U32 u32Stride;
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U16 u16RealHeiht;
    MI_SYS_PixelFormat_e ePixel;
    MI_PHY phyBuffer;
    MI_ISP_IMPL_PortDebugInfo_t *pstOutputPortDebugInfo;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = g_stIspModRes.stDevRes[pstPassCommonRes->devId].pstChnRes[pstChnTask->u16ChnId];
    MI_U32 u32PlaneId;
    MI_ISP_IMPL_BuffInfo_t *stBuffInfo;
    CamOsTimespec_t stTime1;

    stBuffInfo = ISP_SYS_MemAlloc(sizeof(MI_ISP_IMPL_BuffInfo_t));
    if (stBuffInfo == NULL)
    {
        return;
    }
    CamOsGetMonotonicTime(&stTime1);
    u64Ts = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
    if (pstChnRes == NULL)
    {
        DBG_ERR(400, "pstChnRes NULL \n");
        goto EXIT;
    }
    for (u8PortId = 0; u8PortId < 2; u8PortId++)
    {
        pstOutputPortDebugInfo = &pstPassCommonRes->stOutputPortRes[u8PortId].stPortDebugInfo;
        if (pstChnTask->pastOutputPortBufInfo[u8PortId] == NULL || (pstPassDebugInfo->bDumpPort != 0xff && pstPassDebugInfo->bDumpPort != u8PortId))
        {
            continue;
        }
        CamOsMemset(stBuffInfo, 0, sizeof(MI_ISP_IMPL_BuffInfo_t));
        MI_ISP_TRANS_FrameInfo(pstChnRes, pstChnTask->pastOutputPortBufInfo[u8PortId], stBuffInfo);
        for (u32PlaneId = 0; u32PlaneId < pstChnRes->u32MultidevTotalPlanenum; u32PlaneId++)
        {
            u16Height = stBuffInfo->stBufferRect.u16Height;
            u16RealHeiht = u16Height;
            if (stBuffInfo->ePhylayoutType == RINGBUF_FRAME_DATA)
            {
                u16RealHeiht = stBuffInfo->stPlaneBuffInfo[u32PlaneId].u16RingBufRealTotalHeight;
            }
            else if (stBuffInfo->ePhylayoutType == REALTIME_FRAME_DATA)
            {
                continue;
            }
            phyBuffer = stBuffInfo->stPlaneBuffInfo[u32PlaneId].phyAddr[0];
            u16Width = stBuffInfo->stBufferRect.u16Width;
            if (phyBuffer != 0 && (pstPassDebugInfo->bOnlyDumpResChange == 0 || pstOutputPortDebugInfo->u16DumpLastW != u16Width || pstOutputPortDebugInfo->u16DumpLastH != u16RealHeiht))
            {
                MI_ISP_IMPL_DumpTaskList_t *pstDumpTaskList;

                ePixel = stBuffInfo->stPlaneBuffInfo[u32PlaneId].ePixelFormat;
                u32BuffSize = stBuffInfo->stPlaneBuffInfo[u32PlaneId].u32BufSize;
                u32Stride = stBuffInfo->stPlaneBuffInfo[u32PlaneId].u32Stride[0];
                pstDumpTaskList = ISP_SYS_MemAlloc(sizeof(MI_ISP_IMPL_DumpTaskList_t));
                pstOutputPortDebugInfo->u16DumpLastW = u16Width;
                pstOutputPortDebugInfo->u16DumpLastH = u16RealHeiht;
                if (pstDumpTaskList == NULL)
                {
                    DBG_ERR(443, "alloc tasklist fail \n");
                    goto EXIT;
                }
                CamOsMemset(pstDumpTaskList, 0, sizeof(MI_ISP_IMPL_DumpTaskList_t));
                CamOsSprintf((char *)pstDumpTaskList->FileName, "%s/isp_pass%d_outport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv", pstPassDebugInfo->s8DumpFilePath, pstPassCommonRes->ePassId, u8PortId, u32PlaneId, u32Stride, u16Height, ePixel, pstChnTask->u16TaskFence, u64Ts);
                pstDumpTaskList->u32BufSize = u32BuffSize;
                s32Ret = MI_ISP_IMPL_MiSysAlloc(pstPassCommonRes->devId, (MS_U8 *)"mi_isp_dumptaskbuffer", pstDumpTaskList->u32BufSize, &pstDumpTaskList->phyBuffAddr);
                if (s32Ret != 0)
                {
                    DBG_ERR(459, "alloc taskfile mma fail \n");
                    ISP_SYS_MemRelease(&pstDumpTaskList);
                    goto EXIT;
                }
                g_miSysInternalApis.mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, phyBuffer, u32BuffSize);
                bDump = 1;
                pstDumpTaskList->u8DevId = pstPassCommonRes->devId;
                CamOsTsemDown(&g_stIspModRes.stDumpTask_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
                CamOsTsemUp(&g_stIspModRes.stDumpTask_semlock);
            }
        }
    }
    if (bDump)
    {
        pstPassDebugInfo->u16DumpOutTaskFileNum--;
    }
EXIT:
    if (pstPassDebugInfo && pstPassDebugInfo->u16DumpOutTaskFileNum == 0)
    {
        pstPassDebugInfo->bDumpPort = 0xff;
        pstPassDebugInfo->bOnlyDumpResChange = 0;
    }
    if (stBuffInfo)
    {
        ISP_SYS_MemRelease(&stBuffInfo);
    }
}

MI_S32 MI_ISP_DEBUG_CheckOutputTask(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_TaskStatus_e *peTaskStatus, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;

    if (*peTaskStatus == E_MI_SYS_TASK_DONE)
    {
        DRV_ISP_GetOutputDumpInfo(pstPassCommonRes->devId, pstPassCommonRes->chnId, &pstPassDebugInfo->u16DumpOutTaskFileNum, &pstPassDebugInfo->bExtInfoEN, pstPassDebugInfo->s8DumpFilePath, sizeof(pstPassDebugInfo->s8DumpFilePath));
        if (pstPassDebugInfo->u16DumpOutTaskFileNum)
        {
            _MI_ISP_DEBUG_WriteOutTaskFile(pstPassCommonRes, pstOutputTask);
        }
        pstPassDebugInfo->u64FinishTaskCnt++;
    }
    if (*peTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDebugInfo->u64DropTaskCnt++;
        if (pstPassDebugInfo->u32Dbglev & 2)
        {
            ISP_DBG_PRINT(837, "Drop task cnt %llu \n", pstPassDebugInfo->u64DropTaskCnt);
        }
    }
    return 0;
}

#define MI_ISP_TIME_DIFF(a, b) ((a) > (b) ? (a) - (b) : (b) - (a))

static void _MI_ISP_DEBUG_GetBufCnt(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8 u8PortId;
    MI_U64 u64PtsInterVal;
    MI_U64 u64updatefpsinterval = 1000000;
    MI_U32 u32FrameCnt;
    MI_ISP_IMPL_PortDebugInfo_t *pstPortDebugInfo;
    CamOsTimespec_t stTime1;

    for (u8PortId = 0; u8PortId < 2; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] == NULL)
        {
            continue;
        }
        pstPortDebugInfo = &pstPassCommonRes->stOutputPortRes[u8PortId].stPortDebugInfo;
        pstPortDebugInfo->u64FinishOutputBufferCnt++;
        if (pstPortDebugInfo->u64FinishOutputBufferCnt == 1)
        {
            g_miSysInternalApis.mi_sys_RecodeTimeStamp(214, "Isp_FirstFrameDone");
        }
        pstPortDebugInfo->u32FrameCntpers++;
        CamOsGetMonotonicTime(&stTime1);
        pstPortDebugInfo->u64DoneFramePts = stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
        if (CamOsJiffiesDiff(pstPortDebugInfo->u64PerFramePts, pstPortDebugInfo->u64DoneFramePts) > u64updatefpsinterval)
        {
            u64PtsInterVal = pstPortDebugInfo->u64DoneFramePts - pstPortDebugInfo->u64PerFramePts;
            u32FrameCnt = pstPortDebugInfo->u32FrameCntpers * 1000000;
            pstPortDebugInfo->u64PerFramePts = pstPortDebugInfo->u64DoneFramePts;
            pstPortDebugInfo->u16PortFps = u32FrameCnt / u64PtsInterVal;
            pstPortDebugInfo->u16FloatFps = (u32FrameCnt - pstPortDebugInfo->u16PortFps * u64PtsInterVal) * 100 / u64PtsInterVal;
            pstPortDebugInfo->u32FrameCntpers = 0;
            if (pstPortDebugInfo->u16PortFps * 1000 + pstPortDebugInfo->u16FloatFps < pstPortDebugInfo->u16FpsTh * 1000 + pstPortDebugInfo->u16FpsFloatTh)
            {
                DBG_WRN(236, "chn%d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstOutputTask->u16ChnId, u8PortId, pstPortDebugInfo->u16PortFps, pstPortDebugInfo->u16FloatFps, pstPortDebugInfo->u16FpsTh, pstPortDebugInfo->u16FpsFloatTh);
            }
        }
    }
}

MI_S32 MI_ISP_DEBUG_DequeOutputTask(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_ISP_PORT u8PortId;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_IMPL_PortDebugInfo_t *pstPortDebugInfo;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SYS_BufInfo_t *pstBufInfo;
    mi_sys_ModParaInfoArray_t *pstArray = NULL;
    MI_BOOL bModPts;
    MI_U64 u64PtsInterval;
    CamOsTimespec_t stTime1;

    pstArray = ISP_SYS_MemAlloc(sizeof(mi_sys_ModParaInfoArray_t));
    if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) == 0)
    {
        pstPassDebugInfo->u32Atom0Cnt++;
    }
    for (u8PortId = 0; u8PortId < 2; u8PortId++)
    {
        pstPortDebugInfo = &pstPassCommonRes->stOutputPortRes[u8PortId].stPortDebugInfo;
        bModPts = 0;
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] != NULL && pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts == (MI_U64)-1)
        {
            if (pstArray != NULL && g_miSysInternalApis.mi_sys_GetModParaInfoArray(pstOutputTask->pastOutputPortBufInfo[u8PortId], pstArray) == 0 && pstArray->u64FrameStartPts != 0 && pstArray->u64FrameStartPts != (MI_U64)-1)
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts = pstArray->u64FrameStartPts;
                bModPts = 1;
            }
            if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts == (MI_U64)-1)
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts = pstDevRes->stIspIsrAttr.u64FrameDoneTime;
            }
            u64PtsInterval = pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts - pstPortDebugInfo->u64LastPts;
            if ((pstPortDebugInfo->u64PtsIntervalMaxUs != 0 && u64PtsInterval > pstPortDebugInfo->u64PtsIntervalMaxUs) || u64PtsInterval < pstPortDebugInfo->u64PtsIntervalMinUs)
            {
                DBG_WRN(894, "Dev %d ePassId %d chn%d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n", pstDevRes->devId, pstOutputTask->u16ChnId, pstPassCommonRes->ePassId, u8PortId, pstPortDebugInfo->u64PtsIntervalMaxUs, pstPortDebugInfo->u64PtsIntervalMinUs, u64PtsInterval);
            }
            pstPortDebugInfo->u64LastPts = pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts;
        }
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] != NULL)
        {
            CamOsGetMonotonicTime(&stTime1);
            if (pstPassDebugInfo->u32Dbglev & 4)
            {
                ISP_DBG_PRINT(904, "[ISP Output PTS] DevId = %d, ChnId=%d, PortId = %d,Pass bModPts = %d, PTS = %llu \n", pstDevRes->devId, pstOutputTask->u16ChnId, u8PortId, bModPts, pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts);
            }
            if (pstPassDebugInfo->u32Dbglev & 0x80)
            {
                pstBufInfo = pstOutputTask->pastOutputPortBufInfo[u8PortId];
                ISP_DBG_PRINT(909, "isp devid %d, chnid %d, port%d dequeue time %llu, phyaddr %llu\n", pstDevRes->devId, pstOutputTask->u16ChnId, u8PortId, (MI_U64)(stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000), pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE ? pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[0] : pstBufInfo->stFrameData.phyAddr[0]);
            }
        }
    }
    if (pstArray != NULL)
    {
        ISP_SYS_MemRelease(&pstArray);
    }
    _MI_ISP_DEBUG_GetBufCnt(pstPassCommonRes, pstOutputTask);
    CamOsGetMonotonicTime(&stTime1);
    pstPassDebugInfo->stDequeFuncDbg.u64DoneTime = stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000;
    if (pstDevDbgAttr->u32Dbglev & 2)
    {
        ISP_DBG_PRINT(925, "Chn %d Pass %d flow \n", pstOutputTask->u16ChnId, pstPassCommonRes->ePassId);
    }
    if (pstPassDebugInfo->u32Dbglev & 0x10)
    {
        ISP_DBG_PRINT(928, "deque output CostTime %llu, Barrier->Deque time %llu \n", MI_ISP_TIME_DIFF(pstPassDebugInfo->stDequeFuncDbg.u64DoneTime, pstPassDebugInfo->stDequeFuncDbg.u64EnterTime), MI_ISP_TIME_DIFF(pstPassDebugInfo->stDequeFuncDbg.u64EnterTime, pstPassDebugInfo->stBarierFuncDbg.u64DoneTime));
    }
    return 0;
}

MI_S32 MI_ISP_DEBUG_DumpCmdqTimeOutInfo(MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret;
    char s8TempKeyword[128];
    char s8TempCmdLine[128];
    char *argv[4];
    char *envp[5];
    MI_ISP_IMPL_ModuleDbglAttr_t *pModuleDbgAttr;
    MI_ISP_DEV devId;

    pModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    devId = pstDevRes->devId;
    if (g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[devId].stCmdqTimeoutDbgCfg[0].bEnable != 1)
    {
        return 0;
    }
    s8TempKeyword[0] = 0;
    s8TempKeyword[1] = 0;
    s8TempKeyword[2] = 0;
    s8TempKeyword[3] = 0;
    memset(s8TempKeyword + 4, 0, 124);
    s8TempCmdLine[0] = 0;
    s8TempCmdLine[1] = 0;
    s8TempCmdLine[2] = 0;
    s8TempCmdLine[3] = 0;
    memset(s8TempCmdLine + 4, 0, 124);
    argv[3] = NULL;
    argv[1] = "-c";
    envp[0] = "HOME=/";
    envp[1] = "TERM=linux";
    envp[2] = "PATH=/sbin:/usr/sbin:/bin:/usr/bin";
    envp[3] = "LD_LIBRARY_PATH=/lib";
    envp[4] = NULL;
    argv[0] = s8TempKeyword;
    argv[2] = s8TempCmdLine;
    CamOsSnprintf(s8TempKeyword, 128, "%s", "/bin/sh");
    CamOsSnprintf(s8TempCmdLine, 128, "%s %s %s %s", pModuleDbgAttr->stDevDbgAttr[devId].stCmdqTimeoutDbgCfg[0].s8KeyWord, pModuleDbgAttr->stDevDbgAttr[devId].stCmdqTimeoutDbgCfg[0].s8CmdLine, ">>", pModuleDbgAttr->stDevDbgAttr[devId].stCmdqTimeoutDbgCfg[0].s8DumpInfoPath);
    s32Ret = CamOsStrlen(s8TempCmdLine);
    s8TempCmdLine[s32Ret + 1] = 0;
    s32Ret = CamOsStrlen(s8TempKeyword);
    s8TempKeyword[s32Ret + 1] = 0;
    ISP_PROC_PRINT("[%s][%d] Dev %d, cmdindex%d[%s %s %s], dump info... \n", "MI_ISP_DEBUG_DumpCmdqTimeOutInfo", 965, pstDevRes->devId, 0, argv[0], argv[1], argv[2]);
    s32Ret = call_usermodehelper(argv[0], argv, envp, 1);
    ISP_PROC_PRINT("[%s][%d] Dev %d, cmdindex%d[%s %s %s], result %d, dump end \n", "MI_ISP_DEBUG_DumpCmdqTimeOutInfo", 970, pstDevRes->devId, 0, argv[0], argv[1], argv[2], s32Ret);
    return s32Ret;
}
