#include <linux/string.h>
#include "inc/hal_venc_ops.h"

#include "../../../../common/inc/hal_math.h"
#include "../../../../common/inc/hal_vcodec_common.h"
#include "../../inc/fwRiscvIf.h"
#include "../../inc/reg/reg_dumpreg.h"
#include "cam_os_wrapper.h"
#include "../../inc/reg/reg_gpctrl.h"
#include "../../inc/reg/reg_sad_fbcd_ring.h"
#include "../../inc/reg/reg_ven_scdn.h"

static E_CODEC_RET _HalVencOpsVencCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalVencHwReg *pstHwReg);
static E_CODEC_RET _HalVencOpsCmdCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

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
    uint8 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    uint64 uVar5;
    u8 bVar6;
    u8 bVar7;
    int iVar8;
    u32 uVar9;
    uint32 uVar10;
    u8 bVar11;
    u16 uVar12;
    int iVar13;
    ST_HalDpbBufMap *pSVar14;
    u32 uVar15;
    s8 cVar16;
    ST_VencBuf *pSVar17;
    u32 uVar18;
    E_HAL_SCALING_LIST_MODE EVar19;
    u32 uVar20;
    u32 uVar21;
    u32 uVar22;
    unsigned char bVar23;

    uVar12 = pstSeqParam->stResParam.u16EncWidth;
    uVar2 = pstSeqParam->stResParam.u16EncHeight;
    pstHwReg->stRegVen0.reg_ven_frame_id = (pstSeqParam->u8CtxId & 0x3f) | (u8)(pstFrameParam->u32FrameCnt << 6);
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ) != E_HAL_PART_UPDATE_FRAME)
    {
        bVar6 = *(u8 *)&pstHwReg->stRegVen0.ctrl_5;
        *(u8 *)((int)&pstHwReg->stRegVen0.ctrl_0 + 2) = *(u8 *)((int)&pstHwReg->stRegVen0.ctrl_0 + 2) | 1;
        iVar13 = (int)(uVar12 + 0x1f) >> 5;
        iVar8 = (int)(uVar2 + 0x1f) >> 5;
        *(u8 *)&pstHwReg->stRegVen0.ctrl_5 = (bVar6 & 0xfd) | (pstSeqParam->stResParam.eVencFmt != E_HAL_VENC_FMT_NV12) << 1;
        pstHwReg->stRegVen0.reg_ven_src_width = pstSeqParam->stResParam.u16SourceWidth;
        pstHwReg->stRegVen0.reg_ven_src_height = pstSeqParam->stResParam.u16SourceHeight;
        *(u16 *)&pstHwReg->stRegVen1.to_ven_top_wp_1 = (*(u16 *)&pstHwReg->stRegVen1.to_ven_top_wp_1 & 0xc000) | (pstSeqParam->stResParam.u16EncWidth & 0x3fff);
        pstHwReg->stRegVen1.to_ven_top_wp_1 = (pstHwReg->stRegVen1.to_ven_top_wp_1 & 0xf0003fff) | (pstSeqParam->stResParam.u16EncHeight & 0x3fff) << 0xe;
        pstHwReg->stRegVen0.reg_init_0 = (u32)pstSeqParam->stRegMapBuf.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stRegMapBuf.u64PhyAddr + 4) << 0x1c;
        uVar12 = *(u16 *)((int)&pstHwReg->stRegVen0.cury_buf_4 + 2);
        *(u8 *)((int)&pstHwReg->stRegVen0.reg_init_1 + 2) = *(u8 *)((int)&pstHwReg->stRegVen0.reg_init_1 + 2) | 1;
        pstHwReg->stRegVen0.reg_ven_reg_init_len_min1 = pstSeqParam->u16RegisterNum - 1;
        *(u16 *)((int)&pstHwReg->stRegVen0.cury_buf_4 + 2) = (uVar12 & 0xf03f) | (u16)(((iVar13 * 0x20 - (u32)(u8)pstSeqParam->stResParam.u16EncWidth) & 0x3f) << 6);
        *(u8 *)((int)&pstHwReg->stRegVen0.cury_buf_4 + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.cury_buf_4 + 2) & 0xc0) | (((s8)iVar8 * ' ' - (s8)pstSeqParam->stResParam.u16EncHeight) & 0x3fU);
        *(u16 *)((int)&pstHwReg->stRegVen0.curc_buf_4 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.curc_buf_4 + 2) & 0xf03f) | (u16)(((iVar13 * 0x20 - (u32)pstSeqParam->stResParam.u16EncWidth) >> 1 & 0x3f) << 6);
        bVar6 = *(u8 *)((int)&pstHwReg->stRegVen1.to_ven_top_wp_1 + 3);
        *(u8 *)((int)&pstHwReg->stRegVen0.curc_buf_4 + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.curc_buf_4 + 2) & 0xc0) | ((u8)((iVar8 * 0x20 - (u32)pstSeqParam->stResParam.u16EncHeight) >> 1) & 0x3f);
        *(u8 *)((int)&pstHwReg->stRegVen1.to_ven_top_wp_1 + 3) = (bVar6 & 0xef) | (pstSeqParam->u8PreLoadEnable & 1) << 4;
        bVar23 = pstSeqParam->u8RecRefRingEnable != 0;
        *(u8 *)&pstHwReg->stRegVen0.rec_buf_0 = (*(u8 *)&pstHwReg->stRegVen0.rec_buf_0 & 0xfe) | bVar23;
        *(u8 *)&pstHwReg->stRegVen0.ref_buf_0 = (*(u8 *)&pstHwReg->stRegVen0.ref_buf_0 & 0xfe) | bVar23;
        pstHwReg->stRegVen0.bs_0 = (u32)pstFrameParam->stEntoryImiBuf.u64PhyAddr >> 4 | *(int *)((int)&pstFrameParam->stEntoryImiBuf.u64PhyAddr + 4) << 0x1c;
        pstHwReg->stRegVen0.reg_ven_bs_emi_0_buf_len_min1 = (short)(pstFrameParam->stEntoryImiBuf.u32Size >> 4) - 1;
        pstHwReg->stRegVen0.bs_1 = (u32)pstSeqParam->pstEntropyBuf1->u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->pstEntropyBuf1->u64PhyAddr + 4) << 0x1c;
        uVar12 = *(u16 *)&pstHwReg->stRegVen1.bs_imi_0;
        pstHwReg->stRegVen0.reg_ven_bs_emi_1_buf_len_min1 = (short)(pstSeqParam->pstEntropyBuf1->u32Size >> 4) - 1;
        pstHwReg->stRegVen1.reg_ven_bs_imi_start_addr = (u16)((u32)pstFrameParam->stBsImiBuf.u64PhyAddr >> 4);
        *(u16 *)&pstHwReg->stRegVen1.bs_imi_0 = (uVar12 & 0xf000) | (((short)(pstFrameParam->stBsImiBuf.u32Size >> 4) - 1U) & 0xfff);
        uVar12 = *(u16 *)&pstHwReg->stRegVen1.lf_lbuf_0;
        pstHwReg->stRegVen1.reg_ven_lf_imi_0_start_addr = (u16)((u32)pstFrameParam->stLf0ImiBuf.u64PhyAddr >> 4);
        *(u16 *)&pstHwReg->stRegVen1.lf_lbuf_0 = (uVar12 & 0xf800) | (((short)(pstFrameParam->stLf0ImiBuf.u32Size >> 4) - 1U) & 0x7ff);
        uVar12 = *(u16 *)&pstHwReg->stRegVen1.lf_lbuf_1;
        pstHwReg->stRegVen1.reg_ven_lf_imi_1_start_addr = (u16)((u32)pstFrameParam->stLf1ImiBuf.u64PhyAddr >> 4);
        *(u16 *)&pstHwReg->stRegVen1.lf_lbuf_1 = (uVar12 & 0xf800) | (((short)(pstFrameParam->stLf1ImiBuf.u32Size >> 4) - 1U) & 0x7ff);
        uVar12 = *(u16 *)&pstHwReg->stRegVen1.lf_lbuf_2;
        pstHwReg->stRegVen1.reg_ven_lf_imi_2_start_addr = (u16)((u32)pstFrameParam->stLf2ImiBuf.u64PhyAddr >> 4);
        bVar6 = *(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1);
        *(u16 *)&pstHwReg->stRegVen1.lf_lbuf_2 = (uVar12 & 0xf800) | (((short)(pstFrameParam->stLf2ImiBuf.u32Size >> 4) - 1U) & 0x7ff);
        *(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1) = bVar6 | 8;
        bVar6 = *(u8 *)((int)&pstHwReg->stRegVen0.defloat_1 + 3);
        pstHwReg->stRegVen0.gop_0 = (pstHwReg->stRegVen0.gop_0 & 0xfcfffff9) | 0x1000002;
        uVar12 = *(u16 *)&pstHwReg->stRegVen0.scaling_list_1;
        if (pstSeqParam->stScalingListInfo.eScalingListMode == E_HAL_SCALING_LIST_OFF)
        {
            bVar6 = bVar6 & 0xbf;
            pstHwReg->stRegVen0.scaling_list_0 = 0;
            *(u16 *)&pstHwReg->stRegVen0.scaling_list_1 = uVar12 & 0xc00e;
        }
        else
        {
            uVar5 = pstSeqParam->stScalingListBuf.u64PhyAddr;
            iVar8 = *(int *)((int)&pstSeqParam->stScalingListBuf.u64PhyAddr + 4);
            *(u16 *)&pstHwReg->stRegVen0.scaling_list_1 = (uVar12 & 0xf00e) | 0xa31;
            pstHwReg->stRegVen0.scaling_list_0 = (u32)uVar5 >> 4 | iVar8 << 0x1c;
            EVar19 = pstSeqParam->stScalingListInfo.eScalingListMode;
            bVar7 = *(u8 *)((int)&pstHwReg->stRegVen0.scaling_list_1 + 1);
            if (EVar19 == E_HAL_SCALING_LIST_DYNAMIC_SEMI)
            {
                bVar6 = bVar6 | 0x40;
                *(u8 *)((int)&pstHwReg->stRegVen0.scaling_list_1 + 1) = (bVar7 & 0xcf) | 0x10;
            }
            else
            {
                bVar6 = bVar6 & 0xbf;
                *(u8 *)((int)&pstHwReg->stRegVen0.scaling_list_1 + 1) = (bVar7 & 0xcf) | (u8)((EVar19 & E_HAL_SCALING_LIST_DYNAMIC_SEMI) << 4);
            }
        }
        *(u8 *)((int)&pstHwReg->stRegVen0.defloat_1 + 3) = bVar6;
        pstHwReg->stRegVen0.dtcm0_init_0 = (u32)pstSeqParam->stRiscvFrameBuf.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stRiscvFrameBuf.u64PhyAddr + 4) << 0x1c;
        pstHwReg->stRegVen0.dtcm0_init_1 = 0x60;
        *(u8 *)((int)&pstHwReg->stRegVen0.dtcm0_init_2 + 2) = *(u8 *)((int)&pstHwReg->stRegVen0.dtcm0_init_2 + 2) | 1;
        pstHwReg->stRegVen0.reg_ven_dtcm0_init_len_min1 = (short)(pstSeqParam->stRiscvFrameBuf.u32Size >> 2) - 1;
        *(u16 *)((int)&pstHwReg->stRegVen0.dtcm0_init_2 + 2) = *(u16 *)((int)&pstHwReg->stRegVen0.dtcm0_init_2 + 2) & 1;
        *(u8 *)&pstHwReg->stRegVen0.full_rdo = *(u8 *)&pstHwReg->stRegVen0.full_rdo & 0xfe;
        pstHwReg->stRegVen1.emi_otsding_0 = 0x1f71f5;
        *(u16 *)&pstHwReg->stRegVen1.watch_dog_0 = *(u16 *)&pstHwReg->stRegVen1.watch_dog_0 | 0x111;
        pstHwReg->stRegVen1.watch_dog_1 = 0xff05ff;
        pstHwReg->stRegVen1.reg_ven_dump_en = pstHwReg->stRegVen1.reg_ven_dump_en | 0x3800;
        pstHwReg->stRegVen1.frame_dump = (u32)pstSeqParam->stDumpRegMapBuf.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stDumpRegMapBuf.u64PhyAddr + 4) << 0x1c;
        pstHwReg->stRegVen1.rsv_dump_1 = (u32)pstSeqParam->stFrameDumpMapBuf.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stFrameDumpMapBuf.u64PhyAddr + 4) << 0x1c;
        *(u8 *)&pstHwReg->stRegVen1.rsv_dump_4 = (*(u8 *)&pstHwReg->stRegVen1.rsv_dump_4 & 0xf) | (u8)((((pstSeqParam->stFrameDumpMapBuf.u32Size >> 0xc) - 1) & 0xf) << 4);
        if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
        {
            cVar16 = 0;
            if (pstSeqParam->eInputCompressMode != E_COMPRESS_MODE_IFC)
                cVar16 = 1;
        }
        else
            cVar16 = 0;
        uVar9 = pstHwReg->stRegVen0.gop_0;
        *(u8 *)((int)&pstHwReg->stRegVen1.to_ven_top_wp_1 + 3) = (*(u8 *)((int)&pstHwReg->stRegVen1.to_ven_top_wp_1 + 3) & 0xdf) | cVar16 << 5;
        pstHwReg->stRegVen0.gop_0 = uVar9 & 0xff00fff7;
    }
    if (pstFrameParam->u8OutputEs == 1)
    {
        if (pstFrameParam->u8SFrame == 0)
        {
            cVar16 = 0;
        }
        else
            cVar16 = 6;
        *(u8 *)((int)&pstHwReg->stRegVen0.start_ctrl_0 + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.start_ctrl_0 + 2) & 0xf) | cVar16 << 4;
        bVar6 = *(u8 *)&pstHwReg->stRegVen0.module_en;
        cVar16 = 1;
        if (pstFrameParam->u8OutputYuv != 1)
            goto LAB_60024500;
        bVar6 = bVar6 & 0x9f;
    }
    else
    {
        if (pstFrameParam->u8OutputYuv != 1)
        {
            VenLogE("[%s:%d] no es or yuv output \n","hal_venc_ops.c",0xc3);
            return E_CODEC_RET_FAIL;
        }
        *(u8 *)((int)&pstHwReg->stRegVen0.start_ctrl_0 + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.start_ctrl_0 + 2) & 0xf) | 0x50;
        bVar6 = *(u8 *)&pstHwReg->stRegVen0.module_en;
        cVar16 = 2;
    LAB_60024500:
        bVar6 = (bVar6 & 0x9f) | cVar16 << 5;
    }
    *(u8 *)&pstHwReg->stRegVen0.module_en = bVar6;
    if (pstFrameParam->u16Poc == 0)
    {
        uVar10 = 0;
    }
    else
        uVar10 = 0x55555555;
    pstHwReg->stRegVen0.ctrl_1 = uVar10;
    pstHwReg->stRegVen1.to_ven_top_wp_3 = (u32)pstFrameParam->stInputBuf[0].u64PhyAddr >> 4 | *(int *)((int)&pstFrameParam->stInputBuf[0].u64PhyAddr + 4) << 0x1c;
    pstHwReg->stRegVen1.reg_ven_prp_pic_ystride = (u16)pstFrameParam->stInputBuf[0].u32Stride;
    pstHwReg->stRegVen1.to_ven_top_wp_4 = (u32)pstFrameParam->stInputBuf[1].u64PhyAddr >> 4 | *(int *)((int)&pstFrameParam->stInputBuf[1].u64PhyAddr + 4) << 0x1c;
    pstHwReg->stRegVen1.reg_ven_prp_pic_cstride = (u16)pstFrameParam->stInputBuf[1].u32Stride;
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_DEFLICKER) != E_HAL_PART_UPDATE_FRAME)
    {
        uVar9 = (pstHwReg->stRegVen0.deflicker_0 & 0xfe000fff) | (pstFrameParam->stHalHwDeflickerParam.u16MsseMaxThr & 0x1fff) << 0xc;
        pstHwReg->stRegVen0.deflicker_0 = uVar9;
        *(u16 *)&pstHwReg->stRegVen0.deflicker_0 = ((u16)uVar9 & 0xfc00) | (pstFrameParam->stHalHwDeflickerParam.u16MsseMinThr & 0x3ff);
        *(u16 *)&pstHwReg->stRegVen0.deflicker_1 = (*(u16 *)&pstHwReg->stRegVen0.deflicker_1 & 0xf000) | (pstFrameParam->stHalHwDeflickerParam.u16GradThr & 0xfff);
        uVar9 = (pstHwReg->stRegVen0.deflicker_2 & 0xfffe000f) | (pstFrameParam->stHalHwDeflickerParam.u16UvdeltaThr & 0x1fff) << 4;
        pstHwReg->stRegVen0.deflicker_2 = uVar9;
        bVar6 = *(u8 *)((int)&pstHwReg->stRegVen0.deflicker_2 + 2);
        *(u8 *)&pstHwReg->stRegVen0.deflicker_2 = ((u8)uVar9 & 0xf0) | (pstFrameParam->stHalHwDeflickerParam.u8BlendAlpha & 0xf);
        *(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1) = *(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1) & 0xfd;
        bVar7 = *(u8 *)&pstHwReg->stRegVen0.gop_0;
        if ((pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable == 0) || (pstFrameParam->u8OutputEs == 0))
        {
            uVar15 = pstHwReg->stRegVen1.sse_buf_1;
            *(u8 *)&pstHwReg->stRegVen0.gop_0 = bVar7 & 0xfe;
            uVar9 = pstHwReg->stRegVen1.gop_buf_2;
            pstHwReg->stRegVen1.sse_buf_0 = 0;
            pstHwReg->stRegVen1.psnr_dump = 0;
            pstHwReg->stRegVen1.sse_buf_1 = uVar15 & 0xfffe0000;
            uVar12 = pstHwReg->stRegVen1.reg_ven_dump_en;
            *(u8 *)((int)&pstHwReg->stRegVen0.deflicker_2 + 2) = bVar6 & 0xef;
            pstHwReg->stRegVen1.gop_buf_0 = 0;
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar12 & 0xfff7;
            pstHwReg->stRegVen1.gop_buf_2 = uVar9 & 0xf000000c;
        LAB_60024572:
            pstHwReg->stRegVen1.gop_buf_1 = 0;
        }
        else
        {
            bVar11 = 0;
            if (pstFrameParam->pstRefBufMap != NULL)
                bVar11 = pstFrameParam->stHalHwDeflickerParam.u8CurFrameDeflickerEn & 1;
            *(u8 *)((int)&pstHwReg->stRegVen0.deflicker_2 + 2) = (bVar6 & 0xef) | bVar11 << 4;
            pSVar17 = pstFrameParam->pstSseRefBuf;
            if ((pSVar17 == NULL) || (-1 < (int)((u32)*(u8 *)((int)&pstHwReg->stRegVen0.deflicker_2 + 2) << 0x1b)))
            {
                pstHwReg->stRegVen1.sse_buf_0 = 0;
                pstHwReg->stRegVen1.sse_buf_1 = pstHwReg->stRegVen1.sse_buf_1 & 0xfffe0000;
            }
            else
            {
                pstHwReg->stRegVen1.sse_buf_0 = (u32)pSVar17->u64PhyAddr >> 4 | *(int *)((int)&pSVar17->u64PhyAddr + 4) << 0x1c;
                pstHwReg->stRegVen1.reg_ven_sse_load_len_min1 = (short)(pstFrameParam->pstSseRefBuf->u32Size >> 4) - 1;
                *(u8 *)((int)&pstHwReg->stRegVen1.sse_buf_1 + 2) = *(u8 *)((int)&pstHwReg->stRegVen1.sse_buf_1 + 2) | 1;
            }
            pSVar17 = pstFrameParam->pstSseRecBuf;
            uVar12 = pstHwReg->stRegVen1.reg_ven_dump_en;
            if (pSVar17 == NULL)
            {
                uVar12 = uVar12 & 0xfff7;
                pstHwReg->stRegVen1.psnr_dump = 0;
            }
            else
            {
                uVar12 = uVar12 | 8;
                pstHwReg->stRegVen1.psnr_dump = (u32)pSVar17->u64PhyAddr >> 4 | *(int *)((int)&pSVar17->u64PhyAddr + 4) << 0x1c;
            }
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar12;
            if ((pstFrameParam->pstGopFaceFlagRefBuf == NULL) || (-1 < (int)((u32)*(u8 *)((int)&pstHwReg->stRegVen0.deflicker_2 + 2) << 0x1b)))
            {
                pstHwReg->stRegVen1.gop_buf_2 = pstHwReg->stRegVen1.gop_buf_2 & 0xf000fffd;
                bVar7 = bVar7 & 0xfe;
                pstHwReg->stRegVen1.gop_buf_0 = 0;
            }
            else
            {
                bVar7 = bVar7 | 1;
                uVar12 = *(u16 *)((int)&pstHwReg->stRegVen1.gop_buf_2 + 2);
                *(u8 *)&pstHwReg->stRegVen1.gop_buf_2 = *(u8 *)&pstHwReg->stRegVen1.gop_buf_2 | 2;
                *(u16 *)((int)&pstHwReg->stRegVen1.gop_buf_2 + 2) = (uVar12 & 0xf000) | (((short)(pstFrameParam->pstGopFaceFlagRefBuf->u32Size >> 4) - 1U) & 0xfff);
                pstHwReg->stRegVen1.gop_buf_0 = (u32)pstFrameParam->pstGopFaceFlagRefBuf->u64PhyAddr >> 4 | *(int *)((int)&pstFrameParam->pstGopFaceFlagRefBuf->u64PhyAddr + 4) << 0x1c;
            }
            *(u8 *)&pstHwReg->stRegVen0.gop_0 = bVar7;
            if (pstFrameParam->pstGopFaceFlagRecBuf == NULL)
            {
                *(u16 *)&pstHwReg->stRegVen1.gop_buf_2 = *(u16 *)&pstHwReg->stRegVen1.gop_buf_2 & 0xe;
                goto LAB_60024572;
            }
            *(u8 *)&pstHwReg->stRegVen1.gop_buf_2 = *(u8 *)&pstHwReg->stRegVen1.gop_buf_2 | 1;
            *(u16 *)&pstHwReg->stRegVen1.gop_buf_2 = (*(u16 *)&pstHwReg->stRegVen1.gop_buf_2 & 0xf) | (u16)((((pstFrameParam->pstGopFaceFlagRecBuf->u32Size >> 4) - 1) & 0xfff) << 4);
            pstHwReg->stRegVen1.gop_buf_1 = (u32)pstFrameParam->pstGopFaceFlagRecBuf->u64PhyAddr >> 4 | *(int *)((int)&pstFrameParam->pstGopFaceFlagRecBuf->u64PhyAddr + 4) << 0x1c;
        }
        if ((int)((u32)*(u8 *)((int)&pstHwReg->stRegVen0.module_en + 1) << 0x1e) < 0)
        {
            bVar6 = 1;
        }
        else
            bVar6 = (u8)((*(u8 *)((int)&pstHwReg->stRegVen0.deflicker_2 + 2) & 0x1f) >> 4);
        *(u8 *)((int)&pstHwReg->stRegVen0.ref_buf_0 + 1) = (*(u8 *)((int)&pstHwReg->stRegVen0.ref_buf_0 + 1) & 0xfe) | bVar6;
    }
    uVar12 = *(u16 *)&pstHwReg->stRegVen0.module_en;
    if (pstFrameParam->u16Poc == 0)
    {
        uVar12 = (uVar12 & 0xfbe0) | (*(u8 *)((int)&pstHwReg->stRegVen0.ref_buf_0 + 1) & 1) << 3;
    }
    else
        uVar12 = (uVar12 & 0xfbe0) | 0x41f;
    *(u16 *)&pstHwReg->stRegVen0.module_en = uVar12;
    pSVar14 = pstFrameParam->pstRecBufMap;
    uVar9 = pstHwReg->stRegVen0.rec_buf_0;
    if (((pSVar14 == NULL) || (pSVar14->stIfcHeaderBuf[0].u64PhyAddr == 0)) && ((pSVar14 = pstFrameParam->pstRefBufMap, pSVar14 == NULL || (pSVar14->stIfcHeaderBuf[0].u64PhyAddr == 0))))
    {
        uVar10 = uVar9 & 0xffeefeff;
    }
    else
        uVar10 = uVar9 | 0x110100;
    pstHwReg->stRegVen0.rec_buf_0 = uVar10;
    bVar6 = *(u8 *)&pstHwReg->stRegVen0.rec_buf_0;
    uVar18 = pstHwReg->stRegVen0.recy_buf_5;
    uVar15 = pstHwReg->stRegVen0.recc_buf_5;
    uVar9 = pstHwReg->stRegVen0.recy_buf_4;
    uVar22 = pstHwReg->stRegVen0.recc_buf_4;
    if (pstFrameParam->pstRecBufMap == NULL)
    {
        *(u8 *)&pstHwReg->stRegVen0.rec_buf_0 = bVar6 & 0xef;
        pstHwReg->stRegVen0.recy_buf_3 = 0xffffffff;
        pstHwReg->stRegVen0.recc_buf_3 = 0xffffffff;
        pstHwReg->stRegVen0.recy_buf_5 = (uVar18 & 0xff800000) | 0x7fffff;
        pstHwReg->stRegVen0.recy_buf_0 = 0;
        pstHwReg->stRegVen0.recy_buf_1 = 0;
        pstHwReg->stRegVen0.recc_buf_0 = 0;
        pstHwReg->stRegVen0.recc_buf_1 = 0;
        pstHwReg->stRegVen0.recc_buf_5 = (uVar15 & 0xffc00000) | 0x3fffff;
    LAB_60024652:
        pstHwReg->stRegVen0.recy_buf_4 = (uVar9 & 0xff800000) | 0x7fffff;
    LAB_60024618:
        pstHwReg->stRegVen0.recc_buf_4 = (uVar22 & 0xffc00000) | 0x3fffff;
    }
    else
    {
        *(u8 *)&pstHwReg->stRegVen0.rec_buf_0 = bVar6 | 0x10;
        pSVar14 = pstFrameParam->pstRecBufMap;
        pstHwReg->stRegVen0.recy_buf_0 = (u32)pSVar14->stDpbBuf[0].u64PhyAddr >> 4 | *(int *)((int)&pSVar14->stDpbBuf[0].u64PhyAddr + 4) << 0x1c;
        pstHwReg->stRegVen0.recy_buf_1 = (u32)pstFrameParam->pstRecBufMap->u64DpbWriteStartAddr[0] >> 4 | *(int *)((int)pstFrameParam->pstRecBufMap->u64DpbWriteStartAddr + 4) << 0x1c;
        uVar21 = pSVar14->stDpbBuf[0].u32Size;
        uVar20 = (u32)pSVar14->stDpbBuf[0].u64PhyAddr;
        pstHwReg->stRegVen0.recy_buf_3 = ((uVar20 + uVar21) >> 4 | (*(int *)((int)&pSVar14->stDpbBuf[0].u64PhyAddr + 4) + (u32)((u32)(uVar20) + (u32)(uVar21) < (u32)(uVar20))) * 0x10000000) - 1;
        pSVar14 = pstFrameParam->pstRecBufMap;
        pstHwReg->stRegVen0.recc_buf_0 = (u32)pSVar14->stDpbBuf[1].u64PhyAddr >> 4 | *(int *)((int)&pSVar14->stDpbBuf[1].u64PhyAddr + 4) << 0x1c;
        pstHwReg->stRegVen0.recc_buf_1 = (u32)pstFrameParam->pstRecBufMap->u64DpbWriteStartAddr[1] >> 4 | *(int *)((int)pstFrameParam->pstRecBufMap->u64DpbWriteStartAddr + 0xc) << 0x1c;
        uVar20 = (u32)pSVar14->stDpbBuf[1].u64PhyAddr;
        uVar21 = pSVar14->stDpbBuf[1].u32Size;
        pstHwReg->stRegVen0.recc_buf_3 = ((uVar20 + uVar21) >> 4 | (*(int *)((int)&pSVar14->stDpbBuf[1].u64PhyAddr + 4) + (u32)((u32)(uVar20) + (u32)(uVar21) < (u32)(uVar20))) * 0x10000000) - 1;
        if (pstSeqParam->stDpbBufPool.u8LtrISaveBuf == 0)
        {
            if (pstSeqParam->stDpbBufPool.u8SaveBuf == 0)
            {
                pstHwReg->stRegVen0.recy_buf_5 = (uVar18 & 0xff800000) | 0x7fffff;
                pstHwReg->stRegVen0.recc_buf_5 = (uVar15 & 0xffc00000) | 0x3fffff;
                goto LAB_60024652;
            }
            pstHwReg->stRegVen0.recy_buf_5 = (uVar18 & 0xff800000) | (((pstSeqParam->stDpbBufPool.u32ReconFbYSizeBuf0 >> 4) - 1) & 0x7fffff);
            uVar18 = pstSeqParam->stDpbBufPool.u32ReconFbUvSizeBuf0;
        LAB_600245fc:
            pstHwReg->stRegVen0.recy_buf_4 = (uVar9 & 0xff800000) | 0x7fffff;
            pstHwReg->stRegVen0.recc_buf_5 = (uVar15 & 0xffc00000) | (((uVar18 >> 4) - 1) & 0x3fffff);
            goto LAB_60024618;
        }
        if (pstFrameParam->u16Poc != 0)
        {
            pstHwReg->stRegVen0.recy_buf_5 = (uVar18 & 0xff800000) | (((pstSeqParam->stDpbBufPool.stPhyBufMap[1].stDpbBuf[0].u32Size >> 4) - 1) & 0x7fffff);
            uVar18 = pstSeqParam->stDpbBufPool.stPhyBufMap[1].stDpbBuf[1].u32Size;
            goto LAB_600245fc;
        }
        pstHwReg->stRegVen0.recy_buf_5 = (uVar18 & 0xff800000) | 0x7fffff;
        pstHwReg->stRegVen0.recc_buf_5 = (uVar15 & 0xffc00000) | 0x3fffff;
        pstHwReg->stRegVen0.recy_buf_4 = (uVar9 & 0xff800000) | (((((u32)pstSeqParam->stDpbBufPool.stPhyBufMap[1].stDpbBuf[0].u64PhyAddr >> 4) - 0x401) - ((u32)pstSeqParam->stDpbBufPool.stPhyBufMap[0].stDpbBuf[0].u64PhyAddr >> 4)) & 0x7fffff);
        pstHwReg->stRegVen0.recc_buf_4 = (uVar22 & 0xffc00000) | (((((u32)pstSeqParam->stDpbBufPool.stPhyBufMap[1].stDpbBuf[1].u64PhyAddr >> 4) - 0x201) - ((u32)pstSeqParam->stDpbBufPool.stPhyBufMap[0].stDpbBuf[1].u64PhyAddr >> 4)) & 0x3fffff);
    }
    pSVar14 = pstFrameParam->pstRecBufMap;
    if (pSVar14 == NULL)
    {
    LAB_6002469e:
        pstHwReg->stRegVen0.recy_header_0 = 0;
        pstHwReg->stRegVen0.recy_header_1 = 0;
        pstHwReg->stRegVen0.recy_header_3 = 0xffffffff;
        pstHwReg->stRegVen0.recc_header_0 = 0;
        pstHwReg->stRegVen0.recc_header_1 = 0;
        pstHwReg->stRegVen0.recc_header_3 = 0xffffffff;
    }
    else
    {
        uVar9 = (u32)pSVar14->stIfcHeaderBuf[0].u64PhyAddr;
        iVar8 = *(int *)((int)&pSVar14->stIfcHeaderBuf[0].u64PhyAddr + 4);
        if (uVar9 == 0 && iVar8 == 0)
            goto LAB_6002469e;
        pstHwReg->stRegVen0.recy_header_0 = uVar9 >> 4 | iVar8 << 0x1c;
        pstHwReg->stRegVen0.recy_header_1 = (u32)pstFrameParam->pstRecBufMap->u64IfcWriteStartAddr[0] >> 4 | *(int *)((int)pstFrameParam->pstRecBufMap->u64IfcWriteStartAddr + 4) << 0x1c;
        uVar9 = pSVar14->stIfcHeaderBuf[0].u32Size;
        uVar15 = (u32)pSVar14->stIfcHeaderBuf[0].u64PhyAddr;
        pstHwReg->stRegVen0.recy_header_3 = ((uVar15 + uVar9) >> 4 | (*(int *)((int)&pSVar14->stIfcHeaderBuf[0].u64PhyAddr + 4) + (u32)((u32)(uVar15) + (u32)(uVar9) < (u32)(uVar15))) * 0x10000000) - 1;
        pSVar14 = pstFrameParam->pstRecBufMap;
        pstHwReg->stRegVen0.recc_header_0 = (u32)pSVar14->stIfcHeaderBuf[1].u64PhyAddr >> 4 | *(int *)((int)&pSVar14->stIfcHeaderBuf[1].u64PhyAddr + 4) << 0x1c;
        pstHwReg->stRegVen0.recc_header_1 = (u32)pstFrameParam->pstRecBufMap->u64IfcWriteStartAddr[1] >> 4 | *(int *)((int)pstFrameParam->pstRecBufMap->u64IfcWriteStartAddr + 0xc) << 0x1c;
        uVar9 = pSVar14->stIfcHeaderBuf[1].u32Size;
        uVar15 = (u32)pSVar14->stIfcHeaderBuf[1].u64PhyAddr;
        pstHwReg->stRegVen0.recc_header_3 = ((uVar15 + uVar9) >> 4 | (*(int *)((int)&pSVar14->stIfcHeaderBuf[1].u64PhyAddr + 4) + (u32)((u32)(uVar15) + (u32)(uVar9) < (u32)(uVar15))) * 0x10000000) - 1;
    }
    bVar6 = *(u8 *)&pstHwReg->stRegVen0.ref_buf_0;
    if (pstFrameParam->pstRefBufMap == NULL)
    {
        pstHwReg->stRegVen0.refy_buf_0 = 0;
        *(u8 *)&pstHwReg->stRegVen0.ref_buf_0 = bVar6 & 0xef;
        uVar10 = 0xffffffff;
        pstHwReg->stRegVen0.refy_buf_1 = 0;
        pstHwReg->stRegVen0.refy_buf_3 = 0xffffffff;
        pstHwReg->stRegVen0.refc_buf_0 = 0;
        pstHwReg->stRegVen0.refc_buf_1 = 0;
    }
    else
    {
        *(u8 *)&pstHwReg->stRegVen0.ref_buf_0 = bVar6 | 0x10;
        pSVar14 = pstFrameParam->pstRefBufMap;
        pstHwReg->stRegVen0.refy_buf_0 = (u32)pSVar14->stDpbBuf[0].u64PhyAddr >> 4 | *(int *)((int)&pSVar14->stDpbBuf[0].u64PhyAddr + 4) << 0x1c;
        pstHwReg->stRegVen0.refy_buf_1 = (u32)pstFrameParam->pstRefBufMap->u64DpbReadStartAddr[0] >> 4 | *(int *)((int)pstFrameParam->pstRefBufMap->u64DpbReadStartAddr + 4) << 0x1c;
        uVar9 = pSVar14->stDpbBuf[0].u32Size;
        uVar15 = (u32)pSVar14->stDpbBuf[0].u64PhyAddr;
        pstHwReg->stRegVen0.refy_buf_3 = ((uVar15 + uVar9) >> 4 | (*(int *)((int)&pSVar14->stDpbBuf[0].u64PhyAddr + 4) + (u32)((u32)(uVar15) + (u32)(uVar9) < (u32)(uVar15))) * 0x10000000) - 1;
        pSVar14 = pstFrameParam->pstRefBufMap;
        pstHwReg->stRegVen0.refc_buf_0 = (u32)pSVar14->stDpbBuf[1].u64PhyAddr >> 4 | *(int *)((int)&pSVar14->stDpbBuf[1].u64PhyAddr + 4) << 0x1c;
        pstHwReg->stRegVen0.refc_buf_1 = (u32)pstFrameParam->pstRefBufMap->u64DpbReadStartAddr[1] >> 4 | *(int *)((int)pstFrameParam->pstRefBufMap->u64DpbReadStartAddr + 0xc) << 0x1c;
        uVar9 = pSVar14->stDpbBuf[1].u32Size;
        uVar15 = (u32)pSVar14->stDpbBuf[1].u64PhyAddr;
        uVar10 = ((uVar15 + uVar9) >> 4 | (*(int *)((int)&pSVar14->stDpbBuf[1].u64PhyAddr + 4) + (u32)((u32)(uVar15) + (u32)(uVar9) < (u32)(uVar15))) * 0x10000000) - 1;
    }
    pstHwReg->stRegVen0.refc_buf_3 = uVar10;
    pSVar14 = pstFrameParam->pstRefBufMap;
    if (pSVar14 != NULL)
    {
        uVar9 = (u32)pSVar14->stIfcHeaderBuf[0].u64PhyAddr;
        iVar8 = *(int *)((int)&pSVar14->stIfcHeaderBuf[0].u64PhyAddr + 4);
        if (uVar9 != 0 || iVar8 != 0)
        {
            pstHwReg->stRegVen0.refy_header_0 = uVar9 >> 4 | iVar8 << 0x1c;
            pstHwReg->stRegVen0.refy_header_1 = (u32)pstFrameParam->pstRefBufMap->u64IfcReadStartAddr[0] >> 4 | *(int *)((int)pstFrameParam->pstRefBufMap->u64IfcReadStartAddr + 4) << 0x1c;
            uVar9 = pSVar14->stIfcHeaderBuf[0].u32Size;
            uVar15 = (u32)pSVar14->stIfcHeaderBuf[0].u64PhyAddr;
            pstHwReg->stRegVen0.refy_header_3 = ((uVar15 + uVar9) >> 4 | (*(int *)((int)&pSVar14->stIfcHeaderBuf[0].u64PhyAddr + 4) + (u32)((u32)(uVar15) + (u32)(uVar9) < (u32)(uVar15))) * 0x10000000) - 1;
            pSVar14 = pstFrameParam->pstRefBufMap;
            pstHwReg->stRegVen0.refc_header_0 = (u32)pSVar14->stIfcHeaderBuf[1].u64PhyAddr >> 4 | *(int *)((int)&pSVar14->stIfcHeaderBuf[1].u64PhyAddr + 4) << 0x1c;
            pstHwReg->stRegVen0.refc_header_1 = (u32)pstFrameParam->pstRefBufMap->u64IfcReadStartAddr[1] >> 4 | *(int *)((int)pstFrameParam->pstRefBufMap->u64IfcReadStartAddr + 0xc) << 0x1c;
            uVar9 = pSVar14->stIfcHeaderBuf[1].u32Size;
            uVar15 = (u32)pSVar14->stIfcHeaderBuf[1].u64PhyAddr;
            pstHwReg->stRegVen0.refc_header_3 = ((uVar15 + uVar9) >> 4 | (*(int *)((int)&pSVar14->stIfcHeaderBuf[1].u64PhyAddr + 4) + (u32)((u32)(uVar15) + (u32)(uVar9) < (u32)(uVar15))) * 0x10000000) - 1;
            goto LAB_60023eac;
        }
    }
    pstHwReg->stRegVen0.refy_header_0 = 0;
    pstHwReg->stRegVen0.refy_header_1 = 0;
    pstHwReg->stRegVen0.refy_header_3 = 0xffffffff;
    pstHwReg->stRegVen0.refc_header_0 = 0;
    pstHwReg->stRegVen0.refc_header_1 = 0;
    pstHwReg->stRegVen0.refc_header_3 = 0xffffffff;
