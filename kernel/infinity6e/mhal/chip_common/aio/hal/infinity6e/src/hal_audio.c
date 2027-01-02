#include "../../common/hal_audio_common.h"
#include "../../common/hal_audio_config.h"
#include "../pub/hal_audio_reg.h"
#include "../pub/hal_audio_types.h"
#include "../../common/hal_audio_api.h"
#include "cam_os_wrapper.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define MIU_WORD_BYTE_SIZE 16

static void _HalAudSysInit(void);
static void _HalAudAtopInit(void);
static BOOL _HalAudDmaFirstInit(void);
static BOOL _HalAudDmaWrMchInit(void);
static U32 _HalAudBckCalculate(AudRate_e eRate, AudBitWidth_e eWidth, U16 Chn);
static BOOL _HalAudI2sSetBck(AudI2s_e eI2s, U32 nNfValue);
static BOOL _HalAudMckCalculate(AudI2s_e eI2s, AudI2sMck_e eMck);
static void _HalAudDpgaInit(void);
static void _HalAudPadMuxInit(void);
static BOOL _HalAudIntEnable(void);
static void _HalAudAtopAdc(BOOL bEnable);
static void _HalAudAtopEnableRef(BOOL bEnable);
static BOOL _HalAudAtopSwitch(AudAtopPath_e ePath, BOOL bEnable);
static U32 _HalAudDmaGetRawMiuUnitLevelCnt(AudDmaChn_e eDmaChannel);
void HalAudMainInit(void);
void HalAudMainDeInit(void);
void HalAudSetAoAmpCb(AoAmpCb cb);
BOOL HalAudSetMux(AudMux_e eMux, U8 nChoice);
BOOL HalAudSetPadMux(AudPadMux_e PadMux, BOOL bEnable);
BOOL HalAudSrcSetRate(AudRate_e eRate);
BOOL HalAudAtopOpen(AudAtopPath_e ePath);
BOOL HalAudAtopClose(AudAtopPath_e ePath);
BOOL HalAudAtopMicAmpGain(U16 nSel, S8 ch);
BOOL HalAudAtopSetAdcGain(AudAdcSel_e eAdcSel, U16 nSel, S8 ch);
BOOL HalAudAtopSetAdcMux(AudAdcSel_e eAdcSel);
BOOL HalAudAtopSwap(BOOL bEnable);
BOOL HalAudI2sSaveRxTdmWsPgm(BOOL bEnable);
BOOL HalAudI2sSaveRxTdmWsWidth(U8 nWsWidth);
BOOL HalAudI2sSaveRxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4);
BOOL HalAudI2sSaveTxTdmWsPgm(BOOL bEnable);
BOOL HalAudI2sSaveTxTdmWsWidth(U8 nWsWidth);
BOOL HalAudI2sSaveTxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4);
BOOL HalAudI2sSaveTxTdmActiveSlot(U8 nActiveSlot);
BOOL HalAudI2sSetTdmDetails(AudI2s_e eI2s);
BOOL HalAudI2sSetKeepClk(BOOL bEnable);
BOOL HalAudI2sSetRate(AudI2s_e eI2s, AudRate_e eRate);
BOOL HalAudI2sSetTdmMode(AudI2s_e eI2s, AudI2sMode_e eMode);
BOOL HalAudI2sSetMsMode(AudI2s_e eI2s, AudI2sMsMode_e eMsMode);
BOOL HalAudI2sSetFmt(AudI2s_e eI2s, AudI2sFmt_e eFmt);
BOOL HalAudI2sSetWidth(AudI2s_e eI2s, AudBitWidth_e eWidth);
BOOL HalAudI2sSetChannel(AudI2s_e eI2s, U16 nChannel);
BOOL HalAudI2sSetWireMode(AudI2s_e eI2s, AudWireMode_e eWireMode);
BOOL HalAudI2sSetTdmSlotConfig(AudI2s_e eI2s, U16 nSlotMsk, AudTdmChnMap_e eMap);
BOOL HalAudI2sEnableMck(AudI2s_e eI2s, BOOL bEnable);
BOOL HalAudI2sSetMck(AudI2s_e eI2s, AudI2sMck_e MckMux);
BOOL HalAudI2sEnable(AudI2s_e eI2s, BOOL bEnable);
BOOL HalAudDmaSetRate(AudDmaChn_e eDmaChannel, AudRate_e eRate);
BOOL HalAudDmaReset(AudDmaChn_e eDmaChannel);
BOOL HalAudDmaEnable(AudDmaChn_e eDmaChannel, BOOL bEnable);
BOOL HalAudDmaPause(AudDmaChn_e eDmaChannel);
BOOL HalAudDmaResume(AudDmaChn_e eDmaChannel);
BOOL HalAudDmaIntEnable(AudDmaChn_e eDmaChannel, BOOL bDatatrigger, BOOL bDataboundary);
BOOL HalAudDmaGetInt(AudDmaChn_e eDmaChannel, BOOL *bDatatrigger, BOOL *bDataboundary);
BOOL HalAudDmaClearInt(AudDmaChn_e eDmaChannel);
U32 HalAudDmaGetLevelCnt(AudDmaChn_e eDmaChannel);
U32 HalAudDmaGetRawLevelCnt(AudDmaChn_e eDmaChannel);
U32 HalAudDmaTrigLevelCnt(AudDmaChn_e eDmaChannel, U32 nDataSize);
BOOL HalAudDmaSetPhyAddr(AudDmaChn_e eDmaChannel, U32 nBufAddrOffset, U32 nBufSize);
BOOL HalAudDmaWrSetThreshold(AudDmaChn_e eDmaChannel, U32 nOverrunTh);
BOOL HalAudDmaRdSetThreshold(AudDmaChn_e eDmaChannel, U32 nUnderrunTh);
BOOL HalAudDmaGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbDatatrigger, BOOL *pbDataboundary, BOOL *pbLocalData);
BOOL HalAudDmaWrConfigMch(AudMchSet_e eMchSet, U16 nChNum, AudMchClkRef_e eMchClkRef, const int *mch_sel);
BOOL HalAudDmaMonoEnable(AudDmaChn_e eDmaChannel, BOOL bEnable);
void HalAudDpgaCtrl(AudDpga_e eDpga, BOOL bEnable, BOOL bMute, BOOL bFade);
BOOL HalAudDpgaSetGain(AudDpga_e eDpga, S8 gain, S8 ch);
BOOL HalAudDigMicEnable(BOOL bEn);
BOOL HalAudDigMicSetChannel(U16 nCh);
BOOL HalAudDigMicSetRate(AudRate_e eRate);
BOOL HalAudDigMicSetGain(S8 gain, S8 ch);
BOOL HalAudDigMicBckMode(U8 uMode);
BOOL HalAudCfgI2sIfPrivateCb(void *pPriData);
BOOL HalAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain);
BOOL HalAud2Hdmi(BOOL bEnable);
BOOL HalAudPriSetPadMuxI2sTX(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxI2sRX(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxI2sTXRX(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxI2sMCLK(S32 nPadMuxMode);
BOOL HalAudPriTemplateFp(S32 temp);

static S32 _gaPadMuxMode[5] = {1, 1, 1};
static U8 _gbKeepAdcPowerOn;
static BOOL _gbAdcActive = FALSE;
static BOOL _gbDacActive = FALSE;
static BOOL _gbAtopStatus[3];
static U8 _gbKeepDacPowerOn;
static AudI2sCfg_t _gaI2sCfg[AUD_I2S_NUM];
static AudAtopPath_e _gnAdcSelect;
static BOOL _gbI2sRxActive;
static BOOL _gbI2sTxActive;
static BOOL _gbI2sMckRxActive = FALSE, _gbI2sMckTxActive = FALSE;
static BOOL _gbI2sMckTxActive;
static BOOL _gbI2sModeRxActive = FALSE, _gbI2sModeTxActive = FALSE;
static BOOL _gbI2sKeepClk;
static BOOL _gbI2sPcmMode = FALSE;
static U8 _gnI2sRxTdmWsPgm = 0;
static U8 _gnI2sRxTdmWsWidth = 0;
static U8 _gnI2sRxTdmWsInv = 0;
static U8 _gnI2sRxTdmChSwap = 0;
static U8 _gnI2sTxTdmWsPgm = 0;
static U8 _gnI2sTxTdmWsWidth = 0;
static U8 _gnI2sTxTdmWsInv = 0;
static U8 _gnI2sTxTdmChSwap = 0;
static U8 _gnI2sTxTdmActiveSlot = 0;
static AoAmpCb _HalAudAoAmpCb;
static AudRate_e _geWriterRate;
static U8 _gnDmicBckMode;
static AudRate_e _geDmicSmpRat = AUD_RATE_NULL;
static S8 _gnDmicGain[4];
static U8 _gnDmicBckMode8K = 7;
static U8 _gnDmicBckMode16K = 12;
static U8 _gnDmicBckMode32K = 15;
static U8 _gnDmicBckMode48K = 16;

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
    HalBachWriteRegByte(0x00150378, 0xFF, 0x1C);
    HalBachWriteRegByte(0x00150379, 0xFF, 0x11);
    HalBachWriteRegByte(0x0015033A, 0xFF, 0x02);
    HalBachWriteRegByte(0x0015033B, 0xFF, 0x40);
    HalBachWriteRegByte(0x0015033C, 0xFF, 0x04);
    HalBachWriteRegByte(0x0015033D, 0xFF, 0x01);
}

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
    HalBachWriteRegByte(0x0010340C, 0xFF, 0x00);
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

static U32 _HalAudBckCalculate(AudRate_e eRate, AudBitWidth_e eWidth, U16 Chn)
{
    U32 Value;
    U32 Rate;
    U32 Width;
    U32 Channel;

    switch (eRate)
    {
        case AUD_RATE_48K:
            Rate = 48;
            break;

        case AUD_RATE_32K:
            Rate = 32;
            break;

        case AUD_RATE_16K:
            Rate = 16;
            break;

        case AUD_RATE_8K:
            Rate = 8;
            break;

        default:
            return 0;
    }

    switch (eWidth)
    {
        case AUD_BITWIDTH_16:
            Width = 16;
            break;

        case AUD_BITWIDTH_32:
            Width = 32;
            break;

        default:
            return 0;
    }

    Channel = Chn;

    Value = (0x0C000000 / (Rate * Channel * Width / 2)) * 1000;

    return Value;
}

static BOOL _HalAudI2sSetBck(AudI2s_e eI2s, U32 nNfValue)
{
    U16 BCK_VALUE_LO;
    U16 BCK_VALUE_HI;

    BCK_VALUE_LO = (U16)(nNfValue & 0xFFFF);
    BCK_VALUE_HI = (U16)(nNfValue >> 16);

    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
            HalBachWriteReg(BACH_REG_BANK2, 0x78, 0xC000, 0xC000);
            HalBachWriteReg(BACH_REG_BANK2, 0x84, 0xFFFF, BCK_VALUE_LO);
            HalBachWriteReg(BACH_REG_BANK2, 0x86, 0xFFFF, BCK_VALUE_HI);
            break;

        case AUD_I2S_CODEC_TX:
            HalBachWriteReg(BACH_REG_BANK2, 0x78, 0x0C00, 0x0C00);
            HalBachWriteReg(BACH_REG_BANK2, 0x8A, 0xFFFF, BCK_VALUE_LO);
            HalBachWriteReg(BACH_REG_BANK2, 0x8C, 0xFFFF, BCK_VALUE_HI);
            HalBachWriteReg(BACH_REG_BANK2, 0x78, 0xC000, 0xC000);
            HalBachWriteReg(BACH_REG_BANK2, 0x84, 0xFFFF, BCK_VALUE_LO);
            HalBachWriteReg(BACH_REG_BANK2, 0x86, 0xFFFF, BCK_VALUE_HI);
            break;

        default:
            return FALSE;
    }

    return TRUE;
}

static BOOL _HalAudMckCalculate(AudI2s_e eI2s, AudI2sMck_e eMck)
{
    U16 MCK_VALUE_LO;
    U16 MCK_VALUE_HI;
    U16 nDuty;
    U32 nNf;

    switch (eMck)
    {
        case AUD_I2S_MCK_NULL:
            return TRUE;

        case AUD_I2S_MCK_12_288M:
            nNf = 0x001F4000;
            nDuty = 0x0F;
            break;

        case AUD_I2S_MCK_16_384M:
            nNf = 0x00177000;
            nDuty = 0x0B;
            break;

        case AUD_I2S_MCK_18_432M:
            nNf = 0x0014D555;
            nDuty = 0x0A;
            break;

        case AUD_I2S_MCK_24_576M:
            nNf = 0x000FA000;
            nDuty = 0x07;
            break;

        default:
            return FALSE;
    }

    MCK_VALUE_LO = (U16)(nNf & 0xFFFF);
    MCK_VALUE_HI = (U16)(nNf >> 16);

    HalBachWriteReg(BACH_REG_BANK2, 0x92, 0x00FF, MCK_VALUE_HI);
    HalBachWriteReg(BACH_REG_BANK2, 0x90, 0xFFFF, MCK_VALUE_LO);
    HalBachWriteReg(BACH_REG_BANK2, 0x92, 0xFF00, nDuty << 8);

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
    if (ePath == AUD_ADC_MICIN)
    {
        if (bEnable != 0)
        {
            _HalAudAtopAdc(1);
            HalBachWriteReg(BACH_REG_BANK4,6,0x180,0);
            CamOsMsSleep(0x32);
            _gbAdcActive = 1;
            _gbAtopStatus[1] = 1;
            return bEnable;
        }
        if (!_gbKeepAdcPowerOn)
        {
            _HalAudAtopAdc(0);
            HalBachWriteReg(BACH_REG_BANK4,6,0x180,0x180);
        }
        _gbAtopStatus[1] = 0;
        _gbAdcActive = bEnable;
    }
    else if (ePath == AUD_DAC_LINEOUT)
    {
        if (bEnable != 0)
        {
            HalBachWriteReg(BACH_REG_BANK4,6,0x652,0);
            _gbAtopStatus[2] = 1;
            _gbDacActive = 1;
            CamOsMsSleep(10);
            (*_HalAudAoAmpCb)(1);
            return bEnable;
        }
        if (!_gbKeepDacPowerOn)
        {
            (*_HalAudAoAmpCb)(0);
            HalBachWriteReg(BACH_REG_BANK4,6,0x652,0x652);
        }
        _gbAtopStatus[2] = 0;
        _gbDacActive = 0;
    }
    else
    {
        if (ePath != AUD_ADC_LINEIN)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n",__FUNCTION__, 540,ePath);
            return 0;
        }
        if (bEnable != 0)
        {
            _HalAudAtopAdc(1);
            CamOsMsSleep(0x32);
            _gbAdcActive = 1;
            _gbAtopStatus[0] = 1;
            return bEnable;
        }
        if (!_gbKeepAdcPowerOn)
            _HalAudAtopAdc(0);
        _gbAtopStatus[0] = 0;
        _gbAdcActive = bEnable;
    }
    return 1;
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
            CamOsPrintf("[AUDIO HAL]HalAudioDmaGetLevelCnt - ERROR bank default case! [%s ## %d] \n", __FUNCTION__, 798);
            return 0;
    }

    return nConfigValue;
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

