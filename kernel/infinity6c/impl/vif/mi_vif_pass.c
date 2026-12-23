#ifdef MI_VIF_IMPL_C

extern bool   g_bCrcEnable;
extern MI_U16 g_u16CompressMode;

void MI_VIF_PASS_FifoFullForceDrop(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId)
{
    MI_VIF_GROUP            groupId       = u32DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = u32DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t  *pstDevPortRes = &pstDevRes->stPortRes[u32PortId];

    if (!CAM_OS_LIST_EMPTY(&pstDevPortRes->stBufferListHead))
    {
        struct CamOsListHead_t *pos = NULL;
        struct CamOsListHead_t *n   = NULL;

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstDevPortRes->stBufferListHead)
        {
            MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);

            if (pstVifBufferInfo)
            {
                pstVifBufferInfo->bFifoFulldrop = TRUE;
            }
        }
    }
}

MI_U32 MI_VIF_PASS_SetPipeGroupStatus(MI_U32 u32DevId, MI_U32 u32PipeId)
{
    MI_U32                       u32GroupId        = 0;
    MI_U32                       u32GroupDevId     = 0;
    MI_U32                       u32PipeGroupId    = 0;
    MI_U32                       u32GroupPerPipeId = 0;
    MI_VIF_IMPL_GroupRes_t      *pstGroupRes       = NULL;
    MI_VIF_IMPL_DevRes_t        *pstDevRes         = NULL;
    MI_VIF_IMPL_PipeAttr_t      *pstPipeAttr       = NULL;
    MI_VIF_IMPL_PipeGroupAttr_t *pstPipeGroupAttr  = NULL;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr  = g_pstVifModRes->pstModuleCtlAttr;

    MI_VIF_TRANS_GetDevIdGroupIdFromModuleDevId(u32DevId, &u32GroupId, &u32GroupDevId);
    MI_VIF_TRANS_GetPipeIdGroupIdFromModulePipeId(u32PipeId, &u32PipeGroupId, &u32GroupPerPipeId);

    pstGroupRes      = &g_pstVifModRes->stGroupRes[u32GroupId];
    pstDevRes        = &pstGroupRes->stDevRes[u32GroupDevId];
    pstPipeAttr      = &g_pstVifModRes->stPipeAttr[u32PipeId];
    pstPipeGroupAttr = &g_pstVifModRes->stPipeGroupAttr[u32PipeGroupId];

    if (pstModuleCtlAttr->b5MCaseOccupy == TRUE && pstDevRes->stDevAttr.stInputRect.u16Width >= 2560)
    {
        if (pstPipeAttr->bUsed == TRUE)
        {
            pstPipeGroupAttr->bUsed     = TRUE;
            pstPipeGroupAttr->bOccupied = TRUE;
        }
        else
        {
            pstPipeGroupAttr->bUsed     = FALSE;
            pstPipeGroupAttr->bOccupied = FALSE;
        }
    }
    else
    {
        MI_U32 u32PipeIdForLoop      = 0;
        MI_U8  u8GroupPerPipeUsedNum = 0;

        for (u32PipeIdForLoop = u32PipeGroupId * MI_VIF_MAX_PIPE_PER_GROUP;
             u32PipeIdForLoop < (u32PipeGroupId + 1) * MI_VIF_MAX_PIPE_PER_GROUP; u32PipeIdForLoop++)
        {
            pstPipeAttr = &g_pstVifModRes->stPipeAttr[u32PipeIdForLoop];
            if (pstPipeAttr->bUsed == TRUE)
            {
                u8GroupPerPipeUsedNum++;
            }
        }

        if (u8GroupPerPipeUsedNum > 0)
        {
            pstPipeGroupAttr->bUsed = TRUE;
        }
        else
        {
            pstPipeGroupAttr->bUsed = FALSE;
        }

        if (u8GroupPerPipeUsedNum == MI_VIF_MAX_PIPE_PER_GROUP)
        {
            pstPipeGroupAttr->bOccupied = TRUE;
        }
        else
        {
            pstPipeGroupAttr->bOccupied = FALSE;
        }
    }

    return MI_SUCCESS;
}

MI_BOOL MI_VIF_PASS_GetLowPriPipe(MI_U32 u32DevId, MI_U32 *pu32PipeId)
{
    MI_U32                       u32PipeId          = 0;
    MI_U32                       u32LowestPriPipeId = 0;
    MI_BOOL                      bFindPipeSuccess   = FALSE;
    MI_BOOL                      bGetPipeSuccess    = FALSE;
    MI_U32                       u32GroupId         = 0;
    MI_U32                       u32GroupDevId      = 0;
    MI_VIF_IMPL_DevRes_t        *pstDevRes          = NULL;
    MI_VIF_IMPL_GroupRes_t      *pstGroupRes        = NULL;
    MI_U32                       u32LowestPri       = 0xffffffff;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr   = g_pstVifModRes->pstModuleCtlAttr;

    MI_VIF_TRANS_GetDevIdGroupIdFromModuleDevId(u32DevId, &u32GroupId, &u32GroupDevId);
    pstGroupRes = &g_pstVifModRes->stGroupRes[u32GroupId];
    pstDevRes   = &pstGroupRes->stDevRes[u32GroupDevId];

    for (u32PipeId = 0; u32PipeId < MI_VIF_MAX_PIPE_NUM; u32PipeId++)
    {
        MI_U32                       u32PipeGroupId    = 0;
        MI_U32                       u32GroupPerPipeId = 0;
        MI_VIF_IMPL_PipeAttr_t      *pstPipeAttr       = &g_pstVifModRes->stPipeAttr[u32PipeId];
        MI_VIF_IMPL_PipeGroupAttr_t *pstPipeGroupAttr  = NULL;

        MI_VIF_TRANS_GetPipeIdGroupIdFromModulePipeId(u32PipeId, &u32PipeGroupId, &u32GroupPerPipeId);
        pstPipeGroupAttr = &g_pstVifModRes->stPipeGroupAttr[u32PipeGroupId];

        if (pstPipeAttr->bUsed != FALSE || pstPipeAttr->u8CoreId != pstDevRes->u8CoreId || pstPipeGroupAttr->bOccupied != FALSE)
        {
            continue;
        }

        if (pstModuleCtlAttr->b5MCaseOccupy != FALSE && pstDevRes->stDevAttr.stInputRect.u16Width >= 2560 && pstPipeGroupAttr->bUsed != FALSE)
        {
            continue;
        }

        if (pstPipeAttr->u32Priority < u32LowestPri)
        {
            if (pstPipeAttr->u8VifDevId == MI_VIF_INVALID_DEV_ID || pstPipeAttr->u8VifDevId == u32DevId)
            {
                u32LowestPri       = pstPipeAttr->u32Priority;
                u32LowestPriPipeId = u32PipeId;
                bFindPipeSuccess   = TRUE;
            }
        }
    }

    if (bFindPipeSuccess)
    {
        *pu32PipeId     = u32LowestPriPipeId;
        bGetPipeSuccess = TRUE;
    }

    return bGetPipeSuccess;
}

MI_BOOL MI_VIF_PASS_GetHdrPipe(MI_VIF_DEV DevId, MI_U32 u32PipeId, MI_U32 *pu32PipeHdr)
{
    MI_VIF_IMPL_DevRes_t   *pstDevRes          = NULL;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes        = NULL;
    MI_U32                  u32GroupId         = 0;
    MI_U32                  u32GroupDevId      = 0;
    MI_BOOL                 bGetHdrPipeSuccess = FALSE;
    MI_U32                  u32CoreMaxPipeNum  = 0;

    MI_VIF_TRANS_GetDevIdGroupIdFromModuleDevId(DevId, &u32GroupId, &u32GroupDevId);
    pstGroupRes       = &g_pstVifModRes->stGroupRes[u32GroupId];
    pstDevRes         = &pstGroupRes->stDevRes[u32GroupDevId];
    u32CoreMaxPipeNum = (pstDevRes->u8CoreId + 1) * 6;

    if (u32PipeId == 0)
    {
        *pu32PipeHdr       = 1;
        bGetHdrPipeSuccess = TRUE;
    }
    else
    {
        if (MI_VIF_PASS_GetLowPriPipe(DevId, pu32PipeHdr) == TRUE)
        {
            bGetHdrPipeSuccess = TRUE;
        }
    }

    if (*pu32PipeHdr >= u32CoreMaxPipeNum || g_pstVifModRes->stPipeAttr[*pu32PipeHdr].bUsed == TRUE
        || g_pstVifModRes->stPipeAttr[*pu32PipeHdr].u8CoreId != pstDevRes->u8CoreId)
    {
        bGetHdrPipeSuccess = FALSE;
    }
    else if (u32PipeId != 0 && u32PipeId != MI_VIF_INVALID_PIPE_ID)
    {
        MI_U32                       u32PipeGroupId    = 0;
        MI_U32                       u32GroupPerPipeId = 0;
        MI_VIF_IMPL_PipeGroupAttr_t *pstPipeGroupAttr  = NULL;

        MI_VIF_TRANS_GetPipeIdGroupIdFromModulePipeId(*pu32PipeHdr, &u32PipeGroupId, &u32GroupPerPipeId);
        pstPipeGroupAttr = &g_pstVifModRes->stPipeGroupAttr[u32PipeGroupId];
        if (pstPipeGroupAttr->bOccupied == TRUE)
        {
            bGetHdrPipeSuccess = FALSE;
        }
    }

    return bGetHdrPipeSuccess;
}

