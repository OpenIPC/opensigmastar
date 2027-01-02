#include "../../common/hal_audio_common.h"
#include "../pub/hal_audio_reg.h"
#include "../pub/hal_audio_types.h"
#include "../../common/hal_audio_api.h"
#include "cam_os_wrapper.h"
#include "../../common/hal_audio_config.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define MIU_WORD_BYTE_SIZE 16

static inline void _HalAudDmicRegInit(void);
static void _HalAudAtopAdc(BOOL bEnable);
static BOOL _HalAudAtopSwitch(AudAtopPath_e ePath, BOOL bEnable);
static inline BOOL _HalAudDmaReInit(AudDmaChn_e eDmaChannel);
static inline BOOL _HalAudDmaRdIntEnable(AudDmaChn_e eDmaChannel, BOOL bUnderrun, BOOL bEmpty);
static inline BOOL _HalAudDmaWrIntEnable(AudDmaChn_e eDmaChannel, BOOL bOverrun, BOOL bFull);
static inline BOOL _HalAudDmaGetRdInt(AudDmaChn_e eDmaChannel, BOOL *bUnderrun, BOOL *bEmpty);
static inline BOOL _HalAudDmaGetWrInt(AudDmaChn_e eDmaChannel, BOOL *bOverrun, BOOL *bFull);
static inline BOOL _HalAudDmaRdGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbUnderrun, BOOL *pbEmtpy, BOOL *pbLocalEmpty);
static inline BOOL _HalAudDmaWrGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbOverrun, BOOL *pbFull, BOOL *pbLocalFull);
static U32 _HalAudDmaGetRawMiuUnitLevelCnt(AudDmaChn_e eDmaChannel);
static inline BOOL _HalAudDmaGetMchSelConfigValue(AudMchChBind_e eMchChBind, AudMchSel_e eMchSel, U16 *nChSel);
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
BOOL HalAudDpgaSetGainOffset(AudDpga_e eDpga, S8 gainRegValue, S8 ch);
BOOL HalAudDigMicEnable(BOOL bEn);
BOOL HalAudDigMicSetChannel(U16 nCh);
BOOL HalAudDigMicSetRate(AudRate_e eRate);
BOOL HalAudDigMicSetGain(S8 gain, S8 ch);
BOOL HalAudCfgI2sIfPrivateCb(void *pPriData);
BOOL HalAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain);
BOOL HalAud2Hdmi(BOOL bEnable);
BOOL HalAudPriSetPadMuxI2s(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode);
BOOL HalAudPriTemplateFp(S32 temp);

static BOOL _gbIsDmicUsed;

static S32 _gaPadMuxMode[3] = {1, 1, 1};
static BOOL _gbAdcActive;
static BOOL _gbDacActive;
static BOOL _gbAtopStatus[3];
static AudI2sCfg_t _gaI2sCfg[2];
static AudAtopPath_e _gnAdcSelect;
static BOOL _gbI2sRxActive;
static BOOL _gbI2sTxActive;
static BOOL _gbI2sKeepClk;
static U8 _gnI2sRxTdmWsPgm;
static U8 _gnI2sRxTdmWsWidth;
static U8 _gnI2sRxTdmChSwap;
static U8 _gnI2sTxTdmWsPgm;
static U8 _gnI2sTxTdmWsWidth;
static U8 _gnI2sTxTdmChSwap;
static U8 _gnI2sTxTdmActiveSlot;
static AoAmpCb _HalAudAoAmpCb;

static void _HalAudAtopAdc(BOOL bEnable)
{
    HalBachWriteReg(BACH_REG_BANK4, 0x06, 0x002D, bEnable ? 0 : 0x0025);
}

static BOOL _HalAudAtopSwitch(AudAtopPath_e ePath, BOOL bEnable)
{
    if (ePath == AUD_ADC_MICIN)
    {
        if (bEnable == 0)
        {
            _HalAudAtopAdc(0);
            HalBachWriteReg(BACH_REG_BANK4,6,0x180,0x180);
            _gbAtopStatus[1] = 0;
            _gbAdcActive = bEnable;
        }
        else
        {
            _HalAudAtopAdc(1);
            HalBachWriteReg(BACH_REG_BANK4,6,0x180,0);
            CamOsMsSleep(0x32);
            _gbAtopStatus[1] = 1;
            _gbAdcActive = bEnable;
        }
    }
    else if (ePath == AUD_ADC_LINEIN)
    {
        if (bEnable != 0)
        {
            _HalAudAtopAdc(1);
            CamOsMsSleep(0x32);
            _gbAdcActive = bEnable;
            _gbAtopStatus[0] = 1;
            return 1;
        }
        _HalAudAtopAdc(0);
        _gbAtopStatus[0] = 0;
        _gbAdcActive = bEnable;
    }
    else
    {
        if (ePath != AUD_DAC_LINEOUT)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n", __FUNCTION__, 0x14a, ePath);
            return 0;
        }
        if (bEnable != 0)
        {
            HalBachWriteReg(BACH_REG_BANK4,6,0x652,0);
            _gbAtopStatus[2] = 1;
            _gbDacActive = bEnable;
            CamOsMsSleep(10);
            (*_HalAudAoAmpCb)(bEnable);
        }
        else
        {
            (*_HalAudAoAmpCb)(0);
            HalBachWriteReg(BACH_REG_BANK4,6,0x652,0x652);
            _gbAtopStatus[2] = 0;
            _gbDacActive = bEnable;
        }
    }
    return 1;
}

static U32 _HalAudDmaGetRawMiuUnitLevelCnt(AudDmaChn_e eDmaChannel)
{
    u16 uVar1;
    U8 nAddr;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        HalBachWriteReg(BACH_REG_BANK1,0x92,0x1000,0x1000);
        uVar1 = HalBachReadReg(BACH_REG_BANK1,0x9e);
        nAddr = 0x92;
    }
    else
    {
        if (eDmaChannel != AUD_DMA_READER1)
        {
            CamOsPrintf("[AUDIO HAL]HalAudioDmaGetLevelCnt - ERROR bank default case! [%s ## %d] \n", __func__,0x24c);
            return 0;
        }
        HalBachWriteReg(BACH_REG_BANK1,0x82,0x1000,0x1000);
        uVar1 = HalBachReadReg(BACH_REG_BANK1,0x8e);
        nAddr = 0x82;
    }
    HalBachWriteReg(BACH_REG_BANK1,nAddr,0x1000,0);
    return (u32)uVar1;
}

