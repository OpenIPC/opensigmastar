#define _HAL_DISP_CLK_C_

#include "../../../drv/disp/inc/drv_disp_os.h"
#include "../../pub/disp_debug.h"
#include "../inc/hal_disp_util.h"
#include "../../pub/hal_disp_st.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"
#include "../inc/hal_disp_clk.h"

#define CLK_MHZ(x) (x * 1000000)

#define HAL_DISP_DEVICE_ID_0 0
#define HAL_DISP_DEVICE_ID_1 1
#define HAL_DISP_DEVICE_MAX  2

#define REG_DISP_GP_CTRL_22_L 0x113744
#define REG_DISP_GP_CTRL_23_L 0x113746
#define REG_DISP_GP_CTRL_24_L 0x113748
#define REG_DISP_GP_CTRL_25_L 0x11374A
#define REG_DISP_GP_CTRL_35_L 0x11376A
#define REG_DISP_GP_CTRL_36_L 0x11376C
#define REG_DISP_GP_CTRL_37_L 0x11376E
#define REG_CLKGEN_47_L       0x10388E
#define REG_CLKGEN_48_L       0x103890
#define REG_CLKGEN_49_L       0x103892
#define REG_CLKGEN_5E_L       0x1038BC

#define HAL_DISP_ODCLK_SEL_HDMI          0x00
#define HAL_DISP_ODCLK_SEL_DAC_DIV2      0x01
#define HAL_DISP_ODCLK_SEL_DISP0_PIX_CLK 0x02
#define HAL_DISP_ODCLK_SEL_DISP1_PIX_CLK 0x03
#define HAL_DISP_ODCLK_SEL_TVENC_27M     0x04

#define HAL_DISP_CLK_MIPI_PIXEL_G_SEL_ODCLK0 0x00
#define HAL_DISP_CLK_MIPI_PIXEL_G_SEL_ODCLK1 0x01

#define HAL_DISP_CLK_MIPI_PIXEL_SEL_ODCLK0 0x00
#define HAL_DISP_CLK_MIPI_PIXEL_SEL_ODCLK1 0x01

#define HAL_DISP_CLK_LCD_SRC_SEL_ODCLK0 0x00
#define HAL_DISP_CLK_LCD_SRC_SEL_ODCLK1 0x01

#define HAL_DISP_CLK_LCD_SEL_ODCLK0   0x00
#define HAL_DISP_CLK_LCD_SEL_ODCLK1   0x01
#define HAL_DISP_CLK_LCD_SEL_DAC_DIV2 0x02

#define HAL_DISP_CLK_FPLL_SEL_ODCLK0 0x00
#define HAL_DISP_CLK_FPLL_SEL_ODCLK1 0x01

#define HAL_DISP_CLK_HDMI_SEL_HDMI 0x00

#define HAL_DISP_CLK_TVE_SEL_CVBS 0x00

#define HAL_DISP_CLK_DAC_SEL_DAC 0x00

#define HAL_DISP_CLK_DAC_WAFF_SEL_HDMI     0x00
#define HAL_DISP_CLK_DAC_WAFF_SEL_DAC_DIV2 0x01

#define HAL_DISP_CLK_MOP_SEL_384M 0x00
#define HAL_DISP_CLK_MOP_SEL_432M 0x01
#define HAL_DISP_CLK_MOP_SEL_480M 0x02
#define HAL_DISP_CLK_MOP_SEL_320M 0x03
#define HAL_DISP_CLK_MOP_SEL_288M 0x04
#define HAL_DISP_CLK_MOP_SEL_240M 0x05
#define HAL_DISP_CLK_MOP_SEL_216M 0x06
#define HAL_DISP_CLK_MOP_SEL_192M 0x07

#define HAL_DISP_CLK_DISP_432_SEL_432 0x00

#define HAL_DISP_CLK_DISP_216_SEL_216 0x00

#define HAL_DISP_CLK_DISP_PIXEL_SEL_288M     0x00
#define HAL_DISP_CLK_DISP_PIXEL_SEL_320M     0x01
#define HAL_DISP_CLK_DISP_PIXEL_SEL_192M     0x02
#define HAL_DISP_CLK_DISP_PIXEL_SEL_240M     0x03
#define HAL_DISP_CLK_DISP_PIXEL_SEL_216M     0x04
#define HAL_DISP_CLK_DISP_PIXEL_SEL_172_8M   0x05
#define HAL_DISP_CLK_DISP_PIXEL_SEL_123_4M   0x06
#define HAL_DISP_CLK_DISP_PIXEL_SEL_144M     0x07
#define HAL_DISP_CLK_DISP_PIXEL_SEL_108M     0x08
#define HAL_DISP_CLK_DISP_PIXEL_SEL_LPLL     0x09
#define HAL_DISP_CLK_DISP_PIXEL_SEL_DISP_PLL 0x0A

