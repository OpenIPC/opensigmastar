#ifdef MI_ISP_IMPL_C

static MI_S32 s32BufLayout = -1;
static MI_U32 g_u32SnrSwitchType = 0;

module_param(s32BufLayout, int, 0644);
module_param(g_u32SnrSwitchType, uint, 0644);

MI_S32 MI_ISP_MODPARAM_Init(void)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuAttr = &g_stIspModRes;
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = NULL;
    MI_U32 u32DevId = 0, u32PortId = 0;

    pstModuAttr->pstModuleDbgAttr = CamOsMemAlloc(sizeof(MI_ISP_IMPL_ModuleDbglAttr_t));
    pstModuleDbgAttr = pstModuAttr->pstModuleDbgAttr;
    memset(pstModuleDbgAttr, 0, sizeof(MI_ISP_IMPL_ModuleDbglAttr_t));
    pstModuleDbgAttr->bSeg1Hdrout = FALSE;
    pstModuleDbgAttr->u32DefaultDropNum = 10;
    pstModuleDbgAttr->s32ForceOverlap = -1;
    pstModuleDbgAttr->s32RotExtraBuf = -1;
    pstModuleDbgAttr->s32BufLayout = s32BufLayout;
    pstModuleDbgAttr->u32SnrSwitchType = g_u32SnrSwitchType;

    for (u32DevId = 0; u32DevId < MI_ISP_MAX_DEVICE_NUM; u32DevId++)
    {
        MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[u32DevId];

        pstDevDbgAttr->bPassUseCmdq[0] = TRUE;
        pstDevDbgAttr->u32threadPriority = 98;
        pstDevDbgAttr->u32ChnMaxNumber = MI_ISP_MAX_CHN_NUM;
    }

    for (u32PortId = 0; u32PortId < E_MI_ISP_OUTPUTPOR_MAXNUM; u32PortId++)
    {
        MI_ISP_IMPL_HWOutPortDbgAttr_t *pstHWOutPortDbgAttr = &pstModuleDbgAttr->stHWOutPortDbgAttr[u32PortId];

        pstHWOutPortDbgAttr->bCrcCheck = FALSE;
    }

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
