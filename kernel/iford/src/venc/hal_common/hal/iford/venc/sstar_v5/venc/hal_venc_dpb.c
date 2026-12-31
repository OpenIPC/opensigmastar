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
            return E_CODEC_RET_SUCCESS;
    }
    for (j = *pu8RefNumInRps - 1; j >= i; j--)
        ps8TempDeltaPoc[j + 1] = ps8TempDeltaPoc[j];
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
            _HalVencDpbTo2ndStRps(s8RefPocWrap, &pstShortTerm[s8GopIdx].u8RefNumInRps, s8TempDeltaPoc[s8GopIdx]);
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
                pstTempShortTerm->u8RpsPrediction = 0;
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
                pstShortTerm->u8NegNum++;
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
                pstShortTerm->u8RpsPrediction = 0;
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

static E_CODEC_RET _HalVencDpbClearUnRefBuf(ST_HalDpbBufPool *pstDpbBufPool, ST_HalShortTermEntry *pstActiveShortTerm, ST_HalShortTermEntry *pstNextShortTerm, ST_HalLongTermEntry *pstActivestLongTerm, uint8 u8LongTermRefUpdate, uint16 u16Poc, uint8 u8RecRefRingEnable, uint16 u16SFframePoc, uint16 u16DeflickerRefPoc)
{
    int    i;
    int    j;
    uint16 u16PocWrapper;

    for (i = 0; i < pstDpbBufPool->s8VirBufNum; i++)
    {
        if (pstDpbBufPool->stVirBufMap[i].u8IsUsed)
        {
            uint8 u8Stay = _HalVencDpbCheckBufStay(&pstDpbBufPool->stVirBufMap[i], pstActiveShortTerm, pstActivestLongTerm, u16Poc, u16SFframePoc, u16DeflickerRefPoc);
            if (!u8Stay)
                pstDpbBufPool->stVirBufMap[i].u8IsUsed = 0;
        }
    }
    for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
    {
        if (pstDpbBufPool->stPhyBufMap[i].u8IsUsed)
        {
            uint8 u8Stay = _HalVencDpbCheckBufStay(&pstDpbBufPool->stPhyBufMap[i], pstActiveShortTerm, pstActivestLongTerm, u16Poc, u16SFframePoc, u16DeflickerRefPoc);
            if (!u8Stay)
                pstDpbBufPool->stPhyBufMap[i].u8IsUsed = 0;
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
                            u8Stay = 1;
                    }
                }
                if (pstActivestLongTerm && pstActivestLongTerm->u16LongTermPeriod && pstDpbBufPool->stPhyBufMap[i].u16Poc == pstActivestLongTerm->u16PocOfLongTermRefPic && !u8LongTermRefUpdate)
                    u8Stay = 1;
                if (!u8Stay)
                    pstDpbBufPool->stPhyBufMap[i].u8IsUsed = 0;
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
    s64 v2;
    u32 uVar1;
    u32 pad0;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    unsigned char bVar5;

    uVar4 = (u32)(u64StartAddr >> 0x20);
    uVar1 = (u32)u64StartAddr;
    pad0 = (u32)(u64RecPhyStartAddr >> 0x20);
    v2 = u64RecPhyStartAddr + u32RecSize;
    uVar2 = (u32)((u64)v2 >> 0x20);
    bVar5 = uVar2 <= uVar4;
    if (uVar4 == uVar2)
        bVar5 = (u32)v2 <= uVar1;
    if (bVar5)
    {
        uVar3 = uVar1 - u32RecSize;
        uVar4 = uVar4 - (uVar1 < u32RecSize);
        bVar5 = pad0 <= uVar4;
        if (uVar4 == pad0)
            bVar5 = (u32)u64RecPhyStartAddr <= uVar3;
        u64StartAddr = (((u64)(u32)(uVar4) << 32) | (u32)(uVar3));
        if (bVar5)
        {
            bVar5 = uVar2 <= uVar4;
            if (uVar4 == uVar2)
                bVar5 = (u32)v2 <= uVar3;
            u64StartAddr = (((u64)(u32)(uVar4) << 32) | (u32)(uVar3));
            if (!bVar5)
                goto LAB_600211d4;
        }
    }
    else
    {
        bVar5 = pad0 <= uVar4;
        if (uVar4 == pad0)
            bVar5 = (u32)u64RecPhyStartAddr <= uVar1;
        if (bVar5)
        {
        LAB_600211d4:
            *u64DpbWriteStartAddr = u64StartAddr;
            return E_CODEC_RET_SUCCESS;
        }
    }
    VenLogE("ERROR REC ADDR: %lld, OUT OF RANGE(%lld, %lld)\n", u64StartAddr, u64RecPhyStartAddr, v2);
    return E_CODEC_RET_FAIL;
}

