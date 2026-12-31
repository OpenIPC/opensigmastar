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

static MI_S32 _MI_ISP_PASS_SetZoomSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    u16 uVar1;
    MI_SYS_PixelFormat_e MVar2;
    MI_SYS_BufInfo_t **ppMVar3;
    MI_SYS_BufInfo_t *pMVar5;
    u32 uVar6;
    MI_SYS_BufInfo_t **ppMVar4;

    ppMVar3 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        ppMVar4 = ppMVar3 + 1;
        pMVar5 = *ppMVar3;
        if (pMVar5 != NULL)
        {
            MVar2 = pstPassCommonRes->stOutputPortRes[0].stOutputBuffInfo.ePixelFormat;
            uVar6 = (u32)pstChnRes->stZoomInfo.stZoomCropWin.u16Width;
            uVar1 = pstChnRes->stZoomInfo.stZoomCropWin.u16Height;
            *(u32 *)&pMVar5->u64SidebandMsg = (pstChnRes->stZoomInfo.stZoomCropWin.u16Y & 0xfff) << 0xd | (pstChnRes->stZoomInfo.stZoomCropWin.u16X & 0x1fff) | uVar6 << 0x19;
            *(MI_SYS_PixelFormat_e *)((int)&pMVar5->u64SidebandMsg + 4) = (MVar2 & 0xff) << 0x12 | (uVar6 & 0x1fff) >> 7 | (uVar1 & 0xfff) << 6 | 0x10000000;
            *(u32 *)((int)&(*ppMVar3)->u64SidebandMsg + 4) = *(u32 *)((int)&(*ppMVar3)->u64SidebandMsg + 4) | 0x8000000;
        }
        pstPassCommonRes = (MI_ISP_IMPL_PassCommonRes_t *) pstPassCommonRes->stOutputPortRes[0].stOutputBuffInfo.stPlaneBuffInfo[1].phyAddr;
        ppMVar3 = ppMVar4;
    } while (ppMVar4 != pstOutputTask->pastOutputPortBufInfo + 3);
    return 0;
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
    return 3;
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

static MI_BOOL _MI_ISP_PASS_HaveOutputBuffer(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_BOOL *pbAllFrameRateCtl)
{
    MI_BOOL MVar1;
    int iVar2;
    u32 uVar3;
    MI_ISP_IMPL_PassOutputRes_t *pMVar4;
    int v6;
    MI_SYS_BufInfo_t **ppMVar5;

    if (pstOutputTask == NULL)
    {
        if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1e) < 0)
            ISP_DBG_PRINT("[%s]:[%d]output task %px \n", __FUNCTION__, 0x413, NULL);
        MVar1 = 0;
        pstPassCommonRes->stPassDbgInfo.u32EnqueOutTaskNullCnt = pstPassCommonRes->stPassDbgInfo.u32EnqueOutTaskNullCnt + 1;
    }
    else
    {
        pMVar4 = pstPassCommonRes->stOutputPortRes;
        MVar1 = 0;
        v6 = 0;
        ppMVar5 = pstOutputTask->pastOutputPortBufInfo;
        do
        {
            if (*ppMVar5 == NULL)
            {
                if (pMVar4->bEnable == 1)
                {
                    uVar3 = (u32)pMVar4->stPortDebugInfo.u64GetOutputBuffFailCnt;
                    iVar2 = *(int *)((int)&pMVar4->stPortDebugInfo.u64GetOutputBuffFailCnt + 4);
                    *(u32 *)&pMVar4->stPortDebugInfo.u64GetOutputBuffFailCnt = uVar3 + 1;
                    *(u32 *)((int)&pMVar4->stPortDebugInfo.u64GetOutputBuffFailCnt + 4) = iVar2 + (u32)(0xfffffffe < uVar3);
                    *pbAllFrameRateCtl = pstOutputTask->bOutputPortMaskedByFrmrateCtrl[v6] & *pbAllFrameRateCtl;
                }
            }
            else
            {
                uVar3 = (u32)pMVar4->stPortDebugInfo.u64GetOutputBufferCnt;
                iVar2 = *(int *)((int)&pMVar4->stPortDebugInfo.u64GetOutputBufferCnt + 4);
                *(u32 *)&pMVar4->stPortDebugInfo.u64GetOutputBufferCnt = uVar3 + 1;
                *(u32 *)((int)&pMVar4->stPortDebugInfo.u64GetOutputBufferCnt + 4) = iVar2 + (u32)(0xfffffffe < uVar3);
                if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x18) < 0)
                    ISP_DBG_PRINT("[%s]:[%d]devid %d, chnid %d, port%d, enqueue time %llu, phyaddr %llu\n", __FUNCTION__, 0x422, pstPassCommonRes->devId, (u32)pstOutputTask->u16ChnId, v6, pstPassCommonRes->stPassDbgInfo.stEnqueFuncDbg.u64EnterTime, pMVar4->stOutputBuffInfo.stPlaneBuffInfo[0].phyAddr[0]);
                MVar1 = 1;
            }
            v6 = v6 + 1;
            pMVar4 = pMVar4 + 1;
            ppMVar5 = ppMVar5 + 1;
        } while (v6 != 3);
    }
    return MVar1;
}

MI_S32 MI_ISP_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_ISP_IMPL_PassId_e MVar1;
    u16 uVar2;
    MI_ISP_IMPL_ChnRes_t *pMVar3;

    if (pstPortBindCaps == NULL)
    {
        DBG_ERR(2326, "null pointer err\n");
    }
    else
    {
        if (pUsrData != NULL)
        {
            pMVar3 = g_stIspModRes.stDevRes[*(int *)((int)pUsrData + 0x9c)].pstChnRes [pstChnCurOutputPort->u16ChnId];
            MVar1 = (MI_ISP_IMPL_PassId_e)pstChnCurOutputPort->u8PassId;
            if ((((MVar1 == pMVar3->stOutPortRes[0].ePassId) && (pstChnCurOutputPort->u8PortId == 0)) && (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_SCL)) || (((MVar1 == pMVar3->stOutPortRes[3].ePassId && (pstChnCurOutputPort->u8PortId == 3)) && (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_LDC))))
            {
                uVar2 = 4;
            }
            else
            {
                if (((MVar1 == pMVar3->stOutPortRes[1].ePassId) && (pstChnCurOutputPort->u8PortId == 1) ) && (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_LDC))
                    pstPortBindCaps->u16ExtSupportedBindMode = pstPortBindCaps->u16ExtSupportedBindMode | 8;
                uVar2 = pstPortBindCaps->u16ExtSupportedBindMode | 1;
            }
            pstPortBindCaps->u16ExtSupportedBindMode = uVar2;
            return 0;
        }
        DBG_ERR(2327, "null pointer err\n");
    }
    return -0x5ff87ffa;
}

MI_BOOL MI_ISP_PASS_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar1;
    MI_ISP_IMPL_PassCommonRes_t *pMVar2;
    int v5;
    MI_ISP_IMPL_ChnRes_t **ppMVar3;
    MI_ISP_DEV MVar4;
    int iVar5;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    pMVar1 = g_stIspModRes.pstModuleDbgAttr;
    MVar4 = pstDevRes->devId;
    if ((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[MVar4].bPassUseCmdq[u8PassId] == 1)
    {
        if (u8PassId == 0)
        {
            iVar5 = 0;
            ppMVar3 = g_stIspModRes.stDevRes[MVar4].pstChnRes;
            do
            {
                v5 = 0;
                if ((*ppMVar3 != NULL) && (pMVar2 = MI_ISP_PASS_GetPassCommonRes(*ppMVar3,E_MI_ISP_PRE_PASSID), pMVar2->stInputPortRes[0].stBindSetting.u16BindMode == 4))
                {
                    *pu32CmdqSize = 0x176c0;
                    iVar5 = 1;
                    goto LAB_6000143e;
                }
                iVar5 = iVar5 + 1;
                ppMVar3 = ppMVar3 + 1;
            } while (iVar5 != 4);
            iVar5 = 0;
            *pu32CmdqSize = 0x2b8c0;
        }
        else
        {
            iVar5 = 0;
            v5 = 0;
            *pu32CmdqSize = (g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[MVar4].u32ChnMaxNumber * 0xaa60 + 0x16400;
        }
    }
    else
    {
        iVar5 = 0;
        v5 = 1;
    }
LAB_6000143e:
    if ((int)(pMVar1->stDevDbgAttr[MVar4].u32Dbglev << 0x1e) < 0)
        ISP_DBG_PRINT("[%s]:[%d]Dev %d,RejectCmdq %d,MaxNumber %d,cmdsize %d, HaveRealtimeChn %d\n", __FUNCTION__, 0xab5, pstDevRes->devId, v5, *pu32CmdqSize, pMVar1->stDevDbgAttr[MVar4].u32ChnMaxNumber, iVar5);
    return (MI_BOOL)v5;
}

MI_S32 MI_ISP_PASS_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                void *pUsrData)
{
    MI_BUG_ON(0x8fe, pstPortBindCaps == NULL);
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
    int iVar1;
    u32 v5;
    int v3;
    MI_ISP_DEV MVar2;

    MVar2 = pstPassCommonRes->devId;
    iVar1 = CamOsAtomicRead(&g_stIspModRes.stDevRes[MVar2].stDevAtomRealtimeBind);
    if (iVar1 < 2)
    {
        iVar1 = CamOsAtomicRead(&pstPassCommonRes->stAtomTask);
        v5 = (u32)pstPassCommonRes->u8InitAtomValue;
        if (iVar1 < (int)v5)
            return 0;
        if (-1 < (int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1e))
            return 1;
        v3 = 0x37;
    }
    else
    {
        iVar1 = CamOsAtomicRead(g_stIspModRes.stDevRes[MVar2].stDevEnqAtom + pstPassCommonRes->chnId);
        if (iVar1 < 1)
            return 0;
        if (-1 < (int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1e))
            return 1;
        v5 = (u32)pstPassCommonRes->u8InitAtomValue;
        v3 = 0x2c;
    }
    ISP_DBG_PRINT("[%s]:[%d]u32AtomTask = %d, Init %d, rewind\n", __FUNCTION__, v3, iVar1, v5);
    return 1;
}

MI_U32 MI_ISP_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_BOOL bVar1;
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar2;
    MI_BOOL MVar3;
    MI_U32 MVar5;
    MI_ISP_IMPL_PassCommonRes_t *pMVar6;
    int iVar7;
    MS_S32 MVar8;
    MI_ISP_IMPL_PassId_e ePassId;
    short sVar9;
    MI_ISP_DEV MVar10;
    int v3;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    pMVar2 = g_stIspModRes.pstModuleDbgAttr;
    ePassId = (MI_ISP_IMPL_PassId_e)u8PassId;
    if (pstDevRes == NULL)
    {
        DBG_ERR(2861, "null pointer err\n");
        MVar5 = (int)0xa0078006;
    }
    else
    {
        MVar10 = pstDevRes->devId;
        if (E_MI_ISP_POST_PASSID < ePassId)
            MI_SYS_Proc_BugOn(0xb31);
        if ((int)(pMVar2->stDevDbgAttr[MVar10].u32Dbglev << 0x1e) < 0)
            ISP_DBG_PRINT("[%s]:[%d]dev%d Pass %d flow \n", __FUNCTION__, 0xb32, ePassId, pstDevRes->devId);
        bVar1 = 1;
        sVar9 = 0x32;
        v3 = 0;
        do
        {
            pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[v3];
            if (((pstChnRes != NULL) && (pstChnRes->bCreate == 1)) && (MVar3 = MI_ISP_PASS_IsSkip(pstChnRes,ePassId), MVar3 == 0))
            {
                pMVar6 = MI_ISP_PASS_GetPassCommonRes(pstChnRes,ePassId);
                while (iVar7 = CamOsAtomicRead(&pMVar6->stAtomTask), iVar7 != 0)
                {
                    sVar9 = sVar9 + -1;
                    if (sVar9 == 0)
                    {
                        MVar10 = pstDevRes->devId;
                        iVar7 = CamOsAtomicRead(&pMVar6->stAtomTask);
                        DBG_WRN(2890, "dev%d, chn%d, try 1s, atom %d not ==0\n", pstDevRes->devId, v3, iVar7);
                        bVar1 = 0;
                        break;
                    }
                    CamOsMsSleep(0x14);
                }
            }
            v3 = v3 + 1;
        } while (v3 != 4);
        if (bVar1)
        {
            MVar8 = COMMON_ISP_PmPreSuspend(pstDevRes->devId,pMVar2->bEnableSuspendWaitDone);
            if (MVar8 == 1)
                return 0;
            DBG_ERR(2909, "isp dev%d SuspendNotify fail\n", pstDevRes->devId);
            COMMON_ISP_PmExitSuspend(pstDevRes->devId);
        }
        else
            DBG_ERR(2902, "isp dev%d not done, SuspendNotify fail\n", pstDevRes->devId);
        MVar5 = 0xffffffff;
    }
    return MVar5;
}

