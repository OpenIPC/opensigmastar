#include "inc/hal_mhe_syntax.h"

#include "../../../../common/inc/hal_math.h"
#include "../../../../common/inc/hal_vcodec_common.h"
#include "../../inc/fwRiscvIf.h"
#include "cam_os_wrapper.h"

#define VENC_FILE_NAME "hal_mhe_syntax.c"

#define VEN_BS_CACHE_BITS          16
#define VEN_SEQ_HEADER_BITS_MAX    0x930
#define VEN_SLICE_HEADER_BITS_MAX  0x80
#define VEN_RE_ENCODE_TIMES        4
#define VEN_RE_ENCODE_QP_STEP      4
#define VEN_HEVC_LEVEL_NUM         10

typedef struct
{
    uint32           u32MaxLumaSamples;
    uint32           u32MaxLumaSamplesPerSecond;
    uint32           u32MaxBitrateMain;
    uint32           u32MaxCpbSizeMain;
    uint32           u32MinCompressionRatio;
    E_HEVC_LEVEL_IDC eLevelEnum;
} ST_HalMheLevelTable;

static uint8 g_u8HevcMatrix4x4ScanOrder[16] = {
    0, 1, 4, 8, 5, 2, 3, 6,
    9, 12, 13, 10, 7, 11, 14, 15,
};

