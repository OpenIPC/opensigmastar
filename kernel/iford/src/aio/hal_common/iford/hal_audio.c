#include "MsTypes.h"
#include "cam_os_wrapper.h"
#include "drv_miu.h"
#include "../mhal_audio_common.h"
#include "../mhal_audio_datatype.h"
#include "../hal_audio_common.h"
#include "../hal_audio_api.h"
#include "../hal_audio_os_api.h"
#include "hal_audio_reg.h"
#include "hal_audio_sys.h"
#include "hal_audio_types.h"
#include "aio_init.h"

#define AUDIO_HAL_ERR(line, fmt, ...) \
    CamOsPrintf("[AUDIO HAL]Func:%s, Line:%d " fmt, __FUNCTION__, line, ##__VA_ARGS__)

#define DPGA_GAIN_MUTE (-511)
#define DMIC_CH_NUM    8

static MI_U8        DtsDmicHpfLevel       = 3;
static MI_U8        DtsAdc1HpfLevel       = 6;
static MI_U16       g_nI2sTxTdmActiveSlot = 0x0003;
static AudRate_e    g_eDmicSmpRat         = E_AUD_RATE_NULL;
static MI_U8        DtsDmicBckMode8K      = 3;
static MI_U8        DtsDmicBckMode16K     = 6;
static MI_U8        DtsDmicBckMode32K     = 9;
static MI_U8        DtsDmicBckMode48K     = 11;
static MI_U8        DtsAdcOutSel[2]       = {0, 1};

static AudI2sCfg_t  g_aI2sCfg[E_CHIP_AIO_I2S_TOTAL];
static MI_U8        DtsDmicHpf1Enable;
DmaPar_t            g_AudDmaParam[E_CHIP_AIO_DMA_TOTAL];
static MI_U8        DtsKeepAdcPowrOn;
static MI_U8        KeepAdcPowrOn;
static MI_U8        DtsKeepDacPowrOn;
static MI_U8        KeepDacPowrOn;
static MI_U16       g_nClk384mIsEn;
static MI_U16       g_nClk432mIsEn;
static MI_BOOL      g_bAtopStatus[E_CHIP_AIO_ATOP_TOTAL];
static MI_BOOL      g_bDmaStatus[E_CHIP_AIO_DMA_TOTAL];
static MI_U8        DtsAdcChInmux;
static MI_U8        DtsAdc1Hpf1Enable;
static long int     g_nI2sTdmWsPgm[E_AUDIO_TDM_TOTAL];
static long int     g_nI2sTdmWsWidth[E_AUDIO_TDM_TOTAL];
static long int     g_nI2sTdmWsInv[E_AUDIO_TDM_TOTAL];
static long int     g_nI2sTdmBckInv[E_AUDIO_TDM_TOTAL];
static int          g_nDmaCache[E_CHIP_AIO_DMA_TOTAL];
static long int     g_nI2sTdmShortFF[E_AUDIO_TDM_TOTAL];
static long int     g_nI2sTdmFreMonitor[E_AUDIO_TDM_TOTAL];
static volatile SrcMixTab_t g_MixerTab[7];
static long int     g_nI2sTdmChSwap[E_AUDIO_TDM_TOTAL];
static MI_BOOL      g_bI2MckActive[E_CHIP_AIO_I2S_TOTAL];
static MI_S8        g_nDmicGain[DMIC_CH_NUM];
static MI_U8        DtsDmicBckModeExt;
static MI_S16       g_nDpgaGain[E_CHIP_DPGA_TOTAL][2];
static volatile SrcStaTab_t g_SrvStaTab[2];
static volatile SrcMuxTab_t g_MuxTab[5];

static void _UDelay(MI_U32 u32MicroSeconds)
{
    CamOsUsDelay(u32MicroSeconds);
}

static void _MSleep(MI_U32 u32MilliSeconds)
{
    CamOsMsSleep(u32MilliSeconds);
}

static int _HalAudDirectStereoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode);
static int _HalAudDirectMonoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode);
static int _HalAudMonoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode);
static int _HalAudStereoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode);
static MI_BOOL _HalAudSetHpf(AudHpfDev_e eHfpDev, MI_BOOL bEnable, MI_U8 level);
static MI_S32 _HalUPllInit(void);
static void _HalAudAuReset(void);
static MI_S32 _HalAudSysInit(void);
static int _HalAudAtopInit(void);
static int _HalAudDmaFirstInit(void);
static int _HalAudDmaWrMchInit(void);
static int _HalAudDmicRegInit(void);
static int _HalAudDpgaInit(void);
static int _HalAudIntEnable(MI_BOOL bEnable);
static int _HalAudAtopAdc(CHIP_AI_ADC_e eAdc, MI_BOOL bEnable);
static int _HalAudAtopDac(CHIP_AO_DAC_e eDac, MI_BOOL bEnable);
static int _HalAudAtopEnableRef(MI_BOOL bEnable);
static int _HalAudAtopEnablePreamp(CHIP_AI_ADC_e eAdc, MI_BOOL bEnable);
static int _HalAudAtopSwitch(CHIP_AIO_ATOP_e eAtop, MI_BOOL bEnable);
static int _HalAudDmaReInit(CHIP_AIO_DMA_e eAioDma);
static int _HalAudDmaRdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bUnderrun, MI_BOOL bEmpty);
static int _HalAudDmaWrIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bOverrun, MI_BOOL bFull);
static int _HalAudDmaGetRdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bUnderrun, MI_BOOL *bEmpty);
static int _HalAudDmaGetWrInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bOverrun, MI_BOOL *bFull);
static int _HalAudDmaRdGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbUnderrun, MI_BOOL *pbEmtpy, MI_BOOL *pbLocalEmpty);
static int _HalAudDmaWrGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbOverrun, MI_BOOL *pbFull, MI_BOOL *pbLocalFull);
static int _HalAudDmaRdThdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL Enable);
static int _HalAudDmaWrThdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL Enable);
static int _HalAudDmaRdThdValue(CHIP_AIO_DMA_e eAioDma, MI_U16 PeriodSize);
static int _HalAudDmaWrThdValue(CHIP_AIO_DMA_e eAioDma, MI_U16 PeriodSize);
static int _HalAudDmaRdGetThdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bEnable);
static int _HalAudDmaWrGetThdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bEnable);
static int _HalAudDmaRdGetThdFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bflag);
static int _HalAudDmaWrGetThdFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bflag);
static int _HalAudDmaRdThdIntClr(CHIP_AIO_DMA_e eAioDma);
static int _HalAudDmaWrThdIntClr(CHIP_AIO_DMA_e eAioDma);
static MI_U32 _HalAudDmaGetRawMiuUnitLevelCnt(CHIP_AIO_DMA_e eAioDma);
static int _HalAudDmaGetMchSelConfigValue(AudMchSel_e eMchSel, MI_U16 *nChSel, EN_CHIP_AI_MCH eMchSet);
static MI_U32 _HalAudBckCalculate(AudRate_e eRate, AudBitWidth_e enI2sWidth, MI_U16 Chn);
static int _HalAudI2sSetBck(CHIP_AIO_I2S_e eAioI2s, MI_U32 nNfValue);
static int _HalAudMckCalculate(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck);
static int _HalAudDpgaCalGain(MI_S16 s16Gain, MI_U16 *pU16GainIdx);
static int _HalAudSetAiPathCoreDmaA(MI_U8 nDmaCh, AI_CH_e eAiCh);
static void _HalAudSetSrcSampleRate(AudAoClkRef_e eAoClkRef, AudRate_e nSampleRate);
static int _HalAudSetAoPathCoreDmaA(MI_U8 nDmaCh, AO_CH_e eAoCh);
static int _HalAudDmaWrConfigMchCore(EN_CHIP_AI_MCH eMchSet, MI_U16 nChNum, AudMchClkRef_e eMchClkRef, AudMchSel_e *mch_sel);
static void _HalAudKeepDpgaGainCompatible(AudRate_e eRate);
static int _HalAudAoaSelectDpgaByIf(AO_CH_e eAoCh, int *dpga);
static int _HalAudAoDirectSelectDpgaByIf(AO_CH_e eAoCh, int *dpga);
static MI_BOOL _HalAudDacSetMute(AO_CH_e eAoCh, MI_BOOL bEnable);
static void _HalHwBitMaskEnable(void);
static int _HalAudClkEnable(MI_S8 clk_index, MI_S8 parent_clk_index, MI_BOOL bEn, MI_S64 nFreq);

int HalAudSetSrcOutSampleRate(AudMchSel_e Src, u32 nSampleRate)
{
    AudRate_e eRate = E_AUD_RATE_NULL;
    MI_U16    nValue;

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
            AUDIO_HAL_ERR(182, "src[%d] rate[%d] fail!\n", Src, eRate);
            return -1;
    }

    switch (Src)
    {
        case E_AUD_MCH_SEL_SRC01:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    nValue = 0x0000;
                    break;
                case E_AUD_RATE_16K:
                    nValue = 0x4000;
                    break;
                case E_AUD_RATE_32K:
                    nValue = 0x8000;
                    break;
                case E_AUD_RATE_48K:
                    nValue = 0xc000;
                    break;
                default:
                    AUDIO_HAL_ERR(208, "src[%d] rate[%d] fail!\n", Src, eRate);
                    return -1;
            }
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0xc000, nValue);
            break;
        default:
            AUDIO_HAL_ERR(215, "src[%d] rate[%d] fail!\n", Src, eRate);
            return -1;
    }

    return 0;
}

static int _HalAudDirectStereoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    return 0;
}

static int _HalAudDirectMonoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    return -1;
}

static int _HalAudMonoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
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
            goto fail;
    }

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x8c, 0x0007, aoChL);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x8c, 0x0038, aoChR << 3);
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            if (_HalAudDirectMonoDmaSelChannel(eAioDma, enChMode) != 0)
            {
                goto fail;
            }
            break;
        default:
            goto fail;
    }

    return 0;

fail:
    AUDIO_HAL_ERR(287, "aoDma sel eAioDma  %d, channel %d  Fail !\n", eAioDma, enChMode);
    return -1;
}

static int _HalAudStereoDmaSelChannel(CHIP_AIO_DMA_e eAioDma, AudAoChMode_e enChMode)
{
    int aoChL, aoChR;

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
            goto fail;
    }

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x8c, 0x0007, aoChL);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x8c, 0x0038, aoChR << 3);
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            if (_HalAudDirectStereoDmaSelChannel(eAioDma, enChMode) != 0)
            {
                goto fail;
            }
            break;
        default:
            goto fail;
    }

    return 0;

fail:
    AUDIO_HAL_ERR(350, "aoDma sel eAioDma  %d, channel %d  Fail !\n", eAioDma, enChMode);
    return -1;
}

static MI_BOOL _HalAudSetHpf(AudHpfDev_e eHfpDev, MI_BOOL bEnable, MI_U8 level)
{
    BachRegBank_e eBank;
    MI_U8         nAddr;
    MI_U16        nRegMsk;
    MI_U16        nPos;
    MI_U16        nValue;

    if (eHfpDev == E_AUD_HPF_DMIC)
    {
        eBank   = E_BACH_REG_BANK3;
        nAddr   = 0x5a;
        nRegMsk = 0x000f;
        nPos    = 0;
    }
    else
    {
        eBank   = E_BACH_REG_BANK4;
        nAddr   = 0x0a;
        nRegMsk = 0xf000;
        nPos    = 12;
    }

    if (level > 15)
    {
        level = 15;
    }

    nValue = bEnable ? (15 - level) >> 1 : 0;
    HalBachWriteReg(eBank, nAddr, nRegMsk, nValue << nPos);

    if (eHfpDev == E_AUD_HPF_DMIC)
    {
        eBank   = E_BACH_REG_BANK3;
        nAddr   = 0x5a;
        nRegMsk = 0x0030;
        nValue  = 0x0010;
    }
    else
    {
        eBank   = E_BACH_REG_BANK4;
        nAddr   = 0x00;
        nRegMsk = 0x0c00;
        nValue  = 0x0800;
    }

    if (bEnable)
    {
        if (level & 1)
        {
            nValue = 0;
        }
    }
    else
    {
        nValue = nRegMsk;
    }
    HalBachWriteReg(eBank, nAddr, nRegMsk, nValue);

    return TRUE;
}

static MI_S32 _HalUPllInit(void)
{
    _HalAudClkEnable(0, -1, TRUE, -1);
    return 0;
}

static void _HalAudAuReset(void)
{
    HalBachWriteReg(E_BACH_REG_BANK4, 0x04, 0x8000, 0x8000);
    _UDelay(1);
    sstar_miu_module_reset_byid(3, 0);
    sstar_miu_module_reset_byid(3, 1);
    HalBachWriteReg(E_BACH_REG_BANK4, 0x04, 0x8000, 0x0000);
}

static MI_S32 _HalAudSysInit(void)
{
    _HalAudAtopInit();
    HalBachWriteReg(E_BACH_REG_BANK4, 0xe4, 0x0002, 0x0002);
    HalBachWriteReg(E_BACH_REG_BANK4, 0x00, 0x4000, 0x4000);
    _UDelay(20);
    HalBachWriteReg(E_BACH_REG_BANK4, 0x00, 0x4000, 0x0000);
    _HalAudAuReset();
    HalBachWriteReg(E_BACH_REG_BANK4, 0x52, 0x000f, 0x0000);
    _HalAudSetHpf(E_AUD_HPF_ADC1, DtsAdc1Hpf1Enable, DtsAdc1HpfLevel);
    return 0;
}

static int _HalAudAtopInit(void)
{
    HalBachWriteRegByte(0x103404, 0xff, 0x80);
    HalBachWriteRegByte(0x103404, 0xff, 0x00);
    HalBachWriteRegByte(0x103400, 0xff, 0x10);
    HalBachWriteRegByte(0x103401, 0xff, 0x88);
    HalBachWriteRegByte(0x10340c, 0xff, 0x00);
    HalBachWriteRegByte(0x10340d, 0xff, 0x00);
    HalBachWriteRegByte(0x10340a, 0xff, 0x00);
    HalBachWriteRegByte(0x10340b, 0xff, 0x00);
    HalBachWriteRegByte(0x103406, 0xff, 0x41);
    HalBachWriteRegByte(0x103407, 0xff, 0xe0);
    HalBachWriteRegByte(0x103460, 0xff, 0x03);
    HalBachWriteRegByte(0x103461, 0xff, 0x00);
    HalBachWriteRegByte(0x103434, 0xff, 0x04);
    HalBachWriteRegByte(0x103435, 0xff, 0x00);
    HalBachWriteRegByte(0x103430, 0xff, 0x00);
    HalBachWriteRegByte(0x103431, 0xff, 0x00);
    HalBachWriteRegByte(0x103406, 0xff, 0xbe);
    HalBachWriteRegByte(0x103407, 0xff, 0x2f);
    HalBachWriteRegByte(0x103412, 0xff, 0x00);
    HalBachWriteRegByte(0x103413, 0xff, 0x04);
    HalBachWriteRegByte(0x103406, 0xff, 0xbe);
    HalBachWriteRegByte(0x103407, 0xff, 0x27);
    HalBachWriteRegByte(0x103406, 0xff, 0x9e);
    HalBachWriteRegByte(0x103407, 0xff, 0x27);
    HalBachWriteRegByte(0x103404, 0xff, 0x80);
    HalBachWriteRegByte(0x103405, 0xff, 0x00);
    HalBachWriteRegByte(0x103400, 0xff, 0x10);
    HalBachWriteRegByte(0x103406, 0xff, 0x8e);
    HalBachWriteRegByte(0x103407, 0xff, 0x27);
    HalBachWriteRegByte(0x103406, 0xff, 0x8e);
    HalBachWriteRegByte(0x103407, 0xff, 0x25);
    HalBachWriteRegByte(0x103406, 0xff, 0x8c);
    HalBachWriteRegByte(0x103407, 0xff, 0x25);
    HalBachWriteRegByte(0x103406, 0xff, 0x8c);
    HalBachWriteRegByte(0x103407, 0xff, 0x21);
    HalBachWriteRegByte(0x103406, 0xff, 0x88);
    HalBachWriteRegByte(0x103407, 0xff, 0x21);
    HalBachWriteRegByte(0x103406, 0xff, 0x80);
    HalBachWriteRegByte(0x103407, 0xff, 0x21);
    HalBachWriteRegByte(0x10340c, 0xff, 0x00);
    HalBachWriteRegByte(0x10340d, 0xff, 0x00);
    HalBachWriteRegByte(0x10340a, 0xff, 0x00);
    HalBachWriteRegByte(0x10340b, 0xff, 0x00);
    HalBachWriteRegByte(0x103406, 0xff, 0x00);
    HalBachWriteRegByte(0x103407, 0xff, 0x21);
    HalBachWriteRegByte(0x103406, 0xff, 0x00);
    HalBachWriteRegByte(0x103407, 0xff, 0x20);
    HalBachWriteRegByte(0x103460, 0xff, 0x08);
    HalBachWriteRegByte(0x103461, 0xff, 0x00);
    HalBachWriteRegByte(0x103460, 0xff, 0x00);
    HalBachWriteRegByte(0x103461, 0xff, 0x00);
    HalBachWriteRegByte(0x103460, 0xff, 0x01);
    HalBachWriteRegByte(0x103461, 0xff, 0x00);
    HalBachWriteRegByte(0x103460, 0xff, 0x03);
    HalBachWriteRegByte(0x103461, 0xff, 0x00);
    HalBachWriteReg(E_BACH_REG_BANK5, 0x14, 0x00ff, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK5, 0x14, 0x0f00, 0x0100);
    HalBachWriteReg(E_BACH_REG_BANK5, 0x14, 0xf000, 0x1000);
    _HalAudAtopSwitch(E_CHIP_AIO_ATOP_ADC_AB, FALSE);
    _HalAudAtopSwitch(E_CHIP_AIO_ATOP_DAC_AB, FALSE);
    HalAudAtopSetAdcMux(E_CHIP_AI_ADC_A, DtsAdcChInmux);
    HalAudAtopSetAdcMux(E_CHIP_AI_ADC_B, DtsAdcChInmux);
    return 0;
}

