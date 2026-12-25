#ifdef MI_ISP_IMPL_C

void MI_ISP_MODPARAM_ModuleDbgParamPrint(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_U32                        u32DevId = 0;
    MI_U32                        u32ChnId = 0;
    MI_U32                        u32PortId = 0;
    MI_ISP_IMPL_DevDbgAttr_t *    pstDevDbgAttr;
    MI_ISP_IMPL_HWOutPortDbgAttr_t *pstPortDbgAttr;

    MI_ISP_KMSG("\n\r--------------------- start dump isp ModuleDbgAttr info -----------------------\n");
    MI_ISP_KMSG("\n\r%9s%11s%15s%13s%13s%11s%15s%10s%18s%22s%22s\n", "ModuleId", "Seg1Hdrout", "DefaultDropNum", "ForceOverlap", "RotExtraBuf",
                "BufLayout", "bDropFifoBuff", "FlushBuff", "ModuleTotalPlanenum", "SuspendWaitDone", "IspPerframeMask");
    MI_ISP_KMSG("\r");
    MI_ISP_KMSG("%9d", E_MI_MODULE_ID_ISP);
    MI_ISP_KMSG("%11d", pstModuleDbgAttr->bSeg1Hdrout);
    MI_ISP_KMSG("%15d", pstModuleDbgAttr->u32DefaultDropNum);
    MI_ISP_KMSG("%13d", pstModuleDbgAttr->s32ForceOverlap);
    MI_ISP_KMSG("%13d", pstModuleDbgAttr->s32RotExtraBuf);
    MI_ISP_KMSG("%11d", pstModuleDbgAttr->s32BufLayout);
    MI_ISP_KMSG("%15d", pstModuleDbgAttr->bDefaultDropFifoBuffer);
    MI_ISP_KMSG("%10d", pstModuleDbgAttr->bFlushBuffer);
    MI_ISP_KMSG("%18d", pstModuleDbgAttr->s32ModuleTotalPlanenum);
    MI_ISP_KMSG("%22d", pstModuleDbgAttr->bEnableSuspendWaitDone);
    MI_ISP_KMSG("%22d", pstModuleDbgAttr->bEnableIspPerframeMask);
    MI_ISP_KMSG("\n");

    MI_ISP_KMSG("\n\r%7s%11s%15s%16s%15s%10s%9s%22s\n", "devId", "UseHwReset", "CmdqTimeoutDbg", "CpuMaskAffinity", "threadPriority",
                "ChnMaxNum", "DevDbglv", "u64PmTimeoutLatencyNS");
    for (u32DevId = 0; u32DevId < MI_ISP_MAX_DEVICE_NUM; u32DevId++)
    {
        pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[u32DevId];
        MI_ISP_KMSG("\r");
        MI_ISP_KMSG("%7d", u32DevId);
        MI_ISP_KMSG("%11d", pstDevDbgAttr->bUseHwReset);
        MI_ISP_KMSG("%15d", pstDevDbgAttr->stCmdqTimeoutDbgCfg[0].bEnable);
        MI_ISP_KMSG("%16d", pstDevDbgAttr->u16CpuMaskAffinity);
        MI_ISP_KMSG("%15d", pstDevDbgAttr->u32threadPriority);
        MI_ISP_KMSG("%10d", pstDevDbgAttr->u32ChnMaxNumber);
        MI_ISP_KMSG("%9d", pstDevDbgAttr->u32Dbglev);
        MI_ISP_KMSG("%22llu", pstDevDbgAttr->u64PmTimeoutLatencyNS);
        MI_ISP_KMSG("\n");
    }
    MI_ISP_KMSG("\r");
    MI_ISP_KMSG("  devId ChnDbgLv   SensorSort");
    MI_ISP_KMSG("\n");
    for (u32DevId = 0; u32DevId < MI_ISP_MAX_DEVICE_NUM; u32DevId++)
    {
        pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[u32DevId];
        for (u32ChnId = 0; u32ChnId < MI_ISP_MAX_CHN_NUM; u32ChnId++)
        {
            MI_ISP_KMSG("\r");
            MI_ISP_KMSG("%7d", u32DevId);
            MI_ISP_KMSG("%3d%3d%3d", pstDevDbgAttr->u32ChnDbgLv[u32ChnId][0], pstDevDbgAttr->u32ChnDbgLv[u32ChnId][1],
                        pstDevDbgAttr->u32ChnDbgLv[u32ChnId][2]);
            MI_ISP_KMSG("%5d%3d%3d%3d%3d%3d%3d%3d", pstDevDbgAttr->au8SensorPadMap[u32ChnId][0], pstDevDbgAttr->au8SensorPadMap[u32ChnId][1],
                        pstDevDbgAttr->au8SensorPadMap[u32ChnId][2], pstDevDbgAttr->au8SensorPadMap[u32ChnId][3],
                        pstDevDbgAttr->au8SensorPadMap[u32ChnId][4], pstDevDbgAttr->au8SensorPadMap[u32ChnId][5],
                        pstDevDbgAttr->au8SensorPadMap[u32ChnId][6], pstDevDbgAttr->au8SensorPadMap[u32ChnId][7]);
            MI_ISP_KMSG("\n");
        }
    }

    MI_ISP_KMSG("\n\r %12s%10s%12s\n", "HwOutPortId", "CrcEnable", "BaseFrameIdx");
    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        pstPortDbgAttr = &pstModuleDbgAttr->stHWOutPortDbgAttr[u32PortId];
        MI_ISP_KMSG("\r");
        MI_ISP_KMSG("%12d", u32PortId);
        MI_ISP_KMSG("%10d", pstPortDbgAttr->bCrcCheck);
        MI_ISP_KMSG("%12d", pstPortDbgAttr->u32BaseFrameIdx);
        MI_ISP_KMSG("\n");
    }
    MI_ISP_KMSG("\n\r--------------------- End dump isp ModuleDbgAttr info -----------------------\n");
}

