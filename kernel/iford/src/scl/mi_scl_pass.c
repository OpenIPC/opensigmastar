
#define MI_SCL_PASS_DMA_ADDR_ALIGN         16
#ifdef MI_SCL_IMPL_C

#define MI_SCL_GET_FIELD_VALUE(value, startbit, bitcnt) (((value) >> (startbit)) & ((1ULL << (bitcnt)) - 1))
#define MI_SCL_SIDEBAND_MSG_TYPE(u64Msg)                ((u64Msg) >> 60)
#define MI_SCL_SIDEBAND_MSG_ACKED                       (1ULL << 59)
#define MI_SCL_SIDEBAND_MSG_TYPE_PREFER_CROP_RECT       1
#define MI_SCL_SIDEBAND_MSG_TYPE_PREFER_ALIGN           3
#define MI_SCL_SIDEBAND_MSG_ENQUEUE(bEnqueue)           ((4ULL << 60) | (bEnqueue))
#define MI_SCL_SIDEBAND_MSG_ROOT_FRAME(bFrame)          ((5ULL << 60) | (bFrame))

#define MI_SCL_PASS_GET_CHNRES(DevId, ChnId) (g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId])
#define MI_SCL_PASS_TIME_US(stTime)          ((MI_U64)(stTime).nSec * 1000000 + (stTime).nNanoSec / 1000)

#define MI_SCL_PASS_LEVEL_LOG(eLevel, line, fmt, args...)                                 \
    do                                                                                    \
    {                                                                                     \
        if ((eLevel) == MI_DBG_ERR)                                                       \
        {                                                                                 \
            MI_PRINT(MI_DBG_KMSG, MI_DBG_KMSG, "\001" "7", "\x1b[1;37m", line, fmt, ##args); \
        }                                                                                 \
        else if ((eLevel) == MI_DBG_KMSG)                                                 \
        {                                                                                 \
            MI_PRINT(MI_DBG_KMSG, MI_DBG_KMSG, "\001" "7", "\x1b[1;37m", line, fmt, ##args); \
        }                                                                                 \
    } while (0)

#define MI_SCL_PASS_SRC_IS_FRAME_MODE(eSrc)                                                                  \
    ((eSrc) == E_MI_SCL_SRC_FROM_RDMA0 || (eSrc) == E_MI_SCL_SRC_FROM_RDMA1 || (eSrc) == E_MI_SCL_SRC_FROM_RDMA2 \
     || (eSrc) == E_MI_SCL_SRC_FROM_RDMA_ROT || (eSrc) == E_MI_SCL_SRC_FROM_RDMA_MAP)

MI_SCL_IMPL_DebugfsOps_t *MI_SCL_PASS_GetDebugProcfsOps(void)
{
    return gp_stSclModDbgParams ? gp_stSclModDbgParams->pstSclDebugfsOps : NULL;
}

static MI_S32 _MI_SCL_PASS_ParseInPutPortSideBandMsg(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                                                     MI_SYS_PixelFormat_e eInputPixel)
{
    MI_U64 *pu64SideBandMsg;
    MI_SYS_PixelFormat_e eMsgPixel;
    MI_U8 u8PortId;

    for (u8PortId = 0; u8PortId < MI_SCL_INPUT_PORT_MAX_NUM; u8PortId++)
    {
        if (pstInputTask->pastInputPortBufInfo[u8PortId])
        {
            pu64SideBandMsg = &pstInputTask->pastInputPortBufInfo[u8PortId]->u64SidebandMsg;
            if (MI_SCL_SIDEBAND_MSG_TYPE(*pu64SideBandMsg) == MI_SCL_SIDEBAND_MSG_TYPE_PREFER_CROP_RECT)
            {
                pstChnRes->stChnZoomCropWin.u16X = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 0, 13);
                pstChnRes->stChnZoomCropWin.u16Y = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 13, 12);
                pstChnRes->stChnZoomCropWin.u16Width = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 25, 13);
                pstChnRes->stChnZoomCropWin.u16Height = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 38, 12);
                eMsgPixel = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 50, 8);
                if (eInputPixel != eMsgPixel)
                {
                    DBG_WRN(104, "dev %d ,chn %d, InputPixel[%d] noteq SideBandMsgInputPixel[%d] \n", pstChnRes->devId, pstChnRes->chnId,
                            eInputPixel, eMsgPixel);
                }
                *pu64SideBandMsg = MI_SCL_GET_FIELD_VALUE(*pu64SideBandMsg, 59, 1);
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_ParseOutPutPortSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_DevRes_t *pstDevRes,
                                                      MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_OutputRes_t *pstSclPortRes;
    MI_SYS_FrameBufExtraConfig_t stFrameBufAlignCfg;
    MI_U64 u64SideBandMsg = 0;
    MI_U64 u64SideBandMsgType;
    MI_SCL_PORT portId;
    MI_U8 u8Yuv420Walign;
    MI_U8 u8Yuv420Halign;
    MI_U8 u8Yuv422Walign;
    MI_U8 u8Yuv422Halign;
    MI_U8 u8RamWalign;
    MI_U8 u8RamHalign;
    MI_U8 u8WidthAlign;
    MI_U8 u8HeightAlign;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        pstSclPortRes = &pstChnRes->stOutputPortRes[portId];
        if (pstSclPortRes->bEnable == TRUE)
        {
            g_mi_sys_internal_apis.mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstChnRes->chnId, 0, portId, &u64SideBandMsg);
            u64SideBandMsgType = MI_SCL_SIDEBAND_MSG_TYPE(u64SideBandMsg);
            MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_SIDEBAND, 141, "Dev %d PassPortId %d sidebandmsg %llx, type %llx \n",
                       pstDevRes->devId, portId, u64SideBandMsg, u64SideBandMsgType);
            if (u64SideBandMsgType == MI_SCL_SIDEBAND_MSG_TYPE_PREFER_ALIGN)
            {
                u8WidthAlign = 1;
                u8HeightAlign = 1;
                CamOsMemset(&stFrameBufAlignCfg, 0, sizeof(stFrameBufAlignCfg));
                if (MI_SCL_SIDEBAND_MSG_TYPE(u64SideBandMsg) != MI_SCL_SIDEBAND_MSG_TYPE_PREFER_ALIGN)
                {
                    MI_SYS_Proc_BugOn(152);
                }
                u8Yuv422Walign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 24, 8);
                u8Yuv422Halign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 16, 8);
                u8Yuv420Walign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 8, 8);
                u8Yuv420Halign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 0, 8);
                u8RamWalign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 40, 8);
                u8RamHalign = MI_SCL_GET_FIELD_VALUE(u64SideBandMsg, 32, 8);
                u8Yuv422Walign = u8Yuv422Walign ? u8Yuv422Walign : 1;
                u8Yuv422Halign = u8Yuv422Halign ? u8Yuv422Halign : 1;
                u8Yuv420Walign = u8Yuv420Walign ? u8Yuv420Walign : 1;
                u8Yuv420Halign = u8Yuv420Halign ? u8Yuv420Halign : 1;
                u8RamWalign = u8RamWalign ? u8RamWalign : 1;
                u8RamHalign = u8RamHalign ? u8RamHalign : 1;
                MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_SIDEBAND, 161,
                           "port pixel%d 420W/H align(%dx%d), 422W/H align(%dx%d) RamBufAlign (%dx%d)\n",
                           pstSclPortRes->stOutPutParam.ePixelFormat, u8Yuv420Walign, u8Yuv420Halign, u8Yuv422Walign, u8Yuv422Halign, u8RamWalign,
                           u8RamHalign);
                if (pstSclPortRes->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    u8WidthAlign = u8Yuv420Walign;
                    u8HeightAlign = u8Yuv420Halign;
                }
                else if (pstSclPortRes->stOutPutParam.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                {
                    u8WidthAlign = u8Yuv422Walign;
                    u8HeightAlign = u8Yuv422Halign;
                }
                MI_SCL_CHECK_OutputSizeAlign(pstSclPortRes, u8WidthAlign, u8HeightAlign);
                pstSclPortRes->stOutputSizeBufAlign.u16BufHAlignment = u8RamWalign;
                pstSclPortRes->stOutputSizeBufAlign.u16BufVAlignment = u8RamHalign;
                if (pstOutputTask && pstOutputTask->pastOutputPortBufInfo[portId])
                {
                    pstOutputTask->pastOutputPortBufInfo[portId]->u64SidebandMsg |= MI_SCL_SIDEBAND_MSG_ACKED;
                }
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_CheckWorkingAtomOverRange(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_BOOL bFrameBind = FALSE;
    MI_S32 s32AtomTask;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstChnRes->stOutputPortRes[i].bEnable == TRUE && pstChnRes->stOutputPortRes[i].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            bFrameBind = TRUE;
            break;
        }
    }
    if (bFrameBind == TRUE)
    {
        s32AtomTask = CamOsAtomicRead(&pstChnRes->stAtomTask);
        if (s32AtomTask >= pstDevRes->u8InitAtomValue)
        {
            MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_LOOP, 237, "u32AtomTask = %d, Init %d, rewind\n", s32AtomTask,
                       pstDevRes->u8InitAtomValue);
            return TRUE;
        }
    }

    return FALSE;
}

static MI_S32 _MI_SCL_PASS_NotUserCropConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_WindowRect_t *pstCropWin)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;

    if (HAL_SCL_PLATFORM_SupportRdmaCrop(pstChnRes->eSrcSelect, pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode,
                                         pstChnRes->stInputPortRes[0].stInputBuffInfo.eCompressMode)
            == TRUE
        && !pstChnRes->stInputPortRes[0].bSetInputCrop)
    {
        CamOsMemcpy(&pstChnRes->stInputPortRes[0].stInputRect, pstCropWin, sizeof(MI_SYS_WindowRect_t));
    }
    else if (HAL_SCL_PLATFORM_SupportOutputCrop(pstChnRes->eSrcSelect))
    {
        for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
        {
            if (pstChnRes->stOutputPortRes[i].bEnable == TRUE)
            {
                if (!pstChnRes->stOutputPortRes[i].bUserSetOutPortCrop)
                {
                    CamOsMemcpy(&pstChnRes->stOutputPortRes[i].stOutPutParam.stSCLOutCropRect, pstCropWin, sizeof(MI_SYS_WindowRect_t));
                }
                else
                {
                    DBG_INFO(0x112, "chn %d output port %d, have use by user, cantnot use other crop", pstChnRes->chnId, i);
                    s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                }
            }
        }
    }
    else
    {
        DBG_INFO(0x11b, "Dev%d chn%d Src%d inbindmode%d no support in/out crop\n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect,
                 pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_PASS_StInputRectConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_BOOL MVar1;
    MI_S32 MVar2;
    int iVar4;
    int iVar5;
    int iVar6;
    int iVar7;
    MI_SYS_WindowRect_t *pstCropRect;

    pstCropRect = &pstChnRes->stInputPortRes[0].stInputRect;
    if (pstChnRes->stInputPortRes[0].bSetInputCrop == 1)
    {
        MVar1 = HAL_SCL_PLATFORM_SupportRdmaCrop(pstChnRes->eSrcSelect, (u32)pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode, pstChnRes->stInputPortRes[0].stInputBuffInfo.eCompressMode);
        if (MVar1 == 1)
        {
            CamOsMemcpy(pstCropRect,&pstChnRes->stInputPortRes[0].stOrgInputRect,8);
        }
        else
            DBG_WRN(308, "Dev%d chn%d inbindmode%d compress%d no support incrop\n", pstChnRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect, (u32)pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode);
    }
    else if ((pstChnRes->stChnZoomCropWin.u16Width == 0) || (pstChnRes->stChnZoomCropWin.u16Height == 0))
    {
        *(u16 *)((char *)&iVar4 + 0) = pstChnRes->stInputPortRes[0].stInputBuffInfo.stContentCropRect.u16X;
        *(u16 *)((char *)&iVar4 + 2) = pstChnRes->stInputPortRes[0].stInputBuffInfo.stContentCropRect.u16Y;
        *(u16 *)((char *)&iVar6 + 0) = pstChnRes->stInputPortRes[0].stInputBuffInfo.stBufferRect.u16X;
        *(u16 *)((char *)&iVar6 + 2) = pstChnRes->stInputPortRes[0].stInputBuffInfo.stBufferRect.u16Y;
        if ((iVar4 == iVar6) && (*(u16 *)((char *)&iVar7 + 0) = pstChnRes->stInputPortRes[0].stInputBuffInfo.stContentCropRect.u16Width, *(u16 *)((char *)&iVar7 + 2) = pstChnRes->stInputPortRes[0].stInputBuffInfo.stContentCropRect.u16Height, *(u16 *)((char *)&iVar5 + 0) = pstChnRes->stInputPortRes[0].stInputBuffInfo.stBufferRect.u16Width, *(u16 *)((char *)&iVar5 + 2) = pstChnRes->stInputPortRes[0].stInputBuffInfo.stBufferRect.u16Height, iVar7 == iVar5))
        {
            pstChnRes->stInputPortRes[0].stInputRect.u16X = 0;
            pstChnRes->stInputPortRes[0].stInputRect.u16Y = 0;
            pstChnRes->stInputPortRes[0].stInputRect.u16Width = (u16)iVar7;
            pstChnRes->stInputPortRes[0].stInputRect.u16Height = *(u16 *)((char *)&iVar7 + 2);
        }
        else
        {
            MVar2 = _MI_SCL_PASS_NotUserCropConfig(pstChnRes,&pstChnRes->stInputPortRes[0].stInputBuffInfo.stContentCropRect);
            if (MVar2 != 0)
            {
                DBG_INFO(331, "Dev %d, chn %d, setcontentcrop(%d,%d,%d,%d), bufferrect(%d,%d,%d,%d) no support crop \n", pstChnRes->devId, pstChnRes->chnId, (u32)pstChnRes->stInputPortRes[0].stInputBuffInfo.stContentCropRect.u16X, (u32)pstChnRes->stInputPortRes[0].stInputBuffInfo.stContentCropRect.u16Y, (u32)pstChnRes->stInputPortRes[0].stInputBuffInfo.stContentCropRect. u16Width, (u32)pstChnRes->stInputPortRes[0].stInputBuffInfo.stContentCropRect. u16Height, (u32)pstChnRes->stInputPortRes[0].stInputBuffInfo.stBufferRect.u16X, (u32)pstChnRes->stInputPortRes[0].stInputBuffInfo.stBufferRect.u16Y, (u32)pstChnRes->stInputPortRes[0].stInputBuffInfo.stBufferRect.u16Width, (u32)pstChnRes->stInputPortRes[0].stInputBuffInfo.stBufferRect.u16Height) ;
            }
        }
    }
    else
    {
        MVar2 = _MI_SCL_PASS_NotUserCropConfig(pstChnRes,&pstChnRes->stChnZoomCropWin);
        if (MVar2 != 0)
            DBG_WRN(318, "Dev%d chn%d, zoomcrop(%d,%d,%d,%d) no support\n", pstChnRes->devId, pstChnRes->chnId, (u32)pstChnRes->stChnZoomCropWin.u16X, (u32)pstChnRes->stChnZoomCropWin.u16Y, (u32)pstChnRes->stChnZoomCropWin.u16Width, (u32)pstChnRes->stChnZoomCropWin.u16Height);
    }
    MVar2 = MI_SCL_CHECK_CropValid(pstCropRect,&pstChnRes->stInputPortRes[0].stInputBuffInfo.stBufferRect);
    if (MVar2 != 0)
        DBG_WRN(350, "chn%d incrop win invalid \n", pstChnRes->chnId);
    return 0;
}

static MI_S32 _MI_SCL_PASS_StOutputRectConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SYS_WindowRect_t stSwOutCrop)
{
    MI_U16 MVar1;
    MI_S32 MVar2;
    u32 uVar3;
    MI_SYS_WindowRect_t *pstCropRect;
    int v3;
    MI_SYS_WindowRect_t stSwOutCrop_local;
    MI_U16 u16WAlign;

    *(u32 *)((char *)&stSwOutCrop_local + 4) = *(u32 *)((char *)&stSwOutCrop + 4);
    *(u32 *)&stSwOutCrop_local = *(u32 *)&stSwOutCrop;
    pstCropRect = &pstChnRes->stOutputPortRes[0].stOutPutParam.stSCLOutCropRect;
    v3 = 0;
    u16WAlign = 0;
    do
    {
        if ((s8)pstCropRect[-3].u16X == 1)
        {
            if ((s8)pstCropRect[-1].u16Width == 0)
            {
                if ((stSwOutCrop_local.u16Width != 0) && (stSwOutCrop_local.u16Height != 0))
                    CamOsMemcpy(pstCropRect,&stSwOutCrop_local,8);
            }
            else
            {
                HAL_SCL_PLATFORM_GetHvspInWidthPixelAlign(&u16WAlign);
                MVar1 = u16WAlign;
                pstCropRect->u16X = (pstChnRes->stInputPortRes[0].stOrgInputRect.u16X - pstChnRes->stInputPortRes[0].stInputRect.u16X) + pstCropRect[3].u16X;
                pstCropRect->u16Y = (pstChnRes->stInputPortRes[0].stOrgInputRect.u16Y - pstChnRes->stInputPortRes[0].stInputRect.u16Y) + pstCropRect[3].u16Y;
                uVar3 = ((u32)((u32)pstCropRect->u16Width) / (u32)((u32)u16WAlign));
                pstCropRect->u16Width = (short)uVar3 * MVar1;
            }
            MVar2 = MI_SCL_CHECK_CropValid(pstCropRect,&pstChnRes->stInputPortRes[0].stInputRect);
            if (MVar2 != 0)
                DBG_WRN(400, "chn%d port%d crop invalid \n", pstChnRes->chnId, v3);
        }
        v3 = v3 + 1;
        pstCropRect = pstCropRect + 0x66;
    } while (v3 != 3);
    return 0;
}

