#include <linux/err.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_aio_datatype.h"
#include "mi_ao_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../mhal/include/aio/mhal_audio_common.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../mhal/include/aio/mhal_audio_datatype.h"
#include "../../mhal/include/aio/mhal_audio.h"
#include "mi_ao_datatype_internal.h"
#include "mi_ao_impl.h"

#define MI_AO_MAX_DEV_NUM             1
#define MI_AO_MAX_PASSTHROUGH_DEV_NUM 2
#define MI_AO_PASSTHROUGH_DEV_START   8
#define MI_AO_IMPL_DEV_NUM            (MI_AO_PASSTHROUGH_DEV_START + MI_AO_MAX_PASSTHROUGH_DEV_NUM)
#define MI_AO_MAX_I2S_TX_NUM          1
#define MI_AO_MAX_IF_NUM              6
#define MI_AO_MAX_MMA_BUF_SIZE        (256 * 1024)
#define MI_AO_MAX_HW_RETRY            3
#define MI_AO_DUMP_PATH_LEN           256
#define MI_AO_MIN_DPGA_GAIN           (-60)
#define MI_AO_MAX_DPGA_GAIN           30

#define AO_COLOR_RED    "\x1b[1;31m"
#define AO_COLOR_YELLOW "\x1b[1;33m"

#define AO_PRINT(level, logv, color, line, fmt, args...) \
    MI_SYS_Proc_Print(level, logv, "", color, fmt, IS_PRINT_MATCH_ao, "", "", line, ##args)
#define AO_ERR(line, fmt, args...)  AO_PRINT(1, 1, AO_COLOR_RED, line, fmt, ##args)
#define AO_WARN(line, fmt, args...) AO_PRINT(2, 2, AO_COLOR_YELLOW, line, fmt, ##args)

#define AO_BUG_ON(line, cond)                       \
    do                                              \
    {                                               \
        if (cond)                                   \
        {                                           \
            CamOsPrintf("[%d] BUGON!\n", line);     \
            BUG();                                  \
        }                                           \
    } while (0)

#define AO_IS_PASSTHROUGH_DEV(dev) ((dev) >= MI_AO_PASSTHROUGH_DEV_START && (dev) < MI_AO_IMPL_DEV_NUM)
#define AO_DEV_VALID(dev)          ((dev) < MI_AO_MAX_DEV_NUM || AO_IS_PASSTHROUGH_DEV(dev))
#define AO_IF_VALID(aoIf)                                                                                      \
    ((aoIf) == E_MI_AO_IF_DAC_AB || (aoIf) == E_MI_AO_IF_DAC_CD || (aoIf) == E_MI_AO_IF_I2S_A                  \
     || (aoIf) == E_MI_AO_IF_I2S_B || (aoIf) == E_MI_AO_IF_ECHO_A || (aoIf) == E_MI_AO_IF_HDMI_A)

#define AO_CHECK_DEV(line, dev)                                                                               \
    do                                                                                                        \
    {                                                                                                         \
        if (!AO_DEV_VALID(dev))                                                                               \
        {                                                                                                     \
            AO_ERR(line, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", "", line, dev,         \
                   MI_AO_MAX_DEV_NUM - 1);                                                                    \
            return MI_AO_ERR_INVALID_DEVID;                                                                   \
        }                                                                                                     \
    } while (0)

#define AO_CHECK_POINTER(line, ptr)                                \
    do                                                             \
    {                                                              \
        if ((ptr) == NULL)                                         \
        {                                                          \
            AO_ERR(line, "Invalid parameter! NULL pointer.\n");    \
            return MI_AO_ERR_NULL_PTR;                             \
        }                                                          \
    } while (0)

#define AO_CHECK_COND(line, cond, fmt, val)                        \
    do                                                             \
    {                                                              \
        if (!(cond))                                               \
        {                                                          \
            AO_ERR(line, fmt, "", line, val);                      \
            return MI_AO_ERR_ILLEGAL_PARAM;                        \
        }                                                          \
    } while (0)

#define AO_CHECK_IF(line, aoIf)     AO_CHECK_COND(line, AO_IF_VALID(aoIf), "[%s:%d] invalid interface[%d].\n", aoIf)
#define AO_CHECK_FORMAT(line, val)  AO_CHECK_COND(line, (val) == E_MI_AUDIO_FORMAT_PCM_S16_LE, "[%s:%d] invalid format[%d].\n", val)
#define AO_CHECK_FADING(line, val)  AO_CHECK_COND(line, (val) <= E_MI_AO_GAIN_FADING_64_SAMPLE, "[%s:%d] invalid dpga gain fading[%d].\n", val)
#define AO_CHECK_CHN_MODE(line, val) AO_CHECK_COND(line, (val) <= E_MI_AO_CHANNEL_MODE_ONLY_RIGHT, "[%s:%d] invalid channel mode[%d].\n", val)
#define AO_CHECK_SOUND_MODE(line, val)                                                                     \
    AO_CHECK_COND(line, (val) == E_MI_AUDIO_SOUND_MODE_MONO || (val) == E_MI_AUDIO_SOUND_MODE_STEREO,      \
                  "[%s:%d] invalid sound mode[%d].\n", val)
#define AO_DPGA_GAIN_VALID(gain)    ((gain) >= MI_AO_MIN_DPGA_GAIN && (gain) <= MI_AO_MAX_DPGA_GAIN)
#define AO_CHECK_DPGA_GAIN(line, gain) AO_CHECK_COND(line, AO_DPGA_GAIN_VALID(gain), "[%s:%d] invalid dpga gain[%d].\n", gain)

#define AO_CHECK_SAMPLE_RATE(line, val)                                                                     \
    do                                                                                                      \
    {                                                                                                       \
        if ((val) != E_MI_AUDIO_SAMPLE_RATE_8000 && (val) != E_MI_AUDIO_SAMPLE_RATE_11025                   \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_12000 && (val) != E_MI_AUDIO_SAMPLE_RATE_16000               \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_22050 && (val) != E_MI_AUDIO_SAMPLE_RATE_24000               \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_32000 && (val) != E_MI_AUDIO_SAMPLE_RATE_44100               \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_48000 && (val) != E_MI_AUDIO_SAMPLE_RATE_96000               \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_192000)                                                      \
        {                                                                                                   \
            AO_ERR(line, "Sample Rate is illegal = %u.\n", val);                                            \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                                 \
        }                                                                                                   \
    } while (0)

#define AO_CHECK_CHN_MODE_MATCH(line, chnMode, soundMode)                                                       \
    do                                                                                                          \
    {                                                                                                           \
        if (((soundMode) == E_MI_AUDIO_SOUND_MODE_MONO                                                          \
             && ((chnMode) == E_MI_AO_CHANNEL_MODE_STEREO || (chnMode) == E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT      \
                 || (chnMode) == E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT                                              \
                 || (chnMode) == E_MI_AO_CHANNEL_MODE_EXCHANGE))                                                \
            || ((soundMode) == E_MI_AUDIO_SOUND_MODE_STEREO                                                     \
                && ((chnMode) == E_MI_AO_CHANNEL_MODE_DOUBLE_MONO || (chnMode) == E_MI_AO_CHANNEL_MODE_ONLY_LEFT \
                    || (chnMode) == E_MI_AO_CHANNEL_MODE_ONLY_RIGHT)))                                          \
        {                                                                                                       \
            AO_ERR(line, "[%s:%d] Channel mode[%d] and sound mode[%d] does not match.\n", "", line, chnMode,    \
                   soundMode);                                                                                  \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                                     \
        }                                                                                                       \
    } while (0)

#define AO_I2S_MODE_ERR                                                                                       \
    "[%s:%d] invalid I2s format enum value[%d], only supports i2s-master/i2s-slave/tdm-master/tdm-slave mode.\n"
#define AO_I2S_FMT_ERR  "[%s:%d] invalid I2s format enum value[%d], only support I2S-MSB/LEFT-JUSTIFY-MSB.\n"
#define AO_I2S_MCLK_ERR "[%s:%d] invalid I2s mclk enum value[%d].\n"
#define AO_I2S_BIT_ERR  "[%s:%d] invalid I2s bit width enum value[%d], only support 16/32bit.\n"

#define AO_CHECK_I2S_TX_SET(line, enAoIf, s32SetId)                                                       \
    do                                                                                                    \
    {                                                                                                     \
        s32SetId = _MI_AO_IMPL_I2sIfToI2sSet(enAoIf);                                                     \
        AO_CHECK_COND(line, s32SetId >= 0 && s32SetId < MI_AO_MAX_I2S_TX_NUM,                             \
                      "[%s:%d] invalid i2s interface[%d].\n", enAoIf);                                    \
    } while (0)

MI_BOOL IS_PRINT_MATCH_ao(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_ao(void);
CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);

static MI_AO_If_e  enDev0SupportIfs[3]     = {E_MI_AO_IF_ECHO_A, E_MI_AO_IF_I2S_A, E_MI_AO_IF_DAC_AB};
static MI_AO_If_e *pDevSupportIfsArray[1]  = {enDev0SupportIfs};
static MI_U8       aU8DevSupportIfCnt[1]   = {3};

static MI_AO_If_e  enPassthroughDev1SupportIfs[1]    = {E_MI_AO_IF_DAC_AB};
static MI_AO_If_e *pPassthroughDevSupportIfsArray[1] = {enPassthroughDev1SupportIfs};
static MI_U8       aU8PassthroughDevSupportIfCnt[1]  = {1};

static MI_AUDIO_SampleRate_e aDacSupportSampleRate[9] = {
    E_MI_AUDIO_SAMPLE_RATE_8000,  E_MI_AUDIO_SAMPLE_RATE_11025, E_MI_AUDIO_SAMPLE_RATE_12000,
    E_MI_AUDIO_SAMPLE_RATE_16000, E_MI_AUDIO_SAMPLE_RATE_22050, E_MI_AUDIO_SAMPLE_RATE_24000,
    E_MI_AUDIO_SAMPLE_RATE_32000, E_MI_AUDIO_SAMPLE_RATE_44100, E_MI_AUDIO_SAMPLE_RATE_48000,
};
static MI_AUDIO_SampleRate_e aEchoSupportSampleRate[9] = {
    E_MI_AUDIO_SAMPLE_RATE_8000,  E_MI_AUDIO_SAMPLE_RATE_11025, E_MI_AUDIO_SAMPLE_RATE_12000,
    E_MI_AUDIO_SAMPLE_RATE_16000, E_MI_AUDIO_SAMPLE_RATE_22050, E_MI_AUDIO_SAMPLE_RATE_24000,
    E_MI_AUDIO_SAMPLE_RATE_32000, E_MI_AUDIO_SAMPLE_RATE_44100, E_MI_AUDIO_SAMPLE_RATE_48000,
};
static MI_AUDIO_SampleRate_e aHdmiSupportSampleRate[2] = {
    E_MI_AUDIO_SAMPLE_RATE_32000,
    E_MI_AUDIO_SAMPLE_RATE_48000,
};
static MI_AUDIO_SampleRate_e aI2sSupportSampleRate[4] = {
    E_MI_AUDIO_SAMPLE_RATE_8000,
    E_MI_AUDIO_SAMPLE_RATE_16000,
    E_MI_AUDIO_SAMPLE_RATE_32000,
    E_MI_AUDIO_SAMPLE_RATE_48000,
};

int AODmaBufferSize;
module_param(AODmaBufferSize, int, 0644);

static inline MI_U16 _MI_AO_IMPL_GetDevFromDevImplStatus(_MI_AO_DevImplStatus_t *pDevImplStatus)
{
    MI_U16 u16DevIdx;

    for (u16DevIdx = 0; u16DevIdx < MI_AO_IMPL_DEV_NUM; u16DevIdx++)
    {
        if (!AO_DEV_VALID(u16DevIdx))
        {
            continue;
        }
        if (pDevImplStatus == &gp_pImplStatus[u16DevIdx])
        {
            return u16DevIdx;
        }
    }
    AO_BUG_ON(356, 1);
    return 0;
}

static inline MI_S32 _MI_AO_IMPL_GetIfIndex(MI_AO_If_e enAoIf)
{
    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
            return 0;
        case E_MI_AO_IF_DAC_CD:
            return 1;
        case E_MI_AO_IF_I2S_A:
            return 2;
        case E_MI_AO_IF_I2S_B:
            return 3;
        case E_MI_AO_IF_ECHO_A:
            return 4;
        case E_MI_AO_IF_HDMI_A:
            return 5;
        default:
            return -1;
    }
}

static MI_S32 _MI_AO_IMPL_IfToStr(MI_AO_If_e enAoIf, char *ifStr, MI_U32 u32StrBufSize)
{
    const char *pName = "DAC_AB";

    AO_CHECK_IF(411, enAoIf);
    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
            pName = "DAC_AB";
            break;
        case E_MI_AO_IF_DAC_CD:
            pName = "DAC_CD";
            break;
        case E_MI_AO_IF_I2S_A:
            pName = "I2S_A";
            break;
        case E_MI_AO_IF_I2S_B:
            pName = "I2S_B";
            break;
        case E_MI_AO_IF_ECHO_A:
            pName = "ECHO_A";
            break;
        case E_MI_AO_IF_HDMI_A:
            pName = "HDMI_A";
            break;
        default:
            break;
    }
    snprintf(ifStr, u32StrBufSize - 1, "%s", pName);
    return MI_SUCCESS;
}

static inline MI_U32 _MI_AO_IMPL_FormatToBytes(MI_AUDIO_Format_e enFormat)
{
    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
            return 2;
        default:
            return 0;
    }
}

static inline MHAL_AUDIO_GainFading_e _MI_AO_IMPL_GetMhalFadingFromMiFading(MI_AO_GainFading_e enFading)
{
    AO_CHECK_FADING(487, enFading);
    switch (enFading)
    {
        case E_MI_AO_GAIN_FADING_OFF:
            return E_MHAL_AUDIO_GAIN_FADING_0;
        case E_MI_AO_GAIN_FADING_1_SAMPLE:
            return E_MHAL_AUDIO_GAIN_FADING_1;
        case E_MI_AO_GAIN_FADING_2_SAMPLE:
            return E_MHAL_AUDIO_GAIN_FADING_2;
        case E_MI_AO_GAIN_FADING_4_SAMPLE:
            return E_MHAL_AUDIO_GAIN_FADING_3;
        case E_MI_AO_GAIN_FADING_8_SAMPLE:
            return E_MHAL_AUDIO_GAIN_FADING_4;
        case E_MI_AO_GAIN_FADING_16_SAMPLE:
            return E_MHAL_AUDIO_GAIN_FADING_5;
        case E_MI_AO_GAIN_FADING_32_SAMPLE:
            return E_MHAL_AUDIO_GAIN_FADING_6;
        case E_MI_AO_GAIN_FADING_64_SAMPLE:
            return E_MHAL_AUDIO_GAIN_FADING_7;
        default:
            return E_MHAL_AUDIO_GAIN_FADING_0;
    }
}

static inline MI_U32 _MI_AO_IMPL_SoundModeToChannelCount(MI_AUDIO_SoundMode_e enSoundMode)
{
    switch (enSoundMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
            return 1;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            return 2;
        default:
            return 0;
    }
}

static inline MHAL_AO_ChMode_e _MI_AO_IMPL_GetMhalChannelModeFromMiChannelMode(MI_AO_ChannelMode_e enChannelMode)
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

static inline MI_S32 _MI_AO_IMPL_MiAllIfToStr(MI_AO_If_e enAoIf, char *str, MI_U32 u32StrSize)
{
    memset(str, 0, u32StrSize);
    if (enAoIf & E_MI_AO_IF_DAC_AB)
    {
        strcat(str, "DAC_AB ");
    }
    if (enAoIf & E_MI_AO_IF_DAC_CD)
    {
        strcat(str, "DAC_CD ");
    }
    if (enAoIf & E_MI_AO_IF_I2S_A)
    {
        strcat(str, "I2S_A ");
    }
    if (enAoIf & E_MI_AO_IF_I2S_B)
    {
        strcat(str, "I2S_B ");
    }
    if (enAoIf & E_MI_AO_IF_ECHO_A)
    {
        strcat(str, "ECHO_A ");
    }
    if (enAoIf & E_MI_AO_IF_HDMI_A)
    {
        strcat(str, "HDMI_A ");
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_LeftMhalIfToStr(MHAL_AO_IF_e enLeftAoIf, char *str, MI_U32 u32StrSize)
{
    memset(str, 0, u32StrSize);
    if (enLeftAoIf & E_MHAL_AO_IF_DAC_A_0)
    {
        strcat(str, " DAC_A_0");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_DAC_B_0)
    {
        strcat(str, " DAC_B_0");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_DAC_C_0)
    {
        strcat(str, " DAC_C_0");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_DAC_D_0)
    {
        strcat(str, " DAC_D_0");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_HDMI_A_0)
    {
        strcat(str, " HDMI_A_0");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_HDMI_A_1)
    {
        strcat(str, " HDMI_A_1");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_ECHO_A_0)
    {
        strcat(str, " ECHO_A_0");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_ECHO_A_1)
    {
        strcat(str, " ECHO_A_1");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_I2S_TX_A_0)
    {
        strcat(str, " I2S_TX_A_0");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_I2S_TX_A_1)
    {
        strcat(str, " I2S_TX_A_1");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_I2S_TX_B_0)
    {
        strcat(str, " I2S_TX_B_0");
    }
    if (enLeftAoIf & E_MHAL_AO_IF_I2S_TX_B_1)
    {
        strcat(str, " I2S_TX_B_1");
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_RightMhalIfToStr(MHAL_AO_IF_e enRightAoIf, char *str, MI_U32 u32StrSize)
{
    memset(str, 0, u32StrSize);
    if (enRightAoIf & E_MHAL_AO_IF_DAC_A_0)
    {
        strcat(str, " DAC_A_0");
    }
    if (enRightAoIf & E_MHAL_AO_IF_DAC_B_0)
    {
        strcat(str, " DAC_B_0");
    }
    if (enRightAoIf & E_MHAL_AO_IF_DAC_C_0)
    {
        strcat(str, " DAC_C_0");
    }
    if (enRightAoIf & E_MHAL_AO_IF_DAC_D_0)
    {
        strcat(str, " DAC_D_0");
    }
    if (enRightAoIf & E_MHAL_AO_IF_HDMI_A_0)
    {
        strcat(str, " HDMI_A_0");
    }
    if (enRightAoIf & E_MHAL_AO_IF_HDMI_A_1)
    {
        strcat(str, " HDMI_A_1");
    }
    if (enRightAoIf & E_MHAL_AO_IF_ECHO_A_0)
    {
        strcat(str, " ECHO_A_0");
    }
    if (enRightAoIf & E_MHAL_AO_IF_ECHO_A_1)
    {
        strcat(str, " ECHO_A_1");
    }
    if (enRightAoIf & E_MHAL_AO_IF_I2S_TX_A_0)
    {
        strcat(str, " I2S_TX_A_0");
    }
    if (enRightAoIf & E_MHAL_AO_IF_I2S_TX_A_1)
    {
        strcat(str, " I2S_TX_A_1");
    }
    if (enRightAoIf & E_MHAL_AO_IF_I2S_TX_B_0)
    {
        strcat(str, " I2S_TX_B_0");
    }
    if (enRightAoIf & E_MHAL_AO_IF_I2S_TX_B_1)
    {
        strcat(str, " I2S_TX_B_1");
    }
    return MI_SUCCESS;
}

static MHAL_AO_Dma_e _MI_AO_IMPL_MiDevToMhalDev(MI_U16 u16DevId)
{
    switch (u16DevId)
    {
        case 8:
            return E_MHAL_AO_DMA_DIRECT_A;
        case 9:
            return E_MHAL_AO_DMA_DIRECT_B;
        default:
            return (MHAL_AO_Dma_e)u16DevId;
    }
}

static inline MHAL_AUDIO_I2sMode_e _MI_AO_IMPL_MiI2sModeToMhalI2sMode(MI_AUDIO_I2sMode_e enMode)
{
    switch (enMode)
    {
        case E_MI_AUDIO_I2S_MODE_I2S_MASTER:
            return E_MHAL_AUDIO_MODE_I2S_MASTER;
        case E_MI_AUDIO_I2S_MODE_I2S_SLAVE:
            return E_MHAL_AUDIO_MODE_I2S_SLAVE;
        case E_MI_AUDIO_I2S_MODE_TDM_MASTER:
            return E_MHAL_AUDIO_MODE_TDM_MASTER;
        case E_MI_AUDIO_I2S_MODE_TDM_SLAVE:
            return E_MHAL_AUDIO_MODE_TDM_SLAVE;
        default:
            return -1;
    }
}

static inline MHAL_AUDIO_BitWidth_e _MI_AO_IMPL_MiI2sBitWidthToMhalI2sBitWidth(MI_AUDIO_I2sBitWidth_e enBitWidth)
{
    switch (enBitWidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            return E_MHAL_AUDIO_BITWIDTH_16;
        case E_MI_AUDIO_BIT_WIDTH_32:
            return E_MHAL_AUDIO_BITWIDTH_32;
        default:
            return -1;
    }
}

static inline MHAL_AUDIO_BitWidth_e _MI_AO_IMPL_MiFormatToMhalBitWidth(MI_AUDIO_Format_e enFormat)
{
    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
            return E_MHAL_AUDIO_BITWIDTH_16;
        default:
            return -1;
    }
}

static MHAL_AUDIO_I2sFmt_e _MI_AO_IMPL_MiI2sFormatToMhalI2sFormat(MI_AUDIO_I2sFormat_e enFormat)
{
    switch (enFormat)
    {
        case E_MI_AUDIO_I2S_FMT_I2S_MSB:
            return E_MHAL_AUDIO_I2S_FMT_I2S;
        case E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB:
            return E_MHAL_AUDIO_I2S_FMT_LEFT_JUSTIFY;
        default:
            return -1;
    }
}

static MHAL_AUDIO_Rate_e _MI_AO_IMPL_MiSampleRateToMhalSampleRate(MI_AUDIO_SampleRate_e enSampleRate)
{
    switch (enSampleRate)
    {
        case E_MI_AUDIO_SAMPLE_RATE_8000:
            return E_MHAL_AUDIO_RATE_8K;
        case E_MI_AUDIO_SAMPLE_RATE_11025:
            return E_MHAL_AUDIO_RATE_11K;
        case E_MI_AUDIO_SAMPLE_RATE_12000:
            return E_MHAL_AUDIO_RATE_12K;
        case E_MI_AUDIO_SAMPLE_RATE_16000:
            return E_MHAL_AUDIO_RATE_16K;
        case E_MI_AUDIO_SAMPLE_RATE_22050:
            return E_MHAL_AUDIO_RATE_22K;
        case E_MI_AUDIO_SAMPLE_RATE_24000:
            return E_MHAL_AUDIO_RATE_24K;
        case E_MI_AUDIO_SAMPLE_RATE_32000:
            return E_MHAL_AUDIO_RATE_32K;
        case E_MI_AUDIO_SAMPLE_RATE_44100:
            return E_MHAL_AUDIO_RATE_44K;
        case E_MI_AUDIO_SAMPLE_RATE_48000:
            return E_MHAL_AUDIO_RATE_48K;
        case E_MI_AUDIO_SAMPLE_RATE_96000:
            return E_MHAL_AUDIO_RATE_96K;
        case E_MI_AUDIO_SAMPLE_RATE_192000:
            return E_MHAL_AUDIO_RATE_192K;
        default:
            return -1;
    }
}

static inline MHAL_AUDIO_I2sMck_e _MI_AO_IMPL_MiI2sMclkToMhalI2sMclk(MI_AUDIO_I2sMclk_e enMclk)
{
    switch (enMclk)
    {
        case E_MI_AUDIO_I2S_MCLK_0:
            return E_MHAL_AUDIO_MCK_NULL;
        case E_MI_AUDIO_I2S_MCLK_12_288M:
            return E_MHAL_AUDIO_MCK_12_288M;
        case E_MI_AUDIO_I2S_MCLK_16_384M:
            return E_MHAL_AUDIO_MCK_16_384M;
        case E_MI_AUDIO_I2S_MCLK_18_432M:
            return E_MHAL_AUDIO_MCK_18_432M;
        case E_MI_AUDIO_I2S_MCLK_24_576M:
            return E_MHAL_AUDIO_MCK_24_576M;
        case E_MI_AUDIO_I2S_MCLK_24M:
            return E_MHAL_AUDIO_MCK_24M;
        case E_MI_AUDIO_I2S_MCLK_48M:
            return E_MHAL_AUDIO_MCK_48M;
        default:
            return -1;
    }
}

static MI_S32 _MI_AO_IMPL_GetMhalIfsFromMiIf(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf,
                                             MHAL_AO_IF_e *penMhalRightIf)
{
    AO_CHECK_IF(1010, enAoIf);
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
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_A_0;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_A_1;
            break;
        case E_MI_AO_IF_I2S_B:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_B_0;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_B_1;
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
            break;
    }
    return MI_SUCCESS;
}

static void _MI_AO_IMPL_GetMhalLRIfWhenExchangeAndStereo(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf,
                                                         MHAL_AO_IF_e *penMhalRightIf)
{
    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
            *penMhalLeftIf  = E_MHAL_AO_IF_DAC_B_0;
            *penMhalRightIf = E_MHAL_AO_IF_DAC_A_0;
            break;
        case E_MI_AO_IF_DAC_CD:
            *penMhalLeftIf  = E_MHAL_AO_IF_DAC_D_0;
            *penMhalRightIf = E_MHAL_AO_IF_DAC_C_0;
            break;
        case E_MI_AO_IF_I2S_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_A_1;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_A_0;
            break;
        case E_MI_AO_IF_I2S_B:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_B_1;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_B_0;
            break;
        case E_MI_AO_IF_ECHO_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_ECHO_A_1;
            *penMhalRightIf = E_MHAL_AO_IF_ECHO_A_0;
            break;
        case E_MI_AO_IF_HDMI_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_HDMI_A_1;
            *penMhalRightIf = E_MHAL_AO_IF_HDMI_A_0;
            break;
        default:
            break;
    }
}

static inline void _MI_AO_IMPL_GetMhalLRIfWhenDoubleLeftAndStereo(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf,
                                                                  MHAL_AO_IF_e *penMhalRightIf)
{
    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
            *penMhalLeftIf  = E_MHAL_AO_IF_DAC_A_0 | E_MHAL_AO_IF_DAC_B_0;
            *penMhalRightIf = E_MHAL_AO_IF_NONE;
            break;
        case E_MI_AO_IF_DAC_CD:
            *penMhalLeftIf  = E_MHAL_AO_IF_DAC_C_0 | E_MHAL_AO_IF_DAC_D_0;
            *penMhalRightIf = E_MHAL_AO_IF_NONE;
            break;
        case E_MI_AO_IF_I2S_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_A_0 | E_MHAL_AO_IF_I2S_TX_A_1;
            *penMhalRightIf = E_MHAL_AO_IF_NONE;
            break;
        case E_MI_AO_IF_I2S_B:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_B_0 | E_MHAL_AO_IF_I2S_TX_B_1;
            *penMhalRightIf = E_MHAL_AO_IF_NONE;
            break;
        case E_MI_AO_IF_ECHO_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_ECHO_A_0 | E_MHAL_AO_IF_ECHO_A_1;
            *penMhalRightIf = E_MHAL_AO_IF_NONE;
            break;
        case E_MI_AO_IF_HDMI_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_HDMI_A_0 | E_MHAL_AO_IF_HDMI_A_1;
            *penMhalRightIf = E_MHAL_AO_IF_NONE;
            break;
        default:
            break;
    }
}

static inline void _MI_AO_IMPL_GetMhalLRIfWhenDoubleRightAndStereo(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf,
                                                                   MHAL_AO_IF_e *penMhalRightIf)
{
    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
            *penMhalLeftIf  = E_MHAL_AO_IF_NONE;
            *penMhalRightIf = E_MHAL_AO_IF_DAC_A_0 | E_MHAL_AO_IF_DAC_B_0;
            break;
        case E_MI_AO_IF_DAC_CD:
            *penMhalLeftIf  = E_MHAL_AO_IF_NONE;
            *penMhalRightIf = E_MHAL_AO_IF_DAC_C_0 | E_MHAL_AO_IF_DAC_D_0;
            break;
        case E_MI_AO_IF_I2S_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_A_0 | E_MHAL_AO_IF_I2S_TX_A_1;
            *penMhalRightIf = E_MHAL_AO_IF_NONE;
            break;
        case E_MI_AO_IF_I2S_B:
            *penMhalLeftIf  = E_MHAL_AO_IF_NONE;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_B_0 | E_MHAL_AO_IF_I2S_TX_B_1;
            break;
        case E_MI_AO_IF_ECHO_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_NONE;
            *penMhalRightIf = E_MHAL_AO_IF_ECHO_A_0 | E_MHAL_AO_IF_ECHO_A_1;
            break;
        case E_MI_AO_IF_HDMI_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_NONE;
            *penMhalRightIf = E_MHAL_AO_IF_HDMI_A_0 | E_MHAL_AO_IF_HDMI_A_1;
            break;
        default:
            break;
    }
}

