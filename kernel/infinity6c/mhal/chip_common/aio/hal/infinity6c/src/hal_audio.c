#include "cam_os_wrapper.h"
#include "../../../drv/pub/mhal_audio_common.h"
#include "../../common/hal_audio_common.h"
#include "../pub/hal_audio_sys.h"
#include "../pub/hal_audio_reg.h"
#include "../pub/hal_audio_types.h"
#include "../../common/hal_audio_api.h"
#include "../../common/hal_audio_os_api.h"

static inline void _UDelay(U32 u32MicroSeconds);
static inline void _MSleep(U32 u32MilliSeconds);
static inline int _HalAudSysInit(void);
static inline int _HalAudAtopInit(void);
static inline int _HalAudStereoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode);
static inline int _HalAudMonoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode);
static inline int _HalAudDmaFirstInit(void);
static inline int _HalAudDmaWrMchInit(void);
static inline int _HalAudDmicRegInit(void);
static inline int _HalAudDpgaInit(void);
static inline int _HalAudIntEnable(void);
static inline int _HalAudAtopAdc(CHIP_AI_ADC_e eAdc, BOOL bEnable);
static inline int _HalAudAtopDac(CHIP_AO_DAC_e eDac, BOOL bEnable);
static inline int _HalAudAtopEnableRef(BOOL bEnable);
static inline int _HalAudAtopEnablePreamp(CHIP_AI_ADC_e eAdc, BOOL bEnable);
static inline int _HalAudAtopSwitch(CHIP_AIO_ATOP_e eAtop, BOOL bEnable);
static inline int _HalAudDmaReInit(CHIP_AIO_DMA_e eAioDma);
static inline int _HalAudDmaRdIntEnable(CHIP_AIO_DMA_e eAioDma, BOOL bUnderrun, BOOL bEmpty);
static inline int _HalAudDmaWrIntEnable(CHIP_AIO_DMA_e eAioDma, BOOL bOverrun, BOOL bFull);
static inline int _HalAudDmaGetRdInt(CHIP_AIO_DMA_e eAioDma, BOOL *bUnderrun, BOOL *bEmpty);
static inline int _HalAudDmaGetWrInt(CHIP_AIO_DMA_e eAioDma, BOOL *bOverrun, BOOL *bFull);
static inline int _HalAudDmaRdGetFlags(CHIP_AIO_DMA_e eAioDma, BOOL *pbUnderrun, BOOL *pbEmtpy, BOOL *pbLocalEmpty);
static inline int _HalAudDmaWrGetFlags(CHIP_AIO_DMA_e eAioDma, BOOL *pbOverrun, BOOL *pbFull, BOOL *pbLocalFull);
static U32 _HalAudDmaGetRawMiuUnitLevelCnt(CHIP_AIO_DMA_e eAioDma);
static inline int _HalAudDmaGetMchSelConfigValue(AudMchSel_e eMchSel, U16 *nChSel, EN_CHIP_AI_MCH eMchSet);
static U32 _HalAudBckCalculate(AudRate_e eRate, AudBitWidth_e enI2sWidth, U16 Chn);
static int _HalAudI2sSetBck(CHIP_AIO_I2S_e eAioI2s, U32 nNfValue);
static inline int _HalAudMckCalculate(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck);
static inline int _HalAudDpgaCalGain(S8 s8Gain, U8 *pU8GainIdx);
static inline int _HalAudSetAiPathCoreDmaA(U8 nDmaCh, AI_CH_e eAiCh);
static inline int _HalAudSetAoPathCoreDmaA(U8 nDmaCh, AO_CH_e eAoCh);
static inline int _HalAudDmaWrConfigMchCore(EN_CHIP_AI_MCH eMchSet, U16 nChNum, AudMchClkRef_e eMchClkRef, AudMchSel_e *mch_sel);
static inline void _HalAudKeepDpgaGainCompatible(AudRate_e eRate);
static inline BOOL _HalAudSetHpf(AudHpfDev_e eHfpDev, U8 level);
static int _HalAudAoaSelectDpgaByIf(AO_CH_e eAoCh, int *dpga);
static int _HalAudAoDirectSelectDpgaByIf(AO_CH_e eAoCh, int *dpga);
static inline void _HalHwBitMaskEnable(void);
int HalAudMainInit(void);
int HalAudMainDeInit(void);
int HalAudSetAiPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh);
int HalAudSetAoPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh);
int HalAudAoDetach(CHIP_AIO_DMA_e eAioDma, AO_CH_e aoch);
int HalAudAoSetChannelMode(CHIP_AIO_DMA_e eAioDma, BOOL nChannels, AudAoChMode_e enChMode);
int HalAudSetMux(AudMux_e eMux, U8 nChoice);
void HalAudDirectDmaRateSet(int nSampleRate);
int HalAudAtopOpen(CHIP_AIO_ATOP_e eAtop);
int HalAudAtopClose(CHIP_AIO_ATOP_e eAtop);
int HalAudAtopMicAmpGain(CHIP_AI_ADC_e eAdc, U16 nSel);
int HalAudAtopSetAdcGain(CHIP_AI_ADC_e eAdc, U16 nSel);
inline int HalAudAtopSetAdcMux(CHIP_AI_ADC_e eAdc, CHIP_ADC_MUX_e eAdcMux);
int HalAudI2sSetPcmMode(BOOL bEnable);
int HalAudI2sSaveRxTdmWsPgm(BOOL bEnable);
int HalAudI2sGetRxTdmWsPgm(U8 *bEnable);
int HalAudI2sSaveTxTdmWsPgm(BOOL bEnable);
int HalAudI2sGetTxTdmWsPgm(U8 *bEnable);
int HalAudI2sSaveTdmWsPgm(AUDIO_TDM_e nTdm, BOOL bEnable);
long int *HalAudI2sGetTdmWsPgm(void);
int HalAudI2sSaveRxTdmWsWidth(U8 nWsWidth);
int HalAudI2sGetRxTdmWsWidth(U8 *nWsWidth);
int HalAudI2sSaveTxTdmWsWidth(U8 nWsWidth);
int HalAudI2sGetTxTdmWsWidth(U8 *nWsWidth);
int HalAudI2sSaveTdmWsWidth(AUDIO_TDM_e nTdm, U8 nWsWidth);
long int *HalAudI2sGetTdmWsWidth(void);
int HalAudI2sSaveRxTdmWsInv(BOOL bEnable);
int HalAudI2sGetRxTdmWsInv(U8 *bEnable);
int HalAudI2sSaveTxTdmWsInv(BOOL bEnable);
int HalAudI2sGetTxTdmWsInv(U8 *bEnable);
int HalAudI2sSaveTdmWsInv(AUDIO_TDM_e nTdm, BOOL bEnable);
long int *HalAudI2sGetTdmWsInv(void);
int HalAudI2sSaveTdmBckInv(AUDIO_TDM_e nTdm, BOOL bEnable);
long int *HalAudI2sGetTdmBckInv(void);
int HalAudI2sSaveRxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4);
int HalAudI2sGetRxTdmChSwap(U8 *nSwap);
int HalAudI2sSaveTxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4);
int HalAudI2sGetTxTdmChSwap(U8 *nSwap);
int HalAudI2sSaveTdmChSwap(AUDIO_TDM_e nTdm, U8 nSwap_0_2, U8 nSwap_0_4, U8 nSwap_L_R, U8 nSwap_0_8);
long int *HalAudI2sGetTdmChSwap(void);
int HalAudI2sSaveTxTdmActiveSlot(U16 nActiveSlot);
int HalAudI2sGetTxTdmActiveSlot(U16 *nActiveSlot);
int HalAudI2sSetTdmDetails(CHIP_AIO_I2S_e eAioI2s);
int HalAudI2sEnableBck(CHIP_AIO_I2S_e eAioI2s, BOOL bEn);
int HalAudI2sSetRate(CHIP_AIO_I2S_e eAioI2s, AudRate_e eRate);
int HalAudI2sSetClkRef(CHIP_AIO_I2S_e eAioI2s, AudI2sClkRef_e eI2sClkRef);
int HalAudI2sSetTdmMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMode_e enI2sMode);
int HalAudI2sSetMsMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMsMode_e eMsMode);
int HalAudI2sSetFmt(CHIP_AIO_I2S_e eAioI2s, AudI2sFmt_e enI2sFmt);
int HalAudI2sSetWidth(CHIP_AIO_I2S_e eAioI2s, AudBitWidth_e enI2sWidth);
int HalAudI2sSetChannel(CHIP_AIO_I2S_e eAioI2s, U16 nChannel);
int HalAudI2sSetWireMode(CHIP_AIO_I2S_e eAioI2s, AudWireMode_e eWireMode);
int HalAudI2sSetTdmSlotConfig(CHIP_AIO_I2S_e eAioI2s, U16 nSlotMsk, AudTdmChnMap_e eMap);
int HalAudI2sEnableMck(CHIP_AIO_I2S_e eAioI2s, BOOL bEn);
int HalAudI2sSetMck(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck);
BOOL HalAudSetHpf(AudHpfDev_e eHfpDev, U8 level);
int HalAudDmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate);
int HalAudDmaGetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e *eRate, U32 *nRate);
int HalAudDmaReset(CHIP_AIO_DMA_e eAioDma);
inline int HalAudDmaEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEnable);
int HalAudDmaPause(CHIP_AIO_DMA_e eAioDma);
int HalAudDmaResume(CHIP_AIO_DMA_e eAioDma);
int HalAudDmaIntEnable(CHIP_AIO_DMA_e eAioDma, BOOL bDatatrigger, BOOL bDataboundary);
int HalAudDmaGetInt(CHIP_AIO_DMA_e eAioDma, BOOL *bDatatrigger, BOOL *bDataboundary);
int HalAudDmaClearInt(CHIP_AIO_DMA_e eAioDma);
U32 HalAudDmaGetLevelCnt(CHIP_AIO_DMA_e eAioDma);
U32 HalAudDmaGetRawLevelCnt(CHIP_AIO_DMA_e eAioDma);
U32 HalAudDmaTrigLevelCnt(CHIP_AIO_DMA_e eAioDma, U32 nDataSize);
int HalAudDmaSetPhyAddr(CHIP_AIO_DMA_e eAioDma, U64 nBufAddrOffset, U32 nBufSize);
int HalAudDmaAiSetThreshold(CHIP_AIO_DMA_e eAioDma, U32 nOverrunTh);
int HalAudDmaAoSetThreshold(CHIP_AIO_DMA_e eAioDma, U32 nUnderrunTh);
int HalAudDmaGetFlags(CHIP_AIO_DMA_e eAioDma, BOOL *pbDatatrigger, BOOL *pbDataboundary, BOOL *pbLocalData);
int HalAudAiSetClkRefAndMch(AI_ATTACH_t *aiAttach);
int HalAudAoSetClkRef(AO_ATTACH_t *aoAttach);
int HalAudConfigSrcInputClock(AudRate_e nRate);
int HalAudAoSetClkUnRef(AO_ATTACH_t *aoAttach);
inline int HalAudDmaMonoEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEn, BOOL bMonoCopyEn);
int HalAudDpgaCtrl(EN_CHIP_DPGA eDpga, BOOL bEnable, BOOL bMute, BOOL bFade);
int HalAudDpgaSetGain(EN_CHIP_DPGA eDpga, S8 gain, S8 ch);
int HalAudDpgaSetGainOffset(EN_CHIP_DPGA eDpga, S8 gainRegValue, S8 ch);
int HalAudDpgaSetGainFading(EN_CHIP_DPGA eDpga, U8 nFading, S8 ch);
BOOL HalAudDigMicBckMode(U8 uMode8K, U8 uMode16K, U8 uMode32K, U8 uMode48K);
BOOL HalAudDigMicBckExtMode(U8 nModeExt);
inline int HalAudDigMicEnable(CHIP_AI_DMIC_e eDmic, BOOL bEn);
int HalAudDigMicSetRate(CHIP_AI_DMIC_e eDmic, AudRate_e eRate);
int HalAudDigMicSetGain(CHIP_AI_DMIC_e eDmic, S8 s8Gain, S8 ch);
int HalAudAiSetGain(AI_CH_e eAiCh, S16 s16Gain);
int HalAudAiSetIfSampleRate(MHAL_AI_IF_e eAiIf, u32 nSampleRate);
int HalAudAoSetIfSampleRate(MHAL_AO_IF_e eAoIf, u32 nSampleRate);
int HalAudAiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh, S16 s16Gain);
int HalAudAoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, S16 s16Gain, U8 nFading);
int HalAudAiSetDpgaMute(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh, BOOL bEn);
int HalAudAoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, BOOL bEn, U8 nFading);
int HalAudConfigDigMicSampleRate(CHIP_AI_DMIC_e eChipDmic, u32 nSampleRate);
int HalAudConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, u8 nChNum);
int HalAudConfigSrcParam(AI_CH_e eAiCh, SrcParam_t *ptSrcParam);
int HalAudAoIfMultiAttachAction(AO_CH_e eAoCh, U8 nAttachCount);
int HalAudDmaImiToDmaW1(CHIP_AIO_DMA_e eAioDma, BOOL bEnable);
int HalAudDmaImiWaddrStart(CHIP_AIO_DMA_e eAioDma, U32 *AddrStart);
int HalAudDmaImiWaddrEnd(CHIP_AIO_DMA_e eAioDma, U32 *AddrEnd);
int HalAudDmaImiInit(U64 nBufAddrOffset, U32 nBufSize);
int HalAudVadSetValue(BOOL bEnable);
void HalAudKeepAdcPowerOn(U8 u8AdcPowerOn);
void HalAudKeepDacPowerOn(U8 u8DacPowerOn);

