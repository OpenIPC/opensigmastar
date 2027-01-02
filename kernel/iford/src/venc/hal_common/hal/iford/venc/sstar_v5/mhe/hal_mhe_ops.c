#include "inc/hal_mhe_ops.h"

#include "../../../../common/inc/hal_math.h"
#include "../../../../common/inc/hal_vcodec_common.h"
#include "../../inc/hal_venc_rc.h"
#include "../../inc/reg/reg_dumpreg.h"
#include "../venc/inc/hal_venc_dpb.h"
#include "../venc/inc/hal_venc_ops.h"
#include "cam_os_wrapper.h"

static uint16 _HalMheOpsPutData(ST_HalMheOps *pstMheOps);
static E_CODEC_RET _HalMheOpsMcgCfg(ST_HalMheOps *pstMheOps, ST_HalVencHwReg *pstHwReg);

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

static uint8 g_u8HevcScalingListIntra4x4[16] = {16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16};

static uint8 g_u8HevcScalingListInter4x4[16] = {16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16};

static uint8 g_u8HevcScalingListIntra8x8[64] = {
    16, 16, 16, 16, 17, 18, 21, 24, 16, 16, 16, 16, 17, 19, 22, 25, 16, 16, 17, 18, 20, 22, 25, 29, 16, 16, 18,
    21, 24, 27, 31, 36, 17, 17, 20, 24, 30, 35, 41, 47, 18, 19, 22, 27, 35, 44, 54, 65, 21, 22, 25, 31, 41, 54,
    70, 88, 24, 25, 29, 36, 47, 65, 88, 115
};

static uint8 g_u8HevcScalingListInter8x8[64] = {
    16, 16, 16, 16, 17, 18, 20, 24, 16, 16, 16, 17, 18, 20, 24, 25, 16, 16, 17, 18, 20, 24, 25, 28, 16, 17, 18,
    40, 24, 25, 28, 33, 17, 18, 20, 24, 25, 28, 33, 41, 18, 20, 24, 25, 28, 33, 41, 54, 20, 24, 25, 28, 33, 41,
    54, 71, 24, 25, 28, 33, 41, 54, 71, 91
};

static uint8 g_u8HevcScalingListIntra16x16[64] = {
    16, 16, 16, 17, 19, 22, 25, 29, 16, 17, 18, 20, 22, 25, 29, 36, 16, 18, 21, 24, 27, 31, 36, 47, 17, 20, 24,
    30, 35, 41, 47, 65, 19, 22, 27, 35, 44, 54, 65, 88, 22, 25, 31, 41, 54, 70, 88, 115, 25, 29, 36, 47, 65, 88,
    115, 140, 29, 36, 47, 65, 88, 115, 140, 180
};

static uint8 g_u8HevcScalingListInter16x16[64] = {
    16, 24, 27, 31, 36, 47, 65, 88, 24, 30, 35, 41, 47, 65, 88, 115, 27, 35, 44, 54, 65, 88, 115, 150, 31, 41,
    54, 70, 88, 115, 150, 200, 36, 47, 65, 88, 115, 150, 200, 220, 47, 65, 88, 115, 150, 200, 220, 230, 65, 88,
    115, 150, 200, 220, 230, 240, 88, 115, 150, 200, 220, 230, 240, 255
};

static const uint8 g_u8HevcMatrix8x8HwScanOrder[36] = {
    0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14, 15, 18, 19, 20, 21, 22, 23, 27, 28, 29, 30, 31, 36, 37, 38,
    39, 45, 46, 47, 54, 55, 63
};

static const uint8 g_u8HevcMatrix4x4HwScanOrder[10] = {0, 1, 2, 3, 5, 6, 7, 10, 11, 15};

static uint16 _HalMheOpsPutData(ST_HalMheOps *pstMheOps)
{
    u8 bVar1;
    u16 uVar2;
    short sVar3;
    uint16 uVar4;
    u32 v2;
    u32 v0;
    ST_HalSeqParam *pSVar5;
    void *p0;
    u32 uVar6;
    ST_HalFrameParam *pSVar7;

    pSVar5 = pstMheOps->pstSeqParam;
    pSVar7 = pstMheOps->pstFrameParam;
    p0 = pSVar5->stHeaderBuf.pVirtAddr;
    if (pSVar7->u16Poc == 0)
    {
        uVar2 = pstMheOps->stHalMheEncSyntax.u16VpsSpsPpsHeaderLen;
        if (uVar2 == 0)
        {
            VenLogW("%s %d. headerlen of intra frame is 0\n","hal_mhe_ops.c",0x86);
            v0 = 0;
        }
        else
        {
            uVar6 = (u32)(uVar2 >> 3);
            CamOsMemcpy(p0,&pstMheOps->stHalMheEncSyntax,uVar6);
            v0 = (u32)pstMheOps->stHalMheEncSyntax.u16VpsSpsPpsHeaderLen;
            p0 = (void *)((int)p0 + uVar6);
        }
    }
    else
        v0 = 0;
    uVar6 = (u32)pSVar5->s16UserDataSize;
    if (0 < (int)uVar6)
    {
        v2 = pSVar5->stHeaderBuf.u32Size;
        if (v2 < uVar6 + (v0 >> 3))
        {
            VenLogE("stHeaderBuf add user data buffer overflow(%d,%d,%d)",v0,uVar6,v2);
            return 0;
        }
        CamOsMemcpy(p0,pSVar5->pUserData,uVar6);
        sVar3 = pSVar5->s16UserDataSize;
        p0 = (void *)((int)p0 + uVar6);
        pSVar5->s16UserDataCnt = 0;
        pSVar5->s16UserDataSize = 0;
        v0 = (v0 + sVar3 * 8) & 0xffff;
    }
    bVar1 = pstMheOps->stHalMheEncSyntax.u8SliceHeaderLen;
    if (bVar1 == 0)
    {
        VenLogW("%s %d. the size of slice header is 0. poc %d\n","hal_mhe_ops.c",0xa5, (u32)pSVar7->u16Poc);
        uVar4 = 0;
    }
    else
    {
        CamOsMemcpy(p0,pstMheOps->stHalMheEncSyntax.u8SliceHeaderBuf,(u32)(bVar1 >> 3));
        uVar4 = (short)v0 + (u16)pstMheOps->stHalMheEncSyntax.u8SliceHeaderLen;
    }
    return uVar4;
}