MI_S32 MI_ISP_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                             void *pUsrData)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = g_stIspModRes.pstModuleDbgAttr;
    MI_ISP_IMPL_DevRes_t *        pstDevRes        = pUsrData;
    MI_ISP_IMPL_DevDbgAttr_t *    pstDevDbgAttr    = NULL;

    MI_ISP_PASS_CHECK_NULL(0xb70, pUsrData, MI_ERR_ISP_NULL_PTR);
    pstDevDbgAttr = &pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_BUG_ON(0xb73, u8PassId >= E_MI_ISP_PASS_MAXNUM);
    MI_ISP_DBG(pstDevDbgAttr->u32Dbglev, 2, 0xb74, "dev%d Pass %d flow \n", pstDevRes->devId, u8PassId);

    if (pstDevRes->devId >= MI_ISP_MAX_DEVICE_NUM || g_stIspModRes.stDevRes[pstDevRes->devId].bCreate != TRUE)
    {
        DBG_ERR(0xb78, "devId %d no create \n", pstDevRes->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }
    if (COMMON_ISP_PmSuspend(pstDevRes->devId) != 1)
    {
        DBG_ERR(0xb80, "isp dev%d suspend fail\n", pstDevRes->devId);
        return MI_ERR_ISP_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar1;
    MI_S32 MVar3;
    MS_S32 MVar4;
    u32 uVar6;
    int iVar7;

    pMVar1 = g_stIspModRes.pstModuleDbgAttr;
    if (pUsrData == NULL)
    {
        DBG_ERR(2964, "null pointer err\n");
        MVar3 = -0x5ff87ffa;
    }
    else
    {
        iVar7 = *(int *)((int)pUsrData + 0x9c);
        if (2 < u8PassId)
            MI_SYS_Proc_BugOn(0xb97);
        if ((int)(pMVar1->stDevDbgAttr[iVar7].u32Dbglev << 0x1e) < 0)
            ISP_DBG_PRINT("[%s]:[%d]dev%d Pass %d flow \n", __FUNCTION__, 0xb98, (u32)u8PassId, *(int *)((int)pUsrData + 0x9c));
        if ((*(int *)((int)pUsrData + 0x9c) == 0) && (g_stIspModRes.stDevRes[0].bCreate == 1))
        {
            MVar4 = COMMON_ISP_PmResume(0);
            if (MVar4 == 1)
                return 0;
            uVar6 = *(u32 *)((int)pUsrData + 0x9c);
            DBG_ERR(2984, "isp dev%d resume fail\n", uVar6);
        }
        else
        {
            uVar6 = *(u32 *)((int)pUsrData + 0x9c);
            DBG_ERR(2972, "devId %d no create \n", uVar6);
        }
        MVar3 = -0x5ff87ff8;
    }
    return MVar3;
}

MI_S32 MI_ISP_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_ISP_IMPL_PassCommonRes_t *pMVar2;
    int iVar3;
    MI_S32 MVar4;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;

    DBG_KMSG(2403, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d), bindtype %d\n", pstChnCurInputPort->eModId, (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId, (u32)pstChnCurInputPort->u8PassId, (u32)pstChnCurInputPort->u8PortId, pstChnPeerOutputPort->eModId, (u32)pstChnPeerOutputPort->u8DevId, (u32)pstChnPeerOutputPort->u16ChnId, (u32)pstChnPeerOutputPort->u8PassId, (u32)pstChnPeerOutputPort->u8PortId, (u32)pstBindSetting->u16BindMode);
    if (((((pstChnCurInputPort->u8DevId != 0) || (g_stIspModRes.stDevRes[0].bCreate != 1)) || (3 < pstChnCurInputPort->u16ChnId)) || ((pstChnRes = g_stIspModRes.stDevRes[0].pstChnRes[pstChnCurInputPort->u16ChnId], pstChnRes == NULL || (pstChnRes->bCreate != 1)))) || (pstChnCurInputPort->u8PortId != 0))
    {
        DBG_ERR(2451, "isp dev%d chn %d, pass %d port %d not support \n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId, (u32)pstChnCurInputPort->u8PassId, (u32)pstChnCurInputPort->u8PortId);
        return 0;
    }
    pMVar2 = MI_ISP_PASS_GetPassCommonRes(pstChnRes,(u32)pstChnCurInputPort->u8PassId);
    MI_ISP_IMPL_LockChn(pstChnRes);
    if (pstBindSetting->u16BindMode == 4)
    {
        CamOsAtomicIncReturn(&g_stIspModRes.stDevRes[0].stDevAtomRealtimeBind);
        if ((pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF) || ((g_stIspModRes.stDevRes[0].bInputHaveRealtimeBind == 1 && (iVar3 = CamOsAtomicRead(&g_stIspModRes.stDevRes[0].stDevAtomRealtimeBind), iVar3 == 1))))
        {
            MVar4 = -0x5ff87ffd;
            DBG_ERR(2431, "isp dev%d,chn %d, pass %d, only Support realtime bind from vif, bInputHaveRealtimeBind %d \n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId, (u32)pstChnCurInputPort->u8PassId, (u32)g_stIspModRes.stDevRes[0].bInputHaveRealtimeBind);
            goto LAB_600027e4;
        }
        g_stIspModRes.stDevRes[0].bInputHaveRealtimeBind = 1;
    }
    MVar4 = 0;
    CamOsMemcpy(&pMVar2->stInputPortRes[0].stBindModeInfo,pstChnPeerOutputPort,0xc);
    CamOsMemcpy(&pMVar2->stInputPortRes[0].stBindSetting,pstBindSetting,10);
LAB_600027e4:
    MI_ISP_IMPL_UnLockChn(pstChnRes);
    return MVar4;
}

MI_S32 MI_ISP_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_ISP_IMPL_PassCommonRes_t *pMVar2;
    int iVar3;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;

    DBG_KMSG(2463, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d), bindtype %d\n", pstChnCurInputPort->eModId, (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId, (u32)pstChnCurInputPort->u8PassId, (u32)pstChnCurInputPort->u8PortId, pstChnPeerOutputPort->eModId, (u32)pstChnPeerOutputPort->u8DevId, (u32)pstChnPeerOutputPort->u16ChnId, (u32)pstChnPeerOutputPort->u8PassId, (u32)pstChnPeerOutputPort->u8PortId);
    if ((((pstChnCurInputPort->u8DevId == 0) && (g_stIspModRes.stDevRes[0].bCreate == 1)) && (pstChnCurInputPort->u16ChnId < 4)) && (((pstChnRes = g_stIspModRes.stDevRes[0].pstChnRes[pstChnCurInputPort->u16ChnId], pstChnRes != NULL && (pstChnRes->bCreate == 1)) && (pstChnCurInputPort->u8PortId == 0))))
    {
        pMVar2 = MI_ISP_PASS_GetPassCommonRes(pstChnRes,(u32)pstChnCurInputPort->u8PassId);
        MI_ISP_IMPL_LockChn(pstChnRes);
        CamOsAtomicDecReturn(&g_stIspModRes.stDevRes[0].stDevAtomRealtimeBind);
        iVar3 = CamOsAtomicRead(&g_stIspModRes.stDevRes[0].stDevAtomRealtimeBind);
        g_stIspModRes.stDevRes[0].bInputHaveRealtimeBind = 1 < iVar3;
        CamOsMemset(&pMVar2->stInputPortRes[0].stBindModeInfo,0,0xc);
        CamOsMemset(&pMVar2->stInputPortRes[0].stBindSetting,0,10);
        pMVar2->stInputPortRes[0].stBindSetting.u16BindMode = 1;
        pMVar2->stInputPortRes[0].stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
        MI_ISP_IMPL_UnLockChn(pstChnRes);
    }
    else
        DBG_ERR(2497, "isp dev%d chn %d, pass %d port %d not support \n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId, (u32)pstChnCurInputPort->u8PassId, (u32)pstChnCurInputPort->u8PortId);
    return 0;
}

static mi_sys_PassSkipMode_e _MI_ISP_PASS_CheckPassSkipMode(MI_U32 u32ChannelId, void *pUsrData, MI_U8 u8PassId)
{
    MI_BOOL MVar1;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    mi_sys_PassSkipMode_e v5;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[u32ChannelId];
    MVar1 = MI_ISP_PASS_IsSkip(pstChnRes,(u32)u8PassId);
    if (MVar1 == 0)
    {
        v5 = E_MI_SYS_PASS_SKIP_NONE;
    }
    else
        v5 = E_MI_SYS_PASS_SKIP_PERSISTENT;
    DBG_KMSG(2156, "chn %d, pass %d, skippass %d skipmode %d \n", pstChnRes->chnId, (u32)u8PassId, pstChnRes->u32SkipPass, v5);
    return v5;
}

mi_sys_PassSkipMode_e MI_ISP_PASS_PrePassOnCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U16 u16ChannelId, void *pUsrData)
{
    mi_sys_PassSkipMode_e mVar1;

    mVar1 = _MI_ISP_PASS_CheckPassSkipMode((u32)u16ChannelId,pUsrData,0);
    return mVar1;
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
    DBG_INFO(0x60, "crop(%u,%u,%u,%u), u16HWStartX %u, u16SWStartX %u, u32YShift %u, u32CShift %u, u32Stride %u\n",
             pstInputPortRes->stOrgInputRect.u16X, pstInputPortRes->stOrgInputRect.u16Y, pstInputPortRes->stOrgInputRect.u16Width,
             pstInputPortRes->stOrgInputRect.u16Height, u16HWStartX, u16SWStartX, u32YShift, u32CShift,
             pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0]);

    return MI_SUCCESS;
}

static MI_S32 _MI_ISP_PASS_IsNeedForceMateDataChange(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_U8 u8ReplaceSTAModeMask;
    MHalVpeIspPdafMode_e eReplacePDAFMode;

    eReplacePDAFMode = pstSubChnRes->stMhalIspPDAFCfg.enMHalIspPdafMode;
    u8ReplaceSTAModeMask = pstSubChnRes->stMhalIspSTACfg.u8STAModeMask;
    MI_ISP_TRANS_VifMateInfoToMhalType(pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u32MetaDataTypeMask, &eReplacePDAFMode,&u8ReplaceSTAModeMask);
    if (pstSubChnRes->stMhalIspSTACfg.u8STAModeMask != u8ReplaceSTAModeMask)
    {
        pstSubChnRes->bNeedIspSTACfg = 1;
        pstSubChnRes->stMhalIspSTACfg.u8STAModeMask = u8ReplaceSTAModeMask;
        pstSubChnRes->stMhalIspSTACfg.bEnable = u8ReplaceSTAModeMask != 0;
    }
    if (pstSubChnRes->stMhalIspPDAFCfg.enMHalIspPdafMode != eReplacePDAFMode)
    {
        pstSubChnRes->stMhalIspPDAFCfg.enMHalIspPdafMode = eReplacePDAFMode;
        pstSubChnRes->bNeedIspPDAFCfg = 1;
    }
    return 0;
}

static MI_S32 _MI_ISP_PASS_StOutputRectConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_U16 MVar1;
    MI_U16 MVar2;
    MI_S32 MVar4;
    u32 uVar5;
    int iVar6;
    int iVar7;
    u32 v4;
    MI_ISP_OutPortParam_t *pstOutPortParam;
    MI_SYS_WindowSize_t stOutputAlign;
    MI_SYS_WindowRect_t stRotAfterSize;

    CamOsMemset(&stRotAfterSize,0,8);
    pstOutPortParam = &pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam;
    stRotAfterSize.u16Height = pstPassCommonRes->stInputPortRes[0].stOrgInputRect.u16Width;
    v4 = 0;
    MVar1 = pstPassCommonRes->stInputPortRes[0].stOrgInputRect.u16Height;
    stRotAfterSize.u16Width = MVar1;
    if ((pstChnRes->stSubChnRes[0].stOrgIspChnParam.eRot & ~E_MI_SYS_ROTATE_180) != E_MI_SYS_ROTATE_90 )
    {
        stRotAfterSize.u16Width = stRotAfterSize.u16Height;
        stRotAfterSize.u16Height = MVar1;
    }
    do
    {
        if ((s8)pstOutPortParam[-2].ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888)
        {
            if (v4 == 0)
            {
                *(u16 *)((char *)&iVar6 + 0) = pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16X;
                *(u16 *)((char *)&iVar6 + 2) = pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Y;
                if (((iVar6 != 0) || (pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Width != stRotAfterSize.u16Width)) || (pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Height != stRotAfterSize.u16Height))
                {
                    DBG_WRN(191, "output port%d,set size(%d,%d,%d,%d), no support crop, adjust rect(%d,%d,%d,%d)\n", 0, (u32)pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect. u16X, (u32)pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect. u16Y, (u32)pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect. u16Width, (u32)pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect. u16Height, 0, 0, (u32)stRotAfterSize.u16Width, (u32)stRotAfterSize.u16Height);
                    pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16X = 0;
                    pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Y = 0;
                    pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Width = stRotAfterSize.u16Width;
                    pstPassCommonRes->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Height = stRotAfterSize.u16Height;
                }
            }
            else if (v4 == 1)
            {
                CamOsMemset(&stOutputAlign,0,4);
                if (pstPassCommonRes->stOutputPortRes[1].bUserSet == 0)
                {
                    pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.stCropRect.u16X = 0;
                    pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.stCropRect.u16Y = 0;
                    pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.stCropRect.u16Width = stRotAfterSize.u16Width;
                    pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.stCropRect.u16Height = stRotAfterSize.u16Height;
                }
                MVar4 = MI_ISP_CHECK_CropValid(&pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.stCropRect, &stRotAfterSize);
                if (MVar4 != 0)
                    DBG_WRN(219, "chn %d pass%d port1 crop invalid \n", pstChnRes->chnId, pstPassCommonRes->ePassId);
                MI_ISP_PLATFORM_GetOutputAlign(pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.ePixelFormat, pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.eCompressMode, &stOutputAlign);
                MVar1 = stOutputAlign.u16Width;
                uVar5 = ((u32)((u32)pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.stCropRect .u16Width) / (u32)((u32)stOutputAlign.u16Width));
                MVar2 = stOutputAlign.u16Height;
                pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.stCropRect.u16Width = (short)uVar5 * MVar1;
                uVar5 = ((u32)((u32)pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.stCropRect .u16Height) / (u32)((u32)stOutputAlign.u16Height));
                pstPassCommonRes->stOutputPortRes[1].stOrgOutPutParam.stCropRect.u16Height = (short)uVar5 * MVar2;
            }
            else
            {
                *(u16 *)((char *)&iVar7 + 0) = pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect.u16X;
                *(u16 *)((char *)&iVar7 + 2) = pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect.u16Y;
                if (((iVar7 != 0) || (pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect.u16Width != stRotAfterSize.u16Width >> 1)) || (pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect.u16Height != stRotAfterSize.u16Height >> 1))
                {
                    DBG_WRN(237, "output port%d,set size(%d,%d,%d,%d), pixel %d, output w/h only support src 1/2, adjust rect(%d,%d,%d,%d)", 2, (u32)pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect. u16X, (u32)pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect. u16Y, (u32)pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect. u16Width, (u32)pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect. u16Height, pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.ePixelFormat, 0, 0, (u32)(stRotAfterSize.u16Width >> 1), (u32)(stRotAfterSize.u16Height >> 1));
                    pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect.u16X = 0;
                    pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect.u16Y = 0;
                    pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect.u16Width = stRotAfterSize.u16Width >> 1;
                    pstPassCommonRes->stOutputPortRes[2].stOrgOutPutParam.stCropRect.u16Height = stRotAfterSize.u16Height >> 1;
                }
            }
            MVar4 = MI_ISP_CHECK_OutputSizeValid(pstOutPortParam);
            if (MVar4 != 0)
            {
                DBG_WRN(256, "dev %u, chn %u, port %u, MI_ISP_CHECK_OutputSizeValid failed\n", pstPassCommonRes->devId, pstPassCommonRes->chnId, v4);
                return -0x5ff87ffd;
            }
        }
        v4 = v4 + 1;
        pstOutPortParam = (MI_ISP_OutPortParam_t *)&pstOutPortParam[0x3c].eBufLayout;
        if (v4 == 3)
            return 0;
    } while ( 1 );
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
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 0x298, "curindex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32CurIndex,
                       pstZoomInfo->pVirZoomTable[u32CurIndex].stCropWin.u16X, pstZoomInfo->pVirZoomTable[u32CurIndex].stCropWin.u16Y,
                       pstZoomInfo->pVirZoomTable[u32CurIndex].stCropWin.u16Width,
                       pstZoomInfo->pVirZoomTable[u32CurIndex].stCropWin.u16Height,
                       pstZoomInfo->pVirZoomTable[u32CurIndex].u8ZoomSensorId);
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 0x29f, "u32NextIndex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32NextIndex,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16X, pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Y,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Width,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].stCropWin.u16Height,
                       pstZoomInfo->pVirZoomTable[u32NextIndex].u8ZoomSensorId);
            if (pstZoomInfo->pVirZoomTable[u32CurIndex].u8ZoomSensorId != pstZoomInfo->pVirZoomTable[u32NextIndex].u8ZoomSensorId)
            {
                pstZoomInfo->eZoomStatus = E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR;
            }
            MI_ISP_DBG(pstPassDebugInfo->u32Dbglev, 0x40, 0x2ac, "ZOOM status %d \n", pstZoomInfo->eZoomStatus);
        }
        else
        {
            DBG_ERR(0x2b0, "zoom index %d over range entry num %d \n", u32CurIndex, pstZoomInfo->u32EntryNum);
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

    MI_ISP_DBG(pstPassCommonRes->stPassDbgInfo.u32Dbglev, 8, 0x363, "taskfence %d, task IsrNum %d, readfence %d, isp isrcnt %d \n",
               u16TaskFence, (MI_U32)pTaskDrvPrivData, u16ReadFence, pstDevRes->stIspIsrAttr.u32FrameDoneCnt);

    return bDone;
}

