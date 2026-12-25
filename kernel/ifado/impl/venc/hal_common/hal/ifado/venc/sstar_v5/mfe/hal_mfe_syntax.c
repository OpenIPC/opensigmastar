#include "inc/hal_mfe_syntax.h"

#include "../../../../common/inc/hal_math.h"
#include "../../../../common/inc/hal_vcodec_common.h"
#include "../../inc/fwRiscvIf.h"
#include "cam_os_wrapper.h"

#define VENC_FILE_NAME "hal_mfe_syntax.c"

#define VEN_BS_CACHE_BITS          16
#define VEN_SEQ_HEADER_BITS_MAX    0x400
#define VEN_SLICE_HEADER_BITS_MAX  0x80
#define VEN_RE_ENCODE_TIMES        4
#define VEN_RE_ENCODE_QP_STEP      4
#define VEN_AVC_LEVEL_NUM          20
#define VEN_AVC_PROFILE_BASELINE   66
#define VEN_AVC_PROFILE_MAIN       77
#define VEN_AVC_PROFILE_HIGH       100
#define VEN_AVC_REF_LIST_NUM       2
#define VEN_AVC_MMCO_NUM           4

typedef struct
{
    int32 s32Level;
    int32 s32MaxMbps;
    int32 s32MaxFs;
    int32 s32MaxDpb;
    int32 s32MaxBr;
} ST_HalMfeLevelTable;

static uint8 g_uAvcMatrix8x8ScanOrder[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

static uint8 g_u8AvcMatrix4x4ScanOrder[16] = {
    0, 1, 4, 8, 5, 2, 3, 6,
    9, 12, 13, 10, 7, 11, 14, 15,
};

static const ST_HalMfeLevelTable g_stMfeLevelTable[VEN_AVC_LEVEL_NUM] = {
    {10, 1485, 99, 396, 64},
    {9, 1485, 99, 396, 128},
    {11, 3000, 396, 900, 192},
    {12, 6000, 396, 2376, 384},
    {13, 11880, 396, 2376, 768},
    {20, 11880, 396, 2376, 2000},
    {21, 19800, 792, 4752, 4000},
    {22, 20250, 1620, 8100, 4000},
    {30, 40500, 1620, 8100, 10000},
    {31, 108000, 3600, 18000, 14000},
    {32, 216000, 5120, 20480, 20000},
    {40, 245760, 8192, 32768, 20000},
    {41, 245760, 8192, 32768, 50000},
    {42, 522240, 8704, 34816, 50000},
    {50, 589824, 22080, 110400, 135000},
    {51, 983040, 36864, 184320, 240000},
    {52, 2073600, 36864, 184320, 240000},
    {60, 4177920, 139264, 696320, 240000},
    {61, 8355840, 139264, 696320, 480000},
    {62, 16711680, 139264, 696320, 800000},
};

static uint8 _HalMfeSyntaxCalcLevel(ST_HalSeqParam *pstSeqParam, ST_HalMfeSps *pstSps)
{
    int32 i;
    int32 s32NumMb   = pstSps->u16PicWidthMbAlign * pstSps->u16PicHeightMbAlign;
    int32 s32MaxMbps = pstSeqParam->stRcParam.u32SrcFrmRateNum * s32NumMb / pstSeqParam->stRcParam.u32SrcFrmRateDen;
    int32 s32MaxFs   = s32NumMb;
    int32 s32MaxDpb  = s32NumMb * pstSps->u8NumRefFrames;
    int32 s32MaxBr   = 0;

    if (pstSeqParam->stRcParam.eRcMode != E_HAL_RC_MODE_FIXQP)
    {
        s32MaxBr = pstSeqParam->stRcParam.u32BitRate / 1500;
    }

    for (i = 0; i < VEN_AVC_LEVEL_NUM - 1; i++)
    {
        const ST_HalMfeLevelTable *pstLevelTable = &g_stMfeLevelTable[i];

        if (pstLevelTable->s32MaxMbps >= s32MaxMbps && pstLevelTable->s32MaxFs >= s32MaxFs && pstLevelTable->s32MaxDpb >= s32MaxDpb
            && pstLevelTable->s32MaxBr >= s32MaxBr && pstLevelTable->s32MaxFs * 8 >= pstSps->u16PicWidthMbAlign * pstSps->u16PicWidthMbAlign
            && pstLevelTable->s32MaxFs * 8 >= pstSps->u16PicHeightMbAlign * pstSps->u16PicHeightMbAlign)
        {
            break;
        }
    }

    return g_stMfeLevelTable[i].s32Level;
}

static uint16 _HalMfeSyntaxNalPack(uint16 u16NalType, uint16 u16NalIdc)
{
    return (u16NalType & 0x1f) | ((u16NalIdc & 3) << 5);
}

static void _HalMfeSyntaxEbspPut(ST_HalMfeBs *pstBs, uint8 u8Data)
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

static void _HalMfeSyntaxResetBs(ST_HalMfeBs *pstBs, uint8 *pu8Buf)
{
    pstBs->pu8CurrPos      = pu8Buf;
    pstBs->u8LeftCnt       = VEN_BS_CACHE_BITS;
    pstBs->u8ZeroCnt       = 0;
    pstBs->u32BitsPos      = 0;
    pstBs->u32CodeBit      = 0;
    pstBs->u32EmulationCnt = 0;
}

static uint32 _HalMfeSyntaxFlushBs(ST_HalMfeBs *pstBs)
{
    while (pstBs->u8LeftCnt < VEN_BS_CACHE_BITS)
    {
        _HalMfeSyntaxEbspPut(pstBs, pstBs->u32CodeBit >> 8);
        pstBs->u8LeftCnt += 8;
        pstBs->u32CodeBit <<= 8;
    }

    pstBs->u8LeftCnt  = VEN_BS_CACHE_BITS;
    pstBs->u32CodeBit = 0;

    return pstBs->u32BitsPos;
}

static uint32 _HalMfeGetBits(ST_HalMfeBs *pstBs)
{
    return pstBs->u32BitsPos;
}

static int32 _HalMfeSyntaxPutBsData(ST_HalMfeBs *pstBs, uint32 u32DataLen, uint32 u32Data)
{
    if (u32DataLen > 32)
    {
        VenLogE("%s len(%d)>32\n", VENC_FILE_NAME, u32DataLen);
        u32DataLen = 32;
    }
    else if (u32Data & (0xffffffff << u32DataLen))
    {
        VenLogE("%s len overflow u32DataLen=%d, u32Data=0x%X\n", VENC_FILE_NAME, u32DataLen, u32Data);
    }

    if (u32DataLen > VEN_BS_CACHE_BITS)
    {
        u32DataLen -= VEN_BS_CACHE_BITS;
        _HalMfeSyntaxPutBsData(pstBs, VEN_BS_CACHE_BITS, (uint16)(u32Data >> u32DataLen));
        u32Data &= (1 << u32DataLen) - 1;
    }

    if (pstBs->u8LeftCnt > u32DataLen)
    {
        pstBs->u8LeftCnt -= u32DataLen;
        pstBs->u32CodeBit += u32Data << pstBs->u8LeftCnt;
    }
    else
    {
        uint8  u8Shift = pstBs->u8LeftCnt + VEN_BS_CACHE_BITS - u32DataLen;
        uint32 u32OutData;

        pstBs->u8LeftCnt  = u8Shift;
        u32Data           = u32Data << u8Shift;
        u32OutData        = (pstBs->u32CodeBit << VEN_BS_CACHE_BITS) + u32Data;
        pstBs->u32CodeBit = (uint16)u32Data;
        _HalMfeSyntaxEbspPut(pstBs, u32OutData >> 24);
        _HalMfeSyntaxEbspPut(pstBs, u32OutData >> 16);
    }

    pstBs->u32BitsPos += u32DataLen;

    return u32DataLen;
}

static int32 _HalMfeSyntaxBsWrite(ST_HalMfeBs *pstBs, uint32 u32DataLen, uint32 u32Data)
{
    return _HalMfeSyntaxPutBsData(pstBs, u32DataLen, u32Data);
}

static int32 _HalMfeSyntaxBsWriteUE(ST_HalMfeBs *pstBs, uint32 u32Value)
{
    int32  i;
    uint32 u32JudgeVal = (u32Value + 1) >> 1;

    for (i = 0; i < 16 && u32JudgeVal; i++)
    {
        u32JudgeVal >>= 1;
    }

    return _HalMfeSyntaxPutBsData(pstBs, i * 2 + 1, u32Value + 1);
}

static int32 _HalMfeSyntaxBsWriteSE(ST_HalMfeBs *pstBs, int32 s32Val)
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

    return _HalMfeSyntaxPutBsData(pstBs, i * 2 + 1, s32TmpValue);
}

