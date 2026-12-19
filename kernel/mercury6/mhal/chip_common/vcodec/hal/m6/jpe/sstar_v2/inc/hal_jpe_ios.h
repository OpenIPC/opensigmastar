#ifndef _CHIP_COMMON_VCODEC_HAL_M6_JPE_SSTAR_V2_INC_HAL_JPE_IOS_H_
#define _CHIP_COMMON_VCODEC_HAL_M6_JPE_SSTAR_V2_INC_HAL_JPE_IOS_H_

#include "../../../common/inc/mhve_def.h"
#include "cam_os_wrapper.h"
#include "hal_jpe_defs.h"
#include "int-ll64.h"

typedef enum
{
    JPE_HAL_IRQ_FRAME_DONE = 1,
    JPE_HAL_IRQ_BSPOBUF0_FULL = 2,
    JPE_HAL_IRQ_IMGBUF_FULL = 4,
    JPE_HAL_IRQ_BSPOBUF1_FULL = 8,
    JPE_HAL_IRQ_FS_FAIL = 32,
    JPE_HAL_IRQ_LESS_ROW_DONE = 128,
    JPE_HAL_IRQ_IMI_OVERFLOW = 256,
    JPE_HAL_IRQ_BSPOBUF_RST0 = 512,
    JPE_HAL_IRQ_BSPOBUF_RST1 = 1024,
    JPE_HAL_IRQ_TXIP_TIMEOUT = 268435456,
    JPE_HAL_IRQ_VS = 536870912,
    JPE_HAL_IRQ_NET_TRIGGER = 1073741824,
    JPE_HAL_IRQ_VIU_ROW_DONE = 0x80000000,
    JPE_HAL_IRQ_ALL = 0xF00007AF,
} JpeHalIrqEvent_e;

typedef struct JpeReg_t JpeReg_t;

