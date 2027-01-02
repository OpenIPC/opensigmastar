#ifdef MI_SCL_IMPL_C

#define MI_SCL_HVSP_RATIO_1X         0x100000
#define MI_SCL_HVSP_VER_BICUBIC_MAXW 2560

#define MI_SCL_GET_LINE_OFFSET(eFormat, pu32Stride, u32Plane)                                                             \
    (((eFormat) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || (eFormat) == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY                      \
      || (eFormat) == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || (eFormat) == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)                  \
         ? (pu32Stride)[u32Plane] / 2                                                                                     \
         : ((eFormat) == E_MI_SYS_PIXEL_FRAME_ARGB8888 || (eFormat) == E_MI_SYS_PIXEL_FRAME_ABGR8888                      \
            || (eFormat) == E_MI_SYS_PIXEL_FRAME_BGRA8888)                                                                \
               ? (pu32Stride)[u32Plane] / 4                                                                               \
               : ((eFormat) == E_MI_SYS_PIXEL_FRAME_RGB565)                                                               \
                     ? (pu32Stride)[u32Plane] / 2                                                                         \
                     : ((eFormat) == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || (eFormat) == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR) \
                           ? ((u32Plane) == 0 ? (pu32Stride)[0] : (pu32Stride)[u32Plane] * 2)                             \
                           : (pu32Stride)[u32Plane])

typedef enum
{
    E_MI_SCL_DRVGETCFG_HVSP_VER = 0,
    E_MI_SCL_DRVGETCFG_HVSP_HOR = 7,
} MI_SCL_DRVGETCFG_HvspDir_e;

void MI_SCL_DRVGETCFG_DdaCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    MI_SCL_IMPL_ModDbgParams_t *pMVar4;
    MI_BOOL MVar5;
    u32 uVar6;
    MI_U32 MVar7;
    MI_U16 MVar8;
    u16 uVar10;
    u32 uVar11;
    MI_BOOL bVar12;
    u64 uVar13;

    pMVar4 = gp_stSclModDbgParams;
    if (enPortId < E_MHAL_SCL_OUTPUT_PORT2)
    {
        uVar11 = 0x780;
    }
    else
        uVar11 = 0x3c0;
    if (pstCtx->astHalPipeRes[enPortId].stAttr.bCropEn == 0)
    {
        uVar1 = pstCtx->astHalPipeRes[10].stAttr.stSize.u16Width;
        uVar10 = pstCtx->astHalPipeRes[10].stAttr.stSize.u16Height;
    }
    else
    {
        uVar1 = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Width;
        uVar10 = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Height;
    }
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInW = uVar1;
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInH = uVar10;
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW = uVar1;
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH = uVar10;
    uVar2 = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width;
    uVar3 = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height;
    if (pMVar4->pstModuleDbgAttr->au8Func[3] != 0)
    {
        if ((pstCtx->astHalPipeRes[enPortId].stAttr.eMhalFilterType < E_MHAL_VPE_SCL_FILTER_BICUBIC) && ((g_stSclModRes.au32FilterTblState[enPortId] & 2) == 0))
        {
            uVar13 = CamOsMathDivU64((u64)(((u64)(u16)(uVar1 >> 0xc) << 32) | (u32)((u32)uVar1 << 0x14)), (u64)uVar2,NULL);
            uVar6 = ((int)((u32)gp_stSclModDbgParams->pstModuleDbgAttr->au8Func[4] << 0x14) / (int)((u32)gp_stSclModDbgParams->pstModuleDbgAttr->au8Func[5]));
            if (uVar6 < (u32)uVar13)
                pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW = uVar2;
            uVar13 = CamOsMathDivU64((u64)(((u64)(u16)(uVar10 >> 0xc) << 32) | (u32)((u32)uVar10 << 0x14)), (u64)uVar3,NULL);
            uVar6 = ((int)((u32)gp_stSclModDbgParams->pstModuleDbgAttr->au8Func[6] << 0x14) / (int)((u32)gp_stSclModDbgParams->pstModuleDbgAttr->au8Func[7]));
            bVar12 = uVar6 < (u32)uVar13;
            if (bVar12)
                pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH = uVar3;
        }
        pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bDdaLineBufMd = 0;
        if ((u32)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH < (u32)uVar10)
        {
            MVar5 = HAL_SCL_PLATFORM_SupportDDALineBufMd();
            if (MVar5 == 0)
            {
                uVar11 = uVar11 >> 1;
            }
            else
                pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bDdaLineBufMd = 1;
        }
        else if ((pstCtx->astHalPipeRes[enPortId].stAttr.eMhalFilterType < E_MHAL_VPE_SCL_FILTER_BICUBIC ) && (-1 < (int)(g_stSclModRes.au32FilterTblState[enPortId] << 0x1e)))
            uVar11 = uVar11 << 1;
    }
    uVar1 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW;
    uVar10 = (u16)uVar11;
    if (uVar1 <= uVar11)
        uVar10 = uVar1;
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW = uVar10;
    pMVar4 = gp_stSclModDbgParams;
    MVar7 = gp_stSclModDbgParams->pstModuleDbgAttr->u32DdaOutW;
    if (MVar7 != 0)
        uVar10 = (u16)MVar7;
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW = uVar10;
    MVar7 = pMVar4->pstModuleDbgAttr->u32DdaOutH;
    if (MVar7 == 0)
    {
        MVar8 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH;
    }
    else
        MVar8 = (MI_U16)MVar7;
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH = MVar8;
    DBG_INFO(107, " Port [%d] Size [%d, %d]\n", enPortId, (u32)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW, (u32)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH);
}

