#include "../pub/hal_mipitx_csi_st.h"
#include "cam_os_wrapper.h"

#define RIU_BASE_ADDR 0xFD000000

#define R2BYTE(u32Reg)                     (*(volatile unsigned short *)(RIU_BASE_ADDR + ((u32Reg) << 1)))
#define W2BYTE(u32Reg, u16Val)             (R2BYTE(u32Reg) = (u16Val))
#define W2BYTEMSK(u32Reg, u16Val, u16Mask) W2BYTE(u32Reg, (R2BYTE(u32Reg) & ~(u16Mask)) | ((u16Val) & (u16Mask)))

#define REG_LPLL_BASE           0x103300
#define REG_CLKGEN_BASE         0x103800
#define REG_PADTOP_BASE         0x103C00
#define REG_PADGPIO_BASE        0x103E00
#define REG_1132_BASE           0x113200
#define REG_DPHY_BASE           0x120500
#define REG_MIPITX_CSI_MAC_BASE 0x120600

#define REG_LPLL_40_L (REG_LPLL_BASE + 0x80)
#define REG_LPLL_41_L (REG_LPLL_BASE + 0x82)
#define REG_LPLL_42_L (REG_LPLL_BASE + 0x84)
#define REG_LPLL_43_L (REG_LPLL_BASE + 0x86)
#define REG_LPLL_44_L (REG_LPLL_BASE + 0x88)
#define REG_LPLL_48_L (REG_LPLL_BASE + 0x90)
#define REG_LPLL_49_L (REG_LPLL_BASE + 0x92)
#define REG_LPLL_4A_L (REG_LPLL_BASE + 0x94)
#define REG_LPLL_4B_L (REG_LPLL_BASE + 0x96)

#define REG_CLKGEN_5C_L (REG_CLKGEN_BASE + 0xB8)

#define REG_PADTOP_64_L (REG_PADTOP_BASE + 0xC8)

#define REG_PADGPIO_43_L (REG_PADGPIO_BASE + 0x86)
#define REG_PADGPIO_44_L (REG_PADGPIO_BASE + 0x88)
#define REG_PADGPIO_45_L (REG_PADGPIO_BASE + 0x8A)
#define REG_PADGPIO_46_L (REG_PADGPIO_BASE + 0x8C)
#define REG_PADGPIO_47_L (REG_PADGPIO_BASE + 0x8E)
#define REG_PADGPIO_48_L (REG_PADGPIO_BASE + 0x90)
#define REG_PADGPIO_49_L (REG_PADGPIO_BASE + 0x92)
#define REG_PADGPIO_4A_L (REG_PADGPIO_BASE + 0x94)
#define REG_PADGPIO_4B_L (REG_PADGPIO_BASE + 0x96)
#define REG_PADGPIO_4C_L (REG_PADGPIO_BASE + 0x98)

#define REG_1132_01_L (REG_1132_BASE + 0x02)

#define REG_DPHY_00_L (REG_DPHY_BASE + 0x00)
#define REG_DPHY_01_L (REG_DPHY_BASE + 0x02)
#define REG_DPHY_03_L (REG_DPHY_BASE + 0x06)
#define REG_DPHY_06_L (REG_DPHY_BASE + 0x0C)
#define REG_DPHY_0A_L (REG_DPHY_BASE + 0x14)
#define REG_DPHY_0E_L (REG_DPHY_BASE + 0x1C)
#define REG_DPHY_22_L (REG_DPHY_BASE + 0x44)
#define REG_DPHY_25_L (REG_DPHY_BASE + 0x4A)
#define REG_DPHY_34_L (REG_DPHY_BASE + 0x68)
#define REG_DPHY_35_L (REG_DPHY_BASE + 0x6A)
#define REG_DPHY_60_L (REG_DPHY_BASE + 0xC0)
#define REG_DPHY_61_L (REG_DPHY_BASE + 0xC2)
#define REG_DPHY_62_L (REG_DPHY_BASE + 0xC4)
#define REG_DPHY_63_L (REG_DPHY_BASE + 0xC6)
#define REG_DPHY_64_L (REG_DPHY_BASE + 0xC8)

