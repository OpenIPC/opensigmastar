#define _HAL_PNL_C_

#include "cam_os_wrapper.h"
#include "../../../drv/pnl/inc/drv_pnl_os.h"
#include "../../pub/pnl_debug.h"
#include "../inc/hal_pnl_util.h"
#include "../../pub/hal_pnl_st.h"
#include "../inc/hal_pnl_lpll_tbl.h"
#include "../../../drv/pnl/inc/drv_pnl_ctx.h"

#define REG_LPLL_BASE                    0x103300UL
#define REG_DISP_LPLL_BASE               0x103700UL
#define REG_CHIPTOP_BASE                 0x101E00UL
#define REG_CLKGEN_BASE                  0x103800UL
#define REG_PADTOP_BASE                  0x103C00UL
#define REG_DISP_TOP_0_BASE              0x115000UL
#define REG_DISP_TOP_OP2_0_BASE          0x115100UL
#define REG_DISP_TOP_1_BASE              0x116000UL
#define REG_DISP_TOP_OP2_1_BASE          0x116100UL
#define REG_DPHY_BASE                    0x153500UL
#define REG_LCD_BASE                     0x115400UL
#define REG_LCD_MISC_BASE                0x115600UL
#define REG_PM_TOP_BASE                  0x001E00UL
#define REG_CHIPTOP_09_L                 (REG_CHIPTOP_BASE + 0x12)
#define REG_CHIPTOP_0D_L                 (REG_CHIPTOP_BASE + 0x1A)
#define REG_CHIPTOP_0F_L                 (REG_CHIPTOP_BASE + 0x1E)
#define REG_CHIPTOP_38_L                 (REG_CHIPTOP_BASE + 0x70)
#define REG_CHIPTOP_39_L                 (REG_CHIPTOP_BASE + 0x72)
#define REG_CHIPTOP_3A_L                 (REG_CHIPTOP_BASE + 0x74)
#define REG_CHIPTOP_3B_L                 (REG_CHIPTOP_BASE + 0x76)
#define REG_CHIPTOP_3C_L                 (REG_CHIPTOP_BASE + 0x78)
#define REG_CHIPTOP_3D_L                 (REG_CHIPTOP_BASE + 0x7A)
#define REG_CHIPTOP_3E_L                 (REG_CHIPTOP_BASE + 0x7C)
#define REG_CHIPTOP_3F_L                 (REG_CHIPTOP_BASE + 0x7E)
#define REG_CHIPTOP_50_L                 (REG_CHIPTOP_BASE + 0xA0)
#define REG_LPLL_44_L                    (REG_LPLL_BASE + 0x88)
#define REG_LPLL_48_L                    (REG_LPLL_BASE + 0x90)
#define REG_LPLL_49_L                    (REG_LPLL_BASE + 0x92)
#define REG_DISP_LPLL_48_L               (REG_DISP_LPLL_BASE + 0x90)
#define REG_DISP_LPLL_49_L               (REG_DISP_LPLL_BASE + 0x92)
#define REG_LPLL_4E_L                    (REG_LPLL_BASE + 0x9C)
#define REG_LPLL_4F_L                    (REG_LPLL_BASE + 0x9E)
#define REG_CLKGEN_5E_L                  (REG_CLKGEN_BASE + 0xBC)
#define REG_DISP_TOP_0_00_L              (REG_DISP_TOP_0_BASE + 0x00)
#define REG_DISP_TOP_0_25_L              (REG_DISP_TOP_0_BASE + 0x4A)
#define REG_DISP_TOP_0_32_L              (REG_DISP_TOP_0_BASE + 0x64)
#define REG_DISP_TOP_OP2_0_10_L          (REG_DISP_TOP_OP2_0_BASE + 0x20)
#define REG_DISP_TOP_OP2_0_11_L          (REG_DISP_TOP_OP2_0_BASE + 0x22)
#define REG_DISP_TOP_OP2_0_12_L          (REG_DISP_TOP_OP2_0_BASE + 0x24)
#define REG_DISP_TOP_OP2_0_13_L          (REG_DISP_TOP_OP2_0_BASE + 0x26)
#define REG_DISP_TOP_OP2_0_14_L          (REG_DISP_TOP_OP2_0_BASE + 0x28)
#define REG_DISP_TOP_OP2_0_15_L          (REG_DISP_TOP_OP2_0_BASE + 0x2A)
#define REG_DISP_TOP_OP2_0_16_L          (REG_DISP_TOP_OP2_0_BASE + 0x2C)
#define REG_DISP_TOP_OP2_0_17_L          (REG_DISP_TOP_OP2_0_BASE + 0x2E)
#define REG_DISP_TOP_OP2_0_18_L          (REG_DISP_TOP_OP2_0_BASE + 0x30)
#define REG_DISP_TOP_OP2_0_19_L          (REG_DISP_TOP_OP2_0_BASE + 0x32)
#define REG_DISP_TOP_OP2_0_1A_L          (REG_DISP_TOP_OP2_0_BASE + 0x34)
#define REG_DISP_TOP_OP2_0_1C_L          (REG_DISP_TOP_OP2_0_BASE + 0x38)
#define REG_DISP_TOP_OP2_0_1D_L          (REG_DISP_TOP_OP2_0_BASE + 0x3A)
#define REG_DISP_TOP_OP2_0_1E_L          (REG_DISP_TOP_OP2_0_BASE + 0x3C)
#define REG_DISP_TOP_OP2_0_1F_L          (REG_DISP_TOP_OP2_0_BASE + 0x3E)
#define REG_DISP_TOP_OP2_0_20_L          (REG_DISP_TOP_OP2_0_BASE + 0x40)
#define REG_DISP_TOP_OP2_0_21_L          (REG_DISP_TOP_OP2_0_BASE + 0x42)
#define REG_DISP_TOP_OP2_0_22_L          (REG_DISP_TOP_OP2_0_BASE + 0x44)
#define REG_DISP_TOP_OP2_0_23_L          (REG_DISP_TOP_OP2_0_BASE + 0x46)
#define REG_DISP_TOP_OP2_0_24_L          (REG_DISP_TOP_OP2_0_BASE + 0x48)
#define REG_DISP_TOP_OP2_0_27_L          (REG_DISP_TOP_OP2_0_BASE + 0x4E)
#define REG_DISP_TOP_OP2_0_28_L          (REG_DISP_TOP_OP2_0_BASE + 0x50)
#define REG_DISP_TOP_OP2_0_29_L          (REG_DISP_TOP_OP2_0_BASE + 0x52)
#define REG_DISP_TOP_OP2_0_2A_L          (REG_DISP_TOP_OP2_0_BASE + 0x54)
#define REG_DISP_TOP_OP2_0_76_L          (REG_DISP_TOP_OP2_0_BASE + 0xEC)
#define REG_DISP_TOP_OP2_0_7E_L          (REG_DISP_TOP_OP2_0_BASE + 0xFC)
#define REG_DISP_TOP_1_00_L              (REG_DISP_TOP_1_BASE + 0x00)
#define REG_DISP_TOP_OP2_1_10_L          (REG_DISP_TOP_OP2_1_BASE + 0x20)
#define REG_DISP_TOP_OP2_1_11_L          (REG_DISP_TOP_OP2_1_BASE + 0x22)
#define REG_DISP_TOP_OP2_1_12_L          (REG_DISP_TOP_OP2_1_BASE + 0x24)
#define REG_DISP_TOP_OP2_1_13_L          (REG_DISP_TOP_OP2_1_BASE + 0x26)
#define REG_DISP_TOP_OP2_1_14_L          (REG_DISP_TOP_OP2_1_BASE + 0x28)
#define REG_DISP_TOP_OP2_1_15_L          (REG_DISP_TOP_OP2_1_BASE + 0x2A)
#define REG_DISP_TOP_OP2_1_16_L          (REG_DISP_TOP_OP2_1_BASE + 0x2C)
#define REG_DISP_TOP_OP2_1_17_L          (REG_DISP_TOP_OP2_1_BASE + 0x2E)
#define REG_DISP_TOP_OP2_1_18_L          (REG_DISP_TOP_OP2_1_BASE + 0x30)
#define REG_DISP_TOP_OP2_1_19_L          (REG_DISP_TOP_OP2_1_BASE + 0x32)
#define REG_DISP_TOP_OP2_1_1A_L          (REG_DISP_TOP_OP2_1_BASE + 0x34)
#define REG_DISP_TOP_OP2_1_1C_L          (REG_DISP_TOP_OP2_1_BASE + 0x38)
#define REG_DISP_TOP_OP2_1_1D_L          (REG_DISP_TOP_OP2_1_BASE + 0x3A)
#define REG_DISP_TOP_OP2_1_1E_L          (REG_DISP_TOP_OP2_1_BASE + 0x3C)
#define REG_DISP_TOP_OP2_1_1F_L          (REG_DISP_TOP_OP2_1_BASE + 0x3E)
#define REG_DISP_TOP_OP2_1_20_L          (REG_DISP_TOP_OP2_1_BASE + 0x40)
#define REG_DISP_TOP_OP2_1_21_L          (REG_DISP_TOP_OP2_1_BASE + 0x42)
#define REG_DISP_TOP_OP2_1_22_L          (REG_DISP_TOP_OP2_1_BASE + 0x44)
#define REG_DISP_TOP_OP2_1_76_L          (REG_DISP_TOP_OP2_1_BASE + 0xEC)
#define REG_DISP_TOP_OP2_1_7E_L          (REG_DISP_TOP_OP2_1_BASE + 0xFC)
#define REG_DPHY_00_L                    (REG_DPHY_BASE + 0x00)
#define REG_DPHY_01_L                    (REG_DPHY_BASE + 0x02)
#define REG_DPHY_03_L                    (REG_DPHY_BASE + 0x06)
#define REG_DPHY_04_L                    (REG_DPHY_BASE + 0x08)
#define REG_DPHY_06_L                    (REG_DPHY_BASE + 0x0C)
#define REG_DPHY_08_L                    (REG_DPHY_BASE + 0x10)
#define REG_DPHY_0A_L                    (REG_DPHY_BASE + 0x14)
#define REG_DPHY_0C_L                    (REG_DPHY_BASE + 0x18)
#define REG_DPHY_0E_L                    (REG_DPHY_BASE + 0x1C)
#define REG_DPHY_14_L                    (REG_DPHY_BASE + 0x28)
#define REG_DPHY_1C_L                    (REG_DPHY_BASE + 0x38)
#define REG_DPHY_1D_L                    (REG_DPHY_BASE + 0x3A)
#define REG_DPHY_20_L                    (REG_DPHY_BASE + 0x40)
#define REG_DPHY_22_L                    (REG_DPHY_BASE + 0x44)
#define REG_DPHY_23_L                    (REG_DPHY_BASE + 0x46)
#define REG_DPHY_25_L                    (REG_DPHY_BASE + 0x4A)
#define REG_DPHY_35_L                    (REG_DPHY_BASE + 0x6A)
#define REG_PM_TOP_67_L                  (REG_PM_TOP_BASE + 0xCE)
#define REG_LCD_00_L                     (REG_LCD_BASE + 0x00)
#define REG_LCD_08_L                     (REG_LCD_BASE + 0x10)
#define REG_LCD_0B_L                     (REG_LCD_BASE + 0x16)
#define REG_LCD_0D_L                     (REG_LCD_BASE + 0x1A)
#define REG_LCD_10_L                     (REG_LCD_BASE + 0x20)
#define REG_LCD_12_L                     (REG_LCD_BASE + 0x24)
#define REG_LCD_13_L                     (REG_LCD_BASE + 0x26)
#define REG_LCD_14_L                     (REG_LCD_BASE + 0x28)
#define REG_LCD_15_L                     (REG_LCD_BASE + 0x2A)
#define REG_LCD_16_L                     (REG_LCD_BASE + 0x2C)
#define REG_LCD_18_L                     (REG_LCD_BASE + 0x30)
#define REG_LCD_19_L                     (REG_LCD_BASE + 0x32)
#define REG_LCD_1B_L                     (REG_LCD_BASE + 0x36)
#define REG_LCD_24_L                     (REG_LCD_BASE + 0x48)
#define REG_LCD_25_L                     (REG_LCD_BASE + 0x4A)
#define REG_LCD_38_L                     (REG_LCD_BASE + 0x70)
#define REG_LCD_39_L                     (REG_LCD_BASE + 0x72)
#define REG_LCD_3A_L                     (REG_LCD_BASE + 0x74)
#define REG_LCD_3C_L                     (REG_LCD_BASE + 0x78)
#define REG_LCD_40_L                     (REG_LCD_BASE + 0x80)
#define REG_LCD_41_L                     (REG_LCD_BASE + 0x82)
#define REG_LCD_42_L                     (REG_LCD_BASE + 0x84)
#define REG_LCD_43_L                     (REG_LCD_BASE + 0x86)
#define REG_LCD_44_L                     (REG_LCD_BASE + 0x88)
#define REG_LCD_45_L                     (REG_LCD_BASE + 0x8A)
#define REG_LCD_46_L                     (REG_LCD_BASE + 0x8C)
#define REG_LCD_47_L                     (REG_LCD_BASE + 0x8E)
#define REG_LCD_48_L                     (REG_LCD_BASE + 0x90)
#define REG_LCD_49_L                     (REG_LCD_BASE + 0x92)
#define REG_LCD_4A_L                     (REG_LCD_BASE + 0x94)
#define REG_LCD_4B_L                     (REG_LCD_BASE + 0x96)
#define REG_LCD_4C_L                     (REG_LCD_BASE + 0x98)
#define REG_LCD_4D_L                     (REG_LCD_BASE + 0x9A)
#define REG_LCD_4E_L                     (REG_LCD_BASE + 0x9C)
#define REG_LCD_50_L                     (REG_LCD_BASE + 0xA0)
#define REG_LCD_51_L                     (REG_LCD_BASE + 0xA2)
#define REG_LCD_52_L                     (REG_LCD_BASE + 0xA4)
#define REG_LCD_58_L                     (REG_LCD_BASE + 0xB0)
#define REG_LCD_5A_L                     (REG_LCD_BASE + 0xB4)
#define REG_LCD_5C_L                     (REG_LCD_BASE + 0xB8)
#define REG_LCD_5E_L                     (REG_LCD_BASE + 0xBC)
#define REG_LCD_60_L                     (REG_LCD_BASE + 0xC0)
#define REG_LCD_MISC_23_L                (REG_LCD_MISC_BASE + 0x46)
#define REG_LCD_MISC_32_L                (REG_LCD_MISC_BASE + 0x64)
#define REG_PADTOP_60_L                  (REG_PADTOP_BASE + 0xC0)
#define REG_PADTOP_6C_L                  (REG_PADTOP_BASE + 0xD8)
#define REG_PADTOP_72_L                  (REG_PADTOP_BASE + 0xE4)
#define REG_PADTOP_74_L                  (REG_PADTOP_BASE + 0xE8)
#define REG_PADTOP_78_L                  (REG_PADTOP_BASE + 0xF0)
#define _PNLBIT(_bit_)                   (1 << (_bit_))
#define PNL_BITS(_bits_, _val_)          ((_PNLBIT(((1)?_bits_)+1)-_PNLBIT(((0)?_bits_))) & (_val_<<((0)?_bits_)))
#define PNL_BITMASK(_bits_)              (_PNLBIT(((1)?_bits_)+1)-_PNLBIT(((0)?_bits_)))
#define DSI_REG_BASE                     (0x1A3800UL)
#define DSI_CMDQ_BASE                    (0x1A3900UL)
#define REG_DSI_START                    0x0000
#define DSI_DSI_START                    PNL_BIT0
#define REG_DSI_INTSTA                   0x000C
#define DSI_CMD_DONE_INT_FLAG            PNL_BIT1
#define REG_DSI_COM_CON                  0x0010
#define DSI_DPHY_RESET                   PNL_BIT2
#define DSI_DSI_RESET                    PNL_BIT0
#define REG_DSI_MODE_CON                 0x0014
#define DSI_MODE_CON_CMD                 PNL_BITS(1:0,0)
#define DSI_MODE_CON_VID_SYNC_PULSE      PNL_BITS(1:0,1)
#define DSI_MODE_CON_VID_SYNC_EVENT      PNL_BITS(1:0,2)
#define DSI_MODE_CON_BURST               PNL_BITS(1:0,3)
#define DSI_MODE_MASK                    PNL_BITMASK(1:0)
#define REG_DSI_TXRX_CON                 0x0018
#define DSI_MAX_RTN_SIZE                 PNL_BITMASK(15:12)
#define DSI_LANE_NUM                     PNL_BITMASK(5:2)
#define REG_DSI_PSCON                    0x001C
#define DSI_DSI_PS_SEL                   PNL_BITMASK(17:16)
#define DSI_TDSI_PS_WC                   PNL_BITMASK(13:0)
#define REG_DSI_VSA_NL                   0x0020
#define REG_DSI_VBP_NL                   0x0024
#define REG_DSI_VFP_NL                   0x0028
#define REG_DSI_VACT_NL                  0x002C
#define REG_DSI_HSA_WC                   0x0050
#define REG_DSI_HBP_WC                   0x0054
#define REG_DSI_HFP_WC                   0x0058
#define REG_DSI_BLLP_WC                  0x005C
#define REG_DSI_CMDQ_CON                 0x0060
#define DSI_CMDQ_SIZE                    PNL_BITMASK(7:0)
#define REG_DSI_RX_DATA03                0x0074
#define REG_DSI_RX_DATA47                0x0078
#define REG_DSI_RX_DATA8B                0x007C
#define REG_DSI_RX_DATAC                 0x0080
#define REG_DSI_PHY_LCCON                0x0104
#define DSI_LC_HSTX_EN                   PNL_BIT0
#define REG_DSI_PHY_TIMCON0              0x0110
#define REG_DSI_PHY_TIMCON1              0x0114
#define REG_DSI_PHY_TIMCON2              0x0118
#define REG_DSI_PHY_TIMCON3              0x011C
#define REG_DSI_BIST_PATTE_RN            0x0178
#define REG_DSI_BIST_CON                 0x017C
#define DSI_SELF_PAT_MODE                PNL_BIT6