static MI_S32 _MI_ISP_PASS_SetSwitchSensor(MI_ISP_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    u32 u32VifDevId;
    MHalVpeSensorID_e eSnrBindId;
    u32 u32ZoomSnrId;

    if ((pstChnRes->stZoomInfo.eZoomStatus == E_MI_ISP_ZOOM_STATUS_NEEDCHANGE_SNR) && (pstChnRes->stZoomInfo.u16ZoomChangeSnrTaskFence <= pstOutputTask->u16TaskFence))
    {
        if (pstPassCommonRes->stInputPortRes[0].stBindModeInfo.eModId == E_MI_MODULE_ID_VIF)
        {
            u32VifDevId = (u32)pstPassCommonRes->stInputPortRes[0].stBindModeInfo.u8DevId;
            eSnrBindId = pstChnRes->stSubChnRes[0].eSensorBindId;
            u32ZoomSnrId = (u32)pstChnRes->stZoomInfo.pVirZoomTable [pstChnRes->stZoomInfo.u32NextZoomIndex].u8ZoomSensorId;
            MI_ISP_DRVCFG_VifMask(u32VifDevId,1);
            if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x19) < 0)
                ISP_DBG_PRINT("[%s]:[%d]sensor bind %d u8SensorId %d, sensormask %d\n", __FUNCTION__, 0x2d5, eSnrBindId, u32ZoomSnrId, pstChnRes->stIspChnAttr.u32SensorBindId);
            MI_ISP_DRVCFG_SwitchSensor(eSnrBindId,u32ZoomSnrId);
            MI_ISP_DRVCFG_VifMask(u32VifDevId,0);
        }
        else
            DBG_ERR(718, "zoom switch sensor, input bind moduleid %d, not vif, cannot do switch sensor id \n");
        pstChnRes->stZoomInfo.eZoomStatus = E_MI_ISP_ZOOM_STATUS_START;
        pstChnRes->bStart = 1;
    }
    return 0;
}

static MI_S32 _MI_ISP_PASS_IsNeedIspInputCfg(MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo)
{
    MI_BOOL MVar1;
    u8 bVar2;
    u8 bVar3;
    u8 bVar4;
    MI_S32 MVar6;
    int iVar7;
    MHalVpeIspInputFormat_e MVar8;
    u32 v3;
    MI_SYS_CompressMode_e MVar9;
    MHalVpeIspRotationType_e eMhalIspRotType;

    eMhalIspRotType = E_MHAL_ISP_ROTATION_Off;
    if ((pstPassCommonRes->stPassDbgInfo.u64HalInputCfgCnt != 0) && (MVar1 = MI_ISP_CHECK_InputModeChanged(pstPassCommonRes,pstSubChnRes), MVar1 == 1))
    {
        DBG_ERR(428, "pass %d, FinishTaskCnt %d,InputModeChanged ,need recreate chn\n", pstPassCommonRes->ePassId, (int)pstPassCommonRes->stPassDbgInfo.u64FinishTaskCnt);
        MVar6 = -0x5ff87ffd;
        goto LAB_60009a86;
    }
    MI_ISP_TRANS_RotToMhalType(&pstSubChnRes->stOrgIspChnParam,&eMhalIspRotType);
    MVar9 = pstInputBuffInfo->eCompressMode;
    pstSubChnRes->eCompressMode = MVar9;
    _MI_ISP_PASS_GetWdmaId(pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo, &pstSubChnRes->eWdmaId);
    iVar7 = CamOsAtomicRead(&pstDevRes->stDevAtomRealtimeBind);
    if (0 < iVar7)
        pstSubChnRes->eWdmaId = E_MHAL_VPE_BIND_WDMA_INVALID;
    if ((pstInputBuffInfo->stPlaneBuffInfo[pstSubChnRes->u32PlaneIndex].u64MetaInfo & 0x100000000000000) == 0)
    {
        MVar8 = E_MHAL_ISP_INPUT_TYPE;
    }
    else
        MVar8 = E_MHAL_ISP_INPUT_THERMALIR;
    pstSubChnRes->eMhalInputType = MVar8;
    bVar2 = MI_ISP_CHECK_Y2BChange(pstSubChnRes,pstPassCommonRes);
    bVar3 = MI_ISP_CHECK_ChnParamChange(pstSubChnRes,eMhalIspRotType);
    bVar4 = MI_ISP_CHECK_InputAttrChanged(pstSubChnRes,pstPassCommonRes->stInputPortRes,pstInputBuffInfo);
    v3 = (u32)(pstSubChnRes->stMhalIspInputCfg.u32RdmaHwStartOffsetX != (u32)pstSubChnRes->u16RdmaStartX);
    if ((pstSubChnRes->eWdmaId == pstSubChnRes->stMhalIspInputCfg.eBindWdma) || (MVar1 = MI_ISP_CHECK_SensorPadIsValid (pstChnRes,pstSubChnRes,pstPassCommonRes,pstInputBuffInfo), MVar1 != 0))
    {
        MI_ISP_DRVCFG_GetSensorMaxFps(pstSubChnRes->eSensorBindId,&pstSubChnRes->u32MaxFps);
        if ((((bVar2 != 0 || bVar3 != 0) || v3 != 0) || bVar4 != 0) || ((((pstSubChnRes->bNeedIspPDAFCfg != 0 || (pstSubChnRes->eWdmaId != pstSubChnRes->stMhalIspInputCfg.eBindWdma)) || ((u32)(MVar9 == E_MI_SYS_COMPRESS_MODE_TO_8BIT) != pstSubChnRes->stMhalIspInputCfg.u32DmaFbcEnable)) || ((pstSubChnRes->u32MaxFps != pstSubChnRes->stMhalIspRotCfg.u32MaxFps || (pstSubChnRes->eMhalInputType != pstSubChnRes->stMhalIspInputCfg.enInType))))))
        {
            DBG_KMSG(482, "bInputChanged %d, bHWOffsetChanged %d, bChnParamChange %d, bY2bEnableChanged %d, bNeedIspPDAFCfg %d, wdmaid(%d,%d), acken(%d,%d), maxfps(%d, %d), InType(%d, %d)\n", (u32)bVar4, v3, (u32)bVar3, (u32)bVar2, (u32)pstSubChnRes->bNeedIspPDAFCfg, pstSubChnRes->eWdmaId, pstSubChnRes->stMhalIspInputCfg.eBindWdma, (u32)pstSubChnRes->u8MhalAcktieMask, (u32)pstSubChnRes->stMhalIspInputCfg.u8ForceIspAckTieMask, pstSubChnRes->u32MaxFps, pstSubChnRes->stMhalIspRotCfg.u32MaxFps, pstSubChnRes->eMhalInputType, pstSubChnRes->stMhalIspInputCfg.enInType);
            if ((pstSubChnRes->bHwReset == 0) && (iVar7 = CamOsAtomicRead(&pstPassCommonRes->stAtomTask), iVar7 != 0))
            {
                if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1e) < 0)
                    ISP_DBG_PRINT("[%s]:[%d]dev %d chn %d pass %d MHalVpeIspInputConfig but atom !=0 drop input, layouttype %d\n", __FUNCTION__, 0x1ef, pstSubChnRes->u32MhalDevId, pstSubChnRes->u32MhalChnId, pstPassCommonRes->ePassId, pstInputBuffInfo->ePhylayoutType);
                MVar6 = 0x12;
                goto LAB_60009a86;
            }
            pstSubChnRes->bNeedIspInputCfg = 1;
            if ((eMhalIspRotType != E_MHAL_ISP_ROTATION_Off) && (pstPassCommonRes->u32NeedDropFrameCnt == 0))
            {
                pstPassCommonRes->u32NeedDropFrameCnt = 1;
                MVar6 = 0;
                goto LAB_60009a86;
            }
        }
    }
    else
        DBG_ERR(469, "check sensor pad ERR!\n");
    MVar6 = 0;
LAB_60009a86:
    return MVar6;
}

MI_S32 MI_ISP_PASS_Lock(MI_U32 devId, MI_U32 chnId)
{
    MI_ISP_IMPL_ChnRes_t *pChnRes;

    if (chnId < 4)
    {
        CamOsRwsemDownRead(g_stIspModRes.stDevRes[devId].pstIspChnnRwMutex[chnId]);
        pChnRes = g_stIspModRes.stDevRes[devId].pstChnRes[chnId];
        if (pChnRes != NULL && pChnRes->bCreate == 1)
        {
            return 0;
        }
    }
    DBG_WRN(1102, "dev %d chnid %d, no create \n", devId, chnId);
    if (chnId < 4)
    {
        CamOsRwsemUpRead(g_stIspModRes.stDevRes[devId].pstIspChnnRwMutex[chnId]);
    }
    return MI_ERR_ISP_INVALID_CHNID;
}

MI_S32 MI_ISP_PASS_UnLock(MI_U32 devId, MI_U32 chnId)
{
    MI_ISP_IMPL_DevRes_t *pstDevRes = &g_stIspModRes.stDevRes[devId];

    CamOsRwsemUpRead(pstDevRes->pstIspChnnRwMutex[chnId]);

    return MI_SUCCESS;
}

MI_S32 MI_ISP_PASS_OnBarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_BOOL MVar1;
    MI_S32 MVar3;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_PassId_e ePassId;

    if (pUsrData == NULL)
    {
        DBG_ERR(1867, "null pointer err\n");
        return -0x5ff87ffa;
    }
    if (pstInputTask == NULL)
    {
        DBG_ERR(1868, "null pointer err\n");
        return -0x5ff87ffa;
    }
    ePassId = (MI_ISP_IMPL_PassId_e)pstInputTask->u8PassId;
    if (ePassId != E_MI_ISP_PRE_PASSID)
        MI_SYS_Proc_BugOn(0x74f);
    if ((int)((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[*(int *)((int)pUsrData + 0x9c)].u32Dbglev << 0x1e) < 0)
        ISP_DBG_PRINT("[%s]:[%d]Pass %d flow \n", __FUNCTION__, 0x753, ePassId);
    MVar3 = MI_ISP_PASS_Lock(*(MI_U32 *)((int)pUsrData + 0x9c),(u32)pstInputTask->u16ChnId);
    if (MVar3 != 0)
        return 3;
    pstChnRes = g_stIspModRes.stDevRes[*(int *)((int)pUsrData + 0x9c)].pstChnRes [pstInputTask->u16ChnId];
    pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes,ePassId);
    MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stBarierFuncDbg);
    MVar1 = MI_ISP_CHECK_IsMultiPlane(pstChnRes->u32MultidevTotalPlanenum);
    if (MVar1 == 0)
    {
        MVar3 = MI_ISP_DRVCFG_WaitDone(pUsrData,pstChnRes,pstChnRes->stSubChnRes,pstInputTask,pstPassCommonRes, *(MHAL_CMDQ_CmdqInterface_t **)((int)pUsrData + 0x134));
        if (MVar3 != 0)
        {
            MVar3 = -0x5ff87ffd;
            DBG_ERR(1892, "Dev %d, Chn %d, pass %d,MI_ISP_DRVCFG_WaitDone Fail cmdq %px\n", pstChnRes->devId, pstChnRes->chnId, ePassId, *(u32 *)((int)pUsrData + 0x134));
            goto LAB_00019eb2;
        }
        MI_ISP_DRVCFG_LdcBarrier(pUsrData,*(MHAL_CMDQ_CmdqInterface_t **)((int)pUsrData + 0x134));
    }
    MVar3 = 0;
    if (pstPassCommonRes->u32NeedDropFrameCnt != 0)
        pstPassCommonRes->u32NeedDropFrameCnt = pstPassCommonRes->u32NeedDropFrameCnt - 1;
LAB_00019eb2:
    MI_ISP_DEBUG_BarrierInputTask(pUsrData,pstPassCommonRes);
    MI_ISP_PASS_UnLock(*(MI_U32 *)((int)pUsrData + 0x9c),(u32)pstInputTask->u16ChnId);
    return MVar3;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    u8 bVar1;
    MI_BOOL MVar2;
    MI_S32 MVar3;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    mi_sys_TaskStatus_e mVar4;
    mi_sys_TaskStatus_e eStatus;

    eStatus = E_MI_SYS_TASK_RUNING;
    if (pUsrData == NULL)
    {
        DBG_ERR(1928, "null pointer err\n");
    }
    else
    {
        if (pstInputTask != NULL)
        {
            bVar1 = pstInputTask->u8PassId;
            if ((int)((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[*(int *)((int)pUsrData + 0x9c)]. u32Dbglev << 0x1e) < 0)
                ISP_DBG_PRINT("[%s]:[%d]Pass %d flow \n", __FUNCTION__, 0x78f, (u32)bVar1);
            MVar3 = MI_ISP_PASS_Lock(*(MI_U32 *)((int)pUsrData + 0x9c),(u32)pstInputTask->u16ChnId);
            if (MVar3 == 0)
            {
                pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(g_stIspModRes.stDevRes[*(int *)((int)pUsrData + 0x9c)].pstChnRes [pstInputTask->u16ChnId],(u32)bVar1);
                MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stCheckInFuncDbg);
                MVar2 = _MI_ISP_PASS_IsFrameDone(pstMHALCMDQ,pstInputTask->u16TaskFence, pstInputTask->pInputTaskDrvPrivData,pUsrData,pstPassCommonRes);
                if (MVar2 == 1)
                    eStatus = E_MI_SYS_TASK_DONE;
                MI_ISP_DEBUG_CheckInputTask(pstPassCommonRes,&eStatus);
                MI_ISP_PASS_UnLock(*(MI_U32 *)((int)pUsrData + 0x9c),(u32)pstInputTask->u16ChnId);
                mVar4 = eStatus;
            }
            else
                mVar4 = E_MI_SYS_TASK_DROP;
            goto LAB_60009f56;
        }
        DBG_ERR(1929, "null pointer err\n");
    }
    mVar4 = (int)0xa0078006;
LAB_60009f56:
    return mVar4;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnDequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    u8 bVar1;
    MI_S32 MVar2;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    u32 uVar3;
    s64 lVar4;
    u32 uVar5;
    CamOsTimespec_t stTime1;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    if (pstDevRes == NULL)
    {
        DBG_ERR(1972, "null pointer err\n");
    }
    else
    {
        if (pstInputTask != NULL)
        {
            bVar1 = pstInputTask->u8PassId;
            if ((int)((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[pstDevRes->devId].u32Dbglev << 0x1e) < 0)
                ISP_DBG_PRINT("[%s]:[%d]Pass %d flow \n", __FUNCTION__, 0x7bd, (u32)bVar1);
            MVar2 = MI_ISP_PASS_Lock(pstDevRes->devId,(u32)pstInputTask->u16ChnId);
            if (MVar2 == 0)
            {
                pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId], (u32)bVar1);
                MI_ISP_DEBUG_DequeInputTask(pstPassCommonRes,pstInputTask);
                CamOsGetMonotonicTime(&stTime1);
                if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x18) < 0)
                {
                    uVar5 = (u32) pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane. stSubPlanes[0].phyAddr[1];
                    uVar3 = *(u32 *) ((int)pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane. stSubPlanes[0].phyAddr + 0xc);
                    lVar4 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
                    ISP_DBG_PRINT("[%s]:[%d]isp devid %d, chnid %d, dequeue time %llu, phyaddr %llu\n", __FUNCTION__, 0x7c9, pstDevRes->devId, (u32)pstInputTask->u16ChnId, lVar4 + (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000 + (int)((u64)(u32)stTime1.nSec * 1000000 >> 0x20)) << 32) | (u32)((int)((u64)(u32)stTime1.nSec * 1000000))), (((u64)(u32)(uVar3) << 32) | (u32)(uVar5)));
                }
                MI_ISP_PASS_UnLock(pstDevRes->devId,(u32)pstInputTask->u16ChnId);
                return E_MI_SYS_TASK_DONE;
            }
            return E_MI_SYS_TASK_DROP;
        }
        DBG_ERR(1973, "null pointer err\n");
    }
    return (int)0xa0078006;
}

