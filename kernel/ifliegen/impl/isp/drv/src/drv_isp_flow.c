#include "isp_macros.h"

int DRV_ISP_CloseChannel(u32 dev, u32 chn, ISP_CloseState_e state);
void DRV_ISP_ProcessFrameStart(void *pData, void *pParam);
void DRV_ISP_ProcessFrameDone(void *pData, void *pParam);
void DRV_ISP_ProcessSensorLineCntHit(void *pData, void *pParam);
void DRV_ISP_ProcessEarlyAwbDoneProc(void *pData, void *pParam);
void DRV_ISP_ProcessFifoFull(void *pData, void *pParam);
void DRV_ISP_ProcessSkipFrame(void *pData, void *pParam);
void DRV_ISP_ProcessWaitFrame(void *pData, void *pParam);
void DRV_ISP_ProcessBeFrameDone(void *pData, void *pParam);
void DRV_ISP_ProcessIpuOverflow(MI_IPU_AiIspRingOverFlowInfo_t *pstOverFlowInfo);
int DRV_ISP_FullConfig(ISP_ChnData_t *pChnData, ISP_RunState_e runState);
int DRV_ISP_FillChnData(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg);
int DRV_ISP_AllocBufferForIp(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg);
int DRV_ISP_ReleaseBufferForIp(ISP_ChnData_t *pChnData);
int DRV_ISP_AllocLocalBuffer(u32 dev, ISP_MemAllocator_t *pMemAlloc, char *pName, ISP_LocalBufInfo_t *pBufInfo);
int DRV_ISP_FreeLocalBuffer(u32 dev, ISP_MemAllocator_t *pMemAlloc, ISP_LocalBufInfo_t *pBufInfo);
bool DRV_ISP_IsRealRot(ISP_RotType_e type);
void DRV_ISP_MaskIspInput(u32 dev, int pipe, bool enable, bool shadowEn);
void DRV_ISP_SwReset(u32 dev);
void DRV_ISP_MaskIspInputGroup(u32 dev, ISP_ChnData_t *pChnData, bool enable, bool shadowEn);
int DRV_ISP_GetColorSpaceAndYuvOrder(ISP_PixelFormat_e format, ISP_ColorSpace_e *pColor, ISP_BayerId_e *pBayerId, ISP_YuvOrder_e *pOrder);
bool DRV_ISP_IsRgbirType(ISP_PixelFormat_e format);
int DRV_ISP_SetModuleClk(u32 dev, int moduleId, int chn, bool enable);
void * DRV_ISP_DumpBufThread(void *pArg);
void DRV_ISP_IsrCbSensorLineCntHit(void *data, void *param);

ISP_Module_t *gp_ispModule;

int DRV_ISP_InitModule(void)
{
    int chn;
    ISP_ChnDebugData_t *pDebugData;

    gp_ispModule = ISP_SYS_MemAlloc(sizeof(ISP_Module_t));
    if (gp_ispModule == NULL)
    {
        ISP_ERR(38, "alloc mem for isp module fail\n");
        return -1;
    }
    CamOsMemset(gp_ispModule, 0, sizeof(ISP_Module_t));
    for (chn = 0; chn < 8; chn++)
    {
        pDebugData = ISP_SYS_MemAlloc(sizeof(*pDebugData));
        if (pDebugData == NULL)
        {
            ISP_ERR(__LINE__, "alloc debug data for chn=%d fail\n", chn);
            DRV_ISP_DeinitModule();
            return -1;
        }
        gp_ispModule->pDebugData[0][chn] = pDebugData;
        CamOsMutexInit(&pDebugData->dumpLock);
        CamOsMutexInit(&pDebugData->injectLock);
    }
    return 0;
}

int DRV_ISP_DeinitModule(void)
{
    int chn;

    if (gp_ispModule == NULL)
    {
        return 0;
    }
    for (chn = 0; chn < 8; chn++)
    {
        if (gp_ispModule->pDebugData[0][chn] == NULL)
        {
            continue;
        }
        CamOsMutexDestroy(&gp_ispModule->pDebugData[0][chn]->dumpLock);
        CamOsMutexDestroy(&gp_ispModule->pDebugData[0][chn]->injectLock);
        ISP_SYS_MemRelease(&gp_ispModule->pDebugData[0][chn]);
    }
    ISP_SYS_MemRelease(&gp_ispModule);
    gp_ispModule = NULL;
    return 0;
}

int DRV_ISP_InitDebug(ISP_Device_t *pDev)
{
    int ret;
    CamOsThreadAttrb_t threadAttr;

    memset(&threadAttr, 0, sizeof(threadAttr));
    CamOsTsemInit(&pDev->dumpTaskList.semlock, 1);
    pDev->dumpTaskList.list.pNext = &pDev->dumpTaskList.list;
    pDev->dumpTaskList.list.pPrev = &pDev->dumpTaskList.list;
    threadAttr.nPriority = 99;
    threadAttr.nStackSize = 0x400;
    threadAttr.szName = "IspDumpBuf";
    ret = CamOsThreadCreate(&pDev->dumpTaskList.thread, &threadAttr, DRV_ISP_DumpBufThread, pDev);
    if (ret != CAM_OS_OK)
    {
        ISP_ERR(93, "create dump thread fail, ret=%d\n", ret);
        return -1;
    }
    return 0;
}

void DRV_ISP_DeinitDebug(ISP_Device_t *pDev)
{
    int chn;
    int i;

    if (pDev->dumpTaskList.thread != NULL)
    {
        CamOsThreadStop(pDev->dumpTaskList.thread);
    }
    CamOsTsemDeinit(&pDev->dumpTaskList.semlock);
    for (chn = 0; chn < 8; chn++)
    {
        for (i = 0; i < E_ISP_DUMP_BUF_TYPE_MAX; i++)
        {
            DRV_ISP_ReleaseDumpInfo(chn, i);
            DRV_ISP_ReleaseInjectInfo(chn, i);
        }
    }
}

int DRV_ISP_InitDevice(u32 dev, ISP_MemAllocator_t memAlloc, void *miHnd)
{
    ISP_Module_t *pIspModule;
    ISP_Device_t *pIspHwDev;
    int ret;
    ISP_Device_t *pDev;

    pIspModule = gp_ispModule;
    pDev = NULL;
    if (dev != 0)
    {
        ISP_ERR(134, "dev=%d out of range\n", dev);
        return -1;
    }
    pIspModule->ispHwDev[0] = ISP_SYS_MemAlloc(sizeof(ISP_Device_t));
    pIspHwDev = gp_ispModule->ispHwDev[0];
    if (pIspHwDev != NULL)
    {
        pDev = pIspHwDev;
        CamOsMemset(pIspHwDev, 0, sizeof(ISP_Device_t));
        CamOsMutexInit(&pDev->devLock);
        pDev->miHnd = miHnd;
        CamOsMemcpy(&pDev->memAlloc, &memAlloc, sizeof(ISP_MemAllocator_t));
        ret = DRV_ISP_ThreadWorkPoolInit(&pDev->threadWorkPool);
        if (ret == 0)
        {
            DRV_ISP_ClkOnOff(0, 1);
            ret = HAL_ISP_ModuleInit(0, &pDev->halHnd);
            if (ret == 0)
            {
                ret = DRV_ISP_InitDebug(pDev);
                if (ret == 0)
                {
                    ret = DRV_ISP_CmdqInit(0);
                    if (ret == 0)
                    {
                        pDev->devId = 0;
                        return 0;
                    }
                }
                DRV_ISP_DeinitDebug(pDev);
                HAL_ISP_ModuleDeinit(0, pDev->halHnd);
            }
            DRV_ISP_ClkOnOff(0, 0);
            DRV_ISP_ThreadWorkPoolDeinit(&pDev->threadWorkPool);
        }
        else
        {
            ISP_ERR(159, "init thread work pool fail\n");
        }
        CamOsMutexDestroy(&pDev->devLock);
        ISP_SYS_MemRelease(&pDev);
        gp_ispModule->ispHwDev[0] = NULL;
        return ret;
    }
    ISP_ERR(140, "alloc mem for dev fail\n");
    return -1;
}

int DRV_ISP_DeInitDevice(u32 dev)
{
    ISP_Device_t *pDev;

    pDev = NULL;
    if (dev != 0)
    {
        ISP_ERR(205, "dev=%d out of range\n", dev);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev != NULL)
    {
        DRV_ISP_CmdqDeInit(0);
        DRV_ISP_DeinitDebug(pDev);
        HAL_ISP_ModuleDeinit(0, pDev->halHnd);
        DRV_ISP_ClkOnOff(0, 0);
        DRV_ISP_ThreadWookPoolFlush(&pDev->threadWorkPool);
        DRV_ISP_ThreadWorkPoolDeinit(&pDev->threadWorkPool);
        CamOsMutexDestroy(&pDev->devLock);
        ISP_SYS_MemRelease(&pDev);
        gp_ispModule->ispHwDev[0] = NULL;
        return 0;
    }
    ISP_ERR(207, "null pointer err\n");
    return -1;
}

static void _DRV_ISP_ReleaseUserSnrData(ISP_ChnData_t *pChnData)
{
    if (DRV_ISP_IsUserSnrMode())
    {
        if (pChnData->userSnrData.userSnrRegInfo != NULL)
        {
            CamOsMemRelease(pChnData->userSnrData.userSnrRegInfo);
            pChnData->userSnrData.userSnrRegInfo = NULL;
        }
        if (pChnData->userSnrData.bufPoolHnd != NULL)
        {
            DRV_ISP_BufPoolRelease(pChnData->userSnrData.bufPoolHnd);
            pChnData->userSnrData.bufPoolHnd = NULL;
        }
        if (pChnData->userSnrData.virtBaseAddr != NULL)
        {
            CamOsMemRelease(pChnData->userSnrData.virtBaseAddr);
            pChnData->userSnrData.virtBaseAddr = NULL;
        }
    }
}

int DRV_ISP_CreateInstance(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg)
{
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    ISP_UserSnrRegInfo_t *pUserSnrRegInfo;
    u32 sync3aMasterCh;

    sync3aMasterCh = chn;
    if (dev != 0 || chn > 7)
    {
        ISP_ERR(235, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(237, "null pointer err\n");
        return -1;
    }
    CamOsMutexLock(&pDev->devLock);
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
    if (pChnData == NULL)
    {
        pChnData = ISP_SYS_MemAlloc(sizeof(ISP_ChnData_t));
        if (pChnData == NULL)
        {
            ISP_ERR(252, "alloc mem for chn=%d fail\n", chn);
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        CamOsMemset(pChnData, 0, sizeof(ISP_ChnData_t));
        pChnData->dev = 0;
        pChnData->chn = chn;
        pDev->pChnData[chn] = pChnData;
        if (DRV_ISP_IsUserSnrMode())
        {
            pUserSnrRegInfo = CamOsMemAlloc(sizeof(ISP_UserSnrRegInfo_t));
            pChnData->userSnrData.userSnrRegInfo = pUserSnrRegInfo;
            if (pUserSnrRegInfo == NULL)
            {
                ISP_ERR(266, "ch:%d alloc mem for userSnrRegInfo fail\n", chn);
                goto FAIL;
            }
            CamOsMemset(pUserSnrRegInfo, 0, sizeof(ISP_UserSnrRegInfo_t));
            pChnData->userSnrData.reqSize = 0x1960;
            pChnData->userSnrData.virtBaseAddr = CamOsMemAlloc(0x1960);
            if (pChnData->userSnrData.virtBaseAddr == NULL)
            {
                ISP_ERR(__LINE__, "ch:%d alloc mem for snrI2cInfo fail\n", chn);
                goto FAIL;
            }
            pChnData->userSnrData.bufPoolHnd = DRV_ISP_BufPoolInit(8, 812, 0, pChnData->userSnrData.virtBaseAddr, 0);
            if (pChnData->userSnrData.bufPoolHnd == NULL)
            {
                ISP_ERR(277, "ch:%d create snrI2cInfo pool fail\n", chn);
                goto FAIL;
            }
        }
    }
    else
    {
        ISP_WRN(245, "chn data should not exist at this time, dev=%d,chn=%d\n", 0, chn);
    }
    ISP_INF(283, "dev:%u chn:%u", 0, chn);
    pChnData->frameQueueHnd = DRV_ISP_FrameCtxtRingBufCreate(48, 8);
    if (pChnData->frameQueueHnd == NULL)
    {
        ISP_ERR(__LINE__, "ch:%d create frame queue fail\n", chn);
        goto FAIL;
    }
    pChnData->snrData.bindId = pChnCfg->snrCfg.bindId;
    pChnData->snrData.snrFlag = pChnCfg->snrCfg.snrFlag;
    pChnData->ctrlFlag = 0xf0;
    pChnData->pDumpInfo = gp_ispModule->pDebugData[0][chn]->pDumpBufInfo;
    pChnData->pInjectInfo = gp_ispModule->pDebugData[0][chn]->pInjectBufInfo;
    DRV_ISP_Cus3aInitData(pChnData);
    if (DRV_ISP_InitIq(pChnData) != 0)
    {
        ISP_ERR(__LINE__, "ch:%d init iq fail\n", chn);
        goto FAIL;
    }
    DRV_ISP_Sync3aGroupAddMem(pChnCfg->groupId, pChnData);
    DRV_ISP_Sync3aGetMasterChId(pChnCfg->groupId, &sync3aMasterCh);
    DRV_ISP_Cus3aUpdateCtrlFlag(pChnData, pDev->cus3aFlag[sync3aMasterCh]);
    DRV_ISP_Cus3aTriggerAlgoEvent(pChnData);
    if (!DRV_ISP_IsSensorBindValid(pChnData->snrData.bindId) && pChnCfg->snrCfg.snrFlag == 0)
    {
        pChnData->ctrlFlag &= ~7;
    }
    DRV_ISP_SetModuleClk(0, -1, -1, true);
    CamOsMutexUnlock(&pDev->devLock);
    return 0;

FAIL:
    DRV_ISP_DeInitIq(pChnData);
    DRV_ISP_FrameCtxtRingBufRelease(pChnData->frameQueueHnd);
    _DRV_ISP_ReleaseUserSnrData(pChnData);
    ISP_SYS_MemRelease(&pChnData);
    pDev->pChnData[chn] = NULL;
    CamOsMutexUnlock(&pDev->devLock);
    return -1;
}

int DRV_ISP_DestroyInstance(u32 dev, u32 chn)
{
    CamOsMutex_t *pDevLock;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(330, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] != NULL)
    {
        pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
        CamOsMutexLock(pDevLock);
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_RIU, NULL);
        DRV_ISP_CloseChannel(0, chn, E_ISP_CLOSE_STATE_DISABLE);
        CamOsMutexUnlock(pDevLock);
        return 0;
    }
    ISP_ERR(332, "null pointer err\n");
    return -1;
}

void DRV_ISP_NotifyVifStates(u32 dev, u32 chn, bool vifEnable)
{
    if (vifEnable)
    {
        DRV_ISP_SensorRegisterCallback(2, dev, DRV_ISP_IsrCbSensorLineCntHit);
        return;
    }
    DRV_ISP_SensorUnRegisterCallback(2, dev);
}

