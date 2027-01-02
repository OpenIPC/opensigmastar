
#define ACE_ENABLE_HUE_256_STEP 0x04
#define DISP_DBG_LEVEL_COLOR        0x00000010
#define HAL_DISP_COLOR_PATH_MAX 1
#define HAL_DISP_DEVICE_MAX    1
#ifdef HAL_DISP_C

HAL_DISP_COLOR_Config_t g_tColorCfg[1][1];


MI_S16 g_stSDTVYuv2rgb[3][3] = {{1634, 1192}, {-833, 1192, -400}, {0, 1192, 2066}};


MI_S16 g_stHDTVYuv2rgb[3][3] = {{1836, 1192}, {-547, 1192, -218}, {0, 1192, 2166}};


MI_S16 g_stByPassYuv2rgb[3][3] = {{1024}, {0, 1024}, {0, 0, 1024}};

static MI_S16 _HAL_DISP_COLOR_CalSine(MI_U16 u16Hue, MI_U8 b256Step)
{
    MI_S16 s16Ret;
    MI_S16 tHueToSine100[101] = {
        784, 772, 760, 748, 736, 724, 711, 698, 685, 671, 658, 644, 630, 616, 601, 587, 572, 557, 542, 527,
        511, 496, 480, 464, 448, 432, 416, 400, 383, 366, 350, 333, 316, 299, 282, 265, 247, 230, 212, 195,
        177, 160, 142, 124, 107, 89, 71, 53, 35, 17, 0, -17, -35, -53, -71, -89, -107, -124, -142, -160, -177,
        -195, -212, -230, -247, -265, -282, -299, -316, -333, -350, -366, -383, -400, -416, -432, -448, -464,
        -480, -496, -512, -527, -542, -557, -572, -587, -601, -616, -630, -644, -658, -671, -685, -698, -711,
        -724, -736, -748, -760, -772, -784,
    };
    MI_S16 tHueToSine256[257] = {
        806, 817, 828, 838, 848, 858, 868, 877, 886, 895, 904, 912, 920, 928, 935, 942, 949, 955, 962, 968,
        973, 979, 984, 989, 993, 997, 1001, 1005, 1008, 1011, 1014, 1016, 1018, 1020, 1021, 1022, 1023, 1023,
        1023, 1023, 1023, 1022, 1021, 1020, 1018, 1016, 1014, 1011, 1008, 1005, 1001, 997, 993, 989, 984, 979,
        973, 968, 962, 955, 949, 942, 935, 928, 920, 912, 904, 895, 886, 877, 868, 858, 848, 838, 828, 817,
        806, 795, 784, 772, 760, 748, 736, 724, 711, 698, 685, 671, 658, 644, 630, 616, 601, 587, 572, 557,
        542, 527, 511, 496, 480, 464, 448, 432, 416, 400, 383, 366, 350, 333, 316, 299, 282, 265, 247, 230,
        212, 195, 177, 160, 142, 124, 107, 89, 71, 53, 35, 17, 0, -17, -35, -53, -71, -89, -107, -124, -142,
        -160, -177, -195, -212, -230, -247, -265, -282, -299, -316, -333, -350, -366, -383, -400, -416, -432,
        -448, -464, -480, -496, -511, -527, -542, -557, -572, -587, -601, -616, -630, -644, -658, -671, -685,
        -698, -711, -724, -736, -748, -760, -772, -784, -795, -806, -817, -828, -838, -848, -858, -868, -877,
        -886, -895, -904, -912, -920, -928, -935, -942, -949, -955, -962, -968, -973, -979, -984, -989, -993,
        -997, -1001, -1005, -1008, -1011, -1014, -1016, -1018, -1020, -1021, -1022, -1023, -1023, -1023,
        -1023, -1023, -1022, -1021, -1020, -1018, -1016, -1014, -1011, -1008, -1005, -1001, -997, -993, -989,
        -984, -979, -973, -968, -962, -955, -949, -942, -935, -928, -920, -912, -904, -895, -886, -877, -868,
        -858, -848, -838, -828, -817, -806,
    };

    if (b256Step)
    {
        s16Ret = tHueToSine256[u16Hue];
    }
    else
    {
        if (u16Hue > 100)
        {
            u16Hue = 100;
        }
        s16Ret = tHueToSine100[u16Hue];
    }
    return s16Ret;
}

