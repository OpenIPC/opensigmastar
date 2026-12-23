#include "cam_os_wrapper.h"
#include "../../common/hal_audio_common.h"
#include "../../common/hal_audio_config.h"
#include "../pub/hal_audio_reg.h"
#include "../pub/hal_audio_types.h"
#include "../../common/hal_audio_api.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define MIU_WORD_BYTE_SIZE 16

typedef enum
{
    FORCE_ZERO = 0,
    FORCE_NEGATIVE = 1,
    STEP_UP = 2,
    STEP_DOWN = 3,
} AudSdmDin_e;

static inline void _uDelay(U32 u32MicroSeconds);
static inline void _mSleep(U32 u32MilliSeconds);
static inline void _HalAudSysInit(void);
static inline void _HalAudAtopInit(void);
static inline void _HalAudDmicRegInit(void);
static inline BOOL _HalAudDmaFirstInit(void);
static inline BOOL _HalAudDmaWrMchInit(void);
static inline void _HalAudDpgaInit(void);
static inline void _HalAudPadMuxInit(void);
static inline BOOL _HalAudIntEnable(void);
static void _HalAudAtopAdc(BOOL bEnable);
static inline void _HalAudAtopDac(BOOL bEnable);
static inline void _HalAudAtopDacSoftFunc(AudSdmDin_e eIdx);
static inline void _HalAudAtopEnableRef(BOOL bEnable);
static inline void _HalAudAtopEnablePreamp(BOOL bEnable);
static BOOL _HalAudAtopSwitch(AudAtopPath_e ePath, BOOL bEnable);
static inline BOOL _HalAudDmaReInit(AudDmaChn_e eDmaChannel);
static inline BOOL _HalAudDmaRdIntEnable(AudDmaChn_e eDmaChannel, BOOL bUnderrun, BOOL bEmpty);
static inline BOOL _HalAudDmaWrIntEnable(AudDmaChn_e eDmaChannel, BOOL bOverrun, BOOL bFull);
static inline BOOL _HalAudDmaGetRdInt(AudDmaChn_e eDmaChannel, BOOL *bUnderrun, BOOL *bEmpty);
static inline BOOL _HalAudDmaGetWrInt(AudDmaChn_e eDmaChannel, BOOL *bOverrun, BOOL *bFull);
static inline BOOL _HalAudDmaRdGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbUnderrun, BOOL *pbEmtpy, BOOL *pbLocalEmpty);
static inline BOOL _HalAudDmaWrGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbOverrun, BOOL *pbFull, BOOL *pbLocalFull);
static U32 _HalAudDmaGetRawMiuUnitLevelCnt(AudDmaChn_e eDmaChannel);
static inline BOOL _HalAudDmaGetMchSelConfigValue(AudMchSel_e eMchSel, U16 *nChSel);
static inline U32 _HalAudBckCalculate(AudRate_e eRate, AudBitWidth_e eWidth, U16 Chn);
static inline BOOL _HalAudI2sSetBck(AudI2s_e eI2s, U32 nNfValue);
static inline BOOL _HalAudMckCalculate(AudI2s_e eI2s, AudI2sMck_e eMck);
static inline BOOL _HalAudI2sSetClkRef(AudI2s_e eI2s, AudI2sClkRef_e eI2sClkRef);
static inline void _HalAudDmaSetMiuSel(AudDmaChn_e eDmaChannel, U32 nBufAddrOffset);
static inline void _HalAudDpgaCalGain(S8 s8Gain, U8 *pU8GainIdx);
static inline void _HalAudI2sPcmMode(BOOL bEnable);
void HalAudMainInit(void);
void HalAudMainDeInit(void);
void HalAudSetAoAmpCb(AoAmpCb cb);
BOOL HalAudSetMux(AudMux_e eMux, U8 nChoice);
BOOL HalAudSetPadMux(AudPadMux_e PadMux, BOOL bEnable);
BOOL HalAudSrcSetRate(AudRate_e eRate);
BOOL HalAudAtopOpen(AudAtopPath_e ePath);
BOOL HalAudAtopClose(AudAtopPath_e ePath);
BOOL HalAudAtopMicAmpGain(AudAdcSel_e eAdcSel, U16 nSel, S8 ch);
BOOL HalAudAtopSetAdcGain(AudAdcSel_e eAdcSel, U16 nSel, S8 ch);
inline BOOL HalAudAtopSetAdcMux(AudAdcSel_e eAdcSel);
BOOL HalAudAtopSwap(BOOL bEnable);
BOOL HalAudI2sSaveRxTdmWsPgm(BOOL bEnable);
BOOL HalAudI2sSaveRxTdmWsWidth(U8 nWsWidth);
BOOL HalAudI2sSaveRxTdmWsInv(BOOL bEnable);
BOOL HalAudI2sSaveRxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4);
BOOL HalAudI2sSaveTxTdmWsPgm(BOOL bEnable);
BOOL HalAudI2sSaveTxTdmWsWidth(U8 nWsWidth);
BOOL HalAudI2sSaveTxTdmWsInv(BOOL bEnable);
BOOL HalAudI2sSaveTxTdmChSwap(U8 nSwap_0_2, U8 nSwap_0_4);
inline BOOL HalAudKeepAdcPowerOn(U8 u8AdcPowerOn);
BOOL HalAudKeepDacPowerOn(U8 u8DacPowerOn);
BOOL HalAudI2sSaveTxTdmActiveSlot(U8 nActiveSlot);
BOOL HalAudI2sSetTdmDetails(AudI2s_e eI2s);
BOOL HalAudI2sSetKeepClk(BOOL bEnable);
BOOL HalAudI2sSetPcmMode(BOOL bEnable);
BOOL HalAudI2sSetRate(AudI2s_e eI2s, AudRate_e eRate);
BOOL HalAudI2sSetTdmMode(AudI2s_e eI2s, AudI2sMode_e eMode);
BOOL HalAudI2sSetMsMode(AudI2s_e eI2s, AudI2sMsMode_e eMsMode);
BOOL HalAudI2sSetFmt(AudI2s_e eI2s, AudI2sFmt_e eFmt);
BOOL HalAudI2sSetWidth(AudI2s_e eI2s, AudBitWidth_e eWidth);
BOOL HalAudI2sSetChannel(AudI2s_e eI2s, U16 nChannel);
BOOL HalAudI2sSetWireMode(AudI2s_e eI2s, AudWireMode_e eWireMode);
BOOL HalAudI2sSetTdmSlotConfig(AudI2s_e eI2s, U16 nSlotMsk, AudTdmChnMap_e eMap);
BOOL HalAudI2sEnableMck(AudI2s_e eI2s, BOOL bEnable);
BOOL HalAudI2sSetMck(AudI2s_e eI2s, AudI2sMck_e eMck);
BOOL HalAudI2sEnable(AudI2s_e eI2s, BOOL bEnable);
BOOL HalAudDmaSetRate(AudDmaChn_e eDmaChannel, AudRate_e eRate);
BOOL HalAudDmaGetRate(AudDmaChn_e eDmaChannel, AudRate_e *eRate, U32 *nRate);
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
inline void HalAudDpgaCtrl(AudDpga_e eDpga, BOOL bEnable, BOOL bMute, BOOL bFade);
BOOL HalAudDpgaSetGain(AudDpga_e eDpga, S8 gain, S8 ch);
BOOL HalAudDpgaSetGainOffset(AudDpga_e eDpga, S8 gainRegValue, S8 ch);
BOOL HalAudDpgaSetGainFading(AudDpga_e eDpga, U8 nFading, S8 ch);
BOOL HalAudDigMicEnable(BOOL bEn);
BOOL HalAudDigMicSetChannel(U16 nCh);
BOOL HalAudDigMicBckMode(U8 uMode8K, U8 uMode16K, U8 uMode32K, U8 uMode48K);
BOOL HalAudDigMicSetRate(AudRate_e eRate);
inline BOOL HalAudDigMicSetGain(S8 s8Gain, S8 ch);
BOOL HalAudCfgI2sIfPrivateCb(void *pPriData);
BOOL HalAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain);
BOOL HalAud2Hdmi(BOOL bEnable);
BOOL HalAudPriSetPadMuxI2sTdmTx(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxI2sTdmRx(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxMck(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxI2sMode(S32 nPadMuxMode);

static inline void _uDelay(U32 u32MicroSeconds)
{
    CamOsUsDelay(u32MicroSeconds);
}

static inline void _mSleep(U32 u32MilliSeconds)
{
    CamOsMsSleep(u32MilliSeconds);
}

static U8 _gnAdcMode23 = 1;
static S32 _gaPadMuxMode[AUD_PAD_MUX_NUM] = { 5, 6, 7, 7, 0 };

static BOOL _gbAdcActive = FALSE;
static BOOL _gbDacActive = FALSE;
static BOOL _gbAtopStatus[AUD_ATOP_NUM];
static AudI2sCfg_t _gaI2sCfg[AUD_I2S_NUM];

static AudAtopPath_e __maybe_unused _gnAdcSelect = AUD_ADC_LINEIN;

static BOOL _gbI2sMckRxActive = FALSE, _gbI2sMckTxActive = FALSE;
static BOOL _gbI2sModeRxActive = FALSE, _gbI2sModeTxActive = FALSE;
static BOOL _gbI2sKeepClk = FALSE;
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

static AoAmpCb _HalAudAoAmpCb = NULL;

static AudRate_e _geDmicSmpRat = AUD_RATE_NULL;
static S8 _gnDmicGain[4];
static U8 _gnDmicBckMode8K = 7;
static U8 _gnDmicBckMode16K = 12;
static U8 _gnDmicBckMode32K = 15;
static U8 _gnDmicBckMode48K = 16;

static inline void _HalAudSysInit(void)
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
    HalBachWriteRegByte(0x0015032D, 0xFF, 0xC0);
    HalBachWriteRegByte(0x0015031D, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150226, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150227, 0xFF, 0xD4);
    HalBachWriteRegByte(0x00150248, 0xFF, 0x07);
    HalBachWriteRegByte(0x00150249, 0xFF, 0x00);
    HalBachWriteRegByte(0x00150250, 0xFF, 0x07);
    HalBachWriteRegByte(0x00150378, 0xFF, 0x1C);
    HalBachWriteRegByte(0x00150379, 0xFF, 0x11);
    HalBachWriteRegByte(0x001502C8, 0xFF, 0xFD);
    HalBachWriteRegByte(0x001502C9, 0xFF, 0x09);
    HalBachWriteRegByte(0x001502CC, 0xFF, 0x00);
    HalBachWriteRegByte(0x001502CD, 0xFF, 0xF0);
}

static inline void _HalAudAtopInit(void)
{
    S32 i;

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
    HalBachWriteRegByte(0x00103412, 0xFF, 0x04);
    HalBachWriteRegByte(0x00103413, 0xFF, 0x02);
    HalBachWriteRegByte(0x00103414, 0xFF, 0x10);
    HalBachWriteRegByte(0x00103415, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103416, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103417, 0xFF, 0x00);
    HalBachWriteRegByte(0x00103418, 0xFF, 0x77);
    HalBachWriteRegByte(0x00103419, 0xFF, 0x00);
    HalBachWriteRegByte(0x0010341A, 0xFF, 0x00);
    HalBachWriteRegByte(0x0010341B, 0xFF, 0x30);

    for (i = 0; i < AUD_ATOP_NUM; i++)
    {
        _HalAudAtopSwitch(i, FALSE);
    }

    HalAudAtopSetAdcMux(AUD_ADC_SEL_LINEIN);
}

static inline void _HalAudDmicRegInit(void)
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
    HalBachWriteRegByte(0x0015039E, 0xFF, 0x30);
    HalBachWriteRegByte(0x0015039F, 0xFF, 0x00);
}

static inline BOOL _HalAudDmaFirstInit(void)
{
    HalBachWriteReg(BACH_REG_BANK1, 0x88, 0xFFFF, 0);
    HalBachWriteReg(BACH_REG_BANK1, 0x98, 0xFFFF, 0);

    HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0001, 0x0001);
    HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0001, 0);

    HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0014, 0x0014);

    HalBachWriteReg(BACH_REG_BANK1, 0xA8, 0xFFFF, 0);
    HalBachWriteReg(BACH_REG_BANK1, 0xB8, 0xFFFF, 0);

    HalBachWriteReg(BACH_REG_BANK1, 0xA0, 0x0001, 0x0001);
    HalBachWriteReg(BACH_REG_BANK1, 0xA0, 0x0001, 0);

    HalBachWriteReg(BACH_REG_BANK1, 0xA0, 0x0014, 0x0014);

    return TRUE;
}

