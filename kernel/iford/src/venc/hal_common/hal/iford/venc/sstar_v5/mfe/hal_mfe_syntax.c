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

static int32 _HalMfeSyntaxCalcLevel(ST_HalSeqParam *pstSeqParam, ST_HalMfeSps *pstSps)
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

static E_CODEC_RET _HalMfeSyntaxResetBs(ST_HalMfeBs *pstBs, uint8 *pu8Buf)
{
    pstBs->u32BitsPos = 0;
    pstBs->u32CodeBit = 0;
    pstBs->pu8CurrPos = pu8Buf;
    pstBs->u8LeftCnt = 16;
    pstBs->u8ZeroCnt = 0;
    pstBs->u32EmulationCnt = 0;
    return E_CODEC_RET_SUCCESS;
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
        VenLogE("%s len overflow u32DataLen=%d, u32Data=0x%X\n", VENC_FILE_NAME, u32DataLen, u32Data);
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

static uint32 _HalMfeSyntaxBsWriteNal(ST_HalMfeBs *pstBs, uint8 u8NalHeader)
{
    uint8 *puVar1;

    if (u8NalHeader != 0)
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
    *puVar1 = u8NalHeader;
    pstBs->u32BitsPos = pstBs->u32BitsPos + 0x28;
    pstBs->u32CodeBit = 0;
    pstBs->u8LeftCnt = 16;
    pstBs->u8ZeroCnt = 0;
    return 0x28;
}

static void _HalMfeSyntaxInitVui(ST_HalMfeVui *pstVui)
{
    CamOsMemset(pstVui,0,0x1c);
    pstVui->stVideoSignal.s8MatrixCoeffs = 1;
    pstVui->stTimingInfo.u8TimingInfoPres = 1;
    pstVui->stTimingInfo.u8FixedFrameRate = 0;
    pstVui->stAspectRatioInfo.u8AspectRatioInfoPresentFlag = 0;
    pstVui->stAspectRatioInfo.u8AspectRatioIdc = 1;
    pstVui->stAspectRatioInfo.u16SarW = 1;
    *(u32 *)&pstVui->stAspectRatioInfo.u16SarH = 1;
    pstVui->stVideoSignal.s8VideoSignalPres = 0;
    pstVui->stVideoSignal.s8VideoFormat = 5;
    pstVui->stVideoSignal.s8VideoFullRange = 1;
    pstVui->stVideoSignal.s8ColourDescPres = 0;
    pstVui->stVideoSignal.s8ColourPrimaries = 1;
    pstVui->stVideoSignal.s8TransfCharacter = 1;
    pstVui->stTimingInfo.u32NumUnitsInTick = 0;
    pstVui->stTimingInfo.u32TimeScale = 0;
}

static void _HalMfeSyntaxInitSps(ST_HalMfeSps *pstSps)
{
    CamOsMemset(pstSps,0,0x38);
    pstSps->u8ProfileIdc = 'd';
    pstSps->u8LevelIdc = ')';
    pstSps->u8Log2MaxFrameNum = 4;
    pstSps->u8PocType = 0;
    pstSps->u8Log2MaxPocLsb = 5;
    pstSps->u8NumRefFrames = 1;
    pstSps->u8CropFlag = 0;
    pstSps->u8VuiParamPres = 1;
    pstSps->u8ScalingListFlag = 0;
    _HalMfeSyntaxInitVui(&pstSps->stVui);
    return;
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
    uint32 uVar1;
    uint32 uVar2;

    uVar1 = _HalMfeGetBits(pstBs);
    if (pstVui->stAspectRatioInfo.u8AspectRatioInfoPresentFlag == 0)
    {
        _HalMfeSyntaxBsWriteU1(pstBs,0);
    }
    else
    {
        _HalMfeSyntaxBsWriteU1(pstBs,1);
        _HalMfeSyntaxBsWrite(pstBs,8,(u32)pstVui->stAspectRatioInfo.u8AspectRatioIdc);
        if (pstVui->stAspectRatioInfo.u8AspectRatioIdc == 0xff)
        {
            _HalMfeSyntaxBsWrite(pstBs,0x10,(u32)pstVui->stAspectRatioInfo.u16SarW);
            _HalMfeSyntaxBsWrite(pstBs,0x10,(u32)pstVui->stAspectRatioInfo.u16SarH);
        }
    }
    _HalMfeSyntaxBsWriteU1(pstBs,(int)pstVui->stOverscanInfo.s8OverscanInfoPresentFlag);
    if (pstVui->stOverscanInfo.s8OverscanInfoPresentFlag != 0)
        _HalMfeSyntaxBsWriteU1(pstBs,(int)pstVui->stOverscanInfo.s8OverscanAppropriateFlag);
    _HalMfeSyntaxBsWriteU1(pstBs,(int)pstVui->stVideoSignal.s8VideoSignalPres);
    if (pstVui->stVideoSignal.s8VideoSignalPres != 0)
    {
        _HalMfeSyntaxBsWrite(pstBs,3,(int)pstVui->stVideoSignal.s8VideoFormat);
        _HalMfeSyntaxBsWriteU1(pstBs,(int)pstVui->stVideoSignal.s8VideoFullRange);
        _HalMfeSyntaxBsWriteU1(pstBs,(int)pstVui->stVideoSignal.s8ColourDescPres);
        if (pstVui->stVideoSignal.s8ColourDescPres != 0)
        {
            _HalMfeSyntaxBsWrite(pstBs,8,(int)pstVui->stVideoSignal.s8ColourPrimaries);
            _HalMfeSyntaxBsWrite(pstBs,8,(int)pstVui->stVideoSignal.s8TransfCharacter);
            _HalMfeSyntaxBsWrite(pstBs,8,(int)pstVui->stVideoSignal.s8MatrixCoeffs);
        }
    }
    _HalMfeSyntaxBsWriteU1(pstBs,0);
    _HalMfeSyntaxBsWriteU1(pstBs,(u32)pstVui->stTimingInfo.u8TimingInfoPres);
    if (pstVui->stTimingInfo.u8TimingInfoPres != 0)
    {
        _HalMfeSyntaxBsWrite32(pstBs,pstVui->stTimingInfo.u32NumUnitsInTick);
        _HalMfeSyntaxBsWrite32(pstBs,pstVui->stTimingInfo.u32TimeScale);
        _HalMfeSyntaxBsWriteU1(pstBs,(u32)pstVui->stTimingInfo.u8FixedFrameRate);
    }
    _HalMfeSyntaxBsWriteU1(pstBs,0);
    _HalMfeSyntaxBsWriteU1(pstBs,0);
    _HalMfeSyntaxBsWriteU1(pstBs,0);
    _HalMfeSyntaxBsWriteU1(pstBs,0);
    uVar2 = _HalMfeGetBits(pstBs);
    return uVar2 - uVar1;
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
        VenLogE("%s %d, not support b frame\n", VENC_FILE_NAME, 463);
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
                    VenLogE("%s %d. mmco support 1/6 now. %d\n", VENC_FILE_NAME, 498, pstMmco->u8MemManageCtrlOpt);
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

E_CODEC_RET HalMfeSyntaxInit(ST_HalMfeEncSyntax *pstHalMfeEncSyntax)
{
    ST_HalMfeSps *pstSps;

    pstSps = &pstHalMfeEncSyntax->stSps;
    _HalMfeSyntaxInitSps(pstSps);
    _HalMfeSyntaxInitPps(&pstHalMfeEncSyntax->stPps,pstSps);
    _HalMfeSyntaxInitSliceHeader(&pstHalMfeEncSyntax->stSliceHeader);
    pstHalMfeEncSyntax->stPps.pstSps = pstSps;
    pstHalMfeEncSyntax->stSliceHeader.pstSps = pstSps;
    pstHalMfeEncSyntax->stSliceHeader.pstPps = &pstHalMfeEncSyntax->stPps;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeSyntaxSeqCfg(ST_HalMfeEncSyntax *pstHalMfeEncSyntax, ST_HalSeqParam *pstSeqParam)
{
    u8 uVar1;
    int8 iVar2;
    u8 uVar3;
    u8 uVar4;
    u8 uVar5;
    u16 uVar6;
    int32 iVar7;
    u32 uVar8;
    uint32 uVar9;
    uint8 uVar10;
    int iVar11;
    uint32 uVar12;
    uint8 uVar13;
    uint16 uVar14;
    int iVar15;
    u32 uVar16;
    u32 v0;
    ST_HalMfeBs stOutBs;

    CamOsMemset(&stOutBs,0,0x14);
    *(u16 *)((char *)&iVar15 + 0) = pstSeqParam->stResParam.u16EncWidth;
    *(u16 *)((char *)&iVar15 + 2) = pstSeqParam->stResParam.u16EncHeight;
    *(u16 *)((char *)&iVar11 + 0) = pstSeqParam->stResParam.u16EncWidthAlign;
    *(u16 *)((char *)&iVar11 + 2) = pstSeqParam->stResParam.u16EncHeightAlign;
    uVar14 = 0;
    if (iVar11 == iVar15)
    {
        pstHalMfeEncSyntax->stSps.u8CropFlag = 0;
        pstHalMfeEncSyntax->stSps.u16CropLeft = 0;
        pstHalMfeEncSyntax->stSps.u16CropRight = 0;
        pstHalMfeEncSyntax->stSps.u16CropTop = 0;
    }
    else
    {
        pstHalMfeEncSyntax->stSps.u16CropLeft = 0;
        pstHalMfeEncSyntax->stSps.u16CropTop = 0;
        pstHalMfeEncSyntax->stSps.u8CropFlag = 1;
        pstHalMfeEncSyntax->stSps.u16CropRight = (uint16)((int)((u32)pstSeqParam->stResParam.u16EncWidthAlign - (u32)pstSeqParam->stResParam.u16EncWidth) >> 1);
        uVar14 = (uint16)((int)((u32)pstSeqParam->stResParam.u16EncHeightAlign - (u32)pstSeqParam->stResParam.u16EncHeight) >> 1);
    }
    pstHalMfeEncSyntax->stSps.u16CropBottom = uVar14;
    pstHalMfeEncSyntax->stSps.u16PicWidthMbAlign = pstSeqParam->stResParam.u16EncWidthInMinBlock;
    pstHalMfeEncSyntax->stSps.u16PicHeightMbAlign = pstSeqParam->stResParam.u16EncHeightInMinBlock ;
    pstHalMfeEncSyntax->stSps.u8NumRefFrames = pstSeqParam->stDpbBufPool.s8VirBufNum + 0xff;
    uVar1 = (u8)pstSeqParam->stProfileFeature.eProfile;
    pstHalMfeEncSyntax->stSps.u8ProfileIdc = uVar1;
    iVar7 = _HalMfeSyntaxCalcLevel(pstSeqParam,&pstHalMfeEncSyntax->stSps);
    pstHalMfeEncSyntax->stSps.u8LevelIdc = (uint8)iVar7;
    pstHalMfeEncSyntax->stPps.u8CabacEnFlag = pstSeqParam->stProfileFeature.u8EntropyMode;
    pstHalMfeEncSyntax->stPps.u8Trans8x8Mode = pstSeqParam->stProfileFeature.u8Transform8x8Flag;
    iVar2 = pstSeqParam->stTransParam.s8CbQpOffset;
    pstHalMfeEncSyntax->stPps.s8ChromaQpIdxOffset = iVar2;
    pstHalMfeEncSyntax->stPps.s8SecondChromaQpIdxOffset = iVar2;
    pstHalMfeEncSyntax->stPps.u8PicScalingPresent = pstSeqParam->stScalingListInfo.eScalingListMode == E_HAL_SCALING_LIST_ON;
    if (pstSeqParam->u8AvcPocType == 0)
    {
        uVar10 = 4;
        uVar13 = 0;
    }
    else
    {
        uVar13 = 2;
        uVar10 = 5;
    }
    pstHalMfeEncSyntax->stSps.u8PocType = uVar13;
    pstHalMfeEncSyntax->stSps.u8Log2MaxFrameNum = uVar10;
    if ((uVar13 == 0) || ((uVar1 != E_AVC_PROFILE_BP && (uVar1 != E_AVC_PROFILE_MP))))
    {
        uVar13 = 0;
    }
    else
        uVar13 = 1;
    pstHalMfeEncSyntax->stSps.u8ConstraintSet1 = uVar13;
    uVar8 = *(u32 *)&pstSeqParam->stAv1eVui;
    uVar9 = pstSeqParam->stAv1eVui.stAv1eTimingInfo.u32NumUnintsInDisplayTick;
    uVar1 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 8);
    uVar3 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 9);
    uVar4 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 10);
    uVar5 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 0xb);
    uVar16 = *(u32 *)&pstSeqParam->stAv1eVui.stAv1eTimingInfo.s8EqualPictureInterval ;
    pstHalMfeEncSyntax->stSps.stVui.stAspectRatioInfo.u8AspectRatioInfoPresentFlag = (s8)uVar8;
    pstHalMfeEncSyntax->stSps.stVui.stAspectRatioInfo.u8AspectRatioIdc = (s8)((u32)uVar8 >> 8);
    pstHalMfeEncSyntax->stSps.stVui.stAspectRatioInfo.u16SarW = (short)((u32)uVar8 >> 0x10);
    *(uint32 *)&pstHalMfeEncSyntax->stSps.stVui.stAspectRatioInfo.u16SarH = uVar9;
    pstHalMfeEncSyntax->stSps.stVui.stVideoSignal.s8VideoSignalPres = uVar1;
    pstHalMfeEncSyntax->stSps.stVui.stVideoSignal.s8VideoFormat = uVar3;
    pstHalMfeEncSyntax->stSps.stVui.stVideoSignal.s8VideoFullRange = uVar4;
    pstHalMfeEncSyntax->stSps.stVui.stVideoSignal.s8ColourDescPres = uVar5;
    *(u32 *)&pstHalMfeEncSyntax->stSps.stVui.stVideoSignal.s8ColourPrimaries = uVar16;
    uVar1 = *(u8 *)((int)&pstSeqParam->stAv1eVui + 0x11);
    uVar6 = *(u16 *)((int)&pstSeqParam->stAv1eVui + 0x12);
    uVar9 = *(uint32 *)((int)&pstSeqParam->stAv1eVui + 0x14);
    uVar12 = pstSeqParam->stAv1eVui.stBufferModel.u32NumUnitsInDecodingTick;
    pstHalMfeEncSyntax->stSps.stVui.stTimingInfo.u8TimingInfoPres = *(u8 *)((int)&pstSeqParam->stAv1eVui + 0x10);
    pstHalMfeEncSyntax->stSps.stVui.stTimingInfo.u8FixedFrameRate = uVar1;
    *(u16 *)((u8 *)&pstHalMfeEncSyntax->stSps.stVui.stTimingInfo + 0x2) = uVar6;
    pstHalMfeEncSyntax->stSps.stVui.stTimingInfo.u32NumUnitsInTick = uVar9;
    pstHalMfeEncSyntax->stSps.stVui.stTimingInfo.u32TimeScale = uVar12;
    _HalMfeSyntaxResetBs(&stOutBs,pstHalMfeEncSyntax->u8SpsPpsHeaderBuf);
    _HalMfeSyntaxWriteSps(&stOutBs,&pstHalMfeEncSyntax->stSps);
    _HalMfeSyntaxWritePps(&stOutBs,&pstHalMfeEncSyntax->stPps,pstSeqParam);
    _HalMfeSyntaxFlushBs(&stOutBs);
    uVar9 = _HalMfeGetBits(&stOutBs);
    v0 = uVar9 & 0xffff;
    pstHalMfeEncSyntax->u16SpsPpsHeaderLen = (uint16)uVar9;
    if (0x400 < v0)
        VenLogE("vps sps pps header size %d>%d\n",v0,0x400);
    return (u32)(0x400 < v0);
}