MI_S32 MI_ISP_PASS_ModuleonGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U8 *u8PassId,
                                                       MI_U8 *u8PortId, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *pstChnRes = NULL;

    MI_ISP_PASS_CHECK_NULL(0x939, u8PassId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(0x93a, u8PortId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(0x93b, pstChnPort, MI_ERR_ISP_NULL_PTR);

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

    MI_ISP_PASS_CHECK_NULL(0x94f, u8PassId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(0x950, u8PortId, MI_ERR_ISP_NULL_PTR);
    MI_ISP_PASS_CHECK_NULL(0x951, pstChnPort, MI_ERR_ISP_NULL_PTR);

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

MI_U32 MI_ISP_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData)
{
    MI_ISP_ChannelAttr_t *pMVar1;
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar2;
    MI_S32 MVar3;
    MI_U32 MVar4;
    MI_ISP_IMPL_ChnRes_t *pMVar5;
    MI_U32 chnId;
    MI_ISP_DEV MVar6;
    MI_ISP_IMPL_DevRes_t *pstDevInfo = pUsrData;

    pMVar2 = g_stIspModRes.pstModuleDbgAttr;
    MVar6 = pstDevInfo->devId;
    MI_ISP_DEBUG_DumpCmdqTimeOutInfo(pstDevInfo);
    if (pMVar2->stDevDbgAttr[MVar6].bUseHwReset != 0)
    {
        chnId = 0;
        DBG_WRN(2761, "Dev %d reset \n", pstDevInfo->devId);
        COMMON_ISP_DumpDebugInfo(pstDevInfo->devId);
        COMMON_ISP_Reset(pstDevInfo->devId);
        do
        {
            pMVar5 = g_stIspModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
            if ((pMVar5 != NULL) && (pMVar5->bCreate == 1))
            {
                MVar3 = MI_ISP_PASS_Lock(pstDevInfo->devId,chnId);
                if (MVar3 != 0)
                    return 2;
                pMVar5 = g_stIspModRes.stDevRes[pstDevInfo->devId].pstChnRes[chnId];
                MVar4 = pMVar5->u32TotalMultiChnNum;
                pMVar1 = &pMVar5->stIspChnAttr;
                for (; pMVar5 != (MI_ISP_IMPL_ChnRes_t *)((int)pMVar1 + MVar4 * 0x108 + -0xc); pMVar5 = (MI_ISP_IMPL_ChnRes_t *)&pMVar5->stSubChnRes[0].stMhalIspInputCfg.eChGroupID)
                {
                    pMVar5->stSubChnRes[0].stMhalIspInputCfg.u32Width = 0;
                    pMVar5->stSubChnRes[0].stMhalIspInputCfg.u32Height = 0;
                    pMVar5->stSubChnRes[0].bHwReset = 1;
                }
                MI_ISP_PASS_UnLock(pstDevInfo->devId,chnId);
            }
            chnId = chnId + 1;
        } while (chnId != 4);
        MI_ISP_DRVCFG_LdcReset(pstDevInfo);
        pMVar2->stDevDbgAttr[MVar6].u32DevResetCnt = pMVar2->stDevDbgAttr[MVar6].u32DevResetCnt + 1;
    }
    return 0;
}

void MI_ISP_PASS_GetRealPLaneShfit(MI_ISP_IMPL_ChnRes_t *pChnRes, MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    u8 i;

    if (pstSubChnRes->eSensorBindId == 0 || (pChnRes->u8SensorPadMap[0] == 0 && pChnRes->u8SensorPadMap[1] == 0))
    {
        pstSubChnRes->u32PlaneIndexShift = (u8)pstSubChnRes->u32PlaneIndex;
        return;
    }
    for (i = 0; i < pChnRes->u32TotalMultiChnNum; i++)
    {
        if (pChnRes->u8SensorPadMap[i] == (u8)(pstSubChnRes->eSensorBindId - 1))
        {
            pstSubChnRes->u32PlaneIndexShift = i;
            return;
        }
    }
    DBG_ERR(1152, "SensorMap err! use def map!\n");
    pstSubChnRes->u32PlaneIndexShift = (u8)pstSubChnRes->u32PlaneIndex;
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

    g_mi_sys_internal_apis.mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, chnId, ePassId, 0, (MI_U64)u32Enqueue | 0x4000000000000000ULL);
}

MI_S32 MI_ISP_PASS_GetPassOutPortRes(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_PORT portId, MI_ISP_IMPL_PassOutputRes_t **pstPassOutputPortRes)
{
    MI_ISP_IMPL_PassCommonRes_t *pMVar1;
    u32 v6;

    v6 = (u32)pstChnRes->stOutPortRes[portId].u8PassPortId;
    if ((portId < 4) && (pstChnRes->stOutPortRes[portId].ePassId == E_MI_ISP_PRE_PASSID))
    {
        pMVar1 = MI_ISP_PASS_GetPassCommonRes(pstChnRes,E_MI_ISP_PRE_PASSID);
        *pstPassOutputPortRes = pMVar1->stOutputPortRes + v6;
        if (pMVar1->stOutputPortRes + v6 != NULL)
            return 0;
        DBG_ERR(2229, "dev %u, chn %u, port %u, pass %d, passport %d getispport fail\n", pstChnRes->devId, pstChnRes->chnId, portId, 0, v6);
    }
    else
        *pstPassOutputPortRes = NULL;
    return -0x5ff87ffe;
}

MI_S32 MI_ISP_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_U16 MVar1;
    MI_S32 MVar3;
    MI_ISP_IMPL_ChnRes_t *pMVar5;
    MI_ISP_IMPL_PassOutputRes_t *pstOutputPortRes;

    if (pstChnCurOutputPort == NULL)
    {
        DBG_ERR(2511, "null pointer err\n");
    }
    else if (pstChnPeerInputPort == NULL)
    {
        DBG_ERR(2512, "null pointer err\n");
    }
    else
    {
        if (pUsrData != NULL)
        {
            DBG_KMSG(2515, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d), bindtype %d\n", pstChnPeerInputPort->eModId, (u32)pstChnPeerInputPort->u8DevId, (u32)pstChnPeerInputPort->u16ChnId, (u32)pstChnPeerInputPort->u8PassId, (u32)pstChnPeerInputPort->u8PortId, pstChnCurOutputPort->eModId, (u32)pstChnCurOutputPort->u8DevId, (u32)pstChnCurOutputPort->u16ChnId, (u32)pstChnCurOutputPort->u8PassId, (u32)pstChnCurOutputPort->u8PortId, (u32)pstBindSetting->u16BindMode);
            pMVar5 = g_stIspModRes.stDevRes[*(int *)((int)pUsrData + 0x9c)].pstChnRes [pstChnCurOutputPort->u16ChnId];
            MVar1 = pstBindSetting->u16BindMode;
            if (MVar1 == 4)
            {
                if (pstChnCurOutputPort->u8PortId == 0)
                {
                    if (((u32)pstChnCurOutputPort->u8PassId == pMVar5->stOutPortRes[0].ePassId) && (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_SCL))
                        goto LAB_6000ad04;
                    DBG_ERR(2531, "only output port%d support realtime bind MI_SCL \n", (u32)pstChnCurOutputPort->u8PortId);
                }
                else if (pstChnCurOutputPort->u8PortId == 3)
                {
                    if (((u32)pstChnCurOutputPort->u8PassId == pMVar5->stOutPortRes[3].ePassId) && (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_LDC))
                        goto LAB_6000ad04;
                    DBG_ERR(2539, "only output port%d support realtime bind MI_LDC \n", (u32)pstChnCurOutputPort->u8PortId);
                }
                else
                {
                    DBG_ERR(2544, "output port%d not support realtime\n", (u32)pstChnCurOutputPort->u8PortId);
                }
            LAB_p1: ;
            }
            else if (MVar1 == 8)
            {
                if (((pstChnCurOutputPort->u8PortId != 1) || ((u32)pstChnCurOutputPort->u8PassId != pMVar5->stOutPortRes[1].ePassId)) || (pstChnPeerInputPort->eModId != E_MI_MODULE_ID_LDC))
                    DBG_ERR(2553, "only output port1 support HW_AUTOSYNC bind MI_LDC \n");
            }
            else if (MVar1 != 1)
            {
                DBG_ERR(2558, "bindmode %d, no support \n", (u32)pstBindSetting->u16BindMode);
                goto LAB_p1;
            }
        LAB_6000ad04:
            if ((((((MI_ISP_IMPL_PassOutputRes_t *)(u32)pstChnCurOutputPort->u8DevId == NULL) && (g_stIspModRes.stDevRes[0].bCreate == 1)) && (pstChnCurOutputPort->u16ChnId < 4)) && ((pMVar5 = g_stIspModRes.stDevRes[0].pstChnRes[pstChnCurOutputPort->u16ChnId], pMVar5 != NULL && (pMVar5->bCreate == 1)))) && (pstChnCurOutputPort->u8PortId < 3))
            {
                pstOutputPortRes = (MI_ISP_IMPL_PassOutputRes_t *)(u32)pstChnCurOutputPort->u8DevId;
                MI_ISP_IMPL_LockChn(pMVar5);
                MI_ISP_PASS_GetPassOutPortRes(pMVar5,(u32)pstChnCurOutputPort->u8PortId,&pstOutputPortRes);
                CamOsMemcpy(&pstOutputPortRes->stBindModeInfo,pstChnPeerInputPort,0xc);
                CamOsMemcpy(&pstOutputPortRes->stBindSetting,pstBindSetting,10);
                pstOutputPortRes->u32BindCnt = pstOutputPortRes->u32BindCnt + 1;
                MI_ISP_IMPL_UnLockChn(pMVar5);
            }
            else
                DBG_ERR(2577, "isp dev%d chn %d, pass %d port %d not support \n", (u32)pstChnCurOutputPort->u8DevId, (u32)pstChnCurOutputPort->u16ChnId, (u32)pstChnCurOutputPort->u8PassId, (u32)pstChnCurOutputPort->u8PortId);
            MVar3 = 0;
            goto LAB_6000abb2;
        }
        DBG_ERR(2513, "null pointer err\n");
    }
    MVar3 = -0x5ff87ffa;
LAB_6000abb2:
    return MVar3;
}

MI_S32 MI_ISP_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_ISP_IMPL_ChnRes_t *       pstChnRes            = NULL;
    MI_ISP_IMPL_PassOutputRes_t *pstPassOutputPortRes = NULL;

    DBG_KMSG(0xa1b, "input(%d-%d-%d-%d-%d), output(%d-%d-%d-%d-%d)\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u8DevId,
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
        DBG_ERR(0xa37, "isp dev%d chn %d, pass %d port %d not support \n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId,
                pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId);
    }

    return MI_SUCCESS;
}

mi_sys_PassSkipMode_e MI_ISP_PASS_PostPassOnCheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData)
{
    mi_sys_PassSkipMode_e mVar1;

    mVar1 = _MI_ISP_PASS_CheckPassSkipMode(u32ChannelId,pUsrData,2);
    return mVar1;
}

