#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "aio_init.h"
#include "mhal_audio_common.h"
#include "hal_audio_common.h"
#include "hal_audio_api.h"
#include "hal_audio_os_api.h"
#include "hal_audio_reg.h"
#include "hal_audio_sys.h"
#include "hal_audio_types.h"

#define HAL_ERR(line, fmt, ...) AUD_ERR(line, "Func:%s, Line:%d " fmt, __FUNCTION__, line, ##__VA_ARGS__)

#define AUD_LOG_REG 0x1000

#define AUD_INFO_REG(line, fmt, ...)                                                                        \
    do                                                                                                      \
    {                                                                                                       \
        if (g_debugSwitch & AUD_LOG_REG)                                                                    \
        {                                                                                                   \
            CamOsPrintf("\33[1;33m[ALSA INFO][%s][%d]: " fmt "\33[0m \n", __FUNCTION__, line, ##__VA_ARGS__); \
        }                                                                                                   \
    } while (0)

#define HPF_FREQ_NUM       16
#define DPGA_GAIN_MAX      128
#define DPGA_GAIN_MIN      -127
#define DPGA_MUTE_GAIN     -127
#define MIC_IN_GAIN_NUM    22
#define DMA_WORD_BYTE_SIZE 16
#define DMA_BUF_SIZE_MAX   0x100000
#define FS_TUNING_THR_MAX  0x1F

extern DTS_CONFIG_VALUE_UN g_dtsCfgValue[E_DTS_CONFIG_KEY_TOTAL];

static void _HAL_AUDIO_UDelay(MI_U32 u32MicroSeconds)
{
    CamOsUsDelay(u32MicroSeconds);
}

static void _HAL_AUDIO_MSleep(MI_U32 u32MilliSeconds)
{
    CamOsMsSleep(u32MilliSeconds);
}

static MI_U32 _HAL_AUDIO_ApiGetDtsValue(DTS_CONFIG_KEY_e key)
{
    return g_dtsCfgValue[key].value;
}

static MI_U32 _HAL_AUDIO_ApiGetDtsValues(DTS_CONFIG_KEY_e key, MI_U8 index)
{
    if (g_dtsCfgValue[key].values)
    {
        return g_dtsCfgValue[key].values[index];
    }
    return -1;
}

static MI_U32 _HAL_AUDIO_ApiSetDtsValues(DTS_CONFIG_KEY_e key, MI_U8 index, MI_U32 value)
{
    if (g_dtsCfgValue[key].values)
    {
        g_dtsCfgValue[key].values[index] = value;
        return 0;
    }
    return -1;
}

static int _HAL_AUDIO_ApiSetDtsValue(DTS_CONFIG_KEY_e key, MI_U32 value)
{
    g_dtsCfgValue[key].value = value;
    return 0;
}

static MI_BOOL     g_bAtopStatus[E_CHIP_AIO_ATOP_TOTAL];
static AudI2sCfg_t g_aI2sCfg[E_CHIP_AIO_I2S_TOTAL];
MI_U32             g_debugSwitch;
DmaPar_t           g_audDmaParam[E_CHIP_AIO_DMA_TOTAL];
static MI_S16      g_nDpgaGain[E_CHIP_DPGA_TOTAL][2];
static MI_S16      g_nAnalogGain[E_CHIP_AI_ADC_TOTAL];

int HAL_AUDIO_AtopSetAdcMux(CHIP_AI_ADC_e eAdc, CHIP_ADC_MUX_e eAdcMux);
int HAL_AUDIO_DpgaCtrl(EN_CHIP_DPGA eDpga, MI_BOOL bEnable, MI_BOOL bMute, MI_BOOL bFade);
int HAL_AUDIO_DpgaSetGain(EN_CHIP_DPGA eDpga, MI_S16 gain, MI_S8 ch);
int HAL_AUDIO_DpgaSetGainOffset(EN_CHIP_DPGA eDpga, MI_S8 gainRegValue, MI_S8 ch);

int HAL_AUDIO_SetSrcOutSampleRate(AudMchSel_e Src, u32 nSampleRate)
{
    return 0;
}

static int _HAL_AUDIO_DirectStereoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    return 0;
}

static int _HAL_AUDIO_DirectMonoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    return 0;
}

static int _HAL_AUDIO_MonoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    int aoChL, aoChR, ret = 0;

    switch (enChMode)
    {
        case E_AUD_AO_CH_MODE_DOUBLE_MONO:
            aoChL = 0;
            aoChR = 0;
            break;
        case E_AUD_AO_CH_MODE_ONLY_LEFT:
            aoChL = 0;
            aoChR = 4;
            break;
        case E_AUD_AO_CH_MODE_ONLY_RIGHT:
            aoChL = 4;
            aoChR = 0;
            break;
        default:
            goto FAIL;
    }
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xF2, 0x0007, aoChL);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xF2, 0x0038, aoChR << 3);
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            ret = _HAL_AUDIO_DirectMonoDmaSelChannel(eAioDma, enChMode);
            break;
        default:
            goto FAIL;
    }
    return ret;

FAIL:
    HAL_ERR(215, "aoDma sel eAioDma  %d, channel %d  Fail !\n", eAioDma, enChMode);
    return -1;
}

static int _HAL_AUDIO_StereoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    int aoChL, aoChR, ret = 0;

    switch (enChMode)
    {
        case E_AUD_AO_CH_MODE_STEREO:
            aoChL = 0;
            aoChR = 1;
            break;
        case E_AUD_AO_CH_MODE_DOUBLE_MONO:
            aoChL = 2;
            aoChR = 2;
            break;
        case E_AUD_AO_CH_MODE_DOUBLE_LEFT:
            aoChL = 0;
            aoChR = 0;
            break;
        case E_AUD_AO_CH_MODE_DOUBLE_RIGHT:
            aoChL = 1;
            aoChR = 1;
            break;
        case E_AUD_AO_CH_MODE_EXCHANGE:
            aoChL = 1;
            aoChR = 0;
            break;
        case E_AUD_AO_CH_MODE_ONLY_LEFT:
            aoChL = 0;
            aoChR = 4;
            break;
        case E_AUD_AO_CH_MODE_ONLY_RIGHT:
            aoChL = 4;
            aoChR = 1;
            break;
        default:
            goto FAIL;
    }
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xF2, 0x0007, aoChL);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xF2, 0x0038, aoChR << 3);
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            ret = _HAL_AUDIO_DirectStereoDmaSelChannel(eAioDma, enChMode);
            break;
        default:
            goto FAIL;
    }
    return ret;

FAIL:
    HAL_ERR(282, "aoDma sel eAioDma  %d, channel %d  Fail !\n", eAioDma, enChMode);
    return -1;
}

static MI_U8 _HAL_AUDIO_FreqToLevel(MI_U16 freq, MI_U32 nSampleRate)
{
    const MI_U16 *pHpfCutOffFreq;
    MI_U16        i;

    switch (nSampleRate)
    {
        case 8000:
            pHpfCutOffFreq = g_aHpfCutOffFreq[3];
            break;
        case 16000:
            pHpfCutOffFreq = g_aHpfCutOffFreq[2];
            break;
        case 32000:
            pHpfCutOffFreq = g_aHpfCutOffFreq[1];
            break;
        case 48000:
        default:
            pHpfCutOffFreq = g_aHpfCutOffFreq[0];
            break;
    }
    for (i = 0; i < HPF_FREQ_NUM; i++)
    {
        if (freq <= pHpfCutOffFreq[i])
        {
            return i;
        }
    }
    return HPF_FREQ_NUM - 1;
}

static MI_BOOL _HAL_AUDIO_SetHpf(AudHpfDev_e eHfpDev, MI_BOOL bEnable, MI_U8 level)
{
    MI_U16 bank, nAddr, nRegMsk, nPos;
    MI_U8  nVal;

    switch (eHfpDev)
    {
        case E_AUD_HPF_ADC1:
            bank    = E_BACH_REG_BANK1;
            nAddr   = 0x08;
            nRegMsk = 0xF000;
            nPos    = 12;
            break;
        default:
            AUD_ERR(358, "Func:%s, Line:%d eHfpDev %d Fail !\n", __func__, 358, eHfpDev);
            return FALSE;
    }
    if (bEnable)
    {
        nVal = (HPF_FREQ_NUM - 1 - level) / 2;
    }
    else
    {
        nVal = 0;
    }
    HAL_AUDIO_WriteReg(bank, nAddr, nRegMsk, nVal << nPos);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x00, 0x0C00, bEnable ? ((nVal & 1) == 0 ? 0x0800 : 0) : 0x0C00);
    return TRUE;
}

static MI_S32 _HAL_AUDIO_UpllInit(void)
{
    AudClkEnable(0, -1, TRUE, -1);
    return 0;
}

static void _HAL_AUDIO_AuReset(void)
{
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x00, 0x4000, 0x4000);
    _HAL_AUDIO_UDelay(20);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x00, 0x4000, 0);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x04, 0x8000, 0x8000);
    _HAL_AUDIO_UDelay(1);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x04, 0x8000, 0);
}

static int     _HAL_AUDIO_AtopInit(void);
static MI_BOOL _HAL_AUDIO_DacSetMute(AO_CH_e eAoCh, MI_BOOL bEnable);
static MI_BOOL _HAL_AUDIO_SdmSetMute(MI_BOOL bEnable);
static MI_BOOL _HAL_AUDIO_SrcSetMute(MI_BOOL bEnable);

static MI_S32 _HAL_AUDIO_SysInit(void)
{
    _HAL_AUDIO_AtopInit();
    _HAL_AUDIO_AuReset();
    HAL_AUDIO_WriteRegByte(0x150200, 0xFF, 0xFF);
    HAL_AUDIO_WriteRegByte(0x150201, 0xFF, 0x89);
    HAL_AUDIO_WriteRegByte(0x150202, 0xFF, 0x88);
    HAL_AUDIO_WriteRegByte(0x150203, 0xFF, 0xFF);
    HAL_AUDIO_WriteRegByte(0x150206, 0xFF, 0xB4);
    HAL_AUDIO_WriteRegByte(0x150207, 0xFF, 0x19);
    HAL_AUDIO_WriteRegByte(0x150208, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x150209, 0xFF, 0xF0);
    HAL_AUDIO_WriteRegByte(0x15020A, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x15020B, 0xFF, 0x80);
    HAL_AUDIO_WriteRegByte(0x15020C, 0xFF, 0x9A);
    HAL_AUDIO_WriteRegByte(0x15020D, 0xFF, 0xC0);
    HAL_AUDIO_WriteRegByte(0x15020E, 0xFF, 0x5A);
    HAL_AUDIO_WriteRegByte(0x15020F, 0xFF, 0x55);
    HAL_AUDIO_WriteRegByte(0x150212, 0xFF, 0x09);
    HAL_AUDIO_WriteRegByte(0x150213, 0xFF, 0x02);
    HAL_AUDIO_WriteRegByte(0x150214, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x150215, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x150216, 0xFF, 0x7D);
    HAL_AUDIO_WriteRegByte(0x150217, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x15023A, 0xFF, 0x1D);
    HAL_AUDIO_WriteRegByte(0x15023B, 0xFF, 0x02);
    HAL_AUDIO_WriteRegByte(0x15023A, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x15023B, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x15031C, 0xFF, 0x03);
    HAL_AUDIO_WriteRegByte(0x15031D, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x15032C, 0xFF, 0x03);
    HAL_AUDIO_WriteRegByte(0x15031D, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x150226, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x150227, 0xFF, 0xD4);
    HAL_AUDIO_WriteRegByte(0x150248, 0xFF, 0x07);
    HAL_AUDIO_WriteRegByte(0x150249, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x150250, 0xFF, 0x07);
    HAL_AUDIO_WriteRegByte(0x15031A, 0xFF, 0xC0);
    HAL_AUDIO_WriteRegByte(0x150280, 0x80, 0x80);
    _HAL_AUDIO_DacSetMute(E_AO_CH_DAC_A_0, FALSE);
    _HAL_AUDIO_DacSetMute(E_AO_CH_DAC_B_0, FALSE);
    _HAL_AUDIO_SdmSetMute(FALSE);
    _HAL_AUDIO_SrcSetMute(FALSE);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xB4, 0x0003, 0x0003);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xB4, 0x0040, 0x0040);
    return 0;
}

static int _HAL_AUDIO_AtopSwitch(CHIP_AIO_ATOP_e eAtop, MI_BOOL bEnable);

static int _HAL_AUDIO_AtopInit(void)
{
    s32 i;

    HAL_AUDIO_WriteRegByte(0x103400, 0xFF, 0x14);
    HAL_AUDIO_WriteRegByte(0x103401, 0xFF, 0x0A);
    HAL_AUDIO_WriteRegByte(0x103402, 0xFF, 0x30);
    HAL_AUDIO_WriteRegByte(0x103403, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x103404, 0xFF, 0x80);
    HAL_AUDIO_WriteRegByte(0x103405, 0xFF, 0x10);
    HAL_AUDIO_WriteRegByte(0x103406, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x103407, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x103408, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x103409, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x10340A, 0xFF, 0x77);
    HAL_AUDIO_WriteRegByte(0x10340B, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x10340C, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x10340D, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x10340E, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x10340F, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x103410, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x103411, 0xFF, 0x30);
    HAL_AUDIO_WriteRegByte(0x103424, 0xFF, 0x00);
    HAL_AUDIO_WriteRegByte(0x103425, 0xFF, 0x00);
    for (i = 0; i < E_CHIP_AIO_ATOP_TOTAL; i++)
    {
        _HAL_AUDIO_AtopSwitch(i, FALSE);
    }
    for (i = 0; i < E_CHIP_AI_ADC_TOTAL; i++)
    {
        HAL_AUDIO_AtopSetAdcMux(i, E_CHIP_ADC_MUX_MICIN_DIFF);
    }
    return 0;
}

static int _HAL_AUDIO_DmaFirstInit(void)
{
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x88, 0xFFFF, 0);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xAC, 0xF000, 0);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x98, 0xFFFF, 0);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xAC, 0x0F00, 0);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x80, 0x0001, 0x0001);
    _HAL_AUDIO_UDelay(5);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x80, 0x0001, 0);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x80, 0x0014, 0x0014);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xA0, 0x00F0, 0x0040);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xA0, 0x0300, 0x0100);
    return 0;
}

static int _HAL_AUDIO_DmaWrMchInit(void)
{
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x8000, 0);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x0010, 0);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x0001, 0x0001);
    return 0;
}

static int _HAL_AUDIO_DmicRegInit(void)
{
    HAL_AUDIO_WriteRegByte(0x15033A, 0xFF, 0x02);
    HAL_AUDIO_WriteRegByte(0x15033B, 0xFF, 0x40);
    HAL_AUDIO_WriteRegByte(0x15033C, 0xFF, 0x04);
    HAL_AUDIO_WriteRegByte(0x15033D, 0xFF, 0x01);
    return 0;
}

static int _HAL_AUDIO_DpgaInit(void)
{
    MI_U8 i;

    for (i = 0; i < E_CHIP_DPGA_TOTAL; i++)
    {
        HAL_AUDIO_DpgaCtrl(i, TRUE, TRUE, TRUE);
    }
    return 0;
}

static int _HAL_AUDIO_IntEnable(MI_BOOL bEnable)
{
    if (bEnable)
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x0E, 0x0002, 0x0002);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x0E, 0x0008, 0x0008);
    }
    else
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x0E, 0x0002, 0);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x0E, 0x0008, 0);
    }
    return 0;
}

static int _HAL_AUDIO_AtopAdc(CHIP_AI_ADC_e eAdc, MI_BOOL bEnable)
{
    MI_U16 nMask = 0x002D;

    HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x06, nMask, bEnable ? 0 : 0x0025);
    return 0;
}

static int _HAL_AUDIO_AtopDac(CHIP_AO_DAC_e eDac, MI_BOOL bEnable)
{
    MI_U16 nMask;

    switch (eDac)
    {
        case E_CHIP_AO_DAC_A:
            nMask = 0x0652;
            break;
        default:
            goto FAIL;
    }
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x06, nMask, bEnable ? 0 : nMask);
    return 0;

FAIL:
    HAL_ERR(689, "eDac %d Fail !\n", eDac);
    return -1;
}

static int _HAL_AUDIO_AtopEnableRef(MI_BOOL bEnable)
{
    MI_U16 nMask = 0x1800;

    HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x06, nMask, bEnable ? 0 : nMask);
    return 0;
}