E_CODEC_RET HalMfeSyntaxEncSliceHeader(ST_HalMfeEncSyntax *pstHalMfeEncSyntax, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    u8 bVar1;
    uint32 uVar2;
    E_CODEC_RET EVar3;
    E_AVC_SLICE_TYPE EVar4;
    u32 v2;
    u8 *pbVar5;

    pbVar5 = pstSeqParam->stRiscvFrameBuf.pVirtAddr;
    bVar1 = pstSeqParam->stMulitSlice.u8SliceNum;
    if (pstFrameParam->stCurFrameRpsInfo.s8CurRpsIdx < 0)
    {
        pstHalMfeEncSyntax->stSliceHeader.u16IdrPid = pstHalMfeEncSyntax->stSliceHeader.u16IdrPid ^ 1;
        EVar4 = E_AVC_SLICE_TYPE_I;
    }
    else
        EVar4 = E_AVC_SLICE_TYPE_P;
    pstHalMfeEncSyntax->stSliceHeader.eSliceType = EVar4;
    pstHalMfeEncSyntax->stSliceHeader.u16Poc = pstFrameParam->u16Poc;
    pstHalMfeEncSyntax->stSliceHeader.u16FramemNum = pstFrameParam->u16FrameNum;
    pstHalMfeEncSyntax->stSliceHeader.u8Qp = pstFrameParam->stCurFrameRcInfo.u8SliceQp;
    pstHalMfeEncSyntax->stSliceHeader.u8DisableDeblockingFilterIdc = pstSeqParam->stDblkParam.u8DblkFilterIdc;
    pstHalMfeEncSyntax->stSliceHeader.s8AlphaC0OffsetDiv2 = pstSeqParam->stDblkParam.s8AlphaOffsetDiv2;
    pstHalMfeEncSyntax->stSliceHeader.s8BetaOffsetDiv2 = pstSeqParam->stDblkParam.s8BetaOffsetDiv2 ;
    *pbVar5 = bVar1;
    uVar2 = _HalMfeSyntaxWriteSliceHeader(pstHalMfeEncSyntax,&pstFrameParam->stCurFrameRpsInfo,pstSeqParam, pstHalMfeEncSyntax->u8SliceHeaderBuf,0);
    pstHalMfeEncSyntax->u8SliceHeaderLen = (uint8)uVar2;
    if ((uVar2 & 0xff) == 0)
    {
        VenLogE("%s %d. avc write slice 0 header error\n","hal_mfe_syntax.c",0x37b);
    LAB_60020b94:
        EVar3 = E_CODEC_RET_FAIL;
    }
    else
    {
        for (v2 = 1; v2 < bVar1; v2 = (u32)(s8)((int8)v2 + 1))
        {
            uVar2 = _HalMfeSyntaxWriteSliceHeader(pstHalMfeEncSyntax,&pstFrameParam->stCurFrameRpsInfo,pstSeqParam, pbVar5 + v2 * 0x10,(int8)v2);
            pbVar5[v2] = (u8)uVar2;
            if ((uVar2 & 0xff) == 0)
            {
                VenLogE("%s %d. avc write slice %d header error\n","hal_mfe_syntax.c",0x385,v2);
                goto LAB_60020b94;
            }
        }
        EVar3 = E_CODEC_RET_SUCCESS;
        if (pstFrameParam->stCurFrameRpsInfo.u8NalRefIdc != 0)
        {
            pstHalMfeEncSyntax->stSliceHeader.u8MmcoNum = 0;
            EVar3 = E_CODEC_RET_SUCCESS;
        }
    }
    return EVar3;
}

