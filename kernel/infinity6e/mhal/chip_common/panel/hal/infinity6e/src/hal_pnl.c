#include "../../pub/pnl_debug.h"
#include "../inc/hal_pnl_util.h"
#include "../inc/hal_pnl_lpll_tbl.h"
#include "cam_os_wrapper.h"
#include "../../../drv/pnl/inc/drv_pnl_os.h"
#include "../../pub/hal_pnl_st.h"
#include "../../../drv/pnl/inc/drv_pnl_ctx.h"

#define PNL_W2BYTEMSK(addr, val, mask) (*(volatile u16 *)(addr) = (*(volatile u16 *)(addr) & ~(mask)) | ((val) & (mask)))

short unsigned int HalPnlGetLpllIdx(long unsigned int u32Dclk);
void HalPnlSetLSSC(unsigned char u8SscEn, long unsigned int u32SSCStep, long unsigned int u32SSCSpan);
short unsigned int HalPnlGetLpllGain(short unsigned int u16Idx);
short unsigned int HalPnlGetLpllDiv(short unsigned int u16Idx);
void HalPnlSetChipTop(long unsigned int u32Mode);
void HalPnlIfSetOutFormatConfig(short unsigned int eFormatMode);
void HalPnlDumpLpllSetting(short unsigned int u16Idx);
void HalPnlSetLpllSet(long unsigned int u32LpllSet);
void HalPnlUnifiedSetMLSwap(unsigned char bSwap);
void HalPnlUnifiedSetFixedClk(long unsigned int u32FixedClkRate);
void HalPnlEnableBT656(unsigned char u8En);
void HalPnlPowerOnBT656(void);
void HalPnlSetVSyncSt(short unsigned int u16Val);
void HalPnlSetVSyncEnd(short unsigned int u16Val);
void HalPnlSetVfdeSt(short unsigned int u16Val);
void HalPnlSetVfdeEnd(short unsigned int u16Val);
void HalPnlSetVdeSt(short unsigned int u16Val);
void HalPnlSetVdeEnd(short unsigned int u16Val);
void HalPnlSetVtt(short unsigned int u16Val);
void HalPnlSetHSyncSt(short unsigned int u16Val);
void HalPnlSetHSyncEnd(short unsigned int u16Val);
void HalPnlSetHfdeSt(short unsigned int u16Val);
void HalPnlSetHfdeEnd(short unsigned int u16Val);
void HalPnlSetHdeSt(short unsigned int u16Val);
void HalPnlSetHdeEnd(short unsigned int u16Val);
void HalPnlSetHtt(short unsigned int u16Val);
void HalPnlSetOpenLpllCLK(unsigned char bLpllClk);
void HalPnlSetFrameColorEn(unsigned char bEn);
void HalPnlSetFrameColor(short unsigned int u16R, short unsigned int u16G, short unsigned int u16B);
void HalPnlSetClkInv(unsigned char bEn);
void HalPnlSetVsyncInv(unsigned char bEn);
void HalPnlSetBt656ClkInv(unsigned char bEn);
void HalPnlSetHsyncInv(unsigned char bEn);
void HalPnlSetDeInv(unsigned char bEn);
void HalPnlSetVsynRefMd(unsigned char bEn);
void HalPnlW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Msk);
void HalPnlResetOdclk(unsigned char bEn);
void HalPnlSetY2RMatrix(unsigned char bEn);
#define _HAL_PNL_C_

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

long unsigned int gu32JTAGmode;