static int _HAL_AUDIO_AtopEnablePreamp(CHIP_AI_ADC_e eAdc, MI_BOOL bEnable)
{
    MI_U16 nMask;

    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            nMask = 0x0180;
            break;
        default:
            goto FAIL;
    }
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x06, nMask, bEnable ? 0 : nMask);
    return 0;

FAIL:
    HAL_ERR(733, "eAdc %d Fail !\n", eAdc);
    return -1;
}

static int _HAL_AUDIO_AtopSwitch(CHIP_AIO_ATOP_e eAtop, MI_BOOL bEnable)
{
    switch (eAtop)
    {
        case E_CHIP_AIO_ATOP_ADC_AB:
            if (bEnable)
            {
                _HAL_AUDIO_AtopAdc(E_CHIP_AI_ADC_A, TRUE);
                _HAL_AUDIO_AtopEnablePreamp(E_CHIP_AI_ADC_A, TRUE);
                if (!_HAL_AUDIO_ApiGetDtsValue(E_KEEP_ADC_POWER_ON))
                {
                    _HAL_AUDIO_MSleep(50);
                }
                _HAL_AUDIO_UDelay(20);
            }
            else
            {
                if (!_HAL_AUDIO_ApiGetDtsValue(E_KEEP_ADC_POWER_ON))
                {
                    _HAL_AUDIO_AtopAdc(E_CHIP_AI_ADC_A, FALSE);
                    _HAL_AUDIO_AtopEnablePreamp(E_CHIP_AI_ADC_A, FALSE);
                }
            }
            break;
        case E_CHIP_AIO_ATOP_DAC_AB:
            if (bEnable)
            {
                _HAL_AUDIO_AtopDac(E_CHIP_AO_DAC_A, TRUE);
                if (!_HAL_AUDIO_ApiGetDtsValue(E_KEEP_DAC_POWER_ON))
                {
                    _HAL_AUDIO_MSleep(50);
                }
                _HAL_AUDIO_MSleep(10);
                HAL_AUDIO_ApiAoAmpEnable(TRUE, 0);
                HAL_AUDIO_ApiAoAmpEnable(TRUE, 1);
            }
            else
            {
                if (!_HAL_AUDIO_ApiGetDtsValue(E_KEEP_DAC_POWER_ON))
                {
                    HAL_AUDIO_ApiAoAmpEnable(FALSE, 0);
                    HAL_AUDIO_ApiAoAmpEnable(FALSE, 1);
                    _HAL_AUDIO_MSleep(10);
                    _HAL_AUDIO_AtopDac(E_CHIP_AO_DAC_A, FALSE);
                }
            }
            break;
        default:
            HAL_ERR(791, "eAtop %d Fail !\n", eAtop);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaReInit(CHIP_AIO_DMA_e eAioDma)
{
    MI_U16 nRetry = 0;
    MI_U8  nStatusAddr;
    MI_U16 nStatusMask;
    MI_U8  nClrAddr;
    MI_U16 nClrMask;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x82, 0x2000, 0);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x82, 0x4000, 0x4000);
            _HAL_AUDIO_UDelay(10);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x82, 0x4000, 0);
            nStatusAddr = 0xB6;
            nStatusMask = 0x0004;
            nClrAddr    = 0xB4;
            nClrMask    = 0x0010;
            break;
        case E_CHIP_AIO_DMA_AI_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x92, 0x2000, 0);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x92, 0x4000, 0x4000);
            _HAL_AUDIO_UDelay(10);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x92, 0x4000, 0);
            nStatusAddr = 0xB6;
            nStatusMask = 0x0008;
            nClrAddr    = 0xB4;
            nClrMask    = 0x0020;
            break;
        default:
            HAL_ERR(849, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    while ((HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, nStatusAddr) & nStatusMask) == 0 && ++nRetry != 5)
    {
        AUD_ERR(861, "the status error, nRetry = %d\n", nRetry);
        _HAL_AUDIO_MSleep(1);
    }
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, nClrAddr, nClrMask, nClrMask);
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaRdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bUnderrun, MI_BOOL bEmpty)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x80;
            nConfigValue = HAL_AUDIO_ReadReg(eBank, nAddr);
            if (bUnderrun)
            {
                nConfigValue |= 0x2000;
            }
            else
            {
                nConfigValue &= ~0x2000;
            }
            if (bEmpty)
            {
                nConfigValue |= 0x0400;
            }
            else
            {
                nConfigValue &= ~0x0400;
            }
            HAL_AUDIO_WriteReg(eBank, nAddr, 0x2400, nConfigValue);
            break;
        case E_CHIP_AIO_DMA_AO_B:
        case E_CHIP_AIO_DMA_AO_C:
        case E_CHIP_AIO_DMA_AO_D:
        case E_CHIP_AIO_DMA_AO_E:
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
        case E_CHIP_AIO_DMA_AO_DIRECT_B:
            return 0;
        default:
            HAL_ERR(898, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaWrIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bOverrun, MI_BOOL bFull)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x80;
            nConfigValue = HAL_AUDIO_ReadReg(eBank, nAddr);
            if (bOverrun)
            {
                nConfigValue |= 0x4000;
            }
            else
            {
                nConfigValue &= ~0x4000;
            }
            if (bFull)
            {
                nConfigValue |= 0x0800;
            }
            else
            {
                nConfigValue &= ~0x0800;
            }
            HAL_AUDIO_WriteReg(eBank, nAddr, 0x4800, nConfigValue);
            break;
        case E_CHIP_AIO_DMA_AI_B:
        case E_CHIP_AIO_DMA_AI_C:
        case E_CHIP_AIO_DMA_AI_D:
        case E_CHIP_AIO_DMA_AI_E:
        case E_CHIP_AIO_DMA_AI_DIRECT_A:
        case E_CHIP_AIO_DMA_AI_DIRECT_B:
            return 0;
        default:
            HAL_ERR(957, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaGetRdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bUnderrun, MI_BOOL *bEmpty)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x80;
            nConfigValue = HAL_AUDIO_ReadReg(eBank, nAddr);
            break;
        default:
            HAL_ERR(1010, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    if (nConfigValue & 0x0400)
    {
        *bEmpty = TRUE;
    }
    else
    {
        *bEmpty = FALSE;
    }
    if (!(nConfigValue & 0x2000))
    {
        *bUnderrun = FALSE;
    }
    else
    {
        *bUnderrun = TRUE;
    }
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaGetWrInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bOverrun, MI_BOOL *bFull)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x80;
            nConfigValue = HAL_AUDIO_ReadReg(eBank, nAddr);
            break;
        default:
            HAL_ERR(1055, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    if (nConfigValue & 0x0800)
    {
        *bFull = TRUE;
    }
    else
    {
        *bFull = FALSE;
    }
    if (!(nConfigValue & 0x4000))
    {
        *bOverrun = FALSE;
    }
    else
    {
        *bOverrun = TRUE;
    }
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaRdGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbUnderrun, MI_BOOL *pbEmtpy, MI_BOOL *pbLocalEmpty)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x90;
            nConfigValue = HAL_AUDIO_ReadReg(eBank, nAddr);
            break;
        default:
            HAL_ERR(1101, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    *pbUnderrun = (nConfigValue & 0x0004) ? TRUE : FALSE;
    *pbEmtpy = (nConfigValue & 0x0010) ? TRUE : FALSE;
    *pbLocalEmpty = (nConfigValue & 0x0080) ? TRUE : FALSE;
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaWrGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbOverrun, MI_BOOL *pbFull, MI_BOOL *pbLocalFull)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x90;
            nConfigValue = HAL_AUDIO_ReadReg(eBank, nAddr);
            break;
        default:
            HAL_ERR(1131, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    *pbOverrun = (nConfigValue & 0x0002) ? TRUE : FALSE;
    *pbFull = (nConfigValue & 0x0020) ? TRUE : FALSE;
    *pbLocalFull = (nConfigValue & 0x0040) ? TRUE : FALSE;
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaRdThdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL Enable)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xA4;
            nMask = 0x0100;
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            return 0;
        default:
            HAL_ERR(1164, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    if (Enable)
    {
        HAL_AUDIO_WriteReg(eBank, nAddr, nMask, nMask);
    }
    else
    {
        HAL_AUDIO_WriteReg(eBank, nAddr, nMask, 0);
    }
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaWrThdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL Enable)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xA4;
            nMask = 0x0200;
            break;
        case E_CHIP_AIO_DMA_AI_DIRECT_A:
            return 0;
        default:
            HAL_ERR(1201, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    if (Enable)
    {
        HAL_AUDIO_WriteReg(eBank, nAddr, nMask, nMask);
    }
    else
    {
        HAL_AUDIO_WriteReg(eBank, nAddr, nMask, 0);
    }
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaRdThdValue(CHIP_AIO_DMA_e eAioDma, MI_U16 PeriodSize)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;
    MI_U8         nPos;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xAE;
            nMask = 0xFFFF;
            nPos  = 0;
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            return 0;
        default:
            HAL_ERR(1240, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    HAL_AUDIO_WriteReg(eBank, nAddr, nMask, PeriodSize << nPos);
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaWrThdValue(CHIP_AIO_DMA_e eAioDma, MI_U16 PeriodSize)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;
    MI_U8         nPos;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xB0;
            nMask = 0xFFFF;
            nPos  = 0;
            break;
        case E_CHIP_AIO_DMA_AI_DIRECT_A:
            return 0;
        default:
            HAL_ERR(1273, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    HAL_AUDIO_WriteReg(eBank, nAddr, nMask, (PeriodSize + 1) << nPos);
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaRdGetThdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bEnable)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xA4;
            nMask = 0x0100;
            break;
        default:
            HAL_ERR(1304, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    nConfigValue = HAL_AUDIO_ReadReg(eBank, nAddr);
    if (!(nConfigValue & nMask))
    {
        *bEnable = FALSE;
    }
    else
    {
        *bEnable = TRUE;
    }
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaWrGetThdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bEnable)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xA4;
            nMask = 0x0200;
            break;
        default:
            HAL_ERR(1342, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    nConfigValue = HAL_AUDIO_ReadReg(eBank, nAddr);
    if (!(nConfigValue & nMask))
    {
        *bEnable = FALSE;
    }
    else
    {
        *bEnable = TRUE;
    }
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaRdGetThdFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bflag)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xF6;
            nMask = 0x0010;
            break;
        default:
            HAL_ERR(1380, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    nConfigValue = HAL_AUDIO_ReadReg(eBank, nAddr);
    *bflag       = (nConfigValue & nMask) ? TRUE : FALSE;
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaWrGetThdFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bflag)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xF6;
            nMask = 0x0020;
            break;
        default:
            HAL_ERR(1410, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    nConfigValue = HAL_AUDIO_ReadReg(eBank, nAddr);
    *bflag       = (nConfigValue & nMask) ? TRUE : FALSE;
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaRdThdIntClr(CHIP_AIO_DMA_e eAioDma)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xB2;
            nMask = 0x0010;
            break;
        default:
            HAL_ERR(1439, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    HAL_AUDIO_WriteReg(eBank, nAddr, nMask, nMask);
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_DmaWrThdIntClr(CHIP_AIO_DMA_e eAioDma)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xB2;
            nMask = 0x0020;
            break;
        default:
            HAL_ERR(1467, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    HAL_AUDIO_WriteReg(eBank, nAddr, nMask, nMask);
    return 0;

FAIL:
    return -1;
}

static MI_U32 _HAL_AUDIO_DmaGetRawMiuUnitLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    MI_U16 nConfigValueHi;
    MI_U16 nConfigValueLo;
    MI_U32 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x92, 0x1000, 0x1000);
            _HAL_AUDIO_UDelay(1);
            nConfigValueHi = HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0x9E);
            nConfigValueLo = (HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0xA2) >> 8) & 0x000F;
            nConfigValue   = (nConfigValueHi << 4) | nConfigValueLo;
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x92, 0x1000, 0);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x82, 0x1000, 0x1000);
            _HAL_AUDIO_UDelay(1);
            nConfigValueHi = HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0x8E);
            nConfigValueLo = HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0xA2) >> 12;
            nConfigValue   = (nConfigValueHi << 4) | nConfigValueLo;
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x82, 0x1000, 0);
            break;
        default:
            HAL_ERR(1518, "eAioDma %d Fail !\n", eAioDma);
            return 0;
    }
    return nConfigValue;
}

static int _HAL_AUDIO_DmaGetMchSelConfigValue(AudMchChBind_e eMchBind, AudMchSel_e eMchSel, MI_U16 *nChSel)
{
    switch (eMchSel)
    {
        case E_AUD_MCH_SEL_DMIC01:
        case E_AUD_MCH_SEL_AMIC01:
            if (eMchBind != E_AUD_MCH_CH_BIND_01 && eMchBind != E_AUD_MCH_CH_BIND_23)
            {
                goto FAIL;
            }
            *nChSel = 1;
            break;
        case E_AUD_MCH_SEL_I2S_A_RX01:
            if (eMchBind == E_AUD_MCH_CH_BIND_01 || eMchBind == E_AUD_MCH_CH_BIND_23)
            {
                *nChSel = 2;
            }
            else
            {
                *nChSel = 1;
            }
            break;
        case E_AUD_MCH_SEL_SRC01:
            if (eMchBind != E_AUD_MCH_CH_BIND_01 && eMchBind != E_AUD_MCH_CH_BIND_23)
            {
                goto FAIL;
            }
            *nChSel = 3;
            break;
        case E_AUD_MCH_SEL_NULL:
            *nChSel = 0;
            break;
        default:
            AUD_ERR(1584, "Function - %s # %d - eMchSel = %d, error !] \n", __func__, 1584, eMchSel);
            break;
    }
    return 0;

FAIL:
    AUD_ERR(1590, "Function - %s # %d - eMchChBind = %d, eMchSel = %d, error !] \n", __func__, 1590, eMchBind, eMchSel);
    return -1;
}

static int _HAL_AUDIO_DpgaCalGain(MI_S16 s16Gain, MI_U16 *pU16GainIdx)
{
    if (s16Gain > DPGA_GAIN_MAX)
    {
        s16Gain = DPGA_GAIN_MAX;
    }
    if (s16Gain <= DPGA_GAIN_MIN)
    {
        *pU16GainIdx = -DPGA_GAIN_MIN;
    }
    else
    {
        *pU16GainIdx = -s16Gain;
    }
    return 0;
}

int HAL_AUDIO_SetMux(AudMux_e eMux, MI_U8 nChoice);

static int _HAL_AUDIO_SetAiPathCoreDmaA(MI_U8 nDmaCh, AI_CH_e eAiCh)
{
    int ret;
    int line = 0;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
        case E_AI_CH_ADC_C_0:
        case E_AI_CH_ADC_D_0:
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_DMAWR1_MCH, 1);
            if (ret != 0)
            {
                line = 1633;
                goto FAIL;
            }
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_AMIC_AND_DMIC, 0);
            if (ret != 0)
            {
                line = 1640;
                goto FAIL;
            }
            break;
        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
        case E_AI_CH_I2S_RX_A_0:
        case E_AI_CH_I2S_RX_A_1:
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_DMAWR1_MCH, 1);
            if (ret != 0)
            {
                line = 1653;
                goto FAIL;
            }
            break;
        case E_AI_CH_DMIC_A_0:
        case E_AI_CH_DMIC_A_1:
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_DMAWR1_MCH, 1);
            if (ret != 0)
            {
                line = 1664;
                goto FAIL;
            }
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_AMIC_AND_DMIC, 1);
            if (ret != 0)
            {
                line = 1670;
                goto FAIL;
            }
            break;
        default:
            line = 1676;
            goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(1686, "Func:%s, Line:%d eAiCh %d Fail !\n", __FUNCTION__, line, eAiCh);
    return -1;
}

static void _HAL_AUDIO_SetSrcSampleRate(AudAoClkRef_e eAoClkRef, AudRate_e nSampleRate)
{
    switch (nSampleRate)
    {
        case E_AUD_RATE_8K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0000);
            break;
        case E_AUD_RATE_11K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0010);
            break;
        case E_AUD_RATE_12K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0020);
            break;
        case E_AUD_RATE_16K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0030);
            break;
        case E_AUD_RATE_22K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0040);
            break;
        case E_AUD_RATE_24K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0050);
            break;
        case E_AUD_RATE_32K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0060);
            break;
        case E_AUD_RATE_44K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0070);
            break;
        case E_AUD_RATE_48K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0080);
            break;
        default:
            HAL_ERR(1752, "eRate %d Fail !\n", nSampleRate);
            break;
    }
}