static inline BOOL _HalAudDmaWrMchInit(void)
{
    HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x0020, 0);
    HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x0010, 0);
    HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x0001, 0x0001);

    HalBachWriteReg(BACH_REG_BANK2, 0x98, 0x0020, 0);
    HalBachWriteReg(BACH_REG_BANK2, 0x98, 0x0010, 0);
    HalBachWriteReg(BACH_REG_BANK2, 0x98, 0x0001, 0x0001);

    return TRUE;
}

static inline void _HalAudDpgaInit(void)
{
    U8 i;

    for (i = 0; i < AUD_DPGA_NUM; i++)
    {
        HalAudDpgaCtrl(i, TRUE, TRUE, TRUE);
    }
}

static inline void _HalAudPadMuxInit(void)
{
    _gbI2sMckRxActive = FALSE;
    _gbI2sMckTxActive = FALSE;
    _gbI2sModeRxActive = FALSE;
    _gbI2sModeTxActive = FALSE;

    HalAudSetPadMux(AUD_PAD_MUX_DMIC, FALSE);
    HalAudSetPadMux(AUD_PAD_MUX_I2S_TX, FALSE);
    HalAudSetPadMux(AUD_PAD_MUX_I2S_RX, FALSE);
}

static inline BOOL _HalAudIntEnable(void)
{
    HalBachWriteReg(BACH_REG_BANK2, 0x0E, 0x0002, 0x0002);

    return TRUE;
}

static void _HalAudAtopAdc(BOOL bEnable)
{
    U16 nMask = 0x002D;

    if (bEnable)
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x06, nMask, 0);
        HalBachWriteReg(BACH_REG_BANK4, 0x16, nMask, 0);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x06, nMask, 0x0025);
    }

    HalBachWriteReg(BACH_REG_BANK4, 0x04, 0xC000, _gnAdcMode23 << 14);
    HalBachWriteReg(BACH_REG_BANK4, 0x04, 0x0C00, _gnAdcMode23 << 10);
}

static inline void _HalAudAtopDac(BOOL bEnable)
{
    U16 nMask = 0x0652;

    if (bEnable)
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x06, nMask, 0);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x06, nMask, nMask);
    }
}

static inline void _HalAudAtopDacSoftFunc(AudSdmDin_e eIdx)
{
    switch (eIdx)
    {
        case FORCE_ZERO:
            HalBachWriteReg(BACH_REG_BANK2, 0x7A, 0xE000, 0x8000);
            HalBachWriteReg(BACH_REG_BANK2, 0x7C, 0xE000, 0x8000);
            break;

        case FORCE_NEGATIVE:
            HalBachWriteReg(BACH_REG_BANK2, 0x7A, 0xE000, 0xE000);
            HalBachWriteReg(BACH_REG_BANK2, 0x7C, 0xE000, 0xE000);
            break;

        case STEP_UP:
            HalBachWriteReg(BACH_REG_BANK2, 0x7A, 0xE000, 0xA000);
            HalBachWriteReg(BACH_REG_BANK2, 0x7C, 0xE000, 0xA000);
            _mSleep(150);
            HalBachWriteReg(BACH_REG_BANK2, 0x7A, 0xE000, 0);
            HalBachWriteReg(BACH_REG_BANK2, 0x7C, 0xE000, 0);
            break;

        case STEP_DOWN:
            HalBachWriteReg(BACH_REG_BANK2, 0x7A, 0xE000, 0xC000);
            HalBachWriteReg(BACH_REG_BANK2, 0x7C, 0xE000, 0xC000);
            _mSleep(150);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eIdx = %d, error !] \n", __FUNCTION__, 399, eIdx);
            break;
    }
}

static inline void _HalAudAtopEnableRef(BOOL bEnable)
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

static inline void _HalAudAtopEnablePreamp(BOOL bEnable)
{
    if (bEnable)
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x06, 0x0180, 0);
        HalBachWriteReg(BACH_REG_BANK4, 0x16, 0x0180, 0);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x06, 0x0180, 0x0180);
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
                _gbAtopStatus[AUD_ADC_LINEIN] = FALSE;
                _gbAdcActive = FALSE;
            }
            break;

        case AUD_ADC_MICIN:
            if (bEnable)
            {
                _HalAudAtopAdc(TRUE);
                _HalAudAtopEnablePreamp(TRUE);
                _mSleep(50);
                _gbAdcActive = TRUE;
                _gbAtopStatus[AUD_ADC_MICIN] = TRUE;
            }
            else
            {
                _HalAudAtopAdc(FALSE);
                _HalAudAtopEnablePreamp(FALSE);
                _gbAdcActive = FALSE;
                _gbAtopStatus[AUD_ADC_MICIN] = FALSE;
            }
            break;

        case AUD_DAC_LINEOUT:
            if (bEnable)
            {
                _HalAudAtopDacSoftFunc(FORCE_NEGATIVE);
                _HalAudAtopDac(TRUE);
                _HalAudAtopDacSoftFunc(STEP_UP);
                _gbAtopStatus[AUD_DAC_LINEOUT] = TRUE;
                _gbDacActive = TRUE;

                _HalAudAoAmpCb(TRUE, 0);
                _HalAudAoAmpCb(TRUE, 1);
            }
            else
            {
                _HalAudAoAmpCb(FALSE, 0);
                _HalAudAoAmpCb(FALSE, 1);

                _HalAudAtopDacSoftFunc(FORCE_ZERO);
                _HalAudAtopDacSoftFunc(STEP_DOWN);
                _HalAudAtopDac(FALSE);

                _gbAtopStatus[AUD_DAC_LINEOUT] = FALSE;
                _gbDacActive = FALSE;
            }
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n", __FUNCTION__, 495, ePath);
            return FALSE;
    }

    return TRUE;
}

static inline BOOL _HalAudDmaReInit(AudDmaChn_e eDmaChannel)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x2000, 0);
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x4000, 0x4000);
            _mSleep(2);
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x4000, 0);
            break;

        case AUD_DMA_WRITER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xB2, 0x2000, 0);
            HalBachWriteReg(BACH_REG_BANK1, 0xB2, 0x4000, 0x4000);
            _mSleep(2);
            HalBachWriteReg(BACH_REG_BANK1, 0xB2, 0x4000, 0);
            break;

        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x2000, 0);
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x4000, 0x4000);
            _mSleep(2);
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x4000, 0);
            break;

        case AUD_DMA_READER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xA2, 0x2000, 0);
            HalBachWriteReg(BACH_REG_BANK1, 0xA2, 0x4000, 0x4000);
            _mSleep(2);
            HalBachWriteReg(BACH_REG_BANK1, 0xA2, 0x4000, 0);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 535, eDmaChannel);
            return FALSE;
    }

    return TRUE;
}

static inline BOOL _HalAudDmaRdIntEnable(AudDmaChn_e eDmaChannel, BOOL bUnderrun, BOOL bEmpty)
{
    U8 nAddr;
    BachRegBank_e eBank;
    U16 nConfigValue;

    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            eBank = BACH_REG_BANK1;
            nAddr = 0x80;
            break;

        case AUD_DMA_READER2:
            eBank = BACH_REG_BANK1;
            nAddr = 0xA0;
            break;

        default:
            return FALSE;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);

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

    HalBachWriteReg(eBank, nAddr, 0x2400, nConfigValue);

    return TRUE;
}

static inline BOOL _HalAudDmaWrIntEnable(AudDmaChn_e eDmaChannel, BOOL bOverrun, BOOL bFull)
{
    U8 nAddr;
    BachRegBank_e eBank;
    U16 nConfigValue;

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            eBank = BACH_REG_BANK1;
            nAddr = 0x80;
            break;

        case AUD_DMA_WRITER2:
            eBank = BACH_REG_BANK1;
            nAddr = 0xA0;
            break;

        default:
            return FALSE;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);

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

    HalBachWriteReg(eBank, nAddr, 0x4800, nConfigValue);

    return TRUE;
}

static inline BOOL _HalAudDmaGetRdInt(AudDmaChn_e eDmaChannel, BOOL *bUnderrun, BOOL *bEmpty)
{
    BachRegBank_e eBank;
    U8 nAddr;
    U16 nConfigValue;

    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            eBank = BACH_REG_BANK1;
            nAddr = 0x80;
            break;

        case AUD_DMA_READER2:
            eBank = BACH_REG_BANK1;
            nAddr = 0xA0;
            break;

        default:
            return FALSE;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);

    *bUnderrun = (nConfigValue & 0x2000) ? TRUE : FALSE;
    *bEmpty = (nConfigValue & 0x0400) ? TRUE : FALSE;

    return TRUE;
}

static inline BOOL _HalAudDmaGetWrInt(AudDmaChn_e eDmaChannel, BOOL *bOverrun, BOOL *bFull)
{
    U8 nAddr;
    BachRegBank_e eBank;
    U16 nConfigValue;

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            eBank = BACH_REG_BANK1;
            nAddr = 0x80;
            break;

        case AUD_DMA_WRITER2:
            eBank = BACH_REG_BANK1;
            nAddr = 0xA0;
            break;

        default:
            return FALSE;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);

    *bOverrun = (nConfigValue & 0x4000) ? TRUE : FALSE;
    *bFull = (nConfigValue & 0x0800) ? TRUE : FALSE;

    return TRUE;
}