typedef struct
{
    void *base;
    JpeReg_t *regs;
    union
    {
        struct
        {
            u16 reg_jpe_g_frame_start_sw : 1;
            u16 reg_jpe_g_soft_rstz : 1;
            u16 reg_jpe_g_enc_mode : 1;
            u16 reg_jpe_g_enc_format : 1;
            u16 reg_jpe_g_frame_idx : 4;
            u16 reg_jpe_g_qscale : 5;
            u16 reg_jpe_g_mreq : 1;
            u16 reg_jpe_g_dct_only_en : 1;
            u16 reg_jpe_g_mode : 1;
        } tReg00;
        u16 nReg00;
    } uReg00;
    union
    {
        struct
        {
            u16 reg_jpe_g_pic_width : 14;
        } tReg01;
        u16 nReg01;
    } uReg01;
    union
    {
        struct
        {
            u16 reg_jpe_g_pic_height : 14;
        } tReg02;
        u16 nReg02;
    } uReg02;
    union
    {
        struct
        {
            u16 reg_jpe_g_dct_turbo_en : 1;
            u16 nReg0003Dummy : 5;
            u16 reg_jpe_g_tbc_mode : 1;
        } tReg03;
        u16 nReg03;
    } uReg03;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_y_adr0_low : 16;
        } tReg06;
        u16 nReg06;
    } uReg06;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_y_adr0_high : 8;
        } tReg07;
        u16 nReg07;
    } uReg07;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_y_adr1_low : 16;
        } tReg08;
        u16 nReg08;
    } uReg08;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_y_adr1_high : 8;
        } tReg09;
        u16 nReg09;
    } uReg09;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_c_adr0_low : 16;
        } tReg0a;
        u16 nReg0a;
    } uReg0a;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_c_adr0_high : 8;
        } tReg0b;
        u16 nReg0b;
    } uReg0b;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_c_adr1_low : 16;
        } tReg0c;
        u16 nReg0c;
    } uReg0c;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_c_adr1_high : 8;
        } tReg0d;
        u16 nReg0d;
    } uReg0d;
    union
    {
        struct
        {
            u16 nReg000fDummy : 8;
            u16 reg_jpe_g_fsvs_wptr : 8;
        } tReg0f;
        u16 nReg0f;
    } uReg0f;
    union
    {
        struct
        {
            u16 reg_jpe_g_row_down_cnt : 8;
        } tReg10;
        u16 nReg10;
    } uReg10;
    union
    {
        struct
        {
            u16 reg_jpe_s_yuvldr_imi_en_new : 1;
            u16 reg_jpe_s_yuvldr_emi_ring_en : 1;
        } tReg11;
        u16 nReg11;
    } uReg11;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_y_st_adr_low : 16;
        } tReg12;
        u16 nReg12;
    } uReg12;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_y_st_adr_high : 8;
            u16 reg13_dummy : 8;
        } tReg13;
        u16 nReg13;
    } uReg13;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_c_st_adr_low : 16;
        } tReg14;
        u16 nReg14;
    } uReg14;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_c_st_adr_high : 8;
            u16 reg15_dummy : 8;
        } tReg15;
        u16 nReg15;
    } uReg15;
    union
    {
        struct
        {
            u16 reg_jpe_g_clk_en : 5;
            u16 reg_jpe_g_sram_gate_en : 1;
            u16 reg_jpe_g_soft_hsk_rstz : 1;
            u16 reg16_dummy0 : 1;
            u16 reg_jpe_dynamic_jclk_ctrl_en : 1;
            u16 reg_jpe_dynamic_mclk_ctrl_en : 1;
            u16 reg16_dummy1 : 6;
        } tReg16;
        u16 nReg16;
    } uReg16;
    union
    {
        struct
        {
            u16 nReg1802Dummy : 2;
            u16 reg_jpe_g_jpe_buffer_mode : 1;
            u16 reg_jpe_s_auto_rst_wait_cnt : 6;
            u16 reg_jpe_g_jpe_fsvs_mode : 2;
            u16 nReg1804Dummy : 4;
            u16 reg_jpe_g_viu_soft_rstz : 1;
        } tReg18;
        u16 nReg18;
    } uReg18;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_start_mb_num : 11;
            u16 reg19_dummy : 5;
        } tReg19;
        u16 nReg19;
    } uReg19;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_total_mb_num : 11;
            u16 reg1a_dummy : 5;
        } tReg1a;
        u16 nReg1a;
    } uReg1a;
    union
    {
        struct
        {
            u16 reg_jpe_g_irq_mask : 11;
        } tReg1c;
        u16 nReg1c;
    } uReg1c;
    union
    {
        struct
        {
            u16 reg_jpe_g_irq_clr : 11;
            u16 reg_jpe_g_swrst_safe : 1;
            u16 reg_jpe_g_last_done_z : 1;
        } tReg1d;
        u16 nReg1d;
    } uReg1d;
    union
    {
        struct
        {
            u16 reg_jpe_g_irq_cpu : 11;
        } tReg1e;
        u16 nReg1e;
    } uReg1e;
    union
    {
        struct
        {
            u16 reg_jpe_g_irq_ip : 11;
        } tReg1f;
        u16 nReg1f;
    } uReg1f;
    union
    {
        struct
        {
            u16 reg_jpe_g_irq_force : 11;
        } tReg20;
        u16 nReg20;
    } uReg20;
    union
    {
        struct
        {
            u16 reg_jpe_g_sram_sd_en : 3;
        } tReg21;
        u16 nReg21;
    } uReg21;
    union
    {
        struct
        {
            u16 reg_jpe_g_cmq_irq_mask : 11;
        } tReg22;
        u16 nReg22;
    } uReg22;
    union
    {
        struct
        {
            u16 reg_jpe_g_cmq_irq_clr : 11;
        } tReg23;
        u16 nReg23;
    } uReg23;
    union
    {
        struct
        {
            u16 reg_jpe_g_cmq_irq_cpu : 11;
        } tReg24;
        u16 nReg24;
    } uReg24;
    union
    {
        struct
        {
            u16 reg_jpe_g_cmq_irq_ip : 11;
        } tReg25;
        u16 nReg25;
    } uReg25;
    union
    {
        struct
        {
            u16 reg_jpe_g_cmq_irq_force : 11;
        } tReg26;
        u16 nReg26;
    } uReg26;
    union
    {
        struct
        {
            u16 reg_ro_bspobuf2mi_adr_low : 16;
        } tReg2a;
        u16 nReg2a;
    } uReg2a;
    union
    {
        struct
        {
            u16 reg_ro_bspobuf2mi_adr_high : 11;
        } tReg2b;
        u16 nReg2b;
    } uReg2b;
    union
    {
        struct
        {
            u16 reg_jpe_s_quan_idx_last : 6;
            u16 reg_jpe_s_quan_idx_swlast : 1;
        } tReg2c;
        u16 nReg2c;
    } uReg2c;
    union
    {
        struct
        {
            u16 reg_jpe_s_txip_mbx : 10;
            u16 reg_jpe_s_txip_sng_mb : 1;
            u16 reg_jpe_s_txip_sng_set : 1;
            u16 reg_jpe_s_txip_dbf_full_halt_en : 1;
        } tReg2d;
        u16 nReg2d;
    } uReg2d;
    union
    {
        struct
        {
            u16 reg_jpe_s_txip_mby : 10;
        } tReg2e;
        u16 nReg2e;
    } uReg2e;
    union
    {
        struct
        {
            u16 reg_dummy0 : 11;
            u16 reg_jpe_s_txip_timeout_en : 1;
            u16 reg_jpe_s_txip_wait_mode : 1;
        } tReg32;
        u16 nReg32;
    } uReg32;
    union
    {
        struct
        {
            u16 reg_jpe_s_txip_idle_cnt : 16;
        } tReg33;
        u16 nReg33;
    } uReg33;
    union
    {
        struct
        {
            u16 reg_jpe_s_txip_timeout : 16;
        } tReg34;
        u16 nReg34;
    } uReg34;
    union
    {
        struct
        {
            u16 reg_jpe_s_ecdb_mbx : 9;
        } tReg35;
        u16 nReg35;
    } uReg35;
    union
    {
        struct
        {
            u16 reg_jpe_s_ecdb_mby : 9;
        } tReg36;
        u16 nReg36;
    } uReg36;
    union
    {
        struct
        {
            u16 reg_jpe_s_rst_en : 1;
            u16 reg_jpe_s_rst_mcu_cnt_low : 15;
        } tReg37;
        u16 nReg37;
    } uReg37;
    union
    {
        struct
        {
            u16 reg_jpe_s_rst_mcu_cnt_high : 11;
            u16 reg_jpe_s_rst_irq_en : 1;
        } tReg38;
        u16 nReg38;
    } uReg38;
    union
    {
        struct
        {
            u16 reg_jpe_s_rst_byte_ptr0_low : 16;
        } tReg39;
        u16 nReg39;
    } uReg39;
    union
    {
        struct
        {
            u16 reg_jpe_s_rst_byte_ptr0_high : 15;
        } tReg3a;
        u16 nReg3a;
    } uReg3a;
    union
    {
        struct
        {
            u16 reg_jpe_s_obuf_set_adr : 1;
            u16 reg_jpe_s_bsp_fdc_offset : 5;
            u16 reg_jpe_s_obuffull_irq_at_frame_end : 1;
            u16 reg_jpe_s_obuf_toggle_obuf0_status : 1;
            u16 reg_jpe_s_obuf_toggle_obuf1_status : 1;
            u16 reg_jpe_s_obuf_hw_en : 1;
            u16 reg_jpe_s_obuf_update_adr : 1;
            u16 reg_jpe_s_obuf_adr_rchk_sel : 2;
            u16 reg_jpe_s_obuf_adr_rchk_en : 1;
        } tReg3b;
        u16 nReg3b;
    } uReg3b;
    union
    {
        struct
        {
            u16 reg_jpe_s_obuf_adr_low : 16;
        } tReg3c;
        u16 nReg3c;
    } uReg3c;
    union
    {
        struct
        {
            u16 reg_jpe_s_obuf_adr_high : 13;
            u16 reg_dummy0 : 1;
            u16 reg_jpe_s_obuf_id : 2;
        } tReg3d;
        u16 nReg3d;
    } uReg3d;
    union
    {
        struct
        {
            u16 reg_jpe_s_obuf_write_id_adr : 1;
        } tReg3e;
        u16 nReg3e;
    } uReg3e;
    union
    {
        struct
        {
            u16 reg_jpe_s_bsp_byte_idx : 2;
            u16 reg_jpe_s_obuf_idx : 2;
            u16 reg_jpe_s_obuf_sw_idx : 2;
            u16 reg_jpe_s_obuf_adr_status : 6;
        } tReg42;
        u16 nReg42;
    } uReg42;
    union
    {
        struct
        {
            u16 reg_jpe_s_bspobuf_wptr_low : 16;
        } tReg44;
        u16 nReg44;
    } uReg44;
    union
    {
        struct
        {
            u16 reg_jpe_s_bspobuf_wptr_high : 13;
        } tReg45;
        u16 nReg45;
    } uReg45;
    union
    {
        struct
        {
            u16 reg_jpe_s_bspobuf_wptr_low : 16;
        } tReg46;
        u16 nReg46;
    } uReg46;
    union
    {
        struct
        {
            u16 reg_jpe_s_bspobuf_wptr_high : 15;
        } tReg47;
        u16 nReg47;
    } uReg47;
    union
    {
        struct
        {
            u16 nReg0048Dummy : 12;
            u16 reg_jpe_s_tbc_en : 1;
        } tReg48;
        u16 nReg48;
    } uReg48;
    union
    {
        struct
        {
            u16 reg_jpe_s_tbc_rw : 1;
            u16 reg_jpe_s_tbc_done_clr : 1;
            u16 reg_jpe_s_tbc_done : 1;
            u16 nReg0049Dummy : 5;
            u16 reg_jpe_s_tbc_adr : 8;
        } tReg49;
        u16 nReg49;
    } uReg49;
    union
    {
        struct
        {
            u16 reg_jpe_s_tbc_wdata : 8;
        } tReg4a;
        u16 nReg4a;
    } uReg4a;
    union
    {
        struct
        {
            u16 reg_jpe_s_tbc_rdata : 8;
        } tReg4b;
        u16 nReg4b;
    } uReg4b;
    union
    {
        struct
        {
            u16 reg_dump_reg_sadr_low : 16;
        } tReg52;
        u16 nReg52;
    } uReg52;
    union
    {
        struct
        {
            u16 reg_dump_reg_sadr_high : 11;
            u16 reg53_dummy : 3;
            u16 reg_dump_reg_destination : 1;
            u16 reg_dump_reg_en : 1;
        } tReg53;
        u16 nReg53;
    } uReg53;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_mr_burst_thd : 5;
            u16 reg_jpe_s_dma_mr_timeout : 3;
            u16 reg_jpe_s_dma_mw_burst_thd : 5;
            u16 reg_jpe_s_dma_mw_timeout : 3;
        } tReg54;
        u16 nReg54;
    } uReg54;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_mw_timeout : 7;
            u16 reg_jpe_s_dma_mrpriority_type : 1;
            u16 reg_jpe_s_dma_mwpriority_thd : 7;
            u16 reg_jpe_s_dma_mwpriority_type : 1;
        } tReg55;
        u16 nReg55;
    } uReg55;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_mrpriority_sw : 2;
            u16 reg5600_dummy : 1;
            u16 reg_jpe_s_dma_mr_nwait_mw : 1;
            u16 reg_jpe_s_dma_mwpriority_sw : 2;
            u16 reg5601_dummy : 1;
            u16 reg_jpe_s_dma_mw_nwait_mr : 1;
            u16 reg_jpe_s_dma_mr_pending : 4;
            u16 reg_jpe_s_dma_32b_ad_nswap : 1;
            u16 reg_jpe_s_dma_miu_wmode : 1;
        } tReg56;
        u16 nReg56;
    } uReg56;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_mrlast_thd : 5;
            u16 reg_jpe_s_dma_mwlast_thd : 5;
            u16 nReg0057Dummy : 2;
            u16 reg_jpe_s_dma_burst_split : 4;
        } tReg57;
        u16 nReg57;
    } uReg57;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_ubound_0_low : 16;
        } tReg58;
        u16 nReg58;
    } uReg58;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_ubound_0_high : 11;
        } tReg59;
        u16 nReg59;
    } uReg59;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_lbound_0_low : 16;
        } tReg5a;
        u16 nReg5a;
    } uReg5a;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_lbound_0_high : 11;
            u16 nReg5bDummy : 3;
            u16 reg_jpe_s_dma_miu_off : 1;
            u16 reg_jpe_s_dma_miu_bound_err : 1;
        } tReg5b;
        u16 nReg5b;
    } uReg5b;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_mr_rdff_prior_thd : 4;
            u16 reg_jpe_s_dma_mr_rdff_prior_mask : 4;
            u16 reg_jpe_s_dma_mlast_stall_old : 1;
            u16 reg_jpe_s_dma_rsv_5c : 7;
        } tReg5c;
        u16 nReg5c;
    } uReg5c;
    union
    {
        struct
        {
            u16 reg_jpe_s_dma_mreq_always_active : 1;
            u16 reg_jpe_s_dma_mreq_mode_sel : 1;
            u16 reg_jpe_s_dma_miu_bound_en : 4;
        } tReg5d;
        u16 nReg5d;
    } uReg5d;
    union
    {
        struct
        {
            u16 reg_jpe_g_y_pitch : 8;
            u16 reg_jpe_g_c_pitch : 8;
        } tReg5e;
        u16 nReg5e;
    } uReg5e;
    union
    {
        struct
        {
            u16 reg_jpe_s_yuvldr_rlast_thd : 4;
            u16 reg_jpe_s_yuvldr_mrpriority_sw : 2;
            u16 reg_jpe_s_yuvldr_mrpriority_thd : 7;
            u16 reg_jpe_s_yuvldr_mrpriority_type : 1;
            u16 reg_jpe_s_yuvldr_imi_en : 1;
            u16 reg_jpe_s_yuvldr_c_swap : 1;
        } tReg5f;
        u16 nReg5f;
    } uReg5f;
    union
    {
        struct
        {
            u16 reg_jpe_s_bspobuf_wlast_thd : 4;
            u16 reg_jpe_s_bspobuf_mwpriority_sw : 2;
            u16 reg_jpe_s_bspobuf_mwpriority_thd : 7;
            u16 reg_jpe_s_bspobuf_mwpriority_type : 1;
        } tReg60;
        u16 nReg60;
    } uReg60;
    union
    {
        struct
        {
            u16 reg_jpe_s_yuvldr_imi_bound : 11;
            u16 reg_jpe_s_yuvldr_row_en : 1;
            u16 reg61_dummy : 2;
            u16 nRegJpeSYuvldrHskSel : 2;
        } tReg61;
        u16 nReg61;
    } uReg61;
    union
    {
        struct
        {
            u16 reg_jpe_g_y_pitch_msb : 2;
            u16 nReg0062Dummy : 6;
            u16 reg_jpe_g_c_pitch_msb : 2;
        } tReg62;
        u16 nReg62;
    } uReg62;
    union
    {
        struct
        {
            u16 reg62_dummy0 : 8;
            u16 reg_jpe_padding_right_num : 4;
            u16 reg_jpe_padding_bottom_num : 4;
        } tReg63;
        u16 nReg63;
    } uReg63;
    union
    {
        struct
        {
            u16 reg_jpe_imi_rd_lat_cnt_low : 16;
        } tReg64;
        u16 nReg64;
    } uReg64;
    union
    {
        struct
        {
            u16 reg_jpe_imi_rd_lat_cnt_high : 8;
        } tReg65;
        u16 nReg65;
    } uReg65;
    union
    {
        struct
        {
            u16 reg_jpe_mi_wd_en_cnt_low : 16;
        } tReg66;
        u16 nReg66;
    } uReg66;
    union
    {
        struct
        {
            u16 reg_jpe_mi_wd_en_cnt_high : 8;
        } tReg67;
        u16 nReg67;
    } uReg67;
    union
    {
        struct
        {
            u16 reg_jpe_mi_rd_lat_cnt_low : 16;
        } tReg68;
        u16 nReg68;
    } uReg68;
    union
    {
        struct
        {
            u16 reg_jpe_mi_rd_lat_cnt_high : 8;
        } tReg69;
        u16 nReg69;
    } uReg69;
    union
    {
        struct
        {
            u16 reg_auto_md : 1;
            u16 reg_auto_fst_md : 1;
            u16 reg_auto_1st_fst_tg : 1;
            u16 reg_db_buf_md : 1;
            u16 reg_ring_buf_md : 1;
            u16 reg_imi_emi_sw : 1;
            u16 reg_db_buf_stop : 1;
            u16 reg_db_buf_last : 1;
            u16 reg_auto_rst_cnt : 6;
            u16 reg_auto_db_fdone_idx : 1;
            u16 reg_jpe_tlb : 1;
        } tReg6a;
        u16 nReg6a;
    } uReg6a;
    union
    {
        struct
        {
            u16 reg_auto_addr0_status_low : 16;
        } tReg6b;
        u16 nReg6b;
    } uReg6b;
    union
    {
        struct
        {
            u16 reg_auto_addr0_status_high : 13;
            u16 reg6c_dummy0 : 1;
            u16 reg_auto_addr0_byte_idx : 2;
        } tReg6c;
        u16 nReg6c;
    } uReg6c;
    union
    {
        struct
        {
            u16 reg_auto_addr1_status_low : 16;
        } tReg6d;
        u16 nReg6d;
    } uReg6d;
    union
    {
        struct
        {
            u16 reg_auto_addr1_status_high : 13;
            u16 reg6e_dummy0 : 1;
            u16 reg_auto_addr1_byte_idx : 2;
        } tReg6e;
        u16 nReg6e;
    } uReg6e;
    union
    {
        struct
        {
            u16 reg_jpe_g_pat_gen_init : 16;
        } tReg6f;
        u16 nReg6f;
    } uReg6f;
    union
    {
        struct
        {
            u16 reg_jpe_g_debug_mode : 6;
            u16 reg_jpe_g_debug_trig_cycle : 10;
        } tReg70;
        u16 nReg70;
    } uReg70;
    union
    {
        struct
        {
            u16 reg_jpe_g_debug_trig_mbx : 11;
        } tReg71;
        u16 nReg71;
    } uReg71;
    union
    {
        struct
        {
            u16 reg_jpe_g_debug_trig_mby : 11;
        } tReg72;
        u16 nReg72;
    } uReg72;
    union
    {
        struct
        {
            u16 reg_jpe_g_debug_trig : 1;
            u16 reg_jpe_g_debug_trig_mode : 2;
            u16 reg_jpe_g_debug_en : 1;
            u16 reg_jpe_g_crc_mode : 4;
            u16 reg_jpe_g_debug_tcycle_chk_en : 1;
            u16 reg_jpe_g_debug_tcycle_chk_sel : 1;
            u16 reg_jpe_g_row_down_irq_en : 1;
            u16 reg_jpe_g_vs_irq_en : 1;
        } tReg73;
        u16 nReg73;
    } uReg73;
    union
    {
        struct
        {
            u16 reg_jpe_g_debug_state0 : 16;
        } tReg74;
        u16 nReg74;
    } uReg74;
    union
    {
        struct
        {
            u16 reg_jpe_g_sw_buffer_mode : 1;
            u16 reg_jpe_g_sw_row_done : 1;
            u16 reg_jpe_g_sw_vs : 1;
            u16 reg_jpe_g_pat_gen_en : 1;
        } tReg75;
        u16 nReg75;
    } uReg75;
    union
    {
        struct
        {
            u16 reg_jpe_g_crc_result_0 : 16;
        } tReg76;
        u16 nReg76;
    } uReg76;
    union
    {
        struct
        {
            u16 reg_jpe_g_crc_result_1 : 16;
        } tReg77;
        u16 nReg77;
    } uReg77;
    union
    {
        struct
        {
            u16 reg_jpe_g_crc_result_2 : 16;
        } tReg78;
        u16 nReg78;
    } uReg78;
    union
    {
        struct
        {
            u16 reg_jpe_g_crc_result_3 : 16;
        } tReg79;
        u16 nReg79;
    } uReg79;
    union
    {
        struct
        {
            u16 reg_jpe_g_pat_E320gen_en : 16;
        } tReg7a;
        u16 nReg7a;
    } uReg7a;
    union
    {
        struct
        {
            u16 reg_jpe_g_debug_out_low : 16;
        } tReg7b;
        u16 nReg7b;
    } uReg7b;
    union
    {
        struct
        {
            u16 reg_jpe_g_debug_out_high : 5;
            u16 reg_jpe_miu_sel : 2;
        } tReg7c;
        u16 nReg7c;
    } uReg7c;
    union
    {
        struct
        {
            u16 reg_jpe_frm_cyc_cnt_low : 16;
        } tReg7d;
        u16 nReg7d;
    } uReg7d;
    union
    {
        struct
        {
            u16 reg_jpe_frm_cyc_cnt_high : 16;
        } tReg7e;
        u16 nReg7e;
    } uReg7e;
    union
    {
        struct
        {
            u16 reg_jpe_sf_enc_num : 8;
            u16 reg_jpe_sf_coding_flag : 1;
            u16 reg7f_dummy : 7;
        } tReg7f;
        u16 nReg7f;
    } uReg7f;
} JpeTable_t;