#define HAL_DISP_CLK_MIPI_TX_DSI_SEL_LPLL 0x00

#define HAL_DISP_CLK_MIPI_TX_DSI_APB_SEL_0 0x00

#define PARSING_HAL_CLK_GP_CTRL_TYPE(x)                \
    (x == E_HAL_DISP_CLK_GP_CTRL_HDMI       ? "HDMI"     \
     : x == E_HAL_DISP_CLK_GP_CTRL_LCD      ? "LCD"      \
     : x == E_HAL_DISP_CLK_GP_CTRL_DAC      ? "DAC"      \
     : x == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI  ? "MIPIDSI"  \
     : x == E_HAL_DISP_CLK_GP_CTRL_CVBS     ? "CVBS"     \
     : x == E_HAL_DISP_CLK_GP_CTRL_HDMI_DAC ? "HDMI_DAC" \
     : x == E_HAL_DISP_CLK_GP_CTRL_NONE     ? "NONE"     \
                                            : "UNKNOWN")

HalDispClkGpCtrlConfig_t stDispClkGpCtrlCfg[HAL_DISP_DEVICE_MAX] = {
    {0, 0},
    {0, 0},
};

void _HalDispClkSetMipiPixelG(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0001;
    u16Val |= (u32ClkRate & 0x0003) << 2;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_23_L, u16Val, 0x000F);
}

void _HalDispClkGetMipiPixelG(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_23_L) & 0x000F;

    *pbEn        = (u16Val & 0x0001) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 2) & 0x0003;
}

void _HalDispClkSetMipiPixel(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0010;
    u16Val |= (u32ClkRate & 0x0003) << 6;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_23_L, u16Val, 0x00F0);
}

void _HalDispClkGetMipiPixel(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_23_L) & 0x00F0;

    *pbEn        = (u16Val & 0x0010) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 6) & 0x0003;
}

void _HalDispClkSetLcdSrc(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0001;
    u16Val |= (u32ClkRate & 0x0003) << 2;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_24_L, u16Val, 0x000F);
}

void _HalDispClkGetLcdSrc(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val       = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_24_L);
    *pbEn        = u16Val & 0x0001 ? 0 : 1;
    *pu32ClkRate = (u16Val >> 2) & 0x0003;
}

void _HalDispClkSetLcd(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0100;
    u16Val |= (u32ClkRate & 0x0003) << 10;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_24_L, u16Val, 0x0F00);
}

void _HalDispClkGetLcd(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val       = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_24_L);
    *pbEn        = u16Val & 0x0100 ? 0 : 1;
    *pu32ClkRate = (u16Val >> 10) & 0x0003;
}

void _HalDispClkSetHdmi(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0001;
    u16Val |= (u32ClkRate & 0x0003) << 2;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_35_L, u16Val, 0x000F);
}

void _HalDispClkGetHdmi(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val       = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_35_L);
    *pbEn        = u16Val & 0x0001 ? 0 : 1;
    *pu32ClkRate = (u16Val >> 2) & 0x0003;
}

void _HalDispClkSetTve(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0010;
    u16Val |= (u32ClkRate & 0x0003) << 6;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_35_L, u16Val, 0x00F0);
}

void _HalDispClkGetTve(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val       = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_35_L);
    *pbEn        = u16Val & 0x0010 ? 0 : 1;
    *pu32ClkRate = (u16Val >> 6) & 0x0003;
}

void _HalDispClkSetDac(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0001;
    u16Val |= (u32ClkRate & 0x0003) << 2;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_36_L, u16Val, 0x000F);
}

void _HalDispClkGetDac(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val       = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_36_L);
    *pbEn        = u16Val & 0x0001 ? 0 : 1;
    *pu32ClkRate = (u16Val >> 2) & 0x0003;
}

void _HalDispClkSetDacWaff(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0010;
    u16Val |= (u32ClkRate & 0x0003) << 6;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_36_L, u16Val, 0x00F0);
}