static int _HalAudDmaFirstInit(void)
{
    HalBachWriteReg(E_BACH_REG_BANK1, 0x1e, 0xffff, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x2e, 0xffff, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0001, 0x0001);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0001, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0014, 0x0014);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x56, 0x00f0, 0x0040);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x56, 0x0300, 0x0100);
    return 0;
}

static int _HalAudDmaWrMchInit(void)
{
    HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0x8000, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0x4000, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0x2000, 0x2000);
    return 0;
}

static int _HalAudDmicRegInit(void)
{
    HalBachWriteReg(E_BACH_REG_BANK3, 0x0c, 0x8000, 0x8000);
    _UDelay(50);
    HalBachWriteReg(E_BACH_REG_BANK3, 0x0c, 0x8000, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK3, 0x02, 0x0001, 0x0001);
    HalBachWriteReg(E_BACH_REG_BANK3, 0x0c, 0x0100, 0x0100);
    HalBachWriteReg(E_BACH_REG_BANK3, 0x0c, 0x0010, 0x0010);
    HalBachWriteReg(E_BACH_REG_BANK3, 0x0c, 0x0001, 0x0001);
    HalBachWriteReg(E_BACH_REG_BANK3, 0x40, 0x0001, 0x0001);
    HalBachWriteReg(E_BACH_REG_BANK3, 0x40, 0x0010, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK3, 0x40, 0x0020, 0x0000);
    _HalAudSetHpf(E_AUD_HPF_DMIC, DtsDmicHpf1Enable, DtsDmicHpfLevel);
    return 0;
}

static int _HalAudDpgaInit(void)
{
    int i;

    for (i = 0; i < E_CHIP_DPGA_TOTAL; i++)
    {
        HalAudDpgaCtrl(i, TRUE, TRUE, TRUE);
    }

    return 0;
}

static int _HalAudIntEnable(MI_BOOL bEnable)
{
    if (bEnable)
    {
        HalBachWriteReg(E_BACH_REG_BANK4, 0x5a, 0x0001, 0x0001);
        HalBachWriteReg(E_BACH_REG_BANK4, 0x5a, 0x0020, 0x0020);
    }
    else
    {
        HalBachWriteReg(E_BACH_REG_BANK4, 0x5a, 0x0001, 0x0000);
        HalBachWriteReg(E_BACH_REG_BANK4, 0x5a, 0x0020, 0x0000);
    }

    return 0;
}

static int _HalAudAtopAdc(CHIP_AI_ADC_e eAdc, MI_BOOL bEnable)
{
    HalBachWriteReg(E_BACH_REG_BANK5, 0x06, 0x018c, bEnable ? 0x0000 : 0x018c);
    HalBachWriteReg(E_BACH_REG_BANK5, 0x60, 0x000c, bEnable ? 0x0000 : 0x000c);
    HalBachWriteReg(E_BACH_REG_BANK5, 0x60, 0x0003, bEnable ? 0x0003 : 0x0000);
    return 0;
}

static int _HalAudAtopDac(CHIP_AO_DAC_e eDac, MI_BOOL bEnable)
{
    if (bEnable)
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, 0x0612, 0x0000);
    }
    else
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, 0x0612, 0x0612);
    }

    return 0;
}

static int _HalAudAtopEnableRef(MI_BOOL bEnable)
{
    HalBachWriteReg(E_BACH_REG_BANK5, 0x06, 0x0800, bEnable ? 0x0000 : 0x0800);
    return 0;
}

static int _HalAudAtopEnablePreamp(CHIP_AI_ADC_e eAdc, MI_BOOL bEnable)
{
    if (bEnable)
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, 0x0180, 0x0000);
    }
    else
    {
        HalBachWriteReg(E_BACH_REG_BANK5, 0x06, 0x0180, 0x0180);
    }

    return 0;
}

static int _HalAudAtopSwitch(CHIP_AIO_ATOP_e eAtop, MI_BOOL bEnable)
{
    switch (eAtop)
    {
        case E_CHIP_AIO_ATOP_ADC_AB:
            if (bEnable)
            {
                _HalAudAtopAdc(E_CHIP_AI_ADC_A, TRUE);
                _HalAudAtopEnablePreamp(E_CHIP_AI_ADC_A, TRUE);
                _UDelay(20);
            }
            else if (!DtsKeepAdcPowrOn && !KeepAdcPowrOn)
            {
                _HalAudAtopAdc(E_CHIP_AI_ADC_A, FALSE);
                _HalAudAtopEnablePreamp(E_CHIP_AI_ADC_A, FALSE);
            }
            break;

        case E_CHIP_AIO_ATOP_DAC_AB:
            if (bEnable)
            {
                _HalAudAtopDac(E_CHIP_AO_DAC_A, TRUE);
                _UDelay(10);
                HalAudApiAoAmpEnable(TRUE, 0);
                HalAudApiAoAmpEnable(TRUE, 1);
            }
            else if (!DtsKeepDacPowrOn && !KeepDacPowrOn)
            {
                HalAudApiAoAmpEnable(FALSE, 0);
                HalAudApiAoAmpEnable(FALSE, 1);
                _HalAudAtopDac(E_CHIP_AO_DAC_A, FALSE);
            }
            break;

        default:
            AUDIO_HAL_ERR(822, "eAtop %d Fail !\n", eAtop);
            return -1;
    }

    return 0;
}

static int _HalAudDmaReInit(CHIP_AIO_DMA_e eAioDma)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x2000, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x4000, 0x4000);
            sstar_miu_module_reset_byid(3, 0);
            _UDelay(10);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x4000, 0x0000);
            break;

        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x28, 0x2000, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x28, 0x4000, 0x4000);
            _UDelay(10);
            sstar_miu_module_reset_byid(3, 1);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x28, 0x4000, 0x0000);
            break;

        default:
            AUDIO_HAL_ERR(855, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

static int _HalAudDmaRdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bUnderrun, MI_BOOL bEmpty)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            break;

        case E_CHIP_AIO_DMA_AO_B:
        case E_CHIP_AIO_DMA_AO_C:
        case E_CHIP_AIO_DMA_AO_D:
        case E_CHIP_AIO_DMA_AO_E:
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
        case E_CHIP_AIO_DMA_AO_DIRECT_B:
            return 0;

        default:
            AUDIO_HAL_ERR(888, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x16);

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

    HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x2400, nConfigValue);

    return 0;
}

static int _HalAudDmaWrIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bOverrun, MI_BOOL bFull)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            break;

        case E_CHIP_AIO_DMA_AI_B:
        case E_CHIP_AIO_DMA_AI_C:
        case E_CHIP_AIO_DMA_AI_D:
        case E_CHIP_AIO_DMA_AI_E:
        case E_CHIP_AIO_DMA_AI_DIRECT_A:
        case E_CHIP_AIO_DMA_AI_DIRECT_B:
            return 0;

        default:
            AUDIO_HAL_ERR(945, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x16);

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

    HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x4800, nConfigValue);

    return 0;
}

static int _HalAudDmaGetRdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bUnderrun, MI_BOOL *bEmpty)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            break;

        default:
            AUDIO_HAL_ERR(994, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x16);
    *bEmpty      = (nConfigValue & 0x0400) ? TRUE : FALSE;
    if (nConfigValue & 0x2000)
    {
        *bUnderrun = TRUE;
    }
    else
    {
        *bUnderrun = FALSE;
    }

    return 0;
}

static int _HalAudDmaGetWrInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bOverrun, MI_BOOL *bFull)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            break;

        default:
            AUDIO_HAL_ERR(1040, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x16);
    *bFull       = (nConfigValue & 0x0800) ? TRUE : FALSE;
    if (nConfigValue & 0x4000)
    {
        *bOverrun = TRUE;
    }
    else
    {
        *bOverrun = FALSE;
    }

    return 0;
}

static int _HalAudDmaRdGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbUnderrun, MI_BOOL *pbEmtpy, MI_BOOL *pbLocalEmpty)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            nConfigValue  = HalBachReadReg(E_BACH_REG_BANK1, 0x26);
            *pbUnderrun   = (nConfigValue & 0x0004) ? TRUE : FALSE;
            *pbEmtpy      = (nConfigValue & 0x0010) ? TRUE : FALSE;
            *pbLocalEmpty = (nConfigValue & 0x0080) ? TRUE : FALSE;
            break;

        default:
            AUDIO_HAL_ERR(1087, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    if (*pbLocalEmpty)
    {
        g_AudDmaParam[eAioDma].u32LocalEmptyCnt = (g_AudDmaParam[eAioDma].u32LocalEmptyCnt == 0xFFFFFFFF) ? 0 : g_AudDmaParam[eAioDma].u32LocalEmptyCnt + 1;
    }
    if (*pbEmtpy)
    {
        g_AudDmaParam[eAioDma].u32XrunIrqCnt = (g_AudDmaParam[eAioDma].u32XrunIrqCnt == 0xFFFFFFFF) ? 0 : g_AudDmaParam[eAioDma].u32XrunIrqCnt + 1;
    }

    return 0;
}

static int _HalAudDmaWrGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbOverrun, MI_BOOL *pbFull, MI_BOOL *pbLocalFull)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x26);
            *pbOverrun   = (nConfigValue & 0x0002) ? TRUE : FALSE;
            *pbFull      = (nConfigValue & 0x0020) ? TRUE : FALSE;
            *pbLocalFull = (nConfigValue & 0x0040) ? TRUE : FALSE;
            break;

        default:
            AUDIO_HAL_ERR(1126, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    if (*pbLocalFull)
    {
        g_AudDmaParam[eAioDma].u32LocalFullCnt = (g_AudDmaParam[eAioDma].u32LocalFullCnt == 0xFFFFFFFF) ? 0 : g_AudDmaParam[eAioDma].u32LocalFullCnt + 1;
    }
    if (*pbFull)
    {
        g_AudDmaParam[eAioDma].u32XrunIrqCnt = (g_AudDmaParam[eAioDma].u32XrunIrqCnt == 0xFFFFFFFF) ? 0 : g_AudDmaParam[eAioDma].u32XrunIrqCnt + 1;
    }

    return 0;
}

static int _HalAudDmaRdThdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL Enable)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            if (Enable)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x60, 0x0100, 0x0100);
            }
            else
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x60, 0x0100, 0x0000);
            }
            break;

        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            break;

        default:
            AUDIO_HAL_ERR(1168, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

static int _HalAudDmaWrThdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL Enable)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x60, 0x0200, Enable ? 0x0200 : 0x0000);
            break;

        case E_CHIP_AIO_DMA_AI_DIRECT_A:
            break;

        default:
            AUDIO_HAL_ERR(1205, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

static int _HalAudDmaRdThdValue(CHIP_AIO_DMA_e eAioDma, MI_U16 PeriodSize)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x04, 0xffff, PeriodSize);
            break;

        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            break;

        default:
            AUDIO_HAL_ERR(1245, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

static int _HalAudDmaWrThdValue(CHIP_AIO_DMA_e eAioDma, MI_U16 PeriodSize)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x06, 0xffff, PeriodSize);
            break;

        case E_CHIP_AIO_DMA_AI_DIRECT_A:
            break;

        default:
            AUDIO_HAL_ERR(1278, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

static int _HalAudDmaRdGetThdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bEnable)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            break;

        default:
            AUDIO_HAL_ERR(1307, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x60);
    if (nConfigValue & 0x0100)
    {
        *bEnable = TRUE;
    }
    else
    {
        *bEnable = FALSE;
    }

    return 0;
}

static int _HalAudDmaWrGetThdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bEnable)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            break;

        default:
            AUDIO_HAL_ERR(1345, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x60);
    if (nConfigValue & 0x0200)
    {
        *bEnable = TRUE;
    }
    else
    {
        *bEnable = FALSE;
    }

    return 0;
}

static int _HalAudDmaRdGetThdFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bflag)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            *bflag = (HalBachReadReg(E_BACH_REG_BANK1, 0x94) & 0x0010) ? TRUE : FALSE;
            break;

        default:
            AUDIO_HAL_ERR(1383, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

static int _HalAudDmaWrGetThdFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bflag)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            *bflag = (HalBachReadReg(E_BACH_REG_BANK1, 0x94) & 0x0020) ? TRUE : FALSE;
            break;

        default:
            AUDIO_HAL_ERR(1413, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

static int _HalAudDmaRdThdIntClr(CHIP_AIO_DMA_e eAioDma)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x14, 0x0010, 0x0010);
            break;

        default:
            AUDIO_HAL_ERR(1442, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

static int _HalAudDmaWrThdIntClr(CHIP_AIO_DMA_e eAioDma)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x14, 0x0020, 0x0020);
            break;

        default:
            AUDIO_HAL_ERR(1470, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

static MI_U32 _HalAudDmaGetRawMiuUnitLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    MI_U16 nConfigValue = 0;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x28, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x34);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x28, 0x1000, 0x0000);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x24);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x1000, 0x0000);
            break;

        default:
            AUDIO_HAL_ERR(1502, "eAioDma %d Fail !\n", eAioDma);
            break;
    }

    return nConfigValue;
}

static int _HalAudDmaGetMchSelConfigValue(AudMchSel_e eMchSel, MI_U16 *nChSel, EN_CHIP_AI_MCH eMchSet)
{
    switch (eMchSel)
    {
        case E_AUD_MCH_SEL_DMIC01:
            *nChSel = 0;
            break;
        case E_AUD_MCH_SEL_AMIC01:
            *nChSel = 3;
            break;
        case E_AUD_MCH_SEL_I2S_A_RX01:
            *nChSel = 5;
            break;
        case E_AUD_MCH_SEL_I2S_A_RX23:
            *nChSel = 6;
            break;
        case E_AUD_MCH_SEL_I2S_A_RX45:
            *nChSel = 7;
            break;
        case E_AUD_MCH_SEL_I2S_A_RX67:
            *nChSel = 8;
            break;
        case E_AUD_MCH_SEL_SRC01:
            *nChSel = 13;
            break;
        case E_AUD_MCH_SEL_NULL:
            *nChSel = 15;
            break;
        default:
            AUDIO_HAL_ERR(1540, "eMchSet %d eMchSel %d Fail !\n", eMchSet, eMchSel);
            return -1;
    }

    return 0;
}

static MI_U32 _HalAudBckCalculate(AudRate_e eRate, AudBitWidth_e enI2sWidth, MI_U16 Chn)
{
    MI_U32 value;
    MI_U32 rate;
    MI_U32 width;
    MI_U32 nBckFreq;
    MI_U32 nHalfBck;

    switch (eRate)
    {
        case E_AUD_RATE_192K:
            rate = 192000;
            break;
        case E_AUD_RATE_96K:
            rate = 96000;
            break;
        case E_AUD_RATE_48K:
            rate = 48000;
            break;
        case E_AUD_RATE_44K:
            rate = 44100;
            break;
        case E_AUD_RATE_32K:
            rate = 32000;
            break;
        case E_AUD_RATE_16K:
            rate = 16000;
            break;
        case E_AUD_RATE_8K:
            rate = 8000;
            break;
        default:
            AUDIO_HAL_ERR(1589, "eRate %d Fail !\n", eRate);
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
            AUDIO_HAL_ERR(1602, "Width %d Fail !\n", 0);
            return 0;
    }

    nBckFreq = rate * Chn * width;
    nHalfBck = nBckFreq / 1000 / 2;

    if (nBckFreq <= 3072000 && g_aI2sCfg[E_CHIP_AIO_I2S_RX_A].eMck == E_AUD_I2S_MCK_NULL)
    {
        HalBachWriteReg(E_BACH_REG_BANK4, 0x40, 0x00c0, 0x0040);
        HalBachWriteReg(E_BACH_REG_BANK4, 0x46, 0x00c0, 0x0040);
        value = 0x0c000000;
    }
    else if (nBckFreq <= 96000000)
    {
        HalBachWriteReg(E_BACH_REG_BANK4, 0x40, 0x00c0, 0x0000);
        HalBachWriteReg(E_BACH_REG_BANK4, 0x46, 0x00c0, 0x0000);
        value = 0x0c000000;
    }
    else
    {
        HalBachWriteReg(E_BACH_REG_BANK4, 0x40, 0x00c0, 0x0000);
        HalBachWriteReg(E_BACH_REG_BANK4, 0x46, 0x00c0, 0x0000);
        value = 0x60000000;
    }

    return value / nHalfBck * 1000;
}

static int _HalAudI2sSetBck(CHIP_AIO_I2S_e eAioI2s, MI_U32 nNfValue)
{
    MI_U16 bckValueLo;
    MI_U16 bckValueHi;
    MI_U32 rate;
    MI_U32 width;
    MI_U32 nBckFreq;
    MI_U16 nDiv;

    if (nNfValue == 0)
    {
        AUDIO_HAL_ERR(1646, "nNfValue %d Fail !\n", nNfValue);
        return -1;
    }

    switch (g_aI2sCfg[eAioI2s].eRate)
    {
        case E_AUD_RATE_192K:
            rate = 192000;
            break;
        case E_AUD_RATE_96K:
            rate = 96000;
            break;
        case E_AUD_RATE_48K:
            rate = 48000;
            break;
        case E_AUD_RATE_44K:
            rate = 44100;
            break;
        case E_AUD_RATE_32K:
            rate = 32000;
            break;
        case E_AUD_RATE_16K:
            rate = 16000;
            break;
        case E_AUD_RATE_8K:
            rate = 8000;
            break;
        default:
            AUDIO_HAL_ERR(1677, "eRate %d Fail !\n", 0);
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
            AUDIO_HAL_ERR(1690, "Width %d Fail !\n", 0);
            return 0;
    }

    nBckFreq = rate * g_aI2sCfg[eAioI2s].nChannelNum * width;

    if (nBckFreq > 96000000)
    {
        nDiv = 0;
    }
    else if (nBckFreq > 3072000)
    {
        nDiv = 3;
    }
    else
    {
        nDiv = (g_aI2sCfg[eAioI2s].eMck == E_AUD_I2S_MCK_NULL) ? 0 : 3;
    }

    bckValueLo = nNfValue & 0xffff;
    bckValueHi = nNfValue >> 16;

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0xc000, nDiv << 14);
            HalBachWriteReg(E_BACH_REG_BANK4, 0x42, 0xffff, bckValueLo);
            HalBachWriteReg(E_BACH_REG_BANK4, 0x44, 0xffff, bckValueHi);
            break;

        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x0c00, nDiv << 10);
            HalBachWriteReg(E_BACH_REG_BANK4, 0x48, 0xffff, bckValueLo);
            HalBachWriteReg(E_BACH_REG_BANK4, 0x4a, 0xffff, bckValueHi);
            break;

        default:
            AUDIO_HAL_ERR(1732, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    return 0;
}

