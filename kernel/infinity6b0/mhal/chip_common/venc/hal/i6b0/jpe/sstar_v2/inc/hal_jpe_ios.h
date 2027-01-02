#ifndef _MHAL_CHIP_COMMON_VENC_HAL_I6B0_JPE_SSTAR_V2_INC_HAL_JPE_IOS_H_
#define _MHAL_CHIP_COMMON_VENC_HAL_I6B0_JPE_SSTAR_V2_INC_HAL_JPE_IOS_H_

#include "../../../common/inc/mhve_def.h"
#include "cam_os_wrapper.h"
#include "hal_jpe_defs.h"
#include <linux/types.h>

typedef enum
{
    JPE_HAL_IRQ_FRAME_DONE = 1,
    JPE_HAL_IRQ_BSPOBUF0_FULL = 2,
    JPE_HAL_IRQ_IMGBUF_FULL = 4,
    JPE_HAL_IRQ_BSPOBUF1_FULL = 8,
    JPE_HAL_IRQ_FS_FAIL = 32,
    JPE_HAL_IRQ_LESS_ROW_DONE = 128,
    JPE_HAL_IRQ_IMI_OVERFLOW = 256,
    JPE_HAL_IRQ_TXIP_TIMEOUT = 268435456,
    JPE_HAL_IRQ_VS = 536870912,
    JPE_HAL_IRQ_NET_TRIGGER = 1073741824,
    JPE_HAL_IRQ_VIU_ROW_DONE = 0x80000000,
    JPE_HAL_IRQ_ALL = 0xf00001af,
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
            short unsigned int reg_jpe_g_frame_start_sw : 1;
            short unsigned int reg_jpe_g_soft_rstz : 1;
            short unsigned int reg_jpe_g_enc_mode : 1;
            short unsigned int reg_jpe_g_enc_format : 1;
            short unsigned int reg_jpe_g_frame_idx : 4;
            short unsigned int reg_jpe_g_qscale : 5;
            short unsigned int reg_jpe_g_mreq : 1;
            short unsigned int reg_jpe_g_dct_only_en : 1;
            short unsigned int reg_jpe_g_mode : 1;
        } tReg00;
        short unsigned int nReg00;
    } uReg00;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_pic_width : 14;
        } tReg01;
        short unsigned int nReg01;
    } uReg01;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_pic_height : 14;
        } tReg02;
        short unsigned int nReg02;
    } uReg02;
    union
    {
        struct
        {
            short unsigned int nReg0003Dummy : 6;
            short unsigned int reg_jpe_g_tbc_mode : 1;
        } tReg03;
        short unsigned int nReg03;
    } uReg03;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_buf_y_adr0_low : 16;
        } tReg06;
        short unsigned int nReg06;
    } uReg06;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_buf_y_adr0_high : 8;
        } tReg07;
        short unsigned int nReg07;
    } uReg07;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_buf_y_adr1_low : 16;
        } tReg08;
        short unsigned int nReg08;
    } uReg08;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_buf_y_adr1_high : 8;
        } tReg09;
        short unsigned int nReg09;
    } uReg09;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_buf_c_adr0_low : 16;
        } tReg0a;
        short unsigned int nReg0a;
    } uReg0a;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_buf_c_adr0_high : 8;
        } tReg0b;
        short unsigned int nReg0b;
    } uReg0b;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_buf_c_adr1_low : 16;
        } tReg0c;
        short unsigned int nReg0c;
    } uReg0c;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_buf_c_adr1_high : 8;
        } tReg0d;
        short unsigned int nReg0d;
    } uReg0d;
    union
    {
        struct
        {
            short unsigned int nReg000fDummy : 8;
            short unsigned int reg_jpe_g_fsvs_wptr : 8;
        } tReg0f;
        short unsigned int nReg0f;
    } uReg0f;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_row_down_cnt : 8;
        } tReg10;
        short unsigned int nReg10;
    } uReg10;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_clk_en : 5;
            short unsigned int reg_jpe_g_sram_gate_en : 1;
        } tReg16;
        short unsigned int nReg16;
    } uReg16;
    union
    {
        struct
        {
            short unsigned int nReg1802Dummy : 2;
            short unsigned int reg_jpe_g_jpe_buffer_mode : 1;
            short unsigned int reg_jpe_s_auto_rst_wait_cnt : 6;
            short unsigned int reg_jpe_g_jpe_fsvs_mode : 2;
            short unsigned int nReg1804Dummy : 4;
            short unsigned int reg_jpe_g_viu_soft_rstz : 1;
        } tReg18;
        short unsigned int nReg18;
    } uReg18;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_irq_mask : 9;
        } tReg1c;
        short unsigned int nReg1c;
    } uReg1c;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_irq_clr : 9;
            short unsigned int reg_jpe_g_swrst_safe : 1;
            short unsigned int reg_jpe_g_last_done_z : 1;
        } tReg1d;
        short unsigned int nReg1d;
    } uReg1d;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_irq_cpu : 9;
        } tReg1e;
        short unsigned int nReg1e;
    } uReg1e;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_irq_ip : 9;
        } tReg1f;
        short unsigned int nReg1f;
    } uReg1f;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_irq_force : 9;
        } tReg20;
        short unsigned int nReg20;
    } uReg20;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_sram_sd_en : 3;
        } tReg21;
        short unsigned int nReg21;
    } uReg21;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_cmq_irq_mask : 9;
        } tReg22;
        short unsigned int nReg22;
    } uReg22;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_cmq_irq_clr : 9;
        } tReg23;
        short unsigned int nReg23;
    } uReg23;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_cmq_irq_cpu : 9;
        } tReg24;
        short unsigned int nReg24;
    } uReg24;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_cmq_irq_ip : 9;
        } tReg25;
        short unsigned int nReg25;
    } uReg25;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_cmq_irq_force : 9;
        } tReg26;
        short unsigned int nReg26;
    } uReg26;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_quan_idx_last : 6;
            short unsigned int reg_jpe_s_quan_idx_swlast : 1;
        } tReg2c;
        short unsigned int nReg2c;
    } uReg2c;
    union
    {
        struct
        {
            short unsigned int reg_dummy0 : 11;
            short unsigned int reg_jpe_s_txip_timeout_en : 1;
            short unsigned int reg_jpe_s_txip_wait_mode : 1;
        } tReg32;
        short unsigned int nReg32;
    } uReg32;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_txip_idle_cnt : 16;
        } tReg33;
        short unsigned int nReg33;
    } uReg33;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_txip_timeout : 16;
        } tReg34;
        short unsigned int nReg34;
    } uReg34;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_ecdb_mbx : 9;
        } tReg35;
        short unsigned int nReg35;
    } uReg35;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_ecdb_mby : 9;
        } tReg36;
        short unsigned int nReg36;
    } uReg36;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_rst_en : 1;
            short unsigned int reg_jpe_s_rst_mcu_cnt_low : 15;
        } tReg37;
        short unsigned int nReg37;
    } uReg37;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_rst_mcu_cnt_high : 11;
        } tReg38;
        short unsigned int nReg38;
    } uReg38;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_obuf_set_adr : 1;
            short unsigned int reg_jpe_s_bsp_fdc_offset : 5;
            short unsigned int reg_jpe_s_obuffull_irq_at_frame_end : 1;
            short unsigned int reg_jpe_s_obuf_toggle_obuf0_status : 1;
            short unsigned int reg_jpe_s_obuf_toggle_obuf1_status : 1;
            short unsigned int reg_jpe_s_obuf_hw_en : 1;
            short unsigned int reg_jpe_s_obuf_update_adr : 1;
            short unsigned int reg_jpe_s_obuf_adr_rchk_sel : 2;
            short unsigned int reg_jpe_s_obuf_adr_rchk_en : 1;
        } tReg3b;
        short unsigned int nReg3b;
    } uReg3b;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_obuf_adr_low : 16;
        } tReg3c;
        short unsigned int nReg3c;
    } uReg3c;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_obuf_adr_high : 13;
            short unsigned int reg_dummy0 : 1;
            short unsigned int reg_jpe_s_obuf_id : 2;
        } tReg3d;
        short unsigned int nReg3d;
    } uReg3d;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_obuf_write_id_adr : 1;
        } tReg3e;
        short unsigned int nReg3e;
    } uReg3e;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_bsp_byte_idx : 2;
            short unsigned int reg_jpe_s_obuf_idx : 2;
            short unsigned int reg_jpe_s_obuf_sw_idx : 2;
            short unsigned int reg_jpe_s_obuf_adr_status : 6;
        } tReg42;
        short unsigned int nReg42;
    } uReg42;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_bspobuf_wptr_low : 16;
        } tReg44;
        short unsigned int nReg44;
    } uReg44;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_bspobuf_wptr_high : 13;
        } tReg45;
        short unsigned int nReg45;
    } uReg45;
    union
    {
        struct
        {
            short unsigned int nReg0048Dummy : 12;
            short unsigned int reg_jpe_s_tbc_en : 1;
        } tReg48;
        short unsigned int nReg48;
    } uReg48;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_tbc_rw : 1;
            short unsigned int reg_jpe_s_tbc_done_clr : 1;
            short unsigned int reg_jpe_s_tbc_done : 1;
            short unsigned int nReg0049Dummy : 5;
            short unsigned int reg_jpe_s_tbc_adr : 8;
        } tReg49;
        short unsigned int nReg49;
    } uReg49;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_tbc_wdata : 8;
        } tReg4a;
        short unsigned int nReg4a;
    } uReg4a;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_tbc_rdata : 8;
        } tReg4b;
        short unsigned int nReg4b;
    } uReg4b;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_dma_mr_burst_thd : 5;
            short unsigned int reg_jpe_s_dma_mr_timeout : 3;
            short unsigned int reg_jpe_s_dma_mw_burst_thd : 5;
            short unsigned int reg_jpe_s_dma_mw_timeout : 3;
        } tReg54;
        short unsigned int nReg54;
    } uReg54;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_dma_mw_timeout : 7;
            short unsigned int reg_jpe_s_dma_mrpriority_type : 1;
            short unsigned int reg_jpe_s_dma_mwpriority_thd : 7;
            short unsigned int reg_jpe_s_dma_mwpriority_type : 1;
        } tReg55;
        short unsigned int nReg55;
    } uReg55;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_dma_mrpriority_sw : 2;
            short unsigned int reg5600_dummy : 1;
            short unsigned int reg_jpe_s_dma_mr_nwait_mw : 1;
            short unsigned int reg_jpe_s_dma_mwpriority_sw : 2;
            short unsigned int reg5601_dummy : 1;
            short unsigned int reg_jpe_s_dma_mw_nwait_mr : 1;
            short unsigned int reg_jpe_s_dma_mr_pending : 4;
            short unsigned int reg_jpe_s_dma_32b_ad_nswap : 1;
            short unsigned int reg_jpe_s_dma_miu_wmode : 1;
        } tReg56;
        short unsigned int nReg56;
    } uReg56;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_dma_mrlast_thd : 5;
            short unsigned int reg_jpe_s_dma_mwlast_thd : 5;
            short unsigned int nReg0057Dummy : 2;
            short unsigned int reg_jpe_s_dma_burst_split : 4;
        } tReg57;
        short unsigned int nReg57;
    } uReg57;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_dma_ubound_0_low : 16;
        } tReg58;
        short unsigned int nReg58;
    } uReg58;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_dma_ubound_0_high : 11;
        } tReg59;
        short unsigned int nReg59;
    } uReg59;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_dma_lbound_0_low : 16;
        } tReg5a;
        short unsigned int nReg5a;
    } uReg5a;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_dma_lbound_0_high : 11;
            short unsigned int nReg5bDummy : 3;
            short unsigned int reg_jpe_s_dma_miu_off : 1;
            short unsigned int reg_jpe_s_dma_miu_bound_err : 1;
        } tReg5b;
        short unsigned int nReg5b;
    } uReg5b;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_dma_mr_rdff_prior_thd : 4;
            short unsigned int reg_jpe_s_dma_mr_rdff_prior_mask : 4;
            short unsigned int reg_jpe_s_dma_mlast_stall_old : 1;
            short unsigned int reg_jpe_s_dma_rsv_5c : 7;
        } tReg5c;
        short unsigned int nReg5c;
    } uReg5c;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_dma_mreq_always_active : 1;
            short unsigned int reg_jpe_s_dma_mreq_mode_sel : 1;
            short unsigned int reg_jpe_s_dma_miu_bound_en : 4;
        } tReg5d;
        short unsigned int nReg5d;
    } uReg5d;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_y_pitch : 8;
            short unsigned int reg_jpe_g_c_pitch : 8;
        } tReg5e;
        short unsigned int nReg5e;
    } uReg5e;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_yuvldr_rlast_thd : 4;
            short unsigned int reg_jpe_s_yuvldr_mrpriority_sw : 2;
            short unsigned int reg_jpe_s_yuvldr_mrpriority_thd : 7;
            short unsigned int reg_jpe_s_yuvldr_mrpriority_type : 1;
            short unsigned int reg_jpe_s_yuvldr_imi_en : 1;
            short unsigned int reg_jpe_s_yuvldr_c_swap : 1;
        } tReg5f;
        short unsigned int nReg5f;
    } uReg5f;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_bspobuf_wlast_thd : 4;
            short unsigned int reg_jpe_s_bspobuf_mwpriority_sw : 2;
            short unsigned int reg_jpe_s_bspobuf_mwpriority_thd : 7;
            short unsigned int reg_jpe_s_bspobuf_mwpriority_type : 1;
        } tReg60;
        short unsigned int nReg60;
    } uReg60;
    union
    {
        struct
        {
            short unsigned int reg_jpe_s_yuvldr_imi_bound : 11;
            short unsigned int reg_jpe_s_yuvldr_row_en : 1;
            short unsigned int reg61_dummy : 2;
            short unsigned int nRegJpeSYuvldrHskSel : 2;
        } tReg61;
        short unsigned int nReg61;
    } uReg61;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_y_pitch_msb : 2;
            short unsigned int nReg0062Dummy : 6;
            short unsigned int reg_jpe_g_c_pitch_msb : 2;
        } tReg62;
        short unsigned int nReg62;
    } uReg62;
    union
    {
        struct
        {
            short unsigned int reg_jpe_tlb : 1;
        } tReg64;
        short unsigned int nReg64;
    } uReg64;
    union
    {
        struct
        {
            short unsigned int reg_auto_md : 1;
            short unsigned int reg_auto_fst_md : 1;
            short unsigned int reg_auto_1st_fst_tg : 1;
            short unsigned int reg_db_buf_md : 1;
            short unsigned int reg_ring_buf_md : 1;
            short unsigned int reg_imi_emi_sw : 1;
            short unsigned int reg_db_buf_stop : 1;
            short unsigned int nReg6500Dummy : 1;
            short unsigned int reg_auto_rst_cnt : 6;
        } tReg65;
        short unsigned int nReg65;
    } uReg65;
    union
    {
        struct
        {
            short unsigned int reg_auto_db_fdone_idx : 1;
        } tReg6a;
        short unsigned int nReg6a;
    } uReg6a;
    union
    {
        struct
        {
            short unsigned int reg_auto_addr0_status_low : 16;
        } tReg6b;
        short unsigned int nReg6b;
    } uReg6b;
    union
    {
        struct
        {
            short unsigned int reg_auto_addr0_status_high : 13;
            short unsigned int reg6c_dummy0 : 1;
            short unsigned int reg_auto_addr0_byte_idx : 2;
        } tReg6c;
        short unsigned int nReg6c;
    } uReg6c;
    union
    {
        struct
        {
            short unsigned int reg_auto_addr1_status_low : 16;
        } tReg6d;
        short unsigned int nReg6d;
    } uReg6d;
    union
    {
        struct
        {
            short unsigned int reg_auto_addr1_status_high : 13;
            short unsigned int reg6e_dummy0 : 1;
            short unsigned int reg_auto_addr1_byte_idx : 2;
        } tReg6e;
        short unsigned int nReg6e;
    } uReg6e;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_pat_gen_init : 16;
        } tReg6f;
        short unsigned int nReg6f;
    } uReg6f;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_debug_mode : 5;
            short unsigned int reg_jpe_g_pat_gen_en : 1;
            short unsigned int reg_jpe_g_debug_trig_cycle : 10;
        } tReg70;
        short unsigned int nReg70;
    } uReg70;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_debug_trig_mbx : 11;
        } tReg71;
        short unsigned int nReg71;
    } uReg71;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_debug_trig_mby : 11;
        } tReg72;
        short unsigned int nReg72;
    } uReg72;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_debug_trig : 1;
            short unsigned int reg_jpe_g_debug_trig_mode : 2;
            short unsigned int reg_jpe_g_debug_en : 1;
            short unsigned int reg_jpe_g_crc_mode : 4;
            short unsigned int reg_jpe_g_debug_tcycle_chk_en : 1;
            short unsigned int reg_jpe_g_debug_tcycle_chk_sel : 1;
            short unsigned int reg_jpe_g_row_down_irq_en : 1;
            short unsigned int reg_jpe_g_vs_irq_en : 1;
        } tReg73;
        short unsigned int nReg73;
    } uReg73;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_debug_state0 : 16;
        } tReg74;
        short unsigned int nReg74;
    } uReg74;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_sw_buffer_mode : 1;
            short unsigned int reg_jpe_g_sw_row_done : 1;
            short unsigned int reg_jpe_g_sw_vs : 1;
        } tReg75;
        short unsigned int nReg75;
    } uReg75;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_crc_result_0 : 16;
        } tReg76;
        short unsigned int nReg76;
    } uReg76;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_crc_result_1 : 16;
        } tReg77;
        short unsigned int nReg77;
    } uReg77;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_crc_result_2 : 16;
        } tReg78;
        short unsigned int nReg78;
    } uReg78;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_crc_result_3 : 16;
        } tReg79;
        short unsigned int nReg79;
    } uReg79;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_pat_E320gen_en : 16;
        } tReg7a;
        short unsigned int nReg7a;
    } uReg7a;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_debug_out_low : 16;
        } tReg7b;
        short unsigned int nReg7b;
    } uReg7b;
    union
    {
        struct
        {
            short unsigned int reg_jpe_g_debug_out_high : 5;
        } tReg7c;
        short unsigned int nReg7c;
    } uReg7c;
    union
    {
        struct
        {
            short unsigned int reg_jpe_rsv0 : 16;
        } tReg7d;
        short unsigned int nReg7d;
    } uReg7d;
    union
    {
        struct
        {
            short unsigned int reg_jpe_rsv1 : 16;
        } tReg7e;
        short unsigned int nReg7e;
    } uReg7e;
    union
    {
        struct
        {
            short unsigned int reg_jpe_rsv2 : 16;
        } tReg7f;
        short unsigned int nReg7f;
    } uReg7f;
} JpeTable_t;

