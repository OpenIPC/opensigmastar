extern MI_ISP_IMPL_ModuleRes_t g_stIspModRes;

void MI_ISP_MODPARAM_ModuleDbgParamPrint(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_U32 i;

    ISP_PROC_PRINT("\n\r--------------------- start dump isp ModuleDbgAttr info -----------------------\n");
    ISP_PROC_PRINT("\n\r%9s%15s%13s%13s%11s%15s%10s%18s%22s\n", "ModuleId", "DefaultDropNum", "ForceOverlap", "RotExtraBuf", "BufLayout", "bDropFifoBuff", "FlushBuff", "ModuleTotalPlanenum", "EnableSuspendWaitDone");
    ISP_PROC_PRINT("\r");
    ISP_PROC_PRINT("%9d", 33);
    ISP_PROC_PRINT("%15d", pstModuleDbgAttr->u32DefaultDropNum);
    ISP_PROC_PRINT("%13d", pstModuleDbgAttr->s32ForceOverlap);
    ISP_PROC_PRINT("%13d", pstModuleDbgAttr->s32RotExtraBuf);
    ISP_PROC_PRINT("%11d", pstModuleDbgAttr->s32BufLayout);
    ISP_PROC_PRINT("%15d", pstModuleDbgAttr->bDefaultDropFifoBuffer);
    ISP_PROC_PRINT("%10d", pstModuleDbgAttr->bFlushBuffer);
    ISP_PROC_PRINT("%18d", pstModuleDbgAttr->s32ModuleTotalPlanenum);
    ISP_PROC_PRINT("%11d", pstModuleDbgAttr->bEnableSuspendWaitDone);
    ISP_PROC_PRINT("\n");
    ISP_PROC_PRINT("\n\r%7s%15s%9s%22s\n", "devId", "threadPriority", "DevDbglv", "u64PmTimeoutLatencyNS");
    ISP_PROC_PRINT("\r");
    ISP_PROC_PRINT("%7d", 0);
    ISP_PROC_PRINT("%15d", pstModuleDbgAttr->stDevDbgAttr[0].u32threadPriority);
    ISP_PROC_PRINT("%9d", pstModuleDbgAttr->stDevDbgAttr[0].u32Dbglev);
    ISP_PROC_PRINT("%22llu", pstModuleDbgAttr->stDevDbgAttr[0].u64PmTimeoutLatencyNS);
    ISP_PROC_PRINT("\n");
    ISP_PROC_PRINT("\r");
    ISP_PROC_PRINT("  devId ChnDbgLv   SensorSort");
    ISP_PROC_PRINT("\n");
    for (i = 0; i < 4; i++)
    {
        ISP_PROC_PRINT("\r");
        ISP_PROC_PRINT("%7d", 0);
        ISP_PROC_PRINT("%3d%3d%3d", pstModuleDbgAttr->stDevDbgAttr[0].u32ChnDbgLv[i][0], pstModuleDbgAttr->stDevDbgAttr[0].u32ChnDbgLv[i][1], pstModuleDbgAttr->stDevDbgAttr[0].u32ChnDbgLv[i][2]);
        ISP_PROC_PRINT("\n");
    }
    ISP_PROC_PRINT("\n\r %12s%10s%12s\n", "HwOutPortId", "CrcEnable", "BaseFrameIdx");
    for (i = 0; i < 2; i++)
    {
        ISP_PROC_PRINT("\r");
        ISP_PROC_PRINT("%12d", i);
        ISP_PROC_PRINT("%10d", pstModuleDbgAttr->stHWOutPortDbgAttr[i].bCrcCheck);
        ISP_PROC_PRINT("%12d", pstModuleDbgAttr->stHWOutPortDbgAttr[i].u32BaseFrameIdx);
        ISP_PROC_PRINT("\n");
    }
    ISP_PROC_PRINT("\n\r--------------------- End dump isp ModuleDbgAttr info -----------------------\n");
}

