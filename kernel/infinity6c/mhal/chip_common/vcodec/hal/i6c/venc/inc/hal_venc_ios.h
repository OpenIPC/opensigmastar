#ifndef _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_VENC_INC_HAL_VENC_IOS_H_
#define _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_VENC_INC_HAL_VENC_IOS_H_

#include "../../../common/inc/mhve_def.h"

typedef struct VencReg_s VencReg_t;

typedef struct
{
    void *base;
    VencReg_t *regs;
    union
    {
        struct
        {
            uint16 reg_venc_sad_en : 1;
            uint16 reg_sad_pre_frm_en : 1;
            uint16 reg_sad_pic_size_sel : 1;
            uint16 reg_sad_frame_done : 1;
            uint16 reg_sad_h_sc_mode : 2;
            uint16 reg_sad_v_sc_mode : 2;
            uint16 reg_sad_resvered : 8;
        } tReg00;
        uint16 reg00;
    };
    union
    {
        struct
        {
            uint16 reg_sad_pic_width : 14;
        } tReg01;
        uint16 reg01;
    };
    union
    {
        struct
        {
            uint16 reg_sad_pic_height : 14;
        } tReg02;
        uint16 reg02;
    };
    union
    {
        struct
        {
            uint16 reg_hlast_blk_factor : 8;
            uint16 reg_vlast_blk_factor : 8;
        } tReg03;
        uint16 reg03;
    };
    union
    {
        struct
        {
            uint16 reg_flast_blk_factor : 8;
        } tReg04;
        uint16 reg04;
    };
    union
    {
        struct
        {
            uint16 reg_sad_pic_base_adr_low : 16;
        } tReg06;
        uint16 reg06;
    };
    union
    {
        struct
        {
            uint16 reg_sad_pic_base_adr_high : 16;
        } tReg07;
        uint16 reg07;
    };
    union
    {
        struct
        {
            uint16 reg_sad_info_base_adr_low : 16;
        } tReg08;
        uint16 reg08;
    };
    union
    {
        struct
        {
            uint16 reg_sad_info_base_adr_high : 16;
        } tReg09;
        uint16 reg09;
    };
    union
    {
        struct
        {
            uint16 reg_fbcd_dec_enable : 1;
            uint16 reg_fbcd_ring_enable : 1;
            uint16 reg_max_offset_chk_en : 1;
            uint16 reg_fbcd_resvered : 14;
        } tReg10;
        uint16 reg10;
    };
    union
    {
        struct
        {
            uint16 reg_header_ystart_low : 16;
        } tReg12;
        uint16 reg12;
    };
    union
    {
        struct
        {
            uint16 reg_header_ystart_high : 16;
        } tReg13;
        uint16 reg13;
    };
    union
    {
        struct
        {
            uint16 reg_header_yenda_low : 16;
        } tReg14;
        uint16 reg14;
    };
    union
    {
        struct
        {
            uint16 reg_header_yenda_high : 16;
        } tReg15;
        uint16 reg15;
    };
    union
    {
        struct
        {
            uint16 reg_header_ybufsize_low : 16;
        } tReg16;
        uint16 reg16;
    };
    union
    {
        struct
        {
            uint16 reg_header_ybufsize_high : 7;
            uint16 reg_header_ybufsize_reserve : 9;
        } tReg17;
        uint16 reg17;
    };
    union
    {
        struct
        {
            uint16 reg_header_cstart_low : 16;
        } tReg18;
        uint16 reg18;
    };
    union
    {
        struct
        {
            uint16 reg_header_cstart_high : 16;
        } tReg19;
        uint16 reg19;
    };
    union
    {
        struct
        {
            uint16 reg_header_cenda_low : 16;
        } tReg1a;
        uint16 reg1a;
    };
    union
    {
        struct
        {
            uint16 reg_header_cenda_high : 16;
        } tReg1b;
        uint16 reg1b;
    };
    union
    {
        struct
        {
            uint16 reg_header_cbufsize_low : 16;
        } tReg1c;
        uint16 reg1c;
    };
    union
    {
        struct
        {
            uint16 reg_header_cbufsize_high : 7;
            uint16 reg_header_cbufsize_reserve : 9;
        } tReg1d;
        uint16 reg1d;
    };
    union
    {
        struct
        {
            uint16 reg_payload_ystart_low : 16;
        } tReg20;
        uint16 reg20;
    };
    union
    {
        struct
        {
            uint16 reg_payload_ystart_high : 16;
        } tReg21;
        uint16 reg21;
    };
    union
    {
        struct
        {
            uint16 reg_payload_yenda_low : 16;
        } tReg22;
        uint16 reg22;
    };
    union
    {
        struct
        {
            uint16 reg_payload_yenda_high : 16;
        } tReg23;
        uint16 reg23;
    };
    union
    {
        struct
        {
            uint16 reg_payload_ybufsize_low : 16;
        } tReg24;
        uint16 reg24;
    };
    union
    {
        struct
        {
            uint16 reg_payload_ybufsize_high : 7;
            uint16 reg_payload_ybufsize_reserve : 9;
        } tReg25;
        uint16 reg25;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cstart_low : 16;
        } tReg28;
        uint16 reg28;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cstart_high : 16;
        } tReg29;
        uint16 reg29;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cenda_low : 16;
        } tReg2a;
        uint16 reg2a;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cenda_high : 16;
        } tReg2b;
        uint16 reg2b;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cbufsize_low : 16;
        } tReg2c;
        uint16 reg2c;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cbufsize_high : 7;
            uint16 reg_payload_cbufsize_reserve : 9;
        } tReg2d;
        uint16 reg2d;
    };
    union
    {
        struct
        {
            uint16 reg_max_offset_yaddr_low : 16;
        } tReg30;
        uint16 reg30;
    };
    union
    {
        struct
        {
            uint16 reg_max_offset_yaddr_high : 8;
            uint16 reg_reserved : 8;
        } tReg31;
        uint16 reg31;
    };
    union
    {
        struct
        {
            uint16 reg_max_offset_caddr_low : 16;
        } tReg32;
        uint16 reg32;
    };
    union
    {
        struct
        {
            uint16 reg_max_offset_caddr_high : 8;
            uint16 reg_reserved : 8;
        } tReg33;
        uint16 reg33;
    };
    union
    {
        struct
        {
            uint16 reg_payload_ystride : 16;
        } tReg2e;
        uint16 reg2e;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cstride : 16;
        } tReg2f;
        uint16 reg2f;
    };
    union
    {
        struct
        {
            uint16 reg_ring_entry_mode : 1;
            uint16 reg_ro_same_frame : 1;
            uint16 reg_ring_entry_sel : 2;
            uint16 reg_entry_curr_r_idx : 2;
            uint16 reg_ro_entry_curr_w_idx : 2;
            uint16 reg_overflow_chk_en : 1;
            uint16 reg_overflow_chk_rst : 1;
            uint16 reg_scdn_frame_start : 1;
            uint16 reg_ro_overflow_busy : 1;
            uint16 reg_ro_overflow_status : 3;
        } tReg50;
        uint16 reg50;
    };
} VencSadTable_t;

