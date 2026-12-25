#ifndef _IMPL_SENSOR_HAL_CHIP_IFADO_INC_REG_DPHY_ANA_COMMON_H_
#define _IMPL_SENSOR_HAL_CHIP_IFADO_INC_REG_DPHY_ANA_COMMON_H_

#include "cam_os_wrapper.h"

union en_sw_lpcd
{
    u8 dummy;
    struct
    {
        unsigned int reg_en_sw_lpcd : 6;
    } __attribute__((packed)) en_sw_lpcd_4lane;
    struct
    {
        unsigned int reg_en_sw_lpcd : 4;
        unsigned int reg_sw_lpcd : 4;
    } __attribute__((packed)) en_sw_lpcd_2lane;
};

union clk_test_ch
{
    u16 dummy;
    struct
    {
        unsigned int reg_vreg_bit : 2;
        unsigned int reg_v18_en : 1;
        unsigned int : 13;
    } __attribute__((packed)) clk_test_ch_4lane __attribute__((aligned(1)));
    struct
    {
        unsigned int : 4;
        unsigned int reg_lptx_rsel : 3;
        unsigned int : 1;
        unsigned int reg_lptx_csel : 3;
    } __attribute__((packed)) clk_test_ch_2lane __attribute__((aligned(1)));
} __attribute__((packed));

union ana_lp_rx
{
    u16 dummy;
    struct
    {
        unsigned int reg_lp_rxdon : 6;
        unsigned int : 2;
        unsigned int reg_lp_rxdop : 6;
    } __attribute__((packed)) ana_lprx_4lane __attribute__((aligned(1)));
    struct
    {
        unsigned int reg_lp_cdn : 4;
        unsigned int reg_lp_cdp : 4;
        unsigned int reg_lp_rxdon : 4;
        unsigned int reg_lp_rxdop : 4;
    } __attribute__((packed)) ana_lprx_2lane __attribute__((aligned(1)));
} __attribute__((packed));

union ana_debug_bus
{
    u16 dummy;
    struct
    {
        unsigned int reg_fifo_rd_off_sel : 2;
        unsigned int reg_wr_ext : 2;
        unsigned int reg_debug_bus_sel : 5;
        unsigned int : 3;
        unsigned int reg_debug_bus_en : 1;
    } __attribute__((packed)) ana_debug_bus_4lane __attribute__((aligned(1)));
    struct
    {
        unsigned int reg_fifo_rd_off_sel : 2;
        unsigned int reg_wr_ext : 2;
        unsigned int reg_debug_bus_sel : 4;
        unsigned int reg_debug_bus_en : 1;
        unsigned int reg_lp_rxdop : 7;
    } __attribute__((packed)) ana_debug_bus_2lane __attribute__((aligned(1)));
} __attribute__((packed));

union ckg_rx_lp_clk
{
    u32 dummy32_0;
    u32 dummy32_1;
    u32 dummy16;
    struct
    {
        unsigned int reg_ckg_rx_lp_clk : 5;
        unsigned int : 3;
        unsigned int reg_ckg_rx_lp_d0 : 5;
        unsigned int : 19;
        unsigned int reg_ckg_rx_lp_d1 : 5;
        unsigned int : 3;
        unsigned int reg_ckg_rx_lp_d2 : 5;
        unsigned int : 19;
        unsigned int reg_ckg_rx_lp_d3 : 5;
        unsigned int : 11;
    } __attribute__((packed)) ckg_rx_lp_clk_4lane __attribute__((aligned(1)));
    struct
    {
        unsigned int reg_ckg_rx_lp_clk : 5;
        unsigned int : 3;
        unsigned int reg_ckg_rx_lp_d0 : 4;
        unsigned int : 20;
        unsigned int : 12;
        unsigned int reg_ckg_rx_lp_d1 : 4;
        unsigned int : 16;
        unsigned int : 16;
    } __attribute__((packed)) ckg_rx_lp_clk_2lane __attribute__((aligned(1)));
} __attribute__((packed));

union sw_lpcd
{
    u16 dummy16;
    struct
    {
        unsigned int reg_sw_lpcd : 6;
        unsigned int : 10;
    } __attribute__((packed)) sw_lpcd_4lane __attribute__((aligned(1)));
    struct
    {
        unsigned int reg_dmux_clear : 1;
        unsigned int reg_dmux_clear_en : 1;
        unsigned int : 14;
    } __attribute__((packed)) dmux_clear_2lane __attribute__((aligned(1)));
} __attribute__((packed));

