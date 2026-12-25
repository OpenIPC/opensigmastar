#ifdef MI_ISP_IMPL_C

#define MI_ISP_PASS_CHECK_NULL(line, ptr, ret)          \
    do                                                  \
    {                                                   \
        if ((ptr) == NULL)                              \
        {                                               \
            DBG_ERR(line, "null pointer err\n");        \
            return ret;                                 \
        }                                               \
    } while (0)

#define MI_ISP_PASS_PORT_VALID(pstBindPort, maxPort)                                                                    \
    ((pstBindPort)->u8DevId < MI_ISP_MAX_DEVICE_NUM && g_stIspModRes.stDevRes[(pstBindPort)->u8DevId].bCreate == TRUE \
     && (pstBindPort)->u16ChnId < MI_ISP_MAX_CHN_NUM                                                                    \
     && g_stIspModRes.stDevRes[(pstBindPort)->u8DevId].pstChnRes[(pstBindPort)->u16ChnId] != NULL                      \
     && g_stIspModRes.stDevRes[(pstBindPort)->u8DevId].pstChnRes[(pstBindPort)->u16ChnId]->bCreate == TRUE             \
     && (pstBindPort)->u8PortId < (maxPort))

static MI_S32 _MI_ISP_PASS_GetDiParam(MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    pstSubChnRes->bDiEnable =
        (pstInputBuffInfo->eFrameScanMode == E_MI_SYS_FRAME_SCAN_MODE_INTERLACE && pstSubChnRes->stOrgIspChnParam.bY2bEnable) ? TRUE
                                                                                                                              : FALSE;
    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_GetWdmaId(MI_U64 u64MetaInfo, MHalVpeBindWdmaID_e *peWdmaId)
{
    *peWdmaId = ((u64MetaInfo >> 48) & 0xff) + E_MHAL_VPE_BIND_WDMA0;

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_GetNextZoomIndex(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_U32 u32CurIndex, MI_U32 *pu32NextIndex)
{
    MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo = &pstChnRes->stZoomInfo;
    MI_ISP_ZoomAttr_t *     pstZoomAttr = &pstZoomInfo->stZoomAttr;

    if (pstZoomInfo->eZoomMode == E_MI_ISP_PORT_ZOOM_INCREASE_MODE && pstZoomInfo->u32CurZoomIndex < pstZoomAttr->u32ToEntryIndex)
    {
        *pu32NextIndex = u32CurIndex < pstZoomAttr->u32ToEntryIndex ? u32CurIndex + 1 : u32CurIndex;
    }
    if (pstZoomInfo->eZoomMode == E_MI_ISP_PORT_ZOOM_DECLINE_MODE && pstZoomInfo->u32CurZoomIndex > pstZoomAttr->u32ToEntryIndex)
    {
        *pu32NextIndex = u32CurIndex > pstZoomAttr->u32ToEntryIndex ? u32CurIndex - 1 : u32CurIndex;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_SetZoomSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_ChnRes_t *pstChnRes,
                                              MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ZoomInfo_t *pstZoomInfo       = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_BuffInfo_t *pstOutputBuffInfo = NULL;
    MI_U32                  u32PortId         = 0;

    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            pstOutputBuffInfo = &pstPassCommonRes->stOutputPortRes[u32PortId].stOutputBuffInfo;
            pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64SidebandMsg =
                (MI_U64)(pstZoomInfo->stZoomCropWin.u16X & 0x1fff) | (MI_U64)(pstZoomInfo->stZoomCropWin.u16Y & 0xfff) << 13
                | (MI_U64)(pstZoomInfo->stZoomCropWin.u16Width & 0x1fff) << 25
                | (MI_U64)(pstZoomInfo->stZoomCropWin.u16Height & 0xfff) << 38
                | (MI_U64)(pstOutputBuffInfo->ePixelFormat & 0xff) << 50 | (MI_U64)1 << 60;
            pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64SidebandMsg |= (MI_U64)1 << 59;
        }
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_ISP_PASS_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    MI_U32 u32Diff = 0;

    if (u16ReadFence >= u16SwFence)
    {
        u32Diff = u16ReadFence - u16SwFence;
    }
    else
    {
        u32Diff = 0x10000 - u16SwFence + u16ReadFence;
    }

    return u32Diff > 0x7fff ? FALSE : TRUE;
}

MI_ISP_IMPL_PassCommonRes_t *MI_ISP_PASS_GetPassCommonRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId)
{
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    switch (ePassId)
    {
        case E_MI_ISP_PRE_PASSID:
            pstPassCommonRes = &pstChnRes->stIspPrePassRes.stPassCommonRes;
            break;
        case E_MI_ISP_USER_PASSID:
            pstPassCommonRes = &pstChnRes->stIspUserPassRes.stPassCommonRes;
            break;
        case E_MI_ISP_POST_PASSID:
            pstPassCommonRes = &pstChnRes->stIspPostPassRes.stPassCommonRes;
            break;
        default:
            break;
    }

    return pstPassCommonRes;
}

MI_BOOL MI_ISP_PASS_IsSkip(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassId_e ePassId)
{
    MI_BOOL bIsSkip = FALSE;

    if (pstChnRes->u32SkipPass & (1 << ePassId))
    {
        bIsSkip = TRUE;
    }

    return bIsSkip;
}

MI_U32 MI_ISP_PASS_OnGetInputPortNum(void)
{
    return 1;
}

MI_U32 MI_ISP_PASS_GetOutputPortNum(void)
{
    return MI_ISP_MAX_PORT_NUM;
}

MI_U8 MI_ISP_PASS_OnGetCurPassInnerBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChnId, MI_U8 u8CurPassId, MI_U8 u8PrevOutputPassId,
                                                 void *pUsrData)
{
    MI_U8 u8PortId = 0xff;

    if (u8CurPassId - u8PrevOutputPassId == 1)
    {
        u8PortId = 0;
    }

    return u8PortId;
}

MI_U8 MI_ISP_PASS_OnGetCurPassInnerBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChnId, MI_U8 u8CurPassId, MI_U8 u8NextInputPassId,
                                                  void *pUsrData)
{
    MI_U8 u8PortId = 0xff;

    if (u8CurPassId == E_MI_ISP_PRE_PASSID)
    {
        if (u8NextInputPassId == E_MI_ISP_USER_PASSID)
        {
            u8PortId = 1;
        }
    }
    else if (u8CurPassId == E_MI_ISP_USER_PASSID)
    {
        if (u8NextInputPassId == E_MI_ISP_POST_PASSID)
        {
            u8PortId = 0;
        }
    }

    return u8PortId;
}

static MI_BOOL _MI_ISP_PASS_HaveOutputBuffer(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                             MI_BOOL *pbAllFrameRateCtl)
{
    MI_ISP_PORT                  portId              = 0;
    MI_BOOL                      bHaveBuffer         = FALSE;
    MI_ISP_IMPL_PassOutputRes_t *pstIspOutputPortRes = NULL;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo    = &pstPassCommonRes->stPassDbgInfo;

    if (pstOutputTask == NULL)
    {
        MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 1043, "output task %px \n", pstOutputTask);
        pstPassDebugInfo->u32EnqueOutTaskNullCnt++;
        return FALSE;
    }

    for (portId = 0; portId < MI_ISP_MAX_PORT_NUM; portId++)
    {
        pstIspOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        if (pstOutputTask->pastOutputPortBufInfo[portId])
        {
            pstIspOutputPortRes->stPortDebugInfo.u64GetOutputBufferCnt++;
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x80, 1058, "devid %d, chnid %d, port%d, enqueue time %llu, phyaddr %llu\n",
                       pstPassCommonRes->devId, pstOutputTask->u16ChnId, portId, pstPassDebugInfo->stEnqueFuncDbg.u64EnterTime,
                       pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.phyAddr[0]);
            bHaveBuffer = TRUE;
        }
        else if (pstIspOutputPortRes->bEnable == TRUE)
        {
            pstIspOutputPortRes->stPortDebugInfo.u64GetOutputBuffFailCnt++;
            *pbAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[portId];
        }
    }

    return bHaveBuffer;
}

MI_S32 MI_ISP_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                 mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                 void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    MI_ISP_PASS_CHECK_NULL(2264, pstPortBindCaps, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2265, pUsrData, MI_ERR_ISP_NULL_PTR);

    if (pstChnCurOutputPort->u8PortId >= MI_ISP_MAX_PORT_NUM)
    {
        DBG_ERR(2269, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId,
                pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstChnCurOutputPort->u16ChnId];
    if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_SCL && pstChnCurOutputPort->u8PortId == E_MI_ISP_OUTPUTPORT0_REALSCL
        && pstChnRes->stOutPortRes[0].ePassId == pstChnCurOutputPort->u8PassId)
    {
        pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else
    {
        if (pstChnRes->stOutPortRes[1].ePassId == pstChnCurOutputPort->u8PassId && pstChnCurOutputPort->u8PortId == E_MI_ISP_OUTPUTPORT1
            && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_LDC)
        {
            pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
        }
        pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }

    return MI_SUCCESS;
}

MI_BOOL MI_ISP_PASS_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *    pstDevRes     = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_BOOL                   bReject       = FALSE;
    MI_U32                    u32ChnNum     = 0;
    MI_U32                    chnId         = 0;

    if (pstDevDbgAttr->bPassUseCmdq[u8PassId] == TRUE)
    {
        bReject = FALSE;
        if (u8PassId == E_MI_ISP_PRE_PASSID)
        {
            for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
            {
                if (g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId] != NULL)
                {
                    u32ChnNum++;
                }
            }
            *pu32CmdqSize = u32ChnNum * 56000 + 0x8970;
        }
        else
        {
            *pu32CmdqSize = 0x8970;
        }
    }
    else
    {
        bReject = TRUE;
    }
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 2687, "Dev %d,RejectCmdq %d,MaxNumber %d,cmdsize %d\n", pstDevRes->devId, bReject,
               *pu32CmdqSize, u32ChnNum);

    return bReject;
}

MI_S32 MI_ISP_PASS_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                void *pUsrData)
{
    MI_BUG_ON(2240, pstPortBindCaps == NULL);
    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnCurInputPort->u8PassId == E_MI_ISP_PRE_PASSID && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VIF
        && pstChnPeerOutputPort->u8PortId == 0)
    {
        pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_CheckWorkingAtomOverRange(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[pstPassCommonRes->devId];
    MI_S32                s32Atom   = 0;

    if (CamOsAtomicRead(&pstDevRes->stDevAtomRealtimeBind) > 1)
    {
        s32Atom = CamOsAtomicRead(&pstDevRes->stDevEnqAtom[pstPassCommonRes->chnId]);
        if (s32Atom > 0)
        {
            MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 2, 44, "u32AtomTask = %d, rewind\n", s32Atom);
            return 1;
        }
    }
    else
    {
        s32Atom = CamOsAtomicRead(&pstPassCommonRes->stAtomTask);
        if (s32Atom >= pstPassCommonRes->u8InitAtomValue)
        {
            MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 2, 54, "u32AtomTask = %d, Init %d, rewind\n", s32Atom,
                       pstPassCommonRes->u8InitAtomValue);
            return 1;
        }
    }

    return MI_SUCCESS;
}

MI_U32 MI_ISP_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_IMPL_DevRes_t *        pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *    pstDevDbgAttr    = NULL;

    MI_ISP_PASS_CHECK_NULL(2773, pUsrData, MI_ERR_ISP_NULL_PTR);
    pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_BUG_ON(2777, u8PassId >= E_MI_ISP_PASS_MAXNUM);
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 2778, "dev%d Pass %d flow \n", pstDevRes->devId, u8PassId);
    COMMON_ISP_PmResumeNotify(pstDevRes->devId, pstModuleDbgAttr->bEnableIspPerframeMask);

    return MI_SUCCESS;
}