static inline void _UDelay(U32 u32MicroSeconds)
{
    CamOsUsDelay(u32MicroSeconds);
}

static inline void _MSleep(U32 u32MilliSeconds)
{
    CamOsMsSleep(u32MilliSeconds);
}

static BOOL        g_bAtopStatus[2] = {FALSE, FALSE};
static AudI2sCfg_t g_aI2sCfg[2];
static BOOL        g_bVadActive = FALSE;

static BOOL g_bI2MckActive[2] = {FALSE, FALSE};

static U8 g_nDmicBckMode8K   = 7;
static U8 g_nDmicBckMode16K  = 12;
static U8 g_nDmicBckMode32K  = 15;
static U8 g_nDmicBckMode48K  = 16;
static U8 g_nDmicBckModeExt = 0;

static long int g_nI2sTdmChSwap[6];
static long int g_nI2sTdmWsPgm[6];
static long int g_nI2sTdmWsInv[6];
static long int g_nI2sTdmWsWidth[6];
static long int g_nI2sTdmBckInv[6];
static U8       g_nI2sTxTdmActiveSlot;
static BOOL     _gbI2sTdmRxPcm;

static U8 g_nAdc1HpfLevel = 15;
static U8 g_nDmicHpfLevel = 0;

static AudRate_e g_eDmicSmpRat[1] = {E_AUD_RATE_NULL};
static S8        g_nDmicGain[1][6];
static S8        g_nDpgaGain[4][2];

static U8 g_nKeepAdcPowrOn;
static U8 g_nKeepDacPowrOn;

static inline int _HalAudSysInit(void)
{
    _HalAudAtopInit();

    HalBachWriteRegByte(0x150200, 0xff, 0x00);
    HalBachWriteRegByte(0x150201, 0xff, 0x40);
    _UDelay(20);

    HalBachWriteRegByte(0x150200, 0xff, 0xff);
    HalBachWriteRegByte(0x150201, 0xff, 0x89);
    HalBachWriteRegByte(0x150202, 0xff, 0x88);
    HalBachWriteRegByte(0x150203, 0xff, 0xff);
    HalBachWriteRegByte(0x150204, 0xff, 0x03);
    HalBachWriteRegByte(0x150205, 0xff, 0x00);
    HalBachWriteRegByte(0x150206, 0xff, 0xb4);
    HalBachWriteRegByte(0x150207, 0xff, 0x19);
    HalBachWriteRegByte(0x150208, 0xff, 0x00);
    HalBachWriteRegByte(0x150209, 0xff, 0xf0);
    HalBachWriteRegByte(0x15020a, 0xff, 0x00);
    HalBachWriteRegByte(0x15020b, 0xff, 0x80);
    HalBachWriteRegByte(0x15020c, 0xff, 0x9a);
    HalBachWriteRegByte(0x15020d, 0xff, 0xc0);
    HalBachWriteRegByte(0x15020e, 0xff, 0x5a);
    HalBachWriteRegByte(0x15020f, 0xff, 0x55);
    HalBachWriteRegByte(0x150212, 0xff, 0x09);
    HalBachWriteRegByte(0x150213, 0xff, 0x02);
    HalBachWriteRegByte(0x150214, 0xff, 0x00);
    HalBachWriteRegByte(0x150215, 0xff, 0x00);
    HalBachWriteRegByte(0x150216, 0xff, 0x7d);
    HalBachWriteRegByte(0x150217, 0xff, 0x00);
    HalBachWriteRegByte(0x15023a, 0xff, 0x1d);
    HalBachWriteRegByte(0x15023b, 0xff, 0x02);
    HalBachWriteRegByte(0x15023a, 0xff, 0x00);
    HalBachWriteRegByte(0x15023b, 0xff, 0x00);
    HalBachWriteRegByte(0x15031c, 0xff, 0x03);
    HalBachWriteRegByte(0x15031d, 0xff, 0x00);
    HalBachWriteRegByte(0x15032c, 0xff, 0x03);
    HalBachWriteRegByte(0x15031d, 0xff, 0x00);
    HalBachWriteRegByte(0x150226, 0xff, 0x00);
    HalBachWriteRegByte(0x150227, 0xff, 0xd4);
    HalBachWriteRegByte(0x1503b2, 0xff, 0x00);
    HalBachWriteRegByte(0x1503b3, 0xff, 0x00);
    HalBachWriteRegByte(0x150248, 0xff, 0x07);
    HalBachWriteRegByte(0x150249, 0xff, 0x00);
    HalBachWriteRegByte(0x150250, 0xff, 0x07);
    HalBachWriteRegByte(0x150378, 0xff, 0x1c);
    HalBachWriteRegByte(0x150379, 0xff, 0x11);
    _HalAudSetHpf(E_AUD_HPF_ADC1_DMIC_2CH, g_nAdc1HpfLevel);
    return 0;
}

static inline int _HalAudAtopInit(void)
{
    HalBachWriteRegByte(0x103400, 0xff, 0x14);
    HalBachWriteRegByte(0x103401, 0xff, 0x0a);
    HalBachWriteRegByte(0x103402, 0xff, 0x30);
    HalBachWriteRegByte(0x103403, 0xff, 0x00);
    HalBachWriteRegByte(0x103404, 0xff, 0x80);
    HalBachWriteRegByte(0x103405, 0xff, 0x00);
    HalBachWriteRegByte(0x103406, 0xff, 0x00);
    HalBachWriteRegByte(0x103407, 0xff, 0x00);
    HalBachWriteRegByte(0x103408, 0xff, 0x00);
    HalBachWriteRegByte(0x103409, 0xff, 0x00);
    HalBachWriteRegByte(0x10340a, 0xff, 0x77);
    HalBachWriteRegByte(0x10340b, 0xff, 0x00);
    HalBachWriteRegByte(0x10340c, 0xff, 0x00);
    HalBachWriteRegByte(0x10340d, 0xff, 0x00);
    HalBachWriteRegByte(0x10340e, 0xff, 0x00);
    HalBachWriteRegByte(0x10340f, 0xff, 0x00);
    HalBachWriteRegByte(0x103410, 0xff, 0x00);
    HalBachWriteRegByte(0x103411, 0xff, 0x30);
    HalBachWriteRegByte(0x103424, 0xff, 0x00);
    HalBachWriteRegByte(0x103425, 0xff, 0x00);

    _HalAudAtopSwitch(E_CHIP_AIO_ATOP_ADC_AB, FALSE);
    _HalAudAtopSwitch(E_CHIP_AIO_ATOP_DAC_AB, FALSE);

    HalAudAtopSetAdcMux(E_CHIP_AI_ADC_A, E_CHIP_ADC_MUX_MICIN);
    HalAudAtopSetAdcMux(E_CHIP_AI_ADC_B, E_CHIP_ADC_MUX_MICIN);
    return 0;
}

static inline int _HalAudStereoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    int aoChL, aoChR;

    switch (enChMode)
    {
        case E_AUD_AO_CH_MODE_STEREO:
            aoChL = 0;
            aoChR = 1;
            break;
        case E_AUD_AO_CH_MODE_DOUBLE_MONO:
            aoChL = 0;
            aoChR = 0;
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
            aoChR = 0;
            break;
        default:
            return -1;
    }

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xfa, 0x0007, aoChL);
            HalBachWriteReg(E_BACH_REG_BANK1, 0xfa, 0x0038, aoChR << 3);
            break;
        default:
            return -1;
    }

    return 0;
}

static inline int _HalAudMonoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    int aoChL, aoChR;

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
            return -1;
    }

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xfa, 0x0007, aoChL);
            HalBachWriteReg(E_BACH_REG_BANK1, 0xfa, 0x0038, aoChR << 3);
            break;
        default:
            return -1;
    }

    return 0;
}

static inline int _HalAudDmaFirstInit(void)
{
    U16 nMask;

    HalBachWriteReg(E_BACH_REG_BANK1, 0x88, 0xffff, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x98, 0xffff, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0001, 0x0001);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0001, 0x0000);
    nMask = 0x0014;
    HalBachWriteReg(E_BACH_REG_BANK1, 0x80, nMask, nMask);
    return 0;
}

static inline int _HalAudDmaWrMchInit(void)
{
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x0020, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x0010, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x0001, 0x0001);
    return 0;
}

static inline int _HalAudDmicRegInit(void)
{
    HalBachWriteRegByte(0x15040c, 0xff, 0x00);
    HalBachWriteRegByte(0x15040d, 0xff, 0x80);
    _UDelay(50);
    HalBachWriteRegByte(0x15040c, 0xff, 0x00);
    HalBachWriteRegByte(0x15040d, 0xff, 0x00);
    HalBachWriteRegByte(0x150402, 0xff, 0x21);
    HalBachWriteRegByte(0x150403, 0xff, 0x00);
    HalBachWriteRegByte(0x150406, 0xff, 0x00);
    HalBachWriteRegByte(0x150407, 0xff, 0x00);
    HalBachWriteRegByte(0x150408, 0xff, 0x0a);
    HalBachWriteRegByte(0x150409, 0xff, 0x00);
    HalBachWriteRegByte(0x150422, 0xff, 0x01);
    HalBachWriteRegByte(0x150423, 0xff, 0x00);
    HalBachWriteRegByte(0x150424, 0xff, 0x00);
    HalBachWriteRegByte(0x150425, 0xff, 0x80);
    HalBachWriteRegByte(0x150426, 0xff, 0x01);
    HalBachWriteRegByte(0x150427, 0xff, 0x00);
    HalBachWriteRegByte(0x150428, 0xff, 0x00);
    HalBachWriteRegByte(0x150429, 0xff, 0x80);
    HalBachWriteRegByte(0x15039e, 0xff, 0x06);
    HalBachWriteRegByte(0x15039f, 0xff, 0x00);
    HalBachWriteRegByte(0x15040c, 0xff, 0x17);
    HalBachWriteRegByte(0x15040d, 0xff, 0x01);
    HalBachWriteRegByte(0x150440, 0xff, 0x01);
    HalBachWriteRegByte(0x150441, 0xff, 0x00);

    _HalAudSetHpf(E_AUD_HPF_DMIC_4CH, g_nDmicHpfLevel);
    HalAudDigMicEnable(E_CHIP_AI_DMIC_A, FALSE);
    return 0;
}

static inline int _HalAudDpgaInit(void)
{
    U8 i;

    for (i = 0; i < E_CHIP_DPGA_TOTAL; i++)
    {
        HalAudDpgaCtrl(i, TRUE, TRUE, TRUE);
    }
    return 0;
}

static inline int _HalAudIntEnable(void)
{
    HalBachWriteReg(E_BACH_REG_BANK2, 0x0e, 0x0002, 0x0002);
    return 0;
}

static inline int _HalAudAtopAdc(CHIP_AI_ADC_e eAdc, BOOL bEnable)
{
    U16 nMask    = 0x002d;
    U16 nDisable = 0x0025;

    if (bEnable)
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, nMask, 0x0000);
    }
    else if (!g_bVadActive)
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, nMask, nDisable);
    }
    return 0;
}

static inline int _HalAudAtopDac(CHIP_AO_DAC_e eDac, BOOL bEnable)
{
    U16 nMask = 0x0652;

    if (bEnable)
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, nMask, 0x0000);
    }
    else
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, nMask, nMask);
    }
    return 0;
}

static inline int _HalAudAtopEnableRef(BOOL bEnable)
{
    U16 nMask = 0x1800;

    if (bEnable)
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, nMask, 0x0000);
    }
    else if (!g_nKeepAdcPowrOn && !g_nKeepDacPowrOn && !g_bVadActive)
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, nMask, nMask);
    }
    return 0;
}

static inline int _HalAudAtopEnablePreamp(CHIP_AI_ADC_e eAdc, BOOL bEnable)
{
    U16 nMask = 0x0180;

    if (bEnable)
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, nMask, 0x0000);
    }
    else if (!g_bVadActive)
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, nMask, nMask);
    }
    return 0;
}