static inline BOOL _HalAudDmaRdGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbUnderrun, BOOL *pbEmtpy, BOOL *pbLocalEmpty)
{
    U8 nAddr;
    U16 nConfigValue;
    BachRegBank_e eBank;

    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            eBank = BACH_REG_BANK1;
            nAddr = 0x90;
            break;

        case AUD_DMA_READER2:
            eBank = BACH_REG_BANK1;
            nAddr = 0xB0;
            break;

        default:
            return FALSE;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);

    *pbUnderrun = (nConfigValue & 0x0004) ? TRUE : FALSE;
    *pbEmtpy = (nConfigValue & 0x0010) ? TRUE : FALSE;
    *pbLocalEmpty = (nConfigValue & 0x0080) ? TRUE : FALSE;

    return TRUE;
}

static inline BOOL _HalAudDmaWrGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbOverrun, BOOL *pbFull, BOOL *pbLocalFull)
{
    U8 nAddr;
    U16 nConfigValue;
    BachRegBank_e eBank;

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            eBank = BACH_REG_BANK1;
            nAddr = 0x90;
            break;

        case AUD_DMA_WRITER2:
            eBank = BACH_REG_BANK1;
            nAddr = 0xB0;
            break;

        default:
            return FALSE;
    }

    nConfigValue = HalBachReadReg(eBank, nAddr);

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

        case AUD_DMA_WRITER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xB2, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0xBE);
            HalBachWriteReg(BACH_REG_BANK1, 0xB2, 0x1000, 0);
            break;

        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x8E);
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x1000, 0);
            break;

        case AUD_DMA_READER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xA2, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0xAE);
            HalBachWriteReg(BACH_REG_BANK1, 0xA2, 0x1000, 0);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]HalAudioDmaGetLevelCnt - ERROR bank default case! [%s ## %d] \n", __FUNCTION__, 803);
            return 0;
    }

    return nConfigValue;
}

static inline BOOL _HalAudDmaGetMchSelConfigValue(AudMchSel_e eMchSel, U16 *nChSel)
{
    switch (eMchSel)
    {
        case AUD_MCH_SEL_DMIC01:
            *nChSel = 0;
            break;

        case AUD_MCH_SEL_DMIC23:
            *nChSel = 1;
            break;

        case AUD_MCH_SEL_AMIC01:
            *nChSel = 4;
            break;

        case AUD_MCH_SEL_AMIC23:
            *nChSel = 5;
            break;

        case AUD_MCH_SEL_I2S_RX01:
            *nChSel = 8;
            break;

        case AUD_MCH_SEL_I2S_RX23:
            *nChSel = 9;
            break;

        case AUD_MCH_SEL_I2S_RX45:
            *nChSel = 10;
            break;

        case AUD_MCH_SEL_I2S_RX67:
            *nChSel = 11;
            break;

        case AUD_MCH_SEL_SRC:
            *nChSel = 12;
            break;

        case AUD_MCH_SEL_NULL:
            *nChSel = 15;
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMchSel = %d, error !] \n", __FUNCTION__, 852, eMchSel);
            return FALSE;
    }

    return TRUE;
}

static inline U32 _HalAudBckCalculate(AudRate_e eRate, AudBitWidth_e eWidth, U16 Chn)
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

static inline BOOL _HalAudI2sSetBck(AudI2s_e eI2s, U32 nNfValue)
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
            break;

        default:
            return FALSE;
    }

    return TRUE;
}

static inline BOOL _HalAudMckCalculate(AudI2s_e eI2s, AudI2sMck_e eMck)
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

static inline BOOL _HalAudI2sSetClkRef(AudI2s_e eI2s, AudI2sClkRef_e eI2sClkRef)
{
    U16 nClkRefSetting;

    if (eI2s == AUD_I2S_CODEC_RX)
    {
        switch (eI2sClkRef)
        {
            case AUD_I2S_CLK_REF_DMIC:
                nClkRefSetting = 0;
                break;

            case AUD_I2S_CLK_REF_ADC:
                nClkRefSetting = 1;
                break;

            case AUD_I2S_CLK_REF_I2S_TDM_RX:
                nClkRefSetting = 2;
                break;

            case AUD_I2S_CLK_REF_SRC:
                nClkRefSetting = 3;
                break;

            default:
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - eI2sClkRef = %d, error !] \n", __FUNCTION__, 1009, eI2sClkRef);
                return FALSE;
        }

        HalBachWriteReg(BACH_REG_BANK2, 0x9A, 0x0003, nClkRefSetting);
    }
    else
    {
        return FALSE;
    }

    return TRUE;
}

static inline void _HalAudDmaSetMiuSel(AudDmaChn_e eDmaChannel, U32 nBufAddrOffset)
{
    U8 nMiuSel;
    U8 nValue;

    nMiuSel = (nBufAddrOffset & 0x80000000) ? 1 : 0;

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
        case AUD_DMA_READER1:
            nValue = nMiuSel << 4;
            HalBachWriteReg(BACH_REG_BANK1, 0xEE, 0x0030, nValue);
            break;

        case AUD_DMA_WRITER2:
        case AUD_DMA_READER2:
            nValue = nMiuSel << 6;
            HalBachWriteReg(BACH_REG_BANK1, 0xEE, 0x00C0, nValue);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]_HalAudDmaSetMiuSel - ERROR [%s ## %d] \n", __FUNCTION__, 1052);
            break;
    }
}

static inline void _HalAudDpgaCalGain(S8 s8Gain, U8 *pU8GainIdx)
{
    if (s8Gain > 34)
    {
        s8Gain = 34;
    }

    if (s8Gain < -63)
    {
        *pU8GainIdx = 0x7F;
    }
    else
    {
        *pU8GainIdx = (U8)(-(s8Gain * 2));
    }
}

static inline void _HalAudI2sPcmMode(BOOL bEnable)
{
    _gbI2sPcmMode = bEnable;
}

void HalAudMainInit(void)
{
    U16 nConfigValue;

    _HalAudSysInit();
    _HalAudDmicRegInit();
    _HalAudDmaFirstInit();
    _HalAudDmaWrMchInit();
    _HalAudDpgaInit();
    _HalAudPadMuxInit();
    _HalAudIntEnable();

    nConfigValue = HalBachReadReg2Byte(0x0010012E);
    if (!(nConfigValue & 0x0001))
    {
        HalBachWriteReg2Byte(0x0010012E, 0xFFFF, nConfigValue | 0x0001);
    }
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
    switch (eMux)
    {
        case AUD_MUX_MMC1:
            HalBachWriteReg(BACH_REG_BANK1, 0x06, 0x0020, (nChoice ? 0x0020 : 0));
            break;

        case AUD_MUX_MMC2:
            HalBachWriteReg(BACH_REG_BANK1, 0x06, 0x0010, (nChoice ? 0x0010 : 0));
            break;

        case AUD_MUX_DMARD1:
            HalBachWriteReg(BACH_REG_BANK2, 0x9A, 0x0008, (nChoice ? 0x0008 : 0));
            break;

        case AUD_MUX_DMARD2:
            HalBachWriteReg(BACH_REG_BANK2, 0x9A, 0x0004, (nChoice ? 0x0004 : 0));
            break;

        case AUD_MUX_DMAWR1:
            HalBachWriteReg(BACH_REG_BANK2, 0x1C, 0x0002, (nChoice ? 0x0002 : 0));
            break;

        case AUD_MUX_DMAWR1_MCH:
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x0002, (nChoice ? 0x0002 : 0));
            break;

        case AUD_MUX_DMAWR2_MCH:
            HalBachWriteReg(BACH_REG_BANK2, 0x98, 0x0002, (nChoice ? 0x0002 : 0));
            break;

        case AUD_MUX_I2STDM_RX:
            HalBachWriteReg(BACH_REG_BANK2, 0x78, 0x0001, (nChoice ? 0x0001 : 0));
            break;

        case AUD_MUX_I2S_TX:
            HalBachWriteReg(BACH_REG_BANK2, 0x2C, 0x000C, nChoice << 2);
            break;

        case AUD_MUX_I2S_CFG_00:
            HalBachWriteReg(BACH_REG_BANK2, 0x78, 0x0006, nChoice << 1);
            break;

        case AUD_MUX_SDM_DINL:
            HalBachWriteReg(BACH_REG_BANK1, 0xCC, 0x0700, nChoice << 8);
            break;

        case AUD_MUX_SDM_DINR:
            HalBachWriteReg(BACH_REG_BANK1, 0xCC, 0x0070, nChoice << 4);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eMux = %d, error !] \n", __FUNCTION__, 1161, eMux);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudSetPadMux(AudPadMux_e PadMux, BOOL bEnable)
{
    U16 nConfigValue;
    S32 nMode;

    if (_gaPadMuxMode[AUD_PAD_MUX_I2S_RXTX] && (PadMux == AUD_PAD_MUX_I2S_TX || PadMux == AUD_PAD_MUX_I2S_RX))
    {
        PadMux = AUD_PAD_MUX_I2S_RXTX;
    }

    switch (PadMux)
    {
        case AUD_PAD_MUX_I2S_RX:
            nConfigValue = HalBachReadReg2Byte(0x103CC4);
            nMode = _gaPadMuxMode[AUD_PAD_MUX_I2S_RX] << 4;
            if (bEnable)
            {
                _gbI2sModeRxActive = TRUE;
                nConfigValue |= nMode;
            }
            else
            {
                _gbI2sModeRxActive = FALSE;
                nConfigValue &= ~nMode;
            }
            HalBachWriteReg2Byte(0x103CC4, 0xFFFF, nConfigValue);

            nConfigValue = HalBachReadReg2Byte(0x103CC4);
            nMode = _gaPadMuxMode[AUD_PAD_MUX_I2S_MCK];
            if (bEnable)
            {
                nConfigValue |= nMode;
                HalBachWriteReg2Byte(0x103CC4, 0xFFFF, nConfigValue);
            }
            else
            {
                if (!(_gbI2sModeRxActive || _gbI2sKeepClk || _gbI2sModeTxActive))
                {
                    nConfigValue &= ~nMode;
                    HalBachWriteReg2Byte(0x103CC4, 0xFFFF, nConfigValue);
                }
            }
            break;

        case AUD_PAD_MUX_I2S_TX:
            nConfigValue = HalBachReadReg2Byte(0x103CC4);
            nMode = _gaPadMuxMode[AUD_PAD_MUX_I2S_TX] << 8;
            if (bEnable)
            {
                _gbI2sModeTxActive = TRUE;
                nConfigValue |= nMode;
            }
            else
            {
                _gbI2sModeTxActive = FALSE;
                nConfigValue &= ~nMode;
            }
            HalBachWriteReg2Byte(0x103CC4, 0xFFFF, nConfigValue);

            nConfigValue = HalBachReadReg2Byte(0x103CC4);
            nMode = _gaPadMuxMode[AUD_PAD_MUX_I2S_MCK];
            if (bEnable)
            {
                nConfigValue |= nMode;
                HalBachWriteReg2Byte(0x103CC4, 0xFFFF, nConfigValue);
            }
            else
            {
                if (!(_gbI2sModeRxActive || _gbI2sKeepClk || _gbI2sModeTxActive))
                {
                    nConfigValue &= ~nMode;
                    HalBachWriteReg2Byte(0x103CC4, 0xFFFF, nConfigValue);
                }
            }
            break;

        case AUD_PAD_MUX_I2S_RXTX:
            nConfigValue = HalBachReadReg2Byte(0x103CC4);
            nMode = _gaPadMuxMode[AUD_PAD_MUX_I2S_RXTX] << 12;
            if (bEnable)
            {
                _gbI2sModeRxActive = TRUE;
                _gbI2sModeTxActive = TRUE;
                nConfigValue |= nMode;
            }
            else
            {
                _gbI2sModeRxActive = FALSE;
                _gbI2sModeTxActive = FALSE;
                nConfigValue &= ~nMode;
            }
            HalBachWriteReg2Byte(0x103CC4, 0xFFFF, nConfigValue);

            nConfigValue = HalBachReadReg2Byte(0x103CC4);
            nMode = _gaPadMuxMode[AUD_PAD_MUX_I2S_MCK];
            if (bEnable)
            {
                nConfigValue |= nMode;
                HalBachWriteReg2Byte(0x103CC4, 0xFFFF, nConfigValue);
            }
            else
            {
                if (!(_gbI2sModeRxActive || _gbI2sKeepClk || _gbI2sModeTxActive))
                {
                    nConfigValue &= ~nMode;
                    HalBachWriteReg2Byte(0x103CC4, 0xFFFF, nConfigValue);
                }
            }
            break;

        case AUD_PAD_MUX_DMIC:
            nConfigValue = HalBachReadReg2Byte(0x103CF2);
            nMode = _gaPadMuxMode[AUD_PAD_MUX_DMIC];
            if (bEnable)
            {
                nConfigValue |= nMode;
            }
            else
            {
                nConfigValue &= ~nMode;
            }
            HalBachWriteReg2Byte(0x103CF2, 0xFFFF, nConfigValue);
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
            CamOsPrintf("[AUDIO HAL]HalAudSrcSetRate - ERROR SRC Sample Rate errors [%s ## %d] \n", __FUNCTION__, 1339);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudAtopOpen(AudAtopPath_e ePath)
{
    if (ePath >= AUD_ATOP_NUM)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n", __FUNCTION__, 1351, ePath);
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
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - Can't switch to ePath %d when AUD_ADC_MICIN is active, error !] \n", __FUNCTION__, 1366, ePath);
            return FALSE;
        }
    }
    else if (ePath == AUD_ADC_MICIN)
    {
        if (_gbAtopStatus[AUD_ADC_LINEIN] == TRUE)
        {
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - Can't switch to ePath %d when AUD_ADC_LINEIN is active, error !] \n", __FUNCTION__, 1375, ePath);
            return FALSE;
        }
    }

    if (_gbAtopStatus[ePath])
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath %d has been opened before, error !] \n", __FUNCTION__, 1395, ePath);
    }
    else
    {
        _HalAudAtopSwitch(ePath, TRUE);
    }

    return TRUE;
}