MI_S32 MI_VIF_PASS_GetHdrNextDev(MI_U32 u32DevId, MI_VIF_HDRType_e eHdrType, MI_U32 *pu32DevId)
{
    MI_U32 u32HdrVcNum = (eHdrType == E_MI_VIF_HDR_TYPE_OFF) ? 1 : 2;
    MI_U8  i           = 0;

    for (i = 0; i < u32HdrVcNum; i++)
    {
        pu32DevId[i] = u32DevId + i;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_GetFreePipeId(MI_U32 u32DevId, MI_U32 *pu32VifPipe)
{
    MI_U32                  u32GroupId = 0, u32GroupDevId = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes      = NULL;
    MI_VIF_IMPL_DevRes_t   *pstDevRes        = NULL;
    MI_BOOL                 bFindPipeSuccess = FALSE;
    MI_S32                  s32Ret           = MI_SUCCESS;

    MI_VIF_TRANS_GetDevIdGroupIdFromModuleDevId(u32DevId, &u32GroupId, &u32GroupDevId);
    pstGroupRes = &g_pstVifModRes->stGroupRes[u32GroupId];
    pstDevRes   = &pstGroupRes->stDevRes[u32GroupDevId];

    if (pstDevRes->u8NeedUsePipeId == MI_VIF_INVALID_PIPE_ID)
    {
        MI_U32 u32LowestPriPipeId = 0;

        bFindPipeSuccess = MI_VIF_PASS_GetLowPriPipe(u32DevId, &u32LowestPriPipeId);
        if (bFindPipeSuccess == TRUE)
        {
            MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_pstVifModRes->stPipeAttr[u32LowestPriPipeId];

            pstPipeAttr->bUsed      = TRUE;
            pstPipeAttr->u8VifDevId = u32DevId;
            *pu32VifPipe            = u32LowestPriPipeId;
            MI_VIF_PASS_SetPipeGroupStatus(u32DevId, u32LowestPriPipeId);
        }
        else
        {
            DBG_ERR(310, "VIF Dev%d, hdr %d find pipe fail \n", u32DevId, pstGroupRes->stGroupAttr.eHDRType);
            *pu32VifPipe = MI_VIF_INVALID_PIPE_ID;
            return MI_ERR_VIF_INVALID_PARA;
        }
    }
    else if (pstDevRes->u8NeedUsePipeId < MI_VIF_MAX_PIPE_NUM)
    {
        MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_pstVifModRes->stPipeAttr[pstDevRes->u8NeedUsePipeId];

        if (pstPipeAttr->bUsed == FALSE && pstPipeAttr->u8CoreId == pstDevRes->u8CoreId)
        {
            pstPipeAttr->bUsed      = TRUE;
            pstPipeAttr->u8VifDevId = u32DevId;
            *pu32VifPipe            = pstDevRes->u8NeedUsePipeId;
            MI_VIF_PASS_SetPipeGroupStatus(u32DevId, pstDevRes->u8NeedUsePipeId);
        }
        else
        {
            *pu32VifPipe = MI_VIF_INVALID_PIPE_ID;
            if (g_bDualSnrRealMode == FALSE)
            {
                DBG_ERR(340, "Dev%d, need use pipe %d, but have use by Dev%d or (Pipe->CoreId=%u,DevCoreId=%u,pstPipeAttr->bUsed=%u)\n",
                        u32DevId, pstDevRes->u8NeedUsePipeId, pstPipeAttr->u8VifDevId, pstPipeAttr->u8CoreId, pstDevRes->u8CoreId,
                        pstPipeAttr->bUsed);
                return MI_ERR_VIF_INVALID_PARA;
            }
        }
    }
    else
    {
        DBG_ERR(361, "VIF Dev%d, u8NeedUsePipeId %d over range %d \n", u32DevId, pstDevRes->u8NeedUsePipeId, MI_VIF_MAX_PIPE_NUM);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
    {
        MI_U32 u32PipeHdr     = 0;
        MI_U32 u32HdrDevId[3] = {MI_VIF_INVALID_DEV_ID, MI_VIF_INVALID_DEV_ID, MI_VIF_INVALID_DEV_ID};

        MI_VIF_PASS_GetHdrNextDev(u32DevId, pstGroupRes->stGroupAttr.eHDRType, u32HdrDevId);
        if (u32HdrDevId[1] < MI_VIF_MAX_DEV_NUM)
        {
            MI_VIF_TRANS_GetDevIdGroupIdFromModuleDevId(u32HdrDevId[1], &u32GroupId, &u32GroupDevId);
            pstGroupRes = &g_pstVifModRes->stGroupRes[u32GroupId];
            pstDevRes   = &pstGroupRes->stDevRes[u32GroupDevId];

            if (pstDevRes->u8NeedUsePipeId == MI_VIF_INVALID_PIPE_ID)
            {
                if (MI_VIF_PASS_GetHdrPipe(u32DevId, *pu32VifPipe, &u32PipeHdr) != TRUE)
                {
                    DBG_ERR(384, "Dev%d, use pipe %d, %d, find hdrpipe fail \n", u32DevId, *pu32VifPipe, u32PipeHdr);
                    *pu32VifPipe = MI_VIF_INVALID_PIPE_ID;
                    return MI_ERR_VIF_INVALID_PARA;
                }
            }
            else if (pstDevRes->u8NeedUsePipeId < MI_VIF_MAX_PIPE_NUM)
            {
                MI_VIF_IMPL_PipeAttr_t *pstPipeAttr = &g_pstVifModRes->stPipeAttr[pstDevRes->u8NeedUsePipeId];

                if (pstPipeAttr->bUsed == TRUE || pstPipeAttr->u8CoreId != pstDevRes->u8CoreId)
                {
                    DBG_ERR(402,
                            "Dev%d, need use pipe %d, but have use by Dev%d or (Pipe->CoreId=%u,DevCoreId=%u,pstPipeAttr->bUsed=%u)\n",
                            u32HdrDevId[1], pstDevRes->u8NeedUsePipeId, pstPipeAttr->u8VifDevId, pstPipeAttr->u8CoreId, pstDevRes->u8CoreId,
                            pstPipeAttr->bUsed);
                    *pu32VifPipe = MI_VIF_INVALID_PIPE_ID;
                    s32Ret       = MI_ERR_VIF_INVALID_PARA;
                }
                u32PipeHdr = pstDevRes->u8NeedUsePipeId;
            }
            else
            {
                DBG_ERR(414, "VIF Dev%d, u8NeedUsePipeId %d over range %d \n", u32HdrDevId[1], pstDevRes->u8NeedUsePipeId,
                        MI_VIF_MAX_PIPE_NUM);
                return MI_ERR_VIF_INVALID_PARA;
            }

            if (s32Ret == MI_SUCCESS)
            {
                MI_VIF_IMPL_PipeAttr_t *pstPipeAttr    = &g_pstVifModRes->stPipeAttr[*pu32VifPipe];
                MI_VIF_IMPL_PipeAttr_t *pstPipeAttrHdr = &g_pstVifModRes->stPipeAttr[u32PipeHdr];

                pstDevRes->u32PipeId                        = u32PipeHdr;
                pstPipeAttr->stPipePortCfg[0].u32HdrPipe    = u32PipeHdr;
                pstPipeAttrHdr->bUsed                       = TRUE;
                pstPipeAttrHdr->u8VifDevId                  = u32DevId;
                pstPipeAttrHdr->stPipePortCfg[0].u32Port_EN = TRUE;
                pstPipeAttrHdr->stPipecfg.u32PipeEnable     = TRUE;
                MI_VIF_PASS_SetPipeGroupStatus(u32DevId, u32PipeHdr);
            }
        }
    }

    return s32Ret;
}

static inline void _MI_VIF_PASS_GetSysTaskAddr(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_PORT u32PortIndex, MI_U8 u8BufferID,
                                               mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_PHY *phySysTaskAddr,
                                               MI_VIF_IMPL_PipeType_e ePipeType)
{
    MI_VIF_IMPL_PortRes_t *pstDevPortRes        = &pstDevRes->stPortRes[u32PortIndex];
    MI_SYS_BufInfo_t      *pstOutputPortBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];
    MI_U8                  u8Multiple           = (ePipeType == E_MI_VIF_IMPL_PIPETYPE_MAIN) ? 0 : 1;

    if (pstOutputPortBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        *phySysTaskAddr = pstOutputPortBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferID].phyAddr[0]
                          + pstOutputPortBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferID].u16Stride[0]
                                * pstDevPortRes->stOutputPortAttr.stCapRect.u16Height * u8Multiple;
    }
    else if (pstOutputPortBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && pstOutputPortBufInfo->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
    {
        *phySysTaskAddr =
            pstOutputPortBufInfo->stFrameData.phyAddr[0]
            + pstOutputPortBufInfo->stFrameData.u32Stride[0] * pstDevPortRes->stOutputPortAttr.stCapRect.u16Height * u8Multiple;
    }
}

static inline MI_BOOL _MI_VIF_PASS_NeedAllocBuf(mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_U32  u32PortId     = 0;
    MI_BOOL bNeedAllocBuf = FALSE;

    for (u32PortId = 0; u32PortId < MI_VIF_MAX_PORT_NUM; u32PortId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32PortId];

        if (pstPortRes->bEnable == TRUE)
        {
            if (CamOsAtomicRead(&pstPortRes->stAtomTask) > pstPortRes->u16InitAtom)
            {
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 478, "dev %d port%d bindmode %d, atom %d, initatom %d \n",
                               pstDevRes->u8DevId, u32PortId, pstPortRes->stBindSetting.u32BindMode,
                               CamOsAtomicRead(&pstPortRes->stAtomTask), pstPortRes->u16InitAtom);
                pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
            }
            else if (pstDevRes->u32FramestartNum > pstDevRes->u32AsyncLastIsrNum || pstPortRes->bFrc == FALSE)
            {
                pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
                bNeedAllocBuf                                   = TRUE;
            }
            else
            {
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 498, "dev %d port%d FramestartNum %d, AsyncLastIsrNum %d\n",
                               pstDevRes->u8DevId, u32PortId, pstDevRes->u32FramestartNum, pstDevRes->u32AsyncLastIsrNum);
                pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
            }
        }
    }

    return bNeedAllocBuf;
}