void _HalDispClkGetDacWaff(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val       = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_36_L);
    *pbEn        = u16Val & 0x0010 ? 0 : 1;
    *pu32ClkRate = (u16Val >> 6) & 0x0003;
}

void _HalDispClkSetMipiTxDsiApb(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0001;
    u16Val |= (u32ClkRate & 0x0003) << 2;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_37_L, u16Val, 0x000F);
}

void _HalDispClkGetMipiTxDsiApb(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val       = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_37_L);
    *pbEn        = u16Val & 0x0001 ? 0 : 1;
    *pu32ClkRate = (u16Val >> 2) & 0x0003;
}

void HalDispClkSetOdclk0(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0001;
    u16Val |= (u32ClkRate & 0x0007) << 2;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_22_L, u16Val, 0x001F);
}

void HalDispClkGetOdclk0(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_22_L) & 0x001F;

    *pbEn        = (u16Val & 0x0001) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 2) & 0x0007;
}

void HalDispClkSetOdclk1(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0100;
    u16Val |= (u32ClkRate & 0x0007) << 10;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_22_L, u16Val, 0x1F00);
}

void HalDispClkGetOdclk1(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_22_L) & 0x1F00;

    *pbEn        = (u16Val & 0x0100) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 10) & 0x0007;
}

void HalDispClkSetFpllOdclk0(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0001;
    u16Val |= (u32ClkRate & 0x0003) << 2;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_25_L, u16Val, 0x000F);
}

void HalDispClkGetFpllOdclk0(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val       = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_25_L);
    *pbEn        = u16Val & 0x0001 ? 0 : 1;
    *pu32ClkRate = (u16Val >> 2) & 0x0003;
}

void HalDispClkSetFpllOdclk1(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0010;
    u16Val |= (u32ClkRate & 0x0003) << 6;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_25_L, u16Val, 0x00F0);
}

void HalDispClkGetFpllOdclk1(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val       = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_25_L);
    *pbEn        = u16Val & 0x0010 ? 0 : 1;
    *pu32ClkRate = (u16Val >> 6) & 0x0003;
}

void HalDispClkSetDma(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0100;
    u16Val |= (u32ClkRate & 0x0003) << 10;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_DISP_GP_CTRL_25_L, u16Val, 0x0F00);
}

void HalDispClkGetDma(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val       = HalDispUtilityR2BYTEDirect(REG_DISP_GP_CTRL_25_L);
    *pbEn        = u16Val & 0x0100 ? 0 : 1;
    *pu32ClkRate = (u16Val >> 10) & 0x0003;
}

long unsigned int HalDispClkMapMopToIdx(long unsigned int u32ClkRate)
{
    long unsigned int u32ClkIdx;

    u32ClkIdx = u32ClkRate <= CLK_MHZ(192) ? HAL_DISP_CLK_MOP_SEL_192M
                : u32ClkRate <= CLK_MHZ(216) ? HAL_DISP_CLK_MOP_SEL_216M
                : u32ClkRate <= CLK_MHZ(240) ? HAL_DISP_CLK_MOP_SEL_240M
                : u32ClkRate <= CLK_MHZ(288) ? HAL_DISP_CLK_MOP_SEL_288M
                : u32ClkRate <= CLK_MHZ(320) ? HAL_DISP_CLK_MOP_SEL_320M
                : u32ClkRate <= CLK_MHZ(384) ? HAL_DISP_CLK_MOP_SEL_384M
                : u32ClkRate <= CLK_MHZ(432) ? HAL_DISP_CLK_MOP_SEL_432M
                : u32ClkRate <= CLK_MHZ(480) ? HAL_DISP_CLK_MOP_SEL_480M
                                             : HAL_DISP_CLK_MOP_SEL_480M;
    return u32ClkIdx;
}

long unsigned int HalDispClkMapMopToRate(long unsigned int u32ClkIdx)
{
    long unsigned int u32ClkRate;

    u32ClkRate = u32ClkIdx == HAL_DISP_CLK_MOP_SEL_384M   ? CLK_MHZ(384)
                 : u32ClkIdx == HAL_DISP_CLK_MOP_SEL_480M ? CLK_MHZ(480)
                 : u32ClkIdx == HAL_DISP_CLK_MOP_SEL_432M ? CLK_MHZ(432)
                 : u32ClkIdx == HAL_DISP_CLK_MOP_SEL_320M ? CLK_MHZ(320)
                 : u32ClkIdx == HAL_DISP_CLK_MOP_SEL_288M ? CLK_MHZ(288)
                 : u32ClkIdx == HAL_DISP_CLK_MOP_SEL_240M ? CLK_MHZ(240)
                 : u32ClkIdx == HAL_DISP_CLK_MOP_SEL_216M ? CLK_MHZ(216)
                 : u32ClkIdx == HAL_DISP_CLK_MOP_SEL_192M ? CLK_MHZ(192)
                                                          : CLK_MHZ(384);
    return u32ClkRate;
}