MI_U32 MI_ISP_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_IMPL_DevRes_t *        pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *    pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_PassId_e          ePassId          = u8PassId;
    MI_ISP_IMPL_ChnRes_t *        pstChnRes        = NULL;
    MI_ISP_IMPL_PassCommonRes_t * pstPassCommonRes = NULL;
    MI_BOOL                       bAllDone         = TRUE;
    MI_S32                        s32RetryCnt      = 50;
    MI_U32                        chnId            = 0;

    MI_ISP_PASS_CHECK_NULL(2803, pUsrData, MI_ERR_ISP_NULL_PTR);
    pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_BUG_ON(2807, ePassId >= E_MI_ISP_PASS_MAXNUM);
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 2808, "dev%d Pass %d flow \n", pstDevRes->devId, ePassId);

    for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
    {
        pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
        if (pstChnRes != NULL && pstChnRes->bCreate == TRUE && !MI_ISP_PASS_IsSkip(pstChnRes, ePassId))
        {
            pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
            while (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) != 0)
            {
                s32RetryCnt--;
                if (s32RetryCnt == 0)
                {
                    DBG_WRN(2832, "dev%d, chn%d, try 1s, atom %d not ==0\n", pstDevRes->devId, chnId,
                            CamOsAtomicRead(&pstPassCommonRes->stAtomTask));
                    bAllDone = FALSE;
                    break;
                }
                CamOsMsSleep(20);
            }
        }
    }

    if (!bAllDone)
    {
        DBG_ERR(2844, "isp dev%d not done, SuspendNotify fail\n", pstDevRes->devId);
        return -1;
    }
    if (COMMON_ISP_PmPreSuspend(pstDevRes->devId, pstModuleDbgAttr->bEnableSuspendWaitDone) != 1)
    {
        DBG_ERR(2851, "isp dev%d SuspendNotify fail\n", pstDevRes->devId);
        COMMON_ISP_PmExitSuspend(pstDevRes->devId);
        return -1;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                             void *pUsrData)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_IMPL_DevRes_t *        pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *    pstDevDbgAttr    = NULL;

    MI_ISP_PASS_CHECK_NULL(2871, pUsrData, MI_ERR_ISP_NULL_PTR);
    pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_BUG_ON(2874, u8PassId >= E_MI_ISP_PASS_MAXNUM);
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 2875, "dev%d Pass %d flow \n", pstDevRes->devId, u8PassId);

    if (pstDevRes->devId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[pstDevRes->devId].bCreate != TRUE)
    {
        DBG_ERR(2879, "devId %d no create \n", pstDevRes->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (COMMON_ISP_PmSuspend(pstDevRes->devId) != 1)
    {
        DBG_ERR(2887, "isp dev%d suspend fail\n", pstDevRes->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                            void *pUsrData)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_IMPL_DevRes_t *        pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *    pstDevDbgAttr    = NULL;

    MI_ISP_PASS_CHECK_NULL(2907, pUsrData, MI_ERR_ISP_NULL_PTR);
    pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_BUG_ON(2910, u8PassId >= E_MI_ISP_PASS_MAXNUM);
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 2911, "dev%d Pass %d flow \n", pstDevRes->devId, u8PassId);

    if (pstDevRes->devId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[pstDevRes->devId].bCreate != TRUE)
    {
        DBG_ERR(2915, "devId %d no create \n", pstDevRes->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (COMMON_ISP_PmResume(pstDevRes->devId) != 1)
    {
        DBG_ERR(2927, "isp dev%d resume fail\n", pstDevRes->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                   mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;

    DBG_KMSG(2348, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d), bindtype %d\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u8DevId,
             pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PassId, pstChnCurInputPort->u8PortId, pstChnPeerOutputPort->eModId,
             pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId, pstChnPeerOutputPort->u8PassId, pstChnPeerOutputPort->u8PortId,
             pstBindSetting->u16BindMode);

    if (MI_ISP_PASS_PORT_VALID(pstChnCurInputPort, 1))
    {
        pstDevRes        = &g_stIspModRes.stDevRes[pstChnCurInputPort->u8DevId];
        pstChnRes        = pstDevRes->pstChnRes[pstChnCurInputPort->u16ChnId];
        pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnCurInputPort->u8PassId);

        MI_ISP_IMPL_LockChn(pstChnRes);
        if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            CamOsAtomicIncReturn(&pstDevRes->stDevAtomRealtimeBind);
            if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF
                || (pstDevRes->bInputHaveRealtimeBind == TRUE && CamOsAtomicRead(&pstDevRes->stDevAtomRealtimeBind) == 1))
            {
                s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
                CamOsAtomicDecReturn(&pstDevRes->stDevAtomRealtimeBind);
                DBG_ERR(2376, "isp dev%d,chn %d, pass %d, only Support realtime bind from vif, bInputHaveRealtimeBind %d \n",
                        pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PassId,
                        pstDevRes->bInputHaveRealtimeBind);
                goto EXIT;
            }
            pstDevRes->bInputHaveRealtimeBind = TRUE;
        }
        CamOsMemcpy(&pstPassCommonRes->stInputPortRes[0].stBindModeInfo, pstChnPeerOutputPort, sizeof(mi_sys_BindChnPort_t));
        CamOsMemcpy(&pstPassCommonRes->stInputPortRes[0].stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));

    EXIT:
        MI_ISP_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(2396, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
                pstChnCurInputPort->u8PassId, pstChnCurInputPort->u8PortId);
    }

    return s32Ret;
}

MI_S32 MI_ISP_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *      pstDevRes       = NULL;
    MI_ISP_IMPL_ChnRes_t *      pstChnRes       = NULL;
    MI_ISP_IMPL_PassInputRes_t *pstInputPortRes = NULL;

    DBG_KMSG(2408, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d)\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u8DevId,
             pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PassId, pstChnCurInputPort->u8PortId, pstChnPeerOutputPort->eModId,
             pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId, pstChnPeerOutputPort->u8PassId, pstChnPeerOutputPort->u8PortId);

    if (MI_ISP_PASS_PORT_VALID(pstChnCurInputPort, 1))
    {
        pstDevRes       = &g_stIspModRes.stDevRes[pstChnCurInputPort->u8DevId];
        pstChnRes       = pstDevRes->pstChnRes[pstChnCurInputPort->u16ChnId];
        pstInputPortRes = &MI_ISP_PASS_GetPassCommonRes(pstChnRes, pstChnCurInputPort->u8PassId)->stInputPortRes[0];

        MI_ISP_IMPL_LockChn(pstChnRes);
        if (pstInputPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            CamOsAtomicDecReturn(&pstDevRes->stDevAtomRealtimeBind);
        }
        pstDevRes->bInputHaveRealtimeBind = CamOsAtomicRead(&pstDevRes->stDevAtomRealtimeBind) > 1 ? TRUE : FALSE;
        CamOsMemset(&pstInputPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
        CamOsMemset(&pstInputPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
        pstInputPortRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        pstInputPortRes->stBindModeInfo.eModId     = E_MI_MODULE_ID_MAX;
        MI_ISP_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(2442, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
                pstChnCurInputPort->u8PassId, pstChnCurInputPort->u8PortId);
    }

    return MI_SUCCESS;
}

static mi_sys_PassSkipMode_e _MI_ISP_PASS_CheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData, MI_U8 u8PassId)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes     = NULL;
    MI_ISP_IMPL_DevRes_t *pstDevRes     = pUsrData;
    mi_sys_PassSkipMode_e ePassSkipMode = E_MI_SYS_PASS_SKIP_NONE;

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[u32ChannelId];
    if (MI_ISP_PASS_IsSkip(pstChnRes, u8PassId))
    {
        ePassSkipMode = E_MI_SYS_PASS_SKIP_PERSISTENT;
    }
    DBG_KMSG(2094, "chn %d, pass %d, skippass %d skipmode %d \n", pstChnRes->chnId, u8PassId, pstChnRes->u32SkipPass, ePassSkipMode);

    return ePassSkipMode;
}

mi_sys_PassSkipMode_e MI_ISP_PASS_PrePassOnCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData)
{
    return _MI_ISP_PASS_CheckPassSkipMode(hDrvHandle, u16ChannelId, pUsrData, E_MI_ISP_PRE_PASSID);
}

