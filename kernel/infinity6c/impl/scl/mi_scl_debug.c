#ifdef MI_SCL_IMPL_C

#define MI_SCL_DEBUG_STRTOUL(str) CamOsStrtoul((const char *)(str), NULL, 10)

#define MI_SCL_DEBUG_CHN_VALID(DevId, ChnId) ((DevId) < MI_SCL_DEV_MAX_NUM && MI_SCL_CHN_CREATED(DevId, ChnId))

static CAM_OS_LIST_HEAD(gDumpTaskList);

static inline MS_S32 _MI_SCL_DEBUG_MiSysAllocByDev(MI_SCL_DEV devId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_S32                    s32Ret       = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *    pstDevRes    = &g_stSclModRes.stDevRes[devId];
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[devId];

    MI_SCL_BUGON(48, phyAddr == NULL);

    if (!pstDevRes->bCreate)
    {
        DBG_ERR(52, "Dev %d, not Create cannot alloc \n", devId);
        return -1;
    }

    s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstDevRes->hMiDev, 0, NULL, pu8Name, u32Size, phyAddr, 0);

    if (pstDevDbgAttr->bProtectBuff == TRUE && strcmp((char *)pu8Name, (char *)pstDevDbgAttr->s8ProtectBuffName) == 0)
    {
        MS_PHYADDR phyprotect = *phyAddr;

        mi_sys_SetMiuProtect(0, 3, pstDevDbgAttr->s8IPClientId, MI_SCL_ALIGN_UP(phyprotect, 0x2000ULL),
                             MI_SCL_ALIGN_DOWN(phyprotect + u32Size, 0x2000ULL), 1);
        pstDevDbgAttr->u32ProtectBuffSize = u32Size;
        pstDevDbgAttr->phyProtectBuff     = phyprotect;
    }

    return s32Ret;
}

static inline MS_S32 _MI_SCL_DEBUG_MiSysFreeByDev(MI_SCL_DEV devId, MS_PHYADDR phyAddr)
{
    MI_SCL_IMPL_DevRes_t *    pstDevRes    = &g_stSclModRes.stDevRes[devId];
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[devId];

    if (!pstDevRes->bCreate)
    {
        DBG_ERR(89, "Dev %d, not Create cannot alloc \n", devId);
        return -1;
    }

    if (pstDevDbgAttr->bProtectBuff == TRUE && phyAddr == pstDevDbgAttr->phyProtectBuff)
    {
        mi_sys_SetMiuProtect(0, 3, pstDevDbgAttr->s8IPClientId, MI_SCL_ALIGN_UP(phyAddr, 0x2000ULL),
                             MI_SCL_ALIGN_DOWN(phyAddr + pstDevDbgAttr->u32ProtectBuffSize, 0x2000ULL), 0);
    }

    return mi_sys_PrivateDevChnHeapFree(pstDevRes->hMiDev, 0, phyAddr);
}

static inline void *_MI_SCL_DEBUG_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static inline void _MI_SCL_DEBUG_MiSysUnMap(void *pVirtAddr)
{
    MI_SCL_BUGON(117, pVirtAddr == NULL);
    mi_sys_UnVmap(pVirtAddr);
}

static inline void _MI_SCL_DEBUG_WriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    struct file * fp = NULL;
    mm_segment_t  fs;
    struct inode *inode = NULL;

    fp = filp_open((const char *)pu8Name, O_RDWR | O_CREAT, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(132, "Open %s Faild ERR=%ld\n", pu8Name, PTR_ERR(fp));
        return;
    }

    inode     = file_inode(fp);
    u32Offset = inode->i_size;

    fs = get_fs();
    set_fs(KERNEL_DS);
    fp->f_op->llseek(fp, u32Offset, SEEK_SET);
    if (kernel_write(fp, pu8Buf, u32Len, &fp->f_pos) != u32Len)
    {
        DBG_ERR(145, "fwrite %s fail\n", pu8Name);
    }
    else
    {
        DBG_WRN(149, "dump file %s ok len%d offset%d\n", pu8Name, u32Len, u32Offset);
    }
    set_fs(fs);
    filp_close(fp, NULL);
}

static inline void _MI_SCL_DEBUG_WriteInTaskFile(MI_SCL_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_U8                     u8PortId    = 0;
    MI_U64                    u64Ts       = 0;
    MI_U32                    u32BuffSize = 0;
    MI_U32                    u32Stride   = 0;
    MI_U16                    u16Height   = 0;
    MI_SYS_PixelFormat_e      ePixel      = 0;
    MI_S32                    s32Ret      = MI_SUCCESS;
    MI_U8                     u8BufferNum = 0, i = 0;
    MI_SYS_BufInfo_t *        pstInputBufInfo = NULL;
    MI_PHY                    phyBuffer[8];
    MI_SCL_IMPL_ModuleRes_t * pstModeRes      = &g_stSclModRes;
    MI_SCL_IMPL_DevRes_t *    pstDevRest      = &pstModeRes->stDevRes[devId];
    MI_SCL_IMPL_ChnRes_t *    pstChnnInfo     = pstModeRes->stDevRes[pstDevRest->devId].pstChnRes[pstInputTask->u32ChnId];
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnnInfo->stChnDbgInfo;

    MI_SCL_GET_TIME_US(u64Ts);

    pstInputBufInfo = pstInputTask->pastInputPortBufInfo[u8PortId];
    if (pstInputBufInfo)
    {
        if (pstInputBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            MI_SYS_FrameData_t *pstFrameData = &pstInputBufInfo->stFrameData;

            u16Height    = pstFrameData->u16Height;
            u32BuffSize  = pstFrameData->u32BufSize;
            ePixel       = pstFrameData->ePixelFormat;
            u32Stride    = pstFrameData->u32Stride[0];
            phyBuffer[0] = pstFrameData->phyAddr[0];
            u8BufferNum  = 1;
        }
        else if (pstInputBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            MI_SYS_FrameDataSubPlane_t *pstSubPlaneFrameData = &pstInputBufInfo->stFrameDataMultiPlane.stSubPlanes[0];

            u16Height   = pstSubPlaneFrameData->u16Height;
            u32BuffSize = pstSubPlaneFrameData->u32BufSize;
            ePixel      = pstSubPlaneFrameData->ePixelFormat;
            u32Stride   = pstSubPlaneFrameData->u16Stride[0];
            u8BufferNum = pstInputBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
            for (i = 0; i < u8BufferNum; i++)
            {
                phyBuffer[i] = pstInputBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0];
            }
        }
        else
        {
            DBG_ERR(215, "buffer type %d not support \n", pstInputBufInfo->eBufType);
            goto EXIT;
        }

        for (i = 0; i < u8BufferNum; i++)
        {
            MI_SCL_IMPL_DumpTaskList_t *pstDumpTaskList = CamOsMemAlloc(sizeof(MI_SCL_IMPL_DumpTaskList_t));

            if (!pstDumpTaskList)
            {
                DBG_ERR(224, "alloc tasklist fail \n");
                goto EXIT;
            }
            memset(pstDumpTaskList, 0, sizeof(MI_SCL_IMPL_DumpTaskList_t));
            sprintf((char *)pstDumpTaskList->FileName, "%s/scl_chn%dinport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv",
                    pstChnDebugInfo->s8DumpFilePath, pstInputTask->u32ChnId, u8PortId, i, u32Stride, u16Height, ePixel,
                    pstInputTask->u16TaskFence, u64Ts);
            pstDumpTaskList->u32BufSize = u32BuffSize;
            pstDumpTaskList->devId      = devId;
            s32Ret = _MI_SCL_DEBUG_MiSysAllocByDev(devId, (MS_U8 *)"mi_scl_dumptaskbuffer", pstDumpTaskList->u32BufSize,
                                                   &pstDumpTaskList->phyBuffAddr);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(240, "alloc fail \n");
                CamOsMemRelease(pstDumpTaskList);
                goto EXIT;
            }
            mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, phyBuffer[i], u32BuffSize);
            CamOsTsemDown(&pstModeRes->stDumpTask_semlock);
            CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
            CamOsTsemUp(&pstModeRes->stDumpTask_semlock);
        }
    }

EXIT:
    pstChnDebugInfo->u16DumpTaskFileNum--;
}

static void _MI_SCL_DEBUG_AddWriteFileList(MI_SCL_DEV DevId, MI_U8 *pFileName, MI_U32 u32BuffSize, MI_PHY phyAddr)
{
    MI_S32                      s32Ret          = MI_SUCCESS;
    MI_SCL_IMPL_ModuleRes_t *   pstModeRes      = &g_stSclModRes;
    MI_SCL_IMPL_DumpTaskList_t *pstDumpTaskList = CamOsMemAlloc(sizeof(MI_SCL_IMPL_DumpTaskList_t));

    if (!pstDumpTaskList)
    {
        DBG_ERR(262, "alloc fail \n");
        return;
    }
    memset(pstDumpTaskList, 0, sizeof(MI_SCL_IMPL_DumpTaskList_t));
    pstDumpTaskList->u32BufSize = u32BuffSize;
    pstDumpTaskList->devId      = DevId;
    memcpy(pstDumpTaskList->FileName, pFileName, strlen((char *)pFileName));
    s32Ret = _MI_SCL_DEBUG_MiSysAllocByDev(DevId, (MS_U8 *)"mi_scl_dumptaskbuffer", u32BuffSize, &pstDumpTaskList->phyBuffAddr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(275, "alloc fail \n");
        CamOsMemRelease(pstDumpTaskList);
        return;
    }
    mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, phyAddr, u32BuffSize);
    CamOsTsemDown(&pstModeRes->stDumpTask_semlock);
    CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
    CamOsTsemUp(&pstModeRes->stDumpTask_semlock);
}