void HalDispClkSetMop0(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0001;
    u16Val |= (u32ClkRate & 0x0007) << 2;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_CLKGEN_47_L, u16Val, 0x001F);
}

void HalDispClkGetMop0(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_CLKGEN_47_L) & 0x001F;

    *pbEn        = (u16Val & 0x0001) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 2) & 0x0007;
}

void HalDispClkSetMop1(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0100;
    u16Val |= (u32ClkRate & 0x0007) << 10;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_CLKGEN_47_L, u16Val, 0x1F00);
}

void HalDispClkGetMop1(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_CLKGEN_47_L) & 0x1F00;

    *pbEn        = (u16Val & 0x0100) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 10) & 0x0007;
}

long unsigned int HalDispClkMapDisp432ToIdx(long unsigned int u32ClkRate)
{
    long unsigned int u32ClkIdx;

    u32ClkIdx = u32ClkRate <= CLK_MHZ(432) ? HAL_DISP_CLK_DISP_432_SEL_432 : HAL_DISP_CLK_DISP_432_SEL_432;
    return u32ClkIdx;
}

long unsigned int HalDispClkMapDisp432ToRate(long unsigned int u32ClkRateIdx)
{
    long unsigned int u32ClkRate;

    u32ClkRate = u32ClkRateIdx == HAL_DISP_CLK_DISP_432_SEL_432 ? CLK_MHZ(432) : 0;
    return u32ClkRate;
}

void HalDispClkSetDisp432(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0100;
    u16Val |= (u32ClkRate & 0x0003) << 10;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_CLKGEN_48_L, u16Val, 0x0F00);
}

void HalDispClkGetDisp432(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_CLKGEN_48_L) & 0x0F00;

    *pbEn        = (u16Val & 0x0100) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 10) & 0x0003;
}

long unsigned int HalDispClkMapDisp216ToIdx(long unsigned int u32ClkRate)
{
    long unsigned int u32ClkIdx;

    u32ClkIdx = u32ClkRate <= CLK_MHZ(216) ? HAL_DISP_CLK_DISP_216_SEL_216 : HAL_DISP_CLK_DISP_216_SEL_216;
    return u32ClkIdx;
}

long unsigned int HalDispClkMapDisp216ToRate(long unsigned int u32ClkRateIdx)
{
    long unsigned int u32ClkRate;

    u32ClkRate = u32ClkRateIdx == HAL_DISP_CLK_DISP_216_SEL_216 ? CLK_MHZ(216) : 0;
    return u32ClkRate;
}

void HalDispClkSetDisp216(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x1000;
    u16Val |= (u32ClkRate & 0x0003) << 14;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_CLKGEN_48_L, u16Val, 0xF000);
}

void HalDispClkGetDisp216(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_CLKGEN_48_L) & 0xF000;

    *pbEn        = (u16Val & 0x1000) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 14) & 0x0003;
}

long unsigned int HalDispClkMapDispPixelToIdx(long unsigned int u32ClkRate)
{
    long unsigned int u32ClkIdx;

    u32ClkIdx = u32ClkRate == 10             ? HAL_DISP_CLK_DISP_PIXEL_SEL_DISP_PLL
                : u32ClkRate <= CLK_MHZ(108) ? HAL_DISP_CLK_DISP_PIXEL_SEL_108M
                : u32ClkRate <= CLK_MHZ(123) ? HAL_DISP_CLK_DISP_PIXEL_SEL_123_4M
                : u32ClkRate <= CLK_MHZ(144) ? HAL_DISP_CLK_DISP_PIXEL_SEL_144M
                : u32ClkRate <= CLK_MHZ(172) ? HAL_DISP_CLK_DISP_PIXEL_SEL_172_8M
                : u32ClkRate <= CLK_MHZ(192) ? HAL_DISP_CLK_DISP_PIXEL_SEL_192M
                : u32ClkRate <= CLK_MHZ(216) ? HAL_DISP_CLK_DISP_PIXEL_SEL_216M
                : u32ClkRate <= CLK_MHZ(240) ? HAL_DISP_CLK_DISP_PIXEL_SEL_240M
                : u32ClkRate <= CLK_MHZ(288) ? HAL_DISP_CLK_DISP_PIXEL_SEL_288M
                : u32ClkRate <= CLK_MHZ(320) ? HAL_DISP_CLK_DISP_PIXEL_SEL_320M
                                             : HAL_DISP_CLK_DISP_PIXEL_SEL_LPLL;
    return u32ClkIdx;
}