LAB_60023eac:
    uVar12 = 0;
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SLICE_TILE) != E_HAL_PART_UPDATE_FRAME)
    {
        pstHwReg->stRegVen0.ctrl_2 = pstHwReg->stRegVen0.ctrl_2 | 0xffff0;
        if (pstSeqParam->stMulitSlice.eSliceMode == E_HAL_MULTI_SLICE)
            uVar12 = pstSeqParam->stMulitSlice.u16SliceRowCount & 0x3ff;
        *(u16 *)((int)&pstHwReg->stRegVen0.ctrl_2 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.ctrl_2 + 2) & 0xc00f) | uVar12 << 4;
        if (pstSeqParam->stMulitSlice.eSliceMode == E_HAL_MULTI_SLICE)
        {
            bVar6 = (pstSeqParam->stMulitSlice.u8EncSliceNum - 1) & 0xf;
        }
        else
            bVar6 = 0;
        pstHwReg->stRegVen0.ctrl_3 = 0;
        *(u8 *)&pstHwReg->stRegVen0.ctrl_2 = (*(u8 *)&pstHwReg->stRegVen0.ctrl_2 & 0xf0) | bVar6;
        *(u16 *)&pstHwReg->stRegVen0.ctrl_4 = *(u16 *)&pstHwReg->stRegVen0.ctrl_4 & 0xf00c ;
        bVar6 = *(u8 *)((int)&pstHwReg->stRegVen0.bsp_buf_0 + 1);
        if ((pstSeqParam->stMulitSlice.eSliceMode == E_HAL_ONE_SLICE) || (pstSeqParam->stMulitSlice.u8SliceIrqEnable == 0))
        {
            bVar6 = bVar6 & 0xfc;
        }
        else
            bVar6 = (bVar6 & 0xfc) | 1;
        *(u8 *)((int)&pstHwReg->stRegVen0.bsp_buf_0 + 1) = bVar6;
    }
    pstHwReg->stRegVen0.bsp_buf_2 = (u32)pstFrameParam->stOutputBuf.u64PhyAddr >> 4 | *(int *)((int)&pstFrameParam->stOutputBuf.u64PhyAddr + 4) << 0x1c;
    pstHwReg->stRegVen0.bsp_buf_3 = (pstFrameParam->stOutputBuf.u32Size >> 4) - 1;
    *(u8 *)&pstHwReg->stRegVen0.bsp_buf_1 = *(u8 *)&pstHwReg->stRegVen0.bsp_buf_1 | 1;
    pstHwReg->stRegVen0.reg_ven_qp = pstFrameParam->stCurFrameRcInfo.u8SliceQp;
    *(u8 *)&pstHwReg->stRegVen0.fm_0 = (*(u8 *)&pstHwReg->stRegVen0.fm_0 & 0xfe) | (pstSeqParam->stRcParam.u8HvsqpEnable & 1) ;
    *(u8 *)&pstHwReg->stRegVen0.rc_buf_2 = (*(u8 *)&pstHwReg->stRegVen0.rc_buf_2 & 0xf0) | (pstSeqParam->stRcParam.u8HvsqpEnable & 0xf);
    *(u8 *)&pstHwReg->stRegVen0.fm_0 = (*(u8 *)&pstHwReg->stRegVen0.fm_0 & 0xef) | (pstSeqParam->stRcParam.u8IfbcEnable & 1) << 4;
    pstHwReg->stRegVen0.rc_buf_0 = (__typeof__(((struct _reg_reg_ven0_ *)0)->rc_buf_0)) pstFrameParam->stCurFrameRcInfo.u32HrdBufSize;
    pstHwReg->stRegVen0.rc_buf_1 = (__typeof__(((struct _reg_reg_ven0_ *)0)->rc_buf_1)) pstFrameParam->stCurFrameRcInfo.s32HrdBufLevel;
    if (pstSeqParam->stRcParam.eRcMode == E_HAL_RC_MODE_FIXQP)
    {
        uVar10 = 0;
    }
    else
        uVar10 = pstSeqParam->u8SkipPenaltStren & 0xf;
    pstHwReg->stRegVen0.reserved_0_sw = uVar10;
    pstHwReg->stRegVen0.reserved_1_sw = pstFrameParam->stCurFrameRcInfo.u8RcDefloatSensitivity & 0xf;
    pstHwReg->stRegVen0.reserved_2_sw = pstSeqParam->u8DefloatInternalMvFrameCnt & 0xf;
    pstHwReg->stRegVen0.reg_ven_rc_cu_dec_delta_qp = pstSeqParam->stProcAdvanceRcParam.s8RegCuDecDeltaQp;
    pstHwReg->stRegVen0.reg_ven_rc_cu_inc_delta_qp = pstSeqParam->stProcAdvanceRcParam.s8RegCuIncDeltaQp;
    if (pstFrameParam->stCurFrameRcInfo.u8IfbcLevel0Flag == 0)
    {
        bVar6 = pstFrameParam->stCurFrameRcInfo.u8IfbcLevel & 7;
    }
    else
        bVar6 = 0;
    *(u8 *)((int)&pstHwReg->stRegVen0.fm_1 + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.fm_1 + 2) & 0xf8) | bVar6;
    if (pstSeqParam->stProcAdvanceRcParam.u8HvsAdaptiveEn == 0)
    {
        uVar1 = pstSeqParam->stProcAdvanceRcParam.s8HvsLevel;
    }
    else
        uVar1 = pstFrameParam->stCurFrameRcInfo.u8NextHvsLevel;
    *(u8 *)((int)&pstHwReg->stRegVen0.fm_1 + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.fm_1 + 2) & 0xf) | uVar1 << 4;
    pstHwReg->stRegVen0.fm_2 = (__typeof__(((struct _reg_reg_ven0_ *)0)->fm_2)) pstFrameParam->stCurFrameRcInfo.u32TargetBit;
    *(u16 *)&pstHwReg->stRegVen0.fm_3 = (*(u16 *)&pstHwReg->stRegVen0.fm_3 & 0xf000) | ((u16)pstFrameParam->stCurFrameRcInfo.u32ExGrad & 0xfff);
    *(u16 *)((int)&pstHwReg->stRegVen0.defloat_1 + 2) = (*(u16 *)((int)&pstHwReg->stRegVen0.defloat_1 + 2) & 0xc00f) | (u16)((pstFrameParam->stCurFrameRcInfo.u32GradScalingList & 0x3ff) << 4);
    if ((pstSeqParam->stRcParam.eRcMode == E_HAL_RC_MODE_FIXQP) || (pstFrameParam->stCurFrameMapInfo.u8FullRangQpMap != 0))
    {
        *(u16 *)((int)&pstHwReg->stRegVen0.fm_3 + 2) = 0xc30;
    }
    else
    {
        if (pstFrameParam->u16Poc == 0)
        {
            bVar6 = pstSeqParam->stRcParam.u8MinIQp;
        }
        else
            bVar6 = pstSeqParam->stRcParam.u8MinPQp;
        pstHwReg->stRegVen0.reg_ven_rc_pic_min_qp = bVar6;
        if (pstFrameParam->u16Poc == 0)
        {
            bVar6 = pstSeqParam->stRcParam.u8MaxIQp;
        }
        else
            bVar6 = pstSeqParam->stRcParam.u8MaxPQp;
        pstHwReg->stRegVen0.reg_ven_rc_pic_max_qp = bVar6;
    }
    pstHwReg->stRegVen0.reg_ven_bpp_table_0 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0];
    pstHwReg->stRegVen0.reg_ven_bpp_table_1 = pstFrameParam->stCurFrameRcInfo.u16BppLut[1];
    pstHwReg->stRegVen0.reg_ven_bpp_table_2 = pstFrameParam->stCurFrameRcInfo.u16BppLut[2];
    pstHwReg->stRegVen0.reg_ven_bpp_table_3 = pstFrameParam->stCurFrameRcInfo.u16BppLut[3];
    pstHwReg->stRegVen0.reg_ven_bpp_table_4 = pstFrameParam->stCurFrameRcInfo.u16BppLut[4];
    pstHwReg->stRegVen0.reg_ven_bpp_table_5 = pstFrameParam->stCurFrameRcInfo.u16BppLut[5];
    pstHwReg->stRegVen0.reg_ven_bpp_table_6 = pstFrameParam->stCurFrameRcInfo.u16BppLut[6];
    pstHwReg->stRegVen0.reg_ven_bpp_table_7 = pstFrameParam->stCurFrameRcInfo.u16BppLut[7];
    pstHwReg->stRegVen0.reg_ven_bpp_table_8 = pstFrameParam->stCurFrameRcInfo.u16BppLut[8];
    pstHwReg->stRegVen0.reg_ven_bpp_table_9 = pstFrameParam->stCurFrameRcInfo.u16BppLut[9];
    pstHwReg->stRegVen0.reg_ven_bpp_table_10 = pstFrameParam->stCurFrameRcInfo.u16BppLut[10];
    pstHwReg->stRegVen0.reg_ven_bpp_table_11 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0xb];
    pstHwReg->stRegVen0.reg_ven_bpp_table_12 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0xc];
    pstHwReg->stRegVen0.reg_ven_bpp_table_13 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0xd];
    pstHwReg->stRegVen0.reg_ven_bpp_table_14 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0xe];
    pstHwReg->stRegVen0.reg_ven_bpp_table_15 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0xf];
    pstHwReg->stRegVen0.reg_ven_bpp_table_16 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x10];
    pstHwReg->stRegVen0.reg_ven_bpp_table_17 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x11];
    pstHwReg->stRegVen0.reg_ven_bpp_table_18 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x12];
    pstHwReg->stRegVen0.reg_ven_bpp_table_19 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x13];
    pstHwReg->stRegVen0.reg_ven_bpp_table_20 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x14];
    pstHwReg->stRegVen0.reg_ven_bpp_table_21 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x15];
    pstHwReg->stRegVen0.reg_ven_bpp_table_22 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x16];
    pstHwReg->stRegVen0.reg_ven_bpp_table_23 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x17];
    pstHwReg->stRegVen0.reg_ven_bpp_table_24 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x18];
    pstHwReg->stRegVen0.reg_ven_bpp_table_25 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x19];
    pstHwReg->stRegVen0.reg_ven_bpp_table_26 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x1a];
    pstHwReg->stRegVen0.reg_ven_bpp_table_27 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x1b];
    pstHwReg->stRegVen0.reg_ven_bpp_table_28 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x1c];
    pstHwReg->stRegVen0.reg_ven_bpp_table_29 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x1d];
    pstHwReg->stRegVen0.reg_ven_bpp_table_30 = pstFrameParam->stCurFrameRcInfo.u16BppLut[0x1e];
    *(u8 *)&pstHwReg->stRegVen0.bpp_15 = (*(u8 *)&pstHwReg->stRegVen0.bpp_15 & 0xe0) | ((u8)pstFrameParam->stCurFrameRcInfo.s32BppShift & 0x1f);
    pstHwReg->stRegVen0.dtcm1_init_0 = (u32)pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u64PhyAddr >> 4 | *(int *)((int)&pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u64PhyAddr + 4) << 0x1c;
    pstHwReg->stRegVen0.dtcm1_init_1 = 0x480;
    pstHwReg->stRegVen0.reg_ven_dtcm1_init_len_min1 = (short)(pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u32Size >> 2) - 1;
    *(u16 *)((int)&pstHwReg->stRegVen0.dtcm1_init_2 + 2) = 1;
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_CUSTOMER_MAP) != E_HAL_PART_UPDATE_FRAME)
    {
        if ((pstFrameParam->stCurFrameMapInfo.u8QpMapEnable == 0) && (pstFrameParam->stCurFrameMapInfo.u8ForceTypeEnable == 0))
        {
            uVar9 = 0;
            uVar10 = 0;
        }
        else
        {
            pSVar17 = pstFrameParam->stCurFrameMapInfo.pstQpMapBuf;
            uVar10 = (u32)pSVar17->u64PhyAddr >> 4 | *(int *)((int)&pSVar17->u64PhyAddr + 4) << 0x1c;
            uVar9 = 1;
        }
        pstHwReg->stRegVen0.dtcm2_init_0 = uVar10;
        pstHwReg->stRegVen0.dtcm2_init_1 = 0x580;
        pstHwReg->stRegVen0.dtcm2_init_2 = uVar9 << 0x10 | 0x20001f;
        if (uVar9 == 0)
        {
            uVar10 = 0;
        }
        else
        {
            pSVar17 = pstFrameParam->stCurFrameMapInfo.pstQpMapBuf;
            uVar15 = (u32)pSVar17->u64PhyAddr;
            uVar10 = (uVar15 + 0x80) >> 4 | (*(int *)((int)&pSVar17->u64PhyAddr + 4) + (u32)(0xffffff7f < uVar15)) * 0x10000000;
        }
        pstHwReg->stRegVen0.dtcm3_init_0 = uVar10;
        pstHwReg->stRegVen0.dtcm3_init_2 = uVar9 << 0x10 | 0x20001f;
        pstHwReg->stRegVen0.dtcm3_init_1 = 0x5a0;
        if (uVar9 == 0)
        {
            uVar10 = 0;
        }
        else
        {
            pSVar17 = pstFrameParam->stCurFrameMapInfo.pstQpMapBuf;
            uVar10 = (u32)pSVar17->u64PhyAddr >> 4 | *(int *)((int)&pSVar17->u64PhyAddr + 4) << 0x1c;
        }
        pstHwReg->stRegVen0.roi_qp_0 = uVar10;
        if (uVar9 == 0)
        {
            uVar15 = 0;
        }
        else
            uVar15 = (pstFrameParam->stCurFrameMapInfo.u32QpMapBlockCnt - 1) & 0xffff;
        pstHwReg->stRegVen0.roi_qp_1 = uVar9 | uVar15 << 4 | (pstHwReg->stRegVen0.roi_qp_1 & 0xfff0000e);
        pstHwReg->stRegVen0.reg_ven_roi_base_qp = pstFrameParam->stCurFrameMapInfo.u8BaseQp;
        bVar7 = *(u8 *)((int)&pstHwReg->stRegVen0.roi_map_0 + 1);
        bVar6 = pstFrameParam->stCurFrameMapInfo.u8QpMode & 3;
        *(u8 *)((int)&pstHwReg->stRegVen0.roi_map_0 + 1) = (bVar7 & 0xfc) | bVar6;
        *(u8 *)((int)&pstHwReg->stRegVen0.roi_map_0 + 1) = (bVar7 & 0xec) | bVar6 | (pstFrameParam->stCurFrameMapInfo.u8QpMapEnable & 1) << 4;
        if ((pstFrameParam->u8ForceSkip == 0) && (pstFrameParam->stCurFrameMapInfo.u8ForceTypeEnable == 0))
        {
            cVar16 = 0;
            if (pstSeqParam->stIntraRefresh.u8IntraRefreshFrameEn != 0)
                cVar16 = 1;
        }
        else
            cVar16 = 1;
        *(u8 *)((int)&pstHwReg->stRegVen0.roi_map_0 + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.roi_map_0 + 2) & 0xef) | cVar16 << 4;
        uVar10 = 0;
        if (pstFrameParam->stCurFrameMapInfo.u8LambdaMapEnable != 0)
        {
            pSVar17 = pstFrameParam->stCurFrameMapInfo.pstLambdaMapBuf;
            uVar10 = (u32)pSVar17->u64PhyAddr >> 4 | *(int *)((int)&pSVar17->u64PhyAddr + 4) << 0x1c;
        }
        pstHwReg->stRegVen0.dtcm4_init_0 = uVar10;
        pstHwReg->stRegVen0.dtcm4_init_1 = 0x5c0;
        pstHwReg->stRegVen0.reg_ven_dtcm4_init_len_min1 = 0x1f;
        bVar6 = pstFrameParam->stCurFrameMapInfo.u8LambdaMapEnable;
        uVar12 = (u16)bVar6;
        if (bVar6 != 0)
            uVar12 = 1;
        *(u16 *)((int)&pstHwReg->stRegVen0.dtcm4_init_2 + 2) = uVar12 | 0x20;
        uVar10 = 0;
        if (pstFrameParam->stCurFrameMapInfo.u8LambdaMapEnable != 0)
        {
            pSVar17 = pstFrameParam->stCurFrameMapInfo.pstLambdaMapBuf;
            uVar9 = (u32)pSVar17->u64PhyAddr;
            uVar10 = (uVar9 + 0x80) >> 4 | (*(int *)((int)&pSVar17->u64PhyAddr + 4) + (u32)(0xffffff7f < uVar9)) * 0x10000000;
        }
        pstHwReg->stRegVen0.dtcm5_init_0 = uVar10;
        pstHwReg->stRegVen0.dtcm5_init_1 = 0x5e0;
        pstHwReg->stRegVen0.reg_ven_dtcm5_init_len_min1 = 0x1f;
        bVar6 = pstFrameParam->stCurFrameMapInfo.u8LambdaMapEnable;
        uVar12 = (u16)bVar6;
        if (bVar6 != 0)
            uVar12 = 1;
        *(u16 *)((int)&pstHwReg->stRegVen0.dtcm5_init_2 + 2) = uVar12 | 0x20;
        *(u8 *)((int)&pstHwReg->stRegVen0.roi_map_0 + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.roi_map_0 + 2) & 0xfe) | (pstFrameParam->stCurFrameMapInfo.u8LambdaMapEnable & 1);
    }
    pstHwReg->stRegVen0.reg_ven_fastrdo_lambda = pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16Lambda;
    *(u8 *)((int)&pstHwReg->stRegVen0.lambda + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.lambda + 2) & 0xf8) | ((u8)pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16LambdaShift & 7);
    pstHwReg->stRegVen0.reg_ven_fullrdo_lambda = pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16FullrdoLambda;
    *(u8 *)((int)&pstHwReg->stRegVen0.fullrdo_lambda + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.fullrdo_lambda + 2) & 0xf8) | ((u8)pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16FullrdoLambdaShift & 7);
    pstHwReg->stRegVen0.reg_ven_me_lambda = pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16MeLambda;
    *(u8 *)((int)&pstHwReg->stRegVen0.me_lambda + 2) = (*(u8 *)((int)&pstHwReg->stRegVen0.me_lambda + 2) & 0xf8) | ((u8)pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16MeLambdaShift & 7);
    pstHwReg->stRegVen0.reg_ven_sao_lambda_y = pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaY;
    pstHwReg->stRegVen0.reg_ven_sao_lambda_uv = pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaUV;
    *(u8 *)&pstHwReg->stRegVen0.sao_lambda_1 = (*(u8 *)&pstHwReg->stRegVen0.sao_lambda_1 & 0xf8) | ((u8)pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaShift & 7);
    pstHwReg->stRegVen0.reg_ven_sao_lambda_recip_y = pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaRecipY;
    pstHwReg->stRegVen0.reg_ven_sao_lambda_recip_uv = pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaRecipUV;
    *(u8 *)&pstHwReg->stRegVen0.sao_lambda_3 = (*(u8 *)&pstHwReg->stRegVen0.sao_lambda_3 & 0xe0) | ((u8)pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaRecipShift & 0x1f);
    pstHwReg->stRegVen0.reg_ven_luma_weight = pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16LumaWeight;
    pstHwReg->stRegVen0.reg_ven_chroma_weight = pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16ChromaWeight;
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_DUMPBLOCK) != E_HAL_PART_UPDATE_FRAME)
    {
        uVar3 = pstHwReg->stRegVen1.reg_ven_dump_en;
        uVar4 = (u16)pstSeqParam->stBlockInfoParam[0].eBlockInfo;
        if (pstSeqParam->stBlockInfoParam[0].bDumpEnable == 1)
        {
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar3 | uVar4;
            pstHwReg->stRegVen1.imv_dump = (u32)pstSeqParam->stBlockInfoParam[0].stInfoBuffer.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stBlockInfoParam[0].stInfoBuffer.u64PhyAddr + 4) << 0x1c;
        }
        else
        {
            pstHwReg->stRegVen1.imv_dump = 0;
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar3 & ~uVar4;
        }
        uVar3 = pstHwReg->stRegVen1.reg_ven_dump_en;
        uVar4 = (u16)pstSeqParam->stBlockInfoParam[1].eBlockInfo;
        if (pstSeqParam->stBlockInfoParam[1].bDumpEnable == 1)
        {
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar3 | uVar4;
            uVar10 = (u32)pstSeqParam->stBlockInfoParam[1].stInfoBuffer.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stBlockInfoParam[1].stInfoBuffer.u64PhyAddr + 4) << 0x1c;
        }
        else
        {
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar3 & ~uVar4;
            uVar10 = 0;
        }
        pstHwReg->stRegVen1.mode_dump = uVar10;
        uVar3 = pstHwReg->stRegVen1.reg_ven_dump_en;
        uVar4 = (u16)pstSeqParam->stBlockInfoParam[2].eBlockInfo;
        if (pstSeqParam->stBlockInfoParam[2].bDumpEnable == 1)
        {
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar3 | uVar4;
            uVar10 = (u32)pstSeqParam->stBlockInfoParam[2].stInfoBuffer.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stBlockInfoParam[2].stInfoBuffer.u64PhyAddr + 4) << 0x1c;
        }
        else
        {
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar3 & ~uVar4;
            uVar10 = 0;
        }
        pstHwReg->stRegVen1.grad_dump = uVar10;
        uVar3 = pstHwReg->stRegVen1.reg_ven_dump_en;
        uVar4 = (u16)pstSeqParam->stBlockInfoParam[3].eBlockInfo;
        if (pstSeqParam->stBlockInfoParam[3].bDumpEnable == 1)
        {
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar3 | uVar4;
            uVar10 = (u32)pstSeqParam->stBlockInfoParam[3].stInfoBuffer.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stBlockInfoParam[3].stInfoBuffer.u64PhyAddr + 4) << 0x1c;
        }
        else
        {
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar3 & ~uVar4;
            uVar10 = 0;
        }
        pstHwReg->stRegVen1.qp_dump = uVar10;
        uVar3 = pstHwReg->stRegVen1.reg_ven_dump_en;
        uVar4 = (u16)pstSeqParam->stBlockInfoParam[4].eBlockInfo;
        if (pstSeqParam->stBlockInfoParam[4].bDumpEnable == 1)
        {
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar3 | uVar4;
            uVar10 = (u32)pstSeqParam->stBlockInfoParam[4].stInfoBuffer.u64PhyAddr >> 4 | *(int *)((int)&pstSeqParam->stBlockInfoParam[4].stInfoBuffer.u64PhyAddr + 4) << 0x1c;
        }
        else
        {
            pstHwReg->stRegVen1.reg_ven_dump_en = uVar3 & ~uVar4;
            uVar10 = 0;
        }
        pstHwReg->stRegVen1.bits_dump = uVar10;
    }
    *(uint16 *)((int)&pstHwReg->stRegVen1.dbg_0 + 2) = pstFrameParam->stCurFrameDoneInfo.u16BspCrc << 4 | 1 | (*(u16 *)((int)&pstHwReg->stRegVen1.dbg_0 + 2) & 0xe);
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

