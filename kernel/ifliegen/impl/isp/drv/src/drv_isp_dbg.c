#include "isp_macros.h"
#include "isp_poll.h"

int DRV_ISP_DbgWqDump(int argc, char **argv)
{
    ISP_ChnData_t *pChData;

    pChData = gp_ispModule->ispHwDev[0]->pChnData[CamOsStrtoul(argv[1], NULL, 10)];
    if (pChData == NULL)
    {
        CamOsPrintf("ISP not init\n");
        return -1;
    }
    DRV_ISP_WorkQueueDump(&pChData->workQueue);
    return 0;
}

int DRV_ISP_DbgFifoFull(int argc, char **argv)
{
    ISP_Device_t *pDev = gp_ispModule->ispHwDev[0];
    static ISP_FifoFullStatus_t status;

    if (CamOsStrncmp(argv[1], "reset", CamOsStrlen(argv[1])) == 0)
    {
        if (pDev != NULL)
        {
            status = pDev->fifofullStatus;
            status.forceReset = true;
            DRV_ISP_ThreadWqAdd(&pDev->threadWorkPool, pDev->callbackParam[E_ISP_CALLBACK_TYPE_FIFO_FULL].fpCB, pDev->callbackParam[E_ISP_CALLBACK_TYPE_FIFO_FULL].pData, &status);
        }
    }
    else if (CamOsStrncmp(argv[1], "bypass", CamOsStrlen(argv[1])) == 0)
    {
        gp_ispModule->fifofullBypass = !gp_ispModule->fifofullBypass;
        CamOsPrintf("fifofullBypass: %d\n", gp_ispModule->fifofullBypass);
    }
    return 0;
}

int DRV_ISP_DbgWorkPoolStatus(int argc, char **argv)
{
    int i;
    ISP_Device_t *pDev;

    pDev = gp_ispModule->ispHwDev[0];
    i = CamOsAtomicRead(&pDev->threadWorkPool.workNum);
    CamOsPrintf("workNum:%d, wIdx:%d, rIdx:%d, workCnt:%d, funCnt:%d, timeoutCnt:%d\n", i, pDev->threadWorkPool.wIdx, pDev->threadWorkPool.rIdx, pDev->threadWorkPool.threadWorkCounter, pDev->threadWorkPool.threadFuncCounter, pDev->threadWorkPool.threadTimeoutCounter);
    for (i = 0; i < 32; i++)
    {
        CamOsPrintf("id:%d, status:%d\n", i, pDev->threadWorkPool.work[i].status);
    }
    return 0;
}

int DRV_ISP_DbgSkipFunc(int argc, char **argv)
{
    u32 dev;
    u32 chn;
    u32 flag;

    dev = CamOsStrtoul(argv[1], NULL, 10);
    chn = CamOsStrtoul(argv[2], NULL, 10);
    flag = CamOsStrtoul(argv[3], NULL, 16);
    HAL_ISP_DbgSetSkipFuncCfg(dev, chn, flag);
    return 0;
}

int DRV_ISP_DbgCus3aDbg(int argc, char **argv)
{
    ISP_ChnData_t *pChnData;
    u32 dev;
    u32 chn;
    u32 ctrl;
    u32 param;

    dev = CamOsStrtoul(argv[1], NULL, 10);
    chn = CamOsStrtoul(argv[2], NULL, 10);
    ctrl = CamOsStrtoul(argv[3], NULL, 10);
    param = CamOsStrtoul(argv[4], NULL, 10);
    pChnData = gp_ispModule->ispHwDev[dev]->pChnData[chn];
    if (pChnData == NULL)
    {
        CamOsPrintf("ISP not init\n");
        return -1;
    }
    if (pChnData->ctrlFlag & 7)
    {
        DRV_ISP_PollTriggerEvent(dev, chn, E_ISP_POLL_EVENT_DBG, param | (ctrl << 16), 1);
        return 0;
    }
    CamOsPrintf("Cus3A is not enable!\n");
    return -1;
}