static int _HAL_AUDIO_SetAoPathCoreDmaA(MI_U8 nDmaCh, AO_CH_e eAoCh)
{
    int ret;
    int line = 0;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_MMC1, 1);
            if (ret != 0)
            {
                line = 1772;
                goto FAIL;
            }
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_SDM_MIXER_R, 1);
            if (ret != 0)
            {
                line = 1779;
                goto FAIL;
            }
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_SDM_MIXER_L, 1);
            if (ret != 0)
            {
                line = 1786;
                goto FAIL;
            }
            break;
        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_MMC1, 1);
            if (ret != 0)
            {
                line = 1797;
                goto FAIL;
            }
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_I2S_TX, 0);
            if (ret != 0)
            {
                line = 1804;
                goto FAIL;
            }
            break;
        default:
            line = 1810;
            goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(1820, "Func:%s, Line:%d eAoCh %d Fail !\n", __FUNCTION__, line, eAoCh);
    return -1;
}

static int _HAL_AUDIO_Fls(unsigned int x)
{
    int position = 0;

    while (x)
    {
        x >>= 1;
        position++;
    }
    return position;
}

static int _HAL_AUDIO_DmaWrConfigMchCore(EN_CHIP_AI_MCH eMchSet, MI_U16 nChNum, AudMchClkRef_e eMchClkRef, AudMchSel_e *mchSel)
{
    MI_U16 nChNumSetting, nClkRefSetting;
    MI_U16 nChSel01 = 0, nChSel23 = 0, nChSel45 = 0, nChSel67 = 0;
    int    ret = 0;

    if (nChNum == 1)
    {
        nChNumSetting = 0;
    }
    else if (nChNum == 2)
    {
        nChNumSetting = 1;
    }
    else if (nChNum == 4)
    {
        nChNumSetting = 2;
    }
    else if (nChNum == 8)
    {
        nChNumSetting = 3;
    }
    else
    {
        HAL_ERR(1868, "nChNum %d Fail !\n", nChNum);
        goto FAIL;
    }
    switch (eMchClkRef)
    {
        case E_AUD_MCH_CLK_REF_DMIC:
        case E_AUD_MCH_CLK_REF_ADC:
        case E_AUD_MCH_CLK_REF_I2S_TDM_RX:
            nClkRefSetting = 1;
            break;
        case E_AUD_MCH_CLK_REF_SRC:
            nClkRefSetting = 3;
            break;
        default:
            HAL_ERR(1884, "eMchClkRef %d Fail !\n", eMchClkRef);
            goto FAIL;
    }
    if (mchSel[E_AUD_MCH_CH_BIND_45] != E_AUD_MCH_SEL_I2S_A_RX01 && mchSel[E_AUD_MCH_CH_BIND_45] != E_AUD_MCH_SEL_NULL)
    {
        HAL_ERR(1896, "eMch45 only support i2sA_RX01, mchSel[%d] is no support\n", mchSel[E_AUD_MCH_CH_BIND_45]);
    }
    if (mchSel[E_AUD_MCH_CH_BIND_67] != E_AUD_MCH_SEL_I2S_A_RX01 && mchSel[E_AUD_MCH_CH_BIND_67] != E_AUD_MCH_SEL_NULL)
    {
        HAL_ERR(1902, "eMch67 only support i2sA_RX01, mchSel[%d] is no support\n", mchSel[E_AUD_MCH_CH_BIND_67]);
    }
    ret |= _HAL_AUDIO_DmaGetMchSelConfigValue(E_AUD_MCH_CH_BIND_01, mchSel[E_AUD_MCH_CH_BIND_01], &nChSel01);
    ret |= _HAL_AUDIO_DmaGetMchSelConfigValue(E_AUD_MCH_CH_BIND_23, mchSel[E_AUD_MCH_CH_BIND_23], &nChSel23);
    ret |= _HAL_AUDIO_DmaGetMchSelConfigValue(E_AUD_MCH_CH_BIND_45, mchSel[E_AUD_MCH_CH_BIND_45], &nChSel45);
    ret |= _HAL_AUDIO_DmaGetMchSelConfigValue(E_AUD_MCH_CH_BIND_67, mchSel[E_AUD_MCH_CH_BIND_67], &nChSel67);
    if (ret != 0)
    {
        HAL_ERR(1916, "GetMchSelConfigValue() Fail !\n");
        goto FAIL;
    }
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x1000, nChSel67 << 12);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x1000, nChSel45 << 12);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x0C00, nChSel23 << 10);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x0300, nChSel01 << 8);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x00C0, nClkRefSetting << 6);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x000C, nChNumSetting << 2);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x0002, 0x0002);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x0001, 0x0001);
    return 0;

FAIL:
    return -1;
}

static void _HAL_AUDIO_KeepDpgaGainCompatible(AudRate_e eRate)
{
    if (eRate == E_AUD_RATE_48K)
    {
        HAL_AUDIO_DpgaSetGainOffset(E_CHIP_DPGA_E, 0, 0);
        HAL_AUDIO_DpgaSetGainOffset(E_CHIP_DPGA_E, 0, 1);
    }
    else
    {
        HAL_AUDIO_DpgaSetGainOffset(E_CHIP_DPGA_E, -3, 0);
        HAL_AUDIO_DpgaSetGainOffset(E_CHIP_DPGA_E, -3, 1);
    }
    HAL_AUDIO_DpgaSetGainOffset(E_CHIP_DPGA_C, 0, 0);
    HAL_AUDIO_DpgaSetGainOffset(E_CHIP_DPGA_C, 0, 1);
}

static MI_BOOL _HAL_AUDIO_DacSetMute(AO_CH_e eAoCh, MI_BOOL bEnable)
{
    MI_U16 pos, msk;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
            pos = 14;
            msk = 0xC000;
            break;
        case E_AO_CH_DAC_B_0:
            pos = 12;
            msk = 0x3000;
            break;
        default:
            AUD_ERR(2002, "Func:%s, Line:%d eAoCh %d not support\n", __func__, 2002, eAoCh);
            return -1;
    }
    if (bEnable)
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, msk, 0);
    }
    else
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, msk, 1 << pos);
    }
    return 0;
}

static MI_BOOL _HAL_AUDIO_SdmSetMute(MI_BOOL bEnable)
{
    if (bEnable)
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x0C00, 0);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x0300, 0);
    }
    else
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x0C00, 0x0400);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x0300, 0x0100);
    }
    return 0;
}

static MI_BOOL _HAL_AUDIO_SrcSetMute(MI_BOOL bEnable)
{
    if (bEnable)
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x00C0, 0);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x0030, 0);
    }
    else
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x00C0, 0x0040);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x0030, 0x0010);
    }
    return 0;
}

static void _HAL_AUDIO_HwBitMaskEnable(void)
{
    MI_U16 nConfigValue;

    nConfigValue = HAL_AUDIO_ReadReg2Byte(0x10012E);
    if (!(nConfigValue & 0x0001))
    {
        HAL_AUDIO_WriteReg2Byte(0x10012E, 0xFFFF, nConfigValue | 0x0001);
    }
}

static int _HAL_AUDIO_ClkEnable(MI_S8 clk_index, MI_S8 parent_clk_index, MI_BOOL bEn, MI_S64 nFreq)
{
    return AudClkEnable(clk_index, parent_clk_index, bEn, nFreq);
}

static int _HAL_AUDIO_FsTuningEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEnable)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xA4, 0x2000, bEnable ? 0x2000 : 0);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xA4, 0x4000, bEnable ? 0x4000 : 0);
            break;
        default:
            goto FAIL;
    }
    return 0;

FAIL:
    HAL_ERR(2156, "eAioDma %d bEnable %d Fail !\n", eAioDma, bEnable);
    return -1;
}

static int _HAL_AUDIO_SetFsTuningPowerThr(CHIP_AIO_DMA_e eAioDma, MI_U8 nPowerThr)
{
    if (nPowerThr > FS_TUNING_THR_MAX)
    {
        nPowerThr = FS_TUNING_THR_MAX;
    }
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xFC, 0xF800, nPowerThr << 11);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xF8, 0xF800, nPowerThr << 11);
            break;
        default:
            HAL_ERR(2180, "eAioDma %d nPowerThr %d Fail !\n", eAioDma, nPowerThr);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

static int _HAL_AUDIO_SetFsTuningFreq(CHIP_AIO_DMA_e eAioDma, MI_U32 nOriginalRate, MI_U32 nTargetRate)
{
    MI_BOOL insert;
    MI_S32  freq = 0;
    MI_U32  rateDiff;

    insert   = (nTargetRate > nOriginalRate) ? TRUE : FALSE;
    rateDiff = insert ? (nTargetRate - nOriginalRate) : (nOriginalRate - nTargetRate);
    if (rateDiff != 0)
    {
        freq = nOriginalRate / rateDiff;
    }
    AUD_DBG(2207, "Func:%s, Line:%d eAioDma %d nOriginalRate %d nTargetRate %d , freq %d , high %d , low %d , mode %d\n", __FUNCTION__, 2207,
            eAioDma, nOriginalRate, nTargetRate, freq, (freq & 0xFFFFFF) >> 9, freq & 0x1FF, insert);
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xFA, 0x8000, insert ? 0x8000 : 0);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xFA, 0x7FFF, (freq & 0xFFFFFF) >> 9);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xFC, 0x01FF, freq & 0x1FF);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xF4, 0x8000, insert ? 0x8000 : 0);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xF4, 0x7FFF, (freq & 0xFFFFFF) >> 9);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xF8, 0x01FF, freq & 0x1FF);
            break;
        default:
            HAL_ERR(2245, "eAioDma %d nOriginalRate %d nTargetRate %d Fail !\n", eAioDma, nOriginalRate, nTargetRate);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_MainInit(void)
{
    _HAL_AUDIO_UpllInit();
    _HAL_AUDIO_SysInit();
    _HAL_AUDIO_DmicRegInit();
    _HAL_AUDIO_DmaFirstInit();
    _HAL_AUDIO_DmaWrMchInit();
    _HAL_AUDIO_DpgaInit();
    _HAL_AUDIO_IntEnable(TRUE);
    _HAL_AUDIO_HwBitMaskEnable();
    return 0;
}

int HAL_AUDIO_MainDeInit(void)
{
    int i;

    _HAL_AUDIO_IntEnable(FALSE);
    _HAL_AUDIO_ClkEnable(0, -1, FALSE, -1);
    for (i = 0; i < E_CHIP_AIO_ATOP_TOTAL; i++)
    {
        g_bAtopStatus[i] = FALSE;
    }
    return 0;
}

int HAL_AUDIO_SetAiPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh)
{
    int ret;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            ret = _HAL_AUDIO_SetAiPathCoreDmaA(nDmaCh, eAiCh);
            break;
        default:
            HAL_ERR(2297, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    if (ret != 0)
    {
        HAL_ERR(2304, "eAioDma %d Fail !\n", eAioDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_SetAoPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL nUseSrc)
{
    int ret;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            ret = _HAL_AUDIO_SetAoPathCoreDmaA(nDmaCh, eAoCh);
            break;
        default:
            HAL_ERR(2327, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    if (ret != 0)
    {
        HAL_ERR(2334, "eAioDma %d Fail !\n", eAioDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AoDetach(CHIP_AIO_DMA_e eAioDma, AO_CH_e aoch)
{
    return 0;
}

int HAL_AUDIO_SetDirectPath(AI_CH_e eAiCh, AO_CH_e eAoCh)
{
    int ret;
    int line = 0;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_DMAWR1, 1);
            if (ret != 0)
            {
                line = 2362;
                goto FAIL;
            }
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_AMIC_AND_DMIC, 0);
            if (ret != 0)
            {
                line = 2368;
                goto FAIL;
            }
            switch (eAoCh)
            {
                case E_AO_CH_DAC_A_0:
                case E_AO_CH_DAC_B_0:
                    ret = HAL_AUDIO_SetMux(E_AUD_MUX_MMC1, 0);
                    if (ret != 0)
                    {
                        line = 2378;
                        goto FAIL;
                    }
                    ret = HAL_AUDIO_SetMux(E_AUD_MUX_SDM_MIXER_L, 1);
                    if (ret != 0)
                    {
                        line = 2384;
                        goto FAIL;
                    }
                    ret = HAL_AUDIO_SetMux(E_AUD_MUX_SDM_MIXER_R, 1);
                    if (ret != 0)
                    {
                        line = 2390;
                        goto FAIL;
                    }
                    break;
                case E_AO_CH_I2S_TX_A_0:
                case E_AO_CH_I2S_TX_A_1:
                    ret = HAL_AUDIO_SetMux(E_AUD_MUX_I2S_TX, 1);
                    if (ret != 0)
                    {
                        line = 2400;
                        goto FAIL;
                    }
                    break;
                default:
                    line = 2406;
                    goto FAIL;
            }
            break;
        case E_AI_CH_DMIC_A_0:
        case E_AI_CH_DMIC_A_1:
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_DMAWR1, 1);
            if (ret != 0)
            {
                line = 2417;
                goto FAIL;
            }
            ret = HAL_AUDIO_SetMux(E_AUD_MUX_AMIC_AND_DMIC, 1);
            if (ret != 0)
            {
                line = 2423;
                goto FAIL;
            }
            switch (eAoCh)
            {
                case E_AO_CH_DAC_A_0:
                case E_AO_CH_DAC_B_0:
                    ret = HAL_AUDIO_SetMux(E_AUD_MUX_MMC1, 0);
                    if (ret != 0)
                    {
                        line = 2433;
                        goto FAIL;
                    }
                    ret = HAL_AUDIO_SetMux(E_AUD_MUX_SDM_MIXER_L, 1);
                    if (ret != 0)
                    {
                        line = 2439;
                        goto FAIL;
                    }
                    ret = HAL_AUDIO_SetMux(E_AUD_MUX_SDM_MIXER_R, 1);
                    if (ret != 0)
                    {
                        line = 2445;
                        goto FAIL;
                    }
                    break;
                case E_AO_CH_I2S_TX_A_0:
                case E_AO_CH_I2S_TX_A_1:
                    ret = HAL_AUDIO_SetMux(E_AUD_MUX_I2S_TX, 1);
                    if (ret != 0)
                    {
                        line = 2455;
                        goto FAIL;
                    }
                    break;
                default:
                    line = 2460;
                    goto FAIL;
            }
            break;
        default:
            line = 2466;
            goto FAIL;
    }
    return 0;

FAIL:
    AUD_ERR(2482, "Func:%s, Line:%d eAiCh %d eAoCh %d Fail !\n", __FUNCTION__, line, eAiCh, eAoCh);
    return -1;
}

int HAL_AUDIO_SetMux(AudMux_e eMux, MI_U8 nChoice)
{
    switch (eMux)
    {
        case E_AUD_MUX_MMC1:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x06, 0x0020, nChoice ? 0x0020 : 0);
            break;
        case E_AUD_MUX_DMAWR1:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x1C, 0x0002, nChoice ? 0x0002 : 0);
            break;
        case E_AUD_MUX_SDM_MIXER_R:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x0300, nChoice << 8);
            break;
        case E_AUD_MUX_SDM_MIXER_L:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x0C00, nChoice << 10);
            break;
        case E_AUD_MUX_DMAWR1_MCH:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x96, 0x0002, nChoice ? 0x0002 : 0);
            break;
        case E_AUD_MUX_I2S_TX:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x2C, 0x000C, nChoice << 2);
            break;
        case E_AUD_MUX_AMIC_AND_DMIC:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3C, 0x8000, nChoice ? 0x8000 : 0);
            break;
        case E_AUD_MUX_MMC2:
        case E_AUD_MUX_DMAWR2_MCH:
        case E_AUD_MUX_I2STDM_RX:
        case E_AUD_MUX_I2S_CFG_00:
        case E_AUD_MUX_SDM_DINL:
        case E_AUD_MUX_SDM_DINR:
        case E_AUD_MUX_AO_HDMI:
            break;
        default:
            HAL_ERR(2548, "eMux %d Fail !\n", eMux);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_SrcSetRate(AI_CH_e eAiCh, AudRate_e eRate)
{
    switch (eAiCh)
    {
        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0xC000, 0);
                    break;
                case E_AUD_RATE_16K:
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0xC000, 0x4000);
                    break;
                case E_AUD_RATE_32K:
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0xC000, 0x8000);
                    break;
                case E_AUD_RATE_48K:
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0xC000, 0xC000);
                    break;
                default:
                    HAL_ERR(2594, "eAiCh %d eRate %d Fail !\n", eAiCh, eRate);
                    goto FAIL;
            }
            break;
        default:
            HAL_ERR(2602, "eAiCh %d Fail !\n", eAiCh);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