union lptx_rx_en3_2lane
{
    u16 dummy16;
    struct
    {
    } __attribute__((aligned(1))) lptx_rx_en3_4lane __attribute__((aligned(1)));
    struct
    {
        unsigned int : 4;
        unsigned int reg_sw_lptx_en3 : 1;
        unsigned int reg_en_sw_lptx_en3 : 1;
        unsigned int reg_sw_lprx_en3 : 1;
        unsigned int reg_en_sw_lprx_en3 : 1;
        unsigned int : 8;
    } __attribute__((packed)) lptx_rx_en3_2lane __attribute__((aligned(1)));
} __attribute__((packed));

union lptx_rx_en3_4lane
{
    u16 dummy16;
    struct
    {
        unsigned int : 4;
        unsigned int reg_sw_lptx_en3 : 1;
        unsigned int reg_en_sw_lptx_en3 : 1;
        unsigned int reg_sw_lprx_en3 : 1;
        unsigned int reg_en_sw_lprx_en3 : 1;
        unsigned int : 8;
    } __attribute__((packed)) lptx_rx_en3_4lane __attribute__((aligned(1)));
    struct
    {
        unsigned int reg_sw_dati_dphy_ch3_bit : 8;
        unsigned int reg_en_sw_dati_dphy_ch3_bit : 1;
        unsigned int : 1;
        unsigned int reg_sw_hsrx_en_ch3 : 1;
        unsigned int reg_en_sw_hsrx_en_ch3 : 1;
    } __attribute__((packed)) lptx_rx_en3_2lane __attribute__((aligned(1)));
} __attribute__((packed));

union sw_dati_dphy
{
    u16 dummy16;
    struct
    {
        unsigned int : 4;
        unsigned int reg_sw_dati_dphy_ch3_bit : 8;
        unsigned int reg_en_sw_dati_dphy_ch3_bit : 1;
        unsigned int : 1;
        unsigned int reg_sw_hsrx_en_ch3 : 1;
        unsigned int reg_en_sw_hsrx_en_ch3 : 1;
    } __attribute__((packed)) sw_dati_dphy_4lane __attribute__((aligned(1)));
    struct
    {
        unsigned int reg_ds_pol_ch3 : 1;
        unsigned int : 14;
        unsigned int reg_ch3_hs_ml_swap : 1;
    } __attribute__((packed)) sw_dati_dphy_2lane __attribute__((aligned(1)));
} __attribute__((packed));

