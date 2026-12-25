#ifndef _IMPL_AIO_HAL_COMMON_HAL_AUDIO_COMMON_H_
#define _IMPL_AIO_HAL_COMMON_HAL_AUDIO_COMMON_H_

#include "mhal_audio_common.h"

typedef enum
{
    E_AI_CH_ADC_A_0 = 0,
    E_AI_CH_ADC_B_0 = 1,
    E_AI_CH_ADC_C_0 = 2,
    E_AI_CH_ADC_D_0 = 3,
    E_AI_CH_DMIC_A_0 = 4,
    E_AI_CH_DMIC_A_1 = 5,
    E_AI_CH_DMIC_A_2 = 6,
    E_AI_CH_DMIC_A_3 = 7,
    E_AI_CH_DMIC_A_4 = 8,
    E_AI_CH_DMIC_A_5 = 9,
    E_AI_CH_DMIC_A_6 = 10,
    E_AI_CH_DMIC_A_7 = 11,
    E_AI_CH_HDMI_A_0 = 12,
    E_AI_CH_HDMI_A_1 = 13,
    E_AI_CH_ECHO_A_0 = 14,
    E_AI_CH_ECHO_A_1 = 15,
    E_AI_CH_I2S_RX_A_0 = 16,
    E_AI_CH_I2S_RX_A_1 = 17,
    E_AI_CH_I2S_RX_A_2 = 18,
    E_AI_CH_I2S_RX_A_3 = 19,
    E_AI_CH_I2S_RX_A_4 = 20,
    E_AI_CH_I2S_RX_A_5 = 21,
    E_AI_CH_I2S_RX_A_6 = 22,
    E_AI_CH_I2S_RX_A_7 = 23,
    E_AI_CH_I2S_RX_A_8 = 24,
    E_AI_CH_I2S_RX_A_9 = 25,
    E_AI_CH_I2S_RX_A_10 = 26,
    E_AI_CH_I2S_RX_A_11 = 27,
    E_AI_CH_I2S_RX_A_12 = 28,
    E_AI_CH_I2S_RX_A_13 = 29,
    E_AI_CH_I2S_RX_A_14 = 30,
    E_AI_CH_I2S_RX_A_15 = 31,
    E_AI_CH_I2S_RX_B_0 = 32,
    E_AI_CH_I2S_RX_B_1 = 33,
    E_AI_CH_I2S_RX_B_2 = 34,
    E_AI_CH_I2S_RX_B_3 = 35,
    E_AI_CH_I2S_RX_B_4 = 36,
    E_AI_CH_I2S_RX_B_5 = 37,
    E_AI_CH_I2S_RX_B_6 = 38,
    E_AI_CH_I2S_RX_B_7 = 39,
    E_AI_CH_I2S_RX_B_8 = 40,
    E_AI_CH_I2S_RX_B_9 = 41,
    E_AI_CH_I2S_RX_B_10 = 42,
    E_AI_CH_I2S_RX_B_11 = 43,
    E_AI_CH_I2S_RX_B_12 = 44,
    E_AI_CH_I2S_RX_B_13 = 45,
    E_AI_CH_I2S_RX_B_14 = 46,
    E_AI_CH_I2S_RX_B_15 = 47,
    E_AI_CH_I2S_RX_C_0 = 48,
    E_AI_CH_I2S_RX_C_1 = 49,
    E_AI_CH_I2S_RX_C_2 = 50,
    E_AI_CH_I2S_RX_C_3 = 51,
    E_AI_CH_I2S_RX_C_4 = 52,
    E_AI_CH_I2S_RX_C_5 = 53,
    E_AI_CH_I2S_RX_C_6 = 54,
    E_AI_CH_I2S_RX_C_7 = 55,
    E_AI_CH_I2S_RX_C_8 = 56,
    E_AI_CH_I2S_RX_C_9 = 57,
    E_AI_CH_I2S_RX_C_10 = 58,
    E_AI_CH_I2S_RX_C_11 = 59,
    E_AI_CH_I2S_RX_C_12 = 60,
    E_AI_CH_I2S_RX_C_13 = 61,
    E_AI_CH_I2S_RX_C_14 = 62,
    E_AI_CH_I2S_RX_C_15 = 63,
    E_AI_CH_I2S_RX_D_0 = 64,
    E_AI_CH_I2S_RX_D_1 = 65,
    E_AI_CH_I2S_RX_D_2 = 66,
    E_AI_CH_I2S_RX_D_3 = 67,
    E_AI_CH_I2S_RX_D_4 = 68,
    E_AI_CH_I2S_RX_D_5 = 69,
    E_AI_CH_I2S_RX_D_6 = 70,
    E_AI_CH_I2S_RX_D_7 = 71,
    E_AI_CH_I2S_RX_D_8 = 72,
    E_AI_CH_I2S_RX_D_9 = 73,
    E_AI_CH_I2S_RX_D_10 = 74,
    E_AI_CH_I2S_RX_D_11 = 75,
    E_AI_CH_I2S_RX_D_12 = 76,
    E_AI_CH_I2S_RX_D_13 = 77,
    E_AI_CH_I2S_RX_D_14 = 78,
    E_AI_CH_I2S_RX_D_15 = 79,
    E_AI_CH_TOTAL = 80,
} AI_CH_e;