static int _HalAudMckCalculate(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck)
{
    MI_U8  nDiv;
    MI_U32 nNfValue;

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
        case E_CHIP_AIO_I2S_TX_A:
            break;

        default:
            AUDIO_HAL_ERR(1759, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    if (eMck == E_AUD_I2S_MCK_NULL)
    {
        return 0;
    }

    switch (eMck)
    {
        case E_AUD_I2S_MCK_12_288M:
            nDiv     = 15;
            nNfValue = 0x1f4000;
            break;
        case E_AUD_I2S_MCK_16_384M:
            nDiv     = 11;
            nNfValue = 0x177000;
            break;
        case E_AUD_I2S_MCK_18_432M:
            nDiv     = 10;
            nNfValue = 0x14d555;
            break;
        case E_AUD_I2S_MCK_22_5792M:
            nDiv     = 8;
            nNfValue = 0x1101bd;
            break;
        case E_AUD_I2S_MCK_24_576M:
            nDiv     = 7;
            nNfValue = 0x0fa000;
            break;
        case E_AUD_I2S_MCK_32_768M:
            nDiv     = 5;
            nNfValue = 0x0bb800;
            break;
        case E_AUD_I2S_MCK_36_864M:
            nDiv     = 5;
            nNfValue = 0x0a6aaa;
            break;
        case E_AUD_I2S_MCK_49_152M:
            nDiv     = 3;
            nNfValue = 0x07d000;
            break;
        case E_AUD_I2S_MCK_76_8M:
            nDiv     = 2;
            nNfValue = 0x050000;
            break;
        default:
            AUDIO_HAL_ERR(1817, "eMck %d Fail !\n", eMck);
            return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK4, 0x50, 0x00ff, nNfValue >> 16);
    HalBachWriteReg(E_BACH_REG_BANK4, 0x4e, 0xffff, nNfValue & 0xffff);
    HalBachWriteReg(E_BACH_REG_BANK4, 0x50, 0xff00, nDiv << 8);
    return 0;
}

static int _HalAudDpgaCalGain(MI_S16 s16Gain, MI_U16 *pU16GainIdx)
{
    if (s16Gain > 512)
    {
        s16Gain = 512;
    }

    if (s16Gain < -510)
    {
        *pU16GainIdx = 0x1ff;
    }
    else
    {
        *pU16GainIdx = -s16Gain;
    }

    return 0;
}

static int _HalAudSetAiPathCoreDmaA(MI_U8 nDmaCh, AI_CH_e eAiCh)
{
    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
        case E_AI_CH_DMIC_A_0:
        case E_AI_CH_DMIC_A_1:
        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
            if (HalAudSetMux(E_AUD_MUX_DMAWR1, 1) != 0)
            {
                AUDIO_HAL_ERR(1880, "eAiCh %d Fail !\n", eAiCh);
                return -1;
            }
            if (HalAudSetMux(E_AUD_MUX_DMAWR1_MCH, 1) != 0)
            {
                AUDIO_HAL_ERR(1887, "eAiCh %d Fail !\n", eAiCh);
                return -1;
            }
            break;

        case E_AI_CH_I2S_RX_A_0:
        case E_AI_CH_I2S_RX_A_1:
        case E_AI_CH_I2S_RX_A_2:
        case E_AI_CH_I2S_RX_A_3:
        case E_AI_CH_I2S_RX_A_4:
        case E_AI_CH_I2S_RX_A_5:
        case E_AI_CH_I2S_RX_A_6:
        case E_AI_CH_I2S_RX_A_7:
            if (HalAudSetMux(E_AUD_MUX_DMAWR1, 1) != 0)
            {
                AUDIO_HAL_ERR(1905, "eAiCh %d Fail !\n", eAiCh);
                return -1;
            }
            if (HalAudSetMux(E_AUD_MUX_DMAWR1_MCH, 1) != 0)
            {
                AUDIO_HAL_ERR(1912, "eAiCh %d Fail !\n", eAiCh);
                return -1;
            }
            if (HalAudSetMux(E_AUD_MUX_I2STDM_RX, 1) != 0)
            {
                AUDIO_HAL_ERR(1918, "eAiCh %d Fail !\n", eAiCh);
                return -1;
            }
            break;

        default:
            AUDIO_HAL_ERR(1925, "eAiCh %d Fail !\n", eAiCh);
            return -1;
    }

    return 0;
}

static void _HalAudSetSrcSampleRate(AudAoClkRef_e eAoClkRef, AudRate_e nSampleRate)
{
    if (eAoClkRef != E_AUD_AO_CLK_REF_A)
    {
        return;
    }

    switch (nSampleRate)
    {
        case E_AUD_RATE_8K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0000);
            break;
        case E_AUD_RATE_11K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0010);
            break;
        case E_AUD_RATE_12K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0020);
            break;
        case E_AUD_RATE_16K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0030);
            break;
        case E_AUD_RATE_22K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0040);
            break;
        case E_AUD_RATE_24K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0050);
            break;
        case E_AUD_RATE_32K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0060);
            break;
        case E_AUD_RATE_44K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0070);
            break;
        case E_AUD_RATE_48K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0080);
            break;
        default:
            AUDIO_HAL_ERR(1982, "eRate %d Fail !\n", nSampleRate);
            break;
    }
}

static int _HalAudSetAoPathCoreDmaA(MI_U8 nDmaCh, AO_CH_e eAoCh)
{
    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
            if (HalAudSetMux(E_AUD_MUX_MMC1, 1) != 0)
            {
                AUDIO_HAL_ERR(2005, "eAoCh %d Fail !\n", eAoCh);
                return -1;
            }
            if (HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, 0) != 0)
            {
                AUDIO_HAL_ERR(2011, "eAoCh %d Fail !\n", eAoCh);
                return -1;
            }
            if (HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, 1) != 0)
            {
                AUDIO_HAL_ERR(2017, "eAoCh %d Fail !\n", eAoCh);
                return -1;
            }
            break;

        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            if (HalAudSetMux(E_AUD_MUX_I2S_CFG_00, 1) != 0)
            {
                AUDIO_HAL_ERR(2028, "eAoCh %d Fail !\n", eAoCh);
                return -1;
            }
            if (HalAudSetMux(E_AUD_MUX_I2STDM_RX, 1) != 0)
            {
                AUDIO_HAL_ERR(2036, "eAoCh %d Fail !\n", eAoCh);
                return -1;
            }
            if (HalAudSetMux(E_AUD_MUX_TDM1_TX, 1) != 0)
            {
                AUDIO_HAL_ERR(2043, "eAoCh %d Fail !\n", eAoCh);
                return -1;
            }
            if (HalAudSetMux(E_AUD_MUX_DMARD1_TDM_SEL, 0) != 0)
            {
                AUDIO_HAL_ERR(2050, "eAoCh %d Fail !\n", eAoCh);
                return -1;
            }
            break;

        default:
            AUDIO_HAL_ERR(2057, "eAoCh %d Fail !\n", eAoCh);
            return -1;
    }

    return 0;
}

static int _HalAudDmaWrConfigMchCore(EN_CHIP_AI_MCH eMchSet, MI_U16 nChNum, AudMchClkRef_e eMchClkRef, AudMchSel_e *mch_sel)
{
    int    ret = 0;
    MI_U16 nChNumSetting, nClkRefSetting;
    MI_U16 nChSel01 = 0, nChSel23 = 0, nChSel45 = 0, nChSel67 = 0;
    MI_U16 nChSel89 = 0, nChSelAB = 0, nChSelCD = 0, nChSelEF = 0;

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
    else if (nChNum == 16)
    {
        nChNumSetting = 4;
    }
    else
    {
        AUDIO_HAL_ERR(2100, "nChNum %d Fail !\n", nChNum);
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
            AUDIO_HAL_ERR(2114, "eMchClkRef %d Fail !\n", eMchClkRef);
            return -1;
    }

    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[0], &nChSel01, eMchSet);
    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[1], &nChSel23, eMchSet);
    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[2], &nChSel45, eMchSet);
    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[3], &nChSel67, eMchSet);
    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[4], &nChSel89, eMchSet);
    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[5], &nChSelAB, eMchSet);
    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[6], &nChSelCD, eMchSet);
    ret |= _HalAudDmaGetMchSelConfigValue(mch_sel[7], &nChSelEF, eMchSet);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(2131, "GetMchSelConfigValue() Fail !\n");
        return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK1, 0xa0, 0x00f0, nChSelEF << 4);
    HalBachWriteReg(E_BACH_REG_BANK1, 0xa0, 0x000f, nChSelCD);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x9e, 0x00f0, nChSelAB << 4);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x9e, 0x000f, nChSel89);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x9c, 0x00f0, nChSel67 << 4);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x9c, 0x000f, nChSel45);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x96, 0xf000, nChSel23 << 12);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x96, 0x0f00, nChSel01 << 8);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x96, 0x00e0, nClkRefSetting << 5);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x96, 0x001c, nChNumSetting << 2);
    return 0;
}

static void _HalAudKeepDpgaGainCompatible(AudRate_e eRate)
{
    if (eRate == E_AUD_RATE_48K)
    {
        HalAudDpgaSetGainOffset(E_CHIP_DPGA_E, 0, 0);
        HalAudDpgaSetGainOffset(E_CHIP_DPGA_E, 0, 1);
    }
    else
    {
        HalAudDpgaSetGainOffset(E_CHIP_DPGA_E, -12, 0);
        HalAudDpgaSetGainOffset(E_CHIP_DPGA_E, -12, 1);
    }
}

static int _HalAudAoaSelectDpgaByIf(AO_CH_e eAoCh, int *dpga)
{
    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
            *dpga = E_CHIP_DPGA_A;
            break;
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
            *dpga = E_CHIP_DPGA_E;
            break;
        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            *dpga = E_CHIP_DPGA_G;
            break;
        default:
            AUDIO_HAL_ERR(2213, "DpgaGain can't support the set !\n");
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
            *dpga = E_CHIP_DPGA_A;
            break;
        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            *dpga = E_CHIP_DPGA_G;
            break;
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
            *dpga = E_CHIP_DPGA_E;
            break;
        default:
            AUDIO_HAL_ERR(2241, "DpgaGain can't support the set !\n");
            return -1;
    }

    return 0;
}

static MI_BOOL _HalAudDacSetMute(AO_CH_e eAoCh, MI_BOOL bEnable)
{
    MI_U16 nRegMsk;
    MI_U16 nPos;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
            nPos    = 14;
            nRegMsk = 0xc000;
            break;
        case E_AO_CH_DAC_B_0:
            nPos    = 12;
            nRegMsk = 0x3000;
            break;
        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - AudDacSel_e = %d, error !] \n", __func__, 2265, eAoCh);
            return FALSE;
    }

    if (bEnable)
    {
        HalBachWriteReg(E_BACH_REG_BANK4, 0x98, nRegMsk, 0x0000);
    }
    else
    {
        HalBachWriteReg(E_BACH_REG_BANK4, 0x98, nRegMsk, 1 << nPos);
    }

    return TRUE;
}

static void _HalHwBitMaskEnable(void)
{
    MI_U16 nConfigValue;

    nConfigValue = HalBachReadReg2Byte(0x10012e);
    if (!(nConfigValue & 0x0001))
    {
        nConfigValue |= 0x0001;
        HalBachWriteReg2Byte(0x10012e, 0xffff, nConfigValue);
    }
}

static int _HalAudClkEnable(MI_S8 clk_index, MI_S8 parent_clk_index, MI_BOOL bEn, MI_S64 nFreq)
{
    return AudClkEnable(clk_index, parent_clk_index, bEn, nFreq);
}

int HalAudMainInit(void)
{
    _HalUPllInit();
    _HalAudSysInit();
    _HalAudDmicRegInit();
    _HalAudDmaFirstInit();
    _HalAudDmaWrMchInit();
    _HalAudDpgaInit();
    _HalAudIntEnable(TRUE);
    _HalHwBitMaskEnable();
    return 0;
}

int HalAudMainDeInit(void)
{
    int i;

    _HalAudIntEnable(FALSE);
    _HalAudClkEnable(0, -1, FALSE, -1);

    if (g_nClk384mIsEn)
    {
        _HalAudClkEnable(1, -1, FALSE, -1);
        g_nClk384mIsEn = 0;
    }

    if (g_nClk432mIsEn)
    {
        _HalAudClkEnable(2, -1, FALSE, -1);
        g_nClk432mIsEn = 0;
    }

    for (i = 0; i < E_CHIP_AIO_ATOP_TOTAL; i++)
    {
        g_bAtopStatus[i] = FALSE;
    }

    for (i = 0; i < E_CHIP_AIO_DMA_TOTAL; i++)
    {
        g_bDmaStatus[i] = FALSE;
    }

    return 0;
}

int HalAudSetAiPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh)
{
    int ret;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            ret = _HalAudSetAiPathCoreDmaA(nDmaCh, eAiCh);
            break;

        default:
            AUDIO_HAL_ERR(2403, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(2411, "eAioDma %d Fail !\n", eAioDma);
        return -1;
    }

    return 0;
}

int HalAudSetAoPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL nUseSrc)
{
    int ret;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            ret = _HalAudSetAoPathCoreDmaA(nDmaCh, eAoCh);
            break;

        default:
            AUDIO_HAL_ERR(2433, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(2440, "eAioDma %d Fail !\n", eAioDma);
        return -1;
    }

    return 0;
}

int HalAudAoDetach(CHIP_AIO_DMA_e eAioDma, AO_CH_e aoch)
{
    return 0;
}

int HalAudSetDirectPath(AI_CH_e eAiCh, AO_CH_e eAoCh)
{
    int ret = 0;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
            if (eAoCh != E_AO_CH_DAC_A_0 && eAoCh != E_AO_CH_DAC_B_0)
            {
                AUDIO_HAL_ERR(2473, "eAiCh %d eAoCh %d Fail !\n", eAiCh, eAoCh);
                return -1;
            }
            HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, 0x10);
            HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, 0x11);
            break;

        case E_AI_CH_DMIC_A_0:
        case E_AI_CH_DMIC_A_1:
            if (eAoCh != E_AO_CH_DAC_A_0 && eAoCh != E_AO_CH_DAC_B_0)
            {
                AUDIO_HAL_ERR(2488, "eAiCh %d eAoCh %d Fail !\n", eAiCh, eAoCh);
                return -1;
            }
            HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, 0x20);
            HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, 0x21);
            break;

        case E_AI_CH_I2S_RX_A_0:
        case E_AI_CH_I2S_RX_A_1:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0x0003, 0x0002);
            ret = HalAudSetMux(E_AUD_MUX_I2STDM_RX, 1);
            if (ret != 0)
            {
                AUDIO_HAL_ERR(2500, "eAiCh %d eAoCh %d Fail !\n", eAiCh, eAoCh);
                return -1;
            }
            if (eAoCh != E_AO_CH_DAC_A_0 && eAoCh != E_AO_CH_DAC_B_0)
            {
                AUDIO_HAL_ERR(2511, "eAiCh %d eAoCh %d Fail !\n", eAiCh, eAoCh);
                return -1;
            }
            HalAudSetMux(E_AUD_MUX_MMC1_DIN_L_SEL, 0x30);
            HalAudSetMux(E_AUD_MUX_MMC1_DIN_R_SEL, 0x31);
            break;

        default:
            break;
    }

    return ret;
}

int HalAudSetMux(AudMux_e eMux, MI_U8 nChoice)
{
    switch (eMux)
    {
        case E_AUD_MUX_MMC1:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x08, 0x0001, nChoice ? 0x0001 : 0x0000);
            break;
        case E_AUD_MUX_MMC2:
        case E_AUD_MUX_DMAWR1:
            break;
        case E_AUD_MUX_DMAWR1_MCH:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x96, 0x0003, nChoice);
            break;
        case E_AUD_MUX_DMARD1_TDM_SEL:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0x0040, nChoice << 6);
            break;
        case E_AUD_MUX_I2STDM_RX:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x0001, nChoice ? 0x0001 : 0x0000);
            break;
        case E_AUD_MUX_I2S_CFG_00:
        case E_AUD_MUX_I2S_TDM_TX1_DATA_SEL:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0c, 0x1c00, nChoice << 10);
            break;
        case E_AUD_MUX_I2S_1_CFG_00:
        case E_AUD_MUX_SDM_DINL:
        case E_AUD_MUX_SDM_DINR:
        case E_AUD_MUX_AO_HDMI:
        case E_AUD_MUX_AO_SPDIF_TX:
            break;
        case E_AUD_MUX_TDM1_TX:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x0008, nChoice ? 0x0008 : 0x0000);
            break;
        case E_AUD_MUX_MMC1_DIN_L_SEL:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x54, 0x7f00, nChoice << 8);
            break;
        case E_AUD_MUX_MMC1_DIN_R_SEL:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x54, 0x007f, nChoice);
            break;
        default:
            AUDIO_HAL_ERR(2594, "eMux %d Fail !\n", eMux);
            return -1;
    }

    return 0;
}