HalPnlLpllTbl_t LPLLSettingTBL[7][17] = {
    {
        {64, 0, 0x8000},
        {64, 1, 7},
        {65, 0, 3},
        {65, 32, 48},
        {65, 768, 3840},
        {66, 2, 3},
        {66, 80, 240},
        {67, 7, 7},
        {66, 0, 1792},
        {67, 16, 16},
        {64, 0, 2048},
        {64, 0, 256},
        {64, 0x2000, 0x2000},
        {64, 0, 1024},
        {64, 512, 512},
        {64, 0, 0x1000},
        {64, 0, 8},
    },
    {
        {64, 0, 0x8000},
        {64, 1, 7},
        {65, 0, 3},
        {65, 32, 48},
        {65, 1024, 3840},
        {66, 2, 3},
        {66, 64, 240},
        {67, 1, 7},
        {66, 0, 1792},
        {67, 0, 16},
        {64, 0, 2048},
        {64, 0, 256},
        {64, 0x2000, 0x2000},
        {64, 0, 1024},
        {64, 512, 512},
        {64, 0, 0x1000},
        {64, 0, 8},
    },
    {
        {64, 0, 0x8000},
        {64, 1, 7},
        {65, 0, 3},
        {65, 32, 48},
        {65, 1024, 3840},
        {66, 3, 3},
        {66, 64, 240},
        {67, 2, 7},
        {66, 0, 1792},
        {67, 0, 16},
        {64, 0, 2048},
        {64, 0, 256},
        {64, 0x2000, 0x2000},
        {64, 0, 1024},
        {64, 512, 512},
        {64, 0, 0x1000},
        {64, 0, 8},
    },
    {
        {64, 0, 0x8000},
        {64, 1, 7},
        {65, 0, 3},
        {65, 32, 48},
        {65, 1024, 3840},
        {66, 3, 3},
        {66, 128, 240},
        {67, 3, 7},
        {66, 0, 1792},
        {67, 0, 16},
        {64, 0, 2048},
        {64, 0, 256},
        {64, 0x2000, 0x2000},
        {64, 0, 1024},
        {64, 512, 512},
        {64, 0, 0x1000},
        {64, 0, 8},
    },
    {
        {64, 0, 0x8000},
        {64, 1, 7},
        {65, 0, 3},
        {65, 32, 48},
        {65, 1024, 3840},
        {66, 1, 3},
        {66, 240, 240},
        {67, 3, 7},
        {66, 0, 1792},
        {67, 0, 16},
        {64, 0, 2048},
        {64, 0, 256},
        {64, 0x2000, 0x2000},
        {64, 0, 1024},
        {64, 768, 768},
        {64, 0, 0x1000},
        {64, 0, 8},
    },
    {
        {64, 0, 0x8000},
        {64, 1, 7},
        {65, 0, 3},
        {65, 32, 48},
        {65, 1024, 3840},
        {66, 2, 3},
        {66, 240, 240},
        {67, 3, 7},
        {66, 0, 1792},
        {67, 0, 16},
        {64, 0, 2048},
        {64, 0, 256},
        {64, 0x2000, 0x2000},
        {64, 0, 1024},
        {64, 768, 768},
        {64, 0, 0x1000},
        {64, 0, 8},
    },
    {
        {64, 0, 0x8000},
        {64, 1, 7},
        {65, 0, 3},
        {65, 32, 48},
        {65, 1024, 3840},
        {66, 3, 3},
        {66, 240, 240},
        {67, 3, 7},
        {66, 0, 1792},
        {67, 0, 16},
        {64, 0, 2048},
        {64, 0, 256},
        {64, 0x2000, 0x2000},
        {64, 0, 1024},
        {64, 768, 768},
        {64, 0, 0x1000},
        {64, 0, 8},
    },
};

short unsigned int u16LoopGain[7] = {16, 8, 4, 2, 16, 16, 16};

short unsigned int u16LoopDiv[7] = {8, 8, 8, 8, 75, 150, 300};

short unsigned int HalPnlGetLpllIdx(long unsigned int u32Dclk)
{
    u16 uVar1;

    PNL_W2BYTEMSK(0xFD207198, 0xc, 0xf);
    if (u32Dclk < 0x2932e1)
    {
        return 0xff;
    }
    if (u32Dclk - 0x2932e1 < 2600000)
    {
        return 6;
    }
    if (u32Dclk - 0x50df21 < 5300000)
    {
        return 5;
    }
    if (u32Dclk - 0xa1be41 < 1900000)
    {
        return 4;
    }
    if (u32Dclk - 0xbebc21 < 12500000)
    {
        return 3;
    }
    if (u32Dclk + 0xfe8287bf < 25000000)
    {
        return 2;
    }
    if (u32Dclk + 0xfd050f7f < 50000000)
    {
        return 1;
    }
    if (u32Dclk + 0xfa0a1eff < 87500000)
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0xff;
    }
    return uVar1;
}

void HalPnlSetLSSC(unsigned char u8SscEn, long unsigned int u32SSCStep, long unsigned int u32SSCSpan)
{
    PNL_W2BYTEMSK(0xFD206738, u8SscEn ? 0x8000 : 0, 0x8000);
    PNL_W2BYTEMSK(0xFD206738, u32SSCStep, 0xfff);
    PNL_W2BYTEMSK(0xFD20673C, u32SSCSpan, 0x3fff);
}


short unsigned int HalPnlGetLpllGain(short unsigned int u16Idx)
{
    return u16LoopGain[u16Idx];
}

short unsigned int HalPnlGetLpllDiv(short unsigned int u16Idx)
{
    return u16LoopDiv[u16Idx];
}