void HalAudMainDeInit(void)
{
    _gbAdcActive = FALSE;
    _gbDacActive = FALSE;
}

void HalAudSetAoAmpCb(AoAmpCb cb)
{
    _HalAudAoAmpCb = cb;
}

BOOL HalAudSetMux(AudMux_e eMux, U8 nChoice)
{
    BachRegBank_e nBank;
    u8 *puVar1;
    U8 nAddr;
    AudMux_e AVar2;
    u32 uVar3;
    U16 UVar4;
    U16 nValue;

    AVar2 = (AudMux_e)nChoice;
    switch(eMux)
    {
        case AUD_MUX_MMC1:
        UVar4 = 0x20;
        if (AVar2 == AUD_MUX_MMC1)
        {
            nValue = 0;
        }
        else
        {
            nValue = 0x20;
        }
        nAddr = 6;
        goto LAB_000127e2;
        case AUD_MUX_DMARD1:
        if (AVar2 == AUD_MUX_MMC1)
        {
            UVar4 = 0;
        }
        else
        {
            UVar4 = 8;
        }
        HalBachWriteReg(BACH_REG_BANK2,0x9a,8,UVar4);
        return eMux;
        case AUD_MUX_DMAWR1:
        UVar4 = 2;
        if (AVar2 == AUD_MUX_MMC1)
        {
            nValue = 0;
        }
        else
        {
            nValue = 2;
        }
        nAddr = 28;
        break;
        case AUD_MUX_DMAWR1_MCH:
        UVar4 = 2;
        if (AVar2 == AUD_MUX_MMC1)
        {
            nValue = 0;
        }
        else
        {
            nValue = 2;
        }
        nAddr = 0x96;
        break;
        case AUD_MUX_I2STDM_RX:
        UVar4 = 1;
        nValue = 0;
        if (AVar2 != AUD_MUX_MMC1)
        {
            nValue = 1;
        }
        goto LAB_00012830;
        case AUD_MUX_I2S_TX:
        if (AUD_MUX_DMAWR1 < AVar2)
        {
            uVar3 = 0x3c7;
            puVar1 = "[AUDIO HAL]Function - %s # %d - nChoice = %d, error !] \n";
            goto LAB_00012840;
        }
        nValue = (u16)nChoice << 2;
        UVar4 = 0xc;
        nAddr = ',';
        break;
        case AUD_MUX_I2S_CFG_00:
        nValue = (u16)nChoice << 1;
        UVar4 = 6;
LAB_00012830:
        nAddr = 'x';
        break;
        case AUD_MUX_AMIC_DMIC:
        UVar4 = 0x8000;
        if (AVar2 == AUD_MUX_MMC1)
        {
            nValue = 0;
        }
        else
        {
            nValue = 0x8000;
        }
        nAddr = '<';
        break;
        case AUD_MUX_DAAD_LOOP:
        UVar4 = 0x80;
        if (AVar2 == AUD_MUX_MMC1)
        {
            nValue = 0;
        }
        else
        {
            nValue = 0x80;
        }
        nAddr = '<';
LAB_000127e2:
        nBank = BACH_REG_BANK1;
        goto LAB_0001280e;
        default:
        puVar1 = "[AUDIO HAL]Function - %s # %d - eMux = %d, error !] \n";
        uVar3 = 0x3da;
        AVar2 = eMux;
LAB_00012840:
        CamOsPrintf(puVar1,__FUNCTION__,uVar3,AVar2);
        return 0;
    }
    nBank = BACH_REG_BANK2;
LAB_0001280e:
    HalBachWriteReg(nBank,nAddr,UVar4,nValue);
    return 1;
}

