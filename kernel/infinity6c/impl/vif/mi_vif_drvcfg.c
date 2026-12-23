#ifdef MI_VIF_IMPL_C

static inline MS_S32 _MI_VIF_DRVCFG_MiSysAlloc(MHal_VIF_DEV DevId, MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_U8 u8GroupId      = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_U8 u8DevIdInGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;

    MI_VIF_BUGON(31, !phyAddr);

    if (pu8Name)
    {
        return mi_sys_PrivateDevChnHeapAlloc(g_pstVifModRes->stGroupRes[u8GroupId].stDevRes[u8DevIdInGroup].hMiDev, 0, NULL, pu8Name, u32Size,
                                             phyAddr, FALSE);
    }
    else
    {
        return mi_sys_PrivateDevChnHeapAlloc(g_pstVifModRes->stGroupRes[u8GroupId].stDevRes[u8DevIdInGroup].hMiDev, 0, NULL,
                                             (MI_U8 *)"vif-mhal", u32Size, phyAddr, FALSE);
    }
}

static MS_S32 _MI_VIF_DRVCFG_MiSysFree(MHal_VIF_DEV DevId, MS_PHYADDR phyAddr)
{
    MI_U8 u8GroupId      = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_U8 u8DevIdInGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;

    return mi_sys_PrivateDevChnHeapFree(g_pstVifModRes->stGroupRes[u8GroupId].stDevRes[u8DevIdInGroup].hMiDev, 0, phyAddr);
}

static inline MS_S32 _MI_VIF_DRVCFG_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_VIF_BUGON(55, !pVirtAddr);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static void *_MI_VIF_DRVCFG_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static inline void _MI_VIF_DRVCFG_MiSysUnMap(void *pVirtAddr)
{
    MI_VIF_BUGON(67, !pVirtAddr);

    mi_sys_UnVmap(pVirtAddr);
}