static void _MI_AO_IMPL_GetMhalLRIfWhenOnlyLeftAndMono(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf,
                                                       MHAL_AO_IF_e *penMhalRightIf)
{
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
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_A_0;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_A_1;
            break;
        case E_MI_AO_IF_I2S_B:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_B_0;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_B_1;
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
            break;
    }
}

static void _MI_AO_IMPL_GetMhalLRIfWhenOnlyRightAndMono(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf,
                                                        MHAL_AO_IF_e *penMhalRightIf)
{
    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
            *penMhalLeftIf  = E_MHAL_AO_IF_DAC_B_0;
            *penMhalRightIf = E_MHAL_AO_IF_DAC_A_0;
            break;
        case E_MI_AO_IF_DAC_CD:
            *penMhalLeftIf  = E_MHAL_AO_IF_DAC_D_0;
            *penMhalRightIf = E_MHAL_AO_IF_DAC_C_0;
            break;
        case E_MI_AO_IF_I2S_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_A_1;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_A_0;
            break;
        case E_MI_AO_IF_I2S_B:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_B_1;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_B_0;
            break;
        case E_MI_AO_IF_ECHO_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_ECHO_A_1;
            *penMhalRightIf = E_MHAL_AO_IF_ECHO_A_0;
            break;
        case E_MI_AO_IF_HDMI_A:
            *penMhalLeftIf  = E_MHAL_AO_IF_HDMI_A_1;
            *penMhalRightIf = E_MHAL_AO_IF_HDMI_A_0;
            break;
        default:
            break;
    }
}

static void _MI_AO_IMPL_GetMhalLRIf(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf,
                                    MHAL_AO_IF_e *penMhalRightIf)
{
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
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_A_0;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_A_1;
            break;
        case E_MI_AO_IF_I2S_B:
            *penMhalLeftIf  = E_MHAL_AO_IF_I2S_TX_B_0;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_B_1;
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
            break;
    }
}

