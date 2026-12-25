#ifndef _LINUX_INIT_AIO_AIO_INIT_H_
#define _LINUX_INIT_AIO_AIO_INIT_H_

#include "mi_common_datatype.h"

typedef enum
{
    E_INFO_TYPE_IRQ_NUM = 0,
    E_INFO_TYPE_I2S_RX0_TDM_WS_PGM = 1,
    E_INFO_TYPE_I2S_RX0_TDM_WS_WIDTH = 2,
    E_INFO_TYPE_I2S_RX0_TDM_WS_INV = 3,
    E_INFO_TYPE_I2S_RX0_TDM_BCK_INV = 4,
    E_INFO_TYPE_I2S_TX0_TDM_WS_PGM = 5,
    E_INFO_TYPE_I2S_TX0_TDM_WS_WIDTH = 6,
    E_INFO_TYPE_I2S_TX0_TDM_WS_INV = 7,
    E_INFO_TYPE_I2S_TX0_TDM_BCK_INV = 8,
    E_INFO_TYPE_I2S_TX0_TDM_ACTIVE_SLOT = 9,
    E_INFO_TYPE_DMIC_BCK_EXT_MODE = 10,
    E_INFO_TYPE_KEEP_ADC_POWER_ON = 11,
    E_INFO_TYPE_KEEP_DAC_POWER_ON = 12,
    E_INFO_TYPE_I2S_RX_MODE = 13,
    E_INFO_TYPE_I2S_RX_SHORT_FF_MODE = 14,
    E_INFO_TYPE_I2S_TX_SHORT_FF_MODE = 15,
    E_INFO_TYPE_AMP_GPIO = 16,
    E_INFO_TYPE_I2S_RX0_TDM_CH_SWAP = 17,
    E_INFO_TYPE_I2S_TX0_TDM_CH_SWAP = 18,
    E_INFO_TYPE_HPF_ADC1_LEVEL = 19,
    E_INFO_TYPE_HPF_ADC2_LEVEL = 20,
    E_INFO_TYPE_HPF_DMIC_LEVEL = 21,
    E_INFO_TYPE_DMIC_BCK_MODE = 22,
    E_INFO_TYPE_ADC_OUT_SEL = 23,
} InfoType_e;

MI_S32 _GetU32InfoFromDtsByType(InfoType_e eType, MI_U32 *pu32Value);

MI_S32 _GetArrayInfoFromDtsByType(InfoType_e eType, MI_U32 *pau32Array, MI_U32 u32ArrayItems);

int _EnableClk(void);

int _InitAudPll(void);

int _InitClk432Pll(void);

int _DeinitAudMain(void);

int _SetBachPLLandMclkFreq(unsigned long nRate);

#endif