long unsigned int HalDispClkMapDispPixelToRate(long unsigned int u32ClkRateIdx)
{
    long unsigned int u32ClkRate;

    u32ClkRate = u32ClkRateIdx == HAL_DISP_CLK_DISP_PIXEL_SEL_DISP_PLL ? 10
                 : u32ClkRateIdx == HAL_DISP_CLK_DISP_PIXEL_SEL_108M   ? CLK_MHZ(108)
                 : u32ClkRateIdx == HAL_DISP_CLK_DISP_PIXEL_SEL_123_4M ? CLK_MHZ(123)
                 : u32ClkRateIdx == HAL_DISP_CLK_DISP_PIXEL_SEL_144M   ? CLK_MHZ(144)
                 : u32ClkRateIdx == HAL_DISP_CLK_DISP_PIXEL_SEL_172_8M ? CLK_MHZ(172)
                 : u32ClkRateIdx == HAL_DISP_CLK_DISP_PIXEL_SEL_192M   ? CLK_MHZ(192)
                 : u32ClkRateIdx == HAL_DISP_CLK_DISP_PIXEL_SEL_216M   ? CLK_MHZ(216)
                 : u32ClkRateIdx == HAL_DISP_CLK_DISP_PIXEL_SEL_240M   ? CLK_MHZ(240)
                 : u32ClkRateIdx == HAL_DISP_CLK_DISP_PIXEL_SEL_288M   ? CLK_MHZ(288)
                 : u32ClkRateIdx == HAL_DISP_CLK_DISP_PIXEL_SEL_320M   ? CLK_MHZ(320)
                                                                       : 0x09;
    return u32ClkRate;
}

void HalDispClkSetDispPixel0(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0001;
    u16Val |= (u32ClkRate & 0x000F) << 2;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_CLKGEN_49_L, u16Val, 0x003F);
}

void HalDispClkGetDispPixel0(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_CLKGEN_49_L) & 0x003F;

    *pbEn        = (u16Val & 0x0001) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 2) & 0x000F;
}

void HalDispClkSetDispPixel1(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0100;
    u16Val |= (u32ClkRate & 0x000F) << 10;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_CLKGEN_49_L, u16Val, 0x3F00);
}

void HalDispClkGetDispPixel1(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_CLKGEN_49_L) & 0x3F00;

    *pbEn        = (u16Val & 0x0100) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 10) & 0x000F;
}

void HalDispClkSetMipiTxDsi(unsigned char bEn, long unsigned int u32ClkRate)
{
    short unsigned int u16Val;

    u16Val = bEn ? 0x0000 : 0x0100;
    u16Val |= (u32ClkRate & 0x0007) << 10;

    HalDispUtilityW2BYTEMSKDirectAndNoshadow(REG_CLKGEN_5E_L, u16Val, 0x1F00);
}

void HalDispClkGetMipiTxDsi(unsigned char *pbEn, long unsigned int *pu32ClkRate)
{
    short unsigned int u16Val;

    u16Val = HalDispUtilityR2BYTEDirect(REG_CLKGEN_5E_L) & 0x1F00;

    *pbEn        = (u16Val & 0x0100) ? 0 : 1;
    *pu32ClkRate = (u16Val >> 10) & 0x0007;
}

void HalDispClkInitGpCtrlCfg(void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HalDispHwContain_t *pstHalHwContain = NULL;

    pstDispCtxCfg   = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain   = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstHalHwContain = pstDispCtxCfg->pstCtxContain->pstHalHwContain;

    if (pstHalHwContain->bClkGpCtrl[pstDevContain->u32DevId] == 0)
    {
        memset(&stDispClkGpCtrlCfg[pstDevContain->u32DevId], 0, sizeof(HalDispClkGpCtrlConfig_t));
        pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[pstDevContain->u32DevId] =
            (void *)&stDispClkGpCtrlCfg[pstDevContain->u32DevId];
        pstHalHwContain->bClkGpCtrl[pstDevContain->u32DevId] = 1;
    }
}

