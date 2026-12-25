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
#include "mi_ai_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "../../mhal/include/aio/mhal_audio_common.h"
#include "../../mhal/include/common/mhal_common.h"
#include "../../mhal/include/aio/mhal_audio_datatype.h"
#include "../../mhal/include/aio/mhal_audio.h"
#include "../../mhal/include/common/mhal_cmdq.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_ai_datatype_internal.h"
#include "mi_ai_impl.h"

#define MI_AI_MAX_DEV_NUM              1
#define MI_AI_MAX_PASSTHROUGH_DEV_NUM  2
#define MI_AI_IMPL_DEV_NUM             (MI_AI_MAX_DEV_NUM + MI_AI_MAX_PASSTHROUGH_DEV_NUM)
#define MI_AI_PASSTHROUGH_DEV_START    8
#define MI_AI_MAX_DEV_ID               (MI_AI_PASSTHROUGH_DEV_START + MI_AI_MAX_PASSTHROUGH_DEV_NUM)
#define MI_AI_MAX_I2S_RX_NUM           1
#define MI_AI_MAX_IF_SLOT              4
#define MI_AI_DUMP_PATH_LEN            256
#define MI_AI_MIN_DPGA_GAIN            (-60)
#define MI_AI_MAX_DPGA_GAIN            30

#define AI_COLOR_RED    "\x1b[1;31m"
#define AI_COLOR_YELLOW "\x1b[1;33m"
#define AI_COLOR_CYAN   "\x1b[1;36m"

#define AI_PRINT(level, logv, color, line, fmt, args...) \
    MI_SYS_Proc_Print(level, logv, "", color, fmt, IS_PRINT_MATCH_ai, "", "", line, ##args)
#define AI_ERR(line, fmt, args...)  AI_PRINT(1, 1, AI_COLOR_RED, line, fmt, ##args)
#define AI_WARN(line, fmt, args...) AI_PRINT(2, 2, AI_COLOR_YELLOW, line, fmt, ##args)
#define AI_ENTER(line)              AI_PRINT(3, 8, AI_COLOR_CYAN, line, "Enter %s", "")
#define AI_EXIT_OK(line)            AI_PRINT(3, 9, AI_COLOR_CYAN, line, "Exit %s", "")
#define AI_EXIT_ERR(line)           AI_PRINT(1, 10, AI_COLOR_RED, line, "Exit %s", "")

#define AI_BUG_ON(line, cond)                       \
    do                                              \
    {                                               \
        if (cond)                                   \
        {                                           \
            CamOsPrintf("[%d] BUGON!\n", line);     \
            BUG();                                  \
        }                                           \
    } while (0)

#define AI_DEV_VALID(dev) \
    ((dev) < MI_AI_MAX_DEV_NUM || ((dev) >= MI_AI_PASSTHROUGH_DEV_START && (dev) < MI_AI_MAX_DEV_ID))
#define AI_IF_VALID(aiIf) ((aiIf) > E_MI_AI_IF_NONE && (aiIf) <= E_MI_AI_IF_DMIC_A_45)
#define AI_DEV_TO_IDX(dev) ((dev) == 0 ? 0 : ((dev) == 8 ? 1 : ((dev) == 9 ? 2 : 0)))
#define AI_IF_TO_INFO_IDX(aiIf)               \
    ((aiIf) == E_MI_AI_IF_ADC_AB      ? 1     \
     : (aiIf) == E_MI_AI_IF_DMIC_A_01 ? 2     \
     : (aiIf) == E_MI_AI_IF_DMIC_A_23 ? 3     \
     : (aiIf) == E_MI_AI_IF_I2S_A_01  ? 4     \
     : (aiIf) == E_MI_AI_IF_ECHO_A    ? 5     \
     : (aiIf) == E_MI_AI_IF_DMIC_A_45 ? 6     \
                                      : 0)

#define AI_CHECK_DEV(line, dev)                                                                               \
    do                                                                                                        \
    {                                                                                                         \
        if (!AI_DEV_VALID(dev))                                                                               \
        {                                                                                                     \
            AI_ERR(line, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", "", line, dev,         \
                   MI_AI_MAX_DEV_NUM - 1);                                                                    \
            return MI_AI_ERR_INVALID_DEVID;                                                                   \
        }                                                                                                     \
    } while (0)

#define AI_CHECK_POINTER(line, ptr)                                \
    do                                                             \
    {                                                              \
        if ((ptr) == NULL)                                         \
        {                                                          \
            AI_ERR(line, "[%s:%d] null pointer.\n", "", line);     \
            return MI_AI_ERR_NULL_PTR;                             \
        }                                                          \
    } while (0)

#define AI_CHECK_CHNGRP(line, grp, cnt)                                                                         \
    do                                                                                                          \
    {                                                                                                           \
        if ((grp) >= (cnt))                                                                                     \
        {                                                                                                       \
            AI_ERR(line, "[%s:%d] invalid channel group id[%d], support device id[0, %d].\n", "", line, grp,    \
                   (cnt) - 1);                                                                                  \
            return MI_AI_ERR_INVALID_CHNGRPID;                                                                  \
        }                                                                                                       \
    } while (0)

#define AI_CHECK_CHNGRP_OR_ECHO(line, grp, cnt)                                                                 \
    do                                                                                                          \
    {                                                                                                           \
        if ((grp) >= (cnt) && (grp) != MI_AI_ECHO_CHN_GROUP_ID)                                                 \
        {                                                                                                       \
            AI_ERR(line, "[%s:%d] invalid channel group id[%d], support device id[0, %d] or [%d].\n", "", line, \
                   grp, (cnt) - 1, MI_AI_ECHO_CHN_GROUP_ID);                                                    \
            return MI_AI_ERR_INVALID_CHNGRPID;                                                                  \
        }                                                                                                       \
    } while (0)

#define AI_CHECK_IF(line, aiIf)                                              \
    do                                                                       \
    {                                                                        \
        if (!AI_IF_VALID(aiIf))                                              \
        {                                                                    \
            AI_ERR(line, "[%s:%d] invalid interface[%d].\n", "", line, aiIf);\
            return MI_AI_ERR_ILLEGAL_PARAM;                                  \
        }                                                                    \
    } while (0)

#define AI_CHECK_FORMAT(line, val)                                           \
    do                                                                       \
    {                                                                        \
        if ((val) != E_MI_AUDIO_FORMAT_PCM_S16_LE)                           \
        {                                                                    \
            AI_ERR(line, "[%s:%d] invalid format[%d].\n", "", line, val);    \
            return MI_AI_ERR_ILLEGAL_PARAM;                                  \
        }                                                                    \
    } while (0)

#define AI_CHECK_SOUND_MODE(line, val)                                                                       \
    do                                                                                                       \
    {                                                                                                        \
        if ((val) != E_MI_AUDIO_SOUND_MODE_MONO && (val) != E_MI_AUDIO_SOUND_MODE_STEREO                     \
            && (val) != E_MI_AUDIO_SOUND_MODE_4CH && (val) != E_MI_AUDIO_SOUND_MODE_6CH                      \
            && (val) != E_MI_AUDIO_SOUND_MODE_8CH)                                                           \
        {                                                                                                    \
            AI_ERR(line, "[%s:%d] invalid sound mode[%d].\n", "", line, val);                                \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                                  \
        }                                                                                                    \
    } while (0)

#define AI_CHECK_SAMPLE_RATE(line, val)                                                                      \
    do                                                                                                       \
    {                                                                                                        \
        if ((val) != E_MI_AUDIO_SAMPLE_RATE_8000 && (val) != E_MI_AUDIO_SAMPLE_RATE_16000                    \
            && (val) != E_MI_AUDIO_SAMPLE_RATE_32000 && (val) != E_MI_AUDIO_SAMPLE_RATE_48000)               \
        {                                                                                                    \
            AI_ERR(line, "[%s:%d] invalid sample rate[%d], only support 8/16/32/48K.\n", "", line, val);     \
            return MI_AI_ERR_ILLEGAL_PARAM;                                                                  \
        }                                                                                                    \
    } while (0)

#define AI_I2S_MODE_ERR                                                                                       \
    "[%s:%d] invalid I2s format enum value[%d], only supports i2s-master/i2s-slave/tdm-master/tdm-slave mode.\n"
#define AI_I2S_FMT_ERR  "[%s:%d] invalid I2s format enum value[%d], only support I2S-MSB/LEFT-JUSTIFY-MSB.\n"
#define AI_I2S_MCLK_ERR "[%s:%d] invalid I2s mclk enum value[%d].\n"
#define AI_I2S_BIT_ERR  "[%s:%d] invalid I2s bit width enum value[%d], only support 16/32bit.\n"

#define AI_CHECK_ENUM_MAX(line, val, max, fmt)          \
    do                                                  \
    {                                                   \
        if ((MI_U32)(val) > (max))                      \
        {                                               \
            AI_ERR(line, fmt, "", line, val);           \
            return MI_AI_ERR_ILLEGAL_PARAM;             \
        }                                               \
    } while (0)

MI_BOOL IS_PRINT_MATCH_ai(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_ai(void);
CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);

static MI_AI_If_e g_enDev0SupportIfs[6] = {
    E_MI_AI_IF_ADC_AB,    E_MI_AI_IF_DMIC_A_01, E_MI_AI_IF_DMIC_A_23,
    E_MI_AI_IF_DMIC_A_45, E_MI_AI_IF_I2S_A_01,  E_MI_AI_IF_ECHO_A,
};
static MI_AI_If_e *g_pDevSupportIfsArray[1] = {g_enDev0SupportIfs};
static MI_U8       g_aU8DevSupportIfCnt[1]  = {6};

static MI_AI_If_e  g_enPassthroughDev1SupportIfs[1]    = {E_MI_AI_IF_ADC_AB};
static MI_AI_If_e *g_pPassthroughDevSupportIfsArray[1] = {g_enPassthroughDev1SupportIfs};
static MI_U8       g_aU8PassthroughDevSupportIfCnt[1]  = {1};

static char *g_aIfMapToStr[41] = {
    "NONE",     "ADC_AB",   "ADC_CD",   "DMIC_A_01", "DMIC_A_23", "I2S_A_01", "I2S_A_23", "I2S_A_45", "I2S_A_67",
    "I2S_A_89", "I2S_A_ab", "I2S_A_cd", "I2S_A_ef",  "I2S_B_01",  "I2S_B_23", "I2S_B_45", "I2S_B_67", "I2S_B_89",
    "I2S_B_ab", "I2S_B_cd", "I2S_B_ef", "I2S_C_01",  "I2S_C_23",  "I2S_C_45", "I2S_C_67", "I2S_C_89", "I2S_C_ab",
    "I2S_C_cd", "I2S_C_ef", "I2S_D_01", "I2S_D_23",  "I2S_D_45",  "I2S_D_67", "I2S_D_89", "I2S_D_ab", "I2S_D_cd",
    "I2S_D_ef", "ECHO",     "HDMI",     "DMIC_A_45", "NONE",
};

static MHAL_AI_IF_e g_aMiIfMapToMhalIf[41] = {
    E_MHAL_AI_IF_NONE,           E_MHAL_AI_IF_ADC_A_0_B_0,    E_MHAL_AI_IF_ADC_C_0_D_0,
    E_MHAL_AI_IF_DMIC_A_0_1,     E_MHAL_AI_IF_DMIC_A_2_3,     E_MHAL_AI_IF_I2S_RX_A_0_1,
    E_MHAL_AI_IF_I2S_RX_A_2_3,   E_MHAL_AI_IF_I2S_RX_A_4_5,   E_MHAL_AI_IF_I2S_RX_A_6_7,
    E_MHAL_AI_IF_I2S_RX_A_8_9,   E_MHAL_AI_IF_I2S_RX_A_10_11, E_MHAL_AI_IF_I2S_RX_A_12_13,
    E_MHAL_AI_IF_I2S_RX_A_14_15, E_MHAL_AI_IF_I2S_RX_B_0_1,   E_MHAL_AI_IF_I2S_RX_B_2_3,
    E_MHAL_AI_IF_I2S_RX_B_4_5,   E_MHAL_AI_IF_I2S_RX_B_6_7,   E_MHAL_AI_IF_I2S_RX_B_8_9,
    E_MHAL_AI_IF_I2S_RX_B_10_11, E_MHAL_AI_IF_I2S_RX_B_12_13, E_MHAL_AI_IF_I2S_RX_B_14_15,
    E_MHAL_AI_IF_I2S_RX_C_0_1,   E_MHAL_AI_IF_I2S_RX_C_2_3,   E_MHAL_AI_IF_I2S_RX_C_4_5,
    E_MHAL_AI_IF_I2S_RX_C_6_7,   E_MHAL_AI_IF_I2S_RX_C_8_9,   E_MHAL_AI_IF_I2S_RX_C_10_11,
    E_MHAL_AI_IF_I2S_RX_C_12_13, E_MHAL_AI_IF_I2S_RX_C_14_15, E_MHAL_AI_IF_I2S_RX_D_0_1,
    E_MHAL_AI_IF_I2S_RX_D_2_3,   E_MHAL_AI_IF_I2S_RX_D_4_5,   E_MHAL_AI_IF_I2S_RX_D_6_7,
    E_MHAL_AI_IF_I2S_RX_D_8_9,   E_MHAL_AI_IF_I2S_RX_D_10_11, E_MHAL_AI_IF_I2S_RX_D_12_13,
    E_MHAL_AI_IF_I2S_RX_D_14_15, E_MHAL_AI_IF_ECHO_A_0_1,     E_MHAL_AI_IF_HDMI_A_0_1,
    E_MHAL_AI_IF_DMIC_A_4_5,     E_MHAL_AI_IF_NONE,
};

int AIDmaBufferSize;
module_param(AIDmaBufferSize, int, 0644);
int ThreadPriority = 98;
module_param(ThreadPriority, int, 0644);

static inline MI_BOOL _MI_AI_IMPL_IsNormalDevice(MI_U16 u16DevId);

static inline MI_U32 _MI_AI_IMPL_FormatToBytes(MI_AUDIO_Format_e enFormat)
{
    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
            return 2;
        default:
            return 0;
    }
}

static MI_U32 _MI_AI_IMPL_SoundModeToChannelCount(MI_AUDIO_SoundMode_e enSoundMode)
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
        default:
            return 0;
    }
}

static MHAL_AI_Dma_e _MI_AI_IMPL_MiDevToMhalDev(MI_U16 u16DevId)
{
    switch (u16DevId)
    {
        case 8:
            return E_MHAL_AI_DMA_DIRECT_A;
        case 9:
            return E_MHAL_AI_DMA_DIRECT_B;
        default:
            return (MHAL_AI_Dma_e)u16DevId;
    }
}

static inline void _MI_AI_IMPL_CheckDevXrun(MI_U32 u16DevId)
{
    MHAL_AI_Dma_e enAiDma;

    if (u16DevId - MI_AI_PASSTHROUGH_DEV_START < MI_AI_MAX_PASSTHROUGH_DEV_NUM)
    {
        return;
    }
    if (g_pImplStatus[0].eDevStatus == E_MI_AI_STATUS_STARTED)
    {
        enAiDma = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
        if (MHAL_AUDIO_AI_IsXrun(enAiDma))
        {
            if (MHAL_AUDIO_AI_Start(enAiDma) != MI_SUCCESS)
            {
                AI_ERR(434, "enAiDma[%d] MHAL_AUDIO_AI_Start failed.\n", enAiDma);
            }
            AI_WARN(436, "MI AI device%d XRUN!!!\n", u16DevId);
        }
    }
}

static inline MI_S32 _MI_AI_IMPL_I2sIfToI2sSet(MI_AI_If_e enAiI2sIf)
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

static inline MI_U16 _MI_AI_IMPL_GetDevFromDevImplStatus(const _MI_AI_DevImplStatus_t *const pDevImplStatus)
{
    MI_U32 i;

    for (i = 0; i < MI_AI_MAX_DEV_ID; i++)
    {
        if (pDevImplStatus == &g_pImplStatus[AI_DEV_TO_IDX(i)])
        {
            return i;
        }
    }
    AI_BUG_ON(501, TRUE);
    return 0;
}

static inline MI_S32 _MI_AI_IMPL_IfToStr(MI_AI_If_e enAiIf, char *ifStr, MI_U32 u32StrBufSize)
{
    AI_CHECK_IF(515, enAiIf);
    snprintf(ifStr, u32StrBufSize - 1, "%s", g_aIfMapToStr[enAiIf]);
    return MI_SUCCESS;
}

static inline MHAL_AI_IF_e _MI_AI_IMPL_MiIfToMhalIf(MI_AI_If_e enAiIf)
{
    return g_aMiIfMapToMhalIf[enAiIf];
}

static inline MHAL_AUDIO_I2sMode_e _MI_AI_IMPL_MiI2sModeToMhalI2sMode(MI_AUDIO_I2sMode_e enMode)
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

static inline MHAL_AUDIO_BitWidth_e _MI_AI_IMPL_MiI2sBitWidthToMhalI2sBitWidth(MI_AUDIO_I2sBitWidth_e enBitWidth)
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

static inline MHAL_AUDIO_BitWidth_e _MI_AI_IMPL_MiFormatToMhalBitWidth(MI_AUDIO_Format_e enFormat)
{
    switch (enFormat)
    {
        case E_MI_AUDIO_FORMAT_PCM_S16_LE:
            return E_MHAL_AUDIO_BITWIDTH_16;
        default:
            return -1;
    }
}

static MHAL_AUDIO_I2sFmt_e _MI_AI_IMPL_MiI2sFormatToMhalI2sFormat(MI_AUDIO_I2sFormat_e enFormat)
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

static MHAL_AUDIO_Rate_e _MI_AI_IMPL_MiSampleRateToMhalSampleRate(MI_AUDIO_SampleRate_e enSampleRate)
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

static inline MHAL_AUDIO_I2sMck_e _MI_AI_IMPL_MiI2sMclkToMhalI2sMclk(MI_AUDIO_I2sMclk_e enMclk)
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

static MI_BOOL _MI_AI_IMPL_FindIf(MI_AI_If_e enAiIf, MI_AUDIO_DEV *const pDevId)
{
    MI_AUDIO_DEV            DevId;
    MI_U32                  u32IfIdx;
    MI_BOOL                 bFound = FALSE;
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    for (DevId = 0; DevId < MI_AI_MAX_DEV_ID - 1; DevId++)
    {
        pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(DevId)];
        for (u32IfIdx = 0; u32IfIdx < MI_AI_MAX_IF_SLOT; u32IfIdx++)
        {
            if (pDevImplStatus->aenAiIfs[u32IfIdx] == enAiIf)
            {
                bFound  = TRUE;
                *pDevId = DevId;
                break;
            }
        }
    }
    return bFound;
}

