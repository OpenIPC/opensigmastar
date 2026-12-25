#include "cam_os_wrapper.h"
#include "drv_gpio.h"
#include "drv_padmux.h"
#include "drv_puse.h"
#include "../mhal_audio_common.h"
#include "../hal_audio_common.h"
#include "../hal_audio_api.h"
#include "../hal_audio_os_api.h"
#include "hal_audio_reg.h"
#include "hal_audio_sys.h"
#include "hal_audio_types.h"

#define PAD_UNKNOWN 0xFFFF
#define DPGA_MUTE   -64

DmaPar_t        g_AudDmaParam[E_CHIP_AIO_DMA_TOTAL];
static MI_U8    g_nKeepAdcPowerOn;
static MI_U8    g_nKeepDacPowerOn;
static MI_BOOL  g_bAtopStatus[E_CHIP_AIO_ATOP_TOTAL];
static MI_BOOL  g_bTdmBckInv;
static MI_S32   g_nI2sBckRefCnt;
static MI_BOOL  g_bDmicBckHigh;
static MI_U8    g_nHpfLevel;
static MI_S16   g_nDpgaGain[E_CHIP_DPGA_TOTAL][2];
static MI_U32   g_nDmicRate = E_AUD_RATE_NULL;
static MI_U8    g_nHpfBp    = 0xFF;
static const MI_U8 g_aDpgaRegAddr[E_CHIP_DPGA_TOTAL] = {0x40, 0x48, 0x50, 0x60, 0x70};
static const MI_U8 g_aDpgaRegBank[E_CHIP_DPGA_TOTAL] = {0, 0, 0, 0, 1};

static int _HalAudDmaGetMchSelConfigValue(EN_CHIP_AI_MCH eMchSet, AudMchSel_e eMchSel, MI_U16 *nChSel)
{
    switch (eMchSel)
    {
        case E_AUD_MCH_SEL_DMIC01:
        case E_AUD_MCH_SEL_AMIC01:
            if (eMchSet > E_CHIP_AI_MCH_B)
            {
                return -1;
            }
            *nChSel = 1;
            break;

        case E_AUD_MCH_SEL_I2S_A_RX01:
            if (eMchSet > E_CHIP_AI_MCH_B)
            {
                *nChSel = 1;
            }
            else
            {
                *nChSel = 2;
            }
            break;

        case E_AUD_MCH_SEL_SRC01:
            if (eMchSet > E_CHIP_AI_MCH_B)
            {
                return -1;
            }
            *nChSel = 3;
            break;

        case E_AUD_MCH_SEL_NULL:
            *nChSel = 0;
            break;

        default:
            break;
    }
    return 0;
}

static int _HalAudDpgaCalGain(MI_S16 s16Gain, MI_S32 *pGainIdx)
{
    if (s16Gain > 34)
    {
        s16Gain = 34;
    }
    if (s16Gain < -63)
    {
        *pGainIdx = 0x7F;
    }
    else
    {
        *pGainIdx = -2 * s16Gain;
    }
    return 0;
}

static int _HalAudDmaFirstInit(void)
{
    HalBachWriteReg(E_BACH_REG_BANK1, 0x88, 0xFFFF, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x98, 0xFFFF, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0001, 0x0001);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0001, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0014, 0x0014);
    return 0;
}

static int _HalAudDmaWrMchInit(void)
{
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x8000, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x0010, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x0001, 0x0001);
    return 0;
}

static int _HalAudIntEnable(void)
{
    HalBachWriteReg(E_BACH_REG_BANK2, 0x0E, 0x0002, 0x0002);
    return 0;
}

static int _HalAudAtopEnableRef(MI_BOOL bEnable)
{
    HalBachWriteReg(E_BACH_REG_BANK4, 0x06, 0x1800, bEnable ? 0x0000 : 0x1800);
    return 0;
}

static int _HalAudDmaSetPhyAddrHigh(CHIP_AIO_DMA_e eAioDma, MI_U32 nBufAddrOffset)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEE, 0x0030, (nBufAddrOffset >> 31) << 4);
            break;

        default:
            return -1;
    }
    return 0;
}

static int _HalAudDmicRegInit(void)
{
    HalBachWriteRegByte(0x15033A, 0xFF, 0x02);
    HalBachWriteRegByte(0x15033B, 0xFF, 0x40);
    HalBachWriteRegByte(0x15033C, 0xFF, 0x04);
    HalBachWriteRegByte(0x15033D, 0xFF, 0x01);
    return 0;
}

static void _MSleep(MI_U32 u32MilliSeconds)
{
    CamOsMsSleep(u32MilliSeconds);
}

static int _HalAudDmaReInit(CHIP_AIO_DMA_e eAioDma)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x2000, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x4000, 0x4000);
            _MSleep(2);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x4000, 0x0000);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x2000, 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x4000, 0x4000);
            _MSleep(2);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x4000, 0x0000);
            break;

        default:
            return -1;
    }
    return 0;
}

static void _UDelay(MI_U32 u32MicroSeconds)
{
    CamOsUsDelay(u32MicroSeconds);
}

static int _HalAudDmaWrIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bOverrun, MI_BOOL bFull)
{
    BachRegBank_e eBank;
    MI_U8         nAddr;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x80;
            break;

        case E_CHIP_AIO_DMA_AI_B:
        case E_CHIP_AIO_DMA_AI_C:
        case E_CHIP_AIO_DMA_AI_D:
        case E_CHIP_AIO_DMA_AI_E:
        case E_CHIP_AIO_DMA_AI_DIRECT_A:
        case E_CHIP_AIO_DMA_AI_DIRECT_B:
            return 0;

        default:
            return -1;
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
    return 0;
}

static int _HalAudDmaRdIntEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bUnderrun, MI_BOOL bEmpty)
{
    BachRegBank_e eBank;
    MI_U8         nAddr;
    MI_U16        nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            eBank = E_BACH_REG_BANK1;
            nAddr = 0x80;
            break;

        case E_CHIP_AIO_DMA_AO_B:
        case E_CHIP_AIO_DMA_AO_C:
        case E_CHIP_AIO_DMA_AO_D:
        case E_CHIP_AIO_DMA_AO_E:
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
        case E_CHIP_AIO_DMA_AO_DIRECT_B:
            return 0;

        default:
            return -1;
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
    return 0;
}

static int _HalAudDmaGetWrInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bOverrun, MI_BOOL *bFull)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x80);
            break;

        default:
            return -1;
    }

    if (nConfigValue & 0x0800)
    {
        *bFull = TRUE;
        g_AudDmaParam[eAioDma].u32XrunIrqCnt++;
    }
    else
    {
        *bFull = FALSE;
    }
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

static int _HalAudDmaGetRdInt(CHIP_AIO_DMA_e eAioDma, MI_BOOL *bUnderrun, MI_BOOL *bEmpty)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x80);
            break;

        default:
            return -1;
    }

    if (nConfigValue & 0x0400)
    {
        *bEmpty = TRUE;
        g_AudDmaParam[eAioDma].u32XrunIrqCnt++;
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
    return 0;
}

static MI_U32 _HalAudDmaGetRawMiuUnitLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    MI_U16 nConfigValue = 0;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x9E);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x1000, 0x0000);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x1000, 0x1000);
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x8E);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x1000, 0x0000);
            break;

        default:
            break;
    }
    return nConfigValue;
}