static void _HalVencOpsScdnUpdateSramTable(void *pVenSadFbcdRingBase, uint64 *pu64WriteBuf, uint32 *pu32WriteCnt, uint8 *pu8FilterTable, uint8 u8IsHorizon)
{
    u16 uVar1;
    u32 uVar2;
    uint32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;

    uVar3 = *pu32WriteCnt;
    *pu32WriteCnt = uVar3 + 1;
    uVar6 = (((int)pVenSadFbcdRingBase + 0x80U) & 0xffffff) >> 1;
    if (u8IsHorizon == 0)
    {
        uVar2 = 0x200;
    }
    else
        uVar2 = 0;
    *(u32 *)(pu64WriteBuf + uVar3) = uVar6;
    *(u32 *)((int)pu64WriteBuf + uVar3 * 8 + 4) = uVar2 | 0xffff0000;
    uVar4 = 0;
    do
    {
        uVar3 = *pu32WriteCnt;
        uVar5 = uVar4 + 1;
        *pu32WriteCnt = uVar3 + 1;
        uVar2 = (uVar2 & 0xffffffc0) | (uVar4 & 0xffff);
        *(u32 *)(pu64WriteBuf + uVar3) = uVar6;
        *(u32 *)((int)pu64WriteBuf + uVar3 * 8 + 4) = uVar2 | 0xffff0000;
        uVar1 = *(u16 *)pu8FilterTable;
        uVar3 = *pu32WriteCnt;
        *pu32WriteCnt = uVar3 + 1;
        *(u32 *)(pu64WriteBuf + uVar3) = (((int)pVenSadFbcdRingBase + 0x84U) & 0xffffff) >> 1;
        *(u32 *)((int)pu64WriteBuf + uVar3 * 8 + 4) = uVar1 | 0xffff0000;
        uVar1 = *(u16 *)((int)pu8FilterTable + 2);
        uVar3 = *pu32WriteCnt;
        *pu32WriteCnt = uVar3 + 1;
        *(u32 *)(pu64WriteBuf + uVar3) = (((int)pVenSadFbcdRingBase + 0x88U) & 0xffffff) >> 1;
        *(u32 *)((int)pu64WriteBuf + uVar3 * 8 + 4) = uVar1 | 0xffff0000;
        uVar3 = *pu32WriteCnt;
        uVar1 = *(u16 *)((int)pu8FilterTable + 4);
        *pu32WriteCnt = uVar3 + 1;
        *(u32 *)(pu64WriteBuf + uVar3) = (((int)pVenSadFbcdRingBase + 0x8cU) & 0xffffff) >> 1;
        *(u32 *)((int)pu64WriteBuf + uVar3 * 8 + 4) = (u8)uVar1 | 0xffff0000;
        uVar3 = *pu32WriteCnt;
        *pu32WriteCnt = uVar3 + 1;
        *(u32 *)(pu64WriteBuf + uVar3) = (((int)pVenSadFbcdRingBase + 0x90U) & 0xffffff) >> 1;
        *(u32 *)((int)pu64WriteBuf + uVar3 * 8 + 4) = 0xffff0001;
        uVar4 = uVar5;
        pu8FilterTable = (uint8 *)((int)pu8FilterTable + 5);
    } while (uVar5 != 0x40);
}