static inline int _HalAudAtopSwitch(CHIP_AIO_ATOP_e eAtop, BOOL bEnable)
{
    switch (eAtop)
    {
        case E_CHIP_AIO_ATOP_ADC_AB:
            if (bEnable)
            {
                _HalAudAtopAdc(E_CHIP_AI_ADC_A, TRUE);
                _HalAudAtopEnablePreamp(E_CHIP_AI_ADC_A, TRUE);
                _MSleep(50);
            }
            else if (!g_nKeepAdcPowrOn)
            {
                _HalAudAtopAdc(E_CHIP_AI_ADC_A, FALSE);
                _HalAudAtopEnablePreamp(E_CHIP_AI_ADC_A, FALSE);
            }
            break;

        case E_CHIP_AIO_ATOP_DAC_AB:
            if (bEnable)
            {
                _HalAudAtopDac(E_CHIP_AO_DAC_A, TRUE);
                _MSleep(10);
                HalAudApiAoAmpEnable(TRUE, 0);
                HalAudApiAoAmpEnable(TRUE, 1);
            }
            else if (!g_nKeepDacPowrOn)
            {
                HalAudApiAoAmpEnable(FALSE, 0);
                HalAudApiAoAmpEnable(FALSE, 1);
                _HalAudAtopDac(E_CHIP_AO_DAC_A, FALSE);
            }
            break;

        default:
            return -1;
    }

    return 0;
}

static inline int _HalAudDmaReInit(CHIP_AIO_DMA_e eAioDma)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x2000, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x4000, 0x4000);
            _UDelay(10);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x4000, 0x0000);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x2000, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x4000, 0x4000);
            _UDelay(10);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x4000, 0x0000);
            break;

        case E_CHIP_AIO_DMA_AI_B:
            break;

        default:
            return -1;
    }

    return 0;
}

static inline int _HalAudDmaRdIntEnable(CHIP_AIO_DMA_e eAioDma, BOOL bUnderrun, BOOL bEmpty)
{
    U8            nAddr;
    BachRegBank_e eBank;
    U16           nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x80;
            break;

        case E_CHIP_AIO_DMA_AO_B:
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            return 0;

        default:
            return -1;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);

    if (bUnderrun)
        nConfigValue |= 0x2000;
    else
        nConfigValue &= ~0x2000;

    if (bEmpty)
        nConfigValue |= 0x0400;
    else
        nConfigValue &= ~0x0400;

    HalBachWriteReg(eBank, nAddr, 0x2400, nConfigValue);
    return 0;
}

static inline int _HalAudDmaWrIntEnable(CHIP_AIO_DMA_e eAioDma, BOOL bOverrun, BOOL bFull)
{
    U8            nAddr;
    BachRegBank_e eBank;
    U16           nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x80;
            break;

        case E_CHIP_AIO_DMA_AI_B:
        case E_CHIP_AIO_DMA_AI_DIRECT_A:
            return 0;

        default:
            return -1;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);

    if (bOverrun)
        nConfigValue |= 0x4000;
    else
        nConfigValue &= ~0x4000;

    if (bFull)
        nConfigValue |= 0x0800;
    else
        nConfigValue &= ~0x0800;

    HalBachWriteReg(eBank, nAddr, 0x4800, nConfigValue);
    return 0;
}

static inline int _HalAudDmaGetRdInt(CHIP_AIO_DMA_e eAioDma, BOOL *bUnderrun, BOOL *bEmpty)
{
    BachRegBank_e eBank;
    U8            nAddr;
    U16           nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x80;
            break;

        default:
            return -1;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);
    *bEmpty      = (nConfigValue & 0x0400) ? TRUE : FALSE;
    *bUnderrun   = (nConfigValue & 0x2000) ? TRUE : FALSE;
    return 0;
}

static inline int _HalAudDmaGetWrInt(CHIP_AIO_DMA_e eAioDma, BOOL *bOverrun, BOOL *bFull)
{
    U8            nAddr;
    BachRegBank_e eBank;
    U16           nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x80;
            break;

        case E_CHIP_AIO_DMA_AI_B:
            return 0;

        default:
            return -1;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);
    *bFull       = (nConfigValue & 0x0800) ? TRUE : FALSE;
    *bOverrun    = (nConfigValue & 0x4000) ? TRUE : FALSE;
    return 0;
}

static inline int _HalAudDmaRdGetFlags(CHIP_AIO_DMA_e eAioDma, BOOL *pbUnderrun, BOOL *pbEmtpy, BOOL *pbLocalEmpty)
{
    U8            nAddr;
    U16           nConfigValue;
    BachRegBank_e eBank;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x90;
            break;

        default:
            return -1;
    }

    nConfigValue  = HalBachReadReg(eBank, nAddr);
    *pbUnderrun   = (nConfigValue & 0x0004) ? TRUE : FALSE;
    *pbEmtpy      = (nConfigValue & 0x0010) ? TRUE : FALSE;
    *pbLocalEmpty = (nConfigValue & 0x0080) ? TRUE : FALSE;
    return 0;
}

static inline int _HalAudDmaWrGetFlags(CHIP_AIO_DMA_e eAioDma, BOOL *pbOverrun, BOOL *pbFull, BOOL *pbLocalFull)
{
    U8            nAddr;
    U16           nConfigValue;
    BachRegBank_e eBank;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x90;
            break;

        case E_CHIP_AIO_DMA_AI_B:
            return 0;

        default:
            return -1;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);
    *pbOverrun   = (nConfigValue & 0x0002) ? TRUE : FALSE;
    *pbFull      = (nConfigValue & 0x0020) ? TRUE : FALSE;
    *pbLocalFull = (nConfigValue & 0x0040) ? TRUE : FALSE;
    return 0;
}

static U32 _HalAudDmaGetRawMiuUnitLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    U16 nConfigValue = 0;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x9e);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x1000, 0x0000);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x8e);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x1000, 0x0000);
            break;

        default:
            break;
    }

    return nConfigValue;
}

static inline int _HalAudDmaGetMchSelConfigValue(AudMchSel_e eMchSel, U16 *nChSel, EN_CHIP_AI_MCH eMchSet)
{
    switch (eMchSel)
    {
        case E_AUD_MCH_SEL_DMIC01:
            *nChSel = 0;
            break;
        case E_AUD_MCH_SEL_DMIC23:
            *nChSel = 1;
            break;
        case E_AUD_MCH_SEL_DMIC45:
            *nChSel = 2;
            break;
        case E_AUD_MCH_SEL_AMIC01:
            *nChSel = 4;
            break;
        case E_AUD_MCH_SEL_I2S_A_RX01:
            *nChSel = 8;
            break;
        case E_AUD_MCH_SEL_SRC01:
            *nChSel = 12;
            break;
        case E_AUD_MCH_SEL_NULL:
            *nChSel = 15;
            break;
        default:
            return -1;
    }

    return 0;
}

static U32 _HalAudBckCalculate(AudRate_e eRate, AudBitWidth_e enI2sWidth, U16 Chn)
{
    U32 value;
    U32 rate;
    U32 width;
    U32 channel;
    U32 nBckFreq;

    switch (eRate)
    {
        case E_AUD_RATE_8K:
            rate = 8;
            break;
        case E_AUD_RATE_16K:
            rate = 16;
            break;
        case E_AUD_RATE_32K:
            rate = 32;
            break;
        case E_AUD_RATE_48K:
            rate = 48;
            break;
        case E_AUD_RATE_96K:
            rate = 96;
            break;
        default:
            return 0;
    }

    switch (enI2sWidth)
    {
        case E_AUD_BITWIDTH_16:
            width = 16;
            break;
        case E_AUD_BITWIDTH_32:
            width = 32;
            break;
        default:
            return 0;
    }

    channel  = Chn;
    nBckFreq = rate * width * channel;

    if (nBckFreq * 1000 <= 12000000)
    {
        value = 0x0c000000;
    }
    else
    {
        value = 0x60000000;
    }

    return value / (nBckFreq / 2) * 1000;
}

static int _HalAudI2sSetBck(CHIP_AIO_I2S_e eAioI2s, U32 nNfValue)
{
    U16 bckValueLo;
    U16 bckValueHi;
    U32 rate;
    U32 width;
    U32 nBckFreq;
    U16 nDiv;

    if (nNfValue == 0)
    {
        return -1;
    }

    bckValueLo = nNfValue & 0xffff;
    bckValueHi = nNfValue >> 16;

    switch (g_aI2sCfg[eAioI2s].eRate)
    {
        case E_AUD_RATE_8K:
            rate = 8;
            break;
        case E_AUD_RATE_16K:
            rate = 16;
            break;
        case E_AUD_RATE_32K:
            rate = 32;
            break;
        case E_AUD_RATE_48K:
            rate = 48;
            break;
        case E_AUD_RATE_96K:
            rate = 96;
            break;
        default:
            return 0;
    }

    switch (g_aI2sCfg[eAioI2s].enI2sWidth)
    {
        case E_AUD_BITWIDTH_16:
            width = 16;
            break;
        case E_AUD_BITWIDTH_32:
            width = 32;
            break;
        default:
            return 0;
    }

    nBckFreq = rate * width * g_aI2sCfg[eAioI2s].nChannelNum * 1000;
    nDiv     = (nBckFreq <= 12000000) ? 3 : 0;

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x78, 0xc000, nDiv << 14);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x84, 0xffff, bckValueLo);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x86, 0xffff, bckValueHi);
            break;

        case E_CHIP_AIO_I2S_TX_A:
            break;

        default:
            return -1;
    }

    return 0;
}

static inline int _HalAudMckCalculate(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck)
{
    U16 mckValueLo;
    U16 mckValueHi;
    U16 nDuty;
    U32 nNf;

    switch (eMck)
    {
        case E_AUD_I2S_MCK_12_288M:
            nNf   = 0x001f4000;
            nDuty = 0x0f;
            break;
        case E_AUD_I2S_MCK_16_384M:
            nNf   = 0x00177000;
            nDuty = 0x0b;
            break;
        case E_AUD_I2S_MCK_18_432M:
            nNf   = 0x0014d555;
            nDuty = 0x0a;
            break;
        case E_AUD_I2S_MCK_24_576M:
            nNf   = 0x000fa000;
            nDuty = 0x07;
            break;
        default:
            return 0;
    }

    mckValueLo = nNf & 0xffff;
    mckValueHi = nNf >> 16;

    HalBachWriteReg(E_BACH_REG_BANK2, 0x92, 0x00ff, mckValueHi);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x90, 0xffff, mckValueLo);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x92, 0xff00, nDuty << 8);
    return 0;
}

static inline int _HalAudDpgaCalGain(S8 s8Gain, U8 *pU8GainIdx)
{
    if (s8Gain > 34)
    {
        s8Gain = 34;
    }

    if (s8Gain <= -64)
    {
        *pU8GainIdx = 0x7f;
    }
    else
    {
        *pU8GainIdx = (U8)(s8Gain * -2);
    }
    return 0;
}

static inline int _HalAudSetAiPathCoreDmaA(U8 nDmaCh, AI_CH_e eAiCh)
{
    int ret;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
        case E_AI_CH_DMIC_A_0:
        case E_AI_CH_DMIC_A_1:
        case E_AI_CH_DMIC_A_2:
        case E_AI_CH_DMIC_A_3:
        case E_AI_CH_DMIC_A_4:
        case E_AI_CH_DMIC_A_5:
        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
            ret = HalAudSetMux(E_AUD_MUX_DMAWR1, 1);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_DMAWR1_MCH, 1);
            if (ret != 0)
            {
                return -1;
            }
            break;

        case E_AI_CH_I2S_RX_A_0:
        case E_AI_CH_I2S_RX_A_1:
            ret = HalAudSetMux(E_AUD_MUX_DMAWR1, 1);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_DMAWR1_MCH, 1);
            if (ret != 0)
            {
                return -1;
            }
            if (_gbI2sTdmRxPcm == TRUE)
            {
                ret = HalAudSetMux(E_AUD_MUX_I2STDM_RX, 1);
            }
            else
            {
                ret = HalAudSetMux(E_AUD_MUX_I2STDM_RX, 0);
            }
            if (ret != 0)
            {
                return -1;
            }
            break;

        default:
            return -1;
    }

    return 0;
}

static inline int _HalAudSetAoPathCoreDmaA(U8 nDmaCh, AO_CH_e eAoCh)
{
    int ret;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
            ret = HalAudSetMux(E_AUD_MUX_MMC1, 1);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_SDM_DINL, 0);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_SRC_MIXER1_L, 0);
            if (ret != 0)
            {
                return -1;
            }
            break;

        case E_AO_CH_DAC_B_0:
            ret = HalAudSetMux(E_AUD_MUX_MMC1, 1);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_SDM_DINR, 0);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_SRC_MIXER1_R, 1);
            if (ret != 0)
            {
                return -1;
            }
            break;

        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
            break;

        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            ret = HalAudSetMux(E_AUD_MUX_I2STDM_RX, 0);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_MMC1, 1);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_I2S_TX, 0);
            if (ret != 0)
            {
                return -1;
            }
            break;

        default:
            return -1;
    }

    return 0;
}

