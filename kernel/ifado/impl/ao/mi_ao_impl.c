#include "../../interface/include/common/cjson.h"
#include "../../interface/include/common/mi_common_cjson.h"
#include "../../interface/include/common/mi_common_modparam.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../aio/hal_common/mhal_audio.h"
#include "../aio/hal_common/mhal_audio_common.h"
#include "../aio/hal_common/mhal_audio_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "MsTypes.h"
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_aio_datatype.h"
#include "mi_ao_common.h"
#include "mi_ao_datatype.h"
#include "mi_ao_impl.h"
#include "mi_ao_impl_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

#define AO_MAX_RETRY 3
#define MI_PRINT_MATCH IS_PRINT_MATCH_ao

#define AO_MAX_DEV_NUM     1
#define AO_DEV_STATUS_NUM  (MI_AUDIO_PASSTHROUGH_DEV_2 + 1)
#define AO_MAX_IF_NUM      6
#define AO_MAX_I2S_TX_NUM  1
#define AO_I2S_SET_NUM     2
#define AO_FILE_PATH_LEN   128
#define AO_FILE_OPEN_FLAGS (CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_TRUNC)
#define AO_MIN_DPGA_GAIN   (-60)
#define AO_MAX_DPGA_GAIN   30
#define AO_PERIOD_CNT      4
#define AO_MAX_BUF_SIZE    (256 * 1024)
#define AO_DMA_ALIGN       32

#define AO_IS_PASSTHROUGH_DEV(dev) ((dev) >= MI_AUDIO_PASSTHROUGH_DEV_1 && (dev) <= MI_AUDIO_PASSTHROUGH_DEV_2)
#define AO_IS_VALID_IF(aoIf)                                                                             \
    ((aoIf) == E_MI_AO_IF_DAC_AB || (aoIf) == E_MI_AO_IF_DAC_CD || (aoIf) == E_MI_AO_IF_I2S_A            \
     || (aoIf) == E_MI_AO_IF_I2S_B || (aoIf) == E_MI_AO_IF_ECHO_A || (aoIf) == E_MI_AO_IF_HDMI_A)

#define AO_CHECK_DEV(line, dev)                                                                                            \
    do                                                                                                                     \
    {                                                                                                                      \
        if ((dev) >= AO_MAX_DEV_NUM && !AO_IS_PASSTHROUGH_DEV(dev))                                                        \
        {                                                                                                                  \
            DBG_ERR(line, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", MI_SYS_Proc_FuncName(), line, dev, \
                    AO_MAX_DEV_NUM - 1);                                                                                   \
            return MI_AO_ERR_INVALID_DEVID;                                                                                \
        }                                                                                                                  \
    } while (0)

#define AO_CHECK_PTR(line, ptr)                                  \
    do                                                           \
    {                                                            \
        if ((ptr) == NULL)                                       \
        {                                                        \
            DBG_ERR(line, "Invalid parameter! NULL pointer.\n"); \
            return MI_AO_ERR_NULL_PTR;                           \
        }                                                        \
    } while (0)

#define AO_CHECK_IF(line, aoIf)                                                                    \
    do                                                                                             \
    {                                                                                              \
        if (!AO_IS_VALID_IF(aoIf))                                                                 \
        {                                                                                          \
            DBG_ERR(line, "[%s:%d] invalid interface[%d].\n", MI_SYS_Proc_FuncName(), line, aoIf); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                        \
        }                                                                                          \
    } while (0)

#define AO_CHECK_I2S_IF(line, aoIf)                                                                    \
    do                                                                                                 \
    {                                                                                                  \
        MI_S32 _s32I2sSet;                                                                             \
        if (((aoIf) != E_MI_AO_IF_I2S_A && (aoIf) != E_MI_AO_IF_I2S_B)                                 \
            || (_s32I2sSet = MI_AO_IMPL_I2sIfToI2sSet(aoIf)) == -1 || _s32I2sSet >= AO_MAX_I2S_TX_NUM) \
        {                                                                                              \
            DBG_ERR(line, "[%s:%d] invalid i2s interface[%d].\n", MI_SYS_Proc_FuncName(), line, aoIf); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                            \
        }                                                                                              \
    } while (0)

#define AO_CHECK_FORMAT(line, val)                                                             \
    do                                                                                         \
    {                                                                                          \
        if ((val) != E_MI_AUDIO_FORMAT_PCM_S16_LE)                                             \
        {                                                                                      \
            DBG_ERR(line, "[%s:%d] invalid format[%d].\n", MI_SYS_Proc_FuncName(), line, val); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                    \
        }                                                                                      \
    } while (0)

#define AO_CHECK_SOUND_MODE(line, val)                                                             \
    do                                                                                             \
    {                                                                                              \
        if ((val) != E_MI_AUDIO_SOUND_MODE_MONO && (val) != E_MI_AUDIO_SOUND_MODE_STEREO)          \
        {                                                                                          \
            DBG_ERR(line, "[%s:%d] invalid sound mode[%d].\n", MI_SYS_Proc_FuncName(), line, val); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                        \
        }                                                                                          \
    } while (0)

#define AO_CHECK_SAMPLE_RATE(line, val)                                                       \
    do                                                                                        \
    {                                                                                         \
        if ((val) != E_MI_AUDIO_SAMPLE_RATE_8000 && (val) != E_MI_AUDIO_SAMPLE_RATE_11025     \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_12000 && (val) != E_MI_AUDIO_SAMPLE_RATE_16000 \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_22050 && (val) != E_MI_AUDIO_SAMPLE_RATE_24000 \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_32000 && (val) != E_MI_AUDIO_SAMPLE_RATE_44100 \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_48000 && (val) != E_MI_AUDIO_SAMPLE_RATE_96000 \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_192000)                                        \
        {                                                                                     \
            DBG_ERR(line, "Sample Rate is illegal = %u.\n", val);                             \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                   \
        }                                                                                     \
    } while (0)

#define AO_CHECK_CHANNEL_MODE(line, val)                                                             \
    do                                                                                               \
    {                                                                                                \
        if ((val) > E_MI_AO_CHANNEL_MODE_ONLY_RIGHT)                                                 \
        {                                                                                            \
            DBG_ERR(line, "[%s:%d] invalid channel mode[%d].\n", MI_SYS_Proc_FuncName(), line, val); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                          \
        }                                                                                            \
    } while (0)

#define AO_CHECK_CHANNEL_SOUND_MODE(line, chnMode, soundMode)                                                      \
    do                                                                                                             \
    {                                                                                                              \
        if (((soundMode) == E_MI_AUDIO_SOUND_MODE_MONO                                                             \
             && ((chnMode) == E_MI_AO_CHANNEL_MODE_STEREO || (chnMode) == E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT         \
                 || (chnMode) == E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT || (chnMode) == E_MI_AO_CHANNEL_MODE_EXCHANGE)) \
            || ((soundMode) == E_MI_AUDIO_SOUND_MODE_STEREO                                                        \
                && ((chnMode) == E_MI_AO_CHANNEL_MODE_DOUBLE_MONO || (chnMode) == E_MI_AO_CHANNEL_MODE_ONLY_LEFT   \
                    || (chnMode) == E_MI_AO_CHANNEL_MODE_ONLY_RIGHT)))                                             \
        {                                                                                                          \
            DBG_ERR(line, "Channel mode[%d] and sound mode[%d] does not match.\n", chnMode, soundMode);            \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                                        \
        }                                                                                                          \
    } while (0)

#define AO_CHECK_I2S_SAMPLE_RATE(line, val)                                                    \
    do                                                                                         \
    {                                                                                          \
        if ((val) != E_MI_AUDIO_SAMPLE_RATE_8000 && (val) != E_MI_AUDIO_SAMPLE_RATE_16000      \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_32000 && (val) != E_MI_AUDIO_SAMPLE_RATE_48000) \
        {                                                                                      \
            DBG_ERR(line, "MI AO I2S TX only supports 8/16/32/48K sample rate.\n");            \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                    \
        }                                                                                      \
    } while (0)

#define AO_CHECK_I2S_MODE(line, val)                                            \
    do                                                                          \
    {                                                                           \
        if ((val) > E_MI_AUDIO_I2S_MODE_TDM_SLAVE)                              \
        {                                                                       \
            DBG_ERR(line,                                                       \
                    "[%s:%d] invalid I2s format enum value[%d], only supports " \
                    "i2s-master/i2s-slave/tdm-master/tdm-slave mode.\n",        \
                    MI_SYS_Proc_FuncName(), line, val);                         \
            return MI_AO_ERR_ILLEGAL_PARAM;                                     \
        }                                                                       \
    } while (0)

#define AO_CHECK_I2S_SLOTS(line, cfg)                                                   \
    do                                                                                  \
    {                                                                                   \
        if ((cfg)->enMode >= E_MI_AUDIO_I2S_MODE_TDM_MASTER && (cfg)->u32TdmSlots != 1) \
        {                                                                               \
            DBG_ERR(line, "MI AO I2S TX tdm mode only supports 1 slots.\n");            \
            return MI_AO_ERR_ILLEGAL_PARAM;                                             \
        }                                                                               \
    } while (0)

#define AO_CHECK_I2S_BITWIDTH(line, val)                                                            \
    do                                                                                              \
    {                                                                                               \
        if ((val) > E_MI_AUDIO_BIT_WIDTH_32)                                                        \
        {                                                                                           \
            DBG_ERR(line, "[%s:%d] invalid I2s bit width enum value[%d], only support 16/32bit.\n", \
                    MI_SYS_Proc_FuncName(), line, val);                                             \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                         \
        }                                                                                           \
    } while (0)

#define AO_CHECK_I2S_MCLK(line, val)                                  \
    do                                                                \
    {                                                                 \
        if ((val) != E_MI_AUDIO_I2S_MCLK_0)                           \
        {                                                             \
            DBG_ERR(line, "invalid I2s mclk enum value[%d].\n", val); \
            return MI_AO_ERR_ILLEGAL_PARAM;                           \
        }                                                             \
    } while (0)

#define AO_CHECK_GAIN(line, val)                                                                  \
    do                                                                                            \
    {                                                                                             \
        if ((val) < AO_MIN_DPGA_GAIN || (val) > AO_MAX_DPGA_GAIN)                                 \
        {                                                                                         \
            DBG_ERR(line, "[%s:%d] invalid dpga gain[%d].\n", MI_SYS_Proc_FuncName(), line, val); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                       \
        }                                                                                         \
    } while (0)

#define AO_CHECK_FADING(line, val)                                                                       \
    do                                                                                                   \
    {                                                                                                    \
        if ((val) > E_MI_AO_GAIN_FADING_64_SAMPLE)                                                       \
        {                                                                                                \
            DBG_ERR(line, "[%s:%d] invalid dpga gain fading[%d].\n", MI_SYS_Proc_FuncName(), line, val); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                              \
        }                                                                                                \
    } while (0)

static MI_AO_If_e  enDev0SupportIfs[]           = {E_MI_AO_IF_ECHO_A, E_MI_AO_IF_I2S_A, E_MI_AO_IF_DAC_AB};
static MI_AO_If_e *pDevSupportIfsArray[]        = {enDev0SupportIfs};
static MI_U8       aU8DevSupportIfCnt[]         = {sizeof(enDev0SupportIfs) / sizeof(enDev0SupportIfs[0])};
static MI_AO_If_e  enPassthroughDev1SupportIfs[] = {E_MI_AO_IF_DAC_AB};
static MI_AO_If_e *pPassthroughDevSupportIfsArray[] = {enPassthroughDev1SupportIfs};
static MI_U8       aU8PassthroughDevSupportIfCnt[]  = {sizeof(enPassthroughDev1SupportIfs) / sizeof(enPassthroughDev1SupportIfs[0])};

static MI_AUDIO_SampleRate_e aI2sSupportSampleRate[] = {
    E_MI_AUDIO_SAMPLE_RATE_8000,
    E_MI_AUDIO_SAMPLE_RATE_16000,
    E_MI_AUDIO_SAMPLE_RATE_32000,
    E_MI_AUDIO_SAMPLE_RATE_48000,
};
static MI_AUDIO_SampleRate_e aHdmiSupportSampleRate[] = {
    E_MI_AUDIO_SAMPLE_RATE_32000,
    E_MI_AUDIO_SAMPLE_RATE_48000,
};
static MI_AUDIO_SampleRate_e aEchoSupportSampleRate[] = {
    E_MI_AUDIO_SAMPLE_RATE_8000,
    E_MI_AUDIO_SAMPLE_RATE_11025,
    E_MI_AUDIO_SAMPLE_RATE_12000,
    E_MI_AUDIO_SAMPLE_RATE_16000,
    E_MI_AUDIO_SAMPLE_RATE_22050,
    E_MI_AUDIO_SAMPLE_RATE_24000,
    E_MI_AUDIO_SAMPLE_RATE_32000,
    E_MI_AUDIO_SAMPLE_RATE_44100,
    E_MI_AUDIO_SAMPLE_RATE_48000,
};
static MI_AUDIO_SampleRate_e aDacSupportSampleRate[] = {
    E_MI_AUDIO_SAMPLE_RATE_8000,
    E_MI_AUDIO_SAMPLE_RATE_11025,
    E_MI_AUDIO_SAMPLE_RATE_12000,
    E_MI_AUDIO_SAMPLE_RATE_16000,
    E_MI_AUDIO_SAMPLE_RATE_22050,
    E_MI_AUDIO_SAMPLE_RATE_24000,
    E_MI_AUDIO_SAMPLE_RATE_32000,
    E_MI_AUDIO_SAMPLE_RATE_44100,
    E_MI_AUDIO_SAMPLE_RATE_48000,
};

static int              DmaBufferSize;
static _MI_AO_ModInfo_t g_stModInfo;

_MI_AO_DevImplStatus_t  *gp_pImplStatus;
_MI_AO_IfInfo_t          g_aIfInfo[AO_MAX_IF_NUM];
_MI_AUDIO_I2sInfo_t      g_aI2sTxConfig[AO_I2S_SET_NUM];
MI_U8                    g_au8I2sTxRefCnt[AO_I2S_SET_NUM];
_MI_AO_ModRefOpsParam_t *gp_stMiAoModRefDbgOpsParam;

extern MI_BOOL IS_PRINT_MATCH_ao(MI_DBG_LEVEL_e eDbgLevel);
CamProcEntry_t *MI_DEVICE_GetSelfDir_ao(void);

static MI_S32 _MI_AO_IMPL_OpenDma(MI_U16 u16DevId);

static MI_U16 _MI_AO_IMPL_GetDevFromDevImplStatus(_MI_AO_DevImplStatus_t *pDevImplStatus)
{
    MI_U16 i;

    for (i = 0; i < AO_DEV_STATUS_NUM; i++)
    {
        if (i >= AO_MAX_DEV_NUM && i < MI_AUDIO_PASSTHROUGH_DEV_1)
        {
            continue;
        }
        if (pDevImplStatus == &gp_pImplStatus[i])
        {
            return i;
        }
    }
    MI_SYS_Proc_BugOn(138);
    return 0;
}

static MI_U32 _MI_AO_IMPL_FormatToBytes(MI_AUDIO_Format_e enFormat)
{
    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
            return 2;
        default:
            MI_SYS_Proc_BugOn(149);
            return 2;
    }
}

static MI_U32 _MI_AO_IMPL_SoundModeToChannelCount(MI_AUDIO_SoundMode_e enSoundMode)
{
    switch (enSoundMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
            return 1;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            return 2;
        default:
            MI_SYS_Proc_BugOn(161);
            return 1;
    }
}

static MHAL_AUDIO_I2sMode_e _MI_AO_IMPL_MiI2sModeToMhalI2sMode(MI_AUDIO_I2sMode_e enMode)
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
            return (MHAL_AUDIO_I2sMode_e)-1;
    }
}