static inline void _MI_VIF_PASS_CopySaveUserConfig(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_U32                  u32PortId   = 0;
    MI_VIF_GROUP            groupId     = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &g_pstVifModRes->stGroupRes[groupId];

    for (u32PortId = 0; u32PortId < MI_VIF_MAX_PORT_NUM; u32PortId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32PortId];

        if (!pstPortRes->bEnable)
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 521, "Dev%d, port%d, porten %d", pstDevRes->u8DevId, u32PortId,
                           pstPortRes->bEnable);
            continue;
        }

        MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
        {
            MI_U16                     u16DevIdPerGroup = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
            MI_VIF_IMPL_DevRes_t      *pstSubDevRes     = &g_pstVifModRes->stGroupRes[groupId].stDevRes[u16DevIdPerGroup];
            MI_VIF_IMPL_PortRes_t     *pstSubPortRes    = &pstSubDevRes->stPortRes[u32PortId];
            MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr =
                &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[groupId].stDevCtlAttr[u16DevIdPerGroup].stPortCtlAttr[u32PortId];
            MHal_VIF_WorkMode_e eVifWorkMode = (pstSubPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                                                   ? E_MHAL_VIF_WORK_MODE_REALTIME
                                                   : E_MHAL_VIF_WORK_MODE_FRAMEMODE;

            memcpy(&pstSubPortRes->stOutputPortAttr, &pstPortRes->stOrgOutputPortAttr, sizeof(MI_VIF_OutputPortAttr_t));
            if (eVifWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME)
            {
                pstSubPortRes->stOutputPortAttr.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
            }
            else if (pstPortCtlAttr->u8CompressMode != 0xff)
            {
                pstSubPortRes->stOutputPortAttr.eCompressMode = pstPortCtlAttr->u8CompressMode;
            }
        }
    }
}

static inline void _MI_VIF_PASS_OutputBufferConfig(mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_U32                  u32PortId     = 0;
    MI_VIF_GROUP            groupId       = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];

    for (u32PortId = 0; u32PortId < MI_VIF_MAX_PORT_NUM; u32PortId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes   = &pstDevRes->stPortRes[u32PortId];
        MHal_VIF_WorkMode_e    eVifWorkMode = (pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                                                  ? E_MHAL_VIF_WORK_MODE_REALTIME
                                                  : E_MHAL_VIF_WORK_MODE_FRAMEMODE;
        MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr =
            &g_pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[groupId].stDevCtlAttr[devIdPerGroup].stPortCtlAttr[u32PortId];

        if (!pstPortRes->bEnable)
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 577, "Dev%d, port%d, porten %d", pstDevRes->u8DevId, u32PortId,
                           pstPortRes->bEnable);
            continue;
        }

        pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].u32Flags = 0;
        pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType =
            (pstGroupRes->u32GroupMapCnt == 1) ? E_MI_SYS_BUFDATA_FRAME : E_MI_SYS_BUFDATA_MULTIPLANE;

        if (pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFormat        = pstPortRes->stOutputPortAttr.ePixFormat;
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Width       = pstPortRes->stOutputPortAttr.stDestSize.u16Width;
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eCompressMode  = pstPortRes->stOutputPortAttr.eCompressMode;
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].bCrcCheck =
                (eVifWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME) ? FALSE : pstPortCtlAttr->bCrcEnable;
            if (pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF && eVifWorkMode != E_MHAL_VIF_WORK_MODE_REALTIME)
            {
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height =
                    (pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight) * 2;
            }
            else
            {
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height =
                    pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight;
            }
        }
        else
        {
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.u8SubPlaneNum = pstGroupRes->u32GroupMapCnt;
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.eFrameScanMode =
                E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.eFormat =
                pstPortRes->stOutputPortAttr.ePixFormat;
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.u16Width =
                pstPortRes->stOutputPortAttr.stDestSize.u16Width;
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.eCompressMode =
                pstPortRes->stOutputPortAttr.eCompressMode;
            pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].bCrcCheck =
                (eVifWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME) ? FALSE : pstPortCtlAttr->bCrcEnable;
            if (pstGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF
                && pstPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
            {
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.u16Height =
                    (pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight) * 2;
            }
            else
            {
                pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId].stMultiPlaneCfg.stFrameCfg.u16Height =
                    pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight;
            }
        }
    }
}

static inline void _MI_VIF_PASS_AdjustFuncRewindStatus(MI_U32 *pu32RewindCnt, MI_BOOL *pbOverCnt)
{
    (*pu32RewindCnt)++;
    if (*pu32RewindCnt > MI_VIF_MAX_REWIND_CNT)
    {
        *pu32RewindCnt = 0;
        *pbOverCnt     = TRUE;
    }
}

static inline MI_BOOL _MI_VIF_PASS_HaveOutputBuffer(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                    MI_BOOL *pbAllFrameRateCtl)
{
    MI_U32  u32PortIndex = 0;
    MI_BOOL bHasBuff     = FALSE;

    *pbAllFrameRateCtl = TRUE;
    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32PortIndex];

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            bHasBuff = TRUE;
        }
        else if (pstPortRes->bEnable == TRUE)
        {
            pstPortRes->stPortDbgInfo.u32GetFailCount++;
            *pbAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex];
        }
    }

    return bHasBuff;
}

