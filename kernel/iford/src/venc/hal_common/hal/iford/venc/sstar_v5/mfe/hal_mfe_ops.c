#include "inc/hal_mfe_ops.h"

#include "../../../../common/inc/hal_math.h"
#include "../../../../common/inc/hal_vcodec_common.h"
#include "../../inc/hal_venc_rc.h"
#include "../../inc/reg/reg_dumpreg.h"
#include "../venc/inc/hal_venc_dpb.h"
#include "../venc/inc/hal_venc_ops.h"
#include "cam_os_wrapper.h"

static uint16 _HalMfeOpsPutData(ST_HalMfeOps *pstMfeOps);
static E_CODEC_RET _HalMfeOpsMcgCfg(ST_HalMfeOps *pstMfeOps, ST_HalVencHwReg *pstHwReg);

#define VENC_FILE_NAME "hal_mfe_ops.c"

#define VEN_ADDR_LOW(addr)              ((uint32)((addr) >> 4))
#define VEN_ALIGN_64(value)             (((value) + 0x3f) & ~0x3f)
#define VEN_INVERSE_SCALING(value)      (0x800 / (value))
#define VEN_FORWARD_SCALING_LIST_OFFSET 112
#define VEN_HEADER_EMULATION_BITS       0x18
#define VEN_DTCM_PMV_ADDR               0x440
#define VEN_DTCM_PMV_INIT               0x21001f
#define VEN_DUMP_SSE                    0x8
#define VEN_DUMP_PMV                    0x4000
#define VEN_REF_FULL_BLK_NONE           0x3ff
#define VEN_BW_PIXEL_RATE               (1920 * 1080 * 120)
#define VEN_BW_UNIT                     1000000ULL

#define VEN_RING_USED(last, ring_start, start, ring_end) \
    ((last) > (start) ? (last) + 1 - (start) : (ring_end) + (last) + 2 - (start) - (ring_start))

static uint8 g_u8AvcScalingListIntra4x4Luma[16] = {16, 16, 20, 28, 16, 20, 28, 32, 20, 28, 32, 37, 28, 32, 37, 42};

static uint8 g_u8AvcScalingListInter4x4Luma[16] = {16, 16, 20, 24, 16, 20, 24, 27, 20, 24, 27, 30, 24, 27, 30, 34};

static uint8 g_u8AvcScalingListIntra4x4Chroma[16] = {16, 16, 20, 28, 16, 20, 28, 32, 20, 28, 32, 37, 28, 32, 37, 42};

static uint8 g_u8AvcScalingListInter4x4Chroma[16] = {16, 16, 20, 24, 16, 20, 24, 27, 20, 24, 27, 30, 24, 27, 30, 34};

static uint8 g_u8AvcScalingListIntra8x8Luma[64] = {
    10, 12, 14, 16, 18, 23, 25, 27, 12, 13, 16, 18, 23, 25, 27, 29, 14, 16, 18, 23, 25, 27, 29, 31, 16, 18, 23,
    25, 27, 29, 31, 33, 18, 23, 25, 27, 29, 31, 33, 36, 23, 25, 27, 29, 31, 33, 36, 38, 25, 27, 29, 31, 33, 36,
    38, 40, 27, 29, 31, 33, 36, 38, 40, 42
};

static uint8 g_u8AvcScalingListInter8x8Luma[64] = {
    11, 13, 15, 17, 19, 21, 22, 24, 13, 13, 17, 19, 21, 22, 24, 25, 15, 17, 19, 21, 22, 24, 25, 27, 17, 19, 21,
    22, 24, 25, 27, 28, 19, 21, 22, 24, 25, 27, 28, 30, 21, 22, 24, 25, 27, 28, 30, 32, 22, 24, 25, 27, 28, 30,
    32, 33, 24, 25, 27, 28, 30, 32, 33, 35
};

static uint8 g_u8AvcMatrix8x8HwScanOrder[36] = {
    0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14, 15, 18, 19, 20, 21, 22, 23, 27, 28, 29, 30, 31, 36, 37, 38,
    39, 45, 46, 47, 54, 55, 63
};

static uint8 g_u8AvcMatrix4x4HwScanOrder[10] = {0, 1, 2, 3, 5, 6, 7, 10, 11, 15};