int DRV_ISP_ConfigChannel(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg)
{
    bool isRealTime;
    int ret;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    bool newOpen;
    bool isPipeRunning;

    if (dev != 0 || chn > 7)
    {
        ISP_ERR(375, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(377, "null pointer err\n");
        return -1;
    }
    if (pChnCfg == NULL)
    {
        ISP_ERR(378, "null pointer err\n");
        return -1;
    }
    CamOsMutexLock(&pDev->devLock);
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
    if (pChnData == NULL)
    {
        ISP_INF(385, "chn%d of dev%d has not been created\n", chn, 0);
    }
    else
    {
        pChnData->chn = chn;
        isRealTime = pChnCfg->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnCfg->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE;
        isPipeRunning = HAL_ISP_IsPipeRunning(gp_ispModule->ispHwDev[0]->halHnd);
        if (HAL_ISP_CheckChipCapability(pChnCfg->inCfg.rect.w, pChnCfg->inCfg.rect.h))
        {
            DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_RIU, NULL);
            if (!pChnData->enable)
            {
                ISP_INF(418, "new open chn:%d flow..., hwRun:%d\n", chn, isPipeRunning);
                if (DRV_ISP_WorkQueueCreate(&pChnData->workQueue) != 0)
                {
                    ISP_ERR(__LINE__, "create work queue fail\n");
                    CamOsMutexUnlock(&pDev->devLock);
                    return -1;
                }
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_FRAME_START].fpCB = DRV_ISP_ProcessFrameStart;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_FRAME_START].pData = pDev;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_FRAME_DONE].fpCB = DRV_ISP_ProcessFrameDone;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_FRAME_DONE].pData = pDev;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_AWB_DONE].fpCB = DRV_ISP_ProcessEarlyAwbDoneProc;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_AWB_DONE].pData = pDev;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_FIFO_FULL].fpCB = DRV_ISP_ProcessFifoFull;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_FIFO_FULL].pData = pDev;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_SKIP_FRAME].fpCB = DRV_ISP_ProcessSkipFrame;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_SKIP_FRAME].pData = pDev;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_WAIT_FRAME].fpCB = DRV_ISP_ProcessWaitFrame;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_WAIT_FRAME].pData = pDev;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_BE_FRAME_DONE].fpCB = DRV_ISP_ProcessBeFrameDone;
                pDev->callbackParam[E_ISP_CALLBACK_TYPE_BE_FRAME_DONE].pData = pDev;
                MI_IPU_GetInternalApis()->MI_IPU_IMPL_RegisterOvHandleFunc(DRV_ISP_ProcessIpuOverflow);
                if (isRealTime)
                {
                    DRV_ISP_CmdqGetService(0);
                }
                else
                {
                    pDev->callbackParam[E_ISP_CALLBACK_TYPE_SENSOR_LINEHIT].fpCB = DRV_ISP_ProcessSensorLineCntHit;
                    pDev->callbackParam[E_ISP_CALLBACK_TYPE_SENSOR_LINEHIT].pData = pDev;
                }
                HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 3, 0);
                HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 4, 0);
                HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 5, 0);
                newOpen = true;
            }
            else
            {
                ISP_INF(448, "reopen chn:%d flow..., hwRun:%d\n", chn, isPipeRunning);
                DRV_ISP_FrameCtxtRingBufFlush(pChnData->frameQueueHnd);
                DRV_ISP_WorkQueueFlush(&pChnData->workQueue);
                DRV_ISP_ThreadWookPoolFlush(&pDev->threadWorkPool);
                if (pChnCfg->needUpdate)
                {
                    DRV_ISP_ReleaseBufferForIp(pChnData);
                }
                if (pChnCfg->hdrCfg.needUpdate)
                {
                    DRV_ISP_Cus3aDoAeConversion(pChnData, pChnCfg->hdrCfg);
                }
                ISP_IQ_IF_ForceTrigIQ(pChnData->iqData.tIq[pChnData->iqData.iqActIdx].hIq, IQ_PA_ALL, 0);
                DRV_ISP_Cus3aTriggerReopenEvent(pChnData);
                newOpen = false;
            }
            ISP_INF(480, "update flag in:%d, hdr:%d, 3dnr:%d, rot:%d, ldc:%d, y2b:%d aiBnr:%d aiWdr:%d\n", pChnCfg->needUpdate, pChnCfg->hdrCfg.needUpdate, pChnCfg->dnrCfg.needUpdate, pChnCfg->rotCfg.needUpdate, pChnCfg->ldcCfg.needUpdate, pChnCfg->y2bCfg.needUpdate, pChnCfg->aiCfg.aiBnrNeedUpdate, pChnCfg->aiCfg.aiWdrNeedUpdate);
            ret = DRV_ISP_FillChnData(pChnData, pChnCfg);
            if (ret != 0)
            {
                ISP_ERR(488, "init chn data fail\n");
                if (newOpen)
                {
                    DRV_ISP_WorkQueueDestroy(&pChnData->workQueue);
                }
                CamOsMutexUnlock(&pDev->devLock);
                return ret;
            }
            ret = DRV_ISP_AllocBufferForIp(pChnData, pChnCfg);
            if (ret != 0)
            {
                ISP_ERR(495, "alloc buffer for ip fail\n");
                if (newOpen)
                {
                    DRV_ISP_WorkQueueDestroy(&pChnData->workQueue);
                }
                CamOsMutexUnlock(&pDev->devLock);
                return ret;
            }
            if (pDev->enableChnCount == 0)
            {
                DRV_ISP_MaskIspInput(0, -1, true, false);
                if (isRealTime)
                {
                    HAL_ISP_SetRawStoreMode(gp_ispModule->ispHwDev[0]->halHnd, 0, 0);
                }
                HAL_ISP_IspEnable(gp_ispModule->ispHwDev[0]->halHnd, -1, false);
                DRV_ISP_SwReset(0);
                HAL_ISP_IspEnable(gp_ispModule->ispHwDev[0]->halHnd, -1, true);
            }
            ISP_INF(514, "ch=%d, mode=%d, hdr=%d, rot=%d, dnr=%d, wdr=%d, aibnr=%d, cus3a(%d,%d,%d), ctl=0x%x, act=%d, realtime=%d\n", pChnData->chn, pChnData->inputMode, pChnData->hdrData.type, pChnData->rotData.type, pChnData->dnrData.level, pChnData->wdrData.enable, DRV_ISP_AiBnrCurrentMode(pChnData), pChnData->cus3aData.aeEnable, pChnData->cus3aData.awbEnable, pChnData->cus3aData.afEnable, pChnData->ctrlFlag, pChnData->acktieMask, isRealTime);
            DRV_ISP_IqSizeInit(pChnData);
            ret = DRV_ISP_FullConfig(pChnData, E_ISP_RUN_STATE_INIT);
            if (ret == 0)
            {
                pChnData->enable = true;
                pDev->curChn = pChnData->chn;
                if (newOpen)
                {
                    pDev->enableChnCount++;
                }
                pChnCfg->needUpdate = false;
                pChnCfg->hdrCfg.needUpdate = false;
                pChnCfg->dnrCfg.needUpdate = false;
                pChnCfg->rotCfg.needUpdate = false;
                pChnCfg->aiCfg.aiBnrNeedUpdate = false;
                pChnCfg->aiCfg.aiWdrNeedUpdate = false;
                pChnCfg->ldcCfg.needUpdate = false;
                pChnCfg->y2bCfg.needUpdate = false;
                CamOsMutexUnlock(&pDev->devLock);
                return ret;
            }
            ISP_ERR(526, "execute config fail\n");
            CamOsMutexUnlock(&pDev->devLock);
            return ret;
        }
        ISP_ERR(397, " !!! ISP Resolution Capability FAIL!!! (W,H) = (%d, %d)\n", pChnCfg->inCfg.rect.w, pChnCfg->inCfg.rect.h);
    }
    CamOsMutexUnlock(&pDev->devLock);
    return -1;
}

int DRV_ISP_CloseChannel(u32 dev, u32 chn, ISP_CloseState_e state)
{
    u32 groupId;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    ISP_InputMode_e inputMode;
    u32 otherChnCount;
    int i;

    groupId = 0;
    pChnData = NULL;
    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(562, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev != NULL)
    {
        pChnData = pDev->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_INF(569, "chn%d of dev%d has been closed\n", chn, 0);
        }
        else
        {
            if (!pChnData->enable)
            {
                ISP_WRN(575, "channel %u not enable yet\n", pChnData->chn);
            }
            inputMode = pChnData->inputMode;
            otherChnCount = pDev->enableChnCount;
            if (pChnData->enable && otherChnCount != 0)
            {
                otherChnCount--;
            }
            if (pChnData->splitInfo.enable != 0)
            {
                ISP_SYS_MemRelease(&pChnData->splitInfo.blks);
            }
            if (otherChnCount == 0)
            {
                DRV_ISP_MaskIspInputGroup(0, pChnData, true, true);
            }
            DRV_ISP_FrameCtxtRingBufRelease(pChnData->frameQueueHnd);
            DRV_ISP_WorkQueueFlush(&pChnData->workQueue);
            DRV_ISP_WorkQueueDestroy(&pChnData->workQueue);
            if (otherChnCount == 0)
            {
                DRV_ISP_Y2bDeInit(pChnData);
                DRV_ISP_HdrDeInit(pChnData);
                DRV_ISP_WdrDeInit(pChnData);
                DRV_ISP_DnrDeInit(pChnData);
                DRV_ISP_RotDeInit(pChnData);
                DRV_ISP_LdcDeInit(pChnData);
                if (DRV_ISP_IsRgbirType(pChnData->inData.format))
                {
                    HAL_ISP_RgbirSetPathEnable(gp_ispModule->ispHwDev[0]->halHnd, false);
                }
                DRV_ISP_Cus3aStaDisable(pChnData);
                DRV_ISP_AiDeInit(pChnData, true);
                DRV_ISP_SwReset(0);
                HAL_ISP_IspEnable(gp_ispModule->ispHwDev[0]->halHnd, -1, false);
                DRV_ISP_SetModuleClk(0, -1, -1, false);
                for (i = 0; i < 8; i++)
                {
                    pDev->callbackParam[i].fpCB = NULL;
                    pDev->callbackParam[i].pData = NULL;
                }
            }
            if (inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE)
            {
                DRV_ISP_CmdqPutService(0);
            }
            DRV_ISP_DeInitIq(pChnData);
            DRV_ISP_ReleaseBufferForIp(pChnData);
            if (DRV_ISP_Sync3aIsGroupMode(pChnData, &groupId))
            {
                DRV_ISP_Sync3aGroupDelMem(groupId, pChnData);
            }
            pChnData->enable = false;
            pDev->enableChnCount = otherChnCount;
            _DRV_ISP_ReleaseUserSnrData(pChnData);
            ISP_SYS_MemRelease(&pChnData);
            pDev->pChnData[chn] = NULL;
            ISP_INF(679, "dev:%d, chn:%d, enableCount:%d\n", 0, chn, pDev->enableChnCount);
        }
        return 0;
    }
    ISP_ERR(564, "null pointer err\n");
    return -1;
}

static void DRV_ISP_WaitFrameFence(ISP_Device_t *pDev, u16 fence)
{
    pDev->awaitedFence = fence;
    HAL_ISP_PollingDebugFenceId(pDev->halHnd, 10, fence, 10000000);
}

static void DRV_ISP_ReleaseFrameFence(ISP_Device_t *pDev)
{
    u16 count = pDev->awaitedFence - HAL_ISP_GetDebugFenceId(pDev->halHnd, 10);

    if (count > 0x7fff)
    {
        return;
    }
    for (count = count > 4 ? 4 : count; count > 0; count--)
    {
        HAL_ISP_SetDebugFenceId(pDev->halHnd, 10, pDev->awaitedFence - count + 1);
        CamOsUsDelay(100);
    }
}

int DRV_ISP_ResetChannel(u32 dev, u32 chn)
{
    int i;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    int num;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(692, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev != NULL)
    {
        CamOsMutexLock(&pDev->devLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_INF(701, "chn%d of dev%d has been closed\n", chn, 0);
        }
        else if (!pChnData->enable)
        {
            ISP_INF(707, "not enable yet\n");
        }
        else
        {
            ISP_ERR(711, "Chn:%d cmdq reset. Current wait enevts: %#x\n", chn, HAL_ISP_CmdqGetWaitEvents(gp_ispModule->ispHwDev[0]->halHnd));
            DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_RIU, NULL);
            if (pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE)
            {
                HAL_ISP_AfifoMask(gp_ispModule->ispHwDev[0]->halHnd, -1, true);
                CamOsMsSleep(40);
                HAL_ISP_AfifoMask(gp_ispModule->ispHwDev[0]->halHnd, -1, true);
            }
            DRV_ISP_MaskIspInput(0, -1, true, false);
            HAL_ISP_IspEnable(gp_ispModule->ispHwDev[0]->halHnd, -1, false);
            DRV_ISP_SwReset(0);
            HAL_ISP_IspEnable(gp_ispModule->ispHwDev[0]->halHnd, -1, true);
            DRV_ISP_ReleaseFrameFence(pDev);
            if (pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE)
            {
                HAL_ISP_AfifoMask(gp_ispModule->ispHwDev[0]->halHnd, -1, false);
            }
            for (i = 0; num = HAL_ISP_RdmaGetNum(), i < num; i++)
            {
                DRV_ISP_DmaFetchDisable(0, E_ISP_DMA_FETCH_NODE_RDMA, i);
            }
            DRV_ISP_WorkQueueFlush(&pChnData->workQueue);
            DRV_ISP_ThreadWookPoolFlush(&pDev->threadWorkPool);
            DRV_ISP_AiResetIpu(pChnData);
        }
        CamOsMutexUnlock(&pDev->devLock);
        return 0;
    }
    ISP_ERR(694, "null pointer err\n");
    return -1;
}

int DRV_ISP_SwitchChannel(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    int ret;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    ISP_ProcFrameInfo_t procFrameInfo;

    memset(&procFrameInfo, 0, sizeof(procFrameInfo));
    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(744, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(746, "null pointer err\n");
        return -1;
    }
    if (pCmdQInfo != NULL)
    {
        CamOsMutexLock(&pDev->devLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        pDev->curChn = chn;
        if (pChnData == NULL)
        {
            ISP_ERR(760, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        ret = 0;
        if (pDev->suspendStatus)
        {
            CamOsMutexUnlock(&pDev->devLock);
            return ret;
        }
        if (pChnData->splitInfo.curWorkSliceId == 0)
        {
            pChnData->frameCount++;
            pChnData->metaInfo = pChnCfg->inBufCfg.metaInfo & 0xffffffffffffULL;
            CamOsMemset(&procFrameInfo, 0, sizeof(procFrameInfo));
            procFrameInfo.chn = pChnData->chn;
            procFrameInfo.frameId = pChnData->frameCount;
        }
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_FRAME))
        {
            ISP_INF(783, "[%d]seq=%d\n", pChnData->chn, pChnCfg->sequenceNum);
        }
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_BUF, pCmdQInfo);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 0, pChnData->chn);
        HAL_ISP_SetRunMode(gp_ispModule->ispHwDev[0]->halHnd, pChnData->chn, 1);
        ret = DRV_ISP_AiSwitchMode(pChnData, pChnCfg, E_ISP_AI_BNR_RUN_MODE_LEGACY);
        if (ret != 0)
        {
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        DRV_ISP_HdrModeChange(pChnData);
        DRV_ISP_SyncIq(pChnData);
        DRV_ISP_FullConfig(pChnData, E_ISP_RUN_STATE_RUNTIME);
        DRV_ISP_CmdqKickOffBuffer(0);
        ret = 0;
        if (pChnData->splitInfo.curWorkSliceId == 0)
        {
            procFrameInfo.pStaBufRef = pChnData->staData.pStaVirtAligned;
            procFrameInfo.staBufWorkingHnd = pChnData->staData.bufPoolElmWorking;
            if (pChnCfg->outCfg[1].motOutputEn)
            {
                procFrameInfo.dnrHistWaddr = pChnData->dnrData.histWdmaAddr[0];
                procFrameInfo.userMotAddr = pChnCfg->outCfg[1].motPhyAddr;
            }
            if (DRV_ISP_FrameCtxtRingBufPush(pChnData->frameQueueHnd, &procFrameInfo) < 0)
            {
                ISP_ERR(818, "push proc frame data error, frame count:%llu\n", pChnData->frameCount);
                ret = -1;
            }
        }
        if (pChnData->inputMode != E_ISP_INPUT_MODE_REALTIME_RAW_MODE && pChnData->inputMode != E_ISP_INPUT_MODE_REALTIME_YUV_MODE)
        {
            if (pChnData->ctrlFlag & 0xc0 && pChnData->iqData.IqNE0.dummy2 != 219 && pChnData->mloadData.mloadFireResult == 0)
            {
                DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
                DRV_ISP_CmdqDelay(0, 100000);
            }
            if (pChnData->inData.vifStaEn)
            {
                pChnData->staData.vifStaCfg.pPhyMetaDataAddr = pChnCfg->staCfg.vifStaCfg.pPhyMetaDataAddr;
                pChnData->staData.vifStaCfg.pMetaDataSize = pChnCfg->staCfg.vifStaCfg.pMetaDataSize;
                DRV_ISP_VifStaUpdateBuffer(pChnData);
            }
        }
        CamOsMutexUnlock(&pDev->devLock);
        return ret;
    }
    ISP_ERR(750, "cmdq is null\n");
    return -1;
}

int DRV_ISP_SwitchChannelEnd(u32 dev, u32 chn)
{
    ISP_ChnData_t *pChnData;
    CamOsMutex_t *pDevLock;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(862, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] == NULL)
    {
        ISP_ERR(864, "null pointer err\n");
        return -1;
    }
    pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
    CamOsMutexLock(pDevLock);
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
    pChnData->swapIdx.swap2Idx = ~pChnData->swapIdx.swap2Idx;
    pChnData->swapIdx.swap3Idx = ((pChnData->swapIdx.swap3Idx + 1) & 3) % 3;
    if (pChnData->dnrData.level != 0 && pChnData->actFlag & E_ISP_PIPE_ACTION_3DNR_1ST_RESET)
    {
        if (pChnData->dnrData.need1stFrameCnt != 0)
        {
            pChnData->dnrData.need1stFrameCnt--;
        }
        if (pChnData->dnrData.need1stFrameCnt == 0)
        {
            pChnData->actFlag &= ~E_ISP_PIPE_ACTION_3DNR_1ST_RESET;
            pChnData->actFlag |= E_ISP_PIPE_ACTION_3DNR_ENABLE_SWING;
        }
    }
    if (pChnData->rotData.type != E_ISP_ROT_TYPE_OFF)
    {
        pChnData->rotData.frameFlag ^= 1;
        if (pChnData->actFlag & E_ISP_PIPE_ACTION_ROT_1ST_RESET)
        {
            pChnData->actFlag &= ~E_ISP_PIPE_ACTION_ROT_1ST_RESET;
        }
    }
    if (pChnData->wdrData.enable && pChnData->actFlag & E_ISP_PIPE_ACTION_WDR_1ST_RESET)
    {
        if (pChnData->wdrData.need1stFrameCnt != 0)
        {
            pChnData->wdrData.need1stFrameCnt--;
        }
        if (pChnData->wdrData.need1stFrameCnt == 0)
        {
            pChnData->actFlag &= ~E_ISP_PIPE_ACTION_WDR_1ST_RESET;
        }
    }
    DRV_ISP_AiProcessFrameDone(pChnData);
    CamOsMutexUnlock(pDevLock);
    return 0;
}

