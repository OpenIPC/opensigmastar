#include "hal_jpe_ops.h"
#include "hal_vcodec_common.h"
#include "hal_jpe_defs.h"
#include "cam_os_wrapper.h"
#include "venc_macros.h"

#define JPE_ALIGN_UP(x, n) (((x) + (n) - 1) & ~((n) - 1))
#define JPE_IS_NV_FMT(fmt) ((fmt) == E_JPE_RAW_N_V12 || (fmt) == E_JPE_RAW_N_V21)

s32 HAL_JPE_OPS_ParseToRegTable(HAL_JPE_DEFS_EncTask_t *pstEncTask, HAL_JPE_DEFS_EncParams_t *pstParams, HAL_JPE_DEFS_RegParams_t *pstJpeRegParams)
{
    HAL_JPE_REG_RegTable_t * pstJpeTable   = &pstJpeRegParams->stJpeTable;
    E_JPE_RAW_FORMAT eFmt          = pstParams->stJpeResolutionParams.eRawFormat;
    u64              u64OutputAddr = pstEncTask->stOutputBuffer.uMiuAddr;
    u64              u64InYAddr    = pstEncTask->stInputInfo.stInBufY.uMiuAddr;
    u64              u64InCAddr    = pstEncTask->stInputInfo.stInBufC.uMiuAddr;
    u32              u32MBUnit     = JPE_IS_NV_FMT(eFmt) ? 16 : 8;
    u32              u32TotalMb    = 0;
    u32              u32StartMb    = 0;

    pstJpeTable->uReg0f.tReg0f.reg_miu_clk_dynamic_en      = 1;
    pstJpeTable->uReg0f.tReg0f.reg_jpg_clk_dynamic_en      = 1;
    pstJpeTable->uReg0f.tReg0f.reg_jpe_mcm_off             = pstJpeRegParams->u8RgnAttached == 1 ? 1 : 0;
    pstJpeTable->uReg0f.tReg0f.reg_miu_clk_p_dynamic_en    = 1;
    pstJpeTable->uReg0f.tReg0f.reg_jpg_clk_p_dynamic_en    = 1;
    pstJpeTable->uReg0f.tReg0f.reg_ring_overflow_stop_en   = 1;
    pstJpeTable->uReg0f.tReg0f.reg_timeout_stop_en         = 1;
    pstJpeTable->uReg0f.tReg0f.reg_irq_pause_enc_en        = 1;
    pstJpeTable->uReg20.tReg20.reg_jpe_g_irq_mask          = 0;
    pstJpeTable->uReg28.tReg28.reg_jpe_g_cmq_irq_mask      = 0x7e;
    pstJpeTable->uReg01.nReg01                             = JPE_ALIGN_UP(pstParams->stJpeResolutionParams.u32CropW, 16);
    pstJpeTable->uReg02.nReg02                             = pstParams->stJpeResolutionParams.u32CropH;
    pstJpeTable->uReg0c.tReg0c.reg_jpe_g_y_pitch           = pstEncTask->stInputInfo.u32Pitch >> 4;
    pstJpeTable->uReg0d.tReg0d.reg_jpe_g_c_pitch           = pstEncTask->stInputInfo.u32Pitch >> 4;
    if (pstJpeRegParams->u8JpeTimeOutIrqEnable == 1)
    {
        pstJpeTable->uReg58.tReg58.reg_jpeg_timeout_en     = 1;
        pstJpeTable->uReg59.tReg59.reg_pjeg_timeout_cnt_st = pstJpeRegParams->u32JpeClkCycle[0];
        pstJpeTable->uReg59.tReg59.reg_pjeg_timeout_cnt_af = pstJpeRegParams->u32JpeClkCycle[1];
    }
    else
    {
        pstJpeTable->uReg58.tReg58.reg_jpeg_timeout_en = 0;
    }
    pstJpeTable->uReg55.tReg55.reg_jpeg_qns_bypass_en  = 0;
    pstJpeTable->uReg55.tReg55.reg_jpeg_qns_load_en    = pstEncTask->u8LoadQns ? 1 : 0;
    pstJpeTable->uReg55.tReg55.reg_jpeg_qns_lamda      = 8;
    pstJpeTable->uReg56.nReg56                         = pstJpeRegParams->u64QnsTableMiuAddr >> 4;
    pstJpeTable->uReg57.nReg57                         = pstJpeRegParams->u64QnsTableMiuAddr >> 20;
    pstJpeTable->uReg03.tReg03.reg_jpe2sc_hsk_off      = pstJpeRegParams->u8JpeHandShakeEnable == 1 ? 0 : 1;
    pstJpeTable->uReg03.tReg03.reg_jpe2sc_int_hsk_off  = 1;
    pstJpeTable->uReg03.tReg03.reg_de_bypass_en        = pstEncTask->stInputInfo.u8DeCompressEnable ? 0 : 1;
    pstJpeTable->uReg1a.tReg1a.reg_rst_mcu_cnt_num     = pstParams->stJpeRstMarkerParams.u32RestartInterval;
    pstJpeTable->uReg1b.tReg1b.reg_rstmarker_irq_en    = pstParams->stJpeRstMarkerParams.u32RestartInterval && pstParams->stJpeRstMarkerParams.u8RstIrqEnable ? 1 : 0;
    pstJpeTable->uReg08.nReg08                         = u64InYAddr >> 4;
    pstJpeTable->uReg09.nReg09                         = u64InYAddr >> 20;
    if (JPE_IS_NV_FMT(eFmt))
    {
        pstJpeTable->uReg0a.nReg0a = u64InCAddr >> 4;
        pstJpeTable->uReg0b.nReg0b = u64InCAddr >> 20;
    }

    if (pstEncTask->stInputInfo.eInBufMode == E_VENC_INPUT_NORMAL)
    {
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en  = 0;
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_ring_en = 0;
    }
    else if (pstEncTask->stInputInfo.eInBufMode == E_VENC_INPUT_RING)
    {
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en  = 0;
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_ring_en = 1;
    }
    else if (pstEncTask->stInputInfo.eInBufMode == E_VENC_INPUT_IMI)
    {
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en  = 1;
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_ring_en = 1;
    }

    if (pstEncTask->stInputInfo.eInBufMode == E_VENC_INPUT_IMI || pstEncTask->stInputInfo.eInBufMode == E_VENC_INPUT_RING)
    {
        pstJpeTable->uReg12.nReg12 = u64InYAddr >> 4;
        pstJpeTable->uReg13.nReg13 = u64InYAddr >> 20;
        if (JPE_IS_NV_FMT(eFmt))
        {
            pstJpeTable->uReg14.nReg14 = u64InCAddr >> 4;
            pstJpeTable->uReg15.nReg15 = u64InCAddr >> 20;
        }
        if (pstEncTask->stInputInfo.eInBufMode == E_VENC_INPUT_IMI)
        {
            u32TotalMb = 16 / u32MBUnit - 1;
            u32StartMb = 0;
        }
        else if (pstEncTask->stInputInfo.eInBufMode == E_VENC_INPUT_RING)
        {
            u32TotalMb = pstEncTask->stInputInfo.u16RingBufHeight / u32MBUnit - 1;
            u32StartMb = pstEncTask->stInputInfo.u16RingBufStartline / u32MBUnit;
        }
        pstJpeTable->uReg16.tReg16.reg_jpe_yuvldr_ring_start_mb_num = u32TotalMb - u32StartMb;
        pstJpeTable->uReg17.tReg17.reg_jpe_yuvldr_ring_total_mb_num = u32TotalMb;
        pstJpeTable->uReg00.tReg00.reg_jpe_g_frame_idx              = pstEncTask->stInputInfo.u32FrameIdx;
    }

    pstJpeTable->uReg50.tReg50.reg_obuf_full_stop_en = 1;
    pstJpeTable->uReg50.tReg50.reg_jpeg_obuf_adr_set = 0;
    pstJpeTable->uReg51.nReg51                       = u64OutputAddr >> 4;
    pstJpeTable->uReg52.nReg52                       = u64OutputAddr >> 20;
    pstJpeTable->uReg53.nReg53                       = (u64OutputAddr + pstEncTask->stOutputBuffer.uBufSize - 1) >> 4;
    pstJpeTable->uReg54.nReg54                       = (u64OutputAddr + pstEncTask->stOutputBuffer.uBufSize - 1) >> 20;

    pstJpeTable->uReg60.tReg60.reg_dump_reg_en = 1;
    pstJpeTable->uReg61.nReg61                 = pstEncTask->stDumpRegBuf.uMiuAddr >> 4;
    pstJpeTable->uReg62.nReg62                 = pstEncTask->stDumpRegBuf.uMiuAddr >> 20;

    pstJpeTable->uReg40.tReg40.reg_qtab_mem_load_en = 1;
    pstJpeTable->uReg41.nReg41                      = pstEncTask->stQTableBuf.uMiuAddr >> 4;
    pstJpeTable->uReg42.nReg42                      = pstEncTask->stQTableBuf.uMiuAddr >> 20;

    pstJpeTable->uReg0e.tReg0e.reg_jpe_padding_right_num = pstJpeTable->uReg01.nReg01 - pstParams->stJpeResolutionParams.u32CropW;
    if (JPE_IS_NV_FMT(eFmt))
    {
        pstJpeTable->uReg0e.tReg0e.reg_jpe_padding_bottom_num = JPE_ALIGN_UP(pstParams->stJpeResolutionParams.u32CropH, 16) - pstParams->stJpeResolutionParams.u32CropH;
    }
    else
    {
        pstJpeTable->uReg0e.tReg0e.reg_jpe_padding_bottom_num = JPE_ALIGN_UP(pstParams->stJpeResolutionParams.u32CropH, 8) - pstParams->stJpeResolutionParams.u32CropH;
    }
    pstJpeTable->uReg0e.tReg0e.reg_jpe_padding_method = 0;

    pstJpeTable->uReg39.tReg39.reg_jpe_roi_en       = pstEncTask->u16RoiBitFlag ? 1 : 0;
    pstJpeTable->uReg3b.tReg3b.reg_jpe_roi_bit_flag = pstEncTask->u16RoiBitFlag;
    if (pstJpeTable->uReg39.tReg39.reg_jpe_roi_en)
    {
        pstJpeTable->uReg39.tReg39.reg_jpe_roi_level_ex = 17;
        pstJpeTable->uReg3a.tReg3a.reg_jpe_roi_level1   = 33;
        pstJpeTable->uReg3a.tReg3a.reg_jpe_roi_level2   = 17;
        pstJpeTable->uReg3a.tReg3a.reg_jpe_roi_level3   = 9;
        pstJpeTable->uReg3c.nReg3c                      = pstEncTask->stJpeRoiBuf.uMiuAddr >> 4;
        pstJpeTable->uReg3d.nReg3d                      = pstEncTask->stJpeRoiBuf.uMiuAddr >> 20;
    }
    else
    {
        pstJpeTable->uReg3c.nReg3c = 0;
        pstJpeTable->uReg3d.nReg3d = 0;
    }

    if (pstParams->stJpeIfbcParams.u8Enable)
    {
        pstJpeTable->uReg35.tReg35.reg_jpe_ifbc_en            = 1;
        pstJpeTable->uReg35.tReg35.reg_jpe_mcu_smooth_win     = pstParams->stJpeIfbcParams.u8McuSmoothWin;
        pstJpeTable->uReg35.tReg35.reg_jpe_mcu_size_thr       = pstParams->stJpeIfbcParams.u8BitsPerMcuThr;
        pstJpeTable->uReg36.tReg36.reg_jpe_acfz_end_lpos      = pstParams->stJpeIfbcParams.u8AcForceZeroEndPosL;
        pstJpeTable->uReg36.tReg36.reg_jpe_adj_step_inc       = pstParams->stJpeIfbcParams.u8AdjustSetupInc;
        pstJpeTable->uReg36.tReg36.reg_jpe_acfz_end_cpos      = pstParams->stJpeIfbcParams.u8AcForceZeroEndPosC;
        pstJpeTable->uReg36.tReg36.reg_jpe_adj_step_dec       = pstParams->stJpeIfbcParams.u8AdjustSetupDec;
        pstJpeTable->uReg37.tReg37.reg_jpe_start_mcu_pos_low  = pstParams->stJpeIfbcParams.u32StartMcuPos;
        pstJpeTable->uReg38.tReg38.reg_jpe_start_mcu_pos_high = pstParams->stJpeIfbcParams.u32StartMcuPos >> 16;
        pstJpeTable->uReg38.tReg38.reg_jpe_target_per_mcu     = pstParams->stJpeIfbcParams.u16TargetBitsPerMcu;
    }
    else
    {
        pstJpeTable->uReg35.tReg35.reg_jpe_ifbc_en = 0;
    }

    pstJpeTable->uReg48.tReg48.reg_sw_ctx_id    = pstEncTask->s32CtxId;
    pstJpeTable->uReg48.tReg48.reg_sw_task_idx  = pstEncTask->u32TaskIdx;
    pstJpeTable->uReg4a.tReg4a.reg_sw_frame_num = pstEncTask->u64FrmNum;
    if (pstEncTask->u8OneEsRingEnable)
    {
        pstJpeTable->uReg5a.tReg5a.reg_bsp_output_ring_en   = 1;
        pstJpeTable->uReg5a.tReg5a.reg_entry_table_imi_en   = 0;
        pstJpeTable->uReg5a.tReg5a.reg_buffer_ful_threshold = 2;
        pstJpeTable->uReg5b.nReg5b                          = pstJpeRegParams->u64OneEsRingEntryMiuAddr >> 4;
        pstJpeTable->uReg5c.nReg5c                          = pstJpeRegParams->u64OneEsRingEntryMiuAddr >> 20;
        pstJpeTable->uReg5d.nReg5d                          = pstJpeRegParams->u32MagicNum;
        pstJpeTable->uReg5e.nReg5e                          = pstJpeRegParams->u32MagicNum >> 16;
        if (pstEncTask->u32HeaderLen >= 16)
        {
            pstJpeTable->uReg1c.tReg1c.reg_header_copy_enable = 1;
            pstJpeTable->uReg1c.tReg1c.reg_header_size        = (pstEncTask->u32HeaderLen >> 4) - 1;
            pstJpeTable->uReg1d.nReg1d                        = pstEncTask->stJpeHeaderBuffer.uMiuAddr >> 4;
            pstJpeTable->uReg1e.nReg1e                        = pstEncTask->stJpeHeaderBuffer.uMiuAddr >> 20;
        }
        else
        {
            pstJpeTable->uReg1c.tReg1c.reg_header_copy_enable = 0;
        }
        pstJpeTable->uReg49.nReg49 = 0;
        if (pstEncTask->u32FrmSizeThr)
        {
            pstJpeTable->uReg26.nReg26 = pstEncTask->u32FrmSizeThr >> 5;
            pstJpeTable->uReg27.nReg27 = (pstEncTask->u32FrmSizeThr >> 21) | 0x8000;
        }
    }
    else
    {
        pstJpeTable->uReg1c.tReg1c.reg_header_copy_enable = 0;
        pstJpeTable->uReg5a.tReg5a.reg_bsp_output_ring_en = 0;
        pstJpeTable->uReg49.tReg49.reg_sw_jpe_header_used = 0;
        pstJpeTable->uReg49.tReg49.reg_sw_jpe_header_size = pstEncTask->u32HeaderLen;
    }
    pstJpeTable->uReg45.tReg45.reg_jpe_frm_cyc_en = pstJpeRegParams->u8JpeHwCycleEnable == 1 ? 1 : 0;

    pstJpeTable->uReg00.tReg00.reg_opr_jpeg_enc_en  = 1;
    pstJpeTable->uReg00.tReg00.reg_jpe_g_soft_rstz  = 1;
    pstJpeTable->uReg00.tReg00.reg_jpe2gop_mode_sel = 0;
    if (JPE_IS_NV_FMT(eFmt))
    {
        pstJpeTable->uReg00.tReg00.reg_jpe_g_enc_format = 0;
        pstJpeTable->uReg00.tReg00.reg_opr_jpeg420_enc  = 1;
        pstJpeTable->uReg00.tReg00.reg_jpe_g_c_swap     = eFmt == E_JPE_RAW_N_V12 ? 0 : 1;
    }
    else
    {
        pstJpeTable->uReg00.tReg00.reg_jpe_g_enc_format = 1;
        pstJpeTable->uReg00.tReg00.reg_opr_jpeg420_enc  = 0;
        pstJpeTable->uReg00.tReg00.reg_jpe_g_c_swap     = eFmt == E_JPE_RAW_YUYV ? 0 : 1;
    }
    return 0;
}