#define CHIP_REVISION_U01   1
#define CHIP_REVISION_U02   2

#define HAL_PNL_MCU_FLAG_DELAY                              0xFFFFFE
#define HAL_PNL_MCU_FLAG_END_OF_TABLE                       0xFFFFFF

#define HAL_PNL_MIPI_DSI_DCS_MAXIMUM_RETURN_PACKET_SIZE     0x37
#define HAL_PNL_MIPI_DSI_DCS_SHORT_PACKET_ID_0              0x05
#define HAL_PNL_MIPI_DSI_DCS_SHORT_PACKET_ID_1              0x15
#define HAL_PNL_MIPI_DSI_DCS_LONG_WRITE_PACKET_ID           0x39
#define HAL_PNL_MIPI_DSI_DCS_READ_PACKET_ID                 0x06

#define HAL_PNL_MIPI_DSI_GERNERIC_SHORT_PACKET_ID_0         0x03
#define HAL_PNL_MIPI_DSI_GERNERIC_SHORT_PACKET_ID_1         0x13
#define HAL_PNL_MIPI_DSI_GERNERIC_LONG_WRITE_PACKET_ID      0x29

#define AS_UINT32(x)    (*(volatile u32 *)((void*)x))
#define ALIGN_TO(x, n)  (((x) + ((n) - 1)) & ~((n) - 1))

#define CLK_MHZ(x)                  (x*1000000)

#define PARSING_MCU_TYPE(x)     (     x == E_HAL_LCD_MCU_68SYS               ? "68_SYS"              : \
                                      x == E_HAL_LCD_MCU_80SYS               ? "80_SYS"             : \
                                                                               "UNKNOWN")

#define PARSING_MCU_BUS_TYPE(x)     (   x == E_HAL_MCU_RGB565_BUS16_CFG             ? "MCU_RGB565_BUS16_CFG"  : \
                                        x == E_HAL_MCU_RGB444_BUS16_CFG             ? "MCU_RGB444_BUS16_CFG"         : \
                                        x == E_HAL_MCU_RGB666_BUS16_CFG             ? "MCU_RGB666_BUS16_CFG"         : \
                                        x == E_HAL_MCU_RGB888_BUS8_CFG              ? "MCU_RGB888_BUS8_CFG"         : \
                                        x == E_HAL_MCU_RGB332_BUS8_CFG              ? "MCU_RGB332_BUS8_CFG"         : \
                                        x == E_HAL_MCU_RGB444_BUS8_CFG              ? "MCU_RGB444_BUS8_CFG"         : \
                                        x == E_HAL_MCU_RGB666_BUS8_CFG              ? "MCU_RGB666_BUS8_CFG"         : \
                                        x == E_HAL_MCU_RGB565_BUS8_CFG              ? "MCU_RGB565_BUS8_CFG"         : \
                                        x == E_HAL_MCU_RGB666_BUS18_CFG             ? "MCU_RGB666_BUS18_CFG"         : \
                                        x == E_HAL_MCU_RGB666_BUS18_9_9_CFG         ? "MCU_RGB666_BUS18_9_9_CFG"         : \
                                        x == E_HAL_MCU_RGB666_BUS18_2_16_CFG        ? "MCU_RGB666_BUS18_2_16_CFG"         : \
                                        x == E_HAL_MCU_RGB666_BUS18_16_2_CFG        ? "MCU_RGB666_BUS18_16_2_CFG"         : \
                                        x == E_HAL_MCU_RGB24_BUS18_16_8_CFG         ? "MCU_RGB24_BUS18_16_8_CFG"         : \
                                        x == E_HAL_MCU_RGB24_BUS18_8_16_CFG         ? "MCU_RGB24_BUS18_8_16_CFG"         : \
                                        x == E_HAL_MCU_RGB18_BUS8_2_8_8_CFG         ? "MCU_RGB18_BUS8_2_8_8_CFG"         : \
                                        x == E_HAL_MCU_RGB666_BUS8_2_7_CFG          ? "MCU_RGB666_BUS8_2_7_CFG"         : \
                                        x == E_HAL_MCU_RGB444_B12_EXT_B16_CFG       ? "MCU_RGB444_B12_EXT_B16_CFG"         : \
                                        x == E_HAL_MCU_RGB444_B15_4_CFG             ? "MCU_RGB444_B15_4_CFG"         : \
                                        x == E_HAL_MCU_RGBB9_9_17_CFG               ? "MCU_RGBB9_9_17_CFG"         : \
                                                                                      "MCU_CFG_NOT_SUPPORT")

#define PARSING_DTYPE_BUS_TYPE(x)     ( x == 0x20                                   ? "YUV422_8BIT_UY0VY1"  : \
                                        x == 0x21                                   ? "YUV422_8BIT_VY0UY1"         : \
                                        x == 0x22                                   ? "YUV422_8BIT_UY1VY0"         : \
                                        x == 0x23                                   ? "YUV422_8BIT_VY1UY0"         : \
                                        x == 0x24                                   ? "YUV422_8BIT_Y0UY1V"         : \
                                        x == 0x25                                   ? "YUV422_8BIT_Y0VY1U"         : \
                                        x == 0x26                                   ? "YUV422_8BIT_Y1UY0V"         : \
                                        x == 0x27                                   ? "YUV422_8BIT_Y1UY0V"         : \
                                        x == 0x10                                   ? "YUV422_16BIT_[UY0][VY1]"  : \
                                        x == 0x11                                   ? "YUV422_16BIT_[VY0][UY1]"         : \
                                        x == 0x12                                   ? "YUV422_16BIT_[UY1][VY0]"         : \
                                        x == 0x13                                   ? "YUV422_16BIT_[VY1][UY0]"         : \
                                        x == 0x14                                   ? "YUV422_16BIT_[Y0U][Y1V]"         : \
                                        x == 0x15                                   ? "YUV422_16BIT_[Y0V][Y1U]"         : \
                                        x == 0x16                                   ? "YUV422_16BIT_[Y1U][Y0V]"         : \
                                        x == 0x17                                   ? "YUV422_16BIT_[Y1U][Y0V]"         : \
                                        x == 0x00                                   ? "24BIT_RGB_888"  : \
                                        x == 0x01                                   ? "24BIT_6BIT0_RGB_666"         : \
                                        x == 0x02                                   ? "24BIT_8BIT0_RGB_565"         : \
                                        x == 0x03                                   ? "24BIT_12BIT0_RGB_444"         : \
                                        x == 0x04                                   ? "24BIT_15BIT0_RGB_333"         : \
                                        x == 0x05                                   ? "24BIT_16BIT0_RGB_332"         : \
                                        x == 0x08                                   ? "24BIT_BGR_888"  : \
                                        x == 0x09                                   ? "24BIT_6BIT0_BGR_666"         : \
                                        x == 0x0A                                   ? "24BIT_8BIT0_BGR_565"         : \
                                        x == 0x0B                                   ? "24BIT_12BIT0_BGR_444"         : \
                                        x == 0x0C                                   ? "24BIT_15BIT0_BGR_333"         : \
                                        x == 0x0D                                   ? "24BIT_16BIT0_BGR_332"         : \
                                                                                      "RESERVED")

#define PARSING_SRGB_TYPE(x)     (    x == E_HAL_PNL_RGB_Delta_RGB_MODE               ? "RGB_ORDER"              : \
                                      x == E_HAL_PNL_RGB_Delta_RBG_MODE               ? "RBG_ORDER"              : \
                                      x == E_HAL_PNL_RGB_Delta_GRB_MODE               ? "GRB_ORDER"              : \
                                      x == E_HAL_PNL_RGB_Delta_GBR_MODE               ? "GBR_ORDER"              : \
                                      x == E_HAL_PNL_RGB_Delta_BRG_MODE               ? "BRG_ORDER"              : \
                                      x == E_HAL_PNL_RGB_Delta_BGR_MODE               ? "BGR_ORDER"              : \
                                                                                      "UNKNOWN")

#define PARSING_MCU_CMD_TYPE(x)     ( x == 1     ? "CMD"  : \
                                                   "IDX")

#define HAL_PNL_MERGE_MIPIDSI_T0INS(t0)      ((u32)t0.u8Confg | ((u32)t0.u8DataId << 8) | ((u32)t0.u8Data0 << 16) | ((u32)t0.u8Data1 << 24))
#define HAL_PNL_MERGE_MIPIDSI_T2INS(t2)      ((u32)t2.u8Confg | ((u32)t2.u8DataId << 8) | ((u32)t2.u16Wc << 16))
#define HAL_PNL_MERGE_MIPIDSI_CMDQ(cmd)      ((u32)cmd.byte0 | ((u32)cmd.byte1 << 8) | ((u32)cmd.byte2 << 16) | ((u32)cmd.byte3 << 24))
#define HAL_PNL_MERGE_MIPIDSI_TIMECON0(cmd)  ((u32)cmd.u8Lpx | ((u32)cmd.u8HsPrpr << 8) | ((u32)cmd.u8HsZero << 16) | ((u32)cmd.u8HsTrail << 24))
#define HAL_PNL_MERGE_MIPIDSI_TIMECON1(cmd)  ((u32)cmd.u8TaGo | ((u32)cmd.u8TaSure << 8) | ((u32)cmd.u8TaGet << 16) | ((u32)cmd.u8DaHsExit << 24))
#define HAL_PNL_MERGE_MIPIDSI_TIMECON2(cmd)  ((u32)cmd.u8ContDet | ((u32)cmd.RSV8 << 8) | ((u32)cmd.u8ClkZero << 16) | ((u32)cmd.u8ClkTrail << 24))
#define HAL_PNL_MERGE_MIPIDSI_TIMECON3(cmd)  ((u32)cmd.u8ClkHsPrpr | ((u32)cmd.u8ClkHsPost << 8) | ((u32)cmd.u8ClkHsExit << 16) | ((u32)cmd.u8rsv24 << 24))