static MI_S32 _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode(MI_U16 u16DevId, MI_AO_If_e enAoIf,
                                                          MHAL_AO_IF_e *penMhalLeftIf, MHAL_AO_IF_e *penMhalRightIf)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(1472, u16DevId);
    AO_CHECK_IF(1473, enAoIf);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    switch (pDevImplStatus->stDevAttr.enChannelMode)
    {
        case E_MI_AO_CHANNEL_MODE_EXCHANGE:
            if (pDevImplStatus->stDevAttr.enSoundMode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                _MI_AO_IMPL_GetMhalLRIfWhenExchangeAndStereo(enAoIf, penMhalLeftIf, penMhalRightIf);
            }
            break;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT:
            if (pDevImplStatus->stDevAttr.enSoundMode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                _MI_AO_IMPL_GetMhalLRIfWhenDoubleLeftAndStereo(enAoIf, penMhalLeftIf, penMhalRightIf);
            }
            break;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT:
            if (pDevImplStatus->stDevAttr.enSoundMode == E_MI_AUDIO_SOUND_MODE_STEREO)
            {
                _MI_AO_IMPL_GetMhalLRIfWhenDoubleRightAndStereo(enAoIf, penMhalLeftIf, penMhalRightIf);
            }
            break;
        case E_MI_AO_CHANNEL_MODE_ONLY_LEFT:
            if (pDevImplStatus->stDevAttr.enSoundMode == E_MI_AUDIO_SOUND_MODE_MONO)
            {
                _MI_AO_IMPL_GetMhalLRIfWhenOnlyLeftAndMono(enAoIf, penMhalLeftIf, penMhalRightIf);
            }
            break;
        case E_MI_AO_CHANNEL_MODE_ONLY_RIGHT:
            if (pDevImplStatus->stDevAttr.enSoundMode == E_MI_AUDIO_SOUND_MODE_MONO)
            {
                _MI_AO_IMPL_GetMhalLRIfWhenOnlyRightAndMono(enAoIf, penMhalLeftIf, penMhalRightIf);
            }
            break;
        default:
            _MI_AO_IMPL_GetMhalLRIf(enAoIf, penMhalLeftIf, penMhalRightIf);
            break;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_I2sIfToI2sSet(MI_AO_If_e enAoI2sIf)
{
    switch (enAoI2sIf)
    {
        case E_MI_AO_IF_I2S_A:
            return 0;
        case E_MI_AO_IF_I2S_B:
            return 1;
        default:
            return -1;
    }
}

static inline MI_S32 _MI_AO_IMPL_DevStatusToStr(_MI_AO_Dev_Status_e enDevStatus, char *statusStr, MI_U32 u32StrBufSize)
{
    switch (enDevStatus)
    {
        case E_MI_AO_STATUS_UNINIT:
            strcpy(statusStr, "uninit");
            break;
        case E_MI_AO_STATUS_OPENED:
            strcpy(statusStr, "opened");
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_AudioFormatToStr(MI_AUDIO_Format_e enFormat, char *formatStr, MI_U32 u32StrBufSize)
{
    AO_CHECK_FORMAT(1594, enFormat);
    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
            strcpy(formatStr, "S16_LE");
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_AudioSoundModeToStr(MI_AUDIO_SoundMode_e enMode, char *soundModeStr,
                                                     MI_U32 u32StrBufSize)
{
    AO_CHECK_SOUND_MODE(1627, enMode);
    switch (enMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
            strcpy(soundModeStr, "Mono");
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            strcpy(soundModeStr, "Stereo");
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_AudioChannelModeToStr(MI_AO_ChannelMode_e enMode, char *channelModeStr,
                                                       MI_U32 u32StrBufSize)
{
    switch (enMode)
    {
        case E_MI_AO_CHANNEL_MODE_STEREO:
            strcpy(channelModeStr, "Stereo");
            break;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_MONO:
            strcpy(channelModeStr, "DoubleMono");
            break;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT:
            strcpy(channelModeStr, "DoubleLeft");
            break;
        case E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT:
            strcpy(channelModeStr, "DoubleRight");
            break;
        case E_MI_AO_CHANNEL_MODE_EXCHANGE:
            strcpy(channelModeStr, "Exchange");
            break;
        case E_MI_AO_CHANNEL_MODE_ONLY_LEFT:
            strcpy(channelModeStr, "OnlyLeft");
            break;
        case E_MI_AO_CHANNEL_MODE_ONLY_RIGHT:
            strcpy(channelModeStr, "OnlyRight");
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_I2sModeToStr(MI_AUDIO_I2sMode_e enMode, char *modeStr, MI_U32 u32StrBufSize)
{
    AO_CHECK_COND(1708, enMode <= E_MI_AUDIO_I2S_MODE_TDM_SLAVE, AO_I2S_MODE_ERR, enMode);
    switch (enMode)
    {
        case E_MI_AUDIO_I2S_MODE_I2S_MASTER:
            strcpy(modeStr, "i2s-master");
            break;
        case E_MI_AUDIO_I2S_MODE_I2S_SLAVE:
            strcpy(modeStr, "i2s-slave");
            break;
        case E_MI_AUDIO_I2S_MODE_TDM_MASTER:
            strcpy(modeStr, "tdm-master");
            break;
        case E_MI_AUDIO_I2S_MODE_TDM_SLAVE:
            strcpy(modeStr, "tdm-slave");
            break;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_I2sFormatToStr(MI_AUDIO_I2sFormat_e enFormat, char *formatStr, MI_U32 u32StrBufSize)
{
    AO_CHECK_COND(1748, enFormat <= E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB, AO_I2S_FMT_ERR, enFormat);
    switch (enFormat)
    {
        case E_MI_AUDIO_I2S_FMT_I2S_MSB:
            strcpy(formatStr, "I2S-MSB");
            break;
        case E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB:
            strcpy(formatStr, "LEFT-MSB");
            break;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_I2sMclkToStr(MI_AUDIO_I2sMclk_e enMclk, char *mclkStr, MI_U32 u32StrBufSize)
{
    AO_CHECK_COND(1780, enMclk <= E_MI_AUDIO_I2S_MCLK_48M, AO_I2S_MCLK_ERR, enMclk);
    switch (enMclk)
    {
        case E_MI_AUDIO_I2S_MCLK_0:
            strcpy(mclkStr, "disable");
            break;
        case E_MI_AUDIO_I2S_MCLK_12_288M:
            strcpy(mclkStr, "12.228M");
            break;
        case E_MI_AUDIO_I2S_MCLK_16_384M:
            strcpy(mclkStr, "16.384M");
            break;
        case E_MI_AUDIO_I2S_MCLK_18_432M:
            strcpy(mclkStr, "18.432M");
            break;
        case E_MI_AUDIO_I2S_MCLK_24_576M:
            strcpy(mclkStr, "24.576M");
            break;
        case E_MI_AUDIO_I2S_MCLK_24M:
            strcpy(mclkStr, "24M");
            break;
        case E_MI_AUDIO_I2S_MCLK_48M:
            strcpy(mclkStr, "48M");
            break;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_I2sBitWidthToStr(MI_AUDIO_I2sBitWidth_e enBitWidth, char *bitWidthStr,
                                                  MI_U32 u32StrBufSize)
{
    AO_CHECK_COND(1833, enBitWidth <= E_MI_AUDIO_BIT_WIDTH_32, AO_I2S_BIT_ERR, enBitWidth);
    switch (enBitWidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            strcpy(bitWidthStr, "16bit");
            break;
        case E_MI_AUDIO_BIT_WIDTH_32:
            strcpy(bitWidthStr, "32bit");
            break;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus     = (_MI_AO_DevImplStatus_t *)pUsrData;
    char                    devStatusStr[32]   = {0};
    char                    formatStr[32]      = {0};
    char                    soundModeStr[32]   = {0};
    char                    channelModeStr[32] = {0};
    char                    miifStr[128]       = {0};
    char                    mhalLeftifStr[128] = {0};
    char                    mhalRightifStr[128] = {0};
    char                    i2sModeStr[16]     = {0};
    char                    i2sMclkStr[16]     = {0};
    char                    i2sFmtStr[16]      = {0};
    char                    i2sBitWidthStr[16] = {0};
    MI_AO_If_e              enAoIf;
    MI_S8                   s8AoIdx;
    MI_BOOL                 bAoIfIsMixing;
    MI_U32                  u32DmaBusySize = 0;
    MI_U32                  u32DmaFreeSize = 0;
    MI_S32                  s32Ret;
    MHAL_AO_Dma_e           enAoDma;

    AO_CHECK_POINTER(1880, pUsrData);

    _MI_AO_IMPL_DevStatusToStr(pDevImplStatus->eDevStatus, devStatusStr, sizeof(devStatusStr));
    _MI_AO_IMPL_AudioFormatToStr(pDevImplStatus->stDevAttr.enFormat, formatStr, sizeof(formatStr));
    _MI_AO_IMPL_AudioSoundModeToStr(pDevImplStatus->stDevAttr.enSoundMode, soundModeStr, sizeof(soundModeStr));
    _MI_AO_IMPL_AudioChannelModeToStr(pDevImplStatus->stDevAttr.enChannelMode, channelModeStr, sizeof(channelModeStr));

    enAoDma = _MI_AO_IMPL_MiDevToMhalDev(u32DevId);
    s32Ret  = MHAL_AUDIO_AO_GetCurrDataLen(enAoDma, &u32DmaBusySize);
    if (s32Ret == MI_SUCCESS)
    {
        u32DmaFreeSize = pDevImplStatus->u32DmaBufSize - u32DmaBusySize;
    }

    handle.OnPrintOut(
        handle, "\n================================= MI AO Dev%d Info =================================\n\n", u32DevId);
    handle.OnPrintOut(handle, "------------------------------- Start AO Dev%d Attr -------------------------------\n",
                      u32DevId);
    handle.OnPrintOut(handle, "DevStatus  Format  SoundMode  SampleRate  PeriodSize  ChannelMode  MixerSampleRate\n");
    handle.OnPrintOut(handle, "%-9s  %-6s  %-9s  %-10d  %-10d  %-11s  %-15d\n\n", devStatusStr, formatStr, soundModeStr,
                      pDevImplStatus->stDevAttr.enSampleRate, pDevImplStatus->stDevAttr.u32PeriodSize, channelModeStr,
                      pDevImplStatus->stDevAttr.enMixerSampleRate);
    handle.OnPrintOut(handle, "DmaBufSize  DmaBusySize  DmaFreeSize  TmpBufSize  bStart  bPause  FrmCnt\n");
    handle.OnPrintOut(handle, "%-10d  %-11d  %-11d  %-10d  %-6d  %-6d  %-lld\n\n", pDevImplStatus->u32DmaBufSize,
                      u32DmaBusySize, u32DmaFreeSize, pDevImplStatus->u32TmpBufSize, pDevImplStatus->bStartDma,
                      pDevImplStatus->bPauseDma, pDevImplStatus->u64WriteTotalFrmCnt);
    handle.OnPrintOut(handle, "DpgaGain    DpgaMute\n");
    handle.OnPrintOut(handle, "(%-3d,%-3d)   (%-d,%-d)\n\n", pDevImplStatus->astDpgaInfo[0].s8DpgaGain,
                      pDevImplStatus->astDpgaInfo[1].s8DpgaGain, pDevImplStatus->astDpgaInfo[0].bDpgaMute,
                      pDevImplStatus->astDpgaInfo[1].bDpgaMute);

    _MI_AO_IMPL_MiAllIfToStr(pDevImplStatus->enAoIf, miifStr, sizeof(miifStr));
    handle.OnPrintOut(handle, "MI If:\t%s\n", miifStr);
    _MI_AO_IMPL_LeftMhalIfToStr(pDevImplStatus->enLeftAoIf, mhalLeftifStr, sizeof(mhalLeftifStr));
    handle.OnPrintOut(handle, "Mhal Left If:\t%s\n", mhalLeftifStr);
    _MI_AO_IMPL_RightMhalIfToStr(pDevImplStatus->enRightAoIf, mhalRightifStr, sizeof(mhalRightifStr));
    handle.OnPrintOut(handle, "Mhal Right If:\t%s\n", mhalRightifStr);
    handle.OnPrintOut(handle, "\n");

    handle.OnPrintOut(handle, "If Info:\n");
    for (s8AoIdx = 0; s8AoIdx < MI_AO_MAX_IF_NUM; s8AoIdx++)
    {
        switch (s8AoIdx)
        {
            case 0:
                enAoIf = E_MI_AO_IF_DAC_AB;
                break;
            case 1:
                enAoIf = E_MI_AO_IF_DAC_CD;
                break;
            case 2:
                enAoIf = E_MI_AO_IF_I2S_A;
                break;
            case 3:
                enAoIf = E_MI_AO_IF_I2S_B;
                break;
            case 4:
                enAoIf = E_MI_AO_IF_ECHO_A;
                break;
            case 5:
                enAoIf = E_MI_AO_IF_HDMI_A;
                break;
            default:
                enAoIf = E_MI_AO_IF_DAC_AB;
                break;
        }
        bAoIfIsMixing = (pDevImplStatus->enAoIfIsMixing & enAoIf) ? TRUE : FALSE;
        memset(miifStr, 0, sizeof(miifStr));
        _MI_AO_IMPL_IfToStr(enAoIf, miifStr, sizeof(miifStr));
        handle.OnPrintOut(handle, "%-10s:\tVolume(%3d,%3d) Mute(%d,%d) bIsMixing:%d\n", miifStr,
                          g_aIfInfo[s8AoIdx].stGain.s8LeftIfGain, g_aIfInfo[s8AoIdx].stGain.s8RightIfGain,
                          g_aIfInfo[s8AoIdx].stMute.bLeftMute, g_aIfInfo[s8AoIdx].stMute.bRightMute, bAoIfIsMixing);
    }
    handle.OnPrintOut(handle, "\n");

    if (pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_A)
    {
        _MI_AO_IMPL_I2sModeToStr(g_aI2sTxConfig[0].enMode, i2sModeStr, sizeof(i2sModeStr));
        _MI_AO_IMPL_I2sFormatToStr(g_aI2sTxConfig[0].enFormat, i2sFmtStr, sizeof(i2sFmtStr));
        _MI_AO_IMPL_I2sMclkToStr(g_aI2sTxConfig[0].enMclk, i2sMclkStr, sizeof(i2sMclkStr));
        _MI_AO_IMPL_I2sBitWidthToStr(g_aI2sTxConfig[0].enBitWidth, i2sBitWidthStr, sizeof(i2sBitWidthStr));
        handle.OnPrintOut(handle,
                          "------------------------------------ I2S TX %c ------------------------------------\n", 'A');
        handle.OnPrintOut(handle,
                          "I2sMode      I2sMclk   I2sFmt    bI2sSync   TdmSlots   I2sBitWidth   I2sSampleRate\n");
        handle.OnPrintOut(handle, "%-10s   %-8s  %-8s  %-8d   %-8d   %-11s   %-13d\n\n", i2sModeStr, i2sMclkStr,
                          i2sFmtStr, g_aI2sTxConfig[0].bSyncClock, g_aI2sTxConfig[0].u32TdmSlots, i2sBitWidthStr,
                          g_aI2sTxConfig[0].enSampleRate);
        handle.OnPrintOut(handle,
                          "----------------------------------------------------------------------------------\n\n");
    }
    handle.OnPrintOut(handle, "-------------------------------- End AO Dev%d Attr --------------------------------\n\n",
                      u32DevId);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    handle.OnPrintOut(handle, "Dump pcm data:\n");
    handle.OnPrintOut(handle,
                      "\techo dump_data [Path] [ON/on/1, OFF/off/0] > /proc/mi_modules/mi_ao/mi_ao%d\n\n", u32DevId);
    handle.OnPrintOut(handle, "Set inf volume:\n");
    handle.OnPrintOut(handle,
                      "\techo set_inf_volume [If] [LeftVolume] [RightVolume] > /proc/mi_modules/mi_ao/mi_ao%d\n", u32DevId);
    handle.OnPrintOut(handle, "\tDAC_AB inf id : %d.\n", E_MI_AO_IF_DAC_AB);
    handle.OnPrintOut(handle, "\tDAC_CD inf id : %d.\n", E_MI_AO_IF_DAC_CD);
    handle.OnPrintOut(handle, "\tI2S_A inf id : %d.\n", E_MI_AO_IF_I2S_A);
    handle.OnPrintOut(handle, "\tI2S_B inf id : %d.\n", E_MI_AO_IF_I2S_B);
    handle.OnPrintOut(handle, "\tECHO_A inf id : %d.\n", E_MI_AO_IF_ECHO_A);
    handle.OnPrintOut(handle, "\tHDMI_A inf id : %d.\n\n", E_MI_AO_IF_HDMI_A);
    handle.OnPrintOut(handle, "Set inf mute:\n");
    handle.OnPrintOut(handle,
                      "\techo set_inf_mute [If] [LeftMute] [RightMute] > /proc/mi_modules/mi_ao/mi_ao%d\n", u32DevId);
    handle.OnPrintOut(handle, "\tDAC_AB inf id : %d.\n", E_MI_AO_IF_DAC_AB);
    handle.OnPrintOut(handle, "\tDAC_CD inf id : %d.\n", E_MI_AO_IF_DAC_CD);
    handle.OnPrintOut(handle, "\tI2S_A inf id : %d.\n", E_MI_AO_IF_I2S_A);
    handle.OnPrintOut(handle, "\tI2S_B inf id : %d.\n", E_MI_AO_IF_I2S_B);
    handle.OnPrintOut(handle, "\tECHO_A inf id : %d.\n", E_MI_AO_IF_ECHO_A);
    handle.OnPrintOut(handle, "\tHDMI_A inf id : %d.\n\n", E_MI_AO_IF_HDMI_A);
    handle.OnPrintOut(handle, "Set dpga volume:\n");
    handle.OnPrintOut(handle,
                      "\techo set_dpga_volume [LeftVolume] [RightVolume] [Fading] > /proc/mi_modules/mi_ao/mi_ao%d\n\n", u32DevId);
    handle.OnPrintOut(handle, "Set dpga mute:\n");
    handle.OnPrintOut(handle,
                      "\techo set_dpga_mute [LeftMute] [RightMute]  [Fading] > /proc/mi_modules/mi_ao/mi_ao%d\n\n", u32DevId);
    handle.OnPrintOut(handle, "SinGen:\n");
    handle.OnPrintOut(handle, "\techo singen [SinGen Index] [Enable] > /proc/mi_modules/mi_ao/mi_ao%d\n", u32DevId);
    handle.OnPrintOut(handle, "\tSinGen 0: Device0.\n");
    handle.OnPrintOut(handle, "\tSinGen 1: Device1.\n");
    handle.OnPrintOut(handle, "\tSinGen 2: Device2.\n");
    handle.OnPrintOut(handle, "\tSinGen 3: Device3.\n\n");
    handle.OnPrintOut(handle, "Set channel mode:\n");
    handle.OnPrintOut(handle, "\techo set_chn_mode [channelMode] > /proc/mi_modules/mi_ao/mi_ao%d\n\n", u32DevId);
    handle.OnPrintOut(handle, "\tchannelMode[0]:Stereo\n");
    handle.OnPrintOut(handle, "\tchannelMode[1]:DoubleMono\n");
    handle.OnPrintOut(handle, "\tchannelMode[2]:DoubleLeft\n");
    handle.OnPrintOut(handle, "\tchannelMode[3]:DoubleRight\n");
    handle.OnPrintOut(handle, "\tchannelMode[4]:Exchange\n");
    handle.OnPrintOut(handle, "\tchannelMode[5]:OnlyLeft\n");
    handle.OnPrintOut(handle, "\tchannelMode[6]:OnlyRight\n");
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_ProcSetDpgaVolume(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                            void *pUsrData)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus = &gp_pImplStatus[u32DevId];
    MI_S8                   s8LeftVolume;
    MI_S8                   s8RightVolume;
    MI_AO_GainFading_e      enFading;
    MHAL_AO_Dma_e           enMhalAoDma;
    MHAL_AUDIO_GainFading_e enMhalFading;

    if (argc != 4)
    {
        goto ILLEGAL_PARAM;
    }
    s8LeftVolume  = CamOsStrtol(argv[1], NULL, 10);
    s8RightVolume = CamOsStrtol(argv[2], NULL, 10);
    enFading      = CamOsStrtoul(argv[3], NULL, 10);
    if (!AO_DPGA_GAIN_VALID(s8LeftVolume) || !AO_DPGA_GAIN_VALID(s8RightVolume))
    {
        goto ILLEGAL_PARAM;
    }

    enMhalAoDma  = _MI_AO_IMPL_MiDevToMhalDev(u32DevId);
    enMhalFading = _MI_AO_IMPL_GetMhalFadingFromMiFading(enFading);
    s32Ret       = MHAL_AUDIO_AO_Dpga_Gain(enMhalAoDma, 0, s8LeftVolume, enMhalFading);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(2117, "Dev%d MHAL_AUDIO_AO_Dpga_Gain failed.\n", enMhalAoDma);
        goto ILLEGAL_PARAM;
    }
    pDevImplStatus->astDpgaInfo[0].s8DpgaGain = s8LeftVolume;
    pDevImplStatus->astDpgaInfo[0].enFading   = enFading;

    s32Ret = MHAL_AUDIO_AO_Dpga_Gain(enMhalAoDma, 1, s8RightVolume, enMhalFading);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(2131, "Dev%d MHAL_AUDIO_AO_Dpga_Gain failed.\n", enMhalAoDma);
        goto ILLEGAL_PARAM;
    }
    pDevImplStatus->astDpgaInfo[1].s8DpgaGain = s8RightVolume;
    pDevImplStatus->astDpgaInfo[1].enFading   = enFading;
    return MI_SUCCESS;

ILLEGAL_PARAM:
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_dpga_gain.\n", u32DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_IMPL_ProcSetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                          void *pUsrData)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus = &gp_pImplStatus[u32DevId];
    MI_BOOL                 bLeftMute;
    MI_BOOL                 bRightMute;
    MI_AO_GainFading_e      enFading;
    MHAL_AO_Dma_e           enMhalAoDma;
    MHAL_AUDIO_GainFading_e enMhalFading;

    if (argc != 4)
    {
        goto ILLEGAL_PARAM;
    }
    bLeftMute  = CamOsStrtoul(argv[1], NULL, 10);
    bRightMute = CamOsStrtoul(argv[2], NULL, 10);
    enFading   = CamOsStrtoul(argv[3], NULL, 10);

    enMhalAoDma  = _MI_AO_IMPL_MiDevToMhalDev(u32DevId);
    enMhalFading = _MI_AO_IMPL_GetMhalFadingFromMiFading(enFading);
    s32Ret       = MHAL_AUDIO_AO_Dpga_Mute(enMhalAoDma, 0, bLeftMute, enMhalFading);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(2178, "Dev%d MHAL_AUDIO_AO_Dpga_Mute failed.\n", enMhalAoDma);
        goto ILLEGAL_PARAM;
    }
    pDevImplStatus->astDpgaInfo[0].bDpgaMute = bLeftMute;
    pDevImplStatus->astDpgaInfo[0].enFading  = enFading;

    s32Ret = MHAL_AUDIO_AO_Dpga_Mute(enMhalAoDma, 1, bRightMute, enMhalFading);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(2192, "Dev%d MHAL_AUDIO_AO_Dpga_Mute failed.\n", enMhalAoDma);
        goto ILLEGAL_PARAM;
    }
    pDevImplStatus->astDpgaInfo[1].bDpgaMute = bRightMute;
    pDevImplStatus->astDpgaInfo[1].enFading  = enFading;
    return MI_SUCCESS;

ILLEGAL_PARAM:
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_dpga_mute.\n", u32DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_IMPL_ProcSetIfMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                        void *pUsrData)
{
    MI_S32       s32Ret;
    MI_BOOL      bLeftMute;
    MI_BOOL      bRightMute;
    MI_AO_If_e   enAoIf;
    MI_S8        s8AoIfIndex;
    MHAL_AO_IF_e enMhalLeftIf;
    MHAL_AO_IF_e enMhalRightIf;

    if (argc != 4)
    {
        goto ILLEGAL_PARAM;
    }
    enAoIf     = CamOsStrtoul(argv[1], NULL, 10);
    bLeftMute  = CamOsStrtoul(argv[2], NULL, 10);
    bRightMute = CamOsStrtoul(argv[3], NULL, 10);
    if (enAoIf < E_MI_AO_IF_DAC_AB || enAoIf > E_MI_AO_IF_HDMI_A)
    {
        goto ILLEGAL_PARAM;
    }
    s32Ret = _MI_AO_IMPL_GetMhalIfsFromMiIf(enAoIf, &enMhalLeftIf, &enMhalRightIf);
    if (s32Ret != MI_SUCCESS)
    {
        goto ILLEGAL_PARAM;
    }
    s8AoIfIndex = _MI_AO_IMPL_GetIfIndex(enAoIf);
    if (s8AoIfIndex == -1)
    {
        AO_ERR(2310, "MI AO device can not identify this interface[%d].\n", enAoIf);
        goto ILLEGAL_PARAM;
    }

    s32Ret = MHAL_AUDIO_AO_If_Mute(enMhalLeftIf, bLeftMute);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(2322, "If[%d] MHAL_AUDIO_AO_If_Mute failed.\n", enMhalLeftIf);
        goto ILLEGAL_PARAM;
    }
    g_aIfInfo[s8AoIfIndex].stMute.bLeftMute = bLeftMute;

    s32Ret = MHAL_AUDIO_AO_If_Mute(enMhalRightIf, bRightMute);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(2334, "If[%d] MHAL_AUDIO_AO_If_Mute failed.\n", enMhalRightIf);
        goto ILLEGAL_PARAM;
    }
    g_aIfInfo[s8AoIfIndex].stMute.bRightMute = bRightMute;
    return MI_SUCCESS;

ILLEGAL_PARAM:
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in set_inf_mute.\n", u32DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static inline MI_BOOL _MI_AO_IMPL_CheckSinGenId(MI_U8 u8SinGenId)
{
    MI_BOOL bFoundSinGenId = FALSE;

    switch (u8SinGenId)
    {
        case 0:
            bFoundSinGenId = TRUE;
            break;
        default:
            break;
    }
    return bFoundSinGenId;
}

static inline MHAL_SineGen_Freq_e _MI_AO_IMPL_GetSinGenFreq(MI_AUDIO_SampleRate_e enSampleRate)
{
    switch (enSampleRate)
    {
        case E_MI_AUDIO_SAMPLE_RATE_8000:
            return E_MHAL_SINEGEN_FREQ_6000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_11025:
            return E_MHAL_SINEGEN_FREQ_4000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_12000:
            return E_MHAL_SINEGEN_FREQ_4000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_16000:
            return E_MHAL_SINEGEN_FREQ_3000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_22050:
            return E_MHAL_SINEGEN_FREQ_2000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_24000:
            return E_MHAL_SINEGEN_FREQ_2000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_32000:
            return E_MHAL_SINEGEN_FREQ_1500HZ;
        case E_MI_AUDIO_SAMPLE_RATE_44100:
            return E_MHAL_SINEGEN_FREQ_1000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_48000:
            return E_MHAL_SINEGEN_FREQ_1000HZ;
        case E_MI_AUDIO_SAMPLE_RATE_96000:
            return E_MHAL_SINEGEN_FREQ_500HZ;
        default:
            return E_MHAL_SINEGEN_FREQ_250HZ;
    }
}

static MI_S32 _MI_AO_IMPL_ProcSinGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                     void *pUsrData)
{
    MI_S32             s32Ret;
    MI_U8              u8SinGenId;
    MI_BOOL            bEnable;
    MHAL_SineGen_Cfg_t stSinGenCfg;
    MHAL_SineGen_e     enSineGen;

    if (argc != 3)
    {
        goto ILLEGAL_PARAM;
    }
    u8SinGenId = CamOsStrtoul(argv[1], NULL, 10);
    bEnable    = CamOsStrtoul(argv[2], NULL, 10);
    if (!_MI_AO_IMPL_CheckSinGenId(u8SinGenId))
    {
        goto ILLEGAL_PARAM;
    }
    enSineGen = E_MHAL_SINEGEN_AO_DMA_A + u8SinGenId;
    if (bEnable)
    {
        memset(&stSinGenCfg, 0, sizeof(stSinGenCfg));
        stSinGenCfg.enFreq = _MI_AO_IMPL_GetSinGenFreq(gp_pImplStatus[u8SinGenId].stDevAttr.enSampleRate);
        stSinGenCfg.s8Gain = 0;
        s32Ret             = MHAL_AUDIO_SineGen_Start(enSineGen, &stSinGenCfg);
    }
    else
    {
        s32Ret = MHAL_AUDIO_SineGen_Stop(enSineGen);
    }
    if (s32Ret != MI_SUCCESS)
    {
        goto ILLEGAL_PARAM;
    }
    return MI_SUCCESS;

ILLEGAL_PARAM:
    handle.OnPrintOut(handle, "MI AO device %d illegal parameter in singen.\n", u32DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AO_IMPL_ProcSetChnMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                         void *pUsrData)
{
    handle.OnPrintOut(handle, "This chip can not support set_chn_mode command.\n");
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static inline MI_S32 _MI_AO_IMPL_DumpPcmData(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    mm_segment_t old_fs;
    void        *pSrcBuf = ps16Buf;
    MI_U16       u16DevId;

    AO_BUG_ON(2598, pDevImplStatus == NULL);
    AO_BUG_ON(2599, ps16Buf == NULL);
    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    (void)u16DevId;

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    kernel_write(pDevImplStatus->pstDumpFile, pSrcBuf, u32Len, &pDevImplStatus->pstDumpFile->f_pos);
    set_fs(old_fs);
    return MI_SUCCESS;
}

static inline MI_BOOL _MI_AO_IMPL_ProcDumpPcmDataCheckParam(MI_U8 argc, MI_U8 **argv)
{
    char   *enableDump;
    MI_BOOL bCheckParamPass = FALSE;

    if (argc == 3)
    {
        enableDump = (char *)argv[2];
        if (strcmp(enableDump, "ON") == 0 || strcmp(enableDump, "on") == 0 || strcmp(enableDump, "1") == 0
            || strcmp(enableDump, "OFF") == 0 || strcmp(enableDump, "off") == 0 || strcmp(enableDump, "0") == 0)
        {
            bCheckParamPass = TRUE;
        }
    }
    return bCheckParamPass;
}

static inline MI_BOOL _MI_AO_IMPL_ProcGetDumpEnable(char *enableDump)
{
    MI_BOOL bEnableDump = FALSE;

    if (strcmp(enableDump, "ON") == 0 || strcmp(enableDump, "on") == 0 || strcmp(enableDump, "1") == 0)
    {
        bEnableDump = TRUE;
    }
    return bEnableDump;
}

static MI_S32 _MI_AO_IMPL_OpenDumpPcmFile(_MI_AO_DevImplStatus_t *pDevImplStatus, char *dumpPath)
{
    char   nameOfDumpFile[256] = {0};
    char   soundModeStr[16]    = {0};
    MI_U32 u32DevId;

    AO_CHECK_POINTER(2674, pDevImplStatus);
    AO_CHECK_POINTER(2675, dumpPath);

    u32DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    switch (pDevImplStatus->stDevAttr.enSoundMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
            strcpy(soundModeStr, "Mono");
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            strcpy(soundModeStr, "Stereo");
            break;
        default:
            break;
    }

    if (dumpPath[strlen(dumpPath) - 1] == '/')
    {
        snprintf(nameOfDumpFile, sizeof(nameOfDumpFile) - 1, "%sDev%d_%s_%d.pcm", dumpPath, u32DevId, soundModeStr,
                 pDevImplStatus->stDevAttr.enSampleRate);
    }
    else
    {
        snprintf(nameOfDumpFile, sizeof(nameOfDumpFile) - 1, "%s/Dev%d_%s_%d.pcm", dumpPath, u32DevId, soundModeStr,
                 pDevImplStatus->stDevAttr.enSampleRate);
    }

    pDevImplStatus->pstDumpFile = filp_open(nameOfDumpFile, O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (IS_ERR(pDevImplStatus->pstDumpFile))
    {
        return MI_AO_ERR_BUSY;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_CloseDumpPcmFile(_MI_AO_DevImplStatus_t *pDevImplStatus)
{
    MI_U32 u32DevId;

    AO_CHECK_POINTER(2725, pDevImplStatus);
    u32DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    (void)u32DevId;
    filp_close(pDevImplStatus->pstDumpFile, NULL);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_ProcDumpPcmData(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                          void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus = &gp_pImplStatus[u32DevId];
    char                   *dumpPath;
    char                   *enableDump;
    MI_BOOL                 bEnableDump;
    MI_S32                  s32Ret;

    if (!_MI_AO_IMPL_ProcDumpPcmDataCheckParam(argc, argv) || pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        goto ILLEGAL_PARAM;
    }
    dumpPath    = (char *)argv[1];
    enableDump  = (char *)argv[2];
    bEnableDump = _MI_AO_IMPL_ProcGetDumpEnable(enableDump);

    CamOsRwsemDownWrite(&pDevImplStatus->stDevWriteLock);
    if (pDevImplStatus->bDumpEnable == FALSE && bEnableDump == TRUE)
    {
        s32Ret = _MI_AO_IMPL_OpenDumpPcmFile(pDevImplStatus, dumpPath);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsRwsemUpWrite(&pDevImplStatus->stDevWriteLock);
            goto ILLEGAL_PARAM;
        }
        pDevImplStatus->bDumpEnable = TRUE;
    }
    else if (pDevImplStatus->bDumpEnable == TRUE && bEnableDump == FALSE)
    {
        _MI_AO_IMPL_CloseDumpPcmFile(pDevImplStatus);
        pDevImplStatus->bDumpEnable = FALSE;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stDevWriteLock);
    return MI_SUCCESS;

ILLEGAL_PARAM:
    AO_ERR(2775, "MI AO device %d illegal parameter in dump_data.\n", u32DevId);
    return MI_AO_ERR_ILLEGAL_PARAM;
}

static MI_ModuleDev_Proc_DbgFsCmd_t g_astAoDbgFsCmds[] = {
    {"set_dpga_volume", _MI_AO_IMPL_ProcSetDpgaVolume},
    {"set_dpga_mute", _MI_AO_IMPL_ProcSetDpgaMute},
    {"set_inf_mute", _MI_AO_IMPL_ProcSetIfMute},
    {"singen", _MI_AO_IMPL_ProcSinGen},
    {"set_chn_mode", _MI_AO_IMPL_ProcSetChnMode},
    {"dump_data", _MI_AO_IMPL_ProcDumpPcmData},
};

MI_S32 MI_AO_IMPL_DebugProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                     void *pUsrData)
{
    MI_U32 i;

    for (i = 0; i < sizeof(g_astAoDbgFsCmds) / sizeof(g_astAoDbgFsCmds[0]); i++)
    {
        if (g_astAoDbgFsCmds[i].fpExecCmd != NULL && strcmp((char *)argv[0], g_astAoDbgFsCmds[i].pu8Cmd) == 0)
        {
            g_astAoDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
        }
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_RegisterDevice(MI_U16 u16DevId)
{
    MI_S32                      s32Ret = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t     *pstModInfo;
    MI_SYS_DRV_HANDLE           hDevSysHandle;
    _MI_AO_DevImplStatus_t     *pDevImplStatus;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    AO_CHECK_DEV(2830, u16DevId);

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (pstModInfo == NULL)
    {
        AO_ERR(2835, "MI AO device %d failed to alloc memory for mi_sys_ModuleDevInfo_t.\n", u16DevId);
        return MI_AO_ERR_NOMEM;
    }
    memset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId          = E_MI_MODULE_ID_AO;
    pstModInfo->u32DevId           = u16DevId;
    pstModInfo->u32DevPassNum      = 1;
    pstModInfo->u32DevInputPortNum = 0;
    pstModInfo->u32DevOutputPortNum = 0;
    pstModInfo->u32DevChnNum       = 0;
    pDevImplStatus                 = &gp_pImplStatus[u16DevId];

    memset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
    stModuleProcfsOps.OnDumpDevAttr = _MI_AO_IMPL_OnDumpDevAttr;
    stModuleProcfsOps.OnHelp        = _MI_AO_IMPL_OnHelp;
    stModuleProcfsOps.OnExecCmd     = MI_AO_IMPL_DebugProcOnExecCmd;

    hDevSysHandle = mi_sys_RegisterDev(pstModInfo, pDevImplStatus, &stModuleProcfsOps,
                                       MI_SYS_Proc_CommonRealGetSelfDir(MI_DEVICE_GetSelfDir_ao()));
    if (hDevSysHandle == NULL)
    {
        AO_ERR(2872, "MI AO device %d failed to register dev.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
    }
    else
    {
        pDevImplStatus->hDevSysHandle = hDevSysHandle;
    }
    CamOsMemRelease(pstModInfo);
    return s32Ret;
}

static inline MI_S32 _MI_AO_IMPL_UnRegisterDevice(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(2900, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    s32Ret         = mi_sys_UnRegisterDev(pDevImplStatus->hDevSysHandle);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(2907, "MI AO device %d failed to unregister dev.\n", u16DevId);
    }
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (CamOsAtomicRead(&stAoRefCount) == 0)
    {
        s32Ret = MHAL_AUDIO_Init(NULL);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(2927, "MI_AO failed to call MHAL_AUDIO_Init.\n");
        }
    }
    CamOsAtomicIncReturn(&stAoRefCount);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (CamOsAtomicDecReturn(&stAoRefCount) == 0)
    {
        s32Ret = MHAL_AUDIO_DeInit();
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(2950, "MI_AO call failed to call MHAL_AUDIO_DeInit.\n");
        }
    }
    return s32Ret;
}

static inline MI_S32 _MI_AO_IMPL_CalculateMmaBufSize(MI_AO_Attr_t *pstAttr, MI_U32 *pu32BufSize)
{
    MI_U8  u8FormatBytes;
    MI_U8  u8ChnCntOfSoundMode;
    MI_U32 u32PeroidSizeOfApp;
    MI_U32 u32DmaBufferSize;

    u8FormatBytes       = _MI_AO_IMPL_FormatToBytes(pstAttr->enFormat);
    u8ChnCntOfSoundMode = _MI_AO_IMPL_SoundModeToChannelCount(pstAttr->enSoundMode);

    if (pstAttr->u32PeriodSize == 0)
    {
        *pu32BufSize = MI_AO_MAX_MMA_BUF_SIZE;
        return MI_SUCCESS;
    }

    u32PeroidSizeOfApp = u8FormatBytes * u8ChnCntOfSoundMode * pstAttr->u32PeriodSize;
    if (u32PeroidSizeOfApp > MI_AO_MAX_MMA_BUF_SIZE)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    u32DmaBufferSize = u32PeroidSizeOfApp * 4;
    if (u32DmaBufferSize > MI_AO_MAX_MMA_BUF_SIZE)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (u32DmaBufferSize <= 64 * 1024)
    {
        u32DmaBufferSize = 64 * 1024;
    }
    else if (u32DmaBufferSize <= 128 * 1024)
    {
        u32DmaBufferSize = 128 * 1024;
    }
    else
    {
        u32DmaBufferSize = MI_AO_MAX_MMA_BUF_SIZE;
    }
    *pu32BufSize = u32DmaBufferSize;
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_AllocDmaBuffer(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    MI_U8                   u8BufName[64];
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    if (u16DevId >= MI_AO_MAX_DEV_NUM)
    {
        AO_ERR(3029, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", "", 3029, u16DevId,
               MI_AO_MAX_DEV_NUM - 1);
        return MI_AO_ERR_INVALID_DEVID;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    if (AODmaBufferSize != 0 && AODmaBufferSize % 4 == 0)
    {
        pDevImplStatus->u32DmaBufSize = AODmaBufferSize * 1024;
    }
    else
    {
        pDevImplStatus->u32DmaBufSize = pDevImplStatus->u32MmaBufSize;
    }

    memset(u8BufName, 0, sizeof(u8BufName));
    snprintf((char *)u8BufName, sizeof(u8BufName) - 1, "ao-Dev%d-dma", u16DevId);
    s32Ret = mi_sys_PrivateDevChnHeapAlloc(pDevImplStatus->hDevSysHandle, 0, NULL, u8BufName,
                                           pDevImplStatus->u32DmaBufSize, &pDevImplStatus->u64DmaBufPhyAddr, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3056, "MI AO device %d failed to alloc sys private device channel heap!!!\n", u16DevId);
        return s32Ret;
    }

    pDevImplStatus->pDmaBufVirAddr =
        mi_sys_Vmap(pDevImplStatus->u64DmaBufPhyAddr, pDevImplStatus->u32DmaBufSize, FALSE);
    if (pDevImplStatus->pDmaBufVirAddr == NULL)
    {
        AO_ERR(3067, "MI AO device %d failed to vmap alloc buffer!!!\n", u16DevId);
        mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pDevImplStatus->u64DmaBufPhyAddr);
        return MI_AO_ERR_NOMEM;
    }
    memset(pDevImplStatus->pDmaBufVirAddr, 0, pDevImplStatus->u32DmaBufSize);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_FreeDmaBuffer(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(3095, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    if (pDevImplStatus->pDmaBufVirAddr != NULL)
    {
        mi_sys_UnVmap(pDevImplStatus->pDmaBufVirAddr);
        pDevImplStatus->pDmaBufVirAddr = NULL;
    }
    s32Ret = mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pDevImplStatus->u64DmaBufPhyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3111, "MI_AO call failed to call mi_sys_PrivateDevChnHeapFree, phy addr[0x%llx]\n",
               pDevImplStatus->u64DmaBufPhyAddr);
    }
    pDevImplStatus->u64DmaBufPhyAddr = 0;
    pDevImplStatus->u32DmaBufSize    = 0;
    return s32Ret;
}

static inline MI_S32 _MI_AO_IMPL_AllocTmpBuffer(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    MI_U8                   u8BufName[64];
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    if (u16DevId >= MI_AO_MAX_DEV_NUM)
    {
        AO_ERR(3134, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", "", 3134, u16DevId,
               MI_AO_MAX_DEV_NUM - 1);
        return MI_AO_ERR_INVALID_DEVID;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    if (AODmaBufferSize != 0 && AODmaBufferSize % 4 == 0)
    {
        pDevImplStatus->u32TmpBufSize = AODmaBufferSize * 1024;
    }
    else
    {
        pDevImplStatus->u32TmpBufSize = pDevImplStatus->u32MmaBufSize;
    }

    memset(u8BufName, 0, sizeof(u8BufName));
    snprintf((char *)u8BufName, sizeof(u8BufName) - 1, "ao-Dev%d-tmp", u16DevId);
    s32Ret = mi_sys_PrivateDevChnHeapAlloc(pDevImplStatus->hDevSysHandle, 0, NULL, u8BufName,
                                           pDevImplStatus->u32TmpBufSize, &pDevImplStatus->u64TmpBufPhyAddr, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3157, "MI AO device %d failed to alloc sys private device channel heap!!!\n", u16DevId);
        return s32Ret;
    }

    pDevImplStatus->pTmpBufVirAddr =
        mi_sys_Vmap(pDevImplStatus->u64TmpBufPhyAddr, pDevImplStatus->u32TmpBufSize, FALSE);
    if (pDevImplStatus->pTmpBufVirAddr == NULL)
    {
        AO_ERR(3168, "MI AO device %d failed to vmap alloc buffer!!!\n", u16DevId);
        mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pDevImplStatus->u64TmpBufPhyAddr);
        return MI_AO_ERR_NOMEM;
    }
    memset(pDevImplStatus->pTmpBufVirAddr, 0, pDevImplStatus->u32TmpBufSize);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_FreeTmpBuffer(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(3196, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    if (pDevImplStatus->pTmpBufVirAddr != NULL)
    {
        mi_sys_UnVmap(pDevImplStatus->pTmpBufVirAddr);
        pDevImplStatus->pTmpBufVirAddr = NULL;
    }
    s32Ret = mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pDevImplStatus->u64TmpBufPhyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3213, "MI_AO call failed to call mi_sys_PrivateDevChnHeapFree, phy addr[0x%llx]\n",
               pDevImplStatus->u64TmpBufPhyAddr);
    }
    pDevImplStatus->u64TmpBufPhyAddr = 0;
    pDevImplStatus->u32TmpBufSize    = 0;
    return s32Ret;
}

static inline MI_S32 _MI_AO_IMPL_OpenDma(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Dma_e           enMhalDmaIdx;
    MHAL_AUDIO_PcmCfg_t     stDmaConfig;
    MI_U8                   u8ChnCntOfSoundMode;

    AO_CHECK_DEV(3238, u16DevId);
    pDevImplStatus      = &gp_pImplStatus[u16DevId];
    enMhalDmaIdx        = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    u8ChnCntOfSoundMode = _MI_AO_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);

    memset(&stDmaConfig, 0, sizeof(stDmaConfig));
    stDmaConfig.enRate = _MI_AO_IMPL_MiSampleRateToMhalSampleRate(pDevImplStatus->stDevAttr.enSampleRate);
    if (stDmaConfig.enRate == E_MHAL_AUDIO_RATE_96K || stDmaConfig.enRate == E_MHAL_AUDIO_RATE_192K)
    {
        stDmaConfig.enRate = E_MHAL_AUDIO_RATE_48K;
    }
    stDmaConfig.enWidth     = _MI_AO_IMPL_MiFormatToMhalBitWidth(pDevImplStatus->stDevAttr.enFormat);
    stDmaConfig.u16Channels = u8ChnCntOfSoundMode;
    stDmaConfig.enChMode    = _MI_AO_IMPL_GetMhalChannelModeFromMiChannelMode(pDevImplStatus->stDevAttr.enChannelMode);
    if (u8ChnCntOfSoundMode == 1)
    {
        stDmaConfig.u8IsOnlyEvenCh = TRUE;
    }
    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        stDmaConfig.bInterleaved  = TRUE;
        stDmaConfig.pu8DmaArea    = pDevImplStatus->pDmaBufVirAddr;
        stDmaConfig.phyDmaAddr    = pDevImplStatus->u64DmaBufPhyAddr;
        stDmaConfig.u32PeriodSize = 32;
        stDmaConfig.u32BufferSize = pDevImplStatus->u32DmaBufSize & ~31;
        AO_BUG_ON(3276, stDmaConfig.u32BufferSize == 0);
        pDevImplStatus->u32DmaBufSize = stDmaConfig.u32BufferSize;
        pDevImplStatus->u32TmpBufSize = stDmaConfig.u32BufferSize;
    }

    s32Ret = MHAL_AUDIO_AO_Config(enMhalDmaIdx, &stDmaConfig);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3293, "Dev%d MHAL_AUDIO_AO_Config failed.\n", enMhalDmaIdx);
        AO_ERR(3294, "MI AO device %d failed to call MHAL_AUDIO_AO_Config.\n", u16DevId);
        return s32Ret;
    }
    s32Ret = MHAL_AUDIO_AO_Open(enMhalDmaIdx);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3307, "Dev%d MHAL_AUDIO_AO_Open failed.\n", enMhalDmaIdx);
        AO_ERR(3308, "MI AO device %d failed to call MHAL_AUDIO_AO_Open.\n", u16DevId);
        return s32Ret;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_StartDma(MI_U16 u16DevId)
{
    MI_S32        s32Ret;
    MHAL_AO_Dma_e enMhalAoDma;

    AO_CHECK_DEV(3331, u16DevId);
    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    s32Ret      = MHAL_AUDIO_AO_Start(enMhalAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3338, "Dev%d MHAL_AUDIO_AO_Start failed.\n", enMhalAoDma);
        AO_ERR(3339, "MI AO device %d failed to call MHAL_AUDIO_AO_Start.\n", u16DevId);
    }
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_StopDma(MI_U16 u16DevId)
{
    MI_S32        s32Ret;
    MHAL_AO_Dma_e enMhalAoDma;

    AO_CHECK_DEV(3360, u16DevId);
    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    s32Ret      = MHAL_AUDIO_AO_Stop(enMhalAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3367, "Dev%d MHAL_AUDIO_AO_Stop failed.\n", enMhalAoDma);
        AO_ERR(3368, "MI AO device %d failed to call MHAL_AUDIO_AO_Stop.\n", u16DevId);
        return s32Ret;
    }
    s32Ret = MHAL_AUDIO_AO_PrepareToRestart(enMhalAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3377, "Dev%d MHAL_AUDIO_AO_PrepareToRestart failed.\n", enMhalAoDma);
        AO_ERR(3378, "MI AO device %d failed to call MHAL_AUDIO_AO_PrepareToRestart.\n", u16DevId);
        return s32Ret;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_PauseDma(MI_U16 u16DevId)
{
    MI_S32        s32Ret;
    MHAL_AO_Dma_e enMhalAoDma;

    AO_CHECK_DEV(3397, u16DevId);
    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    s32Ret      = MHAL_AUDIO_AO_Pause(enMhalAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3404, "Dev%d MHAL_AUDIO_AO_Pause failed.\n", enMhalAoDma);
        AO_ERR(3405, "MI AO device %d failed to call MHAL_AUDIO_AO_Pause.\n", u16DevId);
    }
    return s32Ret;
}

static inline MI_S32 _MI_AO_IMPL_ResumeDma(MI_U16 u16DevId)
{
    MI_S32        s32Ret;
    MHAL_AO_Dma_e enMhalAoDma;

    AO_CHECK_DEV(3426, u16DevId);
    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    s32Ret      = MHAL_AUDIO_AO_Resume(enMhalAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3433, "Dev%d MHAL_AUDIO_AO_Resume failed.\n", enMhalAoDma);
        AO_ERR(3434, "MI AO device %d failed to call MHAL_AUDIO_AO_Resume.\n", u16DevId);
    }
    return s32Ret;
}

static inline MI_S32 _MI_AO_IMPL_CloseDma(MI_U16 u16DevId)
{
    MI_S32        s32Ret;
    MHAL_AO_Dma_e enMhalAoDma;

    AO_CHECK_DEV(3455, u16DevId);
    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    s32Ret      = MHAL_AUDIO_AO_Close(enMhalAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3462, "Dev%d MHAL_AUDIO_AO_Close failed.\n", enMhalAoDma);
        AO_ERR(3463, "MI AO device %d failed to call MHAL_AUDIO_AO_Close.\n", u16DevId);
    }
    return s32Ret;
}

static void _MI_AO_IMPL_ApplyVolume(_MI_AO_DevImplStatus_t *pDevImplStatus, MHAL_AO_Dma_e enMhalAoDma)
{
    MI_U8 u8Chn;

    for (u8Chn = 0; u8Chn < 2; u8Chn++)
    {
        MHAL_AUDIO_GainFading_e enFading = _MI_AO_IMPL_GetMhalFadingFromMiFading(pDevImplStatus->astDpgaInfo[u8Chn].enFading);

        if (MHAL_AUDIO_AO_Dpga_Gain(enMhalAoDma, u8Chn, pDevImplStatus->astDpgaInfo[u8Chn].s8DpgaGain, enFading) != MI_SUCCESS
            || (pDevImplStatus->astDpgaInfo[u8Chn].bDpgaMute
                && MHAL_AUDIO_AO_Dpga_Mute(enMhalAoDma, u8Chn, TRUE, enFading) != MI_SUCCESS))
        {
            AO_ERR(3560, "Dev%d failed to set the volume of channel %d.\n", enMhalAoDma, u8Chn);
        }
    }
}

static inline MI_S32 _MI_AO_IMPL_AttachIf(MI_U16 u16DevId, MI_AO_If_e enAoIf)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Dma_e           enMhalAoDma;
    MHAL_AO_IF_e            enMhalLeftIf;
    MHAL_AO_IF_e            enMhalRightIf;
    MHAL_AO_Attach_t        stAoAttach;

    AO_CHECK_DEV(3487, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    if ((pDevImplStatus->enAoIf & enAoIf))
    {
        return MI_SUCCESS;
    }

    s32Ret = _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode(u16DevId, enAoIf, &enMhalLeftIf, &enMhalRightIf);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3505, "MI AO device %d failed to call _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode.\n", u16DevId);
        return s32Ret;
    }
    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);

    memset(&stAoAttach, 0, sizeof(stAoAttach));
    stAoAttach.enAoDma  = enMhalAoDma;
    stAoAttach.nAoDmaCh = 0;
    stAoAttach.enAoIf   = enMhalLeftIf;
    s32Ret = MHAL_AUDIO_AO_Attach(&stAoAttach);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3524, "Dev%d MHAL_AUDIO_AO_Attach failed.\n", stAoAttach.enAoDma);
        AO_ERR(3525, "MI AO device %d failed to call MHAL_AUDIO_AO_Attach, mhal Chn[%d] If[%d].\n", u16DevId,
               stAoAttach.nAoDmaCh, stAoAttach.enAoIf);
        return s32Ret;
    }
    pDevImplStatus->enLeftAoIf |= enMhalLeftIf;

    memset(&stAoAttach, 0, sizeof(stAoAttach));
    stAoAttach.enAoDma  = enMhalAoDma;
    stAoAttach.nAoDmaCh = 1;
    stAoAttach.enAoIf   = enMhalRightIf;
    s32Ret = MHAL_AUDIO_AO_Attach(&stAoAttach);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3547, "Dev%d MHAL_AUDIO_AO_Attach failed.\n", stAoAttach.enAoDma);
        AO_ERR(3548, "MI AO device %d failed to call MHAL_AUDIO_AO_Attach, mhal Chm[%d] If[%d].\n", u16DevId,
               stAoAttach.nAoDmaCh, stAoAttach.enAoIf);
        stAoAttach.nAoDmaCh = 0;
        stAoAttach.enAoIf   = enMhalLeftIf;
        if (MHAL_AUDIO_AO_Detach(&stAoAttach) == MI_SUCCESS)
        {
            pDevImplStatus->enLeftAoIf &= ~enMhalLeftIf;
        }
        return s32Ret;
    }
    pDevImplStatus->enRightAoIf |= enMhalRightIf;
    if (pDevImplStatus->enAoIf == E_MI_AO_IF_NONE)
    {
        _MI_AO_IMPL_ApplyVolume(pDevImplStatus, enMhalAoDma);
    }
    pDevImplStatus->enAoIf |= enAoIf;

    if (enAoIf == E_MI_AO_IF_I2S_A)
    {
        g_au8I2sTxRefCnt[0]++;
    }
    else if (enAoIf == E_MI_AO_IF_I2S_B)
    {
        g_au8I2sTxRefCnt[1]++;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_DetachIf(MI_U16 u16DevId, MI_AO_If_e enAoIf)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Dma_e           enMhalAoDma;
    MHAL_AO_IF_e            enMhalLeftIf;
    MHAL_AO_IF_e            enMhalRightIf;
    MHAL_AO_Attach_t        stAoDetach;

    AO_CHECK_DEV(3596, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    if (!(pDevImplStatus->enAoIf & enAoIf))
    {
        return MI_SUCCESS;
    }

    s32Ret = _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode(u16DevId, enAoIf, &enMhalLeftIf, &enMhalRightIf);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3614, "MI AO device %d failed to call _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode.\n", u16DevId);
        return s32Ret;
    }
    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);

    memset(&stAoDetach, 0, sizeof(stAoDetach));
    stAoDetach.enAoDma  = enMhalAoDma;
    stAoDetach.nAoDmaCh = 0;
    stAoDetach.enAoIf   = enMhalLeftIf;
    s32Ret = MHAL_AUDIO_AO_Detach(&stAoDetach);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3629, "Dev%d MHAL_AUDIO_AO_Detach failed.\n", stAoDetach.enAoDma);
        AO_ERR(3630, "MI AO device %d failed to call MHAL_AUDIO_AO_Detach, mhal Chn[%d] If[%d].\n", u16DevId,
               stAoDetach.nAoDmaCh, stAoDetach.enAoIf);
        return s32Ret;
    }
    pDevImplStatus->enLeftAoIf &= ~enMhalLeftIf;

    memset(&stAoDetach, 0, sizeof(stAoDetach));
    stAoDetach.enAoDma  = enMhalAoDma;
    stAoDetach.nAoDmaCh = 1;
    stAoDetach.enAoIf   = enMhalRightIf;
    s32Ret = MHAL_AUDIO_AO_Detach(&stAoDetach);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(3650, "Dev%d MHAL_AUDIO_AO_Detach failed.\n", stAoDetach.enAoDma);
        AO_ERR(3651, "MI AO device %d failed to call MHAL_AUDIO_AO_Detach, mhal Chn[%d] If[%d].\n", u16DevId,
               stAoDetach.nAoDmaCh, stAoDetach.enAoIf);
        return s32Ret;
    }
    pDevImplStatus->enRightAoIf &= ~enMhalRightIf;
    pDevImplStatus->enAoIf &= ~enAoIf;

    if (enAoIf == E_MI_AO_IF_I2S_A)
    {
        g_au8I2sTxRefCnt[0]--;
        if (g_au8I2sTxRefCnt[0] == 0)
        {
            memset(&g_aI2sTxConfig[0], 0, sizeof(MI_AUDIO_I2sConfig_t));
        }
    }
    else if (enAoIf == E_MI_AO_IF_I2S_B)
    {
        g_au8I2sTxRefCnt[1]--;
        if (g_au8I2sTxRefCnt[1] == 0)
        {
            memset(&g_aI2sTxConfig[1], 0, sizeof(MI_AUDIO_I2sConfig_t));
        }
    }
    return MI_SUCCESS;
}