static MI_S32 _MI_ISP_PASS_GetInRdmaCropYCShift(MI_ISP_IMPL_PassInputRes_t *pstInputPortRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo,
                                                MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_BOOL bFbcMode           = pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT;
    MI_U8   u8StartXoffsetAlign = 0;
    MI_U32  u32PixelBit        = 8;
    MI_U16  u16HWStartX = 0, u16SWStartX = 0, u32TotalXOffset = 0;
    MI_U32  u32YShift = 0, u32CShift = 0;

    MI_ISP_TRANS_PixelToBit(pstInputBuffInfo->ePixelFormat, bFbcMode, &u8StartXoffsetAlign, &u32PixelBit);

    u32TotalXOffset = pstInputPortRes->stOrgInputRect.u16X + pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32PlaneXoffset;
    u16HWStartX     = u32TotalXOffset % 64;
    u16SWStartX     = u32TotalXOffset - u16HWStartX;
    u16HWStartX     = u16HWStartX / u8StartXoffsetAlign * u8StartXoffsetAlign;

    u32YShift = pstInputPortRes->stOrgInputRect.u16Y * pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32Stride[0]
                + u16SWStartX * u32PixelBit / 8;

    pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32IspInYaddrShift = u32YShift;
    pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32IspInCaddrShift = u32CShift;
    pstSubChnRes->u16RdmaStartX                                                       = u16HWStartX;
    DBG_INFO(95, "crop(%u,%u,%u,%u), u16HWStartX %u, u16SWStartX %u, u32YShift %u, u32CShift %u, u32Stride %u\n",
             pstInputPortRes->stOrgInputRect.u16X, pstInputPortRes->stOrgInputRect.u16Y, pstInputPortRes->stOrgInputRect.u16Width,
             pstInputPortRes->stOrgInputRect.u16Height, u16HWStartX, u16SWStartX, u32YShift, u32CShift,
             pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0]);

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_IsNeedForceMateDataChange(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_ISP_IMPL_PlaneBuffInfo_t *pstPlaneBuffInfo = NULL;
    MHalVpeIspPdafMode_e         eMhalPDAFMode    = pstSubChnRes->stMhalIspPDAFCfg.enMHalIspPdafMode;
    MI_U8                        u8MhalSTAModeMask = pstSubChnRes->stMhalIspSTACfg.u8STAModeMask;

    pstPlaneBuffInfo = &pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex];
    MI_ISP_TRANS_VifMateInfoToMhalType(pstPlaneBuffInfo->u32MetaDataTypeMask, &eMhalPDAFMode, &u8MhalSTAModeMask);
    if (pstSubChnRes->stMhalIspSTACfg.u8STAModeMask != u8MhalSTAModeMask)
    {
        pstSubChnRes->stMhalIspSTACfg.u8STAModeMask = u8MhalSTAModeMask;
        pstSubChnRes->stMhalIspSTACfg.bEnable       = u8MhalSTAModeMask ? TRUE : FALSE;
        pstSubChnRes->bNeedIspSTACfg                = TRUE;
    }
    if (pstSubChnRes->stMhalIspPDAFCfg.enMHalIspPdafMode != eMhalPDAFMode)
    {
        pstSubChnRes->stMhalIspPDAFCfg.enMHalIspPdafMode = eMhalPDAFMode;
        pstSubChnRes->bNeedIspPDAFCfg                    = TRUE;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_StOutputRectConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_PORT                  portId           = 0;
    MI_SYS_WindowRect_t          stRotAfterSize;
    MI_ISP_IMPL_SubChnRes_t *    pstSubChnRes     = &pstChnRes->stSubChnRes[0];
    MI_SYS_WindowRect_t *        pstInputRect     = &pstPassCommonRes->stInputPortRes[0].stOrgInputRect;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;
    MI_SYS_WindowRect_t *        pstCropRect      = NULL;

    CamOsMemset(&stRotAfterSize, 0, sizeof(MI_SYS_WindowRect_t));
    if (pstSubChnRes->stOrgIspChnParam.eRot == E_MI_SYS_ROTATE_90 || pstSubChnRes->stOrgIspChnParam.eRot == E_MI_SYS_ROTATE_270)
    {
        stRotAfterSize.u16Width  = pstInputRect->u16Height;
        stRotAfterSize.u16Height = pstInputRect->u16Width;
    }
    else
    {
        stRotAfterSize.u16Width  = pstInputRect->u16Width;
        stRotAfterSize.u16Height = pstInputRect->u16Height;
    }

    for (portId = 0; portId < MI_ISP_MAX_PORT_NUM; portId++)
    {
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        pstCropRect      = &pstOutputPortRes->stOrgOutPutParam.stCropRect;
        if (pstOutputPortRes->bEnable != TRUE)
        {
            continue;
        }

        if (portId == E_MI_ISP_OUTPUTPORT0_REALSCL)
        {
            if (pstCropRect->u16X != 0 || pstCropRect->u16Y != 0 || pstCropRect->u16Width != stRotAfterSize.u16Width
                || pstCropRect->u16Height != stRotAfterSize.u16Height)
            {
                DBG_WRN(190, "output port%d,set size(%d,%d,%d,%d), no support crop, adjust rect(%d,%d,%d,%d)\n", portId, pstCropRect->u16X,
                        pstCropRect->u16Y, pstCropRect->u16Width, pstCropRect->u16Height, 0, 0, stRotAfterSize.u16Width,
                        stRotAfterSize.u16Height);
                pstCropRect->u16X      = 0;
                pstCropRect->u16Y      = 0;
                pstCropRect->u16Width  = stRotAfterSize.u16Width;
                pstCropRect->u16Height = stRotAfterSize.u16Height;
            }
        }
        else if (portId == E_MI_ISP_OUTPUTPORT1)
        {
            MI_SYS_WindowSize_t stOutputAlign;

            CamOsMemset(&stOutputAlign, 0, sizeof(MI_SYS_WindowSize_t));
            if (!pstOutputPortRes->bUserSet)
            {
                pstCropRect->u16X      = 0;
                pstCropRect->u16Y      = 0;
                pstCropRect->u16Width  = stRotAfterSize.u16Width;
                pstCropRect->u16Height = stRotAfterSize.u16Height;
            }

            if (MI_ISP_CHECK_CropValid(pstCropRect, &stRotAfterSize) != MI_SUCCESS)
            {
                DBG_WRN(218, "chn %d pass%d port1 crop invalid \n", pstChnRes->chnId, pstPassCommonRes->ePassId);
            }

            MI_ISP_PLATFORM_GetOutputAlign(pstOutputPortRes->stOrgOutPutParam.ePixelFormat, pstOutputPortRes->stOrgOutPutParam.eCompressMode,
                                           &stOutputAlign);
            pstCropRect->u16Width  = pstCropRect->u16Width / stOutputAlign.u16Width * stOutputAlign.u16Width;
            pstCropRect->u16Height = pstCropRect->u16Height / stOutputAlign.u16Height * stOutputAlign.u16Height;
        }

        if (MI_ISP_CHECK_OutputSizeValid(&pstOutputPortRes->stOrgOutPutParam) != MI_SUCCESS)
        {
            DBG_WRN(255, "dev %u, chn %u, port %u, MI_ISP_CHECK_OutputSizeValid failed\n", pstPassCommonRes->devId, pstPassCommonRes->chnId,
                    portId);
            return MI_ERR_ISP_ILLEGAL_PARAM;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_SetChnSmoothZoom(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                            mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_ISP_IMPL_ZoomInfo_t *   pstZoomInfo      = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_U32                     u32CurIndex      = pstZoomInfo->u32CurZoomIndex;
    MI_U32                     u32NextIndex     = pstZoomInfo->u32NextZoomIndex;
    MI_U32                     u32FromIndex     = 0;
    MI_U32                     u32CurSnrId      = 0;

    if (pstZoomInfo->bStartFirst == TRUE)
    {
        u32FromIndex = pstZoomInfo->stZoomAttr.u32FromEntryIndex;
        u32CurSnrId  = 0;
        MI_ISP_DRVCFG_GetSwitchSensorId(pstChnRes->stSubChnRes[0].eSensorBindId, &u32CurSnrId,
                                        pstZoomInfo->pVirZoomTable[u32FromIndex].u8ZoomSensorId);
        if (pstZoomInfo->pVirZoomTable[u32FromIndex].u8ZoomSensorId != u32CurSnrId)
        {
            pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR;
            pstChnRes->bStart        = FALSE;
        }
        u32NextIndex             = u32FromIndex;
        pstZoomInfo->bStartFirst = FALSE;
    }

    if (pstZoomInfo->eZoomStatus != E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR)
    {
        u32CurIndex = u32NextIndex;
        _MI_ISP_PASS_GetNextZoomIndex(pstChnRes, u32CurIndex, &u32NextIndex);
        if (pstZoomInfo->eZoomMode == E_MI_ISP_PORT_ZOOM_DIRECT_MODE)
        {
            u32NextIndex = pstZoomInfo->stZoomAttr.u32FromEntryIndex;
        }

        if (u32CurIndex < pstZoomInfo->u32EntryNum)
        {
            CamOsMemcpy(&pstZoomInfo->stZoomCropWin, &pstZoomInfo->pVirZoomTable[u32CurIndex].stCropWin, sizeof(MI_SYS_WindowRect_t));
            pstChnRes->bStart = TRUE;
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 668, "curindex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32CurIndex,
                       pstZoomInfo->pVirZoomTable[u32CurIndex].stCropWin.u16X, pstZoomInfo->pVirZoomTable[u32CurIndex].stCropWin.u16Y,
                       pstZoomInfo->pVirZoomTable[u32CurIndex].stCropWin.u16Width,
                       pstZoomInfo->pVirZoomTable[u32CurIndex].stCropWin.u16Height,
                       pstZoomInfo->pVirZoomTable[u32CurIndex].u8ZoomSensorId);
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 675, "u32NextIndex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32NextIndex,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16X, pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Y,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Width,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Height,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].u8ZoomSensorId);
            if (pstZoomInfo->pVirZoomTable[u32CurIndex].u8ZoomSensorId != pstZoomInfo->pVirZoomTable[u32NextIndex].u8ZoomSensorId)
            {
                pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR;
            }
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 688, "ZOOM status %d \n", pstZoomInfo->eZoomStatus);
        }
        else
        {
            DBG_ERR(692, "zoom index %d over range entry num %d \n", u32CurIndex, pstZoomInfo->u32EntryNum);
        }
    }

    if (pstZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR)
    {
        pstZoomInfo->u16ZoomChangeSnrTaskFence = pstInputTask->u16TaskFence;
        pstChnRes->bStart                      = FALSE;
    }
    pstZoomInfo->u32CurZoomIndex  = u32CurIndex;
    pstZoomInfo->u32NextZoomIndex = u32NextIndex;

    return MI_SUCCESS;
}

static MI_BOOL _MI_ISP_PASS_IsFrameDone(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U16 u16TaskFence, void *pTaskDrvPrivData,
                                        MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_BOOL bDone        = FALSE;
    MI_U16 u16ReadFence = 0;

    if (pstMHALCMDQ)
    {
        u16ReadFence = MI_ISP_DRVCFG_ReadFence(pstMHALCMDQ);
        if (_MI_ISP_PASS_CheckFenceDone(u16ReadFence, u16TaskFence))
        {
            bDone = TRUE;
        }
    }
    else
    {
        if (pstDevRes->stIspIsrAttr.u32FrameDoneCnt > (MI_U32)pTaskDrvPrivData)
        {
            bDone = TRUE;
        }
        else
        {
            bDone = FALSE;
        }
    }

    MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 8, 872, "taskfence %d, task IsrNum %d, readfence %d, isp isrcnt %d \n",
               u16TaskFence, (MI_U32)pTaskDrvPrivData, u16ReadFence, pstDevRes->stIspIsrAttr.u32FrameDoneCnt);

    return bDone;
}