typedef struct
{
    unsigned int reg_sw_rstz : 1;
    unsigned int reg_en_gate_clk_ns : 1;
    unsigned int reg_clk4p5_diven : 1;
    unsigned int reg_en_ldo_tst : 1;
    unsigned int reg_ldo_vset : 2;
    unsigned int reg_pd_ldo : 1;
    union en_sw_lpcd en_sw_lpcd_u;
    unsigned int : 16;
    unsigned int reg_pd_ib_dphy : 1;
    unsigned int reg_pd_dphy : 1;
    unsigned int reg_hsrx_pre_test : 2;
    unsigned int reg_rxclk_dly : 3;
    unsigned int reg_rxclk_skewen : 1;
    unsigned int reg_lpref_test : 2;
    unsigned int reg_trim_rterm : 2;
    unsigned int reg_dis_cd_ulps : 1;
    unsigned int reg_sw_ulps : 1;
    unsigned int reg_en_ulps : 1;
    unsigned int reg_en_pd_ib_dphy_ulps : 1;
    unsigned int : 16;
    union clk_test_ch clk_test_ch_u __attribute__((aligned(1)));
    unsigned int : 16;
    unsigned int reg_sw_dphy_cken : 1;
    unsigned int : 3;
    unsigned int reg_sw_clklane_en : 3;
    unsigned int : 1;
    unsigned int reg_pd_dphy_delay : 8;
    unsigned int : 16;
    unsigned int : 4;
    unsigned int reg_sw_lptx_en0 : 1;
    unsigned int reg_en_sw_lptx_en0 : 1;
    unsigned int reg_sw_lprx_en0 : 1;
    unsigned int reg_en_sw_lprx_en0 : 1;
    unsigned int : 24;
    unsigned int reg_sw_dati_dphy_ch0_bit : 8;
    unsigned int reg_en_sw_dati_dphy_ch0_bit : 1;
    unsigned int : 1;
    unsigned int reg_sw_hsrx_en_ch0 : 1;
    unsigned int reg_en_sw_hsrx_en_ch0 : 1;
    unsigned int : 20;
    unsigned int reg_ds_pol_ch0 : 1;
    unsigned int reg_en_sw_ch0_lanesel : 1;
    unsigned int reg_sw_ch0_lanesel : 2;
    unsigned int : 8;
    unsigned int reg_ch0_dat_sel : 3;
    unsigned int reg_ch0_hs_ml_swap : 1;
    unsigned int : 16;
    unsigned int : 32;
    unsigned int : 4;
    unsigned int reg_sw_lptx_en1 : 1;
    unsigned int reg_en_sw_lptx_en1 : 1;
    unsigned int reg_sw_lprx_en1 : 1;
    unsigned int reg_en_sw_lprx_en1 : 1;
    unsigned int : 24;
    unsigned int reg_sw_dati_dphy_ch1_bit : 8;
    unsigned int reg_en_sw_dati_dphy_ch1_bit : 1;
    unsigned int : 1;
    unsigned int reg_sw_hsrx_en_ch1 : 1;
    unsigned int reg_en_sw_hsrx_en_ch1 : 1;
    unsigned int : 20;
    unsigned int reg_ds_pol_ch1 : 1;
    unsigned int reg_en_sw_ch1_lanesel : 1;
    unsigned int reg_sw_ch1_lanesel : 2;
    unsigned int : 8;
    unsigned int reg_ch1_dat_sel : 3;
    unsigned int reg_ch1_hs_ml_swap : 1;
    unsigned int : 16;
    unsigned int : 32;
    unsigned int : 4;
    unsigned int reg_sw_lptx_en2 : 1;
    unsigned int reg_en_sw_lptx_en2 : 1;
    unsigned int reg_sw_lprx_en2 : 1;
    unsigned int reg_en_sw_lprx_en2 : 1;
    unsigned int : 24;
    unsigned int reg_sw_dati_dphy_ch2_bit : 8;
    unsigned int reg_en_sw_dati_dphy_ch2_bit : 1;
    unsigned int : 1;
    unsigned int reg_sw_hsrx_en_ch2 : 1;
    unsigned int reg_en_sw_hsrx_en_ch2 : 1;
    unsigned int : 20;
    unsigned int reg_ds_pol_ch2 : 1;
    unsigned int reg_en_sw_ch2_lanesel : 1;
    unsigned int reg_sw_ch2_lanesel : 2;
    unsigned int : 8;
    unsigned int reg_ch2_dat_sel : 3;
    unsigned int reg_ch2_hs_ml_swap : 1;
    unsigned int : 16;
    unsigned int reg_lp_cdn : 6;
    unsigned int : 2;
    unsigned int reg_lp_cdp : 6;
    unsigned int : 16;
    union ana_lp_rx ana_lp_rx_u __attribute__((aligned(1)));
    unsigned int : 16;
    unsigned int reg_hsrx_2lane_dout0 : 8;
    unsigned int reg_hsrx_2lane_dout1 : 8;
    unsigned int : 16;
    unsigned int reg_hsrx_2lane_dout2 : 8;
    unsigned int reg_hsrx_2lane_dout3 : 8;
    unsigned int : 16;
    union ana_debug_bus ana_debug_bus_u __attribute__((aligned(1)));
    unsigned int : 16;
    unsigned int reg_testbit : 16;
    unsigned int : 16;
    unsigned int reg_dummy1 : 16;
    unsigned int : 16;
    unsigned int reg_csi_rx_clk_skip_ns : 8;
    unsigned int reg_csi_rx_data_skip_ns : 8;
    unsigned int : 16;
    unsigned int : 32;
    unsigned int reg_ckg_rx_hs_short : 4;
    unsigned int reg_ckg_rx_hs_nor : 4;
    unsigned int reg_ckg_bist_tx : 8;
    unsigned int : 16;
    union ckg_rx_lp_clk ckg_rx_lp_clk_u __attribute__((aligned(1)));
    unsigned int : 16;
    unsigned int reg_d0_bist_lock : 1;
    unsigned int reg_d0_bist_pass : 1;
    unsigned int reg_d0_bist_fail : 1;
    unsigned int : 1;
    unsigned int reg_d1_bist_lock : 1;
    unsigned int reg_d1_bist_pass : 1;
    unsigned int reg_d1_bist_fail : 1;
    unsigned int reg_d2_bist_lock : 1;
    unsigned int reg_d2_bist_pass : 1;
    unsigned int reg_d2_bist_fail : 1;
    unsigned int reg_d3_bist_lock : 1;
    unsigned int reg_d3_bist_pass : 1;
    unsigned int reg_d3_bist_fail : 1;
    unsigned int reg_hs_bist_clk_en : 1;
    unsigned int reg_hs_bist_data_en : 1;
    unsigned int reg_hs_bist_en : 1;
    unsigned int : 16;
    unsigned int reg_auto_skip_en : 1;
    unsigned int reg_ofs_add : 1;
    unsigned int reg_osh_decode_err_clr : 1;
    unsigned int : 3;
    unsigned int reg_dphy_lp_bist_mode : 1;
    unsigned int reg_dphy_lp_bist_en : 1;
    unsigned int reg_dphy_lp_bist_sw_pat : 8;
    unsigned int : 16;
    union sw_lpcd sw_lpcd_u __attribute__((aligned(1)));
    unsigned int : 16;
    union lptx_rx_en3_2lane lptx_rx_en3_2laneu __attribute__((aligned(1)));
    unsigned int : 16;
    union lptx_rx_en3_4lane lptx_rx_en3_4lane_u __attribute__((aligned(1)));
    unsigned int : 16;
    union sw_dati_dphy sw_dati_dphy_u __attribute__((aligned(1)));
    unsigned int : 16;
    unsigned int reg_ds_pol_ch3 : 1;
    unsigned int reg_en_sw_ch3_lanesel : 1;
    unsigned int reg_sw_ch3_lanesel : 2;
    unsigned int : 8;
    unsigned int reg_ch3_dat_sel : 3;
    unsigned int reg_ch3_hs_ml_swap : 1;
    unsigned int : 16;
    unsigned int : 4;
    unsigned int reg_sw_lptx_en4 : 1;
    unsigned int reg_en_sw_lptx_en4 : 1;
    unsigned int reg_sw_lprx_en4 : 1;
    unsigned int reg_en_sw_lprx_en4 : 1;
    unsigned int : 24;
    unsigned int reg_sw_dati_dphy_ch4_bit : 8;
    unsigned int reg_en_sw_dati_dphy_ch4_bit : 1;
    unsigned int : 1;
    unsigned int reg_sw_hsrx_en_ch4 : 1;
    unsigned int reg_en_sw_hsrx_en_ch4 : 1;
    unsigned int : 20;
    unsigned int reg_ds_pol_ch4 : 1;
    unsigned int reg_en_sw_ch4_lanesel : 1;
    unsigned int reg_sw_ch4_lanesel : 2;
    unsigned int : 8;
    unsigned int reg_ch4_dat_sel : 3;
    unsigned int reg_ch4_hs_ml_swap : 1;
    unsigned int : 16;
    unsigned int reg_dmux_clear : 1;
    unsigned int reg_dmux_clear_en : 1;
    unsigned int : 30;
    unsigned int : 4;
    unsigned int reg_sw_lptx_en5 : 1;
    unsigned int reg_en_sw_lptx_en5 : 1;
    unsigned int reg_sw_lprx_en5 : 1;
    unsigned int reg_en_sw_lprx_en5 : 1;
    unsigned int : 24;
    unsigned int reg_sw_dati_dphy_ch5_bit : 8;
    unsigned int reg_en_sw_dati_dphy_ch5_bit : 1;
    unsigned int : 1;
    unsigned int reg_sw_hsrx_en_ch5 : 1;
    unsigned int reg_en_sw_hsrx_en_ch5 : 1;
    unsigned int : 20;
    unsigned int reg_ds_pol_ch5 : 1;
    unsigned int reg_en_sw_ch5_lanesel : 1;
    unsigned int reg_sw_ch5_lanesel : 2;
    unsigned int : 8;
    unsigned int reg_ch5_dat_sel : 3;
    unsigned int reg_ch5_hs_ml_swap : 1;
    unsigned int : 16;
    unsigned int reg_hsrx_4lane_dout0 : 8;
    unsigned int reg_hsrx_4lane_dout1 : 8;
    unsigned int : 16;
    unsigned int reg_hsrx_4lane_dout2 : 8;
    unsigned int reg_hsrx_4lane_dout3 : 8;
    unsigned int : 16;
    unsigned int reg_hsrx_4lane_dout4 : 8;
    unsigned int reg_hsrx_dout5 : 8;
    unsigned int : 16;
    unsigned int reg_clk_rx_hs_mcg_disable : 1;
    unsigned int : 3;
    unsigned int reg_sw_clk_rx_hs_mcg_en : 1;
    unsigned int : 3;
    unsigned int reg_clk_rx_hs_mcg_end_mode : 1;
    unsigned int : 23;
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
    unsigned int : 32;
    unsigned int : 32;
} __attribute__((packed)) DPHYAnaCommon_t;

#endif