static uint32 _HalMheOpsGenScalingList(ST_HalMheOps *pstMheOps)
{
    ST_HalSeqParam        *pstSeqParam           = pstMheOps->pstSeqParam;
    ST_HalScalingListInfo *pstScalingListInfo    = &pstSeqParam->stScalingListInfo;
    uint8                 *pu8InverseScalingList = pstSeqParam->stScalingListBuf.pVirtAddr;
    uint8                 *pu8ForwardScalingList = pu8InverseScalingList + 0xa4;
    uint8                  u8Data;
    int                    i;

    if (pstScalingListInfo->u8UserScalinglistEn != 1)
    {
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra4x4_luma,g_u8HevcScalingListIntra4x4, 0x10);
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter4x4_luma,g_u8HevcScalingListInter4x4, 0x10);
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra8x8_luma,g_u8HevcScalingListIntra8x8, 0x40);
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter8x8_luma,g_u8HevcScalingListInter8x8, 0x40);
        CamOsMemcpy(pstScalingListInfo->scalinglist_intra16x16_32x32, g_u8HevcScalingListIntra16x16,0x40);
        CamOsMemcpy(pstScalingListInfo->scalinglist_inter16x16_32x32, g_u8HevcScalingListInter16x16,0x40);
    }

    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra8x8_luma[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList++ = 0x800 / u8Data;
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter8x8_luma[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList++ = 0x800 / u8Data;
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra4x4_luma[g_u8HevcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList++ = 0x800 / u8Data;
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 10; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter4x4_luma[g_u8HevcMatrix4x4HwScanOrder[i]];
        *pu8InverseScalingList++ = 0x800 / u8Data;
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_intra16x16_32x32[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList++ = 0x800 / u8Data;
        *pu8ForwardScalingList++ = u8Data;
    }

    for (i = 0; i < 36; i++)
    {
        u8Data                   = pstScalingListInfo->scalinglist_inter16x16_32x32[g_u8HevcMatrix8x8HwScanOrder[i]];
        *pu8InverseScalingList++ = 0x800 / u8Data;
        *pu8ForwardScalingList++ = u8Data;
    }

    if (pstSeqParam->funcFlushCacheCb == NULL)
        CamOsMemFlush(pstSeqParam->stScalingListBuf.pVirtAddr, pstSeqParam->stScalingListBuf.u32Size);
    else
        pstSeqParam->funcFlushCacheCb(pstSeqParam->stScalingListBuf.pVirtAddr, pstSeqParam->stScalingListBuf.u32Size);

    return 0;
}

static E_CODEC_RET _HalMheOpsMheCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalVencHwReg *pstHwReg)
{
    u8 bVar1;
    int iVar2;
    u32 uVar3;
    u8 bVar4;
    unsigned char bVar5;
    u16 uVar6;
    u32 uVar7;
    ST_HalDpbBufMap *pSVar8;

    pstHwReg->stRegVen0.header_init_0 = (u32)pstSeqParam->stHeaderBuf.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stHeaderBuf.u64PhyAddr + 4) << 0x1c;
    pstHwReg->stRegVen0.reg_ven_header_init_len_min1 = pstFrameParam->u16HeaderLen - 1;
    *(u8 *)((int)&pstHwReg->stRegVen0.header_init_1 + 2) = *(u8 *)((int)&pstHwReg->stRegVen0.header_init_1 + 2) | 1;
    pstHwReg->stRegVen0.reg_ven_header_bit_len_rbsp = pstFrameParam->u16HeaderLen - 0x18;
    pstHwReg->stRegVen0.reg_ven_curr_poc = (u8)pstFrameParam->u16Poc;
    pstHwReg->stRegVen0.reg_ven_curr_ref_poc = (u8)pstFrameParam->u16RefPoc;
    pstHwReg->stRegVen0.reg_ven_col_poc = (u8)pstFrameParam->u16ColPoc;
    pstHwReg->stRegVen0.reg_ven_col_ref_poc = (u8)pstFrameParam->u16ColRefPoc;
    pstHwReg->stRegHevc.hevc_1 = (pstHwReg->stRegHevc.hevc_1 & 0xfff0000f) | (u32)(u16)pstFrameParam->s16scale << 4;
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ) != E_HAL_PART_UPDATE_FRAME)
    {
        *(u8 *)&pstHwReg->stRegVen0.ctrl_0 = (*(u8 *)&pstHwReg->stRegVen0.ctrl_0 & 0xcf) | 0x10;
        *(u8 *)&pstHwReg->stRegVen0.full_rdo = *(u8 *)&pstHwReg->stRegVen0.full_rdo & 0xef;
        pstHwReg->stRegVen0.reg_ven_enc_width = (u16)((pstSeqParam->stResParam.u16EncWidth + 7) >> 3);
        pstHwReg->stRegVen0.reg_ven_enc_height = (u16)((pstSeqParam->stResParam.u16EncHeight + 7) >> 3);
        pstHwReg->stRegVen0.reg_ven_loop0_cnt = (short)(((int)(pstSeqParam->stResParam.u16EncWidth + 0x3f) >> 6) << 1) * (short)(((int)(pstSeqParam->stResParam.u16EncHeight + 0x3f) >> 6) << 1) - 5;
        if (pstSeqParam->stResParam.u16EncWidth < 0x200)
        {
            uVar6 = 7;
        }
        else
            uVar6 = 9;
        pstHwReg->stRegVen0.reg_ven_loop1_cnt = uVar6;
        *(u8 *)((int)&pstHwReg->stRegHevc.hevc_1 + 3) = *(u8 *)((int)&pstHwReg->stRegHevc.hevc_1 + 3) | 1;
        if (pstSeqParam->stResParam.u16EncWidth < 0x200)
        {
            pstHwReg->stRegVen0.dsr = pstHwReg->stRegVen0.dsr & 0xffeffffe;
        }
        else
        {
            *(u8 *)((int)&pstHwReg->stRegVen0.dsr + 2) = *(u8 *)((int)&pstHwReg->stRegVen0.dsr + 2) | 0x10;
            *(u8 *)&pstHwReg->stRegVen0.dsr = (*(u8 *)&pstHwReg->stRegVen0.dsr & 0xfe) | (pstSeqParam->u8DynamSearchEnable & 1);
        }
        bVar4 = *(u8 *)((int)&pstHwReg->stRegVen0.defloat_1 + 2);
        pstHwReg->stRegVen0.reg_ven_search_range_w = pstSeqParam->u8SearchRangeW;
        *(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1) = *(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1) | 1;
        *(u8 *)((int)&pstHwReg->stRegVen0.defloat_1 + 2) = (bVar4 & 0xf8) | ((u8)pstSeqParam->stVenDefloatParam.enDefloatMode & 7);
        pstHwReg->stRegVen0.defloat_0 = (pstHwReg->stRegVen0.defloat_0 & 0xffe007ff) | (pstSeqParam->stVenDefloatParam.u16GradThr & 0x3ff) << 0xb;
        pstHwReg->stRegVen0.reg_ven_defloat_mvd_thr = (u8)pstSeqParam->stVenDefloatParam.u16MvdThr;
        *(u16 *)((int)&pstHwReg->stRegVen0.defloat_0 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.defloat_0 + 2) & 0x807f) | (pstSeqParam->stVenDefloatParam.s16Intra32Penalty & 0xffU) << 7;
        pstHwReg->stRegVen0.reg_ven_defloat_intra16_penalty = (u8)pstSeqParam->stVenDefloatParam.s16Intra16Penalty;
        pstHwReg->stRegVen0.reg_ven_defloat_intra8_penalty = (u8)pstSeqParam->stVenDefloatParam.s16Intra8Penalty;
        *(u8 *)&pstHwReg->stRegVen1.cdf_ld_0 = (*(u8 *)&pstHwReg->stRegVen1.cdf_ld_0 & 0xdf) | (pstSeqParam->stVenDefloatParam.enDefloatMode != E_DEFLOAT_MODE_CLOSE) << 5;
        if (pstSeqParam->stRcParam.eRcMode == E_HAL_RC_MODE_FIXQP)
        {
            uVar6 = (*(u16 *)&pstHwReg->stRegHevc.hevc_4 & 0xe000) | 0x1100;
        }
        else
        {
            *(u8 *)((int)&pstHwReg->stRegHevc.hevc_4 + 1) = (*(u8 *)((int)&pstHwReg->stRegHevc.hevc_4 + 1) & 0xef) | (pstSeqParam->u8SkipSaoEn & 1) << 4;
            uVar6 = (*(u16 *)&pstHwReg->stRegHevc.hevc_4 & 0xf000) | (pstSeqParam->u16SkipSaoGradThr & 0xfff);
        }
        *(u16 *)&pstHwReg->stRegHevc.hevc_4 = uVar6;
        bVar4 = *(u8 *)((int)&pstHwReg->stRegVen1.rsv_dump_4 + 1);
        pstHwReg->stRegVen1.reg_ven_dump_en = pstHwReg->stRegVen1.reg_ven_dump_en | 0x4000;
        uVar7 = (u32)pstSeqParam->stPmvBufInfo.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stPmvBufInfo.u64PhyAddr + 4) << 0x1c;
        pstHwReg->stRegVen1.rsv_dump_2 = uVar7;
        uVar3 = pstSeqParam->stPmvBufInfo.u32Size;
        pstHwReg->stRegVen0.dtcm6_init_0 = uVar7;
        pstHwReg->stRegVen0.dtcm6_init_1 = 0x440;
        *(u8 *)((int)&pstHwReg->stRegVen1.rsv_dump_4 + 1) = (bVar4 & 0xf0) | (((s8)(uVar3 >> 0xc) - 1U) & 0xf);
        pstHwReg->stRegVen0.dtcm6_init_2 = 0x21001f;
    }
    if (pstFrameParam->u16Poc == 0)
    {
        pstHwReg->stRegVen0.reg_ven_search_range_h = 8;
        bVar4 = *(u8 *)((int)&pstHwReg->stRegHevc.hevc_2 + 2) & 0xef;
    }
    else
    {
        iVar2 = HalVcodecMathIntMin((u32)pstSeqParam->u8SearchRangeH, pstFrameParam->stCurFrameRcInfo.u32BwlastSrRange);
        bVar4 = *(u8 *)((int)&pstHwReg->stRegHevc.hevc_2 + 2) | 0x10;
        pstHwReg->stRegVen0.reg_ven_search_range_h = (u8)iVar2;
    }
    *(u8 *)((int)&pstHwReg->stRegHevc.hevc_2 + 2) = bVar4;
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_TMVP) != E_HAL_PART_UPDATE_FRAME)
    {
        bVar4 = *(u8 *)((int)&pstHwReg->stRegVen0.tmv_buf_2 + 2);
        if (pstFrameParam->pstTmvpRefBuf == NULL)
        {
            pstHwReg->stRegVen0.tmv_buf_1 = 0;
            *(u8 *)((int)&pstHwReg->stRegVen0.tmv_buf_2 + 2) = bVar4 & 0xfe;
        }
        else
        {
            *(u8 *)((int)&pstHwReg->stRegVen0.tmv_buf_2 + 2) = bVar4 | 1;
            pstHwReg->stRegVen0.tmv_buf_1 = (u32)pstFrameParam->pstTmvpRefBuf->u64PhyAddr >> 4 | *(int *)((int)&pstFrameParam->pstTmvpRefBuf->u64PhyAddr + 4) << 0x1c;
        }
        if (pstSeqParam->u8TmvpEnable == 1)
        {
            bVar5 = pstFrameParam->u8OffTmvForLongTerm == 0;
        }
        else
            bVar5 = 0;
        *(u8 *)((int)&pstHwReg->stRegVen0.tmv_buf_2 + 3) = (*(u8 *)((int)&pstHwReg->stRegVen0.tmv_buf_2 + 3) & 0xfe) | bVar5;
        if (pstFrameParam->u16Poc == 0)
            bVar5 = 0;
        *(u8 *)((int)&pstHwReg->stRegVen0.dsr + 3) = (*(u8 *)((int)&pstHwReg->stRegVen0.dsr + 3) & 0xfe) | bVar5;
        uVar6 = pstHwReg->stRegVen1.reg_ven_dump_en;
        if (pstFrameParam->pstTmvpRecBuf == NULL)
        {
            pstHwReg->stRegVen1.mv_dump = 0;
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar6 & 0xfffd;
        }
        else
        {
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar6 | 2;
            pstHwReg->stRegVen1.mv_dump = (u32)pstFrameParam->pstTmvpRecBuf->u64PhyAddr >> 4 | *(int *)((int)&pstFrameParam->pstTmvpRecBuf->u64PhyAddr + 4) << 0x1c;
        }
    }
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_PPS_PARAM) != E_HAL_PART_UPDATE_FRAME)
    {
        *(u16 *)&pstHwReg->stRegVen0.dbf_1 = (*(u16 *)&pstHwReg->stRegVen0.dbf_1 & 0xfe0f) | ((u8)pstSeqParam->stTransParam.s8CbQpOffset & 0x1f) << 4;
        *(u8 *)((int)&pstHwReg->stRegHevc.hevc_1 + 3) = (*(u8 *)((int)&pstHwReg->stRegHevc.hevc_1 + 3) & 0xef) | (pstSeqParam->u8TransformSkip & 1) << 4;
        bVar1 = *(u8 *)&pstHwReg->stRegHevc.hevc_2;
        bVar4 = (pstSeqParam->stDblkParam.u8LfCrossSliceBoundaryEnable & 1) << 4;
        *(u8 *)&pstHwReg->stRegHevc.hevc_2 = (bVar1 & 0xef) | bVar4;
        *(u8 *)&pstHwReg->stRegHevc.hevc_2 = (bVar1 & 0xee) | bVar4 | (pstSeqParam->stDblkParam.u8LfCrossSliceBoundaryEnable & 1);
        bVar4 = *(u8 *)((int)&pstHwReg->stRegHevc.hevc_2 + 1);
        bVar5 = pstSeqParam->stDblkParam.u8DisableDblk == 0;
        *(u8 *)((int)&pstHwReg->stRegHevc.hevc_2 + 1) = (bVar4 & 0xfe) | bVar5;
        *(u8 *)((int)&pstHwReg->stRegHevc.hevc_2 + 1) = (bVar4 & 0xe) | bVar5 | pstSeqParam->stDblkParam.s8AlphaOffsetDiv2 << 4;
        *(u8 *)((int)&pstHwReg->stRegHevc.hevc_2 + 2) = (*(u8 *)((int)&pstHwReg->stRegHevc.hevc_2 + 2) & 0xf0) | (pstSeqParam->stDblkParam.s8BetaOffsetDiv2 & 0xfU);
    }
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SPS_PARAM) != E_HAL_PART_UPDATE_FRAME)
    {
        *(u8 *)((int)&pstHwReg->stRegHevc.hevc_1 + 2) = (*(u8 *)((int)&pstHwReg->stRegHevc.hevc_1 + 2) & 0xef) | (pstSeqParam->u8IntraStrongSmooth & 1) << 4;
        *(u8 *)&pstHwReg->stRegHevc.hevc_1 = (*(u8 *)&pstHwReg->stRegHevc.hevc_1 & 0xfe) | (pstSeqParam->u8SaoEnFlag & 1);
    }
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_PENALTY) != E_HAL_PART_UPDATE_FRAME)
    {
        *(u8 *)((int)&pstHwReg->stRegVen0.full_rdo + 3) = *(u8 *)((int)&pstHwReg->stRegVen0.full_rdo + 3) | 0x10;
        *(u16 *)((int)&pstHwReg->stRegVen0.penalty_1 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.penalty_1 + 2) & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Intra4x4Penalty & 0x3ffU);
        *(u16 *)&pstHwReg->stRegVen0.penalty_1 = (*(u16 *)&pstHwReg->stRegVen0.penalty_1 & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Intra8x8Penalty & 0x3ffU);
        *(u16 *)((int)&pstHwReg->stRegVen0.penalty_2 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.penalty_2 + 2) & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Intra16x16Penalty & 0x3ffU);
        *(u16 *)&pstHwReg->stRegVen0.penalty_2 = (*(u16 *)&pstHwReg->stRegVen0.penalty_2 & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Intra32x32Penalty & 0x3ffU);
        *(u16 *)((int)&pstHwReg->stRegVen0.penalty_3 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.penalty_3 + 2) & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Inter8x8Penalty & 0x3ffU);
        *(u16 *)&pstHwReg->stRegVen0.penalty_3 = (*(u16 *)&pstHwReg->stRegVen0.penalty_3 & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Inter16x16Penalty & 0x3ffU);
        *(u16 *)((int)&pstHwReg->stRegVen0.penalty_4 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.penalty_4 + 2) & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Inter32x32Penalty & 0x3ffU);
        *(u16 *)&pstHwReg->stRegVen0.penalty_4 = (*(u16 *)&pstHwReg->stRegVen0.penalty_4 & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Skip8x8Penalty & 0x3ffU);
        *(u16 *)((int)&pstHwReg->stRegVen0.penalty_5 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.penalty_5 + 2) & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Skip16x16Penalty & 0x3ffU);
        *(u16 *)&pstHwReg->stRegVen0.penalty_5 = (*(u16 *)&pstHwReg->stRegVen0.penalty_5 & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Skip32x32Penalty & 0x3ffU);
        *(u16 *)((int)&pstHwReg->stRegVen0.penalty_6 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.penalty_6 + 2) & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Cu16SplitPenalty & 0x3ffU);
        *(u16 *)&pstHwReg->stRegVen0.penalty_6 = (*(u16 *)&pstHwReg->stRegVen0.penalty_6 & 0xfc00) | (pstSeqParam->stPenaltyParam.s16Cu32SplitPenalty & 0x3ffU);
    }
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_DEFLICKER) != E_HAL_PART_UPDATE_FRAME)
        *(u8 *)((int)&pstHwReg->stRegHevc.hevc_2 + 3) = (*(u8 *)((int)&pstHwReg->stRegHevc.hevc_2 + 3) & 0x8f) | (pstFrameParam->stHalHwDeflickerParam.u8SaoOffset & 7) << 4;
    pSVar8 = pstFrameParam->pstRefBufMap;
    if (pSVar8 != NULL)
    {
        if ((pSVar8->u16RecFullBlkY[0] != 0x3ff) || (pSVar8->u16RecFullBlkY[1] != 0x3ff))
        {
            uVar3 = HalVcodecMathIntMin((u32)pSVar8->u16RecFullBlkY[0],(u32)pSVar8->u16RecFullBlkY[1]);
            if ((uVar3 & 0xfffe) < 3)
            {
                uVar3 = 0;
            }
            else
                uVar3 = ((uVar3 & 0xfffe) - 2) & 0xffff;
            uVar6 = (u16)((uVar3 << 0x16) >> 0x16) | 0x1000 | (*(u16 *)&pstHwReg->stRegVen0.fm_10 & 0xec00);
            goto LAB_6001ddb8;
        }
    }
    uVar6 = ~(u16)(~((*(u16 *)&pstHwReg->stRegVen0.fm_10 & 0xec00) >> 10) << 10);