static inline MI_S32 _MI_VIF_PASS_QueueFrameBuffer(MI_VIF_DEV DevId, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_PORT PortId)
{
    MI_S32                  s32Ret        = MI_SUCCESS;
    MI_VIF_GROUP            groupId       = DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = &pstGroupRes->stDevRes[devIdPerGroup];

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t       *pstSubGroupRes      = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t         *pstSubDevRes        = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t        *pstSubDevPortRes    = &pstSubDevRes->stPortRes[PortId];
        MI_VIF_IMPL_CommonBuffInfo_t *pstOutputBufferInfo = &pstSubDevPortRes->stOutputBufferInfo;
        MI_VIF_IMPL_BufferInfo_t     *pstVifBufferInfo    = NULL;
        MI_U32                        u32SubDevId         = groupId * MI_VIF_MAX_DEV_PER_GROUP + devIdPerGroup;
        MHal_VIF_WorkMode_e           eVifWorkMode        = (pstSubDevPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
                                                                ? E_MHAL_VIF_WORK_MODE_REALTIME
                                                                : E_MHAL_VIF_WORK_MODE_FRAMEMODE;
        MHal_VIF_RingBufElm_t stFbInfo;

        memset(&stFbInfo, 0, sizeof(MHal_VIF_RingBufElm_t));
        if (eVifWorkMode == E_MHAL_VIF_WORK_MODE_REALTIME || pstSubDevPortRes->bEnable != TRUE)
        {
            continue;
        }

        if (pstOutputBufferInfo->phyAddr[0] == 0
            && (pstSubDevPortRes->stBindModeInfo.eModId >= E_MI_MODULE_ID_MAX
                || pstOutputTask->bOutputPortMaskedByFrmrateCtrl[PortId] != TRUE))
        {
            continue;
        }

        stFbInfo.u64PhyAddr[0] = pstOutputBufferInfo->phyAddr[0];
        stFbInfo.u64PhyAddr[1] = pstOutputBufferInfo->phyAddr[1];
        stFbInfo.u32Stride[0]  = pstOutputBufferInfo->u16BuffStride[0];
        stFbInfo.u32Stride[1]  = pstOutputBufferInfo->u16BuffStride[1];
        stFbInfo.nCropX        = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16X;
        stFbInfo.nCropY        = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16Y;
        stFbInfo.nCropW        = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16Width;
        stFbInfo.nCropH        = pstSubDevPortRes->stOutputPortAttr.stCapRect.u16Height;
        stFbInfo.eFieldType    = (MHalFieldType_e)pstSubDevRes->stDevAttr.eField;
        stFbInfo.eCrcMode      = pstOutputBufferInfo->eCrcMode;
        if (pstOutputBufferInfo->phyAddr[0] == 0)
        {
            stFbInfo.u8SkipFrame = TRUE;
        }

        if (MI_VIF_CHECK_BufferListAvailable(u32SubDevId, PortId, &stFbInfo.u64PhyAddr[0]) != MI_SUCCESS)
        {
            return MI_ERR_VIF_BUF_FULL;
        }

        pstVifBufferInfo = CamOsMemCacheAlloc(&pstDevRes->stDevCachePool);
        if (pstVifBufferInfo == NULL)
        {
            DBG_ERR(761, "dev %d, port %d, mem alloc failed !!!\n", u32SubDevId, PortId);
            return MI_ERR_VIF_INVALID_PARA;
        }

        memset(pstVifBufferInfo, 0, sizeof(MI_VIF_IMPL_BufferInfo_t));
        if (stFbInfo.u8SkipFrame == TRUE)
        {
            pstVifBufferInfo->bSkipFrame = TRUE;
            pstSubDevPortRes->u32FenceID++;
            stFbInfo.u64PhyAddr[0] = (pstSubDevPortRes->u32FenceID * 16) & 0xff;
        }

        pstVifBufferInfo->phyAddr[0] = stFbInfo.u64PhyAddr[0];
        if (pstSubGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
        {
            pstVifBufferInfo->phyAddr[1] = stFbInfo.u64PhyAddr[0] + stFbInfo.u32Stride[0] * stFbInfo.nCropH;
        }

        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 785,
                       "MI_VIF_DRVCFG_QueueFrameBuffer:DevId%d, port%d, crop(%d,%d,%d,%d), eFieldType %d, fbaddr 0x%llx, bFrc %d, "
                       "bEraseBuffer %d, CRCMode %d, bSkip %d\n",
                       u32SubDevId, PortId, stFbInfo.nCropX, stFbInfo.nCropY, stFbInfo.nCropW, stFbInfo.nCropH, stFbInfo.eFieldType,
                       stFbInfo.u64PhyAddr[0], pstOutputTask->bOutputPortMaskedByFrmrateCtrl[PortId],
                       pstSubDevPortRes->stPortDbgInfo.bEraseBuffer, stFbInfo.eCrcMode, pstVifBufferInfo->bSkipFrame);

        if (MI_VIF_DRVCFG_QueueFrameBuffer(u32SubDevId, PortId, &stFbInfo) != MI_SUCCESS)
        {
            CamOsMemCacheFree(&pstDevRes->stDevCachePool, pstVifBufferInfo);
            return MI_ERR_VIF_INVALID_PARA;
        }

        pstVifBufferInfo->u64SaveFinishNum = pstSubDevPortRes->u32WdmaDoneNum + pstSubDevPortRes->u32WdmaDvCnt;
        CAM_OS_LIST_ADD_TAIL(&pstVifBufferInfo->stBufferListNode, &pstSubDevPortRes->stBufferListHead);
    }

    return s32Ret;
}

static inline MI_BOOL _MI_VIF_PASS_AllBufferDone(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_U32 u32PipeId, MI_VIF_PORT u32PortIndex,
                                                 MI_PHY *phySysTaskAddr, MI_VIF_IMPL_PipeType_e ePipeType)
{
    MI_BOOL                 bRet           = FALSE;
    MI_BOOL                 bLostFrameDone = FALSE;
    MI_VIF_IMPL_PortRes_t  *pstDevPortRes  = &pstDevRes->stPortRes[u32PortIndex];
    struct CamOsListHead_t *pos            = NULL;
    struct CamOsListHead_t *n              = NULL;
    MI_PHY                  phyAddr        = 0;

    pstDevPortRes->u8FindBufInListDepth = CamOsAtomicRead(&pstDevPortRes->stAtomTask);
    CAM_OS_LIST_FOR_EACH_SAFE_INVERSE(pos, n, &pstDevPortRes->stBufferListHead)
    {
        MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);

        phyAddr = pstVifBufferInfo->phyAddr[ePipeType];
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 827, "DevId%d, PipeId%d, port%d, list phyaddr:0x%llx, SysTaskAddr:0x%llx\n",
                       pstDevRes->u8DevId, u32PipeId, u32PortIndex, phyAddr, *phySysTaskAddr);

        if (phyAddr == *phySysTaskAddr)
        {
            if (ePipeType == E_MI_VIF_IMPL_PIPETYPE_MAIN)
            {
                pstVifBufferInfo->bFramedone = TRUE;
            }
            bRet = TRUE;
            if (bLostFrameDone && pstVifBufferInfo->bFifoFulldrop != TRUE && pstDevPortRes->bEnable == TRUE)
            {
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 842,
                               "DevId%d, PipeId%d, port%d, lost Frame done, vif buffer addr:0x%llx, force release task!\n",
                               pstDevRes->u8DevId, u32PipeId, u32PortIndex, pstVifBufferInfo->phyAddr[ePipeType]);
            }
        }

        if (pstVifBufferInfo->bSkipFrame == TRUE && ePipeType == E_MI_VIF_IMPL_PIPETYPE_MAIN)
        {
            pstVifBufferInfo->bFramedone = TRUE;
        }
        bLostFrameDone = TRUE;
    }

    return bRet;
}

static inline MI_BOOL _MI_VIF_PASS_FindDoneBuffer(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_U32 u32PipeId, MI_VIF_PORT u32PortIndex,
                                                  MI_PHY *phySysTaskAddr, MI_VIF_IMPL_PipeType_e ePipeType,
                                                  MHal_VIF_FrameInfo_t *pstMhalFrameInfo)
{
    MI_BOOL                      bRet                 = FALSE;
    MI_VIF_IMPL_PortRes_t       *pstDevPortRes        = &pstDevRes->stPortRes[u32PortIndex];
    MI_BOOL                      bFounddonebase       = FALSE;
    MI_BOOL                      bLostFrameDone       = FALSE;
    struct CamOsListHead_t      *pos                  = NULL;
    struct CamOsListHead_t      *n                    = NULL;
    MI_U8                        u8FindBufInListDepth = 0;
    MI_PHY                       comparePhyAddr       = 0;
    MI_PHY                       phyAddr              = 0;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr     = g_pstVifModRes->pstModuleCtlAttr;

    CAM_OS_LIST_FOR_EACH_SAFE_INVERSE(pos, n, &pstDevPortRes->stBufferListHead)
    {
        MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo      = NULL;
        MI_VIF_IMPL_BufferInfo_t *pstNextVifBufferInfo  = NULL;
        MI_VIF_IMPL_BufferInfo_t *pstCheckVifBufferInfo = NULL;

        pstVifBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
        phyAddr          = pstVifBufferInfo->phyAddr[ePipeType];
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 890, "DevId%d, PipeId%d, port%d, list phyaddr:0x%llx, SysTaskAddr:0x%llx\n",
                       pstDevRes->u8DevId, u32PipeId, u32PortIndex, phyAddr, *phySysTaskAddr);

        if (pstVifBufferInfo->u64SaveFinishNum >= pstDevPortRes->u64CurFinishNum)
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 896,
                           "DevId%d, PipeId%d, port%d, SaveFinish:%llu <= CurFinish:%llu, wait next check.\n", pstDevRes->u8DevId, u32PipeId,
                           u32PortIndex, pstVifBufferInfo->u64SaveFinishNum, pstDevPortRes->u64CurFinishNum);
            continue;
        }

        if (pstModuleCtlAttr->bUseCurrentWrite == TRUE)
        {
            if (pos->pNext == &pstDevPortRes->stBufferListHead)
            {
                continue;
            }
            pstNextVifBufferInfo  = CAM_OS_LIST_ENTRY(pos->pNext, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
            pstCheckVifBufferInfo = pstNextVifBufferInfo;
            comparePhyAddr        = pstMhalFrameInfo->u64CurrentWrite;
        }
        else
        {
            pstCheckVifBufferInfo = pstVifBufferInfo;
            comparePhyAddr        = pstMhalFrameInfo->u64DoneBase;
        }

        if (pstCheckVifBufferInfo->phyAddr[ePipeType] == comparePhyAddr)
        {
            bFounddonebase = TRUE;
        }

        if (bLostFrameDone && pstVifBufferInfo->bSkipFrame != TRUE && pstVifBufferInfo->bFifoFulldrop != TRUE)
        {
            DBG_KMSG("DevId%d,PipeId%d, port%d, lost Frame done, vif buffer addr:0x%llx, force release task!\n", pstDevRes->u8DevId,
                     u32PipeId, u32PortIndex, pstVifBufferInfo->phyAddr[0]);
        }

        if (bFounddonebase == TRUE)
        {
            u8FindBufInListDepth++;
            if (phyAddr == *phySysTaskAddr)
            {
                bRet = TRUE;
                if (ePipeType == E_MI_VIF_IMPL_PIPETYPE_MAIN)
                {
                    pstVifBufferInfo->bFramedone        = TRUE;
                    pstDevPortRes->u8FindBufInListDepth = u8FindBufInListDepth;
                }
            }
            if (pstVifBufferInfo->bSkipFrame == TRUE)
            {
                pstVifBufferInfo->bFramedone = TRUE;
            }
            bLostFrameDone = TRUE;
        }
    }

    return bRet;
}