static inline int _HalAudDmaWrConfigMchCore(EN_CHIP_AI_MCH eMchSet, U16 nChNum, AudMchClkRef_e eMchClkRef, AudMchSel_e *mch_sel)
{
    U16 nChNumSetting, nClkRefSetting, nChSel01 = 0, nChSel23 = 0, nChSel45 = 0, nChSel67 = 0;
    int ret = 0;

    switch (nChNum)
    {
        case 1:
            nChNumSetting = 0;
            break;
        case 2:
            nChNumSetting = 1;
            break;
        case 4:
            nChNumSetting = 2;
            break;
        case 8:
            nChNumSetting = 3;
            break;
        default:
            return -1;
    }

    switch (eMchClkRef)
    {
        case E_AUD_MCH_CLK_REF_DMIC:
        case E_AUD_MCH_CLK_REF_ADC:
        case E_AUD_MCH_CLK_REF_I2S_TDM_RX:
        case E_AUD_MCH_CLK_REF_SRC:
            nClkRefSetting = 0;
            break;
        default:
            return -1;
    }

    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[0], &nChSel01, eMchSet);
    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[1], &nChSel23, eMchSet);
    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[2], &nChSel45, eMchSet);
    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[3], &nChSel67, eMchSet);
    if (ret != 0)
    {
        return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK2, 0x9c, 0x00f0, nChSel67 << 4);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x9c, 0x000f, nChSel45);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0xf000, nChSel23 << 12);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x0f00, nChSel01 << 8);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x00c0, nClkRefSetting << 6);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x000c, nChNumSetting << 2);
    return 0;
}

static inline void _HalAudKeepDpgaGainCompatible(AudRate_e eRate)
{
    if (eRate == E_AUD_RATE_48K)
    {
        HalAudDpgaSetGainOffset(E_CHIP_DPGA_E, 0, 0);
        HalAudDpgaSetGainOffset(E_CHIP_DPGA_E, 0, 1);
    }
    else
    {
        HalAudDpgaSetGainOffset(E_CHIP_DPGA_E, -3, 0);
        HalAudDpgaSetGainOffset(E_CHIP_DPGA_E, -3, 1);
    }
}

static inline BOOL _HalAudSetHpf(AudHpfDev_e eHfpDev, U8 level)
{
    U16 bank, nAddr, nRegMsk, nPos;

    switch (eHfpDev)
    {
        case E_AUD_HPF_ADC1_DMIC_2CH:
            bank    = E_BACH_REG_BANK1;
            nAddr   = 0x08;
            nRegMsk = 0xf000;
            nPos    = 12;
            break;
        case E_AUD_HPF_DMIC_4CH:
            bank    = E_BACH_REG_BANK2;
            nAddr   = 0x9e;
            nRegMsk = 0x000f;
            nPos    = 0;
            break;
        default:
            return FALSE;
    }

    if (level > 8)
    {
        level = 15;
    }

    HalBachWriteReg(bank, nAddr, nRegMsk, level << nPos);
    return TRUE;
}

static int _HalAudAoaSelectDpgaByIf(AO_CH_e eAoCh, int *dpga)
{
    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            *dpga = E_CHIP_DPGA_A;
            break;
        default:
            return -1;
    }

    return 0;
}

static int _HalAudAoDirectSelectDpgaByIf(AO_CH_e eAoCh, int *dpga)
{
    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            *dpga = E_CHIP_DPGA_A;
            break;
        default:
            return -1;
    }

    return 0;
}

static inline void _HalHwBitMaskEnable(void)
{
    U16 nConfigValue;

    nConfigValue = HalBachReadReg2Byte(0x10012e);
    if (!(nConfigValue & 0x0001))
    {
        nConfigValue |= 0x0001;
        HalBachWriteReg2Byte(0x10012e, 0xffff, nConfigValue);
    }
}

int HalAudMainInit(void)
{
    _HalAudSysInit();
    _HalAudDmicRegInit();
    _HalAudDmaFirstInit();
    _HalAudDmaWrMchInit();
    _HalAudDpgaInit();
    _HalAudIntEnable();
    _HalHwBitMaskEnable();
    return 0;
}

int HalAudMainDeInit(void)
{
    int i;

    for (i = 0; i < E_CHIP_AIO_ATOP_TOTAL; i++)
    {
        g_bAtopStatus[i] = FALSE;
    }
    return 0;
}

int HalAudSetAiPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh)
{
    int ret;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            ret = _HalAudSetAiPathCoreDmaA(nDmaCh, eAiCh);
            if (ret != 0)
            {
                return -1;
            }
            break;

        case E_CHIP_AIO_DMA_AI_B:
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudSetAoPath(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh)
{
    int ret;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            ret = _HalAudSetAoPathCoreDmaA(nDmaCh, eAoCh);
            if (ret != 0)
            {
                return -1;
            }
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudAoDetach(CHIP_AIO_DMA_e eAioDma, AO_CH_e aoch)
{
    return 0;
}

int HalAudAoSetChannelMode(CHIP_AIO_DMA_e eAioDma, BOOL nChannels, AudAoChMode_e enChMode)
{
    int ret;

    if (nChannels == 1)
    {
        ret = _HalAudMonoDmaSelChannel(eAioDma, enChMode);
    }
    else
    {
        ret = _HalAudStereoDmaSelChannel(eAioDma, enChMode);
    }

    return ret;
}

int HalAudSetMux(AudMux_e eMux, U8 nChoice)
{
    switch (eMux)
    {
        case E_AUD_MUX_MMC1:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x06, 0x0020, nChoice ? 0x0020 : 0x0000);
            break;
        case E_AUD_MUX_DMAWR1:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x1c, 0x0002, nChoice ? 0x0002 : 0x0000);
            break;
        case E_AUD_MUX_DMAWR1_MCH:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x0002, nChoice ? 0x0002 : 0x0000);
            break;
        case E_AUD_MUX_I2STDM_RX:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x78, 0x0001, nChoice ? 0x0001 : 0x0000);
            break;
        case E_AUD_MUX_I2S_TX:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x2c, 0x000c, nChoice << 2);
            break;
        case E_AUD_MUX_SDM_DINL:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xcc, 0x0700, nChoice << 8);
            break;
        case E_AUD_MUX_SDM_DINR:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xcc, 0x0070, nChoice << 4);
            break;
        case E_AUD_MUX_SRC_MIXER1_L:
            HalBachWriteReg(E_BACH_REG_BANK4, 0xb6, 0x3e00, nChoice << 9);
            break;
        case E_AUD_MUX_SRC_MIXER1_R:
            HalBachWriteReg(E_BACH_REG_BANK4, 0xb6, 0x003e, nChoice << 1);
            break;
        default:
            return -1;
    }

    return 0;
}

void HalAudDirectDmaRateSet(int nSampleRate)
{
    switch (nSampleRate)
    {
        case 8000:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0xc000, 0x0000);
            break;
        case 16000:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0xc000, 0x4000);
            break;
        case 32000:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0xc000, 0x8000);
            break;
        case 48000:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0xc000, 0xc000);
            break;
        default:
            break;
    }
}

int HalAudAtopOpen(CHIP_AIO_ATOP_e eAtop)
{
    int  ret;
    int  i;
    bool bIsAllAtopOff = TRUE;

    if (g_bAtopStatus[eAtop] != FALSE)
    {
        return 0;
    }

    for (i = 0; i < E_CHIP_AIO_ATOP_TOTAL; i++)
    {
        if (g_bAtopStatus[i] == TRUE)
        {
            bIsAllAtopOff = FALSE;
            break;
        }
    }

    if (bIsAllAtopOff)
    {
        _HalAudAtopEnableRef(TRUE);
    }

    ret = _HalAudAtopSwitch(eAtop, TRUE);
    if (ret != 0)
    {
        return -1;
    }

    g_bAtopStatus[eAtop] = TRUE;
    return 0;
}

int HalAudAtopClose(CHIP_AIO_ATOP_e eAtop)
{
    int  ret;
    int  i;
    bool bIsAllAtopOff = TRUE;

    if (g_bAtopStatus[eAtop] != TRUE)
    {
        return 0;
    }

    g_bAtopStatus[eAtop] = FALSE;

    for (i = 0; i < E_CHIP_AIO_ATOP_TOTAL; i++)
    {
        if (g_bAtopStatus[i] == TRUE)
        {
            bIsAllAtopOff = FALSE;
            break;
        }
    }

    ret = _HalAudAtopSwitch(eAtop, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    if (bIsAllAtopOff)
    {
        _HalAudAtopEnableRef(FALSE);
    }

    return 0;
}

int HalAudAtopMicAmpGain(CHIP_AI_ADC_e eAdc, U16 nSel)
{
    U16 nRegMsk, nPos, nPosExt, nGain;
    U8  nOffset;

    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            nRegMsk = 0x100c;
            nPos    = 2;
            nPosExt = 12;
            break;
        case E_CHIP_AI_ADC_B:
            nRegMsk = 0x2030;
            nPos    = 4;
            nPosExt = 13;
            break;
        default:
            return -1;
    }

    if (nSel > 5)
    {
        return -1;
    }

    if (nSel < 2)
    {
        nOffset = 0;
        nGain   = (1 << nPosExt) | ((nSel - nOffset) << nPos);
    }
    else
    {
        nOffset = 2;
        nGain   = (nSel - nOffset) << nPos;
    }

    HalBachWriteReg(E_BACH_REG_BANK5, 0x10, nRegMsk, nGain);
    return 0;
}

int HalAudAtopSetAdcGain(CHIP_AI_ADC_e eAdc, U16 nSel)
{
    U16 nConfigValue, nRegMsk, nPos, nGain;

    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            nRegMsk      = 0x0007;
            nPos         = 0;
            nConfigValue = 0x0001;
            break;
        case E_CHIP_AI_ADC_B:
            nRegMsk      = 0x0070;
            nPos         = 4;
            nConfigValue = 0x0002;
            break;
        default:
            return -1;
    }

    if (nSel > 9)
    {
        return -1;
    }

    if (nSel < 8)
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x10, nConfigValue, 0x0000);
        switch (nSel)
        {
            case 0:
                nGain = 1;
                break;
            case 1:
                nGain = 2;
                break;
            case 2:
                nGain = 0;
                break;
            default:
                nGain = nSel;
                break;
        }
    }
    else
    {
        nGain = nSel - 2;
        HalBachWriteReg(E_BACH_REG_BANK5, 0x10, nConfigValue, nConfigValue);
    }

    HalBachWriteReg(E_BACH_REG_BANK5, 0x0c, nRegMsk, nGain << nPos);
    return 0;
}

inline int HalAudAtopSetAdcMux(CHIP_AI_ADC_e eAdc, CHIP_ADC_MUX_e eAdcMux)
{
    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            if (eAdcMux == E_CHIP_ADC_MUX_LINEIN)
            {
                HalBachWriteReg(E_BACH_REG_BANK5, 0x0a, 0x000f, 0x0000);
            }
            else if (eAdcMux == E_CHIP_ADC_MUX_MICIN)
            {
                HalBachWriteReg(E_BACH_REG_BANK5, 0x0a, 0x000f, 0x0007);
            }
            break;

        case E_CHIP_AI_ADC_B:
            if (eAdcMux == E_CHIP_ADC_MUX_LINEIN)
            {
                HalBachWriteReg(E_BACH_REG_BANK5, 0x0a, 0x00f0, 0x0000);
            }
            else if (eAdcMux == E_CHIP_ADC_MUX_MICIN)
            {
                HalBachWriteReg(E_BACH_REG_BANK5, 0x0a, 0x00f0, 0x0070);
            }
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudI2sSetPcmMode(BOOL bEnable)
{
    _gbI2sTdmRxPcm = bEnable;
    return 0;
}

int HalAudI2sSaveRxTdmWsPgm(BOOL bEnable)
{
    g_nI2sTdmWsPgm[E_AUDIO_TDM_RXA] = (U8)bEnable;
    return 0;
}

int HalAudI2sGetRxTdmWsPgm(U8 *bEnable)
{
    *bEnable = g_nI2sTdmWsPgm[E_AUDIO_TDM_RXA];
    return 0;
}

int HalAudI2sSaveTxTdmWsPgm(BOOL bEnable)
{
    g_nI2sTdmWsPgm[E_AUDIO_TDM_TXA] = (U8)bEnable;
    return 0;
}

int HalAudI2sGetTxTdmWsPgm(U8 *bEnable)
{
    *bEnable = g_nI2sTdmWsPgm[E_AUDIO_TDM_TXA];
    return 0;
}

int HalAudI2sSaveTdmWsPgm(AUDIO_TDM_e nTdm, BOOL bEnable)
{
    long int *nI2sTdmWsPgm;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmWsPgm = &g_nI2sTdmWsPgm[E_AUDIO_TDM_RXA];
            break;
        default:
            return -1;
    }

    *nI2sTdmWsPgm = bEnable;
    return 0;
}