void HalAudMainInit(void)
{
    AudDpga_e eDpga;

    HalBachWriteRegByte(0x103400,0xff,20);
    HalBachWriteRegByte(0x103401,0xff,'\n');
    HalBachWriteRegByte(0x103402,0xff,'0');
    HalBachWriteRegByte(0x103403,0xff,0);
    HalBachWriteRegByte(0x103404,0xff,0x80);
    HalBachWriteRegByte(0x103405,0xff,0);
    HalBachWriteRegByte(0x103406,0xff,0);
    HalBachWriteRegByte(0x103407,0xff,0);
    HalBachWriteRegByte(0x103408,0xff,0);
    HalBachWriteRegByte(0x103409,0xff,0);
    HalBachWriteRegByte(0x10340a,0xff,'w');
    HalBachWriteRegByte(0x10340b,0xff,0);
    HalBachWriteRegByte(0x10340c,0xff,0);
    HalBachWriteRegByte(0x10340d,0xff,0);
    HalBachWriteRegByte(0x10340e,0xff,0);
    HalBachWriteRegByte(0x10340f,0xff,0);
    HalBachWriteRegByte(0x103410,0xff,0);
    HalBachWriteRegByte(0x103411,0xff,'0');
    HalBachWriteRegByte(0x103424,0xff,0);
    HalBachWriteRegByte(0x103425,0xff,0);
    _HalAudAtopSwitch(AUD_ADC_LINEIN,0);
    _HalAudAtopSwitch(AUD_ADC_MICIN,0);
    _HalAudAtopSwitch(AUD_DAC_LINEOUT,0);
    HalAudAtopSetAdcMux(AUD_ADC_SEL_LINEIN);
    HalBachWriteRegByte(0x150200,0xff,0);
    HalBachWriteRegByte(0x150201,0xff,'@');
    HalBachWriteRegByte(0x150200,0xff,0xff);
    HalBachWriteRegByte(0x150201,0xff,0x89);
    HalBachWriteRegByte(0x150202,0xff,0x88);
    HalBachWriteRegByte(0x150203,0xff,0xff);
    HalBachWriteRegByte(0x150204,0xff,3);
    HalBachWriteRegByte(0x150205,0xff,0);
    HalBachWriteRegByte(0x150206,0xff,0xb4);
    HalBachWriteRegByte(0x150207,0xff,25);
    HalBachWriteRegByte(0x150208,0xff,0);
    HalBachWriteRegByte(0x150209,0xff,0xf0);
    HalBachWriteRegByte(0x15020a,0xff,0);
    HalBachWriteRegByte(0x15020b,0xff,0x80);
    HalBachWriteRegByte(0x15020c,0xff,0x9a);
    HalBachWriteRegByte(0x15020d,0xff,0xc0);
    HalBachWriteRegByte(0x15020e,0xff,'Z');
    HalBachWriteRegByte(0x15020f,0xff,'U');
    HalBachWriteRegByte(0x150212,0xff,'\t');
    HalBachWriteRegByte(0x150213,0xff,2);
    HalBachWriteRegByte(0x150214,0xff,0);
    HalBachWriteRegByte(0x150215,0xff,0);
    HalBachWriteRegByte(0x150216,0xff,'}');
    HalBachWriteRegByte(0x150217,0xff,0);
    HalBachWriteRegByte(0x15023a,0xff,29);
    HalBachWriteRegByte(0x15023b,0xff,2);
    HalBachWriteRegByte(0x15023a,0xff,0);
    HalBachWriteRegByte(0x15023b,0xff,0);
    HalBachWriteRegByte(0x15031c,0xff,3);
    HalBachWriteRegByte(0x15031d,0xff,0);
    HalBachWriteRegByte(0x15032c,0xff,3);
    HalBachWriteRegByte(0x15031d,0xff,0);
    HalBachWriteRegByte(0x150226,0xff,0);
    HalBachWriteRegByte(0x150227,0xff,0xd4);
    HalBachWriteRegByte(0x150248,0xff,'\a');
    HalBachWriteRegByte(0x150249,0xff,0);
    HalBachWriteRegByte(0x150250,0xff,'\a');
    HalBachWriteRegByte(0x150280,0x80,0x80);
    HalBachWriteRegByte(0x15033a,0xff,2);
    HalBachWriteRegByte(0x15033b,0xff,'@');
    HalBachWriteRegByte(0x15033c,0xff,4);
    HalBachWriteRegByte(0x15033d,0xff,1);
    HalBachWriteReg(BACH_REG_BANK1,0x88,0xffff,0);
    HalBachWriteReg(BACH_REG_BANK1,0x98,0xffff,0);
    HalBachWriteReg(BACH_REG_BANK1,0x80,1,1);
    HalBachWriteReg(BACH_REG_BANK1,0x80,1,0);
    HalBachWriteReg(BACH_REG_BANK1,0x80,0x14,0x14);
    HalBachWriteReg(BACH_REG_BANK2,0x96,0x8000,0);
    HalBachWriteReg(BACH_REG_BANK2,0x96,0x10,0);
    HalBachWriteReg(BACH_REG_BANK2,0x96,1,1);
    for (eDpga = AUD_DPGA_MMC1; eDpga < AUD_DPGA_NUM; eDpga += AUD_DPGA_ADC)
        HalAudDpgaCtrl(eDpga,1,1,1);
    _gbI2sRxActive = 0;
    _gbI2sTxActive = 0;
    HalAudSetPadMux(AUD_PAD_MUX_DMIC,0);
    HalAudSetPadMux(AUD_PAD_MUX_I2S_TX,0);
    HalAudSetPadMux(AUD_PAD_MUX_I2S_RX,0);
    HalBachWriteReg(BACH_REG_BANK2,14,2,2);
}

void HalAudMainDeInit(void)
{
    _gbAdcActive = 0;
    _gbDacActive = 0;
}

void HalAudSetAoAmpCb(AoAmpCb cb)
{
    _HalAudAoAmpCb = cb;
}

