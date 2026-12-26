#include "mi_print.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mhal_audio.h"
#include "mhal_audio_common.h"
#include "cam_os_wrapper.h"
#include "mi_ai_common.h"
#include "mi_ai_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_module_define.h"



extern char        *g_aIfMapToStr[E_MI_AI_IF_MAX + 1];
extern MHAL_AI_IF_e g_aMiIfMapToMhalIf[E_MI_AI_IF_MAX + 1];

MHAL_AI_Dma_e MI_AI_COMMON_MiDevToMhalDev(MI_U16 u16DevId)
{
    switch (u16DevId)
    {
        case MI_AUDIO_PASSTHROUGH_DEV_1:
            return E_MHAL_AI_DMA_DIRECT_A;
        case MI_AUDIO_PASSTHROUGH_DEV_2:
            return E_MHAL_AI_DMA_DIRECT_B;
        default:
            return (MHAL_AI_Dma_e)u16DevId;
    }
}

MI_U32 MI_AI_COMMON_SoundModeToChannelCount(MI_AUDIO_SoundMode_e enSoundMode)
{
    switch (enSoundMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
            return 1;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            return 2;
        case E_MI_AUDIO_SOUND_MODE_4CH:
            return 4;
        case E_MI_AUDIO_SOUND_MODE_6CH:
            return 6;
        case E_MI_AUDIO_SOUND_MODE_8CH:
            return 8;
        case E_MI_AUDIO_SOUND_MODE_10CH:
            return 10;
        case E_MI_AUDIO_SOUND_MODE_12CH:
            return 12;
        case E_MI_AUDIO_SOUND_MODE_14CH:
            return 14;
        case E_MI_AUDIO_SOUND_MODE_16CH:
            return 16;
        default:
            return 0;
    }
}

MI_S32 MI_AI_COMMON_I2sIfToI2sSet(MI_AI_If_e enAiI2sIf)
{
    switch (enAiI2sIf)
    {
        case E_MI_AI_IF_I2S_A_01 ... E_MI_AI_IF_I2S_A_ef:
            return 0;
        case E_MI_AI_IF_I2S_B_01 ... E_MI_AI_IF_I2S_B_ef:
            return 1;
        case E_MI_AI_IF_I2S_C_01 ... E_MI_AI_IF_I2S_C_ef:
            return 2;
        case E_MI_AI_IF_I2S_D_01 ... E_MI_AI_IF_I2S_D_ef:
            return 3;
        default:
            return -1;
    }
}

static MHAL_SineGen_e _MI_AI_COMMON_MapMiSinGenToMhalSinGenId(MI_U8 u8SinGenId)
{
    switch (u8SinGenId)
    {
        case 10:
            return E_MHAL_SINEGEN_AI_IF_DMIC_A;
        case 11:
            return E_MHAL_SINEGEN_AI_IF_AMIC_A;
        case 12:
            return E_MHAL_SINEGEN_AI_IF_AMIC_B;
        case 13:
            return E_MHAL_SINEGEN_AI_IF_I2S_RX;
        default:
            return (MHAL_SineGen_e)u8SinGenId;
    }
}

static MHAL_SineGen_Freq_e _MI_AI_COMMON_GetSinGenFreq(MI_AUDIO_SampleRate_e enSampleRate)
{
    switch (enSampleRate)
    {
        case E_MI_AUDIO_SAMPLE_RATE_8000:
            return E_MHAL_SINEGEN_FREQ_6000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_11025:
        case E_MI_AUDIO_SAMPLE_RATE_12000:
            return E_MHAL_SINEGEN_FREQ_4000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_16000:
            return E_MHAL_SINEGEN_FREQ_3000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_22050:
        case E_MI_AUDIO_SAMPLE_RATE_24000:
            return E_MHAL_SINEGEN_FREQ_2000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_32000:
            return E_MHAL_SINEGEN_FREQ_1500HZ;
        case E_MI_AUDIO_SAMPLE_RATE_44100:
        case E_MI_AUDIO_SAMPLE_RATE_48000:
            return E_MHAL_SINEGEN_FREQ_1000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_96000:
            return E_MHAL_SINEGEN_FREQ_500HZ;
        case E_MI_AUDIO_SAMPLE_RATE_192000:
            return E_MHAL_SINEGEN_FREQ_250HZ;
        default:
            return E_MHAL_SINEGEN_FREQ_6000HZ;
    }
}

