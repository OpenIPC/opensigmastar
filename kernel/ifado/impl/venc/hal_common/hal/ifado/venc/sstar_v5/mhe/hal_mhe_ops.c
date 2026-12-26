#include "inc/hal_mhe_ops.h"

#include "../../../../common/inc/hal_math.h"
#include "../../../../common/inc/hal_vcodec_common.h"
#include "../../inc/hal_venc_rc.h"
#include "../../inc/reg/reg_dumpreg.h"
#include "../venc/inc/hal_venc_dpb.h"
#include "../venc/inc/hal_venc_ops.h"
#include "cam_os_wrapper.h"

#define VENC_FILE_NAME "hal_mhe_ops.c"

#define VEN_ADDR_LOW(addr)              ((uint32)((addr) >> 4))
#define VEN_ALIGN_64(value)             (((value) + 0x3f) & ~0x3f)
#define VEN_INVERSE_SCALING(value)      (0x800 / (value))
#define VEN_FORWARD_SCALING_LIST_OFFSET 164
#define VEN_HEADER_EMULATION_BITS       0x18
#define VEN_DTCM_PMV_ADDR               0x440
#define VEN_DTCM_PMV_INIT               0x21001f
#define VEN_DUMP_TMV                    0x2
#define VEN_DUMP_SSE                    0x8
#define VEN_DUMP_PMV                    0x4000
#define VEN_REF_FULL_BLK_NONE           0x3ff
#define VEN_BW_PIXEL_RATE               (1920 * 1080 * 120)
#define VEN_BW_UNIT                     1000000ULL

#define VEN_RING_USED(last, ring_start, start, ring_end) \
    ((last) > (start) ? (last) + 1 - (start) : (ring_end) + (last) + 2 - (start) - (ring_start))

static uint8 g_u8HevcScalingListIntra4x4[16] = {
    16, 16, 16, 16,
    16, 16, 16, 16,
    16, 16, 16, 16,
    16, 16, 16, 16,
};

static uint8 g_u8HevcScalingListInter4x4[16] = {
    16, 16, 16, 16,
    16, 16, 16, 16,
    16, 16, 16, 16,
    16, 16, 16, 16,
};

static uint8 g_u8HevcScalingListIntra8x8[64] = {
    16, 16, 16, 16, 17, 18, 21, 24,
    16, 16, 16, 16, 17, 19, 22, 25,
    16, 16, 17, 18, 20, 22, 25, 29,
    16, 16, 18, 21, 24, 27, 31, 36,
    17, 17, 20, 24, 30, 35, 41, 47,
    18, 19, 22, 27, 35, 44, 54, 65,
    21, 22, 25, 31, 41, 54, 70, 88,
    24, 25, 29, 36, 47, 65, 88, 115,
};

static uint8 g_u8HevcScalingListInter8x8[64] = {
    16, 16, 16, 16, 17, 18, 20, 24,
    16, 16, 16, 17, 18, 20, 24, 25,
    16, 16, 17, 18, 20, 24, 25, 28,
    16, 17, 18, 40, 24, 25, 28, 33,
    17, 18, 20, 24, 25, 28, 33, 41,
    18, 20, 24, 25, 28, 33, 41, 54,
    20, 24, 25, 28, 33, 41, 54, 71,
    24, 25, 28, 33, 41, 54, 71, 91,
};

static uint8 g_u8HevcScalingListIntra16x16[64] = {
    16, 16, 16, 17, 19, 22, 25, 29,
    16, 17, 18, 20, 22, 25, 29, 36,
    16, 18, 21, 24, 27, 31, 36, 47,
    17, 20, 24, 30, 35, 41, 47, 65,
    19, 22, 27, 35, 44, 54, 65, 88,
    22, 25, 31, 41, 54, 70, 88, 115,
    25, 29, 36, 47, 65, 88, 115, 140,
    29, 36, 47, 65, 88, 115, 140, 180,
};

static uint8 g_u8HevcScalingListInter16x16[64] = {
    16, 24, 27, 31, 36, 47, 65, 88,
    24, 30, 35, 41, 47, 65, 88, 115,
    27, 35, 44, 54, 65, 88, 115, 150,
    31, 41, 54, 70, 88, 115, 150, 200,
    36, 47, 65, 88, 115, 150, 200, 220,
    47, 65, 88, 115, 150, 200, 220, 230,
    65, 88, 115, 150, 200, 220, 230, 240,
    88, 115, 150, 200, 220, 230, 240, 255,
};