static MI_S32 _MI_SCL_PASS_CopySaveUserConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U32 i;

    CamOsMemcpy(&pstChnRes->stInputPortRes[0].stInputRect, &pstChnRes->stInputPortRes[0].stOrgInputRect, sizeof(MI_SYS_WindowRect_t));
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        CamOsMemcpy(&pstChnRes->stOutputPortRes[i].stOutPutParam, &pstChnRes->stOutputPortRes[i].stOrigOutPutParam, sizeof(MI_SCL_OutPortParam_t));
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_FindSclJpegRamMaxSize(MI_SCL_DEV DevId, MI_SCL_PORT PortId)
{
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_U32 u32RamSize;
    MI_U32 ChnId;

    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(DevId) && MI_SCL_CHN_CREATED(DevId, ChnId))
        {
            pstOutputRes = &MI_SCL_PASS_GET_CHNRES(DevId, ChnId)->stOutputPortRes[PortId];
            if (pstOutputRes->bEnable == TRUE
                && MI_SCL_CHECK_IsOutputRealTimeJpeg(pstOutputRes->stBindSetting.u16BindMode, &pstOutputRes->stBindModeInfo))
            {
                u32RamSize = 0;
                MI_SCL_TRANS_GetSclRamSize(pstOutputRes->u16RingLineCnt, pstOutputRes->stOrigOutPutParam.ePixelFormat,
                                           &pstOutputRes->stOrigOutPutParam.stSCLOutputSize, 0, &pstOutputRes->stOutputSizeBufAlign, &u32RamSize);
                if (g_stSclModRes.stDevRes[DevId].u32MaxSclRamSize[pstOutputRes->u8SclId] < u32RamSize)
                {
                    g_stSclModRes.stDevRes[DevId].u32MaxSclRamSize[pstOutputRes->u8SclId] = u32RamSize;
                }
            }
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_UpdataSclJpegRamMaxSize(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    u8 bVar1;
    MI_BOOL MVar2;
    MI_SCL_IMPL_ChnRes_t *pMVar3;
    MI_U32 u32RamSize;

    u32RamSize = 0;
    pMVar3 = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    MVar2 = MI_SCL_CHECK_IsOutputRealTimeJpeg((u32)pMVar3->stOutputPortRes[PortId].stBindSetting.u16BindMode, &pMVar3->stOutputPortRes[PortId].stBindModeInfo);
    if (MVar2 != 0)
    {
        MI_SCL_TRANS_GetSclRamSize(pMVar3->stOutputPortRes[PortId].u16RingLineCnt, pMVar3->stOutputPortRes[PortId].stOutPutParam.ePixelFormat, &pMVar3->stOutputPortRes[PortId].stOutPutParam.stSCLOutputSize,0, &pMVar3->stOutputPortRes[PortId].stOutputSizeBufAlign,&u32RamSize);
        bVar1 = pMVar3->stOutputPortRes[PortId].u8SclId;
        if (g_stSclModRes.stDevRes[DevId].u32MaxSclRamSize[bVar1] < u32RamSize)
            g_stSclModRes.stDevRes[DevId].u32MaxSclRamSize[bVar1] = u32RamSize;
    }
    return 0;
}

static MI_S32 _MI_SCL_PASS_OutPutBufferConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig)
{
    u16 uVar1;
    u16 uVar2;
    u32 uVar4;
    MI_SCL_IMPL_ChnRes_t *pMVar5;
    MI_SCL_PORT PortId;
    MI_BOOL *pMVar6;

    pMVar6 = pstBufConfig->bNeedAllocOutputBuf;
    PortId = 0;
    pMVar5 = pstChnRes;
    do
    {
        if (pMVar5->stOutputPortRes[0].bEnable == 1)
        {
            MI_SCL_PASS_UpdataSclJpegRamMaxSize(pstChnRes->devId,pstChnRes->chnId,PortId);
            uVar4 = *(u32 *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64Pts + 4);
            *(int *)&pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts = (int)pstInputTask->pastInputPortBufInfo[0]->u64Pts;
            *(u32 *)((int)&pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts + 4) = uVar4;
            pstBufConfig->astOutputPortPerfBufConfig[0].bCrcCheck = pMVar5->stOutputPortRes[0].stPortDebugInfo.bCrcCheck;
            *pMVar6 = 1;
            pMVar6[9] = 0;
            if (pMVar5->stOutputPortRes[0].stOutPutParam.eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
            {
                pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FBC;
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = pMVar5->stOutputPortRes[0].stOutPutParam.ePixelFormat;
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = pMVar5->stOutputPortRes[0].stOutPutParam.eCompressMode;
                *(MI_U16 *) &pstBufConfig->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[0]. eCompressMode = pMVar5->stOutputPortRes[0].stOutPutParam.stSCLOutputSize.u16Width;
                *(MI_U16 *) ((int)&pstBufConfig->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[0]. eCompressMode + 2) = pMVar5->stOutputPortRes[0].stOutPutParam.stSCLOutputSize.u16Height;
                uVar1 = *(u16 *) ((int)&pstBufConfig->astOutputPortPerfBufConfig[0].stMultiPlaneCfg. stFrameCfgs[0].eCompressMode + 2);
                uVar2 = (u16) pstBufConfig->astOutputPortPerfBufConfig[0].stMultiPlaneCfg.stFrameCfgs[0]. eCompressMode;
                DBG_INFO(551, "port %d, width %d, height %d, pixel %d , compress %d, crc %d\n", PortId, (u32)(u16)uVar2, (u32)(u16)uVar1, pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode, pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat, (u32)pstBufConfig->astOutputPortPerfBufConfig[0].bCrcCheck);
            }
            else
            {
                pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = pMVar5->stOutputPortRes[0].stOutPutParam.ePixelFormat;
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eCompressMode = pMVar5->stOutputPortRes[0].stOutPutParam.eCompressMode;
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width = pMVar5->stOutputPortRes[0].stOutPutParam.stSCLOutputSize.u16Width;
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height = pMVar5->stOutputPortRes[0].stOutPutParam.stSCLOutputSize.u16Height;
                uVar1 = pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height;
                uVar2 = pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width;
                DBG_INFO(533, "port %d, width %d, height %d, pixel %d , compress %d, crc %d\n", PortId, (u32)(u16)pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width, (u32)(u16)pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height, pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat, pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eCompressMode, (u32)pstBufConfig->astOutputPortPerfBufConfig[0].bCrcCheck);
            }
        }
        PortId = PortId + 1;
        pMVar5 = (MI_SCL_IMPL_ChnRes_t *) (pMVar5->stOutputPortRes[0].stOutputBufferInfo.stPlaneBuffInfo[4].phyAddr + 2);
        pMVar6 = pMVar6 + 1;
        pstBufConfig = (mi_sys_ChnTaskOutBufConfig_t *) (((MI_U8 *)&pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg + 0x108));
    } while (PortId != 3);
    return 0;
}

static MI_S32 _MI_SCL_PASS_OutPutBufferExtConfig(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_DevRes_t *pstDevRes)
{
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_U32 i;

    CamOsMemset(&stBufExtraConf, 0, sizeof(stBufExtraConf));
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstOutputRes = &pstChnRes->stOutputPortRes[i];
        if (pstOutputRes->bEnable == TRUE)
        {
            g_mi_sys_internal_apis.mi_sys_GetOutputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->chnId, 0, i, &stBufExtraConf);
            if (stBufExtraConf.u16BufHAlignment != pstOutputRes->stOutputSizeBufAlign.u16BufHAlignment
                || stBufExtraConf.u16BufVAlignment != pstOutputRes->stOutputSizeBufAlign.u16BufVAlignment
                || stBufExtraConf.u16BufChromaAlignment != pstOutputRes->stOutputSizeBufAlign.u16BufChromaAlignment
                || stBufExtraConf.bClearPadding != pstOutputRes->stOutputSizeBufAlign.bClearPadding)
            {
                stBufExtraConf.u16BufHAlignment = pstOutputRes->stOutputSizeBufAlign.u16BufHAlignment;
                stBufExtraConf.u16BufVAlignment = pstOutputRes->stOutputSizeBufAlign.u16BufVAlignment;
                stBufExtraConf.u16BufChromaAlignment = pstOutputRes->stOutputSizeBufAlign.u16BufChromaAlignment;
                stBufExtraConf.bClearPadding = pstOutputRes->stOutputSizeBufAlign.bClearPadding;
                g_mi_sys_internal_apis.mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->chnId, 0, i, &stBufExtraConf);
                DBG_INFO(0x255, "port %d, outputbuffer align HAlignment %d, VAlignment %d, ChromaAlignment %d, bClearPadding %d\n", i,
                         stBufExtraConf.u16BufHAlignment, stBufExtraConf.u16BufVAlignment, stBufExtraConf.u16BufChromaAlignment,
                         stBufExtraConf.bClearPadding);
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_SetOutputBufferInfoGradient(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_BOOL bUseLastGardient)
{
    __typeof__(((struct MI_SYS_FrameIspInfo_s *)0)->uIspInfo) *paVar1;
    MI_U32 *pMVar2;
    MI_SCL_IMPL_OutputRes_t *pMVar3;
    MI_SYS_BufInfo_t **ppMVar4;
    MI_SYS_BufInfo_t *pMVar5;
    pMVar3 = pstChnRes->stOutputPortRes;
    ppMVar4 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        pMVar5 = *ppMVar4;
        if (pMVar5 != NULL)
        {
            if (pMVar5->eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                pMVar5->stFrameData.stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
                paVar1 = (__typeof__(((struct MI_SYS_FrameIspInfo_s *)0)->uIspInfo) *) &pstChnRes->stOutputPortRes[0].u32LastQpHistogram;
                if (bUseLastGardient != 1)
                    paVar1 = (__typeof__(((struct MI_SYS_FrameIspInfo_s *)0)->uIspInfo) *) &pstChnRes->stOutputPortRes[0].u32QpHistogram;
                pMVar5->stFrameData.stFrameIspInfo.uIspInfo = *paVar1;
            }
            else if (pMVar5->eBufType == E_MI_SYS_BUFDATA_FBC)
            {
                pMVar5->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient = 1;
                pMVar2 = &pstChnRes->stOutputPortRes[0].u32LastQpHistogram;
                if (bUseLastGardient != 1)
                    pMVar2 = &pstChnRes->stOutputPortRes[0].u32QpHistogram;
                pMVar5->stFrameDataMultiPlane.stSubPlanes[1].pVirAddr[1] = (MI_PTR)*pMVar2;
            }
        }
        pstChnRes = (MI_SCL_IMPL_ChnRes_t *) (pstChnRes->stOutputPortRes[0].stOutputBufferInfo.stPlaneBuffInfo[4].phyAddr + 2);
        ppMVar4 = ppMVar4 + 1;
    } while (pstChnRes != (MI_SCL_IMPL_ChnRes_t *)(pMVar3[2].stOutputBufferInfo.stPlaneBuffInfo[4].phyAddr + 2));
    return 0;
}

static MI_S32 _MI_SCL_PASS_NotifyRingHeight(MI_SCL_DEV DevId, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_U16 u16RingLineCnt = 0;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[i];
        if (pstBufInfo && pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && pstBufInfo->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
        {
            pstOutputRes = &MI_SCL_PASS_GET_CHNRES(DevId, pstOutputTask->u16ChnId)->stOutputPortRes[i];
            MI_SCL_DRVCFG_GetRingLineCnt(pstOutputRes->u16RingLineCnt, pstOutputTask->eRam, pstBufInfo->stFrameData.ePixelFormat,
                                         pstBufInfo->stFrameData.u16Height, &u16RingLineCnt);
            pstBufInfo->stFrameData.u16RingBufRealTotalHeight = ALIGN_UP_DIV(u16RingLineCnt, pstOutputRes->stOutputSizeBufAlign.u16BufVAlignment);
            DBG_INFO(0x293, "port %d,scl %d,RingBufHeight %d BufVAlignment %d RingBufRealTotalHeight %d\n", i, pstOutputRes->u8SclId, u16RingLineCnt,
                     pstOutputRes->stOutputSizeBufAlign.u16BufVAlignment, pstBufInfo->stFrameData.u16RingBufRealTotalHeight);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_PASS_CopyInputToOutputBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                       mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            pstOutputTask->pastOutputPortBufInfo[i]->bDrop = pstInputTask->pastInputPortBufInfo[0]->bDrop;
            pstOutputTask->pastOutputPortBufInfo[i]->u64SidebandMsg = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
            MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_SIDEBAND, 689,
                       "Dev %d,chn %d,PortId %d, In/Out sidebandmsg %llx / %llx \n", pstChnRes->devId, pstChnRes->chnId, i,
                       pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg, pstOutputTask->pastOutputPortBufInfo[i]->u64SidebandMsg);
        }
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_SCL_PASS_HaveOutputBuffer(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL *pbAllFrameRateCtl)
{
    CamOsTimespec_t stTime;
    MI_BOOL bHaveBuffer = FALSE;
    MI_U64 u64Time;
    MI_U32 i;

    if (!pstOutputTask)
    {
        MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_LOOP, 710, "output task %px \n", pstOutputTask);
        pstChnRes->stChnDbgInfo.u32EnqueOutTaskNullCnt++;
        *pbAllFrameRateCtl = FALSE;
        return FALSE;
    }
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            CamOsGetMonotonicTime(&stTime);
            u64Time = MI_SCL_PASS_TIME_US(stTime);
            MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_TASK_TIME, 721,
                       "scl devid %d, chnid %d, haveOutputBuf time %llu, phyaddr %llu\n", pstChnRes->devId, pstChnRes->chnId, u64Time,
                       pstOutputTask->pastOutputPortBufInfo[i]->stFrameData.phyAddr[0]);
            bHaveBuffer = TRUE;
            pstChnRes->stOutputPortRes[i].stPortDebugInfo.u64GetOutputBufferCnt++;
        }
        else if (pstChnRes->stOutputPortRes[i].bEnable == TRUE)
        {
            pstChnRes->stOutputPortRes[i].stPortDebugInfo.u64GetOutputBuffFailCnt++;
            *pbAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[i];
        }
    }
    if (!bHaveBuffer)
    {
        *pbAllFrameRateCtl = FALSE;
    }

    return bHaveBuffer;
}