int HalAudSrcSetRate(AI_CH_e eAiCh, AudRate_e eRate)
{
    MI_U16 nValue;

    switch (eAiCh)
    {
        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    nValue = 0x0000;
                    break;
                case E_AUD_RATE_16K:
                    nValue = 0x4000;
                    break;
                case E_AUD_RATE_32K:
                    nValue = 0x8000;
                    break;
                case E_AUD_RATE_48K:
                    nValue = 0xc000;
                    break;
                default:
                    return -1;
            }
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0xc000, nValue);
            break;

        default:
            AUDIO_HAL_ERR(2639, "eAiCh %d Fail !\n", eAiCh);
            return -1;
    }

    return 0;
}

void HalAudDirectDmaRateSet(int nSampleRate)
{
    switch (nSampleRate)
    {
        case 8000:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x0004, 0x0000);
            break;
        case 11000:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0010);
            break;
        case 12000:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0020);
            break;
        case 16000:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0030);
            break;
        case 22000:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0040);
            break;
        case 24000:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0050);
            break;
        case 32000:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0060);
            break;
        case 44000:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0070);
            break;
        case 48000:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0080);
            break;
        default:
            AUDIO_HAL_ERR(2692, "direct DMA eRate %d Fail !\n", nSampleRate);
            break;
    }
}

int HalAudAtopOpen(CHIP_AIO_ATOP_e eAtop)
{
    int  ret;
    int  i;
    MI_BOOL bIsAllAtopOff = TRUE;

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
        ret = _HalAudAtopEnableRef(TRUE);
        if (ret != 0)
        {
            AUDIO_HAL_ERR(2719, "AtopEnableRef Fail !\n");
            return -1;
        }
    }

    ret = _HalAudAtopSwitch(eAtop, TRUE);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(2727, "AtopSwitch Fail !\n");
        return -1;
    }

    g_bAtopStatus[eAtop] = TRUE;
    return 0;
}

int HalAudAtopClose(CHIP_AIO_ATOP_e eAtop)
{
    int  ret;
    int  i;
    MI_BOOL bIsAllAtopOff = TRUE;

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
        AUDIO_HAL_ERR(2763, "AtopSwitch Fail !\n");
        return -1;
    }

    if (bIsAllAtopOff && ((!DtsKeepAdcPowrOn && !DtsKeepDacPowrOn) || (!KeepAdcPowrOn && !KeepDacPowrOn)))
    {
        ret = _HalAudAtopEnableRef(FALSE);
        if (ret != 0)
        {
            AUDIO_HAL_ERR(2774, "AtopEnableRef Fail !\n");
            return -1;
        }
    }

    return 0;
}

int HalAudAtopMicAmpGain(CHIP_AI_ADC_e eAdc, MI_U16 nSel)
{
    MI_U16 nRegMsk, nPos;

    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            nRegMsk = 0x000f;
            nPos    = 0;
            break;
        case E_CHIP_AI_ADC_B:
            nRegMsk = 0x00f0;
            nPos    = 4;
            break;
        default:
            AUDIO_HAL_ERR(2808, "eAdc %d Fail !\n", eAdc);
            return -1;
    }

    if (nSel > 13)
    {
        AUDIO_HAL_ERR(2815, "eAdc %d nSel %d Fail !\n", eAdc, nSel);
        return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK5, 0x0c, nRegMsk, nSel << nPos);
    return 0;
}

int HalAudAtopSetAdcGain(CHIP_AI_ADC_e eAdc, MI_U16 nSel)
{
    MI_U16 nRegMsk, nPos;

    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            nRegMsk = 0x0003;
            nPos    = 0;
            break;
        case E_CHIP_AI_ADC_B:
            nRegMsk = 0x0030;
            nPos    = 4;
            break;
        default:
            AUDIO_HAL_ERR(2849, "eAdc %d Fail !\n", eAdc);
            return -1;
    }

    if (nSel > 3)
    {
        AUDIO_HAL_ERR(2856, "eAdc %d nSel %d Fail !\n", eAdc, nSel);
        return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK5, 0x10, nRegMsk, nSel << nPos);
    return 0;
}

int HalAudAtopSetAdcMux(CHIP_AI_ADC_e eAdc, CHIP_ADC_MUX_e eAdcMux)
{
    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            if (eAdcMux == E_CHIP_ADC_MUX_DIFFERENTIAL_MODE)
            {
                HalBachWriteReg(E_BACH_REG_BANK5, 0x0a, 0x0007, 0x0004);
            }
            else if (eAdcMux == E_CHIP_ADC_MUX_SINGLE_MODE)
            {
                HalBachWriteReg(E_BACH_REG_BANK5, 0x0a, 0x0007, 0x0003);
            }
            break;

        case E_CHIP_AI_ADC_B:
            if (eAdcMux == E_CHIP_ADC_MUX_DIFFERENTIAL_MODE)
            {
                HalBachWriteReg(E_BACH_REG_BANK5, 0x0a, 0x0070, 0x0040);
            }
            else if (eAdcMux == E_CHIP_ADC_MUX_SINGLE_MODE)
            {
                HalBachWriteReg(E_BACH_REG_BANK5, 0x0a, 0x0070, 0x0030);
            }
            break;

        default:
            AUDIO_HAL_ERR(2902, "eAdc %d Fail !\n", eAdc);
            return -1;
    }

    return 0;
}

int HalAudI2sSaveTdmWsPgm(AUDIO_TDM_e nTdm, MI_BOOL bEnable)
{
    long int *nI2sTdmWsPgm;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmWsPgm = &g_nI2sTdmWsPgm[E_AUDIO_TDM_RXA];
            break;
        case E_AUDIO_TDM_TXA:
            nI2sTdmWsPgm = &g_nI2sTdmWsPgm[E_AUDIO_TDM_TXA];
            break;
        default:
            AUDIO_HAL_ERR(2929, "nTdm  %d Fail !\n", nTdm);
            return -1;
    }

    *nI2sTdmWsPgm = bEnable;
    return 0;
}

long int *HalAudI2sGetTdmWsPgm(void)
{
    return g_nI2sTdmWsPgm;
}

long int *HalAudI2sGetTdmWsWidth(void)
{
    return g_nI2sTdmWsWidth;
}

int HalAudI2sSaveTdmWsInv(AUDIO_TDM_e nTdm, MI_BOOL bEnable)
{
    long int *nI2sTdmWsInv;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmWsInv = &g_nI2sTdmWsInv[E_AUDIO_TDM_RXA];
            break;
        case E_AUDIO_TDM_TXA:
            nI2sTdmWsInv = &g_nI2sTdmWsInv[E_AUDIO_TDM_TXA];
            break;
        default:
            AUDIO_HAL_ERR(2969, "nTdm  %d Fail !\n", nTdm);
            return -1;
    }

    *nI2sTdmWsInv = bEnable;
    return 0;
}

int HalAudI2sSaveTdmBckInv(AUDIO_TDM_e nTdm, MI_BOOL bEnable)
{
    long int *nI2sTdmBckInv;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmBckInv = &g_nI2sTdmBckInv[E_AUDIO_TDM_RXA];
            break;
        case E_AUDIO_TDM_TXA:
            nI2sTdmBckInv = &g_nI2sTdmBckInv[E_AUDIO_TDM_TXA];
            break;
        default:
            AUDIO_HAL_ERR(2999, "nTdm  %d Fail !\n", nTdm);
            return -1;
    }

    *nI2sTdmBckInv = bEnable;
    return 0;
}

int HalAudFrequencyOffsetMonitorControl(AUDIO_TDM_e nTdm, MI_BOOL bEnable)
{
    return 0;
}

int HalAudDmaSaveCache(int nDma, int nms)
{
    int nRate  = nms * 48000;
    int nHigh  = nms * 12 + 120;
    int nLow   = nms * 12 - 12;

    switch (nDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x62, 0xffff, nRate & 0xffff);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x64, 0xffff, (nRate >> 16) & 0xffff);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x0c, 0xffff, nHigh);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x0e, 0xffff, nLow);
            g_nDmaCache[nDma] = nms;
            break;

        default:
            AUDIO_HAL_ERR(3043, "Dma  %d Fail !\n", nDma);
            return -1;
    }

    return 0;
}

int HalAudDelayControl(int nDma, int open)
{
    switch (nDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x5a, 0x0040, 0x0040);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x60, 0x1000, 0x1000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0004, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x60, 0x0001, open);
            if (open)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x8000, 0x8000);
                HalBachWriteReg(E_BACH_REG_BANK1, 0x28, 0x8000, 0x8000);
            }
            else
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x8000, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0002, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK1, 0x28, 0x8000, 0x0000);
            }
            _UDelay(10);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0002, 0x0002);
            break;

        default:
            AUDIO_HAL_ERR(3088, "Dma  %d Fail !\n", nDma);
            return -1;
    }

    return 0;
}

int HalAudI2sSaveTdmShortFF(AUDIO_TDM_e nTdm, MI_U8 nCycle)
{
    long int *nI2sTdmShortFF;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmShortFF = &g_nI2sTdmShortFF[E_AUDIO_TDM_RXA];
            break;
        case E_AUDIO_TDM_TXA:
            nI2sTdmShortFF = &g_nI2sTdmShortFF[E_AUDIO_TDM_TXA];
            break;
        default:
            AUDIO_HAL_ERR(3114, "nTdm  %d Fail !\n", nTdm);
            return -1;
    }

    *nI2sTdmShortFF = nCycle;
    return 0;
}

long int *HalAudI2sGetTdmBckInv(void)
{
    return g_nI2sTdmBckInv;
}

long int *HalAudI2sGetTdmShortFF(void)
{
    return g_nI2sTdmShortFF;
}

long int *HalAudI2sGetFreOffset(void)
{
    return g_nI2sTdmFreMonitor;
}

long int HalAudI2sGetFreOffsetVal(void)
{
    return 0;
}

void HalAudGetAoSrcMixInfo(int nMixId, int *from, int *to)
{
    *from = g_MixerTab[nMixId].from;
    *to   = g_MixerTab[nMixId].to;
}

int HalAudGetAoPathInfo(int nAoId, MI_BOOL lsLeft, int *nMixId, int *nMuxId, MI_BOOL *nSrcUse, int *nDmaSampleRate, int *nCache, int *nWrPos, int *nSetCache)
{
    MI_U8 nAddr;

    switch (nAoId)
    {
        case E_CHIP_AIO_DMA_AI_A:
            nAddr = 0x66;
            break;
        case E_CHIP_AIO_DMA_AO_A:
            nAddr = 0x6c;
            break;
        default:
            AUDIO_HAL_ERR(3176, "get Aoid%d info Fail !\n", nAoId);
            return -1;
    }

    *nWrPos = HalBachReadReg(E_BACH_REG_BANK4, nAddr);

    if (nAoId == E_CHIP_AIO_DMA_AI_A)
    {
        *nCache    = HalBachReadReg(E_BACH_REG_BANK1, 0x00);
        *nSetCache = g_nDmaCache[nAoId];
    }

    if (lsLeft)
    {
        *nMixId  = g_AudDmaParam[nAoId].nLeftPath.nSrcMixerIndex;
        *nMuxId  = g_AudDmaParam[nAoId].nLeftPath.nSrcMuxIndex;
        *nSrcUse = g_AudDmaParam[nAoId].nLeftPath.nSrcUse;
    }
    else
    {
        *nMixId  = g_AudDmaParam[nAoId].nRightPath.nSrcMixerIndex;
        *nMuxId  = g_AudDmaParam[nAoId].nRightPath.nSrcMuxIndex;
        *nSrcUse = g_AudDmaParam[nAoId].nRightPath.nSrcUse;
    }

    *nDmaSampleRate = g_AudDmaParam[nAoId].nSampleRate;
    return 0;
}

long int *HalAudI2sGetTdmWsInv(void)
{
    return g_nI2sTdmWsInv;
}

long int *HalAudI2sGetTdmChSwap(void)
{
    return g_nI2sTdmChSwap;
}

int HalAudI2sSaveTdmWsWidth(AUDIO_TDM_e nTdm, MI_U8 nWsWidth)
{
    long int *nI2sTdmWsWidth;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmWsWidth = &g_nI2sTdmWsWidth[E_AUDIO_TDM_RXA];
            break;
        case E_AUDIO_TDM_TXA:
            nI2sTdmWsWidth = &g_nI2sTdmWsWidth[E_AUDIO_TDM_TXA];
            break;
        default:
            AUDIO_HAL_ERR(3239, "nTdm  %d Fail !\n", nTdm);
            return -1;
    }

    *nI2sTdmWsWidth = nWsWidth;
    return 0;
}

int HalAudI2sSetRxMode(MI_U8 mode)
{
    return 0;
}

int HalAudI2sSaveTdmChSwap(AUDIO_TDM_e nTdm, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8)
{
    long int *nI2sTdmChSwap;

    switch (nTdm)
    {
        case E_AUDIO_TDM_RXA:
            nI2sTdmChSwap = &g_nI2sTdmChSwap[E_AUDIO_TDM_RXA];
            break;
        case E_AUDIO_TDM_TXA:
            nI2sTdmChSwap = &g_nI2sTdmChSwap[E_AUDIO_TDM_TXA];
            break;
        default:
            AUDIO_HAL_ERR(3275, "nTdm  %d Fail !\n", nTdm);
            return -1;
    }

    *nI2sTdmChSwap = 0;
    if (nSwap_0_2)
    {
        *nI2sTdmChSwap |= 0x02;
    }
    if (nSwap_0_4)
    {
        *nI2sTdmChSwap |= 0x01;
    }
    if (nSwap_L_R)
    {
        *nI2sTdmChSwap |= 0x08;
    }
    if (nSwap_0_8)
    {
        *nI2sTdmChSwap |= 0x04;
    }

    return 0;
}

int HalAudI2sSaveTxTdmActiveSlot(MI_U16 nActiveSlot)
{
    g_nI2sTxTdmActiveSlot = nActiveSlot;
    return 0;
}

int HalAudI2sGetTxTdmActiveSlot(MI_U16 *nActiveSlot)
{
    *nActiveSlot = g_nI2sTxTdmActiveSlot;
    return 0;
}

int HalAudI2sSetTdmDetails(CHIP_AIO_I2S_e eAioI2s)
{
    g_aI2sCfg[eAioI2s].nShortFF = g_nI2sTdmShortFF[eAioI2s];
    g_aI2sCfg[eAioI2s].bWsInv   = g_nI2sTdmWsInv[eAioI2s];
    g_aI2sCfg[eAioI2s].bBckInv  = g_nI2sTdmBckInv[eAioI2s];
    g_aI2sCfg[eAioI2s].nPgm     = g_nI2sTdmWsPgm[eAioI2s];

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0a, 0x0080, g_nI2sTdmWsPgm[E_AUDIO_TDM_RXA] ? 0x0080 : 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0a, 0x0020, g_nI2sTdmWsInv[E_AUDIO_TDM_RXA] ? 0x0020 : 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0c, 0x03e0, g_nI2sTdmWsWidth[E_AUDIO_TDM_RXA] << 5);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0e, 0x000f, g_nI2sTdmChSwap[E_AUDIO_TDM_RXA]);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x2000, g_nI2sTdmBckInv[E_AUDIO_TDM_RXA] << 13);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0e, 0x0300, g_nI2sTdmShortFF[E_AUDIO_TDM_RXA] << 8);
            break;

        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x0080, g_nI2sTdmWsPgm[E_AUDIO_TDM_TXA] ? 0x0080 : 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x0020, g_nI2sTdmWsInv[E_AUDIO_TDM_TXA] ? 0x0020 : 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0c, 0x001f, g_nI2sTdmWsWidth[E_AUDIO_TDM_TXA]);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0e, 0x00f0, g_nI2sTdmChSwap[E_AUDIO_TDM_TXA] << 4);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x16, 0xffff, g_nI2sTxTdmActiveSlot);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x0200, g_nI2sTdmBckInv[E_AUDIO_TDM_TXA] << 9);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0e, 0x0c00, g_nI2sTdmShortFF[E_AUDIO_TDM_TXA] << 10);
            break;

        default:
            AUDIO_HAL_ERR(3364, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    return 0;
}

int HalAudI2sSetRate(CHIP_AIO_I2S_e eAioI2s, AudRate_e eRate)
{
    MI_U32 nNfValue;

    g_aI2sCfg[eAioI2s].eRate = eRate;
    nNfValue = _HalAudBckCalculate(eRate, g_aI2sCfg[eAioI2s].enI2sWidth, g_aI2sCfg[eAioI2s].nChannelNum);
    return _HalAudI2sSetBck(eAioI2s, nNfValue);
}

int HalAudI2sSetClkRef(CHIP_AIO_I2S_e eAioI2s, AudI2sClkRef_e eI2sClkRef)
{
    MI_U16 nSel;

    switch (eI2sClkRef)
    {
        case E_AUD_I2S_CLK_REF_DMIC:
            nSel = 0;
            break;
        case E_AUD_I2S_CLK_REF_ADC:
            nSel = 1;
            break;
        case E_AUD_I2S_CLK_REF_I2S_TDM_RX:
            nSel = 2;
            break;
        case E_AUD_I2S_CLK_REF_SRC:
            nSel = 3;
            break;
        default:
            AUDIO_HAL_ERR(3415, "eAioI2s %d eI2sClkRef %d Fail !\n", eAioI2s, eI2sClkRef);
            return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0x0003, nSel);
    return 0;
}

int HalAudI2sSetTdmMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMode_e enI2sMode)
{
    g_aI2sCfg[eAioI2s].enI2sMode = enI2sMode;
    return 0;
}

int HalAudI2sSetMsMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMsMode_e eMsMode)
{
    MI_U16 nSel;

    switch (eMsMode)
    {
        case E_AUD_I2S_MSMODE_MASTER:
            nSel = 1;
            break;
        case E_AUD_I2S_MSMODE_SLAVE:
            nSel = 0;
            break;
        default:
            AUDIO_HAL_ERR(3451, "eMsMode %d Fail !\n", eMsMode);
            return -1;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0a, 0x4000, nSel ? 0x4000 : 0x0000);
            break;
        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x4000, nSel ? 0x4000 : 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x0010, nSel ? 0x0000 : 0x0010);
            break;
        default:
            AUDIO_HAL_ERR(3469, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    g_aI2sCfg[eAioI2s].eMsMode = eMsMode;
    return 0;
}