static MI_S32 _MI_ISP_PASS_SetSwitchSensor(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                           MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ZoomInfo_t *    pstZoomInfo      = &pstChnRes->stZoomInfo;
    MI_ISP_IMPL_PassInputRes_t *pstInputPortRes  = &pstPassCommonRes->stInputPortRes[0];
    MI_ISP_IMPL_PassDbgInfo_t * pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_U32                      u32VifDevId      = 0;
    MHalVpeSensorID_e           eSnrBindId       = E_MHAL_VPE_SENSOR_INVALID;
    MI_U32                      u32ZoomSnrId     = 0;

    if (pstZoomInfo->eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR
        && pstOutputTask->u16TaskFence >= pstZoomInfo->u16ZoomChangeSnrTaskFence)
    {
        if (pstInputPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_VIF)
        {
            u32VifDevId  = pstInputPortRes->stBindModeInfo.u8DevId;
            eSnrBindId   = pstChnRes->stSubChnRes[0].eSensorBindId;
            u32ZoomSnrId = pstZoomInfo->pVirZoomTable[pstZoomInfo->u32NextZoomIndex].u8ZoomSensorId;
            MI_ISP_DRVCFG_VifMask(u32VifDevId, TRUE);
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 730, "sensor bind %d u8SensorId %d, sensormask %d\n", eSnrBindId, u32ZoomSnrId,
                       pstChnRes->stIspChnAttr.u32SensorBindId);
            MI_ISP_DRVCFG_SwitchSensor(eSnrBindId, u32ZoomSnrId);
            MI_ISP_DRVCFG_VifMask(u32VifDevId, FALSE);
        }
        else
        {
            DBG_ERR(722, "zoom switch sensor, input bind moduleid %d, not vif, cannot do switch sensor id \n",
                    pstInputPortRes->stBindModeInfo.eModId);
        }
        pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_START;
        pstChnRes->bStart        = TRUE;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_IsNeedIspInputCfg(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes,
                                             MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                             MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_BOOL                    bChnParamChange   = FALSE;
    MI_BOOL                    bInputChanged     = FALSE;
    MI_BOOL                    bHWOffsetChanged  = FALSE;
    MI_BOOL                    bY2bEnableChanged = FALSE;
    MI_BOOL                    bDmaFbcEnable     = FALSE;
    MHalVpeIspRotationType_e   eMhalIspRotType   = E_MHAL_ISP_ROTATION_Off;
    MI_ISP_IMPL_PassDbgInfo_t *pstPassDebugInfo  = &pstPassCommonRes->stPassDbgInfo;

    if (pstPassDebugInfo->u64HalInputCfgCnt != 0 && MI_ISP_CHECK_InputModeChanged(pstPassCommonRes, pstSubChnRes) == TRUE)
    {
        DBG_ERR(427, "pass %d, FinishTaskCnt %d,InputModeChanged ,need recreate chn\n", pstPassCommonRes->ePassId,
                (MI_U32)pstPassDebugInfo->u64FinishTaskCnt);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stOrgIspChnParam, &eMhalIspRotType);
    pstSubChnRes->eCompressMode = pstInputBuffInfo->eCompressMode;
    bDmaFbcEnable               = pstSubChnRes->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT ? TRUE : FALSE;
    _MI_ISP_PASS_GetWdmaId(pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo, &pstSubChnRes->eWdmaId);
    if (CamOsAtomicRead(&pstDevRes->stDevAtomRealtimeBind) > 0)
    {
        pstSubChnRes->eWdmaId = E_MHAL_VPE_BIND_WDMA_INVALID;
    }
    pstSubChnRes->eMhalInputType = (pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo >> 56) & 1
                                       ? E_MHAL_ISP_INPUT_THERMALIR
                                       : E_MHAL_ISP_INPUT_TYPE;

    bY2bEnableChanged = MI_ISP_CHECK_Y2BChange(pstSubChnRes, pstPassCommonRes);
    bChnParamChange   = MI_ISP_CHECK_ChnParamChange(pstSubChnRes, eMhalIspRotType);
    bInputChanged     = MI_ISP_CHECK_InputAttrChanged(pstSubChnRes, &pstPassCommonRes->stInputPortRes[0], pstInputBuffInfo);
    bHWOffsetChanged  = pstSubChnRes->stMhalIspInputCfg.u32RdmaHwStartOffsetX != pstSubChnRes->u16RdmaStartX;

    if (pstSubChnRes->eWdmaId != pstSubChnRes->stMhalIspInputCfg.eBindWdma
        && !MI_ISP_CHECK_SensorPadIsValid(pstChnRes, pstSubChnRes, pstPassCommonRes, pstInputBuffInfo))
    {
        DBG_ERR(468, "check sensor pad ERR!\n");
        return MI_SUCCESS;
    }
    MI_ISP_DRVCFG_GetSensorMaxFps(pstSubChnRes->eSensorBindId, &pstSubChnRes->u32MaxFps);

    if (bInputChanged || bHWOffsetChanged || bChnParamChange || bY2bEnableChanged || pstSubChnRes->bNeedIspPDAFCfg
        || pstSubChnRes->eWdmaId != pstSubChnRes->stMhalIspInputCfg.eBindWdma
        || bDmaFbcEnable != pstSubChnRes->stMhalIspInputCfg.u32DmaFbcEnable
        || pstSubChnRes->u32MaxFps != pstSubChnRes->stMhalIspRotCfg.u32MaxFps
        || pstSubChnRes->eMhalInputType != pstSubChnRes->stMhalIspInputCfg.enInType)
    {
        DBG_KMSG(481,
                 "bInputChanged %d, bHWOffsetChanged %d, bChnParamChange %d, bY2bEnableChanged %d, bNeedIspPDAFCfg %d, wdmaid(%d,%d), "
                 "acken(%d,%d), maxfps(%d, %d), InType(%d, %d)\n",
                 bInputChanged, bHWOffsetChanged, bChnParamChange, bY2bEnableChanged, pstSubChnRes->bNeedIspPDAFCfg, pstSubChnRes->eWdmaId,
                 pstSubChnRes->stMhalIspInputCfg.eBindWdma, pstSubChnRes->u8MhalAcktieMask,
                 pstSubChnRes->stMhalIspInputCfg.u8ForceIspAckTieMask, pstSubChnRes->u32MaxFps, pstSubChnRes->stMhalIspRotCfg.u32MaxFps,
                 pstSubChnRes->eMhalInputType, pstSubChnRes->stMhalIspInputCfg.enInType);
        if (!pstSubChnRes->bHwReset && CamOsAtomicRead(&pstPassCommonRes->stAtomTask) != 0)
        {
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 494,
                       "dev %d chn %d pass %d MHalVpeIspInputConfig but atom !=0 drop input, layouttype %d\n", pstSubChnRes->u32MhalDevId,
                       pstSubChnRes->u32MhalChnId, pstPassCommonRes->ePassId, pstInputBuffInfo->ePhylayoutType);
            return E_MI_ERR_BUSY;
        }
        pstSubChnRes->bNeedIspInputCfg = TRUE;
        if (eMhalIspRotType != E_MHAL_ISP_ROTATION_Off && pstPassCommonRes->u32NeedDropFrameCnt == 0)
        {
            pstPassCommonRes->u32NeedDropFrameCnt = 1;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_Lock(MI_U32 devId, MI_U32 chnId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];

    if (chnId < MI_ISP_MAX_CHN_NUM)
    {
        CamOsRwsemDownRead(pstDevRes->pstIspChnnRwMutex[chnId]);
    }

    if (chnId >= MI_ISP_MAX_CHN_NUM || pstDevRes->pstChnRes[chnId] == NULL || pstDevRes->pstChnRes[chnId]->bCreate != TRUE)
    {
        DBG_WRN(1102, "dev %d chnid %d, no create \n", devId, chnId);
        if (chnId < MI_ISP_MAX_CHN_NUM)
        {
            CamOsRwsemUpRead(pstDevRes->pstIspChnnRwMutex[chnId]);
        }
        return MI_ERR_ISP_INVALID_CHNID;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_UnLock(MI_U32 devId, MI_U32 chnId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];

    CamOsRwsemUpRead(pstDevRes->pstIspChnnRwMutex[chnId]);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_OnBarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                      mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_S32                       s32Ret           = MI_SUCCESS;

    MI_ISP_PASS_CHECK_NULL(1806, pUsrData, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1807, pstInputTask, MI_ERR_ISP_NULL_PTR);
    ePassId = pstInputTask->u8PassId;
    MI_BUG_ON(1810, ePassId != E_MI_ISP_PRE_PASSID);

    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 1814, "Pass %d Chn %d flow \n", ePassId, pstInputTask->u16ChnId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stBarierFuncDbg);

    if (!MI_ISP_CHECK_IsMultiPlane(pstChnRes->u32MultidevTotalPlanenum))
    {
        if (MI_ISP_DRVCFG_WaitDone(pstDevRes, pstChnRes, &pstChnRes->stSubChnRes[0], pstInputTask, pstPassCommonRes, pstDevRes->pstCmdQInf)
            != MI_SUCCESS)
        {
            s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
            DBG_ERR(1831, "Dev %d, Chn %d, pass %d,MI_ISP_DRVCFG_WaitDone Fail cmdq %px\n", pstChnRes->devId, pstChnRes->chnId, ePassId,
                    pstDevRes->pstCmdQInf);
            goto EXIT;
        }
        MI_ISP_DRVCFG_LdcBarrier(pstDevRes, pstDevRes->pstCmdQInf);
    }

    if (pstPassCommonRes->u32NeedDropFrameCnt)
    {
        pstPassCommonRes->u32NeedDropFrameCnt--;
    }

EXIT:
    MI_ISP_DEBUG_BarrierInputTask(pstDevRes, pstPassCommonRes);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return s32Ret;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                       MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    mi_sys_TaskStatus_e          eStatus          = E_MI_SYS_TASK_RUNING;

    MI_ISP_PASS_CHECK_NULL(1867, pUsrData, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1868, pstInputTask, MI_ERR_ISP_NULL_PTR);
    ePassId       = pstInputTask->u8PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 1874, "Pass %d Chn %d flow \n", ePassId, pstInputTask->u16ChnId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stCheckInFuncDbg);
    if (_MI_ISP_PASS_IsFrameDone(pstMHALCMDQ, pstInputTask->u16TaskFence, pstInputTask->pInputTaskDrvPrivData, pstDevRes, pstPassCommonRes)
        == TRUE)
    {
        eStatus = E_MI_SYS_TASK_DONE;
    }

    MI_ISP_DEBUG_CheckInputTask(pstPassCommonRes, &eStatus);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return eStatus;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnDequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                   void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    CamOsTimespec_t              stTime;

    MI_ISP_PASS_CHECK_NULL(1911, pUsrData, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1912, pstInputTask, MI_ERR_ISP_NULL_PTR);
    ePassId       = pstInputTask->u8PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 1920, "Pass %d Chn %d flow \n", ePassId, pstInputTask->u16ChnId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    MI_ISP_DEBUG_DequeInputTask(pstPassCommonRes, pstInputTask);
    CamOsGetMonotonicTime(&stTime);
    MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x80, 1932, "isp devid %d, chnid %d, dequeue time %llu, phyaddr %llu\n",
               pstDevRes->devId, pstInputTask->u16ChnId, (MI_U64)(stTime.nSec * 1000000 + stTime.nNanoSec / 1000),
               pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return E_MI_SYS_TASK_DONE;
}

MI_S32 MI_ISP_PASS_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *u8PassId,
                                                       MI_U8 *u8PortId, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    MI_ISP_PASS_CHECK_NULL(2306, u8PassId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2307, u8PortId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2308, pstChnPort, MI_ERR_ISP_NULL_PTR);

    if (MI_ISP_PASS_Lock(pstChnPort->u32DevId, pstChnPort->u32ChnId) != MI_SUCCESS)
    {
        return MI_ERR_ISP_BUSY;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstChnPort->u32DevId].pstChnRes[pstChnPort->u32ChnId];
    *u8PassId = pstChnRes->stInPortRes[pstChnPort->u32PortId].ePassId;
    *u8PortId = pstChnRes->stInPortRes[pstChnPort->u32PortId].u8PassPortId;
    MI_ISP_PASS_UnLock(pstChnPort->u32DevId, pstChnPort->u32ChnId);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *u8PassId,
                                                        MI_U8 *u8PortId, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    MI_ISP_PASS_CHECK_NULL(2328, u8PassId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2329, u8PortId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2330, pstChnPort, MI_ERR_ISP_NULL_PTR);

    if (MI_ISP_PASS_Lock(pstChnPort->u32DevId, pstChnPort->u32ChnId) != MI_SUCCESS)
    {
        return MI_ERR_ISP_BUSY;
    }
    pstChnRes = g_stIspModRes.stDevRes[pstChnPort->u32DevId].pstChnRes[pstChnPort->u32ChnId];
    *u8PassId = pstChnRes->stOutPortRes[pstChnPort->u32PortId].ePassId;
    *u8PortId = pstChnRes->stOutPortRes[pstChnPort->u32PortId].u8PassPortId;
    MI_ISP_PASS_UnLock(pstChnPort->u32DevId, pstChnPort->u32ChnId);

    return MI_SUCCESS;
}

MI_U32 MI_ISP_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *    pstDevRes     = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_IMPL_ChnRes_t *    pstChnRes     = NULL;
    MI_ISP_IMPL_SubChnRes_t * pstSubChnRes  = NULL;
    MI_U32                    chnId         = 0;
    MI_U32                    u32SubChnId   = 0;

    MI_ISP_DEBUG_DumpCmdqTimeOutInfo(pstDevRes);
    if (pstDevDbgAttr->bUseHwReset)
    {
        DBG_WRN(2707, "Dev %d reset \n", pstDevRes->devId);
        COMMON_ISP_Reset(pstDevRes->devId);
        for (chnId = 0; chnId < MI_ISP_MAX_CHN_NUM; chnId++)
        {
            pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
            if (pstChnRes != NULL && pstChnRes->bCreate == TRUE)
            {
                if (MI_ISP_PASS_Lock(pstDevRes->devId, chnId) != MI_SUCCESS)
                {
                    return E_MI_SYS_TASK_PREPARE_DROP;
                }
                pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[chnId];
                for (u32SubChnId = 0; u32SubChnId < pstChnRes->u32TotalMultiChnNum; u32SubChnId++)
                {
                    pstSubChnRes                              = &pstChnRes->stSubChnRes[u32SubChnId];
                    pstSubChnRes->stMhalIspInputCfg.u32Width  = 0;
                    pstSubChnRes->stMhalIspInputCfg.u32Height = 0;
                    pstSubChnRes->bHwReset                    = TRUE;
                }
                MI_ISP_PASS_UnLock(pstDevRes->devId, chnId);
            }
        }
        MI_ISP_DRVCFG_LdcReset(pstDevRes);
        pstDevDbgAttr->u32DevResetCnt++;
    }

    return MI_SUCCESS;
}

void MI_ISP_PASS_GetRealPLaneShfit(MI_ISP_IMPL_ChnRes_t *pChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    MI_U8 u8SensorPad = pstSubChnRes->eSensorBindId - E_MHAL_VPE_SENSOR0;
    MI_U8 i           = 0;

    if (pstSubChnRes->eSensorBindId == E_MHAL_VPE_SENSOR_INVALID || (pChnRes->u8SensorPadMap[0] == 0 && pChnRes->u8SensorPadMap[1] == 0))
    {
        pstSubChnRes->u32PlaneIndexShift = (MI_U8)pstSubChnRes->u32PlaneIndex;
        return;
    }

    for (i = 0; i < pChnRes->u32TotalMultiChnNum; i++)
    {
        if (pChnRes->u8SensorPadMap[i] == u8SensorPad)
        {
            pstSubChnRes->u32PlaneIndexShift = i;
            break;
        }
    }
    if (i == pChnRes->u32TotalMultiChnNum)
    {
        DBG_ERR(1152, "SensorMap err! use def map!\n");
        pstSubChnRes->u32PlaneIndexShift = (MI_U8)pstSubChnRes->u32PlaneIndex;
    }
}

MI_S32 MI_ISP_PASS_ParseOutPutPortSideBandMsg(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes,
                                              MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes   = &pstPassCommonRes->stOutputPortRes[1];
    MI_U32                       u32TotalPlaneNum   = pstChnRes->u32MultidevTotalPlanenum;
    MI_U64                       u64SideBandMsg     = 0;
    MI_U64                       u64SideBandMsgType = 0;
    MI_U64                       u64SideBandMsgData = 0;
    MI_U32                       u32PlaneId         = 0;
    MI_SYS_PixelFormat_e         ePixelFormat       = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;

    g_mi_sys_internal_apis.mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstChnRes->chnId, 0, 1, &u64SideBandMsg);
    u64SideBandMsgType = u64SideBandMsg >> 60;
    u64SideBandMsgData = u64SideBandMsg;
    for (u32PlaneId = 0; u32PlaneId < u32TotalPlaneNum; u32PlaneId++)
    {
        ePixelFormat                                                                 = pstOutputPortRes->stOutPutParam.ePixelFormat;
        pstOutputPortRes->stOutputBuffInfo.stPlaneBuffInfo[u32PlaneId].ePixelFormat = ePixelFormat;
    }
    if (u64SideBandMsgType == 9)
    {
        ePixelFormat = u64SideBandMsgData & 0xff;
        u32PlaneId   = (u64SideBandMsgData >> 8) & 0xf;
        if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX && u32PlaneId < u32TotalPlaneNum)
        {
            pstOutputPortRes->stOutputBuffInfo.stPlaneBuffInfo[u32PlaneId].ePixelFormat = ePixelFormat;
        }
    }
    MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 0x20, 1187,
               "SideBandMsgType: %llx, SideBandMsgData: %llx u32PlaneId: %d, ePixelFormat: %d\n", u64SideBandMsgType, u64SideBandMsgData,
               u32PlaneId, ePixelFormat);

    return MI_SUCCESS;
}

void MI_ISP_PASS_SetEnqueueMsg(MI_ISP_DEV devId, MI_ISP_CHANNEL chnId, MI_ISP_IMPL_PassId_e ePassId, MI_BOOL bEnqueue)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes  = &g_stIspModRes.stDevRes[devId];
    MI_U32 u32Enqueue = bEnqueue ? 1 : 0;

    g_mi_sys_internal_apis.mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, chnId, ePassId, 0, (MI_U64)u32Enqueue | 0x8000000000000000ULL);
}

