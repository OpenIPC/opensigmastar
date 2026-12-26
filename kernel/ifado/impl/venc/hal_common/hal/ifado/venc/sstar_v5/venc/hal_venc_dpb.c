#include "inc/hal_venc_dpb.h"

#include "../../../../common/inc/hal_vcodec_common.h"
#include "cam_os_wrapper.h"

#define DPB_BUF_NUM          4
#define DPB_POC_INVALID      1023
#define DPB_GOP_SIZE_MAX     4
#define DPB_REF_NUM_MAX      16
#define DPB_SHORT_TERM_NUM   9
#define DPB_ALIGN(addr, len) (((addr) + (len)-1) & ~((uint64)(len)-1))
#define DPB_NEXT_ADDR(last)  ((uint64)((last) + 1) << 4)

static E_CODEC_RET _HalVencCalculateRefRelationship(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, int s32CurRefPoc)
{
    ST_HalDpbRps         *pstDpbRps        = &pstSeqParam->stDpbRps;
    int8                  s8GopSize        = pstDpbRps->stShortTermGopRefSet.s8GopSize;
    ST_HalLongTermEntry  *pstCurstLongTerm = &pstDpbRps->stLongTerm;
    ST_HalShortTermEntry *pstColShortTerm;
    uint8                 u8RefedIdx;
    uint16                u16CurPoc   = pstFrameParam->u16Poc;
    uint16                u16ColPoc   = 0;
    uint16                u16ColRefPoc = 0;

    if (u16CurPoc && s8GopSize && s32CurRefPoc)
    {
        u16ColPoc = s32CurRefPoc;
        if (pstFrameParam->stCurFrameRpsInfo.u8RefLongterm == 1)
        {
            u16ColRefPoc = pstCurstLongTerm->u16PocOfLongTermRefPic;
        }
        else
        {
            int8 s8ColGopEntry = (s32CurRefPoc - 1) % s8GopSize;

            pstColShortTerm = &pstDpbRps->stShortTerm[s8ColGopEntry];
            u8RefedIdx      = pstColShortTerm->u8RefedIdx[0];
            u16ColRefPoc    = s32CurRefPoc + pstColShortTerm->s8DeltaPoc[u8RefedIdx];
        }
    }

    pstFrameParam->u16RefPoc    = s32CurRefPoc;
    pstFrameParam->u16ColPoc    = u16ColPoc;
    pstFrameParam->u16ColRefPoc = u16ColRefPoc;

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencCalculateRefType(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalDpbRps          *pstRps              = &pstSeqParam->stDpbRps;
    ST_HalCurFrameRpsInfo *pstCurFrameRpsInfo  = &pstFrameParam->stCurFrameRpsInfo;
    ST_HalLongTermEntry   *pstActivestLongTerm = &pstRps->stLongTerm;
    ST_HalShortTermEntry  *pstActiveShortTerm  = NULL;
    ST_HalShortTermEntry  *pstNextShortTerm    = NULL;
    int8                   s8GopSize;
    int32                  s32Poc     = pstFrameParam->u16Poc;
    int32                  s32NextPoc = s32Poc + 1;
    int32                  s32RefPoc;
    int32                  s32NextRefPoc;

    if (pstFrameParam->u8SFrame)
    {
        pstFrameParam->eRefType          = E_VENC_REF_TYPE_BASE_SWITCH;
        pstFrameParam->eNextFrameRefType = E_VENC_REF_TYPE_BASE_P_REFBYBASE;
    }
    else if (pstSeqParam->u8LongTermFlag)
    {
        if (pstCurFrameRpsInfo->u8RefLongterm)
        {
            pstFrameParam->eRefType =
                pstCurFrameRpsInfo->u16PocOfLongTermRefPic == 0 ? E_VENC_REF_TYPE_BASE_P_REFTOIDR : E_VENC_REF_TYPE_BASE_P_REFBYBASE;
            pstFrameParam->eNextFrameRefType = E_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE;
        }
        else if (s32NextPoc % pstActivestLongTerm->u16LongTermPeriod == 0)
        {
            pstFrameParam->eRefType = E_VENC_REF_TYPE_ENHANCE_P_NOTFORREF;
            pstFrameParam->eNextFrameRefType =
                pstCurFrameRpsInfo->u16PocOfLongTermRefPic == 0 ? E_VENC_REF_TYPE_BASE_P_REFTOIDR : E_VENC_REF_TYPE_BASE_P_REFBYBASE;
        }
        else
        {
            pstFrameParam->eRefType = s32Poc == 0 ? E_VENC_REF_TYPE_BASE_IDR : E_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE;
            if ((s32Poc + 2) % pstActivestLongTerm->u16LongTermPeriod == 0)
            {
                pstFrameParam->eNextFrameRefType = E_VENC_REF_TYPE_ENHANCE_P_NOTFORREF;
            }
            else
            {
                pstFrameParam->eNextFrameRefType = E_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE;
            }
        }
    }
    else
    {
        s32RefPoc = pstFrameParam->u16RefPoc;
        s8GopSize = pstRps->stShortTermGopRefSet.s8GopSize;
        if (s32Poc == 0)
        {
            pstFrameParam->eRefType = E_VENC_REF_TYPE_BASE_IDR;
        }
        else
        {
            pstActiveShortTerm = &pstRps->stShortTerm[pstCurFrameRpsInfo->s8CurStRpsIdx];
        }
        pstNextShortTerm = &pstRps->stShortTerm[pstCurFrameRpsInfo->s8NextRpsIdx];
        s32NextRefPoc    = s32NextPoc + pstNextShortTerm->s8DeltaPoc[pstNextShortTerm->u8RefedIdx[0]];

        if (pstActiveShortTerm && pstActiveShortTerm->s8PocInGop == pstRps->stShortTermGopRefSet.s8GopSize)
        {
            pstFrameParam->eRefType = s32RefPoc == 0 ? E_VENC_REF_TYPE_BASE_P_REFTOIDR : E_VENC_REF_TYPE_BASE_P_REFBYBASE;
        }
        if (pstNextShortTerm->s8PocInGop == pstRps->stShortTermGopRefSet.s8GopSize)
        {
            pstFrameParam->eNextFrameRefType = s32NextRefPoc == 0 ? E_VENC_REF_TYPE_BASE_P_REFTOIDR : E_VENC_REF_TYPE_BASE_P_REFBYBASE;
        }

        if (pstActiveShortTerm && !pstActiveShortTerm->u8IsRefPic)
        {
            pstFrameParam->eRefType = E_VENC_REF_TYPE_ENHANCE_P_NOTFORREF;
        }
        if (!pstNextShortTerm->u8IsRefPic)
        {
            pstFrameParam->eNextFrameRefType = E_VENC_REF_TYPE_ENHANCE_P_NOTFORREF;
        }

        if (s8GopSize == 4)
        {
            if (pstActiveShortTerm && pstActiveShortTerm->s8PocInGop == 2)
            {
                pstFrameParam->eRefType = s32RefPoc == 0 ? E_VENC_REF_TYPE_BASE_P_REFTOIDR : E_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE;
            }
            if (pstNextShortTerm->s8PocInGop == 2)
            {
                pstFrameParam->eNextFrameRefType = s32NextRefPoc == 0 ? E_VENC_REF_TYPE_BASE_P_REFTOIDR : E_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE;
            }
        }
    }

    if (s32NextPoc % pstSeqParam->stRcParam.u32IntraPeriod == 0)
    {
        pstFrameParam->eNextFrameRefType = E_VENC_REF_TYPE_BASE_IDR;
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencDpbTo2ndStRps(int8 s8RefPoc, uint8 *pu8RefNumInRps, int8 *ps8TempDeltaPoc)
{
    int i;
    int j;

    for (i = 0; i < *pu8RefNumInRps; i++)
    {
        if (ps8TempDeltaPoc[i] > s8RefPoc)
        {
            break;
        }
        else if (ps8TempDeltaPoc[i] == s8RefPoc)
        {
            return E_CODEC_RET_SUCCESS;
        }
    }

    for (j = *pu8RefNumInRps - 1; j >= i; j--)
    {
        ps8TempDeltaPoc[j + 1] = ps8TempDeltaPoc[j];
    }
    ps8TempDeltaPoc[i] = s8RefPoc;
    (*pu8RefNumInRps)++;

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencDpbToStRps(int8 s8GopSize, int8 s8GopEntry, int8 s8RefPoc, ST_HalShortTermEntry *pstShortTerm, int8 (*s8TempDeltaPoc)[16])
{
    int i;

    for (i = 0; i < s8GopSize * 2; i++)
    {
        int8 s8PrevGopEntry = s8GopEntry - (i + 1);
        int8 s8PocInGop     = (s8PrevGopEntry - (s8GopSize - 1)) / s8GopSize * s8GopSize;
        int8 s8GopIdx       = s8PrevGopEntry - s8PocInGop;
        int8 s8RefPocWrap   = s8RefPoc - s8PocInGop;

        if (pstShortTerm[s8GopIdx].s8PocInGop == s8RefPocWrap)
        {
            _HalVencDpbTo2ndStRps(s8RefPoc, &pstShortTerm[s8GopEntry].u8RefNumInRps, s8TempDeltaPoc[s8GopEntry]);
            break;
        }
        else
        {
            _HalVencDpbTo2ndStRps(s8RefPocWrap, &pstShortTerm[s8GopIdx].u8RefNumInRps, s8TempDeltaPoc[s8GopIdx]);
        }
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencGenDeltaFrmNum(ST_HalDpbRps *pstRps, int s8GopEntry)
{
    int32                 i;
    int32                 j;
    ST_HalShortTermEntry *pstShortTerm = &pstRps->stShortTerm[s8GopEntry];

    for (i = 0; i < pstShortTerm->u8RefNumInRps; i++)
    {
        int8 s8NotRefNum   = 0;
        int8 s8DeltaPoc    = pstShortTerm->s8DeltaPoc[i];
        int8 s8RefPocInGop = pstShortTerm->s8PocInGop + s8DeltaPoc;

        for (j = 0; j < s8GopEntry; j++)
        {
            ST_HalShortTermEntry *pstTempShortTerm = &pstRps->stShortTerm[j];

            if (!pstTempShortTerm->u8IsRefPic && pstTempShortTerm->s8PocInGop >= s8RefPocInGop)
            {
                s8NotRefNum++;
            }
        }
        pstShortTerm->s8DeltaFrameNum[i] = s8DeltaPoc + s8NotRefNum;
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencDpbGenShortTermRps(ST_HalSeqParam *pstSeqParam, ST_HalDpbRps *pstRps)
{
    int                   i;
    int                   j;
    int8                  s8PicIdx;
    int8                  s8GopEntry;
    int8                  s8ExtraRpsNum = 0;
    int8                  s8RefAbsPoc;
    uint8                 u8VerifiedGop    = 0;
    uint8                 u8VerifiedPicNum = 0;
    uint8                 u8VerifiedPic[DPB_SHORT_TERM_NUM];
    int8                  s8GopSize = pstRps->stShortTermGopRefSet.s8GopSize;
    ST_HalShortTermEntry *pstShortTerm;
    ST_HalShortTermEntry *pstTempShortTerm;

    if (s8GopSize <= 0)
    {
        VenLogE("maybe params ref isn't set \n");
        return E_CODEC_RET_FAIL;
    }

    for (i = 0; i < DPB_SHORT_TERM_NUM; i++)
    {
        pstRps->stShortTerm[i].u8IsRefPic      = 0;
        pstRps->stShortTerm[i].u8RpsPrediction = i > 0;
        u8VerifiedPic[i]                       = 0;
    }

    for (s8PicIdx = 0; !u8VerifiedGop; s8PicIdx++)
    {
        int8  s8CurrAbsPoc;
        uint8 u8RefNumFound     = 0;
        uint8 u8BelongToCurrGop = 1;
        uint8 u8ExtraRefNum     = 0;

        s8GopEntry   = s8PicIdx % s8GopSize;
        pstShortTerm = &pstRps->stShortTerm[s8GopEntry];
        s8CurrAbsPoc = s8PicIdx / s8GopSize * s8GopSize + pstShortTerm->s8PocInGop;

        for (i = 0; i < pstShortTerm->u8RefNumInRps; i++)
        {
            pstShortTerm->u8RefedByCurrPic[i] = 0;
            if (u8RefNumFound < pstShortTerm->u8RefNumOfCurrPic)
            {
                s8RefAbsPoc = s8CurrAbsPoc + pstShortTerm->s8DeltaPoc[i];
                if (s8RefAbsPoc < 0)
                {
                    u8BelongToCurrGop = 0;
                }
                else
                {
                    for (j = 0; j < s8GopSize; j++)
                    {
                        if (s8RefAbsPoc % s8GopSize == pstRps->stShortTerm[j].s8PocInGop % s8GopSize)
                        {
                            pstRps->stShortTerm[j].u8IsRefPic         = 1;
                            pstShortTerm->u8RefedByCurrPic[i]         = 1;
                            pstShortTerm->u8RefedIdx[u8RefNumFound++] = i;
                        }
                    }
                }
            }
        }

        if (u8BelongToCurrGop)
        {
            if (!u8VerifiedPic[s8GopEntry])
            {
                u8VerifiedPicNum++;
                u8VerifiedPic[s8GopEntry] = 1;
                u8VerifiedGop             = u8VerifiedPicNum == s8GopSize;
            }
        }
        else
        {
            pstTempShortTerm = &pstRps->stShortTerm[s8GopSize + s8ExtraRpsNum];
            CamOsMemcpy(pstTempShortTerm, pstShortTerm, sizeof(ST_HalShortTermEntry));
            for (i = 0; i < pstShortTerm->u8RefNumInRps; i++)
            {
                s8RefAbsPoc = s8CurrAbsPoc + pstShortTerm->s8DeltaPoc[i];
                if (s8RefAbsPoc >= 0)
                {
                    pstTempShortTerm->s8DeltaPoc[u8ExtraRefNum]       = pstShortTerm->s8DeltaPoc[i];
                    pstTempShortTerm->u8RefedByCurrPic[u8ExtraRefNum] = pstTempShortTerm->u8RefedByCurrPic[i];
                    u8ExtraRefNum++;
                }
            }
            pstTempShortTerm->u8RefNumInRps = u8ExtraRefNum;
            pstTempShortTerm->s8PocInGop    = s8CurrAbsPoc;
            if (s8ExtraRpsNum == 0)
            {
                pstTempShortTerm->u8RpsPrediction = 0;
            }
            s8ExtraRpsNum++;
        }
    }

    for (s8GopEntry = 0; s8GopEntry < s8GopSize + s8ExtraRpsNum; s8GopEntry++)
    {
        pstShortTerm              = &pstRps->stShortTerm[s8GopEntry];
        pstShortTerm->u8RefIdcNum = 0;
        pstShortTerm->u8NegNum    = 0;
        pstShortTerm->u8PosNum    = 0;
        for (i = 0; i < pstShortTerm->u8RefNumInRps; i++)
        {
            if (pstShortTerm->s8DeltaPoc[i] > 0)
            {
                pstShortTerm->u8PosNum++;
            }
            else
            {
                pstShortTerm->u8NegNum++;
            }
        }

        if (pstShortTerm->u8RpsPrediction)
        {
            int8 s8ExtraRefNumInRps = 0;

            pstTempShortTerm          = &pstRps->stShortTerm[s8GopEntry - 1];
            pstShortTerm->s8DeltaRps  = pstTempShortTerm->s8PocInGop - pstShortTerm->s8PocInGop;
            pstShortTerm->u8RefIdcNum = pstTempShortTerm->u8RefNumInRps + 1;
            for (i = 0; i <= pstTempShortTerm->u8RefNumInRps; i++)
            {
                int8 s8DeltaPoc = i < pstTempShortTerm->u8RefNumInRps ? pstTempShortTerm->s8DeltaPoc[i] : 0;

                pstShortTerm->u8RefIdc[i] = 0;
                for (j = 0; j < pstShortTerm->u8RefNumInRps; j++)
                {
                    if (pstShortTerm->s8DeltaPoc[j] == s8DeltaPoc + pstShortTerm->s8DeltaRps)
                    {
                        s8ExtraRefNumInRps++;
                        pstShortTerm->u8RefIdc[i] = pstShortTerm->u8RefedByCurrPic[j] ? 1 : 2;
                        break;
                    }
                }
            }
            if (s8ExtraRefNumInRps != pstShortTerm->u8RefNumInRps)
            {
                pstShortTerm->u8RpsPrediction = 0;
            }
        }
        _HalVencGenDeltaFrmNum(pstRps, s8GopEntry);
    }

    if (pstRps->stLongTerm.u16LongTermPeriod)
    {
        pstShortTerm                  = &pstRps->stShortTerm[s8GopEntry];
        pstShortTerm->u8RefIdcNum     = 0;
        pstShortTerm->u8NegNum        = 0;
        pstShortTerm->u8PosNum        = 0;
        pstShortTerm->u8RpsPrediction = 0;
        pstShortTerm->u8RefNumInRps   = 0;
        for (i = 0; i < DPB_REF_NUM_MAX; i++)
        {
            pstShortTerm->s8DeltaPoc[i]       = 0;
            pstShortTerm->u8RefedByCurrPic[i] = 0;
        }
        s8GopEntry++;
    }

    if (pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable || pstSeqParam->stSadInfo.u8SADEnable)
    {
        pstShortTerm                      = &pstRps->stDeflickerTerm;
        pstShortTerm->u8RefIdcNum         = 1;
        pstShortTerm->u8NegNum            = 1;
        pstShortTerm->u8PosNum            = 0;
        pstShortTerm->u8RpsPrediction     = 0;
        pstShortTerm->u8RefNumInRps       = 1;
        pstShortTerm->s8DeltaPoc[0]       = 0;
        pstShortTerm->u8RefedByCurrPic[0] = 1;
    }

    pstRps->s8VaildShortTermNum = s8GopEntry;
    pstRps->s8ExtraShortTermNum = s8ExtraRpsNum;

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencDpbParserShorTermGop(ST_HalDpbRps *pstRps)
{
    ST_HalShortTermGopRefSet *stShortTermGopRefSet = &pstRps->stShortTermGopRefSet;
    ST_HalShortTermEntry     *pstShortTerm;
    int8                      s8GopEntry;
    int8                      s8GopSize = stShortTermGopRefSet->s8GopSize;
    int8                      s8TempDeltaPoc[DPB_GOP_SIZE_MAX][DPB_REF_NUM_MAX];

    if (s8GopSize < 1 || s8GopSize > DPB_GOP_SIZE_MAX)
    {
        return E_CODEC_RET_FAIL;
    }

    CamOsMemset(s8TempDeltaPoc, 0, sizeof(s8TempDeltaPoc));
    for (s8GopEntry = 0; s8GopEntry < s8GopSize; s8GopEntry++)
    {
        pstRps->stShortTerm[s8GopEntry].s8PocInGop = stShortTermGopRefSet->stGopRefEntry[s8GopEntry].s8PocInGop;
    }

    for (s8GopEntry = 0; s8GopEntry < s8GopSize; s8GopEntry++)
    {
        int8 s8RefPoc = stShortTermGopRefSet->stGopRefEntry[s8GopEntry].s8RefPoc[0];

        _HalVencDpbToStRps(s8GopSize, s8GopEntry, s8RefPoc, pstRps->stShortTerm, s8TempDeltaPoc);
        pstRps->stShortTerm[s8GopEntry].u8RefNumOfCurrPic++;
        if (stShortTermGopRefSet->stGopRefEntry[s8GopEntry].s8RefPoc[1] != s8RefPoc)
        {
            s8RefPoc = stShortTermGopRefSet->stGopRefEntry[s8GopEntry].s8RefPoc[1];
            _HalVencDpbToStRps(s8GopSize, s8GopEntry, s8RefPoc, pstRps->stShortTerm, s8TempDeltaPoc);
            pstRps->stShortTerm[s8GopEntry].u8RefNumOfCurrPic++;
        }
    }

    for (s8GopEntry = 0; s8GopEntry < s8GopSize; s8GopEntry++)
    {
        int  s32PartPos;
        int  i;
        int  k;
        int8 s8CurPoc;

        pstShortTerm = &pstRps->stShortTerm[s8GopEntry];
        s8CurPoc     = pstShortTerm->s8PocInGop;
        for (s32PartPos = 0; s32PartPos < pstShortTerm->u8RefNumInRps; s32PartPos++)
        {
            if (s8TempDeltaPoc[s8GopEntry][s32PartPos] > s8CurPoc)
            {
                break;
            }
        }
        for (i = s32PartPos - 1, k = 0; i >= 0; i--, k++)
        {
            pstShortTerm->s8DeltaPoc[k] = s8TempDeltaPoc[s8GopEntry][i] - s8CurPoc;
        }
        for (i = s32PartPos; i < pstShortTerm->u8RefNumInRps; i++)
        {
            pstShortTerm->s8DeltaPoc[i] = s8TempDeltaPoc[s8GopEntry][i] - s8CurPoc;
        }
    }

    return E_CODEC_RET_SUCCESS;
}

static uint8 _HalVencDpbCheckBufStay(ST_HalDpbBufMap *pstBufMap, ST_HalShortTermEntry *pstActiveShortTerm, ST_HalLongTermEntry *pstActivestLongTerm,
                                     uint16 u16Poc, uint16 u16SFframePoc, uint16 u16DeflickerRefPoc)
{
    int    i;
    uint16 u16PocWrapper;
    uint8  u8Stay = 0;

    if (pstActiveShortTerm)
    {
        for (i = 0; i < pstActiveShortTerm->u8RefNumInRps; i++)
        {
            if (u16Poc)
            {
                u16PocWrapper = u16Poc + pstActiveShortTerm->s8DeltaPoc[i];
            }
            else
            {
                u16PocWrapper = u16DeflickerRefPoc;
            }
            if (u16Poc != u16SFframePoc && u16PocWrapper < u16SFframePoc)
            {
                u16PocWrapper = u16SFframePoc;
            }
            if (pstBufMap->u16Poc == u16PocWrapper)
            {
                u8Stay = 1;
            }
        }
    }

    if (pstActivestLongTerm && pstActivestLongTerm->u16LongTermPeriod && pstActivestLongTerm->u16PocOfLongTermRefPic == pstBufMap->u16Poc)
    {
        u8Stay = 1;
    }

    return u8Stay;
}

static E_CODEC_RET _HalVencDpbClearUnRefBuf(ST_HalDpbBufPool *pstDpbBufPool, ST_HalShortTermEntry *pstActiveShortTerm,
                                            ST_HalShortTermEntry *pstNextShortTerm, ST_HalLongTermEntry *pstActivestLongTerm,
                                            uint8 u8LongTermRefUpdate, uint16 u16Poc, uint8 u8RecRefRingEnable, uint16 u16SFframePoc,
                                            uint16 u16DeflickerRefPoc)
{
    int    i;
    int    j;
    uint16 u16PocWrapper;

    for (i = 0; i < pstDpbBufPool->s8VirBufNum; i++)
    {
        if (pstDpbBufPool->stVirBufMap[i].u8IsUsed)
        {
            uint8 u8Stay = _HalVencDpbCheckBufStay(&pstDpbBufPool->stVirBufMap[i], pstActiveShortTerm, pstActivestLongTerm, u16Poc, u16SFframePoc,
                                                   u16DeflickerRefPoc);

            if (!u8Stay)
            {
                pstDpbBufPool->stVirBufMap[i].u8IsUsed = 0;
            }
        }
    }

    for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
    {
        if (pstDpbBufPool->stPhyBufMap[i].u8IsUsed)
        {
            uint8 u8Stay = _HalVencDpbCheckBufStay(&pstDpbBufPool->stPhyBufMap[i], pstActiveShortTerm, pstActivestLongTerm, u16Poc, u16SFframePoc,
                                                   u16DeflickerRefPoc);

            if (!u8Stay)
            {
                pstDpbBufPool->stPhyBufMap[i].u8IsUsed = 0;
            }
        }
    }

    if (u8RecRefRingEnable)
    {
        for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
        {
            if (pstDpbBufPool->stPhyBufMap[i].u8IsUsed)
            {
                uint8 u8Stay = 0;

                if (pstNextShortTerm)
                {
                    for (j = 0; j < pstNextShortTerm->u8RefNumInRps; j++)
                    {
                        u16PocWrapper = u16Poc + 1 + pstNextShortTerm->s8DeltaPoc[j];
                        if (pstDpbBufPool->stPhyBufMap[i].u16Poc == u16PocWrapper)
                        {
                            u8Stay = 1;
                        }
                    }
                }
                if (pstActivestLongTerm && pstActivestLongTerm->u16LongTermPeriod
                    && pstDpbBufPool->stPhyBufMap[i].u16Poc == pstActivestLongTerm->u16PocOfLongTermRefPic && !u8LongTermRefUpdate)
                {
                    u8Stay = 1;
                }
                if (!u8Stay)
                {
                    pstDpbBufPool->stPhyBufMap[i].u8IsUsed = 0;
                }
            }
        }
    }

    return E_CODEC_RET_SUCCESS;
}

static int _HalVencDpbFindRefBuf(ST_HalDpbBufMap *stDpbBufMap, uint16 u16Poc)
{
    int i;

    for (i = 0; i < DPB_BUF_NUM; i++)
    {
        if (stDpbBufMap[i].u16Poc == u16Poc)
        {
            return i;
        }
    }

    VenLogE("[%s %d] not found ref buf\n", __func__, 703);
    return -1;
}

static E_CODEC_RET _HalVencDpbClearBufPool(ST_HalDpbBufPool *pstDpbBufPool)
{
    int i;

    for (i = 0; i < pstDpbBufPool->s8VirBufNum; i++)
    {
        pstDpbBufPool->stVirBufMap[i].u8IsUsed          = 0;
        pstDpbBufPool->stVirBufMap[i].u16RecFullBlkX[0] = DPB_POC_INVALID;
        pstDpbBufPool->stVirBufMap[i].u16RecFullBlkX[1] = DPB_POC_INVALID;
    }

    for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
    {
        pstDpbBufPool->stPhyBufMap[i].u8IsUsed          = 0;
        pstDpbBufPool->stPhyBufMap[i].u16RecFullBlkX[0] = DPB_POC_INVALID;
        pstDpbBufPool->stPhyBufMap[i].u16RecFullBlkX[1] = DPB_POC_INVALID;
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencDpbUpdateBufPool(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalDpbBufPool *pstDpbBufPool = &pstSeqParam->stDpbBufPool;

    if (pstFrameParam->u16Poc == 0)
    {
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u64PhyAddr = pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u64PhyAddr + pstFrameParam->u32RecYsize;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u32Size =
            pstDpbBufPool->u32ReconFbYSize + pstDpbBufPool->u32ReconFbYSizeBuf0 - pstFrameParam->u32RecYsize;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u64PhyAddr = pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u64PhyAddr + pstFrameParam->u32RecUvsize;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u32Size =
            pstDpbBufPool->u32ReconFbUvSize + pstDpbBufPool->u32ReconFbUvSizeBuf0 - pstFrameParam->u32RecUvsize;
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencDpbCheckForceLtrI(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    if (pstFrameParam->u16Poc)
    {
        ST_HalDpbBufPool *pstDpbBufPool = &pstSeqParam->stDpbBufPool;

        if (pstFrameParam->u32RecYsize + (pstSeqParam->stResParam.u16EncWidthAlign + 31) / 32 * 4096 > pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u32Size
            || pstFrameParam->u32RecUvsize + (pstSeqParam->stResParam.u16EncWidthAlign + 63) / 64 * 4096
                   > pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u32Size)
        {
            VenLogW("id %d rec overflow, next frame ref i frame. size(%x %x)\n", pstSeqParam->u8CtxId, pstFrameParam->u32RecYsize,
                    pstFrameParam->u32RecUvsize);
            pstFrameParam->u8NextFrameRefLtr = 1;
        }
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencSetWritAddr(uint64 u64StartAddr, uint64 u64RecPhyStartAddr, uint32 u32RecSize, uint64 *u64DpbWriteStartAddr)
{
    if (u64StartAddr >= u64RecPhyStartAddr + u32RecSize)
    {
        u64StartAddr -= u32RecSize;
    }

    if (u64StartAddr < u64RecPhyStartAddr || u64StartAddr >= u64RecPhyStartAddr + u32RecSize)
    {
        VenLogE("ERROR REC ADDR: %llx, OUT OF RANGE(%llx, %llx)\n", u64StartAddr, u64RecPhyStartAddr, u64RecPhyStartAddr + u32RecSize);
        return E_CODEC_RET_FAIL;
    }

    *u64DpbWriteStartAddr = u64StartAddr;

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencDpbManaOneFrame(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalDpbBufPool      *pstDpbBufPool       = &pstSeqParam->stDpbBufPool;
    ST_HalDpbRps          *pstRps              = &pstSeqParam->stDpbRps;
    ST_HalCurFrameRpsInfo *pstRpsInfo          = &pstFrameParam->stCurFrameRpsInfo;
    ST_HalShortTermEntry  *pstActiveShortTerm  = NULL;
    ST_HalShortTermEntry  *pstNextShortTerm    = NULL;
    ST_HalLongTermEntry   *pstActivestLongTerm = &pstRps->stLongTerm;
    int                    i;
    uint16                 u16Poc            = pstFrameParam->u16Poc;
    uint16                 u16LongTermPeriod = pstActivestLongTerm->u16LongTermPeriod;
    int8                   s8ActiveRefVirIdx = -1;
    int8                   s8ActiveRefPhyIdx = -1;
    int8                   s8ActiveRecVirIdx = -1;
    int8                   s8ActiveRecPhyIdx = -1;
    int8                   s8GopEntry        = -1;
    int8                   s8NextGopEntry    = 0;
    int8                   s8GopSize         = pstRps->stShortTermGopRefSet.s8GopSize;
    uint8                  u8RefLtr          = 0;
    uint8                  u8LongTermRefUpdate = 0;
    uint16                 u16PocWrapper       = 0;
    uint8                  u8RefGolden         = 0;

    if (u16Poc == 0)
    {
        if ((pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable || pstSeqParam->stSadInfo.u8FrmCalcSADEn) && pstFrameParam->u16LastPoc)
        {
            s8ActiveRefPhyIdx  = pstFrameParam->s8LastRecPhyIdx;
            s8ActiveRefVirIdx  = pstFrameParam->s8LastRecVirIdx;
            pstActiveShortTerm = &pstRps->stDeflickerTerm;
            pstNextShortTerm   = &pstRps->stShortTerm[0];
        }
        pstFrameParam->u8NextFrameRefLtr = 0;
        u8LongTermRefUpdate              = u16LongTermPeriod ? 1 : 0;
        pstActivestLongTerm              = NULL;
    }
    else
    {
        u16PocWrapper = u16Poc - 1;
        if (u16LongTermPeriod)
        {
            if (u16Poc % u16LongTermPeriod == 0 || pstFrameParam->u8NextFrameRefLtr)
            {
                pstFrameParam->u8NextFrameRefLtr = 0;
                u8LongTermRefUpdate              = pstActivestLongTerm->u8LongTermRefUpdate;
                u8RefLtr                         = 1;
            }
        }

        if (pstFrameParam->u8SFrame)
        {
            s8ActiveRecPhyIdx   = pstSeqParam->u8RecRefRingEnable ? 0 : -1;
            u8LongTermRefUpdate = u16LongTermPeriod ? 1 : 0;
        }

        s8GopEntry = u16PocWrapper % s8GopSize;
        if (pstRps->s8ExtraShortTermNum && u16PocWrapper <= pstRps->s8ExtraShortTermNum)
        {
            s8GopEntry += s8GopSize;
            pstActiveShortTerm = &pstRps->stShortTerm[s8GopEntry];
            s8NextGopEntry     = s8GopEntry + 1 < pstRps->s8VaildShortTermNum ? s8GopEntry + 1 : 0;
            pstNextShortTerm   = &pstRps->stShortTerm[s8NextGopEntry];
        }
        else
        {
            pstActiveShortTerm = &pstRps->stShortTerm[s8GopEntry];
            s8NextGopEntry     = s8GopEntry + 1 < s8GopSize ? s8GopEntry + 1 : 0;
            pstNextShortTerm   = &pstRps->stShortTerm[s8NextGopEntry];
        }

        if (u8RefLtr)
        {
            u16PocWrapper = pstActivestLongTerm->u16PocOfLongTermRefPic;
            u8RefGolden   = 1;
        }
        else
        {
            uint8 u8RefedIdx = pstActiveShortTerm->u8RefedIdx[0];

            u16PocWrapper = u16Poc + pstActiveShortTerm->s8DeltaPoc[u8RefedIdx];
            if (s8GopEntry > 0)
            {
                u8RefGolden = u16Poc - u16PocWrapper == s8GopEntry + 1;
            }
        }

        if (!pstFrameParam->u8SFrame && u16PocWrapper < pstSeqParam->u16SFramePoc)
        {
            u16PocWrapper = pstSeqParam->u16SFramePoc;
        }

        if (pstDpbBufPool->s8VirBufNum > 0)
        {
            s8ActiveRefVirIdx = _HalVencDpbFindRefBuf(pstDpbBufPool->stVirBufMap, u16PocWrapper);
            if (s8ActiveRefVirIdx == -1)
            {
                return E_CODEC_RET_FAIL;
            }
        }
        if (pstDpbBufPool->s8PhyBufNum > 0)
        {
            s8ActiveRefPhyIdx = _HalVencDpbFindRefBuf(pstDpbBufPool->stPhyBufMap, u16PocWrapper);
            if (s8ActiveRefPhyIdx == -1)
            {
                return E_CODEC_RET_FAIL;
            }
        }

        if (u8RefLtr || (pstSeqParam->eRefLayerMode != E_HAL_GOP_LAYER_NORMAL && u16Poc % s8GopSize == 0))
        {
            pstFrameParam->u8ForceSkip = 0;
        }
    }

    _HalVencDpbClearUnRefBuf(pstDpbBufPool, pstActiveShortTerm, pstNextShortTerm, pstActivestLongTerm, u8LongTermRefUpdate, u16Poc,
                             pstSeqParam->u8RecRefRingEnable, pstSeqParam->u16SFramePoc, pstFrameParam->u16LastPoc);

    for (i = 0; i < pstDpbBufPool->s8VirBufNum; i++)
    {
        if (!pstDpbBufPool->stVirBufMap[i].u8IsUsed)
        {
            s8ActiveRecVirIdx = i;
            break;
        }
    }
    for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
    {
        if (!pstDpbBufPool->stPhyBufMap[i].u8IsUsed)
        {
            s8ActiveRecPhyIdx = i;
            break;
        }
    }

    pstRpsInfo->u16PocOfLongTermRefPic = pstRps->stLongTerm.u16PocOfLongTermRefPic;
    if (u8LongTermRefUpdate)
    {
        pstRps->stLongTerm.u16PocOfLongTermRefPic = u16Poc;
    }

    if (s8ActiveRecVirIdx != -1)
    {
        pstDpbBufPool->stVirBufMap[s8ActiveRecVirIdx].u8IsUsed = 1;
        pstDpbBufPool->stVirBufMap[s8ActiveRecVirIdx].u16Poc   = u16Poc;
    }
    if (s8ActiveRecPhyIdx != -1)
    {
        pstDpbBufPool->stPhyBufMap[s8ActiveRecPhyIdx].u8IsUsed = 1;
        pstDpbBufPool->stPhyBufMap[s8ActiveRecPhyIdx].u16Poc   = u16Poc;
    }

    pstRpsInfo->s8CurRpsIdx         = u8RefLtr ? pstRps->s8VaildShortTermNum - 1 : s8GopEntry;
    pstRpsInfo->s8RecBufIdx         = s8ActiveRecVirIdx;
    pstRpsInfo->s8NextRpsIdx        = s8NextGopEntry;
    pstRpsInfo->s8CurStRpsIdx       = s8GopEntry;
    pstRpsInfo->u8RefLongterm       = u8RefLtr;
    pstRpsInfo->u8LongTermRefUpdate = u8LongTermRefUpdate;
    pstRpsInfo->u8RefGoldenFrm      = u8RefGolden;
    if (u8RefGolden)
    {
        pstRpsInfo->s8GoldenRefBufIdx = s8ActiveRefVirIdx;
    }
    else
    {
        pstRpsInfo->s8LastRefBufIdx = s8ActiveRefVirIdx;
        if (s8GopSize == 1 && !u16LongTermPeriod)
        {
            pstRpsInfo->s8GoldenRefBufIdx = s8ActiveRefVirIdx;
        }
    }

    if (u16Poc == 0)
    {
        pstRpsInfo->u8NalRefIdc = 3;
    }
    else if (pstActiveShortTerm->u8IsRefPic || u8LongTermRefUpdate)
    {
        pstRpsInfo->u8NalRefIdc = pstSeqParam->u8AvcNoReorder == 1 ? 3 : 2;
    }
    else
    {
        pstRpsInfo->u8NalRefIdc = 0;
    }

    if (s8ActiveRefPhyIdx != -1)
    {
        pstFrameParam->pstRefBufMap         = &pstDpbBufPool->stPhyBufMap[s8ActiveRefPhyIdx];
        pstFrameParam->pstSseRefBuf         = &pstSeqParam->stSseBuf[s8ActiveRefPhyIdx];
        pstFrameParam->pstGopFaceFlagRefBuf = &pstSeqParam->stGopFaceFlagBuf[s8ActiveRefPhyIdx];
    }
    else
    {
        pstFrameParam->pstRefBufMap         = NULL;
        pstFrameParam->pstSseRefBuf         = NULL;
        pstFrameParam->pstGopFaceFlagRefBuf = NULL;
    }

    if (pstSeqParam->stSadInfo.u8SADEnable)
    {
        pstFrameParam->pstSadRefBuf           = s8ActiveRefPhyIdx != -1 ? &pstSeqParam->stSadPicBuf[s8ActiveRefPhyIdx] : NULL;
        pstFrameParam->pstSadRecBuf           = s8ActiveRecPhyIdx != -1 ? &pstSeqParam->stSadPicBuf[s8ActiveRecPhyIdx] : NULL;
        pstSeqParam->stSadInfo.u8FrmCalcSADEn = s8ActiveRefPhyIdx != -1;
    }
    else
    {
        pstFrameParam->pstSadRefBuf = NULL;
        pstFrameParam->pstSadRecBuf = NULL;
    }

    if (s8ActiveRecPhyIdx != -1)
    {
        pstFrameParam->pstRecBufMap         = &pstDpbBufPool->stPhyBufMap[s8ActiveRecPhyIdx];
        pstFrameParam->pstSseRecBuf         = &pstSeqParam->stSseBuf[s8ActiveRecPhyIdx];
        pstFrameParam->pstGopFaceFlagRecBuf = &pstSeqParam->stGopFaceFlagBuf[s8ActiveRecPhyIdx];
        if (s8ActiveRefPhyIdx != s8ActiveRecPhyIdx)
        {
            pstFrameParam->pstRecBufMap->u64DpbWriteStartAddr[0] = pstFrameParam->pstRecBufMap->stDpbBuf[0].u64PhyAddr;
            pstFrameParam->pstRecBufMap->u64DpbWriteStartAddr[1] = pstFrameParam->pstRecBufMap->stDpbBuf[1].u64PhyAddr;
            if (pstSeqParam->u8RefIfcEnable)
            {
                pstFrameParam->pstRecBufMap->u64IfcWriteStartAddr[0] = pstFrameParam->pstRecBufMap->stIfcHeaderBuf[0].u64PhyAddr;
                pstFrameParam->pstRecBufMap->u64IfcWriteStartAddr[1] = pstFrameParam->pstRecBufMap->stIfcHeaderBuf[1].u64PhyAddr;
            }
            else
            {
                pstFrameParam->pstRecBufMap->u64IfcWriteStartAddr[0] = 0;
                pstFrameParam->pstRecBufMap->u64IfcWriteStartAddr[1] = 0;
            }
            pstFrameParam->pstRecBufMap->u64SadWriteStartAddr = pstFrameParam->pstSadRecBuf ? pstFrameParam->pstSadRecBuf->u64PhyAddr : 0;
        }
    }
    else
    {
        pstFrameParam->pstRecBufMap         = NULL;
        pstFrameParam->pstSseRecBuf         = NULL;
        pstFrameParam->pstGopFaceFlagRecBuf = NULL;
    }

    if (pstSeqParam->u8TmvpEnable)
    {
        pstFrameParam->pstTmvpRefBuf = s8ActiveRefPhyIdx != -1 && u16Poc ? &pstSeqParam->stTmvpBuf[s8ActiveRefPhyIdx] : NULL;
        pstFrameParam->pstTmvpRecBuf = s8ActiveRecPhyIdx != -1 ? &pstSeqParam->stTmvpBuf[s8ActiveRecPhyIdx] : NULL;
    }

    pstFrameParam->s8LastRecVirIdx = s8ActiveRecVirIdx;
    pstFrameParam->s8LastRecPhyIdx = s8ActiveRecPhyIdx;

    _HalVencCalculateRefRelationship(pstSeqParam, pstFrameParam, u16PocWrapper);
    _HalVencCalculateRefType(pstSeqParam, pstFrameParam);

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencDpbUpdateFrame(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalCurFrameRpsInfo *pstRpsInfo    = &pstFrameParam->stCurFrameRpsInfo;
    ST_HalDpbBufPool      *pstDpbBufPool = &pstSeqParam->stDpbBufPool;
    int8                   s8CurWBufIdx  = pstRpsInfo->s8RecBufIdx;
    int8                   s8GopSize     = pstSeqParam->stDpbRps.stShortTermGopRefSet.s8GopSize;
    int                    i;

    if (pstFrameParam->u16Poc == 0 || pstFrameParam->u8SFrame == 1 || pstRpsInfo->u8LongTermRefUpdate
        || (s8GopSize > 1 && pstRpsInfo->s8CurStRpsIdx == s8GopSize - 1))
    {
        pstRpsInfo->s8GoldenRefBufIdx = s8CurWBufIdx;
    }
    pstRpsInfo->s8LastRefBufIdx = s8CurWBufIdx;

    if (s8CurWBufIdx >= 0)
    {
        pstDpbBufPool->stVirBufMap[s8CurWBufIdx].u8OrderHint = pstFrameParam->u16Poc;
    }

    if (pstFrameParam->u8SFrame == 1)
    {
        for (i = 0; i < pstDpbBufPool->s8VirBufNum; i++)
        {
            if (pstDpbBufPool->stVirBufMap[i].u16Poc != pstSeqParam->u16SFramePoc)
            {
                pstDpbBufPool->stVirBufMap[i].u16Poc                  = 0;
                pstDpbBufPool->stVirBufMap[i].u8IsUsed                = 0;
                pstDpbBufPool->stVirBufMap[i].u64DpbWriteStartAddr[0] = 0;
                pstDpbBufPool->stVirBufMap[i].u64DpbWriteStartAddr[1] = 0;
                pstDpbBufPool->stVirBufMap[i].u64DpbReadStartAddr[0]  = 0;
                pstDpbBufPool->stVirBufMap[i].u64DpbReadStartAddr[1]  = 0;
                pstDpbBufPool->stVirBufMap[i].u64IfcWriteStartAddr[0] = 0;
                pstDpbBufPool->stVirBufMap[i].u64IfcWriteStartAddr[1] = 0;
                pstDpbBufPool->stVirBufMap[i].u64IfcReadStartAddr[0]  = 0;
                pstDpbBufPool->stVirBufMap[i].u64IfcReadStartAddr[1]  = 0;
            }
        }
        for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
        {
            if (pstDpbBufPool->stPhyBufMap[i].u16Poc != pstSeqParam->u16SFramePoc)
            {
                pstDpbBufPool->stPhyBufMap[i].u16Poc                  = 0;
                pstDpbBufPool->stPhyBufMap[i].u8IsUsed                = 0;
                pstDpbBufPool->stPhyBufMap[i].u64DpbWriteStartAddr[0] = 0;
                pstDpbBufPool->stPhyBufMap[i].u64DpbWriteStartAddr[1] = 0;
                pstDpbBufPool->stPhyBufMap[i].u64DpbReadStartAddr[0]  = 0;
                pstDpbBufPool->stPhyBufMap[i].u64DpbReadStartAddr[1]  = 0;
                pstDpbBufPool->stPhyBufMap[i].u64IfcWriteStartAddr[0] = 0;
                pstDpbBufPool->stPhyBufMap[i].u64IfcWriteStartAddr[1] = 0;
                pstDpbBufPool->stPhyBufMap[i].u64IfcReadStartAddr[0]  = 0;
                pstDpbBufPool->stPhyBufMap[i].u64IfcReadStartAddr[1]  = 0;
            }
        }
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencDpbDoneFrame(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalCurFrameDoneInfo *pstFrmDoneInfo)
{
    ST_HalDpbBufMap *pstRecBufMap = pstFrameParam->pstRecBufMap;
    uint64           u64StartAddr;

    if (pstRecBufMap)
    {
        uint64 u64RecPhyStartAddr = pstRecBufMap->stDpbBuf[0].u64PhyAddr;
        uint32 u32RecSize         = pstRecBufMap->stDpbBuf[0].u32Size;

        if (pstSeqParam->stDpbBufPool.u8LtrISaveBuf && _HalVencDpbCheckForceLtrI(pstSeqParam, pstFrameParam) != E_CODEC_RET_SUCCESS)
        {
            return E_CODEC_RET_FAIL;
        }

        pstRecBufMap->u64DpbReadStartAddr[0] = pstRecBufMap->u64DpbWriteStartAddr[0];
        pstRecBufMap->u64DpbReadStartAddr[1] = pstRecBufMap->u64DpbWriteStartAddr[1];

        u64StartAddr = DPB_ALIGN(DPB_NEXT_ADDR(pstFrmDoneInfo->u32DpbLastAddr[0]), 16);
        if (_HalVencSetWritAddr(u64StartAddr, u64RecPhyStartAddr, u32RecSize, &pstRecBufMap->u64DpbWriteStartAddr[0]) != E_CODEC_RET_SUCCESS)
        {
            return E_CODEC_RET_FAIL;
        }

        u64StartAddr = DPB_ALIGN(DPB_NEXT_ADDR(pstFrmDoneInfo->u32DpbLastAddr[1]), 32);
        if (_HalVencSetWritAddr(u64StartAddr, pstRecBufMap->stDpbBuf[1].u64PhyAddr, pstRecBufMap->stDpbBuf[1].u32Size,
                                &pstRecBufMap->u64DpbWriteStartAddr[1])
            != E_CODEC_RET_SUCCESS)
        {
            return E_CODEC_RET_FAIL;
        }

        if (pstSeqParam->u8RefIfcEnable)
        {
            pstRecBufMap->u64IfcReadStartAddr[0] = pstRecBufMap->u64IfcWriteStartAddr[0];
            pstRecBufMap->u64IfcReadStartAddr[1] = pstRecBufMap->u64IfcWriteStartAddr[1];

            u64StartAddr = DPB_NEXT_ADDR(pstFrmDoneInfo->u32IfcLastAddr[0]);
            if (_HalVencSetWritAddr(u64StartAddr, pstRecBufMap->stIfcHeaderBuf[0].u64PhyAddr, pstRecBufMap->stIfcHeaderBuf[0].u32Size,
                                    &pstRecBufMap->u64IfcWriteStartAddr[0])
                != E_CODEC_RET_SUCCESS)
            {
                return E_CODEC_RET_FAIL;
            }

            u64StartAddr = DPB_NEXT_ADDR(pstFrmDoneInfo->u32IfcLastAddr[1]);
            if (_HalVencSetWritAddr(u64StartAddr, pstRecBufMap->stIfcHeaderBuf[1].u64PhyAddr, pstRecBufMap->stIfcHeaderBuf[1].u32Size,
                                    &pstRecBufMap->u64IfcWriteStartAddr[1])
                != E_CODEC_RET_SUCCESS)
            {
                return E_CODEC_RET_FAIL;
            }
        }

        if (pstSeqParam->stDpbBufPool.u8LtrISaveBuf)
        {
            _HalVencDpbUpdateBufPool(pstSeqParam, pstFrameParam);
        }

        if (pstFrameParam->pstSadRecBuf)
        {
            pstRecBufMap->u64SadReadStartAddr = pstRecBufMap->u64SadWriteStartAddr;

            u64StartAddr = DPB_ALIGN(DPB_NEXT_ADDR(pstFrmDoneInfo->u32SadLastAddr), 256);
            if (_HalVencSetWritAddr(u64StartAddr, pstFrameParam->pstSadRecBuf->u64PhyAddr, pstFrameParam->pstSadRecBuf->u32Size,
                                    &pstRecBufMap->u64SadWriteStartAddr)
                != E_CODEC_RET_SUCCESS)
            {
                return E_CODEC_RET_FAIL;
            }
        }
    }

    pstFrameParam->u16LastPoc = pstFrameParam->u16Poc;

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencDpbInit(ST_HalSeqParam *pstSeqParam)
{
    ST_HalDpbBufPool *pstDpbBufPool = &pstSeqParam->stDpbBufPool;
    ST_HalDpbRps     *pstRps        = &pstSeqParam->stDpbRps;

    if (_HalVencDpbParserShorTermGop(pstRps) != E_CODEC_RET_SUCCESS || _HalVencDpbGenShortTermRps(pstSeqParam, pstRps) != E_CODEC_RET_SUCCESS)
    {
        return E_CODEC_RET_FAIL;
    }
    _HalVencDpbClearBufPool(pstDpbBufPool);

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencDpbDeinit(ST_HalSeqParam *pstSeqParam)
{
    ST_HalDpbBufPool *pstDpbBufPool = &pstSeqParam->stDpbBufPool;
    ST_HalDpbRps     *pstRps        = &pstSeqParam->stDpbRps;

    CamOsMemset(pstDpbBufPool, 0, sizeof(ST_HalDpbBufPool));
    pstRps->s8VaildShortTermNum = 0;
    pstRps->s8ExtraShortTermNum = 0;
    CamOsMemset(pstRps->stShortTerm, 0, sizeof(pstRps->stShortTerm));
    pstRps->stLongTerm.u16PocOfLongTermRefPic = 0;

    return E_CODEC_RET_SUCCESS;
}
