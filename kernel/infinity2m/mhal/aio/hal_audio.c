#include "cam_os_wrapper.h"
#include "padmux.h"

#include "hal_audio_common.h"
#include "hal_audio_reg.h"
#include "hal_audio_types.h"
#include "hal_audio_api.h"
#include "hal_audio_config.h"
#include "hal_audio_pri_api.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define AUD_ERR(fmt, args...) CamOsPrintf("[AUDIO HAL]" fmt, ##args)

#define MIU_WORD_BYTE_SIZE    8
#define DMA_FIFO_LEVEL        8
#define DPGA_GAIN_MAX         34
#define DPGA_GAIN_MIN         -63
#define DPGA_GAIN_OFFSET_MAX  15
#define DPGA_GAIN_OFFSET_MIN  -16
#define DMIC_GAIN_MAX         4
#define DMIC_CHANNEL_NUM      4

extern int IS_MHAL_SUPPORT_ES_CODEC;
extern int MDrv_GPIO_PadGroupMode_Set(U32 u32PadMode);

BOOL HalAudAtopSwap(BOOL bEnable);
BOOL HalAudI2sSetTdmSlotConfig(AudI2s_e eI2s, U16 nSlotMsk, AudTdmChnMap_e eMap);
void HalAudDpgaCtrl(AudDpga_e eDpga, BOOL bEnable, BOOL bMute, BOOL bFade);
BOOL HalAudDpgaSetGainOffset(AudDpga_e eDpga, S8 gainRegValue, S8 ch);
BOOL HalAudCfgI2sIfPrivateCb(void *pPriData);
BOOL HalAudPriTemplateFp(S32 temp);

static S32 _gaPadMuxMode[AUD_PAD_MUX_NUM];
static BOOL _gbAdcActive = FALSE;
static BOOL _gbDacActive = FALSE;
static BOOL _gbAtopStatus[AUD_ATOP_NUM];
static BOOL _gbI2sRxActive;
static BOOL _gbI2sTxActive;
static BOOL _gbI2sKeepClk;
static U8 _gnI2sRxTdmChSwap = 0;
static U8 _gnI2sTxTdmChSwap = 0;
static AoAmpCb _HalAudAoAmpCb;
static AudRate_e _geDmicSmpRat = AUD_RATE_NULL;
static S8 _gnDmicGain = -1;

static void _uDelay(U32 u32MicroSeconds)
{
    CamOsUsDelay(u32MicroSeconds);
}

static void _mSleep(U32 u32MilliSeconds)
{
    CamOsMsSleep(u32MilliSeconds);
}

static BOOL _HalAudAtopSwitch(AudAtopPath_e ePath, BOOL bEnable);

static void _HalAudAtopInit(void)
{
    HalBachWriteRegByte(0x00103400, 0xFF, 0x14);
    HalBachWriteRegByte(0x00103401, 0xFF, 0x0A);
    HalBachWriteRegByte(0x00103402, 0xFF, 0x30);
    HalBachWriteRegByte(0x00103403, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103404, 0xFF, 0x80);
    HalBachWriteRegByte(0x00103405, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103406, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103407, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103408, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103409, 0xFF, 0x00);
    HalBachWriteRegByte(0x0010340A, 0xFF, 0x77);
    HalBachWriteRegByte(0x0010340B, 0xFF, 0x00);
    HalBachWriteRegByte(0x0010340C, 0xFF, 0x77);
    HalBachWriteRegByte(0x0010340D, 0xFF, 0x00);
    HalBachWriteRegByte(0x0010340E, 0xFF, 0x00);
    HalBachWriteRegByte(0x0010340F, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103410, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103411, 0xFF, 0x30);
    HalBachWriteRegByte(0x00103424, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103425, 0xFF, 0x00);

    _HalAudAtopSwitch(AUD_ADC_LINEIN, FALSE);
    _HalAudAtopSwitch(AUD_ADC_MICIN, FALSE);
    _HalAudAtopSwitch(AUD_DAC_LINEOUT, FALSE);

    HalAudAtopSetAdcMux(AUD_ADC_SEL_LINEIN);
}

static void _HalAudDmicRegInit(void)
{
    HalBachWriteRegByte(0x0015040C, 0xFF, 0x00);
    HalBachWriteRegByte(0x0015040D, 0xFF, 0x80);
    HalBachWriteRegByte(0x0015040C, 0xFF, 0x00);
    HalBachWriteRegByte(0x0015040D, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150402, 0xFF, 0x21);
    HalBachWriteRegByte(0x00150403, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150406, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150407, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150408, 0xFF, 0x0A);
    HalBachWriteRegByte(0x00150409, 0xFF, 0x00);
    HalBachWriteRegByte(0x0015040C, 0xFF, 0x1F);
    HalBachWriteRegByte(0x0015040D, 0xFF, 0x01);
    HalBachWriteRegByte(0x00150420, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150421, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150422, 0xFF, 0x01);
    HalBachWriteRegByte(0x00150423, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150424, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150425, 0xFF, 0x80);
    HalBachWriteRegByte(0x00150426, 0xFF, 0x01);
    HalBachWriteRegByte(0x00150427, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150428, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150429, 0xFF, 0x80);
    HalBachWriteRegByte(0x00150440, 0xFF, 0x01);
    HalBachWriteRegByte(0x00150441, 0xFF, 0x00);
    HalBachWriteRegByte(0x0015039E, 0xFF, 0x00);
    HalBachWriteRegByte(0x0015039F, 0xFF, 0x00);
}

static void _HalAudSysInit(void)
{
    _HalAudAtopInit();

    HalBachWriteRegByte(0x00150200, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150201, 0xFF, 0x40);
    HalBachWriteRegByte(0x00150200, 0xFF, 0xFF);
    HalBachWriteRegByte(0x00150201, 0xFF, 0x89);
    HalBachWriteRegByte(0x00150202, 0xFF, 0x88);
    HalBachWriteRegByte(0x00150203, 0xFF, 0xFF);
    HalBachWriteRegByte(0x00150204, 0xFF, 0x03);
    HalBachWriteRegByte(0x00150205, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150206, 0xFF, 0xB4);
    HalBachWriteRegByte(0x00150207, 0xFF, 0x19);
    HalBachWriteRegByte(0x00150208, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150209, 0xFF, 0xF0);
    HalBachWriteRegByte(0x0015020A, 0xFF, 0x00);
    HalBachWriteRegByte(0x0015020B, 0xFF, 0x80);
    HalBachWriteRegByte(0x0015020C, 0xFF, 0x9A);
    HalBachWriteRegByte(0x0015020D, 0xFF, 0xC0);
    HalBachWriteRegByte(0x0015020E, 0xFF, 0x5A);
    HalBachWriteRegByte(0x0015020F, 0xFF, 0x55);
    HalBachWriteRegByte(0x00150212, 0xFF, 0x09);
    HalBachWriteRegByte(0x00150213, 0xFF, 0x02);
    HalBachWriteRegByte(0x00150214, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150215, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150216, 0xFF, 0x7D);
    HalBachWriteRegByte(0x00150217, 0xFF, 0x00);
    HalBachWriteRegByte(0x0015023A, 0xFF, 0x1D);
    HalBachWriteRegByte(0x0015023B, 0xFF, 0x02);
    HalBachWriteRegByte(0x0015023A, 0xFF, 0x00);
    HalBachWriteRegByte(0x0015023B, 0xFF, 0x00);
    HalBachWriteRegByte(0x0015031C, 0xFF, 0x03);
    HalBachWriteRegByte(0x0015031D, 0xFF, 0x00);
    HalBachWriteRegByte(0x0015032C, 0xFF, 0x03);
    HalBachWriteRegByte(0x0015031D, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150226, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150227, 0xFF, 0xD4);
    HalBachWriteRegByte(0x00150248, 0xFF, 0x07);
    HalBachWriteRegByte(0x00150249, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150250, 0xFF, 0x07);
    HalBachWriteRegByte(0x00150280, 0x80, 0x80);
    HalBachWriteRegByte(0x001502EE, 0xFF, 0x00);

    _HalAudDmicRegInit();
}