static MI_S16 _HAL_DISP_COLOR_CalCosine(MI_U16 u16Hue, MI_U8 b256Step)
{
    MI_S16 s16Ret;
    MI_S16 tHueToCosine100[101] = {
        658, 671, 685, 698, 711, 724, 736, 748, 760, 772, 784, 795, 806, 817, 828, 838, 848, 858, 868, 877,
        886, 895, 904, 912, 920, 928, 935, 942, 949, 955, 962, 968, 973, 979, 984, 989, 993, 997, 1001, 1005,
        1008, 1011, 1014, 1016, 1018, 1020, 1021, 1022, 1023, 1023, 1024, 1023, 1023, 1022, 1021, 1020, 1018,
        1016, 1014, 1011, 1008, 1005, 1001, 997, 993, 989, 984, 979, 973, 968, 962, 955, 949, 942, 935, 928,
        920, 912, 904, 895, 886, 877, 868, 858, 848, 838, 828, 817, 806, 795, 784, 772, 760, 748, 736, 724,
        711, 698, 685, 671, 658,
    };
    MI_S16 tHueToCosine256[257] = {
        -630, -616, -601, -587, -572, -557, -542, -527, -511, -496, -480, -464, -448, -432, -416, -400, -383,
        -366, -350, -333, -316, -299, -282, -265, -247, -230, -212, -195, -177, -160, -142, -124, -107, -89,
        -71, -53, -35, -17, 0, 17, 35, 53, 71, 89, 107, 124, 142, 160, 177, 195, 212, 230, 247, 265, 282, 299,
        316, 333, 350, 366, 383, 400, 416, 432, 448, 464, 480, 496, 512, 527, 542, 557, 572, 587, 601, 616,
        630, 644, 658, 671, 685, 698, 711, 724, 736, 748, 760, 772, 784, 795, 806, 817, 828, 838, 848, 858,
        868, 877, 886, 895, 904, 912, 920, 928, 935, 942, 949, 955, 962, 968, 973, 979, 984, 989, 993, 997,
        1001, 1005, 1008, 1011, 1014, 1016, 1018, 1020, 1021, 1022, 1023, 1023, 1024, 1023, 1023, 1022, 1021,
        1020, 1018, 1016, 1014, 1011, 1008, 1005, 1001, 997, 993, 989, 984, 979, 973, 968, 962, 955, 949, 942,
        935, 928, 920, 912, 904, 895, 886, 877, 868, 858, 848, 838, 828, 817, 806, 795, 784, 772, 760, 748,
        736, 724, 711, 698, 685, 671, 658, 644, 630, 616, 601, 587, 572, 557, 542, 527, 512, 496, 480, 464,
        448, 432, 416, 400, 383, 366, 350, 333, 316, 299, 282, 265, 247, 230, 212, 195, 177, 160, 142, 124,
        107, 89, 71, 53, 35, 17, 0, -17, -35, -53, -71, -89, -107, -124, -142, -160, -177, -195, -212, -230,
        -247, -265, -282, -299, -316, -333, -350, -366, -383, -400, -416, -432, -448, -464, -480, -496, -511,
        -527, -542, -557, -572, -587, -601, -616, -630,
    };

    if (b256Step)
    {
        s16Ret = tHueToCosine256[u16Hue];
    }
    else
    {
        if (u16Hue > 100)
        {
            u16Hue = 100;
        }
        s16Ret = tHueToCosine100[u16Hue];
    }
    return s16Ret;
}

static void _HAL_DISP_COLOR_ArrayMultiply(MI_S16 sFirst[3][3], MI_S16 sSecond[3][3], MI_S16 sResult[3][3])
{
    MI_U8 u8Row, u8Col;

    for (u8Row = 0; u8Row != 3; u8Row++)
    {
        for (u8Col = 0; u8Col != 3; u8Col++)
        {
            sResult[u8Row][u8Col] =
                (((MI_U32)sFirst[u8Row][0] * sSecond[0][u8Col]) + ((MI_U32)sFirst[u8Row][1] * sSecond[1][u8Col])
                 + ((MI_U32)sFirst[u8Row][2] * sSecond[2][u8Col]))
                >> 10;
        }
    }
}

static HAL_DISP_COLOR_Config_t *_HAL_DISP_COLOR_GetColorConfig(MI_U8 u8Id, DRV_DISP_CTX_Config_t *pstDispCtx)
{
    HAL_DISP_COLOR_Config_t(*paHVar1) [1];
    if (pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32ContainIdx]->u32DevId == 0)
    {
        paHVar1 = g_tColorCfg;
        if (u8Id != 0)
            paHVar1 = (HAL_DISP_COLOR_Config_t (*) [1])0x0;
        return *paHVar1;
    }
    return NULL;
}

