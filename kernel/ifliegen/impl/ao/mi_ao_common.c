#include "mi_print.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mhal_audio.h"
#include "mhal_audio_common.h"
#include "cam_os_wrapper.h"
#include "mi_ao_common.h"
#include "mi_ao_datatype.h"
#include "mi_ao_impl_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_module_define.h"



MI_S32 MI_AO_COMMON_GetIfIndex(MI_AO_If_e enAoIf)
{
    MI_S32 s32IfIndex;

    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
            s32IfIndex = 0;
            break;
        case E_MI_AO_IF_DAC_CD:
            s32IfIndex = 1;
            break;
        case E_MI_AO_IF_I2S_A:
        case E_MI_AO_IF_I2S_A_SRC:
            s32IfIndex = 2;
            break;
        case E_MI_AO_IF_I2S_B:
        case E_MI_AO_IF_I2S_B_SRC:
            s32IfIndex = 3;
            break;
        case E_MI_AO_IF_ECHO_A:
            s32IfIndex = 4;
            break;
        case E_MI_AO_IF_HDMI_A:
            s32IfIndex = 5;
            break;
        case E_MI_AO_IF_I2S_C:
        case E_MI_AO_IF_I2S_C_SRC:
            s32IfIndex = 6;
            break;
        default:
            s32IfIndex = -1;
            break;
    }
    return s32IfIndex;
}

MHAL_AO_Dma_e MI_AO_COMMON_MiDevToMhalDev(MI_U16 u16DevId)
{
    switch (u16DevId)
    {
        case MI_AUDIO_PASSTHROUGH_DEV_1:
            return E_MHAL_AO_DMA_DIRECT_A;
        case MI_AUDIO_PASSTHROUGH_DEV_2:
            return E_MHAL_AO_DMA_DIRECT_B;
        default:
            return (MHAL_AO_Dma_e)u16DevId;
    }
}

MHAL_AO_ChMode_e MI_AO_COMMON_GetMhalChannelModeFromMiChannelMode(MI_AO_ChannelMode_e enChannelMode)
{
    switch (enChannelMode)
    {
        case E_MI_AO_CHANNEL_MODE_STEREO:
            return E_MHAL_AO_CH_MODE_STEREO;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_MONO:
            return E_MHAL_AO_CH_MODE_DOUBLE_MONO;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT:
            return E_MHAL_AO_CH_MODE_DOUBLE_LEFT;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT:
            return E_MHAL_AO_CH_MODE_DOUBLE_RIGHT;
        case E_MI_AO_CHANNEL_MODE_EXCHANGE:
            return E_MHAL_AO_CH_MODE_EXCHANGE;
        case E_MI_AO_CHANNEL_MODE_ONLY_LEFT:
            return E_MHAL_AO_CH_MODE_ONLY_LEFT;
        case E_MI_AO_CHANNEL_MODE_ONLY_RIGHT:
            return E_MHAL_AO_CH_MODE_ONLY_RIGHT;
        default:
            return E_MHAL_AO_CH_MODE_STEREO;
    }
}

MI_S32 MI_AO_COMMON_I2sIfToI2sSet(MI_AO_If_e enAoI2sIf)
{
    switch (enAoI2sIf)
    {
        case E_MI_AO_IF_I2S_A:
            return 0;
        case E_MI_AO_IF_I2S_B:
            return 1;
        case E_MI_AO_IF_I2S_C:
            return 2;
        default:
            return -1;
    }
}

