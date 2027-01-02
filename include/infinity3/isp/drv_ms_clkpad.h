#ifndef _DRV_MS_CLKPAD_H_
#define _DRV_MS_CLKPAD_H_

#include "reg_packed.h"
#include "platform_regs.h"
#include "MsTypes.h"

typedef enum
{
    ISP_SR_PWDN_0 = 0,
    ISP_SR_PWDN_1 = 1,
    ISP_SR_PWDN_2 = 2,
} ISP_SR_PWDN;

typedef enum
{
    ISP_SR_RST_0 = 0,
    ISP_SR_RST_1 = 1,
    ISP_SR_RST_2 = 2,
} ISP_SR_RST;

typedef enum
{
    ISP_SR_LEVEL_LOW = 0,
    ISP_SR_LEVEL_HIGH = 1,
} ISP_SR_LEVEL;

typedef enum
{
    BOARD_DATAPIN_0TO9 = 0,
    BOARD_DATAPIN_2TO9 = 1,
    BOARD_DATAPIN_0TO7 = 2,
} BOARD_DATAPIN_CFG;

typedef enum
{
    CAM_STS_POWER_OFF = 0,
    CAM_STS_POWER_ON = 1,
    CAM_STS_POWER_DOWN = 2,
} CAMSENSOR_STATE;

typedef enum
{
    TCAP_INIT_TO_FIRST_FRAME = 0,
    TCAP_PREVIEW_TO_FIRST_FRAME = 1,
    TCAP_CAPTURE_TO_FRIST_FRAME = 2,
    TCAP_AE_SETTING = 3,
    TCAP_AWB_SETTING = 4,
    TCAP_AF_SETTING = 5,
    TCAP_EFFECT_SETTING = 6,
    TCAP_GENERAL = 7,
    TCAP_END = 8,
} ISP_TCAP;

typedef struct
{
    BOARD_DATAPIN_CFG data_pin;
    bool share_rst_pin;
    bool pm_enable;
    CAMSENSOR_STATE pm_state;
    int libidx[8];
    unsigned long long tcap[8];
} ISP_BOARD_CFG;