static void _HAL_DISP_COLOR_SetVideoSatHueMatrix(MI_U8 u8Id, DRV_DISP_CTX_Config_t *pstDispCtx)
{
    u8 bVar1;
    u8 bVar2;
    u8 bVar3;
    u8 bVar4;
    MI_S16 MVar5;
    HAL_DISP_COLOR_Config_t *pHVar6;
    u8 b256Step;
    void *pCmdqCtx;

    pCmdqCtx = (void *)(u32)u8Id;
    pHVar6 = _HAL_DISP_COLOR_GetColorConfig(u8Id,pstDispCtx);
    pCmdqCtx = NULL;
    bVar2 = pHVar6->u8ACEConfig;
    pHVar6 = _HAL_DISP_COLOR_GetColorConfig(u8Id,pstDispCtx);
    HAL_DISP_GetCmdqByCtx(pstDispCtx,&pCmdqCtx);
    bVar3 = pHVar6->u8VideoHue;
    b256Step = (u8)(((u32)bVar2 << 0x1d) >> 0x1f);
    MVar5 = _HAL_DISP_COLOR_CalCosine((u16)bVar3,b256Step);
    bVar2 = pHVar6->u8VideoSaturation;
    bVar4 = pHVar6->u8VideoCb;
    bVar1 = pHVar6->u8VideoCr;
    pHVar6->sVideoSatHueMatrix[2][2] = (MI_S16)((u32)bVar2 * (int)MVar5 * (u32)bVar4 >> 0xe);
    pHVar6->sVideoSatHueMatrix[0][0] = (MI_S16)((u32)bVar1 * (u32)bVar2 * (int)MVar5 >> 0xe);
    MVar5 = _HAL_DISP_COLOR_CalSine((u16)bVar3,b256Step);
    *(MI_S16 *)((int)(pHVar6->sVideoSatHueMatrix + 1) + 0) = 0;
    *(MI_S16 *)((int)(pHVar6->sVideoSatHueMatrix + 1) + 2) = 0x400;
    pHVar6->sVideoSatHueMatrix[2][1] = 0;
    pHVar6->sVideoSatHueMatrix[1][2] = 0;
    pHVar6->sVideoSatHueMatrix[0][1] = 0;
    pHVar6->sVideoSatHueMatrix[2][0] = (MI_S16)((u32)((int)MVar5 * (int)(short)(u16)bVar2 * (int)(short)(u16)bVar1) >> 0xe);
    pHVar6->sVideoSatHueMatrix[0][2] = (MI_S16)((u32)-((int)(short)(u16)bVar2 * (int)(short)(u16)bVar4 * (int)MVar5) >> 0xe);
}

static void _HAL_DISP_COLOR_SetVideoContrastMatrix(MI_U8 u8Id, DRV_DISP_CTX_Config_t *pstDispCtx)
{
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    void *pCmdqCtx = NULL;

    pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
    HAL_DISP_GetCmdqByCtx(pstDispCtx, &pCmdqCtx);
    pstColorCfg->sVideoContrastMatrix[0][0] = ((MI_U16)pstColorCfg->u8VideoRCon * pstColorCfg->u8VideoContrast) >> 4;
    pstColorCfg->sVideoContrastMatrix[1][1] = ((MI_U16)pstColorCfg->u8VideoGCon * pstColorCfg->u8VideoContrast) >> 4;
    pstColorCfg->sVideoContrastMatrix[2][2] = ((MI_U16)pstColorCfg->u8VideoBCon * pstColorCfg->u8VideoContrast) >> 4;
}

static void _HAL_DISP_COLOR_WriteColorMatrix(DRV_DISP_CTX_Config_t *pstDispCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pstDispCtx,&pCmdqCtx);
}