static E_CODEC_RET _HalVencOpsCmdCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    s64 lVar1;
    uint16 value;
    u8 bVar2;
    void *pvVar3;
    int iVar4;
    uint16 value_00;
    u16 value_01;
    uint16 value_02;
    u32 uVar5;
    E_VENC_HVSD_FILTER_MODE *pEVar6;
    E_VENC_HVSD_FILTER_MODE EVar7;
    u32 uVar8;
    uint64 *buf;
    uint32 *pCount;
    ST_HalEncHvsdSubInfo *pstHvsdInfo;
    u32 uVar9;
    ST_HalEncHvsdInfo *pstHvsdInfo_00;
    u32 local_108;
    int local_104;
    ST_RegGpctrl stRegGpCtrl;
    ST_RegSadFcbdRing stRegSadFcbdRing;
    ST_RegVenScdn stRegVenScdn;

    pCount = &pstSeqParam->stCmdqBufInfo.u32CmdCnt;
    buf = pstSeqParam->stCmdqBufInfo.stCmdqBuf.pVirtAddr;
    CamOsMemset(&stRegSadFcbdRing,0,0x68);
    CamOsMemset(&stRegVenScdn,0,0x68);
    CamOsMemset(&stRegGpCtrl,0,2);
    pstSeqParam->stCmdqBufInfo.u32CmdCnt = 0;
    if ((pstSeqParam->stSadInfo.u8SADEnable == 0) || (pstFrameParam->u8OutputEs == 0))
    {
        stRegSadFcbdRing.reg00 = stRegSadFcbdRing.reg00 & 0xfffc;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0,stRegSadFcbdRing.reg00,buf,pCount);
        iVar4 = 10;
        stRegSadFcbdRing.reg0a = stRegSadFcbdRing.reg0a & 0xfffe;
        value_00 = stRegSadFcbdRing.reg0a;
    }
    else
    {
        if (pstSeqParam->u8PreLoadEnable == 0)
            VenLogE("error: preload not open!\n");
        *(u8 *)((char *)&stRegSadFcbdRing.reg00 + 0) = (pstSeqParam->stSadInfo.u8FrmCalcSADEn & 1) << 1 | (pstSeqParam->stSadInfo.u8SADEnable & 1) | (u8)((pstSeqParam->stSadInfo.eHScaleDownMode & E_VENC_SAD_SC_MODE_3) << 4) | (u8)(pstSeqParam->stSadInfo.eVScaleDownMode << 6) | (*(u8 *)((char *)&stRegSadFcbdRing.reg00 + 0) & 8);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0,stRegSadFcbdRing.reg00,buf,pCount);
        if ((int)((u32)(u8)*(u8 *)((char *)&stRegSadFcbdRing.reg00 + 0) << 0x1d) < 0)
        {
            stRegSadFcbdRing.reg01 = (stRegSadFcbdRing.reg01 & 0xc000) | (pstSeqParam->stResParam.u16SourceWidth & 0x3fff);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,1,stRegSadFcbdRing.reg01,buf,pCount);
            stRegSadFcbdRing.reg02 = (stRegSadFcbdRing.reg02 & 0xc000) | (pstSeqParam->stResParam.u16SourceHeight & 0x3fff);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,2,stRegSadFcbdRing.reg02,buf,pCount);
        }
        stRegSadFcbdRing.reg03 = *(__typeof__(((ST_RegSadFcbdRing *)0)->reg03) *)&pstSeqParam->stSadInfo.u8RightFactor ;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,3,stRegSadFcbdRing.reg03,buf,pCount);
        stRegSadFcbdRing.reg_deflicker_hlast_blk_factor = pstSeqParam->stDeflickerSeqParam.u8DeflickerRightFactor;
        stRegSadFcbdRing.reg_flast_blk_factor = pstSeqParam->stSadInfo.u8RightBottomFactor;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,4,stRegSadFcbdRing.reg04,buf,pCount);
        stRegSadFcbdRing.reg06 = (uint16)((u32)((int)pstSeqParam->stSadPicBaseBuf.u64PhyAddr << 0xc) >> 0x10);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,6,stRegSadFcbdRing.reg06,buf,pCount);
        stRegSadFcbdRing.reg07 = (u16)((u32)(int)pstSeqParam->stSadPicBaseBuf.u64PhyAddr >> 0x14) | (u16)((u32)(*(int *)((int)&pstSeqParam->stSadPicBaseBuf.u64PhyAddr + 4) << 0x1c) >> 0x10);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,7,stRegSadFcbdRing.reg07,buf,pCount);
        stRegSadFcbdRing.reg08 = (uint16)((u32)((int)pstSeqParam->stSadResultBuf.u64PhyAddr << 0xc) >> 0x10);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,8,stRegSadFcbdRing.reg08,buf,pCount);
        stRegSadFcbdRing.reg09 = (u16)((u32)(int)pstSeqParam->stSadResultBuf.u64PhyAddr >> 0x14) | (u16)((u32)(*(int *)((int)&pstSeqParam->stSadResultBuf.u64PhyAddr + 4) << 0x1c) >> 0x10);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,9,stRegSadFcbdRing.reg09,buf,pCount);
        stRegSadFcbdRing.reg_deflicker_vlast_blk_factor = pstSeqParam->stDeflickerSeqParam.u8DeflickerBottomFactor;
        *(u8 *)((char *)&stRegSadFcbdRing.reg0a + 0) = (*(u8 *)((char *)&stRegSadFcbdRing.reg0a + 0) & 0xfe) | (pstSeqParam->stSadInfo.u8Sad8x8DumpEnable & 1);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,10,stRegSadFcbdRing.reg0a,buf,pCount);
        if ((int)((u32)(u8)*(u8 *)((char *)&stRegSadFcbdRing.reg0a + 0) << 0x1f) < 0)
        {
            stRegSadFcbdRing.reg0b = (uint16)((u32)((int)pstSeqParam->stBlockInfoParam[5].stInfoBuffer.u64PhyAddr << 0xc) >> 0x10);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0xb,stRegSadFcbdRing.reg0b,buf,pCount);
            stRegSadFcbdRing.reg0c = (u16)((u32)(int)pstSeqParam->stBlockInfoParam[5].stInfoBuffer.u64PhyAddr >> 0x14) | (u16)((u32)(*(int *)((int)&pstSeqParam->stBlockInfoParam[5].stInfoBuffer.u64PhyAddr + 4) << 0x1c) >> 0x10);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0xc,stRegSadFcbdRing.reg0c,buf,pCount);
        }
        stRegSadFcbdRing.reg_sad_resvered_0e = (u8)*(volatile u16 *)((int)pstSeqParam->pVenSadFbcdRingBase + 0x38);
        stRegSadFcbdRing.reg_deflicker_flast_blk_factor = pstSeqParam->stDeflickerSeqParam.u8DeflickerRightBottomFactor;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0xe,stRegSadFcbdRing.reg0e,buf,pCount);
        stRegSadFcbdRing.reg_sad_hw_threhold0 = pstSeqParam->stSadInfo.u8HwThrehold0;
        stRegSadFcbdRing.reg_sad_hw_threhold1 = pstSeqParam->stSadInfo.u8HwThrehold1;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x40,stRegSadFcbdRing.reg40,buf,pCount);
        stRegSadFcbdRing.reg_sad_hw_threhold2 = pstSeqParam->stSadInfo.u8HwThrehold2;
        stRegSadFcbdRing.reg_sad_hw_threhold3 = pstSeqParam->stSadInfo.u8HwThrehold3;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x41,stRegSadFcbdRing.reg41,buf,pCount);
        iVar4 = 0x42;
        stRegSadFcbdRing.reg_sad_sw_threhold0 = pstSeqParam->stSadInfo.u8SwThrehold0;
        stRegSadFcbdRing.reg_sad_sw_threhold1 = pstSeqParam->stSadInfo.u8SwThrehold1;
        value_00 = stRegSadFcbdRing.reg42;
    }
    _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,iVar4,value_00,buf,pCount);
    if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
    {
        pvVar3 = pstSeqParam->pVenSadFbcdRingBase;
        if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
        {
            uVar5 = ((int)(pstSeqParam->stResParam.u16EncHeightAlign + 0x1f) >> 5) * ((int)(pstSeqParam->stResParam.u16EncWidthAlign + 0x1f) >> 5);
            stRegSadFcbdRing.reg30 = (uint16)((uVar5 & 0x3fffff) << 6);
            goto LAB_60024c90;
        }
        stRegSadFcbdRing.reg2e = *(__typeof__(((ST_RegSadFcbdRing *)0)->reg2e) *) &pstFrameParam->stInputBuf[0].u32Stride;
        _HalVencOpsVencCmdWrite(pvVar3,0x2e,stRegSadFcbdRing.reg2e,buf,pCount);
        value_01 = *(u16 *)&pstFrameParam->stInputBuf[1].u32Stride;
        iVar4 = 0x2f;
        stRegSadFcbdRing.reg2f = (__typeof__(((ST_RegSadFcbdRing *)0)->reg2f))value_01;
    LAB_60024cd2:
        pvVar3 = pstSeqParam->pVenSadFbcdRingBase;
    }
    else
    {
        if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
        {
            if (pstSeqParam->u8PreLoadEnable == 0)
                VenLogE("error: preload not open!\n");
            stRegSadFcbdRing.reg10 = (stRegSadFcbdRing.reg10 & 0xfff8) | 5;
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x10,stRegSadFcbdRing.reg10,buf,pCount);
            stRegSadFcbdRing.reg12 = (uint16)((u32)((int)pstFrameParam->stInputCompressHeaderBuf[0].u64PhyAddr << 0xc) >> 0x10);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x12,stRegSadFcbdRing.reg12,buf,pCount);
            stRegSadFcbdRing.reg13 = (u16)((u32)(int)pstFrameParam->stInputCompressHeaderBuf[0].u64PhyAddr >> 0x14) | (u16)((u32)(*(int *)((int)&pstFrameParam->stInputCompressHeaderBuf[0].u64PhyAddr + 4) << 0x1c) >> 0x10);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x13,stRegSadFcbdRing.reg13,buf,pCount);
            stRegSadFcbdRing.reg18 = (uint16)((u32)((int)pstFrameParam->stInputCompressHeaderBuf[1].u64PhyAddr << 0xc) >> 0x10);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x18,stRegSadFcbdRing.reg18,buf,pCount);
            stRegSadFcbdRing.reg19 = (u16)((u32)(int)pstFrameParam->stInputCompressHeaderBuf[1].u64PhyAddr >> 0x14) | (u16)((u32)(*(int *)((int)&pstFrameParam->stInputCompressHeaderBuf[1].u64PhyAddr + 4) << 0x1c) >> 0x10);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x19,stRegSadFcbdRing.reg19,buf,pCount);
            stRegSadFcbdRing.reg20 = (uint16)((u32)((int)pstFrameParam->stInputBuf[0].u64PhyAddr << 0xc) >> 0x10);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x20,stRegSadFcbdRing.reg20,buf,pCount);
            stRegSadFcbdRing.reg21 = (u16)((u32)(int)pstFrameParam->stInputBuf[0].u64PhyAddr >> 0x14) | (u16)((u32)(*(int *)((int)&pstFrameParam->stInputBuf[0].u64PhyAddr + 4) << 0x1c) >> 0x10);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x21,stRegSadFcbdRing.reg21,buf,pCount);
            stRegSadFcbdRing.reg28 = (uint16)((u32)((int)pstFrameParam->stInputBuf[1].u64PhyAddr << 0xc) >> 0x10);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x28,stRegSadFcbdRing.reg28,buf,pCount);
            stRegSadFcbdRing.reg29 = (u16)((u32)(int)pstFrameParam->stInputBuf[1].u64PhyAddr >> 0x14) | (u16)((u32)(*(int *)((int)&pstFrameParam->stInputBuf[1].u64PhyAddr + 4) << 0x1c) >> 0x10);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x29,stRegSadFcbdRing.reg29,buf,pCount);
            if (-1 < (int)((u32)(u8)*(u8 *)((char *)&stRegSadFcbdRing.reg10 + 0) << 0x1d))
                goto LAB_60024d2e;
            pvVar3 = pstSeqParam->pVenSadFbcdRingBase;
            uVar5 = ((int)(pstSeqParam->stResParam.u16EncHeightAlign + 0x1f) >> 5) * ((int)(pstSeqParam->stResParam.u16EncWidthAlign + 0x1f) >> 5);
            stRegSadFcbdRing.reg30 = (uint16)((uVar5 & 0x3fffff) << 6);
        LAB_60024c90:
            _HalVencOpsVencCmdWrite(pvVar3,0x30,stRegSadFcbdRing.reg30,buf,pCount);
            stRegSadFcbdRing.reg_max_offset_yaddr_high = (s8)((uVar5 & 0x3fffff) >> 10) ;
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x31,stRegSadFcbdRing.reg31,buf,pCount);
            stRegSadFcbdRing.reg32 = (uint16)((uVar5 & 0x3fffff) << 5);
            _HalVencOpsVencCmdWrite(pstSeqParam->pVenSadFbcdRingBase,0x32,stRegSadFcbdRing.reg32,buf,pCount);
            stRegSadFcbdRing.reg_max_offset_caddr_high = (s8)((uVar5 & 0x3fffff) >> 0xb);
            iVar4 = 0x33;
            value_01 = stRegSadFcbdRing.reg33;
            goto LAB_60024cd2;
        }
        pvVar3 = pstSeqParam->pVenSadFbcdRingBase;
        iVar4 = 0x10;
        stRegSadFcbdRing.reg10 = stRegSadFcbdRing.reg10 & 0xfff8;
        value_01 = stRegSadFcbdRing.reg10;
    }
    _HalVencOpsVencCmdWrite(pvVar3,iVar4,value_01,buf,pCount);