static BOOL _HalAudDmaFirstInit(void)
{
    HalBachWriteReg(BACH_REG_BANK1, 0x88, 0xFFFF, 0);
    HalBachWriteReg(BACH_REG_BANK1, 0x98, 0xFFFF, 0);

    HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0001, 0x0001);
    HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0001, 0);

    HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0014, 0x0014);

    return TRUE;
}

static BOOL _HalAudDmaWrMchInit(void)
{
    HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x8000, 0);
    HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x0010, 0);
    HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x0001, 0x0001);

    return TRUE;
}

static void _HalAudDpgaInit(void)
{
    U8 i;

    for (i = 0; i < AUD_DPGA_NUM; i++)
    {
        HalAudDpgaCtrl(i, TRUE, TRUE, TRUE);
    }
}

static void _HalAudPadMuxInit(void)
{
    _gbI2sRxActive = FALSE;
    _gbI2sTxActive = FALSE;

    HalAudSetPadMux(AUD_PAD_MUX_DMIC, FALSE);
    HalAudSetPadMux(AUD_PAD_MUX_I2S_TX, FALSE);
    HalAudSetPadMux(AUD_PAD_MUX_I2S_RX, FALSE);
}

static BOOL _HalAudIntEnable(void)
{
    HalBachWriteReg(BACH_REG_BANK2, 0x0E, 0x0002, 0x0002);

    return TRUE;
}

static void _HalAudAtopAdc(BOOL bEnable)
{
    HalBachWriteReg(BACH_REG_BANK4, 0x06, 0x002D, bEnable ? 0 : 0x0025);
}

static void _HalAudAtopEnableRef(BOOL bEnable)
{
    U16 nMask = 0x1800;

    if (bEnable)
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x06, nMask, 0);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x06, nMask, nMask);
    }
}

static BOOL _HalAudAtopSwitch(AudAtopPath_e ePath, BOOL bEnable)
{
    switch (ePath)
    {
        case AUD_ADC_LINEIN:
            if (bEnable)
            {
                _HalAudAtopAdc(TRUE);
                _mSleep(50);
                _gbAdcActive = TRUE;
                _gbAtopStatus[AUD_ADC_LINEIN] = TRUE;
            }
            else
            {
                _HalAudAtopAdc(FALSE);
                _gbAdcActive = FALSE;
                _gbAtopStatus[AUD_ADC_LINEIN] = FALSE;
            }
            break;

        case AUD_ADC_MICIN:
            if (bEnable)
            {
                _HalAudAtopAdc(TRUE);
                HalBachWriteReg(BACH_REG_BANK4, 0x06, 0x0180, 0);
                _mSleep(50);
                _gbAdcActive = TRUE;
                _gbAtopStatus[AUD_ADC_MICIN] = TRUE;
            }
            else
            {
                _HalAudAtopAdc(FALSE);
                HalBachWriteReg(BACH_REG_BANK4, 0x06, 0x0180, 0x0180);
                _gbAdcActive = FALSE;
                _gbAtopStatus[AUD_ADC_MICIN] = FALSE;
            }
            break;

        case AUD_DAC_LINEOUT:
            if (bEnable)
            {
                HalBachWriteReg(BACH_REG_BANK4, 0x06, 0x0652, 0);
                _gbAtopStatus[AUD_DAC_LINEOUT] = TRUE;
                _gbDacActive = TRUE;
                _mSleep(10);
                _HalAudAoAmpCb(TRUE);
            }
            else
            {
                _HalAudAoAmpCb(FALSE);
                HalBachWriteReg(BACH_REG_BANK4, 0x06, 0x0652, 0x0652);
                _gbAtopStatus[AUD_DAC_LINEOUT] = FALSE;
                _gbDacActive = FALSE;
            }
            break;

        default:
            AUD_ERR("Function - %s # %d - ePath = %d, error !] \n", __FUNCTION__, 362, ePath);
            return FALSE;
    }

    return TRUE;
}

static BOOL _HalAudDmaReInit(AudDmaChn_e eDmaChannel)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x2000, 0);
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x4000, 0x4000);
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x4000, 0);
            break;

        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x2000, 0);
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x4000, 0x4000);
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x4000, 0);
            break;

        default:
            AUD_ERR("Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 386, eDmaChannel);
            return FALSE;
    }

    return TRUE;
}

static BOOL _HalAudDmaRdIntEnable(AudDmaChn_e eDmaChannel, BOOL bUnderrun, BOOL bEmpty)
{
    U16 nConfigValue;

    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x80);
            break;

        default:
            return FALSE;
    }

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

    HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x2400, nConfigValue);

    return TRUE;
}

static BOOL _HalAudDmaWrIntEnable(AudDmaChn_e eDmaChannel, BOOL bOverrun, BOOL bFull)
{
    U16 nConfigValue;

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x80);
            break;

        default:
            return FALSE;
    }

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

    HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x4800, nConfigValue);

    return TRUE;
}

static BOOL _HalAudDmaGetRdInt(AudDmaChn_e eDmaChannel, BOOL *bUnderrun, BOOL *bEmpty)
{
    U16 nConfigValue;

    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x80);
            break;

        default:
            return FALSE;
    }

    if (nConfigValue & 0x0400)
    {
        *bEmpty = TRUE;
    }
    else
    {
        *bEmpty = FALSE;
    }

    if (nConfigValue & 0x2000)
    {
        *bUnderrun = TRUE;
    }
    else
    {
        *bUnderrun = FALSE;
    }

    return TRUE;
}

static BOOL _HalAudDmaGetWrInt(AudDmaChn_e eDmaChannel, BOOL *bOverrun, BOOL *bFull)
{
    U16 nConfigValue;

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x80);
            break;

        default:
            return FALSE;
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

    return TRUE;
}

static BOOL _HalAudDmaRdGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbUnderrun, BOOL *pbEmtpy, BOOL *pbLocalEmpty)
{
    U16 nConfigValue;

    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x90);
            break;

        default:
            return FALSE;
    }

    *pbUnderrun = (nConfigValue & 0x0004) ? TRUE : FALSE;
    *pbEmtpy = (nConfigValue & 0x0010) ? TRUE : FALSE;
    *pbLocalEmpty = (nConfigValue & 0x0080) ? TRUE : FALSE;

    return TRUE;
}

static BOOL _HalAudDmaWrGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbOverrun, BOOL *pbFull, BOOL *pbLocalFull)
{
    U16 nConfigValue;

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x90);
            break;

        default:
            return FALSE;
    }

    *pbOverrun = (nConfigValue & 0x0002) ? TRUE : FALSE;
    *pbFull = (nConfigValue & 0x0020) ? TRUE : FALSE;
    *pbLocalFull = (nConfigValue & 0x0040) ? TRUE : FALSE;

    return TRUE;
}

static U32 _HalAudDmaGetRawMiuUnitLevelCnt(AudDmaChn_e eDmaChannel)
{
    U16 nConfigValue = 0;

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x9E);
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x1000, 0);
            break;

        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x8E);
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x1000, 0);
            break;

        default:
            AUD_ERR("HalAudioDmaGetLevelCnt - ERROR bank default case! [%s ## %d] \n", __FUNCTION__, 620);
            return 0;
    }

    return nConfigValue;
}