#define NS_TO_CYCLE(n, c)   ((n*1000) / c + (( (n) % c) ? 1 : 0))

long unsigned int gu32JTAGmode = 0;

HalPnlLpllTbl_t LPLLSettingTBL[E_HAL_PNL_SUPPORTED_LPLL_MAX][HAL_PNL_LPLL_REG_NUM]=
{
    {
      {0x103380, 0x2201},
      {0x103382, 0x0420},
      {0x103384, 0x0041},
      {0x103386, 0x0000},
      {0x103394, 0x0001},
      {0x103396, 0x0000},
    },

    {
      {0x103380, 0x2201},
      {0x103382, 0x0420},
      {0x103384, 0x0042},
      {0x103386, 0x0001},
      {0x103394, 0x0001},
      {0x103396, 0x0000},
    },

    {
      {0x103380, 0x2201},
      {0x103382, 0x0420},
      {0x103384, 0x0043},
      {0x103386, 0x0002},
      {0x103394, 0x0001},
      {0x103396, 0x0000},
    },

    {
      {0x103380, 0x2201},
      {0x103382, 0x0420},
      {0x103384, 0x0083},
      {0x103386, 0x0003},
      {0x103394, 0x0001},
      {0x103396, 0x0000},
    },
};

short unsigned int u16LoopGainDsi[E_HAL_PNL_SUPPORTED_LPLL_MAX]=
{
    16,
    8,
    4,
    2,
};

short unsigned int u16LoopDivDsi[E_HAL_PNL_SUPPORTED_LPLL_MAX]=
{
    1,
    1,
    1,
    1,
};

short unsigned int u16LoopGain[E_HAL_PNL_SUPPORTED_LPLL_MAX]=
{
    16,
    8,
    4,
    2,
};

short unsigned int u16LoopDiv[E_HAL_PNL_SUPPORTED_LPLL_MAX]=
{
    8,
    8,
    8,
    8,
};

unsigned char _HalPnlGetRegByCtx(void *pCtx, long unsigned int *pu32Reg, long unsigned int u32Reg0, long unsigned int u32Reg1)
{
    DrvPnlCtxConfig_t *pstPnlCtx = (DrvPnlCtxConfig_t *)pCtx;
    unsigned char bRet = 1;
    if(pCtx)
    {
        if(pstPnlCtx->s16CtxId == 0)
        {
            *pu32Reg = u32Reg0;
        }
        else if(pstPnlCtx->s16CtxId == 1)
        {
            *pu32Reg = u32Reg1;
        }
        else
        {
            bRet = 0;
            PNL_ERR("%s %d, Ctx Id (%d) out of range\n", __FUNCTION__, 221, pstPnlCtx->s16CtxId);
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

long unsigned int _HalPnlGetMipiUi(HalPnlMipiDsiConfig_t *pstMipiDsiCfg)
{
    long unsigned int u32Htotal, u32Vtotal, u32BitPerPixel;
    long unsigned int u32DclkHz, u32Mbps, u32Ui;
    long unsigned int u32LaneNum;

    u32BitPerPixel = pstMipiDsiCfg->enFormat == E_HAL_PNL_MIPI_DSI_RGB565 ? 16 :
                     pstMipiDsiCfg->enFormat == E_HAL_PNL_MIPI_DSI_RGB666 ? 18 :
                                                                            24;

    u32LaneNum = pstMipiDsiCfg->enLaneNum == E_HAL_PNL_MIPI_DSI_LANE_4 ? 4 :
                 pstMipiDsiCfg->enLaneNum == E_HAL_PNL_MIPI_DSI_LANE_3 ? 3 :
                 pstMipiDsiCfg->enLaneNum == E_HAL_PNL_MIPI_DSI_LANE_2 ? 2 :
                                                                         1;

    u32Htotal = pstMipiDsiCfg->u16Hactive + pstMipiDsiCfg->u16Hpw + pstMipiDsiCfg->u16Hfp + pstMipiDsiCfg->u16Hbp;
    u32Vtotal = pstMipiDsiCfg->u16Vactive + pstMipiDsiCfg->u16Vpw + pstMipiDsiCfg->u16Vfp + pstMipiDsiCfg->u16Vbp;

    if(pstMipiDsiCfg->u16Bllp)
    {
        u32Htotal += pstMipiDsiCfg->u16Bllp;
    }

    u32DclkHz = (u32Htotal * u32Vtotal * (long unsigned int)pstMipiDsiCfg->u16Fps)/1000;
    u32Mbps = u32DclkHz * u32BitPerPixel / u32LaneNum;
    u32Ui = 1000000000/u32Mbps;

    return u32Ui;
}

unsigned char HalPnlGetLpllIdx(long unsigned int u32Dclk, short unsigned int *pu16Idx, unsigned char bDsi)
{
    unsigned char bRet = 1;

    if(bDsi)
    {
        if( IS_DATA_LANE_LESS_100M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_MAX;
            bRet = 0;
        }
        else if( IS_DATA_LANE_BPS_100M_TO_200M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_HS_LVDS_CH_12D5TO25MHZ;
        }
        else if( IS_DATA_LANE_BPS_200M_TO_400M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_HS_LVDS_CH_25TO50MHZ;
        }
        else if( IS_DATA_LANE_BPS_400M_TO_800M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_HS_LVDS_CH_50TO100MHZ;
        }
        else if( IS_DATA_LANE_BPS_800M_TO_15000M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_HS_LVDS_CH_100TO187D5MHZ;
        }
        else
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_MAX;
            bRet = 0;
        }
    }
    else
    {
        if( IS_DATA_LANE_LESS_9M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_MAX;
            bRet = 0;
        }
        else if( IS_DATA_LANE_BPS_9M_TO_9_5M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_MAX;
            bRet = 1;
        }
        else if( IS_DATA_LANE_BPS_12_5M_TO_25M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_HS_LVDS_CH_12D5TO25MHZ;
        }
        else if( IS_DATA_LANE_BPS_25M_TO_50M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_HS_LVDS_CH_25TO50MHZ;
        }
        else if( IS_DATA_LANE_BPS_50M_TO_100M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_HS_LVDS_CH_50TO100MHZ;
        }
        else if( IS_DATA_LANE_BPS_100M_TO_187_5M(u32Dclk) )
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_HS_LVDS_CH_100TO187D5MHZ;
        }
        else
        {
            *pu16Idx = E_HAL_PNL_SUPPORTED_LPLL_MAX;
            bRet = 0;
        }
    }

    return bRet;;
}

short unsigned int HalPnlGetLpllGain(short unsigned int u16Idx, unsigned char bDsi)
{
    short unsigned int *pu16Tbl = NULL;

    pu16Tbl = bDsi ? u16LoopGainDsi : u16LoopGain;

    return (u16Idx < E_HAL_PNL_SUPPORTED_LPLL_MAX) ? pu16Tbl[u16Idx] : 1;
}

short unsigned int HalPnlGetLpllDiv(short unsigned int u16Idx, unsigned char bDsi)
{
    short unsigned int *pu16Tbl = NULL;

    pu16Tbl = bDsi ? u16LoopDivDsi : u16LoopDiv;

    return (u16Idx < E_HAL_PNL_SUPPORTED_LPLL_MAX) ? pu16Tbl[u16Idx] : 1;
}

void HalPnlSetAllPadIn(void)
{
    W2BYTE(REG_CHIPTOP_50_L, 0);
    W2BYTE(0x116de2, 0);
}

void HalPnlSetTTLPadMux(short unsigned int u16Val)
{
    W2BYTEMSK(REG_PADTOP_6C_L, u16Val, 0x0737);
}

void HalPnlSetBTPadMux(HalPnlLinkType_e eLinkType, short unsigned int u16Val)
{
    if(eLinkType == E_HAL_PNL_LINK_BT656)
    {
        W2BYTEMSK(REG_PADTOP_60_L, (u16Val & 0x03)<<4, 0x0030);
    }
    else if(eLinkType == E_HAL_PNL_LINK_BT601)
    {
        W2BYTEMSK(REG_PADTOP_72_L, (u16Val & 0x03)<<4, 0x0030);
    }
    else if(eLinkType == E_HAL_PNL_LINK_BT1120)
    {
        W2BYTEMSK(REG_PADTOP_72_L, (u16Val & 0x03), 0x0003);
    }
}

void HalPnlSetRGBPadMux(HalPnlOutputFormatBitMode_e enFmt, short unsigned int u16Val)
{
    if(enFmt == E_HAL_PNL_OUTPUT_8BIT_MODE)
    {
        W2BYTEMSK(REG_PADTOP_74_L, (u16Val & 0x03)<<8, 0x0300);
    }
    else if(enFmt == E_HAL_PNL_OUTPUT_565BIT_MODE)
    {
        W2BYTEMSK(REG_PADTOP_74_L, (u16Val & 0x01)<<12, 0x1000);
    }
}

void HalPnlSetTtlPadCotnrol(long unsigned int u32Ie, long unsigned int u32Pe, long unsigned int u32Ps, long unsigned int u32Drv)
{
    W2BYTE(REG_CHIPTOP_38_L, (u32Ie & 0xFFFF));
    W2BYTE(REG_CHIPTOP_39_L, ((u32Ie>>16) & 0xFFFF));
    W2BYTE(REG_CHIPTOP_3A_L, (u32Pe & 0xFFFF));
    W2BYTE(REG_CHIPTOP_3B_L, ((u32Pe>>16) & 0xFFFF));
    W2BYTE(REG_CHIPTOP_3C_L, (u32Ps & 0xFFFF));
    W2BYTE(REG_CHIPTOP_3D_L, ((u32Ps>>16) & 0xFFFF));
    W2BYTE(REG_CHIPTOP_3E_L, (u32Drv & 0xFFFF));
    W2BYTE(REG_CHIPTOP_3F_L, ((u32Drv>16) & 0xFFFF));
}

void HalPnlSetMipiDisPadMux(HalPnlMipiDsiLaneMode_e enLaneNum)
{
    W2BYTEMSK(REG_CHIPTOP_09_L,0x0000,0xFFFF);

    W2BYTEMSK(REG_CHIPTOP_0F_L,0x0000,0xFFFF);
    if(enLaneNum == E_HAL_PNL_MIPI_DSI_LANE_2)
    {
        W2BYTEMSK(REG_CHIPTOP_0D_L,0x2000,0xFFFF);
    }
    else
    {
        W2BYTEMSK(REG_CHIPTOP_0D_L,0x1000,0xFFFF);
    }
}

void HalPnlSetMCUPadMux(HalPnlMcuDataBusCfg databus, short unsigned int u16Val)
{
    PNL_DBG(PNL_DBG_LEVEL_HAL, "[HALPNL]%s %d, Bus type: %s, mode: %d\n", __FUNCTION__, 427,
                                PARSING_MCU_BUS_TYPE(databus),u16Val);
    switch(databus)
    {
        case E_HAL_MCU_RGB565_BUS16_CFG:
        case E_HAL_MCU_RGB444_BUS16_CFG:
        case E_HAL_MCU_RGB666_BUS16_CFG:
            W2BYTEMSK(REG_PADTOP_78_L, (u16Val & 0x03)<<2, 0x000c);
            break;
        case E_HAL_MCU_RGB888_BUS8_CFG:
        case E_HAL_MCU_RGB332_BUS8_CFG:
        case E_HAL_MCU_RGB444_BUS8_CFG:
        case E_HAL_MCU_RGB666_BUS8_CFG:
        case E_HAL_MCU_RGB565_BUS8_CFG:
        case E_HAL_MCU_RGB18_BUS8_2_8_8_CFG:
        case E_HAL_MCU_RGB666_BUS8_2_7_CFG:
            W2BYTEMSK(REG_PADTOP_78_L, (u16Val & 0x03)<<0, 0x0003);
            break;
        case E_HAL_MCU_RGB666_BUS18_CFG:
        case E_HAL_MCU_RGB666_BUS18_9_9_CFG:
        case E_HAL_MCU_RGB666_BUS18_2_16_CFG:
        case E_HAL_MCU_RGB666_BUS18_16_2_CFG:
        case E_HAL_MCU_RGB24_BUS18_16_8_CFG:
        case E_HAL_MCU_RGB24_BUS18_8_16_CFG:
            W2BYTEMSK(REG_PADTOP_78_L, (u16Val & 0x03)<<4, 0x0030);
            break;
        case E_HAL_MCU_RGB444_B12_EXT_B16_CFG:
        case E_HAL_MCU_RGB444_B15_4_CFG:
        case E_HAL_MCU_RGBB9_9_17_CFG:
        case E_HAL_MCU_CFG_NOT_SUPPORT:
            PNL_ERR("[HALPNL]%s %d, %d not supported mcu bus config. Set MCU padmux failed\n", __FUNCTION__, 457, databus);
            break;
    }
}

void HalPnlDumpLpllSetting(short unsigned int u16Idx, unsigned char bDispPll)
{
    short unsigned int u16RegIdx;

    if(u16Idx < E_HAL_PNL_SUPPORTED_LPLL_MAX)
    {
        for(u16RegIdx=0; u16RegIdx < HAL_PNL_LPLL_REG_NUM; u16RegIdx++)
        {

            if(LPLLSettingTBL[u16Idx][u16RegIdx].address == 0xFFFFFFF)
            {
                continue;
            }

            if(bDispPll)
            {
                W2BYTE(REG_DISP_LPLL_BASE | (LPLLSettingTBL[u16Idx][u16RegIdx].address & 0xFF), LPLLSettingTBL[u16Idx][u16RegIdx].value);
            }
            else
            {
                W2BYTE(LPLLSettingTBL[u16Idx][u16RegIdx].address, LPLLSettingTBL[u16Idx][u16RegIdx].value);
            }
        }
    }
}

void HalPnlSetLpllSet(long unsigned int u32LpllSet, unsigned char bDispPll)
{
    short unsigned int u16LpllSet_Lo, u16LpllSet_Hi;

    u16LpllSet_Lo = (short unsigned int)(u32LpllSet & 0x0000FFFF);
    u16LpllSet_Hi = (short unsigned int)((u32LpllSet & 0x00FF0000) >> 16);
    if(bDispPll)
    {
        W2BYTE(REG_DISP_LPLL_48_L, u16LpllSet_Lo);
        W2BYTE(REG_DISP_LPLL_49_L, u16LpllSet_Hi);
    }
    else
    {
        W2BYTE(REG_LPLL_48_L, u16LpllSet_Lo);
        W2BYTE(REG_LPLL_49_L, u16LpllSet_Hi);
    }
}

void HalPnlSetVSyncSt(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_15_L, REG_DISP_TOP_OP2_1_15_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetVSyncEnd(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_16_L, REG_DISP_TOP_OP2_1_16_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetVfdeSt(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_19_L, REG_DISP_TOP_OP2_1_19_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetVfdeEnd(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_1A_L, REG_DISP_TOP_OP2_1_1A_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetVdeSt(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_1F_L, REG_DISP_TOP_OP2_1_1F_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetVdeEnd(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_20_L, REG_DISP_TOP_OP2_1_20_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetVtt(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_12_L, REG_DISP_TOP_OP2_1_12_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetHSyncSt(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_13_L, REG_DISP_TOP_OP2_1_13_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetHSyncEnd(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_14_L, REG_DISP_TOP_OP2_1_14_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetHfdeSt(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_17_L, REG_DISP_TOP_OP2_1_17_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetHfdeEnd(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_18_L, REG_DISP_TOP_OP2_1_18_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetHdeSt(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_1D_L, REG_DISP_TOP_OP2_1_1D_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetHdeEnd(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_1E_L, REG_DISP_TOP_OP2_1_1E_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetHtt(short unsigned int u16Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_11_L, REG_DISP_TOP_OP2_1_11_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x1FFF);
    }
}

void HalPnlSetLpllSkew(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LPLL_44_L, (u16Val << 8), 0xFF00);
}

void HalPnlSetFrameColorEn(unsigned char bEn, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_1C_L, REG_DISP_TOP_OP2_1_1C_L) )
    {
        W2BYTEMSK(u32Reg, bEn ? 0x8000 : 0x0000, 0x8000);
    }
}

void HalPnlSetFrameColor(unsigned char u16R, short unsigned int u16G, short unsigned int u16B, void *pCtx)
{
    short unsigned int u16Val;
    long unsigned int u32Reg = 0;

    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_21_L, REG_DISP_TOP_OP2_1_21_L) )
    {
        u16Val = (u16B & 0xFF) | (short unsigned int)(u16G & 0xFF) << 8;
        W2BYTEMSK(u32Reg, u16Val, 0xFFFF);
    }

    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_22_L, REG_DISP_TOP_OP2_1_22_L) )
    {
        u16Val = u16R & 0xFF;
        W2BYTEMSK(u32Reg, u16Val, 0x00FF);
    }
}

inline void HalPnlSetDeInv(unsigned char bEn)
{
}

void HalPnlSetVsynRefMd(unsigned char bEn)
{
}

void HalPnlW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Msk)
{
    W2BYTEMSK(u32Reg, u16Val, u16Msk);
}

void HalPnlSetTgenExtHsEn(unsigned char u8Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_10_L, REG_DISP_TOP_OP2_1_10_L) )
    {
        W2BYTEMSK(u32Reg, u8Val ? 0x0004 : 0x0000, 0x0004);
    }
}

void HalPnlSetSwReste(unsigned char u8Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_0_00_L, REG_DISP_TOP_1_00_L) )
    {
        W2BYTEMSK(u32Reg, ((short unsigned int)u8Val) << 8, 0xFF00);
    }
}