MI_S32 MI_ISP_MODPARAM_DevDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_U32 u32Cursor;
    MI_U32 u32ParamNum = 1;
    MI_U32 u32threadPriorityArray[1] = {98};
    MI_U32 u32ChnMaxNumArray[1] = {4};
    MI_U64 u64PmTimeoutLatencyNS[1] = {1000000000};
    MI_U8 u8RetryFirstFrame[4] = {0};
    MI_U32 au32Param[16];
    MI_ISP_DEV devId;
    MI_ISP_CHANNEL chnId;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[0];

    memset(au32Param, 0, sizeof(au32Param));
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u32threadPriorityArray", E_MI_MODPARAMTYPE_MI_U32, 1, u32threadPriorityArray, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u32ChnMaxNumArray", E_MI_MODPARAMTYPE_MI_U32, 1, u32ChnMaxNumArray, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u64PmTimeoutLatencyNS", E_MI_MODPARAMTYPE_MI_U64, 1, u64PmTimeoutLatencyNS, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u8RetryFirstFrame", E_MI_MODPARAMTYPE_MI_U8, 4, u8RetryFirstFrame, &u32ParamNum);
    for (chnId = 0; chnId < 4; chnId++)
    {
        pstDevDbgAttr->au8ChnMaxEnqTasks[chnId] = 2;
        pstDevDbgAttr->au8ChnMetaDataTypeMask[chnId] = 0;
        pstDevDbgAttr->au8RetryFirstFrame[chnId] = u8RetryFirstFrame[chnId];
    }
    pstDevDbgAttr->bPassUseCmdq[0] = 1;
    pstDevDbgAttr->bPassUseCmdq[1] = 1;
    pstDevDbgAttr->bPassUseCmdq[2] = 1;
    pstDevDbgAttr->u32threadPriority = u32threadPriorityArray[0];
    pstDevDbgAttr->u32ChnMaxNumber = u32ChnMaxNumArray[0];
    pstDevDbgAttr->u64PmTimeoutLatencyNS = u64PmTimeoutLatencyNS[0];
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u32DevDbgLv", E_MI_MODPARAMTYPE_MI_U32, 16, au32Param, &u32ParamNum);
    if (u32ParamNum == 2)
    {
        devId = au32Param[0];
        if (devId < 1)
        {
            pstModuleDbgAttr->stDevDbgAttr[devId].u32Dbglev = au32Param[1];
        }
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u32ChnDbgLv", E_MI_MODPARAMTYPE_MI_U32, 16, au32Param, &u32ParamNum);
    if (u32ParamNum % 4 == 0)
    {
        for (u32Cursor = 0; u32Cursor < u32ParamNum / 4; u32Cursor++)
        {
            devId = au32Param[u32Cursor * 4];
            chnId = au32Param[u32Cursor * 4 + 1];
            if (devId < 1 && chnId < 4)
            {
                pstModuleDbgAttr->stDevDbgAttr[devId].u32ChnDbgLv[chnId][0] = chnId;
                pstModuleDbgAttr->stDevDbgAttr[devId].u32ChnDbgLv[chnId][1] = au32Param[u32Cursor * 4 + 2];
                pstModuleDbgAttr->stDevDbgAttr[devId].u32ChnDbgLv[chnId][2] = au32Param[u32Cursor * 4 + 3];
            }
        }
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "au8ChnMaxEnqTasks", E_MI_MODPARAMTYPE_MI_U32, 16, au32Param, &u32ParamNum);
    if (u32ParamNum % 3 == 0)
    {
        for (u32Cursor = 0; u32Cursor < u32ParamNum / 3; u32Cursor++)
        {
            devId = au32Param[u32Cursor * 3];
            chnId = au32Param[u32Cursor * 3 + 1];
            if (devId < 1 && chnId < 4)
            {
                pstModuleDbgAttr->stDevDbgAttr[devId].au8ChnMaxEnqTasks[chnId] = au32Param[u32Cursor * 3 + 2];
            }
        }
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "au8MultiChNum", E_MI_MODPARAMTYPE_MI_U32, 16, au32Param, &u32ParamNum);
    if (u32ParamNum % 3 == 0)
    {
        for (u32Cursor = 0; u32Cursor < u32ParamNum / 3; u32Cursor++)
        {
            devId = au32Param[u32Cursor * 3];
            chnId = au32Param[u32Cursor * 3 + 1];
            if (devId < 1 && chnId < 4)
            {
                pstModuleDbgAttr->stDevDbgAttr[devId].au8MultiChNum[chnId] = au32Param[u32Cursor * 3 + 2];
            }
        }
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "u32MetaDataTypeMaskArray", E_MI_MODPARAMTYPE_MI_U32, 16, au32Param, &u32ParamNum);
    if (u32ParamNum % 3 == 0)
    {
        for (u32Cursor = 0; u32Cursor < u32ParamNum / 3; u32Cursor++)
        {
            devId = au32Param[u32Cursor * 3];
            chnId = au32Param[u32Cursor * 3 + 1];
            if (devId < 1 && chnId < 4)
            {
                pstModuleDbgAttr->stDevDbgAttr[devId].au8ChnMetaDataTypeMask[chnId] = au32Param[u32Cursor * 3 + 2];
            }
        }
    }
    return 0;
}