#define REG_MIPITX_CSI_MAC_01_L (REG_MIPITX_CSI_MAC_BASE + 0x02)
#define REG_MIPITX_CSI_MAC_0A_L (REG_MIPITX_CSI_MAC_BASE + 0x14)
#define REG_MIPITX_CSI_MAC_0C_L (REG_MIPITX_CSI_MAC_BASE + 0x18)
#define REG_MIPITX_CSI_MAC_10_L (REG_MIPITX_CSI_MAC_BASE + 0x20)
#define REG_MIPITX_CSI_MAC_14_L (REG_MIPITX_CSI_MAC_BASE + 0x28)
#define REG_MIPITX_CSI_MAC_18_L (REG_MIPITX_CSI_MAC_BASE + 0x30)
#define REG_MIPITX_CSI_MAC_19_L (REG_MIPITX_CSI_MAC_BASE + 0x32)
#define REG_MIPITX_CSI_MAC_28_L (REG_MIPITX_CSI_MAC_BASE + 0x50)
#define REG_MIPITX_CSI_MAC_2A_L (REG_MIPITX_CSI_MAC_BASE + 0x54)
#define REG_MIPITX_CSI_MAC_2B_L (REG_MIPITX_CSI_MAC_BASE + 0x56)
#define REG_MIPITX_CSI_MAC_30_L (REG_MIPITX_CSI_MAC_BASE + 0x60)
#define REG_MIPITX_CSI_MAC_31_L (REG_MIPITX_CSI_MAC_BASE + 0x62)
#define REG_MIPITX_CSI_MAC_32_L (REG_MIPITX_CSI_MAC_BASE + 0x64)
#define REG_MIPITX_CSI_MAC_33_L (REG_MIPITX_CSI_MAC_BASE + 0x66)
#define REG_MIPITX_CSI_MAC_40_L (REG_MIPITX_CSI_MAC_BASE + 0x80)
#define REG_MIPITX_CSI_MAC_47_L (REG_MIPITX_CSI_MAC_BASE + 0x8E)
#define REG_MIPITX_CSI_MAC_50_L (REG_MIPITX_CSI_MAC_BASE + 0xA0)
#define REG_MIPITX_CSI_MAC_51_L (REG_MIPITX_CSI_MAC_BASE + 0xA2)
#define REG_MIPITX_CSI_MAC_54_L (REG_MIPITX_CSI_MAC_BASE + 0xA8)
#define REG_MIPITX_CSI_MAC_55_L (REG_MIPITX_CSI_MAC_BASE + 0xAA)
#define REG_MIPITX_CSI_MAC_68_L (REG_MIPITX_CSI_MAC_BASE + 0xD0)
#define REG_MIPITX_CSI_MAC_6B_L (REG_MIPITX_CSI_MAC_BASE + 0xD6)
#define REG_MIPITX_CSI_MAC_70_L (REG_MIPITX_CSI_MAC_BASE + 0xE0)
#define REG_PADTOP_55_L (REG_PADTOP_BASE + 0xAA)
#define REG_PADTOP_54_L (REG_PADTOP_BASE + 0xA8)
#define REG_PADTOP_53_L (REG_PADTOP_BASE + 0xA6)
#define REG_PADTOP_52_L (REG_PADTOP_BASE + 0xA4)
#define REG_PADTOP_51_L (REG_PADTOP_BASE + 0xA2)
#define REG_PADTOP_50_L (REG_PADTOP_BASE + 0xA0)
#define REG_PADTOP_4F_L (REG_PADTOP_BASE + 0x9E)
#define REG_PADTOP_4E_L (REG_PADTOP_BASE + 0x9C)
#define REG_PADTOP_4D_L (REG_PADTOP_BASE + 0x9A)
#define REG_PADTOP_4C_L (REG_PADTOP_BASE + 0x98)
#define REG_DPHY_70_L (REG_DPHY_BASE + 0xE0)
#define REG_DPHY_48_L (REG_DPHY_BASE + 0x90)
#define REG_DPHY_46_L (REG_DPHY_BASE + 0x8C)
#define REG_DPHY_44_L (REG_DPHY_BASE + 0x88)
#define REG_DPHY_42_L (REG_DPHY_BASE + 0x84)
#define REG_DPHY_40_L (REG_DPHY_BASE + 0x80)
#define REG_DPHY_20_L (REG_DPHY_BASE + 0x40)
#define REG_DPHY_1C_L (REG_DPHY_BASE + 0x38)
#define REG_DPHY_18_L (REG_DPHY_BASE + 0x30)
#define REG_DPHY_14_L (REG_DPHY_BASE + 0x28)
#define REG_DPHY_10_L (REG_DPHY_BASE + 0x20)
#define REG_DPHY_02_L (REG_DPHY_BASE + 0x04)
#define REG_1132_0B_L (REG_1132_BASE + 0x16)

