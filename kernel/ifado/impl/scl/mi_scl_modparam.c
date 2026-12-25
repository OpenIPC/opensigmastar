#ifdef MI_SCL_IMPL_C

#define MI_SCL_MODPARAM_PATH_LEN  128
#define MI_SCL_MODPARAM_DBG_NUM   36
#define MI_SCL_MODPARAM_CHN_NUM   6

MI_S32 MI_SCL_MODPARAM_HWSclDbgParamInit(MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_BOOL abCrcEnable[MI_SCL_HWSCL_MAX_NUM] = {FALSE};
    MI_BOOL abEnableTileMode[MI_SCL_HWSCL_MAX_NUM] = {FALSE};
    MI_U16 au16ByteWrite[MI_SCL_HWSCL_MAX_NUM];
    MI_U16 au16FilterType[MI_SCL_HWSCL_MAX_NUM] = {0};
    MI_U16 au16RingLineCnt[MI_SCL_HWSCL_MAX_NUM] = {0};
    MI_U32 u32RealSize = MI_SCL_HWSCL_MAX_NUM;
    MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr;
    MI_BOOL bHvspUp = FALSE;
    char as8ParamName[32];
    char *ps8FilePath;
    MI_U32 i;
    MI_U32 j;

    CamOsMemset(abCrcEnable, 0, sizeof(abCrcEnable));
    CamOsMemset(abEnableTileMode, 0, sizeof(abEnableTileMode));
    CamOsMemset(au16ByteWrite, 0, sizeof(au16ByteWrite));
    CamOsMemset(au16FilterType, 0, sizeof(au16FilterType));
    CamOsMemset(au16RingLineCnt, 0, sizeof(au16RingLineCnt));
    for (i = 0; i < MI_SCL_HWSCL_MAX_NUM; i++)
    {
        au16ByteWrite[i] = 0xffff;
        au16RingLineCnt[i] = 0xffff;
    }
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "bCrcEnableArray", E_MI_MODPARAMTYPE_MI_BOOL, sizeof(abCrcEnable), abCrcEnable, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "bEnableTileModeArray", E_MI_MODPARAMTYPE_MI_BOOL, sizeof(abEnableTileMode), abEnableTileMode,
                                &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u16ByteWriteArray", E_MI_MODPARAMTYPE_MI_U16, sizeof(au16ByteWrite) / sizeof(au16ByteWrite[0]), au16ByteWrite,
                                &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u16FilterTypeArray", E_MI_MODPARAMTYPE_MI_U16, sizeof(au16FilterType) / sizeof(au16FilterType[0]), au16FilterType,
                                &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u16RingLineCntArray", E_MI_MODPARAMTYPE_MI_U16, sizeof(au16RingLineCnt) / sizeof(au16RingLineCnt[0]), au16RingLineCnt,
                                &u32RealSize);
    ps8FilePath = CamOsMemAlloc(MI_SCL_MODPARAM_PATH_LEN);
    for (i = 0; i < MI_SCL_HWSCL_MAX_NUM; i++)
    {
        pstHWSclDbgAttr = &pstModuleDbgAttr->stHWSclDbgAttr[i];
        if (au16ByteWrite[i] == 0xffff)
        {
            pstHWSclDbgAttr->stByteWriteInstall.u8Enable = 0xff;
        }
        else if (au16ByteWrite[i])
        {
            pstHWSclDbgAttr->stByteWriteInstall.u16PixelOffset = au16ByteWrite[i];
            pstHWSclDbgAttr->stByteWriteInstall.u8Enable = 1;
        }
        else
        {
            pstHWSclDbgAttr->stByteWriteInstall.u8Enable = 0;
        }
        pstHWSclDbgAttr->bCrcCheck = abCrcEnable[i];
        pstHWSclDbgAttr->bEnableTileMode = abEnableTileMode[i];
        pstHWSclDbgAttr->eMhalFilterType = au16FilterType[i];
        pstHWSclDbgAttr->u16RingLineCnt = au16RingLineCnt[i];
        if (ps8FilePath)
        {
            CamOsSnprintf(as8ParamName, sizeof(as8ParamName), "bHvsp%dUp", i);
            bHvspUp = FALSE;
            MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", as8ParamName, E_MI_MODPARAMTYPE_MI_BOOL, &bHvspUp);
            pstHWSclDbgAttr->bHvspUp = bHvspUp;
            for (j = 0; j < 2; j++)
            {
                if (pstHWSclDbgAttr->apHvspFilePath[j])
                {
                    CamOsMemRelease(pstHWSclDbgAttr->apHvspFilePath[j]);
                    pstHWSclDbgAttr->apHvspFilePath[j] = NULL;
                }
                CamOsSnprintf(as8ParamName, sizeof(as8ParamName), "au8Hvsp%dFilePath%s", i, j ? "V" : "H");
                ps8FilePath[0] = '\0';
                MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_SCL", as8ParamName, MI_SCL_MODPARAM_PATH_LEN, ps8FilePath);
                if (ps8FilePath[0])
                {
                    pstHWSclDbgAttr->apHvspFilePath[j] = CamOsMemAlloc(MI_SCL_MODPARAM_PATH_LEN);
                    if (pstHWSclDbgAttr->apHvspFilePath[j])
                    {
                        CamOsStrncpy(pstHWSclDbgAttr->apHvspFilePath[j], ps8FilePath, CamOsStrlen(ps8FilePath) + 1);
                    }
                }
            }
        }
    }
    if (ps8FilePath)
    {
        CamOsMemRelease(ps8FilePath);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_MODPARAM_DevDbgParamInit(MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_BOOL abUseHwReset[MI_SCL_DEV_MAX_NUM];
    MI_BOOL abCmdqTimeOutDbg[MI_SCL_DEV_MAX_NUM];
    MI_BOOL abDoubleVsyncDrop[MI_SCL_DEV_MAX_NUM];
    MI_BOOL abEnable2LVScalingdown[MI_SCL_DEV_MAX_NUM];
    MI_U16 au16CpuMaskAffinity[MI_SCL_DEV_MAX_NUM];
    MI_U32 au32ThreadPriority[MI_SCL_DEV_MAX_NUM];
    MI_U32 au32CmdqSize[MI_SCL_DEV_MAX_NUM];
    MI_U32 au32BaseFrameIdx[MI_SCL_DEV_MAX_NUM];
    MI_U32 au32MultiringPatchID[MI_SCL_DEV_MAX_NUM];
    MI_U64 au64PmTimeoutLatencyNS[MI_SCL_DEV_MAX_NUM];
    MI_U32 au32PatMode[MI_SCL_DEV_MAX_NUM][3];
    MI_U8 au8DbgLv[MI_SCL_MODPARAM_DBG_NUM];
    MI_U32 u32RealSize = MI_SCL_DEV_MAX_NUM;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr;
    MI_U32 i;
    MI_U32 j;

    CamOsMemset(au16CpuMaskAffinity, 0, sizeof(au16CpuMaskAffinity));
    CamOsMemset(au32ThreadPriority, 0, sizeof(au32ThreadPriority));
    CamOsMemset(au32CmdqSize, 0, sizeof(au32CmdqSize));
    CamOsMemset(abUseHwReset, 0, sizeof(abUseHwReset));
    CamOsMemset(abCmdqTimeOutDbg, 0, sizeof(abCmdqTimeOutDbg));
    CamOsMemset(au8DbgLv, 0, sizeof(au8DbgLv));
    CamOsMemset(au32PatMode, 0, sizeof(au32PatMode));
    CamOsMemset(abDoubleVsyncDrop, 0, sizeof(abDoubleVsyncDrop));
    CamOsMemset(au64PmTimeoutLatencyNS, 0, sizeof(au64PmTimeoutLatencyNS));
    CamOsMemset(au32BaseFrameIdx, 0, sizeof(au32BaseFrameIdx));
    for (i = 0; i < MI_SCL_DEV_MAX_NUM; i++)
    {
        au32ThreadPriority[i] = 98;
        au32CmdqSize[i] = 0x16400;
        abUseHwReset[i] = TRUE;
        au64PmTimeoutLatencyNS[i] = 1000000000;
        abEnable2LVScalingdown[i] = FALSE;
        au32MultiringPatchID[i] = 3;
    }
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "bUseHwResetArray", E_MI_MODPARAMTYPE_MI_BOOL, sizeof(abUseHwReset), abUseHwReset,
                                &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "bCmdqTimeOutDbgArray", E_MI_MODPARAMTYPE_MI_BOOL, sizeof(abCmdqTimeOutDbg), abCmdqTimeOutDbg,
                                &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u16CpuMaskAffinityArray", E_MI_MODPARAMTYPE_MI_U16, MI_SCL_DEV_MAX_NUM,
                                au16CpuMaskAffinity, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u32threadPriorityArray", E_MI_MODPARAMTYPE_MI_U32, MI_SCL_DEV_MAX_NUM,
                                au32ThreadPriority, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u32CmdqSizeArray", E_MI_MODPARAMTYPE_MI_U32, MI_SCL_DEV_MAX_NUM, au32CmdqSize, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u32PatMode", E_MI_MODPARAMTYPE_MI_U32, MI_SCL_DEV_MAX_NUM * 3, au32PatMode, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "bDoubleVsyncDropDbgArray", E_MI_MODPARAMTYPE_MI_BOOL, sizeof(abDoubleVsyncDrop),
                                abDoubleVsyncDrop, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u64PmTimeoutLatencyNS", E_MI_MODPARAMTYPE_MI_U64, MI_SCL_DEV_MAX_NUM,
                                au64PmTimeoutLatencyNS, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u32BaseFrameIdxArray", E_MI_MODPARAMTYPE_MI_U32, MI_SCL_DEV_MAX_NUM, au32BaseFrameIdx,
                                &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "bEnable2LVScalingdown", E_MI_MODPARAMTYPE_MI_BOOL, sizeof(abEnable2LVScalingdown),
                                abEnable2LVScalingdown, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u32MultiringPatchID", E_MI_MODPARAMTYPE_MI_U32, MI_SCL_DEV_MAX_NUM,
                                au32MultiringPatchID, &u32RealSize);
    for (i = 0; i < MI_SCL_DEV_MAX_NUM; i++)
    {
        pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[i];
        pstDevDbgAttr->u32Dbglev = 0;
        pstDevDbgAttr->u32IrqMode = 0;
        pstDevDbgAttr->stCmdqTimeoutDbgCfg[0].bEnable = abCmdqTimeOutDbg[i];
        pstDevDbgAttr->u32BaseFrameIdx = au32BaseFrameIdx[i];
        pstDevDbgAttr->u16CpuMaskAffinity = au16CpuMaskAffinity[i];
        pstDevDbgAttr->u32threadPriority = au32ThreadPriority[i];
        pstDevDbgAttr->u32CMDQ_SIZE = au32CmdqSize[i];
        pstDevDbgAttr->bUseHwReset = abUseHwReset[i];
        pstDevDbgAttr->bDoubleVsyncDrop = abDoubleVsyncDrop[i];
        pstDevDbgAttr->bUseCmdq = TRUE;
        pstDevDbgAttr->eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE;
        pstDevDbgAttr->u64PmTimeoutLatencyNS = au64PmTimeoutLatencyNS[i];
        pstDevDbgAttr->bEnable2LVScalingdown = abEnable2LVScalingdown[i];
        pstDevDbgAttr->u32MultiringPatchID = au32MultiringPatchID[i];
        for (j = 0; j < MI_SCL_MODPARAM_CHN_NUM; j++)
        {
            pstDevDbgAttr->u8ChnDbgLv[j][0] = 0xff;
            pstDevDbgAttr->u8ChnDbgLv[j][1] = 0;
            pstDevDbgAttr->au8ChnMaxEnqTasks[j] = 2;
        }
        pstDevDbgAttr->stPatGenAttr.stPatSize.u16Width = au32PatMode[i][0];
        pstDevDbgAttr->stPatGenAttr.stPatSize.u16Height = au32PatMode[i][1];
        pstDevDbgAttr->stPatGenAttr.u32PatternMode = au32PatMode[i][2];
        if (pstDevDbgAttr->stPatGenAttr.stPatSize.u16Width && pstDevDbgAttr->stPatGenAttr.stPatSize.u16Height)
        {
            pstDevDbgAttr->stPatGenAttr.bPatternEn = TRUE;
        }
    }
    u32RealSize = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u32DevDbgLv", E_MI_MODPARAMTYPE_MI_U8, sizeof(au8DbgLv), au8DbgLv, &u32RealSize);
    if (u32RealSize && u32RealSize % 2 == 0)
    {
        for (i = 0; i < u32RealSize / 2; i++)
        {
            if (au8DbgLv[i * 2] < MI_SCL_DEV_MAX_NUM)
            {
                pstModuleDbgAttr->stDevDbgAttr[au8DbgLv[i * 2]].u32Dbglev = au8DbgLv[i * 2 + 1];
            }
        }
    }
    u32RealSize = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u8ChnDbgLv", E_MI_MODPARAMTYPE_MI_U8, sizeof(au8DbgLv), au8DbgLv, &u32RealSize);
    if (u32RealSize && u32RealSize % 3 == 0)
    {
        for (i = 0; i < u32RealSize / 3; i++)
        {
            if (au8DbgLv[i * 3] >= MI_SCL_DEV_MAX_NUM || au8DbgLv[i * 3 + 1] >= MI_SCL_MODPARAM_CHN_NUM)
            {
                continue;
            }
            pstModuleDbgAttr->stDevDbgAttr[au8DbgLv[i * 3]].u8ChnDbgLv[au8DbgLv[i * 3 + 1]][0] = au8DbgLv[i * 3 + 1];
            pstModuleDbgAttr->stDevDbgAttr[au8DbgLv[i * 3]].u8ChnDbgLv[au8DbgLv[i * 3 + 1]][1] = au8DbgLv[i * 3 + 2];
        }
    }
    u32RealSize = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "au8ChnMaxEnqTasks", E_MI_MODPARAMTYPE_MI_U8, sizeof(au8DbgLv), au8DbgLv, &u32RealSize);
    if (u32RealSize && u32RealSize % 3 == 0)
    {
        for (i = 0; i < u32RealSize / 3; i++)
        {
            if (au8DbgLv[i * 3] >= MI_SCL_DEV_MAX_NUM || au8DbgLv[i * 3 + 1] >= MI_SCL_MODPARAM_CHN_NUM)
            {
                continue;
            }
            pstModuleDbgAttr->stDevDbgAttr[au8DbgLv[i * 3]].au8ChnMaxEnqTasks[au8DbgLv[i * 3 + 1]] = au8DbgLv[i * 3 + 2];
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_MODPARAM_ModuleDbgParamInit(MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    pstModuleDbgAttr->bEnableMultiRing = HAL_SCL_PLATFORM_SupportMultiRing();
    pstModuleDbgAttr->bDefaultDropFifoBuffer = TRUE;
    pstModuleDbgAttr->u32MaxChnNum = 4;
    pstModuleDbgAttr->u32SclClk = 0;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", "bEnableMultiRing", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bEnableMultiRing);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", "bDefaultDropFifoBuffer", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bDefaultDropFifoBuffer);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", "u32MaxChnNum", E_MI_MODPARAMTYPE_MI_U32, &pstModuleDbgAttr->u32MaxChnNum);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", "scl_clk", E_MI_MODPARAMTYPE_MI_U32, &pstModuleDbgAttr->u32SclClk);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", "u8HvspBypassEn", E_MI_MODPARAMTYPE_MI_U8, &pstModuleDbgAttr->u8HvspBypassEn);
    MI_SCL_MODPARAM_DevDbgParamInit(pstModuleDbgAttr);
    MI_SCL_MODPARAM_HWSclDbgParamInit(pstModuleDbgAttr);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_MODPARAM_UpdateModuleDbg(void)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;

    HAL_SCL_CHIP_ModuResParamCfg();
    MI_SCL_MODPARAM_ModuleDbgParamInit(pstModuleDbgAttr);

    return MI_SUCCESS;
}