int HalAudI2sSetFmt(CHIP_AIO_I2S_e eAioI2s, AudI2sFmt_e enI2sFmt)
{
    MI_U16 nSel;

    switch (enI2sFmt)
    {
        case E_AUD_I2S_FMT_I2S:
            nSel = 0;
            break;
        case E_AUD_I2S_FMT_LEFT_JUSTIFY:
            nSel = 1;
            break;
        default:
            AUDIO_HAL_ERR(3496, "enI2sFmt %d Fail !\n", enI2sFmt);
            return -1;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0a, 0x0040, nSel ? 0x0040 : 0x0000);
            break;
        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x0040, nSel ? 0x0040 : 0x0000);
            break;
        default:
            AUDIO_HAL_ERR(3510, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    g_aI2sCfg[eAioI2s].eFormat = enI2sFmt;
    return 0;
}

int HalAudI2sSetWidth(CHIP_AIO_I2S_e eAioI2s, AudBitWidth_e enI2sWidth)
{
    MI_U16 nSel;

    switch (enI2sWidth)
    {
        case E_AUD_BITWIDTH_16:
            nSel = 0;
            break;
        case E_AUD_BITWIDTH_32:
            nSel = 1;
            break;
        default:
            AUDIO_HAL_ERR(3537, "enI2sWidth %d Fail !\n", enI2sWidth);
            return -1;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0a, 0x0200, nSel ? 0x0200 : 0x0000);
            break;
        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x0200, nSel ? 0x0200 : 0x0000);
            break;
        default:
            AUDIO_HAL_ERR(3553, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    g_aI2sCfg[eAioI2s].enI2sWidth = enI2sWidth;
    return 0;
}

int HalAudI2sSetChannel(CHIP_AIO_I2S_e eAioI2s, MI_U16 nChannel)
{
    MI_U16 nSel = 0;

    if (eAioI2s == E_CHIP_AIO_I2S_RX_A || eAioI2s == E_CHIP_AIO_I2S_TX_A)
    {
        switch (nChannel)
        {
            case 1:
                nSel = 4;
                break;
            case 2:
                nSel = 0;
                break;
            case 4:
                nSel = 1;
                break;
            case 8:
                nSel = 2;
                break;
            default:
                AUDIO_HAL_ERR(3589, "nChannel %d Fail !\n", nChannel);
                return -1;
        }
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0a, 0x1c00, nSel << 10);
            break;
        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x0100, (nSel & 0x1) << 8);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x2000, ((nSel & 0x2) >> 1) << 13);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x8000, ((nSel & 0x4) >> 2) << 15);
            break;
        default:
            AUDIO_HAL_ERR(3611, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    g_aI2sCfg[eAioI2s].nChannelNum = nChannel;
    return 0;
}

int HalAudI2sSetWireMode(CHIP_AIO_I2S_e eAioI2s, AudWireMode_e eWireMode)
{
    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_TX_A:
            switch (eWireMode)
            {
                case E_AUD_I2S_WIRE_4:
                    HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x1000, 0x1000);
                    break;
                case E_AUD_I2S_WIRE_6:
                    HalBachWriteReg(E_BACH_REG_BANK2, 0x14, 0x1000, 0x0000);
                    break;
                default:
                    AUDIO_HAL_ERR(3639, "eAioI2s %d eWireMode %d Fail !\n", eAioI2s, eWireMode);
                    return -1;
            }
            g_aI2sCfg[eAioI2s].eWireMode = eWireMode;
            break;

        default:
            g_aI2sCfg[eAioI2s].eWireMode = E_AUD_I2S_WIRE_NULL;
            break;
    }

    return 0;
}

int HalAudI2sSetTdmSlotConfig(CHIP_AIO_I2S_e eAioI2s, MI_U16 nSlotMsk, AudTdmChnMap_e eMap)
{
    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            break;
        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x16, 0xffff, nSlotMsk);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x16, 0x00f0, eMap << 4);
            break;
        default:
            AUDIO_HAL_ERR(3673, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    return 0;
}

int HalAudI2sEnableNoneInput(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
{
    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0c, 0x1c00, 0x1400);
            break;
        default:
            AUDIO_HAL_ERR(3694, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    return 0;
}

int HalAudI2sEnableMck(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
{
    if (bEn == TRUE && g_aI2sCfg[eAioI2s].eMck == E_AUD_I2S_MCK_NULL)
    {
        return 0;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            g_bI2MckActive[E_CHIP_AIO_I2S_RX_A] = TRUE;
            break;
        case E_CHIP_AIO_I2S_TX_A:
            g_bI2MckActive[E_CHIP_AIO_I2S_TX_A] = TRUE;
            break;
        default:
            AUDIO_HAL_ERR(3727, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    if (bEn)
    {
        HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x0010, 0x0010);
        HalBachWriteReg(E_BACH_REG_BANK4, 0x4c, 0x0015, 0x0015);
    }
    else
    {
        g_bI2MckActive[eAioI2s] = FALSE;
        if (!g_bI2MckActive[E_CHIP_AIO_I2S_RX_A] && !g_bI2MckActive[E_CHIP_AIO_I2S_TX_A])
        {
            HalBachWriteReg(E_BACH_REG_BANK4, 0x4c, 0x0015, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x0010, 0x0000);
        }
    }

    return 0;
}

int HalAudI2sSetMck(CHIP_AIO_I2S_e eAioI2s, AudI2sMck_e eMck)
{
    int ret;

    if (eMck > E_AUD_I2S_MCK_48M)
    {
        AUDIO_HAL_ERR(3770, "eAioI2s %d eMck %d Fail !\n", eAioI2s, eMck);
        return -1;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
        case E_CHIP_AIO_I2S_TX_A:
            break;
        default:
            AUDIO_HAL_ERR(3781, "eAioI2s %d eMck %d Fail !\n", eAioI2s, eMck);
            return -1;
    }

    if (eMck == E_AUD_I2S_MCK_24M)
    {
        HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x00c0, 0x0040);
    }
    else if (eMck == E_AUD_I2S_MCK_48M)
    {
        HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x00c0, 0x0000);
    }
    else
    {
        HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x00c0, 0x0080);
        ret = _HalAudMckCalculate(eAioI2s, eMck);
        if (ret != 0)
        {
            AUDIO_HAL_ERR(3798, "eAioI2s %d eMck %d Fail !\n", eAioI2s, eMck);
            return -1;
        }
    }

    g_aI2sCfg[eAioI2s].eMck = eMck;
    return 0;
}

int HalAudI2sDynamicChSwap(CHIP_AIO_I2S_e eAioI2s, MI_U8 nSwap_0_2, MI_U8 nSwap_0_4, MI_U8 nSwap_L_R, MI_U8 nSwap_0_8)
{
    long int *nI2sTdmChSwap;
    MI_U16    nRegMsk;
    MI_U16    nPos;

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            nI2sTdmChSwap = &g_nI2sTdmChSwap[E_AUDIO_TDM_RXA];
            nRegMsk       = 0x000f;
            nPos          = 0;
            break;
        case E_CHIP_AIO_I2S_TX_A:
            nI2sTdmChSwap = &g_nI2sTdmChSwap[E_AUDIO_TDM_TXA];
            nRegMsk       = 0x00f0;
            nPos          = 4;
            break;
        default:
            AUDIO_HAL_ERR(3840, "eAioI2s %d Fail !\n", eAioI2s);
            return -1;
    }

    *nI2sTdmChSwap = 0;
    if (nSwap_0_2)
    {
        *nI2sTdmChSwap |= 0x02;
    }
    if (nSwap_0_4)
    {
        *nI2sTdmChSwap |= 0x01;
    }
    if (nSwap_L_R)
    {
        *nI2sTdmChSwap |= 0x08;
    }
    if (nSwap_0_8)
    {
        *nI2sTdmChSwap |= 0x04;
    }

    HalBachWriteReg(E_BACH_REG_BANK2, 0x0e, nRegMsk, *nI2sTdmChSwap << nPos);
    return 0;
}

MI_BOOL HalAudSetHpf(AudHpfDev_e eHfpDev, MI_U8 level)
{
    switch (eHfpDev)
    {
        case E_AUD_HPF_ADC1:
            DtsAdc1HpfLevel = level;
            break;
        case E_AUD_HPF_DMIC:
            DtsDmicHpfLevel = level;
            break;
        default:
            CamOsPrintf("[AUDIO HAL]Function - %s # %d - hpfdev = %d, max = %d, error !] \n", __func__, 3886, eHfpDev, E_AUD_HPF_DEV_NUM - 1);
            return FALSE;
    }

    return TRUE;
}

int HalAudI2sOpenClkGate(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
{
    g_aI2sCfg[eAioI2s].bIsActive = bEn;

    if (bEn)
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x1000, 0x1000);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x0100, 0x0100);
                break;
            default:
                AUDIO_HAL_ERR(3909, "eAioI2s %d Fail !\n", eAioI2s);
                return -1;
        }
    }
    else
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x1000, 0x0000);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x26, 0x0100, 0x0000);
                break;
            default:
                AUDIO_HAL_ERR(3927, "eAioI2s %d Fail !\n", eAioI2s);
                return -1;
        }
    }

    return 0;
}

int HalAudI2sEnableBck(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
{
    if (bEn)
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK4, 0x40, 0x0011, 0x0011);
                HalBachWriteReg(E_BACH_REG_BANK4, 0x40, 0x0015, 0x0015);
                HalBachWriteReg(E_BACH_REG_BANK4, 0x40, 0x0015, 0x0011);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                HalBachWriteReg(E_BACH_REG_BANK4, 0x46, 0x0011, 0x0011);
                HalBachWriteReg(E_BACH_REG_BANK4, 0x46, 0x0015, 0x0015);
                HalBachWriteReg(E_BACH_REG_BANK4, 0x46, 0x0015, 0x0011);
                break;
            default:
                AUDIO_HAL_ERR(3965, "eAioI2s %d Fail !\n", eAioI2s);
                return -1;
        }
    }
    else
    {
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                HalBachWriteReg(E_BACH_REG_BANK4, 0x40, 0x0011, 0x0000);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                HalBachWriteReg(E_BACH_REG_BANK4, 0x46, 0x0011, 0x0000);
                break;
            default:
                AUDIO_HAL_ERR(3981, "eAioI2s %d Fail !\n", eAioI2s);
                return -1;
        }
    }

    return 0;
}

int HalAudDmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            _HalAudKeepDpgaGainCompatible(eRate);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            g_AudDmaParam[eAioDma].nSampleRate = eRate;
            break;
        default:
            AUDIO_HAL_ERR(4011, "eAioDma %d eRate %d Fail !\n", eAioDma, eRate);
            return -1;
    }

    return 0;
}

int HalAudSetBachPLL(AudI2sMck_e eMck, AudRate_e eRate, AudBitWidth_e eI2sWidth, int nChannelNum)
{
    int    ret;
    MI_U32 rate;
    MI_U32 width;

    if (eMck == E_AUD_I2S_MCK_NULL)
    {
        switch (eRate)
        {
            case E_AUD_RATE_192K:
                rate = 192000;
                break;
            case E_AUD_RATE_96K:
                rate = 96000;
                break;
            case E_AUD_RATE_48K:
                rate = 48000;
                break;
            case E_AUD_RATE_44K:
                rate = 44100;
                break;
            case E_AUD_RATE_32K:
                rate = 32000;
                break;
            case E_AUD_RATE_16K:
                rate = 16000;
                break;
            case E_AUD_RATE_8K:
                rate = 8000;
                break;
            default:
                AUDIO_HAL_ERR(4051, "eRate %d Fail !\n", eRate);
                return -1;
        }

        width = (eI2sWidth == E_AUD_BITWIDTH_16) ? 16 : 32;
        if (rate * nChannelNum * width < 3072000)
        {
            return 0;
        }
    }

    if (!g_nClk384mIsEn)
    {
        ret = _HalAudClkEnable(1, -1, TRUE, -1);
        if (ret != 0)
        {
            CamOsPrintf("[AUDIO HAL][AUDIO HAL]Enable Audio CLK 384M Fail!\n");
            return -1;
        }
        g_nClk384mIsEn = 1;
    }

    return 0;
}

int HalAudDmaReset(CHIP_AIO_DMA_e eAioDma)
{
    _MSleep(4);
    return _HalAudDmaReInit(eAioDma);
}

int HalAudDmaEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEnable)
{
    int i;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            if (bEnable)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0002, 0x0002);
                _UDelay(10);
                HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x8000, 0x8000);
            }
            else
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x8000, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0002, 0x0000);
            }
            break;

        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x28, 0x8000, bEnable ? 0x8000 : 0x0000);
            break;

        default:
            AUDIO_HAL_ERR(4119, "eAioDma %d bEnable %d Fail !\n", eAioDma, bEnable);
            return -1;
    }

    g_bDmaStatus[eAioDma] = bEnable;

    for (i = 0; i < E_CHIP_AIO_DMA_TOTAL; i++)
    {
        if (g_bDmaStatus[i] == TRUE)
        {
            break;
        }
    }

    if (i == E_CHIP_AIO_DMA_TOTAL)
    {
        _HalAudAuReset();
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

int HalAudDmaIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bDatatrigger, MI_BOOL bDataboundary)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HalAudDmaWrIntEnable(eAioDma, bDatatrigger, bDataboundary);
    }
    else
    {
        ret = _HalAudDmaRdIntEnable(eAioDma, bDatatrigger, bDataboundary);
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(4170, "eAioDma %d bDatatrigger %d bDataboundary %d Fail !\n", eAioDma, bDatatrigger, bDataboundary);
        return -1;
    }

    return 0;
}

int HalAudDmaIntLocalEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bLocalfifo)
{
    MI_U16 nBit;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            nBit = 0x0002;
            break;
        case E_CHIP_AIO_DMA_AI_A:
            nBit = 0x0008;
            break;
        default:
            AUDIO_HAL_ERR(4201, "eAioDma %d bEnable %d Fail !\n", eAioDma, bLocalfifo);
            return -1;
    }

    if (bLocalfifo)
    {
        HalBachWriteReg(E_BACH_REG_BANK1, 0x56, nBit, nBit);
    }
    else
    {
        HalBachWriteReg(E_BACH_REG_BANK1, 0x56, nBit, 0x0000);
    }

    return 0;
}

int HalAudDmaGetInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bDatatrigger, MI_BOOL *bDataboundary)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HalAudDmaGetWrInt(eAioDma, bDatatrigger, bDataboundary);
    }
    else
    {
        ret = _HalAudDmaGetRdInt(eAioDma, bDatatrigger, bDataboundary);
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(4235, "eAioDma %d Fail !\n", eAioDma);
        return -1;
    }

    return 0;
}

int HalAudDmaClearInt(CHIP_AIO_DMA_e eAioDma)
{
    MI_U16 nRetry;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0100, 0x0100);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0100, 0x0000);
            break;

        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0200, 0x0200);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0200, 0x0000);
            break;

        default:
            AUDIO_HAL_ERR(4265, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    nRetry = 20;
    while (nRetry)
    {
        if (!(HalBachReadReg(E_BACH_REG_BANK1, 0x16) & 0x0100))
        {
            return 0;
        }
        nRetry--;
        HalBachWriteReg(E_BACH_REG_BANK1, 0x16, 0x0100, 0x0000);
    }

    CamOsPrintf("[AUDIO HAL]eAioDma = %d, clear interrupt fail ! \n", eAioDma);
    return 0;
}

int HalAudDmaGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbDatatrigger, MI_BOOL *pbDataboundary, MI_BOOL *pbLocalData)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HalAudDmaWrGetFlags(eAioDma, pbDatatrigger, pbDataboundary, pbLocalData);
    }
    else
    {
        ret = _HalAudDmaRdGetFlags(eAioDma, pbDatatrigger, pbDataboundary, pbLocalData);
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(4308, "eAioDma %d Fail !\n", eAioDma);
        return -1;
    }

    return 0;
}

int HalAudDmaThdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL Enable)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HalAudDmaWrThdIntEnable(eAioDma, Enable);
    }
    else
    {
        ret = _HalAudDmaRdThdIntEnable(eAioDma, Enable);
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(4334, "eAioDma %d Fail !\n", eAioDma);
        return -1;
    }

    return 0;
}

int HalAudDmaThdValue(CHIP_AIO_DMA_e eAioDma, MI_U16 PeriodSize)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HalAudDmaWrThdValue(eAioDma, PeriodSize);
    }
    else
    {
        ret = _HalAudDmaRdThdValue(eAioDma, PeriodSize);
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(4359, "eAioDma %d Fail !\n", eAioDma);
        return -1;
    }

    return 0;
}

int HalAudDmaGetThdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bEnable)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HalAudDmaWrGetThdInt(eAioDma, bEnable);
    }
    else
    {
        ret = _HalAudDmaRdGetThdInt(eAioDma, bEnable);
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(4385, "eAioDma %d Fail !\n", eAioDma);
        return -1;
    }

    return 0;
}

int HalAudDmaGetThdFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bflag)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HalAudDmaWrGetThdFlags(eAioDma, bflag);
    }
    else
    {
        ret = _HalAudDmaRdGetThdFlags(eAioDma, bflag);
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(4411, "eAioDma %d Fail !\n", eAioDma);
        return -1;
    }

    if (*bflag == TRUE)
    {
        g_AudDmaParam[eAioDma].u32PeriodIrqCnt = (g_AudDmaParam[eAioDma].u32PeriodIrqCnt == 0xFFFFFFFF) ? 0 : g_AudDmaParam[eAioDma].u32PeriodIrqCnt + 1;
    }

    return 0;
}

int HalAudDmaThdIntClr(CHIP_AIO_DMA_e eAioDma)
{
    int ret;

    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        ret = _HalAudDmaWrThdIntClr(eAioDma);
    }
    else
    {
        ret = _HalAudDmaRdThdIntClr(eAioDma);
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(4441, "eAioDma %d Fail !\n", eAioDma);
        return -1;
    }

    return 0;
}