BOOL HalAudAtopClose(AudAtopPath_e ePath)
{
    if (ePath >= AUD_ATOP_NUM)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - ePath = %d, error !] \n", __FUNCTION__, 1406, ePath);
        return FALSE;
    }

    if (_gbAtopStatus[ePath])
    {
        _HalAudAtopSwitch(ePath, FALSE);
    }

    if (!_gbDacActive && !_gbAdcActive)
    {
        _HalAudAtopEnableRef(FALSE);
    }

    return TRUE;
}

BOOL HalAudAtopMicAmpGain(AudAdcSel_e eAdcSel, U16 nSel, S8 ch)
{
    U16 nRegMsk, nPos, nPos_ext, nGain;
    U8 nOffset;

    switch (eAdcSel)
    {
        case AUD_ADC_SEL_MICIN:
            if (ch == 0)
            {
                nOffset = 0x10;
                nRegMsk = 0x100C;
                nPos = 2;
                nPos_ext = 12;
            }
            else if (ch == 1)
            {
                nOffset = 0x10;
                nRegMsk = 0x2030;
                nPos = 4;
                nPos_ext = 13;
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
                return FALSE;
            }
            break;

        case AUD_ADC_SEL_MICIN2:
            if (ch == 0)
            {
                nOffset = 0x1A;
                nRegMsk = 0x100C;
                nPos = 2;
                nPos_ext = 12;
            }
            else if (ch == 1)
            {
                nOffset = 0x1A;
                nRegMsk = 0x2030;
                nPos = 4;
                nPos_ext = 13;
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
                return FALSE;
            }
            break;

        case AUD_ADC_SEL_MICIN_4CH:
            if (ch == 0)
            {
                nOffset = 0x10;
                nRegMsk = 0x100C;
                nPos = 2;
                nPos_ext = 12;
            }
            else if (ch == 1)
            {
                nOffset = 0x10;
                nRegMsk = 0x2030;
                nPos = 4;
                nPos_ext = 13;
            }
            else if (ch == 2)
            {
                nOffset = 0x1A;
                nRegMsk = 0x100C;
                nPos = 2;
                nPos_ext = 12;
            }
            else if (ch == 3)
            {
                nOffset = 0x1A;
                nRegMsk = 0x2030;
                nPos = 4;
                nPos_ext = 13;
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
                return FALSE;
            }
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eAdcPath = %d, error !] \n", __FUNCTION__, 1527, eAdcSel);
            return FALSE;
    }

    if (nSel > 5)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - Gain nSel = %d not Support, error !] \n", __FUNCTION__, 1533, nSel);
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

    HalBachWriteReg(BACH_REG_BANK4, nOffset, nRegMsk, nGain);

    return TRUE;
}

BOOL HalAudAtopSetAdcGain(AudAdcSel_e eAdcSel, U16 nSel, S8 ch)
{
    U16 nConfigValue, nRegMsk, nPos, nGain;
    U8 nOffset;

    switch (eAdcSel)
    {
        case AUD_ADC_SEL_LINEIN:
        case AUD_ADC_SEL_MICIN:
            if (ch == 0)
            {
                nOffset = 0x10;
                nConfigValue = 0x0001;
                nRegMsk = 0x0007;
                nPos = 0;
            }
            else if (ch == 1)
            {
                nOffset = 0x10;
                nConfigValue = 0x0002;
                nRegMsk = 0x0070;
                nPos = 4;
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
                return FALSE;
            }
            break;

        case AUD_ADC_SEL_MICIN2:
            if (ch == 0)
            {
                nOffset = 0x1A;
                nConfigValue = 0x0001;
                nRegMsk = 0x1C00;
                nPos = 10;
            }
            else if (ch == 1)
            {
                nOffset = 0x1A;
                nConfigValue = 0x0002;
                nRegMsk = 0xE000;
                nPos = 13;
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
                return FALSE;
            }
            break;

        case AUD_ADC_SEL_MICIN_4CH:
            if (ch == 0)
            {
                nOffset = 0x10;
                nConfigValue = 0x0001;
                nRegMsk = 0x0007;
                nPos = 0;
            }
            else if (ch == 1)
            {
                nOffset = 0x10;
                nConfigValue = 0x0002;
                nRegMsk = 0x0070;
                nPos = 4;
            }
            else if (ch == 2)
            {
                nOffset = 0x1A;
                nConfigValue = 0x0001;
                nRegMsk = 0x1C00;
                nPos = 10;
            }
            else if (ch == 3)
            {
                nOffset = 0x1A;
                nConfigValue = 0x0002;
                nRegMsk = 0xE000;
                nPos = 13;
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
                return FALSE;
            }
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eAdcPath = %d, error !] \n", __FUNCTION__, 1639, eAdcSel);
            return FALSE;
    }

    if (nSel > 9)
    {
        CamOsPrintf("[AUDIO HAL]AtopAdcGain - ERROR!! Level too large [%s ## %d] \n", __FUNCTION__, 1645);
        return FALSE;
    }

    nGain = nSel;

    if (nSel >= 8)
    {
        nGain = nSel - 2;
        HalBachWriteReg(BACH_REG_BANK4, nOffset, nConfigValue, nConfigValue);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK4, nOffset, nConfigValue, 0);

        if (nSel == 2)
        {
            nGain = 0;
        }
        else if (nSel < 2)
        {
            nGain = nSel + 1;
        }
    }

    HalBachWriteReg(BACH_REG_BANK4, 0x0C, nRegMsk, nGain << nPos);

    return TRUE;
}

BOOL HalAudAtopSetAdcMode(U8 u8AdcMode23)
{
    _gnAdcMode23 = u8AdcMode23;

    return TRUE;
}

inline BOOL HalAudAtopSetAdcMux(AudAdcSel_e eAdcSel)
{
    switch (eAdcSel)
    {
        case AUD_ADC_SEL_LINEIN:
            HalBachWriteReg(BACH_REG_BANK4, 0x0A, 0x00FF, 0);
            break;

        case AUD_ADC_SEL_MICIN:
            HalBachWriteReg(BACH_REG_BANK4, 0x0A, 0x00FF, 0x0077);
            break;

        case AUD_ADC_SEL_MICIN2:
            HalBachWriteReg(BACH_REG_BANK4, 0x18, 0x00FF, 0x0077);
            break;

        case AUD_ADC_SEL_MICIN_4CH:
            HalBachWriteReg(BACH_REG_BANK4, 0x0A, 0x00FF, 0x0077);
            HalBachWriteReg(BACH_REG_BANK4, 0x18, 0x00FF, 0x0077);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eAdcPath = %d, error !] \n", __FUNCTION__, 1694, eAdcSel);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudAtopSwap(BOOL bEnable)
{
    if (bEnable)
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x24, 0x0001, 0x0001);
        HalBachWriteReg(BACH_REG_BANK4, 0x24, 0x0040, 0x0040);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK4, 0x24, 0x0001, ~0x0001);
        HalBachWriteReg(BACH_REG_BANK4, 0x24, 0x0040, ~0x0040);
    }

    return TRUE;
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