static uint16 _HalMfeOpsPutData(ST_HalMfeOps *pstMfeOps)
{
    u16 uVar1;
    short sVar2;
    uint16 uVar3;
    u32 v2;
    u32 v0;
    ST_HalSeqParam *pSVar4;
    void *p0;
    u32 uVar5;
    ST_HalFrameParam *pSVar6;

    pSVar4 = pstMfeOps->pstSeqParam;
    pSVar6 = pstMfeOps->pstFrameParam;
    p0 = pSVar4->stHeaderBuf.pVirtAddr;
    if (pSVar6->u16Poc == 0)
    {
        uVar1 = pstMfeOps->stHalMfeEncSyntax.u16SpsPpsHeaderLen;
        if (uVar1 == 0)
        {
            VenLogW("%s %d. headerlen is 0\n","hal_mfe_ops.c",0x7e);
            v0 = 0;
        }
        else
        {
            uVar5 = (u32)(uVar1 >> 3);
            CamOsMemcpy(p0,&pstMfeOps->stHalMfeEncSyntax,uVar5);
            v0 = (u32)pstMfeOps->stHalMfeEncSyntax.u16SpsPpsHeaderLen;
            p0 = (void *)((int)p0 + uVar5);
        }
    }
    else
        v0 = 0;
    uVar5 = (u32)pSVar4->s16UserDataSize;
    if (0 < (int)uVar5)
    {
        v2 = pSVar4->stHeaderBuf.u32Size;
        if (v2 < uVar5 + (v0 >> 3))
        {
            VenLogE("mfe stHeaderBuf add user data buffer overflow(%d,%d,%d)",v0,uVar5,v2);
            return 0;
        }
        CamOsMemcpy(p0,pSVar4->pUserData,uVar5);
        sVar2 = pSVar4->s16UserDataSize;
        p0 = (void *)((int)p0 + uVar5);
        pSVar4->s16UserDataSize = 0;
        pSVar4->s16UserDataCnt = 0;
        v0 = (v0 + sVar2 * 8) & 0xffff;
    }
    uVar5 = (u32)pstMfeOps->stHalMfeEncSyntax.u8SliceHeaderLen;
    if (uVar5 == 0)
    {
        VenLogW("%s %d. the size of slice header is 0. poc %d\n","hal_mfe_ops.c",0x9d, (u32)pSVar6->u16Poc);
        uVar3 = 0;
    }
    else
    {
        CamOsMemcpy(p0,pstMfeOps->stHalMfeEncSyntax.u8SliceHeaderBuf,(uVar5 + 7) >> 3);
        uVar3 = (short)v0 + (u16)pstMfeOps->stHalMfeEncSyntax.u8SliceHeaderLen;
    }
    return uVar3;
}