static inline BOOL _HalAudDmaGetMchSelConfigValue(AudMchChBind_e eMchChBind, AudMchSel_e eMchSel, U16 *nChSel)
{
    switch (eMchSel)
    {
        case AUD_MCH_SEL_NULL:
            *nChSel = 0;
            break;

        case AUD_MCH_SEL_DMIC:
            if (eMchChBind == AUD_MCH_CH_BIND_4567)
            {
                *nChSel = 0;
            }
            else
            {
                *nChSel = 0;
            }
            break;

        case AUD_MCH_SEL_ADC:
            if (eMchChBind == AUD_MCH_CH_BIND_4567)
            {
                AUD_ERR("Function - %s # %d - eMchChBind = %d, eMchSel = %d, error !] \n", __FUNCTION__, 654, eMchChBind, eMchSel);
                return FALSE;
            }
            *nChSel = 1;
            break;

        case AUD_MCH_SEL_I2S_RX:
            if (eMchChBind == AUD_MCH_CH_BIND_4567)
            {
                *nChSel = 1;
            }
            else
            {
                *nChSel = 2;
            }
            break;

        case AUD_MCH_SEL_SRC:
            if (eMchChBind == AUD_MCH_CH_BIND_4567)
            {
                AUD_ERR("Function - %s # %d - eMchChBind = %d, eMchSel = %d, error !] \n", __FUNCTION__, 683, eMchChBind, eMchSel);
                return FALSE;
            }
            *nChSel = 3;
            break;

        default:
            AUD_ERR("Function - %s # %d - eMchSel = %d, error !] \n", __FUNCTION__, 705, eMchSel);
            return FALSE;
    }

    return TRUE;
}

static void _HalAudDpgaCalGain(S8 s8Gain, U8 *pU8GainIdx)
{
    if (s8Gain > DPGA_GAIN_MAX)
    {
        s8Gain = DPGA_GAIN_MAX;
    }

    if (s8Gain < DPGA_GAIN_MIN)
    {
        *pU8GainIdx = 0x7F;
    }
    else
    {
        *pU8GainIdx = s8Gain * (-2);
    }
}

void HalAudMainInit(void)
{
    _HalAudSysInit();
    _HalAudDmaFirstInit();
    _HalAudDmaWrMchInit();
    _HalAudDpgaInit();
    _HalAudPadMuxInit();
    _HalAudIntEnable();
}

void HalAudSetAoAmpCb(AoAmpCb cb)
{
    _HalAudAoAmpCb = cb;
}