BOOL HalAudSetPadMux(AudPadMux_e PadMux, BOOL bEnable)
{
    u16 uVar1;
    U32 nAddr;
    U16 UVar2;
    u16 uVar3;

    if (_gaPadMuxMode[4] != 0 && (PadMux == AUD_PAD_MUX_I2S_TX || PadMux == AUD_PAD_MUX_I2S_RX))
        PadMux = AUD_PAD_MUX_I2S_TXRX;

    switch(PadMux)
    {
        case AUD_PAD_MUX_DMIC:
        UVar2 = HalBachReadReg2Byte(0x103cc0);
        UVar2 = UVar2 & 0xfffc;
        if (bEnable != 0)
        {
            UVar2 = UVar2 | (u16)_gaPadMuxMode[0];
        }
        nAddr = 0x103cc0;
        goto LAB_000128dc;
        case AUD_PAD_MUX_I2S_TX:
        UVar2 = HalBachReadReg2Byte(0x103cc4);
        if (bEnable == 0)
        {
            if (_gbI2sRxActive != 0 || _gbI2sKeepClk != 0)
            {
                _gbI2sTxActive = bEnable;
                return 1;
            }
            UVar2 = UVar2 & 0xfcff;
            _gbI2sTxActive = 0;
        }
        else
        {
            _gbI2sTxActive = 1;
            UVar2 = UVar2 & 0xfcff | (u16)(_gaPadMuxMode[1] << 8);
        }
LAB_0001290e:
        HalBachWriteReg2Byte(0x103cc4,0xffff,UVar2);
        return PadMux;
        case AUD_PAD_MUX_I2S_RX:
        uVar1 = HalBachReadReg2Byte(0x103cc4);
        if (bEnable != 0)
        {
            PadMux = AUD_PAD_MUX_I2S_TX;
            _gbI2sRxActive = 1;
            UVar2 = uVar1 & 0xffcf | (u16)(_gaPadMuxMode[2] << 4);
            goto LAB_0001290e;
        }
        _gbI2sRxActive = 0;
        if (_gbI2sTxActive != 0 || _gbI2sKeepClk != 0)
        {
            _gbI2sRxActive = 0;
            return 1;
        }
        uVar3 = 0xffcf;
        break;
        default:
        return 0;
        case AUD_PAD_MUX_I2S_TXRX:
        uVar1 = HalBachReadReg2Byte(0x103cc4);
        if (bEnable != 0)
        {
            PadMux = AUD_PAD_MUX_I2S_TX;
            _gbI2sTxActive = 1;
            UVar2 = uVar1 & 0xe7ff | (u16)(_gaPadMuxMode[4] << 0xb);
            goto LAB_0001290e;
        }
        if (_gbI2sRxActive != 0 || _gbI2sKeepClk != 0)
        {
            _gbI2sTxActive = bEnable;
            return 1;
        }
        uVar3 = 0xe7ff;
        _gbI2sTxActive = 0;
    }
    UVar2 = uVar3 & uVar1;
    nAddr = 0x103cc4;
LAB_000128dc:
    HalBachWriteReg2Byte(nAddr,0xffff,UVar2);
    return 1;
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
            CamOsPrintf("[AUDIO HAL]HalAudSrcSetRate - ERROR SRC Sample Rate errors [%s ## %d] \n", __func__, 1129);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudAtopOpen(AudAtopPath_e ePath)
{
    if (ePath > AUD_ATOP_NUM)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n", __func__, 1141, ePath);
        return FALSE;
    }

    if (!_gbAdcActive && !_gbDacActive)
    {
        _HalAudAtopEnableRef(TRUE);
    }

    if (ePath == AUD_ADC_LINEIN)
    {
        if (_gbAtopStatus[AUD_ADC_MICIN] == TRUE)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - Can't switch to ePath %d when AUD_ADC_MICIN is active, error !] \n", __func__, 1156, ePath);
            return FALSE;
        }
    }
    else if (ePath == AUD_ADC_MICIN)
    {
        if (_gbAtopStatus[AUD_ADC_LINEIN] == TRUE)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - Can't switch to ePath %d when AUD_ADC_LINEIN is active, error !] \n", __func__, 1165, ePath);
            return FALSE;
        }
    }
    else if (ePath != AUD_DAC_LINEOUT)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n", __func__, 1175, ePath);
        return FALSE;
    }

    if (_gbAtopStatus[ePath])
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath %d has been opened before, error !] \n", __func__, 1185, ePath);
    }
    else
    {
        _HalAudAtopSwitch(ePath, TRUE);
    }

    return TRUE;
}

BOOL HalAudAtopClose(AudAtopPath_e ePath)
{
    if (ePath > AUD_ATOP_NUM)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n", __func__, 1196, ePath);
        return FALSE;
    }

    switch (ePath)
    {
        case AUD_ADC_LINEIN:
        case AUD_ADC_MICIN:
        case AUD_DAC_LINEOUT:
            if (_gbAtopStatus[ePath])
            {
                _HalAudAtopSwitch(ePath, FALSE);
            }
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n", __func__, 1216, ePath);
            return FALSE;
    }

    if (!_gbDacActive && !_gbAdcActive && !_gbKeepAdcPowerOn && !_gbKeepDacPowerOn)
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
        CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
        return FALSE;
    }

    if (nSel > 5)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - Gain nSel = %d not Support, error !] \n", __FUNCTION__, 1254, nSel);
        return FALSE;
    }

    if (nSel <= 1)
    {
        nGain = (nSel << nPos) | (1 << nPos_ext);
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
    u32 uVar1;
    U16 regMsk;
    u32 uVar2;
    int iVar3;
    U16 regMsk_00;

    iVar3 = (int)ch;
    uVar2 = (u32)nSel;
    if (iVar3 == 0)
    {
        regMsk_00 = 7;
        regMsk = 1;
        iVar3 = 0;
    }
    else
    {
        if (iVar3 != 1)
        {
            uVar1 = "[AUDIO HAL]ERROR, Function:%s, ch=%d\n";
            goto LAB_00012b72;
        }
        iVar3 = 4;
        regMsk_00 = 0x70;
        regMsk = 2;
    }
    if (uVar2 < 10)
    {
        if (uVar2 < 8)
        {
            HalBachWriteReg(BACH_REG_BANK4,16,regMsk,0);
            if (uVar2 == 2)
            {
                uVar2 = 0;
            }
            else if (uVar2 < 2)
            {
                uVar2 = uVar2 + 1 & 0xffff;
            }
        }
        else
        {
            uVar2 = uVar2 - 2 & 0xffff;
            HalBachWriteReg(BACH_REG_BANK4,16,regMsk,regMsk);
        }
        HalBachWriteReg(BACH_REG_BANK4,'\f',regMsk_00,(U16)(uVar2 << iVar3));
        return 1;
    }
    iVar3 = 0x510;
    uVar1 = "[AUDIO HAL]AtopAdcGain - ERROR!! Level too large [%s ## %d] \n";
LAB_00012b72:
    CamOsPrintf(uVar1,__FUNCTION__,iVar3);
    return 0;
}

BOOL HalAudAtopSetAdcMux(AudAdcSel_e eAdcSel)
{
    BOOL BVar1;

    if (eAdcSel == AUD_ADC_SEL_LINEIN)
    {
        BVar1 = 1;
        HalBachWriteReg(BACH_REG_BANK4,'\n',0xff,0);
    }
    else if (eAdcSel == AUD_ADC_SEL_MICIN)
    {
        HalBachWriteReg(BACH_REG_BANK4,'\n',0xff,0x77);
        BVar1 = 1;
    }
    else
    {
        BVar1 = 0;
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eAdcPath = %d, error !] \n",__FUNCTION__,0x538,eAdcSel);
    }
    return BVar1;
}

BOOL HalAudAtopSwap(BOOL bEnable)
{
    U16 nValue;

    if (bEnable == 0)
    {
        nValue = 0xfffe;
    }
    else
    {
        nValue = 1;
    }
    HalBachWriteReg(BACH_REG_BANK4,'$',1,nValue);
    return 1;
}

BOOL HalAudI2sSaveRxTdmWsPgm(BOOL bEnable)
{
    _gnI2sRxTdmWsPgm = bEnable;
    return TRUE;
}

BOOL HalAudI2sSaveRxTdmWsWidth(U8 nWsWidth)
{
    _gnI2sRxTdmWsWidth = nWsWidth;
    return TRUE;
}

BOOL HalAudI2sSaveRxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4)
{
    _gnI2sRxTdmChSwap = 0;

    if (nSwap_0_2)
    {
        _gnI2sRxTdmChSwap = 1;
    }

    if (nSwap_0_4)
    {
        _gnI2sRxTdmChSwap |= 2;
    }

    return TRUE;
}

BOOL HalAudI2sSaveTxTdmWsPgm(BOOL bEnable)
{
    _gnI2sTxTdmWsPgm = bEnable;
    return TRUE;
}

BOOL HalAudI2sSaveTxTdmWsWidth(U8 nWsWidth)
{
    _gnI2sTxTdmWsWidth = nWsWidth;
    return TRUE;
}

BOOL HalAudI2sSaveTxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4)
{
    _gnI2sTxTdmChSwap = 0;

    if (nSwap_0_2)
    {
        _gnI2sTxTdmChSwap = 1;
    }

    if (nSwap_0_4)
    {
        _gnI2sTxTdmChSwap |= 2;
    }

    return TRUE;
}

BOOL HalAudI2sSaveTxTdmActiveSlot(U8 nActiveSlot)
{
    _gnI2sTxTdmActiveSlot = nActiveSlot;
    return TRUE;
}