static int _HalAudDmaWrGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbOverrun, MI_BOOL *pbFull, MI_BOOL *pbLocalFull)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0x90);
            *pbOverrun   = (nConfigValue & 0x0002) ? TRUE : FALSE;
            *pbFull      = (nConfigValue & 0x0020) ? TRUE : FALSE;
            *pbLocalFull = (nConfigValue & 0x0040) ? TRUE : FALSE;
            break;

        default:
            return -1;
    }

    if (*pbLocalFull)
    {
        g_AudDmaParam[eAioDma].u32LocalFullCnt++;
    }
    return 0;
}

static int _HalAudDmaRdGetFlags(CHIP_AIO_DMA_e eAioDma, MI_BOOL *pbUnderrun, MI_BOOL *pbEmtpy, MI_BOOL *pbLocalEmpty)
{
    MI_U16 nConfigValue;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            nConfigValue  = HalBachReadReg(E_BACH_REG_BANK1, 0x90);
            *pbUnderrun   = (nConfigValue & 0x0004) ? TRUE : FALSE;
            *pbEmtpy      = (nConfigValue & 0x0010) ? TRUE : FALSE;
            *pbLocalEmpty = (nConfigValue & 0x0080) ? TRUE : FALSE;
            break;

        default:
            return -1;
    }

    if (*pbLocalEmpty)
    {
        g_AudDmaParam[eAioDma].u32LocalEmptyCnt++;
    }
    return 0;
}

static int _HalAudDmaWrConfigMchCore(EN_CHIP_AI_MCH eMchSet, MI_U16 nChNum, AudMchClkRef_e eMchClkRef,
                                     AudMchSel_e *mch_sel)
{
    MI_U16 nChNumSetting  = 0;
    MI_U16 nClkRefSetting = 0;
    MI_U16 nChSel01       = 0;
    MI_U16 nChSel23       = 0;
    MI_U16 nChSel45       = 0;
    MI_U16 nChSel67       = 0;
    int    ret            = 0;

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
            nClkRefSetting = 1;
            break;
        case E_AUD_MCH_CLK_REF_SRC:
            nClkRefSetting = 3;
            break;
        default:
            return -1;
    }

    ret |= _HalAudDmaGetMchSelConfigValue(0, mch_sel[0], &nChSel01);
    ret |= _HalAudDmaGetMchSelConfigValue(1, mch_sel[1], &nChSel23);
    ret |= _HalAudDmaGetMchSelConfigValue(2, mch_sel[2], &nChSel45);
    ret |= _HalAudDmaGetMchSelConfigValue(3, mch_sel[3], &nChSel67);
    if (ret != 0)
    {
        return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x1000, nChSel67 << 12);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x1000, nChSel45 << 12);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x0C00, nChSel23 << 10);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x0300, nChSel01 << 8);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x00C0, nClkRefSetting << 6);
    HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x000C, nChNumSetting << 2);
    return ret;
}

static int _HalAudAtopAdc(CHIP_AI_ADC_e eAdc, MI_BOOL bEnable)
{
    HalBachWriteReg(E_BACH_REG_BANK4, 0x06, 0x002D, bEnable ? 0x0000 : 0x0025);
    return 0;
}

static int _HalAudAtopEnablePreamp(CHIP_AI_ADC_e eAdc, MI_BOOL bEnable)
{
    HalBachWriteReg(E_BACH_REG_BANK4, 0x06, 0x0180, bEnable ? 0x0000 : 0x0180);
    return 0;
}

static int _HalAudAtopDac(CHIP_AO_DAC_e eDac, MI_BOOL bEnable)
{
    HalBachWriteReg(E_BACH_REG_BANK4, 0x06, 0x0652, bEnable ? 0x0000 : 0x0652);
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
                _MSleep(50);
            }
            else if (!g_nKeepAdcPowerOn)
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
            else if (!g_nKeepDacPowerOn)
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

int HalAudMainDeInit(void)
{
    return 0;
}

int HalAudSetMux(AudMux_e eMux, MI_U8 nChoice)
{
    switch (eMux)
    {
        case E_AUD_MUX_BANK1_06_BIT5:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x06, 0x0020, nChoice ? 0x0020 : 0x0000);
            break;
        case E_AUD_MUX_BANK1_06_BIT4:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x06, 0x0010, nChoice ? 0x0010 : 0x0000);
            break;
        case E_AUD_MUX_BANK1_0E_BIT8:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x0E, 0x0300, nChoice << 8);
            break;
        case E_AUD_MUX_BANK1_0E_BIT10:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x0E, 0x0C00, nChoice << 10);
            break;
        case E_AUD_MUX_BANK2_08_BIT1:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x08, 0x0002, nChoice ? 0x0002 : 0x0000);
            break;
        case E_AUD_MUX_BANK2_96_BIT1:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x96, 0x0002, nChoice ? 0x0002 : 0x0000);
            break;
        case E_AUD_MUX_BANK2_98_BIT1:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x98, 0x0002, nChoice ? 0x0002 : 0x0000);
            break;
        case E_AUD_MUX_BANK2_78_BIT0:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x78, 0x0001, nChoice ? 0x0001 : 0x0000);
            break;
        case E_AUD_MUX_BANK2_2C_BIT2:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x2C, 0x000C, nChoice << 2);
            break;
        case E_AUD_MUX_BANK2_78_BIT1:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x78, 0x0006, nChoice << 1);
            break;
        case E_AUD_MUX_BANK1_CC_BIT8:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xCC, 0x0700, nChoice << 8);
            break;
        case E_AUD_MUX_BANK1_CC_BIT4:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xCC, 0x0070, nChoice << 4);
            break;
        case E_AUD_MUX_BANK2_3C_BIT15:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x3C, 0x8000, nChoice ? 0x8000 : 0x0000);
            break;
        case E_AUD_MUX_BANK1_F0_BIT12:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xF0, 0x3000, nChoice << 12);
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudSetDirectPath(AI_CH_e eAiCh, AO_CH_e eAoCh)
{
    int ret;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
            switch (eAoCh)
            {
                case E_AO_CH_DAC_A_0:
                    ret = HalAudSetMux(E_AUD_MUX_BANK1_06_BIT5, 0);
                    if (ret != 0)
                    {
                        return -1;
                    }
                    ret = HalAudSetMux(E_AUD_MUX_BANK2_08_BIT1, 1);
                    if (ret != 0)
                    {
                        return -1;
                    }
                    ret = HalAudSetMux(E_AUD_MUX_BANK1_0E_BIT10, 1);
                    if (ret != 0)
                    {
                        return -1;
                    }
                    break;

                case E_AO_CH_DAC_B_0:
                    ret = HalAudSetMux(E_AUD_MUX_BANK1_06_BIT5, 0);
                    if (ret != 0)
                    {
                        return -1;
                    }
                    ret = HalAudSetMux(E_AUD_MUX_BANK2_08_BIT1, 1);
                    if (ret != 0)
                    {
                        return -1;
                    }
                    ret = HalAudSetMux(E_AUD_MUX_BANK1_0E_BIT8, 1);
                    if (ret != 0)
                    {
                        return -1;
                    }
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

static int _HalAudSetAoPathCoreDmaA(MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL nUseSrc)
{
    int ret;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
            ret = HalAudSetMux(E_AUD_MUX_BANK1_06_BIT5, 1);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_BANK1_0E_BIT8, 1);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_BANK1_0E_BIT10, 1);
            if (ret != 0)
            {
                return -1;
            }
            break;

        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            ret = HalAudSetMux(E_AUD_MUX_BANK1_06_BIT5, 1);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_BANK2_2C_BIT2, 0);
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

int HalAudSetAoPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL nUseSrc)
{
    int ret;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            ret = _HalAudSetAoPathCoreDmaA(nDmaCh, eAoCh, nUseSrc);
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

static int _HalAudSetAiPathCoreDmaA(MI_U8 nDmaCh, AI_CH_e eAiCh)
{
    int ret;

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
        case E_AI_CH_ADC_C_0:
        case E_AI_CH_ADC_D_0:
            ret = HalAudSetMux(E_AUD_MUX_BANK2_96_BIT1, 1);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_BANK2_3C_BIT15, 0);
            if (ret != 0)
            {
                return -1;
            }
            break;

        case E_AI_CH_DMIC_A_0:
        case E_AI_CH_DMIC_A_1:
            ret = HalAudSetMux(E_AUD_MUX_BANK2_96_BIT1, 1);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudSetMux(E_AUD_MUX_BANK2_3C_BIT15, 1);
            if (ret != 0)
            {
                return -1;
            }
            break;

        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
        case E_AI_CH_I2S_RX_A_0:
        case E_AI_CH_I2S_RX_A_1:
            ret = HalAudSetMux(E_AUD_MUX_BANK2_96_BIT1, 1);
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

int HalAudSetAiPath(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh)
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

        default:
            return -1;
    }
    return 0;
}

int HalAudSrcSetRate(AI_CH_e eAiCh, AudRate_e eRate)
{
    MI_U16 nConfigValue;

    switch (eAiCh)
    {
        case E_AI_CH_ECHO_A_0:
        case E_AI_CH_ECHO_A_1:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    nConfigValue = 0x0000;
                    break;
                case E_AUD_RATE_16K:
                    nConfigValue = 0x4000;
                    break;
                case E_AUD_RATE_32K:
                    nConfigValue = 0x8000;
                    break;
                case E_AUD_RATE_48K:
                    nConfigValue = 0xC000;
                    break;
                default:
                    return -1;
            }
            HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0xC000, nConfigValue);
            break;

        default:
            return -1;
    }
    return 0;
}

int HalAudAtopOpen(CHIP_AIO_ATOP_e eAtop)
{
    int     ret;
    int     i;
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
            return -1;
        }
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
    int     ret;
    int     i;
    MI_BOOL bIsAllAtopOff = TRUE;

    if (g_bAtopStatus[eAtop] != TRUE)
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

    ret = _HalAudAtopSwitch(eAtop, FALSE);
    if (ret != 0)
    {
        return -1;
    }

    if (bIsAllAtopOff)
    {
        ret = _HalAudAtopEnableRef(FALSE);
        if (ret != 0)
        {
            return -1;
        }
    }

    g_bAtopStatus[eAtop] = FALSE;
    return 0;
}

int HalAudAtopMicAmpGain(CHIP_AI_ADC_e eAdc, MI_U16 nSel)
{
    MI_U16 nRegMsk, nPos, nPosExt, nGain;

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
            return -1;
    }

    if (nSel > 5)
    {
        return -1;
    }

    if (nSel < 2)
    {
        nGain = (1 << nPosExt) | (nSel << nPos);
    }
    else
    {
        nGain = (nSel - 2) << nPos;
    }

    HalBachWriteReg(E_BACH_REG_BANK4, 0x10, nRegMsk, nGain);
    return 0;
}

int HalAudAtopSetAdcGain(CHIP_AI_ADC_e eAdc, MI_U16 nSel)
{
    MI_U16 nConfigValue, nRegMsk, nPos, nGain;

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
        HalBachWriteReg(E_BACH_REG_BANK4, 0x10, nConfigValue, 0x0000);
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
        HalBachWriteReg(E_BACH_REG_BANK4, 0x10, nConfigValue, nConfigValue);
    }

    HalBachWriteReg(E_BACH_REG_BANK4, 0x0C, nRegMsk, nGain << nPos);
    return 0;
}

int HalAudAtopSetAdcMux(CHIP_AI_ADC_e eAdc, CHIP_ADC_MUX_e eAdcMux)
{
    switch (eAdc)
    {
        case E_CHIP_AI_ADC_A:
            if (eAdcMux == E_CHIP_ADC_MUX_DIFFERENTIAL_MODE)
            {
                HalBachWriteReg(E_BACH_REG_BANK4, 0x0A, 0x000F, 0x0000);
            }
            else if (eAdcMux == E_CHIP_ADC_MUX_SINGLE_MODE)
            {
                HalBachWriteReg(E_BACH_REG_BANK4, 0x0A, 0x000F, 0x0007);
            }
            break;

        case E_CHIP_AI_ADC_B:
            if (eAdcMux == E_CHIP_ADC_MUX_DIFFERENTIAL_MODE)
            {
                HalBachWriteReg(E_BACH_REG_BANK4, 0x0A, 0x00F0, 0x0000);
            }
            else if (eAdcMux == E_CHIP_ADC_MUX_SINGLE_MODE)
            {
                HalBachWriteReg(E_BACH_REG_BANK4, 0x0A, 0x00F0, 0x0070);
            }
            break;

        default:
            return -1;
    }
    return 0;
}

static int _HalAudAtopInit(void)
{
    HalBachWriteRegByte(0x103400, 0xFF, 0x14);
    HalBachWriteRegByte(0x103401, 0xFF, 0x0A);
    HalBachWriteRegByte(0x103402, 0xFF, 0x30);
    HalBachWriteRegByte(0x103403, 0xFF, 0x00);
    HalBachWriteRegByte(0x103404, 0xFF, 0x80);
    HalBachWriteRegByte(0x103405, 0xFF, 0x00);
    HalBachWriteRegByte(0x103406, 0xFF, 0x00);
    HalBachWriteRegByte(0x103407, 0xFF, 0x00);
    HalBachWriteRegByte(0x103408, 0xFF, 0x00);
    HalBachWriteRegByte(0x103409, 0xFF, 0x00);
    HalBachWriteRegByte(0x10340A, 0xFF, 0x77);
    HalBachWriteRegByte(0x10340B, 0xFF, 0x00);
    HalBachWriteRegByte(0x10340C, 0xFF, 0x00);
    HalBachWriteRegByte(0x10340D, 0xFF, 0x00);
    HalBachWriteRegByte(0x10340E, 0xFF, 0x00);
    HalBachWriteRegByte(0x10340F, 0xFF, 0x00);
    HalBachWriteRegByte(0x103410, 0xFF, 0x00);
    HalBachWriteRegByte(0x103411, 0xFF, 0x30);
    HalBachWriteRegByte(0x103424, 0xFF, 0x00);
    HalBachWriteRegByte(0x103425, 0xFF, 0x00);

    _HalAudAtopSwitch(E_CHIP_AIO_ATOP_ADC_AB, FALSE);
    _HalAudAtopSwitch(E_CHIP_AIO_ATOP_DAC_AB, FALSE);
    HalAudAtopSetAdcMux(E_CHIP_AI_ADC_A, E_CHIP_ADC_MUX_SINGLE_MODE);
    HalAudAtopSetAdcMux(E_CHIP_AI_ADC_B, E_CHIP_ADC_MUX_SINGLE_MODE);
    return 0;
}

int HalAudI2sSetBckInv(MI_BOOL bEnable)
{
    g_bTdmBckInv = bEnable;
    return 0;
}

int HalAudI2sSetTdmDetails(CHIP_AIO_I2S_e eAioI2s)
{
    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x26, 0x0800, g_bTdmBckInv ? 0x0800 : 0x0000);
            break;
        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x26, 0x0800, g_bTdmBckInv ? 0x0800 : 0x0000);
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudI2sSetRate(CHIP_AIO_I2S_e eAioI2s, AudRate_e eRate)
{
    switch (eRate)
    {
        case E_AUD_RATE_8K:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x2C, 0x0003, 0x0000);
            break;
        case E_AUD_RATE_16K:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x2C, 0x0003, 0x0001);
            break;
        case E_AUD_RATE_32K:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x2C, 0x0003, 0x0002);
            break;
        case E_AUD_RATE_48K:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x2C, 0x0003, 0x0003);
            break;
        default:
            break;
    }
    return 0;
}