int DRV_ISP_SwitchChannelDone(u32 dev, u32 chn)
{
    ISP_ChnData_t *pChnData;
    ISP_ProcFrameInfo_t procFrameInfo;
    void *hnd;
    CamOsMutex_t *pDevLock;

    memset(&procFrameInfo, 0, sizeof(procFrameInfo));
    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(923, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] != NULL)
    {
        pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
        CamOsMutexLock(pDevLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_ERR(932, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(pDevLock);
            return -1;
        }
        CamOsMemset(&procFrameInfo, 0, sizeof(procFrameInfo));
        if (DRV_ISP_FrameCtxtRingBufPop(pChnData->frameQueueHnd, &procFrameInfo) < 0)
        {
            ISP_ERR(941, "pop proc frame data fail, frame count:%llu\n", pChnData->frameCount);
        }
        else if (procFrameInfo.chn != chn)
        {
            ISP_ERR(947, "proc frame chn:%d not equal to chn:%d\n", procFrameInfo.chn, chn);
        }
        else
        {
            if (procFrameInfo.pStaBufRef != NULL)
            {
                DRV_ISP_StaHdrBackup(pChnData, procFrameInfo.pStaBufRef, procFrameInfo.frameId);
                DRV_ISP_StaAssignRefHandle(pChnData, procFrameInfo.pStaBufRef);
                DRV_ISP_SliceProcessPostSta(pChnData);
            }
            if (procFrameInfo.dnrHistWaddr != 0 && procFrameInfo.userMotAddr != 0)
            {
                g_miSysInternalApis.mi_sys_MemcpyPa(procFrameInfo.userMotAddr, procFrameInfo.dnrHistWaddr, pChnData->dnrData.histReqSize);
            }
            DRV_ISP_DumpBuffer(pChnData);
            DRV_ISP_Sync3aProcessFrameDoneSta(pChnData);
            DRV_ISP_WorkQueueExecute(&pChnData->workQueue, pChnData->frameCount, E_ISP_WORK_QUEUE_PARAM_TYPE_AE_OUTPUT, 1);
            if (pChnData->cus3aData.resumeCus3a)
            {
                DRV_ISP_Cus3aTriggerResumeEvent(pChnData);
                pChnData->cus3aData.resumeCus3a = false;
            }
            DRV_ISP_Cus3aTriggerFrameEvent(pChnData, 0);
            hnd = pChnData->staData.bufPoolHnd;
            if (hnd != NULL && procFrameInfo.staBufWorkingHnd != NULL && DRV_ISP_BufPoolPut(hnd, procFrameInfo.staBufWorkingHnd) != 0)
            {
                ISP_ERR(991, "put sta buf fail, fId:%lld\n", procFrameInfo.frameId);
            }
        }
        CamOsMutexUnlock(pDevLock);
        return 0;
    }
    ISP_ERR(925, "null pointer err\n");
    return -1;
}

int DRV_ISP_SwitchChannelFinal(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg)
{
    ISP_ChnData_t *pChnData;
    CamOsMutex_t *pDevLock;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(1012, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] != NULL)
    {
        pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
        CamOsMutexLock(pDevLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_ERR(1021, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(pDevLock);
            return -1;
        }
        pChnData->aibnrData.type = pChnCfg->aiCfg.aiBnrType;
        if (!DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_AI_TYPE))
        {
            CamOsMutexUnlock(pDevLock);
            return 0;
        }
        ISP_INF(1027, "curent ai type=%d\n", pChnData->aibnrData.type);
        CamOsMutexUnlock(pDevLock);
        return 0;
    }
    ISP_ERR(1014, "null pointer err\n");
    return -1;
}

int DRV_ISP_ProcessInDma(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, ISP_InBufConfig_t *pInBufCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    int width_pixels;
    int i;
    int rewindPipeId;
    int ret;
    ISP_ChnData_t *pChnData;
    int width;
    CamOsMutex_t *pDevLock;
    int ispHdrPipeNum;
    ISP_UdmaAttr_t dmaAttr;

    memset(&dmaAttr, 0, sizeof(dmaAttr));
    if (dev != 0 || chn > 7)
    {
        ISP_ERR(1042, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] == NULL)
    {
        ISP_ERR(1044, "null pointer err\n");
        return -1;
    }
    if (pChnCfg == NULL)
    {
        ISP_ERR(1045, "null pointer err\n");
        return -1;
    }
    pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
    CamOsMutexLock(pDevLock);
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
    if (pChnData == NULL)
    {
        ISP_ERR(1052, "chn%d of dev%d has not been created\n", chn, 0);
    }
    else
    {
        if (pChnData->enable)
        {
            if (pChnData->inputMode != E_ISP_INPUT_MODE_REALTIME_RAW_MODE && pChnData->inputMode != E_ISP_INPUT_MODE_REALTIME_YUV_MODE)
            {
                dmaAttr.basicAttr.reg_pitch = pInBufCfg->stride[0] >> 4;
                width = HAL_ISP_UdmaCalPitch(E_ISP_PIPE_MODULE_RDMA, (u32)pInBufCfg->rect.x + (u32)pInBufCfg->rect.w, pChnData->inData.precision, pChnData->inData.compressMode);
                dmaAttr.basicAttr.reg_height = pInBufCfg->rect.h;
                dmaAttr.basicAttr.reg_width = width;
                width_pixels = HAL_ISP_UdmaCalWidthPixel(E_ISP_PIPE_MODULE_RDMA, (u32)pInBufCfg->rect.x + (u32)pInBufCfg->rect.w, pChnData->inData.precision, pChnData->inData.compressMode);
                dmaAttr.basicAttr.reg_addr = pInBufCfg->phyAddr[0] >> 4;
                dmaAttr.basicAttr.trigger_md = E_ISP_DMA_TRIGGER_MODE_SW;
                dmaAttr.basicAttr.fifo_mode = E_ISP_DMA_FIFO_MODE_LOOP;
                dmaAttr.basicAttr.crc_mode = pChnData->inData.crcMode;
                dmaAttr.basicAttr.reg_width_pixels = width_pixels;
                dmaAttr.advanceAttr.pack_mode = HAL_ISP_UdmaCalBitMode(E_ISP_PIPE_MODULE_RDMA, pChnData->inData.precision, pChnData->inData.compressMode);
                dmaAttr.advanceAttr.reg_startx = pInBufCfg->rect.x;
                dmaAttr.compressMode = pChnData->inData.compressMode;
                if (dmaAttr.compressMode == E_ISP_COMPRESS_MODE_TO_8BIT)
                {
                    dmaAttr.compressAttr.fbcd.enable = true;
                    dmaAttr.compressAttr.fbcd.reg_imgwm1 = pInBufCfg->rect.w - 1;
                }
                dmaAttr.ringAttr.enable = false;
                DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
                switch (pChnData->hdrData.type)
                {
                    case E_ISP_HDR_TYPE_OFF:
                    case E_ISP_HDR_TYPE_COMP:
                    case E_ISP_HDR_TYPE_DCG:
                        DRV_ISP_MaskIspInput(0, 0, false, true);
                        ret = DRV_ISP_DmaFetchConfig(0, E_ISP_DMA_FETCH_NODE_RDMA, 0, &dmaAttr);
                        if (ret != 0)
                        {
                            ISP_ERR(1108, "dma fetch config fail\n");
                            CamOsMutexUnlock(pDevLock);
                            return ret;
                        }
                        break;
                    case E_ISP_HDR_TYPE_VC:
                    case E_ISP_HDR_TYPE_DOL:
                    case E_ISP_HDR_TYPE_COMPVS:
                        DRV_ISP_MaskIspInputGroup(0, pChnData, false, true);
                        if ((int)DRV_ISP_AiBnrCurrentMode(pChnData) == 3)
                        {
                            DRV_ISP_AiBnrHdrLongConfig(pChnData, pInBufCfg, &dmaAttr);
                        }
                        else
                        {
                            ispHdrPipeNum = pChnData->hdrData.ispHdrPipeNum;
                            for (i = 0; i < ispHdrPipeNum; i++)
                            {
                                dmaAttr.basicAttr.reg_addr = (pInBufCfg->phyAddr[0] + i * (u32)pInBufCfg->buffHeight * pInBufCfg->stride[0]) >> 4;
                                ret = DRV_ISP_DmaFetchConfig(0, E_ISP_DMA_FETCH_NODE_RDMA, i, &dmaAttr);
                                if (ret != 0)
                                {
                                    ISP_ERR(1134, "dma fetch config fail\n");
                                    CamOsMutexUnlock(pDevLock);
                                    return ret;
                                }
                            }
                        }
                        break;
                    default:
                        break;
                }
                if (pChnData->cus3aData.rewindPath == E_ISP_STA_REWIND_PATH_RDMA)
                {
                    dmaAttr.basicAttr.reg_addr = (pInBufCfg->phyAddr[0] + pInBufCfg->stride[0] * (u32)pInBufCfg->buffHeight * (1 - pChnData->swapIdx.swap2Idx)) >> 4;
                    rewindPipeId = HAL_ISP_RdmaGetRewindPipeId();
                    ret = DRV_ISP_DmaFetchConfig(0, E_ISP_DMA_FETCH_NODE_RDMA, rewindPipeId, &dmaAttr);
                    if (ret != 0)
                    {
                        ISP_ERR(1154, "sta rewind path dma fetch config fail\n");
                        CamOsMutexUnlock(pDevLock);
                        return ret;
                    }
                }
            }
            CamOsMutexUnlock(pDevLock);
            return 0;
        }
        ISP_ERR(1059, "chn%d of dev%d is not enabled\n", chn, 0);
    }
    CamOsMutexUnlock(pDevLock);
    return -1;
}

int DRV_ISP_ProcessOutDma(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, ISP_OutConfig_t *pOutCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    ISP_ChnData_t *pChnData;
    u32 id;
    CamOsMutex_t *pDevLock;

    if (dev != 0 || chn > 7)
    {
        ISP_ERR(1173, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] == NULL)
    {
        ISP_ERR(1175, "null pointer err\n");
        return -1;
    }
    if (pChnCfg == NULL)
    {
        ISP_ERR(1176, "null pointer err\n");
        return -1;
    }
    pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
    CamOsMutexLock(pDevLock);
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
    if (pChnData == NULL)
    {
        ISP_ERR(1183, "chn%d of dev%d has not been created\n", chn, 0);
    }
    else
    {
        if (pChnData->enable)
        {
            DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
            if (pOutCfg != NULL)
            {
                if (pOutCfg[1].portEnable)
                {
                    DRV_ISP_Dma420StoreConfig(0, E_ISP_DMA_STORE_NODE_ISPOUT, 0, pOutCfg + 1, pChnData);
                }
                if (pOutCfg[2].portEnable)
                {
                    id = HAL_ISP_RgbirGetPipeId();
                    DRV_ISP_DmaRgbirStoreConfig(0, E_ISP_DMA_STORE_NODE_RGBIR_IR_ONLY, id, pOutCfg + 2, pChnData);
                }
            }
            CamOsMutexUnlock(pDevLock);
            return 0;
        }
        ISP_ERR(1190, "chn%d of dev%d is not enabled\n", chn, 0);
    }
    CamOsMutexUnlock(pDevLock);
    return -1;
}

int DRV_ISP_ConfigAcktie(u32 dev, u32 chn, u32 mask, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    int ret;
    ISP_ChnData_t *pChnData;
    CamOsMutex_t *pDevLock;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(1235, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] != NULL)
    {
        pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
        CamOsMutexLock(pDevLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_ERR(1244, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(pDevLock);
            return -1;
        }
        ret = 0;
        if (!pChnData->enable)
        {
            CamOsMutexUnlock(pDevLock);
            return ret;
        }
        pChnData->acktieMask = mask;
        pChnData->configExecutePipe = true;
        CamOsMutexUnlock(pDevLock);
        return 0;
    }
    ISP_ERR(1237, "null pointer err\n");
    return -1;
}

int DRV_ISP_ProcessWaitDone(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    ISP_WaitDoneNode_e waitNode;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(1270, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(1272, "null pointer err\n");
        return -1;
    }
    if (pChnCfg != NULL)
    {
        if (pCmdQInfo == NULL)
        {
            ISP_WRN(1277, "pCmdQInfo is null\n");
        }
        CamOsMutexLock(&pDev->devLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_ERR(1285, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        waitNode = pChnCfg->waitNode;
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
        DRV_ISP_CmdqClearStatus(0);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 0, pChnData->chn);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 1, pChnData->frameCount);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 2, pChnData->splitInfo.curWorkSliceId);
        DRV_ISP_MaskIspInputGroup(0, pChnData, false, true);
        if (pChnData->hdrData.ispHdrPipeNum > 1 && (pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE))
        {
            HAL_ISP_SetPipeAutoTriggerSelect(gp_ispModule->ispHwDev[0]->halHnd, 1, 1);
        }
        if (!DRV_ISP_AiBnrRingMode(pChnData))
        {
            if (DRV_ISP_AiWaitCmdqDone(pChnData) != 0)
            {
                ISP_ERR(__LINE__, "[%d]frame %llu: ipu result not used\n", pChnData->chn, pChnData->frameCount);
            }
        }
        if (pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE)
        {
            if (pChnData->captureRawData.captureOn)
            {
                DRV_ISP_CaptureRawConfig(pChnData);
            }
            if (waitNode & 2)
            {
                DRV_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_IDLE, false, true);
            }
            if (waitNode & 1)
            {
                DRV_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_IDLE0, false, true);
                DRV_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_DMA420_DONE, false, true);
                HAL_ISP_Dma420Enable(gp_ispModule->ispHwDev[0]->halHnd, 1, false, false, 0);
            }
            else if (waitNode == E_ISP_WAIT_NODE_NONE)
            {
                DRV_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_IDLE, false, true);
            }
            if (pChnData->hdrData.ispHdrPipeNum > 1)
            {
                HAL_ISP_SetPipeAutoTriggerSelect(gp_ispModule->ispHwDev[0]->halHnd, 1, 2);
                HAL_ISP_SetRawStoreMode(gp_ispModule->ispHwDev[0]->halHnd, 0, 1);
            }
        }
        else
        {
            if (pChnData->hdrData.ispHdrPipeNum == 1)
            {
                DRV_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_RDMA0_DONE, false, false);
            }
            DRV_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_IDLE, false, false);
            HAL_ISP_Dma420Enable(gp_ispModule->ispHwDev[0]->halHnd, 1, false, false, 0);
        }
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 7, pChnData->chn);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 10, pChnCfg->sequenceNum);
        DRV_ISP_MaskIspInputGroup(0, pChnData, true, false);
        CamOsMutexUnlock(&pDev->devLock);
        return 0;
    }
    ISP_ERR(1273, "null pointer err\n");
    return -1;
}

int DRV_ISP_ProcessWaitDoneEx(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo, int passId)
{
    ISP_Device_t *pDev;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(1373, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(1375, "null pointer err\n");
        return -1;
    }
    if (pChnCfg != NULL)
    {
        if (pCmdQInfo == NULL)
        {
            ISP_WRN(1380, "pCmdQInfo is null\n");
        }
        CamOsMutexLock(&pDev->devLock);
        if (gp_ispModule->ispHwDev[0]->pChnData[chn] == NULL)
        {
            ISP_ERR(1388, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
        DRV_ISP_WaitFrameFence(pDev, pChnCfg->sequenceNum);
        CamOsMutexUnlock(&pDev->devLock);
        return 0;
    }
    ISP_ERR(1376, "null pointer err\n");
    return -1;
}

void DRV_ISP_ProcessFrameStart(void *pData, void *pParam)
{
    u32 dev;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    ISP_IrqWqParam_t irqParam;

    irqParam.pParam = pParam;
    dev = ((ISP_Device_t *)pData)->devId;
    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(1412, "null pointer err\n");
        return;
    }
    CamOsMutexLock(&pDev->devLock);
    pChnData = gp_ispModule->ispHwDev[dev]->pChnData[irqParam.field.curChn];
    if (pChnData != NULL && pChnData->enable)
    {
        pChnData->aibnrData.hwMode = irqParam.field.runMode;
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_FRAME_START))
        {
            ISP_INF(1426, "chn: %d, mode: %d\n", irqParam.field.curChn, irqParam.field.runMode);
        }
    }
    CamOsMutexUnlock(&pDev->devLock);
}

void DRV_ISP_ProcessFrameDone(void *pData, void *pParam)
{
    u32 dev = ((ISP_Device_t *)pData)->devId;
    ISP_Device_t *pDev;

    if (dev != 0)
    {
        ISP_ERR(1440, "dev=%d out of range\n", dev);
        return;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(1443, "null pointer err\n");
        return;
    }
    CamOsMutexLock(&pDev->devLock);
    if (gp_ispModule->ispHwDev[0]->pChnData[pDev->curChn] == NULL)
    {
        ISP_ERR(1450, "chn%d of dev%d has not been created\n", pDev->curChn, 0);
    }
    CamOsMutexUnlock(&pDev->devLock);
}

void DRV_ISP_ProcessSensorLineCntHit(void *pData, void *pParam)
{
    int i;
    ISP_ChnData_t *pChnData;
    u32 dev;
    u32 vifChn;
    CamOsMutex_t *pDevLock;
    u64 frameId;
    mi_vif_InternalMetaData_t vifMetaData;

    memset(&vifMetaData, 0, sizeof(vifMetaData));
    if (pData == NULL || pParam == NULL)
    {
        ISP_WRN(1489, "data:0x%px, param:0x%px\n", pData, pParam);
        return;
    }
    dev = ((ISP_Device_t *)pData)->devId;
    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(1494, "null pointer err\n");
        return;
    }
    pDevLock = &gp_ispModule->ispHwDev[dev]->devLock;
    vifChn = *(u32 *)pParam;
    CamOsMutexLock(pDevLock);
    for (i = 0; i < 8; i++)
    {
        pChnData = gp_ispModule->ispHwDev[dev]->pChnData[i];
        if (pChnData != NULL && pChnData->enable && pChnData->snrData.vifChnId == vifChn)
        {
            if (DRV_ISP_GetUserSensorShutterGain(vifChn, &vifMetaData) == 1)
            {
                pChnData->cus3aData.aeOutput.snrShutter[0] = vifMetaData.u32SnrShutter;
                pChnData->cus3aData.aeOutput.snrGain[0] = vifMetaData.u32SnrGain;
                DRV_ISP_WorkQueueFlush(&pChnData->workQueue);
                pChnData->cus3aData.resumeCus3a = true;
            }
            if (pChnData->ctrlFlag & 1)
            {
                frameId = DRV_ISP_SensorGetFrameCnt(vifChn);
                pChnData->snrData.curSnrFid = frameId;
                while (frameId != 0 && frameId != pChnData->snrData.curSnrFid + 3)
                {
                    if (DRV_ISP_WorkQueueExecute(&pChnData->workQueue, frameId, E_ISP_WORK_QUEUE_PARAM_TYPE_SENSOR, 1) == 0)
                    {
                        if (DRV_ISP_LogGetPoint(E_ISP_LOG_USRSNR_INFO))
                        {
                            ISP_INF(1534, "[ApplySnr][%d][%d] ExecFID: [%lld]\n", pChnData->dev, pChnData->chn, frameId);
                        }
                        break;
                    }
                    frameId++;
                }
                DRV_ISP_SensorAeNotify(pChnData);
            }
        }
    }
    CamOsMutexUnlock(pDevLock);
}