static MHAL_AUDIO_BitWidth_e _MI_AO_IMPL_MiI2sBitWidthToMhalI2sBitWidth(MI_AUDIO_I2sBitWidth_e enBitWidth)
{
    switch (enBitWidth)
    {
        case E_MI_AUDIO_BIT_WIDTH_16:
            return E_MHAL_AUDIO_BITWIDTH_16;
        case E_MI_AUDIO_BIT_WIDTH_32:
            return E_MHAL_AUDIO_BITWIDTH_32;
        default:
            return (MHAL_AUDIO_BitWidth_e)-1;
    }
}

static MHAL_AUDIO_BitWidth_e _MI_AO_IMPL_MiFormatToMhalBitWidth(MI_AUDIO_Format_e enFormat)
{
    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
            return E_MHAL_AUDIO_BITWIDTH_16;
        default:
            return (MHAL_AUDIO_BitWidth_e)-1;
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
            return (MHAL_AUDIO_I2sFmt_e)-1;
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
            return (MHAL_AUDIO_Rate_e)-1;
    }
}

static MHAL_AUDIO_I2sMck_e _MI_AO_IMPL_MiI2sMclkToMhalI2sMclk(MI_AUDIO_I2sMclk_e enMclk)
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
        case E_MI_AUDIO_I2S_MCLK_22_5792M:
            return E_MHAL_AUDIO_MCK_22_5792M;
        case E_MI_AUDIO_I2S_MCLK_32_768M:
            return E_MHAL_AUDIO_MCK_32_768M;
        case E_MI_AUDIO_I2S_MCLK_36_864M:
            return E_MHAL_AUDIO_MCK_36_864M;
        case E_MI_AUDIO_I2S_MCLK_49_152M:
            return E_MHAL_AUDIO_MCK_49_152M;
        case E_MI_AUDIO_I2S_MCLK_76_8M:
            return E_MHAL_AUDIO_MCK_76_8M;
        default:
            return (MHAL_AUDIO_I2sMck_e)-1;
    }
}

static void _MI_AO_IMPL_GetMhalExchangeIf(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf, MHAL_AO_IF_e *penMhalRightIf)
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

static void _MI_AO_IMPL_GetMhalDoubleLeftIf(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf, MHAL_AO_IF_e *penMhalRightIf)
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

static void _MI_AO_IMPL_GetMhalDoubleRightIf(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf, MHAL_AO_IF_e *penMhalRightIf)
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
            *penMhalLeftIf  = E_MHAL_AO_IF_NONE;
            *penMhalRightIf = E_MHAL_AO_IF_I2S_TX_A_0 | E_MHAL_AO_IF_I2S_TX_A_1;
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

static void _MI_AO_IMPL_GetMhalLRIf(MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf, MHAL_AO_IF_e *penMhalRightIf)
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

static MI_S32 _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode(MI_U16 u16DevId, MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf, MHAL_AO_IF_e *penMhalRightIf)
{
    MI_AO_Attr_t *pstAttr;

    AO_CHECK_DEV(754, u16DevId);
    AO_CHECK_IF(755, enAoIf);
    pstAttr = &gp_pImplStatus[u16DevId].stDevAttr;
    if (pstAttr->enChannelMode == E_MI_AO_CHANNEL_MODE_EXCHANGE)
    {
        if (pstAttr->enSoundMode == E_MI_AUDIO_SOUND_MODE_STEREO)
        {
            _MI_AO_IMPL_GetMhalExchangeIf(enAoIf, penMhalLeftIf, penMhalRightIf);
        }
    }
    else if (pstAttr->enChannelMode == E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT)
    {
        if (pstAttr->enSoundMode == E_MI_AUDIO_SOUND_MODE_STEREO)
        {
            _MI_AO_IMPL_GetMhalDoubleLeftIf(enAoIf, penMhalLeftIf, penMhalRightIf);
        }
    }
    else if (pstAttr->enChannelMode == E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT)
    {
        if (pstAttr->enSoundMode == E_MI_AUDIO_SOUND_MODE_STEREO)
        {
            _MI_AO_IMPL_GetMhalDoubleRightIf(enAoIf, penMhalLeftIf, penMhalRightIf);
        }
    }
    else if (pstAttr->enChannelMode == E_MI_AO_CHANNEL_MODE_ONLY_LEFT)
    {
        if (pstAttr->enSoundMode == E_MI_AUDIO_SOUND_MODE_MONO)
        {
            _MI_AO_IMPL_GetMhalLRIf(enAoIf, penMhalLeftIf, penMhalRightIf);
        }
    }
    else if (pstAttr->enChannelMode == E_MI_AO_CHANNEL_MODE_ONLY_RIGHT)
    {
        if (pstAttr->enSoundMode == E_MI_AUDIO_SOUND_MODE_MONO)
        {
            _MI_AO_IMPL_GetMhalExchangeIf(enAoIf, penMhalLeftIf, penMhalRightIf);
        }
    }
    else
    {
        _MI_AO_IMPL_GetMhalLRIf(enAoIf, penMhalLeftIf, penMhalRightIf);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_UpdateIfStatus(MI_AO_If_e enAoIf, _MI_AO_IMPL_IfStatus_e eIfStatus)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(807, enAoIf);
    s8IfIdx = MI_AO_IMPL_GetIfIndex(enAoIf);
    if (s8IfIdx < 0)
    {
        DBG_ERR(811, "This interface[%d] is not support !\n", enAoIf);
        return MI_AO_ERR_NOT_SUPPORT;
    }
    g_aIfInfo[s8IfIdx].eIfStatus = eIfStatus;
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_UpdateIfAttachStatus(MI_U16 u16DevId, MI_AO_If_e enAoIf, MI_BOOL bAttached)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(822, enAoIf);
    s8IfIdx = MI_AO_IMPL_GetIfIndex(enAoIf);
    if (s8IfIdx < 0)
    {
        DBG_ERR(826, "This interface[%d] is not support !\n", enAoIf);
        return MI_AO_ERR_NOT_SUPPORT;
    }
    if (bAttached)
    {
        g_aIfInfo[s8IfIdx].u32AttachMap |= 1 << u16DevId;
    }
    else
    {
        g_aIfInfo[s8IfIdx].u32AttachMap &= ~(1 << u16DevId);
    }
    return MI_SUCCESS;
}

static MI_S32 MI_AO_IMPL_OpenDumpPcmFile(_MI_AO_DevImplStatus_t *pDevImplStatus, char *dumpPath)
{
    char   szPath[AO_FILE_PATH_LEN] = {0};
    char   szSoundMode[16]          = {0};
    MI_U16 u16DevId;

    AO_CHECK_PTR(858, pDevImplStatus);
    AO_CHECK_PTR(859, dumpPath);
    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    switch (pDevImplStatus->stDevAttr.enSoundMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
            CamOsStrncpy(szSoundMode, "Mono", CamOsStrlen("Mono") + 1);
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            CamOsStrncpy(szSoundMode, "Stereo", CamOsStrlen("Stereo") + 1);
            break;
        default:
            break;
    }
    if (dumpPath[CamOsStrlen(dumpPath) - 1] == '/')
    {
        CamOsSnprintf(szPath, sizeof(szPath) - 1, "%sDev%d_%s_%d.pcm", dumpPath, u16DevId, szSoundMode, pDevImplStatus->stDevAttr.enSampleRate);
    }
    else
    {
        CamOsSnprintf(szPath, sizeof(szPath) - 1, "%s/Dev%d_%s_%d.pcm", dumpPath, u16DevId, szSoundMode, pDevImplStatus->stDevAttr.enSampleRate);
    }
    if (CamFsOpen(&pDevImplStatus->stDumpFile, szPath, AO_FILE_OPEN_FLAGS, 0644) != CAM_FS_OK)
    {
        return MI_AO_ERR_BUSY;
    }
    return MI_SUCCESS;
}

static MI_S32 MI_AO_IMPL_CloseDumpPcmFile(_MI_AO_DevImplStatus_t *pDevImplStatus)
{
    AO_CHECK_PTR(905, pDevImplStatus);
    CamFsClose(pDevImplStatus->stDumpFile);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_DumpPcmData(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    MI_BUG_ON(929, pDevImplStatus == NULL);
    MI_BUG_ON(930, ps16Buf == NULL);
    MI_BUG_ON(931, u32Len == 0);
    _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    CamFsWrite(pDevImplStatus->stDumpFile, ps16Buf, u32Len);
    return MI_SUCCESS;
}

MI_S32 _MI_AO_IMPL_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_Suspend();
    return MI_SUCCESS;
}

MI_S32 _MI_AO_IMPL_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    static const MI_AO_If_e aenResumeIfs[] = {E_MI_AO_IF_DAC_AB, E_MI_AO_IF_I2S_A, E_MI_AO_IF_ECHO_A};
    _MI_AO_DevImplStatus_t *pDevImplStatus = pUsrData;
    MI_U16                  u16DevId       = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    MI_AUDIO_I2sConfig_t    stI2sConfig;
    MI_BOOL                 bLeftMute;
    MI_BOOL                 bRightMute;
    MI_S32                  s32IfIdx;
    MI_S32                  s32Ret;
    MI_U8                   u8RefCnt;
    MI_U8                   i;

    MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_Resume();
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        return MI_SUCCESS;
    }
    pDevImplStatus->bResume = TRUE;
    s32Ret                  = _MI_AO_IMPL_OpenDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        pDevImplStatus->bResume = FALSE;
        return s32Ret;
    }
    pDevImplStatus->u64WriteTotalFrmCnt = 0;
    pDevImplStatus->u64WriteTotalSize   = 0;
    pDevImplStatus->bStartDma           = FALSE;
    pDevImplStatus->bPauseDma           = FALSE;
    for (i = 0; i < sizeof(aenResumeIfs) / sizeof(aenResumeIfs[0]); i++)
    {
        if (!(pDevImplStatus->enAoIf & aenResumeIfs[i]))
        {
            continue;
        }
        u8RefCnt = 0;
        if (aenResumeIfs[i] == E_MI_AO_IF_I2S_A)
        {
            u8RefCnt            = g_au8I2sTxRefCnt[0];
            stI2sConfig         = g_aI2sTxConfig[0].stExteCfg;
            g_au8I2sTxRefCnt[0] = 0;
            MI_AO_IMPL_SetI2sConfig(E_MI_AO_IF_I2S_A, &stI2sConfig);
        }
        pDevImplStatus->enAoIf &= ~aenResumeIfs[i];
        s32Ret = MI_AO_IMPL_AttachIf(u16DevId, aenResumeIfs[i], 0);
        if (aenResumeIfs[i] == E_MI_AO_IF_I2S_A)
        {
            g_au8I2sTxRefCnt[0] = s32Ret == MI_SUCCESS ? u8RefCnt : u8RefCnt - 1;
        }
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1012, "MI AO device %d failed to attach interface %d again.\n", u16DevId, aenResumeIfs[i]);
            continue;
        }
        s32IfIdx = MI_AO_IMPL_GetIfIndex(aenResumeIfs[i]);
        MI_AO_IMPL_SetIfVolume(aenResumeIfs[i], g_aIfInfo[s32IfIdx].stGain.s16LeftIfGain, g_aIfInfo[s32IfIdx].stGain.s16RightIfGain);
    }
    bLeftMute  = pDevImplStatus->astDpgaInfo[0].bDpgaMute;
    bRightMute = pDevImplStatus->astDpgaInfo[1].bDpgaMute;
    s32Ret     = MI_AO_IMPL_SetVolume(u16DevId, pDevImplStatus->astDpgaInfo[0].s16DpgaGain, pDevImplStatus->astDpgaInfo[1].s16DpgaGain, pDevImplStatus->astDpgaInfo[0].enFading);
    if (bLeftMute || bRightMute)
    {
        s32Ret = MI_AO_IMPL_SetMute(u16DevId, bLeftMute, bRightMute, pDevImplStatus->astDpgaInfo[0].enFading);
    }
    pDevImplStatus->bResume = FALSE;
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_RegisterDevice(MI_U16 u16DevId)
{
    mi_sys_ModuleDevInfo_t *pstModuleDevInfo;
    MI_SYS_DRV_HANDLE       hDevSysHandle;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(1037, u16DevId);
    pstModuleDevInfo = CamOsMemAlloc(sizeof(*pstModuleDevInfo));
    if (pstModuleDevInfo == NULL)
    {
        DBG_ERR(1042, "MI AO device %d failed to alloc memory for mi_sys_ModuleDevInfo_t.\n", u16DevId);
        return MI_AO_ERR_NOMEM;
    }
    CamOsMemset(pstModuleDevInfo, 0, sizeof(*pstModuleDevInfo));
    pstModuleDevInfo->eModuleId                          = E_MI_MODULE_ID_AO;
    pstModuleDevInfo->u8DevId                            = u16DevId;
    pstModuleDevInfo->u16DevChnNum                       = 1;
    pstModuleDevInfo->u8DevInputPortNum                  = 1;
    pstModuleDevInfo->u8DevOutputPortNum                 = 0;
    pstModuleDevInfo->u8DevPassNum                       = 1;
    pstModuleDevInfo->astDevPassOps[0].OnBindInputPort   = NULL;
    pstModuleDevInfo->astDevPassOps[0].OnUnBindInputPort = NULL;
    pstModuleDevInfo->astDevPassOps[0].OnSuspend         = _MI_AO_IMPL_Suspend;
    pstModuleDevInfo->astDevPassOps[0].OnResume          = _MI_AO_IMPL_Resume;
    MI_BUG_ON(1059, gp_stMiAoModRefDbgOpsParam == NULL);
    MI_BUG_ON(1060, gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps == NULL);
    hDevSysHandle = g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModuleDevInfo, &gp_pImplStatus[u16DevId], gp_stMiAoModRefDbgOpsParam, MI_DEVICE_GetSelfDir_ao());
    if (hDevSysHandle == NULL)
    {
        DBG_ERR(1072, "MI AO device %d failed to register dev.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOMEM;
    }
    else
    {
        gp_pImplStatus[u16DevId].hDevSysHandle = hDevSysHandle;
    }
    CamOsMemRelease(pstModuleDevInfo);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_UnRegisterDevice(MI_U16 u16DevId)
{
    MI_S32 s32Ret;

    AO_CHECK_DEV(1099, u16DevId);
    s32Ret = g_mi_sys_internal_apis.mi_sys_UnRegisterDev(gp_pImplStatus[u16DevId].hDevSysHandle);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1105, "MI AO device %d failed to unregister dev.\n", u16DevId);
    }
    return s32Ret;
}

MI_BOOL _MI_AO_IMPL_AllDeviceIsClosed(void)
{
    MI_U16 i;

    for (i = 0; i < AO_DEV_STATUS_NUM; i++)
    {
        if (gp_pImplStatus[i].eDevStatus != E_MI_AO_STATUS_UNINIT)
        {
            return FALSE;
        }
    }
    return TRUE;
}