E_CODEC_RET HalMfeSyntaxEncodeReorderRef(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalMfeEncSyntax *pstHalMfeEncSyntax)
{
    s8 cVar1;
    int iVar2;
    ST_HalMfeRefReorderList *pSVar3;
    int iVar4;
    int iVar5;
    uint8 *puVar6;

    cVar1 = pstFrameParam->stCurFrameRpsInfo.s8CurStRpsIdx;
    pSVar3 = pstHalMfeEncSyntax->stSliceHeader.stRefReorderList;
    iVar5 = 0;
    pstHalMfeEncSyntax->stSliceHeader.u8NumRefIdxL0Active = ((ST_HalDpbRps *)(&pstSeqParam->stDpbBufPool + 1))->stShortTerm[cVar1].u8RefNumOfCurrPic;
    while ( 1 )
    {
        if ((int)(u32)pstHalMfeEncSyntax->stSliceHeader.u8NumRefIdxL0Active <= iVar5)
        {
            if (-1 < pstFrameParam->stCurFrameRpsInfo.s8CurRpsIdx)
                pSVar3->u8ReorderPicNumIdc = 3;
            return E_CODEC_RET_SUCCESS;
        }
        if (iVar5 == 3)
            break;
        if (pstFrameParam->stCurFrameRpsInfo.u8RefLongterm == 0)
        {
            puVar6 = ((ST_HalDpbRps *)(&pstSeqParam->stDpbBufPool + 1))->stShortTerm[cVar1]. u8RefedByCurrPic;
            for (iVar4 = 0; iVar4 < (int)(u32)((ST_HalDpbRps *)(&pstSeqParam->stDpbBufPool + 1))->stShortTerm[cVar1]. u8RefNumInRps; iVar4 = iVar4 + 1)
            {
                if (*puVar6 != 0)
                {
                    pSVar3->u8ReorderPicNumIdc = (u8)~puVar6[-0x13] >> 7;
                    iVar2 = HalVcodecMathIntAbs((int)(s8)puVar6[-0x13]);
                    pSVar3->s8AbsPicDiff = (int8)iVar2;
                }
                puVar6 = puVar6 + 1;
            }
        }
        else
        {
            pSVar3->u8ReorderPicNumIdc = 2;
            pSVar3->s8AbsPicDiff = 0;
        }
        pSVar3 = pSVar3 + 1;
        iVar5 = iVar5 + 1;
    }
    VenLogE("%s %d. reorder list num %d>%d\n","hal_mfe_syntax.c",0x3a3,3,2);
    return E_CODEC_RET_FAIL;
}