void DRV_ISP_ProcessEarlyAwbDoneProc(void *pData, void *pParam)
{
    u32 dev = ((ISP_Device_t *)pData)->devId;
    ISP_Device_t *pDev = gp_ispModule->ispHwDev[dev];

    if (pDev == NULL)
    {
        ISP_ERR(1558, "null pointer err\n");
        return;
    }
    CamOsMutexLock(&pDev->devLock);
    ISP_ERR(1564, "chn%d of dev%d has not been created\n", pDev->curChn, dev);
    CamOsMutexUnlock(&pDev->devLock);
}

int DRV_ISP_ConfigDataGen(u32 dev, u32 chn, u32 enable)
{
    u32 dataOrder;
    ISP_ChnData_t *pChnData;
    ISP_ColorSpace_e colorSpace;
    ISP_BayerId_e bayerId;
    ISP_PixelFormat_e format;
    CamOsMutex_t *pDevLock;
    ISP_YuvOrder_e yuvOrder;

    colorSpace = E_ISP_COLOR_SPACE_MAX;
    bayerId = E_ISP_PIXEL_BAYERID_MAX;
    yuvOrder = E_ISP_YUV_ORDER_MAX;
    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(1610, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] != NULL)
    {
        pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
        CamOsMutexLock(pDevLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_INF(1619, "chn%d of dev%d has been closed\n", chn, 0);
        }
        else if (!pChnData->enable)
        {
            ISP_INF(1625, "not enable yet\n");
        }
        else
        {
            DRV_ISP_GetColorSpaceAndYuvOrder(pChnData->inData.format, &colorSpace, &bayerId, &yuvOrder);
            if (colorSpace == E_ISP_COLOR_SPACE_BAYER)
            {
                dataOrder = bayerId <= E_ISP_PIXEL_BAYERID_GB ? bayerId : E_ISP_PIXEL_BAYERID_RG;
            }
            else
            {
                dataOrder = (yuvOrder & ~E_ISP_YUV_ORDER_CY_UV) == E_ISP_YUV_ORDER_YC_UV;
            }
            pChnData->datagenCfg.enable = enable != 0;
            pChnData->datagenCfg.width = pChnData->inData.rect.w;
            pChnData->datagenCfg.height = pChnData->inData.rect.h;
            format = pChnData->inData.format;
            pChnData->datagenCfg.dataOrder = dataOrder;
            pChnData->datagenCfg.changeFlag = true;
            pChnData->datagenCfg.yuvIn = format - E_ISP_PIXEL_FRAME_RGB_BAYER_BASE > 59;
        }
        CamOsMutexUnlock(pDevLock);
        return 0;
    }
    ISP_ERR(1612, "null pointer err\n");
    return -1;
}

bool DRV_ISP_IsByPassFifoFull(ISP_ChnData_t *pChnData, ISP_FifoFullStatus_t *pStatus)
{
    ISP_FifoFullType_e eType;

    if (gp_ispModule->fifofullBypass)
    {
        return true;
    }
    if (pStatus->forceReset)
    {
        return false;
    }
    eType = pStatus->eType;
    if (eType == E_ISP_FIFOFULL_TYPE_AFIFO)
    {
        if (pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE)
        {
            return false;
        }
        ISP_WRN(1694, "VIF->ISP FrameMode, bypass.");
        return true;
    }
    if (eType == E_ISP_FIFOFULL_TYPE_FE_TO_BE)
    {
        if (HAL_ISP_AiBnrRingGetBeBackBlockStatus(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, 2) == 0)
        {
            return false;
        }
        ISP_WRN(1703, "FE->BE backblock is enable, bypass.\n");
        return true;
    }
    if (eType != E_ISP_FIFOFULL_TYPE_IPU_TO_BE)
    {
        return false;
    }
    if (HAL_ISP_AiBnrRingGetBeBackBlockStatus(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, 3) == 0)
    {
        return false;
    }
    ISP_WRN(1711, "IPU->BE backblock is enable, bypass.\n");
    return true;
}

void DRV_ISP_ProcessFifoFull(void *pData, void *pParam)
{
    u32 dev = ((ISP_Device_t *)pData)->devId;
    ISP_FifoFullStatus_t *pStatus = pParam;
    ISP_Device_t *pDev = gp_ispModule->ispHwDev[dev];
    ISP_ChnData_t *pChnData;
    bool ringMode;

    if (pDev == NULL)
    {
        ISP_ERR(1729, "null pointer err\n");
        return;
    }
    pChnData = pDev->pChnData[0];
    if (pChnData == NULL)
    {
        ISP_ERR(1732, "null pointer err\n");
        return;
    }
    if (!DRV_ISP_IsByPassFifoFull(pChnData, pStatus))
    {
        ringMode = DRV_ISP_AiBnrRingMode(pChnData);
        ISP_ERR(1743, "fifofull type=%d, afifoId=%d\n", pStatus->eType, pStatus->afifoId);
        HAL_ISP_ShowDebugLog(gp_ispModule->ispHwDev[dev]->halHnd);
        if (pChnData->acktieMask & 1)
        {
            g_miSysInternalApis.mi_sys_SetDevPassDoCmdqReset(pDev->miHnd, ringMode ? 0 : 2);
        }
        else
        {
            CamOsMutexLock(&pDev->devLock);
            DRV_ISP_CmdqSwitchMode(dev, E_ISP_CMDQ_MODE_RIU, NULL);
            HAL_ISP_FifoFullReset(gp_ispModule->ispHwDev[dev]->halHnd, pStatus->afifoId, pChnData);
            if (ringMode)
            {
                MI_IPU_GetInternalApis()->MI_IPU_IMPL_Reset();
            }
            DRV_ISP_CmdqRestoreMode(dev);
            CamOsMutexUnlock(&pDev->devLock);
        }
    }
    pStatus->inProcess = 0;
}

void DRV_ISP_ProcessSkipFrame(void *pData, void *pParam)
{
    int i;
    u32 dev;
    ISP_ChnData_t *pChnData;
    CamOsMutex_t *pDevLock;

    dev = ((ISP_Device_t *)pData)->devId;
    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(1784, "null pointer err\n");
        return;
    }
    pDevLock = &gp_ispModule->ispHwDev[dev]->devLock;
    CamOsMutexLock(pDevLock);
    for (i = 0; i < 8; i++)
    {
        pChnData = gp_ispModule->ispHwDev[dev]->pChnData[i];
        if (pChnData != NULL && pChnData->enable && DRV_ISP_AiBnrRingMode(pChnData) && !pChnData->aibnrData.debugData->ringDebugInfo.skipIsrIgnore)
        {
            DRV_ISP_CmdqSwitchMode(dev, E_ISP_CMDQ_MODE_RIU, NULL);
            DRV_ISP_AiBnrRingDoSkipFrame(pChnData, (u32)pParam);
            DRV_ISP_CmdqRestoreMode(dev);
        }
    }
    CamOsMutexUnlock(pDevLock);
}

void DRV_ISP_ProcessWaitFrame(void *pData, void *pParam)
{
    int i;
    u32 dev;
    ISP_ChnData_t *pChnData;
    CamOsMutex_t *pDevLock;

    dev = ((ISP_Device_t *)pData)->devId;
    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(1815, "null pointer err\n");
        return;
    }
    pDevLock = &gp_ispModule->ispHwDev[dev]->devLock;
    CamOsMutexLock(pDevLock);
    for (i = 0; i < 8; i++)
    {
        pChnData = gp_ispModule->ispHwDev[dev]->pChnData[i];
        if (pChnData != NULL && pChnData->enable && DRV_ISP_AiBnrRingMode(pChnData) && !pChnData->aibnrData.debugData->ringDebugInfo.waitIsrIgnore)
        {
            DRV_ISP_CmdqSwitchMode(dev, E_ISP_CMDQ_MODE_RIU, NULL);
            DRV_ISP_AiBnrRingDoWaitFrame(pChnData, 0);
            DRV_ISP_CmdqRestoreMode(dev);
        }
    }
    CamOsMutexUnlock(pDevLock);
}

void DRV_ISP_ProcessBeFrameDone(void *pData, void *pParam)
{
    u32 dev;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    ISP_IrqWqParam_t irqParam;

    irqParam.pParam = pParam;
    dev = ((ISP_Device_t *)pData)->devId;
    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(1845, "null pointer err\n");
        return;
    }
    CamOsMutexLock(&pDev->devLock);
    pChnData = gp_ispModule->ispHwDev[dev]->pChnData[irqParam.field.doneChn];
    if (pChnData != NULL && pChnData->enable)
    {
        pChnData->aibnrData.ringData.canSwitchToLegacy = irqParam.field.idle != 0;
        if (irqParam.field.feLine != 0 && irqParam.field.feLine != pChnData->aibnrData.height)
        {
            pChnData->aibnrData.ringData.canSwitchToLegacy = false;
        }
        if (DRV_ISP_LogGetPoint(E_ISP_LOG_FLOW_BE_DONE))
        {
            ISP_INF(1867, "chn: %d, idle: %d, feline: %d\n", irqParam.field.doneChn, irqParam.field.idle, irqParam.field.feLine);
        }
    }
    CamOsMutexUnlock(&pDev->devLock);
}

void DRV_ISP_ProcessIpuOverflow(MI_IPU_AiIspRingOverFlowInfo_t *pstOverFlowInfo)
{
    ISP_THREAD_WORK_CALLBACK_FP fpCB;
    void *pData;
    ISP_Device_t *pDev;

    pDev = gp_ispModule->ispHwDev[0];
    ISP_ERR(1884, "chn=%u, rx pipe=%u, ipu pipe=%u, rx idx=%u, ipu idx=%u\n", pstOverFlowInfo->eRxChnId, pstOverFlowInfo->u32RxPipeId, pstOverFlowInfo->u32IpuPipeId, pstOverFlowInfo->u32RxFrameIndex, pstOverFlowInfo->u32IpuFrameIndex);
    if (pDev->fifofullStatus.inProcess)
    {
        return;
    }
    fpCB = pDev->callbackParam[E_ISP_CALLBACK_TYPE_FIFO_FULL].fpCB;
    pDev->fifofullStatus.eType = E_ISP_FIFOFULL_TYPE_FE_TO_IPU;
    pDev->fifofullStatus.afifoId = -1;
    pData = pDev->callbackParam[E_ISP_CALLBACK_TYPE_FIFO_FULL].pData;
    if (fpCB != NULL && pData != NULL && DRV_ISP_ThreadWqAdd(&pDev->threadWorkPool, fpCB, pData, &pDev->fifofullStatus) == -1)
    {
        ISP_ERR(1904, "sensor isr add wq fail, fpCB:0x%px, pData:0x%px, (workNum:%d,max:%d), workCnt:%d, funCnt:%d, timeoutCnt:%d\n", fpCB, pData, pDev->threadWorkPool.workNum.nCounter, 32, pDev->threadWorkPool.threadWorkCounter, pDev->threadWorkPool.threadFuncCounter, pDev->threadWorkPool.threadTimeoutCounter);
    }
}

bool DRV_ISP_CanSwitchToLegacy(u32 dev, u32 chn)
{
    bool ret;
    ISP_ChnData_t *pChnData;
    CamOsMutex_t *pDevLock;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(1921, "dev=%d or chn=%d out of range\n", dev, chn);
        return true;
    }
    if (gp_ispModule->ispHwDev[0] != NULL)
    {
        pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
        CamOsMutexLock(pDevLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ret = 0;
            ISP_ERR(1930, "chn%d of dev%d has not been created\n", chn, 0);
        }
        else
        {
            ret = pChnData->aibnrData.ringData.canSwitchToLegacy;
        }
        CamOsMutexUnlock(pDevLock);
        return ret;
    }
    ISP_ERR(1923, "null pointer err\n");
    return true;
}

int DRV_ISP_GetRunMode(u32 dev, u32 chn)
{
    int mode;
    ISP_ChnData_t *pChnData;
    CamOsMutex_t *pDevLock;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(1948, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] != NULL)
    {
        pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
        CamOsMutexLock(pDevLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData != NULL)
        {
            mode = pChnData->aibnrData.hwMode;
            CamOsMutexUnlock(pDevLock);
            return mode;
        }
        ISP_ERR(1957, "chn%d of dev%d has not been created\n", chn, 0);
        CamOsMutexUnlock(pDevLock);
        return E_ISP_AI_BNR_RUN_MODE_LEGACY;
    }
    ISP_ERR(1950, "null pointer err\n");
    return -1;
}

int DRV_ISP_FullConfig(ISP_ChnData_t *pChnData, ISP_RunState_e runState)
{
    bool updateIq;
    bool isRealTime;
    u32 dev;
    bool executeIq;
    bool runtime;

    if (pChnData == NULL)
    {
        ISP_ERR(1980, "null pointer err\n");
        return -1;
    }
    dev = pChnData->dev;
    isRealTime = pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE;
    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(1988, "null pointer err\n");
        return -1;
    }
    if (gp_ispModule->ispHwDev[dev]->halHnd == NULL)
    {
        ISP_ERR(1985, "null pointer err\n");
        return -1;
    }
    runtime = false;
    updateIq = false;
    executeIq = false;
    switch (runState)
    {
        case E_ISP_RUN_STATE_INIT:
            updateIq = true;
            break;
        case E_ISP_RUN_STATE_RUNTIME:
            runtime = true;
            updateIq = !(pChnData->ctrlFlag & 2);
            executeIq = true;
            break;
        case E_ISP_RUN_STATE_EXEC_SENSOR:
        case E_ISP_RUN_STATE_SET_AE:
            executeIq = true;
            break;
        case E_ISP_RUN_STATE_SET_AWB:
            updateIq = true;
            executeIq = true;
            break;
        default:
            break;
    }
    pChnData->ipuRun = false;
    if (runtime)
    {
        if (isRealTime)
        {
            DRV_ISP_SensorSwitch(pChnData);
        }
        DRV_ISP_AiDeInit(pChnData, false);
    }
    if (updateIq)
    {
        DRV_ISP_UpdateIq(pChnData, runState);
    }
    if (pChnData->datagenCfg.changeFlag)
    {
        HAL_ISP_DatagenConfig(gp_ispModule->ispHwDev[dev]->halHnd, pChnData);
        pChnData->datagenCfg.changeFlag = false;
    }
    if (runtime)
    {
        DRV_ISP_Y2bInit(pChnData);
        DRV_ISP_RunModeInit(pChnData);
        DRV_ISP_HdrInit(pChnData);
        if (isRealTime)
        {
            DRV_ISP_HdrPipeConfig(pChnData);
            pChnData->actFlag &= ~E_ISP_PIPE_ACTION_REALTIME_HDR_1ST;
        }
        DRV_ISP_LdcInit(pChnData);
        DRV_ISP_RotInit(pChnData);
        DRV_ISP_DnrInit(pChnData);
        DRV_ISP_AiInit(pChnData);
        DRV_ISP_StaRewindPathConfig(pChnData);
    }
    if (runtime || pChnData->configExecutePipe)
    {
        DRV_ISP_Cus3aHdrSwitchSourceUpdate(pChnData);
        DRV_ISP_Cus3aStaConfig(pChnData);
        DRV_ISP_SetAcktie(dev, 0, pChnData->acktieMask);
        DRV_ISP_SetFbcdSwing(pChnData);
        pChnData->configExecutePipe = false;
    }
    if (executeIq)
    {
        DRV_ISP_ConfigFrameIq(pChnData, runState);
        if (pChnData->actFlag & E_ISP_PIPE_ACTION_IQ_INIT_STATE)
        {
            pChnData->actFlag &= ~E_ISP_PIPE_ACTION_IQ_INIT_STATE;
        }
        DRV_ISP_WdrModeChange(pChnData);
        DRV_ISP_WdrConfig(pChnData, pChnData->iqData.excutePerFrmActIdx);
    }
    DRV_ISP_AiForceSetIq(pChnData);
    if (runtime)
    {
        DRV_ISP_DnrUpdate(pChnData);
        if (pChnData->staData.bufPoolHnd != NULL && pChnData->ctrlFlag & 0x37 && pChnData->splitInfo.curWorkSliceId == 0)
        {
            DRV_ISP_StaBufUpdate(pChnData);
        }
        HAL_ISP_StaAssignBufAddr(gp_ispModule->ispHwDev[dev]->halHnd, pChnData->staData.curMiuAddr, 0, pChnData);
    }
    DRV_ISP_AiSetIpuStatus(pChnData);
    return 0;
}