inline MI_BOOL _MI_AO_IMPL_CheckIfAttachToDevice(MI_U16 u16DevId, MI_AO_If_e enAoIf)
{
    MI_U8       u8DevSupportIfIdx;
    MI_U8       u8DevSupportIfCnt;
    MI_AO_If_e *pDevSupportIfs;
    MI_BOOL     bFound = FALSE;

    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        if (u16DevId - MI_AO_PASSTHROUGH_DEV_START
            >= sizeof(aU8PassthroughDevSupportIfCnt) / sizeof(aU8PassthroughDevSupportIfCnt[0]))
        {
            AO_ERR(3783, "Dev%d is not support now !\n", u16DevId);
            return FALSE;
        }
        pDevSupportIfs    = pPassthroughDevSupportIfsArray[u16DevId - MI_AO_PASSTHROUGH_DEV_START];
        u8DevSupportIfCnt = aU8PassthroughDevSupportIfCnt[u16DevId - MI_AO_PASSTHROUGH_DEV_START];
    }
    else
    {
        pDevSupportIfs    = pDevSupportIfsArray[u16DevId];
        u8DevSupportIfCnt = aU8DevSupportIfCnt[u16DevId];
    }

    for (u8DevSupportIfIdx = 0; u8DevSupportIfIdx < u8DevSupportIfCnt; u8DevSupportIfIdx++)
    {
        if (pDevSupportIfs[u8DevSupportIfIdx] == enAoIf)
        {
            bFound = TRUE;
            break;
        }
    }
    return bFound;
}