MI_S32 MI_ISP_PASS_AllotPlaneIndex(MI_ISP_IMPL_DevRes_t *pstMainDevRes, MI_ISP_CHANNEL chnId, MI_U32 u32SensorBindId)
{
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 v4;
    MI_U32 *pMVar6;
    MI_ISP_IMPL_ChnRes_t *pMVar7;
    u64 uVar8;
    u32 local_3c;

    uVar2 = 0;
    pMVar7 = pstMainDevRes->pstChnRes[chnId];
    uVar3 = 0;
    do
    {
        if ((1 << (uVar2 & 0xff) & u32SensorBindId) == 0)
        {
            if (u32SensorBindId == 0)
                uVar3 = 1;
        }
        else
            uVar3 = uVar3 + 1;
        uVar2 = uVar2 + 1;
    } while (uVar2 != 8);
    uVar2 = (g_stIspModRes.pstModuleDbgAttr)->s32ModuleTotalPlanenum;
    if (((g_stIspModRes.pstModuleDbgAttr)->s32ModuleTotalPlanenum < 1) && (uVar2 = pstMainDevRes->u32MultiDevNum, pstMainDevRes->u32MultiDevNum < uVar3))
        uVar2 = uVar3;
    pMVar7->u32MultidevTotalPlanenum = uVar2;
    uVar3 = pstMainDevRes->u32MultiDevNum;
    uVar8 = (((u64)((u32)(uVar2) % (u32)(uVar3)) << 32) | ((u32)(uVar2) / (u32)(uVar3)));
    local_3c = (u32)uVar8;
    if ((int)(uVar8 >> 0x20) != 0)
        local_3c = local_3c + 1;
    if (uVar3 != 0)
        g_stIspModRes.stDevRes[pstMainDevRes->au32SubDevId[0]].pstChnRes[chnId]->u32TotalMultiChnNum = 0 ;
    uVar3 = 0;
    for (v4 = 0; v4 != local_3c; v4 = v4 + 1)
    {
        uVar4 = 0;
        while (uVar5 = uVar4, uVar5 < pstMainDevRes->u32MultiDevNum)
        {
            uVar4 = uVar5 + 1;
            if (uVar3 < uVar2)
            {
                pMVar6 = &g_stIspModRes.stDevRes[pstMainDevRes->au32SubDevId[uVar5]].pstChnRes[chnId]-> u32TotalMultiChnNum;
                *pMVar6 = *pMVar6 + 1;
                pMVar7->stPlaneRes[uVar3].u32SubDevId = pstMainDevRes->au32SubDevId[uVar5];
                pMVar7->stPlaneRes[uVar3].u32SubDevChnId = chnId;
                pMVar7->stPlaneRes[uVar3].u32SubChnId = v4;
                pMVar7->stPlaneRes[uVar3].bNeedWaitDone = pstMainDevRes->u32MultiDevNum == uVar4 || uVar3 + 1 == uVar2;
                DBG_KMSG(3523, "dev %u, chn %u subChn %u, u32TotalMultiChnNum %u, planeIndex %u, bWaitDone %u\n", pMVar7->stPlaneRes[uVar3].u32SubDevId, chnId, v4, *pMVar6, uVar3, (u32)pMVar7->stPlaneRes[uVar3].bNeedWaitDone);
                uVar3 = uVar3 + 1;
            }
        }
    }
    DBG_KMSG(3532, "u32MultidevTotalPlanenum %u\n", pMVar7->u32MultidevTotalPlanenum);
    return 0;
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

static MI_S32 _MI_ISP_PASS_NeedDropOutputBuff(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_DevRes_t *pstDevRes, MI_ISP_IMPL_PassId_e ePassId)
{
    MI_ISP_IMPL_PassCommonRes_t *pMVar1;
    MI_ISP_IMPL_BuffInfo_t *pstBuffInfo;
    MI_ISP_IMPL_BufLayout_e MVar3;
    int v4;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    u32 v3;
    MI_U32 *pMVar4;
    MI_ISP_IMPL_PassCommonRes_t *pMVar5;
    u32 local_40;
    u32 local_3c;
    MI_SYS_BufInfo_t **local_34;
    MI_U32 u32OverlapSize;

    v4 = 0;
    pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
    pMVar4 = &pstChnRes->u32MultidevTotalPlanenum;
    pMVar1 = MI_ISP_PASS_GetPassCommonRes(pstChnRes,ePassId);
    pstBuffInfo = CamOsMemCacheAlloc(&g_stIspModRes.stBuffInfoCachep);
    local_34 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        if (*local_34 != NULL)
        {
            CamOsMemset(pstBuffInfo,0,0x380);
            MI_ISP_TRANS_FrameInfo(pstChnRes,*local_34,pstBuffInfo);
            pMVar5 = pMVar1;
            for (local_40 = 0; local_40 < *pMVar4; local_40 = local_40 + 1)
            {
                if ((pstBuffInfo->ePhylayoutType == NORMAL_FRAME_DATA) && ((g_stIspModRes.pstModuleDbgAttr)->bDefaultDropFifoBuffer != 0))
                {
                    MVar3 = pMVar1->stOutputPortRes[0].eIspBufLayout;
                    if (MVar3 == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
                    {
                        u32OverlapSize = 0;
                        MI_ISP_TRANS_OverlapToOffset(pstChnRes->eOverlap,&u32OverlapSize);
                        v3 = (u32)pMVar1->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Height;
                        local_3c = *pMVar4 * (pMVar1->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Width - u32OverlapSize);
                    }
                    else
                    {
                        local_3c = (u32)pMVar1->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Width;
                        v3 = (u32)pMVar1->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Height;
                        if (MVar3 == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
                            v3 = *pMVar4 * v3;
                    }
                    if (pMVar1->stOutputPortRes[0].bEnable == 0)
                    {
                        pstOutputTask->bRewindOutputPortBuf[v4] = 1;
                        DBG_WRN(929, "Dev %d, chn %d output port %d,enabel %d,drop fifo frame\n", pstDevRes->devId, pstChnRes->chnId, v4, (u32)pMVar1->stOutputPortRes[0].bEnable);
                    }
                    else if (((local_3c != 0) && (v3 != 0)) && ((pstBuffInfo->stBufferRect.u16Width != local_3c || ((pstBuffInfo->stBufferRect.u16Height != v3 || (pstBuffInfo->stPlaneBuffInfo[local_40].ePixelFormat != pMVar5->stOutputPortRes[0].stOutputBuffInfo.stPlaneBuffInfo[0].ePixelFormat)))) ))
                    {
                        pstOutputTask->bRewindOutputPortBuf[v4] = 1;
                        DBG_WRN(943, "Dev %d, chn %d output port %d, cur user config(%d,%d,%d),bufferinfo(%d,%d,%d),drop fifo frame\n", pstDevRes->devId, pstChnRes->chnId, v4, (u32)pMVar1->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Width, (u32)pMVar1->stOutputPortRes[0].stOrgOutPutParam.stCropRect.u16Height, pMVar5->stOutputPortRes[0].stOutputBuffInfo.stPlaneBuffInfo[0]. ePixelFormat, (u32)pstBuffInfo->stBufferRect.u16Width, (u32)pstBuffInfo->stBufferRect.u16Height, pstBuffInfo->stPlaneBuffInfo[local_40].ePixelFormat);
                        DBG_WRN(954, "u32AllocBuffWidth %u, u32AllocBuffHeight %u, TotalPlanenum %u\n", local_3c, v3, *pMVar4);
                    }
                }
                pMVar5 = (MI_ISP_IMPL_PassCommonRes_t *) (pMVar5->stInputPortRes[0].stInputBuffInfo.stPlaneBuffInfo[0].phyMetaDataAddr + 2);
            }
        }
        v4 = v4 + 1;
        pMVar1 = (MI_ISP_IMPL_PassCommonRes_t *) pMVar1->stOutputPortRes[0].stOutputBuffInfo.stPlaneBuffInfo[1].phyAddr;
        local_34 = local_34 + 1;
    } while (v4 != 3);
    CamOsMemCacheFree(&g_stIspModRes.stBuffInfoCachep,pstBuffInfo);
    return 0;
}

static MI_BOOL _MI_ISP_PASS_NeedDropTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_DevRes_t *pstDevRes)
{
    MI_ISP_IMPL_IqApiData_t *pMVar1;
    MI_BOOL MVar2;
    MI_BOOL *pMVar3;
    u32 uVar4;
    MI_SYS_BufInfo_t **ppMVar5;
    u32 uVar7;
    MI_ISP_IMPL_ChnRes_t *pMVar8;
    MI_SYS_BufInfo_t **ppMVar6;

    pMVar8 = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
    if (pMVar8->stCustSegAttr.eMode == E_MI_ISP_CUST_SEG_MODE_NONE)
    {
        if (pstMHALCMDQ == NULL)
        {
            MVar2 = (MI_BOOL)((pstDevRes->stIspIsrAttr.eIspIrqStatus & (E_MHAL_ISP_IRQ_FRAMEDROP|E_MHAL_ISP_IRQ_FRAMEDONE)) >> 1);
        }
        else
        {
            uVar7 = (u32)pstOutputTask->u16TaskFence;
            pMVar1 = pstDevRes->stSetIqApiData;
            MVar2 = 0;
            do
            {
                if (pstDevRes->stIspDropFence[0].bStatus == 1)
                {
                    uVar4 = (u32)pstDevRes->stIspDropFence[0].u16DropFence;
                    if ((uVar7 == uVar4) || (uVar7 == uVar4 + 1))
                    {
                        MVar2 = 1;
                        pstDevRes->stIspDropFence[0].bStatus = 0;
                    }
                    else if (uVar4 < uVar7)
                    {
                        DBG_WRN(998, "ISP DROP Fence %d missed, maybe picture is bad \n", (u32)pstDevRes->stIspDropFence[0].u16DropFence);
                        pstDevRes->stIspDropFence[0].bStatus = 0;
                        pstDevRes->stIspDropFence[0].u16DropFence = 0;
                    }
                }
                pstDevRes = (MI_ISP_IMPL_DevRes_t *)&pstDevRes->stCallBackListHead[0].stCBListHead.pPrev;
            } while (pstDevRes != (MI_ISP_IMPL_DevRes_t *)(pMVar1 + 1));
        }
    }
    else
        MVar2 = 0;
    pMVar3 = pstOutputTask->bRewindOutputPortBuf;
    ppMVar5 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        ppMVar6 = ppMVar5 + 1;
        if ((*ppMVar5 != NULL) && ((int)((*ppMVar5)->bDrop << 0x1f) < 0))
            *pMVar3 = 1;
        pMVar3 = pMVar3 + 1;
        ppMVar5 = ppMVar6;
    } while (ppMVar6 != pstOutputTask->pastOutputPortBufInfo + 4);
    if (pMVar8->bStart == 0)
        MVar2 = 1;
    return MVar2;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnCheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    MI_BOOL MVar1;
    MI_S32 MVar3;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    mi_sys_TaskStatus_e mVar4;
    MI_ISP_IMPL_PassId_e ePassId;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    mi_sys_TaskStatus_e eStatus;

    eStatus = E_MI_SYS_TASK_RUNING;
    if (pUsrData == NULL)
    {
        DBG_ERR(2016, "null pointer err\n");
    }
    else
    {
        if (pstOutputTask != NULL)
        {
            ePassId = (MI_ISP_IMPL_PassId_e)pstOutputTask->u8PassId;
            if ((int)((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[*(int *)((int)pUsrData + 0x9c)]. u32Dbglev << 0x1e) < 0)
                ISP_DBG_PRINT("[%s]:[%d]Pass %d flow \n", __FUNCTION__, 0x7e7, ePassId);
            MVar3 = MI_ISP_PASS_Lock(*(MI_U32 *)((int)pUsrData + 0x9c),(u32)pstOutputTask->u16ChnId);
            if (MVar3 != 0)
            {
                mVar4 = E_MI_SYS_TASK_DROP;
                goto LAB_6000c06e;
            }
            pstChnRes = g_stIspModRes.stDevRes[*(int *)((int)pUsrData + 0x9c)].pstChnRes [pstOutputTask->u16ChnId];
            pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes,ePassId);
            MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stCheckOutFuncDbg);
            MVar1 = _MI_ISP_PASS_IsFrameDone(pstMHALCMDQ,pstOutputTask->u16TaskFence, pstOutputTask->pOutputTaskDrvPrivData,pUsrData,pstPassCommonRes);
            if (MVar1 == 1)
            {
                eStatus = E_MI_SYS_TASK_DONE;
            LAB_6000c11c:
                MVar1 = _MI_ISP_PASS_NeedDropTask(pstMHALCMDQ,pstOutputTask,pUsrData);
                if (MVar1 == 1)
                {
                    DBG_KMSG(2046, "isp irq status %d, chnId:%d, FrameCnt(Cur/End)(%llu, %u) drop framefence %d, bstart %d\n", *(int *)((int)pUsrData + 0x108), (u32)pstOutputTask->u16ChnId, pstPassCommonRes->stPassDbgInfo.u64FinishTaskCnt, pstPassCommonRes->u32NeedDropFrameCnt, (u32)pstOutputTask->u16TaskFence, (u32)pstChnRes->bStart);
                    eStatus = E_MI_SYS_TASK_DROP;
                }
                else if (eStatus == E_MI_SYS_TASK_DONE)
                {
                    if (pstChnRes->eLastPass == ePassId)
                        _MI_ISP_PASS_SetSwitchSensor(pstChnRes,pstOutputTask,pstPassCommonRes);
                    _MI_ISP_PASS_NeedDropOutputBuff(pstOutputTask,pUsrData,ePassId);
                }
            }
            else if (eStatus == E_MI_SYS_TASK_DONE)
                goto LAB_6000c11c;
            MI_ISP_DEBUG_CheckOutputTask(pstPassCommonRes,&eStatus,pstOutputTask);
            MI_ISP_PASS_UnLock(*(MI_U32 *)((int)pUsrData + 0x9c),(u32)pstOutputTask->u16ChnId);
            mVar4 = eStatus;
            goto LAB_6000c06e;
        }
        DBG_ERR(2017, "null pointer err\n");
    }
    mVar4 = (int)0xa0078006;
LAB_6000c06e:
    return mVar4;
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
            DBG_WRN(0x7d, "dev %d chn %d pass%d input crop invalid \n", pstChnRes->devId, pstChnRes->chnId, pstPassCommonRes->ePassId);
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
        DBG_ERR(0x89, "dev %d chn %d pass%d set inputcrop(%d, %d, %d, %d), not support layouttype %d, compress %d \n", pstChnRes->devId,
                pstChnRes->chnId, pstPassCommonRes->ePassId, pstPassInputPortRes->stOrgInputRect.u16X,
                pstPassInputPortRes->stOrgInputRect.u16Y, pstPassInputPortRes->stOrgInputRect.u16Width,
                pstPassInputPortRes->stOrgInputRect.u16Height, pstInputBuffInfo->ePhylayoutType, pstInputBuffInfo->eCompressMode);
    }

    if (MI_ISP_CHECK_InputSizeValid(pstChnRes, pstPassCommonRes) != MI_SUCCESS)
    {
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        DBG_WRN(0x93, "dev %d, chn %d, pass %d MI_ISP_CHECK_InputSizeValid fail, drop \n", pstChnRes->devId, pstChnRes->chnId,
                pstPassCommonRes->ePassId);
    }

    return s32Ret;
}

static MI_S32 _MI_ISP_PASS_CopySaveUserConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    u32 u32PlaneIdx;
    MI_ISP_OutPortParam_t *p0;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;

    u32PlaneIdx = 0;
    pstSubChnRes = NULL;
    if (pstChnRes->eFirstConfigPass == pstPassCommonRes->ePassId)
    {
        for (; u32PlaneIdx < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIdx = u32PlaneIdx + 1)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,u32PlaneIdx,&pstSubChnRes);
            CamOsMemcpy(&pstSubChnRes->stIspChnParam,&pstSubChnRes->stOrgIspChnParam,0x1c);
        }
    }
    p0 = &pstPassCommonRes->stOutputPortRes[0].stOutPutParam;
    CamOsMemcpy(&pstPassCommonRes->stInputPortRes[0].stInputRect, &pstPassCommonRes->stInputPortRes[0].stOrgInputRect,8);
    do
    {
        CamOsMemcpy(p0,p0 + 1,0x14);
        *(MI_ISP_IMPL_BufLayout_e *)(p0 + 0x2f) = *(MI_ISP_IMPL_BufLayout_e *)((int)(p0 + 0x2f) + 4);
        p0 = (MI_ISP_OutPortParam_t *)((int)(p0 + 0x3c) + 0x10);
    } while (p0 != &pstPassCommonRes->stOutputPortRes[3].stOutPutParam);
    return 0;
}

static MI_S32 _MI_ISP_PASS_IsNeedForceAckChange(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_ModuleId_e MVar1;
    u32 uVar2;
    u32 uVar3;
    u32 u32PlaneIdx;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;

    uVar3 = 0;
    pstSubChnRes = NULL;
    if (pstPassCommonRes->ePassId == pstChnRes->eFirstConfigPass)
    {
        u32PlaneIdx = uVar3;
        while (u32PlaneIdx < pstChnRes->u32MultidevTotalPlanenum)
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,u32PlaneIdx,&pstSubChnRes);
            MVar1 = pstPassCommonRes->stOutputPortRes[0].stBindModeInfo.eModId;
            pstSubChnRes->bNeedIspAckTieCfg = 1;
            if (MVar1 == E_MI_MODULE_ID_SCL)
            {
                uVar2 = (int)(s8)pstSubChnRes->u8MhalAcktieMask | 1;
            }
            else
                uVar2 = (int)(s8)pstSubChnRes->u8MhalAcktieMask & 0xfffffffe;
            uVar3 = (uVar2 & 0xff) | uVar3;
            pstSubChnRes->u8MhalAcktieMask = (MI_U8)uVar3;
            u32PlaneIdx = u32PlaneIdx + 1;
        }
    }
    return 0;
}

static MI_S32 _MI_ISP_PASS_CopyInputToOutputBufferInfo(mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BufInfo_t *pMVar1;
    MI_SYS_BufInfo_t **ppMVar2;
    u32 uVar4;
    MI_SYS_BufInfo_t **ppMVar3;

    ppMVar2 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        ppMVar3 = ppMVar2 + 1;
        pMVar1 = *ppMVar2;
        if (pMVar1 != NULL)
        {
            pMVar1->bDrop = pstInputTask->pastInputPortBufInfo[0]->bDrop;
            pMVar1 = *ppMVar2;
            uVar4 = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg + 4);
            *(int *)&pMVar1->u64SidebandMsg = (int)pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
            *(u32 *)((int)&pMVar1->u64SidebandMsg + 4) = uVar4;
        }
        ppMVar2 = ppMVar3;
    } while (ppMVar3 != pstOutputTask->pastOutputPortBufInfo + 3);
    return 0;
}

static MI_S32 _MI_ISP_PASS_SetOutputTaskDropFlag(MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BufInfo_t *pMVar1;
    MI_SYS_BufInfo_t **ppMVar2;
    MI_SYS_BufInfo_t **ppMVar3;

    ppMVar2 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        ppMVar3 = ppMVar2 + 1;
        pMVar1 = *ppMVar2;
        if ((pMVar1 != NULL) && (pstPassCommonRes->u32NeedDropFrameCnt != 0))
            pMVar1->bDrop = 1;
        ppMVar2 = ppMVar3;
    } while (ppMVar3 != pstOutputTask->pastOutputPortBufInfo + 3);
    return 0;
}