BOOL HalAudI2sSetTdmDetails(AudI2s_e eI2s)
{
    U16 UVar1;
    BOOL BVar2;

    if (eI2s == AUD_I2S_CODEC_RX)
    {
        if (_gnI2sRxTdmWsPgm == 0)
        {
            UVar1 = 0;
        }
        else
        {
            UVar1 = 0x80;
        }
        HalBachWriteReg(BACH_REG_BANK2,'`',0x80,UVar1);
        HalBachWriteReg(BACH_REG_BANK2,'b',0x3e0,(u16)_gnI2sRxTdmWsWidth << 5);
        BVar2 = 1;
        HalBachWriteReg(BACH_REG_BANK2,'d',3,(u16)_gnI2sRxTdmChSwap);
    }
    else if (eI2s == AUD_I2S_CODEC_TX)
    {
        if (_gnI2sTxTdmWsPgm == 0)
        {
            UVar1 = 0;
        }
        else
        {
            UVar1 = 0x80;
        }
        HalBachWriteReg(BACH_REG_BANK2,'j',0x80,UVar1);
        HalBachWriteReg(BACH_REG_BANK2,'l',0x1f00,(u16)_gnI2sTxTdmWsWidth << 8);
        HalBachWriteReg(BACH_REG_BANK2,'l',0x6000,(u16)_gnI2sTxTdmChSwap << 0xd);
        HalBachWriteReg(BACH_REG_BANK2,'l',0xff,(u16)_gnI2sTxTdmActiveSlot);
        BVar2 = 1;
    }
    else
    {
        BVar2 = 0;
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n",__FUNCTION__,0x5b1,eI2s);
    }
    return BVar2;
}

BOOL HalAudI2sSetKeepClk(BOOL bEnable)
{
    _gbI2sKeepClk = bEnable;
    return TRUE;
}

BOOL HalAudI2sSetRate(AudI2s_e eI2s, AudRate_e eRate)
{
    _gaI2sCfg[eI2s].eRate = eRate;

    return _HalAudI2sSetBck(eI2s, _HalAudBckCalculate(eRate, _gaI2sCfg[eI2s].eWidth, _gaI2sCfg[eI2s].nChannelNum));
}

BOOL HalAudI2sSetTdmMode(AudI2s_e eI2s, AudI2sMode_e eMode)
{
    BOOL BVar1;
    U8 nAddr;
    U16 UVar2;
    U16 regMsk;

    if (eMode == AUD_I2S_MODE_I2S)
    {
        if (eI2s == AUD_I2S_CODEC_RX)
        {
            UVar2 = 0;
LAB_00012ea8:
            regMsk = 0x2000;
            nAddr = '`';
        }
        else
        {
            if (eI2s != AUD_I2S_CODEC_TX) goto LAB_00012ee6;
            UVar2 = 0;
LAB_00012eca:
            HalBachWriteReg(BACH_REG_BANK2,'j',0x2000,UVar2);
            regMsk = 8;
            nAddr = 'x';
            UVar2 = regMsk;
        }
        HalBachWriteReg(BACH_REG_BANK2,nAddr,regMsk,UVar2);
        BVar1 = 1;
        _gaI2sCfg[eI2s].eMode = eMode;
    }
    else
    {
        if (eMode == AUD_I2S_MODE_TDM)
        {
            if (eI2s == AUD_I2S_CODEC_RX)
            {
                UVar2 = 0x2000;
                goto LAB_00012ea8;
            }
            if (eI2s == AUD_I2S_CODEC_TX)
            {
                UVar2 = 0x2000;
                goto LAB_00012eca;
            }
LAB_00012ee6:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n",__FUNCTION__,0x5e1,eI2s);
        }
        BVar1 = 0;
    }
    return BVar1;
}

BOOL HalAudI2sSetMsMode(AudI2s_e eI2s, AudI2sMsMode_e eMsMode)
{
    bool bVar1;
    U8 nAddr;
    U16 nValue;
    BOOL BVar2;

    if (eMsMode == AUD_I2S_MSMODE_MASTER)
    {
        if (eI2s == AUD_I2S_CODEC_RX)
        {
            nValue = 0x4000;
LAB_00012f22:
            nAddr = '`';
        }
        else
        {
            if (eI2s != AUD_I2S_CODEC_TX)
            {
                return 0;
            }
            bVar1 = true;
LAB_00012f5a:
            if (_gaI2sCfg[1].eWireMode == AUD_I2S_WIRE_4)
            {
                nValue = 0;
                if (bVar1)
                {
                    nValue = 0x4000;
                }
                HalBachWriteReg(BACH_REG_BANK2,'`',0x4000,nValue);
            }
            else if (bVar1)
            {
                nValue = 0x4000;
            }
            else
            {
                nValue = 0;
            }
            nAddr = 'j';
        }
        HalBachWriteReg(BACH_REG_BANK2,nAddr,0x4000,nValue);
        _gaI2sCfg[eI2s].eMsMode = eMsMode;
        BVar2 = 1;
    }
    else
    {
        if (eMsMode == AUD_I2S_MSMODE_SLAVE)
        {
            if (eI2s == AUD_I2S_CODEC_RX)
            {
                nValue = 0;
                goto LAB_00012f22;
            }
            if (eI2s == AUD_I2S_CODEC_TX)
            {
                bVar1 = false;
                goto LAB_00012f5a;
            }
        }
        BVar2 = 0;
    }
    return BVar2;
}

BOOL HalAudI2sSetFmt(AudI2s_e eI2s, AudI2sFmt_e eFmt)
{
    bool bVar1;
    U8 nAddr;
    U16 nValue;

    if (eFmt == AUD_I2S_FMT_I2S)
    {
        if (eI2s == AUD_I2S_CODEC_RX)
        {
            nValue = 0;
        }
        else
        {
            if (eI2s != AUD_I2S_CODEC_TX)
            {
LAB_00012ffc:
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n",__FUNCTION__,0x632,eI2s);
                return 0;
            }
            bVar1 = false;
LAB_00012fc6:
            if (_gaI2sCfg[1].eWireMode != AUD_I2S_WIRE_4)
            {
                if (bVar1)
                {
                    nValue = 0x40;
                }
                else
                {
                    nValue = 0;
                }
                nAddr = 'j';
                goto LAB_00012fac;
            }
            nValue = 0;
            if (bVar1)
            {
                nValue = 0x40;
            }
            HalBachWriteReg(BACH_REG_BANK2,'j',0x40,nValue);
        }
    }
    else
    {
        if (eFmt != AUD_I2S_FMT_LEFT_JUSTIFY)
        {
            return 0;
        }
        if (eI2s != AUD_I2S_CODEC_RX)
        {
            if (eI2s != AUD_I2S_CODEC_TX) goto LAB_00012ffc;
            bVar1 = true;
            goto LAB_00012fc6;
        }
        nValue = 0x40;
    }
    nAddr = '`';
LAB_00012fac:
    HalBachWriteReg(BACH_REG_BANK2,nAddr,0x40,nValue);
    _gaI2sCfg[eI2s].eFormat = eFmt;
    return 1;
}

BOOL HalAudI2sSetWidth(AudI2s_e eI2s, AudBitWidth_e eWidth)
{
    bool bVar1;
    U8 nAddr;
    U16 nValue;

    if (eWidth == AUD_BITWIDTH_16)
    {
        if (eI2s == AUD_I2S_CODEC_RX)
        {
            nValue = 0;
        }
        else
        {
            if (eI2s != AUD_I2S_CODEC_TX)
            {
                return 0;
            }
            bVar1 = false;
LAB_00013062:
            nValue = 0;
            if (bVar1)
            {
                nValue = 0x200;
            }
            if (_gaI2sCfg[1].eWireMode != AUD_I2S_WIRE_4)
            {
                nAddr = 'j';
                goto LAB_0001303e;
            }
        }
    }
    else
    {
        if (eWidth != AUD_BITWIDTH_32)
        {
            return 0;
        }
        if (eI2s != AUD_I2S_CODEC_RX)
        {
            if (eI2s != AUD_I2S_CODEC_TX)
            {
                return 0;
            }
            bVar1 = true;
            goto LAB_00013062;
        }
        nValue = 0x200;
    }
    nAddr = '`';
LAB_0001303e:
    HalBachWriteReg(BACH_REG_BANK2,nAddr,0x200,nValue);
    _gaI2sCfg[eI2s].eWidth = eWidth;
    return 1;
}

BOOL HalAudI2sSetChannel(AudI2s_e eI2s, U16 nChannel)
{
    switch (nChannel)
    {
        case 2:
            break;

        case 4:
        case 8:
            switch (eI2s)
            {
                case AUD_I2S_CODEC_RX:
                    HalBachWriteReg(BACH_REG_BANK2, 0x60, 0x0100, ((nChannel == 8) ? 0x0100 : 0));
                    break;

                case AUD_I2S_CODEC_TX:
                    if (_gaI2sCfg[eI2s].eWireMode == AUD_I2S_WIRE_4)
                    {
                        HalBachWriteReg(BACH_REG_BANK2, 0x60, 0x0100, ((nChannel == 8) ? 0x0100 : 0));
                    }
                    HalBachWriteReg(BACH_REG_BANK2, 0x6A, 0x0100, ((nChannel == 8) ? 0x0100 : 0));
                    break;

                default:
                    CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __func__, 1658, eI2s);
                    return FALSE;
            }
            break;

        default:
            return FALSE;
    }

    _gaI2sCfg[eI2s].nChannelNum = nChannel;

    return TRUE;
}