int DRV_ISP_DbgLogPoint(int argc, char **argv)
{
    int i;
    u32 enable;
    int point;

    enable = CamOsStrtoul(argv[1], NULL, 10);
    for (i = 2; i < argc; i++)
    {
        point = CamOsStrtol(argv[i], NULL, 10);
        DRV_ISP_LogSetPoint(point, enable);
    }
    return 0;
}

int DRV_ISP_DbgLogDebugValue(int argc, char **argv)
{
    int i;
    u32 chn;
    ISP_ChnDebugData_t *pDebugData;

    chn = CamOsStrtoul(argv[1], NULL, 10);
    if ((int)chn >= 8)
    {
        CamOsPrintf("ISP ch %d valid range [0, %d]\n", chn, 7);
        return -1;
    }
    if (argc > 7)
    {
        argc = 8;
    }
    pDebugData = gp_ispModule->pDebugData[0][chn];
    for (i = 2; i < argc; i++)
    {
        pDebugData->debugValue[i - 2] = CamOsStrtoul(argv[i], NULL, 10);
    }
    return 0;
}

char *g_pBufNameMap[14] = {
    "isp_in", "isp_out", "3dnr_ref", "3dnr_mot", "aibnr_in", "aibnr_hdr", "aibnr_out", "aibnr_iir", "aibnr_param", "aibnr_ipu1", "aibnr_ipu2",
    "aibnr_rothdr", "aiwdr_in", "aiwdr_out",
};

int DRV_ISP_DbgShowBuf(int argc, char **argv)
{
    int i;

    CamOsPrintf("  mask  name\n");
    for (i = 0; i < 14; i++)
    {
        CamOsPrintf("0x%04x  %s\n", 1 << (u32)(i & 0xff), g_pBufNameMap[i]);
    }
    return 0;
}

static int _DRV_ISP_DbgBufNameToType(char *bufName)
{
    int i;

    for (i = 0; i < 14; i++)
    {
        if (CamOsStrncmp(bufName, g_pBufNameMap[i], CamOsStrlen(g_pBufNameMap[i])) == 0)
        {
            return i;
        }
    }
    return 14;
}

int DRV_ISP_DbgDumpBuf(int argc, char **argv)
{
    u32 bufType;
    u32 bitMask;
    u32 totalNum;
    int ch;
    ISP_DumpBufInfo_t *pDumpInfo;
    int i;

    bufType = _DRV_ISP_DbgBufNameToType(argv[1]);
    if (bufType == 14)
    {
        bitMask = CamOsStrtoul(argv[1], NULL, 16);
    }
    else
    {
        bitMask = 1 << bufType;
    }
    if (bitMask == 0)
    {
        CamOsPrintf("invalid buf name [%s] or bitmask, echo show_buf to get all buf name and bitmask.\n", argv[1]);
        return -1;
    }
    ch = CamOsStrtoul(argv[2], NULL, 10);
    if (ch >= 8)
    {
        CamOsPrintf("ISP ch %d valid range [0, %d]\n", ch, 7);
        return -1;
    }
    CamOsMutexLock(&gp_ispModule->pDebugData[0][ch]->dumpLock);
    for (i = 0; i < 14; i++)
    {
        if (((1 << (u32)i) & bitMask) != 0)
        {
            pDumpInfo = gp_ispModule->pDebugData[0][ch]->pDumpBufInfo[i];
            if (pDumpInfo == NULL)
            {
                pDumpInfo = ISP_SYS_MemAlloc(sizeof(*pDumpInfo));
                if (pDumpInfo == NULL)
                {
                    CamOsPrintf("alloc pDumpInfo fail\n");
                    break;
                }
                gp_ispModule->pDebugData[0][ch]->pDumpBufInfo[i] = pDumpInfo;
                CamOsMemset(pDumpInfo, 0, sizeof(ISP_DumpBufInfo_t));
            }
            pDumpInfo->chn = ch;
            pDumpInfo->bufName = g_pBufNameMap[i];
            totalNum = CamOsStrtoul(argv[3], NULL, 10);
            pDumpInfo->totalNum = totalNum;
            pDumpInfo->currentNum = totalNum;
            pDumpInfo->dumpFence = CamOsGetTimeInMs();
            CamOsStrncpy(pDumpInfo->filePath, argv[4], CamOsStrlen(argv[4]) + 1);
            if (argc > 5)
            {
                pDumpInfo->oneFile = CamOsStrtoul(argv[5], NULL, 10) != 0;
                if (argc != 6)
                {
                    pDumpInfo->startFrame = CamOsStrtoul(argv[6], NULL, 10);
                }
            }
        }
    }
    CamOsMutexUnlock(&gp_ispModule->pDebugData[0][ch]->dumpLock);
    return 0;
}

