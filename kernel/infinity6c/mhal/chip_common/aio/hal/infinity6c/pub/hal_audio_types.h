#ifndef _MHAL_CHIP_COMMON_AIO_HAL_INFINITY6C_PUB_HAL_AUDIO_TYPES_H_
#define _MHAL_CHIP_COMMON_AIO_HAL_INFINITY6C_PUB_HAL_AUDIO_TYPES_H_

#include "../../common/hal_audio_common.h"

typedef enum
{
    E_CHIP_AI_ADC_A = 0,
    E_CHIP_AI_ADC_B = 1,
    E_CHIP_AI_ADC_TOTAL = 2,
    E_CHIP_AI_ADC_NONE = 3,
} CHIP_AI_ADC_e;

typedef enum
{
    E_CHIP_AI_DMIC_A = 0,
    E_CHIP_AI_DMIC_TOTAL = 1,
    E_CHIP_AI_DMIC_NONE = 2,
} CHIP_AI_DMIC_e;

typedef enum
{
    E_CHIP_AO_DAC_A = 0,
    E_CHIP_AO_DAC_B = 1,
    E_CHIP_AO_DAC_TOTAL = 2,
    E_CHIP_AO_DAC_NONE = 3,
} CHIP_AO_DAC_e;

typedef enum
{
    E_AUD_AO_CH_MODE_STEREO = 0,
    E_AUD_AO_CH_MODE_DOUBLE_MONO = 1,
    E_AUD_AO_CH_MODE_DOUBLE_LEFT = 2,
    E_AUD_AO_CH_MODE_DOUBLE_RIGHT = 3,
    E_AUD_AO_CH_MODE_EXCHANGE = 4,
    E_AUD_AO_CH_MODE_ONLY_LEFT = 5,
    E_AUD_AO_CH_MODE_ONLY_RIGHT = 6,
} AudAoChMode_e;

typedef enum
{
    E_CHIP_AIO_DMA_AI_START = 0,
    E_CHIP_AIO_DMA_AI_A = 0,
    E_CHIP_AIO_DMA_AI_B = 1,
    E_CHIP_AIO_DMA_AI_END = 1,
    E_CHIP_AIO_DMA_AI_DIRECT_A = 2,
    E_CHIP_AIO_DMA_AO_START = 3,
    E_CHIP_AIO_DMA_AO_A = 3,
    E_CHIP_AIO_DMA_AO_B = 4,
    E_CHIP_AIO_DMA_AO_END = 4,
    E_CHIP_AIO_DMA_AO_DIRECT_A = 5,
    E_CHIP_AIO_DMA_TOTAL = 6,
} CHIP_AIO_DMA_e;

typedef enum
{
    E_CHIP_AIO_I2S_RX_START = 0,
    E_CHIP_AIO_I2S_RX_A = 0,
    E_CHIP_AIO_I2S_RX_END = 0,
    E_CHIP_AIO_I2S_TX_START = 1,
    E_CHIP_AIO_I2S_TX_A = 1,
    E_CHIP_AIO_I2S_TX_END = 1,
    E_CHIP_AIO_I2S_TOTAL = 2,
    E_CHIP_AIO_I2S_NONE = 3,
} CHIP_AIO_I2S_e;

typedef enum
{
    E_AUD_HPF_ADC1_DMIC_2CH = 0,
    E_AUD_HPF_DMIC_4CH = 1,
    E_AUD_HPF_DEV_NUM = 2,
    E_AUD_HPF_DEV_NULL = 255,
} AudHpfDev_e;

typedef enum
{
    E_CHIP_AIO_ATOP_ADC_AB = 0,
    E_CHIP_AIO_ATOP_DAC_AB = 1,
    E_CHIP_AIO_ATOP_TOTAL = 2,
    E_CHIP_AIO_ATOP_NONE = 3,
} CHIP_AIO_ATOP_e;

typedef enum
{
    E_CHIP_DPGA_A = 0,
    E_CHIP_DPGA_C = 1,
    E_CHIP_DPGA_D = 2,
    E_CHIP_DPGA_E = 3,
    E_CHIP_DPGA_TOTAL = 4,
    E_CHIP_DPGA_NONE = 5,
} EN_CHIP_DPGA;

typedef enum
{
    E_CHIP_ADC_MUX_MICIN = 0,
    E_CHIP_ADC_MUX_LINEIN = 1,
    E_CHIP_ADC_MUX_TOTAL = 2,
    E_CHIP_ADC_MUX_NONE = 3,
} CHIP_ADC_MUX_e;

typedef enum
{
    E_CHIP_AI_MCH_A = 0,
    E_CHIP_AI_MCH_TOTAL = 1,
    E_CHIP_AI_MCH_NONE = 2,
} EN_CHIP_AI_MCH;

typedef enum
{
    E_AUD_RATE_SLAVE = 0,
    E_AUD_RATE_8K = 1,
    E_AUD_RATE_11K = 2,
    E_AUD_RATE_12K = 3,
    E_AUD_RATE_16K = 4,
    E_AUD_RATE_22K = 5,
    E_AUD_RATE_24K = 6,
    E_AUD_RATE_32K = 7,
    E_AUD_RATE_44K = 8,
    E_AUD_RATE_48K = 9,
    E_AUD_RATE_96K = 10,
    E_AUD_RATE_192K = 11,
    E_AUD_RATE_NUM = 12,
    E_AUD_RATE_NULL = 255,
} AudRate_e;

typedef enum
{
    E_AUD_BITWIDTH_16 = 0,
    E_AUD_BITWIDTH_32 = 1,
} AudBitWidth_e;