BOOL HalAudI2sSetWireMode(AudI2s_e eI2s, AudWireMode_e eWireMode)
{
    U16 nValue;
    BOOL BVar1;

    if ((_gaPadMuxMode[4] == 0) || (eWireMode != AUD_I2S_WIRE_6))
    {
        if (eI2s != AUD_I2S_CODEC_TX)
        {
            _gaI2sCfg[eI2s].eWireMode = AUD_I2S_WIRE_NULL;
            return 1;
        }
        if (eWireMode == AUD_I2S_WIRE_4)
        {
            nValue = 0x1000;
        }
        else
        {
            if (eWireMode != AUD_I2S_WIRE_6)
            {
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n",__FUNCTION__,0x69b,1);
                goto LAB_0001313a;
            }
            nValue = 0;
        }
        HalBachWriteReg(BACH_REG_BANK2,'j',0x1000,nValue);
        BVar1 = 1;
        _gaI2sCfg[1].eWireMode = eWireMode;
    }
    else
    {
        CamOsPrintf("[AUDIO HAL]Function - %s Only Support 4 WireMode - WireMode = %d, error !] \n",__FUNCTION__,1);
LAB_0001313a:
        BVar1 = 0;
    }
    return BVar1;
}

BOOL HalAudI2sSetTdmSlotConfig(AudI2s_e eI2s, U16 nSlotMsk, AudTdmChnMap_e eMap)
{
    BOOL BVar1;

    if (eI2s == AUD_I2S_CODEC_RX)
    {
        BVar1 = 1;
        HalBachWriteReg(BACH_REG_BANK2,'`',0x100,0x100);
        HalBachWriteReg(BACH_REG_BANK2,'d',3,(U16)eMap);
    }
    else if (eI2s == AUD_I2S_CODEC_TX)
    {
        HalBachWriteReg(BACH_REG_BANK2,'l',0xff,nSlotMsk);
        HalBachWriteReg(BACH_REG_BANK2,'l',0x6000,(U16)(eMap << 0xd));
        BVar1 = 1;
    }
    else
    {
        BVar1 = 0;
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n",__FUNCTION__,0x6b8,eI2s);
    }
    return BVar1;
}

BOOL HalAudI2sEnableMck(AudI2s_e eI2s, BOOL bEnable)
{
    U16 EN_TIME_GEN = 0x0015;

    if (bEnable == TRUE && _gaI2sCfg[eI2s].eMck == AUD_I2S_MCK_NULL)
    {
        return TRUE;
    }

    if (bEnable)
    {
        switch (eI2s)
        {
            case AUD_I2S_CODEC_RX:
                _gbI2sMckRxActive = TRUE;
                break;

            case AUD_I2S_CODEC_TX:
                _gbI2sMckTxActive = TRUE;
                break;

            default:
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __func__, 1746, eI2s);
                return FALSE;
        }

        HalBachWriteReg(BACH_REG_BANK2, 0x8E, EN_TIME_GEN, 0x0011);
        HalBachWriteReg(BACH_REG_BANK2, 0x8E, EN_TIME_GEN, 0x0015);
        HalBachWriteReg(BACH_REG_BANK2, 0x8E, EN_TIME_GEN, 0x0011);
    }
    else
    {
        switch (eI2s)
        {
            case AUD_I2S_CODEC_RX:
                _gbI2sMckRxActive = FALSE;
                break;

            case AUD_I2S_CODEC_TX:
                _gbI2sMckTxActive = FALSE;
                break;

            default:
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __func__, 1765, eI2s);
                return FALSE;
        }

        if (!_gbI2sMckRxActive && !_gbI2sMckTxActive)
        {
            HalBachWriteReg(BACH_REG_BANK2, 0x8E, EN_TIME_GEN, 0);
        }
    }

    return TRUE;
}

BOOL HalAudI2sSetMck(AudI2s_e eI2s, AudI2sMck_e eMck)
{
    if (eMck > AUD_I2S_MCK_48M)
    {
        return FALSE;
    }

    if (eMck == AUD_I2S_MCK_24M)
    {
        HalBachWriteReg(BACH_REG_BANK2, 0x78, 0x00C0, 0x0040);
    }
    else if (eMck == AUD_I2S_MCK_48M)
    {
        HalBachWriteReg(BACH_REG_BANK2, 0x78, 0x00C0, 0);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK2, 0x78, 0x00C0, 0x0080);
        _HalAudMckCalculate(eI2s, eMck);
    }

    _gaI2sCfg[eI2s].eMck = eMck;

    return TRUE;
}

BOOL HalAudI2sEnable(AudI2s_e eI2s, BOOL bEnable)
{
    U8 nAddr;
    U16 nValue;
    BOOL BVar1;

    if (bEnable == 0)
    {
        if (eI2s == AUD_I2S_CODEC_RX)
        {
            nValue = 0;
            goto LAB_0001335c;
        }
        if (eI2s == AUD_I2S_CODEC_TX)
        {
            BVar1 = _gbI2sKeepClk;
            if (_gaI2sCfg[1].eWireMode == AUD_I2S_WIRE_4)
            {
                if (_gbI2sKeepClk != 0)
                {
                    return 1;
                }
                nAddr = 0x82;
            }
            else
            {
                if (_gbI2sKeepClk != 0)
                {
                    return 1;
                }
                nAddr = 0x88;
            }
            goto LAB_0001338e;
        }
    }
    else
    {
        if (eI2s == AUD_I2S_CODEC_RX)
        {
            HalBachWriteReg(BACH_REG_BANK2,0x82,0x15,0x11);
            HalBachWriteReg(BACH_REG_BANK2,0x82,0x15,0x15);
            nValue = 0x11;
LAB_0001335c:
            HalBachWriteReg(BACH_REG_BANK2,0x82,0x15,nValue);
            return 1;
        }
        if (eI2s == AUD_I2S_CODEC_TX)
        {
            if (_gaI2sCfg[1].eWireMode == AUD_I2S_WIRE_4)
            {
                HalBachWriteReg(BACH_REG_BANK2,0x82,0x15,0x11);
                HalBachWriteReg(BACH_REG_BANK2,0x82,0x15,0x15);
                nAddr = 0x82;
            }
            else
            {
                HalBachWriteReg(BACH_REG_BANK2,0x88,0x15,0x11);
                HalBachWriteReg(BACH_REG_BANK2,0x88,0x15,0x15);
                nAddr = 0x88;
            }
            BVar1 = 0x11;
LAB_0001338e:
            HalBachWriteReg(eI2s,nAddr,0x15,(U16)BVar1);
            return eI2s;
        }
    }
    return 0;
}

BOOL HalAudDmaSetRate(AudDmaChn_e eDmaChannel, AudRate_e eRate)
{
    char *pcVar1;
    U16 UVar2;
    u32 uVar3;
    BOOL BVar4;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        switch(eRate)
        {
            case AUD_RATE_8K:
            HalBachWriteReg(BACH_REG_BANK1,2,0x300,0);
            UVar2 = 0xc00;
LAB_0001341c:
            HalBachWriteReg(BACH_REG_BANK1,2,UVar2,0);
            return eRate;
            default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - AUD_DMA_WRITER1 eRate = %d, error !] \n", __FUNCTION__,0x766,eRate);
            return 0;
            case AUD_RATE_16K:
            HalBachWriteReg(BACH_REG_BANK1,2,0x300,0x100);
            UVar2 = 0x400;
            break;
            case AUD_RATE_32K:
            HalBachWriteReg(BACH_REG_BANK1,2,0x300,0x200);
            UVar2 = 0x800;
            break;
            case AUD_RATE_48K:
            HalBachWriteReg(BACH_REG_BANK1,2,0x300,0x300);
            UVar2 = 0xc00;
        }
        HalBachWriteReg(BACH_REG_BANK1,2,0xc00,UVar2);
        return 1;
    }
    if (eDmaChannel == AUD_DMA_READER1)
    {
        switch(eRate)
        {
            case AUD_RATE_8K:
            UVar2 = 0xf0;
            goto LAB_0001341c;
            case AUD_RATE_11K:
            UVar2 = 0x10;
            break;
            case AUD_RATE_12K:
            UVar2 = 0x20;
            break;
            case AUD_RATE_16K:
            UVar2 = 0x30;
            break;
            case AUD_RATE_22K:
            UVar2 = 0x40;
            break;
            case AUD_RATE_24K:
            UVar2 = 0x50;
            break;
            case AUD_RATE_32K:
            UVar2 = 0x60;
            break;
            case AUD_RATE_44K:
            UVar2 = 0x70;
            break;
            case AUD_RATE_48K:
            UVar2 = 0x80;
            break;
            default:
            pcVar1 = "[AUDIO HAL]Function - %s # %d - AUD_DMA_READER1 eRate = %d, error !] \n";
            uVar3 = 0x795;
            eDmaChannel = eRate;
            goto LAB_000134d6;
        }
        HalBachWriteReg(BACH_REG_BANK1,2,0xf0,UVar2);
        BVar4 = 1;
    }
    else
    {
        pcVar1 = "[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n";
        uVar3 = 0x79b;
LAB_000134d6:
        BVar4 = 0;
        CamOsPrintf(pcVar1,__FUNCTION__,uVar3,eDmaChannel);
    }
    return BVar4;
}