struct JpeIosInfo_t
{
    uint8 bDevEncoding;
    uint8 bCtxEncoding;
    uint32 uMbPosX;
    uint32 uMbPosY;
};

typedef struct JpeIosInfo_t JpeIosInfo_t;

struct JpeRegIndex_t
{
    int i_id;
    void *base;
    int size;
};

typedef struct JpeRegIndex_t JpeRegIndex_t;

typedef struct
{
    uchar *pVirAddr;
    uint32 uMiuAddr;
    uint32 uBufSize;
} JpeBuffer_t;

typedef struct
{
    uint32 uTotalMb;
    uint32 uStartMb;
    uint32 uStartYMiuAddr;
    uint32 uStartCMiuAddr;
} JpeRingBuffer_t;

typedef struct
{
    input_mode_e eInBufMode;
    uint32 uMiuIdx;
    uint32 uPitchWidth;
    JpeBuffer_t tInBufY;
    JpeBuffer_t tInBufC;
    uint32 uFrameIdx;
    uint16 uRingBufStartline;
    uint16 uRingBufHeight;
    JpeBuffer_t tCurInBufY;
    JpeBuffer_t tCurInBufC;
    JpeRingBuffer_t tRingBufInfo;
    uint8 bDynamicImiEnable;
} JpeInBufCfg_t;