static void _HAL_DISP_COLOR_SetVideoColorMatrix(MI_U8 u8Id, DRV_DISP_CTX_Config_t *pstDispCtx)
{
    MI_U32 u32DevId;
    HAL_DISP_COLOR_Config_t *pHVar1;
    MI_S16 sResultTmp1[3][3];
    MI_S16 sResultTmp2[3][3];

    if (pstDispCtx == NULL)
    {
        u32DevId = 0;
    }
    else
    {
        u32DevId = 0;
        if (pstDispCtx->pstCtxContain != NULL)
            u32DevId = HAL_DISP_GetDeviceId((DRV_DISP_CTX_DeviceContain_t *)pstDispCtx,0);
    }
    pHVar1 = _HAL_DISP_COLOR_GetColorConfig(u8Id,pstDispCtx);
    _HAL_DISP_COLOR_ArrayMultiply(pHVar1->sYuvToRGBMatrix,pHVar1->sVideoSatHueMatrix,sResultTmp1);
    _HAL_DISP_COLOR_ArrayMultiply(pHVar1->sVideoContrastMatrix,sResultTmp1,sResultTmp2);
    if (pHVar1->bColorCorrectMatrixUpdate != 0)
    {
        _HAL_DISP_COLOR_ArrayMultiply(pHVar1->sColorCorrrectMatrix,sResultTmp2,sResultTmp1);
        _HAL_DISP_COLOR_WriteColorMatrix(pstDispCtx);
    }
    HAL_DISP_COLOR_SetColorMatrixMd(u8Id,pHVar1->enMatrixType,u32DevId,pstDispCtx);
    HAL_DISP_COLOR_SetColorMatrixEn(u8Id,1,u32DevId,pstDispCtx);
}

static void _HAL_DISP_COLOR_SetBrightnessEn(DRV_DISP_CTX_Config_t *pstDispCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pstDispCtx,&pCmdqCtx);
}

static void _HAL_DISP_COLOR_SetBrightness(DRV_DISP_CTX_Config_t *pstDispCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pstDispCtx,&pCmdqCtx);
}

void HAL_DISP_COLOR_SetColorMatrixEn(MI_U8 u8Id, MI_U8 bEn, MI_U32 u32DevId, void *pstDispCtx)
{
    MI_U16 u16Val;
    void *pCmdqCtx;
    DRV_DISP_CTX_Config_t *pCtx = pstDispCtx;

    u16Val = (MI_U16)bEn;
    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (u8Id == 0)
    {
        if (bEn != 0)
            u16Val = 1;
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c32,u16Val,1,pCmdqCtx);
    }
}

void HAL_DISP_COLOR_SetColorMatrixMd(MI_U8 u8Id, HAL_DISP_COLOR_YuvToRgbMatrixType_e enMatrixType, MI_U32 u32DevId, void *pstDispCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pstDispCtx,&pCmdqCtx);
}