BOOL HalAudDmaReset(AudDmaChn_e eDmaChannel)
{
    U8 nAddr;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        HalBachWriteReg(BACH_REG_BANK1,0x92,0x2000,0);
        HalBachWriteReg(BACH_REG_BANK1,0x92,0x4000,0x4000);
        nAddr = 0x92;
    }
    else
    {
        if (eDmaChannel != AUD_DMA_READER1)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n","_HalAudDmaReInit" ,0x234,eDmaChannel);
            return 1;
        }
        HalBachWriteReg(BACH_REG_BANK1,0x82,0x2000,0);
        HalBachWriteReg(BACH_REG_BANK1,0x82,0x4000,0x4000);
        nAddr = 0x82;
    }
    HalBachWriteReg(BACH_REG_BANK1,nAddr,0x4000,0);
    return 1;
}

BOOL HalAudDmaEnable(AudDmaChn_e eDmaChannel, BOOL bEnable)
{
    U8 nAddr;
    U16 regMsk;
    U16 UVar1;
    BOOL BVar2;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        if (bEnable == 0)
        {
            UVar1 = 0;
        }
        else
        {
            UVar1 = 0x8000;
        }
        BVar2 = 1;
        HalBachWriteReg(BACH_REG_BANK1,0x92,0x8000,UVar1);
    }
    else if (eDmaChannel == AUD_DMA_READER1)
    {
        if (bEnable == 0)
        {
            HalBachWriteReg(BACH_REG_BANK1,0x82,0x8000,0);
            regMsk = 2;
            nAddr = 0x80;
            UVar1 = 0;
        }
        else
        {
            HalBachWriteReg(BACH_REG_BANK1,0x80,2,2);
            CamOsUsDelay(10);
            UVar1 = 0x8000;
            nAddr = 0x82;
            regMsk = 0x8000;
        }
        HalBachWriteReg(BACH_REG_BANK1,nAddr,regMsk,UVar1);
        BVar2 = 1;
    }
    else
    {
        BVar2 = 0;
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n",__FUNCTION__, 0x7c0,eDmaChannel);
    }
    return BVar2;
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
    U16 UVar1;
    u16 uVar2;
    BOOL BVar3;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        UVar1 = HalBachReadReg(BACH_REG_BANK1,0x80);
        if (bDatatrigger == 0)
        {
            uVar2 = UVar1 & 0xbfff;
        }
        else
        {
            uVar2 = UVar1 | 0x4000;
        }
        if (bDataboundary == 0)
        {
            UVar1 = uVar2 & 0xf7ff;
        }
        else
        {
            UVar1 = uVar2 | 0x800;
        }
        BVar3 = 1;
        HalBachWriteReg(BACH_REG_BANK1,0x80,0x4800,UVar1);
    }
    else
    {
        if (eDmaChannel == AUD_DMA_READER1)
        {
            UVar1 = HalBachReadReg(BACH_REG_BANK1,0x80);
            if (bDatatrigger == 0)
            {
                uVar2 = UVar1 & 0xdfff;
            }
            else
            {
                uVar2 = UVar1 | 0x2000;
            }
            if (bDataboundary == 0)
            {
                UVar1 = uVar2 & 0xfbff;
            }
            else
            {
                UVar1 = uVar2 | 0x400;
            }
            HalBachWriteReg(BACH_REG_BANK1,0x80,0x2400,UVar1);
            BVar3 = 1;
        }
        else
        {
            BVar3 = 0;
        }
    }
    return BVar3;
}

BOOL HalAudDmaGetInt(AudDmaChn_e eDmaChannel, BOOL *bDatatrigger, BOOL *bDataboundary)
{
    u32 uVar1;
    U16 UVar2;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        UVar2 = HalBachReadReg(BACH_REG_BANK1,0x80);
        uVar1 = UVar2 & 0x4000;
        *bDataboundary = (UVar2 & 0xfff) >> 0xb;
    }
    else
    {
        if (eDmaChannel != AUD_DMA_READER1)
        {
            return 0;
        }
        UVar2 = HalBachReadReg(BACH_REG_BANK1,0x80);
        uVar1 = UVar2 & 0x2000;
        *bDataboundary = (UVar2 & 0x7ff) >> 10;
    }
    if (uVar1 == 0)
    {
        *bDatatrigger = 0;
    }
    else
    {
        *bDatatrigger = 1;
    }
    return 1;
}

BOOL HalAudDmaClearInt(AudDmaChn_e eDmaChannel)
{
    U16 regMsk;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        HalBachWriteReg(BACH_REG_BANK1,0x80,0x200,0x200);
        regMsk = 0x200;
    }
    else
    {
        if (eDmaChannel != AUD_DMA_READER1)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__,0x7fe,eDmaChannel);
            return 1;
        }
        HalBachWriteReg(BACH_REG_BANK1,0x80,0x100,0x100);
        regMsk = 0x100;
    }
    HalBachWriteReg(BACH_REG_BANK1,0x80,regMsk,0);
    return 1;
}

U32 HalAudDmaGetLevelCnt(AudDmaChn_e eDmaChannel)
{
    U32 UVar1;

    UVar1 = _HalAudDmaGetRawMiuUnitLevelCnt(eDmaChannel);
    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        if (UVar1 < 8)
        {
            UVar1 = 8;
        }
        UVar1 = UVar1 - 8;
    }
    return UVar1 << 3;
}

U32 HalAudDmaGetRawLevelCnt(AudDmaChn_e eDmaChannel)
{
    U32 UVar1;

    UVar1 = _HalAudDmaGetRawMiuUnitLevelCnt(eDmaChannel);
    return UVar1 << 3;
}

U32 HalAudDmaTrigLevelCnt(AudDmaChn_e eDmaChannel, U32 nDataSize)
{
    U16 UVar1;
    BachRegBank_e nBank;
    U8 nAddr;
    u32 uVar2;
    BachRegBank_e BVar3;

    uVar2 = (nDataSize & 0x7ffff) >> 3;
    if (uVar2 == 0)
    {
        return 0;
    }
    UVar1 = (U16)((nDataSize << 0xd) >> 0x10);
    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        HalBachWriteReg(BACH_REG_BANK1,0x98,0xffff,UVar1);
        UVar1 = HalBachReadReg(BACH_REG_BANK1,0x92);
        nBank = UVar1 & 0x2000;
        if (!(UVar1 & 0x2000))
        {
            BVar3 = 0x2000;
            nAddr = 0x92;
            goto LAB_0001377c;
        }
        nAddr = 0x92;
    }
    else
    {
        if (eDmaChannel != AUD_DMA_READER1)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__,0x844,eDmaChannel);
            return 0;
        }
        HalBachWriteReg(BACH_REG_BANK1,0x88,0xffff,UVar1);
        UVar1 = HalBachReadReg(BACH_REG_BANK1,0x82);
        nBank = UVar1 & 0x2000;
        if (!(UVar1 & 0x2000))
        {
            BVar3 = 0x2000;
            nAddr = 0x82;
            goto LAB_0001377c;
        }
        nAddr = 0x82;
    }
    nBank = BACH_REG_BANK1;
    BVar3 = nBank;
LAB_0001377c:
    HalBachWriteReg(nBank,nAddr,0x2000,(U16)BVar3);
    return uVar2 << 3;
}

BOOL HalAudDmaSetPhyAddr(AudDmaChn_e eDmaChannel, U32 nBufAddrOffset, U32 nBufSize)
{
    char *pcVar1;
    U8 nAddr;
    u32 uVar2;
    U16 nValue;

    if (nBufSize < 0x80000)
    {
        if ((nBufSize & 7) == 0)
        {
            if ((nBufAddrOffset & 7) != 0)
            {
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - Buf addr must be multiple of MIU_WORD_BYTE_SIZE, nBufAddrOffset = %u, error !] \n" ,__FUNCTION__,0x860,nBufAddrOffset);
                return 0;
            }
            if (eDmaChannel == AUD_DMA_WRITER1)
            {
                HalBachWriteReg(BACH_REG_BANK1,0x92,0xfff,(u16)((nBufAddrOffset << 0x11) >> 0x14));
                HalBachWriteReg(BACH_REG_BANK1,0x94,0x7fff,(u16)((nBufAddrOffset << 2) >> 0x11));
                nValue = (U16)((nBufSize << 0xd) >> 0x10);
                nAddr = 0x96;
            }
            else
            {
                if (eDmaChannel != AUD_DMA_READER1)
                {
                    CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__,0x87a,eDmaChannel);
                    return 1;
                }
                HalBachWriteReg(BACH_REG_BANK1,0x82,0xfff,(u16)((nBufAddrOffset << 0x11) >> 0x14));
                HalBachWriteReg(BACH_REG_BANK1,0x84,0x7fff,(u16)((nBufAddrOffset << 2) >> 0x11));
                nValue = (U16)((nBufSize << 0xd) >> 0x10);
                nAddr = 0x86;
            }
            HalBachWriteReg(BACH_REG_BANK1,nAddr,0xffff,nValue);
            return 1;
        }
        pcVar1 = "[AUDIO HAL]Function - %s # %d - Buf size must be multiple of MIU_WORD_BYTE_SIZE, nBufSize = %u, error !] \n" ;
        uVar2 = 0x85a;
    }
    else
    {
        pcVar1 = "[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, BufSize overflow ! error !] \n";
        uVar2 = 0x854;
    }
    CamOsPrintf(pcVar1,__FUNCTION__,uVar2,nBufSize);
    return 0;
}

BOOL HalAudDmaWrSetThreshold(AudDmaChn_e eDmaChannel, U32 nOverrunTh)
{
    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        HalBachWriteReg(BACH_REG_BANK1,0x9a,0xffff,(U16)((nOverrunTh << 0xd) >> 0x10));
    }
    else
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__,0x88d,eDmaChannel);
    }
    return 1;
}