typedef struct
{
    JpeBuffer_t tOutBuf;
    JpeBuffer_t tCurOutBuf;
} JpeOutBufCfg_t;

typedef struct
{
    JpeBuffer_t tBuffer;
    uint8 bUsed;
} JpeDumpRegBuf_t;

typedef struct
{
    JpeBuffer_t tBuffer;
} JpeInputStaticBuf_t;

typedef struct
{
    struct JpeQueueListHead_t node;
    uint8 bUsed;
    uint8 bCmdqEnable;
    uint8 bDroped;
    uint32 uCtxId;
    JpeInBufCfg_t tInBufCfg;
    JpeOutBufCfg_t tOutBufCfg;
    JpeDumpRegBuf_t *pDumpReg;
    JpeInputStaticBuf_t *pInputStaticBuf;
    u32 uTotalEncodeSize;
    u32 uHeaderLen;
    u8 uCurEncodeNum;
    int (*pJpeFlushFunc)(void *, unsigned int);
} JpeEncQ_t;

typedef struct
{
    uint32 uOutputSize;
    uint32 uHeaderLen;
} JpeBitstreamInfo_t;

typedef struct
{
    JpeInBufCfg_t tInBufCfg;
    JpeOutBufCfg_t tOutBufCfg;
    uint32 uOutputSize;
    uint32 uHeaderLen;
    codec_status_e eJpeDevStatus;
    uint32 u32CtxId;
} JpeIrqInfo_t;

