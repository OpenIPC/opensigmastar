#include "cjson.h"
#include "mi_common_cjson.h"
#include "mi_common_modparam.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mhal_audio.h"
#include "mhal_audio_common.h"
#include "mhal_audio_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_aio_datatype.h"
#include "mi_ao_common.h"
#include "mi_ao_datatype.h"
#include "mi_ao_impl.h"
#include "mi_ao_impl_datatype.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_module_define.h"

#define AO_MAX_DEV_NUM     1
#define AO_DEV_STATUS_NUM  (MI_AUDIO_PASSTHROUGH_DEV_2 + 1)
#define AO_MAX_IF_NUM      7
#define AO_MAX_I2S_TX_NUM  1
#define AO_I2S_SET_NUM     3
#define AO_FILE_PATH_LEN   128
#define AO_FILE_OPEN_FLAGS (CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_TRUNC)
#define AO_MIN_DPGA_GAIN   (-127)
#define AO_MAX_DPGA_GAIN   128
#define AO_PERIOD_CNT      4
#define AO_MAX_BUF_SIZE    (256 * 1024)
#define AO_DMA_ALIGN       32
#define AO_MAX_RETRY       3

#define AO_IS_PASSTHROUGH_DEV(dev) ((dev) >= MI_AUDIO_PASSTHROUGH_DEV_1 && (dev) <= MI_AUDIO_PASSTHROUGH_DEV_2)
#define AO_IS_VALID_IF(aoIf)                                                                                 \
    ((aoIf) != E_MI_AO_IF_NONE                                                                               \
     && ((aoIf) == E_MI_AO_IF_DAC_AB || (aoIf) == E_MI_AO_IF_DAC_CD || (aoIf) == E_MI_AO_IF_I2S_A            \
         || (aoIf) == E_MI_AO_IF_I2S_A_SRC || (aoIf) == E_MI_AO_IF_I2S_B_SRC || (aoIf) == E_MI_AO_IF_I2S_C_SRC \
         || (aoIf) == E_MI_AO_IF_I2S_B || (aoIf) == E_MI_AO_IF_I2S_C || (aoIf) == E_MI_AO_IF_ECHO_A          \
         || (aoIf) == E_MI_AO_IF_HDMI_A))

#define AO_CHECK_DEV(line, dev)                                                                                            \
    do                                                                                                                     \
    {                                                                                                                      \
        if ((dev) >= AO_MAX_DEV_NUM && !AO_IS_PASSTHROUGH_DEV(dev))                                                        \
        {                                                                                                                  \
            DBG_ERR(line, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", __func__, line, dev, \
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
            DBG_ERR(line, "[%s:%d] invalid interface[%d].\n", __func__, line, aoIf); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                        \
        }                                                                                          \
    } while (0)

#define AO_CHECK_I2S_IF(line, aoIf)                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if ((aoIf) == E_MI_AO_IF_I2S_A || (aoIf) == E_MI_AO_IF_I2S_B || (aoIf) == E_MI_AO_IF_I2S_C)                    \
        {                                                                                                              \
            MI_S32 s32I2sTxSetId = MI_AO_COMMON_I2sIfToI2sSet(aoIf);                                                   \
            if (s32I2sTxSetId == -1 || s32I2sTxSetId >= AO_MAX_I2S_TX_NUM)                                             \
            {                                                                                                          \
                DBG_ERR(line, "[%s:%d] invalid i2s interface[%d].\n", __func__, line, aoIf);             \
                return MI_AO_ERR_ILLEGAL_PARAM;                                                                        \
            }                                                                                                          \
        }                                                                                                              \
        else                                                                                                           \
        {                                                                                                              \
            DBG_ERR(line, "[%s:%d] invalid i2s interface[%d].\n", __func__, line, aoIf);                 \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                                            \
        }                                                                                                              \
    } while (0)

#define AO_CHECK_FORMAT(line, val)                                                             \
    do                                                                                         \
    {                                                                                          \
        if ((val) < E_MI_AUDIO_FORMAT_PCM_S16_LE || (val) >= E_MI_AUDIO_FORMAT_MAX)                                             \
        {                                                                                      \
            DBG_ERR(line, "[%s:%d] invalid format[%d].\n", __func__, line, val); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                    \
        }                                                                                      \
    } while (0)

#define AO_CHECK_SOUND_MODE(line, val)                                                             \
    do                                                                                             \
    {                                                                                              \
        if ((val) != E_MI_AUDIO_SOUND_MODE_MONO && (val) != E_MI_AUDIO_SOUND_MODE_STEREO && (val) != E_MI_AUDIO_SOUND_MODE_4CH && (val) != E_MI_AUDIO_SOUND_MODE_6CH && (val) != E_MI_AUDIO_SOUND_MODE_8CH)          \
        {                                                                                          \
            DBG_ERR(line, "[%s:%d] invalid sound mode[%d].\n", __func__, line, val); \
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
            DBG_ERR(line, "[%s:%d] invalid channel mode[%d].\n", __func__, line, val); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                          \
        }                                                                                            \
    } while (0)

#define AO_CHECK_CHANNEL_SOUND_MODE(line, chnMode, soundMode)                                                                   \
    do                                                                                                                          \
    {                                                                                                                           \
        if ((soundMode) == E_MI_AUDIO_SOUND_MODE_MONO                                                                           \
            && ((chnMode) == E_MI_AO_CHANNEL_MODE_STEREO || (chnMode) == E_MI_AO_CHANNEL_MODE_DOUBLE_LEFT                       \
                || (chnMode) == E_MI_AO_CHANNEL_MODE_DOUBLE_RIGHT || (chnMode) == E_MI_AO_CHANNEL_MODE_EXCHANGE))               \
        {                                                                                                                       \
            DBG_ERR(line, "[%s:%d] Channel mode[%d] and sound mode[%d] does not match.\n", __func__, line, chnMode, \
                    soundMode);                                                                                                 \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                                                     \
        }                                                                                                                       \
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
                    __func__, line, val);                         \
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
        if ((val) != E_MI_AUDIO_BIT_WIDTH_16)                                                       \
        {                                                                                           \
            DBG_ERR(line, "[%s:%d] invalid I2s bit width enum value[%d], only support 16bit.\n",    \
                    __func__, line, val);                                             \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                         \
        }                                                                                           \
    } while (0)

#define AO_CHECK_I2S_MCLK(line, val)                                                                                 \
    do                                                                                                               \
    {                                                                                                                \
        if ((val) > E_MI_AUDIO_I2S_MCLK_48M)                                                                         \
        {                                                                                                            \
            DBG_ERR(line, "[%s:%d] invalid I2s mclk enum value[%d].\n", __func__, line, val);          \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                                          \
        }                                                                                                            \
    } while (0)

#define AO_CHECK_GAIN(line, val)                                                                  \
    do                                                                                            \
    {                                                                                             \
        if ((val) < AO_MIN_DPGA_GAIN || (val) > AO_MAX_DPGA_GAIN)                                 \
        {                                                                                         \
            DBG_ERR(line, "[%s:%d] invalid dpga gain[%d].\n", __func__, line, val); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                       \
        }                                                                                         \
    } while (0)

#define AO_CHECK_FADING(line, val)                                                                       \
    do                                                                                                   \
    {                                                                                                    \
        if ((val) > E_MI_AO_GAIN_FADING_64_SAMPLE)                                                       \
        {                                                                                                \
            DBG_ERR(line, "[%s:%d] invalid dpga gain fading[%d].\n", __func__, line, val); \
            return MI_AO_ERR_ILLEGAL_PARAM;                                                              \
        }                                                                                                \
    } while (0)

static MI_AO_If_e  enDev0SupportIfs[]           = {E_MI_AO_IF_ECHO_A, E_MI_AO_IF_I2S_A, E_MI_AO_IF_DAC_AB};
static MI_AO_If_e  enPassthroughDev1SupportIfs[] = {E_MI_AO_IF_DAC_AB, E_MI_AO_IF_I2S_A};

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
static MI_AUDIO_SampleRate_e aHdmiSupportSampleRate[] = {
    E_MI_AUDIO_SAMPLE_RATE_32000,
    E_MI_AUDIO_SAMPLE_RATE_48000,
};
static MI_AUDIO_SampleRate_e aI2sSupportSampleRate[] = {
    E_MI_AUDIO_SAMPLE_RATE_8000,
    E_MI_AUDIO_SAMPLE_RATE_16000,
    E_MI_AUDIO_SAMPLE_RATE_32000,
    E_MI_AUDIO_SAMPLE_RATE_48000,
};

static int              g_dmaBufferSize;
static _MI_AO_ModInfo_t g_stModInfo;

_MI_AO_DevImplStatus_t  *gp_pImplStatus;
_MI_AO_IfInfo_t          g_aIfInfo[AO_MAX_IF_NUM];
_MI_AUDIO_I2sInfo_t      g_aI2sTxConfig[AO_I2S_SET_NUM];
MI_U8                    g_au8I2sTxRefCnt[AO_I2S_SET_NUM];
_MI_AO_ModRefOpsParam_t *gp_stMiAoModRefDbgOpsParam;

CamProcEntry_t *MI_DEVICE_GetSelfDir_ao(void);

static MI_S32 _MI_AO_IMPL_OpenDma(MI_U16 u16DevId);
static MI_S32 _MI_AO_IMPL_StopDma(MI_U16 u16DevId);
static MI_S32 _MI_AO_IMPL_CloseDma(MI_U16 u16DevId);

static MI_U8 _MI_AO_IMPL_WillDeviceAttachANewInterface(MI_AO_If_e enNewIfs, MHAL_AO_IF_e enAttachedIfs, MI_AO_If_e enAoIf)
{
    int i;

    for (i = 0; i < sizeof(enDev0SupportIfs) / sizeof(enDev0SupportIfs[0]); i++)
    {
        if (enDev0SupportIfs[i] == enAoIf)
        {
            return (enNewIfs & enAoIf) && !(enAttachedIfs & enAoIf);
        }
    }
    return FALSE;
}

static MI_U16 _MI_AO_IMPL_GetDevFromDevImplStatus(_MI_AO_DevImplStatus_t *pDevImplStatus)
{
    MI_U16  u16DevId;
    MI_BOOL bFindDev = FALSE;

    for (u16DevId = 0; u16DevId < AO_DEV_STATUS_NUM; u16DevId++)
    {
        if (u16DevId >= AO_MAX_DEV_NUM && u16DevId < MI_AUDIO_PASSTHROUGH_DEV_1)
        {
            continue;
        }
        if (pDevImplStatus == &gp_pImplStatus[u16DevId])
        {
            bFindDev = TRUE;
            break;
        }
    }
    if (bFindDev == FALSE)
    {
        MI_SYS_PROC_BugOn(104);
        u16DevId = 0;
    }
    return u16DevId;
}

static MI_U32 _MI_AO_IMPL_FormatToBytes(MI_AUDIO_Format_e enFormat)
{
    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
            return 2;
        case E_MI_AUDIO_FORMAT_PCM_S24_LE:
            return 3;
        case E_MI_AUDIO_FORMAT_PCM_S32_LE:
            return 4;
        default:
            MI_SYS_PROC_BugOn(126);
            return 2;
    }
}

static MI_U32 _MI_AO_IMPL_SoundModeToChannelCount(MI_AUDIO_SoundMode_e enSoundMode)
{
    MI_U32 u32ChnCnt;

    if (enSoundMode != E_MI_AUDIO_SOUND_MODE_MONO && enSoundMode != E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        MI_SYS_PROC_BugOn(143);
    }
    switch (enSoundMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
            u32ChnCnt = 1;
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            u32ChnCnt = 2;
            break;
        default:
            u32ChnCnt = 1;
            break;
    }
    return u32ChnCnt;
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
            break;
    }
}