long int *HalAudI2sGetTdmWsPgm(void)
{
    return g_nI2sTdmWsPgm;
}

int HalAudI2sSaveRxTdmWsWidth(U8 nWsWidth)
{
    g_nI2sTdmWsWidth[E_AUDIO_TDM_RXA] = (U8)nWsWidth;
    return 0;
}

int HalAudI2sGetRxTdmWsWidth(U8 *nWsWidth)
{
    *nWsWidth = g_nI2sTdmWsWidth[E_AUDIO_TDM_RXA];
    return 0;
}

int HalAudI2sSaveTxTdmWsWidth(U8 nWsWidth)
{
    g_nI2sTdmWsWidth[E_AUDIO_TDM_TXA] = (U8)nWsWidth;
    return 0;
}

int HalAudI2sGetTxTdmWsWidth(U8 *nWsWidth)
{
    *nWsWidth = g_nI2sTdmWsWidth[E_AUDIO_TDM_TXA];
    return 0;
}

int HalAudI2sSaveTdmWsWidth(AUDIO_TDM_e nTdm, U8 nWsWidth)
{
    long int *nI2sTdmWsWidth;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmWsWidth = &g_nI2sTdmWsWidth[E_AUDIO_TDM_RXA];
            break;
        default:
            return -1;
    }

    *nI2sTdmWsWidth = nWsWidth;
    return 0;
}

long int *HalAudI2sGetTdmWsWidth(void)
{
    return g_nI2sTdmWsWidth;
}

int HalAudI2sSaveRxTdmWsInv(BOOL bEnable)
{
    g_nI2sTdmWsInv[E_AUDIO_TDM_RXA] = (U8)bEnable;
    return 0;
}

int HalAudI2sGetRxTdmWsInv(U8 *bEnable)
{
    *bEnable = g_nI2sTdmWsInv[E_AUDIO_TDM_RXA];
    return 0;
}

int HalAudI2sSaveTxTdmWsInv(BOOL bEnable)
{
    g_nI2sTdmWsInv[E_AUDIO_TDM_TXA] = (U8)bEnable;
    return 0;
}

int HalAudI2sGetTxTdmWsInv(U8 *bEnable)
{
    *bEnable = g_nI2sTdmWsInv[E_AUDIO_TDM_TXA];
    return 0;
}

int HalAudI2sSaveTdmWsInv(AUDIO_TDM_e nTdm, BOOL bEnable)
{
    long int *nI2sTdmWsInv;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmWsInv = &g_nI2sTdmWsInv[E_AUDIO_TDM_RXA];
            break;
        default:
            return -1;
    }

    *nI2sTdmWsInv = bEnable;
    return 0;
}

long int *HalAudI2sGetTdmWsInv(void)
{
    return g_nI2sTdmWsInv;
}

int HalAudI2sSaveTdmBckInv(AUDIO_TDM_e nTdm, BOOL bEnable)
{
    long int *nI2sTdmBckInv;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmBckInv = &g_nI2sTdmBckInv[E_AUDIO_TDM_RXA];
            break;
        default:
            return -1;
    }

    *nI2sTdmBckInv = bEnable;
    return 0;
}

long int *HalAudI2sGetTdmBckInv(void)
{
    return g_nI2sTdmBckInv;
}

int HalAudI2sSaveRxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4)
{
    g_nI2sTdmChSwap[E_AUDIO_TDM_RXA] = 0;
    if (nSwap_0_2)
    {
        g_nI2sTdmChSwap[E_AUDIO_TDM_RXA] |= 1;
    }
    if (nSwap_0_4)
    {
        g_nI2sTdmChSwap[E_AUDIO_TDM_RXA] |= 2;
    }
    return 0;
}

int HalAudI2sGetRxTdmChSwap(U8 *nSwap)
{
    *nSwap = g_nI2sTdmChSwap[E_AUDIO_TDM_RXA];
    return 0;
}

int HalAudI2sSaveTxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4)
{
    g_nI2sTdmChSwap[E_AUDIO_TDM_TXA] = 0;
    if (nSwap_0_2)
    {
        g_nI2sTdmChSwap[E_AUDIO_TDM_TXA] |= 1;
    }
    if (nSwap_0_4)
    {
        g_nI2sTdmChSwap[E_AUDIO_TDM_TXA] |= 2;
    }
    return 0;
}

int HalAudI2sGetTxTdmChSwap(U8 *nSwap)
{
    *nSwap = g_nI2sTdmChSwap[E_AUDIO_TDM_TXA];
    return 0;
}

int HalAudI2sSaveTdmChSwap(AUDIO_TDM_e nTdm, U8 nSwap_0_2, U8 nSwap_0_4, U8 nSwap_L_R, U8 nSwap_0_8)
{
    long int *nI2sTdmChSwap;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmChSwap = &g_nI2sTdmChSwap[E_AUDIO_TDM_RXA];
            break;
        default:
            return -1;
    }

    *nI2sTdmChSwap = 0;
    if (nSwap_0_2)
    {
        *nI2sTdmChSwap |= 2;
    }
    if (nSwap_0_4)
    {
        *nI2sTdmChSwap |= 1;
    }
    if (nSwap_L_R)
    {
        *nI2sTdmChSwap |= 8;
    }
    if (nSwap_0_8)
    {
        *nI2sTdmChSwap |= 4;
    }
    return 0;
}

long int *HalAudI2sGetTdmChSwap(void)
{
    return g_nI2sTdmChSwap;
}

int HalAudI2sSaveTxTdmActiveSlot(U16 nActiveSlot)
{
    g_nI2sTxTdmActiveSlot = nActiveSlot;
    return 0;
}

int HalAudI2sGetTxTdmActiveSlot(U16 *nActiveSlot)
{
    *nActiveSlot = g_nI2sTxTdmActiveSlot;
    return 0;
}

int HalAudI2sSetTdmDetails(CHIP_AIO_I2S_e eAioI2s)
{
    if (_gbI2sTdmRxPcm == TRUE)
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x60, 0x0080, g_nI2sTdmWsPgm[E_AUDIO_TDM_RXA] ? 0x0080 : 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK2, 0x60, 0x0020, g_nI2sTdmWsInv[E_AUDIO_TDM_RXA] ? 0x0020 : 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK2, 0x62, 0x03e0, g_nI2sTdmWsWidth[E_AUDIO_TDM_RXA] << 5);
                HalBachWriteReg(E_BACH_REG_BANK2, 0x64, 0x000f, g_nI2sTdmChSwap[E_AUDIO_TDM_RXA]);
                HalBachWriteReg(E_BACH_REG_BANK2, 0x78, 0x2000, g_nI2sTdmBckInv[E_AUDIO_TDM_RXA] << 13);
                break;

            default:
                return -1;
        }
    }

    return 0;
}

int HalAudI2sEnableBck(CHIP_AIO_I2S_e eAioI2s, BOOL bEn)
{
    U16 enTimeGen = 0x0015;

    if (bEn)
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x82, enTimeGen, 0x0011);
                HalBachWriteReg(E_BACH_REG_BANK2, 0x82, enTimeGen, 0x0015);
                HalBachWriteReg(E_BACH_REG_BANK2, 0x82, enTimeGen, 0x0011);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                break;
            default:
                return -1;
        }
    }
    else
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x82, enTimeGen, 0x0000);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                break;
            default:
                return -1;
        }
    }

    return 0;
}

int HalAudI2sSetRate(CHIP_AIO_I2S_e eAioI2s, AudRate_e eRate)
{
    g_aI2sCfg[eAioI2s].eRate = eRate;

    if (_gbI2sTdmRxPcm == TRUE)
    {
        return _HalAudI2sSetBck(eAioI2s, _HalAudBckCalculate(eRate, g_aI2sCfg[eAioI2s].enI2sWidth, g_aI2sCfg[eAioI2s].nChannelNum));
    }

    switch (eRate)
    {
        case E_AUD_RATE_8K:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x2c, 0x0003, 0x0000);
            break;
        case E_AUD_RATE_16K:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x2c, 0x0003, 0x0001);
            break;
        case E_AUD_RATE_32K:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x2c, 0x0003, 0x0002);
            break;
        case E_AUD_RATE_48K:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x2c, 0x0003, 0x0003);
            break;
        default:
            return 0;
    }

    _HalAudI2sSetBck(eAioI2s, _HalAudBckCalculate(g_aI2sCfg[eAioI2s].eRate, g_aI2sCfg[eAioI2s].enI2sWidth, g_aI2sCfg[eAioI2s].nChannelNum));
    return 0;
}

int HalAudI2sSetClkRef(CHIP_AIO_I2S_e eAioI2s, AudI2sClkRef_e eI2sClkRef)
{
    U16 nClkRefSetting;
    U16 msk, pos;

    switch (eI2sClkRef)
    {
        case E_AUD_I2S_CLK_REF_DMIC:
            nClkRefSetting = 0;
            break;
        case E_AUD_I2S_CLK_REF_ADC:
            nClkRefSetting = 1;
            break;
        case E_AUD_I2S_CLK_REF_I2S_TDM_RX:
            nClkRefSetting = 2;
            break;
        case E_AUD_I2S_CLK_REF_SRC:
            nClkRefSetting = 3;
            break;
        default:
            return -1;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            msk = 0x0003;
            pos = 0;
            HalBachWriteReg(E_BACH_REG_BANK2, 0x9a, msk, nClkRefSetting << pos);
            break;
        case E_CHIP_AIO_I2S_TX_A:
            break;
        default:
            return -1;
    }

    return 0;
}

int HalAudI2sSetTdmMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMode_e enI2sMode)
{
    g_aI2sCfg[eAioI2s].enI2sMode = enI2sMode;
    return 0;
}

int HalAudI2sSetMsMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMsMode_e eMsMode)
{
    U16 nMsMode;

    g_aI2sCfg[eAioI2s].eMsMode = eMsMode;

    switch (eMsMode)
    {
        case E_AUD_I2S_MSMODE_MASTER:
            nMsMode = 0x4000;
            break;
        case E_AUD_I2S_MSMODE_SLAVE:
            nMsMode = 0x0000;
            break;
        default:
            return -1;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x60, 0x4000, nMsMode);
            break;
        case E_CHIP_AIO_I2S_TX_A:
            break;
        default:
            return -1;
    }

    return 0;
}

int HalAudI2sSetFmt(CHIP_AIO_I2S_e eAioI2s, AudI2sFmt_e enI2sFmt)
{
    U16 nSel;

    g_aI2sCfg[eAioI2s].eFormat = enI2sFmt;

    switch (enI2sFmt)
    {
        case E_AUD_I2S_FMT_I2S:
            nSel = 0;
            break;
        case E_AUD_I2S_FMT_LEFT_JUSTIFY:
            nSel = 1;
            break;
        default:
            return -1;
    }

    if (_gbI2sTdmRxPcm == TRUE)
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x60, 0x0040, nSel ? 0x0040 : 0x0000);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                break;
            default:
                return -1;
        }
    }
    else
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK1, 0x24, 0x4000, nSel ? 0x4000 : 0x0000);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                HalBachWriteReg(E_BACH_REG_BANK1, 0x26, 0x4000, nSel ? 0x4000 : 0x0000);
                break;
            default:
                return -1;
        }
    }

    return 0;
}

int HalAudI2sSetWidth(CHIP_AIO_I2S_e eAioI2s, AudBitWidth_e enI2sWidth)
{
    U16 nSel;

    g_aI2sCfg[eAioI2s].enI2sWidth = enI2sWidth;

    if (_gbI2sTdmRxPcm == TRUE)
    {
        switch (enI2sWidth)
        {
            case E_AUD_BITWIDTH_16:
                nSel = 0x0000;
                break;
            case E_AUD_BITWIDTH_32:
                nSel = 0x0200;
                break;
            default:
                return -1;
        }

        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x60, 0x0200, nSel);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                break;
            default:
                return -1;
        }
    }

    return 0;
}

int HalAudI2sSetChannel(CHIP_AIO_I2S_e eAioI2s, U16 nChannel)
{
    U16 nMask = 0x2100;
    U16 Value;

    g_aI2sCfg[eAioI2s].nChannelNum = nChannel;

    if (_gbI2sTdmRxPcm == TRUE)
    {
        switch (nChannel)
        {
            case 2:
                Value = 0x0000;
                break;
            case 4:
                Value = 0x0100;
                break;
            case 8:
                Value = 0x2000;
                break;
            case 16:
                Value = 0x2100;
                break;
            default:
                return -1;
        }

        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x60, nMask, Value);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                break;
            default:
                return -1;
        }
    }

    return 0;
}

int HalAudI2sSetWireMode(CHIP_AIO_I2S_e eAioI2s, AudWireMode_e eWireMode)
{
    g_aI2sCfg[eAioI2s].eWireMode = eWireMode;
    return 0;
}

