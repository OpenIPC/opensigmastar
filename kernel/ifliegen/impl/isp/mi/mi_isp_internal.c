extern MI_ISP_IMPL_ModuleRes_t g_stIspModRes;

MI_S32 mi_isp_GetInfoString(MI_U32 dev, MI_U32 chn, MI_U32 frameNum, MI_U32 poc, MI_U32 bitrate, MI_U32 br1s, MI_U32 ttff, MI_U8 *str)
{
    return DRV_ISP_GetInfoString(dev, chn, frameNum, poc, bitrate, br1s, ttff, (char *)str);
}

MI_S32 mi_isp_RegisterLdcFuncCB(MI_U32 u8DevId, mi_isp_CBFuncType_e eFuncType, void *pfnCBFunction)
{
    MI_ISP_IMPL_ModuleRes_t *pstModuleRes = pfnCBFunction;

    DBG_ENTER(35, "dev %d, eFuncType %d, pfnCBFunction %px\n", u8DevId, eFuncType, pstModuleRes);
    if (u8DevId != 0)
    {
        DBG_ERR(41, "devId %d, no support \n", u8DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    switch (eFuncType)
    {
        case E_MI_ISP_CBFUNC_LDCRESET:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcRest = (MI_ISP_LDC_RESET)pstModuleRes;
            break;
        case E_MI_ISP_CBFUNC_LDCPREPARE:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcPrepare = (MI_ISP_LDC_PREPARE)pstModuleRes;
            break;
        case E_MI_ISP_CBFUNC_LDCPROCESS:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcProcess = (MI_ISP_LDC_PROCESS)pstModuleRes;
            break;
        case E_MI_ISP_CBFUNC_LDCBARRIER:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcBarrier = (MI_ISP_LDC_BARRIER)pstModuleRes;
            break;
        case E_MI_ISP_CBFUNC_LDCNOTIFYFD:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcNotifyFD = (MI_ISP_LDC_NOTIFY_FRAME_DONE)pstModuleRes;
            break;
        case E_MI_ISP_CBFUNC_LDCSTITCHBARRIER:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcStitchBarrier = (MI_ISP_LDC_BARRIER)pstModuleRes;
            break;
        default:
            DBG_ERR(67, "CBFnucType %d Invalid\n", eFuncType);
            return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    DBG_EXIT_OK(71, "\n");
    return 0;
}

MI_S32 mi_isp_UnRegisterLdcFuncCB(MI_U32 u8DevId, mi_isp_CBFuncType_e eFuncType)
{

    DBG_ENTER(82, "dev %d, eFuncType %d\n", u8DevId, eFuncType);
    if (u8DevId != 0)
    {
        DBG_ERR(88, "devId %d, no support \n", u8DevId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    switch (eFuncType)
    {
        case E_MI_ISP_CBFUNC_LDCRESET:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcRest = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCPREPARE:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcPrepare = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCPROCESS:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcProcess = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCBARRIER:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcBarrier = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCNOTIFYFD:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcNotifyFD = NULL;
            break;
        case E_MI_ISP_CBFUNC_LDCSTITCHBARRIER:
            g_stIspModRes.stLdcFuncCB[0].pfnLdcStitchBarrier = NULL;
            break;
        default:
            DBG_ERR(114, "CBFnucType %d Invalid\n", eFuncType);
            return MI_ERR_ISP_ILLEGAL_PARAM;
    }
    DBG_EXIT_OK(119, "\n");
    return 0;
}

MI_ISP_InternalApi_t g_miIspInternalApi = {.mi_isp_RegisterLdcFuncCB = mi_isp_RegisterLdcFuncCB, .mi_isp_UnRegisterLdcFuncCB = mi_isp_UnRegisterLdcFuncCB, .mi_isp_GetInfoString = mi_isp_GetInfoString};