MI_S32 MI_ISP_PASS_GetPassOutPortRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_IMPL_PassOutputRes_t **pstPassOutputPortRes)
{
    MI_ISP_IMPL_PassId_e         ePassId          = pstChnRes->stOutPortRes[portId].ePassId;
    MI_U8                        u8PassPortId     = pstChnRes->stOutPortRes[portId].u8PassPortId;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_S32                       s32Ret           = MI_SUCCESS;

    if (portId >= MI_ISP_MAX_PORT_NUM || ePassId != E_MI_ISP_PRE_PASSID)
    {
        *pstPassOutputPortRes = NULL;
        s32Ret                = MI_ERR_ISP_INVALID_PORTID;
        goto EXIT;
    }

    pstPassCommonRes      = &pstChnRes->stIspPrePassRes.stPassCommonRes;
    *pstPassOutputPortRes = &pstPassCommonRes->stOutputPortRes[u8PassPortId];
    if (*pstPassOutputPortRes == NULL)
    {
        DBG_ERR(2167, "dev %u, chn %u, port %u, pass %d, passport %d getispport fail\n", pstChnRes->devId, pstChnRes->chnId, portId,
                ePassId, u8PassPortId);
        s32Ret = MI_ERR_ISP_INVALID_PORTID;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_ISP_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevRes            = pUsrData;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes            = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes = NULL;

    MI_ISP_PASS_CHECK_NULL(2456, pstChnCurOutputPort, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2457, pstChnPeerInputPort, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2458, pUsrData, MI_ERR_ISP_NULL_PTR);

    DBG_KMSG(2460, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d), bindtype %d\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u8DevId,
             pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PassId, pstChnPeerInputPort->u8PortId, pstChnCurOutputPort->eModId,
             pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId,
             pstBindSetting->u16BindMode);

    if (pstChnCurOutputPort->u8PortId >= MI_ISP_MAX_PORT_NUM)
    {
        DBG_ERR(2470, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId,
                pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId);
        return MI_ERR_ISP_ILLEGAL_PARAM;
    }

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstChnCurOutputPort->u16ChnId];
    if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (pstChnCurOutputPort->u8PortId == E_MI_ISP_OUTPUTPORT0_REALSCL)
        {
            if (pstChnCurOutputPort->u8PassId != pstChnRes->stOutPortRes[0].ePassId || pstChnPeerInputPort->eModId != E_MI_MODULE_ID_SCL)
            {
                DBG_ERR(2483, "only output port%d support realtime bind MI_SCL \n", pstChnCurOutputPort->u8PortId);
            }
        }
        else
        {
            DBG_ERR(2496, "output port%d not support realtime\n", pstChnCurOutputPort->u8PortId);
        }
    }
    else if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        if (pstChnCurOutputPort->u8PortId != E_MI_ISP_OUTPUTPORT1 || pstChnCurOutputPort->u8PassId != pstChnRes->stOutPortRes[1].ePassId
            || pstChnPeerInputPort->eModId != E_MI_MODULE_ID_LDC)
        {
            DBG_ERR(2505, "only output port1 support HW_AUTOSYNC bind MI_LDC \n");
        }
    }
    else if (pstBindSetting->u16BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        DBG_ERR(2510, "bindmode %d, no support \n", pstBindSetting->u16BindMode);
    }

    if (MI_ISP_PASS_PORT_VALID(pstChnCurOutputPort, MI_ISP_MAX_PORT_NUM))
    {
        pstChnRes = g_stIspModRes.stDevRes[pstChnCurOutputPort->u8DevId].pstChnRes[pstChnCurOutputPort->u16ChnId];
        MI_ISP_IMPL_LockChn(pstChnRes);
        MI_ISP_PASS_GetPassOutPortRes(pstChnRes, pstChnCurOutputPort->u8PortId, &pstPassOutputPortRes);
        CamOsMemcpy(&pstPassOutputPortRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
        CamOsMemcpy(&pstPassOutputPortRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
        pstPassOutputPortRes->u32BindCnt++;
        MI_ISP_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(2529, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId,
                pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *       pstChnRes            = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes = NULL;

    DBG_KMSG(2539, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d)\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u8DevId,
             pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PassId, pstChnPeerInputPort->u8PortId, pstChnCurOutputPort->eModId,
             pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId);

    if (MI_ISP_PASS_PORT_VALID(pstChnCurOutputPort, MI_ISP_MAX_PORT_NUM))
    {
        pstChnRes = g_stIspModRes.stDevRes[pstChnCurOutputPort->u8DevId].pstChnRes[pstChnCurOutputPort->u16ChnId];
        MI_ISP_IMPL_LockChn(pstChnRes);
        MI_ISP_PASS_GetPassOutPortRes(pstChnRes, pstChnCurOutputPort->u8PortId, &pstPassOutputPortRes);
        pstPassOutputPortRes->u32BindCnt--;
        if (pstPassOutputPortRes->u32BindCnt == 0)
        {
            CamOsMemset(&pstPassOutputPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
            CamOsMemset(&pstPassOutputPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
            pstPassOutputPortRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            pstPassOutputPortRes->stBindModeInfo.eModId     = E_MI_MODULE_ID_MAX;
        }
        MI_ISP_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(2567, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId,
                pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId);
    }

    return MI_SUCCESS;
}

mi_sys_PassSkipMode_e MI_ISP_PASS_PostPassOnCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData)
{
    return _MI_ISP_PASS_CheckPassSkipMode(hDrvHandle, u16ChannelId, pUsrData, E_MI_ISP_POST_PASSID);
}

MI_S32 MI_ISP_PASS_AllotPlaneIndex(MI_ISP_IMPL_DevRes_t *pstMainDevRes, MI_ISP_CHANNEL chnId, MI_U32 u32SensorBindId)
{
    MI_U32                u32SubDevIdx = 0, u32SubChnIdx = 0, u32MaxSubChnId = 0;
    MI_U32                u32PlaneNum = 0, u32PlaneIndex = 0;
    MI_U32                u32SensorId      = 0;
    MI_ISP_IMPL_DevRes_t *pstSubDevRes     = NULL;
    MI_ISP_IMPL_ChnRes_t *pstSubDevChnRes  = NULL;
    MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes = pstMainDevRes->pstChnRes[chnId];

    for (u32SensorId = 0; u32SensorId < 8; u32SensorId++)
    {
        if (u32SensorBindId & (1 << u32SensorId))
        {
            u32PlaneNum++;
        }
        else if (u32SensorBindId == 0)
        {
            u32PlaneNum = 1;
        }
    }

    if (g_stIspModRes.pstModuleDbgAttr->s32ModuleTotalPlanenum > 0)
    {
        u32PlaneNum = g_stIspModRes.pstModuleDbgAttr->s32ModuleTotalPlanenum;
    }
    else if (u32PlaneNum < pstMainDevRes->u32MultiDevNum)
    {
        u32PlaneNum = pstMainDevRes->u32MultiDevNum;
    }
    pstMainDevChnRes->u32MultidevTotalPlanenum = u32PlaneNum;

    u32MaxSubChnId = u32PlaneNum / pstMainDevRes->u32MultiDevNum;
    if (u32PlaneNum % pstMainDevRes->u32MultiDevNum)
    {
        u32MaxSubChnId++;
    }

    for (u32SubDevIdx = 0; u32SubDevIdx < pstMainDevRes->u32MultiDevNum; u32SubDevIdx++)
    {
        pstSubDevRes                         = &g_stIspModRes.stDevRes[pstMainDevRes->au32SubDevId[u32SubDevIdx]];
        pstSubDevChnRes                      = pstSubDevRes->pstChnRes[chnId];
        pstSubDevChnRes->u32TotalMultiChnNum = 0;
    }

    for (u32SubChnIdx = 0; u32SubChnIdx < u32MaxSubChnId; u32SubChnIdx++)
    {
        for (u32SubDevIdx = 0; u32SubDevIdx < pstMainDevRes->u32MultiDevNum; u32SubDevIdx++)
        {
            if (u32PlaneIndex < u32PlaneNum)
            {
                pstSubDevRes    = &g_stIspModRes.stDevRes[pstMainDevRes->au32SubDevId[u32SubDevIdx]];
                pstSubDevChnRes = pstSubDevRes->pstChnRes[chnId];
                pstSubDevChnRes->u32TotalMultiChnNum++;

                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubDevId    = pstMainDevRes->au32SubDevId[u32SubDevIdx];
                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubDevChnId = chnId;
                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubChnId    = u32SubChnIdx;
                pstMainDevChnRes->stPlaneRes[u32PlaneIndex].bNeedWaitDone =
                    (u32SubDevIdx + 1 == pstMainDevRes->u32MultiDevNum || u32PlaneIndex + 1 == u32PlaneNum) ? TRUE : FALSE;
                DBG_KMSG(3466, "dev %u, chn %u subChn %u, u32TotalMultiChnNum %u, planeIndex %u, bWaitDone %u\n",
                         pstMainDevChnRes->stPlaneRes[u32PlaneIndex].u32SubDevId, chnId, u32SubChnIdx, pstSubDevChnRes->u32TotalMultiChnNum,
                         u32PlaneIndex, pstMainDevChnRes->stPlaneRes[u32PlaneIndex].bNeedWaitDone);
                u32PlaneIndex++;
            }
        }
    }
    DBG_KMSG(3475, "u32MultidevTotalPlanenum %u\n", pstMainDevChnRes->u32MultidevTotalPlanenum);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_GetSubChnResFromPlaneIndex(MI_ISP_IMPL_ChnRes_t *pstMainDevChnRes, MI_U32 u32PlaneIdx,
                                              MI_ISP_IMPL_SubChnRes_t **pstSubChnRes)
{
    MI_S32                s32Ret         = MI_SUCCESS;
    MI_U32                u32SubDevId    = pstMainDevChnRes->stPlaneRes[u32PlaneIdx].u32SubDevId;
    MI_U32                u32SubDevChnId = pstMainDevChnRes->stPlaneRes[u32PlaneIdx].u32SubDevChnId;
    MI_U32                u32SubChnId    = pstMainDevChnRes->stPlaneRes[u32PlaneIdx].u32SubChnId;
    MI_ISP_IMPL_ChnRes_t *pstChnRes      = NULL;

    *pstSubChnRes = NULL;
    pstChnRes     = g_stIspModRes.stDevRes[u32SubDevId].pstChnRes[u32SubDevChnId];
    if (pstChnRes != NULL)
    {
        *pstSubChnRes = &pstChnRes->stSubChnRes[u32SubChnId];
    }
    if (*pstSubChnRes == NULL)
    {
        s32Ret = MI_ERR_ISP_UNEXIST;
    }

    return s32Ret;
}

static MI_S32 _MI_ISP_PASS_NeedDropOutputBuff(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_DevRes_t *pstDevRes,
                                              MI_ISP_IMPL_PassId_e ePassId)
{
    MI_ISP_PORT                  portId            = 0;
    MI_U32                       u32PlaneIndex     = 0;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes         = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes  = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes  = NULL;
    MI_U32                       u32AllocBuffWidth = 0, u32AllocBuffHeight = 0;

    for (portId = 0; portId < MI_ISP_MAX_PORT_NUM; portId++)
    {
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        if (pstOutputTask->pastOutputPortBufInfo[portId])
        {
            MI_ISP_IMPL_BuffInfo_t stBuffInfo;

            CamOsMemset(&stBuffInfo, 0, sizeof(MI_ISP_IMPL_BuffInfo_t));
            MI_ISP_TRANS_FrameInfo(pstChnRes, pstOutputTask->pastOutputPortBufInfo[portId], &stBuffInfo);
            for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
            {
                if (stBuffInfo.ePhylayoutType == NORMAL_FRAME_DATA && g_stIspModRes.pstModuleDbgAttr->bDefaultDropFifoBuffer)
                {
                    if (pstOutputPortRes->eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
                    {
                        MI_U32 u32OverlapSize = 0;

                        MI_ISP_TRANS_OverlapToOffset(pstChnRes->eOverlap, &u32OverlapSize);
                        u32AllocBuffWidth = (pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width - u32OverlapSize)
                                            * pstChnRes->u32MultidevTotalPlanenum;
                        u32AllocBuffHeight = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height;
                    }
                    else if (pstOutputPortRes->eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
                    {
                        u32AllocBuffWidth  = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width;
                        u32AllocBuffHeight = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height * pstChnRes->u32MultidevTotalPlanenum;
                    }
                    else
                    {
                        u32AllocBuffWidth  = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width;
                        u32AllocBuffHeight = pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height;
                    }

                    if (pstOutputPortRes->bEnable == FALSE)
                    {
                        pstOutputTask->bRewindOutputPortBuf[portId] = TRUE;
                        DBG_WRN(931, "Dev %d, chn %d output port %d,enabel %d,drop fifo frame\n", pstDevRes->devId, pstChnRes->chnId, portId,
                                pstOutputPortRes->bEnable);
                    }
                    else if (u32AllocBuffWidth && u32AllocBuffHeight
                             && (stBuffInfo.stBufferRect.u16Width != u32AllocBuffWidth
                                 || stBuffInfo.stBufferRect.u16Height != u32AllocBuffHeight
                                 || stBuffInfo.stPlaneBuffInfo[u32PlaneIndex].ePixelFormat
                                        != pstOutputPortRes->stOutputBuffInfo.stPlaneBuffInfo[u32PlaneIndex].ePixelFormat))
                    {
                        pstOutputTask->bRewindOutputPortBuf[portId] = TRUE;
                        DBG_WRN(945, "Dev %d, chn %d output port %d, cur user config(%d,%d,%d),bufferinfo(%d,%d,%d),drop fifo frame\n",
                                pstDevRes->devId, pstChnRes->chnId, portId, pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Width,
                                pstOutputPortRes->stOrgOutPutParam.stCropRect.u16Height,
                                pstOutputPortRes->stOutputBuffInfo.stPlaneBuffInfo[u32PlaneIndex].ePixelFormat,
                                stBuffInfo.stBufferRect.u16Width, stBuffInfo.stBufferRect.u16Height,
                                stBuffInfo.stPlaneBuffInfo[u32PlaneIndex].ePixelFormat);
                        DBG_WRN(956, "u32AllocBuffWidth %u, u32AllocBuffHeight %u, TotalPlanenum %u\n", u32AllocBuffWidth,
                                u32AllocBuffHeight, pstChnRes->u32MultidevTotalPlanenum);
                    }
                }
            }
        }
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_ISP_PASS_NeedDropTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                         MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes    = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
    MI_BOOL               bNeedDrop    = FALSE;
    MI_U8                 u8PortId     = 0;
    MI_U8                 u8NodeId     = 0;
    MI_U16                u16TaskFence = 0;

    if (pstChnRes->stCustSegAttr.eMode == E_MI_ISP_CUST_SEG_MODE_NONE)
    {
        if (pstMHALCMDQ)
        {
            u16TaskFence = pstOutputTask->u16TaskFence;
            for (u8NodeId = 0; u8NodeId < MI_ISP_MAX_DROP_FENCE_NUM; u8NodeId++)
            {
                if (pstDevRes->stIspDropFence[u8NodeId].bStatus == TRUE)
                {
                    if (u16TaskFence == pstDevRes->stIspDropFence[u8NodeId].u16DropFence
                        || u16TaskFence == pstDevRes->stIspDropFence[u8NodeId].u16DropFence + 1)
                    {
                        pstDevRes->stIspDropFence[u8NodeId].bStatus = FALSE;
                        bNeedDrop                                   = TRUE;
                    }
                    else if (u16TaskFence > pstDevRes->stIspDropFence[u8NodeId].u16DropFence)
                    {
                        DBG_WRN(998, "ISP DROP Fence %d missed, maybe picture is bad \n", pstDevRes->stIspDropFence[u8NodeId].u16DropFence);
                        pstDevRes->stIspDropFence[u8NodeId].bStatus      = FALSE;
                        pstDevRes->stIspDropFence[u8NodeId].u16DropFence = 0;
                    }
                }
            }
        }
        else
        {
            if (pstDevRes->stIspIsrAttr.eIspIrqStatus & E_MHAL_ISP_IRQ_FRAMEDROP)
            {
                bNeedDrop = TRUE;
            }
        }
    }

    for (u8PortId = 0; u8PortId < MI_ISP_MAX_PORT_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] && pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop)
        {
            pstOutputTask->bRewindOutputPortBuf[u8PortId] = TRUE;
        }
    }

    if (pstChnRes->bStart == FALSE)
    {
        bNeedDrop = TRUE;
    }

    return bNeedDrop;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                        MI_U64 u64MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    mi_sys_TaskStatus_e          eStatus          = E_MI_SYS_TASK_RUNING;

    MI_ISP_PASS_CHECK_NULL(1955, pUsrData, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1956, pstOutputTask, MI_ERR_ISP_NULL_PTR);
    ePassId       = pstOutputTask->u8PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 1962, "Pass %d Chn %d flow \n", ePassId, pstOutputTask->u16ChnId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstOutputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stCheckOutFuncDbg);
    if (_MI_ISP_PASS_IsFrameDone(pstMHALCMDQ, pstOutputTask->u16TaskFence, pstOutputTask->pOutputTaskDrvPrivData, pstDevRes, pstPassCommonRes)
        == TRUE)
    {
        eStatus = E_MI_SYS_TASK_DONE;
    }

    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        if (_MI_ISP_PASS_NeedDropTask(pstMHALCMDQ, pstOutputTask, pstDevRes, pstPassCommonRes) == TRUE)
        {
            DBG_KMSG(1985, "isp irq status %d, chnId:%d, FrameCnt(Cur/End)(%llu, %u) drop framefence %d, bstart %d\n",
                     pstDevRes->stIspIsrAttr.eIspIrqStatus, pstOutputTask->u16ChnId, pstPassDebugInfo->u64FinishTaskCnt,
                     pstPassCommonRes->u32NeedDropFrameCnt, pstOutputTask->u16TaskFence, pstChnRes->bStart);
            eStatus = E_MI_SYS_TASK_DROP;
        }
        if (eStatus == E_MI_SYS_TASK_DONE)
        {
            if (pstChnRes->eLastPass == ePassId)
            {
                _MI_ISP_PASS_SetSwitchSensor(pstChnRes, pstOutputTask, pstPassCommonRes);
            }
            _MI_ISP_PASS_NeedDropOutputBuff(pstOutputTask, pstDevRes, ePassId);
        }
    }

    MI_ISP_DEBUG_CheckOutputTask(pstPassCommonRes, &eStatus, pstOutputTask);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstOutputTask->u16ChnId);
    return eStatus;
}

static MI_S32 _MI_ISP_PASS_StInputRectConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_PassInputRes_t *pstPassInputPortRes = &pstPassCommonRes->stInputPortRes[0];
    MI_ISP_IMPL_BuffInfo_t *    pstInputBuffInfo    = &pstPassInputPortRes->stInputBuffInfo;
    MI_ISP_IMPL_SubChnRes_t *   pstSubChnRes        = NULL;
    MI_BOOL                     bUserSetInputCrop   = pstPassInputPortRes->bUserSetInputCrop;
    MI_S32                      s32Ret              = MI_SUCCESS;
    MI_U32                      u32PlaneIndex       = 0;

    if (!bUserSetInputCrop)
    {
        pstPassInputPortRes->stOrgInputRect.u16X      = pstInputBuffInfo->stBufferRect.u16X;
        pstPassInputPortRes->stOrgInputRect.u16Y      = pstInputBuffInfo->stBufferRect.u16Y;
        pstPassInputPortRes->stOrgInputRect.u16Width  = pstInputBuffInfo->stBufferRect.u16Width;
        pstPassInputPortRes->stOrgInputRect.u16Height = pstInputBuffInfo->stBufferRect.u16Height;
    }

    if (MI_ISP_PLATFORM_SupportInputCrop(pstPassCommonRes) == TRUE)
    {
        if (MI_ISP_CHECK_CropValid(&pstPassInputPortRes->stOrgInputRect, &pstInputBuffInfo->stBufferRect) != MI_SUCCESS)
        {
            DBG_WRN(124, "dev %d chn %d pass%d input crop invalid \n", pstChnRes->devId, pstChnRes->chnId, pstPassCommonRes->ePassId);
        }
        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            _MI_ISP_PASS_GetInRdmaCropYCShift(pstPassInputPortRes, pstInputBuffInfo, pstSubChnRes);
        }
    }
    else if (bUserSetInputCrop == TRUE)
    {
        s32Ret = MI_ERR_ISP_ILLEGAL_PARAM;
        DBG_ERR(136, "dev %d chn %d pass%d set inputcrop(%d, %d, %d, %d), not support layouttype %d, compress %d \n", pstChnRes->devId,
                pstChnRes->chnId, pstPassCommonRes->ePassId, pstPassInputPortRes->stOrgInputRect.u16X,
                pstPassInputPortRes->stOrgInputRect.u16Y, pstPassInputPortRes->stOrgInputRect.u16Width,
                pstPassInputPortRes->stOrgInputRect.u16Height, pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eCompressMode);
    }

    if (MI_ISP_CHECK_InputSizeValid(pstChnRes, pstPassCommonRes) != MI_SUCCESS)
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        DBG_WRN(146, "dev %d, chn %d, pass %d MI_ISP_CHECK_InputSizeValid fail, drop \n", pstChnRes->devId, pstChnRes->chnId,
                pstPassCommonRes->ePassId);
    }

    return s32Ret;
}

