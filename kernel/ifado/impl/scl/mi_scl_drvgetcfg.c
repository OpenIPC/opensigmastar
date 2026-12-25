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

static MI_BOOL _MI_SCL_DRVGETCFG_GetHvspEn(MHalVpeDmaPort_e enPortId, MI_SCL_DRVGETCFG_HvspDir_e enDir, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[enPortId];
    MI_U16 u16InSize;
    MI_U16 u16OutSize;

    if (enDir == E_MI_SCL_DRVGETCFG_HVSP_HOR)
    {
        u16InSize = pstPipeRes->stDdaHvspCfg.u16DdaOutW;
        u16OutSize = pstPipeRes->stAttr.stSize.u16Width;
    }
    else
    {
        u16InSize = pstPipeRes->stDdaHvspCfg.u16DdaOutH;
        u16OutSize = pstPipeRes->stAttr.stSize.u16Height;
    }

    if (u16InSize == u16OutSize && pstPipeRes->stAttr.eMhalFilterType <= E_MHAL_VPE_SCL_FILTER_BILINEAR)
    {
        return (g_stSclModRes.au32FilterTblState[enPortId] & 0x2) ? TRUE : FALSE;
    }

    return TRUE;
}

static MI_U8 _MI_SCL_DRVGETCFG_GetHvspFixedTblId(MHalVpeDmaPort_e enPortId, MI_SCL_DRVGETCFG_HvspDir_e enDir, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[enPortId];
    MI_U32 u32Ratio;

    if (enDir == E_MI_SCL_DRVGETCFG_HVSP_HOR)
    {
        u32Ratio = pstPipeRes->stDdaHvspCfg.u32HvspHRatio;
    }
    else
    {
        u32Ratio = pstPipeRes->stDdaHvspCfg.u32HvspVRatio;
    }

    if (u32Ratio < 0x80000)
    {
        return 1;
    }
    else if (u32Ratio < 0xAAAAA)
    {
        return 2;
    }
    else if (u32Ratio < 0x100000)
    {
        return 3;
    }
    else if (u32Ratio < 0x140000)
    {
        return 5;
    }
    else if (u32Ratio < 0x155555)
    {
        return 6;
    }

    return 7;
}

void MI_SCL_DRVGETCFG_GetDdaCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[enPortId];
    MI_U16 u16Width;
    MI_U16 u16Height;

    if (pstPipeRes->stAttr.bCropEn)
    {
        u16Width = pstPipeRes->stAttr.stPreCrop.u16Width;
        u16Height = pstPipeRes->stAttr.stPreCrop.u16Height;
    }
    else
    {
        u16Width = pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Width;
        u16Height = pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Height;
    }
    pstPipeRes->stDdaHvspCfg.u16DdaInW = u16Width;
    pstPipeRes->stDdaHvspCfg.u16DdaInH = u16Height;
    pstPipeRes->stDdaHvspCfg.u16DdaOutW = u16Width;
    pstPipeRes->stDdaHvspCfg.u16DdaOutH = u16Height;
}