MI_S32 MI_AO_COMMON_IfToStr(MI_AO_If_e enAoIf, char *ifStr, MI_U32 u32StrBufSize)
{
    if (ifStr == NULL)
    {
        DBG_ERR(149, "Invalid parameter! NULL pointer.\n");
        return MI_AO_ERR_NULL_PTR;
    }
    if (u32StrBufSize == 0)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    switch (enAoIf)
    {
        default:
            CamOsSnprintf(ifStr, u32StrBufSize - 1, "%s", "NONE");
            break;
        case E_MI_AO_IF_DAC_AB:
            CamOsSnprintf(ifStr, u32StrBufSize - 1, "%s", "DAC_AB");
            break;
        case E_MI_AO_IF_DAC_CD:
            CamOsSnprintf(ifStr, u32StrBufSize - 1, "%s", "DAC_CD");
            break;
        case E_MI_AO_IF_I2S_A:
        case E_MI_AO_IF_I2S_A_SRC:
            CamOsSnprintf(ifStr, u32StrBufSize - 1, "%s", "I2S_A");
            break;
        case E_MI_AO_IF_I2S_B:
        case E_MI_AO_IF_I2S_B_SRC:
            CamOsSnprintf(ifStr, u32StrBufSize - 1, "%s", "I2S_B");
            break;
        case E_MI_AO_IF_I2S_C:
        case E_MI_AO_IF_I2S_C_SRC:
            CamOsSnprintf(ifStr, u32StrBufSize - 1, "%s", "I2S_B");
            CamOsSnprintf(ifStr, u32StrBufSize - 1, "%s", "I2S_C");
            break;
        case E_MI_AO_IF_ECHO_A:
            CamOsSnprintf(ifStr, u32StrBufSize - 1, "%s", "ECHO_A");
            break;
        case E_MI_AO_IF_HDMI_A:
            CamOsSnprintf(ifStr, u32StrBufSize - 1, "%s", "HDMI_A");
            break;
    }
    return MI_SUCCESS;
}

MI_S32 MI_AO_COMMON_GetMhalIfFromMiIf(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf, MHAL_AO_IF_e *penMhalRightIf)
{
    if (penMhalLeftIf == NULL)
    {
        DBG_ERR(200, "Invalid parameter! NULL pointer.\n");
        return MI_AO_ERR_NULL_PTR;
    }
    if (penMhalRightIf == NULL)
    {
        DBG_ERR(201, "Invalid parameter! NULL pointer.\n");
        return MI_AO_ERR_NULL_PTR;
    }
    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
            *penMhalLeftIf  = E_MHAL_AO_IF_DAC_A_0;
            *penMhalRightIf = E_MHAL_AO_IF_DAC_B_0;
            break;
        case E_MI_AO_IF_DAC_CD:
            *penMhalLeftIf  = E_MHAL_AO_IF_DAC_C_0;
            *penMhalRightIf = E_MHAL_AO_IF_DAC_D_0;
            break;
        case E_MI_AO_IF_I2S_A:
        case E_MI_AO_IF_I2S_A_SRC:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_A_0;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_A_1;
            break;
        case E_MI_AO_IF_I2S_B:
        case E_MI_AO_IF_I2S_B_SRC:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_B_0;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_B_1;
            break;
        case E_MI_AO_IF_I2S_C:
        case E_MI_AO_IF_I2S_C_SRC:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_C_0;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_C_1;
            break;
        case E_MI_AO_IF_ECHO_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_ECHO_A_0;
            *penMhalRightIf = E_MHAL_AO_IF_ECHO_A_1;
            break;
        case E_MI_AO_IF_HDMI_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_HDMI_A_0;
            *penMhalRightIf = E_MHAL_AO_IF_HDMI_A_1;
            break;
        default:
            *penMhalLeftIf  = E_MHAL_AO_IF_NONE;
            *penMhalRightIf = E_MHAL_AO_IF_NONE;
            break;
    }
    return MI_SUCCESS;
}

