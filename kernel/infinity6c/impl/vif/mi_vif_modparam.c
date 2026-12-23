#ifdef MI_VIF_IMPL_C

MI_S32 MI_VIF_MODPARAM_Init(void)
{
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = NULL;
    MI_VIF_IMPL_GroupCtlAttr_t  *pstGroupCtlAttr  = NULL;
    MI_VIF_IMPL_DevCtlAttr_t    *pstDevCtlAttr    = NULL;
    MI_VIF_IMPL_PortCtlAttr_t   *pstPortCtlAttr   = NULL;
    MI_U32                       u32GroupId, u32DevId, u32PortId;

    g_pstVifModRes->pstModuleCtlAttr = (MI_VIF_IMPL_ModuleCtlAttr_t *)CamOsMemAlloc(sizeof(MI_VIF_IMPL_ModuleCtlAttr_t));
    pstModuleCtlAttr                 = g_pstVifModRes->pstModuleCtlAttr;
    memset(pstModuleCtlAttr, 0, sizeof(MI_VIF_IMPL_ModuleCtlAttr_t));

    pstModuleCtlAttr->bSupportIrq       = TRUE;
    pstModuleCtlAttr->bUseReset         = TRUE;
    pstModuleCtlAttr->u32threadPriority = 98;
    pstModuleCtlAttr->bUseCurrentWrite  = TRUE;
    pstModuleCtlAttr->b5MCaseOccupy     = TRUE;

    for (u32GroupId = 0; u32GroupId < MI_VIF_MAX_GROUP_NUM; u32GroupId++)
    {
        pstGroupCtlAttr = &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId];
        memset(&pstGroupCtlAttr->stOrigVifPatGen, 0, sizeof(MHal_VifPatGenCfg_t));

        for (u32DevId = 0; u32DevId < MI_VIF_MAX_DEV_PER_GROUP; u32DevId++)
        {
            pstDevCtlAttr                     = &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId].stDevCtlAttr[u32DevId];
            pstDevCtlAttr->u32DevDebugLevel   = 0;
            pstDevCtlAttr->u8DevNeedUsePipeId = MI_VIF_INVALID_PIPE_ID;

            for (u32PortId = 0; u32PortId < MI_VIF_MAX_PORT_NUM; u32PortId++)
            {
                pstPortCtlAttr =
                    &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId].stDevCtlAttr[u32DevId].stPortCtlAttr[u32PortId];
                pstPortCtlAttr->u8CompressMode  = 0xff;
                pstPortCtlAttr->bCrcEnable      = FALSE;
                pstPortCtlAttr->u8ChangeBufMode = 0;
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_MODPARAM_ModuleCtlDeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (g_pstVifModRes->pstModuleCtlAttr)
    {
        CamOsMemRelease(g_pstVifModRes->pstModuleCtlAttr);
        g_pstVifModRes->pstModuleCtlAttr = NULL;
    }

    return s32Ret;
}

#endif