BOOL HalAudSetMux(AudMux_e eMux, U8 nChoice)
{
    BachRegBank_e nBank;
    char *pcVar1;
    U8 nAddr;
    AudMux_e AVar2;
    U16 regMsk;
    u32 uVar3;
    U16 nValue;

    AVar2 = (AudMux_e)nChoice;
    switch (eMux)
    {
        case AUD_MUX_MMC1:
            nAddr = 6;
            regMsk = 0x20;
            break;
        case AUD_MUX_DMAWR1:
            nAddr = 28;
            goto LAB_000126f2;
        case AUD_MUX_DMAWR1_MCH:
            nAddr = 0x96;
        LAB_000126f2:
            regMsk = 2;
        LAB_0001271e:
            nBank = BACH_REG_BANK2;
            nValue = regMsk;
            if (AVar2 == AUD_MUX_MMC1)
                nValue = 0;
            HalBachWriteReg(nBank,nAddr,regMsk,nValue);
            return 1;
        case AUD_MUX_I2S_TX:
            if (AUD_MUX_DMAWR1_MCH < AVar2)
            {
                pcVar1 = "[AUDIO HAL]Function - %s # %d - nChoice = %d, error !] \n";
                uVar3 = 0x2ce;
                CamOsPrintf(pcVar1,__func__,uVar3,AVar2);
                return 0;
            }
            nBank = BACH_REG_BANK2;
            nAddr = ',';
            regMsk = 0xc;
            nValue = nChoice << 2;
            HalBachWriteReg(nBank,nAddr,regMsk,nValue);
            return 1;
        case AUD_MUX_AMIC_DMIC:
            nAddr = '<';
            regMsk = 0x8000;
            goto LAB_0001271e;
        case AUD_MUX_DAAD_LOOP:
            nAddr = '<';
            regMsk = 0x80;
            break;
        default:
            pcVar1 = "[AUDIO HAL]Function - %s # %d - eMux = %d, error !] \n";
            uVar3 = 0x2dd;
            AVar2 = eMux;
            CamOsPrintf(pcVar1,__func__,uVar3,AVar2);
            return 0;
    }
    nBank = BACH_REG_BANK1;
    nValue = regMsk;
    if (AVar2 == AUD_MUX_MMC1)
        nValue = 0;
    HalBachWriteReg(nBank,nAddr,regMsk,nValue);
    return 1;
}

BOOL HalAudSetPadMux(AudPadMux_e PadMux, BOOL bEnable)
{
    BOOL BVar1;
    u16 uVar2;
    S32 SVar4;

    if (PadMux != AUD_PAD_MUX_I2S_TX)
    {
        if (PadMux == AUD_PAD_MUX_DMIC)
        {
            uVar2 = HalBachReadReg2Byte(0x101e1e) & 0xfcff;
            if (bEnable != 0)
                uVar2 = uVar2 | (u16)(_gaPadMuxMode[0] << 8);
            HalBachWriteReg2Byte(0x101e1e,0xffff,uVar2);
            return 1;
        }
        if (PadMux != AUD_PAD_MUX_I2S_RX)
            return 0;
        uVar2 = HalBachReadReg2Byte(0x101e1e);
        if (bEnable == 0)
        {
            _gbI2sRxActive = 0;
            BVar1 = _gbI2sTxActive;
            if (_gbI2sKeepClk == 0)
            {
                if (BVar1 != 0)
                    return 1;
                uVar2 = uVar2 & 0xf3ff;
                _gbI2sKeepClk = 0;
                HalBachWriteReg2Byte(0x101e1e,0xffff,uVar2);
                return 1;
            }
            return 1;
        }
        _gbI2sRxActive = 1;
        SVar4 = _gaPadMuxMode[2];
    }
    else
    {
        uVar2 = HalBachReadReg2Byte(0x101e1e);
        if (bEnable == 0)
        {
            _gbI2sTxActive = 0;
            BVar1 = _gbI2sRxActive;
            if (_gbI2sKeepClk == 0)
            {
                if (BVar1 == 0)
                {
                    uVar2 = uVar2 & 0xf3ff;
                    _gbI2sKeepClk = 0;
                    HalBachWriteReg2Byte(0x101e1e,0xffff,uVar2);
                    return 1;
                }
                return 1;
            }
            return 1;
        }
        _gbI2sTxActive = 1;
        SVar4 = _gaPadMuxMode[1];
    }
    uVar2 = uVar2 & 0xf3ff | (u16)(SVar4 << 10);
    HalBachWriteReg2Byte(0x101e1e,0xffff,uVar2);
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
            CamOsPrintf("[AUDIO HAL]HalAudSrcSetRate - ERROR SRC Sample Rate errors [%s ## %d] \n", __func__, 842);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudAtopOpen(AudAtopPath_e ePath)
{
    char *a0;
    int a2;

    if (ePath < 4)
    {
        if ((_gbAdcActive == 0) && (_gbDacActive == 0))
        {
            HalBachWriteReg(BACH_REG_BANK4,6,0x1800,0);
        }
        if (ePath == AUD_ADC_MICIN)
        {
            if (_gbAtopStatus[0] != 1) goto LAB_000128d2;
            a0 = "[AUDIO HAL]Function - %s # %d - Can\'t switch to ePath %d when AUD_ADC_LINEIN is active, error !] \n" ;
            a2 = 0x36e;
        }
        else if (ePath == AUD_ADC_LINEIN)
        {
            if (_gbAtopStatus[1] != 1) goto LAB_000128d2;
            a0 = "[AUDIO HAL]Function - %s # %d - Can\'t switch to ePath %d when AUD_ADC_MICIN is active, error !] \n" ;
            a2 = 0x365;
            ePath = AUD_ADC_LINEIN;
        }
        else
        {
            if (ePath == AUD_DAC_LINEOUT)
            {
LAB_000128d2:
                if (_gbAtopStatus[ePath] == 0)
                {
                    _HalAudAtopSwitch(ePath,1);
                }
                else
                {
                    CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath %d has been opened before, error !] \n" ,__func__,0x382,ePath);
                }
                return 1;
            }
            a0 = "[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n";
            a2 = 0x378;
        }
    }
    else
    {
        a0 = "[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n";
        a2 = 0x356;
    }
    CamOsPrintf(a0,__func__,a2,ePath);
    return 0;
}