MI_S32 MI_SCL_MODPARAM_AllocModuleDbg(void)
{
    if (gp_stSclModDbgParams && !gp_stSclModDbgParams->pstModuleDbgAttr)
    {
        gp_stSclModDbgParams->pstModuleDbgAttr = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ModuleDbglAttr_t));
        if (!gp_stSclModDbgParams->pstModuleDbgAttr)
        {
            DBG_ERR(417, "SCL alloc module Debug install fail \n");
            return MI_ERR_SCL_NOMEM;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_MODPARAM_ReleaseModuleDbg(void)
{
    MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr;
    MI_U32 i;
    MI_U32 j;

    if (gp_stSclModDbgParams && gp_stSclModDbgParams->pstModuleDbgAttr)
    {
        for (i = 0; i < MI_SCL_HWSCL_MAX_NUM; i++)
        {
            pstHWSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[i];
            for (j = 0; j < 2; j++)
            {
                if (pstHWSclDbgAttr->apHvspFilePath[j])
                {
                    CamOsMemRelease(pstHWSclDbgAttr->apHvspFilePath[j]);
                    pstHWSclDbgAttr->apHvspFilePath[j] = NULL;
                }
            }
        }
        CamOsMemRelease(gp_stSclModDbgParams->pstModuleDbgAttr);
        gp_stSclModDbgParams->pstModuleDbgAttr = NULL;
    }

    return MI_SUCCESS;
}

#endif