void HalPnlSetDispToDsiMd(unsigned char u8Val, void *pCtx)
{
    W2BYTEMSK(REG_DISP_TOP_0_32_L, u8Val ? 0x0001 : 0x0000, 0x0001);
}

void HalPnlSetDacHsyncSt(short unsigned int u16Val, void *pCtx)
{
    W2BYTEMSK(REG_DISP_TOP_OP2_0_23_L, u16Val, 0x1FFF);
}

void HalPnlSetDacHsyncEnd(short unsigned int u16Val, void *pCtx)
{
    W2BYTEMSK(REG_DISP_TOP_OP2_0_24_L, u16Val, 0x1FFF);
}

void HalPnlSetDacHdeSt(short unsigned int u16Val, void *pCtx)
{
    W2BYTEMSK(REG_DISP_TOP_OP2_0_27_L, u16Val, 0x1FFF);
}

void HalPnlSetDacHdeEnd(short unsigned int u16Val, void *pCtx)
{
    W2BYTEMSK(REG_DISP_TOP_OP2_0_28_L, u16Val, 0x1FFF);
}

void HalPnlSetDacVdeSt(short unsigned int u16Val, void *pCtx)
{
    W2BYTEMSK(REG_DISP_TOP_OP2_0_29_L, u16Val, 0x1FFF);
}

void HalPnlSetDacVdeEnd(short unsigned int u16Val, void *pCtx)
{
    W2BYTEMSK(REG_DISP_TOP_OP2_0_2A_L, u16Val, 0x1FFF);
}

void HalPnlSetDitherEn(unsigned char bEn, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_76_L, REG_DISP_TOP_OP2_1_76_L) )
    {
        W2BYTEMSK(u32Reg, bEn ? 0x0001 : 0x0000, 0x0001);
    }
}

void HalPnlSetRgbMode(HalPnlOutputFormatBitMode_e enFmt, void *pCtx)
{
    long unsigned int u32Reg = 0;
    short unsigned int u16Val = enFmt == E_HAL_PNL_OUTPUT_565BIT_MODE ? (0x02 << 6) :
                 enFmt == E_HAL_PNL_OUTPUT_6BIT_MODE ?   (0x01 << 6) :
                                                          0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_7E_L, REG_DISP_TOP_OP2_1_7E_L) )
    {
        W2BYTEMSK(u32Reg, u16Val, 0x00C0);
    }
}

void HalPnlSetRgbSwap(HalPnlRgbSwapType_e enChR, HalPnlRgbSwapType_e enChG, HalPnlRgbSwapType_e enChB, void *pCtx)
{
    short unsigned int u16R, u16G, u16B;
    long unsigned int u32Reg = 0;

    u16B = enChB == E_HAL_PNL_RGB_SWAP_B ? 0x01 << 0 :
           enChB == E_HAL_PNL_RGB_SWAP_G ? 0x02 << 0 :
           enChB == E_HAL_PNL_RGB_SWAP_R ? 0x03 << 0 :
                                           0x00;

    u16G = enChG == E_HAL_PNL_RGB_SWAP_B ? 0x01 << 2 :
           enChG == E_HAL_PNL_RGB_SWAP_G ? 0x02 << 2 :
           enChG == E_HAL_PNL_RGB_SWAP_R ? 0x03 << 2 :
                                           0x00;

    u16R = enChR == E_HAL_PNL_RGB_SWAP_B ? 0x01 << 4 :
           enChR == E_HAL_PNL_RGB_SWAP_G ? 0x02 << 4 :
           enChR == E_HAL_PNL_RGB_SWAP_R ? 0x03 << 4 :
                                           0x00;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_7E_L, REG_DISP_TOP_OP2_1_7E_L) )
    {
        W2BYTEMSK(u32Reg, (u16R|u16G|u16B), 0x003F);
    }
}

void HalPnlSetRgbMlSwap(unsigned char u8Val, void *pCtx)
{
    long unsigned int u32Reg = 0;
    if( _HalPnlGetRegByCtx(pCtx, &u32Reg, REG_DISP_TOP_OP2_0_7E_L, REG_DISP_TOP_OP2_1_7E_L) )
    {
        W2BYTEMSK(u32Reg, u8Val ? 0x0100 : 0x0000, 0x0100);
    }
}

void HalPnlSetSscEn(unsigned char u8Val)
{
    W2BYTEMSK(REG_LPLL_4E_L, u8Val ? 0x8000 : 0x0000, 0x8000);
}

void HalPnlSetSscSpan(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LPLL_4F_L, u16Val , 0x3FFF);
}

void HalPnlSetSscStep(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LPLL_4E_L, u16Val , 0x0FFF);
}

long unsigned int HalPnlGetLpllSet(unsigned char bDispPll)
{
    long unsigned int u32LpllSet;
    short unsigned int u16LpllSet_Lo, u16LpllSet_Hi;

    if(bDispPll)
    {
        u16LpllSet_Lo = R2BYTE(REG_DISP_LPLL_48_L);
        u16LpllSet_Hi = R2BYTE(REG_DISP_LPLL_49_L);
    }
    else
    {
        u16LpllSet_Lo = R2BYTE(REG_LPLL_48_L);
        u16LpllSet_Hi = R2BYTE(REG_LPLL_49_L);
    }
    u32LpllSet = ((long unsigned int)u16LpllSet_Hi) << 16 | u16LpllSet_Lo;
    return u32LpllSet;
}

long unsigned int HalPnlGetRevision(void)
{
    long unsigned int u32Revision;
    u32Revision = R2BYTE(REG_PM_TOP_67_L) & PNL_BIT8 ? CHIP_REVISION_U02 : CHIP_REVISION_U01;
    return u32Revision;
}

void HalPnlSetLcdRgbVSyncWidth(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_16_L, ((u16Val & 0xFF) << 8), 0xFF00);
}

void HalPnlSetLcdRgbVBp(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_12_L, u16Val, 0x03FF);
}

void HalPnlSetLcdRgbVPorchTotal(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_13_L, u16Val, 0x03FF);
}

void HalPnlSetLcdRgbVActive(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_25_L, u16Val, 0x1FFF);
}

void HalPnlSetLcdRgbHSyncWidth(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_16_L, u16Val, 0x00FF);
}

void HalPnlSetLcdRgbHBp(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_14_L, u16Val, 0x03FF);
}

void HalPnlSetLcdRgbHPorchTotal(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_15_L, u16Val, 0x03FF);
}

void HalPnlSetLcdRgbHActive(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_24_L, u16Val, 0x1FFF);
}

void HalPnlSetLcdRgbFramePixelCnt(long unsigned int u32Cnt)
{
    short unsigned int u16Val;
    u16Val = (u32Cnt & 0xFFFF);
    W2BYTEMSK(REG_LCD_38_L, u16Val, 0xFFFF);
    u16Val = (u32Cnt & 0xFFFF0000) >> 16;
    W2BYTEMSK(REG_LCD_39_L, u16Val, 0xFFFF);
}

void HalPnlSetLcdRgbDeltaMode(HalPnlRgbDeltaMode_e eOddLine, HalPnlRgbDeltaMode_e eEvenLine)
{
    W2BYTEMSK(REG_LCD_1B_L, 0x0001, 0x0001);
    PNL_DBG(PNL_DBG_LEVEL_HAL, "[HALPNL]%s %d, sRGB Odd line:%s, Even line:%s\n", __FUNCTION__, 883,
                                PARSING_SRGB_TYPE(eOddLine),PARSING_SRGB_TYPE(eEvenLine));
    W2BYTEMSK(REG_LCD_1B_L, (eOddLine & 0x7) << 2, 0x001C);
    W2BYTEMSK(REG_LCD_1B_L, (eEvenLine & 0x7) << 5, 0x00E0);
}

void HalPnlSetLcdRgbDswap(unsigned char u8Val)
{
    PNL_DBG(PNL_DBG_LEVEL_HAL, "[HALPNL]%s %d, Data swap: %d\n", __FUNCTION__, 891, u8Val);
    W2BYTEMSK(REG_LCD_19_L, u8Val ? PNL_BIT6 : 0, PNL_BIT6);
}

void HalPnlSetLcdRgbDtype(short unsigned int u16Val)
{
    PNL_DBG(PNL_DBG_LEVEL_HAL, "[HALPNL]%s %d, Dtype Bus cfg: %s\n", __FUNCTION__, 897,
                                PARSING_DTYPE_BUS_TYPE(u16Val));
    W2BYTEMSK(REG_LCD_19_L, u16Val, 0x003F);
}

void HalPnlSetLcdRgbEn(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_18_L, u16Val ? 0x0001 : 0x0000, 0x0001);
}

void HalPnlSetLcdRgbVsyncPol(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_18_L, u16Val ? 0x0010 : 0x0000, 0x0010);
}

void HalPnlSetLcdRgbHsyncPol(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_18_L, u16Val ? 0x0020 : 0x0000, 0x0020);
}

void HalPnlSetLcdRgbClkPol(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_18_L, u16Val ? 0x0008 : 0x0000, 0x0008);
}

void HalPnlSetLcdMiscTgenSyncEn(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_MISC_23_L, u16Val ? 0x0010 : 0x0000, 0x0010);
}

void HalPnlSetLcdMiscDacMux(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_MISC_32_L, u16Val , 0x0003);
}

void HalPnlSetDsiGateEn(short unsigned int u16Val)
{
    W2BYTEMSK(REG_DISP_TOP_0_25_L, u16Val ? 0x0010 : 0x0000, 0x0010);
}

void HalPnlSetLcdDisp1Used(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_10_L, u16Val ? 0x0040 : 0x0000, 0x0040);
}

void HalPnlSetLcdDisp1Type(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_10_L, u16Val, 0x0007);
}

void HalPnlSetLcdBtEncMode(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_60_L, u16Val ? 0x0100 : 0x0000, 0x0100);
}

void HalPnlSetLcdBtClip(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_60_L, u16Val ? 0x0200 : 0x0000, 0x0200);
}

void HalPnlSetLcdBtEncModeEn(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_60_L, u16Val ? 0x8000 : 0x0000, 0x8000);
}

void HalPnlSetLcdBt601En(short unsigned int u16Val)
{
    W2BYTEMSK(REG_LCD_60_L, u16Val ? 0x0004 : 0x0000, 0x0004);
}