LAB_60024d2e:
    if (pstFrameParam->u8OutputYuv == 0)
    {
        stRegVenScdn.reg00 = stRegVenScdn.reg00 & 0xffdc;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0,stRegVenScdn.reg00,buf,pCount);
        stRegVenScdn.reg10 = stRegVenScdn.reg10 & 0xfffe;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x10,stRegVenScdn.reg10,buf,pCount);
        pvVar3 = pstSeqParam->pVenScdnBase;
        iVar4 = 0x18;
        stRegVenScdn.reg18 = stRegVenScdn.reg18 & 0xfffe;
        value_02 = stRegVenScdn.reg18;
    }
    else
    {
        if (pstSeqParam->stScdnInfo.stHvsdInfo.stHsdInfo.eFilterSource == E_VENC_HVSD_FILTER_SRC_FROM_SRAM)
            _HalVencOpsScdnUpdateSramTable(pstSeqParam->pVenScdnBase,buf,pCount, pstSeqParam->stScdnInfo.stHvsdInfo.stHsdInfo.pu8Table,1);
        if (pstSeqParam->stScdnInfo.stHvsdInfo.stVsdInfo.eFilterSource == E_VENC_HVSD_FILTER_SRC_FROM_SRAM)
            _HalVencOpsScdnUpdateSramTable(pstSeqParam->pVenScdnBase,buf,pCount, pstSeqParam->stScdnInfo.stHvsdInfo.stVsdInfo.pu8Table,0);
        *(u8 *)((char *)&stRegVenScdn.reg00 + 0) = (pstSeqParam->stScdnInfo.stDdaInfo.u16DdaHsclRatio != 0) | 0x40U | (pstSeqParam->stScdnInfo.stDdaInfo.u16DdaVsclRatio != 0) << 1 | (pstSeqParam->stScdnInfo.u8Avg444To420 & 1) << 4 | (pstSeqParam->stScdnInfo.u8ByPassMode & 1) << 5 | (*(u8 *)((char *)&stRegVenScdn.reg00 + 0) & 0x8c) ;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0,stRegVenScdn.reg00,buf,pCount);
        stRegVenScdn.reg01 = (__typeof__(((ST_RegVenScdn *)0)->reg01)) pstSeqParam->stScdnInfo.stDdaInfo.u16DdaHsclRatio;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,1,stRegVenScdn.reg01,buf,pCount);
        stRegVenScdn.reg02 = (__typeof__(((ST_RegVenScdn *)0)->reg02)) pstSeqParam->stScdnInfo.stDdaInfo.u16DdaVsclRatio;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,2,stRegVenScdn.reg02,buf,pCount);
        stRegVenScdn.reg03 = (stRegVenScdn.reg03 & 0xc000) | (pstSeqParam->stScdnInfo.stDdaInfo.u16DdaOutWidth & 0x3fff);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,3,stRegVenScdn.reg03,buf,pCount);
        stRegVenScdn.reg04 = (stRegVenScdn.reg04 & 0xc000) | (pstSeqParam->stScdnInfo.stDdaInfo.u16DdaOutHeight & 0x3fff);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,4,stRegVenScdn.reg04,buf,pCount);
        stRegVenScdn.reg08 = (stRegVenScdn.reg08 & 0xc000) | (pstSeqParam->stScdnInfo.u16InputWidth & 0x3fff);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,8,stRegVenScdn.reg08,buf,pCount);
        stRegVenScdn.reg09 = (stRegVenScdn.reg09 & 0xc000) | (pstSeqParam->stScdnInfo.u16InputHeight & 0x3fff);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,9,stRegVenScdn.reg09,buf,pCount);
        *(u8 *)((char *)&stRegVenScdn.reg10 + 0) = (*(u8 *)((char *)&stRegVenScdn.reg10 + 0) & 0xfe) | (pstSeqParam->stScdnInfo.stHvsdInfo.stHsdInfo.u32Ratio != 0);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x10,stRegVenScdn.reg10,buf,pCount);
        stRegVenScdn.reg11 = 0;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x11,0,buf,pCount);
        stRegVenScdn.reg12 = stRegVenScdn.reg12 & 0xff80;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x12,stRegVenScdn.reg12,buf,pCount);
        stRegVenScdn.reg13 = *(__typeof__(((ST_RegVenScdn *)0)->reg13) *) &pstSeqParam->stScdnInfo.stHvsdInfo.stHsdInfo.u32Ratio;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x13,stRegVenScdn.reg13,buf,pCount);
        pstHvsdInfo_00 = &pstSeqParam->stScdnInfo.stHvsdInfo;
        *(u8 *)((char *)&stRegVenScdn.reg14 + 0) = (*(u8 *)((char *)&stRegVenScdn.reg14 + 0) & 0x80) | ((u8)(pstSeqParam->stScdnInfo.stHvsdInfo.stHsdInfo.u32Ratio >> 0x10) & 0x7f);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x14,stRegVenScdn.reg14,buf,pCount);
        pEVar6 = &pstSeqParam->stScdnInfo.stHvsdInfo.stHsdInfo.eFilterMode;
        EVar7 = *pEVar6;
        *(u8 *)((char *)&stRegVenScdn.reg15 + 0) = (EVar7 == E_VENC_HVSD_FILTER_MODE_BICUBIC) | (EVar7 == E_VENC_HVSD_FILTER_MODE_BILINEAR) * 2 | (*(u8 *)((char *)&stRegVenScdn.reg15 + 0) & 0xfc);
        bVar2 = _HalVencOpsGetFixCoefModeY(&pstHvsdInfo_00->stHsdInfo);
        *(u8 *)((char *)&stRegVenScdn.reg15 + 0) = (*(u8 *)((char *)&stRegVenScdn.reg15 + 0) & 0x8f) | (bVar2 & 7) << 4;
        bVar2 = _HalVencOpsGetFixCoefSelY(&pstHvsdInfo_00->stHsdInfo);
        stRegVenScdn.reg15 = (bVar2 & 1) << 7 | 0x8000 | (stRegVenScdn.reg15 & 0x407f);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x15,stRegVenScdn.reg15,buf,pCount);
        EVar7 = *pEVar6;
        *(u8 *)((char *)&stRegVenScdn.reg16 + 0) = (EVar7 == E_VENC_HVSD_FILTER_MODE_BICUBIC) | (EVar7 == E_VENC_HVSD_FILTER_MODE_BILINEAR) * 2 | (*(u8 *)((char *)&stRegVenScdn.reg16 + 0) & 0xfc);
        bVar2 = _HalVencOpsGetFixCoefModeC(&pstHvsdInfo_00->stHsdInfo);
        *(u8 *)((char *)&stRegVenScdn.reg16 + 0) = (*(u8 *)((char *)&stRegVenScdn.reg16 + 0) & 0x8f) | (bVar2 & 7) << 4;
        bVar2 = _HalVencOpsGetFixCoefSelC(&pstHvsdInfo_00->stHsdInfo);
        stRegVenScdn.reg16 = (bVar2 & 1) << 7 | 0x8000 | (stRegVenScdn.reg16 & 0x407f);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x16,stRegVenScdn.reg16,buf,pCount);
        *(u8 *)((char *)&stRegVenScdn.reg18 + 0) = (*(u8 *)((char *)&stRegVenScdn.reg18 + 0) & 0xfe) | (pstSeqParam->stScdnInfo.stHvsdInfo.stVsdInfo.u32Ratio != 0);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x18,stRegVenScdn.reg18,buf,pCount);
        stRegVenScdn.reg19 = 0;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x19,0,buf,pCount);
        stRegVenScdn.reg1a = stRegVenScdn.reg1a & 0xff80;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x1a,stRegVenScdn.reg1a,buf,pCount);
        stRegVenScdn.reg1b = *(__typeof__(((ST_RegVenScdn *)0)->reg1b) *) &pstSeqParam->stScdnInfo.stHvsdInfo.stVsdInfo.u32Ratio;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x1b,stRegVenScdn.reg1b,buf,pCount);
        *(u8 *)((char *)&stRegVenScdn.reg1c + 0) = (*(u8 *)((char *)&stRegVenScdn.reg1c + 0) & 0x80) | ((u8)(pstSeqParam->stScdnInfo.stHvsdInfo.stVsdInfo.u32Ratio >> 0x10) & 0x7f);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x1c,stRegVenScdn.reg1c,buf,pCount);
        EVar7 = pstSeqParam->stScdnInfo.stHvsdInfo.stVsdInfo.eFilterMode;
        pstHvsdInfo = &pstSeqParam->stScdnInfo.stHvsdInfo.stVsdInfo;
        *(u8 *)((char *)&stRegVenScdn.reg1d + 0) = (EVar7 == E_VENC_HVSD_FILTER_MODE_BICUBIC) | (EVar7 == E_VENC_HVSD_FILTER_MODE_BILINEAR) * 2 | (*(u8 *)((char *)&stRegVenScdn.reg1d + 0) & 0xfc);
        bVar2 = _HalVencOpsGetFixCoefModeY(pstHvsdInfo);
        *(u8 *)((char *)&stRegVenScdn.reg1d + 0) = (*(u8 *)((char *)&stRegVenScdn.reg1d + 0) & 0x8f) | (bVar2 & 7) << 4;
        bVar2 = _HalVencOpsGetFixCoefSelY(pstHvsdInfo);
        stRegVenScdn.reg1d = (bVar2 & 1) << 7 | 0x8000 | (stRegVenScdn.reg1d & 0x407f);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x1d,stRegVenScdn.reg1d,buf,pCount);
        EVar7 = pstSeqParam->stScdnInfo.stHvsdInfo.stVsdInfo.eFilterMode;
        *(u8 *)((char *)&stRegVenScdn.reg1e + 0) = (EVar7 == E_VENC_HVSD_FILTER_MODE_BICUBIC) | (EVar7 == E_VENC_HVSD_FILTER_MODE_BILINEAR) * 2 | (*(u8 *)((char *)&stRegVenScdn.reg1e + 0) & 0xfc);
        bVar2 = _HalVencOpsGetFixCoefModeC(pstHvsdInfo);
        *(u8 *)((char *)&stRegVenScdn.reg1e + 0) = (*(u8 *)((char *)&stRegVenScdn.reg1e + 0) & 0x8f) | (bVar2 & 7) << 4;
        bVar2 = _HalVencOpsGetFixCoefSelC(pstHvsdInfo);
        stRegVenScdn.reg1e = (bVar2 & 1) << 7 | 0x8000 | (stRegVenScdn.reg1e & 0x407f);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x1e,stRegVenScdn.reg1e,buf,pCount);
        stRegVenScdn.reg26 = (stRegVenScdn.reg26 & 0xc000) | (pstSeqParam->stScdnInfo.stHvsdInfo.stHsdInfo.u16OutSize & 0x3fff);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x26,stRegVenScdn.reg26,buf,pCount);
        stRegVenScdn.reg27 = (stRegVenScdn.reg27 & 0xc000) | (pstSeqParam->stScdnInfo.stHvsdInfo.stVsdInfo.u16OutSize & 0x3fff);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x27,stRegVenScdn.reg27,buf,pCount);
        stRegVenScdn.reg28 = (stRegVenScdn.reg28 & 0xc000) | (pstSeqParam->stScdnInfo.u16OutputBuffStrideY & 0x3fff);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x28,stRegVenScdn.reg28,buf,pCount);
        stRegVenScdn.reg29 = (stRegVenScdn.reg29 & 0xc000) | (pstSeqParam->stScdnInfo.u16OutputBuffStrideC & 0x3fff);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x29,stRegVenScdn.reg29,buf,pCount);
        stRegVenScdn.reg2a = (uint16)((u32)((int)pstSeqParam->stScdnInfo.u64OutputBuffBaseY << 0xc) >> 0x10);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x2a,stRegVenScdn.reg2a,buf,pCount);
        stRegVenScdn.reg2b = (u16)((u32)(int)pstSeqParam->stScdnInfo.u64OutputBuffBaseY >> 0x14) | (u16)((u32)(*(int *)((int)&pstSeqParam->stScdnInfo.u64OutputBuffBaseY + 4) << 0x1c) >> 0x10);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x2b,stRegVenScdn.reg2b,buf,pCount);
        stRegVenScdn.reg2c = (uint16)((u32)((int)pstSeqParam->stScdnInfo.u64OutputBuffBaseC << 0xc) >> 0x10);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x2c,stRegVenScdn.reg2c,buf,pCount);
        stRegVenScdn.reg2d = (u16)((u32)(int)pstSeqParam->stScdnInfo.u64OutputBuffBaseC >> 0x14) | (u16)((u32)(*(int *)((int)&pstSeqParam->stScdnInfo.u64OutputBuffBaseC + 4) << 0x1c) >> 0x10);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x2d,stRegVenScdn.reg2d,buf,pCount);
        stRegVenScdn.reg2f = (stRegVenScdn.reg2f & 0xfcfe) | 0x201;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x2f,stRegVenScdn.reg2f,buf,pCount);
        lVar1 = (u64)pstSeqParam->stScdnInfo.u16OutputHeight * (u64)pstSeqParam->stScdnInfo.u16OutputBuffStrideY + pstSeqParam->stScdnInfo.u64OutputBuffBaseY;
        stRegVenScdn.reg30 = stRegVenScdn.reg2a;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x30,stRegVenScdn.reg2a,buf,pCount);
        stRegVenScdn.reg31 = stRegVenScdn.reg2b;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x31,stRegVenScdn.reg2b,buf,pCount);
        local_108 = (u32)lVar1;
        local_104 = (int)((u64)lVar1 >> 0x20);
        value = (u16)((u64)lVar1 >> 0x10) >> 4 | (u16)((u32)(local_104 << 0x1c) >> 0x10);
        stRegVenScdn.reg32 = (uint16)(local_108 >> 4);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x32,stRegVenScdn.reg32,buf,pCount);
        stRegVenScdn.reg33 = value;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x33,value,buf,pCount);
        uVar5 = (u32)pstSeqParam->stScdnInfo.u16OutputBuffStrideC * (u32)pstSeqParam->stScdnInfo.u16OutputHeight >> 1;
        uVar8 = (u32)pstSeqParam->stScdnInfo.u64OutputBuffBaseC;
        iVar4 = *(int *)((int)&pstSeqParam->stScdnInfo.u64OutputBuffBaseC + 4);
        uVar9 = uVar5 + uVar8;
        stRegVenScdn.reg34 = stRegVenScdn.reg2c;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x34,stRegVenScdn.reg2c,buf,pCount);
        value_02 = (u16)(uVar9 >> 0x14) | (u16)((iVar4 + (u32)((u32)(uVar5) + (u32)(uVar8) < (u32)(uVar5))) * 0x10000000 >> 0x10);
        stRegVenScdn.reg35 = stRegVenScdn.reg2d;
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x35,stRegVenScdn.reg2d,buf,pCount);
        stRegVenScdn.reg36 = (uint16)(uVar9 >> 4);
        _HalVencOpsVencCmdWrite(pstSeqParam->pVenScdnBase,0x36,stRegVenScdn.reg36,buf,pCount);
        pvVar3 = pstSeqParam->pVenScdnBase;
        iVar4 = 0x37;
        stRegVenScdn.reg37 = value_02;
    }
    _HalVencOpsVencCmdWrite(pvVar3,iVar4,value_02,buf,pCount);
    if (pstSeqParam->u8Colorbar == 0)
    {
        bVar2 = *(u8 *)((char *)&stRegGpCtrl.reg59 + 1) & 0x7f;
    }
    else
        bVar2 = (u8)((pstFrameParam->u32FrameCnt & 7) << 4) | 0x80 | (*(u8 *)((char *)&stRegGpCtrl.reg59 + 1) & 0xf);
    *(u8 *)((char *)&stRegGpCtrl.reg59 + 1) = bVar2;
    _HalVencOpsVencCmdWrite(pstSeqParam->pGpctrlBase,0x59,(u16)stRegGpCtrl.reg59,buf,pCount);
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencOpsGetFrameStatusName(E_FRAME_STATUS eFrameStatus, char *pu8StatusName)
{
    char *p2;

    if (eFrameStatus == E_FRAME_STATUS_RING_BUFF_OVERFLOW_HW)
    {
        p2 = "ring buff overflow";
    }
    else if (eFrameStatus == E_FRAME_STATUS_RING_STATUS_OVERFLOW_HW)
    {
        p2 = "ring status overflow";
    }
    else if (eFrameStatus == E_FRAME_STATUS_IFC_ERR_HW)
    {
        p2 = "ifc error";
    }
    else if (eFrameStatus == E_FRAME_STATUS_PRE_CHN_ERROR_SW)
    {
        p2 = "pre-chn error";
    }
    else if (eFrameStatus - E_FRAME_STATUS_ENTRY_STATUS_INVALID_1ST_SW < 2)
    {
        p2 = "entry status invalid";
    }
    else if (eFrameStatus - E_FRAME_STATUS_ENTRY_SIZE_OVERFLOW_1ST_SW < 2)
    {
        p2 = "entry size overflow";
    }
    else if (eFrameStatus - E_FRAME_STATUS_ENTRY_BUFF_OVERWRITE_1ST_SW < 2)
    {
        p2 = "entry buff overwrite";
    }
    else if (eFrameStatus == E_FRAME_STATUS_ENTRY_FRMIDX_INVALID_SW)
    {
        p2 = "entry with curr frm-idx not found";
    }
    else if (eFrameStatus == E_FRAME_STATUS_ENTRY_CHNIDX_INVALID_SW)
    {
        p2 = "entry with curr chn-idx not found";
    }
    else if (eFrameStatus == E_FRAME_STATUS_ENTRY_START_ADDR_INVALID_SW)
    {
        p2 = "entry start addr out of ring buff";
    }
    else
    {
        if (eFrameStatus != E_FRAME_STATUS_WAIT_SCL_WRITE_SW)
            return E_CODEC_RET_SUCCESS;
        p2 = "wait scl write timeout";
    }
    CamOsSnprintf(pu8StatusName,0x40,p2);
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET HalVencOpsGetFrameStatus(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    void *pvVar1;

    pvVar1 = pstSeqParam->stDumpRegMapBuf.pVirtAddr;
    if (((*(u8 *)((int)pvVar1 + 0x18) & 0xf) == 7) || ((*(u32 *)((int)pvVar1 + 0x30) & 0xe) != 0))
    {
        VenLogW("[%s %d] ctx: %d  src: 0x%x 0x%x\n","hal_venc_ops.c",0x4fc,(u32)pstSeqParam->u8CtxId, *(u8 *)((int)pvVar1 + 0x18) & 0xf,*(u32 *)((int)pvVar1 + 0x30));
        pstFrameParam->stCurFrameDoneInfo.eFrameDoneStatus = E_FRAME_DONE_OFLOW;
    }
    if ((pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC) && ((*(u32 *)((int)pvVar1 + 0x3c) & 0x1e0) != 0))
    {
        VenLogW("[%s %d] ctx: %d  ifc error %x %x\n","hal_venc_ops.c",0x502,(u32)pstSeqParam->u8CtxId, *(u32 *)((int)pvVar1 + 0x3c),*(u8 *)((int)pvVar1 + 0x18) & 0xf);
        pstFrameParam->stCurFrameDoneInfo.eFrameDoneStatus = E_FRAME_DONE_OFLOW;
    }
    if ((*(int *)((int)pvVar1 + 0x2c) == 0) || ((*(u32 *)((int)pvVar1 + 0x3c) & 0x1f) != 0))
    {
        VenLogW("[%s %d] ctx: %d  frame drop 0x%x,0x%x,0x%x\n","hal_venc_ops.c",0x509, (u32)pstSeqParam->u8CtxId,*(int *)((int)pvVar1 + 0x2c), *(u8 *)((int)pvVar1 + 0x18) & 0xf,*(u32 *)((int)pvVar1 + 0x3c));
        pstFrameParam->stCurFrameDoneInfo.eFrameDoneStatus = E_FRAME_DONE_DROP;
    }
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

E_CODEC_RET HalVencOpsVenCfg(ST_HalSeqParam *pstHalSeqParams, ST_HalFrameParam *pstHalFrameParams)
{
    E_CODEC_RET EVar1;
    ST_HalVencHwReg *pstHwReg;

    if ((pstHalSeqParams == NULL) || (pstHalFrameParams == NULL))
    {
        VenLogE("pstSeqParam=0x%px, pstFrameParam=0x%px\n",pstHalSeqParams,pstHalFrameParams);
    }
    else
    {
        pstHwReg = pstHalSeqParams->stRegMapBuf.pVirtAddr;
        if (pstHwReg == NULL)
        {
            VenLogE("HwReg NULL\n");
        }
        else
        {
            EVar1 = _HalVencOpsVencCfg(pstHalSeqParams,pstHalFrameParams,pstHwReg);
            if (EVar1 == E_CODEC_RET_SUCCESS)
            {
                EVar1 = _HalVencOpsCmdCfg(pstHalSeqParams,pstHalFrameParams);
                if (EVar1 == E_CODEC_RET_SUCCESS)
                    return E_CODEC_RET_SUCCESS;
                return E_CODEC_RET_FAIL;
            }
        }
    }
    return E_CODEC_RET_FAIL;
}

E_CODEC_RET HalVencOpsRiscvFrameCfg(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalFrmThrParam *pSVar1;
    ST_HalCurFrameRcInfo *pSVar2;
    ST_HalCurFrameRcInfo *pSVar3;
    u32 p1;
    u8 uVar4;
    ST_HalFrameParam *pSVar5;
    void *pvVar6;
    u32 *puVar7;

    pvVar6 = pstSeqParam->stRiscvFrameBuf.pVirtAddr;
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_SEQ) != E_HAL_PART_UPDATE_FRAME)
    {
        pSVar5 = pstFrameParam;
        puVar7 = (u32 *)((int)pvVar6 + 0x114);
        do
        {
            pSVar2 = &pSVar5->stCurFrameRcInfo;
            pSVar3 = &pSVar5->stCurFrameRcInfo;
            pSVar5 = (ST_HalFrameParam *)&pSVar5->u16ColRefPoc;
            *puVar7 = (u32)pSVar2->stReEncodeParam[0].u64PhyAddr >> 4 | *(int *)((int)&pSVar3->stReEncodeParam[0].u64PhyAddr + 4) << 0x1c;
            puVar7 = puVar7 + 1;
        } while (pSVar5 != (ST_HalFrameParam *)(pstFrameParam->u32MultiTileStartPhyAddr + 10));
    }
    pSVar1 = &pstSeqParam->stFrmThrParam;
    if (pstFrameParam->u16Poc != 0)
        pSVar1 = (ST_HalFrmThrParam *)&pstSeqParam->stFrmThrParam.u32PFrmSizeThr;
    *(uint32 *)((int)pvVar6 + 0x110) = pSVar1->u32IFrmSizeThr;
    *(uint8 *)((int)pvVar6 + 0x105) = pstFrameParam->stCurFrameRcInfo.u8MaxReEncodeTimes;
    if ((pstSeqParam->stPartialUpdate.eBitFlag & E_HAL_PART_UPDATE_CUSTOMER_MAP) != E_HAL_PART_UPDATE_FRAME)
    {
        *(uint8 *)((int)pvVar6 + 0x102) = pstSeqParam->stIntraRefresh.u8IntraRefreshYPosMin * pstSeqParam->stIntraRefresh.u8IntraRefreshPosFactor;
        *(uint8 *)((int)pvVar6 + 0x103) = pstSeqParam->stIntraRefresh.u8IntraRefreshYPosMax * pstSeqParam->stIntraRefresh.u8IntraRefreshPosFactor + -1;
        uVar4 = 0;
        if (pstSeqParam->stIntraRefresh.u8IntraRefreshFrameEn != 0)
        {
            if ((pstFrameParam->stCurFrameMapInfo.u8QpMapEnable == 0) && (pstFrameParam->stCurFrameMapInfo.u8ForceTypeEnable == 0))
            {
                uVar4 = 2;
            }
            else
                uVar4 = 1;
        }
        *(u8 *)((int)pvVar6 + 0x100) = uVar4;
        *(uint8 *)((int)pvVar6 + 0x104) = pstFrameParam->stCurFrameMapInfo.u8QpMapPingPongCnt;
        *(uint8 *)((int)pvVar6 + 0x101) = pstFrameParam->u8ForceSkip;
    }
    *(short *)((int)pvVar6 + 0x106) = (short)pstFrameParam->u32MemCmdqStartAddr;
    *(u16 *)((int)pvVar6 + 0x108) = *(u16 *)((int)&pstFrameParam->u32MemCmdqStartAddr + 2);
    *(short *)((int)pvVar6 + 0x10a) = (short)pstFrameParam->u32MemCmdqEndAddr;
    *(u16 *)((int)pvVar6 + 0x10c) = *(u16 *)((int)&pstFrameParam->u32MemCmdqEndAddr + 2) ;
    *(uint16 *)((int)pvVar6 + 0x10e) = pstFrameParam->u16CmdqHwBankBase;
    p1 = pstSeqParam->stRiscvFrameBuf.u32Size;
    pvVar6 = pstSeqParam->stRiscvFrameBuf.pVirtAddr;
    if (pstSeqParam->funcFlushCacheCb == NULL)
    {
        CamOsMemFlush(pvVar6,p1);
    }
    else
        (*pstSeqParam->funcFlushCacheCb)(pvVar6,p1);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencOpsEncDone(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalCurFrameDoneInfo *pstFrmDoneInfo)
{
    void *pvVar1;
    uint32 uVar2;
    u32 uVar3;
    int iVar4;
    uint8 *puVar5;
    u16 *puVar6;
    uint16 *puVar7;
    E_CODEC_RET EVar8;
    u16 *puVar9;
    char u8StatusName[64];

    puVar5 = pstSeqParam->stFrameDumpMapBuf.pVirtAddr;
    HalVencOpsGetFrameStatus(pstSeqParam,pstFrameParam);
    if (pstFrmDoneInfo->eFrameDoneStatus == E_FRAME_DONE_SUCCESS)
    {
        pvVar1 = pstSeqParam->stFrameDumpMapBuf.pVirtAddr;
        uVar3 = pstSeqParam->stFrameDumpMapBuf.u32Size;
        if (pstSeqParam->funcFlushCacheCb == NULL)
        {
            CamOsMemFlush(pvVar1,uVar3);
        }
        else
            (*pstSeqParam->funcFlushCacheCb)(pvVar1,uVar3);
        pstFrmDoneInfo->u8ReEncodeTimes = puVar5[2];
        pstFrmDoneInfo->u32HwEncodeFrameCycle = *(uint32 *)(puVar5 + 0x28);
        pstFrmDoneInfo->u16RoiCnt = *(uint16 *)(puVar5 + 0x22);
        pstFrmDoneInfo->u8RingDropCnt = puVar5[3];
        pstFrmDoneInfo->u8LargeMvPercent = *puVar5;
        pstFrmDoneInfo->u8NextHvsLevel = puVar5[1];
        if (puVar5[4] != 0)
            VenLogW("chn %d riscv trigger cmdq timeout\n",(u32)pstSeqParam->u8CtxId);
        if (*(int *)(puVar5 + 0x24) != 0)
        {
            u8StatusName[0] = 0;
            u8StatusName[1] = 0;
            u8StatusName[2] = 0;
            u8StatusName[3] = 0;
            memset(u8StatusName + 4,0,0x3c);
            _HalVencOpsGetFrameStatusName(*(E_FRAME_STATUS *)(puVar5 + 0x24),u8StatusName);
            VenLogW("%s %d. chn%u frame%u: status %d, (%s)\n","hal_venc_ops.c",0x5a2, (u32)pstSeqParam->u8CtxId,pstFrameParam->u32FrameCnt,*(int *)(puVar5 + 0x24), u8StatusName);
            if (pstSeqParam->stInputRing.u8InputRingEnable != 0)
            {
                VenLogW("%s %d. ring idx:0x%x u8HwBufStatus:0x%x, sclLine:%u\n","hal_venc_ops.c",0x5a8, (u32)pstFrameParam->u16InputRingIdx,(u32)puVar5[5], (u32)*(u16 *)(puVar5 + 0x20));
                puVar6 = (u16 *)(puVar5 + 8);
                do
                {
                    puVar9 = puVar6 + 1;
                    VenLogW("%s %d. entry selStatus 0x%x 0x%x, frmIdx %u\n","hal_venc_ops.c",0x5ac, (u32)*puVar6,(u32)puVar6[4],(u32)puVar6[8]);
                    puVar6 = puVar9;
                } while (puVar9 != (u16 *)(puVar5 + 0x10));
                pvVar1 = pstSeqParam->pVenSadFbcdRingBase;
                VenLogW("%s %d. ring payload size luma=%x, chrima = %x\n","hal_venc_ops.c",0x5b0, (((u32)(u16)(*(u16 *)((int)pvVar1 + 0x94)) << 16) | (u16)(*(u16 *)((int)pvVar1 + 0x90))), (((u32)(u16)(*(u16 *)((int)pvVar1 + 0xb4)) << 16) | (u16)(*(u16 *)((int)pvVar1 + 0xb0))));
                if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
                {
                    pvVar1 = pstSeqParam->pVenSadFbcdRingBase;
                    VenLogW("%s %d. ring header size luma=%x, chrima = %x\n","hal_venc_ops.c",0x5b5, (((u32)(u16)(*(u16 *)((int)pvVar1 + 0x5c)) << 16) | (u16)(*(u16 *)((int)pvVar1 + 0x58))), (((u32)(u16)(*(u16 *)((int)pvVar1 + 0x74)) << 16) | (u16)(*(u16 *)((int)pvVar1 + 0x70)))) ;
                }
            }
            if (((*(int *)(puVar5 + 0x24) - 1U < 2) && (pstFrameParam->u8OutputEs != 0)) && (uVar3 = (u32)pstFrameParam->stCurFrameRcInfo.u8SliceQp, uVar3 < 0x1c))
            {
                uVar2 = HalVcodecMathUintMin(0x1c - uVar3,8);
                pstFrameParam->u8NextFrameQpOffset = pstFrameParam->u8NextFrameQpOffset + (s8)uVar2;
            }
            pstFrmDoneInfo->eFrameDoneStatus = E_FRAME_DONE_OFLOW;
        }
        if (puVar5[6] != 0)
            VenLogW("chn %d cur rdma invalid %x\n",(u32)pstSeqParam->u8CtxId,(u32)puVar5[6]);
        EVar8 = E_CODEC_RET_SUCCESS;
        if ((pstSeqParam->stSadInfo.u8SADEnable != 0) && (pstFrameParam->u8OutputEs != 0))
        {
            pvVar1 = pstSeqParam->stSadResultBuf.pVirtAddr;
            uVar3 = pstSeqParam->stSadResultBuf.u32Size;
            if (pstSeqParam->funcFlushCacheCb == NULL)
            {
                CamOsMemFlush(pvVar1,uVar3);
            }
            else
                (*pstSeqParam->funcFlushCacheCb)(pvVar1,uVar3);
            puVar6 = (u16 *)((int)pvVar1 + -2);
            for (puVar7 = pstFrmDoneInfo->u16SadResult; &pstFrmDoneInfo->u64BsStartAddr != (uint64 *)puVar7; puVar7 = puVar7 + 1)
            {
                puVar6 = puVar6 + 1;
                uVar3 = ((u32)((u32)*puVar6 * 100) / (u32)(pstSeqParam->stSadInfo.u32MaxSadBlockCnt));
                *puVar7 = (uint16)uVar3;
            }
            iVar4 = 0x18f9;
            if (pstSeqParam->stSadInfo.u8FrmCalcSADEn != 0)
                iVar4 = 0x18fa;
            *(u8 *)((int)&pstSeqParam->funcFlushCacheCb + iVar4) = 1;
        }
    }
    else
        EVar8 = E_CODEC_RET_FAIL;
    return EVar8;
}

E_CODEC_RET HalVencOpsCheckStatus(ST_HalSeqParam *pstSeqParam, codec_status_e *peCodecStatus)
{
    u32 p1;
    codec_status_e cVar1;
    void *p0;

    p0 = pstSeqParam->stDumpRegMapBuf.pVirtAddr;
    p1 = pstSeqParam->stDumpRegMapBuf.u32Size;
    if (pstSeqParam->funcFlushCacheCb == NULL)
    {
        CamOsMemFlush(p0,p1);
    }
    else
        (*pstSeqParam->funcFlushCacheCb)(p0,p1);
    if (*(int *)((int)p0 + 0x2c) == 0)
    {
        if (-1 < (int)((u32)*(u8 *)((int)p0 + 0x19) << 0x1f))
        {
            cVar1 = CODEC_STATE_BUSY;
            goto LAB_600258aa;
        }
    }
    else
    {
        cVar1 = (u32)*(u8 *)((int)p0 + 0x18) & (CODEC_STATE_INSUFF_VLCBUF|CODEC_STATE_DROP_FRAME);
        if (cVar1 == CODEC_STATE_DROP_FRAME)
            goto LAB_600258aa;
        if (cVar1 == CODEC_STATE_RING_FULL)
        {
            cVar1 = CODEC_STATE_RE_ENCODE;
            goto LAB_600258aa;
        }
    }
    cVar1 = CODEC_STATE_DONE;
LAB_600258aa:
    *peCodecStatus = cVar1;
    return E_CODEC_RET_SUCCESS;
}

