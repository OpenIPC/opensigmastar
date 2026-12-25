#ifndef _IMPL_AIO_HAL_COMMON_IFADO_HAL_AUDIO_TYPES_H_
#define _IMPL_AIO_HAL_COMMON_IFADO_HAL_AUDIO_TYPES_H_

#include "../hal_audio_common.h"
#include "cam_os_wrapper.h"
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
    E_CHIP_AO_HDMI_A = 0,
    E_CHIP_AO_HDMI_TOTAL = 1,
    E_CHIP_AO_HDMI_NONE = 2,
} CHIP_AO_HDMI_e;

typedef enum
{
    E_CHIP_AI_HDMI_A = 0,
    E_CHIP_AI_HDMI_TOTAL = 1,
    E_CHIP_AI_HDMI_NONE = 2,
} CHIP_AI_HDMI_e;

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
    E_CHIP_AO_DMA_START = 0,
    E_CHIP_AO_DMA_AO_A_L = 1,
    E_CHIP_AO_DMA_AO_A_R = 2,
    E_CHIP_AO_DMA_AO_B_L = 3,
    E_CHIP_AO_DMA_AO_B_R = 4,
    E_CHIP_AO_DMA_DIRECT_A_L = 5,
    E_CHIP_AO_DMA_DIRECT_A_R = 6,
    E_CHIP_AO_DMA_DIRECT_B_L = 7,
    E_CHIP_AO_DMA_DIRECT_B_R = 8,
    E_CHIP_AO_DMA_END = 8,
    E_CHIP_AO_DMA_TOTAL = 9,
} CHIP_AO_DMA_e;

typedef enum
{
    E_CHIP_AIO_I2S_RX_START = 0,
    E_CHIP_AIO_I2S_RX_A = 0,
    E_CHIP_AIO_I2S_RX_B = 1,
    E_CHIP_AIO_I2S_RX_END = 1,
    E_CHIP_AIO_I2S_TX_START = 2,
    E_CHIP_AIO_I2S_TX_A = 2,
    E_CHIP_AIO_I2S_TX_B = 3,
    E_CHIP_AIO_I2S_TX_END = 3,
    E_CHIP_AIO_I2S_TOTAL = 4,
    E_CHIP_AIO_I2S_NONE = 5,
} CHIP_AIO_I2S_e;

typedef enum
{
    E_AUD_HPF_ADC1 = 0,
    E_AUD_HPF_DMIC = 1,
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
    E_CHIP_DPGA_E = 2,
    E_CHIP_DPGA_G = 3,
    E_CHIP_DPGA_J = 4,
    E_CHIP_DPGA_TOTAL = 5,
    E_CHIP_DPGA_NONE = 6,
} EN_CHIP_DPGA;

typedef enum
{
    E_CHIP_ADC_MUX_SINGLE_MODE = 0,
    E_CHIP_ADC_MUX_DIFFERENTIAL_MODE = 1,
    E_CHIP_ADC_MUX_TOTAL = 2,
    E_CHIP_ADC_MUX_NONE = 3,
} CHIP_ADC_MUX_e;

typedef enum
{
    E_CHIP_AI_MCH_A = 0,
    E_CHIP_AI_MCH_B = 1,
    E_CHIP_AI_MCH_C = 2,
    E_CHIP_AI_MCH_D = 3,
    E_CHIP_AI_MCH_E = 4,
    E_CHIP_AI_MCH_TOTAL = 5,
    E_CHIP_AI_MCH_NONE = 6,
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
    E_AUD_SRC_NULL = 0,
    E_AUD_SRC1 = 1,
    E_AUD_SRC2 = 2,
    E_AUD_SRC_NUM = 2,
} SrcFrom_e;

typedef struct
{
    MI_U32 nSrcMuxIndex;
    MI_U32 nSrcMixerIndex;
    MI_BOOL nSrcUse;
} SrcPathAttr_t;

typedef struct
{
    u16 nChannels;
    u16 nBitWidth;
    AudRate_e nSampleRate;
    SrcFrom_e nClockRef;
    SrcPathAttr_t nLeftPath;
    SrcPathAttr_t nRightPath;
    MI_BOOL nUseSrc;
    MI_U32 u32LocalFullCnt;
    MI_U32 u32LocalEmptyCnt;
    MI_U32 u32XrunIrqCnt;
    MI_U32 u32PeriodIrqCnt;
} DmaPar_t;

typedef struct
{
    volatile MI_BOOL used;
    AudRate_e nSrcInputSampleRate;
} SrcStaTab_t;

typedef struct
{
    volatile MI_BOOL used;
    CHIP_AO_DMA_e from;
    MI_U8 nDmaCh;
} SrcMuxTab_t;

typedef struct
{
    volatile MI_BOOL used;
    MI_U32 from;
    AO_CH_e to;
} SrcMixTab_t;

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

typedef enum
{
    E_AUD_ADC_LINEIN = 0,
    E_AUD_DAC_LINEOUT = 1,
    E_AUD_ATOP_NUM = 2,
} AudAtopPath_e;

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
    MI_BOOL bBckInv;
    MI_U8 nShortFF;
    MI_U8 nPgm;
    MI_BOOL bIsActive;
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
    E_AUD_MUX_I2S_TDM_TX1_DATA_SEL = 10,
    E_AUD_MUX_I2S_1_CFG_00 = 11,
    E_AUD_MUX_SDM_DINL = 12,
    E_AUD_MUX_SDM_DINR = 13,
    E_AUD_MUX_AO_HDMI = 14,
    E_AUD_MUX_AO_SPDIF_TX = 15,
    E_AUD_MUX_TDM1_TX = 16,
    E_AUD_MUX_TDM2_TX = 17,
    E_AUD_MUX_MMC1_DIN_L_SEL = 18,
    E_AUD_MUX_MMC1_DIN_R_SEL = 19,
    E_AUD_MUX_MMC2_DIN_L_SEL = 20,
    E_AUD_MUX_MMC2_DIN_R_SEL = 21,
    E_AUD_MUX_NUM = 22,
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
    E_AUD_MCH_SEL_FIXED_ZERO = 18,
    E_AUD_MCH_SEL_NUM = 19,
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

#endif