int HalAudI2sSetTdmMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMode_e enI2sMode)
{
    switch (enI2sMode)
    {
        case E_AUD_I2S_MODE_I2S:
        case E_AUD_I2S_MODE_TDM:
            break;
        default:
            return -1;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
        case E_CHIP_AIO_I2S_TX_A:
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudI2sSetMsMode(CHIP_AIO_I2S_e eAioI2s, AudI2sMsMode_e eMsMode)
{
    switch (eMsMode)
    {
        case E_AUD_I2S_MSMODE_MASTER:
            break;
        default:
            return -1;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
        case E_CHIP_AIO_I2S_TX_A:
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudI2sSetFmt(CHIP_AIO_I2S_e eAioI2s, AudI2sFmt_e enI2sFmt)
{
    MI_U16 nConfigValue;

    switch (enI2sFmt)
    {
        case E_AUD_I2S_FMT_I2S:
            nConfigValue = 0x0000;
            break;
        case E_AUD_I2S_FMT_LEFT_JUSTIFY:
            nConfigValue = 0x4000;
            break;
        default:
            return -1;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x24, 0x4000, nConfigValue);
            break;
        case E_CHIP_AIO_I2S_TX_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x26, 0x4000, nConfigValue);
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudI2sSetWidth(CHIP_AIO_I2S_e eAioI2s, AudBitWidth_e enI2sWidth)
{
    switch (enI2sWidth)
    {
        case E_AUD_BITWIDTH_16:
            break;
        default:
            return -1;
    }

    switch (eAioI2s)
    {
        case E_CHIP_AIO_I2S_RX_A:
        case E_CHIP_AIO_I2S_TX_A:
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudI2sSetChannel(CHIP_AIO_I2S_e eAioI2s, MI_U16 nChannel)
{
    switch (nChannel)
    {
        case 1:
        case 2:
            break;
        default:
            return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK1, 0x01, 0x1000, (nChannel == 2) ? 0x0000 : 0x1000);
    return 0;
}

int HalAudI2sSetWireMode(CHIP_AIO_I2S_e eAioI2s, AudWireMode_e eWireMode)
{
    if (eWireMode != E_AUD_I2S_WIRE_6)
    {
        return -1;
    }
    return 0;
}

static MI_U32 _HalAudI2sPadMuxModeGet(MI_S32 nPad)
{
    MI_S32 aPad[4];

    CamOsMemcpy(aPad, sstar_gpio_padmode_to_padindex(0x77), sizeof(aPad));
    if (aPad[0] == nPad || aPad[1] == nPad || aPad[2] == nPad || aPad[3] == nPad)
    {
        return 0x77;
    }
    CamOsMemcpy(aPad, sstar_gpio_padmode_to_padindex(0x78), sizeof(aPad));
    if (aPad[0] == nPad || aPad[1] == nPad || aPad[2] == nPad || aPad[3] == nPad)
    {
        return 0x78;
    }
    CamOsMemcpy(aPad, sstar_gpio_padmode_to_padindex(0x79), sizeof(aPad));
    if (aPad[0] == nPad || aPad[1] == nPad || aPad[2] == nPad || aPad[3] == nPad)
    {
        return 0x79;
    }
    CamOsMemcpy(aPad, sstar_gpio_padmode_to_padindex(0x7A), sizeof(aPad));
    if (aPad[0] == nPad || aPad[1] == nPad || aPad[2] == nPad || aPad[3] == nPad)
    {
        return 0x7A;
    }
    return 0;
}

int HalAudI2sEnableBck(CHIP_AIO_I2S_e eAioI2s, MI_BOOL bEn)
{
    MI_U32 nPadRx, nPadTx, nPadBck, nPadWck, nMode;

    nPadRx  = drv_padmux_getpad(MDRV_PUSE_I2S0_RXTX_SDI);
    nPadTx  = drv_padmux_getpad(MDRV_PUSE_I2S0_RXTX_SDO);
    nPadBck = drv_padmux_getpad(MDRV_PUSE_I2S0_RXTX_BCK);
    nPadWck = drv_padmux_getpad(MDRV_PUSE_I2S0_RXTX_WCK);

    if (nPadBck == PAD_UNKNOWN || nPadWck == PAD_UNKNOWN)
    {
        return 0;
    }

    nMode = _HalAudI2sPadMuxModeGet(nPadBck);
    if (nMode == 0)
    {
        return 0;
    }

    if (bEn)
    {
        g_nI2sBckRefCnt++;
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                sstar_gpio_pad_val_set((U8)nPadRx, nMode);
                sstar_gpio_pad_val_set((U8)nPadBck, nMode);
                sstar_gpio_pad_val_set((U8)nPadWck, nMode);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                sstar_gpio_pad_val_set((U8)nPadTx, nMode);
                sstar_gpio_pad_val_set((U8)nPadBck, nMode);
                sstar_gpio_pad_val_set((U8)nPadWck, nMode);
                break;
            default:
                break;
        }
    }
    else
    {
        g_nI2sBckRefCnt--;
        switch (eAioI2s)
        {
            case E_CHIP_AIO_I2S_RX_A:
                sstar_gpio_pad_val_set((U8)nPadBck, 0);
                sstar_gpio_pad_val_set((U8)nPadWck, 0);
                sstar_gpio_pad_val_set((U8)nPadRx, 0);
                break;
            case E_CHIP_AIO_I2S_TX_A:
                sstar_gpio_pad_val_set((U8)nPadBck, 0);
                sstar_gpio_pad_val_set((U8)nPadWck, 0);
                sstar_gpio_pad_val_set((U8)nPadTx, 0);
                break;
            default:
                break;
        }
    }
    return 0;
}

int HalAudDmaReset(CHIP_AIO_DMA_e eAioDma)
{
    return _HalAudDmaReInit(eAioDma);
}

int HalAudDmaEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEnable)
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
        return -1;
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
        return -1;
    }
    return 0;
}

int HalAudDmaClearInt(CHIP_AIO_DMA_e eAioDma)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0200, 0x0200);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0200, 0x0000);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0100, 0x0100);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x80, 0x0100, 0x0000);
            break;
        default:
            return -1;
    }
    return 0;
}

MI_U32 HalAudDmaGetLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    MI_U32 nDataCnt;

    nDataCnt = _HalAudDmaGetRawMiuUnitLevelCnt(eAioDma);
    if (eAioDma <= E_CHIP_AIO_DMA_AI_END)
    {
        if (nDataCnt <= 8)
        {
            nDataCnt = 0;
        }
        else
        {
            nDataCnt -= 8;
        }
    }
    else
    {
        if (nDataCnt <= 4)
        {
            nDataCnt = 0;
        }
    }
    return nDataCnt * 8;
}

MI_U32 HalAudDmaGetRawLevelCnt(CHIP_AIO_DMA_e eAioDma)
{
    return _HalAudDmaGetRawMiuUnitLevelCnt(eAioDma) * 8;
}

MI_U32 HalAudDmaTrigLevelCnt(CHIP_AIO_DMA_e eAioDma, MI_U32 nDataSize)
{
    MI_U16 nConfigValue;

    nConfigValue = nDataSize / 8;
    if (nConfigValue == 0)
    {
        return 0;
    }

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x98, 0xFFFF, nConfigValue);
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
            HalBachWriteReg(E_BACH_REG_BANK1, 0x88, 0xFFFF, nConfigValue);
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
    return nConfigValue * 8;
}

