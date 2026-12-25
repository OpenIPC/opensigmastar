#include "inc/hal_mfe_ops.h"

#include "../../../../common/inc/hal_math.h"
#include "../../../../common/inc/hal_vcodec_common.h"
#include "../../inc/hal_venc_rc.h"
#include "../../inc/reg/reg_dumpreg.h"
#include "../venc/inc/hal_venc_dpb.h"
#include "../venc/inc/hal_venc_ops.h"
#include "cam_os_wrapper.h"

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

static uint8 g_u8AvcScalingListIntra4x4Luma[16] = {
    16, 16, 20, 28,
    16, 20, 28, 32,
    20, 28, 32, 37,
    28, 32, 37, 42,
};

static uint8 g_u8AvcScalingListInter4x4Luma[16] = {
    16, 16, 20, 24,
    16, 20, 24, 27,
    20, 24, 27, 30,
    24, 27, 30, 34,
};

static uint8 g_u8AvcScalingListIntra4x4Chroma[16] = {
    16, 16, 20, 28,
    16, 20, 28, 32,
    20, 28, 32, 37,
    28, 32, 37, 42,
};

static uint8 g_u8AvcScalingListInter4x4Chroma[16] = {
    16, 16, 20, 24,
    16, 20, 24, 27,
    20, 24, 27, 30,
    24, 27, 30, 34,
};

static uint8 g_u8AvcScalingListIntra8x8Luma[64] = {
    10, 12, 14, 16, 18, 23, 25, 27,
    12, 13, 16, 18, 23, 25, 27, 29,
    14, 16, 18, 23, 25, 27, 29, 31,
    16, 18, 23, 25, 27, 29, 31, 33,
    18, 23, 25, 27, 29, 31, 33, 36,
    23, 25, 27, 29, 31, 33, 36, 38,
    25, 27, 29, 31, 33, 36, 38, 40,
    27, 29, 31, 33, 36, 38, 40, 42,
};

static uint8 g_u8AvcScalingListInter8x8Luma[64] = {
    11, 13, 15, 17, 19, 21, 22, 24,
    13, 13, 17, 19, 21, 22, 24, 25,
    15, 17, 19, 21, 22, 24, 25, 27,
    17, 19, 21, 22, 24, 25, 27, 28,
    19, 21, 22, 24, 25, 27, 28, 30,
    21, 22, 24, 25, 27, 28, 30, 32,
    22, 24, 25, 27, 28, 30, 32, 33,
    24, 25, 27, 28, 30, 32, 33, 35,
};

static const uint8 g_u8AvcMatrix8x8HwScanOrder[36] = {
    0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12,
    13, 14, 15, 18, 19, 20, 21, 22, 23, 27, 28, 29,
    30, 31, 36, 37, 38, 39, 45, 46, 47, 54, 55, 63,
};

static const uint8 g_u8AvcMatrix4x4HwScanOrder[10] = {
    0, 1, 2, 3, 5, 6, 7, 10, 11, 15,
};