static MI_S32 _MI_SCL_PASS_Process(MI_SCL_DEV devId, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 MVar2;
    MHalVpeSclOutputPortBufferConfig_t *pMVar4;
    MHalVpeSclOutputBufferConfig_t *pMVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    u32 uVar11;
    u32 uVar12;
    u32 uVar13;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    int v2;
    int iVar14;
    u32 uVar15;
    MI_BOOL bVar16;
    s64 lVar17;
    s64 lVar18;
    u32 local_60;
    u32 local_58;
    u32 local_54;
    u32 local_50;
    u32 local_4c;
    u64 local_48;
    CamOsTimespec_t stTime1;

    uVar15 = (u32)pstInputTask->u16ChnId;
    pstChnRes = g_stSclModRes.stDevRes[devId].pstChnRes[uVar15];
    CamOsMemset(pstChnRes->pstSclOutBuffConfig,0,0x738);
    MI_SCL_DRVCFG_RgnProcess(pstChnRes,pstInputTask,pstOutputTask,g_stSclModRes.stDevRes[devId].pstCmdQInf);
    MI_SCL_DRVCFG_InputBufferConfig(pstChnRes,pstInputBuffInfo);
    MI_SCL_DRVCFG_OutputBufferConfig(pstChnRes,pstOutputTask);
    if (pstChnRes->bUseDMA != 1)
        return 0;
    CamOsGetMonotonicTime(&stTime1);
    *(u32 *)((char *)&local_48 + 4) = (int)((u64)(u32)stTime1.nSec * 1000000 >> 0x20);
    local_48 = (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000 + *(u32 *)((char *)&local_48 + 4)) << 32) | (u32)((int)((u64)(u32)stTime1.nSec * 1000000)));
    lVar17 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
    MVar2 = MI_SCL_DRVCFG_Process(pstChnRes,1,g_stSclModRes.stDevRes[devId].pstCmdQInf);
    CamOsGetMonotonicTime(&stTime1);
    lVar18 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
    local_54 = (u32)((u64)(lVar17 + local_48) >> 0x20);
    local_58 = (u32)(lVar17 + local_48);
    lVar18 = lVar18 + (((u64)(u32)(*(u32 *)((char *)&stTime1.nSec + 4) * 1000000 + (int)((u64)(u32)stTime1.nSec * 1000000 >> 0x20)) << 32) | (u32)((int)((u64)(u32)stTime1.nSec * 1000000)));
    local_50 = (u32)lVar18;
    local_4c = (u32)((u64)lVar18 >> 0x20);
    bVar16 = local_4c <= local_54;
    if (local_54 == local_4c)
        bVar16 = local_50 <= local_58;
    if (bVar16)
    {
        bVar16 = local_50 <= local_58;
        local_60 = local_58 - local_50;
        uVar6 = local_4c;
        local_4c = local_54;
    }
    else
    {
        bVar16 = local_58 <= local_50;
        local_60 = local_50 - local_58;
        uVar6 = local_54;
    }
    uVar6 = (local_4c - uVar6) - (u32)!bVar16;
    *(u32 *)&pstChnRes->stChnDbgInfo.u64SclProcessCurTime = local_60;
    *(u32 *)((int)&pstChnRes->stChnDbgInfo.u64SclProcessCurTime + 4) = uVar6;
    uVar7 = *(u32 *)((int)&pstChnRes->stChnDbgInfo.u64SclProcessMaxTime + 4);
    bVar16 = uVar6 <= uVar7;
    if (uVar7 == uVar6)
        bVar16 = local_60 <= (u32)pstChnRes->stChnDbgInfo.u64SclProcessMaxTime;
    if (!bVar16)
    {
        *(u32 *)&pstChnRes->stChnDbgInfo.u64SclProcessMaxTime = local_60;
        *(u32 *)((int)&pstChnRes->stChnDbgInfo.u64SclProcessMaxTime + 4) = uVar6;
    }
    if (MVar2 == 0)
    {
        if (-1 < (int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1f))
            goto LAB_6000b870;
        iVar14 = 4;
        SCL_KMSG(791, "Dev %d chn %d \n", devId, uVar15);
    }
    else
    {
        iVar14 = 1;
        SCL_KMSG(791, "Dev %d chn %d \n", devId, uVar15);
    }
    v2 = 0;
    do
    {
        if (iVar14 == 1)
        {
            pMVar4 = pstChnRes->pstSclOutBuffConfig->stCfg + v2;
            uVar15 = *(u32 *)((int)pMVar4->stBufferInfo.u64PhyAddr + 0xc);
            SCL_KMSG(794, "scl[%d] address(0x%llx,0x%llx,0x%llx), strid(%u, %u, %u) bEn %d, sramsize %d\n", v2, pMVar4->stBufferInfo.u64PhyAddr[0], pMVar4->stBufferInfo.u64PhyAddr[1], pMVar4->stBufferInfo.u64PhyAddr[2], pMVar4->stBufferInfo.u32Stride[0], pMVar4->stBufferInfo.u32Stride[1], pMVar4->stBufferInfo.u32Stride[2], (u32)pMVar4->bEn, pstOutputTask->u32RamSize);
            pMVar5 = pstChnRes->pstSclOutBuffConfig;
            SCL_KMSG(803, "scl[%d] u16FrameIdx: %u, ringbuf(%u, %u, 0x%llx, 0x%llx,0x%llx,0x%llx)\n", v2, (u32)pMVar5->stCfg[v2].stBufferInfo.u16FrameIdx, (u32)pMVar5->stCfg[v2].stBufferInfo.u16RingBufHeight, (u32)pMVar5->stCfg[v2].stBufferInfo.u16RingBufStartLine, pMVar5->stCfg[v2].stBufferInfo.u64PhyEndAddr[0], pMVar5->stCfg[v2].stBufferInfo.u64PhyEndAddr[1], pMVar5->stCfg[v2].stBufferInfo.u64PhyRingStartAddr[0], pMVar5->stCfg[v2].stBufferInfo.u64PhyRingStartAddr[1]);
            pMVar5 = pstChnRes->pstSclOutBuffConfig;
            uVar8 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderSize + 0x14);
            uVar9 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderSize + 0xc);
            uVar10 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderSize + 4);
            uVar11 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderBaseAddr + 0x14);
            uVar12 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderBaseAddr + 0xc);
            uVar13 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderBaseAddr + 4);
            SCL_KMSG(812, "scl[%d] chnindex %d, Headeraddr(0x%llx, 0x%llx, 0x%llx), HeaderSize(%llx,%llx,%llx) \n", v2, (u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u16ChnIdx, (((u64)(u32)(uVar13) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderBaseAddr[0])), (((u64)(u32)(uVar12) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderBaseAddr[1])), (((u64)(u32)(uVar11) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderBaseAddr[2])), (((u64)(u32)(uVar10) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderSize[0])), (((u64)(u32)(uVar9) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderSize[1])), (((u64)(u32)(uVar8) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderSize[2])));
        LAB_p1: ;
        }
        else if (iVar14 == 4)
        {
            pMVar4 = pstChnRes->pstSclOutBuffConfig->stCfg + v2;
            uVar15 = *(u32 *)((int)pMVar4->stBufferInfo.u64PhyAddr + 0xc);
            SCL_KMSG(794, "scl[%d] address(0x%llx,0x%llx,0x%llx), strid(%u, %u, %u) bEn %d, sramsize %d\n", v2, pMVar4->stBufferInfo.u64PhyAddr[0], pMVar4->stBufferInfo.u64PhyAddr[1], pMVar4->stBufferInfo.u64PhyAddr[2], pMVar4->stBufferInfo.u32Stride[0], pMVar4->stBufferInfo.u32Stride[1], pMVar4->stBufferInfo.u32Stride[2], (u32)pMVar4->bEn, pstOutputTask->u32RamSize);
            pMVar5 = pstChnRes->pstSclOutBuffConfig;
            SCL_KMSG(803, "scl[%d] u16FrameIdx: %u, ringbuf(%u, %u, 0x%llx, 0x%llx,0x%llx,0x%llx)\n", v2, (u32)pMVar5->stCfg[v2].stBufferInfo.u16FrameIdx, (u32)pMVar5->stCfg[v2].stBufferInfo.u16RingBufHeight, (u32)pMVar5->stCfg[v2].stBufferInfo.u16RingBufStartLine, pMVar5->stCfg[v2].stBufferInfo.u64PhyEndAddr[0], pMVar5->stCfg[v2].stBufferInfo.u64PhyEndAddr[1], pMVar5->stCfg[v2].stBufferInfo.u64PhyRingStartAddr[0], pMVar5->stCfg[v2].stBufferInfo.u64PhyRingStartAddr[1]);
            pMVar5 = pstChnRes->pstSclOutBuffConfig;
            uVar8 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderSize + 0x14);
            uVar9 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderSize + 0xc);
            uVar10 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderSize + 4);
            uVar11 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderBaseAddr + 0x14);
            uVar12 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderBaseAddr + 0xc);
            uVar13 = *(u32 *)((int)pMVar5->stCfg[v2].stBufferInfo.u64HeaderBaseAddr + 4);
            SCL_KMSG(812, "scl[%d] chnindex %d, Headeraddr(0x%llx, 0x%llx, 0x%llx), HeaderSize(%llx,%llx,%llx) \n", v2, (u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u16ChnIdx, (((u64)(u32)(uVar13) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderBaseAddr[0])), (((u64)(u32)(uVar12) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderBaseAddr[1])), (((u64)(u32)(uVar11) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderBaseAddr[2])), (((u64)(u32)(uVar10) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderSize[0])), (((u64)(u32)(uVar9) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderSize[1])), (((u64)(u32)(uVar8) << 32) | (u32)((u32)pstChnRes->pstSclOutBuffConfig->stCfg[v2].stBufferInfo.u64HeaderSize[2])));
            goto LAB_p1;
        }
        v2 = v2 + 1;
    } while (v2 != 0xb);
LAB_6000b870:
    if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1b) < 0)
        SCL_DBG_PRINT("[%s]:[%d]mhal scl Process current time %llu, maxtime %llu \n", __FUNCTION__, 0x338, pstChnRes->stChnDbgInfo.u64SclProcessCurTime, pstChnRes->stChnDbgInfo.u64SclProcessMaxTime);
    return 0;
}

static MI_BOOL _MI_SCL_PASS_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    MI_U32 u32FenceDiff = u16ReadFence >= u16SwFence ? u16ReadFence - u16SwFence : 0x10000 + u16ReadFence - u16SwFence;

    return u32FenceDiff < 0x8000;
}

static MI_BOOL _MI_SCL_PASS_IsFrameDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U16 u16TaskFence,
                                        void *pTaskDrvPrivData)
{
    MI_SCL_IMPL_IsrAttr_t *pstSclIsrAttr = &g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect];
    MI_SCL_IMPL_DevRes_t *pstMainDevRes;
    MI_BOOL bFrameDone = FALSE;
    MI_U16 u16ReadFence = 0;
    MI_U32 i;

    if (pstMHALCMDQ)
    {
        pstMainDevRes = &g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[pstChnRes->devId].mainDevId];
        for (i = 0; i < pstMainDevRes->u32MultiDevNum; i++)
        {
            u16ReadFence = MI_SCL_DRVCFG_ReadFence(g_stSclModRes.stDevRes[pstMainDevRes->au32SubDevId[i]].pstCmdQInf);
            if (_MI_SCL_PASS_CheckFenceDone(u16ReadFence, u16TaskFence) == TRUE)
            {
                bFrameDone = TRUE;
            }
            else
            {
                bFrameDone = FALSE;
                break;
            }
        }
    }
    else
    {
        bFrameDone = pstSclIsrAttr->u32FrameDoneCnt > (MI_U32)pTaskDrvPrivData;
    }
    MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_FENCE, 888, "TaskFence %d, Task IsrNumber %d, readfence %d, isrcnt %d \n",
               u16TaskFence, (MI_U32)pTaskDrvPrivData, u16ReadFence, pstSclIsrAttr->u32FrameDoneCnt);

    return bFrameDone;
}

