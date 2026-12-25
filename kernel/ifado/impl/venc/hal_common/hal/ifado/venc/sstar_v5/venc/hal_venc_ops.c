#include "inc/hal_venc_ops.h"

#include "../../../../common/inc/hal_math.h"
#include "../../../../common/inc/hal_vcodec_common.h"
#include "../../inc/fwRiscvIf.h"
#include "../../inc/reg/reg_dumpreg.h"
#include "cam_os_wrapper.h"

#define VENC_FILE_NAME "hal_venc_ops.c"

#define VEN_ADDR_LOW(addr)         ((uint32)((addr) >> 4))
#define VEN_ALIGN_32(value)        (((value) + 31) / 32 * 32)
#define VEN_ALL_P_FRAME            0x55555555
#define VEN_RING_END_MAX           0xffffffff
#define VEN_REC_Y_SIZE_MAX         0x7fffff
#define VEN_REC_C_SIZE_MAX         0x3fffff
#define VEN_UDMA_PAYLOAD_MAX       0xffffff
#define VEN_DTCM_FRAME_PARAM_ADDR  0x60
#define VEN_DTCM_ALG_LUT_ADDR      0x480
#define VEN_DTCM_QP_MAP_ADDR0      0x580
#define VEN_DTCM_QP_MAP_ADDR1      0x5a0
#define VEN_DTCM_LAMBDA_MAP_ADDR0  0x5c0
#define VEN_DTCM_LAMBDA_MAP_ADDR1  0x5e0
#define VEN_DUMP_FRAME_INFO        0x3800
#define VEN_DUMP_SSE               0x8
#define VEN_DUMP_IRQ_ERR           0xe
#define VEN_DUMP_IFC_ERR           0x1e0
#define VEN_DUMP_BUF_ERR           0x1f
#define VEN_SCDN_COEF_RATIO_4_5    0x14a529
#define VEN_SCDN_COEF_RATIO_5_8    0x199999
#define VEN_RISCV_ENTRY_NUM        4
#define VEN_RISCV_ENTRY_REG_NUM    8
#define VEN_RISCV_STATUS_NAME_SIZE 64

extern uint32 g_u32MultiEntryLogEnable;