static uint16 _HalMfeOpsPutData(ST_HalMfeOps *pstMfeOps)
{
    uint16                u16Len              = 0;
    ST_HalSeqParam       *pstSeqParam         = pstMfeOps->pstSeqParam;
    ST_HalFrameParam     *pstFrameParam       = pstMfeOps->pstFrameParam;
    ST_HalMfeEncSyntax *pstHalMfeEncSyntax = &pstMfeOps->stHalMfeEncSyntax;
    uint8                *pDestBuf            = pstSeqParam->stHeaderBuf.pVirtAddr;
    uint32                u32HeaderByteLen;
    uint8                 u8ReEncodeEnable    = pstSeqParam->stFrmThrParam.u32IFrmSizeThr || pstSeqParam->stFrmThrParam.u32PFrmSizeThr;
    int32                 i;

    if (pstFrameParam->u16Poc == 0)
    {
        if (pstHalMfeEncSyntax->u16SpsPpsHeaderLen)
        {
            u32HeaderByteLen = pstHalMfeEncSyntax->u16SpsPpsHeaderLen >> 3;
            CamOsMemcpy(pDestBuf, pstHalMfeEncSyntax->u8SpsPpsHeaderBuf, u32HeaderByteLen);
            pDestBuf += u32HeaderByteLen;
        }
        else
        {
            VenLogW("%s %d. headerlen is 0\n", VENC_FILE_NAME, 129);
        }

        u16Len = pstHalMfeEncSyntax->u16SpsPpsHeaderLen;
    }

    if (pstSeqParam->s16UserDataSize > 0)
    {
        u32HeaderByteLen = pstSeqParam->s16UserDataSize;
        if ((u16Len >> 3) + u32HeaderByteLen > pstSeqParam->stHeaderBuf.u32Size)
        {
            VenLogE("mfe stHeaderBuf add user data buffer overflow(%d,%d,%d)", u16Len, u32HeaderByteLen, pstSeqParam->stHeaderBuf.u32Size);
            return 0;
        }

        CamOsMemcpy(pDestBuf, pstSeqParam->pUserData, u32HeaderByteLen);
        pDestBuf += u32HeaderByteLen;
        u16Len += pstSeqParam->s16UserDataSize << 3;
        pstSeqParam->s16UserDataSize = 0;
        pstSeqParam->s16UserDataCnt  = 0;
    }

    u32HeaderByteLen = pDestBuf - (uint8 *)pstSeqParam->stHeaderBuf.pVirtAddr;

    if (pstHalMfeEncSyntax->u8SliceHeaderLen)
    {
        CamOsMemcpy(pDestBuf, pstHalMfeEncSyntax->u8SliceHeaderBuf, (pstHalMfeEncSyntax->u8SliceHeaderLen + 7) >> 3);
        u16Len += pstHalMfeEncSyntax->u8SliceHeaderLen;
    }
    else
    {
        VenLogW("%s %d. the size of slice header is 0. poc %d\n", VENC_FILE_NAME, 162, pstFrameParam->u16Poc);
        u16Len = 0;
    }

    if (u8ReEncodeEnable)
    {
        for (i = 0; i < 4; i++)
        {
            uint8 *pu8ReEncodeBuf = pstSeqParam->stReEncodeDumpBuf[i].pVirtAddr;
            uint16 u16ReEncodeLen = u16Len - pstHalMfeEncSyntax->u8SliceHeaderLen;

            CamOsMemcpy(pu8ReEncodeBuf, pstSeqParam->stHeaderBuf.pVirtAddr, u32HeaderByteLen);
            if (pstHalMfeEncSyntax->u8ReEncodeSliceHeaderLen[i])
            {
                CamOsMemcpy(pu8ReEncodeBuf + u32HeaderByteLen, pstHalMfeEncSyntax->u8ReEncodeSliceHeaderBuf[i],
                            (pstHalMfeEncSyntax->u8ReEncodeSliceHeaderLen[i] + 7) >> 3);
                u16ReEncodeLen += pstHalMfeEncSyntax->u8ReEncodeSliceHeaderLen[i];
            }
            else
            {
                VenLogW("%s %d. the size of re-encode slice header is 0. poc %d\n", VENC_FILE_NAME, 187, pstFrameParam->u16Poc);
            }

            pstFrameParam->u16ReEncodeHeaderLen[i] = u16ReEncodeLen;
        }
    }

    return u16Len;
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
    reg_reg_ven0   *pstRegVen0  = &pstHwReg->stRegVen0;
    reg_reg_ven1   *pstRegVen1  = &pstHwReg->stRegVen1;
    reg_reg_avc    *pstRegAvc   = &pstHwReg->stRegAvc;
    ST_HalResParam *pstResParam = &pstSeqParam->stResParam;
    int16           s16BlkCnt;

    pstRegVen0->reg_ven_header_init_adr      = VEN_ADDR_LOW(pstSeqParam->stHeaderBuf.u64PhyAddr);
    pstRegVen0->reg_ven_header_init_len_min1 = pstFrameParam->u16HeaderLen - 1;
    pstRegVen0->reg_ven_header_init_en       = 1;
    if (pstSeqParam->stProfileFeature.u8EntropyMode == 1 || pstFrameParam->u16HeaderLen % 8 == 0)
    {
        pstRegVen0->reg_ven_header_bit_len_rbsp = pstFrameParam->u16HeaderLen - VEN_HEADER_EMULATION_BITS;
    }
    else
    {
        pstRegVen0->reg_ven_header_bit_len_rbsp = pstFrameParam->u16HeaderLen / 8 * 8 + 8 - VEN_HEADER_EMULATION_BITS;
    }

    pstRegVen0->reg_ven_curr_poc     = pstFrameParam->u16Poc;
    pstRegVen0->reg_ven_curr_ref_poc = pstFrameParam->u16Poc ? pstFrameParam->u16Poc - 1 : 0;
    pstRegVen0->reg_ven_col_poc      = pstRegVen0->reg_ven_curr_ref_poc;
    pstRegVen0->reg_ven_col_ref_poc  = pstRegVen0->reg_ven_col_poc ? pstRegVen0->reg_ven_col_poc - 1 : 0;

    pstRegAvc->reg_avc_odd_1st_mb_force_nonskip = !pstFrameParam->u8ForceSkip;

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ)
    {
        pstRegVen0->reg_ven_enc_mode                = 2;
        pstRegVen0->reg_ven_is_fix_qp               = 0;
        pstRegVen0->reg_ven_enc_width               = (pstResParam->u16EncWidth + 15) / 16 * 2;
        pstRegVen0->reg_ven_enc_height              = (pstResParam->u16EncHeight + 15) / 16 * 2;
        pstRegVen0->reg_ven_loop1_cnt               = 2;
        pstRegVen0->reg_ven_tmv_r_start_addr        = 0;
        pstRegVen0->reg_ven_tmv_w_start_addr        = 0;
        pstRegVen0->reg_ven_tmv_buf_r_en            = 0;
        pstRegVen0->reg_ven_tmv_buf_w_en            = 0;
        pstRegAvc->reg_avc_transform_8x8_mode_flag  = pstSeqParam->stProfileFeature.u8Transform8x8Flag;
        pstRegAvc->reg_avc_entropy_coding_mode_flag = pstSeqParam->stProfileFeature.u8EntropyMode;
        pstRegVen0->reg_ven_prmd_en                 = 0;
        pstRegVen1->reg_ven_dump_en |= VEN_DUMP_PMV;
        pstRegVen1->reg_ven_rsv_dump2_start_addr = VEN_ADDR_LOW(pstSeqParam->stPmvBufInfo.u64PhyAddr);
        pstRegVen0->reg_ven_dtcm6_init_emi_adr   = VEN_ADDR_LOW(pstSeqParam->stPmvBufInfo.u64PhyAddr);
        pstRegVen0->reg_ven_dtcm6_init_mem_adr   = VEN_DTCM_PMV_ADDR;
        pstRegVen1->reg_ven_rsv_dump2_buf_len_m1 = (pstSeqParam->stPmvBufInfo.u32Size >> 12) - 1;
        pstRegVen0->dtcm6_init_2                 = VEN_DTCM_PMV_INIT;
    }

    s16BlkCnt = ((pstResParam->u16EncWidth + 31u) / 32) * ((pstResParam->u16EncHeight + 31u) / 32);
    pstRegVen0->reg_ven_loop0_cnt = pstFrameParam->u8OutputYuv == 1 && pstFrameParam->u8OutputEs == 0 ? s16BlkCnt - 1 : s16BlkCnt - 9;

    if (!pstFrameParam->pstRefBufMap
        || (pstFrameParam->pstRefBufMap->u16RecFullBlkY[0] == VEN_REF_FULL_BLK_NONE
            && pstFrameParam->pstRefBufMap->u16RecFullBlkY[1] == VEN_REF_FULL_BLK_NONE))
    {
        pstRegVen0->reg_ven_ref_buf_reduce_blk_y = VEN_REF_FULL_BLK_NONE;
        pstRegVen0->reg_ven_ref_buf_reduce_en    = 0;
    }
    else
    {
        uint16 u16ReduceBlkY = HalVcodecMathIntMin(pstFrameParam->pstRefBufMap->u16RecFullBlkY[0], pstFrameParam->pstRefBufMap->u16RecFullBlkY[1]);

        u16ReduceBlkY                            = u16ReduceBlkY > 2 ? u16ReduceBlkY - 2 : 0;
        pstRegVen0->reg_ven_ref_buf_reduce_blk_y = u16ReduceBlkY;
        pstRegVen0->reg_ven_ref_buf_reduce_en    = 1;
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalMfeOpsMcgCfg(ST_HalMfeOps *pstMfeOps, ST_HalVencHwReg *pstHwReg)
{
    reg_reg_ven0     *pstRegVen0  = &pstHwReg->stRegVen0;
    reg_reg_ven1     *pstRegVen1  = &pstHwReg->stRegVen1;
    reg_reg_avc      *pstRegAvc   = &pstHwReg->stRegAvc;
    ST_HalSeqParam   *pstSeqParam = pstMfeOps->pstSeqParam;
    ST_HalVcodecMcg  *pstMcg      = &pstSeqParam->stMcg;

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ)
    {
        pstMcg->u32VenCtrlRiscClkEnInit     = 1;
        pstMcg->u32VenEmiClkEnInit          = 1;
        pstMcg->u32VenCurClkEnInit          = 1;
        pstMcg->u32VenPrmdClkEnInit         = 1;
        pstMcg->u32VenFsppClkEnInit         = 1;
        pstMcg->u32VenIntraClkEnInit        = 1;
        pstMcg->u32VenIntraHevcClkEnInit    = 0;
        pstMcg->u32VenIntraAvcClkEnInit     = 1;
        pstMcg->u32VenIntraAv1ClkEnInit     = 0;
        pstMcg->u32VenIntraHevcAv1ClkEnInit = 0;
        pstMcg->u32VenMdClkEnInit           = 1;
        pstMcg->u32VenMdHevcClkEnInit       = 0;
        pstMcg->u32VenMdAvcClkEnInit        = 1;
        pstMcg->u32VenMdAv1ClkEnInit        = 0;
        pstMcg->u32VenMdHevcAv1ClkEnInit    = 0;
        pstMcg->u32VenBsClkEnInit           = 1;
        pstMcg->u32VenBsCabacClkEnInit      = pstRegAvc->reg_avc_entropy_coding_mode_flag;
        pstMcg->u32VenBsCavlcClkEnInit      = !pstRegAvc->reg_avc_entropy_coding_mode_flag;
        pstMcg->u32VenBsHevcClkEnInit       = 0;
        pstMcg->u32VenBsAvcClkEnInit        = 1;
        pstMcg->u32VenBsAv1ClkEnInit        = 0;
        pstMcg->u32VenLfClkEnInit           = 1;
        pstMcg->u32VenLfHevcClkEnInit       = 0;
        pstMcg->u32VenLfAv1ClkEnInit        = 0;
        pstMcg->u32VenLfHevcAv1ClkEnInit    = 1;
        pstMcg->u32VenRateClkEnInit         = 1;
        pstMcg->u32VenRateHevcAvcClkEnInit  = 1;
        pstMcg->u32VenRateAvcClkEnInit      = 1;
        pstMcg->u32VenRateAv1ClkEnInit      = 0;
        pstMcg->u32VenDumpClkEnInit         = 1;
        pstMcg->u32VenDumpRiscvClkEnInit    = 1;
        pstMcg->u32VenTraceClkEnInit        = 1;
        pstMcg->u32VenMcClkEnInit           = 1;
        pstMcg->u32VenMcHevcClkEnInit       = 0;
        pstMcg->u32VenSadClkEnInit          = 1;
        pstMcg->u32VenDebugEnInit           = 1;
    }

    pstMcg->u32VenTmvClkEnInit        = pstRegVen0->reg_ven_tmv_buf_r_en;
    pstMcg->u32VenRefClkEnInit        = pstRegVen0->reg_ven_ref_en;
    pstMcg->u32VenRefSramClkEnInit    = pstRegVen0->reg_ven_ref_en;
    pstMcg->u32VenSadldClkEnInit      = pstRegVen0->reg_ven_ref_en;
    pstMcg->u32VenSseldClkEnInit      = pstRegVen1->reg_ven_sse_load_en;
    pstMcg->u32VenLastgopldClkEnInit  = pstRegVen1->reg_ven_gop_load_en;
    pstMcg->u32VenCurFaceClkEnInit    = pstRegVen0->reg_ven_ref_en;
    pstMcg->u32VenSadRefldClkEnInit   = pstRegVen1->reg_ven_sad_r_en;
    pstMcg->u32VenInterFrameClkEnInit = pstRegVen0->reg_ven_inter_frame_en;
    pstMcg->u32VenRefBlockClkEnInit   = pstRegVen0->reg_ven_ref_block_en;

    if (pstMfeOps->pstFrameParam->u16Poc == 0)
    {
        pstMcg->u32VenImePmeFmeClkEnInit = 0;
        pstMcg->u32VenMdInterClkEnInit   = 0;
    }
    else
    {
        pstMcg->u32VenImePmeFmeClkEnInit = 1;
        pstMcg->u32VenMdInterClkEnInit   = 1;
    }

    pstRegVen0->reg_ven_clk_set_0 = pstMcg->u32ClkSet0;
    pstRegVen0->reg_ven_clk_set_1 = pstMcg->u32ClkSet1;

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeOpsEncBuf(void *pVencOps, void *pstRcSeqParam)
{
    E_CODEC_RET           eRet;
    ST_HalMfeOps          *pstMfeOps          = pVencOps;
    ST_HalSeqParam       *pstSeqParam        = pstMfeOps->pstSeqParam;
    ST_HalFrameParam     *pstFrameParam      = pstMfeOps->pstFrameParam;
    ST_HalMfeEncSyntax    *pstHalMfeEncSyntax = &pstMfeOps->stHalMfeEncSyntax;
    int8                  s8CurRpsIdx;

    if (pstFrameParam->u8EncHeaderFlag == 1)
    {
        eRet = HalMfeSyntaxSeqCfg(pstHalMfeEncSyntax, pstSeqParam);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            VenLogE("%s %d. encode header fail %d\n", VENC_FILE_NAME, 385, eRet);
            return eRet;
        }

        pstMfeOps->pstFrameParam->u8EncHeaderFlag = 0;
    }

    eRet = HalVencDpbManaOneFrame(pstMfeOps->pstSeqParam, pstMfeOps->pstFrameParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. HalVencDpbManaOneFrame fail %d, poc=%d\n", VENC_FILE_NAME, 393, eRet, pstFrameParam->u16Poc);
        return eRet;
    }

    eRet = HalVencRcFire(pstSeqParam, pstFrameParam, pstRcSeqParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. HalVencRcFire fail\n", VENC_FILE_NAME, 400);
        return eRet;
    }

    if (pstSeqParam->u8LongTermFlag)
    {
        s8CurRpsIdx = pstFrameParam->stCurFrameRpsInfo.s8CurRpsIdx;
        if (s8CurRpsIdx != -1)
        {
            if (HalMfeSyntaxIsStRefLt(pstFrameParam, &pstSeqParam->stDpbRps.stLongTerm, &pstSeqParam->stDpbRps.stShortTerm[s8CurRpsIdx]) == 1)
            {
                pstFrameParam->stCurFrameRpsInfo.u8RefLongterm = 1;
            }
        }
    }

    if (pstMfeOps->pstFrameParam->u16Poc)
    {
        eRet = HalMfeSyntaxEncodeReorderRef(pstSeqParam, pstFrameParam, pstHalMfeEncSyntax);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            VenLogE("%s %d. avc reorder ref list fail %d, poc=%d\n", VENC_FILE_NAME, 418, eRet, pstFrameParam->u16Poc);
            return eRet;
        }

        eRet = HalMfeSyntaxEncodeMmco(pstSeqParam, pstFrameParam, pstHalMfeEncSyntax);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            VenLogE("%s %d. avc encode mmco fail %d, poc=%d\n", VENC_FILE_NAME, 423, eRet, pstFrameParam->u16Poc);
            return eRet;
        }
    }
    else
    {
        CamOsMemset(pstHalMfeEncSyntax->stSliceHeader.stMmcoInfo, 0, sizeof(pstHalMfeEncSyntax->stSliceHeader.stMmcoInfo[0]));
    }

    eRet = HalMfeSyntaxEncSliceHeader(pstHalMfeEncSyntax, pstSeqParam, pstFrameParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. syntax encode frame fail %d, poc=%d\n", VENC_FILE_NAME, 434, eRet, pstFrameParam->u16Poc);
        return eRet;
    }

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
    E_CODEC_RET       eRet;
    ST_HalMfeOps       *pstMfeOps     = pVencOps;
    ST_HalSeqParam   *pstSeqParam   = pstMfeOps->pstSeqParam;
    ST_HalFrameParam *pstFrameParam = pstMfeOps->pstFrameParam;
    ST_DumpReg       *pstDumpReg    = pstSeqParam->stDumpRegMapBuf.pVirtAddr;

    pstFrmDoneInfo->s32BitStreamSize  = pstDumpReg->reg_ven_bsp_bit_cnt;
    pstFrmDoneInfo->u32DpbLastAddr[0] = pstDumpReg->reg_ven_rec_y_last_addr;
    pstFrmDoneInfo->u32DpbLastAddr[1] = pstDumpReg->reg_ven_rec_c_last_addr;
    pstFrmDoneInfo->u32IfcLastAddr[0] = pstDumpReg->reg_ven_rec_y_header_last_addr;
    pstFrmDoneInfo->u32IfcLastAddr[1] = pstDumpReg->reg_ven_rec_c_header_last_addr;
    pstFrmDoneInfo->s64Sse            = ((uint64)pstDumpReg->reg_ven_fm_sse_h << 32) | pstDumpReg->reg_ven_fm_sse_l;
    pstFrmDoneInfo->u32AccQp          = pstDumpReg->reg_ven_fm_acc_qp;
    pstFrmDoneInfo->u32AvgQp          = pstDumpReg->reg_ven_avg_qp;
    pstFrmDoneInfo->u32SkipAccQp      = pstDumpReg->reg_ven_skip_acc_qp;
    pstFrmDoneInfo->u32AccGmb         = pstDumpReg->reg_ven_fm_acc_gmb;
    pstFrmDoneInfo->u32SkipCnt        = (pstDumpReg->reg_ven_fm_skip_cnt_high << 4) | pstDumpReg->reg_ven_fm_skip_cnt_low;

    pstFrmDoneInfo->u32Intra32x32Count = 0;
    pstFrmDoneInfo->u32Intra16x16Count = pstDumpReg->reg_avc_intra16_cnt;
    pstFrmDoneInfo->u32Intra8x8Count   = pstDumpReg->reg_avc_intra8_cnt << 2;
    pstFrmDoneInfo->u32Intra4x4Count   = pstDumpReg->reg_avc_intra4_cnt << 4;
    pstFrmDoneInfo->u32Inter32x32Count = 0;
    pstFrmDoneInfo->u32Inter16x16Count = pstDumpReg->reg_avc_inter16tu4_cnt + pstDumpReg->reg_avc_inter16tu8_cnt;
    pstFrmDoneInfo->u32Inter8x8Count   = (pstDumpReg->reg_avc_inter8tu4_cnt + pstDumpReg->reg_avc_inter8tu8_cnt) << 2;
    pstFrmDoneInfo->u32SkipCount       = pstDumpReg->reg_avc_skip_cnt;
    pstFrmDoneInfo->u32IntraCount      = pstDumpReg->reg_avc_intra16_cnt + pstDumpReg->reg_avc_intra8_cnt + pstDumpReg->reg_avc_intra4_cnt;
    pstFrmDoneInfo->u32InterCount      = pstDumpReg->reg_avc_inter16tu4_cnt + pstDumpReg->reg_avc_inter16tu8_cnt + pstDumpReg->reg_avc_inter8tu4_cnt
                                    + pstDumpReg->reg_avc_inter8tu8_cnt;
    pstFrmDoneInfo->u32MergeCount      = 0;

    pstFrmDoneInfo->u16BspCrc = pstDumpReg->reg_ven_avc_bsp_crc;
    pstFrmDoneInfo->s32BitStreamSize += pstFrmDoneInfo->u32TotalAddBufferSize;

    pstFrameParam->u32RecYsize  = VEN_ALIGN_64(pstDumpReg->reg_ven_rec_y_data_size << 4);
    pstFrameParam->u32RecUvsize = VEN_ALIGN_64(pstDumpReg->reg_ven_rec_c_data_size << 4);

    if (pstFrameParam->pstRecBufMap)
    {
        if (pstDumpReg->rec_buf_status & 2)
        {
            pstFrameParam->pstRecBufMap->u16RecFullBlkX[0] = pstDumpReg->reg_ven_rec_y_buf_full_blk_x;
            pstFrameParam->pstRecBufMap->u16RecFullBlkY[0] = pstDumpReg->reg_ven_rec_y_buf_full_blk_y;
        }
        else
        {
            pstFrameParam->pstRecBufMap->u16RecFullBlkX[0] = VEN_REF_FULL_BLK_NONE;
            pstFrameParam->pstRecBufMap->u16RecFullBlkY[0] = VEN_REF_FULL_BLK_NONE;
        }

        if (pstDumpReg->rec_buf_status & 1)
        {
            pstFrameParam->pstRecBufMap->u16RecFullBlkX[1] = pstDumpReg->reg_ven_rec_c_buf_full_blk_x;
            pstFrameParam->pstRecBufMap->u16RecFullBlkY[1] = pstDumpReg->reg_ven_rec_c_buf_full_blk_y;
        }
        else
        {
            pstFrameParam->pstRecBufMap->u16RecFullBlkX[1] = VEN_REF_FULL_BLK_NONE;
            pstFrameParam->pstRecBufMap->u16RecFullBlkY[1] = VEN_REF_FULL_BLK_NONE;
        }
    }

    pstFrmDoneInfo->u16SadResult[0]  = pstDumpReg->reg_ven_sad_result[0];
    pstFrmDoneInfo->u16SadResult[1]  = pstDumpReg->reg_ven_sad_result[1];
    pstFrmDoneInfo->u16SadResult[2]  = pstDumpReg->reg_ven_sad_result[2];
    pstFrmDoneInfo->u16SadResult[3]  = pstDumpReg->reg_ven_sad_result[3];
    pstFrmDoneInfo->u16SadResult[4]  = pstDumpReg->reg_ven_sad_result[4];
    pstFrmDoneInfo->u16SadPercent[0] = pstDumpReg->reg_ven_sad_percent[0];
    pstFrmDoneInfo->u16SadPercent[1] = pstDumpReg->reg_ven_sad_percent[1];
    pstFrmDoneInfo->u16SadPercent[2] = pstDumpReg->reg_ven_sad_percent[2];
    pstFrmDoneInfo->u16SadPercent[3] = pstDumpReg->reg_ven_sad_percent[3];
    pstFrmDoneInfo->u16SadPercent[4] = pstDumpReg->reg_ven_sad_percent[4];
    pstFrmDoneInfo->u32SadLastAddr   = pstDumpReg->reg_ven_sad_last_addr;

    {
        ST_HalResParam  *pstResParam   = &pstSeqParam->stResParam;
        ST_HalVencHwReg *pstHwReg      = pstSeqParam->stRegMapBuf.pVirtAddr;
        reg_reg_ven0    *pstRegVen0    = &pstHwReg->stRegVen0;
        reg_reg_ven1    *pstRegVen1    = &pstHwReg->stRegVen1;
        ST_HalFixedBw   *pstFixedBw    = &pstSeqParam->stFixedBw;
        int32            s32MultiRes   = VEN_BW_PIXEL_RATE / pstResParam->u16EncWidth / pstResParam->u16EncHeight;
        uint64           u64BsEmi      = (uint64)(pstDumpReg->bs2emi_w1_data_count + pstDumpReg->emi2bs_r1_data_count) * s32MultiRes * 16 / VEN_BW_UNIT;
        uint64           u64TotalEmi   = (pstDumpReg->emi2ref_r0_data_count + pstDumpReg->emi2ref_r1_data_count) * 16;
        int32            s32StreamSize = pstFrmDoneInfo->s32BitStreamSize / 8;

        if (pstRegVen0->reg_ven_rec_buf_w_en)
        {
            u64TotalEmi += VEN_RING_USED(pstDumpReg->reg_ven_rec_y_last_addr, pstRegVen0->reg_ven_rec_y_ring_start,
                                         pstRegVen0->reg_ven_rec_y_start_addr, pstRegVen0->reg_ven_rec_y_ring_end)
                           * 16;
            u64TotalEmi += VEN_RING_USED(pstDumpReg->reg_ven_rec_c_last_addr, pstRegVen0->reg_ven_rec_c_ring_start,
                                         pstRegVen0->reg_ven_rec_c_start_addr, pstRegVen0->reg_ven_rec_c_ring_end)
                           * 16;
        }

        if (pstRegVen0->reg_ven_rec_buf_w_en && pstRegVen0->reg_ven_rec_fbc_en)
        {
            u64TotalEmi += VEN_RING_USED(pstDumpReg->reg_ven_rec_y_header_last_addr, pstRegVen0->reg_ven_rec_y_header_ring_start,
                                         pstRegVen0->reg_ven_rec_y_header_start_addr, pstRegVen0->reg_ven_rec_y_header_ring_end)
                           * 16;
            u64TotalEmi += VEN_RING_USED(pstDumpReg->reg_ven_rec_c_header_last_addr, pstRegVen0->reg_ven_rec_c_header_ring_start,
                                         pstRegVen0->reg_ven_rec_c_header_start_addr, pstRegVen0->reg_ven_rec_c_header_ring_end)
                           * 16;
        }

        u64TotalEmi += pstFixedBw->u32FixedRead;

        if (pstRegVen0->reg_ven_sad_ld_en
            && (pstSeqParam->stSadInfo.u8HScaleFactor != 4 || pstSeqParam->stSadInfo.u8VScaleFactor != 4 || !pstRegVen0->reg_ven_pme_en))
        {
            u64TotalEmi += pstFixedBw->u32SadRead;
        }

        if (pstRegVen1->reg_ven_sad_r_en)
        {
            u64TotalEmi += pstFixedBw->u32SadRefRead;
        }

        if (pstRegVen1->reg_ven_sad_w_en)
        {
            u64TotalEmi += pstFixedBw->u32SadWrite;
        }

        if (pstRegVen1->reg_ven_gop_load_en)
        {
            u64TotalEmi += pstFixedBw->u32GopFlagRead;
        }

        if (pstRegVen1->reg_ven_gop_dump_en)
        {
            u64TotalEmi += pstFixedBw->u32GopFlagWrite;
        }

        if (pstRegVen1->reg_ven_sse_load_en)
        {
            u64TotalEmi += pstFixedBw->u32SseRead;
        }

        if (pstRegVen1->reg_ven_dump_en & VEN_DUMP_SSE)
        {
            u64TotalEmi += pstFixedBw->u32SseWrite;
        }

        pstFrmDoneInfo->u64TotalEmi = u64TotalEmi * s32MultiRes / VEN_BW_UNIT + (uint64)((int64)s32MultiRes * s32StreamSize) / VEN_BW_UNIT;
        pstFrmDoneInfo->u64BsEmi    = u64BsEmi;

        if (pstFrameParam->u16Poc)
        {
            pstFrmDoneInfo->u32Bw = pstFrmDoneInfo->u64TotalEmi;
        }

        if (u64BsEmi)
        {
            VenLogW("chn %d bs emi %llu\n", pstSeqParam->u8CtxId, u64BsEmi);
        }
    }

    eRet = HalVencDpbDoneFrame(pstSeqParam, pstFrameParam, pstFrmDoneInfo);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. HalVencDpbDoneFrame fail %d, poc=%d\n", VENC_FILE_NAME, 772, eRet, pstFrameParam->u16Poc);
    }

    return eRet;
}