static inline MI_S32 _MI_AI_IMPL_DevStatusToStr(_MI_AI_Dev_Status_e enDevStatus, char *statusStr, MI_U32 u32StrBufSize)
{
    AI_CHECK_ENUM_MAX(752, enDevStatus, E_MI_AI_STATUS_STARTED, "[%s:%d] invalid device status[%d].\n");
    switch (enDevStatus)
    {
        case E_MI_AI_STATUS_UNINIT:
            strcpy(statusStr, "uninit");
            break;
        case E_MI_AI_STATUS_OPENED:
            strcpy(statusStr, "opened");
            break;
        case E_MI_AI_STATUS_ATTACHED:
            strcpy(statusStr, "attached");
            break;
        case E_MI_AI_STATUS_STARTED:
            strcpy(statusStr, "started");
            break;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AI_IMPL_AudioFormatToStr(MI_AUDIO_Format_e enFormat, char *formatStr, MI_U32 u32StrBufSize)
{
    AI_CHECK_FORMAT(791, enFormat);
    strcpy(formatStr, "S16_LE");
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AI_IMPL_AudioSoundModeToStr(MI_AUDIO_SoundMode_e enMode, char *soundModeStr,
                                                     MI_U32 u32StrBufSize)
{
    AI_CHECK_SOUND_MODE(824, enMode);
    switch (enMode)
    {
        case E_MI_AUDIO_SOUND_MODE_MONO:
            strcpy(soundModeStr, "Mono");
            break;
        case E_MI_AUDIO_SOUND_MODE_STEREO:
            strcpy(soundModeStr, "Stereo");
            break;
        case E_MI_AUDIO_SOUND_MODE_4CH:
            strcpy(soundModeStr, "4Ch");
            break;
        case E_MI_AUDIO_SOUND_MODE_6CH:
            strcpy(soundModeStr, "6Ch");
            break;
        case E_MI_AUDIO_SOUND_MODE_8CH:
            strcpy(soundModeStr, "8Ch");
            break;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AI_IMPL_I2sModeToStr(MI_AUDIO_I2sMode_e enMode, char *modeStr, MI_U32 u32StrBufSize)
{
    AI_CHECK_ENUM_MAX(868, enMode, E_MI_AUDIO_I2S_MODE_TDM_SLAVE, AI_I2S_MODE_ERR);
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

static inline MI_S32 _MI_AI_IMPL_I2sFormatToStr(MI_AUDIO_I2sFormat_e enFormat, char *formatStr, MI_U32 u32StrBufSize)
{
    AI_CHECK_ENUM_MAX(908, enFormat, E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB, AI_I2S_FMT_ERR);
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

static inline MI_S32 _MI_AI_IMPL_I2sMclkToStr(MI_AUDIO_I2sMclk_e enMclk, char *mclkStr, MI_U32 u32StrBufSize)
{
    AI_CHECK_ENUM_MAX(940, enMclk, E_MI_AUDIO_I2S_MCLK_48M, AI_I2S_MCLK_ERR);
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

static inline MI_S32 _MI_AI_IMPL_I2sBitWidthToStr(MI_AUDIO_I2sBitWidth_e enBitWidth, char *bitWidthStr,
                                                  MI_U32 u32StrBufSize)
{
    AI_CHECK_ENUM_MAX(993, enBitWidth, E_MI_AUDIO_BIT_WIDTH_32, AI_I2S_BIT_ERR);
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

static MI_S32 _MI_AI_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus    = (_MI_AI_DevImplStatus_t *)pUsrData;
    char                    devStatusStr[32]  = {0};
    char                    formatStr[32]     = {0};
    char                    soundModeStr[32]  = {0};
    char                    ifStr[16]         = {0};
    MI_U8                   u8AiIfIdx         = 0;
    MI_U8                   u8I2sRxIdx        = 0;
    MI_BOOL                 bUseI2sRx[MI_AI_MAX_I2S_RX_NUM] = {FALSE};
    char                    i2sModeStr[16]    = {0};
    char                    i2sMclkStr[16]    = {0};
    char                    i2sFmtStr[16]     = {0};
    char                    i2sBitWidthStr[16] = {0};
    MI_U32                  u32DmaBusySize    = 0;
    MI_U32                  u32DmaFreeSize    = 0;
    MHAL_AI_Dma_e           enAiDma;
    _MI_AI_IMPL_IfInfo_t   *pstIfInfo;

    _MI_AI_IMPL_DevStatusToStr(pDevImplStatus->eDevStatus, devStatusStr, sizeof(devStatusStr));
    _MI_AI_IMPL_AudioFormatToStr(pDevImplStatus->stDevAttr.enFormat, formatStr, sizeof(formatStr));
    _MI_AI_IMPL_AudioSoundModeToStr(pDevImplStatus->stDevAttr.enSoundMode, soundModeStr, sizeof(soundModeStr));

    enAiDma = _MI_AI_IMPL_MiDevToMhalDev(u32DevId);
    MHAL_AUDIO_AI_GetCurrDataLen(enAiDma, &u32DmaBusySize);
    u32DmaFreeSize = pDevImplStatus->u32DmaBufSize - u32DmaBusySize;

    handle.OnPrintOut(handle,
                      "\n================================= MI AI Dev%d Info =================================\n\n",
                      u32DevId);
    handle.OnPrintOut(handle,
                      "------------------------------- Start AI Dev%d Attr -------------------------------\n",
                      u32DevId);
    handle.OnPrintOut(handle, "DevStatus  Format  SoundMode  SampleRate  PeriodSize  Interleaved\n");
    handle.OnPrintOut(handle, "%-9s  %-6s  %-9s  %-10d  %-10d  %-10d\n\n", devStatusStr, formatStr, soundModeStr,
                      pDevImplStatus->stDevAttr.enSampleRate, pDevImplStatus->stDevAttr.u32PeriodSize,
                      pDevImplStatus->stDevAttr.bInterleaved);
    handle.OnPrintOut(handle, "DmaBufSize  DmaBusySize  DmaFreeSize  TmpBufSize\n");
    handle.OnPrintOut(handle, "%-10d  %-11d  %-11d  %-10d\n\n", pDevImplStatus->u32DmaBufSize, u32DmaBusySize,
                      u32DmaFreeSize, pDevImplStatus->u32TmpBufSize);
    handle.OnPrintOut(handle, "MhalChnCnt  MiChnGrpCnt  ReadCountFromMhal\n");
    handle.OnPrintOut(handle, "%-10d  %-11d  %-lld\n\n", pDevImplStatus->u8MhalChnCnt, pDevImplStatus->u8ChnGrpCnt,
                      pDevImplStatus->u64ReadDataFromMhalCount);

    for (u8AiIfIdx = 0; u8AiIfIdx < pDevImplStatus->u8MhalChnCnt / 2; u8AiIfIdx++)
    {
        memset(ifStr, 0, sizeof(ifStr));
        _MI_AI_IMPL_IfToStr(pDevImplStatus->aenAiIfs[u8AiIfIdx], ifStr, sizeof(ifStr));
        handle.OnPrintOut(handle, "If slot[%d]: %s\n", u8AiIfIdx, ifStr);
    }
    handle.OnPrintOut(handle, "\n");

    if (pDevImplStatus->enEchoAmount != E_MI_AI_ECHO_NONE)
    {
        handle.OnPrintOut(handle, "Echo Gain  \n");
        handle.OnPrintOut(handle, "(%-3d, %-3d)\n\n", pDevImplStatus->as8EchoDpgaGain[0],
                          pDevImplStatus->as8EchoDpgaGain[1]);
    }

    for (u8AiIfIdx = 0; u8AiIfIdx < pDevImplStatus->u8MhalChnCnt / 2; u8AiIfIdx++)
    {
        memset(ifStr, 0, sizeof(ifStr));
        _MI_AI_IMPL_IfToStr(pDevImplStatus->aenAiIfs[u8AiIfIdx], ifStr, sizeof(ifStr));
        pstIfInfo = &g_aIfInfo[AI_IF_TO_INFO_IDX(pDevImplStatus->aenAiIfs[u8AiIfIdx])];
        handle.OnPrintOut(handle, "%-10s:\tGain(%-3d,%-3d) Mute(%-d,%-d)\n", ifStr, pstIfInfo->stGain.s8LeftGain,
                          pstIfInfo->stGain.s8RightGain, pstIfInfo->stMute.bLeftMute, pstIfInfo->stMute.bRightMute);
        if (_MI_AI_IMPL_I2sIfToI2sSet(pDevImplStatus->aenAiIfs[u8AiIfIdx]) == 0)
        {
            bUseI2sRx[0] = TRUE;
        }
    }
    handle.OnPrintOut(handle, "\n");

    for (u8I2sRxIdx = 0; u8I2sRxIdx < MI_AI_MAX_I2S_RX_NUM; u8I2sRxIdx++)
    {
        if (bUseI2sRx[u8I2sRxIdx])
        {
            _MI_AI_IMPL_I2sModeToStr(g_aI2sRxConfig[u8I2sRxIdx].enMode, i2sModeStr, sizeof(i2sModeStr));
            _MI_AI_IMPL_I2sFormatToStr(g_aI2sRxConfig[u8I2sRxIdx].enFormat, i2sFmtStr, sizeof(i2sFmtStr));
            _MI_AI_IMPL_I2sMclkToStr(g_aI2sRxConfig[u8I2sRxIdx].enMclk, i2sMclkStr, sizeof(i2sMclkStr));
            _MI_AI_IMPL_I2sBitWidthToStr(g_aI2sRxConfig[u8I2sRxIdx].enBitWidth, i2sBitWidthStr,
                                         sizeof(i2sBitWidthStr));
            handle.OnPrintOut(
                handle, "------------------------------------ I2S RX %c ------------------------------------\n",
                'A' + u8I2sRxIdx);
            handle.OnPrintOut(
                handle, "I2sMode      I2sMclk   I2sFmt    bI2sSync   TdmSlots   I2sBitWidth   I2sSampleRate\n");
            handle.OnPrintOut(handle, "%-10s   %-8s  %-8s  %-8d   %-8d   %-11s   %-13d\n\n", i2sModeStr, i2sMclkStr,
                              i2sFmtStr, g_aI2sRxConfig[u8I2sRxIdx].bSyncClock, g_aI2sRxConfig[u8I2sRxIdx].u32TdmSlots,
                              i2sBitWidthStr, g_aI2sRxConfig[u8I2sRxIdx].enSampleRate);
            handle.OnPrintOut(
                handle,
                "----------------------------------------------------------------------------------\n\n");
        }
    }
    handle.OnPrintOut(handle,
                      "-------------------------------- End AI Dev%d Attr --------------------------------\n\n",
                      u32DevId);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    _MI_AI_DevImplStatus_t    *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U8                      u8ChnGrpIdx;
    MI_U8                      u8PhyChnCnt;
    MI_U8                      u8PhyChnIdx;

    u8PhyChnCnt = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    for (u8ChnGrpIdx = 0; u8ChnGrpIdx < pDevImplStatus->u8ChnGrpCnt; u8ChnGrpIdx++)
    {
        pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx];
        handle.OnPrintOut(handle,
                          "----------------------------- Start AI ChnGrp%d info ------------------------------\n",
                          u8ChnGrpIdx);
        handle.OnPrintOut(handle, "ChnGrpId  bEnable  ReadFrameCount\n");
        handle.OnPrintOut(handle, "%-8d  %-7d  %-lld\n", u8ChnGrpIdx, pChnGrpImplStatus->bChnGrpEnable,
                          pChnGrpImplStatus->u64ReadTotalFrmCnt);
        handle.OnPrintOut(handle, "Mute Status:\n");
        for (u8PhyChnIdx = 0; u8PhyChnIdx < u8PhyChnCnt; u8PhyChnIdx++)
        {
            handle.OnPrintOut(handle, "Mute[%d]: %d\n", u8PhyChnIdx, pChnGrpImplStatus->abMutes[u8PhyChnIdx]);
        }
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle, "Dpga Gain:\n");
        for (u8PhyChnIdx = 0; u8PhyChnIdx < u8PhyChnCnt; u8PhyChnIdx++)
        {
            handle.OnPrintOut(handle, "Dpga Gain[%d]: %d\n", u8PhyChnIdx, pChnGrpImplStatus->as8DpgaGain[u8PhyChnIdx]);
        }
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle,
                          "------------------------------ End AI ChnGrp%d info --------------------------------\n\n",
                          u8ChnGrpIdx);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    handle.OnPrintOut(handle, "Dump pcm data of mi channel group:\n");
    handle.OnPrintOut(
        handle, "\techo dump_mi_chn [ChnGrpId] [Path] [ON/on/1, OFF/off/0] > /proc/mi_modules/mi_ai/mi_ai%d\n\n", u32DevId);
    handle.OnPrintOut(handle, "Dump pcm data of mhal device:\n");
    handle.OnPrintOut(handle, "\techo dump_mhal_chn [Path] [ON/on/1, OFF/off/0] > /proc/mi_modules/mi_ai/mi_ai%d\n\n",
                      u32DevId);
    handle.OnPrintOut(handle, "Set inf gain:\n");
    handle.OnPrintOut(handle, "\techo set_inf_gain [If] [LeftGain] [RightGain] > /proc/mi_modules/mi_ai/mi_ai%d\n",
                      u32DevId);
    handle.OnPrintOut(handle, "\tADC_AB inf id : %d.\n", E_MI_AI_IF_ADC_AB);
    handle.OnPrintOut(handle, "\tADC_CD inf id : %d.\n", E_MI_AI_IF_ADC_CD);
    handle.OnPrintOut(handle, "\tDMIC_A_01 inf id : %d.\n", E_MI_AI_IF_DMIC_A_01);
    handle.OnPrintOut(handle, "\tDMIC_A_23 inf id : %d.\n\n", E_MI_AI_IF_DMIC_A_23);
    handle.OnPrintOut(handle, "\tDMIC_A_45 inf id : %d.\n\n", E_MI_AI_IF_DMIC_A_45);
    handle.OnPrintOut(handle, "Set inf mute:\n");
    handle.OnPrintOut(handle, "\techo set_inf_mute [If] [LeftMute] [RightMute] > /proc/mi_modules/mi_ai/mi_ai%d\n",
                      u32DevId);
    handle.OnPrintOut(handle, "\tADC_AB inf id : %d.\n", E_MI_AI_IF_ADC_AB);
    handle.OnPrintOut(handle, "\tADC_CD inf id : %d.\n", E_MI_AI_IF_ADC_CD);
    handle.OnPrintOut(handle, "\tDMIC_A_01 inf id : %d.\n", E_MI_AI_IF_DMIC_A_01);
    handle.OnPrintOut(handle, "\tDMIC_A_23 inf id : %d.\n\n", E_MI_AI_IF_DMIC_A_23);
    handle.OnPrintOut(handle, "\tDMIC_A_45 inf id : %d.\n\n", E_MI_AI_IF_DMIC_A_45);
    handle.OnPrintOut(handle, "Set dpga gain:\n");
    handle.OnPrintOut(handle, "\techo set_dpga_gain [ChnGrpId] [ChnId] [Gain] > /proc/mi_modules/mi_ai/mi_ai%d\n\n",
                      u32DevId);
    handle.OnPrintOut(handle, "Set dpga mute:\n");
    handle.OnPrintOut(handle, "\techo set_dpga_mute [ChnGrpId] [ChnId] [Mute] > /proc/mi_modules/mi_ai/mi_ai%d\n\n",
                      u32DevId);
    handle.OnPrintOut(handle, "SinGen:\n");
    handle.OnPrintOut(handle, "\techo singen [SinGen Index] [Enable] > /proc/mi_modules/mi_ai/mi_ai%d\n", u32DevId);
    handle.OnPrintOut(handle, "\tSinGen 0: Device0.\n");
    handle.OnPrintOut(handle, "\tSinGen 1: Device1.\n");
    handle.OnPrintOut(handle, "\tSinGen 2: Device2.\n");
    handle.OnPrintOut(handle, "\tSinGen 3: Device3.\n");
    handle.OnPrintOut(handle, "\tSinGen 10: DMIC_A.\n");
    handle.OnPrintOut(handle, "\tSinGen 11: ADC_AB.\n\n");
    return MI_SUCCESS;
}

static inline MI_BOOL _MI_AI_IMPL_ProcSetDpgaGainCheckParam(MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    MI_U8                   u8ChnGrpId;
    MI_U8                   u8PhyChnId;
    MI_S8                   s8DpgaGain;

    if (argc != 4)
    {
        return FALSE;
    }
    u8ChnGrpId = CamOsStrtoul(argv[1], NULL, 10);
    u8PhyChnId = CamOsStrtoul(argv[2], NULL, 10);
    s8DpgaGain = CamOsStrtol(argv[3], NULL, 10);
    if (u8ChnGrpId != MI_AI_ECHO_CHN_GROUP_ID)
    {
        if (u8PhyChnId >= (MI_U8)_MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode)
            || u8ChnGrpId >= pDevImplStatus->u8ChnGrpCnt)
        {
            return FALSE;
        }
    }
    if (s8DpgaGain < MI_AI_MIN_DPGA_GAIN || s8DpgaGain > MI_AI_MAX_DPGA_GAIN)
    {
        return FALSE;
    }
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        return FALSE;
    }
    return TRUE;
}

static MI_S32 _MI_AI_IMPL_ProcSetDpgaGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                          void *pUsrData)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    MI_U8                   u8ChnGrpId;
    MI_U8                   u8PhyChnId;
    MI_U8                   u8PhyChnCntPerChnGrp;
    MI_S8                   s8DpgaGain;
    MHAL_AI_Dma_e           enMhalDma;
    MI_U8                   u8AiIfSlotIdx;
    MI_U8                   u8EchoIfSlotIdx = 0;

    if (!_MI_AI_IMPL_ProcSetDpgaGainCheckParam(argc, argv, pUsrData))
    {
        goto ILLEGAL_PARAM;
    }

    u8ChnGrpId = CamOsStrtoul(argv[1], NULL, 10);
    u8PhyChnId = CamOsStrtoul(argv[2], NULL, 10);
    s8DpgaGain = CamOsStrtol(argv[3], NULL, 10);
    enMhalDma  = _MI_AI_IMPL_MiDevToMhalDev(u32DevId);

    if (u8ChnGrpId != MI_AI_ECHO_CHN_GROUP_ID)
    {
        u8PhyChnCntPerChnGrp = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        s32Ret = MHAL_AUDIO_AI_Dpga_Gain(enMhalDma, u8ChnGrpId * u8PhyChnCntPerChnGrp + u8PhyChnId, s8DpgaGain);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(1347, "Dev%d Chn%d MHAL_AUDIO_AI_Dpga_Gain failed.\n", enMhalDma,
                   u8ChnGrpId * u8PhyChnCntPerChnGrp + u8PhyChnId);
            handle.OnPrintOut(handle,
                              "MI AI device %d channel group %d channel index %d failed to set dpga gain.\n",
                              u32DevId, u8ChnGrpId, u8PhyChnId);
            return MI_SUCCESS;
        }
        pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId].as8DpgaGain[u8PhyChnId] = s8DpgaGain;
    }
    else
    {
        for (u8AiIfSlotIdx = 0; u8AiIfSlotIdx < MI_AI_MAX_IF_SLOT; u8AiIfSlotIdx++)
        {
            u8EchoIfSlotIdx = u8AiIfSlotIdx;
            if (pDevImplStatus->aenAiIfs[u8AiIfSlotIdx] == E_MI_AI_IF_ECHO_A)
            {
                break;
            }
        }
        if (u8PhyChnId >= 2)
        {
            goto ILLEGAL_PARAM;
        }
        s32Ret = MHAL_AUDIO_AI_Dpga_Gain(enMhalDma, u8EchoIfSlotIdx * 2 + u8PhyChnId, s8DpgaGain);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(1388, "Dev%d Chn%d MHAL_AUDIO_AI_Dpga_Gain failed.\n", enMhalDma, u8EchoIfSlotIdx * 2 + u8PhyChnId);
            handle.OnPrintOut(handle, "MI AI device %d failed to set echo dpga gain.\n", u32DevId);
            return MI_SUCCESS;
        }
        pDevImplStatus->as8EchoDpgaGain[u8PhyChnId] = s8DpgaGain;
    }
    return MI_SUCCESS;