typedef enum
{
    E_AO_CH_DAC_A_0 = 0,
    E_AO_CH_DAC_B_0 = 1,
    E_AO_CH_DAC_C_0 = 2,
    E_AO_CH_DAC_D_0 = 3,
    E_AO_CH_HDMI_A_0 = 4,
    E_AO_CH_HDMI_A_1 = 5,
    E_AO_CH_ECHO_A_0 = 6,
    E_AO_CH_ECHO_A_1 = 7,
    E_AO_CH_I2S_TX_A_0 = 8,
    E_AO_CH_I2S_TX_A_1 = 9,
    E_AO_CH_I2S_TX_B_0 = 10,
    E_AO_CH_I2S_TX_B_1 = 11,
    E_AO_CH_SPDIF_TX_A_0 = 12,
    E_AO_CH_SPDIF_TX_A_1 = 13,
    E_AO_CH_TOTAL = 14,
} AO_CH_e;

typedef enum
{
    E_AI_DEV_ADC_START = 0,
    E_AI_DEV_ADC_A = 0,
    E_AI_DEV_ADC_B = 1,
    E_AI_DEV_ADC_C = 2,
    E_AI_DEV_ADC_D = 3,
    E_AI_DEV_ADC_END = 3,
    E_AI_DEV_HDMI_START = 4,
    E_AI_DEV_HDMI_A = 4,
    E_AI_DEV_HDMI_END = 4,
    E_AI_DEV_DMIC_START = 5,
    E_AI_DEV_DMIC_A = 5,
    E_AI_DEV_DMIC_END = 5,
    E_AI_DEV_ECHO_START = 6,
    E_AI_DEV_ECHO_A = 6,
    E_AI_DEV_ECHO_END = 6,
    E_AI_DEV_I2S_RX_START = 7,
    E_AI_DEV_I2S_RX_A = 7,
    E_AI_DEV_I2S_RX_B = 8,
    E_AI_DEV_I2S_RX_C = 9,
    E_AI_DEV_I2S_RX_D = 10,
    E_AI_DEV_I2S_RX_END = 10,
    E_AI_DEV_TOTAL = 11,
} AI_DEV_e;

typedef enum
{
    E_AUDIO_TDM_START = 0,
    E_AUDIO_TDM_RXA = 0,
    E_AUDIO_TDM_RXB = 1,
    E_AUDIO_TDM_RXC = 2,
    E_AUDIO_TDM_RXD = 3,
    E_AUDIO_TDM_RX_END = 3,
    E_AUDIO_TDM_TXA = 4,
    E_AUDIO_TDM_TXB = 5,
    E_AUDIO_TDM_END = 5,
    E_AUDIO_TDM_TOTAL = 6,
    E_AUDIO_TDM_NULL = 255,
} AUDIO_TDM_e;

typedef struct
{
    MHAL_AI_Dma_e enAiDma;
    MHAL_AI_IF_e eAiIf[8];
} AI_ATTACH_t;

typedef struct
{
    MHAL_AO_Dma_e enAoDma;
    MHAL_AO_IF_e eAoIf[2];
} AO_ATTACH_t;

#endif