MI_BOOL _MI_AO_IMPL_CheckIfsWithDeviceSampleRate(MI_AUDIO_SampleRate_e enDevSampleRate, MI_AO_If_e enAoIf)
{
    MI_U8                  u8IfSupportSampleRateIdx;
    MI_U8                  u8IfSupportSampleRateCnt;
    MI_BOOL                bFound = FALSE;
    MI_AUDIO_SampleRate_e *pIfSupportSampleRate;

    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
        case E_MI_AO_IF_DAC_CD:
            pIfSupportSampleRate     = aDacSupportSampleRate;
            u8IfSupportSampleRateCnt = sizeof(aDacSupportSampleRate) / sizeof(aDacSupportSampleRate[0]);
            break;
        case E_MI_AO_IF_I2S_A:
        case E_MI_AO_IF_I2S_B:
            pIfSupportSampleRate     = aI2sSupportSampleRate;
            u8IfSupportSampleRateCnt = sizeof(aI2sSupportSampleRate) / sizeof(aI2sSupportSampleRate[0]);
            break;
        case E_MI_AO_IF_ECHO_A:
            pIfSupportSampleRate     = aEchoSupportSampleRate;
            u8IfSupportSampleRateCnt = sizeof(aEchoSupportSampleRate) / sizeof(aEchoSupportSampleRate[0]);
            break;
        case E_MI_AO_IF_HDMI_A:
            pIfSupportSampleRate     = aHdmiSupportSampleRate;
            u8IfSupportSampleRateCnt = sizeof(aHdmiSupportSampleRate) / sizeof(aHdmiSupportSampleRate[0]);
            break;
        default:
            pIfSupportSampleRate     = NULL;
            u8IfSupportSampleRateCnt = 0;
            break;
    }

    for (u8IfSupportSampleRateIdx = 0; u8IfSupportSampleRateIdx < u8IfSupportSampleRateCnt; u8IfSupportSampleRateIdx++)
    {
        if (pIfSupportSampleRate[u8IfSupportSampleRateIdx] == enDevSampleRate)
        {
            bFound = TRUE;
            break;
        }
    }
    return bFound;
}