static inline MI_BOOL _MI_VIF_PASS_CheckBufferDone(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_PORT u32PortIndex, MI_PHY *phySysTaskAddr,
                                                   MI_VIF_IMPL_PipeType_e ePipeType)
{
    MI_BOOL                    bRet          = FALSE;
    MI_U32                     u32PipeId     = pstDevRes->u32PipeId;
    MI_VIF_IMPL_PortRes_t     *pstDevPortRes = &pstDevRes->stPortRes[u32PortIndex];
    MI_VIF_IMPL_PipeAttr_t    *pstPipeAttr   = &g_pstVifModRes->stPipeAttr[u32PipeId];
    MHal_VIF_FrameInfo_t       stMhalFrameInfo;
    MI_VIF_IMPL_PortDbgInfo_t *pstPortDbgInfo = &pstDevPortRes->stPortDbgInfo;

    if (ePipeType != E_MI_VIF_IMPL_PIPETYPE_MAIN)
    {
        u32PipeId = pstPipeAttr->stPipePortCfg[u32PortIndex].u32HdrPipe;
    }

    pstDevPortRes->u64CurFinishNum = pstDevPortRes->u32WdmaDoneNum + pstDevPortRes->u32WdmaDvCnt;
    memset(&stMhalFrameInfo, 0, sizeof(MHal_VIF_FrameInfo_t));
    if (pstPortDbgInfo->stForceMhalFrameInfo.u64CurrentWrite == 0)
    {
        if (MI_VIF_DRVCFG_QueryFrameInfo(pstDevPortRes, u32PipeId, &stMhalFrameInfo) != MI_SUCCESS)
        {
            goto EXIT;
        }
    }
    else
    {
        stMhalFrameInfo.u8ValidCnt     = pstPortDbgInfo->stForceMhalFrameInfo.u8ValidCnt;
        stMhalFrameInfo.u8WdmaInactive = pstPortDbgInfo->stForceMhalFrameInfo.u8WdmaInactive;
        memset(&pstPortDbgInfo->stForceMhalFrameInfo, 0, sizeof(MHal_VIF_FrameInfo_t));
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 996,
                   "MHal_VIF_QueryFramesInfo DevId%d, Pipe%d, port%d, ePipeType %d, donebase:0x%llx CurWrite:0x%llx FifoValid:%u "
                   "wdmaInactive:%u pts:%llu atom:%d\n",
                   pstDevRes->u8DevId, u32PipeId, u32PortIndex, ePipeType, stMhalFrameInfo.u64DoneBase, stMhalFrameInfo.u64CurrentWrite,
                   stMhalFrameInfo.u8ValidCnt, stMhalFrameInfo.u8WdmaInactive, stMhalFrameInfo.u64Pts,
                   CamOsAtomicRead(&pstDevPortRes->stAtomTask));

    if (ePipeType == E_MI_VIF_IMPL_PIPETYPE_MAIN)
    {
        memcpy(&pstDevPortRes->stMhalFrameInfoSave, &stMhalFrameInfo, sizeof(MHal_VIF_FrameInfo_t));
    }

    if (MI_VIF_PLATFORM_WdmaDoneAll(&stMhalFrameInfo) == TRUE)
    {
        bRet = _MI_VIF_PASS_AllBufferDone(pstDevRes, u32PipeId, u32PortIndex, phySysTaskAddr, ePipeType);
    }
    else if (MI_VIF_PLATFORM_WdmaInactive(&stMhalFrameInfo) == FALSE)
    {
        bRet = _MI_VIF_PASS_FindDoneBuffer(pstDevRes, u32PipeId, u32PortIndex, phySysTaskAddr, ePipeType, &stMhalFrameInfo);
    }

EXIT:
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 1018, "DevId%d, Pipe%d, port%d, phySysTaskAddr:0x%llx, ret:%s\n",
                   pstDevRes->u8DevId, u32PipeId, u32PortIndex, *phySysTaskAddr, (bRet == TRUE) ? "done" : "not done");
    return bRet;
}

static inline MI_U32 _MI_VIF_PASS_GetFrameDoneCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_GROUP            groupId         = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup   = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes     = &g_pstVifModRes->stGroupRes[groupId];
    MI_U32                  u32PortIndex    = 0;
    MI_U32                  u32FrameDoneCnt = 0;
    MI_U8                   u8BufferID      = 0;

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_U8                   u8PipeCheckCnt = (pstSubGroupRes->stGroupAttr.eHDRType == E_MI_VIF_HDR_TYPE_OFF) ? 1 : 2;
        MI_U8                   u8PipeDoneCnt  = 0;

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_PHY phySysTaskAddr = 0;

            u8PipeDoneCnt = 0;
            if (!pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
            {
                continue;
            }

            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE
                || pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
            {
                _MI_VIF_PASS_GetSysTaskAddr(pstSubDevRes, u32PortIndex, u8BufferID, pstOutputTask, &phySysTaskAddr,
                                            E_MI_VIF_IMPL_PIPETYPE_MAIN);
                if (_MI_VIF_PASS_CheckBufferDone(pstSubDevRes, u32PortIndex, &phySysTaskAddr, E_MI_VIF_IMPL_PIPETYPE_MAIN) == TRUE)
                {
                    u8PipeDoneCnt++;
                }

                if (pstSubGroupRes->stGroupAttr.eHDRType != E_MI_VIF_HDR_TYPE_OFF)
                {
                    _MI_VIF_PASS_GetSysTaskAddr(pstSubDevRes, u32PortIndex, u8BufferID, pstOutputTask, &phySysTaskAddr,
                                                E_MI_VIF_IMPL_PIPETYPE_HDR);
                    if (_MI_VIF_PASS_CheckBufferDone(pstSubDevRes, u32PortIndex, &phySysTaskAddr, E_MI_VIF_IMPL_PIPETYPE_HDR) == TRUE)
                    {
                        u8PipeDoneCnt++;
                    }
                }

                if (u8PipeDoneCnt == u8PipeCheckCnt)
                {
                    u32FrameDoneCnt++;
                }
            }
        }
        u8BufferID++;
    }

    return u32FrameDoneCnt;
}

static inline MI_U32 _MI_VIF_PASS_GetWaitFrameDoneCnt(mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32PortIndex              = 0;
    MI_U32 u32WaitFrameDoneCntPerTask = 0;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] && !pstOutputTask->bRewindOutputPortBuf[u32PortIndex])
        {
            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                u32WaitFrameDoneCntPerTask += pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.u8SubPlaneNum;
            }
            else if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_FRAME
                     && pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
            {
                u32WaitFrameDoneCntPerTask++;
            }
        }
    }

    return u32WaitFrameDoneCntPerTask;
}

static inline MI_BOOL _MI_VIF_PASS_FirstNodeHappenWdmaEvent(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_PORT u32PortIndex, MI_PHY *phySysTaskAddr)
{
    MI_VIF_IMPL_PortRes_t    *pstDevPortRes     = &pstDevRes->stPortRes[u32PortIndex];
    MI_VIF_IMPL_BufferInfo_t *pstVifFirstBuffer = NULL;
    MI_BOOL                   bDrop             = FALSE;
    MI_U8                     u8Index           = 0;

    pstVifFirstBuffer = CAM_OS_LIST_ENTRY(pstDevPortRes->stBufferListHead.pNext, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
    for (u8Index = 0; u8Index < MI_VIF_FIFO_SIZE; u8Index++)
    {
        if (pstDevPortRes->stDropFrameInfo[u8Index].bStatus == TRUE
            && pstDevPortRes->stDropFrameInfo[u8Index].phyAddr == pstVifFirstBuffer->phyAddr[0] && pstVifFirstBuffer->bFramedone == TRUE)
        {
            pstDevPortRes->stDropFrameInfo[u8Index].bStatus = FALSE;
            pstDevPortRes->stDropFrameInfo[u8Index].phyAddr = 0;
            if (pstVifFirstBuffer->phyAddr[0] == *phySysTaskAddr)
            {
                bDrop = TRUE;
            }
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 1137,
                           "DevId%d, port%d, First node happen dv/os, phyaddr:0x%llx, bSkipFrame:%d, drop\n", pstDevRes->u8DevId,
                           u32PortIndex, pstVifFirstBuffer->phyAddr[0], pstVifFirstBuffer->bSkipFrame);
            CAM_OS_LIST_DEL(&pstVifFirstBuffer->stBufferListNode);
            CamOsMemCacheFree(&pstDevRes->stDevCachePool, pstVifFirstBuffer);
            break;
        }
    }

    return bDrop;
}