static E_CODEC_RET _HalVencOpsVencCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalVencHwReg *pstHwReg)
{
    ST_HalCurFrameRcInfo  *pstCurFrameRcInfo  = &pstFrameParam->stCurFrameRcInfo;
    ST_HalCurFrameMapInfo *pstCurFrameMapInfo = &pstFrameParam->stCurFrameMapInfo;
    reg_reg_ven0          *pstRegVen0         = &pstHwReg->stRegVen0;
    reg_reg_ven1          *pstRegVen1         = &pstHwReg->stRegVen1;
    ST_HalResParam        *pstResParam        = &pstSeqParam->stResParam;
    ST_HalDpbBufPool      *pstDpbBufPool      = &pstSeqParam->stDpbBufPool;
    ST_BlockInfoParam     *pstBlockInfo       = pstSeqParam->stBlockInfoParam;
    uint32                 u32AlignEncWidth   = VEN_ALIGN_32(pstResParam->u16EncWidth);
    uint32                 u32AlignEncHeigh   = VEN_ALIGN_32(pstResParam->u16EncHeight);
    uint32                 u32RingSize;

    pstRegVen0->reg_ven_frame_id = (pstFrameParam->u32FrameCnt << 6) | (pstSeqParam->u8CtxId & 0x3f);

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ)
    {
        pstRegVen0->reg_ven_riscv_header_en = 1;
        pstRegVen0->reg_ven_uv_swap         = pstResParam->eVencFmt != E_HAL_VENC_FMT_NV12;
        pstRegVen0->reg_ven_src_width       = pstResParam->u16SourceWidth;
        pstRegVen0->reg_ven_src_height      = pstResParam->u16SourceHeight;
        pstRegVen1->reg_ven_prp_pic_width   = pstResParam->u16EncWidth;
        pstRegVen1->reg_ven_prp_pic_height  = pstResParam->u16EncHeight;

        pstRegVen0->reg_ven_reg_init_adr      = VEN_ADDR_LOW(pstSeqParam->stRegMapBuf.u64PhyAddr);
        pstRegVen0->reg_ven_reg_init_en       = 1;
        pstRegVen0->reg_ven_reg_init_len_min1 = pstSeqParam->u16RegisterNum - 1;

        pstRegVen0->reg_ven_cur_y_right_padding = u32AlignEncWidth - pstResParam->u16EncWidth;
        pstRegVen0->reg_ven_cur_y_down_padding  = u32AlignEncHeigh - pstResParam->u16EncHeight;
        pstRegVen0->reg_ven_cur_c_right_padding = (u32AlignEncWidth - pstResParam->u16EncWidth) / 2;
        pstRegVen0->reg_ven_cur_c_down_padding  = (u32AlignEncHeigh - pstResParam->u16EncHeight) / 2;

        pstRegVen1->reg_ven_preload_en   = pstSeqParam->u8PreLoadEnable;
        pstRegVen0->reg_ven_rec_buf_mode = pstSeqParam->u8RecRefRingEnable ? 1 : 0;
        pstRegVen0->reg_ven_ref_buf_mode = pstSeqParam->u8RecRefRingEnable ? 1 : 0;
        pstRegVen1->reg_ven_rec_mode_0   = pstSeqParam->u8RecRefRingEnable ? 1 : 0;
        pstRegVen1->reg_ven_rec_mode_1   = pstSeqParam->u8RecRefRingEnable ? 1 : 0;

        pstRegVen0->reg_ven_bs_emi_0_start_adr    = VEN_ADDR_LOW(pstFrameParam->stEntoryImiBuf.u64PhyAddr);
        pstRegVen0->reg_ven_bs_emi_0_buf_len_min1 = (pstFrameParam->stEntoryImiBuf.u32Size >> 4) - 1;
        pstRegVen0->reg_ven_bs_emi_1_start_adr    = VEN_ADDR_LOW(pstSeqParam->pstEntropyBuf1->u64PhyAddr);
        pstRegVen0->reg_ven_bs_emi_1_buf_len_min1 = (pstSeqParam->pstEntropyBuf1->u32Size >> 4) - 1;

        pstRegVen1->reg_ven_bs_imi_start_addr     = VEN_ADDR_LOW(pstFrameParam->stBsImiBuf.u64PhyAddr);
        pstRegVen1->reg_ven_bs_imi_buf_len_min1   = (pstFrameParam->stBsImiBuf.u32Size >> 4) - 1;
        pstRegVen1->reg_ven_lf_imi_0_start_addr   = VEN_ADDR_LOW(pstFrameParam->stLf0ImiBuf.u64PhyAddr);
        pstRegVen1->reg_ven_lf_imi_0_buf_len_min1 = (pstFrameParam->stLf0ImiBuf.u32Size >> 4) - 1;
        pstRegVen1->reg_ven_lf_imi_1_start_addr   = VEN_ADDR_LOW(pstFrameParam->stLf1ImiBuf.u64PhyAddr);
        pstRegVen1->reg_ven_lf_imi_1_buf_len_min1 = (pstFrameParam->stLf1ImiBuf.u32Size >> 4) - 1;
        pstRegVen1->reg_ven_lf_imi_2_start_addr   = VEN_ADDR_LOW(pstFrameParam->stLf2ImiBuf.u64PhyAddr);
        pstRegVen1->reg_ven_lf_imi_2_buf_len_min1 = (pstFrameParam->stLf2ImiBuf.u32Size >> 4) - 1;
        pstRegVen1->reg_ven_lf_imi_3_start_addr   = VEN_ADDR_LOW(pstFrameParam->stLf3ImiBuf.u64PhyAddr);
        pstRegVen1->reg_ven_lf_imi_3_buf_len_min1 = (pstFrameParam->stLf3ImiBuf.u32Size >> 4) - 1;
        pstRegVen1->reg_ven_lf_imi_4_start_addr   = VEN_ADDR_LOW(pstFrameParam->stLf4ImiBuf.u64PhyAddr);
        pstRegVen1->reg_ven_lf_imi_4_buf_len_min1 = (pstFrameParam->stLf4ImiBuf.u32Size >> 4) - 1;
        pstRegVen1->reg_ven_lf_imi_5_start_addr   = VEN_ADDR_LOW(pstFrameParam->stLf5ImiBuf.u64PhyAddr);
        pstRegVen1->reg_ven_lf_imi_5_buf_len_min1 = (pstFrameParam->stLf5ImiBuf.u32Size >> 4) - 1;

        if (pstFrameParam->u8OutputEs == 1)
        {
            pstRegVen0->reg_ven_cur_face_en = 1;
        }
        else if (pstFrameParam->u8OutputYuv == 1)
        {
            pstRegVen0->reg_ven_cur_face_en = 0;
        }

        pstRegVen0->reg_ven_dtcm0_init_emi_adr  = VEN_ADDR_LOW(pstSeqParam->stRiscvFrameBuf.u64PhyAddr);
        pstRegVen0->reg_ven_dtcm0_init_mem_adr  = VEN_DTCM_FRAME_PARAM_ADDR;
        pstRegVen0->reg_ven_dtcm0_init_en       = 1;
        pstRegVen0->reg_ven_dtcm0_init_len_min1 = (pstSeqParam->stRiscvFrameBuf.u32Size >> 2) - 1;
        pstRegVen0->reg_ven_dtcm0_init_step     = 0;

        pstRegVen1->reg_ven_frm_watch_dog_en  = 1;
        pstRegVen1->reg_ven_blk_watch_dog_en  = 1;
        pstRegVen1->reg_ven_rsv_watch_dog_en  = 1;
        pstRegVen1->reg_ven_frm_watch_dog_per = 0xbff;
        pstRegVen1->reg_ven_blk_watch_dog_per = 0x1ff;

        pstRegVen1->reg_ven_dump_en |= VEN_DUMP_FRAME_INFO;
        pstRegVen1->reg_ven_frame_dump_start_addr = VEN_ADDR_LOW(pstSeqParam->stDumpRegMapBuf.u64PhyAddr);
        pstRegVen1->reg_ven_rsv_dump1_start_addr  = VEN_ADDR_LOW(pstSeqParam->stFrameDumpMapBuf.u64PhyAddr);
        pstRegVen1->reg_ven_rsv_dump1_buf_len_m1  = (pstSeqParam->stFrameDumpMapBuf.u32Size >> 12) - 1;

        pstRegVen0->reg_ven_me_use_mvcost = pstResParam->u16EncWidth > 512 ? 1 : 0;

        if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA && pstSeqParam->eInputCompressMode != E_COMPRESS_MODE_IFC)
        {
            pstRegVen1->reg_ven_inplace_prp_enable = 1;
        }
        else
        {
            pstRegVen1->reg_ven_inplace_prp_enable = 0;
        }
    }

    if (pstCurFrameRcInfo->u8ScalingListMode)
    {
        pstRegVen0->reg_ven_scaling_list_init_adr      = VEN_ADDR_LOW(pstSeqParam->stScalingListBuf.u64PhyAddr);
        pstRegVen0->reg_ven_scaling_list_init_len_min1 = 163;
        pstRegVen0->reg_ven_scaling_list_init_en       = 1;
    }
    else
    {
        pstRegVen0->reg_ven_scaling_list_init_adr      = 0;
        pstRegVen0->reg_ven_scaling_list_init_len_min1 = 0;
        pstRegVen0->reg_ven_scaling_list_init_en       = 0;
    }

    if (pstFrameParam->u8OutputEs == 1)
    {
        pstRegVen0->reg_ven_ctrl_id   = pstFrameParam->u8SFrame ? 6 : 0;
        pstRegVen0->reg_ven_scdn_mode = pstFrameParam->u8OutputYuv == 1 ? 0 : 1;
    }
    else if (pstFrameParam->u8OutputYuv == 1)
    {
        pstRegVen0->reg_ven_ctrl_id   = 5;
        pstRegVen0->reg_ven_scdn_mode = 2;
    }
    else
    {
        VenLogE("[%s:%d] no es or yuv output \n", VENC_FILE_NAME, 183);
        return E_CODEC_RET_FAIL;
    }

    pstRegVen0->reg_ven_frame_type = pstFrameParam->u16Poc == 0 ? 0 : VEN_ALL_P_FRAME;

    pstRegVen1->reg_ven_prp_pic_ybase   = VEN_ADDR_LOW(pstFrameParam->stInputBuf[0].u64PhyAddr);
    pstRegVen1->reg_ven_prp_pic_ystride = pstFrameParam->stInputBuf[0].u32Stride;
    pstRegVen1->reg_ven_prp_pic_cbase   = VEN_ADDR_LOW(pstFrameParam->stInputBuf[1].u64PhyAddr);
    pstRegVen1->reg_ven_prp_pic_cstride = pstFrameParam->stInputBuf[1].u32Stride;

    if (pstFrameParam->pstSseRefBuf && pstCurFrameRcInfo->u8IfbcLevel0Flag == 1)
    {
        pstRegVen1->reg_ven_sse_load_start_addr = VEN_ADDR_LOW(pstFrameParam->pstSseRefBuf->u64PhyAddr);
        pstRegVen1->reg_ven_sse_load_len_min1   = (pstFrameParam->pstSseRefBuf->u32Size >> 4) - 1;
        pstRegVen1->reg_ven_sse_load_en         = 1;
    }
    else
    {
        pstRegVen1->reg_ven_sse_load_start_addr = 0;
        pstRegVen1->reg_ven_sse_load_len_min1   = 0;
        pstRegVen1->reg_ven_sse_load_en         = 0;
    }

    if (pstFrameParam->pstSseRecBuf)
    {
        pstRegVen1->reg_ven_dump_en |= VEN_DUMP_SSE;
        pstRegVen1->reg_ven_psnr_dump_start_addr = VEN_ADDR_LOW(pstFrameParam->pstSseRecBuf->u64PhyAddr);
    }
    else
    {
        pstRegVen1->reg_ven_dump_en &= ~VEN_DUMP_SSE;
        pstRegVen1->reg_ven_psnr_dump_start_addr = 0;
    }

    if (pstFrameParam->pstGopFaceFlagRefBuf && pstCurFrameRcInfo->u8IfbcLevel0Flag == 1)
    {
        pstRegVen0->reg_ven_last_gop_flag_en    = 1;
        pstRegVen1->reg_ven_gop_load_en         = 1;
        pstRegVen1->reg_ven_gop_load_len_min1   = (pstFrameParam->pstGopFaceFlagRefBuf->u32Size >> 4) - 1;
        pstRegVen1->reg_ven_gop_load_start_addr = VEN_ADDR_LOW(pstFrameParam->pstGopFaceFlagRefBuf->u64PhyAddr);
    }
    else
    {
        pstRegVen0->reg_ven_last_gop_flag_en    = 0;
        pstRegVen1->reg_ven_gop_load_en         = 0;
        pstRegVen1->reg_ven_gop_load_len_min1   = 0;
        pstRegVen1->reg_ven_gop_load_start_addr = 0;
    }

    if (pstFrameParam->pstGopFaceFlagRecBuf)
    {
        pstRegVen1->reg_ven_gop_dump_en         = 1;
        pstRegVen1->reg_ven_gop_dump_len_min1   = (pstFrameParam->pstGopFaceFlagRecBuf->u32Size >> 4) - 1;
        pstRegVen1->reg_ven_gop_dump_start_addr = VEN_ADDR_LOW(pstFrameParam->pstGopFaceFlagRecBuf->u64PhyAddr);
    }
    else
    {
        pstRegVen1->reg_ven_gop_dump_en         = 0;
        pstRegVen1->reg_ven_gop_dump_len_min1   = 0;
        pstRegVen1->reg_ven_gop_dump_start_addr = 0;
    }

    pstRegVen0->reg_ven_iframe_use_ref = pstCurFrameRcInfo->u8IfbcLevel0Flag;
    if (pstRegVen0->reg_ven_frame_type != 0)
    {
        pstRegVen0->reg_ven_pme_en = 1;
        pstRegVen0->reg_ven_ime_en = 1;
        pstRegVen0->reg_ven_fme_en = 1;
        pstRegVen0->reg_ven_ref_en = 1;
        pstRegVen0->reg_ven_tmv_en = 1;
        pstRegVen0->reg_ven_sad_en = 1;
    }
    else
    {
        pstRegVen0->reg_ven_pme_en = 0;
        pstRegVen0->reg_ven_ime_en = 0;
        pstRegVen0->reg_ven_fme_en = 0;
        pstRegVen0->reg_ven_ref_en = pstCurFrameRcInfo->u8IfbcLevel0Flag;
        pstRegVen0->reg_ven_tmv_en = 0;
        pstRegVen0->reg_ven_sad_en = 0;
    }
    pstRegVen0->reg_ven_mc_en = 1;

    pstRegVen0->reg_ven_rec_fbc_en = (pstFrameParam->pstRecBufMap && pstFrameParam->pstRecBufMap->stIfcHeaderBuf[0].u64PhyAddr)
                                     || (pstFrameParam->pstRefBufMap && pstFrameParam->pstRefBufMap->stIfcHeaderBuf[0].u64PhyAddr);
    pstRegVen0->reg_ven_fbc_head_remap_en = 1;
    pstRegVen0->reg_ven_fbc_body_remap_en = 1;

    if (pstFrameParam->pstRecBufMap)
    {
        pstRegVen0->reg_ven_rec_buf_w_en     = 1;
        pstRegVen0->reg_ven_rec_y_ring_start = VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->stDpbBuf[0].u64PhyAddr);
        pstRegVen0->reg_ven_rec_y_start_addr = VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->u64DpbWriteStartAddr[0]);
        pstRegVen0->reg_ven_rec_y_ring_end =
            VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->stDpbBuf[0].u64PhyAddr + pstFrameParam->pstRecBufMap->stDpbBuf[0].u32Size) - 1;
        pstRegVen0->reg_ven_rec_c_ring_start = VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->stDpbBuf[1].u64PhyAddr);
        pstRegVen0->reg_ven_rec_c_start_addr = VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->u64DpbWriteStartAddr[1]);
        pstRegVen0->reg_ven_rec_c_ring_end =
            VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->stDpbBuf[1].u64PhyAddr + pstFrameParam->pstRecBufMap->stDpbBuf[1].u32Size) - 1;

        if (pstDpbBufPool->u8LtrISaveBuf)
        {
            if (pstFrameParam->u16Poc == 0)
            {
                pstRegVen0->reg_ven_rec_y_buf_size       = VEN_REC_Y_SIZE_MAX;
                pstRegVen0->reg_ven_rec_c_buf_size       = VEN_REC_C_SIZE_MAX;
                pstRegVen0->reg_ven_rec_y_buf_level_size = VEN_ADDR_LOW(pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u64PhyAddr) - 1024 - 1
                                                           - VEN_ADDR_LOW(pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u64PhyAddr);
                pstRegVen0->reg_ven_rec_c_buf_level_size = VEN_ADDR_LOW(pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u64PhyAddr) - 512 - 1
                                                           - VEN_ADDR_LOW(pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u64PhyAddr);
            }
            else
            {
                pstRegVen0->reg_ven_rec_y_buf_size       = (pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u32Size >> 4) - 1;
                pstRegVen0->reg_ven_rec_c_buf_size       = (pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u32Size >> 4) - 1;
                pstRegVen0->reg_ven_rec_y_buf_level_size = VEN_REC_Y_SIZE_MAX;
                pstRegVen0->reg_ven_rec_c_buf_level_size = VEN_REC_C_SIZE_MAX;
            }
        }
        else if (pstDpbBufPool->u8SaveBuf)
        {
            pstRegVen0->reg_ven_rec_y_buf_size       = (pstDpbBufPool->u32ReconFbYSizeBuf0 >> 4) - 1;
            pstRegVen0->reg_ven_rec_c_buf_size       = (pstDpbBufPool->u32ReconFbUvSizeBuf0 >> 4) - 1;
            pstRegVen0->reg_ven_rec_y_buf_level_size = VEN_REC_Y_SIZE_MAX;
            pstRegVen0->reg_ven_rec_c_buf_level_size = VEN_REC_C_SIZE_MAX;
        }
        else
        {
            pstRegVen0->reg_ven_rec_y_buf_size       = VEN_REC_Y_SIZE_MAX;
            pstRegVen0->reg_ven_rec_c_buf_size       = VEN_REC_C_SIZE_MAX;
            pstRegVen0->reg_ven_rec_y_buf_level_size = VEN_REC_Y_SIZE_MAX;
            pstRegVen0->reg_ven_rec_c_buf_level_size = VEN_REC_C_SIZE_MAX;
        }
    }
    else
    {
        pstRegVen0->reg_ven_rec_buf_w_en         = 0;
        pstRegVen0->reg_ven_rec_y_ring_start     = 0;
        pstRegVen0->reg_ven_rec_y_start_addr     = 0;
        pstRegVen0->reg_ven_rec_y_ring_end       = VEN_RING_END_MAX;
        pstRegVen0->reg_ven_rec_c_ring_start     = 0;
        pstRegVen0->reg_ven_rec_c_start_addr     = 0;
        pstRegVen0->reg_ven_rec_c_ring_end       = VEN_RING_END_MAX;
        pstRegVen0->reg_ven_rec_y_buf_size       = VEN_REC_Y_SIZE_MAX;
        pstRegVen0->reg_ven_rec_c_buf_size       = VEN_REC_C_SIZE_MAX;
        pstRegVen0->reg_ven_rec_y_buf_level_size = VEN_REC_Y_SIZE_MAX;
        pstRegVen0->reg_ven_rec_c_buf_level_size = VEN_REC_C_SIZE_MAX;
    }

    if (pstFrameParam->pstRecBufMap && pstFrameParam->pstRecBufMap->stIfcHeaderBuf[0].u64PhyAddr)
    {
        pstRegVen0->reg_ven_rec_y_header_ring_start = VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->stIfcHeaderBuf[0].u64PhyAddr);
        pstRegVen0->reg_ven_rec_y_header_start_addr = VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->u64IfcWriteStartAddr[0]);
        pstRegVen0->reg_ven_rec_y_header_ring_end =
            VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->stIfcHeaderBuf[0].u64PhyAddr + pstFrameParam->pstRecBufMap->stIfcHeaderBuf[0].u32Size) - 1;
        pstRegVen0->reg_ven_rec_c_header_ring_start = VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->stIfcHeaderBuf[1].u64PhyAddr);
        pstRegVen0->reg_ven_rec_c_header_start_addr = VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->u64IfcWriteStartAddr[1]);
        pstRegVen0->reg_ven_rec_c_header_ring_end =
            VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->stIfcHeaderBuf[1].u64PhyAddr + pstFrameParam->pstRecBufMap->stIfcHeaderBuf[1].u32Size) - 1;
    }
    else
    {
        pstRegVen0->reg_ven_rec_y_header_ring_start = 0;
        pstRegVen0->reg_ven_rec_y_header_start_addr = 0;
        pstRegVen0->reg_ven_rec_y_header_ring_end   = VEN_RING_END_MAX;
        pstRegVen0->reg_ven_rec_c_header_ring_start = 0;
        pstRegVen0->reg_ven_rec_c_header_start_addr = 0;
        pstRegVen0->reg_ven_rec_c_header_ring_end   = VEN_RING_END_MAX;
    }

    if (pstFrameParam->pstRefBufMap)
    {
        pstRegVen0->reg_ven_ref_buf_r_en     = 1;
        pstRegVen0->reg_ven_ref_y_ring_start = VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->stDpbBuf[0].u64PhyAddr);
        pstRegVen0->reg_ven_ref_y_start_addr = VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->u64DpbReadStartAddr[0]);
        pstRegVen0->reg_ven_ref_y_ring_end =
            VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->stDpbBuf[0].u64PhyAddr + pstFrameParam->pstRefBufMap->stDpbBuf[0].u32Size) - 1;
        pstRegVen0->reg_ven_ref_c_ring_start = VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->stDpbBuf[1].u64PhyAddr);
        pstRegVen0->reg_ven_ref_c_start_addr = VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->u64DpbReadStartAddr[1]);
        pstRegVen0->reg_ven_ref_c_ring_end =
            VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->stDpbBuf[1].u64PhyAddr + pstFrameParam->pstRefBufMap->stDpbBuf[1].u32Size) - 1;

        u32RingSize = HalVcodecMathUintMax(pstFrameParam->pstRefBufMap->stDpbBuf[0].u32Size, pstFrameParam->pstRefBufMap->stDpbBuf[1].u32Size);
        pstRegVen1->reg_ven_ref_y_ring_size = u32RingSize;
        pstRegVen1->reg_ven_ref_c_ring_size = u32RingSize;
    }
    else
    {
        pstRegVen0->reg_ven_ref_buf_r_en     = 0;
        pstRegVen0->reg_ven_ref_y_ring_start = 0;
        pstRegVen0->reg_ven_ref_y_start_addr = 0;
        pstRegVen0->reg_ven_ref_y_ring_end   = VEN_RING_END_MAX;
        pstRegVen0->reg_ven_ref_c_ring_start = 0;
        pstRegVen0->reg_ven_ref_c_start_addr = 0;
        pstRegVen0->reg_ven_ref_c_ring_end   = VEN_RING_END_MAX;
    }

    if (pstFrameParam->pstRefBufMap && pstFrameParam->pstRefBufMap->stIfcHeaderBuf[0].u64PhyAddr)
    {
        pstRegVen0->reg_ven_ref_y_header_ring_start = VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->stIfcHeaderBuf[0].u64PhyAddr);
        pstRegVen0->reg_ven_ref_y_header_start_addr = VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->u64IfcReadStartAddr[0]);
        pstRegVen0->reg_ven_ref_y_header_ring_end =
            VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->stIfcHeaderBuf[0].u64PhyAddr + pstFrameParam->pstRefBufMap->stIfcHeaderBuf[0].u32Size) - 1;
        pstRegVen0->reg_ven_ref_c_header_ring_start = VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->stIfcHeaderBuf[1].u64PhyAddr);
        pstRegVen0->reg_ven_ref_c_header_start_addr = VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->u64IfcReadStartAddr[1]);
        pstRegVen0->reg_ven_ref_c_header_ring_end =
            VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->stIfcHeaderBuf[1].u64PhyAddr + pstFrameParam->pstRefBufMap->stIfcHeaderBuf[1].u32Size) - 1;
    }
    else
    {
        pstRegVen0->reg_ven_ref_y_header_ring_start = 0;
        pstRegVen0->reg_ven_ref_y_header_start_addr = 0;
        pstRegVen0->reg_ven_ref_y_header_ring_end   = VEN_RING_END_MAX;
        pstRegVen0->reg_ven_ref_c_header_ring_start = 0;
        pstRegVen0->reg_ven_ref_c_header_start_addr = 0;
        pstRegVen0->reg_ven_ref_c_header_ring_end   = VEN_RING_END_MAX;
    }

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SLICE_TILE)
    {
        pstRegVen0->reg_ven_tile_width       = 0xff;
        pstRegVen0->reg_ven_tile_height      = 0xff;
        pstRegVen0->reg_ven_slice_height     = pstSeqParam->stMulitSlice.eSliceMode == 2 ? pstSeqParam->stMulitSlice.u16SliceRowCount : 0;
        pstRegVen0->reg_ven_tile_cnt_min1    = pstSeqParam->stMulitSlice.eSliceMode == 2 ? pstSeqParam->stMulitSlice.u8EncSliceNum - 1 : 0;
        pstRegVen0->reg_ven_depnd_ss_bit_cnt = 0;
        pstRegVen0->reg_ven_depnd_ss_mode    = 0;
        pstRegVen0->reg_ven_depnd_ss_sb_len  = 0;

        if (pstSeqParam->stMulitSlice.eSliceMode && pstSeqParam->stMulitSlice.u8SliceIrqEnable)
        {
            pstRegVen0->reg_ven_bsp_buf_mode = 1;
        }
        else
        {
            pstRegVen0->reg_ven_bsp_buf_mode = 0;
        }
    }

    pstRegVen0->reg_ven_bsp_start_addr = VEN_ADDR_LOW(pstFrameParam->stOutputBuf.u64PhyAddr);
    pstRegVen0->reg_ven_bsp_buf_len    = (pstFrameParam->stOutputBuf.u32Size >> 4) - 1;
    pstRegVen0->reg_ven_bsp_addr_set   = 1;

    pstRegVen0->reg_ven_dtcm1_init_emi_adr  = VEN_ADDR_LOW(pstCurFrameRcInfo->stAlgLutBuf.u64PhyAddr);
    pstRegVen0->reg_ven_dtcm1_init_mem_adr  = VEN_DTCM_ALG_LUT_ADDR;
    pstRegVen0->reg_ven_dtcm1_init_en       = 1;
    pstRegVen0->reg_ven_dtcm1_init_len_min1 = 127;
    pstRegVen0->reg_ven_dtcm1_init_step     = 0;

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_CUSTOMER_MAP)
    {
        uint8 u8LoadQpTypeMap = 0;

        if (pstCurFrameMapInfo->u8QpMapEnable || pstCurFrameMapInfo->u8ForceTypeEnable)
        {
            u8LoadQpTypeMap = 1;
        }

        pstRegVen0->reg_ven_dtcm2_init_emi_adr  = u8LoadQpTypeMap ? VEN_ADDR_LOW(pstCurFrameMapInfo->pstQpMapBuf->u64PhyAddr) : 0;
        pstRegVen0->reg_ven_dtcm2_init_mem_adr  = VEN_DTCM_QP_MAP_ADDR0;
        pstRegVen0->reg_ven_dtcm2_init_len_min1 = 31;
        pstRegVen0->reg_ven_dtcm2_init_en       = u8LoadQpTypeMap;
        pstRegVen0->reg_ven_dtcm2_init_step     = 16;
        pstRegVen0->reg_ven_dtcm3_init_emi_adr  = u8LoadQpTypeMap ? VEN_ADDR_LOW(pstCurFrameMapInfo->pstQpMapBuf->u64PhyAddr + 128) : 0;
        pstRegVen0->reg_ven_dtcm3_init_mem_adr  = VEN_DTCM_QP_MAP_ADDR1;
        pstRegVen0->reg_ven_dtcm3_init_len_min1 = 31;
        pstRegVen0->reg_ven_dtcm3_init_en       = u8LoadQpTypeMap;
        pstRegVen0->reg_ven_dtcm3_init_step     = 16;

        pstRegVen0->reg_ven_roi_qp_init_adr      = u8LoadQpTypeMap ? VEN_ADDR_LOW(pstCurFrameMapInfo->pstQpMapBuf->u64PhyAddr) : 0;
        pstRegVen0->reg_ven_roi_qp_init_en       = u8LoadQpTypeMap;
        pstRegVen0->reg_ven_roi_qp_init_len_min  = u8LoadQpTypeMap ? pstCurFrameMapInfo->u32QpMapBlockCnt - 1 : 0;
        pstRegVen0->reg_ven_roi_base_qp          = pstCurFrameMapInfo->u8BaseQp;
        pstRegVen0->reg_ven_roi_qp_mode          = pstCurFrameMapInfo->u8QpMode;
        pstRegVen0->reg_ven_roi_qp_map_en        = pstCurFrameMapInfo->u8QpMapEnable;
        pstRegVen0->reg_ven_roi_force_type_map_en = pstFrameParam->u8ForceSkip || pstCurFrameMapInfo->u8ForceTypeEnable
                                                    || pstSeqParam->stIntraRefresh.u8IntraRefreshFrameEn;

        pstRegVen0->reg_ven_dtcm4_init_emi_adr =
            pstCurFrameMapInfo->u8LambdaMapEnable ? VEN_ADDR_LOW(pstCurFrameMapInfo->pstLambdaMapBuf->u64PhyAddr) : 0;
        pstRegVen0->reg_ven_dtcm4_init_mem_adr  = VEN_DTCM_LAMBDA_MAP_ADDR0;
        pstRegVen0->reg_ven_dtcm4_init_len_min1 = 31;
        pstRegVen0->reg_ven_dtcm4_init_en       = pstCurFrameMapInfo->u8LambdaMapEnable ? 1 : 0;
        pstRegVen0->reg_ven_dtcm4_init_step     = 16;
        pstRegVen0->reg_ven_dtcm5_init_emi_adr =
            pstCurFrameMapInfo->u8LambdaMapEnable ? VEN_ADDR_LOW(pstCurFrameMapInfo->pstLambdaMapBuf->u64PhyAddr + 128) : 0;
        pstRegVen0->reg_ven_dtcm5_init_mem_adr  = VEN_DTCM_LAMBDA_MAP_ADDR1;
        pstRegVen0->reg_ven_dtcm5_init_len_min1 = 31;
        pstRegVen0->reg_ven_dtcm5_init_en       = pstCurFrameMapInfo->u8LambdaMapEnable ? 1 : 0;
        pstRegVen0->reg_ven_dtcm5_init_step     = 16;
        pstRegVen0->reg_ven_roi_lambda_map_en   = pstCurFrameMapInfo->u8LambdaMapEnable;
    }

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_DUMPBLOCK)
    {
        if (pstBlockInfo[E_DUMP_BLOCK_MV_IDX].bDumpEnable == 1)
        {
            pstRegVen1->reg_ven_dump_en |= pstBlockInfo[E_DUMP_BLOCK_MV_IDX].eBlockInfo;
            pstRegVen1->reg_ven_imv_dump_start_addr = VEN_ADDR_LOW(pstBlockInfo[E_DUMP_BLOCK_MV_IDX].stInfoBuffer.u64PhyAddr);
        }
        else
        {
            pstRegVen1->reg_ven_dump_en &= ~pstBlockInfo[E_DUMP_BLOCK_MV_IDX].eBlockInfo;
            pstRegVen1->reg_ven_imv_dump_start_addr = 0;
        }

        if (pstBlockInfo[E_DUMP_BLOCK_ENCTYPE_IDX].bDumpEnable == 1)
        {
            pstRegVen1->reg_ven_dump_en |= pstBlockInfo[E_DUMP_BLOCK_ENCTYPE_IDX].eBlockInfo;
            pstRegVen1->reg_ven_mode_dump_start_addr = VEN_ADDR_LOW(pstBlockInfo[E_DUMP_BLOCK_ENCTYPE_IDX].stInfoBuffer.u64PhyAddr);
        }
        else
        {
            pstRegVen1->reg_ven_dump_en &= ~pstBlockInfo[E_DUMP_BLOCK_ENCTYPE_IDX].eBlockInfo;
            pstRegVen1->reg_ven_mode_dump_start_addr = 0;
        }

        if (pstBlockInfo[E_DUMP_BLOCK_GRAD_IDX].bDumpEnable == 1)
        {
            pstRegVen1->reg_ven_dump_en |= pstBlockInfo[E_DUMP_BLOCK_GRAD_IDX].eBlockInfo;
            pstRegVen1->reg_ven_grad_dump_start_addr = VEN_ADDR_LOW(pstBlockInfo[E_DUMP_BLOCK_GRAD_IDX].stInfoBuffer.u64PhyAddr);
        }
        else
        {
            pstRegVen1->reg_ven_dump_en &= ~pstBlockInfo[E_DUMP_BLOCK_GRAD_IDX].eBlockInfo;
            pstRegVen1->reg_ven_grad_dump_start_addr = 0;
        }

        if (pstBlockInfo[E_DUMP_BLOCK_QP_IDX].bDumpEnable == 1)
        {
            pstRegVen1->reg_ven_dump_en |= pstBlockInfo[E_DUMP_BLOCK_QP_IDX].eBlockInfo;
            pstRegVen1->reg_ven_qp_dump_start_addr = VEN_ADDR_LOW(pstBlockInfo[E_DUMP_BLOCK_QP_IDX].stInfoBuffer.u64PhyAddr);
        }
        else
        {
            pstRegVen1->reg_ven_dump_en &= ~pstBlockInfo[E_DUMP_BLOCK_QP_IDX].eBlockInfo;
            pstRegVen1->reg_ven_qp_dump_start_addr = 0;
        }

        if (pstBlockInfo[E_DUMP_BLOCK_BITS_IDX].bDumpEnable == 1)
        {
            pstRegVen1->reg_ven_dump_en |= pstBlockInfo[E_DUMP_BLOCK_BITS_IDX].eBlockInfo;
            pstRegVen1->reg_ven_bits_dump_start_addr = VEN_ADDR_LOW(pstBlockInfo[E_DUMP_BLOCK_BITS_IDX].stInfoBuffer.u64PhyAddr);
        }
        else
        {
            pstRegVen1->reg_ven_dump_en &= ~pstBlockInfo[E_DUMP_BLOCK_BITS_IDX].eBlockInfo;
            pstRegVen1->reg_ven_bits_dump_start_addr = 0;
        }
    }

    pstRegVen1->reg_ven_bsp_init_crc_set = 1;
    pstRegVen1->reg_ven_bsp_init_crc     = pstFrameParam->stCurFrameDoneInfo.u16BspCrc;

    return E_CODEC_RET_SUCCESS;
}