BOOL HalAudDmaRdSetThreshold(AudDmaChn_e eDmaChannel, U32 nUnderrunTh)
{
    if (eDmaChannel == AUD_DMA_READER1)
    {
        HalBachWriteReg(BACH_REG_BANK1,0x8c,0xffff,(U16)((nUnderrunTh << 0xd) >> 0x10));
    }
    else
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__,0x8a0,eDmaChannel);
    }
    return 1;
}

BOOL HalAudDmaGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbDatatrigger, BOOL *pbDataboundary, BOOL *pbLocalData)
{
    U16 UVar1;
    BOOL BVar3;
    u32 uVar2;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        BVar3 = 1;
        UVar1 = HalBachReadReg(BACH_REG_BANK1,0x90);
        uVar2 = (u32)UVar1;
        *pbDatatrigger = (uVar2 & 3) >> 1;
        *pbDataboundary = (uVar2 & 0x3f) >> 5;
        *pbLocalData = (uVar2 & 0x7f) >> 6;
    }
    else
    {
        if (eDmaChannel == AUD_DMA_READER1)
        {
            UVar1 = HalBachReadReg(BACH_REG_BANK1,0x90);
            uVar2 = (u32)UVar1;
            *pbDatatrigger = (uVar2 & 7) >> 2;
            *pbDataboundary = (uVar2 & 0x1f) >> 4;
            *pbLocalData = (uVar2 & 0xff) >> 7;
            BVar3 = 1;
        }
        else
        {
            BVar3 = 0;
        }
    }
    return BVar3;
}

BOOL HalAudDmaWrConfigMch(AudMchSet_e eMchSet, U16 nChNum, AudMchClkRef_e eMchClkRef, const int *mch_sel)
{
    char *pcVar1;
    AudMchClkRef_e AVar2;
    u32 uVar3;
    AudMchClkRef_e AVar4;
    int iVar5;
    BachRegBank_e BVar6;
    BachRegBank_e BVar7;
    BachRegBank_e BVar8;
    BachRegBank_e BVar9;
    BachRegBank_e BVar10;
    short sVar11;
    BachRegBank_e BVar12;
    AudMchSet_e AVar13;

    AVar2 = (AudMchClkRef_e)nChNum;
    if (AVar2 == AUD_MCH_CLK_REF_ADC)
    {
        sVar11 = 0;
    }
    else if (AVar2 == AUD_MCH_CLK_REF_I2S_TDM_RX)
    {
        sVar11 = 1;
    }
    else if (AVar2 == 4)
    {
        sVar11 = 2;
    }
    else
    {
        if (AVar2 != 8)
        {
            pcVar1 = "[AUDIO HAL] Set Mch Channel Num - ERROR! [%s ## %d] nCh = %d\n";
            uVar3 = 0x8cb;
            AVar4 = AVar2;
            goto LAB_00013966;
        }
        sVar11 = 3;
    }
    if (AUD_MCH_CLK_REF_SRC < eMchClkRef)
    {
        pcVar1 = "[AUDIO HAL] Set Mch Clock Ref - ERROR! [%s ## %d] eMchClkRef = %d\n";
        uVar3 = 0x8ea;
        AVar4 = eMchClkRef;
LAB_00013966:
        CamOsPrintf(pcVar1,__FUNCTION__,uVar3,AVar4,eMchSet,AVar2,eMchClkRef);
        return 0;
    }
    iVar5 = *mch_sel;
    AVar13 = eMchSet;
    AVar4 = eMchClkRef;
    if (iVar5 < 4)
    {
        if (iVar5 < 0) goto LAB_000139ae;
        switch(iVar5)
        {
            case 1:
            BVar9 = BACH_REG_BANK3;
            break;
            case 2:
            AVar13 = 2;
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchChBind = %d, eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue",0x34d,0,2);
            goto LAB_000139ce;
            case 3:
            BVar9 = BACH_REG_BANK4;
            break;
            default:
            BVar8 = BACH_REG_BANK2;
            BVar9 = BVar8;
            goto LAB_000139d2;
        }
LAB_000139a6:
        BVar8 = BACH_REG_BANK2;
    }
    else
    {
        if (iVar5 == 0xff)
        {
            BVar9 = BACH_REG_BANK1;
            goto LAB_000139a6;
        }
LAB_000139ae:
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue",0x36f,iVar5);
LAB_000139ce:
        BVar8 = BACH_REG_BANK1;
        BVar9 = BVar8;
    }
LAB_000139d2:
    iVar5 = mch_sel[1];
    if (iVar5 < 4)
    {
        if (iVar5 < 0) goto LAB_00013a04;
        switch(iVar5)
        {
            case 1:
            BVar10 = BACH_REG_BANK3;
            break;
            case 2:
            AVar13 = 2;
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchChBind = %d, eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue",0x34d,1,2);
            goto LAB_00013a24;
            case 3:
            BVar10 = BACH_REG_BANK4;
            break;
            default:
            BVar10 = BACH_REG_BANK2;
            BVar12 = BVar10;
            goto LAB_00013a28;
        }
LAB_000139fa:
        BVar12 = BACH_REG_BANK2;
    }
    else
    {
        if (iVar5 == 0xff)
        {
            BVar10 = BACH_REG_BANK1;
            goto LAB_000139fa;
        }
LAB_00013a04:
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue",0x36f,iVar5);
LAB_00013a24:
        BVar10 = BACH_REG_BANK1;
        BVar12 = BVar10;
    }
LAB_00013a28:
    iVar5 = mch_sel[2];
    if (iVar5 < 4)
    {
        if (iVar5 < 0) goto LAB_00013a5c;
        switch(iVar5)
        {
            case 1:
            goto LAB_00013af2;
            case 2:
            BVar6 = BACH_REG_BANK2;
            goto LAB_00013a54;
            case 3:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchChBind = %d, eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue",0x359,2,3);
            break;
            default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchChBind = %d, eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue",0x330,2,0);
            BVar6 = BACH_REG_BANK1;
            BVar7 = BACH_REG_BANK1;
            goto LAB_00013a7e;
        }
    }
    else
    {
        if (iVar5 == 0xff)
        {
LAB_00013af2:
            BVar6 = BACH_REG_BANK1;
LAB_00013a54:
            BVar7 = BACH_REG_BANK2;
            goto LAB_00013a7e;
        }
LAB_00013a5c:
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue",0x36f,iVar5);
    }
    BVar6 = BACH_REG_BANK1;
    BVar7 = BVar6;
LAB_00013a7e:
    BVar7 = BVar12 & BVar8 & BVar7;
    if (BVar7 == BACH_REG_BANK1)
    {
        return 0;
    }
    if (eMchSet != AUD_MCH_SET_W1)
    {
        return 0;
    }
    HalBachWriteReg(BVar7,0x96,0x1000,(U16)(BVar6 << 0xc));
    HalBachWriteReg(BVar7,0x96,0xc00,(U16)(BVar10 << 10));
    HalBachWriteReg(BVar7,0x96,0x300,(U16)(BVar9 << 8));
    HalBachWriteReg(BVar7,0x96,0xc0,(U16)(eMchClkRef << 6));
    HalBachWriteReg(BVar7,0x96,0xc,sVar11 << 2);
    return BVar7;
}

BOOL HalAudDmaMonoEnable(AudDmaChn_e eDmaChannel, BOOL bEnable)
{
    U16 regMsk;
    U16 nValue;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        regMsk = 0x4000;
        if (bEnable == 0)
        {
            nValue = 0;
        }
        else
        {
            nValue = 0x4000;
        }
    }
    else
    {
        if (eDmaChannel != AUD_DMA_READER1)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 0x918, eDmaChannel);
            return 1;
        }
        if (bEnable == 0)
        {
            nValue = 0;
        }
        else
        {
            nValue = 0xa000;
        }
        regMsk = 0xa000;
    }
    HalBachWriteReg(BACH_REG_BANK1,0xee,regMsk,nValue);
    return 1;
}

void HalAudDpgaCtrl(AudDpga_e eDpga, BOOL bEnable, BOOL bMute, BOOL bFade)
{
    U8 nAddr;
    U16 nValue;

    if (eDpga < AUD_DPGA_NUM)
    {
        nValue = (U16)(bEnable != 0);
        if (bMute != 0)
        {
            nValue = nValue | 4;
        }
        if (bFade != 0)
        {
            nValue = nValue | 2;
        }
        if (eDpga == AUD_DPGA_DUO)
        {
            HalBachWriteReg(BACH_REG_BANK2,'p',7,nValue);
            nAddr = 'p';
        }
        else
        {
            nAddr = "@HP`pHalAudDpgaSetGain"[eDpga];
            HalBachWriteReg(BACH_REG_BANK1,nAddr,7,nValue);
        }
        HalBachWriteReg((u32)(eDpga == AUD_DPGA_DUO),nAddr,0x38,0x30);
        return;
    }
    CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDpga = %d, error !] \n",__FUNCTION__,0x93a,eDpga );
}