MI_U8 HAL_DISP_COLOR_InitVar(void *pCtx)
{
    static MI_U8 s_bInit[1];
    DRV_DISP_CTX_Config_t *pstDispCtx = pCtx;
    MI_U8 MVar1;
    HAL_DISP_COLOR_Config_t *pHVar2;

    if ((pstDispCtx == NULL) || (pstDispCtx->enCtxType != E_DRV_DISP_CTX_TYPE_DEVICE))
    {
        MVar1 = 0;
    }
    else
    {
        if (s_bInit[pstDispCtx->u32ContainIdx] == 0)
        {
            pHVar2 = _HAL_DISP_COLOR_GetColorConfig(0,pstDispCtx);
            pHVar2->enMatrixType = E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS;
            pHVar2->u8VideoCb = 0x80;
            pHVar2->u8VideoCr = 0x80;
            pHVar2->u8VideoRCon = 0x80;
            pHVar2->u8VideoGCon = 0x80;
            pHVar2->u8VideoBCon = 0x80;
            pHVar2->u8VideoContrast = 0x80;
            pHVar2->u8VideoSaturation = 0x80;
            pHVar2->u8BrightnessR = 0x80;
            pHVar2->u8BrightnessG = 0x80;
            pHVar2->u8BrightnessB = 0x80;
            pHVar2->u8VideoHue = '2';
            *(u32 *)(pHVar2->sYuvToRGBMatrix[2] + 2) = 0x4000400;
            *(MI_S16 *)((int)(pHVar2->sVideoSatHueMatrix + 0) + 2) = 0;
            *(MI_S16 *)((int)(pHVar2->sVideoSatHueMatrix + 0) + 4) = 0;
            *(MI_S16 *)((int)(pHVar2->sYuvToRGBMatrix + 0) + 0) = 0x400;
            *(MI_S16 *)((int)(pHVar2->sYuvToRGBMatrix + 0) + 2) = 0;
            *(u32 *)(pHVar2->sYuvToRGBMatrix[0] + 2) = 0;
            *(MI_S16 *)((int)(pHVar2->sYuvToRGBMatrix + 1) + 2) = 0x400;
            *(MI_S16 *)((int)(pHVar2->sYuvToRGBMatrix + 1) + 4) = 0;
            *(MI_S16 *)((int)(pHVar2->sYuvToRGBMatrix + 2) + 0) = 0;
            *(MI_S16 *)((int)(pHVar2->sYuvToRGBMatrix + 2) + 2) = 0;
            *(MI_S16 *)((int)(pHVar2->sVideoSatHueMatrix + 1) + 0) = 0;
            *(MI_S16 *)((int)(pHVar2->sVideoSatHueMatrix + 1) + 2) = 0x400;
            *(u32 *)(pHVar2->sVideoSatHueMatrix[1] + 2) = 0;
            *(MI_S16 *)((int)(pHVar2->sVideoSatHueMatrix + 2) + 2) = 0;
            *(MI_S16 *)((int)(pHVar2->sVideoSatHueMatrix + 2) + 4) = 0x400;
            *(MI_S16 *)((int)(pHVar2->sVideoContrastMatrix + 0) + 0) = 0x400;
            *(MI_S16 *)((int)(pHVar2->sVideoContrastMatrix + 0) + 2) = 0;
            *(u32 *)(pHVar2->sVideoContrastMatrix[0] + 2) = 0;
            *(MI_S16 *)((int)(pHVar2->sVideoContrastMatrix + 1) + 2) = 0x400;
            *(MI_S16 *)((int)(pHVar2->sVideoContrastMatrix + 1) + 4) = 0;
            *(MI_S16 *)((int)(pHVar2->sVideoContrastMatrix + 2) + 0) = 0;
            *(MI_S16 *)((int)(pHVar2->sVideoContrastMatrix + 2) + 2) = 0;
            *(u32 *)(pHVar2->sVideoContrastMatrix[2] + 2) = 0x4000400;
            *(MI_S16 *)((int)(pHVar2->sColorCorrrectMatrix + 0) + 2) = 0;
            *(MI_S16 *)((int)(pHVar2->sColorCorrrectMatrix + 0) + 4) = 0;
            *(MI_S16 *)((int)(pHVar2->sColorCorrrectMatrix + 1) + 0) = 0;
            *(MI_S16 *)((int)(pHVar2->sColorCorrrectMatrix + 1) + 2) = 0x400;
            *(u32 *)(pHVar2->sColorCorrrectMatrix[1] + 2) = 0;
            *(MI_S16 *)((int)(pHVar2->sColorCorrrectMatrix + 2) + 2) = 0;
            *(MI_S16 *)((int)(pHVar2->sColorCorrrectMatrix + 2) + 4) = 0x400;
            pHVar2->u8PCRCon = 0x80;
            pHVar2->u8PCGCon = 0x80;
            pHVar2->u8PCBCon = 0x80;
            pHVar2->u8PCContrast = 0x80;
            *(MI_S16 *)((int)(pHVar2->sPCConRGBMatrix + 0) + 0) = 0x400;
            *(MI_S16 *)((int)(pHVar2->sPCConRGBMatrix + 0) + 2) = 0;
            *(u32 *)(pHVar2->sPCConRGBMatrix[0] + 2) = 0;
            *(MI_S16 *)((int)(pHVar2->sPCConRGBMatrix + 1) + 2) = 0x400;
            *(MI_S16 *)((int)(pHVar2->sPCConRGBMatrix + 1) + 4) = 0;
            *(MI_S16 *)((int)(pHVar2->sPCConRGBMatrix + 2) + 0) = 0;
            *(MI_S16 *)((int)(pHVar2->sPCConRGBMatrix + 2) + 2) = 0;
            pHVar2->sPCConRGBMatrix[2][2] = 0x400;
            pHVar2->tSrgbMatrix = NULL;
            pHVar2->bColorCorrectMatrixUpdate = 0;
            pHVar2->u8ACEConfig = 0;
            s_bInit[pstDispCtx->u32ContainIdx] = 1;
        }
        MVar1 = 1;
    }
    return MVar1;
}