static MI_BOOL _MI_SCL_PASS_IsLowLatencyDone(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    u32 uVar1;
    MI_SYS_BufInfo_t *pMVar2;
    MI_SCL_IMPL_SourceSelect_e MVar3;
    MHalVpeDmaPort_e MVar4;
    MHalVpeSclOutputPortBufferConfig_t *pMVar5;
    MI_BOOL MVar6;
    u32 uVar7;
    MI_SYS_BufInfo_t **ppMVar8;

    MVar3 = pstChnRes->eSrcSelect;
    MVar6 = 0;
    uVar7 = 0;
    ppMVar8 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        if ((*ppMVar8 != NULL) && ((0x20 << (uVar7 & 0xff) & g_stSclModRes.stSclIsrAttr[MVar3].eSclIrqStatus) != E_MHAL_SCL_IRQ_NONE))
        {
            MVar4 = pstChnRes->stOutputPortRes[uVar7].eMhalDmaPortId;
            CamOsMemset(pstChnRes->pstSclOutBuffConfig,0,0x738);
            MI_SCL_DRVCFG_GetActiveBuff(pstChnRes->pstSclOutBuffConfig);
            pMVar2 = *ppMVar8;
            pMVar5 = pstChnRes->pstSclOutBuffConfig->stCfg + MVar4;
            if (*(int *)((int)pMVar5->stBufferInfo.u64PhyAddr + 4) == *(int *)((int)pMVar2->stFrameDataMultiPlane.stSubPlanes[0].phyAddr + 0xc) && (int)pMVar5->stBufferInfo.u64PhyAddr[0] == (int)pMVar2->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[1])
            {
                MVar6 = 1;
                pstOutputTask->bOutputPortBufPartialDone[uVar7] = 1;
                uVar1 = *(u32 *)((int)&g_stSclModRes.stSclIsrAttr[MVar3].u64FrameDoneTime + 4);
                *(int *)&pMVar2->u64Pts = (int)g_stSclModRes.stSclIsrAttr[MVar3].u64FrameDoneTime;
                *(u32 *)((int)&pMVar2->u64Pts + 4) = uVar1;
            }
        }
        uVar7 = uVar7 + 1;
        ppMVar8 = ppMVar8 + 1;
    } while (uVar7 != 3);
    return MVar6;
}

MI_U32 MI_SCL_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstDebugfsOps && pstDebugfsOps->fpDumpCmdqTimeOutInfo)
    {
        pstDebugfsOps->fpDumpCmdqTimeOutInfo(pstDevRes);
    }
    if (pstDevDbgAttr->bUseHwReset == TRUE)
    {
        s32Ret = MI_SCL_DRVCFG_ResetDev(pstDevRes, pstMHALCMDQ);
        pstDevDbgAttr->u32Resetcnt++;
    }

    return s32Ret;
}

MI_U32 MI_SCL_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16RetryCnt;
    MI_U32 ChnId;

    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 957, "flow \n");
    for (ChnId = 0; ChnId < MI_SCL_CHN_MAX_NUM; ChnId++)
    {
        if (MI_SCL_DEV_CREATED(pstDevRes->devId) && MI_SCL_CHN_CREATED(pstDevRes->devId, ChnId))
        {
            pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, ChnId);
            if (pstChnRes->bStart == TRUE)
            {
                u16RetryCnt = MI_SCL_STOP_RETRY_NUM;
                while (CamOsAtomicRead(&pstChnRes->stAtomTask))
                {
                    u16RetryCnt--;
                    if (!u16RetryCnt)
                    {
                        DBG_ERR(975, "dev%d chn%d suspend notify timeout, atom %d != 0\n", pstDevRes->devId, ChnId,
                                CamOsAtomicRead(&pstChnRes->stAtomTask));
                        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                        break;
                    }
                    CamOsMsSleep(20);
                }
            }
        }
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 985, "flow Ret %d \n", s32Ret);

    return s32Ret;
}

MI_U32 MI_SCL_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    if ((int)(gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[*(int *)((int)pUsrData + 0xc)]. u32Dbglev << 0x1e) < 0)
        SCL_DBG_PRINT("[%s]:[%d]flow Ret %d \n", __FUNCTION__, 999, 0);
    return 0;
}

MI_S32 MI_SCL_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_BOOL MVar1;
    MI_S32 v4;
    int iVar2;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar3;

    iVar2 = *(int *)((int)pUsrData + 0xc);
    pMVar3 = gp_stSclModDbgParams->pstModuleDbgAttr;
    if ((int)(pMVar3->stDevDbgAttr[iVar2].u32Dbglev << 0x1e) < 0)
        SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x3f9);
    if (ePmMode == E_MI_SYS_RUNTIME_PM)
    {
        v4 = 0;
        CamOsPrintf("scl no support rtpm \n");
    }
    else
    {
        CamOsTsemDown(&g_stSclModRes.u32DevCreateCnt_semlock);
        MI_SCL_DRVCFG_RgnSuspend(pUsrData);
        if ((g_stSclModRes.u32DevCreateCnt == 1) && (MVar1 = MI_SCL_DRVCFG_Suspend(pUsrData), MVar1 != 1))
        {
            v4 = MI_ERR_SCL_ILLEGAL_PARAM;
            DBG_ERR(1032, "scl dev%d suspend fail\n", *(int *)((int)pUsrData + 0xc));
        }
        else
            v4 = 0;
        g_stSclModRes.u32DevCreateCnt = g_stSclModRes.u32DevCreateCnt - 1;
        CamOsTsemUp(&g_stSclModRes.u32DevCreateCnt_semlock);
        if ((int)(pMVar3->stDevDbgAttr[iVar2].u32Dbglev << 0x1e) < 0)
            SCL_DBG_PRINT("[%s]:[%d]flow Ret %d \n", __FUNCTION__, 0x40f, v4);
    }
    return v4;
}

MI_S32 MI_SCL_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_BOOL MVar1;
    MI_S32 v4;
    int iVar2;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar3;

    iVar2 = *(int *)((int)pUsrData + 0xc);
    pMVar3 = gp_stSclModDbgParams->pstModuleDbgAttr;
    if ((int)(pMVar3->stDevDbgAttr[iVar2].u32Dbglev << 0x1e) < 0)
        SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x420);
    if (ePmMode == E_MI_SYS_RUNTIME_PM)
    {
        v4 = 0;
        CamOsPrintf("scl no support rtpm \n");
    }
    else
    {
        CamOsTsemDown(&g_stSclModRes.u32DevCreateCnt_semlock);
        if ((g_stSclModRes.u32DevCreateCnt == 0) && (MVar1 = MI_SCL_DRVCFG_Resume(pUsrData), MVar1 != 1))
        {
            v4 = MI_ERR_SCL_ILLEGAL_PARAM;
            DBG_ERR(1069, "scl dev%d resume fail\n", *(int *)((int)pUsrData + 0xc));
        }
        else
        {
            MI_SCL_DRVCFG_RgnResume(pUsrData);
            g_stSclModRes.u32DevCreateCnt = g_stSclModRes.u32DevCreateCnt + 1;
            v4 = 0;
        }
        CamOsTsemUp(&g_stSclModRes.u32DevCreateCnt_semlock);
        if ((int)(pMVar3->stDevDbgAttr[iVar2].u32Dbglev << 0x1e) < 0)
            SCL_DBG_PRINT("[%s]:[%d]flow Ret %d \n", __FUNCTION__, 0x437, v4);
    }
    return v4;
}

void MI_SCL_PASS_SetEnqueueMsg(MI_SCL_DEV devId, MI_SCL_CHANNEL chnId, MI_BOOL bEnqueue)
{
    g_mi_sys_internal_apis.mi_sys_SetInputPortSidebandMsg (g_stSclModRes.stDevRes[devId].hMiDev,(MI_U16)chnId,0,0, (((u64)(u32)(0x40000000) << 32) | (u32)((u32)(bEnqueue != 0))));
}