inline MI_S32 MI_VIF_DRVCFG_GetInputMask(MI_U32 u32DevId, MI_BOOL *pbVifMask)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_POINTER(75, pbVifMask);

    if (MHal_VIF_GetInputMask(u32DevId, pbVifMask) != MHAL_SUCCESS)
    {
        DBG_ERR(79, "MHal_VIF_GetInputMask fail u32DevId %d, mask %d\n", u32DevId, *pbVifMask);
        s32Ret = -1;
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_InputMask(MI_VIF_DEV DevId, MI_BOOL bVifMask)
{
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_S32                  s32Ret        = MI_SUCCESS;

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32                  u32SubDevId    = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;

        if (bVifMask == TRUE)
        {
            if (MHal_VIF_InputMask(pstSubDevRes->u32FifoBindDevId, TRUE) != MHAL_SUCCESS)
            {
                DBG_WRN(110, "MHal_VIF_InputMask, vif dev %d mask fail\n", u32SubDevId);
                return -1;
            }
        }
        else if (bVifMask == FALSE && pstSubDevRes->bNeedVifUnmask == TRUE)
        {
            if (MHal_VIF_InputMask(pstSubDevRes->u32FifoBindDevId, FALSE) != MHAL_SUCCESS)
            {
                DBG_WRN(120, "MHal_VIF_InputMask vif dev %d unmask fail\n", u32SubDevId);
                return -1;
            }
            pstSubDevRes->bNeedVifUnmask = FALSE;
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_PipeCfg(MI_VIF_DEV DevId, MI_BOOL bEnablePipe)
{
    MI_S32                  s32Ret        = MI_SUCCESS;
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr    = NULL;
        MHal_VIF_PipeCfg_t     *pstPipeCfg     = NULL;
        MI_U32                  u32SubDevId    = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;

        if (!bEnablePipe)
        {
            MI_U32 u32PipeId = pstSubDevRes->u32PipeId;

            if (u32PipeId >= MI_VIF_MAX_PIPE_NUM)
            {
                continue;
            }

            pstPipeAttr = &g_pstVifModRes->stPipeAttr[u32PipeId];
            pstPipeCfg  = &pstPipeAttr->stPipecfg;
            if (pstPipeCfg->u32PipeEnable == FALSE)
            {
                continue;
            }

            pstPipeCfg->u32PipeEnable    = FALSE;
            pstPipeCfg->u32H_DNSample_EN = FALSE;
            if (MHal_VIF_PipeSetConfig(u32SubDevId, u32PipeId, pstPipeCfg) != MHAL_SUCCESS)
            {
                DBG_ERR(167, "DevId%u PipeId%u MHal_VIF_PipeSetConfig failed!\n", u32SubDevId, pstSubDevRes->u32PipeId);
                MI_VIF_BUGON(169, TRUE);
            }

            pstPipeAttr->u8VifDevId = MI_VIF_INVALID_DEV_ID;
            pstPipeAttr->bUsed      = FALSE;
            pstSubDevRes->u32PipeId = MI_VIF_INVALID_PIPE_ID;
            MI_VIF_PASS_SetPipeGroupStatus(DevId, u32PipeId);

            if (pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
            {
                MI_U32 u32PipeHdr = pstPipeAttr->stPipePortCfg[0].u32HdrPipe;

                if (u32PipeHdr < MI_VIF_MAX_PIPE_NUM)
                {
                    MI_VIF_IMPL_PipeAttr_t *pstPipeAttrHdr = &g_pstVifModRes->stPipeAttr[u32PipeHdr];

                    if (pstPipeAttrHdr->u8VifDevId == u32SubDevId)
                    {
                        pstPipeAttrHdr->u8VifDevId                 = MI_VIF_INVALID_DEV_ID;
                        pstPipeAttrHdr->bUsed                      = FALSE;
                        pstPipeAttrHdr->stPipecfg.u32PipeEnable    = FALSE;
                        pstPipeAttrHdr->stPipePortCfg[0].u32Port_EN = FALSE;
                    }
                    MI_VIF_PASS_SetPipeGroupStatus(DevId, u32PipeHdr);
                }
            }
        }
        else
        {
            if (pstSubDevRes->u32PipeId >= MI_VIF_MAX_PIPE_NUM)
            {
                CamOsMutexLock(&g_pstVifModRes->stMutex);
                if (MI_VIF_PASS_GetFreePipeId(u32SubDevId, &pstSubDevRes->u32PipeId) != MI_SUCCESS)
                {
                    DBG_ERR(205, "Dev %d, getfree pipeid fail \n", u32SubDevId);
                    s32Ret = -1;
                }
                CamOsMutexUnlock(&g_pstVifModRes->stMutex);
            }

            if (pstSubDevRes->u32PipeId < MI_VIF_MAX_PIPE_NUM)
            {
                pstPipeAttr = &g_pstVifModRes->stPipeAttr[pstSubDevRes->u32PipeId];
                pstPipeCfg  = &pstPipeAttr->stPipecfg;

                if (pstPipeCfg->u32PipeEnable != TRUE)
                {
                    pstPipeCfg->u32H_DNSample_EN = pstSubDevRes->stDevAttr.bEnH2T1PMode;
                    pstPipeCfg->u32PipeEnable    = TRUE;
                    s32Ret                       = MHal_VIF_PipeSetConfig(u32SubDevId, pstSubDevRes->u32PipeId, pstPipeCfg);
                    if (s32Ret != MHAL_SUCCESS)
                    {
                        DBG_ERR(227, "u32DevId %d, MHal_VIF_PipeSetConfig ret %d, fail \n", u32SubDevId, s32Ret);
                        pstPipeAttr->u8VifDevId   = MI_VIF_INVALID_DEV_ID;
                        pstPipeAttr->bUsed        = FALSE;
                        pstSubDevRes->u32PipeId   = MI_VIF_INVALID_PIPE_ID;
                        pstPipeCfg->u32PipeEnable = FALSE;
                        s32Ret                    = -1;
                    }
                }
            }
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_PortCfg(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_BOOL bEnablePort)
{
    MI_S32                  s32Ret        = MI_SUCCESS;
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes     = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t  *pstSubDevPortRes = &pstSubDevRes->stPortRes[PortId];
        MI_U32                  u32SubDevId      = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;
        MHal_VIF_WorkMode_e     eVifWorkMode     = (pstSubDevPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                                                       ? E_MHAL_VIF_WORK_MODE_REALTIME
                                                       : E_MHAL_VIF_WORK_MODE_FRAMEMODE;

        if (g_bDualSnrRealMode)
        {
            eVifWorkMode = E_MHAL_VIF_WORK_MODE_REALTIME_MULTICAM;
        }

        if (pstSubDevPortRes->bEnable && pstSubDevRes->u32PipeId < MI_VIF_MAX_PIPE_NUM)
        {
            MI_VIF_IMPL_PipeAttr_t *pstPipeAttr    = &g_pstVifModRes->stPipeAttr[pstSubDevRes->u32PipeId];
            MHal_VIF_PortCfg_t     *pstPipePortCfg = &pstPipeAttr->stPipePortCfg[PortId];

            if (pstPipePortCfg->u32Port_EN != bEnablePort)
            {
                MI_BOOL bVifMask = FALSE;

                MI_VIF_DRVCFG_GetInputMask(pstSubDevRes->u32FifoBindDevId, &bVifMask);
                if (!bVifMask)
                {
                    if (MHal_VIF_InputMask(pstSubDevRes->u32FifoBindDevId, TRUE) != MHAL_SUCCESS)
                    {
                        DBG_WRN(287, "vif u32DevId %d, mask fail\n", pstSubDevRes->u32FifoBindDevId);
                    }
                }

                if (!bEnablePort)
                {
                    pstPipePortCfg->u32Port_EN = FALSE;
                    if (MHal_VIF_PortSetConfig(pstSubDevRes->u32PipeId, PortId, pstPipePortCfg) != MHAL_SUCCESS)
                    {
                        DBG_ERR(298, "PipeId%u PortId%u MHal_VIF_PortSetConfig failed!\n", pstSubDevRes->u32PipeId, PortId);
                        MI_VIF_BUGON(299, TRUE);
                    }
                }
                else
                {
                    pstPipePortCfg->u32Port_EN                = TRUE;
                    pstPipePortCfg->eWorkMode                 = eVifWorkMode;
                    pstPipePortCfg->ePixelCompressMode        = (MHalPixelCompressMode_e)pstSubDevPortRes->stOutputPortAttr.eCompressMode;
                    pstPipePortCfg->eOutPixFormat             = pstSubDevPortRes->eMhalPixFormat;
                    pstPipePortCfg->stInputCropWind.u16X      = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16X;
                    pstPipePortCfg->stInputCropWind.u16Y      = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16Y;
                    pstPipePortCfg->stInputCropWind.u16Width  = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16Width;
                    pstPipePortCfg->stInputCropWind.u16Height = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16Height;
                    pstPipePortCfg->u32OutputWidth            = pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Width;

                    if (pstSubDevRes->stDevAttr.eField == E_MI_SYS_FIELDTYPE_BOTH)
                    {
                        pstPipePortCfg->u32OutputHeight           = pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Height / 2;
                        pstPipePortCfg->stInputCropWind.u16Height = pstPipePortCfg->stInputCropWind.u16Height / 2;
                        pstPipePortCfg->u32FieldCombine_En        = TRUE;
                    }
                    else
                    {
                        pstPipePortCfg->u32OutputHeight    = pstSubDevPortRes->stOutputPortAttr.stDestSize.u16Height;
                        pstPipePortCfg->u32FieldCombine_En = FALSE;
                    }

                    s32Ret = MHal_VIF_PortSetConfig(pstSubDevRes->u32PipeId, PortId, pstPipePortCfg);
                    if (s32Ret != MHAL_SUCCESS)
                    {
                        DBG_ERR(341, "u32DevId %d, port %d MHal_VIF_PortSetConfig ret %d, fail \n", u32SubDevId, PortId, s32Ret);
                        pstSubDevPortRes->bEnable = FALSE;
                        return -1;
                    }

                    if (Mhal_VIF_DevGetAFifoID(u32SubDevId, &pstSubDevRes->eFifoId) != MHAL_SUCCESS)
                    {
                        DBG_ERR(350, "dev%d get fifoid err \n", u32SubDevId);
                        return E_MI_ERR_FAILED;
                    }

                    if (Mhal_VIF_GetAFifoInfo(pstSubDevRes->eFifoId, &pstSubDevRes->stFifoInfo) != MHAL_SUCCESS)
                    {
                        DBG_ERR(358, "dev%d get fifoinfo err \n", u32SubDevId);
                        return E_MI_ERR_FAILED;
                    }

                    pstSubDevRes->bNeedVifUnmask = TRUE;
                }
            }
            else if (bEnablePort == TRUE && pstPipePortCfg->eWorkMode != eVifWorkMode)
            {
                DBG_WRN(371, "u32DevId%d port%d workmode change, before %d, now %d no support\n", pstSubDevRes->u8DevId,
                        pstSubDevPortRes->u8PortId, pstPipePortCfg->eWorkMode, eVifWorkMode);
            }
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_QueueFrameBuffer(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MHal_VIF_RingBufElm_t *ptFbInfo)
{
    MI_VIF_GROUP            groupId               = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup         = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes           = &g_pstVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t   *pstDevRes             = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t  *pstDevPortRes         = &pstDevRes->stPortRes[PortId];
    MI_S32                  s32MhalRet            = MHAL_SUCCESS;
    MI_U8                   u8RetryQueueBufferCnt = 100;

    do
    {
        CamOsSpinLockIrqSave(&pstDevPortRes->stBufferSpinlock);
        s32MhalRet = MHal_VIF_QueueFrameBuffer(DevId, PortId, ptFbInfo);
        CamOsSpinUnlockIrqRestore(&pstDevPortRes->stBufferSpinlock);

        if (s32MhalRet == -3 || s32MhalRet == -2)
        {
            u8RetryQueueBufferCnt--;
            pstDevPortRes->stPortDbgInfo.u32EnqFailCount++;
            CamOsUsSleep(200);
        }
        else
        {
            break;
        }
    } while (u8RetryQueueBufferCnt > 0);

    if (s32MhalRet != MHAL_SUCCESS)
    {
        DBG_WRN(416, "Dev %d port %d, MHal_VIF_QueueFrameBuffer failed, s32MhalRet %d, retrycnt:%d\n", DevId, PortId, s32MhalRet,
                100 - u8RetryQueueBufferCnt);
        return MI_ERR_VIF_INVALID_PARA;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_DRVCFG_QueryFrameInfo(MI_VIF_IMPL_PortRes_t *pstDevPortRes, MI_U32 u32PipeId, MHal_VIF_FrameInfo_t *pstMhalFrameInfo)
{
    MI_U8  u8PortId   = pstDevPortRes->u8PortId;
    MI_S32 s32MhalRet = MHAL_SUCCESS;

    CamOsSpinLockIrqSave(&pstDevPortRes->stBufferSpinlock);
    s32MhalRet = MHal_VIF_QueryFramesInfo(u32PipeId, u8PortId, pstMhalFrameInfo);
    CamOsSpinUnlockIrqRestore(&pstDevPortRes->stBufferSpinlock);

    if (s32MhalRet != MHAL_SUCCESS || pstMhalFrameInfo->u8ValidCnt > MI_VIF_FIFO_SIZE)
    {
        DBG_WRN(436, "PipeId%d, queryframeinfo error, validcnt:%u, ret:%d\n", u32PipeId, pstMhalFrameInfo->u8ValidCnt, s32MhalRet);
        return E_MI_ERR_FAILED;
    }

    return MI_SUCCESS;
}

inline MI_S32 MI_VIF_DRVCFG_PortStatQuery(MI_U32 u32VifPipe, MI_VIF_PORT u32PortId, MHal_VIF_PortStat_t *pstStat)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VIF_CHECK_POINTER(448, pstStat);

    s32Ret = MHal_VIF_PortStatQuery(u32VifPipe, u32PortId, pstStat);
    if (s32Ret != MHAL_SUCCESS)
    {
        DBG_ERR(457, "MHal_VIF_PortStatQuery fail VifPipe %d PortId %d ret %d\n", u32VifPipe, u32PortId, s32Ret);
        s32Ret = -1;
    }

    return s32Ret;
}

inline MI_S32 MI_VIF_DRVCFG_DevReset(MI_U32 u32DevId, MHal_VIF_ResetType_e eResetType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MHal_VIF_DevReset(u32DevId, eResetType) != MHAL_SUCCESS)
    {
        DBG_ERR(473, "MHal_VIF_DevReset fail, MhalRet %d, dev %d ResetType %d\n", s32Ret, u32DevId, eResetType);
        s32Ret = -1;
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_FifoFullReset(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL *pbFinishReset)
{
    MI_VIF_GROUP            groupId       = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_S32                  s32Ret        = MI_SUCCESS;

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32                  u32SubDevId    = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;
        MI_BOOL                 bAllPortEnable = FALSE;

        if (pstSubDevRes->bNeedDevReset == TRUE)
        {
            if (pstSubDevRes->bEnable == TRUE)
            {
                DBG_WRN(520, "recovery set vif %d mask and reset FIFO/WDMA\n", u32SubDevId);
                if (MHal_VIF_InputMask(u32SubDevId, TRUE) != MHAL_SUCCESS)
                {
                    DBG_WRN(523, "MHal_VIF_InputMask fail, vif dev %d mask fail %d\n", u32SubDevId);
                    s32Ret = -1;
                }

                if (MI_VIF_DRVCFG_DevReset(u32SubDevId, E_VIF_RESET_FIFO) != MI_SUCCESS)
                {
                    DBG_ERR(529, "vif dev %d, reset fifo fail\n", u32SubDevId);
                    s32Ret = -1;
                }
                if (MI_VIF_DRVCFG_DevReset(u32SubDevId, E_VIF_RESET_WDMA) != MI_SUCCESS)
                {
                    DBG_ERR(534, "vif dev %d, reset wdma fail\n", u32SubDevId);
                    s32Ret = -1;
                }

                pstDevRes->u32ResetDevCnt[0]++;
                pstDevRes->u32ResetDevCnt[1]++;
                MI_VIF_PASS_FifoFullForceDrop(u32SubDevId, 0);

                DBG_WRN(543, "recovery set vif dev%d, taskchn%d, reset flag %d\n", u32SubDevId, pstOutputTask->u32ChnId,
                        pstDevRes->bNeedDevReset);
                CamOsSpinLockIrqSave(&pstSubDevRes->stSpinlock);
                pstSubDevRes->bNeedDevReset = FALSE;
                CamOsSpinUnlockIrqRestore(&pstSubDevRes->stSpinlock);

                MI_VIF_CHECK_AllPortbEn(u32SubDevId, TRUE, &bAllPortEnable);
                if (bAllPortEnable == TRUE)
                {
                    DBG_WRN(552, "recovery vif %d Need Unmask\n", u32SubDevId);
                    pstSubDevRes->bNeedVifUnmask = TRUE;
                }
                else
                {
                    DBG_WRN(557, "vif Dev%d has port not enable,unmask later in Enq\n", u32SubDevId);
                }
            }
            else
            {
                DBG_WRN(562, "Dev%d not enable\n", u32SubDevId);
                s32Ret = -1;
            }
            *pbFinishReset = TRUE;
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_GroupSetConfig(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId)
{
    MI_U8                   groupId;
    MI_S32                  s32Ret      = MI_SUCCESS;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_pstVifModRes->stGroupRes[GroupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MHal_VIF_GroupCfg_t stMhalGroupCfgAttr;
        MHalAllocPhyMem_t   stAlloc;

        memset(&stMhalGroupCfgAttr, 0, sizeof(MHal_VIF_GroupCfg_t));
        stMhalGroupCfgAttr.eIntfMode      = (MHal_VIF_IntfMode_e)pstGroupAttr->eIntfMode;
        stMhalGroupCfgAttr.eMultiplexMode = (MHal_VIF_MultiplexMode_e)pstGroupAttr->eWorkMode;
        stMhalGroupCfgAttr.eHDRMode       = (MHalHDRType_e)pstGroupAttr->eHDRType;
        stMhalGroupCfgAttr.eClkEdge       = (MHal_VIF_ClkEdge_e)pstGroupAttr->eClkEdge;
        stMhalGroupCfgAttr.eMclk          = (MHal_VIF_MclkSource_e)pstGroupAttr->eMclk;
        stMhalGroupCfgAttr.eScanMode      = (MHalFrameScanMode_e)pstGroupAttr->eScanMode;

        stAlloc.alloc       = _MI_VIF_DRVCFG_MiSysAlloc;
        stAlloc.free        = _MI_VIF_DRVCFG_MiSysFree;
        stAlloc.map         = _MI_VIF_DRVCFG_MiSysMap;
        stAlloc.unmap       = _MI_VIF_DRVCFG_MiSysUnMap;
        stAlloc.flush_cache = _MI_VIF_DRVCFG_MiSysFlashCache;

        if (MHal_VIF_GroupSetConfig(groupId, &stMhalGroupCfgAttr, &stAlloc) != MHAL_SUCCESS)
        {
            DBG_ERR(608, "GroupId%u MHal_VIF_GroupSetConfig failed!\n", groupId);
            return E_MI_ERR_FAILED;
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_GroupEnable(MI_VIF_GROUP GroupId)
{
    MI_U8                   groupId;
    MI_S32                  s32Ret      = MI_SUCCESS;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_pstVifModRes->stGroupRes[GroupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        if (MHal_VIF_GroupEnable(groupId) != MHAL_SUCCESS)
        {
            DBG_ERR(631, "GroupId%u MHal_VIF_GroupEnable failed!\n", groupId);
            return E_MI_ERR_FAILED;
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_GroupDisable(MI_VIF_GROUP GroupId)
{
    MI_U8                   groupId;
    MI_S32                  s32Ret      = MI_SUCCESS;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_pstVifModRes->stGroupRes[GroupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        if (pstGroupRes->bEnable == TRUE)
        {
            if (MHal_VIF_GroupDisable(groupId) != MHAL_SUCCESS)
            {
                DBG_ERR(655, "GroupId%u MHal_VIF_GroupDisable failed!\n", groupId);
                return E_MI_ERR_FAILED;
            }
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_DevSetConfig(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32                  s32Ret         = MI_SUCCESS;
    MI_VIF_GROUP            groupId        = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup  = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes    = &g_pstVifModRes->stGroupRes[groupId];
    MHalPixelFormat_e       eMhalPixFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
    MHalDataPrecision_e     eMhalDataPrec  = E_MHAL_DATA_PRECISION_MAX;

    if (MI_VIF_TRANS_PixelFormatToMhal(pstDevAttr->eInputPixel, &eMhalPixFormat, &eMhalDataPrec) != MI_SUCCESS)
    {
        DBG_ERR(678, "pixel %d convert to mhal pixel failed!! not support\n", pstDevAttr->eInputPixel);
        return MI_ERR_VIF_INVALID_PARA;
    }

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32                  u32SubDevId    = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;
        MHal_VIF_DevCfg_t       stMhalDevCfg;

        memset(&stMhalDevCfg, 0, sizeof(MHal_VIF_DevCfg_t));
        stMhalDevCfg.stCapRect.u16X      = pstDevAttr->stInputRect.u16X;
        stMhalDevCfg.stCapRect.u16Y      = pstDevAttr->stInputRect.u16Y;
        stMhalDevCfg.stCapRect.u16Width  = pstDevAttr->stInputRect.u16Width;
        stMhalDevCfg.stCapRect.u16Height = pstDevAttr->stInputRect.u16Height;
        stMhalDevCfg.ePixFormat          = eMhalPixFormat;
        stMhalDevCfg.eDataPrec           = eMhalDataPrec;

        if (pstDevAttr->eField == E_MI_SYS_FIELDTYPE_BOTH)
        {
            stMhalDevCfg.stCapRect.u16Height = pstDevAttr->stInputRect.u16Height / 2;
        }

        if (pstDevAttr->eField == E_MI_SYS_FIELDTYPE_TOP || pstDevAttr->eField == E_MI_SYS_FIELDTYPE_BOTTOM)
        {
            stMhalDevCfg.eFrameRate = E_MHAL_VIF_FRAMERATE_HALF;
        }

        if (MHal_VIF_DevSetConfig(u32SubDevId, &stMhalDevCfg) != MHAL_SUCCESS)
        {
            DBG_ERR(716, "SubDevId%u MHal_VIF_DevSetConfig failed!\n", u32SubDevId);
            return E_MI_ERR_FAILED;
        }

        memcpy(&pstSubDevRes->stMhalDevAttr, &stMhalDevCfg, sizeof(MI_VIF_DevAttr_t));
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_DevEnable(MI_VIF_DEV DevId)
{
    MI_S32                  s32Ret        = MI_SUCCESS;
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32                  u32SubDevId    = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;

        if (pstSubDevRes->bEnable == FALSE)
        {
            if (MHal_VIF_DevEnable(u32SubDevId) != MHAL_SUCCESS)
            {
                DBG_ERR(747, "DevId%u MHal_VIF_DevEnable dev%d failed!\n", u32SubDevId);
                return E_MI_ERR_FAILED;
            }
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_DevDisable(MI_VIF_DEV DevId)
{
    MI_S32                  s32Ret        = MI_SUCCESS;
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U32                  u32SubDevId    = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;

        if (pstSubDevRes->bEnable == TRUE)
        {
            if (MHal_VIF_DevDisable(u32SubDevId) != MHAL_SUCCESS)
            {
                DBG_ERR(777, "SubDevId%u DisableDev failed!\n", u32SubDevId);
                return E_MI_ERR_FAILED;
            }
        }
    }

    return s32Ret;
}

MI_S32 MI_VIF_DRVCFG_PatGen(MI_U32 u32Group)
{
    MI_S32                      s32Ret             = MI_SUCCESS;
    MI_VIF_IMPL_GroupCtlAttr_t *pstVifGroupCtlAttr = &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32Group];

    if (pstVifGroupCtlAttr->stVifPatGen.nWidth != pstVifGroupCtlAttr->stOrigVifPatGen.nWidth
        || pstVifGroupCtlAttr->stVifPatGen.nHeight != pstVifGroupCtlAttr->stOrigVifPatGen.nHeight
        || pstVifGroupCtlAttr->stVifPatGen.nFps != pstVifGroupCtlAttr->stOrigVifPatGen.nFps
        || pstVifGroupCtlAttr->stVifPatGen.nChn != pstVifGroupCtlAttr->stOrigVifPatGen.nChn
        || pstVifGroupCtlAttr->stVifPatGen.eInputFmt != pstVifGroupCtlAttr->stOrigVifPatGen.eInputFmt
        || pstVifGroupCtlAttr->stVifPatGen.nFieldModeEnable != pstVifGroupCtlAttr->stOrigVifPatGen.nFieldModeEnable
        || pstVifGroupCtlAttr->stVifPatGen.nEnable != pstVifGroupCtlAttr->stOrigVifPatGen.nEnable)
    {
        memcpy(&pstVifGroupCtlAttr->stVifPatGen, &pstVifGroupCtlAttr->stOrigVifPatGen, sizeof(MHal_VifPatGenCfg_t));
        CamOsPrintf("group %d, pattern wxh(%u %u) fps:%u, fmt:%u, chn:%hhu, fieldmode:%u ben %d\n", u32Group,
                    pstVifGroupCtlAttr->stVifPatGen.nWidth, pstVifGroupCtlAttr->stVifPatGen.nHeight, pstVifGroupCtlAttr->stVifPatGen.nFps,
                    pstVifGroupCtlAttr->stVifPatGen.eInputFmt, pstVifGroupCtlAttr->stVifPatGen.nChn,
                    pstVifGroupCtlAttr->stVifPatGen.nFieldModeEnable, pstVifGroupCtlAttr->stVifPatGen.nEnable);
        s32Ret = MHal_VIF_PatGenCfg(u32Group, &pstVifGroupCtlAttr->stVifPatGen);
    }

    return s32Ret;
}

inline MI_S32 MI_VIF_DRVCFG_DataGen(MI_U32 u32Group, MI_BOOL bEnable)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MHal_VIF_DataGenEnable(u32Group, bEnable) != MHAL_SUCCESS)
    {
        DBG_ERR(821, "Group %d, bEn %d fail \n", u32Group, bEnable);
        s32Ret = E_MI_ERR_FAILED;
    }

    return s32Ret;
}

#endif