void HalPnlMcuSetBus(HalPnlMcuDataBusCfg databus)
{
    W2BYTEMSK(REG_LCD_3A_L, 2,  0x2);
    switch(databus){
    case E_HAL_MCU_RGB565_BUS16_CFG:
    case E_HAL_MCU_RGB444_BUS16_CFG:
    case E_HAL_MCU_RGB666_BUS16_CFG:
        W2BYTEMSK(REG_LCD_50_L, 0x1, 0x3);
        break;
    case E_HAL_MCU_RGB888_BUS8_CFG:
    case E_HAL_MCU_RGB332_BUS8_CFG:
    case E_HAL_MCU_RGB444_BUS8_CFG:
    case E_HAL_MCU_RGB666_BUS8_CFG:
    case E_HAL_MCU_RGB565_BUS8_CFG:
    case E_HAL_MCU_RGB18_BUS8_2_8_8_CFG:
    case E_HAL_MCU_RGB666_BUS8_2_7_CFG:
        W2BYTEMSK(REG_LCD_50_L, 0, 0x3);
        break;
    case E_HAL_MCU_RGB666_BUS18_CFG:
    case E_HAL_MCU_RGB666_BUS18_9_9_CFG:
    case E_HAL_MCU_RGB666_BUS18_2_16_CFG:
    case E_HAL_MCU_RGB666_BUS18_16_2_CFG:
    case E_HAL_MCU_RGB24_BUS18_16_8_CFG:
    case E_HAL_MCU_RGB24_BUS18_8_16_CFG:
        W2BYTEMSK(REG_LCD_50_L, 0x2, 0x3);
        break;
    case E_HAL_MCU_RGB444_B12_EXT_B16_CFG:
    case E_HAL_MCU_RGB444_B15_4_CFG:
    case E_HAL_MCU_RGBB9_9_17_CFG:
    case E_HAL_MCU_CFG_NOT_SUPPORT:
        PNL_ERR("[HALPNL]%s %d, %d not supported mcu bus config \n", __FUNCTION__, 1011, databus);
        break;
    }
    W2BYTE(REG_LCD_52_L, databus);
    W2BYTEMSK(REG_LCD_52_L, (databus==E_HAL_MCU_RGB666_BUS8_CFG) ? 0x1 << 4 : 0, 0x10);
}

void HalPnlMcuCtl(void)
{
    W2BYTEMSK(REG_LCD_10_L, 0x40, 0x40);
    W2BYTEMSK(REG_LCD_10_L, 0x0, 0x3);
    W2BYTEMSK(REG_LCD_51_L, 0x1, 0x1);
    W2BYTEMSK(REG_LCD_3C_L, 0x2, 0x2);
}

void __HalPnlSetMcuConfigIDXCmd(unsigned char bIdxCmd)
{
    W2BYTEMSK(REG_LCD_4E_L, (bIdxCmd==1) ? 1 : 0, 1);
}

void _HalPnlSetMcuAutoConfigIDXCmd(long unsigned int u32Val, unsigned char u8TXNum, unsigned char bIdxCmd)
{
    long unsigned int u32LCDTX_L_ADDR =0;
    long unsigned int u32LCDTX_H_ADDR =0;

    switch(u8TXNum){
    case 1:
        u32LCDTX_L_ADDR = REG_LCD_40_L;
        u32LCDTX_H_ADDR = REG_LCD_41_L;
        break;
    case 2:
        u32LCDTX_L_ADDR = REG_LCD_42_L;
        u32LCDTX_H_ADDR = REG_LCD_43_L;
        break;
    case 3:
        u32LCDTX_L_ADDR = REG_LCD_44_L;
        u32LCDTX_H_ADDR = REG_LCD_45_L;
        break;
    case 4:
        u32LCDTX_L_ADDR = REG_LCD_46_L;
        u32LCDTX_H_ADDR = REG_LCD_47_L;
        break;
    case 5:
        u32LCDTX_L_ADDR = REG_LCD_48_L;
        u32LCDTX_H_ADDR = REG_LCD_49_L;
        break;
    case 6:
        u32LCDTX_L_ADDR = REG_LCD_4A_L;
        u32LCDTX_H_ADDR = REG_LCD_4B_L;
        break;
    case 7:
        u32LCDTX_L_ADDR = REG_LCD_4C_L;
        u32LCDTX_H_ADDR = REG_LCD_4D_L;
        break;
    }
    W2BYTE(u32LCDTX_L_ADDR, ((u32Val) & 0xFFFF));
    W2BYTE(u32LCDTX_H_ADDR, ((u32Val>>16) & 0xFFFF) );
    W2BYTEMSK(REG_LCD_4E_L, bIdxCmd ? (1<<(u8TXNum-1)) : (0<<(u8TXNum-1)), (1<<(u8TXNum-1)) );
}

void HalPnlSetMcuIDXCmdNum(unsigned char u8TXNum)
{
    W2BYTEMSK(REG_LCD_00_L, 0x40, 0x40);
    W2BYTE(REG_LCD_5E_L, (u8TXNum & 0x7) );
}

void HalPnlSetMcuUnifiedAutoCmdBuff(long unsigned int *pu32CmdBuff, long unsigned int u32CmdNum)
{
    long unsigned int u32ParamIdx=0;
    long unsigned int u32Val=0;
    unsigned char bIdxCmd=0;
    unsigned char u8AutoCmdNum=1;
    if(u32CmdNum > 14)
    {
        PNL_ERR("[HALPNL]%s %d  pre-send cmds num (%ld) is over max supported number 7.\n", __FUNCTION__, 1092,u32CmdNum);
        return;
    }
    for(u32ParamIdx=0; u32ParamIdx < u32CmdNum ; u32ParamIdx=u32ParamIdx+2)
    {
        u32Val  = pu32CmdBuff[u32ParamIdx];
        bIdxCmd = pu32CmdBuff[u32ParamIdx+1];
        _HalPnlSetMcuAutoConfigIDXCmd(u32Val,u8AutoCmdNum,bIdxCmd);
        u8AutoCmdNum++;
    }
    PNL_DBG(PNL_DBG_LEVEL_HAL,"[HALPNL]%s %d, total cmd num is %d\n",
                                __FUNCTION__, 1102,u8AutoCmdNum-1);
    HalPnlSetMcuIDXCmdNum(u8AutoCmdNum-1);
}

inline void _HalPnlMcuSendCmd(unsigned char bTriggerCmdIdx)
{
    if(bTriggerCmdIdx == 1)
    {
        W2BYTEMSK(REG_LCD_08_L,0x0, 0x4);
        if((R2BYTEMSK(REG_LCD_0B_L, 0x4))){
            W2BYTEMSK(REG_LCD_0D_L,0x4, 0x4);
        }
        W2BYTEMSK(REG_LCD_00_L, 0x10, 0x10);
        W2BYTEMSK(REG_LCD_08_L,0x4, 0x4);
    }
    else
    {
        W2BYTEMSK(REG_LCD_08_L,0x0, 0x2);
        if((R2BYTEMSK(REG_LCD_0B_L, 0x2))){
            W2BYTEMSK(REG_LCD_0D_L,0x2, 0x2);
        }
        W2BYTEMSK(REG_LCD_00_L, 0x4, 0x4);
        W2BYTEMSK(REG_LCD_08_L,0x2, 0x2);
    }
}

void HalPnlSetMcuUnifiedInitCmdBuff(long unsigned int *pu32CmdBuff, long unsigned int u32CmdNum)
{
    long unsigned int u32ParamIdx=0;
    long unsigned int u32Cmd=0;
    long unsigned int u32IdxCmd=0;
    long unsigned int u32AutoCmdNum=1;

    for(u32ParamIdx=0; u32ParamIdx < u32CmdNum ; u32ParamIdx=u32ParamIdx+2)
    {
        u32Cmd  = pu32CmdBuff[u32ParamIdx];
        u32IdxCmd = pu32CmdBuff[u32ParamIdx+1];

        if (u32Cmd == HAL_PNL_MCU_FLAG_END_OF_TABLE)
        {
            PNL_DBG(PNL_DBG_LEVEL_HAL,"[HALPNL]%s %d, MCU_FLAG_END_OF_TABLE\n",
                                __FUNCTION__, 1146);
            break;
        }
        else if (u32Cmd == HAL_PNL_MCU_FLAG_DELAY)
        {
            PNL_DBG(PNL_DBG_LEVEL_HAL,"[HALPNL]%s %d, MCU_FLAG_DELAY %ld ms\n",
                                __FUNCTION__, 1152,u32IdxCmd);
            DrvPnlOsMsSleep(u32IdxCmd);
        }
        else
        {
            PNL_DBG(PNL_DBG_LEVEL_HAL,"[HALPNL]%s %d, u32Cmd: %lx %s\n",
                                __FUNCTION__, 1158,u32Cmd,PARSING_MCU_CMD_TYPE(u32IdxCmd));
            if(u32IdxCmd == 1)
            {
                _HalPnlSetMcuAutoConfigIDXCmd(u32Cmd,2,(unsigned char)u32IdxCmd);
                __HalPnlSetMcuConfigIDXCmd((unsigned char)u32IdxCmd);
                _HalPnlMcuSendCmd(1);
            }
            else
            {
                _HalPnlSetMcuAutoConfigIDXCmd(u32Cmd,1,(unsigned char)u32IdxCmd);
                __HalPnlSetMcuConfigIDXCmd((unsigned char)u32IdxCmd);
                _HalPnlMcuSendCmd(0);
            }
        }
        u32AutoCmdNum++;
    }
    PNL_DBG(PNL_DBG_LEVEL_HAL,"[HALPNL]%s %d, auto cmds is %ld\n",
                                __FUNCTION__, 1176,u32AutoCmdNum);
}

void HalPnlSetMcuType(HalPnlMcuType enMcuSys)
{
    PNL_DBG(PNL_DBG_LEVEL_HAL,"[HALPNL]%s %d,  MCU system is %s\n", __FUNCTION__, 1183, PARSING_MCU_TYPE(enMcuSys));
    switch(enMcuSys){
    case E_HAL_LCD_MCU_68SYS:
        W2BYTEMSK(REG_LCD_50_L, 0x00, 0x40);
        break;
    case E_HAL_LCD_MCU_80SYS:
        W2BYTEMSK(REG_LCD_50_L, 0x40, 0x40);
        break;
    }
}

void HalPnlSetMcuPhase(unsigned char bPHA)
{
     PNL_DBG(PNL_DBG_LEVEL_HAL, "[HALPNL]%s %d, MCU phase = %d\n", __FUNCTION__, 1196, bPHA);
     W2BYTEMSK(REG_LCD_50_L, bPHA?0x10:0, 0x10);
}

void HalPnlSetMcuPolar(unsigned char bPOR)
{
     PNL_DBG(PNL_DBG_LEVEL_HAL, "[HALPNL]%s %d, MCU polarity = %d  (0:falling edge, 1: rising edge)\n", __FUNCTION__, 1202, bPOR);
     W2BYTEMSK(REG_LCD_50_L, bPOR?0x20:0, 0x20);
}

void HalPnlSetMcuRsPolarity(unsigned char bRsPor)
{
    PNL_DBG(PNL_DBG_LEVEL_HAL,"[HALPNL]%s %d, Rs Polarity=%d [1:high for idx, low for cmd] [0:high for cmd, low for idx]\n",
                                __FUNCTION__, 1208,bRsPor);
    W2BYTEMSK(REG_LCD_51_L, (bRsPor == 1)? 0x08:0x0, 0x08);
}

void HalPnlSetMCUIdxCmdTotalNum(unsigned char u8Num)
{
    W2BYTE(REG_LCD_5E_L, u8Num);
}

void HalPnlSetMCUCycleCnt(unsigned char u8RSLeadCs, unsigned char u8CSLeadRW, unsigned char u8RW_Cnt)
{
    PNL_DBG(PNL_DBG_LEVEL_HAL, "[HALPNL]%s %d, MCU rs lead cs cycle count is %d, MCU cs lead rw cycle count is %d, MCU rw cycle count is %d\n",
                                __FUNCTION__, 1220, u8RSLeadCs, u8CSLeadRW,u8RW_Cnt);
    WBYTE(REG_LCD_58_L, u8RSLeadCs);
    WBYTE(REG_LCD_5A_L, u8CSLeadRW);
    WBYTE(REG_LCD_5C_L, u8RW_Cnt);
}

void HalPnlInitMipiDsiDphy(void)
{
    W2BYTE(REG_DPHY_00_L, 0x0001);
    DrvPnlOsMsSleep(100);
    W2BYTE(REG_DPHY_01_L, 0x0000);
    W2BYTE(REG_DPHY_03_L, 0x0F93);
    W2BYTE(REG_DPHY_14_L, 0x0080);
    W2BYTE(REG_DPHY_1C_L, 0xC000);
    W2BYTE(REG_DPHY_1D_L, 0x0080);
    W2BYTE(REG_DPHY_04_L, 0x0000);
    W2BYTE(REG_DPHY_08_L, 0x0000);
    W2BYTE(REG_DPHY_0C_L, 0x0000);
    W2BYTE(REG_DPHY_20_L, 0x0000);
    W2BYTE(REG_DPHY_23_L, 0x0000);
    W2BYTE(REG_DPHY_35_L, 0x0000);

    W2BYTEMSK(REG_DPHY_06_L, 0x0000, 0x001E);
    W2BYTEMSK(REG_DPHY_0A_L, 0x0000, 0x001E);
    W2BYTEMSK(REG_DPHY_0E_L, 0x0000, 0x001E);
    W2BYTEMSK(REG_DPHY_22_L, 0x0000, 0x001E);
    W2BYTEMSK(REG_DPHY_25_L, 0x0000, 0x001E);
}

void HalPnlSetMipiDsiPadOutSel(HalPnlMipiDsiLaneMode_e enLaneMode)
{
}

void HalPnlResetMipiDsi(void)
{
    W4BYTE(DSI_REG_BASE +(REG_DSI_COM_CON>>1), DSI_DSI_RESET | DSI_DPHY_RESET);
    W4BYTE(DSI_REG_BASE +(REG_DSI_COM_CON>>1), 0);
}