BOOL HalAudAtopClose(AudAtopPath_e ePath)
{
    int a2;
    BOOL BVar1;

    if (AUD_ATOP_NUM < ePath)
    {
        a2 = 0x38d;
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n", __FUNCTION__, a2, ePath);
        return 0;
    }
    BVar1 = _gbAtopStatus[1];
    if (ePath != AUD_ADC_MICIN)
    {
        if (ePath != AUD_ADC_LINEIN)
        {
            BVar1 = _gbAtopStatus[2];
            if (ePath == AUD_DAC_LINEOUT)
                goto LAB_00012942;
            a2 = 0x3a1;
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n", __FUNCTION__, a2, ePath);
            return 0;
        }
        if (_gbAtopStatus[0] == 0)
        {
            if ((_gbAdcActive == 0) && (_gbDacActive == 0))
                HalBachWriteReg(BACH_REG_BANK4,6,0x1800,0x1800);
            return 1;
        }
        ePath = AUD_ADC_LINEIN;
    }
    else
    {
    LAB_00012942:
        if (BVar1 == 0)
        {
            if ((_gbAdcActive == 0) && (_gbDacActive == 0))
                HalBachWriteReg(BACH_REG_BANK4,6,0x1800,0x1800);
            return 1;
        }
    }
    _HalAudAtopSwitch(ePath,0);
    if ((_gbAdcActive == 0) && (_gbDacActive == 0))
        HalBachWriteReg(BACH_REG_BANK4,6,0x1800,0x1800);
    return 1;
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
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - Gain nSel = %d not Support, error !] \n", __FUNCTION__, 966, nSel);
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

    iVar3 = ch;
    uVar2 = nSel;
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
            CamOsPrintf(uVar1,__FUNCTION__,iVar3);
            return 0;
        }
        iVar3 = 4;
        regMsk_00 = 0x70;
        regMsk = 2;
    }
    if (uVar2 >= 10)
    {
        iVar3 = 0x3f0;
        uVar1 = "[AUDIO HAL]AtopAdcGain - ERROR!! Level too large [%s ## %d] \n";
        CamOsPrintf(uVar1,__FUNCTION__,iVar3);
        return 0;
    }
    if (uVar2 >= 8)
    {
        uVar2 = uVar2 - 2 & 0xffff;
        HalBachWriteReg(BACH_REG_BANK4,16,regMsk,regMsk);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK4,16,regMsk,0);
        if (uVar2 == 2)
        {
            uVar2 = 0;
        }
        else if (uVar2 < 2)
            uVar2 = uVar2 + 1 & 0xffff;
    }
    HalBachWriteReg(BACH_REG_BANK4,'\f',regMsk_00,(U16)(uVar2 << iVar3));
    return 1;
}

BOOL HalAudAtopSetAdcMux(AudAdcSel_e eAdcSel)
{
    U16 nValue;

    switch (eAdcSel)
    {
        case AUD_ADC_SEL_LINEIN:
            nValue = 0;
            break;
        case AUD_ADC_SEL_MICIN:
            nValue = 0x77;
            break;
        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eAdcPath = %d, error !] \n", __FUNCTION__, 0x418, eAdcSel);
            return FALSE;
    }
    HalBachWriteReg(BACH_REG_BANK4, '\n', 0xff, nValue);
    _gnAdcSelect = eAdcSel;
    return TRUE;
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
    _gnI2sRxTdmWsPgm = (U8)bEnable;
    return 1;
}

BOOL HalAudI2sSaveRxTdmWsWidth(U8 nWsWidth)
{
    _gnI2sRxTdmWsWidth = nWsWidth;
    return 1;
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
    _gnI2sTxTdmWsPgm = (U8)bEnable;
    return 1;
}

BOOL HalAudI2sSaveTxTdmWsWidth(U8 nWsWidth)
{
    _gnI2sTxTdmWsWidth = nWsWidth;
    return 1;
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
    return 1;
}

BOOL HalAudI2sSetTdmDetails(AudI2s_e eI2s)
{
    return 1;
}

BOOL HalAudI2sSetKeepClk(BOOL bEnable)
{
    _gbI2sKeepClk = bEnable;
    return 1;
}

BOOL HalAudI2sSetRate(AudI2s_e eI2s, AudRate_e eRate)
{
    U16 nValue;

    switch (eRate)
    {
        case AUD_RATE_8K:
            nValue = 0;
            break;
        case AUD_RATE_16K:
            nValue = 1;
            break;
        case AUD_RATE_32K:
            nValue = 2;
            break;
        case AUD_RATE_48K:
            nValue = 3;
            break;
        default:
            CamOsPrintf("[AUDIO HAL]HalAudI2sSetRate - ERROR I2S-Tx Sample Rate errors [%s ## %d] \n", __FUNCTION__, 0x495);
            return 0;
    }
    HalBachWriteReg(BACH_REG_BANK2,',',3,nValue);
    return 1;
}

BOOL HalAudI2sSetTdmMode(AudI2s_e eI2s, AudI2sMode_e eMode)
{
    if (eMode != AUD_I2S_MODE_I2S)
    {
        if (eMode != AUD_I2S_MODE_TDM)
            return 0;
        if (eI2s < AUD_I2S_NUM)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S can\'t be TDM mode !] \n", __FUNCTION__, 0x4b9);
            return 0;
        }
    }
    else if (eI2s < AUD_I2S_NUM)
    {
        _gaI2sCfg[eI2s].eMode = AUD_I2S_MODE_I2S;
        return 1;
    }
    CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 0x4b3, eI2s);
    return 0;
}

BOOL HalAudI2sSetMsMode(AudI2s_e eI2s, AudI2sMsMode_e eMsMode)
{
    if (eMsMode != AUD_I2S_MSMODE_MASTER)
    {
        if (eMsMode != AUD_I2S_MSMODE_SLAVE)
            return 0;
        if (eI2s < AUD_I2S_NUM)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S can\'t be slave !] \n", __FUNCTION__, 0x4de);
            return 0;
        }
    }
    else if (eI2s < AUD_I2S_NUM)
    {
        _gaI2sCfg[eI2s].eMsMode = AUD_I2S_MSMODE_MASTER;
        return 1;
    }
    CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 0x4d8, eI2s);
    return 0;
}

BOOL HalAudI2sSetFmt(AudI2s_e eI2s, AudI2sFmt_e eFmt)
{
    U8 nAddr;
    U16 nValue;

    if (eFmt == AUD_I2S_FMT_I2S)
    {
        if (eI2s != AUD_I2S_CODEC_RX)
        {
            if (eI2s != AUD_I2S_CODEC_TX) goto LAB_00012c92;
            nValue = 0;
            goto LAB_00012cbc;
        }
        nValue = 0;
    }
    else
    {
        if (eFmt != AUD_I2S_FMT_LEFT_JUSTIFY)
        {
            return 0;
        }
        if (eI2s != AUD_I2S_CODEC_RX)
        {
            if (eI2s != AUD_I2S_CODEC_TX)
            {
LAB_00012c92:
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n",__func__, 0x501,eI2s);
                return 0;
            }
            nValue = 0x4000;
LAB_00012cbc:
            nAddr = '&';
            goto LAB_00012cc0;
        }
        nValue = 0x4000;
    }
    nAddr = '$';
LAB_00012cc0:
    HalBachWriteReg(BACH_REG_BANK1,nAddr,0x4000,nValue);
    _gaI2sCfg[eI2s].eFormat = eFmt;
    return 1;
}