BOOL HalAudSetMux(AudMux_e eMux, U8 nChoice)
{
    switch (eMux)
    {
        case AUD_MUX_MMC1:
            HalBachWriteReg(BACH_REG_BANK1, 0x06, 0x0020, (nChoice ? 0x0020 : 0));
            break;

        case AUD_MUX_DMAWR1:
            HalBachWriteReg(BACH_REG_BANK2, 0x1C, 0x0002, (nChoice ? 0x0002 : 0));
            break;

        case AUD_MUX_DMAWR1_MCH:
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x0002, (nChoice ? 0x0002 : 0));
            break;

        case AUD_MUX_I2S_TX:
            if (nChoice > 2)
            {
                AUD_ERR("Function - %s # %d - nChoice = %d, error !] \n", __FUNCTION__, 760, nChoice);
                return FALSE;
            }
            HalBachWriteReg(BACH_REG_BANK2, 0x2C, 0x000C, nChoice << 2);
            break;

        case AUD_MUX_AMIC_DMIC:
            HalBachWriteReg(BACH_REG_BANK2, 0x3C, 0x8000, (nChoice ? 0x8000 : 0));
            break;

        case AUD_MUX_DAAD_LOOP:
            HalBachWriteReg(BACH_REG_BANK1, 0x3C, 0x0080, (nChoice ? 0x0080 : 0));
            break;

        default:
            AUD_ERR("Function - %s # %d - eMux = %d, error !] \n", __FUNCTION__, 775, eMux);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudSetPadMux(AudPadMux_e PadMux, BOOL bEnable)
{
    U16 nConfigValue;
    S32 nPadMuxMode;
    S32 nPadGroup;

    switch (PadMux)
    {
        case AUD_PAD_MUX_I2S_RX:
            nConfigValue = HalBachReadReg2Byte(0x00101E1E);
            if (bEnable)
            {
                nPadMuxMode = _gaPadMuxMode[AUD_PAD_MUX_I2S_RX];
                if (IS_MHAL_SUPPORT_ES_CODEC)
                {
                    switch (nPadMuxMode)
                    {
                        case 1:
                            nPadGroup = PINMUX_FOR_I2S_MODE_1;
                            break;
                        case 2:
                            nPadGroup = PINMUX_FOR_I2S_MODE_2;
                            break;
                        case 3:
                            nPadGroup = PINMUX_FOR_I2S_MODE_3;
                            break;
                        default:
                            nPadGroup = 0xFF;
                            break;
                    }
                    MDrv_GPIO_PadGroupMode_Set(nPadGroup);
                }
                _gbI2sRxActive = TRUE;
                nConfigValue &= ~(0x0003 << 12);
                nConfigValue |= (nPadMuxMode << 12);
                HalBachWriteReg2Byte(0x00101E1E, 0xFFFF, nConfigValue);
            }
            else
            {
                _gbI2sRxActive = FALSE;
                if (!_gbI2sKeepClk && !_gbI2sTxActive)
                {
                    nConfigValue &= ~(0x0003 << 12);
                    HalBachWriteReg2Byte(0x00101E1E, 0xFFFF, nConfigValue);
                }
            }
            break;

        case AUD_PAD_MUX_I2S_TX:
            nConfigValue = HalBachReadReg2Byte(0x00101E1E);
            if (bEnable)
            {
                nPadMuxMode = _gaPadMuxMode[AUD_PAD_MUX_I2S_TX];
                if (IS_MHAL_SUPPORT_ES_CODEC)
                {
                    switch (nPadMuxMode)
                    {
                        case 1:
                            nPadGroup = PINMUX_FOR_I2S_MODE_1;
                            break;
                        case 2:
                            nPadGroup = PINMUX_FOR_I2S_MODE_2;
                            break;
                        case 3:
                            nPadGroup = PINMUX_FOR_I2S_MODE_3;
                            break;
                        default:
                            nPadGroup = 0xFF;
                            break;
                    }
                    MDrv_GPIO_PadGroupMode_Set(nPadGroup);
                }
                _gbI2sTxActive = TRUE;
                nConfigValue &= ~(0x0003 << 12);
                nConfigValue |= (nPadMuxMode << 12);
                HalBachWriteReg2Byte(0x00101E1E, 0xFFFF, nConfigValue);
            }
            else
            {
                _gbI2sTxActive = FALSE;
                if (!_gbI2sKeepClk && !_gbI2sRxActive)
                {
                    nConfigValue &= ~(0x0003 << 12);
                    HalBachWriteReg2Byte(0x00101E1E, 0xFFFF, nConfigValue);
                }
            }
            break;

        case AUD_PAD_MUX_DMIC:
            nConfigValue = HalBachReadReg2Byte(0x00101E1E);
            nPadMuxMode = _gaPadMuxMode[AUD_PAD_MUX_DMIC] << 8;
            if (bEnable)
            {
                nConfigValue |= nPadMuxMode;
            }
            else
            {
                nConfigValue &= ~nPadMuxMode;
            }
            HalBachWriteReg2Byte(0x00101E1E, 0xFFFF, nConfigValue);
            break;

        default:
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudSrcSetRate(AudRate_e eRate)
{
    switch (eRate)
    {
        case AUD_RATE_8K:
            HalBachWriteReg(BACH_REG_BANK1, 0x02, 0xC000, 0);
            break;

        case AUD_RATE_16K:
            HalBachWriteReg(BACH_REG_BANK1, 0x02, 0xC000, 0x4000);
            break;

        case AUD_RATE_32K:
            HalBachWriteReg(BACH_REG_BANK1, 0x02, 0xC000, 0x8000);
            break;

        case AUD_RATE_48K:
            HalBachWriteReg(BACH_REG_BANK1, 0x02, 0xC000, 0xC000);
            break;

        default:
            AUD_ERR("HalAudSrcSetRate - ERROR SRC Sample Rate errors [%s ## %d] \n", __FUNCTION__, 922);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudAtopOpen(AudAtopPath_e ePath)
{
    if (ePath >= AUD_ATOP_NUM)
    {
        AUD_ERR("Function - %s # %d - ePath = %d, error !] \n", __FUNCTION__, 934, ePath);
        return FALSE;
    }

    if (!_gbAdcActive && !_gbDacActive)
    {
        _HalAudAtopEnableRef(TRUE);
    }

    switch (ePath)
    {
        case AUD_ADC_LINEIN:
            if (_gbAtopStatus[AUD_ADC_MICIN] == TRUE)
            {
                AUD_ERR("Function - %s # %d - Can't switch to ePath %d when AUD_ADC_MICIN is active, error !] \n", __FUNCTION__, 949, ePath);
                return FALSE;
            }
            break;

        case AUD_ADC_MICIN:
            if (_gbAtopStatus[AUD_ADC_LINEIN] == TRUE)
            {
                AUD_ERR("Function - %s # %d - Can't switch to ePath %d when AUD_ADC_LINEIN is active, error !] \n", __FUNCTION__, 958, ePath);
                return FALSE;
            }
            break;

        case AUD_DAC_LINEOUT:
            break;

        default:
            AUD_ERR("Function - %s # %d - ePath = %d, error !] \n", __FUNCTION__, 968, ePath);
            return FALSE;
    }

    if (!_gbAtopStatus[ePath])
    {
        _HalAudAtopSwitch(ePath, TRUE);
    }
    else
    {
        AUD_ERR("Function - %s # %d - ePath %d has been opened before, error !] \n", __FUNCTION__, 978, ePath);
    }

    return TRUE;
}

BOOL HalAudAtopClose(AudAtopPath_e ePath)
{
    if (ePath >= AUD_ATOP_NUM)
    {
        AUD_ERR("Function - %s # %d - ePath = %d, error !] \n", __FUNCTION__, 989, ePath);
        return FALSE;
    }

    switch (ePath)
    {
        case AUD_ADC_LINEIN:
            if (_gbAtopStatus[AUD_ADC_LINEIN])
                _HalAudAtopSwitch(AUD_ADC_LINEIN, FALSE);
            break;

        case AUD_ADC_MICIN:
            if (_gbAtopStatus[AUD_ADC_MICIN])
                _HalAudAtopSwitch(AUD_ADC_MICIN, FALSE);
            break;

        case AUD_DAC_LINEOUT:
            if (_gbAtopStatus[AUD_DAC_LINEOUT])
                _HalAudAtopSwitch(AUD_DAC_LINEOUT, FALSE);
            break;

        default:
            return FALSE;
    }

    if (!_gbAdcActive && !_gbDacActive)
    {
        _HalAudAtopEnableRef(FALSE);
    }

    return TRUE;
}

BOOL HalAudAtopMicAmpGain(U16 nSel, S8 ch)
{
    U16 nRegMsk, nPos, nPos_ext, nGain;

    if (ch == 0)
    {
        nRegMsk = 0x100C;
        nPos = 2;
        nPos_ext = 12;
    }
    else if (ch == 1)
    {
        nRegMsk = 0x2030;
        nPos = 4;
        nPos_ext = 13;
    }
    else
    {
        AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
        return FALSE;
    }

    if (nSel > 5)
    {
        AUD_ERR("Function - %s # %d - Gain nSel = %d not Support, error !] \n", __FUNCTION__, 1046, nSel);
        return FALSE;
    }

    if (nSel <= 1)
    {
        nGain = (1 << nPos_ext) | (nSel << nPos);
    }
    else
    {
        nGain = (nSel - 2) << nPos;
    }

    HalBachWriteReg(BACH_REG_BANK4, 0x10, nRegMsk, nGain);

    return TRUE;
}

BOOL HalAudAtopSetAdcGain(AudAdcSel_e eAdcSel, U16 nSel, S8 ch)
{
    U16 nRegMsk, nPos, nRegMsk_ext;

    if (ch == 0)
    {
        nRegMsk_ext = 0x0001;
        nRegMsk = 0x0007;
        nPos = 0;
    }
    else if (ch == 1)
    {
        nRegMsk_ext = 0x0002;
        nRegMsk = 0x0070;
        nPos = 4;
    }
    else
    {
        AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
        return FALSE;
    }

    if (nSel > 9)
    {
        AUD_ERR("AtopAdcGain - ERROR!! Level too large [%s ## %d] \n", __FUNCTION__, 1088);
        return FALSE;
    }

    if (nSel > 7)
    {
        nSel = nSel - 2;
        HalBachWriteReg(BACH_REG_BANK4, 0x10, nRegMsk_ext, nRegMsk_ext);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x10, nRegMsk_ext, 0);
        if (nSel == 2)
        {
            nSel = 0;
        }
        else if (nSel < 2)
        {
            nSel = nSel + 1;
        }
    }

    HalBachWriteReg(BACH_REG_BANK4, 0x0C, nRegMsk, nSel << nPos);

    return TRUE;
}

BOOL HalAudAtopSetAdcMux(AudAdcSel_e eAdcSel)
{
    switch (eAdcSel)
    {
        case AUD_ADC_SEL_LINEIN:
            HalBachWriteReg(BACH_REG_BANK4, 0x0A, 0x00FF, 0);
            break;

        case AUD_ADC_SEL_MICIN:
            HalBachWriteReg(BACH_REG_BANK4, 0x0A, 0x00FF, 0x0077);
            break;

        default:
            AUD_ERR("Function - %s # %d - eAdcPath = %d, error !] \n", __FUNCTION__, 1128, eAdcSel);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudAtopSwap(BOOL bEnable)
{
    if (bEnable)
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x24, 0x0001, 0x0001);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x24, 0x0001, ~0x0001);
    }

    return TRUE;
}

BOOL HalAudI2sSaveRxTdmWsPgm(BOOL bEnable)
{
    return TRUE;
}

BOOL HalAudI2sSaveRxTdmWsWidth(U8 nWsWidth)
{
    return TRUE;
}

BOOL HalAudI2sSaveRxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4)
{
    _gnI2sRxTdmChSwap = 0;

    if (nSwap_0_2)
    {
        _gnI2sRxTdmChSwap |= 0x1;
    }

    if (nSwap_0_4)
    {
        _gnI2sRxTdmChSwap |= 0x2;
    }

    return TRUE;
}

BOOL HalAudI2sSaveTxTdmWsPgm(BOOL bEnable)
{
    return TRUE;
}

BOOL HalAudI2sSaveTxTdmWsWidth(U8 nWsWidth)
{
    return TRUE;
}

BOOL HalAudI2sSaveTxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4)
{
    _gnI2sTxTdmChSwap = 0;

    if (nSwap_0_2)
    {
        _gnI2sTxTdmChSwap |= 0x1;
    }

    if (nSwap_0_4)
    {
        _gnI2sTxTdmChSwap |= 0x2;
    }

    return TRUE;
}

BOOL HalAudI2sSaveTxTdmActiveSlot(U8 nActiveSlot)
{
    return TRUE;
}

BOOL HalAudI2sSetTdmDetails(AudI2s_e eI2s)
{
    return TRUE;
}

BOOL HalAudI2sSetKeepClk(BOOL bEnable)
{
    _gbI2sKeepClk = bEnable;

    return TRUE;
}

BOOL HalAudI2sSetRate(AudI2s_e eI2s, AudRate_e eRate)
{
    switch (eRate)
    {
        case AUD_RATE_8K:
            HalBachWriteReg(BACH_REG_BANK2, 0x2C, 0x0003, 0);
            break;

        case AUD_RATE_16K:
            HalBachWriteReg(BACH_REG_BANK2, 0x2C, 0x0003, 1);
            break;

        case AUD_RATE_32K:
            HalBachWriteReg(BACH_REG_BANK2, 0x2C, 0x0003, 2);
            break;

        case AUD_RATE_48K:
            HalBachWriteReg(BACH_REG_BANK2, 0x2C, 0x0003, 3);
            break;

        default:
            AUD_ERR("HalAudI2sSetRate - ERROR I2S-Tx Sample Rate errors [%s ## %d] \n", __FUNCTION__, 1253);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudI2sSetTdmMode(AudI2s_e eI2s, AudI2sMode_e eMode)
{
    U16 nSel;

    switch (eMode)
    {
        case AUD_I2S_MODE_I2S:
            nSel = 0;
            break;

        case AUD_I2S_MODE_TDM:
            nSel = 1;
            break;

        default:
            return FALSE;
    }

    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
        case AUD_I2S_CODEC_TX:
            break;

        default:
            AUD_ERR("Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 1283, eI2s);
            return FALSE;
    }

    if (nSel)
    {
        AUD_ERR("Function - %s # %d - I2S can't be TDM mode !] \n", __FUNCTION__, 1289);
        return FALSE;
    }

    return TRUE;
}

BOOL HalAudI2sSetMsMode(AudI2s_e eI2s, AudI2sMsMode_e eMsMode)
{
    U16 nSel;

    switch (eMsMode)
    {
        case AUD_I2S_MSMODE_MASTER:
            nSel = 0;
            break;

        case AUD_I2S_MSMODE_SLAVE:
            nSel = 1;
            break;

        default:
            return FALSE;
    }

    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
        case AUD_I2S_CODEC_TX:
            break;

        default:
            AUD_ERR("Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 1320, eI2s);
            return FALSE;
    }

    if (nSel)
    {
        AUD_ERR("Function - %s # %d - I2S can't be slave !] \n", __FUNCTION__, 1326);
        return FALSE;
    }

    return TRUE;
}

BOOL HalAudI2sSetFmt(AudI2s_e eI2s, AudI2sFmt_e eFmt)
{
    U16 nSel;

    switch (eFmt)
    {
        case AUD_I2S_FMT_I2S:
            nSel = 0;
            break;

        case AUD_I2S_FMT_LEFT_JUSTIFY:
            nSel = 1;
            break;

        default:
            return FALSE;
    }

    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
            HalBachWriteReg(BACH_REG_BANK1, 0x24, 0x4000, (nSel ? 0x4000 : 0));
            break;

        case AUD_I2S_CODEC_TX:
            HalBachWriteReg(BACH_REG_BANK1, 0x26, 0x4000, (nSel ? 0x4000 : 0));
            break;

        default:
            AUD_ERR("Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 1361, eI2s);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudI2sSetWidth(AudI2s_e eI2s, AudBitWidth_e eWidth)
{
    U16 nSel;

    switch (eWidth)
    {
        case AUD_BITWIDTH_16:
            nSel = 0;
            break;

        case AUD_BITWIDTH_32:
            nSel = 1;
            break;

        default:
            return FALSE;
    }

    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
        case AUD_I2S_CODEC_TX:
            break;

        default:
            AUD_ERR("Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 1393, eI2s);
            return FALSE;
    }

    if (nSel)
    {
        AUD_ERR("Function - %s # %d - I2S can't be 32Bits !] \n", __FUNCTION__, 1399);
        return FALSE;
    }

    return TRUE;
}

BOOL HalAudI2sSetChannel(AudI2s_e eI2s, U16 nChannel)
{
    if (nChannel != 2)
    {
        AUD_ERR("Function - %s # %d - I2S is always 2 channel, nChannel = %d, error !] \n", __FUNCTION__, 1412, nChannel);
        return FALSE;
    }

    return TRUE;
}

BOOL HalAudI2sSetWireMode(AudI2s_e eI2s, AudWireMode_e eWireMode)
{
    if (eWireMode == AUD_I2S_WIRE_6)
    {
        AUD_ERR("Function - %s # %d - I2S is always 4 wire, eWireMode = %d, error !] \n", __FUNCTION__, 1424, eWireMode);
    }

    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
        case AUD_I2S_CODEC_TX:
            break;

        default:
            AUD_ERR("Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 1434, eI2s);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudI2sSetTdmSlotConfig(AudI2s_e eI2s, U16 nSlotMsk, AudTdmChnMap_e eMap)
{
    return TRUE;
}

BOOL HalAudI2sEnableMck(AudI2s_e eI2s, BOOL bEnable)
{
    return TRUE;
}

BOOL HalAudI2sSetMck(AudI2s_e eI2s, AudI2sMck_e MckMux)
{
    return TRUE;
}

BOOL HalAudI2sEnable(AudI2s_e eI2s, BOOL bEnable)
{
    return TRUE;
}

BOOL HalAudDmaSetRate(AudDmaChn_e eDmaChannel, AudRate_e eRate)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            switch (eRate)
            {
                case AUD_RATE_8K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0300, 0);
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0C00, 0);
                    break;

                case AUD_RATE_16K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0300, 0x0100);
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0C00, 0x0400);
                    break;

                case AUD_RATE_32K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0300, 0x0200);
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0C00, 0x0800);
                    break;

                case AUD_RATE_48K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0300, 0x0300);
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0C00, 0x0C00);
                    break;

                default:
                    AUD_ERR("Function - %s # %d - AUD_DMA_WRITER1 eRate = %d, error !] \n", __FUNCTION__, 1516, eRate);
                    return FALSE;
            }

            if (eRate == AUD_RATE_48K)
            {
                HalAudDpgaSetGainOffset(AUD_DPGA_ADC, -1, 0);
                HalAudDpgaSetGainOffset(AUD_DPGA_AEC1, -1, 1);
            }
            else
            {
                HalAudDpgaSetGainOffset(AUD_DPGA_ADC, -4, 0);
                HalAudDpgaSetGainOffset(AUD_DPGA_AEC1, -4, 1);
            }
            break;

        case AUD_DMA_READER1:
            switch (eRate)
            {
                case AUD_RATE_8K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x00F0, 0);
                    break;

                case AUD_RATE_11K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x00F0, 0x0010);
                    break;

                case AUD_RATE_12K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x00F0, 0x0020);
                    break;

                case AUD_RATE_16K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x00F0, 0x0030);
                    break;

                case AUD_RATE_22K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x00F0, 0x0040);
                    break;

                case AUD_RATE_24K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x00F0, 0x0050);
                    break;

                case AUD_RATE_32K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x00F0, 0x0060);
                    break;

                case AUD_RATE_44K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x00F0, 0x0070);
                    break;

                case AUD_RATE_48K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x00F0, 0x0080);
                    break;

                default:
                    AUD_ERR("Function - %s # %d - AUD_DMA_READER1 eRate = %d, error !] \n", __FUNCTION__, 1578, eRate);
                    return FALSE;
            }
            break;

        default:
            AUD_ERR("Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 1584, eDmaChannel);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudDmaReset(AudDmaChn_e eDmaChannel)
{
    _HalAudDmaReInit(eDmaChannel);

    return TRUE;
}

BOOL HalAudDmaEnable(AudDmaChn_e eDmaChannel, BOOL bEnable)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            if (bEnable)
            {
                HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0002, 0x0002);
                _uDelay(10);
                HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x8000, 0x8000);
            }
            else
            {
                HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x8000, 0);
                HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0002, 0);
            }
            break;

        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x8000, (bEnable ? 0x8000 : 0));
            break;

        default:
            AUD_ERR("Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 1621, eDmaChannel);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudDmaPause(AudDmaChn_e eDmaChannel)
{
    HalAudDmaEnable(eDmaChannel, FALSE);

    return TRUE;
}

BOOL HalAudDmaResume(AudDmaChn_e eDmaChannel)
{
    HalAudDmaEnable(eDmaChannel, TRUE);

    return TRUE;
}

BOOL HalAudDmaIntEnable(AudDmaChn_e eDmaChannel, BOOL bDatatrigger, BOOL bDataboundary)
{
    if (eDmaChannel == AUD_DMA_WRITER1)
        return _HalAudDmaWrIntEnable(eDmaChannel, bDatatrigger, bDataboundary);
    else
        return _HalAudDmaRdIntEnable(eDmaChannel, bDatatrigger, bDataboundary);
}

BOOL HalAudDmaGetInt(AudDmaChn_e eDmaChannel, BOOL *bDatatrigger, BOOL *bDataboundary)
{
    if (eDmaChannel == AUD_DMA_WRITER1)
        return _HalAudDmaGetWrInt(eDmaChannel, bDatatrigger, bDataboundary);
    else
        return _HalAudDmaGetRdInt(eDmaChannel, bDatatrigger, bDataboundary);
}

BOOL HalAudDmaClearInt(AudDmaChn_e eDmaChannel)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0200, 0x0200);
            HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0200, 0);
            break;

        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0100, 0x0100);
            HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0100, 0);
            break;

        default:
            AUD_ERR("Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 1683, eDmaChannel);
            break;
    }

    return TRUE;
}