static MI_S32 _MI_SCL_PASS_SetPts(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U64 u64Pts = g_stSclModRes.stSclIsrAttr[pstChnRes->eSrcSelect].u64FrameDoneTime;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i] && !pstOutputTask->bRewindOutputPortBuf[i]
            && pstOutputTask->pastOutputPortBufInfo[i]->u64Pts == (MI_U64)-1)
        {
            pstOutputTask->pastOutputPortBufInfo[i]->u64Pts = u64Pts;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_GetDropFifoEmptyNode(MI_SCL_IMPL_DropFenceInfo_t *pstSclDropFifo, MI_U8 *pu8NodeId)
{
    MI_U8 u8NodeId;

    for (u8NodeId = 0; u8NodeId < MI_SCL_DROP_FENCE_MAX_NUM; u8NodeId++)
    {
        if (!pstSclDropFifo[u8NodeId].bStatus)
        {
            *pu8NodeId = u8NodeId;
            return MI_SUCCESS;
        }
    }

    return MI_ERR_SCL_BUSY;
}

void MI_SCL_PASS_PushDropFifo(MI_SCL_IMPL_DropFenceInfo_t *pstSclDropFifo, MI_U8 u8NodeId, MI_U16 u16DropFence)
{
    pstSclDropFifo[u8NodeId].u16DropFence = u16DropFence;
    pstSclDropFifo[u8NodeId].bStatus = 1;
}

void MI_SCL_PASS_PopDropFifo(MI_SCL_IMPL_DropFenceInfo_t *pstSclDropFifo, MI_U8 u8NodeId)
{
    pstSclDropFifo[u8NodeId].bStatus = 0;
    pstSclDropFifo[u8NodeId].u16DropFence = 0;
}

static MI_S32 _MI_SCL_PASS_MatchDropFifo(MI_SCL_IMPL_DropFenceInfo_t *pstSclDropFifo, MI_U16 u16MatchFence, MI_U8 *pu8NodeId)
{
    u32 uVar1;
    u32 uVar2;
    int iVar3;
    MI_SCL_IMPL_DropFenceInfo_t *pMVar4;

    uVar1 = (u32)u16MatchFence;
    iVar3 = 0;
    pMVar4 = pstSclDropFifo;
    do
    {
        if (pstSclDropFifo[iVar3].bStatus == 1)
        {
            uVar2 = (u32)pMVar4->u16DropFence;
            if (((uVar2 == uVar1) || (uVar1 == uVar2 + 1)) || (uVar2 == (u8)u16MatchFence))
            {
                *pu8NodeId = (MI_U8)iVar3;
                return 0;
            }
            if (uVar2 < uVar1)
            {
                DBG_WRN(1169, "DROP Fence %d missed, maybe picture is bad\n", (u32)pMVar4->u16DropFence);
                *pu8NodeId = (MI_U8)iVar3;
                return MI_ERR_SCL_BUF_EMPTY;
            }
        }
        iVar3 = iVar3 + 1;
        pMVar4 = pMVar4 + 1;
        if (iVar3 == 8)
            return MI_ERR_SCL_NOBUF;
    } while ( 1 );
}

MI_S32 MI_SCL_PASS_DvFifoInjecDropFifo(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 MVar1;
    MI_U32 MVar3;
    s8 cVar4;
    MI_U8 u8DropFifoNodeId;
    MI_U16 u16DropFence;

    cVar4 = 4;
    u8DropFifoNodeId = 0;
    u16DropFence = 0;
    do
    {
        MVar1 = MI_SCL_PASS_GetDropFifoEmptyNode(pstDevRes->stSclDropFence,&u8DropFifoNodeId);
        if (MVar1 != 0)
        {
            DBG_WRN(1191, "dev %d drop fifo overflow %d \n", pstDevRes->devId, 8);
            break;
        }
        MVar3 = MI_SCL_DRVCFG_GetDvFifoFence(pstChnRes,&u16DropFence);
        if (MVar3 != 0)
            break;
        cVar4 = cVar4 + -1;
        MI_SCL_PASS_PushDropFifo(pstDevRes->stSclDropFence,u8DropFifoNodeId,u16DropFence);
    } while (cVar4 != 0);
    return 0;
}

static MI_S32 _MI_SCL_PASS_NeedDropOutputBuff(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes,
                                              mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstOutputRes = &pstChnRes->stOutputPortRes[i];
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[i];
        if (pstBufInfo && pstBufInfo->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
        {
            u32Width = pstOutputRes->stOutputSizeAlign.u16Width
                           ? ALIGN_UP_DIV(pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Width, pstOutputRes->stOutputSizeAlign.u16Width)
                           : pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Width;
            u32Height = pstOutputRes->stOutputSizeAlign.u16Height
                            ? ALIGN_UP_DIV(pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Height, pstOutputRes->stOutputSizeAlign.u16Height)
                            : pstOutputRes->stOrigOutPutParam.stSCLOutputSize.u16Height;
            if (pstModuleDbgAttr->bDefaultDropFifoBuffer == TRUE
                && (!pstOutputRes->bEnable || pstOutputRes->stOrigOutPutParam.ePixelFormat != pstBufInfo->stFrameData.ePixelFormat
                    || pstBufInfo->stFrameData.u16Width != u32Width || pstBufInfo->stFrameData.u16Height != u32Height))
            {
                DBG_KMSG(1238,
                         "Dev %d, chn %d output port %d,enabel %d, cur user config(%d,%d,%d), bufferinfo(%d,%d,%d), drop fifo frame \n",
                         pstDevRes->devId, pstChnRes->chnId, i, pstOutputRes->bEnable, u32Width, u32Height,
                         pstOutputRes->stOrigOutPutParam.ePixelFormat, pstBufInfo->stFrameData.u16Width, pstBufInfo->stFrameData.u16Height,
                         pstBufInfo->stFrameData.ePixelFormat);
                pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
            }
        }
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_SCL_PASS_NeedDropTask(MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_S32 MVar1;
    MI_SYS_BufInfo_t **ppMVar2;
    MHalVpeIrqStatus_e MVar3;
    MI_BOOL bVar4;
    int v3;
    MI_SCL_IMPL_SourceSelect_e MVar5;
    MI_SCL_DEV MVar6;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar7;
    MI_BOOL bVar8;
    MI_U8 u8NodeId;

    MVar5 = pstChnRes->eSrcSelect;
    v3 = 0;
    pMVar7 = gp_stSclModDbgParams->pstModuleDbgAttr;
    MVar6 = g_stSclModRes.stSclIsrAttr[MVar5].devId;
    ppMVar2 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        if ((*ppMVar2 != NULL) && ((int)((*ppMVar2)->bDrop << 0x1f) < 0))
        {
            bVar4 = 1;
            DBG_KMSG(1270, "SCL chn %d output %d drop output \n", pstChnRes->chnId, v3);
            goto LAB_60002d52;
        }
        v3 = v3 + 1;
        ppMVar2 = ppMVar2 + 1;
    } while (v3 != 3);
    bVar4 = pstChnRes->bStart == 0;
LAB_60002d52:
    if (pstChnRes->u32ResetDropCnt != 0)
    {
        bVar4 = 1;
        pstChnRes->u32ResetDropCnt = pstChnRes->u32ResetDropCnt - 1;
    }
    if (pstDevRes->pstCmdQInf == NULL)
    {
        MVar3 = g_stSclModRes.stSclIsrAttr[MVar5].eSclIrqStatus;
        if ((int)(MVar3 << 0x1d) < 0)
        {
            bVar4 = 1;
            goto LAB_60002d90;
        }
        if (-1 < (int)(MVar3 << 0xf))
            goto LAB_60002d90;
        bVar8 = pMVar7->stDevDbgAttr[MVar6].bDoubleVsyncDrop == 1;
    }
    else
    {
        u8NodeId = 0;
        MVar1 = _MI_SCL_PASS_MatchDropFifo(pstDevRes->stSclDropFence,pstOutputTask->u16TaskFence,&u8NodeId);
        if ((MVar1 != 0) && (MVar1 != MI_ERR_SCL_BUF_EMPTY))
            goto LAB_60002d90;
        MI_SCL_PASS_PopDropFifo(pstDevRes->stSclDropFence,u8NodeId);
        bVar8 = MVar1 == 0;
    }
    if (bVar8)
        bVar4 = 1;
LAB_60002d90:
    return bVar4;
}

static MI_S32 _MI_SCL_PASS_CalcByteWriteOffset(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes)
{
    MI_BOOL *pMVar1;
    u32 uVar2;
    u32 uVar3;
    int iVar4;
    MI_BOOL *pMVar5;
    MI_SYS_BufInfo_t **ppMVar6;
    MI_BOOL bVar8;
    u64 uVar9;
    MI_U16 u16ByteWritePixelOffsetByte;
    MI_U32 u32HwLimitByteAlign;
    MI_U64 u64AlignAddrByteOffset;
    MI_SYS_BufInfo_t **ppMVar7;

    pMVar1 = &pstOutputPortRes->stOutPutParam.bMirror;
    pMVar5 = pstOutputTask->bRewindOutputPortBuf;
    ppMVar6 = pstOutputTask->pastOutputPortBufInfo;
    do
    {
        ppMVar7 = ppMVar6 + 1;
        if ((*ppMVar6 != NULL) && (*pMVar5 == 0))
        {
            u64AlignAddrByteOffset = 0;
            CamOsMathDivU64(*(u64 *)(pMVar1 + 0x5c),0x10,&u64AlignAddrByteOffset);
            if (pMVar1[0x2e4] < 2)
            {
                pMVar1[0x300] = pMVar1[0x2e4];
                *(u16 *)(pMVar1 + 0x302) = *(u16 *)(pMVar1 + 0x2e6);
            }
            else if (*(u32 *)((char *)&u64AlignAddrByteOffset + 4) == 0 && (u32)u64AlignAddrByteOffset == 0)
            {
                pMVar1[0x300] = 0;
                (pMVar1 + 0x302)[0] = 0;
                (pMVar1 + 0x302)[1] = 0;
            }
            else
            {
                u32HwLimitByteAlign = 1;
                HAL_SCL_PLATFORM_GetOutputByteWriteAlign(*(MI_SYS_PixelFormat_e *)(pMVar1 + 0x28),&u32HwLimitByteAlign);
                if (*pMVar1 == 1)
                {
                    bVar8 = 0x10 < (u32)u64AlignAddrByteOffset;
                    *(u32 *)&u64AlignAddrByteOffset = 0x10 - (u32)u64AlignAddrByteOffset;
                    *(u32 *)((char *)&u64AlignAddrByteOffset + 4) = -*(u32 *)((char *)&u64AlignAddrByteOffset + 4) - (u32)bVar8;
                    uVar2 = *(u32 *)(pMVar1 + 0x5c) + 0xf;
                    iVar4 = *(int *)(pMVar1 + 0x60) + (u32)(0xfffffff0 < *(u32 *)(pMVar1 + 0x5c));
                }
                else
                {
                    uVar2 = *(u32 *)(pMVar1 + 0x5c);
                    iVar4 = *(int *)(pMVar1 + 0x60);
                }
                uVar3 = (u32)u64AlignAddrByteOffset & 0xffff;
                uVar9 = (((u64)((u32)(uVar3) % (u32)(u32HwLimitByteAlign)) << 32) | ((u32)(uVar3) / (u32)(u32HwLimitByteAlign)));
                if ((int)(uVar9 >> 0x20) == 0)
                {
                    u16ByteWritePixelOffsetByte = (MI_U16)(uVar9 >> 0x20);
                    MI_SCL_TRANS_ByteWritePixelOffsetByte(*(MI_SYS_PixelFormat_e *)(pMVar1 + 0x28),&u16ByteWritePixelOffsetByte);
                    uVar3 = ((u32)(uVar3) / (u32)((u32)u16ByteWritePixelOffsetByte));
                    *(u32 *)(pMVar1 + 0x5c) = uVar2 & 0xfffffff0;
                    *(int *)(pMVar1 + 0x60) = iVar4;
                    pMVar1[0x300] = 1;
                    *(short *)(pMVar1 + 0x302) = (short)uVar3;
                }
                else
                {
                    DBG_WRN(1396, "outaddr 0x%llx ByteOffset %d hwalign %d invalid\n", *(u64 *)(pMVar1 + 0x5c), uVar3, u32HwLimitByteAlign);
                    *pMVar5 = 1;
                }
            }
        }
        pMVar1 = pMVar1 + 0x330;
        pMVar5 = pMVar5 + 1;
        ppMVar6 = ppMVar7;
    } while (ppMVar7 != pstOutputTask->pastOutputPortBufInfo + 3);
    return 0;
}

static MI_S32 _MI_SCL_PASS_CalcRdmaSwCrop(MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo, MI_SCL_IMPL_InputRes_t *pstSclInputRes, MI_SYS_WindowRect_t *pstOutputCropWin)
{
    u16 uVar1;
    u16 uVar2;
    MI_U16 MVar3;
    u32 uVar4;
    int iVar5;
    MI_S32 MVar6;
    MI_SYS_WindowRect_t *p1;
    u32 uVar8;
    u32 b;
    u32 uVar9;
    MI_U16 u16WAlign;
    MI_SYS_WindowRect_t stSwCropWin;

    uVar2 = pstInputBuffInfo->stPixelWHAlign.u16Width;
    b = (u32)uVar2;
    u16WAlign = 0;
    uVar1 = pstInputBuffInfo->stPixelWHAlign.u16Height;
    uVar8 = (u32)uVar1;
    p1 = &pstSclInputRes->stInputRect;
    if (pstSclInputRes->bSetInputCrop == 1)
        p1 = &pstSclInputRes->stOrgInputRect;
    CamOsMemcpy(&stSwCropWin,p1,8);
    uVar4 = ((u32)((u32)stSwCropWin.u16X) / (u32)(b));
    stSwCropWin.u16X = (short)uVar4 * uVar2;
    uVar9 = (u32)stSwCropWin.u16X;
    uVar4 = ((u32)((u32)stSwCropWin.u16Y) / (u32)(uVar8));
    stSwCropWin.u16Y = (short)uVar4 * uVar1;
    uVar4 = (u32)stSwCropWin.u16Y;
    iVar5 = ((int)((((stSwCropWin.u16Width - 1) + b) - uVar9) + (u32)p1->u16X) / (int)(b));
    stSwCropWin.u16Width = (short)iVar5 * uVar2;
    iVar5 = ((int)((u32)p1->u16Y + (((stSwCropWin.u16Height - 1) + uVar8) - uVar4)) / (int)(uVar8));
    stSwCropWin.u16Height = (short)iVar5 * uVar1;
    MVar6 = MI_SCL_CHECK_CropValid(&stSwCropWin,&pstInputBuffInfo->stBufferRect);
    HAL_SCL_PLATFORM_GetHvspInWidthPixelAlign(&u16WAlign);
    MVar3 = u16WAlign;
    pstOutputCropWin->u16X = p1->u16X - stSwCropWin.u16X;
    pstOutputCropWin->u16Y = p1->u16Y - stSwCropWin.u16Y;
    uVar8 = ((u32)((u32)p1->u16Width) / (u32)((u32)u16WAlign));
    pstOutputCropWin->u16Width = (short)uVar8 * MVar3;
    pstOutputCropWin->u16Height = p1->u16Height;
    DBG_KMSG(1460, "orginput crop rect(%d,%d,%d,%d), input crop(%d,%d,%d,%d), output crop(%d,%d,%d,%d) \n", (u32)p1->u16X, (u32)p1->u16Y, (u32)p1->u16Width, (u32)p1->u16Height, (u32)stSwCropWin.u16X, (u32)stSwCropWin.u16Y, (u32)stSwCropWin.u16Width, (u32)stSwCropWin.u16Height, (u32)pstOutputCropWin->u16X, (u32)pstOutputCropWin->u16Y, (u32)pstOutputCropWin->u16Width, (u32)pstOutputCropWin->u16Height);
    CamOsMemcpy(&pstSclInputRes->stInputRect,&stSwCropWin,8);
    return MVar6;
}

static void _MI_SCL_PASS_SaveTaskPrivateData(mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL bHasCmdq,
                                             MI_U32 u32FrameDoneCnt)
{
    if (bHasCmdq)
    {
        pstInputTask->pInputTaskDrvPrivData = NULL;
        pstOutputTask->pOutputTaskDrvPrivData = NULL;
    }
    else
    {
        pstInputTask->pInputTaskDrvPrivData = (void *)u32FrameDoneCnt;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)u32FrameDoneCnt;
    }
}

static MI_S32 _MI_SCL_PASS_SetRootIsFrameSideBandMsg(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_BOOL bRealTime = !MI_SCL_PASS_SRC_IS_FRAME_MODE(pstChnRes->eSrcSelect);
    MI_BOOL bFrame = TRUE;
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[i];
        if (pstBufInfo && !bRealTime
            && ((pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME
                 && (pstBufInfo->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA || pstBufInfo->stFrameData.ePhylayoutType == RINGBUF_FRAME_DATA))
                || (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FBC && pstBufInfo->stFbcData.ePhylayoutType == RINGBUF_FRAME_DATA)))
        {
            pstBufInfo->u64SidebandMsg = MI_SCL_SIDEBAND_MSG_ROOT_FRAME(bFrame);
            MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_SIDEBAND, 1529,
                       "Dev %d,chn %d,PortId %d, Out set frame %d,sidebandmsg %llx \n", pstChnRes->devId, pstChnRes->chnId, i, bFrame,
                       pstBufInfo->u64SidebandMsg);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_Lock(MI_U32 devId, MI_U32 chnId)
{
    if (MI_SCL_DEV_CREATED(devId) && MI_SCL_CHN_CREATED(devId, chnId))
    {
        CamOsRwsemDownRead(g_stSclModRes.stDevRes[devId].pstChnnRwMutex[chnId]);
        return MI_SUCCESS;
    }
    DBG_ERR(0x609, "dev%d chn%d nocreate\n", devId, chnId);

    return MI_ERR_SCL_INVALID_CHNID;
}

MI_S32 MI_SCL_PASS_UnLock(MI_U32 devId, MI_U32 chnId)
{
    if (MI_SCL_DEV_CREATED(devId) && MI_SCL_CHN_CREATED(devId, chnId))
    {
        CamOsRwsemUpRead(g_stSclModRes.stDevRes[devId].pstChnnRwMutex[chnId]);
        return MI_SUCCESS;
    }
    DBG_ERR(0x616, "dev%d chn%d nocreate\n", devId, chnId);

    return MI_ERR_SCL_INVALID_CHNID;
}

static MI_S32 _MI_SCL_PASS_OutputBufAlignInit(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_SYS_CompressMode_e eCompressMode;
    MI_SCL_IMPL_ChnRes_t *pMVar1;
    MI_S32 MVar2;
    MI_SYS_WindowSize_t stOutputBufferWinAlign;

    MVar2 = 0;
    pMVar1 = pstChnRes;
    do
    {
        if (pMVar1->stOutputPortRes[0].bEnable != 0)
        {
            CamOsMemset(&stOutputBufferWinAlign,0,4);
            ePixelFormat = pMVar1->stOutputPortRes[0].stOrigOutPutParam.ePixelFormat;
            eCompressMode = pMVar1->stOutputPortRes[0].stOrigOutPutParam.eCompressMode;
            pMVar1->stOutputPortRes[0].stOutputSizeAlign.u16Width = 1;
            pMVar1->stOutputPortRes[0].stOutputSizeAlign.u16Height = 1;
            MVar2 = HAL_SCL_PLATFORM_GetBufferWinAlign((u32)pMVar1->stOutputPortRes[0].stBindSetting.u16BindMode,ePixelFormat, eCompressMode,&stOutputBufferWinAlign);
            if (MVar2 != 0)
                DBG_WRN(1823, "dev %d chnid %d GetBufferWinAlign err,default align(%d,%d)\n", pstChnRes->devId, pstChnRes->chnId, (u32)stOutputBufferWinAlign.u16Width, (u32)stOutputBufferWinAlign.u16Height);
            pMVar1->stOutputPortRes[0].stOutputSizeBufAlign.u16BufHAlignment = stOutputBufferWinAlign.u16Width;
            pMVar1->stOutputPortRes[0].stOutputSizeBufAlign.u16BufVAlignment = stOutputBufferWinAlign.u16Height;
            pMVar1->stOutputPortRes[0].stOutputSizeBufAlign.u16BufChromaAlignment = 1;
            pMVar1->stOutputPortRes[0].stOutputSizeBufAlign.bClearPadding = 0;
        }
        pMVar1 = (MI_SCL_IMPL_ChnRes_t *) (pMVar1->stOutputPortRes[0].stOutputBufferInfo.stPlaneBuffInfo[4].phyAddr + 2);
    } while (pMVar1 != (MI_SCL_IMPL_ChnRes_t *) (pstChnRes->stOutputPortRes[2].stOutputBufferInfo.stPlaneBuffInfo[4].phyAddr + 2));
    return MVar2;
}

static MI_S32 _MI_SCL_PASS_TilemodeSetOutputBufInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_PORT portId;
    MI_S32 s32Ret = MI_SUCCESS;

    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstSclPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstSclPortRes->bEnable && pstOutputTask->pastOutputPortBufInfo[portId] && pstSclPortRes->bEnableTileMode == TRUE)
        {
            pstOutputTask->pastOutputPortBufInfo[portId]->stFrameData.eTileMode = E_MI_SYS_FRAME_TILE_MODE_128x64;
        }
    }

    return s32Ret;
}

static void _MI_SCL_PASS_SaveCmdqHandler(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SCL_IMPL_DevRes_t *pstMainDevRes)
{
    pstMainDevRes->pstCmdQInf = pstMHALCMDQ;
    DBG_INFO(1865, "Dev%d s32CmdqId %d cmdqhandler is 0x%px \n", pstMainDevRes->devId, pstMainDevRes->s32CmdqId, pstMainDevRes->pstCmdQInf);
}

static MI_S32 _MI_SCL_PASS_PreSetOutputDma(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            MI_SCL_DRVCFG_PreOutputDmaConfig(pstChnRes, &pstChnRes->stOutputPortRes[i], pstOutputTask);
        }
    }

    return MI_SUCCESS;
}