int DRV_ISP_DbgInjectBuf(int argc, char **argv)
{
    u32 num;
    u32 ch;
    ISP_InjectBufInfo_t *pInjectInfo;
    int bufType;

    bufType = _DRV_ISP_DbgBufNameToType(argv[1]);
    if (bufType == 14)
    {
        CamOsPrintf("invalid buf name [%s], echo show_buf to get all buf name.\n", argv[1]);
        return -1;
    }
    ch = CamOsStrtoul(argv[2], NULL, 10);
    if (ch >= 8)
    {
        CamOsPrintf("ISP ch %d valid range [0, %d]\n", ch, 7);
        return -1;
    }
    pInjectInfo = gp_ispModule->pDebugData[0][ch]->pInjectBufInfo[bufType];
    if (pInjectInfo == NULL)
    {
        pInjectInfo = ISP_SYS_MemAlloc(sizeof(*pInjectInfo));
        if (pInjectInfo == NULL)
        {
            CamOsPrintf("alloc pInjectInfo fail\n");
            return -1;
        }
        gp_ispModule->pDebugData[0][ch]->pInjectBufInfo[bufType] = pInjectInfo;
        CamOsMemset(pInjectInfo, 0, sizeof(ISP_InjectBufInfo_t));
    }
    CamOsMutexLock(&gp_ispModule->pDebugData[0][ch]->injectLock);
    CamOsStrncpy(pInjectInfo->filePath, argv[4], CamOsStrlen(argv[4]) + 1);
    num = CamOsStrtoul(argv[3], NULL, 10);
    pInjectInfo->count = 0;
    pInjectInfo->num = num;
    if (argc > 5)
    {
        pInjectInfo->loop = CamOsStrtoul(argv[5], NULL, 10) != 0;
        if (argc != 6)
        {
            pInjectInfo->oneFile = CamOsStrtoul(argv[6], NULL, 10) != 0;
            if (argc != 7)
            {
                pInjectInfo->startFrame = CamOsStrtoul(argv[7], NULL, 10);
            }
        }
    }
    CamOsMutexUnlock(&gp_ispModule->pDebugData[0][ch]->injectLock);
    return 0;
}

int DRV_ISP_DbgCtrlParam(int argc, char **argv)
{
    int i;
    u32 chn;
    ISP_AiBnrDebugData_t *pDebugData;

    chn = CamOsStrtoul(argv[1], NULL, 10);
    if ((int)chn >= 8)
    {
        CamOsPrintf("ISP ch %d valid range [0, %d]\n", chn, 7);
        return -1;
    }
    pDebugData = &gp_ispModule->pDebugData[0][chn]->aibnrDebugData;
    for (i = 2; i < argc; i++)
    {
        pDebugData->needUpdate = true;
        pDebugData->userCtrlparam[i - 2] = CamOsStrtol(argv[i], NULL, 10);
    }
    return 0;
}

int DRV_ISP_DbgForceGain(int argc, char **argv)
{
    int pregain;
    ISP_AiBnrDebugData_t *pDebugData;
    u32 chn;

    chn = CamOsStrtoul(argv[1], NULL, 10);
    if ((int)chn >= 8)
    {
        CamOsPrintf("ISP ch %d valid range [0, %d]\n", chn, 7);
        return -1;
    }
    pDebugData = &gp_ispModule->pDebugData[0][chn]->aibnrDebugData;
    pregain = CamOsStrtoul(argv[2], NULL, 10);
    if (pregain > 0)
    {
        pDebugData->pregain = pregain;
    }
    pDebugData->lastPostgain = pDebugData->postgain;
    pDebugData->postgain = CamOsStrtoul(argv[3], NULL, 10);
    return 0;
}

