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

static E_HEVC_LEVEL_IDC _HalMheSyntaxCalcLevel(ST_HalSeqParam *pstSeqParam)
{
    int32  i;
    uint32 u32WidthAlignMinBlock  = pstSeqParam->stResParam.u16EncWidthAlign;
    uint32 u32HeightAlignMinBlock = pstSeqParam->stResParam.u16EncHeightAlign;
    uint32 u32LumaSamples         = u32WidthAlignMinBlock * u32HeightAlignMinBlock;
    uint32 u32FrmRateDen          = pstSeqParam->stRcParam.u32SrcFrmRateDen ? pstSeqParam->stRcParam.u32SrcFrmRateDen : 1;
    uint32 u32SamplesPerSec       = (uint64)pstSeqParam->stRcParam.u32SrcFrmRateNum * u32LumaSamples / u32FrmRateDen;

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

static void _HalMheSyntaxResetBs(ST_HalMheBs *pstBs, uint8 *pu8Buf)
{
    pstBs->pu8CurrPos      = pu8Buf;
    pstBs->u8LeftCnt       = VEN_BS_CACHE_BITS;
    pstBs->u8ZeroCnt       = 0;
    pstBs->u32BitsPos      = 0;
    pstBs->u32CodeBit      = 0;
    pstBs->u32EmulationCnt = 0;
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
    {
        VenLogE("%s len overflow u32DataLen=%d, u32Data=0x%x\n", VENC_FILE_NAME, u32DataLen, u32Data);
    }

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

static int32 _HalMheSyntaxBsWriteNal(ST_HalMheBs *pstBs, uint16 u16NalHeader)
{
    if (u16NalHeader)
    {
        *pstBs->pu8CurrPos++ = 0;
    }

    *pstBs->pu8CurrPos++ = 0;
    *pstBs->pu8CurrPos++ = 0;
    *pstBs->pu8CurrPos++ = 1;
    *pstBs->pu8CurrPos++ = u16NalHeader >> 8;
    *pstBs->pu8CurrPos++ = u16NalHeader & 0xff;

    pstBs->u8LeftCnt  = VEN_BS_CACHE_BITS;
    pstBs->u8ZeroCnt  = 0;
    pstBs->u32CodeBit = 0;
    pstBs->u32BitsPos += 48;

    return 48;
}

static void _HalMheSyntaxInitPtl(ST_HalMheProfileTileLevel *pstPtl)
{
    pstPtl->u8Profile = 1;
    pstPtl->u8Level   = E_HEVC_LEVEL_5_1;
}

static void _HalMheSyntaxInitVui(ST_HalMheVui *pstVui)
{
    CamOsMemset(pstVui, 0, sizeof(ST_HalMheVui));

    pstVui->stVideoSignal.s8VideoSignalPres = 0;
    pstVui->stVideoSignal.s8VideoFormat     = 5;
    pstVui->stVideoSignal.s8VideoFullRange  = 1;
    pstVui->stVideoSignal.s8ColourDescPres  = 0;
    pstVui->stVideoSignal.s8ColourPrimaries = 1;
    pstVui->stVideoSignal.s8TransfCharacter = 1;
    pstVui->stVideoSignal.s8MatrixCoeffs    = 1;

    pstVui->stTimingInfo.u8TimingInfoPres              = 1;
    pstVui->stTimingInfo.u8PocProportionalToTimingFlag = 0;
    pstVui->stTimingInfo.u32NumUnitsInTick             = 0;
    pstVui->stTimingInfo.u32TimeScale                  = 0;
    pstVui->stTimingInfo.u32NumTicksPocDiffOneMinus1   = 0;

    pstVui->StChromaLocInfo.u8ChromaLocInfoPresentFlag = 0;
    pstVui->stDispWin.u8DefaultDisplayWindowFlag       = 0;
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
    ST_HalScalingListInfo        *pstScalingListInfo = &pstSeqParam->stScalingListInfo;
    E_HEVC_SCALING_LIST_SIZE_ID   eSizeId;
    E_HEVC_SCALING_LIST_MATRIX_ID eMatrixId;

    for (eSizeId = E_HEVC_SCALING_LIST_SIZE_ID_4x4; eSizeId < E_HEVC_SCALING_LIST_SIZE_ID_MAX; eSizeId++)
    {
        for (eMatrixId = E_HEVC_SCALING_LIST_MATRIX_ID_INTRA_Y; eMatrixId < E_HEVC_SCALING_LIST_MATRIX_ID_MAX;
             eMatrixId += eSizeId == E_HEVC_SCALING_LIST_SIZE_ID_32x32 ? 3 : 1)
        {
            if (!g_u8HevcScalingListMatrixSupport[eSizeId][eMatrixId])
            {
                _HalMheSyntaxBsWriteU1(pstBs, 0);
                _HalMheSyntaxBsWriteUE(pstBs, 1);
            }
            else
            {
                int32  i;
                int32  s32Data;
                int32  s32NextCoef = 8;
                int32  s32CoefNum  = HalVcodecMathUintMin(64, 1 << (4 + (eSizeId << 1)));
                uint8 *pu8listEntry;
                uint8 *pu8ScanOrderEntry;

                if (eSizeId == E_HEVC_SCALING_LIST_SIZE_ID_4x4)
                {
                    if (eMatrixId == E_HEVC_SCALING_LIST_MATRIX_ID_INTRA_Y)
                    {
                        pu8listEntry = pstScalingListInfo->scalinglist_intra4x4_luma;
                    }
                    else if (eMatrixId == E_HEVC_SCALING_LIST_MATRIX_ID_INTER_Y)
                    {
                        pu8listEntry = pstScalingListInfo->scalinglist_inter4x4_luma;
                    }
                    else
                    {
                        return;
                    }
                    pu8ScanOrderEntry = g_u8HevcMatrix4x4ScanOrder;
                }
                else if (eSizeId == E_HEVC_SCALING_LIST_SIZE_ID_8x8)
                {
                    if (eMatrixId == E_HEVC_SCALING_LIST_MATRIX_ID_INTRA_Y)
                    {
                        pu8listEntry = pstScalingListInfo->scalinglist_intra8x8_luma;
                    }
                    else if (eMatrixId == E_HEVC_SCALING_LIST_MATRIX_ID_INTER_Y)
                    {
                        pu8listEntry = pstScalingListInfo->scalinglist_inter8x8_luma;
                    }
                    else
                    {
                        return;
                    }
                    pu8ScanOrderEntry = g_u8HevcMatrix8x8ScanOrder;
                }
                else
                {
                    if (eMatrixId == E_HEVC_SCALING_LIST_MATRIX_ID_INTRA_Y)
                    {
                        pu8listEntry = pstScalingListInfo->scalinglist_intra16x16_32x32;
                    }
                    else if (eMatrixId == E_HEVC_SCALING_LIST_MATRIX_ID_INTER_Y)
                    {
                        pu8listEntry = pstScalingListInfo->scalinglist_inter16x16_32x32;
                    }
                    else
                    {
                        return;
                    }
                    pu8ScanOrderEntry = g_u8HevcMatrix8x8ScanOrder;
                }

                _HalMheSyntaxBsWriteU1(pstBs, 1);
                if (eSizeId > E_HEVC_SCALING_LIST_SIZE_ID_8x8)
                {
                    _HalMheSyntaxBsWriteSE(pstBs, pu8listEntry[0] - 8);
                    s32NextCoef = pu8listEntry[0];
                }

                for (i = 0; i < s32CoefNum; i++)
                {
                    s32Data     = pu8listEntry[pu8ScanOrderEntry[i]] - s32NextCoef;
                    s32NextCoef = pu8listEntry[pu8ScanOrderEntry[i]];
                    if (s32Data > 127)
                    {
                        s32Data -= 256;
                    }
                    else if (s32Data < -128)
                    {
                        s32Data += 256;
                    }
                    _HalMheSyntaxBsWriteSE(pstBs, s32Data);
                }
            }
        }
    }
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

static uint32 _HalMheSyntaxWriteSliceHeader(ST_HalMheEncSyntax *pstHalMheEncSyntax, ST_HalSeqParam *pstSeqParam, uint8 *pu8SliceHeaderBuf,
                                            int8 s8SliceIdx)
{
    ST_HalMhePps         *pstPps         = &pstHalMheEncSyntax->stPps;
    ST_HalMheSps         *pstSps         = &pstHalMheEncSyntax->stSps;
    ST_HalMheSliceHeader *pstSliceHeader = &pstHalMheEncSyntax->stSliceHeader;
    ST_HalMheBs           outbs;
    ST_HalMheBs          *pstBs = &outbs;
    uint32                u32PrevPos;
    uint32                u32NalSize;
    uint32                u32NumBits;
    uint32                u32PicSizeInCtb = ((pstSeqParam->stResParam.u16EncWidth + 63u) / 64) * ((pstSeqParam->stResParam.u16EncHeight + 63u) / 64);
    uint32                u32SliceSegmentAddress;
    uint32                u32BitLen;

    _HalMheSyntaxResetBs(pstBs, pu8SliceHeaderBuf);

    if (pstSliceHeader->eSliceType == E_HEVC_SLICE_TYPE_I && pstSliceHeader->u16Poc == 0)
    {
        pstSliceHeader->eNalType = E_HEVC_NAL_TYPE_IDR_W_RADL;
    }
    else if (pstSliceHeader->eSliceType == E_HEVC_SLICE_TYPE_P && pstSliceHeader->u8TemporalId)
    {
        pstSliceHeader->eNalType = E_HEVC_NAL_TYPE_TSA_N;
    }
    else
    {
        pstSliceHeader->eNalType = E_HEVC_NAL_TYPE_TRAIL_R;
    }

    u32NalSize = _HalMheSyntaxBsWriteNal(pstBs, _HalMheSyntaxNalPack(pstSliceHeader->eNalType, pstSliceHeader->u8TemporalId + 1));
    u32PrevPos = _HalMheGetBits(pstBs);

    _HalMheSyntaxBsWriteU1(pstBs, s8SliceIdx == 0);
    if (pstSliceHeader->eNalType >= E_HEVC_NAL_TYPE_BLA_W_LP && pstSliceHeader->eNalType <= E_HEVC_NAL_TYPE_RSV_IRAP_VCL23)
    {
        _HalMheSyntaxBsWriteU1(pstBs, 0);
    }
    _HalMheSyntaxBsWriteUE(pstBs, pstSliceHeader->pstPps->u8PpsId);
    if (s8SliceIdx > 0)
    {
        u32SliceSegmentAddress = s8SliceIdx * pstSeqParam->stMulitSlice.u16SliceRowCount * ((pstSeqParam->stResParam.u16EncWidth + 63u) / 64);
        u32NumBits             = HalVcodecMathCeilLog2(u32PicSizeInCtb);
        _HalMheSyntaxBsWrite(pstBs, u32NumBits, u32SliceSegmentAddress);
    }

    _HalMheSyntaxBsWriteUE(pstBs, pstSliceHeader->eSliceType);
    if (pstSliceHeader->eNalType != E_HEVC_NAL_TYPE_IDR_W_RADL && pstSliceHeader->eNalType != E_HEVC_NAL_TYPE_IDR_N_LP)
    {
        _HalMheSyntaxBsWrite(pstBs, pstSps->u8Log2MaxPocLsb, pstSliceHeader->u16Poc & ((1 << pstSps->u8Log2MaxPocLsb) - 1));
        _HalMheSyntaxBsWriteU1(pstBs, 1);
        if (pstSps->u8NumShortTermRefPicSets > 1)
        {
            u32NumBits = HalVcodecMathCeilLog2(pstSps->u8NumShortTermRefPicSets);
            if (u32NumBits == 0)
            {
                VenLogE("short_term_ref_pic_set_idx bit must > 0, %d\n", pstSps->u8NumShortTermRefPicSets);
                u32NumBits = 1;
            }
            _HalMheSyntaxBsWrite(pstBs, u32NumBits, pstSliceHeader->u8ShortTermRefPicSetIdx);
        }
        if (pstSps->s8LongTermRefPicsPres)
        {
            _HalMheSyntaxBsWriteUE(pstBs, pstSliceHeader->u8NumLongTermPics);
            if (pstSliceHeader->u8NumLongTermPics)
            {
                _HalMheSyntaxBsWrite(pstBs, pstSps->u8Log2MaxPocLsb, pstSliceHeader->u16PocLsbLt[0]);
                _HalMheSyntaxBsWriteU1(pstBs, pstSliceHeader->u8UsedByCurrPicLtFlag[0]);
                _HalMheSyntaxBsWriteU1(pstBs, pstSliceHeader->u8DeltaPocMsbPresentFlag[0]);
                if (pstSliceHeader->u8DeltaPocMsbPresentFlag[0])
                {
                    _HalMheSyntaxBsWriteUE(pstBs, pstSliceHeader->u8DeltaPocMsbCycleLt[0]);
                }
            }
        }
        if (pstSps->s8TemporalMvpEnable)
        {
            _HalMheSyntaxBsWriteU1(pstBs, pstSliceHeader->u8SliceTemporalMvpEnabledFlag);
        }
    }

    if (pstSps->s8SaoEnabled)
    {
        _HalMheSyntaxBsWriteU1(pstBs, 1);
        _HalMheSyntaxBsWriteU1(pstBs, 1);
    }

    if (pstSliceHeader->eSliceType == E_HEVC_SLICE_TYPE_P || pstSliceHeader->eSliceType == E_HEVC_SLICE_TYPE_B)
    {
        _HalMheSyntaxBsWriteU1(pstBs, 0);
        _HalMheSyntaxBsWriteUE(pstBs, 2);
    }

    _HalMheSyntaxBsWriteSE(pstBs, pstSliceHeader->u8Qp - 26);
    if (pstPps->s8SliceChromaQpOffsetsPres)
    {
        _HalMheSyntaxBsWriteSE(pstBs, pstPps->s8CbQpOffset);
        _HalMheSyntaxBsWriteSE(pstBs, pstPps->s8CrQpOffset);
    }

    if (pstPps->s8DeblockingFilterOverrideEnabled)
    {
        _HalMheSyntaxBsWriteU1(pstBs, pstSliceHeader->u8DeblockingFilterOverrideFlag);
    }

    if (pstSliceHeader->u8DeblockingFilterOverrideFlag)
    {
        _HalMheSyntaxBsWriteU1(pstBs, pstSliceHeader->u8SliceDeblockingFilterDisabledFlag);
        if (!pstSliceHeader->u8SliceDeblockingFilterDisabledFlag)
        {
            _HalMheSyntaxBsWriteSE(pstBs, pstSliceHeader->s8SliceBetaOffsetDiv2);
            _HalMheSyntaxBsWriteSE(pstBs, pstSliceHeader->s8SliceTcOffsetDiv2);
        }
    }

    if (pstPps->s8LoopFilterAcrossSlicesEnabled && !pstPps->s8DeblockingFilterDisabled)
    {
        pstSliceHeader->u8SliceLoopFilterAcrossSlicesEnabledFlag = 1;
        _HalMheSyntaxBsWriteU1(pstBs, pstSliceHeader->u8SliceLoopFilterAcrossSlicesEnabledFlag);
    }

    _HalMheSyntaxBsTrail(pstBs);
    _HalMheSyntaxFlushBs(pstBs);

    u32BitLen = _HalMheGetBits(pstBs) + (u32NalSize - u32PrevPos);
    if (u32BitLen > VEN_SLICE_HEADER_BITS_MAX)
    {
        VenLogE("slice header size:%d>%d\n", u32BitLen, VEN_SLICE_HEADER_BITS_MAX);
        return 0;
    }

    return u32BitLen;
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
    ST_HalMheVps   *pstVps      = &pstHalMheEncSyntax->stVps;
    ST_HalMheSps   *pstSps      = &pstHalMheEncSyntax->stSps;
    ST_HalMhePps   *pstPps      = &pstHalMheEncSyntax->stPps;
    ST_HalResParam *pstResParam = &pstSeqParam->stResParam;
    ST_HalMheBs     stOutBs;

    CamOsMemset(&stOutBs, 0, sizeof(ST_HalMheBs));

    pstVps->u8MaxDecPicBufferingMinus1[0] = pstSeqParam->stDpbBufPool.s8VirBufNum - 1;
    pstVps->stProfileTileLevel.u8Level    = _HalMheSyntaxCalcLevel(pstSeqParam);

    pstSps->u16PicWidthAlign  = pstResParam->u16EncWidthAlign;
    pstSps->u16PicHeightAlign = pstResParam->u16EncHeightAlign;
    if (pstSps->u16PicWidthAlign != pstResParam->u16EncWidth || pstSps->u16PicHeightAlign != pstResParam->u16EncHeight)
    {
        pstSps->s8ConformanceWindow = 1;
        pstSps->u16CropLeft         = 0;
        pstSps->u16CropRight        = (pstResParam->u16EncWidthAlign - pstResParam->u16EncWidth) >> 1;
        pstSps->u16CropTop          = 0;
        pstSps->u16CropBottom       = (pstResParam->u16EncHeightAlign - pstResParam->u16EncHeight) >> 1;
    }
    else
    {
        pstSps->s8ConformanceWindow = 0;
        pstSps->u16CropLeft         = 0;
        pstSps->u16CropRight        = 0;
        pstSps->u16CropTop          = 0;
        pstSps->u16CropBottom       = 0;
    }

    pstSps->u8MaxDecPicBufferingMinus1[0] = pstSeqParam->stDpbBufPool.s8VirBufNum - 1;
    pstSps->stProfileTileLevel.u8Level    = pstVps->stProfileTileLevel.u8Level;
    pstSps->s8LongTermRefPicsPres         = pstSeqParam->u8LongTermFlag;
    pstSps->s8ScalingListEnable           = 0;
    pstSps->s8SaoEnabled                  = pstSeqParam->u8SaoEnFlag;

    pstPps->s8DeblockingFilterDisabled      = pstSeqParam->stDblkParam.u8DisableDblk;
    pstPps->s8LoopFilterAcrossSlicesEnabled = pstSeqParam->stDblkParam.u8LfCrossSliceBoundaryEnable;
    pstPps->s8BetaOffset                    = pstSeqParam->stDblkParam.s8BetaOffsetDiv2;
    pstPps->s8TcOffset                      = pstSeqParam->stDblkParam.s8AlphaOffsetDiv2;
    pstPps->s8CbQpOffset                    = pstSeqParam->stTransParam.s8CbQpOffset;
    pstPps->s8CrQpOffset                    = pstSeqParam->stTransParam.s8CrQpOffset;
    pstPps->s8ScalingListDataPresentFlag    = 0;
    pstPps->s8TransformSkipEnabled          = pstSeqParam->u8TransformSkip;

    pstSps->stVui                         = pstSeqParam->stMheVui;
    pstSps->s8TemporalMvpEnable           = pstSeqParam->u8TmvpEnable;
    pstSps->s8StrongIntraSmoothingEnabled = pstSeqParam->u8IntraStrongSmooth ? 1 : 0;

    _HalMheSyntaxResetBs(&stOutBs, pstHalMheEncSyntax->u8VpsSpsPpsHeaderBuf);
    _HalMheSyntaxWriteVps(&stOutBs, pstVps);
    _HalMheSyntaxWriteSps(&stOutBs, pstSps, &pstSeqParam->stDpbRps);
    _HalMheSyntaxWritePps(&stOutBs, pstPps, pstSeqParam);
    _HalMheSyntaxFlushBs(&stOutBs);

    pstHalMheEncSyntax->u16VpsSpsPpsHeaderLen = _HalMheGetBits(&stOutBs);
    if (pstHalMheEncSyntax->u16VpsSpsPpsHeaderLen > VEN_SEQ_HEADER_BITS_MAX)
    {
        VenLogE("vps sps pps header size:%d>%d\n", pstHalMheEncSyntax->u16VpsSpsPpsHeaderLen, VEN_SEQ_HEADER_BITS_MAX);
        return E_CODEC_RET_FAIL;
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMheSyntaxEncSliceHeader(ST_HalMheEncSyntax *pstHalMheEncSyntax, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalMheSliceHeader  *pstSliceHeader = &pstHalMheEncSyntax->stSliceHeader;
    ST_HalCurFrameRpsInfo *pstRpsInfo     = &pstFrameParam->stCurFrameRpsInfo;
    ST_HalMheSps          *pstSps         = &pstHalMheEncSyntax->stSps;
    int8                   s8CurRpsIdx    = pstRpsInfo->s8CurRpsIdx;
    int8                   s8SliceIdx;
    uint32                 u32SliceNum     = pstSeqParam->stMulitSlice.u8SliceNum;
    ST_FwRiscvFrame       *pstRiscvFrame   = pstSeqParam->stRiscvFrameBuf.pVirtAddr;
    uint8                  u8ReEncodeEnable = pstSeqParam->stFrmThrParam.u32IFrmSizeThr || pstSeqParam->stFrmThrParam.u32PFrmSizeThr;
    uint8                  u8MaxQp;
    int32                  i;

    if (s8CurRpsIdx >= 0)
    {
        pstSliceHeader->u8ShortTermRefPicSetIdx = s8CurRpsIdx;
        pstSliceHeader->eSliceType              = E_HEVC_SLICE_TYPE_P;
        if (pstSeqParam->u8LongTermFlag && !_HalMheSyntaxIsStRefLt(pstFrameParam, &pstSeqParam->stDpbRps.stShortTerm[pstRpsInfo->s8CurStRpsIdx]))
        {
            pstSliceHeader->u8NumLongTermPics        = 1;
            pstSliceHeader->u16PocLsbLt[0]           = pstRpsInfo->u16PocOfLongTermRefPic & ((1 << pstSps->u8Log2MaxPocLsb) - 1);
            pstSliceHeader->u8UsedByCurrPicLtFlag[0] = pstRpsInfo->u8RefLongterm ? 1 : 0;
            if (pstRpsInfo->u16PocOfLongTermRefPic < pstSps->u8Log2MaxPocLsb)
            {
                pstSliceHeader->u8DeltaPocMsbPresentFlag[0] = 0;
                pstSliceHeader->u8DeltaPocMsbCycleLt[0]     = 0;
            }
            else
            {
                pstSliceHeader->u8DeltaPocMsbPresentFlag[0] = 1;
                pstSliceHeader->u8DeltaPocMsbCycleLt[0] =
                    _HalMheCalcPocMsbLt(pstSliceHeader->u16Poc, pstRpsInfo->u16PocOfLongTermRefPic, 1 << pstSps->u8Log2MaxPocLsb);
            }
        }
        else
        {
            pstSliceHeader->u8NumLongTermPics           = 0;
            pstSliceHeader->u16PocLsbLt[0]              = 0;
            pstSliceHeader->u8UsedByCurrPicLtFlag[0]    = 0;
            pstSliceHeader->u8DeltaPocMsbPresentFlag[0] = 0;
            pstSliceHeader->u8DeltaPocMsbCycleLt[0]     = 0;
        }
    }
    else
    {
        pstSliceHeader->eSliceType              = E_HEVC_SLICE_TYPE_I;
        pstSliceHeader->u8ShortTermRefPicSetIdx = 0;
    }

    pstSliceHeader->u16Poc                        = pstFrameParam->u16Poc;
    pstSliceHeader->u8Qp                          = pstFrameParam->stCurFrameRcInfo.u8SliceQp;
    pstSliceHeader->u8SliceTemporalMvpEnabledFlag = pstSeqParam->u8TmvpEnable;

    pstRiscvFrame->u8SliceNum            = u32SliceNum;
    pstHalMheEncSyntax->u8SliceHeaderLen = _HalMheSyntaxWriteSliceHeader(pstHalMheEncSyntax, pstSeqParam, pstHalMheEncSyntax->u8SliceHeaderBuf, 0);
    if (!pstHalMheEncSyntax->u8SliceHeaderLen)
    {
        VenLogE("%s %d. hevc write slice 0 header error\n", VENC_FILE_NAME, 1460);
        return E_CODEC_RET_FAIL;
    }

    for (s8SliceIdx = 1; s8SliceIdx < u32SliceNum; s8SliceIdx++)
    {
        pstRiscvFrame->u8SliceHeaderBitCnt[s8SliceIdx - 1] =
            _HalMheSyntaxWriteSliceHeader(pstHalMheEncSyntax, pstSeqParam, pstRiscvFrame->u8SliceHeader[s8SliceIdx - 1], s8SliceIdx);
        if (!pstRiscvFrame->u8SliceHeaderBitCnt[s8SliceIdx - 1])
        {
            VenLogE("%s %d. hevc write slice %d header error\n", VENC_FILE_NAME, 1470, s8SliceIdx);
            return E_CODEC_RET_FAIL;
        }
    }

    if (u8ReEncodeEnable)
    {
        u8MaxQp = pstFrameParam->u16Poc ? pstSeqParam->stRcParam.u8MaxPQp : pstSeqParam->stRcParam.u8MaxIQp;

        for (i = 0; i < VEN_RE_ENCODE_TIMES; i++)
        {
            if (pstSliceHeader->u8Qp >= u8MaxQp)
            {
                break;
            }

            pstSliceHeader->u8Qp = pstSliceHeader->u8Qp + VEN_RE_ENCODE_QP_STEP > u8MaxQp ? u8MaxQp : pstSliceHeader->u8Qp + VEN_RE_ENCODE_QP_STEP;
            pstHalMheEncSyntax->u8ReEncodeSliceHeaderLen[i] =
                _HalMheSyntaxWriteSliceHeader(pstHalMheEncSyntax, pstSeqParam, pstHalMheEncSyntax->u8ReEncodeSliceHeaderBuf[i], 0);
            if (!pstHalMheEncSyntax->u8ReEncodeSliceHeaderLen[i])
            {
                VenLogE("%s %d. hevc write re-encode slice 0 header error\n", VENC_FILE_NAME, 1497);
                return E_CODEC_RET_FAIL;
            }

            for (s8SliceIdx = 1; s8SliceIdx < u32SliceNum; s8SliceIdx++)
            {
                pstFrameParam->u8ReEncodeSliceHeaderBitCnt[i][s8SliceIdx - 1] = _HalMheSyntaxWriteSliceHeader(
                    pstHalMheEncSyntax, pstSeqParam, pstFrameParam->u8ReEncodeSliceHeader[i][s8SliceIdx - 1], s8SliceIdx);
                if (!pstFrameParam->u8ReEncodeSliceHeaderBitCnt[i][s8SliceIdx - 1])
                {
                    VenLogE("%s %d. hevc write re-encode slice %d header error\n", VENC_FILE_NAME, 1507, s8SliceIdx);
                    break;
                }
            }
        }
    }

    return E_CODEC_RET_SUCCESS;
}