static void _MI_SCL_DEBUG_WriteOutTaskFile(MI_SCL_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_U8                         u8PortId         = 0;
    MI_BOOL                       bDump            = FALSE;
    MI_U64                        u64Ts            = 0;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stSclModRes.pstModuleDbgAttr;
    MI_SCL_IMPL_DevRes_t *        pstDevRest       = &g_stSclModRes.stDevRes[devId];
    MI_SCL_IMPL_ChnRes_t *        pstChnnInfo      = g_stSclModRes.stDevRes[pstDevRest->devId].pstChnRes[pstChnTask->u32ChnId];
    MI_SCL_IMPL_ChnDbgInfo_t *    pstChnDebugInfo  = &pstChnnInfo->stChnDbgInfo;
    MI_SCL_IMPL_OutputRes_t *     pstOutputRes     = CamOsMemAlloc(sizeof(MI_SCL_IMPL_OutputRes_t) * MI_SCL_OUTPUT_PORT_MAX_NUM);

    if (!pstOutputRes)
    {
        DBG_WRN(298, "CamOsMemAlloc fail size %d \n", sizeof(MI_SCL_IMPL_OutputRes_t) * MI_SCL_OUTPUT_PORT_MAX_NUM);
        bDump = TRUE;
        goto EXIT;
    }
    memset(pstOutputRes, 0, sizeof(MI_SCL_IMPL_OutputRes_t) * MI_SCL_OUTPUT_PORT_MAX_NUM);

    MI_SCL_GET_TIME_US(u64Ts);
    MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo(pstChnnInfo, pstChnTask, pstOutputRes);

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBufferInfo = &pstOutputRes[u8PortId].stOutputBufferInfo;

        if (pstChnTask->pastOutputPortBufInfo[u8PortId] && pstOutputBufferInfo->stPlaneBuffInfo[0].phyAddr[0]
            && pstOutputBufferInfo->ePhylayoutType != REALTIME_FRAME_DATA)
        {
            MI_U32                       u32BuffSize  = pstOutputBufferInfo->u32BufSize;
            MI_U32                       u32Stride    = pstOutputBufferInfo->stPlaneBuffInfo[0].u32Stride[0];
            MI_U16                       u16Height    = pstOutputBufferInfo->stBufferRect.u16Height;
            MI_U16                       u16RealHeiht = u16Height;
            MI_U16                       u16Width     = pstOutputBufferInfo->stBufferRect.u16Width;
            MI_SYS_PixelFormat_e         ePixel       = pstOutputBufferInfo->ePixelFormat;
            MI_SCL_IMPL_PortDebugInfo_t *pstOutputPortDebugInfo = &pstChnnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;

            if (pstOutputBufferInfo->ePhylayoutType == RINGBUF_FRAME_DATA && !pstModuleDbgAttr->bEnableMultiRing)
            {
                u16RealHeiht = pstOutputBufferInfo->u16RingBufRealTotalHeight;
            }

            if (!pstChnDebugInfo->bOnlyDumpResChange || pstOutputPortDebugInfo->u16DumpLastW != u16Width
                || pstOutputPortDebugInfo->u16DumpLastH != u16RealHeiht)
            {
                MI_U8 u8FileName[128] = {0};

                if (pstChnDebugInfo->bDumpPort != 0x7fffffff && u8PortId != pstChnDebugInfo->bDumpPort)
                {
                    continue;
                }

                pstOutputPortDebugInfo->u16DumpLastW = u16Width;
                pstOutputPortDebugInfo->u16DumpLastH = u16RealHeiht;

                if (pstOutputBufferInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
                {
                    sprintf((char *)u8FileName, "%s/scl_chn%doutport%d_%dx%d_pixel%d_compress%d_fence%d_%llu.yuv",
                            pstChnDebugInfo->s8DumpFilePath, pstChnTask->u32ChnId, u8PortId, u32Stride, u16Height, ePixel,
                            pstOutputBufferInfo->eCompressMode, pstChnTask->u16TaskFence, u64Ts);
                    _MI_SCL_DEBUG_AddWriteFileList(devId, u8FileName, u32BuffSize,
                                                   pstOutputBufferInfo->stPlaneBuffInfo[0].phyAddr[0]);
                }
                else if (pstOutputBufferInfo->eBufType == E_MI_SYS_BUFDATA_FBC)
                {
                    sprintf((char *)u8FileName, "%s/scl_chn%doutport%d_%dx%d_pixel%d_compress%d_fence%d_Ydata_%llu.yuv",
                            pstChnDebugInfo->s8DumpFilePath, pstChnTask->u32ChnId, u8PortId, u32Stride, u16Height, ePixel,
                            pstOutputBufferInfo->eCompressMode, pstChnTask->u16TaskFence, u64Ts);
                    _MI_SCL_DEBUG_AddWriteFileList(devId, u8FileName, u32BuffSize * 2 / 3,
                                                   pstOutputBufferInfo->stPlaneBuffInfo[0].phyAddr[0]);
                    sprintf((char *)u8FileName, "%s/scl_chn%doutport%d_%dx%d_pixel%d_compress%d_fence%d_Cdata_%llu.yuv",
                            pstChnDebugInfo->s8DumpFilePath, pstChnTask->u32ChnId, u8PortId, u32Stride, u16Height, ePixel,
                            pstOutputBufferInfo->eCompressMode, pstChnTask->u16TaskFence, u64Ts);
                    _MI_SCL_DEBUG_AddWriteFileList(devId, u8FileName, u32BuffSize / 3,
                                                   pstOutputBufferInfo->stPlaneBuffInfo[0].phyAddr[1]);
                    sprintf((char *)u8FileName, "%s/scl_chn%doutport%d_%dx%d_pixel%d_compress%d_fence%d_YHeader_%llu.yuv",
                            pstChnDebugInfo->s8DumpFilePath, pstChnTask->u32ChnId, u8PortId, u32Stride, u16Height, ePixel,
                            pstOutputBufferInfo->eCompressMode, pstChnTask->u16TaskFence, u64Ts);
                    _MI_SCL_DEBUG_AddWriteFileList(devId, u8FileName, pstOutputBufferInfo->u32FbcTableSize[0],
                                                   pstOutputBufferInfo->phyFbcTableAddr[0]);
                    sprintf((char *)u8FileName, "%s/scl_chn%doutport%d_%dx%d_pixel%d_compress%d_fence%d_CHeader_%llu.yuv",
                            pstChnDebugInfo->s8DumpFilePath, pstChnTask->u32ChnId, u8PortId, u32Stride, u16Height, ePixel,
                            pstOutputBufferInfo->eCompressMode, pstChnTask->u16TaskFence, u64Ts);
                    _MI_SCL_DEBUG_AddWriteFileList(devId, u8FileName, pstOutputBufferInfo->u32FbcTableSize[1],
                                                   pstOutputBufferInfo->phyFbcTableAddr[1]);
                }
                bDump = TRUE;
            }
        }
    }

EXIT:
    if (bDump)
    {
        pstChnDebugInfo->u16DumpTaskFileNum--;
    }

    if (pstChnDebugInfo->u16DumpTaskFileNum == 0)
    {
        pstChnDebugInfo->bOnlyDumpResChange = FALSE;
        pstChnDebugInfo->bDumpPort          = 0x7fffffff;
    }

    if (pstOutputRes)
    {
        CamOsMemRelease(pstOutputRes);
    }
}

static inline void _MI_SCL_DEBUG_GetBufCnt(MI_SCL_IMPL_ChnRes_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstChnTask)
{
    MI_U8  u8PortId      = 0;
    MI_U64 u64PtsInterVal = 0;

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstChnTask->pastOutputPortBufInfo[u8PortId])
        {
            MI_SCL_IMPL_PortDebugInfo_t *pstPortDebugInfo = &pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;

            pstPortDebugInfo->u64FinishOutputBufferCnt++;
            if (pstPortDebugInfo->u64FinishOutputBufferCnt == 1)
            {
                mi_sys_RecodeTimeStamp(426, "scl_FirstFrameDone");
            }

            pstPortDebugInfo->u32FrameCntpers++;
            MI_SCL_GET_TIME_US(pstPortDebugInfo->u64DoneFramePts);
            if (CamOsJiffiesDiff((MI_U32)pstPortDebugInfo->u64PerFramePts, (MI_U32)pstPortDebugInfo->u64DoneFramePts) > 1000000)
            {
                MI_U32 u32FrameCnt = pstPortDebugInfo->u32FrameCntpers * 1000000;

                u64PtsInterVal                   = pstPortDebugInfo->u64DoneFramePts - pstPortDebugInfo->u64PerFramePts;
                pstPortDebugInfo->u64PerFramePts = pstPortDebugInfo->u64DoneFramePts;
                pstPortDebugInfo->u16PortFps     = (MI_U64)u32FrameCnt / u64PtsInterVal;
                pstPortDebugInfo->u16FloatFps =
                    ((MI_U64)u32FrameCnt - pstPortDebugInfo->u16PortFps * u64PtsInterVal) * 100 / u64PtsInterVal;
                pstPortDebugInfo->u32FrameCntpers = 0;

                if (pstPortDebugInfo->u16PortFps * 1000 + pstPortDebugInfo->u16FloatFps
                    < pstPortDebugInfo->u16FpsTh * 1000 + pstPortDebugInfo->u16FpsFloatTh)
                {
                    DBG_WRN(448, "chn%d, port %d, curfps %5d.%02d < threshold %5d.%02d\n", pstChnTask->u32ChnId, u8PortId,
                            pstPortDebugInfo->u16PortFps, pstPortDebugInfo->u16FloatFps, pstPortDebugInfo->u16FpsTh,
                            pstPortDebugInfo->u16FpsFloatTh);
                }
            }
        }
    }
}