int DRV_ISP_FillChnData(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg)
{
    u32 inWidth;
    u32 inHeight;
    u32 rectX;
    u32 blkNums;
    u32 bufSize;
    u32 refBufSize;
    u32 bnRatio;
    u8 need1stFrameCnt;
    bool isRealTime;
    ISP_SplitBlk_t *pBlks;
    ISP_YuvOrder_e order;

    if (pChnData == NULL)
    {
        ISP_ERR(2159, "null pointer err\n");
        return -1;
    }
    if (pChnCfg == NULL)
    {
        ISP_ERR(2160, "null pointer err\n");
        return -1;
    }
    ISP_INF(2162, "[chn config in] snr:%d, vifch:%u, in x:%d, in y:%d, in w:%d, in h:%d, in format:%d, in precision:%d, in compress:%d, in crc:%d\n", pChnCfg->snrCfg.bindId, pChnCfg->snrCfg.vifChnId, pChnCfg->inCfg.rect.x, pChnCfg->inCfg.rect.y, pChnCfg->inCfg.rect.w, pChnCfg->inCfg.rect.h, pChnCfg->inCfg.format, pChnCfg->inCfg.precision, pChnCfg->inCfg.compressMode, pChnCfg->inCfg.crcMode);
    ISP_INF(2169, "[chn config hdr] type:%d, fusion:%d, exposMask:%d, ringBufRatio:%d\n", pChnCfg->hdrCfg.type, pChnCfg->hdrCfg.fusion, pChnCfg->hdrCfg.exposureMask, pChnCfg->hdrCfg.ringBufRatio);
    ISP_INF(2171, "[chn config ai] aibnr:%d, type:%d, bind:%d, aiwdr:%d\n", pChnCfg->aiCfg.aiBnrType, pChnCfg->aiCfg.aiBnrDesc.chnDesc.aiIspType, pChnCfg->aiCfg.aiBnrRing, pChnCfg->aiCfg.aiWdrType);
    ISP_INF(2173, "[chn config 3dnr] level:%d, bnRatio:%d\n", pChnCfg->dnrCfg.level, pChnCfg->dnrCfg.bnRatio);
    ISP_INF(2174, "[chn config rot] type:%d, extra:%d\n", pChnCfg->rotCfg.type, pChnCfg->rotCfg.extraBuffer);
    ISP_INF(2175, "[chn config ldc] enable:%d (alpha:%d,beta:%d)\n", pChnCfg->ldcCfg.bLdcEnable, pChnCfg->ldcCfg.ldcAttr.alpha, pChnCfg->ldcCfg.ldcAttr.beta);
    ISP_INF(2177, "[config y2b] enable:%d\n", pChnCfg->y2bCfg.bY2bEnable);
    isRealTime = pChnCfg->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnCfg->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE;
    pChnData->inputMode = pChnCfg->inputMode;
    pChnData->configExecutePipe = false;
    pChnData->acktieMask = 0;
    pChnData->actFlag = 0;
    pChnData->snrData.vifChnId = pChnCfg->snrCfg.vifChnId;
    pChnData->frameCount = 0;
    pChnData->swapIdx.swap2Idx = 0;
    pChnData->swapIdx.swap3Idx = 0;
    if (isRealTime)
    {
        pChnData->actFlag = E_ISP_PIPE_ACTION_REALTIME_1ST | E_ISP_PIPE_ACTION_REALTIME_HDR_1ST;
    }
    if (pChnCfg->inCfg.rect.w <= 3840 && pChnCfg->inCfg.rect.h <= 3840)
    {
        rectX = pChnCfg->inCfg.rect.x;
        if (rectX > 63)
        {
            rectX = 0;
        }
        inWidth = IQ_SUBCLIP(pChnCfg->inCfg.rect.w, rectX);
        inHeight = pChnCfg->inCfg.rect.h;
        pChnData->inData.rect.x = pChnCfg->inCfg.rect.x;
        pChnData->inData.rect.y = pChnCfg->inCfg.rect.y;
        pChnData->inData.rect.w = inWidth;
        pChnData->inData.rect.h = inHeight;
    }
    else
    {
        if (isRealTime)
        {
            ISP_ERR(2205, "Not support size in realtime width:%u height:%u", pChnCfg->inCfg.rect.w, pChnCfg->inCfg.rect.h);
            return -1;
        }
        if (DRV_ISP_SplitImage(pChnData, pChnCfg) != 0)
        {
            ISP_ERR(2212, "Not support size width:%u height:%u", pChnCfg->inCfg.rect.w, pChnCfg->inCfg.rect.h);
            return -1;
        }
        pBlks = pChnData->splitInfo.blks;
        inWidth = pBlks->process.w;
        inHeight = pBlks->process.h;
        pChnData->inData.rect.x = 0;
        pChnData->inData.rect.y = 0;
        pChnData->inData.rect.w = inWidth;
        pChnData->inData.rect.h = inHeight;
        pChnData->splitInfo.enable = 1;
        pChnData->splitInfo.oriWidth = pChnCfg->inCfg.rect.w;
        pChnData->splitInfo.oriHeight = pChnCfg->inCfg.rect.h;
        pChnData->splitInfo.curWorkSliceId = 0;
        ISP_INF(2227, "[chn config split] splitRows:%u splitCols:%u sliceW:%u sliceH:%u overlap:%u \n", pChnData->splitInfo.rows, pChnData->splitInfo.cols, pBlks->process.w, pBlks->process.h, pChnCfg->inCfg.overlap);
    }
    blkNums = pChnData->splitInfo.enable != 0 ? pChnData->splitInfo.blkNums : 1;
    pChnData->inData.format = pChnCfg->inCfg.format;
    if ((pChnCfg->inCfg.format < E_ISP_PIXEL_FRAME_RGB_BAYER_BASE || pChnCfg->inCfg.format > E_ISP_PIXEL_FRAME_RGB_BAYER_NUM) && pChnCfg->y2bCfg.bY2bEnable)
    {
        pChnData->inData.format = E_ISP_PIXEL_FRAME_RGB_BAYER_BASE + E_ISP_DATA_PRECISION_16BPP * E_ISP_PIXEL_BAYERID_MAX;
    }
    pChnData->inData.precision = pChnCfg->inCfg.precision;
    pChnData->inData.compressMode = pChnCfg->inCfg.compressMode;
    pChnData->inData.crcMode = pChnCfg->inCfg.crcMode;
    pChnData->inData.vifStaEn = pChnCfg->inCfg.vifStaEn;
    DRV_ISP_Cus3aCheckCtrlFlag(pChnData, pChnCfg);
    DRV_ISP_IqFrameCntInit(pChnData);
    pChnData->y2bData.enable = pChnCfg->y2bCfg.bY2bEnable;
    if (pChnData->y2bData.enable)
    {
        order = E_ISP_YUV_ORDER_NONE;
        DRV_ISP_GetColorSpaceAndYuvOrder(pChnCfg->inCfg.format, NULL, NULL, &order);
        pChnData->y2bData.bSwapYC = order == E_ISP_YUV_ORDER_YC_UV || order == E_ISP_YUV_ORDER_YC_VU;
        pChnData->y2bData.bSwapUV = order == E_ISP_YUV_ORDER_YC_VU || order == E_ISP_YUV_ORDER_CY_VU;
    }
    pChnData->hdrData.type = pChnCfg->hdrCfg.type;
    if (pChnData->hdrData.type == E_ISP_HDR_TYPE_OFF)
    {
        pChnData->hdrData.bufSize = 0;
        pChnData->hdrData.reqSize = 0;
        pChnData->hdrData.ispHdrPipeNum = 1;
        pChnData->hdrData.snrHdrPipeNum = 1;
    }
    else
    {
        pChnData->hdrData.fusion = pChnCfg->hdrCfg.fusion;
        pChnData->hdrData.exposureMask = pChnCfg->hdrCfg.exposureMask;
        pChnData->hdrData.ringBufRatio = 4;
        if (pChnCfg->hdrCfg.ringBufRatio >= 0)
        {
            pChnData->hdrData.ringBufRatio = pChnCfg->hdrCfg.ringBufRatio;
        }
        switch (pChnData->hdrData.type)
        {
            case E_ISP_HDR_TYPE_VC:
            case E_ISP_HDR_TYPE_DOL:
                pChnData->hdrData.ispHdrPipeNum = 2;
                pChnData->hdrData.snrHdrPipeNum = 2;
                break;
            case E_ISP_HDR_TYPE_LI:
                pChnData->hdrData.ispHdrPipeNum = 1;
                pChnData->hdrData.snrHdrPipeNum = 2;
                break;
            case E_ISP_HDR_TYPE_COMP:
            case E_ISP_HDR_TYPE_DCG:
                pChnData->hdrData.ispHdrPipeNum = 1;
                pChnData->hdrData.snrHdrPipeNum = 3;
                break;
            case E_ISP_HDR_TYPE_COMPVS:
                pChnData->hdrData.ispHdrPipeNum = 2;
                pChnData->hdrData.snrHdrPipeNum = 3;
                break;
            default:
                ISP_ERR(2319, "not support type:%d\n", pChnData->hdrData.type);
                break;
        }
        pChnData->hdrData.fbcdMode = true;
        pChnData->hdrData.width = inWidth;
        pChnData->hdrData.height = inHeight;
        pChnData->hdrData.ringMode = (int)pChnData->hdrData.ringBufRatio > 0;
        pChnData->hdrData.onlyLongMode = pChnData->hdrData.exposureMask == 4;
        pChnData->hdrData.bufHeight = inHeight;
        if (pChnData->hdrData.ringMode)
        {
            pChnData->hdrData.bufHeight = (inHeight + pChnData->hdrData.ringBufRatio - 1) / pChnData->hdrData.ringBufRatio;
        }
        if (isRealTime)
        {
            bufSize = ALIGN(HAL_ISP_HdrCalBufSize(pChnCfg->inCfg.precision, inWidth, pChnData->hdrData.bufHeight, true), 64);
            pChnData->hdrData.bufSize = bufSize;
            pChnData->hdrData.reqSize = bufSize;
            if (pChnCfg->hdrCfg.fusion == E_ISP_HDR_FUSION_TYPE_3TO1)
            {
                pChnData->hdrData.reqSize = bufSize * 2;
            }
        }
    }
    pChnData->rotData.type = pChnCfg->rotCfg.type;
    if (pChnData->rotData.type == E_ISP_ROT_TYPE_OFF)
    {
        pChnData->rotData.reqSize = 0;
    }
    else
    {
        pChnData->rotData.width = inWidth;
        pChnData->rotData.height = inHeight;
        pChnData->rotData.pitch = inWidth;
        pChnData->rotData.multiMode = true;
        pChnData->rotData.extraBuffer = pChnCfg->rotCfg.extraBuffer;
        pChnData->rotData.fps = 30;
        pChnData->actFlag |= E_ISP_PIPE_ACTION_ROT_1ST_RESET;
        HAL_ISP_RotCalBufSizeAndParam(isRealTime, &pChnData->rotData);
        pChnData->rotData.reqSize = blkNums * ALIGN(pChnData->rotData.reqSize, 64);
    }
    if (DRV_ISP_AiFillUpdateData(pChnData, pChnCfg) != 0)
    {
        return -1;
    }
    if (pChnCfg->dnrCfg.level == 0)
    {
        pChnData->dnrData.level = 0;
        pChnData->dnrData.histReqSize = 0;
        pChnData->dnrData.refReqSize = 0;
        pChnData->dnrData.motReqSize = 0;
    }
    else
    {
        refBufSize = DRV_ISP_AiBnrGetRefBufSize(pChnData, pChnCfg);
        if (HAL_ISP_IsModuleAfterRot(E_ISP_PIPE_MODULE_DNR) && DRV_ISP_IsRealRot(pChnCfg->rotCfg.type))
        {
            pChnData->dnrData.width = inHeight;
            pChnData->dnrData.height = inWidth;
        }
        else
        {
            pChnData->dnrData.width = inWidth;
            pChnData->dnrData.height = inHeight;
        }
        pChnData->dnrData.pitch = pChnData->dnrData.width;
        pChnData->dnrData.tnrRingMode = true;
        pChnData->dnrData.dnrRingMode = false;
        pChnData->dnrData.level = pChnCfg->dnrCfg.level;
        pChnData->dnrData.ds = E_ISP_DNR_PREHIST_DS_8;
        bnRatio = pChnCfg->dnrCfg.bnRatio;
        if (bnRatio != 1 && bnRatio != 2)
        {
            bnRatio = 1;
        }
        pChnData->dnrData.bnRatio = bnRatio;
        pChnData->actFlag |= E_ISP_PIPE_ACTION_3DNR_1ST_RESET;
        HAL_ISP_DnrCalBufSize(&pChnData->dnrData);
        pChnData->dnrData.histReqSize = ALIGN(pChnData->dnrData.histReqSize, 64);
        pChnData->dnrData.refReqSize = ALIGN(pChnData->dnrData.refReqSize, 64);
        pChnData->dnrData.motReqSize = ALIGN(pChnData->dnrData.motReqSize, 64);
        if (refBufSize != 0 && pChnData->dnrData.refReqSize != 0 && pChnData->dnrData.refReqSize < refBufSize)
        {
            pChnData->dnrData.dnrRingMode = true;
            pChnData->dnrData.refReqSize = ALIGN(refBufSize, 64);
        }
        pChnData->dnrData.histReqSize *= blkNums;
        pChnData->dnrData.refReqSize *= blkNums;
        pChnData->dnrData.motReqSize *= blkNums;
    }
    if (HAL_ISP_IsModuleAfterRot(E_ISP_PIPE_MODULE_WDR) && DRV_ISP_IsRealRot(pChnCfg->rotCfg.type))
    {
        pChnData->wdrData.width = inHeight;
        pChnData->wdrData.height = inWidth;
    }
    else
    {
        pChnData->wdrData.width = inWidth;
        pChnData->wdrData.height = inHeight;
    }
    pChnData->wdrData.pitch = pChnData->wdrData.width;
    if (!DRV_ISP_AiWdrFillUpdateData(pChnData, pChnCfg))
    {
        pChnData->wdrData.preMode = pChnData->enable;
        pChnData->wdrData.mode = E_ISP_WDR_MODE_DELAY;
        pChnData->wdrData.targetMode = E_ISP_WDR_MODE_DELAY;
    }
    pChnData->wdrData.bufNum = 1;
    pChnData->actFlag |= E_ISP_PIPE_ACTION_WDR_1ST_RESET;
    pChnData->wdrData.reqSize = blkNums * ALIGN(HAL_ISP_WdrGetBufferSize(&pChnData->wdrData), 64);
    if (pChnData->ctrlFlag & 7 || DRV_ISP_IsRgbirType(pChnData->inData.format))
    {
        pChnData->staData.bufNum = 2;
        bufSize = ALIGN(HAL_ISP_StaGetMemLayoutSize(gp_ispModule->ispHwDev[pChnData->dev]->halHnd), 16);
        pChnData->staData.reqSize = blkNums * ALIGN(bufSize * pChnData->staData.bufNum, 64);
        pChnData->staData.vifStaCfg = pChnCfg->staCfg.vifStaCfg;
        pChnData->staData.pStaVirtPre = NULL;
        pChnData->staData.skip3aCount = pChnCfg->rotCfg.type != E_ISP_ROT_TYPE_OFF;
    }
    pChnData->ldcData.enable = pChnCfg->ldcCfg.bLdcEnable;
    if (pChnData->ldcData.enable)
    {
        if (HAL_ISP_IsModuleAfterRot(E_ISP_PIPE_MODULE_LDC) && DRV_ISP_IsRealRot(pChnCfg->rotCfg.type))
        {
            pChnData->ldcData.ldcInfo.width = inHeight;
            pChnData->ldcData.ldcInfo.height = inWidth;
        }
        else
        {
            pChnData->ldcData.ldcInfo.width = inWidth;
            pChnData->ldcData.ldcInfo.height = inHeight;
        }
    }
    pChnData->mloadData.reqSize = 0x45e40;
    pChnData->mloadData.bufNum = 9;
    pChnData->cus3aData.inWidth = inWidth;
    pChnData->cus3aData.inHeight = inHeight;
    if (DRV_ISP_IsRealRot(pChnData->rotData.type))
    {
        pChnData->cus3aData.afterRotWidth = inHeight;
        pChnData->cus3aData.afterRotHeight = inWidth;
    }
    else
    {
        pChnData->cus3aData.afterRotWidth = inWidth;
        pChnData->cus3aData.afterRotHeight = inHeight;
    }
    pChnData->cus3aData.pHdrDataRef = &pChnData->hdrData;
    pChnData->cus3aData.earlyAwbDone.doAwbDone = false;
    pChnData->cus3aData.doAeCount = 0;
    pChnData->cus3aData.aeEnable = (pChnData->ctrlFlag & 1) != 0;
    pChnData->cus3aData.awbEnable = (pChnData->ctrlFlag & 2) != 0;
    pChnData->cus3aData.afEnable = (pChnData->ctrlFlag & 4) != 0;
    CamOsMemcpy(&pChnData->cus3aData.aeRect, &pChnData->inData.rect, sizeof(ISP_WindowRect_t));
    CamOsMemcpy(&pChnData->cus3aData.histoRect, &pChnData->inData.rect, sizeof(ISP_WindowRect_t));
    CamOsMemcpy(&pChnData->cus3aData.awbRect, &pChnData->inData.rect, sizeof(ISP_WindowRect_t));
    CamOsMemcpy(&pChnData->cus3aData.afRect, &pChnData->inData.rect, sizeof(ISP_WindowRect_t));
    CamOsMemset(&pChnData->cus3aData.aeRectMax, 0, sizeof(ISP_WindowRect_t));
    CamOsMemset(&pChnData->cus3aData.awbRectMax, 0, sizeof(ISP_WindowRect_t));
    HAL_ISP_StaGetDefaultSource(pChnData);
    if (DRV_ISP_IsRealRot(pChnData->rotData.type))
    {
        pChnData->iqData.width = inHeight;
        pChnData->iqData.height = inWidth;
    }
    else
    {
        pChnData->iqData.width = inWidth;
        pChnData->iqData.height = inHeight;
    }
    pChnData->actFlag |= E_ISP_PIPE_ACTION_IQ_INIT_STATE;
    need1stFrameCnt = pChnCfg->rotCfg.type == E_ISP_ROT_TYPE_OFF ? 1 : 2;
    pChnData->wdrData.need1stFrameCnt = need1stFrameCnt;
    if (pChnData->dnrData.level != 0)
    {
        need1stFrameCnt++;
    }
    pChnData->dnrData.need1stFrameCnt = need1stFrameCnt;
    DRV_ISP_AiBnrSet1stframecnt(pChnData);
    ISP_INF(2582, "need 1st wdr: %u dnr: %u aibnr: %u\n", pChnData->wdrData.need1stFrameCnt, pChnData->dnrData.need1stFrameCnt, DRV_ISP_AiBnrGet1stframecnt(pChnData));
    return 0;
}

