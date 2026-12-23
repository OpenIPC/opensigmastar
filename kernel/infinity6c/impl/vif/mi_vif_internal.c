#ifdef MI_VIF_IMPL_C

MI_BOOL mi_vif_InputMask(MI_U32 u32VifDevId, MI_BOOL bMask)
{
    MI_BOOL bRet = FALSE;

    bRet = (MHal_VIF_InputMask(u32VifDevId, bMask) == MHAL_SUCCESS) ? TRUE : FALSE;

    return bRet;
}

MI_BOOL mi_vif_SetUnmaskFlag(MI_U32 u32VifDevId)
{
    MI_BOOL                 bRet          = TRUE;
    MI_VIF_GROUP            groupId       = u32VifDevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = u32VifDevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = &pstGroupRes->stDevRes[devIdPerGroup];

    pstDevRes->bNeedVifUnmask = TRUE;

    return bRet;
}

MI_BOOL mi_vif_GetInputMask(MI_U32 u32VifDevId, MI_BOOL *pbMask)
{
    MI_BOOL bRet = FALSE;

    bRet = (MHal_VIF_GetInputMask(u32VifDevId, pbMask) == MHAL_SUCCESS) ? TRUE : FALSE;

    return bRet;
}

MI_S32 mi_vif_SwitchSnr(MI_VIF_SNRPad_e ePadId, MI_U32 u32BindDevId, MI_SYS_PixelFormat_e eSensorPixFormat, MI_SYS_WindowSize_t stSensorRes)
{
    MI_VIF_GROUP            groupId       = u32BindDevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = u32BindDevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t  *pstPortRes    = &pstDevRes->stPortRes[0];
    MHal_VIF_DEV            vifDev        = 0;

    if (ePadId == E_MI_VIF_SNRPAD_ID_0)
    {
        vifDev = 0;
    }
    else if (ePadId == E_MI_VIF_SNRPAD_ID_2)
    {
        vifDev = 4;
    }
    else
    {
        DBG_ERR(82, "PAD %d no support \n");
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        while (CamOsAtomicRead(&pstPortRes->stAtomTask) > 0)
        {
            CamOsUsSleep(10);
        }
        MI_VIF_IMPL_LockDev(pstDevRes);
    }

    if (MHal_VIF_InputMask(pstDevRes->u32FifoBindDevId, TRUE) != MHAL_SUCCESS)
    {
        DBG_ERR(98, "dev %d mask fail \n", pstDevRes->u32FifoBindDevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (Mhal_VIF_DevSelectAFifo(vifDev, pstDevRes->eFifoId, pstDevRes->stFifoInfo.u32Merged) != MHAL_SUCCESS)
    {
        DBG_ERR(106, "DEV %d select fifo %d merge %d fail \n", vifDev, pstDevRes->eFifoId, pstDevRes->stFifoInfo.u32Merged);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes->u32FifoBindDevId = vifDev;

    if (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && stSensorRes.u16Width != 0 && stSensorRes.u16Height != 0)
    {
        pstPortRes->stOrgOutputPortAttr.stDestSize.u16Width  = stSensorRes.u16Width;
        pstPortRes->stOrgOutputPortAttr.stDestSize.u16Height = stSensorRes.u16Height;
        pstPortRes->stOrgOutputPortAttr.ePixFormat           = eSensorPixFormat;
    }

    pstDevRes->bNeedVifUnmask = TRUE;

    if (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        MI_VIF_IMPL_UnLockDev(pstDevRes);
    }

    return TRUE;
}

MI_S32 mi_vif_GetSwitchSnrId(MI_U32 u32BindDevId, MI_VIF_SNRPad_e *pePadId)
{
    MI_VIF_GROUP            groupId       = u32BindDevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = u32BindDevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = &pstGroupRes->stDevRes[devIdPerGroup];

    if (pstDevRes->u32FifoBindDevId == 0)
    {
        *pePadId = E_MI_VIF_SNRPAD_ID_0;
    }
    else if (pstDevRes->u32FifoBindDevId == 4)
    {
        *pePadId = E_MI_VIF_SNRPAD_ID_2;
    }
    else
    {
        DBG_ERR(151, "PAD %d no support \n");
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    return TRUE;
}

#endif