static E_CODEC_RET _HalMfeOpsGenScalingList(ST_HalMfeOps *pstMfeOps)
{
    ST_HalSeqParam        *pstSeqParam           = pstMfeOps->pstSeqParam;
    ST_HalScalingListInfo *pstScalingListInfo    = &pstSeqParam->stScalingListInfo;
    uint8                 *pu8InverseScalingList = pstSeqParam->stScalingListBuf.pVirtAddr;
    uint8                 *pu8ForwardScalingList = pu8InverseScalingList + VEN_FORWARD_SCALING_LIST_OFFSET;
    uint8                  u8Data;
    int                    i;

    if (pstScalingListInfo->u8UserScalinglistEn != 1)
    {
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra4x4_luma, g_u8AvcScalingListIntra4x4Luma, sizeof(g_u8AvcScalingListIntra4x4Luma));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter4x4_luma, g_u8AvcScalingListInter4x4Luma, sizeof(g_u8AvcScalingListInter4x4Luma));
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra4x4_chroma, g_u8AvcScalingListIntra4x4Chroma, sizeof(g_u8AvcScalingListIntra4x4Chroma));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter4x4_chroma, g_u8AvcScalingListInter4x4Chroma, sizeof(g_u8AvcScalingListInter4x4Chroma));
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra8x8_luma, g_u8AvcScalingListIntra8x8Luma, sizeof(g_u8AvcScalingListIntra8x8Luma));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter8x8_luma, g_u8AvcScalingListInter8x8Luma, sizeof(g_u8AvcScalingListInter8x8Luma));
    }

    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra8x8_luma[g_u8AvcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter8x8_luma[g_u8AvcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra4x4_luma[g_u8AvcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter4x4_luma[g_u8AvcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra4x4_chroma[g_u8AvcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter4x4_chroma[g_u8AvcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    if (pstSeqParam->funcFlushCacheCb)
    {
        pstSeqParam->funcFlushCacheCb(pstSeqParam->stScalingListBuf.pVirtAddr, pstSeqParam->stScalingListBuf.u32Size);
    }
    else
    {
        CamOsMemFlush(pstSeqParam->stScalingListBuf.pVirtAddr, pstSeqParam->stScalingListBuf.u32Size);
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalMfeOpsMfeCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalVencHwReg *pstHwReg)
{
    u16 uVar1;
    u8 bVar2;
    int iVar3;
    u32 uVar4;
    u8 bVar5;
    u16 uVar6;
    u32 uVar7;
    ST_HalDpbBufMap *pSVar8;

    pstHwReg->stRegVen0.header_init_0 = (u32)pstSeqParam->stHeaderBuf.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stHeaderBuf.u64PhyAddr + 4) << 0x1c;
    pstHwReg->stRegVen0.reg_ven_header_init_len_min1 = pstFrameParam->u16HeaderLen - 1;
    *(u8 *)((int)&pstHwReg->stRegVen0.header_init_1 + 2) = *(u8 *)((int)&pstHwReg->stRegVen0.header_init_1 + 2) | 1;
    if ((pstSeqParam->stProfileFeature.u8EntropyMode == 1) || ((pstFrameParam->u16HeaderLen & 7) == 0))
    {
        uVar6 = pstFrameParam->u16HeaderLen - 0x18;
    }
    else
        uVar6 = (pstFrameParam->u16HeaderLen & 0xfff8) - 0x10;
    pstHwReg->stRegVen0.reg_ven_header_bit_len_rbsp = uVar6;
    pstHwReg->stRegVen0.reg_ven_curr_poc = (u8)pstFrameParam->u16Poc;
    uVar6 = 0;
    if (pstFrameParam->u16Poc != 0)
        uVar6 = (pstFrameParam->u16Poc - 1) & 0xff;
    bVar2 = (u8)uVar6;
    pstHwReg->stRegVen0.reg_ven_curr_ref_poc = bVar2;
    pstHwReg->stRegVen0.reg_ven_col_poc = bVar2;
    bVar5 = 0;
    if (uVar6 != 0)
        bVar5 = bVar2 - 1;
    pstHwReg->stRegVen0.reg_ven_col_ref_poc = bVar5;
    *(u8 *)((int)&pstHwReg->stRegAvc.avc_0 + 3) = (*(u8 *)((int)&pstHwReg->stRegAvc.avc_0 + 3) & 0xfe) | (pstFrameParam->u8ForceSkip == 0) ;
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ) != E_HAL_PART_UPDATE_FRAME)
    {
        *(u8 *)&pstHwReg->stRegVen0.ctrl_0 = (*(u8 *)&pstHwReg->stRegVen0.ctrl_0 & 0xcf) | 0x20;
        *(u8 *)&pstHwReg->stRegVen0.full_rdo = *(u8 *)&pstHwReg->stRegVen0.full_rdo & 0xef;
        pstHwReg->stRegVen0.reg_ven_enc_width = (u16)(((int)(pstSeqParam->stResParam.u16EncWidth + 0xf) >> 4) << 1);
        pstHwReg->stRegVen0.reg_ven_enc_height = (u16)(((int)(pstSeqParam->stResParam.u16EncHeight + 0xf) >> 4) << 1);
        uVar6 = pstSeqParam->stResParam.u16EncWidth;
        uVar1 = pstSeqParam->stResParam.u16EncHeight;
        pstHwReg->stRegVen0.tmv_buf_1 = 0;
        pstHwReg->stRegVen0.tmv_buf_0 = 0;
        pstHwReg->stRegVen0.reg_ven_loop0_cnt = (short)((uVar6 + 0x1f) >> 5) * (short)((uVar1 + 0x1fU) >> 5) - 5;
        pstHwReg->stRegVen0.reg_ven_loop1_cnt = 7;
        *(u8 *)((int)&pstHwReg->stRegVen0.tmv_buf_2 + 2) = *(u8 *)((int)&pstHwReg->stRegVen0.tmv_buf_2 + 2) & 0xee;
        *(u8 *)&pstHwReg->stRegAvc.avc_0 = (*(u8 *)&pstHwReg->stRegAvc.avc_0 & 0xef) | (pstSeqParam->stProfileFeature.u8Transform8x8Flag & 1) << 4;
        *(u8 *)((int)&pstHwReg->stRegAvc.avc_0 + 1) = (*(u8 *)((int)&pstHwReg->stRegAvc.avc_0 + 1) & 0xef) | (pstSeqParam->stProfileFeature.u8EntropyMode & 1) << 4;
        uVar7 = (pstHwReg->stRegAvc.avc_2 & 0xfffe0fff) | ((u8)pstSeqParam->s8AvcIntra16Penalty & 0x1f) << 0xc;
        pstHwReg->stRegAvc.avc_2 = uVar7;
        *(u16 *)((int)&pstHwReg->stRegAvc.avc_2 + 2) = ((u16)(uVar7 >> 0x10) & 0xfe0f) | ((u8)pstSeqParam->s8AvcIntra16Penalty & 0x1f) << 4;
        if (pstSeqParam->stResParam.u16EncWidth < 0x200)
        {
            pstHwReg->stRegVen0.dsr = pstHwReg->stRegVen0.dsr & 0xffeffffe;
        }
        else
        {
            *(u8 *)((int)&pstHwReg->stRegVen0.dsr + 2) = *(u8 *)((int)&pstHwReg->stRegVen0.dsr + 2) | 0x10;
            *(u8 *)&pstHwReg->stRegVen0.dsr = (*(u8 *)&pstHwReg->stRegVen0.dsr & 0xfe) | (pstSeqParam->u8DynamSearchEnable & 1);
        }
        pstHwReg->stRegVen0.reg_ven_search_range_w = pstSeqParam->u8SearchRangeW;
        *(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1) = *(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1) & 0xfe;
    }
    if (pstFrameParam->u16Poc == 0)
    {
        pstHwReg->stRegVen0.reg_ven_search_range_h = 8;
    }
    else
    {
        iVar3 = HalVcodecMathIntMin((u32)pstSeqParam->u8SearchRangeH, pstFrameParam->stCurFrameRcInfo.u32BwlastSrRange);
        pstHwReg->stRegVen0.reg_ven_search_range_h = (u8)iVar3;
    }
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_PPS_PARAM) != E_HAL_PART_UPDATE_FRAME)
    {
        *(u16 *)&pstHwReg->stRegVen0.dbf_1 = (*(u16 *)&pstHwReg->stRegVen0.dbf_1 & 0xfe0f) | ((u8)pstSeqParam->stTransParam.s8CbQpOffset & 0x1f) << 4;
        bVar5 = *(u8 *)&pstHwReg->stRegAvc.avc_2;
        bVar2 = pstSeqParam->stDblkParam.u8DblkFilterIdc & 3;
        *(u8 *)&pstHwReg->stRegAvc.avc_2 = (bVar5 & 0xfc) | bVar2;
        *(u8 *)&pstHwReg->stRegAvc.avc_2 = (bVar5 & 0xc) | bVar2 | pstSeqParam->stDblkParam.s8AlphaOffsetDiv2 << 4;
        *(u8 *)((int)&pstHwReg->stRegAvc.avc_2 + 1) = (*(u8 *)((int)&pstHwReg->stRegAvc.avc_2 + 1) & 0xf0) | (pstSeqParam->stDblkParam.s8BetaOffsetDiv2 & 0xfU);
    }
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_PENALTY) != E_HAL_PART_UPDATE_FRAME)
    {
        *(u8 *)((int)&pstHwReg->stRegVen0.full_rdo + 3) = *(u8 *)((int)&pstHwReg->stRegVen0.full_rdo + 3) | 0x10;
        *(u16 *)((int)&pstHwReg->stRegVen0.penalty_1 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.penalty_1 + 2) & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Intra4x4Penalty & 0x3ffU);
        *(u16 *)&pstHwReg->stRegVen0.penalty_1 = (*(u16 *)&pstHwReg->stRegVen0.penalty_1 & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Intra8x8Penalty & 0x3ffU);
        pstHwReg->stRegVen0.penalty_2 = (pstHwReg->stRegVen0.penalty_2 & 0xfc00fc00) | ((u16)pstSeqParam->stPenaltyParam.s16Intra16x16Penalty & 0x3ff) << 0x10;
        *(u16 *)((int)&pstHwReg->stRegVen0.penalty_3 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.penalty_3 + 2) & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Inter8x8Penalty & 0x3ffU);
        *(u16 *)&pstHwReg->stRegVen0.penalty_3 = (*(u16 *)&pstHwReg->stRegVen0.penalty_3 & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Inter16x16Penalty & 0x3ffU);
        pstHwReg->stRegVen0.penalty_4 = pstHwReg->stRegVen0.penalty_4 & 0xfc00fc00;
        pstHwReg->stRegVen0.penalty_5 = (pstHwReg->stRegVen0.penalty_5 & 0xfc00fc00) | ((u16)pstSeqParam->stPenaltyParam.s16Skip16x16Penalty & 0x3ff) << 0x10;
        pstHwReg->stRegVen0.penalty_6 = pstHwReg->stRegVen0.penalty_6 & 0xfc00fc00;
    }
    pstHwReg->stRegAvc.reg_avc_chroma_lambda_shift = (u8)pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16ChromaLambdaShift;
    pSVar8 = pstFrameParam->pstRefBufMap;
    if (pSVar8 != NULL)
    {
        if ((pSVar8->u16RecFullBlkY[0] != 0x3ff) || (pSVar8->u16RecFullBlkY[1] != 0x3ff))
        {
            uVar7 = HalVcodecMathIntMin((u32)pSVar8->u16RecFullBlkY[0],(u32)pSVar8->u16RecFullBlkY[1]);
            if ((uVar7 & 0xffff) < 3)
            {
                uVar4 = 0;
            }
            else
                uVar4 = uVar7 - 2;
            if (2 < (uVar7 & 0xffff))
                uVar4 = uVar4 & 0xffff;
            *(u16 *)&pstHwReg->stRegVen0.fm_10 = (u16)((uVar4 << 0x16) >> 0x16) | 0x1000 | (*(u16 *)&pstHwReg->stRegVen0.fm_10 & 0xec00);
            return E_CODEC_RET_SUCCESS;
        }
    }
    *(u16 *)&pstHwReg->stRegVen0.fm_10 = ~(u16)(~((*(u16 *)&pstHwReg->stRegVen0.fm_10 & 0xec00) >> 10) << 10);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeOpsEncBuf(void *pVencOps)
{
    uint8 uVar1;
    E_CODEC_RET EVar2;
    char *pu8Fmt;
    u32 uVar3;
    int iVar4;
    u32 uVar5;
    ST_HalFrameParam *pstFrameParam;
    ST_HalSeqParam *pstSeqParam;
    ST_HalMfeEncSyntax *pstHalMfeEncSyntax;
    ST_HalMfeOps *pstMfeOps = pVencOps;

    pstHalMfeEncSyntax = &pstMfeOps->stHalMfeEncSyntax;
    pstSeqParam = pstMfeOps->pstSeqParam;
    pstFrameParam = pstMfeOps->pstFrameParam;
    if (pstFrameParam->u8EncHeaderFlag == 1)
    {
        EVar2 = HalMfeSyntaxSeqCfg(pstHalMfeEncSyntax,pstSeqParam);
        if (EVar2 != E_CODEC_RET_SUCCESS)
        {
            VenLogE("%s %d. encode header fail %d\n","hal_mfe_ops.c",0x195,EVar2);
            return EVar2;
        }
        pstMfeOps->pstFrameParam->u8EncHeaderFlag = 0;
    }
    EVar2 = HalVencDpbManaOneFrame(pstMfeOps->pstSeqParam,pstMfeOps->pstFrameParam);
    if (EVar2 != E_CODEC_RET_SUCCESS)
    {
        uVar5 = (u32)pstFrameParam->u16Poc;
        uVar3 = 0x19d;
        pu8Fmt = "%s %d. HalVencDpbManaOneFrame fail %d, poc=%d\n";
        goto LAB_6001fb2e;
    }
    if (((pstSeqParam->u8LongTermFlag != 0) && (iVar4 = (int)pstFrameParam->stCurFrameRpsInfo.s8CurRpsIdx, iVar4 != -1)) && (uVar1 = HalMfeSyntaxIsStRefLt (pstFrameParam,&pstSeqParam->stDpbRps.stLongTerm, pstSeqParam->stDpbRps.stShortTerm + iVar4), uVar1 == 1))
        pstFrameParam->stCurFrameRpsInfo.u8RefLongterm = 1;
    if (pstMfeOps->pstFrameParam->u16Poc == 0)
    {
        CamOsMemset(pstMfeOps->stHalMfeEncSyntax.stSliceHeader.stMmcoInfo,0,2);
    }
    else
    {
        EVar2 = HalMfeSyntaxEncodeReorderRef(pstSeqParam,pstFrameParam,pstHalMfeEncSyntax);
        if (EVar2 != E_CODEC_RET_SUCCESS)
        {
            uVar5 = (u32)pstFrameParam->u16Poc;
            uVar3 = 0x1af;
            pu8Fmt = "%s %d. avc reorder ref list fail %d, poc=%d\n";
            goto LAB_6001fb2e;
        }
        EVar2 = HalMfeSyntaxEncodeMmco(pstSeqParam,pstFrameParam,pstHalMfeEncSyntax);
        if (EVar2 != E_CODEC_RET_SUCCESS)
        {
            uVar5 = (u32)pstFrameParam->u16Poc;
            uVar3 = 0x1b4;
            pu8Fmt = "%s %d. avc encode mmco fail %d, poc=%d\n";
            goto LAB_6001fb2e;
        }
    }
    EVar2 = HalMfeSyntaxEncSliceHeader(pstHalMfeEncSyntax,pstSeqParam,pstFrameParam);
    if (EVar2 == E_CODEC_RET_SUCCESS)
        return E_CODEC_RET_SUCCESS;
    uVar5 = (u32)pstFrameParam->u16Poc;
    uVar3 = 0x1bf;
    pu8Fmt = "%s %d. syntax encode frame fail %d, poc=%d\n";
LAB_6001fb2e:
    VenLogE(pu8Fmt,"hal_mfe_ops.c",uVar3,EVar2,uVar5);
    return EVar2;
}