ILLEGAL_PARAM:
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_dpga_gain.\n", u32DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AI_IMPL_ProcSetDpgaMute(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                          void *pUsrData)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    MI_U8                   u8ChnGrpId;
    MI_U8                   u8PhyChnId;
    MI_U8                   u8PhyChnCntPerChnGrp;
    MI_BOOL                 bDpgaMute;
    MHAL_AI_Dma_e           enMhalDma;

    if (argc != 4)
    {
        goto ILLEGAL_PARAM;
    }

    u8ChnGrpId = CamOsStrtoul(argv[1], NULL, 10);
    u8PhyChnId = CamOsStrtoul(argv[2], NULL, 10);
    bDpgaMute  = CamOsStrtoul(argv[3], NULL, 10);
    if (u8ChnGrpId >= pDevImplStatus->u8ChnGrpCnt)
    {
        goto ILLEGAL_PARAM;
    }
    u8PhyChnCntPerChnGrp = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    if (u8PhyChnId >= u8PhyChnCntPerChnGrp)
    {
        goto ILLEGAL_PARAM;
    }
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        goto ILLEGAL_PARAM;
    }

    enMhalDma = _MI_AI_IMPL_MiDevToMhalDev(u32DevId);
    s32Ret    = MHAL_AUDIO_AI_Dpga_Mute(enMhalDma, u8ChnGrpId * u8PhyChnCntPerChnGrp + u8PhyChnId, bDpgaMute);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(1451, "Dev%d Chn%d MHAL_AUDIO_AI_Dpga_Mute failed.\n", enMhalDma,
               u8ChnGrpId * u8PhyChnCntPerChnGrp + u8PhyChnId);
        handle.OnPrintOut(handle, "MI AI device %d channel group %d channel index %d failed to set dpga mute.\n",
                          u32DevId, u8ChnGrpId, u8PhyChnId);
        return MI_SUCCESS;
    }
    pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId].abMutes[u8PhyChnId] = bDpgaMute;
    return MI_SUCCESS;

ILLEGAL_PARAM:
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_dpga_mute.\n", u32DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static MI_S32 _MI_AI_IMPL_ProcSetIfGain(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                        void *pUsrData)
{
    MI_S32       s32Ret;
    MI_S8        s8IfLeftGain;
    MI_S8        s8IfRightGain;
    MI_AI_If_e   enAiIf;
    MHAL_AI_IF_e enMhalIf;
    MI_U8        u8AiIf;

    if (argc != 4)
    {
        goto ILLEGAL_PARAM;
    }
    u8AiIf = CamOsStrtoul(argv[1], NULL, 10);
    if (!AI_IF_VALID(u8AiIf))
    {
        goto ILLEGAL_PARAM;
    }
    enAiIf        = (MI_AI_If_e)u8AiIf;
    s8IfLeftGain  = CamOsStrtol(argv[2], NULL, 10);
    s8IfRightGain = CamOsStrtol(argv[3], NULL, 10);
    enMhalIf      = _MI_AI_IMPL_MiIfToMhalIf(enAiIf);
    s32Ret        = MHAL_AUDIO_AI_If_Gain(enMhalIf, s8IfLeftGain, s8IfRightGain);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(1510, "If[%d] MHAL_AUDIO_AI_If_Gain failed.\n", enMhalIf);
        handle.OnPrintOut(handle, "MI AI device %d failed to set inf gain.\n", u32DevId);
        return MI_SUCCESS;
    }
    g_aIfInfo[AI_IF_TO_INFO_IDX(enAiIf)].stGain.s8LeftGain  = s8IfLeftGain;
    g_aIfInfo[AI_IF_TO_INFO_IDX(enAiIf)].stGain.s8RightGain = s8IfRightGain;
    return MI_SUCCESS;

ILLEGAL_PARAM:
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in set_inf_gain.\n", u32DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static inline MHAL_SineGen_Freq_e _MI_AI_IMPL_GetSinGenFreq(MI_AUDIO_SampleRate_e enSampleRate)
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
        default:
            return E_MHAL_SINEGEN_FREQ_250HZ;
    }
}

static inline MI_BOOL _MI_AI_IMPL_CheckSinGenId(MI_U8 u8SinGenId)
{
    switch (u8SinGenId)
    {
        case 0:
        case 10:
        case 11:
            return TRUE;
        default:
            return FALSE;
    }
}

static inline MI_AUDIO_SampleRate_e _MI_AI_IMPL_GetDevSampleRateFromSinGenId(MI_U8 u8SinGenId)
{
    MI_AUDIO_DEV            deviceId;
    _MI_AI_DevImplStatus_t *pDevImplStatus = NULL;

    switch (u8SinGenId)
    {
        case 0:
            pDevImplStatus = &g_pImplStatus[0];
            break;
        case 10:
            if (_MI_AI_IMPL_FindIf(E_MI_AI_IF_DMIC_A_01, &deviceId)
                || _MI_AI_IMPL_FindIf(E_MI_AI_IF_DMIC_A_23, &deviceId)
                || _MI_AI_IMPL_FindIf(E_MI_AI_IF_DMIC_A_45, &deviceId))
            {
                pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(deviceId)];
            }
            break;
        case 11:
            if (_MI_AI_IMPL_FindIf(E_MI_AI_IF_ADC_AB, &deviceId))
            {
                pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(deviceId)];
            }
            break;
        default:
            break;
    }
    if (pDevImplStatus == NULL)
    {
        return E_MI_AUDIO_SAMPLE_RATE_8000;
    }
    return pDevImplStatus->stDevAttr.enSampleRate;
}

static inline MHAL_SineGen_e _MI_AI_IMPL_MapMiSinGenToMhalSinGenId(MI_U8 u8SinGenId)
{
    switch (u8SinGenId)
    {
        case 10:
            return E_MHAL_SINEGEN_AI_IF_DMIC_A;
        case 11:
            return E_MHAL_SINEGEN_AI_IF_AMIC_A;
        default:
            return (MHAL_SineGen_e)u8SinGenId;
    }
}

static MI_S32 _MI_AI_IMPL_ProcSinGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                     void *pUsrData)
{
    MI_S32             s32Ret;
    MI_U8              u8SinGenIdx;
    MI_BOOL            bSinGenEnable;
    MHAL_SineGen_Cfg_t stSinGenCfg;
    MHAL_SineGen_e     enMhalSineGen;

    if (argc != 3)
    {
        goto ILLEGAL_PARAM;
    }
    u8SinGenIdx   = CamOsStrtoul(argv[1], NULL, 10);
    bSinGenEnable = CamOsStrtoul(argv[2], NULL, 10);
    if (!_MI_AI_IMPL_CheckSinGenId(u8SinGenIdx))
    {
        goto ILLEGAL_PARAM;
    }
    enMhalSineGen = _MI_AI_IMPL_MapMiSinGenToMhalSinGenId(u8SinGenIdx);
    if (bSinGenEnable)
    {
        memset(&stSinGenCfg, 0, sizeof(stSinGenCfg));
        stSinGenCfg.enFreq = _MI_AI_IMPL_GetSinGenFreq(_MI_AI_IMPL_GetDevSampleRateFromSinGenId(u8SinGenIdx));
        stSinGenCfg.s8Gain = 1;
        s32Ret             = MHAL_AUDIO_SineGen_Start(enMhalSineGen, &stSinGenCfg);
    }
    else
    {
        s32Ret = MHAL_AUDIO_SineGen_Stop(enMhalSineGen);
    }
    if (s32Ret != MI_SUCCESS)
    {
        goto ILLEGAL_PARAM;
    }
    return MI_SUCCESS;

ILLEGAL_PARAM:
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in singen.\n", u32DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static inline MI_BOOL _MI_AI_IMPL_ProcDumpMhalChnCheckParam(MI_U8 argc, MI_U8 **argv)
{
    const char *enableDump;

    if (argc != 3)
    {
        return FALSE;
    }
    enableDump = (const char *)argv[2];
    if (strcmp(enableDump, "ON") != 0 && strcmp(enableDump, "on") != 0 && strcmp(enableDump, "1") != 0
        && strcmp(enableDump, "OFF") != 0 && strcmp(enableDump, "off") != 0 && strcmp(enableDump, "0") != 0)
    {
        return FALSE;
    }
    return TRUE;
}

static MI_BOOL _MI_AI_IMPL_ProcGetDumpEnable(const char *const enableDump)
{
    if (strcmp(enableDump, "ON") == 0 || strcmp(enableDump, "on") == 0 || strcmp(enableDump, "1") == 0)
    {
        return TRUE;
    }
    return FALSE;
}

static MI_S32 _MI_AI_IMPL_OpenAllDumpMhalChnFile(_MI_AI_DevImplStatus_t *const pDevImplStatus,
                                                 const char *const             dumpPath)
{
    char   nameOfDumpMhalFile[MI_AI_DUMP_PATH_LEN] = {0};
    MI_U8  u8PhyChnIdx;
    MI_U32 u32DevId;

    AI_CHECK_POINTER(1900, pDevImplStatus);
    AI_CHECK_POINTER(1901, dumpPath);

    u32DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    for (u8PhyChnIdx = 0; u8PhyChnIdx < pDevImplStatus->u8MhalChnCnt; u8PhyChnIdx++)
    {
        snprintf(nameOfDumpMhalFile, sizeof(nameOfDumpMhalFile) - 1,
                 dumpPath[strlen(dumpPath) - 1] == '/' ? "%sDev%d_MhalChn%d_Mono_%d.pcm"
                                                       : "%s/Dev%d_MhalChn%d_Mono_%d.pcm",
                 dumpPath, u32DevId, u8PhyChnIdx, pDevImplStatus->stDevAttr.enSampleRate);
        pDevImplStatus->astMhalChnFile[u8PhyChnIdx] =
            filp_open(nameOfDumpMhalFile, O_RDWR | O_CREAT | O_TRUNC, 0644);
        if (IS_ERR(pDevImplStatus->astMhalChnFile[u8PhyChnIdx]))
        {
            pDevImplStatus->astMhalChnFile[u8PhyChnIdx] = NULL;
            goto OPEN_FAILED;
        }
    }
    return MI_SUCCESS;

OPEN_FAILED:
    for (u8PhyChnIdx = 0; u8PhyChnIdx < pDevImplStatus->u8MhalChnCnt; u8PhyChnIdx++)
    {
        if (pDevImplStatus->astMhalChnFile[u8PhyChnIdx])
        {
            filp_close(pDevImplStatus->astMhalChnFile[u8PhyChnIdx], NULL);
            pDevImplStatus->astMhalChnFile[u8PhyChnIdx] = NULL;
        }
    }
    return MI_AI_ERR_BUSY;
}

static inline MI_S32 _MI_AI_IMPL_CloseAllDumpMhalChnFile(_MI_AI_DevImplStatus_t *const pDevImplStatus)
{
    MI_U8  u8PhyChnIdx;
    MI_U32 u32DevId;

    AI_CHECK_POINTER(1956, pDevImplStatus);
    u32DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    for (u8PhyChnIdx = 0; u8PhyChnIdx < pDevImplStatus->u8MhalChnCnt; u8PhyChnIdx++)
    {
        if (pDevImplStatus->astMhalChnFile[u8PhyChnIdx])
        {
            filp_close(pDevImplStatus->astMhalChnFile[u8PhyChnIdx], NULL);
            pDevImplStatus->astMhalChnFile[u8PhyChnIdx] = NULL;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_ProcDumpMhalChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                          void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    char                   *dumpPath;
    char                   *enableDump;
    MI_BOOL                 bEnableDump;
    MI_S32                  s32Ret;

    if (!_MI_AI_IMPL_ProcDumpMhalChnCheckParam(argc, argv))
    {
        goto ILLEGAL_PARAM;
    }
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        goto ILLEGAL_PARAM;
    }
    dumpPath    = (char *)argv[1];
    enableDump  = (char *)argv[2];
    bEnableDump = _MI_AI_IMPL_ProcGetDumpEnable(enableDump);

    CamOsRwsemDownWrite(&pDevImplStatus->stMhalChnFileLock);
    if (bEnableDump == TRUE)
    {
        if (pDevImplStatus->bDumpMhalChnEnable == FALSE)
        {
            s32Ret = _MI_AI_IMPL_OpenAllDumpMhalChnFile(pDevImplStatus, dumpPath);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsRwsemUpWrite(&pDevImplStatus->stMhalChnFileLock);
                goto ILLEGAL_PARAM;
            }
            pDevImplStatus->bDumpMhalChnEnable = bEnableDump;
        }
    }
    else if (bEnableDump == FALSE)
    {
        if (pDevImplStatus->bDumpMhalChnEnable == TRUE)
        {
            _MI_AI_IMPL_CloseAllDumpMhalChnFile(pDevImplStatus);
            pDevImplStatus->bDumpMhalChnEnable = bEnableDump;
        }
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMhalChnFileLock);
    return MI_SUCCESS;

ILLEGAL_PARAM:
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in dump_mhal_chn.\n", u32DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static inline MI_BOOL _MI_AI_IMPL_ProcDumpMiChnCheckParam(MI_U8 argc, MI_U8 **argv, const void *const pUsrData)
{
    const _MI_AI_DevImplStatus_t *pDevImplStatus = (const _MI_AI_DevImplStatus_t *)pUsrData;
    MI_U8                         u8ChnGrpId;
    const char                   *enableDump;

    if (argc != 4)
    {
        return FALSE;
    }
    u8ChnGrpId = CamOsStrtoul(argv[1], NULL, 10);
    if (u8ChnGrpId >= pDevImplStatus->u8ChnGrpCnt)
    {
        return FALSE;
    }
    enableDump = (const char *)argv[3];
    if (strcmp(enableDump, "ON") != 0 || strcmp(enableDump, "on") != 0 || strcmp(enableDump, "1") != 0
        || strcmp(enableDump, "OFF") != 0 || strcmp(enableDump, "off") != 0 || strcmp(enableDump, "0") != 0)
    {
        return TRUE;
    }
    return FALSE;
}

static MI_S32 _MI_AI_IMPL_OpenDumpMiChnFile(_MI_AI_DevImplStatus_t *const pDevImplStatus, MI_S8 s8ChnGrpId,
                                            const char *const dumpPath)
{
    char                       nameOfDumpMhalFile[MI_AI_DUMP_PATH_LEN] = {0};
    MI_U8                      u8PhyChnCnt;
    MI_U8                      u8PhyChnIdx;
    MI_U32                     u32DevId;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;

    AI_CHECK_POINTER(2064, pDevImplStatus);
    AI_CHECK_POINTER(2065, dumpPath);

    u32DevId          = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[s8ChnGrpId];
    u8PhyChnCnt       = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u8PhyChnCnt += 2;
    }
    for (u8PhyChnIdx = 0; u8PhyChnIdx < u8PhyChnCnt; u8PhyChnIdx++)
    {
        memset(nameOfDumpMhalFile, 0, sizeof(nameOfDumpMhalFile));
        snprintf(nameOfDumpMhalFile, sizeof(nameOfDumpMhalFile) - 1,
                 dumpPath[strlen(dumpPath) - 1] == '/' ? "%sDev%d_MiChnGrp%d_Chn%d_Mono_%d.pcm"
                                                       : "%s/Dev%d_MiChnGrp%d_Chn%d_Mono_%d.pcm",
                 dumpPath, u32DevId, s8ChnGrpId, u8PhyChnIdx, pDevImplStatus->stDevAttr.enSampleRate);
        pChnGrpImplStatus->astMiChnFile[u8PhyChnIdx] =
            filp_open(nameOfDumpMhalFile, O_RDWR | O_CREAT | O_TRUNC, 0644);
        if (IS_ERR(pChnGrpImplStatus->astMiChnFile[u8PhyChnIdx]))
        {
            pChnGrpImplStatus->astMiChnFile[u8PhyChnIdx] = NULL;
            goto OPEN_FAILED;
        }
    }
    return MI_SUCCESS;

OPEN_FAILED:
    for (u8PhyChnIdx = 0; u8PhyChnIdx < pDevImplStatus->u8MhalChnCnt; u8PhyChnIdx++)
    {
        if (pChnGrpImplStatus->astMiChnFile[u8PhyChnIdx])
        {
            filp_close(pChnGrpImplStatus->astMiChnFile[u8PhyChnIdx], NULL);
            pChnGrpImplStatus->astMiChnFile[u8PhyChnIdx] = NULL;
        }
    }
    return MI_AI_ERR_BUSY;
}

static inline MI_S32 _MI_AI_IMPL_CloseDumpMiChnFile(_MI_AI_DevImplStatus_t *const pDevImplStatus, MI_S8 s8ChnGrpId)
{
    MI_U8                      u8PhyChnCnt;
    MI_U8                      u8PhyChnIdx;
    MI_U32                     u32DevId;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;

    AI_CHECK_POINTER(2133, pDevImplStatus);
    u32DevId          = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[s8ChnGrpId];
    u8PhyChnCnt       = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u8PhyChnCnt += 2;
    }
    for (u8PhyChnIdx = 0; u8PhyChnIdx < u8PhyChnCnt; u8PhyChnIdx++)
    {
        filp_close(pChnGrpImplStatus->astMiChnFile[u8PhyChnIdx], NULL);
        pChnGrpImplStatus->astMiChnFile[u8PhyChnIdx] = NULL;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_ProcDumpMiChn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                        void *pUsrData)
{
    _MI_AI_DevImplStatus_t    *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U8                      u8ChnGrpId;
    char                      *dumpPath;
    char                      *enableDump;
    MI_BOOL                    bEnableDump;
    MI_S32                     s32Ret;

    if (!_MI_AI_IMPL_ProcDumpMiChnCheckParam(argc, argv, pUsrData))
    {
        goto ILLEGAL_PARAM;
    }
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        goto ILLEGAL_PARAM;
    }
    u8ChnGrpId        = CamOsStrtoul(argv[1], NULL, 10);
    dumpPath          = (char *)argv[2];
    enableDump        = (char *)argv[3];
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId];
    bEnableDump       = _MI_AI_IMPL_ProcGetDumpEnable(enableDump);

    CamOsRwsemDownWrite(&pDevImplStatus->stMiChnGrpFileLock);
    if (bEnableDump == TRUE)
    {
        if (pChnGrpImplStatus->bDumpMiChnEnable == FALSE)
        {
            s32Ret = _MI_AI_IMPL_OpenDumpMiChnFile(pDevImplStatus, u8ChnGrpId, dumpPath);
            if (s32Ret != MI_SUCCESS)
            {
                CamOsRwsemUpWrite(&pDevImplStatus->stMiChnGrpFileLock);
                goto ILLEGAL_PARAM;
            }
            pChnGrpImplStatus->bDumpMiChnEnable = TRUE;
        }
    }
    else if (bEnableDump == FALSE)
    {
        if (pChnGrpImplStatus->bDumpMiChnEnable == TRUE)
        {
            _MI_AI_IMPL_CloseDumpMiChnFile(pDevImplStatus, u8ChnGrpId);
            pChnGrpImplStatus->bDumpMiChnEnable = FALSE;
        }
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMiChnGrpFileLock);
    return MI_SUCCESS;

