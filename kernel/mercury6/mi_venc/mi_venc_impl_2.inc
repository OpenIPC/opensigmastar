static MS_S32 _MI_VENC_IMPL_MiSysFree(MHAL_VENC_INST_HANDLE hInst, MS_PHYADDR phyAddr)
{
    MI_VENC_DevId_e eDevId = E_MI_VENC_DEV_ID_H26x;
    MI_S32 s32ChnId;

    s32ChnId = _MI_VENC_IMPL_FindChnByInstHandle(eDevId, hInst);
    return mi_sys_PrivateDevChnHeapFree(_stModRes.astDevRes[eDevId].hMiDev, s32ChnId, phyAddr);
}

static void *_MI_VENC_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static inline void _MI_VENC_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_VENC_BUG_ON(10067, NULL == pVirtAddr);
    mi_sys_UnVmap(pVirtAddr);
}

static inline MS_S32 _MI_VENC_IMPL_MiSysVFlushInvCache(void *pVirtAddr, MI_U32 u32Size)
{
    MI_VENC_BUG_ON(10073, NULL == pVirtAddr);
    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static MS_S32 _MI_VENC_IMPL_MiSysGetModuleMMaHeapName(MS_U8 *pu8MmaHeapName, MS_U32 u32BufferSize, MHAL_VENC_HEAP_TYPE_e eHeapType, MI_U32 u32MmaSize)
{
    MS_S32 ret;
    MI_VENC_DevRes_t *pstDevRes = &_stModRes.astDevRes[E_MI_VENC_DEV_ID_H26x];

    ret = mi_sys_GetModuleMMaHeapName(pstDevRes->hMiDev, pu8MmaHeapName, u32BufferSize, u32MmaSize);
    return ret;
}

static MS_S32 _MI_VENC_IMPL_MiSysSetMiuProtectMMa(MS_U8 *pu8MmaHeapName, MS_U32 *pu32ProtectId, MS_U32 u32ClientIdNum, MS_BOOL bEnable)
{
    return mi_sys_setMiuProtectMMa(pu8MmaHeapName, pu32ProtectId, u32ClientIdNum, bEnable);
}

MI_S32 _MI_VENC_OnConfigSramBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId, MI_BOOL *pbNeedSram, MI_U32 *pu32SramSize, MI_BOOL *pUsePreDevBuf)
{
    MI_VENC_DevRes_t *pstDevRes = &_stModRes.astDevRes[u32DevId];

    *pbNeedSram = pstDevRes->stSramCfgInfo.bNeedSram;
    *pu32SramSize = pstDevRes->stSramCfgInfo.u32SramSize;
    *pUsePreDevBuf = pstDevRes->stSramCfgInfo.bUsePreDevBuf;
    return MI_SUCCESS;
}

MI_BOOL _MI_VENC_AllowPreemptionSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId)
{
    MI_VENC_DevRes_t *pstDevRes = &_stModRes.astDevRes[u32DevId];

    return pstDevRes->stSramCfgInfo.bAllowPreemptionSram;
}

static MI_S32 _MI_VENC_CreateMiDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType)
{
    extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
    extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);
    MI_S32 s32Ret = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;
    MI_VENC_DevRes_t *pstDevRes = &_stModRes.astDevRes[u32DevId];
    MI_VENC_DevPassRes_t *pstDevPassRes = &pstDevRes->stDevPassRes;
    MI_BOOL bMmuMma = FALSE;
    MI_U32 u32MaxTask;

    pstDevRes->u32DevId = u32DevId;
    pstDevRes->aeMiDevType[eDevType] = eDevType;
    pstDevRes->apstDrv[eDevType] = astMHalDevConfig[eDevType].pstDrv;

    memset(&pstDevRes->astDevSupport[eDevType], 0, sizeof(MHAL_VCODEC_DevSupport_t));
    pstDevRes->astDevSupport[eDevType].stVerCtl.u32Size = sizeof(MHAL_VCODEC_DevSupport_t);
    pstDevRes->astDevSupport[eDevType].stVerCtl.u32Version = 1;
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_DEV_SUPPORT, &pstDevRes->astDevSupport[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10134, "Unable to get device support. s32Ret=%d\n", s32Ret);
        return s32Ret;
    }
    if (!pstDevRes->astDevSupport[eDevType].bDevSupport)
    {
        MI_COMMON_Print("dev type %d unsupported\n", eDevType);
        return s32Ret;
    }

    if (pstDevRes->bInit)
    {
        DBG_WRN(10146, "mi device:%u has been inited\n", pstDevRes->u32DevId);
        return s32Ret;
    }

    pstDevPassRes->u8PassId = 0;
    pstDevPassRes->stDevPassOpsInfo.OnPreProcessInputTask = _MI_VENC_OnPreProcessInputTask;
    pstDevPassRes->stDevPassOpsInfo.EnqueueInputTask = _MI_VENC_EnqueueInputTask;
    pstDevPassRes->stDevPassOpsInfo.BarrierInputTask = _MI_VENC_BarrierInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckInputTaskStatus = _MI_VENC_CheckInputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueInputTask = _MI_VENC_DequeueInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckOutputTaskStatus = _MI_VENC_CheckOutputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueOutputTask = _MI_VENC_DequeueOutputTask;
    pstDevPassRes->stDevPassOpsInfo.OnGetInputPortBindCapability = _MI_VENC_OnGetInputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnGetOutputPortBindCapability = _MI_VENC_OnGetOutputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.NeedIndividualWorkThread = _MI_VENC_NeedIndividualWorkThread;
    pstDevPassRes->stDevPassOpsInfo.OnBindInputPort = _MI_VENC_OnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPortPost = _MI_VENC_OnUnBindInputPortPost;
    pstDevPassRes->stDevPassOpsInfo.OnBindOutputPort = _MI_VENC_OnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindOutputPort = _MI_VENC_OnUnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnInputPortFrcChanged = _MI_VENC_OnInputPortFrcChanged;
    pstDevPassRes->stDevPassOpsInfo.RejectCmdq = _MI_VENC_RejectCmdq;

    if (u32DevId == E_MI_VENC_DEV_ID_H26x)
        u32MaxTask = max_h26x_task;
    else
        u32MaxTask = max_jpe_task;
    if (u32MaxTask < 1 || u32MaxTask > 4)
    {
        DBG_WRN(10177, "module param max_xxx_task:(%d) should be [1,%d], set to 1 as default\n", u32MaxTask, 4);
        u32MaxTask = 1;
    }

    memset(&pstDevRes->astExtraCaps[eDevType], 0, sizeof(MHAL_VENC_EXTRA_CAPABILITY_t));
    pstDevRes->astExtraCaps[eDevType].stVerCtl.u32Size = sizeof(MHAL_VENC_EXTRA_CAPABILITY_t);
    pstDevRes->astExtraCaps[eDevType].stVerCtl.u32Version = 2;
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_EXTRA_CAPABILITY, &pstDevRes->astExtraCaps[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10187, "Unable to get extra capabilities. s32Ret=%d\n", s32Ret);
        return s32Ret;
    }

    if (!pstDevRes->astExtraCaps[eDevType].bParallelChannelInqueue)
    {
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count =
            min(u32MaxTask, (MI_U32)pstDevRes->astExtraCaps[eDevType].u8MaxCountPerChn);
    }
    else if (pstDevRes->u32DevId == E_MI_VENC_DEV_ID_JPEG)
    {
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count =
            min(min(u32MaxTask, (MI_U32)pstDevRes->astExtraCaps[eDevType].u8MaxCountPerChn) * 18, (MI_U32)4);
    }
    else
    {
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = u32MaxTask;
    }
    pstDevPassRes->stDevPassOpsInfo.u16InputTaskTimeoutMS = (u32DevId == E_MI_VENC_DEV_ID_JPEG) ? 100 : 1000;
    pstDevPassRes->pstDevRes = pstDevRes;

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_VENC;
    stModInfo.u32DevId = u32DevId;
    stModInfo.u32DevChnNum = 34;
    stModInfo.u32DevPassNum = 1;
    stModInfo.u32DevInputPortNum = 1;
    stModInfo.u32ThreadPriority = thread_priority;
    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma && u32DevId == E_MI_VENC_DEV_ID_JPEG)
        stModInfo.bEnableMmu = TRUE;
    memcpy(&stModInfo.astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));
    stModInfo.astModuleDevOps.onConfigSramBuf = _MI_VENC_OnConfigSramBuf;
    stModInfo.astModuleDevOps.AllowPreemptionSram = _MI_VENC_AllowPreemptionSram;

    stModuleProcfsOps.OnDumpDevAttr = _MI_VENC_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_VENC_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_VENC_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_VENC_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_VENC_OnHelp;

    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(10247, "Fail to register dev[%d].", u32DevId);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    pstDevRes->u32MaxChnNum = 18;
    pstDevRes->u8MaxTaskCnt = pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count;
    CamOsAtomicSet(&pstDevRes->stAtomTaskCnt, 0);
    CamOsAtomicSet(&pstDevRes->stAtomImiEnable, 0);
    mi_venc_InitSw(&pstDevRes->stFps, 30, 0, _MI_VENC_ReportDevFps, pstDevRes);
    mi_venc_InitSw(&pstDevRes->stUtil, 50, 0, _MI_VENC_ReportDevUtil, pstDevRes);
    CamOsTsemInit(&pstDevRes->semLock, 1);
    CamOsConditionInit(&pstDevRes->MITimeoutWaitqueue);
    CAM_OS_INIT_LIST_HEAD(&pstDevRes->list_head_task_info_of_device);
    pstDevRes->bInit = TRUE;
    pstDevRes->bStart = TRUE;

    return s32Ret;
}

static MI_S32 _MI_VENC_CreateMhalDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = &_stModRes.astDevRes[u32DevId];
    MHAL_VCODEC_ISR_CB_t stIsrCB;
    MHAL_VCODEC_RESET_CB_t stResetCB;
    MHAL_VENC_DEV_HANDLE hHalDev = NULL;

    if (!pstDevRes->astDevSupport[eDevType].bDevSupport)
        return MI_SUCCESS;

    if (!pstDevRes->bInit)
    {
        DBG_INFO(10285, "mi device:%u has not been inited\n", u32DevId);
        return MI_ERR_VENC_NOT_CONFIG;
    }

    memset(&pstDevRes->astAlign[eDevType], 0, sizeof(MHAL_VENC_ResolutionAlign_t));
    pstDevRes->astAlign[eDevType].stVerCtl.u32Size = sizeof(MHAL_VENC_ResolutionAlign_t);
    pstDevRes->astAlign[eDevType].stVerCtl.u32Version = 2;
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_RESOLUTION_ALIGN, &pstDevRes->astAlign[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10293, "Unable to config alignment.\n");
        return MI_ERR_VENC_NOT_CONFIG;
    }

    memset(&pstDevRes->astSpec[eDevType], 0, sizeof(MHAL_VENC_ResolutionSpec_t));
    pstDevRes->astSpec[eDevType].stVerCtl.u32Size = sizeof(MHAL_VENC_ResolutionSpec_t);
    pstDevRes->astSpec[eDevType].stVerCtl.u32Version = 1;
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_HW_RESOLUTION_SPEC, &pstDevRes->astSpec[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10301, "Unable to config Spec.\n");
        return MI_ERR_VENC_NOT_CONFIG;
    }

    if (_MI_VENC_GetMaxAlignWidth(pstDevRes->u32DevMaxWidth, eDevType) < pstDevRes->astSpec[eDevType].u32MinWidth
        || _MI_VENC_GetMaxAlignHeight(pstDevRes->u32DevMaxHeight, eDevType) < pstDevRes->astSpec[eDevType].u32MinHeight)
    {
        DBG_ERR(10316, "max_width:%u or max_height:%u is lower than device min_width:%u or min_height:%u\n",
                _MI_VENC_GetMaxAlignWidth(pstDevRes->u32DevMaxWidth, eDevType), _MI_VENC_GetMaxAlignHeight(pstDevRes->u32DevMaxHeight, eDevType),
                pstDevRes->astSpec[eDevType].u32MinWidth, pstDevRes->astSpec[eDevType].u32MinHeight);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (_MI_VENC_GetMaxAlignWidth(pstDevRes->u32DevMaxWidth, eDevType) > pstDevRes->astSpec[eDevType].u32MaxWidth
        || _MI_VENC_GetMaxAlignWidth(pstDevRes->u32DevMaxWidth, eDevType) * _MI_VENC_GetMaxAlignHeight(pstDevRes->u32DevMaxHeight, eDevType)
               > pstDevRes->astSpec[eDevType].u32MaxPixel)
    {
        DBG_ERR(10326, "max_width:%u x max_height:%u is higer than max_pixel:%u\n",
                _MI_VENC_GetMaxAlignWidth(pstDevRes->u32DevMaxWidth, eDevType), _MI_VENC_GetMaxAlignHeight(pstDevRes->u32DevMaxHeight, eDevType),
                pstDevRes->astSpec[eDevType].u32MaxPixel);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I2M && u32DevId == E_MI_VENC_DEV_ID_H26x)
    {
        MHAL_VENC_MMA_CB_t stMmaCB;
        MHAL_VENC_Resoluton_t stMHalResolution;

        stMmaCB.AllocMma = _MI_VENC_IMPL_MiSysAlloc;
        stMmaCB.FreeMma = _MI_VENC_IMPL_MiSysFree;
        stMmaCB.Map = _MI_VENC_IMPL_MiSysMap;
        stMmaCB.Unmap = _MI_VENC_IMPL_MiSysUnMap;
        stMmaCB.Flush = _MI_VENC_IMPL_MiSysVFlushInvCache;
        stMmaCB.GetMMaHeapName = _MI_VENC_IMPL_MiSysGetModuleMMaHeapName;
        stMmaCB.SetMiuProtectMMa = _MI_VENC_IMPL_MiSysSetMiuProtectMMa;
        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_MMA_CB, &stMmaCB);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10347, "Unable to config memory callback.\n");
            return MI_ERR_VENC_NOT_CONFIG;
        }

        memset(&stMHalResolution, 0, sizeof(MHAL_VENC_Resoluton_t));
        stMHalResolution.stVerCtl.u32Size = sizeof(MHAL_VENC_Resoluton_t);
        stMHalResolution.stVerCtl.u32Version = 1;
        stMHalResolution.u32Width = _MI_VENC_GetMaxAlignWidth(pstDevRes->u32DevMaxWidth, eDevType);
        stMHalResolution.u32Height = _MI_VENC_GetMaxAlignHeight(pstDevRes->u32DevMaxHeight, eDevType);
        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_MAX_ENCODE_RESOLUTION, &stMHalResolution);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10358, "Unable to set max resolution\n");
            return MI_ERR_VENC_NOT_CONFIG;
        }

        s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_SET_FW_PATH, fw_path);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10365, "Unable to set fw path\n");
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    s32Ret = MHAL_VENC_CreateDevice(pstDevRes, eDevType, &hHalDev);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10373, "Invalid DEVID %d. Unable to Create Device :%X\n", eDevType, s32Ret);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    pstDevRes->ahHalDev[eDevType] = hHalDev;

    if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_I6B0)
    {
        if (eDevType == E_MI_VENC_DEV_H264 || eDevType == E_MI_VENC_DEV_H265)
        {
            MHAL_VENC_ParamInt_t stSramCfg;

            memset(&stSramCfg, 0, sizeof(MHAL_VENC_ParamInt_t));
            stSramCfg.stVerCtl.u32Size = sizeof(MHAL_VENC_ParamInt_t);
            stSramCfg.stVerCtl.u32Version = 1;
            s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_DEV_MAX_SRAM_SIZE, &stSramCfg);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(10386, "Unable to get sram size :%X\n", s32Ret);
                return s32Ret;
            }
            pstDevRes->stSramCfgInfo.bNeedSram = TRUE;
            pstDevRes->stSramCfgInfo.bUsePreDevBuf = FALSE;
            pstDevRes->stSramCfgInfo.bAllowPreemptionSram = FALSE;
            pstDevRes->stSramCfgInfo.u32SramSize = stSramCfg.u32Val;
        }
        else
        {
            pstDevRes->stSramCfgInfo.bNeedSram = FALSE;
            pstDevRes->stSramCfgInfo.bUsePreDevBuf = TRUE;
            pstDevRes->stSramCfgInfo.bAllowPreemptionSram = FALSE;
            pstDevRes->stSramCfgInfo.u32SramSize = 0;
        }
    }

    memset(&pstDevRes->astExtraCaps[eDevType], 0, sizeof(MHAL_VENC_EXTRA_CAPABILITY_t));
    pstDevRes->astExtraCaps[eDevType].stVerCtl.u32Size = sizeof(MHAL_VENC_EXTRA_CAPABILITY_t);
    pstDevRes->astExtraCaps[eDevType].stVerCtl.u32Version = 2;
    s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_EXTRA_CAPABILITY, &pstDevRes->astExtraCaps[eDevType]);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(10407, "Unable to get extra capabilities.\n");
        goto EXIT;
    }

    if (eDevType != E_MI_VENC_DEV_JPEG)
    {
        memset(&pstDevRes->astSWSpec[eDevType], 0, sizeof(MHAL_VENC_DEV_SW_SPEC_t));
        pstDevRes->astSWSpec[eDevType].stVerCtl.u32Size = sizeof(MHAL_VENC_DEV_SW_SPEC_t);
        pstDevRes->astSWSpec[eDevType].stVerCtl.u32Version = 1;
        s32Ret = MHAL_VENC_GetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_DEV_SW_SPEC, &pstDevRes->astSWSpec[eDevType]);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10417, "Unable to get Software Spec.\n");
            goto EXIT;
        }

        if ((eDevType == E_MI_VENC_DEV_H264 || eDevType == E_MI_VENC_DEV_H265) && _eCurrChipIdx > E_MI_SYS_CHIP_IDX_I6B0)
        {
            stIsrCB.stVerCtl.u32Size = sizeof(MHAL_VCODEC_ISR_CB_t);
            stIsrCB.stVerCtl.u32Version = 1;
            stIsrCB.IsrCB = _VENC_VCodec_ISR;
            s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_ISR_CB, &stIsrCB);
            if (s32Ret != MI_SUCCESS)
                return MI_ERR_VENC_NOT_CONFIG;

            stResetCB.stVerCtl.u32Size = sizeof(MHAL_VCODEC_RESET_CB_t);
            stResetCB.stVerCtl.u32Version = 1;
            stResetCB.ResetCB = _MI_VENC_ResetCB;
            s32Ret = MHAL_VENC_SetDevConfig(pstDevRes, eDevType, E_MHAL_VENC_RESET_CB, &stResetCB);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(10438, "Unable to set reset callback.\n");
                goto EXIT;
            }
        }
    }

    if (_eCurrChipIdx < E_MI_SYS_CHIP_IDX_M6 || eDevType == E_MI_VENC_DEV_JPEG)
        _MI_VENC_RequestIrq(pstDevRes, eDevType);

    return MI_SUCCESS;

EXIT:
    if (pstDevRes->ahHalDev[eDevType])
    {
        s32Ret = MHAL_VENC_DestroyDevice(pstDevRes, eDevType);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(10456, "Unable to destroy device type:%d %X\n", eDevType, s32Ret);
        pstDevRes->ahHalDev[eDevType] = NULL;
    }
    return MI_ERR_VENC_NOT_CONFIG;
}

static MI_BOOL _MI_VENC_HasDevice(MI_U32 u32DevId)
{
    int i;

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        if (_stDevArray[_eCurrChipIdx].dev[i].u32DevId == u32DevId)
            return TRUE;
    }

    return FALSE;
}

static inline MI_S32 _MI_VENC_CreateDevice(MI_U32 u32DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    int i;

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        if (_stDevArray[_eCurrChipIdx].dev[i].u32DevId != u32DevId)
            continue;
        MI_COMMON_Print("Create mi dev%u\n", _stDevArray[_eCurrChipIdx].dev[i].u32DevId);
        s32Ret = _MI_VENC_CreateMiDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId, _stDevArray[_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10480, "Unable to Create mi dev%u\n", _stDevArray[_eCurrChipIdx].dev[i].u32DevId);
            goto EXIT;
        }
    }

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        if (_stDevArray[_eCurrChipIdx].dev[i].u32DevId != u32DevId)
            continue;
        MI_COMMON_Print("Create mhal dev%u\n", _stDevArray[_eCurrChipIdx].dev[i].eDev);
        s32Ret = _MI_VENC_CreateMhalDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId, _stDevArray[_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10494, "Unable to Create mhal dev%u\n", _stDevArray[_eCurrChipIdx].dev[i].eDev);
            goto EXIT;
        }
    }

    return MI_SUCCESS;

EXIT:
    _MI_VENC_DestroyDevice(u32DevId);
    return MI_ERR_VENC_NOT_CONFIG;
}

static inline void _MI_VENC_IMPL_InitModRes(void)
{
    memset(&_stModRes, 0, sizeof(MI_VENC_ModRes_t));
    CamOsTsemInit(&_stModRes.semLock, 1);
    CamOsSpinInit(&_stRingPoolPollLock);
}

void MI_VENC_IMPL_Insmod(void)
{
    _MI_VENC_IMPL_InitModRes();
}

void MI_VENC_IMPL_Init(void)
{
    MI_U32 i;
    char *chipName;
    MI_BOOL bFoundChip = FALSE;

    mi_sys_RecodeTimeStamp(10524, "MI_VENC_IMPL_Init");
    CamOsTsemDown(&_stModRes.semLock);
    if (_stModRes.u32InitCnt++)
    {
        DBG_INFO(10528, "Already Initialized:%u\n", _stModRes.u32InitCnt);
        goto EXIT;
    }

    chipName = mi_sys_GetPlatformName();
    for (i = 0; i < E_MI_SYS_CHIP_IDX_P3; i++)
    {
        if (!strncasecmp(_stDevArray[i].szName, chipName, max(strlen(_stDevArray[i].szName), strlen(chipName))))
        {
            _eCurrChipIdx = i;
            bFoundChip = TRUE;
            break;
        }
    }
    if (!bFoundChip)
        DBG_ERR(10547, "This platform is not support, %s\n", chipName);

EXIT:
    CamOsTsemUp(&_stModRes.semLock);
}