int HalAudDmaSetPhyAddr(CHIP_AIO_DMA_e eAioDma, MI_U64 nBufAddrOffset, MI_U32 nBufSize)
{
    int    ret;
    MI_U32 nMiuAddr;
    MI_U32 nMiuSize;

    if (nBufSize >= 0x80000)
    {
        return -1;
    }
    if ((nBufSize & 7) || (nBufAddrOffset & 7))
    {
        return -1;
    }

    ret = _HalAudDmaSetPhyAddrHigh(eAioDma, nBufAddrOffset);
    if (ret != 0)
    {
        return -1;
    }

    nMiuAddr = (MI_U32)nBufAddrOffset / 8;
    nMiuSize = nBufSize / 8;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x92, 0x0FFF, nMiuAddr & 0x0FFF);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x94, 0x7FFF, (nMiuAddr >> 12) & 0x7FFF);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x96, 0xFFFF, nMiuSize);
            break;
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x82, 0x0FFF, nMiuAddr & 0x0FFF);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x84, 0x7FFF, (nMiuAddr >> 12) & 0x7FFF);
            HalBachWriteReg(E_BACH_REG_BANK1, 0x86, 0xFFFF, nMiuSize);
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudDmaAiSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nOverrunTh)
{
    if (nOverrunTh < 8 || nOverrunTh > 0x7FFF8)
    {
        return -1;
    }

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x9A, 0xFFFF, nOverrunTh / 8);
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudDmaAoSetThreshold(CHIP_AIO_DMA_e eAioDma, MI_U32 nUnderrunTh)
{
    if (nUnderrunTh < 8 || nUnderrunTh > 0x7FFF8)
    {
        return -1;
    }

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0x8C, 0xFFFF, nUnderrunTh / 8);
            break;
        default:
            return -1;
    }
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
        return -1;
    }
    return 0;
}

int HalAudAiSetClkRefAndMch(AI_ATTACH_t *aiAttach)
{
    int            i;
    int            ret;
    MHAL_AI_IF_e   aiIf;
    EN_CHIP_AI_MCH eMchSet;
    MI_U16         nChNum     = 0;
    AudMchClkRef_e eMchClkRef = E_AUD_MCH_CLK_REF_NONE;
    AudMchSel_e    mchSel[8]  = {0};

    switch (aiAttach->enAiDma)
    {
        case E_MHAL_AI_DMA_A:
            eMchSet = E_CHIP_AI_MCH_A;
            break;
        default:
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
                if (eMchClkRef == E_AUD_MCH_CLK_REF_DMIC)
                {
                    return -1;
                }
                eMchClkRef = E_AUD_MCH_CLK_REF_ADC;
                break;
            case E_MHAL_AI_IF_DMIC_A_0_1:
                mchSel[i] = E_AUD_MCH_SEL_DMIC01;
                if (eMchClkRef == E_AUD_MCH_CLK_REF_ADC)
                {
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
    MI_BOOL bUseI2s = FALSE;
    int     i;

    for (i = 0; i < 2; i++)
    {
        if (aoAttach->eAoIf[i] & (E_MHAL_AO_IF_I2S_TX_A_0 | E_MHAL_AO_IF_I2S_TX_A_1))
        {
            bUseI2s = TRUE;
        }
    }

    switch (aoAttach->enAoDma)
    {
        case E_MHAL_AO_DMA_A:
            HalBachWriteReg(E_BACH_REG_BANK2, 0x9A, 0x0008, bUseI2s ? 0x0008 : 0x0000);
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudDmaMonoEnable(CHIP_AIO_DMA_e eAioDma, MI_BOOL bEn, MI_BOOL bMonoCopyEn)
{
    MI_U16 nConfigValue = 0;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEE, 0x4000, bEn ? 0x4000 : 0x0000);
            break;

        case E_CHIP_AIO_DMA_AO_A:
            if (bEn)
            {
                nConfigValue |= 0x8000;
            }
            if (bMonoCopyEn)
            {
                nConfigValue |= 0x2000;
            }
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEE, 0xA000, nConfigValue);
            break;

        default:
            return -1;
    }
    return 0;
}

int HalAudDpgaCtrl(EN_CHIP_DPGA eDpga, MI_BOOL bEnable, MI_BOOL bMute, MI_BOOL bFade)
{
    MI_U16        nConfigValue = 0;
    MI_U8         nAddr;
    BachRegBank_e eBank;

    if (eDpga >= E_CHIP_DPGA_TOTAL)
    {
        return -1;
    }
    nAddr = g_aDpgaRegAddr[eDpga];
    eBank = g_aDpgaRegBank[eDpga];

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

    HalBachWriteReg(eBank, nAddr, 0x0007, nConfigValue);
    HalBachWriteReg(eBank, nAddr, 0x0038, 0x0030);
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

int HalAudDpgaSetGain(EN_CHIP_DPGA eDpga, MI_S16 gain, MI_S8 ch)
{
    int           ret;
    MI_S32        nGainIdx = gain;
    MI_U8         nAddr;
    MI_U16        nRegMsk, nValue;
    BachRegBank_e nBank;

    ret = _HalAudDpgaCalGain(gain, &nGainIdx);
    if (ret != 0)
    {
        return -1;
    }

    switch (eDpga)
    {
        case E_CHIP_DPGA_A:
            nBank   = E_BACH_REG_BANK1;
            nAddr   = 0x42;
            nRegMsk = 0xFFFF;
            nValue  = HalBachReadReg(nBank, nAddr);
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
                return -1;
            }
            break;

        case E_CHIP_DPGA_C:
            nBank   = E_BACH_REG_BANK1;
            nAddr   = 0x4A;
            nRegMsk = 0x00FF;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xFF00) | nGainIdx;
            }
            else
            {
                return -1;
            }
            break;

        case E_CHIP_DPGA_E:
            nBank   = E_BACH_REG_BANK1;
            nAddr   = 0x52;
            nRegMsk = 0x00FF;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xFF00) | nGainIdx;
            }
            else
            {
                return -1;
            }
            break;

        case E_CHIP_DPGA_G:
            nBank   = E_BACH_REG_BANK1;
            nAddr   = 0x62;
            nRegMsk = 0xFFFF;
            nValue  = HalBachReadReg(nBank, nAddr);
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
                return -1;
            }
            break;

        case E_CHIP_DPGA_J:
            nBank   = E_BACH_REG_BANK2;
            nAddr   = 0x72;
            nRegMsk = 0xFFFF;
            nValue  = HalBachReadReg(nBank, nAddr);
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
                return -1;
            }
            break;

        default:
            return -1;
    }

    HalBachWriteReg(nBank, nAddr, nRegMsk, nValue);
    return 0;
}