void HAL_AUDIO_DirectDmaRateSet(int nSampleRate)
{
    switch (nSampleRate)
    {
        case E_MHAL_AUDIO_RATE_8K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0000);
            break;
        case E_MHAL_AUDIO_RATE_11K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0010);
            break;
        case E_MHAL_AUDIO_RATE_12K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0020);
            break;
        case E_MHAL_AUDIO_RATE_16K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0030);
            break;
        case E_MHAL_AUDIO_RATE_22K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0040);
            break;
        case E_MHAL_AUDIO_RATE_24K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0050);
            break;
        case E_MHAL_AUDIO_RATE_32K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0060);
            break;
        case E_MHAL_AUDIO_RATE_44K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0070);
            break;
        case E_MHAL_AUDIO_RATE_48K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0080);
            break;
        default:
            HAL_ERR(2673, "direct DMA eRate %d Fail !\n", nSampleRate);
            break;
    }
}

void HAL_AUDIO_SrcMixStatusUpdate(void)
{
}

int HAL_AUDIO_AtopOpen(CHIP_AIO_ATOP_e eAtop)
{
    int     ret;
    int     i;
    MI_BOOL bIsAllAtopOff = TRUE;

    if (g_bAtopStatus[eAtop] == FALSE)
    {
        for (i = 0; i < E_CHIP_AIO_ATOP_TOTAL; i++)
        {
            if (g_bAtopStatus[i] == TRUE)
            {
                bIsAllAtopOff = FALSE;
                break;
            }
        }
        if (bIsAllAtopOff == TRUE)
        {
            _HAL_AUDIO_AtopEnableRef(TRUE);
        }
        ret = _HAL_AUDIO_AtopSwitch(eAtop, TRUE);
        if (ret != 0)
        {
            HAL_ERR(2710, "AtopSwitch Fail !\n");
            goto FAIL;
        }
        g_bAtopStatus[eAtop] = TRUE;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AtopClose(CHIP_AIO_ATOP_e eAtop)
{
    int     ret;
    int     i;
    MI_BOOL bIsAllAtopOff = TRUE;

    if (g_bAtopStatus[eAtop] == TRUE)
    {
        g_bAtopStatus[eAtop] = FALSE;
        for (i = 0; i < E_CHIP_AIO_ATOP_TOTAL; i++)
        {
            if (g_bAtopStatus[i] == TRUE)
            {
                bIsAllAtopOff = FALSE;
                break;
            }
        }
        ret = _HAL_AUDIO_AtopSwitch(eAtop, FALSE);
        if (ret != 0)
        {
            HAL_ERR(2746, "AtopSwitch Fail !\n");
            goto FAIL;
        }
        if (bIsAllAtopOff == TRUE)
        {
            if (!_HAL_AUDIO_ApiGetDtsValue(E_KEEP_ADC_POWER_ON) && !_HAL_AUDIO_ApiGetDtsValue(E_KEEP_DAC_POWER_ON))
            {
                _HAL_AUDIO_AtopEnableRef(FALSE);
            }
        }
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AtopMicAmpGain(CHIP_AI_ADC_e eAdc, MI_U16 nSel)
{
    MI_U16 nRegMsk, nPos, nPosExt, nGain;
    MI_U8  nOffset;

    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            nRegMsk = 0x100C;
            nPos    = 2;
            nPosExt = 12;
            break;
        case E_CHIP_AI_ADC_B:
            nRegMsk = 0x2030;
            nPos    = 4;
            nPosExt = 13;
            break;
        default:
            HAL_ERR(2796, "eAdc %d Fail !\n", eAdc);
            goto FAIL;
    }
    if (nSel > 5)
    {
        HAL_ERR(2803, "eAdc %d nSel %d Fail !\n", eAdc, nSel);
        goto FAIL;
    }
    if (nSel < 2)
    {
        nOffset = 1;
        nGain   = nSel;
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x10, nRegMsk, (nGain << nPos) | (nOffset << nPosExt));
    }
    else
    {
        nGain = nSel - 2;
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x10, nRegMsk, nGain << nPos);
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AtopSetAdcGain(CHIP_AI_ADC_e eAdc, MI_U16 nSel)
{
    MI_U16 nConfigValue, nRegMsk, nPos, nGain;

    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            nConfigValue = 0x0001;
            nRegMsk      = 0x0007;
            nPos         = 0;
            break;
        case E_CHIP_AI_ADC_B:
            nConfigValue = 0x0002;
            nRegMsk      = 0x0070;
            nPos         = 4;
            break;
        default:
            HAL_ERR(2847, "eAdc %d Fail !\n", eAdc);
            goto FAIL;
    }
    if (nSel > 9)
    {
        HAL_ERR(2854, "eAdc %d nSel %d Fail !\n", eAdc, nSel);
        goto FAIL;
    }
    nGain = nSel;
    if (nSel > 7)
    {
        nGain = nSel - 2;
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x10, nConfigValue, nConfigValue);
    }
    else
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x10, nConfigValue, 0);
        if (nSel == 2)
        {
            nGain = 0;
        }
        else if (nSel < 2)
        {
            nGain = nSel + 1;
        }
    }
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x0C, nRegMsk, nGain << nPos);
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AtopSetAdcMux(CHIP_AI_ADC_e eAdc, CHIP_ADC_MUX_e eAdcMux)
{
    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            if (eAdcMux == E_CHIP_ADC_MUX_LINEIN)
            {
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x0A, 0x000F, 0);
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x00, 0x1000, 0);
            }
            else if (eAdcMux == E_CHIP_ADC_MUX_MICIN_DIFF)
            {
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x0A, 0x000F, 0x0007);
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x00, 0x1000, 0);
            }
            else if (eAdcMux == E_CHIP_ADC_MUX_MICIN_SINGLE)
            {
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x0A, 0x000F, 0x0007);
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x00, 0x1000, 0x1000);
            }
            break;
        case E_CHIP_AI_ADC_B:
            if (eAdcMux == E_CHIP_ADC_MUX_LINEIN)
            {
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x0A, 0x00F0, 0);
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x00, 0x2000, 0);
            }
            else if (eAdcMux == E_CHIP_ADC_MUX_MICIN_DIFF)
            {
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x0A, 0x00F0, 0x0070);
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x00, 0x2000, 0);
            }
            else if (eAdcMux == E_CHIP_ADC_MUX_MICIN_SINGLE)
            {
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x0A, 0x00F0, 0x0070);
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK5, 0x00, 0x2000, 0x2000);
            }
            break;
        default:
            HAL_ERR(2958, "eAdc %d Fail !\n", eAdc);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_I2sSaveTdmWsPgm(AUDIO_TDM_e nTdm, MI_BOOL bEnable)
{
    return 0;
}

int HAL_AUDIO_I2sSaveTdmWsInv(AUDIO_TDM_e nTdm, MI_BOOL bEnable)
{
    return 0;
}

int HAL_AUDIO_I2sSaveTdmBckInv(AUDIO_TDM_e nTdm, MI_BOOL bEnable)
{
    DTS_CONFIG_KEY_e key;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            key = E_I2SA_RX0_TDM_BCK_INV;
            break;
        case E_AUDIO_TDM_TXA:
            key = E_I2SA_TX0_TDM_BCK_INV;
            break;
        default:
            HAL_ERR(2995, "nTdm  %d Fail !\n", nTdm);
            goto FAIL;
    }
    _HAL_AUDIO_ApiSetDtsValue(key, bEnable);
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_I2sSaveTdmShortFF(AUDIO_TDM_e nTdm, MI_U8 nCycle)
{
    return 0;
}

void HAL_AUDIO_DtsSetHpf(AudHpfDev_e eHfpDev, MI_U16 level, MI_U8 eHpfBp)
{
    switch (eHfpDev)
    {
        case E_AUD_HPF_ADC1:
            _HAL_AUDIO_ApiSetDtsValues(E_HPF_ADC1_LEVEL, 0, eHpfBp);
            _HAL_AUDIO_ApiSetDtsValues(E_HPF_ADC1_LEVEL, 1, level);
            break;
        default:
            AUD_DBG(3020, "Func:%s, HAL_AUDIO_DtsSetHpf fail !!!\n", __FUNCTION__);
            break;
    }
}

void HAL_AUDIO_GetAoSrcMixInfo(int nMixId, int *from, int *to)
{
}

int HAL_AUDIO_GetAoPathInfo(int nAoId, MI_BOOL lsLeft, int *nMixId, int *nMuxId, MI_BOOL *nSrcUse)
{
    if (lsLeft)
    {
        *nMixId  = g_audDmaParam[nAoId].nLeftPath.nSrcMixerIndex;
        *nMuxId  = g_audDmaParam[nAoId].nLeftPath.nSrcMuxIndex;
        *nSrcUse = g_audDmaParam[nAoId].nLeftPath.nSrcUse;
    }
    else
    {
        *nMixId  = g_audDmaParam[nAoId].nRightPath.nSrcMixerIndex;
        *nMuxId  = g_audDmaParam[nAoId].nRightPath.nSrcMuxIndex;
        *nSrcUse = g_audDmaParam[nAoId].nRightPath.nSrcUse;
    }
    return 0;
}

int HAL_AUDIO_I2sSaveTdmWsWidth(AUDIO_TDM_e nTdm, MI_U8 nWsWidth)
{
    return 0;
}

int HAL_AUDIO_I2sSaveTdmChSwap(AUDIO_TDM_e nTdm, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8)
{
    return 0;
}

int HAL_AUDIO_I2sSetTdmDetails(CHIP_AIO_I2S_e eAioI2s)
{
    MI_U16 nValue;

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            g_aI2sCfg[E_CHIP_AIO_I2S_RX_A].bBckInv = _HAL_AUDIO_ApiGetDtsValue(E_I2SA_RX0_TDM_BCK_INV);
            nValue = (g_aI2sCfg[E_CHIP_AIO_I2S_RX_A].bBckInv || g_aI2sCfg[E_CHIP_AIO_I2S_TX_A].bBckInv) ? 0x0800 : 0;
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x26, 0x0800, nValue);
            break;
        case E_CHIP_AIO_I2S_TX_A:
            g_aI2sCfg[E_CHIP_AIO_I2S_TX_A].bBckInv = _HAL_AUDIO_ApiGetDtsValue(E_I2SA_TX0_TDM_BCK_INV);
            nValue = (g_aI2sCfg[E_CHIP_AIO_I2S_RX_A].bBckInv || g_aI2sCfg[E_CHIP_AIO_I2S_TX_A].bBckInv) ? 0x0800 : 0;
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x26, 0x0800, nValue);
            break;
        default:
            HAL_ERR(3084, "eAioI2s %d Fail !\n", eAioI2s);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_I2sSetRate(CHIP_AIO_I2S_e eAioI2s, AudRate_e eRate)
{
    g_aI2sCfg[eAioI2s].eRate = eRate;
    switch (eRate)
    {
        case E_AUD_RATE_8K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x2C, 0x0003, 0);
            break;
        case E_AUD_RATE_16K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x2C, 0x0003, 1);
            break;
        case E_AUD_RATE_32K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x2C, 0x0003, 2);
            break;
        case E_AUD_RATE_48K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x2C, 0x0003, 3);
            break;
        default:
            AUD_ERR(3127, "HAL_AUDIO_I2sSetRate - ERROR I2S-Tx Sample Rate errors [%s ## %d] \n", __func__, 3127);
            return -1;
    }
    return 0;
}

int HAL_AUDIO_I2sSetClkRef(CHIP_AIO_I2S_e eAioI2s, AudI2sClkRef_e eI2sClkRef)
{
    return 0;
}

int HAL_AUDIO_I2sSetTdmMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMode_e enI2sMode)
{
    switch (enI2sMode)
    {
        case E_AUD_I2S_MODE_I2S:
        case E_AUD_I2S_MODE_TDM:
            break;
        default:
            HAL_ERR(3147, "enI2sMode %d Fail !\n", enI2sMode);
            goto FAIL;
    }
    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
        case E_CHIP_AIO_I2S_TX_A:
            break;
        default:
            HAL_ERR(3158, "eAioI2s %d Fail !\n", eAioI2s);
            goto FAIL;
    }
    g_aI2sCfg[eAioI2s].enI2sMode = enI2sMode;
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_I2sSetMsMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMsMode_e eMsMode)
{
    switch (eMsMode)
    {
        case E_AUD_I2S_MSMODE_MASTER:
            break;
        case E_AUD_I2S_MSMODE_SLAVE:
            HAL_ERR(3179, "eMsMode %d Fail , no support slave mode\n", eMsMode);
            goto FAIL;
        default:
            HAL_ERR(3183, "eMsMode %d Fail !\n", eMsMode);
            goto FAIL;
    }
    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
        case E_CHIP_AIO_I2S_TX_A:
            break;
        default:
            HAL_ERR(3195, "eAioI2s %d Fail !\n", eAioI2s);
            goto FAIL;
    }
    g_aI2sCfg[eAioI2s].eMsMode = eMsMode;
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_I2sSetFmt(CHIP_AIO_I2S_e eAioI2s, AudI2sFmt_e enI2sFmt)
{
    MI_U16 nSel;

    switch (enI2sFmt)
    {
        case E_AUD_I2S_FMT_I2S:
            nSel = 0;
            break;
        case E_AUD_I2S_FMT_LEFT_JUSTIFY:
            if (g_aI2sCfg[eAioI2s].nChannelNum != 2)
            {
                HAL_ERR(3221, "enI2sFmt %d Fail !\n", enI2sFmt);
                goto FAIL;
            }
            nSel = 1;
            break;
        default:
            HAL_ERR(3227, "enI2sFmt %d Fail !\n", enI2sFmt);
            goto FAIL;
    }
    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x24, 0x4000, nSel ? 0x4000 : 0);
            break;
        case E_CHIP_AIO_I2S_TX_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x26, 0x4000, nSel ? 0x4000 : 0);
            break;
        default:
            HAL_ERR(3247, "eAioI2s %d Fail !\n", eAioI2s);
            goto FAIL;
    }
    g_aI2sCfg[eAioI2s].eFormat = enI2sFmt;
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_I2sSetWidth(CHIP_AIO_I2S_e eAioI2s, AudBitWidth_e enI2sWidth)
{
    switch (enI2sWidth)
    {
        case E_AUD_BITWIDTH_16:
            break;
        default:
            HAL_ERR(3268, "enI2sWidth %d Fail ! , just support 16 bit\n", enI2sWidth);
            goto FAIL;
    }
    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
        case E_CHIP_AIO_I2S_TX_A:
            break;
        default:
            HAL_ERR(3280, "eAioI2s %d Fail !\n", eAioI2s);
            goto FAIL;
    }
    g_aI2sCfg[eAioI2s].enI2sWidth = enI2sWidth;
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_I2sSetChannel(CHIP_AIO_I2S_e eAioI2s, MI_U16 nChannel)
{
    if (nChannel != 1 && nChannel != 2)
    {
        HAL_ERR(3298, "nChannel %d Fail !\n", nChannel);
        goto FAIL;
    }
    if (nChannel == 2)
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0A, 0x1000, 0);
    }
    else
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0A, 0x1000, 0x1000);
    }
    g_aI2sCfg[eAioI2s].nChannelNum = nChannel;
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_I2sSetWireMode(CHIP_AIO_I2S_e eAioI2s, AudWireMode_e eWireMode)
{
    if (eWireMode != E_AUD_I2S_WIRE_4)
    {
        g_aI2sCfg[eAioI2s].eWireMode = E_AUD_I2S_WIRE_NULL;
        goto FAIL;
    }
    if (eAioI2s == E_CHIP_AIO_I2S_RX_A || eAioI2s == E_CHIP_AIO_I2S_TX_A)
    {
        g_aI2sCfg[eAioI2s].eWireMode = eWireMode;
    }
    return 0;

FAIL:
    HAL_ERR(3339, "eAioI2s %d eWireMode %d Fail, only support 4 wire\n", eAioI2s, eWireMode);
    return -1;
}