void HalPnlSetChipTop(long unsigned int u32Mode)
{
    volatile u16 *puVar1;
    u16 uVar2;

    if (u32Mode == 0xd0)
    {
        puVar1 = (volatile u16 *)0xFD2079B0;
        uVar2 = (*(volatile u16 *)0xFD2079B0) & 0xffef;
    }
    else
    {
        if (u32Mode == 0xd1)
        {
            puVar1 = (volatile u16 *)0xFD2079B0;
            uVar2 = (*(volatile u16 *)0xFD2079B0) & 0xfff8 | 1;
            goto LAB_00084e2c;
        }
        if (u32Mode == 0xd2)
        {
            puVar1 = (volatile u16 *)0xFD2079B0;
            uVar2 = (*(volatile u16 *)0xFD2079B0) & 0xfff8 | 2;
            goto LAB_00084e2c;
        }
        if (u32Mode == 0xd3)
        {
            puVar1 = (volatile u16 *)0xFD2079B0;
            uVar2 = (*(volatile u16 *)0xFD2079B0) & 0xfff8 | 3;
            goto LAB_00084e2c;
        }
        if (u32Mode == 0xd4)
        {
            puVar1 = (volatile u16 *)0xFD2079B0;
            uVar2 = (*(volatile u16 *)0xFD2079B0) & 0xfff8 | 4;
            goto LAB_00084e2c;
        }
        if (u32Mode != 0xd5)
        {
            if (u32Mode == 0xd6)
            {
                puVar1 = (volatile u16 *)0xFD207980;
                uVar2 = (*(volatile u16 *)0xFD207980) & 0xffcf | 0x20;
            }
            else
            {
                if (u32Mode != 0xd7)
                {
                    CamOsPrintf("\x1b[1;31m[%s] set pad failed by mode %x\n\x1b[m", __FUNCTION__, u32Mode);
                    return;
                }
                puVar1 = (volatile u16 *)0xFD207980;
                uVar2 = (*(volatile u16 *)0xFD207980) & 0xffcf | 0x30;
            }
            goto LAB_00084e2c;
        }
        puVar1 = (volatile u16 *)0xFD207980;
        uVar2 = (*(volatile u16 *)0xFD207980) & 0xffcf;
    }
    uVar2 = uVar2 | 0x10;
LAB_00084e2c:
    *puVar1 = uVar2;
}

void HalPnlIfSetOutFormatConfig(short unsigned int eFormatMode)
{
    if (eFormatMode == 3)
    {
        (*(volatile u16 *)0xFD243440) = (*(volatile u16 *)0xFD243440) | 0x8000;
        (*(volatile u16 *)0xFD243490) = (*(volatile u16 *)0xFD243490) | 0x80;
    }
    else
    {
        (*(volatile u16 *)0xFD243440) = (u16)(((u32)(*(volatile u16 *)0xFD243440) << 0x11) >> 0x11);
        (*(volatile u16 *)0xFD243490) = (*(volatile u16 *)0xFD243490) & 0xff7f;
    }
}

void HalPnlDumpLpllSetting(short unsigned int u16Idx)
{
    HalPnlLpllTbl_t *pHVar1;
    u32 uVar2;
    volatile u16 *puVar3;
    int iVar4;

    pHVar1 = LPLLSettingTBL[u16Idx];
    for (iVar4 = 0; iVar4 < 0x11; iVar4++)
    {
        uVar2 = (u32)((HalPnlLpllTbl_t *)&pHVar1->address)->address;
        if (uVar2 != 0xff)
        {
            puVar3 = (volatile u16 *)((uVar2 << 2 | 0x206600) + 0xfd000000);
            *puVar3 = *puVar3 & ~pHVar1->mask | pHVar1->mask & pHVar1->value;
        }
        pHVar1 = pHVar1 + 1;
    }
}

void HalPnlSetLpllSet(long unsigned int u32LpllSet)
{
    (*(volatile u16 *)0xFD206720) = (short)u32LpllSet;
    (*(volatile u16 *)0xFD206724) = (u16)(u8)(u32LpllSet >> 0x10);
}

void HalPnlUnifiedSetMLSwap(unsigned char bSwap)
{
    PNL_W2BYTEMSK(0xFD243490, (bSwap != 0) ? 0x40 : 0, 0x40);
}

void HalPnlUnifiedSetFixedClk(long unsigned int u32FixedClkRate)
{
    if (u32FixedClkRate == 21600000)
    {
        PNL_W2BYTEMSK(0xFD207198, 8, 0xf);
    }
    else if (u32FixedClkRate == 43200000)
    {
        PNL_W2BYTEMSK(0xFD207198, 4, 0xf);
    }
    else
    {
        if (u32FixedClkRate != 86400000)
        {
            CamOsPrintf("\x1b[1;31m%s %d, Clock not set.fixed clock is only supported 21600000/43200000/86400000 Hz \n\x1b[m", __FUNCTION__, 0x11e);
            return;
        }
        (*(volatile u16 *)0xFD207198) = (*(volatile u16 *)0xFD207198) & 0xfff0;
    }
}