int HalAudDpgaSetGainOffset(EN_CHIP_DPGA eDpga, MI_S8 gainRegValue, MI_S8 ch)
{
    MI_U8         nAddr;
    MI_U8         nGainIdx;
    MI_U16        nRegMsk;
    MI_S16        nValue;
    MI_S8         nGain;
    BachRegBank_e nBank;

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
            nBank   = E_BACH_REG_BANK1;
            nAddr   = 0x40;
            nRegMsk = 0xFFC0;
            nValue  = HalBachReadReg(nBank, nAddr);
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
                return -1;
            }
            break;

        case E_CHIP_DPGA_C:
            nBank   = E_BACH_REG_BANK1;
            nAddr   = 0x48;
            nRegMsk = 0x07C0;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0)
            {
                nValue = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else if (ch == 1)
            {
                nAddr  = 0x50;
                nValue = HalBachReadReg(nBank, nAddr);
                nValue = (nValue & 0xF800) | (nGainIdx << 6);
            }
            else
            {
                return -1;
            }
            break;

        case E_CHIP_DPGA_G:
            nBank   = E_BACH_REG_BANK1;
            nAddr   = 0x60;
            nRegMsk = 0xFFC0;
            nValue  = HalBachReadReg(nBank, nAddr);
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
                return -1;
            }
            break;

        case E_CHIP_DPGA_J:
            nBank   = E_BACH_REG_BANK2;
            nAddr   = 0x70;
            nRegMsk = 0xFFC0;
            nValue  = HalBachReadReg(nBank, nAddr);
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
                return -1;
            }
            break;

        default:
            return -1;
    }

    HalBachWriteReg(nBank, nAddr, nRegMsk, nValue);
    return 0;
}

int HalAudDmaSetRate(CHIP_AIO_DMA_e eAioDma, AudRate_e eRate)
{
    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AI_A:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0000);
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0000);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_G, -3, 0);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_G, -3, 1);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_C, -4, 0);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_C, -4, 1);
                    break;
                case E_AUD_RATE_16K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0100);
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0400);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_G, -3, 0);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_G, -3, 1);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_C, -4, 0);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_C, -4, 1);
                    break;
                case E_AUD_RATE_32K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0200);
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0800);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_G, -3, 0);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_G, -3, 1);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_C, -4, 0);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_C, -4, 1);
                    break;
                case E_AUD_RATE_48K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0300, 0x0300);
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0C00);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_G, 0, 0);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_G, 0, 1);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_C, -1, 0);
                    HalAudDpgaSetGainOffset(E_CHIP_DPGA_C, -1, 1);
                    break;
                default:
                    return -1;
            }
            break;

        case E_CHIP_AIO_DMA_AO_A:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0000);
                    break;
                case E_AUD_RATE_11K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0010);
                    break;
                case E_AUD_RATE_12K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0020);
                    break;
                case E_AUD_RATE_16K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0030);
                    break;
                case E_AUD_RATE_22K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0040);
                    break;
                case E_AUD_RATE_24K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0050);
                    break;
                case E_AUD_RATE_32K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0060);
                    break;
                case E_AUD_RATE_44K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0070);
                    break;
                case E_AUD_RATE_48K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x00F0, 0x0080);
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

int HalAudDpgaSetGainFading(EN_CHIP_DPGA eDpga, MI_U8 nFading, MI_S8 ch)
{
    MI_U8         nAddr;
    MI_U16        nRegMsk, nValue;
    MI_U8         nFadingEn, nFadingValue;
    BachRegBank_e nBank;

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
            nBank   = E_BACH_REG_BANK1;
            nAddr   = 0x40;
            nRegMsk = 0x003A;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0 || ch == 1)
            {
                nValue = (nValue & 0xFFC5) | (nFadingEn << 1) | (nFadingValue << 3);
            }
            else
            {
                return -1;
            }
            break;

        case E_CHIP_DPGA_J:
            nBank   = E_BACH_REG_BANK2;
            nAddr   = 0x70;
            nRegMsk = 0x003A;
            nValue  = HalBachReadReg(nBank, nAddr);
            if (ch == 0 || ch == 1)
            {
                nValue = (nValue & 0xFFC5) | (nFadingEn << 1) | (nFadingValue << 3);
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

int HalAudDigMicEnable(CHIP_AI_DMIC_e eDmic, MI_BOOL bEn, AudMchSel_e eSel)
{
    HalBachWriteReg(E_BACH_REG_BANK2, 0x3A, 0x8000, bEn ? 0x8000 : 0x0000);
    _MSleep(200);
    return 0;
}

int HalAudDigMicSetRate(CHIP_AI_DMIC_e eDmic, AudRate_e eRate)
{
    HalBachWriteReg(E_BACH_REG_BANK2, 0x3A, 0x4000, 0x0000);

    if (g_bDmicBckHigh)
    {
        HalBachWriteReg(E_BACH_REG_BANK2, 0x3A, 0x2000, 0x2000);
        HalBachWriteReg(E_BACH_REG_BANK2, 0x3C, 0x001F, 0x0003);
        HalBachWriteReg(E_BACH_REG_BANK2, 0x3C, 0x1F00, 0x0800);
        switch (eRate)
        {
            case E_AUD_RATE_8K:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x3A, 0x0003, 0x0001);
                break;
            case E_AUD_RATE_16K:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x3A, 0x0003, 0x0002);
                break;
            default:
                return -1;
        }
    }
    else
    {
        HalBachWriteReg(E_BACH_REG_BANK2, 0x3A, 0x2000, 0x0000);
        HalBachWriteReg(E_BACH_REG_BANK2, 0x3C, 0x001F, 0x0001);
        HalBachWriteReg(E_BACH_REG_BANK2, 0x3C, 0x1F00, 0x0400);
        switch (eRate)
        {
            case E_AUD_RATE_8K:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x3A, 0x0003, 0x0000);
                break;
            case E_AUD_RATE_16K:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x3A, 0x0003, 0x0001);
                break;
            case E_AUD_RATE_32K:
                HalBachWriteReg(E_BACH_REG_BANK2, 0x3A, 0x0003, 0x0002);
                break;
            default:
                return -1;
        }
    }

    g_nDmicRate = eRate;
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
            break;
        default:
            return -1;
    }

    if (s8Gain > 4)
    {
        return -1;
    }

    if (g_nDmicRate == E_AUD_RATE_48K || g_nDmicRate == E_AUD_RATE_32K)
    {
        nGain = s8Gain + 1;
    }
    else
    {
        nGain = s8Gain;
    }

    if (ch == 0)
    {
        nRegMsk = 0x0700;
        nPos    = 8;
    }
    else if (ch == 1)
    {
        nRegMsk = 0x7000;
        nPos    = 12;
    }
    else
    {
        return -1;
    }

    HalBachWriteReg(E_BACH_REG_BANK3, 0x42, nRegMsk, nGain << nPos);
    return 0;
}