typedef enum
{
    E_AUD_I2S_MODE_I2S = 0,
    E_AUD_I2S_MODE_TDM = 1,
} AudI2sMode_e;

typedef enum
{
    E_AUD_I2S_MSMODE_MASTER = 0,
    E_AUD_I2S_MSMODE_SLAVE = 1,
} AudI2sMsMode_e;

typedef enum
{
    E_AUD_I2S_FMT_I2S = 0,
    E_AUD_I2S_FMT_LEFT_JUSTIFY = 1,
} AudI2sFmt_e;

typedef enum
{
    E_AUD_I2S_MCK_NULL = 0,
    E_AUD_I2S_MCK_12_288M = 1,
    E_AUD_I2S_MCK_16_384M = 2,
    E_AUD_I2S_MCK_18_432M = 3,
    E_AUD_I2S_MCK_24_576M = 4,
    E_AUD_I2S_MCK_24M = 5,
    E_AUD_I2S_MCK_48M = 6,
} AudI2sMck_e;

typedef enum
{
    E_AUD_I2S_WIRE_4 = 0,
    E_AUD_I2S_WIRE_6 = 1,
    E_AUD_I2S_WIRE_NULL = 255,
} AudWireMode_e;

typedef enum
{
    E_AUD_TDM_CHN_MAP0 = 0,
    E_AUD_TDM_CHN_MAP1 = 1,
    E_AUD_TDM_CHN_MAP2 = 2,
    E_AUD_TDM_CHN_MAP_NULL = 255,
} AudTdmChnMap_e;

typedef struct
{
    AudI2sMode_e enI2sMode;
    AudI2sMsMode_e eMsMode;
    AudI2sFmt_e eFormat;
    AudBitWidth_e enI2sWidth;
    AudI2sMck_e eMck;
    U16 nChannelNum;
    AudRate_e eRate;
    AudWireMode_e eWireMode;
    void *pPriData;
} AudI2sCfg_t;

typedef enum
{
    E_AUD_I2S_CLK_REF_DMIC = 0,
    E_AUD_I2S_CLK_REF_ADC = 1,
    E_AUD_I2S_CLK_REF_I2S_TDM_RX = 2,
    E_AUD_I2S_CLK_REF_SRC = 3,
    E_AUD_I2S_CLK_REF_NUM = 4,
    E_AUD_I2S_CLK_REF_NULL = 255,
} AudI2sClkRef_e;

typedef enum
{
    E_AUD_MUX_MMC1 = 0,
    E_AUD_MUX_MMC2 = 1,
    E_AUD_MUX_DMAWR1 = 2,
    E_AUD_MUX_DMAWR1_MCH = 3,
    E_AUD_MUX_DMAWR2_MCH = 4,
    E_AUD_MUX_DMARD1_TDM_SEL = 5,
    E_AUD_MUX_DMARD2_TDM_SEL = 6,
    E_AUD_MUX_I2STDM_RX = 7,
    E_AUD_MUX_I2S_TX = 8,
    E_AUD_MUX_I2S_CFG_00 = 9,
    E_AUD_MUX_I2S_1_CFG_00 = 10,
    E_AUD_MUX_SDM_DINL = 11,
    E_AUD_MUX_SDM_DINR = 12,
    E_AUD_MUX_AO_HDMI = 13,
    E_AUD_MUX_SRC_MIXER1_L = 14,
    E_AUD_MUX_SRC_MIXER1_R = 15,
    E_AUD_MUX_NUM = 16,
    E_AUD_MUX_NULL = 255,
} AudMux_e;

typedef enum
{
    E_AUD_MCH_SEL_DMIC01 = 0,
    E_AUD_MCH_SEL_DMIC23 = 1,
    E_AUD_MCH_SEL_DMIC45 = 2,
    E_AUD_MCH_SEL_AMIC01 = 3,
    E_AUD_MCH_SEL_AMIC23 = 4,
    E_AUD_MCH_SEL_I2S_A_RX01 = 5,
    E_AUD_MCH_SEL_I2S_A_RX23 = 6,
    E_AUD_MCH_SEL_I2S_A_RX45 = 7,
    E_AUD_MCH_SEL_I2S_A_RX67 = 8,
    E_AUD_MCH_SEL_I2S_A_RX89 = 9,
    E_AUD_MCH_SEL_I2S_A_RXAB = 10,
    E_AUD_MCH_SEL_I2S_A_RXCD = 11,
    E_AUD_MCH_SEL_I2S_A_RXEF = 12,
    E_AUD_MCH_SEL_SRC01 = 13,
    E_AUD_MCH_SEL_SRC23 = 14,
    E_AUD_MCH_SEL_NUM = 15,
    E_AUD_MCH_SEL_NULL = 255,
} AudMchSel_e;

typedef enum
{
    E_AUD_MCH_CLK_REF_DMIC = 0,
    E_AUD_MCH_CLK_REF_ADC = 1,
    E_AUD_MCH_CLK_REF_I2S_TDM_RX = 2,
    E_AUD_MCH_CLK_REF_SRC = 3,
    E_AUD_MCH_CLK_REF_NUM = 4,
    E_AUD_MCH_CLK_REF_NONE = 5,
} AudMchClkRef_e;

typedef enum
{
    E_AUD_AO_CLK_REF_A = 0,
    E_AUD_AO_CLK_REF_I2S_TDM_TX_A = 1,
    E_AUD_AO_CLK_REF_I2S_TDM_TX_B = 2,
    E_AUD_AO_CLK_REF_NUM = 3,
    E_AUD_AO_CLK_REF_NONE = 4,
} AudAoClkRef_e;

#endif