MI_S32 MI_AO_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!g_stModInfo.bModInit)
    {
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_Init(NULL);
        if (s32Ret == MI_SUCCESS)
        {
            g_stModInfo.bModInit = TRUE;
            DBG_INFO(1141, "MI_AO call MHAL_AUDIO_Init successfully.\n");
        }
        else
        {
            DBG_ERR(1145, "MI_AO failed to call MHAL_AUDIO_Init.\n");
        }
    }
    return s32Ret;
}

MI_S32 MI_AO_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (_MI_AO_IMPL_AllDeviceIsClosed() && g_stModInfo.bModInit == TRUE)
    {
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_DeInit();
        if (s32Ret == MI_SUCCESS)
        {
            g_stModInfo.bModInit = FALSE;
            DBG_INFO(1167, "MI_AO call MHAL_AUDIO_DeInit successfully.\n");
        }
        else
        {
            DBG_ERR(1171, "MI_AO call failed to call MHAL_AUDIO_DeInit.\n");
        }
    }
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_CalculateMmaBufSize(MI_AO_Attr_t *pstAttr, MI_U32 *pu32BufSize)
{
    MI_U8  u8Bytes;
    MI_U8  u8ChnCnt;
    MI_U32 u32BufSize;

    AO_CHECK_PTR(1191, pstAttr);
    u8Bytes  = _MI_AO_IMPL_FormatToBytes(pstAttr->enFormat);
    u8ChnCnt = _MI_AO_IMPL_SoundModeToChannelCount(pstAttr->enSoundMode);
    if (pstAttr->u32PeriodSize == 0)
    {
        *pu32BufSize = AO_MAX_BUF_SIZE;
        return MI_SUCCESS;
    }
    u32BufSize = u8Bytes * u8ChnCnt * pstAttr->u32PeriodSize;
    if (u32BufSize > AO_MAX_BUF_SIZE)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    u32BufSize *= AO_PERIOD_CNT;
    if (u32BufSize > AO_MAX_BUF_SIZE)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (u32BufSize <= 64 * 1024)
    {
        *pu32BufSize = 64 * 1024;
    }
    else if (u32BufSize <= 128 * 1024)
    {
        *pu32BufSize = 128 * 1024;
    }
    else
    {
        *pu32BufSize = 256 * 1024;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_FreeMmaBuffer(MI_U16 u16DevId, _MI_AO_MmaBufType_e eType)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    _MI_AO_MmaBufInfo_t    *pstBufInfo;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(1249, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    pstBufInfo     = eType == E_MI_AO_DMA_BUF ? &pDevImplStatus->stDmaBufInfo : &pDevImplStatus->stTmpBufInfo;
    if (pstBufInfo->pBufVirAddr)
    {
        g_mi_sys_internal_apis.mi_sys_UnVmap(pstBufInfo->pBufVirAddr);
        pstBufInfo->pBufVirAddr = NULL;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pstBufInfo->u64BufPhyAddr);
    if (s32Ret == MI_SUCCESS)
    {
        DBG_INFO(1269, "MI_AO call mi_sys_PrivateDevChnHeapFree successfully, phy addr[0x%llx]\n", pstBufInfo->u64BufPhyAddr);
    }
    else
    {
        DBG_ERR(1274, "MI_AO call failed to call mi_sys_PrivateDevChnHeapFree, phy addr[0x%llx]\n", pstBufInfo->u64BufPhyAddr);
    }
    CamOsMemset(pstBufInfo, 0, sizeof(*pstBufInfo));
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_AllocMmaBuffer(MI_U16 u16DevId, _MI_AO_MmaBufType_e eType)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    _MI_AO_MmaBufInfo_t    *pstBufInfo;
    MI_U8                   au8Name[64];
    MI_S32                  s32Ret;

    AO_CHECK_DEV(1299, u16DevId);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_AO", "DmaBufferSize", E_MI_MODPARAMTYPE_MI_S32, &DmaBufferSize);
    DBG_INFO(1303, "insmod parameter DmaBufferSize = %d.\n", DmaBufferSize);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    pstBufInfo     = eType == E_MI_AO_DMA_BUF ? &pDevImplStatus->stDmaBufInfo : &pDevImplStatus->stTmpBufInfo;
    if (DmaBufferSize != 0 && (DmaBufferSize & 3) == 0)
    {
        DBG_INFO(1318, "MI AO device %d Tmp/Dma Buffer Size:%uk, from customer !\n", u16DevId, DmaBufferSize);
        pstBufInfo->u32BufSize = DmaBufferSize * 1024;
    }
    else if (pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize != 0 && (pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize & 3) == 0)
    {
        DBG_INFO(1324, "MI AO device %d Tmp/Dma Buffer Size:%uk, from user config !\n", u16DevId, pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize);
        pstBufInfo->u32BufSize = pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize * 1024;
    }
    else
    {
        DBG_INFO(1331, "MI AO device %d Tmp/Dma Buffer Size:%ubytes, from SDK setting !\n", u16DevId, pDevImplStatus->u32MmaBufSize);
        pstBufInfo->u32BufSize = pDevImplStatus->u32MmaBufSize;
    }
    CamOsMemset(au8Name, 0, sizeof(au8Name));
    if (eType == E_MI_AO_DMA_BUF)
    {
        CamOsSnprintf((char *)au8Name, sizeof(au8Name) - 1, "ao-dev%d-dma", u16DevId);
    }
    else
    {
        CamOsSnprintf((char *)au8Name, sizeof(au8Name) - 1, "ao-dev%d-tmp", u16DevId);
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pDevImplStatus->hDevSysHandle, 0, NULL, au8Name, pstBufInfo->u32BufSize, &pstBufInfo->u64BufPhyAddr, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1350, "MI AO device %d failed to alloc sys private device channel heap !\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1354, "MI AO device %d alloc Tmp/Dma buffer by mi_sys_PrivateDevChnHeapAlloc, phy addr[%lld] len[%d].\n", u16DevId, pstBufInfo->u64BufPhyAddr, pstBufInfo->u32BufSize);
    pstBufInfo->pBufVirAddr = g_mi_sys_internal_apis.mi_sys_Vmap(pstBufInfo->u64BufPhyAddr, pstBufInfo->u32BufSize, FALSE);
    if (pstBufInfo->pBufVirAddr == NULL)
    {
        DBG_ERR(1361, "MI AO device %d failed to vmap alloc buffer!!!\n", u16DevId);
        g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pstBufInfo->u64BufPhyAddr);
        CamOsMemset(pstBufInfo, 0, sizeof(*pstBufInfo));
        return MI_AO_ERR_NOMEM;
    }
    DBG_INFO(1366, "MI AO device %d Tmp/Dma buffer addr, phy addr[%llu] vir addr[%px].\n", u16DevId, pstBufInfo->u64BufPhyAddr, pstBufInfo->pBufVirAddr);
    CamOsMemset(pstBufInfo->pBufVirAddr, 0, pstBufInfo->u32BufSize);
    return s32Ret;
}

static void _MI_AO_IMPL_DoXrunCb(void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus = pUsrData;
    CamOsTimespec_t         stXrunTime;
    MI_U64                  u64Us;

    CamOsGetMonotonicTime(&stXrunTime);
    DBG_WRN(1386, "MI AO device %d is XRUN !\n", _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus));
    u64Us                                 = CamOsTimeDiff(&pDevImplStatus->stStartMonotonicTime, &stXrunTime, CAM_OS_TIME_DIFF_US);
    pDevImplStatus->bStartDma             = FALSE;
    pDevImplStatus->bXrun                 = TRUE;
    pDevImplStatus->u64LastStart2XrunUs    = u64Us;
    pDevImplStatus->u64LastStart2XrunBytes = pDevImplStatus->u64WriteTotalSize;
    pDevImplStatus->u64WriteTotalSize      = 0;
    CamOsAtomicIncReturn(&pDevImplStatus->u32XrunIsrCnt);
}

static MI_S32 _MI_AO_IMPL_OpenDma(MI_U16 u16DevId)
{
    MHAL_AUDIO_IntCallBackConfig_t stIntCallBackConfig;
    _MI_AO_DevImplStatus_t        *pDevImplStatus;
    MHAL_AUDIO_PcmCfg_t            stDmaConfig;
    MHAL_AO_Dma_e                  enAoDma;
    MI_S32                         s32Ret;

    AO_CHECK_DEV(1413, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    enAoDma        = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    CamOsMemset(&stDmaConfig, 0, sizeof(stDmaConfig));
    stDmaConfig.enRate = _MI_AO_IMPL_MiSampleRateToMhalSampleRate(pDevImplStatus->stDevAttr.enSampleRate);
    if (stDmaConfig.enRate == E_MHAL_AUDIO_RATE_96K || stDmaConfig.enRate == E_MHAL_AUDIO_RATE_192K)
    {
        stDmaConfig.enRate = E_MHAL_AUDIO_RATE_48K;
    }
    stDmaConfig.enWidth        = _MI_AO_IMPL_MiFormatToMhalBitWidth(pDevImplStatus->stDevAttr.enFormat);
    stDmaConfig.u16Channels    = (MI_U8)_MI_AO_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    stDmaConfig.enChMode       = _MI_AO_IMPL_GetMhalChannelModeFromMiChannelMode(pDevImplStatus->stDevAttr.enChannelMode);
    stDmaConfig.u8IsOnlyEvenCh = stDmaConfig.u16Channels == 1;
    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        stDmaConfig.bInterleaved  = TRUE;
        stDmaConfig.pu8DmaArea    = pDevImplStatus->stDmaBufInfo.pBufVirAddr;
        stDmaConfig.phyDmaAddr    = pDevImplStatus->stDmaBufInfo.u64BufPhyAddr;
        stDmaConfig.u32PeriodSize = AO_DMA_ALIGN;
        stDmaConfig.u32BufferSize = pDevImplStatus->stDmaBufInfo.u32BufSize / AO_DMA_ALIGN * AO_DMA_ALIGN;
        MI_BUG_ON(1450, stDmaConfig.u32BufferSize == 0);
        if (stDmaConfig.u32BufferSize != pDevImplStatus->stDmaBufInfo.u32BufSize)
        {
            DBG_WRN(1453, "stDmaConfig.u32BufferSize != pDevImplStatus->stDmaBufInfo.u32BufSize !\n");
            pDevImplStatus->stDmaBufInfo.u32BufSize = stDmaConfig.u32BufferSize;
        }
    }
    DBG_INFO(1458,
             "MHAL_AUDIO_AO_Config enAoDma[%d] enRate[%d] enWidth[%d] u16Channels[%d] bInterleaved[%d] \n"
             "        pu8DmaArea[%px] phyDmaAddr[%lld] u32BufferSize[%d] u32PeriodSize[%d] \n"
             "        u8IsOnlyEvenCh[%d] enChMode[%d].\n",
             enAoDma, stDmaConfig.enRate, stDmaConfig.enWidth, stDmaConfig.u16Channels, stDmaConfig.bInterleaved, stDmaConfig.pu8DmaArea, stDmaConfig.phyDmaAddr, stDmaConfig.u32BufferSize,
             stDmaConfig.u32PeriodSize, stDmaConfig.u8IsOnlyEvenCh, stDmaConfig.enChMode);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Config(enAoDma, &stDmaConfig);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1469, "Dev%d MHAL_AUDIO_AO_Config failed.\n", enAoDma);
        DBG_ERR(1470, "MI AO device %d failed to call MHAL_AUDIO_AO_Config.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1475, "MI AO device %d call MHAL_AUDIO_AO_Config successfully.\n", u16DevId);
    CamOsMemset(&stIntCallBackConfig, 0, sizeof(stIntCallBackConfig));
    stIntCallBackConfig.enType = E_MHAL_AUDIO_INT_CALLBACK_AO_XRUN;
    stIntCallBackConfig.pFunc  = _MI_AO_IMPL_DoXrunCb;
    stIntCallBackConfig.pParam = pDevImplStatus;
    if (enAoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_SetIntCallBackConfig(enAoDma, &stIntCallBackConfig);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1488, "MI AO device %d failed to call MHAL_AUDIO_AO_SetIntCallBackConfig. \n", u16DevId);
            return s32Ret;
        }
        DBG_INFO(1493, "MI AO device %d call MHAL_AUDIO_AO_SetIntCallBackConfig successfully.\n", u16DevId);
    }
    DBG_INFO(1498, "MHAL_AUDIO_AO_Open enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Open(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1502, "Dev%d MHAL_AUDIO_AO_Open failed.\n", enAoDma);
        DBG_ERR(1503, "MI AO device %d failed to call MHAL_AUDIO_AO_Open.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1508, "MI AO device %d call MHAL_AUDIO_AO_Open successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_StartDma(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    CamOsTimespec_t         stStartTime;
    MHAL_AO_Dma_e           enAoDma;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(1528, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    enAoDma        = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    CamOsGetMonotonicTime(&stStartTime);
    pDevImplStatus->stStartMonotonicTime = stStartTime;
    s32Ret                               = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Start(enAoDma);
    DBG_INFO(1535, "MHAL_AUDIO_AO_Start enAoDma[%d].\n", enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1538, "Dev%d MHAL_AUDIO_AO_Start failed.\n", enAoDma);
        DBG_ERR(1539, "MI AO device %d failed to call MHAL_AUDIO_AO_Start.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1543, "MI AO device %d call MHAL_AUDIO_AO_Start successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_StopDma(MI_U16 u16DevId)
{
    MHAL_AO_Dma_e enAoDma;
    MI_S32        s32Ret;

    AO_CHECK_DEV(1560, u16DevId);
    enAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    DBG_INFO(1563, "MHAL_AUDIO_AO_Stop enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Stop(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1567, "Dev%d MHAL_AUDIO_AO_Stop failed.\n", enAoDma);
        DBG_ERR(1568, "MI AO device %d failed to call MHAL_AUDIO_AO_Stop.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1572, "MI AO device %d call MHAL_AUDIO_AO_Stop successfully.\n", u16DevId);
    DBG_INFO(1573, "MHAL_AUDIO_AO_PrepareToRestart enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_PrepareToRestart(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1577, "Dev%d MHAL_AUDIO_AO_PrepareToRestart failed.\n", enAoDma);
        DBG_ERR(1578, "MI AO device %d failed to call MHAL_AUDIO_AO_PrepareToRestart.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1582, "MI AO device %d call MHAL_AUDIO_AO_PrepareToRestart successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_PauseDma(MI_U16 u16DevId)
{
    MHAL_AO_Dma_e enAoDma;
    MI_S32        s32Ret;

    AO_CHECK_DEV(1597, u16DevId);
    enAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    DBG_INFO(1600, "MHAL_AUDIO_AO_Pause enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Pause(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1606, "Dev%d MHAL_AUDIO_AO_Pause failed.\n", enAoDma);
        DBG_ERR(1607, "MI AO device %d failed to call MHAL_AUDIO_AO_Pause.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1611, "MI AO device %d call MHAL_AUDIO_AO_Pause successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_ResumeDma(MI_U16 u16DevId)
{
    MHAL_AO_Dma_e enAoDma;
    MI_S32        s32Ret;

    AO_CHECK_DEV(1628, u16DevId);
    enAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    DBG_INFO(1631, "MHAL_AUDIO_AO_Resume enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Resume(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1637, "Dev%d MHAL_AUDIO_AO_Resume failed.\n", enAoDma);
        DBG_ERR(1638, "MI AO device %d failed to call MHAL_AUDIO_AO_Resume.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1642, "MI AO device %d call MHAL_AUDIO_AO_Resume successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_CloseDma(MI_U16 u16DevId)
{
    MHAL_AO_Dma_e enAoDma;
    MI_S32        s32Ret;

    AO_CHECK_DEV(1659, u16DevId);
    enAoDma = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    DBG_INFO(1662, "MHAL_AUDIO_AO_Close enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Close(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1666, "Dev%d MHAL_AUDIO_AO_Close failed.\n", enAoDma);
        DBG_ERR(1667, "MI AO device %d failed to call MHAL_AUDIO_AO_Close.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1671, "MI AO device %d call MHAL_AUDIO_AO_Close successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_AttachIf(MI_U16 u16DevId, MI_AO_If_e enAoIf)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Attach_t        stAttach;
    MHAL_AO_Dma_e           enAoDma;
    MHAL_AO_IF_e            enLeftIf;
    MHAL_AO_IF_e            enRightIf;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(1691, u16DevId);
    enAoDma        = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    if ((pDevImplStatus->enAoIf & enAoIf))
    {
        return MI_SUCCESS;
    }
    s32Ret = _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode(u16DevId, enAoIf, &enLeftIf, &enRightIf);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1709, "MI AO device %d failed to call _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1714, "MI AO device %d call _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode successfully.\n", u16DevId);
    CamOsMemset(&stAttach, 0, sizeof(stAttach));
    stAttach.enAoDma  = enAoDma;
    stAttach.nAoDmaCh = E_MHAL_AO_DMA_CH_SLOT_0;
    stAttach.enAoIf   = enLeftIf;
    DBG_INFO(1723, "MHAL_AUDIO_AO_Attach enAoDma[%d] nAoDmaCh[%d] enAoIf[%d].\n", stAttach.enAoDma, stAttach.nAoDmaCh, stAttach.enAoIf);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Attach(&stAttach);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1728, "Dev%d MHAL_AUDIO_AO_Attach failed.\n", stAttach.enAoDma);
        DBG_ERR(1729, "MI AO device %d failed to call MHAL_AUDIO_AO_Attach, mhal Chn[%d] If[%d].\n", u16DevId, stAttach.nAoDmaCh, stAttach.enAoIf);
        return s32Ret;
    }
    DBG_INFO(1735, "MI AO device %d mhal Chn[%d] If[%d] call MHAL_AUDIO_AO_Attach successfully.\n", u16DevId, stAttach.nAoDmaCh, stAttach.enAoIf);
    pDevImplStatus->enLeftAoIf |= enLeftIf;
    CamOsMemset(&stAttach, 0, sizeof(stAttach));
    stAttach.enAoDma  = enAoDma;
    stAttach.nAoDmaCh = E_MHAL_AO_DMA_CH_SLOT_1;
    stAttach.enAoIf   = enRightIf;
    DBG_INFO(1746, "MHAL_AUDIO_AO_Attach enAoDma[%d] nAoDmaCh[%d] enAoIf[%d].\n", stAttach.enAoDma, stAttach.nAoDmaCh, stAttach.enAoIf);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Attach(&stAttach);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1751, "Dev%d MHAL_AUDIO_AO_Attach failed.\n", stAttach.enAoDma);
        DBG_ERR(1752, "MI AO device %d failed to call MHAL_AUDIO_AO_Attach, mhal Chm[%d] If[%d].\n", u16DevId, stAttach.nAoDmaCh, stAttach.enAoIf);
        return s32Ret;
    }
    DBG_INFO(1758, "MI AO device %d mhal Chn[%d] If[%d] call MHAL_AUDIO_AO_Attach successfully.\n", u16DevId, stAttach.nAoDmaCh, stAttach.enAoIf);
    pDevImplStatus->enRightAoIf |= enRightIf;
    pDevImplStatus->enAoIf |= enAoIf;
    _MI_AO_IMPL_UpdateIfAttachStatus(u16DevId, enAoIf, TRUE);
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

static MI_S32 _MI_AO_IMPL_DetachIf(MI_U16 u16DevId, MI_AO_If_e enAoIf)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Attach_t        stAttach;
    MHAL_AO_Dma_e           enAoDma;
    MHAL_AO_IF_e            enLeftIf;
    MHAL_AO_IF_e            enRightIf;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(1800, u16DevId);
    enAoDma        = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    if (!(pDevImplStatus->enAoIf & enAoIf))
    {
        return MI_SUCCESS;
    }
    s32Ret = _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode(u16DevId, enAoIf, &enLeftIf, &enRightIf);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1818, "MI AO device %d failed to call _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1821, "MI AO device %d call _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode successfully.\n", u16DevId);
    CamOsMemset(&stAttach, 0, sizeof(stAttach));
    stAttach.enAoDma  = enAoDma;
    stAttach.nAoDmaCh = E_MHAL_AO_DMA_CH_SLOT_0;
    stAttach.enAoIf   = enLeftIf;
    DBG_INFO(1828, "MHAL_AUDIO_AO_Detach enAoDma[%d] nAoDmaCh[%d] enAoIf[%d].\n", stAttach.enAoDma, stAttach.nAoDmaCh, stAttach.enAoIf);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Detach(&stAttach);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1833, "Dev%d MHAL_AUDIO_AO_Detach failed.\n", stAttach.enAoDma);
        DBG_ERR(1834, "MI AO device %d failed to call MHAL_AUDIO_AO_Detach, mhal Chn[%d] If[%d].\n", u16DevId, stAttach.nAoDmaCh, stAttach.enAoIf);
        return s32Ret;
    }
    DBG_INFO(1839, "MI AO device %d mhal Chn[%d] If[%d] call MHAL_AUDIO_AO_Detach successfully.\n", u16DevId, stAttach.nAoDmaCh, stAttach.enAoIf);
    pDevImplStatus->enLeftAoIf &= ~enLeftIf;
    CamOsMemset(&stAttach, 0, sizeof(stAttach));
    stAttach.enAoDma  = enAoDma;
    stAttach.nAoDmaCh = E_MHAL_AO_DMA_CH_SLOT_1;
    stAttach.enAoIf   = enRightIf;
    DBG_INFO(1849, "MHAL_AUDIO_AO_Detach enAoDma[%d] nAoDmaCh[%d] enAoIf[%d].\n", stAttach.enAoDma, stAttach.nAoDmaCh, stAttach.enAoIf);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Detach(&stAttach);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1854, "Dev%d MHAL_AUDIO_AO_Detach failed.\n", stAttach.enAoDma);
        DBG_ERR(1855, "MI AO device %d failed to call MHAL_AUDIO_AO_Detach, mhal Chn[%d] If[%d].\n", u16DevId, stAttach.nAoDmaCh, stAttach.enAoIf);
        return s32Ret;
    }
    DBG_INFO(1860, "MI AO device %d mhal Chn[%d] If[%d] call MHAL_AUDIO_AO_Detach successfully.\n", u16DevId, stAttach.nAoDmaCh, stAttach.enAoIf);
    pDevImplStatus->enRightAoIf &= ~enRightIf;
    pDevImplStatus->enAoIf &= ~enAoIf;
    _MI_AO_IMPL_UpdateIfAttachStatus(u16DevId, enAoIf, FALSE);
    if (enAoIf == E_MI_AO_IF_I2S_A)
    {
        g_au8I2sTxRefCnt[0]--;
        if (g_au8I2sTxRefCnt[0] == 0)
        {
            CamOsMemset(&g_aI2sTxConfig[0].stExteCfg, 0, sizeof(g_aI2sTxConfig[0].stExteCfg));
            _MI_AO_IMPL_UpdateIfStatus(E_MI_AO_IF_I2S_A, E_MI_AO_IF_STATUS_UNINIT);
        }
    }
    else if (enAoIf == E_MI_AO_IF_I2S_B)
    {
        g_au8I2sTxRefCnt[1]--;
        if (g_au8I2sTxRefCnt[1] == 0)
        {
            CamOsMemset(&g_aI2sTxConfig[1].stExteCfg, 0, sizeof(g_aI2sTxConfig[1].stExteCfg));
            _MI_AO_IMPL_UpdateIfStatus(E_MI_AO_IF_I2S_B, E_MI_AO_IF_STATUS_UNINIT);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_ClearDeviceImplStatus(_MI_AO_DevImplStatus_t *pDevImplStatus)
{
    AO_CHECK_PTR(1900, pDevImplStatus);
    CamOsMemset(&pDevImplStatus->stDevAttr, 0, sizeof(pDevImplStatus->stDevAttr));
    pDevImplStatus->stDmaBufInfo.u64BufPhyAddr = 0;
    pDevImplStatus->stDmaBufInfo.pBufVirAddr   = NULL;
    pDevImplStatus->stDmaBufInfo.u32BufSize    = 0;
    pDevImplStatus->stTmpBufInfo.u64BufPhyAddr = 0;
    pDevImplStatus->stTmpBufInfo.pBufVirAddr   = NULL;
    pDevImplStatus->stTmpBufInfo.u32BufSize    = 0;
    pDevImplStatus->u32MmaBufSize              = 0;
    pDevImplStatus->hDevSysHandle              = NULL;
    pDevImplStatus->u64WriteTotalFrmCnt        = 0;
    pDevImplStatus->bDumpEnable                = FALSE;
    pDevImplStatus->stDumpFile                 = NULL;
    pDevImplStatus->enAoIf                     = E_MI_AO_IF_NONE;
    pDevImplStatus->enAoIfIsMixing             = E_MI_AO_IF_NONE;
    pDevImplStatus->enLeftAoIf                 = E_MHAL_AO_IF_NONE;
    pDevImplStatus->enRightAoIf                = E_MHAL_AO_IF_NONE;
    pDevImplStatus->bStartDma                  = FALSE;
    pDevImplStatus->bPauseDma                  = FALSE;
    pDevImplStatus->bXrun                      = FALSE;
    CamOsMemset(&pDevImplStatus->stStartMonotonicTime, 0, sizeof(pDevImplStatus->stStartMonotonicTime));
    pDevImplStatus->u64WriteTotalSize      = 0;
    pDevImplStatus->u64LastStart2XrunBytes = 0;
    pDevImplStatus->u64LastStart2XrunUs    = 0;
    pDevImplStatus->u32LastAppWriteSize    = 0;
    CamOsAtomicSet(&pDevImplStatus->u32XrunIsrCnt, 0);
    CamOsMemset(pDevImplStatus->astDpgaInfo, 0, sizeof(pDevImplStatus->astDpgaInfo));
    pDevImplStatus->u8RefCnt = 0;
    CamOsMemset(&pDevImplStatus->stUserCfgMiscInfo, 0, sizeof(pDevImplStatus->stUserCfgMiscInfo));
    return MI_SUCCESS;
}

static MI_BOOL _MI_AO_IMPL_CheckIfAttachToDevice(MI_U16 u16DevId, MI_AO_If_e enAoIf)
{
    MI_AO_If_e *penSupportIfs;
    MI_U8       u8SupportIfCnt;
    MI_U8       i;

    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        if (u16DevId != MI_AUDIO_PASSTHROUGH_DEV_1)
        {
            DBG_ERR(1961, "Dev%d is not support now !\n", u16DevId);
            return FALSE;
        }
        penSupportIfs  = pPassthroughDevSupportIfsArray[u16DevId - MI_AUDIO_PASSTHROUGH_DEV_1];
        u8SupportIfCnt = aU8PassthroughDevSupportIfCnt[u16DevId - MI_AUDIO_PASSTHROUGH_DEV_1];
    }
    else
    {
        penSupportIfs  = pDevSupportIfsArray[0];
        u8SupportIfCnt = aU8DevSupportIfCnt[0];
    }
    for (i = 0; i < u8SupportIfCnt; i++)
    {
        if (penSupportIfs[i] == enAoIf)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static MI_BOOL _MI_AO_IMPL_CheckIfsWithDeviceSampleRate(MI_AUDIO_SampleRate_e enDevSampleRate, MI_AO_If_e enAoIf)
{
    MI_AUDIO_SampleRate_e *penSampleRates = NULL;
    MI_U8                  u8Cnt          = 0;
    MI_U8                  i;

    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
        case E_MI_AO_IF_DAC_CD:
            penSampleRates = aDacSupportSampleRate;
            u8Cnt          = sizeof(aDacSupportSampleRate) / sizeof(aDacSupportSampleRate[0]);
            break;
        case E_MI_AO_IF_ECHO_A:
            penSampleRates = aEchoSupportSampleRate;
            u8Cnt          = sizeof(aEchoSupportSampleRate) / sizeof(aEchoSupportSampleRate[0]);
            break;
        case E_MI_AO_IF_HDMI_A:
            penSampleRates = aHdmiSupportSampleRate;
            u8Cnt          = sizeof(aHdmiSupportSampleRate) / sizeof(aHdmiSupportSampleRate[0]);
            break;
        case E_MI_AO_IF_I2S_A:
        case E_MI_AO_IF_I2S_B:
            penSampleRates = aI2sSupportSampleRate;
            u8Cnt          = sizeof(aI2sSupportSampleRate) / sizeof(aI2sSupportSampleRate[0]);
            break;
        default:
            break;
    }
    for (i = 0; i < u8Cnt; i++)
    {
        if (penSampleRates[i] == enDevSampleRate)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static MI_BOOL _MI_AO_IMPL_CheckMixerSampleRate(MI_U16 u16DevId, MI_AUDIO_SampleRate_e enMixerSampleRate)
{
    MI_S32 s32I2sSet = MI_AO_IMPL_I2sIfToI2sSet(E_MI_AO_IF_I2S_A);

    if (gp_pImplStatus[u16DevId].enAoIfIsMixing & E_MI_AO_IF_I2S_A)
    {
        return g_aI2sTxConfig[s32I2sSet].stExteCfg.enSampleRate == enMixerSampleRate;
    }
    return TRUE;
}

static MI_S32 _MI_AO_IMPL_SetDefalutMixerSampleRate(MI_AUDIO_SampleRate_e *penMixerSampleRate)
{
    AO_CHECK_PTR(2084, penMixerSampleRate);
    if (*penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && *penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && *penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000
        && *penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        DBG_INFO(2089, "MI Change the enMixerSampleRate %dK --> %dK", *penMixerSampleRate, E_MI_AUDIO_SAMPLE_RATE_48000);
        *penMixerSampleRate = E_MI_AUDIO_SAMPLE_RATE_48000;
    }
    return MI_SUCCESS;
}

static void _MI_AO_IMPL_DetachAllIf(MI_U16 u16DevId, MI_AO_If_e enAoIf)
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

static MI_S32 _MI_AO_IMPL_ParseDevAttrFromCfgFile(cJSON *pRootObj, MI_AO_Attr_t *pDevAttr)
{
    cJSON *pDevObj;

    AO_CHECK_PTR(2149, pRootObj);
    pDevObj = mi_common_CjsonGetObjectItem(pRootObj, "DEV");
    if (pDevObj == NULL)
    {
        DBG_ERR(2155, "Failed to find \"DEV\" node in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (mi_common_CjsonGetObjectItem(pDevObj, "enFormat") == NULL)
    {
        DBG_ERR(2166, "Failed to find \"DEV:enFormat\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pDevAttr->enFormat = mi_common_CjsonGetObjectItem(pDevObj, "enFormat")->valueint;
    AO_CHECK_FORMAT(2162, pDevAttr->enFormat);
    if (mi_common_CjsonGetObjectItem(pDevObj, "enSoundMode") == NULL)
    {
        DBG_ERR(2177, "Failed to find \"DEV:enSoundMode\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pDevAttr->enSoundMode = mi_common_CjsonGetObjectItem(pDevObj, "enSoundMode")->valueint;
    AO_CHECK_SOUND_MODE(2173, pDevAttr->enSoundMode);
    if (mi_common_CjsonGetObjectItem(pDevObj, "enSampleRate") == NULL)
    {
        DBG_ERR(2188, "Failed to find \"DEV:enSampleRate\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pDevAttr->enSampleRate = mi_common_CjsonGetObjectItem(pDevObj, "enSampleRate")->valueint;
    AO_CHECK_SAMPLE_RATE(2184, pDevAttr->enSampleRate);
    if (mi_common_CjsonGetObjectItem(pDevObj, "u32PeriodSize") == NULL)
    {
        DBG_ERR(2198, "Failed to find \"DEV:u32PeriodSize\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pDevAttr->u32PeriodSize = mi_common_CjsonGetObjectItem(pDevObj, "u32PeriodSize")->valueint;
    if (mi_common_CjsonGetObjectItem(pDevObj, "enChannelMode") == NULL)
    {
        DBG_ERR(2210, "Failed to find \"DEV:enChannelMode\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pDevAttr->enChannelMode = mi_common_CjsonGetObjectItem(pDevObj, "enChannelMode")->valueint;
    AO_CHECK_CHANNEL_MODE(2205, pDevAttr->enChannelMode);
    AO_CHECK_CHANNEL_SOUND_MODE(2206, pDevAttr->enChannelMode, pDevAttr->enSoundMode);
    if (mi_common_CjsonGetObjectItem(pDevObj, "enMixerSampleRate") == NULL)
    {
        DBG_INFO(2221, "Failed to find \"DEV:enMixerSampleRate\" in config file.\n");
        return MI_SUCCESS;
    }
    pDevAttr->enMixerSampleRate = mi_common_CjsonGetObjectItem(pDevObj, "enMixerSampleRate")->valueint;
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_ParseIfFromCfgFile(cJSON *pRootObj, MI_AO_If_e *penAoIfs)
{
    MI_AO_If_e enAoIf;
    cJSON     *pDevObj;
    MI_U8      u8Cnt;
    MI_U8      i;

    AO_CHECK_PTR(2239, pRootObj);
    *penAoIfs = E_MI_AO_IF_NONE;
    pDevObj   = mi_common_CjsonGetObjectItem(pRootObj, "DEV");
    if (pDevObj == NULL)
    {
        DBG_ERR(2247, "Failed to find \"DEV\" node in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (mi_common_CjsonGetObjectItem(pDevObj, "enAoIfs") == NULL)
    {
        DBG_ERR(2264, "Failed to find \"DEV:enAoIfs\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    u8Cnt = mi_common_CjsonGetArraySize(mi_common_CjsonGetObjectItem(pDevObj, "enAoIfs"));
    for (i = 0; i < u8Cnt; i++)
    {
        enAoIf = mi_common_CjsonGetArrayItem(mi_common_CjsonGetObjectItem(pDevObj, "enAoIfs"), i)->valueint;
        *penAoIfs |= enAoIf;
        DBG_INFO(2259, "MI AO device attach with Ifs[%d].\n", enAoIf);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_ParseUserMiscInfoFromCfgFile(cJSON *pRootObj, _MI_AO_UserCfgMiscInfo_t *pUserMiscInfo)
{
    cJSON *pMiscObj;

    AO_CHECK_PTR(2282, pRootObj);
    pMiscObj = mi_common_CjsonGetObjectItem(pRootObj, "MISC");
    if (pMiscObj == NULL)
    {
        DBG_INFO(2288, "Not find \"MISC\" node in config file.\n");
        return MI_SUCCESS;
    }
    if (mi_common_CjsonGetObjectItem(pMiscObj, "u32UserDmaBufSize") == NULL)
    {
        DBG_INFO(2298, "Not find \"MISC:u32UserDmaBufSize\" in config file.\n");
        pUserMiscInfo->u32UserDmaBufSize = 0;
        return MI_SUCCESS;
    }
    pUserMiscInfo->u32UserDmaBufSize = mi_common_CjsonGetObjectItem(pMiscObj, "u32UserDmaBufSize")->valueint;
    return MI_SUCCESS;
}

static MI_BOOL _MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(MI_U16 u16DevId, MI_AO_Attr_t *pDevAttr, MI_AO_If_e enAoIf)
{
    MI_BOOL bAttach     = _MI_AO_IMPL_CheckIfAttachToDevice(u16DevId, enAoIf);
    MI_BOOL bSampleRate = _MI_AO_IMPL_CheckIfsWithDeviceSampleRate(pDevAttr->enSampleRate, enAoIf);

    return bAttach && bSampleRate;
}

static MI_BOOL _MI_AO_IMPL_CheckIfsAttachToDeviceWithDeviceSampleRate(MI_U16 u16DevId, MI_AO_Attr_t *pDevAttr, MI_AO_If_e enAoIfs)
{
    MI_AO_If_e aenAoIfs[AO_MAX_IF_NUM] = {E_MI_AO_IF_DAC_AB, E_MI_AO_IF_DAC_CD, E_MI_AO_IF_I2S_A, E_MI_AO_IF_I2S_B, E_MI_AO_IF_ECHO_A, E_MI_AO_IF_HDMI_A};
    char       szIf[128]               = {0};
    MI_U8      i;

    for (i = 0; i < AO_MAX_IF_NUM; i++)
    {
        if ((enAoIfs & aenAoIfs[i]) && !_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, pDevAttr, aenAoIfs[i]))
        {
            CamOsMemset(szIf, 0, sizeof(szIf));
            MI_AO_IMPL_IfToStr(aenAoIfs[i], szIf, sizeof(szIf));
            DBG_ERR(2358, "Dev%d can not attach %s.\n", u16DevId, szIf);
            return FALSE;
        }
    }
    return TRUE;
}

static inline MI_S32 _MI_AO_IMPL_ParseI2sTxAttrFromCfgFile(cJSON *pRootObj, MI_U8 u8I2sTxSetId, MI_AUDIO_I2sConfig_t *pstI2sConfig)
{
    char   szNode[16] = {0};
    cJSON *pI2sObj;

    AO_CHECK_PTR(2380, pRootObj);
    CamOsMemset(szNode, 0, sizeof(szNode));
    CamOsSnprintf(szNode, sizeof(szNode) - 1, "I2S_%c", 'A' + u8I2sTxSetId);
    pI2sObj = mi_common_CjsonGetObjectItem(pRootObj, szNode);
    if (pI2sObj == NULL)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (mi_common_CjsonGetObjectItem(pI2sObj, "enMode") == NULL)
    {
        DBG_INFO(2394, "Failed to find \"%s:enMode\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->enMode = mi_common_CjsonGetObjectItem(pI2sObj, "enMode")->valueint;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "enBitWidth") == NULL)
    {
        DBG_INFO(2404, "Failed to find \"%s:enBitWidth\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->enBitWidth = mi_common_CjsonGetObjectItem(pI2sObj, "enBitWidth")->valueint;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "enFormat") == NULL)
    {
        DBG_INFO(2414, "Failed to find \"%s:enFormat\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->enFormat = mi_common_CjsonGetObjectItem(pI2sObj, "enFormat")->valueint;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "enSampleRate") == NULL)
    {
        DBG_INFO(2424, "Failed to find \"%s:enSampleRate\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->enSampleRate = mi_common_CjsonGetObjectItem(pI2sObj, "enSampleRate")->valueint;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "enMclk") == NULL)
    {
        DBG_INFO(2434, "Failed to find \"%s:enMclk\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->enMclk = mi_common_CjsonGetObjectItem(pI2sObj, "enMclk")->valueint;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "bSyncClock") == NULL)
    {
        DBG_INFO(2444, "Failed to find \"%s:bSyncClock\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->bSyncClock = mi_common_CjsonGetObjectItem(pI2sObj, "bSyncClock")->valueint ? TRUE : FALSE;
    if (mi_common_CjsonGetObjectItem(pI2sObj, "u32TdmSlots") == NULL)
    {
        DBG_INFO(2454, "Failed to find \"%s:u32TdmSlots\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    pstI2sConfig->u32TdmSlots = mi_common_CjsonGetObjectItem(pI2sObj, "u32TdmSlots")->valueint;
    AO_CHECK_I2S_SAMPLE_RATE(2458, pstI2sConfig->enSampleRate);
    AO_CHECK_I2S_MODE(2459, pstI2sConfig->enMode);
    AO_CHECK_I2S_SLOTS(2473, pstI2sConfig);
    AO_CHECK_I2S_BITWIDTH(2484, pstI2sConfig->enBitWidth);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_CheckI2sAttrBeforeAttachIf(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_U8 u8I2sTxSetId)
{
    MI_AUDIO_I2sConfig_t stEmptyConfig = {0};
    MI_U16               u16DevId;

    AO_CHECK_PTR(2507, pDevImplStatus);
    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if (pDevImplStatus->stDevAttr.enSampleRate != g_aI2sTxConfig[u8I2sTxSetId].stExteCfg.enSampleRate)
    {
        DBG_ERR(2510, "The sample rate of I2S TX %c[%d] is not match to MI AO device %d [%d]\n", 'A' + u8I2sTxSetId, g_aI2sTxConfig[u8I2sTxSetId].stExteCfg.enSampleRate, u16DevId,
                pDevImplStatus->stDevAttr.enSampleRate);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (CamOsMemcmp(&g_aI2sTxConfig[u8I2sTxSetId].stExteCfg, &stEmptyConfig, sizeof(stEmptyConfig)) == 0)
    {
        DBG_ERR(2520, "The I2s Tx %c is uninitialized.\n", 'A' + u8I2sTxSetId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_CheckNewIfsCanAttachToDevice(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_AO_If_e enAoIfs)
{
    MI_U16 u16DevId;

    AO_CHECK_PTR(2538, pDevImplStatus);
    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if ((enAoIfs & E_MI_AO_IF_DAC_AB) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_DAC_AB)
        && !_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr, E_MI_AO_IF_DAC_AB))
    {
        DBG_ERR(2547, "Dev%d can not attach DAC_AB.\n", u16DevId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if ((enAoIfs & E_MI_AO_IF_DAC_CD) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_DAC_CD)
        && !_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr, E_MI_AO_IF_DAC_CD))
    {
        DBG_ERR(2558, "Dev%d can not attach DAC_CD.\n", u16DevId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if ((enAoIfs & E_MI_AO_IF_I2S_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_A)
        && !_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr, E_MI_AO_IF_I2S_A))
    {
        DBG_ERR(2569, "Dev%d can not attach I2S_A.\n", u16DevId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if ((enAoIfs & E_MI_AO_IF_I2S_B) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_B)
        && !_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr, E_MI_AO_IF_I2S_B))
    {
        DBG_ERR(2580, "Dev%d can not attach I2S_B.\n", u16DevId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if ((enAoIfs & E_MI_AO_IF_ECHO_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_ECHO_A)
        && !_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr, E_MI_AO_IF_ECHO_A))
    {
        DBG_ERR(2591, "Dev%d can not attach ECHO_A.\n", u16DevId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if ((enAoIfs & E_MI_AO_IF_HDMI_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_HDMI_A)
        && !_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr, E_MI_AO_IF_HDMI_A))
    {
        DBG_ERR(2602, "Dev%d can not attach HDMI_A.\n", u16DevId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_AttachNewIfs(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_AO_If_e enNewIfs, MI_BOOL *bAttachIfsArray)
{
    MI_U16 u16DevId;
    MI_S32 s32Ret;

    AO_CHECK_PTR(2625, pDevImplStatus);
    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if ((enNewIfs & E_MI_AO_IF_DAC_AB) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_DAC_AB))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_DAC_AB);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2635, "MI AO device %d failed to attach DAC_AB.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[0] = TRUE;
        DBG_INFO(2641, "MI AO device %d attach DAC_AB successfully.\n", u16DevId);
    }
    if ((enNewIfs & E_MI_AO_IF_DAC_CD) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_DAC_CD))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_DAC_CD);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2650, "MI AO device %d failed to attach DAC_CD.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[1] = TRUE;
        DBG_INFO(2656, "MI AO device %d attach DAC_CD successfully.\n", u16DevId);
    }
    if ((enNewIfs & E_MI_AO_IF_I2S_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_A))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_I2S_A);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2665, "MI AO device %d failed to attach I2S_A.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[2] = TRUE;
        DBG_INFO(2671, "MI AO device %d attach I2S_A successfully.\n", u16DevId);
    }
    if ((enNewIfs & E_MI_AO_IF_I2S_B) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_B))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_I2S_B);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2680, "MI AO device %d failed to attach I2S_B.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[3] = TRUE;
        DBG_INFO(2686, "MI AO device %d attach I2S_B successfully.\n", u16DevId);
    }
    if ((enNewIfs & E_MI_AO_IF_ECHO_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_ECHO_A))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_ECHO_A);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2695, "MI AO device %d failed to attach ECHO_A.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[4] = TRUE;
        DBG_INFO(2701, "MI AO device %d attach ECHO_A successfully.\n", u16DevId);
    }
    if ((enNewIfs & E_MI_AO_IF_HDMI_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_HDMI_A))
    {
        s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, E_MI_AO_IF_HDMI_A);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2710, "MI AO device %d failed to attach HDMI_A.\n", u16DevId);
            return s32Ret;
        }
        bAttachIfsArray[5] = TRUE;
        DBG_INFO(2716, "MI AO device %d attach HDMI_A successfully.\n", u16DevId);
    }
    return MI_SUCCESS;
}

static void _MI_AO_IMPL_DetachNewIfsWhenAttachFailed(MI_U16 u16DevId, MI_BOOL *bAttachIfsArray)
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
    AO_CHECK_PTR(2774, pu8ChipDevNum);
    *pu8ChipDevNum = AO_MAX_DEV_NUM;
    return MI_SUCCESS;
}

void MI_AO_IMPL_InitGlobalData(void)
{
    MI_U8 i;

    g_stModInfo.bModInit = FALSE;
    if (gp_pImplStatus == NULL)
    {
        gp_pImplStatus = CamOsMemAlloc(sizeof(*gp_pImplStatus) * AO_DEV_STATUS_NUM);
        MI_BUG_ON(2793, gp_pImplStatus == NULL);
        CamOsMemset(gp_pImplStatus, 0, sizeof(*gp_pImplStatus) * AO_DEV_STATUS_NUM);
        for (i = 0; i < AO_DEV_STATUS_NUM; i++)
        {
            gp_pImplStatus[i].eDevStatus = E_MI_AO_STATUS_UNINIT;
            CamOsRwsemInit(&gp_pImplStatus[i].stDevStatusLock);
            CamOsRwsemInit(&gp_pImplStatus[i].stDevWriteLock);
            CamOsRwsemInit(&gp_pImplStatus[i].stDevMiscLock);
        }
        for (i = 0; i < AO_MAX_IF_NUM; i++)
        {
            g_aIfInfo[i].eIfStatus    = E_MI_AO_IF_STATUS_UNINIT;
            g_aIfInfo[i].u32AttachMap = 0;
        }
    }
    if (gp_stMiAoModRefDbgOpsParam == NULL)
    {
        gp_stMiAoModRefDbgOpsParam = CamOsMemAlloc(sizeof(*gp_stMiAoModRefDbgOpsParam));
        MI_BUG_ON(2812, gp_stMiAoModRefDbgOpsParam == NULL);
        CamOsMemset(gp_stMiAoModRefDbgOpsParam, 0, sizeof(*gp_stMiAoModRefDbgOpsParam));
        gp_stMiAoModRefDbgOpsParam->pIfImplInfo    = &g_aIfInfo;
        gp_stMiAoModRefDbgOpsParam->pI2sTxConfig   = &g_aI2sTxConfig;
        gp_stMiAoModRefDbgOpsParam->pAudioDebugApi = MHAL_AUDIO_GetAoDebugApi();
    }
    if (gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps == NULL)
    {
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps = CamOsMemAlloc(sizeof(*gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps));
        MI_BUG_ON(2824, gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps == NULL);
        CamOsMemset(gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps, 0, sizeof(*gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps));
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->GetIfIndex          = MI_AO_IMPL_GetIfIndex;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->I2sIfToI2sSet       = MI_AO_IMPL_I2sIfToI2sSet;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->IfToStr             = MI_AO_IMPL_IfToStr;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalGetLeftIfToStr  = MI_AO_IMPL_MhalGetLeftIfToStr;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalGetRightIfToStr = MI_AO_IMPL_MhalGetRightIfToStr;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalGetCurrDataLen  = MI_AO_IMPL_MhalGetCurrDataLen;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalGetDmaStatus    = MI_AO_IMPL_MhalGetDmaStatus;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalDpgaMute        = MI_AO_IMPL_MhalDpgaMute;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalDpgaGain        = MI_AO_IMPL_MhalDpgaGain;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSetIfMute       = MI_AO_IMPL_MhalSetIfMute;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSetIfGain       = MI_AO_IMPL_MhalSetIfGain;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSineGenStart    = MI_AO_IMPL_MhalSineGenStart;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSineGenStop     = MI_AO_IMPL_MhalSineGenStop;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSetChannelMode  = MI_AO_IMPL_MhalSetChannelMode;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSetI2sTxChSwap  = MI_AO_IMPL_MhalSetI2sTxChSwap;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->OpenDumpPcmFile     = MI_AO_IMPL_OpenDumpPcmFile;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->CloseDumpPcmFile    = MI_AO_IMPL_CloseDumpPcmFile;
        gp_stMiAoModRefDbgOpsParam->pDevImplStatus = gp_pImplStatus;
    }
}

void MI_AO_IMPL_DeInitGlobalData(void)
{
    MI_U8 i;

    if (gp_pImplStatus)
    {
        for (i = 0; i < AO_DEV_STATUS_NUM; i++)
        {
            CamOsRwsemDeinit(&gp_pImplStatus[i].stDevStatusLock);
            CamOsRwsemDeinit(&gp_pImplStatus[i].stDevWriteLock);
            CamOsRwsemDeinit(&gp_pImplStatus[i].stDevMiscLock);
        }
        CamOsMemRelease(gp_pImplStatus);
        gp_pImplStatus = NULL;
    }
    if (gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps)
    {
        CamOsMemRelease(gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps);
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps = NULL;
    }
    if (gp_stMiAoModRefDbgOpsParam)
    {
        CamOsMemRelease(gp_stMiAoModRefDbgOpsParam);
        gp_stMiAoModRefDbgOpsParam = NULL;
    }
}

MI_S32 MI_AO_IMPL_GetDevAttr(MI_U16 u16DevId, MI_AO_Attr_t *pstAttr)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(2906, u16DevId);
    AO_CHECK_PTR(2907, pstAttr);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(2916, "The status of MI AO device %d is not openned.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else
    {
        CamOsMemcpy(pstAttr, &pDevImplStatus->stDevAttr, sizeof(*pstAttr));
    }
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Open(MI_U16 u16DevId, MI_AO_Attr_t *pstAttr)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U32                  u32BufSize;

    AO_CHECK_DEV(2942, u16DevId);
    AO_CHECK_PTR(2943, pstAttr);
    AO_CHECK_FORMAT(2944, pstAttr->enFormat);
    AO_CHECK_SOUND_MODE(2945, pstAttr->enSoundMode);
    AO_CHECK_SAMPLE_RATE(2946, pstAttr->enSampleRate);
    AO_CHECK_CHANNEL_MODE(2947, pstAttr->enChannelMode);
    AO_CHECK_CHANNEL_SOUND_MODE(2948, pstAttr->enChannelMode, pstAttr->enSoundMode);
    _MI_AO_IMPL_SetDefalutMixerSampleRate(&pstAttr->enMixerSampleRate);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_UNINIT)
    {
        if (CamOsMemcmp(pstAttr, &pDevImplStatus->stDevAttr, sizeof(*pstAttr)) != 0)
        {
            DBG_ERR(2976, "The status of MI AO device %d is not uninit.\n", u16DevId);
            s32Ret = MI_AO_ERR_NOT_PERM;
            goto exit;
        }
        pDevImplStatus->u8RefCnt++;
        goto exit;
    }
    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        s32Ret = _MI_AO_IMPL_CalculateMmaBufSize(pstAttr, &u32BufSize);
        if (s32Ret != MI_SUCCESS)
        {
            goto exit;
        }
        pDevImplStatus->u32MmaBufSize = u32BufSize;
    }
    pDevImplStatus->stDevAttr = *pstAttr;
    s32Ret                    = _MI_AO_IMPL_RegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2998, "MI AO device %d failed to register dev.\n", u16DevId);
        goto exit;
    }
    DBG_INFO(3003, "MI AO device %d register dev successfully.\n", u16DevId);
    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        s32Ret = _MI_AO_IMPL_AllocMmaBuffer(u16DevId, E_MI_AO_TMP_BUF);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3011, "MI AO device %d failed to alloc tmp buffer.\n", u16DevId);
            goto unregister;
        }
        DBG_INFO(3016, "MI AO device %d alloc tmp buffer successfully.\n", u16DevId);
        s32Ret = _MI_AO_IMPL_AllocMmaBuffer(u16DevId, E_MI_AO_DMA_BUF);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3022, "MI AO device %d failed to alloc dma buffer.\n", u16DevId);
            goto free_tmp;
        }
        DBG_INFO(3027, "MI AO device %d alloc dma buffer successfully.\n", u16DevId);
    }
    s32Ret = _MI_AO_IMPL_OpenDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3034, "MI AO device %d failed to open dma.\n", u16DevId);
        goto close_dma;
    }
    DBG_INFO(3039, "MI AO device %d open dma successfully.\n", u16DevId);
    s32Ret = g_mi_sys_internal_apis.mi_sys_EnableChannel(pDevImplStatus->hDevSysHandle, 0);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3047, "MI AO device %d failed to enable chn.\n", u16DevId);
        goto close_dma;
    }
    pDevImplStatus->eDevStatus          = E_MI_AO_STATUS_OPENED;
    pDevImplStatus->bDumpEnable         = FALSE;
    pDevImplStatus->u64WriteTotalSize   = 0;
    pDevImplStatus->u64WriteTotalFrmCnt = 0;
    pDevImplStatus->bStartDma           = FALSE;
    pDevImplStatus->bXrun               = FALSE;
    pDevImplStatus->u8RefCnt++;
    goto exit;

close_dma:
    _MI_AO_IMPL_CloseDma(u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        goto unregister;
    }
    _MI_AO_IMPL_FreeMmaBuffer(u16DevId, E_MI_AO_DMA_BUF);
free_tmp:
    _MI_AO_IMPL_FreeMmaBuffer(u16DevId, E_MI_AO_TMP_BUF);
unregister:
    _MI_AO_IMPL_UnRegisterDevice(u16DevId);
exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Close(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(3087, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        goto exit;
    }
    pDevImplStatus->u8RefCnt--;
    if (pDevImplStatus->u8RefCnt != 0)
    {
        goto exit;
    }
    s32Ret = _MI_AO_IMPL_StopDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3113, "MI AO device %d failed to stop dma.\n", u16DevId);
    }
    else
    {
        DBG_INFO(3117, "MI AO device %d stop dma successfully.\n", u16DevId);
        pDevImplStatus->bStartDma = FALSE;
    }
    _MI_AO_IMPL_DetachAllIf(u16DevId, pDevImplStatus->enAoIf);
    s32Ret = _MI_AO_IMPL_CloseDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3128, "MI AO device %d failed to close dma.\n", u16DevId);
    }
    else
    {
        DBG_INFO(3132, "MI AO device %d close dma successfully.\n", u16DevId);
    }
    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        s32Ret = _MI_AO_IMPL_FreeMmaBuffer(u16DevId, E_MI_AO_DMA_BUF);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3141, "MI AO device %d failed to free dma buffer.\n", u16DevId);
        }
        else
        {
            DBG_INFO(3145, "MI AO device %d free dma buffer successfully.\n", u16DevId);
        }
        s32Ret = _MI_AO_IMPL_FreeMmaBuffer(u16DevId, E_MI_AO_TMP_BUF);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3152, "MI AO device %d failed to free tmp buffer.\n", u16DevId);
        }
        else
        {
            DBG_INFO(3156, "MI AO device %d free tmp buffer successfully.\n", u16DevId);
        }
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_DisableChannel(pDevImplStatus->hDevSysHandle, 0);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3165, "MI AO device %d failed to disable chn.\n", u16DevId);
    }
    s32Ret = _MI_AO_IMPL_UnRegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3172, "MI AO device %d failed to unregister device.\n", u16DevId);
    }
    else
    {
        DBG_INFO(3176, "MI AO device %d unregister device successfully.\n", u16DevId);
    }
    _MI_AO_IMPL_ClearDeviceImplStatus(pDevImplStatus);
    pDevImplStatus->eDevStatus = E_MI_AO_STATUS_UNINIT;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 _MI_AO_IMPL_SetChannelMode(MI_U16 u16DevId, MI_AO_ChannelMode_e enChannelMode)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus = &gp_pImplStatus[u16DevId];
    MI_S32                  s32Ret;

    AO_CHECK_DEV(3203, u16DevId);
    AO_CHECK_CHANNEL_MODE(3204, enChannelMode);
    AO_CHECK_CHANNEL_SOUND_MODE(3205, enChannelMode, pDevImplStatus->stDevAttr.enSoundMode);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3209, "The status of MI AO device %d is not opened.\n", u16DevId);
        return MI_AO_ERR_NOT_PERM;
    }
    if (AO_IS_PASSTHROUGH_DEV(u16DevId) && pDevImplStatus->enAoIfIsMixing != E_MI_AO_IF_NONE)
    {
        DBG_ERR(3218, "DMA+Passthrough mixing, Passthrough Dev%d does not support the dynamic channel mode setting.\n", u16DevId);
        return MI_AO_ERR_NOT_SUPPORT;
    }
    s32Ret = MI_AO_IMPL_MhalSetChannelMode(u16DevId, enChannelMode);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3227, "MI AO device %d failed to call MI_AO_IMPL_MhalSetChannelMode, Channel Mode[%d].\n", u16DevId, enChannelMode);
        return s32Ret;
    }
    DBG_INFO(3231, "MI AO device %d call MI_AO_IMPL_MhalSetChannelMode successfully, Channel Mode[%d].\n", u16DevId, enChannelMode);
    pDevImplStatus->stDevAttr.enChannelMode = enChannelMode;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_SetChannelMode(MI_U16 u16DevId, MI_AO_ChannelMode_e enChannelMode)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(3253, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    s32Ret = _MI_AO_IMPL_SetChannelMode(u16DevId, enChannelMode);
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_AttachIf(MI_U16 u16DevId, MI_AO_If_e enAoIfs, MI_U32 u32AudioDelay)
{
    MI_BOOL                 abAttachIfs[AO_MAX_IF_NUM] = {0};
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    _MI_AO_DevImplStatus_t *pOtherImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_U16                  i;

    AO_CHECK_DEV(3299, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3309, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    if ((enAoIfs & E_MI_AO_IF_I2S_A) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_A))
    {
        s32Ret = _MI_AO_IMPL_CheckI2sAttrBeforeAttachIf(pDevImplStatus, 0);
        if (s32Ret != MI_SUCCESS)
        {
            goto exit;
        }
    }
    if ((enAoIfs & E_MI_AO_IF_I2S_B) && !(pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_B))
    {
        s32Ret = _MI_AO_IMPL_CheckI2sAttrBeforeAttachIf(pDevImplStatus, 1);
        if (s32Ret != MI_SUCCESS)
        {
            goto exit;
        }
    }
    s32Ret = _MI_AO_IMPL_CheckNewIfsCanAttachToDevice(pDevImplStatus, enAoIfs);
    if (s32Ret != MI_SUCCESS)
    {
        goto exit;
    }
    s32Ret = _MI_AO_IMPL_AttachNewIfs(pDevImplStatus, enAoIfs, abAttachIfs);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_AO_IMPL_DetachNewIfsWhenAttachFailed(u16DevId, abAttachIfs);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        if (!(gp_pImplStatus[0].enAoIf & pDevImplStatus->enAoIf))
        {
            s32Ret = _MI_AO_IMPL_SetChannelMode(u16DevId, pDevImplStatus->stDevAttr.enChannelMode);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3365, "MI AO device %d ChnMode[%d] failed set static channel mode.\n", u16DevId, pDevImplStatus->stDevAttr.enChannelMode);
            }
            else
            {
                DBG_INFO(3370, "MI AO device %d ChnMode[%d] set static channel mode successfully.\n", u16DevId, pDevImplStatus->stDevAttr.enChannelMode);
            }
        }
        else if (pDevImplStatus->stDevAttr.enChannelMode != E_MI_AO_CHANNEL_MODE_STEREO)
        {
            DBG_ERR(3379, "DMA + Passthrough mixer,Passthrough Device channel mode only support:STEREO !\n");
            s32Ret = MI_AO_ERR_NOT_SUPPORT;
            goto exit;
        }
    }
    else if (u16DevId != 0)
    {
        goto exit;
    }
    for (i = 0; i < AO_DEV_STATUS_NUM; i++)
    {
        if (i >= AO_MAX_DEV_NUM && i < MI_AUDIO_PASSTHROUGH_DEV_1)
        {
            continue;
        }
        if (i == u16DevId)
        {
            continue;
        }
        pOtherImplStatus = &gp_pImplStatus[i];
        if (!(pOtherImplStatus->enAoIf & pDevImplStatus->enAoIf))
        {
            continue;
        }
        if (pOtherImplStatus->enAoIf != pDevImplStatus->enAoIf)
        {
            DBG_ERR(3414, "When mixing, both AO devices must attach the same interface.\n");
            s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
            goto exit;
        }
        if (pOtherImplStatus->enAoIf != E_MI_AO_IF_DAC_AB && pOtherImplStatus->enAoIf != E_MI_AO_IF_I2S_A && pOtherImplStatus->enAoIf != E_MI_AO_IF_HDMI_A)
        {
            DBG_ERR(3423, "Currently, only attach one interface to two DMA mixing output interfaces.\n");
            s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
            goto exit;
        }
        if (pDevImplStatus->enAoIf & E_MI_AO_IF_DAC_AB)
        {
            pOtherImplStatus->enAoIfIsMixing |= E_MI_AO_IF_DAC_AB;
            pDevImplStatus->enAoIfIsMixing |= E_MI_AO_IF_DAC_AB;
        }
        if (pDevImplStatus->enAoIf & E_MI_AO_IF_I2S_A)
        {
            pOtherImplStatus->enAoIfIsMixing |= E_MI_AO_IF_I2S_A;
            pDevImplStatus->enAoIfIsMixing |= E_MI_AO_IF_I2S_A;
        }
        if (pDevImplStatus->enAoIf & E_MI_AO_IF_HDMI_A)
        {
            pOtherImplStatus->enAoIfIsMixing |= E_MI_AO_IF_HDMI_A;
            pDevImplStatus->enAoIfIsMixing |= E_MI_AO_IF_HDMI_A;
        }
        break;
    }
    if (!_MI_AO_IMPL_CheckMixerSampleRate(u16DevId, pDevImplStatus->stDevAttr.enMixerSampleRate))
    {
        DBG_ERR(3450, "MI AO device %d failed to check mixer SampleRate[%d].\n", u16DevId, pDevImplStatus->stDevAttr.enMixerSampleRate);
        s32Ret = MI_AO_ERR_NOT_SUPPORT;
    }

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_DetachIf(MI_U16 u16DevId, MI_AO_If_e enAoIfs)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(3479, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3487, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    if (enAoIfs & E_MI_AO_IF_DAC_AB)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_DAC_AB);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3497, "MI AO device %d failed to detach DAC_AB.\n", u16DevId);
        }
        else
        {
            DBG_INFO(3501, "MI AO device %d detach DAC_AB successfully.\n", u16DevId);
        }
    }
    if (enAoIfs & E_MI_AO_IF_DAC_CD)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_DAC_CD);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3510, "MI AO device %d failed to detach DAC_CD.\n", u16DevId);
        }
        else
        {
            DBG_INFO(3514, "MI AO device %d detach DAC_CD successfully.\n", u16DevId);
        }
    }
    if (enAoIfs & E_MI_AO_IF_I2S_A)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_I2S_A);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3523, "MI AO device %d failed to detach I2S_A.\n", u16DevId);
        }
        else
        {
            DBG_INFO(3527, "MI AO device %d detach I2S_A successfully.\n", u16DevId);
        }
    }
    if (enAoIfs & E_MI_AO_IF_I2S_B)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_I2S_B);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3536, "MI AO device %d failed to detach I2S_B.\n", u16DevId);
        }
        else
        {
            DBG_INFO(3540, "MI AO device %d detach I2S_B successfully.\n", u16DevId);
        }
    }
    if (enAoIfs & E_MI_AO_IF_ECHO_A)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_ECHO_A);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3549, "MI AO device %d failed to detach ECHO_A.\n", u16DevId);
        }
        else
        {
            DBG_INFO(3553, "MI AO device %d detach ECHO_A successfully.\n", u16DevId);
        }
    }
    if (enAoIfs & E_MI_AO_IF_HDMI_A)
    {
        s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_HDMI_A);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3562, "MI AO device %d failed to detach HDMI_A.\n", u16DevId);
        }
        else
        {
            DBG_INFO(3566, "MI AO device %d detach HDMI_A successfully.\n", u16DevId);
        }
    }

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_QueryDmaBufferStatus(MI_U16 u16DevId, MI_U32 *pu32DmaBufferSize, MI_U32 *pu32CurrentLen)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_U32                  u32CurrentLen;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(3592, u16DevId);
    AO_CHECK_PTR(3593, pu32DmaBufferSize);
    AO_CHECK_PTR(3594, pu32CurrentLen);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(3608, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    DBG_INFO(3613, "MI_AO_IMPL_MhalGetCurrDataLen dev[%d] len[%p]\n", u16DevId, &u32CurrentLen);
    s32Ret = MI_AO_IMPL_MhalGetCurrDataLen(u16DevId, &u32CurrentLen);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3617, "Dev%d MI_AO_IMPL_MhalGetCurrDataLen failed.\n", u16DevId);
        DBG_ERR(3618, "MI AO device %d failed to call MI_AO_IMPL_MhalGetCurrDataLen.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    DBG_INFO(3623, "MI AO device %d call MI_AO_IMPL_MhalGetCurrDataLen successfully.Dma buffer size[%d], current avail size[%d]\n", u16DevId, pDevImplStatus->stDmaBufInfo.u32BufSize,
             u32CurrentLen);
    *pu32DmaBufferSize = pDevImplStatus->stDmaBufInfo.u32BufSize;
    *pu32CurrentLen    = u32CurrentLen;