static E_CODEC_RET _HalMfeOpsMcgCfg(ST_HalMfeOps *pstMfeOps, ST_HalVencHwReg *pstHwReg)
{
    u8 bVar1;
    u8 bVar2;
    u8 bVar3;
    ST_HalSeqParam *pSVar4;
    u32 uVar5;

    pSVar4 = pstMfeOps->pstSeqParam;
    if ((pSVar4->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ) != E_HAL_PART_UPDATE_FRAME)
    {
        pSVar4->stMcg.u32ClkSet0 = (pSVar4->stMcg.u32ClkSet0 & 0x600034) | 0xe5124b0b;
        *(u16 *)&pSVar4->stMcg.u32ClkSet1 = (*(u16 *)&pSVar4->stMcg.u32ClkSet1 & 0xee80) | 0x111d;
    }
    *(u8 *)&pSVar4->stMcg.u32ClkSet0 = (*(u8 *)&pSVar4->stMcg.u32ClkSet0 & 0xfb) | (*(u8 *)((int)&pstHwReg->stRegVen0.tmv_buf_2 + 2) & 1) << 2;
    *(u8 *)&pSVar4->stMcg.u32ClkSet1 = (*(u8 *)&pSVar4->stMcg.u32ClkSet1 & 0x7f) | (u8)(((*(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1) & 3) >> 1) << 7);
    uVar5 = *(u8 *)((int)&pstHwReg->stRegVen0.ref_buf_0 + 1) & 1;
    *(u8 *)&pSVar4->stMcg.u32ClkSet0 = (*(u8 *)&pSVar4->stMcg.u32ClkSet0 & 0xcf) | (u8)(uVar5 << 4) | (u8)(uVar5 << 5);
    bVar1 = *(u8 *)((int)&pSVar4->stMcg.u32ClkSet0 + 2);
    bVar3 = (u8)(((*(u8 *)((int)&pstHwReg->stRegAvc.avc_0 + 1) & 0x1f) >> 4) << 5);
    *(u8 *)((int)&pSVar4->stMcg.u32ClkSet0 + 2) = (bVar1 & 0xdf) | bVar3;
    bVar2 = *(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1);
    *(u8 *)((int)&pSVar4->stMcg.u32ClkSet0 + 2) = (bVar1 & 0x9f) | bVar3 | (u8)((((*(u8 *)((int)&pstHwReg->stRegAvc.avc_0 + 1) ^ 0x10) & 0x1f) >> 4) << 6);
    *(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) = (bVar2 & 0xfd) | (*(u8 *)((int)&pstHwReg->stRegVen1.sse_buf_1 + 2) & 1) << 1;
    *(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) = (*(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) & 0xfb) | (u8)(((*(u8 *)&pstHwReg->stRegVen1.gop_buf_2 & 3) >> 1) << 2);
    *(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) = (*(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) & 0xf7) | (*(u8 *)((int)&pstHwReg->stRegVen0.gop_0 + 3) & 1) << 3;
    if (pstMfeOps->pstFrameParam->u16Poc != 0)
    {
        *(u16 *)&pSVar4->stMcg.u32ClkSet0 = (*(u16 *)&pSVar4->stMcg.u32ClkSet0 & 0xf0f) | 0xc070;
        *(u16 *)&pSVar4->stMcg.u32ClkSet1 = (*(u16 *)&pSVar4->stMcg.u32ClkSet1 & 0xfe00) | 0x13d;
        *(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) = (*(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) & 0xfd) | (*(u8 *)((int)&pstHwReg->stRegVen1.sse_buf_1 + 2) & 1) << 1;
        *(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) = (*(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) & 0xfb) | (u8)(((*(u8 *)&pstHwReg->stRegVen1.gop_buf_2 & 3) >> 1) << 2);
        *(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) = (*(u8 *)((int)&pSVar4->stMcg.u32ClkSet1 + 1) & 0xf7) | (*(u8 *)((int)&pstHwReg->stRegVen0.gop_0 + 3) & 1) << 3;
    }
    if (((int)((u32)*(u8 *)((int)&pstHwReg->stRegVen0.deflicker_2 + 2) << 0x1b) < 0) && ((pSVar4->stDpbBufPool.u8LtrISaveBuf != 0 || ((int)((u32)*(u8 *)((int)&pstHwReg->stRegVen0.fm_10 + 1) << 0x1b) < 0))))
        *(u8 *)((int)&pstHwReg->stRegVen0.clk_force_on_0 + 3) = *(u8 *)((int)&pstHwReg->stRegVen0.clk_force_on_0 + 3) | 0x20;
    pstHwReg->stRegVen0.clk_set_0 = *(__typeof__(((struct _reg_reg_ven0_ *)0)->clk_set_0) *)&pSVar4->stMcg.u32ClkSet0;
    pstHwReg->stRegVen0.clk_set_1 = *(__typeof__(((struct _reg_reg_ven0_ *)0)->clk_set_1) *)&pSVar4->stMcg.u32ClkSet1;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeOpsEncCfg(void *pVencOps)
{
    ST_HalMfeOps       *pstMfeOps     = pVencOps;
    ST_HalSeqParam   *pstSeqParam   = pstMfeOps->pstSeqParam;
    ST_HalFrameParam *pstFrameParam = pstMfeOps->pstFrameParam;
    ST_HalVencHwReg  *pstHwReg;

    if (!pstSeqParam || !pstFrameParam)
    {
        VenLogE("pstSeqParam=0x%px, pstFrameParam=0x%px\n", pstSeqParam, pstFrameParam);
        return E_CODEC_RET_FAIL;
    }

    pstHwReg = pstSeqParam->stRegMapBuf.pVirtAddr;
    if (!pstHwReg)
    {
        VenLogE("pstHwReg null\n");
        return E_CODEC_RET_FAIL;
    }

    if (pstFrameParam->u8OutputEs == 1)
    {
        pstFrameParam->u16HeaderLen = _HalMfeOpsPutData(pstMfeOps);
    }

    if (HalVencOpsVenCfg(pstSeqParam, pstFrameParam) != E_CODEC_RET_SUCCESS)
    {
        return E_CODEC_RET_FAIL;
    }

    _HalMfeOpsMfeCfg(pstSeqParam, pstFrameParam, pstHwReg);
    _HalMfeOpsMcgCfg(pstMfeOps, pstHwReg);

    if (pstSeqParam->funcFlushCacheCb)
    {
        pstSeqParam->funcFlushCacheCb(pstHwReg, sizeof(ST_HalVencHwReg));
    }
    else
    {
        CamOsMemFlush(pstHwReg, sizeof(ST_HalVencHwReg));
    }

    if (pstSeqParam->funcFlushCacheCb)
    {
        pstSeqParam->funcFlushCacheCb(pstSeqParam->stHeaderBuf.pVirtAddr, pstSeqParam->stHeaderBuf.u32Size);
    }
    else
    {
        CamOsMemFlush(pstSeqParam->stHeaderBuf.pVirtAddr, pstSeqParam->stHeaderBuf.u32Size);
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeOpsEncDone(void *pVencOps, ST_HalCurFrameDoneInfo *pstFrmDoneInfo)
{
    s64 lVar1;
    u32 uVar2;
    u32 uVar3;
    E_CODEC_RET v2;
    int iVar4;
    uint16 uVar5;
    int iVar6;
    u32 uVar7;
    int iVar8;
    ST_HalDpbBufMap *pSVar9;
    u32 uVar10;
    u32 uVar11;
    void *pvVar12;
    ST_HalFrameParam *pstFrameParam;
    ST_HalSeqParam *pstSeqParam;
    u32 uVar13;
    uint32 uVar14;
    unsigned char bVar15;
    u64 uVar16;
    u64 v1;
    u32 local_30;
    int local_2c;
    ST_HalMfeOps *pstMfeOps = pVencOps;

    pstSeqParam = pstMfeOps->pstSeqParam;
    pstFrameParam = pstMfeOps->pstFrameParam;
    pvVar12 = pstSeqParam->stDumpRegMapBuf.pVirtAddr;
    iVar6 = *(int *)((int)pvVar12 + 0x44);
    pstFrmDoneInfo->s32BitStreamSize = iVar6;
    pstFrmDoneInfo->u32DpbLastAddr[0] = *(uint32 *)((int)pvVar12 + 0x58);
    pstFrmDoneInfo->u32DpbLastAddr[1] = *(uint32 *)((int)pvVar12 + 0x5c);
    pstFrmDoneInfo->u32IfcLastAddr[0] = *(uint32 *)((int)pvVar12 + 0x34);
    pstFrmDoneInfo->u32IfcLastAddr[1] = *(uint32 *)((int)pvVar12 + 0x38);
    uVar7 = *(u32 *)((int)pvVar12 + 0xf4);
    *(u32 *)&pstFrmDoneInfo->s64Sse = *(u32 *)((int)pvVar12 + 0xf0);
    *(u32 *)((int)&pstFrmDoneInfo->s64Sse + 4) = uVar7;
    pstFrmDoneInfo->u32AccQp = *(uint32 *)((int)pvVar12 + 0xe8);
    pstFrmDoneInfo->u32AvgQp = (u32)*(u8 *)((int)pvVar12 + 0xe7);
    pstFrmDoneInfo->u32SkipAccQp = *(uint32 *)((int)pvVar12 + 0xec);
    pstFrmDoneInfo->u32AccGmb = *(u32 *)((int)pvVar12 + 0xe0) & 0xfffffff;
    pstFrmDoneInfo->u32SkipCnt = (u32)(*(u8 *)((int)pvVar12 + 0xe3) >> 4) | (*(u32 *)((int)pvVar12 + 0xe4) & 0xffffff) << 4;
    pstFrmDoneInfo->u32Intra16x16Count = *(uint32 *)((int)pvVar12 + 0x180);
    pstFrmDoneInfo->u32Intra8x8Count = *(int *)((int)pvVar12 + 0x184) << 2;
    pstFrmDoneInfo->u32Intra4x4Count = *(int *)((int)pvVar12 + 0x188) << 4;
    pstFrmDoneInfo->u32Inter16x16Count = *(int *)((int)pvVar12 + 400) + *(int *)((int)pvVar12 + 0x18c) ;
    iVar8 = *(int *)((int)pvVar12 + 0x194);
    iVar4 = *(int *)((int)pvVar12 + 0x198);
    pstFrmDoneInfo->u32Intra32x32Count = 0;
    pstFrmDoneInfo->u32Inter32x32Count = 0;
    pstFrmDoneInfo->u32Inter8x8Count = (iVar8 + iVar4) * 4;
    pstFrmDoneInfo->u32SkipCount = *(uint32 *)((int)pvVar12 + 0x19c);
    pstFrmDoneInfo->u32IntraCount = *(int *)((int)pvVar12 + 0x180) + *(int *)((int)pvVar12 + 0x184) + *(int *)((int)pvVar12 + 0x188);
    pstFrmDoneInfo->u32InterCount = *(int *)((int)pvVar12 + 400) + *(int *)((int)pvVar12 + 0x18c) + *(int *)((int)pvVar12 + 0x194) + *(int *)((int)pvVar12 + 0x198);
    pstFrmDoneInfo->u32MergeCount = 0;
    pstFrmDoneInfo->u16BspCrc = *(uint16 *)((int)pvVar12 + 0x1ca);
    pstFrmDoneInfo->s32BitStreamSize = iVar6 + pstFrmDoneInfo->u32TotalAddBufferSize;
    pstFrameParam->u32RecYsize = (*(int *)((int)pvVar12 + 0xd8) * 0x10 + 0x3fU) & 0xffffffc0;
    pstFrameParam->u32RecUvsize = (*(int *)((int)pvVar12 + 0xdc) * 0x10 + 0x3fU) & 0xffffffc0;
    pSVar9 = pstFrameParam->pstRecBufMap;
    if (pSVar9 != NULL)
    {
        bVar15 = (int)((u32)*(u16 *)((int)pvVar12 + 0xce) << 0x1e) < 0;
        if (bVar15)
        {
            uVar5 = *(uint16 *)((int)pvVar12 + 0xcc);
        }
        else
        {
            uVar5 = 0x3ff;
            pSVar9->u16RecFullBlkX[0] = 0x3ff;
            pSVar9 = pstFrameParam->pstRecBufMap;
        }
        if (bVar15)
        {
            pSVar9->u16RecFullBlkX[0] = uVar5;
            pSVar9 = pstFrameParam->pstRecBufMap;
            uVar5 = *(uint16 *)((int)pvVar12 + 0xca);
        }
        pSVar9->u16RecFullBlkY[0] = uVar5;
        if ((int)((u32)*(u16 *)((int)pvVar12 + 0xce) << 0x1f) < 0)
        {
            pstFrameParam->pstRecBufMap->u16RecFullBlkX[1] = *(uint16 *)((int)pvVar12 + 200);
            pstFrameParam->pstRecBufMap->u16RecFullBlkY[1] = *(uint16 *)((int)pvVar12 + 0xc6);
        }
        else
        {
            pstFrameParam->pstRecBufMap->u16RecFullBlkX[1] = 0x3ff;
            pstFrameParam->pstRecBufMap->u16RecFullBlkY[1] = 0x3ff;
        }
    }
    iVar4 = ((int)(0xed4e000) / (int)((u32)pstSeqParam->stResParam.u16EncWidth));
    uVar2 = ((int)(iVar4) / (int)((u32)pstSeqParam->stResParam.u16EncHeight));
    uVar10 = *(int *)((int)pvVar12 + 0x7c) - *(int *)((int)pvVar12 + 0x9c);
    lVar1 = (u64)uVar10 * (u64)uVar2;
    local_2c = (int)((u64)lVar1 >> 0x20);
    local_30 = (u32)lVar1;
    uVar16 = ((u64)((((u64)(u32)((uVar10 * ((int)uVar2 >> 0x1f) + local_2c) * 0x10 | local_30 >> 0x1c) << 32) | (u32)(local_30 << 4))) / (u64)(1000000));
    if (pstSeqParam->u8PreLoadEnable == 0)
    {
        uVar10 = 0;
    }
    else
        uVar10 = 0x168;
    uVar14 = (uint32)(uVar16 + uVar10);
    uVar11 = *(int *)((int)pvVar12 + 0x78) + *(int *)((int)pvVar12 + 0x90);
    lVar1 = (u64)uVar11 * (u64)uVar2;
    uVar3 = (u32)lVar1;
    uVar13 = uVar3 << 4;
    uVar2 = (uVar11 * ((int)uVar2 >> 0x1f) + (int)((u64)lVar1 >> 0x20)) * 0x10 | uVar3 >> 0x1c;
    v1 = ((u64)((((u64)(u32)(uVar2) << 32) | (u32)(uVar13))) / (u64)(1000000));
    *(uint32 *)&pstFrmDoneInfo->u64TotalEmi = uVar14;
    *(int *)((int)&pstFrmDoneInfo->u64BsEmi + 4) = (int)(v1 >> 0x20);
    *(int *)((int)&pstFrmDoneInfo->u64TotalEmi + 4) = (int)((uVar16 + uVar10) >> 0x20);
    *(int *)&pstFrmDoneInfo->u64BsEmi = (int)v1;
    if (pstFrameParam->u16Poc != 0)
        pstFrmDoneInfo->u32Bw = uVar14;
    bVar15 = uVar2 == 0;
    if (uVar2 == 0)
        bVar15 = uVar13 < 1000000;
    if (!bVar15)
        VenLogW("chn %d bs emi %llu\n",(u32)pstSeqParam->u8CtxId,v1);
    v2 = HalVencDpbDoneFrame(pstSeqParam,pstFrameParam,pstFrmDoneInfo);
    if (v2 != E_CODEC_RET_SUCCESS)
        VenLogE("%s %d. HalVencDpbDoneFrame fail %d, poc=%d\n","hal_mfe_ops.c",0x2a5,v2, (u32)pstFrameParam->u16Poc);
    return v2;
}

E_CODEC_RET HalMfeOpsStreamOn(void *pVencOps)
{
    E_CODEC_RET v2;
    ST_HalMfeOps *pstMfeOps = pVencOps;

    v2 = HalVencDpbInit(pstMfeOps->pstSeqParam);
    if (v2 == E_CODEC_RET_SUCCESS)
    {
        _HalMfeOpsGenScalingList(pstMfeOps);
    }
    else
        VenLogE("%s %d. dpb stream on fail %d\n","hal_mfe_ops.c",0x2b5,v2);
    return v2;
}

E_CODEC_RET HalMfeOpsRelease(void *pVencOps)
{
    ST_HalMfeOps *pstMfeOps = pVencOps;

    if (!pstMfeOps)
    {
        VenLogE("[%s_%d]release with pstMfeOps = NULL\n", __FUNCTION__, 0x2c8);
        return E_CODEC_RET_FAIL;
    }

    VEN_MEM_FREE(pstMfeOps, 811);

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeOpsAcquire(void **ppVencOps, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    u32 *p0;
    uint32 uVar1;
    uint32 uVar2;
    u32 uVar3;

    p0 = CamOsMemCalloc(1,0x110);
    if (p0 == NULL)
    {
        CamOsPrintf("[%s:%u] MemAlloc ERR\n","HalMfeOpsAcquire",0x2dd);
        VenLogE("[%s_%d]memory alloc pstMfeOps fail\n","HalMfeOpsAcquire",0x2e0);
    }
    else
    {
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
        CamOsMemset(p0,0,0x110);
        *p0 = (u32)pstSeqParam;
        p0[1] = (u32)pstFrameParam;
        HalMfeSyntaxInit((ST_HalMfeEncSyntax *)(p0 + 2));
        uVar1 = p0[0x2f];
        uVar2 = p0[0x30];
        uVar3 = p0[0x31];
        *(u32 *)&pstSeqParam->stAv1eVui = p0[0x2e];
        pstSeqParam->stAv1eVui.stAv1eTimingInfo.u32NumUnintsInDisplayTick = uVar1;
        pstSeqParam->stAv1eVui.stAv1eTimingInfo.u32TimeScale = uVar2;
        *(u32 *)&pstSeqParam->stAv1eVui.stAv1eTimingInfo.s8EqualPictureInterval = uVar3;
        uVar3 = p0[0x33];
        uVar1 = p0[0x34];
        pstSeqParam->stAv1eVui.stAv1eTimingInfo.u32NumTicksPerPictureMinus1 = p0[0x32];
        *(u32 *)((int)&pstSeqParam->stAv1eVui + 0x14) = uVar3;
        pstSeqParam->stAv1eVui.stBufferModel.u32NumUnitsInDecodingTick = uVar1;
        *ppVencOps = p0;
    }
    return (u32)(p0 == NULL);
}