static const uint8 g_u8HevcMatrix8x8HwScanOrder[36] = {
    0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12,
    13, 14, 15, 18, 19, 20, 21, 22, 23, 27, 28, 29,
    30, 31, 36, 37, 38, 39, 45, 46, 47, 54, 55, 63,
};

static const uint8 g_u8HevcMatrix4x4HwScanOrder[10] = {
    0, 1, 2, 3, 5, 6, 7, 10, 11, 15,
};

static uint16 _HalMheOpsPutData(ST_HalMheOps *pstMheOps)
{
    uint16                u16Len              = 0;
    ST_HalSeqParam       *pstSeqParam         = pstMheOps->pstSeqParam;
    ST_HalFrameParam     *pstFrameParam       = pstMheOps->pstFrameParam;
    ST_HalMheEncSyntax *pstHalMheEncSyntax = &pstMheOps->stHalMheEncSyntax;
    uint8                *pDestBuf            = pstSeqParam->stHeaderBuf.pVirtAddr;
    uint32                u32HeaderByteLen;
    uint8                 u8ReEncodeEnable    = pstSeqParam->stFrmThrParam.u32IFrmSizeThr || pstSeqParam->stFrmThrParam.u32PFrmSizeThr;
    int32                 i;

    if (pstFrameParam->u16Poc == 0)
    {
        if (pstHalMheEncSyntax->u16VpsSpsPpsHeaderLen)
        {
            u32HeaderByteLen = pstHalMheEncSyntax->u16VpsSpsPpsHeaderLen >> 3;
            CamOsMemcpy(pDestBuf, pstHalMheEncSyntax->u8VpsSpsPpsHeaderBuf, u32HeaderByteLen);
            pDestBuf += u32HeaderByteLen;
        }
        else
        {
            VenLogW("%s %d. headerlen of intra frame is 0\n", VENC_FILE_NAME, 137);
        }

        u16Len = pstHalMheEncSyntax->u16VpsSpsPpsHeaderLen;
    }

    if (pstSeqParam->s16UserDataSize > 0)
    {
        u32HeaderByteLen = pstSeqParam->s16UserDataSize;
        if ((u16Len >> 3) + u32HeaderByteLen > pstSeqParam->stHeaderBuf.u32Size)
        {
            VenLogE("stHeaderBuf add user data buffer overflow(%d,%d,%d)", u16Len, u32HeaderByteLen, pstSeqParam->stHeaderBuf.u32Size);
            return 0;
        }

        CamOsMemcpy(pDestBuf, pstSeqParam->pUserData, u32HeaderByteLen);
        pDestBuf += u32HeaderByteLen;
        u16Len += pstSeqParam->s16UserDataSize << 3;
        pstSeqParam->s16UserDataSize = 0;
        pstSeqParam->s16UserDataCnt  = 0;
    }

    u32HeaderByteLen = pDestBuf - (uint8 *)pstSeqParam->stHeaderBuf.pVirtAddr;

    if (pstHalMheEncSyntax->u8SliceHeaderLen)
    {
        CamOsMemcpy(pDestBuf, pstHalMheEncSyntax->u8SliceHeaderBuf, pstHalMheEncSyntax->u8SliceHeaderLen >> 3);
        u16Len += pstHalMheEncSyntax->u8SliceHeaderLen;
    }
    else
    {
        VenLogW("%s %d. the size of slice header is 0. poc %d\n", VENC_FILE_NAME, 170, pstFrameParam->u16Poc);
        u16Len = 0;
    }

    if (u8ReEncodeEnable)
    {
        for (i = 0; i < 4; i++)
        {
            uint8 *pu8ReEncodeBuf = pstSeqParam->stReEncodeDumpBuf[i].pVirtAddr;
            uint16 u16ReEncodeLen = u16Len - pstHalMheEncSyntax->u8SliceHeaderLen;

            CamOsMemcpy(pu8ReEncodeBuf, pstSeqParam->stHeaderBuf.pVirtAddr, u32HeaderByteLen);
            if (pstHalMheEncSyntax->u8ReEncodeSliceHeaderLen[i])
            {
                CamOsMemcpy(pu8ReEncodeBuf + u32HeaderByteLen, pstHalMheEncSyntax->u8ReEncodeSliceHeaderBuf[i],
                            pstHalMheEncSyntax->u8ReEncodeSliceHeaderLen[i] >> 3);
                u16ReEncodeLen += pstHalMheEncSyntax->u8ReEncodeSliceHeaderLen[i];
            }
            else
            {
                VenLogW("%s %d. the size of re-encode slice header is 0. poc %d\n", VENC_FILE_NAME, 195, pstFrameParam->u16Poc);
            }

            pstFrameParam->u16ReEncodeHeaderLen[i] = u16ReEncodeLen;
        }
    }

    return u16Len;
}