exit:
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetDevBuf(MI_U16 u16DevId, MI_PHY *pu64DevBufPhyAddr, MI_U32 *pu32BufferSize)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(3649, u16DevId);
    AO_CHECK_PTR(3650, pu64DevBufPhyAddr);
    AO_CHECK_PTR(3651, pu32BufferSize);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    *pu64DevBufPhyAddr = pDevImplStatus->stTmpBufInfo.u64BufPhyAddr;
    *pu32BufferSize    = pDevImplStatus->stTmpBufInfo.u32BufSize;
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_Write(MI_U16 u16DevId, MI_U32 u32Size)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Dma_e           enAoDma;
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_S32                  s32WriteSize;
    MI_U32                  i;
    MI_U8                   u8Bytes;
    MI_U8                   u8ChnCnt;

    AO_CHECK_DEV(3685, u16DevId);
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
        DBG_ERR(3704, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    pDevImplStatus->u32LastAppWriteSize = u32Size;
    enAoDma                             = _MI_AO_IMPL_MiDevToMhalDev(u16DevId);
    u8Bytes                             = _MI_AO_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    u8ChnCnt                            = _MI_AO_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    if (u32Size > pDevImplStatus->stTmpBufInfo.u32BufSize)
    {
        DBG_ERR(3710, "MI AO device %d, data size[%d] is larger than the buffer[%d].\n", u16DevId, u32Size, pDevImplStatus->stTmpBufInfo.u32BufSize);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    if (u32Size % (u8Bytes * u8ChnCnt) != 0)
    {
        DBG_ERR(3715, "MI AO device %d, amount of data without sample alignment, data size[%d], sample alignment[%d].\n", u16DevId, u32Size, u8Bytes * u8ChnCnt);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    pDevImplStatus->bXrun = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_IsXrun(enAoDma);
    if (pDevImplStatus->bXrun)
    {
        DBG_INFO(3724, "MHAL_AUDIO_AO_PrepareToRestart enAoDma[%d].\n", enAoDma);
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_PrepareToRestart(enAoDma);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3728, "MI AO device %d failed to call MHAL_AUDIO_AO_PrepareToRestart.\n", u16DevId);
            s32Ret = MI_AO_ERR_NOT_SUPPORT;
            goto exit;
        }
        pDevImplStatus->bStartDma = FALSE;
    }
    for (i = 0;; i++)
    {
        DBG_INFO(3737, "MHAL_AUDIO_AO_Write_Data enAoDma[%d] pWrBuffer[%p] u32Size[%d].\n", enAoDma, pDevImplStatus->stTmpBufInfo.pBufVirAddr, u32Size);
        s32WriteSize = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Write_Data(enAoDma, pDevImplStatus->stTmpBufInfo.pBufVirAddr, u32Size);
        if (s32WriteSize > 0)
        {
            break;
        }
        DBG_INFO(3774, "MHAL_AUDIO_AO_PrepareToRestart enAoDma[%d].\n", enAoDma);
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_PrepareToRestart(enAoDma);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3778, "MI AO device %d failed to call MHAL_AUDIO_AO_PrepareToRestart.\n", u16DevId);
            s32Ret = MI_AO_ERR_NOT_SUPPORT;
            goto exit;
        }
        pDevImplStatus->bStartDma = FALSE;
        if (i == AO_MAX_RETRY)
        {
            DBG_ERR(3780, "MI AO device %d failed to write data.\n", u16DevId);
            s32Ret = MI_AO_ERR_BUSY;
            goto exit;
        }
    }
    pDevImplStatus->u64WriteTotalSize += s32WriteSize;
    if (pDevImplStatus->stDevAttr.u32PeriodSize != 0 && pDevImplStatus->u64WriteTotalSize >= u8Bytes * u8ChnCnt * pDevImplStatus->stDevAttr.u32PeriodSize && !pDevImplStatus->bStartDma)
    {
        i = 0;
        do
        {
            s32Ret = _MI_AO_IMPL_StartDma(u16DevId);
        } while (s32Ret != MI_SUCCESS && ++i < AO_MAX_RETRY);
        if (s32Ret != MI_SUCCESS)
        {
            goto exit;
        }
        pDevImplStatus->bXrun     = FALSE;
        pDevImplStatus->bStartDma = TRUE;
        DBG_INFO(3755, "[%s:%d] start DMA%d success.\n", MI_SYS_Proc_FuncName(), 3755, u16DevId);
    }
    if (pDevImplStatus->bDumpEnable)
    {
        _MI_AO_IMPL_DumpPcmData(pDevImplStatus, pDevImplStatus->stTmpBufInfo.pBufVirAddr, u32Size);
    }
    pDevImplStatus->u64WriteTotalFrmCnt++;
    s32Ret = MI_SUCCESS;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevWriteLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Start(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(3807, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3820, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    s32Ret = _MI_AO_IMPL_StartDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        s32Ret                    = MI_AO_ERR_BUSY;
        pDevImplStatus->bStartDma = FALSE;
        goto exit;
    }
    pDevImplStatus->bStartDma = TRUE;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Stop(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(3854, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3867, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    s32Ret = _MI_AO_IMPL_StopDma(u16DevId);
    if (s32Ret == MI_SUCCESS)
    {
        pDevImplStatus->bStartDma = FALSE;
        pDevImplStatus->bPauseDma = FALSE;
    }

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Pause(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(3898, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3911, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    if (pDevImplStatus->bPauseDma == FALSE)
    {
        s32Ret = _MI_AO_IMPL_PauseDma(u16DevId);
        if (s32Ret == MI_SUCCESS)
        {
            pDevImplStatus->bPauseDma = TRUE;
        }
    }

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Resume(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(3936, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3949, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    if (pDevImplStatus->bPauseDma == TRUE)
    {
        s32Ret = _MI_AO_IMPL_ResumeDma(u16DevId);
        if (s32Ret == MI_SUCCESS)
        {
            pDevImplStatus->bPauseDma = FALSE;
        }
    }

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetVolume(MI_U16 u16DevId, MI_S16 s16LeftVolume, MI_S16 s16RightVolume, MI_AO_GainFading_e enFading)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(3986, u16DevId);
    AO_CHECK_GAIN(3987, s16LeftVolume);
    AO_CHECK_GAIN(3988, s16RightVolume);
    AO_CHECK_FADING(3989, enFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(4000, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    DBG_INFO(4005, "MI_AO_IMPL_MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d] enFading[%d].\n", u16DevId, 0, s16LeftVolume, enFading);
    s32Ret = MI_AO_IMPL_MhalDpgaGain(u16DevId, 0, s16LeftVolume, enFading);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4010, "Dev%d MI_AO_IMPL_MhalDpgaGain failed.\n", u16DevId);
        DBG_ERR(4011, "MI AO device %d failed to call MI_AO_IMPL_MhalDpgaGain.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    DBG_INFO(4016, "MI AO device %d call MI_AO_IMPL_MhalDpgaGain successfully.\n", u16DevId);
    pDevImplStatus->astDpgaInfo[0].s16DpgaGain = s16LeftVolume;
    pDevImplStatus->astDpgaInfo[0].enFading    = enFading;
    pDevImplStatus->astDpgaInfo[0].bDpgaMute   = FALSE;
    DBG_INFO(4021, "MI_AO_IMPL_MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d] enFading[%d].\n", u16DevId, 1, s16RightVolume, enFading);
    s32Ret = MI_AO_IMPL_MhalDpgaGain(u16DevId, 1, s16RightVolume, enFading);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4026, "Dev%d MI_AO_IMPL_MhalDpgaGain failed.\n", u16DevId);
        DBG_ERR(4027, "MI AO device %d failed to call MI_AO_IMPL_MhalDpgaGain.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    DBG_INFO(4032, "MI AO device %d call MI_AO_IMPL_MhalDpgaGain successfully.\n", u16DevId);
    pDevImplStatus->astDpgaInfo[1].s16DpgaGain = s16RightVolume;
    pDevImplStatus->astDpgaInfo[1].enFading    = enFading;
    pDevImplStatus->astDpgaInfo[1].bDpgaMute   = FALSE;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevMiscLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetVolume(MI_U16 u16DevId, MI_S16 *ps16LeftVolume, MI_S16 *ps16RightVolume, MI_AO_GainFading_e *penFading)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(4062, u16DevId);
    AO_CHECK_PTR(4063, ps16LeftVolume);
    AO_CHECK_PTR(4064, ps16RightVolume);
    AO_CHECK_PTR(4065, penFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(4075, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    *ps16LeftVolume = pDevImplStatus->astDpgaInfo[0].s16DpgaGain;
    *ps16RightVolume = pDevImplStatus->astDpgaInfo[1].s16DpgaGain;
    *penFading = pDevImplStatus->astDpgaInfo[0].enFading;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevMiscLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetMute(MI_U16 u16DevId, MI_BOOL bLeftMute, MI_BOOL bRightMute, MI_AO_GainFading_e enFading)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(4108, u16DevId);
    AO_CHECK_FADING(4109, enFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(4120, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    DBG_INFO(4125, "MI_AO_IMPL_MhalDpgaMute dev[%d] u8ChId[%d] bEnable[%d] enFading[%d].\n", u16DevId, 0, bLeftMute, enFading);
    s32Ret = MI_AO_IMPL_MhalDpgaMute(u16DevId, 0, bLeftMute, enFading);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4130, "Dev%d MI_AO_IMPL_MhalDpgaMute failed.\n", u16DevId);
        DBG_ERR(4131, "MI AO device %d failed to call MI_AO_IMPL_MhalDpgaMute.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    DBG_INFO(4136, "MI AO device %d call MI_AO_IMPL_MhalDpgaMute successfully.\n", u16DevId);
    pDevImplStatus->astDpgaInfo[0].bDpgaMute = bLeftMute;
    pDevImplStatus->astDpgaInfo[0].enFading  = enFading;
    DBG_INFO(4140, "MI_AO_IMPL_MhalDpgaMute dev[%d] u8ChId[%d] bEnable[%d] enFading[%d].\n", u16DevId, 1, bRightMute, enFading);
    s32Ret = MI_AO_IMPL_MhalDpgaMute(u16DevId, 1, bRightMute, enFading);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4145, "Dev%d MI_AO_IMPL_MhalDpgaMute failed.\n", u16DevId);
        DBG_ERR(4146, "MI AO device %d failed to call MI_AO_IMPL_MhalDpgaMute.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    DBG_INFO(4151, "MI AO device %d call MI_AO_IMPL_MhalDpgaMute successfully.\n", u16DevId);
    pDevImplStatus->astDpgaInfo[1].bDpgaMute = bRightMute;
    pDevImplStatus->astDpgaInfo[1].enFading  = enFading;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevMiscLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetMute(MI_U16 u16DevId, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute, MI_AO_GainFading_e *penFading)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(4180, u16DevId);
    AO_CHECK_PTR(4181, pbLeftMute);
    AO_CHECK_PTR(4182, pbRightMute);
    AO_CHECK_PTR(4183, penFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(4192, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    *pbLeftMute = pDevImplStatus->astDpgaInfo[0].bDpgaMute;
    *pbRightMute = pDevImplStatus->astDpgaInfo[1].bDpgaMute;
    *penFading = pDevImplStatus->astDpgaInfo[0].enFading;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevMiscLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetIfVolume(MI_AO_If_e enAoIf, MI_S16 s16LeftVolume, MI_S16 s16RightVolume)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(4222, enAoIf);
    DBG_INFO(4223, "MI_AO_IMPL_MhalSetIfGain enAoIf[%d] s16IfGain[%d,%d].\n", enAoIf, s16LeftVolume, s16RightVolume);
    if (MI_AO_IMPL_MhalSetIfGain(enAoIf, s16LeftVolume, s16RightVolume) != MI_SUCCESS)
    {
        DBG_ERR(4227, "enAoIf[%d] MI_AO_IMPL_MhalSetIfGain failed.\n", enAoIf);
        DBG_ERR(4228, "MI AO device failed to call MI_AO_IMPL_MhalSetIfGain.\n");
        return MI_AO_ERR_BUSY;
    }
    DBG_INFO(4231, "MI AO device call MI_AO_IMPL_MhalSetIfGain successfully.\n");
    s8IfIdx = MI_AO_IMPL_GetIfIndex(enAoIf);
    if (s8IfIdx == -1)
    {
        DBG_ERR(4235, "MI AO device can not identify this interface[%d].\n", enAoIf);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    g_aIfInfo[s8IfIdx].stGain.s16LeftIfGain  = s16LeftVolume;
    g_aIfInfo[s8IfIdx].stGain.s16RightIfGain = s16RightVolume;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_GetIfVolume(MI_AO_If_e enAoIf, MI_S16 *ps16LeftVolume, MI_S16 *ps16RightVolume)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(4253, enAoIf);
    AO_CHECK_PTR(4254, ps16LeftVolume);
    AO_CHECK_PTR(4255, ps16RightVolume);
    s8IfIdx = MI_AO_IMPL_GetIfIndex(enAoIf);
    if (s8IfIdx == -1)
    {
        DBG_ERR(4260, "MI AO device can not identify this interface[%d].\n", enAoIf);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    *ps16LeftVolume  = g_aIfInfo[s8IfIdx].stGain.s16LeftIfGain;
    *ps16RightVolume = g_aIfInfo[s8IfIdx].stGain.s16RightIfGain;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_SetIfMute(MI_AO_If_e enAoIf, MI_BOOL bLeftMute, MI_BOOL bRightMute)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(4283, enAoIf);
    DBG_INFO(4284, "MI_AO_IMPL_MhalSetIfMute enAoIf[%d] bEnable[%d,%d].\n", enAoIf, bLeftMute, bRightMute);
    if (MI_AO_IMPL_MhalSetIfMute(enAoIf, bLeftMute, bRightMute) != MI_SUCCESS)
    {
        DBG_ERR(4288, "enAoIf[%d] MI_AO_IMPL_MhalSetIfMute failed.\n", enAoIf);
        DBG_ERR(4289, "MI AO device failed to call MI_AO_IMPL_MhalSetIfMute.\n");
        return MI_AO_ERR_BUSY;
    }
    DBG_INFO(4292, "MI AO device call MI_AO_IMPL_MhalSetIfMute successfully.\n");
    s8IfIdx = MI_AO_IMPL_GetIfIndex(enAoIf);
    if (s8IfIdx == -1)
    {
        DBG_ERR(4296, "MI AO device can not identify this interface[%d].\n", enAoIf);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    g_aIfInfo[s8IfIdx].stMute.bLeftMute  = bLeftMute;
    g_aIfInfo[s8IfIdx].stMute.bRightMute = bRightMute;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_GetIfMute(MI_AO_If_e enAoIf, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(4308, enAoIf);
    AO_CHECK_PTR(4309, pbLeftMute);
    AO_CHECK_PTR(4310, pbRightMute);
    s8IfIdx = MI_AO_IMPL_GetIfIndex(enAoIf);
    if (s8IfIdx == -1)
    {
        DBG_ERR(4312, "MI AO device can not identify this interface[%d].\n", enAoIf);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    *pbLeftMute  = g_aIfInfo[s8IfIdx].stMute.bLeftMute;
    *pbRightMute = g_aIfInfo[s8IfIdx].stMute.bRightMute;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_SetI2sConfig(MI_AO_If_e enAoIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MHAL_AUDIO_I2sCfg_t stI2sCfg;
    MHAL_AO_IF_e        enLeftIf;
    MHAL_AO_IF_e        enRightIf;
    MI_S32              s32I2sSet;
    char                szIf[32];

    AO_CHECK_IF(4333, enAoIf);
    AO_CHECK_I2S_IF(4334, enAoIf);
    AO_CHECK_PTR(4335, pstConfig);
    AO_CHECK_I2S_SAMPLE_RATE(4336, pstConfig->enSampleRate);
    AO_CHECK_I2S_MODE(4337, pstConfig->enMode);
    AO_CHECK_I2S_SLOTS(4354, pstConfig);
    AO_CHECK_I2S_BITWIDTH(4369, pstConfig->enBitWidth);
    AO_CHECK_I2S_MCLK(4370, pstConfig->enMclk);
    s32I2sSet = MI_AO_IMPL_I2sIfToI2sSet(enAoIf);
    if (pstConfig->enMode <= E_MI_AUDIO_I2S_MODE_I2S_SLAVE)
    {
        pstConfig->u32TdmSlots = 2;
    }
    if (g_au8I2sTxRefCnt[s32I2sSet])
    {
        if (CamOsMemcmp(pstConfig, &g_aI2sTxConfig[s32I2sSet].stExteCfg, sizeof(*pstConfig)) != 0)
        {
            DBG_ERR(4377, "MI_AO I2S TX %c in use.\n", 'A' + s32I2sSet);
            return MI_AO_ERR_BUSY;
        }
        return MI_SUCCESS;
    }
    _MI_AO_IMPL_GetMhalIfsFromMiIf(enAoIf, &enLeftIf, &enRightIf);
    CamOsMemset(&stI2sCfg, 0, sizeof(stI2sCfg));
    stI2sCfg.enMode      = _MI_AO_IMPL_MiI2sModeToMhalI2sMode(pstConfig->enMode);
    stI2sCfg.enWidth     = _MI_AO_IMPL_MiI2sBitWidthToMhalI2sBitWidth(pstConfig->enBitWidth);
    stI2sCfg.enFmt       = _MI_AO_IMPL_MiI2sFormatToMhalI2sFormat(pstConfig->enFormat);
    stI2sCfg.enRate      = _MI_AO_IMPL_MiSampleRateToMhalSampleRate(pstConfig->enSampleRate);
    stI2sCfg.enMck       = _MI_AO_IMPL_MiI2sMclkToMhalI2sMclk(pstConfig->enMclk);
    stI2sCfg.en4WireMode = pstConfig->bSyncClock ? E_MHAL_AUDIO_4WIRE_OFF : E_MHAL_AUDIO_4WIRE_ON;
    stI2sCfg.u16Channels = pstConfig->u32TdmSlots;
    DBG_INFO(4402, "MHAL_AUDIO_AO_If_Setting enAoIf[%d] enMode[%d] enWidth[%d] enFmt[%d] enRate[%d]    enMck[%d] en4WireMode[%d] u16Channels[%d].\n", enLeftIf, stI2sCfg.enMode, stI2sCfg.enWidth,
             stI2sCfg.enFmt, stI2sCfg.enRate, stI2sCfg.enMck, stI2sCfg.en4WireMode, stI2sCfg.u16Channels);
    stI2sCfg.bDetailNeed = g_aI2sTxConfig[s32I2sSet].stInteCfg.bDetailNeed;
    stI2sCfg.bWsFmt      = g_aI2sTxConfig[s32I2sSet].stInteCfg.bWsFmt;
    stI2sCfg.bWsInv      = g_aI2sTxConfig[s32I2sSet].stInteCfg.bWsInv;
    stI2sCfg.nWsWidth    = g_aI2sTxConfig[s32I2sSet].stInteCfg.u8WsWidth;
    stI2sCfg.bBckInv     = g_aI2sTxConfig[s32I2sSet].stInteCfg.bBckInv;
    stI2sCfg.nShortFF    = g_aI2sTxConfig[s32I2sSet].stInteCfg.u8ShortFF;
    DBG_INFO(4415, "MHAL_AUDIO_AO_If_Setting enAoIf[%d] bDetailNeed[%d] bWsFmt[%d] bWsInv[%d] nWsWidth[%d] bBckInv[%d] nShortFF[%d].\n", enLeftIf, stI2sCfg.bDetailNeed, stI2sCfg.bWsFmt,
             stI2sCfg.bWsInv, stI2sCfg.nWsWidth, stI2sCfg.bBckInv, stI2sCfg.nShortFF);
    if (MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_If_Setting(enLeftIf, &stI2sCfg) != MI_SUCCESS)
    {
        CamOsMemset(szIf, 0, sizeof(szIf));
        MI_AO_IMPL_IfToStr(enAoIf, szIf, sizeof(szIf));
        DBG_ERR(4430, "MI AO failed to set config to %s.\n", szIf);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    g_aI2sTxConfig[s32I2sSet].stExteCfg = *pstConfig;
    _MI_AO_IMPL_UpdateIfStatus(enAoIf, E_MI_AO_IF_STATUS_CONFIGURED);
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_GetI2sConfig(MI_AO_If_e enAoIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32 s32I2sSet;

    AO_CHECK_IF(4446, enAoIf);
    AO_CHECK_I2S_IF(4447, enAoIf);
    AO_CHECK_PTR(4448, pstConfig);
    s32I2sSet  = MI_AO_IMPL_I2sIfToI2sSet(enAoIf);
    *pstConfig = g_aI2sTxConfig[s32I2sSet].stExteCfg;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_AdjustSpeed(MI_U16 u16DevId, MI_S32 s32Speed)
{
    AO_CHECK_DEV(4463, u16DevId);
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_GetLatency(MI_U16 u16DevId, MI_U32 *pu32Latency)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(4478, u16DevId);
    AO_CHECK_PTR(4479, pu32Latency);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(4484, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
    }
    else
    {
        *pu32Latency = pDevImplStatus->stDevAttr.u32PeriodSize * 1000 / pDevImplStatus->stDevAttr.enSampleRate;
    }
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_OpenWithCfgFile(MI_U16 u16DevId, MI_U8 *pu8Path)
{
    MI_AO_Attr_t             stAttr       = {0};
    MI_AO_If_e               enAoIfs      = E_MI_AO_IF_NONE;
    MI_AUDIO_I2sConfig_t     stI2sConfig  = {0};
    _MI_AO_UserCfgMiscInfo_t stMiscInfo;
    cJSON                   *pRootObj;
    MI_S32                   s32I2sRet;
    MI_S32                   s32Ret;

    AO_CHECK_DEV(4509, u16DevId);
    AO_CHECK_PTR(4510, pu8Path);
    pRootObj = mi_common_CjsonLoad(pu8Path);
    if (pRootObj == NULL)
    {
        DBG_ERR(4519, "MI AO device %d failed to load config file[%s].\n", u16DevId, pu8Path);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    s32Ret = _MI_AO_IMPL_ParseDevAttrFromCfgFile(pRootObj, &stAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4527, "MI AO device %d failed to parse device attr from config file[%s].\n", u16DevId, pu8Path);
        goto exit;
    }
    DBG_INFO(4531, "Dev%d enFormat[%d] enSoundMode[%d] enSampleRate[%d] u32PeriodSize[%d] enChannelMode[%d]                    enMixerSampleRate[%d].\n", u16DevId, stAttr.enFormat,
             stAttr.enSoundMode, stAttr.enSampleRate, stAttr.u32PeriodSize, stAttr.enChannelMode, stAttr.enMixerSampleRate);
    if (_MI_AO_IMPL_ParseIfFromCfgFile(pRootObj, &enAoIfs) != MI_SUCCESS)
    {
        DBG_ERR(4541, "MI AO device %d failed to find \"DEV:enAoIfs\" in config file[%s].\n", u16DevId, pu8Path);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    if (!_MI_AO_IMPL_CheckIfsAttachToDeviceWithDeviceSampleRate(u16DevId, &stAttr, enAoIfs))
    {
        DBG_ERR(4548, "MI AO device %d can not attach interfaces[%d].\n", u16DevId, enAoIfs);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    s32I2sRet = _MI_AO_IMPL_ParseI2sTxAttrFromCfgFile(pRootObj, 0, &stI2sConfig);
    CamOsMemset(&stMiscInfo, 0, sizeof(stMiscInfo));
    if (_MI_AO_IMPL_ParseUserMiscInfoFromCfgFile(pRootObj, &stMiscInfo) != MI_SUCCESS)
    {
        DBG_ERR(4569, "MI AO device %d failed to parser \"MISC:xxx\" in config file[%s].\n", u16DevId, pu8Path);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    CamOsMemcpy(&gp_pImplStatus[u16DevId].stUserCfgMiscInfo, &stMiscInfo, sizeof(stMiscInfo));
    s32Ret = MI_AO_IMPL_Open(u16DevId, &stAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4581, "MI AO device %d failed to open device.\n", u16DevId);
        goto exit;
    }
    if (enAoIfs & E_MI_AO_IF_I2S_A)
    {
        if (s32I2sRet != MI_SUCCESS)
        {
            DBG_ERR(4620, "MI AO I2S TX %d attr Check failure.\n", 0);
            MI_AO_IMPL_Close(u16DevId);
            s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
            goto exit;
        }
        DBG_INFO(4604, "Dev%d I2sTx[%d] enMode[%d] enBitWidth[%d] enFormat[%d] enSampleRate[%d]                     enMclk[%d] bSyncClock[%d] u32TdmSlots[%d].\n", u16DevId, 0, stI2sConfig.enMode,
                 stI2sConfig.enBitWidth, stI2sConfig.enFormat, stI2sConfig.enSampleRate, stI2sConfig.enMclk, stI2sConfig.bSyncClock, stI2sConfig.u32TdmSlots);
        s32Ret = MI_AO_IMPL_SetI2sConfig(E_MI_AO_IF_I2S_A, &stI2sConfig);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(4614, "MI AO device %d failed to set I2s config to interface %d.\n", u16DevId, E_MI_AO_IF_I2S_A);
            MI_AO_IMPL_Close(u16DevId);
            goto exit;
        }
    }
    s32Ret = MI_AO_IMPL_AttachIf(u16DevId, enAoIfs, 0);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4630, "MI AO device %d failed to attach if.\n", u16DevId);
        MI_AO_IMPL_Close(u16DevId);
    }

exit:
    mi_common_CjsonDelete(pRootObj);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Dup(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(4658, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(4671, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_INIT;
    }
    else
    {
        pDevImplStatus->u8RefCnt++;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}