#define HAL_MIPITX_CSI_CLK_160M 160000000
#define HAL_MIPITX_CSI_CLK_216M 216000000
#define HAL_MIPITX_CSI_CLK_240M 240000000
#define HAL_MIPITX_CSI_CLK_288M 288000000
#define HAL_MIPITX_CSI_CLK_320M 320000000

void __HalMipiTxCsiSetHSyncBlank(short unsigned int u32HSyncBlank);
void __HalMipiTxCsiSetLong2ShortPktBlank(short unsigned int u32HSyncBlank);
void __HalMipiTxCsiMacInit(void);
void _HalMipiTxCsiSetSyncPacket(void);
void _HalMipiTxCsiSetOutputCfg(HalMipiTxCsiParamConfig_t *pParamCfg);
void _HalMipiTxCsiSetLaneNum(HalMipiTxCsiLaneNum_e enLaneNum);
void HalMipiTxCsiHwPhySetting(void);
void HalMipiTxCsiHwSetDphyTiming(HalMipiTxCsiHwDphyTimingConfig_t *pstDphyTimingCfg);
void HalMipiTxCsiHwSetLpllConfig(HalMipiTxCsiHwLpllConfig_t *pstLpllCfg);
void HalMipiTxCsiSetLaneSwap(HalMipiTxCsiHwPolarityConfig_t *pstPolarityCfg);
void HalMipiTxCsiHwSetParamConfig(HalMipiTxCsiHwCtxContain_t *pstHwCtx, HalMipiTxCsiParamConfig_t *pParamCfg);
void HalMipiTxCsiHwSetProcess(HalMipiTxCsiInputBufConfig_t *pBufCfg);
void HalMipiTxCsiHwInit(void);
void HalMipiTxCsiEnable(unsigned char bEn);
void HalMipiTxCsiSetClk(long unsigned int u32Clk);
void HalMipiTxCsiGetAllClkSetting(void);


void __HalMipiTxCsiSetHSyncBlank(short unsigned int u32HSyncBlank)
{
    W2BYTEMSK(REG_MIPITX_CSI_MAC_2A_L, u32HSyncBlank, 0x00FF);
}

void __HalMipiTxCsiSetLong2ShortPktBlank(short unsigned int u32HSyncBlank)
{
    W2BYTEMSK(REG_MIPITX_CSI_MAC_2B_L, u32HSyncBlank, 0x00FF);
}

void __HalMipiTxCsiMacInit(void)
{
    W2BYTEMSK(REG_MIPITX_CSI_MAC_40_L, 0x0001, 0x0001);
    W2BYTEMSK(REG_MIPITX_CSI_MAC_10_L, 0x0001, 0x0001);
    W2BYTE(REG_MIPITX_CSI_MAC_2B_L, 0x10);
    W2BYTEMSK(REG_MIPITX_CSI_MAC_14_L, 0x0002, 0x0002);
}

void _HalMipiTxCsiSetSyncPacket(void)
{
    W2BYTE(REG_MIPITX_CSI_MAC_0C_L, 1);
    W2BYTEMSK(REG_MIPITX_CSI_MAC_10_L, 0x0001, 0x0001);
}

void _HalMipiTxCsiSetOutputCfg(HalMipiTxCsiParamConfig_t *pParamCfg)
{
    unsigned int u32TotalSize;
    unsigned int u32BytePerPixel;

    if (pParamCfg->enOutDataType == E_HAL_MIPITX_CSI_DATA_TYPE_YUV422)
    {
        u32BytePerPixel = 2;
        W2BYTEMSK(REG_MIPITX_CSI_MAC_18_L, 0x001E, 0x00FF);
        W2BYTEMSK(REG_MIPITX_CSI_MAC_0A_L, 0x0004, 0x0007);
    }
    else if (pParamCfg->enOutDataType == E_HAL_MIPITX_CSI_DATA_TYPE_RAW8)
    {
        u32BytePerPixel = 1;
        W2BYTEMSK(REG_MIPITX_CSI_MAC_18_L, 0x002A, 0x00FF);
        W2BYTEMSK(REG_MIPITX_CSI_MAC_0A_L, 0x0005, 0x0007);
    }
    else
    {
        u32BytePerPixel = 0;
    }

    u32TotalSize = pParamCfg->u32Width * pParamCfg->u32Height * u32BytePerPixel;
    W2BYTE(REG_MIPITX_CSI_MAC_50_L, u32TotalSize & 0xFFFF);
    W2BYTE(REG_MIPITX_CSI_MAC_51_L, (u32TotalSize >> 16) & 0xFF);
    W2BYTE(REG_MIPITX_CSI_MAC_54_L, u32TotalSize & 0xFFFF);
    W2BYTE(REG_MIPITX_CSI_MAC_55_L, (u32TotalSize >> 16) & 0xFF);
    W2BYTE(REG_MIPITX_CSI_MAC_40_L, 0x0001);
    W2BYTEMSK(REG_MIPITX_CSI_MAC_18_L, (pParamCfg->u32Width * u32BytePerPixel) << 8, 0xFF00);
    W2BYTEMSK(REG_MIPITX_CSI_MAC_19_L, ((pParamCfg->u32Width * u32BytePerPixel) >> 8) & 0xFF, 0x01FF);
    W2BYTEMSK(REG_MIPITX_CSI_MAC_28_L, pParamCfg->u32Height - 1, 0x1FFF);
    __HalMipiTxCsiSetHSyncBlank(0x78);
    __HalMipiTxCsiSetLong2ShortPktBlank(0x10);
    __HalMipiTxCsiMacInit();
}