ILLEGAL_PARAM:
    handle.OnPrintOut(handle, "MI AI device %d illegal parameter in dump_mi_chn.\n", u32DevId);
    return MI_AI_ERR_ILLEGAL_PARAM;
}

static inline void _MI_AI_IMPL_DumpMiChnDataInterleaveInKernel(_MI_AI_DevImplStatus_t *pDevImplStatus,
                                                               MI_U32 u32ChnGrpId, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u32ChnGrpId];
    MI_U32                     u32PhyChnCnt;
    MI_U32                     u32PhyChnSize;
    MI_U32                     u32SampleIndex;
    MI_U32                     u32SampleCountPerPhyChn;
    MI_U32                     u32FormatBytes;
    MI_U32                     u32ChnIdx;
    MI_U32                     u32ChnCntOfChnGrp;
    MI_S16                    *pEchoDataOffset;
    void                      *pSrcBuf;
    mm_segment_t               old_fs;

    u32ChnCntOfChnGrp = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    u32PhyChnCnt      = u32ChnCntOfChnGrp;
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u32PhyChnCnt += 2;
    }
    u32FormatBytes          = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    u32PhyChnSize           = u32Len / u32PhyChnCnt;
    u32SampleCountPerPhyChn = u32PhyChnSize / u32FormatBytes;

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCntOfChnGrp; u32ChnIdx++)
    {
        for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
        {
            pSrcBuf = &ps16Buf[u32SampleIndex * u32ChnCntOfChnGrp + u32ChnIdx];
            kernel_write(pChnGrpImplStatus->astMiChnFile[u32ChnIdx], pSrcBuf, u32FormatBytes,
                         &pChnGrpImplStatus->astMiChnFile[u32ChnIdx]->f_pos);
        }
    }
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        pEchoDataOffset = (MI_S16 *)((MI_U8 *)ps16Buf + u32PhyChnSize * u32ChnCntOfChnGrp);
        for (u32ChnIdx = 0; u32ChnIdx < 2; u32ChnIdx++)
        {
            for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
            {
                pSrcBuf = &pEchoDataOffset[u32SampleIndex * 2 + u32ChnIdx];
                kernel_write(pChnGrpImplStatus->astMiChnFile[u32ChnCntOfChnGrp + u32ChnIdx], pSrcBuf, u32FormatBytes,
                             &pChnGrpImplStatus->astMiChnFile[u32ChnCntOfChnGrp + u32ChnIdx]->f_pos);
            }
        }
    }
    set_fs(old_fs);
}

static inline void _MI_AI_IMPL_DumpMiChnDataNotInterleaveInKernel(_MI_AI_DevImplStatus_t *pDevImplStatus,
                                                                  MI_U32 u32ChnGrpId, MI_S16 *ps16Buf, MI_U32 u32Len)
{
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u32ChnGrpId];
    MI_U32                     u32PhyChnCnt;
    MI_U32                     u32PhyChnSize;
    MI_U32                     u32ChnIdx;
    MI_U32                     u32ChnCntOfChnGrp;
    MI_U8                     *pEchoDataOffset;
    mm_segment_t               old_fs;

    u32ChnCntOfChnGrp = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    u32PhyChnCnt      = u32ChnCntOfChnGrp;
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        u32PhyChnCnt += 2;
    }
    u32PhyChnSize = u32Len / u32PhyChnCnt;

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    for (u32ChnIdx = 0; u32ChnIdx < u32ChnCntOfChnGrp; u32ChnIdx++)
    {
        kernel_write(pChnGrpImplStatus->astMiChnFile[u32ChnIdx], (MI_U8 *)ps16Buf + u32ChnIdx * u32PhyChnSize,
                     u32PhyChnSize, &pChnGrpImplStatus->astMiChnFile[u32ChnIdx]->f_pos);
    }
    if (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART)
    {
        pEchoDataOffset = (MI_U8 *)ps16Buf + u32PhyChnSize * u32ChnCntOfChnGrp;
        for (u32ChnIdx = 0; u32ChnIdx < 2; u32ChnIdx++)
        {
            kernel_write(pChnGrpImplStatus->astMiChnFile[u32ChnCntOfChnGrp + u32ChnIdx],
                         pEchoDataOffset + u32ChnIdx * u32PhyChnSize, u32PhyChnSize,
                         &pChnGrpImplStatus->astMiChnFile[u32ChnCntOfChnGrp + u32ChnIdx]->f_pos);
        }
    }
    set_fs(old_fs);
}

static inline void _MI_AI_IMPL_DumpMiChnDataInterleave(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_U32 u32ChnGrpId,
                                                       MI_S16 *ps16Buf, MI_U32 u32Len)
{
    _MI_AI_IMPL_DumpMiChnDataInterleaveInKernel(pDevImplStatus, u32ChnGrpId, ps16Buf, u32Len);
}

static inline void _MI_AI_IMPL_DumpMiChnDataNotInterleave(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_U32 u32ChnGrpId,
                                                          MI_S16 *ps16Buf, MI_U32 u32Len)
{
    _MI_AI_IMPL_DumpMiChnDataNotInterleaveInKernel(pDevImplStatus, u32ChnGrpId, ps16Buf, u32Len);
}

static inline MI_S32 _MI_AI_IMPL_DumpMiChnData(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_U32 u32ChnGrpId,
                                               MI_S16 *ps16Buf, MI_U32 u32Len)
{
    AI_BUG_ON(2556, pDevImplStatus == NULL);
    AI_BUG_ON(2557, ps16Buf == NULL);
    AI_BUG_ON(2558, u32Len == 0);
    AI_BUG_ON(2559, u32ChnGrpId >= pDevImplStatus->u8ChnGrpCnt);

    if (pDevImplStatus->stDevAttr.bInterleaved == TRUE)
    {
        _MI_AI_IMPL_DumpMiChnDataInterleave(pDevImplStatus, u32ChnGrpId, ps16Buf, u32Len);
    }
    else
    {
        _MI_AI_IMPL_DumpMiChnDataNotInterleave(pDevImplStatus, u32ChnGrpId, ps16Buf, u32Len);
    }
    return MI_SUCCESS;
}

static inline void _MI_AI_IMPL_DumpMhalChnDataInterleaveInKernel(_MI_AI_DevImplStatus_t *pDevImplStatus,
                                                                 MI_S16 *ps16Buf, MI_U32 u32Len)
{
    MI_U32       u32SampleIdx;
    MI_U32       u32PhyChnIdx;
    MI_U32       u32PhyChnCnt;
    MI_S16      *ps16Sample;
    MI_U32       u32ChnDataSize;
    MI_U32       u32SampleCountPerPhyChn;
    MI_U32       u32FormatBytes;
    mm_segment_t old_fs;

    u32FormatBytes          = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    u32PhyChnCnt            = pDevImplStatus->u8MhalChnCnt;
    u32ChnDataSize          = u32Len / u32PhyChnCnt;
    u32SampleCountPerPhyChn = u32ChnDataSize / u32FormatBytes;

    old_fs = get_fs();
    set_fs(KERNEL_DS);
    for (u32SampleIdx = 0; u32SampleIdx < u32SampleCountPerPhyChn; u32SampleIdx++)
    {
        for (u32PhyChnIdx = 0; u32PhyChnIdx < u32PhyChnCnt; u32PhyChnIdx++)
        {
            ps16Sample = &ps16Buf[u32SampleIdx * u32PhyChnCnt + u32PhyChnIdx];
            kernel_write(pDevImplStatus->astMhalChnFile[u32PhyChnIdx], ps16Sample, u32FormatBytes,
                         &pDevImplStatus->astMhalChnFile[u32PhyChnIdx]->f_pos);
        }
    }
    set_fs(old_fs);
}

static inline void _MI_AI_IMPL_DumpMhalChnDataInterleave(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_S16 *ps16Buf,
                                                         MI_U32 u32Len)
{
    _MI_AI_IMPL_DumpMhalChnDataInterleaveInKernel(pDevImplStatus, ps16Buf, u32Len);
}

static inline MI_S32 _MI_AI_IMPL_DumpMhalChnData(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_S16 *ps16Buf,
                                                 MI_U32 u32Len)
{
    AI_BUG_ON(2775, pDevImplStatus == NULL);
    AI_BUG_ON(2776, ps16Buf == NULL);
    AI_BUG_ON(2777, u32Len == 0);

    _MI_AI_IMPL_DumpMhalChnDataInterleave(pDevImplStatus, ps16Buf, u32Len);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_HwTimerCb(void *pUsrData)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;

    mi_sys_NotifyWakeupISREvent(pDevImplStatus->hDevSysHandle, 0);
    return MI_SUCCESS;
}

#define AI_TMP_BUF_BUG_ON(line, src)                                                                    \
    AI_BUG_ON(line, (MI_U8 *)(src) < (MI_U8 *)pDevImplStatus->ps16TmpBufAddr                            \
                        || (MI_U8 *)(src) >= (MI_U8 *)pDevImplStatus->ps16TmpBufAddr + pDevImplStatus->u32TmpBufSize)
#define AI_SYS_BUF_BUG_ON(line, dst)                                       \
    AI_BUG_ON(line, (MI_U8 *)(dst) < (MI_U8 *)pSysBufVirAddr               \
                        || (MI_U8 *)(dst) >= (MI_U8 *)pSysBufVirAddr + u32BufSize)

static inline void _MI_AI_CopyDataToSysBuffer(const _MI_AI_DevImplStatus_t *const pDevImplStatus, MI_U8 u8ChnGrpId,
                                              void *const pSysBufVirAddr, MI_U32 u32BufSize)
{
    MI_U32  u32FormatBytes;
    MI_U32  u32PhyChnSize;
    MI_U32  u32AdditionalChnCnt;
    MI_U32  u32SampleCountPerPhyChn;
    MI_U32  u32SampleIndex;
    MI_S16 *pSrcBuf;
    MI_S16 *pDstBuf;
    MI_U32  u32ChnCntOfChnGrp;
    MI_U32  u32PhyChnIdx;

    u32FormatBytes          = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    u32AdditionalChnCnt     = pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART ? 2 : 0;
    u32ChnCntOfChnGrp       = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    u32PhyChnSize           = u32BufSize / (u32ChnCntOfChnGrp + u32AdditionalChnCnt);
    u32SampleCountPerPhyChn = u32PhyChnSize / u32FormatBytes;

    if (pDevImplStatus->stDevAttr.bInterleaved)
    {
        for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
        {
            pSrcBuf = pDevImplStatus->ps16TmpBufAddr + u32SampleIndex * pDevImplStatus->u8MhalChnCnt
                      + u32ChnCntOfChnGrp * u8ChnGrpId;
            AI_TMP_BUF_BUG_ON(2850, pSrcBuf);
            pDstBuf = (MI_S16 *)pSysBufVirAddr + u32SampleIndex * u32ChnCntOfChnGrp;
            AI_SYS_BUF_BUG_ON(2852, pDstBuf);
            memcpy(pDstBuf, pSrcBuf, u32FormatBytes * u32ChnCntOfChnGrp);
        }
    }
    else
    {
        for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
        {
            for (u32PhyChnIdx = 0; u32PhyChnIdx < u32ChnCntOfChnGrp; u32PhyChnIdx++)
            {
                pSrcBuf = pDevImplStatus->ps16TmpBufAddr + u32SampleIndex * pDevImplStatus->u8MhalChnCnt
                          + u32ChnCntOfChnGrp * u8ChnGrpId + u32PhyChnIdx;
                AI_TMP_BUF_BUG_ON(2870, pSrcBuf);
                pDstBuf = (MI_S16 *)pSysBufVirAddr + u32PhyChnIdx * u32SampleCountPerPhyChn + u32SampleIndex;
                AI_SYS_BUF_BUG_ON(2873, pDstBuf);
                *pDstBuf = *pSrcBuf;
            }
        }
    }

    if (pDevImplStatus->enEchoAmount != E_MI_AI_ECHO_PART)
    {
        return;
    }
    if (pDevImplStatus->stDevAttr.bInterleaved)
    {
        for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
        {
            pSrcBuf = pDevImplStatus->ps16TmpBufAddr + u32SampleIndex * pDevImplStatus->u8MhalChnCnt
                      + (pDevImplStatus->u8MhalChnCnt / 2 - 1) * 2;
            AI_TMP_BUF_BUG_ON(2890, pSrcBuf);
            pDstBuf = (MI_S16 *)((MI_U8 *)pSysBufVirAddr + u32PhyChnSize * u32ChnCntOfChnGrp
                                 + u32SampleIndex * u32FormatBytes * 2);
            AI_SYS_BUF_BUG_ON(2893, pDstBuf);
            memcpy(pDstBuf, pSrcBuf, u32FormatBytes * 2);
        }
    }
    else
    {
        for (u32SampleIndex = 0; u32SampleIndex < u32SampleCountPerPhyChn; u32SampleIndex++)
        {
            for (u32PhyChnIdx = 0; u32PhyChnIdx < 2; u32PhyChnIdx++)
            {
                pSrcBuf = pDevImplStatus->ps16TmpBufAddr + u32SampleIndex * pDevImplStatus->u8MhalChnCnt
                          + (pDevImplStatus->u8MhalChnCnt / 2 - 1) * 2 + u32PhyChnIdx;
                AI_TMP_BUF_BUG_ON(2915, pSrcBuf);
                pDstBuf = (MI_S16 *)pSysBufVirAddr + u32SampleCountPerPhyChn * u32ChnCntOfChnGrp
                          + u32PhyChnIdx * u32SampleCountPerPhyChn + u32SampleIndex;
                AI_SYS_BUF_BUG_ON(2918, pDstBuf);
                *pDstBuf = *pSrcBuf;
            }
        }
    }
}

