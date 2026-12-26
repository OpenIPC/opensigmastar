#ifndef _HAL_AUDIO_TYPES_H_
#define _HAL_AUDIO_TYPES_H_

typedef struct HAL_AUDIO_DtsConfig_s DTS_CONFIG_ST;

#include "mi_common_datatype.h"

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
    E_CHIP_AO_DAC_TOTAL = 1,
    E_CHIP_AO_DAC_NONE = 2,
} CHIP_AO_DAC_e;

typedef enum
{
    E_CHIP_AO_HDMI_TOTAL = 0,
    E_CHIP_AO_HDMI_NONE = 1,
} CHIP_AO_HDMI_e;

typedef enum
{
    E_CHIP_AIO_DMA_AI_START = 0,
    E_CHIP_AIO_DMA_AI_A = 0,
    E_CHIP_AIO_DMA_AI_B = 1,
    E_CHIP_AIO_DMA_AI_C = 2,
    E_CHIP_AIO_DMA_AI_D = 3,
    E_CHIP_AIO_DMA_AI_E = 4,
    E_CHIP_AIO_DMA_AI_DIRECT_A = 5,
    E_CHIP_AIO_DMA_AI_DIRECT_B = 6,
    E_CHIP_AIO_DMA_AI_END = 6,
    E_CHIP_AIO_DMA_AO_START = 7,
    E_CHIP_AIO_DMA_AO_A = 7,
    E_CHIP_AIO_DMA_AO_B = 8,
    E_CHIP_AIO_DMA_AO_C = 9,
    E_CHIP_AIO_DMA_AO_D = 10,
    E_CHIP_AIO_DMA_AO_E = 11,
    E_CHIP_AIO_DMA_AO_DIRECT_A = 12,
    E_CHIP_AIO_DMA_AO_DIRECT_B = 13,
    E_CHIP_AIO_DMA_AO_END = 13,
    E_CHIP_AIO_DMA_TOTAL = 14,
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
    E_CHIP_AIO_SPDIF_TX_START = 0,
    E_CHIP_AIO_SPDIF_TX_A = 0,
    E_CHIP_AIO_SPDIF_TX_END = 0,
    E_CHIP_AIO_SPDIF_TOTAL = 1,
    E_CHIP_AIO_SPDIF_NONE = 2,
} CHIP_AIO_SPDIF_e;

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
    E_CHIP_ADC_MUX_MICIN_DIFF = 0,
    E_CHIP_ADC_MUX_MICIN_SINGLE = 1,
    E_CHIP_ADC_MUX_LINEIN = 2,
    E_CHIP_ADC_MUX_TOTAL = 3,
    E_CHIP_ADC_MUX_NONE = 4,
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
} AudBitWidth_e;

typedef enum
{
    E_AUD_SRC_NULL = 0,
    E_AUD_SRC1 = 1,
    E_AUD_SRC_NUM = 1,
} SrcFrom_e;

typedef struct
{
    MI_U32 nSrcMuxIndex;
    MI_U32 nSrcMixerIndex;
    MI_BOOL nSrcUse;
} SrcPathAttr_t;

typedef struct
{
    MI_U16 nChannels;
    MI_U16 nBitWidth;
    AudRate_e nSampleRate;
    SrcFrom_e nClockRef;
    SrcPathAttr_t nLeftPath;
    SrcPathAttr_t nRightPath;
    MI_BOOL nUseSrc;
} DmaPar_t;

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
    E_AUD_I2S_MCK_22_5792M = 4,
    E_AUD_I2S_MCK_24_576M = 5,
    E_AUD_I2S_MCK_32_768M = 6,
    E_AUD_I2S_MCK_36_864M = 7,
    E_AUD_I2S_MCK_49_152M = 8,
    E_AUD_I2S_MCK_76_8M = 9,
    E_AUD_I2S_MCK_24M = 10,
    E_AUD_I2S_MCK_48M = 11,
} AudI2sMck_e;

typedef enum
{
    E_AUD_I2S_WIRE_6 = 0,
    E_AUD_I2S_WIRE_4 = 1,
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
    MI_U16 nChannelNum;
    AudRate_e eRate;
    AudWireMode_e eWireMode;
    MI_BOOL bDetailNeed;
    MI_BOOL bWsFmt;
    MI_BOOL bWsInv;
    MI_U8 nWsWidth;
    MI_U8 nPgm;
    MI_BOOL bBckInv;
    MI_BOOL bIsActive;
    MI_U8 nShortFF;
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
    E_AUD_MUX_SDM_MIXER_R = 2,
    E_AUD_MUX_SDM_MIXER_L = 3,
    E_AUD_MUX_DMAWR1 = 4,
    E_AUD_MUX_DMAWR1_MCH = 5,
    E_AUD_MUX_DMAWR2_MCH = 6,
    E_AUD_MUX_DMARD1_TDM_SEL = 7,
    E_AUD_MUX_DMARD2_TDM_SEL = 8,
    E_AUD_MUX_I2STDM_RX = 9,
    E_AUD_MUX_I2S_TX = 10,
    E_AUD_MUX_I2S_CFG_00 = 11,
    E_AUD_MUX_I2S_TDM_TX1_DATA_SEL = 12,
    E_AUD_MUX_I2S_1_CFG_00 = 13,
    E_AUD_MUX_SDM_DINL = 14,
    E_AUD_MUX_SDM_DINR = 15,
    E_AUD_MUX_AMIC_AND_DMIC = 16,
    E_AUD_MUX_AO_HDMI = 17,
    E_AUD_MUX_AO_SPDIF_TX = 18,
    E_AUD_MUX_TDM1_TX = 19,
    E_AUD_MUX_TDM2_TX = 20,
    E_AUD_MUX_MMC1_DIN_L_SEL = 21,
    E_AUD_MUX_MMC1_DIN_R_SEL = 22,
    E_AUD_MUX_MMC2_DIN_L_SEL = 23,
    E_AUD_MUX_MMC2_DIN_R_SEL = 24,
    E_AUD_MUX_NUM = 25,
    E_AUD_MUX_NULL = 255,
} AudMux_e;