static uint8 _HalVencOpsGetFixCoefModeY(ST_HalEncHvsdSubInfo *pstHvsdInfo)
{
    uint8 u8FixCoefMode = 0;

    if (pstHvsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BICUBIC && pstHvsdInfo->eFilterSource == E_VENC_HVSD_FILTER_SRC_FIXED_LUT)
    {
        if (pstHvsdInfo->u32Ratio > VEN_SCDN_COEF_RATIO_5_8)
        {
            u8FixCoefMode = 7;
        }
        else if (pstHvsdInfo->u32Ratio > VEN_SCDN_COEF_RATIO_4_5)
        {
            u8FixCoefMode = 6;
        }
        else if (pstHvsdInfo->u32Ratio > 0)
        {
            u8FixCoefMode = 5;
        }
    }

    return u8FixCoefMode;
}

static uint8 _HalVencOpsGetFixCoefModeC(ST_HalEncHvsdSubInfo *pstHvsdInfo)
{
    uint8 u8FixCoefMode = 0;

    if (pstHvsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BICUBIC)
    {
        if (pstHvsdInfo->u32Ratio > VEN_SCDN_COEF_RATIO_5_8)
        {
            u8FixCoefMode = 7;
        }
        else if (pstHvsdInfo->u32Ratio > VEN_SCDN_COEF_RATIO_4_5)
        {
            u8FixCoefMode = 6;
        }
        else if (pstHvsdInfo->u32Ratio > 0)
        {
            u8FixCoefMode = 5;
        }
    }

    return u8FixCoefMode;
}