BOOL HalAudI2sSaveRxTdmWsInv(BOOL bEnable)
{
    _gnI2sRxTdmWsInv = bEnable;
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

BOOL HalAudI2sSaveTxTdmWsInv(BOOL bEnable)
{
    _gnI2sTxTdmWsInv = bEnable;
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

inline BOOL HalAudKeepAdcPowerOn(U8 u8AdcPowerOn)
{
    return TRUE;
}

BOOL HalAudKeepDacPowerOn(U8 u8DacPowerOn)
{
    return TRUE;
}

BOOL HalAudI2sSaveTxTdmActiveSlot(U8 nActiveSlot)
{
    _gnI2sTxTdmActiveSlot = nActiveSlot;
    return TRUE;
}

BOOL HalAudI2sSetTdmDetails(AudI2s_e eI2s)
{
    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
            HalBachWriteReg(BACH_REG_BANK2, 0x60, 0x0080, (_gnI2sRxTdmWsPgm ? 0x0080 : 0));
            HalBachWriteReg(BACH_REG_BANK2, 0x60, 0x0020, (_gnI2sRxTdmWsInv ? 0x0020 : 0));
            HalBachWriteReg(BACH_REG_BANK2, 0x62, 0x03E0, _gnI2sRxTdmWsWidth << 5);
            HalBachWriteReg(BACH_REG_BANK2, 0x64, 0x0003, _gnI2sRxTdmChSwap);
            break;

        case AUD_I2S_CODEC_TX:
            HalBachWriteReg(BACH_REG_BANK2, 0x6A, 0x0080, (_gnI2sTxTdmWsPgm ? 0x0080 : 0));
            HalBachWriteReg(BACH_REG_BANK2, 0x6A, 0x0020, (_gnI2sTxTdmWsInv ? 0x0020 : 0));
            HalBachWriteReg(BACH_REG_BANK2, 0x6C, 0x1F00, _gnI2sTxTdmWsWidth << 8);
            HalBachWriteReg(BACH_REG_BANK2, 0x6C, 0x6000, _gnI2sTxTdmChSwap << 13);
            HalBachWriteReg(BACH_REG_BANK2, 0x6C, 0x00FF, _gnI2sTxTdmActiveSlot);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 1830, eI2s);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudI2sSetKeepClk(BOOL bEnable)
{
    _gbI2sKeepClk = bEnable;
    return TRUE;
}

BOOL HalAudI2sSetPcmMode(BOOL bEnable)
{
    return TRUE;
}

BOOL HalAudI2sSetRate(AudI2s_e eI2s, AudRate_e eRate)
{
    _gaI2sCfg[eI2s].eRate = eRate;

    return _HalAudI2sSetBck(eI2s, _HalAudBckCalculate(eRate, _gaI2sCfg[eI2s].eWidth, _gaI2sCfg[eI2s].nChannelNum));
}

BOOL HalAudI2sSetTdmMode(AudI2s_e eI2s, AudI2sMode_e eMode)
{
    U16 nTdmMode;

    switch (eMode)
    {
        case AUD_I2S_MODE_I2S:
            nTdmMode = 0;
            break;

        case AUD_I2S_MODE_TDM:
            nTdmMode = 0x2000;
            break;

        default:
            return FALSE;
    }

    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
            HalBachWriteReg(BACH_REG_BANK2, 0x60, 0x2000, nTdmMode);
            break;

        case AUD_I2S_CODEC_TX:
            HalBachWriteReg(BACH_REG_BANK2, 0x6A, 0x2000, nTdmMode);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 1885, eI2s);
            return FALSE;
    }

    _gaI2sCfg[eI2s].eMode = eMode;

    return TRUE;
}

BOOL HalAudI2sSetMsMode(AudI2s_e eI2s, AudI2sMsMode_e eMsMode)
{
    U16 nMsMode;

    switch (eMsMode)
    {
        case AUD_I2S_MSMODE_MASTER:
            nMsMode = 0x4000;
            break;

        case AUD_I2S_MSMODE_SLAVE:
            nMsMode = 0;
            break;

        default:
            return FALSE;
    }

    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
            HalBachWriteReg(BACH_REG_BANK2, 0x60, 0x4000, nMsMode);
            break;

        case AUD_I2S_CODEC_TX:
            HalBachWriteReg(BACH_REG_BANK2, 0x6A, 0x4000, nMsMode);
            break;

        default:
            return FALSE;
    }

    _gaI2sCfg[eI2s].eMsMode = eMsMode;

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
            nSel = 0x0040;
            break;

        default:
            return FALSE;
    }

    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
            HalBachWriteReg(BACH_REG_BANK2, 0x60, 0x0040, nSel);
            break;

        case AUD_I2S_CODEC_TX:
            HalBachWriteReg(BACH_REG_BANK2, 0x6A, 0x0040, nSel);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 1954, eI2s);
            return FALSE;
    }

    _gaI2sCfg[eI2s].eFormat = eFmt;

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
            nSel = 0x0200;
            break;

        default:
            return FALSE;
    }

    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
            HalBachWriteReg(BACH_REG_BANK2, 0x60, 0x0200, nSel);
            break;

        case AUD_I2S_CODEC_TX:
            HalBachWriteReg(BACH_REG_BANK2, 0x6A, 0x0200, nSel);
            break;

        default:
            return FALSE;
    }

    _gaI2sCfg[eI2s].eWidth = eWidth;

    return TRUE;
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
                    HalBachWriteReg(BACH_REG_BANK2, 0x6A, 0x0100, ((nChannel == 8) ? 0x0100 : 0));
                    break;

                default:
                    CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 2017, eI2s);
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
    if (_gaPadMuxMode[AUD_PAD_MUX_I2S_RXTX] == 1 && eWireMode == AUD_I2S_WIRE_6)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s Only Support 4 WireMode - WireMode = %d, error !] \n", __FUNCTION__, eWireMode);
        return FALSE;
    }

    if (eI2s == AUD_I2S_CODEC_TX)
    {
        switch (eWireMode)
        {
            case AUD_I2S_WIRE_4:
                HalBachWriteReg(BACH_REG_BANK2, 0x6A, 0x1000, 0x1000);
                break;

            case AUD_I2S_WIRE_6:
                HalBachWriteReg(BACH_REG_BANK2, 0x6A, 0x1000, 0);
                break;

            default:
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 2050, eI2s);
                return FALSE;
        }

        _gaI2sCfg[eI2s].eWireMode = eWireMode;
    }
    else
    {
        _gaI2sCfg[eI2s].eWireMode = AUD_I2S_WIRE_NULL;
    }

    return TRUE;
}

BOOL HalAudI2sSetTdmSlotConfig(AudI2s_e eI2s, U16 nSlotMsk, AudTdmChnMap_e eMap)
{
    switch (eI2s)
    {
        case AUD_I2S_CODEC_RX:
            break;

        case AUD_I2S_CODEC_TX:
            HalBachWriteReg(BACH_REG_BANK2, 0x6C, 0x00FF, nSlotMsk);
            HalBachWriteReg(BACH_REG_BANK2, 0x6C, 0x6000, eMap << 13);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 2077, eI2s);
            return FALSE;
    }

    return TRUE;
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
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 2103, eI2s);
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
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - I2S ID = %d, error !] \n", __FUNCTION__, 2122, eI2s);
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
    U16 EN_TIME_GEN = 0x0015;

    if (bEnable)
    {
        switch (eI2s)
        {
            case AUD_I2S_CODEC_RX:
                HalBachWriteReg(BACH_REG_BANK2, 0x82, EN_TIME_GEN, 0x0011);
                HalBachWriteReg(BACH_REG_BANK2, 0x82, EN_TIME_GEN, 0x0015);
                HalBachWriteReg(BACH_REG_BANK2, 0x82, EN_TIME_GEN, 0x0011);
                break;

            case AUD_I2S_CODEC_TX:
                HalBachWriteReg(BACH_REG_BANK2, 0x88, EN_TIME_GEN, 0x0011);
                HalBachWriteReg(BACH_REG_BANK2, 0x88, EN_TIME_GEN, 0x0015);
                HalBachWriteReg(BACH_REG_BANK2, 0x88, EN_TIME_GEN, 0x0011);
                break;

            default:
                return FALSE;
        }
    }
    else
    {
        switch (eI2s)
        {
            case AUD_I2S_CODEC_RX:
                HalBachWriteReg(BACH_REG_BANK2, 0x82, EN_TIME_GEN, 0);
                break;

            case AUD_I2S_CODEC_TX:
                HalBachWriteReg(BACH_REG_BANK2, 0x88, EN_TIME_GEN, 0);
                break;

            default:
                return FALSE;
        }
    }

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
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC1, 0, 0);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC1, 0, 1);
                    break;

                case AUD_RATE_16K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0300, 0x0100);
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0C00, 0x0400);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC1, 0, 0);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC1, 0, 1);
                    break;

                case AUD_RATE_32K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0300, 0x0200);
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0C00, 0x0800);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC1, 0, 0);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC1, 0, 1);
                    break;

                case AUD_RATE_48K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0300, 0x0300);
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x0C00, 0x0C00);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC1, 3, 0);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC1, 3, 1);
                    break;

                default:
                    CamOsPrintf("[AUDIO HAL]Function - %s # %d - AUD_DMA_WRITER1 eRate = %d, error !] \n", __FUNCTION__, 2234, eRate);
                    return FALSE;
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
                    CamOsPrintf("[AUDIO HAL]Function - %s # %d - AUD_DMA_READER1 eRate = %d, error !] \n", __FUNCTION__, 2296, eRate);
                    return FALSE;
            }
            break;

        case AUD_DMA_WRITER2:
            switch (eRate)
            {
                case AUD_RATE_8K:
                    HalBachWriteReg(BACH_REG_BANK1, 0xCA, 0x0C00, 0);
                    HalBachWriteReg(BACH_REG_BANK1, 0xCA, 0x0300, 0);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC2, 0, 0);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC2, 0, 1);
                    break;

                case AUD_RATE_16K:
                    HalBachWriteReg(BACH_REG_BANK1, 0xCA, 0x0C00, 0x0400);
                    HalBachWriteReg(BACH_REG_BANK1, 0xCA, 0x0300, 0x0100);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC2, 0, 0);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC2, 0, 1);
                    break;

                case AUD_RATE_32K:
                    HalBachWriteReg(BACH_REG_BANK1, 0xCA, 0x0C00, 0x0800);
                    HalBachWriteReg(BACH_REG_BANK1, 0xCA, 0x0300, 0x0200);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC2, 0, 0);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC2, 0, 1);
                    break;

                case AUD_RATE_48K:
                    HalBachWriteReg(BACH_REG_BANK1, 0xCA, 0x0C00, 0x0C00);
                    HalBachWriteReg(BACH_REG_BANK1, 0xCA, 0x0300, 0x0300);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC2, 3, 0);
                    HalAudDpgaSetGainOffset(AUD_DPGA_DEC2, 3, 1);
                    break;

                default:
                    CamOsPrintf("[AUDIO HAL]Function - %s # %d - AUD_DMA_WRITER2 eRate = %d, error !] \n", __FUNCTION__, 2325, eRate);
                    return FALSE;
            }
            break;

        case AUD_DMA_READER2:
            switch (eRate)
            {
                case AUD_RATE_8K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x000F, 0);
                    break;

                case AUD_RATE_11K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x000F, 0x0001);
                    break;

                case AUD_RATE_12K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x000F, 0x0002);
                    break;

                case AUD_RATE_16K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x000F, 0x0003);
                    break;

                case AUD_RATE_22K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x000F, 0x0004);
                    break;

                case AUD_RATE_24K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x000F, 0x0005);
                    break;

                case AUD_RATE_32K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x000F, 0x0006);
                    break;

                case AUD_RATE_44K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x000F, 0x0007);
                    break;

                case AUD_RATE_48K:
                    HalBachWriteReg(BACH_REG_BANK1, 0x02, 0x000F, 0x0008);
                    break;

                default:
                    CamOsPrintf("[AUDIO HAL]Function - %s # %d - AUD_DMA_READER2 eRate = %d, error !] \n", __FUNCTION__, 2391, eRate);
                    return FALSE;
            }
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 2397, eDmaChannel);
            return FALSE;
    }

    return TRUE;
}