BOOL HalAudI2sSetWidth(AudI2s_e eI2s, AudBitWidth_e eWidth)
{
    if (eWidth != AUD_BITWIDTH_16)
    {
        if (eWidth != AUD_BITWIDTH_32)
            return 0;
        if (eI2s < AUD_I2S_NUM)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S can\'t be 32Bits !] \n", __FUNCTION__, 0x527);
            return 0;
        }
    }
    else if (eI2s < AUD_I2S_NUM)
    {
        _gaI2sCfg[eI2s].eWidth = AUD_BITWIDTH_16;
        return 1;
    }
    CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 0x521, eI2s);
    return 0;
}

BOOL HalAudI2sSetChannel(AudI2s_e eI2s, U16 nChannel)
{
    if (nChannel != 2)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S is always 2 channel, nChannel = %d, error !] \n" ,__func__,0x534,(u32)nChannel);
        return 0;
    }
    _gaI2sCfg[eI2s].nChannelNum = nChannel;
    return 1;
}

BOOL HalAudI2sSetWireMode(AudI2s_e eI2s, AudWireMode_e eWireMode)
{
    if (eWireMode == AUD_I2S_WIRE_6)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S is always 4 wire, eWireMode = %d, error !] \n", __func__,0x540,1);
    }
    if (AUD_I2S_CODEC_TX < eI2s)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n",__func__, 0x54a,eI2s);
        return 0;
    }
    _gaI2sCfg[eI2s].eWireMode = eWireMode;
    return 1;
}

BOOL HalAudI2sSetTdmSlotConfig(AudI2s_e eI2s, U16 nSlotMsk, AudTdmChnMap_e eMap)
{
    return 1;
}

BOOL HalAudI2sEnableMck(AudI2s_e eI2s, BOOL bEnable)
{
    return 1;
}

BOOL HalAudI2sSetMck(AudI2s_e eI2s, AudI2sMck_e MckMux)
{
    return 1;
}

BOOL HalAudI2sEnable(AudI2s_e eI2s, BOOL bEnable)
{
    return 1;
}

BOOL HalAudDmaSetRate(AudDmaChn_e eDmaChannel, AudRate_e eRate)
{
    char *a0;
    S8 gainRegValue;
    int a2;
    U16 UVar1;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        switch (eRate)
        {
            case AUD_RATE_8K:
                HalBachWriteReg(BACH_REG_BANK1,2,0x300,0);
                UVar1 = 0;
                break;
            case AUD_RATE_16K:
                HalBachWriteReg(BACH_REG_BANK1,2,0x300,0x100);
                UVar1 = 0x400;
                break;
            case AUD_RATE_32K:
                HalBachWriteReg(BACH_REG_BANK1,2,0x300,0x200);
                UVar1 = 0x800;
                break;
            case AUD_RATE_48K:
                HalBachWriteReg(BACH_REG_BANK1,2,0x300,0x300);
                UVar1 = 0xc00;
                break;
            default:
                a0 = "[AUDIO HAL]Function - %s # %d - AUD_DMA_WRITER1 eRate = %d, error !] \n";
                a2 = 0x59c;
                eDmaChannel = eRate;
                CamOsPrintf(a0,__func__,a2,eDmaChannel);
                return 0;
        }
        HalBachWriteReg(BACH_REG_BANK1,2,0xc00,UVar1);
        if (_gbIsDmicUsed == 1)
        {
            HalAudDpgaSetGainOffset(AUD_DPGA_ADC,-1,0);
            HalAudDpgaSetGainOffset(AUD_DPGA_AEC1,-1,1);
            return 1;
        }
        if (eRate == AUD_RATE_48K)
        {
            HalAudDpgaSetGainOffset(AUD_DPGA_ADC,-1,0);
            HalAudDpgaSetGainOffset(AUD_DPGA_AEC1,-1,1);
            HalAudDpgaSetGainOffset(AUD_DPGA_DEC1,0,0);
            gainRegValue = 0;
        }
        else
        {
            HalAudDpgaSetGainOffset(AUD_DPGA_ADC,-4,0);
            HalAudDpgaSetGainOffset(AUD_DPGA_AEC1,-4,1);
            HalAudDpgaSetGainOffset(AUD_DPGA_DEC1,-3,0);
            gainRegValue = -3;
        }
        HalAudDpgaSetGainOffset(AUD_DPGA_DEC1,gainRegValue,1);
    }
    else
    {
        if (eDmaChannel != AUD_DMA_READER1)
        {
            a0 = "[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n";
            a2 = 0x5f4;
            CamOsPrintf(a0,__func__,a2,eDmaChannel);
            return 0;
        }
        switch (eRate)
        {
            case AUD_RATE_8K:
                UVar1 = 0;
                break;
            case AUD_RATE_11K:
                UVar1 = 0x10;
                break;
            case AUD_RATE_12K:
                UVar1 = 0x20;
                break;
            case AUD_RATE_16K:
                UVar1 = 0x30;
                break;
            case AUD_RATE_22K:
                UVar1 = 0x40;
                break;
            case AUD_RATE_24K:
                UVar1 = 0x50;
                break;
            case AUD_RATE_32K:
                UVar1 = 0x60;
                break;
            case AUD_RATE_44K:
                UVar1 = 0x70;
                break;
            case AUD_RATE_48K:
                UVar1 = 0x80;
                break;
            default:
                a0 = "[AUDIO HAL]Function - %s # %d - AUD_DMA_READER1 eRate = %d, error !] \n";
                a2 = 0x5ee;
                eDmaChannel = eRate;
                CamOsPrintf(a0,__func__,a2,eDmaChannel);
                return 0;
        }
        HalBachWriteReg(BACH_REG_BANK1,2,0xf0,UVar1);
    }
    return 1;
}