int DRV_ISP_AllocBufferForIp(ISP_ChnData_t *pChnData, ISP_ChnConfig_t *pChnCfg)
{
    u32 reqSize;
    u32 histReqSize;
    u32 refReqSize;
    u32 motReqSize;
    u32 bufNum;
    u32 dev;
    ISP_MemAllocator_t *pMemAlloc;
    u32 infoSize;
    char nameBuf[20];

    if (pChnData == NULL)
    {
        ISP_ERR(2593, "null pointer err\n");
        return -1;
    }
    if (pChnCfg == NULL)
    {
        ISP_ERR(2594, "null pointer err\n");
        return -1;
    }
    dev = pChnData->dev;
    reqSize = pChnData->hdrData.reqSize;
    pMemAlloc = &gp_ispModule->ispHwDev[dev]->memAlloc;
    if (reqSize != 0)
    {
        pChnData->hdrData.bufInfo.size = reqSize;
        CamOsMemset(nameBuf, 0, sizeof(nameBuf));
        CamOsSnprintf(nameBuf, 20, "hdr_mem%u", pChnData->chn);
        if (DRV_ISP_AllocLocalBuffer(dev, pMemAlloc, nameBuf, &pChnData->hdrData.bufInfo) != 0)
        {
            DRV_ISP_ReleaseBufferForIp(pChnData);
            return -1;
        }
    }
    reqSize = pChnData->rotData.reqSize;
    if (reqSize != 0)
    {
        pChnData->rotData.bufInfo.size = reqSize;
        CamOsMemset(nameBuf, 0, sizeof(nameBuf));
        CamOsSnprintf(nameBuf, 20, "rot_mem%u", pChnData->chn);
        if (DRV_ISP_AllocLocalBuffer(dev, pMemAlloc, nameBuf, &pChnData->rotData.bufInfo) != 0)
        {
            DRV_ISP_ReleaseBufferForIp(pChnData);
            return -1;
        }
        pChnData->rotData.baseAddr = pChnData->rotData.bufInfo.miuAddr;
    }
    histReqSize = pChnData->dnrData.histReqSize;
    if (histReqSize != 0)
    {
        pChnData->dnrData.histBufInfo.size = histReqSize;
        CamOsMemset(nameBuf, 0, sizeof(nameBuf));
        CamOsSnprintf(nameBuf, 20, "dnr_info0_mem%u", pChnData->chn);
        if (DRV_ISP_AllocLocalBuffer(dev, pMemAlloc, nameBuf, &pChnData->dnrData.histBufInfo) != 0)
        {
            DRV_ISP_ReleaseBufferForIp(pChnData);
            return -1;
        }
        pChnData->dnrData.histRdmaAddr[0] = pChnData->dnrData.histBufInfo.miuAddr;
        pChnData->dnrData.histWdmaAddr[0] = pChnData->dnrData.histBufInfo.miuAddr;
    }
    refReqSize = pChnData->dnrData.refReqSize;
    if (refReqSize != 0)
    {
        pChnData->dnrData.refBufInfo.size = refReqSize;
        CamOsMemset(nameBuf, 0, sizeof(nameBuf));
        CamOsSnprintf(nameBuf, 20, "dnr_info1_mem%u", pChnData->chn);
        if (DRV_ISP_AllocLocalBuffer(dev, pMemAlloc, nameBuf, &pChnData->dnrData.refBufInfo) != 0)
        {
            DRV_ISP_ReleaseBufferForIp(pChnData);
            return -1;
        }
        pChnData->dnrData.refRdmaAddr[0] = pChnData->dnrData.refBufInfo.miuAddr;
        pChnData->dnrData.refWdmaAddr[0] = pChnData->dnrData.refBufInfo.miuAddr;
    }
    motReqSize = pChnData->dnrData.motReqSize;
    if (motReqSize != 0)
    {
        pChnData->dnrData.motBufInfo.size = motReqSize;
        CamOsMemset(nameBuf, 0, sizeof(nameBuf));
        CamOsSnprintf(nameBuf, 20, "dnr_info2_mem%u", pChnData->chn);
        if (DRV_ISP_AllocLocalBuffer(dev, pMemAlloc, nameBuf, &pChnData->dnrData.motBufInfo) != 0)
        {
            DRV_ISP_ReleaseBufferForIp(pChnData);
            return -1;
        }
        pChnData->dnrData.motRdmaAddr[0] = pChnData->dnrData.motBufInfo.miuAddr;
        pChnData->dnrData.motWdmaAddr[0] = pChnData->dnrData.motBufInfo.miuAddr;
    }
    if (DRV_ISP_AiAllocBuffer(pChnData) != 0)
    {
        DRV_ISP_ReleaseBufferForIp(pChnData);
        return -1;
    }
    reqSize = pChnData->wdrData.reqSize;
    if (reqSize != 0)
    {
        pChnData->wdrData.bufInfo.size = reqSize;
        CamOsMemset(nameBuf, 0, sizeof(nameBuf));
        CamOsSnprintf(nameBuf, 20, "wdr_info0_mem%u", pChnData->chn);
        if (DRV_ISP_AllocLocalBuffer(dev, pMemAlloc, nameBuf, &pChnData->wdrData.bufInfo) != 0)
        {
            DRV_ISP_ReleaseBufferForIp(pChnData);
            return -1;
        }
        HAL_ISP_WdrConfigBufLayout(pChnData->wdrData.bufInfo.miuAddr, &pChnData->wdrData.bufLayout);
    }
    reqSize = pChnData->staData.reqSize;
    if (reqSize != 0)
    {
        pChnData->staData.bufInfo.size = reqSize;
        pChnData->staData.bufInfo.cache = true;
        CamOsMemset(nameBuf, 0, sizeof(nameBuf));
        CamOsSnprintf(nameBuf, 20, "sta_mem%u", pChnData->chn);
        if (DRV_ISP_AllocLocalBuffer(dev, pMemAlloc, nameBuf, &pChnData->staData.bufInfo) != 0)
        {
            DRV_ISP_ReleaseBufferForIp(pChnData);
            return -1;
        }
        bufNum = pChnData->staData.bufNum;
        pChnData->staData.bufPoolHnd = DRV_ISP_BufPoolInit(bufNum, pChnData->staData.reqSize / bufNum, pChnData->staData.bufInfo.phyAddr, pChnData->staData.bufInfo.virtAddr, pChnData->staData.bufInfo.miuAddr);
        CamOsMemset(pChnData->staData.staResultRef, 0, sizeof(pChnData->staData.staResultRef));
        if (pChnData->staData.bufPoolHnd == NULL)
        {
            ISP_ERR(2744, "fail to all buf pool for sta\n");
            DRV_ISP_ReleaseBufferForIp(pChnData);
            return -1;
        }
    }
    if (pChnCfg->ldcCfg.bLdcEnable)
    {
        infoSize = 0;
        HAL_ISP_InsideLdcGetInfoSize(gp_ispModule->ispHwDev[dev]->halHnd, &infoSize);
        if (infoSize != 0)
        {
            pChnData->ldcData.ldcInfo.privData = ISP_SYS_MemAlloc(infoSize);
            if (pChnData->ldcData.ldcInfo.privData == NULL)
            {
                ISP_ERR(__LINE__, "alloc mem for ldc info fail\n");
                DRV_ISP_ReleaseBufferForIp(pChnData);
                return -1;
            }
        }
    }
    reqSize = pChnData->mloadData.reqSize;
    if (reqSize == 0)
    {
        return 0;
    }
    pChnData->mloadData.bufInfo.size = reqSize;
    pChnData->mloadData.bufInfo.cache = true;
    CamOsMemset(nameBuf, 0, sizeof(nameBuf));
    CamOsSnprintf(nameBuf, 20, "mload_mem%u", pChnData->chn);
    if (DRV_ISP_AllocLocalBuffer(dev, pMemAlloc, nameBuf, &pChnData->mloadData.bufInfo) == 0)
    {
        pChnData->mloadData.pVirtMloadShd = pChnData->mloadData.bufInfo.virtAddr;
        return 0;
    }
    DRV_ISP_ReleaseBufferForIp(pChnData);
    return -1;
}

int DRV_ISP_ReleaseBufferForIp(ISP_ChnData_t *pChnData)
{
    u32 dev;
    ISP_MemAllocator_t *pMemAlloc;
    void *hnd;

    if (pChnData == NULL)
    {
        ISP_ERR(2790, "null pointer err\n");
        return -1;
    }
    dev = pChnData->dev;
    pMemAlloc = &gp_ispModule->ispHwDev[dev]->memAlloc;
    DRV_ISP_FreeLocalBuffer(dev, pMemAlloc, &pChnData->hdrData.bufInfo);
    DRV_ISP_FreeLocalBuffer(dev, pMemAlloc, &pChnData->rotData.bufInfo);
    DRV_ISP_FreeLocalBuffer(dev, pMemAlloc, &pChnData->dnrData.histBufInfo);
    DRV_ISP_FreeLocalBuffer(dev, pMemAlloc, &pChnData->dnrData.refBufInfo);
    DRV_ISP_FreeLocalBuffer(dev, pMemAlloc, &pChnData->dnrData.motBufInfo);
    DRV_ISP_FreeLocalBuffer(dev, pMemAlloc, &pChnData->staData.bufInfo);
    DRV_ISP_FreeLocalBuffer(dev, pMemAlloc, &pChnData->wdrData.bufInfo);
    DRV_ISP_FreeLocalBuffer(dev, pMemAlloc, &pChnData->mloadData.bufInfo);
    hnd = pChnData->staData.bufPoolHnd;
    if (hnd != NULL)
    {
        DRV_ISP_BufPoolRelease(hnd);
        pChnData->staData.bufPoolHnd = NULL;
        pChnData->staData.bufPoolElmWorking = NULL;
        CamOsMemset(pChnData->staData.staResultRef, 0, sizeof(pChnData->staData.staResultRef));
        pChnData->staData.pStaVirtAligned = NULL;
    }
    DRV_ISP_AiReleaseBuffer(pChnData);
    if (pChnData->ldcData.ldcInfo.privData == NULL)
    {
        return 0;
    }
    ISP_SYS_MemRelease(&pChnData->ldcData.ldcInfo.privData);
    return 0;
}

int DRV_ISP_AllocLocalBuffer(u32 dev, ISP_MemAllocator_t *pMemAlloc, char *pName, ISP_LocalBufInfo_t *pBufInfo)
{
    u32 size;
    void *virtAddr;
    bool cache;
    u32 ret;
    u64 miuAddr;

    miuAddr = 0;
    if (dev != 0)
    {
        ISP_ERR(2841, "dev=%d out of range\n", dev);
        return -1;
    }
    if (pMemAlloc == NULL)
    {
        ISP_ERR(2842, "null pointer err\n");
        return -1;
    }
    if (pBufInfo != NULL)
    {
        size = pBufInfo->size;
        cache = pBufInfo->cache;
        ret = pMemAlloc->alloc(0, (u8 *)pName, size, &miuAddr);
        if (ret != 0)
        {
            ISP_ERR(2851, "fail to alloc mem, alloctor=0x%px, name=%s, size=0x%x, ret=%d\n", pMemAlloc, pName, size, ret);
            return -1;
        }
        virtAddr = pMemAlloc->map(miuAddr, size, cache);
        if (virtAddr != NULL)
        {
            pBufInfo->valid = true;
            pBufInfo->virtAddr = virtAddr;
            pBufInfo->miuAddr = miuAddr;
            pBufInfo->phyAddr = miuAddr;
            ISP_INF(2869, "alloc mem, alloctor=0x%px, name=%s, size=0x%x, miu addr=0x%llx, virt addr=0x%px\n", pMemAlloc, pName, size, miuAddr, virtAddr);
            return 0;
        }
        pMemAlloc->free(0, miuAddr);
        ISP_ERR(2859, "fail to map mem, alloctor=0x%px, name=%s, size=0x%x,miu addr=0x%llx\n", pMemAlloc, pName, size, miuAddr);
        return -1;
    }
    ISP_ERR(2843, "null pointer err\n");
    return -1;
}

int DRV_ISP_FreeLocalBuffer(u32 dev, ISP_MemAllocator_t *pMemAlloc, ISP_LocalBufInfo_t *pBufInfo)
{
    if (pMemAlloc == NULL)
    {
        ISP_ERR(2877, "null pointer err\n");
        return -1;
    }
    if (pBufInfo != NULL)
    {
        if (!pBufInfo->valid)
        {
            return 0;
        }
        ISP_INF(2885, "free mem, size=0x%x, miu addr=0x%llx\n", pBufInfo->size, pBufInfo->miuAddr);
        pMemAlloc->flush_cache(pBufInfo->virtAddr, pBufInfo->size);
        pMemAlloc->unmap(pBufInfo->virtAddr);
        pMemAlloc->free(dev, pBufInfo->miuAddr);
        CamOsMemset(pBufInfo, 0, sizeof(ISP_LocalBufInfo_t));
        return 0;
    }
    ISP_ERR(2878, "null pointer err\n");
    return -1;
}

int DRV_ISP_GetMotionMapSize(u32 dev, u32 chn, u32 *motionMapBufSize)
{
    ISP_ChnData_t *pChnData;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(2901, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] != NULL)
    {
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData->dnrData.level == 0)
        {
            return 0;
        }
        *motionMapBufSize = pChnData->dnrData.histReqSize;
        return 0;
    }
    ISP_ERR(2903, "null pointer err\n");
    return -1;
}

bool DRV_ISP_IsRealRot(ISP_RotType_e type)
{
    if (E_ISP_ROT_TYPE_270_MIRROR < type)
    {
        return false;
    }
    return ((1 << type) & 0xcaU) != 0;
}

bool DRV_ISP_IsRealTimeMode(ISP_InputMode_e mode)
{
    return mode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || mode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE;
}

bool DRV_ISP_IsHdrSingleChn(u32 exposureMask)
{
    return false;
}

void DRV_ISP_MaskIspInput(u32 dev, int pipe, bool enable, bool shadowEn)
{
    HAL_ISP_InputMaskRegShadow(gp_ispModule->ispHwDev[dev]->halHnd, pipe, shadowEn);
    HAL_ISP_InputMask(gp_ispModule->ispHwDev[dev]->halHnd, pipe, enable);
}

void DRV_ISP_SwReset(u32 dev)
{
    HAL_ISP_IspIpSwReset(gp_ispModule->ispHwDev[dev]->halHnd, -1);
    HAL_ISP_IspPipeSwReset(gp_ispModule->ispHwDev[dev]->halHnd, -1);
    HAL_ISP_IspIfSwReset(gp_ispModule->ispHwDev[dev]->halHnd, -1);
    HAL_ISP_SetRawFetchMode(gp_ispModule->ispHwDev[dev]->halHnd, -1, 1);
}

int DRV_ISP_GetHdrInputPipeCount(const ISP_HdrData_t *pHdrData)
{
    return pHdrData->ispHdrPipeNum;
}

void DRV_ISP_MaskIspInputGroup(u32 dev, ISP_ChnData_t *pChnData, bool enable, bool shadowEn)
{
    int i;
    int ispHdrPipeNum;

    ispHdrPipeNum = pChnData->hdrData.ispHdrPipeNum;
    for (i = 0; i < ispHdrPipeNum; i++)
    {
        DRV_ISP_MaskIspInput(dev, i, enable, shadowEn);
    }
}

int DRV_ISP_GetColorSpaceAndYuvOrder(ISP_PixelFormat_e format, ISP_ColorSpace_e *pColor, ISP_BayerId_e *pBayerId, ISP_YuvOrder_e *pOrder)
{
    ISP_ColorSpace_e color;
    ISP_BayerId_e bayer;
    ISP_YuvOrder_e order;

    if (format >= E_ISP_PIXEL_FRAME_RGB_BAYER_BASE && format <= E_ISP_PIXEL_FRAME_RGB_BAYER_NUM)
    {
        color = E_ISP_COLOR_SPACE_BAYER;
        bayer = (format - E_ISP_PIXEL_FRAME_RGB_BAYER_BASE) % 12;
        order = E_ISP_YUV_ORDER_MAX;
    }
    else
    {
        color = E_ISP_COLOR_SPACE_YUV;
        bayer = E_ISP_PIXEL_BAYERID_MAX;
        switch (format)
        {
            case E_ISP_PIXEL_FRAME_YUV422_YUYV:
            case E_ISP_PIXEL_FRAME_ARGB8888:
            case E_ISP_PIXEL_FRAME_ABGR8888:
            case E_ISP_PIXEL_FRAME_BGRA8888:
            case E_ISP_PIXEL_FRAME_ARGB4444:
            case E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            case E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            case E_ISP_PIXEL_FRAME_YUV422_PLANAR:
            case E_ISP_PIXEL_FRAME_YUV420_PLANAR:
            case E_ISP_PIXEL_FRAME_GRAY8:
                order = E_ISP_YUV_ORDER_YC_UV;
                break;
            case E_ISP_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            case E_ISP_PIXEL_FRAME_YUV422_YVYU:
                order = E_ISP_YUV_ORDER_YC_VU;
                break;
            case E_ISP_PIXEL_FRAME_YUV422_UYVY:
                order = E_ISP_YUV_ORDER_CY_UV;
                break;
            case E_ISP_PIXEL_FRAME_YUV422_VYUY:
                order = E_ISP_YUV_ORDER_CY_VU;
                break;
            default:
                ISP_WRN(3079, "not defined support yuv type:%d\n", format);
                order = E_ISP_YUV_ORDER_NONE;
                break;
        }
    }
    if (pColor != NULL)
    {
        *pColor = color;
    }
    if (pBayerId != NULL)
    {
        *pBayerId = bayer;
    }
    if (pOrder != NULL)
    {
        *pOrder = order;
    }
    return 0;
}

bool DRV_ISP_IsYuvType(ISP_PixelFormat_e format)
{
    return format - E_ISP_PIXEL_FRAME_RGB_BAYER_BASE > 59;
}

bool DRV_ISP_IsRgbirType(ISP_PixelFormat_e format)
{
    if (DRV_ISP_IsYuvType(format))
    {
        return false;
    }
    return (format - E_ISP_PIXEL_FRAME_RGB_BAYER_BASE) % 12 - 4 < 8;
}