static int32 _HalMfeSyntaxBsWriteU1(ST_HalMfeBs *pstBs, uint32 u32Val)
{
    return _HalMfeSyntaxPutBsData(pstBs, 1, u32Val ? 1 : 0);
}

static int32 _HalMfeSyntaxBsWrite32(ST_HalMfeBs *pstBs, uint32 u32Val)
{
    int32 s32Len;

    s32Len = _HalMfeSyntaxPutBsData(pstBs, 16, u32Val >> 16);
    s32Len += _HalMfeSyntaxPutBsData(pstBs, 16, u32Val & 0xffff);

    return s32Len;
}

static int32 _HalMfeSyntaxBsTrail(ST_HalMfeBs *pstBs)
{
    int32 s32Len;

    pstBs->u8LeftCnt--;
    pstBs->u32CodeBit += 1 << pstBs->u8LeftCnt;
    s32Len            = pstBs->u8LeftCnt & 7;
    pstBs->u8LeftCnt  = pstBs->u8LeftCnt & ~7;
    pstBs->u32BitsPos = (pstBs->u32BitsPos + 8) & ~7;

    if (pstBs->u8LeftCnt == 0)
    {
        _HalMfeSyntaxEbspPut(pstBs, pstBs->u32CodeBit >> 8);
        _HalMfeSyntaxEbspPut(pstBs, pstBs->u32CodeBit);
    }
    else if (pstBs->u8LeftCnt == 8)
    {
        _HalMfeSyntaxEbspPut(pstBs, pstBs->u32CodeBit >> 8);
    }

    pstBs->u8LeftCnt  = VEN_BS_CACHE_BITS;
    pstBs->u32CodeBit = 0;

    return s32Len + 1;
}

static int32 _HalMfeSyntaxBsAlign(ST_HalMfeBs *pstBs)
{
    int32 s32Len = pstBs->u8LeftCnt & 7;

    if (s32Len)
    {
        _HalMfeSyntaxPutBsData(pstBs, s32Len, (1 << s32Len) - 1);
    }

    return s32Len;
}

static int32 _HalMfeSyntaxBsWriteNal(ST_HalMfeBs *pstBs, uint8 u8NalHeader)
{
    if (u8NalHeader)
    {
        *pstBs->pu8CurrPos++ = 0;
    }

    *pstBs->pu8CurrPos++ = 0;
    *pstBs->pu8CurrPos++ = 0;
    *pstBs->pu8CurrPos++ = 1;
    *pstBs->pu8CurrPos++ = u8NalHeader;

    pstBs->u8LeftCnt  = VEN_BS_CACHE_BITS;
    pstBs->u8ZeroCnt  = 0;
    pstBs->u32CodeBit = 0;
    pstBs->u32BitsPos += 40;

    return 40;
}

static void _HalMfeSyntaxInitVui(ST_HalMfeVui *pstVui, ST_HalSeqParam *pstSeqParam)
{
    CamOsMemset(pstVui, 0, sizeof(ST_HalMfeVui));

    pstVui->stAspectRatioInfo.u8AspectRatioInfoPresentFlag = 0;
    pstVui->stAspectRatioInfo.u8AspectRatioIdc             = 1;
    pstVui->stAspectRatioInfo.u16SarW                      = 1;
    pstVui->stAspectRatioInfo.u16SarH                      = 1;
    pstVui->stOverscanInfo.s8OverscanInfoPresentFlag       = 0;
    pstVui->stOverscanInfo.s8OverscanAppropriateFlag       = 0;

    if (pstSeqParam->u8AvcNoReorder == 2)
    {
        pstVui->stVideoSignal.s8VideoSignalPres = 1;
        pstVui->stVideoSignal.s8VideoFormat     = 5;
        pstVui->stVideoSignal.s8VideoFullRange  = 1;
        pstVui->stVideoSignal.s8ColourDescPres  = 1;
        pstVui->stVideoSignal.s8ColourPrimaries = 1;
        pstVui->stVideoSignal.s8TransfCharacter = 1;
        pstVui->stVideoSignal.s8MatrixCoeffs    = 1;

        pstVui->stTimingInfo.u8TimingInfoPres  = 1;
        pstVui->stTimingInfo.u8FixedFrameRate  = 1;
        pstVui->stTimingInfo.u32NumUnitsInTick = 0;
        pstVui->stTimingInfo.u32TimeScale      = 0;

        pstVui->u8PicStructPresentFlag                             = 1;
        pstVui->stBitstreamRestriction.u8BitstreamRestrictionFlag  = 1;
        pstVui->stBitstreamRestriction.u8MvsOverPicBoundariesFlag  = 1;
        pstVui->stBitstreamRestriction.u32MaxBytesPerPicDenom      = 2;
        pstVui->stBitstreamRestriction.u32MaxBitsPerMbDenom        = 1;
        pstVui->stBitstreamRestriction.u8Log2MaxMvLengthHor        = 16;
        pstVui->stBitstreamRestriction.u8Log2MaxMvLengthVer        = 16;
        pstVui->stBitstreamRestriction.u8MaxNumReorderFrames       = 0;
        pstVui->stBitstreamRestriction.u8MaxDecFrameBuffering      = 1;
    }
    else
    {
        pstVui->stVideoSignal.s8VideoSignalPres = 0;
        pstVui->stVideoSignal.s8VideoFormat     = 5;
        pstVui->stVideoSignal.s8VideoFullRange  = 1;
        pstVui->stVideoSignal.s8ColourDescPres  = 0;
        pstVui->stVideoSignal.s8ColourPrimaries = 1;
        pstVui->stVideoSignal.s8TransfCharacter = 1;
        pstVui->stVideoSignal.s8MatrixCoeffs    = 1;

        pstVui->stTimingInfo.u8TimingInfoPres  = 1;
        pstVui->stTimingInfo.u8FixedFrameRate  = 0;
        pstVui->stTimingInfo.u32NumUnitsInTick = 0;
        pstVui->stTimingInfo.u32TimeScale      = 0;
    }
}