U32 HalAudDmaGetLevelCnt(AudDmaChn_e eDmaChannel)
{
    U32 nLevelCnt;

    nLevelCnt = _HalAudDmaGetRawMiuUnitLevelCnt(eDmaChannel);

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        nLevelCnt = (nLevelCnt < DMA_FIFO_LEVEL) ? 0 : (nLevelCnt - DMA_FIFO_LEVEL);
    }

    return nLevelCnt * MIU_WORD_BYTE_SIZE;
}

U32 HalAudDmaGetRawLevelCnt(AudDmaChn_e eDmaChannel)
{
    return _HalAudDmaGetRawMiuUnitLevelCnt(eDmaChannel) * MIU_WORD_BYTE_SIZE;
}

U32 HalAudDmaTrigLevelCnt(AudDmaChn_e eDmaChannel, U32 nDataSize)
{
    U16 nConfigValue;
    U32 nTrigSize;

    nConfigValue = nDataSize / MIU_WORD_BYTE_SIZE;
    nTrigSize = nConfigValue * MIU_WORD_BYTE_SIZE;

    if (nConfigValue)
    {
        switch (eDmaChannel)
        {
            case AUD_DMA_WRITER1:
                HalBachWriteReg(BACH_REG_BANK1, 0x98, 0xFFFF, nConfigValue);
                if (HalBachReadReg(BACH_REG_BANK1, 0x92) & 0x2000)
                {
                    HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x2000, 0);
                }
                else
                {
                    HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x2000, 0x2000);
                }
                break;

            case AUD_DMA_READER1:
                HalBachWriteReg(BACH_REG_BANK1, 0x88, 0xFFFF, nConfigValue);
                if (HalBachReadReg(BACH_REG_BANK1, 0x82) & 0x2000)
                {
                    HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x2000, 0);
                }
                else
                {
                    HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x2000, 0x2000);
                }
                break;

            default:
                AUD_ERR("Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 1753, eDmaChannel);
                return 0;
        }

        return nTrigSize;
    }

    return 0;
}