typedef struct
{
    u32 reg_csimac_00 : 32;
    u32 reg_csimac_01 : 32;
    u32 reg_csimac_02 : 32;
    u32 reg_csimac_03 : 32;
    u32 reg_csimac_04 : 32;
    u32 reg_csimac_05 : 32;
    u32 reg_csimac_06 : 32;
    u32 reg_csimac_07 : 32;
    u32 reg_csimac_08 : 32;
    u32 reg_csimac_09 : 32;
    u32 reg_csimac_0A : 32;
    u32 reg_csimac_0B : 32;
    u32 reg_csimac_0C : 32;
    u32 reg_csimac_0D : 32;
    u32 reg_csimac_0E : 32;
    u32 reg_csimac_0F : 32;
    u32 reg_csimac_10 : 32;
    u32 reg_csimac_11 : 32;
    u32 reg_csimac_12 : 32;
    u32 reg_csimac_13 : 32;
    u32 reg_csimac_14 : 32;
    u32 reg_csimac_15 : 32;
    u32 reg_csimac_16 : 32;
    u32 reg_csimac_17 : 32;
    u32 reg_csimac_18 : 32;
    u32 reg_csimac_19 : 32;
    u32 reg_csimac_1A : 32;
    u32 reg_csimac_1B : 32;
    u32 reg_csimac_1C : 32;
    u32 reg_csimac_1D : 32;
    u32 reg_csimac_1E : 32;
    u32 reg_csimac_1F : 32;
    u32 reg_csimac_20 : 32;
    u32 reg_csimac_21 : 32;
    u32 reg_csimac_22 : 32;
    u32 reg_csimac_23 : 32;
    u32 reg_csimac_24 : 32;
    u32 reg_csimac_25 : 32;
    u32 reg_csimac_26 : 32;
    u32 reg_csimac_27 : 32;
    u32 reg_csimac_28 : 32;
    u32 reg_csimac_29 : 32;
    u32 reg_csimac_2A : 32;
    u32 reg_csimac_2B : 32;
    u32 reg_csimac_2C : 32;
    u32 reg_csimac_2D : 32;
    u32 reg_csimac_2E : 32;
    u32 reg_csimac_2F : 32;
    u32 reg_csimac_30 : 32;
    u32 reg_csimac_31 : 32;
    u32 reg_csimac_32 : 32;
    u32 reg_csimac_33 : 32;
    u32 reg_csimac_34 : 32;
    u32 reg_csimac_35 : 32;
    u32 reg_csimac_36 : 32;
    u32 reg_csimac_37 : 32;
    u32 reg_csimac_38 : 32;
    u32 reg_csimac_39 : 32;
    u32 reg_csimac_3A : 32;
    u32 reg_csimac_3B : 32;
    u32 reg_csimac_3C : 32;
    u32 reg_csimac_3D : 32;
    u32 reg_csimac_3E : 32;
    u32 reg_csimac_3F : 32;
    u32 reg_csimac_40 : 32;
    u32 reg_csimac_41 : 32;
    u32 reg_csimac_42 : 32;
    u32 reg_csimac_43 : 32;
    u32 reg_csimac_44 : 32;
    u32 reg_csimac_45 : 32;
    u32 reg_csimac_46 : 32;
    u32 reg_csimac_47 : 32;
    u32 reg_csimac_48 : 32;
    u32 reg_csimac_49 : 32;
    u32 reg_csimac_4A : 32;
    u32 reg_csimac_4B : 32;
    u32 reg_csimac_4C : 32;
    u32 reg_csimac_4D : 32;
    u32 reg_csimac_4E : 32;
    u32 reg_csimac_4F : 32;
    u32 reg_csimac_50 : 32;
    u32 reg_csimac_51 : 32;
    u32 reg_csimac_52 : 32;
    u32 reg_csimac_53 : 32;
    u32 reg_csimac_54 : 32;
    u32 reg_csimac_55 : 32;
    u32 reg_csimac_56 : 32;
    u32 reg_csimac_57 : 32;
    u32 reg_csimac_58 : 32;
    u32 reg_csimac_59 : 32;
    u32 reg_csimac_5A : 32;
    u32 reg_csimac_5B : 32;
    u32 reg_csimac_5C : 32;
    u32 reg_csimac_5D : 32;
    u32 reg_csimac_5E : 32;
    u32 reg_csimac_5F : 32;
} REG_PACKED csimac_cfg_t;