E_CODEC_RET HalMfeOpsStreamOn(void *pVencOps)
{
    E_CODEC_RET     eRet;
    ST_HalMfeOps     *pstMfeOps   = pVencOps;
    ST_HalSeqParam *pstSeqParam = pstMfeOps->pstSeqParam;

    eRet = HalVencDpbInit(pstSeqParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. dpb stream on fail %d\n", VENC_FILE_NAME, 788, eRet);
        return eRet;
    }

    _HalMfeOpsGenScalingList(pstMfeOps);
    HalVencOpsCalcFixedBw(pstSeqParam);

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeOpsRelease(void *pVencOps)
{
    ST_HalMfeOps *pstMfeOps = pVencOps;

    if (!pstMfeOps)
    {
        VenLogE("[%s_%d]release with pstMfeOps = NULL\n", __FUNCTION__, 808);
        return E_CODEC_RET_FAIL;
    }

    VEN_MEM_FREE(pstMfeOps, 811);

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMfeOpsAcquire(void **ppVencOps, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalMfeOps *pstMfeOps;

    VEN_MEM_ALLOC(pstMfeOps, sizeof(ST_HalMfeOps), 829);
    if (pstMfeOps)
    {
        pstMfeOps->pstSeqParam   = pstSeqParam;
        pstMfeOps->pstFrameParam = pstFrameParam;
        HalMfeSyntaxInit(&pstMfeOps->stHalMfeEncSyntax, pstSeqParam);
        pstSeqParam->stMfeVui = pstMfeOps->stHalMfeEncSyntax.stSps.stVui;

        *ppVencOps = pstMfeOps;

        return E_CODEC_RET_SUCCESS;
    }

    VenLogE("[%s_%d]memory alloc pstMfeOps fail\n", __FUNCTION__, 832);

    return E_CODEC_RET_FAIL;
}