static MI_S32 _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode(MI_U16 u16DevId, MI_AO_If_e enAoIf, MHAL_AO_IF_e *penMhalLeftIf, MHAL_AO_IF_e *penMhalRightIf)
{
    AO_CHECK_DEV(817, u16DevId);
    AO_CHECK_IF(818, enAoIf);
    _MI_AO_IMPL_GetMhalLRIf(enAoIf, penMhalLeftIf, penMhalRightIf);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_UpdateIfStatus(MI_AO_If_e enAoIf, _MI_AO_IMPL_IfStatus_e eIfStatus)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(870, enAoIf);
    s8IfIdx = MI_AO_COMMON_GetIfIndex(enAoIf);
    if (s8IfIdx < 0)
    {
        DBG_ERR(874, "This interface[%d] is not support !\n", enAoIf);
        return MI_AO_ERR_NOT_SUPPORT;
    }
    g_aIfInfo[s8IfIdx].eIfStatus = eIfStatus;
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_UpdateIfAttachStatus(MI_U16 u16DevId, MI_AO_If_e enAoIf, MI_BOOL bAttached)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(885, enAoIf);
    s8IfIdx = MI_AO_COMMON_GetIfIndex(enAoIf);
    if (s8IfIdx < 0)
    {
        DBG_ERR(889, "This interface[%d] is not support !\n", enAoIf);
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

static MI_S32 _MI_AO_IMPL_OpenDumpPcmFile(_MI_AO_DevImplStatus_t *pDevImplStatus, char *dumpPath)
{
    char       nameOfDumpFile[AO_FILE_PATH_LEN] = {0};
    char       soundModeStr[16]                 = {0};
    MI_U32     u32DevId;
    CamFsRet_e eCamFsRet;

    AO_CHECK_PTR(921, pDevImplStatus);
    AO_CHECK_PTR(922, dumpPath);
    u32DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if (pDevImplStatus->stDevAttr.enSoundMode == E_MI_AUDIO_SOUND_MODE_MONO)
    {
        CamOsStrncpy(soundModeStr, "Mono", CamOsStrlen("Mono") + 1);
    }
    else if (pDevImplStatus->stDevAttr.enSoundMode == E_MI_AUDIO_SOUND_MODE_STEREO)
    {
        CamOsStrncpy(soundModeStr, "Stereo", CamOsStrlen("Stereo") + 1);
    }
    if (dumpPath[CamOsStrlen(dumpPath) - 1] == '/')
    {
        CamOsSnprintf(nameOfDumpFile, sizeof(nameOfDumpFile) - 1, "%sDev%d_%s_%d.pcm", dumpPath, u32DevId, soundModeStr, pDevImplStatus->stDevAttr.enSampleRate);
    }
    else
    {
        CamOsSnprintf(nameOfDumpFile, sizeof(nameOfDumpFile) - 1, "%s/Dev%d_%s_%d.pcm", dumpPath, u32DevId, soundModeStr, pDevImplStatus->stDevAttr.enSampleRate);
    }
    eCamFsRet = CamFsOpen(&pDevImplStatus->stDumpFile, nameOfDumpFile, AO_FILE_OPEN_FLAGS, 0644);
    if (eCamFsRet != CAM_FS_OK)
    {
        return MI_AO_ERR_BUSY;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_CloseDumpPcmFile(_MI_AO_DevImplStatus_t *pDevImplStatus)
{
    AO_CHECK_PTR(965, pDevImplStatus);
    CamFsClose(pDevImplStatus->stDumpFile);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_DumpPcmData(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    MI_BUG_ON(983, pDevImplStatus == NULL);
    MI_BUG_ON(984, ps16Buf == NULL);
    MI_BUG_ON(985, u32Len == 0);
    _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    CamFsWrite(pDevImplStatus->stDumpFile, ps16Buf, u32Len);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_MhalAdjustSampleRate(MI_U16 u16DevId, MI_S32 s32SampleRateOffset, MI_U8 u8PowerThr)
{
    MHAL_AO_Dma_e enMhalAoDma;

    enMhalAoDma = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    return MHAL_AUDIO_GetInternalApi()->pMhal_AUDIO_Ao_Adjust_Rate(enMhalAoDma, s32SampleRateOffset, u8PowerThr);
}

static MI_S32 _MI_AO_IMPL_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_U16                  u16DevId, i;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret;

    pDevImplStatus = pUsrData;
    u16DevId       = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_UNINIT)
    {
        for (i = 0; i < AO_I2S_SET_NUM; i++)
        {
            if (g_au8I2sTxRefCnt[i])
            {
                g_au8I2sTxRefCnt[i] = 0;
            }
        }
        s32Ret = _MI_AO_IMPL_StopDma(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1042, "MI AO device %d failed to stop dma.\n", u16DevId);
        }
        else
        {
            DBG_INFO(1046, "MI AO device %d stop dma successfully.\n", u16DevId);
            pDevImplStatus->bStartDma = FALSE;
        }
        s32Ret = _MI_AO_IMPL_CloseDma(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1054, "MI AO device %d failed to close dma.\n", u16DevId);
        }
        else
        {
            DBG_INFO(1058, "MI AO device %d close dma successfully.\n", u16DevId);
        }
    }
    MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_Suspend();
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_U16                  u16DevId;
    MI_S32                  s32Ret;
    MI_AO_If_e              enAoIf;
    MI_AO_If_e              enAoIfs;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    pDevImplStatus = pUsrData;
    u16DevId       = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_Resume();
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        return MI_SUCCESS;
    }
    s32Ret = _MI_AO_IMPL_OpenDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1090, "MI AO device %d failed to open dma.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1094, "MI AO device %d open dma successfully.\n", u16DevId);
    pDevImplStatus->bStartDma         = FALSE;
    pDevImplStatus->bPauseDma         = FALSE;
    pDevImplStatus->u64WriteTotalSize = 0;
    enAoIfs                           = pDevImplStatus->enAoIf;
    if (enAoIfs & (E_MI_AO_IF_I2S_A | E_MI_AO_IF_I2S_A_SRC))
    {
        MI_AO_IMPL_SetI2sConfig(E_MI_AO_IF_I2S_A, &g_aI2sTxConfig[0].stExteCfg);
    }
    for (enAoIf = E_MI_AO_IF_DAC_AB; enAoIf < E_MI_AO_IF_MAX; enAoIf <<= 1)
    {
        if (enAoIfs & enAoIf)
        {
            pDevImplStatus->enAoIf &= ~enAoIf;
            s32Ret = MI_AO_IMPL_AttachIf(u16DevId, enAoIf, 0);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1110, "MI AO device %d failed to attach interface %x again.\n", u16DevId, enAoIf);
            }
        }
    }
    if (pDevImplStatus->astDpgaInfo[0].bDpgaMute || pDevImplStatus->astDpgaInfo[1].bDpgaMute)
    {
        MI_AO_IMPL_SetMute(u16DevId, pDevImplStatus->astDpgaInfo[0].bDpgaMute, pDevImplStatus->astDpgaInfo[1].bDpgaMute, pDevImplStatus->astDpgaInfo[0].enFading);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_RegisterDevice(MI_U16 u16DevId)
{
    mi_sys_ModuleDevInfo_t *pstModuleDevInfo;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_SYS_DRV_HANDLE       hDevSysHandle;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(1137, u16DevId);
    pstModuleDevInfo = CamOsMemAlloc(sizeof(*pstModuleDevInfo));
    if (pstModuleDevInfo == NULL)
    {
        DBG_ERR(1142, "MI AO device %d failed to alloc memory for mi_sys_ModuleDevInfo_t.\n", u16DevId);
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
    MI_BUG_ON(1159, gp_stMiAoModRefDbgOpsParam == NULL);
    MI_BUG_ON(1160, gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps == NULL);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    hDevSysHandle  = g_miSysInternalApis.mi_sys_RegisterDev(pstModuleDevInfo, pDevImplStatus, gp_stMiAoModRefDbgOpsParam, MI_DEVICE_GetSelfDir_ao());
    if (hDevSysHandle == NULL)
    {
        DBG_ERR(1172, "MI AO device %d failed to register dev.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOMEM;
    }
    else
    {
        pDevImplStatus->hDevSysHandle = hDevSysHandle;
    }
    CamOsMemRelease(pstModuleDevInfo);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_UnRegisterDevice(MI_U16 u16DevId)
{
    MI_S32 s32Ret;

    AO_CHECK_DEV(1199, u16DevId);
    s32Ret = g_miSysInternalApis.mi_sys_UnRegisterDev(gp_pImplStatus[u16DevId].hDevSysHandle);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1205, "MI AO device %d failed to unregister dev.\n", u16DevId);
    }
    return s32Ret;
}

static MI_BOOL _MI_AO_IMPL_AllDeviceIsClosed(void)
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
            DBG_INFO(1241, "MI_AO call MHAL_AUDIO_Init successfully.\n");
        }
        else
        {
            DBG_ERR(1245, "MI_AO failed to call MHAL_AUDIO_Init.\n");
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
        g_stModInfo.bModInit = FALSE;
        if (s32Ret == MI_SUCCESS)
        {
            DBG_INFO(1267, "MI_AO call MHAL_AUDIO_DeInit successfully.\n");
        }
        else
        {
            DBG_ERR(1271, "MI_AO call failed to call MHAL_AUDIO_DeInit.\n");
        }
    }
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_CalculateMmaBufSize(MI_AO_Attr_t *pstAttr, MI_U32 *pu32BufSize)
{
    MI_U8  u8FormatBytes;
    MI_U8  u8ChnCntOfSoundMode;
    MI_U32 u32PeroidSizeOfApp;
    MI_U32 u32DmaBufferSize;

    AO_CHECK_PTR(1290, pstAttr);
    u8FormatBytes       = _MI_AO_IMPL_FormatToBytes(pstAttr->enFormat);
    u8ChnCntOfSoundMode = _MI_AO_IMPL_SoundModeToChannelCount(pstAttr->enSoundMode);
    if (pstAttr->u32PeriodSize == 0)
    {
        *pu32BufSize = AO_MAX_BUF_SIZE;
        return MI_SUCCESS;
    }
    u32PeroidSizeOfApp = u8FormatBytes * u8ChnCntOfSoundMode * pstAttr->u32PeriodSize;
    if (u32PeroidSizeOfApp > AO_MAX_BUF_SIZE)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    u32DmaBufferSize = u32PeroidSizeOfApp * AO_PERIOD_CNT;
    if (u32DmaBufferSize > AO_MAX_BUF_SIZE)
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
        u32DmaBufferSize = 256 * 1024;
    }
    if (u8FormatBytes % 2 != 0)
    {
        u32DmaBufferSize = u32DmaBufferSize / 2 * u8FormatBytes;
        if (u32DmaBufferSize > AO_MAX_BUF_SIZE)
        {
            return MI_AO_ERR_ILLEGAL_PARAM;
        }
    }
    *pu32BufSize = u32DmaBufferSize;
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_FreeMmaBuffer(MI_U16 u16DevId, _MI_AO_MmaBufType_e eType)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    _MI_AO_MmaBufInfo_t    *pstBufInfo;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(1359, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    pstBufInfo     = eType == E_MI_AO_DMA_BUF ? &pDevImplStatus->stDmaBufInfo : &pDevImplStatus->stTmpBufInfo;
    if (pstBufInfo->pBufVirAddr)
    {
        g_miSysInternalApis.mi_sys_UnVmap(pstBufInfo->pBufVirAddr);
        pstBufInfo->pBufVirAddr = NULL;
    }
    s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pstBufInfo->u64BufPhyAddr);
    if (s32Ret == MI_SUCCESS)
    {
        DBG_INFO(1379, "MI_AO call mi_sys_PrivateDevChnHeapFree successfully, phy addr[0x%llx]\n", pstBufInfo->u64BufPhyAddr);
    }
    else
    {
        DBG_ERR(1384, "MI_AO call failed to call mi_sys_PrivateDevChnHeapFree, phy addr[0x%llx]\n", pstBufInfo->u64BufPhyAddr);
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

    AO_CHECK_DEV(1408, u16DevId);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_AO", "DmaBufferSize", E_MI_MODPARAMTYPE_MI_S32, &g_dmaBufferSize);
    DBG_INFO(1412, "insmod parameter DmaBufferSize = %d.\n", g_dmaBufferSize);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    pstBufInfo     = eType == E_MI_AO_DMA_BUF ? &pDevImplStatus->stDmaBufInfo : &pDevImplStatus->stTmpBufInfo;
    if (g_dmaBufferSize != 0 && (g_dmaBufferSize & 3) == 0)
    {
        DBG_INFO(1427, "MI AO device %d Tmp/Dma Buffer Size:%uk, from customer !\n", u16DevId, g_dmaBufferSize);
        pstBufInfo->u32BufSize = g_dmaBufferSize * 1024;
    }
    else if (pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize != 0 && (pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize & 3) == 0)
    {
        DBG_INFO(1433, "MI AO device %d Tmp/Dma Buffer Size:%uk, from user config !\n", u16DevId, pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize);
        pstBufInfo->u32BufSize = pDevImplStatus->stUserCfgMiscInfo.u32UserDmaBufSize * 1024;
    }
    else
    {
        DBG_INFO(1439, "MI AO device %d Tmp/Dma Buffer Size:%ubytes, from SDK setting !\n", u16DevId, pDevImplStatus->u32MmaBufSize);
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
    s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(pDevImplStatus->hDevSysHandle, 0, NULL, au8Name, pstBufInfo->u32BufSize, &pstBufInfo->u64BufPhyAddr, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1458, "MI AO device %d failed to alloc sys private device channel heap !\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1462, "MI AO device %d alloc Tmp/Dma buffer by mi_sys_PrivateDevChnHeapAlloc, phy addr[%lld] len[%d].\n", u16DevId, pstBufInfo->u64BufPhyAddr, pstBufInfo->u32BufSize);
    pstBufInfo->pBufVirAddr = g_miSysInternalApis.mi_sys_Vmap(pstBufInfo->u64BufPhyAddr, pstBufInfo->u32BufSize, FALSE);
    if (pstBufInfo->pBufVirAddr == NULL)
    {
        DBG_ERR(1468, "MI AO device %d failed to vmap alloc buffer!!!\n", u16DevId);
        g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pstBufInfo->u64BufPhyAddr);
        CamOsMemset(pstBufInfo, 0, sizeof(*pstBufInfo));
        return MI_AO_ERR_NOMEM;
    }
    DBG_INFO(1473, "MI AO device %d Tmp/Dma buffer addr, phy addr[%llu] vir addr[%px].\n", u16DevId, pstBufInfo->u64BufPhyAddr, pstBufInfo->pBufVirAddr);
    CamOsMemset(pstBufInfo->pBufVirAddr, 0, pstBufInfo->u32BufSize);
    return s32Ret;
}

static void _MI_AO_IMPL_DoXrunCb(void *pUsrData)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus = pUsrData;
    CamOsTimespec_t         stXrunTime;
    MI_U64                  u64Us;

    CamOsGetMonotonicTime(&stXrunTime);
    DBG_WRN(1493, "MI AO device %d is XRUN !\n", _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus));
    u64Us                                 = CamOsTimeDiff(&pDevImplStatus->stStartMonotonicTime, &stXrunTime, CAM_OS_TIME_DIFF_US);
    pDevImplStatus->u64LastStart2XrunBytes = pDevImplStatus->u64WriteTotalSize;
    pDevImplStatus->u64WriteTotalSize      = 0;
    pDevImplStatus->bStartDma              = FALSE;
    pDevImplStatus->bXrun                  = TRUE;
    pDevImplStatus->u64LastStart2XrunUs    = u64Us;
    CamOsAtomicIncReturn(&pDevImplStatus->u32XrunIsrCnt);
}