BOOL HalAudDmaSetPhyAddr(AudDmaChn_e eDmaChannel, U32 nBufAddrOffset, U32 nBufSize)
{
    if (nBufSize >= 0x10000 * MIU_WORD_BYTE_SIZE)
    {
        AUD_ERR("Function - %s # %d - eDmaChannel = %d, BufSize overflow ! error !] \n", __FUNCTION__, 1769, nBufSize);
        return FALSE;
    }

    if (nBufSize % MIU_WORD_BYTE_SIZE)
    {
        AUD_ERR("Function - %s # %d - Buf size must be multiple of MIU_WORD_BYTE_SIZE, nBufSize = %u, error !] \n", __FUNCTION__, 1775, nBufSize);
        return FALSE;
    }

    if (nBufAddrOffset % MIU_WORD_BYTE_SIZE)
    {
        AUD_ERR("Function - %s # %d - Buf addr must be multiple of MIU_WORD_BYTE_SIZE, nBufAddrOffset = %u, error !] \n", __FUNCTION__, 1781, nBufAddrOffset);
        return FALSE;
    }

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x0FFF, (nBufAddrOffset / MIU_WORD_BYTE_SIZE) & 0x0FFF);
            HalBachWriteReg(BACH_REG_BANK1, 0x94, 0x7FFF, ((nBufAddrOffset / MIU_WORD_BYTE_SIZE) >> 12) & 0x7FFF);
            HalBachWriteReg(BACH_REG_BANK1, 0x96, 0xFFFF, nBufSize / MIU_WORD_BYTE_SIZE);
            break;

        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x0FFF, (nBufAddrOffset / MIU_WORD_BYTE_SIZE) & 0x0FFF);
            HalBachWriteReg(BACH_REG_BANK1, 0x84, 0x7FFF, ((nBufAddrOffset / MIU_WORD_BYTE_SIZE) >> 12) & 0x7FFF);
            HalBachWriteReg(BACH_REG_BANK1, 0x86, 0xFFFF, nBufSize / MIU_WORD_BYTE_SIZE);
            break;

        default:
            AUD_ERR("Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 1808, eDmaChannel);
            break;
    }

    return TRUE;
}

BOOL HalAudDmaWrSetThreshold(AudDmaChn_e eDmaChannel, U32 nOverrunTh)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x9A, 0xFFFF, nOverrunTh / MIU_WORD_BYTE_SIZE);
            break;

        default:
            AUD_ERR("Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 1827, eDmaChannel);
            break;
    }

    return TRUE;
}

BOOL HalAudDmaRdSetThreshold(AudDmaChn_e eDmaChannel, U32 nUnderrunTh)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x8C, 0xFFFF, nUnderrunTh / MIU_WORD_BYTE_SIZE);
            break;

        default:
            AUD_ERR("Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 1846, eDmaChannel);
            break;
    }

    return TRUE;
}