typedef struct
{
    void *base;
    VencReg_t *regs;
    uint8 *pu8ScdnFilterTable[2];
    union
    {
        struct
        {
            uint16 reg_dda_h_enable : 1;
            uint16 reg_dda_v_enable : 1;
            uint16 reg_scdn_00_reserved : 2;
            uint16 reg_avg_444to420 : 1;
            uint16 reg_scdn_bypass : 1;
            uint16 reg_scdn_00_reserved_2 : 10;
        } stReg00;
        uint16 reg00;
    };
    union
    {
        struct
        {
            uint16 reg_dda_h_ratio : 16;
        } stReg01;
        uint16 reg01;
    };
    union
    {
        struct
        {
            uint16 reg_dda_v_ratio : 16;
        } stReg02;
        uint16 reg02;
    };
    union
    {
        struct
        {
            uint16 reg_dda_out_width : 14;
            uint16 reg_scdn_03_reserved : 2;
        } stReg03;
        uint16 reg03;
    };
    union
    {
        struct
        {
            uint16 reg_dda_out_height : 14;
            uint16 reg_scdn_04_reserved : 2;
        } stReg04;
        uint16 reg04;
    };
    union
    {
        struct
        {
            uint16 reg_hsd_enable : 1;
            uint16 reg_h_dith_en : 1;
            uint16 reg_scdn_10_reserved : 14;
        } stReg10;
        uint16 reg10;
    };
    union
    {
        struct
        {
            uint16 reg_h_factor_ini_low : 16;
        } stReg11;
        uint16 reg11;
    };
    union
    {
        struct
        {
            uint16 reg_h_factor_ini_high : 7;
            uint16 reg_scdn_11_reserved : 9;
        } stReg12;
        uint16 reg12;
    };
    union
    {
        struct
        {
            uint16 reg_h_factor_low : 16;
        } stReg13;
        uint16 reg13;
    };
    union
    {
        struct
        {
            uint16 reg_h_factor_high : 7;
            uint16 reg_scdn_14_reserved : 9;
        } stReg14;
        uint16 reg14;
    };
    union
    {
        struct
        {
            uint16 reg_h_ram_coef_en_y : 1;
            uint16 reg_h_ram_off_mode_y : 1;
            uint16 reg_scdn_15_reserved : 2;
            uint16 reg_h_fix_coef_mod_y : 3;
            uint16 reg_h_fix_coef_en_y : 1;
            uint16 reg_h_coring_th_y : 6;
            uint16 reg_scdn_15_reserved_2 : 1;
            uint16 reg_h_coring_en_y : 1;
        } stReg15;
        uint16 reg15;
    };
    union
    {
        struct
        {
            uint16 reg_h_ram_coef_en_c : 1;
            uint16 reg_h_ram_off_mode_c : 1;
            uint16 reg_scdn_16_reserved : 2;
            uint16 reg_h_fix_coef_mod_c : 3;
            uint16 reg_h_fix_coef_en_c : 1;
            uint16 reg_h_coring_th_c : 6;
            uint16 reg_scdn_16_reserved_2 : 1;
            uint16 reg_h_coring_en_c : 1;
        } stReg16;
        uint16 reg16;
    };
    union
    {
        struct
        {
            uint16 reg_vsd_enable : 1;
            uint16 reg_v_dith_en : 1;
            uint16 reg_scdn_18_reserved : 14;
        } stReg18;
        uint16 reg18;
    };
    union
    {
        struct
        {
            uint16 reg_v_factor_ini_low : 16;
        } stReg19;
        uint16 reg19;
    };
    union
    {
        struct
        {
            uint16 reg_v_factor_ini_high : 7;
            uint16 reg_scdn_1a_reserved : 9;
        } stReg1a;
        uint16 reg1a;
    };
    union
    {
        struct
        {
            uint16 reg_v_factor_low : 16;
        } stReg1b;
        uint16 reg1b;
    };
    union
    {
        struct
        {
            uint16 reg_v_factor_high : 7;
            uint16 reg_scdn_1c_reserved : 9;
        } stReg1c;
        uint16 reg1c;
    };
    union
    {
        struct
        {
            uint16 reg_v_ram_coef_en_y : 1;
            uint16 reg_v_ram_off_mode_y : 1;
            uint16 reg_scdn_1d_reserved : 2;
            uint16 reg_v_fix_coef_mod_y : 3;
            uint16 reg_v_fix_coef_en_y : 1;
            uint16 reg_v_coring_th_y : 6;
            uint16 reg_scdn_1d_reserved_2 : 1;
            uint16 reg_v_coring_en_y : 1;
        } stReg1d;
        uint16 reg1d;
    };
    union
    {
        struct
        {
            uint16 reg_v_ram_coef_en_c : 1;
            uint16 reg_v_ram_off_mode_c : 1;
            uint16 reg_scdn_1e_reserved : 2;
            uint16 reg_v_fix_coef_mod_c : 3;
            uint16 reg_v_fix_coef_en_c : 1;
            uint16 reg_v_coring_th_c : 6;
            uint16 reg_scdn_1e_reserved_2 : 1;
            uint16 reg_v_coring_en_c : 1;
        } stReg1e;
        uint16 reg1e;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_coef_adr : 6;
            uint16 reg_scdn_20_reserved : 2;
            uint16 reg_hvsd_coef_table_sel : 2;
            uint16 reg_scdn_20_reserved_2 : 2;
            uint16 reg_hvsd_coef_rw_sel : 1;
            uint16 reg_scdn_20_reserved_3 : 2;
            uint16 reg_fix_coef_ro_en : 1;
        } stReg20;
        uint16 reg20;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_coef_wd_low : 16;
        } stReg21;
        uint16 reg21;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_coef_wd_mid : 16;
        } stReg22;
        uint16 reg22;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_coef_wd_high : 8;
            uint16 reg_scdn_23_reserved : 8;
        } stReg23;
        uint16 reg23;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_coef_rw_en : 1;
            uint16 reg_scdn_24_reserved : 15;
        } stReg24;
        uint16 reg24;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_25_reserved : 16;
        } stReg25;
        uint16 reg25;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_out_width : 14;
            uint16 reg_scdn_26_reserved : 2;
        } stReg26;
        uint16 reg26;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_out_height : 14;
            uint16 reg_scdn_27_reserved : 2;
        } stReg27;
        uint16 reg27;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_y_stride : 14;
            uint16 reg_scdn_28_reserved : 2;
        } stReg28;
        uint16 reg28;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_c_stride : 14;
            uint16 reg_scdn_29_reserved : 2;
        } stReg29;
        uint16 reg29;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_y_base_low : 16;
        } stReg2a;
        uint16 reg2a;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_y_base_high : 16;
        } stReg2b;
        uint16 reg2b;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_c_base_low : 16;
        } stReg2c;
        uint16 reg2c;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_c_base_high : 16;
        } stReg2d;
        uint16 reg2d;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_wbound_en : 1;
            uint16 reg_scdn_2f_reserved : 7;
            uint16 reg_scdn_wreq_thrd : 2;
            uint16 reg_scdn_2f_reserved_2 : 6;
        } stReg2f;
        uint16 reg2f;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_lbound_yadr_low : 16;
        } stReg30;
        uint16 reg30;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_lbound_yadr_high : 16;
        } stReg31;
        uint16 reg31;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_ubound_yadr_low : 16;
        } stReg32;
        uint16 reg32;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_ubound_yadr_high : 16;
        } stReg33;
        uint16 reg33;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_lbound_cadr_low : 16;
        } stReg34;
        uint16 reg34;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_lbound_cadr_high : 16;
        } stReg35;
        uint16 reg35;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_ubound_cadr_low : 16;
        } stReg36;
        uint16 reg36;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_ubound_cadr_high : 16;
        } stReg37;
        uint16 reg37;
    };
    union
    {
        struct
        {
            uint16 reg_ro_ram_coef_rd_low : 16;
        } stReg40;
        uint16 reg40;
    };
    union
    {
        struct
        {
            uint16 reg_ro_ram_coef_rd_mid : 16;
        } stReg41;
        uint16 reg41;
    };
    union
    {
        struct
        {
            uint16 reg_ro_ram_coef_rd_high : 8;
            uint16 reg_scdn_dbg_sel : 4;
            uint16 reg_scdn_42_reserved : 4;
        } stReg42;
        uint16 reg42;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_debug0 : 16;
        } stReg43;
        uint16 reg43;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_debug1 : 16;
        } stReg44;
        uint16 reg44;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_debug2 : 16;
        } stReg45;
        uint16 reg45;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_debug3 : 16;
        } stReg46;
        uint16 reg46;
    };
    union
    {
        struct
        {
            uint16 reg_bist_fail_scdn : 14;
            uint16 reg_scdn_47_reserved : 2;
        } stReg47;
        uint16 reg47;
    };
} VencScdnTable_t;

struct VencReg_s
{
    uint64 *cmdqBuf;
    uint32 cmdqCount;
    uint8 cmdqEnable;
    uint8 u8UseMemCmdq;
    VencSadTable_t stVencSadTable;
    VencScdnTable_t stVencScdnTable;
};

int HalVencIosEncRegFire(VencReg_t *pstVencReg);

void HalVencIosScdnUpdateSramTable(VencReg_t *pstVencReg, uint8 u8TableIdx);

#endif