struct JpeIosInfo_t
{
    bool bDevEncoding;
    bool bCtxEncoding;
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
} JpeInBufCfg_t;

typedef struct
{
    JpeBuffer_t tOutBuf;
    JpeBuffer_t tCurOutBuf;
} JpeOutBufCfg_t;

typedef struct
{
    JpeBuffer_t tBuffer;
    bool bUsed;
} JpeDumpRegBuf_t;

typedef struct
{
    JpeBuffer_t tBuffer;
} JpeInputStaticBuf_t;

typedef struct
{
    struct JpeQueueListHead_t node;
    bool bUsed;
    bool bCmdqEnable;
    bool bDroped;
    uint32 uCtxId;
    JpeInBufCfg_t tInBufCfg;
    JpeOutBufCfg_t tOutBufCfg;
    JpeDumpRegBuf_t *pDumpReg;
    JpeInputStaticBuf_t *pInputStaticBuf;
    unsigned int uTotalEncodeSize;
    unsigned int uHeaderLen;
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
    bool bCmdqEnable;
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
    unsigned int uBaseAddr;
    JpeIrqInfo_t tIrqInfo;
    CamOsSpinlock_t tQueueSpinLock;
    struct JpeQueueListHead_t tEncodingQueue;
    struct JpeQueueListHead_t tEncDoneQueue;
    JpeTable_t tJpeTable;
} JpeIos_t;

typedef struct
{
    unsigned int u32JpeBufYAddr;
    union
    {
        struct
        {
            unsigned int reg_jpe_g_irq_cpu : 9;
            unsigned int dummy0 : 7;
            unsigned int u32obuf_adr_rchk_en : 1;
            unsigned int dummy1 : 3;
            unsigned int u32obuf_adr_rchk_sel : 2;
            unsigned int dummy2 : 2;
            unsigned int u32BspByteIdx : 2;
            unsigned int dummy3 : 6;
        } stReg;
        unsigned int u32Reg;
    } u32DumpReg;
    unsigned int u32DmaStartAddr;
    unsigned int u32BspOutBufWptr;
} JpeDumpReg_t;

JpeIosCB_t *JpeIosAcquire(char *tags);

#endif