BOOL HalAudDmaGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbDatatrigger, BOOL *pbDataboundary, BOOL *pbLocalData)
{
    if (eDmaChannel == AUD_DMA_WRITER1)
        return _HalAudDmaWrGetFlags(eDmaChannel, pbDatatrigger, pbDataboundary, pbLocalData);
    else
        return _HalAudDmaRdGetFlags(eDmaChannel, pbDatatrigger, pbDataboundary, pbLocalData);
}

BOOL HalAudDmaWrConfigMch(AudMchSet_e eMchSet, U16 nChNum, AudMchClkRef_e eMchClkRef, const int *mch_sel)
{
    U16 nChNumSel = 0, nClkRefSel = 0;
    U16 nChSel01 = 0, nChSel23 = 0, nChSel4567 = 0;
    BOOL bRet;

    if (nChNum == 1)
    {
        nChNumSel = 0;
    }
    else if (nChNum == 2)
    {
        nChNumSel = 1;
    }
    else if (nChNum == 4)
    {
        nChNumSel = 2;
    }
    else if (nChNum == 8)
    {
        nChNumSel = 3;
    }
    else
    {
        AUD_ERR(" Set Mch Channel Num - ERROR! [%s ## %d] nCh = %d\n", __FUNCTION__, 1889, nChNum);
        return FALSE;
    }

    switch (eMchClkRef)
    {
        case AUD_MCH_CLK_REF_DMIC:
            nClkRefSel = 0;
            break;

        case AUD_MCH_CLK_REF_ADC:
            nClkRefSel = 1;
            break;

        default:
            AUD_ERR(" Set Mch Clock Ref - ERROR! [%s ## %d] eMchClkRef = %d\n", __FUNCTION__, 1903, eMchClkRef);
            return FALSE;
    }

    bRet = _HalAudDmaGetMchSelConfigValue(AUD_MCH_CH_BIND_01, mch_sel[0], &nChSel01);
    bRet &= _HalAudDmaGetMchSelConfigValue(AUD_MCH_CH_BIND_23, mch_sel[1], &nChSel23);
    bRet &= _HalAudDmaGetMchSelConfigValue(AUD_MCH_CH_BIND_4567, mch_sel[2], &nChSel4567);

    if (bRet != TRUE)
    {
        return FALSE;
    }

    switch (eMchSet)
    {
        case AUD_MCH_SET_W1:
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x1000, nChSel4567 << 12);
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x0C00, nChSel23 << 10);
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x0300, nChSel01 << 8);
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x00C0, nClkRefSel << 6);
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x000C, nChNumSel << 2);
            break;

        default:
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudDmaMonoEnable(AudDmaChn_e eDmaChannel, BOOL bEnable)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0xEE, 0x4000, (bEnable ? 0x4000 : 0));
            break;

        case AUD_DMA_READER1:
            if (bEnable)
            {
                HalBachWriteReg(BACH_REG_BANK1, 0xEE, 0xA000, 0xA000);
            }
            else
            {
                HalBachWriteReg(BACH_REG_BANK1, 0xEE, 0xA000, 0);
            }
            break;

        default:
            AUD_ERR("Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 1950, eDmaChannel);
            break;
    }

    return TRUE;
}

void HalAudDpgaCtrl(AudDpga_e eDpga, BOOL bEnable, BOOL bMute, BOOL bFade)
{
    U8 nAddr;
    U16 nConfigValue = 0;

    switch (eDpga)
    {
        case AUD_DPGA_MMC1:
            nAddr = 0x40;
            break;

        case AUD_DPGA_ADC:
            nAddr = 0x48;
            break;

        case AUD_DPGA_AEC1:
            nAddr = 0x50;
            break;

        case AUD_DPGA_DEC1:
            nAddr = 0x60;
            break;

        default:
            AUD_ERR("Function - %s # %d - eDpga = %d, error !] \n", __FUNCTION__, 1981, eDpga);
            return;
    }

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

    HalBachWriteReg(BACH_REG_BANK1, nAddr, 0x0007, nConfigValue);

    HalBachWriteReg(BACH_REG_BANK1, nAddr, 0x0038, 0x0030);
}

BOOL HalAudDpgaSetGainFading(AudDpga_e eDpga, U8 nFading, S8 ch)
{
    U16 nConfigValue = 0;

    if (nFading > 7)
    {
        AUD_ERR("Function - %s # %d - nFading = %d, error !] \n", __FUNCTION__, __LINE__, nFading);
        return FALSE;
    }

    if (eDpga != AUD_DPGA_MMC1)
    {
        AUD_ERR("Function - %s # %d - eDpga = %d, error !] \n", __FUNCTION__, __LINE__, eDpga);
        return FALSE;
    }

    if ((ch != 0) && (ch != 1))
    {
        AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
        return TRUE;
    }

    if (nFading != 0)
    {
        nConfigValue = ((nFading - 1) << 3) | 0x0002;
    }

    HalBachWriteReg(BACH_REG_BANK1, 0x40, 0x003A, nConfigValue);

    return TRUE;
}

BOOL HalAudDpgaSetGain(AudDpga_e eDpga, S8 gain, S8 ch)
{
    U8 nAddr;
    U16 nRegMsk;
    U16 nConfigValue;
    U8 nGainIdx;

    if (eDpga == AUD_DPGA_ADC)
    {
        if (ch != 0)
        {
            return TRUE;
        }
    }
    else if (eDpga == AUD_DPGA_AEC1)
    {
        if (ch != 1)
        {
            return TRUE;
        }
    }

    _HalAudDpgaCalGain(gain, &nGainIdx);

    switch (eDpga)
    {
        case AUD_DPGA_MMC1:
            nAddr = 0x42;
            nRegMsk = 0xFFFF;
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, nAddr);
            if (ch == 0)
            {
                nConfigValue &= 0xFF00;
                nConfigValue |= nGainIdx;
            }
            else if (ch == 1)
            {
                nConfigValue &= 0x00FF;
                nConfigValue |= nGainIdx << 8;
            }
            else
            {
                AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_ADC:
            nAddr = 0x4A;
            nRegMsk = 0x00FF;
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, nAddr);
            if (ch == 0)
            {
                nConfigValue &= 0xFF00;
                nConfigValue |= nGainIdx;
            }
            else
            {
                AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_AEC1:
            nAddr = 0x52;
            nRegMsk = 0x00FF;
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, nAddr);
            if (ch == 1)
            {
                nConfigValue &= 0xFF00;
                nConfigValue |= nGainIdx;
            }
            else
            {
                AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_DEC1:
            nAddr = 0x62;
            nRegMsk = 0xFFFF;
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, nAddr);
            if (ch == 0)
            {
                nConfigValue &= 0xFF00;
                nConfigValue |= nGainIdx;
            }
            else if (ch == 1)
            {
                nConfigValue &= 0x00FF;
                nConfigValue |= nGainIdx << 8;
            }
            else
            {
                AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        default:
            AUD_ERR("Function - %s # %d - eDpga = %d, error !] \n", __FUNCTION__, 2104, eDpga);
            return FALSE;
    }

    HalBachWriteReg(BACH_REG_BANK1, nAddr, nRegMsk, nConfigValue);

    return TRUE;
}