MI_S32 MI_ISP_MODPARAM_ModuleDbgParamInit(MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_U32 i;
    MI_U32 u32ParamNum;
    MI_U32 au32Param[16];

    u32ParamNum = 0;
    memset(au32Param, 0, sizeof(au32Param));
    pstModuleDbgAttr->u32DefaultDropNum = 10;
    pstModuleDbgAttr->bDefaultDropFifoBuffer = 1;
    pstModuleDbgAttr->bFlushBuffer = 1;
    pstModuleDbgAttr->s32ForceOverlap = -1;
    pstModuleDbgAttr->s32RotExtraBuf = -1;
    pstModuleDbgAttr->s32BufLayout = -1;
    pstModuleDbgAttr->s32ModuleTotalPlanenum = -1;
    pstModuleDbgAttr->bEnableSuspendWaitDone = 1;
    pstModuleDbgAttr->bUseVifSta = 1;
    pstModuleDbgAttr->s32AibnrExtraBuf[0] = 64;
    pstModuleDbgAttr->s32AibnrExtraBuf[1] = 0;
    pstModuleDbgAttr->s32HdrRingBufRatio = -1;
    pstModuleDbgAttr->u32DnrBnRatio = 0;
    pstModuleDbgAttr->bFixedDropNum = 0;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "u32DefaultDropNum", E_MI_MODPARAMTYPE_MI_U32, &pstModuleDbgAttr->u32DefaultDropNum);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "s32ForceOverlap", E_MI_MODPARAMTYPE_MI_S32, &pstModuleDbgAttr->s32ForceOverlap);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "s32RotExtraBuf", E_MI_MODPARAMTYPE_MI_S32, &pstModuleDbgAttr->s32RotExtraBuf);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "s32BufLayout", E_MI_MODPARAMTYPE_MI_S32, &pstModuleDbgAttr->s32BufLayout);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "bDefaultDropFifoBuffer", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bDefaultDropFifoBuffer);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "bFlushBuffer", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bFlushBuffer);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "s32ModuleTotalPlanenum", E_MI_MODPARAMTYPE_MI_S32, &pstModuleDbgAttr->s32ModuleTotalPlanenum);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "bEnableSuspendWaitDone", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bEnableSuspendWaitDone);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "bUseVifSta", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bUseVifSta);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "bFixedDropNum", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bFixedDropNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "s32BnrExtraBufLine", E_MI_MODPARAMTYPE_MI_U32, 2, pstModuleDbgAttr->s32AibnrExtraBuf, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "bEnableAiBnrArray", E_MI_MODPARAMTYPE_MI_BOOL, 4, pstModuleDbgAttr->bEnableAiBnr, &u32ParamNum);
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_ISP", "s32ResolutionArray", E_MI_MODPARAMTYPE_MI_U32, 12, au32Param, &u32ParamNum);
    if (u32ParamNum != 0 && u32ParamNum % 3 == 0)
    {
        pstModuleDbgAttr->s32UserChnCount = u32ParamNum / 3;
        for (i = 0; i < u32ParamNum / 3; i++)
        {
            pstModuleDbgAttr->s32Resolution[i][0] = au32Param[i * 3];
            pstModuleDbgAttr->s32Resolution[i][1] = au32Param[i * 3 + 1];
            pstModuleDbgAttr->s32Resolution[i][2] = au32Param[i * 3 + 2];
        }
    }
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "u32HdrRingBufRatio", E_MI_MODPARAMTYPE_MI_S32, &pstModuleDbgAttr->s32HdrRingBufRatio);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_ISP", "u32DnrBnRatio", E_MI_MODPARAMTYPE_MI_U32, &pstModuleDbgAttr->u32DnrBnRatio);
    MI_ISP_MODPARAM_DevDbgParamInit(pstModuleDbgAttr);
    return 0;
}

MI_S32 MI_ISP_MODPARAM_ModuleDbgInit(void)
{

    g_stIspModRes.pstModuleDbgAttr = ISP_SYS_MemAlloc(sizeof(MI_ISP_IMPL_ModuleDbglAttr_t));
    if (g_stIspModRes.pstModuleDbgAttr == NULL)
    {
        DBG_ERR(377, "ISP alloc module Debug install fail \n");
        return MI_ERR_ISP_NOMEM;
    }
    MI_ISP_MODPARAM_ModuleDbgParamInit(g_stIspModRes.pstModuleDbgAttr);
    MI_ISP_MODPARAM_ModuleDbgParamPrint(g_stIspModRes.pstModuleDbgAttr);
    return 0;
}

MI_S32 MI_ISP_MODPARAM_ModuleDbgDeInit(void)
{
    if (g_stIspModRes.pstModuleDbgAttr != NULL)
    {
        ISP_SYS_MemRelease(&g_stIspModRes.pstModuleDbgAttr);
        g_stIspModRes.pstModuleDbgAttr = NULL;
    }
    return 0;
}