BOOL HalAudDmaReset(AudDmaChn_e eDmaChannel)
{
    U8 nAddr;

    if (eDmaChannel != AUD_DMA_WRITER1)
    {
        if (eDmaChannel != AUD_DMA_READER1)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", "_HalAudDmaReInit", 0x162, eDmaChannel);
            return 1;
        }
        HalBachWriteReg(BACH_REG_BANK1,0x82,0x2000,0);
        HalBachWriteReg(BACH_REG_BANK1,0x82,0x4000,0x4000);
        nAddr = 0x82;
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK1,0x92,0x2000,0);
        HalBachWriteReg(BACH_REG_BANK1,0x92,0x4000,0x4000);
        nAddr = 0x92;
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

    if (eDmaChannel != AUD_DMA_WRITER1)
    {
        if (eDmaChannel == AUD_DMA_READER1)
        {
            if (bEnable != 0)
            {
                HalBachWriteReg(BACH_REG_BANK1,0x80,2,2);
                CamOsUsDelay(10);
                UVar1 = 0x8000;
                nAddr = 0x82;
                regMsk = 0x8000;
            }
            else
            {
                HalBachWriteReg(BACH_REG_BANK1,0x82,0x8000,0);
                regMsk = 2;
                nAddr = 0x80;
                UVar1 = 0;
            }
            HalBachWriteReg(BACH_REG_BANK1,nAddr,regMsk,UVar1);
            BVar2 = 1;
        }
        else
        {
            BVar2 = 0;
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 1561, eDmaChannel);
        }
    }
    else
    {
        UVar1 = (bEnable == 0) ? 0 : 0x8000;
        BVar2 = 1;
        HalBachWriteReg(BACH_REG_BANK1,0x92,0x8000,UVar1);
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
        uVar2 = (bDatatrigger != 0) ? UVar1 | 0x4000 : UVar1 & 0xbfff;
        if (bDataboundary != 0)
        {
            UVar1 = uVar2 | 0x800;
        }
        else
            UVar1 = uVar2 & 0xf7ff;
        BVar3 = 1;
        HalBachWriteReg(BACH_REG_BANK1,0x80,0x4800,UVar1);
        return BVar3;
    }
    if (eDmaChannel == AUD_DMA_READER1)
    {
        UVar1 = HalBachReadReg(BACH_REG_BANK1,0x80);
        uVar2 = (bDatatrigger != 0) ? UVar1 | 0x2000 : UVar1 & 0xdfff;
        if (bDataboundary != 0)
        {
            UVar1 = uVar2 | 0x400;
        }
        else
            UVar1 = uVar2 & 0xfbff;
        HalBachWriteReg(BACH_REG_BANK1,0x80,0x2400,UVar1);
        return 1;
    }
    return 0;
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

    if (eDmaChannel != AUD_DMA_WRITER1)
    {
        if (eDmaChannel != AUD_DMA_READER1)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 1623, eDmaChannel);
            return 1;
        }
        HalBachWriteReg(BACH_REG_BANK1,0x80,0x100,0x100);
        regMsk = 0x100;
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK1,0x80,0x200,0x200);
        regMsk = 0x200;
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
        if (UVar1 < 9)
        {
            UVar1 = 0;
        }
        else
        {
            UVar1 = UVar1 - 8;
        }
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
    U8 nAddr;
    u32 uVar2;

    uVar2 = (nDataSize & 0x7ffff) >> 3;
    if (uVar2 != 0)
    {
        UVar1 = (U16)((nDataSize << 0xd) >> 0x10);
        if (eDmaChannel == AUD_DMA_WRITER1)
        {
            HalBachWriteReg(BACH_REG_BANK1,0x98,0xffff,UVar1);
            UVar1 = HalBachReadReg(BACH_REG_BANK1,0x92);
            if ((UVar1 & 0x2000) == 0)
            {
                nAddr = 0x92;
                UVar1 = 0x2000;
                HalBachWriteReg(BACH_REG_BANK1,nAddr,0x2000,UVar1);
                return uVar2 << 3;
            }
            nAddr = 0x92;
        }
        else
        {
            if (eDmaChannel != AUD_DMA_READER1)
            {
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 0x69d, eDmaChannel);
                return 0;
            }
            HalBachWriteReg(BACH_REG_BANK1,0x88,0xffff,UVar1);
            UVar1 = HalBachReadReg(BACH_REG_BANK1,0x82);
            if ((UVar1 & 0x2000) == 0)
            {
                nAddr = 0x82;
                UVar1 = 0x2000;
                HalBachWriteReg(BACH_REG_BANK1,nAddr,0x2000,UVar1);
                return uVar2 << 3;
            }
            nAddr = 0x82;
        }
        UVar1 = 0;
        HalBachWriteReg(BACH_REG_BANK1,nAddr,0x2000,UVar1);
        return uVar2 << 3;
    }
    return 0;
}

BOOL HalAudDmaSetPhyAddr(AudDmaChn_e eDmaChannel, U32 nBufAddrOffset, U32 nBufSize)
{
    char *pcVar1;
    u32 uVar2;

    if (nBufSize < 0x80000)
    {
        if ((nBufSize & 7) == 0)
        {
            if ((nBufAddrOffset & 7) != 0)
            {
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - Buf addr must be multiple of MIU_WORD_BYTE_SIZE, nBufAddrOffset = %u, error !] \n", __func__, 0x6b9, nBufAddrOffset);
                return 0;
            }
            if (eDmaChannel != AUD_DMA_WRITER1)
            {
                if (eDmaChannel == AUD_DMA_READER1)
                {
                    HalBachWriteReg(BACH_REG_BANK1,0x82,0xfff,(u16)((nBufAddrOffset << 0x11) >> 0x14));
                    HalBachWriteReg(BACH_REG_BANK1,0x84,0x7fff,(u16)((nBufAddrOffset << 2) >> 0x11));
                    HalBachWriteReg(BACH_REG_BANK1,0x86,0xffff,(U16)((nBufSize << 0xd) >> 0x10));
                    return 1;
                }
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __func__, 0x6d4, eDmaChannel);
            }
            else
            {
                HalBachWriteReg(BACH_REG_BANK1,0x92,0xfff,(u16)((nBufAddrOffset << 0x11) >> 0x14));
                HalBachWriteReg(BACH_REG_BANK1,0x94,0x7fff,(u16)((nBufAddrOffset << 2) >> 0x11));
                HalBachWriteReg(BACH_REG_BANK1,0x96,0xffff,(U16)((nBufSize << 0xd) >> 0x10));
            }
            return 1;
        }
        pcVar1 = "[AUDIO HAL]Function - %s # %d - Buf size must be multiple of MIU_WORD_BYTE_SIZE, nBufSize = %u, error !] \n" ;
        uVar2 = 0x6b3;
    }
    else
    {
        pcVar1 = "[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, BufSize overflow ! error !] \n";
        uVar2 = 0x6ad;
    }
    CamOsPrintf(pcVar1,__func__,uVar2,nBufSize);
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
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __func__,0x6e7,eDmaChannel);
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
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __func__,0x6fa,eDmaChannel);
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
    char *a0;
    u32 uVar1;
    AudMchClkRef_e AVar2;
    u32 uVar3;
    int iVar4;
    int a2;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    short sVar9;

    AVar2 = (AudMchClkRef_e)nChNum;
    if (AVar2 == AUD_MCH_CLK_REF_NUM)
    {
        sVar9 = 0;
    }
    else if (AVar2 == 2)
    {
        sVar9 = 1;
    }
    else if (AVar2 != 4)
    {
        if (AVar2 != 8)
        {
            a0 = "[AUDIO HAL] Set Mch Channel Num - ERROR! [%s ## %d] nCh = %d\n";
            iVar4 = 0x725;
            eMchClkRef = AVar2;
            CamOsPrintf(a0,__func__,iVar4,eMchClkRef);
            return 0;
        }
        sVar9 = 3;
    }
    else
        sVar9 = 2;
    if (eMchClkRef != AUD_MCH_CLK_REF_ADC)
    {
        a0 = "[AUDIO HAL] Set Mch Clock Ref - ERROR! [%s ## %d] eMchClkRef = %d\n";
        iVar4 = 0x730;
        CamOsPrintf(a0,__func__,iVar4,eMchClkRef);
        return 0;
    }
    iVar4 = *mch_sel;
    if (iVar4 != 1)
    {
        if (iVar4 != 0)
        {
            if (iVar4 != 2)
            {
                uVar7 = 0;
                if (iVar4 != 0xff)
                {
                    CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue", 0x291, iVar4);
                    uVar5 = 0;
                    uVar7 = uVar5;
                    goto LAB_0001328c;
                }
            }
            else
                uVar7 = 3;
            goto LAB_00013276;
        }
        uVar5 = 1;
        uVar7 = uVar5;
    }
    else
    {
        uVar7 = 2;
    LAB_00013276:
        uVar5 = 1;
    }