static mi_sys_TaskStatus_e _MI_AI_IMPL_EnqueueAsyncOutputTaskCb(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                                void *pUsrData)
{
    mi_sys_TaskStatus_e        eTaskStatus;
    _MI_AI_DevImplStatus_t    *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U8                      u8ChnGrpId;
    MI_U16                     u16DevId;

    u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if (pstOutputTask == NULL)
    {
        return E_MI_SYS_TASK_RETRY_LATER;
    }
    if (pstOutputTask->pastOutputPortBufInfo[0] == NULL)
    {
        return E_MI_SYS_TASK_DROP;
    }
    u8ChnGrpId        = pstOutputTask->u32ChnId;
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId];
    if (pChnGrpImplStatus->bChnGrpEnable == FALSE)
    {
        return E_MI_SYS_TASK_DROP;
    }
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        return E_MI_SYS_TASK_DROP;
    }

    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    if (pDevImplStatus->ps16TmpBufAddr == NULL)
    {
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    pChnGrpImplStatus->u64ReadTotalFrmCnt++;
    pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u64SeqNum = pChnGrpImplStatus->u64BufIndex++;
    _MI_AI_CopyDataToSysBuffer(pDevImplStatus, u8ChnGrpId, pstOutputTask->pastOutputPortBufInfo[0]->stRawData.pVirAddr,
                               pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize);

    CamOsRwsemDownWrite(&pDevImplStatus->stMiChnGrpFileLock);
    if (pChnGrpImplStatus->bDumpMiChnEnable == TRUE)
    {
        _MI_AI_IMPL_DumpMiChnData(pDevImplStatus, u8ChnGrpId,
                                  pstOutputTask->pastOutputPortBufInfo[0]->stRawData.pVirAddr,
                                  pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize);
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMiChnGrpFileLock);

    pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32ContentSize =
        pstOutputTask->pastOutputPortBufInfo[0]->stRawData.u32BufSize;
    pstOutputTask->pastOutputPortBufInfo[0]->u64Pts = pDevImplStatus->u64BufPts;
    eTaskStatus                                     = E_MI_SYS_TASK_DONE;

EXIT:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return eTaskStatus;
}

static inline MI_BOOL _MI_AI_IMPL_HasChnGrpEnable(const _MI_AI_DevImplStatus_t *const pDevImplStatus)
{
    MI_U8 u8ChnGrpIdx;

    for (u8ChnGrpIdx = 0; u8ChnGrpIdx < pDevImplStatus->u8ChnGrpCnt; u8ChnGrpIdx++)
    {
        if (pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].bChnGrpEnable == TRUE)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static MI_S32 _MI_AI_IMPL_OnPollingAsyncOutputTaskConfigCb(MHAL_CMDQ_CmdqInterface_t    *pstMHALCMDQ,
                                                           mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig,
                                                           MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_S32                  s32Ret;
    MI_U8                   u8ChnGrpIdx;
    _MI_AI_DevImplStatus_t *pDevImplStatus = (_MI_AI_DevImplStatus_t *)pUsrData;
    MI_U16                  u16DevId;
    MI_U32                  u32ReadSize;
    MI_U32                  u32ReservedSize;
    MI_U32                  u32FormatBytes;
    MI_U32                  u32DmaAvailableSize;
    MI_U64                  u64CurPts;
    MI_U64                  u64DurationUs;
    MHAL_AI_Dma_e           enAiDma;

    u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        return E_MI_ERR_NOT_ENABLE;
    }

    u32FormatBytes = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);
    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    if (pDevImplStatus->ps16TmpBufAddr == NULL)
    {
        s32Ret = E_MI_ERR_NOT_ENABLE;
        goto EXIT;
    }

    while (_MI_AI_IMPL_HasChnGrpEnable(pDevImplStatus))
    {
        u8ChnGrpIdx = pDevImplStatus->u8CurProcessChnGrpIdx;
        AI_BUG_ON(3085, u8ChnGrpIdx >= pDevImplStatus->u8ChnGrpCnt);

        if (u8ChnGrpIdx == 0)
        {
            u32ReservedSize = u32FormatBytes * pDevImplStatus->u8MhalChnCnt;
            u32ReadSize     = pDevImplStatus->stDevAttr.u32PeriodSize * u32ReservedSize;
            AI_BUG_ON(3092, pDevImplStatus->u32TmpBufSize < u32ReadSize);

            _MI_AI_IMPL_CheckDevXrun(u16DevId);
            enAiDma = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
            s32Ret  = MHAL_AUDIO_AI_GetCurrDataLen(enAiDma, &u32DmaAvailableSize);
            if (s32Ret != MI_SUCCESS || u32DmaAvailableSize == 0)
            {
                _MI_AI_IMPL_CheckDevXrun(u16DevId);
                s32Ret = E_MI_ERR_CHN_NO_CONTENT;
                goto EXIT;
            }
            if (u32DmaAvailableSize < u32ReadSize + u32ReservedSize)
            {
                s32Ret = E_MI_ERR_CHN_NO_CONTENT;
                goto EXIT;
            }

            u64DurationUs = (MI_U64)(u32DmaAvailableSize - u32ReadSize) * 1000000;
            u64DurationUs = u64DurationUs / u32FormatBytes;
            u64DurationUs = u64DurationUs / pDevImplStatus->u8MhalChnCnt;
            u64DurationUs = u64DurationUs / pDevImplStatus->stDevAttr.enSampleRate;
            mi_sys_GetCurPts(&u64CurPts);
            pDevImplStatus->u64BufPts = u64CurPts - u64DurationUs;

            _MI_AI_IMPL_CheckDevXrun(u16DevId);
            s32Ret = MHAL_AUDIO_AI_Read_Data(enAiDma, pDevImplStatus->ps16TmpBufAddr, u32ReadSize);
            if (s32Ret < 0)
            {
                _MI_AI_IMPL_CheckDevXrun(u16DevId);
                AI_WARN(3139, "MI AI device %d failed to call MHAL_AUDIO_ReadDataIn, error[%d].\n", u16DevId, s32Ret);
                s32Ret = E_MI_ERR_CHN_NO_CONTENT;
                goto EXIT;
            }
            pDevImplStatus->u64ReadDataFromMhalCount++;

            CamOsRwsemDownWrite(&pDevImplStatus->stMhalChnFileLock);
            if (pDevImplStatus->bDumpMhalChnEnable == TRUE)
            {
                _MI_AI_IMPL_DumpMhalChnData(pDevImplStatus, pDevImplStatus->ps16TmpBufAddr, u32ReadSize);
            }
            CamOsRwsemUpWrite(&pDevImplStatus->stMhalChnFileLock);

            pDevImplStatus->u32ChnGrpBufSize =
                (_MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode)
                 + (pDevImplStatus->enEchoAmount == E_MI_AI_ECHO_PART ? 2 : 0))
                * (u32ReadSize / pDevImplStatus->u8MhalChnCnt);
        }

        pDevImplStatus->u8CurProcessChnGrpIdx++;
        if (pDevImplStatus->u8CurProcessChnGrpIdx >= pDevImplStatus->u8ChnGrpCnt)
        {
            pDevImplStatus->u8CurProcessChnGrpIdx = 0;
        }

        if (pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].bChnGrpEnable)
        {
            pstOutBufConfig->bNeedAllocOutputBuf[0]                               = TRUE;
            pstOutBufConfig->u32ChnId                                             = u8ChnGrpIdx;
            pstOutBufConfig->astOutputPortPerfBufConfig[0].eBufType               = E_MI_SYS_BUFDATA_RAW;
            pstOutBufConfig->astOutputPortPerfBufConfig[0].u32Flags               = MI_SYS_MAP_VA;
            pstOutBufConfig->astOutputPortPerfBufConfig[0].stRawCfg.u32Size       = pDevImplStatus->u32ChnGrpBufSize;
            pstOutBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts           = (MI_U64)-1;
            s32Ret                                                                = MI_SUCCESS;
            goto EXIT;
        }
    }
    s32Ret = E_MI_ERR_NOT_ENABLE;

EXIT:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static inline MI_BOOL _MI_AI_IMPL_IsNormalDevice(MI_U16 u16DevId)
{
    if (u16DevId >= MI_AI_PASSTHROUGH_DEV_START && u16DevId < MI_AI_MAX_DEV_ID)
    {
        return FALSE;
    }
    return TRUE;
}

static MI_ModuleDev_Proc_DbgFsCmd_t g_astAiDbgFsCmds[] = {
    {"set_inf_gain", _MI_AI_IMPL_ProcSetIfGain},     {"set_dpga_gain", _MI_AI_IMPL_ProcSetDpgaGain},
    {"set_dpga_mute", _MI_AI_IMPL_ProcSetDpgaMute},  {"singen", _MI_AI_IMPL_ProcSinGen},
    {"dump_mi_chn", _MI_AI_IMPL_ProcDumpMiChn},      {"dump_mhal_chn", _MI_AI_IMPL_ProcDumpMhalChn},
};

MI_S32 MI_AI_IMPL_DebugProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv,
                                     void *pUsrData)
{
    MI_U32 i;

    for (i = 0; i < sizeof(g_astAiDbgFsCmds) / sizeof(g_astAiDbgFsCmds[0]); i++)
    {
        if (g_astAiDbgFsCmds[i].fpExecCmd != NULL && strcmp((char *)argv[0], g_astAiDbgFsCmds[i].pu8Cmd) == 0)
        {
            g_astAiDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
        }
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AI_IMPL_RegisterDevice(MI_U16 u16DevId)
{
    MI_S32                      s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t     *pDevImplStatus;
    mi_sys_ModuleDevInfo_t     *pstModInfo;
    MI_SYS_DRV_HANDLE           hDevSysHandle;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    AI_CHECK_DEV(3264, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (pstModInfo == NULL)
    {
        AI_ERR(3273, "MI AI device %d failed to alloc memory for mi_sys_ModuleDevInfo_t.\n", u16DevId);
        return MI_AI_ERR_NOMEM;
    }
    memset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId = E_MI_MODULE_ID_AI;
    pstModInfo->u32DevId  = u16DevId;
    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        pstModInfo->u32DevPassNum                                 = 1;
        pstModInfo->u32DevInputPortNum                            = 0;
        pstModInfo->u32DevOutputPortNum                           = 1;
        pstModInfo->u32DevChnNum                                  = MI_AI_MAX_CHN_NUM;
        pstModInfo->astDevPassOps[0].EnqueueAsyncOutputTask       = _MI_AI_IMPL_EnqueueAsyncOutputTaskCb;
        pstModInfo->astDevPassOps[0].OnPollingAsyncOutputTaskConfig = _MI_AI_IMPL_OnPollingAsyncOutputTaskConfigCb;
    }
    pstModInfo->u32ThreadPriority = ThreadPriority;

    memset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
    stModuleProcfsOps.OnDumpDevAttr     = _MI_AI_IMPL_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_AI_IMPL_OnDumpChannelAttr;
    stModuleProcfsOps.OnHelp            = _MI_AI_IMPL_OnHelp;
    stModuleProcfsOps.OnExecCmd         = MI_AI_IMPL_DebugProcOnExecCmd;

    hDevSysHandle = mi_sys_RegisterDev(pstModInfo, pDevImplStatus, &stModuleProcfsOps,
                                       MI_SYS_Proc_CommonRealGetSelfDir(MI_DEVICE_GetSelfDir_ai()));
    if (hDevSysHandle == NULL)
    {
        AI_ERR(3325, "MI AI device %d fail to register dev.\n", u16DevId);
        s32Ret = MI_AI_ERR_BUSY;
    }
    else
    {
        pDevImplStatus->hDevSysHandle = hDevSysHandle;
    }
    CamOsMemRelease(pstModInfo);
    return s32Ret;
}

static inline MI_S32 _MI_AI_IMPL_UnRegisterDevice(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(3353, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];

    s32Ret = mi_sys_UnRegisterDev(pDevImplStatus->hDevSysHandle);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(3364, "MI AI device %d fail to unregister dev.\n", u16DevId);
        return s32Ret;
    }
    pDevImplStatus->hDevSysHandle = NULL;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (CamOsAtomicRead(&g_stAiRefCount) == 0)
    {
        s32Ret = MHAL_AUDIO_Init(NULL);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(3388, "MI_AI failed to call MHAL_AUDIO_Init.\n");
        }
    }
    CamOsAtomicIncReturn(&g_stAiRefCount);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (CamOsAtomicDecReturn(&g_stAiRefCount) == 0)
    {
        s32Ret = MHAL_AUDIO_DeInit();
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(3411, "MI_AI call failed to call MHAL_AUDIO_DeInit.\n");
        }
    }
    return s32Ret;
}

static inline MI_S32 _MI_AI_IMPL_AllocDmaBuffer(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    MI_U32                  u32DmaBufferSize;
    MI_U32                  u32FormatBytes;
    MI_U8                   u8BufName[64];
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_U32                  u32PeroidSizeOfApp;

    if (u16DevId >= MI_AI_MAX_DEV_NUM)
    {
        AI_ERR(3435, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", "", 3435, u16DevId,
               MI_AI_MAX_DEV_NUM - 1);
        return MI_AI_ERR_INVALID_DEVID;
    }
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    u32FormatBytes = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);

    if (AIDmaBufferSize != 0 && AIDmaBufferSize % 4 == 0)
    {
        pDevImplStatus->u32DmaBufSize = AIDmaBufferSize * 1024;
    }
    else
    {
        u32PeroidSizeOfApp = pDevImplStatus->u8MhalChnCnt * pDevImplStatus->stDevAttr.u32PeriodSize * u32FormatBytes;
        u32DmaBufferSize   = u32PeroidSizeOfApp * 16;
        if (u32DmaBufferSize <= 64 * 1024)
        {
            u32DmaBufferSize = 64 * 1024;
        }
        else if (u32DmaBufferSize <= 128 * 1024)
        {
            u32DmaBufferSize = 128 * 1024;
        }
        else if (u32DmaBufferSize <= 256 * 1024)
        {
            u32DmaBufferSize = 256 * 1024;
        }
        pDevImplStatus->u32DmaBufSize = u32DmaBufferSize;
    }

    memset(u8BufName, 0, sizeof(u8BufName));
    snprintf((char *)u8BufName, sizeof(u8BufName) - 1, "ai-Dev%d-dma", u16DevId);
    s32Ret = mi_sys_PrivateDevChnHeapAlloc(pDevImplStatus->hDevSysHandle, 0, NULL, u8BufName,
                                           pDevImplStatus->u32DmaBufSize, &pDevImplStatus->u64DmaBufPhyAddr, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(3484, "MI AI device %d failed to alloc sys private device channel heap!!!\n", u16DevId);
        return s32Ret;
    }

    pDevImplStatus->pDmaBufVirAddr =
        mi_sys_Vmap(pDevImplStatus->u64DmaBufPhyAddr, pDevImplStatus->u32DmaBufSize, FALSE);
    if (pDevImplStatus->pDmaBufVirAddr == NULL)
    {
        AI_ERR(3497, "MI AI device %d failed to vmap alloc buffer!!!\n", u16DevId);
        mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pDevImplStatus->u64DmaBufPhyAddr);
        return MI_AI_ERR_NOMEM;
    }
    memset(pDevImplStatus->pDmaBufVirAddr, 0, pDevImplStatus->u32DmaBufSize);
    return MI_SUCCESS;
}

static MI_S32 _MI_AI_IMPL_FreeDmaBuffer(MI_U16 u16DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(3526, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];

    if (pDevImplStatus->pDmaBufVirAddr != NULL)
    {
        mi_sys_UnVmap(pDevImplStatus->pDmaBufVirAddr);
        pDevImplStatus->pDmaBufVirAddr = NULL;
    }
    if (pDevImplStatus->u64DmaBufPhyAddr != 0)
    {
        s32Ret = mi_sys_PrivateDevChnHeapFree(pDevImplStatus->hDevSysHandle, 0, pDevImplStatus->u64DmaBufPhyAddr);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(3548, "MI_AO call failed to call mi_sys_PrivateDevChnHeapFree.\n");
        }
        pDevImplStatus->u64DmaBufPhyAddr = 0;
        pDevImplStatus->u32DmaBufSize    = 0;
    }
    return s32Ret;
}

static inline MI_S32 _MI_AI_IMPL_OpenDma(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MHAL_AI_Dma_e           enMhalDmaIdx;
    MHAL_AUDIO_PcmCfg_t     stDmaConfig;
    MI_U32                  u32FormatBytes;

    AI_CHECK_DEV(3572, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];

    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    enMhalDmaIdx   = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    u32FormatBytes = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);

    memset(&stDmaConfig, 0, sizeof(stDmaConfig));
    stDmaConfig.enRate = _MI_AI_IMPL_MiSampleRateToMhalSampleRate(pDevImplStatus->stDevAttr.enSampleRate);
    if (stDmaConfig.enRate == E_MHAL_AUDIO_RATE_96K || stDmaConfig.enRate == E_MHAL_AUDIO_RATE_192K)
    {
        stDmaConfig.enRate = E_MHAL_AUDIO_RATE_48K;
    }
    stDmaConfig.enWidth     = _MI_AI_IMPL_MiFormatToMhalBitWidth(pDevImplStatus->stDevAttr.enFormat);
    stDmaConfig.u16Channels = pDevImplStatus->u8MhalChnCnt;
    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        stDmaConfig.bInterleaved  = TRUE;
        stDmaConfig.pu8DmaArea    = pDevImplStatus->pDmaBufVirAddr;
        stDmaConfig.phyDmaAddr    = pDevImplStatus->u64DmaBufPhyAddr;
        stDmaConfig.u32PeriodSize = pDevImplStatus->stDevAttr.u32PeriodSize * stDmaConfig.u16Channels * u32FormatBytes;
        stDmaConfig.u32BufferSize = pDevImplStatus->u32DmaBufSize;
    }

    s32Ret = MHAL_AUDIO_AI_Config(enMhalDmaIdx, &stDmaConfig);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(3620, "MI AI device %d failed to call MHAL_AUDIO_AI_Config.\n", u16DevId);
        goto EXIT;
    }
    s32Ret = MHAL_AUDIO_AI_Open(enMhalDmaIdx);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(3633, "MI AI device %d failed to call MHAL_AUDIO_AI_Open.\n", u16DevId);
    }