void HalPnlEnableBT656(unsigned char u8En)
{
    PNL_W2BYTEMSK(0xFD243014, u8En ? 0 : 0x1000, 0x1000);
    PNL_W2BYTEMSK(0xFD243014, u8En ? 0x4000 : 0, 0x4000);
    PNL_W2BYTEMSK(0xFD243014, u8En ? 0x8000 : 0, 0x8000);
    PNL_W2BYTEMSK(0xFD2434A0, u8En ? 1 : 0, 0x1);
    PNL_W2BYTEMSK(0xFD243520, u8En ? 0x10 : 0, 0x10);
}


void HalPnlPowerOnBT656(void)
{
    if (_gu32PnlDbgLevel & 0x2)
        CamOsPrintf("[HALPNL]%s %d:: BT656 power on\n", __FUNCTION__, 0x132);
    (*(volatile u16 *)0xFD2024CC) = (*(volatile u16 *)0xFD2024CC) & 0xf7ff;
    (*(volatile u16 *)0xFD226644) = (*(volatile u16 *)0xFD226644) & 0xffbf;
}

void HalPnlSetVSyncSt(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD243404, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetVSyncEnd(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD243408, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetVfdeSt(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD24340C, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetVfdeEnd(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD243410, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetVdeSt(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD243414, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetVdeEnd(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD243418, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetVtt(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD24341C, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetHSyncSt(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD243424, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetHSyncEnd(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD243428, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetHfdeSt(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD24342C, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetHfdeEnd(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD243430, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetHdeSt(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD243434, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetHdeEnd(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD243438, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetHtt(short unsigned int u16Val)
{
    PNL_W2BYTEMSK(0xFD24343C, (u16)(((u32)u16Val << 0x15) >> 0x15), 0x7ff);
}

void HalPnlSetOpenLpllCLK(unsigned char bLpllClk)
{
    PNL_W2BYTEMSK(0xFD207198, (bLpllClk != 0) ? 0xc : 1, 0xf);
}

void HalPnlSetFrameColorEn(unsigned char bEn)
{
    PNL_W2BYTEMSK(0xFD243440, (bEn != 0) ? 0x100 : 0, 0x100);
}

void HalPnlSetFrameColor(short unsigned int u16R, short unsigned int u16G, short unsigned int u16B)
{
    (*(volatile u16 *)0xFD243444) = u16B | u16G << 8;
    (*(volatile u16 *)0xFD243448) = u16R;
}

void HalPnlSetClkInv(unsigned char bEn)
{
    PNL_W2BYTEMSK(0xFD243520, (bEn) ? 1 : 0, 0x1);
}

void HalPnlSetVsyncInv(unsigned char bEn)
{
    PNL_W2BYTEMSK(0xFD243520, (bEn != 0) ? 2 : 0, 0x2);
}

void HalPnlSetBt656ClkInv(unsigned char bEn)
{
    PNL_W2BYTEMSK(0xFD243014, (bEn != 0) ? 0x2000 : 0, 0x2000);
}

void HalPnlSetHsyncInv(unsigned char bEn)
{
    PNL_W2BYTEMSK(0xFD243520, (bEn != 0) ? 4 : 0, 0x4);
}

void HalPnlSetDeInv(unsigned char bEn)
{
    PNL_W2BYTEMSK(0xFD243520, (bEn != 0) ? 8 : 0, 0x8);
}

void HalPnlSetVsynRefMd(unsigned char bEn)
{
    PNL_W2BYTEMSK(0xFD2430B4, (bEn != 0) ? 0x10 : 0, 0x10);
}

void HalPnlW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Msk)
{
    W2BYTEMSK(u32Reg, u16Val, u16Msk);
}

void HalPnlResetOdclk(unsigned char bEn)
{
    PNL_W2BYTEMSK(0xFD243004, (bEn != 0) ? 4 : 0, 0x4);
}

void HalPnlSetY2RMatrix(unsigned char bEn)
{
    (*(volatile u16 *)0xFD243440) = 0x1000;
    if (bEn == 1)
    {
        (*(volatile u16 *)0xFD243464) = 0x1001;
    }
    else
    {
        (*(volatile u16 *)0xFD243464) = 0;
    }
    (*(volatile u16 *)0xFD243468) = 0x8080;
    (*(volatile u16 *)0xFD24346C) = 0xcc4;
    (*(volatile u16 *)0xFD243470) = 0x950;
    (*(volatile u16 *)0xFD243474) = 0x3ffc;
    (*(volatile u16 *)0xFD243478) = 0x397e;
    (*(volatile u16 *)0xFD24347C) = 0x950;
    (*(volatile u16 *)0xFD243480) = 0x3cde;
    (*(volatile u16 *)0xFD243484) = 0x3ffe;
    (*(volatile u16 *)0xFD243488) = 0x950;
    (*(volatile u16 *)0xFD24348C) = 0x1024;
}

