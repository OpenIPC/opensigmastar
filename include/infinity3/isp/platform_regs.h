#ifndef _PLATFORM_REGS_H_
#define _PLATFORM_REGS_H_

#include "MsTypes.h"

typedef struct
{
    u32 reg_ckg_aesdma : 5;
    u32 : 3;
    u32 reg_ckg_icp_en : 1;
    u32 reg_ckg_icp_invert : 1;
    u32 reg_ckg_icp : 3;
    u32 : 19;
} clk_isp;

typedef struct
{
    u32 reg_ckg_ns : 4;
    u32 : 28;
    u32 reg_ckg_csi_mac : 5;
    u32 : 3;
    u32 reg_ckg_mac_lptx : 5;
    u32 : 19;
} clk_mac;

typedef struct
{
    u32 reg_ckg_sr_disable_clock : 1;
    u32 reg_ckg_sr_invert_clock : 1;
    u32 reg_ckg_sr_select_clock_source : 2;
    u32 : 4;
    u32 reg_ckg_sr_mclk_disable_clock : 1;
    u32 reg_ckg_sr_mclk_invert_clock : 1;
    u32 reg_ckg_sr_mclk_select_clock_source : 3;
    u32 : 19;
} clk_sensor;

typedef enum
{
    SR_PAD_CFG_1 = 1,
    SR_PAD_CFG_2 = 2,
    SR_PAD_CFG_3 = 3,
    SR_PAD_CFG_10BITS = 4,
    SR_PAD_CFG_4 = 4,
    SR_PAD_CFG_12BITS = 5,
    SR_PAD_CFG_5 = 5,
    SR_PAD_CFG_6 = 6,
} SR_PAD_CFG;

typedef struct
{
    u32 reg_sr_mode : 3;
    u32 : 1;
    u32 reg_sr_i2c_mode : 2;
    u32 : 26;
} chiptop_sensor_mode;

typedef struct
{
    u32 reg_sr_ie : 6;
    u32 : 26;
    u32 reg_sr_pe : 6;
    u32 : 26;
    u32 reg_sr_ps : 6;
    u32 : 26;
} chiptop_sensor_pad_control;

#endif