void _HalMipiTxCsiSetLaneNum(HalMipiTxCsiLaneNum_e enLaneNum)
{
    switch (enLaneNum)
    {
        case E_HAL_MIPITX_CSI_LANE_NUM_1:
            W2BYTEMSK(REG_MIPITX_CSI_MAC_10_L, 0x0100, 0x0700);
            break;
        case E_HAL_MIPITX_CSI_LANE_NUM_2:
            W2BYTEMSK(REG_MIPITX_CSI_MAC_10_L, 0x0200, 0x0700);
            break;
        case E_HAL_MIPITX_CSI_LANE_NUM_3:
            W2BYTEMSK(REG_MIPITX_CSI_MAC_10_L, 0x0300, 0x0700);
            break;
        case E_HAL_MIPITX_CSI_LANE_NUM_4:
            W2BYTEMSK(REG_MIPITX_CSI_MAC_10_L, 0x0400, 0x0700);
            break;
        case E_HAL_MIPITX_CSI_LANE_NUM_NONE:
            W2BYTEMSK(REG_MIPITX_CSI_MAC_10_L, 0x0000, 0x0700);
            break;
    }
}

void HalMipiTxCsiHwPhySetting(void)
{
    W2BYTEMSK(REG_DPHY_01_L, 0x0000, 0x0004);
    CamOsMsDelay(100);
    W2BYTE(REG_DPHY_01_L, 0x0000);
    W2BYTEMSK(REG_DPHY_02_L, 0x0002, 0x0002);
    W2BYTEMSK(REG_DPHY_70_L, 0x0000, 0x00F0);
    W2BYTEMSK(REG_DPHY_70_L, 0x0001, 0x0001);
}

void HalMipiTxCsiHwSetDphyTiming(HalMipiTxCsiHwDphyTimingConfig_t *pstDphyTimingCfg)
{
    W2BYTEMSK(REG_DPHY_60_L, pstDphyTimingCfg->u8Lpx, 0x001F);
    W2BYTEMSK(REG_DPHY_60_L, pstDphyTimingCfg->u8ClkHsPrpr << 8, 0x0F00);
    W2BYTEMSK(REG_DPHY_61_L, pstDphyTimingCfg->u8ClkZero, 0x003F);
    W2BYTEMSK(REG_DPHY_61_L, pstDphyTimingCfg->u8ClkHsPre << 8, 0x0300);
    W2BYTEMSK(REG_DPHY_62_L, pstDphyTimingCfg->u8ClkHsPost, 0x001F);
    W2BYTEMSK(REG_DPHY_62_L, pstDphyTimingCfg->u8ClkTrail << 8, 0x0F00);
    W2BYTEMSK(REG_DPHY_63_L, pstDphyTimingCfg->u8HsPrpr, 0x000F);
    W2BYTEMSK(REG_DPHY_63_L, pstDphyTimingCfg->u8HsZero << 8, 0x0F00);
    W2BYTEMSK(REG_DPHY_64_L, pstDphyTimingCfg->u8HsTrail, 0x000F);
}