EXIT:
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static inline MI_S32 _MI_AI_IMPL_AttachDma(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MHAL_AI_Dma_e           enMhalDmaIdx;
    MHAL_AI_Attach_t        stAiMhalAttach;
    MI_U8                   u8MutilChnSlotIdx;

    AI_CHECK_DEV(3660, u16DevId);
    enMhalDmaIdx   = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];

    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    memset(&stAiMhalAttach, 0, sizeof(stAiMhalAttach));
    stAiMhalAttach.enAiDma = enMhalDmaIdx;
    for (u8MutilChnSlotIdx = 0; u8MutilChnSlotIdx < MI_AI_MAX_IF_SLOT; u8MutilChnSlotIdx++)
    {
        if (u8MutilChnSlotIdx < pDevImplStatus->u8MhalChnCnt / 2)
        {
            stAiMhalAttach.aenAiIf[u8MutilChnSlotIdx] =
                _MI_AI_IMPL_MiIfToMhalIf(pDevImplStatus->aenAiIfs[u8MutilChnSlotIdx]);
        }
        else
        {
            stAiMhalAttach.aenAiIf[u8MutilChnSlotIdx] = E_MHAL_AI_IF_NONE;
        }
    }
    s32Ret = MHAL_AUDIO_AI_Attach(&stAiMhalAttach);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(3696, "MI AI device %d failed to call MHAL_AUDIO_AI_Attach.\n", u16DevId);
    }
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static inline MI_S32 _MI_AI_IMPL_StartDma(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MHAL_AI_Dma_e           enMhalDmaIdx;

    AI_CHECK_DEV(3721, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];

    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    enMhalDmaIdx = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    s32Ret       = MHAL_AUDIO_AI_Start(enMhalDmaIdx);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(3738, "MI AI device %d failed to call MHAL_AUDIO_AI_Start.\n", u16DevId);
    }
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    return s32Ret;
}

static MI_S32 _MI_AI_IMPL_CloseDma(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MHAL_AI_Dma_e           enMhalDmaIdx;

    AI_CHECK_DEV(3763, u16DevId);
    enMhalDmaIdx   = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];

    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_STARTED)
    {
        if (MHAL_AUDIO_AI_Stop(enMhalDmaIdx) != MI_SUCCESS)
        {
            AI_ERR(3777, "MI AI device %d failed to call MHAL_AUDIO_AI_Stop.\n", u16DevId);
        }
    }
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_ATTACHED || pDevImplStatus->eDevStatus == E_MI_AI_STATUS_STARTED)
    {
        if (MHAL_AUDIO_AI_Close(enMhalDmaIdx) != MI_SUCCESS)
        {
            AI_ERR(3787, "MI AI device %d failed to call MHAL_AUDIO_AI_Close.\n", u16DevId);
        }
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AI_IMPL_InitTimer(MI_U16 u16DevId)
{
    MI_S32                  s32Ret;
    MI_U32                  u32WakeUpMs;
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    pDevImplStatus = &g_pImplStatus[u16DevId];
    u32WakeUpMs    = pDevImplStatus->stDevAttr.u32PeriodSize * 1000 / pDevImplStatus->stDevAttr.enSampleRate
                  / pDevImplStatus->u8ChnGrpCnt;
    u32WakeUpMs = u32WakeUpMs > 1 ? u32WakeUpMs / 2 : 1;

    s32Ret = mi_sys_RegisterHwTimer(pDevImplStatus->hDevSysHandle, _MI_AI_IMPL_HwTimerCb, pDevImplStatus, u32WakeUpMs,
                                    &pDevImplStatus->pHwTimerHandle);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    s32Ret = mi_sys_EnableTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
    if (s32Ret != MI_SUCCESS)
    {
        mi_sys_UnRegisterHwTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
        pDevImplStatus->pHwTimerHandle = NULL;
    }
    return s32Ret;
}

static inline MI_S32 _MI_AI_IMPL_DeinitTimer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    pDevImplStatus = &g_pImplStatus[u16DevId];
    if (pDevImplStatus->pHwTimerHandle != NULL)
    {
        mi_sys_DisableTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
        mi_sys_UnRegisterHwTimer(pDevImplStatus->hDevSysHandle, pDevImplStatus->pHwTimerHandle);
        pDevImplStatus->pHwTimerHandle = NULL;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AI_IMPL_AllocTmpBuffer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_U32                  u32FormatBytes;

    if (u16DevId >= MI_AI_MAX_DEV_NUM)
    {
        AI_ERR(3875, "[%s:%d] invalid device id[%d], support device id[0, %d].\n", "", 3875, u16DevId,
               MI_AI_MAX_DEV_NUM - 1);
        return MI_AI_ERR_INVALID_DEVID;
    }
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    u32FormatBytes = _MI_AI_IMPL_FormatToBytes(pDevImplStatus->stDevAttr.enFormat);

    pDevImplStatus->u32TmpBufSize =
        pDevImplStatus->u8MhalChnCnt * pDevImplStatus->stDevAttr.u32PeriodSize * u32FormatBytes;
    pDevImplStatus->ps16TmpBufAddr = CamOsMemAlloc(pDevImplStatus->u32TmpBufSize);
    if (pDevImplStatus->ps16TmpBufAddr == NULL)
    {
        AI_ERR(3889, "MI AI device %d failed to alloc tmp buffer.\n", u16DevId);
        return MI_AI_ERR_NOMEM;
    }
    memset(pDevImplStatus->ps16TmpBufAddr, 0, pDevImplStatus->u32TmpBufSize);
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AI_IMPL_FreeTmpBuffer(MI_U16 u16DevId)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(3915, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    if (pDevImplStatus->ps16TmpBufAddr != NULL)
    {
        CamOsMemRelease(pDevImplStatus->ps16TmpBufAddr);
        pDevImplStatus->ps16TmpBufAddr = NULL;
        pDevImplStatus->u32TmpBufSize  = 0;
    }
    return MI_SUCCESS;
}

inline MI_BOOL _MI_AI_IMPL_CheckIfsAttachToDevice(MI_U16 u16DevId, MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize)
{
    MI_U8       u8AiIfIdx;
    MI_U8       u8SupportIfIdx;
    MI_U8       u8SupportIfCnt;
    MI_AI_If_e *penSupportIfs;

    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        penSupportIfs  = g_pDevSupportIfsArray[0];
        u8SupportIfCnt = g_aU8DevSupportIfCnt[0];
    }
    else
    {
        if (u16DevId - MI_AI_PASSTHROUGH_DEV_START
            >= sizeof(g_pPassthroughDevSupportIfsArray) / sizeof(g_pPassthroughDevSupportIfsArray[0]))
        {
            AI_ERR(3960, "Dev%d is not support now !\n", u16DevId);
            return FALSE;
        }
        penSupportIfs  = g_pPassthroughDevSupportIfsArray[0];
        u8SupportIfCnt = g_aU8PassthroughDevSupportIfCnt[0];
    }

    for (u8AiIfIdx = 0; u8AiIfIdx < u8AiIfSize; u8AiIfIdx++)
    {
        for (u8SupportIfIdx = 0; u8SupportIfIdx < u8SupportIfCnt; u8SupportIfIdx++)
        {
            if (aenAiIfs[u8AiIfIdx] == penSupportIfs[u8SupportIfIdx])
            {
                break;
            }
        }
        if (u8SupportIfIdx == u8SupportIfCnt)
        {
            return FALSE;
        }
    }
    return TRUE;
}

static inline MI_S32 _MI_AI_IMPL_GetI2sRxUsingStateFromAttachIf(MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize,
                                                                MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
{
    MI_U8 u8AiIfIdx;

    AI_CHECK_POINTER(3999, aenAiIfs);
    for (u8AiIfIdx = 0; u8AiIfIdx < u8AiIfSize; u8AiIfIdx++)
    {
        switch (aenAiIfs[u8AiIfIdx])
        {
            case E_MI_AI_IF_I2S_A_01 ... E_MI_AI_IF_I2S_A_ef:
                if (u8I2sSetNum > 0)
                    bUseI2sRx[0] = TRUE;
                break;
            case E_MI_AI_IF_I2S_B_01 ... E_MI_AI_IF_I2S_B_ef:
                if (u8I2sSetNum > 1)
                    bUseI2sRx[1] = TRUE;
                break;
            case E_MI_AI_IF_I2S_C_01 ... E_MI_AI_IF_I2S_C_ef:
                if (u8I2sSetNum > 2)
                    bUseI2sRx[2] = TRUE;
                break;
            case E_MI_AI_IF_I2S_D_01 ... E_MI_AI_IF_I2S_D_ef:
                if (u8I2sSetNum > 3)
                    bUseI2sRx[3] = TRUE;
                break;
            default:
                break;
        }
    }
    return MI_SUCCESS;
}

static inline MI_U32 _MI_AI_IMPL_GetAttachedEchoIfCnt(MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize)
{
    MI_U8 u8AiIfIdx;
    MI_U8 u8EchoIfCnt = 0;

    for (u8AiIfIdx = 0; u8AiIfIdx < u8AiIfSize; u8AiIfIdx++)
    {
        if (aenAiIfs[u8AiIfIdx] == E_MI_AI_IF_ECHO_A)
        {
            u8EchoIfCnt++;
        }
    }
    return u8EchoIfCnt;
}

static inline MI_S32 _MI_AI_IMPL_GetChnGrpCntAndEchoAmount(MI_U8 u8AttachedEchoIfCnt, MI_U8 u8ChnCntOfSoundMode,
                                                           MI_U8 u8AttachIfCnt, MI_U8 *pu8ChnGrpCnt,
                                                           _MI_AI_Dev_EchoAmount_e *penEchoAmount)
{
    if (u8AttachedEchoIfCnt == 0)
    {
        if (u8AttachIfCnt * 2 % u8ChnCntOfSoundMode != 0)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        *pu8ChnGrpCnt  = u8AttachIfCnt * 2 / u8ChnCntOfSoundMode;
        *penEchoAmount = E_MI_AI_ECHO_NONE;
    }
    else if (u8AttachedEchoIfCnt < u8AttachIfCnt)
    {
        if ((u8AttachIfCnt - 1) * 2 % u8ChnCntOfSoundMode != 0)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        *pu8ChnGrpCnt  = (u8AttachIfCnt - 1) * 2 / u8ChnCntOfSoundMode;
        *penEchoAmount = E_MI_AI_ECHO_PART;
    }
    else if (u8AttachedEchoIfCnt == u8AttachIfCnt)
    {
        if (u8AttachIfCnt * 2 % u8ChnCntOfSoundMode != 0)
        {
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        *pu8ChnGrpCnt  = u8AttachIfCnt * 2 / u8ChnCntOfSoundMode;
        *penEchoAmount = E_MI_AI_ECHO_ALL;
    }
    return MI_SUCCESS;
}

static inline MI_S32 _MI_AI_IMPL_CheckI2sAttrBeforeAttach(_MI_AI_DevImplStatus_t *pDevImplStatus, MI_BOOL *bUseI2sRx,
                                                          MI_U8 u8I2sSetNum)
{
    MI_AUDIO_I2sConfig_t stUnInitI2sConfig;
    MI_U8                u8I2sRxIdx;
    MI_U16               u16DevId;

    memset(&stUnInitI2sConfig, 0, sizeof(stUnInitI2sConfig));
    AI_CHECK_POINTER(4116, pDevImplStatus);

    u16DevId = _MI_AI_IMPL_GetDevFromDevImplStatus(pDevImplStatus);
    for (u8I2sRxIdx = 0; u8I2sRxIdx < u8I2sSetNum; u8I2sRxIdx++)
    {
        if (!bUseI2sRx[u8I2sRxIdx])
        {
            continue;
        }
        if (memcmp(&g_aI2sRxConfig[u8I2sRxIdx], &stUnInitI2sConfig, sizeof(stUnInitI2sConfig)) == 0)
        {
            AI_ERR(4127, "The I2s Rx %c is uninitialized.\n", 'A' + u8I2sRxIdx);
            return MI_AI_ERR_ILLEGAL_PARAM;
        }
        if (pDevImplStatus->stDevAttr.enSampleRate != g_aI2sRxConfig[u8I2sRxIdx].enSampleRate)
        {
            AI_ERR(4133, "The sample rate of I2S RX %c[%d] is not match to MI AI device %d[%d].\n", 'A' + u8I2sRxIdx,
                   g_aI2sRxConfig[u8I2sRxIdx].enSampleRate, u16DevId, pDevImplStatus->stDevAttr.enSampleRate);
            return MI_AI_ERR_NOT_PERM;
        }
    }
    return MI_SUCCESS;
}

static inline void _MI_AI_IMPL_AddI2sRxRefCnt(MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
{
    MI_U8 u8I2sRxIdx;

    for (u8I2sRxIdx = 0; u8I2sRxIdx < u8I2sSetNum; u8I2sRxIdx++)
    {
        if (bUseI2sRx[u8I2sRxIdx])
        {
            g_au8I2sRxRefCnt[u8I2sRxIdx]++;
        }
    }
}

static inline void _MI_AI_IMPL_SubI2sRxRefCnt(MI_BOOL *bUseI2sRx, MI_U8 u8I2sSetNum)
{
    MI_U8 u8I2sRxIdx;

    for (u8I2sRxIdx = 0; u8I2sRxIdx < u8I2sSetNum; u8I2sRxIdx++)
    {
        if (bUseI2sRx[u8I2sRxIdx])
        {
            g_au8I2sRxRefCnt[u8I2sRxIdx]--;
            if (g_au8I2sRxRefCnt[u8I2sRxIdx] == 0)
            {
                memset(&g_aI2sRxConfig[u8I2sRxIdx], 0, sizeof(g_aI2sRxConfig[u8I2sRxIdx]));
            }
        }
    }
}

static inline MI_BOOL _MI_AI_IMPL_CheckAttachedEchoAndGetIdx(_MI_AI_DevImplStatus_t *pDevImplStatus,
                                                             MI_U8                  *pu8EchoIfSlotIdx)
{
    MI_U8 u8AiIfIdx;

    for (u8AiIfIdx = 0; u8AiIfIdx < MI_AI_MAX_IF_SLOT; u8AiIfIdx++)
    {
        if (pDevImplStatus->aenAiIfs[u8AiIfIdx] == E_MI_AI_IF_ECHO_A)
        {
            *pu8EchoIfSlotIdx = u8AiIfIdx;
            return TRUE;
        }
    }
    return FALSE;
}

void MI_AI_IMPL_InitGlobalData(void)
{
    MI_U32 i;
    MI_U32 j;

    if (g_pImplStatus != NULL)
    {
        return;
    }
    g_pImplStatus = CamOsMemAlloc(sizeof(_MI_AI_DevImplStatus_t) * MI_AI_IMPL_DEV_NUM);
    BUG_ON(g_pImplStatus == NULL);
    memset(g_pImplStatus, 0, sizeof(_MI_AI_DevImplStatus_t) * MI_AI_IMPL_DEV_NUM);
    for (i = 0; i < MI_AI_MAX_DEV_ID; i++)
    {
        g_pImplStatus[AI_DEV_TO_IDX(i)].eDevStatus = E_MI_AI_STATUS_UNINIT;
        CamOsMutexInit(&g_pImplStatus[AI_DEV_TO_IDX(i)].stResourceLock);
        CamOsRwsemInit(&g_pImplStatus[AI_DEV_TO_IDX(i)].stDevApiLock);
        CamOsRwsemInit(&g_pImplStatus[AI_DEV_TO_IDX(i)].stMhalChnFileLock);
        CamOsRwsemInit(&g_pImplStatus[AI_DEV_TO_IDX(i)].stMiChnGrpFileLock);
        for (j = 0; j < MI_AI_MAX_CHN_NUM + 1; j++)
        {
            CamOsRwsemInit(&g_pImplStatus[AI_DEV_TO_IDX(i)].stChnGrpApiLock[j]);
        }
    }
}

void MI_AI_IMPL_DeInitGlobalData(void)
{
    MI_U32 i;
    MI_U32 j;

    if (g_pImplStatus == NULL)
    {
        return;
    }
    for (i = 0; i < MI_AI_MAX_DEV_ID; i++)
    {
        CamOsMutexDestroy(&g_pImplStatus[AI_DEV_TO_IDX(i)].stResourceLock);
        CamOsRwsemDeinit(&g_pImplStatus[AI_DEV_TO_IDX(i)].stDevApiLock);
        CamOsRwsemDeinit(&g_pImplStatus[AI_DEV_TO_IDX(i)].stMhalChnFileLock);
        CamOsRwsemDeinit(&g_pImplStatus[AI_DEV_TO_IDX(i)].stMiChnGrpFileLock);
        for (j = 0; j < MI_AI_MAX_CHN_NUM + 1; j++)
        {
            CamOsRwsemDeinit(&g_pImplStatus[AI_DEV_TO_IDX(i)].stChnGrpApiLock[j]);
        }
    }
    CamOsMemRelease(g_pImplStatus);
    g_pImplStatus = NULL;
}

MI_S32 MI_AI_IMPL_Open(MI_U16 u16DevId, MI_AI_Attr_t *pstAttr)
{
    MI_S32                     s32Ret;
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U32                     u32ChnIdx;

    AI_ENTER(4670);
    AI_CHECK_DEV(4673, u16DevId);
    AI_CHECK_POINTER(4674, pstAttr);
    AI_CHECK_FORMAT(4675, pstAttr->enFormat);
    AI_CHECK_SOUND_MODE(4676, pstAttr->enSoundMode);
    AI_CHECK_SAMPLE_RATE(4677, pstAttr->enSampleRate);
    if (pstAttr->u32PeriodSize == 0)
    {
        AI_ERR(4681, "The period size of MI AI device %d is invalid.\n", u16DevId);
        AI_EXIT_ERR(4682);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_UNINIT)
    {
        if (memcmp(pstAttr, &pDevImplStatus->stDevAttr, sizeof(MI_AI_Attr_t)) == 0)
        {
            pDevImplStatus->u8RefCnt++;
            s32Ret = MI_SUCCESS;
            goto EXIT;
        }
        AI_ERR(4705, "The status of MI AI device %d is not uninit.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto EXIT;
    }

    memcpy(&pDevImplStatus->stDevAttr, pstAttr, sizeof(MI_AI_Attr_t));
    s32Ret = _MI_AI_IMPL_RegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(4718, "MI AI device %d failed to register dev.\n", u16DevId);
        goto EXIT;
    }

    pDevImplStatus->eDevStatus               = E_MI_AI_STATUS_OPENED;
    pDevImplStatus->u64ReadDataFromMhalCount = 0;
    pDevImplStatus->u8CurProcessChnGrpIdx    = 0;
    pDevImplStatus->bDumpMhalChnEnable       = FALSE;
    pDevImplStatus->astMhalChnFile[0]        = NULL;
    for (u32ChnIdx = 0; u32ChnIdx < MI_AI_MAX_CHN_NUM; u32ChnIdx++)
    {
        pChnGrpImplStatus                          = &pDevImplStatus->astChnGrpImplStatus[u32ChnIdx];
        pChnGrpImplStatus->bDumpMiChnEnable        = FALSE;
        pChnGrpImplStatus->astMiChnFile[u32ChnIdx] = NULL;
    }
    pDevImplStatus->u8RefCnt++;
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    AI_EXIT_OK(4745);
    return MI_SUCCESS;

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    AI_EXIT_ERR(4756);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_AttachIf(MI_U16 u16DevId, MI_AI_If_e *aenAiIfs, MI_U8 u8AiIfSize)
{
    MI_S32                  s32Ret;
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_U8                   u8AttachedEchoIfCnt;
    MI_U8                   u8ChnCntOfSoundMode;
    MI_BOOL                 bUseI2sRx[MI_AI_MAX_I2S_RX_NUM] = {FALSE};

    AI_ENTER(4780);
    AI_CHECK_DEV(4782, u16DevId);
    AI_CHECK_POINTER(4783, aenAiIfs);
    if (u8AiIfSize == 0 || u8AiIfSize > MI_AI_MAX_IF_SLOT)
    {
        AI_ERR(4787, "invalid u8AiIfSize[%d].\n", u8AiIfSize);
        AI_EXIT_ERR(4788);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }

    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_UNINIT)
    {
        AI_ERR(4803, "The status of MI AI device %d is not opened.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto EXIT;
    }
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_OPENED)
    {
        if (memcmp(aenAiIfs, pDevImplStatus->aenAiIfs, u8AiIfSize * sizeof(MI_AI_If_e)) == 0)
        {
            s32Ret = MI_SUCCESS;
            goto EXIT;
        }
        AI_ERR(4816, "The status of MI AI device %d is not opened or already attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto EXIT;
    }

    _MI_AI_IMPL_GetI2sRxUsingStateFromAttachIf(aenAiIfs, u8AiIfSize, bUseI2sRx, MI_AI_MAX_I2S_RX_NUM);
    s32Ret = _MI_AI_IMPL_CheckI2sAttrBeforeAttach(pDevImplStatus, bUseI2sRx, MI_AI_MAX_I2S_RX_NUM);
    if (s32Ret != MI_SUCCESS)
    {
        goto EXIT;
    }
    if (!_MI_AI_IMPL_CheckIfsAttachToDevice(u16DevId, aenAiIfs, u8AiIfSize))
    {
        AI_ERR(4837, "Dev%d can not support this interface array.\n", u16DevId);
        s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
        goto EXIT;
    }

    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        u8AttachedEchoIfCnt = _MI_AI_IMPL_GetAttachedEchoIfCnt(aenAiIfs, u8AiIfSize);
        if (u8AttachedEchoIfCnt < u8AiIfSize && u8AttachedEchoIfCnt > 0
            && aenAiIfs[u8AiIfSize - 1] != E_MI_AI_IF_ECHO_A)
        {
            AI_ERR(4851, "Echo must be the last interface when using echo.");
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto EXIT;
        }
        u8ChnCntOfSoundMode = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        s32Ret = _MI_AI_IMPL_GetChnGrpCntAndEchoAmount(u8AttachedEchoIfCnt, u8ChnCntOfSoundMode, u8AiIfSize,
                                                       &pDevImplStatus->u8ChnGrpCnt, &pDevImplStatus->enEchoAmount);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(4864, "The attach info is not match to the sound mode of MI AI device %d.\n", u16DevId);
            goto EXIT;
        }
    }

    memcpy(pDevImplStatus->aenAiIfs, aenAiIfs, u8AiIfSize * sizeof(MI_AI_If_e));
    pDevImplStatus->u8MhalChnCnt = u8AiIfSize * 2;
    if (pDevImplStatus->u8MhalChnCnt == 6)
    {
        pDevImplStatus->aenAiIfs[3]  = E_MI_AI_IF_ECHO_A;
        pDevImplStatus->u8MhalChnCnt = 8;
    }

    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        s32Ret = _MI_AI_IMPL_AllocDmaBuffer(u16DevId);
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(4887, "MI AI device %d failed to alloc dma buffer.\n", u16DevId);
            goto EXIT;
        }

        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        s32Ret = _MI_AI_IMPL_AllocTmpBuffer(u16DevId);
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(4898, "MI AI device %d failed to alloc tmp buffer.\n", u16DevId);
            goto FREE_DMA_BUFFER;
        }
    }

    s32Ret = _MI_AI_IMPL_OpenDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(4908, "MI AI device %d failed to open dma. \n", u16DevId);
        goto FREE_TMP_BUFFER;
    }
    s32Ret = _MI_AI_IMPL_AttachDma(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(4916, "MI AI device %d failed to attach dma. \n", u16DevId);
        goto CLOSE_DMA;
    }

    _MI_AI_IMPL_AddI2sRxRefCnt(bUseI2sRx, MI_AI_MAX_I2S_RX_NUM);

    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        s32Ret = _MI_AI_IMPL_InitTimer(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(4932, "MI AI device %d failed to init timer. \n", u16DevId);
            goto SUB_I2S_REF;
        }
    }

    pDevImplStatus->eDevStatus = E_MI_AI_STATUS_ATTACHED;
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    AI_EXIT_OK(4940);
    return MI_SUCCESS;