BOOL HalAudDpgaSetGainOffset(AudDpga_e eDpga, S8 gainRegValue, S8 ch)
{
    U8 nAddr;
    U16 nRegMsk;
    U16 nConfigValue;
    U8 nOffset;

    if (eDpga == AUD_DPGA_ADC)
    {
        if (ch != 0)
        {
            return TRUE;
        }
    }
    else if (eDpga == AUD_DPGA_AEC1)
    {
        if (ch != 1)
        {
            return TRUE;
        }
    }

    if (gainRegValue > DPGA_GAIN_OFFSET_MAX)
    {
        gainRegValue = DPGA_GAIN_OFFSET_MAX;
    }
    else if (gainRegValue < DPGA_GAIN_OFFSET_MIN)
    {
        gainRegValue = DPGA_GAIN_OFFSET_MIN;
    }

    nOffset = gainRegValue;

    switch (eDpga)
    {
        case AUD_DPGA_MMC1:
            nAddr = 0x40;
            nRegMsk = 0xFFC0;
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, nAddr);
            if (ch == 0)
            {
                nConfigValue &= 0xF800;
                nConfigValue |= nOffset << 6;
            }
            else if (ch == 1)
            {
                nConfigValue &= 0x07C0;
                nConfigValue |= nOffset << 11;
            }
            else
            {
                AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_ADC:
            nAddr = 0x48;
            nRegMsk = 0x07C0;
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, nAddr);
            if (ch == 0)
            {
                nConfigValue &= 0xF800;
                nConfigValue |= nOffset << 6;
            }
            else
            {
                AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_AEC1:
            nAddr = 0x50;
            nRegMsk = 0x07C0;
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, nAddr);
            if (ch == 1)
            {
                nConfigValue &= 0xF800;
                nConfigValue |= nOffset << 6;
            }
            else
            {
                AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_DEC1:
            nAddr = 0x60;
            nRegMsk = 0xFFC0;
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, nAddr);
            if (ch == 0)
            {
                nConfigValue &= 0xF800;
                nConfigValue |= nOffset << 6;
            }
            else if (ch == 1)
            {
                nConfigValue &= 0x07C0;
                nConfigValue |= nOffset << 11;
            }
            else
            {
                AUD_ERR("ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        default:
            AUD_ERR("Function - %s # %d - eDpga = %d, error !] \n", __FUNCTION__, 2234, eDpga);
            return FALSE;
    }

    HalBachWriteReg(BACH_REG_BANK1, nAddr, nRegMsk, nConfigValue);

    return TRUE;
}

BOOL HalAudDigMicEnable(BOOL bEn)
{
    HalBachWriteReg(BACH_REG_BANK3, 0x04, 0x0002, 0);

    return TRUE;
}

BOOL HalAudDigMicSetChannel(U16 nCh)
{
    U16 nChSel;

    if (nCh == 1)
    {
        nChSel = 0;
    }
    else if (nCh == 2)
    {
        nChSel = 1;
    }
    else if (nCh == 4)
    {
        nChSel = 2;
    }
    else if (nCh == 8)
    {
        nChSel = 3;
    }
    else
    {
        AUD_ERR("Function - %s # %d - nCh = %d, error !] \n", __FUNCTION__, 2273, nCh);
        return FALSE;
    }

    HalBachWriteReg(BACH_REG_BANK3, 0x02, 0x0030, nChSel << 4);

    return TRUE;
}

BOOL HalAudDigMicSetRate(AudRate_e eRate)
{
    U8 i;

    _geDmicSmpRat = eRate;

    for (i = 0; i < DMIC_CHANNEL_NUM; i++)
    {
        HalAudDigMicSetGain(_gnDmicGain, i);
    }

    switch (eRate)
    {
        case AUD_RATE_8K:
            HalBachWriteReg(BACH_REG_BANK3, 0x08, 0x001F, 7);
            HalBachWriteReg(BACH_REG_BANK3, 0x42, 0x0001, 0x0001);
            HalBachWriteReg(BACH_REG_BANK3, 0x44, 0x0001, 0x0001);
            break;

        case AUD_RATE_16K:
            HalBachWriteReg(BACH_REG_BANK3, 0x08, 0x001F, 12);
            HalBachWriteReg(BACH_REG_BANK3, 0x42, 0x0001, 0x0001);
            HalBachWriteReg(BACH_REG_BANK3, 0x44, 0x0001, 0x0001);
            break;

        case AUD_RATE_32K:
            HalBachWriteReg(BACH_REG_BANK3, 0x08, 0x001F, 15);
            HalBachWriteReg(BACH_REG_BANK3, 0x42, 0x0001, 0);
            HalBachWriteReg(BACH_REG_BANK3, 0x44, 0x0001, 0);
            break;

        case AUD_RATE_48K:
            HalBachWriteReg(BACH_REG_BANK3, 0x08, 0x001F, 16);
            HalBachWriteReg(BACH_REG_BANK3, 0x42, 0x0001, 0);
            HalBachWriteReg(BACH_REG_BANK3, 0x44, 0x0001, 0);
            break;

        default:
            AUD_ERR("Function - %s # %d - DigMic eRate = %d, error !] \n", __FUNCTION__, 2325, eRate);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudDigMicSetGain(S8 s8Gain, S8 ch)
{
    U8 nAddr;
    U16 nRegMsk, nPos, nGain;

    if (s8Gain > DMIC_GAIN_MAX)
    {
        AUD_ERR("Function - %s # %d - s8Gain = %d, error !] \n", __FUNCTION__, 2338, s8Gain);
        return FALSE;
    }

    _gnDmicGain = s8Gain;

    if (_geDmicSmpRat == AUD_RATE_48K || _geDmicSmpRat == AUD_RATE_32K)
    {
        nGain = s8Gain + 1;
    }
    else
    {
        nGain = s8Gain;
    }

    if (ch == 0)
    {
        nAddr = 0x42;
        nRegMsk = 0x0700;
        nPos = 8;
    }
    else if (ch == 1)
    {
        nAddr = 0x42;
        nRegMsk = 0x7000;
        nPos = 12;
    }
    else if (ch == 2)
    {
        nAddr = 0x44;
        nRegMsk = 0x0700;
        nPos = 8;
    }
    else if (ch == 3)
    {
        nAddr = 0x44;
        nRegMsk = 0x7000;
        nPos = 12;
    }
    else
    {
        AUD_ERR("Function - %s # %d - ch = %d, error !] \n", __FUNCTION__, 2381, ch);
        return FALSE;
    }

    HalBachWriteReg(BACH_REG_BANK3, nAddr, nRegMsk, nGain << nPos);

    return TRUE;
}

BOOL HalAudCfgI2sIfPrivateCb(void *pPriData)
{
    return TRUE;
}

BOOL HalAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x8000, (bEnable ? 0x8000 : 0));
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x6000, 0x6000);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x1000, 0);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x00F0, gain << 4);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x000F, freq);
            break;

        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x8000, (bEnable ? 0x8000 : 0));
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x6000, 0x6000);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x1000, 0x1000);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x00F0, gain << 4);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x000F, freq);
            break;

        default:
            AUD_ERR("Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 2418, eDmaChannel);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAud2Hdmi(BOOL bEnable)
{
    if (bEnable)
    {
        HalBachWriteReg(BACH_REG_BANK1, 0xF0, 0x8000, 0x8000);
        HalBachWriteReg(BACH_REG_BANK1, 0xF0, 0x3000, 0);
        HalBachWriteReg(BACH_REG_BANK1, 0xF2, 0xFFFF, 0);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK1, 0xF0, 0x8000, 0);
    }

    return TRUE;
}

BOOL HalAudPriSetPadMuxI2s(S32 nPadMuxMode)
{
    _gaPadMuxMode[AUD_PAD_MUX_I2S_TX] = nPadMuxMode;
    _gaPadMuxMode[AUD_PAD_MUX_I2S_RX] = nPadMuxMode;

    return TRUE;
}

BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode)
{
    _gaPadMuxMode[AUD_PAD_MUX_DMIC] = nPadMuxMode;

    return TRUE;
}

BOOL HalAudPriTemplateFp(S32 temp)
{
    return TRUE;
}