MI_BOOL _MI_AO_IMPL_CheckMixerSampleRate(MI_U16 u16DevId, MI_AUDIO_SampleRate_e enMixerSampleRate)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus = &gp_pImplStatus[u16DevId];
    MI_S32                  s32I2sTxSetId;

    if (pDevImplStatus->enAoIfIsMixing & E_MI_AO_IF_I2S_A)
    {
        s32I2sTxSetId = _MI_AO_IMPL_I2sIfToI2sSet(E_MI_AO_IF_I2S_A);
        if (g_aI2sTxConfig[s32I2sTxSetId].enSampleRate != enMixerSampleRate)
        {
            return FALSE;
        }
    }
    return TRUE;
}

static inline MI_S32 _MI_AO_IMPL_SetDefalutMixerSampleRate(MI_AUDIO_SampleRate_e *penMixerSampleRate)
{
    AO_CHECK_POINTER(3906, penMixerSampleRate);
    if (*penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && *penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000
        && *penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000 && *penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        *penMixerSampleRate = E_MI_AUDIO_SAMPLE_RATE_48000;
    }
    return MI_SUCCESS;
}

static inline void _MI_AO_IMPL_DetachAllIf(MI_U16 u16DevId, MI_AO_If_e enAoIf)
{
    if (enAoIf & E_MI_AO_IF_DAC_AB)
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_DAC_AB);
    }
    if (enAoIf & E_MI_AO_IF_DAC_CD)
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_DAC_CD);
    }
    if (enAoIf & E_MI_AO_IF_I2S_A)
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_I2S_A);
    }
    if (enAoIf & E_MI_AO_IF_I2S_B)
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_I2S_B);
    }
    if (enAoIf & E_MI_AO_IF_ECHO_A)
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_ECHO_A);
    }
    if (enAoIf & E_MI_AO_IF_HDMI_A)
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_HDMI_A);
    }
}

static MI_BOOL _MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(MI_U16 u16DevId, MI_AO_Attr_t *pDevAttr,
                                                                     MI_AO_If_e enAoIf)
{
    MI_BOOL bIfAttach;
    MI_BOOL bSampleRate;

    bIfAttach   = _MI_AO_IMPL_CheckIfAttachToDevice(u16DevId, enAoIf);
    bSampleRate = _MI_AO_IMPL_CheckIfsWithDeviceSampleRate(pDevAttr->enSampleRate, enAoIf);
    return bIfAttach && bSampleRate;
}

static MI_S32 _MI_AO_IMPL_CheckI2sAttrBeforeAttachIf(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_U8 u8I2sTxSetId)
{
    MI_AUDIO_I2sConfig_t stUninitI2sConif;
    MI_U16               u16DevId;

    memset(&stUninitI2sConif, 0, sizeof(stUninitI2sConif));
    AO_CHECK_POINTER(4305, pDevImplStatus);
    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);

    if (pDevImplStatus->stDevAttr.enSampleRate != g_aI2sTxConfig[u8I2sTxSetId].enSampleRate)
    {
        AO_ERR(4310, "The sample rate of I2S TX %c[%d] is not match to MI AO device %d [%d]\n", u8I2sTxSetId + 'A',
               g_aI2sTxConfig[u8I2sTxSetId].enSampleRate, u16DevId, pDevImplStatus->stDevAttr.enSampleRate);
        return MI_AO_ERR_NOT_PERM;
    }
    if (memcmp(&g_aI2sTxConfig[u8I2sTxSetId], &stUninitI2sConif, sizeof(stUninitI2sConif)) == 0)
    {
        AO_ERR(4327, "The I2s Tx %c is uninitialized.\n", u8I2sTxSetId + 'A');
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_CheckNewIfsCanAttachToDevice(_MI_AO_DevImplStatus_t *pDevImplStatus,
                                                              MI_AO_If_e              enAoIfs)
{
    MI_U16 u16DevId;

    AO_CHECK_POINTER(4345, pDevImplStatus);
    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if ((enAoIfs & E_MI_AO_IF_DAC_AB) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_DAC_AB))
    {
        if (!_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr,
                                                                   E_MI_AO_IF_DAC_AB))
        {
            AO_ERR(4354, "Dev%d can not attach DAC_AB.\n", u16DevId);
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }
    if ((enAoIfs & E_MI_AO_IF_DAC_CD) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_DAC_CD))
    {
        if (!_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr,
                                                                   E_MI_AO_IF_DAC_CD))
        {
            AO_ERR(4365, "Dev%d can not attach DAC_CD.\n", u16DevId);
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }
    if ((enAoIfs & E_MI_AO_IF_I2S_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_A))
    {
        if (!_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr,
                                                                   E_MI_AO_IF_I2S_A))
        {
            AO_ERR(4376, "Dev%d can not attach I2S_A.\n", u16DevId);
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }
    if ((enAoIfs & E_MI_AO_IF_I2S_B) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_B))
    {
        if (!_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr,
                                                                   E_MI_AO_IF_I2S_B))
        {
            AO_ERR(4387, "Dev%d can not attach I2S_B.\n", u16DevId);
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }
    if ((enAoIfs & E_MI_AO_IF_ECHO_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_ECHO_A))
    {
        if (!_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr,
                                                                   E_MI_AO_IF_ECHO_A))
        {
            AO_ERR(4398, "Dev%d can not attach ECHO_A.\n", u16DevId);
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }
    if ((enAoIfs & E_MI_AO_IF_HDMI_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_HDMI_A))
    {
        if (!_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr,
                                                                   E_MI_AO_IF_HDMI_A))
        {
            AO_ERR(4409, "Dev%d can not attach HDMI_A.\n", u16DevId);
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AO_IMPL_AttachNewIfs(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_AO_If_e enNewIfs,
                                              MI_BOOL *bAttachIfsArray)
{
    MI_S32 s32Ret;
    MI_U16 u16DevId;

    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if ((enNewIfs & E_MI_AO_IF_DAC_AB) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_DAC_AB))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_DAC_AB);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4442, "MI AO device %d failed to attach DAC_AB.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[0] = TRUE;
    }
    if ((enNewIfs & E_MI_AO_IF_DAC_CD) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_DAC_CD))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_DAC_CD);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4457, "MI AO device %d failed to attach DAC_CD.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[1] = TRUE;
    }
    if ((enNewIfs & E_MI_AO_IF_I2S_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_A))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_I2S_A);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4472, "MI AO device %d failed to attach I2S_A.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[2] = TRUE;
    }
    if ((enNewIfs & E_MI_AO_IF_I2S_B) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_B))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_I2S_B);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4487, "MI AO device %d failed to attach I2S_B.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[3] = TRUE;
    }
    if ((enNewIfs & E_MI_AO_IF_ECHO_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_ECHO_A))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_ECHO_A);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4502, "MI AO device %d failed to attach ECHO_A.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[4] = TRUE;
    }
    if ((enNewIfs & E_MI_AO_IF_HDMI_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_HDMI_A))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_HDMI_A);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4517, "MI AO device %d failed to attach HDMI_A.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[5] = TRUE;
    }
    return MI_SUCCESS;
}