static inline MI_S32 _MI_VENC_StopMiDevice(MI_U32 u32DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = &_stModRes.astDevRes[u32DevId];
    int i;
    int retry = 5;
    MI_BOOL bAllClear;

    if (!pstDevRes->bStart)
        return MI_SUCCESS;

    while (--retry)
    {
        bAllClear = TRUE;
        for (i = 0; i < pstDevRes->u32MaxChnNum; i++)
        {
            MI_VENC_ChnRes_t *pstChnRes = pstDevRes->pastChnRes[i];
            MI_U32 u32ChnId;

            if (!pstChnRes)
                continue;
            u32ChnId = pstChnRes->u32ChnId;
            DBG_INFO(10583, "pstChnRes:0x%p i:%u chn:%u\n", pstChnRes, i, u32ChnId);
            if (pstChnRes->bStart)
            {
                DBG_WRN(10587, "chn%u is still running!\n", u32ChnId);
                s32Ret = _MI_VENC_StopRecvPic(u32DevId, u32ChnId, TRUE);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(10591, "Unable to stop chn%u\n", u32ChnId);
                    bAllClear = FALSE;
                }
            }
            if (pstChnRes->bCreate)
            {
                DBG_WRN(10598, "chn%u is still created!\n", u32ChnId);
                s32Ret = MI_VENC_IMPL_DestroyChn(u32DevId, u32ChnId);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(10602, "Unable to destroy chu%u\n", u32ChnId);
                    bAllClear = FALSE;
                }
            }
        }
        if (bAllClear)
            break;
        DBG_ERR(10613, "Sleep 1000\n");
        CamOsMsSleep(1000);
    }
    pstDevRes->bStart = FALSE;

    return s32Ret;
}

static inline MI_S32 _MI_VENC_DestroyMiDevice(MI_U32 u32DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = &_stModRes.astDevRes[u32DevId];

    if (pstDevRes->bInit)
    {
        CamOsTsemDeinit(&pstDevRes->semLock);
        s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10639, "mi_sys_UnRegisterDev dev:%u err:0x%x\n", u32DevId, s32Ret);
            return s32Ret;
        }
    }
    pstDevRes->bInit = FALSE;

    return s32Ret;
}

static inline MI_S32 _MI_VENC_DestroyMhalDevice(MI_U32 u32DevId, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = &_stModRes.astDevRes[u32DevId];

    if (pstDevRes->au32IrqNum[eDevType] && pstDevRes->au32IrqNum[eDevType] != 10000)
    {
        MI_VENC_FreeIrq(pstDevRes->au32IrqNum[eDevType], &pstDevRes->aeMiDevType[eDevType]);
        pstDevRes->au32IrqNum[eDevType] = 0;
        pstDevRes->u8RequestIrqCnt--;
    }

    if (pstDevRes->ahHalDev[eDevType])
    {
        s32Ret = MHAL_VENC_DestroyDevice(pstDevRes, eDevType);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(10668, "Unable to destroy device type:%d err:0x%x\n", eDevType, s32Ret);
        pstDevRes->ahHalDev[eDevType] = NULL;
    }

    return s32Ret;
}

static MI_S32 _MI_VENC_DestroyDevice(MI_U32 u32DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 i;

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        if (_stDevArray[_eCurrChipIdx].dev[i].u32DevId != u32DevId)
            continue;
        s32Ret = _MI_VENC_StopMiDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10690, "Unable to stop mi dev%u\n", _stDevArray[_eCurrChipIdx].dev[i].u32DevId);
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        if (_stDevArray[_eCurrChipIdx].dev[i].u32DevId != u32DevId)
            continue;
        s32Ret = _MI_VENC_DestroyMhalDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId, _stDevArray[_eCurrChipIdx].dev[i].eDev);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10703, "Unable to destroy mhal dev%u\n", _stDevArray[_eCurrChipIdx].dev[i].eDev);
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    for (i = 0; i < 3; i++)
    {
        if (_stDevArray[_eCurrChipIdx].dev[i].eDev == E_MI_VENC_DEV_MAX)
            break;
        if (_stDevArray[_eCurrChipIdx].dev[i].u32DevId != u32DevId)
            continue;
        s32Ret = _MI_VENC_DestroyMiDevice(_stDevArray[_eCurrChipIdx].dev[i].u32DevId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10716, "Unable to destroy mi dev%u\n", _stDevArray[_eCurrChipIdx].dev[i].u32DevId);
            return MI_ERR_VENC_NOT_CONFIG;
        }
    }

    return MI_SUCCESS;
}

void MI_VENC_IMPL_DeInit(void)
{
    MI_U32 i;

    DBG_ENTER(10727, "\n");
    CamOsTsemDown(&_stModRes.semLock);
    _stModRes.u32InitCnt--;
    if (_stModRes.u32InitCnt)
    {
        DBG_WRN(10732, "have another bin connect MI_VENC not Deinit:%u\n", _stModRes.u32InitCnt);
        CamOsTsemUp(&_stModRes.semLock);
        return;
    }

    _stModRes.bQuit = TRUE;
    MI_VENC_IMPL_DeInitDev(MI_VENC_DEV_ANY);
    _stModRes.bQuit = FALSE;

    for (i = 0; i < VENC_ALL_CHN_NUM; i++)
        _MI_VENC_FreeChnResHandle(i);

    CamOsTsemUp(&_stModRes.semLock);
    DBG_EXIT(10747, "\n");
}

MS_S32 MHAL_VENC_CreateDevice(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_DEV_HANDLE *phDev)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VENC_CHECK_POINTER(10758, pstDevRes);
    MI_VENC_CHECK_POINTER(10759, phDev);
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(10763, "Unsupported device type:%d\n", eDevType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (pstDevRes->apstDrv[eDevType]->CreateDevice)
        s32Ret = pstDevRes->apstDrv[eDevType]->CreateDevice(astMHalDevConfig[eDevType].u8CoreId, phDev);

    return s32Ret;
}

MS_S32 MHAL_VENC_DestroyDevice(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(10796, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(10800, pstDevRes);
    MI_VENC_CHECK_POINTER(10801, pstDevRes->apstDrv[eDevType]);

    if (pstDevRes->apstDrv[eDevType]->DestroyDevice)
        s32Ret = pstDevRes->apstDrv[eDevType]->DestroyDevice(pstDevRes->ahHalDev[eDevType]);

    pstDevRes->aeMiDevType[eDevType] = E_MI_VENC_DEV_MAX;
    pstDevRes->ahHalDev[eDevType] = NULL;
    pstDevRes->apstDrv[eDevType] = NULL;

    return s32Ret;
}

MS_S32 MHAL_VENC_SetDevConfig(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(10833, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(10837, pstDevRes);
    MI_VENC_CHECK_POINTER(10838, pstDevRes->apstDrv[eDevType]);
    MI_VENC_CHECK_POINTER(10839, pstParam);

    if (pstDevRes->apstDrv[eDevType]->SetDevConfig)
        s32Ret = pstDevRes->apstDrv[eDevType]->SetDevConfig(pstDevRes->ahHalDev[eDevType], eIdx, pstParam);

    return s32Ret;
}

MS_S32 MHAL_VENC_GetDevConfig(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_IDX eIdx, MHAL_VENC_Param_t *pstParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(10856, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(10860, pstDevRes);
    MI_VENC_CHECK_POINTER(10861, pstDevRes->apstDrv[eDevType]);
    MI_VENC_CHECK_POINTER(10862, pstParam);

    if (pstDevRes->apstDrv[eDevType]->GetDevConfig)
        s32Ret = pstDevRes->apstDrv[eDevType]->GetDevConfig(pstDevRes->ahHalDev[eDevType], eIdx, pstParam);

    return s32Ret;
}

MS_S32 MHAL_VENC_CreateInstance(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_INST_HANDLE *phInst)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MHAL_VENC_DEV_HANDLE hDev;

    MI_VENC_CHECK_POINTER(10878, pstDevRes);
    MI_VENC_CHECK_POINTER(10879, phInst);
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(10883, "invalid DevType:%d\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (*phInst)
    {
        DBG_ERR(10889, "MHAL driver channel has already initialized.\n");
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstDrv = pstDevRes->apstDrv[eDevType];
    hDev = pstDevRes->ahHalDev[eDevType];
    MI_VENC_CHECK_POINTER(10896, pstDrv);
    MI_VENC_CHECK_POINTER(10897, hDev);

    if (pstDrv->CreateInstance)
    {
        s32Ret = pstDrv->CreateInstance(hDev, phInst);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(10904, "CreateInstance err:0x%x\n", s32Ret);
            return s32Ret;
        }
    }
    if (!*phInst)
    {
        DBG_ERR(10911, "No Instance Ptr\n");
        return MI_ERR_VENC_NULL_PTR;
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_DestroyInstance(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    MI_VENC_CHECK_POINTER(10924, pstChnRes);
    MI_VENC_CHECK_POINTER(10925, pstChnRes->pstDevRes);
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(10931, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(10935, pstChnRes->pstDevRes->apstDrv[eDevType]);
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstChnRes->hInst && pstDrv->DestroyInstance)
    {
        s32Ret = pstDrv->DestroyInstance(pstChnRes->hInst);
        pstChnRes->hInst = NULL;
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_QueryBufSize(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_InternalBuf_t *pstSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    MI_VENC_CHECK_POINTER(10959, pstChnRes);
    MI_VENC_CHECK_POINTER(10960, pstChnRes->pstDevRes);
    MI_VENC_CHECK_POINTER(10961, pstSize);
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(10967, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(10971, pstChnRes->pstDevRes->apstDrv[eDevType]);
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->QueryBufSize)
        s32Ret = pstDrv->QueryBufSize(pstChnRes->hInst, pstSize);

    return s32Ret;
}

MS_S32 MHAL_VENC_SetParam(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    MI_VENC_CHECK_POINTER(10989, pstChnRes);
    MI_VENC_CHECK_POINTER(10990, pstChnRes->pstDevRes);
    MI_VENC_CHECK_POINTER(10991, pstParam);
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(10997, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(11001, pstChnRes->pstDevRes->apstDrv[eDevType]);
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->SetParam)
        s32Ret = pstDrv->SetParam(pstChnRes->hInst, eType, pstParam);

    return s32Ret;
}

MS_S32 MHAL_VENC_GetParam(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    MI_VENC_CHECK_POINTER(11019, pstChnRes);
    MI_VENC_CHECK_POINTER(11020, pstChnRes->pstDevRes);
    MI_VENC_CHECK_POINTER(11021, pstParam);
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11027, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(11031, pstChnRes->pstDevRes->apstDrv[eDevType]);
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->SetParam)
        s32Ret = pstDrv->GetParam(pstChnRes->hInst, eType, pstParam);

    return s32Ret;
}

MS_S32 MHAL_VENC_GetEngStatus(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_EncStatus_t *pstEncStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;

    MI_VENC_CHECK_POINTER(11048, pstDevRes);
    MI_VENC_CHECK_POINTER(11049, pstEncStatus);
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11053, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(11057, pstDevRes->apstDrv[eDevType]);
    pstDrv = pstDevRes->apstDrv[eDevType];

    if (pstDrv->GetEngStatus)
        s32Ret = pstDrv->GetEngStatus(pstDevRes->ahHalDev[eDevType], pstEncStatus);

    return s32Ret;
}

MS_S32 MHAL_VENC_CheckInstanceStatus(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_InstanceStatus_e *penStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    MI_VENC_CHECK_POINTER(11075, pstChnRes);
    MI_VENC_CHECK_POINTER(11076, pstChnRes->pstDevRes);
    MI_VENC_CHECK_POINTER(11077, penStatus);
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11083, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(11087, pstChnRes->pstDevRes->apstDrv[eDevType]);
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->CheckInstanceStatus)
    {
        s32Ret = pstDrv->CheckInstanceStatus(pstChnRes->hInst, penStatus);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(11094, "err:0x%x\n", s32Ret);
            return s32Ret;
        }
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_EncodeCancel(MI_VENC_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    MI_VENC_CHECK_POINTER(11106, pstChnRes);
    MI_VENC_CHECK_POINTER(11107, pstChnRes->pstDevRes);
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11113, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(11117, pstChnRes->pstDevRes->apstDrv[eDevType]);
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeCancel)
        s32Ret = pstDrv->EncodeCancel(pstChnRes->hInst);

    return s32Ret;
}

MS_S32 MHAL_VENC_EncodeOneFrame(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_InOutBuf_t *pInOutBuf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    MI_VENC_CHECK_POINTER(11135, pstChnRes);
    MI_VENC_CHECK_POINTER(11136, pstChnRes->pstDevRes);
    MI_VENC_CHECK_POINTER(11137, pInOutBuf);
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11143, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(11147, pstChnRes->pstDevRes->apstDrv[eDevType]);
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeOneFrame)
    {
        s32Ret = pstDrv->EncodeOneFrame(pstChnRes->hInst, pInOutBuf);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(11154, "err:0x%x\n", s32Ret);
            return s32Ret;
        }
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_EncodeAddOutBuff(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType, MHAL_VENC_AddOutBuf_t *pstAddOutBuf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;

    MI_VENC_CHECK_POINTER(11165, pstDevRes);
    MI_VENC_CHECK_POINTER(11166, pstAddOutBuf);
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11170, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(11174, pstDevRes->apstDrv[eDevType]);
    pstDrv = pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeAddOutBuff)
        s32Ret = pstDrv->EncodeAddOutBuff(pstDevRes->ahHalDev[eDevType], pstAddOutBuf);

    return s32Ret;
}

MS_S32 MHAL_VENC_BarrierOneFrame(MI_VENC_ChnRes_t *pstChnRes, void *pCmdQ)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    MI_VENC_CHECK_POINTER(11193, pstChnRes);
    MI_VENC_CHECK_POINTER(11194, pstChnRes->pstDevRes);
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11200, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(11204, pstChnRes->pstDevRes->apstDrv[eDevType]);
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->BarrierOneFrame)
    {
        s32Ret = pstDrv->BarrierOneFrame(pstChnRes->hInst);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(11211, "err:0x%x\n", s32Ret);
            return s32Ret;
        }
    }

    return s32Ret;
}

MS_S32 MHAL_VENC_IsrProc(MI_VENC_DevRes_t *pstDevRes, MI_VENC_Dev_e eDevType)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_BOOL bStart;

    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11225, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(11229, pstDevRes);
    MI_VENC_CHECK_POINTER(11230, pstDevRes->apstDrv[eDevType]);
    pstDrv = pstDevRes->apstDrv[eDevType];

    if (pstDrv->IsrProc)
    {
        s32Ret = pstDrv->IsrProc(pstDevRes->ahHalDev[eDevType]);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(11237, "err:0x%x\n", s32Ret);
    }

    bStart = mi_venc_RecSwEnd(&pstDevRes->stUtil, 0, 0);
    if (!bStart)
        mi_venc_RecSwStart(&pstDevRes->stUtil, 0);

    return s32Ret;
}

MS_S32 MHAL_VENC_EncDone(MI_VENC_ChnRes_t *pstChnRes, MHAL_VENC_EncResult_t *pstEncRet)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_Drv_t *pstDrv;
    MI_VENC_Dev_e eDevType;

    MI_VENC_CHECK_POINTER(11256, pstChnRes);
    MI_VENC_CHECK_POINTER(11257, pstChnRes->pstDevRes);
    MI_VENC_CHECK_POINTER(11258, pstEncRet);
    eDevType = pstChnRes->eDevType;
    if (eDevType >= E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11264, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    MI_VENC_CHECK_POINTER(11268, pstChnRes->pstDevRes->apstDrv[eDevType]);
    pstDrv = pstChnRes->pstDevRes->apstDrv[eDevType];

    if (pstDrv->EncodeDone)
    {
        s32Ret = pstDrv->EncodeDone(pstChnRes->hInst, pstEncRet);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(11275, "err:0x%x\n", s32Ret);
    }

    mi_venc_RecSwEnd(&pstChnRes->pstDevRes->stUtil, 1, 0);
    mi_venc_RecSwStart(&pstChnRes->stFps1s, 0);
    mi_venc_RecSwEnd(&pstChnRes->stFps1s, 0, pstEncRet->u32OutputBufUsed);
    mi_venc_RecSwStart(&pstChnRes->stFps10s, 0);
    mi_venc_RecSwEnd(&pstChnRes->stFps10s, 0, pstEncRet->u32OutputBufUsed);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = NULL;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32DevId = 0;
    MI_VENC_Dev_e eDevType;
    MI_S32 u32DevChn;
    MI_U32 u32MaxTask;
    MI_U32 i;

    if (!pstAttr)
    {
        DBG_ERR(11297, "%s is null pointer\n", "pstAttr");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(11298, "chn%u eType:%u eRcMode:%u\n", VeChn, pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode);

    eDevType = _MI_VENC_MappingModType(pstAttr->stVeAttr.eType);
    if (eDevType == E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(11303, "Dev type:%u error\n", eDevType);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(11307, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    _MI_VENC_GetDevIdByCodecType(eDevType, &u32DevId);
    if (VeDev != u32DevId)
    {
        for (i = 0; i < VENC_DEV_GROUP_NUM; i++)
        {
            pstChnRes = _MI_VENC_GetChnByIndex(i * VENC_MAX_CHN_NUM + VeChn);
            if (pstChnRes && pstChnRes->bCreate)
            {
                DBG_WRN(4517, "chn%u is already created.\n", VeChn);
                return MI_ERR_VENC_EXIST;
            }
        }
    }

    if (!_stModRes.astDevRes[u32DevId].bInitDev)
    {
        MI_VENC_InitParam_t stInitParam = {0};

        s32Ret = MI_VENC_IMPL_InitDev(u32DevId, &stInitParam);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(11318, "Init Dev err:0x%x\n", s32Ret);
            return s32Ret;
        }
    }

    pstChnRes = _MI_VENC_AllocChnResHandle(u32DevId, VeChn);
    if (!pstChnRes)
        return MI_ERR_VENC_EXIST;

    _MI_VENC_VerifyFps(pstAttr);

    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
        case E_MI_VENC_MODTYPE_H265E:
            u32DevId = _MI_VENC_ChooseIP(pstChnRes, VeChn, pstAttr);
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            _MI_VENC_GetDevIdByCodecType(E_MI_VENC_DEV_JPEG, &u32DevId);
            break;
        default:
            DBG_ERR(11339, "Unsupported mod type %d\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (u32DevId >= E_MI_VENC_DEV_ID_MAX)
    {
        DBG_ERR(11345, "Unsupported dev id %d\n", u32DevId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstDevRes = &_stModRes.astDevRes[u32DevId];

    s32Ret = _MI_VENC_ValidateResolution(pstAttr, pstDevRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11354, "Currently H.264/H.265 W and H must be multiples of 32\n");
        return s32Ret;
    }

    for (u32DevChn = 0; u32DevChn < pstDevRes->u32MaxChnNum; u32DevChn++)
    {
        if (!pstDevRes->pastChnRes[u32DevChn])
        {
            pstDevRes->pastChnRes[u32DevChn] = pstChnRes;
            break;
        }
    }
    if (u32DevChn == pstDevRes->u32MaxChnNum)
    {
        DBG_ERR(11370, "dev:%d already has too much %d channel\n", u32DevId, pstDevRes->u32MaxChnNum);
        return MI_ERR_VENC_UNEXIST;
    }

    s32Ret = MHAL_VENC_CreateInstance(pstDevRes, eDevType, &pstChnRes->hInst);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11377, "CreateInstance failed for chn%d\n", VeChn);
        goto exit;
    }

    memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    pstChnRes->pstDevRes = pstDevRes;
    pstChnRes->eInputFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    pstChnRes->eDevType = eDevType;

    if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        pstChnRes->u32BufSize = pstAttr->stVeAttr.stAttrH265e.u32BufSize;
        pstChnRes->stCtx.bByFrame = pstAttr->stVeAttr.stAttrH265e.bByFrame;
        pstChnRes->stCtx.pu32W = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicWidth;
        pstChnRes->stCtx.pu32H = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicHeight;
        pstChnRes->stCtx.pu32MaxW = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32MaxPicWidth;
        pstChnRes->stCtx.pu32MaxH = &pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32MaxPicHeight;
    }
    else if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        pstChnRes->u32BufSize = pstAttr->stVeAttr.stAttrJpeg.u32BufSize;
        pstChnRes->stCtx.bByFrame = pstAttr->stVeAttr.stAttrJpeg.bByFrame;
        pstChnRes->stCtx.pu32W = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth;
        pstChnRes->stCtx.pu32H = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight;
        pstChnRes->stCtx.pu32MaxW = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicWidth;
        pstChnRes->stCtx.pu32MaxH = &pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32MaxPicHeight;
    }
    else
    {
        pstChnRes->u32BufSize = pstAttr->stVeAttr.stAttrH264e.u32BufSize;
        pstChnRes->stCtx.bByFrame = pstAttr->stVeAttr.stAttrH264e.bByFrame;
        pstChnRes->stCtx.pu32W = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
        pstChnRes->stCtx.pu32H = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
        pstChnRes->stCtx.pu32MaxW = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32MaxPicWidth;
        pstChnRes->stCtx.pu32MaxH = &pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32MaxPicHeight;
    }

    DBG_DEBUG(11417,
              "chn%u u32BufSize:0x%x bByFrame:%u u32PicWidth:%u u32PicHeight:%u u32MaxPicWidth:%u u32MaxPicHeight:%u\n",
              pstChnRes->u32ChnId, pstChnRes->u32BufSize, pstChnRes->stCtx.bByFrame, *pstChnRes->stCtx.pu32W,
              *pstChnRes->stCtx.pu32H, *pstChnRes->stCtx.pu32MaxW, *pstChnRes->stCtx.pu32MaxH);

    s32Ret = _MI_VENC_ConfigVeAttr(pstChnRes, &pstChnRes->stChnAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11427, "chn%d failed to config attr, err:0x%x\n", VeChn, s32Ret);
        goto exit;
    }

    if (!pstChnRes->stCtx.bByFrame
        && (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
            || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E))
    {
        _MI_VENC_EnableSliceIrq(pstChnRes);
    }

    pstDevRes->u32MbRate += pstChnRes->u32MbRate;
    pstChnRes->u32UpdateAttrCnt = 1;
    pstChnRes->u32ChnId = VeChn;
    pstChnRes->u64SeqNum = 0;
    pstChnRes->bAllocBuffer = TRUE;

    pstChnRes->u32RingBufTotalCount = 0;
    pstChnRes->u32RingBufUnreadCount = 0;
    pstChnRes->hRingPoolHandle = NULL;

    pstChnRes->pu8UserData = NULL;
    pstChnRes->pu8VatData = NULL;

    pstChnRes->bSetConfig = FALSE;
    pstChnRes->bSetRcParam = FALSE;

    pstChnRes->u32MaxStrmCnt = 3;
    CamOsAtomicSet(&pstChnRes->StreamRefCnt, 0);

    pstChnRes->u32Gradient = 0;

    memset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
    mi_venc_InitSw(&pstChnRes->stFps1s, 0, 997000, _MI_VENC_ReportChnFps, (void *)pstChnRes);
    mi_venc_InitSw(&pstChnRes->stFps10s, 0, 9995000, _MI_VENC_ReportChnFps, (void *)pstChnRes);

    CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_head_record_buf_full);

    u32MaxTask = (pstDevRes->u32DevId == E_MI_VENC_DEV_ID_H26x) ? max_h26x_task : max_jpe_task;
    if (u32MaxTask < 1 || u32MaxTask > MI_VENC_MAX_TASK_PER_CHN)
    {
        DBG_WRN(11468, "module param max_xxx_task:(%d) should be [1,%d], set to 1 as default\n", u32MaxTask,
                MI_VENC_MAX_TASK_PER_CHN);
        u32MaxTask = 1;
    }

    pstChnRes->u8MaxTaskCnt = (u32MaxTask < pstDevRes->astExtraCaps[eDevType].u8MaxCountPerChn)
                                  ? u32MaxTask
                                  : pstDevRes->astExtraCaps[eDevType].u8MaxCountPerChn;

    pstChnRes->pstTaskInfoPool = CamOsMemAlloc(sizeof(MI_VENC_TaskInfo_t) * pstChnRes->u8MaxTaskCnt);
    if (!pstChnRes->pstTaskInfoPool)
    {
        pstDevRes->u32MbRate -= pstChnRes->u32MbRate;
        s32Ret = MI_ERR_VENC_NOMEM;
        goto exit;
    }
    memset(pstChnRes->pstTaskInfoPool, 0, sizeof(MI_VENC_TaskInfo_t) * pstChnRes->u8MaxTaskCnt);
    _MI_VENC_EncodeTimeInit(pstChnRes);
    _MI_VENC_RingPoolAllocMinBufferInit(pstChnRes);
    _MI_VENC_RingPoolAllocIFrameMinBufferInit(pstChnRes);
    CAM_OS_INIT_LIST_HEAD(&pstChnRes->list_head_task_info);
    CamOsAtomicSet(&pstChnRes->stAtomTaskCnt, 0);

    _MI_VENC_InitStatTimeIntvl(&pstChnRes->stDbgFsChnInfo.stInputStatTimeIntvl);
    _MI_VENC_InitStatTimeIntvl(&pstChnRes->stDbgFsChnInfo.stOutputStatTimeIntvl);
    _MI_VENC_InitFlowStatTimeIntvl(pstChnRes);

    pstChnRes->bCreate = TRUE;

    DBG_EXIT(11487, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;

exit:
    s32Ret = MHAL_VENC_DestroyInstance(pstChnRes);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(11492, "Unable to destroy instance err:0x%x\n", s32Ret);

    pstDevRes->pastChnRes[u32DevChn] = NULL;
    DBG_ERR(11495, "[NG] Create Encode chn:%d err:0x%x\n", VeChn, s32Ret);
    return MI_ERR_VENC_NOTREADY;
}