E_CODEC_RET HalVencDpbManaOneFrame(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    u16 u16Poc;
    unsigned char bVar1;
    unsigned char bVar2;
    ST_HalDpbBufMap *pSVar3;
    int iVar4;
    ST_HalShortTermEntry *pstNextShortTerm;
    s8 cVar5;
    uint8 uVar6;
    ST_HalDpbBufPool *pstDpbBufPool;
    u32 b;
    int b_00;
    int iVar7;
    u32 uVar8;
    u32 uVar9;
    ST_VencBuf *pSVar10;
    u32 a;
    u32 uVar11;
    int iVar12;
    int iVar13;
    int iVar14;
    s8 cVar15;
    ST_HalDpbRps *pSVar16;
    u64 uVar17;
    u32 local_50;
    ST_HalShortTermEntry *local_48;
    int local_44;
    ST_HalLongTermEntry *local_2c;

    pSVar16 = &pstSeqParam->stDpbRps;
    pstDpbBufPool = &pstSeqParam->stDpbBufPool;
    local_2c = &pstSeqParam->stDpbRps.stLongTerm;
    b = (u32)pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod;
    u16Poc = pstFrameParam->u16Poc;
    a = (u32)u16Poc;
    cVar15 = pstSeqParam->stDpbRps.stShortTermGopRefSet.s8GopSize;
    b_00 = (int)cVar15;
    local_50 = b;
    if (a == 0)
    {
        if ((pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable == 0) || (pstFrameParam->u16LastPoc == 0))
        {
            iVar13 = -1;
            cVar15 = -1;
            pstNextShortTerm = NULL;
            local_48 = NULL;
        }
        else
        {
            local_48 = &pstSeqParam->stDpbRps.stDeflickerTerm;
            pstNextShortTerm = pstSeqParam->stDpbRps.stShortTerm;
            iVar13 = (int)pstFrameParam->stHalHwDeflickerParam.s8LastRecPhyIdx;
            cVar15 = pstFrameParam->stHalHwDeflickerParam.s8LastRecVirIdx;
        }
        iVar14 = -1;
        iVar12 = -1;
        uVar11 = 0;
        pstFrameParam->u8NextFrameRefLtr = 0;
        bVar2 = 0;
        if (b != 0)
            local_50 = 1;
        bVar1 = 0;
        *(u8 *)((char *)&local_44 + 0) = 0;
        local_2c = NULL;
    }
    else
    {
        uVar11 = ((int)(short)u16Poc - 1U) & 0xffff;
        if (b == 0)
        {
            bVar1 = 0;
        }
        else
        {
            uVar17 = (((u64)((u32)(a) % (u32)(b)) << 32) | ((u32)(a) / (u32)(b)));
            if (((short)(uVar17 >> 0x20) == 0) || (pstFrameParam->u8NextFrameRefLtr != 0))
            {
                pstFrameParam->u8NextFrameRefLtr = 0;
                local_50 = (u32)pstSeqParam->stDpbRps.stLongTerm.u8LongTermRefUpdate;
                bVar1 = 1;
            }
            else
            {
                bVar1 = 0;
                local_50 = 0;
            }
        }
        uVar6 = pstFrameParam->u8SFrame;
        if (uVar6 == 0)
        {
            iVar12 = -1;
        }
        else
        {
            iVar12 = -(u32)(pstSeqParam->u8RecRefRingEnable == 0);
            local_50 = b;
            if (b != 0)
                local_50 = 1;
        }
        iVar4 = (int)pstSeqParam->stDpbRps.s8ExtraShortTermNum;
        uVar17 = (((u64)(u32)((int)(uVar11) % (int)(b_00)) << 32) | (u32)((int)(uVar11) / (int)(b_00)));
        iVar13 = (int)(uVar17 >> 0x20);
        cVar5 = (s8)(uVar17 >> 0x20);
        iVar14 = (int)cVar5;
        if ((iVar4 == 0) || (iVar4 < (int)uVar11))
        {
            local_48 = pSVar16->stShortTerm + iVar13;
            if (iVar13 + 1 < b_00)
            {
                local_44 = (int)(s8)(cVar5 + 1);
            }
            else
                local_44 = 0;
            pstNextShortTerm = pSVar16->stShortTerm + local_44;
        }
        else
        {
            cVar5 = cVar5 + cVar15;
            iVar14 = (int)cVar5;
            local_48 = pSVar16->stShortTerm + (short)cVar5;
            if (iVar14 + 1 < (int)pSVar16->s8VaildShortTermNum)
            {
                local_44 = (int)(s8)(iVar14 + 1);
            }
            else
                local_44 = 0;
            pstNextShortTerm = pSVar16->stShortTerm + (short)local_44;
        }
        bVar2 = bVar1;
        if (bVar1)
        {
            uVar11 = (u32)pstSeqParam->stDpbRps.stLongTerm.u16PocOfLongTermRefPic;
        }
        else
        {
            uVar11 = ((int)(short)u16Poc + (int)local_48->s8DeltaPoc[local_48->u8RefedIdx[0]]) & 0xffff;
            if (0 < iVar14)
                bVar2 = a - uVar11 == iVar14 + 1;
        }
        if ((uVar6 == 0) && (uVar11 < pstSeqParam->u16SFramePoc))
            uVar11 = (u32)pstSeqParam->u16SFramePoc;
        if (pstSeqParam->stDpbBufPool.s8VirBufNum < 1)
        {
            cVar15 = -1;
        }
        else
        {
            iVar13 = _HalVencDpbFindRefBuf(pstSeqParam->stDpbBufPool.stVirBufMap,(uint16)uVar11);
            cVar15 = (s8)iVar13;
            if (cVar15 == -1)
                return E_CODEC_RET_FAIL;
        }
        if (pstSeqParam->stDpbBufPool.s8PhyBufNum < 1)
        {
            iVar13 = -1;
        }
        else
        {
            iVar13 = _HalVencDpbFindRefBuf(pstSeqParam->stDpbBufPool.stPhyBufMap,(uint16)uVar11);
            iVar13 = (int)(s8)iVar13;
            if (iVar13 == -1)
                return E_CODEC_RET_FAIL;
        }
        if ((bVar1) || ((pstSeqParam->eRefLayerMode != E_HAL_GOP_LAYER_NORMAL && (uVar17 = (((u64)(u32)((int)(a) % (int)(b_00)) << 32) | (u32)((int)(a) / (int)(b_00))), (int)(uVar17 >> 0x20) == 0))))
            pstFrameParam->u8ForceSkip = 0;
    }
    _HalVencDpbClearUnRefBuf(pstDpbBufPool,local_48,pstNextShortTerm,local_2c,(uint8)local_50,u16Poc, pstSeqParam->u8RecRefRingEnable,pstSeqParam->u16SFramePoc,pstFrameParam->u16LastPoc);
    for (iVar4 = 0; iVar4 < pstSeqParam->stDpbBufPool.s8VirBufNum; iVar4 = iVar4 + 1)
    {
        if (pstSeqParam->stDpbBufPool.stVirBufMap[iVar4].u8IsUsed == 0)
        {
            iVar4 = (int)(s8)iVar4;
            goto LAB_60021ab2;
        }
    }
    iVar4 = -1;
LAB_60021ab2:
    iVar7 = 0;
    do
    {
        if (pstSeqParam->stDpbBufPool.s8PhyBufNum <= iVar7)
        {
        LAB_60021ad6:
            pstFrameParam->stCurFrameRpsInfo.u16PocOfLongTermRefPic = pstSeqParam->stDpbRps.stLongTerm.u16PocOfLongTermRefPic;
            if (local_50 != 0)
                pstSeqParam->stDpbRps.stLongTerm.u16PocOfLongTermRefPic = u16Poc;
            if (iVar4 != -1)
            {
                pstSeqParam->stDpbBufPool.stVirBufMap[iVar4].u8IsUsed = 1;
                *(u16 *)((int)(&pstSeqParam->stScalingListInfo + 1) + iVar4 * 0xb8 + 0x62) = u16Poc;
            }
            if (iVar12 != -1)
            {
                pstSeqParam->stDpbBufPool.stPhyBufMap[iVar12].u8IsUsed = 1;
                pstSeqParam->stDpbBufPool.stPhyBufMap[iVar12].u16Poc = u16Poc;
            }
            cVar5 = (s8)iVar14;
            if (bVar1)
                cVar5 = pstSeqParam->stDpbRps.s8VaildShortTermNum + -1;
            pstFrameParam->stCurFrameRpsInfo.s8CurRpsIdx = cVar5;
            pstFrameParam->stCurFrameRpsInfo.s8CurStRpsIdx = (s8)iVar14;
            pstFrameParam->stCurFrameRpsInfo.s8RecBufIdx = (int8)iVar4;
            pstFrameParam->stCurFrameRpsInfo.s8NextRpsIdx = (int8)local_44;
            pstFrameParam->stCurFrameRpsInfo.u8RefLongterm = bVar1;
            pstFrameParam->stCurFrameRpsInfo.u8LongTermRefUpdate = (uint8)local_50;
            pstFrameParam->stCurFrameRpsInfo.u8RefGoldenFrm = bVar2;
            if ((bVar2) || ((pstFrameParam->stCurFrameRpsInfo.s8LastRefBufIdx = cVar15, b_00 == 1 && (b == 0))))
                pstFrameParam->stCurFrameRpsInfo.s8GoldenRefBufIdx = cVar15;
            if (a == 0)
            {
                uVar6 = 3;
            }
            else
            {
                uVar6 = 0;
                if (local_48->u8IsRefPic != 0 || local_50 != 0)
                    uVar6 = 2;
            }
            pstFrameParam->stCurFrameRpsInfo.u8NalRefIdc = uVar6;
            if (iVar13 == -1)
            {
                pSVar10 = NULL;
                pstFrameParam->pstRefBufMap = NULL;
                pstFrameParam->pstSseRefBuf = NULL;
            }
            else
            {
                pstFrameParam->pstRefBufMap = pstDpbBufPool->stPhyBufMap + iVar13;
                pSVar10 = pstSeqParam->stGopFaceFlagBuf + iVar13;
                pstFrameParam->pstSseRefBuf = pstSeqParam->stSseBuf + iVar13;
            }
            pstFrameParam->pstGopFaceFlagRefBuf = pSVar10;
            if (iVar12 == -1)
            {
                pstFrameParam->pstRecBufMap = NULL;
                pstFrameParam->pstSseRecBuf = NULL;
                pstFrameParam->pstGopFaceFlagRecBuf = NULL;
            }
            else
            {
                pstFrameParam->pstRecBufMap = pstDpbBufPool->stPhyBufMap + iVar12;
                pstFrameParam->pstSseRecBuf = pstSeqParam->stSseBuf + iVar12;
                pstFrameParam->pstGopFaceFlagRecBuf = pstSeqParam->stGopFaceFlagBuf + iVar12;
                if (iVar13 != iVar12)
                {
                    uVar8 = *(u32 *) ((int)&pstSeqParam->stDpbBufPool.stPhyBufMap[iVar12].stDpbBuf[0].u64PhyAddr + 4 );
                    *(int *)pstSeqParam->stDpbBufPool.stPhyBufMap[iVar12].u64DpbWriteStartAddr = (int)pstSeqParam->stDpbBufPool.stPhyBufMap[iVar12].stDpbBuf[0].u64PhyAddr;
                    *(u32 *) ((int)pstSeqParam->stDpbBufPool.stPhyBufMap[iVar12].u64DpbWriteStartAddr + 4) = uVar8;
                    pSVar3 = pstFrameParam->pstRecBufMap;
                    uVar8 = *(u32 *)((int)&pSVar3->stDpbBuf[1].u64PhyAddr + 4);
                    *(int *)(pSVar3->u64DpbWriteStartAddr + 1) = (int)pSVar3->stDpbBuf[1].u64PhyAddr;
                    *(u32 *)((int)pSVar3->u64DpbWriteStartAddr + 0xc) = uVar8;
                    pSVar3 = pstFrameParam->pstRecBufMap;
                    if (pstSeqParam->u8RefIfcEnable == 0)
                    {
                        uVar8 = 0;
                        uVar9 = 0;
                        *(u32 *)pSVar3->u64IfcWriteStartAddr = 0;
                        *(u32 *)((int)pSVar3->u64IfcWriteStartAddr + 4) = 0;
                        pSVar3 = pstFrameParam->pstRecBufMap;
                    }
                    else
                    {
                        uVar8 = *(u32 *)((int)&pSVar3->stIfcHeaderBuf[0].u64PhyAddr + 4);
                        *(int *)pSVar3->u64IfcWriteStartAddr = (int)pSVar3->stIfcHeaderBuf[0].u64PhyAddr;
                        *(u32 *)((int)pSVar3->u64IfcWriteStartAddr + 4) = uVar8;
                        pSVar3 = pstFrameParam->pstRecBufMap;
                        uVar8 = (u32)pSVar3->stIfcHeaderBuf[1].u64PhyAddr;
                        uVar9 = *(u32 *)((int)&pSVar3->stIfcHeaderBuf[1].u64PhyAddr + 4);
                    }
                    *(u32 *)(pSVar3->u64IfcWriteStartAddr + 1) = uVar8;
                    *(u32 *)((int)pSVar3->u64IfcWriteStartAddr + 0xc) = uVar9;
                }
            }
            if ((pstSeqParam->u8TmvpEnable != 0) || (pstSeqParam->stVenDefloatParam.enDefloatMode != E_DEFLOAT_MODE_CLOSE))
            {
                if (iVar13 == -1)
                {
                    pSVar10 = NULL;
                }
                else
                {
                    pSVar10 = NULL;
                    if (a != 0)
                        pSVar10 = pstSeqParam->stTmvpBuf + iVar13;
                }
                pstFrameParam->pstTmvpRefBuf = pSVar10;
                if (iVar12 == -1)
                {
                    pSVar10 = NULL;
                }
                else
                    pSVar10 = pstSeqParam->stTmvpBuf + iVar12;
                pstFrameParam->pstTmvpRecBuf = pSVar10;
            }
            if (pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable != 0)
            {
                pstFrameParam->stHalHwDeflickerParam.s8LastRecPhyIdx = (int8)iVar12;
                pstFrameParam->stHalHwDeflickerParam.s8LastRecVirIdx = (int8)iVar4;
            }
            _HalVencCalculateRefRelationship(pstSeqParam,pstFrameParam,uVar11);
            _HalVencCalculateRefType(pstSeqParam,pstFrameParam);
            return E_CODEC_RET_SUCCESS;
        }
        if (pstSeqParam->stDpbBufPool.stPhyBufMap[iVar7].u8IsUsed == 0)
        {
            iVar12 = (int)(s8)iVar7;
            goto LAB_60021ad6;
        }
        iVar7 = iVar7 + 1;
    } while ( 1 );
}