void HalDispClkDeInitGpCtrlCfg(void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    HalDispHwContain_t *pstHalHwContain = NULL;

    pstDispCtxCfg   = (DrvDispCtxConfig_t *)pCtx;
    pstDevContain   = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32Idx];
    pstHalHwContain = pstDispCtxCfg->pstCtxContain->pstHalHwContain;

    if (pstHalHwContain->bClkGpCtrl[pstDevContain->u32DevId] == 1)
    {
        pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[pstDevContain->u32DevId] = NULL;
        pstHalHwContain->bClkGpCtrl[pstDevContain->u32DevId] = 0;
    }
}

void HalDispClkSetMergeOdClk(void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispClkGpCtrlConfig_t *pstClkGpCtrlCfg1 = NULL;
    long unsigned int u32Rate;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstClkGpCtrlCfg1 =
        (HalDispClkGpCtrlConfig_t *)pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[HAL_DISP_DEVICE_ID_1];

    if (pstClkGpCtrlCfg1 == NULL)
    {
        return;
    }

    u32Rate = pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_HDMI      ? HAL_DISP_ODCLK_SEL_HDMI
              : pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_LCD     ? HAL_DISP_ODCLK_SEL_DISP1_PIX_CLK
              : pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_DAC     ? HAL_DISP_ODCLK_SEL_DAC_DIV2
              : pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI ? HAL_DISP_ODCLK_SEL_DISP1_PIX_CLK
              : pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_CVBS    ? HAL_DISP_ODCLK_SEL_TVENC_27M
                                                                          : HAL_DISP_ODCLK_SEL_DISP0_PIX_CLK;
    HalDispClkSetOdclk0(pstClkGpCtrlCfg1->bEn, u32Rate);
}