static MI_BOOL _MI_SCL_DRVGETCFG_HvspEn(MHalVpeDmaPort_e enPortId, HAL_SCL_CHIP_HvspSramDumpType_e enType, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 MVar1;
    MI_U16 MVar2;

    if (enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
    {
        MVar1 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW;
        MVar2 = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width;
    }
    else
    {
        MVar1 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH;
        MVar2 = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height;
    }
    if ((MVar1 == MVar2) && (pstCtx->astHalPipeRes[enPortId].stAttr.eMhalFilterType < E_MHAL_VPE_SCL_FILTER_BICUBIC))
        return (MI_BOOL)((g_stSclModRes.au32FilterTblState[enPortId] << 0x1e) >> 0x1f);
    return 1;
}

static MI_U8 _MI_SCL_DRVGETCFG_HvspFixedTblId(MHalVpeDmaPort_e enPortId, HAL_SCL_CHIP_HvspSramDumpType_e enType, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U8 MVar1;
    u32 uVar2;

    if (enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
    {
        uVar2 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspHRatio;
    }
    else
        uVar2 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspVRatio;
    if (uVar2 < 0x80000)
        return 1;
    if (uVar2 < 0xaaaaa)
        return 2;
    if (uVar2 < 0x100000)
        return 3;
    if (uVar2 < 0x140000)
        return 5;
    if (uVar2 < 0x155555)
    {
        MVar1 = 6;
    }
    else
        MVar1 = '\a';
    return MVar1;
}

void MI_SCL_DRVGETCFG_HvspCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u16 uVar1;
    MI_BOOL MVar2;
    MI_U8 MVar3;
    MHalVpeSclFilter_e MVar4;
    u16 uVar5;
    u16 uVar6;
    u32 uVar7;
    int iVar8;
    MI_BOOL bVar9;
    u64 uVar10;

    uVar5 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW;
    uVar10 = CamOsMathDivU64((u64)(((u64)(u16)(uVar5 >> 0xc) << 32) | (u32)((u32)uVar5 << 0x14)), (u64)pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width, NULL);
    uVar5 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH;
    uVar1 = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height;
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspHRatio = (MI_U32)uVar10;
    uVar10 = CamOsMathDivU64((u64)(((u64)(u16)(uVar5 >> 0xc) << 32) | (u32)((u32)uVar5 << 0x14)),(u64)uVar1, NULL);
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspVRatio = (MI_U32)uVar10;
    MVar2 = _MI_SCL_DRVGETCFG_HvspEn(enPortId,E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H,pstCtx);
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn = MVar2;
    MVar2 = _MI_SCL_DRVGETCFG_HvspEn(enPortId,E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V,pstCtx);
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bLineBufMd = 0;
    uVar7 = g_stSclModRes.au32FilterTblState[enPortId];
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn = MVar2;
    if ((uVar7 & 2) == 0)
    {
        MVar4 = pstCtx->astHalPipeRes[enPortId].stAttr.eMhalFilterType;
        MVar2 = 0;
        if (MVar4 == E_MHAL_VPE_SCL_FILTER_SELFDEFINED)
        {
        LAB_600033b4:
            pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHFixedTblEn = MVar2;
            pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVFixedTblEn = MVar2;
            uVar6 = 0x101;
        }
        else
        {
            if (MVar4 != E_MHAL_VPE_SCL_FILTER_BILINEAR)
            {
                MVar2 = 1;
                goto LAB_600033b4;
            }
            pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHFixedTblEn = 0;
            pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVFixedTblEn = 0;
            uVar6 = 0;
        }
        pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHBicubicEn = (s8)uVar6;
        pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVBicubicEn = (s8)((u16)uVar6 >> 8);
        goto LAB_60003308;
    }
    uVar5 = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width;
    MVar2 = g_stSclModRes.abForceUp[enPortId];
    uVar1 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW;
    if (MVar2 == 0)
    {
        if (uVar5 <= uVar1)
            goto LAB_600032b4;
    LAB_600032c6:
        iVar8 = (int)pstCtx->stInputPortRes + enPortId * 100 + -0x28;
        *(u8 *)(iVar8 + 0xe50) = 1;
    }
    else
    {
        if (uVar5 < uVar1)
            goto LAB_600032c6;
    LAB_600032b4:
        iVar8 = (int)pstCtx->stInputPortRes + enPortId * 100 + -0x28;
        *(u8 *)(iVar8 + 0xe50) = 0;
    }
    *(u8 *)(iVar8 + 0xe54) = 1;
    uVar5 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH;
    uVar1 = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height;
    if (MVar2 == 0)
    {
        if (uVar1 <= uVar5)
            goto LAB_600032e8;
    LAB_600032fa:
        iVar8 = (int)pstCtx->stInputPortRes + enPortId * 100 + -0x28;
        *(u8 *)(iVar8 + 0xe52) = 1;
    }
    else
    {
        if (uVar1 < uVar5)
            goto LAB_600032fa;
    LAB_600032e8:
        iVar8 = (int)pstCtx->stInputPortRes + enPortId * 100 + -0x28;
        *(u8 *)(iVar8 + 0xe52) = 0;
    }
    *(u8 *)(iVar8 + 0xe55) = 1;
LAB_60003308:
    if (enPortId < E_MHAL_SCL_OUTPUT_PORT2)
    {
        uVar5 = 0x780;
    }
    else
        uVar5 = 0x3c0;
    if (uVar5 < pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW)
    {
        pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVFixedTblEn = 0;
        pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVBicubicEn = 0;
        pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bLineBufMd = 1;
    }
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHFixedTblEn != 0)
    {
        MVar3 = _MI_SCL_DRVGETCFG_HvspFixedTblId(enPortId,E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H,pstCtx);
        pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u8HvspHFixedTblId = MVar3;
    }
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVFixedTblEn != 0)
    {
        MVar3 = _MI_SCL_DRVGETCFG_HvspFixedTblId(enPortId,E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V,pstCtx);
        pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u8HvspVFixedTblId = MVar3;
    }
    if ((pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspHRatio == 0x100000) && (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspVRatio == 0x100000))
    {
        bVar9 = gp_stSclModDbgParams->pstModuleDbgAttr->u8HvspBypassEn == 1;
    }
    else
        bVar9 = 0;
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspBypassEn = bVar9;
    pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bVspBypassEn = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bDdaLineBufMd;
}