int HAL_AUDIO_I2sSetTdmSlotConfig(CHIP_AIO_I2S_e eAioI2s, MI_U16 nSlotMsk, AudTdmChnMap_e eMap)
{
    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
        case E_CHIP_AIO_I2S_TX_A:
            break;
        default:
            HAL_ERR(3355, "eAioI2s %d Fail !\n", eAioI2s);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_I2sEnableMck(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
{
    return 0;
}

int HAL_AUDIO_I2sSetMck(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck)
{
    g_aI2sCfg[eAioI2s].eMck = eMck;
    return 0;
}

int HAL_AUDIO_I2sDynamicChSwap(CHIP_AIO_I2S_e eAioI2s, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8)
{
    return 0;
}

int HAL_AUDIO_I2sOpenClkGate(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
{
    g_aI2sCfg[eAioI2s].bIsActive = bEn;
    return 0;
}

int HAL_AUDIO_I2sEnableBck(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
{
    if (bEn)
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xB2, 0x0100, 0);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x3C, 0x2000, 0);
    }
    else
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xB2, 0x0100, 0x0100);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x3C, 0x2000, 0x2000);
    }
    return 0;
}

int HAL_AUDIO_SpdifTxUpdateChanelStatus(AudSGSChannelStatus_t *ptSpdifTxCfg)
{
    return 0;
}

int HAL_AUDIO_SpdifEnableClk(CHIP_AIO_SPDIF_e eAioSpdif, MI_BOOL bEn)
{
    return 0;
}

int HAL_AUDIO_DmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            _HAL_AUDIO_KeepDpgaGainCompatible(eRate);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            g_audDmaParam[E_CHIP_AIO_DMA_AO_A].nSampleRate = eRate;
            break;
        default:
            HAL_ERR(3459, "eAioDma %d eRate %d Fail !\n", eAioDma, eRate);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_SetBachPLL(AudI2sMck_e eMck, AudRate_e eRate, AudBitWidth_e eI2sWidth, int nChannelNum)
{
    return 0;
}

int HAL_AUDIO_DmaReset(CHIP_AIO_DMA_e eAioDma)
{
    return _HAL_AUDIO_DmaReInit(eAioDma);
}

int HAL_AUDIO_DmaEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEnable)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            if (bEnable)
            {
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x80, 0x0002, 0x0002);
                _HAL_AUDIO_UDelay(10);
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x82, 0x8000, 0x8000);
            }
            else
            {
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x82, 0x8000, 0);
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x80, 0x0002, 0);
            }
            break;
        case E_CHIP_AIO_DMA_AI_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x92, 0x8000, bEnable ? 0x8000 : 0);
            break;
        default:
            HAL_ERR(3517, "eAioDma %d bEnable %d Fail !\n", eAioDma, bEnable);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaPause(CHIP_AIO_DMA_e eAioDma)
{
    return HAL_AUDIO_DmaEnable(eAioDma, FALSE);
}

int HAL_AUDIO_DmaResume(CHIP_AIO_DMA_e eAioDma)
{
    return HAL_AUDIO_DmaEnable(eAioDma, TRUE);
}

int HAL_AUDIO_DmaIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bDatatrigger, MI_BOOL bDataboundary)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HAL_AUDIO_DmaWrIntEnable(eAioDma, bDatatrigger, bDataboundary);
    }
    else
    {
        ret = _HAL_AUDIO_DmaRdIntEnable(eAioDma, bDatatrigger, bDataboundary);
    }
    if (ret != 0)
    {
        HAL_ERR(3554, "eAioDma %d bDatatrigger %d bDataboundary %d Fail !\n", eAioDma, bDatatrigger, bDataboundary);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaIntLocalEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bLocalfifo)
{
    MI_U8         nAddr;
    BachRegBank_e eBank;
    MI_U16        nMask;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xA0;
            nMask = 0x0002;
            break;
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0xA0;
            nMask = 0x0008;
            break;
        default:
            HAL_ERR(3585, "eAioDma %d bEnable %d Fail !\n", eAioDma, bLocalfifo);
            goto FAIL;
    }
    if (bLocalfifo)
    {
        HAL_AUDIO_WriteReg(eBank, nAddr, nMask, nMask);
    }
    else
    {
        HAL_AUDIO_WriteReg(eBank, nAddr, nMask, 0);
    }
    return 0;

FAIL:
    return -1;
}

MI_S32 HAL_AUDIO_DmaGetInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bDatatrigger, MI_BOOL *bDataboundary)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HAL_AUDIO_DmaGetWrInt(eAioDma, bDatatrigger, bDataboundary);
    }
    else
    {
        ret = _HAL_AUDIO_DmaGetRdInt(eAioDma, bDatatrigger, bDataboundary);
    }
    if (ret != 0)
    {
        HAL_ERR(3618, "eAioDma %d Fail !\n", eAioDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaClearInt(CHIP_AIO_DMA_e eAioDma)
{
    MI_U16 nRetry = 20;
    MI_U16 nMask;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            nMask = 0x0200;
            break;
        case E_CHIP_AIO_DMA_AO_A:
            nMask = 0x0100;
            break;
        default:
            HAL_ERR(3654, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x80, nMask, nMask);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x80, nMask, 0);
    while (HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0x80) & nMask)
    {
        nRetry--;
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x80, nMask, 0);
        if (nRetry == 0)
        {
            AUD_ERR(3675, "eAioDma = %d, clear interrupt fail ! \n", eAioDma);
            break;
        }
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbDatatrigger, MI_BOOL *pbDataboundary, MI_BOOL *pbLocalData)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HAL_AUDIO_DmaWrGetFlags(eAioDma, pbDatatrigger, pbDataboundary, pbLocalData);
    }
    else
    {
        ret = _HAL_AUDIO_DmaRdGetFlags(eAioDma, pbDatatrigger, pbDataboundary, pbLocalData);
    }
    if (ret != 0)
    {
        HAL_ERR(3700, "eAioDma %d Fail !\n", eAioDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaThdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL Enable)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HAL_AUDIO_DmaWrThdIntEnable(eAioDma, Enable);
    }
    else
    {
        ret = _HAL_AUDIO_DmaRdThdIntEnable(eAioDma, Enable);
    }
    if (ret != 0)
    {
        HAL_ERR(3726, "eAioDma %d Fail !\n", eAioDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaThdValue(CHIP_AIO_DMA_e eAioDma, MI_U16 PeriodSize)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HAL_AUDIO_DmaWrThdValue(eAioDma, PeriodSize);
    }
    else
    {
        ret = _HAL_AUDIO_DmaRdThdValue(eAioDma, PeriodSize);
    }
    if (ret != 0)
    {
        HAL_ERR(3752, "eAioDma %d Fail !\n", eAioDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaGetThdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bEnable)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HAL_AUDIO_DmaWrGetThdInt(eAioDma, bEnable);
    }
    else
    {
        ret = _HAL_AUDIO_DmaRdGetThdInt(eAioDma, bEnable);
    }
    if (ret != 0)
    {
        HAL_ERR(3778, "eAioDma %d Fail !\n", eAioDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaGetThdFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bflag)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HAL_AUDIO_DmaWrGetThdFlags(eAioDma, bflag);
    }
    else
    {
        ret = _HAL_AUDIO_DmaRdGetThdFlags(eAioDma, bflag);
    }
    if (ret != 0)
    {
        HAL_ERR(3804, "eAioDma %d Fail !\n", eAioDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaThdIntClr(CHIP_AIO_DMA_e eAioDma)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HAL_AUDIO_DmaWrThdIntClr(eAioDma);
    }
    else
    {
        ret = _HAL_AUDIO_DmaRdThdIntClr(eAioDma);
    }
    if (ret != 0)
    {
        HAL_ERR(3830, "eAioDma %d Fail !\n", eAioDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

MI_U32 HAL_AUDIO_DmaGetLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    MI_U32 nRawMiuUnitLevelCnt;

    nRawMiuUnitLevelCnt = _HAL_AUDIO_DmaGetRawMiuUnitLevelCnt(eAioDma);
    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        if (nRawMiuUnitLevelCnt < 0x40)
        {
            nRawMiuUnitLevelCnt = 0x40;
        }
        nRawMiuUnitLevelCnt -= 0x40;
    }
    else
    {
        if (nRawMiuUnitLevelCnt <= 0x40)
        {
            nRawMiuUnitLevelCnt = 0;
        }
    }
    return nRawMiuUnitLevelCnt;
}

MI_U32 HAL_AUDIO_DmaGetRawLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    MI_U32 nRawMiuUnitLevelCnt;

    nRawMiuUnitLevelCnt = _HAL_AUDIO_DmaGetRawMiuUnitLevelCnt(eAioDma);
    return nRawMiuUnitLevelCnt;
}

MI_U32 HAL_AUDIO_DmaTrigLevelCnt(CHIP_AIO_DMA_e eAioDma, MI_U32 nDataSize)
{
    AudReg_t nConfigLo;
    AudReg_t nConfigHi;
    AudReg_t nTrig;

    if (nDataSize == 0)
    {
        return 0;
    }
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            nConfigHi.addr  = 0x98;
            nConfigHi.mask  = 0xFFFF;
            nConfigLo.addr  = 0xAC;
            nConfigLo.mask  = 0x0F00;
            nConfigLo.shift = 8;
            nTrig.addr      = 0x92;
            nTrig.mask      = 0x2000;
            break;
        case E_CHIP_AIO_DMA_AO_A:
            nConfigHi.addr  = 0x88;
            nConfigHi.mask  = 0xFFFF;
            nConfigLo.addr  = 0xAC;
            nConfigLo.mask  = 0xF000;
            nConfigLo.shift = 12;
            nTrig.addr      = 0x82;
            nTrig.mask      = 0x2000;
            break;
        default:
            HAL_ERR(3908, "eAioDma %d Fail !\n", eAioDma);
            return 0;
    }
    nConfigHi.val = nDataSize >> _HAL_AUDIO_Fls(DMA_WORD_BYTE_SIZE - 1);
    nConfigLo.val = (nDataSize & (DMA_WORD_BYTE_SIZE - 1)) << nConfigLo.shift;
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, nConfigHi.addr, nConfigHi.mask, nConfigHi.val);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, nConfigLo.addr, nConfigLo.mask, nConfigLo.val);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, nTrig.addr, nTrig.mask, nTrig.mask);
    return nDataSize;
}

MI_BOOL HAL_AUDIO_AdjustLevelCount(CHIP_AIO_DMA_e eAioDma, long int ApplPtr, MI_U32 tBufSize)
{
    return TRUE;
}

int HAL_AUDIO_DmaSetPhyAddr(CHIP_AIO_DMA_e eAioDma, MI_U64 nBufAddrOffset, MI_U32 nBufSize)
{
    AudReg_t nMiuAddrLo, nMiuAddrHi, nMiuAddrExtra, nMiuSizeLo, nMiuSizeHi;

    if (nBufSize >= DMA_BUF_SIZE_MAX)
    {
        AUD_ERR(3995, "eAioDma[%d] BufSize[%d] BufSize overflow ! Fail !", eAioDma, nBufSize);
        goto FAIL;
    }
    if (nBufAddrOffset & (DMA_WORD_BYTE_SIZE - 1))
    {
        AUD_ERR(4001, "eAioDma[%d] nBufAddrOffset[%d] Buf addr must be multiple of MIU_WORD_BYTE_SIZE ! Fail !", eAioDma, nBufAddrOffset);
        goto FAIL;
    }
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            nMiuAddrLo.addr     = 0x92;
            nMiuAddrLo.mask     = 0x0FFF;
            nMiuAddrHi.addr     = 0x94;
            nMiuAddrHi.mask     = 0xFFFF;
            nMiuAddrExtra.addr  = 0xF0;
            nMiuAddrExtra.mask  = 0x00F0;
            nMiuAddrExtra.shift = 4;
            nMiuSizeLo.addr     = 0xAA;
            nMiuSizeLo.mask     = 0x0F00;
            nMiuSizeLo.shift    = 8;
            nMiuSizeHi.addr     = 0x96;
            nMiuSizeHi.mask     = 0xFFFF;
            break;
        case E_CHIP_AIO_DMA_AO_A:
            nMiuAddrLo.addr     = 0x82;
            nMiuAddrLo.mask     = 0x0FFF;
            nMiuAddrHi.addr     = 0x84;
            nMiuAddrHi.mask     = 0xFFFF;
            nMiuAddrExtra.addr  = 0xF0;
            nMiuAddrExtra.mask  = 0x000F;
            nMiuAddrExtra.shift = 0;
            nMiuSizeLo.addr     = 0xAA;
            nMiuSizeLo.mask     = 0xF000;
            nMiuSizeLo.shift    = 12;
            nMiuSizeHi.addr     = 0x86;
            nMiuSizeHi.mask     = 0xFFFF;
            break;
        default:
            AUD_ERR(4042, "eAioDma[%d] Fail !\n", eAioDma);
            goto FAIL;
    }
    nMiuAddrLo.val    = (nBufAddrOffset & 0xFFFF) >> 4;
    nMiuAddrHi.val    = (nBufAddrOffset >> 16) & 0xFFFF;
    nMiuAddrExtra.val = (nBufAddrOffset >> 32) << nMiuAddrExtra.shift;
    AUD_INFO_REG(4051, "nBufAddrOffset[0x%llx] nBufSize[%lu] addrLo[0x%x] addrHi[0x%x]", nBufAddrOffset, (unsigned long)nBufSize, nMiuAddrLo.val,
                 nMiuAddrHi.val);
    nMiuSizeHi.val = nBufSize >> _HAL_AUDIO_Fls(DMA_WORD_BYTE_SIZE - 1);
    nMiuSizeLo.val = (nBufSize & (DMA_WORD_BYTE_SIZE - 1)) << nMiuSizeLo.shift;
    AUD_INFO_REG(4058, "nBufAddrOffset[0x%llx] nBufSize[0x%llx] hi[0x%x] lo[0x%x] ", nBufAddrOffset, nBufSize, nMiuSizeHi.val, nMiuSizeLo.val);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, nMiuAddrLo.addr, nMiuAddrLo.mask, nMiuAddrLo.val);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, nMiuAddrHi.addr, nMiuAddrHi.mask, nMiuAddrHi.val);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, nMiuAddrExtra.addr, nMiuAddrExtra.mask, nMiuAddrExtra.val);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, nMiuSizeLo.addr, nMiuSizeLo.mask, nMiuSizeLo.val);
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, nMiuSizeHi.addr, nMiuSizeHi.mask, nMiuSizeHi.val);
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaAiSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nOverrunTh)
{
    MI_U16 nMiuOverrunTh;

    if (nOverrunTh < DMA_WORD_BYTE_SIZE || nOverrunTh > DMA_BUF_SIZE_MAX - DMA_WORD_BYTE_SIZE)
    {
        HAL_ERR(4079, "eAioDma %d nOverrunTh %d Fail !\n", eAioDma, nOverrunTh);
        goto FAIL;
    }
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            nMiuOverrunTh = nOverrunTh / DMA_WORD_BYTE_SIZE;
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x9A, 0xFFFF, nMiuOverrunTh);
            break;
        default:
            HAL_ERR(4092, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaAoSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nUnderrunTh)
{
    MI_U16 nMiuUnderrunTh;

    if (nUnderrunTh < DMA_WORD_BYTE_SIZE || nUnderrunTh > DMA_BUF_SIZE_MAX - DMA_WORD_BYTE_SIZE)
    {
        HAL_ERR(4110, "eAioDma %d nUnderrunTh %d Fail !\n", eAioDma, nUnderrunTh);
        goto FAIL;
    }
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            nMiuUnderrunTh = nUnderrunTh / DMA_WORD_BYTE_SIZE;
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x8C, 0xFFFF, nMiuUnderrunTh);
            break;
        default:
            HAL_ERR(4124, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AiSetClkRefAndMch(AI_ATTACH_t *aiAttach)
{
    int            i;
    int            ret;
    MHAL_AI_Dma_e  aiDma;
    MHAL_AI_IF_e   aiIf;
    EN_CHIP_AI_MCH eMchSet;
    MI_U16         nChNum                              = 0;
    AudMchClkRef_e eMchClkRef                          = E_AUD_MCH_CLK_REF_NONE;
    AudMchSel_e    mchSel[E_MHAL_AI_DMA_CH_SLOT_TOTAL] = {E_AUD_MCH_SEL_NULL};

    aiDma = aiAttach->enAiDma;
    switch (aiDma)
    {
        case E_MHAL_AI_DMA_A:
            eMchSet = E_CHIP_AI_MCH_A;
            break;
        default:
            HAL_ERR(4159, "aiDma %d Fail !\n", aiDma);
            goto FAIL;
    }
    for (i = 0; i < E_MHAL_AI_DMA_CH_SLOT_TOTAL; i++)
    {
        mchSel[i] = E_AUD_MCH_SEL_NULL;
        aiIf      = aiAttach->eAiIf[i];
        if (aiIf == E_MHAL_AI_IF_NONE)
        {
            continue;
        }
        switch (aiIf)
        {
            case E_MHAL_AI_IF_ADC_A_0_B_0:
                mchSel[i] = E_AUD_MCH_SEL_AMIC01;
                if (eMchClkRef == E_AUD_MCH_CLK_REF_DMIC)
                {
                    HAL_ERR(4184, "amic and dmic cannot be used together  !\n");
                    return -1;
                }
                eMchClkRef = E_AUD_MCH_CLK_REF_ADC;
                break;
            case E_MHAL_AI_IF_DMIC_A_0_1:
                mchSel[i] = E_AUD_MCH_SEL_DMIC01;
                if (eMchClkRef == E_AUD_MCH_CLK_REF_ADC)
                {
                    HAL_ERR(4197, "amic and dmic cannot be used together  !\n");
                    return -1;
                }
                eMchClkRef = E_AUD_MCH_CLK_REF_DMIC;
                break;
            case E_MHAL_AI_IF_ECHO_A_0_1:
                mchSel[i]  = E_AUD_MCH_SEL_SRC01;
                eMchClkRef = E_AUD_MCH_CLK_REF_SRC;
                break;
            case E_MHAL_AI_IF_I2S_RX_A_0_1:
                mchSel[i]  = E_AUD_MCH_SEL_I2S_A_RX01;
                eMchClkRef = E_AUD_MCH_CLK_REF_I2S_TDM_RX;
                break;
            default:
                HAL_ERR(4215, " aiif[%d] is no support  !\n", aiIf);
                HAL_ERR(4226, "aiIf %d Fail !\n", aiIf);
                goto FAIL;
        }
        nChNum = (i + 1) * 2;
    }
    if (nChNum <= 1)
    {
        nChNum = 1;
    }
    else if (nChNum <= 2)
    {
        nChNum = 2;
    }
    else if (nChNum <= 4)
    {
        nChNum = 4;
    }
    else
    {
        nChNum = 8;
    }
    ret = _HAL_AUDIO_DmaWrConfigMchCore(eMchSet, nChNum, eMchClkRef, mchSel);
    if (ret != 0)
    {
        HAL_ERR(4254, "aiDma %d Fail !\n", aiDma);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AoSetClkRef(AO_ATTACH_t *aoAttach)
{
    MHAL_AO_Dma_e aoDma;
    AudRate_e     nSampleRate;
    AudAoClkRef_e eAoClkRef;

    aoDma = aoAttach->enAoDma;
    if (aoDma == E_MHAL_AO_DMA_A)
    {
        nSampleRate = g_audDmaParam[E_CHIP_AIO_DMA_AO_A].nSampleRate;
        eAoClkRef   = E_AUD_AO_CLK_REF_A;
    }
    else if (aoDma == E_MHAL_AO_DMA_DIRECT_A)
    {
        nSampleRate = E_AUD_RATE_48K;
        eAoClkRef   = E_AUD_AO_CLK_REF_A;
    }
    else
    {
        HAL_ERR(4309, "aoDma %d Fail !\n", aoDma);
        goto FAIL;
    }
    _HAL_AUDIO_SetSrcSampleRate(eAoClkRef, nSampleRate);
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AoSetChannelMode(CHIP_AIO_DMA_e eAioDma, MI_BOOL bIsOnlyEvenCh, AudAoChMode_e enChMode)
{
    int ret;

    if (bIsOnlyEvenCh)
    {
        ret = _HAL_AUDIO_MonoDmaSelChannel(eAioDma, enChMode);
    }
    else
    {
        ret = _HAL_AUDIO_StereoDmaSelChannel(eAioDma, enChMode);
    }
    return ret;
}

int HAL_AUDIO_ConfigSrcInputClock(AudRate_e nRate)
{
    switch (nRate)
    {
        case E_AUD_RATE_8K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0000);
            break;
        case E_AUD_RATE_11K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0010);
            break;
        case E_AUD_RATE_12K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0020);
            break;
        case E_AUD_RATE_16K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0030);
            break;
        case E_AUD_RATE_22K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0040);
            break;
        case E_AUD_RATE_24K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0050);
            break;
        case E_AUD_RATE_32K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0060);
            break;
        case E_AUD_RATE_44K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0070);
            break;
        case E_AUD_RATE_48K:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0080);
            break;
        default:
            HAL_ERR(4398, "eRate %d Fail !\n", nRate);
            break;
    }
    return 0;
}