static void _HalMfeSyntaxInitSps(ST_HalMfeSps *pstSps, ST_HalSeqParam *pstSeqParam)
{
    CamOsMemset(pstSps, 0, sizeof(ST_HalMfeSps));

    pstSps->u8ProfileIdc      = VEN_AVC_PROFILE_HIGH;
    pstSps->u8LevelIdc        = 41;
    pstSps->u8Log2MaxFrameNum = 4;
    pstSps->u8PocType         = 0;
    pstSps->u8Log2MaxPocLsb   = 5;
    pstSps->u8NumRefFrames    = 1;
    pstSps->u8CropFlag        = 0;
    pstSps->u8ScalingListFlag = 0;
    if (pstSeqParam->u8AvcNoReorder == 2)
    {
        pstSps->u8ConstraintSet1 = 0;
    }
    pstSps->u8VuiParamPres = 1;
    _HalMfeSyntaxInitVui(&pstSps->stVui, pstSeqParam);
}

static void _HalMfeSyntaxInitPps(ST_HalMfePps *pstPps, ST_HalMfeSps *pstSps)
{
    CamOsMemset(pstPps, 0, sizeof(ST_HalMfePps));

    pstPps->u8CabacEnFlag                = 1;
    pstPps->u8PpsId                      = 0;
    pstPps->u8NumRefIdxL0DefaultActive   = pstSps->u8NumRefFrames;
    pstPps->u8DeblockingFilterControl    = 1;
    pstPps->u8Trans8x8Mode               = 1;
    pstPps->u8PicScalingPresent          = 0;
    pstPps->s8ChromaQpIdxOffset          = 0;
    pstPps->s8SecondChromaQpIdxOffset    = 0;
}

static void _HalMfeSyntaxInitSliceHeader(ST_HalMfeSliceHeader *pstSliceHeader)
{
    CamOsMemset(pstSliceHeader, 0, sizeof(ST_HalMfeSliceHeader));

    pstSliceHeader->u8RefPicListModificationFlagL0 = 1;
}

static uint32 _HalMfeSyntaxWriteVui(ST_HalMfeBs *pstBs, ST_HalMfeVui *pstVui)
{
    uint32 u32PrevPos = _HalMfeGetBits(pstBs);

    if (!pstVui->stAspectRatioInfo.u8AspectRatioInfoPresentFlag)
    {
        _HalMfeSyntaxBsWriteU1(pstBs, 0);
    }
    else
    {
        _HalMfeSyntaxBsWriteU1(pstBs, 1);
        _HalMfeSyntaxBsWrite(pstBs, 8, pstVui->stAspectRatioInfo.u8AspectRatioIdc);
        if (pstVui->stAspectRatioInfo.u8AspectRatioIdc == 255)
        {
            _HalMfeSyntaxBsWrite(pstBs, 16, pstVui->stAspectRatioInfo.u16SarW);
            _HalMfeSyntaxBsWrite(pstBs, 16, pstVui->stAspectRatioInfo.u16SarH);
        }
    }

    _HalMfeSyntaxBsWriteU1(pstBs, pstVui->stOverscanInfo.s8OverscanInfoPresentFlag);
    if (pstVui->stOverscanInfo.s8OverscanInfoPresentFlag)
    {
        _HalMfeSyntaxBsWriteU1(pstBs, pstVui->stOverscanInfo.s8OverscanAppropriateFlag);
    }

    _HalMfeSyntaxBsWriteU1(pstBs, pstVui->stVideoSignal.s8VideoSignalPres);
    if (pstVui->stVideoSignal.s8VideoSignalPres)
    {
        _HalMfeSyntaxBsWrite(pstBs, 3, pstVui->stVideoSignal.s8VideoFormat);
        _HalMfeSyntaxBsWriteU1(pstBs, pstVui->stVideoSignal.s8VideoFullRange);
        _HalMfeSyntaxBsWriteU1(pstBs, pstVui->stVideoSignal.s8ColourDescPres);
        if (pstVui->stVideoSignal.s8ColourDescPres)
        {
            _HalMfeSyntaxBsWrite(pstBs, 8, pstVui->stVideoSignal.s8ColourPrimaries);
            _HalMfeSyntaxBsWrite(pstBs, 8, pstVui->stVideoSignal.s8TransfCharacter);
            _HalMfeSyntaxBsWrite(pstBs, 8, pstVui->stVideoSignal.s8MatrixCoeffs);
        }
    }

    _HalMfeSyntaxBsWriteU1(pstBs, 0);

    _HalMfeSyntaxBsWriteU1(pstBs, pstVui->stTimingInfo.u8TimingInfoPres);
    if (pstVui->stTimingInfo.u8TimingInfoPres)
    {
        _HalMfeSyntaxBsWrite32(pstBs, pstVui->stTimingInfo.u32NumUnitsInTick);
        _HalMfeSyntaxBsWrite32(pstBs, pstVui->stTimingInfo.u32TimeScale);
        _HalMfeSyntaxBsWriteU1(pstBs, pstVui->stTimingInfo.u8FixedFrameRate);
    }

    _HalMfeSyntaxBsWriteU1(pstBs, 0);
    _HalMfeSyntaxBsWriteU1(pstBs, 0);
    _HalMfeSyntaxBsWriteU1(pstBs, pstVui->u8PicStructPresentFlag);

    _HalMfeSyntaxBsWriteU1(pstBs, pstVui->stBitstreamRestriction.u8BitstreamRestrictionFlag);
    if (pstVui->stBitstreamRestriction.u8BitstreamRestrictionFlag)
    {
        _HalMfeSyntaxBsWriteU1(pstBs, pstVui->stBitstreamRestriction.u8MvsOverPicBoundariesFlag);
        _HalMfeSyntaxBsWriteUE(pstBs, pstVui->stBitstreamRestriction.u32MaxBytesPerPicDenom);
        _HalMfeSyntaxBsWriteUE(pstBs, pstVui->stBitstreamRestriction.u32MaxBitsPerMbDenom);
        _HalMfeSyntaxBsWriteUE(pstBs, pstVui->stBitstreamRestriction.u8Log2MaxMvLengthHor);
        _HalMfeSyntaxBsWriteUE(pstBs, pstVui->stBitstreamRestriction.u8Log2MaxMvLengthVer);
        _HalMfeSyntaxBsWriteUE(pstBs, pstVui->stBitstreamRestriction.u8MaxNumReorderFrames);
        _HalMfeSyntaxBsWriteUE(pstBs, pstVui->stBitstreamRestriction.u8MaxDecFrameBuffering);
    }

    return _HalMfeGetBits(pstBs) - u32PrevPos;
}