mi_sys_TaskPrepareRes_e MI_SCL_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_BOOL MVar2;
    MI_S32 MVar3;
    MI_SCL_IMPL_DebugfsOps_t *pMVar4;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar6;
    MI_SCL_DEV MVar7;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo;
    mi_sys_TaskPrepareRes_e ePrePareTaskStatus;
    MI_SYS_WindowRect_t stOutputCropWin;
    MI_SCL_IMPL_DevRes_t *pstMainDevRes = pUsrData;

    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    pMVar6 = gp_stSclModDbgParams->pstModuleDbgAttr;
    MVar7 = pstMainDevRes->devId;
    CamOsMemset(&stOutputCropWin,0,8);
    if (pstBufConfig == NULL)
        MI_SYS_Proc_BugOn(0x76d);
    if (pstInputTask == NULL)
        MI_SYS_Proc_BugOn(0x76e);
    if ((int)(pMVar6->stDevDbgAttr[MVar7].u32Dbglev << 0x1e) < 0)
        SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x770);
    MVar3 = MI_SCL_PASS_Lock(pstMainDevRes->devId,(u32)pstInputTask->u16ChnId);
    if (MVar3 != 0)
        return E_MI_SYS_TASK_PREPARE_DROP;
    pstChnRes = g_stSclModRes.stDevRes[pstMainDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    pMVar4 = MI_SCL_PASS_GetDebugProcfsOps();
    if ((pMVar4 != NULL) && (pMVar4->fpCallBackEnterFuncDbg != NULL))
        (*pMVar4->fpCallBackEnterFuncDbg)(&pstChnRes->stChnDbgInfo.stPrePareFuncDbg);
    if (((pstInputTask->u16MaxValidInputPortNum == 1) && (pstInputTask->pastInputPortBufInfo[0] != NULL)) && (pstChnRes->bStart == 1))
    {
        MVar3 = _MI_SCL_PASS_CheckWorkingAtomOverRange(pstMainDevRes,pstChnRes);
        if (MVar3 == 1)
        {
            ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
            goto LAB_6000b39c;
        }
        pstInputBuffInfo = &pstChnRes->stInputPortRes[0].stInputBuffInfo;
        MVar3 = MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(pstChnRes,pstInputTask,pstInputBuffInfo);
        if (MVar3 == 0)
        {
            MVar3 = MI_SCL_CHECK_InputBufferInfo(pstChnRes,pstInputBuffInfo);
            if (MVar3 == 0)
            {
                MVar7 = pstMainDevRes->devId;
                DBG_WRN(1966, "Dev %d, chn %d input port %d, param check fail,drop \n", pstMainDevRes->devId, (u32)pstInputTask->u16ChnId, pstChnRes->stInputPortRes[0].InputPortId);
                goto LAB_6000b388;
            }
            _MI_SCL_PASS_CopySaveUserConfig(pstChnRes);
            _MI_SCL_PASS_OutputBufAlignInit(pstChnRes);
            MVar3 = MI_SCL_CHECK_InputOuputPixelCorresponding(pstChnRes,pstInputBuffInfo);
            if (MVar3 == 0)
            {
                MVar7 = pstMainDevRes->devId;
                DBG_ERR(1979, "Dev %d, chn %d input Yonly, output not, drop\n", pstMainDevRes->devId, (u32)pstInputTask->u16ChnId);
            }
            else
            {
                _MI_SCL_PASS_ParseInPutPortSideBandMsg(pstInputTask,pstChnRes,pstChnRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat) ;
                _MI_SCL_PASS_ParseOutPutPortSideBandMsg(NULL,pstMainDevRes,pstChnRes);
                _MI_SCL_PASS_StInputRectConfig(pstChnRes);
                MVar2 = HAL_SCL_PLATFORM_SupportRdmaCrop(pstChnRes->eSrcSelect, (u32)pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode, pstChnRes->stInputPortRes[0].stInputBuffInfo.eCompressMode);
                if ((MVar2 == 1) && (MVar3 = _MI_SCL_PASS_CalcRdmaSwCrop (pstInputBuffInfo,pstChnRes->stInputPortRes,&stOutputCropWin), MVar3 != 0))
                    DBG_WRN(2006, "chn%d contentcropwin  param invalid \n", (u32)pstInputTask->u16ChnId);
                MVar3 = MI_SCL_CHECK_InputSizeValid(pstChnRes->eSrcSelect, pstChnRes->stInputPortRes[0].stInputBuffInfo.ePixelFormat, &pstChnRes->stInputPortRes[0].stInputRect);
                if (MVar3 != 0)
                {
                    MVar7 = pstMainDevRes->devId;
                    DBG_ERR(2014, "Dev%d chn%d inport%d InputSize check fail \n", pstMainDevRes->devId, (u32)pstInputTask->u16ChnId, pstChnRes->stInputPortRes[0].InputPortId);
                    goto LAB_6000b388;
                }
                _MI_SCL_PASS_StOutputRectConfig(pstChnRes,stOutputCropWin);
                _MI_SCL_PASS_OutPutBufferExtConfig(pstChnRes,pstMainDevRes);
                MVar3 = _MI_SCL_PASS_OutPutBufferConfig(pstChnRes,pstInputTask,pstBufConfig);
                if (MVar3 == 0)
                {
                    if ((int)(pMVar6->stDevDbgAttr[MVar7].u32Dbglev << 0x1e) < 0)
                        SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x7f2);
                    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
                    goto LAB_6000b39c;
                }
                MVar7 = pstChnRes->devId;
                DBG_ERR(2029, "Dev%d chn%d outbuf cfg fail \n", pstChnRes->devId, pstChnRes->chnId);
            }
        }
        else
        {
            MVar7 = pstMainDevRes->devId;
            DBG_ERR(1935, "Dev%d chn%d TransInTaskToCommonBufferInfo FAIL\n", pstMainDevRes->devId, (u32)pstInputTask->u16ChnId);
        }
    }
    else if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1e) < 0)
        SCL_DBG_PRINT("[%s]:[%d]maxinputnum %d, inputbufinfo %px, bStart %d \n", __FUNCTION__, 0x780, (u32)pstInputTask->u16MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], (u32)pstChnRes->bStart);
LAB_6000b388:
    ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
LAB_6000b39c:
    pMVar4 = MI_SCL_PASS_GetDebugProcfsOps();
    if ((pMVar4 != NULL) && (pMVar4->fpPrepareInputTask != (void *)0x0))
        (*pMVar4->fpPrepareInputTask)(pstChnRes,pstInputTask,&ePrePareTaskStatus);
    MI_SCL_PASS_UnLock(pstMainDevRes->devId,(u32)pstInputTask->u16ChnId);
    return ePrePareTaskStatus;
}

mi_sys_TaskPrepareRes_e MI_SCL_PASS_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 MVar1;
    MI_SCL_IMPL_DebugfsOps_t *pMVar3;
    mi_sys_TaskPrepareRes_e mVar4;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_DEV MVar5;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar6;
    mi_sys_TaskPrepareRes_e eTaskStatus;
    MI_SCL_IMPL_DevRes_t *pstMainDevRes = pUsrData;

    MVar5 = pstMainDevRes->devId;
    pMVar6 = gp_stSclModDbgParams->pstModuleDbgAttr;
    eTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
    if ((int)(pMVar6->stDevDbgAttr[MVar5].u32Dbglev << 0x1e) < 0)
        SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x813);
    MVar1 = MI_SCL_PASS_Lock(pstMainDevRes->devId,(u32)pstInputTask->u16ChnId);
    if (MVar1 == 0)
    {
        pstChnRes = g_stSclModRes.stDevRes[pstMainDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
        MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo(pstChnRes,pstOutputTask,pstChnRes->stOutputPortRes) ;
        _MI_SCL_PASS_ParseOutPutPortSideBandMsg(pstOutputTask,pstMainDevRes,pstChnRes);
        MVar1 = MI_SCL_CHECK_OutputBufferInfo(pstOutputTask,pstMainDevRes,pstChnRes);
        if (MVar1 == 0)
        {
            _MI_SCL_PASS_CalcByteWriteOffset(pstOutputTask,pstChnRes->stOutputPortRes);
            _MI_SCL_PASS_SetOutputBufferInfoGradient(pstOutputTask,pstChnRes,1);
            _MI_SCL_PASS_NotifyRingHeight(pstMainDevRes->devId,pstOutputTask);
            _MI_SCL_PASS_CopyInputToOutputBufferInfo(pstChnRes,pstInputTask,pstOutputTask);
            _MI_SCL_PASS_SetRootIsFrameSideBandMsg(pstOutputTask,pstChnRes);
            _MI_SCL_PASS_TilemodeSetOutputBufInfo(pstOutputTask,pstChnRes);
        }
        else
        {
            DBG_ERR(2080, "Dev %d, chn %d check output bufferinfo fail \n", pstMainDevRes->devId, pstChnRes->chnId);
            eTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        }
        if ((eTaskStatus != E_MI_SYS_TASK_PREPARE_DROP) && (MVar1 = MI_SCL_CHECK_OutputTaskAllRewind(pstOutputTask), MVar1 != 0))
        {
            eTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
            DBG_WRN(2106, "dev%d chn%d fence%d OutTask allrewind drop \n", pstChnRes->devId, pstChnRes->chnId, (u32)pstOutputTask->u16TaskFence);
        }
        pMVar3 = MI_SCL_PASS_GetDebugProcfsOps();
        if ((pMVar3 != NULL) && (pMVar3->fpPrepareOutTaskMetaInfo != (void *)0x0))
            (*pMVar3->fpPrepareOutTaskMetaInfo)(pstChnRes,pstOutputTask,&eTaskStatus);
        if (eTaskStatus != E_MI_SYS_TASK_PREPARE_DROP)
        {
            _MI_SCL_PASS_SaveCmdqHandler(pstMHALCMDQ,pstMainDevRes);
            _MI_SCL_PASS_PreSetOutputDma(pstChnRes,pstOutputTask);
        }
        if ((int)(pMVar6->stDevDbgAttr[MVar5].u32Dbglev << 0x1e) < 0)
            SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x84f);
        MI_SCL_PASS_UnLock(pstMainDevRes->devId,(u32)pstInputTask->u16ChnId);
        mVar4 = eTaskStatus;
    }
    else
        mVar4 = E_MI_SYS_TASK_PREPARE_DROP;
    return mVar4;
}

mi_sys_TaskStatus_e MI_SCL_PASS_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_BOOL MVar1;
    MI_S32 MVar2;
    MI_SCL_IMPL_DebugfsOps_t *pMVar3;
    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar6;
    MI_SCL_IMPL_SourceSelect_e MVar7;
    mi_sys_TaskStatus_e mVar9;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    mi_sys_TaskStatus_e mVar10;
    MI_SYS_BufInfo_t **ppMVar11;
    MI_SCL_DEV MVar13;
    MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo;
    MI_BOOL bAllFrameRateCtl;
    MI_SYS_BufInfo_t **ppMVar12;
    MI_SCL_IMPL_DevRes_t *pstMainDevRes = pUsrData;

    MVar13 = pstMainDevRes->devId;
    bAllFrameRateCtl = 1;
    pMVar6 = gp_stSclModDbgParams->pstModuleDbgAttr;
    if (pstInputTask == NULL)
        MI_SYS_Proc_BugOn(0x867);
    if ((int)(pMVar6->stDevDbgAttr[MVar13].u32Dbglev << 0x1e) < 0)
        SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x869);
    MVar2 = MI_SCL_PASS_Lock(pstMainDevRes->devId,(u32)pstInputTask->u16ChnId);
    if (MVar2 != 0)
    {
        mVar10 = E_MI_SYS_TASK_DROP;
        goto LAB_6000bcfa;
    }
    pstChnRes = g_stSclModRes.stDevRes[pstMainDevRes->devId].pstChnRes[pstInputTask->u16ChnId];
    MVar7 = pstChnRes->eSrcSelect;
    pMVar3 = MI_SCL_PASS_GetDebugProcfsOps();
    if ((pMVar3 != NULL) && (pMVar3->fpCallBackEnterFuncDbg != NULL))
        (*pMVar3->fpCallBackEnterFuncDbg)(&pstChnRes->stChnDbgInfo.stEnqueFuncDbg);
    if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x18) < 0)
        SCL_DBG_PRINT("[%s]:[%d]scl devid %d, chnid %d, enqueue time %llu, phyaddr %llu\n", __FUNCTION__, 0x873, pstMainDevRes->devId, (u32)pstInputTask->u16ChnId, pstChnRes->stChnDbgInfo.stEnqueFuncDbg.u64EnterTime, pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);
    if ((pstInputTask->u16MaxValidInputPortNum == 1) && (pstInputTask->pastInputPortBufInfo[0] != NULL))
    {
        pstInputBuffInfo = &pstChnRes->stInputPortRes[0].stInputBuffInfo;
        MVar2 = MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(pstChnRes,pstInputTask,pstInputBuffInfo);
        if (MVar2 != 0)
        {
            MVar13 = pstMainDevRes->devId;
            DBG_ERR(2182, "Dev%d chn%d TransInTaskToCommonBufInfo FAIL\n", pstMainDevRes->devId, (u32)pstInputTask->u16ChnId);
            goto LAB_6000bce0;
        }
        MVar2 = MI_SCL_DRVCFG_InputConfig(pstChnRes,pstInputBuffInfo);
        if (MVar2 != 0)
        {
            MVar13 = pstMainDevRes->devId;
            DBG_ERR(2190, "Dev%d chn%d InputConfig fail \n", pstMainDevRes->devId, pstChnRes->chnId);
            goto LAB_6000bce0;
        }
        if (pstOutputTask != NULL)
            _MI_SCL_PASS_SaveTaskPrivateData(pstInputTask,pstOutputTask,pstMHALCMDQ != NULL, g_stSclModRes.stSclIsrAttr[MVar7].u32FrameDoneCnt);
        MVar1 = _MI_SCL_PASS_HaveOutputBuffer(pstChnRes,pstOutputTask,&bAllFrameRateCtl);
        if (MVar1 == 0)
        {
            if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x1e) < 0)
                SCL_DBG_PRINT("[%s]:[%d]all output not get output buffer, drop \n", __FUNCTION__, 0x8a4);
            if (bAllFrameRateCtl == 1)
            {
                mVar10 = E_MI_SYS_TASK_DROP;
            }
            else if (pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode == 8)
            {
                mVar10 = E_MI_SYS_TASK_RETRY_LATER;
            }
            else
                mVar10 = E_MI_SYS_TASK_DROP;
            mVar9 = pstChnRes->stChnDbgInfo.s32OutbufFailRet;
            if (0 < (int)mVar9)
                mVar10 = mVar9;
        }
        else
        {
            pstOutputPortRes = pstChnRes->stOutputPortRes;
            ppMVar11 = pstOutputTask->pastOutputPortBufInfo;
            do
            {
                ppMVar12 = ppMVar11 + 1;
                if (*ppMVar11 != NULL)
                    MI_SCL_DRVCFG_OutputAttrConfig(pstChnRes,pstOutputPortRes,pstOutputTask);
                pstOutputPortRes = pstOutputPortRes + 1;
                ppMVar11 = ppMVar12;
            } while (pstOutputTask->pastOutputPortBufInfo + 3 != ppMVar12);
            _MI_SCL_PASS_Process(pstMainDevRes->devId,pstInputTask,pstInputBuffInfo,pstOutputTask);
            MVar7 = pstChnRes->eSrcSelect;
            if (((MVar7 == E_MI_SCL_SRC_FROM_YUV_REALTIME) || (MVar7 == E_MI_SCL_SRC_FROM_YUV_REALTIME1)) || ((MVar1 = HAL_SCL_PLATFORM_SupportInputImiEmiMode(MVar7), MVar1 == 1 && (pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode == 4))))
                MI_SCL_PASS_SetEnqueueMsg(pstMainDevRes->devId,pstChnRes->chnId,1);
            if ((int)(pMVar6->stDevDbgAttr[MVar13].u32Dbglev << 0x1e) < 0)
                SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x8d6);
            CamOsAtomicIncReturn(&pstChnRes->stAtomTask);
            mVar10 = E_MI_SYS_TASK_RUNING;
        }
    }
    else
    {
        DBG_ERR(2171, "maxinNum%d inbufinfo%px chn bstart %d\n", (u32)pstInputTask->u16MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], (u32)pstChnRes->bStart);
    LAB_6000bce0:
        mVar10 = E_MI_SYS_TASK_DROP;
    }
    pMVar3 = MI_SCL_PASS_GetDebugProcfsOps();
    if ((pMVar3 != NULL) && (pMVar3->fpEnqueOutputTask != NULL) )
        (*pMVar3->fpEnqueOutputTask)(pstChnRes,mVar10);
    MI_SCL_PASS_UnLock(pstMainDevRes->devId,(u32)pstInputTask->u16ChnId);