LAB_6001ddb8:
    *(u16 *)&pstHwReg->stRegVen0.fm_10 = uVar6;
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalMheOpsMcgCfg(ST_HalMheOps *pstMheOps, ST_HalVencHwReg *pstHwReg)
{
    u8 bVar1;
    u8 bVar2;
    ST_HalSeqParam *pSVar3;
    u32 uVar4;

    pSVar3 = pstMheOps->pstSeqParam;
    if ((pSVar3->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ) != E_HAL_PART_UPDATE_FRAME)
    {
        pSVar3->stMcg.u32ClkSet0 = (pSVar3->stMcg.u32ClkSet0 & 0x34) | 0xecb9678b;
        *(u16 *)&pSVar3->stMcg.u32ClkSet1 = (*(u16 *)&pSVar3->stMcg.u32ClkSet1 & 0xee80) | 0x111c;
    }
    bVar2 = *(u8 *)&pSVar3->stMcg.u32ClkSet0;
    bVar1 = (*(u8 *)((int)&pstHwReg->stRegVen0.tmv_buf_2 + 2) & 1) << 2;
    *(u8 *)&pSVar3->stMcg.u32ClkSet0 = (bVar2 & 0xfb) | bVar1;
    uVar4 = *(u8 *)((int)&pstHwReg->stRegVen0.ref_buf_0 + 1) & 1;
    *(u8 *)&pSVar3->stMcg.u32ClkSet0 = (bVar2 & 0xcb) | bVar1 | (u8)(uVar4 << 4) | (u8)(uVar4 << 5) ;
    bVar1 = *(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1);
    *(u8 *)&pSVar3->stMcg.u32ClkSet1 = (*(u8 *)&pSVar3->stMcg.u32ClkSet1 & 0x7f) | (u8)(((*(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1) & 3) >> 1) << 7);
    *(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) = (bVar1 & 0xfd) | (*(u8 *)((int)&pstHwReg->stRegVen1.sse_buf_1 + 2) & 1) << 1;
    *(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) = (*(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) & 0xfb) | (u8)(((*(u8 *)&pstHwReg->stRegVen1.gop_buf_2 & 3) >> 1) << 2);
    *(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) = (*(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) & 0xf7) | (*(u8 *)((int)&pstHwReg->stRegVen0.gop_0 + 3) & 1) << 3;
    if (pstMheOps->pstFrameParam->u16Poc != 0)
    {
        *(u16 *)&pSVar3->stMcg.u32ClkSet0 = (*(u16 *)&pSVar3->stMcg.u32ClkSet0 & 0xf0f) | 0xe0f0;
        *(u16 *)&pSVar3->stMcg.u32ClkSet1 = (*(u16 *)&pSVar3->stMcg.u32ClkSet1 & 0xfe0f) | 0x170;
        *(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) = (*(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) & 0xfd) | (*(u8 *)((int)&pstHwReg->stRegVen1.sse_buf_1 + 2) & 1) << 1;
        *(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) = (*(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) & 0xfb) | (u8)(((*(u8 *)&pstHwReg->stRegVen1.gop_buf_2 & 3) >> 1) << 2);
        *(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) = (*(u8 *)((int)&pSVar3->stMcg.u32ClkSet1 + 1) & 0xf7) | (*(u8 *)((int)&pstHwReg->stRegVen0.gop_0 + 3) & 1) << 3;
    }
    if (((int)((u32)*(u8 *)((int)&pstHwReg->stRegVen0.deflicker_2 + 2) << 0x1b) < 0) && ((pSVar3->stDpbBufPool.u8LtrISaveBuf != 0 || ((int)((u32)*(u8 *)((int)&pstHwReg->stRegVen0.fm_10 + 1) << 0x1b) < 0))))
        *(u8 *)((int)&pstHwReg->stRegVen0.clk_force_on_0 + 3) = *(u8 *)((int)&pstHwReg->stRegVen0.clk_force_on_0 + 3) | 0x20;
    pstHwReg->stRegVen0.clk_set_0 = *(__typeof__(((struct _reg_reg_ven0_ *)0)->clk_set_0) *)&pSVar3->stMcg.u32ClkSet0;
    pstHwReg->stRegVen0.clk_set_1 = *(__typeof__(((struct _reg_reg_ven0_ *)0)->clk_set_1) *)&pSVar3->stMcg.u32ClkSet1;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMheOpsEncBuf(void *pVencOps)
{
    E_CODEC_RET EVar1;
    char *pu8Fmt;
    u32 uVar2;
    u32 uVar3;
    ST_HalFrameParam *pstFrameParam;
    ST_HalSeqParam *pstSeqParam;
    ST_HalMheOps *pstMheOps = pVencOps;

    pstSeqParam = pstMheOps->pstSeqParam;
    pstFrameParam = pstMheOps->pstFrameParam;
    if (pstFrameParam->u8EncHeaderFlag == 1)
    {
        EVar1 = HalMheSyntaxSeqCfg(&pstMheOps->stHalMheEncSyntax,pstSeqParam);
        if (EVar1 != E_CODEC_RET_SUCCESS)
        {
            VenLogE("%s %d. encode header fail %d\n","hal_mhe_ops.c",0x24d,EVar1);
            return EVar1;
        }
        pstMheOps->pstFrameParam->u8EncHeaderFlag = 0;
    }
    EVar1 = HalVencDpbManaOneFrame(pstMheOps->pstSeqParam,pstMheOps->pstFrameParam);
    if (EVar1 == E_CODEC_RET_SUCCESS)
    {
        EVar1 = HalVenOpsCaculateTmvpScale(pstSeqParam,pstFrameParam);
        if (EVar1 == E_CODEC_RET_SUCCESS)
        {
            EVar1 = HalMheSyntaxEncSliceHeader(&pstMheOps->stHalMheEncSyntax,pstSeqParam,pstFrameParam);
            if (EVar1 == E_CODEC_RET_SUCCESS)
                return E_CODEC_RET_SUCCESS;
            uVar3 = (u32)pstFrameParam->u16Poc;
            uVar2 = 0x260;
            pu8Fmt = "%s %d. syntax encode frame fail %d, poc=%d\n";
        }
        else
        {
            uVar3 = (u32)pstFrameParam->u16Poc;
            uVar2 = 0x25a;
            pu8Fmt = "%s %d. _HalMheOpsCaculateTmvpScale fail %d, poc=%d\n";
        }
    }
    else
    {
        uVar3 = (u32)pstFrameParam->u16Poc;
        uVar2 = 0x254;
        pu8Fmt = "%s %d. HalVencDpbManaOneFrame fail %d, poc=%d\n";
    }
    VenLogE(pu8Fmt,"hal_mhe_ops.c",uVar2,EVar1,uVar3);
    return EVar1;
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
    s64 lVar1;
    u32 uVar2;
    u32 uVar3;
    E_CODEC_RET v2;
    uint16 uVar4;
    int iVar5;
    u32 uVar6;
    ST_HalDpbBufMap *pSVar7;
    u32 uVar8;
    u32 uVar9;
    void *pvVar10;
    ST_HalFrameParam *pstFrameParam;
    ST_HalSeqParam *pstSeqParam;
    u32 uVar11;
    uint32 uVar12;
    unsigned char bVar13;
    u64 uVar14;
    u64 v1;
    u32 local_30;
    int local_2c;
    ST_HalMheOps *pstMheOps = pVencOps;

    pstSeqParam = pstMheOps->pstSeqParam;
    pstFrameParam = pstMheOps->pstFrameParam;
    pvVar10 = pstSeqParam->stDumpRegMapBuf.pVirtAddr;
    iVar5 = *(int *)((int)pvVar10 + 0x44);
    pstFrmDoneInfo->s32BitStreamSize = iVar5;
    pstFrmDoneInfo->u32DpbLastAddr[0] = *(uint32 *)((int)pvVar10 + 0x58);
    pstFrmDoneInfo->u32DpbLastAddr[1] = *(uint32 *)((int)pvVar10 + 0x5c);
    pstFrmDoneInfo->u32IfcLastAddr[0] = *(uint32 *)((int)pvVar10 + 0x34);
    pstFrmDoneInfo->u32IfcLastAddr[1] = *(uint32 *)((int)pvVar10 + 0x38);
    uVar6 = *(u32 *)((int)pvVar10 + 0xf4);
    *(u32 *)&pstFrmDoneInfo->s64Sse = *(u32 *)((int)pvVar10 + 0xf0);
    *(u32 *)((int)&pstFrmDoneInfo->s64Sse + 4) = uVar6;
    pstFrmDoneInfo->u32AccQp = *(uint32 *)((int)pvVar10 + 0xe8);
    pstFrmDoneInfo->u32AvgQp = (u32)*(u8 *)((int)pvVar10 + 0xe7);
    pstFrmDoneInfo->u32SkipAccQp = *(uint32 *)((int)pvVar10 + 0xec);
    pstFrmDoneInfo->u32AccGmb = *(u32 *)((int)pvVar10 + 0xe0) & 0xfffffff;
    pstFrmDoneInfo->u32SkipCnt = (u32)(*(u8 *)((int)pvVar10 + 0xe3) >> 4) | (*(u32 *)((int)pvVar10 + 0xe4) & 0xffffff) << 4;
    pstFrmDoneInfo->u32Intra32x32Count = *(u32 *)((int)pvVar10 + 0x180) >> 4;
    pstFrmDoneInfo->u32Intra16x16Count = *(u32 *)((int)pvVar10 + 400) >> 2;
    pstFrmDoneInfo->u32Intra8x8Count = *(uint32 *)((int)pvVar10 + 0x1a0);
    pstFrmDoneInfo->u32Intra4x4Count = *(int *)((int)pvVar10 + 0x1b0) << 2;
    pstFrmDoneInfo->u32Inter32x32Count = (u32)(*(int *)((int)pvVar10 + 0x188) + *(int *)((int)pvVar10 + 0x184)) >> 4;
    pstFrmDoneInfo->u32Inter16x16Count = (u32)(*(int *)((int)pvVar10 + 0x198) + *(int *)((int)pvVar10 + 0x194)) >> 2;
    pstFrmDoneInfo->u32Inter8x8Count = *(int *)((int)pvVar10 + 0x1a8) + *(int *)((int)pvVar10 + 0x1a4) ;
    pstFrmDoneInfo->u32SkipCount = *(int *)((int)pvVar10 + 0x18c) + *(int *)((int)pvVar10 + 0x19c) + *(int *)((int)pvVar10 + 0x1ac);
    pstFrmDoneInfo->u32IntraCount = *(int *)((int)pvVar10 + 0x180) + *(int *)((int)pvVar10 + 400) + *(int *)((int)pvVar10 + 0x1a0) + *(int *)((int)pvVar10 + 0x1b0);
    pstFrmDoneInfo->u32InterCount = *(int *)((int)pvVar10 + 0x184) + *(int *)((int)pvVar10 + 0x194) + *(int *)((int)pvVar10 + 0x1a4);
    pstFrmDoneInfo->u32MergeCount = *(int *)((int)pvVar10 + 0x188) + *(int *)((int)pvVar10 + 0x198) + *(int *)((int)pvVar10 + 0x1a8);
    pstFrmDoneInfo->u32Pu32EtSkipNumber = *(uint32 *)((int)pvVar10 + 0x1d8);
    *(u32 *)&pstFrmDoneInfo->u64Pu32EtSkipCost = *(u32 *)((int)pvVar10 + 0x1d0);
    *(u32 *)((int)&pstFrmDoneInfo->u64Pu32EtSkipCost + 4) = 0;
    *(u32 *)((int)&pstFrmDoneInfo->u64Pu32EtSkipCost + 4) = *(u32 *)((int)pvVar10 + 0x1d4);
    pstFrmDoneInfo->u16BspCrc = *(uint16 *)((int)pvVar10 + 0x1ce);
    pstFrmDoneInfo->s32BitStreamSize = iVar5 + pstFrmDoneInfo->u32TotalAddBufferSize;
    pstFrameParam->u32RecYsize = (*(int *)((int)pvVar10 + 0xd8) * 0x10 + 0x3fU) & 0xffffffc0;
    pstFrameParam->u32RecUvsize = (*(int *)((int)pvVar10 + 0xdc) * 0x10 + 0x3fU) & 0xffffffc0;
    pSVar7 = pstFrameParam->pstRecBufMap;
    if (pSVar7 != NULL)
    {
        bVar13 = (int)((u32)*(u16 *)((int)pvVar10 + 0xce) << 0x1e) < 0;
        if (bVar13)
        {
            uVar4 = *(uint16 *)((int)pvVar10 + 0xcc);
        }
        else
        {
            uVar4 = 0x3ff;
            pSVar7->u16RecFullBlkX[0] = 0x3ff;
            pSVar7 = pstFrameParam->pstRecBufMap;
        }
        if (bVar13)
        {
            pSVar7->u16RecFullBlkX[0] = uVar4;
            pSVar7 = pstFrameParam->pstRecBufMap;
            uVar4 = *(uint16 *)((int)pvVar10 + 0xca);
        }
        pSVar7->u16RecFullBlkY[0] = uVar4;
        if ((int)((u32)*(u16 *)((int)pvVar10 + 0xce) << 0x1f) < 0)
        {
            pstFrameParam->pstRecBufMap->u16RecFullBlkX[1] = *(uint16 *)((int)pvVar10 + 200);
            pstFrameParam->pstRecBufMap->u16RecFullBlkY[1] = *(uint16 *)((int)pvVar10 + 0xc6);
        }
        else
        {
            pstFrameParam->pstRecBufMap->u16RecFullBlkX[1] = 0x3ff;
            pstFrameParam->pstRecBufMap->u16RecFullBlkY[1] = 0x3ff;
        }
    }
    iVar5 = ((int)(0xed4e000) / (int)((u32)pstSeqParam->stResParam.u16EncWidth));
    uVar2 = ((int)(iVar5) / (int)((u32)pstSeqParam->stResParam.u16EncHeight));
    uVar8 = *(int *)((int)pvVar10 + 0x7c) - *(int *)((int)pvVar10 + 0x9c);
    lVar1 = (u64)uVar8 * (u64)uVar2;
    local_2c = (int)((u64)lVar1 >> 0x20);
    local_30 = (u32)lVar1;
    uVar14 = ((u64)((((u64)(u32)((uVar8 * ((int)uVar2 >> 0x1f) + local_2c) * 0x10 | local_30 >> 0x1c) << 32) | (u32)(local_30 << 4))) / (u64)(1000000));
    if (pstSeqParam->u8PreLoadEnable == 0)
    {
        uVar8 = 0;
    }
    else
        uVar8 = 0x168;
    uVar12 = (uint32)(uVar14 + uVar8);
    uVar9 = *(int *)((int)pvVar10 + 0x78) + *(int *)((int)pvVar10 + 0x90);
    lVar1 = (u64)uVar9 * (u64)uVar2;
    uVar3 = (u32)lVar1;
    uVar11 = uVar3 << 4;
    uVar2 = (uVar9 * ((int)uVar2 >> 0x1f) + (int)((u64)lVar1 >> 0x20)) * 0x10 | uVar3 >> 0x1c;
    v1 = ((u64)((((u64)(u32)(uVar2) << 32) | (u32)(uVar11))) / (u64)(1000000));
    *(uint32 *)&pstFrmDoneInfo->u64TotalEmi = uVar12;
    *(int *)((int)&pstFrmDoneInfo->u64BsEmi + 4) = (int)(v1 >> 0x20);
    *(int *)((int)&pstFrmDoneInfo->u64TotalEmi + 4) = (int)((uVar14 + uVar8) >> 0x20);
    *(int *)&pstFrmDoneInfo->u64BsEmi = (int)v1;
    if (pstFrameParam->u16Poc != 0)
        pstFrmDoneInfo->u32Bw = uVar12;
    bVar13 = uVar2 == 0;
    if (uVar2 == 0)
        bVar13 = uVar11 < 1000000;
    if (!bVar13)
        VenLogW("chn %d bs emi %llu\n",(u32)pstSeqParam->u8CtxId,v1);
    v2 = HalVencDpbDoneFrame(pstSeqParam,pstFrameParam,pstFrmDoneInfo);
    if (v2 != E_CODEC_RET_SUCCESS)
        VenLogE("%s %d. HalVencDpbDoneFrame fail %d, poc=%d\n","hal_mhe_ops.c",0x2ee,v2, (u32)pstFrameParam->u16Poc);
    return v2;
}

E_CODEC_RET HalMheOpsStreamOn(void *pVencOps)
{
    E_CODEC_RET v2;
    ST_HalMheOps *pstMheOps = pVencOps;

    v2 = HalVencDpbInit(pstMheOps->pstSeqParam);
    if (v2 == E_CODEC_RET_SUCCESS)
    {
        _HalMheOpsGenScalingList(pstMheOps);
    }
    else
        VenLogE("%s %d. dpb stream on fail %d\n","hal_mhe_ops.c",0x300,v2);
    return v2;
}

E_CODEC_RET HalMheOpsRelease(void *pVencOps)
{
    ST_HalMheOps *pstMheOps = pVencOps;

    if (!pstMheOps)
    {
        VenLogE("[%s_%d]release with pstMheOps = NULL\n", __FUNCTION__, 0x314);
        return E_CODEC_RET_FAIL;
    }

    VEN_MEM_FREE(pstMheOps, 877);

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalMheOpsAcquire(void **ppVencOps, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    u32 *p0;
    uint32 uVar1;
    int iVar2;
    uint32 uVar3;
    int iVar4;
    u32 uVar5;
    u32 uVar6;
    int iVar7;

    p0 = CamOsMemCalloc(1,0x1e8);
    if (p0 == NULL)
    {
        CamOsPrintf("[%s:%u] MemAlloc ERR\n","HalMheOpsAcquire",0x32c);
        VenLogE("[%s_%d]memory alloc pstMheOps fail\n","HalMheOpsAcquire",0x32f);
    }
    else
    {
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
        CamOsMemset(p0,0,0x1e8);
        *p0 = (u32)pstSeqParam;
        p0[1] = (u32)pstFrameParam;
        HalMheSyntaxInit((ST_HalMheEncSyntax *)(p0 + 2));
        uVar1 = p0[0x60];
        uVar3 = p0[0x61];
        uVar5 = p0[0x62];
        *(u32 *)&pstSeqParam->stAv1eVui = p0[0x5f];
        pstSeqParam->stAv1eVui.stAv1eTimingInfo.u32NumUnintsInDisplayTick = uVar1;
        pstSeqParam->stAv1eVui.stAv1eTimingInfo.u32TimeScale = uVar3;
        *(u32 *)&pstSeqParam->stAv1eVui.stAv1eTimingInfo.s8EqualPictureInterval = uVar5;
        uVar5 = p0[100];
        uVar1 = p0[0x65];
        uVar6 = p0[0x66];
        pstSeqParam->stAv1eVui.stAv1eTimingInfo.u32NumTicksPerPictureMinus1 = p0[99];
        *(u32 *)((int)&pstSeqParam->stAv1eVui + 0x14) = uVar5;
        pstSeqParam->stAv1eVui.stBufferModel.u32NumUnitsInDecodingTick = uVar1;
        *(s8 *)((int)&pstSeqParam->stAv1eVui + 0x1c) = (s8)uVar6;
        *(s8 *)((int)&pstSeqParam->stAv1eVui + 0x1d) = (s8)((u32)uVar6 >> 8);
        *(s8 *)((int)&pstSeqParam->stAv1eVui + 0x1e) = (s8)((u32)uVar6 >> 0x10);
        *(s8 *)((int)&pstSeqParam->stAv1eVui + 0x1f) = (s8)((u32)uVar6 >> 0x18);
        iVar2 = p0[0x68];
        iVar4 = p0[0x69];
        iVar7 = p0[0x6a];
        *(u32 *)((int)&pstSeqParam->stAv1eVui + 0x20) = p0[0x67];
        pstSeqParam->stAv1eVui.s32OperatingPointsCntMinus1 = iVar2;
        pstSeqParam->stAv1eVui.s32OperatingPointIdc[0] = iVar4;
        pstSeqParam->stAv1eVui.s32OperatingPointIdc[1] = iVar7;
        *ppVencOps = p0;
    }
    return (u32)(p0 == NULL);
}