int HAL_AUDIO_AoSetClkUnRef(AO_ATTACH_t *aoAttach)
{
    int           i;
    MHAL_AO_Dma_e aoDma;
    MHAL_AO_IF_e  aoIf;
    AudAoClkRef_e eAoClkUnRef = E_AUD_AO_CLK_REF_A;

    aoDma = aoAttach->enAoDma;
    for (i = 0; i < E_MHAL_AO_DMA_CH_SLOT_TOTAL; i++)
    {
        aoIf = aoAttach->eAoIf[i];
        if (aoIf & (E_MHAL_AO_IF_I2S_TX_A_0 | E_MHAL_AO_IF_I2S_TX_A_1))
        {
            eAoClkUnRef = E_AUD_AO_CLK_REF_I2S_TDM_TX_A;
        }
    }
    if (eAoClkUnRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_A)
    {
        switch (aoDma)
        {
            case E_MHAL_AO_DMA_A:
            case E_MHAL_AO_DMA_DIRECT_A:
            case E_MHAL_AO_DMA_DIRECT_B:
                break;
            default:
                HAL_ERR(4441, "aoDma %d Fail !\n", aoDma);
                goto FAIL;
        }
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaMonoEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEn, MI_BOOL bMonoCopyEn)
{
    MI_U16 nValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xEE, 0x4000, bEn ? 0x4000 : 0);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            nValue = 0;
            if (bEn)
            {
                nValue |= 0x8000;
            }
            if (bMonoCopyEn)
            {
                nValue |= 0x2000;
            }
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xEE, 0xA000, nValue);
            break;
        default:
            HAL_ERR(4484, "eAioDma %d Fail !\n", eAioDma);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DpgaCtrl(EN_CHIP_DPGA eDpga, MI_BOOL bEnable, MI_BOOL bMute, MI_BOOL bFade)
{
    MI_U8         nAddr;
    MI_U16        nConfigValue;
    BachRegBank_e nBank;

    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            nBank = E_BACH_REG_BANK1;
            nAddr = 0x40;
            break;
        case E_CHIP_DPGA_C:
            nBank = E_BACH_REG_BANK1;
            nAddr = 0x48;
            break;
        case E_CHIP_DPGA_D:
            nBank = E_BACH_REG_BANK1;
            nAddr = 0x50;
            break;
        case E_CHIP_DPGA_E:
            nBank = E_BACH_REG_BANK1;
            nAddr = 0x60;
            break;
        default:
            HAL_ERR(4525, "eDpga %d Fail !\n", eDpga);
            goto FAIL;
    }
    nConfigValue = 0;
    if (bEnable)
    {
        nConfigValue |= 0x0001;
    }
    if (bMute)
    {
        nConfigValue |= 0x0004;
    }
    if (bFade)
    {
        nConfigValue |= 0x0002;
    }
    HAL_AUDIO_WriteReg(nBank, nAddr, 0x0007, nConfigValue);
    HAL_AUDIO_WriteReg(nBank, nAddr, 0x0038, 0);
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DpgaSetGain(EN_CHIP_DPGA eDpga, MI_S16 gain, MI_S8 ch)
{
    int           ret;
    MI_U8         nAddr;
    MI_U16        nGainIdx;
    MI_U16        nRegMsk, nValue;
    BachRegBank_e nBank;

    ret = _HAL_AUDIO_DpgaCalGain(gain, &nGainIdx);
    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            nBank  = E_BACH_REG_BANK1;
            nAddr  = 0x42;
            nValue = HAL_AUDIO_ReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nRegMsk = 0xFFFF;
                nValue  = (nValue & 0xFF00) | nGainIdx;
            }
            else if (ch == 1)
            {
                nRegMsk = 0xFFFF;
                nValue  = (nValue & 0x00FF) | ((nGainIdx & 0x00FF) << 8);
            }
            else
            {
                HAL_ERR(4594, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                goto FAIL;
            }
            break;
        case E_CHIP_DPGA_C:
            nBank  = E_BACH_REG_BANK1;
            nAddr  = 0x4A;
            nValue = HAL_AUDIO_ReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nRegMsk = 0x00FF;
                nValue  = (nValue & 0xFF00) | nGainIdx;
            }
            else
            {
                HAL_ERR(4613, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                goto FAIL;
            }
            break;
        case E_CHIP_DPGA_D:
            nBank  = E_BACH_REG_BANK1;
            nAddr  = 0x52;
            nValue = HAL_AUDIO_ReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nRegMsk = 0x00FF;
                nValue  = (nValue & 0xFF00) | nGainIdx;
            }
            else
            {
                HAL_ERR(4632, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                goto FAIL;
            }
            break;
        case E_CHIP_DPGA_E:
            nBank  = E_BACH_REG_BANK1;
            nAddr  = 0x62;
            nValue = HAL_AUDIO_ReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nRegMsk = 0xFFFF;
                nValue  = (nValue & 0xFF00) | nGainIdx;
            }
            else if (ch == 1)
            {
                nRegMsk = 0xFFFF;
                nValue  = (nValue & 0x00FF) | ((nGainIdx & 0x00FF) << 8);
            }
            else
            {
                HAL_ERR(4657, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                goto FAIL;
            }
            break;
        default:
            HAL_ERR(4664, "eDpga %d Fail !\n", eDpga);
            goto FAIL;
    }
    HAL_AUDIO_WriteReg(nBank, nAddr, nRegMsk, nValue);
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DpgaSetGainOffset(EN_CHIP_DPGA eDpga, MI_S8 gainRegValue, MI_S8 ch)
{
    MI_U8         nAddr;
    MI_U8         nGainIdx;
    MI_U16        nRegMsk, nValue;
    MI_S8         nGain;
    BachRegBank_e nBank;

    nGain = gainRegValue;
    if (nGain > 15)
    {
        nGain = 15;
    }
    else if (nGain < -16)
    {
        nGain = -16;
    }
    nGainIdx = nGain;
    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            nBank  = E_BACH_REG_BANK1;
            nAddr  = 0x40;
            nValue = HAL_AUDIO_ReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nRegMsk = 0xFFC0;
                nValue  = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nRegMsk = 0xFFC0;
                nValue  = (nValue & 0x07C0) | (nGainIdx << 11);
            }
            else
            {
                HAL_ERR(4723, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                goto FAIL;
            }
            break;
        case E_CHIP_DPGA_C:
            nBank  = E_BACH_REG_BANK1;
            nAddr  = 0x48;
            nValue = HAL_AUDIO_ReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nRegMsk = 0x07C0;
                nValue  = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nAddr   = 0x50;
                nValue  = HAL_AUDIO_ReadReg(nBank, nAddr);
                nRegMsk = 0x07C0;
                nValue  = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else
            {
                HAL_ERR(4751, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                goto FAIL;
            }
            break;
        case E_CHIP_DPGA_E:
            nBank  = E_BACH_REG_BANK1;
            nAddr  = 0x60;
            nValue = HAL_AUDIO_ReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nRegMsk = 0xFFC0;
                nValue  = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nRegMsk = 0xFFC0;
                nValue  = (nValue & 0x07C0) | (nGainIdx << 11);
            }
            else
            {
                HAL_ERR(4776, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                goto FAIL;
            }
            break;
        default:
            HAL_ERR(4783, "eDpga %d Fail !\n", eDpga);
            goto FAIL;
    }
    HAL_AUDIO_WriteReg(nBank, nAddr, nRegMsk, nValue);
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DpgaSetGainFading(EN_CHIP_DPGA eDpga, MI_U8 nFading, MI_S8 ch)
{
    MI_U8         nAddr;
    MI_U16        nRegMsk, nValue;
    MI_U8         nFadingValue, nFadingEn;
    BachRegBank_e nBank;

    if (nFading > 7)
    {
        HAL_ERR(4807, "eDpga %d nFading %d ch = %d Fail !\n", eDpga, nFading, ch);
        goto FAIL;
    }
    if (nFading == 0)
    {
        nFadingValue = 0;
        nFadingEn    = 0;
    }
    else
    {
        nFadingValue = nFading - 1;
        nFadingEn    = 1;
    }
    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            nBank  = E_BACH_REG_BANK1;
            nAddr  = 0x40;
            nValue = HAL_AUDIO_ReadReg(nBank, nAddr);
            if (ch == 0 || ch == 1)
            {
                nRegMsk = 0x003A;
                nValue  = (nValue & ~nRegMsk) | (nFadingValue << 3) | (nFadingEn << 1);
            }
            else
            {
                HAL_ERR(4838, "eDpga %d nFading %d ch = %d Fail !\n", eDpga, nFading, ch);
                goto FAIL;
            }
            HAL_AUDIO_WriteReg(nBank, nAddr, nRegMsk, nValue);
            break;
        case E_CHIP_DPGA_C:
        case E_CHIP_DPGA_E:
            break;
        default:
            HAL_ERR(4851, "eDpga %d Fail !\n", eDpga);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

MI_S32 HAL_AUDIO_DigMicEnable(CHIP_AI_DMIC_e eDmic, MI_BOOL bEn, AudMchSel_e eSel)
{
    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3A, 0x8000, bEn ? 0x8000 : 0);
    return 0;
}

int HAL_AUDIO_DigMicSetRate(CHIP_AI_DMIC_e eDmic, AudRate_e eRate)
{
    MI_U8 nDigMicBck = _HAL_AUDIO_ApiGetDtsValue(E_DMIC_BCK_MODE);

    HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3A, 0x4000, 0);
    if (eRate == E_AUD_RATE_32K && nDigMicBck)
    {
        AUD_DBG(4893, "Func:%s, DMIC 32K sample rate only supports 4M bck\n", __FUNCTION__);
        nDigMicBck = 0;
    }
    if (nDigMicBck)
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3A, 0x2000, 0x2000);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3C, 0x001F, 0x0008);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3C, 0x1F00, 0x0200);
        switch (eRate)
        {
            case E_AUD_RATE_8K:
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3A, 0x0003, 1);
                break;
            case E_AUD_RATE_16K:
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3A, 0x0003, 2);
                break;
            default:
                AUD_ERR(4920, "Function - %s # %d - eRate = %d, error !] \n", __func__, 4920, eRate);
                goto FAIL;
        }
    }
    else
    {
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3A, 0x2000, 0);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3C, 0x001F, 0x0001);
        HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3C, 0x1F00, 0x0400);
        switch (eRate)
        {
            case E_AUD_RATE_8K:
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3A, 0x0003, 0);
                break;
            case E_AUD_RATE_16K:
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3A, 0x0003, 1);
                break;
            case E_AUD_RATE_32K:
                HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0x3A, 0x0003, 2);
                break;
            default:
                AUD_ERR(4952, "Function - %s # %d - eRate = %d, error !] \n", __func__, 4952, eRate);
                goto FAIL;
        }
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaSineGenEnable(MHAL_SineGen_e enSineGen, MI_BOOL bEn)
{
    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AO_DMA_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xEA, 0x8000, bEn ? 0x8000 : 0);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xEA, 0x6000, 0x6000);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xEA, 0x1000, 0);
            break;
        case E_MHAL_SINEGEN_AI_DMA_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xEA, 0x8000, bEn ? 0x8000 : 0);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xEA, 0x6000, 0x6000);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xEA, 0x1000, 0x1000);
            break;
        case E_MHAL_SINEGEN_AI_IF_AMIC_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xA6, 0xC000, bEn ? 0xC000 : 0);
            break;
        case E_MHAL_SINEGEN_AI_IF_I2S_RX:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xA4, 0x8000, bEn ? 0x8000 : 0);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xA4, 0x4000, 0x4000);
            break;
        case E_MHAL_SINEGEN_AO_IF_I2S_TX:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xA4, 0x8000, bEn ? 0x8000 : 0);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xA4, 0x4000, 0);
            break;
        default:
            HAL_ERR(5024, "enSineGen %d bEn %d Fail !\n", enSineGen, bEn);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaSineGenSetFreq(MHAL_SineGen_e enSineGen, MI_U8 u8Freq)
{
    if (u8Freq > 0xF)
    {
        HAL_ERR(5040, "enSineGen %d u8Freq %d Fail !\n", enSineGen, u8Freq);
        goto FAIL;
    }
    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AI_DMA_A:
        case E_MHAL_SINEGEN_AO_DMA_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xEA, 0x000F, u8Freq);
            break;
        case E_MHAL_SINEGEN_AI_IF_AMIC_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xA6, 0x000F, u8Freq);
            break;
        case E_MHAL_SINEGEN_AI_IF_I2S_RX:
        case E_MHAL_SINEGEN_AO_IF_I2S_TX:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xA4, 0x000F, u8Freq);
            break;
        default:
            HAL_ERR(5072, "enSineGen %d u8Freq %d Fail !\n", enSineGen, u8Freq);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaSineGenSetGain(MHAL_SineGen_e enSineGen, MI_S8 s8Gain)
{
    if (s8Gain > 0xF)
    {
        HAL_ERR(5088, "enSineGen %d s8Gain %d Fail !\n", enSineGen, s8Gain);
        goto FAIL;
    }
    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AI_DMA_A:
        case E_MHAL_SINEGEN_AO_DMA_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xEA, 0x00F0, s8Gain << 4);
            break;
        case E_MHAL_SINEGEN_AI_IF_AMIC_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xA6, 0x00F0, s8Gain << 4);
            break;
        case E_MHAL_SINEGEN_AI_IF_I2S_RX:
        case E_MHAL_SINEGEN_AO_IF_I2S_TX:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK2, 0xA4, 0x00F0, s8Gain << 4);
            break;
        default:
            HAL_ERR(5119, "enSineGen %d s8Gain %d Fail !\n", enSineGen, s8Gain);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaSineGenSetting(MHAL_SineGen_e enSineGen, MI_U8 u8Freq, MI_S8 s8Gain)
{
    int ret;

    if (u8Freq > 0xF)
    {
        HAL_ERR(5137, "enSineGen %d u8Freq %d s8Gain %d Fail !\n", enSineGen, u8Freq, s8Gain);
        goto FAIL;
    }
    if (s8Gain > 0xF)
    {
        HAL_ERR(5144, "enSineGen %d u8Freq %d s8Gain %d Fail !\n", enSineGen, u8Freq, s8Gain);
        goto FAIL;
    }
    ret = HAL_AUDIO_DmaSineGenSetFreq(enSineGen, u8Freq);
    if (ret != 0)
    {
        HAL_ERR(5152, "enSineGen %d u8Freq %d s8Gain %d Fail !\n", enSineGen, u8Freq, s8Gain);
        goto FAIL;
    }
    ret = HAL_AUDIO_DmaSineGenSetGain(enSineGen, s8Gain);
    if (ret != 0)
    {
        HAL_ERR(5160, "enSineGen %d u8Freq %d s8Gain %d Fail !\n", enSineGen, u8Freq, s8Gain);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaSineGenGetEnable(MHAL_SineGen_e enSineGen, MI_BOOL *pbEn)
{
    MI_U16 nValue;

    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AO_DMA_A:
            nValue = HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0xEA);
            if ((nValue & 0x8000) && (nValue & 0x7000) == 0x6000)
            {
                *pbEn = TRUE;
            }
            else
            {
                *pbEn = FALSE;
            }
            break;
        case E_MHAL_SINEGEN_AI_DMA_A:
            nValue = HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0xEA);
            if ((nValue & 0x8000) && (nValue & 0x7000) == 0x7000)
            {
                *pbEn = TRUE;
            }
            else
            {
                *pbEn = FALSE;
            }
            break;
        case E_MHAL_SINEGEN_AI_IF_AMIC_A:
            nValue = HAL_AUDIO_ReadReg(E_BACH_REG_BANK2, 0xA6);
            if ((nValue & 0xC000) == 0xC000)
            {
                *pbEn = TRUE;
            }
            else
            {
                *pbEn = FALSE;
            }
            break;
        case E_MHAL_SINEGEN_AI_IF_I2S_RX:
            nValue = HAL_AUDIO_ReadReg(E_BACH_REG_BANK2, 0xA4);
            if ((nValue & 0x8000) && (nValue & 0x4000))
            {
                *pbEn = TRUE;
            }
            else
            {
                *pbEn = FALSE;
            }
            break;
        case E_MHAL_SINEGEN_AO_IF_I2S_TX:
            nValue = HAL_AUDIO_ReadReg(E_BACH_REG_BANK2, 0xA4);
            if ((nValue & 0x8000) && !(nValue & 0x4000))
            {
                *pbEn = TRUE;
            }
            else
            {
                *pbEn = FALSE;
            }
            break;
        default:
            HAL_ERR(5276, "enSineGen %d Fail !\n", enSineGen);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaSineGenGetSetting(MHAL_SineGen_e enSineGen, MI_U8 *pu8Freq, MI_S8 *ps8Gain)
{
    MI_U16 nValue;

    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AI_DMA_A:
        case E_MHAL_SINEGEN_AO_DMA_A:
            nValue   = HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0xEA);
            *ps8Gain = (nValue & 0x00F0) >> 4;
            *pu8Freq = nValue & 0x000F;
            break;
        case E_MHAL_SINEGEN_AI_IF_AMIC_A:
            nValue   = HAL_AUDIO_ReadReg(E_BACH_REG_BANK2, 0xA6);
            *ps8Gain = (nValue & 0x00F0) >> 4;
            *pu8Freq = nValue & 0x000F;
            break;
        case E_MHAL_SINEGEN_AI_IF_I2S_RX:
        case E_MHAL_SINEGEN_AO_IF_I2S_TX:
            nValue   = HAL_AUDIO_ReadReg(E_BACH_REG_BANK2, 0xA4);
            *ps8Gain = (nValue & 0x00F0) >> 4;
            *pu8Freq = nValue & 0x000F;
            break;
        default:
            HAL_ERR(5338, "enSineGen %d Fail !\n", enSineGen);
            goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

void HAL_AUDIO_DtsDmicBckExtMode(MI_U8 u8ModeExt)
{
}

void HAL_AUDIO_DtsDmicDelayTime(MI_U16 u16Delay)
{
    _HAL_AUDIO_ApiSetDtsValue(E_DMIC_DELAY_MODE, u16Delay);
}

int HAL_AUDIO_HdmiEanble(void)
{
    return 0;
}

int HAL_AUDIO_AiSetGain(AI_CH_e eAiCh, MI_S16 s16Gain)
{
    int    ret;
    MI_U16 adcGain;
    MI_U16 preGain;
    int    line = 0;

    if (s16Gain < 0 || s16Gain >= MIC_IN_GAIN_NUM)
    {
        AUD_ERR(5376, "Func:%s, Line:%d eAiCh %d s16Gain %d Fail !\n", __FUNCTION__, 5376, eAiCh, s16Gain);
        return -1;
    }
    if ((int)eAiCh < E_CHIP_AI_ADC_TOTAL)
    {
        g_nAnalogGain[eAiCh] = s16Gain;
    }
    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
            adcGain = g_aMicInCombineGainTable[s16Gain][0];
            preGain = g_aMicInCombineGainTable[s16Gain][1];
            ret     = HAL_AUDIO_AtopSetAdcGain((CHIP_AI_ADC_e)eAiCh, adcGain);
            if (ret != 0)
            {
                line = 5416;
                goto FAIL;
            }
            ret = HAL_AUDIO_AtopMicAmpGain((CHIP_AI_ADC_e)eAiCh, preGain);
            if (ret != 0)
            {
                line = 5423;
                goto FAIL;
            }
            break;
        default:
            break;
    }
    return 0;

FAIL:
    AUD_ERR(5448, "Func:%s, Line:%d eAiCh %d Gain %d fail\n", __func__, line, eAiCh, s16Gain);
    return -1;
}