typedef struct
{
    u32 reg_csidphy_00 : 32;
    u32 reg_csidphy_01 : 32;
    u32 reg_csidphy_02 : 32;
    u32 reg_csidphy_03 : 32;
    u32 reg_csidphy_04 : 32;
    u32 reg_csidphy_05 : 32;
    u32 reg_csidphy_06 : 32;
    u32 reg_csidphy_07 : 32;
    u32 reg_csidphy_08 : 32;
    u32 reg_csidphy_09 : 32;
    u32 reg_csidphy_0A : 32;
    u32 reg_csidphy_0B : 32;
    u32 reg_csidphy_0C : 32;
    u32 reg_csidphy_0D : 32;
    u32 reg_csidphy_0E : 32;
    u32 reg_csidphy_0F : 32;
    u32 reg_csidphy_10 : 32;
    u32 reg_csidphy_11 : 32;
    u32 reg_csidphy_12 : 32;
    u32 reg_csidphy_13 : 32;
    u32 reg_csidphy_14 : 32;
    u32 reg_csidphy_15 : 32;
    u32 reg_csidphy_16 : 32;
    u32 reg_csidphy_17 : 32;
    u32 reg_csidphy_18 : 32;
    u32 reg_csidphy_19 : 32;
    u32 reg_csidphy_1A : 32;
    u32 reg_csidphy_1B : 32;
    u32 reg_csidphy_1C : 32;
    u32 reg_csidphy_1D : 32;
    u32 reg_csidphy_1E : 32;
    u32 reg_csidphy_1F : 32;
    u32 reg_csidphy_20 : 32;
    u32 reg_csidphy_21 : 32;
    u32 reg_csidphy_22 : 32;
    u32 reg_csidphy_23 : 32;
    u32 reg_csidphy_24 : 32;
    u32 reg_csidphy_25 : 32;
    u32 reg_csidphy_26 : 32;
    u32 reg_csidphy_27 : 32;
    u32 reg_csidphy_28 : 32;
    u32 reg_csidphy_29 : 32;
    u32 reg_csidphy_2A : 32;
    u32 reg_csidphy_2B : 32;
    u32 reg_csidphy_2C : 32;
    u32 reg_csidphy_2D : 32;
    u32 reg_csidphy_2E : 32;
    u32 reg_csidphy_2F : 32;
    u32 reg_csidphy_30 : 32;
    u32 reg_csidphy_31 : 32;
    u32 reg_csidphy_32 : 32;
    u32 reg_csidphy_33 : 32;
    u32 reg_csidphy_34 : 32;
    u32 reg_csidphy_35 : 32;
    u32 reg_csidphy_36 : 32;
    u32 reg_csidphy_37 : 32;
    u32 reg_csidphy_38 : 32;
    u32 reg_csidphy_39 : 32;
    u32 reg_csidphy_3A : 32;
    u32 reg_csidphy_3B : 32;
    u32 reg_csidphy_3C : 32;
    u32 reg_csidphy_3D : 32;
    u32 reg_csidphy_3E : 32;
    u32 reg_csidphy_3F : 32;
    u32 reg_csidphy_40 : 32;
    u32 reg_csidphy_41 : 32;
    u32 reg_csidphy_42 : 32;
    u32 reg_csidphy_43 : 32;
    u32 reg_csidphy_44 : 32;
    u32 reg_csidphy_45 : 32;
    u32 reg_csidphy_46 : 32;
    u32 reg_csidphy_47 : 32;
    u32 reg_csidphy_48 : 32;
    u32 reg_csidphy_49 : 32;
    u32 reg_csidphy_4A : 32;
    u32 reg_csidphy_4B : 32;
    u32 reg_csidphy_4C : 32;
    u32 reg_csidphy_4D : 32;
    u32 reg_csidphy_4E : 32;
    u32 reg_csidphy_4F : 32;
    u32 reg_csidphy_50 : 32;
    u32 reg_csidphy_51 : 32;
    u32 reg_csidphy_52 : 32;
    u32 reg_csidphy_53 : 32;
    u32 reg_csidphy_54 : 32;
    u32 reg_csidphy_55 : 32;
    u32 reg_csidphy_56 : 32;
    u32 reg_csidphy_57 : 32;
    u32 reg_csidphy_58 : 32;
    u32 reg_csidphy_59 : 32;
    u32 reg_csidphy_5A : 32;
    u32 reg_csidphy_5B : 32;
    u32 reg_csidphy_5C : 32;
    u32 reg_csidphy_5D : 32;
    u32 reg_csidphy_5E : 32;
    u32 reg_csidphy_5F : 32;
} REG_PACKED csidphy_cfg_t;

typedef enum
{
    SR_VOL_OFF = 0,
    SR_VOL_1_8 = 1,
    SR_VOL_2_8 = 2,
} SR_VOL;

typedef enum
{
    ISP_I2C_OFF = 0,
    ISP_I2C_0 = 1,
    ISP_I2C_1 = 2,
    ISP_I2C_EXTERNAL_0 = 3,
    ISP_I2C_EXTERNAL_1 = 4,
} ISP_I2C;

typedef enum
{
    ISP_CLK_123P4M = 0,
    ISP_CLK_86P4M = 1,
    ISP_CLK_72M = 2,
    ISP_CLK_54M = 3,
    ISP_CLK_144M = 4,
    ISP_CLK_OFF = 5,
} ISP_CLK;

typedef enum
{
    CSI_CLK_108M = 0,
    CSI_CLK_86M = 1,
    CSI_CLK_144M = 2,
    CSI_CLK_172M = 3,
    CSI_CLK_216M = 4,
    CSI_CLK_288M = 5,
} CSI_CLK;

void Set_SR_MCLK(u8, u8);
void Set_SR_PCLK(u8);
void Select_SR_I2CPad(u8);
void Select_SR_IOPad(SR_PAD_CFG);
void Set_ISP_Clk(ISP_CLK);
void Set_ISP_Clk_Invert();
void Set_ISP_Pwr(bool);
void Set_csi_if(bool, CSI_CLK);
void Set_csi_clk_data_skip(u8, u8);
void Set_csi_sot_clk_data_skip(u8, u8);
void Set_csi_lane(u16);
void Set_csi_vc0_hs_mode(u16);
void Set_csi_long_packet(u64);

#endif
