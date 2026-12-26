#ifndef _REG_BLOCK_H_
#define _REG_BLOCK_H_



typedef struct
{
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_sram_sd_en : 7;
    unsigned int : 25;
    unsigned int reg_pg_sram_slp_en : 7;
    unsigned int : 25;
    unsigned int reg_pg_sram_dslp_en : 7;
    unsigned int : 25;
    unsigned int reg_pg_sram_sd_en : 7;
    unsigned int : 25;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_ckg_idclk : 4;
    unsigned int : 28;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_ckg_bt656_0 : 4;
    unsigned int : 4;
    unsigned int reg_ckg_bt656_1 : 4;
    unsigned int : 20;
    unsigned int reg_ckg_snr0 : 8;
    unsigned int reg_ckg_snr1 : 8;
    unsigned int : 16;
    unsigned int reg_ckg_snr2 : 8;
    unsigned int reg_ckg_snr3 : 8;
    unsigned int : 16;
    unsigned int reg_ckg_itu_wdma : 4;
    unsigned int : 28;
    unsigned int reg_mcg_disable_mcu_cmdq0 : 1;
    unsigned int reg_mcg_disable_mcu_cmdq1 : 1;
    unsigned int reg_mcg_disable_mcu_cmdq2 : 1;
    unsigned int : 29;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_isp_spare_lo : 16;
    unsigned int : 16;
    unsigned int reg_isp_spare_hi : 16;
    unsigned int : 16;
    unsigned int reg_isp_test_in_sel : 8;
    unsigned int : 24;
} __attribute__((packed)) reg_block;

#endif