void HalMipiTxCsiHwSetLpllConfig(HalMipiTxCsiHwLpllConfig_t *pstLpllCfg)
{
    long long unsigned int u64Fract;

    u64Fract = ((long long unsigned int)432 * 524288 * 1024 / pstLpllCfg->u32DclkKbps) * pstLpllCfg->u16LpllLoopDiv * 1000;

    W2BYTE(REG_LPLL_48_L, (u64Fract >> 10) & 0xFFFF);
    W2BYTE(REG_LPLL_49_L, (u64Fract >> 26) & 0xFFFF);

    if (pstLpllCfg->u32DclkKbps > 100000 && pstLpllCfg->u32DclkKbps <= 200000)
    {
        W2BYTE(REG_LPLL_40_L, 0x2201);
        W2BYTE(REG_LPLL_41_L, 0x0420);
        W2BYTE(REG_LPLL_42_L, 0x0083);
        W2BYTE(REG_LPLL_43_L, 0x0003);
        W2BYTE(REG_LPLL_4A_L, 0x0001);
        W2BYTE(REG_LPLL_4B_L, 0x0000);
        W2BYTEMSK(REG_LPLL_44_L, 0x0500, 0x0F00);
    }
    else if (pstLpllCfg->u32DclkKbps > 200000 && pstLpllCfg->u32DclkKbps <= 400000)
    {
        W2BYTE(REG_LPLL_40_L, 0x2201);
        W2BYTE(REG_LPLL_41_L, 0x0420);
        W2BYTE(REG_LPLL_42_L, 0x0043);
        W2BYTE(REG_LPLL_43_L, 0x0002);
        W2BYTE(REG_LPLL_4A_L, 0x0001);
        W2BYTE(REG_LPLL_4B_L, 0x0000);
        W2BYTEMSK(REG_LPLL_44_L, 0x0500, 0x0F00);
    }
    else if (pstLpllCfg->u32DclkKbps > 400000 && pstLpllCfg->u32DclkKbps <= 800000)
    {
        W2BYTE(REG_LPLL_40_L, 0x2201);
        W2BYTE(REG_LPLL_41_L, 0x0420);
        W2BYTE(REG_LPLL_42_L, 0x0042);
        W2BYTE(REG_LPLL_43_L, 0x0001);
        W2BYTE(REG_LPLL_4A_L, 0x0001);
        W2BYTE(REG_LPLL_4B_L, 0x0000);
        W2BYTEMSK(REG_LPLL_44_L, 0x0500, 0x0F00);
    }
    else if (pstLpllCfg->u32DclkKbps > 800000 && pstLpllCfg->u32DclkKbps <= 1500000)
    {
        W2BYTE(REG_LPLL_40_L, 0x2201);
        W2BYTE(REG_LPLL_41_L, 0x0420);
        W2BYTE(REG_LPLL_42_L, 0x0041);
        W2BYTE(REG_LPLL_43_L, 0x0000);
        W2BYTE(REG_LPLL_4A_L, 0x0001);
        W2BYTE(REG_LPLL_4B_L, 0x0000);
        W2BYTEMSK(REG_LPLL_44_L, 0x0500, 0x0F00);
    }
}

void HalMipiTxCsiSetLaneSwap(HalMipiTxCsiHwPolarityConfig_t *pstPolarityCfg)
{
    W2BYTE(REG_DPHY_10_L, 1);
    W2BYTE(REG_DPHY_14_L, 1);
    W2BYTE(REG_DPHY_18_L, 1);
    W2BYTE(REG_DPHY_1C_L, 1);
    W2BYTE(REG_DPHY_20_L, 1);
    W2BYTE(REG_DPHY_40_L, (short)pstPolarityCfg->enPolCh0);
    W2BYTE(REG_DPHY_42_L, (short)pstPolarityCfg->enPolCh1);
    W2BYTE(REG_DPHY_44_L, (short)pstPolarityCfg->enPolCh2);
    W2BYTE(REG_DPHY_46_L, (short)pstPolarityCfg->enPolCh3);
    W2BYTE(REG_DPHY_48_L, (short)pstPolarityCfg->enPolCh4);
}

void HalMipiTxCsiHwSetParamConfig(HalMipiTxCsiHwCtxContain_t *pstHwCtx, HalMipiTxCsiParamConfig_t *pParamCfg)
{
    _HalMipiTxCsiSetLaneNum(pParamCfg->enLaneNum);
    _HalMipiTxCsiSetOutputCfg(pParamCfg);
    _HalMipiTxCsiSetSyncPacket();
}