static inline MI_BOOL _MI_VIF_PASS_NodeNeedDrop(struct CamOsListHead_t *node, MI_VIF_IMPL_PortRes_t *pstDevPortRes, MI_PHY *phySysTaskAddr)
{
    MI_BOOL                   bDrop                = FALSE;
    MI_U8                     u8Index              = 0;
    MI_PHY                    phyDropAddr          = 0;
    MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo     = NULL;
    MI_VIF_IMPL_BufferInfo_t *pstNextVifBufferInfo = NULL;

    pstVifBufferInfo = CAM_OS_LIST_ENTRY(node, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
    if (node->pNext != &pstDevPortRes->stBufferListHead)
    {
        pstNextVifBufferInfo = CAM_OS_LIST_ENTRY(node->pNext, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);
        for (u8Index = 0; u8Index < MI_VIF_FIFO_SIZE; u8Index++)
        {
            phyDropAddr = pstDevPortRes->stDropFrameInfo[u8Index].phyAddr;
            if (pstDevPortRes->stDropFrameInfo[u8Index].bStatus == TRUE && phyDropAddr == pstNextVifBufferInfo->phyAddr[0])
            {
                if (pstVifBufferInfo->phyAddr[0] == *phySysTaskAddr)
                {
                    bDrop = TRUE;
                }
                pstDevPortRes->stDropFrameInfo[u8Index].bStatus = FALSE;
                pstDevPortRes->stDropFrameInfo[u8Index].phyAddr = 0;
                break;
            }
        }
    }

    return bDrop;
}

static inline MI_BOOL _MI_VIF_PASS_DequeVifFramebuffer(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_GROUP                 groupId          = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV                   devIdPerGroup    = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t      *pstGroupRes      = &g_pstVifModRes->stGroupRes[groupId];
    MI_U32                       u32PortIndex     = 0;
    MI_U8                        u8BufferID       = 0;
    MI_BOOL                      bNeedDrop        = FALSE;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = g_pstVifModRes->pstModuleCtlAttr;

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_VIF_IMPL_PortRes_t  *pstSubDevPortRes = &pstSubDevRes->stPortRes[u32PortIndex];
            MI_PHY                  phySysTaskAddr   = 0;
            struct CamOsListHead_t *pos              = NULL;
            struct CamOsListHead_t *n                = NULL;

            if (!pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
            {
                continue;
            }

            _MI_VIF_PASS_GetSysTaskAddr(pstSubDevRes, u32PortIndex, u8BufferID, pstOutputTask, &phySysTaskAddr, E_MI_VIF_IMPL_PIPETYPE_MAIN);
            if (pstModuleCtlAttr->bUseCurrentWrite == TRUE
                && _MI_VIF_PASS_FirstNodeHappenWdmaEvent(pstSubDevRes, u32PortIndex, &phySysTaskAddr) == TRUE)
            {
                bNeedDrop = TRUE;
                u8BufferID++;
                continue;
            }

            CAM_OS_LIST_FOR_EACH_SAFE_INVERSE(pos, n, &pstSubDevPortRes->stBufferListHead)
            {
                MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);

                if (pstVifBufferInfo->bFramedone == TRUE)
                {
                    bNeedDrop = _MI_VIF_PASS_NodeNeedDrop(pos, pstSubDevPortRes, &phySysTaskAddr);
                    if (pstSubDevPortRes->bEnable == FALSE || pstVifBufferInfo->bFifoFulldrop == TRUE)
                    {
                        bNeedDrop = TRUE;
                    }
                    MI_VIF_DEV_DBG(pstSubDevRes->u8DevId, MI_VIF_DBG_BUFFER, 1251,
                                   "DevId%d, port%d, phyaddr:0x%llx, bSkipFrame:%d, Fifofulldrop:%d, bNeeddrop:%d\n", pstSubDevRes->u8DevId,
                                   u32PortIndex, pstVifBufferInfo->phyAddr[0], pstVifBufferInfo->bSkipFrame,
                                   pstVifBufferInfo->bFifoFulldrop, bNeedDrop);
                    CAM_OS_LIST_DEL(&pstVifBufferInfo->stBufferListNode);
                    CamOsMemCacheFree(&pstSubDevRes->stDevCachePool, pstVifBufferInfo);
                }
            }
        }
        u8BufferID++;
    }

    return bNeedDrop;
}

static inline MI_BOOL _IsGreater(MI_U32 u32FirstNumber, MI_U32 u32SecondNumber)
{
    return ((u32FirstNumber > u32SecondNumber) && (u32FirstNumber - u32SecondNumber <= 0x7fffffff))
           || ((u32FirstNumber < u32SecondNumber) && (u32FirstNumber - u32SecondNumber < 0x80000000));
}

static inline MI_BOOL _MI_VIF_PASS_IsRealtimeModeDone(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                      mi_sys_TaskStatus_e *peStatus)
{
    MI_VIF_GROUP            groupId           = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes       = &g_pstVifModRes->stGroupRes[groupId];
    MI_BOOL                 bRealtimeModeDone = FALSE;

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        if (_IsGreater(pstDevRes->u32FramestartNum, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData))
        {
            *peStatus         = E_MI_SYS_TASK_DONE;
            bRealtimeModeDone = TRUE;
        }
        else
        {
            *peStatus         = E_MI_SYS_TASK_RUNING;
            bRealtimeModeDone = FALSE;
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1291, "privdata %d,  Framestart %d \n",
                           (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDevRes->u32FramestartNum);
        }
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 1298, "check realtime dev %d, ret %d, privdata/Framestart(%d,%d)\n",
                   pstDevRes->u8DevId, *peStatus, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDevRes->u32FramestartNum);

    return bRealtimeModeDone;
}

static inline MI_BOOL _MI_VIF_PASS_IsFrameModeDone(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                   mi_sys_TaskStatus_e *peStatus)
{
    MI_U32  u32WaitFrameDoneCntPerTask = 0, u32FrameDoneCnt = 0;
    MI_BOOL bNeedDrop      = FALSE;
    MI_BOOL bFrameModeDone = FALSE;

    u32WaitFrameDoneCntPerTask = _MI_VIF_PASS_GetWaitFrameDoneCnt(pstOutputTask);
    u32FrameDoneCnt            = _MI_VIF_PASS_GetFrameDoneCnt(pstDevRes, pstOutputTask);
    if (u32FrameDoneCnt == u32WaitFrameDoneCntPerTask)
    {
        bNeedDrop = _MI_VIF_PASS_DequeVifFramebuffer(pstDevRes, pstOutputTask);
        if (pstDevRes->bEnable && !bNeedDrop)
        {
            *peStatus      = E_MI_SYS_TASK_DONE;
            bFrameModeDone = TRUE;
        }
        else
        {
            *peStatus = E_MI_SYS_TASK_DROP;
        }
    }
    else
    {
        *peStatus = E_MI_SYS_TASK_RUNING;
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 1339, "check framemode dev %d, ret %d, wait/framedone cnt(%d,%d)\n",
                   pstDevRes->u8DevId, *peStatus, u32WaitFrameDoneCntPerTask, u32FrameDoneCnt);

    return bFrameModeDone;
}

static inline void _MI_VIF_PASS_SetPts(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_GROUP            groupId       = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_U32                  u32PortIndex  = 0;

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_VIF_IMPL_PortRes_t *pstSubPortRes        = &pstSubDevRes->stPortRes[u32PortIndex];
            MHal_VIF_FrameInfo_t  *pstMhalFrameInfoSave = &pstSubPortRes->stMhalFrameInfoSave;

            if (!pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
            {
                continue;
            }

            if (pstSubPortRes->u8FindBufInListDepth > 1)
            {
                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts =
                    pstSubPortRes->stPortDbgInfo.u64LastPts
                    + (pstMhalFrameInfoSave->u64Pts - pstSubPortRes->stPortDbgInfo.u64LastPts) / pstSubPortRes->u8FindBufInListDepth;
            }
            else
            {
                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts = pstMhalFrameInfoSave->u64Pts;
            }
        }
    }
}

static inline void _MI_VIF_PASS_SetOutPutPortSideBandMsg(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_GROUP            groupId       = pstDevRes->u8DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = pstDevRes->u8DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_U32                  u32PortIndex  = 0;
    MI_U8                   u8BufferID    = 0;

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];

        for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
        {
            MI_VIF_IMPL_PortRes_t *pstMainDevPortRes    = &pstDevRes->stPortRes[u32PortIndex];
            MI_VIF_IMPL_PortRes_t *pstSubDevPortRes     = &pstSubDevRes->stPortRes[u32PortIndex];
            MHal_VIF_FrameInfo_t  *pstMhalFrameInfoSave = &pstSubDevPortRes->stMhalFrameInfoSave;

            if (!pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
            {
                continue;
            }

            pstSubDevPortRes->u64MetaInfo = pstMhalFrameInfoSave->u64MetaData;
            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.eFieldType = pstSubDevRes->stDevAttr.eField;
            }

            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameDataMultiPlane.stSubPlanes[u8BufferID].u64FrameId =
                    pstMhalFrameInfoSave->u64MetaData;
            }
            else
            {
                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64SidebandMsg = pstMainDevPortRes->u64MetaInfo;
                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64SidebandMsg |= (MI_U64)1 << 60;
            }
        }
        u8BufferID++;
    }
}