int HalAudI2sSetTdmSlotConfig(CHIP_AIO_I2S_e eAioI2s, U16 nSlotMsk, AudTdmChnMap_e eMap)
{
    return 0;
}

int HalAudI2sEnableMck(CHIP_AIO_I2S_e eAioI2s, BOOL bEn)
{
    U16 enTimeGen = 0x0015;

    if (bEn == TRUE && g_aI2sCfg[eAioI2s].eMck == E_AUD_I2S_MCK_NULL)
    {
        return 0;
    }

    if (bEn)
    {
        HalBachWriteReg(E_BACH_REG_BANK2, 0x8e, enTimeGen, 0x0011);
        HalBachWriteReg(E_BACH_REG_BANK2, 0x8e, enTimeGen, 0x0015);
        HalBachWriteReg(E_BACH_REG_BANK2, 0x8e, enTimeGen, 0x0011);

        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                g_bI2MckActive[E_CHIP_AIO_I2S_RX_A] = TRUE;
                break;
            case E_CHIP_AIO_I2S_TX_A:
                g_bI2MckActive[E_CHIP_AIO_I2S_TX_A] = TRUE;
                break;
            default:
                return -1;
        }
    }
    else
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                g_bI2MckActive[E_CHIP_AIO_I2S_RX_A] = FALSE;
                break;
            case E_CHIP_AIO_I2S_TX_A:
                g_bI2MckActive[E_CHIP_AIO_I2S_TX_A] = FALSE;
                break;
            default:
                return -1;
        }

        if (!g_bI2MckActive[E_CHIP_AIO_I2S_RX_A] && !g_bI2MckActive[E_CHIP_AIO_I2S_TX_A])
        {
            HalBachWriteReg(E_BACH_REG_BANK2, 0x8e, enTimeGen, 0x0000);
        }
    }

    return 0;
}

int HalAudI2sSetMck(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck)
{
    int ret = 0;

    if (eMck > E_AUD_I2S_MCK_48M)
    {
        return -1;
    }

    g_aI2sCfg[eAioI2s].eMck = eMck;

    switch (eMck)
    {
        case E_AUD_I2S_MCK_24M:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x78, 0x00c0, 0x0040);
            break;
        case E_AUD_I2S_MCK_48M:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x78, 0x00c0, 0x0000);
            break;
        default:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x78, 0x00c0, 0x0080);
            ret = _HalAudMckCalculate(eAioI2s, eMck);
            break;
    }

    return ret;
}

BOOL HalAudSetHpf(AudHpfDev_e eHfpDev, U8 level)
{
    switch (eHfpDev)
    {
        case E_AUD_HPF_ADC1_DMIC_2CH:
            g_nAdc1HpfLevel = level;
            break;
        case E_AUD_HPF_DMIC_4CH:
            g_nDmicHpfLevel = level;
            break;
        default:
            return FALSE;
    }

    return TRUE;
}

int HalAudDmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
        case E_CHIP_AIO_DMA_AI_B:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0000);
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0c00, 0x0000);
                    break;
                case E_AUD_RATE_16K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0100);
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0c00, 0x0400);
                    break;
                case E_AUD_RATE_32K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0200);
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0c00, 0x0800);
                    break;
                case E_AUD_RATE_48K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0300);
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0c00, 0x0c00);
                    break;
                default:
                    return -1;
            }
            _HalAudKeepDpgaGainCompatible(eRate);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00f0, 0x0000);
                    break;
                case E_AUD_RATE_11K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00f0, 0x0010);
                    break;
                case E_AUD_RATE_12K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00f0, 0x0020);
                    break;
                case E_AUD_RATE_16K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00f0, 0x0030);
                    break;
                case E_AUD_RATE_22K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00f0, 0x0040);
                    break;
                case E_AUD_RATE_24K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00f0, 0x0050);
                    break;
                case E_AUD_RATE_32K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00f0, 0x0060);
                    break;
                case E_AUD_RATE_44K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00f0, 0x0070);
                    break;
                case E_AUD_RATE_48K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00f0, 0x0080);
                    break;
                default:
                    return -1;
            }
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudDmaGetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e *eRate, U32 *nRate)
{
    return 0;
}

int HalAudDmaReset(CHIP_AIO_DMA_e eAioDma)
{
    _MSleep(4);
    return _HalAudDmaReInit(eAioDma);
}

inline int HalAudDmaEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEnable)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            if (bEnable)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0002, 0x0002);
                _UDelay(10);
                HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x8000, 0x8000);
            }
            else
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x8000, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0002, 0x0000);
            }
            break;

        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x8000, bEnable ? 0x8000 : 0x0000);
            break;

        case E_CHIP_AIO_DMA_AI_B:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x52, 0x8000, bEnable ? 0x8000 : 0x0000);
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudDmaPause(CHIP_AIO_DMA_e eAioDma)
{
    return HalAudDmaEnable(eAioDma, FALSE);
}

int HalAudDmaResume(CHIP_AIO_DMA_e eAioDma)
{
    return HalAudDmaEnable(eAioDma, TRUE);
}

int HalAudDmaIntEnable(CHIP_AIO_DMA_e eAioDma, BOOL bDatatrigger, BOOL bDataboundary)
{
    int ret;

    if (eAioDma < E_CHIP_AIO_DMA_AO_START)
    {
        ret = _HalAudDmaWrIntEnable(eAioDma, bDatatrigger, bDataboundary);
    }
    else
    {
        ret = _HalAudDmaRdIntEnable(eAioDma, bDatatrigger, bDataboundary);
    }

    return ret;
}

int HalAudDmaGetInt(CHIP_AIO_DMA_e eAioDma, BOOL *bDatatrigger, BOOL *bDataboundary)
{
    int ret;

    if (eAioDma < E_CHIP_AIO_DMA_AO_START)
    {
        ret = _HalAudDmaGetWrInt(eAioDma, bDatatrigger, bDataboundary);
    }
    else
    {
        ret = _HalAudDmaGetRdInt(eAioDma, bDatatrigger, bDataboundary);
    }

    return ret;
}

int HalAudDmaClearInt(CHIP_AIO_DMA_e eAioDma)
{
    U16 nRetry;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0100, 0x0100);
            _UDelay(2);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0100, 0x0000);
            break;

        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0200, 0x0200);
            _UDelay(2);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0200, 0x0000);
            break;

        case E_CHIP_AIO_DMA_AI_B:
            return 0;

        default:
            return -1;
    }

    nRetry = 20;
    while (nRetry)
    {
        if (!(HalBachReadReg(E_BACH_REG_BANK1, 0x80) & 0x0100))
        {
            break;
        }
        HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0100, 0x0000);
        nRetry--;
    }

    return 0;
}

U32 HalAudDmaGetLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    U32 nRawMiuUnitLevelCnt;

    nRawMiuUnitLevelCnt = _HalAudDmaGetRawMiuUnitLevelCnt(eAioDma);

    if (eAioDma < E_CHIP_AIO_DMA_AO_START)
    {
        nRawMiuUnitLevelCnt = (nRawMiuUnitLevelCnt > 4) ? (nRawMiuUnitLevelCnt - 4) : 0;
    }
    else
    {
        nRawMiuUnitLevelCnt = (nRawMiuUnitLevelCnt > 4) ? nRawMiuUnitLevelCnt : 0;
    }

    return nRawMiuUnitLevelCnt * 16;
}

U32 HalAudDmaGetRawLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    U32 nRawMiuUnitLevelCnt;

    nRawMiuUnitLevelCnt = _HalAudDmaGetRawMiuUnitLevelCnt(eAioDma);
    return nRawMiuUnitLevelCnt * 16;
}

U32 HalAudDmaTrigLevelCnt(CHIP_AIO_DMA_e eAioDma, U32 nDataSize)
{
    U16 nConfigValue;

    nConfigValue = nDataSize / 16;
    if (nConfigValue == 0)
    {
        return 0;
    }

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x98, 0xffff, nConfigValue);
            if (HalBachReadReg(E_BACH_REG_BANK1, 0x92) & 0x2000)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x2000, 0x0000);
            }
            else
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x2000, 0x2000);
            }
            break;

        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x88, 0xffff, nConfigValue);
            if (HalBachReadReg(E_BACH_REG_BANK1, 0x82) & 0x2000)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x2000, 0x0000);
            }
            else
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x2000, 0x2000);
            }
            break;

        default:
            return 0;
    }

    return nConfigValue * 16;
}

int HalAudDmaSetPhyAddr(CHIP_AIO_DMA_e eAioDma, U64 nBufAddrOffset, U32 nBufSize)
{
    U16 nMiuAddrLo, nMiuAddrHi, nMiuSize;

    if (nBufSize > 0xfffff || (nBufSize & 0xf) || (nBufAddrOffset & 0xf))
    {
        return -1;
    }

    nMiuAddrLo = (nBufAddrOffset >> 4) & 0x0fff;
    nMiuAddrHi = (nBufAddrOffset >> 16) & 0x7fff;
    nMiuSize   = nBufSize >> 4;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x0fff, nMiuAddrLo);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x94, 0x7fff, nMiuAddrHi);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x96, 0xffff, nMiuSize);
            break;

        case E_CHIP_AIO_DMA_AI_B:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x52, 0x0fff, nMiuAddrLo);
            HalBachWriteReg(E_BACH_REG_BANK4, 0x54, 0x7fff, nMiuAddrHi);
            HalBachWriteReg(E_BACH_REG_BANK4, 0x56, 0xffff, nMiuSize);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x0fff, nMiuAddrLo);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x84, 0x7fff, nMiuAddrHi);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x86, 0xffff, nMiuSize);
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudDmaAiSetThreshold(CHIP_AIO_DMA_e eAioDma, U32 nOverrunTh)
{
    U16 nMiuOverrunTh;

    if (nOverrunTh < 0x10 || nOverrunTh > 0xffff0)
    {
        return -1;
    }

    nMiuOverrunTh = nOverrunTh >> 4;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0xffff, nMiuOverrunTh);
            break;
        case E_CHIP_AIO_DMA_AI_B:
            break;
        default:
            return -1;
    }

    return 0;
}

int HalAudDmaAoSetThreshold(CHIP_AIO_DMA_e eAioDma, U32 nUnderrunTh)
{
    U16 nMiuUnderrunTh;

    if (nUnderrunTh < 0x10 || nUnderrunTh > 0xffff0)
    {
        return -1;
    }

    nMiuUnderrunTh = nUnderrunTh >> 4;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x8c, 0xffff, nMiuUnderrunTh);
            break;
        default:
            return -1;
    }

    return 0;
}

int HalAudDmaGetFlags(CHIP_AIO_DMA_e eAioDma, BOOL *pbDatatrigger, BOOL *pbDataboundary, BOOL *pbLocalData)
{
    int ret;

    if (eAioDma < E_CHIP_AIO_DMA_AO_START)
    {
        ret = _HalAudDmaWrGetFlags(eAioDma, pbDatatrigger, pbDataboundary, pbLocalData);
    }
    else
    {
        ret = _HalAudDmaRdGetFlags(eAioDma, pbDatatrigger, pbDataboundary, pbLocalData);
    }

    return ret;
}