static inline void _MI_AO_IMPL_DetachNewIfsWhenAttachFailed(MI_U16 u16DevId, MI_BOOL *bAttachIfsArray)
{
    if (bAttachIfsArray[0])
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_DAC_AB);
    }
    if (bAttachIfsArray[1])
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_DAC_CD);
    }
    if (bAttachIfsArray[2])
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_I2S_A);
    }
    if (bAttachIfsArray[3])
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_I2S_B);
    }
    if (bAttachIfsArray[4])
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_ECHO_A);
    }
    if (bAttachIfsArray[5])
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_HDMI_A);
    }
}

MI_S32 MI_AO_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum)
{
    MI_S32 s32Ret = MI_SUCCESS;

    AO_CHECK_POINTER(4581, pu8ChipDevNum);
    *pu8ChipDevNum = MI_AO_MAX_DEV_NUM;
    return s32Ret;
}

void MI_AO_IMPL_InitGlobalData(void)
{
    MI_U32 u32DevIdx;

    if (gp_pImplStatus != NULL)
    {
        return;
    }
    gp_pImplStatus = CamOsMemAlloc(sizeof(_MI_AO_DevImplStatus_t) * MI_AO_IMPL_DEV_NUM);
    BUG_ON(gp_pImplStatus == NULL);
    memset(gp_pImplStatus, 0, sizeof(_MI_AO_DevImplStatus_t) * MI_AO_IMPL_DEV_NUM);
    for (u32DevIdx = 0; u32DevIdx < MI_AO_IMPL_DEV_NUM; u32DevIdx++)
    {
        gp_pImplStatus[u32DevIdx].eDevStatus = E_MI_AO_STATUS_UNINIT;
        CamOsRwsemInit(&gp_pImplStatus[u32DevIdx].stDevStatusLock);
        CamOsRwsemInit(&gp_pImplStatus[u32DevIdx].stDevWriteLock);
        CamOsRwsemInit(&gp_pImplStatus[u32DevIdx].stDevMiscLock);
    }
}

void MI_AO_IMPL_DeInitGlobalData(void)
{
    MI_U32 u32DevIdx;

    if (gp_pImplStatus == NULL)
    {
        return;
    }
    for (u32DevIdx = 0; u32DevIdx < MI_AO_IMPL_DEV_NUM; u32DevIdx++)
    {
        CamOsRwsemDeinit(&gp_pImplStatus[u32DevIdx].stDevStatusLock);
        CamOsRwsemDeinit(&gp_pImplStatus[u32DevIdx].stDevWriteLock);
        CamOsRwsemDeinit(&gp_pImplStatus[u32DevIdx].stDevMiscLock);
    }
    CamOsMemRelease(gp_pImplStatus);
    gp_pImplStatus = NULL;
}

MI_S32 MI_AO_IMPL_GetDevAttr(MI_U16 u16DevId, MI_AO_Attr_t *pstAttr)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(4638, u16DevId);
    AO_CHECK_POINTER(4639, pstAttr);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        AO_ERR(4648, "The status of MI AO device %d is not openned.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }
    memcpy(pstAttr, &pDevImplStatus->stDevAttr, sizeof(MI_AO_Attr_t));

EXIT:
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Open(MI_U16 u16DevId, MI_AO_Attr_t *pstAttr)
{
    MI_S32                  s32Ret           = MI_SUCCESS;
    MI_U32                  u32DmaBufferSize = 0;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(4674, u16DevId);
    AO_CHECK_POINTER(4675, pstAttr);
    AO_CHECK_FORMAT(4676, pstAttr->enFormat);
    AO_CHECK_SOUND_MODE(4677, pstAttr->enSoundMode);
    AO_CHECK_SAMPLE_RATE(4678, pstAttr->enSampleRate);
    AO_CHECK_CHN_MODE(4679, pstAttr->enChannelMode);
    AO_CHECK_CHN_MODE_MATCH(4680, pstAttr->enChannelMode, pstAttr->enSoundMode);

    _MI_AO_IMPL_SetDefalutMixerSampleRate(&pstAttr->enMixerSampleRate);

    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_UNINIT)
    {
        if (memcmp(pstAttr, &pDevImplStatus->stDevAttr, sizeof(MI_AO_Attr_t)) != 0)
        {
            AO_ERR(4709, "The status of MI AO device %d is not uninit.\n", u16DevId);
            s32Ret = MI_AO_ERR_NOT_PERM;
            goto EXIT;
        }
        s32Ret = MI_SUCCESS;
        goto OPENED;
    }

    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        s32Ret = _MI_AO_IMPL_CalculateMmaBufSize(pstAttr, &u32DmaBufferSize);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
        pDevImplStatus->u32MmaBufSize = u32DmaBufferSize;
    }
    memcpy(&pDevImplStatus->stDevAttr, pstAttr, sizeof(MI_AO_Attr_t));

    s32Ret = _MI_AO_IMPL_RegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(4731, "MI AO device %d failed to register dev.\n", u16DevId);
        goto EXIT;
    }

    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        s32Ret = _MI_AO_IMPL_AllocTmpBuffer(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4744, "MI AO device %d failed to alloc tmp buffer.\n", u16DevId);
            goto ALLOC_TMP_FAILED;
        }
        s32Ret = _MI_AO_IMPL_AllocDmaBuffer(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4755, "MI AO device %d failed to alloc dma buffer.\n", u16DevId);
            goto ALLOC_DMA_FAILED;
        }
    }

    s32Ret = _MI_AO_IMPL_OpenDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(4767, "MI AO device %d failed to open dma.\n", u16DevId);
        goto OPEN_DMA_FAILED;
    }

    pDevImplStatus->eDevStatus                = E_MI_AO_STATUS_OPENED;
    pDevImplStatus->bDumpEnable               = FALSE;
    pDevImplStatus->u64WriteSizeBeforeStartDma = 0;
    pDevImplStatus->u64WriteTotalFrmCnt       = 0;
    pDevImplStatus->bStartDma                 = FALSE;

OPENED:
    pDevImplStatus->u8RefCnt++;
    goto EXIT;

OPEN_DMA_FAILED:
    _MI_AO_IMPL_FreeDmaBuffer(u16DevId);
ALLOC_DMA_FAILED:
    _MI_AO_IMPL_FreeTmpBuffer(u16DevId);
ALLOC_TMP_FAILED:
    _MI_AO_IMPL_UnRegisterDevice(u16DevId);

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Close(MI_U16 u16DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(4809, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        goto EXIT;
    }
    pDevImplStatus->u8RefCnt--;
    if (pDevImplStatus->u8RefCnt != 0)
    {
        goto EXIT;
    }

    if (pDevImplStatus->bStartDma == TRUE)
    {
        s32Ret = _MI_AO_IMPL_StopDma(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4837, "MI AO device %d failed to stop dma.\n", u16DevId);
        }
        else
        {
            pDevImplStatus->bStartDma = FALSE;
        }
    }

    if (pDevImplStatus->enAoIf != E_MI_AO_IF_NONE)
    {
        _MI_AO_IMPL_DetachAllIf(u16DevId, pDevImplStatus->enAoIf);
    }

    s32Ret = _MI_AO_IMPL_CloseDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(4853, "MI AO device %d failed to close dma.\n", u16DevId);
    }

    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        s32Ret = _MI_AO_IMPL_FreeDmaBuffer(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4866, "MI AO device %d failed to free dma buffer.\n", u16DevId);
        }
        s32Ret = _MI_AO_IMPL_FreeTmpBuffer(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(4877, "MI AO device %d failed to free tmp buffer.\n", u16DevId);
        }
    }

    s32Ret = _MI_AO_IMPL_UnRegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(4889, "MI AO device %d failed to unregister device.\n", u16DevId);
    }

    CamOsRwsemDownWrite(&pDevImplStatus->stDevWriteLock);
    if (pDevImplStatus->bDumpEnable)
    {
        _MI_AO_IMPL_CloseDumpPcmFile(pDevImplStatus);
        pDevImplStatus->bDumpEnable = FALSE;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stDevWriteLock);
    memset(pDevImplStatus, 0, offsetof(_MI_AO_DevImplStatus_t, stDevStatusLock));

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 _MI_AO_IMPL_SetChannelMode(MI_U16 u16DevId, MI_AO_ChannelMode_e enChannelMode)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Dma_e           enMhalAoDma;
    MHAL_AO_ChMode_e        enChMode;

    AO_CHECK_DEV(4922, u16DevId);
    AO_CHECK_CHN_MODE(4923, enChannelMode);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    AO_CHECK_CHN_MODE_MATCH(4924, enChannelMode, pDevImplStatus->stDevAttr.enSoundMode);

    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        AO_ERR(4928, "The status of MI AO device %d is not opened.\n", u16DevId);
        return MI_AO_ERR_NOT_PERM;
    }
    if (AO_IS_PASSTHROUGH_DEV(u16DevId) && pDevImplStatus->enAoIfIsMixing != E_MI_AO_IF_NONE)
    {
        AO_ERR(4937,
               "DMA+Passthrough mixing, Passthrough Dev%d does not support the dynamic channel mode setting.\n",
               u16DevId);
        return MI_AO_ERR_NOT_SUPPORT;
    }

    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    enChMode    = _MI_AO_IMPL_GetMhalChannelModeFromMiChannelMode(enChannelMode);
    s32Ret      = MHAL_AUDIO_AO_SetChannelMode(enMhalAoDma, enChMode);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(4948, "MI AO device %d failed to call MHAL_AUDIO_AO_SetChannelMode, Channel Mode[%d].\n", u16DevId,
               enChannelMode);
        return s32Ret;
    }
    pDevImplStatus->stDevAttr.enChannelMode = enChannelMode;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_SetChannelMode(MI_U16 u16DevId, MI_AO_ChannelMode_e enChannelMode)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(4974, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    AO_ERR(4984, "This chip does not support this API.\n");
    s32Ret = MI_AO_ERR_NOT_SUPPORT;
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_AttachIf(MI_U16 u16DevId, MI_AO_If_e enAoIfs, MI_U32 u32AudioDelay)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_BOOL                 bAttachedIfs[MI_AO_MAX_IF_NUM] = {FALSE};

    AO_CHECK_DEV(5026, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        AO_ERR(5036, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }

    if ((enAoIfs & E_MI_AO_IF_I2S_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_A))
    {
        s32Ret = _MI_AO_IMPL_CheckI2sAttrBeforeAttachIf(pDevImplStatus, 0);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
    }
    if ((enAoIfs & E_MI_AO_IF_I2S_B) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_B))
    {
        s32Ret = _MI_AO_IMPL_CheckI2sAttrBeforeAttachIf(pDevImplStatus, 1);
        if (s32Ret != MI_SUCCESS)
        {
            goto EXIT;
        }
    }

    s32Ret = _MI_AO_IMPL_CheckNewIfsCanAttachToDevice(pDevImplStatus, enAoIfs);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    s32Ret = _MI_AO_IMPL_AttachNewIfs(pDevImplStatus, enAoIfs, bAttachedIfs);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_AO_IMPL_DetachNewIfsWhenAttachFailed(u16DevId, bAttachedIfs);
        s32Ret = MI_AO_ERR_BUSY;
    }

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_DetachIf(MI_U16 u16DevId, MI_AO_If_e enAoIfs)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(5239, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        AO_ERR(5247, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }

    if (enAoIfs & E_MI_AO_IF_DAC_AB)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_DAC_AB);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(5257, "MI AO device %d failed to detach DAC_AB.\n", u16DevId);
        }
    }

    if (enAoIfs & E_MI_AO_IF_DAC_CD)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_DAC_CD);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(5270, "MI AO device %d failed to detach DAC_CD.\n", u16DevId);
        }
    }

    if (enAoIfs & E_MI_AO_IF_I2S_A)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_I2S_A);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(5283, "MI AO device %d failed to detach I2S_A.\n", u16DevId);
        }
    }

    if (enAoIfs & E_MI_AO_IF_I2S_B)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_I2S_B);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(5296, "MI AO device %d failed to detach I2S_B.\n", u16DevId);
        }
    }

    if (enAoIfs & E_MI_AO_IF_ECHO_A)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_ECHO_A);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(5309, "MI AO device %d failed to detach ECHO_A.\n", u16DevId);
        }
    }

    if (enAoIfs & E_MI_AO_IF_HDMI_A)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_HDMI_A);
        if (s32Ret != MI_SUCCESS)
        {
            AO_ERR(5322, "MI AO device %d failed to detach HDMI_A.\n", u16DevId);
        }
    }

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_QueryDmaBufferStatus(MI_U16 u16DevId, MI_U32 *pu32DmaBufferSize, MI_U32 *pu32CurrentLen)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Dma_e           enMhalAoDma;
    MI_U32                  u32CurrentLen;

    AO_CHECK_DEV(5353, u16DevId);
    AO_CHECK_POINTER(5354, pu32DmaBufferSize);
    AO_CHECK_POINTER(5355, pu32CurrentLen);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        AO_ERR(5369, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }

    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    s32Ret      = MHAL_AUDIO_AO_GetCurrDataLen(enMhalAoDma, &u32CurrentLen);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(5379, "Dev%d MHAL_AUDIO_AO_GetCurrDataLen failed.\n", enMhalAoDma);
        AO_ERR(5380, "MI AO device %d failed to call MHAL_AUDIO_AO_GetCurrDataLen.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto EXIT;
    }
    *pu32DmaBufferSize = pDevImplStatus->u32DmaBufSize;
    *pu32CurrentLen    = u32CurrentLen;