MI_S32 MI_VIF_PASS_Lock(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    pstDevInfo->stDevMutexInfo[0].s8DownFunction = pstDevInfo->stDevMutexInfo[1].s8DownFunction;
    pstDevInfo->stDevMutexInfo[0].u32DownLine    = pstDevInfo->stDevMutexInfo[1].u32DownLine;
    pstDevInfo->stDevMutexInfo[0].u64DownTime    = pstDevInfo->stDevMutexInfo[1].u64DownTime;
    pstDevInfo->stDevMutexInfo[1].s8DownFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32DownLine    = 1447;
    MI_VIF_GET_TIME_US(pstDevInfo->stDevMutexInfo[1].u64DownTime);

    CamOsRwsemDownRead(&pstDevInfo->stDevMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_UnLock(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    pstDevInfo->stDevMutexInfo[0].s8UpFunction = pstDevInfo->stDevMutexInfo[1].s8UpFunction;
    pstDevInfo->stDevMutexInfo[0].u32UpLine    = pstDevInfo->stDevMutexInfo[1].u32UpLine;
    pstDevInfo->stDevMutexInfo[0].u64UpTime    = pstDevInfo->stDevMutexInfo[1].u64UpTime;
    pstDevInfo->stDevMutexInfo[1].s8UpFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32UpLine    = 1460;
    MI_VIF_GET_TIME_US(pstDevInfo->stDevMutexInfo[1].u64UpTime);

    CamOsRwsemUpRead(&pstDevInfo->stDevMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig,
                                                     MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_S32                ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;
    MI_VIF_IMPL_DevRes_t *pstDevRes                      = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_BOOL               bNeedAllocBuf                  = FALSE;

    MI_VIF_CHECK_POINTER(1475, pstDevRes);
    MI_VIF_CHECK_POINTER(1476, pstOutBufConfig);

    pstDevRes->u32AsyncOutPutTaskCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1483, "flow dev %d, pollingcnt %d \n", pstDevRes->u8DevId,
                   pstDevRes->u32AsyncOutPutTaskCnt);

    if (!pstDevRes->bEnable || pstOutBufConfig->u32ChnId != 0)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1488, "dev %d, dev enable %d, chnid %d\n", pstDevRes->u8DevId, pstDevRes->bEnable,
                       pstOutBufConfig->u32ChnId);
        return ePollingAsyncOutputTaskkStatus;
    }

    MI_VIF_PASS_Lock(pstDevRes);
    bNeedAllocBuf = _MI_VIF_PASS_NeedAllocBuf(pstOutBufConfig, pstDevRes);
    _MI_VIF_PASS_CopySaveUserConfig(pstDevRes);
    _MI_VIF_PASS_OutputBufferConfig(pstOutBufConfig, pstDevRes);

    if (pstDevRes->u32AsyncLastIsrNum < pstDevRes->u32FramestartNum)
    {
        pstDevRes->u32AsyncLastIsrNum++;
    }

    if (bNeedAllocBuf)
    {
        MI_BOOL bOverCnt = FALSE;

        _MI_VIF_PASS_AdjustFuncRewindStatus(&pstDevRes->u32RewindCnt, &bOverCnt);
        if (bOverCnt)
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1532, "Dev %d, force sleep \n", pstDevRes->u8DevId);
            ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;
        }
        else
        {
            ePollingAsyncOutputTaskkStatus = MI_SUCCESS;
        }
    }
    else
    {
        pstDevRes->u32RewindCnt        = 0;
        ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;
    }

    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1542, "flow dev %d, ret %d, bNeedAlloc(%d,%d)\n", pstDevRes->u8DevId,
                   ePollingAsyncOutputTaskkStatus, pstOutBufConfig->bNeedAllocOutputBuf[0], pstOutBufConfig->bNeedAllocOutputBuf[1]);

    return ePollingAsyncOutputTaskkStatus;
}

mi_sys_TaskPrepareRes_e MI_VIF_PASS_OnPrepareAsyncOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                                     mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskPrepareRes_e ePrepareOutputTaskMetaInfoStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_VIF_IMPL_DevRes_t   *pstDevRes                        = (MI_VIF_IMPL_DevRes_t *)pUsrData;

    MI_VIF_CHECK_POINTER(1556, pstDevRes);
    MI_VIF_CHECK_POINTER(1557, pstOutputTask);

    pstDevRes->u32MetaInfoCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1563, "flow dev %d, OutputTaskMetaInfocnt %d \n", pstDevRes->u8DevId,
                   pstDevRes->u32MetaInfoCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    MI_VIF_TRANS_SysOutputTaskToCommonBufferInfo(pstOutputTask, pstDevRes);
    if (MI_VIF_CHECK_OutputBuffInfo(pstOutputTask, pstDevRes) != MI_SUCCESS)
    {
        ePrepareOutputTaskMetaInfoStatus = E_MI_SYS_TASK_PREPARE_DROP;
    }
    MI_VIF_DEBUG_PrepareOutTaskMetaInfo(pstDevRes, ePrepareOutputTaskMetaInfoStatus);
    MI_VIF_PASS_UnLock(pstDevRes);

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1582, "flow dev %d, ret %d\n", pstDevRes->u8DevId, ePrepareOutputTaskMetaInfoStatus);

    return ePrepareOutputTaskMetaInfoStatus;
}

mi_sys_TaskStatus_e MI_VIF_PASS_EnqueueOutputTaskDev(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                     void *pUsrData)
{
    mi_sys_TaskStatus_e   eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    MI_VIF_IMPL_DevRes_t *pstDevRes                = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_U32                u32PortIndex             = 0;
    MI_BOOL               bHasBuff                 = FALSE;
    MI_BOOL               bAllFrameRateCtl         = TRUE;
    MI_S32                s32Ret                   = MI_SUCCESS;

    MI_VIF_CHECK_POINTER(1598, pstDevRes);

    pstDevRes->u32EnqueCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1604, "flow dev %d, enquecnt %d \n", pstDevRes->u8DevId, pstDevRes->u32EnqueCnt);

    if (!pstOutputTask)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1609, "dev %d, output task null \n", pstDevRes->u8DevId);
        return E_MI_SYS_TASK_RETRY_LATER;
    }

    pstDevRes->u32AsyncLastIsrNum = pstDevRes->u32FramestartNum;
    MI_VIF_PASS_Lock(pstDevRes);
    if (MI_VIF_CHECK_EnqueueInfo(pstDevRes) != MI_SUCCESS)
    {
        goto RETRY;
    }

    bHasBuff = _MI_VIF_PASS_HaveOutputBuffer(pstDevRes, pstOutputTask, &bAllFrameRateCtl);
    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32PortIndex];

        if (pstPortRes->stBindSetting.u32BindMode != 0)
        {
            pstPortRes->bFrc = pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex];
        }
    }

    if (MI_VIF_DRVCFG_PipeCfg(pstDevRes->u8DevId, TRUE) != MI_SUCCESS)
    {
        DBG_ERR(1627, "Dev %d,pipe cfg fail, retry later \n", pstDevRes->u8DevId);
        goto RETRY;
    }

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        if (MI_VIF_IMPL_RegisterWdmaEventCallback(pstDevRes->u8DevId, u32PortIndex) != MI_SUCCESS)
        {
            DBG_ERR(1636, "Dev %d, Port %d, registerWdmaEventcallback fail, retry later \n", pstDevRes->u8DevId, u32PortIndex);
            goto RETRY;
        }
    }

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        if (MI_VIF_DRVCFG_PortCfg(pstDevRes->u8DevId, u32PortIndex, TRUE) != MI_SUCCESS)
        {
            DBG_ERR(1652, "Dev %d, Port %d, port cfg fail, retry later \n", pstDevRes->u8DevId, u32PortIndex);
            goto RETRY;
        }
    }

    if (!MI_VIF_CHECK_CanUnmask(pstDevRes, pstOutputTask))
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1669, "dev %d isp has not enqueue\n", pstDevRes->u8DevId);
        goto RETRY;
    }

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        s32Ret = _MI_VIF_PASS_QueueFrameBuffer(pstDevRes->u8DevId, pstOutputTask, u32PortIndex);
        if (s32Ret == MI_ERR_VIF_BUF_FULL)
        {
            goto RETRY;
        }
        else if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1688, "Dev %d, Port %d, QueueFrmaeBuffer fail, retry later \n", pstDevRes->u8DevId, u32PortIndex);
            goto RETRY;
        }

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            CamOsAtomicIncReturn(&pstDevRes->stPortRes[u32PortIndex].stAtomTask);
        }
    }

    MI_VIF_DRVCFG_InputMask(pstDevRes->u8DevId, FALSE);

    if (bHasBuff)
    {
        pstDevRes->u32RewindCnt  = 0;
        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        MI_BOOL bOverCnt = FALSE;

        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1722, "dev %d getbuff allbuffer fail \n", pstDevRes->u8DevId);
        if (bAllFrameRateCtl)
        {
            goto RETRY;
        }
        _MI_VIF_PASS_AdjustFuncRewindStatus(&pstDevRes->u32RewindCnt, &bOverCnt);
        if (bOverCnt)
        {
            DBG_WRN(1738, "Dev %d, force sleep \n", pstDevRes->u8DevId);
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        }
        else
        {
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
        }
    }

    if (eEnqueueOutputTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        pstDevRes->u32EnqRunCnt++;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->u32EnqRunCnt;
    }
    goto EXIT;