int HalAudAiSetClkRefAndMch(AI_ATTACH_t *aiAttach)
{
    int            i;
    int            ret;
    MHAL_AI_Dma_e  aiDma;
    MHAL_AI_IF_e   aiIf;
    EN_CHIP_AI_MCH eMchSet;
    U16            nChNum     = 0;
    AudMchClkRef_e eMchClkRef = E_AUD_MCH_CLK_REF_NONE;
    AudMchSel_e    mchSel[4]  = {0};

    aiDma = aiAttach->enAiDma;
    switch (aiDma)
    {
        case E_MHAL_AI_DMA_A:
            eMchSet = E_CHIP_AI_MCH_A;
            break;
        default:
            return -1;
    }

    for (i = 0; i < 4; i++)
    {
        aiIf      = aiAttach->eAiIf[i];
        mchSel[i] = E_AUD_MCH_SEL_NULL;

        if (aiIf == E_MHAL_AI_IF_NONE)
        {
            continue;
        }

        switch (aiIf)
        {
            case E_MHAL_AI_IF_ADC_A_0_B_0:
                mchSel[i] = E_AUD_MCH_SEL_AMIC01;
                if (eMchClkRef != E_AUD_MCH_CLK_REF_I2S_TDM_RX)
                {
                    eMchClkRef = E_AUD_MCH_CLK_REF_ADC;
                }
                break;
            case E_MHAL_AI_IF_DMIC_A_0_1:
                mchSel[i] = E_AUD_MCH_SEL_DMIC01;
                if (eMchClkRef != E_AUD_MCH_CLK_REF_I2S_TDM_RX)
                {
                    eMchClkRef = E_AUD_MCH_CLK_REF_DMIC;
                }
                break;
            case E_MHAL_AI_IF_DMIC_A_2_3:
                mchSel[i] = E_AUD_MCH_SEL_DMIC23;
                if (eMchClkRef != E_AUD_MCH_CLK_REF_I2S_TDM_RX)
                {
                    eMchClkRef = E_AUD_MCH_CLK_REF_DMIC;
                }
                break;
            case E_MHAL_AI_IF_DMIC_A_4_5:
                mchSel[i] = E_AUD_MCH_SEL_DMIC45;
                if (eMchClkRef != E_AUD_MCH_CLK_REF_I2S_TDM_RX)
                {
                    eMchClkRef = E_AUD_MCH_CLK_REF_DMIC;
                }
                break;
            case E_MHAL_AI_IF_ECHO_A_0_1:
                mchSel[i] = E_AUD_MCH_SEL_SRC01;
                if (eMchClkRef != E_AUD_MCH_CLK_REF_I2S_TDM_RX)
                {
                    eMchClkRef = E_AUD_MCH_CLK_REF_SRC;
                }
                break;
            case E_MHAL_AI_IF_I2S_RX_A_0_1:
                mchSel[i]  = E_AUD_MCH_SEL_I2S_A_RX01;
                eMchClkRef = E_AUD_MCH_CLK_REF_ADC;
                break;
            default:
                return -1;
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

    ret = _HalAudDmaWrConfigMchCore(eMchSet, nChNum, eMchClkRef, mchSel);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

int HalAudAoSetClkRef(AO_ATTACH_t *aoAttach)
{
    return 0;
}

int HalAudConfigSrcInputClock(AudRate_e nRate)
{
    switch (nRate)
    {
        case E_AUD_RATE_8K:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x000f, 0x0000);
            break;
        case E_AUD_RATE_11K:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x000f, 0x0001);
            break;
        case E_AUD_RATE_12K:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x000f, 0x0002);
            break;
        case E_AUD_RATE_16K:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x000f, 0x0003);
            break;
        case E_AUD_RATE_22K:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x000f, 0x0004);
            break;
        case E_AUD_RATE_24K:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x000f, 0x0005);
            break;
        case E_AUD_RATE_32K:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x000f, 0x0006);
            break;
        case E_AUD_RATE_44K:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x000f, 0x0007);
            break;
        case E_AUD_RATE_48K:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x000f, 0x0008);
            break;
        default:
            return -1;
    }

    return 0;
}

int HalAudAoSetClkUnRef(AO_ATTACH_t *aoAttach)
{
    int           i;
    MHAL_AO_Dma_e aoDma;
    MHAL_AO_IF_e  aoIf;

    aoDma = aoAttach->enAoDma;

    for (i = 0; i < 2; i++)
    {
        aoIf = aoAttach->eAoIf[i];
        if (aoIf & (E_MHAL_AO_IF_I2S_TX_A_0 | E_MHAL_AO_IF_I2S_TX_A_1))
        {
            switch (aoDma)
            {
                case E_MHAL_AO_DMA_A:
                case E_MHAL_AO_DMA_B:
                case E_MHAL_AO_DMA_DIRECT_A:
                case E_MHAL_AO_DMA_DIRECT_B:
                    break;
                default:
                    return -1;
            }
        }
    }

    return 0;
}

inline int HalAudDmaMonoEnable(CHIP_AIO_DMA_e eAioDma, BOOL bEn, BOOL bMonoCopyEn)
{
    U16 nValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            nValue = bEn ? 0x8000 : 0x0000;
            if (bMonoCopyEn)
            {
                nValue |= 0x2000;
            }
            HalBachWriteReg(E_BACH_REG_BANK1, 0xee, 0xa000, nValue);
            break;

        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xee, 0x4000, bEn ? 0x4000 : 0x0000);
            break;

        case E_CHIP_AIO_DMA_AI_B:
            HalBachWriteReg(E_BACH_REG_BANK4, 0xf2, 0x0020, bEn ? 0x0020 : 0x0000);
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudDpgaCtrl(EN_CHIP_DPGA eDpga, BOOL bEnable, BOOL bMute, BOOL bFade)
{
    U8            nAddr;
    U16           nConfigValue;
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
            return -1;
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

    HalBachWriteReg(nBank, nAddr, 0x0007, nConfigValue);
    HalBachWriteReg(nBank, nAddr, 0x0038, 0x0030);
    return 0;
}

int HalAudDpgaSetGain(EN_CHIP_DPGA eDpga, S8 gain, S8 ch)
{
    int           ret;
    U8            nAddr;
    U8            nGainIdx;
    U16           nRegMsk, nValue;
    BachRegBank_e nBank = E_BACH_REG_BANK1;

    ret = _HalAudDpgaCalGain(gain, &nGainIdx);
    if (ret != 0)
    {
        return -1;
    }

    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            nAddr   = 0x42;
            nRegMsk = 0xffff;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xff00) | nGainIdx;
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x00ff) | (nGainIdx << 8);
            }
            else
            {
                return -1;
            }
            break;

        case E_CHIP_DPGA_C:
            nAddr   = 0x4a;
            nRegMsk = 0x00ff;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xff00) | nGainIdx;
            }
            else
            {
                return -1;
            }
            break;

        case E_CHIP_DPGA_D:
            nAddr   = 0x52;
            nRegMsk = 0x00ff;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xff00) | nGainIdx;
            }
            else
            {
                return -1;
            }
            break;

        case E_CHIP_DPGA_E:
            nAddr   = 0x62;
            nRegMsk = 0xffff;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xff00) | nGainIdx;
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x00ff) | (nGainIdx << 8);
            }
            else
            {
                return -1;
            }
            break;

        default:
            return -1;
    }

    HalBachWriteReg(nBank, nAddr, nRegMsk, nValue);
    return 0;
}

int HalAudDpgaSetGainOffset(EN_CHIP_DPGA eDpga, S8 gainRegValue, S8 ch)
{
    U8            nAddr;
    U8            nGainIdx;
    U16           nRegMsk, nValue;
    S8            nGain;
    BachRegBank_e nBank = E_BACH_REG_BANK1;

    nGain = gainRegValue;
    if (nGain < -16)
    {
        nGain = -16;
    }
    if (nGain > 15)
    {
        nGain = 15;
    }
    nGainIdx = nGain;

    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            nAddr   = 0x40;
            nRegMsk = 0xffc0;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xf800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x07c0) | (nGainIdx << 11);
            }
            else
            {
                return -1;
            }
            break;

        case E_CHIP_DPGA_C:
            nAddr   = 0x48;
            nRegMsk = 0x07c0;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xf800) | (nGainIdx << 6);
            }
            else
            {
                return -1;
            }
            break;

        case E_CHIP_DPGA_D:
            nAddr   = 0x50;
            nRegMsk = 0x07c0;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xf800) | (nGainIdx << 6);
            }
            else
            {
                return -1;
            }
            break;

        case E_CHIP_DPGA_E:
            nAddr   = 0x60;
            nRegMsk = 0xffc0;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xf800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x07c0) | (nGainIdx << 11);
            }
            else
            {
                return -1;
            }
            break;

        default:
            return -1;
    }

    HalBachWriteReg(nBank, nAddr, nRegMsk, nValue);
    return 0;
}

int HalAudDpgaSetGainFading(EN_CHIP_DPGA eDpga, U8 nFading, S8 ch)
{
    U8            nAddr;
    U16           nRegMsk, nValue;
    U8            nFadingEn, nFadingValue;
    BachRegBank_e nBank = E_BACH_REG_BANK1;

    if (nFading > 7)
    {
        return -1;
    }

    if (nFading == 0)
    {
        nFadingEn    = 0;
        nFadingValue = 0;
    }
    else
    {
        nFadingEn    = 1;
        nFadingValue = nFading - 1;
    }

    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            nAddr   = 0x40;
            nRegMsk = 0x003a;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0 || ch == 1)
            {
                nValue = (nValue & 0xffc5) | (nFadingEn << 1) | (nFadingValue << 3);
            }
            else
            {
                return -1;
            }
            break;

        default:
            return -1;
    }

    HalBachWriteReg(nBank, nAddr, nRegMsk, nValue);
    return 0;
}

BOOL HalAudDigMicBckMode(U8 uMode8K, U8 uMode16K, U8 uMode32K, U8 uMode48K)
{
    if (uMode8K < 1 || uMode8K > 7)
    {
        return FALSE;
    }
    if (uMode16K < 8 || uMode16K > 14)
    {
        return FALSE;
    }
    if (uMode32K != 15)
    {
        return FALSE;
    }
    if (uMode48K != 16)
    {
        return FALSE;
    }

    g_nDmicBckMode8K  = uMode8K;
    g_nDmicBckMode16K = uMode16K;
    g_nDmicBckMode32K = uMode32K;
    g_nDmicBckMode48K = uMode48K;
    return TRUE;
}

BOOL HalAudDigMicBckExtMode(U8 nModeExt)
{
    g_nDmicBckModeExt = nModeExt;
    return TRUE;
}

inline int HalAudDigMicEnable(CHIP_AI_DMIC_e eDmic, BOOL bEn)
{
    U16 nMask;

    switch (eDmic)
    {
        case E_CHIP_AI_DMIC_A:
            if (bEn)
            {
                _MSleep(2);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x02, 0x0004, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x20, 0x0070, 0x0000);
            }
            else
            {
                nMask = 0x0004;
                HalBachWriteReg(E_BACH_REG_BANK3, 0x02, nMask, nMask);
                nMask = 0x0070;
                HalBachWriteReg(E_BACH_REG_BANK3, 0x20, nMask, nMask);
            }
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudDigMicSetRate(CHIP_AI_DMIC_e eDmic, AudRate_e eRate)
{
    int i;

    switch (eDmic)
    {
        case E_CHIP_AI_DMIC_A:
            if (g_nDmicBckModeExt)
            {
                HalBachWriteReg(E_BACH_REG_BANK3, 0x0e, 0x0001, g_nDmicBckModeExt);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x0e, 0x0008, 0x0008);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x0e, 0x0070, 0x0010);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x0a, 0x00f0, 0x0090);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x0a, 0x8000, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x42, 0x0001, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x44, 0x0001, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x46, 0x0001, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK2, 0x60, 0x0008, 0x0008);
                HalBachWriteReg(E_BACH_REG_BANK2, 0x60, 0x0007, 0x0001);
                return 0;
            }

            HalBachWriteReg(E_BACH_REG_BANK3, 0x0e, 0x0001, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK3, 0x0a, 0x8000, 0x8000);

            g_eDmicSmpRat[E_CHIP_AI_DMIC_A] = eRate;
            for (i = 0; i < 6; i++)
            {
                HalAudDigMicSetGain(E_CHIP_AI_DMIC_A, g_nDmicGain[E_CHIP_AI_DMIC_A][i], i);
            }

            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x08, 0x001f, g_nDmicBckMode8K);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x42, 0x0001, 0x0001);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x44, 0x0001, 0x0001);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x46, 0x0001, 0x0001);
                    break;
                case E_AUD_RATE_16K:
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x08, 0x001f, g_nDmicBckMode16K);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x42, 0x0001, 0x0001);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x44, 0x0001, 0x0001);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x46, 0x0001, 0x0001);
                    break;
                case E_AUD_RATE_32K:
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x08, 0x001f, g_nDmicBckMode32K);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x42, 0x0001, 0x0000);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x44, 0x0001, 0x0000);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x46, 0x0001, 0x0000);
                    break;
                case E_AUD_RATE_48K:
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x08, 0x001f, g_nDmicBckMode48K);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x42, 0x0001, 0x0000);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x44, 0x0001, 0x0000);
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x46, 0x0001, 0x0000);
                    break;
                default:
                    return -1;
            }
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudDigMicSetGain(CHIP_AI_DMIC_e eDmic, S8 s8Gain, S8 ch)
{
    U16 nGain, nAddr, nRegMsk, nPos;

    if (eDmic != E_CHIP_AI_DMIC_A)
    {
        return -1;
    }

    if (s8Gain > 6)
    {
        return -1;
    }

    g_nDmicGain[E_CHIP_AI_DMIC_A][ch] = s8Gain;

    nGain = s8Gain;
    if (g_eDmicSmpRat[E_CHIP_AI_DMIC_A] == E_AUD_RATE_48K || g_eDmicSmpRat[E_CHIP_AI_DMIC_A] == E_AUD_RATE_32K)
    {
        nGain = s8Gain + 1;
    }

    if (ch == 0)
    {
        nAddr   = 0x42;
        nRegMsk = 0x0700;
        nPos    = 8;
    }
    else if (ch == 1)
    {
        nAddr   = 0x42;
        nRegMsk = 0x7000;
        nPos    = 12;
    }
    else if (ch == 2)
    {
        nAddr   = 0x44;
        nRegMsk = 0x0700;
        nPos    = 8;
    }
    else if (ch == 3)
    {
        nAddr   = 0x44;
        nRegMsk = 0x7000;
        nPos    = 12;
    }
    else if (ch == 4)
    {
        nAddr   = 0x46;
        nRegMsk = 0x0700;
        nPos    = 8;
    }
    else if (ch == 5)
    {
        nAddr   = 0x46;
        nRegMsk = 0x7000;
        nPos    = 12;
    }
    else
    {
        return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK3, nAddr, nRegMsk, nGain << nPos);
    return 0;
}