typedef enum
{
    E_AUD_MCH_SEL_DMIC01 = 0,
    E_AUD_MCH_SEL_DMIC23 = 1,
    E_AUD_MCH_SEL_DMIC45 = 2,
    E_AUD_MCH_SEL_DMIC67 = 3,
    E_AUD_MCH_SEL_AMIC01 = 4,
    E_AUD_MCH_SEL_AMIC23 = 5,
    E_AUD_MCH_SEL_I2S_A_RX01 = 6,
    E_AUD_MCH_SEL_I2S_A_RX23 = 7,
    E_AUD_MCH_SEL_I2S_A_RX45 = 8,
    E_AUD_MCH_SEL_I2S_A_RX67 = 9,
    E_AUD_MCH_SEL_I2S_A_RX89 = 10,
    E_AUD_MCH_SEL_I2S_A_RXAB = 11,
    E_AUD_MCH_SEL_I2S_A_RXCD = 12,
    E_AUD_MCH_SEL_I2S_A_RXEF = 13,
    E_AUD_MCH_SEL_I2S_B_RX01 = 14,
    E_AUD_MCH_SEL_SRC01 = 15,
    E_AUD_MCH_SEL_SRC23 = 16,
    E_AUD_MCH_SEL_HDMI_RX_01 = 17,
    E_AUD_MCH_SEL_HDMI_TX_01 = 18,
    E_AUD_MCH_SEL_FIXED_ZERO = 19,
    E_AUD_MCH_SEL_NUM = 20,
    E_AUD_MCH_SEL_NULL = 255,
} AudMchSel_e;

typedef enum
{
    E_AUD_MCH_CH_BIND_01 = 0,
    E_AUD_MCH_CH_BIND_23 = 1,
    E_AUD_MCH_CH_BIND_45 = 2,
    E_AUD_MCH_CH_BIND_67 = 3,
    E_AUD_MCH_CH_BIND_NUM = 4,
} AudMchChBind_e;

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
    E_AUD_AO_CLK_REF_B = 1,
    E_AUD_AO_CLK_REF_I2S_TDM_TX_A = 2,
    E_AUD_AO_CLK_REF_I2S_TDM_TX_B = 3,
    E_AUD_AO_CLK_REF_HDMI_RX = 4,
    E_AUD_AO_CLK_REF_NUM = 5,
    E_AUD_AO_CLK_REF_NONE = 6,
} AudAoClkRef_e;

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

typedef struct
{
    MI_U8 nChannelStatusMode : 2;
    MI_U8 nState : 3;
    MI_U8 nCopyRight : 1;
    MI_U8 nLinearPcm : 1;
    MI_U8 nConsumer : 1;
    MI_U8 nCategoryCode : 8;
    MI_U8 nChannelNumber : 4;
    MI_U8 nSourceNumber : 4;
    MI_U8 nReserved0 : 2;
    MI_U8 nClockAccuracy : 2;
    MI_U8 nSamplingFrequency : 4;
    MI_U8 nOriginalSamplingFrequency : 4;
    MI_U8 nWordLength : 4;
    MI_U8 nReserved1 : 6;
    MI_U8 nCgmsA : 2;
} AudSGSChannelStatus_t;

typedef enum
{
    E_DTS_CONFIG_KEY_START = 0,
    E_AMP_GPIO = 0,
    E_I2SA_RX0_TDM_BCK_INV = 1,
    E_I2SA_TX0_TDM_BCK_INV = 2,
    E_HPF_ADC1_LEVEL = 3,
    E_DMIC_BCK_MODE = 4,
    E_DMIC_DELAY_MODE = 5,
    E_DEBUG_LEVEL = 6,
    E_KEEP_DAC_POWER_ON = 7,
    E_KEEP_ADC_POWER_ON = 8,
    E_DTS_CONFIG_KEY_TOTAL = 9,
} DTS_CONFIG_KEY_e;

typedef struct
{
    MI_U16 bank;
    MI_U16 addr;
    MI_U16 mask;
    MI_U16 shift;
    MI_U16 val;
    DTS_CONFIG_KEY_e key;
} AudReg_t;

struct HAL_AUDIO_DtsConfig_s
{
    const char *name;
    MI_S16 arraySize;
    MI_S16 defValue;
};

typedef struct HAL_AUDIO_DtsConfig_s DTS_CONFIG_ST;

#endif