static MI_S32 _MI_ISP_PASS_SetRootIsFrameSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes)
{
    MI_SYS_BufInfo_t **ppMVar1;
    MI_SYS_BufInfo_t *pMVar3;
    MI_SYS_BufInfo_t **ppMVar2;

    ppMVar1 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        ppMVar2 = ppMVar1 + 1;
        pMVar3 = *ppMVar1;
        if ((pMVar3 != NULL) && (((pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == 1 || (pstChnRes->stSubChnRes[0].stIspChnParam.eRot != E_MI_SYS_ROTATE_NONE)) || (pstChnRes->stSubChnRes[0].stIspChnParam.bFlip == 1))))
        {
            *(u32 *)&pMVar3->u64SidebandMsg = 1;
            *(u32 *)((int)&pMVar3->u64SidebandMsg + 4) = 0x50000000;
        }
        ppMVar1 = ppMVar2;
    } while (ppMVar2 != pstOutputTask->pastOutputPortBufInfo + 3);
    return 0;
}

mi_sys_TaskPrepareRes_e MI_ISP_PASS_OnPrepareOutputTaskMetaInfo(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 MVar2;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    mi_sys_TaskPrepareRes_e mVar4;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_PassId_e ePassId;
    mi_sys_TaskPrepareRes_e eTaskPrepareRes;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_SUCCESS;
    if (pstInputTask == NULL)
    {
        DBG_ERR(1466, "null pointer err\n");
    }
    else
    {
        if (pstDevRes != NULL)
        {
            ePassId = (MI_ISP_IMPL_PassId_e)pstInputTask->u8PassId;
            if ((int)((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[pstDevRes->devId].u32Dbglev << 0x1e) < 0)
                ISP_DBG_PRINT("[%s]:[%d]Pass %d flow \n", __FUNCTION__, 0x5c1, ePassId);
            MVar2 = MI_ISP_PASS_Lock(pstDevRes->devId,(u32)pstInputTask->u16ChnId);
            if (MVar2 != 0)
            {
                mVar4 = E_MI_SYS_TASK_PREPARE_DROP;
                goto LAB_6000cb98;
            }
            pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
            pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes,ePassId);
            MI_ISP_DRVCFG_LdcPrepare(pstDevRes,pstPassCommonRes->stInputPortRes,pstMHALCMDQ,pstInputTask,pstOutputTask);
            MVar2 = MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo(pstChnRes,pstPassCommonRes,pstOutputTask) ;
            if (MVar2 == 0)
            {
                MVar2 = MI_ISP_CHECK_OutputBufferInfo(pstPassCommonRes,pstOutputTask);
                if (MVar2 != 0)
                {
                    DBG_WRN(1505, "dev %d, chn %d, pass %d CheckOutputBuffInfo FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, ePassId);
                    goto LAB_p1;
                }
                MVar2 = _MI_ISP_PASS_IsNeedForceAckChange(pstChnRes,pstPassCommonRes);
                if (MVar2 != 0)
                {
                    DBG_KMSG(1513, "dev %d, chn %d, pass %d _MI_ISP_PASS_IsNeedForceAckChange FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, ePassId);
                    goto LAB_p1;
                }
                _MI_ISP_PASS_CopyInputToOutputBufferInfo(pstInputTask,pstOutputTask);
                _MI_ISP_PASS_SetOutputTaskDropFlag(pstPassCommonRes,pstOutputTask);
                MI_ISP_DRVCFG_SetModParamsToSys(pstChnRes,pstPassCommonRes,pstOutputTask);
                if (pstChnRes->eFirstConfigPass == ePassId)
                {
                    MVar2 = MI_ISP_CHECK_ZoomInfoValid(&pstChnRes->stZoomInfo);
                    if (MVar2 == 0)
                    {
                        _MI_ISP_PASS_SetZoomSideBandMsg(pstOutputTask,pstChnRes,pstPassCommonRes);
                    }
                    else
                        _MI_ISP_PASS_SetRootIsFrameSideBandMsg(pstOutputTask,pstChnRes,pstPassCommonRes);
                }
            }
            else
            {
                ePassId = pstPassCommonRes->ePassId;
                DBG_ERR(1497, "dev %d, chn %d, pass %d MI_ISP_TRANS_SysOutputTaskToCommonBufferInfo FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
            LAB_p1:
                eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
            }
            MI_ISP_DEBUG_PrepareOutTaskMetaInfo(pstDevRes,pstPassCommonRes,pstOutputTask,&eTaskPrepareRes);
            MI_ISP_PASS_UnLock(pstDevRes->devId,(u32)pstInputTask->u16ChnId);
            mVar4 = eTaskPrepareRes;
            goto LAB_6000cb98;
        }
        DBG_ERR(1467, "null pointer err\n");
    }
    mVar4 = (int)0xa0078006;
LAB_6000cb98:
    return mVar4;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnEnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MHAL_CMDQ_CmdqInterface_t *pMVar1;
    MI_BOOL MVar2;
    MI_S32 MVar4;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_SYS_BufInfo_t *pMVar5;
    mi_sys_TaskStatus_e mVar8;
    MI_SYS_BufInfo_t **ppMVar9;
    u8 bVar11;
    MI_SYS_BufInfo_t *pMVar12;
    int iVar13;
    u32 uVar14;
    MHalVpeIspRotationType_e MVar15;
    u32 uVar16;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_SYS_BufInfo_t *u32PlaneIdx;
    MHAL_CMDQ_CmdqInterface_t *ePassId;
    u32 local_44;
    MI_BOOL bAllFrameRateCtl;
    mi_sys_TaskStatus_e eTaskStatus;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_SYS_BufInfo_t **ppMVar10;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    bAllFrameRateCtl = 1;
    eTaskStatus = E_MI_SYS_TASK_DROP;
    if (pstInputTask == NULL)
    {
        DBG_ERR(1565, "null pointer err\n");
    }
    else
    {
        if (pstDevRes != NULL)
        {
            ePassId = (MHAL_CMDQ_CmdqInterface_t *)(u32)pstInputTask->u8PassId;
            if ((int)((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[pstDevRes->devId].u32Dbglev << 0x1e) < 0)
                ISP_DBG_PRINT("[%s]:[%d]Pass %d flow \n", __FUNCTION__, 0x624, (int)ePassId);
            MVar4 = MI_ISP_PASS_Lock(pstDevRes->devId,(u32)pstInputTask->u16ChnId);
            if (MVar4 != 0)
            {
                mVar8 = E_MI_SYS_TASK_DROP;
                goto LAB_6000cdde;
            }
            pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
            pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes,(MI_ISP_IMPL_PassId_e)ePassId);
            MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stEnqueFuncDbg);
            if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x18) < 0)
                ISP_DBG_PRINT("[%s]:[%d]devid %d, chnid %d, enqueue time %llu, phyaddr %llu\n", __FUNCTION__, 0x631, pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->stPassDbgInfo.stEnqueFuncDbg.u64EnterTime, pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);
            if ((((MHAL_CMDQ_CmdqInterface_t *)(u32)pstInputTask->u16MaxValidInputPortNum == (MHAL_CMDQ_CmdqInterface_t *)0x1) && (pstInputTask->pastInputPortBufInfo[0] != NULL)) && ((pstChnRes->bStart == 1 || (ePassId != (MHAL_CMDQ_CmdqInterface_t *)0x1))))
            {
                pstDevRes->pstCmdQInf = pstMHALCMDQ;
                if ((MHAL_CMDQ_CmdqInterface_t *)pstChnRes->eFirstConfigPass == ePassId)
                {
                    pstSubChnRes = NULL;
                    for (local_44 = 0; local_44 < pstChnRes->u32MultidevTotalPlanenum; local_44 = local_44 + 1 )
                    {
                        MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,local_44,&pstSubChnRes);
                        if (pstSubChnRes->bNeedIspPDAFCfg == 1)
                        {
                            MVar4 = MI_ISP_DRVCFG_SetPDAF(pstChnRes,pstSubChnRes,pstDevRes->pstCmdQInf);
                            if (MVar4 != 0)
                            {
                                u32PlaneIdx = NULL;
                                DBG_ERR(1624, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetPDAF Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, NULL);
                                goto LAB_6000cfea;
                            }
                            pstSubChnRes->bNeedIspPDAFCfg = 0;
                        }
                        if (pstSubChnRes->bNeedIspSTACfg == 1)
                        {
                            MVar4 = MI_ISP_DRVCFG_SetSTA(pstChnRes,pstSubChnRes,pstDevRes->pstCmdQInf);
                            if (MVar4 != 0)
                            {
                                u32PlaneIdx = NULL;
                                DBG_ERR(1636, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetSTA Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, NULL);
                                goto LAB_6000cfea;
                            }
                            pstSubChnRes->bNeedIspSTACfg = 0;
                        }
                        if (pstSubChnRes->bNeedIspHdrCfg == 1)
                        {
                            MVar4 = MI_ISP_DRVCFG_SetHDRCfg(pstChnRes,pstSubChnRes,pstDevRes->pstCmdQInf);
                            if (MVar4 != 0)
                            {
                                u32PlaneIdx = NULL;
                                DBG_ERR(1648, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetHDRCfg Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, NULL);
                                goto LAB_6000cfea;
                            }
                            pstSubChnRes->bNeedIspHdrCfg = 0;
                        }
                        if (pstSubChnRes->bNeedIspInputCfg == 1)
                        {
                            MVar4 = MI_ISP_DRVCFG_InputCfg(pstChnRes,pstSubChnRes, &pstPassCommonRes->stInputPortRes[0].stInputBuffInfo, pstPassCommonRes->stInputPortRes);
                            if (MVar4 != 0)
                            {
                                u32PlaneIdx = NULL;
                                DBG_ERR(1660, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_InputCfg Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, NULL);
                                goto LAB_6000cfea;
                            }
                            if (pstSubChnRes->stMhalIspRotCfg.enRotType != E_MHAL_ISP_ROTATION_Off)
                            {
                                if (pstPassCommonRes->u32NeedDropFrameCnt == 0)
                                    pstPassCommonRes->u32NeedDropFrameCnt = 1;
                                if ((pstSubChnRes->stMhalIspRotCfg.enRotType & ~E_MHAL_ISP_MIRROR) != E_MHAL_ISP_ROTATION_Off)
                                {
                                    pstSubChnRes->u64RotPtsSave = 0;
                                    pstDevRes->stIspIsrAttr.u64LastFrameDoneTime = 0;
                                }
                            }
                            pstSubChnRes->bNeedIspInputCfg = 0;
                            pstSubChnRes->bHwReset = 0;
                            uVar14 = (u32)pstPassCommonRes->stPassDbgInfo.u64HalInputCfgCnt;
                            iVar13 = *(int *)((int)&pstPassCommonRes->stPassDbgInfo.u64HalInputCfgCnt + 4);
                            *(u32 *)&pstPassCommonRes->stPassDbgInfo.u64HalInputCfgCnt = uVar14 + 1;
                            *(u32 *)((int)&pstPassCommonRes->stPassDbgInfo.u64HalInputCfgCnt + 4) = iVar13 + (u32)(0xfffffffe < uVar14);
                        }
                        if (pstSubChnRes->bNeedIspAckTieCfg == 1)
                        {
                            MVar4 = MI_ISP_DRVCFG_SetAck(pstChnRes,pstSubChnRes,pstDevRes->pstCmdQInf);
                            if (MVar4 != 0)
                            {
                                uVar16 = 0x698;
                                u32PlaneIdx = NULL;
                                DBG_ERR(1688, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetAck Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, NULL);
                                goto LAB_p1;
                            }
                            pstSubChnRes->bNeedIspAckTieCfg = 0;
                        }
                        MVar4 = MI_ISP_DRVCFG_NextFramePts(pstDevRes,pstInputTask,pstSubChnRes);
                        if (MVar4 != 0)
                        {
                            u32PlaneIdx = NULL;
                            DBG_ERR(1699, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_NextFramePts Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, NULL);
                            goto LAB_6000cfea;
                        }
                    }
                }
                MVar2 = _MI_ISP_PASS_HaveOutputBuffer(pstOutputTask,pstPassCommonRes,&bAllFrameRateCtl);
                if (MVar2 == 0)
                {
                    if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1e) < 0)
                    {
                        pMVar12 = (MI_SYS_BufInfo_t *)pstChnRes->chnId;
                        pMVar1 = (MHAL_CMDQ_CmdqInterface_t *)pstChnRes->devId;
                        pstMHALCMDQ = ePassId;
                        ePassId = pMVar1;
                        ISP_DBG_PRINT("[%s]:[%d]Dev %d, Chn %d, pass %d, all output not get output buffer, drop \n", __FUNCTION__, 0x6ae, pMVar1, pMVar12, pstMHALCMDQ);
                        goto LAB_p2;
                    }
                    goto LAB_6000cfea;
                }
                if (pstMHALCMDQ == NULL)
                {
                    pstInputTask->pInputTaskDrvPrivData = (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt;
                    pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->stIspIsrAttr.u32FrameDoneCnt;
                }
                pMVar12 = NULL;
                u32PlaneIdx = NULL;
                pstDevRes->u16TaskFence = pstOutputTask->u16TaskFence;
            LAB_6000d216:
                if (u32PlaneIdx < (MI_SYS_BufInfo_t *)pstChnRes->u32MultidevTotalPlanenum)
                {
                    pstSubChnRes = NULL;
                    MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,(MI_U32)u32PlaneIdx,&pstSubChnRes);
                    MVar4 = MI_ISP_DRVCFG_LdcProcess(pstDevRes,pstSubChnRes,pstPassCommonRes->stInputPortRes,pstMHALCMDQ, pstInputTask,pstOutputTask);
                    if (MVar4 == 0)
                    {
                        bVar11 = pstSubChnRes->u8MhalAcktieMask | 2;
                    }
                    else
                        bVar11 = pstSubChnRes->u8MhalAcktieMask & 0xfd;
                    MVar15 = pstSubChnRes->stMhalIspRotCfg.enRotType & ~E_MHAL_ISP_MIRROR;
                    if (pstPassCommonRes->stInputPortRes[0].stBindSetting.u16BindMode == 4)
                    {
                        if (MVar15 != E_MHAL_ISP_ROTATION_Off)
                        {
                            ppMVar9 = pstOutputTask->pastOutputPortBufInfo;
                            do
                            {
                                ppMVar10 = ppMVar9 + 1;
                                pMVar5 = *ppMVar9;
                                if (pMVar5 != NULL)
                                {
                                    *(u32 *)&pMVar5->u64Pts = 0xfffffffe;
                                    *(u32 *)((int)&pMVar5->u64Pts + 4) = 0;
                                }
                                ppMVar9 = ppMVar10;
                            } while (pstOutputTask->pastOutputPortBufInfo + 3 != ppMVar10);
                        }
                    }
                    else if ((MVar15 != E_MHAL_ISP_ROTATION_Off) && (pstInputTask->pastInputPortBufInfo[0] != NULL))
                    {
                        ppMVar9 = pstOutputTask->pastOutputPortBufInfo;
                        do
                        {
                            ppMVar10 = ppMVar9 + 1;
                            pMVar5 = *ppMVar9;
                            if (pMVar5 != NULL)
                            {
                                uVar16 = *(u32 *)((int)&pstSubChnRes->u64RotPtsSave + 4);
                                *(int *)&pMVar5->u64Pts = (int)pstSubChnRes->u64RotPtsSave;
                                *(u32 *)((int)&pMVar5->u64Pts + 4) = uVar16;
                            }
                            ppMVar9 = ppMVar10;
                        } while (pstOutputTask->pastOutputPortBufInfo + 3 != ppMVar10);
                        if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1d) < 0)
                            ISP_DBG_PRINT("[%s]:[%d]DevId%d ChnId%d UsePTS:%llu SavePTS:%llu\n", __FUNCTION__, 0x6e6, pstChnRes->devId, pstChnRes->chnId, pstSubChnRes->u64RotPtsSave, pstInputTask->pastInputPortBufInfo[0]->u64Pts);
                        uVar16 = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64Pts + 4);
                        *(int *)&pstSubChnRes->u64RotPtsSave = (int)pstInputTask->pastInputPortBufInfo[0]->u64Pts;
                        *(u32 *)((int)&pstSubChnRes->u64RotPtsSave + 4) = uVar16;
                    }
                    if (pstSubChnRes->u8MhalAcktieMask == bVar11)
                    {
                    LAB_6000d374:
                        MVar4 = MI_ISP_DRVCFG_ProcessCfg(pstChnRes,pstSubChnRes,pstPassCommonRes,pstOutputTask,pstMHALCMDQ);
                        if (MVar4 == 0)
                            goto LAB_6000d3aa;
                        DBG_ERR(1800, "Dev %d, Chn %d, pass %d, planeIdx %d, MI_ISP_DRVCFG_ProcessCfg Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, u32PlaneIdx);
                    }
                    else
                    {
                        pstSubChnRes->u8MhalAcktieMask = bVar11;
                        MVar4 = MI_ISP_DRVCFG_SetAck(pstChnRes,pstSubChnRes,pstDevRes->pstCmdQInf);
                        if (MVar4 == 0)
                            goto LAB_6000d374;
                        uVar16 = 0x6fe;
                        u32PlaneIdx = NULL;
                        DBG_ERR(1790, "Dev %d, Chn %d, pass %d, subchn %d, MI_ISP_DRVCFG_SetAck Fail \n", pstChnRes->devId, pstChnRes->chnId, ePassId, NULL);
                    LAB_p1: ;
                    }
                    goto LAB_6000cfea;
                }
                pMVar12 = pstInputTask->pastInputPortBufInfo[0];
                if (((pMVar12 != NULL) && (pMVar12->eBufType == E_MI_SYS_BUFDATA_FRAME)) && (pMVar12->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA))
                    MI_ISP_PASS_SetEnqueueMsg(pstDevRes->devId,(u32)pstInputTask->u16ChnId,(MI_ISP_IMPL_PassId_e)ePassId, 1);
                eTaskStatus = E_MI_SYS_TASK_RUNING;
            }
            else
            {
                if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1e) < 0)
                {
                    pMVar12 = pstInputTask->pastInputPortBufInfo[0];
                    pMVar1 = (MHAL_CMDQ_CmdqInterface_t *)(u32)pstInputTask->u16MaxValidInputPortNum;
                    pstMHALCMDQ = (MHAL_CMDQ_CmdqInterface_t *)(u32)pstChnRes->bStart;
                    ePassId = pMVar1;
                    ISP_DBG_PRINT("[%s]:[%d]maxValidinputNum %d, inputbufferinfo %px, chn bstart %d\n", __FUNCTION__, 0x641, pMVar1, pstInputTask->pastInputPortBufInfo[0], pstMHALCMDQ);
                LAB_p2: ;
                }
            LAB_6000cfea:
                eTaskStatus = E_MI_SYS_TASK_DROP;
            }
            if (eTaskStatus == E_MI_SYS_TASK_RUNING)
            {
                CamOsAtomicIncReturn(&pstPassCommonRes->stAtomTask);
                CamOsAtomicIncReturn(pstDevRes->stDevEnqAtom + pstPassCommonRes->chnId);
            }
            MI_ISP_DEBUG_EnqueTask(pstDevRes,pstPassCommonRes,&eTaskStatus);
            MI_ISP_PASS_UnLock(pstDevRes->devId,(u32)pstInputTask->u16ChnId);
            mVar8 = eTaskStatus;
            goto LAB_6000cdde;
        }
        DBG_ERR(1566, "null pointer err\n");
    }
    mVar8 = (int)0xa0078006;