BOOL HalAudDpgaSetGain(AudDpga_e eDpga, S8 gain, S8 ch)
{
    u16 uVar1;
    U16 nValue;
    BachRegBank_e nBank;
    U8 nAddr;
    int iVar2;
    U16 regMsk;
    int iVar3;
    u32 uVar4;

    iVar3 = (int)ch;
    iVar2 = (int)gain;
    if (eDpga == AUD_DPGA_ADC)
    {
        if (iVar3 != 0)
        {
            return 1;
        }
    }
    else if ((eDpga == AUD_DPGA_AEC1) && (iVar3 != 1))
    {
        return 1;
    }
    if (iVar2 < 0x22)
    {
        if (-0x40 < iVar2) goto LAB_0001403a;
        uVar4 = 0x7f;
    }
    else
    {
        iVar2 = 0x22;
LAB_0001403a:
        uVar4 = iVar2 * 0xfe & 0xff;
    }
    uVar1 = (u16)uVar4;
    switch(eDpga)
    {
        case AUD_DPGA_MMC1:
        nValue = HalBachReadReg(BACH_REG_BANK1,'B');
        if (iVar3 == 0)
        {
            nValue = nValue & 0xff00 | uVar1;
        }
        else if (iVar3 == 1)
        {
            nValue = nValue & 0xff | (u16)(uVar4 << 8);
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, iVar3);
        }
        regMsk = 0xffff;
        nAddr = 'B';
        break;
        case AUD_DPGA_ADC:
        nValue = HalBachReadReg(BACH_REG_BANK1,'J');
        if (iVar3 == 0)
        {
            nValue = nValue & 0xff00 | uVar1;
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, iVar3);
        }
        regMsk = 0xff;
        nAddr = 'J';
        break;
        case AUD_DPGA_AEC1:
        nValue = HalBachReadReg(BACH_REG_BANK1,'R');
        if (iVar3 == 1)
        {
            nValue = nValue & 0xff00 | uVar1;
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, iVar3);
        }
        regMsk = 0xff;
        nAddr = 'R';
        break;
        case AUD_DPGA_DEC1:
        nValue = HalBachReadReg(BACH_REG_BANK1,'b');
        if (iVar3 == 0)
        {
            nValue = nValue & 0xff00 | uVar1;
        }
        else if (iVar3 == 1)
        {
            nValue = nValue & 0xff | (u16)(uVar4 << 8);
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, iVar3);
        }
        regMsk = 0xffff;
        nAddr = 'b';
        break;
        case AUD_DPGA_DUO:
        nValue = HalBachReadReg(BACH_REG_BANK2,'r');
        if (iVar3 == 0)
        {
            nValue = nValue & 0xff00 | uVar1;
        }
        else if (iVar3 == 1)
        {
            nValue = nValue & 0xff | (u16)(uVar4 << 8);
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, iVar3);
        }
        regMsk = 0xffff;
        nAddr = 'r';
        nBank = BACH_REG_BANK2;
        goto LAB_0001412c;
        default:
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDpga = %d, error !] \n",__FUNCTION__,0x9d3, eDpga);
        return 0;
    }
    nBank = BACH_REG_BANK1;
LAB_0001412c:
    HalBachWriteReg(nBank,nAddr,regMsk,nValue);
    return 1;
}

BOOL HalAudDigMicEnable(BOOL bEn)
{
    U16 nValue;

    if (bEn == 0)
    {
        nValue = 0;
    }
    else
    {
        nValue = 0x8000;
    }
    HalBachWriteReg(BACH_REG_BANK2,':',0x8000,nValue);
    return 1;
}

BOOL HalAudDigMicSetChannel(U16 nCh)
{
    return 1;
}

BOOL HalAudDigMicSetRate(AudRate_e eRate)
{
    char *pcVar1;
    U16 nValue;

    if (_gnDmicBckMode == 1)
    {
        HalBachWriteReg(BACH_REG_BANK2,':',0x2000,0x2000);
        if (eRate == AUD_RATE_8K)
        {
LAB_000141c2:
            nValue = 1;
            goto LAB_000141c4;
        }
        if (eRate != AUD_RATE_16K)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eRate = %d, error !] \n",__FUNCTION__, 0x9ff,eRate);
            pcVar1 = "[AUDIO HAL]Only support 8K/16K sample rate when bck 2M\n";
LAB_000141ba:
            CamOsPrintf(pcVar1);
            return 0;
        }
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK2,':',0x2000,0);
        if (eRate == AUD_RATE_16K) goto LAB_000141c2;
        if (eRate != AUD_RATE_32K)
        {
            if (eRate == AUD_RATE_8K)
            {
                HalBachWriteReg(BACH_REG_BANK2,':',3,0);
                return 1;
            }
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eRate = %d, error !] \n",__FUNCTION__, 0xa14,eRate);
            pcVar1 = "[AUDIO HAL]Only support 8K/16K/32K sample rate when bck 4M\n";
            goto LAB_000141ba;
        }
    }
    nValue = 2;
LAB_000141c4:
    HalBachWriteReg(BACH_REG_BANK2,':',3,nValue);
    return 1;
}

BOOL HalAudDigMicSetGain(S8 gain, S8 ch)
{
    int iVar1;
    char *pcVar2;
    AudDpga_e eDpga;
    int iVar3;
    u32 uVar4;
    int iVar5;
    int iVar6;
    int iVar7;

    iVar3 = (int)ch;
    iVar1 = (int)gain;
    iVar7 = iVar3;
    if (iVar1 < 0x23)
    {
        iVar6 = iVar1;
        if (-0x41 < iVar1) goto LAB_00014244;
        iVar5 = -0x40;
        pcVar2 = "[AUDIO HAL]Function - %s # %d - gain = %d, min = %d,error !] \n";
        uVar4 = 0xa27;
        iVar6 = -0x40;
    }
    else
    {
        uVar4 = 0xa21;
        pcVar2 = "[AUDIO HAL]Function - %s # %d - gain = %d, max = %d, error !] \n";
        iVar5 = 0x22;
        iVar6 = 0x22;
    }
    CamOsPrintf(pcVar2,__FUNCTION__,uVar4,iVar1,iVar6,iVar3);
    iVar1 = iVar5;
LAB_00014244:
    if (iVar3 == 0)
    {
        eDpga = AUD_DPGA_ADC;
    }
    else
    {
        if (iVar3 != 1)
        {
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n",__FUNCTION__,iVar3);
            return 1;
        }
        eDpga = AUD_DPGA_AEC1;
    }
    HalAudDpgaSetGain(eDpga,(S8)iVar1,ch);
    return 1;
}

BOOL HalAudDigMicBckMode(U8 uMode)
{
    _gnDmicBckMode = uMode;
    return 1;
}

BOOL HalAudKeepAdcPowerOn(U8 bKeep)
{
    _gbKeepAdcPowerOn = bKeep;
    return TRUE;
}

BOOL HalAudKeepDacPowerOn(U8 bKeep)
{
    _gbKeepDacPowerOn = bKeep;
    return TRUE;
}

BOOL HalAudCfgI2sIfPrivateCb(void *pPriData)
{
    if (*(int *)pPriData == 0)
    {
        if (*(u32 *)((int)pPriData + 4) < 4)
        {
            HalBachWriteReg(BACH_REG_BANK2,0x9a,3,(U16)*(u32 *)((int)pPriData + 4));
            return 1;
        }
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eI2sClkRef = %d, error !] \n","_HalAudI2sSetClkRef", 0x194, *(u32 *)((int)pPriData + 4));
    }
    return 0;
}

BOOL HalAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain)
{
    U16 UVar1;
    BOOL BVar2;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        if (bEnable == 0)
        {
            UVar1 = 0;
        }
        else
        {
            UVar1 = 0x8000;
        }
        HalBachWriteReg(BACH_REG_BANK1,0xea,0x8000,UVar1);
        HalBachWriteReg(BACH_REG_BANK1,0xea,0x6000,0x6000);
        HalBachWriteReg(BACH_REG_BANK1,0xea,0x1000,0x1000);
        HalBachWriteReg(BACH_REG_BANK1,0xea,0xf0,(u16)gain << 4);
        BVar2 = 1;
        HalBachWriteReg(BACH_REG_BANK1,0xea,0xf,(u16)freq);
    }
    else if (eDmaChannel == AUD_DMA_READER1)
    {
        if (bEnable == 0)
        {
            UVar1 = 0;
        }
        else
        {
            UVar1 = 0x8000;
        }
        HalBachWriteReg(BACH_REG_BANK1,0xea,0x8000,UVar1);
        HalBachWriteReg(BACH_REG_BANK1,0xea,0x6000,0x6000);
        HalBachWriteReg(BACH_REG_BANK1,0xea,0x1000,0);
        HalBachWriteReg(BACH_REG_BANK1,0xea,0xf0,(u16)gain << 4);
        HalBachWriteReg(BACH_REG_BANK1,0xea,0xf,(u16)freq);
        BVar2 = 1;
    }
    else
    {
        BVar2 = 0;
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n",__FUNCTION__, 0xa66,eDmaChannel);
    }
    return BVar2;
}

BOOL HalAud2Hdmi(BOOL bEnable)
{
    return 1;
}

BOOL HalAudPriSetPadMuxI2sTX(S32 nPadMuxMode)
{
    _gaPadMuxMode[1] = nPadMuxMode;
    return 1;
}

BOOL HalAudPriSetPadMuxI2sRX(S32 nPadMuxMode)
{
    _gaPadMuxMode[2] = nPadMuxMode;
    return 1;
}

BOOL HalAudPriSetPadMuxI2sTXRX(S32 nPadMuxMode)
{
    _gaPadMuxMode[4] = nPadMuxMode;
    return 1;
}

BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode)
{
    _gaPadMuxMode[AUD_PAD_MUX_DMIC] = nPadMuxMode;
    return TRUE;
}

BOOL HalAudPriSetPadMuxI2sMCLK(S32 nPadMuxMode)
{
    _gaPadMuxMode[3] = nPadMuxMode;
    return 1;
}

BOOL HalAudPriTemplateFp(S32 temp)
{
    return 1;
}