static E_CODEC_RET _HalMfeSyntaxRefPicListReordering(ST_HalMfeBs *pstBs, ST_HalMfeSliceHeader *pstSliceHeader)
{
    int32 i;

    if (pstSliceHeader->eSliceType == E_AVC_SLICE_TYPE_P)
    {
        _HalMfeSyntaxBsWriteU1(pstBs, pstSliceHeader->u8RefPicListModificationFlagL0);
        if (pstSliceHeader->u8RefPicListModificationFlagL0)
        {
            i = 0;
            do
            {
                _HalMfeSyntaxBsWriteUE(pstBs, pstSliceHeader->stRefReorderList[i].u8ReorderPicNumIdc);
                if (pstSliceHeader->stRefReorderList[i].u8ReorderPicNumIdc <= 1)
                {
                    _HalMfeSyntaxBsWriteUE(pstBs, pstSliceHeader->stRefReorderList[i].s8AbsPicDiff - 1);
                }
                else if (pstSliceHeader->stRefReorderList[i].u8ReorderPicNumIdc == 2)
                {
                    _HalMfeSyntaxBsWriteUE(pstBs, pstSliceHeader->stRefReorderList[i].s8LongTermPicNum);
                }
                i++;
            } while (pstSliceHeader->stRefReorderList[i].u8ReorderPicNumIdc != 3);

            _HalMfeSyntaxBsWriteUE(pstBs, pstSliceHeader->stRefReorderList[i].u8ReorderPicNumIdc);
        }
    }

    if (pstSliceHeader->eSliceType == E_AVC_SLICE_TYPE_B)
    {
        VenLogE("%s %d, not support b frame\n", VENC_FILE_NAME, 506);
        return E_CODEC_RET_FAIL;
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalMfeSyntaxDecRefPicMarking(ST_HalMfeBs *pstBs, ST_HalMfeSliceHeader *pstSliceHeader, uint8 u8LongTermFlag)
{
    ST_HalMfeMmco *pstMmco;
    int32          i;

    if (pstSliceHeader->eNalType == E_AVC_NAL_TYPE_IDR)
    {
        _HalMfeSyntaxBsWriteU1(pstBs, 0);
        _HalMfeSyntaxBsWriteU1(pstBs, u8LongTermFlag == 1);
    }
    else
    {
        _HalMfeSyntaxBsWriteU1(pstBs, pstSliceHeader->u8MmcoNum);
        if (pstSliceHeader->u8MmcoNum)
        {
            for (i = 0; i < pstSliceHeader->u8MmcoNum; i++)
            {
                pstMmco = &pstSliceHeader->stMmcoInfo[i];
                _HalMfeSyntaxBsWriteUE(pstBs, pstMmco->u8MemManageCtrlOpt);
                if (pstMmco->u8MemManageCtrlOpt == 1)
                {
                    _HalMfeSyntaxBsWriteUE(pstBs, pstMmco->s8PicNumDiff - 1);
                }
                else if (pstMmco->u8MemManageCtrlOpt == 6)
                {
                    _HalMfeSyntaxBsWriteUE(pstBs, pstMmco->s8LongTermFrmIdx);
                }
                else
                {
                    VenLogE("%s %d. mmco support 1/6 now. %d\n", VENC_FILE_NAME, 541, pstMmco->u8MemManageCtrlOpt);
                    return E_CODEC_RET_FAIL;
                }
            }
            _HalMfeSyntaxBsWriteUE(pstBs, 0);
        }
    }

    return E_CODEC_RET_SUCCESS;
}

static uint32 _HalMfeSyntaxWriteSps(ST_HalMfeBs *pstBs, ST_HalMfeSps *pstSps)
{
    uint32 u32PrevPos = _HalMfeGetBits(pstBs);

    _HalMfeSyntaxBsWriteNal(pstBs, _HalMfeSyntaxNalPack(E_AVC_NAL_TYPE_SPS, 3));

    _HalMfeSyntaxBsWrite(pstBs, 8, pstSps->u8ProfileIdc);
    _HalMfeSyntaxBsWriteU1(pstBs, pstSps->u8ConstraintSet0);
    _HalMfeSyntaxBsWriteU1(pstBs, pstSps->u8ConstraintSet1);
    _HalMfeSyntaxBsWriteU1(pstBs, pstSps->u8ConstraintSet2);
    _HalMfeSyntaxBsWriteU1(pstBs, pstSps->u8ConstraintSet3);
    _HalMfeSyntaxBsWrite(pstBs, 4, 0);
    _HalMfeSyntaxBsWrite(pstBs, 8, pstSps->u8LevelIdc);
    _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u8SpsId);
    if (pstSps->u8ProfileIdc >= VEN_AVC_PROFILE_HIGH)
    {
        _HalMfeSyntaxBsWriteUE(pstBs, 1);
        _HalMfeSyntaxBsWriteUE(pstBs, 0);
        _HalMfeSyntaxBsWriteUE(pstBs, 0);
        _HalMfeSyntaxBsWriteU1(pstBs, 0);
        _HalMfeSyntaxBsWriteU1(pstBs, pstSps->u8ScalingListFlag);
    }
    _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u8Log2MaxFrameNum - 4);
    _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u8PocType);
    if (pstSps->u8PocType == 0)
    {
        _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u8Log2MaxPocLsb - 4);
    }
    _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u8NumRefFrames);
    _HalMfeSyntaxBsWriteU1(pstBs, 1);
    _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u16PicWidthMbAlign - 1);
    _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u16PicHeightMbAlign - 1);
    _HalMfeSyntaxBsWriteU1(pstBs, 1);
    _HalMfeSyntaxBsWriteU1(pstBs, 1);
    _HalMfeSyntaxBsWriteU1(pstBs, pstSps->u8CropFlag);
    if (pstSps->u8CropFlag)
    {
        _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u16CropLeft);
        _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u16CropRight);
        _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u16CropTop);
        _HalMfeSyntaxBsWriteUE(pstBs, pstSps->u16CropBottom);
    }
    _HalMfeSyntaxBsWriteU1(pstBs, pstSps->u8VuiParamPres);
    if (pstSps->u8VuiParamPres)
    {
        _HalMfeSyntaxWriteVui(pstBs, &pstSps->stVui);
    }

    _HalMfeSyntaxBsTrail(pstBs);

    return _HalMfeGetBits(pstBs) - u32PrevPos;
}