void MI_SCL_DRVGETCFG_BufCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u16 uVar1;
    MI_SYS_PixelFormat_e MVar2;
    int iVar3;
    MHalVpeSclOutputPortBufferConfig_t *pMVar4;
    MHalVpeSclOutputPortBufferConfig_t *pMVar5;
    int iVar6;
    u32 uVar7;
    int iVar8;
    int iVar9;
    MI_U32 *pMVar10;
    MHalVpeSclOutputBufferConfig_t *pMVar11;
    u32 uVar12;
    short sVar13;
    u32 uVar14;

    pMVar11 = pstCtx->pstSclOutBuffConfig;
    CamOsMemset(pMVar11->stCfg[enPortId].stBufferInfo.u32StartMirrorAddrShift,0,0xc);
    pMVar5 = pMVar11->stCfg + enPortId;
    if (pstCtx->astHalPipeRes[enPortId].stAttr.bFlip == 0)
        goto LAB_600034ac;
    MVar2 = pstCtx->astHalPipeRes[enPortId].stAttr.eFormat;
    uVar14 = pMVar5->stBufferInfo.u32Stride[0] * (pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height - 1);
    uVar12 = (u32)pMVar5->stBufferInfo.u64PhyAddr[0];
    iVar6 = uVar12 + uVar14;
    iVar8 = *(int *)((int)pMVar5->stBufferInfo.u64PhyAddr + 4) + (u32)((u32)(uVar12) + (u32)(uVar14) < (u32)(uVar12));
    if (MVar2 < E_MI_SYS_PIXEL_FRAME_FBC_420)
    {
        if (E_MI_SYS_PIXEL_FRAME_I8 < MVar2)
        {
            switch (MVar2)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                    *(int *)pMVar5->stBufferInfo.u64PhyAddr = iVar6;
                    *(int *)((int)pMVar5->stBufferInfo.u64PhyAddr + 4) = iVar8;
                    pMVar4 = pMVar11->stCfg + enPortId;
                    uVar12 = pMVar4->stBufferInfo.u32Stride[1] * (pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height - 1);
                    goto LAB_600035cc;
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
                    goto LAB_600035ae;
                default:
                    goto LAB_60003458;
                case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                    *(int *)pMVar5->stBufferInfo.u64PhyAddr = iVar6;
                    *(int *)((int)pMVar5->stBufferInfo.u64PhyAddr + 4) = iVar8;
                    pMVar4 = pMVar11->stCfg + enPortId;
                    uVar14 = pMVar4->stBufferInfo.u32Stride[1] * (pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height - 1);
                    uVar12 = (u32)pMVar4->stBufferInfo.u64PhyAddr[1];
                    iVar6 = *(int *)((int)pMVar4->stBufferInfo.u64PhyAddr + 0xc);
                    *(u32 *)(pMVar4->stBufferInfo.u64PhyAddr + 1) = uVar12 + uVar14;
                    *(u32 *)((int)pMVar4->stBufferInfo.u64PhyAddr + 0xc) = iVar6 + (u32)((u32)(uVar12) + (u32)(uVar14) < (u32)(uVar12));
                    uVar12 = pMVar4->stBufferInfo.u32Stride[2] * (pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height - 1);
                    break;
                case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                    *(int *)pMVar5->stBufferInfo.u64PhyAddr = iVar6;
                    *(int *)((int)pMVar5->stBufferInfo.u64PhyAddr + 4) = iVar8;
                    pMVar4 = pMVar11->stCfg + enPortId;
                    uVar14 = pMVar4->stBufferInfo.u32Stride[1] * ((pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height >> 1) - 1);
                    uVar12 = (u32)pMVar4->stBufferInfo.u64PhyAddr[1];
                    iVar6 = *(int *)((int)pMVar4->stBufferInfo.u64PhyAddr + 0xc);
                    *(u32 *)(pMVar4->stBufferInfo.u64PhyAddr + 1) = uVar12 + uVar14;
                    *(u32 *)((int)pMVar4->stBufferInfo.u64PhyAddr + 0xc) = iVar6 + (u32)((u32)(uVar12) + (u32)(uVar14) < (u32)(uVar12));
                    uVar12 = pMVar4->stBufferInfo.u32Stride[2] * ((pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height >> 1) - 1);
            }
            uVar14 = (u32)pMVar4->stBufferInfo.u64PhyAddr[2];
            iVar6 = *(int *)((int)pMVar4->stBufferInfo.u64PhyAddr + 0x14);
            *(u32 *)(pMVar4->stBufferInfo.u64PhyAddr + 2) = uVar14 + uVar12;
            *(u32 *)((int)pMVar4->stBufferInfo.u64PhyAddr + 0x14) = iVar6 + (u32)((u32)(uVar14) + (u32)(uVar12) < (u32)(uVar14)) ;
            goto LAB_600034ac;
        }
    }
    else if (MVar2 == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
    LAB_600035ae:
        *(int *)pMVar5->stBufferInfo.u64PhyAddr = iVar6;
        *(int *)((int)pMVar5->stBufferInfo.u64PhyAddr + 4) = iVar8;
        pMVar4 = pMVar11->stCfg + enPortId;
        uVar12 = pMVar4->stBufferInfo.u32Stride[1] * ((pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height >> 1) - 1);
    LAB_600035cc:
        uVar14 = (u32)pMVar4->stBufferInfo.u64PhyAddr[1];
        iVar6 = *(int *)((int)pMVar4->stBufferInfo.u64PhyAddr + 0xc);
        *(u32 *)(pMVar4->stBufferInfo.u64PhyAddr + 1) = uVar14 + uVar12;
        *(u32 *)((int)pMVar4->stBufferInfo.u64PhyAddr + 0xc) = iVar6 + (u32)((u32)(uVar14) + (u32)(uVar12) < (u32)(uVar14));
        goto LAB_600034ac;
    }