SUB_I2S_REF:
    _MI_AI_IMPL_SubI2sRxRefCnt(bUseI2sRx, MI_AI_MAX_I2S_RX_NUM);
CLOSE_DMA:
    MHAL_AUDIO_AI_Close(_MI_AI_IMPL_MiDevToMhalDev(u16DevId));
FREE_TMP_BUFFER:
    _MI_AI_IMPL_FreeTmpBuffer(u16DevId);
FREE_DMA_BUFFER:
    _MI_AI_IMPL_FreeDmaBuffer(u16DevId);
EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    AI_EXIT_ERR(4967);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_Close(MI_U16 u16DevId)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_U32                  u32ChnGrpIdx;
    MI_BOOL                 bUseI2sRx[MI_AI_MAX_I2S_RX_NUM] = {FALSE};

    AI_CHECK_DEV(4988, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    CamOsRwsemDownWrite(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_UNINIT)
    {
        goto EXIT;
    }
    pDevImplStatus->u8RefCnt--;
    if (pDevImplStatus->u8RefCnt != 0)
    {
        goto EXIT;
    }

    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        for (u32ChnGrpIdx = 0; u32ChnGrpIdx < MI_AI_MAX_CHN_NUM; u32ChnGrpIdx++)
        {
            if (pDevImplStatus->astChnGrpImplStatus[u32ChnGrpIdx].bChnGrpEnable == TRUE)
            {
                s32Ret = MI_AI_ERR_BUSY;
                AI_ERR(5018, "MI AI device %d Chn%d is enabled.\n", u16DevId, u32ChnGrpIdx);
                pDevImplStatus->u8RefCnt++;
                goto EXIT;
            }
        }
        _MI_AI_IMPL_DeinitTimer(u16DevId);
    }

    CamOsMutexLock(&pDevImplStatus->stResourceLock);
    s32Ret = _MI_AI_IMPL_CloseDma(u16DevId);
    CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(5040, "MI AI device %d failed to close dma.\n", u16DevId);
    }

    if (_MI_AI_IMPL_IsNormalDevice(u16DevId))
    {
        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        s32Ret = _MI_AI_IMPL_FreeTmpBuffer(u16DevId);
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(5052, "MI AI device %d failed to free tmp buffer.\n", u16DevId);
        }

        CamOsMutexLock(&pDevImplStatus->stResourceLock);
        s32Ret = _MI_AI_IMPL_FreeDmaBuffer(u16DevId);
        CamOsMutexUnlock(&pDevImplStatus->stResourceLock);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(5062, "MI AI device %d failed to free dma buffer.\n", u16DevId);
        }
    }

    s32Ret = _MI_AI_IMPL_UnRegisterDevice(u16DevId);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(5071, "MI AI device %d destroy device error!!!\n", u16DevId);
    }

    CamOsRwsemDownWrite(&pDevImplStatus->stMhalChnFileLock);
    if (pDevImplStatus->bDumpMhalChnEnable)
    {
        _MI_AI_IMPL_CloseAllDumpMhalChnFile(pDevImplStatus);
        pDevImplStatus->bDumpMhalChnEnable = FALSE;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMhalChnFileLock);

    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_ATTACHED || pDevImplStatus->eDevStatus == E_MI_AI_STATUS_STARTED)
    {
        _MI_AI_IMPL_GetI2sRxUsingStateFromAttachIf(pDevImplStatus->aenAiIfs, MI_AI_MAX_IF_SLOT, bUseI2sRx,
                                                   MI_AI_MAX_I2S_RX_NUM);
        _MI_AI_IMPL_SubI2sRxRefCnt(bUseI2sRx, MI_AI_MAX_I2S_RX_NUM);
    }

    pDevImplStatus->eDevStatus = E_MI_AI_STATUS_UNINIT;
    memset(pDevImplStatus->astChnGrpImplStatus, 0, sizeof(pDevImplStatus->astChnGrpImplStatus));
    pDevImplStatus->u8CurProcessChnGrpIdx = 0;
    pDevImplStatus->u8MhalChnCnt          = 0;
    pDevImplStatus->u8ChnGrpCnt           = 0;
    memset(pDevImplStatus->aenAiIfs, 0, sizeof(pDevImplStatus->aenAiIfs));
    pDevImplStatus->enEchoAmount             = E_MI_AI_ECHO_NONE;
    pDevImplStatus->u32ChnGrpBufSize         = 0;
    pDevImplStatus->u64ReadDataFromMhalCount = 0;

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetChipDevNum(MI_U8 *pu8ChipDevNum)
{
    *pu8ChipDevNum = MI_AI_MAX_DEV_NUM;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetChnNumOfDev(MI_U16 u16DevId, MI_U8 *pu8ChnNumOfDev)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(5141, u16DevId);
    AI_CHECK_POINTER(5142, pu8ChnNumOfDev);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    *pu8ChnNumOfDev = pDevImplStatus->u8ChnGrpCnt;
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetDevAttr(MI_U16 u16DevId, MI_AI_Attr_t *pstAttr)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(5170, u16DevId);
    AI_CHECK_POINTER(5171, pstAttr);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_UNINIT)
    {
        AI_ERR(5182, "The status of MI AI device %d is not opened.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_CONFIG;
        goto EXIT;
    }
    memcpy(pstAttr, &pDevImplStatus->stDevAttr, sizeof(MI_AI_Attr_t));

EXIT:
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_EnableChnGrp(MI_U16 u16DevId, MI_U8 u8ChnGrpId)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;

    AI_CHECK_DEV(5210, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    AI_CHECK_CHNGRP(5211, u8ChnGrpId, pDevImplStatus->u8ChnGrpCnt);
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId];

    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpId]);
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        AI_ERR(5228, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto EXIT;
    }
    if (pChnGrpImplStatus->bChnGrpEnable == TRUE)
    {
        goto EXIT;
    }
    if (pDevImplStatus->eDevStatus == E_MI_AI_STATUS_ATTACHED)
    {
        s32Ret = _MI_AI_IMPL_StartDma(u16DevId);
        if (s32Ret != MI_SUCCESS)
        {
            AI_ERR(5245, "MI AI device %d failed to start dma.\n", u16DevId);
            s32Ret = MI_AI_ERR_BUSY;
            goto EXIT;
        }
        pDevImplStatus->eDevStatus               = E_MI_AI_STATUS_STARTED;
        pDevImplStatus->u64ReadDataFromMhalCount = 0;
    }

    s32Ret = mi_sys_EnableChannel(pDevImplStatus->hDevSysHandle, u8ChnGrpId);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(5259, "MI AI device %d Chn%d failed to enable channel.\n", u16DevId, u8ChnGrpId);
        goto EXIT;
    }
    s32Ret = mi_sys_EnableOutputPort(pDevImplStatus->hDevSysHandle, u8ChnGrpId, 0, 0);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(5267, "MI AI device %d Chn %d failed to enable output port.\n", u16DevId, u8ChnGrpId);
        mi_sys_DisableChannel(pDevImplStatus->hDevSysHandle, u8ChnGrpId);
        goto EXIT;
    }
    pChnGrpImplStatus->bChnGrpEnable      = TRUE;
    pChnGrpImplStatus->u64ReadTotalFrmCnt = 0;
    pChnGrpImplStatus->u64BufIndex        = 0;

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpId]);
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_DisableChnGrp(MI_U16 u16DevId, MI_U8 u8ChnGrpId)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U32                     u32PhyChnIdx;

    AI_CHECK_DEV(5300, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    AI_CHECK_CHNGRP(5301, u8ChnGrpId, pDevImplStatus->u8ChnGrpCnt);
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpId];

    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpId]);
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        AI_ERR(5318, "The status of MI AI device %d is not attached/started.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto EXIT;
    }
    if (pChnGrpImplStatus->bChnGrpEnable == FALSE)
    {
        goto EXIT;
    }

    s32Ret = mi_sys_DisableChannel(pDevImplStatus->hDevSysHandle, u8ChnGrpId);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(5333, "MI AI device %d Chn%d failed to disable channel.\n", u16DevId, u8ChnGrpId);
        goto EXIT;
    }
    s32Ret = mi_sys_DisableOutputPort(pDevImplStatus->hDevSysHandle, u8ChnGrpId, 0, 0);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(5340, "MI AI device %d Chn%d failed to disable output port.\n", u16DevId, u8ChnGrpId);
        goto EXIT;
    }

    CamOsRwsemDownWrite(&pDevImplStatus->stMiChnGrpFileLock);
    if (pChnGrpImplStatus->bDumpMiChnEnable)
    {
        for (u32PhyChnIdx = 0; u32PhyChnIdx < MI_AI_MAX_CHN_NUM; u32PhyChnIdx++)
        {
            if (pChnGrpImplStatus->astMiChnFile[u32PhyChnIdx])
            {
                filp_close(pChnGrpImplStatus->astMiChnFile[u32PhyChnIdx], NULL);
                pChnGrpImplStatus->astMiChnFile[u32PhyChnIdx] = NULL;
            }
        }
        pChnGrpImplStatus->bDumpMiChnEnable = FALSE;
    }
    CamOsRwsemUpWrite(&pDevImplStatus->stMiChnGrpFileLock);
    pChnGrpImplStatus->bChnGrpEnable = FALSE;

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpId]);
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetMute(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, const MI_BOOL *abMutes, MI_U8 u8MuteSize)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MHAL_AI_Dma_e              enMhalDmaIdx;
    MI_U8                      u8ChnCntOfChnGrp;
    MI_U8                      u8PhyChnStart;
    MI_U8                      u8PhyChnEnd;
    MI_U8                      u8SetChnCnt;
    MI_S32                     i;

    AI_CHECK_DEV(5399, u16DevId);
    AI_CHECK_CHNGRP(5420, u8ChnGrpIdx, MI_AI_MAX_CHN_NUM);
    AI_CHECK_POINTER(5421, abMutes);
    pDevImplStatus    = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx];

    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        AI_ERR(5415, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto EXIT;
    }
    if (u8ChnGrpIdx >= pDevImplStatus->u8ChnGrpCnt)
    {
        AI_ERR(5420, "[%s:%d] invalid channel group id[%d], support device id[0, %d].\n", "", 5420, u8ChnGrpIdx,
               pDevImplStatus->u8ChnGrpCnt - 1);
        s32Ret = MI_AI_ERR_INVALID_CHNGRPID;
        goto EXIT;
    }

    u8ChnCntOfChnGrp = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    u8SetChnCnt      = u8MuteSize < u8ChnCntOfChnGrp ? u8MuteSize : u8ChnCntOfChnGrp;
    memcpy(pChnGrpImplStatus->abMutes, abMutes, u8SetChnCnt * sizeof(MI_BOOL));

    enMhalDmaIdx  = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    u8PhyChnStart = u8ChnGrpIdx * u8ChnCntOfChnGrp;
    u8PhyChnEnd   = u8PhyChnStart + u8SetChnCnt;
    for (i = 0; (MI_U8)(u8PhyChnStart + i) < u8PhyChnEnd; i++)
    {
        if (MHAL_AUDIO_AI_Dpga_Mute(enMhalDmaIdx, u8PhyChnStart + i, pChnGrpImplStatus->abMutes[i]) != MI_SUCCESS)
        {
            AI_ERR(5440, "MI AI device %d ChnGrp %d Chn %d failed to set mute.\n", u16DevId, u8ChnGrpIdx, i);
            s32Ret = MI_AI_ERR_BUSY;
            goto EXIT;
        }
    }