int DRV_ISP_DbgForceOb(int argc, char **argv)
{
    u32 chn;
    ISP_ChnDebugData_t *pDebugData;

    chn = CamOsStrtoul(argv[1], NULL, 10);
    if ((int)chn >= 8)
    {
        CamOsPrintf("ISP ch %d valid range [0, %d]\n", chn, 7);
        return -1;
    }
    pDebugData = gp_ispModule->pDebugData[0][chn];
    pDebugData->aibnrDebugData.ob[0] = CamOsStrtoul(argv[2], NULL, 10);
    pDebugData->aibnrDebugData.ob[1] = CamOsStrtoul(argv[3], NULL, 10);
    pDebugData->aibnrDebugData.ob[2] = CamOsStrtoul(argv[4], NULL, 10);
    return 0;
}

int DRV_ISP_DbgAibnrRingSetFrame(int argc, char **argv)
{
    ISP_ChnData_t *pChnData;
    u32 chn;
    ISP_AiBnrDebugData_t *pDebugData;

    chn = CamOsStrtoul(argv[1], NULL, 10);
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
    if (pChnData == NULL)
    {
        CamOsPrintf("ISP ch%d not init\n", chn);
        return -1;
    }
    pDebugData = pChnData->aibnrData.debugData;
    pDebugData->ringDebugInfo.feFrameId = CamOsStrtol(argv[2], NULL, 10);
    pDebugData->ringDebugInfo.ipuFrameId = CamOsStrtol(argv[3], NULL, 10);
    pDebugData->ringDebugInfo.beFrameId = CamOsStrtol(argv[4], NULL, 10);
    return 0;
}

int DRV_ISP_DbgAibnrRingSetIsrEn(int argc, char **argv)
{
    ISP_ChnData_t *pChnData;
    u32 chn;
    ISP_AiBnrDebugData_t *pDebugData;

    chn = CamOsStrtoul(argv[1], NULL, 10);
    pChnData = gp_ispModule->ispHwDev[0]->pChnData[chn];
    if (pChnData == NULL)
    {
        CamOsPrintf("ISP ch%d not init\n", chn);
        return -1;
    }
    pDebugData = pChnData->aibnrData.debugData;
    pDebugData->ringDebugInfo.skipIsrIgnore = CamOsStrtol(argv[2], NULL, 10) == 0;
    pDebugData->ringDebugInfo.waitIsrIgnore = (int)CamOsStrtol(argv[3], NULL, 10) == 0;
    return 0;
}

ISP_DbgStoreData_t g_dbgStoreList[16] = {
    {.cmd = "wq_dump", .param = {"chnid"}, .call = DRV_ISP_DbgWqDump},
    {.cmd = "fifofull", .param = {"action"}, .call = DRV_ISP_DbgFifoFull},
    {.cmd = "workpool_status", .param = {NULL}, .call = DRV_ISP_DbgWorkPoolStatus},
    {.cmd = "skip_func", .param = {"dev", "chn", "flag"}, .call = DRV_ISP_DbgSkipFunc},
    {.cmd = "cus3a_dbg", .param = {"dev", "chn", "ctrl", "param"}, .call = DRV_ISP_DbgCus3aDbg},
    {.cmd = "log_en", .param = {"enable", "point"}, .call = DRV_ISP_DbgLogPoint},
    {.cmd = "debug", .param = {"chn", "value"}, .call = DRV_ISP_DbgLogDebugValue},
    {.cmd = "show_buf", .param = {NULL}, .call = DRV_ISP_DbgShowBuf},
    {.cmd = "dump_buf", .param = {"bufname", "chnid", "num", "filepath", "#onefile", "#startframe"}, .call = DRV_ISP_DbgDumpBuf},
    {.cmd = "inject_buf", .param = {"bufname", "chnid", "num", "filepath", "#loop", "#onefile", "#startframe"}, .call = DRV_ISP_DbgInjectBuf},
    {.cmd = "ctrlparam", .param = {"chnid", "param"}, .call = DRV_ISP_DbgCtrlParam},
    {.cmd = "force_gain", .param = {"chnid", "pregain", "postgain"}, .call = DRV_ISP_DbgForceGain},
    {.cmd = "force_ob", .param = {"chnid", "ob1", "ob2", "ob3"}, .call = DRV_ISP_DbgForceOb},
    {.cmd = "airing_set_frame", .param = {"chnid", "fe", "ipu", "be"}, .call = DRV_ISP_DbgAibnrRingSetFrame},
    {.cmd = "airing_isr_en", .param = {"chnid", "skip", "wait"}, .call = DRV_ISP_DbgAibnrRingSetIsrEn},
};