MI_U8 HAL_DISP_COLOR_SetColorCorrectMatrix(MI_U8 u8Id, MI_S16 *psColorCorrectMatrix, void *pCtx)
{
    MI_U8 i, j;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    MI_U8 bRet = 1;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
        if (psColorCorrectMatrix)
        {
            for (i = 0; i < 3; i++)
            {
                for (j = 0; j < 3; j++)
                {
                    pstColorCfg->sColorCorrrectMatrix[i][j] = *(psColorCorrectMatrix + (i * 3) + j);
                }
            }
            pstColorCfg->bColorCorrectMatrixUpdate = 1;
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 HAL_DISP_COLOR_SeletYuvToRgbMatrix(MI_U8 u8Id, HAL_DISP_COLOR_YuvToRgbMatrixType_e enType, MI_S16 *psYuv2RgbMatrix,
                                         void *pCtx)
{
    MI_S16 *psMatrix = NULL;
    MI_U8 i, j;
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    MI_U8 bRet = 1;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
        if (enType == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_USER)
        {
            psMatrix = psYuv2RgbMatrix;
        }
        else if (enType == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_SDTV)
        {
            psMatrix = (MI_S16 *)g_stSDTVYuv2rgb;
        }
        else if (enType == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_BYPASS)
        {
            psMatrix = (MI_S16 *)g_stByPassYuv2rgb;
        }
        else if (enType == E_HAL_DISP_COLOR_YUV_2_RGB_MATRIX_HDTV)
        {
            psMatrix = (MI_S16 *)g_stHDTVYuv2rgb;
        }
        else
        {
            bRet = 0;
        }
        if (psMatrix)
        {
            pstColorCfg->enMatrixType = enType;
            for (i = 0; i < 3; i++)
            {
                for (j = 0; j < 3; j++)
                {
                    pstColorCfg->sYuvToRGBMatrix[i][j] = *(psMatrix + (i * 3) + j);
                }
            }
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 HAL_DISP_COLOR_AdjustBrightness(MI_U8 u8Id, MI_U8 u8BrightnessR, MI_U8 u8BrightnessG, MI_U8 u8BrightnessB, void *pCtx)
{
    HAL_DISP_COLOR_Config_t *pHVar1;
    int iVar2;

    iVar2 = *(int *)pCtx;
    if (iVar2 == 0)
    {
        pHVar1 = _HAL_DISP_COLOR_GetColorConfig(u8Id,pCtx);
        pHVar1->u8BrightnessR = u8BrightnessR;
        pHVar1->u8BrightnessG = u8BrightnessG;
        pHVar1->u8BrightnessB = u8BrightnessB;
        _HAL_DISP_COLOR_SetBrightnessEn(pCtx);
        _HAL_DISP_COLOR_SetBrightness(pCtx);
    }
    return iVar2 == 0;
}

MI_U8 HAL_DISP_COLOR_AdjustHCS(MI_U8 u8Id, MI_U8 u8Hue, MI_U8 u8Saturation, MI_U8 u8Contrast, void *pCtx)
{
    HAL_DISP_COLOR_Config_t *pHVar1;
    int iVar2;

    iVar2 = *(int *)pCtx;
    if (iVar2 == 0)
    {
        pHVar1 = _HAL_DISP_COLOR_GetColorConfig(u8Id,pCtx);
        pHVar1->u8VideoSaturation = u8Saturation;
        pHVar1->u8VideoContrast = u8Contrast;
        pHVar1->u8VideoHue = u8Hue;
        _HAL_DISP_COLOR_SetVideoSatHueMatrix(u8Id,pCtx);
        _HAL_DISP_COLOR_SetVideoContrastMatrix(u8Id,pCtx);
        _HAL_DISP_COLOR_SetVideoColorMatrix(u8Id,pCtx);
    }
    return iVar2 == 0;
}

MI_U8 HAL_DISP_COLOR_AdjustVideoRGB(MI_U8 u8Id, MI_U8 u8RCon, MI_U8 u8GCon, MI_U8 u8BCon, void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    HAL_DISP_COLOR_Config_t *pstColorCfg;
    MI_U8 bRet = 1;

    if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        pstColorCfg = _HAL_DISP_COLOR_GetColorConfig(u8Id, pstDispCtx);
        pstColorCfg->u8VideoRCon = u8RCon;
        pstColorCfg->u8VideoGCon = u8GCon;
        pstColorCfg->u8VideoBCon = u8BCon;
        _HAL_DISP_COLOR_SetVideoContrastMatrix(u8Id, pstDispCtx);
        _HAL_DISP_COLOR_SetVideoColorMatrix(u8Id, pstDispCtx);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

#endif