int DRV_ISP_SetApiFilter(u32 dev, ISP_ApiFilter_t *pFilter)
{
    ISP_Device_t *pDev;

    if (pFilter == NULL)
    {
        ISP_ERR(3153, "null pointer err\n");
        return -1;
    }
    if (dev != 0)
    {
        ISP_ERR(3154, "dev=%d out of range\n", dev);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev != NULL)
    {
        CamOsMutexLock(&pDev->devLock);
        CamOsMemcpy(&pDev->apiFilter, pFilter, sizeof(ISP_ApiFilter_t));
        CamOsMutexUnlock(&pDev->devLock);
        return 0;
    }
    ISP_WRN(3159, "dev%d not create\n", 0);
    return -1;
}

int DRV_ISP_ApiSet(u32 dev, u32 chn, u32 ctrlId, u32 size, void *pData)
{
    int ret;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    ISP_ApiData_u *pApiData = pData;
    bool capture;

    if (pApiData == NULL)
    {
        ISP_ERR(3188, "null pointer err\n");
        return -1;
    }
    if (dev != 0 || chn > 7)
    {
        ISP_ERR(3189, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev != NULL)
    {
        if (pDev->apiFilter.IspApiSet != NULL && pDev->apiFilter.IspApiSet(chn, ctrlId, size, pApiData) != MI_ISP_IQ_ERR_API_NOT_FOUND)
        {
            return 0;
        }
        if (ctrlId == 0x2e08)
        {
            if (size == 3)
            {
                return DRV_ISP_Cus3aSetEnableStatus(0, chn, &pApiData->cus3aEnable);
            }
            ISP_ERR(3208, "input size:%d not match type size:%lld\n", size, (u64)3);
            return -1;
        }
        pChnData = pDev->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_ERR(3216, "chn%d not create\n", chn);
            return -1;
        }
        capture = ctrlId == 0x2e14 || ctrlId == 0x2e16;
        if (!capture)
        {
            CamOsMutexLock(&pDev->devLock);
        }
        ret = 0;
        if (ISP_IS_IQ_CTRL_ID(ctrlId))
        {
            if (!HAL_ISP_DbgGetSkipFuncCfg(0, chn, E_ISP_SKIP_FUNC_ISP_ALGO_CMD))
            {
                ret = ISP_IQ_IF_ApiSet(ctrlId, pChnData->iqData.tIq[pChnData->iqData.iqActIdx].hIq, size, pApiData);
            }
            DRV_ISP_Sync3aSetApi(pChnData, ctrlId, size, pApiData);
        }
        else if (ISP_IS_CUS3A_CTRL_ID(ctrlId))
        {
            ret = DRV_ISP_Cus3aSetApi(pChnData, ctrlId, size, pApiData);
        }
        if (!capture)
        {
            CamOsMutexUnlock(&pDev->devLock);
        }
        return ret;
    }
    ISP_ERR(3194, "dev not create\n");
    return -1;
}

int DRV_ISP_ApiGet(u32 dev, u32 chn, u32 ctrlId, u32 size, void *pData)
{
    int ret;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    ISP_ApiData_u *pApiData = pData;
    int (*apiGet)(u32, u32, u32, void *);

    if (pApiData == NULL)
    {
        ISP_ERR(3261, "null pointer err\n");
        return -1;
    }
    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(3262, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(3267, "dev not create, ctrlid: %u\n", ctrlId);
        return -1;
    }
    pChnData = pDev->pChnData[chn];
    if (pChnData != NULL)
    {
        apiGet = pDev->apiFilter.IspApiGet;
        if (apiGet != NULL && apiGet(chn, ctrlId, size, pApiData) != MI_ISP_IQ_ERR_API_NOT_FOUND)
        {
            return 0;
        }
        CamOsMutexLock(&pDev->devLock);
        if (ISP_IS_IQ_CTRL_ID(ctrlId))
        {
            ISP_IQ_IF_ApiGet(ctrlId, pChnData->iqData.tIq[pChnData->iqData.iqActIdx].hIq, size, pApiData);
        }
        else if (ISP_IS_CUS3A_CTRL_ID(ctrlId))
        {
            ret = DRV_ISP_Cus3aGetApi(pChnData, ctrlId, size, pApiData);
            CamOsMutexUnlock(&pDev->devLock);
            return ret;
        }
        if (ctrlId < 0x1000)
        {
            if (ctrlId != 102)
            {
                ISP_ERR(3316, "unknow ctrl id:%d\n", ctrlId);
                CamOsMutexUnlock(&pDev->devLock);
                return -1;
            }
            if (size != 64)
            {
                ISP_ERR(3310, "input size:%d not match type size:%lld\n", size, (u64)64);
                CamOsMutexUnlock(&pDev->devLock);
                return -1;
            }
            CamOsSnprintf((char *)pApiData->iqfileRoot.strIspRoot, sizeof(pApiData->iqfileRoot.strIspRoot), "%s", DRV_ISP_ModuleGetIspRoot(pChnData->dev));
        }
        CamOsMutexUnlock(&pDev->devLock);
        return 0;
    }
    ISP_ERR(3274, "chn%d not create, ctrlid: %u\n", chn, ctrlId);
    return -1;
}

int DRV_ISP_GetModParaInfoCus3aParam(u32 dev, u32 chn, ISP_ModParaInfoCus3aParam_t *pParam)
{
    ISP_ChnData_t *pChnData;
    u32 fps;
    int histDelayIndex;
    CusAEInfo_t aeInfo;

    memset(&aeInfo, 0, sizeof(aeInfo));
    fps = 0;
    histDelayIndex = 0;
    if (dev != 0 || chn > 7)
    {
        ISP_ERR(3335, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (pParam == NULL)
    {
        ISP_ERR(3336, "null pointer err\n");
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] == NULL)
    {
        ISP_ERR(3341, "dev not create\n");
        return -1;
    }
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
    if (pChnData == NULL)
    {
        ISP_ERR(3348, "chn%d not create\n", chn);
        return -1;
    }
    if (DRV_ISP_Cus3aGetAeStatus(pChnData, &aeInfo) == 0)
    {
        if (DRV_ISP_IsSensorBindValid(pChnData->snrData.bindId))
        {
            DRV_ISP_SensorGetFps(pChnData->snrData.bindId, &fps);
        }
        pParam->snrShutter = aeInfo.Shutter[0];
        if (aeInfo.SensorGain[0] == 0)
        {
            aeInfo.SensorGain[0] = aeInfo.SensorGain[1];
        }
        pParam->snrGain = aeInfo.SensorGain[0];
        pParam->ispGain = aeInfo.IspGain[0];
        pParam->curFps = fps;
        pParam->isoGain = (aeInfo.IspGain[0] * aeInfo.SensorGain[0] + 0x80000) >> 20;
        DRV_ISP_Cus3aGetHistDelayIndex(pChnData, &histDelayIndex);
        pParam->histDelayIndex = histDelayIndex;
        return 0;
    }
    ISP_ERR(3355, "get ae sts err\n");
    return -1;
}

bool DRV_ISP_CheckHwCapabilityHdr(ISP_HDRType_e type, ISP_HDRFusionType_e fusion, u16 exposureMask)
{
    if (fusion == E_ISP_HDR_FUSION_TYPE_2TO1)
    {
        return true;
    }
    switch (type)
    {
        case E_ISP_HDR_TYPE_VC:
        case E_ISP_HDR_TYPE_DOL:
        case E_ISP_HDR_TYPE_COMP:
        case E_ISP_HDR_TYPE_LI:
        case E_ISP_HDR_TYPE_COMPVS:
        case E_ISP_HDR_TYPE_DCG:
            return true;
        default:
            return false;
    }
}

bool DRV_ISP_CheckHwCapabilityRot(ISP_RotType_e type)
{
    return type - E_ISP_ROT_TYPE_90 < 3;
}

bool DRV_ISP_CheckHwCapabilityInputYuvFormat(ISP_PixelFormat_e pixel)
{
    if (pixel != E_ISP_PIXEL_FRAME_YUV422_YUYV)
    {
        return pixel == E_ISP_PIXEL_FRAME_YUV422_UYVY;
    }
    return true;
}

bool DRV_ISP_CheckHwCapabilityInputBayerFormat(ISP_PixelFormat_e pixel)
{
    return pixel - E_ISP_PIXEL_FRAME_RGB_BAYER_BASE < 60;
}

bool DRV_ISP_CheckHwCapabilityOutputFormat(ISP_PixelFormat_e pixel)
{
    if (pixel < E_ISP_PIXEL_FRAME_FBC_420 && ((0x7dc0f >> pixel) << 31) < 0)
    {
        return true;
    }
    return pixel == E_ISP_PIXEL_FRAME_GRAY8;
}

bool DRV_ISP_CheckHwCapabilityInputCompress(ISP_CompressMode_e mode)
{
    return mode == E_ISP_COMPRESS_MODE_TO_8BIT;
}

bool DRV_ISP_CheckHwCapabilityOutputCompress(ISP_CompressMode_e mode)
{
    return mode == E_ISP_COMPRESS_MODE_NONE;
}

bool DRV_ISP_CheckHwCapabilityAi(ISP_AiType_e type)
{
    return type < E_ISP_AI_TYPE_MAX;
}

int DRV_ISP_GetHwCapability(u32 dev, ISP_HwCapability_t *pCap)
{
    if (pCap == NULL)
    {
        return -1;
    }
    pCap->rdmaCap = true;
    pCap->hdrCap = true;
    pCap->rotCap = true;
    pCap->flipCap = true;
    pCap->mirrCap = true;
    pCap->ldcCap = true;
    pCap->y2bCap = false;
    pCap->dnrMaxLevel = 6;
    pCap->outPortCap = 3;
    pCap->inMinWidth = 128;
    pCap->inMaxWidth = 0x2008;
    pCap->inMinHeight = 120;
    pCap->inMaxHeight = 0x2008;
    pCap->inRotMaxHeight = 0xf00;
    pCap->inYuvMinWidth = 16;
    pCap->inYuvMinHeight = 16;
    pCap->outMinWidth = 16;
    pCap->outMinHeight = 16;
    pCap->ops.check_hdr = DRV_ISP_CheckHwCapabilityHdr;
    pCap->ops.check_rot = DRV_ISP_CheckHwCapabilityRot;
    pCap->ops.check_input_bayer_format = DRV_ISP_CheckHwCapabilityInputBayerFormat;
    pCap->ops.check_input_yuv_format = DRV_ISP_CheckHwCapabilityInputYuvFormat;
    pCap->ops.check_output_format = DRV_ISP_CheckHwCapabilityOutputFormat;
    pCap->ops.check_input_compress = DRV_ISP_CheckHwCapabilityInputCompress;
    pCap->ops.check_output_compress = DRV_ISP_CheckHwCapabilityOutputCompress;
    pCap->ops.check_ai = DRV_ISP_CheckHwCapabilityAi;
    return 0;
}

int DRV_ISP_SetModuleClk(u32 dev, int moduleId, int chn, bool enable)
{
    HAL_ISP_SetModuleClk(gp_ispModule->ispHwDev[dev]->halHnd, moduleId, chn, enable);
    return 0;
}

int DRV_ISP_SetModuleMcgGate(u32 dev, int moduleId, int chn, bool enable)
{
    HAL_ISP_SetModuleMcgGate(gp_ispModule->ispHwDev[dev]->halHnd, moduleId, chn, enable);
    return 0;
}

int DRV_ISP_PmPreSuspend(u32 dev)
{
    CamOsMutex_t *pDevLock;

    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(3516, "null pointer err\n");
        return -1;
    }
    pDevLock = &gp_ispModule->ispHwDev[dev]->devLock;
    CamOsMutexLock(pDevLock);
    ISP_INF(3520, "start...\n");
    ISP_INF(3522, "end!\n");
    CamOsMutexUnlock(pDevLock);
    return 0;
}

int DRV_ISP_PmExitSuspend(u32 dev)
{
    CamOsMutex_t *pDevLock;

    if (gp_ispModule->ispHwDev[dev] == NULL)
    {
        ISP_ERR(3533, "null pointer err\n");
        return -1;
    }
    pDevLock = &gp_ispModule->ispHwDev[dev]->devLock;
    CamOsMutexLock(pDevLock);
    ISP_INF(3537, "start...\n");
    ISP_INF(3539, "end!\n");
    CamOsMutexUnlock(pDevLock);
    return 0;
}

int DRV_ISP_PmSuspend(u32 dev)
{
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    void *hnd;
    u32 actFlag;
    int i;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(3553, "null pointer err\n");
        return -1;
    }
    CamOsMutexLock(&pDev->devLock);
    ISP_INF(3557, "start...\n");
    DRV_ISP_CmdqSwitchMode(dev, E_ISP_CMDQ_MODE_RIU, NULL);
    for (i = 0; i < 8; i++)
    {
        pChnData = pDev->pChnData[i];
        if (pChnData != NULL && pChnData->enable)
        {
            actFlag = pChnData->actFlag;
            hnd = pChnData->frameQueueHnd;
            pChnData->snrData.curSnrFid = 0;
            pChnData->actFlag = actFlag | 0x810;
            pChnData->snrData.lastSnrFid = 0;
            DRV_ISP_FrameCtxtRingBufFlush(hnd);
            DRV_ISP_ThreadWookPoolFlush(&pDev->threadWorkPool);
            HAL_ISP_IrqSetEnable(gp_ispModule->ispHwDev[dev]->halHnd, false);
        }
    }
    HAL_ISP_SetModuleClk(gp_ispModule->ispHwDev[dev]->halHnd, -1, -1, false);
    HAL_ISP_SetDefaultClk(gp_ispModule->ispHwDev[dev]->halHnd, false);
    DRV_ISP_ClkOnOff(dev, 0);
    ISP_INF(3588, "end!\n");
    CamOsMutexUnlock(&pDev->devLock);
    return 0;
}

int DRV_ISP_PmResume(u32 dev)
{
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    int i;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(3602, "null pointer err\n");
        return -1;
    }
    CamOsMutexLock(&pDev->devLock);
    ISP_INF(3606, "start...\n");
    DRV_ISP_CmdqSwitchMode(dev, E_ISP_CMDQ_MODE_RIU, NULL);
    DRV_ISP_ClkOnOff(dev, 1);
    HAL_ISP_InitHw(gp_ispModule->ispHwDev[dev]->halHnd);
    HAL_ISP_IrqSetEnable(gp_ispModule->ispHwDev[dev]->halHnd, true);
    HAL_ISP_IspEnable(gp_ispModule->ispHwDev[dev]->halHnd, -1, true);
    DRV_ISP_CmdqClearStatus(dev);
    HAL_ISP_SetModuleClk(gp_ispModule->ispHwDev[dev]->halHnd, -1, -1, true);
    HAL_ISP_SetDefaultClk(gp_ispModule->ispHwDev[dev]->halHnd, true);
    for (i = 0; i < 8; i++)
    {
        pChnData = pDev->pChnData[i];
        if (pChnData != NULL && pChnData->enable)
        {
            pChnData->actFlag |= E_ISP_PIPE_ACTION_IQ_APPLY_BE | E_ISP_PIPE_ACTION_IQ_APPLY_FE;
            if (pChnData->inData.vifStaEn)
            {
                DRV_ISP_WqApplyLastVifDgain(pChnData);
            }
            DRV_ISP_FullConfig(pChnData, E_ISP_RUN_STATE_INIT);
            if (pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE)
            {
                pChnData->actFlag |= E_ISP_PIPE_ACTION_REALTIME_1ST;
            }
            pDev->suspendStatus = false;
        }
    }
    ISP_INF(3651, "end!\n");
    CamOsMutexUnlock(&pDev->devLock);
    return 0;
}

int DRV_ISP_PmResumeNotify(u32 dev)
{
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    int i;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        ISP_ERR(3665, "null pointer err\n");
        return -1;
    }
    CamOsMutexLock(&pDev->devLock);
    ISP_INF(3669, "start...\n");
    for (i = 0; i < 8; i++)
    {
        pChnData = pDev->pChnData[i];
        if (pChnData != NULL && pChnData->enable)
        {
            DRV_ISP_ConfigFrameIq(pChnData, E_ISP_RUN_STATE_SET_AE);
        }
    }
    ISP_INF(3680, "end!\n");
    CamOsMutexUnlock(&pDev->devLock);
    return 0;
}