MI_S32 MI_AI_COMMON_IfToStr(MI_AI_If_e enAiIf, char *ifStr, MI_U32 u32StrBufSize)
{
    if (enAiIf <= E_MI_AI_IF_NONE || enAiIf >= E_MI_AI_IF_MAX)
    {
        DBG_ERR(143, "[%s:%d] invalid interface[%d].\n", __func__, 143, enAiIf);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    if (ifStr == NULL)
    {
        DBG_ERR(144, "[%s:%d] null pointer.\n", __func__, 144);
        return MI_AI_ERR_NULL_PTR;
    }
    if (u32StrBufSize == 0)
    {
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    CamOsSnprintf(ifStr, u32StrBufSize - 1, "%s", g_aIfMapToStr[enAiIf]);
    return MI_SUCCESS;
}

MHAL_AI_IF_e MI_AI_COMMON_MiIfToMhalIf(MI_AI_If_e enAiIf)
{
    return g_aMiIfMapToMhalIf[enAiIf];
}

MI_S32 MI_AI_COMMON_MhalGetCurrDataLen(MI_U16 u16DevId, MI_U32 *pu32DmaBusySize)
{
    MHAL_AI_Dma_e enAiDma = MI_AI_COMMON_MiDevToMhalDev(u16DevId);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_GetCurrDataLen(enAiDma, pu32DmaBusySize);
}

MI_S32 MI_AI_COMMON_MhalSetIfGain(MI_AI_If_e enAiIf, MI_S16 s16LeftGain, MI_S16 s16RightGain)
{
    MHAL_AI_IF_e enMhalIf = MI_AI_COMMON_MiIfToMhalIf(enAiIf);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_If_Gain(enMhalIf, s16LeftGain, s16RightGain);
}

MI_S32 MI_AI_COMMON_MhalSetIfMute(MI_AI_If_e enAiIf, MI_BOOL bLeftMute, MI_BOOL bRightMute)
{
    MHAL_AI_IF_e enMhalIf = MI_AI_COMMON_MiIfToMhalIf(enAiIf);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_If_Mute(enMhalIf, bLeftMute, bRightMute);
}

MI_S32 MI_AI_COMMON_MhalDpgaGain(MI_U16 u16DevId, MI_U8 u8ChId, MI_S16 s16Gain)
{
    MHAL_AI_Dma_e enAiDma = MI_AI_COMMON_MiDevToMhalDev(u16DevId);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Dpga_Gain(enAiDma, u8ChId, s16Gain);
}

MI_S32 MI_AI_COMMON_MhalDpgaMute(MI_U16 u16DevId, MI_U8 u8ChId, MI_BOOL bDpgaMute)
{
    MHAL_AI_Dma_e enAiDma = MI_AI_COMMON_MiDevToMhalDev(u16DevId);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AI_Dpga_Mute(enAiDma, u8ChId, bDpgaMute);
}

MI_S32 MI_AI_COMMON_MhalSineGenStart(MI_U8 u8SinGenIdx, MI_AUDIO_SampleRate_e enSampleRate, MI_S8 s8Gain)
{
    MHAL_SineGen_e     enMhalSineGen;
    MHAL_SineGen_Cfg_t stSinGenCfg;

    enMhalSineGen      = _MI_AI_COMMON_MapMiSinGenToMhalSinGenId(u8SinGenIdx);
    CamOsMemset(&stSinGenCfg, 0, sizeof(stSinGenCfg));
    stSinGenCfg.enFreq = _MI_AI_COMMON_GetSinGenFreq(enSampleRate);
    stSinGenCfg.s8Gain = s8Gain;
    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_SineGen_Start(enMhalSineGen, &stSinGenCfg);
}

MI_S32 MI_AI_COMMON_MhalSineGenStop(MI_U8 u8SinGenIdx)
{
    MHAL_SineGen_e enSineGen = _MI_AI_COMMON_MapMiSinGenToMhalSinGenId(u8SinGenIdx);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_SineGen_Stop(enSineGen);
}

MI_S32 MI_AI_COMMON_MhalSetI2sRxChSwap(MI_AI_If_e enAiIf, MI_BOOL bSwap_0_2, MI_BOOL bSwap_0_4, MI_BOOL bSwap_L_R, MI_BOOL bSwap_0_8)
{
    MHAL_AI_IF_e enMhalIf = MI_AI_COMMON_MiIfToMhalIf(enAiIf);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_I2sRxChSwap(enMhalIf, bSwap_0_2, bSwap_0_4, bSwap_L_R, bSwap_0_8);
}

MI_S32 MI_AI_COMMON_MhalSetDmicShareI2sClk(MI_BOOL bShareClk)
{
    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_DmicBckExtMode(bShareClk);
}

MI_S32 MI_AI_COMMON_MhalSetMicHpf(MI_AI_If_e enAiIf, MI_U16 u16HpfFreq)
{
    MHAL_AI_IF_e enMhalIf = MI_AI_COMMON_MiIfToMhalIf(enAiIf);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_SetMicHpf(enMhalIf, u16HpfFreq);
}