E_CODEC_RET HalMfeSyntaxEncodeMmco(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalMfeEncSyntax *pstHalMfeEncSyntax)
{
    s8 cVar1;
    s8 cVar2;
    s8 cVar3;
    uint8 uVar4;
    E_CODEC_RET EVar5;
    int8 *piVar6;
    int8 *piVar7;
    int iVar8;
    u32 uVar9;
    int8 *piVar10;
    ST_HalMfeMmco *pSVar11;
    ST_HalMfeMmco *pSVar12;
    int iVar13;
    u32 uVar14;

    cVar1 = pstFrameParam->stCurFrameRpsInfo.s8CurStRpsIdx;
    cVar2 = pstFrameParam->stCurFrameRpsInfo.s8NextRpsIdx;
    piVar10 = ((ST_HalDpbRps *)(&pstSeqParam->stDpbBufPool + 1))->stShortTerm[cVar1].s8DeltaFrameNum;
    iVar13 = 0;
    pSVar11 = pstHalMfeEncSyntax->stSliceHeader.stMmcoInfo + pstHalMfeEncSyntax->stSliceHeader.u8MmcoNum;
    do
    {
        if ((int)(u32)((ST_HalDpbRps *)(&pstSeqParam->stDpbBufPool + 1))->stShortTerm[cVar1]. u8RefNumInRps <= iVar13)
        {
            EVar5 = E_CODEC_RET_SUCCESS;
            if (pstFrameParam->stCurFrameRpsInfo.u8LongTermRefUpdate != 0)
            {
                uVar9 = (u32)pstHalMfeEncSyntax->stSliceHeader.u8MmcoNum;
                if (uVar9 < 5)
                {
                    EVar5 = E_CODEC_RET_SUCCESS;
                    pSVar11->u8MemManageCtrlOpt = 6;
                    pSVar11->s8PicNumDiff = 0;
                    pstHalMfeEncSyntax->stSliceHeader.u8MmcoNum = pstHalMfeEncSyntax->stSliceHeader.u8MmcoNum + 1;
                }
                else
                {
                    iVar13 = 0x3fa;
                LAB_60020d8e:
                    VenLogE("%s %d. mmco num %d>%d\n","hal_mfe_syntax.c",iVar13,uVar9,4);
                    EVar5 = E_CODEC_RET_FAIL;
                }
            }
            return EVar5;
        }
        uVar4 = 0;
        iVar8 = 0;
        piVar7 = ((ST_HalDpbRps *)(&pstSeqParam->stDpbBufPool + 1))->stShortTerm[(short)cVar2]. s8DeltaFrameNum;
        while (iVar8 < (int)(u32)((ST_HalDpbRps *)(&pstSeqParam->stDpbBufPool + 1))->stShortTerm[cVar2] .u8RefNumInRps)
        {
            uVar14 = (u32)pstFrameParam->u16FrameNum;
            iVar8 = iVar8 + 1;
            piVar6 = piVar7 + 1;
            cVar3 = *piVar7;
            uVar9 = uVar14;
            if (((ST_HalDpbRps *)(&pstSeqParam->stDpbBufPool + 1))->stShortTerm[cVar1].u8IsRefPic != 0)
                uVar9 = uVar14 + 1;
            piVar7 = piVar6;
            if (uVar9 + (int)cVar3 == uVar14 + (int)*piVar10)
                uVar4 = 1;
        }
        if (pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod != 0)
            uVar4 = HalMfeSyntaxIsStRefLt(pstFrameParam,&pstSeqParam->stDpbRps.stLongTerm, pstSeqParam->stDpbRps.stShortTerm + cVar1);
        pSVar12 = pSVar11;
        if (uVar4 == 0)
        {
            uVar9 = (u32)pstHalMfeEncSyntax->stSliceHeader.u8MmcoNum;
            if (4 < uVar9)
            {
                iVar13 = 0x3eb;
                goto LAB_60020d8e;
            }
            pSVar11->u8MemManageCtrlOpt = 1;
            pSVar12 = pSVar11 + 1;
            pSVar11->s8PicNumDiff = -*piVar10;
            pstHalMfeEncSyntax->stSliceHeader.u8MmcoNum = pstHalMfeEncSyntax->stSliceHeader.u8MmcoNum + 1;
        }
        iVar13 = iVar13 + 1;
        piVar10 = piVar10 + 1;
        pSVar11 = pSVar12;
    } while ( 1 );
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