int HalAudDmaSineGenEnable(MHAL_SineGen_e enSineGen, MI_BOOL bEn)
{
    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AI_DMA_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEA, 0x8000, bEn ? 0x8000 : 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEA, 0x6000, 0x6000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEA, 0x1000, 0x1000);
            break;
        case E_MHAL_SINEGEN_AO_DMA_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEA, 0x8000, bEn ? 0x8000 : 0x0000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEA, 0x6000, 0x6000);
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEA, 0x1000, 0x0000);
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudDmaSineGenSetFreq(MHAL_SineGen_e enSineGen, MI_U8 u8Freq)
{
    if (u8Freq > 0x0F)
    {
        return -1;
    }

    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AI_DMA_A:
        case E_MHAL_SINEGEN_AO_DMA_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEA, 0x000F, u8Freq);
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudDmaSineGenSetGain(MHAL_SineGen_e enSineGen, MI_S8 s8Gain)
{
    if (s8Gain > 0x0F)
    {
        return -1;
    }

    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AI_DMA_A:
        case E_MHAL_SINEGEN_AO_DMA_A:
            HalBachWriteReg(E_BACH_REG_BANK1, 0xEA, 0x00F0, s8Gain << 4);
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudDmaSineGenSetting(MHAL_SineGen_e enSineGen, MI_U8 u8Freq, MI_S8 s8Gain)
{
    int ret;

    if (u8Freq > 0x0F || s8Gain > 0x0F)
    {
        return -1;
    }

    ret = HalAudDmaSineGenSetFreq(enSineGen, u8Freq);
    if (ret != 0)
    {
        return -1;
    }

    ret = HalAudDmaSineGenSetGain(enSineGen, s8Gain);
    if (ret != 0)
    {
        return -1;
    }
    return 0;
}

int HalAudDmaSineGenGetEnable(MHAL_SineGen_e enSineGen, MI_BOOL *pbEn)
{
    MI_U16 nConfigValue;

    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AI_DMA_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0xEA);
            if ((nConfigValue & 0x8000) && ((nConfigValue & 0x7000) == 0x7000))
            {
                *pbEn = TRUE;
            }
            else
            {
                *pbEn = FALSE;
            }
            break;
        case E_MHAL_SINEGEN_AO_DMA_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0xEA);
            if ((nConfigValue & 0x8000) && ((nConfigValue & 0x7000) == 0x6000))
            {
                *pbEn = TRUE;
            }
            else
            {
                *pbEn = FALSE;
            }
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudDmaSineGenGetSetting(MHAL_SineGen_e enSineGen, MI_U8 *pu8Freq, MI_S8 *ps8Gain)
{
    MI_U16 nConfigValue;

    switch (enSineGen)
    {
        case E_MHAL_SINEGEN_AI_DMA_A:
        case E_MHAL_SINEGEN_AO_DMA_A:
            nConfigValue = HalBachReadReg(E_BACH_REG_BANK1, 0xEA);
            *ps8Gain     = (nConfigValue & 0x00F0) >> 4;
            *pu8Freq     = nConfigValue & 0x000F;
            break;
        default:
            return -1;
    }
    return 0;
}

int HalAudGetAoPathInfo(int nAoId, MI_BOOL lsLeft, int *nMixId, int *nMuxId, MI_BOOL *nSrcUse, int *nDmaSampleRate,
                        int *nCache, int *nWrPos, int *nSetCache)
{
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
    return 0;
}

void HalDtsSetHpf(AudHpfDev_e eHfpDev, MI_U8 level, MI_U8 eHpfBp)
{
    g_nHpfBp    = eHpfBp;
    g_nHpfLevel = level;
}

MI_BOOL HalAudSetHpf(AudHpfDev_e eHfpDev, MI_U8 level, MI_U8 eHpfBp)
{
    MI_U8 nCoef = 0;

    switch (eHfpDev)
    {
        case E_AUD_HPF_ADC1:
            if (eHpfBp > 15)
            {
                eHpfBp = 15;
            }
            if (level)
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x00, 0x0C00, (eHpfBp & 1) ? 0x0000 : 0x0800);
                nCoef = (15 - eHpfBp) >> 1;
            }
            else
            {
                HalBachWriteReg(E_BACH_REG_BANK1, 0x00, 0x0C00, 0x0C00);
            }
            HalBachWriteReg(E_BACH_REG_BANK1, 0x08, 0xF000, nCoef << 12);
            break;
        default:
            return FALSE;
    }
    return TRUE;
}

static int _HalAudSysInit(void)
{
    _HalAudAtopInit();

    HalBachWriteReg(E_BACH_REG_BANK1, 0x00, 0x4000, 0x4000);
    _UDelay(20);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x00, 0x4000, 0x0000);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x04, 0x8000, 0x8000);
    _UDelay(1);
    HalBachWriteReg(E_BACH_REG_BANK1, 0x04, 0x8000, 0x0000);

    HalBachWriteRegByte(0x150200, 0xFF, 0xFF);
    HalBachWriteRegByte(0x150201, 0xFF, 0x89);
    HalBachWriteRegByte(0x150202, 0xFF, 0x88);
    HalBachWriteRegByte(0x150203, 0xFF, 0xFF);
    HalBachWriteRegByte(0x150206, 0xFF, 0xB4);
    HalBachWriteRegByte(0x150207, 0xFF, 0x19);
    HalBachWriteRegByte(0x150208, 0xFF, 0x00);
    HalBachWriteRegByte(0x150209, 0xFF, 0xF0);
    HalBachWriteRegByte(0x15020A, 0xFF, 0x00);
    HalBachWriteRegByte(0x15020B, 0xFF, 0x80);
    HalBachWriteRegByte(0x15020C, 0xFF, 0x9A);
    HalBachWriteRegByte(0x15020D, 0xFF, 0xC0);
    HalBachWriteRegByte(0x15020E, 0xFF, 0x5A);
    HalBachWriteRegByte(0x15020F, 0xFF, 0x55);
    HalBachWriteRegByte(0x150212, 0xFF, 0x09);
    HalBachWriteRegByte(0x150213, 0xFF, 0x02);
    HalBachWriteRegByte(0x150214, 0xFF, 0x00);
    HalBachWriteRegByte(0x150215, 0xFF, 0x00);
    HalBachWriteRegByte(0x150216, 0xFF, 0x7D);
    HalBachWriteRegByte(0x150217, 0xFF, 0x00);
    HalBachWriteRegByte(0x15023A, 0xFF, 0x1D);
    HalBachWriteRegByte(0x15023B, 0xFF, 0x02);
    HalBachWriteRegByte(0x15023A, 0xFF, 0x00);
    HalBachWriteRegByte(0x15023B, 0xFF, 0x00);
    HalBachWriteRegByte(0x15031C, 0xFF, 0x03);
    HalBachWriteRegByte(0x15031D, 0xFF, 0x00);
    HalBachWriteRegByte(0x15032C, 0xFF, 0x03);
    HalBachWriteRegByte(0x15031D, 0xFF, 0x00);
    HalBachWriteRegByte(0x150226, 0xFF, 0x00);
    HalBachWriteRegByte(0x150227, 0xFF, 0xD4);
    HalBachWriteRegByte(0x150248, 0xFF, 0x07);
    HalBachWriteRegByte(0x150249, 0xFF, 0x00);
    HalBachWriteRegByte(0x150250, 0xFF, 0x07);
    HalBachWriteRegByte(0x15031A, 0xFF, 0xC0);
    HalBachWriteRegByte(0x150280, 0x80, 0x80);

    HalAudSetHpf(E_AUD_HPF_ADC1, g_nHpfLevel, g_nHpfBp);
    return 0;
}

int HalAudMainInit(void)
{
    _HalAudSysInit();
    _HalAudDmicRegInit();
    _HalAudDmaFirstInit();
    _HalAudDmaWrMchInit();
    _HalAudDpgaInit();
    _HalAudIntEnable();
    HalAudI2sEnableBck(E_CHIP_AIO_I2S_TX_A, FALSE);
    HalAudI2sEnableBck(E_CHIP_AIO_I2S_RX_A, FALSE);
    return 0;
}

int HalAudI2sSaveTdmBckInv(AUDIO_TDM_e nTdm, MI_BOOL bEnable)
{
    HalBachWriteReg(E_BACH_REG_BANK1, 0x26, 0x0800, bEnable ? 0x0800 : 0x0000);
    return 0;
}

MI_BOOL HalAudDigMicBckMode(MI_U32 nMode)
{
    if (nMode == 2)
    {
        g_bDmicBckHigh = FALSE;
    }
    else
    {
        g_bDmicBckHigh = TRUE;
    }
    return TRUE;
}

MI_BOOL HalAudSetAnalogPower(CHIP_AIO_ATOP_e eAtop, MI_BOOL bEn)
{
    if (eAtop == E_CHIP_AIO_ATOP_ADC_AB)
    {
        g_nKeepAdcPowerOn = bEn;
    }
    else if (eAtop == E_CHIP_AIO_ATOP_DAC_AB)
    {
        g_nKeepDacPowerOn = bEn;
    }
    return TRUE;
}