EXIT:
    CamOsRwsemUpWrite(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetMute(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, MI_BOOL *abMutes, MI_U8 *pu8MuteSize)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U8                      u8ChnCntOfChnGrp;

    AI_CHECK_DEV(5472, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    AI_CHECK_CHNGRP(5473, u8ChnGrpIdx, pDevImplStatus->u8ChnGrpCnt);
    AI_CHECK_POINTER(5474, abMutes);
    AI_CHECK_POINTER(5475, pu8MuteSize);
    pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx];

    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        AI_ERR(5491, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto EXIT;
    }
    u8ChnCntOfChnGrp = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
    *pu8MuteSize     = u8ChnCntOfChnGrp;
    memcpy(abMutes, pChnGrpImplStatus->abMutes, u8ChnCntOfChnGrp * sizeof(MI_BOOL));

EXIT:
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemUpRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    return s32Ret;
}

#define AI_CHNGRP_LOCK(pDev, grp) \
    ((grp) == MI_AI_ECHO_CHN_GROUP_ID ? &(pDev)->stChnGrpApiLock[MI_AI_MAX_CHN_NUM] : &(pDev)->stChnGrpApiLock[grp])

MI_S32 MI_AI_IMPL_SetDpgaGain(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, const MI_S8 *as8DpgaGain, MI_U8 u8GainSize)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus = NULL;
    MI_U8                      u8ChnCntOfChnGrp  = 0;
    MI_U8                      u8PhyChnIdx;
    MI_U8                      u8PhyChnStart;
    MI_U8                      u8PhyChnEnd;
    MI_U8                      u8SetChnCnt;
    MHAL_AI_Dma_e              enMhalDmaIdx;
    MI_U8                      u8EchoIfSlotIdx = 0;
    MI_S32                     i;

    AI_CHECK_DEV(5528, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    AI_CHECK_CHNGRP_OR_ECHO(5529, u8ChnGrpIdx, pDevImplStatus->u8ChnGrpCnt);
    AI_CHECK_POINTER(5530, as8DpgaGain);

    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownWrite(AI_CHNGRP_LOCK(pDevImplStatus, u8ChnGrpIdx));
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        AI_ERR(5555, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto EXIT;
    }

    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        if (!_MI_AI_IMPL_CheckAttachedEchoAndGetIdx(pDevImplStatus, &u8EchoIfSlotIdx))
        {
            AI_ERR(5564, "MI AI device %d does not attach echo.\n", u16DevId);
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto EXIT;
        }
        u8SetChnCnt = u8GainSize < 2 ? u8GainSize : 2;
    }
    else
    {
        pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx];
        u8ChnCntOfChnGrp  = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        u8SetChnCnt       = u8GainSize < u8ChnCntOfChnGrp ? u8GainSize : u8ChnCntOfChnGrp;
    }

    for (u8PhyChnIdx = 0; u8PhyChnIdx < u8SetChnCnt; u8PhyChnIdx++)
    {
        if (as8DpgaGain[u8PhyChnIdx] < MI_AI_MIN_DPGA_GAIN || as8DpgaGain[u8PhyChnIdx] > MI_AI_MAX_DPGA_GAIN)
        {
            s32Ret = MI_AI_ERR_ILLEGAL_PARAM;
            goto EXIT;
        }
    }

    enMhalDmaIdx = _MI_AI_IMPL_MiDevToMhalDev(u16DevId);
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        memcpy(pDevImplStatus->as8EchoDpgaGain, as8DpgaGain, (MI_S8)u8SetChnCnt);
        u8PhyChnStart = u8EchoIfSlotIdx * 2;
        u8PhyChnEnd   = u8EchoIfSlotIdx * 2 + (MI_S8)u8SetChnCnt;
        for (i = 0; (MI_U8)(u8PhyChnStart + i) < u8PhyChnEnd; i++)
        {
            if (MHAL_AUDIO_AI_Dpga_Gain(enMhalDmaIdx, u8PhyChnStart + i, pDevImplStatus->as8EchoDpgaGain[i])
                != MI_SUCCESS)
            {
                AI_ERR(5603, "MI AI device %d failed to set echo dpga gain.\n", u16DevId);
                s32Ret = MI_AI_ERR_BUSY;
                goto EXIT;
            }
        }
    }
    else
    {
        memcpy(pChnGrpImplStatus->as8DpgaGain, as8DpgaGain, (MI_S8)u8SetChnCnt);
        u8PhyChnStart = u8ChnGrpIdx * u8ChnCntOfChnGrp;
        u8PhyChnEnd   = u8PhyChnStart + (MI_S8)u8SetChnCnt;
        for (i = 0; (MI_U8)(u8PhyChnStart + i) < u8PhyChnEnd; i++)
        {
            if (pDevImplStatus->aenAiIfs[(MI_U8)(u8PhyChnStart + i) / 2] != E_MI_AI_IF_ADC_AB)
            {
                continue;
            }
            if (MHAL_AUDIO_AI_Dpga_Gain(enMhalDmaIdx, u8PhyChnStart + i, pChnGrpImplStatus->as8DpgaGain[i])
                != MI_SUCCESS)
            {
                AI_ERR(5630, "Dev%d Chn%d MHAL_AUDIO_AI_Dpga_Gain failed.\n", enMhalDmaIdx, u8PhyChnStart + i);
                AI_ERR(5631, "MI AI device %d ChnGrp %d Chn %d failed to set dpga gain.\n", u16DevId, u8ChnGrpIdx, i);
                s32Ret = MI_AI_ERR_BUSY;
                goto EXIT;
            }
        }
    }

EXIT:
    CamOsRwsemUpWrite(AI_CHNGRP_LOCK(pDevImplStatus, u8ChnGrpIdx));
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return s32Ret;
}

MI_S32 MI_AI_IMPL_GetDpgaGain(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, MI_S8 *as8DpgaGain, MI_U8 *pu8GainSize)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    _MI_AI_DevImplStatus_t    *pDevImplStatus;
    _MI_AI_ChnGrpImplStatus_t *pChnGrpImplStatus;
    MI_U8                      u8ChnCntOfChnGrp;

    AI_CHECK_DEV(5680, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    AI_CHECK_CHNGRP_OR_ECHO(5681, u8ChnGrpIdx, pDevImplStatus->u8ChnGrpCnt);
    AI_CHECK_POINTER(5682, as8DpgaGain);
    AI_CHECK_POINTER(5683, pu8GainSize);

    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownRead(AI_CHNGRP_LOCK(pDevImplStatus, u8ChnGrpIdx));
    if (pDevImplStatus->eDevStatus != E_MI_AI_STATUS_ATTACHED && pDevImplStatus->eDevStatus != E_MI_AI_STATUS_STARTED)
    {
        AI_ERR(5707, "The status of MI AI device %d is not attached.\n", u16DevId);
        s32Ret = MI_AI_ERR_NOT_PERM;
        goto EXIT;
    }
    if (u8ChnGrpIdx == MI_AI_ECHO_CHN_GROUP_ID)
    {
        *pu8GainSize = sizeof(pDevImplStatus->as8EchoDpgaGain);
        memcpy(as8DpgaGain, pDevImplStatus->as8EchoDpgaGain, sizeof(pDevImplStatus->as8EchoDpgaGain));
    }
    else
    {
        pChnGrpImplStatus = &pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx];
        u8ChnCntOfChnGrp  = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
        *pu8GainSize      = u8ChnCntOfChnGrp;
        memcpy(as8DpgaGain, pChnGrpImplStatus->as8DpgaGain, u8ChnCntOfChnGrp * sizeof(MI_S8));
    }

EXIT:
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemUpRead(AI_CHNGRP_LOCK(pDevImplStatus, u8ChnGrpIdx));
    return s32Ret;
}

MI_S32 MI_AI_IMPL_SetIfGain(MI_AI_If_e enAiIf, MI_S8 s8LeftGain, MI_S8 s8RightGain)
{
    MI_S32       s32Ret;
    MHAL_AI_IF_e enMhalIf;

    AI_CHECK_IF(5751, enAiIf);
    switch (enAiIf)
    {
        case E_MI_AI_IF_ADC_AB:
        case E_MI_AI_IF_ADC_CD:
            if (s8LeftGain < 0 || s8LeftGain > 21 || s8RightGain < 0 || s8RightGain > 21)
            {
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            break;
        case E_MI_AI_IF_DMIC_A_01:
        case E_MI_AI_IF_DMIC_A_23:
        case E_MI_AI_IF_DMIC_A_45:
            if (s8LeftGain < 0 || s8LeftGain > 6 || s8RightGain < 0 || s8RightGain > 6)
            {
                return MI_AI_ERR_ILLEGAL_PARAM;
            }
            break;
        default:
            return MI_SUCCESS;
    }

    enMhalIf = _MI_AI_IMPL_MiIfToMhalIf(enAiIf);
    s32Ret   = MHAL_AUDIO_AI_If_Gain(enMhalIf, s8LeftGain, s8RightGain);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(5783, "If[%d] MHAL_AUDIO_AI_If_Gain failed.\n", enAiIf);
        AI_ERR(5784, "MI AI device failed to if[%d] gain.\n", enAiIf);
        return MI_AI_ERR_BUSY;
    }
    g_aIfInfo[AI_IF_TO_INFO_IDX(enAiIf)].stGain.s8LeftGain  = s8LeftGain;
    g_aIfInfo[AI_IF_TO_INFO_IDX(enAiIf)].stGain.s8RightGain = s8RightGain;
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetIfGain(MI_AI_If_e enAiIf, MI_S8 *ps8LeftGain, MI_S8 *ps8RightGain)
{
    AI_CHECK_IF(5809, enAiIf);
    AI_CHECK_POINTER(5810, ps8LeftGain);
    AI_CHECK_POINTER(5811, ps8RightGain);

    *ps8LeftGain  = g_aIfInfo[AI_IF_TO_INFO_IDX(enAiIf)].stGain.s8LeftGain;
    *ps8RightGain = g_aIfInfo[AI_IF_TO_INFO_IDX(enAiIf)].stGain.s8RightGain;
    return MI_SUCCESS;
}

#define AI_CHECK_I2S_RX_SET(enAiIf, s32SetId)                         \
    do                                                                \
    {                                                                 \
        s32SetId = _MI_AI_IMPL_I2sIfToI2sSet(enAiIf);                 \
        if (s32SetId == -1 || s32SetId >= MI_AI_MAX_I2S_RX_NUM)       \
        {                                                             \
            return MI_AI_ERR_ILLEGAL_PARAM;                           \
        }                                                             \
    } while (0)

MI_S32 MI_AI_IMPL_SetI2sConfig(MI_AI_If_e enAiIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32              s32Ret;
    MI_S32              s32I2sRxSetId;
    MHAL_AUDIO_I2sCfg_t stI2sConfig;
    MHAL_AI_IF_e        enMhalIf;
    char                ifStr[32];

    AI_CHECK_IF(5836, enAiIf);
    AI_CHECK_I2S_RX_SET(enAiIf, s32I2sRxSetId);
    AI_CHECK_POINTER(5838, pstConfig);
    AI_CHECK_SAMPLE_RATE(5840, pstConfig->enSampleRate);
    AI_CHECK_ENUM_MAX(5841, pstConfig->enMode, E_MI_AUDIO_I2S_MODE_TDM_SLAVE, AI_I2S_MODE_ERR);
    if (pstConfig->enMode == E_MI_AUDIO_I2S_MODE_TDM_MASTER || pstConfig->enMode == E_MI_AUDIO_I2S_MODE_TDM_SLAVE)
    {
        AI_ERR(5864, "MI AI I2S RX only supports normal mode.\n");
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    AI_CHECK_ENUM_MAX(5869, pstConfig->enFormat, E_MI_AUDIO_I2S_FMT_LEFT_JUSTIFY_MSB, AI_I2S_FMT_ERR);
    AI_CHECK_ENUM_MAX(5870, pstConfig->enBitWidth, E_MI_AUDIO_BIT_WIDTH_32, AI_I2S_BIT_ERR);
    AI_CHECK_ENUM_MAX(5871, pstConfig->enMclk, E_MI_AUDIO_I2S_MCLK_48M, AI_I2S_MCLK_ERR);

    if (g_au8I2sRxRefCnt[s32I2sRxSetId] != 0)
    {
        if (memcmp(pstConfig, &g_aI2sRxConfig[s32I2sRxSetId], sizeof(MI_AUDIO_I2sConfig_t)) == 0)
        {
            return MI_SUCCESS;
        }
        AI_ERR(5884, "MI_AI I2S RX %c in use.\n", s32I2sRxSetId + 'A');
        return MI_AI_ERR_BUSY;
    }

    enMhalIf = _MI_AI_IMPL_MiIfToMhalIf(enAiIf);
    memset(&stI2sConfig, 0, sizeof(stI2sConfig));
    stI2sConfig.enMode      = _MI_AI_IMPL_MiI2sModeToMhalI2sMode(pstConfig->enMode);
    stI2sConfig.enWidth     = _MI_AI_IMPL_MiI2sBitWidthToMhalI2sBitWidth(pstConfig->enBitWidth);
    stI2sConfig.enFmt       = _MI_AI_IMPL_MiI2sFormatToMhalI2sFormat(pstConfig->enFormat);
    stI2sConfig.enRate      = _MI_AI_IMPL_MiSampleRateToMhalSampleRate(pstConfig->enSampleRate);
    stI2sConfig.enMck       = _MI_AI_IMPL_MiI2sMclkToMhalI2sMclk(pstConfig->enMclk);
    stI2sConfig.en4WireMode = pstConfig->bSyncClock ? E_MHAL_AUDIO_4WIRE_ON : E_MHAL_AUDIO_4WIRE_OFF;
    pstConfig->u32TdmSlots  = 2;
    stI2sConfig.u16Channels = 2;

    s32Ret = MHAL_AUDIO_AI_If_Setting(enMhalIf, &stI2sConfig);
    if (s32Ret != MI_SUCCESS)
    {
        AI_ERR(5922, "If[%d] MHAL_AUDIO_AI_If_Setting failed.\n", enMhalIf);
        memset(ifStr, 0, sizeof(ifStr));
        _MI_AI_IMPL_IfToStr(enAiIf, ifStr, sizeof(ifStr));
        AI_ERR(5926, "MI AI failed to set config to %s.\n", ifStr);
        return MI_AI_ERR_ILLEGAL_PARAM;
    }
    memcpy(&g_aI2sRxConfig[s32I2sRxSetId], pstConfig, sizeof(MI_AUDIO_I2sConfig_t));
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetI2sConfig(MI_AI_If_e enAiIf, MI_AUDIO_I2sConfig_t *pstConfig)
{
    MI_S32 s32I2sRxSetId;

    AI_CHECK_IF(5942, enAiIf);
    AI_CHECK_I2S_RX_SET(enAiIf, s32I2sRxSetId);
    AI_CHECK_POINTER(5944, pstConfig);
    memcpy(pstConfig, &g_aI2sRxConfig[s32I2sRxSetId], sizeof(MI_AUDIO_I2sConfig_t));
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetChnGrpBufInfo(MI_U16 u16DevId, MI_BOOL *pbInterleaved, MI_AUDIO_Format_e *penFormat,
                                   MI_U8 *pu8TotalChnCntOfBuf, MI_U8 *pu8IfChnCntOfBuf, MI_U8 *pu8EchoChnCntOfBuf)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;
    MI_U8                   u8ChnCnt;

    AI_CHECK_DEV(5971, u16DevId);
    AI_CHECK_POINTER(5972, pbInterleaved);
    AI_CHECK_POINTER(5973, penFormat);
    AI_CHECK_POINTER(5974, pu8TotalChnCntOfBuf);
    AI_CHECK_POINTER(5975, pu8IfChnCntOfBuf);
    AI_CHECK_POINTER(5976, pu8EchoChnCntOfBuf);

    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    *pbInterleaved = pDevImplStatus->stDevAttr.bInterleaved;
    *penFormat     = pDevImplStatus->stDevAttr.enFormat;
    switch (pDevImplStatus->enEchoAmount)
    {
        case E_MI_AI_ECHO_NONE:
            u8ChnCnt             = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
            *pu8TotalChnCntOfBuf = u8ChnCnt;
            *pu8IfChnCntOfBuf    = u8ChnCnt;
            *pu8EchoChnCntOfBuf  = 0;
            break;
        case E_MI_AI_ECHO_PART:
            *pu8IfChnCntOfBuf    = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
            *pu8EchoChnCntOfBuf  = 2;
            *pu8TotalChnCntOfBuf = *pu8IfChnCntOfBuf + 2;
            break;
        case E_MI_AI_ECHO_ALL:
            *pu8EchoChnCntOfBuf  = _MI_AI_IMPL_SoundModeToChannelCount(pDevImplStatus->stDevAttr.enSoundMode);
            *pu8IfChnCntOfBuf    = 0;
            *pu8TotalChnCntOfBuf = *pu8EchoChnCntOfBuf;
            break;
        default:
            break;
    }
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return MI_SUCCESS;
}

MI_S32 MI_AI_IMPL_GetChnGrpEnableStatus(MI_U16 u16DevId, MI_U8 u8ChnGrpIdx, MI_BOOL *pbChnGrpEnable)
{
    _MI_AI_DevImplStatus_t *pDevImplStatus;

    AI_CHECK_DEV(6024, u16DevId);
    pDevImplStatus = &g_pImplStatus[AI_DEV_TO_IDX(u16DevId)];
    AI_CHECK_CHNGRP(6025, u8ChnGrpIdx, pDevImplStatus->u8ChnGrpCnt);
    AI_CHECK_POINTER(6026, pbChnGrpEnable);

    CamOsRwsemDownRead(&pDevImplStatus->stDevApiLock);
    CamOsRwsemDownRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    *pbChnGrpEnable = pDevImplStatus->astChnGrpImplStatus[u8ChnGrpIdx].bChnGrpEnable;
    CamOsRwsemUpRead(&pDevImplStatus->stChnGrpApiLock[u8ChnGrpIdx]);
    CamOsRwsemUpRead(&pDevImplStatus->stDevApiLock);
    return MI_SUCCESS;
}