MI_U32 HalAudDmaGetLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    MI_U32 nLevelCnt;

    nLevelCnt = _HalAudDmaGetRawMiuUnitLevelCnt(eAioDma);
    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        nLevelCnt = (nLevelCnt < 4) ? 0 : nLevelCnt - 4;
    }

    return nLevelCnt * 16;
}

MI_U32 HalAudDmaGetRawLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    MI_U32 nLevelCnt;

    nLevelCnt = _HalAudDmaGetRawMiuUnitLevelCnt(eAioDma);
    return nLevelCnt * 16;
}

MI_U32 HalAudDmaTrigLevelCnt(CHIP_AIO_DMA_e eAioDma, MI_U32 nDataSize)
{
    MI_U16 nConfigValue;

    nConfigValue = nDataSize / 16;
    if (nConfigValue == 0)
    {
        return 0;
    }

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x2e, 0xffff, nConfigValue);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x28, 0x2000, 0x2000);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x1e, 0xffff, nConfigValue);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x2000, 0x2000);
            break;

        default:
            AUDIO_HAL_ERR(4505, "eAioDma %d Fail !\n", eAioDma);
            return 0;
    }

    return nConfigValue * 16;
}

MI_BOOL HalAudAdjustLevelCount(CHIP_AIO_DMA_e eAioDma, long int ApplPtr, u32 tBufSize)
{
    return TRUE;
}

int HalAudDmaSetPhyAddr(CHIP_AIO_DMA_e eAioDma, MI_U64 nBufAddrOffset, MI_U32 nBufSize)
{
    MI_U64 nMiuAddr;
    MI_U16 nMiuSize;

    if (nBufSize >= 0x100000)
    {
        AUDIO_HAL_ERR(4525, "eAioDma %d, BufSize %d BufSize overflow ! Fail !] \n", eAioDma, nBufSize);
        return -1;
    }

    if (nBufSize % 16)
    {
        AUDIO_HAL_ERR(4532, "eAioDma %d, BufSize %d Buf size must be multiple of MIU_WORD_BYTE_SIZE ! Fail !] \n", eAioDma, nBufSize);
        return -1;
    }

    if (nBufAddrOffset & 0xf)
    {
        AUDIO_HAL_ERR(4539, "eAioDma %d, nBufAddrOffset %lld Buf addr must be multiple of MIU_WORD_BYTE_SIZE ! Fail !] \n", eAioDma, nBufAddrOffset);
        return -1;
    }

    nMiuAddr = nBufAddrOffset >> 4;
    nMiuSize = nBufSize / 16;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x28, 0x0fff, nMiuAddr & 0xfff);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x2a, 0xffff, (nMiuAddr >> 12) & 0xffff);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x8a, 0x00f0, (nMiuAddr >> 28) << 4);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x2c, 0xffff, nMiuSize);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x18, 0x0fff, nMiuAddr & 0xfff);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x1a, 0xffff, (nMiuAddr >> 12) & 0xffff);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x8a, 0x000f, nMiuAddr >> 28);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x1c, 0xffff, nMiuSize);
            break;

        default:
            AUDIO_HAL_ERR(4576, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

int HalAudDmaAiSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nOverrunTh)
{
    MI_U16 nConfigValue;

    if (nOverrunTh < 16 || nOverrunTh > 0xffff * 16)
    {
        AUDIO_HAL_ERR(4594, "eAioDma %d nOverrunTh %d Fail !\n", eAioDma, nOverrunTh);
        return -1;
    }

    nConfigValue = nOverrunTh / 16;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x30, 0xffff, nConfigValue);
            break;

        default:
            AUDIO_HAL_ERR(4606, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

int HalAudDmaAoSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nUnderrunTh)
{
    MI_U16 nConfigValue;

    if (nUnderrunTh < 16 || nUnderrunTh > 0xffff * 16)
    {
        AUDIO_HAL_ERR(4624, "eAioDma %d nUnderrunTh %d Fail !\n", eAioDma, nUnderrunTh);
        return -1;
    }

    nConfigValue = nUnderrunTh / 16;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x32, 0xffff, nConfigValue);
            break;

        default:
            AUDIO_HAL_ERR(4636, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

int HalAudAiSetClkRefAndMch(AI_ATTACH_t *aiAttach)
{
    int            i;
    int            ret;
    MHAL_AI_Dma_e  aiDma;
    MHAL_AI_IF_e   aiIf;
    EN_CHIP_AI_MCH eMchSet;
    MI_U16         nChNum     = 0;
    AudMchClkRef_e eMchClkRef = E_AUD_MCH_CLK_REF_NONE;
    AudMchSel_e    mchSel[8]  = {E_AUD_MCH_SEL_NULL};

    aiDma = aiAttach->enAiDma;
    switch (aiDma)
    {
        case E_MHAL_AI_DMA_A:
            eMchSet = E_CHIP_AI_MCH_A;
            break;
        default:
            AUDIO_HAL_ERR(4671, "aiDma %d Fail !\n", aiDma);
            return -1;
    }

    for (i = 0; i < 8; i++)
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
            case E_MHAL_AI_IF_ECHO_A_0_1:
                mchSel[i] = E_AUD_MCH_SEL_SRC01;
                if (eMchClkRef != E_AUD_MCH_CLK_REF_I2S_TDM_RX)
                {
                    eMchClkRef = E_AUD_MCH_CLK_REF_SRC;
                }
                break;
            case E_MHAL_AI_IF_I2S_RX_A_0_1:
                mchSel[i]  = E_AUD_MCH_SEL_I2S_A_RX01;
                eMchClkRef = E_AUD_MCH_CLK_REF_I2S_TDM_RX;
                break;
            case E_MHAL_AI_IF_I2S_RX_A_2_3:
                mchSel[i]  = E_AUD_MCH_SEL_I2S_A_RX23;
                eMchClkRef = E_AUD_MCH_CLK_REF_I2S_TDM_RX;
                break;
            case E_MHAL_AI_IF_I2S_RX_A_4_5:
                mchSel[i]  = E_AUD_MCH_SEL_I2S_A_RX45;
                eMchClkRef = E_AUD_MCH_CLK_REF_I2S_TDM_RX;
                break;
            case E_MHAL_AI_IF_I2S_RX_A_6_7:
                mchSel[i]  = E_AUD_MCH_SEL_I2S_A_RX67;
                eMchClkRef = E_AUD_MCH_CLK_REF_I2S_TDM_RX;
                break;
            default:
                AUDIO_HAL_ERR(4751, "aiIf %d Fail !\n", aiIf);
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
    else if (nChNum <= 8)
    {
        nChNum = 8;
    }
    else
    {
        nChNum = 16;
    }

    ret = _HalAudDmaWrConfigMchCore(eMchSet, nChNum, eMchClkRef, mchSel);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(4783, "aiDma %d Fail !\n", aiDma);
        return -1;
    }

    return 0;
}

int HalAudAoSetClkRef(AO_ATTACH_t *aoAttach)
{
    int           i;
    MHAL_AO_Dma_e aoDma;
    AudAoClkRef_e eAoClkRef = E_AUD_AO_CLK_REF_NONE;
    AudRate_e     eRate     = E_AUD_RATE_48K;

    aoDma = aoAttach->enAoDma;
    switch (aoDma)
    {
        case E_MHAL_AO_DMA_A:
            eAoClkRef = E_AUD_AO_CLK_REF_A;
            eRate     = g_AudDmaParam[E_CHIP_AIO_DMA_AO_A].nSampleRate;
            break;
        case E_MHAL_AO_DMA_DIRECT_A:
            eAoClkRef = E_AUD_AO_CLK_REF_A;
            break;
        default:
            break;
    }

    for (i = 0; i < 2; i++)
    {
        if (aoAttach->eAoIf[i] & (E_MHAL_AO_IF_I2S_TX_A_0 | E_MHAL_AO_IF_I2S_TX_A_1))
        {
            eAoClkRef = E_AUD_AO_CLK_REF_I2S_TDM_TX_A;
        }
    }

    switch (aoDma)
    {
        case E_MHAL_AO_DMA_A:
            if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_A)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0x000c, 0x0004);
                HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0x0040, 0x0000);
            }
            else if (eAoClkRef == E_AUD_AO_CLK_REF_A)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0x000c, 0x0000);
            }
            break;
        case E_MHAL_AO_DMA_DIRECT_A:
            break;
        default:
            AUDIO_HAL_ERR(4853, "aoDma %d Fail !\n", aoDma);
            return -1;
    }

    _HalAudSetSrcSampleRate(eAoClkRef, eRate);
    return 0;
}

int HalAudAoSetChannelMode(CHIP_AIO_DMA_e eAioDma, MI_BOOL bIsOnlyEvenCh, AudAoChMode_e enChMode)
{
    if (bIsOnlyEvenCh)
    {
        return _HalAudMonoDmaSelChannel(eAioDma, enChMode);
    }
    else
    {
        return _HalAudStereoDmaSelChannel(eAioDma, enChMode);
    }
}

int HalAudConfigSrcInputClock(AudRate_e nRate)
{
    switch (nRate)
    {
        case E_AUD_RATE_8K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0000);
            break;
        case E_AUD_RATE_11K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0010);
            break;
        case E_AUD_RATE_12K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0020);
            break;
        case E_AUD_RATE_16K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0030);
            break;
        case E_AUD_RATE_22K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0040);
            break;
        case E_AUD_RATE_24K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0050);
            break;
        case E_AUD_RATE_32K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0060);
            break;
        case E_AUD_RATE_44K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0070);
            break;
        case E_AUD_RATE_48K:
            HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x00f0, 0x0080);
            break;
        default:
            AUDIO_HAL_ERR(4923, "eRate %d Fail !\n", nRate);
            return -1;
    }

    return 0;
}

int HalAudAoSetClkUnRef(AO_ATTACH_t *aoAttach)
{
    int           i;
    MHAL_AO_Dma_e aoDma;
    AudAoClkRef_e eAoClkRef = E_AUD_AO_CLK_REF_A;

    aoDma = aoAttach->enAoDma;

    for (i = 0; i < 2; i++)
    {
        if (aoAttach->eAoIf[i] & (E_MHAL_AO_IF_I2S_TX_A_0 | E_MHAL_AO_IF_I2S_TX_A_1))
        {
            eAoClkRef = E_AUD_AO_CLK_REF_I2S_TDM_TX_A;
        }
    }

    if (eAoClkRef == E_AUD_AO_CLK_REF_I2S_TDM_TX_A)
    {
        switch (aoDma)
        {
            case E_MHAL_AO_DMA_A:
                HalBachWriteReg(E_BACH_REG_BANK1, 0x9a, 0x000c, 0x0000);
                break;
            case E_MHAL_AO_DMA_DIRECT_A:
            case E_MHAL_AO_DMA_DIRECT_B:
                break;
            default:
                AUDIO_HAL_ERR(4971, "aoDma %d Fail !\n", aoDma);
                return -1;
        }
    }

    return 0;
}

int HalAudDmaMonoEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEn, MI_BOOL bMonoCopyEn)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x88, 0x4000, bEn ? 0x4000 : 0x0000);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            nConfigValue = bEn ? 0x8000 : 0x0000;
            nConfigValue |= bMonoCopyEn ? 0x2000 : 0x0000;
            HalBachWriteReg(E_BACH_REG_BANK1, 0x88, 0xa000, nConfigValue);
            break;

        default:
            AUDIO_HAL_ERR(5009, "eAioDma %d Fail !\n", eAioDma);
            return -1;
    }

    return 0;
}

int HalAudDpgaCtrl(EN_CHIP_DPGA eDpga, MI_BOOL bEnable, MI_BOOL bMute, MI_BOOL bFade)
{
    MI_U8  nAddr;
    MI_U16 nConfigValue;

    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            nAddr = 0xe4;
            break;
        case E_CHIP_DPGA_C:
            nAddr = 0x70;
            break;
        case E_CHIP_DPGA_E:
            nAddr = 0x60;
            break;
        case E_CHIP_DPGA_G:
            nAddr = 0x02;
            break;
        case E_CHIP_DPGA_J:
            nAddr = 0x80;
            break;
        default:
            AUDIO_HAL_ERR(5055, "eDpga %d Fail !\n", eDpga);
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

    HalBachWriteReg(E_BACH_REG_BANK2, nAddr, 0x0007, nConfigValue);
    HalBachWriteReg(E_BACH_REG_BANK2, nAddr + 2, 0x0007, 0x0006);
    return 0;
}

int HalAudDpgaSetGain(EN_CHIP_DPGA eDpga, MI_S16 gain, MI_S8 ch)
{
    int    ret;
    MI_U8  nAddr;
    MI_U16 nGainIdx;

    ret = _HalAudDpgaCalGain(gain, &nGainIdx);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(5098, "eDpga %d Fail !\n", eDpga);
        return -1;
    }

    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            if (ch == 0)
            {
                nAddr = 0xe4;
            }
            else if (ch == 1)
            {
                nAddr = 0xe6;
            }
            else
            {
                AUDIO_HAL_ERR(5119, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                return -1;
            }
            break;
        case E_CHIP_DPGA_C:
            if (ch == 0)
            {
                nAddr = 0x70;
            }
            else if (ch == 1)
            {
                nAddr = 0x72;
            }
            else
            {
                AUDIO_HAL_ERR(5138, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                return -1;
            }
            break;
        case E_CHIP_DPGA_E:
            if (ch == 0)
            {
                nAddr = 0x60;
            }
            else if (ch == 1)
            {
                nAddr = 0x62;
            }
            else
            {
                AUDIO_HAL_ERR(5157, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                return -1;
            }
            break;
        case E_CHIP_DPGA_G:
            if (ch == 0)
            {
                nAddr = 0x02;
            }
            else if (ch == 1)
            {
                nAddr = 0x04;
            }
            else
            {
                AUDIO_HAL_ERR(5176, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                return -1;
            }
            break;
        case E_CHIP_DPGA_J:
            if (ch == 0)
            {
                nAddr = 0x80;
            }
            else if (ch == 1)
            {
                nAddr = 0x82;
            }
            else
            {
                AUDIO_HAL_ERR(5195, "eDpga %d ch = %d Fail !\n", eDpga, ch);
                return -1;
            }
            break;
        default:
            AUDIO_HAL_ERR(5201, "eDpga %d Fail !\n", eDpga);
            return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK2, nAddr, 0x3ff0, nGainIdx << 4);
    return 0;
}

int HalAudDpgaSetGainOffset(EN_CHIP_DPGA eDpga, MI_S8 gainRegValue, MI_S8 ch)
{
    MI_U8  nAddr;
    MI_U8  nGainOffset;
    MI_U16 nRegMsk;
    MI_U16 nPos;

    if (gainRegValue > 63)
    {
        gainRegValue = 63;
    }
    if (gainRegValue < -64)
    {
        gainRegValue = -64;
    }
    nGainOffset = gainRegValue;

    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            nAddr = 0xe8;
            break;
        case E_CHIP_DPGA_C:
            nAddr = 0x74;
            break;
        case E_CHIP_DPGA_E:
            nAddr = 0x64;
            break;
        case E_CHIP_DPGA_G:
            nAddr = 0xe8;
            break;
        case E_CHIP_DPGA_J:
            nAddr = 0x06;
            break;
        default:
            AUDIO_HAL_ERR(5281, "eDpga %d Fail !\n", eDpga);
            return -1;
    }

    if (ch == 0)
    {
        nRegMsk = 0x007f;
        nPos    = 0;
    }
    else if (ch == 1)
    {
        nRegMsk = 0x7f00;
        nPos    = 8;
    }
    else
    {
        AUDIO_HAL_ERR(5297, "eDpga %d ch = %d Fail !\n", eDpga, ch);
        return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK2, nAddr, nRegMsk, nGainOffset << nPos);
    return 0;
}

int HalAudDpgaSetGainFading(EN_CHIP_DPGA eDpga, MI_U8 nFading, MI_S8 ch)
{
    MI_U8  nAddr;
    MI_U16 nValue;
    MI_U8  nFadingEn, nFadingValue;

    if (nFading > 7)
    {
        AUDIO_HAL_ERR(5320, "eDpga %d nFading %d ch = %d Fail !\n", eDpga, nFading, ch);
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
            nAddr = 0xe6;
            break;
        case E_CHIP_DPGA_G:
            nAddr = 0x04;
            break;
        case E_CHIP_DPGA_C:
        case E_CHIP_DPGA_E:
        case E_CHIP_DPGA_J:
            return 0;
        default:
            AUDIO_HAL_ERR(5358, "eDpga %d unable to find this DPGA !\n", eDpga);
            return -1;
    }

    nValue = HalBachReadReg(E_BACH_REG_BANK2, nAddr);
    if (ch == 0 || ch == 1)
    {
        nValue = (nValue & ~0x0007) | nFadingValue | (nFadingEn << 1);
    }
    else
    {
        AUDIO_HAL_ERR(5372, "eDpga %d nFading %d ch = %d Fail !\n", eDpga, nFading, ch);
        return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK2, nAddr, 0x0007, nValue);
    return 0;
}

int HalAudDigMicEnable(CHIP_AI_DMIC_e eDmic, MI_BOOL bEn, AudMchSel_e eSel)
{
    switch (eSel)
    {
        case E_AUD_MCH_SEL_DMIC01:
            break;
        default:
            AUDIO_HAL_ERR(5395, "eSel %d Fail !\n", eSel);
            return -1;
    }

    switch (eDmic)
    {
        case E_CHIP_AI_DMIC_A:
            if (bEn)
            {
                HalBachWriteReg(E_BACH_REG_BANK3, 0x02, 0x0004, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x20, 0x0010, 0x0000);
            }
            else
            {
                HalBachWriteReg(E_BACH_REG_BANK3, 0x02, 0x0004, 0x0004);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x20, 0x0010, 0x0010);
            }
            break;
        default:
            AUDIO_HAL_ERR(5415, "eDmic %d Fail !\n", eDmic);
            return -1;
    }

    return 0;
}