void HalMipiTxCsiHwSetProcess(HalMipiTxCsiInputBufConfig_t *pBufCfg)
{
    unsigned int u32TotalSize;

    u32TotalSize = ((pBufCfg->enOutDataType == E_HAL_MIPITX_CSI_DATA_TYPE_YUV422) ? 2 : (pBufCfg->enOutDataType == E_HAL_MIPITX_CSI_DATA_TYPE_RAW8) ? 1 : 0) * pBufCfg->u32TotalPixel;
    W2BYTE(REG_MIPITX_CSI_MAC_30_L, pBufCfg->u32PhyStartAddr & 0xFFFF);
    W2BYTE(REG_MIPITX_CSI_MAC_31_L, (pBufCfg->u32PhyStartAddr >> 16) & 0xFFFF);
    W2BYTE(REG_MIPITX_CSI_MAC_32_L, u32TotalSize & 0xFFFF);
    W2BYTE(REG_MIPITX_CSI_MAC_33_L, (u32TotalSize >> 16) & 0xFF);
    W2BYTE(REG_MIPITX_CSI_MAC_14_L, 0x0102);
    W2BYTEMSK(REG_MIPITX_CSI_MAC_14_L, pBufCfg->bEn << 8, 0x0100);
}

void HalMipiTxCsiHwInit(void)
{
    W2BYTEMSK(REG_PADTOP_64_L, 1, 0x0007);
    W2BYTEMSK(REG_PADTOP_4C_L, 4, 0x00FF);
    W2BYTEMSK(REG_PADTOP_4D_L, 4, 0x00FF);
    W2BYTEMSK(REG_PADTOP_4E_L, 4, 0x00FF);
    W2BYTEMSK(REG_PADTOP_4F_L, 4, 0x00FF);
    W2BYTEMSK(REG_PADTOP_50_L, 4, 0x00FF);
    W2BYTEMSK(REG_PADTOP_51_L, 4, 0x00FF);
    W2BYTEMSK(REG_PADTOP_52_L, 4, 0x00FF);
    W2BYTEMSK(REG_PADTOP_53_L, 4, 0x00FF);
    W2BYTEMSK(REG_PADTOP_54_L, 4, 0x00FF);
    W2BYTEMSK(REG_PADTOP_55_L, 4, 0x00FF);
    W2BYTEMSK(REG_MIPITX_CSI_MAC_01_L, 0x0002, 0x0002);
    W2BYTE(REG_MIPITX_CSI_MAC_14_L, 2);
    W2BYTE(REG_MIPITX_CSI_MAC_68_L, 1);
    W2BYTEMSK(REG_MIPITX_CSI_MAC_47_L, 0x10, 0x00FF);
    W2BYTE(REG_1132_0B_L, 0);
}

void HalMipiTxCsiEnable(unsigned char bEn)
{
}

void HalMipiTxCsiSetClk(long unsigned int u32Clk)
{
    short sVar1;

    if (u32Clk == 0)
    {
        sVar1 = 1;
    }
    else
    {
        if (u32Clk == 216000000)
        {
            sVar1 = 0x10;
        }
        else if (u32Clk == 240000000)
        {
            sVar1 = 0x14;
        }
        else if (u32Clk == 288000000)
        {
            sVar1 = 0x18;
        }
        else if (u32Clk < 0x1312d001)
        {
            sVar1 = 0x1c;
        }
        else
        {
            sVar1 = 0x18;
        }
        CamOsPrintf("Clk %d: %d\n",u32Clk,sVar1);
    }
    W2BYTE(REG_CLKGEN_5C_L, sVar1 << 8);
}

void HalMipiTxCsiGetAllClkSetting(void)
{
    HalMipiTxCsiClkType_e enType;

    for (enType = E_HAL_MIPITX_CSI_CLK_100M; enType < E_HAL_MIPITX_CSI_CLK_TYPE; enType++)
    {
        if (enType == E_HAL_MIPITX_CSI_CLK_216M)
        {
            CamOsPrintf("%d\n", HAL_MIPITX_CSI_CLK_216M);
        }
        else if (enType == E_HAL_MIPITX_CSI_CLK_240M)
        {
            CamOsPrintf("%d\n", HAL_MIPITX_CSI_CLK_240M);
        }
        else if (enType == E_HAL_MIPITX_CSI_CLK_288M)
        {
            CamOsPrintf("%d\n", HAL_MIPITX_CSI_CLK_288M);
        }
        else if (enType == E_HAL_MIPITX_CSI_CLK_320M)
        {
            CamOsPrintf("%d\n", HAL_MIPITX_CSI_CLK_320M);
        }
    }
}