void HalPnlEnableMipiDsiClk(void)
{
    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_START>>1), 0, DSI_DSI_START);
    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_START>>1), DSI_DSI_START, DSI_DSI_START);
}

void HalPnlDisableMipiDsiClk(void)
{
    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_START>>1), 0, DSI_DSI_START);
}

void HalPnlSetMipiDsiLaneNum(HalPnlMipiDsiLaneMode_e enLaneMode)
{
    switch(enLaneMode)
    {
        case E_HAL_PNL_MIPI_DSI_LANE_1:
            W4BYTEMSK(DSI_REG_BASE +(REG_DSI_TXRX_CON>>1), 0x1<<2, DSI_LANE_NUM);
            break;
        case E_HAL_PNL_MIPI_DSI_LANE_2:
            W4BYTEMSK(DSI_REG_BASE +(REG_DSI_TXRX_CON>>1), 0x3<<2, DSI_LANE_NUM);
            break;
        case E_HAL_PNL_MIPI_DSI_LANE_3:
            W4BYTEMSK(DSI_REG_BASE +(REG_DSI_TXRX_CON>>1), 0x7<<2, DSI_LANE_NUM);
            break;
        case E_HAL_PNL_MIPI_DSI_LANE_4:
            W4BYTEMSK(DSI_REG_BASE +(REG_DSI_TXRX_CON>>1), 0xF<<2, DSI_LANE_NUM);
            break;
        case E_HAL_PNL_MIPI_DSI_LANE_NONE:
            W4BYTEMSK(DSI_REG_BASE +(REG_DSI_TXRX_CON>>1), 0x0<<2, DSI_LANE_NUM);
            break;
    }
}

void HalPnlSetMipiDsiCtrlMode(HalPnlMipiDsiCtrlMode_e enCtrlMode)
{
    HalPnlResetMipiDsi();

    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: Ctrl=%s\n",
        __FUNCTION__, 1303, PARSING_HAL_MIPI_DSI_CTRL(enCtrlMode));

    switch(enCtrlMode)
    {
        case E_HAL_PNL_MIPI_DSI_CMD_MODE:
            W4BYTEMSK(DSI_REG_BASE +(REG_DSI_MODE_CON>>1), DSI_MODE_CON_CMD, DSI_MODE_MASK);
            break;

        case E_HAL_PNL_MIPI_DSI_SYNC_PULSE:
            W4BYTEMSK(DSI_REG_BASE +(REG_DSI_MODE_CON>>1), DSI_MODE_CON_VID_SYNC_PULSE, DSI_MODE_MASK);
            break;

        case E_HAL_PNL_MIPI_DSI_SYNC_EVENT:
            W4BYTEMSK(DSI_REG_BASE +(REG_DSI_MODE_CON>>1), DSI_MODE_CON_VID_SYNC_EVENT, DSI_MODE_MASK);
            break;

        case E_HAL_PNL_MIPI_DSI_BURST_MODE:
            W4BYTEMSK(DSI_REG_BASE +(REG_DSI_MODE_CON>>1), DSI_MODE_CON_BURST, DSI_MODE_MASK);
            break;
    }
}

inline unsigned char HalPnlGetMipiDsiClkHsMode(void)
{
    unsigned char bHs = R4BYTEMSK(DSI_REG_BASE +(REG_DSI_PHY_LCCON>>1), DSI_LC_HSTX_EN) ? 1 : 0;
    return bHs;
}

void HalPnlSetMpiDsiClkHsMode(unsigned char bEn)
{
    if(bEn && !HalPnlGetMipiDsiClkHsMode())
    {
        W4BYTEMSK(DSI_REG_BASE +(REG_DSI_PHY_LCCON>>1), 1, DSI_LC_HSTX_EN);
    }
    else if (!bEn && HalPnlGetMipiDsiClkHsMode())
    {
        W4BYTEMSK(DSI_REG_BASE +(REG_DSI_PHY_LCCON>>1), 0, DSI_LC_HSTX_EN);
    }
}

unsigned char HalPnlGetMipiDsiShortPacket(unsigned char u8ReadBackCount, unsigned char u8RegAddr)
{
    HalPnlMipiDsiT0Ins_t t0 = {0, 0, 0, 0};
    long unsigned int u32DsiIntSta=0;
    long unsigned int u32RXData;
    long unsigned int u32T0Data;

    t0.u8Confg= 0;
    t0.u8DataId=HAL_PNL_MIPI_DSI_DCS_MAXIMUM_RETURN_PACKET_SIZE ;
    t0.u8Data0 =u8ReadBackCount;

    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_INTSTA>>1), 0, DSI_CMD_DONE_INT_FLAG);

    u32T0Data = HAL_PNL_MERGE_MIPIDSI_T0INS(t0);
    W4BYTE(DSI_CMDQ_BASE + 0,  u32T0Data);
    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_CMDQ_CON>>1), 1, DSI_CMDQ_SIZE);
    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_START>>1), 0, DSI_DSI_START);
    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_START>>1), 1, DSI_DSI_START);

    do{
        u32DsiIntSta =R4BYTE(DSI_REG_BASE + (REG_DSI_INTSTA>>1));
    } while( !(u32DsiIntSta & DSI_CMD_DONE_INT_FLAG));
    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_INTSTA>>1), 0, DSI_CMD_DONE_INT_FLAG);

    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_TXRX_CON>>1), u8ReadBackCount<<12, DSI_MAX_RTN_SIZE);

    t0.u8Confg= 0x03;
    t0.u8DataId=HAL_PNL_MIPI_DSI_DCS_READ_PACKET_ID ;
    t0.u8Data0 =u8RegAddr;

    u32T0Data = HAL_PNL_MERGE_MIPIDSI_T0INS(t0);
    W4BYTE(DSI_CMDQ_BASE + 0,  u32T0Data);
    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_CMDQ_CON>>1), 1, DSI_CMDQ_SIZE);
    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_START>>1), 0, DSI_DSI_START);
    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_START>>1), 1, DSI_DSI_START);
    do{
        u32DsiIntSta =R4BYTE(DSI_REG_BASE + (REG_DSI_INTSTA>>1));
    } while( !(u32DsiIntSta & DSI_CMD_DONE_INT_FLAG));
    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_INTSTA>>1), 0, DSI_CMD_DONE_INT_FLAG);

    u32RXData = R4BYTE(DSI_REG_BASE + (REG_DSI_RX_DATA03>>1));

    if( ((u32RXData & 0xFF) == 0x21 ) ||  ((u32RXData & 0xFF) == 0x22 ))
    {
        PNL_DBG(PNL_DBG_LEVEL_HAL, "DCS Short Read response Id: %lx\n",(u32RXData & 0xFF));
    }

    PNL_DBG(PNL_DBG_LEVEL_HAL, "Byte0~3 =%lx\n",u32RXData);
    u32RXData = R4BYTE(DSI_REG_BASE + (REG_DSI_RX_DATA47>>1));
    PNL_DBG(PNL_DBG_LEVEL_HAL, "Byte4~7 =%lx\n",u32RXData);
    u32RXData = R4BYTE(DSI_REG_BASE + (REG_DSI_RX_DATA8B>>1));
    PNL_DBG(PNL_DBG_LEVEL_HAL, "Byte8~b =%lx\n",u32RXData);
    u32RXData = R4BYTE(DSI_REG_BASE + (REG_DSI_RX_DATAC>>1));
    PNL_DBG(PNL_DBG_LEVEL_HAL, "Bytec~f =%lx\n",u32RXData);

   return 1;
}

unsigned char HalPnlSetMipiDsiShortPacket(HalPnlMipiDsiPacketType_e enPacketType, unsigned char u8Count, unsigned char u8Cmd, unsigned char *pu8ParamList)
{
    short unsigned int u16CmdqIdx=0;
    HalPnlMipiDsiCmdqConfig_t stCmdqCfg;
    HalPnlMipiDsiT0Ins_t stT0 = {0, 0, 0, 0};
    long unsigned int u32DsiIntSta = 0;
    long unsigned int u32TimeOut = 0xFF;
    long unsigned int u32T0Data;

    u16CmdqIdx     = 0;

    stCmdqCfg.u8Bta  = 0;
    stCmdqCfg.u8Hs   = 0;
    stCmdqCfg.u8Type = 0;
    stCmdqCfg.u8Te   = 0;
    stCmdqCfg.u8Rsv  = 0;
    stCmdqCfg.u8Cl   = 0;
    stCmdqCfg.u8Rpt  = 0;

    stCmdqCfg = stCmdqCfg;

    stT0.u8Confg= 0;

    if((pu8ParamList == NULL)  && (u8Count != 0))
    {
        return 0;
    }

    if(u8Count > 2)
    {
        PNL_ERR("%s %d, Count is more than 2 (%d)", __FUNCTION__, 1441, u8Count);
        return 0;
    }
    else
    {
        if(u8Count==2)
        {
             stT0.u8DataId =
                enPacketType == E_HAL_PNL_MIPI_DSI_PACKET_TYPE_GENERIC ?
                                HAL_PNL_MIPI_DSI_GERNERIC_SHORT_PACKET_ID_1 :
                                HAL_PNL_MIPI_DSI_DCS_SHORT_PACKET_ID_1 ;

             stT0.u8Data0  = u8Cmd;
             stT0.u8Data1  = *(pu8ParamList);
        }
        else if(u8Count==1)
        {
             stT0.u8DataId =
                 enPacketType == E_HAL_PNL_MIPI_DSI_PACKET_TYPE_GENERIC ?
                                 HAL_PNL_MIPI_DSI_GERNERIC_SHORT_PACKET_ID_0 :
                                 HAL_PNL_MIPI_DSI_DCS_SHORT_PACKET_ID_0;
             stT0.u8Data0  = u8Cmd;
             stT0.u8Data1  = 0;
        }
    }

    PNL_DBG(PNL_DBG_LEVEL_RW_PACKET, "%s %d: stT0 = %08lx\n", __FUNCTION__, 1467, HAL_PNL_MERGE_MIPIDSI_T0INS(stT0));

    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_INTSTA>>1), 0, DSI_CMD_DONE_INT_FLAG);

    u32T0Data = HAL_PNL_MERGE_MIPIDSI_T0INS(stT0);
    W4BYTE(DSI_CMDQ_BASE +(u16CmdqIdx*2),  u32T0Data);

    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_CMDQ_CON>>1), 1, DSI_CMDQ_SIZE);
    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_START>>1), 0, DSI_DSI_START);
    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_START>>1), 1, DSI_DSI_START);

    do
    {
        DrvPnlOsUsSleep(1);
        u32DsiIntSta =R4BYTE(DSI_REG_BASE + (REG_DSI_INTSTA>>1));
        u32TimeOut--;
     } while( !(u32DsiIntSta & DSI_CMD_DONE_INT_FLAG) && u32TimeOut);
      WriteLongRegBit(DSI_REG_BASE +(REG_DSI_INTSTA>>1), 0, DSI_CMD_DONE_INT_FLAG);

    if(u32TimeOut == 0)
    {
        PNL_ERR("%s %d: CMD Done Time Out, DsiIntSta=%lx\n",  __FUNCTION__,  1489, u32DsiIntSta);
    }

    return 1;
}