static uint8 _HalVencOpsGetFixCoefSelY(ST_HalEncHvsdSubInfo *pstHvsdInfo)
{
    uint8 u8FixCoefSel = 0;

    if (pstHvsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BICUBIC && pstHvsdInfo->eFilterSource == E_VENC_HVSD_FILTER_SRC_FIXED_LUT)
    {
        u8FixCoefSel = 1;
    }

    return u8FixCoefSel;
}

static uint8 _HalVencOpsGetFixCoefSelC(ST_HalEncHvsdSubInfo *pstHvsdInfo)
{
    uint8 u8FixCoefSel = 0;

    if (pstHvsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BICUBIC)
    {
        u8FixCoefSel = 1;
    }

    return u8FixCoefSel;
}

static E_CODEC_RET _HalVencOpsCmdCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalVencHwReg *pstHwReg)
{
    reg_reg_ven0         *pstRegVen0   = &pstHwReg->stRegVen0;
    reg_reg_ven1         *pstRegVen1   = &pstHwReg->stRegVen1;
    reg_reg_ven_udma     *pstRegUdma   = &pstHwReg->stRegUdma;
    ST_HalResParam       *pstResParam  = &pstSeqParam->stResParam;
    ST_HalSadInfo        *pstSadInfo   = &pstSeqParam->stSadInfo;
    ST_HalEncScdnInfo    *pstScdnInfo  = &pstSeqParam->stScdnInfo;
    ST_BlockInfoParam    *pstSadBlock  = &pstSeqParam->stBlockInfoParam[E_DUMP_BLOCK_SAD_IDX];
    ST_HalEncHvsdSubInfo *pstHsdInfo   = &pstScdnInfo->stHvsdInfo.stHsdInfo;
    ST_HalEncHvsdSubInfo *pstVsdInfo   = &pstScdnInfo->stHvsdInfo.stVsdInfo;

    if (pstSadInfo->u8SADEnable && pstFrameParam->u8OutputEs)
    {
        pstRegVen0->reg_ven_sad_min_mode = pstSadInfo->eHScaleDownMode;
        pstRegVen0->reg_ven_sad_max_mode = pstSadInfo->eVScaleDownMode;
        pstRegVen0->reg_ven_sad_thr_0    = pstSadInfo->u8HwThrehold0;
        pstRegVen0->reg_ven_sad_thr_1    = pstSadInfo->u8HwThrehold1;
        pstRegVen0->reg_ven_sad_thr_2    = pstSadInfo->u8HwThrehold2;
        pstRegVen0->reg_ven_sad_thr_3    = pstSadInfo->u8HwThrehold3;
        pstRegVen0->reg_ven_sad_thr_4    = pstSadInfo->u8SwThrehold0;
        pstRegVen0->reg_ven_sad_thr_5    = pstSadInfo->u8SwThrehold1;
        pstRegVen0->reg_ven_sad_thr_6    = pstSadInfo->u8SwThrehold2;
        pstRegVen0->reg_ven_sad_thr_7    = pstSadInfo->u8SwThrehold3;

        if (pstFrameParam->pstSadRefBuf && pstFrameParam->pstRefBufMap)
        {
            pstRegVen1->reg_ven_sad_r_en         = pstSadInfo->u8FrmCalcSADEn;
            pstRegVen1->reg_ven_sad_r_ring_start = VEN_ADDR_LOW(pstFrameParam->pstSadRefBuf->u64PhyAddr);
            pstRegVen1->reg_ven_sad_r_ring_end   = VEN_ADDR_LOW(pstFrameParam->pstSadRefBuf->u64PhyAddr + pstFrameParam->pstSadRefBuf->u32Size) - 1;
            pstRegVen1->reg_ven_sad_r_start_addr = VEN_ADDR_LOW(pstFrameParam->pstRefBufMap->u64SadReadStartAddr);
        }
        else
        {
            pstRegVen1->reg_ven_sad_r_en         = 0;
            pstRegVen1->reg_ven_sad_r_ring_start = 0;
            pstRegVen1->reg_ven_sad_r_ring_end   = VEN_RING_END_MAX;
            pstRegVen1->reg_ven_sad_r_start_addr = 0;
        }

        if (pstFrameParam->pstSadRecBuf && pstFrameParam->pstRecBufMap)
        {
            pstRegVen1->reg_ven_sad_w_en         = 1;
            pstRegVen1->reg_ven_sad_w_ring_start = VEN_ADDR_LOW(pstFrameParam->pstSadRecBuf->u64PhyAddr);
            pstRegVen1->reg_ven_sad_w_ring_end   = VEN_ADDR_LOW(pstFrameParam->pstSadRecBuf->u64PhyAddr + pstFrameParam->pstSadRecBuf->u32Size) - 1;
            pstRegVen1->reg_ven_sad_w_start_addr = VEN_ADDR_LOW(pstFrameParam->pstRecBufMap->u64SadWriteStartAddr);
        }
        else
        {
            pstRegVen1->reg_ven_sad_w_en         = 0;
            pstRegVen1->reg_ven_sad_w_ring_start = 0;
            pstRegVen1->reg_ven_sad_w_ring_end   = VEN_RING_END_MAX;
            pstRegVen1->reg_ven_sad_w_start_addr = 0;
        }

        if (pstSadInfo->u8Sad8x8DumpEnable)
        {
            pstRegVen1->reg_ven_blk_sad_dump_en         = 1;
            pstRegVen1->reg_ven_blk_sad_dump_len_min1   = pstSadBlock->stInfoBuffer.u32Size;
            pstRegVen1->reg_ven_blk_sad_dump_start_addr = VEN_ADDR_LOW(pstSadBlock->stInfoBuffer.u64PhyAddr);
        }
        else
        {
            pstRegVen1->reg_ven_blk_sad_dump_en = 0;
        }
    }
    else
    {
        pstRegVen1->reg_ven_blk_sad_dump_en = 0;
        pstRegVen1->reg_ven_sad_w_en        = 0;
        pstRegVen1->reg_ven_sad_r_en        = 0;
    }

    pstRegVen0->reg_ven_sad_ld_en         = pstRegVen1->reg_ven_sad_r_en;
    pstRegVen0->reg_ven_inter_frame_en    = pstRegVen0->reg_ven_frame_type != 0;
    pstRegVen0->reg_ven_ref_block_en      = pstRegVen0->reg_ven_pme_en | pstRegVen1->reg_ven_sad_r_en | pstRegVen1->reg_ven_sad_w_en;
    pstRegVen0->reg_ven_ref_ld_en         = pstRegVen0->reg_ven_ref_en;

    if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
    {
        uint32 u32PayloadSize = ((pstResParam->u16EncWidthAlign + 31) / 32 * ((pstResParam->u16EncHeightAlign + 31) / 32) * 1024) >> 4;

        pstRegUdma->reg_udma_ifc_en         = 1;
        pstRegUdma->reg_udma_read_en        = 1;
        pstRegUdma->reg_udma_y_payload_size = u32PayloadSize;
        pstRegUdma->reg_udma_c_payload_size = u32PayloadSize / 2;

        if (pstSeqParam->stInputRing.eInputRingBufMode != E_INPUT_RING_BUFFER_UDMA)
        {
            pstRegUdma->reg_udma_y_header_addr = VEN_ADDR_LOW(pstFrameParam->stInputCompressHeaderBuf[0].u64PhyAddr);
            pstRegUdma->reg_udma_c_header_addr = VEN_ADDR_LOW(pstFrameParam->stInputCompressHeaderBuf[1].u64PhyAddr);
            pstRegUdma->reg_udma_y_addr        = VEN_ADDR_LOW(pstFrameParam->stInputBuf[0].u64PhyAddr);
            pstRegUdma->reg_udma_c_addr        = VEN_ADDR_LOW(pstFrameParam->stInputBuf[1].u64PhyAddr);
        }
    }
    else
    {
        pstRegUdma->reg_udma_ifc_en         = 0;
        pstRegUdma->reg_udma_read_en        = 1;
        pstRegUdma->reg_udma_y_payload_size = VEN_UDMA_PAYLOAD_MAX;
        pstRegUdma->reg_udma_c_payload_size = VEN_UDMA_PAYLOAD_MAX;
        pstRegUdma->reg_udma_y_stride       = pstFrameParam->stInputBuf[0].u32Stride;
        pstRegUdma->reg_udma_c_stride       = pstFrameParam->stInputBuf[1].u32Stride;
    }
    pstRegUdma->reg_udma_ring_en = pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA;

    if (pstFrameParam->u8OutputYuv)
    {
        pstRegUdma->reg_dda_h_enable    = pstScdnInfo->stDdaInfo.u16DdaHsclRatio != 0;
        pstRegUdma->reg_dda_v_enable    = pstScdnInfo->stDdaInfo.u16DdaVsclRatio != 0;
        pstRegUdma->reg_avg_444to420    = pstScdnInfo->u8Avg444To420;
        pstRegUdma->reg_scdn_bypass     = pstScdnInfo->u8ByPassMode;
        pstRegUdma->reg_scdn_en         = 1;
        pstRegUdma->reg_dda_h_ratio     = pstScdnInfo->stDdaInfo.u16DdaHsclRatio;
        pstRegUdma->reg_dda_v_ratio     = pstScdnInfo->stDdaInfo.u16DdaVsclRatio;
        pstRegUdma->reg_dda_out_width   = pstScdnInfo->stDdaInfo.u16DdaOutWidth;
        pstRegUdma->reg_dda_out_height  = pstScdnInfo->stDdaInfo.u16DdaOutHeight;
        pstRegUdma->reg_scdn_src_width  = pstScdnInfo->u16InputWidth;
        pstRegUdma->reg_scdn_src_height = pstScdnInfo->u16InputHeight;

        pstRegUdma->reg_hsd_enable       = pstHsdInfo->u32Ratio != 0;
        pstRegUdma->reg_h_factor_ini     = 0;
        pstRegUdma->reg_h_factor         = pstHsdInfo->u32Ratio;
        pstRegUdma->reg_h_bicubic_en_y   = pstHsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BICUBIC;
        pstRegUdma->reg_h_bilinear_en_y  = pstHsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BILINEAR;
        pstRegUdma->reg_h_fix_coef_mod_y = _HalVencOpsGetFixCoefModeY(pstHsdInfo);
        pstRegUdma->reg_h_fix_coef_sel_y = _HalVencOpsGetFixCoefSelY(pstHsdInfo);
        pstRegUdma->reg_h_coring_th_y    = 0;
        pstRegUdma->reg_h_coring_en_y    = 1;
        pstRegUdma->reg_h_bicubic_en_c   = pstHsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BICUBIC;
        pstRegUdma->reg_h_bilinear_en_c  = pstHsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BILINEAR;
        pstRegUdma->reg_h_fix_coef_mod_c = _HalVencOpsGetFixCoefModeC(pstHsdInfo);
        pstRegUdma->reg_h_fix_coef_sel_c = _HalVencOpsGetFixCoefSelC(pstHsdInfo);
        pstRegUdma->reg_h_coring_en_c    = 1;
        pstRegUdma->reg_h_coring_th_c    = 0;

        pstRegUdma->reg_vsd_enable       = pstVsdInfo->u32Ratio != 0;
        pstRegUdma->reg_v_factor_ini     = 0;
        pstRegUdma->reg_v_factor         = pstVsdInfo->u32Ratio;
        pstRegUdma->reg_v_bicubic_en_y   = pstVsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BICUBIC;
        pstRegUdma->reg_v_bilinear_en_y  = pstVsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BILINEAR;
        pstRegUdma->reg_v_fix_coef_mod_y = _HalVencOpsGetFixCoefModeY(pstVsdInfo);
        pstRegUdma->reg_v_fix_coef_sel_y = _HalVencOpsGetFixCoefSelY(pstVsdInfo);
        pstRegUdma->reg_v_coring_th_y    = 0;
        pstRegUdma->reg_v_coring_en_y    = 1;
        pstRegUdma->reg_v_bicubic_en_c   = pstVsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BICUBIC;
        pstRegUdma->reg_v_bilinear_en_c  = pstVsdInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BILINEAR;
        pstRegUdma->reg_v_fix_coef_mod_c = _HalVencOpsGetFixCoefModeC(pstVsdInfo);
        pstRegUdma->reg_v_fix_coef_sel_c = _HalVencOpsGetFixCoefSelC(pstVsdInfo);
        pstRegUdma->reg_v_coring_en_c    = 1;
        pstRegUdma->reg_v_coring_th_c    = 0;

        pstRegUdma->reg_hvsd_out_width    = pstHsdInfo->u16OutSize;
        pstRegUdma->reg_hvsd_out_height   = pstVsdInfo->u16OutSize;
        pstRegUdma->reg_scdn_y_stride     = pstScdnInfo->u16OutputBuffStrideY;
        pstRegUdma->reg_scdn_c_stride     = pstScdnInfo->u16OutputBuffStrideC;
        pstRegUdma->reg_scdn_y_base       = VEN_ADDR_LOW(pstScdnInfo->u64OutputBuffBaseY);
        pstRegUdma->reg_scdn_c_base       = VEN_ADDR_LOW(pstScdnInfo->u64OutputBuffBaseC);
        pstRegUdma->reg_scdn_wreq_en      = 0;
        pstRegUdma->reg_scdn_wbound_en    = 3;
        pstRegUdma->reg_scdn_lbound_yadr  = VEN_ADDR_LOW(pstScdnInfo->u64OutputBuffBaseY);
        pstRegUdma->reg_scdn_lbound_cadr  = VEN_ADDR_LOW(pstScdnInfo->u64OutputBuffBaseC);
        pstRegUdma->reg_scdn_ubound_yadr =
            VEN_ADDR_LOW(pstScdnInfo->u64OutputBuffBaseY + (uint64)pstScdnInfo->u16OutputHeight * pstScdnInfo->u16OutputBuffStrideY);
        pstRegUdma->reg_scdn_ubound_cadr =
            VEN_ADDR_LOW(pstScdnInfo->u64OutputBuffBaseC + (uint64)pstScdnInfo->u16OutputHeight * pstScdnInfo->u16OutputBuffStrideC / 2);
    }
    else
    {
        pstRegUdma->reg_dda_h_enable = 0;
        pstRegUdma->reg_dda_v_enable = 0;
        pstRegUdma->reg_scdn_bypass  = 0;
        pstRegUdma->reg_hsd_enable   = 0;
        pstRegUdma->reg_vsd_enable   = 0;
    }

    if (pstSeqParam->u8Colorbar)
    {
        pstRegUdma->reg_colorbar_en  = 1;
        pstRegUdma->reg_colorbar_idx = pstFrameParam->u32FrameCnt % 8;
    }
    else
    {
        pstRegUdma->reg_colorbar_en = 0;
    }

    return E_CODEC_RET_SUCCESS;
}