int DRV_ISP_SwitchSegFe(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    bool isRealTime;
    int ret;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    ISP_ProcFrameInfo_t procFrameInfo;

    memset(&procFrameInfo, 0, sizeof(procFrameInfo));
    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(3727, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(3729, "null pointer err\n");
        return -1;
    }
    if (pCmdQInfo != NULL)
    {
        CamOsMutexLock(&pDev->devLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        pDev->curChn = chn;
        if (pChnData == NULL)
        {
            ISP_ERR(3743, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        isRealTime = pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE;
        CamOsMemset(&procFrameInfo, 0, sizeof(procFrameInfo));
        procFrameInfo.chn = pChnData->chn;
        procFrameInfo.frameId = pChnData->frameCount;
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_BUF, pCmdQInfo);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 0, pChnData->chn);
        HAL_ISP_SetDebugFenceIdMask(gp_ispModule->ispHwDev[0]->halHnd, 3, (s16)pChnCfg->sequenceNum + 1, 0xff);
        if (isRealTime)
        {
            DRV_ISP_SensorSwitch(pChnData);
        }
        DRV_ISP_Y2bInit(pChnData);
        DRV_ISP_RunModeInit(pChnData);
        DRV_ISP_HdrInit(pChnData);
        if (isRealTime)
        {
            DRV_ISP_HdrPipeConfig(pChnData);
            pChnData->actFlag &= ~E_ISP_PIPE_ACTION_REALTIME_HDR_1ST;
        }
        DRV_ISP_RotInit(pChnData);
        DRV_ISP_AiBnrRingFeInit(pChnData, pChnCfg, pCmdQInfo);
        DRV_ISP_Cus3aHdrSwitchSourceUpdate(pChnData);
        DRV_ISP_Cus3aStaConfig(pChnData);
        DRV_ISP_SetAcktie(0, 0, pChnData->acktieMask);
        DRV_ISP_SetFbcdSwing(pChnData);
        if (pChnData->staData.bufPoolHnd != NULL && pChnData->ctrlFlag & 0x37)
        {
            DRV_ISP_StaBufUpdate(pChnData);
            HAL_ISP_StaAssignBufAddr(gp_ispModule->ispHwDev[0]->halHnd, pChnData->staData.curMiuAddr, 0, pChnData);
        }
        DRV_ISP_ConfigFrameIqFE(pChnData, E_ISP_RUN_STATE_RUNTIME);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 1, pChnData->frameCount);
        DRV_ISP_AiSetIpuStatus(pChnData);
        DRV_ISP_CmdqKickOffBuffer(0);
        procFrameInfo.pStaBufRef = pChnData->staData.pStaVirtAligned;
        procFrameInfo.staBufWorkingHnd = pChnData->staData.bufPoolElmWorking;
        ret = DRV_ISP_FrameCtxtRingBufPush(pChnData->frameQueueHnd, &procFrameInfo);
        if (ret < 0)
        {
            ISP_ERR(3823, "push proc frame data error, frame count:%d\n", (u32)(pChnData->frameCount >> 32));
            ret = -1;
        }
        else
        {
            ret = 0;
        }
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
        if (!isRealTime)
        {
            if (pChnData->ctrlFlag & 0xc0 && pChnData->iqData.IqNE0.dummy2 != 219 && pChnData->mloadData.mloadFireResultFe == 0)
            {
                DRV_ISP_CmdqDelay(0, 50000);
            }
            if (pChnData->inData.vifStaEn)
            {
                pChnData->staData.vifStaCfg.pPhyMetaDataAddr = pChnCfg->staCfg.vifStaCfg.pPhyMetaDataAddr;
                pChnData->staData.vifStaCfg.pMetaDataSize = pChnCfg->staCfg.vifStaCfg.pMetaDataSize;
                DRV_ISP_VifStaUpdateBuffer(pChnData);
            }
        }
        DRV_ISP_AiBnrRingFeTrigger(pChnData);
        CamOsMutexUnlock(&pDev->devLock);
        return ret;
    }
    ISP_ERR(3733, "cmdq is null\n");
    return -1;
}

int DRV_ISP_SwitchSegIpu(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    int ret;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(3871, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(3873, "null pointer err\n");
        return -1;
    }
    if (pCmdQInfo != NULL)
    {
        CamOsMutexLock(&pDev->devLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        pDev->curChn = chn;
        if (pChnData == NULL)
        {
            ISP_ERR(3887, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 0, pChnData->chn);
        HAL_ISP_SetDebugFenceIdMask(gp_ispModule->ispHwDev[0]->halHnd, 4, (s16)pChnCfg->sequenceNum + 1, 0xff);
        ret = DRV_ISP_AiBnrRingIpuInit(pChnData, pChnCfg, pCmdQInfo);
        DRV_ISP_CmdqKickOffBuffer(0);
        CamOsMutexUnlock(&pDev->devLock);
        if (ret != 0)
        {
            g_miSysInternalApis.mi_sys_SetDevPassDoCmdqReset(pDev->miHnd, 0);
        }
        return ret;
    }
    ISP_ERR(3877, "cmdq is null\n");
    return -1;
}

int DRV_ISP_SwitchSegBe(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    int ret;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(3920, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(3922, "null pointer err\n");
        return -1;
    }
    if (pCmdQInfo != NULL)
    {
        CamOsMutexLock(&pDev->devLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        pDev->curChn = chn;
        if (pChnData == NULL)
        {
            ISP_ERR(3936, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        pChnData->ipuRun = false;
        pChnData->frameCount++;
        pChnData->metaInfo = pChnCfg->inBufCfg.metaInfo & 0xffffffffffffULL;
        pChnData->aibnrData.type = pChnCfg->aiCfg.aiBnrType;
        pChnData->aibnrData.ipuChn = pChnCfg->aiCfg.aiBnrDesc.ipuChnId;
        ret = DRV_ISP_AiSwitchMode(pChnData, pChnCfg, E_ISP_AI_BNR_RUN_MODE_RING);
        if (ret != 0)
        {
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        DRV_ISP_HdrModeChange(pChnData);
        DRV_ISP_SyncIq(pChnData);
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_BUF, pCmdQInfo);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 0, pChnData->chn);
        HAL_ISP_SetDebugFenceIdMask(gp_ispModule->ispHwDev[0]->halHnd, 5, (s16)pChnCfg->sequenceNum + 1, 0xff);
        if (!(pChnData->ctrlFlag & 2))
        {
            DRV_ISP_UpdateIq(pChnData, E_ISP_RUN_STATE_RUNTIME);
        }
        DRV_ISP_ConfigFrameIq(pChnData, E_ISP_RUN_STATE_RUNTIME);
        DRV_ISP_CmdqKickOffBuffer(0);
        if (pChnData->inputMode != E_ISP_INPUT_MODE_REALTIME_RAW_MODE && pChnData->inputMode != E_ISP_INPUT_MODE_REALTIME_YUV_MODE && pChnData->ctrlFlag & 0xc0 && pChnData->iqData.IqNE0.dummy2 != 219 && pChnData->mloadData.mloadFireResult == 0)
        {
            DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
            DRV_ISP_CmdqDelay(0, 50000);
        }
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_BUF, pCmdQInfo);
        DRV_ISP_LdcInit(pChnData);
        DRV_ISP_DnrInit(pChnData);
        DRV_ISP_DnrUpdate(pChnData);
        DRV_ISP_AiBnrRingBeInit(pChnData, pChnCfg, pCmdQInfo);
        DRV_ISP_StaRewindPathConfig(pChnData);
        DRV_ISP_WdrModeChange(pChnData);
        DRV_ISP_WdrConfig(pChnData, pChnData->iqData.excutePerFrmActIdx);
        if (pChnData->actFlag & E_ISP_PIPE_ACTION_IQ_INIT_STATE)
        {
            pChnData->actFlag &= ~E_ISP_PIPE_ACTION_IQ_INIT_STATE;
        }
        DRV_ISP_AiForceSetIq(pChnData);
        DRV_ISP_AiBnrRingBeTrigger(pChnData);
        DRV_ISP_CmdqKickOffBuffer(0);
        DRV_ISP_InjectBuffer(pChnData);
        CamOsMutexUnlock(&pDev->devLock);
        return 0;
    }
    ISP_ERR(3926, "cmdq is null\n");
    return -1;
}

int DRV_ISP_SwitchSegBeDone(u32 dev, u32 chn)
{
    ISP_ChnData_t *pChnData;
    ISP_ProcFrameInfo_t procFrameInfo;
    void *hnd;
    CamOsMutex_t *pDevLock;

    memset(&procFrameInfo, 0, sizeof(procFrameInfo));
    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(4037, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] != NULL)
    {
        pDevLock = &gp_ispModule->ispHwDev[0]->devLock;
        CamOsMutexLock(pDevLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_ERR(4045, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(pDevLock);
            return -1;
        }
        DRV_ISP_DumpBuffer(pChnData);
        CamOsMemset(&procFrameInfo, 0, sizeof(procFrameInfo));
        if (DRV_ISP_FrameCtxtRingBufPop(pChnData->frameQueueHnd, &procFrameInfo) < 0)
        {
            ISP_ERR(4056, "pop proc frame data fail, frame count:%d\n", (u32)(pChnData->frameCount >> 32));
        }
        else if (procFrameInfo.chn != chn)
        {
            ISP_ERR(4062, "proc frame chn:%d not equal to chn:%d\n", procFrameInfo.chn, chn);
        }
        else
        {
            if (procFrameInfo.pStaBufRef != NULL)
            {
                DRV_ISP_StaHdrBackup(pChnData, procFrameInfo.pStaBufRef, procFrameInfo.frameId);
                DRV_ISP_StaAssignRefHandle(pChnData, procFrameInfo.pStaBufRef);
            }
            DRV_ISP_Sync3aProcessFrameDoneSta(pChnData);
            DRV_ISP_WorkQueueExecute(&pChnData->workQueue, pChnData->frameCount, E_ISP_WORK_QUEUE_PARAM_TYPE_AE_OUTPUT, 1);
            if (pChnData->cus3aData.resumeCus3a)
            {
                DRV_ISP_Cus3aTriggerResumeEvent(pChnData);
                pChnData->cus3aData.resumeCus3a = false;
            }
            DRV_ISP_Cus3aTriggerFrameEvent(pChnData, 0);
            hnd = pChnData->staData.bufPoolHnd;
            if (hnd != NULL && procFrameInfo.staBufWorkingHnd != NULL && DRV_ISP_BufPoolPut(hnd, procFrameInfo.staBufWorkingHnd) != 0)
            {
                ISP_ERR(4095, "put sta buf fail, fId:%lld\n", procFrameInfo.frameId);
            }
        }
        CamOsMutexUnlock(pDevLock);
        return 0;
    }
    ISP_ERR(4039, "null pointer err\n");
    return -1;
}

int DRV_ISP_SwitchSegIpuDone(u32 dev, u32 chn)
{
    return 0;
}

int DRV_ISP_SwitchSegFeDone(u32 dev, u32 chn)
{
    return 0;
}

int DRV_ISP_ProcessSegFeWaitDone(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    bool isRealTime;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;
    ISP_HalHandle_t *hnd;

    if (dev != 0 || chn > 7)
    {
        ISP_ERR(4124, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(4126, "null pointer err\n");
        return -1;
    }
    if (pChnCfg == NULL)
    {
        ISP_ERR(4127, "null pointer err\n");
        return -1;
    }
    if (pCmdQInfo == NULL)
    {
        ISP_WRN(4131, "pCmdQInfo is null\n");
    }
    CamOsMutexLock(&pDev->devLock);
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
    if (pChnData == NULL)
    {
        ISP_ERR(4139, "chn%d of dev%d has not been created\n", chn, 0);
        CamOsMutexUnlock(&pDev->devLock);
        return -1;
    }
    isRealTime = pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE;
    DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
    HAL_ISP_CmdqIrqForceTrigger(gp_ispModule->ispHwDev[0]->halHnd, E_ISP_CMDQ_IRQ_FE_FRAME_DONE, false);
    HAL_ISP_CmdqIrqClear(gp_ispModule->ispHwDev[0]->halHnd, E_ISP_CMDQ_IRQ_FE_FRAME_DONE);
    if (isRealTime)
    {
        hnd = gp_ispModule->ispHwDev[0]->halHnd;
        HAL_ISP_AiBnrRingFeSetMiscDone(hnd, HAL_ISP_StaSourceInBe(pChnData));
    }
    DRV_ISP_MaskIspInputGroup(0, pChnData, false, true);
    if (isRealTime)
    {
        if (pChnData->hdrData.ispHdrPipeNum > 1)
        {
            HAL_ISP_SetPipeAutoTriggerSelect(gp_ispModule->ispHwDev[0]->halHnd, 1, 1);
        }
        if (HAL_ISP_StaSourceInBe(pChnData))
        {
            HAL_ISP_StaPollingDone(gp_ispModule->ispHwDev[0]->halHnd, pChnData, false);
        }
    }
    DRV_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_FE_FRAME_DONE, false, false);
    HAL_ISP_SetDebugFenceIdMask(gp_ispModule->ispHwDev[0]->halHnd, 3, (s16)pChnCfg->sequenceNum + 1, 0xff00);
    HAL_ISP_AiBnrRingFeSetMiscDone(gp_ispModule->ispHwDev[0]->halHnd, false);
    if (isRealTime && pChnData->hdrData.ispHdrPipeNum > 1)
    {
        HAL_ISP_SetPipeAutoTriggerSelect(gp_ispModule->ispHwDev[0]->halHnd, 1, 2);
        HAL_ISP_SetRawStoreMode(gp_ispModule->ispHwDev[0]->halHnd, 0, 1);
    }
    DRV_ISP_MaskIspInputGroup(0, pChnData, true, false);
    CamOsMutexUnlock(&pDev->devLock);
    return 0;
}

int DRV_ISP_ProcessSegIpuWaitDone(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    int ret = 0;
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(4195, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(4197, "null pointer err\n");
        return -1;
    }
    if (pChnCfg != NULL)
    {
        if (pCmdQInfo == NULL)
        {
            ISP_WRN(4202, "pCmdQInfo is null\n");
        }
        CamOsMutexLock(&pDev->devLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_ERR(4210, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
        if (DRV_ISP_AiBnrRingBypassIpu(pChnData))
        {
            DRV_ISP_WaitFrameFence(pDev, pChnCfg->sequenceNum);
        }
        else
        {
            ret = MI_IPU_GetInternalApis()->MI_IPU_IMPL_WaitDoneCmdq(pCmdQInfo);
            if (pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE)
            {
                MI_IPU_GetInternalApis()->MI_IPU_IMPL_SetBackPressureBypass(0, 1, pCmdQInfo, 1);
            }
        }
        HAL_ISP_SetDebugFenceIdMask(gp_ispModule->ispHwDev[0]->halHnd, 4, (s16)pChnCfg->sequenceNum + 1, 0xff00);
        CamOsMutexUnlock(&pDev->devLock);
        if (ret != 0)
        {
            ISP_ERR(__LINE__, "[%d]wait ipu fail, ret=%d\n", chn, ret);
            g_miSysInternalApis.mi_sys_SetDevPassDoCmdqReset(pDev->miHnd, 0);
            return -1;
        }
        return 0;
    }
    ISP_ERR(4198, "null pointer err\n");
    return -1;
}

int DRV_ISP_ProcessSegBeWaitDone(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    ISP_Device_t *pDev;
    ISP_ChnData_t *pChnData;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(4247, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    pDev = gp_ispModule->ispHwDev[0];
    if (pDev == NULL)
    {
        ISP_ERR(4249, "null pointer err\n");
        return -1;
    }
    if (pChnCfg != NULL)
    {
        if (pCmdQInfo == NULL)
        {
            ISP_WRN(4254, "pCmdQInfo is null\n");
        }
        CamOsMutexLock(&pDev->devLock);
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData == NULL)
        {
            ISP_ERR(4262, "chn%d of dev%d has not been created\n", chn, 0);
            CamOsMutexUnlock(&pDev->devLock);
            return -1;
        }
        DRV_ISP_CmdqSwitchMode(0, E_ISP_CMDQ_MODE_CMD, pCmdQInfo);
        HAL_ISP_CmdqIrqForceTrigger(gp_ispModule->ispHwDev[0]->halHnd, E_ISP_CMDQ_IRQ_BE_FRAME_DONE, false);
        HAL_ISP_CmdqIrqClear(gp_ispModule->ispHwDev[0]->halHnd, E_ISP_CMDQ_IRQ_BE_FRAME_DONE);
        if ((pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_RAW_MODE || pChnData->inputMode == E_ISP_INPUT_MODE_REALTIME_YUV_MODE) && HAL_ISP_StaSourceInBe(pChnData))
        {
            HAL_ISP_StaPollingDone(gp_ispModule->ispHwDev[0]->halHnd, pChnData, true);
        }
        DRV_ISP_CmdqAddWaitEvent(0, E_ISP_CMDQ_IRQ_BE_FRAME_DONE, false, false);
        HAL_ISP_SetDebugFenceIdMask(gp_ispModule->ispHwDev[0]->halHnd, 5, (s16)pChnCfg->sequenceNum + 1, 0xff00);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 7, pChnData->chn);
        HAL_ISP_SetDebugFenceId(gp_ispModule->ispHwDev[0]->halHnd, 10, pChnCfg->sequenceNum);
        CamOsMutexUnlock(&pDev->devLock);
        return 0;
    }
    ISP_ERR(4250, "null pointer err\n");
    return -1;
}

int DRV_ISP_ProcessChannel(u32 dev, u32 chn, ISP_ChnConfig_t *pChnCfg, MHAL_CMDQ_CmdqInterface_t *pCmdQInfo)
{
    ISP_ChnData_t *pChnData;
    u32 sliceLoop;
    u32 sliceId;
    ISP_InBufConfig_t inBufCfg;
    ISP_OutConfig_t outCfg[4];
    u32 ret;

    if (dev != 0 || chn >= 8)
    {
        ISP_ERR(4377, "dev=%d or chn=%d out of range\n", dev, chn);
        return -1;
    }
    if (gp_ispModule->ispHwDev[0] == NULL)
    {
        ISP_ERR(4379, "null pointer err\n");
        return -1;
    }
    if (pCmdQInfo != NULL)
    {
        pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
        if (pChnData->splitInfo.enable == 0)
        {
            sliceLoop = 1;
        }
        else
        {
            sliceLoop = pChnData->splitInfo.blkNums;
        }
        ret = 0;
        for (sliceId = 0; sliceId < sliceLoop; sliceId++)
        {
            pChnData->splitInfo.curWorkSliceId = sliceId;
            ret |= DRV_ISP_SliceBuffUpdate(pChnData);
            ret |= DRV_ISP_SwitchChannel(0, chn, pChnCfg, pCmdQInfo);
            ret |= DRV_ISP_CalcOutDmaBuff(pChnData, pChnCfg, outCfg);
            ret |= DRV_ISP_ProcessOutDma(0, chn, pChnCfg, outCfg, pCmdQInfo);
            ret |= DRV_ISP_CalcInDmaBuff(pChnData, pChnCfg, &inBufCfg);
            ret |= DRV_ISP_ProcessInDma(0, chn, pChnCfg, &inBufCfg, pCmdQInfo);
            if (sliceId != sliceLoop - 1)
            {
                ret |= DRV_ISP_ProcessWaitDone(0, chn, pChnCfg, pCmdQInfo);
            }
        }
        return ret;
    }
    ISP_ERR(4383, "cmdq is null\n");
    return -1;
}