int HAL_AUDIO_AoSetGain(AO_CH_e eAoCh, MI_S16 s16Gain)
{
    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_I2S_TX_A_0:
            HAL_AUDIO_DpgaSetGain(E_CHIP_DPGA_A, s16Gain, 0);
            g_nDpgaGain[E_CHIP_DPGA_A][0] = s16Gain;
            break;
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_I2S_TX_A_1:
            HAL_AUDIO_DpgaSetGain(E_CHIP_DPGA_A, s16Gain, 1);
            g_nDpgaGain[E_CHIP_DPGA_A][1] = s16Gain;
            break;
        case E_AO_CH_DAC_C_0:
        case E_AO_CH_DAC_D_0:
        case E_AO_CH_HDMI_A_0:
        case E_AO_CH_HDMI_A_1:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
        case E_AO_CH_I2S_TX_B_0:
        case E_AO_CH_I2S_TX_B_1:
        case E_AO_CH_SPDIF_TX_A_0:
        case E_AO_CH_SPDIF_TX_A_1:
            break;
        default:
            AUD_ERR(5479, "Func:%s, Line:%d eAoCh %d not support\n", __func__, 5479, eAoCh);
            return -1;
    }
    return 0;
}

int HAL_AUDIO_AiSetIfMute(AI_CH_e eAiCh, MI_BOOL bEn)
{
    return 0;
}

int HAL_AUDIO_AoSetIfMute(AO_CH_e eAoCh, MI_BOOL bEn)
{
    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
            _HAL_AUDIO_DacSetMute(eAoCh, bEn);
            break;
        case E_AO_CH_ECHO_A_0:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x00C0, bEn ? 0 : 0x0040);
            break;
        case E_AO_CH_ECHO_A_1:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x0E, 0x0030, bEn ? 0 : 0x0010);
            break;
        default:
            AUD_ERR(5502, "Func:%s, Line:%d eAoCh %d not support\n", __func__, 5502, eAoCh);
            return -1;
    }
    return 0;
}