MI_S32 MI_ISP_MODPARAM_HWOutPortDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_U32  u32RealSize                          = MI_ISP_MAX_PORT_NUM;
    MI_BOOL abCrcEnable[MI_ISP_MAX_PORT_NUM]     = {0};
    MI_U32  au32BaseFrameIdx[MI_ISP_MAX_PORT_NUM] = {0};
    MI_U32  u32PortId                            = 0;

    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "bCrcEnableArray", E_MI_MODPARAMTYPE_MI_BOOL, MI_ISP_ARRAY_SIZE(abCrcEnable), abCrcEnable, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u32BaseFrameIdxArray", E_MI_MODPARAMTYPE_MI_U32, MI_ISP_ARRAY_SIZE(au32BaseFrameIdx), au32BaseFrameIdx,
                                &u32RealSize);
    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        pstModuleDbgAttr->stHWOutPortDbgAttr[u32PortId].bCrcCheck       = abCrcEnable[u32PortId];
        pstModuleDbgAttr->stHWOutPortDbgAttr[u32PortId].u32BaseFrameIdx = au32BaseFrameIdx[u32PortId];
    }
    return MI_SUCCESS;
}

MI_S32 MI_ISP_MODPARAM_DevDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_U32                    u32RealSize                                    = MI_ISP_MAX_DEVICE_NUM;
    MI_U32                    u32SnrSortSize                                 = 0;
    MI_BOOL                   abUseHwReset[MI_ISP_MAX_DEVICE_NUM]            = {TRUE};
    MI_BOOL                   abCmdqTimeOutDbg[MI_ISP_MAX_DEVICE_NUM]        = {FALSE};
    MI_U16                    au16CpuMaskAffinity[MI_ISP_MAX_DEVICE_NUM]     = {0};
    MI_U32                    au32ThreadPriority[MI_ISP_MAX_DEVICE_NUM]      = {98};
    MI_U32                    au32ChnMaxNum[MI_ISP_MAX_DEVICE_NUM]           = {MI_ISP_MAX_CHN_NUM};
    MI_U64                    au64PmTimeoutLatencyNS[MI_ISP_MAX_DEVICE_NUM] = {1000000000ULL};
    MI_U32                    au32Value[MI_ISP_MAX_CHN_NUM * 4]              = {0};
    MI_U8                     au8SnrSort[MI_ISP_MAX_CHN_NUM * 10]            = {0};
    MI_U32                    u32DevId                                       = 0;
    MI_U32                    u32ChnId                                       = 0;
    MI_U32                    i                                              = 0;
    MI_U32                    j                                              = 0;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr;

    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "bUseHwResetArray", E_MI_MODPARAMTYPE_MI_BOOL, MI_ISP_ARRAY_SIZE(abUseHwReset), abUseHwReset,
                                &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "bCmdqTimeOutDbgArray", E_MI_MODPARAMTYPE_MI_BOOL, MI_ISP_ARRAY_SIZE(abCmdqTimeOutDbg),
                                abCmdqTimeOutDbg, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u16CpuMaskAffinityArray", E_MI_MODPARAMTYPE_MI_U16, MI_ISP_ARRAY_SIZE(au16CpuMaskAffinity),
                                au16CpuMaskAffinity, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u32threadPriorityArray", E_MI_MODPARAMTYPE_MI_U32, MI_ISP_ARRAY_SIZE(au32ThreadPriority),
                                au32ThreadPriority, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u32ChnMaxNumArray", E_MI_MODPARAMTYPE_MI_U32, MI_ISP_ARRAY_SIZE(au32ChnMaxNum), au32ChnMaxNum,
                                &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u64PmTimeoutLatencyNS", E_MI_MODPARAMTYPE_MI_U64, MI_ISP_ARRAY_SIZE(au64PmTimeoutLatencyNS),
                                au64PmTimeoutLatencyNS, &u32RealSize);
    for (u32DevId = 0; u32DevId < MI_ISP_MAX_DEVICE_NUM; u32DevId++)
    {
        pstDevDbgAttr                                 = &pstModuleDbgAttr->stDevDbgAttr[u32DevId];
        pstDevDbgAttr->stCmdqTimeoutDbgCfg[0].bEnable = abCmdqTimeOutDbg[u32DevId];
        if (abCmdqTimeOutDbg[u32DevId])
        {
            CamOsSnprintf(pstDevDbgAttr->stCmdqTimeoutDbgCfg[0].s8KeyWord, sizeof(pstDevDbgAttr->stCmdqTimeoutDbgCfg[0].s8KeyWord), "%s", "cat");
            CamOsSnprintf(pstDevDbgAttr->stCmdqTimeoutDbgCfg[0].s8CmdLine, sizeof(pstDevDbgAttr->stCmdqTimeoutDbgCfg[0].s8CmdLine), "%s%d",
                          "/proc/mi_modules/mi_isp/mi_isp", u32DevId);
            CamOsSnprintf(pstDevDbgAttr->stCmdqTimeoutDbgCfg[0].s8DumpInfoPath, sizeof(pstDevDbgAttr->stCmdqTimeoutDbgCfg[0].s8DumpInfoPath),
                          "%s%d_%s", "/var/mi_ispDev", u32DevId, "cmdqtimeoutDbgInfo");
        }
        pstDevDbgAttr->bUseHwReset           = abUseHwReset[u32DevId];
        pstDevDbgAttr->bPassUseCmdq[0]       = TRUE;
        pstDevDbgAttr->u16CpuMaskAffinity    = au16CpuMaskAffinity[u32DevId];
        pstDevDbgAttr->u32threadPriority     = au32ThreadPriority[u32DevId];
        pstDevDbgAttr->u32ChnMaxNumber       = au32ChnMaxNum[u32DevId];
        pstDevDbgAttr->u64PmTimeoutLatencyNS = au64PmTimeoutLatencyNS[u32DevId];
        for (u32ChnId = 0; u32ChnId < MI_ISP_MAX_CHN_NUM; u32ChnId++)
        {
            pstDevDbgAttr->au8ChnMaxEnqTasks[u32ChnId] = 2;
        }
    }

    u32RealSize = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u32DevDbgLv", E_MI_MODPARAMTYPE_MI_U32, MI_ISP_ARRAY_SIZE(au32Value), au32Value,
                                &u32RealSize);
    if (u32RealSize == 2 && au32Value[0] < MI_ISP_MAX_DEVICE_NUM)
    {
        pstModuleDbgAttr->stDevDbgAttr[au32Value[0]].u32Dbglev = au32Value[1];
    }

    u32RealSize = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u32ChnDbgLv", E_MI_MODPARAMTYPE_MI_U32, MI_ISP_ARRAY_SIZE(au32Value), au32Value,
                                &u32RealSize);
    if (u32RealSize && u32RealSize % 4 == 0)
    {
        for (i = 0; i < u32RealSize / 4; i++)
        {
            u32DevId = au32Value[i * 4];
            u32ChnId = au32Value[i * 4 + 1];
            if (u32DevId >= MI_ISP_MAX_DEVICE_NUM || u32ChnId >= MI_ISP_MAX_CHN_NUM)
            {
                continue;
            }
            pstModuleDbgAttr->stDevDbgAttr[u32DevId].u32ChnDbgLv[u32ChnId][0] = u32ChnId;
            pstModuleDbgAttr->stDevDbgAttr[u32DevId].u32ChnDbgLv[u32ChnId][1] = au32Value[i * 4 + 2];
            pstModuleDbgAttr->stDevDbgAttr[u32DevId].u32ChnDbgLv[u32ChnId][2] = au32Value[i * 4 + 3];
        }
    }

    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "setsnrpadsort", E_MI_MODPARAMTYPE_MI_U8, MI_ISP_ARRAY_SIZE(au8SnrSort), au8SnrSort, &u32SnrSortSize);
    if (u32SnrSortSize && u32SnrSortSize % 10 == 0)
    {
        for (i = 0; i < u32SnrSortSize / 10; i++)
        {
            u32DevId = au8SnrSort[i * 10];
            u32ChnId = au8SnrSort[i * 10 + 1];
            if (u32DevId >= MI_ISP_MAX_DEVICE_NUM || u32ChnId >= MI_ISP_MAX_CHN_NUM)
            {
                continue;
            }
            for (j = 0; j < 8; j++)
            {
                pstModuleDbgAttr->stDevDbgAttr[u32DevId].au8SensorPadMap[u32ChnId][j] = au8SnrSort[i * 10 + 2 + j];
            }
        }
    }

    u32RealSize = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "au8ChnMaxEnqTasks", E_MI_MODPARAMTYPE_MI_U32, MI_ISP_ARRAY_SIZE(au32Value), au32Value,
                                &u32RealSize);
    if (u32RealSize && u32RealSize % 3 == 0)
    {
        for (i = 0; i < u32RealSize / 3; i++)
        {
            u32DevId = au32Value[i * 3];
            u32ChnId = au32Value[i * 3 + 1];
            if (u32DevId >= MI_ISP_MAX_DEVICE_NUM || u32ChnId >= MI_ISP_MAX_CHN_NUM)
            {
                continue;
            }
            pstModuleDbgAttr->stDevDbgAttr[u32DevId].au8ChnMaxEnqTasks[u32ChnId] = au32Value[i * 3 + 2];
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_ISP_MODPARAM_ModuleDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    pstModuleDbgAttr->bSeg1Hdrout            = FALSE;
    pstModuleDbgAttr->u32DefaultDropNum      = 10;
    pstModuleDbgAttr->s32ForceOverlap        = -1;
    pstModuleDbgAttr->s32RotExtraBuf         = -1;
    pstModuleDbgAttr->s32BufLayout           = -1;
    pstModuleDbgAttr->bDefaultDropFifoBuffer = TRUE;
    pstModuleDbgAttr->bFlushBuffer           = TRUE;
    pstModuleDbgAttr->s32ModuleTotalPlanenum = -1;
    pstModuleDbgAttr->bEnableSuspendWaitDone = FALSE;
    pstModuleDbgAttr->bEnableIspPerframeMask = TRUE;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "bSeg1Hdrout", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bSeg1Hdrout);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "u32DefaultDropNum", E_MI_MODPARAMTYPE_MI_U32, &pstModuleDbgAttr->u32DefaultDropNum);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "s32ForceOverlap", E_MI_MODPARAMTYPE_MI_S32, &pstModuleDbgAttr->s32ForceOverlap);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "s32RotExtraBuf", E_MI_MODPARAMTYPE_MI_S32, &pstModuleDbgAttr->s32RotExtraBuf);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "s32BufLayout", E_MI_MODPARAMTYPE_MI_S32, &pstModuleDbgAttr->s32BufLayout);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "bDefaultDropFifoBuffer", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bDefaultDropFifoBuffer);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "bFlushBuffer", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bFlushBuffer);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "s32ModuleTotalPlanenum", E_MI_MODPARAMTYPE_MI_S32, &pstModuleDbgAttr->s32ModuleTotalPlanenum);
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_ISP", "rootPath", 128, g_IspRoot);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "bEnableSuspendWaitDone", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bEnableSuspendWaitDone);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "bEnableIspPerframeMask", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bEnableIspPerframeMask);
    MI_ISP_MODPARAM_DevDbgParamInit(pstModuleDbgAttr);
    MI_ISP_MODPARAM_HWOutPortDbgParamInit(pstModuleDbgAttr);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_MODPARAM_ModuleDbgInit(void)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;

    pstModuAttr->pstModuleDbgAttr = CamOsMemAlloc(sizeof(MI_ISP_IMPL_ModuleDbglAttr_t));
    if (pstModuAttr->pstModuleDbgAttr == NULL)
    {
        DBG_ERR(418, "ISP alloc module Debug install fail \n");
        return MI_ERR_ISP_NOMEM;
    }
    MI_ISP_MODPARAM_ModuleDbgParamInit(pstModuAttr->pstModuleDbgAttr);
    MI_ISP_MODPARAM_ModuleDbgParamPrint(pstModuAttr->pstModuleDbgAttr);
    return MI_SUCCESS;
}

MI_S32 MI_ISP_MODPARAM_ModuleDbgDeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;

    if (pstModuAttr->pstModuleDbgAttr)
    {
        CamOsMemRelease(pstModuAttr->pstModuleDbgAttr);
        pstModuAttr->pstModuleDbgAttr = NULL;
    }

    return s32Ret;
}

#endif