static void _HalMfeSyntaxWriteScalingListData(ST_HalMfeBs *pstBs, ST_HalMfePps *pstPps, ST_HalSeqParam *pstSeqParam)
{
    ST_HalScalingListInfo       *pstScalingListInfo = &pstSeqParam->stScalingListInfo;
    E_AVC_SCALING_LIST_MATRIX_ID eMatrixId;
    uint8                        u8ChromaFormatIdc = 1;

    for (eMatrixId = E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTRA_Y; eMatrixId < 6 + (u8ChromaFormatIdc != 3 ? 2 : 6) * pstPps->u8Trans8x8Mode; eMatrixId++)
    {
        int32  i;
        int32  s32Data;
        int32  s32NextScale         = 8;
        int32  s32SizeOfScalingList = 0;
        uint8 *pu8listEntry         = NULL;
        uint8 *pu8ScanOrderEntry    = NULL;

        switch (eMatrixId)
        {
            case E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTRA_Y:
                pu8listEntry         = pstScalingListInfo->scalinglist_intra4x4_luma;
                pu8ScanOrderEntry    = g_u8AvcMatrix4x4ScanOrder;
                s32SizeOfScalingList = 16;
                break;
            case E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTRA_CB:
            case E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTRA_CR:
                pu8listEntry         = pstScalingListInfo->scalinglist_intra4x4_chroma;
                pu8ScanOrderEntry    = g_u8AvcMatrix4x4ScanOrder;
                s32SizeOfScalingList = 16;
                break;
            case E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTER_Y:
                pu8listEntry         = pstScalingListInfo->scalinglist_inter4x4_luma;
                pu8ScanOrderEntry    = g_u8AvcMatrix4x4ScanOrder;
                s32SizeOfScalingList = 16;
                break;
            case E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTER_CB:
            case E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTER_CR:
                pu8listEntry         = pstScalingListInfo->scalinglist_inter4x4_chroma;
                pu8ScanOrderEntry    = g_u8AvcMatrix4x4ScanOrder;
                s32SizeOfScalingList = 16;
                break;
            case E_AVC_SCALING_LIST_MATRIX_ID_8x8_INTRA_Y:
                pu8listEntry         = pstScalingListInfo->scalinglist_intra8x8_luma;
                pu8ScanOrderEntry    = g_uAvcMatrix8x8ScanOrder;
                s32SizeOfScalingList = 64;
                break;
            case E_AVC_SCALING_LIST_MATRIX_ID_8x8_INTER_Y:
                pu8listEntry         = pstScalingListInfo->scalinglist_inter8x8_luma;
                pu8ScanOrderEntry    = g_uAvcMatrix8x8ScanOrder;
                s32SizeOfScalingList = 64;
                break;
            default:
                break;
        }

        _HalMfeSyntaxBsWriteU1(pstBs, 1);
        for (i = 0; i < s32SizeOfScalingList; i++)
        {
            s32Data      = pu8listEntry[pu8ScanOrderEntry[i]] - s32NextScale;
            s32NextScale = pu8listEntry[pu8ScanOrderEntry[i]];
            if (s32Data > 127)
            {
                s32Data -= 256;
            }
            else if (s32Data < -128)
            {
                s32Data += 256;
            }
            _HalMfeSyntaxBsWriteSE(pstBs, s32Data);
        }
    }
}

static uint32 _HalMfeSyntaxWritePps(ST_HalMfeBs *pstBs, ST_HalMfePps *pstPps, ST_HalSeqParam *pstSeqParam)
{
    uint32 u32PrevPos = _HalMfeGetBits(pstBs);

    _HalMfeSyntaxBsWriteNal(pstBs, _HalMfeSyntaxNalPack(E_AVC_NAL_TYPE_PPS, 3));

    _HalMfeSyntaxBsWriteUE(pstBs, pstPps->u8PpsId);
    _HalMfeSyntaxBsWriteUE(pstBs, pstPps->pstSps->u8SpsId);
    _HalMfeSyntaxBsWriteU1(pstBs, pstPps->u8CabacEnFlag);
    _HalMfeSyntaxBsWriteU1(pstBs, 0);
    _HalMfeSyntaxBsWriteUE(pstBs, 0);
    _HalMfeSyntaxBsWriteUE(pstBs, pstPps->u8NumRefIdxL0DefaultActive - 1);
    _HalMfeSyntaxBsWriteUE(pstBs, 0);
    _HalMfeSyntaxBsWriteU1(pstBs, 0);
    _HalMfeSyntaxBsWrite(pstBs, 2, 0);
    _HalMfeSyntaxBsWriteSE(pstBs, 0);
    _HalMfeSyntaxBsWriteSE(pstBs, 0);
    _HalMfeSyntaxBsWriteSE(pstBs, pstPps->s8ChromaQpIdxOffset);
    _HalMfeSyntaxBsWriteU1(pstBs, pstPps->u8DeblockingFilterControl);
    _HalMfeSyntaxBsWriteU1(pstBs, 0);
    _HalMfeSyntaxBsWriteU1(pstBs, 0);
    if (pstPps->pstSps->u8ProfileIdc >= VEN_AVC_PROFILE_HIGH)
    {
        _HalMfeSyntaxBsWriteU1(pstBs, pstPps->u8Trans8x8Mode);
        _HalMfeSyntaxBsWriteU1(pstBs, pstPps->u8PicScalingPresent);
        if (pstPps->u8PicScalingPresent)
        {
            _HalMfeSyntaxWriteScalingListData(pstBs, pstPps, pstSeqParam);
        }
        _HalMfeSyntaxBsWriteSE(pstBs, pstPps->s8SecondChromaQpIdxOffset);
    }

    _HalMfeSyntaxBsTrail(pstBs);

    return _HalMfeGetBits(pstBs) - u32PrevPos;
}