MI_S32 MI_VENC_IMPL_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32TryCnt = 100;

    DBG_ENTER(11505, "chn%u\n", VeChn);

    do
    {
        s32Ret = _MI_VENC_StopRecvPic(VeDev, VeChn, TRUE);
        if (s32Ret == MI_ERR_VENC_BUSY)
        {
            CamOsMsSleep(10);
            continue;
        }
        break;
    } while (u32TryCnt-- > 0);

    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11519, "chn%d unable to stop err:0x%x\n", VeChn, s32Ret);
        return s32Ret;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes)
        goto exit;

    CamOsTsemDown(&pstChnRes->semLock);

    if (pstChnRes->pstDevRes)
    {
        int i;

        pstChnRes->pstDevRes->u32MbRate -= pstChnRes->u32MbRate;
        for (i = 0; i < ARRAY_SIZE(pstChnRes->pstDevRes->pastChnRes); i++)
        {
            if (pstChnRes->pstDevRes->pastChnRes[i] == pstChnRes)
            {
                pstChnRes->pstDevRes->pastChnRes[i] = NULL;
                break;
            }
        }
        if (i == ARRAY_SIZE(pstChnRes->pstDevRes->pastChnRes))
            DBG_ERR(11545, "Unable to find chn%d to be destroyed\n", VeChn);
    }

    s32Ret = MHAL_VENC_DestroyInstance(pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11552, "Unable to destroy chn%d instance err:0x%x\n", VeChn, s32Ret);
        goto exit_unlock;
    }

    if (pstChnRes->pu8UserData)
        CamOsMemRelease(pstChnRes->pu8UserData);
    pstChnRes->u32UserDataLen = 0;
    pstChnRes->bSetVui = FALSE;
    _MI_VENC_ReleaseRingChn(pstChnRes);
    _MI_VENC_ReleaseBind(pstChnRes);
    if (pstChnRes->pu8VatData)
        CamOsMemRelease(pstChnRes->pu8VatData);

    _MI_VENC_FreeCustMap(pstChnRes);
    _MI_VENC_EncodeTimeDeinit(pstChnRes);
    _MI_VENC_RingPoolAllocMinBufferDeinit(pstChnRes);
    _MI_VENC_RingPoolAllocIFrameMinBufferDeinit(pstChnRes);
    CamOsMemRelease(pstChnRes->pstTaskInfoPool);
    _MI_VENC_FreeChnMemory(pstChnRes);
    _MI_VENC_FreeRingPool(pstChnRes);
    _MI_VENC_ResetChnRes(pstChnRes);

    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(11573, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;

exit:
    DBG_ERR(11577, "Unable to stop chn%u err:0x%x\n", VeChn, s32Ret);
    return MI_ERR_VENC_CHN_NOT_STOPPED;

exit_unlock:
    DBG_ERR(11581, "Unable to stop chn%u err:0x%x\n", VeChn, s32Ret);
    CamOsTsemUp(&pstChnRes->semLock);
    return MI_ERR_VENC_CHN_NOT_STOPPED;
}

MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(11591, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(11592, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11598, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart)
    {
        DBG_ERR(11606, "chn%d is started, please stop firstly\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_UNDEFINED;
        goto exit;
    }

    _MI_VENC_ReleaseRingPoolRecords(pstChnRes);

    if (pstChnRes->htmpRingPoolHandle)
    {
        MI_SYS_RingPool_Record_t stRingPoolRecord;
        MI_S32 s32RingPoolRet;

        while (1)
        {
            s32RingPoolRet = mi_sys_RingPool_GetHeadRecordTimeout(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId,
                                                                  &stRingPoolRecord, TRUE, 0);
            if (s32RingPoolRet != MI_SUCCESS)
                break;
            mi_sys_RingPool_ReleaseHeadRecord(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE);
        }
        MI_VENC_BUG_ON(11623, mi_sys_RingPool_Destroy(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                      _MI_VENC_DetachRingPool(&pstChnRes->htmpRingPoolHandle)));
        pstChnRes->bNextFreehtmpRingPoolHandle = FALSE;
    }

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(11631, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret;

    DBG_ENTER(11639, "chn%u\n", VeChn);
    s32Ret = MI_VENC_IMPL_StartRecvPicEx(VeDev, VeChn, NULL);
    DBG_EXIT(11643, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

static MI_S32 _MI_VENC_EnablePorts(MI_VENC_ChnRes_t *pstChnRes, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->hMiDev)
    {
        s32Ret = mi_sys_EnableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_WRN(11871, "chn%u unable enable input port err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
        }
        else
        {
            s32Ret = mi_sys_EnableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
            if (s32Ret != MI_SUCCESS)
                DBG_WRN(11886, "chn%u unable enable output err:0x%x", pstChnRes->u32ChnId, s32Ret);
        }

        if (s32Ret != MI_SUCCESS)
            DBG_WRN(11890, "Unable to enable ports for chn%d %X\n", VeChn, s32Ret);
        else
            DBG_INFO(11892, "ports enabled chn%d\n", VeChn);
    }
    pstChnRes->bPortsOff = s32Ret != MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_FlushCacheCfg_t stFlushCacheCfg_t;
    MI_U32 i;
    MI_BOOL bAllocTruely = FALSE;

    DBG_ENTER(11655, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(11657, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11662, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (pstChnRes->bStart == TRUE)
    {
        DBG_WRN(11668, "chn%d is already started.\n", VeChn);
        if (!pstChnRes->bPortsOff)
            return MI_SUCCESS;

        if (pstChnRes->pstDevRes)
            CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
        CamOsTsemDown(&pstChnRes->semLock);
        if (pstChnRes->bStart && pstChnRes->bPortsOff)
            s32Ret = _MI_VENC_EnablePorts(pstChnRes, VeChn);
        CamOsTsemUp(&pstChnRes->semLock);
        if (pstChnRes->pstDevRes)
            CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
        return s32Ret;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_STOP_TO_START);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_START);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START);

    if (pstChnRes->pstDevRes)
        CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
    CamOsTsemDown(&pstChnRes->semLock);

    if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->bMITimeout == TRUE)
    {
        CamOsTsemUp(&pstChnRes->semLock);
        if (pstChnRes->pstDevRes)
            CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
        CamOsConditionTimedWait(&pstChnRes->pstDevRes->MITimeoutWaitqueue, pstChnRes->pstDevRes->bMITimeout == FALSE,
                                10000);
        if (pstChnRes->pstDevRes)
            CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
        CamOsTsemDown(&pstChnRes->semLock);

        if (pstChnRes->pstDevRes->bMITimeout == TRUE)
            DBG_ERR(11692, "chn%u wait event timeout\n", pstChnRes->u32ChnId);
    }

    if (pstChnRes->bAllocBuffer == TRUE)
    {
        s32Ret = _MI_VENC_SetMhalMaxResolution(pstChnRes, &pstChnRes->stChnAttr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(11701, "chn%u _MI_VENC_SetMhalMaxResolution err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
            goto exit;
        }

        _MI_VENC_SetRefMemRingMode(pstChnRes, use_ring_ref);

        s32Ret = _MI_VENC_AllocBuf(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(11710, "chn%u _MI_VENC_AllocBuf err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
            goto exit;
        }

        s32Ret = _MI_VENC_CreateRingPool(pstChnRes);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(11717, "chn%u _MI_VENC_CreateRingPool err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
            goto free_mem;
        }

        s32Ret = _MI_VENC_ConfigInstance(pstChnRes, &pstChnRes->stChnAttr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(11724, "chn%u _MI_VENC_ConfigInstance err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
            goto free_ringpool;
        }

        if (h264_height_16x && pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            MHAL_VENC_ParamCustomer_t stParamCustom;

            MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamCustomer_t, stParamCustom, 1);
            stParamCustom.eCustomerCmd = E_MHAL_VENC_CUSTOMER_HEADER_FORCE_16;
            stParamCustom.bHeaderForce16Align = TRUE;
            MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_CUSTOMER_CMD, &stParamCustom);
        }

        pstChnRes->bAllocBuffer = FALSE;
        bAllocTruely = TRUE;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_FlushCacheCfg_t, stFlushCacheCfg_t, 1);
    stFlushCacheCfg_t.pFlushCacheCb = mi_sys_VFlushInvCache;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FLUSH_FUNC, &stFlushCacheCfg_t);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11746, "chn%u E_MHAL_VENC_FLUSH_FUNC, err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
        goto fail;
    }

    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E
        && ((pstChnRes->bBind && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
            || _MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
            || _MI_VENC_IsInputHwAutoSyncMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)))
    {
        MHAL_VENC_InPutMode_t input_mode;
        MI_U32 u32PicHDivideRingH;

        if (!_MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)
            && !_MI_VENC_IsInputHwAutoSyncMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
        {
            DBG_ERR(11773, "Please call MI_VENC_SetInputSourceConfig to set input source for chn%u\n",
                    pstChnRes->u32ChnId);
            goto fail;
        }

        if (pstChnRes->bBind && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            if (!pstChnRes->u32RingLineCnt)
            {
                DBG_ERR(11786, "chn%u ring height is zero\n", pstChnRes->u32ChnId);
                goto fail;
            }

            u32PicHDivideRingH = *pstChnRes->stCtx.pu32H / pstChnRes->u32RingLineCnt;
            DBG_INFO(11795, "InputSrcBufferMode:%u PicH:%u RingH:%u PicHDivideRingH:%u\n",
                     pstChnRes->stInputSourceConfig.eInputSrcBufferMode, *pstChnRes->stCtx.pu32H,
                     pstChnRes->u32RingLineCnt, u32PicHDivideRingH);
            if (!_MI_VENC_CoherenceCheckRingMode(u32PicHDivideRingH, pstChnRes->stInputSourceConfig.eInputSrcBufferMode))
                goto fail;
        }

        if (pstChnRes->stInputSourceConfig.eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_HW_AUTO_SYNC
            && _eCurrChipIdx == E_MI_SYS_CHIP_IDX_M6)
        {
            MHAL_VENC_InPutMode_t input_mode;

            MHAL_VENC_INIT_PARAM(MHAL_VENC_InPutMode_t, input_mode, 1);
            input_mode.eInputMode = E_MHAL_VENC_INPUT_RING;
            input_mode.eBufMode = E_MHAL_VENC_RING_BUFFER_AUTO;
            DBG_INFO(11815, "set emode IS HW AUTO SYNC\n");
            MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_INPUT_MODE, &input_mode);
        }
        else
        {
            MHAL_VENC_INIT_PARAM(MHAL_VENC_InPutMode_t, input_mode, 1);
            input_mode.eInputMode = E_MHAL_VENC_INPUT_RING;
            input_mode.eBufMode = _MI_VENC_MapInputRingModeMi2Mhal(pstChnRes->stInputSourceConfig.eInputSrcBufferMode);
            MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_INPUT_MODE, &input_mode);
        }
    }

    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_ON, &pstChnRes->stVencInternalBuf);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(11830, "chn%u E_MHAL_VENC_IDX_STREAM_ON, err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
        goto fail;
    }

    pstChnRes->bStreamOn = TRUE;
    pstChnRes->u32SmoothCountGop = 0;

    for (i = 0; i < ARRAY_SIZE(pstChnRes->astRoiCfg); i++)
    {
        s32Ret = _MI_VENC_SetRoiCfg(pstChnRes, i);
        if (s32Ret != MI_SUCCESS)
            goto fail;
    }

    if (_eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
    {
        s32Ret = _MI_VENC_ConfigureEarlyTerminate(pstChnRes, TRUE);
        if (s32Ret != MI_SUCCESS)
            goto fail;
    }

    s32Ret = _MI_VENC_EnablePorts(pstChnRes, VeChn);

    if (!pstChnRes->bBind && pstChnRes->stInputSourceConfig.eInputSrcBufferMode == E_MI_VENC_INPUT_MODE_NORMAL_FRMBASE)
    {
        pstChnRes->eBindModId = E_MI_MODULE_ID_MAX;
        pstChnRes->bBind = TRUE;
        pstChnRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        _MI_VENC_SetInputPortBufExtConf(pstChnRes);
    }

    pstChnRes->bStart = TRUE;
    goto exit;

fail:
    if (!bAllocTruely)
        goto exit;
free_ringpool:
    _MI_VENC_FreeRingPool(pstChnRes);
free_mem:
    _MI_VENC_FreeChnMemory(pstChnRes);
    pstChnRes->bAllocBuffer = TRUE;
exit:
    CamOsTsemUp(&pstChnRes->semLock);
    if (pstChnRes->pstDevRes)
        CamOsTsemUp(&pstChnRes->pstDevRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_STOP);

    DBG_EXIT(11927, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

static MI_S32 _MI_VENC_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bIgnoreHeld)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamInt_t stDummy;
    MI_U32 u32CheckTime = 0;
    MI_S32 refCnt;

    DBG_ENTER(11939, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(11941, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(11946, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (pstChnRes->bStart)
    {
        MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_STOP);
        MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_STOP_TO_STOP);
        MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_STOP);
        pstChnRes->bPortsOff = TRUE;

        if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->hMiDev)
        {
            s32Ret = mi_sys_DisableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
            if (s32Ret != MI_SUCCESS)
                DBG_WRN(11962, "Unable disable chn%d err:0x%x\n", VeChn, s32Ret);

            s32Ret = mi_sys_DisableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
            if (s32Ret != MI_SUCCESS)
                DBG_WRN(11965, "Unable disable chn%d input port err:0x%x\n", VeChn, s32Ret);

        check_again:
            while (1)
            {
                mi_sys_ChnBufInfo_t stChnBufInfo;

                s32Ret = mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(11982, "chn%u unable to get ChnBufInfo err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
                    return MI_ERR_VENC_NOTREADY;
                }

                DBG_INFO(11986,
                         "au16InputPortBindConnectBufPendingCnt[%u] au16InputPortBufHoldByDrv[%u] au16InputPortUserBufPendingCnt[%u] StreamRefCnt:%u stAtomTaskCnt:%u bQuit:%u\n",
                         stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0], stChnBufInfo.au16InputPortBufHoldByDrv[0],
                         stChnBufInfo.au16InputPortUserBufPendingCnt[0], CamOsAtomicRead(&pstChnRes->StreamRefCnt),
                         CamOsAtomicRead(&pstChnRes->stAtomTaskCnt), _stModRes.bQuit);

                refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
                if ((bIgnoreHeld || refCnt <= 0)
                    && stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0] + stChnBufInfo.au16InputPortBufHoldByDrv[0]
                               + stChnBufInfo.au16InputPortUserBufPendingCnt[0]
                           == 0
                    && CamOsAtomicRead(&pstChnRes->stAtomTaskCnt) == 0)
                    break;

                if (!_stModRes.bQuit)
                    return MI_ERR_VENC_BUSY;

                u32CheckTime += 100;
                CamOsMsSleep(100);
                if (u32CheckTime >= 1000)
                {
                    DBG_INFO(12007,
                             "au16InputPortBindConnectBufPendingCnt[%u] au16InputPortBufHoldByDrv[%u] au16InputPortUserBufPendingCnt[%u] StreamRefCnt:%u stAtomTaskCnt:%u\n",
                             stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0],
                             stChnBufInfo.au16InputPortBufHoldByDrv[0], stChnBufInfo.au16InputPortUserBufPendingCnt[0],
                             CamOsAtomicRead(&pstChnRes->StreamRefCnt), CamOsAtomicRead(&pstChnRes->stAtomTaskCnt));
                    break;
                }
            }
        }

        if (pstChnRes->pstDevRes)
            CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
        CamOsTsemDown(&pstChnRes->semLock);

        if (CamOsAtomicRead(&pstChnRes->stAtomTaskCnt))
        {
            CamOsTsemUp(&pstChnRes->semLock);
            if (pstChnRes->pstDevRes)
                CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
            goto check_again;
        }

        if (pstChnRes->pstDevRes && pstChnRes->pstDevRes->bMITimeout == TRUE)
        {
            CamOsTsemUp(&pstChnRes->semLock);
            if (pstChnRes->pstDevRes)
                CamOsTsemUp(&pstChnRes->pstDevRes->semLock);
            CamOsConditionTimedWait(&pstChnRes->pstDevRes->MITimeoutWaitqueue,
                                    pstChnRes->pstDevRes->bMITimeout == FALSE, 10000);
            if (pstChnRes->pstDevRes)
                CamOsTsemDown(&pstChnRes->pstDevRes->semLock);
            CamOsTsemDown(&pstChnRes->semLock);

            if (pstChnRes->pstDevRes->bMITimeout == TRUE)
                DBG_ERR(12039, "chn%u wait event timeout\n", pstChnRes->u32ChnId);
        }

        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamInt_t, stDummy, 1);
        s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_IDX_STREAM_OFF, &stDummy);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(12047, "chn%u E_MHAL_VENC_IDX_STREAM_OFF err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
        }
        else
        {
            pstChnRes->bStreamOn = FALSE;
            DBG_INFO(12053, "ports disabled Chn[%d]\n", VeChn);
            _MI_VENC_ReleaseRingChn(pstChnRes);
            pstChnRes->bStart = FALSE;
        }

        CamOsTsemUp(&pstChnRes->semLock);
        if (pstChnRes->pstDevRes)
            CamOsTsemUp(&pstChnRes->pstDevRes->semLock);

        MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_STOP);
        MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_STOP_TO_START);

        DBG_EXIT(12065, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    }

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    return _MI_VENC_StopRecvPic(VeDev, VeChn, FALSE);
}

MI_S32 MI_VENC_IMPL_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    mi_sys_ChnBufInfo_t stChnBufInfo;

    if (!pstStat)
    {
        DBG_ERR(12075, "%s is null pointer\n", "pstStat");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(12076, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12078, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12083, "chn%u is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_QUERY);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_QUERY_TO_QUERY);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_QUERY);

    CamOsTsemDown(&pstChnRes->semLock);

    if (!pstChnRes->hRingPoolHandle)
    {
        DBG_ERR(12097, "chn%u ring pool handle is NULL\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto exit;
    }

    s32Ret = mi_sys_GetChnBufInfo(pstChnRes->pstDevRes->hMiDev, VeChn, 0, &stChnBufInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12105, "chn%u unable to get ChnBufInfo\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto exit;
    }

    if (pstChnRes->hRingPoolHandle)
        mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                           &pstChnRes->u32RingBufUnreadCount);
    if (pstChnRes->htmpRingPoolHandle && !pstChnRes->u32RingBufUnreadCount)
        mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                           &pstChnRes->u32RingBufUnreadCount);
    pstStat->u32LeftStreamFrames = pstChnRes->u32RingBufUnreadCount;

    pstStat->u32LeftPics = stChnBufInfo.au16InputPortBindConnectBufPendingCnt[0]
                           + stChnBufInfo.au16InputPortUserBufPendingCnt[0];

    if (pstChnRes->hRingPoolHandle)
        mi_sys_Ringpool_GetHeadRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE, &pstStat->u32CurPacks);
    if (pstChnRes->htmpRingPoolHandle && !pstStat->u32CurPacks)
        mi_sys_Ringpool_GetHeadRecordTotalNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                              &pstStat->u32CurPacks);

    DBG_LV(pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1, 12127, "chn%u u32CurPacks%u\n", pstChnRes->u32ChnId,
           pstStat->u32CurPacks);
    DBG_INFO(12128, "chn%u u32CurPacks%u\n", pstChnRes->u32ChnId, pstStat->u32CurPacks);

    pstStat->u32LeftRecvPics = 0;
    pstStat->u32LeftEncPics = 0;
    pstStat->u32LeftStreamBytes = pstChnRes->u32LeftStreamBytes;
    pstStat->u32LeftStreamMillisec = pstStat->u32LeftStreamFrames * pstChnRes->stCtx.u32SrcFrmRateDen * 1000
                                     / pstChnRes->stCtx.u32SrcFrmRateNum;
    pstStat->u32FrmRateNum = pstChnRes->stStat1s.u16Fps * 65537 + pstChnRes->stStat1s.u16FpsFrac * 65537 / 100;
    pstStat->u32FrmRateDen = 65537;
    pstStat->u32BitRate = pstChnRes->stStat1s.u32Kbps;
    pstChnRes->u32QueryCnt++;