EXIT:
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetDevBuf(MI_U16 u16DevId, MI_PHY *pu64DevBufPhyAddr, MI_U32 *pu32BufferSize)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(5411, u16DevId);
    AO_CHECK_POINTER(5412, pu64DevBufPhyAddr);
    AO_CHECK_POINTER(5413, pu32BufferSize);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    *pu64DevBufPhyAddr = pDevImplStatus->u64TmpBufPhyAddr;
    *pu32BufferSize    = pDevImplStatus->u32TmpBufSize;
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_Write(MI_U16 u16DevId, MI_U32 u32Size)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_U8                   u8FormatBytes;
    MI_U8                   u8ChnCntOfSoundMode;
    MHAL_AO_Dma_e           enMhalAoDma;
    MI_BOOL                 bXrun;
    MI_S32                  s32WriteSize;
    MI_U32                  u32FailCnt = 0;

    AO_CHECK_DEV(5448, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    if (u32Size == 0)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stDevWriteLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        AO_ERR(5467, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }

    u8FormatBytes       = _MI_AO_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    u8ChnCntOfSoundMode = _MI_AO_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    if (u32Size % (u8FormatBytes * u8ChnCntOfSoundMode) != 0)
    {
        AO_ERR(5476,
               "MI AO device %d, amount of data without sample alignment, data size[%d], sample alignment[%d].\n",
               u16DevId, u32Size, u8FormatBytes * u8ChnCntOfSoundMode);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto EXIT;
    }

    if (u32Size > pDevImplStatus->u32TmpBufSize)
    {
        AO_ERR(5476, "MI AO device %d, data size[%d] is larger than the buffer[%d].\n", u16DevId, u32Size,
               pDevImplStatus->u32TmpBufSize);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto EXIT;
    }

    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    bXrun       = MHAL_AUDIO_AO_IsXrun(enMhalAoDma);
    if (bXrun)
    {
        AO_WARN(5487, "MI AO device %d is XRUN!\n", u16DevId);
        pDevImplStatus->bStartDma                  = FALSE;
        pDevImplStatus->u64WriteSizeBeforeStartDma = 0;
    }

    while (1)
    {
        s32WriteSize = MHAL_AUDIO_AO_Write_Data(enMhalAoDma, pDevImplStatus->pTmpBufVirAddr, u32Size);
        if (s32WriteSize > 0)
        {
            if (pDevImplStatus->stDevAttr.u32PeriodSize != 0 && !pDevImplStatus->bStartDma)
            {
                pDevImplStatus->u64WriteSizeBeforeStartDma += s32WriteSize;
                if (pDevImplStatus->u64WriteSizeBeforeStartDma
                    >= u8FormatBytes * u8ChnCntOfSoundMode * pDevImplStatus->stDevAttr.u32PeriodSize)
                {
                    while (_MI_AO_IMPL_StartDma(u16DevId) != MI_SUCCESS)
                    {
                        if (++u32FailCnt >= MI_AO_MAX_HW_RETRY)
                        {
                            s32Ret = MI_AO_ERR_BUSY;
                            goto EXIT;
                        }
                    }
                    pDevImplStatus->bStartDma = TRUE;
                    printk("[%s:%d] start DMA%d success.\n", "", 5513, u16DevId);
                }
            }
            if (pDevImplStatus->bDumpEnable)
            {
                _MI_AO_IMPL_DumpPcmData(pDevImplStatus, pDevImplStatus->pTmpBufVirAddr, u32Size);
            }
            pDevImplStatus->u64WriteTotalFrmCnt++;
            break;
        }
        if (++u32FailCnt >= MI_AO_MAX_HW_RETRY)
        {
            AO_ERR(5536, "MI AO device %d failed to write data, error[%d].\n", u16DevId, s32WriteSize);
            s32Ret = MI_AO_ERR_BUSY;
            goto EXIT;
        }
        bXrun = MHAL_AUDIO_AO_IsXrun(enMhalAoDma);
        if (bXrun)
        {
            AO_WARN(5536, "MI AO device %d is XRUN!\n", u16DevId);
            pDevImplStatus->bStartDma                  = FALSE;
            pDevImplStatus->u64WriteSizeBeforeStartDma = 0;
        }
    }

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevWriteLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Start(MI_U16 u16DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(5564, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        AO_ERR(5577, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }
    if (pDevImplStatus->bStartDma == FALSE)
    {
        s32Ret = _MI_AO_IMPL_StartDma(u16DevId);
        if (s32Ret == MI_SUCCESS)
        {
            pDevImplStatus->bStartDma = TRUE;
            printk("[%s:%d] start DMA%d success.\n", "", 5588, u16DevId);
        }
    }

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Stop(MI_U16 u16DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(5609, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        AO_ERR(5622, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }
    if (pDevImplStatus->bStartDma == TRUE)
    {
        s32Ret = _MI_AO_IMPL_StopDma(u16DevId);
        if (s32Ret == MI_SUCCESS)
        {
            pDevImplStatus->bStartDma = FALSE;
        }
    }

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Pause(MI_U16 u16DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(5655, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        AO_ERR(5669, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }
    if (pDevImplStatus->bStartDma == TRUE && pDevImplStatus->bPauseDma == FALSE)
    {
        s32Ret = _MI_AO_IMPL_PauseDma(u16DevId);
        if (s32Ret == MI_SUCCESS)
        {
            pDevImplStatus->bPauseDma = TRUE;
        }
    }

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Resume(MI_U16 u16DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(5694, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        AO_ERR(5708, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }
    if (pDevImplStatus->bStartDma == TRUE && pDevImplStatus->bPauseDma == TRUE)
    {
        s32Ret = _MI_AO_IMPL_ResumeDma(u16DevId);
        if (s32Ret == MI_SUCCESS)
        {
            pDevImplStatus->bPauseDma = FALSE;
        }
    }

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetVolume(MI_U16 u16DevId, MI_S8 s8LeftVolume, MI_S8 s8RightVolume, MI_AO_GainFading_e enFading)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Dma_e           enMhalAoDma;

    AO_CHECK_DEV(5746, u16DevId);
    AO_CHECK_DPGA_GAIN(5747, s8LeftVolume);
    AO_CHECK_DPGA_GAIN(5748, s8RightVolume);
    AO_CHECK_FADING(5749, enFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        AO_ERR(5760, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }

    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    s32Ret = MHAL_AUDIO_AO_Dpga_Gain(enMhalAoDma, 0, s8LeftVolume, _MI_AO_IMPL_GetMhalFadingFromMiFading(enFading));
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(5772, "Dev%d MHAL_AUDIO_AO_Dpga_Gain failed.\n", enMhalAoDma);
        AO_ERR(5773, "MI AO device %d failed to call MHAL_AUDIO_AO_Dpga_Gain.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto EXIT;
    }
    pDevImplStatus->astDpgaInfo[0].s8DpgaGain = s8LeftVolume;
    pDevImplStatus->astDpgaInfo[0].bDpgaMute  = FALSE;
    pDevImplStatus->astDpgaInfo[0].enFading   = enFading;

    s32Ret = MHAL_AUDIO_AO_Dpga_Gain(enMhalAoDma, 1, s8RightVolume, _MI_AO_IMPL_GetMhalFadingFromMiFading(enFading));
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(5788, "Dev%d MHAL_AUDIO_AO_Dpga_Gain failed.\n", enMhalAoDma);
        AO_ERR(5789, "MI AO device %d failed to call MHAL_AUDIO_AO_Dpga_Gain.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto EXIT;
    }
    pDevImplStatus->astDpgaInfo[1].s8DpgaGain = s8RightVolume;
    pDevImplStatus->astDpgaInfo[1].bDpgaMute  = FALSE;
    pDevImplStatus->astDpgaInfo[1].enFading   = enFading;

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevMiscLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetVolume(MI_U16 u16DevId, MI_S8 *ps8LeftVolume, MI_S8 *ps8RightVolume, MI_AO_GainFading_e *penFading)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(5824, u16DevId);
    AO_CHECK_POINTER(5825, ps8LeftVolume);
    AO_CHECK_POINTER(5826, ps8RightVolume);
    AO_CHECK_POINTER(5827, penFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownRead(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        AO_ERR(5837, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }
    *ps8LeftVolume = pDevImplStatus->astDpgaInfo[0].s8DpgaGain;
    *ps8RightVolume = pDevImplStatus->astDpgaInfo[1].s8DpgaGain;
    *penFading = pDevImplStatus->astDpgaInfo[0].enFading;

EXIT:
    CamOsRwsemUpRead(&pDevImplStatus->stDevMiscLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetMute(MI_U16 u16DevId, MI_BOOL bLeftMute, MI_BOOL bRightMute, MI_AO_GainFading_e enFading)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Dma_e           enMhalAoDma;

    AO_CHECK_DEV(5871, u16DevId);
    AO_CHECK_FADING(5872, enFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        AO_ERR(5883, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }

    enMhalAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    s32Ret = MHAL_AUDIO_AO_Dpga_Mute(enMhalAoDma, 0, bLeftMute, _MI_AO_IMPL_GetMhalFadingFromMiFading(enFading));
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(5895, "Dev%d MHAL_AUDIO_AO_Dpga_Mute failed.\n", enMhalAoDma);
        AO_ERR(5896, "MI AO device %d failed to call MHAL_AUDIO_AO_Dpga_Mute.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto EXIT;
    }
    pDevImplStatus->astDpgaInfo[0].bDpgaMute = bLeftMute;
    pDevImplStatus->astDpgaInfo[0].enFading  = enFading;

    s32Ret = MHAL_AUDIO_AO_Dpga_Mute(enMhalAoDma, 1, bRightMute, _MI_AO_IMPL_GetMhalFadingFromMiFading(enFading));
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(5910, "Dev%d MHAL_AUDIO_AO_Dpga_Mute failed.\n", enMhalAoDma);
        AO_ERR(5911, "MI AO device %d failed to call MHAL_AUDIO_AO_Dpga_Mute.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto EXIT;
    }
    pDevImplStatus->astDpgaInfo[1].bDpgaMute = bRightMute;
    pDevImplStatus->astDpgaInfo[1].enFading  = enFading;

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevMiscLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetMute(MI_U16 u16DevId, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute, MI_AO_GainFading_e *penFading)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(5945, u16DevId);
    AO_CHECK_POINTER(5946, pbLeftMute);
    AO_CHECK_POINTER(5947, pbRightMute);
    AO_CHECK_POINTER(5948, penFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];

    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownRead(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        AO_ERR(5957, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto EXIT;
    }
    *pbLeftMute = pDevImplStatus->astDpgaInfo[0].bDpgaMute;
    *pbRightMute = pDevImplStatus->astDpgaInfo[1].bDpgaMute;
    *penFading = pDevImplStatus->astDpgaInfo[0].enFading;

EXIT:
    CamOsRwsemUpRead(&pDevImplStatus->stDevMiscLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetIfMute(MI_AO_If_e enAoIf, MI_BOOL bLeftMute, MI_BOOL bRightMute)
{
    MI_S32       s32Ret;
    MHAL_AO_IF_e enMhalLeftIf;
    MHAL_AO_IF_e enMhalRightIf;
    MI_S8        s8AoIfIndex;

    AO_CHECK_IF(6069, enAoIf);
    s32Ret = _MI_AO_IMPL_GetMhalIfsFromMiIf(enAoIf, &enMhalLeftIf, &enMhalRightIf);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    s8AoIfIndex = _MI_AO_IMPL_GetIfIndex(enAoIf);

    s32Ret = MHAL_AUDIO_AO_If_Mute(enMhalLeftIf, bLeftMute);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(6080, "If[%d] MHAL_AUDIO_AO_If_Mute failed.\n", enMhalLeftIf);
        AO_ERR(6081, "MI AO device failed to call MHAL_AUDIO_AO_If_Mute.\n");
        return MI_AO_ERR_BUSY;
    }
    g_aIfInfo[s8AoIfIndex].stMute.bLeftMute = bLeftMute;

    s32Ret = MHAL_AUDIO_AO_If_Mute(enMhalRightIf, bRightMute);
    if (s32Ret != MI_SUCCESS)
    {
        AO_ERR(6094, "If[%d] MHAL_AUDIO_AO_If_Mute failed.\n", enMhalLeftIf);
        AO_ERR(6095, "MI AO device failed to call MHAL_AUDIO_AO_If_Mute.\n");
        return MI_AO_ERR_BUSY;
    }
    g_aIfInfo[s8AoIfIndex].stMute.bRightMute = bRightMute;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_GetIfMute(MI_AO_If_e enAoIf, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute)
{
    AO_CHECK_IF(6114, enAoIf);
    AO_CHECK_POINTER(6115, pbLeftMute);
    AO_CHECK_POINTER(6116, pbRightMute);
    *pbLeftMute  = g_aIfInfo[_MI_AO_IMPL_GetIfIndex(enAoIf)].stMute.bLeftMute;
    *pbRightMute = g_aIfInfo[_MI_AO_IMPL_GetIfIndex(enAoIf)].stMute.bRightMute;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_SetI2sConfig(MI_AO_If_e enAoIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32              s32Ret;
    MI_S32              s32I2sTxSetId;
    MHAL_AUDIO_I2sCfg_t stI2sConfig;
    char                ifStr[32];
    MHAL_AO_IF_e        enMhalIfL;
    MHAL_AO_IF_e        enMhalIfR;

    AO_CHECK_IF(6139, enAoIf);
    AO_CHECK_I2S_TX_SET(6140, enAoIf, s32I2sTxSetId);
    AO_CHECK_POINTER(6141, pstConfig);
    if (pstConfig->enSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && pstConfig->enSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000
        && pstConfig->enSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000
        && pstConfig->enSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        AO_ERR(6142, "MI AO I2S TX only supports 8/16/32/48K sample rate.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    AO_CHECK_COND(6143, pstConfig->enMode <= E_MI_AUDIO_I2S_MODE_TDM_SLAVE, AO_I2S_MODE_ERR, pstConfig->enMode);
    if (pstConfig->enMode == E_MI_AUDIO_I2S_MODE_TDM_MASTER || pstConfig->enMode == E_MI_AUDIO_I2S_MODE_TDM_SLAVE)
    {
        AO_ERR(6166, "MI AO I2S TX can not supports tdm mode.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    AO_CHECK_COND(6171, pstConfig->enBitWidth <= E_MI_AUDIO_BIT_WIDTH_32, AO_I2S_BIT_ERR, pstConfig->enBitWidth);

    if (g_au8I2sTxRefCnt[s32I2sTxSetId] != 0)
    {
        if (memcmp(pstConfig, &g_aI2sTxConfig[s32I2sTxSetId], sizeof(MI_AUDIO_I2sConfig_t)) == 0)
        {
            return MI_SUCCESS;
        }
        AO_ERR(6179, "MI_AO I2S TX %c in use.\n", s32I2sTxSetId + 'A');
        return MI_AO_ERR_BUSY;
    }

    _MI_AO_IMPL_GetMhalIfsFromMiIf(enAoIf, &enMhalIfL, &enMhalIfR);
    memset(&stI2sConfig, 0, sizeof(stI2sConfig));
    stI2sConfig.enMode      = _MI_AO_IMPL_MiI2sModeToMhalI2sMode(pstConfig->enMode);
    stI2sConfig.enWidth     = _MI_AO_IMPL_MiI2sBitWidthToMhalI2sBitWidth(pstConfig->enBitWidth);
    stI2sConfig.enFmt       = _MI_AO_IMPL_MiI2sFormatToMhalI2sFormat(pstConfig->enFormat);
    stI2sConfig.enRate      = _MI_AO_IMPL_MiSampleRateToMhalSampleRate(pstConfig->enSampleRate);
    stI2sConfig.enMck       = _MI_AO_IMPL_MiI2sMclkToMhalI2sMclk(pstConfig->enMclk);
    stI2sConfig.en4WireMode = pstConfig->bSyncClock ? E_MHAL_AUDIO_4WIRE_ON : E_MHAL_AUDIO_4WIRE_OFF;
    if (pstConfig->enMode != E_MI_AUDIO_I2S_MODE_TDM_MASTER && pstConfig->enMode != E_MI_AUDIO_I2S_MODE_TDM_SLAVE)
    {
        pstConfig->u32TdmSlots = 2;
    }
    stI2sConfig.u16Channels = pstConfig->u32TdmSlots;

    s32Ret = MHAL_AUDIO_AO_If_Setting(enMhalIfL, &stI2sConfig);
    if (s32Ret != MI_SUCCESS)
    {
        memset(ifStr, 0, sizeof(ifStr));
        _MI_AO_IMPL_IfToStr(enAoIf, ifStr, sizeof(ifStr));
        AO_ERR(6219, "MI AO failed to set config to %s.\n", ifStr);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    memcpy(&g_aI2sTxConfig[s32I2sTxSetId], pstConfig, sizeof(MI_AUDIO_I2sConfig_t));
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_GetI2sConfig(MI_AO_If_e enAoIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_S32 s32I2sTxSetId;

    AO_CHECK_IF(6235, enAoIf);
    AO_CHECK_I2S_TX_SET(6236, enAoIf, s32I2sTxSetId);
    AO_CHECK_POINTER(6237, pstConfig);
    memcpy(pstConfig, &g_aI2sTxConfig[s32I2sTxSetId], sizeof(MI_AUDIO_I2sConfig_t));
    return s32Ret;
}