static uint32 _HalMfeSyntaxWriteSliceHeader(ST_HalMfeEncSyntax *pstHalMfeEncSyntax, ST_HalCurFrameRpsInfo *pstRpsInfo, ST_HalSeqParam *pstSeqParam,
                                            uint8 *pu8SliceHeaderBuf, int8 s8SliceIdx)
{
    ST_HalMfeSliceHeader *pstSliceHeader = &pstHalMfeEncSyntax->stSliceHeader;
    ST_HalMfeBs           outbs;
    ST_HalMfeBs          *pstBs          = &outbs;
    uint8                 u8LongTermFlag = pstSeqParam->u8LongTermFlag;
    uint32                u32FirstMb     = s8SliceIdx * pstSeqParam->stMulitSlice.u16SliceRowCount * ((pstSeqParam->stResParam.u16EncWidth + 15u) / 16) * 2;
    uint32                u32BitLen;

    _HalMfeSyntaxResetBs(pstBs, pu8SliceHeaderBuf);

    if (pstSliceHeader->eSliceType == E_AVC_SLICE_TYPE_I && pstSliceHeader->u16Poc == 0)
    {
        pstSliceHeader->eNalType = E_AVC_NAL_TYPE_IDR;
    }
    else if (pstSliceHeader->eSliceType == E_AVC_SLICE_TYPE_P)
    {
        pstSliceHeader->eNalType = E_AVC_NAL_TYPE_SLICE;
    }
    else
    {
        pstSliceHeader->eNalType = E_AVC_NAL_TYPE_EOSTREAM;
    }

    _HalMfeSyntaxBsWriteNal(pstBs, _HalMfeSyntaxNalPack(pstSliceHeader->eNalType, pstRpsInfo->u8NalRefIdc));

    _HalMfeSyntaxBsWriteUE(pstBs, u32FirstMb);
    _HalMfeSyntaxBsWriteUE(pstBs, pstSliceHeader->eSliceType);
    _HalMfeSyntaxBsWriteUE(pstBs, pstSliceHeader->pstPps->u8PpsId);
    _HalMfeSyntaxBsWrite(pstBs, pstSliceHeader->pstSps->u8Log2MaxFrameNum, pstSliceHeader->u16FramemNum & ((1 << pstSliceHeader->pstSps->u8Log2MaxFrameNum) - 1));
    if (pstSliceHeader->eNalType == E_AVC_NAL_TYPE_IDR)
    {
        _HalMfeSyntaxBsWriteUE(pstBs, pstSliceHeader->u16IdrPid);
    }
    if (pstSliceHeader->pstSps->u8PocType == 0)
    {
        _HalMfeSyntaxBsWrite(pstBs, pstSliceHeader->pstSps->u8Log2MaxPocLsb, pstSliceHeader->u16Poc & ((1 << pstSliceHeader->pstSps->u8Log2MaxPocLsb) - 1));
    }
    if (pstSliceHeader->eSliceType == E_AVC_SLICE_TYPE_P)
    {
        _HalMfeSyntaxBsWriteU1(pstBs, pstSliceHeader->u8NumRefIdxOverride);
        if (pstSliceHeader->u8NumRefIdxOverride)
        {
            _HalMfeSyntaxBsWriteUE(pstBs, pstSliceHeader->u8NumRefIdxL0Active - 1);
        }
    }

    _HalMfeSyntaxRefPicListReordering(pstBs, pstSliceHeader);
    if (pstRpsInfo->u8NalRefIdc)
    {
        _HalMfeSyntaxDecRefPicMarking(pstBs, pstSliceHeader, u8LongTermFlag);
    }

    if (pstSliceHeader->pstPps->u8CabacEnFlag && pstSliceHeader->eSliceType != E_AVC_SLICE_TYPE_I)
    {
        _HalMfeSyntaxBsWriteUE(pstBs, 0);
    }

    _HalMfeSyntaxBsWriteSE(pstBs, pstSliceHeader->u8Qp - 26);
    if (pstSliceHeader->pstPps->u8DeblockingFilterControl)
    {
        _HalMfeSyntaxBsWriteUE(pstBs, pstSliceHeader->u8DisableDeblockingFilterIdc);
        if (pstSliceHeader->u8DisableDeblockingFilterIdc != 1)
        {
            _HalMfeSyntaxBsWriteSE(pstBs, pstSliceHeader->s8AlphaC0OffsetDiv2);
            _HalMfeSyntaxBsWriteSE(pstBs, pstSliceHeader->s8BetaOffsetDiv2);
        }
    }

    if (pstSliceHeader->pstPps->u8CabacEnFlag)
    {
        _HalMfeSyntaxBsAlign(pstBs);
    }

    _HalMfeSyntaxFlushBs(pstBs);

    u32BitLen = _HalMfeGetBits(pstBs);
    if (u32BitLen > VEN_SLICE_HEADER_BITS_MAX)
    {
        VenLogE("slice header size:%d>%d\n", u32BitLen, VEN_SLICE_HEADER_BITS_MAX);
        return 0;
    }

    return u32BitLen;
}