void HalDispClkSetGpCtrlCfg(void *pCtx)
{
    DrvDispCtxConfig_t *pstDispCtxCfg = NULL;
    HalDispClkGpCtrlConfig_t *pstClkGpCtrlCfg0 = NULL;
    HalDispClkGpCtrlConfig_t *pstClkGpCtrlCfg1 = NULL;
    HalDispClkGpCtrlConfig_t stFameClkGpCtrlCfg = {0, 0};
    long unsigned int u32Rate;

    pstDispCtxCfg = (DrvDispCtxConfig_t *)pCtx;
    pstClkGpCtrlCfg0 =
        (HalDispClkGpCtrlConfig_t *)pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[HAL_DISP_DEVICE_ID_0];
    pstClkGpCtrlCfg1 =
        (HalDispClkGpCtrlConfig_t *)pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[HAL_DISP_DEVICE_ID_1];

    if (pstClkGpCtrlCfg0 == NULL)
    {
        pstClkGpCtrlCfg0 = &stFameClkGpCtrlCfg;
    }

    if (pstClkGpCtrlCfg1 == NULL)
    {
        pstClkGpCtrlCfg1 = &stFameClkGpCtrlCfg;
    }

    DISP_DBG(DISP_DBG_LEVEL_CLK, "%s %d, Dev0(%d, %s), Dev1(%d, %s)\n", __FUNCTION__, 628, pstClkGpCtrlCfg0->bEn,
             PARSING_HAL_CLK_GP_CTRL_TYPE(pstClkGpCtrlCfg0->eType), pstClkGpCtrlCfg1->bEn,
             PARSING_HAL_CLK_GP_CTRL_TYPE(pstClkGpCtrlCfg1->eType));

    u32Rate = pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_HDMI       ? HAL_DISP_ODCLK_SEL_HDMI
              : pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_LCD      ? HAL_DISP_ODCLK_SEL_DISP0_PIX_CLK
              : pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_DAC      ? HAL_DISP_ODCLK_SEL_DAC_DIV2
              : pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI  ? HAL_DISP_ODCLK_SEL_DISP0_PIX_CLK
              : pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_CVBS     ? HAL_DISP_ODCLK_SEL_TVENC_27M
              : pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_HDMI_DAC ? HAL_DISP_ODCLK_SEL_HDMI
                                                                           : HAL_DISP_ODCLK_SEL_DISP0_PIX_CLK;
    HalDispClkSetOdclk0(pstClkGpCtrlCfg0->bEn, u32Rate);

    u32Rate = pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_HDMI       ? HAL_DISP_ODCLK_SEL_HDMI
              : pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_LCD      ? HAL_DISP_ODCLK_SEL_DISP1_PIX_CLK
              : pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_DAC      ? HAL_DISP_ODCLK_SEL_DAC_DIV2
              : pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI  ? HAL_DISP_ODCLK_SEL_DISP1_PIX_CLK
              : pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_CVBS     ? HAL_DISP_ODCLK_SEL_TVENC_27M
              : pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_HDMI_DAC ? HAL_DISP_ODCLK_SEL_HDMI
                                                                           : HAL_DISP_ODCLK_SEL_DISP1_PIX_CLK;
    HalDispClkSetOdclk1(pstClkGpCtrlCfg1->bEn, u32Rate);

    if (pstClkGpCtrlCfg1->bEn == 1 && pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI)
    {
        _HalDispClkSetMipiPixelG(1, HAL_DISP_CLK_MIPI_PIXEL_G_SEL_ODCLK1);
        _HalDispClkSetMipiPixel(1, HAL_DISP_CLK_MIPI_PIXEL_SEL_ODCLK1);
        HalDispClkSetMipiTxDsi(1, HAL_DISP_CLK_MIPI_TX_DSI_SEL_LPLL);
        _HalDispClkSetMipiTxDsiApb(1, HAL_DISP_CLK_MIPI_TX_DSI_APB_SEL_0);
    }
    else if (pstClkGpCtrlCfg0->bEn == 1 && pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI)
    {
        _HalDispClkSetMipiPixelG(1, HAL_DISP_CLK_MIPI_PIXEL_G_SEL_ODCLK0);
        _HalDispClkSetMipiPixel(1, HAL_DISP_CLK_MIPI_PIXEL_SEL_ODCLK0);
        HalDispClkSetMipiTxDsi(1, HAL_DISP_CLK_MIPI_TX_DSI_SEL_LPLL);
        _HalDispClkSetMipiTxDsiApb(1, HAL_DISP_CLK_MIPI_TX_DSI_APB_SEL_0);
    }
    else
    {
        _HalDispClkSetMipiPixelG(0, HAL_DISP_CLK_MIPI_PIXEL_G_SEL_ODCLK0);
        _HalDispClkSetMipiPixel(0, HAL_DISP_CLK_MIPI_PIXEL_SEL_ODCLK0);
        HalDispClkSetMipiTxDsi(0, HAL_DISP_CLK_MIPI_TX_DSI_SEL_LPLL);
        _HalDispClkSetMipiTxDsiApb(0, HAL_DISP_CLK_MIPI_TX_DSI_APB_SEL_0);
    }

    if (pstClkGpCtrlCfg1->bEn == 1 && pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_LCD)
    {
        _HalDispClkSetLcdSrc(1, HAL_DISP_CLK_LCD_SRC_SEL_ODCLK1);
        _HalDispClkSetLcd(1, HAL_DISP_CLK_LCD_SEL_ODCLK1);
        HalDispClkSetFpllOdclk1(1, HAL_DISP_CLK_FPLL_SEL_ODCLK1);
    }
    else if (pstClkGpCtrlCfg0->bEn == 1 && pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_LCD)
    {
        _HalDispClkSetLcdSrc(1, HAL_DISP_CLK_LCD_SRC_SEL_ODCLK0);
        _HalDispClkSetLcd(1, HAL_DISP_CLK_LCD_SEL_ODCLK0);
        HalDispClkSetFpllOdclk1(1, HAL_DISP_CLK_FPLL_SEL_ODCLK0);
    }
    else
    {
        _HalDispClkSetLcdSrc(0, HAL_DISP_CLK_LCD_SRC_SEL_ODCLK0);
        _HalDispClkSetLcd(0, HAL_DISP_CLK_LCD_SEL_ODCLK0);
        HalDispClkSetFpllOdclk1(0, HAL_DISP_CLK_FPLL_SEL_ODCLK0);
    }

    if ((pstClkGpCtrlCfg0->bEn == 1
         && ((pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_HDMI_DAC)
             || (pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_HDMI)))
        || (pstClkGpCtrlCfg1->bEn == 1
            && ((pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_HDMI_DAC)
                || (pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_HDMI))))
    {
        _HalDispClkSetHdmi(1, HAL_DISP_CLK_HDMI_SEL_HDMI);
    }
    else
    {
        _HalDispClkSetHdmi(0, HAL_DISP_CLK_HDMI_SEL_HDMI);
    }

    if ((pstClkGpCtrlCfg0->bEn == 1 && pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_CVBS)
        || (pstClkGpCtrlCfg1->bEn == 1 && pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_CVBS))
    {
        _HalDispClkSetTve(1, HAL_DISP_CLK_TVE_SEL_CVBS);
    }
    else
    {
        _HalDispClkSetTve(0, HAL_DISP_CLK_TVE_SEL_CVBS);
    }

    if (pstClkGpCtrlCfg1->bEn == 1 && (pstClkGpCtrlCfg1->eType & E_HAL_DISP_CLK_GP_CTRL_DAC))
    {
        _HalDispClkSetDac(1, HAL_DISP_CLK_DAC_SEL_DAC);
        _HalDispClkSetDacWaff(1, HAL_DISP_CLK_DAC_WAFF_SEL_DAC_DIV2);
        HalDispClkSetFpllOdclk0(1, HAL_DISP_CLK_FPLL_SEL_ODCLK1);
    }
    else if (pstClkGpCtrlCfg0->bEn == 1 && (pstClkGpCtrlCfg0->eType & E_HAL_DISP_CLK_GP_CTRL_DAC))
    {
        _HalDispClkSetDac(1, HAL_DISP_CLK_DAC_SEL_DAC);
        _HalDispClkSetDacWaff(1, HAL_DISP_CLK_DAC_WAFF_SEL_DAC_DIV2);
        HalDispClkSetFpllOdclk0(1, HAL_DISP_CLK_FPLL_SEL_ODCLK0);
    }
    else
    {
        _HalDispClkSetDac(0, HAL_DISP_CLK_DAC_SEL_DAC);
        _HalDispClkSetDacWaff(0, HAL_DISP_CLK_DAC_WAFF_SEL_HDMI);
        HalDispClkSetFpllOdclk0(0, HAL_DISP_CLK_FPLL_SEL_ODCLK0);
    }

    if (pstClkGpCtrlCfg1->bEn == 1 && pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_LCD)
    {
        if (pstClkGpCtrlCfg0->bEn == 1 && pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI)
        {
            HalDispClkSetDispPixel1(1, HAL_DISP_CLK_DISP_PIXEL_SEL_DISP_PLL);
        }
        else
        {
            HalDispClkSetDispPixel1(1, HAL_DISP_CLK_DISP_PIXEL_SEL_LPLL);
        }
    }
    else if (pstClkGpCtrlCfg1->bEn == 1 && pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI)
    {
        HalDispClkSetDispPixel1(1, HAL_DISP_CLK_DISP_PIXEL_SEL_320M);
    }
    else
    {
        HalDispClkSetDispPixel1(0, HAL_DISP_CLK_DISP_PIXEL_SEL_288M);
    }

    if (pstClkGpCtrlCfg0->bEn == 1 && pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_LCD)
    {
        if (pstClkGpCtrlCfg1->bEn == 1 && pstClkGpCtrlCfg1->eType == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI)
        {
            HalDispClkSetDispPixel0(1, HAL_DISP_CLK_DISP_PIXEL_SEL_DISP_PLL);
        }
        else
        {
            HalDispClkSetDispPixel0(1, HAL_DISP_CLK_DISP_PIXEL_SEL_LPLL);
        }
    }
    else if (pstClkGpCtrlCfg0->bEn == 1 && pstClkGpCtrlCfg0->eType == E_HAL_DISP_CLK_GP_CTRL_MIPIDSI)
    {
        HalDispClkSetDispPixel0(1, HAL_DISP_CLK_DISP_PIXEL_SEL_320M);
    }
    else
    {
        HalDispClkSetDispPixel0(0, HAL_DISP_CLK_DISP_PIXEL_SEL_288M);
    }
}

void HalDispClkInit(unsigned char bEn)
{
    unsigned char bClkEn;
    long unsigned int u32ClkRate;

    HalDispClkGetOdclk0(&bClkEn, &u32ClkRate);
    HalDispClkSetOdclk0(bEn, u32ClkRate);

    HalDispClkGetOdclk1(&bClkEn, &u32ClkRate);
    HalDispClkSetOdclk1(bEn, u32ClkRate);
}