int HalAudAoSetChannelMode(CHIP_AIO_DMA_e eAioDma, MI_BOOL bIsOnlyEvenCh, AudAoChMode_e enChMode)
{
    return 0;
}

int HalAudAiSetGain(AI_CH_e eAiCh, MI_S16 s16Gain)
{
    int    ret;
    MI_U16 nMicGain, nAdcGain;

    if (s16Gain < 0 || s16Gain > 21)
    {
        return -1;
    }

    switch (eAiCh)
    {
        case E_AI_CH_ADC_A_0:
        case E_AI_CH_ADC_B_0:
            nAdcGain = g_aMicInCombineGainTable[s16Gain][0];
            nMicGain = g_aMicInCombineGainTable[s16Gain][1];
            ret      = HalAudAtopSetAdcGain(eAiCh, nAdcGain);
            if (ret != 0)
            {
                return -1;
            }
            ret = HalAudAtopMicAmpGain(eAiCh, nMicGain);
            if (ret != 0)
            {
                return -1;
            }
            break;

        default:
            break;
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
        default:
            return -1;
    }

    switch (eAiIf)
    {
        case E_MHAL_AI_IF_ADC_A_0_B_0:
            switch (eRate)
            {
                case E_AUD_RATE_8K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0000);
                    break;
                case E_AUD_RATE_16K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0400);
                    break;
                case E_AUD_RATE_32K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0800);
                    break;
                case E_AUD_RATE_48K:
                    HalBachWriteReg(E_BACH_REG_BANK1, 0x02, 0x0C00, 0x0C00);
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

int HalAudAiSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AI_CH_e eAiCh, MI_S16 s16Gain)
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
            dpga   = E_CHIP_DPGA_E;
            dpgaCh = 0;
            break;
        case E_AI_CH_ECHO_A_0:
            dpga   = E_CHIP_DPGA_G;
            dpgaCh = 0;
            break;
        case E_AI_CH_ECHO_A_1:
            dpga   = E_CHIP_DPGA_G;
            dpgaCh = 1;
            break;
        default:
            return 0;
    }

    g_nDpgaGain[dpga][dpgaCh] = s16Gain;
    ret                       = HalAudDpgaSetGain(dpga, s16Gain, dpgaCh);
    if (ret != 0)
    {
        return -1;
    }
    return 0;
}

int HalAudAoSetDpgaGain(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_S16 s16Gain, MI_U8 nFading)
{
    int ret;
    int dpgaCh;
    int dpga;

    switch (eAioDma)
    {
        case E_CHIP_AIO_DMA_AO_A:
        case E_CHIP_AIO_DMA_AO_DIRECT_A:
        case E_CHIP_AIO_DMA_AO_DIRECT_B:
            break;
        default:
            return -1;
    }

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            dpga   = E_CHIP_DPGA_A;
            dpgaCh = nDmaCh & 1;
            break;
        default:
            return -1;
    }

    ret = HalAudDpgaSetGainFading(dpga, nFading, dpgaCh);
    if (ret != 0)
    {
        return -1;
    }

    g_nDpgaGain[dpga][dpgaCh] = s16Gain;
    ret                       = HalAudDpgaSetGain(dpga, s16Gain, dpgaCh);
    if (ret != 0)
    {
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
        case E_AI_CH_DMIC_A_0:
            dpga   = E_CHIP_DPGA_C;
            dpgaCh = 0;
            break;
        case E_AI_CH_ADC_B_0:
        case E_AI_CH_DMIC_A_1:
            dpga   = E_CHIP_DPGA_E;
            dpgaCh = 0;
            break;
        case E_AI_CH_ECHO_A_0:
            dpga   = E_CHIP_DPGA_G;
            dpgaCh = 0;
            break;
        case E_AI_CH_ECHO_A_1:
            dpga   = E_CHIP_DPGA_G;
            dpgaCh = 1;
            break;
        default:
            return 0;
    }

    if (bEn)
    {
        ret = HalAudDpgaSetGain(dpga, DPGA_MUTE, dpgaCh);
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

int HalAudAoSetDpgaMute(CHIP_AIO_DMA_e eAioDma, MI_U8 nDmaCh, AO_CH_e eAoCh, MI_BOOL bEn, MI_U8 nFading)
{
    int ret = 0;
    int dpgaCh;
    int dpga;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
        case E_AO_CH_DAC_B_0:
        case E_AO_CH_ECHO_A_0:
        case E_AO_CH_ECHO_A_1:
        case E_AO_CH_I2S_TX_A_0:
        case E_AO_CH_I2S_TX_A_1:
            dpga   = E_CHIP_DPGA_A;
            dpgaCh = nDmaCh & 1;
            break;
        default:
            return 0;
    }

    ret |= HalAudDpgaSetGainFading(dpga, nFading, dpgaCh);
    if (bEn)
    {
        ret |= HalAudDpgaSetGain(dpga, DPGA_MUTE, dpgaCh);
    }
    else
    {
        ret |= HalAudDpgaSetGain(dpga, g_nDpgaGain[dpga][dpgaCh], dpgaCh);
    }
    return ret;
}

int HalAudDirectSetDpgaGain(AI_CH_e eAiCh, AO_CH_e eAoCh, MI_S16 s16Gain)
{
    int ret;

    if (eAiCh == E_AI_CH_ADC_C_0 && eAoCh == E_AO_CH_DAC_A_0)
    {
        ret = HalAudDpgaSetGain(E_CHIP_DPGA_A, s16Gain, 0);
        if (ret != 0)
        {
            return -1;
        }
        return 0;
    }
    return -1;
}

int HalAudConfigDigMicParam(CHIP_AI_DMIC_e eChipDmic, DigMicParam_t *ptDigMicParam)
{
    int       ret;
    AudRate_e eRate;

    switch (ptDigMicParam->nSampleRate)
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
            return -1;
    }

    ret = HalAudDigMicSetRate(eChipDmic, eRate);
    if (ret != 0)
    {
        return -1;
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
        default:
            return -1;
    }

    ret = HalAudDigMicSetRate(eChipDmic, eRate);
    if (ret != 0)
    {
        return -1;
    }
    return 0;
}

int HalAudConfigDigMicChNum(CHIP_AI_DMIC_e eChipDmic, u8 nChNum)
{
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
            return -1;
    }

    ret = HalAudSrcSetRate(eAiCh, eRate);
    if (ret != 0)
    {
        return -1;
    }
    return 0;
}

int HalAudAoIfMultiAttachAction(AO_CH_e eAoCh, MI_U8 nAttachCount)
{
    int ret;

    switch (eAoCh)
    {
        case E_AO_CH_DAC_A_0:
            if (nAttachCount == 0)
            {
                ret = HalAudSetMux(E_AUD_MUX_BANK1_CC_BIT8, 0);
                if (ret != 0)
                {
                    return -1;
                }
            }
            break;
        case E_AO_CH_DAC_B_0:
            if (nAttachCount == 0)
            {
                ret = HalAudSetMux(E_AUD_MUX_BANK1_CC_BIT4, 0);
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

void HalDtsKeepAdcPowerOn(MI_U8 u8AdcPowerOn)
{
    g_nKeepAdcPowerOn = u8AdcPowerOn;
}

void HalDtsKeepDacPowerOn(MI_U8 u8DacPowerOn)
{
    g_nKeepDacPowerOn = u8DacPowerOn;
}