int HAL_AUDIO_AiSetIfSampleRate(MHAL_AI_IF_e eAiIf, CHIP_AIO_DMA_e eAioDma, u32 nSampleRate)
{
    AudRate_e eRate;

    switch (nSampleRate)
    {
        case E_MHAL_AUDIO_RATE_8K:
            eRate = E_AUD_RATE_8K;
            break;
        case E_MHAL_AUDIO_RATE_11K:
            eRate = E_AUD_RATE_11K;
            break;
        case E_MHAL_AUDIO_RATE_12K:
            eRate = E_AUD_RATE_12K;
            break;
        case E_MHAL_AUDIO_RATE_16K:
            eRate = E_AUD_RATE_16K;
            break;
        case E_MHAL_AUDIO_RATE_22K:
            eRate = E_AUD_RATE_22K;
            break;
        case E_MHAL_AUDIO_RATE_24K:
            eRate = E_AUD_RATE_24K;
            break;
        case E_MHAL_AUDIO_RATE_32K:
            eRate = E_AUD_RATE_32K;
            break;
        case E_MHAL_AUDIO_RATE_44K:
            eRate = E_AUD_RATE_44K;
            break;
        case E_MHAL_AUDIO_RATE_48K:
            eRate = E_AUD_RATE_48K;
            break;
        case E_MHAL_AUDIO_RATE_96K:
            eRate = E_AUD_RATE_48K;
            break;
        default:
            HAL_ERR(5545, "eAiIf %d nSampleRate %d Fail !\n", eAiIf, nSampleRate);
            goto FAIL;
    }
    g_audDmaParam[eAioDma].nSampleRate = eRate;
    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
        case E_MHAL_AI_IF_DMIC_A_0_1:
        case E_MHAL_AI_IF_I2S_RX_A_0_1:
            _HAL_AUDIO_SetHpf(E_AUD_HPF_ADC1, _HAL_AUDIO_ApiGetDtsValues(E_HPF_ADC1_LEVEL, 0),
                              _HAL_AUDIO_FreqToLevel(_HAL_AUDIO_ApiGetDtsValues(E_HPF_ADC1_LEVEL, 1), nSampleRate));
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0);
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0);
                    break;
                case E_AUD_RATE_16K:
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0100);
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0400);
                    break;
                case E_AUD_RATE_32K:
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0200);
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0800);
                    break;
                case E_AUD_RATE_48K:
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0300);
                    HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0C00);
                    break;
                default:
                    HAL_ERR(5601, "eAiIf %d eRate %d Fail !\n", eAiIf, eRate);
                    goto FAIL;
            }
            break;
        default:
            break;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AoSetIfSampleRate(MHAL_AO_IF_e eAoIf, MI_U32 nSampleRate)
{
    int       ret;
    AudRate_e eRate;

    switch (nSampleRate)
    {
        case E_MHAL_AUDIO_RATE_8K:
            eRate = E_AUD_RATE_8K;
            break;
        case E_MHAL_AUDIO_RATE_11K:
            eRate = E_AUD_RATE_11K;
            break;
        case E_MHAL_AUDIO_RATE_12K:
            eRate = E_AUD_RATE_12K;
            break;
        case E_MHAL_AUDIO_RATE_16K:
            eRate = E_AUD_RATE_16K;
            break;
        case E_MHAL_AUDIO_RATE_22K:
            eRate = E_AUD_RATE_22K;
            break;
        case E_MHAL_AUDIO_RATE_24K:
            eRate = E_AUD_RATE_24K;
            break;
        case E_MHAL_AUDIO_RATE_32K:
            eRate = E_AUD_RATE_32K;
            break;
        case E_MHAL_AUDIO_RATE_44K:
            eRate = E_AUD_RATE_44K;
            break;
        case E_MHAL_AUDIO_RATE_48K:
            eRate = E_AUD_RATE_48K;
            break;
        default:
            HAL_ERR(5653, "eAoIf %d nSampleRate %d Fail !\n", eAoIf, nSampleRate);
            goto FAIL;
    }
    if (eAoIf & (E_MHAL_AO_IF_DAC_A_0 | E_MHAL_AO_IF_DAC_B_0))
    {
        ret = HAL_AUDIO_DmaSetRate(E_CHIP_AIO_DMA_AO_A, eRate);
        if (ret != 0)
        {
            HAL_ERR(5664, "eAoIf %d eRate %d Fail !\n", eAoIf, eRate);
            goto FAIL;
        }
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_S16 s16Gain)
{
    int ret;
    int dpgaCh;
    int dpga;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_DMIC_A_0:
            dpga   = E_CHIP_DPGA_C;
            dpgaCh = 0;
            break;
        case E_AI_CH_ADC_B_0:
        case E_AI_CH_DMIC_A_1:
            dpga   = E_CHIP_DPGA_D;
            dpgaCh = 0;
            break;
        case E_AI_CH_ECHO_A_0:
            dpga   = E_CHIP_DPGA_E;
            dpgaCh = 0;
            break;
        case E_AI_CH_ECHO_A_1:
            dpga   = E_CHIP_DPGA_E;
            dpgaCh = 1;
            break;
        default:
            HAL_ERR(5709, "eAioDma %d nDmaCh %d eAiCh %d s16Gain %d Fail !\n", eAioDma, nDmaCh, eAiCh, s16Gain);
            return 0;
    }
    if (s16Gain != DPGA_MUTE_GAIN)
    {
        g_nDpgaGain[dpga][dpgaCh] = s16Gain;
    }
    ret = HAL_AUDIO_DpgaSetGain(dpga, s16Gain, dpgaCh);
    if (ret != 0)
    {
        HAL_ERR(5721, "eAioDma %d nDmaCh %d eAiCh %d s16Gain %d Fail !\n", eAioDma, nDmaCh, eAiCh, s16Gain);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_S16 s16Gain, MI_U8 nFading)
{
    int ret;
    int dpgaCh;
    int dpga;

    if (eAioDma == E_CHIP_AIO_DMA_AO_A || eAioDma == E_CHIP_AIO_DMA_AO_DIRECT_A)
    {
        switch (eAoCh)
        {
            case E_AO_CH_DAC_A_0:
            case E_AO_CH_DAC_B_0:
            case E_AO_CH_ECHO_A_0:
            case E_AO_CH_ECHO_A_1:
            case E_AO_CH_I2S_TX_A_0:
            case E_AO_CH_I2S_TX_A_1:
                dpga   = E_CHIP_DPGA_A;
                dpgaCh = nDmaCh % 2;
                break;
            default:
                return -1;
        }
        ret = HAL_AUDIO_DpgaSetGainFading(dpga, nFading, dpgaCh);
        if (ret != 0)
        {
            HAL_ERR(5767, "eAioDma %d nDmaCh %d eAoCh %d s16Gain %d Fail !\n", eAioDma, nDmaCh, eAoCh, s16Gain);
            goto FAIL;
        }
        g_nDpgaGain[dpga][dpgaCh] = s16Gain;
        ret                       = HAL_AUDIO_DpgaSetGain(dpga, s16Gain, dpgaCh);
        if (ret != 0)
        {
            HAL_ERR(5777, "eAioDma %d nDmaCh %d eAoCh %d s16Gain %d Fail !\n", eAioDma, nDmaCh, eAoCh, s16Gain);
            goto FAIL;
        }
    }
    else
    {
        HAL_ERR(5791, "eAioDma %d nDmaCh %d eAoCh %d s16Gain %d Fail !\n", eAioDma, nDmaCh, eAoCh, s16Gain);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AiSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_BOOL bEn)
{
    int   ret;
    MI_S8 dpgaCh;
    int   dpga;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_DMIC_A_0:
            dpga   = E_CHIP_DPGA_C;
            dpgaCh = 0;
            break;
        case E_AI_CH_ADC_B_0:
        case E_AI_CH_DMIC_A_1:
            dpga   = E_CHIP_DPGA_D;
            dpgaCh = 0;
            break;
        case E_AI_CH_ECHO_A_0:
            dpga   = E_CHIP_DPGA_E;
            dpgaCh = 0;
            break;
        case E_AI_CH_ECHO_A_1:
            dpga   = E_CHIP_DPGA_E;
            dpgaCh = 1;
            break;
        default:
            HAL_ERR(5836, "eAioDma %d nDmaCh %d eAiCh %d Fail !\n", eAioDma, nDmaCh, eAiCh);
            return 0;
    }
    if (bEn)
    {
        ret = HAL_AUDIO_DpgaSetGain(dpga, DPGA_MUTE_GAIN, dpgaCh);
    }
    else
    {
        ret = HAL_AUDIO_DpgaSetGain(dpga, g_nDpgaGain[dpga][dpgaCh], dpgaCh);
    }
    if (ret != 0)
    {
        HAL_ERR(5853, "eAioDma %d nDmaCh %d eAiCh %d Fail !\n", eAioDma, nDmaCh, eAiCh);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL bEn, MI_U8 nFading)
{
    int   ret = 0;
    MI_S8 dpgaCh;
    int   dpga;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            dpga   = E_CHIP_DPGA_A;
            dpgaCh = nDmaCh % 2;
            break;
        default:
            return 0;
    }
    ret |= HAL_AUDIO_DpgaSetGainFading(dpga, nFading, dpgaCh);
    if (bEn)
    {
        ret |= HAL_AUDIO_DpgaSetGain(dpga, DPGA_MUTE_GAIN, dpgaCh);
    }
    else
    {
        ret |= HAL_AUDIO_DpgaSetGain(dpga, g_nDpgaGain[dpga][dpgaCh], dpgaCh);
    }
    return ret;
}

int HAL_AUDIO_DirectSetDpgaGain(AI_CH_e eAiCh, AO_CH_e eAoCh, MI_S16 s16Gain)
{
    int ret;
    int dpgaCh;
    int dpga;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_C_0:
            switch (eAoCh)
            {
                case E_AO_CH_DAC_A_0:
                    dpga   = E_CHIP_DPGA_A;
                    dpgaCh = 0;
                    break;
                default:
                    HAL_ERR(5927, "eAiCh %d eAoCh %d s16Gain %d Fail !\n", eAiCh, eAoCh, s16Gain);
                    goto FAIL;
            }
            break;
        default:
            HAL_ERR(5935, "eAiCh %d eAoCh %d s16Gain %d Fail !\n", eAiCh, eAoCh, s16Gain);
            goto FAIL;
    }
    ret = HAL_AUDIO_DpgaSetGain(dpga, s16Gain, dpgaCh);
    if (ret != 0)
    {
        HAL_ERR(5945, "eAiCh %d eAoCh %d s16Gain %d Fail !\n", eAiCh, eAoCh, s16Gain);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_ConfigDigMicSampleRate(CHIP_AI_DMIC_e eChipDmic, MI_U32 nSampleRate)
{
    int       ret;
    AudRate_e eSampleRate;

    switch (nSampleRate)
    {
        case E_MHAL_AUDIO_RATE_8K:
            eSampleRate = E_AUD_RATE_8K;
            break;
        case E_MHAL_AUDIO_RATE_16K:
            eSampleRate = E_AUD_RATE_16K;
            break;
        case E_MHAL_AUDIO_RATE_32K:
            eSampleRate = E_AUD_RATE_32K;
            break;
        default:
            HAL_ERR(5973, "eChipDmic %d Fail !\n", eChipDmic);
            goto FAIL;
    }
    ret = HAL_AUDIO_DigMicSetRate(eChipDmic, eSampleRate);
    if (ret != 0)
    {
        HAL_ERR(5981, "eChipDmic %d eSampleRate %d Fail !\n", eChipDmic, eSampleRate);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_ConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, MI_U8 nChNum)
{
    if (nChNum != 0)
    {
        if (_HAL_AUDIO_ApiGetDtsValue(E_DMIC_DELAY_MODE))
        {
            _HAL_AUDIO_MSleep(_HAL_AUDIO_ApiGetDtsValue(E_DMIC_DELAY_MODE));
        }
    }
    return 0;
}

int HAL_AUDIO_ConfigSrcParam(AI_CH_e eAiCh, SrcParam_t *ptSrcParam)
{
    int       ret;
    AudRate_e eSampleRate;

    if (eAiCh != E_AI_CH_ECHO_A_0 && eAiCh != E_AI_CH_ECHO_A_1)
    {
        HAL_ERR(6020, "eAiCh %d Fail !\n", eAiCh);
        goto FAIL;
    }
    switch (ptSrcParam->nSampleRate)
    {
        case E_MHAL_AUDIO_RATE_8K:
            eSampleRate = E_AUD_RATE_8K;
            break;
        case E_MHAL_AUDIO_RATE_16K:
            eSampleRate = E_AUD_RATE_16K;
            break;
        case E_MHAL_AUDIO_RATE_32K:
            eSampleRate = E_AUD_RATE_32K;
            break;
        case E_MHAL_AUDIO_RATE_48K:
            eSampleRate = E_AUD_RATE_48K;
            break;
        default:
            HAL_ERR(6040, "eAiCh %d ptSrcParam->nSampleRate %d Fail !\n", eAiCh, ptSrcParam->nSampleRate);
            goto FAIL;
    }
    ret = HAL_AUDIO_SrcSetRate(eAiCh, eSampleRate);
    if (ret != 0)
    {
        HAL_ERR(6049, "eAiCh %d Fail !\n", eAiCh);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_AoIfMultiAttachAction(AO_CH_e eAoCh, MI_U8 nAttachCount)
{
    int ret;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
            if (nAttachCount == 0)
            {
                ret = HAL_AUDIO_SetMux(E_AUD_MUX_SDM_DINL, 0);
                if (ret != 0)
                {
                    HAL_ERR(6074, "eAoCh %d nAttachCount %d Fail !\n", eAoCh, nAttachCount);
                    goto FAIL;
                }
            }
            break;
        case E_AO_CH_DAC_B_0:
            if (nAttachCount == 0)
            {
                ret = HAL_AUDIO_SetMux(E_AUD_MUX_SDM_DINR, 0);
                if (ret != 0)
                {
                    HAL_ERR(6090, "eAoCh %d nAttachCount %d Fail !\n", eAoCh, nAttachCount);
                    goto FAIL;
                }
            }
            break;
        default:
            break;
    }
    return 0;

FAIL:
    return -1;
}

void HAL_AUDIO_SetI2SDriving(MI_U8 level)
{
}

int HAL_AUDIO_GetI2SDriving(void)
{
    return 0;
}

int HAL_AUDIO_GetAdcOutSel(AI_DEV_e m)
{
    switch (m)
    {
        case E_AI_DEV_ADC_A:
        case E_AI_DEV_ADC_B:
            return m;
        default:
            return -1;
    }
}

MI_U32 HAL_AUDIO_DmaGetRDMAHwAddr(CHIP_AIO_DMA_e m)
{
    MI_U16 hwAddr = 0;

    switch (m)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xB2, 0x0001, 0x0001);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xB2, 0x0001, 0);
            hwAddr = HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0xA8);
            break;
        default:
            break;
    }
    return hwAddr * DMA_WORD_BYTE_SIZE;
}

MI_U32 HAL_AUDIO_DmaGetWDMAHwAddr(CHIP_AIO_DMA_e m)
{
    MI_U16 hwAddr  = 0;
    MI_U16 dmaBase = 0;
    MI_U16 dmaBaseTmp;

    switch (m)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xB2, 0x0002, 0x0002);
            HAL_AUDIO_WriteReg(E_BACH_REG_BANK1, 0xB2, 0x0002, 0);
            hwAddr     = HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0xA6);
            dmaBase    = HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0x92) & 0x0FFF;
            dmaBaseTmp = HAL_AUDIO_ReadReg(E_BACH_REG_BANK1, 0x94) & 0x000F;
            dmaBase |= dmaBaseTmp << 12;
            break;
        default:
            break;
    }
    hwAddr -= dmaBase;
    return hwAddr * DMA_WORD_BYTE_SIZE;
}

void HAL_AUDIO_I2sGetStatus(CHIP_AIO_I2S_e eAioI2s, MHAL_AUDIO_DebugI2sConfig_t *stI2sConfig)
{
    stI2sConfig->bBckInv      = g_aI2sCfg[eAioI2s].bBckInv;
    stI2sConfig->bChannel     = g_aI2sCfg[eAioI2s].nChannelNum;
    stI2sConfig->bMsMode      = g_aI2sCfg[eAioI2s].eMsMode;
    stI2sConfig->bShortFF     = g_aI2sCfg[eAioI2s].nShortFF;
    stI2sConfig->bWckInv      = g_aI2sCfg[eAioI2s].bWsInv;
    stI2sConfig->enRate       = g_aI2sCfg[eAioI2s].eRate;
    stI2sConfig->u32AlignMode = g_aI2sCfg[eAioI2s].eFormat;
    stI2sConfig->u32Width     = g_aI2sCfg[eAioI2s].enI2sWidth;
    stI2sConfig->u32WireMode  = g_aI2sCfg[eAioI2s].eWireMode;
    stI2sConfig->u64MclkRate  = g_aI2sCfg[eAioI2s].eMck;
    stI2sConfig->bIsActive    = g_aI2sCfg[eAioI2s].bIsActive;
}

void HAL_AUDIO_TdmGetStatus(MHAL_AUDIO_DebugDtsConfig_t *stDtsConfig)
{
    stDtsConfig->bKeepAdcOn  = _HAL_AUDIO_ApiGetDtsValue(E_KEEP_ADC_POWER_ON);
    stDtsConfig->bKeepDacOn  = _HAL_AUDIO_ApiGetDtsValue(E_KEEP_DAC_POWER_ON);
    stDtsConfig->u64DmicBck  = _HAL_AUDIO_ApiGetDtsValue(E_DMIC_BCK_MODE) ? 10 : 12;
    stDtsConfig->u32Amic0Hpf = _HAL_AUDIO_ApiGetDtsValues(E_HPF_ADC1_LEVEL, 1);
}

void HAL_AUDIO_ClkGetStatus(MHAL_AUDIO_DebugClkConfig_t *stClkConfig)
{
    stClkConfig->u64AupllRate  = 47999999;
    stClkConfig->u64BachpllRate = 384000001;
}

int HAL_AUDIO_AdjustDmaSampleRate(CHIP_AIO_DMA_e eAioDma, MI_S32 s32SampleOffset, MI_U8 nPowerThr)
{
    MI_U32  nSampleRate;
    MI_U32  nTargetRate;
    MI_BOOL bEnable;
    int     ret;

    switch (g_audDmaParam[eAioDma].nSampleRate)
    {
        case E_AUD_RATE_8K:
            nSampleRate = 8000;
            break;
        case E_AUD_RATE_11K:
            nSampleRate = 11000;
            break;
        case E_AUD_RATE_12K:
            nSampleRate = 12000;
            break;
        case E_AUD_RATE_16K:
            nSampleRate = 16000;
            break;
        case E_AUD_RATE_22K:
            nSampleRate = 22000;
            break;
        case E_AUD_RATE_24K:
            nSampleRate = 24000;
            break;
        case E_AUD_RATE_32K:
            nSampleRate = 32000;
            break;
        case E_AUD_RATE_44K:
            nSampleRate = 44100;
            break;
        case E_AUD_RATE_48K:
            nSampleRate = 48000;
            break;
        case E_AUD_RATE_96K:
            nSampleRate = 96000;
            break;
        default:
            HAL_ERR(6245, "not supoort now \n");
            goto FAIL;
    }
    AUD_DBG(6248, "s32SampleOffset : %d , nPowerThr : %d \n", s32SampleOffset, nPowerThr);
    nTargetRate = nSampleRate + s32SampleOffset;
    if (nTargetRate == 0)
    {
        HAL_ERR(6251, "illegal parameter nSampleRate %d s32SampleOffset %d\n", nSampleRate, s32SampleOffset);
        goto FAIL;
    }
    ret = _HAL_AUDIO_SetFsTuningPowerThr(eAioDma, nPowerThr);
    if (ret != 0)
    {
        HAL_ERR(6260, "eAioDma %d nPowerThr %d Fail !\n", eAioDma, nPowerThr);
        goto FAIL;
    }
    ret = _HAL_AUDIO_SetFsTuningFreq(eAioDma, nSampleRate, nTargetRate);
    if (ret != 0)
    {
        HAL_ERR(6266, "eAioDma %d nOriginalRate %d nTargetRate %d Fail !\n", eAioDma, nSampleRate, nTargetRate);
        goto FAIL;
    }
    bEnable = (s32SampleOffset != 0) ? TRUE : FALSE;
    ret     = _HAL_AUDIO_FsTuningEnable(eAioDma, bEnable);
    if (ret != 0)
    {
        HAL_ERR(6279, "eAioDma %d bEnable %d Fail !\n", eAioDma, bEnable);
        goto FAIL;
    }
    return 0;

FAIL:
    return -1;
}

int HAL_AUDIO_DmaSetChannel(CHIP_AIO_DMA_e eAioDma, MI_U16 channel)
{
    return 0;
}

int HAL_AUDIO_DmaSetBitMode(CHIP_AIO_DMA_e eAioDma, MI_U16 bitWidth)
{
    return 0;
}

int HAL_AUDIO_AoPathSampleSet(MHAL_AO_IF_e eAoIf, CHIP_AIO_DMA_e eAioDma, MI_U32 nDeviceRate)
{
    return 0;
}

int HAL_AUDIO_AdjustSpeed(CHIP_AIO_DMA_e eAioDma, MI_S32 s32SampleOffset)
{
    return 0;
}

int HAL_AUDIO_SetDtsValue(const char *key, MI_U32 value)
{
    return HAL_AUDIO_ApiSetDtsValue(key, value);
}

void HAL_AUDIO_GainResume(void)
{
    MI_U16 i;

    for (i = 0; i < E_CHIP_AI_ADC_TOTAL; i++)
    {
        HAL_AUDIO_AiSetGain(i, g_nAnalogGain[i]);
    }
    for (i = 0; i < E_CHIP_DPGA_TOTAL; i++)
    {
        HAL_AUDIO_DpgaSetGain(i, g_nDpgaGain[i][0], 0);
        if (i != E_CHIP_DPGA_C && i != E_CHIP_DPGA_D)
        {
            HAL_AUDIO_DpgaSetGain(i, g_nDpgaGain[i][1], 1);
        }
    }
}