LAB_6000cdde:
    return mVar8;
LAB_6000d3aa:
    MVar2 = MI_ISP_CHECK_IsMultiPlane(pstChnRes->u32MultidevTotalPlanenum);
    if ((MVar2 != 0) && (MVar2 = MI_ISP_CHECK_IsWaitDoneIndex(pstChnRes,(MI_U32)u32PlaneIdx), MVar2 != 0))
    {
        for (; pMVar12 <= u32PlaneIdx; pMVar12 = (MI_SYS_BufInfo_t *)((int)&pMVar12->u64Pts + 1))
        {
            MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,(MI_U32)pMVar12,&pstSubChnRes);
            MVar4 = MI_ISP_DRVCFG_WaitDone(pstDevRes,pstChnRes,pstSubChnRes,pstInputTask,pstPassCommonRes,pstMHALCMDQ);
            if (MVar4 != 0)
            {
                DBG_ERR(1818, "Dev %d, Chn %d, pass %d planeIdx %u,MI_ISP_DRVCFG_WaitDone Fail cmdq %px\n", pstChnRes->devId, pstChnRes->chnId, ePassId, pMVar12, pstMHALCMDQ);
                goto LAB_p2;
            }
            MI_ISP_DRVCFG_LdcStitchBarrier(pstDevRes,pstDevRes->pstCmdQInf);
        }
    }
    u32PlaneIdx = (MI_SYS_BufInfo_t *)((int)&u32PlaneIdx->u64Pts + 1);
    goto LAB_6000d216;
}

mi_sys_TaskStatus_e MI_ISP_PASS_OnDequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    u8 bVar1;
    MI_ISP_IMPL_SubChnRes_t *pMVar3;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    MI_S32 MVar4;
    int iVar5;
    mi_sys_TaskStatus_e mVar6;
    u32 u32PlaneIdx;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    if (pstDevRes == NULL)
    {
        iVar5 = 0x827;
        mVar6 = (int)0xa0078006;
        DBG_ERR(2087, "null pointer err\n");
    }
    else
    {
        if (pstOutputTask != NULL)
        {
            bVar1 = pstOutputTask->u8PassId;
            if (((g_stIspModRes.pstModuleDbgAttr)->stDevDbgAttr[pstDevRes->devId].u32Dbglev & 2) != 0)
                ISP_DBG_PRINT("[%s]:[%d]Pass %d flow \n", __FUNCTION__, 0x82e, (u32)bVar1);
            pMVar3 = (MI_ISP_IMPL_SubChnRes_t *) MI_ISP_PASS_Lock(pstDevRes->devId,(u32)pstOutputTask->u16ChnId);
            if (pMVar3 == NULL)
            {
                pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
                pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes,(u32)bVar1);
                for (u32PlaneIdx = 0; u32PlaneIdx < pstChnRes->u32MultidevTotalPlanenum; u32PlaneIdx = u32PlaneIdx + 1)
                {
                    pstSubChnRes = pMVar3;
                    MVar4 = MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,u32PlaneIdx,&pstSubChnRes);
                    if (MVar4 == 0)
                        MI_ISP_DRVCFG_IspNotifyDone(pstSubChnRes);
                }
                MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stDequeFuncDbg);
                MI_ISP_DRVCFG_LdcNotifyDone(pstChnRes,pstOutputTask);
                iVar5 = CamOsAtomicRead(&pstPassCommonRes->stAtomTask);
                if (iVar5 == 0)
                {
                    mVar6 = E_MI_SYS_TASK_DROP;
                    DBG_ERR(2118, "atom==0, no enque, drop task\n");
                }
                else
                {
                    mVar6 = E_MI_SYS_TASK_DONE;
                    CamOsAtomicDecReturn(&pstPassCommonRes->stAtomTask);
                    CamOsAtomicDecReturn(pstDevRes->stDevEnqAtom + pstPassCommonRes->chnId);
                }
                MI_ISP_DEBUG_DequeOutputTask(pstDevRes,pstPassCommonRes,pstOutputTask);
                MI_ISP_PASS_UnLock(pstDevRes->devId,(u32)pstOutputTask->u16ChnId);
            }
            else
                mVar6 = E_MI_SYS_TASK_DROP;
            goto LAB_6000d494;
        }
        iVar5 = 0x828;
        mVar6 = (int)0xa0078006;
        DBG_ERR(2088, "null pointer err\n");
    }
LAB_6000d494:
    return mVar6;
}

MI_S32 MI_ISP_PASS_CalcOutputAllocSize(MI_SYS_WindowRect_t *pstOrgRect, MI_SYS_WindowRect_t *pstDstRect, MI_U32 u32MultiNum, MI_ISP_IMPL_BufLayout_e eIspBufLayout)
{
    CamOsMemcpy(pstDstRect,pstOrgRect,8);
    if (eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_LEFTRIGHT)
    {
        pstDstRect->u16Width = pstOrgRect->u16Width * (short)u32MultiNum;
    }
    else if (eIspBufLayout == E_MI_ISP_BUF_LAYOUT_SPLIT_TOPBUTTOM)
        pstDstRect->u16Height = pstOrgRect->u16Height * (short)u32MultiNum;
    return 0;
}

static MI_S32 _MI_ISP_PASS_OutPutBufferConfig(MI_ISP_IMPL_ChnRes_t *pstChnRes, MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig)
{
    u32 uVar2;
    u8 bVar3;
    int v2;
    u32 uVar4;
    int iVar5;
    MI_SYS_BufConf_t *pMVar6;
    MI_ISP_IMPL_PassCommonRes_t *pMVar7;
    MI_U32 *pMVar8;
    mi_sys_ChnTaskOutBufConfig_t *pmVar9;
    MI_ISP_IMPL_BufLayout_e eIspBufLayout;
    MI_SYS_WindowRect_t stDstSize;

    pMVar8 = &pstChnRes->u32MultidevTotalPlanenum;
    pMVar6 = pstBufConfig->astOutputPortPerfBufConfig;
    pMVar7 = pstPassCommonRes;
    pmVar9 = pstBufConfig;
    do
    {
        v2 = (int)pmVar9 - (int)pstBufConfig;
        if (pMVar7->stOutputPortRes[0].bEnable == 1)
        {
            eIspBufLayout = pMVar7->stOutputPortRes[0].eIspBufLayout;
            uVar2 = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64Pts + 4);
            *(int *)&pMVar6->u64TargetPts = (int)pstInputTask->pastInputPortBufInfo[0]->u64Pts;
            *(u32 *)((int)&pMVar6->u64TargetPts + 4) = uVar2;
            pMVar6->bCrcCheck = pMVar7->stOutputPortRes[0].stPortDebugInfo.bCrcCheck;
            pmVar9->bSupportInplaceProcess[0] = 0;
            pmVar9->bNeedAllocOutputBuf[0] = 1;
            pstBufConfig->bAllocModParaInfo = 1;
            CamOsMemset(&stDstSize,0,8);
            MI_ISP_PASS_CalcOutputAllocSize(&pMVar7->stOutputPortRes[0].stOutPutParam.stCropRect,&stDstSize,*pMVar8, eIspBufLayout);
            if (eIspBufLayout < E_MI_ISP_BUF_LAYOUT_MULTIPLANE)
            {
                pMVar6->eBufType = E_MI_SYS_BUFDATA_FRAME;
                pMVar6->stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                pMVar6->stFrameCfg.eFormat = pMVar7->stOutputPortRes[0].stOutPutParam.ePixelFormat ;
                pMVar6->stFrameCfg.eCompressMode = pMVar7->stOutputPortRes[0].stOutPutParam.eCompressMode;
                pMVar6->stFrameCfg.u16Width = stDstSize.u16Width;
                pMVar6->stFrameCfg.u16Height = stDstSize.u16Height;
                DBG_INFO(340, "port %d, width %d, height %d, pixel %d ,compress %d ,Crc %d\n", v2, (u32)pMVar6->stFrameCfg.u16Width, (u32)pMVar6->stFrameCfg.u16Height, pMVar6->stFrameCfg.eFormat, pMVar6->stFrameCfg.eCompressMode, (u32)pMVar6->bCrcCheck);
            }
            else
            {
                if (eIspBufLayout != E_MI_ISP_BUF_LAYOUT_MULTIPLANE)
                {
                    DBG_ERR(383, "eIspBufLayout %d not support\n", eIspBufLayout);
                    return 8;
                }
                pMVar6->eBufType = E_MI_SYS_BUFDATA_MULTIPLANE;
                pMVar6->stMultiPlaneCfg.u8SubPlaneNum = (MI_U8)*pMVar8;
                bVar3 = 0;
                while ( 1 )
                {
                    uVar4 = (u32)bVar3;
                    if (*pMVar8 <= uVar4)
                        break;
                    iVar5 = uVar4 * 0x24 + v2 * 0x140;
                    *(u32 *)((int)pstBufConfig + iVar5 + 0x44) = *(u32 *)((int)pstPassCommonRes + uVar4 * 0x68 + v2 * 0x4c0 + 0x430);
                    *(MI_SYS_CompressMode_e *)((int)pstBufConfig + iVar5 + 0x48) = pMVar7->stOutputPortRes[0].stOutPutParam.eCompressMode;
                    *(MI_U16 *)((int)pstBufConfig + iVar5 + 0x3c) = stDstSize.u16Width;
                    *(MI_U16 *)((int)pstBufConfig + iVar5 + 0x3e) = stDstSize.u16Height;
                    DBG_INFO(365, "port %d, width %d, height %d, pixel %d ,compress %d ,Crc %d\n", v2, (u32)*(u16 *)((int)pstBufConfig + iVar5 + 0x3c), (u32)*(u16 *)((int)pstBufConfig + iVar5 + 0x3e), *(int *)((int)pstBufConfig + iVar5 + 0x44), *(int *)((int)pstBufConfig + iVar5 + 0x48), (u32)pMVar6->bCrcCheck);
                    bVar3 = bVar3 + 1;
                }
            }
        }
        pmVar9 = (mi_sys_ChnTaskOutBufConfig_t *)((int)&pmVar9->u16ChnId + 1);
        pMVar7 = (MI_ISP_IMPL_PassCommonRes_t *) pMVar7->stOutputPortRes[0].stOutputBuffInfo.stPlaneBuffInfo[1].phyAddr;
        pMVar6 = pMVar6 + 1;
    } while (pmVar9 != (mi_sys_ChnTaskOutBufConfig_t *)pstBufConfig->bNeedAllocOutputBuf);
    return 0;
}

static MI_S32 _MI_ISP_PASS_IsNeedForceHdrCfgChange(MI_ISP_IMPL_SubChnRes_t *pstSubChnRes)
{
    if (((pstSubChnRes->stMhalIspHdrCfg.eHDRFusionType != pstSubChnRes->stIspChnParam.eHDRFusionType) || (pstSubChnRes->stMhalIspHdrCfg.u16HDRExposureMask != pstSubChnRes->stIspChnParam.u16HDRExposureMask)) || (pstSubChnRes->stMhalIspHdrCfg.eHDRMode != pstSubChnRes->stIspChnParam.eHDRType))
    {
        pstSubChnRes->bNeedIspHdrCfg = 1;
        DBG_KMSG(587, "chn%d isp  org/cur, hdrtype (%d,%d), HDRFusionType (%d,%d), HDRExposureMask (%d,%d), HdrCgf %d\n", pstSubChnRes->u32MhalChnId, pstSubChnRes->stMhalIspHdrCfg.eHDRMode, pstSubChnRes->stIspChnParam.eHDRType, pstSubChnRes->stMhalIspHdrCfg.eHDRFusionType, pstSubChnRes->stIspChnParam.eHDRFusionType, (u32)pstSubChnRes->stMhalIspHdrCfg.u16HDRExposureMask, (u32)pstSubChnRes->stIspChnParam.u16HDRExposureMask, (u32)pstSubChnRes->bNeedIspHdrCfg);
    }
    return 0;
}