LAB_6000bcfa:
    return mVar10;
}

MI_S32 MI_SCL_PASS_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 MVar1;
    MI_SCL_IMPL_DebugfsOps_t *pMVar2;
    MS_U32 MVar3;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    u32 chnId;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar4;
    MI_SCL_IMPL_DevRes_t *pstMainDevRes = pUsrData;

    chnId = (u32)pstInputTask->u16ChnId;
    pMVar4 = gp_stSclModDbgParams->pstModuleDbgAttr;
    if ((int)(pMVar4->stDevDbgAttr[pstMainDevRes->devId].u32Dbglev << 0x1e) < 0)
        SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x8fb);
    MVar1 = MI_SCL_PASS_Lock(pstMainDevRes->devId,chnId);
    if (MVar1 == 0)
    {
        pstChnRes = g_stSclModRes.stDevRes[pstMainDevRes->devId].pstChnRes[chnId];
        pMVar2 = MI_SCL_PASS_GetDebugProcfsOps();
        if ((pMVar2 != NULL) && (pMVar2->fpCallBackEnterFuncDbg != NULL))
            (*pMVar2->fpCallBackEnterFuncDbg)(&pstChnRes->stChnDbgInfo.stBarierFuncDbg);
        if (pstChnRes->bUseDMA == 1)
        {
            MI_SCL_DRVCFG_WaitDone(pstChnRes,pstMHALCMDQ);
            MI_SCL_DRVCFG_RgnBarrier(pstChnRes,pstInputTask,pstOutputTask,pstMHALCMDQ);
            pstChnRes->bUseDMA = 0;
        }
        else
            DBG_WRN(2316, "no Scl port enable\n");
        MVar3 = pMVar4->u32CMDQDelayTimeNs;
        if (MVar3 != 0)
            (*pstMHALCMDQ->MHAL_CMDQ_CmdDelay)(pstMHALCMDQ,MVar3);
        pMVar2 = MI_SCL_PASS_GetDebugProcfsOps();
        if ((pMVar2 != NULL) && (pMVar2->fpBarrierInputTask != NULL))
            (*pMVar2->fpBarrierInputTask)(pstChnRes);
        MI_SCL_PASS_UnLock(pstMainDevRes->devId,chnId);
        MVar1 = 0;
    }
    else
        MVar1 = 3;
    return MVar1;
}

mi_sys_TaskStatus_e MI_SCL_PASS_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                     MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    mi_sys_TaskStatus_e eRet;

    if (!pstInputTask)
    {
        MI_SYS_Proc_BugOn(2353);
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 2355, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u16ChnId);
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpCallBackEnterFuncDbg)
    {
        pstDebugfsOps->fpCallBackEnterFuncDbg(&pstChnRes->stChnDbgInfo.stCheckInFuncDbg);
    }
    if (_MI_SCL_PASS_IsFrameDone(pstChnRes, pstMHALCMDQ, pstInputTask->u16TaskFence, pstInputTask->pInputTaskDrvPrivData) == TRUE)
    {
        MI_SCL_DRVCFG_RgnNotifyDone(pstChnRes, pstInputTask, NULL);
        eRet = E_MI_SYS_TASK_DONE;
    }
    else
    {
        eRet = E_MI_SYS_TASK_RUNING;
    }
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);

    return eRet;
}

mi_sys_TaskStatus_e MI_SCL_PASS_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = (MI_SCL_IMPL_DevRes_t *)pUsrData;
    MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstDevRes->devId];
    MI_SCL_IMPL_DebugfsOps_t *pstDebugfsOps;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    CamOsTimespec_t stTime;
    MI_U64 u64Time;

    if (!pstInputTask)
    {
        MI_SYS_Proc_BugOn(2392);
    }
    MI_SCL_DBG(pstDevDbgAttr->u32Dbglev, MI_SCL_DEV_DBG_FLOW, 2394, "flow \n");
    if (MI_SCL_PASS_Lock(pstDevRes->devId, pstInputTask->u16ChnId) != MI_SUCCESS)
    {
        return E_MI_SYS_TASK_DROP;
    }
    pstChnRes = MI_SCL_PASS_GET_CHNRES(pstDevRes->devId, pstInputTask->u16ChnId);
    pstDebugfsOps = MI_SCL_PASS_GetDebugProcfsOps();
    if (pstDebugfsOps && pstDebugfsOps->fpDequeInputTask)
    {
        pstDebugfsOps->fpDequeInputTask(pstChnRes, pstInputTask);
    }
    CamOsGetMonotonicTime(&stTime);
    u64Time = MI_SCL_PASS_TIME_US(stTime);
    MI_SCL_DBG(pstChnRes->stChnDbgInfo.u32Dbglev, MI_SCL_CHN_DBG_TASK_TIME, 2406, "scl devid %d, chnid %d, dequeue time %llu, phyaddr %llu\n",
               pstDevRes->devId, pstInputTask->u16ChnId, u64Time, pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0]);
    MI_SCL_PASS_UnLock(pstDevRes->devId, pstInputTask->u16ChnId);

    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e MI_SCL_PASS_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_BOOL MVar1;
    MI_S32 MVar2;
    MI_SCL_IMPL_DebugfsOps_t *pMVar3;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    mi_sys_TaskStatus_e mVar4;
    int iVar5;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar6;
    MI_SCL_IMPL_SourceSelect_e MVar7;

    iVar5 = *(int *)((int)pUsrData + 0xc);
    pMVar6 = gp_stSclModDbgParams->pstModuleDbgAttr;
    if (pstOutputTask == NULL)
        MI_SYS_Proc_BugOn(0x97d);
    if ((int)(pMVar6->stDevDbgAttr[iVar5].u32Dbglev << 0x1e) < 0)
        SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x97f);
    MVar2 = MI_SCL_PASS_Lock(*(MI_U32 *)((int)pUsrData + 0xc),(u32)pstOutputTask->u16ChnId);
    if (MVar2 == 0)
    {
        pstChnRes = g_stSclModRes.stDevRes[*(int *)((int)pUsrData + 0xc)].pstChnRes [pstOutputTask->u16ChnId];
        MVar7 = pstChnRes->eSrcSelect;
        pMVar3 = MI_SCL_PASS_GetDebugProcfsOps();
        if ((pMVar3 != NULL) && (pMVar3->fpCallBackEnterFuncDbg != NULL))
            (*pMVar3->fpCallBackEnterFuncDbg)(&pstChnRes->stChnDbgInfo.stCheckOutFuncDbg);
        MVar1 = _MI_SCL_PASS_IsLowLatencyDone(pstChnRes,pstOutputTask);
        if (MVar1 == 1)
        {
            mVar4 = E_MI_SYS_TASK_PARTIAL_DONE;
        }
        else
        {
            MVar1 = _MI_SCL_PASS_IsFrameDone(pstChnRes,pstMHALCMDQ,pstOutputTask->u16TaskFence, pstOutputTask->pOutputTaskDrvPrivData);
            if (MVar1 == 1)
            {
                MI_SCL_DRVCFG_RgnNotifyDone(pstChnRes,NULL,pstOutputTask);
                if (pMVar6->stDevDbgAttr[iVar5].bDoubleVsyncDrop == 1)
                    MI_SCL_PASS_DvFifoInjecDropFifo(pUsrData,pstChnRes);
                MVar1 = _MI_SCL_PASS_NeedDropTask(pUsrData,pstChnRes,pstOutputTask);
                if (MVar1 == 1)
                {
                    mVar4 = E_MI_SYS_TASK_DROP;
                    DBG_KMSG(2467, "scl irq status %d, drop framefence %d bstart %d\n", g_stSclModRes.stSclIsrAttr[MVar7].eSclIrqStatus, (u32)pstOutputTask->u16TaskFence, (u32)pstChnRes->bStart);
                }
                else
                {
                    mVar4 = E_MI_SYS_TASK_DONE;
                    _MI_SCL_PASS_NeedDropOutputBuff(pUsrData,pstChnRes,pstOutputTask);
                }
            }
            else
                mVar4 = E_MI_SYS_TASK_RUNING;
        }
        pMVar3 = MI_SCL_PASS_GetDebugProcfsOps();
        if ((pMVar3 != NULL) && (pMVar3->fpCheckOutputTask != (void *) 0x0))
            (*pMVar3->fpCheckOutputTask)(pstChnRes,pstOutputTask,mVar4);
        MI_SCL_PASS_UnLock(*(MI_U32 *)((int)pUsrData + 0xc),(u32)pstOutputTask->u16ChnId);
    }
    else
        mVar4 = E_MI_SYS_TASK_DROP;
    return mVar4;
}

mi_sys_TaskStatus_e MI_SCL_PASS_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    u64 uVar1;
    MI_S32 MVar2;
    MI_SCL_IMPL_DebugfsOps_t *pMVar3;
    int iVar4;
    MI_SCL_DEV MVar5;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    CamOsAtomic_t *p0;
    mi_sys_TaskStatus_e mVar6;
    MI_SCL_PORT portId;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar7;
    MI_SYS_BufInfo_t **ppMVar8;
    u32 uVar9;
    s64 lVar10;
    u32 uVar11;
    CamOsTimespec_t stTime1;
    MI_SCL_IMPL_DevRes_t *pstMainDevRes = pUsrData;

    MVar5 = pstMainDevRes->devId;
    pMVar7 = gp_stSclModDbgParams->pstModuleDbgAttr;
    if (pstOutputTask == NULL)
        MI_SYS_Proc_BugOn(0x9cf);
    if ((int)(pMVar7->stDevDbgAttr[MVar5].u32Dbglev << 0x1e) < 0)
        SCL_DBG_PRINT("[%s]:[%d]flow \n", __FUNCTION__, 0x9d1);
    MVar2 = MI_SCL_PASS_Lock(pstMainDevRes->devId,(u32)pstOutputTask->u16ChnId);
    if (MVar2 == 0)
    {
        pstChnRes = g_stSclModRes.stDevRes[pstMainDevRes->devId].pstChnRes[pstOutputTask->u16ChnId];
        pMVar3 = MI_SCL_PASS_GetDebugProcfsOps();
        if ((pMVar3 != NULL) && (pMVar3->fpCallBackEnterFuncDbg != NULL))
            (*pMVar3->fpCallBackEnterFuncDbg)(&pstChnRes->stChnDbgInfo.stDequeFuncDbg);
        p0 = &pstChnRes->stAtomTask;
        iVar4 = CamOsAtomicRead(p0);
        if (iVar4 == 0)
        {
            mVar6 = E_MI_SYS_TASK_DROP;
            DBG_ERR(2523, "atom==0 drop task\n");
        }
        else
        {
            CamOsAtomicDecReturn(p0);
            iVar4 = CamOsAtomicRead(p0);
            if (iVar4 == 0)
                pstChnRes->stChnDbgInfo.u32Atom0Cnt = pstChnRes->stChnDbgInfo.u32Atom0Cnt + 1;
            portId = 0;
            ppMVar8 = pstOutputTask->pastOutputPortBufInfo;
            do
            {
                if (*ppMVar8 != NULL)
                {
                    MI_SCL_DRVCFG_GetQpHistogram(pstChnRes,portId);
                    CamOsGetMonotonicTime(&stTime1);
                    if ((int)(pstChnRes->stChnDbgInfo.u32Dbglev << 0x18) < 0)
                    {
                        uVar11 = (u32) pstOutputTask->pastOutputPortBufInfo[0]->stFrameDataMultiPlane. stSubPlanes[0].phyAddr[1];
                        uVar9 = *(u32 *) ((int)pstOutputTask->pastOutputPortBufInfo[0]->stFrameDataMultiPlane .stSubPlanes[0].phyAddr + 0xc);
                        uVar1 = (u64)(u32)stTime1.nSec;
                        iVar4 = *(u32 *)((char *)&stTime1.nSec + 4) * 1000000;
                        lVar10 = ((s64)(stTime1.nNanoSec) / (s64)(1000));
                        SCL_DBG_PRINT("[%s]:[%d]scl devid %d, chnid %d, dequeue output time %llu, phyaddr %llu\n", __FUNCTION__, 0x9eb, pstMainDevRes->devId, (u32)pstOutputTask->u16ChnId, lVar10 + (((u64)(u32)(iVar4 + (int)(uVar1 * 1000000 >> 0x20)) << 32) | (u32)((int)(uVar1 * 1000000))), (((u64)(u32)(uVar9) << 32) | (u32)(uVar11)));
                    }
                }
                portId = portId + 1;
                ppMVar8 = ppMVar8 + 1;
            } while (portId != 3);
            mVar6 = E_MI_SYS_TASK_DONE;
            _MI_SCL_PASS_SetOutputBufferInfoGradient(pstOutputTask,pstChnRes,0);
            _MI_SCL_PASS_SetPts(pstChnRes,pstOutputTask);
        }
        pMVar3 = MI_SCL_PASS_GetDebugProcfsOps();
        if ((pMVar3 != NULL) && (pMVar3->fpDequeOutputTask != NULL))
            (*pMVar3->fpDequeOutputTask)(pstChnRes,pstOutputTask);
        MI_SCL_PASS_UnLock(pstMainDevRes->devId,(u32)pstOutputTask->u16ChnId);
    }
    else
        mVar6 = E_MI_SYS_TASK_DROP;
    return mVar6;
}