BOOL HalAudDmaGetRate(AudDmaChn_e eDmaChannel, AudRate_e *eRate, U32 *nRate)
{
    CamOsPrintf("[AUDIO HAL]Function - %s # %d - have NOT support yet, warning !] \n", __FUNCTION__, 2406);
    return TRUE;
}

BOOL HalAudDmaReset(AudDmaChn_e eDmaChannel)
{
    _mSleep(2);
    _HalAudDmaReInit(eDmaChannel);
    return TRUE;
}

void HalAudDmaRdSwap(BOOL bEnable)
{
    if (bEnable)
    {
        HalBachWriteReg(BACH_REG_BANK1, 0x0E, 0xC000, 0x8000);
        HalBachWriteReg(BACH_REG_BANK1, 0x0E, 0x3000, 0x2000);
    }
    else
    {
        HalBachWriteReg(BACH_REG_BANK1, 0x0E, 0xC000, 0x4000);
        HalBachWriteReg(BACH_REG_BANK1, 0x0E, 0x3000, 0x1000);
    }
}

BOOL HalAudDmaEnable(AudDmaChn_e eDmaChannel, BOOL bEnable)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x8000, (bEnable ? 0x8000 : 0));
            break;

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
                _uDelay(10);
                HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0002, 0);
            }
            break;

        case AUD_DMA_WRITER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xB2, 0x8000, (bEnable ? 0x8000 : 0));
            break;

        case AUD_DMA_READER2:
            if (bEnable)
            {
                HalBachWriteReg(BACH_REG_BANK1, 0xA0, 0x0002, 0x0002);
                _uDelay(10);
                HalBachWriteReg(BACH_REG_BANK1, 0xA2, 0x8000, 0x8000);
            }
            else
            {
                HalBachWriteReg(BACH_REG_BANK1, 0xA2, 0x8000, 0);
                _uDelay(10);
                HalBachWriteReg(BACH_REG_BANK1, 0xA0, 0x0002, 0);
            }
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 2462, eDmaChannel);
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
    BOOL ret;

    if (eDmaChannel == AUD_DMA_WRITER1 || eDmaChannel == AUD_DMA_WRITER2)
    {
        ret = _HalAudDmaWrIntEnable(eDmaChannel, bDatatrigger, bDataboundary);
    }
    else
    {
        ret = _HalAudDmaRdIntEnable(eDmaChannel, bDatatrigger, bDataboundary);
    }

    return ret;
}

BOOL HalAudDmaGetInt(AudDmaChn_e eDmaChannel, BOOL *bDatatrigger, BOOL *bDataboundary)
{
    BOOL ret;

    if (eDmaChannel == AUD_DMA_WRITER1 || eDmaChannel == AUD_DMA_WRITER2)
    {
        ret = _HalAudDmaGetWrInt(eDmaChannel, bDatatrigger, bDataboundary);
    }
    else
    {
        ret = _HalAudDmaGetRdInt(eDmaChannel, bDatatrigger, bDataboundary);
    }

    return ret;
}

BOOL HalAudDmaClearInt(AudDmaChn_e eDmaChannel)
{
    int nRetry = 1;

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

        case AUD_DMA_WRITER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xA0, 0x0200, 0x0200);
            HalBachWriteReg(BACH_REG_BANK1, 0xA0, 0x0200, 0);
            break;

        case AUD_DMA_READER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xA0, 0x0100, 0x0100);
            HalBachWriteReg(BACH_REG_BANK1, 0xA0, 0x0100, 0);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 2536, eDmaChannel);
            break;
    }

    while ((HalBachReadReg(BACH_REG_BANK1, 0x80) & 0x0100) || (HalBachReadReg(BACH_REG_BANK1, 0xA0) & 0x0100))
    {
        HalBachWriteReg(BACH_REG_BANK1, 0x80, 0x0100, 0);
        HalBachWriteReg(BACH_REG_BANK1, 0xA0, 0x0100, 0);
        CamOsPrintf("[AUDIO HAL]DmaChannel = %d, clear interrupt nRetry %d \n", eDmaChannel, nRetry);
        CamOsUsDelay(2);
        if (++nRetry > 30)
        {
            CamOsPrintf("[AUDIO HAL]DmaChannel = %d, clear interrupt fail ! \n", eDmaChannel);
            return FALSE;
        }
    }

    return TRUE;
}

U32 HalAudDmaGetLevelCnt(AudDmaChn_e eDmaChannel)
{
    U32 nRawMiuUnitLevelCnt;

    nRawMiuUnitLevelCnt = _HalAudDmaGetRawMiuUnitLevelCnt(eDmaChannel);

    if (eDmaChannel == AUD_DMA_WRITER1 || eDmaChannel == AUD_DMA_WRITER2)
    {
        nRawMiuUnitLevelCnt = (nRawMiuUnitLevelCnt > 4) ? (nRawMiuUnitLevelCnt - 4) : 0;
    }
    else if (nRawMiuUnitLevelCnt <= 4)
    {
        nRawMiuUnitLevelCnt = 0;
    }

    return nRawMiuUnitLevelCnt * MIU_WORD_BYTE_SIZE;
}

U32 HalAudDmaGetRawLevelCnt(AudDmaChn_e eDmaChannel)
{
    U32 nRawMiuUnitLevelCnt;

    nRawMiuUnitLevelCnt = _HalAudDmaGetRawMiuUnitLevelCnt(eDmaChannel);

    return nRawMiuUnitLevelCnt * MIU_WORD_BYTE_SIZE;
}

U32 HalAudDmaTrigLevelCnt(AudDmaChn_e eDmaChannel, U32 nDataSize)
{
    U16 nConfigValue;

    nConfigValue = (U16)(nDataSize / MIU_WORD_BYTE_SIZE);
    nDataSize = nConfigValue * MIU_WORD_BYTE_SIZE;

    if (nConfigValue)
    {
        switch (eDmaChannel)
        {
            case AUD_DMA_WRITER1:
                HalBachWriteReg(BACH_REG_BANK1, 0x98, 0xFFFF, nConfigValue);
                nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x92);
                if (nConfigValue & 0x2000)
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
                nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0x82);
                if (nConfigValue & 0x2000)
                {
                    HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x2000, 0);
                }
                else
                {
                    HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x2000, 0x2000);
                }
                break;

            case AUD_DMA_WRITER2:
                HalBachWriteReg(BACH_REG_BANK1, 0xB8, 0xFFFF, nConfigValue);
                nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0xB2);
                if (nConfigValue & 0x2000)
                {
                    HalBachWriteReg(BACH_REG_BANK1, 0xB2, 0x2000, 0);
                }
                else
                {
                    HalBachWriteReg(BACH_REG_BANK1, 0xB2, 0x2000, 0x2000);
                }
                break;

            case AUD_DMA_READER2:
                HalBachWriteReg(BACH_REG_BANK1, 0xA8, 0xFFFF, nConfigValue);
                nConfigValue = HalBachReadReg(BACH_REG_BANK1, 0xA2);
                if (nConfigValue & 0x2000)
                {
                    HalBachWriteReg(BACH_REG_BANK1, 0xA2, 0x2000, 0);
                }
                else
                {
                    HalBachWriteReg(BACH_REG_BANK1, 0xA2, 0x2000, 0x2000);
                }
                break;

            default:
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 2632, eDmaChannel);
                return 0;
        }

        return nDataSize;
    }

    return 0;
}

BOOL HalAudDmaSetPhyAddr(AudDmaChn_e eDmaChannel, U32 nBufAddrOffset, U32 nBufSize)
{
    U16 nMiuAddrLo, nMiuAddrHi, nMiuSize;

    if (nBufSize >= 0x100000)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, BufSize overflow ! error !] \n", __FUNCTION__, 2648, nBufSize);
        return FALSE;
    }

    if (nBufSize % MIU_WORD_BYTE_SIZE)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - Buf size must be multiple of MIU_WORD_BYTE_SIZE, nBufSize = %u, error !] \n", __FUNCTION__, 2654, nBufSize);
        return FALSE;
    }

    if (nBufAddrOffset % MIU_WORD_BYTE_SIZE)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - Buf addr must be multiple of MIU_WORD_BYTE_SIZE, nBufAddrOffset = %u, error !] \n", __FUNCTION__, 2660, nBufAddrOffset);
        return FALSE;
    }

    _HalAudDmaSetMiuSel(eDmaChannel, nBufAddrOffset);

    nMiuAddrLo = (U16)((nBufAddrOffset / MIU_WORD_BYTE_SIZE) & 0x0FFF);
    nMiuAddrHi = (U16)(((nBufAddrOffset / MIU_WORD_BYTE_SIZE) >> 12) & 0x7FFF);
    nMiuSize = (U16)(nBufSize / MIU_WORD_BYTE_SIZE);

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x92, 0x0FFF, nMiuAddrLo);
            HalBachWriteReg(BACH_REG_BANK1, 0x94, 0x7FFF, nMiuAddrHi);
            HalBachWriteReg(BACH_REG_BANK1, 0x96, 0xFFFF, nMiuSize);
            break;

        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0x82, 0x0FFF, nMiuAddrLo);
            HalBachWriteReg(BACH_REG_BANK1, 0x84, 0x7FFF, nMiuAddrHi);
            HalBachWriteReg(BACH_REG_BANK1, 0x86, 0xFFFF, nMiuSize);
            break;

        case AUD_DMA_WRITER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xB2, 0x0FFF, nMiuAddrLo);
            HalBachWriteReg(BACH_REG_BANK1, 0xB4, 0x7FFF, nMiuAddrHi);
            HalBachWriteReg(BACH_REG_BANK1, 0xB6, 0xFFFF, nMiuSize);
            break;

        case AUD_DMA_READER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xA2, 0x0FFF, nMiuAddrLo);
            HalBachWriteReg(BACH_REG_BANK1, 0xA4, 0x7FFF, nMiuAddrHi);
            HalBachWriteReg(BACH_REG_BANK1, 0xA6, 0xFFFF, nMiuSize);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 2709, eDmaChannel);
            break;
    }

    return TRUE;
}

BOOL HalAudDmaWrSetThreshold(AudDmaChn_e eDmaChannel, U32 nOverrunTh)
{
    U16 nMiuOverrunTh;

    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            nMiuOverrunTh = (U16)(nOverrunTh / MIU_WORD_BYTE_SIZE);
            HalBachWriteReg(BACH_REG_BANK1, 0x9A, 0xFFFF, nMiuOverrunTh);
            break;

        case AUD_DMA_WRITER2:
            nMiuOverrunTh = (U16)(nOverrunTh / MIU_WORD_BYTE_SIZE);
            HalBachWriteReg(BACH_REG_BANK1, 0xBA, 0xFFFF, nMiuOverrunTh);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 2733, eDmaChannel);
            break;
    }

    return TRUE;
}

