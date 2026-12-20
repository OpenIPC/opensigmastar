#ifndef _CHIP_COMMON_AIO_HAL_MERCURY6_PUB_HAL_AUDIO_TYPES_H_
#define _CHIP_COMMON_AIO_HAL_MERCURY6_PUB_HAL_AUDIO_TYPES_H_

#include "../../common/hal_audio_common.h"

typedef enum
{
    AUD_RATE_SLAVE = 0,
    AUD_RATE_8K = 1,
    AUD_RATE_11K = 2,
    AUD_RATE_12K = 3,
    AUD_RATE_16K = 4,
    AUD_RATE_22K = 5,
    AUD_RATE_24K = 6,
    AUD_RATE_32K = 7,
    AUD_RATE_44K = 8,
    AUD_RATE_48K = 9,
    AUD_RATE_NUM = 10,
    AUD_RATE_NULL = 255,
} AudRate_e;

typedef enum
{
    AUD_BITWIDTH_16 = 0,
    AUD_BITWIDTH_32 = 1,
} AudBitWidth_e;

typedef enum
{
    AUD_I2S_IF_CODEC_RX = 0,
    AUD_I2S_IF_CODEC_TX = 1,
    AUD_I2S_IF_NUM = 2,
    AUD_I2S_IF_NULL = 255,
} AudI2sIf_e;

typedef enum
{
    AUD_I2S_CODEC_RX = 0,
    AUD_I2S_CODEC_TX = 1,
    AUD_I2S_NUM = 2,
} AudI2s_e;

typedef enum
{
    AUD_I2S_MODE_I2S = 0,
    AUD_I2S_MODE_TDM = 1,
} AudI2sMode_e;

typedef enum
{
    AUD_I2S_MSMODE_MASTER = 0,
    AUD_I2S_MSMODE_SLAVE = 1,
} AudI2sMsMode_e;

typedef enum
{
    AUD_I2S_FMT_I2S = 0,
    AUD_I2S_FMT_LEFT_JUSTIFY = 1,
} AudI2sFmt_e;

typedef enum
{
    AUD_I2S_MCK_NULL = 0,
    AUD_I2S_MCK_12_288M = 1,
    AUD_I2S_MCK_16_384M = 2,
    AUD_I2S_MCK_18_432M = 3,
    AUD_I2S_MCK_24_576M = 4,
    AUD_I2S_MCK_24M = 5,
    AUD_I2S_MCK_48M = 6,
} AudI2sMck_e;

typedef enum
{
    AUD_I2S_WIRE_4 = 0,
    AUD_I2S_WIRE_6 = 1,
    AUD_I2S_WIRE_NULL = 255,
} AudWireMode_e;

typedef enum
{
    AUD_TDM_CHN_MAP0 = 0,
    AUD_TDM_CHN_MAP1 = 1,
    AUD_TDM_CHN_MAP2 = 2,
    AUD_TDM_CHN_MAP_NULL = 255,
} AudTdmChnMap_e;

typedef enum
{
    AUD_DMA_WRITER1 = 0,
    AUD_DMA_WRITER2 = 1,
    AUD_DMA_READER1 = 2,
    AUD_DMA_READER2 = 3,
    AUD_DMA_NUM = 4,
    AUD_DMA_NULL = 255,
} AudDmaChn_e;

typedef enum
{
    AUD_ADC_LINEIN = 0,
    AUD_ADC_MICIN = 1,
    AUD_DAC_LINEOUT = 2,
    AUD_ATOP_NUM = 3,
} AudAtopPath_e;

typedef enum
{
    AUD_ADC_SEL_LINEIN = 0,
    AUD_ADC_SEL_MICIN = 1,
    AUD_ADC_SEL_MICIN2 = 2,
    AUD_ADC_SEL_MICIN_4CH = 3,
    AUD_ADC_SEL_NUM = 4,
    AUD_ADC_SEL_NULL = 255,
} AudAdcSel_e;

