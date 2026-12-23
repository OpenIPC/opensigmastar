#ifdef MI_SCL_IMPL_C

MI_S32 MI_SCL_MODPARAM_Init(void)
{
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = NULL;
    MI_U32 u32Devid = 0, u32HWSclid = 0;

    pstModuAttr->pstModuleDbgAttr = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ModuleDbglAttr_t));
    pstModuleDbgAttr = pstModuAttr->pstModuleDbgAttr;
    memset(pstModuleDbgAttr, 0, sizeof(MI_SCL_IMPL_ModuleDbglAttr_t));
    pstModuleDbgAttr->bEnableMultiRing = (pstModuAttr->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6C);

    for (u32Devid = 0; u32Devid < MI_SCL_DEV_MAX_NUM; u32Devid++)
    {
        MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[u32Devid];

        pstDevDbgAttr->u16CpuMaskAffinity = 0;
        pstDevDbgAttr->u32threadPriority = 98;
        pstDevDbgAttr->bUseHwReset = FALSE;
        pstDevDbgAttr->u32CMDQ_SIZE = 0x16400;
        pstDevDbgAttr->bUseCmdq = TRUE;
        pstDevDbgAttr->eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE;
        pstDevDbgAttr->u32Dbglev = 0;
        pstDevDbgAttr->u32IrqMode = 0;
        pstDevDbgAttr->u32ChnDbgLv[0] = 0xffffffff;
        pstDevDbgAttr->u32ChnDbgLv[1] = 0;
    }

    for (u32HWSclid = 0; u32HWSclid < MI_SCL_HWSCL_MAX_NUM; u32HWSclid++)
    {
        MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr = &pstModuleDbgAttr->stHWSclDbgAttr[u32HWSclid];

        pstHWSclDbgAttr->bCrcCheck = FALSE;
        pstHWSclDbgAttr->bEnableTileMode = FALSE;
        pstHWSclDbgAttr->eMhalFilterType = E_MHAL_VPE_SCL_FILTER_AUTO;
        pstHWSclDbgAttr->stByteWriteInstall.u8Enable = 0xff;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_MODPARAM_ModuleDbgDeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;

    if (pstModuAttr->pstModuleDbgAttr)
    {
        CamOsMemRelease(pstModuAttr->pstModuleDbgAttr);
        pstModuAttr->pstModuleDbgAttr = NULL;
    }

    return s32Ret;
}

#endif