struct JpeIosCB_t
{
    int (*release)(void *);
    int (*setBank)(void *, JpeRegIndex_t *);
    int (*encFire)(void *, void *);
    int (*isrFunc)(void *, void *);
    int (*irqMask)(void *, int);
    int (*addOutBuff)(void *, uint32, uint32);
    int (*encCancel)(void *);
    int (*encDone)(void *, uint32, JpeBitstreamInfo_t *);
    codec_status_e (*checkStatus)(void *, uint32, JpeIosInfo_t *);
};

typedef struct JpeIosCB_t JpeIosCB_t;

struct JpeReg_t
{
    JpeEncQ_t *pEncQ;
    uint8 bCmdqEnable;
    uint64 *pCmdqBuf;
    uint32 uCmdqCount;
    uint32 uCmdqMutiCount;
    void *pYQTable;
    void *pCQTable;
    JpeTable_t tJpeTable;
};

typedef struct
{
    JpeIosCB_t pJpeIosCB;
    u32 uBaseAddr;
    JpeIrqInfo_t tIrqInfo;
    CamOsSpinlock_t tQueueSpinLock;
    u8 uEncodeNum;
    uint8 bCmdqEnable;
    uint8 bDumpRegEnable;
    struct JpeQueueListHead_t tEncodingQueue;
    struct JpeQueueListHead_t tEncDoneQueue;
    JpeTable_t tJpeTable;
} JpeIos_t;

typedef struct
{
    u32 u32JpeBufYAddr;
    union
    {
        struct
        {
            u32 reg_jpe_g_irq_cpu : 9;
            u32 dummy0 : 7;
            u32 u32obuf_adr_rchk_en : 1;
            u32 dummy1 : 3;
            u32 u32obuf_adr_rchk_sel : 2;
            u32 dummy2 : 2;
            u32 u32BspByteIdx : 2;
            u32 dummy3 : 6;
        } stReg;
        u32 u32Reg;
    } u32DumpReg;
    u32 u32DmaStartAddr;
    u32 u32BspOutBufWptr;
} JpeDumpReg_t;

JpeIosCB_t *JpeIosAcquire(char *tags);

#endif
