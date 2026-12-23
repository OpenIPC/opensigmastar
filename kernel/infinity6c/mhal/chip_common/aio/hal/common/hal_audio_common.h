#ifndef _MHAL_CHIP_COMMON_AIO_HAL_COMMON_HAL_AUDIO_COMMON_H_
#define _MHAL_CHIP_COMMON_AIO_HAL_COMMON_HAL_AUDIO_COMMON_H_

#include "../../drv/pub/mhal_audio_common.h"

typedef unsigned char U8;

typedef signed char S8;

typedef short unsigned int U16;

typedef short int S16;

typedef unsigned int U32;

typedef int S32;

typedef long long unsigned int U64;

typedef unsigned int BOOL;

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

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
    E_AI_CH_HDMI_A_0 = 10,
    E_AI_CH_HDMI_A_1 = 11,
    E_AI_CH_ECHO_A_0 = 12,
    E_AI_CH_ECHO_A_1 = 13,
    E_AI_CH_I2S_RX_A_0 = 14,
    E_AI_CH_I2S_RX_A_1 = 15,
    E_AI_CH_I2S_RX_A_2 = 16,
    E_AI_CH_I2S_RX_A_3 = 17,
    E_AI_CH_I2S_RX_A_4 = 18,
    E_AI_CH_I2S_RX_A_5 = 19,
    E_AI_CH_I2S_RX_A_6 = 20,
    E_AI_CH_I2S_RX_A_7 = 21,
    E_AI_CH_I2S_RX_A_8 = 22,
    E_AI_CH_I2S_RX_A_9 = 23,
    E_AI_CH_I2S_RX_A_10 = 24,
    E_AI_CH_I2S_RX_A_11 = 25,
    E_AI_CH_I2S_RX_A_12 = 26,
    E_AI_CH_I2S_RX_A_13 = 27,
    E_AI_CH_I2S_RX_A_14 = 28,
    E_AI_CH_I2S_RX_A_15 = 29,
    E_AI_CH_I2S_RX_B_0 = 30,
    E_AI_CH_I2S_RX_B_1 = 31,
    E_AI_CH_I2S_RX_B_2 = 32,
    E_AI_CH_I2S_RX_B_3 = 33,
    E_AI_CH_I2S_RX_B_4 = 34,
    E_AI_CH_I2S_RX_B_5 = 35,
    E_AI_CH_I2S_RX_B_6 = 36,
    E_AI_CH_I2S_RX_B_7 = 37,
    E_AI_CH_I2S_RX_B_8 = 38,
    E_AI_CH_I2S_RX_B_9 = 39,
    E_AI_CH_I2S_RX_B_10 = 40,
    E_AI_CH_I2S_RX_B_11 = 41,
    E_AI_CH_I2S_RX_B_12 = 42,
    E_AI_CH_I2S_RX_B_13 = 43,
    E_AI_CH_I2S_RX_B_14 = 44,
    E_AI_CH_I2S_RX_B_15 = 45,
    E_AI_CH_I2S_RX_C_0 = 46,
    E_AI_CH_I2S_RX_C_1 = 47,
    E_AI_CH_I2S_RX_C_2 = 48,
    E_AI_CH_I2S_RX_C_3 = 49,
    E_AI_CH_I2S_RX_C_4 = 50,
    E_AI_CH_I2S_RX_C_5 = 51,
    E_AI_CH_I2S_RX_C_6 = 52,
    E_AI_CH_I2S_RX_C_7 = 53,
    E_AI_CH_I2S_RX_C_8 = 54,
    E_AI_CH_I2S_RX_C_9 = 55,
    E_AI_CH_I2S_RX_C_10 = 56,
    E_AI_CH_I2S_RX_C_11 = 57,
    E_AI_CH_I2S_RX_C_12 = 58,
    E_AI_CH_I2S_RX_C_13 = 59,
    E_AI_CH_I2S_RX_C_14 = 60,
    E_AI_CH_I2S_RX_C_15 = 61,
    E_AI_CH_I2S_RX_D_0 = 62,
    E_AI_CH_I2S_RX_D_1 = 63,
    E_AI_CH_I2S_RX_D_2 = 64,
    E_AI_CH_I2S_RX_D_3 = 65,
    E_AI_CH_I2S_RX_D_4 = 66,
    E_AI_CH_I2S_RX_D_5 = 67,
    E_AI_CH_I2S_RX_D_6 = 68,
    E_AI_CH_I2S_RX_D_7 = 69,
    E_AI_CH_I2S_RX_D_8 = 70,
    E_AI_CH_I2S_RX_D_9 = 71,
    E_AI_CH_I2S_RX_D_10 = 72,
    E_AI_CH_I2S_RX_D_11 = 73,
    E_AI_CH_I2S_RX_D_12 = 74,
    E_AI_CH_I2S_RX_D_13 = 75,
    E_AI_CH_I2S_RX_D_14 = 76,
    E_AI_CH_I2S_RX_D_15 = 77,
    E_AI_CH_TOTAL = 78,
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
    E_AO_CH_TOTAL = 12,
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
    E_AO_DEV_DAC_START = 0,
    E_AO_DEV_DAC_A = 0,
    E_AO_DEV_DAC_B = 1,
    E_AO_DEV_DAC_C = 2,
    E_AO_DEV_DAC_D = 3,
    E_AO_DEV_DAC_END = 3,
    E_AO_DEV_HDMI_START = 4,
    E_AO_DEV_HDMI_A = 4,
    E_AO_DEV_HDMI_END = 4,
    E_AO_DEV_ECHO_START = 5,
    E_AO_DEV_ECHO_A = 5,
    E_AO_DEV_ECHO_END = 5,
    E_AO_DEV_I2S_TX_START = 6,
    E_AO_DEV_I2S_TX_A = 6,
    E_AO_DEV_I2S_TX_B = 7,
    E_AO_DEV_I2S_TX_END = 7,
    E_AO_DEV_TOTAL = 8,
} AO_DEV_e;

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
} AUDIO_TDM_e;

typedef struct
{
    MHAL_AI_Dma_e enAiDma;
    MHAL_AI_IF_e eAiIf[4];
} AI_ATTACH_t;

typedef struct
{
    MHAL_AO_Dma_e enAoDma;
    MHAL_AO_IF_e eAoIf[2];
} AO_ATTACH_t;

#endif