void MI_SCL_DRVGETCFG_GetHvspCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[enPortId];
    MHalVpeDdaHvspConfig_t *pstCfg = &pstPipeRes->stDdaHvspCfg;

    pstCfg->u32HvspHRatio = CamOsMathDivU64((MI_U64)pstCfg->u16DdaOutW << 20, pstPipeRes->stAttr.stSize.u16Width, NULL);
    pstCfg->u32HvspVRatio = CamOsMathDivU64((MI_U64)pstCfg->u16DdaOutH << 20, pstPipeRes->stAttr.stSize.u16Height, NULL);
    pstCfg->bHvspHEn = _MI_SCL_DRVGETCFG_GetHvspEn(enPortId, E_MI_SCL_DRVGETCFG_HVSP_HOR, pstChnRes);
    pstCfg->bHvspVEn = _MI_SCL_DRVGETCFG_GetHvspEn(enPortId, E_MI_SCL_DRVGETCFG_HVSP_VER, pstChnRes);
    pstCfg->bLineBufMd = FALSE;

    if (g_stSclModRes.au32FilterTblState[enPortId] & 0x2)
    {
        if ((g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Width < pstCfg->u16DdaOutW)
            || (!g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Width > pstCfg->u16DdaOutW))
        {
            pstCfg->bHvspHFixedTblEn = TRUE;
            pstCfg->bHvspHBicubicEn = TRUE;
        }
        else
        {
            pstCfg->bHvspHFixedTblEn = FALSE;
            pstCfg->bHvspHBicubicEn = TRUE;
        }
        if ((g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Height < pstCfg->u16DdaOutH)
            || (!g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Height > pstCfg->u16DdaOutH))
        {
            pstCfg->bHvspVFixedTblEn = TRUE;
            pstCfg->bHvspVBicubicEn = TRUE;
        }
        else
        {
            pstCfg->bHvspVFixedTblEn = FALSE;
            pstCfg->bHvspVBicubicEn = TRUE;
        }
    }
    else if (pstPipeRes->stAttr.eMhalFilterType == E_MHAL_VPE_SCL_FILTER_SELFDEFINED)
    {
        pstCfg->bHvspHFixedTblEn = FALSE;
        pstCfg->bHvspVFixedTblEn = FALSE;
        pstCfg->bHvspHBicubicEn = TRUE;
        pstCfg->bHvspVBicubicEn = TRUE;
    }
    else if (pstPipeRes->stAttr.eMhalFilterType == E_MHAL_VPE_SCL_FILTER_BILINEAR)
    {
        pstCfg->bHvspHFixedTblEn = FALSE;
        pstCfg->bHvspVFixedTblEn = FALSE;
        pstCfg->bHvspHBicubicEn = FALSE;
        pstCfg->bHvspVBicubicEn = FALSE;
    }
    else
    {
        pstCfg->bHvspHFixedTblEn = TRUE;
        pstCfg->bHvspVFixedTblEn = TRUE;
        pstCfg->bHvspHBicubicEn = TRUE;
        pstCfg->bHvspVBicubicEn = TRUE;
    }

    if (pstCfg->u16DdaOutW > MI_SCL_HVSP_VER_BICUBIC_MAXW)
    {
        pstCfg->bHvspVFixedTblEn = FALSE;
        pstCfg->bHvspVBicubicEn = FALSE;
        pstCfg->bLineBufMd = TRUE;
    }
    if (pstCfg->bHvspHFixedTblEn)
    {
        pstCfg->u8HvspHFixedTblId = _MI_SCL_DRVGETCFG_GetHvspFixedTblId(enPortId, E_MI_SCL_DRVGETCFG_HVSP_HOR, pstChnRes);
    }
    if (pstCfg->bHvspVFixedTblEn)
    {
        pstCfg->u8HvspVFixedTblId = _MI_SCL_DRVGETCFG_GetHvspFixedTblId(enPortId, E_MI_SCL_DRVGETCFG_HVSP_VER, pstChnRes);
    }
    pstCfg->bHvspBypassEn = (pstCfg->u32HvspHRatio == MI_SCL_HVSP_RATIO_1X && pstCfg->u32HvspVRatio == MI_SCL_HVSP_RATIO_1X)
                                ? gp_stSclModDbgParams->pstModuleDbgAttr->u8HvspBypassEn == TRUE
                                : FALSE;
    pstCfg->bVspBypassEn = pstCfg->bDdaLineBufMd;
}

void MI_SCL_DRVGETCFG_GetBufCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[enPortId];
    MHalVideoBufferInfo_t *pstBufInfo = &pstChnRes->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo;
    MI_U32 i;

    CamOsMemset(pstBufInfo->u32StartMirrorAddrShift, 0, sizeof(pstBufInfo->u32StartMirrorAddrShift));
    if (enPortId != E_MHAL_SCL_OUTPUT_PORT2 && pstPipeRes->stAttr.bFlip)
    {
        pstBufInfo->u64PhyAddr[0] += pstBufInfo->u32Stride[0] * (pstPipeRes->stAttr.stSize.u16Height - 1);
        switch (pstPipeRes->stAttr.eFormat)
        {
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                pstBufInfo->u64PhyAddr[1] += pstBufInfo->u32Stride[1] * (pstPipeRes->stAttr.stSize.u16Height - 1);
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
            case E_MI_SYS_PIXEL_FRAME_GRAY8:
                pstBufInfo->u64PhyAddr[1] += pstBufInfo->u32Stride[1] * ((pstPipeRes->stAttr.stSize.u16Height >> 1) - 1);
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                pstBufInfo->u64PhyAddr[1] += pstBufInfo->u32Stride[1] * (pstPipeRes->stAttr.stSize.u16Height - 1);
                pstBufInfo->u64PhyAddr[2] += pstBufInfo->u32Stride[2] * (pstPipeRes->stAttr.stSize.u16Height - 1);
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                pstBufInfo->u64PhyAddr[1] += pstBufInfo->u32Stride[1] * ((pstPipeRes->stAttr.stSize.u16Height >> 1) - 1);
                pstBufInfo->u64PhyAddr[2] += pstBufInfo->u32Stride[2] * ((pstPipeRes->stAttr.stSize.u16Height >> 1) - 1);
                break;
            default:
                break;
        }
    }

    pstPipeRes->stLineOffset.bEn = pstBufInfo->u32Stride[0] != pstPipeRes->stAttr.stSize.u16Width;
    for (i = 0; i < 3; i++)
    {
        pstPipeRes->stLineOffset.u16Val[i] = MI_SCL_GET_LINE_OFFSET(pstPipeRes->stAttr.eFormat, pstBufInfo->u32Stride, i);
    }
    DBG_INFO(422, "Port [%d] Buf addr [%llx %llx %llx] LnOffsetEn [%d] LnOffset [%d %d %d]\n", enPortId, pstBufInfo->u64PhyAddr[0],
             pstBufInfo->u64PhyAddr[1], pstBufInfo->u64PhyAddr[2], pstPipeRes->stLineOffset.bEn, pstPipeRes->stLineOffset.u16Val[0],
             pstPipeRes->stLineOffset.u16Val[1], pstPipeRes->stLineOffset.u16Val[2]);
}

#endif