E_CODEC_RET HalMfeSyntaxInit(ST_HalMfeEncSyntax *pstHalMfeEncSyntax, ST_HalSeqParam *pstSeqParam)
{
    ST_HalMfeSps         *pstSps         = &pstHalMfeEncSyntax->stSps;
    ST_HalMfePps         *pstPps         = &pstHalMfeEncSyntax->stPps;
    ST_HalMfeSliceHeader *pstSliceHeader = &pstHalMfeEncSyntax->stSliceHeader;

    _HalMfeSyntaxInitSps(pstSps, pstSeqParam);
    _HalMfeSyntaxInitPps(pstPps, pstSps);
    _HalMfeSyntaxInitSliceHeader(pstSliceHeader);

    pstPps->pstSps         = pstSps;
    pstSliceHeader->pstSps = pstSps;
    pstSliceHeader->pstPps = pstPps;

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeSyntaxSeqCfg(ST_HalMfeEncSyntax *pstHalMfeEncSyntax, ST_HalSeqParam *pstSeqParam)
{
    ST_HalMfeSps   *pstSps      = &pstHalMfeEncSyntax->stSps;
    ST_HalMfePps   *pstPps      = &pstHalMfeEncSyntax->stPps;
    ST_HalResParam *pstResParam = &pstSeqParam->stResParam;
    ST_HalMfeBs     stOutBs;

    CamOsMemset(&stOutBs, 0, sizeof(ST_HalMfeBs));

    if (pstResParam->u16EncWidthAlign != pstResParam->u16EncWidth || pstResParam->u16EncHeightAlign != pstResParam->u16EncHeight)
    {
        pstSps->u8CropFlag    = 1;
        pstSps->u16CropLeft   = 0;
        pstSps->u16CropRight  = (pstResParam->u16EncWidthAlign - pstResParam->u16EncWidth) >> 1;
        pstSps->u16CropTop    = 0;
        pstSps->u16CropBottom = (pstResParam->u16EncHeightAlign - pstResParam->u16EncHeight) >> 1;
    }
    else
    {
        pstSps->u8CropFlag    = 0;
        pstSps->u16CropLeft   = 0;
        pstSps->u16CropRight  = 0;
        pstSps->u16CropTop    = 0;
        pstSps->u16CropBottom = 0;
    }

    pstSps->u16PicWidthMbAlign  = pstResParam->u16EncWidthInMinBlock;
    pstSps->u16PicHeightMbAlign = pstResParam->u16EncHeightInMinBlock;
    pstSps->u8NumRefFrames      = pstSeqParam->stDpbBufPool.s8VirBufNum - 1;
    pstSps->u8ProfileIdc        = pstSeqParam->stProfileFeature.eProfile;
    pstSps->u8LevelIdc          = _HalMfeSyntaxCalcLevel(pstSeqParam, pstSps);

    pstPps->u8CabacEnFlag             = pstSeqParam->stProfileFeature.u8EntropyMode;
    pstPps->u8Trans8x8Mode            = pstSeqParam->stProfileFeature.u8Transform8x8Flag;
    pstPps->s8ChromaQpIdxOffset       = pstSeqParam->stTransParam.s8CbQpOffset;
    pstPps->s8SecondChromaQpIdxOffset = pstPps->s8ChromaQpIdxOffset;
    pstPps->u8PicScalingPresent       = 0;

    if (pstSeqParam->u8AvcPocType)
    {
        pstSps->u8PocType         = 2;
        pstSps->u8Log2MaxFrameNum = pstSeqParam->u8AvcNoReorder == 1 ? 10 : 5;
    }
    else
    {
        pstSps->u8PocType         = 0;
        pstSps->u8Log2MaxFrameNum = 4;
    }

    if (pstSps->u8PocType && (pstSps->u8ProfileIdc == VEN_AVC_PROFILE_BASELINE || pstSps->u8ProfileIdc == VEN_AVC_PROFILE_MAIN))
    {
        pstSps->u8ConstraintSet1 = 1;
    }
    else
    {
        pstSps->u8ConstraintSet1 = 0;
    }

    pstSps->stVui = pstSeqParam->stMfeVui;

    _HalMfeSyntaxResetBs(&stOutBs, pstHalMfeEncSyntax->u8SpsPpsHeaderBuf);
    _HalMfeSyntaxWriteSps(&stOutBs, pstSps);
    _HalMfeSyntaxWritePps(&stOutBs, pstPps, pstSeqParam);
    _HalMfeSyntaxFlushBs(&stOutBs);

    pstHalMfeEncSyntax->u16SpsPpsHeaderLen = _HalMfeGetBits(&stOutBs);
    if (pstHalMfeEncSyntax->u16SpsPpsHeaderLen > VEN_SEQ_HEADER_BITS_MAX)
    {
        VenLogE("vps sps pps header size %d>%d\n", pstHalMfeEncSyntax->u16SpsPpsHeaderLen, VEN_SEQ_HEADER_BITS_MAX);
        return E_CODEC_RET_FAIL;
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeSyntaxEncSliceHeader(ST_HalMfeEncSyntax *pstHalMfeEncSyntax, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalMfeSliceHeader  *pstSliceHeader   = &pstHalMfeEncSyntax->stSliceHeader;
    ST_HalCurFrameRpsInfo *pstRpsInfo       = &pstFrameParam->stCurFrameRpsInfo;
    int8                   s8CurRpsIdx      = pstRpsInfo->s8CurRpsIdx;
    int8                   s8SliceIdx;
    uint32                 u32SliceNum      = pstSeqParam->stMulitSlice.u8SliceNum;
    ST_FwRiscvFrame       *pstRiscvFrame    = pstSeqParam->stRiscvFrameBuf.pVirtAddr;
    uint8                  u8ReEncodeEnable = pstSeqParam->stFrmThrParam.u32IFrmSizeThr || pstSeqParam->stFrmThrParam.u32PFrmSizeThr;
    uint8                  u8MaxQp;
    int32                  i;

    if (s8CurRpsIdx < 0)
    {
        pstSliceHeader->u16IdrPid ^= 1;
        pstSliceHeader->eSliceType = E_AVC_SLICE_TYPE_I;
    }
    else
    {
        pstSliceHeader->eSliceType = E_AVC_SLICE_TYPE_P;
    }

    pstSliceHeader->u16Poc                       = pstFrameParam->u16Poc;
    pstSliceHeader->u16FramemNum                 = pstFrameParam->u16FrameNum;
    pstSliceHeader->u8Qp                         = pstFrameParam->stCurFrameRcInfo.u8SliceQp;
    pstSliceHeader->u8DisableDeblockingFilterIdc = pstSeqParam->stDblkParam.u8DblkFilterIdc;
    pstSliceHeader->s8AlphaC0OffsetDiv2          = pstSeqParam->stDblkParam.s8AlphaOffsetDiv2;
    pstSliceHeader->s8BetaOffsetDiv2             = pstSeqParam->stDblkParam.s8BetaOffsetDiv2;

    pstRiscvFrame->u8SliceNum = u32SliceNum;
    pstHalMfeEncSyntax->u8SliceHeaderLen =
        _HalMfeSyntaxWriteSliceHeader(pstHalMfeEncSyntax, pstRpsInfo, pstSeqParam, pstHalMfeEncSyntax->u8SliceHeaderBuf, 0);
    if (!pstHalMfeEncSyntax->u8SliceHeaderLen)
    {
        VenLogE("%s %d. avc write slice 0 header error\n", VENC_FILE_NAME, 936);
        return E_CODEC_RET_FAIL;
    }

    for (s8SliceIdx = 1; s8SliceIdx < u32SliceNum; s8SliceIdx++)
    {
        pstRiscvFrame->u8SliceHeaderBitCnt[s8SliceIdx - 1] =
            _HalMfeSyntaxWriteSliceHeader(pstHalMfeEncSyntax, pstRpsInfo, pstSeqParam, pstRiscvFrame->u8SliceHeader[s8SliceIdx - 1], s8SliceIdx);
        if (!pstRiscvFrame->u8SliceHeaderBitCnt[s8SliceIdx - 1])
        {
            VenLogE("%s %d. avc write slice %d header error\n", VENC_FILE_NAME, 946, s8SliceIdx);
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
            pstHalMfeEncSyntax->u8ReEncodeSliceHeaderLen[i] =
                _HalMfeSyntaxWriteSliceHeader(pstHalMfeEncSyntax, pstRpsInfo, pstSeqParam, pstHalMfeEncSyntax->u8ReEncodeSliceHeaderBuf[i], 0);
            if (!pstHalMfeEncSyntax->u8ReEncodeSliceHeaderLen[i])
            {
                VenLogE("%s %d. hevc write re-encode slice 0 header error\n", VENC_FILE_NAME, 974);
                return E_CODEC_RET_FAIL;
            }

            for (s8SliceIdx = 1; s8SliceIdx < u32SliceNum; s8SliceIdx++)
            {
                pstFrameParam->u8ReEncodeSliceHeaderBitCnt[i][s8SliceIdx - 1] = _HalMfeSyntaxWriteSliceHeader(
                    pstHalMfeEncSyntax, pstRpsInfo, pstSeqParam, pstFrameParam->u8ReEncodeSliceHeader[i][s8SliceIdx - 1], s8SliceIdx);
                if (!pstFrameParam->u8ReEncodeSliceHeaderBitCnt[i][s8SliceIdx - 1])
                {
                    VenLogE("%s %d. hevc write re-encode slice %d header error\n", VENC_FILE_NAME, 984, s8SliceIdx);
                    break;
                }
            }
        }
    }

    if (pstRpsInfo->u8NalRefIdc)
    {
        pstSliceHeader->u8MmcoNum = 0;
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeSyntaxEncodeReorderRef(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalMfeEncSyntax *pstHalMfeEncSyntax)
{
    ST_HalMfeSliceHeader    *pstSliceHeader  = &pstHalMfeEncSyntax->stSliceHeader;
    ST_HalMfeRefReorderList *pstRefList      = pstSliceHeader->stRefReorderList;
    ST_HalCurFrameRpsInfo   *pstRpsInfo      = &pstFrameParam->stCurFrameRpsInfo;
    ST_HalDpbRps            *pstDpbRps       = &pstSeqParam->stDpbRps;
    ST_HalShortTermEntry    *pstCurShortTerm = &pstDpbRps->stShortTerm[pstRpsInfo->s8CurStRpsIdx];
    int32                    i;
    int32                    j;

    pstSliceHeader->u8NumRefIdxL0Active = pstCurShortTerm->u8RefNumOfCurrPic;

    for (i = 0; i < pstSliceHeader->u8NumRefIdxL0Active; i++)
    {
        if (i >= VEN_AVC_REF_LIST_NUM)
        {
            VenLogE("%s %d. reorder list num %d>%d\n", VENC_FILE_NAME, 1016, i, VEN_AVC_REF_LIST_NUM);
            return E_CODEC_RET_FAIL;
        }

        if (pstRpsInfo->u8RefLongterm)
        {
            pstRefList->u8ReorderPicNumIdc = 2;
            pstRefList->s8LongTermPicNum   = 0;
        }
        else
        {
            for (j = 0; j < pstCurShortTerm->u8RefNumInRps; j++)
            {
                if (pstCurShortTerm->u8RefedByCurrPic[j])
                {
                    pstRefList->u8ReorderPicNumIdc = pstCurShortTerm->s8DeltaFrameNum[j] >= 0;
                    pstRefList->s8AbsPicDiff       = HalVcodecMathIntAbs(pstCurShortTerm->s8DeltaFrameNum[j]);
                }
            }
        }

        pstRefList++;
    }

    if (pstRpsInfo->s8CurRpsIdx >= 0)
    {
        pstRefList->u8ReorderPicNumIdc = 3;
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeSyntaxEncodeMmco(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalMfeEncSyntax *pstHalMfeEncSyntax)
{
    ST_HalMfeSliceHeader  *pstSliceHeader      = &pstHalMfeEncSyntax->stSliceHeader;
    ST_HalMfeMmco         *pstMmco             = &pstSliceHeader->stMmcoInfo[pstSliceHeader->u8MmcoNum];
    ST_HalCurFrameRpsInfo *pstRpsInfo          = &pstFrameParam->stCurFrameRpsInfo;
    ST_HalDpbRps          *pstDpbRps           = &pstSeqParam->stDpbRps;
    ST_HalShortTermEntry  *pstCurShortTerm     = &pstDpbRps->stShortTerm[pstRpsInfo->s8CurStRpsIdx];
    ST_HalShortTermEntry  *pstNextShortTerm    = &pstDpbRps->stShortTerm[pstRpsInfo->s8NextRpsIdx];
    ST_HalLongTermEntry   *pstActivestLongTerm = &pstDpbRps->stLongTerm;
    int32                  i;
    int32                  j;
    int32                  s32FrmNumWrapper;
    int32                  s32RefFRameNum;

    for (i = 0; i < pstCurShortTerm->u8RefNumInRps; i++)
    {
        uint8 u8Stay = 0;

        for (j = 0; j < pstNextShortTerm->u8RefNumInRps; j++)
        {
            s32FrmNumWrapper = (pstCurShortTerm->u8IsRefPic ? pstFrameParam->u16FrameNum + 1 : pstFrameParam->u16FrameNum) + pstNextShortTerm->s8DeltaFrameNum[j];
            s32RefFRameNum   = pstFrameParam->u16FrameNum + pstCurShortTerm->s8DeltaFrameNum[i];
            if (s32FrmNumWrapper == s32RefFRameNum)
            {
                u8Stay = 1;
            }
        }

        if (pstActivestLongTerm->u16LongTermPeriod)
        {
            u8Stay = HalMfeSyntaxIsStRefLt(pstFrameParam, pstActivestLongTerm, pstCurShortTerm);
        }

        if (!u8Stay)
        {
            if (pstSliceHeader->u8MmcoNum >= VEN_AVC_MMCO_NUM)
            {
                VenLogE("%s %d. mmco num %d>%d\n", VENC_FILE_NAME, 1088, pstSliceHeader->u8MmcoNum, VEN_AVC_MMCO_NUM);
                return E_CODEC_RET_FAIL;
            }

            pstMmco->u8MemManageCtrlOpt = 1;
            pstMmco->s8PicNumDiff       = -pstCurShortTerm->s8DeltaFrameNum[i];
            pstMmco++;
            pstSliceHeader->u8MmcoNum++;
        }
    }

    if (pstRpsInfo->u8LongTermRefUpdate)
    {
        if (pstSliceHeader->u8MmcoNum >= VEN_AVC_MMCO_NUM)
        {
            VenLogE("%s %d. mmco num %d>%d\n", VENC_FILE_NAME, 1103, pstSliceHeader->u8MmcoNum, VEN_AVC_MMCO_NUM);
            return E_CODEC_RET_FAIL;
        }

        pstMmco->u8MemManageCtrlOpt = 6;
        pstMmco->s8LongTermFrmIdx   = 0;
        pstSliceHeader->u8MmcoNum++;
    }

    return E_CODEC_RET_SUCCESS;
}

uint8 HalMfeSyntaxIsStRefLt(ST_HalFrameParam *pstFrameParam, ST_HalLongTermEntry *pstActivestLongTerm, ST_HalShortTermEntry *pstCurShortTerm)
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