LAB_0001328c:
    iVar4 = mch_sel[1];
    if (iVar4 != 1)
    {
        if (iVar4 != 0)
        {
            if (iVar4 == 2)
            {
                uVar8 = 3;
            }
            else
            {
                if (iVar4 != 0xff)
                {
                    uVar6 = 0;
                    CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue", 0x291, iVar4);
                    uVar8 = uVar6;
                    goto LAB_000132c0;
                }
                uVar8 = 0;
            }
            goto LAB_000132a8;
        }
        uVar6 = 1;
        uVar8 = uVar6;
    }
    else
    {
        uVar8 = 2;
    LAB_000132a8:
        uVar6 = 1;
    }
LAB_000132c0:
    iVar4 = mch_sel[2];
    if (iVar4 == 1)
    {
        uVar1 = 1;
        uVar3 = uVar1;
        goto LAB_0001330e;
    }
    if (iVar4 == 0)
    {
        iVar4 = 0;
        a2 = 0x25e;
    override_prt_132f4_53c1678c:
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchChBind = %d, eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue", a2, 2, iVar4);
    }
    else
    {
        if (iVar4 == 2)
        {
            a2 = 0x27b;
            iVar4 = 2;
            goto override_prt_132f4_53c1678c;
        }
        if (iVar4 == 0xff)
        {
            uVar1 = 1;
            uVar3 = 0;
            goto LAB_0001330e;
        }
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchSel = %d, error !] \n", "_HalAudDmaGetMchSelConfigValue", 0x291, iVar4);
    }
    uVar1 = 0;
    uVar3 = uVar1;
LAB_0001330e:
    if ((uVar6 & uVar5 & uVar1) != 1)
        return 0;
    if (eMchSet != AUD_MCH_SET_W1)
        return 0;
    HalBachWriteReg(BACH_REG_BANK2,0x96,0x1000,(U16)(uVar3 << 0xc));
    HalBachWriteReg(BACH_REG_BANK2,0x96,0xc00,(U16)(uVar8 << 10));
    HalBachWriteReg(BACH_REG_BANK2,0x96,0x300,(U16)(uVar7 << 8));
    HalBachWriteReg(BACH_REG_BANK2,0x96,0xc0,0x40);
    HalBachWriteReg(BACH_REG_BANK2,0x96,0xc,sVar9 << 2);
    return 1;
}

BOOL HalAudDmaMonoEnable(AudDmaChn_e eDmaChannel, BOOL bEnable)
{
    U16 regMsk;
    U16 nValue;

    if (eDmaChannel == AUD_DMA_WRITER1)
    {
        regMsk = 0x4000;
        nValue = (bEnable == 0) ? 0 : 0x4000;
    }
    else
    {
        if (eDmaChannel != AUD_DMA_READER1)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 0x75f, eDmaChannel);
            return 1;
        }
        nValue = (bEnable != 0) ? 0xa000 : 0;
        regMsk = 0xa000;
    }
    HalBachWriteReg(BACH_REG_BANK1,0xee,regMsk,nValue);
    return 1;
}

void HalAudDpgaCtrl(AudDpga_e eDpga, BOOL bEnable, BOOL bMute, BOOL bFade)
{
    U16 nValue;
    U8 nAddr;

    switch(eDpga)
    {
        case AUD_DPGA_MMC1:
        nAddr = '@';
        break;
        case AUD_DPGA_ADC:
        nAddr = 'H';
        break;
        case AUD_DPGA_AEC1:
        nAddr = 'P';
        break;
        case AUD_DPGA_DEC1:
        nAddr = '`';
        break;
        default:
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDpga = %d, error !] \n",__func__,0x77e, eDpga);
        return;
    }
    nValue = (U16)(bEnable != 0);
    if (bMute != 0)
    {
        nValue = nValue | 4;
    }
    if (bFade != 0)
    {
        nValue = nValue | 2;
    }
    HalBachWriteReg(BACH_REG_BANK1,nAddr,7,nValue);
    HalBachWriteReg(BACH_REG_BANK1,nAddr,0x38,0x30);
}

BOOL HalAudDpgaSetGain(AudDpga_e eDpga, S8 gain, S8 ch)
{
    u16 uVar1;
    U16 nValue;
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
    if (iVar2 < 0x23)
    {
        if (iVar2 < -0x3f)
        {
            uVar4 = 0x7f;
            goto LAB_000138ac;
        }
    }
    else
    {
        iVar2 = 0x22;
    }
    uVar4 = iVar2 * 0xfe & 0xff;
LAB_000138ac:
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
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n",__func__,iVar3);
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
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n",__func__,iVar3);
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
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n",__func__,iVar3);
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
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n",__func__,iVar3);
        }
        regMsk = 0xffff;
        nAddr = 'b';
        break;
        default:
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDpga = %d, error !] \n",__func__,0x7f9, eDpga) ;
        return 0;
    }
    HalBachWriteReg(BACH_REG_BANK1,nAddr,regMsk,nValue);
    return 1;
}