void HAL_JPE_OPS_DumpReg(HAL_JPE_OPS_DumpRegister_t *pstDumpReg) {}

u64 HAL_JPE_OPS_GetDumpRegValue(HAL_JPE_OPS_DumpRegister_t *pstDumpReg, E_DUMP_REG_COMMAND cmd)
{
    u64 u64Value = 0;

    if (pstDumpReg == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("dump reg addr or ret value is NULL");
        return 0;
    }
    switch (cmd)
    {
        case E_DUMP_REG_COMMAND_IRQ_TYPE:
            u64Value = pstDumpReg->u32DumpReg1.stReg.u32JpeRegIrqType;
            break;
        case E_DUMP_REG_COMMAND_TOTALSIZE:
            u64Value = pstDumpReg->u32DumpReg2.stReg.u32FrameTotalSize;
            break;
        case E_DUMP_REG_COMMAND_OUTPUT_START_ADDR:
            u64Value = pstDumpReg->u32DumpReg1.stReg.u32OutBufStartAddr;
            break;
        case E_DUMP_REG_COMMAND_OUTPUT_END_ADDR:
            u64Value = pstDumpReg->u32DumpReg1.stReg.u32OutBufEndAddr;
            break;
        default:
            HAL_VCODEC_COMMON_VenLogE("Jpe ops GetDumpRegValue error type:%d!!!\n", cmd);
            break;
    }
    return u64Value;
}