unsigned char HalPnlSetMipiDsiLongPacket(HalPnlMipiDsiPacketType_e enPacketType, unsigned char u8Count, unsigned char u8Cmd, unsigned char *pu8ParamList)
{
    unsigned char  i;
    unsigned char  u8CmdStIdx = 0;
    HalPnlMipiDsiT2Ins_t stT2;
    HalPnlMipiDsiCmdqConfig_t stCmdqCfg;
    HalPnlMipiDsiCmdq_t stCmdqDataSeq;
    unsigned char u8CMDQNum = 0;
    long unsigned int u32DsiIntSta = 0;
    unsigned char bFirstCmd = 0;
    long unsigned int u32TimeOut = 0xFF;
    long unsigned int u32Data;

    if(pu8ParamList == NULL)
    {
        PNL_ERR("%s %d: pu8ParamList NULL \n", __FUNCTION__, 1528);
        return 0;
    }

    stCmdqCfg.u8Bta   = 0;
    stCmdqCfg.u8Hs    = 0;
    stCmdqCfg.u8Type  = 2;
    stCmdqCfg.u8Te    = 0;
    stCmdqCfg = stCmdqCfg;

    stT2.u8Confg = 0x02;
    stT2.u8DataId =
        enPacketType == E_HAL_PNL_MIPI_DSI_PACKET_TYPE_GENERIC ?
                        HAL_PNL_MIPI_DSI_GERNERIC_LONG_WRITE_PACKET_ID :
                        HAL_PNL_MIPI_DSI_DCS_LONG_WRITE_PACKET_ID;
    stT2.u16Wc = u8Count;

    u32Data = HAL_PNL_MERGE_MIPIDSI_T2INS(stT2);
    W4BYTE(DSI_CMDQ_BASE +(0),  u32Data);

    u8CMDQNum = (u8Count/4);
    u8CmdStIdx = 1;

    for(i=0; i <u8CMDQNum ; i++)
    {
        if(!bFirstCmd)
        {
            stCmdqDataSeq.byte0 = u8Cmd;
            bFirstCmd = 1;
        }
        else
        {
            stCmdqDataSeq.byte0 = *pu8ParamList;
            pu8ParamList += 1;
        }
        stCmdqDataSeq.byte1 = *pu8ParamList;
        pu8ParamList += 1;
        stCmdqDataSeq.byte2 = *pu8ParamList;
        pu8ParamList += 1;
        stCmdqDataSeq.byte3 = *pu8ParamList;
        pu8ParamList += 1;

        W4BYTE(DSI_CMDQ_BASE +((u8CmdStIdx)*2),  AS_UINT32(&stCmdqDataSeq));
        u8CmdStIdx++;
    }

    u8CMDQNum += (u8Count % 4) ? 1 : 0;

    stCmdqDataSeq.byte0 = 0x0;
    stCmdqDataSeq.byte1 = 0x0;
    stCmdqDataSeq.byte2 = 0x0;
    stCmdqDataSeq.byte3 = 0x0;

    if((u8Count % 4) == 3)
    {
        if(!bFirstCmd)
        {
            stCmdqDataSeq.byte0=u8Cmd;
            bFirstCmd = 1;
        }
        else
        {
            stCmdqDataSeq.byte0=*pu8ParamList;
            pu8ParamList += 1;
        }
        stCmdqDataSeq.byte1 = *pu8ParamList;
        pu8ParamList += 1;
        stCmdqDataSeq.byte2 = *pu8ParamList;
        pu8ParamList += 1;

        if(u8Count == 3)
        {
            u8CmdStIdx = 1;
        }
        u32Data = HAL_PNL_MERGE_MIPIDSI_CMDQ(stCmdqDataSeq);
        W4BYTE(DSI_CMDQ_BASE +(u8CmdStIdx*2),  u32Data);
    }
    else if((u8Count%4) == 2)
    {
        if(!bFirstCmd)
        {
            stCmdqDataSeq.byte0 = u8Cmd;
            bFirstCmd = 1;
        }
        else
        {
            stCmdqDataSeq.byte0 = *pu8ParamList;
            pu8ParamList += 1;
        }
        stCmdqDataSeq.byte1 = *pu8ParamList;
        pu8ParamList += 1;

        u32Data = HAL_PNL_MERGE_MIPIDSI_CMDQ(stCmdqDataSeq);
        W4BYTE(DSI_CMDQ_BASE +(u8CmdStIdx*2),  u32Data);
    }
    else if((u8Count%4) == 1)
    {
         if(!bFirstCmd)
         {
            stCmdqDataSeq.byte0 = u8Cmd;
            bFirstCmd = 1;
        }
        else
        {
            stCmdqDataSeq.byte0=*pu8ParamList;
            pu8ParamList+=1;
        }
       u32Data = HAL_PNL_MERGE_MIPIDSI_CMDQ(stCmdqDataSeq);
       W4BYTE(DSI_CMDQ_BASE +(u8CmdStIdx*2),  u32Data);
    }

    u8CMDQNum += 1;

    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_INTSTA>>1), 0, DSI_CMD_DONE_INT_FLAG);

    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_CMDQ_CON>>1), u8CMDQNum, DSI_CMDQ_SIZE);

    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_START>>1), 0, DSI_DSI_START);
    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_START>>1), 1, DSI_DSI_START);

    do
    {
        DrvPnlOsUsSleep(1);
        u32DsiIntSta =R4BYTE(DSI_REG_BASE + (REG_DSI_INTSTA>>1));
        u32TimeOut --;
    } while( !(u32DsiIntSta & DSI_CMD_DONE_INT_FLAG) && u32TimeOut);
    WriteLongRegBit(DSI_REG_BASE +(REG_DSI_INTSTA>>1), 0, DSI_CMD_DONE_INT_FLAG);

    if(u32TimeOut == 0)
    {
      PNL_ERR("%s %d: CMD(%x),Cnt:%d Done Time Out, DsiIntSta=%lx\n",
        __FUNCTION__, 1686, u8Cmd, u8Count, u32DsiIntSta);
    }
    else
    {
        PNL_DBG(PNL_DBG_LEVEL_RW_PACKET,"%s %d, CMD(%x), Cnt:%d, TimeOut:%ld\n",
            __FUNCTION__, 1691, u8Cmd, u8Count, 0xFF-u32TimeOut);
    }
    return 1;
}

unsigned char HalPnlSetMipiDsiPhyTimConfig(HalPnlMipiDsiConfig_t *pstMipiDsiCfg)
{
    HalPnlMipiDsiPhyTimCon0Reg_t stTimCon0 = {0, 0, 0, 0};
    HalPnlMipiDsiPhyTimCon1Reg_t stTimCon1 = {0, 0, 0, 0};
    HalPnlMipiDsiPhyTimCon2Reg_t stTimCon2 = {0, 0, 0, 0};
    HalPnlMipiDsiPhyTimCon3Reg_t stTimCon3 = {0, 0, 0, 0};
    long unsigned int lane_no = pstMipiDsiCfg->enLaneNum == E_HAL_PNL_MIPI_DSI_LANE_4 ? 4 :
                  pstMipiDsiCfg->enLaneNum == E_HAL_PNL_MIPI_DSI_LANE_3 ? 3 :
                  pstMipiDsiCfg->enLaneNum == E_HAL_PNL_MIPI_DSI_LANE_2 ? 2 :
                                                                          1;
    long unsigned int cycle_time;
    long unsigned int ui;
    long unsigned int u32Data;

    ui = _HalPnlGetMipiUi(pstMipiDsiCfg);
    cycle_time = ui*8;

    PNL_DBG(PNL_DBG_LEVEL_HAL, "Ui=%lx, Cycle=%lx\n", ui, cycle_time);

    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: HsTrail=%lx HsPrpr=%lx HsZero=%lx ClkHsPrpr=%lx ClkHsExit=%lx ClkTrail=%lx ClkZero=%lx ClkHsPost=%lx DahsExit=%lx Lpx=%lx TaGet=%lx TaSure=%lx TaGo=%lx\n",
        __FUNCTION__, 1820,
         ((long unsigned int)(70000UL+(4*ui))/cycle_time),
         ((long unsigned int)(62500UL+(5*ui))/cycle_time),
         ((long unsigned int)(105000UL+(7*ui))/cycle_time),
         ((long unsigned int)65000UL/cycle_time),
         ((long unsigned int)200000UL/cycle_time),
         ((long unsigned int)120000UL/cycle_time),
         ((long unsigned int)300000UL/cycle_time),
         ((long unsigned int)(70000UL+(54*ui))/cycle_time),
         ((long unsigned int)200000UL/cycle_time),
         ((long unsigned int)62500UL/cycle_time),
         ((long unsigned int)(5*62500UL)/cycle_time),
         ((long unsigned int)(3*62500UL/2)/cycle_time),
         ((long unsigned int)(4*62500UL)/cycle_time)
        );

    stTimCon0.u8HsTrail    =(pstMipiDsiCfg->u8HsTrail == 0) ? NS_TO_CYCLE(((lane_no * 4 * ui) + 60), cycle_time) : pstMipiDsiCfg->u8HsTrail;

    stTimCon0.u8HsPrpr     = (pstMipiDsiCfg->u8HsPrpr == 0) ? NS_TO_CYCLE((60 + 5 * ui), cycle_time) : pstMipiDsiCfg->u8HsPrpr;

    if (stTimCon0.u8HsPrpr == 0)
    {
        stTimCon0.u8HsPrpr = 1;
    }

    stTimCon0.u8HsZero  = (pstMipiDsiCfg->u8HsZero == 0) ? NS_TO_CYCLE((0xC8 + 0x0a * ui - stTimCon0.u8HsPrpr * cycle_time), cycle_time) : pstMipiDsiCfg->u8HsZero;

    stTimCon0.u8Lpx     = (pstMipiDsiCfg->u8Lpx == 0) ? NS_TO_CYCLE(130, cycle_time) : pstMipiDsiCfg->u8Lpx;
    if(stTimCon0.u8Lpx == 0) stTimCon0.u8Lpx = 1;

    stTimCon1.u8TaGet      = (pstMipiDsiCfg->u8TaGet == 0) ? (5 * stTimCon0.u8Lpx) : pstMipiDsiCfg->u8TaGet;
    stTimCon1.u8TaSure     = (pstMipiDsiCfg->u8TaSure == 0) ? (3 * stTimCon0.u8Lpx / 2) : pstMipiDsiCfg->u8TaSure;
    stTimCon1.u8TaGo       = (pstMipiDsiCfg->u8TaGo == 0) ? (4 * stTimCon0.u8Lpx) : pstMipiDsiCfg->u8TaGo;
    stTimCon1.u8DaHsExit  = (pstMipiDsiCfg->u8DaHsExit == 0) ? (2 * stTimCon0.u8Lpx) : pstMipiDsiCfg->u8DaHsExit;

    stTimCon2.u8ClkTrail    = ((pstMipiDsiCfg->u8ClkTrail == 0) ? NS_TO_CYCLE(0x64, cycle_time) : pstMipiDsiCfg->u8ClkTrail) + 0x0a;
    if (stTimCon2.u8ClkTrail < 2)
    {
        stTimCon2.u8ClkTrail = 2;
    }

    stTimCon2.u8ContDet     = pstMipiDsiCfg->u8ContDet;

    stTimCon3.u8ClkHsPrpr   = (pstMipiDsiCfg->u8ClkHsPrpr == 0) ? NS_TO_CYCLE(0x40, cycle_time) : pstMipiDsiCfg->u8ClkHsPrpr;

    if(stTimCon3.u8ClkHsPrpr == 0)
    {
        stTimCon3.u8ClkHsPrpr = 1;
    }

    stTimCon2.u8ClkZero = (pstMipiDsiCfg->u8ClkZero == 0) ? NS_TO_CYCLE(0x190 - stTimCon3.u8ClkHsPrpr * cycle_time, cycle_time) : pstMipiDsiCfg->u8ClkZero;
    stTimCon2.RSV8 =0x01;
    stTimCon3.u8ClkHsExit= (pstMipiDsiCfg->u8ClkHsExit == 0) ? (2 * stTimCon0.u8Lpx) : pstMipiDsiCfg->u8ClkHsExit;

    stTimCon3.u8ClkHsPost= (pstMipiDsiCfg->u8ClkHsPost == 0) ? NS_TO_CYCLE((80 + 52 * ui), cycle_time) : pstMipiDsiCfg->u8ClkHsPost;

    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: HsTrail=%x, HsZero=%x, HsPrpr=%x, Lpx=%x TaGet=%x, TaSure=%x, TaGo=%x, ClkTrail=%x, u8ClkZero=%x, ClkHsPrpr=%x \n",
        __FUNCTION__, 1889,
        stTimCon0.u8HsTrail, stTimCon0.u8HsZero, stTimCon0.u8HsPrpr, stTimCon0.u8Lpx,
        stTimCon1.u8TaGet, stTimCon1.u8TaSure, stTimCon1.u8TaGo,
        stTimCon2.u8ClkTrail, stTimCon2.u8ClkZero, stTimCon3.u8ClkHsPrpr);

    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: TimeCon: %08lx %08lx %08lx %08lx\n",
        __FUNCTION__, 1895,
        HAL_PNL_MERGE_MIPIDSI_TIMECON0(stTimCon0),
        HAL_PNL_MERGE_MIPIDSI_TIMECON1(stTimCon1),
        HAL_PNL_MERGE_MIPIDSI_TIMECON2(stTimCon2),
        HAL_PNL_MERGE_MIPIDSI_TIMECON3(stTimCon3));

    u32Data = HAL_PNL_MERGE_MIPIDSI_TIMECON0(stTimCon0);
    W4BYTE(DSI_REG_BASE + (REG_DSI_PHY_TIMCON0>>1),  u32Data);

    u32Data = HAL_PNL_MERGE_MIPIDSI_TIMECON1(stTimCon1);
    W4BYTE(DSI_REG_BASE + (REG_DSI_PHY_TIMCON1>>1), u32Data);

    u32Data = HAL_PNL_MERGE_MIPIDSI_TIMECON2(stTimCon2);
    W4BYTE(DSI_REG_BASE + (REG_DSI_PHY_TIMCON2>>1), u32Data);

    u32Data = HAL_PNL_MERGE_MIPIDSI_TIMECON3(stTimCon3);
    W4BYTE(DSI_REG_BASE + (REG_DSI_PHY_TIMCON3>>1), u32Data);

    return 1;
}