static MHAL_AUDIO_GainFading_e _MI_AO_COMMON_GetMhalFadingFromMiFading(MI_AO_GainFading_e enFading)
{
    if (enFading > E_MI_AO_GAIN_FADING_64_SAMPLE)
    {
        DBG_ERR(270, "[%s:%d] invalid dpga gain fading[%d].\n", __func__, 270, enFading);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    switch (enFading)
    {
        case E_MI_AO_GAIN_FADING_1_SAMPLE ... E_MI_AO_GAIN_FADING_64_SAMPLE:
            return (MHAL_AUDIO_GainFading_e)enFading;
        default:
            return (MHAL_AUDIO_GainFading_e)E_MI_AO_GAIN_FADING_OFF;
    }
}

static MI_S32 _MI_AO_COMMON_MhalGetIfToStr(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_BOOL bLeft, char *str, MI_U32 u32StrSize)
{
    MHAL_AO_IF_e enIfs;

    if (pDevImplStatus == NULL)
    {
        DBG_ERR(314, "Invalid parameter! NULL pointer.\n");
        return MI_AO_ERR_NULL_PTR;
    }
    if (str == NULL)
    {
        DBG_ERR(315, "Invalid parameter! NULL pointer.\n");
        return MI_AO_ERR_NULL_PTR;
    }
    enIfs = bLeft ? pDevImplStatus->enLeftAoIf : pDevImplStatus->enRightAoIf;
    if (u32StrSize == 0)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    CamOsMemset(str, 0, u32StrSize);
    if (enIfs & E_MHAL_AO_IF_DAC_A_0)
    {
        CamOsStrcat(str, " DAC_A_0");
    }
    if (enIfs & E_MHAL_AO_IF_DAC_B_0)
    {
        CamOsStrcat(str, " DAC_B_0");
    }
    if (enIfs & E_MHAL_AO_IF_DAC_C_0)
    {
        CamOsStrcat(str, " DAC_C_0");
    }
    if (enIfs & E_MHAL_AO_IF_DAC_D_0)
    {
        CamOsStrcat(str, " DAC_D_0");
    }
    if (enIfs & E_MHAL_AO_IF_HDMI_A_0)
    {
        CamOsStrcat(str, " HDMI_A_0");
    }
    if (enIfs & E_MHAL_AO_IF_HDMI_A_1)
    {
        CamOsStrcat(str, " HDMI_A_1");
    }
    if (enIfs & E_MHAL_AO_IF_ECHO_A_0)
    {
        CamOsStrcat(str, " ECHO_A_0");
    }
    if (enIfs & E_MHAL_AO_IF_ECHO_A_1)
    {
        CamOsStrcat(str, " ECHO_A_1");
    }
    if (enIfs & E_MHAL_AO_IF_I2S_TX_A_0)
    {
        CamOsStrcat(str, " I2S_TX_A_0");
    }
    if (enIfs & E_MHAL_AO_IF_I2S_TX_A_1)
    {
        CamOsStrcat(str, " I2S_TX_A_1");
    }
    if (enIfs & E_MHAL_AO_IF_I2S_TX_B_0)
    {
        CamOsStrcat(str, " I2S_TX_B_0");
    }
    if (enIfs & E_MHAL_AO_IF_I2S_TX_B_1)
    {
        CamOsStrcat(str, " I2S_TX_B_1");
    }
    return MI_SUCCESS;
}

MI_S32 MI_AO_COMMON_MhalGetLeftIfToStr(_MI_AO_DevImplStatus_t *pDevImplStatus, char *str, MI_U32 u32StrSize)
{
    return _MI_AO_COMMON_MhalGetIfToStr(pDevImplStatus, TRUE, str, u32StrSize);
}

MI_S32 MI_AO_COMMON_MhalGetRightIfToStr(_MI_AO_DevImplStatus_t *pDevImplStatus, char *str, MI_U32 u32StrSize)
{
    return _MI_AO_COMMON_MhalGetIfToStr(pDevImplStatus, FALSE, str, u32StrSize);
}

MI_S32 MI_AO_COMMON_MhalGetCurrDataLen(MI_U16 u16DevId, MI_U32 *pu32DmaBusySize)
{
    MHAL_AO_Dma_e enAoDma = MI_AO_COMMON_MiDevToMhalDev(u16DevId);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_GetCurrDataLen(enAoDma, pu32DmaBusySize);
}

MI_S32 MI_AO_COMMON_MhalDpgaMute(MI_U16 u16DevId, MI_U8 u8ChId, MI_BOOL bEnable, MI_AO_GainFading_e enFading)
{
    MHAL_AO_Dma_e           enAoDma      = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    MHAL_AUDIO_GainFading_e enMhalFading = _MI_AO_COMMON_GetMhalFadingFromMiFading(enFading);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Dpga_Mute(enAoDma, u8ChId, bEnable, enMhalFading);
}

MI_S32 MI_AO_COMMON_MhalDpgaGain(MI_U16 u16DevId, MI_U8 u8ChId, MI_S16 s16Gain, MI_AO_GainFading_e enFading)
{
    MHAL_AO_Dma_e           enAoDma      = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    MHAL_AUDIO_GainFading_e enMhalFading = _MI_AO_COMMON_GetMhalFadingFromMiFading(enFading);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Dpga_Gain(enAoDma, u8ChId, s16Gain, enMhalFading);
}

MI_S32 MI_AO_COMMON_MhalSetIfMute(MI_AO_If_e enAoIf, MI_BOOL bLeftMute, MI_BOOL bRightMute)
{
    MHAL_AO_IF_e enMhalLeftIf;
    MHAL_AO_IF_e enMhalRightIf;
    MI_S32       s32Ret;

    MI_AO_COMMON_GetMhalIfFromMiIf(enAoIf, &enMhalLeftIf, &enMhalRightIf);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_If_Mute(enMhalLeftIf, bLeftMute);
    s32Ret |= MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_If_Mute(enMhalRightIf, bRightMute);
    return s32Ret;
}

MI_S32 MI_AO_COMMON_MhalSetIfGain(MI_AO_If_e enAoIf, MI_S16 s16LeftGain, MI_S16 s16RightGain)
{
    MHAL_AO_IF_e enMhalLeftIf;
    MHAL_AO_IF_e enMhalRightIf;
    MI_S32       s32Ret;

    MI_AO_COMMON_GetMhalIfFromMiIf(enAoIf, &enMhalLeftIf, &enMhalRightIf);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_If_Gain(enMhalLeftIf, s16LeftGain);
    s32Ret |= MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_If_Gain(enMhalRightIf, s16RightGain);
    return s32Ret;
}

MI_S32 MI_AO_COMMON_MhalSetChannelMode(MI_U16 u16DevId, MI_AO_ChannelMode_e enChannelMode)
{
    MHAL_AO_Dma_e    enAoDma  = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    MHAL_AO_ChMode_e enChMode = MI_AO_COMMON_GetMhalChannelModeFromMiChannelMode(enChannelMode);

    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_SetChannelMode(enAoDma, enChMode);
}

static MHAL_SineGen_e _MI_AO_COMMON_MapMiSinGenToMhalSinGenId(MI_U8 u8SinGenId)
{
    switch (u8SinGenId)
    {
        case 10:
            return E_MHAL_SINEGEN_AO_IF_I2S_TX;
        default:
            return E_MHAL_SINEGEN_AO_DMA_A + u8SinGenId;
    }
}

static MHAL_SineGen_Freq_e _MI_AO_COMMON_GetSinGenFreq(MI_AUDIO_SampleRate_e enSampleRate)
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

MI_S32 MI_AO_COMMON_MhalSineGenStart(MI_U8 u8SinGenIdx, MI_AUDIO_SampleRate_e enSampleRate, MI_S8 s8Gain)
{
    MHAL_SineGen_e     enMhalSineGen = _MI_AO_COMMON_MapMiSinGenToMhalSinGenId(u8SinGenIdx);
    MHAL_SineGen_Cfg_t stSinGenCfg;

    CamOsMemset(&stSinGenCfg, 0, sizeof(stSinGenCfg));
    stSinGenCfg.enFreq = _MI_AO_COMMON_GetSinGenFreq(enSampleRate);
    stSinGenCfg.s8Gain = s8Gain;
    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_SineGen_Start(enMhalSineGen, &stSinGenCfg);
}

MI_S32 MI_AO_COMMON_MhalSineGenStop(MI_U8 u8SinGenIdx)
{
    MHAL_SineGen_e enMhalSineGen;

    enMhalSineGen = _MI_AO_COMMON_MapMiSinGenToMhalSinGenId(u8SinGenIdx);
    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_SineGen_Stop(enMhalSineGen);
}

MI_S32 MI_AO_COMMON_MhalSetI2sTxChSwap(MI_AO_If_e enAoIf, MI_BOOL bSwap_0_2, MI_BOOL bSwap_0_4, MI_BOOL bSwap_L_R, MI_BOOL bSwap_0_8)
{
    MI_S32       s32Ret;
    MHAL_AO_IF_e enMhalLeftIf;
    MHAL_AO_IF_e enMhalRightIf;

    s32Ret = MI_AO_COMMON_GetMhalIfFromMiIf(enAoIf, &enMhalLeftIf, &enMhalRightIf);
    s32Ret |= MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_I2sTxChSwap(enMhalLeftIf, bSwap_0_2, bSwap_0_4, bSwap_L_R, bSwap_0_8);
    return s32Ret;
}

MI_S32 MI_AO_COMMON_MhalSetDtsValue(const char *key, MI_U32 value)
{
    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_SetDtsValue(key, value);
}

MI_S32 MI_AO_COMMON_MhalSetDtsValues(const char *key, MI_U8 index, MI_U32 value)
{
    return MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_SetDtsValues(key, index, value);
}