typedef struct
{
    AudI2sMode_e eMode;
    AudI2sMsMode_e eMsMode;
    AudI2sFmt_e eFormat;
    AudBitWidth_e eWidth;
    AudI2sMck_e eMck;
    U16 nChannelNum;
    AudRate_e eRate;
    AudWireMode_e eWireMode;
    void *pPriData;
} AudI2sCfg_t;

typedef enum
{
    AUD_I2S_CLK_REF_DMIC = 0,
    AUD_I2S_CLK_REF_ADC = 1,
    AUD_I2S_CLK_REF_I2S_TDM_RX = 2,
    AUD_I2S_CLK_REF_SRC = 3,
    AUD_I2S_CLK_REF_NUM = 4,
    AUD_I2S_CLK_REF_NULL = 255,
} AudI2sClkRef_e;

typedef enum
{
    AUD_MUX_MMC1 = 0,
    AUD_MUX_MMC2 = 1,
    AUD_MUX_DMARD1 = 2,
    AUD_MUX_DMARD2 = 3,
    AUD_MUX_DMAWR1 = 4,
    AUD_MUX_DMAWR1_MCH = 5,
    AUD_MUX_DMAWR2_MCH = 6,
    AUD_MUX_I2STDM_RX = 7,
    AUD_MUX_I2S_TX = 8,
    AUD_MUX_I2S_CFG_00 = 9,
    AUD_MUX_SDM_DINL = 10,
    AUD_MUX_SDM_DINR = 11,
    AUD_MUX_NUM = 12,
    AUD_MUX_NULL = 255,
} AudMux_e;

typedef enum
{
    AUD_DPGA_MMC1 = 0,
    AUD_DPGA_MMC2 = 1,
    AUD_DPGA_ADC = 2,
    AUD_DPGA_AEC1 = 3,
    AUD_DPGA_DEC1 = 4,
    AUD_DPGA_DEC2 = 5,
    AUD_DPGA_TDM = 6,
    AUD_DPGA_NUM = 7,
    AUD_DPGA_NULL = 255,
} AudDpga_e;

typedef enum
{
    AUD_PAD_MUX_DMIC = 0,
    AUD_PAD_MUX_I2S_TX = 1,
    AUD_PAD_MUX_I2S_RX = 2,
    AUD_PAD_MUX_I2S_MCK = 3,
    AUD_PAD_MUX_I2S_RXTX = 4,
    AUD_PAD_MUX_NUM = 5,
    AUD_PAD_MUX_NULL = 255,
} AudPadMux_e;

typedef enum
{
    AUD_MCH_SEL_DMIC01 = 0,
    AUD_MCH_SEL_DMIC23 = 1,
    AUD_MCH_SEL_AMIC01 = 2,
    AUD_MCH_SEL_AMIC23 = 3,
    AUD_MCH_SEL_I2S_RX01 = 4,
    AUD_MCH_SEL_I2S_RX23 = 5,
    AUD_MCH_SEL_I2S_RX45 = 6,
    AUD_MCH_SEL_I2S_RX67 = 7,
    AUD_MCH_SEL_SRC = 8,
    AUD_MCH_SEL_NUM = 9,
    AUD_MCH_SEL_NULL = 255,
} AudMchSel_e;

typedef enum
{
    AUD_MCH_CLK_REF_DMIC = 0,
    AUD_MCH_CLK_REF_ADC = 1,
    AUD_MCH_CLK_REF_I2S_TDM_RX = 2,
    AUD_MCH_CLK_REF_SRC = 3,
    AUD_MCH_CLK_REF_NUM = 4,
} AudMchClkRef_e;

typedef enum
{
    AUD_MCH_SET_W1 = 0,
    AUD_MCH_SET_W2 = 1,
    AUD_MCH_SET_NUM = 2,
} AudMchSet_e;

#endif