BOOL HalAudDpgaSetGainOffset(AudDpga_e eDpga, S8 gainRegValue, S8 ch)
{
    U16 nValue;
    U8 nAddr;
    U16 regMsk;
    int iVar1;
    u32 uVar2;

    iVar1 = (int)ch;
    if (eDpga == AUD_DPGA_ADC)
    {
        if (iVar1 != 0)
        {
            return 1;
        }
    }
    else if ((eDpga == AUD_DPGA_AEC1) && (iVar1 != 1))
    {
        return 1;
    }
    uVar2 = clamp_t(int, (int)gainRegValue, -16, 15);
    uVar2 = uVar2 & 0xff;
    switch(eDpga)
    {
        case AUD_DPGA_MMC1:
        nValue = HalBachReadReg(BACH_REG_BANK1,'@');
        if (iVar1 == 0)
        {
            nValue = nValue & 0xf800 | (u16)(uVar2 << 6);
        }
        else if (iVar1 == 1)
        {
            nValue = nValue & 0x7c0 | (u16)(uVar2 << 0xb);
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n",__func__,iVar1);
        }
        regMsk = 0xffc0;
        nAddr = '@';
        break;
        case AUD_DPGA_ADC:
        nValue = HalBachReadReg(BACH_REG_BANK1,'H');
        if (iVar1 == 0)
        {
            nValue = nValue & 0xf800 | (u16)(uVar2 << 6);
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n",__func__,iVar1);
        }
        regMsk = 0x7c0;
        nAddr = 'H';
        break;
        case AUD_DPGA_AEC1:
        nValue = HalBachReadReg(BACH_REG_BANK1,'P');
        if (iVar1 == 1)
        {
            nValue = nValue & 0xf800 | (u16)(uVar2 << 6);
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n",__func__,iVar1);
        }
        regMsk = 0x7c0;
        nAddr = 'P';
        break;
        case AUD_DPGA_DEC1:
        nValue = HalBachReadReg(BACH_REG_BANK1,'`');
        if (iVar1 == 0)
        {
            nValue = nValue & 0xf800 | (u16)(uVar2 << 6);
        }
        else if (iVar1 == 1)
        {
            nValue = nValue & 0x7c0 | (u16)(uVar2 << 0xb);
        }
        else
        {
            CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n",__func__,iVar1);
        }
        regMsk = 0xffc0;
        nAddr = '`';
        break;
        default:
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDpga = %d, error !] \n",__func__, 0x87b,eDpga);
        return 0;
    }
    HalBachWriteReg(BACH_REG_BANK1,nAddr,regMsk,nValue);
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
    _gbIsDmicUsed = bEn;
    return 1;
}

BOOL HalAudDigMicSetChannel(U16 nCh)
{
    return 1;
}

BOOL HalAudDigMicSetRate(AudRate_e eRate)
{
    U16 nValue;

    if (eRate == AUD_RATE_16K)
    {
        nValue = 1;
    }
    else if (eRate == AUD_RATE_32K)
    {
        nValue = 2;
    }
    else
    {
        if (eRate != AUD_RATE_8K)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eRate = %d, error !] \n",__func__, 0x8ba,eRate);
            return 0;
        }
        nValue = 0;
    }
    HalBachWriteReg(BACH_REG_BANK2,':',3,nValue);
    return 1;
}

BOOL HalAudDigMicSetGain(S8 gain, S8 ch)
{
    if (gain > 34)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - gain = %d, max = %d, error !] \n",__FUNCTION__,0x8c6,gain,34);
        gain = 34;
    }
    else if (gain < -64)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - gain = %d, min = %d,error !] \n",__FUNCTION__,0x8cc,gain,-64);
        gain = -64;
    }
    if (ch == 0)
        HalAudDpgaSetGain(AUD_DPGA_ADC,gain,ch);
    else if (ch == 1)
        HalAudDpgaSetGain(AUD_DPGA_AEC1,gain,ch);
    else
        CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n",__FUNCTION__,ch);
    return 1;
}

BOOL HalAudCfgI2sIfPrivateCb(void *pPriData)
{
    return 1;
}

BOOL HalAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain)
{
    U16 UVar1;
    BOOL BVar2;

    if (eDmaChannel != AUD_DMA_WRITER1)
    {
        if (eDmaChannel == AUD_DMA_READER1)
        {
            UVar1 = (bEnable == 0) ? 0 : 0x8000;
            HalBachWriteReg(BACH_REG_BANK1,0xea,0x8000,UVar1);
            HalBachWriteReg(BACH_REG_BANK1,0xea,0x6000,0x6000);
            HalBachWriteReg(BACH_REG_BANK1,0xea,0x1000,0);
            HalBachWriteReg(BACH_REG_BANK1,0xea,0xf0,gain << 4);
            HalBachWriteReg(BACH_REG_BANK1,0xea,0xf,freq);
            BVar2 = 1;
        }
        else
        {
            BVar2 = 0;
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 0x8fd, eDmaChannel);
        }
    }
    else
    {
        UVar1 = (bEnable == 0) ? 0 : 0x8000;
        HalBachWriteReg(BACH_REG_BANK1,0xea,0x8000,UVar1);
        HalBachWriteReg(BACH_REG_BANK1,0xea,0x6000,0x6000);
        HalBachWriteReg(BACH_REG_BANK1,0xea,0x1000,0x1);
        HalBachWriteReg(BACH_REG_BANK1,0xea,0xf0,gain << 4);
        BVar2 = 1;
        HalBachWriteReg(BACH_REG_BANK1,0xea,0xf,freq);
    }
    return BVar2;
}

BOOL HalAud2Hdmi(BOOL bEnable)
{
    return 1;
}

BOOL HalAudPriSetPadMuxI2s(S32 nPadMuxMode)
{
    _gaPadMuxMode[1] = nPadMuxMode;
    _gaPadMuxMode[2] = nPadMuxMode;
    return 1;
}

BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode)
{
    _gaPadMuxMode[AUD_PAD_MUX_DMIC] = nPadMuxMode;
    return TRUE;
}

BOOL HalAudPriTemplateFp(S32 temp)
{
    return 1;
}