static uint8 g_u8HevcMatrix8x8ScanOrder[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

static const ST_HalMheLevelTable g_stMheLevelTable[VEN_HEVC_LEVEL_NUM] = {
    {552960, 16588800, 6000, 6000, 2, E_HEVC_LEVEL_3},
    {983040, 33177600, 10000, 10000, 2, E_HEVC_LEVEL_3_1},
    {2228224, 66846720, 12000, 12000, 4, E_HEVC_LEVEL_4},
    {2228224, 133693440, 20000, 20000, 4, E_HEVC_LEVEL_4_1},
    {8912896, 267386880, 25000, 25000, 6, E_HEVC_LEVEL_5},
    {8912896, 534773760, 40000, 40000, 8, E_HEVC_LEVEL_5_1},
    {8912896, 1069547520, 60000, 60000, 8, E_HEVC_LEVEL_5_2},
    {35651584, 1069547520, 60000, 60000, 8, E_HEVC_LEVEL_6},
    {35651584, 2139095040, 120000, 120000, 8, E_HEVC_LEVEL_6_1},
    {35651584, 4278190080U, 240000, 240000, 6, E_HEVC_LEVEL_6_2},
};

static const uint8 g_u8HevcScalingListMatrixSupport[E_HEVC_SCALING_LIST_SIZE_ID_MAX][E_HEVC_SCALING_LIST_MATRIX_ID_MAX] = {
    {1, 0, 0, 1, 0, 0},
    {1, 0, 0, 1, 0, 0},
    {1, 0, 0, 1, 0, 0},
    {1, 0, 0, 1, 0, 0},
};

static int32 _HalMheSyntaxCalcLevel(ST_HalSeqParam *pstSeqParam)
{
    int32  i;
    uint32 u32WidthAlignMinBlock  = pstSeqParam->stResParam.u16EncWidthAlign;
    uint32 u32HeightAlignMinBlock = pstSeqParam->stResParam.u16EncHeightAlign;
    uint32 u32LumaSamples         = u32WidthAlignMinBlock * u32HeightAlignMinBlock;
    uint32 u32SamplesPerSec       = pstSeqParam->stRcParam.u32SrcFrmRateNum * u32LumaSamples / pstSeqParam->stRcParam.u32SrcFrmRateDen;

    for (i = 0; i < VEN_HEVC_LEVEL_NUM - 1; i++)
    {
        const ST_HalMheLevelTable *p = &g_stMheLevelTable[i];

        if (p->u32MaxLumaSamples >= u32LumaSamples && p->u32MaxLumaSamplesPerSecond >= u32SamplesPerSec
            && p->u32MaxLumaSamples * 8 >= u32WidthAlignMinBlock * u32WidthAlignMinBlock
            && p->u32MaxLumaSamples * 8 >= u32HeightAlignMinBlock * u32HeightAlignMinBlock)
        {
            break;
        }
    }

    return g_stMheLevelTable[i].eLevelEnum;
}

static uint16 _HalMheSyntaxNalPack(uint16 u16NalType, uint16 u16Tid)
{
    return ((u16NalType & 0x3f) << 9) | (u16Tid & 7);
}

static void _HalMheSyntaxEbspPut(ST_HalMheBs *pstBs, uint8 u8Data)
{
    if (pstBs->u8ZeroCnt == 2 && u8Data <= 3)
    {
        *pstBs->pu8CurrPos++ = 3;
        pstBs->u8ZeroCnt     = 0;
        pstBs->u32BitsPos += 8;
        pstBs->u32EmulationCnt++;
    }

    if (u8Data == 0)
    {
        pstBs->u8ZeroCnt++;
    }
    else
    {
        pstBs->u8ZeroCnt = 0;
    }

    *pstBs->pu8CurrPos++ = u8Data;
}

static E_CODEC_RET _HalMheSyntaxResetBs(ST_HalMheBs *pstBs, uint8 *pu8Buf)
{
    pstBs->u32BitsPos = 0;
    pstBs->u32CodeBit = 0;
    pstBs->pu8CurrPos = pu8Buf;
    pstBs->u8LeftCnt = 16;
    pstBs->u8ZeroCnt = 0;
    pstBs->u32EmulationCnt = 0;
    return E_CODEC_RET_SUCCESS;
}

static uint32 _HalMheSyntaxFlushBs(ST_HalMheBs *pstBs)
{
    while (pstBs->u8LeftCnt < VEN_BS_CACHE_BITS)
    {
        _HalMheSyntaxEbspPut(pstBs, pstBs->u32CodeBit >> 8);
        pstBs->u8LeftCnt += 8;
        pstBs->u32CodeBit <<= 8;
    }

    pstBs->u8LeftCnt  = VEN_BS_CACHE_BITS;
    pstBs->u32CodeBit = 0;

    return pstBs->u32BitsPos;
}

static uint32 _HalMheGetBits(ST_HalMheBs *pstBs)
{
    return pstBs->u32BitsPos;
}

static int32 _HalMheSyntaxPutBsData(ST_HalMheBs *pstBs, uint32 u32DataLen, uint32 u32Data)
{
    if (u32DataLen > 32)
    {
        VenLogE("%s len(%d)>31\n", VENC_FILE_NAME, u32DataLen);
        u32DataLen = 32;
    }
    else if (u32Data & (0xffffffff << u32DataLen))
        VenLogE("%s len overflow u32DataLen=%d, u32Data=0x%x\n", VENC_FILE_NAME, u32DataLen, u32Data);
    if (u32DataLen > VEN_BS_CACHE_BITS)
    {
        u32DataLen -= VEN_BS_CACHE_BITS;
        _HalMheSyntaxPutBsData(pstBs, VEN_BS_CACHE_BITS, (uint16)(u32Data >> u32DataLen));
        u32Data &= (1 << u32DataLen) - 1;
    }
    if (pstBs->u8LeftCnt > u32DataLen)
    {
        pstBs->u8LeftCnt -= u32DataLen;
        pstBs->u32CodeBit += u32Data << pstBs->u8LeftCnt;
    }
    else
    {
        int32  s32Shift = pstBs->u8LeftCnt + VEN_BS_CACHE_BITS - u32DataLen;
        uint32 u32OutData;
        pstBs->u8LeftCnt  = s32Shift;
        u32Data           = u32Data << s32Shift;
        u32OutData        = (pstBs->u32CodeBit << VEN_BS_CACHE_BITS) + u32Data;
        pstBs->u32CodeBit = (uint16)u32Data;
        _HalMheSyntaxEbspPut(pstBs, u32OutData >> 24);
        _HalMheSyntaxEbspPut(pstBs, u32OutData >> 16);
    }
    pstBs->u32BitsPos += u32DataLen;
    return u32DataLen;
    return 0;
}

static int32 _HalMheSyntaxBsWrite(ST_HalMheBs *pstBs, uint32 u32DataLen, uint32 u32Data)
{
    return _HalMheSyntaxPutBsData(pstBs, u32DataLen, u32Data);
}

static int32 _HalMheSyntaxBsWriteUE(ST_HalMheBs *pstBs, uint32 u32Value)
{
    int32  i;
    uint32 u32JudgeVal = (u32Value + 1) >> 1;

    for (i = 0; i < 16 && u32JudgeVal; i++)
    {
        u32JudgeVal >>= 1;
    }

    return _HalMheSyntaxPutBsData(pstBs, i * 2 + 1, u32Value + 1);
}

static int32 _HalMheSyntaxBsWriteSE(ST_HalMheBs *pstBs, int32 s32Val)
{
    int32 s32TmpValue = 1 - s32Val * 2;
    int32 i;
    int32 s32AbsVal = HalVcodecMathIntAbs(s32Val);

    for (i = 0; i < 16 && s32AbsVal; i++)
    {
        s32AbsVal >>= 1;
    }

    if (s32TmpValue < 0)
    {
        s32TmpValue = s32Val * 2;
    }

    return _HalMheSyntaxPutBsData(pstBs, i * 2 + 1, s32TmpValue);
}

static int32 _HalMheSyntaxBsWriteU1(ST_HalMheBs *pstBs, uint32 u32Val)
{
    return _HalMheSyntaxPutBsData(pstBs, 1, u32Val ? 1 : 0);
}

static int32 _HalMheSyntaxBsWrite32(ST_HalMheBs *pstBs, uint32 u32Val)
{
    int32 s32Len;

    s32Len = _HalMheSyntaxPutBsData(pstBs, 16, u32Val >> 16);
    s32Len += _HalMheSyntaxPutBsData(pstBs, 16, u32Val & 0xffff);

    return s32Len;
}

static int32 _HalMheSyntaxBsTrail(ST_HalMheBs *pstBs)
{
    int32 s32Len;

    pstBs->u8LeftCnt--;
    pstBs->u32CodeBit += 1 << pstBs->u8LeftCnt;
    s32Len            = pstBs->u8LeftCnt & 7;
    pstBs->u8LeftCnt  = pstBs->u8LeftCnt & ~7;
    pstBs->u32BitsPos = (pstBs->u32BitsPos + 8) & ~7;

    if (pstBs->u8LeftCnt == 0)
    {
        _HalMheSyntaxEbspPut(pstBs, pstBs->u32CodeBit >> 8);
        _HalMheSyntaxEbspPut(pstBs, pstBs->u32CodeBit);
    }
    else if (pstBs->u8LeftCnt == 8)
    {
        _HalMheSyntaxEbspPut(pstBs, pstBs->u32CodeBit >> 8);
    }

    pstBs->u8LeftCnt  = VEN_BS_CACHE_BITS;
    pstBs->u32CodeBit = 0;

    return s32Len + 1;
}

static uint32 _HalMheSyntaxBsWriteNal(ST_HalMheBs *pstBs, uint16 u16NalHeader)
{
    uint8 *puVar1;

    if (u16NalHeader != 0)
    {
        puVar1 = pstBs->pu8CurrPos;
        pstBs->pu8CurrPos = puVar1 + 1;
        *puVar1 = 0;
    }
    puVar1 = pstBs->pu8CurrPos;
    pstBs->pu8CurrPos = puVar1 + 1;
    *puVar1 = 0;
    puVar1 = pstBs->pu8CurrPos;
    pstBs->pu8CurrPos = puVar1 + 1;
    *puVar1 = 0;
    puVar1 = pstBs->pu8CurrPos;
    pstBs->pu8CurrPos = puVar1 + 1;
    *puVar1 = 1;
    puVar1 = pstBs->pu8CurrPos;
    pstBs->pu8CurrPos = puVar1 + 1;
    *puVar1 = (uint8)(u16NalHeader >> 8);
    puVar1 = pstBs->pu8CurrPos;
    pstBs->pu8CurrPos = puVar1 + 1;
    *puVar1 = (uint8)u16NalHeader;
    pstBs->u32BitsPos = pstBs->u32BitsPos + 0x30;
    pstBs->u32CodeBit = 0;
    pstBs->u8LeftCnt = 16;
    pstBs->u8ZeroCnt = 0;
    return 0x30;
}

static void _HalMheSyntaxInitPtl(ST_HalMheProfileTileLevel *pstPtl)
{
    pstPtl->u8Profile = 1;
    pstPtl->u8Level   = E_HEVC_LEVEL_5_1;
}

static void _HalMheSyntaxInitVui(ST_HalMheVui *pstVui)
{
    CamOsMemset(pstVui,0,0x30);
    pstVui->stVideoSignal.s8MatrixCoeffs = 1;
    pstVui->stTimingInfo.u8TimingInfoPres = 1;
    pstVui->stTimingInfo.u8PocProportionalToTimingFlag = 0;
    pstVui->stVideoSignal.s8VideoSignalPres = 0;
    pstVui->stVideoSignal.s8VideoFormat = 5;
    pstVui->stVideoSignal.s8VideoFullRange = 1;
    pstVui->stVideoSignal.s8ColourDescPres = 0;
    pstVui->stVideoSignal.s8ColourPrimaries = 1;
    pstVui->stVideoSignal.s8TransfCharacter = 1;
    pstVui->StChromaLocInfo.u8ChromaLocInfoPresentFlag = 0;
    pstVui->stDispWin.u8DefaultDisplayWindowFlag = 0;
    pstVui->stTimingInfo.u32NumUnitsInTick = 0;
    pstVui->stTimingInfo.u32TimeScale = 0;
    pstVui->stTimingInfo.u32NumTicksPocDiffOneMinus1 = 0;
}

static void _HalMheSyntaxInitVps(ST_HalMheVps *pstVps)
{
    CamOsMemset(pstVps, 0, sizeof(ST_HalMheVps));

    pstVps->u8VpsId                      = 0;
    pstVps->u8MaxDecPicBufferingMinus1[0] = 1;
    _HalMheSyntaxInitPtl(&pstVps->stProfileTileLevel);
}

static void _HalMheSyntaxInitSps(ST_HalMheSps *pstSps)
{
    CamOsMemset(pstSps, 0, sizeof(ST_HalMheSps));

    pstSps->s8ConformanceWindow           = 0;
    pstSps->s8ScalingListEnable           = 0;
    pstSps->s8TemporalMvpEnable           = 1;
    pstSps->s8StrongIntraSmoothingEnabled = 1;
    pstSps->u8MaxNumSubLayersMinus1       = 0;
    pstSps->u8SpsId                       = 0;
    pstSps->u8Log2MaxPocLsb               = 16;
    pstSps->u8MaxDecPicBufferingMinus1[0] = 1;
    _HalMheSyntaxInitPtl(&pstSps->stProfileTileLevel);
    pstSps->s8VuiParamPres = 1;
    _HalMheSyntaxInitVui(&pstSps->stVui);
}

static void _HalMheSyntaxInitPps(ST_HalMhePps *pstPps)
{
    CamOsMemset(pstPps, 0, sizeof(ST_HalMhePps));

    pstPps->s8TransformSkipEnabled           = 1;
    pstPps->s8SliceChromaQpOffsetsPres       = 0;
    pstPps->s8LoopFilterAcrossSlicesEnabled  = 1;
    pstPps->s8DeblockingFilterControlPres    = 1;
    pstPps->s8DeblockingFilterOverrideEnabled = 0;
    pstPps->s8DeblockingFilterDisabled       = 0;
    pstPps->s8BetaOffset                     = 0;
    pstPps->s8TcOffset                       = 0;
    pstPps->s8ScalingListDataPresentFlag     = 0;
    pstPps->s8CbQpOffset                     = 0;
    pstPps->s8CrQpOffset                     = 0;
    pstPps->u8PpsId                          = 0;
}

static void _HalMheSyntaxInitSliceHeader(ST_HalMheSliceHeader *pstSliceHeader)
{
    CamOsMemset(pstSliceHeader, 0, sizeof(ST_HalMheSliceHeader));

    pstSliceHeader->u8SliceTemporalMvpEnabledFlag            = 1;
    pstSliceHeader->u8SliceLoopFilterAcrossSlicesEnabledFlag = 1;
    pstSliceHeader->u8DeblockingFilterOverrideFlag           = 0;
    pstSliceHeader->u8TemporalId                             = 0;
}

static E_CODEC_RET _HalMheSyntaxWritePtl(ST_HalMheBs *pstBs, ST_HalMheProfileTileLevel *pstProfileTileLevel, int32 s32SubLayersMinus1)
{
    int i;

    _HalMheSyntaxBsWrite(pstBs, 2, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWrite(pstBs, 5, pstProfileTileLevel->u8Profile);
    for (i = 0; i < 32; i++)
    {
        _HalMheSyntaxBsWriteU1(pstBs, pstProfileTileLevel->u8Profile == i);
    }

    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWrite(pstBs, 16, 0);
    _HalMheSyntaxBsWrite(pstBs, 16, 0);
    _HalMheSyntaxBsWrite(pstBs, 12, 0);
    _HalMheSyntaxBsWrite(pstBs, 8, pstProfileTileLevel->u8Level);

    if (s32SubLayersMinus1 > 0)
    {
        for (i = 0; i < s32SubLayersMinus1; i++)
        {
            _HalMheSyntaxBsWriteU1(pstBs, 0);
            _HalMheSyntaxBsWriteU1(pstBs, 0);
        }

        for (i = s32SubLayersMinus1; i < 8; i++)
        {
            _HalMheSyntaxBsWrite(pstBs, 2, 0);
        }
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalMheSyntaxWriteRpsSt(ST_HalMheBs *pstBs, ST_HalShortTermEntry *pstShortTerm, int32 s32RpsIdx)
{
    int32 i;
    uint8 s8Poc;

    if (s32RpsIdx > 0)
    {
        _HalMheSyntaxBsWriteU1(pstBs, pstShortTerm->u8RpsPrediction);
    }

    if (pstShortTerm->u8RpsPrediction == 1)
    {
        _HalMheSyntaxBsWriteU1(pstBs, pstShortTerm->s8DeltaRps < 0);
        _HalMheSyntaxBsWriteUE(pstBs, HalVcodecMathIntAbs(pstShortTerm->s8DeltaRps) - 1);
        for (i = 0; i < pstShortTerm->u8RefIdcNum; i++)
        {
            _HalMheSyntaxBsWriteU1(pstBs, pstShortTerm->u8RefIdc[i] == 1);
            if (pstShortTerm->u8RefIdc[i] != 1)
            {
                _HalMheSyntaxBsWriteU1(pstBs, pstShortTerm->u8RefIdc[i] >> 1);
            }
        }
    }
    else
    {
        _HalMheSyntaxBsWriteUE(pstBs, pstShortTerm->u8NegNum);
        _HalMheSyntaxBsWriteUE(pstBs, pstShortTerm->u8PosNum);

        s8Poc = 0;
        for (i = 0; i < pstShortTerm->u8NegNum; i++)
        {
            _HalMheSyntaxBsWriteUE(pstBs, (uint8)(s8Poc - pstShortTerm->s8DeltaPoc[i]) - 1);
            _HalMheSyntaxBsWriteU1(pstBs, pstShortTerm->u8RefedByCurrPic[i]);
            s8Poc = pstShortTerm->s8DeltaPoc[i];
        }

        s8Poc = 0;
        for (; i < pstShortTerm->u8NegNum + pstShortTerm->u8PosNum; i++)
        {
            _HalMheSyntaxBsWriteUE(pstBs, (uint8)(pstShortTerm->s8DeltaPoc[i] - s8Poc) - 1);
            _HalMheSyntaxBsWriteU1(pstBs, pstShortTerm->u8RefedByCurrPic[i]);
            s8Poc = pstShortTerm->s8DeltaPoc[i];
        }
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalMheSyntaxWriteVui(ST_HalMheBs *pstBs, ST_HalMheVui *pstVui)
{
    if (!pstVui->stAspectRatioInfo.s8AspectRatioInfoPresentFlag)
    {
        _HalMheSyntaxBsWriteU1(pstBs, 0);
    }
    else
    {
        _HalMheSyntaxBsWriteU1(pstBs, 1);
        _HalMheSyntaxBsWrite(pstBs, 8, pstVui->stAspectRatioInfo.u8AspectRatioIdc);
        if (pstVui->stAspectRatioInfo.u8AspectRatioIdc == 255)
        {
            _HalMheSyntaxBsWrite(pstBs, 16, pstVui->stAspectRatioInfo.u16SarW);
            _HalMheSyntaxBsWrite(pstBs, 16, pstVui->stAspectRatioInfo.u16SarH);
        }
    }

    _HalMheSyntaxBsWriteU1(pstBs, pstVui->stOverscanInfo.s8OverscanInfoPresentFlag);
    if (pstVui->stOverscanInfo.s8OverscanInfoPresentFlag)
    {
        _HalMheSyntaxBsWriteU1(pstBs, pstVui->stOverscanInfo.s8OverscanAppropriateFlag);
    }

    _HalMheSyntaxBsWriteU1(pstBs, pstVui->stVideoSignal.s8VideoSignalPres);
    if (pstVui->stVideoSignal.s8VideoSignalPres)
    {
        _HalMheSyntaxBsWrite(pstBs, 3, pstVui->stVideoSignal.s8VideoFormat);
        _HalMheSyntaxBsWriteU1(pstBs, pstVui->stVideoSignal.s8VideoFullRange);
        _HalMheSyntaxBsWriteU1(pstBs, pstVui->stVideoSignal.s8ColourDescPres);
        if (pstVui->stVideoSignal.s8ColourDescPres)
        {
            _HalMheSyntaxBsWrite(pstBs, 8, pstVui->stVideoSignal.s8ColourPrimaries);
            _HalMheSyntaxBsWrite(pstBs, 8, pstVui->stVideoSignal.s8TransfCharacter);
            _HalMheSyntaxBsWrite(pstBs, 8, pstVui->stVideoSignal.s8MatrixCoeffs);
        }
    }

    _HalMheSyntaxBsWriteU1(pstBs, pstVui->StChromaLocInfo.u8ChromaLocInfoPresentFlag);
    if (pstVui->StChromaLocInfo.u8ChromaLocInfoPresentFlag)
    {
        _HalMheSyntaxBsWriteUE(pstBs, pstVui->StChromaLocInfo.u8ChromaSampleLocTypeTopField);
        _HalMheSyntaxBsWriteUE(pstBs, pstVui->StChromaLocInfo.u8ChromaSampleLocTypeBottomField);
    }

    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);

    _HalMheSyntaxBsWriteU1(pstBs, pstVui->stDispWin.u8DefaultDisplayWindowFlag);
    if (pstVui->stDispWin.u8DefaultDisplayWindowFlag)
    {
        _HalMheSyntaxBsWriteUE(pstBs, pstVui->stDispWin.u16DefDispWinLeftOffset);
        _HalMheSyntaxBsWriteUE(pstBs, pstVui->stDispWin.u16DefDispWinRightOffset);
        _HalMheSyntaxBsWriteUE(pstBs, pstVui->stDispWin.u16DefDispWinTopOffset);
        _HalMheSyntaxBsWriteUE(pstBs, pstVui->stDispWin.u16DefDispWinBottomOffset);
    }

    _HalMheSyntaxBsWriteU1(pstBs, pstVui->stTimingInfo.u8TimingInfoPres);
    if (pstVui->stTimingInfo.u8TimingInfoPres)
    {
        _HalMheSyntaxBsWrite32(pstBs, pstVui->stTimingInfo.u32NumUnitsInTick);
        _HalMheSyntaxBsWrite32(pstBs, pstVui->stTimingInfo.u32TimeScale);
        _HalMheSyntaxBsWriteU1(pstBs, pstVui->stTimingInfo.u8PocProportionalToTimingFlag);
        if (pstVui->stTimingInfo.u8PocProportionalToTimingFlag)
        {
            _HalMheSyntaxBsWriteUE(pstBs, pstVui->stTimingInfo.u32NumTicksPocDiffOneMinus1);
        }
        _HalMheSyntaxBsWriteU1(pstBs, 0);
    }

    _HalMheSyntaxBsWriteU1(pstBs, 0);

    return E_CODEC_RET_SUCCESS;
}

static uint32 _HalMheSyntaxWriteVps(ST_HalMheBs *pstBs, ST_HalMheVps *pstVps)
{
    uint32 u32PrevPos = _HalMheGetBits(pstBs);

    _HalMheSyntaxBsWriteNal(pstBs, _HalMheSyntaxNalPack(E_HEVC_NAL_TYPE_VPS_NUT, 1));

    _HalMheSyntaxBsWrite(pstBs, 4, pstVps->u8VpsId);
    _HalMheSyntaxBsWrite(pstBs, 2, 3);
    _HalMheSyntaxBsWrite(pstBs, 6, 0);
    _HalMheSyntaxBsWrite(pstBs, 3, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 1);
    _HalMheSyntaxBsWrite(pstBs, 8, 0xff);
    _HalMheSyntaxBsWrite(pstBs, 8, 0xff);
    _HalMheSyntaxWritePtl(pstBs, &pstVps->stProfileTileLevel, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 1);
    _HalMheSyntaxBsWriteUE(pstBs, pstVps->u8MaxDecPicBufferingMinus1[0]);
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWrite(pstBs, 6, 0);
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, pstVps->u8TimingInfoPres);
    if (pstVps->u8TimingInfoPres)
    {
        _HalMheSyntaxBsWrite32(pstBs, pstVps->u32NumUnitsInTick);
        _HalMheSyntaxBsWrite32(pstBs, pstVps->u32TimeScale);
        _HalMheSyntaxBsWriteU1(pstBs, 0);
        _HalMheSyntaxBsWriteUE(pstBs, 0);
    }
    _HalMheSyntaxBsWriteU1(pstBs, 0);

    _HalMheSyntaxBsTrail(pstBs);

    return _HalMheGetBits(pstBs) - u32PrevPos;
}

static uint32 _HalMheSyntaxWriteSps(ST_HalMheBs *pstBs, ST_HalMheSps *pstSps, ST_HalDpbRps *pstDpbRps)
{
    int32  i;
    uint32 u32PrevPos = _HalMheGetBits(pstBs);

    _HalMheSyntaxBsWriteNal(pstBs, _HalMheSyntaxNalPack(E_HEVC_NAL_TYPE_SPS_NUT, 1));

    _HalMheSyntaxBsWrite(pstBs, 4, pstSps->pstVps->u8VpsId);
    _HalMheSyntaxBsWrite(pstBs, 3, pstSps->u8MaxNumSubLayersMinus1);
    _HalMheSyntaxBsWriteU1(pstBs, pstSps->u8MaxNumSubLayersMinus1 == 0);
    _HalMheSyntaxWritePtl(pstBs, &pstSps->stProfileTileLevel, pstSps->u8MaxNumSubLayersMinus1);
    _HalMheSyntaxBsWriteUE(pstBs, pstSps->u8SpsId);
    _HalMheSyntaxBsWriteUE(pstBs, 1);
    _HalMheSyntaxBsWriteUE(pstBs, pstSps->u16PicWidthAlign);
    _HalMheSyntaxBsWriteUE(pstBs, pstSps->u16PicHeightAlign);
    _HalMheSyntaxBsWriteU1(pstBs, pstSps->s8ConformanceWindow);
    if (pstSps->s8ConformanceWindow)
    {
        _HalMheSyntaxBsWriteUE(pstBs, pstSps->u16CropLeft);
        _HalMheSyntaxBsWriteUE(pstBs, pstSps->u16CropRight);
        _HalMheSyntaxBsWriteUE(pstBs, pstSps->u16CropTop);
        _HalMheSyntaxBsWriteUE(pstBs, pstSps->u16CropBottom);
    }
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteUE(pstBs, pstSps->u8Log2MaxPocLsb - 4);
    _HalMheSyntaxBsWriteU1(pstBs, 1);
    for (i = 0; i <= pstSps->u8MaxNumSubLayersMinus1; i++)
    {
        _HalMheSyntaxBsWriteUE(pstBs, pstSps->u8MaxDecPicBufferingMinus1[i]);
        _HalMheSyntaxBsWriteUE(pstBs, 0);
        _HalMheSyntaxBsWriteUE(pstBs, 0);
    }
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteUE(pstBs, 3);
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteUE(pstBs, 3);
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, pstSps->s8ScalingListEnable);
    if (pstSps->s8ScalingListEnable)
    {
        _HalMheSyntaxBsWriteU1(pstBs, 0);
    }
    _HalMheSyntaxBsWriteU1(pstBs, pstSps->s8AmpEnabled);
    _HalMheSyntaxBsWriteU1(pstBs, pstSps->s8SaoEnabled);
    _HalMheSyntaxBsWriteU1(pstBs, pstSps->s8PcmEnabled);
    pstSps->u8NumShortTermRefPicSets = pstDpbRps->s8VaildShortTermNum;
    _HalMheSyntaxBsWriteUE(pstBs, pstSps->u8NumShortTermRefPicSets);
    for (i = 0; i < pstSps->u8NumShortTermRefPicSets; i++)
    {
        _HalMheSyntaxWriteRpsSt(pstBs, &pstDpbRps->stShortTerm[i], i);
    }
    _HalMheSyntaxBsWriteU1(pstBs, pstSps->s8LongTermRefPicsPres);
    if (pstSps->s8LongTermRefPicsPres)
    {
        _HalMheSyntaxBsWriteUE(pstBs, 0);
    }
    _HalMheSyntaxBsWriteU1(pstBs, pstSps->s8TemporalMvpEnable);
    _HalMheSyntaxBsWriteU1(pstBs, pstSps->s8StrongIntraSmoothingEnabled);
    _HalMheSyntaxBsWriteU1(pstBs, pstSps->s8VuiParamPres);
    if (pstSps->s8VuiParamPres)
    {
        _HalMheSyntaxWriteVui(pstBs, &pstSps->stVui);
    }
    _HalMheSyntaxBsWriteU1(pstBs, 0);

    _HalMheSyntaxBsTrail(pstBs);

    return _HalMheGetBits(pstBs) - u32PrevPos;
}

static void _HalMheSyntaxWriteScalingListData(ST_HalMheBs *pstBs, ST_HalSeqParam *pstSeqParam)
{
    u8 bVar1;
    uint32 uVar2;
    u32 uVar3;
    int32 s32Val;
    int iVar4;
    int iVar5;
    u32 uVar6;
    u32 uVar7;
    uint8 *puVar8;
    uint8 *puVar9;

    const uint8(*pauVar10) [6];
    pauVar10 = g_u8HevcScalingListMatrixSupport;
    uVar7 = 0;
    do
    {
        uVar6 = 0;
        if (uVar7 == 3)
        {
            iVar4 = 3;
        }
        else
            iVar4 = 1;
        do
        {
            if ((*pauVar10)[uVar6] == 0)
            {
                _HalMheSyntaxBsWriteU1(pstBs,0);
                _HalMheSyntaxBsWriteUE(pstBs,1);
            }
            else
            {
                uVar2 = HalVcodecMathUintMin(0x40,1 << ((uVar7 * 2 + 4) & 0xff));
                if (uVar7 == 0)
                {
                    if (uVar6 == 0)
                    {
                        puVar8 = pstSeqParam->stScalingListInfo.scalinglist_intra4x4_luma;
                    }
                    else
                    {
                        if (uVar6 != 3)
                            return;
                        puVar8 = pstSeqParam->stScalingListInfo.scalinglist_inter4x4_luma;
                    }
                    puVar9 = g_u8HevcMatrix4x4ScanOrder;
                }
                else
                {
                    puVar9 = g_u8HevcMatrix8x8ScanOrder;
                    if (uVar7 == 1)
                    {
                        if (uVar6 == 0)
                        {
                            puVar8 = pstSeqParam->stScalingListInfo.scalinglist_intra8x8_luma;
                        }
                        else
                        {
                            if (uVar6 != 3)
                                return;
                            puVar8 = pstSeqParam->stScalingListInfo.scalinglist_inter8x8_luma;
                        }
                    }
                    else if (uVar6 == 0)
                    {
                        puVar8 = pstSeqParam->stScalingListInfo.scalinglist_intra16x16_32x32;
                    }
                    else
                    {
                        if (uVar6 != 3)
                            return;
                        puVar8 = pstSeqParam->stScalingListInfo.scalinglist_inter16x16_32x32;
                    }
                }
                _HalMheSyntaxBsWriteU1(pstBs,1);
                if (uVar7 < 2)
                {
                    uVar3 = 8;
                }
                else
                {
                    _HalMheSyntaxBsWriteSE(pstBs,*puVar8 - 8);
                    uVar3 = (u32)*puVar8;
                }
                for (iVar5 = 0; iVar5 < (int)uVar2; iVar5 = iVar5 + 1)
                {
                    bVar1 = puVar8[puVar9[iVar5]];
                    s32Val = bVar1 - uVar3;
                    if (s32Val < 0x80)
                    {
                        if (s32Val < -0x80)
                            s32Val = s32Val + 0x100;
                    }
                    else
                        s32Val = s32Val + -0x100;
                    _HalMheSyntaxBsWriteSE(pstBs,s32Val);
                    uVar3 = (u32)bVar1;
                }
            }
            uVar6 = uVar6 + iVar4;
        } while (uVar6 < 6);
        uVar7 = uVar7 + 1;
        pauVar10 = pauVar10 + 1;
    } while (uVar7 != 4);
}

static uint32 _HalMheSyntaxWritePps(ST_HalMheBs *pstBs, ST_HalMhePps *pstPps, ST_HalSeqParam *pstSeqParam)
{
    uint32 u32PrevPos = _HalMheGetBits(pstBs);

    _HalMheSyntaxBsWriteNal(pstBs, _HalMheSyntaxNalPack(E_HEVC_NAL_TYPE_PPS_NUT, 1));

    _HalMheSyntaxBsWriteUE(pstBs, pstPps->u8PpsId);
    _HalMheSyntaxBsWriteUE(pstBs, pstPps->pstSps->u8SpsId);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWrite(pstBs, 3, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteSE(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, pstPps->s8TransformSkipEnabled);
    _HalMheSyntaxBsWriteU1(pstBs, 1);
    _HalMheSyntaxBsWriteUE(pstBs, 1);
    _HalMheSyntaxBsWriteSE(pstBs, pstPps->s8CbQpOffset);
    _HalMheSyntaxBsWriteSE(pstBs, pstPps->s8CrQpOffset);
    _HalMheSyntaxBsWriteU1(pstBs, pstPps->s8SliceChromaQpOffsetsPres);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, pstPps->s8LoopFilterAcrossSlicesEnabled);
    _HalMheSyntaxBsWriteU1(pstBs, pstPps->s8DeblockingFilterControlPres);
    if (pstPps->s8DeblockingFilterControlPres)
    {
        _HalMheSyntaxBsWriteU1(pstBs, pstPps->s8DeblockingFilterOverrideEnabled);
        _HalMheSyntaxBsWriteU1(pstBs, pstPps->s8DeblockingFilterDisabled);
        if (!pstPps->s8DeblockingFilterDisabled)
        {
            _HalMheSyntaxBsWriteSE(pstBs, pstPps->s8BetaOffset);
            _HalMheSyntaxBsWriteSE(pstBs, pstPps->s8TcOffset);
        }
    }
    _HalMheSyntaxBsWriteU1(pstBs, pstPps->s8ScalingListDataPresentFlag);
    if (pstPps->s8ScalingListDataPresentFlag)
    {
        _HalMheSyntaxWriteScalingListData(pstBs, pstSeqParam);
    }
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteUE(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);
    _HalMheSyntaxBsWriteU1(pstBs, 0);

    _HalMheSyntaxBsTrail(pstBs);

    return _HalMheGetBits(pstBs) - u32PrevPos;
}

static E_CODEC_RET _HalMheSyntaxWriteSliceHeader(ST_HalMheEncSyntax *pstHalMheEncSyntax, ST_HalSeqParam *pstSeqParam, uint8 *pu8SliceHeaderBuf, int8 s8SliceIdx)
{
    u8 bVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    u16 uVar5;
    uint16 u16NalHeader;
    uint32 uVar6;
    uint32 uVar7;
    uint32 uVar8;
    E_CODEC_RET EVar9;
    u32 uVar10;
    int iVar11;
    E_HEVC_SLICE_TYPE EVar12;
    E_HEVC_NAL_TYPE EVar13;
    ST_HalMheBs outbs;

    iVar11 = (int)s8SliceIdx;
    uVar2 = pstSeqParam->stResParam.u16EncWidth;
    uVar3 = pstSeqParam->stResParam.u16EncHeight;
    _HalMheSyntaxResetBs(&outbs,pu8SliceHeaderBuf);
    EVar12 = pstHalMheEncSyntax->stSliceHeader.eSliceType;
    bVar1 = pstHalMheEncSyntax->stSliceHeader.u8TemporalId;
    if (EVar12 == E_HEVC_SLICE_TYPE_I)
    {
        if (pstHalMheEncSyntax->stSliceHeader.u16Poc == 0)
        {
            EVar13 = E_HEVC_NAL_TYPE_IDR_W_RADL;
            goto LAB_6001eaf2;
        }
    }
    else if ((EVar12 == E_HEVC_SLICE_TYPE_P) && (bVar1 != 0))
    {
        EVar13 = E_HEVC_NAL_TYPE_TSA_N;
        goto LAB_6001eaf2;
    }
    EVar13 = E_HEVC_NAL_TYPE_TRAIL_R;
LAB_6001eaf2:
    pstHalMheEncSyntax->stSliceHeader.eNalType = EVar13;
    u16NalHeader = _HalMheSyntaxNalPack((short)pstHalMheEncSyntax->stSliceHeader.eNalType,bVar1 + 1) ;
    uVar6 = _HalMheSyntaxBsWriteNal(&outbs,u16NalHeader);
    uVar7 = _HalMheGetBits(&outbs);
    _HalMheSyntaxBsWriteU1(&outbs,(u32)(iVar11 == 0));
    if (pstHalMheEncSyntax->stSliceHeader.eNalType - E_HEVC_NAL_TYPE_BLA_W_LP < 8)
        _HalMheSyntaxBsWriteU1(&outbs,0);
    _HalMheSyntaxBsWriteUE(&outbs,(u32)(pstHalMheEncSyntax->stSliceHeader.pstPps)->u8PpsId);
    if (0 < iVar11)
    {
        uVar4 = pstSeqParam->stMulitSlice.u16SliceRowCount;
        uVar5 = pstSeqParam->stResParam.u16EncWidth;
        uVar8 = HalVcodecMathCeilLog2(((uVar2 + 0x3f) >> 6) * ((uVar3 + 0x3f) >> 6));
        _HalMheSyntaxBsWrite(&outbs,uVar8,((uVar5 + 0x3f) >> 6) * (u32)uVar4 * iVar11);
    }
    _HalMheSyntaxBsWriteUE(&outbs,pstHalMheEncSyntax->stSliceHeader.eSliceType);
    if (1 < pstHalMheEncSyntax->stSliceHeader.eNalType - E_HEVC_NAL_TYPE_IDR_W_RADL)
    {
        uVar10 = (u32)pstHalMheEncSyntax->stSps.u8Log2MaxPocLsb;
        _HalMheSyntaxBsWrite(&outbs,uVar10,(u32)pstHalMheEncSyntax->stSliceHeader.u16Poc & ((1 << uVar10) - 1U));
        _HalMheSyntaxBsWriteU1(&outbs,1);
        uVar10 = (u32)pstHalMheEncSyntax->stSps.u8NumShortTermRefPicSets;
        if (1 < uVar10)
        {
            uVar8 = HalVcodecMathCeilLog2(uVar10);
            if (uVar8 == 0)
            {
                VenLogE("short_term_ref_pic_set_idx bit must > 0, %d\n", (u32)pstHalMheEncSyntax->stSps.u8NumShortTermRefPicSets);
                uVar8 = 1;
            }
            _HalMheSyntaxBsWrite(&outbs,uVar8,(u32)pstHalMheEncSyntax->stSliceHeader.u8ShortTermRefPicSetIdx);
        }
        if ((pstHalMheEncSyntax->stSps.s8LongTermRefPicsPres != 0) && (_HalMheSyntaxBsWriteUE(&outbs,(u32)pstHalMheEncSyntax->stSliceHeader.u8NumLongTermPics), pstHalMheEncSyntax->stSliceHeader.u8NumLongTermPics != 0))
        {
            _HalMheSyntaxBsWrite(&outbs,(u32)pstHalMheEncSyntax->stSps.u8Log2MaxPocLsb, (u32)pstHalMheEncSyntax->stSliceHeader.u16PocLsbLt[0]);
            _HalMheSyntaxBsWriteU1(&outbs,(u32)pstHalMheEncSyntax->stSliceHeader.u8UsedByCurrPicLtFlag[0]);
            _HalMheSyntaxBsWriteU1(&outbs,(u32)pstHalMheEncSyntax->stSliceHeader.u8DeltaPocMsbPresentFlag[0]);
            if (pstHalMheEncSyntax->stSliceHeader.u8DeltaPocMsbPresentFlag[0] != 0)
                _HalMheSyntaxBsWriteUE(&outbs,(u32)pstHalMheEncSyntax->stSliceHeader.u8DeltaPocMsbCycleLt[0]);
        }
        if (pstHalMheEncSyntax->stSps.s8TemporalMvpEnable != 0)
            _HalMheSyntaxBsWriteU1(&outbs,(u32)pstHalMheEncSyntax->stSliceHeader.u8SliceTemporalMvpEnabledFlag);
    }
    if (pstHalMheEncSyntax->stSps.s8SaoEnabled != 0)
    {
        _HalMheSyntaxBsWriteU1(&outbs,1);
        _HalMheSyntaxBsWriteU1(&outbs,1);
    }
    if (pstHalMheEncSyntax->stSliceHeader.eSliceType < E_HEVC_SLICE_TYPE_I)
    {
        _HalMheSyntaxBsWriteU1(&outbs,0);
        _HalMheSyntaxBsWriteUE(&outbs,3);
    }
    _HalMheSyntaxBsWriteSE(&outbs,pstHalMheEncSyntax->stSliceHeader.u8Qp - 0x1a);
    if (pstHalMheEncSyntax->stPps.s8SliceChromaQpOffsetsPres != 0)
    {
        _HalMheSyntaxBsWriteSE(&outbs,(int)pstHalMheEncSyntax->stPps.s8CbQpOffset);
        _HalMheSyntaxBsWriteSE(&outbs,(int)pstHalMheEncSyntax->stPps.s8CrQpOffset);
    }
    if (pstHalMheEncSyntax->stPps.s8DeblockingFilterOverrideEnabled != 0)
        _HalMheSyntaxBsWriteU1(&outbs,(u32)pstHalMheEncSyntax->stSliceHeader.u8DeblockingFilterOverrideFlag);
    if ((pstHalMheEncSyntax->stSliceHeader.u8DeblockingFilterOverrideFlag != 0) && (_HalMheSyntaxBsWriteU1 (&outbs,(u32)pstHalMheEncSyntax->stSliceHeader. u8SliceDeblockingFilterDisabledFlag), pstHalMheEncSyntax->stSliceHeader.u8SliceDeblockingFilterDisabledFlag == 0))
    {
        _HalMheSyntaxBsWriteSE(&outbs,(int)pstHalMheEncSyntax->stSliceHeader.s8SliceBetaOffsetDiv2);
        _HalMheSyntaxBsWriteSE(&outbs,(int)pstHalMheEncSyntax->stSliceHeader.s8SliceTcOffsetDiv2);
    }
    if ((pstHalMheEncSyntax->stPps.s8LoopFilterAcrossSlicesEnabled != 0) && (pstHalMheEncSyntax->stPps.s8DeblockingFilterDisabled == 0))
    {
        pstHalMheEncSyntax->stSliceHeader.u8SliceLoopFilterAcrossSlicesEnabledFlag = 1;
        _HalMheSyntaxBsWriteU1(&outbs,1);
    }
    _HalMheSyntaxBsTrail(&outbs);
    _HalMheSyntaxFlushBs(&outbs);
    uVar8 = _HalMheGetBits(&outbs);
    EVar9 = uVar8 + (uVar6 - uVar7);
    if (0x80 < EVar9)
    {
        VenLogE("slice header size:%d>%d\n",(u32)pstHalMheEncSyntax->u8SliceHeaderLen,0x80);
        EVar9 = E_CODEC_RET_SUCCESS;
    }
    return EVar9;
}

static uint8 _HalMheCalcPocMsbLt(uint32 u32CurPoc, uint32 u32LtRefPoc, uint32 u32MaxPocLsb)
{
    uint32 u32CurPocLsb;
    uint32 u32CurPocMsb;
    uint32 u32RefPocLsb;
    uint32 u32RefPocMsb;

    u32RefPocLsb = u32LtRefPoc % u32MaxPocLsb;
    u32RefPocMsb = u32LtRefPoc - u32RefPocLsb;
    u32CurPocLsb = u32CurPoc % u32MaxPocLsb;
    u32CurPocMsb = u32CurPoc - u32CurPocLsb;

    return (u32CurPocMsb - u32RefPocMsb) / u32MaxPocLsb;
}

static uint8 _HalMheSyntaxIsStRefLt(ST_HalFrameParam *pstFrameParam, ST_HalShortTermEntry *pstCurShortTerm)
{
    uint16 u16PocWrapper = pstFrameParam->stCurFrameRpsInfo.u16PocOfLongTermRefPic;
    uint16 u16RefPoc;
    int32  i;

    for (i = 0; i < pstCurShortTerm->u8RefNumInRps; i++)
    {
        u16RefPoc = pstFrameParam->u16Poc + pstCurShortTerm->s8DeltaPoc[i];
        if (u16RefPoc == u16PocWrapper)
        {
            return 1;
        }
    }

    return 0;
}

E_CODEC_RET HalMheSyntaxInit(ST_HalMheEncSyntax *pstHalMheEncSyntax)
{
    ST_HalMheVps         *pstVps         = &pstHalMheEncSyntax->stVps;
    ST_HalMheSps         *pstSps         = &pstHalMheEncSyntax->stSps;
    ST_HalMhePps         *pstPps         = &pstHalMheEncSyntax->stPps;
    ST_HalMheSliceHeader *pstSliceHeader = &pstHalMheEncSyntax->stSliceHeader;

    _HalMheSyntaxInitVps(pstVps);
    _HalMheSyntaxInitSps(pstSps);
    _HalMheSyntaxInitPps(pstPps);
    _HalMheSyntaxInitSliceHeader(pstSliceHeader);

    pstSps->pstVps         = pstVps;
    pstPps->pstSps         = pstSps;
    pstSliceHeader->pstSps = pstSps;
    pstSliceHeader->pstPps = pstPps;

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMheSyntaxSeqCfg(ST_HalMheEncSyntax *pstHalMheEncSyntax, ST_HalSeqParam *pstSeqParam)
{
    u16 uVar1;
    u16 uVar2;
    uint8 uVar3;
    int8 iVar4;
    u8 uVar5;
    u8 uVar6;
    u8 uVar7;
    u8 uVar8;
    u16 uVar9;
    u16 uVar10;
    u16 uVar11;
    int32 iVar12;
    u32 uVar13;
    uint32 uVar14;
    uint32 uVar15;
    u32 uVar16;
    uint32 uVar17;
    int iVar18;
    u32 v0;
    int iVar19;
    unsigned char bVar20;
    ST_HalMheBs stOutBs;

    CamOsMemset(&stOutBs,0,0x14);
    pstHalMheEncSyntax->stVps.u8MaxDecPicBufferingMinus1[0] = pstSeqParam->stDpbBufPool.s8VirBufNum + 0xff;
    iVar12 = _HalMheSyntaxCalcLevel(pstSeqParam);
    pstHalMheEncSyntax->stVps.stProfileTileLevel.u8Level = (uint8)iVar12;
    uVar1 = pstSeqParam->stResParam.u16EncWidthAlign;
    pstHalMheEncSyntax->stSps.u16PicWidthAlign = uVar1;
    uVar2 = pstSeqParam->stResParam.u16EncHeightAlign;
    pstHalMheEncSyntax->stSps.u16PicHeightAlign = uVar2;
    *(u16 *)((char *)&iVar18 + 0) = pstSeqParam->stResParam.u16EncWidth;
    *(u16 *)((char *)&iVar18 + 2) = pstSeqParam->stResParam.u16EncHeight;
    *(u16 *)((char *)&iVar19 + 0) = pstHalMheEncSyntax->stSps.u16PicWidthAlign;
    *(u16 *)((char *)&iVar19 + 2) = pstHalMheEncSyntax->stSps.u16PicHeightAlign;
    if (iVar19 == iVar18)
    {
        pstHalMheEncSyntax->stSps.s8ConformanceWindow = 0;
        pstHalMheEncSyntax->stSps.u16CropLeft = 0;
        pstHalMheEncSyntax->stSps.u16CropRight = 0;
        pstHalMheEncSyntax->stSps.u16CropTop = 0;
        pstHalMheEncSyntax->stSps.u16CropBottom = 0;
    }
    else
    {
        pstHalMheEncSyntax->stSps.u16CropLeft = 0;
        pstHalMheEncSyntax->stSps.s8ConformanceWindow = 1;
        pstHalMheEncSyntax->stSps.u16CropTop = 0;
        pstHalMheEncSyntax->stSps.u16CropRight = (uint16)((int)((u32)uVar1 - (u32)pstSeqParam->stResParam.u16EncWidth) >> 1);
        pstHalMheEncSyntax->stSps.u16CropBottom = (uint16)((int)((u32)uVar2 - (u32)pstSeqParam->stResParam.u16EncHeight) >> 1);
    }
    pstHalMheEncSyntax->stSps.u8MaxDecPicBufferingMinus1[0] = pstSeqParam->stDpbBufPool.s8VirBufNum + 0xff;
    uVar3 = pstSeqParam->u8LongTermFlag;
    pstHalMheEncSyntax->stSps.stProfileTileLevel.u8Level = (uint8)iVar12;
    pstHalMheEncSyntax->stSps.s8LongTermRefPicsPres = uVar3;
    pstHalMheEncSyntax->stSps.s8SaoEnabled = pstSeqParam->u8SaoEnFlag;
    bVar20 = pstSeqParam->stScalingListInfo.eScalingListMode == E_HAL_SCALING_LIST_ON;
    pstHalMheEncSyntax->stSps.s8ScalingListEnable = bVar20;
    pstHalMheEncSyntax->stPps.s8DeblockingFilterDisabled = pstSeqParam->stDblkParam.u8DisableDblk;
    pstHalMheEncSyntax->stPps.s8LoopFilterAcrossSlicesEnabled = pstSeqParam->stDblkParam.u8LfCrossSliceBoundaryEnable;
    pstHalMheEncSyntax->stPps.s8BetaOffset = pstSeqParam->stDblkParam.s8BetaOffsetDiv2;
    pstHalMheEncSyntax->stPps.s8TcOffset = pstSeqParam->stDblkParam.s8AlphaOffsetDiv2;
    pstHalMheEncSyntax->stPps.s8CbQpOffset = pstSeqParam->stTransParam.s8CbQpOffset;
    iVar4 = pstSeqParam->stTransParam.s8CrQpOffset;
    pstHalMheEncSyntax->stPps.s8ScalingListDataPresentFlag = bVar20;
    pstHalMheEncSyntax->stPps.s8CrQpOffset = iVar4;
    pstHalMheEncSyntax->stPps.s8TransformSkipEnabled = pstSeqParam->u8TransformSkip;
    uVar13 = *(u32 *)&pstSeqParam->stAv1eVui;
    uVar14 = pstSeqParam->stAv1eVui.stAv1eTimingInfo.u32NumUnintsInDisplayTick;
    uVar5 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 8);
    uVar6 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 9);
    uVar7 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 10);
    uVar8 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 0xb);
    uVar16 = *(u32 *)&pstSeqParam->stAv1eVui.stAv1eTimingInfo.s8EqualPictureInterval ;
    pstHalMheEncSyntax->stSps.stVui.stAspectRatioInfo.s8AspectRatioInfoPresentFlag = (s8)uVar13;
    pstHalMheEncSyntax->stSps.stVui.stAspectRatioInfo.u8AspectRatioIdc = (s8)((u32)uVar13 >> 8);
    pstHalMheEncSyntax->stSps.stVui.stAspectRatioInfo.u16SarW = (short)((u32)uVar13 >> 0x10);
    *(uint32 *)&pstHalMheEncSyntax->stSps.stVui.stAspectRatioInfo.u16SarH = uVar14;
    pstHalMheEncSyntax->stSps.stVui.stVideoSignal.s8VideoSignalPres = uVar5;
    pstHalMheEncSyntax->stSps.stVui.stVideoSignal.s8VideoFormat = uVar6;
    pstHalMheEncSyntax->stSps.stVui.stVideoSignal.s8VideoFullRange = uVar7;
    pstHalMheEncSyntax->stSps.stVui.stVideoSignal.s8ColourDescPres = uVar8;
    *(u32 *)&pstHalMheEncSyntax->stSps.stVui.stVideoSignal.s8ColourPrimaries = uVar16;
    uVar5 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 0x11);
    uVar6 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 0x12);
    uVar7 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 0x13);
    uVar14 = *(uint32 *)((int)&pstSeqParam->stAv1eVui + 0x14);
    uVar15 = pstSeqParam->stAv1eVui.stBufferModel.u32NumUnitsInDecodingTick;
    uVar17 = *(uint32 *) &pstSeqParam->stAv1eVui.stBufferModel.s8EncoderDecoderBufferDelayLengthMinus1 ;
    pstHalMheEncSyntax->stSps.stVui.stTimingInfo.u8TimingInfoPres = *(u8 *)((int)&pstSeqParam->stAv1eVui + 0x10);
    pstHalMheEncSyntax->stSps.stVui.stTimingInfo.u8PocProportionalToTimingFlag = uVar5;
    pstHalMheEncSyntax->stSps.stVui.stTimingInfo.u8HrdParametersPres = uVar6;
    *((u8 *)&pstHalMheEncSyntax->stSps.stVui.stTimingInfo + 0x3) = uVar7;
    pstHalMheEncSyntax->stSps.stVui.stTimingInfo.u32NumUnitsInTick = uVar14;
    pstHalMheEncSyntax->stSps.stVui.stTimingInfo.u32TimeScale = uVar15;
    pstHalMheEncSyntax->stSps.stVui.stTimingInfo.u32NumTicksPocDiffOneMinus1 = uVar17;
    uVar5 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 0x24);
    uVar6 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 0x25);
    uVar9 = *(u16 *)((int)&pstSeqParam->stAv1eVui + 0x26);
    uVar10 = *(u16 *)((int)&pstSeqParam->stAv1eVui + 0x28);
    uVar11 = *(u16 *)((int)&pstSeqParam->stAv1eVui + 0x2a);
    iVar18 = pstSeqParam->stAv1eVui.s32OperatingPointIdc[1];
    *(u32 *)&pstHalMheEncSyntax->stSps.stVui.StChromaLocInfo = *(u32 *)((int)&pstSeqParam->stAv1eVui + 0x20);
    pstHalMheEncSyntax->stSps.stVui.stDispWin.u8DefaultDisplayWindowFlag = uVar5;
    *((u8 *)&pstHalMheEncSyntax->stSps.stVui.stDispWin + 0x1) = uVar6;
    pstHalMheEncSyntax->stSps.stVui.stDispWin.u16DefDispWinLeftOffset = uVar9;
    pstHalMheEncSyntax->stSps.stVui.stDispWin.u16DefDispWinRightOffset = uVar10;
    pstHalMheEncSyntax->stSps.stVui.stDispWin.u16DefDispWinTopOffset = uVar11;
    *(int *)&pstHalMheEncSyntax->stSps.stVui.stDispWin.u16DefDispWinBottomOffset = iVar18;
    pstHalMheEncSyntax->stSps.s8TemporalMvpEnable = pstSeqParam->u8TmvpEnable;
    pstHalMheEncSyntax->stSps.s8StrongIntraSmoothingEnabled = pstSeqParam->u8IntraStrongSmooth;
    _HalMheSyntaxResetBs(&stOutBs,pstHalMheEncSyntax->u8VpsSpsPpsHeaderBuf);
    _HalMheSyntaxWriteVps(&stOutBs,&pstHalMheEncSyntax->stVps);
    _HalMheSyntaxWriteSps(&stOutBs,&pstHalMheEncSyntax->stSps,&pstSeqParam->stDpbRps);
    _HalMheSyntaxWritePps(&stOutBs,&pstHalMheEncSyntax->stPps,pstSeqParam);
    _HalMheSyntaxFlushBs(&stOutBs);
    uVar14 = _HalMheGetBits(&stOutBs);
    v0 = uVar14 & 0xffff;
    pstHalMheEncSyntax->u16VpsSpsPpsHeaderLen = (uint16)uVar14;
    if (0x930 < v0)
        VenLogE("vps sps pps header size:%d>%d\n",v0,0x930);
    return (u32)(0x930 < v0);
}