static void _HalVencOpsGetFrameStatusName(E_FRAME_STATUS eFrameStatus, char *pu8StatusName, uint16 u16NameLength)
{
    switch (eFrameStatus)
    {
        case E_FRAME_STATUS_RING_BUFF_OVERFLOW_HW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "ring buff overflow");
            break;
        case E_FRAME_STATUS_RING_STATUS_OVERFLOW_HW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "ring status overflow");
            break;
        case E_FRAME_STATUS_IFC_ERR_HW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "ifc error");
            break;
        case E_FRAME_STATUS_PRE_CHN_ERROR_SW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "pre-chn error");
            break;
        case E_FRAME_STATUS_ENTRY_STATUS_INVALID_1ST_SW:
        case E_FRAME_STATUS_ENTRY_STATUS_INVALID_2ND_SW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "entry status invalid");
            break;
        case E_FRAME_STATUS_ENTRY_SIZE_OVERFLOW_1ST_SW:
        case E_FRAME_STATUS_ENTRY_SIZE_OVERFLOW_2ND_SW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "entry size overflow");
            break;
        case E_FRAME_STATUS_ENTRY_BUFF_OVERWRITE_1ST_SW:
        case E_FRAME_STATUS_ENTRY_BUFF_OVERWRITE_2ND_SW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "entry buff overwrite");
            break;
        case E_FRAME_STATUS_ENTRY_FRMIDX_INVALID_SW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "entry with curr frm-idx not found");
            break;
        case E_FRAME_STATUS_ENTRY_CHNIDX_INVALID_SW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "entry with curr chn-idx not found");
            break;
        case E_FRAME_STATUS_ENTRY_START_ADDR_INVALID_SW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "entry start addr out of ring buff");
            break;
        case E_FRAME_STATUS_WAIT_SCL_WRITE_SW:
            CamOsSnprintf(pu8StatusName, u16NameLength, "wait scl write timeout");
            break;
        default:
            break;
    }
}

