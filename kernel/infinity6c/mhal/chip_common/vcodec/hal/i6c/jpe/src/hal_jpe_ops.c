#include "cam_os_wrapper.h"
#include "../../../common/inc/mhve_def.h"
#include "../inc/hal_jpe_defs.h"
#include "../inc/hal_jpe_ops.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_OPS;

void _HalJpeOpsDumpReg(ST_JpeDumpRegister *pstDumpReg);

s32 HalJpeOpsParseToRegTable(ST_JpeEncTask *pstEncTask, ST_JpeEncParams *pstParams, ST_JpeRegParams *pstJpeRegParams)
{
    ST_JpeRegTable * pstJpeTable  = &pstJpeRegParams->stJpeTable;
    E_JPE_RAW_FORMAT eFmt         = pstParams->stJpeResolutionParams.eRawFormat;
    u64              u64OutputAddr = pstEncTask->stOutputBuffer.uMiuAddr;
    u64              u64InYAddr    = pstEncTask->stInputInfo.stInBufY.uMiuAddr;
    u64              u64InCAddr    = pstEncTask->stInputInfo.stInBufC.uMiuAddr;
    u32              u32MBUnit     = 8;
    u32              u32TotalMb    = 0;
    u32              u32StartMb    = 0;

    pstJpeTable->uReg20.tReg20.reg_jpe_g_irq_mask        = 0;
    pstJpeTable->uReg0f.tReg0f.reg_ring_overflow_stop_en = 1;
    pstJpeTable->uReg0f.tReg0f.reg_timeout_stop_en       = 1;
    pstJpeTable->uReg0f.tReg0f.reg_irq_pause_enc_en      = 1;
    pstJpeTable->uReg28.tReg28.reg_jpe_g_cmq_irq_mask    = 0x3E;

    pstJpeTable->uReg01.nReg01                   = (pstParams->stJpeResolutionParams.u32CropW + 15) & ~15;
    pstJpeTable->uReg02.nReg02                   = (pstParams->stJpeResolutionParams.u32CropH + 7) & ~7;
    pstJpeTable->uReg0c.tReg0c.reg_jpe_g_y_pitch = pstEncTask->stInputInfo.u32Pitch >> 4;
    pstJpeTable->uReg0d.tReg0d.reg_jpe_g_c_pitch = pstEncTask->stInputInfo.u32Pitch >> 4;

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

    pstJpeTable->uReg03.tReg03.reg_jpe2sc_hsk_off  = (pstJpeRegParams->u8JpeHandShakeEnable == 1) ? 0 : 1;
    pstJpeTable->uReg03.tReg03.reg_de_bypass_en    = pstEncTask->stInputInfo.u8DeCompressEnable ? 0 : 1;
    pstJpeTable->uReg1a.tReg1a.reg_rst_mcu_cnt_num = pstParams->u32RestartInterval;
    pstJpeTable->uReg1b.tReg1b.reg_rstmarker_irq_en = (pstParams->u32RestartInterval && pstParams->u8RstIrqEnable) ? 1 : 0;

    pstJpeTable->uReg08.nReg08 = u64InYAddr >> 4;
    pstJpeTable->uReg09.nReg09 = u64InYAddr >> 20;
    if (eFmt == JPE_RAW_NV12 || eFmt == JPE_RAW_NV21)
    {
        pstJpeTable->uReg0a.nReg0a = u64InCAddr >> 4;
        pstJpeTable->uReg0b.nReg0b = u64InCAddr >> 20;
    }

    if (pstEncTask->stInputInfo.eInBufMode == VENC_INPUT_NORMAL)
    {
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en  = 0;
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_ring_en = 0;
    }
    else if (pstEncTask->stInputInfo.eInBufMode == VENC_INPUT_RING)
    {
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en  = 0;
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_ring_en = 1;
    }
    else if (pstEncTask->stInputInfo.eInBufMode == VENC_INPUT_IMI)
    {
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en  = 1;
        pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_ring_en = 1;
    }

    if (pstEncTask->stInputInfo.eInBufMode == VENC_INPUT_IMI || pstEncTask->stInputInfo.eInBufMode == VENC_INPUT_RING)
    {
        pstJpeTable->uReg12.nReg12 = u64InYAddr >> 4;
        pstJpeTable->uReg13.nReg13 = u64InYAddr >> 20;
        if (eFmt == JPE_RAW_NV12 || eFmt == JPE_RAW_NV21)
        {
            pstJpeTable->uReg14.nReg14 = u64InCAddr >> 4;
            pstJpeTable->uReg15.nReg15 = u64InCAddr >> 20;
        }

        if (pstEncTask->stInputInfo.eInBufMode == VENC_INPUT_IMI)
        {
            u32StartMb = 0;
            u32TotalMb = 1;
        }
        else if (pstEncTask->stInputInfo.eInBufMode == VENC_INPUT_RING)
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

    pstJpeTable->uReg0e.tReg0e.reg_jpe_padding_right_num =
        ((pstParams->stJpeResolutionParams.u32CropW + 15) & ~15) - pstParams->stJpeResolutionParams.u32CropW;
    pstJpeTable->uReg0e.tReg0e.reg_jpe_padding_bottom_num =
        ((pstParams->stJpeResolutionParams.u32CropH + 7) & ~7) - pstParams->stJpeResolutionParams.u32CropH;

    pstJpeTable->uReg48.tReg48.reg_sw_ctx_id   = pstEncTask->s32CtxId;
    pstJpeTable->uReg48.tReg48.reg_sw_task_idx = pstEncTask->u32TaskIdx;

    if (pstEncTask->u8OneEsRingEnable)
    {
        pstJpeTable->uReg5a.tReg5a.reg_bsp_output_ring_en  = 1;
        pstJpeTable->uReg5a.tReg5a.reg_entry_table_imi_en  = 0;
        pstJpeTable->uReg5a.tReg5a.reg_buffer_ful_threshold = 0;
        pstJpeTable->uReg5b.nReg5b                         = pstJpeRegParams->u64OneEsRingEntryMiuAddr >> 4;
        pstJpeTable->uReg5c.nReg5c                         = pstJpeRegParams->u64OneEsRingEntryMiuAddr >> 20;
        pstJpeTable->uReg5d.nReg5d                         = pstJpeRegParams->u32MagicNum;
        pstJpeTable->uReg5e.nReg5e                         = pstJpeRegParams->u32MagicNum >> 16;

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
    }
    else
    {
        pstJpeTable->uReg5a.tReg5a.reg_bsp_output_ring_en = 0;
        pstJpeTable->uReg49.tReg49.reg_sw_jpe_header_used = 0;
        pstJpeTable->uReg49.tReg49.reg_sw_jpe_header_size = pstEncTask->u32HeaderLen;
    }

    pstJpeTable->uReg45.tReg45.reg_jpe_frm_cyc_en = (pstJpeRegParams->u8JpeHwCycleEnable == 1) ? 1 : 0;

    pstJpeTable->uReg00.tReg00.reg_opr_jpeg_enc_en = 1;
    pstJpeTable->uReg00.tReg00.reg_jpe_g_soft_rstz = 1;
    if (eFmt == JPE_RAW_NV12 || eFmt == JPE_RAW_NV21)
    {
        pstJpeTable->uReg00.tReg00.reg_jpe_g_enc_format = 0;
        pstJpeTable->uReg00.tReg00.reg_jpe_g_c_swap     = (eFmt == JPE_RAW_NV12) ? 0 : 1;
    }
    else
    {
        pstJpeTable->uReg00.tReg00.reg_jpe_g_enc_format = 1;
        pstJpeTable->uReg00.tReg00.reg_jpe_g_c_swap     = (eFmt == JPE_RAW_YUYV) ? 0 : 1;
    }

    return 0;
}

inline void _HalJpeOpsDumpReg(ST_JpeDumpRegister *pstDumpReg) {}

u64 HalJpeOpsGetDumpRegValue(ST_JpeDumpRegister *pstDumpReg, E_DUMP_REG_COMMAND cmd)
{
    u64 u64Value = 0;

    if (!pstDumpReg)
    {
        VEN_ERR("dump reg addr or ret value is NULL");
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
            VEN_ERR("Jpe ops GetDumpRegValue error type:%d!!!\n", cmd);
            break;
    }

    return u64Value;
}