int MI_SCL_DEBUG_DumpTaskThread(void *param)
{
    struct CamOsListHead_t * pos = NULL, *n = NULL;
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
        {
            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &gDumpTaskList)
            {
                MI_SCL_IMPL_DumpTaskList_t *pstDumpTaskList = CAM_OS_LIST_ENTRY(pos, MI_SCL_IMPL_DumpTaskList_t, stDumpTaskList);
                MI_U8 *pBuffer = _MI_SCL_DEBUG_MiSysMap(pstDumpTaskList->phyBuffAddr, pstDumpTaskList->u32BufSize, FALSE);

                _MI_SCL_DEBUG_WriteFile(pstDumpTaskList->FileName, pBuffer, pstDumpTaskList->u32BufSize, 0);
                _MI_SCL_DEBUG_MiSysUnMap(pBuffer);
                CamOsTsemDown(&pstModuAttr->stDumpTask_semlock);
                CAM_OS_LIST_DEL(&pstDumpTaskList->stDumpTaskList);
                CamOsTsemUp(&pstModuAttr->stDumpTask_semlock);
                _MI_SCL_DEBUG_MiSysFreeByDev(pstDumpTaskList->devId, pstDumpTaskList->phyBuffAddr);
                CamOsMemRelease(pstDumpTaskList);
            }
        }
        CamOsMsSleepInterruptible(100);
    }

    if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &gDumpTaskList)
        {
            MI_SCL_IMPL_DumpTaskList_t *pstDumpTaskList = CAM_OS_LIST_ENTRY(pos, MI_SCL_IMPL_DumpTaskList_t, stDumpTaskList);

            CAM_OS_LIST_DEL(&pstDumpTaskList->stDumpTaskList);
            _MI_SCL_DEBUG_MiSysFreeByDev(pstDumpTaskList->devId, pstDumpTaskList->phyBuffAddr);
            CamOsMemRelease(pstDumpTaskList);
        }
    }

    return 0;
}