E_CODEC_RET HalMheSyntaxEncSliceHeader(ST_HalMheEncSyntax *pstHalMheEncSyntax, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    u8 bVar1;
    uint8 uVar2;
    E_CODEC_RET EVar3;
    u32 uVar4;
    uint32 u32MaxPocLsb;
    u8 *pbVar5;

    uVar2 = pstFrameParam->stCurFrameRpsInfo.s8CurRpsIdx;
    bVar1 = pstSeqParam->stMulitSlice.u8SliceNum;
    pbVar5 = pstSeqParam->stRiscvFrameBuf.pVirtAddr;
    if ((s8)uVar2 < 0)
    {
        pstHalMheEncSyntax->stSliceHeader.eSliceType = E_HEVC_SLICE_TYPE_I;
        pstHalMheEncSyntax->stSliceHeader.u8ShortTermRefPicSetIdx = 0;
    }
    else
    {
        pstHalMheEncSyntax->stSliceHeader.u8ShortTermRefPicSetIdx = uVar2;
        pstHalMheEncSyntax->stSliceHeader.eSliceType = E_HEVC_SLICE_TYPE_P;
        if ((pstSeqParam->u8LongTermFlag == 0) || (uVar2 = _HalMheSyntaxIsStRefLt (pstFrameParam, pstSeqParam->stDpbRps.stShortTerm + pstFrameParam->stCurFrameRpsInfo.s8CurStRpsIdx), uVar2 != 0))
        {
            pstHalMheEncSyntax->stSliceHeader.u8NumLongTermPics = 0;
            pstHalMheEncSyntax->stSliceHeader.u16PocLsbLt[0] = 0;
            pstHalMheEncSyntax->stSliceHeader.u8UsedByCurrPicLtFlag[0] = 0;
            pstHalMheEncSyntax->stSliceHeader.u8DeltaPocMsbPresentFlag[0] = 0;
            pstHalMheEncSyntax->stSliceHeader.u8DeltaPocMsbCycleLt[0] = 0;
        }
        else
        {
            uVar4 = (u32)pstHalMheEncSyntax->stSps.u8Log2MaxPocLsb;
            pstHalMheEncSyntax->stSliceHeader.u8NumLongTermPics = 1;
            u32MaxPocLsb = 1 << uVar4;
            pstHalMheEncSyntax->stSliceHeader.u16PocLsbLt[0] = ((short)u32MaxPocLsb - 1U) & pstFrameParam->stCurFrameRpsInfo.u16PocOfLongTermRefPic;
            pstHalMheEncSyntax->stSliceHeader.u8UsedByCurrPicLtFlag[0] = pstFrameParam->stCurFrameRpsInfo.u8RefLongterm != 0;
            if (pstFrameParam->stCurFrameRpsInfo.u16PocOfLongTermRefPic < uVar4)
            {
                pstHalMheEncSyntax->stSliceHeader.u8DeltaPocMsbPresentFlag[0] = 0;
                uVar2 = 0;
            }
            else
            {
                pstHalMheEncSyntax->stSliceHeader.u8DeltaPocMsbPresentFlag[0] = 1;
                uVar2 = _HalMheCalcPocMsbLt((u32)pstHalMheEncSyntax->stSliceHeader.u16Poc, (u32)pstFrameParam->stCurFrameRpsInfo.u16PocOfLongTermRefPic, u32MaxPocLsb);
            }
            pstHalMheEncSyntax->stSliceHeader.u8DeltaPocMsbCycleLt[0] = uVar2;
        }
    }
    pstHalMheEncSyntax->stSliceHeader.u16Poc = pstFrameParam->u16Poc;
    pstHalMheEncSyntax->stSliceHeader.u8Qp = pstFrameParam->stCurFrameRcInfo.u8SliceQp;
    pstHalMheEncSyntax->stSliceHeader.u8SliceTemporalMvpEnabledFlag = pstSeqParam->u8TmvpEnable;
    *pbVar5 = bVar1;
    EVar3 = _HalMheSyntaxWriteSliceHeader(pstHalMheEncSyntax,pstSeqParam,pstHalMheEncSyntax->u8SliceHeaderBuf,0);
    pstHalMheEncSyntax->u8SliceHeaderLen = (uint8)EVar3;
    if ((EVar3 & 0xff) == E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. hevc write slice 0 header error\n","hal_mhe_syntax.c",0x5b6);
        EVar3 = E_CODEC_RET_FAIL;
    }
    else
    {
        for (uVar4 = 1; uVar4 < bVar1; uVar4 = (u32)(s8)((int8)uVar4 + 1))
        {
            EVar3 = _HalMheSyntaxWriteSliceHeader(pstHalMheEncSyntax,pstSeqParam,pbVar5 + uVar4 * 0x10,(int8)uVar4);
            pbVar5[uVar4] = (u8)EVar3;
            if ((EVar3 & 0xff) == E_CODEC_RET_SUCCESS)
            {
                VenLogE("%s %d. hevc write slice %d header error\n","hal_mhe_syntax.c",0x5c0,uVar4);
                break;
            }
        }
        EVar3 = E_CODEC_RET_SUCCESS;
    }
    return EVar3;
}