mi_sys_TaskPrepareRes_e MI_ISP_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    u16 uVar1;
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar2;
    MI_S32 MVar4;
    MI_ISP_IMPL_PassCommonRes_t *pstPassCommonRes;
    int iVar5;
    mi_sys_TaskPrepareRes_e mVar7;
    u32 uVar8;
    CamOsAtomic_t *p0;
    int iVar9;
    MI_ISP_IMPL_PassId_e MVar10;
    u32 uVar11;
    MI_ISP_DEV MVar12;
    MI_ISP_IMPL_ChnRes_t *pstChnRes;
    MI_ISP_IMPL_BuffInfo_t *pstInputBuffInfo;
    CamOsAtomic_t *p0_00;
    mi_sys_TaskPrepareRes_e ePrePareTaskStatus;
    MI_ISP_IMPL_SubChnRes_t *pstSubChnRes;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    pMVar2 = g_stIspModRes.pstModuleDbgAttr;
    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    if (pstInputTask == NULL)
    {
        DBG_ERR(1209, "null pointer err\n");
    }
    else if (pstBufConfig == NULL)
    {
        DBG_ERR(1210, "null pointer err\n");
    }
    else
    {
        if (pstDevRes != NULL)
        {
            MVar10 = (MI_ISP_IMPL_PassId_e)pstInputTask->u8PassId;
            MVar12 = pstDevRes->devId;
            if (MVar10 != E_MI_ISP_PRE_PASSID)
                MI_SYS_Proc_BugOn(0x4c1);
            if ((int)(pMVar2->stDevDbgAttr[MVar12].u32Dbglev << 0x1e) < 0)
                ISP_DBG_PRINT("[%s]:[%d]Pass %d flow \n", __FUNCTION__, 0x4c3, MVar10);
            MVar4 = MI_ISP_PASS_Lock(pstDevRes->devId,(u32)pstInputTask->u16ChnId);
            if (MVar4 != 0)
            {
                mVar7 = E_MI_SYS_TASK_PREPARE_DROP;
                goto LAB_6000daa2;
            }
            pstChnRes = g_stIspModRes.stDevRes[pstDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
            pstPassCommonRes = MI_ISP_PASS_GetPassCommonRes(pstChnRes,MVar10);
            MI_ISP_DEBUG_CallBackEnterFuncDbg(&pstPassCommonRes->stPassDbgInfo.stPrePareFuncDbg);
            if (((pstInputTask->u16MaxValidInputPortNum == 1) && (pstInputTask->pastInputPortBufInfo[0] != NULL)) && (pstChnRes->bStart == 1))
            {
                p0_00 = &pstDevRes->stDevAtomRealtimeBind;
                iVar9 = CamOsAtomicRead(p0_00);
                if (1 < iVar9)
                {
                    iVar9 = CamOsAtomicRead(p0_00);
                    iVar5 = CamOsAtomicRead(&pstDevRes->stDevStartAtom);
                    if (iVar5 < iVar9)
                    {
                        iVar9 = CamOsAtomicRead(&pstDevRes->stDevStartAtom);
                        DBG_WRN(1256, "chn %d drop, Current start atom %d\n", pstPassCommonRes->chnId, iVar9);
                        goto LAB_6000db9e;
                    }
                }
                MVar4 = _MI_ISP_PASS_CheckWorkingAtomOverRange(pstPassCommonRes);
                if (MVar4 == 1)
                {
                    iVar9 = CamOsAtomicRead(p0_00);
                    if (iVar9 < 2)
                    {
                        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
                        goto LAB_6000dc42;
                    }
                    DBG_WRN(1269, "chn %d atom over,drop\n", pstPassCommonRes->chnId);
                }
                else
                {
                    pstInputBuffInfo = &pstPassCommonRes->stInputPortRes[0].stInputBuffInfo;
                    MVar4 = MI_ISP_TRANS_SysInputTaskToCommonBufferInfo(pstChnRes,pstPassCommonRes,pstInputTask,pstInputBuffInfo);
                    if (MVar4 == 0)
                    {
                        MI_ISP_PASS_ParseOutPutPortSideBandMsg(pstDevRes,pstChnRes,pstPassCommonRes);
                        MVar4 = MI_ISP_CHECK_InputBuffValid(pstDevRes,pstPassCommonRes,pstInputBuffInfo);
                        if (MVar4 == 0)
                        {
                            uVar11 = 0;
                            do
                            {
                                uVar8 = uVar11 & 0xff;
                                if (pstChnRes->u32TotalMultiChnNum <= uVar8)
                                {
                                    MVar4 = _MI_ISP_PASS_StInputRectConfig(pstChnRes,pstPassCommonRes);
                                    if (MVar4 != 0)
                                    {
                                        MVar10 = pstPassCommonRes->ePassId;
                                        uVar11 = (u32)pstInputTask->u16ChnId;
                                        MVar12 = pstDevRes->devId;
                                        iVar9 = 1;
                                        DBG_ERR(1316, "dev %d, chn %d, pass %d _MI_ISP_PASS_StInputRectConfig FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                                        goto LAB_p1;
                                    }
                                    MVar4 = _MI_ISP_PASS_StOutputRectConfig(pstChnRes,pstPassCommonRes);
                                    if (MVar4 != 0)
                                    {
                                        MVar10 = pstPassCommonRes->ePassId;
                                        uVar11 = (u32)pstInputTask->u16ChnId;
                                        MVar12 = pstDevRes->devId;
                                        iVar9 = 1;
                                        DBG_ERR(1324, "dev %d, chn %d, pass %d _MI_ISP_PASS_StOutputRectConfig FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                                        goto LAB_p1;
                                    }
                                    MVar4 = _MI_ISP_PASS_CopySaveUserConfig(pstChnRes,pstPassCommonRes);
                                    if (MVar4 != 0)
                                    {
                                        MVar10 = pstPassCommonRes->ePassId;
                                        uVar11 = (u32)pstInputTask->u16ChnId;
                                        MVar12 = pstDevRes->devId;
                                        iVar9 = 1;
                                        DBG_ERR(1332, "dev %d, chn %d, pass %d _MI_ISP_PASS_CopySaveUserConfig FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                                        goto LAB_p1;
                                    }
                                    MI_ISP_PASS_ParseOutPutPortSideBandMsg(pstDevRes,pstChnRes,pstPassCommonRes);
                                    MVar4 = _MI_ISP_PASS_OutPutBufferConfig(pstChnRes,pstPassCommonRes,pstInputTask,pstBufConfig);
                                    if (MVar4 != 0)
                                    {
                                        MVar10 = pstPassCommonRes->ePassId;
                                        uVar11 = (u32)pstInputTask->u16ChnId;
                                        MVar12 = pstDevRes->devId;
                                        iVar9 = 1;
                                        DBG_ERR(1341, "dev %d, chn %d, pass %d _MI_ISP_PASS_OutPutBufferConfig FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                                        goto LAB_p1;
                                    }
                                    MVar4 = _MI_ISP_PASS_GetDiParam(pstInputBuffInfo,pstChnRes->stSubChnRes);
                                    if (MVar4 != 0)
                                    {
                                        MVar10 = pstPassCommonRes->ePassId;
                                        uVar11 = (u32)pstInputTask->u16ChnId;
                                        MVar12 = pstDevRes->devId;
                                        iVar9 = 1;
                                        DBG_ERR(1349, "dev %d, chn %d, pass %d _MI_ISP_PASS_GetDiParam FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                                        goto LAB_p1;
                                    }
                                    if (pstChnRes->eFirstConfigPass != MVar10)
                                        goto LAB_6000de8c;
                                    uVar11 = 0;
                                    pstSubChnRes = NULL;
                                    goto LAB_6000de84;
                                }
                                uVar11 = uVar11 + 1;
                                MVar4 = MI_ISP_CHECK_ChnParamValid(pstDevRes->devId,pstChnRes->chnId, &pstChnRes->stSubChnRes[uVar8].stOrgIspChnParam);
                            } while (MVar4 == 0);
                            MVar10 = pstPassCommonRes->ePassId;
                            uVar1 = pstInputTask->u16ChnId;
                            MVar12 = pstDevRes->devId;
                            uVar11 = (u32)uVar1;
                            iVar9 = 1;
                            DBG_ERR(1307, "dev %d, chn %d, pass %d CheckInputBuffValid FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                        }
                        else
                        {
                            MVar10 = pstPassCommonRes->ePassId;
                            uVar1 = pstInputTask->u16ChnId;
                            MVar12 = pstDevRes->devId;
                            uVar11 = (u32)uVar1;
                            iVar9 = 1;
                            DBG_ERR(1293, "dev %d, chn %d, pass %d CheckInputBuffValid FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                        }
                    }
                    else
                    {
                        MVar10 = pstPassCommonRes->ePassId;
                        uVar11 = (u32)pstInputTask->u16ChnId;
                        MVar12 = pstDevRes->devId;
                        iVar9 = 1;
                        DBG_ERR(1284, "dev %d, chn %d, pass %d TransSysInputTaskToCommonBufferInfo FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
                    }
                LAB_p1: ;
                }
            }
            else if ((int)(pstPassCommonRes->stPassDbgInfo.u32Dbglev << 0x1e) < 0)
                ISP_DBG_PRINT("[%s]:[%d]maxinputnum %d, inputbufinfo %px, status %d \n", __FUNCTION__, 0x4db, (u32)pstInputTask->u16MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], (u32)pstChnRes->bStart);
        LAB_6000db9e:
            ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
            goto LAB_6000dc42;
        }
        DBG_ERR(1211, "null pointer err\n");
    }
    mVar7 = (int)0xa0078006;
    goto LAB_6000daa2;
LAB_6000de84:
    if (pstChnRes->u32MultidevTotalPlanenum <= uVar11)
        goto LAB_6000de8c;
    MI_ISP_PASS_GetSubChnResFromPlaneIndex(pstChnRes,uVar11,&pstSubChnRes);
    MVar4 = _MI_ISP_PASS_IsNeedForceMateDataChange(pstSubChnRes,pstInputBuffInfo);
    if (MVar4 != 0)
    {
        MVar10 = pstPassCommonRes->ePassId;
        uVar11 = (u32)pstInputTask->u16ChnId;
        MVar12 = pstDevRes->devId;
        iVar9 = 1;
        DBG_ERR(1368, "dev %d, chn %d, pass %d _MI_ISP_PASS_IsNeedForceMateDataChange FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
        goto LAB_p1;
    }
    MVar4 = _MI_ISP_PASS_IsNeedIspInputCfg(pstDevRes,pstChnRes,pstSubChnRes,pstPassCommonRes,pstInputBuffInfo);
    if (MVar4 != 0)
    {
        MVar10 = pstPassCommonRes->ePassId;
        uVar1 = pstInputTask->u16ChnId;
        MVar12 = pstDevRes->devId;
        uVar11 = (u32)uVar1;
        iVar9 = 4;
        DBG_KMSG(1379, "dev %d, chn %d, pass %d _MI_ISP_PASS_IsNeedIspInputCfg FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
        goto LAB_p1;
    }
    MVar4 = _MI_ISP_PASS_IsNeedForceHdrCfgChange(pstSubChnRes);
    if (MVar4 != 0)
    {
        MVar10 = pstPassCommonRes->ePassId;
        uVar1 = pstInputTask->u16ChnId;
        MVar12 = pstDevRes->devId;
        uVar11 = (u32)uVar1;
        iVar9 = 4;
        DBG_KMSG(1388, "dev %d, chn %d, pass %d _MI_ISP_PASS_IsNeedForceHdrCfgChange FAIL\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
        goto LAB_p1;
    }
    if ((pstSubChnRes->bNeedIspInputCfg == 1) && (iVar9 = CamOsAtomicRead(p0_00), 1 < iVar9))
    {
        p0 = pstDevRes->stDevEnqAtom;
        iVar9 = 0;
        do
        {
            iVar5 = CamOsAtomicRead(p0);
            p0 = p0 + 1;
            iVar9 = iVar9 + iVar5;
        } while (p0 != (CamOsAtomic_t *)&pstDevRes->bMultiSnrDrop);
        if (iVar9 != 0)
        {
            pstDevRes->bMultiSnrDrop = 1;
            DBG_WRN(1410, "DEV %d,chn %d, waiting devatom to 0,current enqAtom=%d\n", pstDevRes->devId, pstChnRes->chnId, iVar9);
            goto LAB_6000dfd2;
        }
        pstDevRes->bMultiSnrDrop = 0;
    }
    else
    {
    LAB_6000dfd2:
        if (pstDevRes->bMultiSnrDrop == 1)
        {
            MVar10 = pstPassCommonRes->ePassId;
            iVar9 = 2;
            uVar11 = (u32)pstInputTask->u16ChnId;
            MVar12 = pstDevRes->devId;
            DBG_WRN(1420, "dev %d, chn %d, pass %d bDualSnrDrop\n", pstDevRes->devId, (u32)pstInputTask->u16ChnId, pstPassCommonRes->ePassId);
            goto LAB_p1;
        }
    }
    uVar11 = uVar11 + 1;
    goto LAB_6000de84;
LAB_6000de8c:
    if ((pstChnRes->eLastPass == MVar10) && (MVar4 = MI_ISP_CHECK_ZoomInfoValid(&pstChnRes->stZoomInfo), MVar4 == 0))
        _MI_ISP_PASS_SetChnSmoothZoom(pstChnRes,pstPassCommonRes,pstInputTask);
    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
LAB_6000dc42:
    MI_ISP_DEBUG_PrepareInputTask(pstDevRes,pstPassCommonRes,pstInputTask,&ePrePareTaskStatus);
    MI_ISP_PASS_UnLock(pstDevRes->devId,(u32)pstInputTask->u16ChnId);
    mVar7 = ePrePareTaskStatus;
LAB_6000daa2:
    return mVar7;
}

MI_U32 MI_ISP_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_ISP_IMPL_ModuleDbglAttr_t *pMVar1;
    MI_U32 MVar2;
    MI_ISP_DEV MVar3;
    MI_ISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    pMVar1 = g_stIspModRes.pstModuleDbgAttr;
    if (pstDevRes == NULL)
    {
        DBG_ERR(2830, "null pointer err\n");
        MVar2 = (int)0xa0078006;
    }
    else
    {
        MVar3 = pstDevRes->devId;
        if (2 < u8PassId)
            MI_SYS_Proc_BugOn(0xb12);
        if ((int)(pMVar1->stDevDbgAttr[MVar3].u32Dbglev << 0x1e) < 0)
            ISP_DBG_PRINT("[%s]:[%d]dev%d Pass %d flow \n", __FUNCTION__, 0xb13, (u32)u8PassId, pstDevRes->devId);
        COMMON_ISP_PmResumeNotify(pstDevRes->devId);
        MVar2 = 0;
    }
    return MVar2;
}

#endif