void DRV_ISP_DbgShowHelp(ISP_DbgStoreData_t *dbg)
{
    int i;
    char helpBuf[512];

    CamOsSprintf(helpBuf, "\techo %s ", dbg->cmd);
    for (i = 0; dbg->param[i] != NULL; i++)
    {
        CamOsSprintf(helpBuf + CamOsStrlen(helpBuf), "[%s] ", dbg->param[i]);
    }
    CamOsPrintf("%s\n", helpBuf);
}

static void _DRV_ISP_DbgShowUsage(void)
{
    ISP_DbgStoreData_t *pDbgStore;

    CamOsPrintf("\nparams error, usage:\n");
    for (pDbgStore = g_dbgStoreList; pDbgStore->cmd != NULL; pDbgStore++)
    {
        DRV_ISP_DbgShowHelp(pDbgStore);
    }
    CamOsPrintf("ps: param start with '#' means not necessary\n");
}

s32 DRV_ISP_DbgStore(char *buf)
{
    int i;
    int argc;
    int paramNum;
    bool match;
    bool inWord;
    char *argv[24];
    ISP_DbgStoreData_t *pDbgStore;

    memset(argv, 0, sizeof(argv));
    inWord = false;
    argc = 0;
    for (; *buf != 0; buf++)
    {
        if (*buf == ' ')
        {
            inWord = false;
            *buf = 0;
        }
        else if (!inWord)
        {
            if (argc < 24)
            {
                argv[argc] = buf;
                argc++;
            }
            inWord = true;
        }
    }
    match = false;
    for (pDbgStore = g_dbgStoreList; pDbgStore->cmd != NULL && argv[0] != NULL; pDbgStore++)
    {
        if (CamOsStrncmp(argv[0], pDbgStore->cmd, CamOsStrlen(pDbgStore->cmd)) != 0)
        {
            continue;
        }
        for (paramNum = 0; pDbgStore->param[paramNum] != NULL && *pDbgStore->param[paramNum] != '#'; paramNum++)
        {
        }
        if (argc < paramNum + 1)
        {
            break;
        }
        CamOsPrintf("cmd: [%s]\n", argv[0]);
        for (i = 1; i < argc; i++)
        {
            if (i > paramNum)
            {
                CamOsPrintf("%10s%02d = %s\n", pDbgStore->param[paramNum - 1], 1 - paramNum + i, argv[i]);
            }
            else
            {
                CamOsPrintf("%12s = %s\n", pDbgStore->param[i - 1], argv[i]);
            }
        }
        if (pDbgStore->call != NULL)
        {
            pDbgStore->call(argc, argv);
        }
        match = true;
    }
    if (!match)
    {
        _DRV_ISP_DbgShowUsage();
    }
    return 0;
}