static E_CODEC_RET HalVencOpsGetFrameStatus(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_DumpReg      *pstDumpReg      = pstSeqParam->stDumpRegMapBuf.pVirtAddr;
    ST_FwRiscStatus *pstFwRiscStatus = (ST_FwRiscStatus *)&pstDumpReg->reg_ven_reserved_30;

    if (pstFwRiscStatus->eFwRiscvStatus == E_FW_RISCV_STATUS_FRAME_ABORT || (pstDumpReg->reg_ven_irq_pulse & VEN_DUMP_IRQ_ERR))
    {
        VenLogW("[%s %d] ctx: %d  src: 0x%x 0x%x\n", VENC_FILE_NAME, 1078, pstSeqParam->u8CtxId, pstFwRiscStatus->eFwRiscvStatus,
                pstDumpReg->reg_ven_irq_pulse);
        pstFrameParam->stCurFrameDoneInfo.eFrameDoneStatus = E_FRAME_DONE_OFLOW;
    }

    if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC && (pstDumpReg->reg_ven_buf_error & VEN_DUMP_IFC_ERR))
    {
        VenLogW("[%s %d] ctx: %d  ifc error %x %x\n", VENC_FILE_NAME, 1084, pstSeqParam->u8CtxId, pstDumpReg->reg_ven_buf_error,
                pstFwRiscStatus->eFwRiscvStatus);
        pstFrameParam->stCurFrameDoneInfo.eFrameDoneStatus = E_FRAME_DONE_OFLOW;
    }

    if (pstDumpReg->reg_ven_dump_done == 0 || (pstDumpReg->reg_ven_buf_error & VEN_DUMP_BUF_ERR))
    {
        VenLogW("[%s %d] ctx: %d  frame drop 0x%x,0x%x,0x%x\n", VENC_FILE_NAME, 1091, pstSeqParam->u8CtxId, pstDumpReg->reg_ven_dump_done,
                pstFwRiscStatus->eFwRiscvStatus, pstDumpReg->reg_ven_buf_error);
        pstFrameParam->stCurFrameDoneInfo.eFrameDoneStatus = E_FRAME_DONE_DROP;
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencOpsCalcFixedBw(ST_HalSeqParam *pstSeqParam)
{
    ST_HalFixedBw *pstFixedBw   = &pstSeqParam->stFixedBw;
    ST_HalSadInfo *pstSadInfo   = &pstSeqParam->stSadInfo;
    uint32         u32WidthBlk  = (pstSeqParam->stResParam.u16EncWidth + 31u) / 32;
    uint32         u32HeightBlk = (pstSeqParam->stResParam.u16EncHeight + 31u) / 32;
    uint32         u32BlkCnt    = u32WidthBlk * u32HeightBlk;

    pstFixedBw->u32FixedRead = 32000;

    pstFixedBw->u32SadRead     = u32BlkCnt * 32 / pstSadInfo->u8HScaleFactor * 32 / pstSadInfo->u8VScaleFactor;
    pstFixedBw->u32SadRefRead  = u32WidthBlk * 32 / pstSadInfo->u8HScaleFactor * 32 / pstSadInfo->u8VScaleFactor * (u32HeightBlk - 1) * 4;
    pstFixedBw->u32TmvpRead    = u32WidthBlk * (u32HeightBlk - 1) * 32;
    pstFixedBw->u32SseRead     = u32BlkCnt * 2;
    pstFixedBw->u32GopFlagRead = u32BlkCnt * 4;

    pstFixedBw->u32SadWrite     = pstFixedBw->u32SadRead;
    pstFixedBw->u32TmvpWrite    = u32BlkCnt * 16;
    pstFixedBw->u32SseWrite     = u32BlkCnt * 2;
    pstFixedBw->u32GopFlagWrite = u32BlkCnt * 4;

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVenOpsCaculateTmvpScale(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    int32                s32CurDiff;
    int32                s32ColDiff;
    int32                s32TDB;
    int32                s32TDD;
    int32                s32X;
    int32                s32Scale;
    ST_HalLongTermEntry *pstCurstLongTerm   = &pstSeqParam->stDpbRps.stLongTerm;
    int32                s32CurLongTermFlag = 0;
    int32                s32ColLongTermFlag = 0;

    if (pstCurstLongTerm->u16LongTermPeriod)
    {
        s32CurLongTermFlag = pstFrameParam->u16Poc % pstCurstLongTerm->u16LongTermPeriod == 0;
        s32ColLongTermFlag = pstFrameParam->u16RefPoc % pstCurstLongTerm->u16LongTermPeriod == 0;
    }

    if (s32CurLongTermFlag || s32ColLongTermFlag)
    {
        s32Scale = 4096;
    }
    else
    {
        s32CurDiff = pstFrameParam->u16Poc - pstFrameParam->u16RefPoc;
        s32ColDiff = pstFrameParam->u16ColPoc - pstFrameParam->u16ColRefPoc;

        if (s32CurDiff == s32ColDiff || s32CurDiff == 0 || s32ColDiff == 0)
        {
            s32Scale = 4096;
        }
        else
        {
            s32TDB   = HalVcodecMathIntClip3(-128, 127, s32CurDiff);
            s32TDD   = HalVcodecMathIntClip3(-128, 127, s32ColDiff);
            s32X     = (0x4000 + HalVcodecMathIntAbs(s32TDD / 2)) / s32TDD;
            s32Scale = HalVcodecMathIntClip3(-4096, 4095, (s32TDB * s32X + 32) >> 6);
        }
    }

    pstFrameParam->s16scale            = s32Scale;
    pstFrameParam->u8OffTmvForLongTerm = s32CurLongTermFlag ^ s32ColLongTermFlag;

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencOpsFlushCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalVencHwReg *pstHwReg;

    if (!pstSeqParam || !pstFrameParam)
    {
        VenLogE("pstSeqParam=0x%px, pstFrameParam=0x%px\n", pstSeqParam, pstFrameParam);
        return E_CODEC_RET_FAIL;
    }

    pstHwReg = pstSeqParam->stRegMapBuf.pVirtAddr;
    if (!pstHwReg)
    {
        VenLogE("HwReg NULL\n");
        return E_CODEC_RET_FAIL;
    }

    pstHwReg->stRegVen0.reg_ven_frame_id = (pstFrameParam->u32FrameCnt << 6) | (pstSeqParam->u8CtxId & 0x3f);

    pstHwReg->stRegVen0.reg_ven_dtcm0_init_emi_adr  = VEN_ADDR_LOW(pstSeqParam->stRiscvFrameBuf.u64PhyAddr);
    pstHwReg->stRegVen0.reg_ven_dtcm0_init_mem_adr  = VEN_DTCM_FRAME_PARAM_ADDR;
    pstHwReg->stRegVen0.reg_ven_dtcm0_init_en       = 1;
    pstHwReg->stRegVen0.reg_ven_dtcm0_init_len_min1 = (pstSeqParam->stRiscvFrameBuf.u32Size >> 2) - 1;
    pstHwReg->stRegVen0.reg_ven_dtcm0_init_step     = 0;

    pstHwReg->stRegVen0.reg_ven_reg_init_adr      = VEN_ADDR_LOW(pstSeqParam->stRegMapBuf.u64PhyAddr);
    pstHwReg->stRegVen0.reg_ven_reg_init_en       = 1;
    pstHwReg->stRegVen0.reg_ven_reg_init_len_min1 = pstSeqParam->u16RegisterNum - 1;
    pstHwReg->stRegVen0.reg_ven_ctrl_id       = 0;

    pstHwReg->stRegVen1.reg_ven_dump_en |= VEN_DUMP_FRAME_INFO;
    pstHwReg->stRegVen1.reg_ven_frame_dump_start_addr = VEN_ADDR_LOW(pstSeqParam->stDumpRegMapBuf.u64PhyAddr);
    pstHwReg->stRegVen1.reg_ven_rsv_dump1_start_addr  = VEN_ADDR_LOW(pstSeqParam->stFrameDumpMapBuf.u64PhyAddr);
    pstHwReg->stRegVen1.reg_ven_rsv_dump1_buf_len_m1  = (pstSeqParam->stFrameDumpMapBuf.u32Size >> 12) - 1;

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencOpsVenCfg(ST_HalSeqParam *pstHalSeqParams, ST_HalFrameParam *pstHalFrameParams)
{
    ST_HalVencHwReg *pstHwReg;

    if (!pstHalSeqParams || !pstHalFrameParams)
    {
        VenLogE("pstSeqParam=0x%px, pstFrameParam=0x%px\n", pstHalSeqParams, pstHalFrameParams);
        return E_CODEC_RET_FAIL;
    }

    pstHwReg = pstHalSeqParams->stRegMapBuf.pVirtAddr;
    if (!pstHwReg)
    {
        VenLogE("HwReg NULL\n");
        return E_CODEC_RET_FAIL;
    }

    if (_HalVencOpsVencCfg(pstHalSeqParams, pstHalFrameParams, pstHwReg) != E_CODEC_RET_SUCCESS)
    {
        return E_CODEC_RET_FAIL;
    }

    if (_HalVencOpsCmdCfg(pstHalSeqParams, pstHalFrameParams, pstHwReg) != E_CODEC_RET_SUCCESS)
    {
        return E_CODEC_RET_FAIL;
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencOpsRiscvFrameCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalCurFrameRcInfo  *pstCurFrameRcInfo  = &pstFrameParam->stCurFrameRcInfo;
    ST_HalCurFrameMapInfo *pstCurFrameMapInfo = &pstFrameParam->stCurFrameMapInfo;
    ST_FwRiscvFrame       *pstRiscvFrame      = pstSeqParam->stRiscvFrameBuf.pVirtAddr;
    uint8                  u8ReEncodeEnable   = pstSeqParam->stFrmThrParam.u32IFrmSizeThr || pstSeqParam->stFrmThrParam.u32PFrmSizeThr;
    int                    i;

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ)
    {
        for (i = 0; i < 4; i++)
        {
            pstRiscvFrame->u32ReEncodeRegParamAddr[i] = VEN_ADDR_LOW(pstCurFrameRcInfo->stReEncodeParam[i].u64PhyAddr);
        }
    }

    pstRiscvFrame->u32BspThreahold   = pstFrameParam->u16Poc ? pstSeqParam->stFrmThrParam.u32PFrmSizeThr : pstSeqParam->stFrmThrParam.u32IFrmSizeThr;
    pstRiscvFrame->u8MaxReEncodeTimes = pstCurFrameRcInfo->u8MaxReEncodeTimes;

    if (pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_CUSTOMER_MAP)
    {
        pstRiscvFrame->u8IntraRefreshYPosMin = pstSeqParam->stIntraRefresh.u8IntraRefreshYPosMin * pstSeqParam->stIntraRefresh.u8IntraRefreshPosFactor;
        pstRiscvFrame->u8IntraRefreshYPosMax =
            pstSeqParam->stIntraRefresh.u8IntraRefreshYPosMax * pstSeqParam->stIntraRefresh.u8IntraRefreshPosFactor - 1;

        if (pstSeqParam->stIntraRefresh.u8IntraRefreshFrameEn)
        {
            pstRiscvFrame->u8IntraRefreshFrameEn = pstCurFrameMapInfo->u8QpMapEnable || pstCurFrameMapInfo->u8ForceTypeEnable ? 1 : 2;
        }
        else
        {
            pstRiscvFrame->u8IntraRefreshFrameEn = 0;
        }
        pstRiscvFrame->u8QpMapPingPongCnt = pstCurFrameMapInfo->u8QpMapPingPongCnt;
        pstRiscvFrame->u8FrameSkip        = pstFrameParam->u8ForceSkip;
    }

    pstRiscvFrame->u16CmdqStartAddrLow  = pstFrameParam->u32MemCmdqStartAddr & 0xffff;
    pstRiscvFrame->u16CmdqStartAddrHigh = pstFrameParam->u32MemCmdqStartAddr >> 16;
    pstRiscvFrame->u16CmdqEndAddrLow    = pstFrameParam->u32MemCmdqEndAddr & 0xffff;
    pstRiscvFrame->u16CmdqEndAddrHigh   = pstFrameParam->u32MemCmdqEndAddr >> 16;

    if (pstSeqParam->funcFlushCacheCb)
    {
        pstSeqParam->funcFlushCacheCb(pstSeqParam->stRiscvFrameBuf.pVirtAddr, pstSeqParam->stRiscvFrameBuf.u32Size);
    }
    else
    {
        CamOsMemFlush(pstSeqParam->stRiscvFrameBuf.pVirtAddr, pstSeqParam->stRiscvFrameBuf.u32Size);
    }

    if (u8ReEncodeEnable)
    {
        for (i = 0; i < 4; i++)
        {
            ST_FwRiscvFrame *pstReEncodeFrame = pstSeqParam->stReEncodeRiscvFrameBuf[i].pVirtAddr;

            CamOsMemcpy(pstReEncodeFrame, pstRiscvFrame, sizeof(ST_FwRiscvFrame));
            CamOsMemcpy(pstReEncodeFrame->u8SliceHeaderBitCnt, pstFrameParam->u8ReEncodeSliceHeaderBitCnt[i],
                        sizeof(pstReEncodeFrame->u8SliceHeaderBitCnt));
            CamOsMemcpy(pstReEncodeFrame->u8SliceHeader, pstFrameParam->u8ReEncodeSliceHeader[i], sizeof(pstReEncodeFrame->u8SliceHeader));

            if (pstSeqParam->funcFlushCacheCb)
            {
                pstSeqParam->funcFlushCacheCb(pstSeqParam->stReEncodeRiscvFrameBuf[i].pVirtAddr, pstSeqParam->stReEncodeRiscvFrameBuf[i].u32Size);
            }
            else
            {
                CamOsMemFlush(pstSeqParam->stReEncodeRiscvFrameBuf[i].pVirtAddr, pstSeqParam->stReEncodeRiscvFrameBuf[i].u32Size);
            }
        }
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencOpsEncDone(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalCurFrameDoneInfo *pstFrmDoneInfo)
{
    ST_FwRiscvFrameDump *pstFwRiscFrameDump = pstSeqParam->stFrameDumpMapBuf.pVirtAddr;

    HalVencOpsGetFrameStatus(pstSeqParam, pstFrameParam);
    if (pstFrmDoneInfo->eFrameDoneStatus != E_FRAME_DONE_SUCCESS)
    {
        return E_CODEC_RET_FAIL;
    }

    if (pstSeqParam->funcFlushCacheCb)
    {
        pstSeqParam->funcFlushCacheCb(pstSeqParam->stFrameDumpMapBuf.pVirtAddr, pstSeqParam->stFrameDumpMapBuf.u32Size);
    }
    else
    {
        CamOsMemFlush(pstSeqParam->stFrameDumpMapBuf.pVirtAddr, pstSeqParam->stFrameDumpMapBuf.u32Size);
    }

    pstFrmDoneInfo->u8ReEncodeTimes       = pstFwRiscFrameDump->u8ReEncodeTimes;
    pstFrmDoneInfo->u32HwEncodeFrameCycle = pstFwRiscFrameDump->u32FrameCycle;
    pstFrmDoneInfo->u16RoiCnt             = pstFwRiscFrameDump->u16RegVenRoiCnt;
    pstFrmDoneInfo->u8RingDropCnt         = pstFwRiscFrameDump->u8DropCnt;
    memcpy(pstFrmDoneInfo->u32RcStatus, pstFwRiscFrameDump->u32RcStatus, sizeof(pstFrmDoneInfo->u32RcStatus));

    if (pstFwRiscFrameDump->u8WaitCmdqFailed)
    {
        VenLogW("chn %d riscv trigger cmdq timeout\n", pstSeqParam->u8CtxId);
    }

    if (g_u32MultiEntryLogEnable == 1)
    {
        int32 i;

        for (i = 0; i < VEN_RISCV_ENTRY_REG_NUM; i++)
        {
            U_RING_ENTRY_CTRL_REG   uEntryCtrl   = pstFwRiscFrameDump->uEntryCtrl[i];
            U_RING_ENTRY_STATUS_REG uEntryStatus;

            VenLogKmsg("-----------------%s Entry[%d]\n", i < VEN_RISCV_ENTRY_NUM ? "FrmStart" : "FrmEnd", i % VEN_RISCV_ENTRY_NUM);
            VenLogKmsg(
                "(0x2)=0x%x  \n reg_wdma_cnt_done_clr=0x%x  reg_wdma_cnt_mode=0x%x \n reg_dma_curr_read_sel=0x%x  "
                "reg_wdma_cnt_trig=0x%x \nreg_ven_block_scl_en=0x%x  reg_ring_entry_sel=0x%x\n",
                pstFwRiscFrameDump->uEntryCtrl[i].u32Value, uEntryCtrl.reg_wdma_cnt_done_clr, uEntryCtrl.reg_wdma_cnt_mode,
                uEntryCtrl.reg_dma_curr_read_sel, uEntryCtrl.reg_wdma_cnt_trig, uEntryCtrl.reg_ven_block_scl_en, uEntryCtrl.reg_ring_entry_sel,
                uEntryCtrl.reg_entry_curr_r_idx, uEntryCtrl.reg_ring_entry_mode, uEntryCtrl.reg_overflow_chk_en, uEntryCtrl.reg_overflow_chk_rst,
                uEntryCtrl.reg_scdn_frame_start);
            VenLogKmsg(
                "reg_entry_curr_r_idx=0x%x  reg_ring_entry_mode=0x%x \n reg_overflow_chk_en=0x%x  reg_overflow_chk_rst=0x%x \n "
                "reg_scdn_frame_start=0x%x\n\n",
                uEntryCtrl.reg_entry_curr_r_idx, uEntryCtrl.reg_ring_entry_mode, uEntryCtrl.reg_overflow_chk_en, uEntryCtrl.reg_overflow_chk_rst,
                uEntryCtrl.reg_scdn_frame_start);
            uEntryStatus = pstFwRiscFrameDump->uEntryStatus[i];
            VenLogKmsg(
                "(0x3)=0x%x  \n reg_ro_wdma_frame_idx=0x%x  reg_ro_wdma_chn_idx=0x%x \n reg_ro_overflow_status=0x%x  "
                "reg_ro_wdma_status=0x%x  \n reg_ro_entry_curr_w_idx=0x%x  reg_ro_same_frame=0x%x\n reg_wdma_cnt_done=0x%x\n\n",
                uEntryStatus.u32Value, uEntryStatus.reg_ro_wdma_frame_idx, uEntryStatus.reg_ro_wdma_chn_idx, uEntryStatus.reg_ro_overflow_status,
                uEntryStatus.reg_ro_wdma_status, uEntryStatus.reg_ro_entry_curr_w_idx, uEntryStatus.reg_ro_same_frame, uEntryStatus.reg_wdma_cnt_done);
            VenLogKmsg("wdma_y_start=0x%x wdma_y_size=0x%x \n wdma_c_start=0x%x wdma_c_size=0x%x \n", pstFwRiscFrameDump->u32WdmaYStart[i],
                       pstFwRiscFrameDump->u32WdmaYSize[i], pstFwRiscFrameDump->u32WdmaCStart[i], pstFwRiscFrameDump->u32WdmaCSize[i]);
        }
        VenLogKmsg(
            "reg_ro_wdma_curr_addr_y=0x%x  reg_ro_rdma_curr_addr_y=0x%x \nreg_ro_wdma_curr_addr_c=0x%x  reg_ro_rdma_curr_addr_c=0x%x\n",
            pstFwRiscFrameDump->u32WdmaCurrAddrY[4], pstFwRiscFrameDump->u32RdmaCurrAddrY[4], pstFwRiscFrameDump->u32WdmaCurrAddrC[4],
            pstFwRiscFrameDump->u32RdmaCurrAddrC[4]);
    }

    if (pstFwRiscFrameDump->eFrameStatus != E_FRAME_STATUS_NO_ERROR)
    {
        char u8StatusName[VEN_RISCV_STATUS_NAME_SIZE] = {0};

        _HalVencOpsGetFrameStatusName(pstFwRiscFrameDump->eFrameStatus, u8StatusName, sizeof(u8StatusName));
        VenLogW("%s %d. chn%u frame%u: status %d, (%s)\n", VENC_FILE_NAME, 1350, pstSeqParam->u8CtxId, pstFrameParam->u32FrameCnt,
                pstFwRiscFrameDump->eFrameStatus, u8StatusName);

        if (pstSeqParam->stInputRing.u8InputRingEnable)
        {
            int32 i;

            VenLogW("%s %d. ring idx:0x%x u8HwBufStatus:0x%x, start/end line:%u/%u\n", VENC_FILE_NAME, 1356, pstFrameParam->u16InputRingIdx,
                    pstFwRiscFrameDump->u8HwBufStatus, pstFwRiscFrameDump->u16RingStartLine, pstFwRiscFrameDump->u16RingEndLine);
            for (i = 0; i < VEN_RISCV_ENTRY_REG_NUM; i++)
            {
                VenLogW("%s %d. entry reg 0x%x 0x%x\n", VENC_FILE_NAME, 1361, pstFwRiscFrameDump->uEntryCtrl[i].u32Value,
                        pstFwRiscFrameDump->uEntryStatus[i].u32Value);
            }
            VenLogW("%s %d. ring payload size Y:0x%x, C:0x%x\n", VENC_FILE_NAME, 1364, *(volatile uint32 *)(pstSeqParam->pVenUdmaBase + 0x24),
                    *(volatile uint32 *)(pstSeqParam->pVenUdmaBase + 0x30));
            if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
            {
                VenLogW("%s %d. ring header size Y:0x%x, C:0x%x\n", VENC_FILE_NAME, 1370, *(volatile uint32 *)(pstSeqParam->pVenUdmaBase + 0xc),
                        *(volatile uint32 *)(pstSeqParam->pVenUdmaBase + 0x18));
            }
        }

        if (pstFwRiscFrameDump->eFrameStatus == E_FRAME_STATUS_RING_BUFF_OVERFLOW_HW
            || pstFwRiscFrameDump->eFrameStatus == E_FRAME_STATUS_RING_STATUS_OVERFLOW_HW)
        {
            if (pstFrameParam->u8OutputEs && pstFrameParam->stCurFrameRcInfo.u8SliceQp < 28)
            {
                pstFrameParam->u8NextFrameQpOffset += HalVcodecMathUintMin(28 - pstFrameParam->stCurFrameRcInfo.u8SliceQp, 8);
            }
        }
        pstFrmDoneInfo->eFrameDoneStatus = E_FRAME_DONE_OFLOW;
    }

    if (pstFwRiscFrameDump->u8RdmaInvalid)
    {
        VenLogW("chn %d cur rdma invalid %x\n", pstSeqParam->u8CtxId, pstFwRiscFrameDump->u8RdmaInvalid);
    }

    if (pstSeqParam->stSadInfo.u8SADEnable && pstFrameParam->u8OutputEs)
    {
        int32          i;
        ST_HalSadInfo *pstSadInfo    = &pstSeqParam->stSadInfo;
        uint16        *pu16SadResult = pstFrmDoneInfo->u16SadResult;

        for (i = 0; i < 5; i++)
        {
            pu16SadResult[i] = pu16SadResult[i] * 100 / pstSadInfo->u32MaxSadBlockCnt;
        }

        if (pstSadInfo->u8FrmCalcSADEn == 1 && (pstFrameParam->u16Poc == 0 || pstFrameParam->u16Poc - pstFrameParam->u16RefPoc == 1))
        {
            pstSadInfo->u8FrmValidSadResult = 1;
        }
        else
        {
            pstSadInfo->u8FrmValidSadResult = 0;
        }
    }

    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencOpsCheckStatus(ST_HalSeqParam *pstSeqParam, codec_status_e *peCodecStatus)
{
    ST_DumpReg      *pstDumpReg      = pstSeqParam->stDumpRegMapBuf.pVirtAddr;
    ST_FwRiscStatus *pstFwRiscStatus = (ST_FwRiscStatus *)&pstDumpReg->reg_ven_reserved_30;

    if (pstSeqParam->funcFlushCacheCb)
    {
        pstSeqParam->funcFlushCacheCb(pstSeqParam->stDumpRegMapBuf.pVirtAddr, pstSeqParam->stDumpRegMapBuf.u32Size);
    }
    else
    {
        CamOsMemFlush(pstSeqParam->stDumpRegMapBuf.pVirtAddr, pstSeqParam->stDumpRegMapBuf.u32Size);
    }

    if (pstDumpReg->reg_ven_dump_done)
    {
        if (pstFwRiscStatus->eFwRiscvStatus == E_FW_RISCV_STATUS_FRAME_ABORT)
        {
            *peCodecStatus = CODEC_STATE_DROP_FRAME;
        }
        else if (pstFwRiscStatus->eFwRiscvStatus == E_FW_RISCV_STATUS_RE_ENCODE)
        {
            *peCodecStatus = CODEC_STATE_RE_ENCODE;
        }
        else
        {
            *peCodecStatus = CODEC_STATE_DONE;
        }
    }
    else if (pstFwRiscStatus->u8FlushCmd)
    {
        *peCodecStatus = CODEC_STATE_DONE;
    }
    else
    {
        *peCodecStatus = CODEC_STATE_BUSY;
    }

    return E_CODEC_RET_SUCCESS;
}