BOOL HalAudDmaRdSetThreshold(AudDmaChn_e eDmaChannel, U32 nUnderrunTh)
{
    U16 nMiuUnderrunTh;

    switch (eDmaChannel)
    {
        case AUD_DMA_READER1:
            nMiuUnderrunTh = (U16)(nUnderrunTh / MIU_WORD_BYTE_SIZE);
            HalBachWriteReg(BACH_REG_BANK1, 0x8C, 0xFFFF, nMiuUnderrunTh);
            break;

        case AUD_DMA_READER2:
            nMiuUnderrunTh = (U16)(nUnderrunTh / MIU_WORD_BYTE_SIZE);
            HalBachWriteReg(BACH_REG_BANK1, 0xAC, 0xFFFF, nMiuUnderrunTh);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 2757, eDmaChannel);
            break;
    }

    return TRUE;
}

BOOL HalAudDmaGetFlags(AudDmaChn_e eDmaChannel, BOOL *pbDatatrigger, BOOL *pbDataboundary, BOOL *pbLocalData)
{
    BOOL ret;

    if (eDmaChannel == AUD_DMA_WRITER1 || eDmaChannel == AUD_DMA_WRITER2)
    {
        ret = _HalAudDmaWrGetFlags(eDmaChannel, pbDatatrigger, pbDataboundary, pbLocalData);
    }
    else
    {
        ret = _HalAudDmaRdGetFlags(eDmaChannel, pbDatatrigger, pbDataboundary, pbLocalData);
    }

    return ret;
}

BOOL HalAudDmaWrConfigMch(AudMchSet_e eMchSet, U16 nChNum, AudMchClkRef_e eMchClkRef, const int *mch_sel)
{
    U16 nChNumSetting = 0, nClkRefSetting = 0, nChSel01 = 0, nChSel23 = 0, nChSel45 = 0, nChSel67 = 0;
    BOOL bRet = TRUE;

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
            CamOsPrintf("[AUDIO HAL] Set Mch Channel Num - ERROR! [%s ## %d] nCh = %d\n", __FUNCTION__, 2800, nChNum);
            return FALSE;
    }

    switch (eMchClkRef)
    {
        case AUD_MCH_CLK_REF_DMIC:
            nClkRefSetting = 0;
            break;

        case AUD_MCH_CLK_REF_ADC:
            nClkRefSetting = 1;
            break;

        case AUD_MCH_CLK_REF_I2S_TDM_RX:
            nClkRefSetting = 2;
            break;

        case AUD_MCH_CLK_REF_SRC:
            nClkRefSetting = 3;
            break;

        default:
            CamOsPrintf("[AUDIO HAL] Set Mch Clock Ref - ERROR! [%s ## %d] eMchClkRef = %d\n", __FUNCTION__, 2820, eMchClkRef);
            return FALSE;
    }

    bRet &= _HalAudDmaGetMchSelConfigValue(mch_sel[0], &nChSel01);
    bRet &= _HalAudDmaGetMchSelConfigValue(mch_sel[1], &nChSel23);
    bRet &= _HalAudDmaGetMchSelConfigValue(mch_sel[2], &nChSel45);
    bRet &= _HalAudDmaGetMchSelConfigValue(mch_sel[3], &nChSel67);

    if (bRet == FALSE)
    {
        return FALSE;
    }

    switch (eMchSet)
    {
        case AUD_MCH_SET_W1:
            HalBachWriteReg(BACH_REG_BANK2, 0x9C, 0x00F0, nChSel67 << 4);
            HalBachWriteReg(BACH_REG_BANK2, 0x9C, 0x000F, nChSel45);
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0xF000, nChSel23 << 12);
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x0F00, nChSel01 << 8);
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x00C0, nClkRefSetting << 6);
            HalBachWriteReg(BACH_REG_BANK2, 0x96, 0x000C, nChNumSetting << 2);
            break;

        case AUD_MCH_SET_W2:
            HalBachWriteReg(BACH_REG_BANK2, 0x9C, 0xF000, nChSel67 << 12);
            HalBachWriteReg(BACH_REG_BANK2, 0x9C, 0x0F00, nChSel45 << 8);
            HalBachWriteReg(BACH_REG_BANK2, 0x98, 0xF000, nChSel23 << 12);
            HalBachWriteReg(BACH_REG_BANK2, 0x98, 0x0F00, nChSel01 << 8);
            HalBachWriteReg(BACH_REG_BANK2, 0x98, 0x00C0, nClkRefSetting << 6);
            HalBachWriteReg(BACH_REG_BANK2, 0x98, 0x000C, nChNumSetting << 2);
            break;

        default:
            return FALSE;
    }

    return bRet;
}

BOOL HalAudDmaMonoEnable(AudDmaChn_e eDmaChannel, BOOL bEnable)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0xEE, 0x4000, (bEnable ? 0x4000 : 0));
            break;

        case AUD_DMA_WRITER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xEE, 0x0400, (bEnable ? 0x0400 : 0));
            break;

        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0xEE, 0xA000, (bEnable ? 0xA000 : 0));
            break;

        case AUD_DMA_READER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xEE, 0x0A00, (bEnable ? 0x0A00 : 0));
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 2889, eDmaChannel);
            break;
    }

    return TRUE;
}

inline void HalAudDpgaCtrl(AudDpga_e eDpga, BOOL bEnable, BOOL bMute, BOOL bFade)
{
    U8 nAddr;
    U16 nConfigValue;
    BachRegBank_e nBank;

    switch (eDpga)
    {
        case AUD_DPGA_MMC1:
            nAddr = 0x40;
            nBank = BACH_REG_BANK1;
            break;

        case AUD_DPGA_MMC2:
            nAddr = 0x44;
            nBank = BACH_REG_BANK1;
            break;

        case AUD_DPGA_ADC:
            nAddr = 0x48;
            nBank = BACH_REG_BANK1;
            break;

        case AUD_DPGA_AEC1:
            nAddr = 0x50;
            nBank = BACH_REG_BANK1;
            break;

        case AUD_DPGA_DEC1:
            nAddr = 0x60;
            nBank = BACH_REG_BANK1;
            break;

        case AUD_DPGA_DEC2:
            nAddr = 0x64;
            nBank = BACH_REG_BANK1;
            break;

        case AUD_DPGA_TDM:
            nAddr = 0x70;
            nBank = BACH_REG_BANK2;
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDpga = %d, error !] \n", __FUNCTION__, 2940, eDpga);
            return;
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
}

BOOL HalAudDpgaSetGain(AudDpga_e eDpga, S8 gain, S8 ch)
{
    U8 nAddr;
    U8 nGainIdx;
    U16 nRegMsk, nValue;
    BachRegBank_e nBank;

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
            nBank = BACH_REG_BANK1;
            nAddr = 0x42;
            nRegMsk = 0xFFFF;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xFF00) | nGainIdx;
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x00FF) | (nGainIdx << 8);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_MMC2:
            nBank = BACH_REG_BANK1;
            nAddr = 0x46;
            nRegMsk = 0xFFFF;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xFF00) | nGainIdx;
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x00FF) | (nGainIdx << 8);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_ADC:
            nBank = BACH_REG_BANK1;
            nAddr = 0x4A;
            nRegMsk = 0x00FF;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xFF00) | nGainIdx;
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_AEC1:
            nBank = BACH_REG_BANK1;
            nAddr = 0x52;
            nRegMsk = 0x00FF;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 1)
            {
                nValue = (nValue & 0xFF00) | nGainIdx;
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_DEC1:
            nBank = BACH_REG_BANK1;
            nAddr = 0x62;
            nRegMsk = 0xFFFF;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xFF00) | nGainIdx;
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x00FF) | (nGainIdx << 8);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_DEC2:
            nBank = BACH_REG_BANK1;
            nAddr = 0x66;
            nRegMsk = 0xFFFF;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xFF00) | nGainIdx;
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x00FF) | (nGainIdx << 8);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_TDM:
            nBank = BACH_REG_BANK2;
            nAddr = 0x72;
            nRegMsk = 0xFFFF;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xFF00) | nGainIdx;
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x00FF) | (nGainIdx << 8);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDpga = %d, error !] \n", __FUNCTION__, 3137, eDpga);
            return FALSE;
    }

    HalBachWriteReg(nBank, nAddr, nRegMsk, nValue);

    return TRUE;
}

BOOL HalAudDpgaSetGainOffset(AudDpga_e eDpga, S8 gainRegValue, S8 ch)
{
    U8 nAddr;
    U8 nGainIdx;
    U16 nRegMsk, nValue;
    S8 nGain;
    BachRegBank_e nBank;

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

    nGain = gainRegValue;

    if (nGain > 15)
    {
        nGain = 15;
    }
    else if (nGain < -16)
    {
        nGain = -16;
    }

    nGainIdx = (U8)nGain;

    switch (eDpga)
    {
        case AUD_DPGA_MMC1:
            nBank = BACH_REG_BANK1;
            nAddr = 0x40;
            nRegMsk = 0xFFC0;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x07C0) | (nGainIdx << 11);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_MMC2:
            nBank = BACH_REG_BANK1;
            nAddr = 0x44;
            nRegMsk = 0xFFC0;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x07C0) | (nGainIdx << 11);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_ADC:
            nBank = BACH_REG_BANK1;
            nAddr = 0x48;
            nRegMsk = 0x07C0;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_AEC1:
            nBank = BACH_REG_BANK1;
            nAddr = 0x50;
            nRegMsk = 0x07C0;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 1)
            {
                nValue = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_DEC1:
            nBank = BACH_REG_BANK1;
            nAddr = 0x60;
            nRegMsk = 0xFFC0;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x07C0) | (nGainIdx << 11);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_DEC2:
            nBank = BACH_REG_BANK1;
            nAddr = 0x64;
            nRegMsk = 0xFFC0;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x07C0) | (nGainIdx << 11);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        case AUD_DPGA_TDM:
            nBank = BACH_REG_BANK2;
            nAddr = 0x70;
            nRegMsk = 0xFFC0;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nValue = (nValue & 0x07C0) | (nGainIdx << 11);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]ERROR, Function:%s, ch=%d\n", __FUNCTION__, ch);
            }
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDpga = %d, error !] \n", __FUNCTION__, 3341, eDpga);
            return FALSE;
    }

    HalBachWriteReg(nBank, nAddr, nRegMsk, nValue);

    return TRUE;
}