int DRV_ISP_AibnrInfoRead(void *m, void *data)
{
    int i;
    int chn;
    CamProcSeqFile_t *s = m;
    ISP_ChnData_t *pChnData = data;
    u8 ipuChn;
    bool ringMode;
    bool bypass;
    u32 aiIspType;
    ISP_AiBnrSourceType_e type;
    ISP_AiBnrBufInfo_t *pBuf;

    if (pChnData->aibnrData.type == E_ISP_AI_BNR_SOURCE_TYPE_NONE && !pChnData->aibnrData.ringMode)
    {
        return 0;
    }
    CamProcSeqPrintf(s, "%5s%7s%6s%8s%10s%8s\n", "Chn", "ipuChn", "Model", "Source", "BindMode", "Bypass");
    chn = pChnData->chn;
    ipuChn = pChnData->aibnrData.ipuChn;
    aiIspType = pChnData->aibnrData.aiDesc.chnDesc.aiIspType;
    type = pChnData->aibnrData.type;
    ringMode = pChnData->aibnrData.ringMode;
    bypass = DRV_ISP_AiBnrRingBypassIpu(pChnData);
    CamProcSeqPrintf(s, "%5d%7d%6d%8d%10d%8d\n", chn, (u32)ipuChn, aiIspType, type, (u32)ringMode, (u32)bypass);
    CamProcSeqPrintf(s, "\n");
    if (pChnData->aibnrData.ringMode)
    {
        CamProcSeqPrintf(s, "%5s%7s%8s%7s%9s%10s%9s\n", "Chn", "FeChn", "IpuChn", "BeChn", "FeFrame", "IpuFrame", "BeFrame");
        CamProcSeqPrintf(s, "%5d%7d%8d%7d%9d%10d%9d\n", pChnData->chn, (u32)pChnData->aibnrData.ringData.fe.chnIndex, (u32)pChnData->aibnrData.ringData.ipu.chnIndex, (u32)pChnData->aibnrData.ringData.be.chnIndex, (u32)pChnData->aibnrData.ringData.fe.frameIndex, (u32)pChnData->aibnrData.ringData.ipu.frameIndex, (u32)pChnData->aibnrData.ringData.be.frameIndex);
        CamProcSeqPrintf(s, "\n");
    }
    CamProcSeqPrintf(s, "%5s%6s%14s%8s%12s%12s%12s%12s%11s%11s%12s%12s\n", "Chn", "Type", "Name", "Mask", "MiuAddr", "VirtAddr", "Size", "FrameSize", "LineSize", "BufHeight", "LastOffset", "CurOffset");
    for (i = 0; i < 8; i++)
    {
        pBuf = &pChnData->aibnrData.buf[i];
        if (pBuf->size != 0)
        {
            CamProcSeqPrintf(s, "%5d  %4d  %12s  %#6x  %#10llx  %#10x  %#10x  %#10x  %9d  %9d  %#10x  %#10x\n", pChnData->chn, i, pBuf->name, 1 << i, pBuf->miuAddr, (u32)pBuf->virtAddr, pBuf->size, pBuf->frameSize, pBuf->lineSize, pBuf->bufHeight, pBuf->lastOffsetAddr, pBuf->offsetAddr);
        }
    }
    CamProcSeqPrintf(s, "\n");
    return 0;
}

ISP_DbgReadData_t g_dbgReadList[2] = {
    {.type = E_ISP_DBG_READ_TYPE_CHANNEL, .title = "AIBNR", .call = DRV_ISP_AibnrInfoRead},
};

int DRV_ISP_DbgRead(int dev, void *m)
{
    int chn;
    ISP_ChnData_t *pChnData;
    ISP_Device_t *pDev;
    ISP_DbgReadData_t *dbg;
    CamProcSeqFile_t *s = m;

    pDev = gp_ispModule->ispHwDev[dev];
    if (pDev == NULL)
    {
        CamProcSeqPrintf(s, "ISP not init.\n");
        return 0;
    }
    for (dbg = g_dbgReadList; dbg->call != NULL; dbg++)
    {
        CamProcSeqPrintf(s, "-------------------------- %s dump [%s] info --------------------------\n", "start", dbg->title);
        if (dbg->type == E_ISP_DBG_READ_TYPE_DEVICE)
        {
            dbg->call(s, pDev);
        }
        else if (dbg->type == E_ISP_DBG_READ_TYPE_CHANNEL)
        {
            for (chn = 0; chn < 8; chn++)
            {
                pChnData = gp_ispModule->ispHwDev[dev]->pChnData[chn];
                if (pChnData != NULL && pChnData->enable)
                {
                    dbg->call(s, pChnData);
                }
            }
        }
        CamProcSeqPrintf(s, "-------------------------- %s dump [%s] info --------------------------\n", "end", dbg->title);
    }
    return 0;
}