static MI_S32 _MI_AO_IMPL_OpenDma(MI_U16 u16DevId)
{
    MHAL_AUDIO_IntCallBackConfig_t stIntCallBackConfig;
    _MI_AO_DevImplStatus_t        *pDevImplStatus;
    MHAL_AUDIO_PcmCfg_t            stDmaConfig;
    MHAL_AO_Dma_e                  enAoDma;
    MI_S32                         s32Ret;

    AO_CHECK_DEV(1519, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    enAoDma        = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    CamOsMemset(&stDmaConfig, 0, sizeof(stDmaConfig));
    stDmaConfig.enRate = _MI_AO_IMPL_MiSampleRateToMhalSampleRate(pDevImplStatus->stDevAttr.enSampleRate);
    if (stDmaConfig.enRate == E_MHAL_AUDIO_RATE_96K || stDmaConfig.enRate == E_MHAL_AUDIO_RATE_192K)
    {
        stDmaConfig.enRate = E_MHAL_AUDIO_RATE_48K;
    }
    stDmaConfig.enWidth        = _MI_AO_IMPL_MiFormatToMhalBitWidth(pDevImplStatus->stDevAttr.enFormat);
    stDmaConfig.u16Channels    = (MI_U8)_MI_AO_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    stDmaConfig.enChMode       = MI_AO_COMMON_GetMhalChannelModeFromMiChannelMode(pDevImplStatus->stDevAttr.enChannelMode);
    stDmaConfig.u8IsOnlyEvenCh = stDmaConfig.u16Channels == 1;
    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        stDmaConfig.bInterleaved  = TRUE;
        stDmaConfig.pu8DmaArea    = pDevImplStatus->stDmaBufInfo.pBufVirAddr;
        stDmaConfig.phyDmaAddr    = pDevImplStatus->stDmaBufInfo.u64BufPhyAddr;
        stDmaConfig.u32PeriodSize = AO_DMA_ALIGN;
        stDmaConfig.u32BufferSize = pDevImplStatus->stDmaBufInfo.u32BufSize / AO_DMA_ALIGN * AO_DMA_ALIGN;
        MI_BUG_ON(1556, stDmaConfig.u32BufferSize == 0);
        if (stDmaConfig.u32BufferSize != pDevImplStatus->stDmaBufInfo.u32BufSize)
        {
            DBG_WRN(1559, "stDmaConfig.u32BufferSize != pDevImplStatus->stDmaBufInfo.u32BufSize !\n");
            pDevImplStatus->stDmaBufInfo.u32BufSize = stDmaConfig.u32BufferSize;
        }
    }
    DBG_INFO(1564,
             "MHAL_AUDIO_AO_Config enAoDma[%d] enRate[%d] enWidth[%d] u16Channels[%d] bInterleaved[%d] \n"
             "        pu8DmaArea[%px] phyDmaAddr[%lld] u32BufferSize[%d] u32PeriodSize[%d] \n"
             "        u8IsOnlyEvenCh[%d] enChMode[%d].\n",
             enAoDma, stDmaConfig.enRate, stDmaConfig.enWidth, stDmaConfig.u16Channels, stDmaConfig.bInterleaved, stDmaConfig.pu8DmaArea, stDmaConfig.phyDmaAddr, stDmaConfig.u32BufferSize,
             stDmaConfig.u32PeriodSize, stDmaConfig.u8IsOnlyEvenCh, stDmaConfig.enChMode);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Config(enAoDma, &stDmaConfig);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1575, "Dev%d MHAL_AUDIO_AO_Config failed.\n", enAoDma);
        DBG_ERR(1576, "MI AO device %d failed to call MHAL_AUDIO_AO_Config.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1581, "MI AO device %d call MHAL_AUDIO_AO_Config successfully.\n", u16DevId);
    if (enAoDma < E_MHAL_AO_DMA_DIRECT_A)
    {
        CamOsMemset(&stIntCallBackConfig, 0, sizeof(stIntCallBackConfig));
        stIntCallBackConfig.enType = E_MHAL_AUDIO_INT_CALLBACK_AO_XRUN;
        stIntCallBackConfig.pParam = pDevImplStatus;
        stIntCallBackConfig.pFunc  = _MI_AO_IMPL_DoXrunCb;
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_SetIntCallBackConfig(enAoDma, &stIntCallBackConfig);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1593, "MI AO device %d failed to call MHAL_AUDIO_AO_SetIntCallBackConfig. \n", u16DevId);
            return s32Ret;
        }
        DBG_INFO(1598, "MI AO device %d call MHAL_AUDIO_AO_SetIntCallBackConfig successfully.\n", u16DevId);
    }
    DBG_INFO(1603, "MHAL_AUDIO_AO_Open enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Open(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1607, "Dev%d MHAL_AUDIO_AO_Open failed.\n", enAoDma);
        DBG_ERR(1608, "MI AO device %d failed to call MHAL_AUDIO_AO_Open.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1613, "MI AO device %d call MHAL_AUDIO_AO_Open successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_StartDma(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    CamOsTimespec_t         stStartTime;
    MHAL_AO_Dma_e           enAoDma;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(1633, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    enAoDma        = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    CamOsGetMonotonicTime(&stStartTime);
    pDevImplStatus->stStartMonotonicTime = stStartTime;
    DBG_INFO(1638, "MHAL_AUDIO_AO_Start enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Start(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1642, "Dev%d MHAL_AUDIO_AO_Start failed.\n", enAoDma);
        DBG_ERR(1643, "MI AO device %d failed to call MHAL_AUDIO_AO_Start.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1647, "MI AO device %d call MHAL_AUDIO_AO_Start successfully.\n", u16DevId);
    return s32Ret;
}

static MI_BOOL _MI_AO_IMPL_HasDataToStart(_MI_AO_DevImplStatus_t *pDevImplStatus)
{
    MI_U32 u32FrameBytes;

    u32FrameBytes = _MI_AO_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat) * _MI_AO_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    return pDevImplStatus->stDevAttr.u32PeriodSize != 0 && pDevImplStatus->u64WriteTotalSize >= pDevImplStatus->stDevAttr.u32PeriodSize * u32FrameBytes;
}

static MI_S32 _MI_AO_IMPL_StopDma(MI_U16 u16DevId)
{
    MHAL_AO_Dma_e enAoDma;
    MI_S32        s32Ret;

    AO_CHECK_DEV(1664, u16DevId);
    enAoDma = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    DBG_INFO(1667, "MHAL_AUDIO_AO_Stop enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Stop(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1671, "Dev%d MHAL_AUDIO_AO_Stop failed.\n", enAoDma);
        DBG_ERR(1672, "MI AO device %d failed to call MHAL_AUDIO_AO_Stop.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1676, "MI AO device %d call MHAL_AUDIO_AO_Stop successfully.\n", u16DevId);
    DBG_INFO(1677, "MHAL_AUDIO_AO_PrepareToRestart enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_PrepareToRestart(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1681, "Dev%d MHAL_AUDIO_AO_PrepareToRestart failed.\n", enAoDma);
        DBG_ERR(1682, "MI AO device %d failed to call MHAL_AUDIO_AO_PrepareToRestart.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1686, "MI AO device %d call MHAL_AUDIO_AO_PrepareToRestart successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_PauseDma(MI_U16 u16DevId)
{
    MHAL_AO_Dma_e enAoDma;
    MI_S32        s32Ret;

    AO_CHECK_DEV(1701, u16DevId);
    enAoDma = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    DBG_INFO(1704, "MHAL_AUDIO_AO_Pause enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Pause(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1708, "Dev%d MHAL_AUDIO_AO_Pause failed.\n", enAoDma);
        DBG_ERR(1709, "MI AO device %d failed to call MHAL_AUDIO_AO_Pause.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1713, "MI AO device %d call MHAL_AUDIO_AO_Pause successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_ResumeDma(MI_U16 u16DevId)
{
    MHAL_AO_Dma_e enAoDma;
    MI_S32        s32Ret;

    AO_CHECK_DEV(1730, u16DevId);
    enAoDma = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    DBG_INFO(1733, "MHAL_AUDIO_AO_Resume enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Resume(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1737, "Dev%d MHAL_AUDIO_AO_Resume failed.\n", enAoDma);
        DBG_ERR(1738, "MI AO device %d failed to call MHAL_AUDIO_AO_Resume.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1742, "MI AO device %d call MHAL_AUDIO_AO_Resume successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_CloseDma(MI_U16 u16DevId)
{
    MHAL_AO_Dma_e enAoDma;
    MI_S32        s32Ret;

    AO_CHECK_DEV(1759, u16DevId);
    enAoDma = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    DBG_INFO(1762, "MHAL_AUDIO_AO_Close enAoDma[%d].\n", enAoDma);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Close(enAoDma);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1766, "Dev%d MHAL_AUDIO_AO_Close failed.\n", enAoDma);
        DBG_ERR(1767, "MI AO device %d failed to call MHAL_AUDIO_AO_Close.\n", u16DevId);
        return s32Ret;
    }
    DBG_INFO(1771, "MI AO device %d call MHAL_AUDIO_AO_Close successfully.\n", u16DevId);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_AttachIf(MI_U16 u16DevId, MI_AO_If_e enAoIf)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Dma_e           enMhalAoDma;
    MHAL_AO_IF_e            enMhalLeftIf, enMhalRightIf;
    MHAL_AO_Attach_t        stAoAttach;

    AO_CHECK_DEV(1791, u16DevId);
    enMhalAoDma    = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    if (pDevImplStatus->enAoIf & enAoIf)
    {
        return MI_SUCCESS;
    }
    s32Ret = _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode(u16DevId, enAoIf, &enMhalLeftIf, &enMhalRightIf);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1809, "MI AO device %d failed to call _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode.\n", u16DevId);
        goto ERROR_RETURN;
    }
    DBG_INFO(1814, "MI AO device %d call _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode successfully.\n", u16DevId);
    CamOsMemset(&stAoAttach, 0, sizeof(stAoAttach));
    stAoAttach.enAoDma  = enMhalAoDma;
    stAoAttach.nAoDmaCh = E_MHAL_AO_DMA_CH_SLOT_0;
    stAoAttach.enAoIf   = enMhalLeftIf;
    if (enAoIf >= E_MI_AO_IF_I2S_A_SRC || enAoIf == E_MI_AO_IF_DAC_AB)
    {
        MHAL_AUDIO_MixerCfg_t stMixerConfig;

        stAoAttach.nUseSrc        = TRUE;
        stMixerConfig.enMixerRate = gp_pImplStatus[u16DevId].stDevAttr.enMixerSampleRate;
        DBG_INFO(1828, "mixerrate = %d\n", stMixerConfig.enMixerRate);
        if (MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Mixer_Setting(enMhalAoDma, stAoAttach.enAoIf, &stMixerConfig) != MI_SUCCESS)
        {
            DBG_ERR(1832, "MI AO device %d MixerId[%d] failed set mixer rate[%d].\n", u16DevId, 0, stMixerConfig.enMixerRate);
        }
    }
    DBG_INFO(1836, "MHAL_AUDIO_AO_Attach enAoDma[%d] nAoDmaCh[%d] enAoIf[%d].\n", stAoAttach.enAoDma, stAoAttach.nAoDmaCh, stAoAttach.enAoIf);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Attach(&stAoAttach);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1841, "Dev%d MHAL_AUDIO_AO_Attach failed.\n", stAoAttach.enAoDma);
        DBG_ERR(1842, "MI AO device %d failed to call MHAL_AUDIO_AO_Attach, mhal Chn[%d] If[%d].\n", u16DevId, stAoAttach.nAoDmaCh, stAoAttach.enAoIf);
        goto ERROR_RETURN;
    }
    DBG_INFO(1848, "MI AO device %d mhal Chn[%d] If[%d] call MHAL_AUDIO_AO_Attach successfully.\n", u16DevId, stAoAttach.nAoDmaCh, stAoAttach.enAoIf);
    pDevImplStatus->enLeftAoIf |= enMhalLeftIf;
    CamOsMemset(&stAoAttach, 0, sizeof(stAoAttach));
    stAoAttach.enAoDma  = enMhalAoDma;
    stAoAttach.nAoDmaCh = E_MHAL_AO_DMA_CH_SLOT_1;
    stAoAttach.enAoIf   = enMhalRightIf;
    if (enAoIf >= E_MI_AO_IF_I2S_A_SRC || enAoIf == E_MI_AO_IF_DAC_AB)
    {
        MHAL_AUDIO_MixerCfg_t stMixerConfig;

        stAoAttach.nUseSrc        = TRUE;
        stMixerConfig.enMixerRate = gp_pImplStatus[u16DevId].stDevAttr.enMixerSampleRate;
        DBG_INFO(1864, "mixerrate = %d\n", stMixerConfig.enMixerRate);
        if (MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Mixer_Setting(enMhalAoDma, stAoAttach.enAoIf, &stMixerConfig) != MI_SUCCESS)
        {
            DBG_ERR(1868, "MI AO device %d MixerId[%d] failed set mixer rate[%d].\n", u16DevId, 0, stMixerConfig.enMixerRate);
        }
    }
    DBG_INFO(1872, "MHAL_AUDIO_AO_Attach enAoDma[%d] nAoDmaCh[%d] enAoIf[%d].\n", stAoAttach.enAoDma, stAoAttach.nAoDmaCh, stAoAttach.enAoIf);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Attach(&stAoAttach);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1877, "Dev%d MHAL_AUDIO_AO_Attach failed.\n", stAoAttach.enAoDma);
        DBG_ERR(1878, "MI AO device %d failed to call MHAL_AUDIO_AO_Attach, mhal Chm[%d] If[%d].\n", u16DevId, stAoAttach.nAoDmaCh, stAoAttach.enAoIf);
        goto ERROR_RETURN;
    }
    DBG_INFO(1884, "MI AO device %d mhal Chn[%d] If[%d] call MHAL_AUDIO_AO_Attach successfully.\n", u16DevId, stAoAttach.nAoDmaCh, stAoAttach.enAoIf);
    pDevImplStatus->enRightAoIf |= enMhalRightIf;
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
    else if (enAoIf == E_MI_AO_IF_I2S_C)
    {
        g_au8I2sTxRefCnt[2]++;
    }
    return MI_SUCCESS;

ERROR_RETURN:
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_DetachIf(MI_U16 u16DevId, MI_AO_If_e enAoIf)
{
    MI_S32                  s32Ret;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MHAL_AO_Dma_e           enMhalAoDma;
    MHAL_AO_IF_e            enMhalLeftIf, enMhalRightIf;
    MHAL_AO_Attach_t        stAoDetach;

    AO_CHECK_DEV(1930, u16DevId);
    if (enAoIf == E_MI_AO_IF_NONE)
    {
        return MI_SUCCESS;
    }
    enMhalAoDma    = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    if (!(pDevImplStatus->enAoIf & enAoIf))
    {
        return MI_SUCCESS;
    }
    s32Ret = _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode(u16DevId, enAoIf, &enMhalLeftIf, &enMhalRightIf);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1948, "MI AO device %d failed to call _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode.\n", u16DevId);
        goto ERROR_RETURN;
    }
    DBG_INFO(1951, "MI AO device %d call _MI_AO_IMPL_GetMhalIfFromMiIfAndChannelMode successfully.\n", u16DevId);
    CamOsMemset(&stAoDetach, 0, sizeof(stAoDetach));
    stAoDetach.enAoDma  = enMhalAoDma;
    stAoDetach.nAoDmaCh = E_MHAL_AO_DMA_CH_SLOT_0;
    if (enAoIf >= E_MI_AO_IF_I2S_A_SRC)
    {
        stAoDetach.nUseSrc = TRUE;
    }
    stAoDetach.enAoIf   = enMhalLeftIf;
    DBG_INFO(1962, "MHAL_AUDIO_AO_Detach enAoDma[%d] nAoDmaCh[%d] enAoIf[%d].\n", stAoDetach.enAoDma, stAoDetach.nAoDmaCh, stAoDetach.enAoIf);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Detach(&stAoDetach);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1967, "Dev%d MHAL_AUDIO_AO_Detach failed.\n", stAoDetach.enAoDma);
        DBG_ERR(1968, "MI AO device %d failed to call MHAL_AUDIO_AO_Detach, mhal Chn[%d] If[%d].\n", u16DevId, stAoDetach.nAoDmaCh, stAoDetach.enAoIf);
        goto ERROR_RETURN;
    }
    DBG_INFO(1973, "MI AO device %d mhal Chn[%d] If[%d] call MHAL_AUDIO_AO_Detach successfully.\n", u16DevId, stAoDetach.nAoDmaCh, stAoDetach.enAoIf);
    pDevImplStatus->enLeftAoIf &= ~enMhalLeftIf;
    CamOsMemset(&stAoDetach, 0, sizeof(stAoDetach));
    stAoDetach.enAoDma  = enMhalAoDma;
    stAoDetach.nAoDmaCh = E_MHAL_AO_DMA_CH_SLOT_1;
    stAoDetach.enAoIf   = enMhalRightIf;
    if (enAoIf >= E_MI_AO_IF_I2S_A_SRC)
    {
        stAoDetach.nUseSrc = TRUE;
    }
    DBG_INFO(1987, "MHAL_AUDIO_AO_Detach enAoDma[%d] nAoDmaCh[%d] enAoIf[%d].\n", stAoDetach.enAoDma, stAoDetach.nAoDmaCh, stAoDetach.enAoIf);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Detach(&stAoDetach);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1992, "Dev%d MHAL_AUDIO_AO_Detach failed.\n", stAoDetach.enAoDma);
        DBG_ERR(1993, "MI AO device %d failed to call MHAL_AUDIO_AO_Detach, mhal Chn[%d] If[%d].\n", u16DevId, stAoDetach.nAoDmaCh, stAoDetach.enAoIf);
        goto ERROR_RETURN;
    }
    DBG_INFO(1998, "MI AO device %d mhal Chn[%d] If[%d] call MHAL_AUDIO_AO_Detach successfully.\n", u16DevId, stAoDetach.nAoDmaCh, stAoDetach.enAoIf);
    pDevImplStatus->enRightAoIf &= ~enMhalRightIf;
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
    else if (enAoIf == E_MI_AO_IF_I2S_C)
    {
        g_au8I2sTxRefCnt[2]--;
        if (g_au8I2sTxRefCnt[2] == 0)
        {
            CamOsMemset(&g_aI2sTxConfig[2].stExteCfg, 0, sizeof(g_aI2sTxConfig[2].stExteCfg));
            _MI_AO_IMPL_UpdateIfStatus(E_MI_AO_IF_I2S_C, E_MI_AO_IF_STATUS_UNINIT);
        }
    }
    return MI_SUCCESS;

ERROR_RETURN:
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_ClearDeviceImplStatus(_MI_AO_DevImplStatus_t *pDevImplStatus)
{
    AO_CHECK_PTR(2048, pDevImplStatus);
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
    MI_U8       u8DevSupportIfIdx;
    MI_U8       u8DevSupportIfCnt;
    MI_AO_If_e *pDevSupportIfs;
    MI_BOOL     bFound = FALSE;

    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        if (u16DevId == MI_AUDIO_PASSTHROUGH_DEV_1)
        {
            pDevSupportIfs    = enPassthroughDev1SupportIfs;
            u8DevSupportIfCnt = sizeof(enPassthroughDev1SupportIfs) / sizeof(enPassthroughDev1SupportIfs[0]);
        }
        else
        {
            DBG_ERR(2108, "Dev%d is not support now !\n", u16DevId);
            return FALSE;
        }
    }
    else
    {
        pDevSupportIfs    = enDev0SupportIfs;
        u8DevSupportIfCnt = sizeof(enDev0SupportIfs) / sizeof(enDev0SupportIfs[0]);
    }
    for (u8DevSupportIfIdx = 0; u8DevSupportIfIdx < u8DevSupportIfCnt; u8DevSupportIfIdx++)
    {
        if (enAoIf == pDevSupportIfs[u8DevSupportIfIdx])
        {
            bFound = TRUE;
            break;
        }
    }
    return bFound;
}

static MI_BOOL _MI_AO_IMPL_CheckIfsWithDeviceSampleRate(MI_AUDIO_SampleRate_e enDevSampleRate, MI_AO_If_e enAoIf)
{
    MI_U8                  u8IfSupportSampleRateIdx;
    MI_U8                  u8IfSupportSampleRateCnt = 0;
    MI_BOOL                bFound                   = FALSE;
    MI_AUDIO_SampleRate_e *pIfSupportSampleRate     = NULL;

    switch (enAoIf)
    {
        case E_MI_AO_IF_DAC_AB:
        case E_MI_AO_IF_DAC_CD:
            pIfSupportSampleRate     = aDacSupportSampleRate;
            u8IfSupportSampleRateCnt = sizeof(aDacSupportSampleRate) / sizeof(aDacSupportSampleRate[0]);
            break;
        case E_MI_AO_IF_ECHO_A:
            pIfSupportSampleRate     = aEchoSupportSampleRate;
            u8IfSupportSampleRateCnt = sizeof(aEchoSupportSampleRate) / sizeof(aEchoSupportSampleRate[0]);
            break;
        case E_MI_AO_IF_HDMI_A:
            pIfSupportSampleRate     = aHdmiSupportSampleRate;
            u8IfSupportSampleRateCnt = sizeof(aHdmiSupportSampleRate) / sizeof(aHdmiSupportSampleRate[0]);
            break;
        case E_MI_AO_IF_I2S_A:
        case E_MI_AO_IF_I2S_B:
        case E_MI_AO_IF_I2S_C:
        case E_MI_AO_IF_I2S_A_SRC:
        case E_MI_AO_IF_I2S_B_SRC:
        case E_MI_AO_IF_I2S_C_SRC:
            pIfSupportSampleRate     = aI2sSupportSampleRate;
            u8IfSupportSampleRateCnt = sizeof(aI2sSupportSampleRate) / sizeof(aI2sSupportSampleRate[0]);
            break;
        default:
            break;
    }
    for (u8IfSupportSampleRateIdx = 0; u8IfSupportSampleRateIdx < u8IfSupportSampleRateCnt; u8IfSupportSampleRateIdx++)
    {
        if (enDevSampleRate == pIfSupportSampleRate[u8IfSupportSampleRateIdx])
        {
            bFound = TRUE;
            break;
        }
    }
    return bFound;
}

static MI_S32 _MI_AO_IMPL_SetDefalutMixerSampleRate(MI_AUDIO_SampleRate_e *penMixerSampleRate)
{
    AO_CHECK_PTR(2206, penMixerSampleRate);
    if (*penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_8000 && *penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_16000 && *penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_32000
        && *penMixerSampleRate != E_MI_AUDIO_SAMPLE_RATE_48000)
    {
        DBG_INFO(2211, "MI Change the enMixerSampleRate %dK --> %dK", *penMixerSampleRate, E_MI_AUDIO_SAMPLE_RATE_48000);
        *penMixerSampleRate = E_MI_AUDIO_SAMPLE_RATE_48000;
    }
    return MI_SUCCESS;
}

static void _MI_AO_IMPL_DetachAllIf(MI_U16 u16DevId, MI_AO_If_e enAoIf)
{
    if (enAoIf == E_MI_AO_IF_NONE)
    {
        return;
    }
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
    if (enAoIf & E_MI_AO_IF_I2S_C)
    {
        _MI_AO_IMPL_DetachIf(u16DevId, E_MI_AO_IF_I2S_C);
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

    AO_CHECK_PTR(2276, pRootObj);
    pDevObj = MI_COMMON_CJSON_GetObjectItem(pRootObj, "DEV");
    if (pDevObj == NULL)
    {
        DBG_ERR(2282, "Failed to find \"DEV\" node in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "enFormat"))
    {
        pDevAttr->enFormat = MI_COMMON_CJSON_GetObjectItem(pDevObj, "enFormat")->valueint;
        AO_CHECK_FORMAT(2289, pDevAttr->enFormat);
    }
    else
    {
        DBG_ERR(2293, "Failed to find \"DEV:enFormat\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "enSoundMode"))
    {
        pDevAttr->enSoundMode = MI_COMMON_CJSON_GetObjectItem(pDevObj, "enSoundMode")->valueint;
        AO_CHECK_SOUND_MODE(2300, pDevAttr->enSoundMode);
    }
    else
    {
        DBG_ERR(2304, "Failed to find \"DEV:enSoundMode\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "enSampleRate"))
    {
        pDevAttr->enSampleRate = MI_COMMON_CJSON_GetObjectItem(pDevObj, "enSampleRate")->valueint;
        AO_CHECK_SAMPLE_RATE(2311, pDevAttr->enSampleRate);
    }
    else
    {
        DBG_ERR(2315, "Failed to find \"DEV:enSampleRate\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "u32PeriodSize"))
    {
        pDevAttr->u32PeriodSize = MI_COMMON_CJSON_GetObjectItem(pDevObj, "u32PeriodSize")->valueint;
    }
    else
    {
        DBG_ERR(2325, "Failed to find \"DEV:u32PeriodSize\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "enChannelMode"))
    {
        pDevAttr->enChannelMode = MI_COMMON_CJSON_GetObjectItem(pDevObj, "enChannelMode")->valueint;
        AO_CHECK_CHANNEL_MODE(2332, pDevAttr->enChannelMode);
        AO_CHECK_CHANNEL_SOUND_MODE(2333, pDevAttr->enChannelMode, pDevAttr->enSoundMode);
    }
    else
    {
        DBG_ERR(2337, "Failed to find \"DEV:enChannelMode\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "enMixerSampleRate"))
    {
        pDevAttr->enMixerSampleRate = MI_COMMON_CJSON_GetObjectItem(pDevObj, "enMixerSampleRate")->valueint;
    }
    else
    {
        DBG_INFO(2348, "Failed to find \"DEV:enMixerSampleRate\" in config file.\n");
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_ParseIfFromCfgFile(cJSON *pRootObj, MI_AO_If_e *penAoIfs)
{
    MI_AO_If_e enAoIf;
    cJSON     *pDevObj;
    MI_U8      u8Cnt;
    MI_U8      i;

    AO_CHECK_PTR(2366, pRootObj);
    *penAoIfs = E_MI_AO_IF_NONE;
    pDevObj   = MI_COMMON_CJSON_GetObjectItem(pRootObj, "DEV");
    if (pDevObj == NULL)
    {
        DBG_ERR(2374, "Failed to find \"DEV\" node in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pDevObj, "enAoIfs"))
    {
        u8Cnt = MI_COMMON_CJSON_GetArraySize(MI_COMMON_CJSON_GetObjectItem(pDevObj, "enAoIfs"));
        for (i = 0; i < u8Cnt; i++)
        {
            if (MI_COMMON_CJSON_GetArrayItem(MI_COMMON_CJSON_GetObjectItem(pDevObj, "enAoIfs"), i))
            {
                enAoIf = MI_COMMON_CJSON_GetArrayItem(MI_COMMON_CJSON_GetObjectItem(pDevObj, "enAoIfs"), i)->valueint;
                *penAoIfs |= enAoIf;
                DBG_INFO(2390, "MI AO device attach with Ifs[%d].\n", enAoIf);
            }
        }
    }
    else
    {
        DBG_ERR(2396, "Failed to find \"DEV:enAoIfs\" in config file.\n");
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_ParseUserMiscInfoFromCfgFile(cJSON *pRootObj, _MI_AO_UserCfgMiscInfo_t *pUserMiscInfo)
{
    cJSON *pMiscObj;

    AO_CHECK_PTR(2414, pRootObj);
    pMiscObj = MI_COMMON_CJSON_GetObjectItem(pRootObj, "MISC");
    if (pMiscObj == NULL)
    {
        DBG_INFO(2420, "Not find \"MISC\" node in config file.\n");
        return MI_SUCCESS;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pMiscObj, "u32UserDmaBufSize"))
    {
        pUserMiscInfo->u32UserDmaBufSize = MI_COMMON_CJSON_GetObjectItem(pMiscObj, "u32UserDmaBufSize")->valueint;
    }
    else
    {
        DBG_INFO(2430, "Not find \"MISC:u32UserDmaBufSize\" in config file.\n");
        pUserMiscInfo->u32UserDmaBufSize = 0;
    }
    return MI_SUCCESS;
}

static MI_BOOL _MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(MI_U16 u16DevId, MI_AO_Attr_t *pDevAttr, MI_AO_If_e enAoIf)
{
    MI_BOOL bCanAttach2Device, bCheckPassWithSampleRate;

    bCanAttach2Device = _MI_AO_IMPL_CheckIfAttachToDevice(u16DevId, enAoIf);
    if (enAoIf != E_MI_AO_IF_HDMI_A)
    {
        bCheckPassWithSampleRate = _MI_AO_IMPL_CheckIfsWithDeviceSampleRate(pDevAttr->enSampleRate, enAoIf);
    }
    else
    {
        bCheckPassWithSampleRate = _MI_AO_IMPL_CheckIfsWithDeviceSampleRate(pDevAttr->enSampleRate, enAoIf);
    }
    return bCanAttach2Device && bCheckPassWithSampleRate;
}

static MI_BOOL _MI_AO_IMPL_CheckIfsAttachToDeviceWithDeviceSampleRate(MI_U16 u16DevId, MI_AO_Attr_t *pDevAttr, MI_AO_If_e enAoIfs)
{
    MI_AO_If_e aenAoIfArray[] = {E_MI_AO_IF_DAC_AB, E_MI_AO_IF_DAC_CD, E_MI_AO_IF_I2S_A,     E_MI_AO_IF_I2S_B,     E_MI_AO_IF_ECHO_A,
                                 E_MI_AO_IF_HDMI_A, E_MI_AO_IF_I2S_C,  E_MI_AO_IF_I2S_A_SRC, E_MI_AO_IF_I2S_B_SRC, E_MI_AO_IF_I2S_C_SRC};
    MI_U8      u8AoIfIdx;
    char       ifStr[128] = {0};

    for (u8AoIfIdx = 0; u8AoIfIdx < sizeof(aenAoIfArray) / sizeof(aenAoIfArray[0]); u8AoIfIdx++)
    {
        if (enAoIfs & aenAoIfArray[u8AoIfIdx])
        {
            if (!_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, pDevAttr, aenAoIfArray[u8AoIfIdx]))
            {
                CamOsMemset(ifStr, 0, sizeof(ifStr));
                MI_AO_COMMON_IfToStr(aenAoIfArray[u8AoIfIdx], ifStr, sizeof(ifStr));
                DBG_ERR(2491, "Dev%d can not attach %s.\n", u16DevId, ifStr);
                return FALSE;
            }
        }
    }
    return TRUE;
}

static inline MI_S32 _MI_AO_IMPL_ParseI2sTxAttrFromCfgFile(cJSON *pRootObj, MI_U8 u8I2sTxSetId, MI_AUDIO_I2sConfig_t *pstI2sConfig)
{
    char   szNode[16] = {0};
    cJSON *pI2sObj;

    AO_CHECK_PTR(2513, pRootObj);
    CamOsMemset(szNode, 0, sizeof(szNode));
    CamOsSnprintf(szNode, sizeof(szNode) - 1, "I2S_%c", 'A' + u8I2sTxSetId);
    pI2sObj = MI_COMMON_CJSON_GetObjectItem(pRootObj, szNode);
    if (pI2sObj == NULL)
    {
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enMode"))
    {
        pstI2sConfig->enMode = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enMode")->valueint;
    }
    else
    {
        DBG_INFO(2527, "Failed to find \"%s:enMode\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enBitWidth"))
    {
        pstI2sConfig->enBitWidth = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enBitWidth")->valueint;
    }
    else
    {
        DBG_INFO(2537, "Failed to find \"%s:enBitWidth\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enFormat"))
    {
        pstI2sConfig->enFormat = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enFormat")->valueint;
    }
    else
    {
        DBG_INFO(2547, "Failed to find \"%s:enFormat\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enSampleRate"))
    {
        pstI2sConfig->enSampleRate = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enSampleRate")->valueint;
    }
    else
    {
        DBG_INFO(2557, "Failed to find \"%s:enSampleRate\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enMclk"))
    {
        pstI2sConfig->enMclk = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "enMclk")->valueint;
    }
    else
    {
        DBG_INFO(2567, "Failed to find \"%s:enMclk\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "bSyncClock"))
    {
        pstI2sConfig->bSyncClock = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "bSyncClock")->valueint ? TRUE : FALSE;
    }
    else
    {
        DBG_INFO(2577, "Failed to find \"%s:bSyncClock\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (MI_COMMON_CJSON_GetObjectItem(pI2sObj, "u32TdmSlots"))
    {
        pstI2sConfig->u32TdmSlots = MI_COMMON_CJSON_GetObjectItem(pI2sObj, "u32TdmSlots")->valueint;
    }
    else
    {
        DBG_INFO(2587, "Failed to find \"%s:u32TdmSlots\" in config file.\n", szNode);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    AO_CHECK_I2S_SAMPLE_RATE(2591, pstI2sConfig->enSampleRate);
    AO_CHECK_I2S_MODE(2592, pstI2sConfig->enMode);
    AO_CHECK_I2S_SLOTS(2613, pstI2sConfig);
    AO_CHECK_I2S_BITWIDTH(2624, pstI2sConfig->enBitWidth);
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_CheckI2sAttrBeforeAttachIf(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_U8 u8I2sTxSetId)
{
    MI_AUDIO_I2sConfig_t stEmptyConfig = {0};
    MI_U16               u16DevId;

    AO_CHECK_PTR(2647, pDevImplStatus);
    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if (pDevImplStatus->stDevAttr.enSampleRate != g_aI2sTxConfig[u8I2sTxSetId].stExteCfg.enSampleRate)
    {
        DBG_ERR(2651, "The sample rate of I2S TX %c[%d] is not match to MI AO device %d [%d]\n", 'A' + u8I2sTxSetId, g_aI2sTxConfig[u8I2sTxSetId].stExteCfg.enSampleRate, u16DevId,
                pDevImplStatus->stDevAttr.enSampleRate);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    if (CamOsMemcmp(&g_aI2sTxConfig[u8I2sTxSetId].stExteCfg, &stEmptyConfig, sizeof(stEmptyConfig)) == 0)
    {
        DBG_ERR(2659, "The I2s Tx %c is uninitialized.\n", 'A' + u8I2sTxSetId);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_CheckNewIfsCanAttachToDevice(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_AO_If_e enAoIfs)
{
    MI_U16 u16DevId;
    MI_U32 i;

    AO_CHECK_PTR(2678, pDevImplStatus);
    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    for (i = E_MI_AO_IF_DAC_AB; i < E_MI_AO_IF_MAX; i <<= 1)
    {
        if (_MI_AO_IMPL_WillDeviceAttachANewInterface(enAoIfs, pDevImplStatus->enAoIf, i))
        {
            if (!_MI_AO_IMPL_CheckIfAttachToDeviceWithDeviceSampleRate(u16DevId, &pDevImplStatus->stDevAttr, i))
            {
                DBG_ERR(2688, "Dev%d can not attach %x.\n", u16DevId, i);
                return MI_AO_ERR_ILLEGAL_PARAM;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AO_IMPL_AttachNewIfs(_MI_AO_DevImplStatus_t *pDevImplStatus, MI_AO_If_e enNewIfs, MI_BOOL *bAttachIfsArray)
{
    MI_S32 s32Ret;
    MI_U16 u16DevId;
    MI_U32 i, j;

    AO_CHECK_PTR(2713, pDevImplStatus);
    u16DevId = _MI_AO_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    for (i = E_MI_AO_IF_DAC_AB, j = 0; i < E_MI_AO_IF_MAX; i <<= 1, j++)
    {
        if (_MI_AO_IMPL_WillDeviceAttachANewInterface(enNewIfs, pDevImplStatus->enAoIf, i))
        {
            s32Ret = _MI_AO_IMPL_AttachIf(u16DevId, i);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(2725, "MI AO device %d failed to attach %x.\n", u16DevId, i);
                return s32Ret;
            }
            bAttachIfsArray[j] = TRUE;
            DBG_INFO(2729, "MI AO device %d attach %x successfully.\n", u16DevId, i);
        }
    }
    return MI_SUCCESS;
}

static void _MI_AO_IMPL_DetachNewIfsWhenAttachFailed(MI_U16 u16DevId, MI_BOOL *bAttachIfsArray)
{
    int i;

    for (i = 0; i < 32; i++)
    {
        if (bAttachIfsArray[i])
        {
            _MI_AO_IMPL_DetachIf(u16DevId, 1 << i);
        }
    }
}

MI_S32 MI_AO_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum)
{
    AO_CHECK_PTR(2766, pu8ChipDevNum);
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
        MI_BUG_ON(2785, gp_pImplStatus == NULL);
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
        MI_BUG_ON(2804, gp_stMiAoModRefDbgOpsParam == NULL);
        CamOsMemset(gp_stMiAoModRefDbgOpsParam, 0, sizeof(*gp_stMiAoModRefDbgOpsParam));
        gp_stMiAoModRefDbgOpsParam->pIfImplInfo            = &g_aIfInfo;
        gp_stMiAoModRefDbgOpsParam->pI2sTxConfig           = &g_aI2sTxConfig;
        gp_stMiAoModRefDbgOpsParam->pDevImplStatus         = gp_pImplStatus;
        gp_stMiAoModRefDbgOpsParam->pstMhalAudioAoDebugApi = MHAL_AUDIO_GetAoDebugApi();
    }
    if (gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps == NULL)
    {
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps = CamOsMemAlloc(sizeof(*gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps));
        MI_BUG_ON(2814, gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps == NULL);
        CamOsMemset(gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps, 0, sizeof(*gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps));
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->IfToStr             = MI_AO_COMMON_IfToStr;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalGetLeftIfToStr  = MI_AO_COMMON_MhalGetLeftIfToStr;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalGetRightIfToStr = MI_AO_COMMON_MhalGetRightIfToStr;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalGetCurrDataLen  = MI_AO_COMMON_MhalGetCurrDataLen;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->GetIfIndex          = MI_AO_COMMON_GetIfIndex;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->I2sIfToI2sSet       = MI_AO_COMMON_I2sIfToI2sSet;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalDpgaMute        = MI_AO_COMMON_MhalDpgaMute;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalDpgaGain        = MI_AO_COMMON_MhalDpgaGain;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSetIfMute       = MI_AO_COMMON_MhalSetIfMute;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSetIfGain       = MI_AO_COMMON_MhalSetIfGain;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSineGenStart    = MI_AO_COMMON_MhalSineGenStart;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSineGenStop     = MI_AO_COMMON_MhalSineGenStop;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSetChannelMode  = MI_AO_COMMON_MhalSetChannelMode;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSetI2sTxChSwap  = MI_AO_COMMON_MhalSetI2sTxChSwap;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->OpenDumpPcmFile     = _MI_AO_IMPL_OpenDumpPcmFile;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->CloseDumpPcmFile    = _MI_AO_IMPL_CloseDumpPcmFile;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSetDtsValue     = MI_AO_COMMON_MhalSetDtsValue;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalSetDtsValues    = MI_AO_COMMON_MhalSetDtsValues;
        gp_stMiAoModRefDbgOpsParam->pstAoProcfsOps->MhalAoAdjustRate    = _MI_AO_IMPL_MhalAdjustSampleRate;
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

    AO_CHECK_DEV(2883, u16DevId);
    AO_CHECK_PTR(2884, pstAttr);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(2893, "The status of MI AO device %d is not openned.\n", u16DevId);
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

    AO_CHECK_DEV(2919, u16DevId);
    AO_CHECK_PTR(2920, pstAttr);
    AO_CHECK_FORMAT(2921, pstAttr->enFormat);
    AO_CHECK_SOUND_MODE(2922, pstAttr->enSoundMode);
    AO_CHECK_SAMPLE_RATE(2923, pstAttr->enSampleRate);
    AO_CHECK_CHANNEL_MODE(2924, pstAttr->enChannelMode);
    AO_CHECK_CHANNEL_SOUND_MODE(2925, pstAttr->enChannelMode, pstAttr->enSoundMode);
    _MI_AO_IMPL_SetDefalutMixerSampleRate(&pstAttr->enMixerSampleRate);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_UNINIT)
    {
        if (CamOsMemcmp(pstAttr, &pDevImplStatus->stDevAttr, sizeof(*pstAttr)) == 0)
        {
            pDevImplStatus->u8RefCnt++;
            goto RETURN_UNLOCK;
        }
        DBG_ERR(2953, "The status of MI AO device %d is not uninit.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto RETURN_UNLOCK;
    }
    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        s32Ret = _MI_AO_IMPL_CalculateMmaBufSize(pstAttr, &u32BufSize);
        if (s32Ret != MI_SUCCESS)
        {
            goto RETURN_UNLOCK;
        }
        pDevImplStatus->u32MmaBufSize = u32BufSize;
    }
    pDevImplStatus->stDevAttr = *pstAttr;
    s32Ret                    = _MI_AO_IMPL_RegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2975, "MI AO device %d failed to register dev.\n", u16DevId);
        goto RETURN_UNLOCK;
    }
    DBG_INFO(2980, "MI AO device %d register dev successfully.\n", u16DevId);
    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        if (pDevImplStatus->bResume)
        {
            DBG_INFO(2987, "AO Resume Don't need Alloc Buffer \n");
            goto OPEN_DMA;
        }
        s32Ret = _MI_AO_IMPL_AllocMmaBuffer(u16DevId, E_MI_AO_TMP_BUF);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2995, "MI AO device %d failed to alloc tmp buffer.\n", u16DevId);
            goto UNREGISTER_DEVICE;
        }
        DBG_INFO(3000, "MI AO device %d alloc tmp buffer successfully.\n", u16DevId);
        s32Ret = _MI_AO_IMPL_AllocMmaBuffer(u16DevId, E_MI_AO_DMA_BUF);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3006, "MI AO device %d failed to alloc dma buffer.\n", u16DevId);
            goto FREE_TMP_BUFFER;
        }
        DBG_INFO(3011, "MI AO device %d alloc dma buffer successfully.\n", u16DevId);
    }
OPEN_DMA:
    s32Ret = _MI_AO_IMPL_OpenDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3019, "MI AO device %d failed to open dma.\n", u16DevId);
        goto CLOSE_DMA;
    }
    DBG_INFO(3024, "MI AO device %d open dma successfully.\n", u16DevId);
    s32Ret = g_miSysInternalApis.mi_sys_EnableChannel(pDevImplStatus->hDevSysHandle, 0);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3032, "MI AO device %d failed to enable chn.\n", u16DevId);
        goto CLOSE_DMA;
    }
    pDevImplStatus->eDevStatus          = E_MI_AO_STATUS_OPENED;
    pDevImplStatus->bDumpEnable         = FALSE;
    pDevImplStatus->u64WriteTotalSize   = 0;
    pDevImplStatus->u64WriteTotalFrmCnt = 0;
    pDevImplStatus->bStartDma           = FALSE;
    pDevImplStatus->bXrun               = FALSE;
    pDevImplStatus->u8RefCnt++;
    goto RETURN_UNLOCK;

CLOSE_DMA:
    _MI_AO_IMPL_CloseDma(u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        goto UNREGISTER_DEVICE;
    }
    _MI_AO_IMPL_FreeMmaBuffer(u16DevId, E_MI_AO_DMA_BUF);
FREE_TMP_BUFFER:
    _MI_AO_IMPL_FreeMmaBuffer(u16DevId, E_MI_AO_TMP_BUF);
UNREGISTER_DEVICE:
    _MI_AO_IMPL_UnRegisterDevice(u16DevId);
RETURN_UNLOCK:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Close(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(3072, u16DevId);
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
        DBG_ERR(3098, "MI AO device %d failed to stop dma.\n", u16DevId);
    }
    else
    {
        DBG_INFO(3102, "MI AO device %d stop dma successfully.\n", u16DevId);
        pDevImplStatus->bStartDma = FALSE;
    }
    _MI_AO_IMPL_DetachAllIf(u16DevId, pDevImplStatus->enAoIf);
    s32Ret = _MI_AO_IMPL_CloseDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3113, "MI AO device %d failed to close dma.\n", u16DevId);
    }
    else
    {
        DBG_INFO(3117, "MI AO device %d close dma successfully.\n", u16DevId);
    }
    if (!AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        s32Ret = _MI_AO_IMPL_FreeMmaBuffer(u16DevId, E_MI_AO_DMA_BUF);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3126, "MI AO device %d failed to free dma buffer.\n", u16DevId);
        }
        else
        {
            DBG_INFO(3130, "MI AO device %d free dma buffer successfully.\n", u16DevId);
        }
        s32Ret = _MI_AO_IMPL_FreeMmaBuffer(u16DevId, E_MI_AO_TMP_BUF);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3137, "MI AO device %d failed to free tmp buffer.\n", u16DevId);
        }
        else
        {
            DBG_INFO(3141, "MI AO device %d free tmp buffer successfully.\n", u16DevId);
        }
    }
    s32Ret = g_miSysInternalApis.mi_sys_DisableChannel(pDevImplStatus->hDevSysHandle, 0);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3150, "MI AO device %d failed to disable chn.\n", u16DevId);
    }
    s32Ret = _MI_AO_IMPL_UnRegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3157, "MI AO device %d failed to unregister device.\n", u16DevId);
    }
    else
    {
        DBG_INFO(3161, "MI AO device %d unregister device successfully.\n", u16DevId);
    }
    _MI_AO_IMPL_ClearDeviceImplStatus(pDevImplStatus);
    pDevImplStatus->eDevStatus = E_MI_AO_STATUS_UNINIT;

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

static MI_S32 _MI_AO_IMPL_SetChannelMode(MI_U16 u16DevId, MI_AO_ChannelMode_e enChannelMode)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus = &gp_pImplStatus[u16DevId];
    MI_S32                  s32Ret;

    AO_CHECK_DEV(3190, u16DevId);
    AO_CHECK_CHANNEL_MODE(3191, enChannelMode);
    AO_CHECK_CHANNEL_SOUND_MODE(3192, enChannelMode, pDevImplStatus->stDevAttr.enSoundMode);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3196, "The status of MI AO device %d is not opened.\n", u16DevId);
        return MI_AO_ERR_NOT_PERM;
    }
    if (AO_IS_PASSTHROUGH_DEV(u16DevId) && pDevImplStatus->enAoIfIsMixing != E_MI_AO_IF_NONE)
    {
        DBG_ERR(3205, "DMA+Passthrough mixing, Passthrough Dev%d does not support the dynamic channel mode setting.\n", u16DevId);
        return MI_AO_ERR_NOT_SUPPORT;
    }
    s32Ret = MI_AO_COMMON_MhalSetChannelMode(u16DevId, enChannelMode);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3214, "MI AO device %d failed to call MI_AO_COMMON_MhalSetChannelMode, Channel Mode[%d].\n", u16DevId, enChannelMode);
        return s32Ret;
    }
    DBG_INFO(3219, "MI AO device %d call MI_AO_COMMON_MhalSetChannelMode successfully, Channel Mode[%d].\n", u16DevId, enChannelMode);
    pDevImplStatus->stDevAttr.enChannelMode = enChannelMode;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_SetChannelMode(MI_U16 u16DevId, MI_AO_ChannelMode_e enChannelMode)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(3242, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    s32Ret = _MI_AO_IMPL_SetChannelMode(u16DevId, enChannelMode);
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_AttachIf(MI_U16 u16DevId, MI_AO_If_e enAoIfs, MI_U32 u32AudioDelay)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_BOOL                 bAttachedIfs[32] = {0};

    AO_CHECK_DEV(3290, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3300, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto ERROR_RETURN;
    }
    if (_MI_AO_IMPL_WillDeviceAttachANewInterface(enAoIfs, pDevImplStatus->enAoIf, E_MI_AO_IF_I2S_A) || _MI_AO_IMPL_WillDeviceAttachANewInterface(enAoIfs, pDevImplStatus->enAoIf, E_MI_AO_IF_I2S_A_SRC))
    {
        s32Ret = _MI_AO_IMPL_CheckI2sAttrBeforeAttachIf(pDevImplStatus, 0);
        if (s32Ret != MI_SUCCESS)
        {
            goto ERROR_RETURN;
        }
    }
    if (_MI_AO_IMPL_WillDeviceAttachANewInterface(enAoIfs, pDevImplStatus->enAoIf, E_MI_AO_IF_I2S_B) || _MI_AO_IMPL_WillDeviceAttachANewInterface(enAoIfs, pDevImplStatus->enAoIf, E_MI_AO_IF_I2S_B_SRC))
    {
        s32Ret = _MI_AO_IMPL_CheckI2sAttrBeforeAttachIf(pDevImplStatus, 1);
        if (s32Ret != MI_SUCCESS)
        {
            goto ERROR_RETURN;
        }
    }
    if (_MI_AO_IMPL_WillDeviceAttachANewInterface(enAoIfs, pDevImplStatus->enAoIf, E_MI_AO_IF_I2S_C) || _MI_AO_IMPL_WillDeviceAttachANewInterface(enAoIfs, pDevImplStatus->enAoIf, E_MI_AO_IF_I2S_C_SRC))
    {
        s32Ret = _MI_AO_IMPL_CheckI2sAttrBeforeAttachIf(pDevImplStatus, 2);
        if (s32Ret != MI_SUCCESS)
        {
            goto ERROR_RETURN;
        }
    }
    s32Ret = _MI_AO_IMPL_CheckNewIfsCanAttachToDevice(pDevImplStatus, enAoIfs);
    if (s32Ret != MI_SUCCESS)
    {
        goto ERROR_RETURN;
    }
    s32Ret = _MI_AO_IMPL_AttachNewIfs(pDevImplStatus, enAoIfs, bAttachedIfs);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_AO_IMPL_DetachNewIfsWhenAttachFailed(u16DevId, bAttachedIfs);
        s32Ret = MI_AO_ERR_BUSY;
    }

ERROR_RETURN:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_DetachIf(MI_U16 u16DevId, MI_AO_If_e enAoIfs)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_U32                  i;

    AO_CHECK_DEV(3411, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3419, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto ERROR_RETURN;
    }
    for (i = E_MI_AO_IF_DAC_AB; i < E_MI_AO_IF_MAX; i <<= 1)
    {
        if (enAoIfs & i)
        {
            s32Ret = _MI_AO_IMPL_DetachIf(u16DevId, i);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(3431, "MI AO device %d failed to detach %x.\n", u16DevId, i);
            }
            else
            {
                DBG_INFO(3435, "MI AO device %d detach %x successfully.\n", u16DevId, i);
            }
        }
    }

ERROR_RETURN:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_QueryDmaBufferStatus(MI_U16 u16DevId, MI_U32 *pu32DmaBufferSize, MI_U32 *pu32CurrentLen)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_U32                  u32CurrentLen;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(3461, u16DevId);
    AO_CHECK_PTR(3462, pu32DmaBufferSize);
    AO_CHECK_PTR(3463, pu32CurrentLen);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(3477, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    DBG_INFO(3482, "MI_AO_COMMON_MhalGetCurrDataLen dev[%d] len[%d]\n", u16DevId, &u32CurrentLen);
    s32Ret = MI_AO_COMMON_MhalGetCurrDataLen(u16DevId, &u32CurrentLen);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3486, "Dev%d MI_AO_COMMON_MhalGetCurrDataLen failed.\n", u16DevId);
        DBG_ERR(3487, "MI AO device %d failed to call MI_AO_COMMON_MhalGetCurrDataLen.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    DBG_INFO(3492, "MI AO device %d call MI_AO_COMMON_MhalGetCurrDataLen successfully.Dma buffer size[%d], current avail size[%d]\n", u16DevId, pDevImplStatus->stDmaBufInfo.u32BufSize,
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

    AO_CHECK_DEV(3519, u16DevId);
    AO_CHECK_PTR(3520, pu64DevBufPhyAddr);
    AO_CHECK_PTR(3521, pu32BufferSize);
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

    AO_CHECK_DEV(3555, u16DevId);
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
        DBG_ERR(3574, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    pDevImplStatus->u32LastAppWriteSize = u32Size;
    enAoDma                             = MI_AO_COMMON_MiDevToMhalDev(u16DevId);
    u8Bytes                             = _MI_AO_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    u8ChnCnt                            = _MI_AO_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    if (u32Size > pDevImplStatus->stTmpBufInfo.u32BufSize)
    {
        DBG_ERR(3580, "MI AO device %d, data size[%d] is larger than the buffer[%d].\n", u16DevId, u32Size, pDevImplStatus->stTmpBufInfo.u32BufSize);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    if (u32Size % (u8Bytes * u8ChnCnt) != 0)
    {
        DBG_ERR(3585, "MI AO device %d, amount of data without sample alignment, data size[%d], sample alignment[%d].\n", u16DevId, u32Size, u8Bytes * u8ChnCnt);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto exit;
    }
    if (pDevImplStatus->bXrun)
    {
        DBG_INFO(3593, "MHAL_AUDIO_AO_PrepareToRestart enAoDma[%d].\n", enAoDma);
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_PrepareToRestart(enAoDma);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3597, "MI AO device %d failed to call MHAL_AUDIO_AO_PrepareToRestart.\n", u16DevId);
            s32Ret = MI_AO_ERR_NOT_SUPPORT;
            goto exit;
        }
        pDevImplStatus->bStartDma = FALSE;
        pDevImplStatus->bXrun     = FALSE;
    }
    DBG_INFO(3605, "MHAL_AUDIO_AO_Write_Data enAoDma[%d] pWrBuffer[%p] u32Size[%d].\n", enAoDma, pDevImplStatus->stTmpBufInfo.pBufVirAddr, u32Size);
    s32WriteSize = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_Write_Data(enAoDma, pDevImplStatus->stTmpBufInfo.pBufVirAddr, u32Size);
    if (s32WriteSize > 0)
    {
        pDevImplStatus->u64WriteTotalSize += s32WriteSize;
        if (_MI_AO_IMPL_HasDataToStart(pDevImplStatus) && !pDevImplStatus->bStartDma && !pDevImplStatus->bPauseDma)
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
        }
        if (pDevImplStatus->bDumpEnable)
        {
            _MI_AO_IMPL_DumpPcmData(pDevImplStatus, pDevImplStatus->stTmpBufInfo.pBufVirAddr, u32Size);
        }
        pDevImplStatus->u64WriteTotalFrmCnt++;
        s32Ret = MI_SUCCESS;
    }
    else
    {
        DBG_INFO(3642, "MHAL_AUDIO_AO_PrepareToRestart enAoDma[%d].\n", enAoDma);
        s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_PrepareToRestart(enAoDma);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3646, "MI AO device %d failed to call MHAL_AUDIO_AO_PrepareToRestart.\n", u16DevId);
            s32Ret = MI_AO_ERR_NOT_SUPPORT;
            goto exit;
        }
        pDevImplStatus->bStartDma = FALSE;
    }

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevWriteLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Start(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(3674, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3687, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    if (pDevImplStatus->bPauseDma)
    {
        DBG_ERR(3692, "MI AO device %d is paused.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    s32Ret = _MI_AO_IMPL_StartDma(u16DevId);
    if (s32Ret == MI_SUCCESS)
    {
        pDevImplStatus->bStartDma = TRUE;
    }
    else
    {
        pDevImplStatus->bStartDma = FALSE;
        s32Ret                    = MI_AO_ERR_BUSY;
    }

exit:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Stop(MI_U16 u16DevId)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(3722, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3735, "The status of MI AO device %d is not opened.\n", u16DevId);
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

    AO_CHECK_DEV(3766, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3780, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    if (pDevImplStatus->bPauseDma == FALSE)
    {
        if (pDevImplStatus->bXrun == FALSE)
        {
            s32Ret = _MI_AO_IMPL_PauseDma(u16DevId);
        }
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

    AO_CHECK_DEV(3805, u16DevId);
    if (AO_IS_PASSTHROUGH_DEV(u16DevId))
    {
        return MI_AO_ERR_NOT_PERM;
    }
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_OPENED)
    {
        DBG_ERR(3819, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    if (pDevImplStatus->bPauseDma == TRUE)
    {
        if (pDevImplStatus->bStartDma)
        {
            s32Ret = _MI_AO_IMPL_ResumeDma(u16DevId);
        }
        else if (pDevImplStatus->bXrun == FALSE && _MI_AO_IMPL_HasDataToStart(pDevImplStatus))
        {
            s32Ret = _MI_AO_IMPL_StartDma(u16DevId);
            if (s32Ret == MI_SUCCESS)
            {
                pDevImplStatus->bStartDma = TRUE;
            }
        }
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

    AO_CHECK_DEV(3856, u16DevId);
    AO_CHECK_GAIN(3857, s16LeftVolume);
    AO_CHECK_GAIN(3858, s16RightVolume);
    AO_CHECK_FADING(3859, enFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(3870, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    DBG_INFO(3875, "MI_AO_COMMON_MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d] enFading[%d].\n", u16DevId, 0, s16LeftVolume, enFading);
    s32Ret = MI_AO_COMMON_MhalDpgaGain(u16DevId, 0, s16LeftVolume, enFading);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3880, "Dev%d MI_AO_COMMON_MhalDpgaGain failed.\n", u16DevId);
        DBG_ERR(3881, "MI AO device %d failed to call MI_AO_COMMON_MhalDpgaGain.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    DBG_INFO(3886, "MI AO device %d call MI_AO_COMMON_MhalDpgaGain successfully.\n", u16DevId);
    pDevImplStatus->astDpgaInfo[0].s16DpgaGain = s16LeftVolume;
    pDevImplStatus->astDpgaInfo[0].enFading    = enFading;
    pDevImplStatus->astDpgaInfo[0].bDpgaMute   = FALSE;
    DBG_INFO(3891, "MI_AO_COMMON_MhalDpgaGain dev[%d] u8ChId[%d] s16Gain[%d] enFading[%d].\n", u16DevId, 1, s16RightVolume, enFading);
    s32Ret = MI_AO_COMMON_MhalDpgaGain(u16DevId, 1, s16RightVolume, enFading);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(3896, "Dev%d MI_AO_COMMON_MhalDpgaGain failed.\n", u16DevId);
        DBG_ERR(3897, "MI AO device %d failed to call MI_AO_COMMON_MhalDpgaGain.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    DBG_INFO(3902, "MI AO device %d call MI_AO_COMMON_MhalDpgaGain successfully.\n", u16DevId);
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

    AO_CHECK_DEV(3933, u16DevId);
    AO_CHECK_PTR(3934, ps16LeftVolume);
    AO_CHECK_PTR(3935, ps16RightVolume);
    AO_CHECK_PTR(3936, penFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownRead(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(3946, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    *ps16LeftVolume = pDevImplStatus->astDpgaInfo[0].s16DpgaGain;
    *ps16RightVolume = pDevImplStatus->astDpgaInfo[1].s16DpgaGain;
    *penFading = pDevImplStatus->astDpgaInfo[0].enFading;

exit:
    CamOsRwsemUpRead(&pDevImplStatus->stDevMiscLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetMute(MI_U16 u16DevId, MI_BOOL bLeftMute, MI_BOOL bRightMute, MI_AO_GainFading_e enFading)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret;

    AO_CHECK_DEV(3979, u16DevId);
    AO_CHECK_FADING(3980, enFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(3991, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    DBG_INFO(3996, "MI_AO_COMMON_MhalDpgaMute dev[%d] u8ChId[%d] bEnable[%d] enFading[%d].\n", u16DevId, 0, bLeftMute, enFading);
    s32Ret = MI_AO_COMMON_MhalDpgaMute(u16DevId, 0, bLeftMute, enFading);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4001, "Dev%d MI_AO_COMMON_MhalDpgaMute failed.\n", u16DevId);
        DBG_ERR(4002, "MI AO device %d failed to call MI_AO_COMMON_MhalDpgaMute.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    DBG_INFO(4007, "MI AO device %d call MI_AO_COMMON_MhalDpgaMute successfully.\n", u16DevId);
    pDevImplStatus->astDpgaInfo[0].bDpgaMute = bLeftMute;
    pDevImplStatus->astDpgaInfo[0].enFading  = enFading;
    DBG_INFO(4011, "MI_AO_COMMON_MhalDpgaMute dev[%d] u8ChId[%d] bEnable[%d] enFading[%d].\n", u16DevId, 1, bRightMute, enFading);
    s32Ret = MI_AO_COMMON_MhalDpgaMute(u16DevId, 1, bRightMute, enFading);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4016, "Dev%d MI_AO_COMMON_MhalDpgaMute failed.\n", u16DevId);
        DBG_ERR(4017, "MI AO device %d failed to call MI_AO_COMMON_MhalDpgaMute.\n", u16DevId);
        s32Ret = MI_AO_ERR_BUSY;
        goto exit;
    }
    DBG_INFO(4022, "MI AO device %d call MI_AO_COMMON_MhalDpgaMute successfully.\n", u16DevId);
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

    AO_CHECK_DEV(4051, u16DevId);
    AO_CHECK_PTR(4052, pbLeftMute);
    AO_CHECK_PTR(4053, pbRightMute);
    AO_CHECK_PTR(4054, penFading);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    CamOsRwsemDownRead(&pDevImplStatus->stDevMiscLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(4063, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_PERM;
        goto exit;
    }
    *pbLeftMute = pDevImplStatus->astDpgaInfo[0].bDpgaMute;
    *pbRightMute = pDevImplStatus->astDpgaInfo[1].bDpgaMute;
    *penFading = pDevImplStatus->astDpgaInfo[0].enFading;

exit:
    CamOsRwsemUpRead(&pDevImplStatus->stDevMiscLock);
    CamOsRwsemUpRead(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_SetIfVolume(MI_AO_If_e enAoIf, MI_S16 s16LeftVolume, MI_S16 s16RightVolume)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(4093, enAoIf);
    DBG_INFO(4094, "MI_AO_COMMON_MhalSetIfGain enAoIf[%d] s16IfGain[%d,%d].\n", enAoIf, s16LeftVolume, s16RightVolume);
    if (MI_AO_COMMON_MhalSetIfGain(enAoIf, s16LeftVolume, s16RightVolume) != MI_SUCCESS)
    {
        DBG_ERR(4098, "enAoIf[%d] MI_AO_COMMON_MhalSetIfGain failed.\n", enAoIf);
        DBG_ERR(4099, "MI AO device failed to call MI_AO_COMMON_MhalSetIfGain.\n");
        return MI_AO_ERR_BUSY;
    }
    DBG_INFO(4102, "MI AO device call MI_AO_COMMON_MhalSetIfGain successfully.\n");
    s8IfIdx = MI_AO_COMMON_GetIfIndex(enAoIf);
    if (s8IfIdx == -1)
    {
        DBG_ERR(4106, "MI AO device can not identify this interface[%d].\n", enAoIf);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    g_aIfInfo[s8IfIdx].stGain.s16LeftIfGain  = s16LeftVolume;
    g_aIfInfo[s8IfIdx].stGain.s16RightIfGain = s16RightVolume;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_GetIfVolume(MI_AO_If_e enAoIf, MI_S16 *ps16LeftVolume, MI_S16 *ps16RightVolume)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(4124, enAoIf);
    AO_CHECK_PTR(4125, ps16LeftVolume);
    AO_CHECK_PTR(4126, ps16RightVolume);
    s8IfIdx = MI_AO_COMMON_GetIfIndex(enAoIf);
    if (s8IfIdx == -1)
    {
        DBG_ERR(4131, "MI AO device can not identify this interface[%d].\n", enAoIf);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    *ps16LeftVolume  = g_aIfInfo[s8IfIdx].stGain.s16LeftIfGain;
    *ps16RightVolume = g_aIfInfo[s8IfIdx].stGain.s16RightIfGain;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_SetIfMute(MI_AO_If_e enAoIf, MI_BOOL bLeftMute, MI_BOOL bRightMute)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(4154, enAoIf);
    DBG_INFO(4155, "MI_AO_COMMON_MhalSetIfMute enAoIf[%d] bEnable[%d,%d].\n", enAoIf, bLeftMute, bRightMute);
    if (MI_AO_COMMON_MhalSetIfMute(enAoIf, bLeftMute, bRightMute) != MI_SUCCESS)
    {
        DBG_ERR(4159, "enAoIf[%d] MI_AO_COMMON_MhalSetIfMute failed.\n", enAoIf);
        DBG_ERR(4160, "MI AO device failed to call MI_AO_COMMON_MhalSetIfMute.\n");
        return MI_AO_ERR_BUSY;
    }
    DBG_INFO(4163, "MI AO device call MI_AO_COMMON_MhalSetIfMute successfully.\n");
    s8IfIdx = MI_AO_COMMON_GetIfIndex(enAoIf);
    if (s8IfIdx == -1)
    {
        DBG_ERR(4166, "MI AO device can not identify this interface[%d].\n", enAoIf);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    g_aIfInfo[s8IfIdx].stMute.bLeftMute  = bLeftMute;
    g_aIfInfo[s8IfIdx].stMute.bRightMute = bRightMute;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_GetIfMute(MI_AO_If_e enAoIf, MI_BOOL *pbLeftMute, MI_BOOL *pbRightMute)
{
    MI_S8 s8IfIdx;

    AO_CHECK_IF(4179, enAoIf);
    AO_CHECK_PTR(4180, pbLeftMute);
    AO_CHECK_PTR(4181, pbRightMute);
    s8IfIdx = MI_AO_COMMON_GetIfIndex(enAoIf);
    if (s8IfIdx == -1)
    {
        DBG_ERR(4184, "MI AO device can not identify this interface[%d].\n", enAoIf);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    *pbLeftMute  = g_aIfInfo[s8IfIdx].stMute.bLeftMute;
    *pbRightMute = g_aIfInfo[s8IfIdx].stMute.bRightMute;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_SetI2sConfig(MI_AO_If_e enAoIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32              s32Ret;
    MI_S32              s32I2sSet;
    MHAL_AUDIO_I2sCfg_t stI2sCfg;
    MHAL_AO_IF_e        enMhalIf;
    char                ifStr[32];
    MHAL_AO_IF_e        enMhalIfL, enMhalIfR;

    AO_CHECK_IF(4204, enAoIf);
    AO_CHECK_I2S_IF(4205, enAoIf);
    AO_CHECK_PTR(4206, pstConfig);
    AO_CHECK_I2S_SAMPLE_RATE(4207, pstConfig->enSampleRate);
    AO_CHECK_I2S_MODE(4208, pstConfig->enMode);
    AO_CHECK_I2S_SLOTS(4234, pstConfig);
    AO_CHECK_I2S_BITWIDTH(4249, pstConfig->enBitWidth);
    AO_CHECK_I2S_MCLK(4250, pstConfig->enMclk);
    s32I2sSet = MI_AO_COMMON_I2sIfToI2sSet(enAoIf);
    if (pstConfig->enMode <= E_MI_AUDIO_I2S_MODE_I2S_SLAVE)
    {
        pstConfig->u32TdmSlots = 2;
    }
    if (g_au8I2sTxRefCnt[s32I2sSet])
    {
        if (CamOsMemcmp(pstConfig, &g_aI2sTxConfig[s32I2sSet].stExteCfg, sizeof(*pstConfig)) != 0)
        {
            DBG_ERR(4259, "MI_AO I2S TX %c in use.\n", 'A' + s32I2sSet);
            return MI_AO_ERR_BUSY;
        }
        return MI_SUCCESS;
    }
    MI_AO_COMMON_GetMhalIfFromMiIf(enAoIf, &enMhalIfL, &enMhalIfR);
    enMhalIf = enMhalIfL;
    CamOsMemset(&stI2sCfg, 0, sizeof(stI2sCfg));
    stI2sCfg.enMode      = _MI_AO_IMPL_MiI2sModeToMhalI2sMode(pstConfig->enMode);
    stI2sCfg.enWidth     = _MI_AO_IMPL_MiI2sBitWidthToMhalI2sBitWidth(pstConfig->enBitWidth);
    stI2sCfg.enFmt       = _MI_AO_IMPL_MiI2sFormatToMhalI2sFormat(pstConfig->enFormat);
    stI2sCfg.enRate      = _MI_AO_IMPL_MiSampleRateToMhalSampleRate(pstConfig->enSampleRate);
    stI2sCfg.enMck       = _MI_AO_IMPL_MiI2sMclkToMhalI2sMclk(pstConfig->enMclk);
    stI2sCfg.en4WireMode = pstConfig->bSyncClock ? E_MHAL_AUDIO_4WIRE_ON : E_MHAL_AUDIO_4WIRE_OFF;
    stI2sCfg.u16Channels = pstConfig->u32TdmSlots;
    DBG_INFO(4284, "MHAL_AUDIO_AO_If_Setting enAoIf[%d] enMode[%d] enWidth[%d] enFmt[%d] enRate[%d]    enMck[%d] en4WireMode[%d] u16Channels[%d].\n", enMhalIf, stI2sCfg.enMode, stI2sCfg.enWidth,
             stI2sCfg.enFmt, stI2sCfg.enRate, stI2sCfg.enMck, stI2sCfg.en4WireMode, stI2sCfg.u16Channels);
    stI2sCfg.bDetailNeed = g_aI2sTxConfig[s32I2sSet].stInteCfg.bDetailNeed;
    stI2sCfg.bWsFmt      = g_aI2sTxConfig[s32I2sSet].stInteCfg.bWsFmt;
    stI2sCfg.bWsInv      = g_aI2sTxConfig[s32I2sSet].stInteCfg.bWsInv;
    stI2sCfg.nWsWidth    = g_aI2sTxConfig[s32I2sSet].stInteCfg.u8WsWidth;
    stI2sCfg.bBckInv     = g_aI2sTxConfig[s32I2sSet].stInteCfg.bBckInv;
    stI2sCfg.nShortFF    = g_aI2sTxConfig[s32I2sSet].stInteCfg.u8ShortFF;
    DBG_INFO(4297, "MHAL_AUDIO_AO_If_Setting enAoIf[%d] bDetailNeed[%d] bWsFmt[%d] bWsInv[%d] nWsWidth[%d] bBckInv[%d] nShortFF[%d].\n", enMhalIf, stI2sCfg.bDetailNeed, stI2sCfg.bWsFmt,
             stI2sCfg.bWsInv, stI2sCfg.nWsWidth, stI2sCfg.bBckInv, stI2sCfg.nShortFF);
    s32Ret = MHAL_AUDIO_GetInternalApi()->pMHAL_AUDIO_AO_If_Setting(enMhalIf, &stI2sCfg);
    if (s32Ret == MI_SUCCESS)
    {
        g_aI2sTxConfig[s32I2sSet].stExteCfg = *pstConfig;
        _MI_AO_IMPL_UpdateIfStatus(enAoIf, E_MI_AO_IF_STATUS_CONFIGURED);
    }
    else
    {
        CamOsMemset(ifStr, 0, sizeof(ifStr));
        MI_AO_COMMON_IfToStr(enAoIf, ifStr, sizeof(ifStr));
        DBG_ERR(4313, "MI AO failed to set config to %s.\n", ifStr);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
    }
    return s32Ret;
}

MI_S32 MI_AO_IMPL_GetI2sConfig(MI_AO_If_e enAoIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32 s32I2sSet;

    AO_CHECK_IF(4329, enAoIf);
    AO_CHECK_I2S_IF(4330, enAoIf);
    AO_CHECK_PTR(4331, pstConfig);
    s32I2sSet  = MI_AO_COMMON_I2sIfToI2sSet(enAoIf);
    *pstConfig = g_aI2sTxConfig[s32I2sSet].stExteCfg;
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_AdjustSpeed(MI_U16 u16DevId, MI_S32 s32Speed)
{
    AO_CHECK_DEV(4346, u16DevId);
    return MI_SUCCESS;
}

MI_S32 MI_AO_IMPL_GetLatency(MI_U16 u16DevId, MI_U32 *pu32Latency)
{
    _MI_AO_DevImplStatus_t *pDevImplStatus;
    MI_S32                  s32Ret = MI_SUCCESS;

    AO_CHECK_DEV(4361, u16DevId);
    AO_CHECK_PTR(4362, pu32Latency);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownRead(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus == E_MI_AO_STATUS_UNINIT)
    {
        DBG_ERR(4368, "The status of MI AO device %d is not opened.\n", u16DevId);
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
    MI_S32                   s32Ret;
    MI_AO_Attr_t             stAoAttr = {0};
    MI_BOOL                  abCheckPass[AO_MAX_I2S_TX_NUM];
    MI_U8                    u8I2sTxIdx;
    MI_AO_If_e               enAoIfs, enAoI2sIf;
    MI_AUDIO_I2sConfig_t     astI2sConfig[AO_MAX_I2S_TX_NUM] = {{0}};
    cJSON                   *pRoot;
    _MI_AO_DevImplStatus_t  *pDevImplStatus;
    _MI_AO_UserCfgMiscInfo_t stUserMiscInfo;

    AO_CHECK_DEV(4392, u16DevId);
    AO_CHECK_PTR(4393, pu8Path);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    pRoot          = MI_COMMON_CJSON_Load(pu8Path);
    if (pRoot == NULL)
    {
        DBG_ERR(4402, "MI AO device %d failed to load config file[%s].\n", u16DevId, pu8Path);
        return MI_AO_ERR_ILLEGAL_PARAM;
    }
    s32Ret = _MI_AO_IMPL_ParseDevAttrFromCfgFile(pRoot, &stAoAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4410, "MI AO device %d failed to parse device attr from config file[%s].\n", u16DevId, pu8Path);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto FREE_JSON;
    }
    DBG_INFO(4414, "Dev%d enFormat[%d] enSoundMode[%d] enSampleRate[%d] u32PeriodSize[%d] enChannelMode[%d]                    enMixerSampleRate[%d].\n", u16DevId, stAoAttr.enFormat,
             stAoAttr.enSoundMode, stAoAttr.enSampleRate, stAoAttr.u32PeriodSize, stAoAttr.enChannelMode, stAoAttr.enMixerSampleRate);
    s32Ret = _MI_AO_IMPL_ParseIfFromCfgFile(pRoot, &enAoIfs);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4424, "MI AO device %d failed to find \"DEV:enAoIfs\" in config file[%s].\n", u16DevId, pu8Path);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto FREE_JSON;
    }
    if (!_MI_AO_IMPL_CheckIfsAttachToDeviceWithDeviceSampleRate(u16DevId, &stAoAttr, enAoIfs))
    {
        DBG_ERR(4431, "MI AO device %d can not attach interfaces[%d].\n", u16DevId, enAoIfs);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto FREE_JSON;
    }
    for (u8I2sTxIdx = 0; u8I2sTxIdx < AO_MAX_I2S_TX_NUM; u8I2sTxIdx++)
    {
        s32Ret = _MI_AO_IMPL_ParseI2sTxAttrFromCfgFile(pRoot, u8I2sTxIdx, &astI2sConfig[u8I2sTxIdx]);
        if (s32Ret == MI_SUCCESS)
        {
            abCheckPass[u8I2sTxIdx] = TRUE;
        }
        else
        {
            abCheckPass[u8I2sTxIdx] = FALSE;
        }
    }
    CamOsMemset(&stUserMiscInfo, 0, sizeof(stUserMiscInfo));
    s32Ret = _MI_AO_IMPL_ParseUserMiscInfoFromCfgFile(pRoot, &stUserMiscInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4452, "MI AO device %d failed to parser \"MISC:xxx\" in config file[%s].\n", u16DevId, pu8Path);
        s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
        goto FREE_JSON;
    }
    CamOsMemcpy(&pDevImplStatus->stUserCfgMiscInfo, &stUserMiscInfo, sizeof(stUserMiscInfo));
    s32Ret = MI_AO_IMPL_Open(u16DevId, &stAoAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4464, "MI AO device %d failed to open device.\n", u16DevId);
        goto FREE_JSON;
    }
    for (u8I2sTxIdx = 0; u8I2sTxIdx < AO_MAX_I2S_TX_NUM; u8I2sTxIdx++)
    {
        enAoI2sIf = E_MI_AO_IF_I2S_A << u8I2sTxIdx;
        if (enAoIfs & enAoI2sIf)
        {
            if (abCheckPass[u8I2sTxIdx])
            {
                DBG_INFO(4490,
                         "Dev%d I2sTx[%d] enMode[%d] enBitWidth[%d] enFormat[%d] enSampleRate[%d]                     enMclk[%d] bSyncClock[%d] u32TdmSlots[%d].\n",
                         u16DevId, u8I2sTxIdx, astI2sConfig[u8I2sTxIdx].enMode, astI2sConfig[u8I2sTxIdx].enBitWidth, astI2sConfig[u8I2sTxIdx].enFormat,
                         astI2sConfig[u8I2sTxIdx].enSampleRate, astI2sConfig[u8I2sTxIdx].enMclk, astI2sConfig[u8I2sTxIdx].bSyncClock, astI2sConfig[u8I2sTxIdx].u32TdmSlots);
                s32Ret = MI_AO_IMPL_SetI2sConfig(enAoI2sIf, &astI2sConfig[u8I2sTxIdx]);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(4500, "MI AO device %d failed to set I2s config to interface %d.\n", u16DevId, enAoI2sIf);
                    goto CLOSE_DEV;
                }
            }
            else
            {
                DBG_ERR(4506, "MI AO I2S TX %d attr Check failure.\n", u8I2sTxIdx);
                s32Ret = MI_AO_ERR_ILLEGAL_PARAM;
                goto CLOSE_DEV;
            }
        }
    }
    s32Ret = MI_AO_IMPL_AttachIf(u16DevId, enAoIfs, 0);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(4516, "MI AO device %d failed to attach if.\n", u16DevId);
        goto CLOSE_DEV;
    }
    goto FREE_JSON;

CLOSE_DEV:
    MI_AO_IMPL_Close(u16DevId);
FREE_JSON:
    MI_COMMON_CJSON_Delete(pRoot);
    return s32Ret;
}

MI_S32 MI_AO_IMPL_Dup(MI_U16 u16DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AO_DevImplStatus_t *pDevImplStatus;

    AO_CHECK_DEV(4544, u16DevId);
    pDevImplStatus = &gp_pImplStatus[u16DevId];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevStatusLock);
    if (pDevImplStatus->eDevStatus != E_MI_AO_STATUS_UNINIT)
    {
        pDevImplStatus->u8RefCnt++;
    }
    else
    {
        DBG_ERR(4557, "The status of MI AO device %d is not opened.\n", u16DevId);
        s32Ret = MI_AO_ERR_NOT_INIT;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stDevStatusLock);
    return s32Ret;
}