BOOL HalAudDpgaSetGainFading(AudDpga_e eDpga, U8 nFading, S8 ch)
{
    U8 nAddr = 0;
    U16 nRegMsk = 0x003A, nValue = 0;
    U8 nFadingEn, nFadingValue;
    BachRegBank_e nBank;

    if (nFading > 7)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - nFading = %d, error !] \n", __FUNCTION__, 3360, eDpga);
        return FALSE;
    }

    if (nFading == 0)
    {
        nFadingEn = 0;
        nFadingValue = 0;
    }
    else
    {
        nFadingEn = 1;
        nFadingValue = nFading - 1;
    }

    switch (eDpga)
    {
        case AUD_DPGA_MMC1:
            nBank = BACH_REG_BANK1;
            nAddr = 0x40;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0 || ch == 1)
            {
                nValue = (nValue & ~nRegMsk) | (nFadingEn << 1) | (nFadingValue << 3);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - channel=%d\n", __FUNCTION__, 3389, ch);
            }
            break;

        case AUD_DPGA_MMC2:
            nBank = BACH_REG_BANK1;
            nAddr = 0x44;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0 || ch == 1)
            {
                nValue = (nValue & ~nRegMsk) | (nFadingEn << 1) | (nFadingValue << 3);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - channel=%d\n", __FUNCTION__, 3407, ch);
            }
            break;

        case AUD_DPGA_TDM:
            nBank = BACH_REG_BANK2;
            nAddr = 0x70;
            nValue = HalBachReadReg(nBank, nAddr);
            if (ch == 0 || ch == 1)
            {
                nValue = (nValue & ~nRegMsk) | (nFadingEn << 1) | (nFadingValue << 3);
            }
            else
            {
                CamOsPrintf("[AUDIO HAL]Function - %s # %d - channel=%d\n", __FUNCTION__, 3425, ch);
            }
            break;

        case AUD_DPGA_ADC:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - Not Support AI Device Fading\n", __FUNCTION__, 3431);
            return FALSE;

        case AUD_DPGA_AEC1:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - Not Support AI Device Fading\n", __FUNCTION__, 3434);
            return FALSE;

        case AUD_DPGA_DEC1:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - Not Support AI Device Fading\n", __FUNCTION__, 3437);
            return FALSE;

        case AUD_DPGA_DEC2:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - Not Support AI Device Fading\n", __FUNCTION__, 3440);
            return FALSE;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDpga = %d, error !] \n", __FUNCTION__, 3444, eDpga);
            return FALSE;
    }

    HalBachWriteReg(nBank, nAddr, nRegMsk, nValue);

    return TRUE;
}

BOOL HalAudDigMicEnable(BOOL bEn)
{
    HalBachWriteReg(BACH_REG_BANK3, 0x04, 0x0002, 0);

    return TRUE;
}

BOOL HalAudDigMicSetChannel(U16 nCh)
{
    U16 nConfigValue;

    switch (nCh)
    {
        case 1:
            nConfigValue = 0;
            break;

        case 2:
            nConfigValue = 1;
            break;

        case 4:
        case 8:
            nConfigValue = 2;
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - nCh = %d, error !] \n", __FUNCTION__, 3483, nCh);
            return FALSE;
    }

    HalBachWriteReg(BACH_REG_BANK3, 0x02, 0x0030, nConfigValue << 4);

    return TRUE;
}

BOOL HalAudDigMicBckMode(U8 uMode8K, U8 uMode16K, U8 uMode32K, U8 uMode48K)
{
    _gnDmicBckMode8K = uMode8K;
    _gnDmicBckMode16K = uMode16K;
    _gnDmicBckMode32K = uMode32K;
    _gnDmicBckMode48K = uMode48K;

    return TRUE;
}

BOOL HalAudDigMicSetRate(AudRate_e eRate)
{
    int i;

    if (_gnDmicBckMode8K < 1 || _gnDmicBckMode8K > 7)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s - Bck mode 8K = %d, Out of range 1~7 !] \n", __FUNCTION__, _gnDmicBckMode8K);
        return FALSE;
    }

    if (_gnDmicBckMode16K < 8 || _gnDmicBckMode16K > 14)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s - Bck mode 16K = %d, Out of range 8~14 !] \n", __FUNCTION__, _gnDmicBckMode16K);
        return FALSE;
    }

    if (_gnDmicBckMode32K != 15)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s - Bck mode 32K = %d, Out of range 15~15 !] \n", __FUNCTION__, _gnDmicBckMode32K);
        return FALSE;
    }

    if (_gnDmicBckMode48K != 16)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s - Bck mode 48K = %d, Out of range 16~16 !] \n", __FUNCTION__, _gnDmicBckMode48K);
        return FALSE;
    }

    _geDmicSmpRat = eRate;

    for (i = 0; i < 4; i++)
    {
        HalAudDigMicSetGain(_gnDmicGain[i], i);
    }

    switch (eRate)
    {
        case AUD_RATE_8K:
            HalBachWriteReg(BACH_REG_BANK3, 0x08, 0x001F, _gnDmicBckMode8K);
            HalBachWriteReg(BACH_REG_BANK3, 0x42, 0x0001, 0x0001);
            HalBachWriteReg(BACH_REG_BANK3, 0x44, 0x0001, 0x0001);
            break;

        case AUD_RATE_16K:
            HalBachWriteReg(BACH_REG_BANK3, 0x08, 0x001F, _gnDmicBckMode16K);
            HalBachWriteReg(BACH_REG_BANK3, 0x42, 0x0001, 0x0001);
            HalBachWriteReg(BACH_REG_BANK3, 0x44, 0x0001, 0x0001);
            break;

        case AUD_RATE_32K:
            HalBachWriteReg(BACH_REG_BANK3, 0x08, 0x001F, _gnDmicBckMode32K);
            HalBachWriteReg(BACH_REG_BANK3, 0x42, 0x0001, 0);
            HalBachWriteReg(BACH_REG_BANK3, 0x44, 0x0001, 0);
            break;

        case AUD_RATE_48K:
            HalBachWriteReg(BACH_REG_BANK3, 0x08, 0x001F, _gnDmicBckMode48K);
            HalBachWriteReg(BACH_REG_BANK3, 0x42, 0x0001, 0);
            HalBachWriteReg(BACH_REG_BANK3, 0x44, 0x0001, 0);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - DigMic eRate = %d, error !] \n", __FUNCTION__, 3564, eRate);
            return FALSE;
    }

    return TRUE;
}

inline BOOL HalAudDigMicSetGain(S8 s8Gain, S8 ch)
{
    U16 nGain, nAddr, nRegMsk, nPos;

    if (s8Gain > 4)
    {
        CamOsPrintf("[AUDIO HAL]Function - %s # %d - s8Gain = %d, error !] \n", __FUNCTION__, 3577, s8Gain);
        return FALSE;
    }

    if (ch >= 0 && ch < 4)
    {
        _gnDmicGain[ch] = s8Gain;
    }

    if (_geDmicSmpRat == AUD_RATE_48K || _geDmicSmpRat == AUD_RATE_32K)
    {
        s8Gain = s8Gain + 1;
    }

    nGain = s8Gain;

    switch (ch)
    {
        case 0:
            nAddr = 0x42;
            nRegMsk = 0x0700;
            nPos = 8;
            break;

        case 1:
            nAddr = 0x42;
            nRegMsk = 0x7000;
            nPos = 12;
            break;

        case 2:
            nAddr = 0x44;
            nRegMsk = 0x0700;
            nPos = 8;
            break;

        case 3:
            nAddr = 0x44;
            nRegMsk = 0x7000;
            nPos = 12;
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - ch = %d, error !] \n", __FUNCTION__, 3620, ch);
            return FALSE;
    }

    HalBachWriteReg(BACH_REG_BANK3, nAddr, nRegMsk, nGain << nPos);

    return TRUE;
}

BOOL HalAudCfgI2sIfPrivateCb(void *pPriData)
{
    AudI2s_e eI2s;
    AudI2sClkRef_e eI2sClkRef;
    const int (*i2s_clk_ref_list)[2] = pPriData;

    eI2s = i2s_clk_ref_list[0][0];
    eI2sClkRef = i2s_clk_ref_list[0][1];

    return _HalAudI2sSetClkRef(eI2s, eI2sClkRef);
}

BOOL HalAudDmaSineGen(AudDmaChn_e eDmaChannel, BOOL bEnable, U8 freq, U8 gain)
{
    switch (eDmaChannel)
    {
        case AUD_DMA_WRITER1:
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x8000, (bEnable ? 0x8000 : 0));
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x6000, 0x6000);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x1000, 0x1000);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x00F0, gain << 4);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x000F, freq);
            break;

        case AUD_DMA_WRITER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xEC, 0x8000, (bEnable ? 0x8000 : 0));
            HalBachWriteReg(BACH_REG_BANK1, 0xEC, 0x6000, 0x6000);
            HalBachWriteReg(BACH_REG_BANK1, 0xEC, 0x1000, 0x1000);
            HalBachWriteReg(BACH_REG_BANK1, 0xEC, 0x00F0, gain << 4);
            HalBachWriteReg(BACH_REG_BANK1, 0xEC, 0x000F, freq);
            break;

        case AUD_DMA_READER1:
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x8000, (bEnable ? 0x8000 : 0));
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x6000, 0x6000);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x1000, 0);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x00F0, gain << 4);
            HalBachWriteReg(BACH_REG_BANK1, 0xEA, 0x000F, freq);
            break;

        case AUD_DMA_READER2:
            HalBachWriteReg(BACH_REG_BANK1, 0xEC, 0x8000, (bEnable ? 0x8000 : 0));
            HalBachWriteReg(BACH_REG_BANK1, 0xEC, 0x6000, 0x6000);
            HalBachWriteReg(BACH_REG_BANK1, 0xEC, 0x1000, 0);
            HalBachWriteReg(BACH_REG_BANK1, 0xEC, 0x00F0, gain << 4);
            HalBachWriteReg(BACH_REG_BANK1, 0xEC, 0x000F, freq);
            break;

        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - eDmaChannel = %d, error !] \n", __FUNCTION__, 3680, eDmaChannel);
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

BOOL HalAudPriSetPadMuxI2sTdmTx(S32 nPadMuxMode)
{
    _gaPadMuxMode[AUD_PAD_MUX_I2S_TX] = nPadMuxMode;
    return TRUE;
}

BOOL HalAudPriSetPadMuxI2sTdmRx(S32 nPadMuxMode)
{
    _gaPadMuxMode[AUD_PAD_MUX_I2S_RX] = nPadMuxMode;
    return TRUE;
}

BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode)
{
    _gaPadMuxMode[AUD_PAD_MUX_DMIC] = nPadMuxMode;
    return TRUE;
}

BOOL HalAudPriSetPadMuxMck(S32 nPadMuxMode)
{
    _gaPadMuxMode[AUD_PAD_MUX_I2S_MCK] = nPadMuxMode;
    return TRUE;
}

BOOL HalAudPriSetPadMuxI2sMode(S32 nPadMuxMode)
{
    _gaPadMuxMode[AUD_PAD_MUX_I2S_RXTX] = nPadMuxMode;
    return TRUE;
}