unsigned char HalPnlSetMipiDsiVideoTimingConfig(HalPnlMipiDsiConfig_t *pstMipiDsiCfg, HalPnlHwMipiDsiConfig_t *pstHwCfg)
{
    long unsigned int horizontal_sync_active_byte = 0;
    long unsigned int horizontal_backporch_byte = 0;
    long unsigned int horizontal_frontporch_byte = 0;
    long unsigned int horizontal_active_byte = 0;
    long unsigned int horizontal_bllp_byte;
    long unsigned int dsiTmpBufBpp;
    long unsigned int u32LaneNum = pstMipiDsiCfg->enLaneNum == E_HAL_PNL_MIPI_DSI_LANE_4 ? 4 :
                     pstMipiDsiCfg->enLaneNum == E_HAL_PNL_MIPI_DSI_LANE_3 ? 3 :
                     pstMipiDsiCfg->enLaneNum == E_HAL_PNL_MIPI_DSI_LANE_2 ? 2 :
                                                                             1 ;
    if(pstMipiDsiCfg->enFormat == E_HAL_PNL_MIPI_DSI_RGB565)
    {
        dsiTmpBufBpp = 16;
    }
    else if( (pstMipiDsiCfg->enFormat == E_HAL_PNL_MIPI_DSI_RGB888 ||
              pstMipiDsiCfg->enFormat == E_HAL_PNL_MIPI_DSI_LOOSELY_RGB666))
    {
        dsiTmpBufBpp = 24;
    }
    else if( (pstMipiDsiCfg->enFormat == E_HAL_PNL_MIPI_DSI_RGB666) )
    {
        dsiTmpBufBpp = 18;
    }
    else
    {
        dsiTmpBufBpp = 24;
    }

    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: Lane:%ld, Bpp:%s(%ld), Ctrl:%s\n",
        __FUNCTION__, 1957,
        u32LaneNum,
        PARSING_HAL_MIPI_DSI_FMT(pstMipiDsiCfg->enFormat), dsiTmpBufBpp,
        PARSING_HAL_MIPI_DSI_CTRL(pstMipiDsiCfg->enCtrl));

    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: VTotal=%d, VPW=%d, VBP=%d, VFP=%d\n",
        __FUNCTION__, 1963,
        pstMipiDsiCfg->u16Vactive + pstMipiDsiCfg->u16Vpw + pstMipiDsiCfg->u16Vbp + pstMipiDsiCfg->u16Vfp,
        pstMipiDsiCfg->u16Vpw,pstMipiDsiCfg->u16Vbp, pstMipiDsiCfg->u16Vfp);

    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: HTotal=%d, HPW=%d, HBP= %d, HFP=%d, BLLP=%d\n",
        __FUNCTION__, 1968,
        pstMipiDsiCfg->u16Hactive + pstMipiDsiCfg->u16Hpw + pstMipiDsiCfg->u16Hbp + pstMipiDsiCfg->u16Hfp + pstMipiDsiCfg->u16Bllp,
        pstMipiDsiCfg->u16Hpw, pstMipiDsiCfg->u16Hbp, pstMipiDsiCfg->u16Hfp, pstMipiDsiCfg->u16Bllp);

    W4BYTE(DSI_REG_BASE +(REG_DSI_VACT_NL>>1), pstMipiDsiCfg->u16Vactive);
    W4BYTE(DSI_REG_BASE +(REG_DSI_VSA_NL>>1),  pstMipiDsiCfg->u16Vpw);
    W4BYTE(DSI_REG_BASE +(REG_DSI_VBP_NL>>1),  pstMipiDsiCfg->u16Vbp);
    W4BYTE(DSI_REG_BASE +(REG_DSI_VFP_NL>>1),  pstMipiDsiCfg->u16Vfp);

    if (pstMipiDsiCfg->enCtrl == E_HAL_PNL_MIPI_DSI_SYNC_EVENT || pstMipiDsiCfg->enCtrl == E_HAL_PNL_MIPI_DSI_BURST_MODE )
    {
        if(((pstMipiDsiCfg->u16Hbp+ pstMipiDsiCfg->u16Hpw)* dsiTmpBufBpp)/8 > 9)
        {
            horizontal_backporch_byte = (((pstMipiDsiCfg->u16Hbp+ pstMipiDsiCfg->u16Hpw)* dsiTmpBufBpp)/8 - 10);
        }
        else
        {
            horizontal_backporch_byte = 1;
        }
    }
    else
    {
        if( ((pstMipiDsiCfg->u16Hpw * dsiTmpBufBpp)/8) < 9)
        {
            PNL_ERR("%s %d: horizontal_sync_active byte count less than 9\n", __FUNCTION__, 1996);
        }
        horizontal_sync_active_byte = (((pstMipiDsiCfg->u16Hpw * dsiTmpBufBpp)/8) > 9) ? ( (pstMipiDsiCfg->u16Hpw* dsiTmpBufBpp)/8 - 10):0;

        if( ((pstMipiDsiCfg->u16Hbp * dsiTmpBufBpp)/8) < 9)
        {
            PNL_ERR("%s %d: horizontal_backporch byte count less than 9 \n", __FUNCTION__, 2003);
            PNL_ERR("%s %d: horizontal_backporch_byte = %ld \n",  __FUNCTION__, 2004, (pstMipiDsiCfg->u16Hbp * dsiTmpBufBpp)/8);
        }
        horizontal_backporch_byte =    (((pstMipiDsiCfg->u16Hbp * dsiTmpBufBpp)/8) > 9 )? ( (pstMipiDsiCfg->u16Hbp * dsiTmpBufBpp)/8 - 10):0;
    }

    horizontal_frontporch_byte  = ((pstMipiDsiCfg->u16Hfp* dsiTmpBufBpp)/8 > 12) ?((pstMipiDsiCfg->u16Hfp* dsiTmpBufBpp)/8 - 12) : 0;
    horizontal_bllp_byte = ((pstMipiDsiCfg->u16Bllp* dsiTmpBufBpp)/8 >6)?    ((pstMipiDsiCfg->u16Bllp* dsiTmpBufBpp)/8 -6):0;

    if( horizontal_frontporch_byte > ( (pstMipiDsiCfg->u8ClkHsExit + pstMipiDsiCfg->u8Lpx + pstMipiDsiCfg->u8HsPrpr + pstMipiDsiCfg->u8HsZero)* u32LaneNum))
    {
        horizontal_frontporch_byte -= ( (pstMipiDsiCfg->u8ClkHsExit + pstMipiDsiCfg->u8Lpx + pstMipiDsiCfg->u8HsPrpr + pstMipiDsiCfg->u8HsZero)* u32LaneNum);
    }
    else
    {
        horizontal_frontporch_byte = 1;
    }

    horizontal_active_byte = (dsiTmpBufBpp*pstMipiDsiCfg->u16Hactive)/8;

    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: Byte HAC=%ld, HSA=%ld, HBP=%ld, HFP=%ld\n",
        __FUNCTION__, 2027, horizontal_active_byte, horizontal_sync_active_byte, horizontal_backporch_byte, horizontal_frontporch_byte);

    horizontal_active_byte = horizontal_active_byte ? horizontal_active_byte : 1;
    horizontal_sync_active_byte = horizontal_sync_active_byte ? horizontal_sync_active_byte : 1;
    horizontal_backporch_byte = horizontal_backporch_byte ? horizontal_backporch_byte : 1;
    horizontal_frontporch_byte = horizontal_frontporch_byte ? horizontal_frontporch_byte : 1;

    W4BYTE(DSI_REG_BASE +(REG_DSI_HSA_WC>>1),  ALIGN_TO(horizontal_sync_active_byte,4));
    W4BYTE(DSI_REG_BASE +(REG_DSI_HBP_WC>>1),  ALIGN_TO(horizontal_backporch_byte,4));
    W4BYTE(DSI_REG_BASE +(REG_DSI_HFP_WC>>1),  ALIGN_TO(horizontal_frontporch_byte,4));
    W4BYTE(DSI_REG_BASE +(REG_DSI_BLLP_WC>>1), ALIGN_TO(horizontal_bllp_byte,4));
    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_PSCON>>1), ALIGN_TO(horizontal_active_byte,4) ,DSI_TDSI_PS_WC);

    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: PS_WC = 0x%lx \n",  __FUNCTION__, 2041, R4BYTE(DSI_REG_BASE +(REG_DSI_PSCON>>1)) & 0x1FFF);
    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: HSA_WC= 0x%lx \n",  __FUNCTION__, 2042, R4BYTE(DSI_REG_BASE +(REG_DSI_HSA_WC>>1)));
    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: HBP_WC= 0x%lx \n",  __FUNCTION__, 2043, R4BYTE(DSI_REG_BASE +(REG_DSI_HBP_WC>>1)));
    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: HFP_WC= 0x%lx \n",  __FUNCTION__, 2044, R4BYTE(DSI_REG_BASE +(REG_DSI_HFP_WC>>1)));

    pstHwCfg->u16Vact = pstMipiDsiCfg->u16Vactive;
    pstHwCfg->u16Vbp = pstMipiDsiCfg->u16Vbp;
    pstHwCfg->u16Vfp = pstMipiDsiCfg->u16Vfp;
    pstHwCfg->u16Vsa = pstMipiDsiCfg->u16Vpw;

    pstHwCfg->u16Hact = ALIGN_TO(horizontal_active_byte, 4);
    pstHwCfg->u16Hbp  = ALIGN_TO(horizontal_backporch_byte, 4);
    pstHwCfg->u16Hfp  = ALIGN_TO(horizontal_frontporch_byte, 4);
    pstHwCfg->u16Hsa  = ALIGN_TO(horizontal_sync_active_byte, 4);

    if(pstMipiDsiCfg->enFormat == E_HAL_PNL_MIPI_DSI_RGB565)
    {
        W4BYTEMSK(DSI_REG_BASE +(REG_DSI_PSCON>>1), 0<<16 ,DSI_DSI_PS_SEL);
    }
    else if (pstMipiDsiCfg->enFormat == E_HAL_PNL_MIPI_DSI_RGB666)
    {
        W4BYTEMSK(DSI_REG_BASE +(REG_DSI_PSCON>>1), 1<<16 ,DSI_DSI_PS_SEL);
    }
    else if (pstMipiDsiCfg->enFormat == E_HAL_PNL_MIPI_DSI_LOOSELY_RGB666)
    {
        W4BYTEMSK(DSI_REG_BASE +(REG_DSI_PSCON>>1), 2<<16 ,DSI_DSI_PS_SEL);
    }
    else if (pstMipiDsiCfg->enFormat == E_HAL_PNL_MIPI_DSI_RGB888)
    {
        W4BYTEMSK(DSI_REG_BASE +(REG_DSI_PSCON>>1), 3<<16 ,DSI_DSI_PS_SEL);
    }

    return 1;
}

void HalPnlGetMipiDsiReg(long unsigned int u32Addr, long unsigned int *pu32Val)
{
    *pu32Val =  R4BYTE(u32Addr);
}

void HalPnlSetMipiDsiChSel(HalPnlMipiDsiConfig_t *pstMipiDisCfg)
{
    short unsigned int u16ClkLane;
    PNL_DBG(PNL_DBG_LEVEL_HAL, "%s %d: CH: %d %d %d %d %d\n",
        __FUNCTION__, 2087,
        pstMipiDisCfg->enCh[0], pstMipiDisCfg->enCh[1], pstMipiDisCfg->enCh[2],
        pstMipiDisCfg->enCh[3], pstMipiDisCfg->enCh[4]);

    u16ClkLane = 1 << (pstMipiDisCfg->enCh[0] + 2);
    W2BYTEMSK(REG_DPHY_03_L, u16ClkLane | 0x0080, 0x00FC);
    W2BYTEMSK(REG_DPHY_06_L, (pstMipiDisCfg->enCh[0] << 12)|(pstMipiDisCfg->enCh[0] << 2), PNL_BIT12|PNL_BIT13|PNL_BIT14|PNL_BIT4|PNL_BIT3|PNL_BIT2 );
    W2BYTEMSK(REG_DPHY_0A_L, (pstMipiDisCfg->enCh[1] << 12)|(pstMipiDisCfg->enCh[1] << 2), PNL_BIT12|PNL_BIT13|PNL_BIT14|PNL_BIT4|PNL_BIT3|PNL_BIT2);
    W2BYTEMSK(REG_DPHY_0E_L, (pstMipiDisCfg->enCh[2] << 12)|(pstMipiDisCfg->enCh[2] << 2), PNL_BIT12|PNL_BIT13|PNL_BIT14|PNL_BIT4|PNL_BIT3|PNL_BIT2);
    W2BYTEMSK(REG_DPHY_22_L, (pstMipiDisCfg->enCh[3] << 12)|(pstMipiDisCfg->enCh[3] << 2), PNL_BIT12|PNL_BIT13|PNL_BIT14|PNL_BIT4|PNL_BIT3|PNL_BIT2);
    W2BYTEMSK(REG_DPHY_25_L, (pstMipiDisCfg->enCh[4] << 12)|(pstMipiDisCfg->enCh[4] << 2), PNL_BIT12|PNL_BIT13|PNL_BIT14|PNL_BIT4|PNL_BIT3|PNL_BIT2);
}

void HalPnlSetMipiDsiChPolarity(unsigned char *pu8ChPol)
{
    short unsigned int u16ChPol[5] = {1, 1, 1, 1, 1};
    unsigned char i;

    for(i=0; i<5; i++)
    {
        u16ChPol[i] = pu8ChPol[i] ? 1 : 0;
    }

    W2BYTEMSK(REG_DPHY_06_L, u16ChPol[0], 0x0001);
    W2BYTEMSK(REG_DPHY_0A_L, u16ChPol[1], 0x0001);
    W2BYTEMSK(REG_DPHY_0E_L, u16ChPol[2], 0x0001);
    W2BYTEMSK(REG_DPHY_22_L, u16ChPol[3], 0x0001);
    W2BYTEMSK(REG_DPHY_25_L, u16ChPol[4], 0x0001);
}

void HalPnlSetMipiDsiPatGen(void)
{
    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_BIST_CON>>1), DSI_SELF_PAT_MODE, DSI_SELF_PAT_MODE);
    W4BYTEMSK(DSI_REG_BASE +(REG_DSI_BIST_PATTE_RN>>1), 0x00FFFF, 0xFFFF);
}

long unsigned int HalPnlClkMapMipiTxDsiToIdx(long unsigned int u32ClkRate)
{
    long unsigned int u32ClkIdx;

    u32ClkIdx = u32ClkRate == 0            ? 0x0000 :
                u32ClkRate <= CLK_MHZ(108) ? 0x0003 :
                u32ClkRate <= CLK_MHZ(144) ? 0x0002 :
                u32ClkRate <= CLK_MHZ(160) ? 0x0001 :
                u32ClkRate <= CLK_MHZ(216) ? 0x0004 :
                u32ClkRate <= CLK_MHZ(240) ? 0x0005 :
                                             0x0000;
    return u32ClkIdx;
}

long unsigned int HalPnlClkMapMipiTxDsiToRate(long unsigned int u32ClkIdx)
{
    long unsigned int u32ClkRate;
    u32ClkRate= u32ClkIdx == 0x0000 ? 0 :
                u32ClkIdx == 0x0001 ? CLK_MHZ(160) :
                u32ClkIdx == 0x0002 ? CLK_MHZ(144) :
                u32ClkIdx == 0x0003 ? CLK_MHZ(108) :
                u32ClkIdx == 0x0004 ? CLK_MHZ(216) :
                u32ClkIdx == 0x0005 ? CLK_MHZ(240) :
                                      0;
    return u32ClkRate;
}

void HalPnlClkSetMipiTxDsi(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16RegVal;

    u16RegVal = u32ClkRate << 10;
    u16RegVal |= bEn ? 0x0000 : 0x0100;
    W2BYTEMSK(REG_CLKGEN_5E_L, u16RegVal, 0x1F00);
}

void HalPnlClkGetMipiTxDsi(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;
    u16Val = R2BYTE(REG_CLKGEN_5E_L) & 0x1F00;

    *pbEn = (u16Val & 0x0100) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 10) & 0x0007;
}
