#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_SAD_FBCD_RING_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_SAD_FBCD_RING_H_

#include "../../../../common/inc/mhve_def.h"

typedef struct
{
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
            uint16 reg_sad_resvered_00 : 8;
        };
        uint16 reg00;
    };
    union
    {
        struct
        {
            uint16 reg_sad_pic_width : 14;
        };
        uint16 reg01;
    };
    union
    {
        struct
        {
            uint16 reg_sad_pic_height : 14;
        };
        uint16 reg02;
    };
    union
    {
        struct
        {
            uint16 reg_hlast_blk_factor : 8;
            uint16 reg_vlast_blk_factor : 8;
        };
        uint16 reg03;
    };
    union
    {
        struct
        {
            uint16 reg_flast_blk_factor : 8;
            uint16 reg_deflicker_hlast_blk_factor : 8;
        };
        uint16 reg04;
    };
    union
    {
        struct
        {
            uint16 reg_sad_pic_base_adr_low : 16;
        };
        uint16 reg06;
    };
    union
    {
        struct
        {
            uint16 reg_sad_pic_base_adr_high : 16;
        };
        uint16 reg07;
    };
    union
    {
        struct
        {
            uint16 reg_sad_info_base_adr_low : 16;
        };
        uint16 reg08;
    };
    union
    {
        struct
        {
            uint16 reg_sad_info_base_adr_high : 16;
        };
        uint16 reg09;
    };
    union
    {
        struct
        {
            uint16 reg_8x8_dif_en : 1;
            uint16 reg_deflicker_en : 1;
            uint16 reg_sad_resvered_0a : 6;
            uint16 reg_deflicker_vlast_blk_factor : 8;
        };
        uint16 reg0a;
    };
    union
    {
        struct
        {
            uint16 reg_sad_8x8_base_adr_low : 16;
        };
        uint16 reg0b;
    };
    union
    {
        struct
        {
            uint16 reg_sad_8x8_base_adr_high : 16;
        };
        uint16 reg0c;
    };
    union
    {
        struct
        {
            uint16 reg_sad_resvered_0e : 8;
            uint16 reg_deflicker_flast_blk_factor : 8;
        };
        uint16 reg0e;
    };
    union
    {
        struct
        {
            uint16 reg_fbcd_dec_enable : 1;
            uint16 reg_fbcd_ring_enable : 1;
            uint16 reg_max_offset_chk_en : 1;
            uint16 reg_fbcd_resvered_10 : 14;
        };
        uint16 reg10;
    };
    union
    {
        struct
        {
            uint16 reg_header_ystart_low : 16;
        };
        uint16 reg12;
    };
    union
    {
        struct
        {
            uint16 reg_header_ystart_high : 16;
        };
        uint16 reg13;
    };
    union
    {
        struct
        {
            uint16 reg_header_yenda_low : 16;
        };
        uint16 reg14;
    };
    union
    {
        struct
        {
            uint16 reg_header_yenda_high : 16;
        };
        uint16 reg15;
    };
    union
    {
        struct
        {
            uint16 reg_header_ybufsize_low : 16;
        };
        uint16 reg16;
    };
    union
    {
        struct
        {
            uint16 reg_header_ybufsize_high : 7;
            uint16 reg_header_ybufsize_reserve : 9;
        };
        uint16 reg17;
    };
    union
    {
        struct
        {
            uint16 reg_header_cstart_low : 16;
        };
        uint16 reg18;
    };
    union
    {
        struct
        {
            uint16 reg_header_cstart_high : 16;
        };
        uint16 reg19;
    };
    union
    {
        struct
        {
            uint16 reg_header_cenda_low : 16;
        };
        uint16 reg1a;
    };
    union
    {
        struct
        {
            uint16 reg_header_cenda_high : 16;
        };
        uint16 reg1b;
    };
    union
    {
        struct
        {
            uint16 reg_header_cbufsize_low : 16;
        };
        uint16 reg1c;
    };
    union
    {
        struct
        {
            uint16 reg_header_cbufsize_high : 7;
            uint16 reg_header_cbufsize_reserve : 9;
        };
        uint16 reg1d;
    };
    union
    {
        struct
        {
            uint16 reg_payload_ystart_low : 16;
        };
        uint16 reg20;
    };
    union
    {
        struct
        {
            uint16 reg_payload_ystart_high : 16;
        };
        uint16 reg21;
    };
    union
    {
        struct
        {
            uint16 reg_payload_yenda_low : 16;
        };
        uint16 reg22;
    };
    union
    {
        struct
        {
            uint16 reg_payload_yenda_high : 16;
        };
        uint16 reg23;
    };
    union
    {
        struct
        {
            uint16 reg_payload_ybufsize_low : 16;
        };
        uint16 reg24;
    };
    union
    {
        struct
        {
            uint16 reg_payload_ybufsize_high : 7;
            uint16 reg_payload_ybufsize_reserve : 9;
        };
        uint16 reg25;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cstart_low : 16;
        };
        uint16 reg28;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cstart_high : 16;
        };
        uint16 reg29;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cenda_low : 16;
        };
        uint16 reg2a;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cenda_high : 16;
        };
        uint16 reg2b;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cbufsize_low : 16;
        };
        uint16 reg2c;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cbufsize_high : 7;
            uint16 reg_payload_cbufsize_reserve : 9;
        };
        uint16 reg2d;
    };
    union
    {
        struct
        {
            uint16 reg_max_offset_yaddr_low : 16;
        };
        uint16 reg30;
    };
    union
    {
        struct
        {
            uint16 reg_max_offset_yaddr_high : 8;
            uint16 reg_reserved_31 : 8;
        };
        uint16 reg31;
    };
    union
    {
        struct
        {
            uint16 reg_max_offset_caddr_low : 16;
        };
        uint16 reg32;
    };
    union
    {
        struct
        {
            uint16 reg_max_offset_caddr_high : 8;
            uint16 reg_reserved_33 : 8;
        };
        uint16 reg33;
    };
    union
    {
        struct
        {
            uint16 reg_payload_ystride : 16;
        };
        uint16 reg2e;
    };
    union
    {
        struct
        {
            uint16 reg_payload_cstride : 16;
        };
        uint16 reg2f;
    };
    union
    {
        struct
        {
            uint16 reg_sad_hw_threhold1 : 8;
            uint16 reg_sad_hw_threhold0 : 8;
        };
        uint16 reg40;
    };
    union
    {
        struct
        {
            uint16 reg_sad_hw_threhold3 : 8;
            uint16 reg_sad_hw_threhold2 : 8;
        };
        uint16 reg41;
    };
    union
    {
        struct
        {
            uint16 reg_sad_sw_threhold1 : 8;
            uint16 reg_sad_sw_threhold0 : 8;
        };
        uint16 reg42;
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
        };
        uint16 reg50;
    };
    union
    {
        struct
        {
            uint16 reg_entry_reserved_0 : 5;
            uint16 reg_ven_block_en : 1;
            uint16 reg_dma_curr_read_sel : 2;
            uint16 reg_ini_diff_sel : 2;
            uint16 reg_entry_reserved_1 : 4;
            uint16 reg_ro_wdma_status : 2;
        };
        uint16 reg52;
    };
    union
    {
        struct
        {
            uint32 reg_header_err_reserved_0 : 8;
            uint32 reg_header_err_id : 3;
            uint32 reg_header_err_flag : 1;
            uint32 reg_header_err_reserved_1 : 4;
        };
        uint16 reg7f;
    };
} ST_RegSadFcbdRing;

#endif