LAB_60003458:
    *(int *)pMVar5->stBufferInfo.u64PhyAddr = iVar6;
    *(int *)((int)pMVar5->stBufferInfo.u64PhyAddr + 4) = iVar8;
LAB_600034ac:
    if (pstCtx->astHalPipeRes[enPortId].stAttr.bMirror != 0)
    {
        uVar12 = (u32)pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width;
        sVar13 = 0;
        pMVar10 = pMVar11->stCfg[enPortId].stBufferInfo.u32Stride;
        pMVar4 = pMVar5;
        do
        {
            if (*pMVar10 != 0)
            {
                switch (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat)
                {
                    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                        uVar14 = ((uVar12 + 7) & 0xfffffff8) << 1;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                    case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                    case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                        uVar14 = ((uVar12 + 3) & 0xfffffffc) << 2;
                        break;
                    default:
                        uVar14 = (uVar12 + 0xf) & 0xfffffff0;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                    case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                        uVar14 = (uVar12 + 0x1f) & 0xffffffe0;
                        if (sVar13 != 0)
                            uVar14 = (uVar12 + 0x1f) >> 1 & 0x7ffffff0;
                }
                uVar7 = (u32)pMVar4->stBufferInfo.u64PhyAddr[0];
                iVar6 = *(int *)((int)pMVar4->stBufferInfo.u64PhyAddr + 4);
                *(u32 *)pMVar4->stBufferInfo.u64PhyAddr = uVar7 + (uVar14 - 1);
                *(u32 *)((int)pMVar4->stBufferInfo.u64PhyAddr + 4) = iVar6 + (u32)((u32)(uVar7) + (u32)(uVar14 - 1) < (u32)(uVar7));
                pMVar10[-3] = uVar14;
            }
            sVar13 = sVar13 + 1;
            pMVar4 = (MHalVpeSclOutputPortBufferConfig_t *)(pMVar4->stBufferInfo.u64PhyAddr + 1);
            pMVar10 = pMVar10 + 1;
        } while (sVar13 != 3);
    }
    iVar8 = (int)pstCtx->stInputPortRes + enPortId * 100 + -0x28;
    iVar9 = 0;
    *(MI_BOOL *)(iVar8 + 0xe5c) = pMVar11->stCfg[enPortId].stBufferInfo.u32Stride[0] != (u32)*(u16 *)(iVar8 + 0xe0e);
    iVar6 = iVar8;
    do
    {
        iVar3 = *(int *)(iVar8 + 0xe1c);
        if ((iVar3 == 0) || (iVar3 - 0xeU < 3))
        {
            uVar1 = (u16)(pMVar5->stBufferInfo.u32Stride[0] >> 1);
        }
        else if (iVar3 - 1U < 3)
        {
            uVar1 = (u16)(pMVar5->stBufferInfo.u32Stride[0] >> 2);
        }
        else if (iVar3 - 0x11U < 2)
        {
            if (iVar9 == 0)
            {
                uVar1 = (u16)pMVar11->stCfg[enPortId].stBufferInfo.u32Stride[0];
            }
            else
                uVar1 = (u16)(pMVar5->stBufferInfo.u32Stride[0] << 1);
        }
        else
            uVar1 = (u16)pMVar5->stBufferInfo.u32Stride[0];
        iVar9 = iVar9 + 1;
        *(u16 *)(iVar6 + 0xe5e) = uVar1;
        pMVar5 = (MHalVpeSclOutputPortBufferConfig_t *)((int)pMVar5->stBufferInfo.u64PhyAddr + 4);
        iVar6 = iVar6 + 2;
    } while (iVar9 != 3);
    pMVar5 = pMVar11->stCfg + enPortId;
    DBG_INFO(413, "Port [%d] Buf addr [%llx %llx %llx] LnOffsetEn [%d] LnOffset [%d %d %d]\n", enPortId, pMVar5->stBufferInfo.u64PhyAddr[0], pMVar5->stBufferInfo.u64PhyAddr[1], pMVar5->stBufferInfo.u64PhyAddr[2], (u32)pstCtx->astHalPipeRes[enPortId].stLineOffset.bEn, (u32)pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[0], (u32)pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[1], (u32)pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[2]);
}

#endif