static E_CODEC_RET _HalMheOpsGenScalingList(ST_HalMheOps *pstMheOps)
{
    ST_HalSeqParam        *pstSeqParam           = pstMheOps->pstSeqParam;
    ST_HalScalingListInfo *pstScalingListInfo    = &pstSeqParam->stScalingListInfo;
    uint8                 *pu8InverseScalingList = pstSeqParam->stScalingListBuf.pVirtAddr;
    uint8                 *pu8ForwardScalingList = pu8InverseScalingList + VEN_FORWARD_SCALING_LIST_OFFSET;
    uint8                  u8Data;
    int                    i;

    if (pstScalingListInfo->u8UserScalinglistEn != 1)
    {
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra4x4_luma, g_u8HevcScalingListIntra4x4, sizeof(g_u8HevcScalingListIntra4x4));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter4x4_luma, g_u8HevcScalingListInter4x4, sizeof(g_u8HevcScalingListInter4x4));
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra8x8_luma, g_u8HevcScalingListIntra8x8, sizeof(g_u8HevcScalingListIntra8x8));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter8x8_luma, g_u8HevcScalingListInter8x8, sizeof(g_u8HevcScalingListInter8x8));
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra16x16_32x32, g_u8HevcScalingListIntra16x16, sizeof(g_u8HevcScalingListIntra16x16));
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter16x16_32x32, g_u8HevcScalingListInter16x16, sizeof(g_u8HevcScalingListInter16x16));
    }

    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra8x8_luma[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter8x8_luma[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra4x4_luma[g_u8HevcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter4x4_luma[g_u8HevcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra16x16_32x32[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList++ = VEN_INVERSE_SCALING(u8Data);
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter16x16_32x32[g_u8HevcMatrix8x8HwScanOrder[i]];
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

static E_CODEC_RET _HalMheOpsMheCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalVencHwReg *pstHwReg)
{
    reg_reg_ven0   *pstRegVen0  = &pstHwReg->stRegVen0;
    reg_reg_ven1   *pstRegVen1  = &pstHwReg->stRegVen1;
    reg_reg_hevc   *pstRegHevc  = &pstHwReg->stRegHevc;
    ST_HalResParam *pstResParam = &pstSeqParam->stResParam;
    int16           s16BlkCnt;

    pstRegVen0->reg_ven_header_init_adr      = VEN_ADDR_LOW(pstSeqParam->stHeaderBuf.u64PhyAddr);
    pstRegVen0->reg_ven_header_init_len_min1 = pstFrameParam->u16HeaderLen - 1;
    pstRegVen0->reg_ven_header_init_en       = 1;
    pstRegVen0->reg_ven_header_bit_len_rbsp  = pstFrameParam->u16HeaderLen - VEN_HEADER_EMULATION_BITS;

    pstRegVen0->reg_ven_curr_poc     = pstFrameParam->u16Poc;
    pstRegVen0->reg_ven_curr_ref_poc = pstFrameParam->u16RefPoc;
    pstRegVen0->reg_ven_col_poc      = pstFrameParam->u16ColPoc;
    pstRegVen0->reg_ven_col_ref_poc  = pstFrameParam->u16ColRefPoc;

    pstRegHevc->reg_hevc_tmv_scale_factor = pstFrameParam->s16scale;

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ)
    {
        pstRegVen0->reg_ven_enc_mode           = 1;
        pstRegVen0->reg_ven_is_fix_qp          = 0;
        pstRegVen0->reg_ven_enc_width          = (pstResParam->u16EncWidth + 7) / 8;
        pstRegVen0->reg_ven_enc_height         = (pstResParam->u16EncHeight + 7) / 8;
        pstRegVen0->reg_ven_loop1_cnt          = 2;
        pstRegVen0->reg_ven_prmd_en            = 1;
        pstRegVen1->reg_ven_tmv_hevc_load_mode = pstSeqParam->u8TmvpEnable;
        pstRegVen1->reg_ven_dump_en |= VEN_DUMP_PMV;
        pstRegVen1->reg_ven_rsv_dump2_start_addr = VEN_ADDR_LOW(pstSeqParam->stPmvBufInfo.u64PhyAddr);
        pstRegVen0->reg_ven_dtcm6_init_emi_adr   = VEN_ADDR_LOW(pstSeqParam->stPmvBufInfo.u64PhyAddr);
        pstRegVen0->reg_ven_dtcm6_init_mem_adr   = VEN_DTCM_PMV_ADDR;
        pstRegVen1->reg_ven_rsv_dump2_buf_len_m1 = (pstSeqParam->stPmvBufInfo.u32Size >> 12) - 1;
        pstRegVen0->dtcm6_init_2                 = VEN_DTCM_PMV_INIT;
    }

    s16BlkCnt = ((pstResParam->u16EncWidth + 63) / 64 * 2) * ((pstResParam->u16EncHeight + 63) / 64 * 2);
    pstRegVen0->reg_ven_loop0_cnt = pstFrameParam->u8OutputYuv == 1 && pstFrameParam->u8OutputEs == 0 ? s16BlkCnt - 1 : s16BlkCnt - 9;

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_TMVP)
    {
        if (pstFrameParam->pstTmvpRefBuf)
        {
            pstRegVen0->reg_ven_tmv_buf_r_en     = 1;
            pstRegVen0->reg_ven_tmv_r_start_addr = VEN_ADDR_LOW(pstFrameParam->pstTmvpRefBuf->u64PhyAddr);
        }
        else
        {
            pstRegVen0->reg_ven_tmv_buf_r_en     = 0;
            pstRegVen0->reg_ven_tmv_r_start_addr = 0;
        }

        pstRegVen0->reg_ven_tmvp_en        = pstSeqParam->u8TmvpEnable == 1 && pstFrameParam->u8OffTmvForLongTerm == 0;
        pstRegVen0->reg_ven_mvcost_use_tmv = pstFrameParam->u16Poc ? pstRegVen0->reg_ven_tmvp_en : 0;

        if (pstFrameParam->pstTmvpRecBuf)
        {
            pstRegVen1->reg_ven_dump_en |= VEN_DUMP_TMV;
            pstRegVen1->reg_ven_mv_dump_start_addr = VEN_ADDR_LOW(pstFrameParam->pstTmvpRecBuf->u64PhyAddr);
        }
        else
        {
            pstRegVen1->reg_ven_dump_en &= ~VEN_DUMP_TMV;
            pstRegVen1->reg_ven_mv_dump_start_addr = 0;
        }
    }

    if (!pstFrameParam->pstRefBufMap
        || (pstFrameParam->pstRefBufMap->u16RecFullBlkY[0] == VEN_REF_FULL_BLK_NONE
            && pstFrameParam->pstRefBufMap->u16RecFullBlkY[1] == VEN_REF_FULL_BLK_NONE))
    {
        pstRegVen0->reg_ven_ref_buf_reduce_blk_y = VEN_REF_FULL_BLK_NONE;
        pstRegVen0->reg_ven_ref_buf_reduce_en    = 0;
    }
    else
    {
        uint16 u16ReduceBlkY = HalVcodecMathIntMin(pstFrameParam->pstRefBufMap->u16RecFullBlkY[0], pstFrameParam->pstRefBufMap->u16RecFullBlkY[1]) & ~1;

        u16ReduceBlkY                            = u16ReduceBlkY > 2 ? u16ReduceBlkY - 2 : 0;
        pstRegVen0->reg_ven_ref_buf_reduce_blk_y = u16ReduceBlkY;
        pstRegVen0->reg_ven_ref_buf_reduce_en    = 1;
    }

    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalMheOpsMcgCfg(ST_HalMheOps *pstMheOps, ST_HalVencHwReg *pstHwReg)
{
    reg_reg_ven0     *pstRegVen0  = &pstHwReg->stRegVen0;
    reg_reg_ven1     *pstRegVen1  = &pstHwReg->stRegVen1;
    ST_HalSeqParam   *pstSeqParam = pstMheOps->pstSeqParam;
    ST_HalVcodecMcg  *pstMcg      = &pstSeqParam->stMcg;

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ)
    {
        pstMcg->u32VenCtrlRiscClkEnInit     = 1;
        pstMcg->u32VenEmiClkEnInit          = 1;
        pstMcg->u32VenCurClkEnInit          = 1;
        pstMcg->u32VenPrmdClkEnInit         = 1;
        pstMcg->u32VenFsppClkEnInit         = 1;
        pstMcg->u32VenIntraClkEnInit        = 1;
        pstMcg->u32VenIntraHevcClkEnInit    = 1;
        pstMcg->u32VenIntraAvcClkEnInit     = 0;
        pstMcg->u32VenIntraAv1ClkEnInit     = 0;
        pstMcg->u32VenIntraHevcAv1ClkEnInit = 1;
        pstMcg->u32VenMdClkEnInit           = 1;
        pstMcg->u32VenMdHevcClkEnInit       = 1;
        pstMcg->u32VenMdAvcClkEnInit        = 0;
        pstMcg->u32VenMdAv1ClkEnInit        = 0;
        pstMcg->u32VenMdHevcAv1ClkEnInit    = 1;
        pstMcg->u32VenBsClkEnInit           = 1;
        pstMcg->u32VenBsCabacClkEnInit      = 1;
        pstMcg->u32VenBsCavlcClkEnInit      = 0;
        pstMcg->u32VenBsHevcClkEnInit       = 1;
        pstMcg->u32VenBsAvcClkEnInit        = 0;
        pstMcg->u32VenBsAv1ClkEnInit        = 0;
        pstMcg->u32VenLfClkEnInit           = 1;
        pstMcg->u32VenLfHevcClkEnInit       = 1;
        pstMcg->u32VenLfAv1ClkEnInit        = 0;
        pstMcg->u32VenLfHevcAv1ClkEnInit    = 1;
        pstMcg->u32VenRateClkEnInit         = 1;
        pstMcg->u32VenRateHevcAvcClkEnInit  = 1;
        pstMcg->u32VenRateAvcClkEnInit      = 0;
        pstMcg->u32VenRateAv1ClkEnInit      = 0;
        pstMcg->u32VenDumpClkEnInit         = 1;
        pstMcg->u32VenDumpRiscvClkEnInit    = 1;
        pstMcg->u32VenTraceClkEnInit        = 1;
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

    if (pstMheOps->pstFrameParam->u16Poc == 0)
    {
        pstMcg->u32VenImePmeFmeClkEnInit = 0;
        pstMcg->u32VenMdInterClkEnInit   = 0;
        pstMcg->u32VenMcClkEnInit        = 0;
        pstMcg->u32VenMcHevcClkEnInit    = 0;
    }
    else
    {
        pstMcg->u32VenImePmeFmeClkEnInit = 1;
        pstMcg->u32VenMdInterClkEnInit   = 1;
        pstMcg->u32VenMcClkEnInit        = 1;
        pstMcg->u32VenMcHevcClkEnInit    = 1;
    }

    pstRegVen0->reg_ven_clk_set_0 = pstMcg->u32ClkSet0;
    pstRegVen0->reg_ven_clk_set_1 = pstMcg->u32ClkSet1;

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMheOpsEncBuf(void *pVencOps, void *pstRcSeqParam)
{
    E_CODEC_RET           eRet;
    ST_HalMheOps          *pstMheOps          = pVencOps;
    ST_HalSeqParam       *pstSeqParam        = pstMheOps->pstSeqParam;
    ST_HalFrameParam     *pstFrameParam      = pstMheOps->pstFrameParam;
    ST_HalMheEncSyntax    *pstHalMheEncSyntax = &pstMheOps->stHalMheEncSyntax;

    if (pstFrameParam->u8EncHeaderFlag == 1)
    {
        eRet = HalMheSyntaxSeqCfg(pstHalMheEncSyntax, pstSeqParam);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            VenLogE("%s %d. encode header fail %d\n", VENC_FILE_NAME, 533, eRet);
            return eRet;
        }

        pstMheOps->pstFrameParam->u8EncHeaderFlag = 0;
    }

    eRet = HalVencDpbManaOneFrame(pstMheOps->pstSeqParam, pstMheOps->pstFrameParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. HalVencDpbManaOneFrame fail %d, poc=%d\n", VENC_FILE_NAME, 540, eRet, pstFrameParam->u16Poc);
        return eRet;
    }

    eRet = HalVenOpsCaculateTmvpScale(pstSeqParam, pstFrameParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. _HalMheOpsCaculateTmvpScale fail %d, poc=%d\n", VENC_FILE_NAME, 546, eRet, pstFrameParam->u16Poc);
        return eRet;
    }

    eRet = HalVencRcFire(pstSeqParam, pstFrameParam, pstRcSeqParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. HalVencRcFire fail\n", VENC_FILE_NAME, 553);
        return eRet;
    }

    eRet = HalMheSyntaxEncSliceHeader(pstHalMheEncSyntax, pstSeqParam, pstFrameParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. syntax encode frame fail %d, poc=%d\n", VENC_FILE_NAME, 559, eRet, pstFrameParam->u16Poc);
        return eRet;
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMheOpsEncCfg(void *pVencOps)
{
    ST_HalMheOps       *pstMheOps     = pVencOps;
    ST_HalSeqParam   *pstSeqParam   = pstMheOps->pstSeqParam;
    ST_HalFrameParam *pstFrameParam = pstMheOps->pstFrameParam;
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
        pstFrameParam->u16HeaderLen = _HalMheOpsPutData(pstMheOps);
    }

    if (HalVencOpsVenCfg(pstSeqParam, pstFrameParam) != E_CODEC_RET_SUCCESS)
    {
        return E_CODEC_RET_FAIL;
    }

    _HalMheOpsMheCfg(pstSeqParam, pstFrameParam, pstHwReg);
    _HalMheOpsMcgCfg(pstMheOps, pstHwReg);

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

E_CODEC_RET HalMheOpsEncDone(void *pVencOps, ST_HalCurFrameDoneInfo *pstFrmDoneInfo)
{
    E_CODEC_RET       eRet;
    ST_HalMheOps       *pstMheOps     = pVencOps;
    ST_HalSeqParam   *pstSeqParam   = pstMheOps->pstSeqParam;
    ST_HalFrameParam *pstFrameParam = pstMheOps->pstFrameParam;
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

    pstFrmDoneInfo->u32Intra32x32Count = pstDumpReg->reg_hevc_intra_depth1_cnt >> 4;
    pstFrmDoneInfo->u32Intra16x16Count = pstDumpReg->reg_hevc_intra_depth2_cnt >> 2;
    pstFrmDoneInfo->u32Intra8x8Count   = pstDumpReg->reg_hevc_intra_depth3_cnt;
    pstFrmDoneInfo->u32Intra4x4Count   = pstDumpReg->reg_hevc_intra_nxn_cnt << 2;
    pstFrmDoneInfo->u32Inter32x32Count = (pstDumpReg->reg_hevc_inter_depth1_cnt + pstDumpReg->reg_hevc_merge_depth1_cnt) >> 4;
    pstFrmDoneInfo->u32Inter16x16Count = (pstDumpReg->reg_hevc_inter_depth2_cnt + pstDumpReg->reg_hevc_merge_depth2_cnt) >> 2;
    pstFrmDoneInfo->u32Inter8x8Count   = pstDumpReg->reg_hevc_inter_depth3_cnt + pstDumpReg->reg_hevc_merge_depth3_cnt;
    pstFrmDoneInfo->u32SkipCount =
        pstDumpReg->reg_hevc_skip_depth1_cnt + pstDumpReg->reg_hevc_skip_depth2_cnt + pstDumpReg->reg_hevc_skip_depth3_cnt;
    pstFrmDoneInfo->u32IntraCount = pstDumpReg->reg_hevc_intra_depth1_cnt + pstDumpReg->reg_hevc_intra_depth2_cnt
                                    + pstDumpReg->reg_hevc_intra_depth3_cnt + pstDumpReg->reg_hevc_intra_nxn_cnt;
    pstFrmDoneInfo->u32InterCount =
        pstDumpReg->reg_hevc_inter_depth1_cnt + pstDumpReg->reg_hevc_inter_depth2_cnt + pstDumpReg->reg_hevc_inter_depth3_cnt;
    pstFrmDoneInfo->u32MergeCount =
        pstDumpReg->reg_hevc_merge_depth1_cnt + pstDumpReg->reg_hevc_merge_depth2_cnt + pstDumpReg->reg_hevc_merge_depth3_cnt;

    pstFrmDoneInfo->u32Pu32EtSkipNumber = pstDumpReg->reg_ven_et_skip_num;
    pstFrmDoneInfo->u64Pu32EtSkipCost   = pstDumpReg->reg_ven_et_skip_cost_l;
    pstFrmDoneInfo->u64Pu32EtSkipCost |= (uint64)pstDumpReg->reg_ven_et_skip_cost_h << 32;

    pstFrmDoneInfo->u16BspCrc = pstDumpReg->reg_ven_bsp_crc;
    pstFrmDoneInfo->s32BitStreamSize += pstFrmDoneInfo->u32TotalAddBufferSize;

    pstFrameParam->stHalEarlyTerminateInfo.u32Pu32SkipNumber = pstFrmDoneInfo->u32Pu32EtSkipNumber;
    pstFrameParam->stHalEarlyTerminateInfo.u64Pu32SkipCost   = pstFrmDoneInfo->u64Pu32EtSkipCost;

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

        if (pstRegVen0->reg_ven_tmv_buf_r_en)
        {
            u64TotalEmi += pstFixedBw->u32TmvpRead;
        }

        if (pstRegVen1->reg_ven_dump_en & VEN_DUMP_TMV)
        {
            u64TotalEmi += pstFixedBw->u32TmvpWrite;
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
        VenLogE("%s %d. HalVencDpbDoneFrame fail %d, poc=%d\n", VENC_FILE_NAME, 835, eRet, pstFrameParam->u16Poc);
    }

    return eRet;
}

E_CODEC_RET HalMheOpsStreamOn(void *pVencOps)
{
    E_CODEC_RET     eRet;
    ST_HalMheOps     *pstMheOps   = pVencOps;
    ST_HalSeqParam *pstSeqParam = pstMheOps->pstSeqParam;

    eRet = HalVencDpbInit(pstSeqParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. dpb stream on fail %d\n", VENC_FILE_NAME, 853, eRet);
        return eRet;
    }

    _HalMheOpsGenScalingList(pstMheOps);
    HalVencOpsCalcFixedBw(pstSeqParam);

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMheOpsRelease(void *pVencOps)
{
    ST_HalMheOps *pstMheOps = pVencOps;

    if (!pstMheOps)
    {
        VenLogE("[%s_%d]release with pstMheOps = NULL\n", __FUNCTION__, 874);
        return E_CODEC_RET_FAIL;
    }

    VEN_MEM_FREE(pstMheOps, 877);

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMheOpsAcquire(void **ppVencOps, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalMheOps *pstMheOps;

    VEN_MEM_ALLOC(pstMheOps, sizeof(ST_HalMheOps), 898);
    if (pstMheOps)
    {
        pstMheOps->pstSeqParam   = pstSeqParam;
        pstMheOps->pstFrameParam = pstFrameParam;
        HalMheSyntaxInit(&pstMheOps->stHalMheEncSyntax);
        pstSeqParam->stMheVui = pstMheOps->stHalMheEncSyntax.stSps.stVui;

        *ppVencOps = pstMheOps;

        return E_CODEC_RET_SUCCESS;
    }

    VenLogE("[%s_%d]memory alloc pstMheOps fail\n", __FUNCTION__, 901);

    return E_CODEC_RET_FAIL;
}