inline MI_S32 MI_SCL_DEBUG_CallBackEnterFuncDbg(MI_SCL_IMPL_DbgCBFunc_t *pstPerfStatInfo)
{
    MI_U64 u64IntervalTime = 0;

    pstPerfStatInfo->u64Cnt++;
    if (pstPerfStatInfo->u64CntJiffiesLast == 0)
    {
        pstPerfStatInfo->u64CntJiffiesLast = CamOsGetJiffies();
        MI_SCL_GET_TIME_US(pstPerfStatInfo->u64LastEnterTime);
        pstPerfStatInfo->u64MinIntervalEnterTime[1] = 0xffffffff;
        pstPerfStatInfo->u64MaxIntervalEnterTime[1] = 0;
    }
    else
    {
        MI_SCL_GET_TIME_US(pstPerfStatInfo->u64EnterTime);
        u64IntervalTime                             = pstPerfStatInfo->u64EnterTime - pstPerfStatInfo->u64LastEnterTime;
        pstPerfStatInfo->u64MaxIntervalEnterTime[1] = pstPerfStatInfo->u64MaxIntervalEnterTime[1] < u64IntervalTime
                                                          ? u64IntervalTime
                                                          : pstPerfStatInfo->u64MaxIntervalEnterTime[1];
        pstPerfStatInfo->u64MinIntervalEnterTime[1] = u64IntervalTime;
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

MI_S32 MI_SCL_DEBUG_PrepareInputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                     mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_IMPL_IsrAttr_t *   pstSclIsrAttr   = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    MI_SCL_IMPL_InputRes_t *  pstInputPortRes = &pstChnRes->stInputPortRes[0];

    if (pstChnDebugInfo->bClearBindQ == TRUE)
    {
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_LOOP, 633, "bClearBindQ %d Drop input\n", pstChnDebugInfo->bClearBindQ);
        *pePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    }

    MI_SCL_GET_TIME_US(pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime);
    MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_FUNC_TIME, 640, "Prepare CostTime %llu, Isr->Prepare time %llu \n",
               MI_SCL_TIME_DIFF(pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime, pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime),
               MI_SCL_TIME_DIFF(pstChnDebugInfo->stPrePareFuncDbg.u64EnterTime, pstSclIsrAttr->u64FrameDoneTime));

    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS
        && pstInputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE && pstChnDebugInfo->bClearInputBuffer == TRUE
        && pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_U32 u32BuffSize = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize;
        void * pBuffer     = mi_sys_Vmap(pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0], u32BuffSize, FALSE);

        memset(pBuffer, 0, u32BuffSize);
        mi_sys_UnVmap(pBuffer);
    }

    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_LOOP, 663, "drop task cnt %llu \n", pstChnDebugInfo->u64DropTaskCnt);
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_DEBUG_PrepareOutTaskMetaInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                  mi_sys_TaskPrepareRes_e *pePrePareTaskStatus)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    if (*pePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_LOOP, 692, "drop task cnt %llu \n", pstChnDebugInfo->u64DropTaskCnt);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_EnqueOutputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_TaskStatus_e eTaskStatus)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    MI_SCL_GET_TIME_US(pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime);
    MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_FUNC_TIME, 710, "enque %llu, Prepare->Enque time %llu \n",
               MI_SCL_TIME_DIFF(pstChnDebugInfo->stEnqueFuncDbg.u64DoneTime, pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime),
               MI_SCL_TIME_DIFF(pstChnDebugInfo->stEnqueFuncDbg.u64EnterTime, pstChnDebugInfo->stPrePareFuncDbg.u64DoneTime));

    if (eTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_LOOP, 717, "drop task cnt %llu \n", pstChnDebugInfo->u64DropTaskCnt);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_BarrierInputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstChnRes->stChnDbgInfo;

    MI_SCL_GET_TIME_US(pstChnDbgInfo->stBarierFuncDbg.u64DoneTime);
    MI_SCL_DBG(pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_FUNC_TIME, 734, "Barrier CostTime %llu, Enque->Barrier time %llu \n",
               MI_SCL_TIME_DIFF(pstChnDbgInfo->stBarierFuncDbg.u64DoneTime, pstChnDbgInfo->stBarierFuncDbg.u64EnterTime),
               MI_SCL_TIME_DIFF(pstChnDbgInfo->stBarierFuncDbg.u64EnterTime, pstChnDbgInfo->stEnqueFuncDbg.u64DoneTime));

    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_DEBUG_DequeInputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_IMPL_InputRes_t *  pstInputPortRes = &pstChnRes->stInputPortRes[0];

    if (pstInputPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE && pstChnDebugInfo->u16DumpTaskFileNum)
    {
        _MI_SCL_DEBUG_WriteInTaskFile(pstChnRes->devId, pstInputTask);
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_SCL_DEBUG_CheckOutputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                           mi_sys_TaskStatus_e eStatus)
{
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;

    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        if (pstChnDebugInfo->u16DumpTaskFileNum)
        {
            _MI_SCL_DEBUG_WriteOutTaskFile(pstChnRes->devId, pstOutputTask);
        }
    }
    else if (eStatus == E_MI_SYS_TASK_DROP)
    {
        pstChnDebugInfo->u64DropTaskCnt++;
        MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_LOOP, 783, "Drop task cnt %llu \n", pstChnDebugInfo->u64DropTaskCnt);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_DequeOutputTask(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_PORT               u8PortId        = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_S32                    s32Ret          = MI_SUCCESS;

    _MI_SCL_DEBUG_GetBufCnt(pstChnRes, pstOutputTask);

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] && !pstOutputTask->bRewindOutputPortBuf[u8PortId]
            && pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            MI_SCL_IMPL_OutputRes_t *    pstSclOutputPortRes = &pstChnRes->stOutputPortRes[u8PortId];
            MI_SYS_FrameData_t *         pstFrameData        = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;
            MI_SCL_IMPL_PortDebugInfo_t *pstPortDebugInfo    = &pstSclOutputPortRes->stPortDebugInfo;
            MI_U64 u64PtsInterval = pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts - pstPortDebugInfo->u64LastPts;

            if ((pstPortDebugInfo->u64PtsIntervalMaxUs && u64PtsInterval > pstPortDebugInfo->u64PtsIntervalMaxUs)
                || u64PtsInterval < pstPortDebugInfo->u64PtsIntervalMinUs)
            {
                DBG_WRN(818, "Dev %d chn%d port %d, Pts IntervalTh(%llu, %llu), cur Pts %llu, over range \n", pstChnRes->devId,
                        pstOutputTask->u32ChnId, u8PortId, pstPortDebugInfo->u64PtsIntervalMaxUs,
                        pstPortDebugInfo->u64PtsIntervalMinUs, u64PtsInterval);
            }
            pstPortDebugInfo->u64LastPts = pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts;
            MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, 829,
                       "scl realpass free port %d, addr[0x%llx, 0x%llx, 0x%llx] \n", u8PortId, pstFrameData->phyAddr[0],
                       pstFrameData->phyAddr[1], pstFrameData->phyAddr[2]);
        }
    }

    MI_SCL_GET_TIME_US(pstChnDebugInfo->stDequeFuncDbg.u64DoneTime);
    MI_SCL_DBG(pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_FUNC_TIME, 837, "deque output CostTime %llu, Barrier->Deque time %llu \n",
               MI_SCL_TIME_DIFF(pstChnDebugInfo->stDequeFuncDbg.u64DoneTime, pstChnDebugInfo->stDequeFuncDbg.u64EnterTime),
               MI_SCL_TIME_DIFF(pstChnDebugInfo->stDequeFuncDbg.u64EnterTime, pstChnDebugInfo->stBarierFuncDbg.u64DoneTime));

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_DumpCmdqTimeOutInfo(MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_U8                     u8CmdIndex    = 0;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];

    for (u8CmdIndex = 0; u8CmdIndex < 1; u8CmdIndex++)
    {
        MI_SCL_IMPL_CallusermodeCfg_t *pstCmdqTimeoutDbgCfg = &pstDevDbgAttr->stCmdqTimeoutDbgCfg[u8CmdIndex];

        if (pstCmdqTimeoutDbgCfg->bEnable == TRUE)
        {
            char  s8TempKeyword[128] = {0};
            char  s8TempCmdLine[128] = {0};
            char *argv[]             = {s8TempKeyword, "-c", s8TempCmdLine, NULL};
            char *envp[]             = {"HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib", NULL};

            CamOsSnprintf(s8TempKeyword, sizeof(s8TempKeyword), "%s", "/bin/sh");
            CamOsSnprintf(s8TempCmdLine, sizeof(s8TempCmdLine), "%s %s %s %s", pstCmdqTimeoutDbgCfg->s8KeyWord,
                          pstCmdqTimeoutDbgCfg->s8CmdLine, ">>", pstCmdqTimeoutDbgCfg->s8DumpInfoPath);
            s8TempCmdLine[strlen(s8TempCmdLine) + 1] = 0;
            s8TempKeyword[strlen(s8TempKeyword) + 1] = 0;
            DBG_KMSG("[%s][%d] Dev %d, cmdindex%d[%s %s %s], dump info... \n", __FUNCTION__, 872, pstDevRes->devId, u8CmdIndex,
                     argv[0], argv[1], argv[2]);
            s32Ret = call_usermodehelper(argv[0], argv, envp, UMH_WAIT_EXEC);
            DBG_KMSG("[%s][%d] Dev %d, cmdindex%d[%s %s %s], result %d, dump end \n", __FUNCTION__, 877, pstDevRes->devId, u8CmdIndex,
                     argv[0], argv[1], argv[2], s32Ret);
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_SCL_IMPL_ModuleRes_t * pstModuRes    = &g_stSclModRes;
    MI_SCL_IMPL_DevRes_t *    pstDev        = NULL;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = NULL;
    MI_SCL_DEV                devId         = 0;
    MI_U8                     u8SclSrcId    = 0;

    MI_SCL_BUGON(898, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump SCL module info --------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%9s%12s\n", "InitCnt", "chip", "version", "UseSclMask");
    handle.OnPrintOut(handle, "%9d", pstModuRes->u32InitCnt);
    handle.OnPrintOut(handle, "%6d", pstModuRes->eCurrChipIdx);
    handle.OnPrintOut(handle, "%9d", pstModuRes->u32ChipRevision);
    handle.OnPrintOut(handle, "0x%10x\n", pstModuRes->u32HaveUsedHWScl);
    handle.OnPrintOut(handle, "\r\n-------------------------- end dump SCL module info --------------------------------\n");

    handle.OnPrintOut(handle, "\r\n-------------------------- end dump SCL Dev info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%5s%10s%11s%7s%9s%8s%10s%12s%7s%9s%8s%7s%8s\n", "DevID", "refcnt", "src", "sclmask", "cmdq",
                      "IrqEn", "IrqMode", "Irqnum", "VsyncCnt", "CrcFailCnt", "FDCnt", "DropCnt", "LdCnt", "DVCnt", "rstcnt");
    for (u8SclSrcId = 0; u8SclSrcId < 9; u8SclSrcId++)
    {
        MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &pstModuRes->stSclIsrAttr[u8SclSrcId];

        devId = pstSclIsrAttr->devId;
        if (MI_SCL_DEV_CREATED(devId))
        {
            pstDev        = &pstModuRes->stDevRes[devId];
            pstDevDbgAttr = &pstModuRes->pstModuleDbgAttr->stDevDbgAttr[devId];

            handle.OnPrintOut(handle, "%7d", devId);
            handle.OnPrintOut(handle, "%8d", pstDev->u32CreateRefCnt);
            handle.OnPrintOut(handle, "%5d", u8SclSrcId);
            handle.OnPrintOut(handle, "0x%7x", pstDev->stSclDevAttr.u32NeedUseHWOutPortMask);
            handle.OnPrintOut(handle, "%11px", pstDev->pstCmdQInf);
            handle.OnPrintOut(handle, "%7d", pstSclIsrAttr->stMhalIrqCfg.u8En);
            handle.OnPrintOut(handle, "%9d", pstSclIsrAttr->stMhalIrqCfg.enIrqMode);
            handle.OnPrintOut(handle, "%8d", pstSclIsrAttr->u32IrqNum);
            handle.OnPrintOut(handle, "%10d", pstSclIsrAttr->u32VsyncCnt);
            handle.OnPrintOut(handle, "%12d", pstSclIsrAttr->u32CrcFailCnt);
            handle.OnPrintOut(handle, "%7d", pstSclIsrAttr->u32FrameDoneCnt);
            handle.OnPrintOut(handle, "%9d", pstSclIsrAttr->u32FrameDropCnt);
            handle.OnPrintOut(handle, "%2d,%2d,%2d", pstSclIsrAttr->u32LowLatencyIsrCnt[0], pstSclIsrAttr->u32LowLatencyIsrCnt[1],
                              pstSclIsrAttr->u32LowLatencyIsrCnt[2]);
            handle.OnPrintOut(handle, "%7d", pstSclIsrAttr->u32DoubleVsyncCnt);
            handle.OnPrintOut(handle, "%8d\n", pstDevDbgAttr->u32Resetcnt);
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump SCL dev %d info--------------------------------\n", u32DevId);

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SCL_DEV            devId        = 0;
    MI_U32                u32ChnId     = 0;
    MI_S32                s32Ret       = MI_SUCCESS;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo   = NULL;
    MI_SCL_IMPL_DevRes_t *pstDev       = NULL;
    MI_S8                 s8Pixel[128] = {0};

    MI_SCL_BUGON(969, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump SCL CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%7s%21s%5s%11s%10s%10s%8s%6s%7s\n", "devId", "chnId", "start", "Crop", "rot", "Size", "pixel",
                      "compress", "Stride", "Atom", "Atom0");
    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        pstDev = &g_stSclModRes.stDevRes[devId];
        if (pstDev->bCreate != TRUE)
        {
            continue;
        }
        for (u32ChnId = 0; u32ChnId < MI_SCL_CHN_MAX_NUM; u32ChnId++)
        {
            if (MI_SCL_DEBUG_CHN_VALID(pstDev->devId, u32ChnId))
            {
                MI_SYS_PixelFormat_e   eSclInputPixel    = 0;
                MHalVideoBufferInfo_t *pstMhalBufferInfo = NULL;

                pstChnInfo        = g_stSclModRes.stDevRes[pstDev->devId].pstChnRes[u32ChnId];
                eSclInputPixel    = pstChnInfo->stInputPortRes[0].stMhalSclInputDmaCfg.enFormat;
                pstMhalBufferInfo = &pstChnInfo->pstSclOutBuffConfig->stCfg[10].stBufferInfo;
                if (eSclInputPixel == 85)
                {
                    eSclInputPixel = 0;
                }
                MI_SCL_TRANS_PixelToString(eSclInputPixel, s8Pixel);

                handle.OnPrintOut(handle, "%7d", devId);
                handle.OnPrintOut(handle, "%7d", u32ChnId);
                handle.OnPrintOut(handle, "%7d", pstChnInfo->bStart);
                handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstChnInfo->stInputPortRes[0].stInputRect.u16X,
                                  pstChnInfo->stInputPortRes[0].stInputRect.u16Y, pstChnInfo->stInputPortRes[0].stInputRect.u16Width,
                                  pstChnInfo->stInputPortRes[0].stInputRect.u16Height);
                handle.OnPrintOut(handle, "%5d", pstChnInfo->stSclChnParam.eRot);
                handle.OnPrintOut(handle, "(%4d,%4d)", pstChnInfo->stInputPortRes[0].stMhalSclInputSizeCfg.u16Width,
                                  pstChnInfo->stInputPortRes[0].stMhalSclInputSizeCfg.u16Height);
                handle.OnPrintOut(handle, "%10s", s8Pixel);
                handle.OnPrintOut(handle, "%10d", pstChnInfo->stInputPortRes[0].stMhalSclInputDmaCfg.enCompress);
                handle.OnPrintOut(handle, "%8d", pstMhalBufferInfo->u32Stride[0]);
                handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstChnInfo->stAtomTask));
                handle.OnPrintOut(handle, "%7d\n", pstChnInfo->stChnDbgInfo.u32Atom0Cnt);
            }
        }
    }

    handle.OnPrintOut(handle, "\r\n %7s%7s%20s%20s%20s%21s%22s%20s%9s%11s\n", "devId", "chnId", "PreCnt/MaxIv/MinIv",
                      "EnqCnt/MaxIv/MinIv", "BarCnt/MaxIv/MinIv", "checkin/MaxIv/MinIv", "checkout/MaxIv/MinIv", "DeqCnt/MaxIv/MinIv",
                      "DropCnt", "EnqOTNull");
    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        pstDev = &g_stSclModRes.stDevRes[devId];
        if (pstDev->bCreate != TRUE)
        {
            continue;
        }
        for (u32ChnId = 0; u32ChnId < MI_SCL_CHN_MAX_NUM; u32ChnId++)
        {
            if (MI_SCL_DEBUG_CHN_VALID(pstDev->devId, u32ChnId))
            {
                MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;

                pstChnInfo    = g_stSclModRes.stDevRes[pstDev->devId].pstChnRes[u32ChnId];
                pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;

                handle.OnPrintOut(handle, "%7d", devId);
                handle.OnPrintOut(handle, "%7d", u32ChnId);
                handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstChnDbgInfo->stPrePareFuncDbg.u64Cnt,
                                  pstChnDbgInfo->stPrePareFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstChnDbgInfo->stPrePareFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstChnDbgInfo->stEnqueFuncDbg.u64Cnt,
                                  pstChnDbgInfo->stEnqueFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstChnDbgInfo->stEnqueFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstChnDbgInfo->stBarierFuncDbg.u64Cnt,
                                  pstChnDbgInfo->stBarierFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstChnDbgInfo->stBarierFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%7llu/%6llu/%6llu", pstChnDbgInfo->stCheckInFuncDbg.u64Cnt,
                                  pstChnDbgInfo->stCheckInFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstChnDbgInfo->stCheckInFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%8llu/%6llu/%6llu", pstChnDbgInfo->stCheckOutFuncDbg.u64Cnt,
                                  pstChnDbgInfo->stCheckOutFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstChnDbgInfo->stCheckOutFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%6llu/%6llu/%6llu", pstChnDbgInfo->stDequeFuncDbg.u64Cnt,
                                  pstChnDbgInfo->stDequeFuncDbg.u64MaxIntervalEnterTime[0],
                                  pstChnDbgInfo->stDequeFuncDbg.u64MinIntervalEnterTime[0]);
                handle.OnPrintOut(handle, "%9llu", pstChnDbgInfo->u64DropTaskCnt);
                handle.OnPrintOut(handle, "%11d\n", pstChnDbgInfo->u32EnqueOutTaskNullCnt);
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump SCL CHN info -------------------------------\n");

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32                s32Ret   = MI_SUCCESS;
    MI_U32                u32ChnId = 0, u32OutPortId = 0;
    MI_SCL_IMPL_ChnRes_t *pstChnInfo      = NULL;
    MI_S8                 s8Pixel[128]    = {0};
    MI_S8                 s8BindMode[128] = {0};
    MI_SCL_DEV            devId           = 0;
    MI_SCL_IMPL_DevRes_t *pstDev          = NULL;

    MI_SCL_BUGON(1097, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump scl OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%7s%8s%7s%9s%8s%11s%12s%10s%19s%9s%9s%11s%11s%8s%8s%9s%11s%5s\n", "devId", "chnId", "portId",
                      "sclid", "bindtype", "Enable", "Pixel", "bMirr/flip", "Compress", "PortCrop", "OutputW", "OutputH", "Histogram",
                      "MatchLine", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps");
    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        pstDev = &g_stSclModRes.stDevRes[devId];
        if (pstDev->bCreate != TRUE)
        {
            continue;
        }
        for (u32ChnId = 0; u32ChnId < MI_SCL_CHN_MAX_NUM; u32ChnId++)
        {
            if (!MI_SCL_DEBUG_CHN_VALID(pstDev->devId, u32ChnId))
            {
                continue;
            }
            pstChnInfo = pstDev->pstChnRes[u32ChnId];
            for (u32OutPortId = 0; u32OutPortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u32OutPortId++)
            {
                MI_SCL_IMPL_OutputRes_t *pstPortRes = &pstChnInfo->stOutputPortRes[u32OutPortId];

                if (pstPortRes->bEnable)
                {
                    handle.OnPrintOut(handle, "%7d", devId);
                    handle.OnPrintOut(handle, "%7d", u32ChnId);
                    handle.OnPrintOut(handle, "%8d", u32OutPortId);
                    handle.OnPrintOut(handle, "%7d", pstPortRes->eMhalDmaPortId);
                    MI_SCL_TRANS_BindTypeToString(pstPortRes->stBindSetting.u32BindMode, s8BindMode);
                    handle.OnPrintOut(handle, "%9s", s8BindMode);
                    handle.OnPrintOut(handle, "%8d", pstPortRes->bEnable);
                    MI_SCL_TRANS_PixelToString(pstPortRes->stOutPutParam.ePixelFormat, s8Pixel);
                    handle.OnPrintOut(handle, "%11s", s8Pixel);
                    handle.OnPrintOut(handle, "(%4d,%5d)", pstPortRes->stMhalSclPortMirrorFlipCfg.bMirror,
                                      pstPortRes->stMhalSclPortMirrorFlipCfg.bFlip);
                    handle.OnPrintOut(handle, "%10d", pstPortRes->stOutPutParam.eCompressMode);
                    handle.OnPrintOut(handle, "%4d,%4d,%4d,%4d", pstPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16X,
                                      pstPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16Y,
                                      pstPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16Width,
                                      pstPortRes->stMhalPreCropCfg.stCropInfo.stCropWin.u16Height);
                    handle.OnPrintOut(handle, "%9d", pstPortRes->stMhalSclPortSizeCfg.u16Width);
                    handle.OnPrintOut(handle, "%9d", pstPortRes->stMhalSclPortSizeCfg.u16Height);
                    handle.OnPrintOut(handle, "%11d", pstPortRes->u32QpHistogram);
                    handle.OnPrintOut(handle, "%11d", pstPortRes->stMhalSclDmaConfig.u16MatchLine);
                    handle.OnPrintOut(handle, "%8d", pstPortRes->stOutputBufferInfo.stPlaneBuffInfo[0].u32Stride[0]);
                    handle.OnPrintOut(handle, "%8llu", pstPortRes->stPortDebugInfo.u64GetOutputBufferCnt);
                    handle.OnPrintOut(handle, "%9llu", pstPortRes->stPortDebugInfo.u64GetOutputBuffFailCnt);
                    handle.OnPrintOut(handle, "%11llu", pstPortRes->stPortDebugInfo.u64FinishOutputBufferCnt);
                    handle.OnPrintOut(handle, "%6d.%02d\n", pstPortRes->stPortDebugInfo.u16PortFps,
                                      pstPortRes->stPortDebugInfo.u16FloatFps);
                }
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump SCL OUTPUT PORT info -------------------------\n");

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SCL_BUGON(1173, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n setprecrop       [chnid, portid, X, Y, Width, Height];\n");
    handle.OnPrintOut(handle, "\r\n stopchnl         [chnid, ON/OFF];\n");
    handle.OnPrintOut(handle, "\r\n dumptaskfile     [chnid, Cnt, /path/, bOnlyDumpResChange, bdumpport];\n");
    handle.OnPrintOut(handle, "\r\n setatom          [AtomValue];\n");
    handle.OnPrintOut(handle, "\r\n clearbuf         [chnid, portid, bClearInput, bclearoutput, bcleardonebuff];\n");
    handle.OnPrintOut(handle, "\r\n debuglv          [level](2:flow,4:check irq done) \n");
    handle.OnPrintOut(handle, "\r\n\t\t\t [chnid][level] (1:check buffer,2:check loop,4:check frame pts,8:check fence done,16:check func time,32:check sidebandmsg)\n");
    handle.OnPrintOut(handle, "\r\n enableport       [chnid, portid, bEn];\n");
    handle.OnPrintOut(handle, "\r\n clearbindq       [chnid bclear];\n");
    handle.OnPrintOut(handle, "\r\n fpsth            [chnid portid fpsint fpsfloat];\n");
    handle.OnPrintOut(handle, "\r\n ptsth            [chnid portid minptsinterval maxptsinterval];\n");
    handle.OnPrintOut(handle, "\r\n resethw          [chnid ];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [pixel chnid portid pixelmode];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [compress chnid portid compressmode];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [mirrorflip chnid portid bmirror bflip];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [crop chnid portid cropX cropY cropW cropH];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [size chnid portid sizeW sizeH];\n");
    handle.OnPrintOut(handle, "\r\n outputparam      [all chnid portid pixelmode compressmode bmirror bflip cropX cropY cropW cropH sizeW sizeH];\n");
    handle.OnPrintOut(handle, "\r\n crcmode          [chnid portid crcmode](0:not used, 1: used);\n");
    handle.OnPrintOut(handle, "\r\n bytewrite        [chnid portid En pixeloffset];\n");
    handle.OnPrintOut(handle, "\r\n\t\t\t En:0:disable, 1:enable, 2:use internal calculation\n");
    handle.OnPrintOut(handle, "\r\n patengen         [chnid bEn patengenmode];\n");
    handle.OnPrintOut(handle, "\r\n\t\t\t bEn: 0:disable 1:enable\n");
    handle.OnPrintOut(handle, "\r\n\t\t\t patengenmode: 0:static 1:dynamic\n");
    handle.OnPrintOut(handle, "\r\n cmdqtimeout      [bEn keyword cmdline dumppath];\n");
    handle.OnPrintOut(handle, "\r\n outputfilter     [chnid portid filtertype];\n");
    handle.OnPrintOut(handle, "\r\n\t\t\t filtertype: 0:auto 1:Bilinear 2:Bicubic\n");

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_SetPreCrop(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_SCL_CHANNEL           chnId  = 0;
    MI_SCL_PORT              port   = 0;
    MI_SYS_WindowRect_t      stPreCrop;
    MI_SCL_IMPL_OutputRes_t *pstPortInfo = NULL;
    MI_SCL_IMPL_ChnRes_t *   pstChnRest  = NULL;
    MI_SCL_IMPL_DevRes_t *   pstDev      = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SCL_BUGON(1230, handle.OnPrintOut == NULL);

    if (argc >= 7)
    {
        chnId               = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[1]);
        port                = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[2]);
        stPreCrop.u16X      = MI_SCL_DEBUG_STRTOUL(argv[3]);
        stPreCrop.u16Y      = MI_SCL_DEBUG_STRTOUL(argv[4]);
        stPreCrop.u16Width  = MI_SCL_DEBUG_STRTOUL(argv[5]);
        stPreCrop.u16Height = MI_SCL_DEBUG_STRTOUL(argv[6]);
        if (!MI_SCL_DEBUG_CHN_VALID(pstDev->devId, chnId) || port >= MI_SCL_OUTPUT_PORT_MAX_NUM)
        {
            handle.OnPrintOut(handle, "channelID%d port%d is not Supported or not Create.\n", chnId, port);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
        else
        {
            pstChnRest = g_stSclModRes.stDevRes[pstDev->devId].pstChnRes[chnId];
            if (pstChnRest->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
            {
                handle.OnPrintOut(handle, "Dev%d, source %d, no support crop.\n", pstDev->devId, pstChnRest->eSrcSelect);
                return MI_ERR_SCL_NOT_SUPPORT;
            }
            pstPortInfo = &pstChnRest->stOutputPortRes[port];
            if (pstPortInfo->bEnable == TRUE)
            {
                MHalVpeSclPreCropConfig_t stSclPreCrop;

                memset(&stSclPreCrop, 0, sizeof(stSclPreCrop));
                stSclPreCrop.enPort             = pstPortInfo->eMhalDmaPortId;
                stSclPreCrop.stCropInfo.bCropEn = FALSE;
                if (stPreCrop.u16Width && stPreCrop.u16Height)
                {
                    stSclPreCrop.stCropInfo.bCropEn = TRUE;
                }
                stSclPreCrop.stCropInfo.stCropWin.u16X      = stPreCrop.u16X;
                stSclPreCrop.stCropInfo.stCropWin.u16Y      = stPreCrop.u16Y;
                stSclPreCrop.stCropInfo.stCropWin.u16Width  = stPreCrop.u16Width;
                stSclPreCrop.stCropInfo.stCropWin.u16Height = stPreCrop.u16Height;
                MHalVpeSclPreCropConfig(pstChnRest->pSclCtx, &stSclPreCrop);
            }
            else
            {
                handle.OnPrintOut(handle, "ChanID %d port %d not enable\r\n", pstChnRest->chnId, pstPortInfo->OutputPortId);
            }
            handle.OnPrintOut(handle, "ChanID %d port %d, precrop(%d,%d,%d,%d) \r\n", chnId, port, stPreCrop.u16X, stPreCrop.u16Y,
                              stPreCrop.u16Width, stPreCrop.u16Height);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set precrop, channel port pre-crop(x,y.width,heighys)\n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_StopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret     = MI_SUCCESS;
    MI_SCL_CHANNEL        chnId      = 0;
    MI_SCL_IMPL_DevRes_t *pstDevInfo = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SCL_BUGON(1314, handle.OnPrintOut == NULL);

    if (argc >= 3)
    {
        chnId = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[1]);
        if (MI_SCL_DEBUG_CHN_VALID(pstDevInfo->devId, chnId))
        {
            if (strcmp((char *)argv[2], "ON") == 0)
            {
                MI_SCL_IMPL_StopChannel(pstDevInfo->devId, chnId);
            }
            else if (strcmp((char *)argv[2], "OFF") == 0)
            {
                MI_SCL_IMPL_StartChannel(pstDevInfo->devId, chnId);
            }
            handle.OnPrintOut(handle, "chnId %d set stop %s \r\n", chnId, argv[2]);
        }
        else
        {
            handle.OnPrintOut(handle, "chn %d, not created \n", chnId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl stop chn ON/OFF \n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                    s32Ret             = MI_SUCCESS;
    MI_SCL_CHANNEL            chnId              = 0;
    MI_U16                    u16DumpTaskFileNum = 0;
    MI_SCL_IMPL_ChnRes_t *    pstChnInfo         = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo      = NULL;
    MI_SCL_IMPL_DevRes_t *    pstDevInfo         = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SCL_BUGON(1370, handle.OnPrintOut == NULL);

    if (argc >= 4)
    {
        chnId = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[1]);
        if (!MI_SCL_DEBUG_CHN_VALID(pstDevInfo->devId, chnId))
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            return MI_ERR_SCL_NOT_SUPPORT;
        }

        pstChnInfo         = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
        pstChnDbgInfo      = &pstChnInfo->stChnDbgInfo;
        u16DumpTaskFileNum = MI_SCL_DEBUG_STRTOUL(argv[2]);
        if (u16DumpTaskFileNum == 0 || u16DumpTaskFileNum == 0xffff)
        {
            handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", u16DumpTaskFileNum);
            return MI_ERR_SCL_NOT_SUPPORT;
        }

        pstChnDbgInfo->u16DumpTaskFileNum = u16DumpTaskFileNum;
        if (strlen((char *)argv[3]) < sizeof(pstChnDbgInfo->s8DumpFilePath))
        {
            strcpy((char *)pstChnDbgInfo->s8DumpFilePath, (char *)argv[3]);
        }
        else
        {
            handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[3], sizeof(pstChnDbgInfo->s8DumpFilePath));
        }

        if (argc > 4)
        {
            pstChnDbgInfo->bOnlyDumpResChange = (MI_U16)MI_SCL_DEBUG_STRTOUL(argv[4]) ? TRUE : FALSE;
            handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", pstChnDbgInfo->bOnlyDumpResChange);
        }

        if (argc > 5)
        {
            pstChnDbgInfo->bDumpPort = (MI_S16)MI_SCL_DEBUG_STRTOUL(argv[5]);
            handle.OnPrintOut(handle, "bDumpPort = %d\n", pstChnDbgInfo->bDumpPort);
        }
        else
        {
            pstChnDbgInfo->bDumpPort = 0x7fffffff;
        }
        handle.OnPrintOut(handle, "ChanID %d u16DumpTaskFileNum %d filepath %s \r\n", chnId, u16DumpTaskFileNum,
                          pstChnDbgInfo->s8DumpFilePath);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "SCL DumpTaskFile chnid  num filepath.\n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

inline MI_S32 MI_SCL_DEBUG_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret          = MI_SUCCESS;
    MI_U8                 u8InitAtomValue = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes       = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SCL_BUGON(1461, handle.OnPrintOut == NULL);

    if (argc >= 2)
    {
        if (pstDevRes->bCreate == TRUE)
        {
            u8InitAtomValue            = MI_SCL_DEBUG_STRTOUL(argv[1]);
            pstDevRes->u8InitAtomValue = u8InitAtomValue;
        }
        else
        {
            handle.OnPrintOut(handle, "Dev%d not create.\n", pstDevRes->devId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_ClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                    s32Ret         = MI_SUCCESS;
    MI_BOOL                   bClearInpuBuf  = FALSE;
    MI_BOOL                   bClearOutpuBuf = FALSE;
    MI_SCL_CHANNEL            chnId          = 0;
    MI_U8                     u8PortId       = 0;
    MI_SCL_IMPL_DevRes_t *    pstDevRes      = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *    pstChnInfo     = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo  = NULL;

    MI_SCL_BUGON(1508, handle.OnPrintOut == NULL);

    if (argc >= 5)
    {
        chnId    = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[1]);
        u8PortId = MI_SCL_DEBUG_STRTOUL(argv[2]);
        if (!MI_SCL_DEBUG_CHN_VALID(pstDevRes->devId, chnId) || u8PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
        {
            handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", chnId, u8PortId);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
        pstChnInfo    = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        pstChnDbgInfo = &pstChnInfo->stChnDbgInfo;

        bClearInpuBuf                    = MI_SCL_DEBUG_STRTOUL(argv[3]);
        bClearOutpuBuf                   = MI_SCL_DEBUG_STRTOUL(argv[4]);
        pstChnDbgInfo->bClearInputBuffer = bClearInpuBuf;
        mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, chnId, 0, u8PortId, bClearOutpuBuf);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_Level(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_SCL_CHANNEL            chnId         = 0;
    MI_SCL_IMPL_DevRes_t *    pstDevInfo    = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[u32DevId];
    MI_SCL_IMPL_ChnRes_t *    pstChnInfo    = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_U32                    logLv         = 0;

    MI_SCL_BUGON(1719, handle.OnPrintOut == NULL);

    if (argc >= 3)
    {
        chnId = MI_SCL_DEBUG_STRTOUL(argv[1]);
        logLv = MI_SCL_DEBUG_STRTOUL(argv[2]);
        if (MI_SCL_DEBUG_CHN_VALID(pstDevInfo->devId, chnId))
        {
            pstChnInfo               = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
            pstChnDbgInfo            = &pstChnInfo->stChnDbgInfo;
            pstChnDbgInfo->u32Dbglev = logLv;
            handle.OnPrintOut(handle, "ChanID %d set u32DbgLv %d \r\n", chnId, logLv);
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else if (argc == 2)
    {
        logLv                    = MI_SCL_DEBUG_STRTOUL(argv[1]);
        pstDevDbgAttr->u32Dbglev = logLv;
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", logLv);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "SCL set loglevel: chn, loglevel \n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_EnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                   s32Ret      = MI_SUCCESS;
    MI_SCL_CHANNEL           chnId       = 0;
    MI_SCL_PORT              port        = 0;
    MI_U16                   u16Enable   = 0;
    MI_SCL_IMPL_DevRes_t *   pstDevInfo  = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *   pstChnInfo  = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortInfo = NULL;

    MI_SCL_BUGON(1780, handle.OnPrintOut == NULL);

    if (argc >= 4)
    {
        chnId     = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[1]);
        port      = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[2]);
        u16Enable = MI_SCL_DEBUG_STRTOUL(argv[3]);
        if (MI_SCL_DEBUG_CHN_VALID(pstDevInfo->devId, chnId) && port < MI_SCL_OUTPUT_PORT_MAX_NUM)
        {
            pstChnInfo  = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
            pstPortInfo = &pstChnInfo->stOutputPortRes[port];
            if (u16Enable == TRUE)
            {
                MI_SCL_IMPL_EnableOutputPort(pstDevInfo->devId, chnId, port);
            }
            else
            {
                MI_SCL_IMPL_DisableOutputPort(pstDevInfo->devId, chnId, port);
            }
            handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", chnId, port, pstPortInfo->bEnable);
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set portenable, channel port bEnable\n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_SetProtectPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_ClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_CHANNEL            chnId         = 0;
    MI_SCL_IMPL_ChnRes_t *    pstChnInfo    = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = NULL;
    MI_BOOL                   bClearBindQ   = FALSE;
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *    pstDevInfo    = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SCL_BUGON(1898, handle.OnPrintOut == NULL);

    if (argc >= 3)
    {
        chnId       = MI_SCL_DEBUG_STRTOUL(argv[1]);
        bClearBindQ = MI_SCL_DEBUG_STRTOUL(argv[2]);
        if (MI_SCL_DEBUG_CHN_VALID(pstDevInfo->devId, chnId))
        {
            pstChnInfo                 = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
            pstChnDbgInfo              = &pstChnInfo->stChnDbgInfo;
            pstChnDbgInfo->bClearBindQ = bClearBindQ;
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set clear bindQ, channel port clientid bEnable\n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_SetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_CHANNEL               chnId          = 0;
    MI_SCL_IMPL_ChnRes_t *       pstChnInfo     = NULL;
    MI_SCL_IMPL_PortDebugInfo_t *pstPortDbgInfo = NULL;
    MI_SCL_PORT                  u8PortId       = 0;
    MI_U16                       u16FpsTh       = 0;
    MI_U16                       u16FpsFloatTh  = 0;
    MI_S32                       s32Ret         = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *       pstDevInfo     = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SCL_BUGON(1951, handle.OnPrintOut == NULL);

    if (argc >= 5)
    {
        chnId         = MI_SCL_DEBUG_STRTOUL(argv[1]);
        u8PortId      = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[2]);
        u16FpsTh      = MI_SCL_DEBUG_STRTOUL(argv[3]);
        u16FpsFloatTh = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[4]);
        if (MI_SCL_DEBUG_CHN_VALID(pstDevInfo->devId, chnId) && u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM)
        {
            pstChnInfo                    = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
            pstPortDbgInfo                = &pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;
            pstPortDbgInfo->u16FpsTh      = u16FpsTh;
            pstPortDbgInfo->u16FpsFloatTh = u16FpsFloatTh;
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set FpsThres, channel port fpsth FpsFloatTh\n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_SetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_CHANNEL               chnId             = 0;
    MI_SCL_IMPL_ChnRes_t *       pstChnInfo        = NULL;
    MI_SCL_IMPL_PortDebugInfo_t *pstPortDbgInfo    = NULL;
    MI_SCL_PORT                  u8PortId          = 0;
    MI_U64                       u64MaxPtsInterval = 0;
    MI_U64                       u64MinPtsInterval = 0;
    MI_S32                       s32Ret            = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *       pstDevInfo        = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SCL_BUGON(2007, handle.OnPrintOut == NULL);

    if (argc >= 5)
    {
        chnId             = MI_SCL_DEBUG_STRTOUL(argv[1]);
        u8PortId          = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[2]);
        u64MinPtsInterval = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[3]);
        u64MaxPtsInterval = (MI_U8)MI_SCL_DEBUG_STRTOUL(argv[4]);
        if (MI_SCL_DEBUG_CHN_VALID(pstDevInfo->devId, chnId) && u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM)
        {
            pstChnInfo                          = g_stSclModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
            pstPortDbgInfo                      = &pstChnInfo->stOutputPortRes[u8PortId].stPortDebugInfo;
            pstPortDbgInfo->u64PtsIntervalMinUs = u64MinPtsInterval;
            pstPortDbgInfo->u64PtsIntervalMaxUs = u64MaxPtsInterval;
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "scl set PtsThres, channel port ptsmin ptsmax\n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_ResetDev(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *    pstDevRes     = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[u32DevId];
    MI_SCL_IMPL_ChnRes_t *    pstChnRes     = NULL;
    MI_SCL_CHANNEL            chnId         = 0;

    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    chnId = MI_SCL_DEBUG_STRTOUL(argv[1]);
    if (!MI_SCL_DEBUG_CHN_VALID(pstDevRes->devId, chnId))
    {
        handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    pstChnRes = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
    handle.OnPrintOut(handle, "scl channelID[%d] resethw.\n", chnId);
    MI_SCL_IMPL_LockChn(pstChnRes);
    MHalVpeSclReset(pstChnRes->pSclCtx);
    MI_SCL_IMPL_UnLockChn(pstChnRes);
    pstDevDbgAttr->u32Resetcnt++;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_DEBUG_OutputParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SCL_BUGON(2149, handle.OnPrintOut == NULL);
    MI_SCL_BUGON(2150, pstDevRes == NULL);

    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d,need count: %d.\n", argc, 3);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    else
    {
        MI_SCL_CHANNEL        u32Chn  = 0;
        MI_SCL_PORT           u32Port = 0;
        MI_SCL_OutPortParam_t stOutPortParam;

        memset(&stOutPortParam, 0, sizeof(stOutPortParam));
        u32Chn  = MI_SCL_DEBUG_STRTOUL(argv[2]);
        u32Port = MI_SCL_DEBUG_STRTOUL(argv[3]);
        MI_SCL_IMPL_GetOutputPortParam(pstDevRes->devId, u32Chn, u32Port, &stOutPortParam);

        if (strncmp("pixel", (char *)argv[1], 5) == 0 && argc > 4)
        {
            stOutPortParam.ePixelFormat = MI_SCL_DEBUG_STRTOUL(argv[4]);
        }
        else if (strncmp("compress", (char *)argv[1], 8) == 0 && argc > 4)
        {
            stOutPortParam.eCompressMode = MI_SCL_DEBUG_STRTOUL(argv[4]);
        }
        else if (strncmp("mirrorflip", (char *)argv[1], 10) == 0 && argc > 5)
        {
            stOutPortParam.bMirror = MI_SCL_DEBUG_STRTOUL(argv[4]);
            stOutPortParam.bFlip   = MI_SCL_DEBUG_STRTOUL(argv[5]);
        }
        else if (strncmp("crop", (char *)argv[1], 4) == 0 && argc > 7)
        {
            stOutPortParam.stSCLOutCropRect.u16X      = MI_SCL_DEBUG_STRTOUL(argv[4]);
            stOutPortParam.stSCLOutCropRect.u16Y      = MI_SCL_DEBUG_STRTOUL(argv[5]);
            stOutPortParam.stSCLOutCropRect.u16Width  = MI_SCL_DEBUG_STRTOUL(argv[6]);
            stOutPortParam.stSCLOutCropRect.u16Height = MI_SCL_DEBUG_STRTOUL(argv[7]);
        }
        else if (strncmp("size", (char *)argv[1], 4) == 0 && argc > 5)
        {
            stOutPortParam.stSCLOutputSize.u16Width  = MI_SCL_DEBUG_STRTOUL(argv[4]);
            stOutPortParam.stSCLOutputSize.u16Height = MI_SCL_DEBUG_STRTOUL(argv[5]);
        }
        else if (strncmp("all", (char *)argv[1], 3) == 0 && argc > 13)
        {
            stOutPortParam.ePixelFormat               = MI_SCL_DEBUG_STRTOUL(argv[4]);
            stOutPortParam.eCompressMode              = MI_SCL_DEBUG_STRTOUL(argv[5]);
            stOutPortParam.bMirror                    = MI_SCL_DEBUG_STRTOUL(argv[6]);
            stOutPortParam.bFlip                      = MI_SCL_DEBUG_STRTOUL(argv[7]);
            stOutPortParam.stSCLOutCropRect.u16X      = MI_SCL_DEBUG_STRTOUL(argv[8]);
            stOutPortParam.stSCLOutCropRect.u16Y      = MI_SCL_DEBUG_STRTOUL(argv[9]);
            stOutPortParam.stSCLOutCropRect.u16Width  = MI_SCL_DEBUG_STRTOUL(argv[10]);
            stOutPortParam.stSCLOutCropRect.u16Height = MI_SCL_DEBUG_STRTOUL(argv[11]);
            stOutPortParam.stSCLOutputSize.u16Width   = MI_SCL_DEBUG_STRTOUL(argv[12]);
            stOutPortParam.stSCLOutputSize.u16Height  = MI_SCL_DEBUG_STRTOUL(argv[13]);
        }
        else
        {
            handle.OnPrintOut(handle,
                              "cmd count: %d,function cmd : %s,unsupprot,only support pixel/compress/mirrorflip/crop/size/all.\n",
                              argc, argv[1]);
            return MI_ERR_SCL_NOT_SUPPORT;
        }

        MI_SCL_IMPL_DisableOutputPort(pstDevRes->devId, u32Chn, u32Port);
        MI_SCL_IMPL_SetOutputPortParam(pstDevRes->devId, u32Chn, u32Port, &stOutPortParam);
        MI_SCL_IMPL_EnableOutputPort(pstDevRes->devId, u32Chn, u32Port);
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_SetOutputCRCEn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                       s32Ret         = MI_SUCCESS;
    MI_SCL_CHANNEL               chnId          = 0;
    MI_SCL_PORT                  portId         = 0;
    MI_SCL_IMPL_DevRes_t *       pstDevRes      = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *       pstChnnInfo    = NULL;
    MI_SCL_IMPL_PortDebugInfo_t *pstPortDbgInfo = NULL;

    MI_SCL_BUGON(2250, handle.OnPrintOut == NULL);
    MI_SCL_BUGON(2251, pstDevRes == NULL);

    if (argc >= 4)
    {
        chnId  = MI_SCL_DEBUG_STRTOUL(argv[1]);
        portId = MI_SCL_DEBUG_STRTOUL(argv[2]);
        if (MI_SCL_DEBUG_CHN_VALID(pstDevRes->devId, chnId) && portId < MI_SCL_OUTPUT_PORT_MAX_NUM)
        {
            pstChnnInfo               = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
            pstPortDbgInfo            = &pstChnnInfo->stOutputPortRes[portId].stPortDebugInfo;
            pstPortDbgInfo->bCrcCheck = MI_SCL_DEBUG_STRTOUL(argv[3]) ? TRUE : FALSE;
            handle.OnPrintOut(handle, "set chn %d,port %d,crcmode %d\n", chnId, portId, pstPortDbgInfo->bCrcCheck);
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", chnId, portId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_SetByteWrite(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_SCL_PORT           u8PortId  = 0;
    MI_SCL_CHANNEL        u8chnId   = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SCL_BUGON(2301, handle.OnPrintOut == NULL);
    MI_SCL_BUGON(2302, pstDevRes == NULL);

    if (argc >= 5)
    {
        u8chnId  = MI_SCL_DEBUG_STRTOUL(argv[1]);
        u8PortId = MI_SCL_DEBUG_STRTOUL(argv[2]);
        if (MI_SCL_DEBUG_CHN_VALID(pstDevRes->devId, u8chnId) && u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM)
        {
            MI_SCL_IMPL_ChnRes_t *       pstChnnInfo = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[u8chnId];
            MI_SCL_IMPL_ByteWriteInfo_t *pstByteWriteDbgInfo =
                &pstChnnInfo->stOutputPortRes[u8PortId].stPortDebugInfo.stByteWriteDbgInfo;

            pstByteWriteDbgInfo->u8Enable       = MI_SCL_DEBUG_STRTOUL(argv[3]);
            pstByteWriteDbgInfo->u16PixelOffset = pstByteWriteDbgInfo->u8Enable == 1 ? MI_SCL_DEBUG_STRTOUL(argv[4]) : 0;
            handle.OnPrintOut(handle, "set chn %d, port %d, bytewrite(%d,%d)\n", u8chnId, u8PortId, pstByteWriteDbgInfo->u8Enable,
                              pstByteWriteDbgInfo->u16PixelOffset);
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", u8chnId, u8PortId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_DebugPatenGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret      = MI_SUCCESS;
    MI_SCL_CHANNEL        chnId       = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes   = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_ChnRes_t *pstChnnInfo = NULL;

    MI_SCL_BUGON(2362, handle.OnPrintOut == NULL);
    MI_SCL_BUGON(2363, pstDevRes == NULL);

    if (argc >= 4)
    {
        chnId = MI_SCL_DEBUG_STRTOUL(argv[1]);
        if (MI_SCL_DEBUG_CHN_VALID(pstDevRes->devId, chnId))
        {
            MHalVpeSclPatgenConfig_t stMhalPatgenCfg;

            memset(&stMhalPatgenCfg, 0, sizeof(stMhalPatgenCfg));
            pstChnnInfo             = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
            stMhalPatgenCfg.bEnable = MI_SCL_DEBUG_STRTOUL(argv[2]) ? TRUE : FALSE;
            stMhalPatgenCfg.eType   = MI_SCL_DEBUG_STRTOUL(argv[3]);
            handle.OnPrintOut(handle, "set chn %d,patenGen enable %d,eType %d\n", chnId, stMhalPatgenCfg.bEnable,
                              stMhalPatgenCfg.eType);
            MHalVpeSclPatgenConfig(pstChnnInfo->pSclCtx, &stMhalPatgenCfg);
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", chnId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_SetCmdqTimeOutInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                    s32Ret        = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *    pstDevRes     = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stSclModRes.pstModuleDbgAttr->stDevDbgAttr[u32DevId];

    MI_SCL_BUGON(2415, handle.OnPrintOut == NULL);
    MI_SCL_BUGON(2416, pstDevRes == NULL);

    if (argc >= 5)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId))
        {
            MI_SCL_IMPL_CallusermodeCfg_t *pstCmdqTimeoutDbgCfg = &pstDevDbgAttr->stCmdqTimeoutDbgCfg[0];

            pstCmdqTimeoutDbgCfg->bEnable = MI_SCL_DEBUG_STRTOUL(argv[1]);
            CamOsSnprintf(pstCmdqTimeoutDbgCfg->s8KeyWord, sizeof(pstCmdqTimeoutDbgCfg->s8KeyWord), "%s", argv[2]);
            CamOsSnprintf(pstCmdqTimeoutDbgCfg->s8CmdLine, sizeof(pstCmdqTimeoutDbgCfg->s8CmdLine), "%s", argv[3]);
            CamOsSnprintf(pstCmdqTimeoutDbgCfg->s8DumpInfoPath, sizeof(pstCmdqTimeoutDbgCfg->s8DumpInfoPath), "%s", argv[4]);
            handle.OnPrintOut(handle, "dev[%d] cmdqtimeout debug enable %d, cmd([%s]\t[%s]\t[%s]). \n", pstCmdqTimeoutDbgCfg->bEnable,
                              pstDevRes->devId, pstCmdqTimeoutDbgCfg->s8KeyWord, pstCmdqTimeoutDbgCfg->s8CmdLine,
                              pstCmdqTimeoutDbgCfg->s8DumpInfoPath, pstCmdqTimeoutDbgCfg->bEnable);
        }
        else
        {
            handle.OnPrintOut(handle, "devID[%d] is not Supported or not Create.\n", pstDevRes->devId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_DEBUG_SetOutputFilterType(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32                s32Ret    = MI_SUCCESS;
    MI_SCL_PORT           u8PortId  = 0;
    MI_SCL_CHANNEL        u8chnId   = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;

    MI_SCL_BUGON(2467, handle.OnPrintOut == NULL);
    MI_SCL_BUGON(2468, pstDevRes == NULL);

    if (argc >= 4)
    {
        u8chnId  = MI_SCL_DEBUG_STRTOUL(argv[1]);
        u8PortId = MI_SCL_DEBUG_STRTOUL(argv[2]);
        if (MI_SCL_DEBUG_CHN_VALID(pstDevRes->devId, u8chnId) && u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM)
        {
            MI_SCL_IMPL_ChnRes_t *   pstChnnInfo      = g_stSclModRes.stDevRes[pstDevRes->devId].pstChnRes[u8chnId];
            MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnnInfo->stOutputPortRes[u8PortId];

            pstOutputPortRes->eMhalFilterType = MI_SCL_DEBUG_STRTOUL(argv[3]);
            handle.OnPrintOut(handle, "set chn %d, port %d, eMhalFilterType %d\n", u8chnId, u8PortId,
                              pstOutputPortRes->eMhalFilterType);
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] portID[%d] is not Supported or not Create.\n", u8chnId, u8PortId);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

static const MI_ModuleDev_Proc_DbgFsCmd_t g_astSclDbgFsCmds[] = {
    {"setprecrop", MI_SCL_DEBUG_SetPreCrop},
    {"stopchnl", MI_SCL_DEBUG_StopChnl},
    {"dumptaskfile", MI_SCL_DEBUG_DumpTaskFile},
    {"setatom", MI_SCL_DEBUG_SetInitAtom},
    {"clearbuf", MI_SCL_DEBUG_ClearBuf},
    {"debuglv", MI_SCL_DEBUG_Level},
    {"enableport", MI_SCL_DEBUG_EnablePort},
    {"clearbindq", MI_SCL_DEBUG_ClearBindQ},
    {"fpsth", MI_SCL_DEBUG_SetFpsThreshold},
    {"ptsth", MI_SCL_DEBUG_SetPtsThreshold},
    {"resethw", MI_SCL_DEBUG_ResetDev},
    {"outputparam", MI_SCL_DEBUG_OutputParam},
    {"crcmode", MI_SCL_DEBUG_SetOutputCRCEn},
    {"bytewrite", MI_SCL_DEBUG_SetByteWrite},
    {"patengen", MI_SCL_DEBUG_DebugPatenGen},
    {"cmdqtimeout", MI_SCL_DEBUG_SetCmdqTimeOutInfo},
    {"outputfilter", MI_SCL_DEBUG_SetOutputFilterType},
};

MI_S32 MI_SCL_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i = 0;

    for (i = 0; i < sizeof(g_astSclDbgFsCmds) / sizeof(g_astSclDbgFsCmds[0]); i++)
    {
        if (g_astSclDbgFsCmds[i].fpExecCmd && strcmp((char *)argv[0], g_astSclDbgFsCmds[i].pu8Cmd) == 0)
        {
            g_astSclDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
        }
    }

    return MI_SUCCESS;
}

#endif