int HalAudAiSetGain(AI_CH_e eAiCh, S16 s16Gain)
{
    int ret;
    int ch;
    int v;
    U16 adcGain;
    U16 preGain;

    v = s16Gain;
    if (v < 0 || v > 21)
    {
        return -1;
    }

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
            ch      = (eAiCh == E_AI_CH_ADC_A_0) ? E_CHIP_AI_ADC_A : E_CHIP_AI_ADC_B;
            adcGain = g_aMicInCombineGainTable[v][0];
            preGain = g_aMicInCombineGainTable[v][1];
            ret     = HalAudAtopSetAdcGain(ch, adcGain);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudAtopMicAmpGain(ch, preGain);
            if (ret != 0)
            {
                return -1;
            }
            break;

        case E_AI_CH_DMIC_A_0:
        case E_AI_CH_DMIC_A_1:
        case E_AI_CH_DMIC_A_2:
        case E_AI_CH_DMIC_A_3:
        case E_AI_CH_DMIC_A_4:
        case E_AI_CH_DMIC_A_5:
            if (eAiCh == E_AI_CH_DMIC_A_0)
                ch = 0;
            else if (eAiCh == E_AI_CH_DMIC_A_1)
                ch = 1;
            else if (eAiCh == E_AI_CH_DMIC_A_2)
                ch = 2;
            else if (eAiCh == E_AI_CH_DMIC_A_3)
                ch = 3;
            else if (eAiCh == E_AI_CH_DMIC_A_4)
                ch = 4;
            else
                ch = 5;
            ret = HalAudDigMicSetGain(E_CHIP_AI_DMIC_A, v, ch);
            if (ret != 0)
            {
                return -1;
            }
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudAiSetIfSampleRate(MHAL_AI_IF_e eAiIf, u32 nSampleRate)
{
    AudRate_e eRate;

    switch (nSampleRate)
    {
        case 8000:
            eRate = E_AUD_RATE_8K;
            break;
        case 11000:
            eRate = E_AUD_RATE_11K;
            break;
        case 12000:
            eRate = E_AUD_RATE_12K;
            break;
        case 16000:
            eRate = E_AUD_RATE_16K;
            break;
        case 22000:
            eRate = E_AUD_RATE_22K;
            break;
        case 24000:
            eRate = E_AUD_RATE_24K;
            break;
        case 32000:
            eRate = E_AUD_RATE_32K;
            break;
        case 44000:
            eRate = E_AUD_RATE_44K;
            break;
        case 48000:
            eRate = E_AUD_RATE_48K;
            break;
        default:
            return -1;
    }

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0c00, 0x0000);
                    break;
                case E_AUD_RATE_16K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0c00, 0x0400);
                    break;
                case E_AUD_RATE_32K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0c00, 0x0800);
                    break;
                case E_AUD_RATE_48K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0c00, 0x0c00);
                    break;
                default:
                    return -1;
            }
            break;

        default:
            break;
    }

    return 0;
}

int HalAudAoSetIfSampleRate(MHAL_AO_IF_e eAoIf, u32 nSampleRate)
{
    int       ret;
    AudRate_e eRate;

    switch (nSampleRate)
    {
        case 8000:
            eRate = E_AUD_RATE_8K;
            break;
        case 11000:
            eRate = E_AUD_RATE_11K;
            break;
        case 12000:
            eRate = E_AUD_RATE_12K;
            break;
        case 16000:
            eRate = E_AUD_RATE_16K;
            break;
        case 22000:
            eRate = E_AUD_RATE_22K;
            break;
        case 24000:
            eRate = E_AUD_RATE_24K;
            break;
        case 32000:
            eRate = E_AUD_RATE_32K;
            break;
        case 44000:
            eRate = E_AUD_RATE_44K;
            break;
        case 48000:
            eRate = E_AUD_RATE_48K;
            break;
        default:
            return -1;
    }

    if (eAoIf & (E_MHAL_AO_IF_DAC_A_0 | E_MHAL_AO_IF_DAC_B_0))
    {
        ret = HalAudDmaSetRate(E_CHIP_AIO_DMA_AO_A, eRate);
        if (ret != 0)
        {
            return -1;
        }
    }

    return 0;
}

int HalAudAiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh, S16 s16Gain)
{
    int ret;
    int dpgaCh;
    int dpga;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
            dpga   = E_CHIP_DPGA_C;
            dpgaCh = 0;
            break;
        case E_AI_CH_ADC_B_0:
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
            return -1;
    }

    if (s16Gain != -64)
    {
        g_nDpgaGain[dpga][dpgaCh] = s16Gain;
    }

    ret = HalAudDpgaSetGain(dpga, s16Gain, dpgaCh);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

int HalAudAoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, S16 s16Gain, U8 nFading)
{
    int ret;
    int dpgaCh = nDmaCh & 1;
    int dpga   = 0;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            ret = _HalAudAoaSelectDpgaByIf(eAoCh, &dpga);
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            ret = _HalAudAoDirectSelectDpgaByIf(eAoCh, &dpga);
            break;
        default:
            return -1;
    }

    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudDpgaSetGainFading(dpga, nFading, dpgaCh);
    if (ret != 0)
    {
        return -1;
    }

    if (s16Gain != -64)
    {
        g_nDpgaGain[dpga][dpgaCh] = s16Gain;
    }

    ret = HalAudDpgaSetGain(dpga, s16Gain, dpgaCh);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

int HalAudAiSetDpgaMute(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AI_CH_e eAiCh, BOOL bEn)
{
    int ret;
    int dpgaCh;
    int dpga;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
            dpga   = E_CHIP_DPGA_C;
            dpgaCh = 0;
            break;
        case E_AI_CH_ADC_B_0:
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
            return -1;
    }

    if (bEn)
    {
        ret = HalAudDpgaSetGain(dpga, -64, dpgaCh);
    }
    else
    {
        ret = HalAudDpgaSetGain(dpga, g_nDpgaGain[dpga][dpgaCh], dpgaCh);
    }

    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

int HalAudAoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, U8 nDmaCh, AO_CH_e eAoCh, BOOL bEn, U8 nFading)
{
    int ret;
    int dpgaCh = nDmaCh & 1;
    int dpga   = 0;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            ret = _HalAudAoaSelectDpgaByIf(eAoCh, &dpga);
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            ret = _HalAudAoDirectSelectDpgaByIf(eAoCh, &dpga);
            break;
        default:
            return -1;
    }

    if (ret != 0)
    {
        return -1;
    }

    if (bEn)
    {
        HalAudAoSetDpgaGain(eAioDma, nDmaCh, eAoCh, -64, nFading);
    }
    else
    {
        HalAudAoSetDpgaGain(eAioDma, nDmaCh, eAoCh, g_nDpgaGain[dpga][dpgaCh], nFading);
    }

    return 0;
}

int HalAudConfigDigMicSampleRate(CHIP_AI_DMIC_e eChipDmic, u32 nSampleRate)
{
    int       ret;
    AudRate_e eSampleRate;

    switch (nSampleRate)
    {
        case 8000:
            eSampleRate = E_AUD_RATE_8K;
            break;
        case 16000:
            eSampleRate = E_AUD_RATE_16K;
            break;
        case 32000:
            eSampleRate = E_AUD_RATE_32K;
            break;
        case 48000:
            eSampleRate = E_AUD_RATE_48K;
            break;
        default:
            return -1;
    }

    ret = HalAudDigMicSetRate(eChipDmic, eSampleRate);
    if (ret != 0)
    {
        return -1;
    }

    return 0;
}

int HalAudConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, u8 nChNum)
{
    U16 nConfigValue;

    switch (nChNum)
    {
        case 1:
            nConfigValue = 0;
            break;
        case 2:
            nConfigValue = 1;
            break;
        case 4:
            nConfigValue = 2;
            break;
        case 6:
            nConfigValue = 3;
            break;
        default:
            return -1;
    }

    switch (eChipDmic)
    {
        case E_CHIP_AI_DMIC_A:
            HalBachWriteReg(E_BACH_REG_BANK3, 0x02, 0x0070, nConfigValue << 4);
            break;
        default:
            return -1;
    }

    return 0;
}

int HalAudConfigSrcParam(AI_CH_e eAiCh, SrcParam_t *ptSrcParam)
{
    switch (eAiCh)
    {
        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
            switch (ptSrcParam->nSampleRate)
            {
                case 8000:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0xc000, 0x0000);
                    break;
                case 16000:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0xc000, 0x4000);
                    break;
                case 32000:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0xc000, 0x8000);
                    break;
                case 48000:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0xc000, 0xc000);
                    break;
                default:
                    return -1;
            }
            break;

        default:
            return -1;
    }

    return 0;
}

int HalAudAoIfMultiAttachAction(AO_CH_e eAoCh, U8 nAttachCount)
{
    int ret;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
            if (nAttachCount == 0)
            {
                ret = HalAudSetMux(E_AUD_MUX_SDM_DINL, 0);
                if (ret != 0)
                {
                    return -1;
                }
                ret = HalAudSetMux(E_AUD_MUX_SRC_MIXER1_L, 0);
                if (ret != 0)
                {
                    return -1;
                }
            }
            break;

        case E_AO_CH_DAC_B_0:
            if (nAttachCount == 0)
            {
                ret = HalAudSetMux(E_AUD_MUX_SDM_DINR, 0);
                if (ret != 0)
                {
                    return -1;
                }
                ret = HalAudSetMux(E_AUD_MUX_SRC_MIXER1_R, 1);
                if (ret != 0)
                {
                    return -1;
                }
            }
            break;

        default:
            break;
    }

    return 0;
}

int HalAudDmaImiToDmaW1(CHIP_AIO_DMA_e eAioDma, BOOL bEnable)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_B:
            HalBachWriteReg(E_BACH_REG_BANK4, 0xf2, 0x4000, bEnable ? 0x4000 : 0x0000);
            break;
        default:
            return -1;
    }

    return 0;
}

int HalAudDmaImiWaddrStart(CHIP_AIO_DMA_e eAioDma, U32 *AddrStart)
{
    U16 nAddrStart;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_B:
            nAddrStart = HalBachReadReg(E_BACH_REG_BANK4, 0xf8);
            *AddrStart = nAddrStart * 16;
            break;
        default:
            return -1;
    }

    return 0;
}

int HalAudDmaImiWaddrEnd(CHIP_AIO_DMA_e eAioDma, U32 *AddrEnd)
{
    U16 nAddrEnd;

    HalBachWriteReg(E_BACH_REG_BANK4, 0xf2, 0x8000, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK4, 0xf2, 0x8000, 0x8000);

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_B:
            nAddrEnd = HalBachReadReg(E_BACH_REG_BANK4, 0xf6);
            *AddrEnd = nAddrEnd * 16;
            break;
        default:
            return -1;
    }

    return 0;
}

int HalAudDmaImiInit(U64 nBufAddrOffset, U32 nBufSize)
{
    HalBachSysSetBankBaseAddr(0xfd000000);
    HalAudMainInit();
    HalAudDmaSetPhyAddr(E_CHIP_AIO_DMA_AI_B, nBufAddrOffset, nBufSize);
    HalAudDmaSetRate(E_CHIP_AIO_DMA_AI_B, E_AUD_RATE_16K);
    HalAudDmaMonoEnable(E_CHIP_AIO_DMA_AI_B, TRUE, FALSE);
    HalAudDmaImiToDmaW1(E_CHIP_AIO_DMA_AI_B, TRUE);
    _HalAudAtopEnableRef(TRUE);
    _HalAudAtopAdc(E_CHIP_AI_ADC_A, TRUE);
    _HalAudAtopEnablePreamp(E_CHIP_AI_ADC_A, TRUE);
    HalAudAtopSetAdcMux(E_CHIP_AI_ADC_A, E_CHIP_ADC_MUX_MICIN);
    HalAudAtopSetAdcGain(E_CHIP_AI_ADC_A, 9);
    HalAudSetMux(E_AUD_MUX_DMAWR1, 1);
    HalAudSetMux(E_AUD_MUX_DMAWR1_MCH, 0);
    return 0;
}

int HalAudVadSetValue(BOOL bEnable)
{
    g_bVadActive = bEnable;
    return 0;
}

void HalAudKeepAdcPowerOn(U8 u8AdcPowerOn)
{
    g_nKeepAdcPowrOn = u8AdcPowerOn;
}

void HalAudKeepDacPowerOn(U8 u8DacPowerOn)
{
    g_nKeepDacPowrOn = u8DacPowerOn;
}