static MI_S32 _MI_ISP_PASS_CopySaveUserConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_PORT                  portId           = 0;
    MI_ISP_IMPL_SubChnRes_t *    pstSubChnRes     = NULL;
    MI_U32                       u32PlaneIndex    = 0;
    MI_ISP_IMPL_PassInputRes_t * pstInputPortRes  = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;

    if (pstChnRes->eFirstConfigPass == pstPassCommonRes->ePassId)
    {
        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            CamOsMemcpy(&pstSubChnRes->stIspChnParam, &pstSubChnRes->stOrgIspChnParam, sizeof(MI_ISP_ChnParam_t));
        }
    }

    pstInputPortRes = &pstPassCommonRes->stInputPortRes[0];
    CamOsMemcpy(&pstInputPortRes->stInputRect, &pstInputPortRes->stOrgInputRect, sizeof(MI_SYS_WindowRect_t));

    for (portId = 0; portId < MI_ISP_MAX_PORT_NUM; portId++)
    {
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        CamOsMemcpy(&pstOutputPortRes->stOutPutParam, &pstOutputPortRes->stOrgOutPutParam, sizeof(MI_ISP_OutPortParam_t));
        pstOutputPortRes->eIspBufLayout = pstOutputPortRes->eOrgIspBufLayout;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_IsNeedForceAckChange(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;
    MI_U32                   u32PlaneIndex = 0;
    MI_U8                    u8AckMask     = 0;

    if (pstPassCommonRes->ePassId == pstChnRes->eFirstConfigPass)
    {
        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            if (pstPassCommonRes->stOutputPortRes[0].stBindModeInfo.eModId == E_MI_MODULE_ID_SCL)
            {
                u8AckMask |= pstSubChnRes->u8MhalAcktieMask | 1;
            }
            else
            {
                u8AckMask |= pstSubChnRes->u8MhalAcktieMask & ~1;
            }
            if (pstSubChnRes->u8MhalAcktieMask != u8AckMask)
            {
                pstSubChnRes->u8MhalAcktieMask  = u8AckMask;
                pstSubChnRes->bNeedIspAckTieCfg = TRUE;
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_CopyInputToOutputBufferInfo(mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                              mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u8PortId = 0;

    for (u8PortId = 0; u8PortId < MI_ISP_MAX_PORT_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop          = pstInputTask->pastInputPortBufInfo[0]->bDrop;
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64SidebandMsg = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_SetOutputTaskDropFlag(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8 u8PortId = 0;

    for (u8PortId = 0; u8PortId < MI_ISP_MAX_PORT_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            if (pstPassCommonRes->u32NeedDropFrameCnt)
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = TRUE;
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_SetRootIsFrameSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_ChnRes_t *pstChnRes,
                                                     MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ISP_IMPL_PassInputRes_t *pstPassInputPortRes = &pstPassCommonRes->stInputPortRes[0];
    MI_U32                      u32PortId           = 0;
    MI_BOOL                     bFrame              = TRUE;

    for (u32PortId = 0; u32PortId < MI_ISP_MAX_PORT_NUM; u32PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId]
            && (pstPassInputPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
                || pstChnRes->stSubChnRes[0].stIspChnParam.eRot != E_MI_SYS_ROTATE_NONE
                || pstChnRes->stSubChnRes[0].stIspChnParam.bFlip == TRUE))
        {
            pstOutputTask->pastOutputPortBufInfo[u32PortId]->u64SidebandMsg = (MI_U64)bFrame | (MI_U64)5 << 60;
        }
    }

    return MI_SUCCESS;
}

mi_sys_TaskPrepareRes_e MI_ISP_PASS_OnPrepareOutputTaskMetaInfo(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                                mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_BOOL                      bAllFrameRateCtl = TRUE;
    mi_sys_TaskPrepareRes_e      eTaskPrepareRes  = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;

    MI_ISP_PASS_CHECK_NULL(1435, pstInputTask, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1436, pUsrData, MI_ERR_ISP_NULL_PTR);
    ePassId       = pstInputTask->u8PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 1442, "Pass %d Chn %d flow \n", ePassId, pstInputTask->u16ChnId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    MI_ISP_DRVCFG_LdcPrepare(pstDevRes, &pstPassCommonRes->stInputPortRes[0], pstMHALCMDQ, pstInputTask, pstOutputTask);

    if (!_MI_ISP_PASS_HaveOutputBuffer(pstOutputTask, pstPassCommonRes, &bAllFrameRateCtl))
    {
        MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 2, 1467,
                   "dev %d, chn %d, pass %d, all output not get output buffer, drop\n", pstChnRes->devId, pstChnRes->chnId, ePassId);
        eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    if (MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo(pstChnRes, pstPassCommonRes, pstOutputTask) != MI_SUCCESS)
    {
        DBG_ERR(1476, "dev %d, chn %d, pass %d MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo FAIL\n", pstDevRes->devId,
                pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
        eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    if (MI_ISP_CHECK_OutputBufferInfo(pstPassCommonRes, pstOutputTask) != MI_SUCCESS)
    {
        DBG_WRN(1484, "dev %d, chn %d, pass %d CheckOutputBuffInfo FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, ePassId);
        eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    if (_MI_ISP_PASS_IsNeedForceAckChange(pstChnRes, pstPassCommonRes) != MI_SUCCESS)
    {
        DBG_KMSG(1492, "dev %d, chn %d, pass %d _MI_ISP_PASS_IsNeedForceAckChange FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId, ePassId);
        eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    _MI_ISP_PASS_CopyInputToOutputBufferInfo(pstInputTask, pstOutputTask);
    _MI_ISP_PASS_SetOutputTaskDropFlag(pstPassCommonRes, pstOutputTask);
    MI_ISP_DRVCFG_SetModParamsToSys(pstChnRes, pstPassCommonRes, pstOutputTask);

    if (pstChnRes->eFirstConfigPass == ePassId)
    {
        if (MI_ISP_CHECK_ZoomInfoValid(&pstChnRes->stZoomInfo) == MI_SUCCESS)
        {
            _MI_ISP_PASS_SetZoomSideBandMsg(pstOutputTask, pstChnRes, pstPassCommonRes);
        }
        else
        {
            _MI_ISP_PASS_SetRootIsFrameSideBandMsg(pstOutputTask, pstChnRes, pstPassCommonRes);
        }
    }

EXIT:
    MI_ISP_DEBUG_PrepareOutTaskMetaInfo(pstDevRes, pstPassCommonRes, pstOutputTask, &eTaskPrepareRes);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return eTaskPrepareRes;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnEnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                   mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_BOOL                      bAllFrameRateCtl = TRUE;
    mi_sys_TaskStatus_e          eTaskStatus      = E_MI_SYS_TASK_DROP;
    MI_U8                        u8IspSubChnId    = 0;
    MI_U8                        u8AckMask        = 0;
    MI_U32                       u32PlaneIndex    = 0;
    MI_U32                       u32WaitDoneIndex = 0;
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_SubChnRes_t *    pstSubChnRes     = NULL;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo = NULL;
    MI_ISP_IMPL_PassInputRes_t * pstInputRes      = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_BuffInfo_t *     pstInputBuffInfo = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;

    MI_ISP_PASS_CHECK_NULL(1544, pstInputTask, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1545, pUsrData, MI_ERR_ISP_NULL_PTR);
    ePassId       = pstInputTask->u8PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 1551, "Pass %d Chn %d flow \n", ePassId, pstInputTask->u16ChnId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstInputRes      = &pstPassCommonRes->stInputPortRes[0];
    pstInputBuffInfo = &pstInputRes->stInputBuffInfo;
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stEnqueFuncDbg);
    MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x80, 1564, "devid %d, chnid %d, enqueue time %llu, phyaddr %llu\n", pstDevRes->devId,
               pstInputTask->u16ChnId, pstPassDebugInfo->stEnqueFuncDbg.u64EnterTime,
               pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);

    if (pstInputTask->u16MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL
        || (pstChnRes->bStart != TRUE && ePassId == E_MI_ISP_USER_PASSID))
    {
        MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 1580, "maxValidinputNum %d, inputbufferinfo %px, chn bstart %d\n",
                   pstInputTask->u16MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    pstDevRes->pstCmdQInf = pstMHALCMDQ;

    if (pstChnRes->eFirstConfigPass == ePassId)
    {
        pstSubChnRes = NULL;
        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            if (pstSubChnRes->bNeedIspPDAFCfg == TRUE)
            {
                if (MI_ISP_DRVCFG_SetPDAF(pstChnRes, pstSubChnRes, pstDevRes->pstCmdQInf) != MI_SUCCESS)
                {
                    DBG_ERR(1603, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetPDAF Fail \n", pstChnRes->devId, pstChnRes->chnId,
                            ePassId, u8IspSubChnId);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                pstSubChnRes->bNeedIspPDAFCfg = FALSE;
            }
            if (pstSubChnRes->bNeedIspSTACfg == TRUE)
            {
                if (MI_ISP_DRVCFG_SetSTA(pstChnRes, pstSubChnRes, pstDevRes->pstCmdQInf) != MI_SUCCESS)
                {
                    DBG_ERR(1615, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetSTA Fail \n", pstChnRes->devId, pstChnRes->chnId,
                            ePassId, u8IspSubChnId);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                pstSubChnRes->bNeedIspSTACfg = FALSE;
            }
            if (pstSubChnRes->bNeedIspInputCfg == TRUE)
            {
                if (MI_ISP_DRVCFG_InputCfg(pstChnRes, pstSubChnRes, pstInputBuffInfo, pstInputRes) != MI_SUCCESS)
                {
                    DBG_ERR(1639, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_InputCfg Fail \n", pstChnRes->devId, pstChnRes->chnId,
                            ePassId, u8IspSubChnId);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                if (pstSubChnRes->stMhalIspRotCfg.enRotType != E_MHAL_ISP_ROTATION_Off && pstPassCommonRes->u32NeedDropFrameCnt == 0)
                {
                    pstPassCommonRes->u32NeedDropFrameCnt = 1;
                }
                pstSubChnRes->bNeedIspInputCfg = FALSE;
                pstSubChnRes->bHwReset         = FALSE;
                pstPassDebugInfo->u64HalInputCfgCnt++;
            }
            if (pstSubChnRes->bNeedIspAckTieCfg == TRUE)
            {
                if (MI_ISP_DRVCFG_SetAck(pstChnRes, pstSubChnRes, pstDevRes->pstCmdQInf) != MI_SUCCESS)
                {
                    DBG_ERR(1661, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetAck Fail \n", pstChnRes->devId, pstChnRes->chnId,
                            ePassId, u8IspSubChnId);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                pstSubChnRes->bNeedIspAckTieCfg = FALSE;
            }
            if (MI_ISP_DRVCFG_NextFramePts(pstDevRes, pstInputTask, pstSubChnRes) != MI_SUCCESS)
            {
                DBG_ERR(1672, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_NextFramePts Fail \n", pstChnRes->devId, pstChnRes->chnId,
                        ePassId, u8IspSubChnId);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
        }
    }

    if (!_MI_ISP_PASS_HaveOutputBuffer(pstOutputTask, pstPassCommonRes, &bAllFrameRateCtl))
    {
        MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 1683, "Dev %d, Chn %d, pass %d, all output not get output buffer, drop \n",
                   pstChnRes->devId, pstChnRes->chnId, ePassId);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (pstMHALCMDQ == NULL)
    {
        pstInputTask->pInputTaskDrvPrivData   = (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt;
    }
    pstDevRes->u16TaskFence = pstOutputTask->u16TaskFence;

    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        pstSubChnRes = NULL;
        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
        if (MI_ISP_DRVCFG_LdcProcess(pstDevRes, pstSubChnRes, pstInputRes, pstMHALCMDQ, pstInputTask, pstOutputTask) == MI_SUCCESS)
        {
            u8AckMask = pstSubChnRes->u8MhalAcktieMask | 2;
        }
        else
        {
            u8AckMask = pstSubChnRes->u8MhalAcktieMask & ~2;
        }
        if (pstSubChnRes->u8MhalAcktieMask != u8AckMask)
        {
            pstSubChnRes->u8MhalAcktieMask = u8AckMask;
            if (MI_ISP_DRVCFG_SetAck(pstChnRes, pstSubChnRes, pstDevRes->pstCmdQInf) != MI_SUCCESS)
            {
                DBG_ERR(1729, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetAck Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId,
                        u8IspSubChnId);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
        }
        if (MI_ISP_DRVCFG_ProcessCfg(pstChnRes, pstSubChnRes, pstPassCommonRes, pstOutputTask, pstMHALCMDQ) != MI_SUCCESS)
        {
            DBG_ERR(1739, "Dev %d, Chn %d, pass %d, planeIdx %d, MI_ISP_DRVCFG_ProcessCfg Fail \n", pstChnRes->devId, pstChnRes->chnId,
                    ePassId, u32PlaneIndex);
            eTaskStatus = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }
        if (MI_ISP_CHECK_IsMultiPlane(pstChnRes->u32MultidevTotalPlanenum) && MI_ISP_CHECK_IsWaitDoneIndex(pstChnRes, u32PlaneIndex))
        {
            for (; u32WaitDoneIndex <= u32PlaneIndex; u32WaitDoneIndex++)
            {
                MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32WaitDoneIndex, &pstSubChnRes);
                if (MI_ISP_DRVCFG_WaitDone(pstDevRes, pstChnRes, pstSubChnRes, pstInputTask, pstPassCommonRes, pstMHALCMDQ) != MI_SUCCESS)
                {
                    DBG_ERR(1757, "Dev %d, Chn %d, pass %d planeIdx %u,MI_ISP_DRVCFG_WaitDone Fail cmdq %px\n", pstChnRes->devId,
                            pstChnRes->chnId, ePassId, u32WaitDoneIndex, pstMHALCMDQ);
                    eTaskStatus = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                MI_ISP_DRVCFG_LdcStitchBarrier(pstDevRes, pstDevRes->pstCmdQInf);
            }
        }
    }

    if (pstInputTask->pastInputPortBufInfo[0] && pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME
        && pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
    {
        MI_ISP_PASS_SetEnqueueMsg(pstDevRes->devId, pstInputTask->u16ChnId, ePassId, TRUE);
    }
    eTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    if (eTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        CamOsAtomicIncReturn(&pstPassCommonRes->stAtomTask);
        CamOsAtomicIncReturn(&pstDevRes->stDevEnqAtom[pstPassCommonRes->chnId]);
    }
    MI_ISP_DEBUG_EnqueTask(pstDevRes, pstPassCommonRes, &eTaskStatus);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return eTaskStatus;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnDequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                    void *pUsrData)
{
    MI_ISP_IMPL_DevRes_t *       pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr    = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes        = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes = NULL;
    MI_ISP_IMPL_PassId_e         ePassId          = E_MI_ISP_PRE_PASSID;
    mi_sys_TaskStatus_e          eStatus          = E_MI_SYS_TASK_DONE;
    MI_U32                       u32PlaneIndex    = 0;

    MI_ISP_PASS_CHECK_NULL(2026, pUsrData, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(2027, pstOutputTask, MI_ERR_ISP_NULL_PTR);
    ePassId       = pstOutputTask->u8PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 2033, "Pass %d Chn %d flow \n", ePassId, pstOutputTask->u16ChnId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstOutputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
    {
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes = NULL;

        if (MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes) == MI_SUCCESS)
        {
            MI_ISP_DRVCFG_IspNotifyDone(pstSubChnRes);
        }
    }
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg);
    MI_ISP_DRVCFG_LdcNotifyDone(pstChnRes, pstOutputTask);

    if (CamOsAtomicRead(&pstPassCommonRes->stAtomTask) == 0)
    {
        eStatus = E_MI_SYS_TASK_DROP;
        DBG_ERR(2057, "atom==0, no enque, drop task\n");
    }
    else
    {
        CamOsAtomicDecReturn(&pstPassCommonRes->stAtomTask);
        CamOsAtomicDecReturn(&pstDevRes->stDevEnqAtom[pstPassCommonRes->chnId]);
    }

    MI_ISP_DEBUG_DequeOutputTask(pstDevRes, pstPassCommonRes, pstOutputTask);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstOutputTask->u16ChnId);
    return eStatus;
}

MI_S32 MI_ISP_PASS_CalcOutputAllocSize(MI_SYS_WindowRect_t *pstOrgRect, MI_SYS_WindowRect_t *pstDstRect, MI_U32 u32MultiNum,
                                       MI_ISP_IMPL_BufLayout_e eIspBufLayout)
{
    CamOsMemcpy(pstDstRect, pstOrgRect, sizeof(MI_SYS_WindowRect_t));
    switch (eIspBufLayout)
    {
        case E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT:
            pstDstRect->u16Width = pstOrgRect->u16Width * u32MultiNum;
            break;
        case E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM:
            pstDstRect->u16Height = pstOrgRect->u16Height * u32MultiNum;
            break;
        default:
            break;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_OutPutBufferConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes,
                                              mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig)
{
    MI_ISP_PORT                  portId           = 0;
    MI_U8                        u8PlaneIdx       = 0;
    MI_SYS_WindowRect_t          stDstSize;
    MI_ISP_IMPL_BufLayout_e      eIspBufLayout    = E_MI_ISP_BUF_LAYOUT_NORMAL;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes = NULL;
    MI_SYS_BufConf_t *           pstBufConf       = NULL;

    for (portId = 0; portId < MI_ISP_MAX_PORT_NUM; portId++)
    {
        pstOutputPortRes = &pstPassCommonRes->stOutputPortRes[portId];
        pstBufConf       = &pstBufConfig->astOutputPortPerfBufConfig[portId];
        if (pstOutputPortRes->bEnable == TRUE)
        {
            eIspBufLayout                                = pstOutputPortRes->eIspBufLayout;
            pstBufConf->u64TargetPts                     = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
            pstBufConf->bCrcCheck                        = pstOutputPortRes->stPortDebugInfo.bCrcCheck;
            pstBufConfig->bSupportInplaceProcess[portId] = FALSE;
            pstBufConfig->bNeedAllocOutputBuf[portId]    = TRUE;
            pstBufConfig->bAllocModParaInfo              = TRUE;

            CamOsMemset(&stDstSize, 0, sizeof(MI_SYS_WindowRect_t));
            MI_ISP_PASS_CalcOutputAllocSize(&pstOutputPortRes->stOutPutParam.stCropRect, &stDstSize, pstChnRes->u32MultidevTotalPlanenum,
                                            eIspBufLayout);

            switch (eIspBufLayout)
            {
                case E_MI_ISP_BUF_LAYOUT_NORMAL:
                case E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT:
                case E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM:
                    pstBufConf->eBufType                  = E_MI_SYS_BUFDATA_FRAME;
                    pstBufConf->stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                    pstBufConf->stFrameCfg.eFormat        = pstOutputPortRes->stOutPutParam.ePixelFormat;
                    pstBufConf->stFrameCfg.eCompressMode  = pstOutputPortRes->stOutPutParam.eCompressMode;
                    pstBufConf->stFrameCfg.u16Width       = stDstSize.u16Width;
                    pstBufConf->stFrameCfg.u16Height      = stDstSize.u16Height;
                    DBG_INFO(339, "port %d, width %d, height %d, pixel %d ,compress %d ,Crc %d\n", portId, pstBufConf->stFrameCfg.u16Width,
                             pstBufConf->stFrameCfg.u16Height, pstBufConf->stFrameCfg.eFormat, pstBufConf->stFrameCfg.eCompressMode,
                             pstBufConf->bCrcCheck);
                    break;
                case E_MI_ISP_BUF_LAYOUT_MULTIPLANE:
                    pstBufConf->eBufType                      = E_MI_SYS_BUFDATA_MULTIPLANE;
                    pstBufConf->stMultiPlaneCfg.u8SubPlaneNum = pstChnRes->u32MultidevTotalPlanenum;
                    for (u8PlaneIdx = 0; u8PlaneIdx < pstChnRes->u32MultidevTotalPlanenum; u8PlaneIdx++)
                    {
                        pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8PlaneIdx].eFormat =
                            pstOutputPortRes->stOutputBuffInfo.stPlaneBuffInfo[u8PlaneIdx].ePixelFormat;
                        pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8PlaneIdx].eCompressMode = pstOutputPortRes->stOutPutParam.eCompressMode;
                        pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8PlaneIdx].u16Width      = stDstSize.u16Width;
                        pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8PlaneIdx].u16Height     = stDstSize.u16Height;
                        DBG_INFO(364, "port %d, width %d, height %d, pixel %d ,compress %d ,Crc %d\n", portId,
                                 pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8PlaneIdx].u16Width,
                                 pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8PlaneIdx].u16Height,
                                 pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8PlaneIdx].eFormat,
                                 pstBufConf->stMultiPlaneCfg.stFrameCfgs[u8PlaneIdx].eCompressMode, pstBufConf->bCrcCheck);
                    }
                    break;
                default:
                    DBG_ERR(382, "eIspBufLayout %d not support\n", eIspBufLayout);
                    return E_MI_ERR_NOT_SUPPORT;
            }
        }
    }

    return MI_SUCCESS;
}

mi_sys_TaskPrepareRes_e MI_ISP_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                          mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_ISP_IMPL_PassId_e         ePassId            = E_MI_ISP_PRE_PASSID;
    mi_sys_TaskPrepareRes_e      ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    MI_ISP_IMPL_DevRes_t *       pstDevRes          = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *   pstDevDbgAttr      = NULL;
    MI_ISP_IMPL_ChnRes_t *       pstChnRes          = NULL;
    MI_ISP_IMPL_PassDbgInfo_t *  pstPassDebugInfo   = NULL;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes   = NULL;
    MI_ISP_IMPL_BuffInfo_t *     pstInputBuffInfo   = NULL;
    MI_U8                        u8IspSubChnId      = 0;

    MI_ISP_PASS_CHECK_NULL(1209, pstInputTask, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1210, pstBufConfig, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(1211, pUsrData, MI_ERR_ISP_NULL_PTR);
    ePassId       = pstInputTask->u8PassId;
    pstDevDbgAttr = &g_stIspModRes.pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_BUG_ON(1217, ePassId != E_MI_ISP_PRE_PASSID);
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 1219, "Pass %d Chn %d flow \n", ePassId, pstInputTask->u16ChnId);

    if (MI_ISP_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    pstChnRes        = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes, ePassId);
    pstInputBuffInfo = &pstPassCommonRes->stInputPortRes[0].stInputBuffInfo;
    pstPassDebugInfo = &pstPassCommonRes->stPassDbgInfo;
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassDebugInfo->stPrePareFuncDbg);

    if (pstInputTask->u16MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL || pstChnRes->bStart != TRUE)
    {
        MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 2, 1243, "maxinputnum %d, inputbufinfo %px, status %d \n",
                   pstInputTask->u16MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->bStart);
        goto DROP_EXIT;
    }

    if (CamOsAtomicRead(&pstDevRes->stDevAtomRealtimeBind) > 1
        && CamOsAtomicRead(&pstDevRes->stDevAtomRealtimeBind) > CamOsAtomicRead(&pstDevRes->stDevStartAtom))
    {
        DBG_WRN(1256, "chn %d drop, Current start atom %d\n", pstPassCommonRes->chnId, CamOsAtomicRead(&pstDevRes->stDevStartAtom));
        goto DROP_EXIT;
    }

    if (_MI_ISP_PASS_CheckWorkingAtomOverRange(pstPassCommonRes) == 1)
    {
        if (CamOsAtomicRead(&pstDevRes->stDevAtomRealtimeBind) > 1)
        {
            DBG_WRN(1269, "chn %d atom over,drop\n", pstPassCommonRes->chnId);
            goto DROP_EXIT;
        }
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }

    if (MI_ISP_TRANS_SysInputTaskToCommonBufferInfo(pstChnRes, pstPassCommonRes, pstInputTask, pstInputBuffInfo) != MI_SUCCESS)
    {
        DBG_ERR(1284, "dev %d, chn %d, pass %d TransSysInputTaskToCommonBufferInfo FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    if (MI_ISP_CHECK_InputBuffValid(pstDevRes, pstPassCommonRes, pstInputBuffInfo) != MI_SUCCESS)
    {
        DBG_ERR(1292, "dev %d, chn %d, pass %d CheckInputBuffValid FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    for (u8IspSubChnId = 0; u8IspSubChnId < pstChnRes->u32TotalMultiChnNum; u8IspSubChnId++)
    {
        if (MI_ISP_CHECK_ChnParamValid(pstDevRes->devId, pstChnRes->chnId, &pstChnRes->stSubChnRes[u8IspSubChnId].stOrgIspChnParam)
            != MI_SUCCESS)
        {
            DBG_ERR(1306, "dev %d, chn %d, pass %d CheckInputBuffValid FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId,
                    pstPassCommonRes->ePassId);
            goto DROP_EXIT;
        }
    }

    if (_MI_ISP_PASS_StInputRectConfig(pstChnRes, pstPassCommonRes) != MI_SUCCESS)
    {
        DBG_ERR(1315, "dev %d, chn %d, pass %d _MI_ISP_PASS_StInputRectConfig FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    if (_MI_ISP_PASS_StOutputRectConfig(pstChnRes, pstPassCommonRes) != MI_SUCCESS)
    {
        DBG_ERR(1323, "dev %d, chn %d, pass %d _MI_ISP_PASS_StOutputRectConfig FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    if (_MI_ISP_PASS_CopySaveUserConfig(pstChnRes, pstPassCommonRes) != MI_SUCCESS)
    {
        DBG_ERR(1331, "dev %d, chn %d, pass %d _MI_ISP_PASS_CopySaveUserConfig FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    MI_ISP_PASS_ParseOutPutPortSideBandMsg(pstDevRes, pstChnRes, pstPassCommonRes);

    if (_MI_ISP_PASS_OutPutBufferConfig(pstChnRes, pstPassCommonRes, pstInputTask, pstBufConfig) != MI_SUCCESS)
    {
        DBG_ERR(1340, "dev %d, chn %d, pass %d _MI_ISP_PASS_OutPutBufferConfig FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    if (_MI_ISP_PASS_GetDiParam(pstInputBuffInfo, &pstChnRes->stSubChnRes[0]) != MI_SUCCESS)
    {
        DBG_ERR(1348, "dev %d, chn %d, pass %d _MI_ISP_PASS_GetDiParam FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId,
                pstPassCommonRes->ePassId);
        goto DROP_EXIT;
    }

    if (pstChnRes->eFirstConfigPass == ePassId)
    {
        MI_U32                   u32PlaneIndex = 0;
        MI_ISP_IMPL_SubChnRes_t *pstSubChnRes  = NULL;

        for (u32PlaneIndex = 0; u32PlaneIndex < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIndex++)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes, u32PlaneIndex, &pstSubChnRes);
            if (_MI_ISP_PASS_IsNeedForceMateDataChange(pstSubChnRes, pstInputBuffInfo) != MI_SUCCESS)
            {
                DBG_ERR(1367, "dev %d, chn %d, pass %d _MI_ISP_PASS_IsNeedForceMateDataChange FAIL\n", pstDevRes->devId,
                        pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                goto DROP_EXIT;
            }
            if (_MI_ISP_PASS_IsNeedIspInputCfg(pstDevRes, pstChnRes, pstSubChnRes, pstPassCommonRes, pstInputBuffInfo) != MI_SUCCESS)
            {
                DBG_KMSG(1378, "dev %d, chn %d, pass %d _MI_ISP_PASS_IsNeedIspInputCfg FAIL\n", pstDevRes->devId, pstInputTask->u16ChnId,
                         pstPassCommonRes->ePassId);
                goto DROP_EXIT;
            }
        }
    }

    if (pstChnRes->eLastPass == ePassId)
    {
        if (MI_ISP_CHECK_ZoomInfoValid(&pstChnRes->stZoomInfo) == MI_SUCCESS)
        {
            _MI_ISP_PASS_SetChnSmoothZoom(pstChnRes, pstPassCommonRes, pstInputTask);
        }
    }

    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
    goto EXIT;

DROP_EXIT:
    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;

EXIT:
    MI_ISP_DEBUG_PrepareInputTask(pstDevRes, pstPassCommonRes, pstInputTask, &ePrePareTaskStatus);
    MI_ISP_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);
    return ePrePareTaskStatus;
}

#endif