E_CODEC_RET HalVencDpbUpdateFrame(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    uint16 uVar1;
    s8 cVar2;
    int iVar3;
    ST_HalDpbBufMap *pSVar4;

    uVar1 = pstFrameParam->u16Poc;
    cVar2 = pstFrameParam->stCurFrameRpsInfo.s8RecBufIdx;
    if ((((uVar1 == 0) || (pstFrameParam->u8SFrame == 1)) || (pstFrameParam->stCurFrameRpsInfo.u8LongTermRefUpdate != 0)) || ((iVar3 = (int)pstSeqParam->stDpbRps.stShortTermGopRefSet.s8GopSize, 1 < iVar3 && (iVar3 + -1 == (int)pstFrameParam->stCurFrameRpsInfo.s8CurStRpsIdx))))
        pstFrameParam->stCurFrameRpsInfo.s8GoldenRefBufIdx = cVar2;
    pstFrameParam->stCurFrameRpsInfo.s8LastRefBufIdx = cVar2;
    if (-1 < cVar2)
        pstSeqParam->stDpbBufPool.stVirBufMap[cVar2].u8OrderHint = (uint8)uVar1;
    if (pstFrameParam->u8SFrame == 1)
    {
        cVar2 = pstSeqParam->stDpbBufPool.s8VirBufNum;
        pSVar4 = pstSeqParam->stDpbBufPool.stVirBufMap;
        for (iVar3 = 0; iVar3 < cVar2; iVar3 = iVar3 + 1)
        {
            if (pSVar4->u16Poc != pstSeqParam->u16SFramePoc)
            {
                pSVar4->u16Poc = 0;
                pSVar4->u8IsUsed = 0;
                *(u32 *)pSVar4->u64DpbWriteStartAddr = 0;
                *(u32 *)((int)pSVar4->u64DpbWriteStartAddr + 4) = 0;
                *(u32 *)(pSVar4->u64DpbWriteStartAddr + 1) = 0;
                *(u32 *)((int)pSVar4->u64DpbWriteStartAddr + 0xc) = 0;
                *(u32 *)pSVar4->u64DpbReadStartAddr = 0;
                *(u32 *)((int)pSVar4->u64DpbReadStartAddr + 4) = 0;
                *(u32 *)(pSVar4->u64DpbReadStartAddr + 1) = 0;
                *(u32 *)((int)pSVar4->u64DpbReadStartAddr + 0xc) = 0;
                *(u32 *)pSVar4->u64IfcWriteStartAddr = 0;
                *(u32 *)((int)pSVar4->u64IfcWriteStartAddr + 4) = 0;
                *(u32 *)(pSVar4->u64IfcWriteStartAddr + 1) = 0;
                *(u32 *)((int)pSVar4->u64IfcWriteStartAddr + 0xc) = 0;
                *(u32 *)pSVar4->u64IfcReadStartAddr = 0;
                *(u32 *)((int)pSVar4->u64IfcReadStartAddr + 4) = 0;
                *(u32 *)(pSVar4->u64IfcReadStartAddr + 1) = 0;
                *(u32 *)((int)pSVar4->u64IfcReadStartAddr + 0xc) = 0;
            }
            pSVar4 = pSVar4 + 1;
        }
        cVar2 = pstSeqParam->stDpbBufPool.s8PhyBufNum;
        pSVar4 = pstSeqParam->stDpbBufPool.stPhyBufMap;
        for (iVar3 = 0; iVar3 < cVar2; iVar3 = iVar3 + 1)
        {
            if (pSVar4->u16Poc != pstSeqParam->u16SFramePoc)
            {
                pSVar4->u16Poc = 0;
                pSVar4->u8IsUsed = 0;
                *(u32 *)pSVar4->u64DpbWriteStartAddr = 0;
                *(u32 *)((int)pSVar4->u64DpbWriteStartAddr + 4) = 0;
                *(u32 *)(pSVar4->u64DpbWriteStartAddr + 1) = 0;
                *(u32 *)((int)pSVar4->u64DpbWriteStartAddr + 0xc) = 0;
                *(u32 *)pSVar4->u64DpbReadStartAddr = 0;
                *(u32 *)((int)pSVar4->u64DpbReadStartAddr + 4) = 0;
                *(u32 *)(pSVar4->u64DpbReadStartAddr + 1) = 0;
                *(u32 *)((int)pSVar4->u64DpbReadStartAddr + 0xc) = 0;
                *(u32 *)pSVar4->u64IfcWriteStartAddr = 0;
                *(u32 *)((int)pSVar4->u64IfcWriteStartAddr + 4) = 0;
                *(u32 *)(pSVar4->u64IfcWriteStartAddr + 1) = 0;
                *(u32 *)((int)pSVar4->u64IfcWriteStartAddr + 0xc) = 0;
                *(u32 *)pSVar4->u64IfcReadStartAddr = 0;
                *(u32 *)((int)pSVar4->u64IfcReadStartAddr + 4) = 0;
                *(u32 *)(pSVar4->u64IfcReadStartAddr + 1) = 0;
                *(u32 *)((int)pSVar4->u64IfcReadStartAddr + 0xc) = 0;
            }
            pSVar4 = pSVar4 + 1;
        }
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencDpbDoneFrame(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalCurFrameDoneInfo *pstFrmDoneInfo)
{
    uint64 u64RecPhyStartAddr;
    uint64 uVar1;
    u32 uVar2;
    E_CODEC_RET EVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    ST_HalDpbBufMap *pSVar7;
    uint32 u32RecSize;

    pSVar7 = pstFrameParam->pstRecBufMap;
    if (pSVar7 == NULL)
    {
    LAB_60021e46:
        EVar3 = E_CODEC_RET_SUCCESS;
        pstFrameParam->u16LastPoc = pstFrameParam->u16Poc;
    }
    else
    {
        u64RecPhyStartAddr = pSVar7->stDpbBuf[0].u64PhyAddr;
        u32RecSize = pSVar7->stDpbBuf[0].u32Size;
        if ((pstSeqParam->stDpbBufPool.u8LtrISaveBuf == 0) || (EVar3 = _HalVencDpbCheckForceLtrI(pstSeqParam,pstFrameParam), EVar3 == E_CODEC_RET_SUCCESS))
        {
            uVar6 = *(u32 *)((int)pSVar7->u64DpbWriteStartAddr + 4);
            uVar1 = pSVar7->u64DpbWriteStartAddr[1];
            uVar4 = *(u32 *)((int)pSVar7->u64DpbWriteStartAddr + 0xc);
            *(int *)pSVar7->u64DpbReadStartAddr = (int)pSVar7->u64DpbWriteStartAddr[0];
            *(u32 *)((int)pSVar7->u64DpbReadStartAddr + 4) = uVar6;
            *(int *)(pSVar7->u64DpbReadStartAddr + 1) = (int)uVar1;
            *(u32 *)((int)pSVar7->u64DpbReadStartAddr + 0xc) = uVar4;
            uVar5 = pstFrmDoneInfo->u32DpbLastAddr[0] + 1;
            uVar2 = uVar5 * 0x10;
            EVar3 = _HalVencSetWritAddr((((u64)(u32)((uVar5 >> 0x1c) + (u32)(0xfffffff0 < uVar2)) << 32) | (u32)(uVar2 + 0xf)) & 0xfffffffffffffff0,u64RecPhyStartAddr,u32RecSize, pSVar7->u64DpbWriteStartAddr);
            if ((EVar3 == E_CODEC_RET_SUCCESS) && (uVar2 = pstFrmDoneInfo->u32DpbLastAddr[1] + 1, uVar5 = uVar2 * 0x10, EVar3 = _HalVencSetWritAddr((((u64)(u32)((uVar2 >> 0x1c) + (u32)(0xffffffe0 < uVar5)) << 32) | (u32)(uVar5 + 0x1f)) & 0xffffffffffffffe0, pSVar7->stDpbBuf[1].u64PhyAddr,pSVar7->stDpbBuf[1].u32Size, pSVar7->u64DpbWriteStartAddr + 1), EVar3 == E_CODEC_RET_SUCCESS ))
            {
                if (pstSeqParam->u8RefIfcEnable != 0)
                {
                    uVar4 = *(u32 *)((int)pSVar7->u64IfcWriteStartAddr + 4);
                    *(int *)pSVar7->u64IfcReadStartAddr = (int)pSVar7->u64IfcWriteStartAddr[0];
                    *(u32 *)((int)pSVar7->u64IfcReadStartAddr + 4) = uVar4;
                    uVar4 = *(u32 *)((int)pSVar7->u64IfcWriteStartAddr + 0xc);
                    *(int *)(pSVar7->u64IfcReadStartAddr + 1) = (int)pSVar7->u64IfcWriteStartAddr[1];
                    *(u32 *)((int)pSVar7->u64IfcReadStartAddr + 0xc) = uVar4;
                    uVar2 = pstFrmDoneInfo->u32IfcLastAddr[0] + 1;
                    EVar3 = _HalVencSetWritAddr((((u64)(u32)(uVar2 >> 0x1c) << 32) | (u32)(uVar2 * 0x10)), pSVar7->stIfcHeaderBuf[0].u64PhyAddr, pSVar7->stIfcHeaderBuf[0].u32Size,pSVar7->u64IfcWriteStartAddr );
                    if ((EVar3 != E_CODEC_RET_SUCCESS) || (uVar2 = pstFrmDoneInfo->u32IfcLastAddr[1] + 1, EVar3 = _HalVencSetWritAddr((((u64)(u32)(uVar2 >> 0x1c) << 32) | (u32)(uVar2 * 0x10)), pSVar7->stIfcHeaderBuf[1].u64PhyAddr, pSVar7->stIfcHeaderBuf[1].u32Size, pSVar7->u64IfcWriteStartAddr + 1), EVar3 != E_CODEC_RET_SUCCESS))
                        goto LAB_60021e56;
                }
                if (pstSeqParam->stDpbBufPool.u8LtrISaveBuf != 0)
                    _HalVencDpbUpdateBufPool(pstSeqParam,pstFrameParam);
                goto LAB_60021e46;
            }
        }
    LAB_60021e56:
        EVar3 = E_CODEC_RET_FAIL;
    }
    return EVar3;
}

E_CODEC_RET HalVencDpbInit(ST_HalSeqParam *pstSeqParam)
{
    ST_HalDpbBufPool *pstDpbBufPool = &pstSeqParam->stDpbBufPool;
    ST_HalDpbRps     *pstRps        = &pstSeqParam->stDpbRps;

    _HalVencDpbParserShorTermGop(pstRps);
    _HalVencDpbGenShortTermRps(pstSeqParam, pstRps);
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