exit:
    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_QUERY);

    DBG_EXIT(12146,
             "chn%u u32LeftPics:%u u32LeftStreamBytes:%u u32LeftStreamFrames:%u u32LeftStreamMillisec:%u u32CurPacks:%u u32LeftRecvPics:%u u32LeftEncPics:%u u32FrmRateNum:%u u32FrmRateDen:%u u32BitRate:%u s32Ret:0x%x\n",
             VeChn, pstStat->u32LeftPics, pstStat->u32LeftStreamBytes, pstStat->u32LeftStreamFrames,
             pstStat->u32LeftStreamMillisec, pstStat->u32CurPacks, pstStat->u32LeftRecvPics, pstStat->u32LeftEncPics,
             pstStat->u32FrmRateNum, pstStat->u32FrmRateDen, pstStat->u32BitRate, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_VENC_Attr_t stTmpAttr;
    MI_VENC_RcAttr_t stRcAttr;
    MI_U32 u32OriWidth = 0;
    MI_U32 u32OriHeight = 0;

    if (!pstAttr)
    {
        DBG_ERR(12164, "%s is null pointer\n", "pstAttr");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(12165, "chn%u eType:%u eRcMode:%u\n", VeChn, pstAttr->stVeAttr.eType, pstAttr->stRcAttr.eRcMode);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12167, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12172, "chn%u is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    s32Ret = _MI_VENC_ValidateResolution(pstAttr, pstChnRes->pstDevRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12181, "chn%u invalid video resolution\n", pstChnRes->u32ChnId);
        goto exit;
    }

    stTmpAttr = pstAttr->stVeAttr;
    if (memcmp(&stTmpAttr, &pstChnRes->stChnAttr.stVeAttr, sizeof(MI_VENC_Attr_t)))
    {
        switch (pstAttr->stVeAttr.eType)
        {
            case E_MI_VENC_MODTYPE_H264E:
                stTmpAttr.stAttrH264e.u32PicWidth = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth;
                stTmpAttr.stAttrH264e.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight;
                stTmpAttr.stAttrH264e.u32Profile = pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile;
                break;
            case E_MI_VENC_MODTYPE_H265E:
                stTmpAttr.stAttrH265e.u32PicWidth = pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicWidth;
                stTmpAttr.stAttrH265e.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicHeight;
                stTmpAttr.stAttrH265e.u32Profile = pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32Profile;
                break;
            case E_MI_VENC_MODTYPE_JPEGE:
                stTmpAttr.stAttrJpeg.u32PicWidth = pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth;
                stTmpAttr.stAttrJpeg.u32PicHeight = pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight;
                break;
            default:
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                goto exit;
        }

        if (memcmp(&stTmpAttr, &pstChnRes->stChnAttr.stVeAttr, sizeof(MI_VENC_Attr_t)))
        {
            DBG_ERR(12216, "chn%u stVeAttr allows only PicWidth/PicHeight/Profile change\n", pstChnRes->u32ChnId);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }

        pstChnRes->bSetConfig = TRUE;
        pstChnRes->bSetVeAttr = TRUE;
    }
    else
    {
        if (!pstChnRes->bSetConfig)
            pstChnRes->bSetVeAttr = FALSE;
    }

    s32Ret = _MI_VENC_GetResolution(&pstChnRes->stChnAttr, &u32OriWidth, &u32OriHeight);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12237, "chn%u unable to get resolution\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    stRcAttr = pstAttr->stRcAttr;
    if (memcmp(&stRcAttr, &pstChnRes->stChnAttr.stRcAttr, sizeof(MI_VENC_RcAttr_t)))
        pstChnRes->bSetRcAttr = TRUE;

    _MI_VENC_VerifyFps(pstAttr);

    memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    _MI_VENC_ClearRoiAttrIfResChange(u32OriWidth, u32OriHeight, pstChnRes);
    pstChnRes->u32UpdateAttrCnt++;

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(12259, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstAttr)
    {
        DBG_ERR(12268, "%s is null pointer\n", "pstAttr");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(12269, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12271, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12276, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    memcpy(pstAttr, &pstChnRes->stChnAttr, sizeof(MI_VENC_ChnAttr_t));
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(12285, "chn%u eType:%u eRcMode:%u s32Ret:0x%x\n", VeChn, pstAttr->stVeAttr.eType,
             pstAttr->stRcAttr.eRcMode, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstStream)
    {
        DBG_ERR(12294, "%s is null pointer\n", "pstStream");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(12295, "chn%u u32PackCount:%u u32Seq:%u s32MilliSec:%d\n", VeChn, pstStream->u32PackCount,
              pstStream->u32Seq, s32MilliSec);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12297, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12302, "chn%2d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_GET_STREAM);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_GET_STREAM_TO_GET_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_GET_STREAM);

    CamOsTsemDown(&pstChnRes->semLock);

    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            pstStream->stH264Info.u32UpdateAttrCnt = pstChnRes->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            pstStream->stH265Info.u32UpdateAttrCnt = pstChnRes->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            pstStream->stJpegInfo.u32UpdateAttrCnt = pstChnRes->u32UpdateAttrCnt;
            break;
        case E_MI_VENC_MODTYPE_MAX:
            break;
        default:
            DBG_ERR(12340, "chn%u unknown channel module type %d\n", pstChnRes->u32ChnId,
                    pstChnRes->stChnAttr.stVeAttr.eType);
            s32Ret = MI_ERR_VENC_NOT_CONFIG;
            goto exit;
    }

    CamOsAtomicIncReturn(&pstChnRes->StreamRefCnt);
    DBG_LV(pstChnRes->stDbgFsChnInfo.s32DbgLevelGetStream > 1, 12348, "chn%u StreamRefCnt%u\n", pstChnRes->u32ChnId,
           CamOsAtomicRead(&pstChnRes->StreamRefCnt));
    DBG_INFO(12349, "chn%u StreamRefCnt%u\n", pstChnRes->u32ChnId, CamOsAtomicRead(&pstChnRes->StreamRefCnt));

    pstChnRes->u32GetStreamCnt++;

exit:
    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_GET_STREAM);

    DBG_EXIT(12368, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_S32 refCnt;

    if (!pstStream)
    {
        DBG_ERR(12378, "%s is null pointer\n", "pstStream");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(12379, "chn%u u32PackCount:%u u32Seq:%u\n", VeChn, pstStream->u32PackCount, pstStream->u32Seq);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12381, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12387, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_RELEASE_STREAM);
    MI_VENC_FLOW_STAT_AUTO(pstChnRes, E_MI_VENC_FLOW_ID_RELEASE_STREAM_TO_RELEASE_STREAM);
    MI_VENC_FLOW_STAT_START(pstChnRes, E_MI_VENC_FLOW_ID_RELEASE_STREAM);

    CamOsTsemDown(&pstChnRes->semLock);

    refCnt = CamOsAtomicRead(&pstChnRes->StreamRefCnt);
    if (refCnt == 0)
    {
        DBG_WRN(12403, "chn%u pstRingPoolInfo->refCnt:%d\n", pstChnRes->u32ChnId, refCnt);
        s32Ret = MI_ERR_VENC_NOBUF;
        goto exit;
    }

    CamOsAtomicDecReturn(&pstChnRes->StreamRefCnt);

    if (!pstChnRes->bNextFreehtmpRingPoolHandle)
        mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                          &pstChnRes->u32RingBufTotalCount);
    else
        mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                          &pstChnRes->u32RingBufTotalCount);

    if (!pstChnRes->u32RingBufTotalCount && pstChnRes->htmpRingPoolHandle && pstChnRes->bNextFreehtmpRingPoolHandle
        && !pstChnRes->ref_cnt)
    {
        MI_VENC_BUG_ON(12425, mi_sys_RingPool_Destroy(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                      _MI_VENC_DetachRingPool(&pstChnRes->htmpRingPoolHandle)));
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        pstChnRes->bNextFreehtmpRingPoolHandle = FALSE;
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }

    pstChnRes->u32RlsStreamCnt++;

exit:
    CamOsTsemUp(&pstChnRes->semLock);

    MI_VENC_FLOW_STAT_END(pstChnRes, E_MI_VENC_FLOW_ID_RELEASE_STREAM);

    DBG_EXIT(12441, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_InsertUserData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 *pu8Data, MI_U32 u32Len)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pu8Data)
    {
        DBG_ERR(12450, "%s is null pointer\n", "pu8Data");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(12451, "chn%u u32Len:%u\n", VeChn, u32Len);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12453, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    if (u32Len > MI_VENC_MAX_USER_DATA_LEN)
    {
        DBG_ERR(12457, "u32Len:%u > max length:%u\n", u32Len, MI_VENC_MAX_USER_DATA_LEN);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12464, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E
        && pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        DBG_ERR(12473, "chn%u unsupported type:%u\n", pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto exit;
    }

    if (!pstChnRes->pu8UserData)
    {
        pstChnRes->pu8UserData = CamOsMemAlloc(MI_VENC_MAX_USER_DATA_LEN);
        if (!pstChnRes->pu8UserData)
        {
            DBG_ERR(12484, "chn%u kmalloc fail\n", pstChnRes->u32ChnId);
            s32Ret = MI_ERR_VENC_NOBUF;
            goto exit;
        }
    }

    CamOsCopyFromUpperLayer(pstChnRes->pu8UserData, pu8Data, u32Len);
    pstChnRes->u32UserDataLen = u32Len;

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(12498, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(12507, "chn%u u32MaxStrmCnt:%u\n", VeChn, u32MaxStrmCnt);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12509, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12514, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (u32MaxStrmCnt < 2)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    pstChnRes->u32MaxStrmCnt = u32MaxStrmCnt;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(12523, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetMaxStreamCnt(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32MaxStrmCnt)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pu32MaxStrmCnt)
    {
        DBG_ERR(12532, "%s is null pointer\n", "pu32MaxStrmCnt");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(12533, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12535, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12540, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    *pu32MaxStrmCnt = pstChnRes->u32MaxStrmCnt;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(12550, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_RequestIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bInstant)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(12559, "chn%u bInstant:%u\n", VeChn, bInstant);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12561, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12566, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (!pstChnRes->bStart)
    {
        DBG_ERR(12574, "chn%u not start\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_CHN_NOT_STARTED;
        goto exit;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E
        && pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        DBG_ERR(12582, "chn%u unsupported type:%u\n", pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto exit;
    }

    pstChnRes->bRequestIdr = TRUE;
    pstChnRes->bRequestIdrInstant = bInstant;
    if (bInstant)
        _MI_VENC_ReleaseRingPoolRecords(pstChnRes);

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(12594, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_EnableIdr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bEnableIdr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(12603, "chn%u bEnableIdr:%u\n", VeChn, bEnableIdr);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12605, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12610, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    pstChnRes->bRequestEnableIdr = TRUE;
    pstChnRes->bEnableIdr = bEnableIdr;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(12621, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    DBG_ENTER(12627, "chn%u\n", VeChn);
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetH264IdrPicId(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_H264IdrPicIdCfg_t *pstH264eIdrPicIdCfg)
{
    DBG_ENTER(12633, "chn%u\n", VeChn);
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, void **pPrivate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12642, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12647, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->pstPollFile)
    {
        MI_COMMON_CreatePoll(&pstChnRes->pstPollFile, _MI_VENC_IMPL_PollFdState, _MI_VENC_IMPL_ReleaseFd);
        pstChnRes->pstPollFile->private = pstChnRes;
    }
    *pPrivate = pstChnRes->pstPollFile;
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

inline MI_S32 MI_VENC_IMPL_PutPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12670, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetDevChn(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->pstPollFile)
        pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes)
    {
        DBG_WRN(12676, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->pstPollFile)
    {
        MI_COMMON_PollRelease(&pstChnRes->pstPollFile);
        pstChnRes->pstPollFile = NULL;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRingPoolHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_HANDLE *pHandle)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pHandle)
    {
        DBG_ERR(12698, "%s is null pointer\n", "pHandle");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12700, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12705, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (!pstChnRes->bNextFreehtmpRingPoolHandle)
        *pHandle = (MI_HANDLE)pstChnRes->hRingPoolHandle;
    else
        *pHandle = (MI_HANDLE)pstChnRes->htmpRingPoolHandle;

    if (!*pHandle)
    {
        DBG_ERR(12718, "chn%u ring pool handle is NULL\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_NULL_PTR;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    return s32Ret;
}

MI_S32 MI_VENC_IMPL_CheckRingPoolHandle(MI_HANDLE hHandle)
{
    MI_U32 i;
    MI_VENC_ChnRes_t *pstChnRes;

    if (!hHandle)
        return MI_ERR_VENC_NULL_PTR;

    for (i = 0; i < VENC_ALL_CHN_NUM; i++)
    {
        pstChnRes = _MI_VENC_GetChnByIndex(i);
        if (pstChnRes && pstChnRes->bCreate
            && (hHandle == (MI_HANDLE)pstChnRes->hRingPoolHandle || hHandle == (MI_HANDLE)pstChnRes->htmpRingPoolHandle))
            return MI_SUCCESS;
    }

    return MI_ERR_VENC_ILLEGAL_PARAM;
}

MI_S32 MI_VENC_IMPL_SetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t *pstMhalRoi = NULL;
    MI_PHY phyAddr = 0;
    char szBufName[32] = {0};
    MI_U32 u32PicWidth = 0, u32PicHeight = 0;
    MI_U32 u32MaxSize;
    MI_VENC_Dev_e eDevType;
    MI_VENC_DevRes_t *pstDevRes;

    if (!pstVencRoiCfg)
    {
        DBG_ERR(12740, "%s is null pointer\n", "pstVencRoiCfg");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(12741, "chn% u32Index:%u bEnable:%u bAbsQp:%u s32Qp:%d stRect:(%u %u %u %u)\n", VeChn,
              pstVencRoiCfg->u32Index, pstVencRoiCfg->bEnable, pstVencRoiCfg->bAbsQp, pstVencRoiCfg->s32Qp,
              pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top, pstVencRoiCfg->stRect.u32Width,
              pstVencRoiCfg->stRect.u32Height);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12746, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12751, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (pstVencRoiCfg->u32Index >= ARRAY_SIZE(pstChnRes->astRoiCfg))
    {
        DBG_ERR(12759, "chn%u wrong index:%u\n", pstChnRes->u32ChnId, pstVencRoiCfg->u32Index);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    pstDevRes = pstChnRes->pstDevRes;
    if (!pstDevRes)
    {
        DBG_ERR(12767, "chn%u dev is NULL\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto exit;
    }

    eDevType = _MI_VENC_MappingModType(pstChnRes->stChnAttr.stVeAttr.eType);
    if (eDevType == E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(12775, "chn%u dev type error.\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    s32Ret = _MI_VENC_GetResolution(&pstChnRes->stChnAttr, &u32PicWidth, &u32PicHeight);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(12783, "chn%u unable to get resolution\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    if (pstVencRoiCfg->stRect.u32Left > u32PicWidth || pstVencRoiCfg->stRect.u32Top > u32PicHeight
        || pstVencRoiCfg->stRect.u32Left + pstVencRoiCfg->stRect.u32Width > u32PicWidth
        || pstVencRoiCfg->stRect.u32Top + pstVencRoiCfg->stRect.u32Height > u32PicHeight)
    {
        DBG_ERR(12792, "chn%u ROI(x:%u, y:%u, w:%u, h:%u) out range of picture resolution(%ux%u)\n",
                pstChnRes->u32ChnId, pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top,
                pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height, u32PicWidth, u32PicHeight);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        if ((pstVencRoiCfg->stRect.u32Top & 0xF) && (pstVencRoiCfg->stRect.u32Left & 0xF)
            && (pstVencRoiCfg->stRect.u32Width & 0xF) && (pstVencRoiCfg->stRect.u32Height & 0xF))
        {
            DBG_ERR(12804, "chn%u all members in H.264 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 16-aligned\n",
                    pstChnRes->u32ChnId, pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top,
                    pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        if ((pstVencRoiCfg->stRect.u32Top & 0x1F) && (pstVencRoiCfg->stRect.u32Left & 0x1F)
            && (pstVencRoiCfg->stRect.u32Width & 0x1F) && (pstVencRoiCfg->stRect.u32Height & 0x1F))
        {
            DBG_ERR(12816, "chn%u all members in H.265 ROI Rect(x:%u, y:%u, w:%u, h:%u) must be 32-aligned\n",
                    pstChnRes->u32ChnId, pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top,
                    pstVencRoiCfg->stRect.u32Width, pstVencRoiCfg->stRect.u32Height);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }
    }
    else
    {
        DBG_ERR(12825, "chn%u unsupported type:%u\n", pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto exit;
    }

    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E)
    {
        if (pstVencRoiCfg->bAbsQp == TRUE)
        {
            DBG_ERR(12834, "the current chip does not support absolute qp\n");
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }

        if (pstVencRoiCfg->s32Qp > pstDevRes->astSWSpec[eDevType].s32RelativeQpMax
            || pstVencRoiCfg->s32Qp < pstDevRes->astSWSpec[eDevType].s32RelativeQpMin)
        {
            DBG_ERR(12842, "the relative qp must be in the range of [%d, %d]\n",
                    pstDevRes->astSWSpec[eDevType].s32RelativeQpMin, pstDevRes->astSWSpec[eDevType].s32RelativeQpMax);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }
    }
    else
    {
        if (pstVencRoiCfg->bAbsQp == TRUE)
        {
            if ((MI_U32)pstVencRoiCfg->s32Qp > pstDevRes->astSWSpec[eDevType].u32MaxQp
                || (MI_U32)pstVencRoiCfg->s32Qp < pstDevRes->astSWSpec[eDevType].u32MinQp)
            {
                DBG_ERR(12855, "the relative qp must be in the range of [%d, %d]\n",
                        pstDevRes->astSWSpec[eDevType].s32RelativeQpMin,
                        pstDevRes->astSWSpec[eDevType].s32RelativeQpMax);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                goto exit;
            }
        }
        else
        {
            if (pstVencRoiCfg->s32Qp > pstDevRes->astSWSpec[eDevType].s32RelativeQpMax
                || pstVencRoiCfg->s32Qp < pstDevRes->astSWSpec[eDevType].s32RelativeQpMin)
            {
                DBG_ERR(12866, "the absolute qp must be in the range of [%d, %d]\n",
                        pstDevRes->astSWSpec[eDevType].u32MinQp, pstDevRes->astSWSpec[eDevType].u32MaxQp);
                s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
                goto exit;
            }
        }
    }

    pstMhalRoi = &pstChnRes->astRoiCfg[pstVencRoiCfg->u32Index];
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RoiCfg_t, *pstMhalRoi, 2);
    pstMhalRoi->eRoiMode = E_MHAL_VENC_ROI_MODE_ROIAREA;
    pstMhalRoi->stAttrRoiArea.u32Index = pstVencRoiCfg->u32Index;
    pstMhalRoi->stAttrRoiArea.bEnable = pstVencRoiCfg->bEnable;
    pstMhalRoi->stAttrRoiArea.bAbsQp = pstVencRoiCfg->bAbsQp;
    pstMhalRoi->stAttrRoiArea.s32Qp = pstVencRoiCfg->s32Qp;
    pstMhalRoi->stAttrRoiArea.stRect.u32H = pstVencRoiCfg->stRect.u32Height;
    pstMhalRoi->stAttrRoiArea.stRect.u32W = pstVencRoiCfg->stRect.u32Width;
    pstMhalRoi->stAttrRoiArea.stRect.u32X = pstVencRoiCfg->stRect.u32Left;
    pstMhalRoi->stAttrRoiArea.stRect.u32Y = pstVencRoiCfg->stRect.u32Top;

    pstChnRes->u32RoiFlag |= 1 << pstVencRoiCfg->u32Index;
    pstChnRes->bSetRoi = TRUE;

    if (!pstChnRes->stCustMap[0].phyAddr)
    {
        u32MaxSize = (pstChnRes->eDevType == E_MI_VENC_DEV_H264)
                         ? ((*pstChnRes->stCtx.pu32MaxW + 15) >> 4) * ((*pstChnRes->stCtx.pu32MaxH + 15) >> 4)
                         : ((pstChnRes->eDevType == E_MI_VENC_DEV_H265)
                                ? ((*pstChnRes->stCtx.pu32MaxW + 63) >> 6) * ((*pstChnRes->stCtx.pu32MaxH + 63) >> 6) * 4
                                : 0);
        if (!u32MaxSize)
        {
            DBG_ERR(12896, "chn%d type[%d] Get cust map size error\n", pstChnRes->u32ChnId, pstChnRes->eDevType);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }

        CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, 0);
        s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, VeChn, NULL, (MI_U8 *)szBufName,
                                               u32MaxSize, &phyAddr, FALSE);
        if (s32Ret == MI_SUCCESS)
        {
            pstChnRes->stCustMap[0].phyAddr = phyAddr;
            pstChnRes->stCustMap[0].pVirAddr = mi_sys_Vmap(phyAddr, u32MaxSize, FALSE);
            pstChnRes->stCustMap[0].bAvailable = TRUE;
            CamOsAtomicSet(&pstChnRes->stCustMap[0].u32RefCnt, 0);
            memset(pstChnRes->stCustMap[0].pVirAddr, 0x20, u32MaxSize);
            pstChnRes->bSetCusMap = TRUE;
        }
        else
        {
            DBG_ERR(12914, "chn%u mi_sys_PrivateDevChnHeapAlloc err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
            goto exit;
        }

        CamOsTsemUp(&pstChnRes->semLock);
        CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
        CamOsTsemDown(&pstChnRes->semLock);
    }

    if (pstChnRes->bStart)
        s32Ret = _MI_VENC_SetRoiCfg(pstChnRes, pstVencRoiCfg->u32Index);

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(12933, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRoiCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32Index, MI_VENC_RoiCfg_t *pstVencRoiCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t stVencRoiCfg;
    MHAL_VENC_IDX eMhalIndex;

    if (!pstVencRoiCfg)
    {
        DBG_ERR(12944, "%s is null pointer\n", "pstVencRoiCfg");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(12945, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(12947, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(12952, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (u32Index >= ARRAY_SIZE(pstChnRes->astRoiCfg))
    {
        DBG_ERR(12960, "chn%u wrong index:%u\n", pstChnRes->u32ChnId, u32Index);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto exit;
    }

    if (pstChnRes->bStart)
    {
        MHAL_VENC_INIT_PARAM(MHAL_VENC_RoiCfg_t, stVencRoiCfg, 2);
        stVencRoiCfg.eRoiMode = E_MHAL_VENC_ROI_MODE_ROIAREA;
        if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
            eMhalIndex = E_MHAL_VENC_264_ROI;
        else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
            eMhalIndex = E_MHAL_VENC_265_ROI;
        else
            eMhalIndex = E_MHAL_VENC_ROI;

        stVencRoiCfg.stAttrRoiArea.u32Index = u32Index;
        s32Ret = MHAL_VENC_GetParam(pstChnRes, eMhalIndex, &stVencRoiCfg);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(12983, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
            s32Ret = MI_ERR_VENC_UNDEFINED;
            goto exit;
        }

        pstVencRoiCfg->u32Index = stVencRoiCfg.stAttrRoiArea.u32Index;
        pstVencRoiCfg->bEnable = stVencRoiCfg.stAttrRoiArea.bEnable;
        pstVencRoiCfg->s32Qp = stVencRoiCfg.stAttrRoiArea.s32Qp;
        pstVencRoiCfg->bAbsQp = stVencRoiCfg.stAttrRoiArea.bAbsQp;
        pstVencRoiCfg->stRect.u32Height = stVencRoiCfg.stAttrRoiArea.stRect.u32H;
        pstVencRoiCfg->stRect.u32Width = stVencRoiCfg.stAttrRoiArea.stRect.u32W;
        pstVencRoiCfg->stRect.u32Left = stVencRoiCfg.stAttrRoiArea.stRect.u32X;
        pstVencRoiCfg->stRect.u32Top = stVencRoiCfg.stAttrRoiArea.stRect.u32Y;
    }
    else
    {
        pstVencRoiCfg->u32Index = u32Index;
        pstVencRoiCfg->bEnable = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.bEnable;
        pstVencRoiCfg->s32Qp = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.s32Qp;
        pstVencRoiCfg->bAbsQp = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.bAbsQp;
        pstVencRoiCfg->stRect.u32Height = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32H;
        pstVencRoiCfg->stRect.u32Width = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32W;
        pstVencRoiCfg->stRect.u32Left = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32X;
        pstVencRoiCfg->stRect.u32Top = pstChnRes->astRoiCfg[u32Index].stAttrRoiArea.stRect.u32Y;
    }

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(13011, "chn% u32Index:%u bEnable:%u bAbsQp:%u s32Qp:%d stRect:(%u %u %u %u) s32Ret:0x%x\n", VeChn,
             pstVencRoiCfg->u32Index, pstVencRoiCfg->bEnable, pstVencRoiCfg->bAbsQp, pstVencRoiCfg->s32Qp,
             pstVencRoiCfg->stRect.u32Left, pstVencRoiCfg->stRect.u32Top, pstVencRoiCfg->stRect.u32Width,
             pstVencRoiCfg->stRect.u32Height, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t stVencRoiCfg;
    MHAL_VENC_IDX eMhalIndex;

    if (!pstRoiBgFrmRate)
    {
        DBG_ERR(13025, "%s is null pointer\n", "pstRoiBgFrmRate");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13026, "chn%u s32SrcFrmRate:%d s32DstFrmRate:%d\n", VeChn, pstRoiBgFrmRate->s32SrcFrmRate,
              pstRoiBgFrmRate->s32DstFrmRate);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13029, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13034, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    s32Ret = _MI_VENC_GetRoiCfg(pstChnRes, E_MHAL_VENC_ROI_MODE_BGFPS, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13042, "chn%u unable to get RoiCfg err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
        goto exit;
    }

    if (!pstChnRes->bStart)
    {
        DBG_ERR(13048, "chn%u not start\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_CHN_NOT_STARTED;
        goto exit;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        eMhalIndex = E_MHAL_VENC_264_ROI;
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        eMhalIndex = E_MHAL_VENC_265_ROI;
    }
    else
    {
        DBG_ERR(13063, "chn%u only H.264/H.265 are supported.\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_NOT_PERM;
        goto exit;
    }

    stVencRoiCfg.RoiBgCtl.u32SrcFrmRate = pstRoiBgFrmRate->s32SrcFrmRate;
    stVencRoiCfg.RoiBgCtl.u32DstFrmRate = pstRoiBgFrmRate->s32DstFrmRate;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13073, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(13080, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRoiBgFrameRate(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_RoiCfg_t stVencRoiCfg;

    if (!pstRoiBgFrmRate)
    {
        DBG_ERR(13090, "%s is null pointer\n", "pstRoiBgFrmRate");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13091, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13093, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13099, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    s32Ret = _MI_VENC_GetRoiCfg(pstChnRes, E_MHAL_VENC_ROI_MODE_BGFPS, &stVencRoiCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13107, "chn%u unable to get RoiCfg err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
        goto exit;
    }

    pstRoiBgFrmRate->s32SrcFrmRate = stVencRoiCfg.RoiBgCtl.u32SrcFrmRate;
    pstRoiBgFrmRate->s32DstFrmRate = stVencRoiCfg.RoiBgCtl.u32DstFrmRate;

exit:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(13116, "chn%u s32SrcFrmRate:%d s32DstFrmRate:%d s32Ret:0x%x\n", VeChn, pstRoiBgFrmRate->s32SrcFrmRate,
             pstRoiBgFrmRate->s32DstFrmRate, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamSplit_t stH264ParamSplit;

    if (!pstSliceSplit)
    {
        DBG_ERR(13127, "%s is null pointer\n", "pstSliceSplit");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13128, "chn%u bSplitEnable:%u u32SliceRowCount:%u\n", VeChn, pstSliceSplit->bSplitEnable, pstSliceSplit->u32SliceRowCount);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13131, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13136, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    if (_MI_VENC_IsRingSliceSplit(pstChnRes, pstSliceSplit->bSplitEnable,
                                  _MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)))
    {
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH264ParamSplit, 2);
    stH264ParamSplit.bSplitEnable = pstSliceSplit->bSplitEnable;
    stH264ParamSplit.u32SliceRowCount = pstSliceSplit->u32SliceRowCount;
    stH264ParamSplit.bSliceIrqEnable = !pstChnRes->stCtx.bByFrame;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_I_SPLIT_CTL, &stH264ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13150, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstChnRes->bSetSlice = TRUE;
        pstChnRes->bSplitEnable = pstSliceSplit->bSplitEnable;
    }

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(13159, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamSplit_t stH264ParamSplit;

    if (!pstSliceSplit)
    {
        DBG_ERR(13169, "%s is null pointer\n", "pstSliceSplit");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13170, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13172, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13177, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH264ParamSplit, 2);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_I_SPLIT_CTL, &stH264ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13187, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstSliceSplit->bSplitEnable = stH264ParamSplit.bSplitEnable;
        pstSliceSplit->u32SliceRowCount = stH264ParamSplit.u32SliceRowCount;
    }
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(13197, "chn%u bSplitEnable:%u u32SliceRowCount:%u s32Ret:0x%x\n", VeChn, pstSliceSplit->bSplitEnable,
             pstSliceSplit->u32SliceRowCount, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamH264InterPred_t stH264InterPred;

    if (!pstH264InterPred)
    {
        DBG_ERR(13208, "%s is null pointer\n", "pstH264InterPred");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13209,
              "chn%u u32HWSize:%u u32VWSize:%u bInter16x16PredEn:%u bInter16x8PredEn:%u bInter8x16PredEn:%u bInter8x8PredEn:%u bInter4x8PredEn:%u bInter4x4PredEn:%u bExtedgeEn:%u\n",
              VeChn, pstH264InterPred->u32HWSize, pstH264InterPred->u32VWSize, pstH264InterPred->bInter16x16PredEn,
              pstH264InterPred->bInter16x8PredEn, pstH264InterPred->bInter8x16PredEn, pstH264InterPred->bInter8x8PredEn,
              pstH264InterPred->bInter4x8PredEn, pstH264InterPred->bInter4x4PredEn, pstH264InterPred->bExtedgeEn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13215, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13220, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264InterPred_t, stH264InterPred, 1);
    stH264InterPred.u32HWSize = pstH264InterPred->u32HWSize;
    stH264InterPred.u32VWSize = pstH264InterPred->u32VWSize;
    stH264InterPred.bInter16x16PredEn = pstH264InterPred->bInter16x16PredEn;
    stH264InterPred.bInter16x8PredEn = pstH264InterPred->bInter16x8PredEn;
    stH264InterPred.bInter8x16PredEn = pstH264InterPred->bInter8x16PredEn;
    stH264InterPred.bInter8x8PredEn = pstH264InterPred->bInter8x8PredEn;
    stH264InterPred.bInter8x4PredEn = pstH264InterPred->bInter8x4PredEn;
    stH264InterPred.bInter4x8PredEn = pstH264InterPred->bInter4x8PredEn;
    stH264InterPred.bInter4x4PredEn = pstH264InterPred->bInter4x4PredEn;
    stH264InterPred.bExtedgeEn = pstH264InterPred->bExtedgeEn;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_INTER_PRED, &stH264InterPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13242, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(13249, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264InterPred_t *pstH264InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamH264InterPred_t stH264InterPred;

    if (!pstH264InterPred)
    {
        DBG_ERR(13259, "%s is null pointer\n", "pstH264InterPred");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13260, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13262, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13267, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264InterPred_t, stH264InterPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_INTER_PRED, &stH264InterPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13276, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH264InterPred->u32HWSize = stH264InterPred.u32HWSize;
        pstH264InterPred->u32VWSize = stH264InterPred.u32VWSize;
        pstH264InterPred->bInter16x16PredEn = stH264InterPred.bInter16x16PredEn;
        pstH264InterPred->bInter16x8PredEn = stH264InterPred.bInter16x8PredEn;
        pstH264InterPred->bInter8x16PredEn = stH264InterPred.bInter8x16PredEn;
        pstH264InterPred->bInter8x8PredEn = stH264InterPred.bInter8x8PredEn;
        pstH264InterPred->bInter8x4PredEn = stH264InterPred.bInter8x4PredEn;
        pstH264InterPred->bInter4x8PredEn = stH264InterPred.bInter4x8PredEn;
        pstH264InterPred->bInter4x4PredEn = stH264InterPred.bInter4x4PredEn;
        pstH264InterPred->bExtedgeEn = stH264InterPred.bExtedgeEn;
    }
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(13294,
             "chn%u u32HWSize:%u u32VWSize:%u bInter16x16PredEn:%u bInter16x8PredEn:%u bInter8x16PredEn:%u bInter8x8PredEn:%u bInter4x8PredEn:%u bInter4x4PredEn:%u bExtedgeEn:%u s32Ret:0x%x\n",
             VeChn, pstH264InterPred->u32HWSize, pstH264InterPred->u32VWSize, pstH264InterPred->bInter16x16PredEn,
             pstH264InterPred->bInter16x8PredEn, pstH264InterPred->bInter8x16PredEn, pstH264InterPred->bInter8x8PredEn,
             pstH264InterPred->bInter4x8PredEn, pstH264InterPred->bInter4x4PredEn, pstH264InterPred->bExtedgeEn,
             s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamH264IntraPred_t stH264IntraPred;

    if (!pstH264IntraPred)
    {
        DBG_ERR(13308, "%s is null pointer\n", "pstH264IntraPred");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13309,
              "chn%u bIntra16x16PredEn:%u bIntraNxNPredEn:%u bConstrainedIntraPredFlag:%u bIpcmEn:%u u32Intra16x16Penalty:%u u32Intra4x4Penalty:%u bIntraPlanarPenalty:%u\n",
              VeChn, pstH264IntraPred->bIntra16x16PredEn, pstH264IntraPred->bIntraNxNPredEn,
              pstH264IntraPred->bConstrainedIntraPredFlag, pstH264IntraPred->bIpcmEn,
              pstH264IntraPred->u32Intra16x16Penalty, pstH264IntraPred->u32Intra4x4Penalty,
              pstH264IntraPred->bIntraPlanarPenalty);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13316, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13321, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264IntraPred_t, stH264IntraPred, 1);
    stH264IntraPred.bIntra16x16PredEn = pstH264IntraPred->bIntra16x16PredEn;
    stH264IntraPred.bIntraNxNPredEn = pstH264IntraPred->bIntraNxNPredEn;
    stH264IntraPred.bConstrainedIntraPredFlag = pstH264IntraPred->bConstrainedIntraPredFlag;
    stH264IntraPred.bIpcmEn = pstH264IntraPred->bIpcmEn;
    stH264IntraPred.u32Intra16x16Penalty = pstH264IntraPred->u32Intra16x16Penalty;
    stH264IntraPred.u32Intra4x4Penalty = pstH264IntraPred->u32Intra4x4Penalty;
    stH264IntraPred.bIntraPlanarPenalty = pstH264IntraPred->bIntraPlanarPenalty;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_INTRA_PRED, &stH264IntraPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13340, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(13347, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264IntraPred_t *pstH264IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_ParamH264IntraPred_t stH264IntraPred;

    if (!pstH264IntraPred)
    {
        DBG_ERR(13357, "%s is null pointer\n", "pstH264IntraPred");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13358, "chn%u\n", VeChn);
    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13360, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }

    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13365, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264IntraPred_t, stH264IntraPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_INTRA_PRED, &stH264IntraPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13375, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH264IntraPred->bIntra16x16PredEn = stH264IntraPred.bIntra16x16PredEn;
        pstH264IntraPred->bIntraNxNPredEn = stH264IntraPred.bIntraNxNPredEn;
        pstH264IntraPred->bConstrainedIntraPredFlag = stH264IntraPred.bConstrainedIntraPredFlag;
        pstH264IntraPred->bIpcmEn = stH264IntraPred.bIpcmEn;
        pstH264IntraPred->bIntraPlanarPenalty = stH264IntraPred.bIntraPlanarPenalty;
        pstH264IntraPred->u32Intra16x16Penalty = stH264IntraPred.u32Intra16x16Penalty;
        pstH264IntraPred->u32Intra4x4Penalty = stH264IntraPred.u32Intra4x4Penalty;
    }
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(13390,
             "chn%u bIntra16x16PredEn:%u bIntraNxNPredEn:%u bConstrainedIntraPredFlag:%u bIpcmEn:%u u32Intra16x16Penalty:%u u32Intra4x4Penalty:%u bIntraPlanarPenalty:%u s32Ret:0x%x\n",
             VeChn, pstH264IntraPred->bIntra16x16PredEn, pstH264IntraPred->bIntraNxNPredEn,
             pstH264IntraPred->bConstrainedIntraPredFlag, pstH264IntraPred->bIpcmEn,
             pstH264IntraPred->u32Intra16x16Penalty, pstH264IntraPred->u32Intra4x4Penalty,
             pstH264IntraPred->bIntraPlanarPenalty, s32Ret);
    return s32Ret;
}


MI_S32 MI_VENC_IMPL_SetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Trans_t stH264Trans;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264Trans)
    {
        DBG_ERR(13405, "%s is null pointer\n", "pstH264Trans");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13406, "chn%u u32IntraTransMode:%u u32InterTransMode:%u s32ChromaQpIndexOffset:%d\n", VeChn,
              pstH264Trans->u32IntraTransMode, pstH264Trans->u32InterTransMode, pstH264Trans->s32ChromaQpIndexOffset);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13409, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13414, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Trans_t, stH264Trans, 1);
    stH264Trans.u32IntraTransMode = pstH264Trans->u32IntraTransMode;
    stH264Trans.u32InterTransMode = pstH264Trans->u32InterTransMode;
    stH264Trans.s32ChromaQpIndexOffset = pstH264Trans->s32ChromaQpIndexOffset;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_TRANS, &stH264Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13429, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(13436, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Trans_t *pstH264Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Trans_t stH264Trans;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264Trans)
    {
        DBG_ERR(13446, "%s is null pointer\n", "pstH264Trans");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13447, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13449, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13454, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Trans_t, stH264Trans, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_TRANS, &stH264Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13464, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH264Trans->u32IntraTransMode = stH264Trans.u32IntraTransMode;
        pstH264Trans->u32InterTransMode = stH264Trans.u32InterTransMode;
        pstH264Trans->s32ChromaQpIndexOffset = stH264Trans.s32ChromaQpIndexOffset;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(13475, "chn%u u32IntraTransMode:%u u32InterTransMode:%u s32ChromaQpIndexOffset:%d s32Ret:0x%x\n", VeChn,
             pstH264Trans->u32IntraTransMode, pstH264Trans->u32InterTransMode, pstH264Trans->s32ChromaQpIndexOffset,
             s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Entropy_t stH264Entropy;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264EntropyEnc)
    {
        DBG_ERR(13486, "%s is null pointer\n", "pstH264EntropyEnc");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13487, "chn%u u32EntropyEncModeI:%u u32EntropyEncModeP:%u\n", VeChn,
              pstH264EntropyEnc->u32EntropyEncModeI, pstH264EntropyEnc->u32EntropyEncModeP);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13490, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13495, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Entropy_t, stH264Entropy, 1);
    stH264Entropy.u32EntropyEncModeI = pstH264EntropyEnc->u32EntropyEncModeI;
    stH264Entropy.u32EntropyEncModeP = pstH264EntropyEnc->u32EntropyEncModeP;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_ENTROPY, &stH264Entropy);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13508, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(13515, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Entropy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Entropy_t *pstH264EntropyEnc)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Entropy_t stH264Entropy;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264EntropyEnc)
    {
        DBG_ERR(13525, "%s is null pointer\n", "pstH264EntropyEnc");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13526, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13528, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13533, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Entropy_t, stH264Entropy, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_ENTROPY, &stH264Entropy);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13543, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH264EntropyEnc->u32EntropyEncModeI = stH264Entropy.u32EntropyEncModeI;
        pstH264EntropyEnc->u32EntropyEncModeP = stH264Entropy.u32EntropyEncModeP;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(13553, "chn%u u32EntropyEncModeI:%u u32EntropyEncModeP:%u\n", VeChn, pstH264EntropyEnc->u32EntropyEncModeI,
             pstH264EntropyEnc->u32EntropyEncModeP);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Dblk_t stH264Dblk;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264Dblk)
    {
        DBG_ERR(13564, "%s is null pointer\n", "pstH264Dblk");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13565, "chn%u disable_deblocking_filter_idc:%u slice_alpha_c0_offset_div2:%u slice_beta_offset_div2:%u\n",
              VeChn, pstH264Dblk->disable_deblocking_filter_idc, pstH264Dblk->slice_alpha_c0_offset_div2,
              pstH264Dblk->slice_beta_offset_div2);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13569, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13574, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Dblk_t, stH264Dblk, 1);
    stH264Dblk.disable_deblocking_filter_idc = pstH264Dblk->disable_deblocking_filter_idc;
    stH264Dblk.slice_alpha_c0_offset_div2 = pstH264Dblk->slice_alpha_c0_offset_div2;
    stH264Dblk.slice_beta_offset_div2 = pstH264Dblk->slice_beta_offset_div2;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_264_DBLK, &stH264Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13589, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(13596, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Dblk_t *pstH264Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Dblk_t stH264Dblk;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264Dblk)
    {
        DBG_ERR(13606, "%s is null pointer\n", "pstH264Dblk");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13607, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13609, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13614, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Dblk_t, stH264Dblk, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_DBLK, &stH264Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13624, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH264Dblk->disable_deblocking_filter_idc = stH264Dblk.disable_deblocking_filter_idc;
        pstH264Dblk->slice_alpha_c0_offset_div2 = stH264Dblk.slice_alpha_c0_offset_div2;
        pstH264Dblk->slice_beta_offset_div2 = stH264Dblk.slice_beta_offset_div2;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(13635,
             "chn%u disable_deblocking_filter_idc:%u slice_alpha_c0_offset_div2:%u slice_beta_offset_div2:%u s32Ret:0x%x\n",
             VeChn, pstH264Dblk->disable_deblocking_filter_idc, pstH264Dblk->slice_alpha_c0_offset_div2,
             pstH264Dblk->slice_beta_offset_div2, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Vui_t *pstParamH264Vui = NULL;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264Vui)
    {
        DBG_ERR(13647, "%s is null pointer\n", "pstH264Vui");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13648,
              "chn%u stVuiAspectRatio:(%u %u %u %u %u %u) stVuiTimeInfo:(%u %u %u %u) stVuiVideoSignal:(%u %u %u %u %u %u %u)\n",
              VeChn, pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag,
              pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc, pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag,
              pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag, pstH264Vui->stVuiAspectRatio.u16SarWidth,
              pstH264Vui->stVuiAspectRatio.u16SarHeight, pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag,
              pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag, pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick,
              pstH264Vui->stVuiTimeInfo.u32TimeScale, pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag,
              pstH264Vui->stVuiVideoSignal.u8VideoFormat, pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag,
              pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag, pstH264Vui->stVuiVideoSignal.u8ColourPrimaries,
              pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics, pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13659, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13664, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H264E)
    {
        DBG_ERR(13672, "chn%u wrong type:%u\n", pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    pstParamH264Vui = &pstChnRes->stH264Vui;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Vui_t, *pstParamH264Vui, 2);
    pstParamH264Vui->stVuiAspectRatio.u16SarHeight = pstH264Vui->stVuiAspectRatio.u16SarHeight;
    pstParamH264Vui->stVuiAspectRatio.u16SarWidth = pstH264Vui->stVuiAspectRatio.u16SarWidth;
    pstParamH264Vui->stVuiAspectRatio.u8AspectRatioIdc = pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc;
    pstParamH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag =
        pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
    pstParamH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag = pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag;
    pstParamH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag = pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag;
    pstParamH264Vui->stVuiTimeInfo.u32NumUnitsInTick = pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick;
    pstParamH264Vui->stVuiTimeInfo.u32TimeScale = pstH264Vui->stVuiTimeInfo.u32TimeScale;
    pstParamH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag = pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag;
    pstParamH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag = pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag;
    pstParamH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag =
        pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag;
    pstParamH264Vui->stVuiVideoSignal.u8VideoFormat = pstH264Vui->stVuiVideoSignal.u8VideoFormat;
    pstParamH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag = pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag;
    pstParamH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag =
        pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag;
    pstParamH264Vui->stVuiVideoSignal.u8ColourPrimaries = pstH264Vui->stVuiVideoSignal.u8ColourPrimaries;
    pstParamH264Vui->stVuiVideoSignal.u8TransferCharacteristics = pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics;
    pstParamH264Vui->stVuiVideoSignal.u8MatrixCoefficients = pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients;
    pstChnRes->bSetVui = TRUE;

    s32Ret = _MI_VENC_SetVui(pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13705, "chn%u _MI_VENC_SetVui err:0x%x\n", VeChn, s32Ret);
    }

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(13709, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH264Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH264Vui_t *pstH264Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH264Vui_t stH264Vui;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH264Vui)
    {
        DBG_ERR(13719, "%s is null pointer\n", "pstH264Vui");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13720, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13722, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13727, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH264Vui_t, stH264Vui, 2);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_264_VUI, &stH264Vui);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13737, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag = stH264Vui.stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
        pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc = stH264Vui.stVuiAspectRatio.u8AspectRatioIdc;
        pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag = stH264Vui.stVuiAspectRatio.u8OverscanInfoPresentFlag;
        pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag = stH264Vui.stVuiAspectRatio.u8OverscanAppropriateFlag;
        pstH264Vui->stVuiAspectRatio.u16SarWidth = stH264Vui.stVuiAspectRatio.u16SarWidth;
        pstH264Vui->stVuiAspectRatio.u16SarHeight = stH264Vui.stVuiAspectRatio.u16SarHeight;
        pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag = stH264Vui.stVuiTimeInfo.u8TimingInfoPresentFlag;
        pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag = stH264Vui.stVuiTimeInfo.u8FixedFrameRateFlag;
        pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick = stH264Vui.stVuiTimeInfo.u32NumUnitsInTick;
        pstH264Vui->stVuiTimeInfo.u32TimeScale = stH264Vui.stVuiTimeInfo.u32TimeScale;
        pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag = stH264Vui.stVuiVideoSignal.u8VideoSignalTypePresentFlag;
        pstH264Vui->stVuiVideoSignal.u8VideoFormat = stH264Vui.stVuiVideoSignal.u8VideoFormat;
        pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag = stH264Vui.stVuiVideoSignal.u8VideoFullRangeFlag;
        pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag =
            stH264Vui.stVuiVideoSignal.u8ColourDescriptionPresentFlag;
        pstH264Vui->stVuiVideoSignal.u8ColourPrimaries = stH264Vui.stVuiVideoSignal.u8ColourPrimaries;
        pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics = stH264Vui.stVuiVideoSignal.u8TransferCharacteristics;
        pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients = stH264Vui.stVuiVideoSignal.u8MatrixCoefficients;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(
        13764,
        "chn%u stVuiAspectRatio:(%u %u %u %u %u %u) stVuiTimeInfo:(%u %u %u %u) stVuiVideoSignal:(%u %u %u %u %u %u %u) s32Ret:0x%x\n",
        VeChn, pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag, pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc,
        pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag, pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag,
        pstH264Vui->stVuiAspectRatio.u16SarWidth, pstH264Vui->stVuiAspectRatio.u16SarHeight,
        pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag, pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag,
        pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick, pstH264Vui->stVuiTimeInfo.u32TimeScale,
        pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag, pstH264Vui->stVuiVideoSignal.u8VideoFormat,
        pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag, pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag,
        pstH264Vui->stVuiVideoSignal.u8ColourPrimaries, pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics,
        pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamSplit_t stH265ParamSplit;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstSliceSplit)
    {
        DBG_ERR(13783, "%s is null pointer\n", "pstSliceSplit");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13784, "chn%u bSplitEnable:%u u32SliceRowCount:%u\n", VeChn, pstSliceSplit->bSplitEnable,
              pstSliceSplit->u32SliceRowCount);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13787, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13792, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (_MI_VENC_IsRingSliceSplit(pstChnRes, pstSliceSplit->bSplitEnable,
                                  _MI_VENC_IsInputRingBufMode(pstChnRes->stInputSourceConfig.eInputSrcBufferMode)))
    {
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH265ParamSplit, 2);
    stH265ParamSplit.bSplitEnable = pstSliceSplit->bSplitEnable;
    stH265ParamSplit.u32SliceRowCount = pstSliceSplit->u32SliceRowCount;
    stH265ParamSplit.bSliceIrqEnable = pstChnRes->stCtx.bByFrame ? FALSE : TRUE;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_I_SPLIT_CTL, &stH265ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13806, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstChnRes->bSetSlice = TRUE;
        pstChnRes->bSplitEnable = pstSliceSplit->bSplitEnable;
    }

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(13815, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265SliceSplit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265SliceSplit_t *pstSliceSplit)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamSplit_t stH265ParamSplit;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstSliceSplit)
    {
        DBG_ERR(13825, "%s is null pointer\n", "pstSliceSplit");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13826, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13828, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13833, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamSplit_t, stH265ParamSplit, 2);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_I_SPLIT_CTL, &stH265ParamSplit);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13843, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstSliceSplit->bSplitEnable = stH265ParamSplit.bSplitEnable;
        pstSliceSplit->u32SliceRowCount = stH265ParamSplit.u32SliceRowCount;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(13853, "chn%u bSplitEnable:%u u32SliceRowCount:%u s32Ret:0x%x\n", VeChn, pstSliceSplit->bSplitEnable,
             pstSliceSplit->u32SliceRowCount, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265InterPred_t stH265InterPred;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265InterPred)
    {
        DBG_ERR(13864, "%s is null pointer\n", "pstH265InterPred");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13865,
              "chn%u u32HWSize:%u u32VWSize:%u bInter16x16PredEn:%u bInter16x8PredEn:%u bInter8x16PredEn:%u "
              "bInter8x8PredEn:%u bInter8x4PredEn:%u bInter4x8PredEn:%u bInter4x4PredEn:%u u32Inter32x32Penalty:%u "
              "u32Inter8x8Penalty:%u bExtedgeEn:%u\n",
              VeChn, pstH265InterPred->u32HWSize, pstH265InterPred->u32VWSize, pstH265InterPred->bInter16x16PredEn,
              pstH265InterPred->bInter16x8PredEn, pstH265InterPred->bInter8x16PredEn, pstH265InterPred->bInter8x8PredEn,
              pstH265InterPred->bInter8x4PredEn, pstH265InterPred->bInter4x8PredEn, pstH265InterPred->bInter4x4PredEn,
              pstH265InterPred->u32Inter32x32Penalty, pstH265InterPred->u32Inter8x8Penalty,
              pstH265InterPred->bExtedgeEn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13873, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13878, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265InterPred_t, stH265InterPred, 1);
    stH265InterPred.u32HWSize = pstH265InterPred->u32HWSize;
    stH265InterPred.u32VWSize = pstH265InterPred->u32VWSize;
    stH265InterPred.bInter16x16PredEn = pstH265InterPred->bInter16x16PredEn;
    stH265InterPred.bInter16x8PredEn = pstH265InterPred->bInter16x8PredEn;
    stH265InterPred.bInter8x16PredEn = pstH265InterPred->bInter8x16PredEn;
    stH265InterPred.bInter8x8PredEn = pstH265InterPred->bInter8x8PredEn;
    stH265InterPred.bInter8x4PredEn = pstH265InterPred->bInter8x4PredEn;
    stH265InterPred.bInter4x8PredEn = pstH265InterPred->bInter4x8PredEn;
    stH265InterPred.bInter4x4PredEn = pstH265InterPred->bInter4x4PredEn;
    stH265InterPred.u32Inter32x32Penalty = pstH265InterPred->u32Inter32x32Penalty;
    stH265InterPred.u32Inter16x16Penalty = pstH265InterPred->u32Inter16x16Penalty;
    stH265InterPred.u32Inter8x8Penalty = pstH265InterPred->u32Inter8x8Penalty;
    stH265InterPred.bExtedgeEn = pstH265InterPred->bExtedgeEn;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_INTER_PRED, &stH265InterPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13903, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(13910, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265InterPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265InterPred_t *pstH265InterPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265InterPred_t stH265InterPred;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265InterPred)
    {
        DBG_ERR(13920, "%s is null pointer\n", "pstH265InterPred");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13921, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13923, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13928, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265InterPred_t, stH265InterPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_INTER_PRED, &stH265InterPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(13938, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH265InterPred->u32HWSize = stH265InterPred.u32HWSize;
        pstH265InterPred->u32VWSize = stH265InterPred.u32VWSize;
        pstH265InterPred->bInter16x16PredEn = stH265InterPred.bInter16x16PredEn;
        pstH265InterPred->bInter16x8PredEn = stH265InterPred.bInter16x8PredEn;
        pstH265InterPred->bInter8x16PredEn = stH265InterPred.bInter8x16PredEn;
        pstH265InterPred->bInter8x8PredEn = stH265InterPred.bInter8x8PredEn;
        pstH265InterPred->bInter8x4PredEn = stH265InterPred.bInter8x4PredEn;
        pstH265InterPred->bInter4x8PredEn = stH265InterPred.bInter4x8PredEn;
        pstH265InterPred->bInter4x4PredEn = stH265InterPred.bInter4x4PredEn;
        pstH265InterPred->u32Inter32x32Penalty = stH265InterPred.u32Inter32x32Penalty;
        pstH265InterPred->u32Inter16x16Penalty = stH265InterPred.u32Inter16x16Penalty;
        pstH265InterPred->u32Inter8x8Penalty = stH265InterPred.u32Inter8x8Penalty;
        pstH265InterPred->bExtedgeEn = stH265InterPred.bExtedgeEn;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(13959,
             "chn%u u32HWSize:%u u32VWSize:%u bInter16x16PredEn:%u bInter16x8PredEn:%u bInter8x16PredEn:%u "
             "bInter8x8PredEn:%u bInter8x4PredEn:%u bInter4x8PredEn:%u bInter4x4PredEn:%u u32Inter32x32Penalty:%u "
             "u32Inter8x8Penalty:%u bExtedgeEn:%u s32Ret:0x%x\n",
             VeChn, pstH265InterPred->u32HWSize, pstH265InterPred->u32VWSize, pstH265InterPred->bInter16x16PredEn,
             pstH265InterPred->bInter16x8PredEn, pstH265InterPred->bInter8x16PredEn, pstH265InterPred->bInter8x8PredEn,
             pstH265InterPred->bInter8x4PredEn, pstH265InterPred->bInter4x8PredEn, pstH265InterPred->bInter4x4PredEn,
             pstH265InterPred->u32Inter32x32Penalty, pstH265InterPred->u32Inter8x8Penalty, pstH265InterPred->bExtedgeEn,
             s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265IntraPred_t stH265IntraPred;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265IntraPred)
    {
        DBG_ERR(13975, "%s is null pointer\n", "pstH265IntraPred");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(13976,
              "chn%u bIntra32x32PredEn:%u bIntra16x16PredEn:%u bIntra8x8PredEn:%u bConstrainedIntraPredFlag:%u "
              "u32Intra32x32Penalty:%u u32Intra16x16Penalty:%u u32Intra8x8Penalty:%u\n",
              VeChn, pstH265IntraPred->bIntra32x32PredEn, pstH265IntraPred->bIntra16x16PredEn,
              pstH265IntraPred->bIntra8x8PredEn, pstH265IntraPred->bConstrainedIntraPredFlag,
              pstH265IntraPred->u32Intra32x32Penalty, pstH265IntraPred->u32Intra16x16Penalty,
              pstH265IntraPred->u32Intra8x8Penalty);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(13982, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(13987, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265IntraPred_t, stH265IntraPred, 1);
    stH265IntraPred.bIntra32x32PredEn = pstH265IntraPred->bIntra32x32PredEn;
    stH265IntraPred.bIntra16x16PredEn = pstH265IntraPred->bIntra16x16PredEn;
    stH265IntraPred.bIntra8x8PredEn = pstH265IntraPred->bIntra8x8PredEn;
    stH265IntraPred.bConstrainedIntraPredFlag = pstH265IntraPred->bConstrainedIntraPredFlag;
    stH265IntraPred.u32Intra32x32Penalty = pstH265IntraPred->u32Intra32x32Penalty;
    stH265IntraPred.u32Intra16x16Penalty = pstH265IntraPred->u32Intra16x16Penalty;
    stH265IntraPred.u32Intra8x8Penalty = pstH265IntraPred->u32Intra8x8Penalty;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_INTRA_PRED, &stH265IntraPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14006, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14013, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265IntraPred(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265IntraPred_t *pstH265IntraPred)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265IntraPred_t stH265IntraPred;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265IntraPred)
    {
        DBG_ERR(14023, "%s is null pointer\n", "pstH265IntraPred");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14024, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14026, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14031, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265IntraPred_t, stH265IntraPred, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_INTRA_PRED, &stH265IntraPred);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14041, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH265IntraPred->bIntra32x32PredEn = stH265IntraPred.bIntra32x32PredEn;
        pstH265IntraPred->bIntra16x16PredEn = stH265IntraPred.bIntra16x16PredEn;
        pstH265IntraPred->bIntra8x8PredEn = stH265IntraPred.bIntra8x8PredEn;
        pstH265IntraPred->u32Intra32x32Penalty = stH265IntraPred.u32Intra32x32Penalty;
        pstH265IntraPred->u32Intra16x16Penalty = stH265IntraPred.u32Intra16x16Penalty;
        pstH265IntraPred->u32Intra8x8Penalty = stH265IntraPred.u32Intra8x8Penalty;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14055,
             "chn%u bIntra32x32PredEn:%u bIntra16x16PredEn:%u bIntra8x8PredEn:%u bConstrainedIntraPredFlag:%u "
             "u32Intra32x32Penalty:%u u32Intra16x16Penalty:%u u32Intra8x8Penalty:%u s32Ret:0x%x\n",
             VeChn, pstH265IntraPred->bIntra32x32PredEn, pstH265IntraPred->bIntra16x16PredEn,
             pstH265IntraPred->bIntra8x8PredEn, pstH265IntraPred->bConstrainedIntraPredFlag,
             pstH265IntraPred->u32Intra32x32Penalty, pstH265IntraPred->u32Intra16x16Penalty,
             pstH265IntraPred->u32Intra8x8Penalty, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Trans_t stH265Trans;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265Trans)
    {
        DBG_ERR(14069, "%s is null pointer\n", "pstH265Trans");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14070, "chn%u u32IntraTransMode:%u u32InterTransMode:%u s32ChromaQpIndexOffset:%u\n", VeChn,
              pstH265Trans->u32IntraTransMode, pstH265Trans->u32InterTransMode, pstH265Trans->s32ChromaQpIndexOffset);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14073, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14078, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Trans_t, stH265Trans, 1);
    stH265Trans.u32IntraTransMode = pstH265Trans->u32IntraTransMode;
    stH265Trans.u32InterTransMode = pstH265Trans->u32InterTransMode;
    stH265Trans.s32ChromaQpIndexOffset = pstH265Trans->s32ChromaQpIndexOffset;
    stH265Trans.s32CbQpOffset = stH265Trans.s32ChromaQpIndexOffset;
    stH265Trans.s32CrQpOffset = stH265Trans.s32ChromaQpIndexOffset;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_TRANS, &stH265Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14094, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14101, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265Trans(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Trans_t *pstH265Trans)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Trans_t stH265Trans;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265Trans)
    {
        DBG_ERR(14111, "%s is null pointer\n", "pstH265Trans");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14112, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14114, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14119, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Trans_t, stH265Trans, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_TRANS, &stH265Trans);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14129, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH265Trans->u32IntraTransMode = stH265Trans.u32IntraTransMode;
        pstH265Trans->u32InterTransMode = stH265Trans.u32InterTransMode;
        pstH265Trans->s32ChromaQpIndexOffset = stH265Trans.s32CbQpOffset;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14140, "chn%u u32IntraTransMode:%u u32InterTransMode:%u s32ChromaQpIndexOffset:%u s32Ret:0x%x\n", VeChn,
             pstH265Trans->u32IntraTransMode, pstH265Trans->u32InterTransMode, pstH265Trans->s32ChromaQpIndexOffset,
             s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Dblk_t stH265Dblk;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265Dblk)
    {
        DBG_ERR(14151, "%s is null pointer\n", "pstH265Dblk");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14152, "chn%u disable_deblocking_filter_idc:%u slice_tc_offset_div2:%u slice_beta_offset_div2:%u\n",
              VeChn, pstH265Dblk->disable_deblocking_filter_idc, pstH265Dblk->slice_tc_offset_div2,
              pstH265Dblk->slice_beta_offset_div2);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14155, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14160, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Dblk_t, stH265Dblk, 1);
    stH265Dblk.disable_deblocking_filter_idc = pstH265Dblk->disable_deblocking_filter_idc;
    stH265Dblk.slice_tc_offset_div2 = pstH265Dblk->slice_tc_offset_div2;
    stH265Dblk.slice_beta_offset_div2 = pstH265Dblk->slice_beta_offset_div2;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_265_DBLK, &stH265Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14175, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14182, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265Dblk(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Dblk_t *pstH265Dblk)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Dblk_t stH265Dblk;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265Dblk)
    {
        DBG_ERR(14192, "%s is null pointer\n", "pstH265Dblk");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14193, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14195, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14200, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Dblk_t, stH265Dblk, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_DBLK, &stH265Dblk);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14210, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH265Dblk->disable_deblocking_filter_idc = stH265Dblk.disable_deblocking_filter_idc;
        pstH265Dblk->slice_tc_offset_div2 = stH265Dblk.slice_tc_offset_div2;
        pstH265Dblk->slice_beta_offset_div2 = stH265Dblk.slice_beta_offset_div2;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14221, "chn%u disable_deblocking_filter_idc:%u slice_tc_offset_div2:%u slice_beta_offset_div2:%u s32Ret:0x%x\n",
             VeChn, pstH265Dblk->disable_deblocking_filter_idc, pstH265Dblk->slice_tc_offset_div2,
             pstH265Dblk->slice_beta_offset_div2, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Vui_t *pstParamH265Vui = NULL;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265Vui)
    {
        DBG_ERR(14232, "%s is null pointer\n", "pstH265Vui");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14233,
              "chn%u stVuiAspectRatio:(%u %u %u %u %u %u) stVuiTimeInfo:(%u %u %u) stVuiVideoSignal:(%u %u %u %u %u %u %u)\n",
              VeChn, pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag,
              pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc, pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag,
              pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag, pstH265Vui->stVuiAspectRatio.u16SarWidth,
              pstH265Vui->stVuiAspectRatio.u16SarHeight, pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag,
              pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick, pstH265Vui->stVuiTimeInfo.u32TimeScale,
              pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag, pstH265Vui->stVuiVideoSignal.u8VideoFormat,
              pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag, pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag,
              pstH265Vui->stVuiVideoSignal.u8ColourPrimaries, pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics,
              pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14244, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14249, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_H265E)
    {
        DBG_ERR(14257, "chn%u wrong type:%u\n", pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    pstParamH265Vui = &pstChnRes->stH265Vui;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Vui_t, *pstParamH265Vui, 1);
    pstParamH265Vui->stVuiAspectRatio.u16SarHeight = pstH265Vui->stVuiAspectRatio.u16SarHeight;
    pstParamH265Vui->stVuiAspectRatio.u16SarWidth = pstH265Vui->stVuiAspectRatio.u16SarWidth;
    pstParamH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag =
        pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
    pstParamH265Vui->stVuiAspectRatio.u8AspectRatioIdc = pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc;
    pstParamH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag = pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag;
    pstParamH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag = pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag;
    pstParamH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag = pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag;
    pstParamH265Vui->stVuiTimeInfo.u32NumUnitsInTick = pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick;
    pstParamH265Vui->stVuiTimeInfo.u32TimeScale = pstH265Vui->stVuiTimeInfo.u32TimeScale;
    pstParamH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag =
        pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag;
    pstParamH265Vui->stVuiVideoSignal.u8VideoFormat = pstH265Vui->stVuiVideoSignal.u8VideoFormat;
    pstParamH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag = pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag;
    pstParamH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag =
        pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag;
    pstParamH265Vui->stVuiVideoSignal.u8ColourPrimaries = pstH265Vui->stVuiVideoSignal.u8ColourPrimaries;
    pstParamH265Vui->stVuiVideoSignal.u8TransferCharacteristics = pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics;
    pstParamH265Vui->stVuiVideoSignal.u8MatrixCoefficients = pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients;
    pstChnRes->bSetVui = TRUE;

    s32Ret = _MI_VENC_SetVui(pstChnRes);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14289, "chn%u _MI_VENC_SetVui err:0x%x\n", VeChn, s32Ret);
    }

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(14293, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetH265Vui(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamH265Vui_t *pstH265Vui)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamH265Vui_t stH265Vui;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstH265Vui)
    {
        DBG_ERR(14303, "%s is null pointer\n", "pstH265Vui");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14304, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14306, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14311, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamH265Vui_t, stH265Vui, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_265_VUI, &stH265Vui);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14321, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag = stH265Vui.stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
        pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc = stH265Vui.stVuiAspectRatio.u8AspectRatioIdc;
        pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag = stH265Vui.stVuiAspectRatio.u8OverscanInfoPresentFlag;
        pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag = stH265Vui.stVuiAspectRatio.u8OverscanAppropriateFlag;
        pstH265Vui->stVuiAspectRatio.u16SarWidth = stH265Vui.stVuiAspectRatio.u16SarWidth;
        pstH265Vui->stVuiAspectRatio.u16SarHeight = stH265Vui.stVuiAspectRatio.u16SarHeight;
        pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag = stH265Vui.stVuiTimeInfo.u8TimingInfoPresentFlag;
        pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick = stH265Vui.stVuiTimeInfo.u32NumUnitsInTick;
        pstH265Vui->stVuiTimeInfo.u32TimeScale = stH265Vui.stVuiTimeInfo.u32TimeScale;
        pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag = stH265Vui.stVuiVideoSignal.u8VideoSignalTypePresentFlag;
        pstH265Vui->stVuiVideoSignal.u8VideoFormat = stH265Vui.stVuiVideoSignal.u8VideoFormat;
        pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag = stH265Vui.stVuiVideoSignal.u8VideoFullRangeFlag;
        pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag =
            stH265Vui.stVuiVideoSignal.u8ColourDescriptionPresentFlag;
        pstH265Vui->stVuiVideoSignal.u8ColourPrimaries = stH265Vui.stVuiVideoSignal.u8ColourPrimaries;
        pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics = stH265Vui.stVuiVideoSignal.u8TransferCharacteristics;
        pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients = stH265Vui.stVuiVideoSignal.u8MatrixCoefficients;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(
        14347,
        "chn%u stVuiAspectRatio:(%u %u %u %u %u %u) stVuiTimeInfo:(%u %u %u) stVuiVideoSignal:(%u %u %u %u %u %u %u) s32Ret:0x%x\n",
        VeChn, pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag, pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc,
        pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag, pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag,
        pstH265Vui->stVuiAspectRatio.u16SarWidth, pstH265Vui->stVuiAspectRatio.u16SarHeight,
        pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag, pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick,
        pstH265Vui->stVuiTimeInfo.u32TimeScale, pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag,
        pstH265Vui->stVuiVideoSignal.u8VideoFormat, pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag,
        pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag, pstH265Vui->stVuiVideoSignal.u8ColourPrimaries,
        pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics, pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients,
        s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstJpegParam)
    {
        DBG_ERR(14367, "%s is null pointer\n", "pstJpegParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14368, "chn%u u32Qfactor:%u u32McuPerEcs:%u\n", VeChn, pstJpegParam->u32Qfactor,
              pstJpegParam->u32McuPerEcs);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14370, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14375, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        DBG_ERR(14385, "chn%d type:%d is not JPEG\n", VeChn, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    pstChnRes->stJpegParam = *pstJpegParam;
    pstChnRes->bSetJpegParam = TRUE;

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(14427, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetJpegParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamJpeg_t *pstJpegParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_RcInfo_t stRc;
    int i;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstJpegParam)
    {
        DBG_ERR(14438, "%s is null pointer\n", "pstJpegParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14439, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14441, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14446, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRc, 2);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_JPEG_RC, &stRc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14456, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstJpegParam->u32Qfactor = stRc.stAttrMJPGFixQp.u32Qfactor;
        pstJpegParam->u32McuPerEcs = 0;
        for (i = 0; i < 64; i++)
        {
            pstJpegParam->au8YQt[i] = stRc.stAttrMJPGFixQp.u8YQt[i];
            pstJpegParam->au8CbCrQt[i] = stRc.stAttrMJPGFixQp.u8CbCrQt[i];
        }
        if (pstChnRes->bSetJpegParam)
        {
            memcpy(pstJpegParam->au8YQt, pstChnRes->stJpegParam.au8YQt, sizeof(pstJpegParam->au8YQt));
            memcpy(pstJpegParam->au8CbCrQt, pstChnRes->stJpegParam.au8CbCrQt, sizeof(pstJpegParam->au8CbCrQt));
            if (stRc.eRcMode == E_MHAL_VENC_RC_MODE_JPEGFIXQP)
                pstJpegParam->u32Qfactor = pstChnRes->stJpegParam.u32Qfactor;
        }
        s32Ret = MI_SUCCESS;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14472, "chn%u u32Qfactor:%u u32McuPerEcs:%u s32Ret:0x%x\n", VeChn, pstJpegParam->u32Qfactor,
             pstJpegParam->u32McuPerEcs, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstRcParam)
    {
        DBG_ERR(14482, "%s is null pointer\n", "pstRcParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14483, "chn%u u32RowQpDelta:%u\n", VeChn, pstRcParam->u32RowQpDelta);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14485, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14490, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
        || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E
        || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        pstChnRes->stRcParam = *pstRcParam;
        pstChnRes->bSetRcParam = TRUE;
    }
    else
    {
        DBG_WRN(14500, "chn%u ModType:%d is not support SetRcParam\n", pstChnRes->u32ChnId,
                pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14510, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRcParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcParam_t *pstRcParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_ParamRcInfo_t stParamRcInfo;
    MHAL_VENC_IDX eMhalIndex;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstRcParam)
    {
        DBG_ERR(14521, "%s is null pointer\n", "pstRcParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14522, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14524, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14529, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    switch (pstChnRes->stChnAttr.stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            eMhalIndex = E_MHAL_VENC_264_RC_ADVANCE;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            eMhalIndex = E_MHAL_VENC_265_RC_ADVANCE;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            eMhalIndex = E_MHAL_VENC_JPEG_RC;
            break;
        default:
            DBG_WRN(14549, "chn%d ModType:%d is not support GetRcParam\n", pstChnRes->u32ChnId,
                    pstChnRes->stChnAttr.stVeAttr.eType);
            s32Ret = MI_ERR_VENC_NOT_SUPPORT;
            goto EXIT;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_MJPEGCBR)
        {
            MHAL_VENC_RcInfo_t stRcInfo;

            MHAL_VENC_INIT_PARAM(MHAL_VENC_RcInfo_t, stRcInfo, 2);
            s32Ret = MHAL_VENC_GetParam(pstChnRes, eMhalIndex, &stRcInfo);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(14564, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
                s32Ret = MI_ERR_VENC_UNDEFINED;
                goto EXIT;
            }
            pstRcParam->stParamMjpegCbr.u32MaxQfactor = stRcInfo.stAttrMJPGCbr.u32MaxQfactor;
            pstRcParam->stParamMjpegCbr.u32MinQfactor = stRcInfo.stAttrMJPGCbr.u32MinQfactor;
        }
        else
        {
            DBG_WRN(14575, "chn%u Rc Mode %d is not support\n", pstChnRes->u32ChnId,
                    pstChnRes->stChnAttr.stRcAttr.eRcMode);
            s32Ret = MI_ERR_VENC_UNDEFINED;
            goto EXIT;
        }
    }
    else
    {
        MHAL_VENC_INIT_PARAM(MHAL_VENC_ParamRcInfo_t, stParamRcInfo, 1);
        switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
        {
            case E_MI_VENC_RC_MODE_H264CBR:
                stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264CBR;
                break;
            case E_MI_VENC_RC_MODE_H264VBR:
                stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264VBR;
                break;
            case E_MI_VENC_RC_MODE_H264AVBR:
                stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H264AVBR;
                break;
            case E_MI_VENC_RC_MODE_H265CBR:
                stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265CBR;
                break;
            case E_MI_VENC_RC_MODE_H265VBR:
                stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265VBR;
                break;
            case E_MI_VENC_RC_MODE_H265AVBR:
                stParamRcInfo.eRcMode = E_MHAL_VENC_RC_PARAM_H265AVBR;
                break;
            default:
                DBG_WRN(14610, "chn%d RcMode:%d is not support GetRcParam\n", pstChnRes->u32ChnId,
                        pstChnRes->stChnAttr.stRcAttr.eRcMode);
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                goto EXIT;
        }

        s32Ret = MHAL_VENC_GetParam(pstChnRes, eMhalIndex, &stParamRcInfo);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(14618, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
            s32Ret = MI_ERR_VENC_UNDEFINED;
            goto EXIT;
        }

        switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
        {
            case E_MI_VENC_RC_MODE_H264CBR:
                pstRcParam->stParamH264Cbr.u32MaxQp = stParamRcInfo.stParamH264Cbr.u32MaxQp;
                pstRcParam->stParamH264Cbr.u32MinQp = stParamRcInfo.stParamH264Cbr.u32MinQp;
                pstRcParam->stParamH264Cbr.s32IPQPDelta = stParamRcInfo.stParamH264Cbr.s32IPQPDelta;
                pstRcParam->stParamH264Cbr.u32MaxIQp = stParamRcInfo.stParamH264Cbr.u32MaxIQp;
                pstRcParam->stParamH264Cbr.u32MinIQp = stParamRcInfo.stParamH264Cbr.u32MinIQp;
                pstRcParam->stParamH264Cbr.u32MaxIPProp = stParamRcInfo.stParamH264Cbr.u32MaxIPProp;
                break;
            case E_MI_VENC_RC_MODE_H264VBR:
                pstRcParam->stParamH264VBR.s32IPQPDelta = stParamRcInfo.stParamH264Vbr.s32IPQPDelta;
                pstRcParam->stParamH264VBR.s32ChangePos = stParamRcInfo.stParamH264Vbr.s32ChangePos;
                pstRcParam->stParamH264VBR.u32MaxIQp = stParamRcInfo.stParamH264Vbr.u32MaxIQP;
                pstRcParam->stParamH264VBR.u32MinIQp = stParamRcInfo.stParamH264Vbr.u32MinIQP;
                pstRcParam->stParamH264VBR.u32MaxIPProp = stParamRcInfo.stParamH264Vbr.u32MaxIPProp;
                break;
            case E_MI_VENC_RC_MODE_H264AVBR:
                pstRcParam->stParamH264Avbr.s32IPQPDelta = stParamRcInfo.stParamH264Avbr.s32IPQPDelta;
                pstRcParam->stParamH264Avbr.s32ChangePos = stParamRcInfo.stParamH264Avbr.s32ChangePos;
                pstRcParam->stParamH264Avbr.u32MaxIQp = stParamRcInfo.stParamH264Avbr.u32MaxIQP;
                pstRcParam->stParamH264Avbr.u32MinIQp = stParamRcInfo.stParamH264Avbr.u32MinIQP;
                pstRcParam->stParamH264Avbr.u32MaxIPProp = stParamRcInfo.stParamH264Avbr.u32MaxIPProp;
                pstRcParam->stParamH264Avbr.u32MinStillPercent = stParamRcInfo.stParamH264Avbr.u32MinStillPercent;
                pstRcParam->stParamH264Avbr.u32MaxISize = stParamRcInfo.stParamH264Avbr.u32MaxISize;
                pstRcParam->stParamH264Avbr.u32MaxPSize = stParamRcInfo.stParamH264Avbr.u32MaxPSize;
                pstRcParam->stParamH264Avbr.u32MaxStillQp = stParamRcInfo.stParamH264Avbr.u32MaxStillQp;
                pstRcParam->stParamH264Avbr.u32MotionSensitivity = stParamRcInfo.stParamH264Avbr.u32MotionSensitivity;
                break;
            case E_MI_VENC_RC_MODE_H265CBR:
                pstRcParam->stParamH265Cbr.u32MaxQp = stParamRcInfo.stParamH265Cbr.u32MaxQp;
                pstRcParam->stParamH265Cbr.u32MinQp = stParamRcInfo.stParamH265Cbr.u32MinQp;
                pstRcParam->stParamH265Cbr.s32IPQPDelta = stParamRcInfo.stParamH265Cbr.s32IPQPDelta;
                pstRcParam->stParamH265Cbr.u32MaxIQp = stParamRcInfo.stParamH265Cbr.u32MaxIQp;
                pstRcParam->stParamH265Cbr.u32MinIQp = stParamRcInfo.stParamH265Cbr.u32MinIQp;
                pstRcParam->stParamH265Cbr.u32MaxIPProp = stParamRcInfo.stParamH265Cbr.u32MaxIPProp;
                break;
            case E_MI_VENC_RC_MODE_H265VBR:
                pstRcParam->stParamH265Vbr.s32IPQPDelta = stParamRcInfo.stParamH265Vbr.s32IPQPDelta;
                pstRcParam->stParamH265Vbr.s32ChangePos = stParamRcInfo.stParamH265Vbr.s32ChangePos;
                pstRcParam->stParamH265Vbr.u32MaxIQp = stParamRcInfo.stParamH265Vbr.u32MaxIQP;
                pstRcParam->stParamH265Vbr.u32MinIQp = stParamRcInfo.stParamH265Vbr.u32MinIQP;
                pstRcParam->stParamH265Vbr.u32MaxIPProp = stParamRcInfo.stParamH265Vbr.u32MaxIPProp;
                break;
            case E_MI_VENC_RC_MODE_H265AVBR:
                pstRcParam->stParamH265Avbr.s32IPQPDelta = stParamRcInfo.stParamH265Avbr.s32IPQPDelta;
                pstRcParam->stParamH265Avbr.s32ChangePos = stParamRcInfo.stParamH265Avbr.s32ChangePos;
                pstRcParam->stParamH265Avbr.u32MaxIQp = stParamRcInfo.stParamH265Avbr.u32MaxIQP;
                pstRcParam->stParamH265Avbr.u32MinIQp = stParamRcInfo.stParamH265Avbr.u32MinIQP;
                pstRcParam->stParamH265Avbr.u32MaxIPProp = stParamRcInfo.stParamH265Avbr.u32MaxIPProp;
                pstRcParam->stParamH265Avbr.u32MinStillPercent = stParamRcInfo.stParamH265Avbr.u32MinStillPercent;
                pstRcParam->stParamH265Avbr.u32MaxISize = stParamRcInfo.stParamH265Avbr.u32MaxISize;
                pstRcParam->stParamH265Avbr.u32MaxPSize = stParamRcInfo.stParamH265Avbr.u32MaxPSize;
                pstRcParam->stParamH265Avbr.u32MaxStillQp = stParamRcInfo.stParamH265Avbr.u32MaxStillQp;
                pstRcParam->stParamH265Avbr.u32MotionSensitivity = stParamRcInfo.stParamH265Avbr.u32MotionSensitivity;
                break;
            default:
                DBG_WRN(14686, "chn%d Rc Mode is not support GetRcParam:%d\n", VeChn,
                        pstChnRes->stChnAttr.stRcAttr.eRcMode);
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                break;
        }
    }

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(14693, "chn%u u32RowQpDelta:%u s32Ret:0x%x\n", VeChn, pstRcParam->u32RowQpDelta, s32Ret);
    return s32Ret;
}

inline MI_S32 MI_VENC_IMPL_SetModParam(MI_VENC_ModParam_t *pstModParam)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_GetModParam(MI_VENC_ModParam_t *pstModParam)
{
    return MI_ERR_VENC_NOT_SUPPORT;
}

MI_S32 MI_VENC_IMPL_SetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstRefParam)
    {
        DBG_ERR(14712, "%s is null pointer\n", "pstRefParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14713, "chn%u u32Base:%u u32Enhance:%u bEnablePred:%u\n", VeChn, pstRefParam->u32Base,
              pstRefParam->u32Enhance, pstRefParam->bEnablePred);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14716, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14721, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
        || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        pstChnRes->stRefParam = *pstRefParam;
        pstChnRes->bSetRefParam = TRUE;
        pstChnRes->bSetConfig = TRUE;
    }
    else
    {
        DBG_ERR(14730, "chn%u wrong type:%u\n", pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14741, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRefParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamRef_t *pstRefParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstRefParam)
    {
        DBG_ERR(14750, "%s is null pointer\n", "pstRefParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14751, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14753, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14758, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E
        || pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        pstRefParam->u32Base = pstChnRes->stRefParam.u32Base;
        pstRefParam->u32Enhance = pstChnRes->stRefParam.u32Enhance;
        pstRefParam->bEnablePred = pstChnRes->stRefParam.bEnablePred;
    }
    else
    {
        DBG_ERR(14767, "chn%u wrong type:%u\n", pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14778, "chn%u u32Base:%u u32Enhance:%u bEnablePred:%u s32Ret:0x%x\n", VeChn, pstRefParam->u32Base,
             pstRefParam->u32Enhance, pstRefParam->bEnablePred, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_Rect_t stRect;
    MI_VENC_DevRes_t *pstDevRes = NULL;
    MI_VENC_Dev_e eDevType;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstCropCfg)
    {
        DBG_ERR(14791, "%s is null pointer\n", "pstCropCfg");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14792, "chn%u bEnable stRect:(%u %u %u %u)\n", VeChn, pstCropCfg->bEnable, pstCropCfg->stRect.u32Left,
              pstCropCfg->stRect.u32Top, pstCropCfg->stRect.u32Width, pstCropCfg->stRect.u32Height);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14796, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14801, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    pstDevRes = pstChnRes->pstDevRes;
    if (!pstDevRes)
    {
        DBG_ERR(14810, "chn%u dev is NULL\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_NOTREADY;
        goto EXIT;
    }

    eDevType = _MI_VENC_MappingModType(pstChnRes->stChnAttr.stVeAttr.eType);
    if (eDevType == E_MI_VENC_DEV_MAX)
    {
        DBG_ERR(14819, "chn%u dev type:%u error.\n", pstChnRes->u32ChnId, eDevType);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }

    if (pstCropCfg->bEnable)
    {
        stRect = pstCropCfg->stRect;
    }
    else
    {
        stRect.u32Left = 0;
        stRect.u32Top = 0;
        stRect.u32Width = *pstChnRes->stCtx.pu32W;
        stRect.u32Height = *pstChnRes->stCtx.pu32H;
    }

    if (!pstDevRes->astAlign[eDevType].u32AlignCropW || !pstDevRes->astAlign[eDevType].u32AlignCropH
        || !pstDevRes->astAlign[eDevType].u32AlignCropX || !pstDevRes->astAlign[eDevType].u32AlignCropY)
    {
        DBG_ERR(14839, "The crop of this chn%d is not set\n", VeChn);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    if (stRect.u32Width & (pstDevRes->astAlign[eDevType].u32AlignCropW - 1))
    {
        DBG_ERR(14846, "chn%u u32Width:%u should be a multiple of %d.\n", pstChnRes->u32ChnId, stRect.u32Width,
                pstDevRes->astAlign[eDevType].u32AlignCropW);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (stRect.u32Height & (pstDevRes->astAlign[eDevType].u32AlignCropH - 1))
    {
        DBG_ERR(14854, "chn%u u32Height:%u should be a multiple of %d.\n", pstChnRes->u32ChnId, stRect.u32Height,
                pstDevRes->astAlign[eDevType].u32AlignCropH);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (stRect.u32Left & (pstDevRes->astAlign[eDevType].u32AlignCropX - 1))
    {
        DBG_ERR(14862, "chn%u u32Left:%u should be a multiple of %d.\n", pstChnRes->u32ChnId, stRect.u32Left,
                pstDevRes->astAlign[eDevType].u32AlignCropX);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (stRect.u32Top & (pstDevRes->astAlign[eDevType].u32AlignCropY - 1))
    {
        DBG_ERR(14870, "chn%u u32Top:%u should be a multiple of %d.\n", pstChnRes->u32ChnId, stRect.u32Top,
                pstDevRes->astAlign[eDevType].u32AlignCropY);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }

    pstChnRes->stCrop.bEnable = pstCropCfg->bEnable;
    pstChnRes->stCrop.stRect = stRect;
    pstChnRes->bSetCrop = TRUE;
    pstChnRes->bSetConfig = TRUE;

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(14883, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetCrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CropCfg_t *pstCropCfg)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_VENC_CropCfg_t stCropCfg;
    MHAL_VENC_IDX eType;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstCropCfg)
    {
        DBG_ERR(14894, "%s is null pointer\n", "pstCropCfg");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14895, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14897, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14902, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    eType = _astMhalModuleCfg[pstChnRes->stChnAttr.stVeAttr.eType].eCrop;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_CropCfg_t, stCropCfg, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, eType, &stCropCfg);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(14914, "chn%u get param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstCropCfg->bEnable = TRUE;
        if (stCropCfg.stRect.u32X == 0 && stCropCfg.stRect.u32Y == 0 && stCropCfg.stRect.u32W == *pstChnRes->stCtx.pu32W
            && stCropCfg.stRect.u32H == *pstChnRes->stCtx.pu32H)
        {
            pstCropCfg->bEnable = FALSE;
        }
        pstCropCfg->stRect.u32Left = stCropCfg.stRect.u32X;
        pstCropCfg->stRect.u32Top = stCropCfg.stRect.u32Y;
        pstCropCfg->stRect.u32Width = stCropCfg.stRect.u32W;
        pstCropCfg->stRect.u32Height = stCropCfg.stRect.u32H;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(14934, "chn%u bEnable stRect:(%u %u %u %u) s32Ret:0x%x\n", VeChn, pstCropCfg->bEnable,
             pstCropCfg->stRect.u32Left, pstCropCfg->stRect.u32Top, pstCropCfg->stRect.u32Width,
             pstCropCfg->stRect.u32Height, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstFrmLostParam)
    {
        DBG_ERR(14945, "%s is null pointer\n", "pstFrmLostParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(14946, "chn%u bFrmLostOpen:%u u32FrmLostBpsThr:%u eFrmLostMode:%u u32EncFrmGaps:%u\n", VeChn,
              pstFrmLostParam->bFrmLostOpen, pstFrmLostParam->u32FrmLostBpsThr, pstFrmLostParam->eFrmLostMode,
              pstFrmLostParam->u32EncFrmGaps);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(14950, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(14955, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstFrmLostParam->eFrmLostMode != E_MI_VENC_FRMLOST_NORMAL)
    {
        DBG_ERR(14966, "chn%u only E_MI_VENC_FRMLOST_NORMAL is supported, mode:%u\n", pstChnRes->u32ChnId,
                pstFrmLostParam->eFrmLostMode);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_MJPEGFIXQP)
    {
        DBG_ERR(14977, "chn%u MJPEG FIX QP is unsupported\n", pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    pstChnRes->stFrameLost = *pstFrmLostParam;
    memset(&pstChnRes->stFLCtx, 0, sizeof(pstChnRes->stFLCtx));
    pstChnRes->stFLCtx.u32IFrmThr = 0xFFFFFFFF;
    pstChnRes->stFLCtx.u32PFrmThr = 0xFFFFFFFF;
    {
        int i;
        MI_U32 u32MaxBytes = 0xFFFFFFFF / (frm_lost_win * 2);

        for (i = 0; i < frm_lost_win; i++)
        {
            pstChnRes->stFLCtx.u32FrmBytes[i] = u32MaxBytes;
            pstChnRes->stFLCtx.u32WindowBytes += u32MaxBytes;
        }
    }

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(15003, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetFrameLostStrategy(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ParamFrameLost_t *pstFrmLostParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstFrmLostParam)
    {
        DBG_ERR(15012, "%s is null pointer\n", "pstFrmLostParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15013, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15015, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15020, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    *pstFrmLostParam = pstChnRes->stFrameLost;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15029, "chn%u bFrmLostOpen:%u u32FrmLostBpsThr:%u eFrmLostMode:%u u32EncFrmGaps:%u s32Ret:0x%x\n", VeChn,
             pstFrmLostParam->bFrmLostOpen, pstFrmLostParam->u32FrmLostBpsThr, pstFrmLostParam->eFrmLostMode,
             pstFrmLostParam->u32EncFrmGaps, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_FrameCfg_t stFrame;

    if (!pstSuperFrmParam)
    {
        DBG_ERR(15041, "%s is null pointer\n", "pstSuperFrmParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15042, "chn%u eSuperFrmMode:%u u32SuperIFrmBitsThr:%u u32SuperPFrmBitsThr:%u u32SuperBFrmBitsThr:%u\n",
              VeChn, pstSuperFrmParam->eSuperFrmMode, pstSuperFrmParam->u32SuperIFrmBitsThr,
              pstSuperFrmParam->u32SuperPFrmBitsThr, pstSuperFrmParam->u32SuperBFrmBitsThr);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15046, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15052, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstSuperFrmParam->eSuperFrmMode >= E_MI_VENC_SUPERFRM_MAX)
    {
        DBG_ERR(15060, "chn%u unsupported mode:%u\n", pstChnRes->u32ChnId, pstSuperFrmParam->eSuperFrmMode);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    pstChnRes->stSuperFrame = *pstSuperFrmParam;
    MHAL_VENC_INIT_PARAM(MHAL_VENC_FrameCfg_t, stFrame, 1);
    if (_eCurrChipIdx >= E_MI_SYS_CHIP_IDX_I6E)
    {
        switch (pstSuperFrmParam->eSuperFrmMode)
        {
            case E_MI_VENC_SUPERFRM_REENCODE:
                stFrame.s8QpOffset = reencode_dqp;
                stFrame.u32IFrmSizeThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr * 9 / 10;
                stFrame.u32PFrmSizeThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr * 9 / 10;
                s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(15080, "Unable to set frame cfg at chn%u err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
                    s32Ret = MI_ERR_VENC_UNDEFINED;
                    goto EXIT;
                }
                break;
            case E_MI_VENC_SUPERFRM_DISCARD:
                break;
            default:
                s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_FRAME_CFG, &stFrame);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(15099, "Unable to set frame cfg at chn%d err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
                    s32Ret = MI_ERR_VENC_UNDEFINED;
                    goto EXIT;
                }
                break;
        }
    }

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(15115, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetSuperFrameCfg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SuperFrameCfg_t *pstSuperFrmParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstSuperFrmParam)
    {
        DBG_ERR(15124, "%s is null pointer\n", "pstSuperFrmParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15125, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15127, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15132, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    *pstSuperFrmParam = pstChnRes->stSuperFrame;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15142,
             "chn%u eSuperFrmMode:%u u32SuperIFrmBitsThr:%u u32SuperPFrmBitsThr:%u u32SuperBFrmBitsThr:%u s32Ret:0x%x\n",
             VeChn, pstSuperFrmParam->eSuperFrmMode, pstSuperFrmParam->u32SuperIFrmBitsThr,
             pstSuperFrmParam->u32SuperPFrmBitsThr, pstSuperFrmParam->u32SuperBFrmBitsThr, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!peRcPriority)
    {
        DBG_ERR(15153, "%s is null pointer\n", "peRcPriority");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15154, "chn%u eRcPriority:%u\n", VeChn, *peRcPriority);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15156, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15161, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (*peRcPriority != E_MI_VENC_RC_PRIORITY_BITRATE_FIRST && *peRcPriority != E_MI_VENC_RC_PRIORITY_FRAMEBITS_FIRST)
    {
        DBG_ERR(15169, "chn%u wrong priority:%u\n", pstChnRes->u32ChnId, *peRcPriority);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    else
    {
        if (pstChnRes->stCtx.u32TargetBitrate == 0)
        {
            DBG_WRN(15177, "Set RC priority under Fixed QP!\n");
        }
        pstChnRes->eRcPriority = *peRcPriority;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15184, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetRcPriority(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcPriority_e *peRcPriority)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!peRcPriority)
    {
        DBG_ERR(15193, "%s is null pointer\n", "peRcPriority");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_EXIT(15194, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15196, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15201, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    *peRcPriority = pstChnRes->eRcPriority;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15211, "chn%u eRcPriority:%u s32Ret:0x%x\n", VeChn, *peRcPriority, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetChnDevid(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 *pu32Devid)
{
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pu32Devid)
    {
        DBG_ERR(15219, "%s is null pointer\n", "pu32Devid");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15220, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15222, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15227, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    if (!pstChnRes->pstDevRes)
    {
        DBG_ERR(15233, "chn%u dev is NULL\n", pstChnRes->u32ChnId);
        return MI_ERR_VENC_NULL_PTR;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    *pu32Devid = pstChnRes->pstDevRes->u32DevId;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15243, "chn%u u32Devid:%u\n", VeChn, *pu32Devid);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_SetInputSourceConfig(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_InputSourceConfig_t *pstInputSourceConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pstInputSourceConfig)
    {
        DBG_ERR(15252, "%s is null pointer\n", "pstInputSourceConfig");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15253, "chn%u eInputSrcBufferMode:%u\n", VeChn, pstInputSourceConfig->eInputSrcBufferMode);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15255, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15260, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (pstChnRes->bStart)
    {
        DBG_ERR(15268, "Please call this api before MI_VENC_StartRecvPic/MI_VENC_StartRecvPicEx for chn%u\n",
                pstChnRes->u32ChnId);
        s32Ret = MI_ERR_VENC_NOT_CONFIG;
        goto EXIT;
    }

    if (pstInputSourceConfig->eInputSrcBufferMode >= E_MI_VENC_INPUT_MODE_MAX
        || (!hw_autosync && _MI_VENC_IsInputHwAutoSyncMode(pstInputSourceConfig->eInputSrcBufferMode)))
    {
        DBG_ERR(15275, "chn%u unsupported mode:%u\n", pstChnRes->u32ChnId, pstInputSourceConfig->eInputSrcBufferMode);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto EXIT;
    }

    if (!_MI_VENC_IsInputRingBufMode(pstInputSourceConfig->eInputSrcBufferMode))
        _MI_VENC_ReleaseRingChn(pstChnRes);

    if (pstInputSourceConfig->eInputSrcBufferMode != E_MI_VENC_INPUT_MODE_HW_AUTO_SYNC)
    {
        if (_MI_VENC_IsInputRingBufMode(pstInputSourceConfig->eInputSrcBufferMode))
        {
            if (pstChnRes->pstDevRes->u32RingChnBitmap && pstChnRes->pstDevRes->u32RingChnBitmap != (1 << VeChn))
            {
                DBG_ERR(15287, "Cannot create more than one ring channel\n");
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                goto EXIT;
            }
            if (_MI_VENC_IsRingSliceSplit(pstChnRes, pstChnRes->bSplitEnable, TRUE))
            {
                s32Ret = MI_ERR_VENC_NOT_SUPPORT;
                goto EXIT;
            }
            if (pstChnRes->pstDevRes->u32RingChnBitmap != (1 << VeChn))
            {
                pstChnRes->pstDevRes->u32RingChnBitmap |= (1 << VeChn);
            }
        }
    }

    pstChnRes->stInputSourceConfig.eInputSrcBufferMode = pstInputSourceConfig->eInputSrcBufferMode;
    DBG_INFO(15298, "eInputSrcBufferMode=%d\n", pstChnRes->stInputSourceConfig.eInputSrcBufferMode);

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(15301, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetAvailableCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(15309, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15311, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15315, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    while (pstChnRes->bCreate)
    {
        CamOsTsemDown(&pstChnRes->semLock);
        if (CamOsAtomicRead(&pstChnRes->stCustMap[0].u32RefCnt) == 0)
        {
            CamOsTsemUp(&pstChnRes->semLock);
            *pPhyAddr = pstChnRes->stCustMap[0].phyAddr;
            break;
        }
        else if (CamOsAtomicRead(&pstChnRes->stCustMap[1].u32RefCnt) == 0)
        {
            CamOsTsemUp(&pstChnRes->semLock);
            *pPhyAddr = pstChnRes->stCustMap[1].phyAddr;
            break;
        }
        else
        {
            CamOsTsemUp(&pstChnRes->semLock);
            pstChnRes->bSetCusMap = TRUE;
            DBG_DEBUG(15338, "wait CustMapWaitqueue be wakeup\n");
            CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
            DBG_DEBUG(15340, "CustMapWaitqueue wakeup done\n");
        }
    }

    DBG_EXIT(15344, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_ApplyCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY phyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    DBG_ENTER(15353, "chn%u phyAddr:0x%llx\n", VeChn, phyAddr);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15355, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15360, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    if (phyAddr == pstChnRes->stCustMap[0].phyAddr)
    {
        pstChnRes->stCustMap[1].bAvailable = FALSE;
        pstChnRes->stCustMap[0].bAvailable = TRUE;
        pstChnRes->bSetCusMap = TRUE;
    }
    else if (phyAddr == pstChnRes->stCustMap[1].phyAddr)
    {
        pstChnRes->stCustMap[0].bAvailable = FALSE;
        pstChnRes->stCustMap[1].bAvailable = TRUE;
        pstChnRes->bSetCusMap = TRUE;
    }
    else
    {
        DBG_ERR(15385, "chn%u apply addr invalid:%llx, cust map (0):%llx, (1):%llx\n", pstChnRes->u32ChnId, phyAddr,
                pstChnRes->stCustMap[0].phyAddr, pstChnRes->stCustMap[1].phyAddr);
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15390, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetLastHistoStaticInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_FrameHistoStaticInfo_t *pFrameHistoStaticInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;

    if (!pFrameHistoStaticInfo)
    {
        DBG_ERR(15399, "%s is null pointer\n", "pFrameHistoStaticInfo");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15400, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15402, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15407, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    pFrameHistoStaticInfo->u8PicSkip = 0;
    pFrameHistoStaticInfo->u16PicType = 0;
    pFrameHistoStaticInfo->u32PicPoc = 0;
    pFrameHistoStaticInfo->u32PicSliNum = 0;
    pFrameHistoStaticInfo->u32PicNumIntra = pstChnRes->u32PicNumIntra;
    pFrameHistoStaticInfo->u32PicNumMerge = pstChnRes->u32PicNumMerge;
    pFrameHistoStaticInfo->u32PicNumSkip = pstChnRes->u32PicNumSkip;
    pFrameHistoStaticInfo->u32PicAvgCtuQp = 0;
    pFrameHistoStaticInfo->u32PicByte = 0;
    pFrameHistoStaticInfo->u32GopPicIdx = 0;
    pFrameHistoStaticInfo->u32PicNum = 0;
    pFrameHistoStaticInfo->u32PicDistLow = 0;
    pFrameHistoStaticInfo->u32PicDistHigh = 0;
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15430, "chn%u u32PicNumIntra:%u u32PicNumMerge:%u u32PicNumSkip:%u s32Ret:0x%x\n", VeChn,
             pFrameHistoStaticInfo->u32PicNumIntra, pFrameHistoStaticInfo->u32PicNumMerge,
             pFrameHistoStaticInfo->u32PicNumSkip, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_AllocCustomMaps(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_PHY *pPhyAddr, MI_U32 *pu32MaxSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32MaxSize;
    MI_U32 u32CustMapIndex;
    MI_PHY phyAddr = 0;
    char szBufName[32] = {0};

    if (!pPhyAddr)
    {
        DBG_ERR(15445, "%s is null pointer\n", "pPhyAddr");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pu32MaxSize)
    {
        DBG_ERR(15446, "%s is null pointer\n", "pu32MaxSize");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15447, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15449, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15454, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    u32MaxSize = (pstChnRes->eDevType == E_MI_VENC_DEV_H264)
                     ? ((*pstChnRes->stCtx.pu32MaxW + 15) >> 4) * ((*pstChnRes->stCtx.pu32MaxH + 15) >> 4)
                     : ((pstChnRes->eDevType == E_MI_VENC_DEV_H265)
                            ? ((*pstChnRes->stCtx.pu32MaxW + 63) >> 6) * ((*pstChnRes->stCtx.pu32MaxH + 63) >> 6) * 4
                            : 0);
    DBG_INFO(15461, "H264E u32MaxWidth %d u32MaxHeight %d u32MaxSize %d \n", *pstChnRes->stCtx.pu32MaxW,
             *pstChnRes->stCtx.pu32MaxH, u32MaxSize);
    if (u32MaxSize == 0)
    {
        DBG_ERR(15466, "chn%d type[%d] Get cust map size error\n", pstChnRes->u32ChnId, pstChnRes->eDevType);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto EXIT;
    }

    for (u32CustMapIndex = 0; u32CustMapIndex < 2; u32CustMapIndex++)
    {
        if (pstChnRes->stCustMap[u32CustMapIndex].phyAddr == 0)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, u32CustMapIndex);
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, VeChn, NULL, (MI_U8 *)szBufName,
                                                   u32MaxSize, &phyAddr, FALSE);
            if (s32Ret == MI_SUCCESS)
            {
                pstChnRes->stCustMap[u32CustMapIndex].phyAddr = phyAddr;
                pstChnRes->stCustMap[u32CustMapIndex].pVirAddr = mi_sys_Vmap(phyAddr, u32MaxSize, FALSE);
                pstChnRes->stCustMap[u32CustMapIndex].bAvailable = FALSE;
                CamOsAtomicSet(&pstChnRes->stCustMap[u32CustMapIndex].u32RefCnt, 0);
                pPhyAddr[u32CustMapIndex] = phyAddr;
                memset(pstChnRes->stCustMap[u32CustMapIndex].pVirAddr, 0x20, u32MaxSize);
            }
            else
            {
                DBG_ERR(15490, "chn%u mi_sys_PrivateDevChnHeapAlloc err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
                s32Ret = MI_ERR_VENC_NOT_CONFIG;
                goto EXIT;
            }
        }
        else
        {
            pPhyAddr[u32CustMapIndex] = pstChnRes->stCustMap[u32CustMapIndex].phyAddr;
        }
    }
    *pu32MaxSize = u32MaxSize;

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(15505, "chn%u u32MaxSize:0x%x s32Ret:0x%x\n", VeChn, *pu32MaxSize, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetAdvCustRcAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnAttr_t *pstAttr = NULL;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_IDX eMhalIndex;
    MHAL_VENC_RoiCfg_t stRoiCfg;

    if (!pstAdvCustRcAttr)
    {
        DBG_ERR(15517, "%s is null pointer\n", "pstAdvCustRcAttr");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15518, "chn%u bEnableQPMap:%u bAbsQP:%u bEnableModeMap:%u bEnabelHistoStaticInfo:%u\n", VeChn,
              pstAdvCustRcAttr->bEnableQPMap, pstAdvCustRcAttr->bAbsQP, pstAdvCustRcAttr->bEnableModeMap,
              pstAdvCustRcAttr->bEnabelHistoStaticInfo);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15522, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15527, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_RoiCfg_t, stRoiCfg, 2);
    pstAttr = &pstChnRes->stChnAttr;

    if (pstChnRes->bEnableQpMap != pstAdvCustRcAttr->bEnableQPMap
        || pstChnRes->bEnableModeMap != pstAdvCustRcAttr->bEnableModeMap)
    {
        stRoiCfg.eRoiMode = E_MHAL_VENC_ROI_MODE_QPMAP;
        stRoiCfg.stAttrQpMap.bEnable = pstAdvCustRcAttr->bEnableQPMap;
        stRoiCfg.stAttrQpMap.bAbsQp = pstAdvCustRcAttr->bAbsQP;
        stRoiCfg.stAttrQpMap.bEnableMode = pstAdvCustRcAttr->bEnableModeMap;

        if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            eMhalIndex = E_MHAL_VENC_264_ROI;
        }
        else if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
        {
            eMhalIndex = E_MHAL_VENC_265_ROI;
        }
        else
        {
            DBG_ERR(15557, "Only H.264/H.265 are supported.\n");
            s32Ret = MI_ERR_VENC_NOT_PERM;
            goto EXIT;
        }

        s32Ret = MHAL_VENC_SetParam(pstChnRes, eMhalIndex, &stRoiCfg);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(15565, "chn%u set param err:0x%x.\n", pstChnRes->u32ChnId, s32Ret);
            s32Ret = MI_ERR_VENC_UNDEFINED;
            goto EXIT;
        }

        pstChnRes->bEnabelHistoStaticInfo = pstAdvCustRcAttr->bEnabelHistoStaticInfo;
        pstChnRes->bEnableQpMap = pstAdvCustRcAttr->bEnableQPMap;
        pstChnRes->bAbsQp = pstAdvCustRcAttr->bAbsQP;
        pstChnRes->bEnableModeMap = pstAdvCustRcAttr->bEnableModeMap;
        DBG_INFO(15575, "bEnableQPMap:%d bAbsQp:%d bEnableModeMap:%d bEnabelHistoStaticInfo:%d\n",
                 stRoiCfg.stAttrQpMap.bEnable, stRoiCfg.stAttrQpMap.bAbsQp, stRoiCfg.stAttrQpMap.bEnableMode,
                 pstChnRes->bEnabelHistoStaticInfo);
    }

EXIT:
    CamOsTsemUp(&pstChnRes->semLock);
    DBG_EXIT(15581, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_FreeCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32CustMapIndex;

    DBG_ENTER(15591, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15593, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15598, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    for (u32CustMapIndex = 0; u32CustMapIndex < 2; u32CustMapIndex++)
    {
        pstChnRes->stCustMap[u32CustMapIndex].bAvailable = FALSE;
    }

    if (pstChnRes->bStart)
    {
        pstChnRes->bSetCusMap = TRUE;
        CamOsTsemUp(&pstChnRes->semLock);
        CamOsConditionTimedWait(&pstChnRes->CustMapWaitqueue, !pstChnRes->bSetCusMap, 100);
        CamOsTsemDown(&pstChnRes->semLock);
    }

    s32Ret = _MI_VENC_FreeCustMap(pstChnRes);
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15622, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetSmartDetInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_SmartDetInfo_t *pstSmartDetInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_MD_INFO_t stMDInfo;

    if (!pstSmartDetInfo)
    {
        DBG_ERR(15632, "%s is null pointer\n", "pstSmartDetInfo");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15633, "chn%u eSmartDetType:%u u8ProtectFrmNum:%u\n", VeChn, pstSmartDetInfo->eSmartDetType,
              pstSmartDetInfo->u8ProtectFrmNum);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15635, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15641, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_MD_INFO_t, stMDInfo, 2);
    memcpy(stMDInfo.u16SadRangeRatio, pstSmartDetInfo->stMdInfo.u16SadRangeRatio, sizeof(stMDInfo.u16SadRangeRatio));
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_MD_INFO, &stMDInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(15653, "chn%u MHAL_VENC_SetParam err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else if (pstChnRes->stDbgFsChnInfo.s32SedType == 2 && pstChnRes->stDbgFsChnInfo.bSedInfo)
    {
        DBG_ERR(15660, "chn%u,sad[0]=%2d,sad[1]=%2d, sad[2]=%d\n", pstChnRes->u32ChnId,
                pstSmartDetInfo->stMdInfo.u16SadRangeRatio[0], pstSmartDetInfo->stMdInfo.u16SadRangeRatio[1],
                pstSmartDetInfo->stMdInfo.u16SadRangeRatio[2]);
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15665, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_SetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_IntraRefresh_t stFrameInterFresh;

    if (!pstIntraRefresh)
    {
        DBG_ERR(15675, "%s is null pointer\n", "pstIntraRefresh");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15676, "chn%u bEnable:%u u32RefreshLineNum:%u u32ReqIQp:%u\n", VeChn, pstIntraRefresh->bEnable,
              pstIntraRefresh->u32RefreshLineNum, pstIntraRefresh->u32ReqIQp);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15679, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15684, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_IntraRefresh_t, stFrameInterFresh, 1);
    stFrameInterFresh.bEnable = pstIntraRefresh->bEnable;
    stFrameInterFresh.u32RefreshLineNum = pstIntraRefresh->u32RefreshLineNum;
    stFrameInterFresh.u32ReqIQp = pstIntraRefresh->u32ReqIQp;
    s32Ret = MHAL_VENC_SetParam(pstChnRes, E_MHAL_VENC_INTRA_REFRESH, &stFrameInterFresh);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(15698, "chn%u MHAL_VENC_SetParam err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15705, "chn%u s32Ret:0x%x\n", VeChn, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_GetIntraRefresh(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IntraRefresh_t *pstIntraRefresh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_ChnRes_t *pstChnRes = NULL;
    MHAL_VENC_IntraRefresh_t stIntraRefresh;

    if (!pstIntraRefresh)
    {
        DBG_ERR(15715, "%s is null pointer\n", "pstIntraRefresh");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15716, "chn%u\n", VeChn);

    if (VeChn < 0 || VeChn >= VENC_MAX_CHN_NUM)
    {
        DBG_ERR(15718, "chn%u is invalid\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = _MI_VENC_GetChnResHandle(VeDev, VeChn);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(15723, "chn%d is not created.\n", VeChn);
        return MI_ERR_VENC_UNEXIST;
    }

    CamOsTsemDown(&pstChnRes->semLock);
    MHAL_VENC_INIT_PARAM(MHAL_VENC_IntraRefresh_t, stIntraRefresh, 1);
    s32Ret = MHAL_VENC_GetParam(pstChnRes, E_MHAL_VENC_INTRA_REFRESH, &stIntraRefresh);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(15732, "chn%u MHAL_VENC_SetParam err:0x%x\n", pstChnRes->u32ChnId, s32Ret);
        s32Ret = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
        pstIntraRefresh->bEnable = stIntraRefresh.bEnable;
        pstIntraRefresh->u32RefreshLineNum = stIntraRefresh.u32RefreshLineNum;
        pstIntraRefresh->u32ReqIQp = stIntraRefresh.u32ReqIQp;
    }
    CamOsTsemUp(&pstChnRes->semLock);

    DBG_EXIT(15743, "chn%u bEnable:%u u32RefreshLineNum:%u u32ReqIQp:%u s32Ret:0x%x\n", VeChn, pstIntraRefresh->bEnable,
             pstIntraRefresh->u32RefreshLineNum, pstIntraRefresh->u32ReqIQp, s32Ret);
    return s32Ret;
}

static MI_S32 _MI_VENC_InitDev(MI_U32 u32DevId, MI_VENC_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VENC_DevRes_t *pstDevRes = &_stModRes.astDevRes[u32DevId];
    MI_U32 i;

    memset(pstDevRes, 0, sizeof(MI_VENC_DevRes_t));
    if (u32DevId == E_MI_VENC_DEV_ID_JPEG)
    {
        pstDevRes->u32DevMaxWidth = max_jpe_width;
        pstDevRes->u32DevMaxHeight = max_jpe_height;
    }
    else
    {
        pstDevRes->u32DevMaxWidth = max_width ? max_width : max_h26x_width;
        pstDevRes->u32DevMaxHeight = max_height ? max_height : max_h26x_height;
    }

    if (pstInitParam->u32MaxWidth > pstDevRes->u32DevMaxWidth || pstInitParam->u32MaxHeight > pstDevRes->u32DevMaxHeight)
    {
        DBG_WRN(15774, "dev%u limit %ux%u is above the module parameters, %ux%u is used\n", u32DevId,
                pstInitParam->u32MaxWidth, pstInitParam->u32MaxHeight, pstDevRes->u32DevMaxWidth, pstDevRes->u32DevMaxHeight);
    }

    s32Ret = _MI_VENC_CreateDevice(u32DevId);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    for (i = 0; i < sizeof(_astDbgFsCmds) / sizeof(_astDbgFsCmds[0]); i++)
    {
        if (!pstDevRes->bInit)
            break;
        mi_sys_RegistCommand(_astDbgFsCmds[i].szName, _astDbgFsCmds[i].u8MaxArgc, _astDbgFsCmds[i].fpExecCmd, pstDevRes->hMiDev);
        if (_astDbgFsCmds[i].ppstSelf)
        {
            *_astDbgFsCmds[i].ppstSelf = &_astDbgFsCmds[i];
        }
    }

    pstDevRes->bInitDev = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_VENC_IMPL_InitDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_ERR_VENC_NOT_PERM;
    MI_U32 u32DevId;

    if (!pstInitParam)
    {
        DBG_ERR(15752, "%s is null pointer\n", "pstInitParam");
        return MI_ERR_VENC_NULL_PTR;
    }
    DBG_ENTER(15753, "init dev%d\n", VeDev);

    if (_eCurrChipIdx > E_MI_SYS_CHIP_IDX_P3)
    {
        DBG_WRN(15763, "unknow chip:%d\n", _eCurrChipIdx);
        return MI_ERR_VENC_NOT_SUPPORT;
    }

    if (VeDev != MI_VENC_DEV_ANY && !_MI_VENC_HasDevice(VeDev))
        return MI_SUCCESS;

    for (u32DevId = 0; u32DevId < ARRAY_SIZE(_stModRes.astDevRes); u32DevId++)
    {
        if ((VeDev != MI_VENC_DEV_ANY && u32DevId != VeDev) || !_MI_VENC_HasDevice(u32DevId))
            continue;
        if (_stModRes.astDevRes[u32DevId].bInitDev)
        {
            DBG_WRN(15757, "dev%u has already init\n", u32DevId);
            continue;
        }
        s32Ret = _MI_VENC_InitDev(u32DevId, pstInitParam);
        if (s32Ret != MI_SUCCESS)
            break;
    }

    DBG_EXIT(15812, "init dev%d s32Ret:0x%x\n", VeDev, s32Ret);
    return s32Ret;
}

MI_S32 MI_VENC_IMPL_DeInitDev(MI_VENC_DEV VeDev)
{
    MI_S32 s32Ret = MI_ERR_VENC_NOT_PERM;
    MI_U32 u32DevId;

    DBG_ENTER(15824, "deinit dev%d\n", VeDev);

    for (u32DevId = 0; u32DevId < ARRAY_SIZE(_stModRes.astDevRes); u32DevId++)
    {
        if ((VeDev != MI_VENC_DEV_ANY && u32DevId != VeDev) || !_stModRes.astDevRes[u32DevId].bInitDev)
            continue;
        s32Ret = _MI_VENC_DestroyDevice(u32DevId);
        if (s32Ret != MI_SUCCESS)
            break;
        _stModRes.astDevRes[u32DevId].bInitDev = FALSE;
    }

    DBG_EXIT(15835, "deinit dev%d s32Ret:0x%x\n", VeDev, s32Ret);
    return s32Ret;
}