RETRY:
    pstDevRes->u32RewindCnt  = 0;
    eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;

EXIT:
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1754, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eEnqueueOutputTaskStatus);

    return eEnqueueOutputTaskStatus;
}

inline MI_S32 MI_VIF_PASS_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_S32                s32Ret    = MI_SUCCESS;

    MI_VIF_CHECK_POINTER(1768, pstDevRes);

    pstDevRes->u32BarrierCnt++;
    MI_VIF_PASS_Lock(pstDevRes);
    if (!pstDevRes->bEnable)
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    MI_VIF_PASS_UnLock(pstDevRes);

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1783, "flow dev %d, barrierCnt %d ret %d \n", pstDevRes->u8DevId,
                   pstDevRes->u32BarrierCnt, s32Ret);

    return s32Ret;
}

mi_sys_TaskStatus_e MI_VIF_PASS_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                         MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes          = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    mi_sys_TaskStatus_e   eStatus            = E_MI_SYS_TASK_RUNING;
    MI_BOOL               bPortHaveFrameMode = FALSE;
    MI_BOOL               bFinishReset       = FALSE;

    pstDevRes->u32CheckCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1803, "flow dev %d, checkcnt %d \n", pstDevRes->u8DevId, pstDevRes->u32CheckCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    if (MI_VIF_DRVCFG_FifoFullReset(pstDevRes, pstOutputTask, &bFinishReset) != MI_SUCCESS)
    {
        DBG_WRN(1809, "Dev%d fifo full reset wrong\n", pstDevRes->u8DevId);
    }

    if (bFinishReset == TRUE)
    {
        eStatus = E_MI_SYS_TASK_RUNING;
        goto EXIT;
    }

    bPortHaveFrameMode = MI_VIF_CHECK_IsFrameMode(pstOutputTask);
    if (!bPortHaveFrameMode)
    {
        _MI_VIF_PASS_IsRealtimeModeDone(pstDevRes, pstOutputTask, &eStatus);
    }
    else
    {
        _MI_VIF_PASS_IsFrameModeDone(pstDevRes, pstOutputTask, &eStatus);
        if (eStatus == E_MI_SYS_TASK_DONE)
        {
            _MI_VIF_PASS_SetPts(pstDevRes, pstOutputTask);
            _MI_VIF_PASS_SetOutPutPortSideBandMsg(pstDevRes, pstOutputTask);
        }
    }

EXIT:
    MI_VIF_DEBUG_CheckOutputTaskStatusDev(pstDevRes, pstOutputTask, bPortHaveFrameMode, eStatus);
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1842, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eStatus);

    return eStatus;
}

mi_sys_TaskStatus_e MI_VIF_PASS_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                     void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t  *pstDevRes                = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_U32                 u32PortIndex             = 0;
    MI_VIF_IMPL_PortRes_t *pPortCtx                 = NULL;
    mi_sys_TaskStatus_e    eDequeueOutputTaskStatus = E_MI_SYS_TASK_DONE;
    MI_U64                 u64VifEndTime            = 0;

    pstDevRes->u32DequeCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1859, "flow dev %d, dequecnt %d \n", pstDevRes->u8DevId, pstDevRes->u32DequeCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    for (u32PortIndex = 0; u32PortIndex < MI_VIF_MAX_PORT_NUM; u32PortIndex++)
    {
        pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            if (CamOsAtomicRead(&pPortCtx->stAtomTask) <= 0)
            {
                DBG_WRN(1870, "dev%d port%d atom<=0 \n", pstDevRes->u8DevId, u32PortIndex);
                eDequeueOutputTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
            CamOsAtomicDecReturn(&pPortCtx->stAtomTask);
        }
    }

    MI_VIF_GET_TIME_US(u64VifEndTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_LATENCY, 1883, "vif dev%d, dequeue time %llu, phyaddr %llu\n", pstDevRes->u8DevId,
                   u64VifEndTime, pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0]);

EXIT:
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1889, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eDequeueOutputTaskStatus);

    return eDequeueOutputTaskStatus;
}

inline MI_S32 MI_VIF_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                        mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                        void *pUsrData)
{
    MI_VIF_BUGON(1901, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnCurOutputPort->u32PortId == 0
        && (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_ISP || pstChnPeerInputPort->eModId == E_MI_MODULE_ID_SCL))
    {
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                   mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_VIF_GROUP            groupId       = pstChnCurOutputPort->u32DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = pstChnCurOutputPort->u32DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = &pstGroupRes->stDevRes[devIdPerGroup];
    MI_VIF_IMPL_PortRes_t  *pstPortRes    = &pstDevRes->stPortRes[pstChnCurOutputPort->u32PortId];
    MI_SYS_PixelFormat_e    eOutputPixel  = pstPortRes->stOrgOutputPortAttr.ePixFormat;

    DBG_ENTER(1947, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), bindtype %d \n", pstChnCurOutputPort->eModId,
              pstChnCurOutputPort->u32DevId, pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PassId, pstChnCurOutputPort->u32PortId,
              pstChnPeerInputPort->eModId, pstChnPeerInputPort->u32DevId, pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PassId,
              pstChnPeerInputPort->u32PortId, pstBindSetting->u32BindMode);

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstChnCurOutputPort->u32PortId == 0 && pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstPortRes->u16InitAtom = 0;
        if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_ISP)
        {
            if (pstDevRes->u8CoreId == 0)
            {
                if (MI_VIF_PLATFORM_SupportPipeRealtime(0, eOutputPixel) == TRUE)
                {
                    pstDevRes->u8NeedUsePipeId               = 0;
                    g_pstVifModRes->stPipeAttr[0].u8VifDevId = pstChnCurOutputPort->u32DevId;
                }
                else
                {
                    DBG_ERR(1976, "pipe %d pixel %d not support realtime bind isp\n");
                }
            }
        }
        else if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_SCL)
        {
            if (pstDevRes->u8CoreId == 0)
            {
                if (MI_VIF_PLATFORM_SupportPipeRealtime(2, eOutputPixel) == TRUE)
                {
                    pstDevRes->u8NeedUsePipeId               = 2;
                    g_pstVifModRes->stPipeAttr[2].u8VifDevId = pstChnCurOutputPort->u32DevId;
                }
                else
                {
                    DBG_ERR(2003, "pipe %d pixel %d not support realtime bind scl\n");
                }
            }
        }
        else
        {
            DBG_ERR(2021, "realtime bind vpe, only support bind vpe input port 0/2 \n");
        }
    }

    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t  *pstSubPortRes  = &pstSubDevRes->stPortRes[pstChnCurOutputPort->u32PortId];

        memcpy(&pstSubPortRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
        memcpy(&pstSubPortRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
    }

    g_u8DualSnrMap |= 1 << pstDevRes->u8DevId;
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VIF_GROUP            groupId       = pstChnCurOutputPort->u32DevId / MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_DEV              devIdPerGroup = pstChnCurOutputPort->u32DevId % MI_VIF_MAX_DEV_PER_GROUP;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = &g_pstVifModRes->stGroupRes[groupId];
    MI_VIF_IMPL_DevRes_t   *pstDevRes     = &pstGroupRes->stDevRes[devIdPerGroup];

    DBG_ENTER(2054, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), unbind\n", pstChnCurOutputPort->eModId, pstChnCurOutputPort->u32DevId,
              pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PassId, pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId,
              pstChnPeerInputPort->u32DevId, pstChnPeerInputPort->u32ChnId, pstChnPeerInputPort->u32PassId, pstChnPeerInputPort->u32PortId);

    MI_VIF_IMPL_LockDev(pstDevRes);
    MI_VIF_FOR_EACH_STITCH_GROUP(groupId, pstGroupRes)
    {
        MI_VIF_IMPL_GroupRes_t *pstSubGroupRes = &g_pstVifModRes->stGroupRes[groupId];
        MI_VIF_IMPL_DevRes_t   *pstSubDevRes   = &pstSubGroupRes->stDevRes[devIdPerGroup];
        MI_VIF_IMPL_PortRes_t  *pstSubPortRes  = &pstSubDevRes->stPortRes[pstChnCurOutputPort->u32PortId];

        memset(&pstSubPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
        memset(&pstSubPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
        pstSubPortRes->stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        pstSubPortRes->stBindModeInfo.eModId     = E_MI_MODULE_ID_MAX;
    }

    g_u8DualSnrMap &= ~(1 << pstDevRes->u8DevId);
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return MI_SUCCESS;
}

#endif