int HalAudDigMicSetChannel(CHIP_AI_DMIC_e eDmic, MI_U16 nCh)
{
    MI_U16 nSel;

    switch (nCh)
    {
        case 1:
            nSel = 0;
            break;
        case 2:
            nSel = 1;
            break;
        case 4:
            nSel = 2;
            break;
        case 6:
        case 8:
            nSel = 3;
            break;
        default:
            AUDIO_HAL_ERR(5453, "eDmic %d nCh %d Fail !\n", eDmic, nCh);
            return -1;
    }

    switch (eDmic)
    {
        case E_CHIP_AI_DMIC_A:
            HalBachWriteReg(E_BACH_REG_BANK3, 0x02, 0x0070, nSel << 4);
            break;
        default:
            AUDIO_HAL_ERR(5464, "eDmic %d nCh %d Fail !\n", eDmic, nCh);
            return -1;
    }

    return 0;
}

int HalAudDigMicSetRate(CHIP_AI_DMIC_e eDmic, AudRate_e eRate)
{
    int i;
    int ret;

    switch (eDmic)
    {
        case E_CHIP_AI_DMIC_A:
            if (DtsDmicBckModeExt)
            {
                if (!g_nClk432mIsEn)
                {
                    ret = _HalAudClkEnable(2, -1, TRUE, -1);
                    if (ret != 0)
                    {
                        CamOsPrintf("[AUDIO HAL][AUDIO HAL]Enable Audio CLK 432M Fail!\n");
                        return -1;
                    }
                    g_nClk432mIsEn = 1;
                }

                HalBachWriteReg(E_BACH_REG_BANK3, 0x0e, 0x0001, DtsDmicBckModeExt);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x58, 0x0010, 0x0010);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x0e, 0x0008, 0x0008);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x0e, 0x0070, 0x0010);
                if (g_aI2sCfg[E_CHIP_AIO_I2S_RX_A].nChannelNum == 2)
                {
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x0a, 0x00f0, 0x0080);
                }
                else
                {
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x0a, 0x00f0, 0x0090);
                }
                HalBachWriteReg(E_BACH_REG_BANK3, 0x0a, 0x8000, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x42, 0x0001, 0x0000);
                HalBachWriteReg(E_BACH_REG_BANK2, 0x0a, 0x0008, 0x0008);
                HalBachWriteReg(E_BACH_REG_BANK3, 0x0e, 0x0008, 0x0008);
                HalBachWriteReg(E_BACH_REG_BANK2, 0x0a, 0x0007, 0x0001);
                return 0;
            }

            HalBachWriteReg(E_BACH_REG_BANK3, 0x0e, 0x0001, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK3, 0x58, 0x0010, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK3, 0x0a, 0x8000, 0x8000);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0a, 0x0008, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK2, 0x0a, 0x0007, 0x0000);

            g_eDmicSmpRat = eRate;
            for (i = 0; i < 2; i++)
            {
                HalAudDigMicSetGain(E_CHIP_AI_DMIC_A, g_nDmicGain[i], i);
            }

            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x08, 0x001f, DtsDmicBckMode8K);
                    break;
                case E_AUD_RATE_16K:
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x08, 0x001f, DtsDmicBckMode16K);
                    break;
                case E_AUD_RATE_32K:
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x08, 0x001f, DtsDmicBckMode32K);
                    break;
                case E_AUD_RATE_48K:
                    HalBachWriteReg(E_BACH_REG_BANK3, 0x08, 0x001f, DtsDmicBckMode48K);
                    break;
                default:
                    AUDIO_HAL_ERR(5524, "eDmic %d eRate %d Fail !\n", eDmic, eRate);
                    return -1;
            }

            if (eRate == E_AUD_RATE_8K || eRate == E_AUD_RATE_16K)
            {
                HalBachWriteReg(E_BACH_REG_BANK3, 0x42, 0x0001, 0x0001);
            }
            if (eRate == E_AUD_RATE_32K || eRate == E_AUD_RATE_48K)
            {
                HalBachWriteReg(E_BACH_REG_BANK3, 0x42, 0x0001, 0x0000);
            }
            break;

        default:
            AUDIO_HAL_ERR(5583, "eDmic %d eRate %d Fail !\n", eDmic, eRate);
            return -1;
    }

    return 0;
}

int HalAudDigMicSetGain(CHIP_AI_DMIC_e eDmic, MI_S8 s8Gain, MI_S8 ch)
{
    MI_U16 nGain;
    MI_U16 nRegMsk;
    MI_U16 nPos;

    switch (eDmic)
    {
        case E_CHIP_AI_DMIC_A:
            if (s8Gain > 6)
            {
                AUDIO_HAL_ERR(5606, "eDmic %d s8Gain %d ch %d Fail !\n", eDmic, s8Gain, ch);
                return -1;
            }
            break;
        default:
            AUDIO_HAL_ERR(5613, "eDmic %d s8Gain %d ch %d Fail !\n", eDmic, s8Gain, ch);
            return -1;
    }

    g_nDmicGain[ch] = s8Gain;

    if (g_eDmicSmpRat == E_AUD_RATE_32K || g_eDmicSmpRat == E_AUD_RATE_48K)
    {
        nGain = s8Gain + 1;
    }
    else
    {
        nGain = s8Gain;
    }

    switch (ch)
    {
        case 0:
            nRegMsk = 0x0700;
            nPos    = 8;
            break;
        case 1:
            nRegMsk = 0x7000;
            nPos    = 12;
            break;
        default:
            AUDIO_HAL_ERR(5645, "eDmic %d s8Gain %d ch %d Fail !\n", eDmic, s8Gain, ch);
            return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK3, 0x42, nRegMsk, nGain << nPos);
    return 0;
}

int HalAudDmaSineGenEnable(MHAL_SineGen_e enSineGen, MI_BOOL bEn)
{
    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AO_DMA_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x84, 0x8000, bEn ? 0x8000 : 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x84, 0x6000, 0x6000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x84, 0x1000, 0x0000);
            break;
        case E_MHAL_SINEGEN_AI_DMA_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x84, 0x8000, bEn ? 0x8000 : 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x84, 0x6000, 0x6000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x84, 0x1000, 0x1000);
            break;
        case E_MHAL_SINEGEN_AI_IF_DMIC_A:
            HalBachWriteReg(E_BACH_REG_BANK3, 0x06, 0x0040, 0x0040);
            HalBachWriteReg(E_BACH_REG_BANK3, 0x06, 0x000f, bEn ? 0x000f : 0x0000);
            break;
        case E_MHAL_SINEGEN_AI_IF_AMIC_A:
            HalBachWriteReg(E_BACH_REG_BANK4, 0xdc, 0xc000, bEn ? 0xc000 : 0x0000);
            break;
        default:
            AUDIO_HAL_ERR(5688, "enSineGen %d bEn %d Fail !\n", enSineGen, bEn);
            return -1;
    }

    return 0;
}

int HalAudDmaSineGenSetting(MHAL_SineGen_e enSineGen, MI_U8 u8Freq, MI_S8 s8Gain)
{
    int ret;

    if (u8Freq > 15)
    {
        AUDIO_HAL_ERR(5706, "enSineGen %d u8Freq %d s8Gain %d Fail !\n", enSineGen, u8Freq, s8Gain);
        return -1;
    }

    if (s8Gain > 15)
    {
        AUDIO_HAL_ERR(5713, "enSineGen %d u8Freq %d s8Gain %d Fail !\n", enSineGen, u8Freq, s8Gain);
        return -1;
    }

    ret = HalAudDmaSineGenSetFreq(enSineGen, u8Freq);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(5721, "enSineGen %d u8Freq %d s8Gain %d Fail !\n", enSineGen, u8Freq, s8Gain);
        return -1;
    }

    ret = HalAudDmaSineGenSetGain(enSineGen, s8Gain);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(5729, "enSineGen %d u8Freq %d s8Gain %d Fail !\n", enSineGen, u8Freq, s8Gain);
        return -1;
    }

    return 0;
}

int HalAudDmaSineGenSetFreq(MHAL_SineGen_e enSineGen, MI_U8 u8Freq)
{
    if (u8Freq > 15)
    {
        AUDIO_HAL_ERR(5745, "enSineGen %d u8Freq %d Fail !\n", enSineGen, u8Freq);
        return -1;
    }

    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AO_DMA_A:
        case E_MHAL_SINEGEN_AI_DMA_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x84, 0x000f, u8Freq);
            break;
        case E_MHAL_SINEGEN_AI_IF_DMIC_A:
            HalBachWriteReg(E_BACH_REG_BANK3, 0x06, 0xf000, u8Freq << 12);
            break;
        case E_MHAL_SINEGEN_AI_IF_AMIC_A:
            HalBachWriteReg(E_BACH_REG_BANK4, 0xdc, 0x000f, u8Freq);
            break;
        default:
            AUDIO_HAL_ERR(5772, "enSineGen %d u8Freq %d Fail !\n", enSineGen, u8Freq);
            return -1;
    }

    return 0;
}

int HalAudDmaSineGenSetGain(MHAL_SineGen_e enSineGen, MI_S8 s8Gain)
{
    if (s8Gain > 15)
    {
        AUDIO_HAL_ERR(5788, "enSineGen %d s8Gain %d Fail !\n", enSineGen, s8Gain);
        return -1;
    }

    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AO_DMA_A:
        case E_MHAL_SINEGEN_AI_DMA_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x84, 0x00f0, s8Gain << 4);
            break;
        case E_MHAL_SINEGEN_AI_IF_DMIC_A:
            HalBachWriteReg(E_BACH_REG_BANK3, 0x06, 0x0f00, s8Gain << 8);
            break;
        case E_MHAL_SINEGEN_AI_IF_AMIC_A:
            HalBachWriteReg(E_BACH_REG_BANK4, 0xdc, 0x00f0, s8Gain << 4);
            break;
        default:
            AUDIO_HAL_ERR(5815, "enSineGen %d s8Gain %d Fail !\n", enSineGen, s8Gain);
            return -1;
    }

    return 0;
}

int HalAudDmaSineGenGetEnable(MHAL_SineGen_e enSineGen, MI_BOOL *pbEn)
{
    MI_U16 nConfigValue;

    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AO_DMA_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x84);
            if ((nConfigValue & 0x8000) && (nConfigValue & 0x7000) == 0x6000)
            {
                *pbEn = TRUE;
            }
            else
            {
                *pbEn = FALSE;
            }
            break;
        case E_MHAL_SINEGEN_AI_DMA_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x84);
            if ((nConfigValue & 0x8000) && (nConfigValue & 0x7000) == 0x7000)
            {
                *pbEn = TRUE;
            }
            else
            {
                *pbEn = FALSE;
            }
            break;
        case E_MHAL_SINEGEN_AI_IF_DMIC_A:
        case E_MHAL_SINEGEN_AI_IF_AMIC_A:
            break;
        default:
            AUDIO_HAL_ERR(5872, "enSineGen %d Fail !\n", enSineGen);
            return -1;
    }

    return 0;
}

int HalAudDmaSineGenGetSetting(MHAL_SineGen_e enSineGen, MI_U8 *pu8Freq, MI_S8 *ps8Gain)
{
    MI_U16 nConfigValue;

    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AO_DMA_A:
        case E_MHAL_SINEGEN_AI_DMA_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x84);
            *ps8Gain     = (nConfigValue & 0x00f0) >> 4;
            *pu8Freq     = nConfigValue & 0x000f;
            break;
        case E_MHAL_SINEGEN_AI_IF_DMIC_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK3, 0x06);
            *ps8Gain     = (nConfigValue & 0x0f00) >> 8;
            *pu8Freq     = (nConfigValue & 0xf000) >> 12;
            break;
        case E_MHAL_SINEGEN_AI_IF_AMIC_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK4, 0xdc);
            *ps8Gain     = (nConfigValue & 0x00f0) >> 4;
            *pu8Freq     = nConfigValue & 0x000f;
            break;
        default:
            AUDIO_HAL_ERR(5927, "enSineGen %d Fail !\n", enSineGen);
            return -1;
    }

    return 0;
}

int HalAudHdmiEanble(CHIP_AO_HDMI_e eHdmi, MI_BOOL bEn)
{
    return 0;
}

int HalAudHdmiEanbleRx(CHIP_AI_HDMI_e eHdmi, MI_BOOL bEn)
{
    return 0;
}

int HalAudAiSetGain(AI_CH_e eAiCh, MI_S16 s16Gain)
{
    int    ret;
    int    ch;
    int    nErrLine = 0;
    MI_U16 adcGain;
    MI_U16 preGain;

    if (s16Gain < 0 || s16Gain > 21)
    {
        AUDIO_HAL_ERR(5961, "eAiCh %d s16Gain %d Fail !\n", eAiCh, s16Gain);
        goto fail;
    }

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
            ch      = (eAiCh == E_AI_CH_ADC_A_0) ? E_CHIP_AI_ADC_A : E_CHIP_AI_ADC_B;
            preGain = g_aMicInCombineGainTable[s16Gain][0];
            adcGain = g_aMicInCombineGainTable[s16Gain][1];
            ret     = HalAudAtopSetAdcGain(ch, adcGain);
            if (ret != 0)
            {
                nErrLine = 5987;
                goto fail;
            }
            ret = HalAudAtopMicAmpGain(ch, preGain);
            if (ret != 0)
            {
                nErrLine = 5994;
                goto fail;
            }
            break;

        case E_AI_CH_DMIC_A_0:
        case E_AI_CH_DMIC_A_1:
            ch  = (eAiCh == E_AI_CH_DMIC_A_0) ? 0 : 1;
            ret = HalAudDigMicSetGain(E_CHIP_AI_DMIC_A, s16Gain, ch);
            if (ret != 0)
            {
                nErrLine = 6017;
                goto fail;
            }
            break;

        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
        case E_AI_CH_I2S_RX_A_0:
        case E_AI_CH_I2S_RX_A_1:
        case E_AI_CH_I2S_RX_A_2:
        case E_AI_CH_I2S_RX_A_3:
        case E_AI_CH_I2S_RX_A_4:
        case E_AI_CH_I2S_RX_A_5:
        case E_AI_CH_I2S_RX_A_6:
        case E_AI_CH_I2S_RX_A_7:
        case E_AI_CH_I2S_RX_A_8:
        case E_AI_CH_I2S_RX_A_9:
        case E_AI_CH_I2S_RX_A_10:
        case E_AI_CH_I2S_RX_A_11:
        case E_AI_CH_I2S_RX_A_12:
        case E_AI_CH_I2S_RX_A_13:
        case E_AI_CH_I2S_RX_A_14:
        case E_AI_CH_I2S_RX_A_15:
            break;

        default:
            nErrLine = 6048;
            goto fail;
    }

    return 0;

fail:
    AUDIO_HAL_ERR(nErrLine, "eAiCh %d Gain %d fail\n", eAiCh, s16Gain);
    return -1;
}

int HalAudAoSetGain(AO_CH_e eAoCh, MI_S16 s16Gain)
{
    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
            HalAudDpgaSetGain(E_CHIP_DPGA_A, s16Gain, 0);
            g_nDpgaGain[E_CHIP_DPGA_A][0] = s16Gain;
            break;
        case E_AO_CH_DAC_B_0:
            HalAudDpgaSetGain(E_CHIP_DPGA_A, s16Gain, 1);
            g_nDpgaGain[E_CHIP_DPGA_A][1] = s16Gain;
            break;
        case E_AO_CH_I2S_TX_A_0:
            HalAudDpgaSetGain(E_CHIP_DPGA_G, s16Gain, 0);
            g_nDpgaGain[E_CHIP_DPGA_G][0] = s16Gain;
            break;
        case E_AO_CH_I2S_TX_A_1:
            HalAudDpgaSetGain(E_CHIP_DPGA_G, s16Gain, 1);
            g_nDpgaGain[E_CHIP_DPGA_G][1] = s16Gain;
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
            AUDIO_HAL_ERR(6093, "eAoCh %d not support\n", eAoCh);
            return -1;
    }

    return 0;
}

int HalAudAiSetIfMute(AI_CH_e eAiCh, MI_BOOL bEn)
{
    return 0;
}

int HalAudAoSetIfMute(AO_CH_e eAoCh, MI_BOOL bEn)
{
    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
            _HalAudDacSetMute(eAoCh, bEn);
            break;
        default:
            AUDIO_HAL_ERR(6113, "eAoCh %d not support\n", eAoCh);
            return -1;
    }

    return 0;
}

int HalAudAiSetIfSampleRate(MHAL_AI_IF_e eAiIf, CHIP_AIO_DMA_e eAioDma, u32 nSampleRate)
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
        case 96000:
            eRate = E_AUD_RATE_48K;
            break;
        default:
            AUDIO_HAL_ERR(6156, "eAiIf %d nSampleRate %d Fail !\n", eAiIf, nSampleRate);
            return -1;
    }

    g_AudDmaParam[eAioDma].nSampleRate = eRate;

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x0300, 0x0000);
                    HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x0c00, 0x0000);
                    break;
                case E_AUD_RATE_16K:
                    HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x0300, 0x0100);
                    HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x0c00, 0x0400);
                    break;
                case E_AUD_RATE_32K:
                    HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x0300, 0x0200);
                    HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x0c00, 0x0800);
                    break;
                case E_AUD_RATE_48K:
                    HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x0300, 0x0300);
                    HalBachWriteReg(E_BACH_REG_BANK4, 0x02, 0x0c00, 0x0c00);
                    break;
                default:
                    AUDIO_HAL_ERR(6190, "eAiIf %d eRate %d Fail !\n", eAiIf, eRate);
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
            AUDIO_HAL_ERR(6258, "eAoIf %d nSampleRate %d Fail !\n", eAoIf, nSampleRate);
            return -1;
    }

    if (eAoIf & (E_MHAL_AO_IF_DAC_A_0 | E_MHAL_AO_IF_DAC_B_0))
    {
        ret = HalAudDmaSetRate(E_CHIP_AIO_DMA_AO_A, eRate);
        if (ret != 0)
        {
            AUDIO_HAL_ERR(6269, "eAoIf %d eRate %d Fail !\n", eAoIf, eRate);
            return -1;
        }
    }

    return 0;
}

int HalAudAiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_S16 s16Gain)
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
            dpga   = E_CHIP_DPGA_C;
            dpgaCh = 1;
            break;
        case E_AI_CH_DMIC_A_0:
            dpga   = E_CHIP_DPGA_J;
            dpgaCh = 0;
            break;
        case E_AI_CH_DMIC_A_1:
            dpga   = E_CHIP_DPGA_J;
            dpgaCh = 1;
            break;
        case E_AI_CH_ECHO_A_0:
            dpga   = E_CHIP_DPGA_E;
            dpgaCh = 0;
            break;
        case E_AI_CH_ECHO_A_1:
            dpga   = E_CHIP_DPGA_E;
            dpgaCh = 1;
            break;
        case E_AI_CH_I2S_RX_A_0:
        case E_AI_CH_I2S_RX_A_1:
        case E_AI_CH_I2S_RX_A_2:
        case E_AI_CH_I2S_RX_A_3:
        case E_AI_CH_I2S_RX_A_4:
        case E_AI_CH_I2S_RX_A_5:
        case E_AI_CH_I2S_RX_A_6:
        case E_AI_CH_I2S_RX_A_7:
            return 0;
        default:
            AUDIO_HAL_ERR(6348, "eAioDma %d nDmaCh %d eAiCh %d s16Gain %d Fail !\n", eAioDma, nDmaCh, eAiCh, s16Gain);
            return -1;
    }

    if (s16Gain != DPGA_GAIN_MUTE)
    {
        g_nDpgaGain[dpga][dpgaCh] = s16Gain;
    }

    ret = HalAudDpgaSetGain(dpga, s16Gain, dpgaCh);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(6360, "eAioDma %d nDmaCh %d eAiCh %d s16Gain %d Fail !\n", eAioDma, nDmaCh, eAiCh, s16Gain);
        return -1;
    }

    return 0;
}

int HalAudAoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_S16 s16Gain, MI_U8 nFading)
{
    int ret;
    int dpgaCh;
    int dpga = 0;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            ret = _HalAudAoaSelectDpgaByIf(eAoCh, &dpga);
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            ret = _HalAudAoDirectSelectDpgaByIf(eAoCh, &dpga);
            break;
        default:
            AUDIO_HAL_ERR(6396, "eAioDma %d nDmaCh %d eAoCh %d s16Gain %d Fail !\n", eAioDma, nDmaCh, eAoCh, s16Gain);
            return -1;
    }

    if (ret != 0)
    {
        return -1;
    }

    dpgaCh = nDmaCh & 1;

    ret = HalAudDpgaSetGainFading(dpga, nFading, dpgaCh);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(6407, "eAioDma %d nDmaCh %d eAoCh %d s16Gain %d Set Gain Fading Fail !\n", eAioDma, nDmaCh, eAoCh, s16Gain);
        return -1;
    }

    if (s16Gain != DPGA_GAIN_MUTE)
    {
        g_nDpgaGain[dpga][dpgaCh] = s16Gain;
    }

    ret = HalAudDpgaSetGain(dpga, s16Gain, dpgaCh);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(6420, "eAioDma %d nDmaCh %d eAoCh %d s16Gain %d Set Gain Fail !\n", eAioDma, nDmaCh, eAoCh, s16Gain);
        return -1;
    }

    return 0;
}

int HalAudAiSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_BOOL bEn)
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
            dpga   = E_CHIP_DPGA_C;
            dpgaCh = 1;
            break;
        case E_AI_CH_DMIC_A_0:
            dpga   = E_CHIP_DPGA_J;
            dpgaCh = 0;
            break;
        case E_AI_CH_DMIC_A_1:
            dpga   = E_CHIP_DPGA_J;
            dpgaCh = 1;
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
            AUDIO_HAL_ERR(6474, "eAioDma %d nDmaCh %d eAiCh %d Fail !\n", eAioDma, nDmaCh, eAiCh);
            return -1;
    }

    if (bEn)
    {
        ret = HalAudDpgaSetGain(dpga, DPGA_GAIN_MUTE, dpgaCh);
        if (ret != 0)
        {
            AUDIO_HAL_ERR(6485, "eAioDma %d nDmaCh %d eAiCh %d Fail !\n", eAioDma, nDmaCh, eAiCh);
            return -1;
        }
    }
    else
    {
        ret = HalAudDpgaSetGain(dpga, g_nDpgaGain[dpga][dpgaCh], dpgaCh);
        if (ret != 0)
        {
            AUDIO_HAL_ERR(6495, "eAioDma %d nDmaCh %d eAiCh %d Fail !\n", eAioDma, nDmaCh, eAiCh);
            return -1;
        }
    }

    return 0;
}

int HalAudAoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL bEn, MI_U8 nFading)
{
    int ret;
    int dpgaCh;
    int dpga = 0;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            ret = _HalAudAoaSelectDpgaByIf(eAoCh, &dpga);
            break;
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
            ret = _HalAudAoDirectSelectDpgaByIf(eAoCh, &dpga);
            break;
        default:
            AUDIO_HAL_ERR(6533, "eAioDma %d nDmaCh %d eAoCh %d Fail !\n", eAioDma, nDmaCh, eAoCh);
            return -1;
    }

    if (ret != 0)
    {
        return -1;
    }

    dpgaCh = nDmaCh & 1;

    if (bEn)
    {
        HalAudAoSetDpgaGain(eAioDma, nDmaCh, eAoCh, DPGA_GAIN_MUTE, nFading);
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
    AudRate_e eRate;

    switch (nSampleRate)
    {
        case 8000:
            eRate = E_AUD_RATE_8K;
            break;
        case 16000:
            eRate = E_AUD_RATE_16K;
            break;
        case 32000:
            eRate = E_AUD_RATE_32K;
            break;
        case 44000:
        case 44100:
            eRate = E_AUD_RATE_44K;
            break;
        case 48000:
            eRate = E_AUD_RATE_48K;
            break;
        default:
            AUDIO_HAL_ERR(6581, "eChipDmic %d Fail !\n", eChipDmic);
            return -1;
    }

    ret = HalAudDigMicSetRate(eChipDmic, eRate);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(6589, "eChipDmic %d eSampleRate %d Fail !\n", eChipDmic, eRate);
        return -1;
    }

    return 0;
}

int HalAudConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, u8 nChNum)
{
    int ret;

    if (nChNum > 2)
    {
        AUDIO_HAL_ERR(6606, "eChipDmic %d nChNum %d Fail !\n", eChipDmic, nChNum);
        return -1;
    }

    ret = HalAudDigMicSetChannel(eChipDmic, nChNum);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(6613, "eChipDmic %d nChNum %d Fail !\n", eChipDmic, nChNum);
        return -1;
    }

    return 0;
}

int HalAudConfigSrcParam(AI_CH_e eAiCh, SrcParam_t *ptSrcParam)
{
    int       ret;
    AudRate_e eRate;

    switch (eAiCh)
    {
        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
            break;
        default:
            AUDIO_HAL_ERR(6638, "eAiCh %d Fail !\n", eAiCh);
            return -1;
    }

    switch (ptSrcParam->nSampleRate)
    {
        case 8000:
            eRate = E_AUD_RATE_8K;
            break;
        case 16000:
            eRate = E_AUD_RATE_16K;
            break;
        case 32000:
            eRate = E_AUD_RATE_32K;
            break;
        case 48000:
            eRate = E_AUD_RATE_48K;
            break;
        default:
            AUDIO_HAL_ERR(6658, "eAiCh %d ptSrcParam->nSampleRate %d Fail !\n", eAiCh, ptSrcParam->nSampleRate);
            return -1;
    }

    ret = HalAudSrcSetRate(eAiCh, eRate);
    if (ret != 0)
    {
        AUDIO_HAL_ERR(6667, "eAiCh %d Fail !\n", eAiCh);
        return -1;
    }

    return 0;
}

int HalAudAoIfMultiAttachAction(AO_CH_e eAoCh, MI_U8 nAttachCount)
{
    int ret = 0;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
            if (nAttachCount == 0)
            {
                ret = HalAudSetMux(E_AUD_MUX_SDM_DINL, 0);
            }
            break;
        case E_AO_CH_DAC_B_0:
            if (nAttachCount == 0)
            {
                ret = HalAudSetMux(E_AUD_MUX_SDM_DINR, 0);
            }
            break;
        default:
            break;
    }

    if (ret != 0)
    {
        AUDIO_HAL_ERR(6716, "eAoCh %d nAttachCount %d Fail !\n", eAoCh, nAttachCount);
        return -1;
    }

    return 0;
}

MI_U16 HalAudDmaGetHwAddr(CHIP_AIO_DMA_e eAioDma)
{
    MI_U16 nAddr;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x14, 0x0002, 0x0002);
            nAddr = HalBachReadReg(E_BACH_REG_BANK1, 0x6a);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x14, 0x0001, 0x0001);
            nAddr = HalBachReadReg(E_BACH_REG_BANK1, 0x6e);
            break;
        default:
            AUDIO_HAL_ERR(6751, "dma Fail !\n");
            return 0;
    }

    return nAddr << 4;
}

int HalAudDmaLocalDebug(CHIP_AIO_DMA_e eAioDma, MI_U32 time)
{
    if (eAioDma == E_CHIP_AIO_DMA_AO_A)
    {
        HalBachWriteReg2Byte(0x165028, 0xffff, 0x0008);
        HalBachWriteReg2Byte(0x165026, 0xffff, 0x0017);
        _UDelay(time);
        HalBachWriteReg2Byte(0x165028, 0xffff, 0x0000);
        HalBachWriteReg2Byte(0x165026, 0xffff, 0x0017);
    }
    else if (eAioDma == E_CHIP_AIO_DMA_AI_A)
    {
        HalBachWriteReg2Byte(0x165088, 0xffff, 0x0008);
        HalBachWriteReg2Byte(0x165086, 0xffff, 0x0017);
        _UDelay(time);
        HalBachWriteReg2Byte(0x165088, 0xffff, 0x0000);
        HalBachWriteReg2Byte(0x165086, 0xffff, 0x0017);
    }

    return 0;
}

int HalAudDmaImiToDmaW1(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEnable)
{
    return 0;
}

int HalAudDmaImiWaddrStart(CHIP_AIO_DMA_e eAioDma, MI_U32 *AddrStart)
{
    return 0;
}

int HalAudDmaImiWaddrEnd(CHIP_AIO_DMA_e eAioDma, MI_U32 *AddrEnd)
{
    return 0;
}

int HalAudDmaImiInit(MI_U64 nBufAddrOffset, MI_U32 nBufSize)
{
    return 0;
}

int HalAudVadSetValue(MI_BOOL bEnable)
{
    return 0;
}

int HalAudDirectSetDpgaGain(AI_CH_e eAiCh, AO_CH_e eAoCh, MI_S16 s16Gain)
{
    return 0;
}

int HalAudConfigDigMicParam(CHIP_AI_DMIC_e eChipDmic, DigMicParam_t *ptDigMicParam)
{
    return 0;
}

void HalDtsI2sSetRxMode(MI_U8 mode)
{
}

void HalDtsSetHpf(AudHpfDev_e eHfpDev, MI_U8 level, MI_U8 eHpfBp)
{
    switch (eHfpDev)
    {
        case E_AUD_HPF_ADC1:
            DtsAdc1HpfLevel   = level;
            DtsAdc1Hpf1Enable = eHpfBp;
            break;
        case E_AUD_HPF_DMIC:
            DtsDmicHpfLevel   = level;
            DtsDmicHpf1Enable = eHpfBp;
            break;
        default:
            break;
    }
}

void HalSetHpf(AudHpfDev_e eHfpDev, MI_U8 level)
{
    switch (eHfpDev)
    {
        case E_AUD_HPF_ADC1:
            DtsAdc1HpfLevel = level;
            _HalAudSetHpf(eHfpDev, TRUE, level);
            break;
        case E_AUD_HPF_DMIC:
            DtsDmicHpfLevel = level;
            _HalAudSetHpf(eHfpDev, TRUE, level);
            break;
        default:
            break;
    }
}

void HalDtsDmicBckMode(MI_U8 u8Mode8K, MI_U8 u8Mode16K, MI_U8 u8Mode32K, MI_U8 u8Mode48K)
{
    DtsDmicBckMode8K  = u8Mode8K;
    DtsDmicBckMode16K = u8Mode16K;
    DtsDmicBckMode32K = u8Mode32K;
    DtsDmicBckMode48K = u8Mode48K;
}

void HalDtsDmicBckExtMode(MI_U8 u8ModeExt)
{
    DtsDmicBckModeExt = u8ModeExt;
}

void HalDtsKeepAdcPowerOn(MI_U8 u8AdcPowerOn)
{
    DtsKeepAdcPowrOn = u8AdcPowerOn;
}

void HalDtsKeepDacPowerOn(MI_U8 u8DacPowerOn)
{
    DtsKeepDacPowrOn = u8DacPowerOn;
}

void HalDtsI2sRxShortFF(MI_U8 u8Cycle)
{
    g_nI2sTdmShortFF[E_AUDIO_TDM_RXA] = u8Cycle;
}

void HalDtsI2sTxShortFF(MI_U8 u8Cycle)
{
    g_nI2sTdmShortFF[E_AUDIO_TDM_TXA] = u8Cycle;
}

void HalDtsAdcOutSel(MI_U8 u8Sel0, MI_U8 u8Sel1, MI_U8 u8Sel2, MI_U8 u8Sel3)
{
    DtsAdcOutSel[0] = u8Sel0;
    DtsAdcOutSel[1] = u8Sel1;
}

void HalDtsAdcChInmux(MI_U8 u8AdcChInmux)
{
    DtsAdcChInmux = u8AdcChInmux;
}

void HalAudSetI2SDriving(MI_U8 level)
{
}

int HalAudGetI2SDriving(void)
{
    return 0;
}

int HalAudGetAdcOutSel(AI_DEV_e m)
{
    if (m < 2)
    {
        return DtsAdcOutSel[m];
    }

    return -1;
}

void HalAudGetAdjustParam(MHAL_AUDIO_DtsConfig_t *stDtsConfig)
{
    stDtsConfig->bKeepAdcOn      = DtsKeepAdcPowrOn;
    stDtsConfig->bKeepDacOn      = DtsKeepDacPowrOn;
    stDtsConfig->u32Amic0Hpf     = DtsAdc1HpfLevel;
    stDtsConfig->u32DmicHpf      = DtsDmicHpfLevel;
    stDtsConfig->u8DmicBckMode[0] = DtsDmicBckMode8K;
    stDtsConfig->u8DmicBckMode[1] = DtsDmicBckMode16K;
    stDtsConfig->u8DmicBckMode[2] = DtsDmicBckMode32K;
    stDtsConfig->u8DmicBckMode[3] = DtsDmicBckMode48K;
}

MI_U16 HalAudDmaGetRDMAHwAddr(void)
{
    HalBachWriteReg(E_BACH_REG_BANK1, 0x14, 0x0001, 0x0001);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x14, 0x0001, 0x0000);
    return HalBachReadReg(E_BACH_REG_BANK1, 0x6e);
}

MI_U16 HalAudDmaGetWDMAHwAddr(CHIP_AIO_DMA_e m)
{
    switch (m)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x14, 0x0002, 0x0002);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x14, 0x0002, 0x0000);
            return HalBachReadReg(E_BACH_REG_BANK1, 0x6a);
        default:
            return 0;
    }
}

void HalAudGetDmaIrqCnt(CHIP_AIO_DMA_e eAioDma, MI_U32 *u32LocalFullCnt, MI_U32 *u32LocalEmptyCnt, MI_U32 *u32XrunIrqCnt, MI_U32 *u32PeriodIrqCnt)
{
    *u32LocalFullCnt  = g_AudDmaParam[eAioDma].u32LocalFullCnt;
    *u32XrunIrqCnt    = g_AudDmaParam[eAioDma].u32XrunIrqCnt;
    *u32LocalEmptyCnt = g_AudDmaParam[eAioDma].u32LocalEmptyCnt;
    *u32PeriodIrqCnt  = g_AudDmaParam[eAioDma].u32PeriodIrqCnt;
}

void HalAudGetI2sStatus(CHIP_AIO_I2S_e eAioI2s, MHAL_AUDIO_I2sCfg_t *stI2sConfig)
{
    stI2sConfig->u16Channels = g_aI2sCfg[eAioI2s].nChannelNum;
    stI2sConfig->enRate      = g_aI2sCfg[eAioI2s].eRate;
    stI2sConfig->en4WireMode = g_aI2sCfg[eAioI2s].eWireMode;
    stI2sConfig->enMode      = g_aI2sCfg[eAioI2s].eMsMode;
    stI2sConfig->bWsInv      = g_aI2sCfg[eAioI2s].bWsInv;
    stI2sConfig->enFmt       = g_aI2sCfg[eAioI2s].eFormat;
    stI2sConfig->enWidth     = g_aI2sCfg[eAioI2s].enI2sWidth;
    stI2sConfig->enMck       = g_aI2sCfg[eAioI2s].eMck;
    stI2sConfig->bDetailNeed = g_aI2sCfg[eAioI2s].bDetailNeed;
    stI2sConfig->bBckInv     = g_aI2sCfg[eAioI2s].bBckInv;
    stI2sConfig->nShortFF    = g_aI2sCfg[eAioI2s].nShortFF;
    stI2sConfig->nPgm        = g_aI2sCfg[eAioI2s].nPgm;
    stI2sConfig->bIsActive   = g_aI2sCfg[eAioI2s].bIsActive;
}

void HalAudSetDtsStatus(MHAL_AUDIO_DtsConfig_t *stDtsConfig)
{
    KeepAdcPowrOn = stDtsConfig->bKeepAdcOn;
    KeepDacPowrOn = stDtsConfig->bKeepDacOn;
}