MI_S32 MI_SCL_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;

    DBG_KMSG(0xa05, "input(%d-%d-%d-%d), output(%d-%d-%d-%d), bindtype %d\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u8DevId,
             pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PortId, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8DevId,
             pstChnPeerOutputPort->u16ChnId, pstChnPeerOutputPort->u8PortId, pstBindSetting->u16BindMode);
    if (MI_SCL_CHECK_DevChnCreate(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId) == MI_SUCCESS && !pstChnCurInputPort->u8PortId)
    {
        pstDevRes = &g_stSclModRes.stDevRes[pstChnCurInputPort->u8DevId];
        pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u16ChnId];
        MI_SCL_IMPL_LockChn(pstChnRes);
        if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            if (HAL_SCL_PLATFORM_SupportInputImiEmiMode(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_JPD)
                {
                    DBG_ERR(0xa1d, "Dev%d src%d inbindmodule%d only Support realtime bind from JPD \n", pstDevRes->devId, pstChnRes->eSrcSelect,
                            pstChnPeerOutputPort->eModId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
                pstDevRes->bUsePreDevSram = TRUE;
                pstDevRes->u32UsePreDevSramChnNum++;
            }
            else if (HAL_SCL_PLATFORM_SupportInputIspRealTime(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_ISP && pstChnPeerOutputPort->u8PortId)
                {
                    DBG_ERR(0xa2b, "Dev%d src%d inbindmodule%d port%d only Support realtime bind from ISP port0 \n", pstDevRes->devId,
                            pstChnRes->eSrcSelect, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8PortId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
            }
            else if (HAL_SCL_PLATFORM_SupportInputYuvRealTime(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF)
                {
                    DBG_ERR(0xa37, "Dev%d src%d inbindmodule%d port%d only Support realtime bind from vif port0\n", pstDevRes->devId,
                            pstChnRes->eSrcSelect, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8PortId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
            }
            else if (HAL_SCL_PLATFORM_SupportInputHvpRealTime(pstChnRes->eSrcSelect) == TRUE)
            {
                if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_HVP)
                {
                    DBG_ERR(0xa44, "Dev%d src%d inbindmodule%d port%d only Support realtime HVP\n", pstDevRes->devId, pstChnRes->eSrcSelect,
                            pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8PortId);
                    s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                    goto EXIT;
                }
            }
            else
            {
                DBG_ERR(0xa4e, "Dev%d src%d no support realtime bind \n", pstDevRes->devId, pstChnRes->eSrcSelect);
                s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                goto EXIT;
            }
            pstDevRes->bNeedIndividual = FALSE;
        }
        else if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            if (!HAL_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect))
            {
                DBG_ERR(0xa5a, "Dev%d src%d no support framemode bind \n", pstDevRes->devId, pstChnRes->eSrcSelect);
                s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                goto EXIT;
            }
            pstDevRes->bNeedIndividual = TRUE;
        }
        else if (pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        {
            if (!HAL_SCL_PLATFORM_SupportInputBufferConfig(pstChnRes->eSrcSelect))
            {
                DBG_ERR(0xa66, "Dev%d src%d no support framemode bind \n", pstDevRes->devId, pstChnRes->eSrcSelect);
                s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                goto EXIT;
            }
            if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_LDC)
            {
                DBG_ERR(0xa6e, "Dev%d src%d inbindmodule%d only Support bindmode %d from module %d \n", pstDevRes->devId, pstChnRes->eSrcSelect,
                        pstChnPeerOutputPort->eModId, E_MI_SYS_BIND_TYPE_HW_AUTOSYNC, E_MI_MODULE_ID_LDC);
                s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
                goto EXIT;
            }
            if (!g_stSclModRes.u32BindHwAutoSyncLdc)
            {
                MI_SCL_DRVCFG_SetHwAutoSyncLdcCfg(TRUE);
            }
            g_stSclModRes.u32BindHwAutoSyncLdc++;
            pstDevRes->bNeedIndividual = TRUE;
        }
        else
        {
            DBG_ERR(0xa80, "no support bind mode %d \n", pstBindSetting->u16BindMode);
        }
        for (i = 0; i < pstDevRes->u32MultiDevNum; i++)
        {
            pstSubChnRes =
                g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[i]].devId].pstChnRes[pstChnCurInputPort->u16ChnId];
            CamOsMemcpy(&pstSubChnRes->stInputPortRes[pstChnCurInputPort->u8PortId].stBindModeInfo, pstChnPeerOutputPort, sizeof(mi_sys_BindChnPort_t));
            CamOsMemcpy(&pstSubChnRes->stInputPortRes[pstChnCurInputPort->u8PortId].stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
        }

    EXIT:
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_ERR(0xa91, "dev%d chn%d port%d not support or created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
                pstChnCurInputPort->u8PortId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_ChnRes_t *pstSubChnRes;
    MI_U32 i;

    DBG_KMSG(0xa9e, "input(%d-%d-%d-%d), output(%d-%d-%d-%d)\n", pstChnCurInputPort->eModId, pstChnCurInputPort->u8DevId,
             pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PortId, pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8DevId,
             pstChnPeerOutputPort->u16ChnId, pstChnPeerOutputPort->u8PortId);
    if (MI_SCL_CHECK_DevChnCreate(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId) == MI_SUCCESS && !pstChnCurInputPort->u8PortId)
    {
        pstDevRes = &g_stSclModRes.stDevRes[pstChnCurInputPort->u8DevId];
        pstChnRes = pstDevRes->pstChnRes[pstChnCurInputPort->u16ChnId];
        MI_SCL_IMPL_LockChn(pstChnRes);
        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_JPD)
        {
            if (pstDevRes->u32UsePreDevSramChnNum)
            {
                pstDevRes->u32UsePreDevSramChnNum--;
            }
            if (!pstDevRes->u32UsePreDevSramChnNum)
            {
                pstDevRes->bUsePreDevSram = FALSE;
            }
        }
        else if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_LDC
                 && pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        {
            g_stSclModRes.u32BindHwAutoSyncLdc--;
            if (!g_stSclModRes.u32BindHwAutoSyncLdc)
            {
                MI_SCL_DRVCFG_SetHwAutoSyncLdcCfg(FALSE);
            }
        }
        for (i = 0; i < pstDevRes->u32MultiDevNum; i++)
        {
            pstSubChnRes =
                g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[i]].devId].pstChnRes[pstChnCurInputPort->u16ChnId];
            CamOsMemset(&pstSubChnRes->stInputPortRes[0].stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
            CamOsMemset(&pstSubChnRes->stInputPortRes[0].stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
            pstSubChnRes->stInputPortRes[0].stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        }
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_WRN(0xad3, "dev%d chn%d port%d not support or created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
                pstChnCurInputPort->u8PortId);
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    u8 bVar1;
    u8 u8SclId;
    u16 uVar2;
    MI_BOOL MVar3;
    MI_S32 MVar5;
    u32 uVar6;
    MI_SYS_PixelFormat_e eJpePixel;
    int iVar7;
    u32 uVar8;
    u32 uVar9;
    MI_SCL_IMPL_ChnRes_t *pMVar10;
    MI_SCL_IMPL_ChnRes_t *pstChnnInfo;

    DBG_KMSG(2785, "input(%d-%d-%d-%d), output(%d-%d-%d-%d), bindtype %d\n", pstChnPeerInputPort->eModId, (u32)pstChnPeerInputPort->u8DevId, (u32)pstChnPeerInputPort->u16ChnId, (u32)pstChnPeerInputPort->u8PortId, pstChnCurOutputPort->eModId, (u32)pstChnCurOutputPort->u8DevId, (u32)pstChnCurOutputPort->u16ChnId, (u32)pstChnCurOutputPort->u8PortId, (u32)pstBindSetting->u16BindMode);
    if (((pstBindSetting->u16BindMode < 0x11) && ((int)((0x10110U >> (pstBindSetting->u16BindMode & 0xff)) << 0x1f) < 0)) && (pstChnPeerInputPort->eModId != E_MI_MODULE_ID_VENC))
    {
        DBG_ERR(2798, "port%d peermodule %d only realtime connect to venc\n", (u32)pstChnCurOutputPort->u8PortId, pstChnPeerInputPort->eModId) ;
    }
    MVar5 = MI_SCL_CHECK_DevChnCreateOutPortSupport((u32)pstChnCurOutputPort->u8DevId,(u32)pstChnCurOutputPort->u16ChnId, (u32)pstChnCurOutputPort->u8PortId);
    if (MVar5 == 0)
    {
        uVar8 = (u32)pstChnCurOutputPort->u8DevId;
        pstChnnInfo = g_stSclModRes.stDevRes[uVar8].pstChnRes[pstChnCurOutputPort->u16ChnId];
        MI_SCL_IMPL_LockChn(pstChnnInfo);
        for (uVar9 = 0; uVar9 < g_stSclModRes.stDevRes[uVar8].u32MultiDevNum; uVar9 = uVar9 + 1)
        {
            iVar7 = g_stSclModRes.stDevRes[uVar8].au32SubDevId[uVar9];
            bVar1 = pstChnCurOutputPort->u8PortId;
            pMVar10 = g_stSclModRes.stDevRes[g_stSclModRes.stDevRes[iVar7].devId].pstChnRes [pstChnCurOutputPort->u16ChnId];
            CamOsMemcpy(&pMVar10->stOutputPortRes[bVar1].stBindModeInfo,pstChnPeerInputPort,0xc);
            CamOsMemcpy(&pMVar10->stOutputPortRes[bVar1].stBindSetting,pstBindSetting,10);
            pMVar10->stOutputPortRes[bVar1].u32BindCnt = pMVar10->stOutputPortRes[bVar1].u32BindCnt + 1;
            uVar2 = pstBindSetting->u16BindMode;
            MVar3 = MI_SCL_CHECK_IsOutputRealTimeJpeg((u32)uVar2,pstChnPeerInputPort);
            if (MVar3 == 0)
            {
                MVar3 = MI_SCL_CHECK_IsOutputHWRingH26x((u32)uVar2,pstChnPeerInputPort);
                if (MVar3 != 0)
                {
                    g_stSclModRes.stDevRes[iVar7].u32BindMringH26x = g_stSclModRes.stDevRes[iVar7].u32BindMringH26x + 1;
                    MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF,1);
                }
            }
            else
            {
                u8SclId = pMVar10->stOutputPortRes[bVar1].u8SclId;
                uVar6 = (u32)u8SclId;
                if (uVar6 < 3)
                {
                    eJpePixel = pMVar10->stOutputPortRes[bVar1].stOrigOutPutParam.ePixelFormat;
                    if (((eJpePixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX) || (g_stSclModRes.stJpeEmiLockAttr[uVar6].eLockPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)) && (MVar5 = MI_SCL_CHECK_LockJpeRealTimePixel(u8SclId,eJpePixel), MVar5 != 0))
                        DBG_ERR(2845, "Dev%d chn%d port%d scl%d LockJpeRealTimePixel fail\n", (u32)pstChnCurOutputPort->u8DevId, (u32)pstChnCurOutputPort->u16ChnId, (u32)pstChnCurOutputPort->u8PortId, (u32)pMVar10->stOutputPortRes[bVar1].u8SclId);
                    g_stSclModRes.stJpeEmiLockAttr[uVar6].u32BindRefCnt = g_stSclModRes.stJpeEmiLockAttr[uVar6].u32BindRefCnt + 1;
                }
                else
                    DBG_ERR(2829, "Dev%d chn%d port%d scl%d pixel %d err\n", (u32)pstChnCurOutputPort->u8DevId, (u32)pstChnCurOutputPort->u16ChnId, (u32)pstChnCurOutputPort->u8PortId, (u32)pMVar10->stOutputPortRes[bVar1].u8SclId, pMVar10->stOutputPortRes[bVar1].stOrigOutPutParam.ePixelFormat);
            }
        }
        MI_SCL_IMPL_UnLockChn(pstChnnInfo);
    }
    else
        DBG_ERR(2862, "dev%d chn%d port%d not support or created\n", (u32)pstChnCurOutputPort->u8DevId, (u32)pstChnCurOutputPort->u16ChnId, (u32)pstChnCurOutputPort->u8PortId);
    return 0;
}

MI_S32 MI_SCL_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes;
    MI_SCL_IMPL_OutputRes_t *pstOutputRes;
    MI_SCL_IMPL_ChnRes_t *pstChnRes;
    MI_SCL_IMPL_DevRes_t *pstSubDevRes;
    MI_U32 u32RamSize;
    MI_U32 i;

    DBG_KMSG(0xb3b, "input(%d-%d-%d-%d), output(%d-%d-%d-%d)\n", pstChnPeerInputPort->eModId, pstChnPeerInputPort->u8DevId,
             pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PortId, pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId,
             pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PortId);
    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PortId)
        == MI_SUCCESS)
    {
        pstDevRes = &g_stSclModRes.stDevRes[pstChnCurOutputPort->u8DevId];
        pstChnRes = pstDevRes->pstChnRes[pstChnCurOutputPort->u16ChnId];
        MI_SCL_IMPL_LockChn(pstChnRes);
        for (i = 0; i < pstDevRes->u32MultiDevNum; i++)
        {
            pstSubDevRes = &g_stSclModRes.stDevRes[pstDevRes->au32SubDevId[i]];
            pstOutputRes =
                &g_stSclModRes.stDevRes[pstSubDevRes->devId].pstChnRes[pstChnCurOutputPort->u16ChnId]->stOutputPortRes[pstChnCurOutputPort->u8PortId];
            if (MI_SCL_CHECK_IsOutputRealTimeJpeg(pstOutputRes->stBindSetting.u16BindMode, &pstOutputRes->stBindModeInfo))
            {
                g_stSclModRes.stJpeEmiLockAttr[pstOutputRes->u8SclId].u32BindRefCnt--;
                MI_SCL_CHECK_UnLockJpeRealTimePixel(pstOutputRes->u8SclId);
                if (pstOutputRes->bEnable == TRUE)
                {
                    u32RamSize = 0;
                    MI_SCL_TRANS_GetSclRamSize(pstOutputRes->u16RingLineCnt, pstOutputRes->stOrigOutPutParam.ePixelFormat,
                                               &pstOutputRes->stOrigOutPutParam.stSCLOutputSize, 0, &pstOutputRes->stOutputSizeBufAlign, &u32RamSize);
                    if (pstSubDevRes->u32MaxSclRamSize[pstOutputRes->u8SclId] == u32RamSize)
                    {
                        pstSubDevRes->u32MaxSclRamSize[pstOutputRes->u8SclId] = 0;
                        pstOutputRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                        MI_SCL_PASS_FindSclJpegRamMaxSize(pstSubDevRes->devId, pstChnCurOutputPort->u8PortId);
                    }
                }
            }
            else if (MI_SCL_CHECK_IsOutputHWRingH26x(pstOutputRes->stBindSetting.u16BindMode, pstChnPeerInputPort))
            {
                pstSubDevRes->u32BindMringH26x--;
                MI_SCL_DRVCFG_ClkSetEnable(E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF, FALSE);
            }
            pstOutputRes->u32BindCnt--;
            if (!pstOutputRes->u32BindCnt)
            {
                CamOsMemset(&pstOutputRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
                CamOsMemset(&pstOutputRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
                pstOutputRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                pstOutputRes->stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
            }
        }
        MI_SCL_IMPL_UnLockChn(pstChnRes);
    }
    else
    {
        DBG_WRN(0xb82, "dev%d chn%d port%d not support or created \n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId,
                pstChnCurOutputPort->u8PortId);
    }

    return MI_SUCCESS;
}

#endif
